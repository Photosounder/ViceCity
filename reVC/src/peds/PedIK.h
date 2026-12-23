#pragma once
#include "common.h"
#include "AnimBlendClumpData.h"
#include "PedIKData.h"

//+ rouz edit (Claude)
// CPedIK's implementation, in PedIK.c
extern LimbMovementInfo PedIK_ms_torsoInfo;
extern LimbMovementInfo PedIK_ms_headInfo;
extern LimbMovementInfo PedIK_ms_headRestoreInfo;
extern LimbMovementInfo PedIK_ms_upperArmInfo;
extern LimbMovementInfo PedIK_ms_lowerArmInfo;
void PedIK_Init(CPedIKData *ik, CPed *ped);
bool PedIK_PointGunInDirection(CPedIKData *ik, float targetYaw, float targetPitch);
bool PedIK_PointGunInDirectionUsingArm(CPedIKData *ik, float targetYaw, float targetPitch);
bool PedIK_PointGunAtPosition(CPedIKData *ik, const CVector *position);
void PedIK_GetComponentPosition(CPedIKData *ik, RwV3d *pos, uint32 node);
void PedIK_RotateTorso(CPedIKData *ik, AnimBlendFrameData *node, LimbOrientation *limb, bool changeRoll);
void PedIK_ExtractYawAndPitchLocalM(RwMatrix *mat, float *yaw, float *pitch);
void PedIK_ExtractYawAndPitchLocalSkinned(AnimBlendFrameData *node, float *yaw, float *pitch);
void PedIK_ExtractYawAndPitchWorldM(RwMatrix *mat, float *yaw, float *pitch);
bool PedIK_RestoreGunPosn(CPedIKData *ik);
bool PedIK_LookInDirection(CPedIKData *ik, float targetYaw, float targetPitch);
bool PedIK_LookAtPosition(CPedIKData *ik, const CVector *pos);
bool PedIK_RestoreLookAt(CPedIKData *ik);

//- rouz edit (Claude)

VALIDATE_SIZE(CPedIK, 0x28);
