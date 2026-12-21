#include "libc64/math64.h"
#include "attributes.h"
#include "gfx.h"
#include "gfx_setupdl.h"
#include "printf.h"
#include "stack_pad.h"
#include "sys_math3d.h"
#include "sys_matrix.h"
#include "translation.h"
#include "z_lib.h"
#include "effect.h"
#include "skin_matrix.h"

#include "assets/objects/gameplay_keep/unk_eff_blure_tex.h"

void EffectBlure_AddVertex(EffectBlure* this, Vec3f* p1, Vec3f* p2) {
    EffectBlureElement* elem;
    s32 numElements;

    // Necessary to match
    if (this) {}
    if (this) {}

    if (this != NULL) {
        numElements = this->numElements;
        if (numElements >= 16) {
            PRINTF(T("ブラ─頂点追加処理:テーブルオーバー %d\n", "Blur - vertex addition processing: Table over %d\n"),
                   numElements);
            return;
        }

        elem = &this->elements[numElements];
        elem->state = 1;

        if (!(this->flags & 2)) {
            elem->p1.x = p1->x;
            elem->p1.y = p1->y;
            elem->p1.z = p1->z;
            elem->p2.x = p2->x;
            elem->p2.y = p2->y;
            elem->p2.z = p2->z;
        } else {
            Vec3f prevMidpoint;
            Vec3f newMidpoint;
            Vec3f axis;
            f32 scale;
            MtxF translateMtx;
            MtxF rotateMtx;
            MtxF translateRotateMtx;
            MtxF transformMtx;
            Vec3f transformedP2;
            Vec3f transformedP1;

            prevMidpoint.x = ((f32)(elem - 1)->p2.x + (f32)(elem - 1)->p1.x) * 0.5f;
            prevMidpoint.y = ((f32)(elem - 1)->p2.y + (f32)(elem - 1)->p1.y) * 0.5f;
            prevMidpoint.z = ((f32)(elem - 1)->p2.z + (f32)(elem - 1)->p1.z) * 0.5f;
            newMidpoint.x = (p1->x + p2->x) * 0.5f;
            newMidpoint.y = (p1->y + p2->y) * 0.5f;
            newMidpoint.z = (p1->z + p2->z) * 0.5f;

            Math_Vec3f_Diff(&newMidpoint, &prevMidpoint, &axis);
            scale = Math3D_Vec3fMagnitude(&axis);
            if (!(fabsf(scale) < 0.008f)) {
                scale = 1.0f / scale;
                Math_Vec3f_Scale(&axis, scale);

                SkinMatrix_SetTranslate(&translateMtx, newMidpoint.x, newMidpoint.y, newMidpoint.z);
                SkinMatrix_SetRotateAxis(&rotateMtx, this->addAngle, axis.x, axis.y, axis.z);
                SkinMatrix_MtxFMtxFMult(&translateMtx, &rotateMtx, &translateRotateMtx);
                SkinMatrix_SetTranslate(&translateMtx, -newMidpoint.x, -newMidpoint.y, -newMidpoint.z);
                SkinMatrix_MtxFMtxFMult(&translateRotateMtx, &translateMtx, &transformMtx);
                SkinMatrix_Vec3fMtxFMultXYZ(&transformMtx, p1, &transformedP1);
                SkinMatrix_Vec3fMtxFMultXYZ(&transformMtx, p2, &transformedP2);

                elem->p1.x = transformedP1.x;
                elem->p1.y = transformedP1.y;
                elem->p1.z = transformedP1.z;
                elem->p2.x = transformedP2.x;
                elem->p2.y = transformedP2.y;
                elem->p2.z = transformedP2.z;
            }
        }

        elem->timer = 1;
        this->numElements++;
    }
}

void EffectBlure_AddSpace(EffectBlure* this) {
    EffectBlureElement* elem;
    s32 numElements;

    if (this != NULL) {
        numElements = this->numElements;
        if (numElements >= 16) {
            PRINTF(T("ブラ─空白追加処理:テーブルオーバー %d\n", "Blur - space addition processing: Table over %d\n"),
                   numElements);
            return;
        }

        elem = &this->elements[numElements];
        elem->state = 0;
        elem->timer = 1;

        this->numElements++;
    }
}

void EffectBlure_InitElements(EffectBlure* this) {
    EffectBlureElement* elem;
    s32 i;

    this->numElements = 0;

    for (i = 0; i < 16; i++) {
        elem = &this->elements[i];

        elem->state = 2;
        elem->p1.x = 0;
        elem->p1.y = 0;
        elem->p1.z = 0;
        elem->p2.x = 0;
        elem->p2.y = 0;
        elem->p2.z = 0;
        elem->timer = 0;
        elem->flags = 0;
    }
}

void EffectBlure_Init1(void* thisx, void* initParamsx) {
    EffectBlure* this = (EffectBlure*)thisx;
    EffectBlureInit1* initParams = (EffectBlureInit1*)initParamsx;

    if ((this != NULL) && (initParams != NULL)) {
        s32 i;

        EffectBlure_InitElements(this);

        for (i = 0; i < 4; i++) {
            this->p1StartColor[i] = initParams->p1StartColor[i];
            this->p2StartColor[i] = initParams->p2StartColor[i];
            this->p1EndColor[i] = initParams->p1EndColor[i];
            this->p2EndColor[i] = initParams->p2EndColor[i];
        }

        this->elemDuration = initParams->elemDuration;
        this->unkFlag = initParams->unkFlag;
        this->calcMode = initParams->calcMode;
        this->flags = 0;
        this->addAngleChange = 0;
        this->addAngle = 0;
        this->drawMode = 0;
        this->altPrimColor.r = 0;
        this->altPrimColor.g = 0;
        this->altPrimColor.b = 0;
        this->altPrimColor.a = 0;
        this->altEnvColor.r = 0;
        this->altEnvColor.g = 0;
        this->altEnvColor.b = 0;
        this->altEnvColor.a = 0;
        this->mode4Param = 1.0f;
    }
}

