/*
 * File: z_en_ru1.c
 * Overlay: En_Ru1
 * Description: Ruto (child)
 */

#include "z_en_ru1.h"
#include "src/overlays/actors/ovl_Demo_Effect/z_demo_effect.h"

#include "libc64/math64.h"
#include "array_count.h"
#include "attributes.h"
#include "gfx.h"
#include "gfx_setupdl.h"
#include "printf.h"
#include "regs.h"
#include "segmented_address.h"
#include "seqcmd.h"
#include "sequence.h"
#include "sfx.h"
#include "stack_pad.h"
#include "sys_matrix.h"
#include "terminal.h"
#include "translation.h"
#include "versions.h"
#include "z_lib.h"
#include "effect.h"
#include "face_reaction.h"
#include "play_state.h"
#include "player.h"
#include "save.h"

#include "assets/objects/object_ru1/object_ru1.h"

#define FLAGS (ACTOR_FLAG_ATTENTION_ENABLED | ACTOR_FLAG_UPDATE_CULLING_DISABLED | ACTOR_FLAG_CAN_PRESS_SWITCHES)

void ChildRuto_Init(Actor* thisx, PlayState* play);
void ChildRuto_Destroy(Actor* thisx, PlayState* play);
void ChildRuto_Update(Actor* thisx, PlayState* play);
void ChildRuto_Draw(Actor* thisx, PlayState* play);

void ChildRuto_Fountain_GazingAtLink(ChildRuto* this, PlayState* play);
void ChildRuto_Fountain_Diving(ChildRuto* this, PlayState* play);
void ChildRuto_Fountain_Resurfacing(ChildRuto* this, PlayState* play);
void ChildRuto_Fountain_TreadingWater(ChildRuto* this, PlayState* play);
void ChildRuto_Fountain_StartingSwimBack(ChildRuto* this, PlayState* play);
void ChildRuto_Fountain_SwimmingBack(ChildRuto* this, PlayState* play);
void ChildRuto_Fountain_FinishingSwimBack(ChildRuto* this, PlayState* play);
void ChildRuto_Meeting_RangeCheck(ChildRuto* this, PlayState* play);
void ChildRuto_Meeting_InitPosition(ChildRuto* this, PlayState* play);
void ChildRuto_Meeting_FacingLink(ChildRuto* this, PlayState* play);
void ChildRuto_Meeting_TurningAround(ChildRuto* this, PlayState* play);
void ChildRuto_Meeting_WalkingAwayAccel(ChildRuto* this, PlayState* play);
void ChildRuto_Meeting_WalkingAwayConstant(ChildRuto* this, PlayState* play);
void ChildRuto_Meeting_FallingDownHole(ChildRuto* this, PlayState* play);
void ChildRuto_Meeting_End(ChildRuto* this, PlayState* play);
void ChildRuto_BossRoom_PreSpawn(ChildRuto* this, PlayState* play);
void ChildRuto_BossRoom_Spawn(ChildRuto* this, PlayState* play);
void ChildRuto_BossRoom_RiseThroughBlueWarp(ChildRuto* this, PlayState* play);
void ChildRuto_BossRoom_WaitInsideBlueWarp(ChildRuto* this, PlayState* play);
void ChildRuto_BossRoom_LinkWalksToPointInBlueWarp(ChildRuto* this, PlayState* play);
void ChildRuto_BossRoom_WhatTookYouSoLong(ChildRuto* this, PlayState* play);
void ChildRuto_BossRoom_WarpingOut(ChildRuto* this, PlayState* play);
void ChildRuto_SpeakableJabu_PreSpawn(ChildRuto* this, PlayState* play);
void ChildRuto_SpeakableJabu_Spawn(ChildRuto* this, PlayState* play);
void ChildRuto_SpeakableJabu_Idle(ChildRuto* this, PlayState* play);
void ChildRuto_SpeakableJabu_Talking(ChildRuto* this, PlayState* play);
void ChildRuto_SpeakableJabu_TakingSeat(ChildRuto* this, PlayState* play);
void ChildRuto_Sitting_Idle(ChildRuto* this, PlayState* play);
void ChildRuto_Sitting_Released(ChildRuto* this, PlayState* play);
void ChildRuto_Sitting_EnteringWater(ChildRuto* this, PlayState* play);
void ChildRuto_Sitting_SinkingInWater(ChildRuto* this, PlayState* play);
void ChildRuto_Sitting_Carried(ChildRuto* this, PlayState* play);
void ChildRuto_Sitting_LosingBalance(ChildRuto* this, PlayState* play);
void ChildRuto_Sitting_DisappearingInWater(ChildRuto* this, PlayState* play);
void ChildRuto_Sitting_SeesSapphire(ChildRuto* this, PlayState* play);
void ChildRuto_Action_Unused(ChildRuto* this, PlayState* play);
void ChildRuto_SapphireRoom_ThrownOntoPlatform(ChildRuto* this, PlayState* play);
void ChildRuto_SapphireRoom_Retrieving(ChildRuto* this, PlayState* play);
void ChildRuto_SapphireRoom_Holding(ChildRuto* this, PlayState* play);
void ChildRuto_SapphireRoom_DoneHolding(ChildRuto* this, PlayState* play);
void ChildRuto_SapphireRoom_MissionAccomplished(ChildRuto* this, PlayState* play);
void ChildRuto_SapphireRoom_Waiting(ChildRuto* this, PlayState* play);
void ChildRuto_SapphireRoom_ReadyToGoHome(ChildRuto* this, PlayState* play);
void ChildRuto_SapphireRoom_BeingAbducted(ChildRuto* this, PlayState* play);
void ChildRuto_ThroneRoom_Idle(ChildRuto* this, PlayState* play);
void ChildRuto_ThroneRoom_Talk(ChildRuto* this, PlayState* play);

void ChildRuto_PreLimbDraw(ChildRuto* this, PlayState* play, s32 limbIndex, Vec3s* rot);

void ChildRuto_DrawNothing(ChildRuto* this, PlayState* play);
void ChildRuto_DrawOpa(ChildRuto* this, PlayState* play);
void ChildRuto_DrawXlu(ChildRuto* this, PlayState* play);

static ColliderCylinderInitType1 sStandingCylinderInit = {
    {
        COL_MATERIAL_HIT0,
        AT_NONE,
        AC_NONE,
        OC1_ON | OC1_TYPE_PLAYER,
        COLSHAPE_CYLINDER,
    },
    {
        ELEM_MATERIAL_UNK0,
        { 0x00000000, HIT_SPECIAL_EFFECT_NONE, 0x00 },
        { 0x00000000, HIT_BACKLASH_NONE, 0x00 },
        ATELEM_NONE,
        ACELEM_NONE,
        OCELEM_ON,
    },
    { 25, 80, 0, { 0, 0, 0 } },
};

static ColliderCylinderInitType1 sSittingCylinderInit = {
    {
        COL_MATERIAL_HIT0,
        AT_ON | AT_TYPE_PLAYER,
        AC_NONE,
        OC1_ON | OC1_TYPE_PLAYER,
        COLSHAPE_CYLINDER,
    },
    {
        ELEM_MATERIAL_UNK0,
        { 0x00000101, HIT_SPECIAL_EFFECT_NONE, 0x00 },
        { 0x00000000, HIT_BACKLASH_NONE, 0x00 },
        ATELEM_ON | ATELEM_SFX_NORMAL,
        ACELEM_NONE,
        OCELEM_ON,
    },
    { 20, 30, 0, { 0, 0, 0 } },
};

static void* sEyeTextures[] = {
    gRutoChildEyeOpenTex,     gRutoChildEyeHalfTex,  gRutoChildEyeClosedTex,
    gRutoChildEyeRollLeftTex, gRutoChildEyeHalf2Tex, gRutoChildEyeHalfWithBlushTex,
};

static void* sMouthTextures[] = {
    gRutoChildMouthClosedTex,
    gRutoChildMouthFrownTex,
    gRutoChildMouthOpenTex,
};

UNUSED static s32 sUnused = 0;

#include "z_en_ru1_cutscene_data.inc.c"

static u32 sReachedForSapphire = 0;

static ChildRutoActionFunc sActionFuncs[] = {
    ChildRuto_Fountain_GazingAtLink,               // ENRU1_ACTION_FOUNTAIN_GAZING_AT_LINK
    ChildRuto_Fountain_Diving,                     // ENRU1_ACTION_FOUNTAIN_DIVING
    ChildRuto_Fountain_Resurfacing,                // ENRU1_ACTION_FOUNTAIN_RESURFACING
    ChildRuto_Fountain_TreadingWater,              // ENRU1_ACTION_FOUNTAIN_TREADING_WATER
    ChildRuto_Fountain_StartingSwimBack,           // ENRU1_ACTION_FOUNTAIN_STARTING_SWIM_BACK
    ChildRuto_Fountain_SwimmingBack,               // ENRU1_ACTION_FOUNTAIN_SWIMMING_BACK
    ChildRuto_Fountain_FinishingSwimBack,          // ENRU1_ACTION_FOUNTAIN_FINISHING_SWIM_BACK
    ChildRuto_Meeting_RangeCheck,                  // ENRU1_ACTION_MEETING_RANGE_CHECK
    ChildRuto_Meeting_InitPosition,                // ENRU1_ACTION_MEETING_INIT_POSITION
    ChildRuto_Meeting_FacingLink,                  // ENRU1_ACTION_MEETING_FACING_LINK
    ChildRuto_Meeting_TurningAround,               // ENRU1_ACTION_MEETING_TURNING_AROUND
    ChildRuto_Meeting_WalkingAwayAccel,            // ENRU1_ACTION_MEETING_WALKING_AWAY_ACCEL
    ChildRuto_Meeting_WalkingAwayConstant,         // ENRU1_ACTION_MEETING_WALKING_AWAY_CONSTANT
    ChildRuto_Meeting_FallingDownHole,             // ENRU1_ACTION_MEETING_FALLING_DOWN_HOLE
    ChildRuto_Meeting_End,                         // ENRU1_ACTION_MEETING_END
    ChildRuto_BossRoom_PreSpawn,                   // ENRU1_ACTION_PRE_SPAWN_BOSS_ROOM
    ChildRuto_BossRoom_Spawn,                      // ENRU1_ACTION_SPAWN_BOSS_ROOM
    ChildRuto_BossRoom_RiseThroughBlueWarp,        // ENRU1_ACTION_RISE_THROUGH_BLUE_WARP
    ChildRuto_BossRoom_WaitInsideBlueWarp,         // ENRU1_ACTION_WAIT_INSIDE_BLUE_WARP
    ChildRuto_BossRoom_LinkWalksToPointInBlueWarp, // ENRU1_ACTION_LINK_WALKS_TO_POINT_IN_BLUE_WARP
    ChildRuto_BossRoom_WhatTookYouSoLong,          // ENRU1_ACTION_WHAT_TOOK_YOU_SO_LONG
    ChildRuto_BossRoom_WarpingOut,                 // ENRU1_ACTION_WARPING_OUT
    ChildRuto_SpeakableJabu_PreSpawn,              // ENRU1_ACTION_SPEAK_JABU_PRE_SPAWN
    ChildRuto_SpeakableJabu_Spawn,                 // ENRU1_ACTION_SPEAK_JABU_SPAWN
    ChildRuto_SpeakableJabu_Idle,                  // ENRU1_ACTION_SPEAK_JABU_IDLE
    ChildRuto_SpeakableJabu_Talking,               // ENRU1_ACTION_SPEAK_JABU_TALKING
    ChildRuto_SpeakableJabu_TakingSeat,            // ENRU1_ACTION_SPEAK_JABU_SIT_DOWN
    ChildRuto_Sitting_Idle,                        // ENRU1_ACTION_SITTING_IDLE
    ChildRuto_Sitting_Released,                    // ENRU1_ACTION_SITTING_RELEASED
    ChildRuto_Sitting_EnteringWater,               // ENRU1_ACTION_SITTING_ENTERING_WATER
    ChildRuto_Sitting_SinkingInWater,              // ENRU1_ACTION_SITTING_SINKING
    ChildRuto_Sitting_Carried,                     // ENRU1_ACTION_SITTING_CARRIED
    ChildRuto_Sitting_LosingBalance,               // ENRU1_ACTION_SITTING_LOSING_BALANCE
    ChildRuto_Sitting_DisappearingInWater,         // ENRU1_ACTION_SITTING_DISAPPEARING
    ChildRuto_Sitting_SeesSapphire,                // ENRU1_ACTION_SITTING_SEES_SAPPHIRE
    ChildRuto_Action_Unused,                       // ENRU1_ACTION_UNUSED
    ChildRuto_SapphireRoom_ThrownOntoPlatform,     // ENRU1_ACTION_THROWN_ONTO_SAPPHIRE_PLATFORM
    ChildRuto_SapphireRoom_Retrieving,             // ENRU1_ACTION_RETRIEVING_SAPPHIRE
    ChildRuto_SapphireRoom_Holding,                // ENRU1_ACTION_HOLDING_SAPPHIRE
    ChildRuto_SapphireRoom_DoneHolding,            // ENRU1_ACTION_DONE_HOLDING_SAPPHIRE
    ChildRuto_SapphireRoom_MissionAccomplished,    // ENRU1_ACTION_MISSION_ACCOMPLISHED
    ChildRuto_SapphireRoom_Waiting,                // ENRU1_ACTION_WAITING_IN_SAPPHIRE_ROOM
    ChildRuto_SapphireRoom_ReadyToGoHome,          // ENRU1_ACTION_READY_TO_GO_HOME
    ChildRuto_SapphireRoom_BeingAbducted,          // ENRU1_ACTION_BEING_ABDUCTED
    ChildRuto_ThroneRoom_Idle,                     // ENRU1_ACTION_THRONE_IDLE
    ChildRuto_ThroneRoom_Talk,                     // ENRU1_ACTION_THRONE_TALK
};

static ChildRutoPreLimbDrawFunc sPreLimbDrawFuncs[] = {
    ChildRuto_PreLimbDraw,
};

static Vec3f sMultVec = { 0.0f, 10.0f, 0.0f };

static ChildRutoDrawFunc sDrawFuncs[] = {
    ChildRuto_DrawNothing,
    ChildRuto_DrawOpa,
    ChildRuto_DrawXlu,
};

ActorProfile En_Ru1_Profile = {
    /**/ ACTOR_CHILD_RUTO,
    /**/ ACTORCAT_NPC,
    /**/ FLAGS,
    /**/ OBJECT_RU1,
    /**/ sizeof(ChildRuto),
    /**/ ChildRuto_Init,
    /**/ ChildRuto_Destroy,
    /**/ ChildRuto_Update,
    /**/ ChildRuto_Draw,
};

void ChildRuto_UpdateStandingOC(ChildRuto* this, PlayState* play) {
    STACK_PADS(s32, 5);

    Collider_UpdateCylinder(&this->actor, &this->standingCollider);
    CollisionCheck_SetOC(play, &play->colChkCtx, &this->standingCollider.base);
}

