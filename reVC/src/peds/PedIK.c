//+ rouz edit (Claude)
// Ped inverse kinematics: looking around and pointing guns, in C
#include "common.h"
#include <rphanim.h>
#include <rtquat.h>
#include "AnimBlendFrameData_native.h"

#include "Bones.h"
#include "PedIK.h"
#include "PedIKLogic.h"
#include "Physical.h"
#include "EntityLayout.h"
#include "General.h"
#include "RwHelper.h"
#include "WeaponType.h"

#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PEDD(p) (&((CPedStruct*)ENTCHK(p, ENTCHK_PED))->ped) // rouz edit (Claude)
#define PEDMAT(p) (&Entity_GetPlaceable((CEntity*)(p))->m_matrix)

LimbMovementInfo PedIK_ms_torsoInfo = { DEGTORAD(50.0f), DEGTORAD(-50.0f), DEGTORAD(8.0f), DEGTORAD(45.0f), DEGTORAD(-45.0f), DEGTORAD(5.0f) };
LimbMovementInfo PedIK_ms_headInfo = { DEGTORAD(90.0f), DEGTORAD(-90.0f), DEGTORAD(15.0f), DEGTORAD(45.0f), DEGTORAD(-45.0f), DEGTORAD(8.0f) };
LimbMovementInfo PedIK_ms_headRestoreInfo = { DEGTORAD(90.0f), DEGTORAD(-90.0f), DEGTORAD(10.0f), DEGTORAD(45.0f), DEGTORAD(-45.0f), DEGTORAD(5.0f) };
LimbMovementInfo PedIK_ms_upperArmInfo = { DEGTORAD(5.0f), DEGTORAD(-120.0f), DEGTORAD(20.0f), DEGTORAD(70.0f), DEGTORAD(-70.0f), DEGTORAD(20.0f) };
LimbMovementInfo PedIK_ms_lowerArmInfo = { DEGTORAD(60.0f), DEGTORAD(0.0f), DEGTORAD(15.0f), DEGTORAD(90.0f), DEGTORAD(-90.0f), DEGTORAD(10.0f) };

const RwV3d XaxisIK = { 1.0f, 0.0f, 0.0f};
const RwV3d YaxisIK = { 0.0f, 1.0f, 0.0f};
const RwV3d ZaxisIK = { 0.0f, 0.0f, 1.0f};

void
PedIK_Init(CPedIKData *ik, CPed *ped)
{
	assert(ped != NULL);
	ik->m_ped = ped;
	ik->m_flags = 0;
	ik->m_headOrient.yaw = 0.0f;
	ik->m_headOrient.pitch = 0.0f;
	ik->m_torsoOrient.yaw = 0.0f;
	ik->m_torsoOrient.pitch = 0.0f;
	ik->m_upperArmOrient.yaw = 0.0f;
	ik->m_upperArmOrient.pitch = 0.0f;
	ik->m_lowerArmOrient.yaw = 0.0f;
	ik->m_lowerArmOrient.pitch = 0.0f;
}

static RpHAnimHierarchy *
PedHierarchy(CPed *ped)
{
	return (RpHAnimHierarchy*)GetAnimHierarchyFromSkinClump(Entity_GetData((CEntity*)ped)->m_rwObject);
}

static RwMatrix *
GetBoneMatrix(CPed *ped, int32 bone)
{
	RpHAnimHierarchy *hier = PedHierarchy(ped);
	int idx = RpHAnimIDGetIndex(hier, bone);
	RwMatrix *mats = RpHAnimHierarchyGetMatrixArray(hier);
	return &mats[idx];
}

static RwMatrix *
GetComponentMatrix(CPed *ped, int32 node)
{
	return GetBoneMatrix(ped, PEDD(ped)->m_pFrames[node]->nodeID);
}

static RtQuat *
FrameQuat(CPed *ped, int32 node)
{
	return &AnimBlendFrame_GetHAnim(PEDD(ped)->m_pFrames[node])->q;
}

static LimbMoveStatus
MoveLimb(LimbOrientation *limb, float targetYaw, float targetPitch, LimbMovementInfo *moveInfo)
{
	// Delegate to the C implementation
	return (LimbMoveStatus)PedIK_MoveLimb(limb, targetYaw, targetPitch, moveInfo);
}

