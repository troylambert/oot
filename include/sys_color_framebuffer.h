#ifndef SYS_COLOR_FRAMEBUFFER_H
#define SYS_COLOR_FRAMEBUFFER_H

#include "ultra64.h"

void SysColorFrameBuffer_Init(s32 n64dd);
void* SysColorFrameBuffer_GetPtr(s32 idx);
void* SysColorFrameBuffer_GetEnd(void);

#endif
