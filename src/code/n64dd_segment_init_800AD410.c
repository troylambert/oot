#include "ultra64.h"
#include "dma.h"
#include "segment_symbols.h"
#include "n64dd.h"

u8 sN64DDSegmentLoaded;
u8 sN64DDDrivePresent;
u8 sN64DDInitialized;
vu8 sN64DDCommandComplete;
vu8 sN64DDAudioDisabled;

void N64DD_InitSegment(void) {
    if (!sN64DDSegmentLoaded) {
        DMA_REQUEST_SYNC(_n64ddSegmentStart, (uintptr_t)_n64ddSegmentRomStart,
                         _n64ddSegmentRomEnd - _n64ddSegmentRomStart, UNK_FILE, UNK_LINE);
        bzero(_n64ddSegmentBssStart, _n64ddSegmentBssEnd - _n64ddSegmentBssStart);
        sN64DDSegmentLoaded = true;
        sN64DDDrivePresent = func_801C6E80();
        if (sN64DDDrivePresent) {}
    }
}

void N64DD_DeinitSegment(void) {
    if (sN64DDSegmentLoaded && (sN64DDInitialized == 0)) {
        sN64DDSegmentLoaded = false;
    }
}
