#include "z_en_go.h"
#include "src/overlays/actors/ovl_En_Bom/z_en_bom.h"

#include "libc64/math64.h"
#include "libc64/qrand.h"
#include "attributes.h"
#include "gfx.h"
#include "gfx_setupdl.h"
#include "one_point_cutscene.h"
#include "segmented_address.h"
#include "sfx.h"
#include "stack_pad.h"
#include "sys_matrix.h"
#include "z_lib.h"
#include "play_state.h"
#include "player.h"
#include "save.h"

#include "assets/objects/gameplay_keep/dust_textures.h"
#include "assets/objects/object_oF1d_map/object_oF1d_map.h"

#define FLAGS                                                                                  \
    (ACTOR_FLAG_ATTENTION_ENABLED | ACTOR_FLAG_FRIENDLY | ACTOR_FLAG_UPDATE_CULLING_DISABLED | \
     ACTOR_FLAG_DRAW_CULLING_DISABLED)

void Goron_Init(Actor* thisx, PlayState* play);
void Goron_Destroy(Actor* thisx, PlayState* play);
void Goron_Update(Actor* thisx, PlayState* play);
void Goron_Draw(Actor* thisx, PlayState* play);

void func_80A3FEB4(Goron* this, PlayState* play);
void Goron_StopRolling(Goron* this, PlayState* play);
void func_80A4008C(Goron* this, PlayState* play);
void Goron_GoronLinkRolling(Goron* this, PlayState* play);
void Goron_FireGenericActionFunc(Goron* this, PlayState* play);
void Goron_CurledUp(Goron* this, PlayState* play);
void Goron_WakeUp(Goron* this, PlayState* play);

void func_80A40494(Goron* this, PlayState* play);
void func_80A405CC(Goron* this, PlayState* play);
void Goron_BiggoronActionFunc(Goron* this, PlayState* play);
void func_80A408D8(Goron* this, PlayState* play);

void func_80A40B1C(Goron* this, PlayState* play);
void Goron_GetItem(Goron* this, PlayState* play);
void func_80A40C78(Goron* this, PlayState* play);
void Goron_Eyedrops(Goron* this, PlayState* play);
void func_80A40DCC(Goron* this, PlayState* play);

void Goron_SpawnEffectDust(Goron* this, Vec3f* pos, Vec3f* velocity, Vec3f* accel, u8 initialTimer, f32 scale,
                          f32 scaleStep);
void Goron_UpdateEffects(Goron* this);
void Goron_DrawEffects(Goron* this, PlayState* play);

ActorProfile En_Go_Profile = {
    /**/ ACTOR_GORON,
    /**/ ACTORCAT_NPC,
    /**/ FLAGS,
    /**/ OBJECT_OF1D_MAP,
    /**/ sizeof(Goron),
    /**/ Goron_Init,
    /**/ Goron_Destroy,
    /**/ Goron_Update,
    /**/ Goron_Draw,
};

