#include "object_death_mountain_crater_objects.h"
#include "gfx.h"

#define gCraterSmokeConeTex_WIDTH 32
#define gCraterSmokeConeTex_HEIGHT 32
extern u64 gCraterSmokeConeTex[TEX_LEN(u64, gCraterSmokeConeTex_WIDTH, gCraterSmokeConeTex_HEIGHT, 8)];

Vtx gCraterSmokeConeVtx[] = {
#include "assets/objects/object_death_mountain_crater_objects/gCraterSmokeConeVtx.inc.c"
};

Gfx gCraterSmokeConeDL[30] = {
#include "assets/objects/object_death_mountain_crater_objects/gCraterSmokeConeDL.inc.c"
};

u64 gCraterSmokeConeTex[TEX_LEN(u64, gCraterSmokeConeTex_WIDTH, gCraterSmokeConeTex_HEIGHT, 8)] = {
#include "assets/objects/object_death_mountain_crater_objects/gCraterSmokeConeTex.ia8.inc.c"
};