void ChildRuto_UpdateSittingOC(ChildRuto* this, PlayState* play) {
    STACK_PADS(s32, 5);

    Collider_UpdateCylinder(&this->actor, &this->sittingCollider);
    if (this->isSittingOCActive) {
        CollisionCheck_SetOC(play, &play->colChkCtx, &this->sittingCollider.base);
    } else if (this->actor.xzDistToPlayer > 32.0f) {
        this->isSittingOCActive = true;
    }
}

void ChildRuto_UpdateSittingAT(ChildRuto* this, PlayState* play) {
    STACK_PADS(s32, 5);

    Collider_UpdateCylinder(&this->actor, &this->sittingCollider);
    CollisionCheck_SetAT(play, &play->colChkCtx, &this->sittingCollider.base);
}

void ChildRuto_InitColliders(Actor* thisx, PlayState* play) {
    ChildRuto* this = (ChildRuto*)thisx;

    Collider_InitCylinder(play, &this->standingCollider);
    Collider_SetCylinderType1(play, &this->standingCollider, &this->actor, &sStandingCylinderInit);

    Collider_InitCylinder(play, &this->sittingCollider);
    Collider_SetCylinderType1(play, &this->sittingCollider, &this->actor, &sSittingCylinderInit);
}

void ChildRuto_DestroyColliders(ChildRuto* this, PlayState* play) {
    Collider_DestroyCylinder(play, &this->standingCollider);
    Collider_DestroyCylinder(play, &this->sittingCollider);
}

void ChildRuto_DisableSittingOC(ChildRuto* this) {
    this->isSittingOCActive = false;
}

u8 ChildRuto_GetSwitchFlag(ChildRuto* this) {
    u8 switchFlag = ENRU1_SWITCH_FLAG(&this->actor);

    return switchFlag;
}

u8 ChildRuto_GetType(ChildRuto* this) {
    u8 type = ENRU1_TYPE(&this->actor);

    return type;
}

void ChildRuto_Destroy(Actor* thisx, PlayState* play) {
    ChildRuto* this = (ChildRuto*)thisx;

    ChildRuto_DestroyColliders(this, play);
}

void ChildRuto_UpdateEyes(ChildRuto* this) {
    STACK_PADS(s32, 3);
    s16* blinkTimer = &this->blinkTimer;
    s16* eyes = &this->eyes;

    if (DECR(*blinkTimer) == 0) {
        *blinkTimer = Rand_S16Offset(60, 60);
    }

    *eyes = *blinkTimer;
    if (*eyes >= ENRU1_EYES_UP) {
        *eyes = ENRU1_EYES_OPEN;
    }
}

void ChildRuto_SetEyes(ChildRuto* this, s16 eyes) {
    this->eyes = eyes;
}

void ChildRuto_SetMouth(ChildRuto* this, s16 mouth) {
    this->mouth = mouth;
}

void ChildRuto_UpdateBgCheckInfo(ChildRuto* this, PlayState* play) {
    f32* velocityY = &this->actor.velocity.y;
    f32 velocityYHeld = *velocityY;

    *velocityY = -4.0f;
    Actor_UpdateBgCheckInfo(play, &this->actor, 19.0f, 25.0f, 30.0f,
                            UPDBGCHECKINFO_FLAG_0 | UPDBGCHECKINFO_FLAG_1 | UPDBGCHECKINFO_FLAG_2);
    *velocityY = velocityYHeld;
}

s32 ChildRuto_IsCsStateIdle(PlayState* play) {
    if (play->csCtx.state == CS_STATE_IDLE) {
        return true;
    }
    return false;
}

CsCmdActorCue* ChildRuto_GetCue(PlayState* play, s32 cueChannel) {
    STACK_PADS(s32, 2);
    CsCmdActorCue* cue = NULL;

    if (!ChildRuto_IsCsStateIdle(play)) {
        cue = play->csCtx.actorCues[cueChannel];
    }
    return cue;
}

s32 ChildRuto_CheckCueMatchingId(PlayState* play, u16 cueId, s32 cueChannel) {
    CsCmdActorCue* cue = ChildRuto_GetCue(play, cueChannel);

    if ((cue != NULL) && (cue->id == cueId)) {
        return true;
    }
    return false;
}

s32 ChildRuto_CheckCueNotMatchingId(PlayState* play, u16 cueId, s32 cueChannel) {
    CsCmdActorCue* cue = ChildRuto_GetCue(play, cueChannel);

    if ((cue != NULL) && (cue->id != cueId)) {
        return true;
    }
    return false;
}

/**
 * Checks if Ruto is assisting Link, i.e. being carried or waiting to be carried. Used to check whether Ruto should not
 * be spawned waiting in places where she normally would be, such as in the holes room.
 */
s32 ChildRuto_IsAssistingLink(ChildRuto* this, PlayState* play) {
    Actor* actorIter = play->actorCtx.actorLists[ACTORCAT_NPC].head;
    ChildRuto* otherRuto;

    while (actorIter != NULL) {
        if (actorIter->id == ACTOR_CHILD_RUTO) {
            otherRuto = (ChildRuto*)actorIter;
            if (otherRuto != this) {
                if ((otherRuto->action == ENRU1_ACTION_SITTING_CARRIED) ||
                    (otherRuto->action == ENRU1_ACTION_SITTING_LOSING_BALANCE) ||
                    (otherRuto->action == ENRU1_ACTION_SPEAK_JABU_IDLE)) {
                    return true;
                }
            }
        }
        actorIter = actorIter->next;
    }
    return false;
}

BgBdanObjects* ChildRuto_FindBigOctoPlatform(PlayState* play) {
    Actor* actorIter = play->actorCtx.actorLists[ACTORCAT_BG].head;

    while (actorIter != NULL) {
        if (actorIter->id == ACTOR_BG_BDAN_OBJECTS && actorIter->params == 0) {
            return (BgBdanObjects*)actorIter;
        }
        actorIter = actorIter->next;
    }
    PRINTF(VT_FGCOL(RED) T("お立ち台が無い!!!!!!!!!!!!!!!!!!!!!!!!!\n", "There is no stand!!!!!!!!!!!!!!!!!!!!!!!!!\n")
               VT_RST);
    return NULL;
}

void ChildRuto_SetPlatformCamSetting(ChildRuto* this, s32 cameraSetting) {
    if (this->bigOctoPlatform != NULL) {
        this->bigOctoPlatform->cameraSetting = cameraSetting;
    }
}

s32 ChildRuto_GetPlatformCamSetting(ChildRuto* this) {
    if (this->bigOctoPlatform != NULL) {
        return this->bigOctoPlatform->cameraSetting;
    } else {
        return CAM_SET_NONE;
    }
}

Actor* func_80AEB124(PlayState* play) {
    Actor* actorIter = play->actorCtx.actorLists[ACTORCAT_BOSS].head;

    while (actorIter != NULL) {
        if ((actorIter->id == ACTOR_DEMO_EFFECT) && (PARAMS_GET_U(actorIter->params, 0, 8) == DEMO_EFFECT_JEWEL_ZORA)) {
            return actorIter;
        }
        actorIter = actorIter->next;
    }
    return NULL;
}

int ChildRuto_MessageShouldAdvance(PlayState* play) {
    return (Message_GetState(&play->msgCtx) == TEXT_STATE_EVENT) && Message_ShouldAdvance(play);
}

s32 ChildRuto_IsTextboxClosing(PlayState* play) {
    return Message_GetState(&play->msgCtx) == TEXT_STATE_CLOSING;
}

#if DEBUG_FEATURES
void func_80AEB1D8(ChildRuto* this) {
    this->action = ENRU1_ACTION_THROWN_ONTO_SAPPHIRE_PLATFORM;
    this->drawConfig = ENRU1_DRAW_NOTHING;
    this->actor.velocity.x = 0.0f;
    this->actor.velocity.y = 0.0f;
    this->actor.velocity.z = 0.0f;
    this->actor.speed = 0.0f;
    this->actor.gravity = 0.0f;
    this->actor.minVelocityY = 0.0f;
    ChildRuto_SetPlatformCamSetting(this, CAM_SET_NONE);
}

void func_80AEB220(ChildRuto* this, PlayState* play) {
    if ((ChildRuto_IsCsStateIdle(play)) && (this->actor.params == 0xA)) {
        func_80AEB1D8(this);
    }
}
#endif

void ChildRuto_AnimationChange(ChildRuto* this, AnimationHeader* animation, u8 mode, f32 morphFrames, s32 playReversed) {
    STACK_PADS(s32, 2);
    AnimationHeader* animHeader = SEGMENTED_TO_VIRTUAL(animation);
    f32 frameCount = Animation_GetLastFrame(animHeader);
    f32 playbackSpeed;
    f32 startFrame;
    f32 endFrame;

    if (!playReversed) {
        startFrame = 0.0f;
        endFrame = frameCount;
        playbackSpeed = 1.0f;
    } else {
        startFrame = frameCount;
        endFrame = 0.0f;
        playbackSpeed = -1.0f;
    }

    Animation_Change(&this->skelAnime, animHeader, playbackSpeed, startFrame, endFrame, mode, morphFrames);
}

s32 ChildRuto_UpdateSkelAnime(ChildRuto* this) {
    // why?
    if (this->action != ENRU1_ACTION_SITTING_LOSING_BALANCE) {
        return SkelAnime_Update(&this->skelAnime);
    } else {
        return SkelAnime_Update(&this->skelAnime);
    }
}

void ChildRuto_WalkTowardSapphire(ChildRuto* this, PlayState* play) {
    this->skelAnime.movementFlags |= ANIM_FLAG_UPDATE_XZ;
    AnimTaskQueue_AddActorMovement(play, &this->actor, &this->skelAnime, 1.0f);
}

void ChildRuto_StartWalkingTowardSapphire(ChildRuto* this, PlayState* play) {
    this->skelAnime.movementFlags |= ANIM_FLAG_UPDATE_XZ;
    ChildRuto_WalkTowardSapphire(this, play);
}

void ChildRuto_StopWalkingTowardSapphire(ChildRuto* this) {
    this->skelAnime.movementFlags &= ~ANIM_FLAG_UPDATE_XZ;
}

void ChildRuto_InitOutsideJabuJabu(ChildRuto* this, PlayState* play) {
    ChildRuto_AnimationChange(this, &gRutoChildWaitHandsBehindBackAnim, ANIMMODE_LOOP, 0, false);
    this->action = ENRU1_ACTION_FOUNTAIN_GAZING_AT_LINK;
    this->drawConfig = ENRU1_DRAW_OPA;
    ChildRuto_SetEyes(this, ENRU1_EYES_GAZING);
    ChildRuto_SetMouth(this, ENRU1_MOUTH_SMILING);
}

CsCmdActorCue* ChildRuto_GetFountainCue(PlayState* play) {
    return ChildRuto_GetCue(play, 3);
}

s32 ChildRuto_CheckFountainCueMatchingId(PlayState* play, u16 cueId) {
    return ChildRuto_CheckCueMatchingId(play, cueId, 3);
}

s32 ChildRuto_CheckFountainCueNotMatchingId(PlayState* play, u16 cueId) {
    return ChildRuto_CheckCueNotMatchingId(play, cueId, 3);
}

void ChildRuto_SpawnRipple(ChildRuto* this, PlayState* play, s16 radiusMax, s16 life) {
    Vec3f pos;

    pos.x = this->actor.world.pos.x;
    pos.y = this->actor.world.pos.y + this->actor.depthInWater;
    pos.z = this->actor.world.pos.z;
    EffectSsGRipple_Spawn(play, &pos, 100, radiusMax, life);
}

void ChildRuto_SpawnRippleTreading(ChildRuto* this, PlayState* play) {
    this->treadTimer += 1.0f;
    if (this->treadTimer >= kREG(3) + 10.0f) {
        ChildRuto_SpawnRipple(this, play, kREG(1) + 500, 0);
        this->treadTimer = 0.0f;
    }
}

void ChildRuto_SpawnThreeRipples(ChildRuto* this, PlayState* play) {
    ChildRuto_SpawnRipple(this, play, kREG(2) + 500, 0);
    ChildRuto_SpawnRipple(this, play, kREG(2) + 500, kREG(3) + 10.0f);
    ChildRuto_SpawnRipple(this, play, kREG(2) + 500, (kREG(3) + 10.0f) * 2.0f);
}

void ChildRuto_SpawnSplash(ChildRuto* this, PlayState* play) {
    Vec3f pos;

    pos.x = this->actor.world.pos.x;
    pos.y = this->actor.world.pos.y + this->actor.depthInWater;
    pos.z = this->actor.world.pos.z;

    EffectSsGSplash_Spawn(play, &pos, NULL, NULL, 1, 0);
}

/**
 * Used twice: once to start resurfacing, and once to start swimming toward Link.
 */
void ChildRuto_StartMovingInWater(ChildRuto* this, PlayState* play) {
    SkelAnime* skelAnime = &this->skelAnime;

    if (skelAnime->baseTransl.y < skelAnime->jointTable[0].y) {
        skelAnime->movementFlags |= ANIM_FLAG_UPDATE_XZ | ANIM_FLAG_UPDATE_Y;
        AnimTaskQueue_AddActorMovement(play, &this->actor, skelAnime, 1.0f);
    }
}

void ChildRuto_MoveInWater(ChildRuto* this, PlayState* play) {
    SkelAnime* skelAnime = &this->skelAnime;

    skelAnime->baseTransl = skelAnime->jointTable[0];
    skelAnime->prevTransl = skelAnime->jointTable[0];
    if (skelAnime->baseTransl.y < skelAnime->jointTable[0].y) {
        skelAnime->movementFlags |= ANIM_FLAG_UPDATE_XZ | ANIM_FLAG_UPDATE_Y;
        AnimTaskQueue_AddActorMovement(play, &this->actor, skelAnime, 1.0f);
    }
}

void ChildRuto_StopMovingInWater(ChildRuto* this) {
    this->skelAnime.movementFlags &= ~(ANIM_FLAG_UPDATE_XZ | ANIM_FLAG_UPDATE_Y);
}

f32 ChildRuto_GetSwimLerpFactor(CsCmdActorCue* cue, PlayState* play) {
    s32 csCurFrame = play->csCtx.curFrame;

    if ((csCurFrame < cue->endFrame) && (cue->endFrame - cue->startFrame > 0)) {
        return (Math_CosS(((csCurFrame - cue->startFrame) / (f32)(cue->endFrame - cue->startFrame)) * 32768.0f) *
                -0.5f) +
               0.5f;
    }
    return 1.0f;
}

f32 ChildRuto_Lerp(f32 scale, s32 startPos, s32 endPos) {
    return (((f32)endPos - startPos) * scale) + startPos;
}

void ChildRuto_InitPositionFromFountainCue(ChildRuto* this, PlayState* play) {
    CsCmdActorCue* cue = ChildRuto_GetFountainCue(play);

    if (cue != NULL) {
        this->actor.world.rot.y = this->actor.shape.rot.y = cue->rot.y;

        this->actor.world.pos.x = cue->startPos.x;
        this->actor.world.pos.y = cue->startPos.y;
        this->actor.world.pos.z = cue->startPos.z;
    }
}