static ColliderCylinderInit sCylinderInit = {
    {
        COL_MATERIAL_NONE,
        AT_NONE,
        AC_NONE,
        OC1_ON | OC1_TYPE_ALL,
        OC2_TYPE_2,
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
    { 20, 46, 0, { 0, 0, 0 } },
};

static CollisionCheckInfoInit2 sColChkInfoInit = { 0, 0, 0, 0, MASS_IMMOVABLE };

typedef enum GoronAnimation {
    /* 0 */ ENGO_ANIM_0,
    /* 1 */ ENGO_ANIM_1,
    /* 2 */ ENGO_ANIM_2,
    /* 3 */ ENGO_ANIM_3
} GoronAnimation;

static AnimationSpeedInfo sAnimationInfo[] = {
    { &gGoronAnim_004930, 0.0f, ANIMMODE_LOOP_INTERP, 0.0f },
    { &gGoronAnim_004930, 0.0f, ANIMMODE_LOOP_INTERP, -10.0f },
    { &gGoronAnim_0029A8, 1.0f, ANIMMODE_LOOP_INTERP, -10.0f },
    { &gGoronAnim_010590, 1.0f, ANIMMODE_LOOP_INTERP, -10.0f },
};

void Goron_SetupAction(Goron* this, GoronActionFunc actionFunc) {
    this->actionFunc = actionFunc;
}

u16 Goron_GetTextID(PlayState* play, Actor* thisx) {
    Player* player = GET_PLAYER(play);

    switch (PARAMS_GET_NOSHIFT(thisx->params, 4, 4)) {
        case 0x90:
            if (gSaveContext.save.info.playerData.bgsFlag) {
                return 0x305E;
            } else if (INV_CONTENT(ITEM_TRADE_ADULT) >= ITEM_CLAIM_CHECK) {
                if (Environment_GetBgsDayCount() >= 3) {
                    return 0x305E;
                } else {
                    return 0x305D;
                }
            } else if (INV_CONTENT(ITEM_TRADE_ADULT) >= ITEM_EYE_DROPS) {
                player->exchangeItemId = EXCH_ITEM_EYE_DROPS;
                return 0x3059;
            } else if (INV_CONTENT(ITEM_TRADE_ADULT) >= ITEM_PRESCRIPTION) {
                return 0x3058;
            } else {
                player->exchangeItemId = EXCH_ITEM_BROKEN_GORONS_SWORD;
                return 0x3053;
            }
        case 0x00:
            if (CHECK_QUEST_ITEM(QUEST_MEDALLION_FIRE)) {
                if (GET_INFTABLE(INFTABLE_10F)) {
                    return 0x3042;
                } else {
                    return 0x3041;
                }
            } else if (CHECK_OWNED_EQUIP(EQUIP_TYPE_TUNIC, EQUIP_INV_TUNIC_GORON) || GET_INFTABLE(INFTABLE_10D)) {
                if (GET_INFTABLE(INFTABLE_10E)) {
                    return 0x3038;
                } else {
                    return 0x3037;
                }
            } else {
                if (GET_INFTABLE(INFTABLE_109)) {
                    if (GET_INFTABLE(INFTABLE_10A)) {
                        return 0x3033;
                    } else {
                        return 0x3032;
                    }
                } else {
                    return 0x3030;
                }
            }
        case 0x10:
            if (Flags_GetSwitch(play, PARAMS_GET_NOMASK(thisx->params, 8))) {
                return 0x3052;
            } else {
                return 0x3051;
            }
        case 0x20:
            if (CHECK_QUEST_ITEM(QUEST_GORON_RUBY)) {
                return 0x3027;
            } else if (GET_EVENTCHKINF(EVENTCHKINF_23)) {
                return 0x3021;
            } else if (GET_INFTABLE(INFTABLE_E0)) {
                return 0x302A;
            } else {
                return 0x3008;
            }
        case 0x30:
            if (CHECK_QUEST_ITEM(QUEST_GORON_RUBY)) {
                return 0x3027;
            } else if (GET_EVENTCHKINF(EVENTCHKINF_23)) {
                return 0x3026;
            } else {
                return 0x3009;
            }
        case 0x40:
            if (CHECK_QUEST_ITEM(QUEST_GORON_RUBY)) {
                return 0x3027;
            } else if (GET_EVENTCHKINF(EVENTCHKINF_23)) {
                return 0x3026;
            } else {
                return 0x300A;
            }
        case 0x50:
            if (CHECK_QUEST_ITEM(QUEST_GORON_RUBY)) {
                return 0x3027;
            } else if (GET_INFTABLE(INFTABLE_F0)) {
                return 0x3015;
            } else {
                return 0x3014;
            }
        case 0x60:
            if (CHECK_QUEST_ITEM(QUEST_GORON_RUBY)) {
                return 0x3027;
            } else if (GET_INFTABLE(INFTABLE_F4)) {
                return 0x3017;
            } else {
                return 0x3016;
            }
        case 0x70:
            if (CHECK_QUEST_ITEM(QUEST_GORON_RUBY)) {
                return 0x3027;
            } else if (GET_INFTABLE(INFTABLE_F8)) {
                return 0x3019;
            } else {
                return 0x3018;
            }
        default:
            return 0x0000;
    }
}

s16 Goron_UpdateTalkState(PlayState* play, Actor* thisx) {
    s16 talkState = NPC_TALK_STATE_TALKING;
    f32 xzRange;
    f32 yRange = fabsf(thisx->yDistToPlayer) + 1.0f;

    xzRange = thisx->xzDistToPlayer + 1.0f;
    switch (Message_GetState(&play->msgCtx)) {
        if (play) {}
        case TEXT_STATE_CLOSING:
            switch (thisx->textId) {
                case 0x3008:
                    SET_INFTABLE(INFTABLE_E0);
                    talkState = NPC_TALK_STATE_IDLE;
                    break;
                case 0x300B:
                    SET_INFTABLE(INFTABLE_EB);
                    talkState = NPC_TALK_STATE_IDLE;
                    break;
                case 0x3014:
                    SET_INFTABLE(INFTABLE_F0);
                    talkState = NPC_TALK_STATE_IDLE;
                    break;
                case 0x3016:
                    SET_INFTABLE(INFTABLE_F4);
                    talkState = NPC_TALK_STATE_IDLE;
                    break;
                case 0x3018:
                    SET_INFTABLE(INFTABLE_F8);
                    talkState = NPC_TALK_STATE_IDLE;
                    break;
                case 0x3036:
                    Actor_OfferGetItem(thisx, play, GI_TUNIC_GORON, xzRange, yRange);
                    SET_INFTABLE(INFTABLE_10D); // Goron exclusive flag
                    talkState = NPC_TALK_STATE_ACTION;
                    break;
                case 0x3037:
                    SET_INFTABLE(INFTABLE_10E);
                    talkState = NPC_TALK_STATE_IDLE;
                    break;
                case 0x3041:
                    SET_INFTABLE(INFTABLE_10F);
                    talkState = NPC_TALK_STATE_IDLE;
                    break;
                case 0x3059:
                    talkState = NPC_TALK_STATE_ACTION;
                    break;
                case 0x3052:
                case 0x3054:
                case 0x3055:
                case 0x305A:
                    talkState = NPC_TALK_STATE_ACTION;
                    break;
                case 0x305E:
                    talkState = NPC_TALK_STATE_ACTION;
                    break;
                default:
                    talkState = NPC_TALK_STATE_IDLE;
                    break;
            }
            break;
        case TEXT_STATE_CHOICE:
            if (Message_ShouldAdvance(play)) {
                switch (thisx->textId) {
                    case 0x300A:
                        if (play->msgCtx.choiceIndex == 0) {
                            if (CUR_UPG_VALUE(UPG_STRENGTH) != 0 || GET_INFTABLE(INFTABLE_EB)) {
                                thisx->textId = 0x300B;
                            } else {
                                thisx->textId = 0x300C;
                            }
                        } else {
                            thisx->textId = 0x300D;
                        }
                        Message_ContinueTextbox(play, thisx->textId);
                        talkState = NPC_TALK_STATE_TALKING;
                        break;
                    case 0x3034:
                        if (play->msgCtx.choiceIndex == 0) {
                            if (GET_INFTABLE(INFTABLE_10B)) {
                                thisx->textId = 0x3033;
                            } else {
                                thisx->textId = 0x3035;
                            }
                        } else if (GET_INFTABLE(INFTABLE_10B)) {
                            thisx->textId = 0x3036;
                        } else {
                            thisx->textId = 0x3033;
                        }
                        Message_ContinueTextbox(play, thisx->textId);
                        talkState = NPC_TALK_STATE_TALKING;
                        break;
                    case 0x3054:
                    case 0x3055:
                        if (play->msgCtx.choiceIndex == 0) {
                            talkState = NPC_TALK_STATE_ACTION;
                        } else {
                            thisx->textId = 0x3056;
                            Message_ContinueTextbox(play, thisx->textId);
                            talkState = NPC_TALK_STATE_TALKING;
                        }
                        SET_INFTABLE(INFTABLE_B4);
                        break;
                }
            }
            break;
        case TEXT_STATE_EVENT:
            if (Message_ShouldAdvance(play)) {
                switch (thisx->textId) {
                    case 0x3035:
                        SET_INFTABLE(INFTABLE_10B);
                        FALLTHROUGH;
                    case 0x3032:
                    case 0x3033:
                        thisx->textId = 0x3034;
                        Message_ContinueTextbox(play, thisx->textId);
                        talkState = NPC_TALK_STATE_TALKING;
                        break;
                    default:
                        talkState = NPC_TALK_STATE_ACTION;
                        break;
                }
            }
            break;
        case TEXT_STATE_DONE:
            if (Message_ShouldAdvance(play)) {
                talkState = NPC_TALK_STATE_ITEM_GIVEN;
            }
            break;
        case TEXT_STATE_NONE:
        case TEXT_STATE_DONE_HAS_NEXT:
        case TEXT_STATE_DONE_FADING:
        case TEXT_STATE_SONG_DEMO_DONE:
        case TEXT_STATE_9:
            break;
    }
    return talkState;
}

s32 Goron_UpdateTalking(PlayState* play, Actor* thisx, s16* talkState, f32 interactRange, NpcGetTextIdFunc getTextId,
                       NpcUpdateTalkStateFunc updateTalkState) {
    if (*talkState != NPC_TALK_STATE_IDLE) {
        *talkState = updateTalkState(play, thisx);
        return false;
    } else if (Actor_TalkOfferAccepted(thisx, play)) {
        *talkState = NPC_TALK_STATE_TALKING;
        return true;
    } else if (!Actor_OfferTalk(thisx, play, interactRange)) {
        return false;
    } else {
        thisx->textId = getTextId(play, thisx);
        return false;
    }
}

void Goron_ChangeAnim(Goron* this, s32 index) {
    Animation_Change(&this->skelAnime, sAnimationInfo[index].animation,
                     sAnimationInfo[index].playSpeed *
                         (PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) == 0x90 ? 0.5f : 1.0f),
                     0.0f, Animation_GetLastFrame(sAnimationInfo[index].animation), sAnimationInfo[index].mode,
                     sAnimationInfo[index].morphFrames);
}

