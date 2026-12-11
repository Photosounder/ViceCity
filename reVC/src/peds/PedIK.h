#pragma once
#include "common.h"
#include "AnimBlendClumpData.h"
#include "PedIKData.h"



//+ rouz edit (Claude)
// CPedIK's implementation, in PedIK.c
#ifdef __cplusplus
extern "C" {
#endif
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
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
class CPedIK : public CPedIKData
{
public:
	enum {
		GUN_POINTED_SUCCESSFULLY = PEDIK_GUN_POINTED_SUCCESSFULLY,
		LOOKAROUND_HEAD_ONLY = PEDIK_LOOKAROUND_HEAD_ONLY,
		AIMS_WITH_ARM = PEDIK_AIMS_WITH_ARM,
	};

	CPedIK(void) {}	// the CPed constructor assigns the real value
	CPedIK(CPed *ped) { PedIK_Init(this, ped); }
	bool PointGunInDirection(float targetYaw, float targetPitch) { return PedIK_PointGunInDirection(this, targetYaw, targetPitch); }
	bool PointGunInDirectionUsingArm(float targetYaw, float targetPitch) { return PedIK_PointGunInDirectionUsingArm(this, targetYaw, targetPitch); }
	bool PointGunAtPosition(CVector const& position) { return PedIK_PointGunAtPosition(this, &position); }
	void GetComponentPosition(RwV3d &pos, uint32 node) { PedIK_GetComponentPosition(this, &pos, node); }
	void RotateTorso(AnimBlendFrameData* animBlend, LimbOrientation* limb, bool changeRoll) { PedIK_RotateTorso(this, animBlend, limb, changeRoll); }
	void ExtractYawAndPitchLocal(RwMatrix *mat, float *yaw, float *pitch) { PedIK_ExtractYawAndPitchLocalM(mat, yaw, pitch); }
	void ExtractYawAndPitchLocalSkinned(AnimBlendFrameData *node, float *yaw, float *pitch) { PedIK_ExtractYawAndPitchLocalSkinned(node, yaw, pitch); }
	void ExtractYawAndPitchWorld(RwMatrix *mat, float *yaw, float *pitch) { PedIK_ExtractYawAndPitchWorldM(mat, yaw, pitch); }
	bool RestoreGunPosn(void) { return PedIK_RestoreGunPosn(this); }
	bool LookInDirection(float targetYaw, float targetPitch) { return PedIK_LookInDirection(this, targetYaw, targetPitch); }
	bool LookAtPosition(CVector const& pos) { return PedIK_LookAtPosition(this, &pos); }
	bool RestoreLookAt(void) { return PedIK_RestoreLookAt(this); }
};
#endif
//- rouz edit (Claude)

VALIDATE_SIZE(CPedIK, 0x28);
