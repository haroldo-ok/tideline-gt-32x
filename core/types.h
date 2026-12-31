#ifndef TYPES_H
#define TYPES_H
/* portable fixed-point core: no OS, no float, no pointers in shared data */
typedef unsigned char u8;typedef signed char s8;typedef unsigned short u16;typedef short s16;typedef unsigned int u32;typedef int s32;
#define NPT 14
#define MAXNODE 1088   /* longest stage with its forks; the bake step checks it */
/* course node, 2.2 m apart. x,y,z Q8 metres; cs/sn Q14; u/h Q7 metres, outer left .. outer right */
typedef struct{s32 x,y,z;s16 cs,sn;s16 u[NPT],h[NPT];u8 mat[13];s8 k;s8 g;u8 hw;u16 ofirst;u8 on;u8 dash;u16 mg;}Node;   /* mg bit j: cross-section point j is redundant (flat, same colour) */
typedef struct{s16 u,h;u8 mesh,org;}Obj;         /* u,h Q7 metres from the road centre; org: node offset of the origin, 16 mirrored */
typedef struct{u8 n,mat,flags,v[8];}Face;          /* mat: 0-31 ground, 32-191 model colour, 192- car paint; flags 1 one-sided, 4 second vertex window */
/* a mesh has no sort order of its own: for 3 distances x 16 directions the bake step worked out which faces show and how to paint them */
typedef struct{u16 win,nv,pad,sh;u32 v,f,ord;u32 tab;}Mesh; /* v,f,ord,tab: offsets into mverts, mfaces, mord, mtab */
typedef struct{s16 x,z,yaw,mesh;}Prop;
typedef struct{u16 n,fork,branch,total;u32 node;const char*name;}Stage;
extern const Node nodes[];extern const Obj objs[];extern const Mesh meshes[];extern const s16 mverts[][3];extern const Face mfaces[];
extern const Stage stages[8];extern const s16 spans[][3];extern const Prop props_a[],props_b[];
#include "../gen/meshid.h"
extern const u8 stage_pal[NTHEME][256][3],lut[NTHEME][5][192],mat_white;   /* themes: 8 courses, route map, two endings */
#define PANOW 512
#define PANOH 112
extern const u8 pano[8][PANOH][PANOW];extern const u8 glyphrect[41][24];extern const u8 mord[];extern const u16 mtab[][2];
extern const s16 sintab[1024];
/* fixed colours */
enum{C_WHITE=1,C_YEL,C_RED,C_MINT,C_BLACK=8,C_DRED,C_SMOKE,C_SMOKE2,C_ORANGE,C_GREY,C_NAVY,C_PINK};
#endif
