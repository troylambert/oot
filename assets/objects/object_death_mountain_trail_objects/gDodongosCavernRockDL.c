#include "object_death_mountain_trail_objects.h"
#include "gfx.h"
#include "tex_len.h"

#define gDodongosCavernRockTex_WIDTH 64
#define gDodongosCavernRockTex_HEIGHT 64
u64 gDodongosCavernRockTex[TEX_LEN(u64, gDodongosCavernRockTex_WIDTH, gDodongosCavernRockTex_HEIGHT, 4)] = {
#include "assets/objects/object_death_mountain_trail_objects/gDodongosCavernRockTex.i4.inc.c"
};

Vtx gDodongosCavernRockVtx[] = {
#include "assets/objects/object_death_mountain_trail_objects/gDodongosCavernRockVtx.inc.c"
};

Vtx gDodongosCavernRock2Vtx[] = {
#include "assets/objects/object_death_mountain_trail_objects/gDodongosCavernRock2Vtx.inc.c"
};

Gfx gDodongosCavernRockDL[32] = {
#include "assets/objects/object_death_mountain_trail_objects/gDodongosCavernRockDL.inc.c"
};

Gfx gDodongosCavernRock2DL[4] = {
#include "assets/objects/object_death_mountain_trail_objects/gDodongosCavernRock2DL.inc.c"
};

Gfx gDodongosCavernRock3DL[2] = {
#include "assets/objects/object_death_mountain_trail_objects/gDodongosCavernRock3DL.inc.c"
};