void
PedIK_RotateTorso(CPedIKData *ik, AnimBlendFrameData *node, LimbOrientation *limb, bool changeRoll)
{
	RtQuat *q = &AnimBlendFrame_GetHAnim(node)->q;
	RtQuatRotate(q, &XaxisIK, RADTODEG(limb->yaw), rwCOMBINEREPLACE);
	RtQuatRotate(q, &ZaxisIK, RADTODEG(limb->pitch), rwCOMBINEPRECONCAT);
	PEDD(ik->m_ped)->bDontAcceptIKLookAts = true;
}

void
PedIK_GetComponentPosition(CPedIKData *ik, RwV3d *pos, uint32 node)
{
	*pos = GetComponentMatrix(ik->m_ped, node)->pos;
}

bool
PedIK_RestoreGunPosn(CPedIKData *ik)
{
	LimbMoveStatus limbStatus = MoveLimb(&ik->m_torsoOrient, 0.0f, 0.0f, &PedIK_ms_torsoInfo);
	PedIK_RotateTorso(ik, PEDD(ik->m_ped)->m_pFrames[PED_MID], &ik->m_torsoOrient, false);
	return limbStatus == ANGLES_SET_EXACTLY;
}

bool
PedIK_LookInDirection(CPedIKData *ik, float targetYaw, float targetPitch)
{
	bool success = true;
	float yaw, pitch, up, headYaw, headPitch;
	CPed *ped = ik->m_ped;
	RwMatrix *m;
	LimbMoveStatus headStatus;
	RtQuat *q;

	// Take the head over from the animation, starting from its current orientation
	if (!(PEDD(ped)->m_pFrames[PED_HEAD]->flag & ANIM_FRAME_IGNORE_ROTATION)) {
		PEDD(ped)->m_pFrames[PED_HEAD]->flag |= ANIM_FRAME_IGNORE_ROTATION;
		m = GetComponentMatrix(ped, PED_NECK);
		ik->m_headOrient.yaw = Atan2(-m->at.y, -m->at.x);
		ik->m_headOrient.yaw -= PEDD(ped)->m_fRotationCur;
		ik->m_headOrient.yaw = General_LimitRadianAngle(ik->m_headOrient.yaw);
		up = Clamp(m->up.z, -1.0f, 1.0f);
		// Delegate the pitch to the C implementation
		ik->m_headOrient.pitch = PedIK_PitchFromUp(-up);
	}

	// parent of head is neck
	m = GetComponentMatrix(ped, PED_NECK);
	yaw = General_LimitRadianAngle(Atan2(-m->at.y, -m->at.x));
	up = Clamp(m->up.z, -1.0f, 1.0f);
	// Delegate the pitch to the C implementation
	pitch = PedIK_PitchFromUp(-up);
	headYaw = General_LimitRadianAngle(targetYaw - (yaw + ik->m_torsoOrient.yaw));
	headPitch = General_LimitRadianAngle(targetPitch - pitch) * Cos(General_MinFloat(Abs(headYaw), HALFPI));

	headStatus = MoveLimb(&ik->m_headOrient, headYaw, headPitch, &PedIK_ms_headInfo);
	if (headStatus == ANGLES_SET_TO_MAX)
		success = false;

	if (headStatus != ANGLES_SET_EXACTLY && !(ik->m_flags & PEDIK_LOOKAROUND_HEAD_ONLY))
		if (MoveLimb(&ik->m_torsoOrient, General_LimitRadianAngle(targetYaw-PEDD(ped)->m_fRotationCur), targetPitch, &PedIK_ms_torsoInfo))
			success = true;

	// This was RotateHead
	q = FrameQuat(ped, PED_HEAD);
	RtQuatRotate(q, &ZaxisIK, RADTODEG(ik->m_headOrient.pitch), rwCOMBINEREPLACE);
	RtQuatRotate(q, &XaxisIK, RADTODEG(ik->m_headOrient.yaw), rwCOMBINEPRECONCAT);
	PEDD(ped)->bDontAcceptIKLookAts = true;

	if (!(ik->m_flags & PEDIK_LOOKAROUND_HEAD_ONLY))
		PedIK_RotateTorso(ik, PEDD(ped)->m_pFrames[PED_MID], &ik->m_torsoOrient, false);
	return success;
}

