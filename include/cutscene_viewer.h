#ifndef CUTSCENE_VIEWER_H
#define CUTSCENE_VIEWER_H

#include "ultra64.h"

// Cutscene viewer state that must survive the file select overlay being unloaded.
extern void* gCutsceneViewerScript;
extern u8 gCutsceneViewerActive;
extern u8 gCutsceneViewerStarted;
extern s16 gCutsceneViewerTimer;
extern s16 gCutsceneViewerLastSelected;
extern s16 gCutsceneViewerSceneLayer;
extern u8 gCutsceneViewerReturnToMenu;

#endif