void ChildRuto_InitPositionDivingIntoFountain(ChildRuto* this, PlayState* play) {
    ChildRuto_InitPositionFromFountainCue(this, play);
}

void ChildRuto_InitPositionResurfacing(ChildRuto* this, PlayState* play) {
    ChildRuto_InitPositionFromFountainCue(this, play);
}

void ChildRuto_StartSwimmingTowardLink(ChildRuto* this, PlayState* play) {
    ChildRuto_StartMovingInWater(this, play);
}

void ChildRuto_SwimTowardLink(ChildRuto* this, PlayState* play) {
    Vec3f* thisPos;
    f32 swimProximity;
    CsCmdActorCue* cue = ChildRuto_GetFountainCue(play);
    STACK_PAD(s32);

    if (cue != NULL) {
        swimProximity = ChildRuto_GetSwimLerpFactor(cue, play);
        thisPos = &this->actor.world.pos;
        thisPos->x = ChildRuto_Lerp(swimProximity, cue->startPos.x, cue->endPos.x);
        thisPos->y = ChildRuto_Lerp(swimProximity, cue->startPos.y, cue->endPos.y);
        thisPos->z = ChildRuto_Lerp(swimProximity, cue->startPos.z, cue->endPos.z);
    }
}

void ChildRuto_StartSwimmingAwayFromLink(ChildRuto* this, PlayState* play) {
    ChildRuto_StartMovingInWater(this, play);
}

void ChildRuto_SwimAwayFromLink(ChildRuto* this, PlayState* play) {
    STACK_PAD(s32);
    Vec3f* treadStartPos = &this->treadStartPos;
    Vec3f* thisPos;
    f32 proximity;
    CsCmdActorCue* cue = ChildRuto_GetFountainCue(play);
    STACK_PAD(s32);

    if (cue != NULL) {
        proximity = ChildRuto_GetSwimLerpFactor(cue, play);
        thisPos = &this->actor.world.pos;
        thisPos->x = ChildRuto_Lerp(proximity, treadStartPos->x, cue->endPos.x);
        thisPos->y = ChildRuto_Lerp(proximity, treadStartPos->y, cue->endPos.y);
        thisPos->z = ChildRuto_Lerp(proximity, treadStartPos->z, cue->endPos.z);
    }
}

void ChildRuto_PlayDivingEntrySfx(ChildRuto* this) {
    if (this->unk_298 == 0) {
        Sfx_PlaySfxAtPos(&this->actor.projectedPos, NA_SE_EV_DIVE_INTO_WATER);
        this->unk_298 = 1;
    }
}

void ChildRuto_PlayResurfacingSfx(ChildRuto* this) {
    if (Animation_OnFrame(&this->skelAnime, 5.0f)) {
        Sfx_PlaySfxAtPos(&this->actor.projectedPos, NA_SE_PL_FACE_UP);
    }
}

void ChildRuto_PlaySwimStrokeSfx(ChildRuto* this) {
    SkelAnime* skelAnime = &this->skelAnime;

    if (Animation_OnFrame(skelAnime, 4.0f) || Animation_OnFrame(skelAnime, 13.0f) ||
        Animation_OnFrame(skelAnime, 22.0f) || Animation_OnFrame(skelAnime, 31.0f)) {
        Sfx_PlaySfxAtPos(&this->actor.projectedPos, NA_SE_PL_SWIM);
    }
}

void ChildRuto_PlaySubmergeSfx(ChildRuto* this) {
    if (Animation_OnFrame(&this->skelAnime, 8.0f)) {
        Sfx_PlaySfxAtPos(&this->actor.projectedPos, NA_SE_PL_SUBMERGE);
    }
}

/**
 * Plays the splashing sound effect when Link falls backwards into the Zora's Fountain waters.
 */
void ChildRuto_PlayLinkFallingSfx(PlayState* play) {
    Player* player;

    if (play->csCtx.curFrame == 205) {
        player = GET_PLAYER(play);
        SFX_PLAY_AT_POS(&player->actor.projectedPos, NA_SE_EV_DIVE_INTO_WATER);
    }
}

/**
 * Ruto giggles at Link outside of Jabu-Jabu.
 */
void ChildRuto_PlayGiggleSfx(ChildRuto* this, PlayState* play) {
    if (play->csCtx.curFrame == 130) {
        Sfx_PlaySfxAtPos(&this->actor.projectedPos, NA_SE_VO_RT_LAUGH_0);
    }
}

void ChildRuto_StartBackSwimming(ChildRuto* this, s32 isSwimming) {
    if (isSwimming != 0) {
        Animation_Change(&this->skelAnime, &gRutoChildSwimOnBackAnim, 1.0f, 0,
                         Animation_GetLastFrame(&gRutoChildSwimOnBackAnim), ANIMMODE_LOOP, -8.0f);
    }
}

void ChildRuto_EnterFountainWater(ChildRuto* this, PlayState* play) {
    if (ChildRuto_CheckFountainCueNotMatchingId(play, 2)) {
        this->action = ENRU1_ACTION_FOUNTAIN_DIVING;
        this->drawConfig = ENRU1_DRAW_NOTHING;
        ChildRuto_InitPositionDivingIntoFountain(this, play);
        ChildRuto_UpdateBgCheckInfo(this, play);
        ChildRuto_SpawnSplash(this, play);
        ChildRuto_SpawnThreeRipples(this, play);
    }
}

void ChildRuto_Resurface(ChildRuto* this, PlayState* play) {
    STACK_PADS(s32, 2);
    f32 frameCount;

    if (ChildRuto_CheckFountainCueNotMatchingId(play, 3)) {
        frameCount = Animation_GetLastFrame(&gRutoChildResurfaceAnim);
        ChildRuto_InitPositionResurfacing(this, play);
        ChildRuto_MoveInWater(this, play);
        Animation_Change(&this->skelAnime, &gRutoChildResurfaceAnim, 1.0f, 0.0f, frameCount, ANIMMODE_ONCE, 0.0f);
        this->action = ENRU1_ACTION_FOUNTAIN_RESURFACING;
        this->drawConfig = ENRU1_DRAW_OPA;
    }
}

void ChildRuto_ResurfaceProgress(ChildRuto* this, PlayState* play, s32 isResurfaced) {
    STACK_PADS(s32, 2);

    if (isResurfaced != 0) {
        f32 frameCount = Animation_GetLastFrame(&gRutoChildTreadWaterAnim);

        ChildRuto_StopMovingInWater(this);
        Animation_Change(&this->skelAnime, &gRutoChildTreadWaterAnim, 1.0f, 0, frameCount, ANIMMODE_LOOP, -8.0f);
        this->action = ENRU1_ACTION_FOUNTAIN_TREADING_WATER;
    } else {
        ChildRuto_StartSwimmingTowardLink(this, play);
    }
}

void ChildRuto_StopTreading(ChildRuto* this, PlayState* play) {
    STACK_PADS(s32, 2);
    f32 frameCount;

    if (ChildRuto_CheckFountainCueMatchingId(play, 6)) {
        frameCount = Animation_GetLastFrame(&gRutoChildTransitionToSwimOnBackAnim);
        ChildRuto_MoveInWater(this, play);
        Animation_Change(&this->skelAnime, &gRutoChildTransitionToSwimOnBackAnim, 1.0f, 0, frameCount, ANIMMODE_ONCE,
                         -8.0f);
        this->action = ENRU1_ACTION_FOUNTAIN_STARTING_SWIM_BACK;
    }
}

void ChildRuto_TransitionToBackSwimming(ChildRuto* this, PlayState* play) {
    if (ChildRuto_CheckFountainCueNotMatchingId(play, 6)) {
        STACK_PAD(s32);

        ChildRuto_StopMovingInWater(this);
        this->action = ENRU1_ACTION_FOUNTAIN_SWIMMING_BACK;
        this->treadStartPos = this->actor.world.pos;
    } else {
        ChildRuto_StartSwimmingAwayFromLink(this, play);
    }
}

void ChildRuto_EndSwimBack(ChildRuto* this, PlayState* play) {
    CsCmdActorCue* cue = ChildRuto_GetFountainCue(play);
    f32 frameCount;
    u16 csCurFrame;
    u16 endFrame;

    if (cue != NULL) {
        csCurFrame = play->csCtx.curFrame;
        endFrame = cue->endFrame;

        if (csCurFrame >= endFrame - 2) {
            frameCount = Animation_GetLastFrame(&gRutoChildTransitionFromSwimOnBackAnim);
            Animation_Change(&this->skelAnime, &gRutoChildTransitionFromSwimOnBackAnim, 1.0, 0, frameCount,
                             ANIMMODE_ONCE, -8.0f);
            this->action = ENRU1_ACTION_FOUNTAIN_FINISHING_SWIM_BACK;
        }
    }
}

void ChildRuto_EndGivingSapphire(ChildRuto* this, PlayState* play, s32 arg2) {
    if ((ChildRuto_CheckFountainCueMatchingId(play, 8)) && (arg2 != 0)) {
        Actor_Kill(&this->actor);
    }
}

void ChildRuto_Fountain_GazingAtLink(ChildRuto* this, PlayState* play) {
    ChildRuto_InitPositionFromFountainCue(this, play);
    ChildRuto_UpdateSkelAnime(this);
    ChildRuto_PlayGiggleSfx(this, play);
    ChildRuto_PlayLinkFallingSfx(play);
    ChildRuto_EnterFountainWater(this, play);
}

void ChildRuto_Fountain_Diving(ChildRuto* this, PlayState* play) {
    ChildRuto_PlayDivingEntrySfx(this);
    ChildRuto_Resurface(this, play);
}

void ChildRuto_Fountain_Resurfacing(ChildRuto* this, PlayState* play) {
    s32 animFinished = ChildRuto_UpdateSkelAnime(this);

    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_PlayResurfacingSfx(this);
    ChildRuto_ResurfaceProgress(this, play, animFinished);
}

void ChildRuto_Fountain_TreadingWater(ChildRuto* this, PlayState* play) {
    ChildRuto_SwimTowardLink(this, play);
    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_UpdateSkelAnime(this);
    ChildRuto_SpawnRippleTreading(this, play);
    ChildRuto_StopTreading(this, play);
}

void ChildRuto_Fountain_StartingSwimBack(ChildRuto* this, PlayState* play) {
    s32 animFinished = ChildRuto_UpdateSkelAnime(this);

    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_UpdateEyes(this);
    ChildRuto_SpawnRippleTreading(this, play);
    ChildRuto_StartBackSwimming(this, animFinished);
    ChildRuto_PlaySubmergeSfx(this);
    ChildRuto_TransitionToBackSwimming(this, play);
}

void ChildRuto_Fountain_SwimmingBack(ChildRuto* this, PlayState* play) {
    s32 animFinished = ChildRuto_UpdateSkelAnime(this);

    ChildRuto_SwimAwayFromLink(this, play);
    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_UpdateEyes(this);
    ChildRuto_SpawnRippleTreading(this, play);
    ChildRuto_StartBackSwimming(this, animFinished);
    ChildRuto_PlaySwimStrokeSfx(this);
    ChildRuto_EndSwimBack(this, play);
}

void ChildRuto_Fountain_FinishingSwimBack(ChildRuto* this, PlayState* play) {
    s32 animFinished = ChildRuto_UpdateSkelAnime(this);

    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_UpdateEyes(this);
    ChildRuto_SpawnRippleTreading(this, play);
    ChildRuto_EndGivingSapphire(this, play, animFinished);
}

void ChildRuto_InitInJabuJabuHolesRoom(ChildRuto* this, PlayState* play) {
    if (!GET_INFTABLE(INFTABLE_RUTO_MET_FIRST_TIME)) {
        ChildRuto_AnimationChange(this, &gRutoChildWait2Anim, ANIMMODE_LOOP, 0, false);
        this->action = ENRU1_ACTION_MEETING_RANGE_CHECK;
        ChildRuto_SetMouth(this, ENRU1_MOUTH_FROWNING);
    } else if (GET_INFTABLE(INFTABLE_RUTO_BROUGHT_BACK_TO_HOLES_ROOM) &&
               !GET_INFTABLE(INFTABLE_RUTO_PLACED_ON_SWITCH) && !GET_INFTABLE(INFTABLE_RUTO_HAS_SAPPHIRE)) {
        if (!ChildRuto_IsAssistingLink(this, play)) {
            s8 actorRoom;

            ChildRuto_AnimationChange(this, &gRutoChildWait2Anim, ANIMMODE_LOOP, 0, false);
            actorRoom = this->actor.room;
            this->action = ENRU1_ACTION_SPEAK_JABU_PRE_SPAWN;
            this->actor.room = -1;
            this->drawConfig = ENRU1_DRAW_NOTHING;
            this->roomNum1 = actorRoom;
            this->roomNum3 = actorRoom;
            this->roomNum2 = actorRoom;
        } else {
            Actor_Kill(&this->actor);
        }
    } else {
        Actor_Kill(&this->actor);
    }
}

/**
 * Accelerates Ruto forward as she starts to walk away. This lasts for eight frames.
 */
void ChildRuto_AccelerateAway(ChildRuto* this) {
    f32 walkingFrame = this->walkingFrame;

    if (walkingFrame < 8.0f) {
        this->actor.speed = (((kREG(3) * 0.01f) + 2.7f) / 8.0f) * walkingFrame;
    } else {
        this->actor.speed = (kREG(3) * 0.01f) + 2.7f;
    }
    this->actor.velocity.y = -1.0f;
    Actor_MoveXZGravity(&this->actor);
}

/**
 * Moves Ruto forward at a constant speed walking away from Link.
 */
void ChildRuto_MoveForwardConstant(ChildRuto* this) {
    this->actor.velocity.y = -1.0f;
    Actor_MoveXZGravity(&this->actor);
}

/**
 * Accelerate's Ruto's actor downward as she falls down the hole.
 */
void ChildRuto_AccelerateDownHole(ChildRuto* this) {
    f32* speedXZ = &this->actor.speed;
    f32* walkingFrame = &this->walkingFrame;

    if (this->walkingFrame < 8.0f) {
        *walkingFrame += 1.0f;
        *speedXZ *= (8.0f - *walkingFrame) / 8.0f;
        this->actor.velocity.y = -*walkingFrame * (((kREG(4) * 0.01f) + 13.0f) / 8.0f);
    } else {
        *speedXZ = 0.0f;
        this->actor.velocity.y = -((kREG(4) * 0.01f) + 13.0f);
    }
    Actor_MoveXZGravity(&this->actor);
}

s32 ChildRuto_IsPlayerInRangeForFirstEncounter(ChildRuto* this, PlayState* play) {
    Player* player = GET_PLAYER(play);
    f32 thisPosZ = this->actor.world.pos.z;
    f32 playerPosZ = player->actor.world.pos.z;

    if ((playerPosZ - thisPosZ <= 265.0f) && (player->actor.world.pos.y >= this->actor.world.pos.y)) {
        return true;
    }
    return false;
}