bool
PedIK_LookAtPosition(CPedIKData *ik, const CVector *pos)
{
	const CMatrixData *pm = PEDMAT(ik->m_ped);
	RwV3d *pedpos = &GetComponentMatrix(ik->m_ped, PED_MID)->pos;
	float dx, dy, yawToFace, pitchToFace;
	yawToFace = General_GetRadianAngleBetweenPoints(
		pos->x, pos->y,
		pedpos->x, pedpos->y);

	dx = pm->px - pos->x;
	dy = pm->py - pos->y;
	pitchToFace = General_GetRadianAngleBetweenPoints(
		// BUG? not using pedpos here
		pos->z, Sqrt(dx*dx + dy*dy),
		pedpos->z, 0.0f);

	return PedIK_LookInDirection(ik, yawToFace, pitchToFace);
}

bool
PedIK_PointGunInDirection(CPedIKData *ik, float targetYaw, float targetPitch)
{
	bool result = true;
	bool armPointedToGun = false;
	CPed *ped = ik->m_ped;
	const CMatrixData *pm = PEDMAT(ped);
	RwMatrix *m;
	RwV3d axis = { 0.0f, 0.0f, 0.0f };
	float axisangle;
	RtQuat *q;

	targetYaw = General_LimitRadianAngle(targetYaw - Atan2(-pm->fx, pm->fy));
	ik->m_flags &= ~PEDIK_GUN_POINTED_SUCCESSFULLY;
	ik->m_flags |= PEDIK_LOOKAROUND_HEAD_ONLY;
	if (ik->m_flags & PEDIK_AIMS_WITH_ARM) {
		armPointedToGun = PedIK_PointGunInDirectionUsingArm(ik, targetYaw, targetPitch);
		targetYaw = General_LimitRadianAngle(targetYaw - (ik->m_upperArmOrient.yaw + ik->m_lowerArmOrient.yaw));
	}
	if (armPointedToGun) {
		if (ik->m_flags & PEDIK_AIMS_WITH_ARM && ik->m_torsoOrient.yaw * ik->m_upperArmOrient.yaw < 0.0f)
			MoveLimb(&ik->m_torsoOrient, 0.0f, ik->m_torsoOrient.pitch, &PedIK_ms_torsoInfo);
	} else {
		// Unused code
		RwMatrix *matrix;
		float yaw, pitch;
		LimbMoveStatus status;
		matrix = RwMatrixCreate();
		*matrix = *GetComponentMatrix(ped, PED_CLAVICLER);
		PedIK_ExtractYawAndPitchWorldM(matrix, &yaw, &pitch);
		RwMatrixDestroy(matrix);

		if(ik->m_flags & PEDIK_AIMS_WITH_ARM){
			// Delegate the pitch of the torso to the C implementation
			targetPitch = PedIK_ArmAimPitch(targetPitch, targetYaw);
		}
		status = MoveLimb(&ik->m_torsoOrient, targetYaw, targetPitch, &PedIK_ms_torsoInfo);
		if (status == ANGLES_SET_TO_MAX)
			result = false;
		else if (status == ANGLES_SET_EXACTLY)
			ik->m_flags |= PEDIK_GUN_POINTED_SUCCESSFULLY;
	}

	// Game uses index 2 directly, which happens to be identical to BONE_spine
#ifdef FIX_BUGS
	m = GetBoneMatrix(ped, BONE_spine);
#else
	m = &RpHAnimHierarchyGetMatrixArray(PedHierarchy(ped))[2];
#endif
	axisangle = -General_LimitRadianAngle(Atan2(-m->at.y, -m->at.x) - PEDD(ped)->m_fRotationCur);
	axis.y = -Sin(axisangle);
	axis.z = Cos(axisangle);

	// this was RotateTorso
	q = FrameQuat(ped, PED_MID);
	RtQuatRotate(q, &axis, RADTODEG(ik->m_torsoOrient.pitch), rwCOMBINEPOSTCONCAT);
	RtQuatRotate(q, &XaxisIK, RADTODEG(ik->m_torsoOrient.yaw), rwCOMBINEPOSTCONCAT);
	PEDD(ped)->bDontAcceptIKLookAts = true;

	return result;
}

