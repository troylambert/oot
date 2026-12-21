#ifndef CUTSCENE_SPLINE_H
#define CUTSCENE_SPLINE_H

#include "ultra64.h"
#include "z_math.h"

union CutsceneCameraPoint;

void CutsceneSpline_Interpolate(f32 progress, Vec3f* position, f32* roll, f32* viewAngle, f32* controlPoint0,
                                f32* controlPoint1, f32* controlPoint2, f32* controlPoint3);
s32 CutsceneSpline_Update(Vec3f* position, f32* roll, f32* fov, union CutsceneCameraPoint* points, s16* keyFrame,
                          f32* curFrame);

#endif
