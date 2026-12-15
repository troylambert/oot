#include "file_select.h"
#include "file_select_state.h"

#include "array_count.h"
#include "controller.h"
#include "cutscene.h"
#include "cutscene_viewer.h"
#include "gfx.h"
#include "play_state.h"
#include "save.h"
#include "sequence.h"
#include "sfx.h"
#include "sram.h"
#include "z_lib.h"

typedef struct CutsceneMenuEntry {
    /* 0x00 */ const char* name;
    /* 0x04 */ u16 entrance;
    /* 0x06 */ u8 age;
    /* 0x07 */ u8 time;
    /* 0x08 */ CutsceneData* script;
} CutsceneMenuEntry;

#include "z_file_cutscene_table.inc.c"

#define CUTSCENE_COUNT ARRAY_COUNT(sCutsceneMenuEntries)

#define CUTSCENE_TITLE_X      (-104)
#define CUTSCENE_TITLE_Y      68
#define CUTSCENE_STATUS_X     (-10)
#define CUTSCENE_HINT_X       (-104)
#define CUTSCENE_HINT_Y       57
#define CUTSCENE_FIRST_ROW_Y  42
#define CUTSCENE_ROW_PITCH    9
#define CUTSCENE_VISIBLE_ROWS 12
#define CUTSCENE_ROW_X        (-106)
#define CUTSCENE_GLYPH_WIDTH  6
#define CUTSCENE_GLYPH_HEIGHT 7
#define CUTSCENE_GLYPH_ADVANCE 7

static u8 FileSelect_IsCutsceneAgeTimeFixed(const CutsceneMenuEntry* entry) {
    // These entrance groups are shorter than four layers, so their age and
    // time cannot be changed freely without spilling into the next group.
    return (entry->entrance == ENTR_OUTSIDE_GANONS_CASTLE_0_2) || (entry->entrance == ENTR_HYRULE_CASTLE_0);
}

static s16 FileSelect_GetCutsceneSceneLayer(const CutsceneMenuEntry* entry, s16 age, s16 time) {
    s16 layer;
    s16 i;
    s8 sceneId = gEntranceTable[entry->entrance].sceneId;

    if (age == LINK_AGE_ADULT) {
        layer = time ? SCENE_LAYER_ADULT_NIGHT : SCENE_LAYER_ADULT_DAY;
    } else {
        layer = time ? SCENE_LAYER_CHILD_NIGHT : SCENE_LAYER_CHILD_DAY;
    }

    // Make sure the chosen layer stays within the entry's scene instead of
    // spilling into the next entrance group.
    if (gEntranceTable[entry->entrance + layer].sceneId == sceneId) {
        return layer;
    }

    for (i = 0; i < SCENE_LAYER_CUTSCENE_FIRST; i++) {
        if (gEntranceTable[entry->entrance + i].sceneId == sceneId) {
            return i;
        }
    }

    return SCENE_LAYER_CHILD_DAY;
}

static void FileSelect_InitCutsceneAgeTime(FileSelectState* this) {
    const CutsceneMenuEntry* entry = &sCutsceneMenuEntries[this->cutsceneSelected];

    if (this->cutsceneAge < 0) {
        this->cutsceneAge = entry->age;
    }
    if (this->cutsceneTime < 0) {
        this->cutsceneTime = entry->time;
    }

    // Keep the displayed selection consistent with the layer that will
    // actually be loaded.
    if (entry->entrance == ENTR_OUTSIDE_GANONS_CASTLE_0_2) {
        this->cutsceneAge = LINK_AGE_ADULT;
        this->cutsceneTime = 0;
    } else if (entry->entrance == ENTR_HYRULE_CASTLE_0) {
        this->cutsceneAge = LINK_AGE_CHILD;
        this->cutsceneTime = 0;
    }
}

