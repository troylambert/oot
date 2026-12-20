#include "object_tower_collapse_bars.h"
#include "gfx.h"
#include "tex_len.h"

#define gTowerCollapseBarMetalTex_WIDTH 32
#define gTowerCollapseBarMetalTex_HEIGHT 32
u64 gTowerCollapseBarMetalTex[TEX_LEN(u64, gTowerCollapseBarMetalTex_WIDTH, gTowerCollapseBarMetalTex_HEIGHT, 16)] = {
#include "assets/objects/object_tower_collapse_bars/gTowerCollapseBarMetalTex.rgba16.inc.c"
};

#define gTowerCollapseBarFlameTex_WIDTH 32
#define gTowerCollapseBarFlameTex_HEIGHT 32
u64 gTowerCollapseBarFlameTex[TEX_LEN(u64, gTowerCollapseBarFlameTex_WIDTH, gTowerCollapseBarFlameTex_HEIGHT, 16)] = {
#include "assets/objects/object_tower_collapse_bars/gTowerCollapseBarFlameTex.rgba16.inc.c"
};

Vtx gTowerCollapseBarsVtx[] = {
#include "assets/objects/object_tower_collapse_bars/gTowerCollapseBarsVtx.inc.c"
};

Gfx gTowerCollapseBarsDL[28] = {
#include "assets/objects/object_tower_collapse_bars/gTowerCollapseBarsDL.inc.c"
};
