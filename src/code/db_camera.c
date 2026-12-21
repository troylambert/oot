#include "libu64/gfxprint.h"
#include "array_count.h"
#include "attributes.h"
#include "controller.h"
#include "db_camera.h"
#include "debug_arena.h"
#include "letterbox.h"
#include "mempak.h"
#include "printf.h"
#include "regs.h"
#include "sfx.h"
#include "stack_pad.h"
#include "z_lib.h"
#include "camera.h"
#include "cutscene.h"
#include "cutscene_spline.h"
#include "debug.h"
#include "debug_display.h"
#include "olib.h"
#include "play_state.h"
#include "save.h"

#define DEBUG_CAM_CONTROLLER_PORT 2

static PlayState* sPlay;

// TODO: cleanup these arrays and UB access
// NOTE: Several arrays here are intentionally indexed past their end to access adjacent
// string pointers (e.g. sDebugCamTextKeyframe[7], [8], [41] and [32 + actionIdx]).
// Keep those expressions intact unless the layout/UB access is cleaned up as a whole.
char* sDebugCamTextKeyframe[] = { GFXP_KATAKANA "ｷ-ﾌﾚ-ﾑ" GFXP_HIRAGANA "ｶﾞ" };
char* sDebugCamTextNotEnough = GFXP_HIRAGANA "ﾀﾘﾏｾﾝ｡";
char* sDebugCamTextCannotPlay = GFXP_HIRAGANA "ｻｲｾｲﾃﾞｷﾏｾﾝ";
char* sDebugCamTextPlaybackEnd = GFXP_HIRAGANA "ｻｲｾｲｼｭｳﾘｮｳ";
char* sDebugCamTextPlaying = GFXP_HIRAGANA "ｻｲｾｲﾁｭｳ!";

char* sDebugCamTextDemoCameraTool = "DEMO CAMERA TOOL";
char* sDebugCamPointCountText[] = { GFXP_HIRAGANA "ﾓｳﾊｲﾘﾏｾﾝ", GFXP_HIRAGANA "ﾄｳﾛｸ   ﾃﾝﾒ", GFXP_HIRAGANA "ﾍﾝｺｳ   /  " };
char* sDebugCamTextArrowsRight = ">            >";
char* sDebugCamTextArrowsLeft = "<            <";
char* sDebugCamTextSelectionArrows = "<          >";
char* sDebugCamTextPlayer = GFXP_KATAKANA "*ﾌﾟﾚｲﾔ-*";
char* sDebugCamTextModeRelative = GFXP_KATAKANA "Eﾓ-ﾄﾞ" GFXP_HIRAGANA " ｿｳﾀｲ";
char* sDebugCamTextModes[] = { GFXP_KATAKANA "Eﾓ-ﾄﾞ" GFXP_HIRAGANA "ｾﾞｯﾀｲ", GFXP_HIRAGANA "ｶﾞﾒﾝ" GFXP_KATAKANA "   ﾃﾞﾓ",
                       GFXP_HIRAGANA "ｶﾞﾒﾝ   ﾌﾂｳ" };
char* sDebugCamTextMaxTime[] = { GFXP_HIRAGANA "Pｼﾞｶﾝ  MAX", GFXP_KATAKANA "ﾘﾝｸ" GFXP_HIRAGANA "    ｷｵｸ",
                       GFXP_KATAKANA "ﾘﾝｸ" GFXP_HIRAGANA "     ﾑｼ" };
char* sDebugCamTextLookAtPos = GFXP_HIRAGANA "*ﾐﾃﾙｲﾁ*";
char* sDebugCamTextCameraPos = GFXP_KATAKANA "*ｶﾒﾗ" GFXP_HIRAGANA "ｲﾁ*";
char* sDebugCamTextDebugCamera = "DEBUG CAMERA";
char* sDebugCamTextCenterLock = GFXP_KATAKANA "ｾﾝﾀ-/ﾛｯｸ";
char* sDebugCamTextCenterFree = GFXP_KATAKANA "ｾﾝﾀ-/ﾌﾘ-";

char* sDebugCamTextDemoControl = "DEMO CONTROL";
char* sDebugCamTextOutOfMemory = GFXP_KATAKANA "ﾒﾓﾘ" GFXP_HIRAGANA "ｶﾞﾀﾘﾏｾﾝ";
char* sDebugCamTextPlayIndicator = "p";
char* sDebugCamActionKeyText[] = { "e", "s", "l", "c" };

char* sDebugCamTextMempak[] = { GFXP_KATAKANA "ﾒﾓﾘﾊﾟｯｸ" }; // "Mempak"
char* sDebugCamTextSave = GFXP_KATAKANA "ｾｰﾌﾞ";          // "Save"
char* sDebugCamTextLoad = GFXP_KATAKANA "ﾛｰﾄﾞ";          // "Load"
char* sDebugCamTextClear = GFXP_KATAKANA "ｸﾘｱ-";          // "Clear"
char* sDebugCamTextDontRemove = GFXP_HIRAGANA "ｦﾇｶﾅｲﾃﾞﾈ";

char* sDebugCamTextFreeBytes = "FREE      BYTE";
char* sDebugCamTextNeedBytes = "NEED      BYTE";
char* sDebugCamTextMemoryPack = GFXP_KATAKANA "*ﾒﾓﾘ-ﾊﾟｯｸ*";
char* sDebugCamTextCannotFind = GFXP_HIRAGANA "ｦﾐﾂｹﾗﾚﾏｾﾝ";
char* sDebugCamTextFile = GFXP_KATAKANA "ﾌｧｲﾙ " GFXP_HIRAGANA "ｦ";
char* sDebugCamTextConfirm[] = { GFXP_HIRAGANA "ｼﾃﾓｲｲﾃﾞｽｶ?", GFXP_HIRAGANA "ｹﾞﾝｻﾞｲﾍﾝｼｭｳﾁｭｳﾉ",
                       GFXP_KATAKANA "ﾌｧｲﾙ" GFXP_HIRAGANA "ﾊﾊｷｻﾚﾏｽ" };
char* sDebugCamTextYes = GFXP_HIRAGANA "ﾊｲ";
char* sDebugCamTextNo = GFXP_HIRAGANA "ｲｲｴ";
char* sDebugCamTextInProgress[] = { GFXP_HIRAGANA "ｼﾃｲﾏｽ", GFXP_HIRAGANA "ｳﾜｶﾞｷ" };
char* sDebugCamTextDone = GFXP_HIRAGANA "ｼﾏｼﾀ";
char* sDebugCamTextUsedBytes = "USE       BYTE";
char* sDebugCamTextFailed = GFXP_HIRAGANA "ﾆｼｯﾊﾟｲ";

char* sDebugCamTextModeFixed = GFXP_KATAKANA "Eﾓ-ﾄﾞ" GFXP_HIRAGANA "  ｺﾃｲ";
char sDebugCamTextFrame[] = GFXP_KATAKANA "ﾌﾚ-ﾑ       ";
char sDebugCamTextKey[] = GFXP_KATAKANA "ｷ-   /   ";
char sDebugCamTextCenterPoint[] = GFXP_HIRAGANA "(ｾﾝﾀ-ﾃﾝ)\0\0\0\0\0";
char sDebugCamTextOrigin[] = GFXP_HIRAGANA "(ｹﾞﾝﾃﾝ)\0\0\0\0\0\0";
char sDebugCamTextPlayerPos[] = GFXP_KATAKANA "(ﾌﾟﾚｲﾔ-)\0\0\0\0\0";
char sDebugCamTextAlignment[] = GFXP_HIRAGANA "(ｲﾁｱﾜｾ)\0\0\0\0\0\0";
char sDebugCamTextSettings[] = GFXP_HIRAGANA "(ｾｯﾃｲ)\0\0\0\0\0\0\0\0";
char sDebugCamTextSwitch[] = GFXP_HIRAGANA "(ｷｬｯｶﾝ)\0\0\0\0\0\0";
char sDebugCamTextPointNumber[] = GFXP_KATAKANA "ﾎﾟｲﾝﾄNo.  \0\0\0";
char sDebugCamTextViewAngle[] = GFXP_HIRAGANA "ｶﾞｶｸ    \0\0\0";
char sDebugCamTextFrameCount[] = GFXP_KATAKANA "Nﾌﾚ-ﾑ   \0\0\0\0";
char sDebugCamTextRoll[] = GFXP_HIRAGANA "Zｶｲﾃﾝ   \0\0\0";
char sDebugCamTextMode[] = GFXP_KATAKANA "ﾓ-ﾄﾞ    \0\0\0\0";
char sDebugCamTextCenter[] = "  R" GFXP_HIRAGANA "ﾁｭｳｼﾝ  \0\0\0";

char sDebugCamTextPlayTime[] = GFXP_HIRAGANA "Pｼﾞｶﾝ       \0\0";
char sDebugCamTextDistance[] = GFXP_HIRAGANA "ｷｮﾘ       \0";
char sDebugCamTextXRotation[] = GFXP_HIRAGANA "Xｶｲﾃﾝ       \0\0";
char sDebugCamTextYRotation[] = GFXP_HIRAGANA "Yｶｲﾃﾝ       \0\0";

#define ACTION_E 0
#define ACTION_SAVE 1
#define ACTION_LOAD 2
#define ACTION_CLEAR 3

#define MENU_INFO 0
#define MENU_CALLBACK 1
#define MENU_SUCCESS 2
#define MENU_ERROR 9

#define DEMO_CTRL_MENU(actionIdx, menuIdx) (actionIdx * 100 + menuIdx)

s32 DebugCamera_SaveCallback(char* c);
s32 DebugCamera_LoadCallback(char* c);
s32 DebugCamera_ClearCallback(char* c);
s32 DebugCamera_UpdateDemoControl(DebugCam* debugCam, Camera* cam);

static DebugCam* sDebugCamPtr;
static s16 sCurrentCutIdx;
static DebugCamAnim sDebugCamAnim;

Vec3f DebugCamera_AddVecGeoToVec3f(Vec3f* a, VecGeo* geo) {
    Vec3f sum;
    Vec3f b = OLib_VecGeoToVec3f(geo);

    sum.x = a->x + b.x;
    sum.y = a->y + b.y;
    sum.z = a->z + b.z;

    return sum;
}

/**
 * Calculates a new Up vector from the pitch, yaw, roll
 */
Vec3f DebugCamera_CalcUpFromPitchYawRoll(s16 pitch, s16 yaw, s16 roll) {
    f32 sinP = Math_SinS(pitch);
    f32 cosP = Math_CosS(pitch);
    f32 sinY = Math_SinS(yaw);
    f32 cosY = Math_CosS(yaw);
    f32 sinR = Math_SinS(-roll);
    f32 cosR = Math_CosS(-roll);
    Vec3f up;
    Vec3f baseUp;
    Vec3f u;
    Vec3f rollMtxRow1;
    Vec3f rollMtxRow2;
    Vec3f rollMtxRow3;

    // Axis to roll around
    u.x = cosP * sinY;
    u.y = sinP;
    u.z = cosP * cosY;

    // Up without roll
    baseUp.x = -sinP * sinY;
    baseUp.y = cosP;
    baseUp.z = -sinP * cosY;

    // Matrix to apply the roll to the Up vector without roll
    rollMtxRow1.x = ((1.0f - SQ(u.x)) * cosR) + SQ(u.x);
    rollMtxRow1.y = ((1.0f - cosR) * (u.x * u.y)) - (u.z * sinR);
    rollMtxRow1.z = ((1.0f - cosR) * (u.z * u.x)) + (u.y * sinR);

    rollMtxRow2.x = ((1.0f - cosR) * (u.x * u.y)) + (u.z * sinR);
    rollMtxRow2.y = ((1.0f - SQ(u.y)) * cosR) + SQ(u.y);
    rollMtxRow2.z = ((1.0f - cosR) * (u.y * u.z)) - (u.x * sinR);

    rollMtxRow3.x = ((1.0f - cosR) * (u.z * u.x)) - (u.y * sinR);
    rollMtxRow3.y = ((1.0f - cosR) * (u.y * u.z)) + (u.x * sinR);
    rollMtxRow3.z = ((1.0f - SQ(u.z)) * cosR) + SQ(u.z);

    // rollMtx * baseUp
    up.x = DOTXYZ(baseUp, rollMtxRow1);
    up.y = DOTXYZ(baseUp, rollMtxRow2);
    up.z = DOTXYZ(baseUp, rollMtxRow3);

    return up;
}

char* DebugCamera_SetTextValue(s16 value, char* str, u8 endIdx) {
    char* strIter;
    char sign;

    strIter = str + (s32)endIdx - 1;
    str[endIdx] = '\0';

    if (value >= 0) {
        sign = ' ';
    } else {
        sign = '-';
        value = -value;
    }

    do {

        // clang-format off
        *strIter-- = (value % 10) + '0'; value /= 10;
        // clang-format on

    } while (value != 0);

    if (sign == '-') {
        *strIter-- = sign;
    }

    while (strIter >= str) {
        *str++ = ' ';
    }

    return strIter;
}

void DebugCamera_Vec3SToF(Vec3s* in, Vec3f* out) {
    out->x = in->x;
    out->y = in->y;
    out->z = in->z;
}

void DebugCamera_Vec3FToS(Vec3f* in, Vec3s* out) {
    out->x = in->x;
    out->y = in->y;
    out->z = in->z;
}

void DebugCamera_CopyVec3f(Vec3f* in, Vec3f* out) {
    out->x = in->x;
    out->y = in->y;
    out->z = in->z;
}

void DebugCamera_CutscenePointPosToVec3f(Vec3s* in, Vec3f* out) {
    out->x = in->x;
    out->y = in->y;
    out->z = in->z;
}

void DebugCamera_WorldToPlayerLocalVec3s(PosRot* posRot, Vec3f* vec, Vec3s* out) {
    VecGeo geo;
    Vec3f tempVec;

    geo = OLib_Vec3fDiffToVecGeo(&posRot->pos, vec);
    geo.yaw -= posRot->rot.y;
    tempVec = OLib_VecGeoToVec3f(&geo);
    DebugCamera_Vec3FToS(&tempVec, out);
}

void DebugCamera_PlayerLocalToWorldVec3f(PosRot* posRot, Vec3f* vec, Vec3f* out) {
    VecGeo geo;
    Vec3f tempVec;

    DebugCamera_CopyVec3f(vec, &tempVec);
    geo = OLib_Vec3fToVecGeo(&tempVec);
    geo.yaw += posRot->rot.y;
    *out = DebugCamera_AddVecGeoToVec3f(&posRot->pos, &geo);
}

void DebugCamera_PlayerLocalVec3sToWorldVec3f(PosRot* posRot, Vec3s* vec, Vec3f* out) {
    Vec3f tempVec;

    DebugCamera_Vec3SToF(vec, &tempVec);
    DebugCamera_PlayerLocalToWorldVec3f(posRot, &tempVec, out);
}