s32 Goron_IsActorSpawned(Goron* this, PlayState* play) {
    if (((this->actor.params) & 0xF0) == 0x90) {
        return true;
    } else if (play->sceneId == SCENE_FIRE_TEMPLE && !Flags_GetSwitch(play, PARAMS_GET_NOMASK(this->actor.params, 8)) &&
               LINK_IS_ADULT && PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) == 0x10) {
        return true;
    } else if (play->sceneId == SCENE_GORON_CITY && LINK_IS_ADULT &&
               PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) == 0x00) {
        return true;
    } else if (play->sceneId == SCENE_DEATH_MOUNTAIN_TRAIL && LINK_IS_CHILD &&
               (PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) == 0x20 ||
                PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) == 0x30 ||
                PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) == 0x40)) {
        return true;
    } else if (play->sceneId == SCENE_GORON_CITY && LINK_IS_CHILD &&
               (PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) == 0x50 ||
                PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) == 0x60 ||
                PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) == 0x70)) {
        return true;
    } else {
        return false;
    }
}

f32 Goron_GetPlayerTrackingYOffset(Goron* this) {
    switch (PARAMS_GET_NOSHIFT(this->actor.params, 4, 4)) {
        case 0x00:
            return 10.0f;
        case 0x20:
        case 0x30:
        case 0x50:
        case 0x60:
        case 0x70:
            return 20.0f;
        case 0x40:
            return 60.0f;
        default:
            return 20.0f;
    }
}

void func_80A3F060(Goron* this, PlayState* play) {
    Player* player = GET_PLAYER(play);
    s16 trackingMode;

    if (this->actionFunc != Goron_BiggoronActionFunc && this->actionFunc != Goron_FireGenericActionFunc &&
        this->actionFunc != func_80A40B1C) {
        trackingMode = NPC_TRACKING_NONE;
    }

    this->interactInfo.trackPos = player->actor.world.pos;
    this->interactInfo.yOffset = Goron_GetPlayerTrackingYOffset(this);
    Npc_TrackPoint(&this->actor, &this->interactInfo, 4, trackingMode);
}

void func_80A3F0E4(Goron* this) {
    if (DECR(this->unk_214) == 0) {
        this->unk_216++;
        if (this->unk_216 >= 3) {
            this->unk_214 = Rand_S16Offset(30, 30);
            this->unk_216 = 0;
        }
    }
}

s32 Goron_IsCameraModified(Goron* this, PlayState* play) {
    f32 xyzDistSq;
    s16 yawDiff = this->actor.yawTowardsPlayer - this->actor.shape.rot.y;
    Camera* mainCam = play->cameraPtrs[CAM_ID_MAIN];

    if (fabsf(yawDiff) > 10920.0f) {
        return 0;
    }

    xyzDistSq = (this->actor.scale.x / 0.01f) * SQ(100.0f);
    if (PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) == 0x90) {
        Camera_RequestSetting(mainCam, CAM_SET_DIRECTED_YAW);
        xyzDistSq *= 4.8f;
    }

    if (fabsf(this->actor.xyzDistToPlayerSq) > xyzDistSq) {
        if (mainCam->setting == CAM_SET_DIRECTED_YAW) {
            Camera_RequestSetting(mainCam, CAM_SET_NORMAL0);
        }
        return 0;
    } else {
        return 1;
    }
}

void Goron_ReverseAnimation(Goron* this) {
    f32 startFrame = this->skelAnime.startFrame;

    this->skelAnime.startFrame = this->skelAnime.endFrame;
    this->skelAnime.endFrame = startFrame;
}

void Goron_UpdateShadow(Goron* this) {
    s16 shadowAlpha;
    f32 currentFrame = this->skelAnime.curFrame;
    s16 shadowAlphaTarget = (this->skelAnime.animation == &gGoronAnim_004930 && currentFrame > 32.0f) ||
                                    this->skelAnime.animation != &gGoronAnim_004930
                                ? 255
                                : 0;

    shadowAlpha = this->actor.shape.shadowAlpha;
    Math_SmoothStepToS(&shadowAlpha, shadowAlphaTarget, 10, 60, 1);
    this->actor.shape.shadowAlpha = shadowAlpha;
}

s32 Goron_FollowPath(Goron* this, PlayState* play) {
    Path* path;
    Vec3s* pointPos;
    f32 xDist;
    f32 zDist;

    if (PARAMS_GET_U(this->actor.params, 0, 4) == 15) {
        return false;
    }

    path = &play->pathList[PARAMS_GET_U(this->actor.params, 0, 4)];
    pointPos = SEGMENTED_TO_VIRTUAL(path->points);
    pointPos += this->unk_218;
    xDist = pointPos->x - this->actor.world.pos.x;
    zDist = pointPos->z - this->actor.world.pos.z;
    Math_SmoothStepToS(&this->actor.world.rot.y, RAD_TO_BINANG(Math_FAtan2F(xDist, zDist)), 10, 1000, 1);

    if ((SQ(xDist) + SQ(zDist)) < 600.0f) {
        this->unk_218++;
        if (this->unk_218 >= path->count) {
            this->unk_218 = 0;
        }

        if (PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) != 0x00) {
            return true;
        } else if (Flags_GetSwitch(play, PARAMS_GET_NOMASK(this->actor.params, 8))) {
            return true;
        } else if (this->unk_218 >= this->actor.shape.rot.z) {
            this->unk_218 = 0;
        }

        return true;
    }

    return false;
}

