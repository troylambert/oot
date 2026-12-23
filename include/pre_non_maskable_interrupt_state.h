#ifndef PRE_NON_MASKABLE_INTERRUPT_STATE_H
#define PRE_NON_MASKABLE_INTERRUPT_STATE_H

#include "ultra64.h"
#include "game.h"

typedef struct PreNonMaskableInterruptState {
    /* 0x00 */ GameState state;
    /* 0xA4 */ u32 timer;
    /* 0xA8 */ s32 unk_A8;
} PreNonMaskableInterruptState; // size = 0xAC

void PreNonMaskableInterrupt_Init(GameState* thisx);
void PreNonMaskableInterrupt_Destroy(GameState* thisx);

#endif
