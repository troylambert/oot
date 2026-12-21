#include "sys_debug_controller.h"
#include "stdbool.h"
#include "ultra64/ultratypes.h"
#include "padmgr.h"

u32 gIsCtrlr2Valid = false;

void SysDebugController_UpdateController2Validity(void) {
    gIsCtrlr2Valid = (gPadMgr.validCtrlrsMask & 2) != 0;
}

void SysDebugController_ClearController2Validity(void) {
    gIsCtrlr2Valid = false;
}
