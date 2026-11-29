#include <gccore.h>
#include <ogc/usb.h>
#include <malloc.h>
#include <string.h>
#include "shared.h"      /* pulls in core input defs (INPUT_UP, etc.) */
#include "xbox360.h"

#define X360_VID   0x045E
#define X360_PID   0x028E
#define X360_EP_IN 0x81
#define MAX_DEVS   8

/* Raw button bits: byte2 | (byte3 << 8) */
#define X_UP     (1 << 0)
#define X_DOWN   (1 << 1)
#define X_LEFT   (1 << 2)
#define X_RIGHT  (1 << 3)
#define X_START  (1 << 4)
#define X_BACK   (1 << 5)
#define X_LB     (1 << 8)
#define X_RB     (1 << 9)
#define X_GUIDE  (1 << 10)
#define X_A      (1 << 12)
#define X_B      (1 << 13)
#define X_X      (1 << 14)
#define X_Y      (1 << 15)

#define STICK_DEADZONE 16000

static s32 fd = -1;
static u8 *buf = NULL;                 /* must be 32-byte aligned for IOS */
static usb_device_entry *devlist = NULL;
static volatile int connected = 0;
static volatile u16 buttons = 0;
static volatile s16 lx = 0, ly = 0;

static s32 read_cb(s32 result, void *usrdata);

static void start_read(void)
{
  USB_ReadIntrMsgAsync(fd, X360_EP_IN, 20, buf, read_cb, NULL);
}

static s32 read_cb(s32 result, void *usrdata)
{
  if (result < 0)
  {
    /* unplugged or error: flag it, main thread cleans up in Scan() */
    connected = 0;
    buttons = 0;
    return 0;
  }

  /* 20-byte input report: type 0x00, length 0x14 */
  if (result >= 14 && buf[0] == 0x00)
  {
    buttons = buf[2] | (buf[3] << 8);
    lx = (s16)(buf[6] | (buf[7] << 8));
    ly = (s16)(buf[8] | (buf[9] << 8));
  }

  start_read();
  return 0;
}

void xbox360_Init(void)
{
  USB_Initialize();
  buf = memalign(32, 32);
  devlist = memalign(32, MAX_DEVS * sizeof(usb_device_entry));
  memset(buf, 0, 32);
}

void xbox360_Scan(void)
{
  u8 count = 0;
  int i;

  if (connected) return;

  /* clean up a dead handle from a previous connection */
  if (fd >= 0)
  {
    USB_CloseDevice(&fd);
    fd = -1;
  }

  if (USB_GetDeviceList(devlist, MAX_DEVS, 0, &count) < 0) return;

  for (i = 0; i < count; i++)
  {
    if (devlist[i].vid == X360_VID && devlist[i].pid == X360_PID)
    {
      if (USB_OpenDevice(devlist[i].device_id, X360_VID, X360_PID, &fd) >= 0)
      {
        connected = 1;
        start_read();
      }
      return;
    }
  }
}

int xbox360_Connected(void) { return connected; }

int xbox360_MenuPressed(void)
{
  return connected && (buttons & X_GUIDE);
}

u16 xbox360_GetPad(void)
{
  u16 b = buttons;
  u16 pad = 0;

  if (!connected) return 0;

  /* D-pad + left stick */
  if ((b & X_UP)    || ly >  STICK_DEADZONE) pad |= INPUT_UP;
  if ((b & X_DOWN)  || ly < -STICK_DEADZONE) pad |= INPUT_DOWN;
  if ((b & X_LEFT)  || lx < -STICK_DEADZONE) pad |= INPUT_LEFT;
  if ((b & X_RIGHT) || lx >  STICK_DEADZONE) pad |= INPUT_RIGHT;

  /* Face buttons: 360 X/A/B -> Genesis A/B/C */
  if (b & X_X)     pad |= INPUT_A;
  if (b & X_A)     pad |= INPUT_B;
  if (b & X_B)     pad |= INPUT_C;
  if (b & X_START) pad |= INPUT_START;

  /* 6-button extras: Y/LB/RB -> X/Y/Z, Back -> Mode */
  if (b & X_Y)     pad |= INPUT_X;
  if (b & X_LB)    pad |= INPUT_Y;
  if (b & X_RB)    pad |= INPUT_Z;
  if (b & X_BACK)  pad |= INPUT_MODE;

  return pad;
}
