#include "libu64/debug.h"
#include "libu64/overlay.h"
#include "array_count.h"
#include "pause_manager.h"
#include "printf.h"
#include "segment_symbols.h"
#include "terminal.h"
#include "translation.h"
#include "play_state.h"

#define PAUSE_OVERLAY(name, nameString) \
    { NULL, ROM_FILE(ovl_##name), _ovl_##name##SegmentStart, _ovl_##name##SegmentEnd, 0, nameString, }

PauseOverlay gPauseOverlayTable[] = {
    PAUSE_OVERLAY(pause_screen, "pause_screen"),
    PAUSE_OVERLAY(player_actor, "player_actor"),
};

void* sPauseAreaPtr = NULL;
PauseOverlay* gPauseOverlayCur = NULL;
u8 gBossMarkState = 0;

void PauseManager_LoadOvl(PauseOverlay* ovl) {
    LOG_UTILS_CHECK_NULL_POINTER("PauseArea_allocp", sPauseAreaPtr, "../z_pause_manager.c", 99);

    ovl->loadedRamAddr = sPauseAreaPtr;
    Overlay_Load(ovl->file.vromStart, ovl->file.vromEnd, ovl->vramStart, ovl->vramEnd, ovl->loadedRamAddr);

    PRINTF_COLOR_GREEN();
    PRINTF("OVL(k):Seg:%08x-%08x Ram:%08x-%08x Off:%08x %s\n", ovl->vramStart, ovl->vramEnd, ovl->loadedRamAddr,
           (uintptr_t)ovl->loadedRamAddr + (uintptr_t)ovl->vramEnd - (uintptr_t)ovl->vramStart,
           (uintptr_t)ovl->vramStart - (uintptr_t)ovl->loadedRamAddr, ovl->name);
    PRINTF_RST();

    ovl->offset = (uintptr_t)ovl->loadedRamAddr - (uintptr_t)ovl->vramStart;
    gPauseOverlayCur = ovl;
}

void PauseManager_ClearOvl(PauseOverlay* ovl) {
    if (ovl->loadedRamAddr != NULL) {
        ovl->offset = 0;
        bzero(ovl->loadedRamAddr, (uintptr_t)ovl->vramEnd - (uintptr_t)ovl->vramStart);
        ovl->loadedRamAddr = NULL;
        gPauseOverlayCur = NULL;
    }
}

void PauseManager_Init(PlayState* play) {
    s32 largestSize = 0;
    s32 size;
    u32 i;

    for (i = 0; i < ARRAY_COUNT(gPauseOverlayTable); i++) {
        size = (uintptr_t)gPauseOverlayTable[i].vramEnd - (uintptr_t)gPauseOverlayTable[i].vramStart;
        if (size > largestSize) {
            largestSize = size;
        }
    }

    PRINTF_COLOR_GREEN();
    PRINTF(T("PauseArea の最大サイズは %d バイトを確保します\n", "The maximum size of PauseArea is %d bytes\n"),
           largestSize);
    PRINTF_RST();

    sPauseAreaPtr = GAME_STATE_ALLOC(&play->state, largestSize, "../z_pause_manager.c", 150);
    LOG_UTILS_CHECK_NULL_POINTER("PauseArea_allocp", sPauseAreaPtr, "../z_pause_manager.c", 151);

    PRINTF_COLOR_GREEN();
    PRINTF("PauseArea %08x - %08x\n", sPauseAreaPtr, (uintptr_t)sPauseAreaPtr + largestSize);
    PRINTF_RST();

    gPauseOverlayCur = NULL;
}

void PauseManager_Destroy(void) {
    if (gPauseOverlayCur != NULL) {
        PauseManager_ClearOvl(gPauseOverlayCur);
        gPauseOverlayCur = NULL;
    }

    sPauseAreaPtr = NULL;
}

// NOTE: this function looks messed up and probably doesn't work how it was intended to
void* PauseManager_GetRamAddr(void* vram) {
    PauseOverlay* iter = gPauseOverlayCur;
    PauseOverlay* ovl = iter;

    if (ovl == NULL) {
        u32 i;

        iter = &gPauseOverlayTable[0];
        for (i = 0; i < ARRAY_COUNT(gPauseOverlayTable); i++) {
            if (((uintptr_t)vram >= (uintptr_t)iter->vramStart) && ((uintptr_t)iter->vramEnd >= (uintptr_t)vram)) {
                PauseManager_LoadOvl(iter);
                ovl = iter;
                goto PauseManager_GetRamAddr_end;
            }
            //! @bug Probably missing iter++ here
        }

        PRINTF(T("異常\n", "Abnormal\n"));
        return NULL;
    }

PauseManager_GetRamAddr_end:
    if ((ovl == NULL) || ((uintptr_t)vram < (uintptr_t)ovl->vramStart) ||
        ((uintptr_t)vram >= (uintptr_t)ovl->vramEnd)) {
        return NULL;
    }

    return (void*)((uintptr_t)vram + ovl->offset);
}