void EffectBlure_Init2(void* thisx, void* initParamsx) {
    EffectBlure* this = (EffectBlure*)thisx;
    EffectBlureInit2* initParams = (EffectBlureInit2*)initParamsx;

    if ((this != NULL) && (initParams != NULL)) {
        s32 i;

        EffectBlure_InitElements(this);

        for (i = 0; i < 4; i++) {
            this->p1StartColor[i] = initParams->p1StartColor[i];
            this->p2StartColor[i] = initParams->p2StartColor[i];
            this->p1EndColor[i] = initParams->p1EndColor[i];
            this->p2EndColor[i] = initParams->p2EndColor[i];
        }

        this->elemDuration = initParams->elemDuration;
        this->unkFlag = initParams->unkFlag;
        this->calcMode = initParams->calcMode;
        this->flags = initParams->flags;
        this->drawMode = initParams->drawMode;
        this->addAngleChange = initParams->addAngleChange;
        this->addAngle = 0;
        this->mode4Param = initParams->mode4Param;
        this->altPrimColor = initParams->altPrimColor;
        this->altEnvColor = initParams->altEnvColor;
    }
}

void EffectBlure_Destroy(UNUSED void* thisx) {
}

s32 EffectBlure_Update(void* thisx) {
    EffectBlure* this = (EffectBlure*)thisx;
    s32 i;

    if (this == NULL) {
        return 0;
    }

    if (this->numElements == 0) {
        return 0;
    }

    while (true) {
        if (this->elements[0].state == 0) {
            for (i = 0; i < 15; i++) {
                this->elements[i] = this->elements[i + 1];
            }

            this->elements[i].state = 2;
            this->elements[i].p1.x = 0;
            this->elements[i].p1.y = 0;
            this->elements[i].p1.z = 0;
            this->elements[i].p2.x = 0;
            this->elements[i].p2.y = 0;
            this->elements[i].p2.z = 0;
            this->elements[i].flags = 0;
            this->elements[i].timer = 0;

            this->numElements--;
            if (this->numElements <= 0) {
                this->numElements = 0;
                return 0;
            }
        } else {
            break;
        }
    }

    if (this->elements[0].state == 2) {
        return 0;
    }

    for (i = 0; i < this->numElements; i++) {
        this->elements[i].timer++;
    }

    if (this->elemDuration < this->elements[0].timer) {
        for (i = 0; i < 15; i++) {
            this->elements[i] = this->elements[i + 1];
        }

        this->elements[i].state = 2;
        this->elements[i].p1.x = 0;
        this->elements[i].p1.y = 0;
        this->elements[i].p1.z = 0;
        this->elements[i].p2.x = 0;
        this->elements[i].p2.y = 0;
        this->elements[i].p2.z = 0;
        this->elements[i].flags = 0;
        this->elements[i].timer = 0;

        this->numElements--;
        if (this->numElements <= 0) {
            this->numElements = 0;
            return 0;
        }
        return 0;
    }

    this->addAngle += this->addAngleChange;
    return 0;
}

void EffectBlure_UpdateFlags(EffectBlureElement* elem) {
    Vec3f p1DeltaFromPrev;
    Vec3f p2DeltaFromPrev;
    Vec3f p1DeltaToNext;
    Vec3f p2DeltaToNext;
    EffectBlureElement* prev = elem - 1;
    EffectBlureElement* next = elem + 1;
    f32 p1TurnCos;
    f32 p2TurnCos;
    f32 nextDeltaCos;

    if (((elem - 1)->state == 0) || ((elem + 1)->state == 0)) {
        elem->flags &= ~3;
        elem->flags |= 2;
    } else {
        Math_Vec3s_DiffToVec3f(&p1DeltaFromPrev, &elem->p1, &prev->p1);
        Math_Vec3s_DiffToVec3f(&p2DeltaFromPrev, &elem->p2, &prev->p2);
        Math_Vec3s_DiffToVec3f(&p1DeltaToNext, &next->p1, &elem->p1);
        Math_Vec3s_DiffToVec3f(&p2DeltaToNext, &next->p2, &elem->p2);

        if (Math3D_CosOut(&p1DeltaFromPrev, &p1DeltaToNext, &p1TurnCos) ||
            Math3D_CosOut(&p2DeltaFromPrev, &p2DeltaToNext, &p2TurnCos) ||
            Math3D_CosOut(&p1DeltaToNext, &p2DeltaToNext, &nextDeltaCos)) {
            elem->flags &= ~3;
            elem->flags |= 0;
        } else if ((p1TurnCos <= -0.5f) || (p2TurnCos <= -0.5f) || (nextDeltaCos <= 0.7071f)) { // cos(45 degrees)
            elem->flags &= ~3;
            elem->flags |= 0;
        } else {
            elem->flags &= ~3;
            elem->flags |= 1;
        }
    }
}

