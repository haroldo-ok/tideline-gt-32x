/* 68000 resident (work RAM): pads, FM + PSG music, battery save. One pass per vertical blank. */
typedef unsigned char u8;typedef unsigned short u16;typedef unsigned int u32;
#define V8(a) (*(volatile u8*)(a))
#define V16(a) (*(volatile u16*)(a))
#define V32(a) (*(volatile u32*)(a))
#define COMM(n) V16(0xA15120+(n))
#define TUNES 0x883000
static void run(void);
__attribute__((section(".entry"),noreturn,used)) void _entry(void){run();for(;;);}
static void ym(int port,u8 r,u8 v){volatile u8*p=(volatile u8*)0xA04000;u16 t=200;while((p[0]&0x80)&&--t);p[port*2]=r;__asm__ volatile("nop;nop;nop");t=200;while((p[0]&0x80)&&--t);p[port*2+1]=v;}
static void silence(void){int i;static const u8 o[4]={0x9F,0xBF,0xDF,0xFF};for(i=0;i<4;i++)V8(0xC00011)=o[i];for(i=0;i<7;i++)if((i&3)!=3)ym(0,0x28,i);}
static u16 pad(void){u8 a,b;V8(0xA10003)=0x40;__asm__ volatile("nop;nop;nop;nop");a=V8(0xA10003);V8(0xA10003)=0;__asm__ volatile("nop;nop;nop;nop");b=V8(0xA10003);V8(0xA10003)=0x40;return ((a&0x3F)|(b&0x30)<<2)^0xFF;}
static void run(void){const u8*p=0,*start=0;static u16 dq[2];u16 pal=V8(0xA10001)>>6&1,frame=0,playing=0,hold=0;int i;
  V16(0xA11100)=0x100;V16(0xA11200)=0x100;                        /* Z80 parked for good */
  {volatile u16*c=(volatile u16*)0xC00004;*c=0x8004;*c=0x8144;*c=0x8230;*c=0x8407;*c=0x8578;*c=0x8700;*c=0x8B00;*c=0x8C81;*c=0x8D3F;*c=0x8F02;*c=0x9001;
    V32(0xC00004)=0x40000000;for(i=0;i<16384;i++)V32(0xC00000)=0;V32(0xC00004)=0xC0000000;for(i=0;i<64;i++)V16(0xC00000)=0;}   /* blank picture behind the 32X */
  V8(0xA10009)=0x40;V8(0xA10003)=0x40;ym(0,0x2B,0);ym(0,0x22,0);ym(0,0x27,0);silence();
  while(V32(0xA15120)!=0x47544D21);                                 /* master SH-2 is up */
  V8(0xA15100)|=0x80;COMM(12)=0x4754|(V8(0xA10001)>>6&1);                               /* FM: the SH-2s own the 32X VDP */
  for(;;){
    while(V16(0xC00004)&8);
    while(!(V16(0xC00004)&8)){u16 c=COMM(0),n=c&0xFF;if(!c)continue;
      switch(c>>8){
      case 1:silence();playing=0;hold=0;if(n<6){p=(const u8*)TUNES+V32(TUNES+n*4);start=(const u8*)TUNES+V32(TUNES+24+n*4);playing=1;}break;
      case 2:case 3:{volatile u8*s=(volatile u8*)0x900001+n*4;V16(0xA15104)=2;V8(0xA130F1)=1;            /* cartridge 0x200001 through bank 2 */
        if(c>>8==2)COMM(2)=s[0]<<8|s[2];else{u16 v=COMM(2);s[0]=v>>8;s[2]=v;}V8(0xA130F1)=0;V16(0xA15104)=0;}break;
      case 4:hold=n;if(n)silence();break;}
      if(c!=0x4754)COMM(0)=0;}
    COMM(8)=pad();COMM(10)=++frame;
    {u16 k=pal&&frame%5==0?2:1;while(playing&&!hold&&k--){u8 n=*p;if(n==0xFF){p=start;n=*p;}
      if(n==0xFE){playing=0;silence();}
      else{p++;while(n--)V8(0xC00011)=*p++;n=*p++;while(n--){ym(0,p[0],p[1]);p+=2;}n=*p++;while(n--){ym(1,p[0],p[1]);p+=2;}n=*p++;while(n--){ym(0,p[0],p[1]);p+=2;}
        /* drums go to the slave SH-2: COMM4 skins, COMM6 cymbals; top bits change on every hit */
        n=*p++;while(n--){u8 d=*p++;if((d>>4)<8)COMM(4)=(dq[0]+=0x1000)|d;else COMM(6)=(dq[1]+=0x1000)|d;}}}}
  }}
