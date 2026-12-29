//              ---- main.c ----
// this source code (making up part of the mouse driver)
// is copyright 2006-2007 Scott Parlane
// SPDX-License-Identifier: GPL-3.0-only

#include "sys/os.h"
#include "stdio.h"
#include "devmgr/devmgr.h"

int main(void){
	if(!devmgr_driv_init("Mouse", "POINTER", "UI")){
		printf("Mouse: FAILED TO INIT DevMgr\n");
		return 1;
	}
	while(1){ // (loader and devmgr have caps for it, so it can't end)
		devmgr_packet p;
		cap_id from = devmgr_get_cap();
		if(ipc_recv(&from, &p, sizeof(p), NULL, 0, true) != 0){
			printf("Mouse: not handling 0x%x atm\n", (unsigned)p.type);
		}
	}
}
