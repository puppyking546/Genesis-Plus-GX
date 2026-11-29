#ifndef _XBOX360_H_
#define _XBOX360_H_

#include <gccore.h>

void xbox360_Init(void);
void xbox360_Scan(void);        /* call periodically for hotplug */
int  xbox360_Connected(void);
u16  xbox360_GetGenesisPad(void); /* returns INPUT_* bitmask */

#endif