s32 DebugCamera_SetCutEndPoint(DebugCam* debugCam, Camera* cam) {
    CutsceneCameraPoint* position;
    CutsceneCameraPoint* lookAt;
    s32 i;

    position = &debugCam->sub.position[debugCam->sub.unkIdx];
    lookAt = &debugCam->sub.lookAt[debugCam->sub.unkIdx];

    position->continueFlag = CS_CAM_STOP;
    lookAt->continueFlag = position->continueFlag;
    position->nextPointFrame = 0;
    lookAt->nextPointFrame = 30;
    lookAt->cameraRoll = position->cameraRoll = debugCam->roll * (360.0f / 256.0f);
    lookAt->viewAngle = position->viewAngle = debugCam->fov;

    if (debugCam->sub.mode != 1) {
        DebugCamera_Vec3FToS(&debugCam->eye, &position->pos);
        DebugCamera_Vec3FToS(&debugCam->at, &lookAt->pos);
    } else {
        DebugCamera_WorldToPlayerLocalVec3s(&cam->playerPosRot, &debugCam->at, &lookAt->pos);
        DebugCamera_WorldToPlayerLocalVec3s(&cam->playerPosRot, &debugCam->eye, &position->pos);
    }

    for (i = 0; i < (debugCam->sub.nPoints - 2); i++) {
        debugCam->sub.position[i].continueFlag = debugCam->sub.lookAt[i].continueFlag = CS_CAM_CONTINUE;
    }

    debugCam->sub.position[i].continueFlag = debugCam->sub.lookAt[i].continueFlag = CS_CAM_STOP;

    return debugCam->sub.unkIdx;
}

s16 DebugCamera_LoadCutPointToView(DebugCam* debugCam, s16 idx, Camera* cameraPtr) {
    CutsceneCameraPoint* position = &debugCam->sub.position[idx];
    CutsceneCameraPoint* lookAt = &debugCam->sub.lookAt[idx];

    if (debugCam->sub.mode != 1) {
        DebugCamera_CutscenePointPosToVec3f(&position->pos, &debugCam->eye);
        DebugCamera_CutscenePointPosToVec3f(&lookAt->pos, &debugCam->at);
    } else {
        DebugCamera_PlayerLocalVec3sToWorldVec3f(&cameraPtr->playerPosRot, &lookAt->pos, &debugCam->at);
        DebugCamera_PlayerLocalVec3sToWorldVec3f(&cameraPtr->playerPosRot, &position->pos, &debugCam->eye);
    }

    debugCam->roll = lookAt->cameraRoll;
    debugCam->rollDegrees = debugCam->roll * (360.0f / 256.0f);
    debugCam->fov = lookAt->viewAngle;
    return idx;
}

s32 DebugCamera_SaveCurrentCutPoint(DebugCam* debugCam, Camera* cameraPtr) {

    CutsceneCameraPoint* position = &debugCam->sub.position[debugCam->sub.unkIdx];
    CutsceneCameraPoint* lookAt = &debugCam->sub.lookAt[debugCam->sub.unkIdx];

    position->continueFlag = lookAt->continueFlag = CS_CAM_CONTINUE;

    if (debugCam->sub.mode != 1) {
        DebugCamera_Vec3FToS(&debugCam->eye, &position->pos);
        DebugCamera_Vec3FToS(&debugCam->at, &lookAt->pos);
    } else {
        DebugCamera_WorldToPlayerLocalVec3s(&cameraPtr->playerPosRot, &debugCam->at, &lookAt->pos);
        DebugCamera_WorldToPlayerLocalVec3s(&cameraPtr->playerPosRot, &debugCam->eye, &position->pos);
    }

    return debugCam->sub.unkIdx;
}

s32 DebugCamera_SetViewFromCutPoint(DebugCam* debugCam, s16 idx, Camera* cam) {
    CutsceneCameraPoint* lookAt = &debugCam->sub.lookAt[idx];
    CutsceneCameraPoint* position = &debugCam->sub.position[idx];
    VecGeo geo;
    Vec3f at;

    if (debugCam->sub.mode != 1) {
        if (debugCam->sub.unk_0C) {
            DebugCamera_CutscenePointPosToVec3f(&position->pos, &debugCam->at);
        } else {
            DebugCamera_CutscenePointPosToVec3f(&lookAt->pos, &debugCam->at);
        }
    } else {
        if (debugCam->sub.unk_0C) {
            DebugCamera_PlayerLocalVec3sToWorldVec3f(&cam->playerPosRot, &position->pos, &at);
        } else {
            DebugCamera_PlayerLocalVec3sToWorldVec3f(&cam->playerPosRot, &lookAt->pos, &at);
        }
        debugCam->at = at;
    }
    geo.pitch = 0x2000;
    geo.yaw -= 0x7FFF;
    geo.r = 250.0f;
    debugCam->eye = DebugCamera_AddVecGeoToVec3f(&debugCam->at, &geo);
    debugCam->roll = lookAt->cameraRoll;
    debugCam->rollDegrees = debugCam->roll * (360.0f / 256.0f);
    debugCam->fov = lookAt->viewAngle;
    return idx;
}

void DebugCamera_UpdateCutPreview(DebugCam* debugCam, Camera* cam) {
    s32 i;

    if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_CRIGHT)) {
        sDebugCamAnim.keyframe = 0;
        sDebugCamAnim.unk_0A = 1;
        sDebugCamAnim.curFrame = 0.0f;
        sDebugCamAnim.unk_04 = 0;

        for (i = 0; i < (debugCam->sub.nPoints - 2); i++) {
            debugCam->sub.position[i].continueFlag = debugCam->sub.lookAt[i].continueFlag = CS_CAM_CONTINUE;
        }

        debugCam->sub.position[i].continueFlag = debugCam->sub.lookAt[i].continueFlag = CS_CAM_STOP;
    }

    if (debugCam->sub.nPoints < 6) {
        if (sDebugCamAnim.unk_0A != 0) {
            SFX_PLAY_CENTERED(NA_SE_SY_ERROR);
            sDebugCamAnim.unk_0A = 0;
        }
        DebugCamera_ScreenTextColored(17, 23, DEBUG_CAM_TEXT_ORANGE, sDebugCamTextKeyframe[0]);
        DebugCamera_ScreenTextColored(18, 24, DEBUG_CAM_TEXT_ORANGE, sDebugCamTextNotEnough);
        DebugCamera_ScreenTextColored(16, 26, DEBUG_CAM_TEXT_PEACH, sDebugCamTextCannotPlay);
        return;
    }

    if (!CutsceneSpline_Update(&sDebugCamAnim.positionPos, &sDebugCamAnim.roll, &sDebugCamAnim.fov, debugCam->sub.position,
                       &sDebugCamAnim.keyframe, &sDebugCamAnim.curFrame) &&
        !CutsceneSpline_Update(&sDebugCamAnim.lookAtPos, &sDebugCamAnim.roll, &sDebugCamAnim.fov, debugCam->sub.lookAt,
                       &sDebugCamAnim.keyframe, &sDebugCamAnim.curFrame) &&
        sDebugCamAnim.unk_0A == 1) {
        SFX_PLAY_CENTERED(NA_SE_SY_HP_RECOVER);
        sDebugCamAnim.unk_04++;

        if (debugCam->sub.nFrames > 0 && debugCam->sub.nFrames < sDebugCamAnim.unk_04) {
            sDebugCamAnim.unk_0A = 0;
            DebugCamera_ScreenTextColored(15, 26, DEBUG_CAM_TEXT_PEACH, sDebugCamTextPlaybackEnd);
        }

        if (debugCam->sub.mode != 1) {
            DebugCamera_CopyVec3f(&sDebugCamAnim.positionPos, &debugCam->eye);
            DebugCamera_CopyVec3f(&sDebugCamAnim.lookAtPos, &debugCam->at);
        } else {
            DebugCamera_PlayerLocalToWorldVec3f(&cam->playerPosRot, &sDebugCamAnim.lookAtPos, &debugCam->at);
            DebugCamera_PlayerLocalToWorldVec3f(&cam->playerPosRot, &sDebugCamAnim.positionPos, &debugCam->eye);
        }

        debugCam->fov = sDebugCamAnim.fov;
        debugCam->roll = sDebugCamAnim.roll;
        debugCam->rollDegrees = sDebugCamAnim.roll * (360.0f / 256.0f);

        DebugCamera_SetTextValue(sDebugCamAnim.unk_04, &sDebugCamTextFrame[8], 4);
        DebugCamera_ScreenTextColored(16, 23, DEBUG_CAM_TEXT_ORANGE, sDebugCamTextFrame);
        sDebugCamTextKey[5] = ((sDebugCamAnim.keyframe + 1) / 10) + '0';
        sDebugCamTextKey[6] = ((sDebugCamAnim.keyframe + 1) % 10) + '0';
        sDebugCamTextKey[8] = ((debugCam->sub.nPoints - 5) / 10) + '0';
        sDebugCamTextKey[9] = ((debugCam->sub.nPoints - 5) % 10) + '0';
        DebugCamera_ScreenTextColored(16, 24, DEBUG_CAM_TEXT_ORANGE, sDebugCamTextKey);
        DebugCamera_ScreenTextColored(16, 26, DEBUG_CAM_TEXT_PEACH, sDebugCamTextPlaying);
        return;
    }

    sDebugCamAnim.unk_0A = 0;
    DebugCamera_ScreenTextColored(15, 26, DEBUG_CAM_TEXT_PEACH, sDebugCamTextPlaybackEnd);
}

void DebugCamera_PrintPoints(const char* name, s16 count, CutsceneCameraPoint* points) {
    s32 i;

    PRINTF("@@@static SplinedatZ  %s[] = {\n", name);
    for (i = 0; i < count; i++) {
        PRINTF("@@@    /* key frame %2d */ {\n", i);
        PRINTF("@@@    /*     code     */ %d,\n", points[i].continueFlag);
        PRINTF("@@@    /*     z        */ %d,\n", points[i].cameraRoll);
        PRINTF("@@@    /*     T        */ %d,\n", points[i].nextPointFrame);
        PRINTF("@@@    /*     zoom     */ %f,\n", points[i].viewAngle);
        PRINTF("@@@    /*     pos      */ { %d, %d, %d }\n", points[i].pos.x, points[i].pos.y, points[i].pos.z);
        PRINTF("@@@    },\n");
    }
    PRINTF("@@@};\n@@@\n");
}

void DebugCamera_PrintF32Bytes(f32 value) {
    f32 b = value;
    char* a = (char*)&b;

    PRINTF("\n@@@%d,%d,%d,%d,", a[0], a[1], a[2], a[3]);
}

void DebugCamera_PrintU16Bytes(u16 value) {
    STACK_PAD(s16);
    u16 b = value;
    char* a = (char*)&b;

    PRINTF("\n@@@%d,%d,", a[0], a[1]);
}

void DebugCamera_PrintS16Bytes(s16 value) {
    STACK_PAD(s16);
    s16 b = value;
    char* a = (char*)&b;

    PRINTF("\n@@@%d,%d,", a[0], a[1]);
}

void DebugCamera_PrintCutBytes(DebugCamCut* cut) {
    CutsceneCameraPoint* point;
    CutsceneCameraPoint* points;
    s32 i;

    points = cut->lookAt;
    PRINTF("\n@@@ 0,0,0,2,\t/* Look Camera\t*/");
    PRINTF("\n@@@ 0,1,\t/* dousa\t*/");

    PRINTF("\n@@@ 0,0,\t/* Start Flame\t*/");
    DebugCamera_PrintU16Bytes(cut->nFrames);
    PRINTF("\t/*  End   Flame\t*/");

    PRINTF("\n@@@0,0,\t/*  Dammy\t*/\n@@@ ");
    for (i = 0; i < cut->nPoints; i++) {
        point = points + i;
        PRINTF("\n@@@    %d, /*     code     */", point->continueFlag);
        PRINTF("\n@@@    %d,  /*     z        */", point->cameraRoll);
        DebugCamera_PrintU16Bytes(point->nextPointFrame);
        PRINTF("\t/*  sokudo\t*/");
        DebugCamera_PrintF32Bytes(point->viewAngle);
        PRINTF("\t/*  zoom\t*/");
        DebugCamera_PrintS16Bytes(point->pos.x);
        PRINTF("\t/*  x pos\t*/");
        DebugCamera_PrintS16Bytes(point->pos.y);
        PRINTF("\t/*  y pos\t*/");
        DebugCamera_PrintS16Bytes(point->pos.z);
        PRINTF("\t/*  z pos\t*/\n");
        PRINTF("\n@@@0,0,\t/*  Dammy\t*/\n@@@ ");
    }

    points = cut->position;
    PRINTF("\n@@@ 0,0,0,1,\t/* Position Camera */");
    PRINTF("\n@@@ 0,1,\t/* dousa\t*/");

    PRINTF("\n@@@ 0,0,\t/* Start Flame\t*/");
    DebugCamera_PrintU16Bytes(cut->nFrames);
    PRINTF("\t/*  End   Flame\t*/");

    PRINTF("\n@@@0,0,\t/*  Dammy\t*/\n@@@ ");
    for (i = 0; i < cut->nPoints; i++) {
        point = points + i;
        PRINTF("\n@@@    %d, /*     code     */", point->continueFlag);
        PRINTF("\n@@@    %d, /*     z        */", point->cameraRoll);
        DebugCamera_PrintU16Bytes(point->nextPointFrame);
        PRINTF("\t/*  sokudo\t*/");
        DebugCamera_PrintF32Bytes(point->viewAngle);
        PRINTF("\t/*  zoom\t*/");
        DebugCamera_PrintS16Bytes(point->pos.x);
        PRINTF("\t/*  x pos\t*/");
        DebugCamera_PrintS16Bytes(point->pos.y);
        PRINTF("\t/*  y pos\t*/");
        DebugCamera_PrintS16Bytes(point->pos.z);
        PRINTF("\t/*  z pos\t*/");
        PRINTF("\n@@@0,0,\t/*  Dammy\t*/\n@@@ ");
    }
}

void DebugCamera_Init(DebugCam* debugCam, Camera* cameraPtr) {
    debugCam->sub.unk_104A.z = 0;
    debugCam->unk_44 = 0;
    debugCam->unk_00 = 0;
    debugCam->unk_34 = 0;
    debugCam->unk_3C = false;
    debugCam->unk_38 = -1;
    debugCam->unk_40 = -1;
    debugCam->roll = 0;
    debugCam->sub.unk_104A.y = debugCam->sub.unk_104A.z;
    debugCam->sub.unk_104A.x = debugCam->sub.unk_104A.z;
    debugCam->fov = 0.0f;
    debugCam->rollDegrees = 0.0f;
    sPlay = cameraPtr->play;
    debugCam->sub.mode = 0;
    debugCam->sub.nFrames = -1;
    debugCam->sub.nPoints = 1;
    debugCam->sub.unkIdx = 0;
    debugCam->sub.unk_08 = 0;
    debugCam->sub.unk_0A = 0;
    debugCam->unk_78 = 0;
    debugCam->unk_7A = 0;
    debugCam->sub.demoCtrlMenu = DEMO_CTRL_MENU(ACTION_E, MENU_INFO);
    debugCam->sub.demoCtrlActionIdx = ACTION_E;
    debugCam->sub.demoCtrlToggleSwitch = 0;
    debugCam->unk_6C.x = 0;
    debugCam->unk_6C.y = 0;
    debugCam->unk_6C.z = 0;
}

void DebugCamera_Enable(DebugCam* debugCam, Camera* cam) {
    debugCam->at = cam->at;
    debugCam->eye = cam->eye;
    debugCam->unk_1C = cam->up;
    debugCam->fov = cam->fov;
    debugCam->roll = 0;
    debugCam->sub.nPoints = 1;
    debugCam->sub.unkIdx = 0;
    debugCam->sub.unk_08 = 0;
    debugCam->sub.unk_0A = 1;
    debugCam->sub.unk_0C = true;
    debugCam->unk_78 = 0;
    debugCam->unk_7A = 0;
    debugCam->rollDegrees = 0.0f;
    DebugCamera_SetCutEndPoint(debugCam, cam);
}

