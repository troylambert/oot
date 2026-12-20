#include "heart_piece_and_container_model.h"
#include "rupee.h"
#include "rupee_light_red_tex.h"
#include "hilite_textures.h"
#include "gfx.h"

Vtx gHeartPieceExteriorVtx[] = {
#include "assets/objects/gameplay_keep/gHeartPieceExteriorVtx.inc.c"
};

Vtx gHeartContainerInteriorVtx[] = {
#include "assets/objects/gameplay_keep/gHeartContainerInteriorVtx.inc.c"
};

Gfx gHeartPieceExteriorDL[39] = {
#include "assets/objects/gameplay_keep/gHeartPieceExteriorDL.inc.c"
};

Gfx gHeartContainerInteriorDL[33] = {
#include "assets/objects/gameplay_keep/gHeartContainerInteriorDL.inc.c"
};