void ChildRuto_PlayStepSfx(ChildRuto* this) {
    STACK_PADS(s32, 2);

    if (this->isFalling == 0) {
        if (Animation_OnFrame(&this->skelAnime, 2.0f) || Animation_OnFrame(&this->skelAnime, 7.0f)) {
            Sfx_PlaySfxAtPos(&this->actor.projectedPos, NA_SE_PL_WALK_GROUND + SURFACE_SFX_OFFSET_JABU);
        }
    }
}

void ChildRuto_PlayFallingSfx(ChildRuto* this) {
    Sfx_PlaySfxAtPos(&this->actor.projectedPos, NA_SE_EV_FALL_DOWN_DIRT);
    Sfx_PlaySfxAtPos(&this->actor.projectedPos, NA_SE_VO_RT_FALL);
}

/**
 * Checks if Ruto is standing over the Jabu Jabu hole and initiates her reaction to falling.
 */
void ChildRuto_RespondToFalling(ChildRuto* this, PlayState* play) {
    if ((ChildRuto_CheckCueMatchingId(play, 4, 3)) && (this->isFalling == 0)) {
        Animation_Change(&this->skelAnime, &gRutoChildBringArmsUpAnim, 1.0f, 0,
                         Animation_GetLastFrame(&gRutoChildBringArmsUpAnim), ANIMMODE_ONCE, -8.0f);
        this->isFalling = 1;
        ChildRuto_PlayFallingSfx(this);
    }
}

void ChildRuto_CheckStartFirstEncounter(ChildRuto* this, PlayState* play) {
    STACK_PAD(s32);
    Player* player = GET_PLAYER(play);

    if ((ChildRuto_IsPlayerInRangeForFirstEncounter(this, play)) && !Play_InCsMode(play) &&
        (!(player->stateFlags1 & (PLAYER_STATE1_13 | PLAYER_STATE1_14 | PLAYER_STATE1_21))) &&
        (player->actor.bgCheckFlags & BGCHECKFLAG_GROUND)) {

        play->csCtx.script = gRutoFirstMeetingCs;
        gSaveContext.cutsceneTrigger = 1;
        player->speedXZ = 0.0f;
        this->action = ENRU1_ACTION_MEETING_INIT_POSITION;
    }
}

void ChildRuto_SetupPositionForFirstEncounter(ChildRuto* this, PlayState* play) {
    CsCmdActorCue* cue;
    s16 newRotY;

    if (ChildRuto_CheckCueNotMatchingId(play, 1, 3)) {
        cue = play->csCtx.actorCues[3];
        this->actor.world.pos.x = cue->startPos.x;
        this->actor.world.pos.y = cue->startPos.y;
        this->actor.world.pos.z = cue->startPos.z;
        newRotY = cue->rot.y;
        this->actor.shape.rot.y = newRotY;
        this->actor.world.rot.y = newRotY;
        this->action = ENRU1_ACTION_MEETING_FACING_LINK;
        this->drawConfig = ENRU1_DRAW_OPA;
    }
}

void ChildRuto_CheckTurnAround(ChildRuto* this, PlayState* play) {
    if (ChildRuto_CheckCueMatchingId(play, 3, 3)) {
        Animation_Change(&this->skelAnime, &gRutoChildTurnAroundAnim, 1.0f, 0,
                         Animation_GetLastFrame(&gRutoChildTurnAroundAnim), ANIMMODE_ONCE, -8.0f);
        this->action = ENRU1_ACTION_MEETING_TURNING_AROUND;
    }
}

void ChildRuto_StartWalkingAway(ChildRuto* this, s32 doneTurning) {
    if (doneTurning) {
        Animation_Change(&this->skelAnime, &gRutoChildWalkAnim, 1.0f, 0, Animation_GetLastFrame(&gRutoChildWalkAnim),
                         ANIMMODE_LOOP, -8.0f);
        this->actor.world.rot.y += 0x8000;
        this->action = ENRU1_ACTION_MEETING_WALKING_AWAY_ACCEL;
        this->walkingFrame = 0.0f;
    }
}

void ChildRuto_AdvanceWalkingAway(ChildRuto* this) {
    this->walkingFrame += 1.0f;
    if (this->walkingFrame >= 8.0f) {
        this->action = ENRU1_ACTION_MEETING_WALKING_AWAY_CONSTANT;
        this->walkingFrame = 0.0f;
        this->actor.velocity.y = -1.0f;
    }
}

void ChildRuto_CheckStartFalling(ChildRuto* this) {
    if (!(this->actor.bgCheckFlags & BGCHECKFLAG_GROUND)) {
        STACK_PAD(s32);

        this->action = ENRU1_ACTION_MEETING_FALLING_DOWN_HOLE;
        this->walkingFrame = 0.0f;
        this->actor.velocity.y = 0.0f;
    }
}

void ChildRuto_FinishFirstEncounter(ChildRuto* this, PlayState* play) {
    if (ChildRuto_CheckCueMatchingId(play, 5, 3)) {
        SET_INFTABLE(INFTABLE_RUTO_MET_FIRST_TIME);
        this->action = ENRU1_ACTION_MEETING_END;
    }
}

void ChildRuto_Meeting_RangeCheck(ChildRuto* this, PlayState* play) {
    ChildRuto_CheckStartFirstEncounter(this, play);
}

void ChildRuto_Meeting_InitPosition(ChildRuto* this, PlayState* play) {
    ChildRuto_SetupPositionForFirstEncounter(this, play);
}

void ChildRuto_Meeting_FacingLink(ChildRuto* this, PlayState* play) {
    ChildRuto_UpdateSkelAnime(this);
    ChildRuto_UpdateEyes(this);
    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_CheckTurnAround(this, play);
}

void ChildRuto_Meeting_TurningAround(ChildRuto* this, PlayState* play) {
    s32 animFinished = ChildRuto_UpdateSkelAnime(this);

    ChildRuto_UpdateEyes(this);
    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_StartWalkingAway(this, animFinished);
}

void ChildRuto_Meeting_WalkingAwayAccel(ChildRuto* this, PlayState* play) {
    ChildRuto_AccelerateAway(this);
    ChildRuto_UpdateSkelAnime(this);
    ChildRuto_UpdateEyes(this);
    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_PlayStepSfx(this);
    ChildRuto_AdvanceWalkingAway(this);
}

void ChildRuto_Meeting_WalkingAwayConstant(ChildRuto* this, PlayState* play) {
    ChildRuto_MoveForwardConstant(this);
    ChildRuto_RespondToFalling(this, play);
    ChildRuto_UpdateSkelAnime(this);
    ChildRuto_UpdateEyes(this);
    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_PlayStepSfx(this);
    ChildRuto_CheckStartFalling(this);
}

void ChildRuto_Meeting_FallingDownHole(ChildRuto* this, PlayState* play) {
    ChildRuto_AccelerateDownHole(this);
    ChildRuto_RespondToFalling(this, play);
    ChildRuto_UpdateSkelAnime(this);
    ChildRuto_UpdateEyes(this);
    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_PlayStepSfx(this);
    ChildRuto_FinishFirstEncounter(this, play);
}

void ChildRuto_Meeting_End(ChildRuto* this, PlayState* play) {
    if (play->csCtx.state == CS_STATE_IDLE) {
        Actor_Kill(&this->actor);
    }
}

void ChildRuto_SpawnBlueWarp(ChildRuto* this, PlayState* play) {
    STACK_PAD(s32);
    Vec3f* pos;
    s16 yawTowardsPlayer;
    f32 spawnX;
    f32 spawnY;
    f32 spawnZ;
    STACK_PADS(s32, 2);

    yawTowardsPlayer = this->actor.yawTowardsPlayer;
    pos = &this->actor.world.pos;
    spawnX = ((kREG(1) + 12.0f) * Math_SinS(yawTowardsPlayer)) + pos->x;
    spawnY = pos->y;
    spawnZ = ((kREG(1) + 12.0f) * Math_CosS(yawTowardsPlayer)) + pos->z;
    this->blueWarp = (DoorWarp1*)Actor_SpawnAsChild(&play->actorCtx, &this->actor, play, ACTOR_DOOR_WARP1, spawnX,
                                                    spawnY, spawnZ, 0, yawTowardsPlayer, 0, WARP_BLUE_RUTO);
}

void ChildRuto_InitInBossRoom(ChildRuto* this, PlayState* play) {
    ChildRuto_AnimationChange(this, &gRutoChildWaitHandsOnHipsAnim, ANIMMODE_LOOP, 0, false);
    this->action = ENRU1_ACTION_PRE_SPAWN_BOSS_ROOM;
    this->actor.shape.yOffset = -10000.0f;
    ChildRuto_SetEyes(this, ENRU1_EYES_BLUSH);
    ChildRuto_SetMouth(this, ENRU1_MOUTH_OPEN);
}

/**
 * Ruto rises up through the floor within the field of the blue warp.
 */
void ChildRuto_Rise(ChildRuto* this, PlayState* play) {
    this->actor.shape.yOffset += (250.0f / 3.0f);
}

/**
 * Ruto rises up in sync with Link as they warp out together.
 */
void ChildRuto_RiseWithLink(ChildRuto* this, PlayState* play) {
    STACK_PAD(s32);
    Player* player = GET_PLAYER(play);
    Vec3f* playerPos = &player->actor.world.pos;
    s16 shapeRotY = player->actor.shape.rot.y;
    STACK_PAD(s32);
    f32 xzDistToPlayer = this->xzDistToPlayerInBlueWarp;
    Vec3f* pos = &this->actor.world.pos;

    pos->x = (Math_SinS(shapeRotY) * xzDistToPlayer) + playerPos->x;
    pos->y = playerPos->y;
    pos->z = (Math_CosS(shapeRotY) * xzDistToPlayer) + playerPos->z;
}

void ChildRuto_SetPlayerMarkInBlueWarp(ChildRuto* this, PlayState* play) {
    STACK_PAD(s32);
    Player* player = GET_PLAYER(play);
    Vec3f* player_unk_450 = &player->movementTargetPos;
    Vec3f* pos = &this->actor.world.pos;
    s16 shapeRotY = this->actor.shape.rot.y;

    player_unk_450->x = ((kREG(2) + 30.0f) * Math_SinS(shapeRotY)) + pos->x;
    player_unk_450->z = ((kREG(2) + 30.0f) * Math_CosS(shapeRotY)) + pos->z;
}

/**
 * Checks if Link is in position inside the blue warp, facing Ruto.
 * This is the condition for when Ruto starts chiding him.
 */
s32 ChildRuto_IsLinkInBlueWarp(ChildRuto* this, PlayState* play) {
    s16* shapeRotY;
    Player* player = GET_PLAYER(play);
    Player* otherPlayer;
    s16 targetRotY;
    f32 dx;
    f32 dz;
    STACK_PADS(s32, 5);

    this->walkingFrame += 1.0f;
    if ((player->actor.speed == 0.0f) && (this->walkingFrame >= 3.0f)) {
        otherPlayer = GET_PLAYER(play);
        player->actor.world.pos.x = otherPlayer->movementTargetPos.x;
        player->actor.world.pos.y = otherPlayer->movementTargetPos.y;
        player->actor.world.pos.z = otherPlayer->movementTargetPos.z;
        shapeRotY = &player->actor.shape.rot.y;
        dx = this->actor.world.pos.x - player->actor.world.pos.x;
        dz = this->actor.world.pos.z - player->actor.world.pos.z;
        targetRotY = RAD_TO_BINANG(Math_FAtan2F(dx, dz));
        if (*shapeRotY != targetRotY) {
            Math_SmoothStepToS(shapeRotY, targetRotY, 0x14, 0x1838, 0x64);
            player->actor.world.rot.y = *shapeRotY;
        } else {
            return true;
        }
    }
    return false;
}

s32 ChildRuto_CheckBlueWarpState(ChildRuto* this, s32 state) {
    if (this->blueWarp != NULL && this->blueWarp->rutoWarpState == state) {
        return true;
    }
    return false;
}

void ChildRuto_SetBlueWarpState(ChildRuto* this, s32 state) {
    if (this->blueWarp != NULL) {
        this->blueWarp->rutoWarpState = state;
    }
}

void ChildRuto_TriggerSpawnInBossRoom(ChildRuto* this, PlayState* play) {
    this->action = ENRU1_ACTION_SPAWN_BOSS_ROOM;
}

void ChildRuto_SetupRiseThroughBlueWarp(ChildRuto* this, PlayState* play) {
    this->action = ENRU1_ACTION_RISE_THROUGH_BLUE_WARP;
    this->drawConfig = ENRU1_DRAW_OPA;
    this->actor.world.rot.y = this->actor.yawTowardsPlayer;
    this->actor.shape.rot.y = this->actor.yawTowardsPlayer;
    ChildRuto_SpawnBlueWarp(this, play);
}

void ChildRuto_EndRise(ChildRuto* this) {
    if (this->actor.shape.yOffset >= 0.0f) {
        this->action = ENRU1_ACTION_WAIT_INSIDE_BLUE_WARP;
        this->actor.shape.yOffset = 0.0f;
        ChildRuto_SetBlueWarpState(this, WARP_BLUE_RUTO_STATE_READY);
    }
}

void ChildRuto_CheckLinkEnteredBlueWarp(ChildRuto* this, PlayState* play) {
    if (ChildRuto_CheckBlueWarpState(this, WARP_BLUE_RUTO_STATE_ENTERED)) {
        this->action = ENRU1_ACTION_LINK_WALKS_TO_POINT_IN_BLUE_WARP;
        this->walkingFrame = 0.0f;
        ChildRuto_SetPlayerMarkInBlueWarp(this, play);
    }
}

void ChildRuto_StartCrossingArmsAndLegs(ChildRuto* this, s32 shouldStart) {
    if (shouldStart) {
        Animation_Change(&this->skelAnime, &gRutoChildTransitionHandsOnHipToCrossArmsAndLegsAnim, 1.0f, 0,
                         Animation_GetLastFrame(&gRutoChildTransitionHandsOnHipToCrossArmsAndLegsAnim), ANIMMODE_ONCE,
                         -8.0f);
        this->action = ENRU1_ACTION_WHAT_TOOK_YOU_SO_LONG;
        ChildRuto_SetBlueWarpState(this, WARP_BLUE_RUTO_STATE_3);
    }
}

void ChildRuto_AdvanceAngryAnimation(ChildRuto* this, s32 isTalking) {
    if (ChildRuto_CheckBlueWarpState(this, WARP_BLUE_RUTO_STATE_TALKING)) {
        if (isTalking) {
            Animation_Change(&this->skelAnime, &gRutoChildWaitSittingAnim, 1.0f, 0,
                             Animation_GetLastFrame(&gRutoChildWaitSittingAnim), ANIMMODE_LOOP, -8.0f);
        }
    } else if (ChildRuto_CheckBlueWarpState(this, WARP_BLUE_RUTO_STATE_WARPING)) {
        Animation_Change(&this->skelAnime, &gRutoChildWaitInBlueWarpAnim, 1.0f, 0,
                         Animation_GetLastFrame(&gRutoChildWaitInBlueWarpAnim), ANIMMODE_ONCE, -8.0f);
        this->action = ENRU1_ACTION_WARPING_OUT;
        this->xzDistToPlayerInBlueWarp = this->actor.xzDistToPlayer;
    }
}