void EffectBlure_GetComputedValues(EffectBlure* this, s32 index, f32 ratio, Vec3s* vec1, Vec3s* vec2,
                                   Color_RGBA8* color1, Color_RGBA8* color2) {
    Vec3s p1P2Delta;
    f32 mode4Param;
    EffectBlureElement* elem = &this->elements[index];

    switch (this->calcMode) {
        case 1:
            vec1->x = EffectSs_LerpS16(elem->p1.x, elem->p2.x, ratio);
            vec1->y = EffectSs_LerpS16(elem->p1.y, elem->p2.y, ratio);
            vec1->z = EffectSs_LerpS16(elem->p1.z, elem->p2.z, ratio);
            vec2->x = elem->p2.x;
            vec2->y = elem->p2.y;
            vec2->z = elem->p2.z;
            break;

        case 2:
            vec1->x = elem->p1.x;
            vec1->y = elem->p1.y;
            vec1->z = elem->p1.z;
            vec2->x = EffectSs_LerpS16(elem->p2.x, elem->p1.x, ratio);
            vec2->y = EffectSs_LerpS16(elem->p2.y, elem->p1.y, ratio);
            vec2->z = EffectSs_LerpS16(elem->p2.z, elem->p1.z, ratio);
            break;

        case 3:
            ratio *= 0.5f;
            vec1->x = EffectSs_LerpS16(elem->p1.x, elem->p2.x, ratio);
            vec1->y = EffectSs_LerpS16(elem->p1.y, elem->p2.y, ratio);
            vec1->z = EffectSs_LerpS16(elem->p1.z, elem->p2.z, ratio);
            vec2->x = EffectSs_LerpS16(elem->p2.x, elem->p1.x, ratio);
            vec2->y = EffectSs_LerpS16(elem->p2.y, elem->p1.y, ratio);
            vec2->z = EffectSs_LerpS16(elem->p2.z, elem->p1.z, ratio);
            ratio *= 2.0f;
            break;

        case 4:
            p1P2Delta.x = elem->p1.x - elem->p2.x;
            p1P2Delta.y = elem->p1.y - elem->p2.y;
            p1P2Delta.z = elem->p1.z - elem->p2.z;
            mode4Param = this->mode4Param - 1.0f;

            vec1->x = (p1P2Delta.x * 0.5f * mode4Param * ratio) + elem->p1.x;
            vec1->y = (p1P2Delta.y * 0.5f * mode4Param * ratio) + elem->p1.y;
            if (1) {} // Necessary to match
            vec1->z = (p1P2Delta.z * 0.5f * mode4Param * ratio) + elem->p1.z;

            vec2->x = -(p1P2Delta.x * 0.5f * mode4Param * ratio) + elem->p2.x;
            vec2->y = -(p1P2Delta.y * 0.5f * mode4Param * ratio) + elem->p2.y;
            vec2->z = -(p1P2Delta.z * 0.5f * mode4Param * ratio) + elem->p2.z;
            break;

        case 0:
        default:
            vec1->x = elem->p1.x;
            vec1->y = elem->p1.y;
            vec1->z = elem->p1.z;
            vec2->x = elem->p2.x;
            vec2->y = elem->p2.y;
            vec2->z = elem->p2.z;
            break;
    }

    p1P2Delta = p1P2Delta; // Optimized out but seems necessary to match stack usage

    if (this->flags & 0x10) {
        color1->r = color1->g = color1->b = color1->a = 255;
        color2->r = color2->g = color2->b = color2->a = 255;
    } else {
        color1->r = EffectSs_LerpU8(this->p1StartColor[0], this->p1EndColor[0], ratio);
        color1->g = EffectSs_LerpU8(this->p1StartColor[1], this->p1EndColor[1], ratio);
        color1->b = EffectSs_LerpU8(this->p1StartColor[2], this->p1EndColor[2], ratio);
        color1->a = EffectSs_LerpU8(this->p1StartColor[3], this->p1EndColor[3], ratio);
        color2->r = EffectSs_LerpU8(this->p2StartColor[0], this->p2EndColor[0], ratio);
        color2->g = EffectSs_LerpU8(this->p2StartColor[1], this->p2EndColor[1], ratio);
        color2->b = EffectSs_LerpU8(this->p2StartColor[2], this->p2EndColor[2], ratio);
        color2->a = EffectSs_LerpU8(this->p2StartColor[3], this->p2EndColor[3], ratio);
    }
}

void EffectBlure_SetupSmooth(UNUSED EffectBlure* this, GraphicsContext* gfxCtx) {
    OPEN_DISPS(gfxCtx, "../z_eff_blure.c", 809);

    POLY_XLU_DISP = Gfx_SetupDL(POLY_XLU_DISP, SETUPDL_38);

    CLOSE_DISPS(gfxCtx, "../z_eff_blure.c", 813);
}

// original name: "SQ_NoInterpolate_disp"
void EffectBlure_DrawElemNoInterpolation(EffectBlure* this, EffectBlureElement* elem, s32 index,
                                         GraphicsContext* gfxCtx) {
    static Vtx_t baseVtx = VTX_T(0, 0, 0, 0, 0, 255, 255, 255, 255);
    Vtx* vtx;
    Vec3s p1Pos;
    Vec3s p2Pos;
    f32 ratio;
    Color_RGBA8 p1Color;
    Color_RGBA8 p2Color;
    Vec3f basePos;
    Vec3f endpointPos;
    Vec3f vertexOffset;

    OPEN_DISPS(gfxCtx, "../z_eff_blure.c", 838);

    Math_Vec3s_ToVec3f(&basePos, &this->elements[0].p2);

    vtx = GRAPH_ALLOC(gfxCtx, sizeof(Vtx[4]));
    if (vtx == NULL) {
        PRINTF(T("z_eff_blure.c::SQ_NoInterpolate_disp() 頂点確保できず。\n",
                 "z_eff_blure.c::SQ_NoInterpolate_disp() Vertices cannot be secured.\n"));
        goto close_disps;
    }

    vtx[0].v = baseVtx;
    vtx[1].v = baseVtx;
    vtx[2].v = baseVtx;
    vtx[3].v = baseVtx;

    ratio = (f32)elem->timer / (f32)this->elemDuration;
    EffectBlure_GetComputedValues(this, index, ratio, &p1Pos, &p2Pos, &p1Color, &p2Color);

    endpointPos.x = p2Pos.x;
    endpointPos.y = p2Pos.y;
    endpointPos.z = p2Pos.z;
    Math_Vec3f_Diff(&endpointPos, &basePos, &vertexOffset);
    Math_Vec3f_Scale(&vertexOffset, 10.0f);
    vtx[0].v.ob[0] = vertexOffset.x;
    vtx[0].v.ob[1] = vertexOffset.y;
    vtx[0].v.ob[2] = vertexOffset.z;
    vtx[0].v.cn[0] = p2Color.r;
    vtx[0].v.cn[1] = p2Color.g;
    vtx[0].v.cn[2] = p2Color.b;
    vtx[0].v.cn[3] = p2Color.a;

    endpointPos.x = p1Pos.x;
    endpointPos.y = p1Pos.y;
    endpointPos.z = p1Pos.z;
    Math_Vec3f_Diff(&endpointPos, &basePos, &vertexOffset);
    Math_Vec3f_Scale(&vertexOffset, 10.0f);
    vtx[1].v.ob[0] = vertexOffset.x;
    vtx[1].v.ob[1] = vertexOffset.y;
    vtx[1].v.ob[2] = vertexOffset.z;
    vtx[1].v.cn[0] = p1Color.r;
    vtx[1].v.cn[1] = p1Color.g;
    vtx[1].v.cn[2] = p1Color.b;
    vtx[1].v.cn[3] = p1Color.a;

    ratio = (f32)(elem + 1)->timer / (f32)this->elemDuration;
    EffectBlure_GetComputedValues(this, index + 1, ratio, &p1Pos, &p2Pos, &p1Color, &p2Color);

    endpointPos.x = p1Pos.x;
    endpointPos.y = p1Pos.y;
    endpointPos.z = p1Pos.z;
    Math_Vec3f_Diff(&endpointPos, &basePos, &vertexOffset);
    Math_Vec3f_Scale(&vertexOffset, 10.0f);
    vtx[2].v.ob[0] = vertexOffset.x;
    vtx[2].v.ob[1] = vertexOffset.y;
    vtx[2].v.ob[2] = vertexOffset.z;
    vtx[2].v.cn[0] = p1Color.r;
    vtx[2].v.cn[1] = p1Color.g;
    vtx[2].v.cn[2] = p1Color.b;
    vtx[2].v.cn[3] = p1Color.a;

    endpointPos.x = p2Pos.x;
    endpointPos.y = p2Pos.y;
    endpointPos.z = p2Pos.z;
    Math_Vec3f_Diff(&endpointPos, &basePos, &vertexOffset);
    Math_Vec3f_Scale(&vertexOffset, 10.0f);
    vtx[3].v.ob[0] = vertexOffset.x;
    vtx[3].v.ob[1] = vertexOffset.y;
    vtx[3].v.ob[2] = vertexOffset.z;
    vtx[3].v.cn[0] = p2Color.r;
    vtx[3].v.cn[1] = p2Color.g;
    vtx[3].v.cn[2] = p2Color.b;
    vtx[3].v.cn[3] = p2Color.a;

    if (1) {}

    gSPVertex(POLY_XLU_DISP++, vtx, 4, 0);
    gSP2Triangles(POLY_XLU_DISP++, 0, 1, 2, 0, 0, 2, 3, 0);

close_disps:
    CLOSE_DISPS(gfxCtx, "../z_eff_blure.c", 932);
}