s32 Goron_SetMovedPos(Goron* this, PlayState* play) {
    Path* path;
    Vec3s* pointPos;

    if (PARAMS_GET_U(this->actor.params, 0, 4) == 0xF) {
        return false;
    } else {
        path = &play->pathList[PARAMS_GET_U(this->actor.params, 0, 4)];
        pointPos = SEGMENTED_TO_VIRTUAL(path->points);
        pointPos += (path->count - 1);
        this->actor.world.pos.x = pointPos->x;
        this->actor.world.pos.y = pointPos->y;
        this->actor.world.pos.z = pointPos->z;
        this->actor.home.pos = this->actor.world.pos;
        return true;
    }
}

s32 Goron_SpawnDust(Goron* this, u8 initialTimer, f32 scale, f32 scaleStep, s32 numDustEffects, f32 radius, f32 xzAccel) {
    Vec3f pos = { 0.0f, 0.0f, 0.0f };
    Vec3f velocity = { 0.0f, 0.0f, 0.0f };
    Vec3f accel = { 0.0f, 0.3f, 0.0f };
    s16 angle;
    s32 i;

    pos = this->actor.world.pos; // Overwrites pos
    pos.y = this->actor.floorHeight;
    angle = (Rand_ZeroOne() - 0.5f) * 0x10000;
    i = numDustEffects;
    while (i >= 0) {
        accel.x = (Rand_ZeroOne() - 0.5f) * xzAccel;
        accel.z = (Rand_ZeroOne() - 0.5f) * xzAccel;
        pos.x = (Math_SinS(angle) * radius) + this->actor.world.pos.x;
        pos.z = (Math_CosS(angle) * radius) + this->actor.world.pos.z;
        Goron_SpawnEffectDust(this, &pos, &velocity, &accel, initialTimer, scale, scaleStep);
        angle += (s16)(0x10000 / numDustEffects);
        i--;
    }
    return 0;
}

s32 Goron_IsRollingOnGround(Goron* this, s16 unkArg1, f32 unkArg2) {
    if (!(this->actor.bgCheckFlags & BGCHECKFLAG_GROUND) || this->actor.velocity.y > 0.0f) {
        return false;
    } else if (this->interactInfo.talkState != NPC_TALK_STATE_IDLE) {
        return true;
    } else if (DECR(this->unk_21C)) {
        if (this->unk_21C & 1) {
            this->actor.world.pos.y += 1.5f;
        } else {
            this->actor.world.pos.y -= 1.5f;
        }
        return true;
    } else {
        this->unk_21A--;
        if (this->unk_21A <= 0) {
            if (this->unk_21A == 0) {
                this->unk_21C = Rand_S16Offset(60, 30);
                this->unk_21A = 0;
                this->actor.velocity.y = 0.0f;
                return true;
            }
            this->unk_21A = unkArg1;
        }
        this->actor.velocity.y = ((f32)this->unk_21A / (f32)unkArg1) * unkArg2;
        return true;
    }
}

void func_80A3F908(Goron* this, PlayState* play) {
    Player* player = GET_PLAYER(play);
    f32 interactRange;
    s32 dialogStarted;

    if (this->actionFunc == Goron_BiggoronActionFunc || this->actionFunc == Goron_GoronLinkRolling ||
        this->actionFunc == Goron_FireGenericActionFunc || this->actionFunc == Goron_Eyedrops ||
        this->actionFunc == func_80A40DCC || this->actionFunc == Goron_GetItem || this->actionFunc == func_80A40C78 ||
        this->actionFunc == func_80A40B1C) {

        interactRange = (this->collider.dim.radius + 30.0f);
        interactRange *= (this->actor.scale.x / 0.01f);
        if (PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) == 0x90) {
            interactRange *= 4.8f;
        }

        if (PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) == 0x90) {
            dialogStarted = Goron_UpdateTalking(play, &this->actor, &this->interactInfo.talkState, interactRange,
                                               Goron_GetTextID, Goron_UpdateTalkState);
        } else {
            dialogStarted = Npc_UpdateTalking(play, &this->actor, &this->interactInfo.talkState, interactRange,
                                              Goron_GetTextID, Goron_UpdateTalkState);
        }

        if ((PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) == 0x90) && (dialogStarted == true)) {
            if (INV_CONTENT(ITEM_TRADE_ADULT) == ITEM_BROKEN_GORONS_SWORD) {
                if (Actor_GetPlayerExchangeItemId(play) == EXCH_ITEM_BROKEN_GORONS_SWORD) {
                    if (GET_INFTABLE(INFTABLE_B4)) {
                        this->actor.textId = 0x3055;
                    } else {
                        this->actor.textId = 0x3054;
                    }
                } else {
                    this->actor.textId = 0x3053;
                }
                player->actor.textId = this->actor.textId;
            }

            if (INV_CONTENT(ITEM_TRADE_ADULT) == ITEM_EYE_DROPS) {
                if (Actor_GetPlayerExchangeItemId(play) == EXCH_ITEM_EYE_DROPS) {
                    this->actor.textId = 0x3059;
                } else {
                    this->actor.textId = 0x3058;
                }
                player->actor.textId = this->actor.textId;
            }
        }
    }
}