static void FileSelect_StartCutsceneViewer(FileSelectState* this) {
    const CutsceneMenuEntry* entry = &sCutsceneMenuEntries[this->cutsceneSelected];

    FileSelect_InitCutsceneAgeTime(this);

    gCutsceneViewerLastSelected = this->cutsceneSelected;
    gCutsceneViewerReturnToMenu = true;
    gCutsceneViewerScript = entry->script;
    gCutsceneViewerSceneLayer = FileSelect_GetCutsceneSceneLayer(entry, this->cutsceneAge, this->cutsceneTime);

    SFX_PLAY_CENTERED(NA_SE_SY_FSEL_DECIDE_L);

    // Set up a clean debug save so the cutscene does not depend on file flags.
    gSaveContext.fileNum = 0xFF;
    gSaveContext.save.linkAge = this->cutsceneAge;
    Sram_InitDebugSave();

    gSaveContext.save.entranceIndex = entry->entrance;
    gSaveContext.save.cutsceneIndex = CS_INDEX_NONE;
    gSaveContext.save.dayTime = this->cutsceneTime ? CLOCK_TIME(0, 0) : CLOCK_TIME(12, 0);
    gSaveContext.save.nightFlag = this->cutsceneTime;
    gSaveContext.skyboxTime = gSaveContext.save.dayTime;
    gSaveContext.nextDayTime = NEXT_TIME_NONE;
    gSaveContext.nextTransitionType = TRANS_NEXT_TYPE_DEFAULT;
    gSaveContext.nextCutsceneIndex = NEXT_CS_INDEX_NONE;
    gSaveContext.cutsceneTrigger = 0;
    gSaveContext.chamberCutsceneNum = CHAMBER_CS_FOREST;
    gSaveContext.retainWeatherMode = false;

    gSaveContext.buttonStatus[0] = gSaveContext.buttonStatus[1] = gSaveContext.buttonStatus[2] =
        gSaveContext.buttonStatus[3] = gSaveContext.buttonStatus[4] = BTN_ENABLED;
    gSaveContext.forceRisingButtonAlphas = gSaveContext.nextHudVisibilityMode = gSaveContext.hudVisibilityMode =
        gSaveContext.hudVisibilityModeTimer = gSaveContext.magicCapacity = 0;
    gSaveContext.magicFillTarget = gSaveContext.save.info.playerData.magic;
    gSaveContext.save.info.playerData.magicLevel = gSaveContext.save.info.playerData.magic = 0;
    gSaveContext.save.info.playerData.naviTimer = 0;

    gSaveContext.respawn[RESPAWN_MODE_DOWN].entranceIndex = ENTR_LOAD_OPENING;
    gSaveContext.respawnFlag = 0;
    gSaveContext.seqId = (u8)NA_BGM_DISABLED;
    gSaveContext.natureAmbienceId = 0xFF;
    gSaveContext.showTitleCard = false;
    gSaveContext.dogParams = 0;
    gSaveContext.timerState = TIMER_STATE_OFF;
    gSaveContext.subTimerState = SUBTIMER_STATE_OFF;
    gSaveContext.eventInf[0] = 0;
    gSaveContext.eventInf[1] = 0;
    gSaveContext.eventInf[2] = 0;
    gSaveContext.eventInf[3] = 0;
    gSaveContext.prevHudVisibilityMode = HUD_VISIBILITY_ALL;
    gSaveContext.nayrusLoveTimer = 0;
    gSaveContext.healthAccumulator = 0;
    gSaveContext.magicState = MAGIC_STATE_IDLE;
    gSaveContext.prevMagicState = MAGIC_STATE_IDLE;
    gSaveContext.forcedSeqId = NA_BGM_GENERAL_SFX;

    gSaveContext.gameMode = GAMEMODE_NORMAL;

    SET_NEXT_GAMESTATE(&this->state, Play_Init, PlayState);
    this->state.running = false;
}

static void FileSelect_FormatCutsceneStatus(FileSelectState* this, char* text) {
    const char* part;
    s16 i = 0;

    part = (this->cutsceneAge == LINK_AGE_ADULT) ? "Adult" : "Child";
    while (*part != '\0') {
        text[i++] = *part++;
    }

    text[i++] = ' ';

    part = this->cutsceneTime ? "Night" : "Day";
    while (*part != '\0') {
        text[i++] = *part++;
    }

    text[i] = '\0';
}