void EffectBlure_DrawElemHermiteInterpolation(EffectBlure* this, EffectBlureElement* elem, s32 index,
                                              GraphicsContext* gfxCtx) {
    static Vtx_t baseVtx = VTX_T(0, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF);
    Vtx* vtx;
    Vec3s computedP1;
    Vec3s computedP2;
    f32 ratio;
    Color_RGBA8 ignoredColor1;
    Color_RGBA8 ignoredColor2;
    Vec3f curP1;
    Vec3f curP2;
    Vec3f curP1Tangent;
    Vec3f curP2Tangent;
    Color_RGBA8 curP1Color;
    Color_RGBA8 curP2Color;
    Color_RGBA8 nextP1Color;
    Color_RGBA8 nextP2Color;
    Vec3f nextP1;
    Vec3f nextP2;
    Vec3f nextP1Tangent;
    Vec3f nextP2Tangent;
    s32 i;
    Vec3f p1VertexOffset;
    Vec3f p2VertexOffset;
    Color_RGBA8 startP1Color;
    Color_RGBA8 startP2Color;
    Vec3f basePos;

    OPEN_DISPS(gfxCtx, "../z_eff_blure.c", 971);

    Math_Vec3s_ToVec3f(&basePos, &this->elements[0].p2);

    ratio = (f32)elem->timer / (f32)this->elemDuration;
    EffectBlure_GetComputedValues(this, index, ratio, &computedP1, &computedP2, &curP1Color, &curP2Color);
    Math_Vec3s_ToVec3f(&curP1, &computedP1);
    Math_Vec3s_ToVec3f(&curP2, &computedP2);

    ratio = (f32)(elem + 1)->timer / (f32)this->elemDuration;
    EffectBlure_GetComputedValues(this, index + 1, ratio, &computedP1, &computedP2, &nextP1Color, &nextP2Color);
    Math_Vec3s_ToVec3f(&nextP1, &computedP1);
    Math_Vec3s_ToVec3f(&nextP2, &computedP2);

    if ((elem->flags & 3) == 2) {
        Math_Vec3f_Diff(&nextP1, &curP1, &curP1Tangent);
        Math_Vec3f_Diff(&nextP2, &curP2, &curP2Tangent);
    } else {
        Vec3f prevP1;
        Vec3f prevP2;

        ASSERT(index - 1 >= 0, "index - 1 >= 0", "../z_eff_blure.c", 1005);

        ratio = (f32)(elem - 1)->timer / (f32)this->elemDuration;
        EffectBlure_GetComputedValues(this, index - 1, ratio, &computedP1, &computedP2, &ignoredColor1, &ignoredColor2);
        Math_Vec3s_ToVec3f(&prevP1, &computedP1);
        Math_Vec3s_ToVec3f(&prevP2, &computedP2);
        Math_Vec3f_Diff(&nextP1, &prevP1, &curP1Tangent);
        Math_Vec3f_Diff(&nextP2, &prevP2, &curP2Tangent);
    }

    Math_Vec3f_Scale(&curP1Tangent, 0.5f);
    Math_Vec3f_Scale(&curP2Tangent, 0.5f);

    if (((elem + 1)->flags & 3) == 2) {
        Math_Vec3f_Diff(&nextP1, &curP1, &nextP1Tangent);
        Math_Vec3f_Diff(&nextP2, &curP2, &nextP2Tangent);
    } else {
        Vec3f next2P1;
        Vec3f next2P2;

        ASSERT(index + 2 < this->numElements, "index + 2 < this2->now_edge_num", "../z_eff_blure.c", 1032);

        ratio = (f32)(elem + 2)->timer / (f32)this->elemDuration;
        EffectBlure_GetComputedValues(this, index + 2, ratio, &computedP1, &computedP2, &ignoredColor1, &ignoredColor2);
        Math_Vec3s_ToVec3f(&next2P1, &computedP1);
        Math_Vec3s_ToVec3f(&next2P2, &computedP2);
        Math_Vec3f_Diff(&next2P1, &curP1, &nextP1Tangent);
        Math_Vec3f_Diff(&next2P2, &curP2, &nextP2Tangent);
    }

    Math_Vec3f_Scale(&nextP1Tangent, 0.5f);
    Math_Vec3f_Scale(&nextP2Tangent, 0.5f);

    vtx = GRAPH_ALLOC(gfxCtx, sizeof(Vtx[16]));
    if (vtx == NULL) {
        PRINTF(T("z_eff_blure.c::SQ_HermiteInterpolate_disp() 頂点確保できず。\n",
                 "z_eff_blure.c::SQ_HermiteInterpolate_disp() Vertices cannot be secured.\n"));
    } else {
        Math_Vec3f_Diff(&curP1, &basePos, &p1VertexOffset);
        Math_Vec3f_Scale(&p1VertexOffset, 10.0f);
        Math_Vec3f_Diff(&curP2, &basePos, &p2VertexOffset);
        Math_Vec3f_Scale(&p2VertexOffset, 10.0f);

        Color_RGBA8_Copy(&startP1Color, &curP1Color);
        Color_RGBA8_Copy(&startP2Color, &curP2Color);

        vtx[0].v = baseVtx;
        vtx[1].v = baseVtx;

        vtx[0].v.ob[0] = Math_FNearbyIntF(p1VertexOffset.x);
        vtx[0].v.ob[1] = Math_FNearbyIntF(p1VertexOffset.y);
        vtx[0].v.ob[2] = Math_FNearbyIntF(p1VertexOffset.z);
        vtx[0].v.cn[0] = startP1Color.r;
        vtx[0].v.cn[1] = startP1Color.g;
        vtx[0].v.cn[2] = startP1Color.b;
        vtx[0].v.cn[3] = startP1Color.a;
        vtx[1].v.ob[0] = Math_FNearbyIntF(p2VertexOffset.x);
        vtx[1].v.ob[1] = Math_FNearbyIntF(p2VertexOffset.y);
        vtx[1].v.ob[2] = Math_FNearbyIntF(p2VertexOffset.z);
        vtx[1].v.cn[0] = startP2Color.r;
        vtx[1].v.cn[1] = startP2Color.g;
        vtx[1].v.cn[2] = startP2Color.b;
        vtx[1].v.cn[3] = startP2Color.a;

        for (i = 1; i < 8; i++) {
            s32 j1 = 2 * i;
            s32 j2 = 2 * i + 1;
            Vec3f interpPos;
            f32 t = i / 7.0f;                       // t
            f32 t2 = t * t;                         // t^2
            f32 t3 = t2 * t;                        // t^3
            f32 h11 = t3 - t2;                      // t^3 - t^2
            f32 h10 = t3 - 2.0f * t2 + t;           // t^3 - 2t^2 + t
            f32 h00 = 2.0f * t3 - t2 * 3.0f + 1.0f; // 2t^3 - 3t^2 + 1
            f32 h01 = t2 * 3.0f - 2.0f * t3;        // 3t^2 - 2t^3
            STACK_PADS(s32, 2);

            // p = (2t^3 - 3t^2 + 1)p0 + (3t^2 - 2t^3)p1 + (t^3 - 2t^2 + t)m0 + (t^3 - t^2)m1
            interpPos.x = (h00 * curP1.x) + (h01 * nextP1.x) + (h10 * curP1Tangent.x) + (h11 * nextP1Tangent.x);
            interpPos.y = (h00 * curP1.y) + (h01 * nextP1.y) + (h10 * curP1Tangent.y) + (h11 * nextP1Tangent.y);
            interpPos.z = (h00 * curP1.z) + (h01 * nextP1.z) + (h10 * curP1Tangent.z) + (h11 * nextP1Tangent.z);
            Math_Vec3f_Diff(&interpPos, &basePos, &p1VertexOffset);
            Math_Vec3f_Scale(&p1VertexOffset, 10.0f);

            interpPos.x = (h00 * curP2.x) + (h01 * nextP2.x) + (h10 * curP2Tangent.x) + (h11 * nextP2Tangent.x);
            interpPos.y = (h00 * curP2.y) + (h01 * nextP2.y) + (h10 * curP2Tangent.y) + (h11 * nextP2Tangent.y);
            interpPos.z = (h00 * curP2.z) + (h01 * nextP2.z) + (h10 * curP2Tangent.z) + (h11 * nextP2Tangent.z);
            Math_Vec3f_Diff(&interpPos, &basePos, &p2VertexOffset);
            Math_Vec3f_Scale(&p2VertexOffset, 10.0f);

            vtx[j1].v = baseVtx;
            vtx[j2].v = baseVtx;

            vtx[j1].v.ob[0] = Math_FNearbyIntF(p1VertexOffset.x);
            vtx[j1].v.ob[1] = Math_FNearbyIntF(p1VertexOffset.y);
            vtx[j1].v.ob[2] = Math_FNearbyIntF(p1VertexOffset.z);
            vtx[j1].v.cn[0] = EffectSs_LerpU8(curP1Color.r, nextP1Color.r, t);
            vtx[j1].v.cn[1] = EffectSs_LerpU8(curP1Color.g, nextP1Color.g, t);
            vtx[j1].v.cn[2] = EffectSs_LerpU8(curP1Color.b, nextP1Color.b, t);
            vtx[j1].v.cn[3] = EffectSs_LerpU8(curP1Color.a, nextP1Color.a, t);

            vtx[j2].v.ob[0] = Math_FNearbyIntF(p2VertexOffset.x);
            vtx[j2].v.ob[1] = Math_FNearbyIntF(p2VertexOffset.y);
            vtx[j2].v.ob[2] = Math_FNearbyIntF(p2VertexOffset.z);
            vtx[j2].v.cn[0] = EffectSs_LerpU8(curP2Color.r, nextP2Color.r, t);
            vtx[j2].v.cn[1] = EffectSs_LerpU8(curP2Color.g, nextP2Color.g, t);
            vtx[j2].v.cn[2] = EffectSs_LerpU8(curP2Color.b, nextP2Color.b, t);
            vtx[j2].v.cn[3] = EffectSs_LerpU8(curP2Color.a, nextP2Color.a, t);
        }

        gSPVertex(POLY_XLU_DISP++, vtx, 16, 0);
        gSP2Triangles(POLY_XLU_DISP++, 0, 1, 3, 0, 0, 3, 2, 0);
        gSP2Triangles(POLY_XLU_DISP++, 2, 3, 5, 0, 2, 5, 4, 0);
        gSP2Triangles(POLY_XLU_DISP++, 4, 5, 7, 0, 4, 7, 6, 0);
        gSP2Triangles(POLY_XLU_DISP++, 6, 7, 9, 0, 6, 9, 8, 0);
        gSP2Triangles(POLY_XLU_DISP++, 8, 9, 11, 0, 8, 11, 10, 0);
        gSP2Triangles(POLY_XLU_DISP++, 10, 11, 13, 0, 10, 13, 12, 0);
        gSP2Triangles(POLY_XLU_DISP++, 12, 13, 15, 0, 12, 15, 14, 0);
    }

    CLOSE_DISPS(gfxCtx, "../z_eff_blure.c", 1184);
}

