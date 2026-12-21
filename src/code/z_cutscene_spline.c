#include "ultra64.h"
#include "z_math.h"
#include "camera.h"
#include "cutscene_spline.h"

// The code in this file is very similar to a spline system used in Super Mario 64 for cutscene camera movement

void CutsceneSpline_Interpolate(f32 progress, Vec3f* position, f32* roll, f32* viewAngle, f32* controlPoint0,
                                f32* controlPoint1, f32* controlPoint2, f32* controlPoint3) {
    f32 weights[4];

    progress = CLAMP_MAX(progress, 1.0f);

    weights[0] = (1.0f - progress) * (1.0f - progress) * (1.0f - progress) / 6.0f;
    weights[1] = progress * progress * progress / 2.0f - progress * progress + 2.0f / 3.0f;
    weights[2] =
        -progress * progress * progress / 2.0f + progress * progress / 2.0f + progress / 2.0f + 1.0f / 6.0f;
    weights[3] = progress * progress * progress / 6.0f;

    position->x =
        (weights[0] * controlPoint0[0]) + (weights[1] * controlPoint1[0]) + (weights[2] * controlPoint2[0]) +
        (weights[3] * controlPoint3[0]);
    position->y =
        (weights[0] * controlPoint0[1]) + (weights[1] * controlPoint1[1]) + (weights[2] * controlPoint2[1]) +
        (weights[3] * controlPoint3[1]);
    position->z =
        (weights[0] * controlPoint0[2]) + (weights[1] * controlPoint1[2]) + (weights[2] * controlPoint2[2]) +
        (weights[3] * controlPoint3[2]);
    *roll = (weights[0] * controlPoint0[3]) + (weights[1] * controlPoint1[3]) +
            (weights[2] * controlPoint2[3]) + (weights[3] * controlPoint3[3]);
    *viewAngle = (weights[0] * controlPoint0[4]) + (weights[1] * controlPoint1[4]) +
                 (weights[2] * controlPoint2[4]) + (weights[3] * controlPoint3[4]);
}

s32 CutsceneSpline_Update(Vec3f* position, f32* roll, f32* fov, CutsceneCameraPoint* points, s16* keyFrame,
                          f32* curFrame) {
    s32 isFinished = false;
    f32 controlPoints[4][5];
    s32 index;
    f32 progress = *curFrame;
    s32 keyIndex = *keyFrame;
    f32 speedToNext = 0.0f;
    f32 speedAfterNext = 0.0f;
    f32 frameAdvance;

    if (keyIndex < 0) {
        progress = 0.0f;
    }

    if ((points[keyIndex].continueFlag == CS_CAM_STOP) ||
        (points[keyIndex + 1].continueFlag == CS_CAM_STOP) ||
        (points[keyIndex + 2].continueFlag == CS_CAM_STOP)) {
        return true;
    }

    for (index = 0; index < 4; index++) {
        controlPoints[index][0] = points[keyIndex + index].pos.x;
        controlPoints[index][1] = points[keyIndex + index].pos.y;
        controlPoints[index][2] = points[keyIndex + index].pos.z;
        controlPoints[index][3] = points[keyIndex + index].cameraRoll;
        controlPoints[index][4] = points[keyIndex + index].viewAngle;
    }

    CutsceneSpline_Interpolate(progress, position, roll, fov, controlPoints[0], controlPoints[1], controlPoints[2],
                               controlPoints[3]);

    if (points[*keyFrame + 1].nextPointFrame != 0) {
        speedToNext = 1.0f / points[*keyFrame + 1].nextPointFrame;
    }

    if (points[*keyFrame + 2].nextPointFrame != 0) {
        speedAfterNext = 1.0f / points[*keyFrame + 2].nextPointFrame;
    }
    frameAdvance = (*curFrame * (speedAfterNext - speedToNext)) + speedToNext;
    if (frameAdvance < 0.0f) {
        frameAdvance = 0;
    }
    *curFrame += frameAdvance;
    if (*curFrame >= 1) {
        if (points[++*keyFrame + 3].continueFlag == CS_CAM_STOP) {
            *keyFrame = 0;
            isFinished = true;
        }
        *curFrame -= 1;
    }

    return isFinished;
}