void DebugCamera_Update(DebugCam* debugCam, Camera* cam) {
    static s32 sDebugCamRepeatSfxTimer = 100;
    static s32 sDebugCamUnusedTimer = 0;
    static s32 sDebugCamCenterLocked; // bool
    static s32 sDebugCamLookAtSelected; // bool
    Vec3f* sp124;
    f32 temp_f0_5;
    s16 yaw;
    f32 new_var2;
    f32 temp_f2;
    s16 pitch;
    char sp111;
    char sp110;
    f32 temp_f2_2;
    VecGeo sp104;
    VecGeo spFC;
    VecGeo spF4;
    PosRot* temp_s6;
    UNUSED Vec3f* eye;
    UNUSED Vec3f* at;
    Vec3f* phi_s0;
    Vec3f spD8;
    STACK_PAD(s32);
    Vec3f* sp90;
    Vec3f* sp80;
    Vec3f* sp7C;
    s32 i;
    Vec3f spB8;
    Vec3f spAC;
    s16 spAA;
    VecGeo spA0;

    sp90 = &debugCam->unk_54;
    temp_s6 = &cam->playerPosRot;
    at = &cam->at;
    eye = &cam->eye;
    *sp90 = temp_s6->pos;
    debugCam->unk_60 = cam->at;
    sp80 = &debugCam->eye;
    sp7C = &debugCam->at;

    if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_Z)) {
        debugCam->unk_00++;
        debugCam->unk_00 %= 3;
        debugCam->unk_38 = 1;
        debugCam->unk_44 = 0;
        debugCam->unk_40 = -1;
        debugCam->sub.demoCtrlActionIdx = 0;
        sDebugCamAnim.unk_0A = 0;
        SFX_PLAY_CENTERED(NA_SE_SY_LOCK_ON);
    } else if (debugCam->unk_38 == -1) {
        debugCam->unk_38 = 1;
    } else {
        debugCam->unk_38 = 0;
    }

    switch (debugCam->unk_00) {
        case 0:
            switch (debugCam->unk_78) {
                case 0:
                    sp124 = &debugCam->unk_60;
                    sDebugCamLookAtSelected = false;
                    sDebugCamCenterLocked = false;
                    break;
                case 1:
                    sp124 = &debugCam->unk_6C;
                    sDebugCamLookAtSelected = false;
                    sDebugCamCenterLocked = false;
                    break;
                case 2:
                    sp124 = &debugCam->unk_54;
                    sDebugCamLookAtSelected = false;
                    sDebugCamCenterLocked = true;
                    break;
            }
            break;
        case 1:
            switch (debugCam->sub.unk_08) {
                case 0:
                    sDebugCamLookAtSelected = debugCam->sub.unk_0C;
                    if (sDebugCamLookAtSelected) {
                        sp124 = sp80;
                    } else {
                        sp124 = sp7C;
                    }
                    sDebugCamCenterLocked = false;
                    break;
                case 1:
                    sDebugCamLookAtSelected = debugCam->sub.unk_0C;
                    if (sDebugCamLookAtSelected) {
                        sp124 = sp80;
                    } else {
                        sp124 = sp7C;
                    }
                    sDebugCamCenterLocked = false;
                    break;
                case 2:
                    sDebugCamLookAtSelected = false;
                    sDebugCamCenterLocked = true;
                    sp124 = sp7C;
                    break;
            }
            break;
        case 2:
            DebugCamera_UpdateDemoControl(debugCam, cam);
            return;
        default:
            break;
    }
    phi_s0 = sp124;

    if (!sDebugCamLookAtSelected) {
        sp104 = OLib_Vec3fDiffToVecGeo(sp7C, sp80);
    } else {
        sp104 = OLib_Vec3fDiffToVecGeo(sp80, sp7C);
    }

    if (debugCam->unk_44 > 100) {
        debugCam->unk_44 = 100;
    }

    new_var2 = ((debugCam->unk_44 * 0.15f) + 0.2f);
    temp_f2 = new_var2 * (sp104.r / 100.0f);
    if ((debugCam->unk_38 != 0) || debugCam->unk_3C) {
        if (sDebugCamLookAtSelected) {
            *sp80 = *phi_s0;
        } else {
            *sp7C = *phi_s0;
        }

        debugCam->unk_3C = sDebugCamCenterLocked;
        if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_B | BTN_L)) {
            sp104.r += temp_f2;

            if (sp104.r > 30000.0f) {
                sp104.r = 30000.0f;
            }

            if (debugCam->unk_40 == 7) {
                debugCam->unk_44++;
            } else {
                debugCam->unk_44 = 0;
            }

            debugCam->unk_40 = 7;
        } else if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_B)) {
            spFC = sp104;
            spFC.r = temp_f2;
            if (!sDebugCamLookAtSelected) {
                spFC.yaw = sp104.yaw;
                *sp7C = DebugCamera_AddVecGeoToVec3f(sp7C, &spFC);
            } else {
                spFC.pitch = -spFC.pitch;
                spFC.yaw = sp104.yaw - 0x7FFF;
                *sp80 = DebugCamera_AddVecGeoToVec3f(sp80, &spFC);
            }
            if (debugCam->unk_40 == 0xB) {
                debugCam->unk_44++;
            } else {
                debugCam->unk_44 = 0;
            }
            debugCam->unk_40 = 0xB;
        } else if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_A | BTN_L)) {
            sp104.r -= temp_f2;
            if (sp104.r < 10.0f) {
                sp104.r = 10.0f;
            }
            if (debugCam->unk_40 == 8) {
                debugCam->unk_44++;
            } else {
                debugCam->unk_44 = 0;
            }
            debugCam->unk_40 = 8;
        } else if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_A)) {
            spFC = sp104;
            spFC.r = -temp_f2;
            if (!sDebugCamLookAtSelected) {
                spFC.yaw = sp104.yaw;
                *sp7C = DebugCamera_AddVecGeoToVec3f(sp7C, &spFC);
            } else {
                spFC.pitch = -spFC.pitch;
                spFC.yaw = sp104.yaw - 0x7FFF;
                *sp80 = DebugCamera_AddVecGeoToVec3f(sp80, &spFC);
            }
            if (debugCam->unk_40 == 0xC) {
                debugCam->unk_44++;
            } else {
                debugCam->unk_44 = 0;
            }
            debugCam->unk_40 = 0xC;
        } else {
            debugCam->unk_44 = 0;
            debugCam->unk_40 = -1;
        }

    } else if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_DDOWN | BTN_L)) {
        spFC = sp104;
        spFC.r = temp_f2;
        spFC.pitch = 0;
        if (!sDebugCamLookAtSelected) {
            spFC.yaw = sp104.yaw;
            *sp7C = DebugCamera_AddVecGeoToVec3f(sp7C, &spFC);
        } else {
            spFC.yaw = sp104.yaw - 0x7FFF;
            *sp80 = DebugCamera_AddVecGeoToVec3f(sp80, &spFC);
        }

        if (debugCam->unk_40 == 1) {
            debugCam->unk_44++;
        } else {
            debugCam->unk_44 = 0;
        }
        debugCam->unk_40 = 1;
    } else if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_DUP | BTN_L)) {
        spFC = sp104;
        spFC.r = -temp_f2;
        spFC.pitch = 0;
        if (!sDebugCamLookAtSelected) {
            spFC.yaw = sp104.yaw;
            *sp7C = DebugCamera_AddVecGeoToVec3f(sp7C, &spFC);
        } else {
            spFC.yaw = sp104.yaw - 0x7FFF;
            *sp80 = DebugCamera_AddVecGeoToVec3f(sp80, &spFC);
        }
        if (debugCam->unk_40 == 2) {
            debugCam->unk_44++;
        } else {
            debugCam->unk_44 = 0;
        }
        debugCam->unk_40 = 2;
    } else if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_DUP)) {
        spFC = sp104;
        spFC.r = temp_f2;
        spFC.pitch = 0x3FFF;
        spFC.yaw = sp104.yaw;
        if (!sDebugCamLookAtSelected) {
            *sp7C = DebugCamera_AddVecGeoToVec3f(sp7C, &spFC);
        } else {
            *sp80 = DebugCamera_AddVecGeoToVec3f(sp80, &spFC);
        }
        if (debugCam->unk_40 == 3) {
            debugCam->unk_44++;
        } else {
            debugCam->unk_44 = 0;
        }
        debugCam->unk_40 = 3;
    } else if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_DDOWN)) {
        spFC = sp104;
        spFC.r = temp_f2;
        spFC.pitch = -0x3FFF;
        spFC.yaw = sp104.yaw;
        if (!sDebugCamLookAtSelected) {
            *sp7C = DebugCamera_AddVecGeoToVec3f(sp7C, &spFC);
        } else {
            *sp80 = DebugCamera_AddVecGeoToVec3f(sp80, &spFC);
        }
        if (debugCam->unk_40 == 4) {
            debugCam->unk_44++;
        } else {
            debugCam->unk_44 = 0;
        }
        debugCam->unk_40 = 4;
    } else if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, (BTN_DRIGHT | BTN_L)) ||
               CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_DRIGHT)) {
        spFC = sp104;
        spFC.r = temp_f2;
        spFC.pitch = 0;
        if (!sDebugCamLookAtSelected) {
            spFC.yaw = sp104.yaw + 0x3FFF;
            *sp7C = DebugCamera_AddVecGeoToVec3f(sp7C, &spFC);
        } else {
            spFC.yaw = sp104.yaw - 0x3FFF;
            *sp80 = DebugCamera_AddVecGeoToVec3f(sp80, &spFC);
        }
        if (debugCam->unk_40 == 5) {
            debugCam->unk_44++;
        } else {
            debugCam->unk_44 = 0;
        }
        debugCam->unk_40 = 5;
    } else if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, (BTN_DLEFT | BTN_L)) ||
               CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_DLEFT)) {
        spFC = sp104;
        spFC.r = temp_f2;
        spFC.pitch = 0;
        if (!sDebugCamLookAtSelected) {
            spFC.yaw = sp104.yaw - 0x3FFF;
            *sp7C = DebugCamera_AddVecGeoToVec3f(sp7C, &spFC);
        } else {
            spFC.yaw = sp104.yaw + 0x3FFF;
            *sp80 = DebugCamera_AddVecGeoToVec3f(sp80, &spFC);
        }
        if (debugCam->unk_40 == 6) {
            debugCam->unk_44++;
        } else {
            debugCam->unk_44 = 0;
        }
        debugCam->unk_40 = 6;
    } else if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_B | BTN_L)) {
        sp104.r = sp104.r + temp_f2;
        if (sp104.r > 30000.0f) {
            sp104.r = 30000.0f;
        }
        if (debugCam->unk_40 == 7) {
            debugCam->unk_44++;
        } else {
            debugCam->unk_44 = 0;
        }
        debugCam->unk_40 = 7;
    } else if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_B)) {
        spFC = sp104;
        spFC.r = temp_f2;
        if (!sDebugCamLookAtSelected) {
            spFC.yaw = sp104.yaw;
            *sp7C = DebugCamera_AddVecGeoToVec3f(sp7C, &spFC);
        } else {
            spFC.pitch = -spFC.pitch;
            spFC.yaw = sp104.yaw - 0x7FFF;
            *sp80 = DebugCamera_AddVecGeoToVec3f(sp80, &spFC);
        }
        if (debugCam->unk_40 == 0xB) {
            debugCam->unk_44++;
        } else {
            debugCam->unk_44 = 0;
        }
        debugCam->unk_40 = 0xB;
    } else if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_A | BTN_L)) {

        sp104.r -= temp_f2;
        if (sp104.r < 10.0f) {
            sp104.r = 10.0f;
        }
        if (debugCam->unk_40 == 8) {
            debugCam->unk_44++;
        } else {
            debugCam->unk_44 = 0;
        }
        debugCam->unk_40 = 8;
    } else if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_A)) {
        spFC = sp104;
        spFC.r = -temp_f2;
        if (!sDebugCamLookAtSelected) {
            spFC.yaw = sp104.yaw;
            *sp7C = DebugCamera_AddVecGeoToVec3f(sp7C, &spFC);
        } else {
            spFC.pitch = -spFC.pitch;
            spFC.yaw = sp104.yaw - 0x7FFF;
            *sp80 = DebugCamera_AddVecGeoToVec3f(sp80, &spFC);
        }
        if (debugCam->unk_40 == 0xC) {
            debugCam->unk_44++;
        } else {
            debugCam->unk_44 = 0;
        }
        debugCam->unk_40 = 0xC;
    } else {
        debugCam->unk_44 = 0;
        debugCam->unk_40 = -1;
    }

    if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_R)) {
        if (debugCam->unk_00 == 0) {
            debugCam->sub.unk_104A = cam->inputDir;
            *sp7C = cam->at;
            *sp80 = cam->eye;
            debugCam->unk_1C.x = 0.0f;
            debugCam->unk_1C.z = 0.0f;
            debugCam->unk_1C.y = 1.0f;
        } else if (debugCam->sub.unk_08 == 2) {
            SFX_PLAY_CENTERED(NA_SE_SY_CURSOR);
            debugCam->sub.unk_08 = 0;
            DebugCamera_LoadCutPointToView(debugCam, debugCam->sub.unkIdx, cam);
        } else {

            if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_R) &&
                CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_L)) {
                SFX_PLAY_CENTERED(NA_SE_SY_CANCEL);
                debugCam->sub.nPoints = debugCam->sub.unkIdx + 1;
                DebugCamera_SetCutEndPoint(debugCam, cam);
            } else if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_R)) {
                if (debugCam->sub.unkIdx == 0x80) {
                    SFX_PLAY_CENTERED(NA_SE_SY_ERROR);
                } else {
                    SFX_PLAY_CENTERED(NA_SE_IT_SWORD_PUTAWAY);
                    DebugCamera_SaveCurrentCutPoint(debugCam, cam);
                    if (debugCam->sub.unkIdx == (debugCam->sub.nPoints - 1)) {
                        debugCam->sub.unkIdx++;
                        debugCam->sub.nPoints++;
                        DebugCamera_SetCutEndPoint(debugCam, cam);
                    }
                }
            }
        }
    } else {
        temp_f0_5 = sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].rel.stick_y;
        temp_f2_2 = sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].rel.stick_x;
        pitch = CAM_DEG_TO_BINANG((SQ(temp_f0_5) / 600.0f) * 0.8f);
        yaw = CAM_DEG_TO_BINANG((SQ(temp_f2_2) / 600.0f) * 0.8f);
        if (!sDebugCamLookAtSelected) {
            sp104.pitch += (s16)((temp_f0_5 >= 0.0f) ? pitch : -pitch);
            sp104.yaw += (s16)((temp_f2_2 >= 0.0f) ? yaw : -yaw);
            *sp80 = DebugCamera_AddVecGeoToVec3f(sp7C, &sp104);
            debugCam->sub.unk_104A.x = -sp104.pitch;
            debugCam->sub.unk_104A.y = sp104.yaw - 0x7FFF;
        } else {
            sp104.pitch += (s16)((temp_f0_5 >= 0.0f) ? -pitch : pitch);
            sp104.yaw += (s16)((temp_f2_2 >= 0.0f) ? -yaw : yaw);
            *sp7C = DebugCamera_AddVecGeoToVec3f(sp80, &sp104);
            debugCam->sub.unk_104A.x = sp104.pitch;
            debugCam->sub.unk_104A.y = sp104.yaw;
        }

        spF4 = OLib_Vec3fDiffToVecGeo(sp80, sp7C);
        debugCam->unk_1C =
            DebugCamera_CalcUpFromPitchYawRoll(spF4.pitch, spF4.yaw, CAM_DEG_TO_BINANG(debugCam->rollDegrees));
        if (debugCam->unk_00 == 1) {
            if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_CRIGHT)) {
                cam->inputDir = debugCam->sub.unk_104A;
                new_var2 = OLib_Vec3fDist(&cam->at, &cam->eye);
                cam->at = *sp7C;
                spFC = sp104;
                spFC.r = new_var2;
                cam->eye = DebugCamera_AddVecGeoToVec3f(&cam->at, &spFC);
            }
        }
    }

    if (debugCam->unk_00 == 1) {
        OREG(0) = 8;
        DebugCamera_ScreenTextColored(12, 5, DEBUG_CAM_TEXT_YELLOW, sDebugCamTextDemoCameraTool);
        if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_CRIGHT) &&
            !CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_L)) {
            DebugCamera_UpdateCutPreview(debugCam, cam);
        } else {
            if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_CRIGHT) &&
                CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_L)) {
                SFX_PLAY_CENTERED(NA_SE_SY_GET_RUPY);
                PRINTF("@@@\n@@@\n@@@/* *** spline point data ** start here *** */\n@@@\n");
                DebugCamera_PrintPoints("Lookat", debugCam->sub.nPoints, debugCam->sub.lookAt);
                DebugCamera_PrintPoints("Position", debugCam->sub.nPoints, debugCam->sub.position);
                PRINTF("@@@static short  nPoints = %d;\n@@@\n", debugCam->sub.nPoints);
                PRINTF("@@@static short  nFrames = %d;\n@@@\n", debugCam->sub.nFrames);
                PRINTF("@@@static short  Mode = %d;\n@@@\n", debugCam->sub.mode);
                PRINTF("@@@\n@@@\n@@@/* *** spline point data ** finish! *** */\n@@@\n");
            } else if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_CLEFT)) {
                SFX_PLAY_CENTERED(NA_SE_SY_CURSOR);
                debugCam->sub.unk_08 = (debugCam->sub.unk_08 + 1) % 3;
            }

            if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_CUP) &&
                CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_L)) {
                SFX_PLAY_CENTERED(NA_SE_IT_SWORD_IMPACT);
                if (debugCam->sub.unkIdx > 0) {
                    debugCam->sub.unkIdx--;
                } else {
                    debugCam->sub.unkIdx = debugCam->sub.nPoints - 1;
                }
            } else {
                if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_CUP)) {
                    SFX_PLAY_CENTERED(NA_SE_IT_SWORD_IMPACT);
                    if (debugCam->sub.unkIdx > 0) {
                        debugCam->sub.unkIdx--;
                    } else {
                        debugCam->sub.unkIdx = debugCam->sub.nPoints - 1;
                    }
                    if ((debugCam->sub.unk_08 == 2) && (debugCam->sub.unkIdx != (debugCam->sub.nPoints - 1))) {
                        DebugCamera_SetViewFromCutPoint(debugCam, debugCam->sub.unkIdx, cam);
                        debugCam->roll = 0;
                        debugCam->fov = 60.0f;
                        debugCam->rollDegrees = 0;
                    } else {
                        DebugCamera_LoadCutPointToView(debugCam, debugCam->sub.unkIdx, cam);
                        debugCam->fov = debugCam->sub.lookAt[debugCam->sub.unkIdx].viewAngle;
                        debugCam->roll = debugCam->sub.lookAt[debugCam->sub.unkIdx].cameraRoll;
                        debugCam->rollDegrees = debugCam->roll * 1.40625f;
                    }
                }
            }
            if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_L) &&
                CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_CDOWN)) {
                SFX_PLAY_CENTERED(NA_SE_IT_SWORD_IMPACT);
                if (debugCam->sub.unkIdx < (debugCam->sub.nPoints - 1)) {
                    debugCam->sub.unkIdx++;
                } else {
                    debugCam->sub.unkIdx = 0;
                }
            } else {
                if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_CDOWN)) {
                    SFX_PLAY_CENTERED(NA_SE_IT_SWORD_IMPACT);
                    if (debugCam->sub.unkIdx < (debugCam->sub.nPoints - 1)) {
                        debugCam->sub.unkIdx++;
                    } else {
                        debugCam->sub.unkIdx = 0;
                    }

                    if ((debugCam->sub.unk_08 == 2) && (debugCam->sub.unkIdx != (debugCam->sub.nPoints - 1))) {
                        DebugCamera_SetViewFromCutPoint(debugCam, debugCam->sub.unkIdx, cam);
                        debugCam->roll = 0;
                        debugCam->fov = 60.0f;
                        debugCam->rollDegrees = 0;
                    } else {
                        DebugCamera_LoadCutPointToView(debugCam, debugCam->sub.unkIdx, cam);
                        debugCam->fov = debugCam->sub.lookAt[debugCam->sub.unkIdx].viewAngle;
                        debugCam->roll = debugCam->sub.lookAt[debugCam->sub.unkIdx].cameraRoll;
                        debugCam->rollDegrees = debugCam->roll * 1.40625f;
                    }
                }
            }

            DebugCamera_ScreenTextColored(
                10, 6, (debugCam->sub.unk_08 == 0) ? DEBUG_CAM_TEXT_GREEN : DEBUG_CAM_TEXT_GOLD, sDebugCamTextAlignment);
            DebugCamera_ScreenTextColored(
                17, 6, (debugCam->sub.unk_08 == 1) ? DEBUG_CAM_TEXT_GREEN : DEBUG_CAM_TEXT_GOLD, sDebugCamTextSettings);
            DebugCamera_ScreenTextColored(
                23, 6, (debugCam->sub.unk_08 == 2) ? DEBUG_CAM_TEXT_GREEN : DEBUG_CAM_TEXT_GOLD, sDebugCamTextSwitch);
            if (debugCam->sub.unkIdx == 0x80) {
                DebugCamera_ScreenTextColored(16, 26, DEBUG_CAM_TEXT_PEACH, sDebugCamPointCountText[0]);
            } else if (debugCam->sub.unkIdx == (debugCam->sub.nPoints - 1)) {
                sDebugCamTextKeyframe[7][10] = (debugCam->sub.nPoints / 10) + '0';
                sDebugCamTextKeyframe[7][11] = (debugCam->sub.nPoints % 10) + '0';
                DebugCamera_ScreenTextColored(15, 26, DEBUG_CAM_TEXT_PEACH, sDebugCamTextKeyframe[7]);
            } else {
                sDebugCamTextKeyframe[8][10] = ((debugCam->sub.unkIdx + 1) / 10) + '0';
                sDebugCamTextKeyframe[8][11] = ((debugCam->sub.unkIdx + 1) % 10) + '0';
                sDebugCamTextKeyframe[8][13] = ((debugCam->sub.nPoints - 1) / 10) + '0';
                sDebugCamTextKeyframe[8][14] = ((debugCam->sub.nPoints - 1) % 10) + '0';
                DebugCamera_ScreenTextColored(15, 26, DEBUG_CAM_TEXT_PEACH, sDebugCamTextKeyframe[8]);
            }

            switch (debugCam->sub.unk_08) {
                case 2:
                    debugCam->unk_3C = false;
                    break;
                case 0:
                    debugCam->unk_3C = false;
                    if (debugCam->sub.mode != 1) {
                        DebugCamera_ScreenTextColored(13, 24, DEBUG_CAM_TEXT_ORANGE,
                                                      !sDebugCamLookAtSelected ? sDebugCamTextArrowsRight : sDebugCamTextArrowsLeft);
                        DebugCamera_SetTextValue(CAM_BINANG_TO_DEG(sp104.pitch), &sDebugCamTextXRotation[11], 4);
                        DebugCamera_ScreenTextColored(15, 23, DEBUG_CAM_TEXT_ORANGE, sDebugCamTextXRotation);
                        DebugCamera_SetTextValue(CAM_BINANG_TO_DEG(sp104.yaw), &sDebugCamTextYRotation[11], 4);
                        DebugCamera_ScreenTextColored(15, 24, DEBUG_CAM_TEXT_ORANGE, sDebugCamTextYRotation);
                        DebugCamera_SetTextValue(sp104.r, &sDebugCamTextDistance[8], 6);
                        DebugCamera_ScreenTextColored(15, 25, DEBUG_CAM_TEXT_ORANGE, sDebugCamTextDistance);
                    } else {
                        DebugCamera_ScreenTextColored(14, 24, DEBUG_CAM_TEXT_ORANGE, sDebugCamTextSelectionArrows);
                        DebugCamera_ScreenTextColored(16, 22, DEBUG_CAM_TEXT_ORANGE, sDebugCamTextPlayer);
                        sp110 = 'X';
                        DebugCamera_SetTextValue(temp_s6->pos.x, &sp111, 7);
                        DebugCamera_ScreenTextColored(16, 23, DEBUG_CAM_TEXT_ORANGE, &sp110);
                        sp110 = 'Y';
                        DebugCamera_SetTextValue(temp_s6->pos.y, &sp111, 7);
                        DebugCamera_ScreenTextColored(16, 24, DEBUG_CAM_TEXT_ORANGE, &sp110);
                        sp110 = 'Z';
                        DebugCamera_SetTextValue(temp_s6->pos.z, &sp111, 7);
                        DebugCamera_ScreenTextColored(16, 25, DEBUG_CAM_TEXT_ORANGE, &sp110);
                    }
                    break;
                case 1:
                    debugCam->unk_3C = true;
                    if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_DUP)) {
                        SFX_PLAY_CENTERED(NA_SE_SY_ATTENTION_ON);
                        if (debugCam->sub.unk_0A == 0) {
                            debugCam->sub.unk_0A = 5;
                        } else {
                            debugCam->sub.unk_0A--;
                        }
                    }
                    if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_DDOWN)) {
                        SFX_PLAY_CENTERED(NA_SE_SY_ATTENTION_ON);
                        if (debugCam->sub.unk_0A == 5) {
                            debugCam->sub.unk_0A = 0;
                        } else {
                            debugCam->sub.unk_0A++;
                        }
                    }
                    if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_DLEFT)) {
                        SFX_PLAY_CENTERED(NA_SE_SY_ATTENTION_ON);
                        switch (debugCam->sub.unk_0A) {
                            case 1:
                                if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_L)) {
                                    debugCam->sub.lookAt[debugCam->sub.unkIdx].nextPointFrame -= 5;
                                } else {
                                    debugCam->sub.lookAt[debugCam->sub.unkIdx].nextPointFrame--;
                                }
                                break;
                            case 3:
                                debugCam->sub.mode--;
                                if (debugCam->sub.mode == -1) {
                                    debugCam->sub.mode = 2;
                                }
                                if (debugCam->sub.mode == 1) {
                                    debugCam->unk_78 = 2;
                                    for (i = 0; i < debugCam->sub.nPoints; i++) {
                                        DebugCamera_CutscenePointPosToVec3f(&debugCam->sub.lookAt[i].pos, &spD8);
                                        DebugCamera_WorldToPlayerLocalVec3s(temp_s6, &spD8, &debugCam->sub.lookAt[i].pos);
                                        DebugCamera_CutscenePointPosToVec3f(&debugCam->sub.position[i].pos, &spD8);
                                        DebugCamera_WorldToPlayerLocalVec3s(temp_s6, &spD8, &debugCam->sub.position[i].pos);
                                    }
                                } else {
                                    for (i = 0; i < debugCam->sub.nPoints; i++) {
                                        DebugCamera_PlayerLocalVec3sToWorldVec3f(temp_s6, &debugCam->sub.lookAt[i].pos, &spD8);
                                        DebugCamera_Vec3FToS(&spD8, &debugCam->sub.lookAt[i].pos);
                                        DebugCamera_PlayerLocalVec3sToWorldVec3f(temp_s6, &debugCam->sub.position[i].pos, &spD8);
                                        DebugCamera_Vec3FToS(&spD8, &debugCam->sub.position[i].pos);
                                    }
                                }
                                break;
                            case 4:
                                debugCam->sub.unk_0C = false;
                                break;
                            case 2:
                                if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_L)) {
                                    debugCam->sub.lookAt[debugCam->sub.unkIdx].cameraRoll -= 5;
                                    debugCam->roll = debugCam->sub.lookAt[debugCam->sub.unkIdx].cameraRoll;
                                } else {
                                    debugCam->sub.lookAt[debugCam->sub.unkIdx].cameraRoll--;
                                    debugCam->roll = debugCam->sub.lookAt[debugCam->sub.unkIdx].cameraRoll;
                                }
                                debugCam->rollDegrees = debugCam->roll * 1.40625f;
                                break;
                        }
                    }

                    if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_DLEFT)) {
                        if ((sDebugCamRepeatSfxTimer++ % 5) == 0) {
                            SFX_PLAY_CENTERED(NA_SE_SY_ATTENTION_ON);
                        }

                        switch (debugCam->sub.unk_0A) {
                            case 0:
                                if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_L)) {
                                    debugCam->sub.lookAt[debugCam->sub.unkIdx].viewAngle -= 1.0f;
                                    debugCam->fov = debugCam->sub.lookAt[debugCam->sub.unkIdx].viewAngle;
                                } else {
                                    debugCam->sub.lookAt[debugCam->sub.unkIdx].viewAngle -= 0.2f;
                                    debugCam->fov = debugCam->sub.lookAt[debugCam->sub.unkIdx].viewAngle;
                                }
                                break;
                            case 5:
                                if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_L)) {
                                    debugCam->sub.nFrames -= 10;
                                } else {
                                    debugCam->sub.nFrames--;
                                }

                                if (debugCam->sub.nFrames < -1) {
                                    if (debugCam->sub.nPoints < 5) {
                                        debugCam->sub.nFrames = -1;
                                    } else {
                                        debugCam->sub.nFrames = 0;
                                        for (i = 0; i < debugCam->sub.nPoints; i++) {
                                            debugCam->sub.nFrames += debugCam->sub.lookAt[i].nextPointFrame;
                                        }
                                        i = debugCam->sub.nFrames / debugCam->sub.nPoints;
                                        debugCam->sub.nFrames -= (s16)(i * 5);
                                    }
                                }
                                break;
                        }
                    }

                    if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_DRIGHT)) {
                        SFX_PLAY_CENTERED(NA_SE_SY_ATTENTION_ON);

                        switch (debugCam->sub.unk_0A) {
                            case 1:
                                if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_L)) {
                                    debugCam->sub.lookAt[debugCam->sub.unkIdx].nextPointFrame += 5;
                                } else {
                                    debugCam->sub.lookAt[debugCam->sub.unkIdx].nextPointFrame++;
                                }
                                break;
                            case 3:
                                debugCam->sub.mode++;
                                if (debugCam->sub.mode == 3) {
                                    debugCam->sub.mode = 0;
                                }
                                if (debugCam->sub.mode == 1) {
                                    debugCam->unk_78 = 2;
                                    for (i = 0; i < debugCam->sub.nPoints; i++) {
                                        DebugCamera_CutscenePointPosToVec3f(&debugCam->sub.lookAt[i].pos, &spD8);
                                        DebugCamera_WorldToPlayerLocalVec3s(temp_s6, &spD8, &debugCam->sub.lookAt[i].pos);
                                        DebugCamera_CutscenePointPosToVec3f(&debugCam->sub.position[i].pos, &spD8);
                                        DebugCamera_WorldToPlayerLocalVec3s(temp_s6, &spD8, &debugCam->sub.position[i].pos);
                                    }
                                } else {
                                    for (i = 0; i < debugCam->sub.nPoints; i++) {
                                        DebugCamera_PlayerLocalVec3sToWorldVec3f(temp_s6, &debugCam->sub.lookAt[i].pos, &spD8);
                                        DebugCamera_Vec3FToS(&spD8, &debugCam->sub.lookAt[i].pos);
                                        DebugCamera_PlayerLocalVec3sToWorldVec3f(temp_s6, &debugCam->sub.position[i].pos, &spD8);
                                        DebugCamera_Vec3FToS(&spD8, &debugCam->sub.position[i].pos);
                                    }
                                }
                                FALLTHROUGH;
                            case 4:
                                debugCam->sub.unk_0C = true;
                                break;
                            case 2:
                                if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_L)) {
                                    debugCam->sub.lookAt[debugCam->sub.unkIdx].cameraRoll += 5;
                                    debugCam->roll = debugCam->sub.lookAt[debugCam->sub.unkIdx].cameraRoll;
                                } else {
                                    debugCam->sub.lookAt[debugCam->sub.unkIdx].cameraRoll++;
                                    debugCam->roll = debugCam->sub.lookAt[debugCam->sub.unkIdx].cameraRoll;
                                }
                                debugCam->rollDegrees = debugCam->roll * 1.40625f;
                                break;
                        }
                    }
                    if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_DRIGHT)) {
                        if ((sDebugCamRepeatSfxTimer++ % 5) == 0) {
                            SFX_PLAY_CENTERED(NA_SE_SY_ATTENTION_ON);
                        }

                        switch (debugCam->sub.unk_0A) {
                            case 0:
                                if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_L)) {
                                    debugCam->sub.lookAt[debugCam->sub.unkIdx].viewAngle += 1.0f;
                                    debugCam->fov = debugCam->sub.lookAt[debugCam->sub.unkIdx].viewAngle;
                                } else {
                                    debugCam->sub.lookAt[debugCam->sub.unkIdx].viewAngle += 0.2f;
                                    debugCam->fov = debugCam->sub.lookAt[debugCam->sub.unkIdx].viewAngle;
                                }
                                break;
                            case 5:
                                if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_L)) {
                                    debugCam->sub.nFrames += 10;
                                } else {
                                    debugCam->sub.nFrames++;
                                }
                                if (&debugCam->at) {}
                                break;
                        }
                    }

                    DebugCamera_SetTextValue(debugCam->sub.lookAt[debugCam->sub.unkIdx].viewAngle, &sDebugCamTextViewAngle[10], 3);
                    DebugCamera_ScreenTextColored(
                        16, 20, (debugCam->sub.unk_0A == 0) ? DEBUG_CAM_TEXT_GREEN : DEBUG_CAM_TEXT_GOLD, sDebugCamTextViewAngle);
                    DebugCamera_SetTextValue(debugCam->sub.lookAt[debugCam->sub.unkIdx].nextPointFrame, &sDebugCamTextFrameCount[9],
                                             3);
                    DebugCamera_ScreenTextColored(
                        16, 21, (debugCam->sub.unk_0A == 1) ? DEBUG_CAM_TEXT_GREEN : DEBUG_CAM_TEXT_GOLD, sDebugCamTextFrameCount);
                    DebugCamera_SetTextValue(debugCam->sub.lookAt[debugCam->sub.unkIdx].cameraRoll, &sDebugCamTextRoll[10], 3);
                    DebugCamera_ScreenTextColored(
                        16, 22, (debugCam->sub.unk_0A == 2) ? DEBUG_CAM_TEXT_GREEN : DEBUG_CAM_TEXT_GOLD, sDebugCamTextRoll);
                    DebugCamera_ScreenTextColored(
                        15, 23, (debugCam->sub.unk_0A == 3) ? DEBUG_CAM_TEXT_GREEN : DEBUG_CAM_TEXT_GOLD,
                        (debugCam->sub.mode == 1)   ? sDebugCamTextModeRelative
                        : (debugCam->sub.mode == 0) ? *sDebugCamTextModes
                                                    : sDebugCamTextModeFixed);
                    if (debugCam->sub.unk_0C) {
                        sDebugCamTextViewAngle[80] = '>';
                    } else {
                        sDebugCamTextViewAngle[80] = '<';
                    }

                    sDebugCamTextViewAngle[81] = ' ';
                    sDebugCamTextViewAngle[94] = ' ';

                    if (debugCam->sub.unk_0C) {
                        sDebugCamTextViewAngle[95] = '>';
                    } else {
                        sDebugCamTextViewAngle[95] = '<';
                    }
                    sDebugCamTextViewAngle[96] = '\0';
                    DebugCamera_ScreenTextColored(
                        15, 24, (debugCam->sub.unk_0A == 4) ? DEBUG_CAM_TEXT_GREEN : DEBUG_CAM_TEXT_GOLD, sDebugCamTextCenter);
                    DebugCamera_SetTextValue(debugCam->sub.nFrames, &sDebugCamTextPlayTime[10], 5);
                    DebugCamera_ScreenTextColored(
                        15, 25, (debugCam->sub.unk_0A == 5) ? DEBUG_CAM_TEXT_GREEN : DEBUG_CAM_TEXT_GOLD,
                        (debugCam->sub.nFrames == -1) ? *sDebugCamTextMaxTime : sDebugCamTextPlayTime);
                    break;
            }

            if (debugCam->sub.mode != 1) {
                DebugCamera_ScreenTextColored(
                    3, 22,
                    ((debugCam->sub.unk_08 == 1) && (debugCam->sub.unk_0A == 4) && !sDebugCamLookAtSelected) ? DEBUG_CAM_TEXT_GREEN
                    : !sDebugCamLookAtSelected                                                               ? DEBUG_CAM_TEXT_GOLD
                                                                                                : DEBUG_CAM_TEXT_ORANGE,
                    sDebugCamTextLookAtPos);
                sp110 = 'X';
                DebugCamera_SetTextValue(debugCam->at.x, &sp111, 6);
                DebugCamera_ScreenTextColored(3, 23, DEBUG_CAM_TEXT_BROWN, &sp110);
                sp110 = 'Y';
                DebugCamera_SetTextValue(debugCam->at.y, &sp111, 6);
                DebugCamera_ScreenTextColored(3, 24, DEBUG_CAM_TEXT_BROWN, &sp110);
                sp110 = 'Z';
                DebugCamera_SetTextValue(debugCam->at.z, &sp111, 6);
                DebugCamera_ScreenTextColored(3, 25, DEBUG_CAM_TEXT_BROWN, &sp110);
                DebugCamera_ScreenTextColored(30, 22,
                                              ((debugCam->sub.unk_08 == 1) && (debugCam->sub.unk_0A == 4) && sDebugCamLookAtSelected)
                                                  ? DEBUG_CAM_TEXT_GREEN
                                              : sDebugCamLookAtSelected ? DEBUG_CAM_TEXT_GOLD
                                                           : DEBUG_CAM_TEXT_ORANGE,
                                              sDebugCamTextCameraPos);
                sp110 = 'X';
                DebugCamera_SetTextValue(debugCam->eye.x, &sp111, 6);
                DebugCamera_ScreenTextColored(30, 23, DEBUG_CAM_TEXT_BROWN, &sp110);
                sp110 = 'Y';
                DebugCamera_SetTextValue(debugCam->eye.y, &sp111, 6);
                DebugCamera_ScreenTextColored(30, 24, DEBUG_CAM_TEXT_BROWN, &sp110);
                sp110 = 'Z';
                DebugCamera_SetTextValue(debugCam->eye.z, &sp111, 6);
                DebugCamera_ScreenTextColored(30, 25, DEBUG_CAM_TEXT_BROWN, &sp110);
            } else {
                if (sDebugCamTextKeyframe[0]) {}
                spFC = OLib_Vec3fDiffToVecGeo(sp90, sp7C);
                spFC.yaw -= cam->playerPosRot.rot.y;
                DebugCamera_ScreenTextColored(
                    3, 22,
                    ((debugCam->sub.unk_08 == 1) && (debugCam->sub.unk_0A == 4) && !sDebugCamLookAtSelected) ? DEBUG_CAM_TEXT_GREEN
                    : !sDebugCamLookAtSelected                                                               ? DEBUG_CAM_TEXT_GOLD
                                                                                                : DEBUG_CAM_TEXT_ORANGE,
                    sDebugCamTextLookAtPos);
                DebugCamera_SetTextValue(CAM_BINANG_TO_DEG(spFC.pitch), &sDebugCamTextXRotation[10], 4);
                DebugCamera_ScreenTextColored(3, 23, DEBUG_CAM_TEXT_ORANGE, sDebugCamTextXRotation);
                DebugCamera_SetTextValue(CAM_BINANG_TO_DEG(spFC.yaw), &sDebugCamTextYRotation[10], 4);
                DebugCamera_ScreenTextColored(3, 24, DEBUG_CAM_TEXT_ORANGE, sDebugCamTextYRotation);
                DebugCamera_SetTextValue(spFC.r, &sDebugCamTextDistance[7], 6);
                DebugCamera_ScreenTextColored(3, 25, DEBUG_CAM_TEXT_ORANGE, sDebugCamTextDistance);
                spFC = OLib_Vec3fDiffToVecGeo(sp90, sp80);
                spFC.yaw -= cam->playerPosRot.rot.y;
                DebugCamera_ScreenTextColored(30, 22,
                                              ((debugCam->sub.unk_08 == 1) && (debugCam->sub.unk_0A == 4) && sDebugCamLookAtSelected)
                                                  ? DEBUG_CAM_TEXT_GREEN
                                              : sDebugCamLookAtSelected ? DEBUG_CAM_TEXT_GOLD
                                                           : DEBUG_CAM_TEXT_ORANGE,
                                              sDebugCamTextCameraPos);
                DebugCamera_SetTextValue(CAM_BINANG_TO_DEG(spFC.pitch), &sDebugCamTextXRotation[10], 4);
                DebugCamera_ScreenTextColored(28, 23, DEBUG_CAM_TEXT_ORANGE, sDebugCamTextXRotation);
                DebugCamera_SetTextValue(CAM_BINANG_TO_DEG(spFC.yaw), &sDebugCamTextYRotation[10], 4);
                DebugCamera_ScreenTextColored(28, 24, DEBUG_CAM_TEXT_ORANGE, sDebugCamTextYRotation);
                DebugCamera_SetTextValue(spFC.r, &sDebugCamTextDistance[7], 6);
                DebugCamera_ScreenTextColored(28, 25, DEBUG_CAM_TEXT_ORANGE, sDebugCamTextDistance);
            }

            DebugDisplay_AddObject(debugCam->at.x, debugCam->at.y + 1.0f, debugCam->at.z, 0, 0, 0, 0.02f, 2.0f, 0.02f,
                                   0xFF, 0xFF, 0x7F, 0x40, 0, cam->play->view.gfxCtx);
            DebugDisplay_AddObject(debugCam->at.x, debugCam->at.y + 1.0f, debugCam->at.z, 0, 0, 0, 2.0f, 0.02f, 0.02f,
                                   0x7F, 0xFF, 0xFF, 0x40, 0, cam->play->view.gfxCtx);
            DebugDisplay_AddObject(debugCam->at.x, debugCam->at.y + 1.0f, debugCam->at.z, 0, 0, 0, 0.02f, 0.02f, 2.0f,
                                   0xFF, 0x7F, 0xFF, 0x40, 0, cam->play->view.gfxCtx);
            if (debugCam->sub.unk_08 == 2) {
                for (i = 0; i < (debugCam->sub.nPoints - 1); i++) {
                    if (debugCam->sub.mode != 1) {
                        DebugCamera_CutscenePointPosToVec3f(&(debugCam->sub.position + i)->pos, &spAC);
                        DebugCamera_CutscenePointPosToVec3f(&(debugCam->sub.lookAt + i)->pos, &spB8);
                    } else {
                        DebugCamera_PlayerLocalVec3sToWorldVec3f(temp_s6, &(debugCam->sub.lookAt + i)->pos, &spB8);
                        DebugCamera_PlayerLocalVec3sToWorldVec3f(temp_s6, &(debugCam->sub.position + i)->pos, &spAC);
                    }
                    spFC = OLib_Vec3fDiffToVecGeo(&spAC, &spB8);
                    spAA = debugCam->sub.lookAt[i].cameraRoll * 0xB6;
                    if (i == debugCam->sub.unkIdx) {
                        DebugDisplay_AddObject(spAC.x, spAC.y, spAC.z, spFC.pitch * -1, spFC.yaw, spAA, .5f, .5f, .5f,
                                               0x7F, 0xFF, 0x7F, 0x80, 5, cam->play->view.gfxCtx);
                        DebugDisplay_AddObject(spB8.x, spB8.y, spB8.z, spFC.pitch * -1, spFC.yaw, spAA, 1.5f, 2.0f,
                                               1.0f, 0x7F, 0xFF, 0x7F, 0x80, 4, cam->play->view.gfxCtx);
                    } else {
                        DebugDisplay_AddObject(spAC.x, spAC.y, spAC.z, spFC.pitch * -1, spFC.yaw, spAA, .5f, .5f, .5f,
                                               0xFF, 0x7F, 0x7F, 0x80, 5, cam->play->view.gfxCtx);
                        DebugDisplay_AddObject(spB8.x, spB8.y, spB8.z, spFC.pitch * -1, spFC.yaw, spAA, 1.5f, 2.0f,
                                               1.0f, 0xFF, 0x7F, 0x7F, 0x80, 4, cam->play->view.gfxCtx);
                    }
                }
            }
        }
    } else {
        OREG(0) = 8;
        debugCam->roll = 0;
        debugCam->fov = 60.0f;
        debugCam->rollDegrees = debugCam->roll * 1.40625f;
        if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_CLEFT)) {
            SFX_PLAY_CENTERED(NA_SE_SY_CURSOR);
            debugCam->unk_78 = (debugCam->unk_78 + 1) % 3;
            debugCam->unk_38 = -1;
        }

        DebugCamera_ScreenTextColored(14, 5, DEBUG_CAM_TEXT_YELLOW, sDebugCamTextDebugCamera);
        DebugCamera_ScreenTextColored(9, 6, (debugCam->unk_78 == 0) ? DEBUG_CAM_TEXT_GREEN : DEBUG_CAM_TEXT_GOLD,
                                      sDebugCamTextCenterPoint);
        DebugCamera_ScreenTextColored(17, 6, (debugCam->unk_78 == 1) ? DEBUG_CAM_TEXT_GREEN : DEBUG_CAM_TEXT_GOLD,
                                      sDebugCamTextOrigin);
        DebugCamera_ScreenTextColored(24, 6, (debugCam->unk_78 == 2) ? DEBUG_CAM_TEXT_GREEN : DEBUG_CAM_TEXT_GOLD,
                                      sDebugCamTextPlayerPos);
        DebugCamera_ScreenTextColored(3, 22, sDebugCamLookAtSelected ? DEBUG_CAM_TEXT_ORANGE : DEBUG_CAM_TEXT_GOLD, sDebugCamTextLookAtPos);
        sp110 = 'X';
        DebugCamera_SetTextValue(debugCam->at.x, &sp111, 6);
        DebugCamera_ScreenTextColored(3, 23, DEBUG_CAM_TEXT_BROWN, &sp110);
        sp110 = 'Y';
        DebugCamera_SetTextValue(debugCam->at.y, &sp111, 6);
        DebugCamera_ScreenTextColored(3, 24, DEBUG_CAM_TEXT_BROWN, &sp110);
        sp110 = 'Z';
        DebugCamera_SetTextValue(debugCam->at.z, &sp111, 6);
        DebugCamera_ScreenTextColored(3, 25, DEBUG_CAM_TEXT_BROWN, &sp110);
        DebugCamera_ScreenTextColored(30, 22, sDebugCamLookAtSelected ? DEBUG_CAM_TEXT_GOLD : DEBUG_CAM_TEXT_ORANGE, sDebugCamTextCameraPos);
        sp110 = 'X';
        DebugCamera_SetTextValue(debugCam->eye.x, &sp111, 6);
        DebugCamera_ScreenTextColored(30, 23, DEBUG_CAM_TEXT_BROWN, &sp110);
        sp110 = 'Y';
        DebugCamera_SetTextValue(debugCam->eye.y, &sp111, 6);
        DebugCamera_ScreenTextColored(30, 24, DEBUG_CAM_TEXT_BROWN, &sp110);
        sp110 = 'Z';
        DebugCamera_SetTextValue(debugCam->eye.z, &sp111, 6);
        DebugCamera_ScreenTextColored(30, 25, DEBUG_CAM_TEXT_BROWN, &sp110);
        DebugCamera_ScreenTextColored(13, 24, DEBUG_CAM_TEXT_ORANGE, !sDebugCamLookAtSelected ? sDebugCamTextArrowsRight : sDebugCamTextArrowsLeft);
        DebugCamera_SetTextValue(CAM_BINANG_TO_DEG(sp104.pitch), &sDebugCamTextXRotation[11], 4);
        DebugCamera_ScreenTextColored(15, 23, DEBUG_CAM_TEXT_ORANGE, sDebugCamTextXRotation);
        DebugCamera_SetTextValue(CAM_BINANG_TO_DEG(sp104.yaw), &sDebugCamTextYRotation[11], 4);
        DebugCamera_ScreenTextColored(15, 24, DEBUG_CAM_TEXT_ORANGE, sDebugCamTextYRotation);
        DebugCamera_SetTextValue(sp104.r, &sDebugCamTextDistance[8], 6);
        DebugCamera_ScreenTextColored(15, 25, DEBUG_CAM_TEXT_ORANGE, sDebugCamTextDistance);
        if (debugCam->unk_3C) {
            DebugCamera_ScreenTextColored(16, 26, DEBUG_CAM_TEXT_PEACH, sDebugCamTextCenterLock);
        } else {
            DebugCamera_ScreenTextColored(16, 26, DEBUG_CAM_TEXT_PEACH, sDebugCamTextCenterFree);
        }

        sDebugCamUnusedTimer++;
        sDebugCamUnusedTimer %= 50;

        spA0 = OLib_Vec3fDiffToVecGeo(&cam->eye, &cam->at);
        DebugDisplay_AddObject(debugCam->at.x, debugCam->at.y + 1.0f, debugCam->at.z, 0, 0, 0, 0.02f, 2.0f, 0.02f, 0xFF,
                               0xFF, 0x7F, 0x2D, 0, cam->play->view.gfxCtx);
        DebugDisplay_AddObject(debugCam->at.x, debugCam->at.y + 1.0f, debugCam->at.z, 0, 0, 0, 2.0f, 0.02f, 0.02f, 0x7F,
                               0xFF, 0xFF, 0x2D, 0, cam->play->view.gfxCtx);
        DebugDisplay_AddObject(debugCam->at.x, debugCam->at.y + 1.0f, debugCam->at.z, 0, 0, 0, 0.02f, 0.02f, 2.0f, 0xFF,
                               0x7F, 0xFF, 0x2D, 0, cam->play->view.gfxCtx);
        DebugDisplay_AddObject(cam->eye.x, cam->eye.y, cam->eye.z, spA0.pitch * -1, spA0.yaw, 0, .5f, .5f, .5f, 0xFF,
                               0x7F, 0x7F, 0x80, 5, cam->play->view.gfxCtx);
        DebugDisplay_AddObject(cam->at.x, cam->at.y, cam->at.z, spA0.pitch * -1, spA0.yaw, 0, 1.5f, 2.0f, 1.0f, 0xFF,
                               0x7F, 0x7F, 0x80, 4, cam->play->view.gfxCtx);
        spA0 = OLib_Vec3fDiffToVecGeo(&cam->eyeNext, &cam->at);
        DebugDisplay_AddObject(cam->eyeNext.x, cam->eyeNext.y, cam->eyeNext.z, spA0.pitch * -1, spA0.yaw, 0, .5f, .5f,
                               .5f, 0xFF, 0xC0, 0x7F, 0x50, 5, cam->play->view.gfxCtx);
    }
}