void EffectBlure_DrawSmooth(EffectBlure* this2, GraphicsContext* gfxCtx) {
    EffectBlure* this = this2;
    EffectBlureElement* elem;
    s32 i;
    MtxF translateMtx;
    MtxF scaleMtx;
    MtxF transformMtx;
    Mtx* mtx;

    OPEN_DISPS(gfxCtx, "../z_eff_blure.c", 1201);

    if (this->numElements < 2) {
        return;
    }

    this->elements[0].flags &= ~3;
    this->elements[0].flags |= 2;

    for (elem = &this->elements[1]; elem < this->elements + this->numElements - 1; elem++) {
        EffectBlure_UpdateFlags(elem);
    }

    this->elements[this->numElements - 1].flags &= ~3;
    this->elements[this->numElements - 1].flags |= 2;

    EffectBlure_SetupSmooth(this, gfxCtx);
    SkinMatrix_SetTranslate(&translateMtx, this->elements[0].p2.x, this->elements[0].p2.y, this->elements[0].p2.z);
    SkinMatrix_SetScale(&scaleMtx, 0.1f, 0.1f, 0.1f);
    SkinMatrix_MtxFMtxFMult(&translateMtx, &scaleMtx, &transformMtx);

    mtx = SkinMatrix_MtxFToNewMtx(gfxCtx, &transformMtx);
    if (mtx == NULL) {
        return;
    }

    gSPMatrix(POLY_XLU_DISP++, mtx, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);

    for (i = 0, elem = &this->elements[0]; elem < this->elements + this->numElements - 1; i++, elem++) {
        if ((elem->state == 0) || ((elem + 1)->state == 0)) {
            continue;
        }
        if ((((elem->flags & 3) == 0) && (((elem + 1)->flags & 3) == 0)) ||
            (((elem->flags & 3) == 2) && (((elem + 1)->flags & 3) == 0)) ||
            (((elem->flags & 3) == 0) && (((elem + 1)->flags & 3) == 2)) ||
            (((elem->flags & 3) == 2) && (((elem + 1)->flags & 3) == 2))) {
            EffectBlure_DrawElemNoInterpolation(this, elem, i, gfxCtx);
        } else {
            EffectBlure_DrawElemHermiteInterpolation(this, elem, i, gfxCtx);
        }
    }

    CLOSE_DISPS(gfxCtx, "../z_eff_blure.c", 1263);
}