void Goron_Init(Actor* thisx, PlayState* play) {
    Goron* this = (Goron*)thisx;
    STACK_PAD(s32);
    UNUSED Vec3f D_80A41B9C = { 0.0f, 0.0f, 0.0f };
    UNUSED Vec3f D_80A41BA8 = { 0.0f, 0.0f, 0.0f };

    ActorShape_Init(&this->actor.shape, 0.0f, ActorShadow_DrawCircle, 30.0f);
    SkelAnime_InitFlex(play, &this->skelAnime, &gGoronSkel, NULL, NULL, NULL, 0);
    Collider_InitCylinder(play, &this->collider);
    Collider_SetCylinder(play, &this->collider, &this->actor, &sCylinderInit);
    CollisionCheck_SetInfo2(&this->actor.colChkInfo, DamageTable_Get(0x16), &sColChkInfoInit);

    if (!Goron_IsActorSpawned(this, play)) {
        Actor_Kill(&this->actor);
        return;
    }

    if (PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) && (PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) != 0x90)) {
        this->actor.flags &= ~ACTOR_FLAG_UPDATE_CULLING_DISABLED;
        this->actor.flags &= ~ACTOR_FLAG_DRAW_CULLING_DISABLED;
    }

    Goron_ChangeAnim(this, ENGO_ANIM_0);
    this->actor.attentionRangeType = ATTENTION_RANGE_6;
    this->interactInfo.talkState = NPC_TALK_STATE_IDLE;
    this->actor.gravity = -1.0f;

    switch (PARAMS_GET_NOSHIFT(this->actor.params, 4, 4)) {
        case 0x00:
            Actor_SetScale(&this->actor, 0.008f);
            if (CHECK_OWNED_EQUIP(EQUIP_TYPE_TUNIC, EQUIP_INV_TUNIC_GORON)) {
                Goron_SetMovedPos(this, play);
                Goron_SetupAction(this, Goron_CurledUp);
            } else {
                this->actor.shape.yOffset = 1400.0f;
                this->actor.speed = 3.0f;
                Goron_SetupAction(this, Goron_GoronLinkRolling);
            }
            break;
        case 0x10:
            this->skelAnime.curFrame = Animation_GetLastFrame(&gGoronAnim_004930);
            Actor_SetScale(&this->actor, 0.01f);
            Goron_SetupAction(this, Goron_FireGenericActionFunc);
            break;
        case 0x40:
            if (GET_INFTABLE(INFTABLE_EB)) {
                Goron_SetMovedPos(this, play);
            }
            Actor_SetScale(&this->actor, 0.015f);
            Goron_SetupAction(this, Goron_CurledUp);
            break;
        case 0x30:
            this->actor.shape.yOffset = 1400.0f;
            Actor_SetScale(&this->actor, 0.01f);
            Goron_SetupAction(this, func_80A3FEB4);
            break;
        case 0x90:
            this->actor.attentionRangeType = ATTENTION_RANGE_5;
            Actor_SetScale(&this->actor, 0.16f);
            Goron_SetupAction(this, Goron_CurledUp);
            break;
        case 0x20:
        case 0x50:
        case 0x60:
        case 0x70:
            Actor_SetScale(&this->actor, 0.01f);
            Goron_SetupAction(this, Goron_CurledUp);
            break;
        default:
            Actor_Kill(&this->actor);
    }
}

void Goron_Destroy(Actor* thisx, PlayState* play) {
    Goron* this = (Goron*)thisx;

    SkelAnime_Free(&this->skelAnime, play);
    Collider_DestroyCylinder(play, &this->collider);
}

void func_80A3FEB4(Goron* this, PlayState* play) {
    if (!(this->actor.xyzDistToPlayerSq > SQ(1200.0f))) {
        Goron_SetupAction(this, Goron_StopRolling);
    }
}

void Goron_StopRolling(Goron* this, PlayState* play) {
    EnBom* bomb;

    if (DECR(this->unk_20E) == 0) {
        if (this->collider.base.ocFlags2 & OC2_HIT_PLAYER) {
            this->collider.base.ocFlags2 &= ~OC2_HIT_PLAYER;
            play->damagePlayer(play, -4);
            Actor_SetPlayerKnockbackLargeNoDamage(play, &this->actor, 4.0f, this->actor.yawTowardsPlayer, 6.0f);
            this->unk_20E = 0x10;
        }
    }

    this->actor.speed = 3.0f;
    if ((Goron_FollowPath(this, play) == true) && (this->unk_218 == 0)) {
        bomb = (EnBom*)Actor_Spawn(&play->actorCtx, play, ACTOR_EN_BOM, this->actor.world.pos.x,
                                   this->actor.world.pos.y, this->actor.world.pos.z, 0, 0, 0, 0);
        if (bomb != NULL) {
            bomb->timer = 0;
        }

        this->actor.speed = 0.0f;
        Goron_SetupAction(this, func_80A4008C);
    }

    this->actor.shape.rot = this->actor.world.rot;

    if (Goron_IsRollingOnGround(this, 3, 6.0f)) {
        Goron_SpawnDust(this, 12, 0.16f, 0.1f, 1, 10.0f, 20.0f);
    }
}

void func_80A4008C(Goron* this, PlayState* play) {
    if (Goron_IsRollingOnGround(this, 3, 6.0f)) {
        if (this->unk_21A == 0) {
            this->actor.shape.yOffset = 0.0f;
            Goron_SetupAction(this, Goron_CurledUp);
        } else {
            Goron_SpawnDust(this, 12, 0.16f, 0.1f, 1, 10.0f, 20.0f);
        }
    }
}

void Goron_GoronLinkRolling(Goron* this, PlayState* play) {
    if ((Goron_FollowPath(this, play) == true) && Flags_GetSwitch(play, PARAMS_GET_NOMASK(this->actor.params, 8)) &&
        (this->unk_218 == 0)) {
        this->actor.speed = 0.0f;
        Goron_SetupAction(this, func_80A4008C);
        SET_INFTABLE(INFTABLE_109);
    }

    this->actor.shape.rot = this->actor.world.rot;

    if (Goron_IsRollingOnGround(this, 3, 6.0f)) {
        Goron_SpawnDust(this, 12, 0.18f, 0.2f, 2, 13.0f, 20.0f);
    }
}

void Goron_FireGenericActionFunc(Goron* this, PlayState* play) {
}

void Goron_CurledUp(Goron* this, PlayState* play) {
    if ((DECR(this->unk_210) == 0) && Goron_IsCameraModified(this, play)) {
        SFX_PLAY_AT_POS(&this->actor.projectedPos, NA_SE_EN_GOLON_WAKE_UP);

        this->skelAnime.playSpeed = 0.1f;
        this->skelAnime.playSpeed *= PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) == 0x90 ? 0.5f : 1.0f;

        Goron_SetupAction(this, Goron_WakeUp);
        if (PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) == 0x90) {
            OnePointCutscene_Init(play, 4200, -99, &this->actor, CAM_ID_MAIN);
        }
    }
}

void Goron_WakeUp(Goron* this, PlayState* play) {
    f32 frame;

    if (this->skelAnime.playSpeed != 0.0f) {
        Math_SmoothStepToF(&this->skelAnime.playSpeed,
                           (PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) == 0x90 ? 0.5f : 1.0f) * 0.5f, 0.1f, 1000.0f,
                           0.1f);
        frame = this->skelAnime.curFrame;
        frame += this->skelAnime.playSpeed;

        if (frame <= 12.0f) {
            return;
        } else {
            this->skelAnime.curFrame = 12.0f;
            this->skelAnime.playSpeed = 0.0f;
            if (PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) != 0x90) {
                this->unk_212 = 30;
                return;
            }
        }
    }

    if (DECR(this->unk_212) == 0) {
        SFX_PLAY_AT_POS(&this->actor.projectedPos, NA_SE_EN_GOLON_SIT_DOWN);
        Goron_SetupAction(this, func_80A405CC);
    } else if (!Goron_IsCameraModified(this, play)) {
        Goron_ReverseAnimation(this);
        this->skelAnime.playSpeed = 0.0f;
        Goron_SetupAction(this, func_80A40494);
    }
}

