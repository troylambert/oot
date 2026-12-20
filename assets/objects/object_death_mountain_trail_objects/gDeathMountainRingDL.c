#include "object_death_mountain_trail_objects.h"
#include "gfx.h"
#include "tex_len.h"

#define gDeathMountainRingTex_WIDTH 32
#define gDeathMountainRingTex_HEIGHT 32
u64 gDeathMountainRingTex[TEX_LEN(u64, gDeathMountainRingTex_WIDTH, gDeathMountainRingTex_HEIGHT, 16)] = {
#include "assets/objects/object_death_mountain_trail_objects/gDeathMountainRingTex.ia16.inc.c"
};

Vtx gDeathMountainRingVtx[] = {
#include "assets/objects/object_death_mountain_trail_objects/gDeathMountainRingVtx.inc.c"
};

Gfx gDeathMountainRingDL[18] = {
#include "assets/objects/object_death_mountain_trail_objects/gDeathMountainRingDL.inc.c"
};
