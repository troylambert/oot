#include "object_tower_collapse_bars.h"
#include "array_count.h"
#include "camera.h"
#include "z_math.h"

BgCamInfo gTowerCollapseBarsBgCamList[] = {
#include "assets/objects/object_tower_collapse_bars/gTowerCollapseBarsBgCamList.inc.c"
};

SurfaceType gTowerCollapseBarsSurfaceTypes[] = {
#include "assets/objects/object_tower_collapse_bars/gTowerCollapseBarsSurfaceTypes.inc.c"
};

CollisionPoly gTowerCollapseBarsPolyList[] = {
#include "assets/objects/object_tower_collapse_bars/gTowerCollapseBarsPolyList.inc.c"
};

Vec3s gTowerCollapseBarsVtxList[] = {
#include "assets/objects/object_tower_collapse_bars/gTowerCollapseBarsVtxList.inc.c"
};

CollisionHeader gTowerCollapseBarsCol = {
#include "assets/objects/object_tower_collapse_bars/gTowerCollapseBarsCol.inc.c"
};
