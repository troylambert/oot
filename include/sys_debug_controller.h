#ifndef SYS_DEBUG_CONTROLLER_H
#define SYS_DEBUG_CONTROLLER_H

#include "ultra64/ultratypes.h"

#if DEBUG_FEATURES
extern u32 gIsCtrlr2Valid;

void SysDebugController_UpdateController2Validity(void);
void SysDebugController_ClearController2Validity(void);
#endif

#endif
