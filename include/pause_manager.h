#ifndef PAUSE_MANAGER_H
#define PAUSE_MANAGER_H

#include "ultra64.h"
#include "romfile.h"

struct PlayState;

typedef struct PauseOverlay {
    /* 0x00 */ void* loadedRamAddr;
    /* 0x04 */ RomFile file;
    /* 0x0C */ void* vramStart;
    /* 0x10 */ void* vramEnd;
    /* 0x14 */ u32 offset; // loadedRamAddr - vramStart
    /* 0x18 */ const char* name;
} PauseOverlay; // size = 0x1C

typedef enum PauseOverlayType {
    /* 0 */ PAUSE_OVL_PAUSE_SCREEN,
    /* 1 */ PAUSE_OVL_PLAYER_ACTOR,
    /* 2 */ PAUSE_OVL_MAX
} PauseOverlayType;

void PauseManager_LoadOvl(PauseOverlay* ovl);
void PauseManager_ClearOvl(PauseOverlay* ovl);
void PauseManager_Init(struct PlayState* play);
void PauseManager_Destroy(void);
void* PauseManager_GetRamAddr(void* vram);

extern PauseOverlay gPauseOverlayTable[PAUSE_OVL_MAX];
extern PauseOverlay* gPauseOverlayCur;

void PauseScreenCall_LoadPlayer(void);
void PauseScreenCall_Init(struct PlayState* play);
void PauseScreenCall_Destroy(struct PlayState* play);
void PauseScreenCall_Update(struct PlayState* play);
void PauseScreenCall_Draw(struct PlayState* play);

#endif
