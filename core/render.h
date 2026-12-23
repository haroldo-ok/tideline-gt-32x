#ifndef RENDER_H
#define RENDER_H
#include "types.h"
#ifdef MARS
/* SH-2: 32x32->64 multiply keeping the middle word, and the on-chip divider (39 cycles) */
static inline s32 F16(s32 a,s32 b){s32 h,l;__asm__("dmuls.l %2,%3\n\tsts mach,%0\n\tsts macl,%1\n\txtrct %0,%1":"=&r"(h),"=&r"(l):"r"(a),"r"(b):"mach","macl");return l;}
#define DIVGO(a,b) (*(volatile s32*)0xFFFFFF00=(b),*(volatile s32*)0xFFFFFF04=(a))   /* start now ... */
#define DIVGET(a,b) (*(volatile s32*)0xFFFFFF04)                                /* ... collect later */
static inline s32 DIV(s32 a,s32 b){volatile s32*d=(volatile s32*)0xFFFFFF00;d[0]=b;d[1]=a;return d[1];}
#else
static inline s32 F16(s32 a,s32 b){return (s32)(((long long)a*b)>>16);}
static inline s32 DIV(s32 a,s32 b){return a/b;}
#define DIVGO(a,b)
#define DIVGET(a,b) ((a)/(b))
#endif
#define SW 320
#define SH 224
#define MAXPOLY 1500
#define MAXPT 7000
/* One frame is transformed once into this list, then filled in horizontal bands.
   Bands never touch the same pixels, so each SH-2 can take one with no locking. */
typedef struct{u16 pt;u8 n,col,lo,hi;}Poly;               /* lo..hi: rows touched, for quick band rejection */
#define BSH 5                 /* log2 rows per band */
#define NBAND (SH>>BSH)
#define BCAP 1100
typedef struct{Poly p[MAXPOLY];u16 bn[NBAND],bl[NBAND][BCAP];   /* per band: polygons in painter's order */
  s16 xy[MAXPT][2];int np,nxy,dropped;int hor,cover;int panx;int stage;}DList; /* cover: rows from here down are hidden by terrain, skip the ground fill */
typedef struct{s32 x,y,z;}V3;
typedef struct{s32 x,y,z;s32 cs,sn;int hor;int heading;}Cam;
typedef struct{int idx;s32 u;int yaw;u8 mesh,branch,recol,on;s16 hop;}Car;    /* idx Q8 node position, u Q8 metres */
extern DList dls[2];extern DList*volatile dlp;extern Cam cam;extern int detail;  /* detail 0 best .. 3 */
#define dl (*dlp)
const Node*node_at(int stage,int b,int i);
void view_course(int stage,int branch,int idx,s32 u,int roll,Car*cars,int ncars,Car*hero,int eye);
void draw_player(int stage,const Car*c);
void puff(int stage,int branch,int idx,s32 u,s32 h,int r,int col);
void fill_band(const DList*L,u8*fb,int pitch,int band);
/* 2D, drawn after the bands */
void gtext(u8*fb,int pitch,int x,int y,const char*s,int sc,int col);
void gctext(u8*fb,int pitch,int y,const char*s,int sc,int col);
void grect(u8*fb,int pitch,int x,int y,int w,int h,int col);
void gdim(u8*fb,int pitch,int x,int y,int w,int h);
void glogo(u8*fb,int pitch,int x,int y,const char*s,int sc,int col,int side);
#endif