static s16 sCurFileIdx;
static s16 sLastFileIdx; // holds the file index of the slot to move
// is the size correct? todo: add ALIGN32 for sizeof in Mempak functions, replace 0xF with sizeof()
static DebugCamCut sDebugCamCuts[16];
static char sDebugCamLetterStatus[0x80];
static char sLetters[26];
static char sDraggedCutLetter;
static s32 sAllocSize;

s32 DebugCamera_GetFirstAvailableLetter(void) {
    s32 i;

    for (i = 0; i < ARRAY_COUNT(sLetters); i++) {
        switch (sLetters[i]) {
            case 'O':
                break;
            default:
                return MEMPAK_INDEX_TO_LETTER(i);
        }
    }
    return '?';
}

char DebugCamera_InitCut(s32 idx, DebugCamSub* sub) {
    s32 i;

    sDebugCamCuts[idx].unk_01 = 0x61;
    sDebugCamCuts[idx].letter = DebugCamera_GetFirstAvailableLetter();
    sDebugCamLetterStatus[0x3F + sDebugCamCuts[idx].letter] = 'O';

    i = sub->nPoints * sizeof(CutsceneCameraPoint);
    sDebugCamCuts[idx].lookAt = DEBUG_ARENA_MALLOC(i, "../db_camera.c", 2748);
    if (sDebugCamCuts[idx].lookAt == NULL) {
        // "Debug camera memory allocation failure"
        PRINTF("%s: %d: デバッグカメラ メモリ確保失敗！！\n", "../db_camera.c", 2751);
        return '?';
    }

    sDebugCamCuts[idx].position = DEBUG_ARENA_MALLOC(i, "../db_camera.c", 2754);
    if (sDebugCamCuts[idx].position == NULL) {
        // "Debug camera memory allocation failure"
        PRINTF("%s: %d: デバッグカメラ メモリ確保失敗！！\n", "../db_camera.c", 2757);
        DEBUG_ARENA_FREE(sDebugCamCuts[idx].lookAt, "../db_camera.c", 2758);
        sDebugCamCuts[idx].lookAt = NULL;
        return '?';
    }

    sDebugCamCuts[idx].mode = sub->mode;
    sDebugCamCuts[idx].nFrames = sub->nFrames;
    sDebugCamCuts[idx].nPoints = sub->nPoints;

    for (i = 0; i < sub->nPoints; i++) {
        sDebugCamCuts[idx].lookAt[i] = sub->lookAt[i];
        sDebugCamCuts[idx].position[i] = sub->position[i];
    }

    return sDebugCamCuts[idx].letter;
}