void EffectBlure_SetupSimple(GraphicsContext* gfxCtx, UNUSED EffectBlure* this, UNUSED Vtx* vtx) {
    OPEN_DISPS(gfxCtx, "../z_eff_blure.c", 1280);

    POLY_XLU_DISP = Gfx_SetupDL(POLY_XLU_DISP, SETUPDL_38);

    CLOSE_DISPS(gfxCtx, "../z_eff_blure.c", 1285);
}

void EffectBlure_SetupSimpleAlt(GraphicsContext* gfxCtx, EffectBlure* this, UNUSED Vtx* vtx) {
    OPEN_DISPS(gfxCtx, "../z_eff_blure.c", 1294);

    gDPPipeSync(POLY_XLU_DISP++);
    POLY_XLU_DISP = Gfx_SetupDL(POLY_XLU_DISP, SETUPDL_38);

    gDPSetCycleType(POLY_XLU_DISP++, G_CYC_2CYCLE);
    gDPSetTextureLUT(POLY_XLU_DISP++, G_TT_NONE);
    gSPTexture(POLY_XLU_DISP++, 0xFFFF, 0xFFFF, 0, G_TX_RENDERTILE, G_ON);

    gDPLoadTextureBlock(POLY_XLU_DISP++, gUnknownEffBlureTex, G_IM_FMT_I, G_IM_SIZ_8b, 64, 32, 0,
                        G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_WRAP, 6, 5, G_TX_NOLOD, G_TX_NOLOD);

    gDPSetCombineLERP(POLY_XLU_DISP++, TEXEL0, PRIMITIVE, PRIM_LOD_FRAC, TEXEL0, TEXEL0, 0, PRIMITIVE, 0, PRIMITIVE,
                      ENVIRONMENT, COMBINED, ENVIRONMENT, 0, 0, 0, COMBINED);
    gDPSetRenderMode(POLY_XLU_DISP++, G_RM_PASS, G_RM_ZB_CLD_SURF2);
    gSPClearGeometryMode(POLY_XLU_DISP++, G_FOG | G_LIGHTING | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR);
    gSPSetGeometryMode(POLY_XLU_DISP++, G_ZBUFFER | G_SHADE | G_SHADING_SMOOTH);
    gDPPipeSync(POLY_XLU_DISP++);

    gDPSetEnvColor(POLY_XLU_DISP++, this->altEnvColor.r, this->altEnvColor.g, this->altEnvColor.b, this->altEnvColor.a);

    CLOSE_DISPS(gfxCtx, "../z_eff_blure.c", 1329);
}

void (*sSetupHandlers[])(GraphicsContext* gfxCtx, EffectBlure* this, Vtx* vtx) = {
    EffectBlure_SetupSimple,
    EffectBlure_SetupSimpleAlt,
};

s32 D_80115788 = 0; // unused

