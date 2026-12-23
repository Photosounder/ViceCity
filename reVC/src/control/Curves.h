//+ rouz edit (ChatGPT)
#pragma once
#include <stdint.h>
#include "config.h"
typedef struct CurvesVector { float x, y, z; } CurvesVector;
float Curves_CalcSpeedScaleFactor(CurvesVector pPoint1, CurvesVector pPoint2, float dir1X, float dir1Y, float dir2X, float dir2Y);
void Curves_CalcCurvePoint(CurvesVector pPos1, CurvesVector pPos2, CurvesVector pDir1, CurvesVector pDir2, float between, int32_t timeOnCurve, CurvesVector *pOutPos, CurvesVector *pOutDir);
//- rouz edit (ChatGPT)