void DebugCamera_ResetCut(s32 idx, s32 shouldFree) {
    if (sDebugCamCuts[idx].letter != '?') {
        sDebugCamLetterStatus[0x3F + sDebugCamCuts[idx].letter] = 'X';
    }

    if (shouldFree) {
        DEBUG_ARENA_FREE(sDebugCamCuts[idx].lookAt, "../db_camera.c", 2784);
        DEBUG_ARENA_FREE(sDebugCamCuts[idx].position, "../db_camera.c", 2785);
    }

    sDebugCamCuts[idx].letter = '?';
    sDebugCamCuts[idx].lookAt = NULL;
    sDebugCamCuts[idx].position = NULL;
    sDebugCamCuts[idx].mode = 0;
    sDebugCamCuts[idx].nFrames = 0;
    sDebugCamCuts[idx].nPoints = 0;
}

s32 DebugCamera_CalcMempakAllocSize(void) {
    s32 i;

    sAllocSize = 0;
    for (i = 0; i < ARRAY_COUNT(sDebugCamCuts) - 1; i++) {
        if (sDebugCamCuts[i].letter != '?') {
            sAllocSize += ALIGN32(sDebugCamCuts[i].nPoints * sizeof(CutsceneCameraPoint)) * 2;
        }
    }
    sAllocSize += 0x100;
    sAllocSize = ALIGN256(sAllocSize);
    return sAllocSize;
}

