#include "libc64/malloc.h"
#include "libu64/overlay.h"
#include "printf.h"
#include "terminal.h"
#include "translation.h"
#include "ultra64.h"
#include "z_game_dynamic_link_file_tables.h"

void Overlay_LoadGameState(GameStateOverlay* overlayEntry) {
    if (overlayEntry->loadedRamAddr != NULL) {
        PRINTF(T("既にリンクされています\n", "Already linked\n"));
        return;
    }

    if (overlayEntry->vramStart == NULL) {
        overlayEntry->keepLoaded = 0;
    } else {
        overlayEntry->loadedRamAddr = Overlay_AllocateAndLoad(overlayEntry->file.vromStart, overlayEntry->file.vromEnd,
                                                              overlayEntry->vramStart, overlayEntry->vramEnd);

        if (overlayEntry->loadedRamAddr == NULL) {
            PRINTF(T("ロードに失敗しました\n", "Loading failed\n"));
            return;
        }

        PRINTF_COLOR_GREEN();
        PRINTF("OVL(d):Seg:%08x-%08x Ram:%08x-%08x Off:%08x %s\n", overlayEntry->vramStart, overlayEntry->vramEnd,
               overlayEntry->loadedRamAddr,
               (u32)overlayEntry->loadedRamAddr + (u32)overlayEntry->vramEnd - (u32)overlayEntry->vramStart,
               (u32)overlayEntry->vramStart - (u32)overlayEntry->loadedRamAddr, "");
        PRINTF_RST();

        if (overlayEntry->unusedRelocatedPtr1 != NULL) {
            overlayEntry->unusedRelocatedPtr1 =
                (void*)((u32)overlayEntry->unusedRelocatedPtr1 -
                        (s32)((u32)overlayEntry->vramStart - (u32)overlayEntry->loadedRamAddr));
        } else {
            overlayEntry->unusedRelocatedPtr1 = NULL;
        }

        if (overlayEntry->init != NULL) {
            overlayEntry->init = (void*)((u32)overlayEntry->init -
                                         (s32)((u32)overlayEntry->vramStart - (u32)overlayEntry->loadedRamAddr));
        } else {
            overlayEntry->init = NULL;
        }

        if (overlayEntry->destroy != NULL) {
            overlayEntry->destroy = (void*)((u32)overlayEntry->destroy -
                                            (s32)((u32)overlayEntry->vramStart - (u32)overlayEntry->loadedRamAddr));
        } else {
            overlayEntry->destroy = NULL;
        }

        if (overlayEntry->unusedRelocatedPtr2 != NULL) {
            overlayEntry->unusedRelocatedPtr2 =
                (void*)((u32)overlayEntry->unusedRelocatedPtr2 -
                        (s32)((u32)overlayEntry->vramStart - (u32)overlayEntry->loadedRamAddr));
        } else {
            overlayEntry->unusedRelocatedPtr2 = NULL;
        }

        if (overlayEntry->unusedRelocatedPtr3 != NULL) {
            overlayEntry->unusedRelocatedPtr3 =
                (void*)((u32)overlayEntry->unusedRelocatedPtr3 -
                        (s32)((u32)overlayEntry->vramStart - (u32)overlayEntry->loadedRamAddr));
        } else {
            overlayEntry->unusedRelocatedPtr3 = NULL;
        }

        overlayEntry->keepLoaded = 0;
    }
}

void Overlay_FreeGameState(GameStateOverlay* overlayEntry) {
    if (overlayEntry->loadedRamAddr != NULL) {
        s32 temp = overlayEntry->keepLoaded != 0 ? -1 : 0;

        if (temp == 0) {
            if (overlayEntry->unusedRelocatedPtr1 != NULL) {
                overlayEntry->unusedRelocatedPtr1 =
                    (void*)((u32)overlayEntry->unusedRelocatedPtr1 +
                            (s32)((u32)overlayEntry->vramStart - (u32)overlayEntry->loadedRamAddr));
            } else {
                overlayEntry->unusedRelocatedPtr1 = NULL;
            }

            if (overlayEntry->init != NULL) {
                overlayEntry->init = (void*)((u32)overlayEntry->init +
                                             (s32)((u32)overlayEntry->vramStart - (u32)overlayEntry->loadedRamAddr));
            } else {
                overlayEntry->init = NULL;
            }

            if (overlayEntry->destroy != NULL) {
                overlayEntry->destroy = (void*)((u32)overlayEntry->destroy +
                                                (s32)((u32)overlayEntry->vramStart - (u32)overlayEntry->loadedRamAddr));
            } else {
                overlayEntry->destroy = NULL;
            }

            if (overlayEntry->unusedRelocatedPtr2 != NULL) {
                overlayEntry->unusedRelocatedPtr2 =
                    (void*)((u32)overlayEntry->unusedRelocatedPtr2 +
                            (s32)((u32)overlayEntry->vramStart - (u32)overlayEntry->loadedRamAddr));
            } else {
                overlayEntry->unusedRelocatedPtr2 = NULL;
            }

            if (overlayEntry->unusedRelocatedPtr3 != NULL) {
                overlayEntry->unusedRelocatedPtr3 =
                    (void*)((u32)overlayEntry->unusedRelocatedPtr3 +
                            (s32)((u32)overlayEntry->vramStart - (u32)overlayEntry->loadedRamAddr));
            } else {
                overlayEntry->unusedRelocatedPtr3 = NULL;
            }

            SYSTEM_ARENA_FREE(overlayEntry->loadedRamAddr, "../z_DLF.c", 149);
            overlayEntry->loadedRamAddr = NULL;
        }
    }
}
