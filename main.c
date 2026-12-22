/*
 * drivers/mouse/main.c	Version 0.2		Mar 25, 2005
 *
 *
 * TODO: ask PCI modules for a USB controller and check for a mouse on it
 *
 *
 * Written by Gregory 'GaLi' Cavelier
 *
 */

#include "os.h"
#include "diag.h"
#include "types.h"
#include "io.h"
#include "threads.h"
#include "malloc.h"
#include "console/console.h"
#include "mouse.h"

struct mouse_t mouse;


u8 ps2_init_string[] = { 0xf3, 0xc8, 0xf3, 0x64, 0xf3, 0x50, 0x00 };
u8 ps2_init_string3[] = { 0xf6, 0xe6, 0xf4, 0xf3, 0x64, 0xe8, 0x03, 0x00 };




u8 extwheel = 0xff, extbuttons = 0xff;















static void psmouse_interrupt_handler (void) {

	u8 buf[4] = {0, 0, 0, 0};
	/* (for the movement decoding below, not done yet)
	int dx, dy, dz;
	int buttons[5] = {0, 0, 0, 0, 0};
	int mx = 0, my = 0, mz = 0;
	*/


	while (1) {
		wait_for_irq(12);

		/* Disable keyboard */
		kbd_send_command(0xad);

		buf[0] = kbd_read_data();
		buf[1] = kbd_read_data();
		buf[2] = kbd_read_data();

		if (mouse.protocol == IMPS2) {
			buf[3] = kbd_read_data();
		}

dprintf("psmouse_interrupt_handler: 0x%x %i %i %i\n", (unsigned)buf[0], (int)(s8)buf[1], (int)(s8)buf[2], (int)(s8)buf[3]);
printf_bochs("psmouse_interrupt_handler: 0x%x %i %i %i\n", (unsigned)buf[0], (int)(s8)buf[1], (int)(s8)buf[2], (int)(s8)buf[3]);

/*		if ((extwheel == 0x03) || (extbuttons == 0x04)) {
			buf[3] = kbd_command_read();
		}

		buttons[0] = buf[0] & 1;
		buttons[1] = (buf[0] & 2) >> 1;
		buttons[2] = (buf[0] & 4) >> 2;
		buttons[3] = (buf[3] & 0x10) >> 4;
		buttons[4] = (buf[3] & 0x20) >> 5;
		dx = (buf[0] & 0x10) ? buf[1] - 256 : buf[1];
		dy = (buf[0] & 0x20) ? -(buf[2] - 256) : -buf[2];
		dz = (buf[3] & 0x08) ? (buf[3]&7) - 8 : buf[3]&7;

		if (dx > 5 || dx < -5)
			dx *= 4;
		if (dy > 5 || dy < -5)
			dy *= 4;

		mx += dx;
		my += dy;
		mz += dz;

		if (mx > 80) mx = 80;
		if (mx < 1) mx = 1;
		if (my > 24) my = 24;
		if (my < 1) my = 1;
*/
		/* Enable keyboard */
		kbd_send_command(0xae);

/*dprintf("dx=%i, dy=%i, dz=%i\n", dx, dy, dz);
printf_bochs("dx=%i, dy=%i, dz=%i\n", dx, dy, dz);*/

	}


}

void entry(void) {

	u8 res, status, sample;


	set_ipc_name("MOUSE");


	if (probe_mouse(&mouse)) {

		printf_bochs("Initializing PS/2 Mouse driver (%s)\n", mouse.protocol == IMPS2 ? "IntelliMouse" : "PS/2");
		dprintf("Initializing PS/2 Mouse driver (%s)\n", mouse.protocol == IMPS2 ? "IntelliMouse" : "PS/2");

		/* Status request */
		kbd_send_command(0xd4);
		kbd_send_data(0xe9);
		if (kbd_read_data() != ACK) {
			dprintf("WARNING: no ACK from mouse\n");
			printf_bochs("WARNING: no ACK from mouse\n");
		}

		status = kbd_read_data();
		res    = kbd_read_data();
		sample = kbd_read_data();

printf_bochs("Mouse status: 0x%x %u %u\n", (unsigned)status, (unsigned)res, (unsigned)sample);
dprintf("Mouse status: 0x%x %u %u\n", (unsigned)status, (unsigned)res, (unsigned)sample);

		create_thread(psmouse_interrupt_handler, 8192, "", NULL);

		enable_mouse();

	} else {

		/* Leave the keyboard as lconsole needs it */
		kbd_set_mode(KBD_MODE_KEYBOARD);

	}

	kbd_send_command(0xae);   /* Re-enable keyboard */

	/* (the main thread waits here rather than spinning: nothing is asked of us yet) */
	while (1) {
		struct ipc_mesg ipc_in = { .to = INVALID_PID };
		receive_ipc(&ipc_in);
	}

}