s32 DebugCamera_GetMempakAllocSize(void) {
    return sAllocSize;
}

s32 DebugCamera_LoadCallback(char* c) {
    s32 i;
    s32 size;
    s32 off;

    for (i = 0; i < ARRAY_COUNT(sDebugCamCuts) - 1; i++) {
        if (sDebugCamCuts[i].letter != '?') {
            DebugCamera_ResetCut(i, true);
            sLetters[i] = 'X';
        }
    }

    if (!Mempak_Read(DEBUG_CAM_CONTROLLER_PORT, *c, sDebugCamCuts, 0, sizeof(sDebugCamCuts))) {
        return false;
    }

    off = sizeof(sDebugCamCuts);
    for (i = 0; i < ARRAY_COUNT(sDebugCamCuts) - 1; i++) {
        if (sDebugCamCuts[i].letter != '?') {
            size = sDebugCamCuts[i].nPoints * sizeof(CutsceneCameraPoint);

            sDebugCamCuts[i].lookAt = DEBUG_ARENA_MALLOC(ALIGN32(size), "../db_camera.c", 2844);
            if (sDebugCamCuts[i].lookAt == NULL) {
                // "Debug camera memory allocation failure"
                PRINTF("%s: %d: デバッグカメラ メモリ確保失敗！！\n", "../db_camera.c", 2847);
                return false;
            }
            if (!Mempak_Read(DEBUG_CAM_CONTROLLER_PORT, *c, sDebugCamCuts[i].lookAt, off, ALIGN32(size))) {
                return false;
            }
            off += ALIGN32(size);

            sDebugCamCuts[i].position = DEBUG_ARENA_MALLOC(ALIGN32(size), "../db_camera.c", 2855);
            if (sDebugCamCuts[i].position == NULL) {
                // "Debug camera memory allocation failure"
                PRINTF("%s: %d: デバッグカメラ メモリ確保失敗！！\n", "../db_camera.c", 2858);
                return false;
            }
            if (!Mempak_Read(DEBUG_CAM_CONTROLLER_PORT, *c, sDebugCamCuts[i].position, off, ALIGN32(size))) {
                return false;
            }
            off += ALIGN32(size);

            sDebugCamLetterStatus[0x3F + sDebugCamCuts[i].letter] = 'O';
        }
    }

    return true;
}

s32 DebugCamera_SaveCallback(char* c) {
    STACK_PADS(s32, 2);
    s32 ret;
    u32 freeSize;
    s32 off;
    s32 size;
    s32 i;

    ret = Mempak_GetFileSize(DEBUG_CAM_CONTROLLER_PORT, *c);
    freeSize = Mempak_GetFreeBytes(DEBUG_CAM_CONTROLLER_PORT);

    if ((u32)sAllocSize < (freeSize + ret)) {
        if (!Mempak_CreateFile(DEBUG_CAM_CONTROLLER_PORT, c, sAllocSize)) {
            return false;
        }

        if (!Mempak_Write(DEBUG_CAM_CONTROLLER_PORT, *c, sDebugCamCuts, 0, sizeof(sDebugCamCuts))) {
            Mempak_DeleteFile(DEBUG_CAM_CONTROLLER_PORT, *c);
            return false;
        }

        off = sizeof(sDebugCamCuts);
        for (i = 0; i < ARRAY_COUNT(sDebugCamCuts) - 1; i++) {
            if (sDebugCamCuts[i].letter != '?') {
                size = sDebugCamCuts[i].nPoints * sizeof(CutsceneCameraPoint);

                ret = Mempak_Write(DEBUG_CAM_CONTROLLER_PORT, *c, sDebugCamCuts[i].lookAt, off, ALIGN32(size));
                if (!ret) {
                    break;
                }
                off += ALIGN32(size);

                ret = Mempak_Write(DEBUG_CAM_CONTROLLER_PORT, *c, sDebugCamCuts[i].position, off, ALIGN32(size));
                if (!ret) {
                    break;
                }

                off += ALIGN32(size);
            }
            ret = true;
        }

        if (ret) {
            return *c;
        } else {
            Mempak_DeleteFile(DEBUG_CAM_CONTROLLER_PORT, *c);
            return false;
        }
    }

    return false;
}

s32 DebugCamera_ClearCallback(char* c) {
    return Mempak_DeleteFile(DEBUG_CAM_CONTROLLER_PORT, *c);
}

void DebugCamera_DrawSlotLetters(char* str, s16 y, s16 x, s32 colorIndex) {
    s32 i;

    for (i = 0; i < ARRAY_COUNT(sDebugCamCuts) - 1; i++) {
        str[i * 2 + 1] = sDebugCamCuts[i].letter;
        str[i * 2 + 0] = '-';
    }

    str[0x14] = str[i * 2 + 1] = '\0';
    DebugCamera_ScreenTextColored(x, y, colorIndex, str);
    str[0x14] = str[i * 2 + 0] = '-';
    DebugCamera_ScreenTextColored(20 + x, y, colorIndex, str + 0x14);
}

void DebugCamera_PrintAllCuts(UNUSED Camera* cam) {
    s32 i;

    SFX_PLAY_CENTERED(NA_SE_SY_GET_RUPY);
    PRINTF("@@@\n@@@\n@@@/* ****** spline point data ** start here ***** */\n@@@\n");

    for (i = 0; i < ARRAY_COUNT(sDebugCamCuts) - 1; i++) {
        DebugCamCut* cut = &sDebugCamCuts[i];
        if (cut->nPoints != 0) {
            if (i != 0) {
                PRINTF("@@@\n@@@/* ** %d ** */\n@@@\n", i);
            }

            DebugCamera_PrintPoints("Lookat", cut->nPoints, cut->lookAt);
            DebugCamera_PrintPoints("Position", cut->nPoints, cut->position);
            PRINTF("@@@static short  nPoints = %d;\n@@@\n", cut->nPoints);
            PRINTF("@@@static short  nFrames = %d;\n@@@\n", cut->nFrames);
            PRINTF("@@@static short  Mode = %d;\n@@@\n", cut->mode);
        }
    }

    PRINTF("@@@\n@@@\n@@@/* ****** spline point data ** finish! ***** */\n@@@\n");
}

char sDebugCamTextPlaybackFrame[] = GFXP_KATAKANA "ﾌﾚ-ﾑ         ";
char sDebugCamTextTotal[] = GFXP_KATAKANA "ﾄ-ﾀﾙ         ";
char sDebugCamTextKeyFrame[] = GFXP_KATAKANA "ｷ-     /   ";