void func_80A40494(Goron* this, PlayState* play) {
    f32 frame;

    Math_SmoothStepToF(&this->skelAnime.playSpeed,
                       (PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) == 0x90 ? 0.5f : 1.0f) * -0.5f, 0.1f, 1000.0f,
                       0.1f);
    frame = this->skelAnime.curFrame;
    frame += this->skelAnime.playSpeed;

    if (!(frame >= 0.0f)) {
        SFX_PLAY_AT_POS(&this->actor.projectedPos, NA_SE_EN_DODO_M_GND);
        Goron_SpawnDust(this, 10, 0.4f, 0.1f, 16, 26.0f, 2.0f);
        Goron_ReverseAnimation(this);
        this->skelAnime.playSpeed = 0.0f;
        this->skelAnime.curFrame = 0.0f;
        this->unk_210 = Rand_S16Offset(30, 30);
        Goron_SetupAction(this, Goron_CurledUp);
    }
}

void func_80A405CC(Goron* this, PlayState* play) {
    f32 lastFrame;
    f32 frame;

    lastFrame = Animation_GetLastFrame(&gGoronAnim_004930);
    Math_SmoothStepToF(&this->skelAnime.playSpeed, PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) == 0x90 ? 0.5f : 1.0f,
                       0.1f, 1000.0f, 0.1f);

    frame = this->skelAnime.curFrame;
    frame += this->skelAnime.playSpeed;

    if (!(frame < lastFrame)) {
        this->skelAnime.curFrame = lastFrame;
        this->skelAnime.playSpeed = 0.0f;
        this->unk_212 = Rand_S16Offset(30, 30);
        if ((PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) == 0x40) && !GET_INFTABLE(INFTABLE_EB)) {
            Goron_SetupAction(this, func_80A40B1C);
        } else {
            Goron_SetupAction(this, Goron_BiggoronActionFunc);
        }
    }
}

void Goron_BiggoronActionFunc(Goron* this, PlayState* play) {
    if ((PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) == 0x90) &&
        (this->interactInfo.talkState == NPC_TALK_STATE_ACTION)) {
        if (gSaveContext.save.info.playerData.bgsFlag) {
            this->interactInfo.talkState = NPC_TALK_STATE_IDLE;
        } else {
            if (INV_CONTENT(ITEM_TRADE_ADULT) == ITEM_EYE_DROPS) {
                Goron_ChangeAnim(this, ENGO_ANIM_2);
                this->unk_21E = 100;
                this->interactInfo.talkState = NPC_TALK_STATE_IDLE;
                Goron_SetupAction(this, Goron_Eyedrops);
                play->msgCtx.msgMode = MSGMODE_PAUSED;
                gSaveContext.subTimerState = SUBTIMER_STATE_OFF;
                OnePointCutscene_Init(play, 4190, -99, &this->actor, CAM_ID_MAIN);
            } else {
                this->interactInfo.talkState = NPC_TALK_STATE_IDLE;
                Goron_SetupAction(this, Goron_GetItem);
                Message_CloseTextbox(play);
                Goron_GetItem(this, play);
            }
        }
    } else if ((PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) == 0) &&
               (this->interactInfo.talkState == NPC_TALK_STATE_ACTION)) {
        Goron_SetupAction(this, Goron_GetItem);
        play->msgCtx.stateTimer = 4;
        play->msgCtx.msgMode = MSGMODE_TEXT_CLOSING;
    } else {
        if ((DECR(this->unk_212) == 0) && !Goron_IsCameraModified(this, play)) {
            Goron_ReverseAnimation(this);
            this->skelAnime.playSpeed = -0.1f;
            this->skelAnime.playSpeed *= PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) == 0x90 ? 0.5f : 1.0f;
            Goron_SetupAction(this, func_80A408D8);
        }
    }
}

void func_80A408D8(Goron* this, PlayState* play) {
    f32 frame;

    if (this->skelAnime.playSpeed != 0.0f) {
        Math_SmoothStepToF(&this->skelAnime.playSpeed,
                           (PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) == 0x90 ? 0.5f : 1.0f) * -1.0f, 0.1f, 1000.0f,
                           0.1f);
        frame = this->skelAnime.curFrame;
        frame += this->skelAnime.playSpeed;
        if (frame >= 12.0f) {
            return;
        } else {
            this->skelAnime.curFrame = 12.0f;
            this->skelAnime.playSpeed = 0.0f;
            if (PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) != 0x90) {
                this->unk_212 = 30;
                return;
            }
        }
    }

    if (DECR(this->unk_212) == 0) {
        Goron_SetupAction(this, func_80A40494);
    } else if (Goron_IsCameraModified(this, play)) {
        Goron_ReverseAnimation(this);
        SFX_PLAY_AT_POS(&this->actor.projectedPos, NA_SE_EN_GOLON_SIT_DOWN);
        this->skelAnime.playSpeed = 0.0f;
        Goron_SetupAction(this, func_80A405CC);
    }
}

void func_80A40A54(Goron* this, PlayState* play) {
    f32 float1 = ((f32)0x8000 / Animation_GetLastFrame(&gGoronAnim_010590));
    f32 float2 = this->skelAnime.curFrame * float1;

    this->actor.speed = Math_SinS((s16)float2);
    if (Goron_FollowPath(this, play) && this->unk_218 == 0) {
        Goron_ChangeAnim(this, ENGO_ANIM_1);
        this->skelAnime.curFrame = Animation_GetLastFrame(&gGoronAnim_004930);
        this->actor.speed = 0.0f;
        Goron_SetupAction(this, Goron_BiggoronActionFunc);
    }
}

void func_80A40B1C(Goron* this, PlayState* play) {
    if (GET_INFTABLE(INFTABLE_EB)) {
        Goron_ChangeAnim(this, ENGO_ANIM_3);
        Goron_SetupAction(this, func_80A40A54);
    } else {
        Goron_BiggoronActionFunc(this, play);
    }
}

