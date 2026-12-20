#include "bomb_top.h"
#include "gfx.h"

u64 gBombTopTex[TEX_LEN(u64, gBombTopTex_WIDTH, gBombTopTex_HEIGHT, 16)] = {
#include "assets/objects/gameplay_keep/gBombTopTex.rgba16.inc.c"
};

Vtx gBombTopVtx[] = {
#include "assets/objects/gameplay_keep/gBombTopVtx.inc.c"
};

Gfx gBombTopDL[24] = {
#include "assets/objects/gameplay_keep/gBombTopDL.inc.c"
};
