#ifndef mouse_h
#define mouse_h

#include "types.h"


#define TIMEOUT			50000



#define ACK					0xfa


#define KBD_STATUS_REG	0x64
#define KBD_DATA_REG		0x60



/*
 * Keyboard controller status register flags
 */

#define KBD_OUTPUT_BUFFER_FULL			0x01
#define KBD_INPUT_BUFFER_FULL				0x02
#define KBD_MOUSE_OUTPUT_BUFFER_FULL	0x20




/*
 * Keyboard controller command byte: interrupts for neither, or for either.
 * (All of them translate scan codes, and say the BIOS's test passed)
 */
#define KBD_MODE_POLLED		0x44
#define KBD_MODE_KEYBOARD	0x45
#define KBD_MODE_MOUSE		0x46




/*
 * Protocol managed by this driver
 */
#define PS2		0
#define IMPS2	1




struct mouse_t {
	u8 protocol;
};




void	enable_mouse (void);
u8		kbd_read_data (void);
void	kbd_send_command (u8 cmd);
void	kbd_send_data (u8 val);
void	kbd_set_mode (u8 mode);
int	probe_mouse (struct mouse_t *mouse);
void	wait_clean_state (void);

#endif