void ChildRuto_BossRoom_PreSpawn(ChildRuto* this, PlayState* play) {
    ChildRuto_TriggerSpawnInBossRoom(this, play);
}

void ChildRuto_BossRoom_Spawn(ChildRuto* this, PlayState* play) {
    ChildRuto_SetupRiseThroughBlueWarp(this, play);
}

void ChildRuto_BossRoom_RiseThroughBlueWarp(ChildRuto* this, PlayState* play) {
    ChildRuto_Rise(this, play);
    ChildRuto_UpdateSkelAnime(this);
    ChildRuto_EndRise(this);
}

void ChildRuto_BossRoom_WaitInsideBlueWarp(ChildRuto* this, PlayState* play) {
    ChildRuto_UpdateSkelAnime(this);
    ChildRuto_CheckLinkEnteredBlueWarp(this, play);
}

void ChildRuto_BossRoom_LinkWalksToPointInBlueWarp(ChildRuto* this, PlayState* play) {
    ChildRuto_UpdateSkelAnime(this);
    ChildRuto_StartCrossingArmsAndLegs(this, ChildRuto_IsLinkInBlueWarp(this, play));
}

void ChildRuto_BossRoom_WhatTookYouSoLong(ChildRuto* this, PlayState* play) {
    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_AdvanceAngryAnimation(this, ChildRuto_UpdateSkelAnime(this));
}

void ChildRuto_BossRoom_WarpingOut(ChildRuto* this, PlayState* play) {
    ChildRuto_RiseWithLink(this, play);
    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_UpdateSkelAnime(this);
}

void ChildRuto_InitInJabuJabuBasement(ChildRuto* this, PlayState* play) {
    if (GET_INFTABLE(INFTABLE_RUTO_MET_FIRST_TIME) && !GET_INFTABLE(INFTABLE_RUTO_HAS_SAPPHIRE) &&
        !GET_INFTABLE(INFTABLE_RUTO_PLACED_ON_SWITCH) && !GET_INFTABLE(INFTABLE_RUTO_BROUGHT_BACK_TO_HOLES_ROOM)) {
        if (!ChildRuto_IsAssistingLink(this, play)) {
            s8 actorRoom;

            ChildRuto_AnimationChange(this, &gRutoChildWait2Anim, ANIMMODE_LOOP, 0, false);
            actorRoom = this->actor.room;
            this->action = ENRU1_ACTION_SPEAK_JABU_PRE_SPAWN;
            this->actor.room = -1;
            this->roomNum1 = actorRoom;
            this->roomNum3 = actorRoom;
            this->roomNum2 = actorRoom;
        } else {
            Actor_Kill(&this->actor);
        }
    } else {
        Actor_Kill(&this->actor);
    }
}

void ChildRuto_PlayHittingSurfaceSfx(ChildRuto* this) {
    Sfx_PlaySfxAtPos(&this->actor.projectedPos, NA_SE_EV_LAND_DIRT);
}

void ChildRuto_PlayLiftingSfx(ChildRuto* this, PlayState* play) {
    Player* player = GET_PLAYER(play);

    SFX_PLAY_AT_POS(&player->actor.projectedPos, NA_SE_PL_PULL_UP_RUTO);
    Sfx_PlaySfxAtPos(&this->actor.projectedPos, NA_SE_VO_RT_LIFT);
}

void func_80AED57C(ChildRuto* this) {
    if (this->actor.speed != 0.0f) {
        Sfx_PlaySfxAtPos(&this->actor.projectedPos, NA_SE_VO_RT_THROW);
    }
}

void ChildRuto_PlayBouncingOffWallSfx(ChildRuto* this) {
    Sfx_PlaySfxAtPos(&this->actor.projectedPos, NA_SE_VO_RT_CRASH);
}

void func_80AED5DC(ChildRuto* this) {
    Sfx_PlaySfxAtPos(&this->actor.projectedPos, NA_SE_VO_RT_UNBALLANCE);
}

void func_80AED600(ChildRuto* this) {
    Sfx_PlaySfxAtPos(&this->actor.projectedPos, NA_SE_VO_RT_DISCOVER);
}

s32 func_80AED624(ChildRuto* this, PlayState* play) {
    s8 curRoomNum = play->roomCtx.curRoom.num;

    if (this->roomNum2 != curRoomNum) {
        Actor_Kill(&this->actor);
        return false;
    } else if (((this->roomNum1 != curRoomNum) || (this->roomNum2 != curRoomNum)) &&
               // roomNum2 is always curRoomNum here
               (this->actor.depthInWater > kREG(16) + 50.0f) && (this->action != ENRU1_ACTION_SITTING_DISAPPEARING)) {
        this->action = ENRU1_ACTION_SITTING_DISAPPEARING;
        this->drawConfig = ENRU1_DRAW_XLU;
        this->alpha = 255;
        this->sinkTimer = 0.0f;
    }
    return true;
}

void func_80AED6DC(ChildRuto* this, PlayState* play) {
    s8 curRoomNum = play->roomCtx.curRoom.num;

    this->roomNum2 = curRoomNum;
    this->unk_288 = 0.0f;
}

void ChildRuto_CheckIfBackInHolesRoom(PlayState* play) {
    s8 curRoomNum;

    if (!GET_INFTABLE(INFTABLE_RUTO_BROUGHT_BACK_TO_HOLES_ROOM)) {
        curRoomNum = play->roomCtx.curRoom.num;
        if (curRoomNum == 2) {
            SET_INFTABLE(INFTABLE_RUTO_BROUGHT_BACK_TO_HOLES_ROOM);
        }
    }
}

void ChildRuto_FadeWhileSinking(ChildRuto* this, PlayState* play) {
    if (func_80AED624(this, play)) {
        STACK_PAD(s32);

        this->sinkTimer += 1.0f;
        if (this->sinkTimer < 20.0f) {
            u32 alpha = ((20.0f - this->sinkTimer) * 255.0f) / 20.0f;

            this->alpha = alpha;
            this->actor.shape.shadowAlpha = alpha;
        } else {
            Actor_Kill(&this->actor);
        }
    }
}

void ChildRuto_TurnUpperBodyForward(ChildRuto* this) {
    STACK_PADS(s32, 2);
    Vec3s* headRot;
    Vec3s* torsoRot;

    headRot = &this->interactInfo.headRot;
    Math_SmoothStepToS(&headRot->x, 0, 0x14, 0x1838, 0x64);
    Math_SmoothStepToS(&headRot->y, 0, 0x14, 0x1838, 0x64);
    torsoRot = &this->interactInfo.torsoRot;
    Math_SmoothStepToS(&torsoRot->x, 0, 0x14, 0x1838, 0x64);
    Math_SmoothStepToS(&torsoRot->y, 0, 0x14, 0x1838, 0x64);
}

void ChildRuto_UpdateHeadRotation(ChildRuto* this) {
    s32 headRotOffset;
    s16* headRotTimer = &this->headRotTimer;
    s16* headRotY = &this->interactInfo.headRot.y;
    s16* headTurnSpeed = &this->headTurnSpeed;
    STACK_PADS(s32, 2);

    if (DECR(*headRotTimer) == 0) {
        *headRotTimer = Rand_S16Offset(0xA, 0x19);
        headRotOffset = *headRotTimer % 5;
        if (headRotOffset == 0) {
            this->headRotDirection = 1;
        } else if (headRotOffset == 1) {
            this->headRotDirection = 2;
        } else {
            this->headRotDirection = 0;
        }
        *headTurnSpeed = 0;
    }

    if (this->headRotDirection == 0) {
        Math_SmoothStepToS(headTurnSpeed, 0 - *headRotY, 1, 0x190, 0x190);
        Math_SmoothStepToS(headRotY, 0, 3, ABS(*headTurnSpeed), 0x64);
    } else if (this->headRotDirection == 1) {
        Math_SmoothStepToS(headTurnSpeed, -0x2AAA - *headRotY, 1, 0x190, 0x190);
        Math_SmoothStepToS(headRotY, -0x2AAA, 3, ABS(*headTurnSpeed), 0x64);
    } else {
        Math_SmoothStepToS(headTurnSpeed, 0x2AAA - *headRotY, 1, 0x190, 0x190);
        Math_SmoothStepToS(headRotY, 0x2AAA, 3, ABS(*headTurnSpeed), 0x64);
    }
}

void ChildRuto_ResetBgCheckFlags(ChildRuto* this, PlayState* play) {
    DynaPolyActor* dynaPolyActor = DynaPoly_GetActor(&play->colCtx, this->actor.floorBgId);

    if (dynaPolyActor == NULL || dynaPolyActor->actor.id == ACTOR_EN_BOX) {
        this->actor.bgCheckFlags &= ~(BGCHECKFLAG_GROUND | BGCHECKFLAG_WALL | BGCHECKFLAG_CEILING);
    }
}

void ChildRuto_UpdateBouncing(ChildRuto* this, PlayState* play) {
    f32* velocityY;
    f32* speedXZ;
    f32* gravity;

    if (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND) {
        DynaPolyActor* dynaPolyActor;

        velocityY = &this->actor.velocity.y;
        dynaPolyActor = DynaPoly_GetActor(&play->colCtx, this->actor.floorBgId);
        if (*velocityY <= 0.0f) {
            speedXZ = &this->actor.speed;
            if (dynaPolyActor != NULL) {
                if (dynaPolyActor->actor.id != ACTOR_EN_BOX) {
                    *speedXZ = 0.0f;
                }
            } else {
                if (*speedXZ >= (kREG(27) * 0.01f) + 3.0f) {
                    *speedXZ *= (kREG(19) * 0.01f) + 0.8f;
                } else {
                    *speedXZ = 0.0f;
                }
            }
            gravity = &this->actor.gravity;
            if (dynaPolyActor != NULL) {
                if (dynaPolyActor->actor.id != ACTOR_EN_BOX) {
                    *velocityY = 0.0f;
                    this->actor.minVelocityY = 0.0f;
                    *gravity = 0.0f;
                } else {
                    *velocityY *= -1.0f;
                }
            } else {
                *velocityY *= -((kREG(20) * 0.01f) + 0.6f);
                if (*velocityY <= -*gravity * ((kREG(20) * 0.01f) + 0.6f)) {
                    *velocityY = 0.0f;
                    this->actor.minVelocityY = 0.0f;
                    *gravity = 0.0f;
                }
            }
            ChildRuto_PlayHittingSurfaceSfx(this);
        }
    }
    if (this->actor.bgCheckFlags & BGCHECKFLAG_CEILING) {
        STACK_PAD(s32);

        speedXZ = &this->actor.speed;
        velocityY = &this->actor.velocity.y;
        if (*speedXZ >= (kREG(27) * 0.01f) + 3.0f) {
            *speedXZ *= (kREG(19) * 0.01f) + 0.8f;
        } else {
            *speedXZ = 0.0f;
        }
        if (*velocityY >= 0.0f) {
            *velocityY *= -((kREG(20) * 0.01f) + 0.6f);
            ChildRuto_PlayHittingSurfaceSfx(this);
        }
    }
    if (this->actor.bgCheckFlags & BGCHECKFLAG_WALL) {
        speedXZ = &this->actor.speed;
        if (*speedXZ != 0.0f) {
            s16 wallYaw;
            s16 rotY;
            s32 exitY;
            s32 reflY;
            s32 normalAngle;

            rotY = this->actor.world.rot.y;
            wallYaw = this->actor.wallYaw;
            reflY = (wallYaw * 2) - rotY;
            exitY = reflY + 0x8000;
            if ((s16)((reflY - wallYaw) + 0x8000) >= 0) {
                normalAngle = (s16)(exitY - wallYaw);
            } else {
                normalAngle = -(s16)(exitY - wallYaw);
            }
            if (normalAngle < 0x4001) {
                if (*speedXZ >= (kREG(27) * 0.01f) + 3.0f) {
                    *speedXZ *= (kREG(21) * 0.01f) + 0.6f;
                } else {
                    *speedXZ = 0.0f;
                }
                this->actor.world.rot.y = exitY;
                ChildRuto_PlayHittingSurfaceSfx(this);
                ChildRuto_PlayBouncingOffWallSfx(this);
            }
        }
    }
}

void ChildRuto_UpdateSpeedXZ(ChildRuto* this, PlayState* play) {
    f32* speedXZ = &this->actor.speed;
    DynaPolyActor* dynaPolyActor = DynaPoly_GetActor(&play->colCtx, this->actor.floorBgId);

    if (dynaPolyActor != NULL && dynaPolyActor->actor.id == ACTOR_EN_BOX) {
        if (*speedXZ != 0.0f) {
            *speedXZ *= 1.1f;
        } else {
            *speedXZ = 1.0f;
        }
    }
    if (*speedXZ >= (kREG(27) * 0.01f) + 3.0f) {
        *speedXZ *= (kREG(22) * 0.01f) + 0.98f;
    } else {
        *speedXZ = 0.0f;
    }
}

void ChildRuto_UpdatePosition(ChildRuto* this, PlayState* play) {
    ChildRuto_UpdateBouncing(this, play);
    ChildRuto_UpdateSpeedXZ(this, play);
    Actor_MoveXZGravity(&this->actor);
}

void ChildRuto_StopMoving(ChildRuto* this) {
    this->actor.velocity.x = 0.0f;
    this->actor.velocity.y = 0.0f;
    this->actor.velocity.z = 0.0f;
    this->actor.speed = 0.0f;
    this->actor.gravity = 0.0f;
    this->actor.minVelocityY = 0.0f;
}

void ChildRuto_UpdateWaterState(ChildRuto* this) {
    STACK_PAD(s32);
    f32 bobMagnitude;
    f32 startY;
    ChildRuto* thisx = this; // necessary to match

    if (this->waterState == ENRU1_WATER_OUTSIDE) {
        if ((this->actor.minVelocityY == 0.0f) && (this->actor.speed == 0.0f)) {
            // When Ruto's velocity has been slowed enough by the water, stop her motion
            this->waterState = ENRU1_WATER_IMMERSED;
            ChildRuto_StopMoving(this);
            this->bobPhase = 0;
            this->bobDepth = (this->actor.depthInWater - 10.0f) * 0.5f;
            this->sinkingStartPosY = this->actor.world.pos.y + thisx->bobDepth;
        } else {
            // Ruto is touching the water but still in motion, e.g. from being thrown
            this->actor.gravity = 0.0f;
            this->actor.minVelocityY *= 0.2f;
            this->actor.velocity.y *= 0.2f;
            if (this->actor.minVelocityY >= -0.1f) {
                this->actor.minVelocityY = 0.0f;
                this->actor.velocity.y = 0.0f;
            }
            this->actor.speed *= 0.5f;
            if (this->actor.speed <= 0.1f) {
                this->actor.speed = 0.0f;
            }
            this->actor.velocity.x = Math_SinS(this->actor.world.rot.y) * this->actor.speed;
            this->actor.velocity.z = Math_CosS(this->actor.world.rot.y) * this->actor.speed;
            Actor_UpdatePos(&this->actor);
        }
    } else {
        if (this->waterState == ENRU1_WATER_IMMERSED) {
            if (this->bobDepth <= 1.0f) {
                ChildRuto_StopMoving(this);
                this->waterState = ENRU1_WATER_BOBBING;
                this->isSinking = 0.0f;
            } else {
                f32 deltaY;

                bobMagnitude = this->bobDepth;
                startY = this->sinkingStartPosY;
                deltaY = Math_CosS(this->bobPhase) * -bobMagnitude;
                this->actor.world.pos.y = deltaY + startY;
                this->bobPhase += 0x3E8;
                this->bobDepth *= 0.95f;
            }
        } else {
            this->isSinking += 1.0f;
            if (this->isSinking > 0.0f) {
                this->waterState = ENRU1_WATER_SINKING;
            }
        }
    }
}

