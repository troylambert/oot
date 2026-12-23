#include "pre_non_maskable_interrupt_buffer.h"

#define COLD_RESET 0
#define NMI 1

void PreNonMaskableInterruptBuffer_Init(PreNonMaskableInterruptBuffer* this) {
    this->resetting = false;

    if (osResetType == COLD_RESET) {
        this->resetCount = 0;
        this->duration = 0;
    } else {
        this->resetCount++;
        this->duration += this->resetTime;
    }

    this->resetTime = 0;
}

void PreNonMaskableInterruptBuffer_SetReset(PreNonMaskableInterruptBuffer* this) {
    this->resetting = true;
    this->resetTime = osGetTime();
}

u32 PreNonMaskableInterruptBuffer_IsResetting(PreNonMaskableInterruptBuffer* this) {
    return this->resetting;
}