bool
PedIK_PointGunInDirectionUsingArm(CPedIKData *ik, float targetYaw, float targetPitch)
{
	bool result = false;
	CPed *ped = ik->m_ped;
	RwMatrix *matrix;
	float yaw, pitch;
	float uaRoll = 45.0f;
	float handRoll = 30.0f;
	float uaYaw, uaPitch;
	LimbMoveStatus uaStatus;
	RtQuat *q;

	matrix = GetComponentMatrix(ped, PED_CLAVICLER);
	yaw = General_LimitRadianAngle(Atan2(matrix->right.y, matrix->right.x) - PEDD(ped)->m_fRotationCur);
	// Delegate the pitch to the C implementation
	pitch = PedIK_PitchFromUp(matrix->up.z);

	uaYaw = General_LimitRadianAngle(targetYaw - yaw - DEGTORAD(15.0f));
	uaPitch = General_LimitRadianAngle(targetPitch - pitch + DEGTORAD(10.0f));
	uaStatus = MoveLimb(&ik->m_upperArmOrient, uaYaw, uaPitch, &PedIK_ms_upperArmInfo);
	if (uaStatus == ANGLES_SET_EXACTLY) {
		ik->m_flags |= PEDIK_GUN_POINTED_SUCCESSFULLY;
		result = true;
	}

	// Bend the forearm for what the upper arm could not reach
	if (uaStatus == ANGLES_SET_TO_MAX) {
		float laYaw = uaYaw - ik->m_upperArmOrient.yaw;
		LimbMoveStatus laStatus;
		if (laYaw > 0.0f){
			float rollReduce = laYaw/DEGTORAD(30.0f);
			// Delegate the kept fraction of the roll to the C implementation
			float rollKept = PedIK_RollKept(rollReduce);
			uaRoll *= rollKept;
			handRoll *= rollKept;

			laYaw *= 1.9f;
			laStatus = MoveLimb(&ik->m_lowerArmOrient, laYaw, 0.0f, &PedIK_ms_lowerArmInfo);

			// some unused statics here
			// Delegate the pitch of the upper arm to the C implementation
			ik->m_upperArmOrient.pitch = PedIK_UpperArmPitch(PedIK_ms_upperArmInfo.maxPitch, ik->m_lowerArmOrient.yaw, ik->m_upperArmOrient.yaw, ik->m_upperArmOrient.pitch);
		}else
			laStatus = MoveLimb(&ik->m_lowerArmOrient, laYaw, 0.0f, &PedIK_ms_lowerArmInfo);

		if (laStatus == ANGLES_SET_EXACTLY) {
			ik->m_flags |= PEDIK_GUN_POINTED_SUCCESSFULLY;
			result = true;
		}

		// game does this stupidly by going through the clump extension...
		q = FrameQuat(ped, PED_FOREARMR);
		RtQuatRotate(q, &ZaxisIK, -RADTODEG(ik->m_lowerArmOrient.yaw), rwCOMBINEREPLACE);
		RtQuatRotate(q, &XaxisIK, -RADTODEG(ik->m_lowerArmOrient.pitch), rwCOMBINEPOSTCONCAT);
		PEDD(ped)->bDontAcceptIKLookAts = true;
	}

	q = FrameQuat(ped, PED_UPPERARMR);
	RtQuatRotate(q, &XaxisIK, uaRoll, rwCOMBINEREPLACE);
	RtQuatRotate(q, &YaxisIK, -RADTODEG(ik->m_upperArmOrient.pitch), rwCOMBINEPOSTCONCAT);
	RtQuatRotate(q, &ZaxisIK, -RADTODEG(ik->m_upperArmOrient.yaw+HALFPI), rwCOMBINEPOSTCONCAT);
	PEDD(ped)->bDontAcceptIKLookAts = true;

	q = FrameQuat(ped, PED_HANDR);
	RtQuatRotate(q, &XaxisIK, handRoll, rwCOMBINEPRECONCAT);

	return result;
}