s32 ChildRuto_TalkOfferAccepted(ChildRuto* this, PlayState* play) {
    if (!Actor_TalkOfferAccepted(&this->actor, play)) {
        this->actor.flags |= ACTOR_FLAG_ATTENTION_ENABLED | ACTOR_FLAG_FRIENDLY;
        if (GET_INFTABLE(INFTABLE_RUTO_LET_LINK_CARRY)) {
            this->actor.textId = 0x404E;
            Actor_OfferTalkNearColChkInfoCylinder(&this->actor, play);
        } else if (GET_INFTABLE(INFTABLE_RUTO_EXPLAINED_WHY_IN_JABU)) {
            this->actor.textId = 0x404D;
            Actor_OfferTalkNearColChkInfoCylinder(&this->actor, play);
        } else {
            this->actor.textId = 0x404C;
            Actor_OfferTalkNearColChkInfoCylinder(&this->actor, play);
        }
        return false;
    }
    return true;
}

void ChildRuto_CheckForDoorSwitch(ChildRuto* this, PlayState* play) {
    DynaPolyActor* dynaPolyActor;
    s32 floorBgId;

    if ((this->actor.bgCheckFlags & BGCHECKFLAG_GROUND) && (this->actor.floorBgId != BGCHECK_SCENE)) {
        floorBgId = this->actor.floorBgId;
        dynaPolyActor = DynaPoly_GetActor(&play->colCtx, floorBgId);
        if ((dynaPolyActor != NULL) && (dynaPolyActor->actor.id == ACTOR_BG_BDAN_SWITCH)) {
            if (PARAMS_GET_U(dynaPolyActor->actor.params, 8, 6) == 0x38) {
                SET_INFTABLE(INFTABLE_RUTO_PLACED_ON_SWITCH);
                return;
            }
        }
    }
    CLEAR_INFTABLE(INFTABLE_RUTO_PLACED_ON_SWITCH);
}

s32 ChildRuto_IsOnSapphirePlatform(ChildRuto* this, PlayState* play) {
    STACK_PADS(s32, 2);
    CollisionContext* colCtx;
    DynaPolyActor* dynaPolyActor;
    s32 floorBgId;

    if ((this->actor.bgCheckFlags & BGCHECKFLAG_GROUND) && this->actor.floorBgId != BGCHECK_SCENE) {
        colCtx = &play->colCtx;
        floorBgId = this->actor.floorBgId; // necessary match, can't move this out of this block unfortunately
        dynaPolyActor = DynaPoly_GetActor(colCtx, floorBgId);
        if (dynaPolyActor != NULL && dynaPolyActor->actor.id == ACTOR_BG_BDAN_OBJECTS &&
            dynaPolyActor->actor.params == 0 && !Player_InCsMode(play) && play->msgCtx.msgLength == 0) {
            ChildRuto_StopMoving(this);
            play->csCtx.script = gRutoObtainingSapphireCs;
            gSaveContext.cutsceneTrigger = 1;
            this->action = ENRU1_ACTION_THROWN_ONTO_SAPPHIRE_PLATFORM;
            this->drawConfig = ENRU1_DRAW_NOTHING;
            this->bigOctoPlatform = (BgBdanObjects*)dynaPolyActor;
            this->actor.shape.shadowAlpha = 0;
            return true;
        }
    }
    return false;
}

void ChildRuto_UpdateSittingAction(ChildRuto* this, PlayState* play) {
    s8 curRoomNum;

    // Test if Link is picking Ruto up
    if (Actor_HasParent(&this->actor, play)) {
        // Ruto has been picked up
        curRoomNum = play->roomCtx.curRoom.num;
        this->roomNum3 = curRoomNum;
        this->action = ENRU1_ACTION_SITTING_CARRIED;
        ChildRuto_PlayLiftingSfx(this, play);
    } else if (!ChildRuto_IsOnSapphirePlatform(this, play) && !(this->actor.bgCheckFlags & BGCHECKFLAG_GROUND)) {
        STACK_PAD(s32);

        this->actor.minVelocityY = -((kREG(24) * 0.01f) + 6.8f);
        this->actor.gravity = -((kREG(23) * 0.01f) + 1.3f);
        this->action = ENRU1_ACTION_SITTING_RELEASED;
    }
}

void ChildRuto_CheckLanding(ChildRuto* this, PlayState* play) {
    if (!ChildRuto_IsOnSapphirePlatform(this, play)) {
        if ((this->actor.bgCheckFlags & BGCHECKFLAG_GROUND) && (this->actor.speed == 0.0f) &&
            (this->actor.minVelocityY == 0.0f)) {
            STACK_PAD(s32);

            ChildRuto_StopMoving(this);
            Actor_OfferCarry(&this->actor, play);
            this->action = ENRU1_ACTION_SITTING_IDLE;
            ChildRuto_DisableSittingOC(this);
            return;
        }

        if (this->actor.depthInWater > 0.0f) {
            this->action = ENRU1_ACTION_SITTING_ENTERING_WATER;
            this->waterState = ENRU1_WATER_OUTSIDE;
        }
    }
}

void ChildRuto_EndSeeingSapphireAnimation(ChildRuto* this, PlayState* play) {
    STACK_PADS(s32, 2);
    s8 curRoomNum = play->roomCtx.curRoom.num;

    if (ChildRuto_IsCsStateIdle(play)) {
        Animation_Change(&this->skelAnime, &gRutoChildSittingAnim, 1.0f, 0,
                         Animation_GetLastFrame(&gRutoChildSittingAnim), ANIMMODE_LOOP, -8.0f);
        SET_INFTABLE(INFTABLE_RUTO_BROUGHT_TO_SAPPHIRE_ROOM);
        this->action = ENRU1_ACTION_SITTING_CARRIED;
    }
    this->roomNum3 = curRoomNum;
}

s32 func_80AEE6D0(ChildRuto* this, PlayState* play) {
    STACK_PAD(s32);
    s8 curRoomNum = play->roomCtx.curRoom.num;

    if (!GET_INFTABLE(INFTABLE_RUTO_BROUGHT_TO_SAPPHIRE_ROOM) && (func_80AEB124(play) != NULL)) {
        if (!Player_InCsMode(play)) {
            Animation_Change(&this->skelAnime, &gRutoChildSeesSapphireAnim, 1.0f, 0,
                             Animation_GetLastFrame(&gRutoChildSquirmAnim), ANIMMODE_LOOP, -8.0f);
            func_80AED600(this);
            this->action = ENRU1_ACTION_SITTING_SEES_SAPPHIRE;
            this->walkingFrame = 0.0f;
            play->csCtx.script = gRutoFoundSapphireCs;
            gSaveContext.cutsceneTrigger = 1;
        }
        this->roomNum3 = curRoomNum;
        return true;
    }
    this->roomNum3 = curRoomNum;
    return false;
}

void ChildRuto_UpdateCarriedBehavior(ChildRuto* this, PlayState* play) {
    STACK_PADS(s32, 9);
    Player* player;
    f32* carryIdleTimer = &this->carryIdleTimer;

    if (Actor_HasNoParent(&this->actor, play)) {
        f32 frameCount = Animation_GetLastFrame(&gRutoChildSittingAnim);

        Animation_Change(&this->skelAnime, &gRutoChildSittingAnim, 1.0f, 0, frameCount, ANIMMODE_LOOP, -8.0f);
        func_80AED6DC(this, play);
        this->actor.speed *= (kREG(25) * 0.01f) + 1.0f;
        this->actor.velocity.y *= (kREG(26) * 0.01f) + 1.0f;
        this->actor.minVelocityY = -((kREG(24) * 0.01f) + 6.8f);
        this->actor.gravity = -((kREG(23) * 0.01f) + 1.3f);
        func_80AED57C(this);
        this->action = ENRU1_ACTION_SITTING_RELEASED;
        *carryIdleTimer = 0.0f;
    } else if (func_80AEE6D0(this, play)) {
        STACK_PAD(s32);

        *carryIdleTimer = 0.0f;
    } else {
        player = GET_PLAYER(play);
        if (player->stateFlags2 & PLAYER_STATE2_IDLE_FIDGET) {
            this->carryIdleTimer += 1.0f;
            if (this->action != ENRU1_ACTION_SITTING_LOSING_BALANCE) {
                if (*carryIdleTimer > 30.0f) {
                    if (Rand_S16Offset(0, 3) == 0) {
                        f32 frameCount = Animation_GetLastFrame(&gRutoChildSquirmAnim);

                        Animation_Change(&this->skelAnime, &gRutoChildSquirmAnim, 1.0f, 0, frameCount, ANIMMODE_LOOP,
                                         -8.0f);
                        func_80AED5DC(this);
                        this->action = ENRU1_ACTION_SITTING_LOSING_BALANCE;
                    }
                    *carryIdleTimer = 0.0f;
                }
            } else {
                if (*carryIdleTimer > 50.0f) {
                    f32 frameCount = Animation_GetLastFrame(&gRutoChildSittingAnim);

                    Animation_Change(&this->skelAnime, &gRutoChildSittingAnim, 1.0f, 0, frameCount, ANIMMODE_LOOP,
                                     -8.0f);
                    this->action = ENRU1_ACTION_SITTING_CARRIED;
                    *carryIdleTimer = 0.0f;
                }
            }
        } else {
            f32 frameCount = Animation_GetLastFrame(&gRutoChildSittingAnim);

            Animation_Change(&this->skelAnime, &gRutoChildSittingAnim, 1.0f, 0, frameCount, ANIMMODE_LOOP, -8.0f);
            *carryIdleTimer = 0.0f;
        }
    }
}

s32 ChildRuto_CheckHitBottomUnderwater(ChildRuto* this, PlayState* play) {
    if (this->actor.bgCheckFlags & BGCHECKFLAG_GROUND) {
        STACK_PAD(s32);

        ChildRuto_StopMoving(this);
        Actor_OfferCarry(&this->actor, play);
        this->action = ENRU1_ACTION_SITTING_IDLE;
        ChildRuto_DisableSittingOC(this);
        return true;
    }
    return false;
}

void ChildRuto_CheckSinkingState(ChildRuto* this, PlayState* play) {
    if ((!ChildRuto_CheckHitBottomUnderwater(this, play)) && (this->waterState == ENRU1_WATER_SINKING)) {
        this->action = ENRU1_ACTION_SITTING_SINKING;
        ChildRuto_StopMoving(this);
        this->actor.gravity = -0.1f;
        this->actor.minVelocityY = -((kREG(18) * 0.1f) + 0.7f);
    }
}

void ChildRuto_OfferCarry(ChildRuto* this, PlayState* play) {
    Actor_OfferCarry(&this->actor, play);
}

void ChildRuto_Sitting_Idle(ChildRuto* this, PlayState* play) {
    ChildRuto_TurnUpperBodyForward(this);
    ChildRuto_UpdateSittingOC(this, play);
    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_UpdateSkelAnime(this);
    ChildRuto_UpdateEyes(this);
    ChildRuto_OfferCarry(this, play);
    ChildRuto_UpdateSittingAction(this, play);
    func_80AED624(this, play);
    ChildRuto_ResetBgCheckFlags(this, play);
}

void ChildRuto_Sitting_Released(ChildRuto* this, PlayState* play) {
    ChildRuto_TurnUpperBodyForward(this);
    ChildRuto_UpdateSittingAT(this, play);
    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_CheckForDoorSwitch(this, play);
    ChildRuto_UpdatePosition(this, play);
    ChildRuto_UpdateSkelAnime(this);
    ChildRuto_UpdateEyes(this);
    ChildRuto_CheckLanding(this, play);
    func_80AED624(this, play);
    ChildRuto_ResetBgCheckFlags(this, play);
}

void ChildRuto_Sitting_EnteringWater(ChildRuto* this, PlayState* play) {
    ChildRuto_TurnUpperBodyForward(this);
    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_UpdateWaterState(this);
    ChildRuto_UpdateSkelAnime(this);
    ChildRuto_UpdateEyes(this);
    ChildRuto_CheckSinkingState(this, play);
    func_80AED624(this, play);
}

void ChildRuto_Sitting_SinkingInWater(ChildRuto* this, PlayState* play) {
    ChildRuto_TurnUpperBodyForward(this);
    ChildRuto_UpdateBgCheckInfo(this, play);
    Actor_MoveXZGravity(&this->actor);
    ChildRuto_UpdateSkelAnime(this);
    ChildRuto_UpdateEyes(this);
    ChildRuto_CheckHitBottomUnderwater(this, play);
    func_80AED624(this, play);
    ChildRuto_ResetBgCheckFlags(this, play);
}

void ChildRuto_Sitting_Carried(ChildRuto* this, PlayState* play) {
    ChildRuto_UpdateHeadRotation(this);
    ChildRuto_UpdateSkelAnime(this);
    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_CheckForDoorSwitch(this, play);
    ChildRuto_UpdateEyes(this);
    ChildRuto_CheckIfBackInHolesRoom(play);
    ChildRuto_UpdateCarriedBehavior(this, play);
}

void ChildRuto_Sitting_LosingBalance(ChildRuto* this, PlayState* play) {
    ChildRuto_TurnUpperBodyForward(this);
    ChildRuto_UpdateSkelAnime(this);
    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_CheckForDoorSwitch(this, play);
    ChildRuto_UpdateEyes(this);
    ChildRuto_CheckIfBackInHolesRoom(play);
    ChildRuto_UpdateCarriedBehavior(this, play);
}

void ChildRuto_Sitting_DisappearingInWater(ChildRuto* this, PlayState* play) {
    ChildRuto_TurnUpperBodyForward(this);
    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_UpdatePosition(this, play);
    ChildRuto_UpdateSkelAnime(this);
    ChildRuto_UpdateEyes(this);
    ChildRuto_FadeWhileSinking(this, play);
    func_80AED624(this, play);
}

void ChildRuto_Sitting_SeesSapphire(ChildRuto* this, PlayState* play) {
    ChildRuto_TurnUpperBodyForward(this);
    ChildRuto_UpdateSkelAnime(this);
    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_UpdateEyes(this);
    ChildRuto_EndSeeingSapphireAnimation(this, play);
}

void ChildRuto_Action_Unused(ChildRuto* this, PlayState* play) {
}

