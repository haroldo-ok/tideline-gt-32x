#ifndef GAME_H
#define GAME_H
#include "render.h"
enum{K_UP=1,K_DOWN=2,K_LEFT=4,K_RIGHT=8,K_B=16,K_C=32,K_A=64,K_START=128};
enum{SFX_NONE,SFX_SKID,SFX_HIT,SFX_ROUGH};
enum{S_TITLE=1,S_RACE=2,S_RESULT=5,S_MUSIC=6,S_ENTRY=7,S_TABLE=8};
#define TN 6
typedef struct{int d;s16 x;u8 v,kind;s16 dx;}Tr;
typedef struct{char n[3];u8 route;u16 score,secs;}Hi;
typedef struct{ /* everything a test or the sound driver needs to see */
  u8 state,leg,stage,clip,pose,drift,offroad,finished,timer,boost,shake,demo,demo_route,forks,track,cur,paused,count,msg_t,fade,brake;
  int pos,posf,carx,steer,lane;u32 speed,score,ticks,race_ticks,total_t;u16 timer_f,overs,close_calls,hits;u8 route[4];u16 keys,press;const char*msg;Tr tr[TN];
  /* sound requests: song -1 = none, 0..5; beep_seq/sfx_seq change on every new request */
  s8 song;u8 song_seq,sfx,sfx_seq,beep_p,beep_t,beep_seq,eng_on;u16 eng_per;s8 pass_pan;u8 pass_vol;}Game;   /* pass_*: nearest traffic, for the stereo whoosh */
extern Game G;extern Hi hi[8];extern u8 hi_new,hi_dirty;
void game_init(void);void game_tick(u16 pad);          /* 30 ticks a second */
void game_view(void);                                   /* build the display list for this instant */
void game_hud(const Game*state,u8*fb,int pitch);const u8*game_palette(int stage);int hi_import(const u8*b);void hi_export(u8*b);
#endif
