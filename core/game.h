#ifndef GAME_H
#define GAME_H
#include "render.h"
enum{K_UP=1,K_DOWN=2,K_LEFT=4,K_RIGHT=8,K_B=16,K_C=32,K_A=64,K_START=128};
enum{SFX_NONE,SFX_SKID,SFX_HIT,SFX_ROUGH};
enum{S_TITLE=1,S_RACE=2,S_RESULT=5,S_MUSIC=6,S_ENTRY=7,S_TABLE=8,S_MODE=9,S_MAP=10,S_CARS=11,S_END=12,S_TIMES=13};
enum{M_TOUR,M_DUEL,M_TIME};
#define TN 7
typedef struct{int d;s16 x;u8 v,kind,col;s16 dx;}Tr;       /* kind: 0 hatch 1 van 2 truck 3 bus 4 motorbike 5 Marlow */
typedef struct{char n[3];u8 route;u16 score,secs;}Hi;      /* route: bits 0-2 right turns, 4-5 forks passed, 6-7 level: 0 normal 1 easy 2 hard */
typedef struct{ /* everything a test or the sound driver needs to see */
  u8 state,leg,stage,clip,pose,drift,offroad,finished,timer,boost,shake,demo,demo_route,forks,track,cur,paused,count,msg_t,fade,brake;
  u8 mode,level,course,car,gm,gl,cars,combo,combo_t,best_combo,drift_n,rwin,rlt,next,newbest;   /* mode, level: chosen in the menus; gm, gl: of the race being run */
  int rgap,rlane,fgap;u32 rspd;
  int pos,posf,carx,steer,lane;u32 speed,score,ticks,race_ticks,total_t;u16 timer_f,overs,close_calls,hits;u8 route[4];u16 keys,press;const char*msg;Tr tr[TN];
  /* sound requests: song -1 = none, 0..5; beep_seq/sfx_seq change on every new request */
  s8 song;u8 song_seq,sfx,sfx_seq,beep_p,beep_t,beep_seq,eng_on;u16 eng_per;s8 pass_pan;u8 pass_vol;}Game;   /* pass_*: nearest traffic, for the stereo whoosh */
extern Game G;extern Hi hi[8];extern u8 hi_new,hi_dirty;extern u16 ta[8];                /* ta: best time per course, 1/60 s */
#define SAVESZ 96
void game_init(void);void game_tick(u16 pad);          /* 30 ticks a second */
void game_view(void);                                   /* build the display list for this instant */
void game_hud(const Game*state,u8*fb,int pitch);const u8*game_palette(int theme);const u8*car_paint(int car);
int save_import(const u8*b);void save_export(u8*b);   /* import: 1 when every part was sound; parts that are not are reset */
#endif