void ChildRuto_TurnUpperBodyTowardPlayer(ChildRuto* this, PlayState* play) {
    Player* player = GET_PLAYER(play);
    s16 trackingPreset;

    this->interactInfo.trackPos = player->actor.world.pos;
    this->interactInfo.yOffset = kREG(16) - 3.0f;
    trackingPreset = kREG(17) + 0xC;
    Npc_TrackPoint(&this->actor, &this->interactInfo, trackingPreset, NPC_TRACKING_HEAD_AND_TORSO);
}

void ChildRuto_TurnFullBodyTowardPlayer(ChildRuto* this, PlayState* play) {
    Player* player = GET_PLAYER(play);
    s16 trackingPreset;

    this->interactInfo.trackPos = player->actor.world.pos;
    this->interactInfo.yOffset = kREG(16) - 3.0f;
    trackingPreset = kREG(17) + 0xC;
    Npc_TrackPoint(&this->actor, &this->interactInfo, trackingPreset, NPC_TRACKING_FULL_BODY);
    this->actor.world.rot.y = this->actor.shape.rot.y;
}

void ChildRuto_PlaySittingSfx(ChildRuto* this) {
    if (Animation_OnFrame(&this->skelAnime, 11.0f)) {
        Sfx_PlaySfxAtPos(&this->actor.projectedPos, NA_SE_EV_LAND_DIRT);
    }
}

s32 ChildRuto_BecomingCarrier(ChildRuto* this, PlayState* play) {
    if (GET_INFTABLE(INFTABLE_RUTO_EXPLAINED_WHY_IN_JABU)) {
        f32 frameCount = Animation_GetLastFrame(&gRutoChildSitAnim);

        Animation_Change(&this->skelAnime, &gRutoChildSitAnim, 1.0f, 0, frameCount, ANIMMODE_ONCE, -8.0f);
        play->msgCtx.msgMode = MSGMODE_PAUSED;
        this->action = ENRU1_ACTION_SPEAK_JABU_SIT_DOWN;
        this->actor.flags &= ~(ACTOR_FLAG_ATTENTION_ENABLED | ACTOR_FLAG_FRIENDLY);
        return true;
    }
    return false;
}

void ChildRuto_CheckJabuTalk(ChildRuto* this, PlayState* play, s32 isTalking) {
    if (isTalking) {
        this->action = ENRU1_ACTION_SPEAK_JABU_TALKING;
    }
}

void ChildRuto_EndJabuTalk(ChildRuto* this, PlayState* play) {
    if (ChildRuto_MessageShouldAdvance(play) && !ChildRuto_BecomingCarrier(this, play)) {
        Message_CloseTextbox(play);
        SET_INFTABLE(INFTABLE_RUTO_EXPLAINED_WHY_IN_JABU);
        this->action = ENRU1_ACTION_SPEAK_JABU_IDLE;
    }
}

void ChildRuto_HoldSittingPose(ChildRuto* this, PlayState* play, s32 isFullySeated) {
    if (isFullySeated) {
        Animation_Change(&this->skelAnime, &gRutoChildSittingAnim, 1.0f, 0.0f,
                         Animation_GetLastFrame(&gRutoChildSittingAnim), ANIMMODE_LOOP, 0.0f);
        Message_CloseTextbox(play);
        SET_INFTABLE(INFTABLE_RUTO_LET_LINK_CARRY);
        func_80AED6DC(this, play);
        Actor_OfferCarry(&this->actor, play);
        this->action = ENRU1_ACTION_SITTING_IDLE;
        ChildRuto_DisableSittingOC(this);
    }
}

void ChildRuto_SpeakableJabu_PreSpawn(ChildRuto* this, PlayState* play) {
    this->action = ENRU1_ACTION_SPEAK_JABU_SPAWN;
}

void ChildRuto_SpeakableJabu_Spawn(ChildRuto* this, PlayState* play) {
    this->action = ENRU1_ACTION_SPEAK_JABU_IDLE;
    this->drawConfig = ENRU1_DRAW_OPA;
    this->actor.flags |= ACTOR_FLAG_ATTENTION_ENABLED | ACTOR_FLAG_FRIENDLY;
}

void ChildRuto_SpeakableJabu_Idle(ChildRuto* this, PlayState* play) {
    s32 isTalking;

    ChildRuto_TurnUpperBodyTowardPlayer(this, play);
    ChildRuto_UpdateSkelAnime(this);
    ChildRuto_UpdateEyes(this);
    ChildRuto_UpdateStandingOC(this, play);
    ChildRuto_UpdateBgCheckInfo(this, play);
    isTalking = ChildRuto_TalkOfferAccepted(this, play);
    func_80AED624(this, play);
    ChildRuto_CheckJabuTalk(this, play, isTalking);
}

void ChildRuto_SpeakableJabu_Talking(ChildRuto* this, PlayState* play) {
    ChildRuto_TurnFullBodyTowardPlayer(this, play);
    ChildRuto_UpdateSkelAnime(this);
    ChildRuto_UpdateEyes(this);
    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_EndJabuTalk(this, play);
}

void ChildRuto_SpeakableJabu_TakingSeat(ChildRuto* this, PlayState* play) {
    s32 animFinished;

    ChildRuto_TurnUpperBodyForward(this);
    animFinished = ChildRuto_UpdateSkelAnime(this);
    ChildRuto_PlaySittingSfx(this);
    ChildRuto_UpdateEyes(this);
    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_HoldSittingPose(this, play, animFinished);
}

void ChildRuto_PlayStepSoundNearSapphire(ChildRuto* this) {
    SkelAnime* skelAnime = &this->skelAnime;

    if (Animation_OnFrame(skelAnime, 2.0f) || Animation_OnFrame(skelAnime, 7.0f) ||
        Animation_OnFrame(skelAnime, 12.0f) || Animation_OnFrame(skelAnime, 18.0f) ||
        Animation_OnFrame(skelAnime, 25.0f) || Animation_OnFrame(skelAnime, 33.0f)) {
        Sfx_PlaySfxAtPos(&this->actor.projectedPos, NA_SE_PL_WALK_GROUND + SURFACE_SFX_OFFSET_JABU);
    }
}

void ChildRuto_PlayAbductedSfx(ChildRuto* this, PlayState* play) {
    SfxSource_PlaySfxAtFixedWorldPos(play, &this->actor.projectedPos, 20, NA_SE_VO_RT_FALL);
}

/**
 * Ruto laughs while picking up the Spiritual Stone.
 */
void ChildRuto_PlayLaughingSfx(ChildRuto* this) {
    if (Animation_OnFrame(&this->skelAnime, 5.0f)) {
        Sfx_PlaySfxAtPos(&this->actor.projectedPos, NA_SE_VO_RT_LAUGH_0);
    }
}

void ChildRuto_PlayStartledSfx(ChildRuto* this) {
    Sfx_PlaySfxAtPos(&this->actor.projectedPos, NA_SE_VO_RT_THROW);
}

void ChildRuto_RespondToSapphirePlatformMoving(ChildRuto* this) {
    if (ChildRuto_GetPlatformCamSetting(this) == CAM_SET_NORMAL1) {
        ChildRuto_SetEyes(this, ENRU1_EYES_UP);
        ChildRuto_SetMouth(this, ENRU1_MOUTH_OPEN);
        if (this->skelAnime.mode != ANIMMODE_ONCE) {
            ChildRuto_AnimationChange(this, &gRutoChildShutterAnim, ANIMMODE_ONCE, -8.0f, false);
            ChildRuto_PlayStartledSfx(this);
        }
    }
}

void ChildRuto_LookUpAtSapphire(ChildRuto* this) {
    f32 curFrame;

    if (sReachedForSapphire == 0) {
        curFrame = this->skelAnime.curFrame;
        if (curFrame >= 60.0f) {
            ChildRuto_SetEyes(this, ENRU1_EYES_UP);
            ChildRuto_SetMouth(this, ENRU1_MOUTH_SMILING);
            func_80AED57C(this);
            sReachedForSapphire = 1;
        }
    }
}

void ChildRuto_SetupRetrievingSapphireAnimation(ChildRuto* this, PlayState* play) {
    f32 frameCount;
    CsCmdActorCue* cue;
    CsCmdActorCue* cue2;
    s16 newRotTmp;

    if (ChildRuto_CheckCueNotMatchingId(play, 1, 3)) {
        frameCount = Animation_GetLastFrame(&gRutoChildWalkToAndHoldUpSapphireAnim);
        // this weird part with the redundant variable is necessary to match for some reason
        cue2 = play->csCtx.actorCues[3];
        cue = cue2;
        this->actor.world.pos.x = cue->startPos.x;
        this->actor.world.pos.y = cue->startPos.y;
        this->actor.world.pos.z = cue->startPos.z;
        newRotTmp = cue->rot.x;
        this->actor.shape.rot.x = newRotTmp;
        this->actor.world.rot.x = newRotTmp;
        newRotTmp = cue->rot.y;
        this->actor.shape.rot.y = newRotTmp;
        this->actor.world.rot.y = newRotTmp;
        newRotTmp = cue->rot.z;
        this->actor.shape.rot.z = newRotTmp;
        this->actor.world.rot.z = newRotTmp;
        Animation_Change(&this->skelAnime, &gRutoChildWalkToAndHoldUpSapphireAnim, 1.0f, 0.0f, frameCount,
                         ANIMMODE_ONCE, 0.0f);
        ChildRuto_StartWalkingTowardSapphire(this, play);
        this->action = ENRU1_ACTION_RETRIEVING_SAPPHIRE;
        this->drawConfig = ENRU1_DRAW_OPA;
        this->actor.shape.shadowAlpha = 255;
    }
}

void ChildRuto_HoldUpSapphire(ChildRuto* this, s32 doneWalking) {
    if (doneWalking) {
        Animation_Change(&this->skelAnime, &gRutoChildHoldArmsUpAnim, 1.0f, 0.0f,
                         Animation_GetLastFrame(&gRutoChildHoldArmsUpAnim), ANIMMODE_LOOP, 0.0f);
        ChildRuto_StopWalkingTowardSapphire(this);
        this->action = ENRU1_ACTION_HOLDING_SAPPHIRE;
    }
}

void ChildRuto_BringHandsDown(ChildRuto* this, PlayState* play) {
    if (ChildRuto_CheckCueNotMatchingId(play, 2, 3)) {
        Animation_Change(&this->skelAnime, &gRutoChildBringHandsDownAnim, 1.0f, 0,
                         Animation_GetLastFrame(&gRutoChildBringHandsDownAnim), ANIMMODE_ONCE, -8.0f);
        this->action = ENRU1_ACTION_DONE_HOLDING_SAPPHIRE;
    }
}

void ChildRuto_KeepArmsDown(ChildRuto* this, s32 armsAreDown) {
    if (armsAreDown) {
        Animation_Change(&this->skelAnime, &gRutoChildWait2Anim, 1.0f, 0, Animation_GetLastFrame(&gRutoChildWait2Anim),
                         ANIMMODE_LOOP, -8.0f);
        this->action = ENRU1_ACTION_MISSION_ACCOMPLISHED;
    }
}

void ChildRuto_EndRetrievalCutscene(ChildRuto* this, PlayState* play) {
    STACK_PADS(s32, 2);
    s8 curRoomNum;

    if (!(DEBUG_FEATURES && IS_CUTSCENE_LAYER) && ChildRuto_IsCsStateIdle(play)) {
        curRoomNum = play->roomCtx.curRoom.num;
        SET_INFTABLE(INFTABLE_RUTO_HAS_SAPPHIRE);
        Flags_SetSwitch(play, ChildRuto_GetSwitchFlag(this));
        ChildRuto_SetPlatformCamSetting(this, CAM_SET_NORMAL0);
        this->action = ENRU1_ACTION_READY_TO_GO_HOME;
        this->actor.room = curRoomNum;
    }
}

void ChildRuto_RespondToAbduction(ChildRuto* this, PlayState* play) {
    if (ChildRuto_GetPlatformCamSetting(this) == CAM_SET_DUNGEON0) {
        this->actor.flags |= ACTOR_FLAG_ATTENTION_ENABLED | ACTOR_FLAG_FRIENDLY;
        this->actor.textId = 0x4048;
#if !OOT_PAL_N64
        Message_ContinueTextbox(play, this->actor.textId);
#else
        Message_StartTextbox(play, this->actor.textId, NULL);
#endif
        ChildRuto_PlayAbductedSfx(this, play);
        this->action = ENRU1_ACTION_BEING_ABDUCTED;
        this->drawConfig = ENRU1_DRAW_NOTHING;
    }
}

void ChildRuto_RemoveInAbduction(ChildRuto* this, PlayState* play) {
    if (ChildRuto_IsTextboxClosing(play)) {
        ChildRuto_SetPlatformCamSetting(this, CAM_SET_DUNGEON1);
        Actor_Kill(&this->actor);
    }
}

void ChildRuto_SapphireRoom_ThrownOntoPlatform(ChildRuto* this, PlayState* play) {
    ChildRuto_TurnUpperBodyForward(this);
    ChildRuto_UpdateSkelAnime(this);
    ChildRuto_UpdateEyes(this);
    ChildRuto_SetupRetrievingSapphireAnimation(this, play);
#if DEBUG_FEATURES
    func_80AEB220(this, play);
#endif
}

void ChildRuto_SapphireRoom_Retrieving(ChildRuto* this, PlayState* play) {
    s32 animFinished;

    ChildRuto_TurnUpperBodyForward(this);
    ChildRuto_WalkTowardSapphire(this, play);
    ChildRuto_UpdateBgCheckInfo(this, play);
    animFinished = ChildRuto_UpdateSkelAnime(this);
    ChildRuto_PlayLaughingSfx(this);
    ChildRuto_LookUpAtSapphire(this);
    ChildRuto_PlayStepSoundNearSapphire(this);
    ChildRuto_HoldUpSapphire(this, animFinished);
#if DEBUG_FEATURES
    func_80AEB220(this, play);
#endif
}

void ChildRuto_SapphireRoom_Holding(ChildRuto* this, PlayState* play) {
    ChildRuto_TurnUpperBodyForward(this);
    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_UpdateSkelAnime(this);
    ChildRuto_BringHandsDown(this, play);
#if DEBUG_FEATURES
    func_80AEB220(this, play);
#endif
}

void ChildRuto_SapphireRoom_DoneHolding(ChildRuto* this, PlayState* play) {
    s32 animFinished;

    ChildRuto_TurnUpperBodyForward(this);
    ChildRuto_UpdateBgCheckInfo(this, play);
    animFinished = ChildRuto_UpdateSkelAnime(this);
    ChildRuto_UpdateEyes(this);
    ChildRuto_KeepArmsDown(this, animFinished);
#if DEBUG_FEATURES
    func_80AEB220(this, play);
#endif
}

void ChildRuto_SapphireRoom_MissionAccomplished(ChildRuto* this, PlayState* play) {
    ChildRuto_TurnUpperBodyForward(this);
    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_UpdateSkelAnime(this);
    ChildRuto_UpdateEyes(this);
    ChildRuto_EndRetrievalCutscene(this, play);
#if DEBUG_FEATURES
    func_80AEB220(this, play);
#endif
}

