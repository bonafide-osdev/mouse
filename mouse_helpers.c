/*
 * drivers/mouse/mouse_helpers.c	Version 0.1		Mar 25, 2005
 *
 *
 * Written by Gregory 'GaLi' Cavelier
 *
 */


#include "io.h"
#include "diag.h"
#include "mouse.h"



/*
 * wait_clean_state
 *
 * Flush keyboard output buffer and mouse output buffer
 */
void wait_clean_state (void) {

	int timeout = TIMEOUT;


/*	while ((inportb(KBD_STATUS_REG) & 0x03) && timeout) {
		if ((inportb(KBD_STATUS_REG) & AUX_OBUF_FULL) == AUX_OBUF_FULL) {
			inportb(KBD_DATA_REG);
		}
		timeout--;
	}*/

	while ((inportb(KBD_STATUS_REG) & KBD_OUTPUT_BUFFER_FULL) && timeout) {
		inportb(KBD_DATA_REG);
		timeout--;
	}

}










/*
 * kbd_send_command
 *
 * Send a command to keyboard controller
 */
void kbd_send_command (u8 cmd) {

	int timeout = TIMEOUT;


	/* Flush keyboard output buffer and
	 * mouse output buffer first */

	while ((inportb(KBD_STATUS_REG) & KBD_INPUT_BUFFER_FULL) && timeout) {
		timeout--;
	}

	if (timeout) {
		outportb(KBD_STATUS_REG, cmd);
		timeout = TIMEOUT;
		while ((inportb(KBD_STATUS_REG) & KBD_INPUT_BUFFER_FULL) && timeout) {
			timeout--;
		}
		if (!timeout) {
			printf_bochs("kbd_send_command: (1) cannot send command 0x%x\n", (unsigned)cmd);
		}
	}
	else {
		printf_bochs("kbd_send_command: (2) cannot send command 0x%x\n", (unsigned)cmd);
	}
}










/*
 * kbd_send_data
 *
 * Send data to keyboard output buffer
 */
void kbd_send_data (u8 val) {

	int timeout = TIMEOUT;


	/* (the controller takes data once its input buffer is empty) */
	while ((inportb(KBD_STATUS_REG) & KBD_INPUT_BUFFER_FULL) && timeout) {
		timeout--;
	}

	if (timeout) {
		outportb(KBD_DATA_REG, val);
/*		timeout = TIMEOUT;
		while ((inportb(KBD_STATUS_REG) & KBD_INPUT_BUFFER_FULL) && timeout) {
			timeout--;
		}*/

/*		if (timeout) {
			outportb(KBD_DATA_REG, val);
			timeout = TIMEOUT;
			while ((inportb(KBD_STATUS_REG) & KBD_INPUT_BUFFER_FULL) && timeout) {
				timeout--;
			}

			timeout = TIMEOUT;
			while ((inportb(KBD_STATUS_REG) & KBD_OUTPUT_BUFFER_FULL) && timeout) {
				timeout--;
			}
		}*/
	}
	else {
		printf_bochs("kbd_send_data: cannot send data (0x%x)\n", (unsigned)val);
	}
}










/*
 * kbd_read_data
 *
 * Read data from keyboard output buffer
 */
u8 kbd_read_data (void) {

	int timeout = TIMEOUT;

	/* Check if data is available */
	while (timeout) {
		if ((inportb(KBD_STATUS_REG) & KBD_OUTPUT_BUFFER_FULL)) break;
		if ((inportb(KBD_STATUS_REG) & KBD_MOUSE_OUTPUT_BUFFER_FULL)) break;
		timeout--;
	}

	if (timeout) {
		__asm__ volatile(
		"nop\n\t"
		"nop\n\t"
		"nop\n\t"
		);
		return inportb(KBD_DATA_REG);
	}
	else {
		printf_bochs("kbd_read_data: TIMEOUT\n");
		return 0xff;
	}
}










/*
 * kbd_set_mode
 *
 * Write keyboard command byte: which interrupts the controller gives
 */
void kbd_set_mode (u8 mode) {

	kbd_send_command(0x60);
	kbd_send_data(mode);

}










static void mouse_set_sample_rate (u8 val) {

	kbd_send_command(0xd4);
	kbd_send_data(0xf3);
	if (kbd_read_data() != ACK) {
		printf_bochs("mouse_set_sample_rate: (1) No ACK from mouse\n");
		dprintf("mouse_set_sample_rate: (1) No ACK from mouse\n");
	}
	kbd_send_command(0xd4);
	kbd_send_data(val);
	if (kbd_read_data() != ACK) {
		printf_bochs("mouse_set_sample_rate: (2) No ACK from mouse\n");
		dprintf("mouse_set_sample_rate: (2) No ACK from mouse\n");
	}

}










static u8 mouse_get_id (void) {

	kbd_send_command(0xd4);
	kbd_send_data(0xf2);
	if (kbd_read_data() != ACK) {
		printf_bochs("mouse_get_id: No ACK from mouse\n");
		dprintf("mouse_get_id: No ACK from mouse\n");
	}

	return kbd_read_data();

}










int probe_mouse (struct mouse_t *mouse) {

	u8 res, res1, device_ID;
	int tries = 3;


	/* The controller answers through the keyboard's port, so with interrupts
	 * on, lconsole would take our answers for keys */
	kbd_set_mode(KBD_MODE_POLLED);

	/* Disable keyboard */
	kbd_send_command(0xad);

	/* Enable mouse interface */
	kbd_send_command(0xa8);

	/* Mouse interface test (again if it fails: lconsole could have been
	 * reading a key from before the interrupts were off) */
	do {
		wait_clean_state();
		kbd_send_command(0xa9);
		res = kbd_read_data();
	} while (res && --tries);
	if (res) {
		/* Test failed */
		printf_bochs("Mouse interface test failed\n");
		dprintf("Mouse interface test failed\n");
		return 0;
	}

	/* Reset mouse */
	kbd_send_command(0xd4);
	kbd_send_data(0xff);

	res  = kbd_read_data();
	res1 = kbd_read_data();
	device_ID = kbd_read_data();
	if ((res != ACK) || (res1 != 0xaa)) {
		printf_bochs("Mouse didn't answer to RESET (0x%x, 0x%x)\n", (unsigned)res, (unsigned)res1);
		dprintf("Mouse didn't answer to RESET (0x%x, 0x%x)\n", (unsigned)res, (unsigned)res1);
		return 0;
	}

	if (device_ID != 0) {
		dprintf("Mouse: device_ID == %u, don't know what to do !!!\n", (unsigned)device_ID);
		printf_bochs("Mouse: device_ID == %u, don't know what to do !!!\n", (unsigned)device_ID);
	}

	/* A standard PS2 mouse has been found */
	mouse->protocol = PS2;

	/* Try to detect an IntelliMouse */
	mouse_set_sample_rate(200);
	mouse_set_sample_rate(100);
	mouse_set_sample_rate(80);
	if (mouse_get_id() == 0x03) {
		mouse->protocol = IMPS2;
	}

	return 1;

}










void enable_mouse (void) {

	kbd_send_command(0xd4);
	kbd_send_data(0xf4);   /* Enable device */
	if (kbd_read_data() != ACK) {
		dprintf("WARNING: no ACK from mouse\n");
		printf_bochs("WARNING: no ACK from mouse\n");
	}

	/* Enable mouse interrupts */
	kbd_set_mode(KBD_MODE_KEYBOARD | KBD_MODE_MOUSE);

}
