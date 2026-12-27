#ifndef GAME_H
#define GAME_H
#include "types.h"
#include "level.h"
#define Q(v) ((s32)((v)*4096))      /* posizioni e velocita' in 20.12 */
enum { K_A=1,K_B=2,K_SEL=4,K_START=8,K_RIGHT=16,K_LEFT=32,K_UP=64,K_DOWN=128,K_R=256,K_L=512 };
enum { ST_GROUND,ST_AIR,ST_SWIM,ST_HANG,ST_CLIMB,ST_CANNON,ST_JOY };
enum { AIR_JUMP,AIR_FLIP,AIR_LONG,AIR_WALL,AIR_FALL,AIR_FLY };
enum { EV_JUMP=1,EV_FLIP=2,EV_RUBY=4,EV_KEY=8,EV_LAND=16,EV_SPLASH=32,EV_CANNON=64,EV_WARP=128,EV_SPIN=256,EV_WALL=512,EV_ALL=1024 };
typedef struct {
  s32 x,y,z,vy,sp; int ang,st,air,t,landT,coyote,dbl,spin,crouch,walk; int wallT; s32 wnx,wnz; s32 floory; int slide;
  int camyaw; s32 camy; int cyaw,cel; int warpT,warpOff; u32 time; u16 rubies; u8 keys; int nr,nk; int joyKey; int ev; int brt; int msg,msgT; int runT;
  s32 cx0,cy0,cz0;
} Game;
extern int bridge_yaw;
void game_reset(Game*); void game_step(Game*,int keys,int pressed);
s32 find_floor(s32 x,s32 y,s32 z,int*poly);        /* 24.8; -U(100) se non c'e' */
int raycast(const s32*a,const s32*b);               /* frazione libera 0..4096 lungo a->b */
#endif
