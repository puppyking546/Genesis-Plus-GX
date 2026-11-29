#ifndef _XBOX360_H_
#define _XBOX360_H_

#include <gccore.h>

void xbox360_Init(void);
void xbox360_Scan(void);          /* call periodically: handles hotplug */
int  xbox360_Connected(void);
u16  xbox360_GetPad(void);        /* returns Genesis INPUT_* bitmask */
int  xbox360_MenuPressed(void);   /* Guide button held */

#endif
