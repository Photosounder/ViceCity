//+ rouz edit (ChatGPT)
#pragma once
typedef struct CAnimBlendClumpData CAnimBlendClumpData;
#include "AnimBlendFrameUpdate.h"
#include "Quaternion.h"
typedef struct FrameUpdateVector2Out {float *x,*y;} FrameUpdateVector2Out;
typedef struct FrameUpdateQuaternionOut {float *x,*y,*z,*w;} FrameUpdateQuaternionOut;
void *FrameUpdate_HostFrameMatrix(AnimBlendFrameData *frame);
void FrameUpdate_HostMatrixIdentity(void *matrix);
void FrameUpdate_HostMatrixUpdate(void *matrix);
QuaternionMatrixOut FrameUpdate_HostMatrixRotation(void *matrix);
KeyFrameVectorOut FrameUpdate_HostMatrixPosition(void *matrix);
FrameUpdateQuaternionOut FrameUpdate_HostPoseRotation(void *pose);
KeyFrameVectorOut FrameUpdate_HostPoseTranslation(void *pose);
FrameUpdateVector2Out FrameUpdate_HostVelocity2d(struct CAnimBlendClumpData *owner);
KeyFrameVectorOut FrameUpdate_HostVelocity3d(struct CAnimBlendClumpData *owner);
//- rouz edit (ChatGPT)
