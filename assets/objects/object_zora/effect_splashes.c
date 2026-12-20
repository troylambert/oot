#include "object_zora.h"
#include "gfx.h"

#define gZoraSplashesTex_WIDTH 16
#define gZoraSplashesTex_HEIGHT 16
u64 gZoraSplashesTex[TEX_LEN(u64, gZoraSplashesTex_WIDTH, gZoraSplashesTex_HEIGHT, 8)] = {
#include "assets/objects/object_zora/gZoraSplashesTex.i8.inc.c"
};

Vtx gZoraSplashesModelVtx[] = {
#include "assets/objects/object_zora/gZoraSplashesModelVtx.inc.c"
};

Gfx gZoraSplashesMaterialDL[14] = {
#include "assets/objects/object_zora/gZoraSplashesMaterialDL.inc.c"
};

Gfx gZoraSplashesModelDL[3] = {
#include "assets/objects/object_zora/gZoraSplashesModelDL.inc.c"
};
