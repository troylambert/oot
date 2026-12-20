#include "object_lon_lon_ranch_objects.h"
#include "array_count.h"
#include "camera.h"
#include "z_math.h"

BgCamInfo gLonLonCorralFenceBgCamList[] = {
#include "assets/objects/object_lon_lon_ranch_objects/gLonLonCorralFenceBgCamList.inc.c"
};

SurfaceType gLonLonCorralFenceSurfaceTypes[] = {
#include "assets/objects/object_lon_lon_ranch_objects/gLonLonCorralFenceSurfaceTypes.inc.c"
};

CollisionPoly gLonLonCorralFencePolyList[] = {
#include "assets/objects/object_lon_lon_ranch_objects/gLonLonCorralFencePolyList.inc.c"
};

Vec3s gLonLonCorralFenceVtxList[] = {
#include "assets/objects/object_lon_lon_ranch_objects/gLonLonCorralFenceVtxList.inc.c"
};

CollisionHeader gLonLonCorralFenceCol = {
#include "assets/objects/object_lon_lon_ranch_objects/gLonLonCorralFenceCol.inc.c"
};