void ChildRuto_SapphireRoom_ReadyToGoHome(ChildRuto* this, PlayState* play) {
    ChildRuto_TurnUpperBodyForward(this);
    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_UpdateSkelAnime(this);
    ChildRuto_UpdateEyes(this);
    ChildRuto_RespondToSapphirePlatformMoving(this);
    ChildRuto_RespondToAbduction(this, play);
}

void ChildRuto_SapphireRoom_BeingAbducted(ChildRuto* this, PlayState* play) {
    ChildRuto_TurnUpperBodyForward(this);
    ChildRuto_RemoveInAbduction(this, play);
}

void ChildRuto_InitInSapphireRoom(ChildRuto* this, PlayState* play) {
    if (GET_INFTABLE(INFTABLE_RUTO_HAS_SAPPHIRE) && !GET_INFTABLE(INFTABLE_RUTO_ABDUCTED)) {
        STACK_PAD(s32);

        ChildRuto_AnimationChange(this, &gRutoChildWait2Anim, ANIMMODE_LOOP, 0, false);
        this->action = ENRU1_ACTION_WAITING_IN_SAPPHIRE_ROOM;
        this->bigOctoPlatform = ChildRuto_FindBigOctoPlatform(play);
        ChildRuto_SetPlatformCamSetting(this, CAM_SET_NORMAL0);
        this->actor.flags &= ~(ACTOR_FLAG_ATTENTION_ENABLED | ACTOR_FLAG_FRIENDLY);
    } else {
        Actor_Kill(&this->actor);
    }
}

void ChildRuto_SapphireRoom_Waiting(ChildRuto* this, PlayState* play) {
    this->bigOctoPlatform = ChildRuto_FindBigOctoPlatform(play);
    if (this->bigOctoPlatform != NULL) {
        this->action = ENRU1_ACTION_READY_TO_GO_HOME;
        this->drawConfig = ENRU1_DRAW_OPA;
        ChildRuto_SetPlatformCamSetting(this, CAM_SET_NORMAL0);
    }
}

void ChildRuto_InitBesideKingZora(ChildRuto* this, PlayState* play) {
    if (GET_EVENTCHKINF(EVENTCHKINF_37) && LINK_IS_CHILD) {
        ChildRuto_AnimationChange(this, &gRutoChildWait2Anim, ANIMMODE_LOOP, 0, false);
        this->actor.flags &= ~ACTOR_FLAG_UPDATE_CULLING_DISABLED;
        this->action = ENRU1_ACTION_THRONE_IDLE;
        this->drawConfig = ENRU1_DRAW_OPA;
    } else {
        Actor_Kill(&this->actor);
    }
}

s32 ChildRuto_ThroneRoomTalkOfferAccepted(ChildRuto* this, PlayState* play) {
    if (!Actor_TalkOfferAccepted(&this->actor, play)) {
        this->actor.flags |= ACTOR_FLAG_ATTENTION_ENABLED | ACTOR_FLAG_FRIENDLY;
        this->actor.textId = MaskReaction_GetTextId(play, MASK_REACTION_SET_RUTO);
        if (this->actor.textId == 0) {
            this->actor.textId = 0x402C;
        }
        Actor_OfferTalkNearColChkInfoCylinder(&this->actor, play);
        return false;
    }
    return true;
}

s32 ChildRuto_IsThroneRoomTextClosing(ChildRuto* this, PlayState* play) {
    if (Message_GetState(&play->msgCtx) == TEXT_STATE_CLOSING) {
        this->actor.flags &= ~(ACTOR_FLAG_ATTENTION_ENABLED | ACTOR_FLAG_FRIENDLY);
        return true;
    }
    return false;
}

void ChildRuto_StartThroneRoomTalk(ChildRuto* this, PlayState* play, s32 isTalking) {
    if (isTalking) {
        this->action = ENRU1_ACTION_THRONE_TALK;
    }
}

void ChildRuto_EndThroneRoomTalk(ChildRuto* this, PlayState* play) {
    if (ChildRuto_IsThroneRoomTextClosing(this, play)) {
        this->action = ENRU1_ACTION_THRONE_IDLE;
    }
}

void ChildRuto_ThroneRoom_Idle(ChildRuto* this, PlayState* play) {
    ChildRuto_TurnUpperBodyTowardPlayer(this, play);
    ChildRuto_UpdateSkelAnime(this);
    ChildRuto_UpdateEyes(this);
    ChildRuto_UpdateStandingOC(this, play);
    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_StartThroneRoomTalk(this, play, ChildRuto_ThroneRoomTalkOfferAccepted(this, play));
}

void ChildRuto_ThroneRoom_Talk(ChildRuto* this, PlayState* play) {
    ChildRuto_TurnFullBodyTowardPlayer(this, play);
    ChildRuto_UpdateSkelAnime(this);
    ChildRuto_UpdateEyes(this);
    ChildRuto_UpdateBgCheckInfo(this, play);
    ChildRuto_EndThroneRoomTalk(this, play);
}

/**
 * Places Ruto beside the door switch outside the room with the map.
 */
void ChildRuto_InitBesideDoorSwitch(ChildRuto* this, PlayState* play) {
    s8 actorRoom;

    if (GET_INFTABLE(INFTABLE_RUTO_MET_FIRST_TIME) && GET_INFTABLE(INFTABLE_RUTO_PLACED_ON_SWITCH) &&
        !GET_INFTABLE(INFTABLE_RUTO_HAS_SAPPHIRE) && !ChildRuto_IsAssistingLink(this, play)) {
        ChildRuto_AnimationChange(this, &gRutoChildWait2Anim, ANIMMODE_LOOP, 0, false);
        actorRoom = this->actor.room;
        this->action = ENRU1_ACTION_SPEAK_JABU_PRE_SPAWN;
        this->actor.room = -1;
        this->drawConfig = ENRU1_DRAW_NOTHING;
        this->roomNum1 = actorRoom;
        this->roomNum3 = actorRoom;
        this->roomNum2 = actorRoom;
        PRINTF(T("スイッチルトセット!!!!!!!!!!!!!!!!!!!!!!\n", "Ruto switch set!!!!!!!!!!!!!!!!!!!!!!\n"));
    } else {
        PRINTF(T("スイッチルトセットしない!!!!!!!!!!!!!!!!!!!!!!\n", "Ruto switch not set!!!!!!!!!!!!!!!!!!!!!!\n"));
        Actor_Kill(&this->actor);
    }
}

#if DEBUG_FEATURES
void func_80AF0050(ChildRuto* this, PlayState* play) {
    ChildRuto_AnimationChange(this, &gRutoChildWait2Anim, ANIMMODE_LOOP, 0, false);
    this->action = ENRU1_ACTION_THROWN_ONTO_SAPPHIRE_PLATFORM;
    this->roomNum1 = this->actor.room;
    this->bigOctoPlatform = ChildRuto_FindBigOctoPlatform(play);
    this->actor.room = -1;
}
#endif

void ChildRuto_Update(Actor* thisx, PlayState* play) {
    ChildRuto* this = (ChildRuto*)thisx;

    if (this->action < 0 || this->action >= ARRAY_COUNT(sActionFuncs) || sActionFuncs[this->action] == NULL) {
        PRINTF(VT_FGCOL(RED) T("メインモードがおかしい!!!!!!!!!!!!!!!!!!!!!!!!!\n",
                               "The main mode is wrong!!!!!!!!!!!!!!!!!!!!!!!!!\n") VT_RST);
        return;
    }

    sActionFuncs[this->action](this, play);
}

void ChildRuto_Init(Actor* thisx, PlayState* play) {
    STACK_PAD(s32);
    ChildRuto* this = (ChildRuto*)thisx;

    ActorShape_Init(&this->actor.shape, 0.0f, ActorShadow_DrawCircle, 30.0f);
    SkelAnime_InitFlex(play, &this->skelAnime, &gRutoChildSkel, NULL, this->jointTable, this->morphTable, 17);
    ChildRuto_InitColliders(&this->actor, play);
    switch (ChildRuto_GetType(this)) {
        case ENRU1_TYPE_BOSS_ROOM:
            ChildRuto_InitInBossRoom(this, play);
            break;
        case ENRU1_TYPE_FOUNTAIN:
            ChildRuto_InitOutsideJabuJabu(this, play);
            break;
        case ENRU1_TYPE_HOLES_ROOM:
            ChildRuto_InitInJabuJabuHolesRoom(this, play);
            break;
        case ENRU1_TYPE_BASEMENT:
            ChildRuto_InitInJabuJabuBasement(this, play);
            break;
        case ENRU1_TYPE_SAPPHIRE_ROOM:
            ChildRuto_InitInSapphireRoom(this, play);
            break;
        case ENRU1_TYPE_BESIDE_KZ:
            ChildRuto_InitBesideKingZora(this, play);
            break;
        case ENRU1_TYPE_BESIDE_DOOR_SWITCH:
            ChildRuto_InitBesideDoorSwitch(this, play);
            break;
#if DEBUG_FEATURES
        case ENRU1_TYPE_DEBUG:
            func_80AF0050(this, play);
            break;
#endif
        default:
            Actor_Kill(&this->actor);
            PRINTF(T("該当 arge_data = %d 無し\n", "Relevant arge_data = %d unacceptable\n"), ChildRuto_GetType(this));
            break;
    }
}

void ChildRuto_PreLimbDraw(ChildRuto* this, PlayState* play, s32 limbIndex, Vec3s* rot) {
    Vec3s* torsoRot = &this->interactInfo.torsoRot;
    Vec3s* headRot = &this->interactInfo.headRot;

    switch (limbIndex) {
        case RUTO_CHILD_CHEST:
            rot->x += torsoRot->y;
            rot->y -= torsoRot->x;
            break;
        case RUTO_CHILD_HEAD:
            rot->x += headRot->y;
            rot->z += headRot->x;
            break;
    }
}

s32 ChildRuto_OverrideLimbDraw(PlayState* play, s32 limbIndex, Gfx** dList, Vec3f* pos, Vec3s* rot, void* thisx,
                           Gfx** gfx) {
    ChildRuto* this = (ChildRuto*)thisx;

    if ((this->preLimbDrawIndex < 0) || (this->preLimbDrawIndex > 0) ||
        (*sPreLimbDrawFuncs[this->preLimbDrawIndex] == NULL)) {
        PRINTF(VT_FGCOL(RED) T("首回しモードがおかしい!!!!!!!!!!!!!!!!!!!!!!!!!\n",
                               "Neck rotation mode is improper!!!!!!!!!!!!!!!!!!!!!!!!!\n") VT_RST);
    } else {
        sPreLimbDrawFuncs[this->preLimbDrawIndex](this, play, limbIndex, rot);
    }
    return false;
}

void ChildRuto_PostLimbDraw(PlayState* play, s32 limbIndex, Gfx** dList, Vec3s* rot, void* thisx, Gfx** gfx) {
    ChildRuto* this = (ChildRuto*)thisx;

    if (limbIndex == RUTO_CHILD_HEAD) {
        Vec3f multVec;
        Vec3f focusPos;

        multVec = sMultVec;
        Matrix_MultVec3f(&multVec, &focusPos);
        this->actor.focus.pos.x = focusPos.x;
        this->actor.focus.pos.y = focusPos.y;
        this->actor.focus.pos.z = focusPos.z;
        this->actor.focus.rot.x = this->actor.world.rot.x;
        this->actor.focus.rot.y = this->actor.world.rot.y;
        this->actor.focus.rot.z = this->actor.world.rot.z;
    }
}

void ChildRuto_DrawNothing(ChildRuto* this, PlayState* play) {
}

void ChildRuto_DrawOpa(ChildRuto* this, PlayState* play) {
    STACK_PADS(s32, 2);
    s16 eyes = this->eyes;
    void* eyeTex = sEyeTextures[eyes];
    s16 mouth = this->mouth;
    SkelAnime* skelAnime = &this->skelAnime;
    void* mouthTex = sMouthTextures[mouth];
    STACK_PAD(s32);

    OPEN_DISPS(play->state.gfxCtx, "../z_en_ru1.c", 1282);

    Gfx_SetupDL_25Opa(play->state.gfxCtx);

    gSPSegment(POLY_OPA_DISP++, 0x08, SEGMENTED_TO_VIRTUAL(eyeTex));
    gSPSegment(POLY_OPA_DISP++, 0x09, SEGMENTED_TO_VIRTUAL(eyeTex));
    gSPSegment(POLY_OPA_DISP++, 0x09, SEGMENTED_TO_VIRTUAL(mouthTex));
    gDPSetEnvColor(POLY_OPA_DISP++, 0, 0, 0, 255);
    gSPSegment(POLY_OPA_DISP++, 0x0C, ACTOR_SETUP_OPA_DL);

    POLY_OPA_DISP = SkelAnime_DrawFlex(play, skelAnime->skeleton, skelAnime->jointTable, skelAnime->dListCount,
                                       ChildRuto_OverrideLimbDraw, ChildRuto_PostLimbDraw, this, POLY_OPA_DISP);

    CLOSE_DISPS(play->state.gfxCtx, "../z_en_ru1.c", 1309);
}

void ChildRuto_DrawXlu(ChildRuto* this, PlayState* play) {
    STACK_PADS(s32, 2);
    s16 eyes = this->eyes;
    void* eyeTex = sEyeTextures[eyes];
    s16 mouth = this->mouth;
    SkelAnime* skelAnime = &this->skelAnime;
    void* mouthTex = sMouthTextures[mouth];
    STACK_PAD(s32);

    OPEN_DISPS(play->state.gfxCtx, "../z_en_ru1.c", 1324);

    Gfx_SetupDL_25Xlu(play->state.gfxCtx);

    gSPSegment(POLY_XLU_DISP++, 0x08, SEGMENTED_TO_VIRTUAL(eyeTex));
    gSPSegment(POLY_XLU_DISP++, 0x09, SEGMENTED_TO_VIRTUAL(eyeTex));
    gSPSegment(POLY_XLU_DISP++, 0x09, SEGMENTED_TO_VIRTUAL(mouthTex));
    gDPSetEnvColor(POLY_XLU_DISP++, 0, 0, 0, this->alpha);
    gSPSegment(POLY_XLU_DISP++, 0x0C, gActorSetupXluDL);

    POLY_XLU_DISP = SkelAnime_DrawFlex(play, skelAnime->skeleton, skelAnime->jointTable, skelAnime->dListCount,
                                       ChildRuto_OverrideLimbDraw, NULL, this, POLY_XLU_DISP);

    CLOSE_DISPS(play->state.gfxCtx, "../z_en_ru1.c", 1353);
}

void ChildRuto_Draw(Actor* thisx, PlayState* play) {
    ChildRuto* this = (ChildRuto*)thisx;

    if (this->drawConfig < 0 || this->drawConfig >= ARRAY_COUNT(sDrawFuncs) || sDrawFuncs[this->drawConfig] == NULL) {
        PRINTF(VT_FGCOL(RED) T("描画モードがおかしい!!!!!!!!!!!!!!!!!!!!!!!!!\n",
                               "The drawing mode is wrong!!!!!!!!!!!!!!!!!!!!!!!!!\n") VT_RST);
        return;
    }
    sDrawFuncs[this->drawConfig](this, play);
}
