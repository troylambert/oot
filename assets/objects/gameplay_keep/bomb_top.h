#ifndef GAMEPLAY_KEEP_BOMB_TOP_H
#define GAMEPLAY_KEEP_BOMB_TOP_H

#include "tex_len.h"
#include "ultra64.h"

#define gBombTopTex_WIDTH 8
#define gBombTopTex_HEIGHT 8
extern u64 gBombTopTex[TEX_LEN(u64, gBombTopTex_WIDTH, gBombTopTex_HEIGHT, 16)];
extern Vtx gBombTopVtx[];
extern Gfx gBombTopDL[24];

#endif
