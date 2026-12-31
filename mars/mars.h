/* register map from haroldo-ok/hexgl-32x (MIT) */
#ifndef MARS_H
#define MARS_H
#include "../core/types.h"
#define R16(a) (*(volatile u16*)(a))
#define R32(a) (*(volatile u32*)(a))
#define R8(a) (*(volatile u8*)(a))
#define INTMSK R16(0x20004000)
#define COMM(n) R16(0x20004020+(n))
#define PWM_CTRL R16(0x20004030)
#define PWM_CYCLE R16(0x20004032)
#define PWM_MONO R16(0x20004038)
#define DISPMODE R16(0x20004100)
#define FBCTL R16(0x2000410A)
#define CRAM ((volatile u16*)0x20004200)
#define FB16 ((volatile u16*)0x24000000)
#define FBPIX ((u8*)0x24000200)
#define UC(p) ((void*)((u32)(p)|0x20000000))      /* cache-through alias: what the other CPU sees */
#define PURGE() (R8(0xFFFFFE92)=0x11)
/* master -> slave, always used through UC() */
typedef struct{
  u32 seq,done;void*list;s32 page;const u8*pal,*paint;s32 mrow,srow;const void*snap;s32 joined,hud;   /* raster job: slave takes bands from the top, master from the bottom */
  u32 ready;
  /* sound */
  s32 inc,evol,rough,skid,boost,passl,passr;u32 hit,beep;s32 beep_inc,beep_len;u32 blocks;}Shared;
extern Shared shared_;
#define SHR ((volatile Shared*)UC(&shared_))
void slave_main(void);void bands(int me);void sound_start(void);
#endif