s32 DebugCamera_AdvanceStoredCutPlayback(Camera* cam, DebugCam* debugCam) {
    STACK_PADS(s32, 2);

    while (sDebugCamCuts[sCurrentCutIdx].letter == '?') {
        sCurrentCutIdx++;
        if (sCurrentCutIdx >= ARRAY_COUNT(sDebugCamCuts) - 1) {
            sDebugCamAnim.curFrame = 0.0f;
            sDebugCamAnim.unk_04 = 0;
            sDebugCamAnim.keyframe = 0;
            sDebugCamAnim.unk_0A = 0;
            sCurrentCutIdx = 0;
            return 0;
        }
    }

    if (!CutsceneSpline_Update(&sDebugCamAnim.positionPos, &sDebugCamAnim.roll, &sDebugCamAnim.fov,
                       sDebugCamCuts[sCurrentCutIdx].position, &sDebugCamAnim.keyframe, &sDebugCamAnim.curFrame) &&
        !CutsceneSpline_Update(&sDebugCamAnim.lookAtPos, &sDebugCamAnim.roll, &sDebugCamAnim.fov,
                       sDebugCamCuts[sCurrentCutIdx].lookAt, &sDebugCamAnim.keyframe, &sDebugCamAnim.curFrame)) {

        sDebugCamTextKeyFrame[7] = ((sDebugCamAnim.keyframe + 1) / 10) + '0';
        sDebugCamTextKeyFrame[8] = ((sDebugCamAnim.keyframe + 1) % 10) + '0';
        sDebugCamTextKeyFrame[10] = ((sDebugCamCuts[sCurrentCutIdx].nPoints - 5) / 10) + '0';
        sDebugCamTextKeyFrame[11] = ((sDebugCamCuts[sCurrentCutIdx].nPoints - 5) % 10) + '0';
        DebugCamera_SetTextValue(sDebugCamAnim.unk_04, &sDebugCamTextPlaybackFrame[10], 4);
        DebugCamera_ScreenTextColored(15, 22, DEBUG_CAM_TEXT_ORANGE, sDebugCamTextPlaybackFrame);
        DebugCamera_SetTextValue(sDebugCamAnim.unk_0C, &sDebugCamTextTotal[10], 4);
        DebugCamera_ScreenTextColored(15, 23, DEBUG_CAM_TEXT_ORANGE, sDebugCamTextTotal);
        DebugCamera_ScreenTextColored(15, 24, DEBUG_CAM_TEXT_ORANGE, sDebugCamTextKeyFrame);
        DebugCamera_ScreenTextColored(16, 26, DEBUG_CAM_TEXT_PEACH, sDebugCamTextPlaying);

        sDebugCamAnim.unk_04++;
        sDebugCamAnim.unk_0C++;

        if (sDebugCamCuts[sCurrentCutIdx].nFrames > 0 && sDebugCamCuts[sCurrentCutIdx].nFrames < sDebugCamAnim.unk_04) {
            sCurrentCutIdx++;
            sDebugCamAnim.curFrame = 0.0f;
            sDebugCamAnim.unk_04 = 0;
            sDebugCamAnim.keyframe = 0;
            return sCurrentCutIdx | 0x8000;
        }

        if (sDebugCamCuts[sCurrentCutIdx].mode != 1) {
            DebugCamera_CopyVec3f(&sDebugCamAnim.positionPos, &debugCam->eye);
            DebugCamera_CopyVec3f(&sDebugCamAnim.lookAtPos, &debugCam->at);
        } else {
            DebugCamera_PlayerLocalToWorldVec3f(&cam->playerPosRot, &sDebugCamAnim.lookAtPos, &debugCam->at);
            DebugCamera_PlayerLocalToWorldVec3f(&cam->playerPosRot, &sDebugCamAnim.positionPos, &debugCam->eye);
        }

        debugCam->fov = sDebugCamAnim.fov;
        debugCam->roll = sDebugCamAnim.roll;
        debugCam->rollDegrees = sDebugCamAnim.roll * (360.0f / 256.0f);

    } else {
        sCurrentCutIdx++;
        sDebugCamAnim.keyframe = 0;
        sDebugCamAnim.curFrame = 0.0f;
        sDebugCamAnim.unk_04 = 0;
        if (sCurrentCutIdx == ARRAY_COUNT(sDebugCamCuts) - 1) {
            sCurrentCutIdx = 0;
            sDebugCamAnim.curFrame = 0.0f;
            sDebugCamAnim.keyframe = 0;
            sDebugCamAnim.unk_0A = 0;
            return -1;
        }
    }

    return sCurrentCutIdx | 0x8000;
}

void DebugCamera_Reset(UNUSED Camera* cam, DebugCam* debugCam) {
    s32 i;

    sDraggedCutLetter = '*';
    for (i = 0; i < ARRAY_COUNT(sLetters); i++) {
        sLetters[i] = 'X';
    }

    for (i = 0; i < 0xF; i++) {
        DebugCamera_ResetCut(i, false);
    }
    sDebugCamPtr = debugCam;
    sCurrentCutIdx = 0;
    sCurFileIdx = 0;
    sLastFileIdx = -1;
    sDebugCamAnim.unk_0A = 0;
}