void Goron_GetItem(Goron* this, PlayState* play) {
    f32 xzDist;
    f32 yDist;
    s32 getItemId;

    if (Actor_HasParent(&this->actor, play)) {
        this->interactInfo.talkState = NPC_TALK_STATE_ACTION;
        this->actor.parent = NULL;
        Goron_SetupAction(this, func_80A40C78);
    } else {
        this->unk_20C = 0;
        if (PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) == 0x90) {
            if (INV_CONTENT(ITEM_TRADE_ADULT) == ITEM_CLAIM_CHECK) {
                getItemId = GI_SWORD_BIGGORON;
                this->unk_20C = 1;
            }
            if (INV_CONTENT(ITEM_TRADE_ADULT) == ITEM_EYE_DROPS) {
                getItemId = GI_CLAIM_CHECK;
            }
            if (INV_CONTENT(ITEM_TRADE_ADULT) == ITEM_BROKEN_GORONS_SWORD) {
                getItemId = GI_PRESCRIPTION;
            }
        }

        if (PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) == 0) {
            getItemId = GI_TUNIC_GORON;
        }

        yDist = fabsf(this->actor.yDistToPlayer) + 1.0f;
        xzDist = this->actor.xzDistToPlayer + 1.0f;
        Actor_OfferGetItem(&this->actor, play, getItemId, xzDist, yDist);
    }
}

void func_80A40C78(Goron* this, PlayState* play) {
    if (this->interactInfo.talkState == NPC_TALK_STATE_ITEM_GIVEN) {
        Goron_SetupAction(this, Goron_BiggoronActionFunc);
        if (PARAMS_GET_NOSHIFT(this->actor.params, 4, 4) != 0x90) {
            this->interactInfo.talkState = NPC_TALK_STATE_IDLE;
        } else if (this->unk_20C) {
            this->interactInfo.talkState = NPC_TALK_STATE_IDLE;
            gSaveContext.save.info.playerData.bgsFlag = true;
        } else if (INV_CONTENT(ITEM_TRADE_ADULT) == ITEM_PRESCRIPTION) {
            this->actor.textId = 0x3058;
            Message_ContinueTextbox(play, this->actor.textId);
            this->interactInfo.talkState = NPC_TALK_STATE_TALKING;
        } else if (INV_CONTENT(ITEM_TRADE_ADULT) == ITEM_CLAIM_CHECK) {
            this->actor.textId = 0x305C;
            Message_ContinueTextbox(play, this->actor.textId);
            this->interactInfo.talkState = NPC_TALK_STATE_TALKING;
            Environment_ClearBgsDayCount();
        }
    }
}

void Goron_Eyedrops(Goron* this, PlayState* play) {
    if (DECR(this->unk_21E) == 0) {
        this->actor.textId = 0x305A;
        Message_ContinueTextbox(play, this->actor.textId);
        this->interactInfo.talkState = NPC_TALK_STATE_TALKING;
        Goron_SetupAction(this, func_80A40DCC);
    }
}

void func_80A40DCC(Goron* this, PlayState* play) {
    if (this->interactInfo.talkState == NPC_TALK_STATE_ACTION) {
        Goron_ChangeAnim(this, ENGO_ANIM_1);
        this->skelAnime.curFrame = Animation_GetLastFrame(&gGoronAnim_004930);
        Message_CloseTextbox(play);
        Goron_SetupAction(this, Goron_GetItem);
        Goron_GetItem(this, play);
    }
}

void Goron_Update(Actor* thisx, PlayState* play) {
    STACK_PAD(s32);
    Goron* this = (Goron*)thisx;

    Collider_UpdateCylinder(&this->actor, &this->collider);
    CollisionCheck_SetOC(play, &play->colChkCtx, &this->collider.base);
    SkelAnime_Update(&this->skelAnime);

    if (this->actionFunc == Goron_BiggoronActionFunc || this->actionFunc == Goron_FireGenericActionFunc ||
        this->actionFunc == func_80A40B1C) {
        Actor_UpdateFidgetTables(play, this->fidgetTableY, this->fidgetTableZ, 18);
    }

    Goron_UpdateShadow(this);

    if (this->interactInfo.talkState == NPC_TALK_STATE_IDLE) {
        Actor_MoveXZGravity(&this->actor);
    }

    Actor_UpdateBgCheckInfo(play, &this->actor, 0.0f, 0.0f, 0.0f, UPDBGCHECKINFO_FLAG_2);
    func_80A3F0E4(this);
    func_80A3F908(this, play);
    this->actionFunc(this, play);
    func_80A3F060(this, play);
}

void Goron_DrawCurledUp(Goron* this, PlayState* play) {
    Vec3f focusPosOffset = { 0.0f, 0.0f, 0.0f };

    OPEN_DISPS(play->state.gfxCtx, "../z_en_go.c", 2320);

    Matrix_Push();
    Gfx_SetupDL_25Opa(play->state.gfxCtx);

    MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx, "../z_en_go.c", 2326);

    gSPDisplayList(POLY_OPA_DISP++, gGoronDL_00BD80);

    Matrix_MultVec3f(&focusPosOffset, &this->actor.focus.pos);
    Matrix_Pop();

    CLOSE_DISPS(play->state.gfxCtx, "../z_en_go.c", 2341);
}

void Goron_DrawRolling(Goron* this, PlayState* play) {
    Vec3f focusPosOffset = { 0.0f, 0.0f, 0.0f };

    OPEN_DISPS(play->state.gfxCtx, "../z_en_go.c", 2355);

    Matrix_Push();
    Gfx_SetupDL_25Opa(play->state.gfxCtx);
    Matrix_RotateZYX((s16)(play->state.frames * ((s16)this->actor.speed * 1400)), 0, this->actor.shape.rot.z,
                     MTXMODE_APPLY);
    MATRIX_FINALIZE_AND_LOAD(POLY_OPA_DISP++, play->state.gfxCtx, "../z_en_go.c", 2368);
    gSPDisplayList(POLY_OPA_DISP++, gGoronDL_00C140);
    Matrix_MultVec3f(&focusPosOffset, &this->actor.focus.pos);
    Matrix_Pop();

    CLOSE_DISPS(play->state.gfxCtx, "../z_en_go.c", 2383);
}

s32 Goron_OverrideLimbDraw(PlayState* play, s32 limb, Gfx** dList, Vec3f* pos, Vec3s* rot, void* thisx) {
    Goron* this = (Goron*)thisx;
    Vec3s limbRot;

    if (limb == 17) {
        Matrix_Translate(2800.0f, 0.0f, 0.0f, MTXMODE_APPLY);
        limbRot = this->interactInfo.headRot;
        Matrix_RotateX(BINANG_TO_RAD_ALT(limbRot.y), MTXMODE_APPLY);
        Matrix_RotateZ(BINANG_TO_RAD_ALT(limbRot.x), MTXMODE_APPLY);
        Matrix_Translate(-2800.0f, 0.0f, 0.0f, MTXMODE_APPLY);
    }

    if (limb == 10) {
        limbRot = this->interactInfo.torsoRot;
        Matrix_RotateY(BINANG_TO_RAD_ALT(limbRot.y), MTXMODE_APPLY);
        Matrix_RotateX(BINANG_TO_RAD_ALT(limbRot.x), MTXMODE_APPLY);
    }

    if ((limb == 10) || (limb == 11) || (limb == 14)) {
        rot->y += Math_SinS(this->fidgetTableY[limb]) * FIDGET_AMPLITUDE;
        rot->z += Math_CosS(this->fidgetTableZ[limb]) * FIDGET_AMPLITUDE;
    }

    return 0;
}

