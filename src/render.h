#ifndef RENDER_H
#define RENDER_H
#include "types.h"
#include "level.h"
#define FOC 180
#define WATER_Y 0
extern u16 *fb; extern int fast;                 /* fast = pixel doppi in orizzontale */
extern s32 camx,camy,camz; extern u32 animt;
void view_set(s32 x,s32 y,s32 z,int yaw,int pitch);
/* oggetti dinamici, da registrare prima di render_world */
enum { O_SPR, O_SHADOW, O_BRIDGE };
typedef struct { s32 x,y,z,ay; const u8*img; s16 w,h,ox,oy; s32 scale; u8 type,snap; s16 next,clip; } Obj;   /* ay = quota di riferimento per l'ordine */
void obj_add(const Obj*o);
extern int bridge_yaw;
void render_world(void); void render_init(void);
extern u32 st_poly,st_span;
#endif