s32 DebugCamera_UpdateDemoControl(DebugCam* debugCam, Camera* cam) {
    static s32 sMempakFiles;
    static u32 sDebugCamColors[] = {
        DEBUG_CAM_TEXT_GOLD,  DEBUG_CAM_TEXT_GOLD, DEBUG_CAM_TEXT_GOLD,
        DEBUG_CAM_TEXT_GREEN, DEBUG_CAM_TEXT_GOLD, DEBUG_CAM_TEXT_GOLD,
    };
    static s32 sMempakFilesize = 0;
    s32 i;
    s32 idx1;
    s32 idx2;
    s16 idx3;
    char sp74[(ARRAY_COUNT(sDebugCamCuts) - 1 + 4) * 2];
    DebugCamCut sp64;
    VecGeo sp5C;
    s32 (*callbacks[])(char*) = { DebugCamera_SaveCallback, DebugCamera_LoadCallback, DebugCamera_ClearCallback };

    DebugCamera_ScreenTextColored(14, 5, DEBUG_CAM_TEXT_YELLOW, sDebugCamTextDemoControl); // DEMO CONTROL

    idx1 = sCurFileIdx >> 1;
    idx2 = sLastFileIdx >> 1;

    switch (debugCam->sub.demoCtrlActionIdx) {
        case ACTION_SAVE:
        case ACTION_LOAD:
        case ACTION_CLEAR:
            switch (debugCam->sub.demoCtrlMenu) {

                case DEMO_CTRL_MENU(ACTION_SAVE, MENU_INFO):
                case DEMO_CTRL_MENU(ACTION_LOAD, MENU_INFO):
                case DEMO_CTRL_MENU(ACTION_CLEAR, MENU_INFO): {
                    if ((1 << sCurFileIdx) & sMempakFiles) {
                        if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_DLEFT) ||
                            CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_DRIGHT)) {
                            SFX_PLAY_CENTERED(NA_SE_SY_CURSOR);
                            debugCam->sub.demoCtrlToggleSwitch ^= 1;
                        }
                        sDebugCamTextKeyframe[41][9] = MEMPAK_INDEX_TO_LETTER(sCurFileIdx);
                        DebugCamera_ScreenTextColored(10, 7, DEBUG_CAM_TEXT_WHITE, sDebugCamTextKeyframe[41]);
                        DebugCamera_ScreenTextColored(16, 7, DEBUG_CAM_TEXT_WHITE,
                                                      sDebugCamTextMempak[debugCam->sub.demoCtrlActionIdx]);
                        DebugCamera_ScreenTextColored(20, 7, DEBUG_CAM_TEXT_WHITE, sDebugCamTextConfirm[0]);

                        DebugCamera_ScreenTextColored(
                            17, 8, debugCam->sub.demoCtrlToggleSwitch ? DEBUG_CAM_TEXT_GOLD : DEBUG_CAM_TEXT_GREEN,
                            sDebugCamTextYes);
                        DebugCamera_ScreenTextColored(
                            21, 8, debugCam->sub.demoCtrlToggleSwitch ? DEBUG_CAM_TEXT_GREEN : DEBUG_CAM_TEXT_GOLD,
                            sDebugCamTextNo);

                        if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_A)) {
                            if (debugCam->sub.demoCtrlToggleSwitch == 0) {
                                SFX_PLAY_CENTERED(NA_SE_SY_DECIDE);
                                debugCam->sub.demoCtrlMenu++;
                            } else {
                                SFX_PLAY_CENTERED(NA_SE_SY_CANCEL);
                                debugCam->sub.demoCtrlMenu = 0;
                            }
                        }
                    } else {
                        if (debugCam->sub.demoCtrlMenu == 100) {
                            debugCam->sub.demoCtrlMenu++;
                        } else {
                            debugCam->sub.demoCtrlToggleSwitch ^= 1;
                            sDebugCamTextFile[9] = MEMPAK_INDEX_TO_LETTER(sCurFileIdx);
                            DebugCamera_ScreenTextColored(13, 7, DEBUG_CAM_TEXT_WHITE,
                                                          sDebugCamTextConfirm[-1]); // todo: find something better
                            DebugCamera_ScreenTextColored(18, 7, DEBUG_CAM_TEXT_WHITE, sDebugCamTextCannotFind);
                            DebugCamera_ScreenTextColored(
                                13, 9, debugCam->sub.demoCtrlToggleSwitch ? DEBUG_CAM_TEXT_PEACH : DEBUG_CAM_TEXT_BLUE,
                                "PRESS B BUTTON");
                        }
                    }
                    if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_B)) {
                        SFX_PLAY_CENTERED(NA_SE_SY_CANCEL);
                        debugCam->sub.demoCtrlMenu = 0;
                        return 1;
                    }
                    goto block_2;
                }

                case DEMO_CTRL_MENU(ACTION_SAVE, MENU_CALLBACK):
                case DEMO_CTRL_MENU(ACTION_LOAD, MENU_CALLBACK):
                case DEMO_CTRL_MENU(ACTION_CLEAR, MENU_CALLBACK): {
                    sDebugCamTextKeyframe[41][9] = MEMPAK_INDEX_TO_LETTER(sCurFileIdx);
                    DebugCamera_ScreenTextColored(12, 7, DEBUG_CAM_TEXT_WHITE, sDebugCamTextKeyframe[41]);
                    DebugCamera_ScreenTextColored(18, 7, DEBUG_CAM_TEXT_WHITE,
                                                  sDebugCamTextMempak[debugCam->sub.demoCtrlActionIdx]);
                    DebugCamera_ScreenTextColored(22, 7, DEBUG_CAM_TEXT_WHITE, sDebugCamTextInProgress[0]);

                    if (callbacks[debugCam->sub.demoCtrlActionIdx - 1](&sDebugCamTextFile[9])) {
                        debugCam->sub.demoCtrlMenu++;
                        return 1;
                    } else {
                        debugCam->sub.demoCtrlMenu += 8;
                        return 1;
                    }
                }

                case DEMO_CTRL_MENU(ACTION_SAVE, MENU_SUCCESS):
                case DEMO_CTRL_MENU(ACTION_LOAD, MENU_SUCCESS):
                case DEMO_CTRL_MENU(ACTION_CLEAR, MENU_SUCCESS): {
                    debugCam->sub.demoCtrlToggleSwitch ^= 1;
                    sDebugCamTextKeyframe[41][9] = MEMPAK_INDEX_TO_LETTER(sCurFileIdx);
                    DebugCamera_ScreenTextColored(13, 7, DEBUG_CAM_TEXT_WHITE, sDebugCamTextKeyframe[41]);
                    DebugCamera_ScreenTextColored(19, 7, DEBUG_CAM_TEXT_WHITE,
                                                  sDebugCamTextMempak[debugCam->sub.demoCtrlMenu / 100]);
                    DebugCamera_ScreenTextColored(23, 7, DEBUG_CAM_TEXT_WHITE, sDebugCamTextDone);
                    DebugCamera_ScreenTextColored(
                        13, 9, (debugCam->sub.demoCtrlToggleSwitch != 0) ? DEBUG_CAM_TEXT_PEACH : DEBUG_CAM_TEXT_BLUE,
                        "PRESS B BUTTON");

                    if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_A) ||
                        CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_B)) {
                        SFX_PLAY_CENTERED(NA_SE_SY_DECIDE);
                        if (debugCam->sub.demoCtrlMenu == DEMO_CTRL_MENU(ACTION_LOAD, MENU_SUCCESS)) {
                            debugCam->sub.demoCtrlActionIdx = ACTION_E;
                        }
                        debugCam->sub.demoCtrlMenu = DEMO_CTRL_MENU(ACTION_E, MENU_INFO);
                        return 1;
                    }
                    goto block_2;
                }

                case DEMO_CTRL_MENU(ACTION_SAVE, MENU_ERROR):
                case DEMO_CTRL_MENU(ACTION_LOAD, MENU_ERROR):
                case DEMO_CTRL_MENU(ACTION_CLEAR, MENU_ERROR): {
                    debugCam->sub.demoCtrlToggleSwitch ^= 1;
                    sDebugCamTextKeyframe[41][9] = MEMPAK_INDEX_TO_LETTER(sCurFileIdx);
                    DebugCamera_ScreenTextColored(13, 7, DEBUG_CAM_TEXT_WHITE,
                                                  sDebugCamTextKeyframe[(debugCam->sub.demoCtrlMenu / 100) + 32]);
                    DebugCamera_ScreenTextColored(17, 7, DEBUG_CAM_TEXT_WHITE, sDebugCamTextFailed);
                    DebugCamera_ScreenTextColored(23, 7, DEBUG_CAM_TEXT_WHITE, sDebugCamTextDone);
                    DebugCamera_ScreenTextColored(
                        13, 9, (debugCam->sub.demoCtrlToggleSwitch != 0) ? DEBUG_CAM_TEXT_PEACH : DEBUG_CAM_TEXT_BLUE,
                        "PRESS B BUTTON");

                    if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_A) ||
                        CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_B)) {
                        SFX_PLAY_CENTERED(NA_SE_SY_DECIDE);
                        debugCam->sub.demoCtrlMenu -= 9;
                    }
                block_2:
                    return 1;
                }

                case 1:
                    goto block_1;

                default: {
                    if (Mempak_Init(DEBUG_CAM_CONTROLLER_PORT)) {
                        sMempakFiles = Mempak_FindFiles(DEBUG_CAM_CONTROLLER_PORT, 'A', 'E');
                        debugCam->sub.demoCtrlMenu = DEMO_CTRL_MENU(ACTION_E, MENU_CALLBACK);
                        DebugCamera_CalcMempakAllocSize();
                        if ((1 << sCurFileIdx) & sMempakFiles) {
                            sMempakFilesize =
                                Mempak_GetFileSize(DEBUG_CAM_CONTROLLER_PORT, MEMPAK_INDEX_TO_LETTER(sCurFileIdx));
                            debugCam->sub.demoCtrlActionIdx = ACTION_LOAD;
                        } else {
                            sMempakFilesize = 0;
                            debugCam->sub.demoCtrlActionIdx = ACTION_SAVE;
                        }
                    block_1:
                        idx2 = 1;
                        for (i = 0; i < 5; i++) {
                            sp74[i * 2 + 1] = (sMempakFiles & idx2) ? MEMPAK_INDEX_TO_LETTER(i) : '?';
                            sp74[i * 2 + 0] = '-';

                            idx2 <<= 1;
                        }
                        sp74[i * 2 + 0] = '-';
                        sp74[i * 2 + 1] = '\0';

                        if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_DRIGHT)) {
                            SFX_PLAY_CENTERED(NA_SE_SY_CURSOR);
                            if (sCurFileIdx >= 4) {
                                sCurFileIdx = 0;
                            } else {
                                sCurFileIdx++;
                            }

                            if ((1 << sCurFileIdx) & sMempakFiles) {
                                sMempakFilesize =
                                    Mempak_GetFileSize(DEBUG_CAM_CONTROLLER_PORT, MEMPAK_INDEX_TO_LETTER(sCurFileIdx));
                                debugCam->sub.demoCtrlActionIdx = ACTION_LOAD;
                            } else {
                                sMempakFilesize = 0;
                                debugCam->sub.demoCtrlActionIdx = ACTION_SAVE;
                            }
                        }
                        if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_DLEFT)) {
                            SFX_PLAY_CENTERED(NA_SE_SY_CURSOR);
                            if (sCurFileIdx <= 0) {
                                sCurFileIdx = 4;
                            } else {
                                sCurFileIdx--;
                            }

                            if ((1 << sCurFileIdx) & sMempakFiles) {
                                sMempakFilesize =
                                    Mempak_GetFileSize(DEBUG_CAM_CONTROLLER_PORT, MEMPAK_INDEX_TO_LETTER(sCurFileIdx));
                                debugCam->sub.demoCtrlActionIdx = ACTION_LOAD;
                            } else {
                                sMempakFilesize = 0;
                                debugCam->sub.demoCtrlActionIdx = ACTION_SAVE;
                            }
                        }
                        idx3 = debugCam->sub.demoCtrlActionIdx;
                        DebugCamera_ScreenTextColored(14, 7, DEBUG_CAM_TEXT_WHITE, sDebugCamActionKeyText[idx3]);
                        DebugCamera_ScreenTextColored(15, 7, DEBUG_CAM_TEXT_GOLD, sp74);

                        DebugCamera_ScreenTextColored(16 + (sCurFileIdx * 2), 7, DEBUG_CAM_TEXT_GREEN, "_"); // cursor
                        DebugCamera_SetTextValue(DebugCamera_GetMempakAllocSize(), sp74, 6);
                        DebugCamera_ScreenTextColored(13, 9, DEBUG_CAM_TEXT_BLUE, sDebugCamTextNeedBytes); // NEED      BYTE
                        DebugCamera_ScreenTextColored(17, 9, DEBUG_CAM_TEXT_GOLD, sp74);
                        DebugCamera_SetTextValue(Mempak_GetFreeBytes(DEBUG_CAM_CONTROLLER_PORT), sp74, 6);
                        DebugCamera_ScreenTextColored(13, 10, DEBUG_CAM_TEXT_BLUE, sDebugCamTextFreeBytes); // FREE      BYTE
                        DebugCamera_ScreenTextColored(17, 10, DEBUG_CAM_TEXT_GOLD, sp74);
                        if (sMempakFilesize != 0) {
                            DebugCamera_SetTextValue(sMempakFilesize, sp74, 6);
                            DebugCamera_ScreenTextColored(13, 11, DEBUG_CAM_TEXT_GREEN, sDebugCamTextUsedBytes);
                            DebugCamera_ScreenTextColored(17, 11, DEBUG_CAM_TEXT_GOLD, sp74);
                        }

                        idx1 = (debugCam->sub.demoCtrlActionIdx + 2);
                        DebugCamera_ScreenTextColored(15, 22, DEBUG_CAM_TEXT_PEACH, sDebugCamTextMemoryPack);
                        DebugCamera_ScreenTextColored(18, 23, sDebugCamColors[idx1], sDebugCamTextSave);
                        DebugCamera_ScreenTextColored(18, 24, sDebugCamColors[idx1 - 1], sDebugCamTextLoad);
                        DebugCamera_ScreenTextColored(18, 25, sDebugCamColors[idx1 - 2], sDebugCamTextClear);
                        DebugCamera_ScreenTextColored(14, 22 + debugCam->sub.demoCtrlActionIdx, DEBUG_CAM_TEXT_GREEN,
                                                      sDebugCamTextSelectionArrows); // current selection
                        DebugCamera_ScreenTextColored(13, 26, DEBUG_CAM_TEXT_WHITE, sDebugCamTextMempak[0]);
                        DebugCamera_ScreenTextColored(20, 26, DEBUG_CAM_TEXT_WHITE, sDebugCamTextDontRemove);

                        if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_DUP)) {
                            SFX_PLAY_CENTERED(NA_SE_SY_CURSOR);
                            debugCam->sub.demoCtrlActionIdx = (debugCam->sub.demoCtrlActionIdx - 1) % 4u;
                        }
                        if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_DDOWN)) {
                            SFX_PLAY_CENTERED(NA_SE_SY_CURSOR);
                            debugCam->sub.demoCtrlActionIdx = (debugCam->sub.demoCtrlActionIdx + 1) % 4u;
                        }

                        if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_A)) {
                            SFX_PLAY_CENTERED(NA_SE_SY_DECIDE);
                            debugCam->sub.demoCtrlToggleSwitch = 0;
                            debugCam->sub.demoCtrlMenu = DEMO_CTRL_MENU(debugCam->sub.demoCtrlActionIdx, MENU_INFO);
                        }
                        if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_B)) {
                            SFX_PLAY_CENTERED(NA_SE_SY_CANCEL);
                            debugCam->sub.demoCtrlActionIdx = ACTION_E;
                            return 1;
                        }
                        goto block_2;
                    } else {
                        DebugCamera_ScreenTextColored(12, 26, DEBUG_CAM_TEXT_GOLD, sDebugCamTextMempak[0]);
                        DebugCamera_ScreenTextColored(19, 26, DEBUG_CAM_TEXT_GOLD, sDebugCamTextCannotFind);
                        if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_B) ||
                            CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_DUP) ||
                            CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_DDOWN)) {

                            SFX_PLAY_CENTERED(NA_SE_SY_CANCEL);
                            debugCam->sub.demoCtrlActionIdx = ACTION_E;
                        }
                        return 2;
                    }
                    break;
                }
            }
            break;

        default: {
            if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_DUP)) {
                SFX_PLAY_CENTERED(NA_SE_SY_CURSOR);
                debugCam->sub.demoCtrlMenu = DEMO_CTRL_MENU(ACTION_E, MENU_INFO);
                debugCam->sub.demoCtrlActionIdx = (debugCam->sub.demoCtrlActionIdx - 1) % 4u;
                sCurFileIdx = 0;
            }
            if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_DDOWN)) {
                SFX_PLAY_CENTERED(NA_SE_SY_CURSOR);
                debugCam->sub.demoCtrlMenu = DEMO_CTRL_MENU(ACTION_E, MENU_INFO);
                debugCam->sub.demoCtrlActionIdx = (debugCam->sub.demoCtrlActionIdx + 1) % 4u;
                sCurFileIdx = 0;
            }

            DebugCamera_DrawSlotLetters(sp74, 7, 5, DEBUG_CAM_TEXT_GOLD);

            if (sDebugCamAnim.unk_0A != 0) {
                DebugCamera_ScreenTextColored(4, 7, DEBUG_CAM_TEXT_WHITE, sDebugCamTextPlayIndicator);
                DebugCamera_ScreenTextColored(6 + (sCurrentCutIdx * 2), 7, DEBUG_CAM_TEXT_GREEN, ">");

                if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_CUP)) {
                    if (sCurrentCutIdx > 0) {
                        sCurrentCutIdx--;
                    }

                    sDebugCamAnim.curFrame = 0.0f;
                    sDebugCamAnim.keyframe = 0;
                    sDebugCamAnim.unk_04 = 0;
                } else if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_CDOWN)) {
                    if (sCurrentCutIdx < 14) {
                        sCurrentCutIdx++;
                    }

                    sDebugCamAnim.curFrame = 0.0f;
                    sDebugCamAnim.keyframe = 0;
                    sDebugCamAnim.unk_04 = 0;
                } else if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_CLEFT)) {
                    sDebugCamAnim.unk_0A = 0;
                    Interface_ChangeHudVisibilityMode(HUD_VISIBILITY_NOTHING_ALT);
                    Letterbox_SetSizeTarget(0);
                    sCurrentCutIdx = 0;
                    return 2;
                }

                if (DebugCamera_AdvanceStoredCutPlayback(cam, debugCam) == 0) {
                    Interface_ChangeHudVisibilityMode(HUD_VISIBILITY_NOTHING_ALT);
                    Letterbox_SetSizeTarget(0);
                    SFX_PLAY_CENTERED(NA_SE_SY_GET_RUPY);
                }
                sp5C = OLib_Vec3fDiffToVecGeo(&debugCam->eye, &debugCam->at);
                debugCam->unk_1C =
                    DebugCamera_CalcUpFromPitchYawRoll(sp5C.pitch, sp5C.yaw, CAM_DEG_TO_BINANG(debugCam->rollDegrees));
                return 2;
            }

            if (CHECK_BTN_ALL(sPlay->state.input[1].press.button, BTN_CRIGHT)) {
                gUseCutsceneCam = false;
                gSaveContext.save.cutsceneIndex = CS_INDEX_D;
                gSaveContext.cutsceneTrigger = 1;
                sDebugCamAnim.curFrame = 0.0f;
                sDebugCamAnim.keyframe = 0;
                sDebugCamAnim.unk_04 = 0;
                sDebugCamAnim.unk_0A = 1;
                sDebugCamAnim.unk_0C = 0;
                sCurrentCutIdx = 0;
                SFX_PLAY_CENTERED(NA_SE_SY_HP_RECOVER);
            }

            if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_L)) {
                if (sp74[sCurFileIdx] == '?') {
                    sLastFileIdx = -1;
                    sDraggedCutLetter = '*';
                } else {
                    sLastFileIdx = sCurFileIdx;
                    sDraggedCutLetter = sDebugCamCuts[idx1].letter;
                }
                if (1) {}
            } else if (!CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_L)) {
                if (sLastFileIdx != -1) {
                    switch (sp74[sCurFileIdx]) {
                        case '?':
                            SFX_PLAY_CENTERED(NA_SE_SY_DECIDE);
                            sDebugCamCuts[idx1] = sDebugCamCuts[idx2];
                            sp74[sCurFileIdx] = '?'; // useless
                            DebugCamera_ResetCut(idx2, false);
                            break;
                        case '-':
                            SFX_PLAY_CENTERED(NA_SE_SY_DECIDE);

                            sp64 = sDebugCamCuts[idx2];
                            if (sLastFileIdx < sCurFileIdx) {
                                // rotate right
                                for (i = idx2; i < idx1 - 1 && i < ARRAY_COUNT(sDebugCamCuts) - 1; i++) {
                                    sDebugCamCuts[i] = sDebugCamCuts[i + 1];
                                }
                                sDebugCamCuts[idx1 - 1] = sp64;
                            } else if (sCurFileIdx < sLastFileIdx) {
                                // rotate left
                                for (i = idx2; idx1 < i && i > 0; i--) {
                                    sDebugCamCuts[i] = sDebugCamCuts[i - 1];
                                }
                                sDebugCamCuts[idx1] = sp64;
                            }

                            for (i = 0; i < ARRAY_COUNT(sDebugCamCuts) - 1; i++) {
                                sp74[i * 2 + 1] = sDebugCamCuts[i].letter;
                            }
                            break;
                        default:
                            SFX_PLAY_CENTERED(NA_SE_SY_ERROR);
                            break;
                    }
                }
                sLastFileIdx = -1;
            }

            if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_A)) {
                if (sp74[sCurFileIdx] == '?') {
                    SFX_PLAY_CENTERED(NA_SE_SY_DECIDE);
                    sp74[sCurFileIdx] = DebugCamera_InitCut(idx1, &debugCam->sub);
                    if (sp74[sCurFileIdx] == '?') {
                        DebugCamera_ScreenTextColored(15, 24, DEBUG_CAM_TEXT_GREEN, sDebugCamTextOutOfMemory);
                    }
                }
            }

            if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_B)) {
                if (sp74[sCurFileIdx] != '?' && sp74[sCurFileIdx] != '-') {
                    SFX_PLAY_CENTERED(NA_SE_SY_CANCEL);
                    sp74[sCurFileIdx] = '?';
                    DebugCamera_ResetCut(idx1, true);
                }
            }

            if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_R)) {
                if (sp74[sCurFileIdx] != '?' && sp74[sCurFileIdx] != '-') {
                    SFX_PLAY_CENTERED(NA_SE_SY_DECIDE);

                    for (i = 0; i < sDebugCamCuts[idx1].nPoints; i++) {
                        debugCam->sub.lookAt[i] = sDebugCamCuts[idx1].lookAt[i];
                    }
                    // why use another loop for that...
                    for (i = 0; i < sDebugCamCuts[idx1].nPoints; i++) {
                        debugCam->sub.position[i] = sDebugCamCuts[idx1].position[i];
                    }

                    debugCam->sub.mode = sDebugCamCuts[idx1].mode;
                    debugCam->sub.nFrames = sDebugCamCuts[idx1].nFrames;
                    debugCam->sub.nPoints = sDebugCamCuts[idx1].nPoints;
                    debugCam->sub.unkIdx = 0;
                    DebugCamera_LoadCutPointToView(debugCam, debugCam->sub.unkIdx, cam);
                    sp74[sCurFileIdx] = '?';
                    DebugCamera_ResetCut(idx1, true);
                    debugCam->unk_00 = 1;
                }
            }

            if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_DRIGHT)) {
                SFX_PLAY_CENTERED(NA_SE_SY_CURSOR);
                if (sCurFileIdx == 0x1E) {
                    sCurFileIdx = 0;
                } else {
                    sCurFileIdx++;
                }
            }
            if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_DLEFT)) {
                SFX_PLAY_CENTERED(NA_SE_SY_CURSOR);
                sCurFileIdx = (sCurFileIdx == 0) ? 0x1E : sCurFileIdx - 1;
            }

            if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_L) &&
                CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_CRIGHT)) {
                for (i = 0; i < ARRAY_COUNT(sDebugCamCuts) - 1; i++) {
                    PRINTF("###%2d:(%c) (%d %d) %d %d %d\n", i, sDebugCamCuts[i].letter, sDebugCamCuts[i].position,
                           sDebugCamCuts[i].lookAt, sDebugCamCuts[i].nFrames, sDebugCamCuts[i].nPoints,
                           sDebugCamCuts[i].mode);
                }
                DebugCamera_PrintAllCuts(cam);
            } else if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].cur.button, BTN_L) &&
                       CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_CLEFT)) {
                SFX_PLAY_CENTERED(NA_SE_SY_GET_RUPY);
                for (i = 0; i < ARRAY_COUNT(sDebugCamCuts) - 1; i++) {
                    if (sDebugCamCuts[i].nPoints != 0) {
                        PRINTF("\n@@@ /* CUT [%d]\t*/", i);
                        DebugCamera_PrintCutBytes(&sDebugCamCuts[i]);
                    }
                }
            } else if (CHECK_BTN_ALL(sPlay->state.input[DEBUG_CAM_CONTROLLER_PORT].press.button, BTN_CRIGHT)) {
                sDebugCamAnim.curFrame = 0.0f;
                sDebugCamAnim.keyframe = 0;
                sDebugCamAnim.unk_04 = 0.0f;
                sDebugCamAnim.unk_0A = 1;
                sDebugCamAnim.unk_0C = 0;
                Interface_ChangeHudVisibilityMode(HUD_VISIBILITY_ALL);
                Letterbox_SetSizeTarget(32);
                sCurrentCutIdx = 0;
                SFX_PLAY_CENTERED(NA_SE_SY_HP_RECOVER);
            }

            DebugCamera_ScreenTextColored(4, 7, DEBUG_CAM_TEXT_WHITE, sDebugCamActionKeyText[0]);
            sp74[1] = 0;
            if (sLastFileIdx != -1) {
                sp74[0] = sDraggedCutLetter;
                DebugCamera_ScreenTextColored(5 + sLastFileIdx, 7, DEBUG_CAM_TEXT_BROWN, sp74);
            } else {
                sp74[0] = '_';
            }
            DebugCamera_ScreenTextColored(5 + sCurFileIdx, 7, DEBUG_CAM_TEXT_GREEN, sp74);

            break;
        }
    }

    return 1;
}

void DebugCamera_UpdatePlayback(Camera* cam) {
    DebugCamera_AdvanceStoredCutPlayback(cam, sDebugCamPtr);
}

void DebugCamera_StopPlayback(void) {
    sDebugCamAnim.unk_0A = 0;
}

int DebugCamera_IsPlaybackActive(void) {
    return sDebugCamPtr->unk_00 == 2 && sDebugCamAnim.unk_0A != 0;
}
