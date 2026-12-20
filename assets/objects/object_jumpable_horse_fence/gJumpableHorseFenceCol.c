#include "object_jumpable_horse_fence.h"
#include "array_count.h"
#include "camera.h"
#include "z_math.h"

BgCamInfo gJumpableHorseFenceBgCamList[] = {
#include "assets/objects/object_jumpable_horse_fence/gJumpableHorseFenceBgCamList.inc.c"
};

SurfaceType gJumpableHorseFenceSurfaceTypes[] = {
#include "assets/objects/object_jumpable_horse_fence/gJumpableHorseFenceSurfaceTypes.inc.c"
};

CollisionPoly gJumpableHorseFencePolyList[] = {
#include "assets/objects/object_jumpable_horse_fence/gJumpableHorseFencePolyList.inc.c"
};

Vec3s gJumpableHorseFenceVtxList[] = {
#include "assets/objects/object_jumpable_horse_fence/gJumpableHorseFenceVtxList.inc.c"
};

CollisionHeader gJumpableHorseFenceCol = {
#include "assets/objects/object_jumpable_horse_fence/gJumpableHorseFenceCol.inc.c"
};