// original name: "EffectBlureInfo2_disp_makeDisplayList"
void EffectBlure_DrawSimpleVertices(GraphicsContext* gfxCtx, EffectBlure* this, Vtx* vtx) {
    Mtx* mtx;

    OPEN_DISPS(gfxCtx, "../z_eff_blure.c", 1356);

    sSetupHandlers[this->drawMode](gfxCtx, this, vtx);
    gDPPipeSync(POLY_XLU_DISP++);

    {
        Vec3f curMidpoint;
        Vec3f nextMidpoint;
        Vec3f axis;
        f32 alphaRatio;
        MtxF translateMtx;
        MtxF rotateMtx;
        MtxF translateRotateMtx;
        MtxF transformMtx;
        f32 scale;
        s32 i;

        for (i = 0; i < this->numElements - 1; i++) {
            if (this->drawMode == 1) {
                alphaRatio = (f32)this->elements[i].timer / (f32)this->elemDuration;
                gDPSetPrimColor(POLY_XLU_DISP++, 0x00, 0x80, this->altPrimColor.r, this->altPrimColor.g,
                                this->altPrimColor.b, this->altPrimColor.a * (1.0f - alphaRatio));
                gDPPipeSync(POLY_XLU_DISP++);
            }

            gSPVertex(POLY_XLU_DISP++, &vtx[4 * i], 4, 0);
            gSP2Triangles(POLY_XLU_DISP++, 0, 1, 3, 0, 0, 3, 2, 0);

            if (this->flags & 4) {
                curMidpoint.x = ((f32)vtx[4 * i + 0].v.ob[0] + (f32)vtx[4 * i + 1].v.ob[0]) * 0.5f;
                curMidpoint.y = ((f32)vtx[4 * i + 0].v.ob[1] + (f32)vtx[4 * i + 1].v.ob[1]) * 0.5f;
                curMidpoint.z = ((f32)vtx[4 * i + 0].v.ob[2] + (f32)vtx[4 * i + 1].v.ob[2]) * 0.5f;
                nextMidpoint.x = ((f32)vtx[4 * i + 2].v.ob[0] + (f32)vtx[4 * i + 3].v.ob[0]) * 0.5f;
                nextMidpoint.y = ((f32)vtx[4 * i + 2].v.ob[1] + (f32)vtx[4 * i + 3].v.ob[1]) * 0.5f;
                nextMidpoint.z = ((f32)vtx[4 * i + 2].v.ob[2] + (f32)vtx[4 * i + 3].v.ob[2]) * 0.5f;

                Math_Vec3f_Diff(&nextMidpoint, &curMidpoint, &axis);
                scale = sqrtf(SQ(axis.x) + SQ(axis.y) + SQ(axis.z));

                if (fabsf(scale) > 0.0005f) {
                    scale = 1.0f / scale;
                    Math_Vec3f_Scale(&axis, scale);

                    SkinMatrix_SetTranslate(&translateMtx, curMidpoint.x, curMidpoint.y, curMidpoint.z);
                    SkinMatrix_SetRotateAxis(&rotateMtx, 0x3FFF, axis.x, axis.y, axis.z);
                    SkinMatrix_MtxFMtxFMult(&translateMtx, &rotateMtx, &translateRotateMtx);
                    SkinMatrix_SetTranslate(&translateMtx, -curMidpoint.x, -curMidpoint.y, -curMidpoint.z);
                    SkinMatrix_MtxFMtxFMult(&translateRotateMtx, &translateMtx, &transformMtx);

                    mtx = SkinMatrix_MtxFToNewMtx(gfxCtx, &transformMtx);
                    if (mtx == NULL) {
                        PRINTF(T("EffectBlureInfo2_disp_makeDisplayList()マトリックス取れないので,強制終了\n",
                                 "EffectBlureInfo2_disp_makeDisplayList() Forced termination because a matrix cannot "
                                 "be taken\n"));
                        break;
                    }

                    gSPMatrix(POLY_XLU_DISP++, mtx, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
                    gSPVertex(POLY_XLU_DISP++, &vtx[4 * i], 4, 0);
                    gSP2Triangles(POLY_XLU_DISP++, 0, 1, 3, 0, 0, 3, 2, 0);
                    gSPMatrix(POLY_XLU_DISP++, &gIdentityMtx, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
                }
            }
        }
    }

    CLOSE_DISPS(gfxCtx, "../z_eff_blure.c", 1452);
}

Vtx_t D_8011578C[] = {
    VTX_T(0, 0, 0, 0, 1024, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX_T(0, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX_T(0, 0, 0, 2048, 1024, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX_T(0, 0, 0, 2048, 0, 0xFF, 0xFF, 0xFF, 0xFF),
};

Vtx_t D_801157CC[] = {
    VTX_T(0, 0, 0, 2048, 1024, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX_T(0, 0, 0, 2048, 0, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX_T(0, 0, 0, 2048, 1024, 0xFF, 0xFF, 0xFF, 0xFF),
    VTX_T(0, 0, 0, 2048, 0, 0xFF, 0xFF, 0xFF, 0xFF),
};

void EffectBlure_DrawSimple(EffectBlure* this2, GraphicsContext* gfxCtx) {
    EffectBlure* this = this2;
    Vtx* vtx;
    Vtx* vtxIter;
    EffectBlureElement* elem;
    s32 vtxCount;
    s32 i;
    s32 j;
    Vec3s p1Pos;
    Vec3s p2Pos;
    f32 ratio;
    Color_RGBA8 p1Color;
    Color_RGBA8 p2Color;

    if (this->numElements >= 2) {
        vtxCount = this->numElements * 4;

        vtx = GRAPH_ALLOC(gfxCtx, vtxCount * sizeof(Vtx));
        if (vtx == NULL) {
            PRINTF(T("ブラ─表示:頂点確保できず。強制終了\n",
                     "Blur - display: vertices cannot be secured. Forced termination\n"));
            return;
        }

        vtxIter = vtx;
        for (i = 0; i < 4; i++) {
            vtxIter->v = D_8011578C[i];
            vtxIter++;
        }

        if (this->numElements >= 2) {
            for (elem = this->elements; elem < this->elements + this->numElements - 2; elem++) {
                for (i = 0; i < 4; i++) {
                    vtxIter->v = D_801157CC[i];
                    vtxIter++;
                }
            }
        }

        for (i = 0; i < this->numElements; i++) {
            elem = &this->elements[i];

            ratio = (f32)elem->timer / (f32)this->elemDuration;
            EffectBlure_GetComputedValues(this, i, ratio, &p1Pos, &p2Pos, &p1Color, &p2Color);

            j = i * 4 - 2;
            if (j >= 0) {
                vtx[j].v.ob[0] = p1Pos.x;
                vtx[j].v.ob[1] = p1Pos.y;
                vtx[j].v.ob[2] = p1Pos.z;
                vtx[j].v.cn[0] = p1Color.r;
                vtx[j].v.cn[1] = p1Color.g;
                vtx[j].v.cn[2] = p1Color.b;
                vtx[j].v.cn[3] = p1Color.a;
            }

            j++;
            if (j >= 0) {
                vtx[j].v.ob[0] = p2Pos.x;
                vtx[j].v.ob[1] = p2Pos.y;
                vtx[j].v.ob[2] = p2Pos.z;
                vtx[j].v.cn[0] = p2Color.r;
                vtx[j].v.cn[1] = p2Color.g;
                vtx[j].v.cn[2] = p2Color.b;
                vtx[j].v.cn[3] = p2Color.a;
            }

            j++;
            if (vtxCount >= j) {
                vtx[j].v.ob[0] = p1Pos.x;
                vtx[j].v.ob[1] = p1Pos.y;
                vtx[j].v.ob[2] = p1Pos.z;
                vtx[j].v.cn[0] = p1Color.r;
                vtx[j].v.cn[1] = p1Color.g;
                vtx[j].v.cn[2] = p1Color.b;
                vtx[j].v.cn[3] = p1Color.a;
            }

            j++;
            if (vtxCount >= j) {
                vtx[j].v.ob[0] = p2Pos.x;
                vtx[j].v.ob[1] = p2Pos.y;
                vtx[j].v.ob[2] = p2Pos.z;
                vtx[j].v.cn[0] = p2Color.r;
                vtx[j].v.cn[1] = p2Color.g;
                vtx[j].v.cn[2] = p2Color.b;
                vtx[j].v.cn[3] = p2Color.a;
            }
        }

        EffectBlure_DrawSimpleVertices(gfxCtx, this, vtx);
    }
}

void EffectBlure_Draw(void* thisx, GraphicsContext* gfxCtx) {
    EffectBlure* this = (EffectBlure*)thisx;
    Vtx* vtx;
    EffectBlureElement* elem;
    s32 i;
    s32 j;
    s32 flag;

    OPEN_DISPS(gfxCtx, "../z_eff_blure.c", 1596);

    gSPMatrix(POLY_XLU_DISP++, &gIdentityMtx, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);

    if (this->numElements != 0) {
        if (this->flags == 0) {
            Gfx_SetupDL_38Xlu(gfxCtx);
            gDPPipeSync(POLY_XLU_DISP++);

            vtx = GRAPH_ALLOC(gfxCtx, sizeof(Vtx[32]));
            if (vtx == NULL) {
                PRINTF(T("ブラ─表示:頂点テーブル確保できず\n", "Blur - display: vertex table could not be secured\n"));
            } else {
                j = 0;
                for (i = 0; i < this->numElements; i++) {
                    elem = &this->elements[i];

                    if (elem->state == 1) {
                        f32 ratio = (f32)elem->timer / (f32)this->elemDuration;

                        switch (this->calcMode) {
                            case 1:
                                vtx[j].v.ob[0] = EffectSs_LerpS16(elem->p1.x, elem->p2.x, ratio);
                                vtx[j].v.ob[1] = EffectSs_LerpS16(elem->p1.y, elem->p2.y, ratio);
                                vtx[j].v.ob[2] = EffectSs_LerpS16(elem->p1.z, elem->p2.z, ratio);
                                vtx[j + 1].v.ob[0] = elem->p2.x;
                                vtx[j + 1].v.ob[1] = elem->p2.y;
                                vtx[j + 1].v.ob[2] = elem->p2.z;
                                break;
                            case 2:
                                vtx[j].v.ob[0] = elem->p1.x;
                                vtx[j].v.ob[1] = elem->p1.y;
                                vtx[j].v.ob[2] = elem->p1.z;
                                vtx[j + 1].v.ob[0] = EffectSs_LerpS16(elem->p2.x, elem->p1.x, ratio);
                                vtx[j + 1].v.ob[1] = EffectSs_LerpS16(elem->p2.y, elem->p1.y, ratio);
                                vtx[j + 1].v.ob[2] = EffectSs_LerpS16(elem->p2.z, elem->p1.z, ratio);
                                break;
                            case 3:
                                ratio *= 0.5f;
                                vtx[j].v.ob[0] = EffectSs_LerpS16(elem->p1.x, elem->p2.x, ratio);
                                vtx[j].v.ob[1] = EffectSs_LerpS16(elem->p1.y, elem->p2.y, ratio);
                                vtx[j].v.ob[2] = EffectSs_LerpS16(elem->p1.z, elem->p2.z, ratio);
                                vtx[j + 1].v.ob[0] = EffectSs_LerpS16(elem->p2.x, elem->p1.x, ratio);
                                vtx[j + 1].v.ob[1] = EffectSs_LerpS16(elem->p2.y, elem->p1.y, ratio);
                                vtx[j + 1].v.ob[2] = EffectSs_LerpS16(elem->p2.z, elem->p1.z, ratio);
                                ratio *= 2.0f;
                                break;
                            case 0:
                            default:
                                vtx[j].v.ob[0] = elem->p1.x;
                                vtx[j].v.ob[1] = elem->p1.y;
                                vtx[j].v.ob[2] = elem->p1.z;
                                vtx[j + 1].v.ob[0] = elem->p2.x;
                                vtx[j + 1].v.ob[1] = elem->p2.y;
                                vtx[j + 1].v.ob[2] = elem->p2.z;
                                break;
                        }

                        vtx[j].v.flag = 0;
                        vtx[j].v.tc[0] = 0;
                        vtx[j].v.tc[1] = 0;
                        vtx[j].v.cn[0] = EffectSs_LerpU8(this->p1StartColor[0], this->p1EndColor[0], ratio);
                        vtx[j].v.cn[1] = EffectSs_LerpU8(this->p1StartColor[1], this->p1EndColor[1], ratio);
                        vtx[j].v.cn[2] = EffectSs_LerpU8(this->p1StartColor[2], this->p1EndColor[2], ratio);
                        vtx[j].v.cn[3] = EffectSs_LerpU8(this->p1StartColor[3], this->p1EndColor[3], ratio);
                        j++;

                        vtx[j].v.flag = 0;
                        vtx[j].v.tc[0] = 0;
                        vtx[j].v.tc[1] = 0;
                        vtx[j].v.cn[0] = EffectSs_LerpU8(this->p2StartColor[0], this->p2EndColor[0], ratio);
                        vtx[j].v.cn[1] = EffectSs_LerpU8(this->p2StartColor[1], this->p2EndColor[1], ratio);
                        vtx[j].v.cn[2] = EffectSs_LerpU8(this->p2StartColor[2], this->p2EndColor[2], ratio);
                        vtx[j].v.cn[3] = EffectSs_LerpU8(this->p2StartColor[3], this->p2EndColor[3], ratio);
                        j++;
                    }
                }

                flag = 0;
                j = 0;

                gSPVertex(POLY_XLU_DISP++, vtx, 32, 0);

                for (i = 0; i < this->numElements; i++) {
                    elem = &this->elements[i];

                    if (elem->state == 0) {
                        flag = 0;
                    } else {
                        if (flag == 0) {
                            flag = 1;
                        } else {
                            gSP1Quadrangle(POLY_XLU_DISP++, j - 2, j - 1, j + 1, j, 0);

                            if (1) {} // Necessary to match

                            if (this->unkFlag == 1) {
                                flag = 0;
                            }
                        }
                        j += 2;
                    }
                }
            }
        } else if (this->drawMode < 2) {
            EffectBlure_DrawSimple(this, gfxCtx);
        } else {
            EffectBlure_DrawSmooth(this, gfxCtx);
        }
    }

    CLOSE_DISPS(gfxCtx, "../z_eff_blure.c", 1823);
}