void FileSelect_DrawCutsceneMenu(GameState* thisx) {
    FileSelectState* this = (FileSelectState*)thisx;
    s16 i;
    s16 firstVisible;
    s16 lastVisible;
    s16 y;
    u8 red;
    u8 green;
    u8 blue;
    char status[16];

    FileSelect_InitCutsceneAgeTime(this);

    firstVisible = this->cutsceneSelected - (CUTSCENE_VISIBLE_ROWS / 2);
    if (firstVisible < 0) {
        firstVisible = 0;
    }
    if (firstVisible > CUTSCENE_COUNT - CUTSCENE_VISIBLE_ROWS) {
        firstVisible = CUTSCENE_COUNT - CUTSCENE_VISIBLE_ROWS;
    }
    lastVisible = firstVisible + CUTSCENE_VISIBLE_ROWS;
    if (lastVisible > CUTSCENE_COUNT) {
        lastVisible = CUTSCENE_COUNT;
    }

    y = CUTSCENE_FIRST_ROW_Y - ((this->cutsceneSelected - firstVisible) * CUTSCENE_ROW_PITCH);
    FileSelect_DrawMenuRowHighlight(this, y, this->windowAlpha);

    FileSelect_DrawMenuString(this, "Scenes", CUTSCENE_TITLE_X, CUTSCENE_TITLE_Y, 12, 12, 13, 255, 255, 255, 255);

    FileSelect_FormatCutsceneStatus(this, status);
    FileSelect_DrawMenuString(this, status, CUTSCENE_STATUS_X, CUTSCENE_TITLE_Y, 7, 8, 8, 160, 255, 255, 255);
    FileSelect_DrawMenuString(this, "A Play  B Back  L Age  R Time", CUTSCENE_HINT_X, CUTSCENE_HINT_Y,
                              CUTSCENE_GLYPH_WIDTH, CUTSCENE_GLYPH_HEIGHT, CUTSCENE_GLYPH_ADVANCE, 160, 255, 255, 255);

    if (firstVisible > 0) {
        FileSelect_DrawMenuScrollArrow(this, 96, CUTSCENE_FIRST_ROW_Y + 8, 1, this->windowAlpha);
    }
    if (lastVisible < CUTSCENE_COUNT) {
        FileSelect_DrawMenuScrollArrow(this, 96,
                                       CUTSCENE_FIRST_ROW_Y - ((CUTSCENE_VISIBLE_ROWS - 1) * CUTSCENE_ROW_PITCH) - 6, -1,
                                       this->windowAlpha);
    }

    for (i = firstVisible; i < lastVisible; i++) {
        y = CUTSCENE_FIRST_ROW_Y - ((i - firstVisible) * CUTSCENE_ROW_PITCH);

        if (i == this->cutsceneSelected) {
            red = 120;
            green = 255;
            blue = 255;
        } else {
            red = green = blue = 255;
        }

        FileSelect_DrawMenuString(this, sCutsceneMenuEntries[i].name, CUTSCENE_ROW_X, y, CUTSCENE_GLYPH_WIDTH,
                                  CUTSCENE_GLYPH_HEIGHT, CUTSCENE_GLYPH_ADVANCE, red, green, blue, 255);
    }
}

void FileSelect_UpdateCutsceneMenu(GameState* thisx) {
    FileSelectState* this = (FileSelectState*)thisx;
    Input* input = &this->state.input[0];
    s16 oldSelected;

    FileSelect_InitCutsceneAgeTime(this);

    if (CHECK_BTN_ALL(input->press.button, BTN_B)) {
        SFX_PLAY_CENTERED(NA_SE_SY_FSEL_CLOSE);
        this->configMode = CM_CUTSCENE_TO_MAIN;
        return;
    }

    if (CHECK_BTN_ALL(input->press.button, BTN_START) || CHECK_BTN_ALL(input->press.button, BTN_A)) {
        FileSelect_StartCutsceneViewer(this);
        return;
    }

    if (!FileSelect_IsCutsceneAgeTimeFixed(&sCutsceneMenuEntries[this->cutsceneSelected])) {
        if (CHECK_BTN_ALL(input->press.button, BTN_L)) {
            SFX_PLAY_CENTERED(NA_SE_SY_FSEL_CURSOR);
            this->cutsceneAge ^= 1;
            return;
        }

        if (CHECK_BTN_ALL(input->press.button, BTN_R)) {
            SFX_PLAY_CENTERED(NA_SE_SY_FSEL_CURSOR);
            this->cutsceneTime ^= 1;
            return;
        }
    }

    if (ABS(this->stickAdjY) > 30) {
        SFX_PLAY_CENTERED(NA_SE_SY_FSEL_CURSOR);
        oldSelected = this->cutsceneSelected;

        if (this->stickAdjY > 30) {
            this->cutsceneSelected--;
            if (this->cutsceneSelected < 0) {
                this->cutsceneSelected = CUTSCENE_COUNT - 1;
            }
        } else {
            this->cutsceneSelected++;
            if (this->cutsceneSelected >= CUTSCENE_COUNT) {
                this->cutsceneSelected = 0;
            }
        }

        if (this->cutsceneSelected != oldSelected) {
            this->cutsceneAge = -1;
            this->cutsceneTime = -1;
        }
    }
}
