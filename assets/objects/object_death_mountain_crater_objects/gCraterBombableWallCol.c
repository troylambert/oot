#include "object_death_mountain_crater_objects.h"
#include "array_count.h"
#include "camera.h"
#include "z_math.h"

BgCamInfo gCraterBombableWallBgCamList[] = {
#include "assets/objects/object_death_mountain_crater_objects/gCraterBombableWallBgCamList.inc.c"
};

SurfaceType gCraterBombableWallSurfaceTypes[] = {
#include "assets/objects/object_death_mountain_crater_objects/gCraterBombableWallSurfaceTypes.inc.c"
};

CollisionPoly gCraterBombableWallPolyList[] = {
#include "assets/objects/object_death_mountain_crater_objects/gCraterBombableWallPolyList.inc.c"
};

Vec3s gCraterBombableWallVtxList[] = {
#include "assets/objects/object_death_mountain_crater_objects/gCraterBombableWallVtxList.inc.c"
};

CollisionHeader gCraterBombableWallCol = {
#include "assets/objects/object_death_mountain_crater_objects/gCraterBombableWallCol.inc.c"
};