bool
PedIK_PointGunAtPosition(CPedIKData *ik, const CVector *position)
{
	CPedData *pd = PEDD(ik->m_ped);
	const CMatrixData *pm = PEDMAT(ik->m_ped);
	CVector startPoint;
	int32 weaponType = pd->m_weapons[pd->m_currentWeapon].m_eWeaponType;
	float dx, dy;

	// Shotguns aim from the ped position, other guns from the shoulder height
	if (weaponType == WEAPONTYPE_SPAS12_SHOTGUN || weaponType == WEAPONTYPE_STUBBY_SHOTGUN) {
		startPoint.x = pm->px;
		startPoint.y = pm->py;
		startPoint.z = pm->pz;
	} else {
		RwV3d armPos;
		PedIK_GetComponentPosition(ik, &armPos, PED_UPPERARMR);
		startPoint.x = pm->px;
		startPoint.y = pm->py;
		startPoint.z = armPos.z;
	}

	dx = pm->px - position->x;
	dy = pm->py - position->y;
	return PedIK_PointGunInDirection(ik,
		General_GetRadianAngleBetweenPoints(position->x, position->y, startPoint.x, startPoint.y),
		General_GetRadianAngleBetweenPoints(position->z, Sqrt(dx*dx + dy*dy), startPoint.z, 0.0f));
}

bool
PedIK_RestoreLookAt(CPedIKData *ik)
{
	bool result = false;
	float yaw, pitch;
	CPed *ped = ik->m_ped;
	RtQuat *q;

	if (PEDD(ped)->m_pFrames[PED_HEAD]->flag & ANIM_FRAME_IGNORE_ROTATION) {
		PEDD(ped)->m_pFrames[PED_HEAD]->flag &= (~ANIM_FRAME_IGNORE_ROTATION);
	} else {
		PedIK_ExtractYawAndPitchLocalSkinned(PEDD(ped)->m_pFrames[PED_HEAD], &yaw, &pitch);
		if (MoveLimb(&ik->m_headOrient, yaw, pitch, &PedIK_ms_headRestoreInfo) == ANGLES_SET_EXACTLY)
			result = true;
	}

	// This was RotateHead
	q = FrameQuat(ped, PED_HEAD);
	RtQuatRotate(q, &XaxisIK, RADTODEG(ik->m_headOrient.yaw), rwCOMBINEREPLACE);
	RtQuatRotate(q, &ZaxisIK, RADTODEG(ik->m_headOrient.pitch), rwCOMBINEPRECONCAT);
	PEDD(ped)->bDontAcceptIKLookAts = true;

	if (!(ik->m_flags & PEDIK_LOOKAROUND_HEAD_ONLY))
		MoveLimb(&ik->m_torsoOrient, 0.0f, 0.0f, &PedIK_ms_torsoInfo);
	if (!(ik->m_flags & PEDIK_LOOKAROUND_HEAD_ONLY))
		PedIK_RotateTorso(ik, PEDD(ped)->m_pFrames[PED_MID], &ik->m_torsoOrient, false);
	return result;
}

void
PedIK_ExtractYawAndPitchWorldM(RwMatrix *mat, float *yaw, float *pitch)
{
	// Delegate to the C implementation
	float r[3] = {mat->right.x, mat->right.y, mat->right.z};
	float u[3] = {mat->up.x, mat->up.y, mat->up.z};
	float a[3] = {mat->at.x, mat->at.y, mat->at.z};
	PedIK_ExtractYawAndPitchWorld(r, u, a, yaw, pitch);
}

void
PedIK_ExtractYawAndPitchLocalM(RwMatrix *mat, float *yaw, float *pitch)
{
	// Delegate to the C implementation
	PedIK_ExtractYawAndPitchLocal((const CVector*)&mat->right, (const CVector*)&mat->up, (const CVector*)&mat->at, yaw, pitch);
}

void
PedIK_ExtractYawAndPitchLocalSkinned(AnimBlendFrameData *node, float *yaw, float *pitch)
{
	RwMatrix *mat = RwMatrixCreate();
	RtQuatConvertToMatrix(&AnimBlendFrame_GetHAnim(node)->q, mat);
	PedIK_ExtractYawAndPitchLocalM(mat, yaw, pitch);
	RwMatrixDestroy(mat);
}
//- rouz edit (Claude)