void Goron_PostLimbDraw(PlayState* play, s32 limbIndex, Gfx** dList, Vec3s* rot, void* thisx) {
    Goron* this = (Goron*)thisx;
    Vec3f headFocusOffset = { 600.0f, 0.0f, 0.0f };

    if (limbIndex == 17) {
        Matrix_MultVec3f(&headFocusOffset, &this->actor.focus.pos);
    }
}

void Goron_Draw(Actor* thisx, PlayState* play) {
    Goron* this = (Goron*)thisx;

    OPEN_DISPS(play->state.gfxCtx, "../z_en_go.c", 2479);

    Goron_UpdateEffects(this);
    Matrix_Push();
    Goron_DrawEffects(this, play);
    Matrix_Pop();

    if (this->actionFunc == Goron_CurledUp) {
        Goron_DrawCurledUp(this, play);
        return; // needed for match?
    } else if (this->actionFunc == Goron_GoronLinkRolling || this->actionFunc == func_80A3FEB4 ||
               this->actionFunc == Goron_StopRolling || this->actionFunc == func_80A3FEB4) {
        Goron_DrawRolling(this, play);
        return; // needed for match?
    } else {
        Gfx_SetupDL_37Opa(play->state.gfxCtx);

        gSPSegment(POLY_OPA_DISP++, 0x08, SEGMENTED_TO_VIRTUAL(gGoronCsEyeOpenTex));
        gSPSegment(POLY_OPA_DISP++, 0x09, SEGMENTED_TO_VIRTUAL(gGoronCsMouthNeutralTex));

        SkelAnime_DrawFlexOpa(play, this->skelAnime.skeleton, this->skelAnime.jointTable, this->skelAnime.dListCount,
                              Goron_OverrideLimbDraw, Goron_PostLimbDraw, &this->actor);
        CLOSE_DISPS(play->state.gfxCtx, "../z_en_go.c", 2525);
        Goron_DrawEffects(this, play);
    }
}

void Goron_SpawnEffectDust(Goron* this, Vec3f* pos, Vec3f* velocity, Vec3f* accel, u8 initialTimer, f32 scale,
                          f32 scaleStep) {
    GoronEffect* dustEffect = this->effects;
    s16 i;

    for (i = 0; i < EN_GO_EFFECT_COUNT; i++, dustEffect++) {
        if (dustEffect->type != 1) {
            dustEffect->scale = scale;
            dustEffect->scaleStep = scaleStep;
            dustEffect->initialTimer = dustEffect->timer = initialTimer;
            dustEffect->type = 1;
            dustEffect->pos = *pos;
            dustEffect->accel = *accel;
            dustEffect->velocity = *velocity;
            break;
        }
    }
}

void Goron_UpdateEffects(Goron* this) {
    GoronEffect* dustEffect = this->effects;
    f32 randomNumber;
    s16 i;

    for (i = 0; i < EN_GO_EFFECT_COUNT; i++, dustEffect++) {
        if (dustEffect->type) {
            dustEffect->timer--;
            if (dustEffect->timer == 0) {
                dustEffect->type = 0;
            }

            dustEffect->accel.x = (Rand_ZeroOne() * 0.4f) - 0.2f;
            randomNumber = Rand_ZeroOne() * 0.4f;
            dustEffect->accel.z = randomNumber - 0.2f;
            dustEffect->pos.x += dustEffect->velocity.x;
            dustEffect->pos.y += dustEffect->velocity.y;
            dustEffect->pos.z += dustEffect->velocity.z;
            dustEffect->velocity.x += dustEffect->accel.x;
            dustEffect->velocity.y += dustEffect->accel.y;
            dustEffect->velocity.z += randomNumber - 0.2f;
            dustEffect->scale += dustEffect->scaleStep;
        }
    }
}

void Goron_DrawEffects(Goron* this, PlayState* play) {
    static void* dustTex[] = { gDust8Tex, gDust7Tex, gDust6Tex, gDust5Tex, gDust4Tex, gDust3Tex, gDust2Tex, gDust1Tex };
    GoronEffect* dustEffect = this->effects;
    s16 alpha;
    s16 materialFlag;
    s16 index;
    s16 i;

    OPEN_DISPS(play->state.gfxCtx, "../z_en_go.c", 2626);
    materialFlag = false;
    Gfx_SetupDL_25Xlu(play->state.gfxCtx);

    for (i = 0; i < EN_GO_EFFECT_COUNT; i++, dustEffect++) {
        if (dustEffect->type == 0) {
            continue;
        }

        if (!materialFlag) {
            POLY_XLU_DISP = Gfx_SetupDL(POLY_XLU_DISP, SETUPDL_0);
            gSPDisplayList(POLY_XLU_DISP++, gGoronDL_00FD40);
            gDPSetEnvColor(POLY_XLU_DISP++, 100, 60, 20, 0);
            materialFlag = true;
        }

        alpha = dustEffect->timer * (255.0f / dustEffect->initialTimer);
        gDPSetPrimColor(POLY_XLU_DISP++, 0, 0, 170, 130, 90, alpha);
        gDPPipeSync(POLY_XLU_DISP++);
        Matrix_Translate(dustEffect->pos.x, dustEffect->pos.y, dustEffect->pos.z, MTXMODE_NEW);
        Matrix_ReplaceRotation(&play->billboardMtxF);
        Matrix_Scale(dustEffect->scale, dustEffect->scale, 1.0f, MTXMODE_APPLY);
        MATRIX_FINALIZE_AND_LOAD(POLY_XLU_DISP++, play->state.gfxCtx, "../z_en_go.c", 2664);

        index = dustEffect->timer * (8.0f / dustEffect->initialTimer);
        gSPSegment(POLY_XLU_DISP++, 0x08, SEGMENTED_TO_VIRTUAL(dustTex[index]));
        gSPDisplayList(POLY_XLU_DISP++, gGoronDL_00FD50);
    }

    CLOSE_DISPS(play->state.gfxCtx, "../z_en_go.c", 2678);
}
