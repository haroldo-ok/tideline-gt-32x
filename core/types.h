#ifndef TYPES_H
#define TYPES_H
/* portable fixed-point core: no OS, no float, no pointers in shared data */
typedef unsigned char u8;typedef signed char s8;typedef unsigned short u16;typedef short s16;typedef unsigned int u32;typedef int s32;
#define NPT 14
#define MAXNODE 1088   /* longest stage with its forks; the bake step checks it */
/* course node, 2.2 m apart. x,y,z Q8 metres; cs/sn Q14; u/h Q7 metres, outer left .. outer right */
typedef struct{s32 x,y,z;s16 cs,sn;s16 u[NPT],h[NPT];u8 mat[13];s8 k;s8 g;u8 hw;u16 ofirst;u8 on;u8 dash;u16 mg;}Node;   /* mg bit j: cross-section point j is redundant (flat, same colour) */
typedef struct{s16 org;u16 mesh;}Obj;            /* org: node offset of the model origin */
typedef struct{u8 n,mat,flags,v[8];}Face;          /* flags 1 closed (cull), 2 decal of previous face, 4.. shade */
typedef struct{u16 nv,nf;u32 v,f;u8 ordered;}Mesh; /* v,f: offsets into mverts / mfaces */
typedef struct{u16 n,fork,branch,total;u32 node,obj;const char*name;}Stage;
extern const Node nodes[];extern const Obj objs[];extern const Mesh meshes[];extern const s16 mverts[][3];extern const Face mfaces[];
extern const Stage stages[7];extern const u8 stage_pal[7][256][3];
#define PANOW 1348
extern const u8 pano[7][64][PANOW];extern const u8 glyphrect[40][24];
extern const s16 sintab[1024];
enum{MESH_HERO,MESH_HEROBRK,MESH_HATCH,MESH_VAN,MESH_HATCHLO,MESH_VANLO};
#endif
