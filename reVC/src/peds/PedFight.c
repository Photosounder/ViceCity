//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#include "common.h"
#include "AnimBlendFrameData_native.h"
#include "CollisionVector_native.h"
#include "ColSphere_native.h"

#include "main.h"
#include "RpAnimBlend.h"
#include "AnimBlendClumpData.h"
#include "AnimBlendAssociation.h"
#include "Camera.h"
#include "CarCtrl.h"
#include "Darkel.h"
#include "DMAudio.h"
#include "FileMgr.h"
#include "General.h"
#include "Object.h"
#include "Pad.h"
#include "Particle.h"
#include "Ped.h"
#include "PedLogic.h"
#include "PedFightLogic.h"
#include "PlayerPed.h"
#include "Stats.h"
#include "TempColModels.h"
#include "VisibilityPlugins.h"
#include "Vehicle.h"
#include "Automobile.h"
#include "WaterLevel.h"
#include "World.h"
#include "Bike.h"
#include "Glass.h"
#include "SpecialFX.h"

//+ rouz edit (Claude)
#include "PlayerInfo.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "EntityLogic.h"
#include "PhysicalLayout.h"
#include "Physical.h"
#include "AutomobileLayout.h"
#include "VehicleModelInfo.h"
#include "BaseModelInfo.h"
#include "PedModelInfo.h"
#include "ColModel.h"
#include "VectorMath.h"
#include "MatrixMath.h"
#include "Weapon.h"
#include "WeaponInfo.h"
#include "PedIK.h"
#include "ObjectState.h"
#include "Pools.h"
#include "Timer.h"
#include "Game.h"
#include "BikeLayout.h"
#include "HandlingMgr.h"
#include "Events.h"

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define AUTO(e) (&((CAutomobileStruct*)ENTCHK(e, ENTCHK_AUTO))->automobile) // rouz edit (Claude)
#define OBJ(e) (&((CObjectStruct*)ENTCHK(e, ENTCHK_OBJ))->object) // rouz edit (Claude)
#define MOVESPEED(e) (*(CVector*)&PHYS(e)->m_vecMoveSpeed)
#define TURNSPEED(e) (*(CVector*)&PHYS(e)->m_vecTurnSpeed)
#define VMI(e) ((VehicleModelInfoC*)ModelRegistry_Get(ENT(e)->m_modelIndex))
#define CLUMP(e) ((RpClump*)ENT(e)->m_rwObject)
#define ONGROUND(e) (PED(e)->m_nPedState == PED_FALL || PED(e)->m_nPedState == PED_DIE || PED(e)->m_nPedState == PED_DEAD)
#define ONGROUNDORGETTINGUP(e) (ONGROUND(e) || PED(e)->m_nPedState == PED_GETUP)
#define PLAYER(e) ((CPlayerPedData*)((CPedStruct*)ENTCHK(e, ENTCHK_PLAYER) + 1)) // rouz edit (Claude)
#define BIKE(e) (&((CBikeStruct*)ENTCHK(e, ENTCHK_BIKE))->bike) // rouz edit (Claude)
#define PV3(f) (*(CVector*)&(f))
#define PV2(f) (*(CVector2D*)&(f))

// Small vector helpers standing in for the CVector and CVector2D operators
static CVector V3(float x, float y, float z) { CVector v = { x, y, z }; return v; }
static CVector2D V2(float x, float y) { CVector2D v = { x, y }; return v; }
static CVector2D V2Of(CVector a) { return V2(a.x, a.y); }
static CVector VAdd(CVector a, CVector b) { return V3(a.x+b.x, a.y+b.y, a.z+b.z); }
static CVector VSub(CVector a, CVector b) { return V3(a.x-b.x, a.y-b.y, a.z-b.z); }
static CVector VScale(CVector a, float s) { return V3(a.x*s, a.y*s, a.z*s); }
static CVector VNeg(CVector a) { return V3(-a.x, -a.y, -a.z); }
static float VDot(CVector a, CVector b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
static float VMagSqr(CVector a) { return VDot(a, a); }
static float VMag(CVector a) { return Sqrt(VMagSqr(a)); }
static float VMag2D(CVector a) { return Sqrt(a.x*a.x + a.y*a.y); }
static float VMagSqr2D(CVector a) { return a.x*a.x + a.y*a.y; }
static CVector VCross(CVector a, CVector b) { return V3(a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x); }
static CVector2D V2Add(CVector2D a, CVector2D b) { return V2(a.x+b.x, a.y+b.y); }
static CVector2D V2Sub(CVector2D a, CVector2D b) { return V2(a.x-b.x, a.y-b.y); }
static CVector2D V2Scale(CVector2D a, float s) { return V2(a.x*s, a.y*s); }
static float V2MagSqr(CVector2D a) { return a.x*a.x + a.y*a.y; }
static float V2Mag(CVector2D a) { return Sqrt(V2MagSqr(a)); }

// CVector::Normalise
static CVector
VNormalise(CVector a)
{
	float sq = VMagSqr(a);
	if(sq > 0.0f)
		return VScale(a, RecipSqrt(sq));
	return V3(1.0f, a.y, a.z);
}

// CVector2D::Normalise
static CVector2D
V2Normalise(CVector2D a)
{
	float sq = V2MagSqr(a);
	if(sq > 0.0f)
		return V2Scale(a, RecipSqrt(sq));
	return V2(1.0f, a.y);
}

// CVector2D::Heading
static float V2Heading(CVector2D a) { return Atan2(-a.x, a.y); }

// CVector::Heading
static float VHeading(CVector a) { return Atan2(-a.x, a.y); }

// CPlaceable::SetPosition
static void SetPos(void *e, CVector v) { CMatrix *m = MAT(e); m->px = v.x; m->py = v.y; m->pz = v.z; }

// The rows of an entity's matrix
static CVector Right(void *e) { CMatrix *m = MAT(e); return V3(m->rx, m->ry, m->rz); }
static CVector Forward(void *e) { CMatrix *m = MAT(e); return V3(m->fx, m->fy, m->fz); }
static CVector Up(void *e) { CMatrix *m = MAT(e); return V3(m->ux, m->uy, m->uz); }
static CVector EntityPos(void *e) { CMatrix *m = MAT(e); return V3(m->px, m->py, m->pz); }

// GetMatrix() * v, Multiply3x3(GetMatrix(), v) and a matrix times a vector
static CVector MatTimes(void *e, CVector v) { return VectorMath_MatrixTimesVector((const float (*)[4])MAT(e)->f, v); }
static CVector MatTimes3x3(void *e, CVector v) { return VectorMath_MatrixTimesVector3x3((const float (*)[4])MAT(e)->f, v); }

// CPhysical::ApplyMoveForce and ApplyTurnForce
static void MoveForce(void *e, CVector j) { Physical_ApplyMoveForce(PHYS(e), j.x, j.y, j.z); }
static void TurnForce(void *e, CVector j, CVector p) { Physical_ApplyTurnForce(Entity_GetPlaceable((CEntity*)e), PHYS(e), j.x, j.y, j.z, p.x, p.y, p.z); }

// The collision model of an entity, as CEntity::GetColModel
static CColModel *
EntityColModel(void *e)
{
	return (CColModel*)((CBaseModelInfoData*)ModelRegistry_Get(ENT(e)->m_modelIndex))->m_colModel;
}

// The centre of an entity's bounding sphere in the world, as CEntity::GetBoundCentre
static CVector
BoundCentre(void *e)
{
	float c[3];
	Entity_GetBoundCentre(Entity_GetPlaceable((CEntity*)e), ENT(e), c);
	return V3(c[0], c[1], c[2]);
}

// The current weapon of a ped, as CPed::GetWeapon
static CWeaponData *PedWeapon(void *p) { return (CWeaponData*)&PED(p)->m_weapons[PED(p)->m_currentWeapon]; }

// CPed::GetLocalDirection with a 2D vector
static int PedLocalDir(void *p, CVector2D v) { return Ped_GetLocalDirection((CEntity*)p, v.x, v.y); }

// CPed::GetNodePosition, the node's matrix applied to the origin
static CVector
NodePos(void *p, int32 node)
{
	CVector v = V3(0.0f, 0.0f, 0.0f);
	Ped_TransformToNode((CPed*)p, &v, node);
	return v;
}

// CPed::SetFindPathAndFlee with its walk argument
static void
FindPathAndFlee(void *p, CEntity *fleeFrom, int32 time, bool walk)
{
	Ped_SetFindPathAndFlee((CEntity*)p, fleeFrom, time);
	if (walk)
		Ped_SetMoveState((CEntity*)p, PEDMOVE_WALK);
}

// CParticle::AddParticle with the vectors passed by value
static CParticle *AddParticle(int32 type, CVector pos, CVector dir, CEntity *e, float size, int32 rotSpeed, int32 rot, int32 frame, int32 life) { return Particle_AddParticle(type, &pos, &dir, e, size, rotSpeed, rot, frame, life); }

// The collision vectors as CVector
static CVector CVOf(CollisionVector3 v) { return V3(v.x, v.y, v.z); }

// The animations a weapon uses, as the CPed statics of the same names
static AnimationId Get3rdFireAnim(CWeaponInfo *weapon) { return WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_COP3_RD) ? ANIM_WEAPON_FIRE_3RD : (AnimationId)0; }
static AnimationId GetPrimaryFireAnim(CWeaponInfo *weapon) { return WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_ANIMDETONATE) ? ANIM_STD_DETONATE : ANIM_WEAPON_FIRE; }
static AnimationId GetCrouchReloadAnim(CWeaponInfo *weapon) { return WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_RELOAD) ? ANIM_WEAPON_CROUCHRELOAD : (AnimationId)0; }
static AnimationId GetCrouchFireAnim(CWeaponInfo *weapon) { return WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_CROUCHFIRE) ? ANIM_WEAPON_CROUCHFIRE : (AnimationId)0; }
static AnimationId GetReloadAnim(CWeaponInfo *weapon) { return WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_RELOAD) ? ANIM_WEAPON_RELOAD : (AnimationId)0; }
static AnimationId GetFightIdleWithMeleeAnim(CWeaponInfo *weapon) { return WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_FIGHTMODE) ? ANIM_MELEE_IDLE_FIGHTMODE : (AnimationId)0; }
static AnimationId GetFinishingAttackAnim(CWeaponInfo *weapon) { return WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_FINISH_3RD) ? ANIM_MELEE_ATTACK_FINISH : (AnimationId)0; }
static AnimationId GetSecondFireAnim(CWeaponInfo *weapon) { return WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_USE_2ND) ? ANIM_WEAPON_FIRE_2ND : (AnimationId)0; }
static AnimationId GetMeleeStartAnim(CWeaponInfo *weapon) { return WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_PARTIALATTACK) ? ANIM_MELEE_ATTACK_START : (AnimationId)0; }
static AnimationId GetThrowAnim(CWeaponInfo *weapon) { return WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_THROW) ? ANIM_THROWABLE_START_THROW : (AnimationId)0; }

static AnimationId
GetFireAnimGround(CWeaponInfo *weapon, bool kickFloorIfNone)
{
	if (WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_GROUND_2ND))
		return ANIM_WEAPON_CROUCHFIRE;
	else if (WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_GROUND_3RD))
		return ANIM_WEAPON_FIRE_3RD;
	else if (kickFloorIfNone)
		return ANIM_STD_KICKGROUND;
	else
		return (AnimationId)0;
}

// The head check PedFightLogic_ChooseAttackAI calls back, formerly a lambda
static bool PedHeadNotAboveCB(void *context) { return !Ped_IsPedHeadAbovePos((CPed*)context, -0.3f); }

static AnimationId
GetFireAnimNotDucking(CPed *ped, CWeaponInfo *weapon)
{
	if (PED(ped)->m_nPedType == PEDTYPE_COP && WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_COP3_RD))
		return Get3rdFireAnim(weapon);
	else
		return GetPrimaryFireAnim(weapon);
}
//- rouz edit (Claude)


uint16 nPlayerInComboMove;
RpClump* flyingClumpTemp;

FightMove tFightMoves[NUM_FIGHTMOVES] =
{
  { ANIM_STD_NUM,  0.0f,  0.0f,  0.0f,  0.0f,  1.0f, HITLEVEL_NULL, 0, 0 },
  { ANIM_STD_PUNCH, 0.2f, 8.f/30.f, 0.0f, 0.3f, 1.0f, HITLEVEL_HIGH, 1, 0 },
  { ANIM_STD_FIGHT_IDLE,  0.0f,  0.0f,  0.0f,  0.0f,  1.0f, HITLEVEL_NULL, 0, 0 },
  { ANIM_STD_FIGHT_SHUFFLE_F,  0.0f,  0.0f,  0.0f,  0.0f,  1.0f, HITLEVEL_NULL, 0, 0 },
  { ANIM_STD_FIGHT_KNEE, 4.f/30.f, 0.2f, 0.0f, 0.6f, 1.0f, HITLEVEL_LOW, 2, 0 },
  { ANIM_STD_FIGHT_LHOOK, 8.f/30.f, 10.f/30.f, 0.0f, 0.4f, 1.0f, HITLEVEL_HIGH, 3, 0 },
  { ANIM_STD_FIGHT_JAB, 4.f/30.f, 0.2f, 0.0f, 0.7f, 1.0f, HITLEVEL_HIGH, 3, 0 },
  { ANIM_STD_FIGHT_PUNCH, 4.f/30.f, 7.f/30.f, 10.f/30.f, 0.4f, 1.0f, HITLEVEL_HIGH, 1, 0 },
  { ANIM_STD_FIGHT_LONGKICK, 8.f/30.f, 10.f/30.f, 0.0f, 0.5f, 1.0f, HITLEVEL_MEDIUM, 4, 0 },
  { ANIM_STD_FIGHT_ROUNDHOUSE, 8.f/30.f, 10.f/30.f, 0.0f,  0.6f, 1.0f, HITLEVEL_MEDIUM, 4, 0 },
  { ANIM_STD_FIGHT_KICK,  8.f/30.f,  10.f/30.f,  0.0f,  0.5f,  1.0f, HITLEVEL_HIGH, 2, 0 },
  { ANIM_STD_FIGHT_HEAD,  8.f/30.f,  10.f/30.f,  0.0f,  0.5f,  1.0f, HITLEVEL_MEDIUM, 2, 0 },
  { ANIM_STD_FIGHT_BKICK_L,  8.f/30.f,  10.f/30.f,  0.0f,  0.5f,  1.0f, HITLEVEL_LOW, 2, 0 },
  { ANIM_STD_FIGHT_BKICK_L,  8.f/30.f,  10.f/30.f,  0.0f,  0.5f,  1.0f, HITLEVEL_LOW, 2, 0 },
  { ANIM_STD_FIGHT_ELBOW_L,  8.f/30.f,  10.f/30.f,  0.0f,  0.5f,  1.0f, HITLEVEL_MEDIUM, 2, 0 },
  { ANIM_STD_FIGHT_BKICK_R,  8.f/30.f,  10.f/30.f,  0.0f,  0.5f,  1.0f, HITLEVEL_MEDIUM, 2, 0 },
  { ANIM_STD_FIGHT_ELBOW_R,  8.f/30.f,  10.f/30.f,  0.0f,  0.5f,  1.0f, HITLEVEL_HIGH, 2, 0 },
  { ANIM_STD_KICKGROUND, 10.f/30.f, 14.f/30.f, 0.0f, 0.4f, 1.0f, HITLEVEL_GROUND, 1, 0 },
  { ANIM_STD_HIT_FRONT,  0.0f,  0.0f,  0.0f,  0.0f,  1.0f, HITLEVEL_NULL, 0, 0 },
  { ANIM_STD_HIT_BACK,  0.0f,  0.0f,  0.0f,  0.0f,  1.0f, HITLEVEL_NULL, 0, 0 },
  { ANIM_STD_HIT_RIGHT,  0.0f,  0.0f,  0.0f,  0.0f,  1.0f, HITLEVEL_NULL, 0, 0 },
  { ANIM_STD_HIT_LEFT,  0.0f,  0.0f,  0.0f,  0.0f,  1.0f, HITLEVEL_NULL, 0, 0 },
  { ANIM_STD_HIT_BODYBLOW,  0.0f,  0.0f,  0.0f,  0.0f,  1.0f, HITLEVEL_NULL, 0, 0 },
  { ANIM_STD_HIT_CHEST,  0.0f,  0.0f,  0.0f,  0.0f,  1.0f, HITLEVEL_NULL, 0, 0 },
  { ANIM_STD_HIT_HEAD,  0.0f,  0.0f,  0.0f,  0.0f,  1.0f, HITLEVEL_NULL, 0, 0 },
  { ANIM_STD_HIT_WALK,  0.0f,  0.0f,  0.0f,  0.0f,  1.0f, HITLEVEL_NULL, 0, 0 },
  { ANIM_STD_HIT_FLOOR,  0.0f,  0.0f,  0.0f,  0.0f,  1.0f, HITLEVEL_NULL, 0, 0 },
  { ANIM_STD_HIT_BEHIND,  0.0f,  0.0f,  0.0f,  0.0f,  1.0f, HITLEVEL_NULL, 0, 0 },
  { ANIM_ATTACK_1, 4.f/30.f, 7.f/30.f, 10.f/30.f, 0.4f, 1.0f, HITLEVEL_HIGH, 1, 0 },
  { ANIM_ATTACK_2, 4.f/30.f, 7.f/30.f, 10.f/30.f, 0.4f, 1.0f, HITLEVEL_HIGH, 1, 0 },
  { ANIM_ATTACK_3, 4.f / 30.f, 7.f / 30.f, 10.f / 30.f, 0.4f, 1.0f, HITLEVEL_HIGH, 1, 0 },
  { ANIM_STD_FIGHT_2IDLE,  0.0f,  0.0f,  0.0f,  0.0f,  1.0f, HITLEVEL_NULL, 0, 0 }
};

static PedOnGroundState
CheckForPedsOnGroundToAttack(CPed *attacker, CPed **pedOnGround)
{
	PedOnGroundState stateToReturn;
	float angleToFace;
	CPed *currentPed = nil;
	PedState currentPedState;
	CPed *pedOnTheFloor = nil;
	CPed *deadPed = nil;
	CPed *pedBelow = nil;
	bool foundDead = false;
	bool foundOnTheFloor = false;
	bool foundBelow = false;
	float angleDiff;
	float distance;

	if (!Game_nastyGame)
		return NO_PED;

	for (int currentPedId = 0; currentPedId < PED(attacker)->m_numNearPeds; currentPedId++) {

		currentPed = PED(attacker)->m_nearPeds[currentPedId];

		CVector posDifference = VSub(EntityPos(currentPed), EntityPos(attacker)); // rouz edit (Claude)
		distance = VMag(posDifference);

		if (distance < 2.0f) {
			angleToFace = General_GetRadianAngleBetweenPoints(
				MAT(currentPed)->px, MAT(currentPed)->py,
				MAT(attacker)->px, MAT(attacker)->py);

			angleToFace = General_LimitRadianAngle(angleToFace);
			PED(attacker)->m_fRotationCur = General_LimitRadianAngle(PED(attacker)->m_fRotationCur);

			// Delegate the angle between the directions to the C implementation
			angleDiff = PedLogic_AngleDifference(angleToFace, PED(attacker)->m_fRotationCur);

			currentPedState = PED(currentPed)->m_nPedState;

			if (ONGROUNDORGETTINGUP(currentPed)) {
				if (distance < 2.0f && angleDiff < DEGTORAD(65.0f)) {
					if (currentPedState == PED_DEAD) {
						foundDead = 1;
						if (!deadPed)
							deadPed = currentPed;
					} else if (!Ped_IsPedHeadAbovePos((CPed*)currentPed, -0.6f)) {
						foundOnTheFloor = 1;
						if (!pedOnTheFloor)
							pedOnTheFloor = currentPed;
					}
				}
			} else if ((distance < 0.8f && angleDiff < DEGTORAD(75.0f))
						|| (distance < 1.3f && angleDiff < DEGTORAD(55.0f))
						|| (distance < 1.7f && angleDiff < DEGTORAD(35.0f))
						|| (distance < 2.0f && angleDiff < DEGTORAD(30.0f))) {

				// Either ped condition or below one was probably returning 4 early in development. See Ped_Fight((CPed*)ped).
				foundBelow = 1;
				pedBelow = currentPed;
				break;
			} else {
				if (angleDiff < DEGTORAD(75.0f)) {
					foundBelow = 1;
					if (!pedBelow)
						pedBelow = currentPed;
				}
			}
		}
	}

	if (foundOnTheFloor) {
		currentPed = pedOnTheFloor;
		stateToReturn = PED_ON_THE_FLOOR;
	} else if (foundDead) {
		currentPed = deadPed;
		stateToReturn = PED_DEAD_ON_THE_FLOOR;
	} else if (foundBelow) {
		currentPed = pedBelow;
		stateToReturn = PED_IN_FRONT_OF_ATTACKER;
	} else {
		currentPed = nil;
		stateToReturn = NO_PED;
	}

	if (pedOnGround)
		*pedOnGround = currentPed;

	return stateToReturn;
}

static CVector
NormalisedHorizontal(CVector v)
{
	CVector out;

	General_NormalisedHorizontal(&v, &out);
	return V3(out.x, out.y, out.z);
}

void
Ped_SetPointGunAt(CPed *ped, CEntity *to)
{
	if (to) {
		Ped_SetLookFlagEntity((CPed*)ped, (CEntity*)to, true, true);
		Ped_SetAimFlagEntity((CPed*)ped, (CEntity*)to);
		Ped_SetLookTimer((CPed*)ped, INT32_MAX);
	}

	CWeaponInfo* curWeapon = WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType);
	if (PED(ped)->m_nPedState == PED_AIM_GUN || (PED(ped)->bIsDucking && !Ped_IsPlayer((CEntity*)ped)) || PED(ped)->m_nWaitState == WAITSTATE_PLAYANIM_DUCK || curWeapon->m_AnimToPlay == ASSOCGRP_STD)
		return;

	if (PED(ped)->m_nPedState != PED_ATTACK)
		PedLogic_SetStoredState(PED(ped));

	Ped_SetPedState((CEntity*)ped, PED_AIM_GUN);
	PED(ped)->bIsPointingGunAt = true;
	Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);

	CAnimBlendAssociation *aimAssoc;

	if (PED(ped)->bCrouchWhenShooting && PED(ped)->bIsDucking && GetCrouchFireAnim(curWeapon)) {
		aimAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), GetCrouchFireAnim(curWeapon));
	} else {
		aimAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_WEAPON_FIRE);
	}

	if (!aimAssoc || aimAssoc->blendDelta < 0.0f) {
		if (PED(ped)->bCrouchWhenShooting && PED(ped)->bIsDucking && GetCrouchFireAnim(curWeapon)) {
			// Use the complete C animation manager at the original call boundary
			aimAssoc = AnimManager_BlendAnimation(CLUMP(ped), curWeapon->m_AnimToPlay, GetCrouchFireAnim(curWeapon), 4.0f);
		} else {
			// Use the complete C animation manager at the original call boundary
			aimAssoc = AnimManager_AddAnimation(CLUMP(ped), curWeapon->m_AnimToPlay, ANIM_WEAPON_FIRE);
		}

		aimAssoc->blendAmount = 0.0f;
		aimAssoc->blendDelta = 8.0f;
	}
	if (to && !Ped_IsPlayer((CEntity*)ped))
		Ped_Say((CEntity*)ped, SOUND_PED_ATTACK);
}

void
Ped_PointGunAt(CPed *ped)
{
	CWeaponInfo *weaponInfo = WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType);
	float animLoopStart = weaponInfo->m_fAnimLoopStart;
	CAnimBlendAssociation *weaponAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_WEAPON_FIRE);
	if (!weaponAssoc || weaponAssoc->blendDelta < 0.0f) {
		if (WeaponInfo_IsFlagSet(weaponInfo, WEAPONFLAG_CROUCHFIRE)) {
			weaponAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), GetCrouchFireAnim(weaponInfo));
			animLoopStart = weaponInfo->m_fAnim2LoopStart;
		}
	}

	if (weaponAssoc && weaponAssoc->currentTime > animLoopStart * 0.4f) {
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetCurrentTime(weaponAssoc,animLoopStart);
		weaponAssoc->flags &= ~ASSOC_RUNNING;

		if (PED(ped)->bIsDucking)
			PED(ped)->m_pedIK.m_flags &= ~PEDIK_AIMS_WITH_ARM;

		if (WeaponInfo_IsFlagSet(weaponInfo, WEAPONFLAG_CANAIM_WITHARM))
			PED(ped)->m_pedIK.m_flags |= PEDIK_AIMS_WITH_ARM;
		else
			PED(ped)->m_pedIK.m_flags &= ~PEDIK_AIMS_WITH_ARM;
	}
}

void
Ped_ClearPointGunAt(CPed *ped)
{
	CAnimBlendAssociation *animAssoc;
	CWeaponInfo *weaponInfo;

	Ped_ClearLookFlag((CPed*)ped);
	Ped_ClearAimFlag((CPed*)ped);
	PED(ped)->bIsPointingGunAt = false;
	if (PED(ped)->m_nPedState == PED_AIM_GUN || PED(ped)->m_nPedState == PED_ATTACK) {
		Ped_SetPedState((CEntity*)ped, PED_IDLE);
		Ped_RestorePreviousState((CPed*)ped);
	}
	weaponInfo = WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType);
	animAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_WEAPON_FIRE);
	if (!animAssoc || animAssoc->blendDelta < 0.0f) {
		if (WeaponInfo_IsFlagSet(weaponInfo, WEAPONFLAG_CROUCHFIRE)) {
			animAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), GetCrouchFireAnim(weaponInfo));
		}
	}
	if (animAssoc) {
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
		animAssoc->blendDelta = -4.0f;
	}
}

void
Ped_SetAttack(CPed *ped, CEntity *victim)
{
	CPed *victimPed = nil;
	CWeaponInfo *curWeapon = WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType);
	CAnimBlendAssociation *animAssoc;

	if (victim && (ENT(victim)->m_type == ENTITY_TYPE_PED))
		victimPed = (CPed*)victim;

	if (PED(ped)->m_attackTimer > (*Timer_GetTimeInMilliseconds()) || PED(ped)->m_nWaitState == WAITSTATE_SURPRISE || (PED(ped)->bIsDucking && !PED(ped)->bCrouchWhenShooting))
		return;

	if (WeaponInfo_IsFlagSet(curWeapon, WEAPONFLAG_RELOAD) &&
		(RpAnimBlendClumpGetAssociation(CLUMP(ped), GetReloadAnim(curWeapon)) || RpAnimBlendClumpGetAssociation(CLUMP(ped), GetCrouchReloadAnim(curWeapon)))) {
		if (!Ped_IsPlayer((CEntity*)ped) || PED(ped)->m_nPedState != PED_ATTACK || PLAYER(ped)->m_bHaveTargetSelected)
			PED(ped)->bIsAttacking = false;
		else
			PED(ped)->bIsAttacking = true;

		return;
	}

	if (PedWeapon(ped)->m_eWeaponType == WEAPONTYPE_UNARMED || WeaponInfo_IsFlagSet(curWeapon, WEAPONFLAG_FIGHTMODE) || PedWeapon(ped)->m_eWeaponType == WEAPONTYPE_BRASSKNUCKLE) {
		if (Ped_IsPlayer((CEntity*)ped) ||
			(PED(ped)->m_nPedState != PED_FIGHT && PED(ped)->m_nMoveState != PEDMOVE_NONE && PED(ped)->m_nMoveState != PEDMOVE_STILL
				&& !(PED(ped)->m_pedStats->m_flags & STAT_SHOPPING_BAGS) && WeaponInfo_IsFlagSet(curWeapon, WEAPONFLAG_PARTIALATTACK))) {

			if (PED(ped)->m_nPedState != PED_ATTACK) {
				Ped_SetPedState((CEntity*)ped, PED_ATTACK);
				PED(ped)->bIsAttacking = false;

				// Use the complete C animation manager at the original call boundary
				CAnimBlendAssociation *animAssoc = AnimManager_BlendAnimation(CLUMP(ped), curWeapon->m_AnimToPlay, ANIM_MELEE_ATTACK_START, 8.0f);
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetRun(animAssoc);
				if (animAssoc->currentTime == animAssoc->hierarchy->totalLength)
					// Use the complete C association at the original native operation boundary
					AnimAssociation_SetCurrentTime(animAssoc,0.0f);

				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetFinishCallback(animAssoc,Ped_FinishedAttackCB, ped);
			}
		} else {
			Ped_StartFightAttack((CPed*)ped, General_GetRandomNumber());
		}
		return;
	}

	if (WeaponInfo_IsFlagSet(curWeapon, WEAPONFLAG_PARTIALATTACK) &&
		(Ped_IsPlayer((CEntity*)ped) && PLAYER(ped)->m_fMoveSpeed >= 1.0f ||
		PED(ped)->m_nMoveState == PEDMOVE_WALK || PED(ped)->m_nMoveState == PEDMOVE_RUN)) {

		if (PED(ped)->m_nPedState != PED_ATTACK) {
			Ped_SetPedState((CEntity*)ped, PED_ATTACK);
			PED(ped)->bIsAttacking = false;
			// Use the complete C animation manager at the original call boundary
			CAnimBlendAssociation* animAssoc = AnimManager_BlendAnimation(CLUMP(ped), curWeapon->m_AnimToPlay, ANIM_MELEE_ATTACK_START, 8.0f);
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetRun(animAssoc);
			if (animAssoc->currentTime == animAssoc->hierarchy->totalLength)
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetCurrentTime(animAssoc,0.0f);

			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetFinishCallback(animAssoc,Ped_FinishedAttackCB, ped);
		}
		return;
	}

	if (PED(ped)->m_pSeekTarget)
		References_CleanUpOldReference((CEntity*)PED(ped)->m_pSeekTarget, &PED(ped)->m_pSeekTarget);
	PED(ped)->m_pSeekTarget = (CEntity*)victim;
	if (PED(ped)->m_pSeekTarget)
		References_RegisterReference((CEntity*)PED(ped)->m_pSeekTarget, (CEntity **) &PED(ped)->m_pSeekTarget);

	if (WeaponInfo_IsFlagSet(curWeapon, WEAPONFLAG_CANAIM)) {
		CVector aimPos = VAdd(VAdd(VScale(Right(ped), 0.1f), VScale(Forward(ped), 0.2f)), EntityPos(ped)); // rouz edit (Claude)
		aimPos = VAdd(aimPos, VScale(Up(ped), 0.35f)); // rouz edit (Claude)
		CEntity *obstacle = World_TestSphereAgainstWorld(aimPos, 0.2f, nil, true, false, false, true, false, false);
		if (obstacle) {
			if(gaTempSphereColPoints[0].surfaceB != SURFACE_TRANSPARENT_CLOTH && gaTempSphereColPoints[0].surfaceB != SURFACE_METAL_CHAIN_FENCE &&
				gaTempSphereColPoints[0].surfaceB != SURFACE_WOOD_BENCH && gaTempSphereColPoints[0].surfaceB != SURFACE_SCAFFOLD_POLE) {
				if (!Ped_IsPlayer((CEntity*)ped)) {
					PED(ped)->bObstacleShowedUpDuringKillObjective = true;
					PED(ped)->m_shootTimer = 0;
					Ped_SetAttackTimer((CPed*)ped, 1500);
					PED(ped)->m_shotTime = (*Timer_GetTimeInMilliseconds());
				}
				return;
			}
		}

		PED(ped)->m_pLookTarget = (CEntity*)victim;
		if (victim) {
			References_RegisterReference((CEntity*)PED(ped)->m_pLookTarget, (CEntity **) &PED(ped)->m_pLookTarget);
			References_RegisterReference((CEntity*)PED(ped)->m_pSeekTarget, (CEntity **) &PED(ped)->m_pSeekTarget);
		}

		if (PED(ped)->m_pLookTarget) {
			Ped_SetAimFlagEntity((CPed*)ped, (CEntity*)PED(ped)->m_pLookTarget);
#ifdef FREE_CAM
		} else if (ped != (void*)FindPlayerPed() || !PLAYER(ped)->m_bFreeAimActive) {
#else
		} else {
#endif
			if (ped == (void*)FindPlayerPed() && Camera_Cam0Using3rdPersonMouseCam()) {
				Ped_SetAimFlagAngle((CPed*)ped, PED(ped)->m_fRotationCur);
				PLAYER(ped)->m_fFPSMoveHeading = Camera_Find3rdPersonQuickAimPitch();
			} else if (WeaponInfo_IsFlagSet(curWeapon, WEAPONFLAG_CANAIM_WITHARM)) {
				Ped_SetAimFlagAngle((CPed*)ped, PED(ped)->m_fRotationCur);
			}
		}
	}
#ifdef FIX_BUGS
	// fix aiming for flamethrower and minigun while using PC controls
	else if (curWeapon->m_AnimToPlay == ASSOCGRP_FLAMETHROWER && Camera_Cam0Using3rdPersonMouseCam() && ped == (void*)FindPlayerPed())
	{
		Ped_SetAimFlagAngle((CPed*)ped, PED(ped)->m_fRotationCur);
		PLAYER(ped)->m_fFPSMoveHeading = Camera_Find3rdPersonQuickAimPitch();
	}
#endif
	if (PED(ped)->m_nPedState == PED_ATTACK) {
		PED(ped)->bIsAttacking = true;
		return;
	}

	if (Ped_IsPlayer((CEntity*)ped) || (!victimPed || Ped_IsPedInControl((CEntity*)victimPed))) {
		if (Ped_IsPlayer((CEntity*)ped))
			Pad_ResetAverageWeapon(Pad_GetPad(0));

		uint8 pointBlankStatus;
		if ((curWeapon->m_eWeaponFire == WEAPON_FIRE_INSTANT_HIT || PedWeapon(ped)->m_eWeaponType == WEAPONTYPE_FLAMETHROWER)
			&& Camera_GetPlayerWeaponModeMode() != CAMERA_MODE_M16_1STPERSON
			&& Camera_GetPlayerWeaponModeMode() != CAMERA_MODE_M16_1STPERSON_RUNABOUT
			&& Camera_GetPlayerWeaponModeMode() != CAMERA_MODE_SNIPER
			&& Camera_GetPlayerWeaponModeMode() != CAMERA_MODE_SNIPER_RUNABOUT
			&& (pointBlankStatus = Ped_CheckForPointBlankPeds((CPed*)ped, victimPed)) != NO_POINT_BLANK_PED) {
			Ped_ClearAimFlag((CPed*)ped);

			// This condition is pointless
			if (pointBlankStatus == POINT_BLANK_FOR_WANTED_PED || !victimPed && (Ped_IsPlayer((CEntity*)ped) || !PED(ped)->m_carInObjective))
				Ped_StartFightAttack((CPed*)ped, 200);
		} else {
			if (!WeaponInfo_IsFlagSet(curWeapon, WEAPONFLAG_CANAIM))
				PED(ped)->m_pSeekTarget = nil;

			if (PED(ped)->m_nPedState != PED_AIM_GUN)
				PedLogic_SetStoredState(PED(ped));

			Ped_SetPedState((CEntity*)ped, PED_ATTACK);
			Ped_SetMoveState((CEntity*)ped, PEDMOVE_NONE);
			if (PED(ped)->bCrouchWhenShooting && PED(ped)->bIsDucking && WeaponInfo_IsFlagSet(curWeapon, WEAPONFLAG_CROUCHFIRE)) {
				CAnimBlendAssociation* curMoveAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), GetCrouchFireAnim(curWeapon));
				if (curMoveAssoc) {
					// Use the complete C animation manager at the original call boundary
					if (strcmp(AnimManager_GetAnimAssociationById(curWeapon->m_AnimToPlay, GetCrouchFireAnim(curWeapon))->hierarchy->name, curMoveAssoc->hierarchy->name) != 0) {
						// Destroy the stale crouch fire animation without invoking C++ delete.
						// Use the complete C association at the original native operation boundary
						AnimAssociation_Destroy(curMoveAssoc);
						free(curMoveAssoc);
					}
				}
				// Use the complete C animation manager at the original call boundary
				animAssoc = AnimManager_BlendAnimation(CLUMP(ped), curWeapon->m_AnimToPlay, GetCrouchFireAnim(curWeapon), 8.0f);
			} else {
				float animDelta = 8.0f;
				if (curWeapon->m_eWeaponFire == WEAPON_FIRE_MELEE)
					animDelta = 1000.0f;

				AnimationId fireAnim;
				if (WeaponInfo_IsFlagSet(curWeapon, WEAPONFLAG_THROW))
					fireAnim = ANIM_THROWABLE_START_THROW;
				else if (Game_nastyGame && (WeaponInfo_IsFlagSet(curWeapon, WEAPONFLAG_GROUND_2ND) || WeaponInfo_IsFlagSet(curWeapon, WEAPONFLAG_GROUND_3RD))) {
					PedOnGroundState pedOnGround = CheckForPedsOnGroundToAttack(ped, nil);
					if (pedOnGround > PED_IN_FRONT_OF_ATTACKER || pedOnGround == NO_PED && PED(ped)->bIsStanding && PED(ped)->m_pCurSurface && (ENT(PED(ped)->m_pCurSurface)->m_type == ENTITY_TYPE_VEHICLE)) {
						fireAnim = GetFireAnimGround(curWeapon, false);
					} else {
						fireAnim = GetFireAnimNotDucking((CPed*)ped, curWeapon);
					}
				} else {
					fireAnim = GetFireAnimNotDucking((CPed*)ped, curWeapon);
				}

				CAnimBlendAssociation* curFireAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), fireAnim);
				if (curFireAssoc) {
					// Use the complete C animation manager at the original call boundary
					if (strcmp(AnimManager_GetAnimAssociationById(curWeapon->m_AnimToPlay, fireAnim)->hierarchy->name, curFireAssoc->hierarchy->name) != 0) {
						// Destroy the stale fire animation without invoking C++ delete.
						// Use the complete C association at the original native operation boundary
						AnimAssociation_Destroy(curFireAssoc);
						free(curFireAssoc);
					}
				}
				// Use the complete C animation manager at the original call boundary
				animAssoc = AnimManager_BlendAnimation(CLUMP(ped), curWeapon->m_AnimToPlay, fireAnim, animDelta);
			}

			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetRun(animAssoc);
			if (animAssoc->currentTime == animAssoc->hierarchy->totalLength)
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetCurrentTime(animAssoc,0.0f);

			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetFinishCallback(animAssoc,Ped_FinishedAttackCB, ped);
		}
		return;
	}

	if (PedWeapon(ped)->m_eWeaponType == WEAPONTYPE_BASEBALLBAT && PED(victimPed)->m_nPedState == PED_GETUP)
		Ped_SetWaitState((CEntity*)ped, WAITSTATE_SURPRISE, nil);

	Ped_SetLookFlagEntity((CPed*)ped, (CEntity*)victim, true, true);
	Ped_SetLookTimer((CPed*)ped, 100);
}

void
Ped_ClearAttack(CPed *ped)
{
	if (PED(ped)->m_nPedState != PED_ATTACK || (PED(ped)->bIsDucking && !Ped_IsPlayer((CEntity*)ped)) || PED(ped)->m_nWaitState == WAITSTATE_PLAYANIM_DUCK)
		return;

	if ((void*)FindPlayerPed() == ped && Camera_Using1stPersonWeaponMode()) {
		Ped_SetPointGunAt((CPed*)ped, nil);
	} else if (PED(ped)->bIsPointingGunAt) {
		if (PED(ped)->m_pLookTarget)
			Ped_SetPointGunAt((CPed*)ped, PED(ped)->m_pLookTarget);
		else
			Ped_ClearPointGunAt((CPed*)ped);
	} else if (PED(ped)->m_objective != OBJECTIVE_NONE) {
		Ped_SetIdle((CEntity*)ped);
	} else {
		Ped_RestorePreviousState((CPed*)ped);
	}
}

void
Ped_ClearAttackByRemovingAnim(CEntity *pedEnt)
{
	//+ rouz edit (Claude)
	// The ped and its arguments as the C entry point takes them
	CPed *ped = (CPed*)pedEnt;
	//- rouz edit (Claude)
	if (PED(ped)->m_nPedState != PED_ATTACK)
		return;

	CWeaponInfo *weapon = WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType);
	CAnimBlendAssociation *weaponAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), GetPrimaryFireAnim(weapon));

	if (!weaponAssoc) {
		if (GetCrouchFireAnim(weapon))
			weaponAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), GetCrouchFireAnim(weapon));
	}
	if (!weaponAssoc) {
		if(GetFinishingAttackAnim(weapon))
			weaponAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), GetFinishingAttackAnim(weapon));
	}
	if (!weaponAssoc) {
		if(GetSecondFireAnim(weapon))
			weaponAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), GetSecondFireAnim(weapon));
	}
	if (!weaponAssoc) {
		if(Get3rdFireAnim(weapon))
			weaponAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), Get3rdFireAnim(weapon));
	}
	if (weaponAssoc) {
		weaponAssoc->blendDelta = -8.0f;
		weaponAssoc->flags &= ~ASSOC_RUNNING;
		weaponAssoc->flags |= ASSOC_DELETEFADEDOUT;
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetDeleteCallback(weaponAssoc,Ped_FinishedAttackCB, ped);
	} else {
		Ped_ClearAttack((CPed*)ped);
	}
}

void
Ped_FinishedAttackCB(CAnimBlendAssociation *attackAssoc, void *arg)
{
	CAnimBlendAssociation *newAnim, *reloadAnimAssoc = nil;
	CPed *ped = (CPed*)arg;
	CWeaponInfo *currentWeapon = WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType);

	if (PED(ped)->m_nPedState != PED_ATTACK) {
		if (PED(ped)->bIsDucking && Ped_IsPedInControl((CEntity*)ped)) {
			if (GetCrouchReloadAnim(currentWeapon)) {
				reloadAnimAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), GetCrouchReloadAnim(currentWeapon));
			}
			if (GetCrouchFireAnim(currentWeapon) && attackAssoc) {
				if (attackAssoc->animId == GetCrouchFireAnim(currentWeapon) && !reloadAnimAssoc) {
					// Use the complete C animation manager at the original call boundary
					newAnim = AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_DUCK_WEAPON, 8.0f);
					// Use the complete C association at the original native operation boundary
					AnimAssociation_SetCurrentTime(newAnim,newAnim->hierarchy->totalLength);
					newAnim->flags &= ~ASSOC_RUNNING;
				}
			}
		}
	} else if (attackAssoc && attackAssoc->animId == ANIM_THROWABLE_START_THROW && currentWeapon->m_AnimToPlay == ASSOCGRP_THROW) {
		if ((!Ped_IsPlayer((CEntity*)ped) || PLAYER(ped)->m_bHaveTargetSelected) && Ped_IsPlayer((CEntity*)ped)) {
			attackAssoc->blendDelta = -1000.0f;
			// Use the complete C animation manager at the original call boundary
			newAnim = AnimManager_AddAnimation(CLUMP(ped), currentWeapon->m_AnimToPlay, ANIM_THROWABLE_THROWU);
		} else {
			attackAssoc->blendDelta = -1000.0;
			// Use the complete C animation manager at the original call boundary
			newAnim = AnimManager_AddAnimation(CLUMP(ped), currentWeapon->m_AnimToPlay, ANIM_THROWABLE_THROW);
		}
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetFinishCallback(newAnim,Ped_FinishedAttackCB, ped);

	} else if (PED(ped)->bIsDucking && PED(ped)->bCrouchWhenShooting) {
		if (GetCrouchReloadAnim(currentWeapon)) {
			reloadAnimAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), GetCrouchReloadAnim(currentWeapon));
		}
		if (GetCrouchFireAnim(currentWeapon) && attackAssoc) {
			if (attackAssoc->animId == GetCrouchFireAnim(currentWeapon) && !reloadAnimAssoc) {
				// Use the complete C animation manager at the original call boundary
				newAnim = AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_DUCK_WEAPON, 8.0f);
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetCurrentTime(newAnim,newAnim->hierarchy->totalLength);
				newAnim->flags &= ~ASSOC_RUNNING;
			}
		}

		if (!PED(ped)->bIsAttacking)
			Ped_ClearAttack((CPed*)ped);

	} else if (GetSecondFireAnim(currentWeapon) && PED(ped)->bIsAttacking && currentWeapon->m_AnimToPlay != ASSOCGRP_THROW) {
		AnimationId groundAnim = GetFireAnimGround(currentWeapon, true);
		CAnimBlendAssociation *groundAnimAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), groundAnim);
		if (!(groundAnimAssoc && (groundAnimAssoc->blendAmount > 0.95f || groundAnimAssoc->blendDelta > 0.0f))) {
			if (attackAssoc && attackAssoc->animId == ANIM_MELEE_ATTACK) {
				// Use the complete C animation manager at the original call boundary
				newAnim = AnimManager_BlendAnimation(
					CLUMP(ped), currentWeapon->m_AnimToPlay, GetSecondFireAnim(currentWeapon), 8.0f);
			} else {
				// Use the complete C animation manager at the original call boundary
				newAnim = AnimManager_BlendAnimation(
					CLUMP(ped), currentWeapon->m_AnimToPlay, ANIM_MELEE_ATTACK, 8.0f);
			}
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetFinishCallback(newAnim,Ped_FinishedAttackCB, ped);
		}
	} else {
		if (attackAssoc && attackAssoc->animId == ANIM_MELEE_ATTACK && currentWeapon->m_AnimToPlay == ASSOCGRP_UNARMED) {
			attackAssoc->blendDelta = -8.0f;
			attackAssoc->flags |= ASSOC_DELETEFADEDOUT;
			Ped_ClearAttack((CPed*)ped);
			return;
		}
		if (attackAssoc) {
			if (currentWeapon->m_AnimToPlay == ASSOCGRP_THROW) {
				if ((attackAssoc->animId == ANIM_THROWABLE_THROW || attackAssoc->animId == ANIM_THROWABLE_THROWU) && PedWeapon(ped)->m_nAmmoTotal > 0) {
					Ped_RemoveWeaponModel((CPed*)ped, currentWeapon->m_nModelId);
					Ped_AddWeaponModel((CPed*)ped, currentWeapon->m_nModelId);
				}
			}
		}

		if (!PED(ped)->bIsAttacking)
			Ped_ClearAttack((CPed*)ped);
	}
}

void
Ped_FinishedReloadCB(CAnimBlendAssociation *reloadAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;
	CWeaponInfo *weapon = WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType);
	
	if (Ped_DyingOrDead((CPed*)ped))
		return;

	if (PED(ped)->bIsDucking && PED(ped)->bCrouchWhenShooting) {
		CAnimBlendAssociation *crouchFireAssoc = nil;
		if (WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_CROUCHFIRE)) {
			crouchFireAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), GetCrouchFireAnim(weapon));
		}
		if (WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_RELOAD) && reloadAssoc) {
			if (reloadAssoc->animId == GetCrouchReloadAnim(weapon) && !crouchFireAssoc) {
				// Use the complete C animation manager at the original call boundary
				CAnimBlendAssociation *crouchAssoc = AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_DUCK_WEAPON, 8.0f);
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetCurrentTime(crouchAssoc,crouchAssoc->hierarchy->totalLength);
				crouchAssoc->flags &= ~ASSOC_RUNNING;
			}
		}
	} else if (WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_RELOAD_LOOP2START) && PED(ped)->bIsAttacking) {
		CAnimBlendAssociation *fireAssoc =
			// Use the complete C animation manager at the original call boundary
			AnimManager_BlendAnimation(CLUMP(ped), weapon->m_AnimToPlay, GetPrimaryFireAnim(weapon), 8.0f);
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetFinishCallback(fireAssoc,Ped_FinishedAttackCB, ped);
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetRun(fireAssoc);
		if (fireAssoc->currentTime == reloadAssoc->hierarchy->totalLength)
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetCurrentTime(fireAssoc,PedLogic_ReloadLoopRestartTime(weapon->m_fAnimLoopStart));
		else if (fireAssoc->currentTime < weapon->m_fAnimLoopStart)
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetCurrentTime(fireAssoc,PedLogic_ReloadLoopRestartTime(weapon->m_fAnimLoopStart));
	}
}

uint8
Ped_CheckForPointBlankPeds(CPed *ped, CPed *pedToVerify)
{
	// Delegate to the C implementation
	return PedLogic_CheckForPointBlankPeds((CPedStruct*)ped, Weapon_IsType2Handed(PedWeapon(ped)->m_eWeaponType), pedToVerify);
}

void
Ped_Attack(CPed *ped)
{
	CAnimBlendAssociation *weaponAnimAssoc;
	int32 weaponAnim;
	float weaponAnimTime;
	float animLoopEnd;
	CWeaponInfo *ourWeapon;
	bool attackShouldContinue;
	CAnimBlendAssociation *reloadAnimAssoc;
	CAnimBlendAssociation *throwAssoc;
	float delayBetweenAnimAndFire;
	float animLoopStart;
	CVector firePos;

	ourWeapon = WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType);
	weaponAnimAssoc = nil;
	attackShouldContinue = !!PED(ped)->bIsAttacking;
	reloadAnimAssoc = nil;
	throwAssoc = nil;
	animLoopStart = ourWeapon->m_fAnimLoopStart;
	animLoopEnd = ourWeapon->m_fAnimLoopEnd;
	delayBetweenAnimAndFire = ourWeapon->m_fAnimFrameFire;
	weaponAnim = ourWeapon->m_AnimToPlay;

	if (PED(ped)->bIsDucking) {
		if(GetCrouchFireAnim(ourWeapon) && PED(ped)->bCrouchWhenShooting) {
			weaponAnimAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), GetCrouchFireAnim(ourWeapon));
			if (weaponAnimAssoc) {
				animLoopStart = ourWeapon->m_fAnim2LoopStart;
				animLoopEnd = ourWeapon->m_fAnim2LoopEnd;
				delayBetweenAnimAndFire = ourWeapon->m_fAnim2FrameFire;
			}
		}
	} else if (PED(ped)->m_nPedType == PEDTYPE_COP && Get3rdFireAnim(ourWeapon)){
		weaponAnimAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), Get3rdFireAnim(ourWeapon));
		if (weaponAnimAssoc) {
			animLoopStart = 11.f/30.f;
			animLoopEnd = 19.f/30.f;
			delayBetweenAnimAndFire = 14.f/30.f;
		}
	} else {
		weaponAnimAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), GetPrimaryFireAnim(ourWeapon));
	}

	if (GetReloadAnim(ourWeapon)) {
		reloadAnimAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), GetReloadAnim(ourWeapon));
	}

	if (GetCrouchReloadAnim(ourWeapon) && !reloadAnimAssoc)  {
		reloadAnimAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), GetCrouchReloadAnim(ourWeapon));
	}

	// Use the complete C association at the original native operation boundary
	if ( reloadAnimAssoc && AnimAssociation_IsRunning(reloadAnimAssoc) ) {
		if (!Ped_IsPlayer((CEntity*)ped) || PLAYER(ped)->m_bHaveTargetSelected)
			Ped_ClearAttack((CPed*)ped);
		return;
	}

	if ( reloadAnimAssoc ) {
		reloadAnimAssoc->flags |= ASSOC_DELETEFADEDOUT;
		if ( reloadAnimAssoc->blendDelta >= 0.0f )
			reloadAnimAssoc->blendDelta = -8.0f;
	}

	if (GetThrowAnim(ourWeapon))  {
		throwAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), GetThrowAnim(ourWeapon));
	}

	if ( (*Timer_GetTimeInMilliseconds()) < PED(ped)->m_shootTimer )
		attackShouldContinue = true;

	bool meleeAttackStarted = false;
	if ( !weaponAnimAssoc ) {
		if (GetMeleeStartAnim(ourWeapon)) {
			weaponAnimAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), GetMeleeStartAnim(ourWeapon));
			if ( weaponAnimAssoc ) {
				if ( Ped_IsPlayer((CEntity*)ped) )
					meleeAttackStarted = true;

				// The timing of the start of the melee attack is chosen in C
				PedFightLogic_MeleeStartTiming(ourWeapon->m_AnimToPlay, &delayBetweenAnimAndFire, &animLoopStart);
				animLoopEnd = 99.9f;
			}
		}
	}
	if (!weaponAnimAssoc) {
		if (GetSecondFireAnim(ourWeapon)) {
			weaponAnimAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), GetSecondFireAnim(ourWeapon));
			if (weaponAnimAssoc) {
				animLoopStart = ourWeapon->m_fAnim2LoopStart;
				animLoopEnd = ourWeapon->m_fAnim2LoopEnd;
				delayBetweenAnimAndFire = ourWeapon->m_fAnim2FrameFire;
			}
		}
	}
	if (!weaponAnimAssoc) {
		weaponAnimAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), GetFireAnimGround(ourWeapon, true));
		if (weaponAnimAssoc) {
			animLoopStart = ourWeapon->m_fAnim2LoopStart;
			animLoopEnd = ourWeapon->m_fAnim2LoopEnd;
			delayBetweenAnimAndFire = ourWeapon->m_fAnim2FrameFire;
		}
	}

	if (!weaponAnimAssoc) {
		if (!throwAssoc) {
			if (attackShouldContinue) {
				if (ourWeapon->m_eWeaponFire != WEAPON_FIRE_PROJECTILE || !Ped_IsPlayer((CEntity*)ped) || PLAYER(ped)->m_bHaveTargetSelected) {
					if (PED(ped)->bCrouchWhenShooting && PED(ped)->bIsDucking && GetCrouchFireAnim(ourWeapon)) {
						// Use the complete C animation manager at the original call boundary
						weaponAnimAssoc = AnimManager_BlendAnimation(CLUMP(ped), ourWeapon->m_AnimToPlay, GetCrouchFireAnim(ourWeapon), 8.0f);

					} else if(GetSecondFireAnim(ourWeapon) && General_GetRandomNumber() & 1){
						// Use the complete C animation manager at the original call boundary
						weaponAnimAssoc = AnimManager_BlendAnimation(CLUMP(ped), ourWeapon->m_AnimToPlay, GetSecondFireAnim(ourWeapon), 8.0f);

					} else if(!Game_nastyGame || ourWeapon->m_eWeaponFire != WEAPON_FIRE_MELEE ||
					          !GetFireAnimGround(ourWeapon, false) || 
						 CheckForPedsOnGroundToAttack(ped, nil) < PED_ON_THE_FLOOR) {

						// Use the complete C animation manager at the original call boundary
						weaponAnimAssoc = AnimManager_BlendAnimation(CLUMP(ped), ourWeapon->m_AnimToPlay, GetFireAnimNotDucking((CPed*)ped, ourWeapon), 8.0f);

					} else {
						// Use the complete C animation manager at the original call boundary
						weaponAnimAssoc = AnimManager_BlendAnimation(CLUMP(ped), ourWeapon->m_AnimToPlay, GetFireAnimGround(ourWeapon, false), 8.0f);
					}

					// Use the complete C association at the original native operation boundary
					AnimAssociation_SetFinishCallback(weaponAnimAssoc,Ped_FinishedAttackCB, ped);
					// Use the complete C association at the original native operation boundary
					AnimAssociation_SetRun(weaponAnimAssoc);

					if (weaponAnimAssoc->currentTime == weaponAnimAssoc->hierarchy->totalLength)
						// Use the complete C association at the original native operation boundary
						AnimAssociation_SetCurrentTime(weaponAnimAssoc,0.0f);

					if (Ped_IsPlayer((CEntity*)ped)) {
						PLAYER(ped)->m_fAttackButtonCounter = 0.0f;
						PLAYER(ped)->m_bHaveTargetSelected = false;
					}
				}
			} else
				Ped_FinishedAttackCB(nil, ped);

		}
		return;
	}

	if (meleeAttackStarted && Ped_IsPlayer((CEntity*)ped)) {
		if (PLAYER(ped)->m_bHaveTargetSelected || PLAYER(ped)->m_fMoveSpeed < 0.5f) {
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetRun(weaponAnimAssoc);
		} else {
			if (weaponAnimAssoc->currentTime > animLoopStart && weaponAnimAssoc->currentTime - weaponAnimAssoc->timeStep <= animLoopStart)
				weaponAnimAssoc->flags &= ~ASSOC_RUNNING;
		}
	}

	float animStart = animLoopStart * 0.4f;
	weaponAnimTime = weaponAnimAssoc->currentTime;
	if (weaponAnimTime > animStart && weaponAnimTime - weaponAnimAssoc->timeStep <= animStart) {
		if (!PED(ped)->bIsDucking && !GetFireAnimNotDucking((CPed*)ped, ourWeapon) && WeaponInfo_IsFlagSet(ourWeapon, WEAPONFLAG_CANAIM_WITHARM))
			PED(ped)->m_pedIK.m_flags |= PEDIK_AIMS_WITH_ARM;
		else
#ifdef FREE_CAM
			if (!Ped_IsPlayer((CEntity*)ped) || !PLAYER(ped)->m_bFreeAimActive)
#endif
			PED(ped)->m_pedIK.m_flags &= ~PEDIK_AIMS_WITH_ARM;
	}

	// The condition for the branch that isn't the chainsaw hitting is evaluated in C
	if (PedFightLogic_NotChainsawHit(PedWeapon(ped)->m_eWeaponType == WEAPONTYPE_CHAINSAW, meleeAttackStarted, delayBetweenAnimAndFire,
		weaponAnimAssoc->currentTime, weaponAnimAssoc->timeStep)) {

		if (PedWeapon(ped)->m_eWeaponType == WEAPONTYPE_CHAINSAW) {
			DMAudio_PlayOneShot(PHYS(ped)->m_audioEntityId, SOUND_WEAPON_CHAINSAW_IDLE, 0.0f);
		// Use the complete C association at the original native operation boundary
		} else if (weaponAnimTime <= delayBetweenAnimAndFire || weaponAnimTime - weaponAnimAssoc->timeStep > delayBetweenAnimAndFire || !AnimAssociation_IsRunning(weaponAnimAssoc)) {
			if (weaponAnimAssoc->speed < 1.0f)
				weaponAnimAssoc->speed = 1.0f;

		} else {
			firePos = PV3(ourWeapon->m_vecFireOffset);

			if(ourWeapon->m_AnimToPlay != ASSOCGRP_BASEBALLBAT && ourWeapon->m_AnimToPlay != ASSOCGRP_GOLFCLUB) {
				if (ourWeapon->m_eWeaponFire != WEAPON_FIRE_MELEE) {
					Ped_TransformToNode((CPed*)ped, &firePos, (weaponAnimAssoc->animId == ANIM_MELEE_ATTACK_2ND && ourWeapon->m_AnimToPlay == ASSOCGRP_UNARMED) ? PED_FOOTR : PED_HANDR);
				} else {
					firePos = MatTimes(ped, firePos);
				}
			} else {
				if (weaponAnimAssoc->animId == ANIM_MELEE_ATTACK_2ND)
					firePos.z = 0.7f * ourWeapon->m_fRadius - 1.0f;

				firePos = MatTimes(ped, firePos);
			}
			
			Weapon_Fire(PedWeapon(ped), (CEntity*)ped, &firePos);

			if (PedWeapon(ped)->m_eWeaponType == WEAPONTYPE_MOLOTOV || PedWeapon(ped)->m_eWeaponType == WEAPONTYPE_GRENADE || PedWeapon(ped)->m_eWeaponType == WEAPONTYPE_DETONATOR_GRENADE ||
				PedWeapon(ped)->m_eWeaponType == WEAPONTYPE_TEARGAS) {
				Ped_RemoveWeaponModel((CPed*)ped, WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType)->m_nModelId);
			}
			if (PedWeapon(ped)->m_nAmmoTotal == 0 && ourWeapon->m_eWeaponFire != WEAPON_FIRE_MELEE && (void*)FindPlayerPed() != ped) {
				Ped_SelectGunIfArmed((CPed*)ped);
			}

			if (PedWeapon(ped)->m_eWeaponState == WEAPONSTATE_MELEE_MADECONTACT) {
				int damagerType = ENTITY_TYPE_NOTHING;
				if (PHYS(ped)->m_pDamageEntity && (PHYS(ped)->m_fDamageImpulse == 0.0f || !(ENT(PHYS(ped)->m_pDamageEntity)->m_type == ENTITY_TYPE_BUILDING))) {
					damagerType = ENT(PHYS(ped)->m_pDamageEntity)->m_type;
				}
				switch (ourWeapon->m_AnimToPlay) {
					case ASSOCGRP_UNARMED:
						if (weaponAnimAssoc->animId == ANIM_MELEE_ATTACK || weaponAnimAssoc->animId == ANIM_MELEE_ATTACK_START) 
							DMAudio_PlayOneShot(PHYS(ped)->m_audioEntityId, SOUND_FIGHT_46, (damagerType | (PedWeapon(ped)->m_eWeaponType << 8)));
						break;
					case ASSOCGRP_KNIFE:
					case ASSOCGRP_BASEBALLBAT:
					case ASSOCGRP_GOLFCLUB:
					case ASSOCGRP_CHAINSAW:
						DMAudio_PlayOneShot(PHYS(ped)->m_audioEntityId, SOUND_WEAPON_BAT_ATTACK, (damagerType | (PedWeapon(ped)->m_eWeaponType << 8)));
						break;
					default:
						break;
				}

				if (PED(ped)->bIsAttacking || (*Timer_GetTimeInMilliseconds()) < PED(ped)->m_shootTimer) {
					weaponAnimAssoc->callbackType = 0;
				}
			}

			attackShouldContinue = false;
		}
	} else {
		CVector firePos = PV3(ourWeapon->m_vecFireOffset);

		if (weaponAnimAssoc->animId == ANIM_MELEE_ATTACK_2ND)
			firePos.z = 0.7f * ourWeapon->m_fRadius - 1.0f;

		firePos = MatTimes(ped, firePos);
		Weapon_Fire(PedWeapon(ped), (CEntity*)ped, &firePos);
		if (PedWeapon(ped)->m_eWeaponState == WEAPONSTATE_MELEE_MADECONTACT) {
			int damagerType = ENTITY_TYPE_PED;
			if (PHYS(ped)->m_pDamageEntity)
				damagerType = ENT(PHYS(ped)->m_pDamageEntity)->m_type;

			DMAudio_PlayOneShot(PHYS(ped)->m_audioEntityId, SOUND_WEAPON_CHAINSAW_MADECONTACT, (float)damagerType);
			if (Ped_IsPlayer((CEntity*)ped)) {
				Pad_StartShake(Pad_GetPad(0), 240, 180);
			}
		} else {
			DMAudio_PlayOneShot(PHYS(ped)->m_audioEntityId, SOUND_WEAPON_CHAINSAW_ATTACK, 0.0f);
			if (Ped_IsPlayer((CEntity*)ped)) {
				Pad_StartShake(Pad_GetPad(0), 240, 90);
			}
		}
		attackShouldContinue = false;
	}

	if (ourWeapon->m_eWeaponFire == WEAPON_FIRE_INSTANT_HIT && ourWeapon->m_AnimToPlay == ASSOCGRP_SHOTGUN) {
		weaponAnimTime = weaponAnimAssoc->currentTime;

		// Use the complete C association at the original native operation boundary
		if (weaponAnimTime > 1.0f && weaponAnimTime - weaponAnimAssoc->timeStep <= 1.0f && AnimAssociation_IsRunning(weaponAnimAssoc)) {
			firePos = PV3(ourWeapon->m_vecFireOffset);
			Ped_TransformToNode((CPed*)ped, &firePos, PED_HANDR);

			CVector gunshellPos = V3(
				firePos.x - 0.6f * MAT(ped)->fx,
				firePos.y - 0.6f * MAT(ped)->fy,
				firePos.z - 0.15f * MAT(ped)->uz
			);

			CVector2D gunshellRot = V2(
				MAT(ped)->rx,
				MAT(ped)->ry
			);

			gunshellRot = V2Normalise(gunshellRot);
			Weapon_AddGunshell(PedWeapon(ped), (CEntity*)ped, gunshellPos, gunshellRot, 0.025f);
		}
	}

	if (Ped_IsPlayer((CEntity*)ped)) {
		if (PedWeapon(ped)->m_eWeaponType == WEAPONTYPE_BASEBALLBAT || PedWeapon(ped)->m_eWeaponType == WEAPONTYPE_GOLFCLUB || PedWeapon(ped)->m_eWeaponType == WEAPONTYPE_KATANA) {
			// The end of the loop is worked out in C
			float loopEndWithDelay = PedFightLogic_LoopEndWithDelay(animLoopEnd, delayBetweenAnimAndFire);
			if (weaponAnimAssoc->flags & ASSOC_RUNNING) {
				if (weaponAnimAssoc->currentTime >= animLoopStart && weaponAnimAssoc->currentTime <= loopEndWithDelay)
					// Enter the C special-effects controller with the original arguments
					SpecialFX_AddWeaponStreak(PedWeapon(ped)->m_eWeaponType);
			}
		}
	}

	// Anim breakout on running
	if (Ped_IsPlayer((CEntity*)ped)) {
		if (Pad_GetSprint(Pad_GetPad(0))) {
			if (!attackShouldContinue && weaponAnimAssoc->currentTime > ourWeapon->m_fAnimBreakout) {
				weaponAnimAssoc->blendDelta = -4.0f;
				Ped_FinishedAttackCB(nil, ped);
				return;
			}
		}
	}

	weaponAnimTime = weaponAnimAssoc->currentTime;

	// Anim loop end, either start the loop again or finish the attack
	// Use the complete C association at the original native operation boundary
	if (weaponAnimTime > animLoopEnd || !AnimAssociation_IsRunning(weaponAnimAssoc) && ourWeapon->m_eWeaponFire != WEAPON_FIRE_PROJECTILE) {
		if (PedWeapon(ped)->m_eWeaponState == WEAPONSTATE_RELOADING) {
			if (GetReloadAnim(ourWeapon) && !reloadAnimAssoc) {
				if (!World_Players[World_PlayerInFocus].m_bFastReload) {
					// Use the complete C animation manager at the original call boundary
					CAnimBlendAssociation *newReloadAssoc = AnimManager_BlendAnimation(
						CLUMP(ped), ourWeapon->m_AnimToPlay,
						PED(ped)->bIsDucking && GetCrouchReloadAnim(ourWeapon) ? GetCrouchReloadAnim(ourWeapon) : GetReloadAnim(ourWeapon),
						8.0f);
					// Use the complete C association at the original native operation boundary
					AnimAssociation_SetFinishCallback(newReloadAssoc,Ped_FinishedReloadCB, ped);
				}
				Ped_ClearLookFlag((CPed*)ped);
				Ped_ClearAimFlag((CPed*)ped);
				PED(ped)->bIsAttacking = false;
				PED(ped)->bIsPointingGunAt = false;
				PED(ped)->m_shootTimer = (*Timer_GetTimeInMilliseconds());
				DMAudio_PlayOneShot(PHYS(ped)->m_audioEntityId, SOUND_WEAPON_AK47_BULLET_ECHO, PedWeapon(ped)->m_eWeaponType);
				return;
			}
		}
		if (weaponAnimTime - 2.0f * weaponAnimAssoc->timeStep <= animLoopEnd
			&& (PED(ped)->bIsAttacking || (*Timer_GetTimeInMilliseconds()) < PED(ped)->m_shootTimer)
			&& (PedWeapon(ped)->m_eWeaponState != WEAPONSTATE_RELOADING
				|| PedWeapon(ped)->m_eWeaponType == WEAPONTYPE_MINIGUN)) {

			PedOnGroundState pedOnGroundState;
			if (ourWeapon->m_eWeaponFire == WEAPON_FIRE_MELEE &&
				(Game_nastyGame && ((pedOnGroundState = CheckForPedsOnGroundToAttack(ped, nil)) > PED_IN_FRONT_OF_ATTACKER)
				|| PedWeapon(ped)->m_eWeaponType == WEAPONTYPE_BASEBALLBAT && pedOnGroundState == NO_PED && PED(ped)->bIsStanding && PED(ped)->m_pCurSurface && (ENT(PED(ped)->m_pCurSurface)->m_type == ENTITY_TYPE_VEHICLE))) {

				AnimationId fireAnim = GetFireAnimGround(ourWeapon, false);
				if (weaponAnimAssoc->animId == fireAnim)
					// Use the complete C association at the original native operation boundary
					AnimAssociation_SetCurrentTime(weaponAnimAssoc,0.1f);
				else {
					if (GetFireAnimGround(ourWeapon, false)) {
						// Use the complete C animation manager at the original call boundary
						weaponAnimAssoc = AnimManager_BlendAnimation(CLUMP(ped), ourWeapon->m_AnimToPlay, fireAnim, 8.0f);
					} else {
						// Use the complete C animation manager at the original call boundary
						weaponAnimAssoc = AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_KICKGROUND, 8.0f);
					}
				}
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetFinishCallback(weaponAnimAssoc,Ped_FinishedAttackCB, ped);
			} else if (GetSecondFireAnim(ourWeapon)) {
				if (weaponAnimAssoc->animId == GetSecondFireAnim(ourWeapon)) {
					// Use the complete C animation manager at the original call boundary
					weaponAnimAssoc = AnimManager_BlendAnimation(CLUMP(ped), ourWeapon->m_AnimToPlay, ANIM_WEAPON_FIRE, 8.0f);
				} else {
					// Use the complete C animation manager at the original call boundary
					weaponAnimAssoc = AnimManager_BlendAnimation(CLUMP(ped), ourWeapon->m_AnimToPlay, GetSecondFireAnim(ourWeapon), 8.0f);
				}
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetFinishCallback(weaponAnimAssoc,Ped_FinishedAttackCB, ped);
			} else {
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetCurrentTime(weaponAnimAssoc,animLoopStart);
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetRun(weaponAnimAssoc);
			}
		} else if (Ped_IsPlayer((CEntity*)ped) && PED(ped)->m_pPointGunAt && PED(ped)->bIsAimingGun && PedWeapon(ped)->m_eWeaponState != WEAPONSTATE_RELOADING) {
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetCurrentTime(weaponAnimAssoc,animLoopEnd);
			weaponAnimAssoc->flags &= ~ASSOC_RUNNING;
			Ped_SetPointGunAt((CPed*)ped, PED(ped)->m_pPointGunAt);
#ifdef FREE_CAM
		} else if (Ped_IsPlayer((CEntity*)ped) && PLAYER(ped)->m_bFreeAimActive && PedWeapon(ped)->m_eWeaponState != WEAPONSTATE_RELOADING) {
			float limitedCam = General_LimitRadianAngle(-Camera_GetOrientation());
			Ped_SetLookFlagAngle((CPed*)ped, limitedCam, true, true);
			Ped_SetAimFlagAngle((CPed*)ped, limitedCam);
			Ped_SetLookTimer((CPed*)ped, INT32_MAX);
			Ped_SetPointGunAt((CPed*)ped, nil);
			PLAYER(ped)->m_fFPSMoveHeading = Camera_Find3rdPersonQuickAimPitch();
#endif
		} else {
			Ped_ClearAimFlag((CPed*)ped);

			// Echoes of bullets, at the end of the attack. (Bug: doesn't play while reloading)
			if (weaponAnimAssoc->currentTime - weaponAnimAssoc->timeStep < animLoopEnd) 
				DMAudio_PlayOneShot(PHYS(ped)->m_audioEntityId, SOUND_WEAPON_AK47_BULLET_ECHO, PedWeapon(ped)->m_eWeaponType);

			// Fun fact: removing ped part leds to reloading flamethrower
			// Use the complete C association at the original native operation boundary
			if (PedWeapon(ped)->m_eWeaponType == WEAPONTYPE_FLAMETHROWER && AnimAssociation_IsRunning(weaponAnimAssoc)) {
				weaponAnimAssoc->flags |= ASSOC_DELETEFADEDOUT;
				weaponAnimAssoc->flags &= ~ASSOC_RUNNING;
				weaponAnimAssoc->blendDelta = -4.0f;
			}
		}
	}

	if (weaponAnimAssoc->currentTime > delayBetweenAnimAndFire)
		attackShouldContinue = false;

	PED(ped)->bIsAttacking = attackShouldContinue;
}

void
Ped_StartFightAttack(CPed *ped, uint8 buttonPressure)
{
	if (!Ped_IsPedInControl((CEntity*)ped) || (PED(ped)->m_attackTimer > (*Timer_GetTimeInMilliseconds()) && buttonPressure != 0))
		return;

	if (PED(ped)->m_nPedState == PED_FIGHT) {
		PED(ped)->m_fightButtonPressure = buttonPressure;
		return;
	}

	if (PED(ped)->m_nPedState != PED_AIM_GUN)
		PedLogic_SetStoredState(PED(ped));

	if (PED(ped)->m_nWaitState != WAITSTATE_FALSE) {
		Ped_ClearWaitState((CPed*)ped);
		Ped_RestoreHeadingRate((CPed*)ped);
	}

	CAnimBlendAssociation* animAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_RUNSTOP1);
	if (!animAssoc)
		animAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_RUNSTOP2);

	if (animAssoc) {
		Ped_RestoreHeadingRate((CPed*)ped);
	}
	Ped_SetMoveState((CEntity*)ped, PEDMOVE_NONE);
	PED(ped)->m_nStoredMoveState = PEDMOVE_NONE;
	bool fightWithWeapon = false;
	CAnimBlendAssociation *fightIdleAssoc;

	CWeaponInfo* weaponInfo = WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType);
	if (PedWeapon(ped)->m_eWeaponType != WEAPONTYPE_UNARMED) {
		if (GetFightIdleWithMeleeAnim(weaponInfo)) {
			// Use the complete C animation manager at the original call boundary
			fightIdleAssoc = AnimManager_BlendAnimation(CLUMP(ped), weaponInfo->m_AnimToPlay, GetFightIdleWithMeleeAnim(weaponInfo), 1000.0f);
			fightWithWeapon = true;
		} else {
			// Use the complete C animation manager at the original call boundary
			fightIdleAssoc = AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_FIGHT_IDLE, 1000.0f);
		}
	} else {
		// Use the complete C animation manager at the original call boundary
		fightIdleAssoc = AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_FIGHT_IDLE, 1000.0f);
	}
	PED(ped)->m_lastFightMove = FIGHTMOVE_IDLE;
	PED(ped)->m_curFightMove = Ped_IsPlayer((CEntity*)ped) ? Ped_ChooseAttackPlayer((CPed*)ped, buttonPressure, fightWithWeapon) : Ped_ChooseAttackAI((CPed*)ped, buttonPressure, fightWithWeapon);

	Ped_SetPedState((CEntity*)ped, PED_FIGHT);
	PED(ped)->m_fightButtonPressure = 0;

	if (PED(ped)->m_curFightMove > FIGHTMOVE_NULL && PED(ped)->m_curFightMove != FIGHTMOVE_IDLE) {
		// Use the complete C animation manager at the original call boundary
		animAssoc = AnimManager_BlendAnimation(CLUMP(ped), PED(ped)->m_curFightMove < FIGHTMOVE_MELEE1 ? ASSOCGRP_STD : weaponInfo->m_AnimToPlay,
			tFightMoves[PED(ped)->m_curFightMove].animId, 8.0f);

		// The speed of the move is chosen in C
		float animSpeed;
		if (PedFightLogic_FightMoveAnimSpeed(weaponInfo->m_AnimToPlay, PedWeapon(ped)->m_eWeaponType, PED(ped)->m_curFightMove, &animSpeed))
			animAssoc->speed = animSpeed;
		if (Ped_IsPlayer((CEntity*)ped))
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetCurrentTime(animAssoc,0.08f);

		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetFinishCallback(animAssoc,Ped_FinishFightMoveCB, ped);
	} else {
		PED(ped)->m_nWaitTimer = (*Timer_GetTimeInMilliseconds()) + 2000;
	}

	PED(ped)->m_fightState = FIGHTSTATE_NO_MOVE;
	PED(ped)->m_takeAStepAfterAttack = false;
	PED(ped)->bIsAttacking = true;

	if (Ped_IsPlayer((CEntity*)ped))
		nPlayerInComboMove = 0;
}

_Static_assert(HITLEVEL_GROUND == 1 && HITLEVEL_LOW == 2 && HITLEVEL_HIGH == 4, "Hit levels are mirrored in PedFightLogic.c");

void
Ped_StartFightDefend(CEntity *pedEnt, uint8 direction, uint8 hitLevel, uint8 unk)
{
	//+ rouz edit (Claude)
	// The ped and its arguments as the C entry point takes them
	CPed *ped = (CPed*)pedEnt;
	//- rouz edit (Claude)
	if (PED(ped)->m_nPedState == PED_DEAD) {
		if (Game_nastyGame) {
			if (hitLevel == HITLEVEL_GROUND) {
				CAnimBlendAssociation *floorHitAssoc;
				// Use the complete C animation plugin API with explicit overload and render arguments
				if (RpAnimBlendClumpGetFirstAssociationWithMask(CLUMP(ped), ASSOC_FRONTAL)) {
					// Use the complete C animation manager at the original call boundary
					floorHitAssoc = AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_HIT_FLOOR_FRONT, 8.0f);
				} else {
					// Use the complete C animation manager at the original call boundary
					floorHitAssoc = AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, tFightMoves[FIGHTMOVE_HITONFLOOR].animId, 8.0f);
				}
				if (floorHitAssoc) {
					// Use the complete C association at the original native operation boundary
					AnimAssociation_SetCurrentTime(floorHitAssoc,0.0f);
					// Use the complete C association at the original native operation boundary
					AnimAssociation_SetRun(floorHitAssoc);
					floorHitAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
				}
			}
			if (Game_nastyGame) {
				CVector headPos = NodePos(ped, PED_HEAD);
				for(int i = 0; i < 4; ++i) {
					CVector bloodDir = V3(0.0f, 0.0f, 0.1f);
					CVector bloodPos = VSub(headPos, VScale(Forward(ped), 0.2f)); // rouz edit (Claude)
					AddParticle(PARTICLE_BLOOD, bloodPos, bloodDir, nil, 0.0f, 0, 0, 0, 0);
				}
			}
		}
	} else if (PED(ped)->m_nPedState == PED_FALL) {
		if (hitLevel == HITLEVEL_GROUND && !Ped_IsPedHeadAbovePos((CPed*)ped, -0.3f)) {
			// Use the complete C animation plugin API with explicit overload and render arguments
			CAnimBlendAssociation *floorHitAssoc = RpAnimBlendClumpGetFirstAssociationWithMask(CLUMP(ped), ASSOC_FRONTAL) ?
				// Use the complete C animation manager at the original call boundary
				AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_HIT_FLOOR_FRONT, 8.0f) :
				// Use the complete C animation manager at the original call boundary
				AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_HIT_FLOOR, 8.0f);
			if (floorHitAssoc) {
				floorHitAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
				floorHitAssoc->flags |= ASSOC_DELETEFADEDOUT;
			}
		}
	} else if (Ped_IsPedInControl((CEntity*)ped)) {
		if ((Ped_IsPlayer((CEntity*)ped) && PED(ped)->m_nPedState != PED_FIGHT && PLAYER(ped)->m_fMoveSpeed > 1.0f)
			|| (!Ped_IsPlayer((CEntity*)ped) && PED(ped)->m_objective == OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE)) {

			// The decision to flinch without falling is made in C
			if (PedFightLogic_FlinchWithoutFall(hitLevel, Ped_IsPlayer((CEntity*)ped), General_GetRandomNumber)) {
				if (Ped_IsPlayer((CEntity*)ped) || General_GetRandomNumber() & 1) {
					// The animation for a shot ped is chosen in C
					AnimationId shotAnim = (AnimationId)PedFightLogic_ShotAnim(direction);
					CAnimBlendAssociation *shotAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), shotAnim);
					if (!shotAssoc || shotAssoc->blendDelta < 0.0f)
						// Use the complete C animation manager at the original call boundary
						shotAssoc = AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, shotAnim, 8.0f);

					// Use the complete C association at the original native operation boundary
					AnimAssociation_SetCurrentTime(shotAssoc,0.0f);
					// Use the complete C association at the original native operation boundary
					AnimAssociation_SetRun(shotAssoc);
					shotAssoc->flags |= ASSOC_FADEOUTWHENDONE;
				} else {
					int time = General_GetRandomNumberInRangeInt(1000, 3000);
					Ped_SetWaitState((CEntity*)ped, WAITSTATE_PLAYANIM_DUCK, &time);
				}
			} else {
				// The animation of the flinch is chosen in C
				bool fall;
				AnimationId hitAnim = (AnimationId)PedFightLogic_FlinchAnim(direction, hitLevel, General_GetRandomNumber, &fall);
				if (fall) {
					Ped_SetFall((CPed*)ped, 500, hitAnim, false);
				} else {
					CAnimBlendAssociation *hitAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), hitAnim);
					if (!hitAssoc || hitAssoc->blendDelta < 0.0f)
						// Use the complete C animation manager at the original call boundary
						hitAssoc = AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, hitAnim, 8.0f);

					// Use the complete C association at the original native operation boundary
					AnimAssociation_SetCurrentTime(hitAssoc,0.0f);
					// Use the complete C association at the original native operation boundary
					AnimAssociation_SetRun(hitAssoc);
					hitAssoc->flags |= ASSOC_FADEOUTWHENDONE;
				}
			}
			Ped_Say((CEntity*)ped, SOUND_PED_DEFEND);
		} else {
			Ped_Say((CEntity*)ped, SOUND_PED_DEFEND);
			switch (hitLevel) {
				case HITLEVEL_GROUND:
					PED(ped)->m_curFightMove = FIGHTMOVE_HITONFLOOR;
					break;
				case HITLEVEL_LOW:
					if (direction == 2 && (!Ped_IsPlayer((CEntity*)ped) || ((General_GetRandomNumber() & 1) && PED(ped)->m_fHealth < 30.0f))) {
						Ped_SetFall((CPed*)ped, 1000, ANIM_STD_HIGHIMPACT_BACK, false);
						Ped_Say((CEntity*)ped, SOUND_PED_DEFEND);
						return;
					} else if (direction != 2 && !Ped_IsPlayer((CEntity*)ped) && (General_GetRandomNumber() & 1) && PED(ped)->m_fHealth < 30.0f) {
						Ped_SetFall((CPed*)ped, 1000, ANIM_STD_KO_SHOT_STOMACH, false);
						Ped_Say((CEntity*)ped, SOUND_PED_DEFEND);
						return;
					}	
					PED(ped)->m_curFightMove = FIGHTMOVE_HITBODY;
					break;
				case HITLEVEL_HIGH:
					// The fight move for the hit is chosen in C
					PED(ped)->m_curFightMove = PedFightLogic_DefendHitMove(true, direction, unk);
					break;
				default:
					// The fight move for the hit is chosen in C
					PED(ped)->m_curFightMove = PedFightLogic_DefendHitMove(false, direction, unk);
					break;
			}
			if (PED(ped)->m_nPedState == PED_GETUP && !Ped_IsPedHeadAbovePos((CPed*)ped, 0.0f))
				PED(ped)->m_curFightMove = FIGHTMOVE_HITONFLOOR;

			if (PED(ped)->m_nPedState == PED_FIGHT) {
				// Use the complete C animation manager at the original call boundary
				CAnimBlendAssociation *moveAssoc = AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, tFightMoves[PED(ped)->m_curFightMove].animId, 8.0f);
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetCurrentTime(moveAssoc,0.0f);
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetFinishCallback(moveAssoc,Ped_FinishFightMoveCB, ped);
				if (Ped_IsPlayer((CEntity*)ped))
					moveAssoc->speed = 1.2f;

				PED(ped)->m_takeAStepAfterAttack = false;
				PED(ped)->m_fightButtonPressure = 0;

			} else if (Ped_IsPlayer((CEntity*)ped) && PedWeapon(ped)->m_eWeaponType != WEAPONTYPE_UNARMED && PedWeapon(ped)->m_eWeaponType != WEAPONTYPE_BRASSKNUCKLE &&
					!WeaponInfo_IsFlagSet(WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType), WEAPONFLAG_FIGHTMODE)) {
				// Use the complete C animation manager at the original call boundary
				CAnimBlendAssociation *moveAssoc = AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, tFightMoves[PED(ped)->m_curFightMove].animId, 4.0f);
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetCurrentTime(moveAssoc,0.0f);
				moveAssoc->speed = 1.2f;

			} else {
				if (PED(ped)->m_nPedState != PED_AIM_GUN && PED(ped)->m_nPedState != PED_ATTACK)
					PedLogic_SetStoredState(PED(ped));

				if (PED(ped)->m_nWaitState != WAITSTATE_FALSE) {
					Ped_ClearWaitState((CPed*)ped);
					Ped_RestoreHeadingRate((CPed*)ped);
				}
				Ped_SetPedState((CEntity*)ped, PED_FIGHT);
				PED(ped)->m_fightButtonPressure = 0;
				PED(ped)->m_lastFightMove = FIGHTMOVE_IDLE;
				RpAnimBlendClumpRemoveAssociations(CLUMP(ped), ASSOC_REPEAT);
				CAnimBlendAssociation *walkStartAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_STARTWALK);
				if (walkStartAssoc) {
					walkStartAssoc->flags |= ASSOC_DELETEFADEDOUT;
					walkStartAssoc->blendDelta = -1000.0f;
				}
				CAnimBlendAssociation *walkStopAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_RUNSTOP1);
				if (!walkStopAssoc)
					walkStopAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_RUNSTOP2);
				if (walkStopAssoc) {
					walkStopAssoc->flags |= ASSOC_DELETEFADEDOUT;
					walkStopAssoc->blendDelta = -1000.0f;
					Ped_RestoreHeadingRate((CPed*)ped);
				}
				Ped_SetMoveState((CEntity*)ped, PEDMOVE_NONE);
				PED(ped)->m_nStoredMoveState = PEDMOVE_NONE;
				CAnimBlendAssociation *fightIdleAssoc;

				if (PedWeapon(ped)->m_eWeaponType != WEAPONTYPE_UNARMED) {
					CWeaponInfo *weaponInfo = WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType);
					if (GetFightIdleWithMeleeAnim(weaponInfo)) {
						// Use the complete C animation manager at the original call boundary
						fightIdleAssoc = AnimManager_AddAnimation(CLUMP(ped), weaponInfo->m_AnimToPlay, GetFightIdleWithMeleeAnim(weaponInfo));
					} else {
						// Use the complete C animation manager at the original call boundary
						fightIdleAssoc = AnimManager_AddAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_FIGHT_IDLE);
					}
				} else {
					// Use the complete C animation manager at the original call boundary
					fightIdleAssoc = AnimManager_AddAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_FIGHT_IDLE);
				}
				fightIdleAssoc->blendAmount = 1.0f;
				// Use the complete C animation manager at the original call boundary
				CAnimBlendAssociation *moveAssoc = AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, tFightMoves[PED(ped)->m_curFightMove].animId, 8.0f);
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetFinishCallback(moveAssoc,Ped_FinishFightMoveCB, ped);
				PED(ped)->m_fightState = FIGHTSTATE_NO_MOVE;
				PED(ped)->m_takeAStepAfterAttack = false;
				PED(ped)->bIsAttacking = true;
			}

			if (PED(ped)->m_pedInObjective && Ped_IsPlayer((CEntity*)PED(ped)->m_pedInObjective) && !Ped_IsPlayer((CEntity*)ped))
				PlayerPed_RemovePedFromMeleeList((CPed*)PED(ped)->m_pedInObjective, ped);
		}
	}
}

void
Ped_Fight(CPed *ped)
{
	CAnimBlendAssociation *currentAssoc, *animAssoc;
	bool fightWithWeapon = false;

	eWeaponType weapon = PedWeapon(ped)->m_eWeaponType;
	CWeaponInfo *weaponInfo = WeaponInfo_GetWeaponInfo(weapon);

	if (WeaponInfo_IsFlagSet(weaponInfo, WEAPONFLAG_FIGHTMODE) && weapon != WEAPONTYPE_UNARMED) {
		fightWithWeapon = true;
		tFightMoves[FIGHTMOVE_MELEE1].startFireTime = weaponInfo->m_fAnimFrameFire;
		tFightMoves[FIGHTMOVE_MELEE1].endFireTime = weaponInfo->m_fAnimLoopEnd;
		tFightMoves[FIGHTMOVE_MELEE2].startFireTime = weaponInfo->m_fAnim2FrameFire;
		tFightMoves[FIGHTMOVE_MELEE2].endFireTime = weaponInfo->m_fAnim2LoopEnd;
		tFightMoves[FIGHTMOVE_MELEE3].startFireTime = weaponInfo->m_fAnim2FrameFire;
		tFightMoves[FIGHTMOVE_MELEE3].endFireTime = weaponInfo->m_fAnim2LoopEnd;
	}

	switch (PED(ped)->m_curFightMove) {
		case FIGHTMOVE_NULL:
			return;
		case FIGHTMOVE_IDLE2NORM:
			PED(ped)->m_curFightMove = FIGHTMOVE_NULL;
			Ped_RestorePreviousState((CPed*)ped);

			// FIX: Uninitialized
			currentAssoc = nil;
			break;
		case FIGHTMOVE_IDLE:
			currentAssoc = nil;
			break;
		default:
			currentAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), tFightMoves[PED(ped)->m_curFightMove].animId);
			break;
	}

	if (PED(ped)->m_curFightMove == FIGHTMOVE_SHUFFLE_F && !currentAssoc)
		currentAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_FIGHT_SHUFFLE_B);

	if (Ped_IsPlayer((CEntity*)ped) && currentAssoc && weapon == WEAPONTYPE_KATANA) {
		if (PED(ped)->m_curFightMove == FIGHTMOVE_MELEE1 || PED(ped)->m_curFightMove == FIGHTMOVE_MELEE2) {
			static float streakDelay = 0.2f;

			if (tFightMoves[PED(ped)->m_curFightMove].startFireTime - streakDelay < currentAssoc->currentTime &&
				streakDelay + tFightMoves[PED(ped)->m_curFightMove].endFireTime > currentAssoc->currentTime) {
				// Enter the C special-effects controller with the original arguments
				SpecialFX_AddWeaponStreak(PedWeapon(ped)->m_eWeaponType);
			}
		}
	}

	if (!PED(ped)->bIsAttacking && Ped_IsPlayer((CEntity*)ped)) {
		if (currentAssoc) {
			currentAssoc->blendDelta = -1000.0f;
			currentAssoc->flags |= ASSOC_DELETEFADEDOUT;
			currentAssoc->flags &= ~ASSOC_RUNNING;
		}
		if (PED(ped)->m_takeAStepAfterAttack)
			Ped_EndFight((CPed*)ped, ENDFIGHT_WITH_A_STEP);
		else
			Ped_EndFight((CPed*)ped, ENDFIGHT_FAST);

	} else if (currentAssoc && PED(ped)->m_fightState > FIGHTSTATE_MOVE_FINISHED) {
		float animTime = currentAssoc->currentTime;
		FightMove *curMove = &tFightMoves[PED(ped)->m_curFightMove];
		if (curMove->hitLevel != HITLEVEL_NULL && animTime > curMove->startFireTime && animTime <= curMove->endFireTime && PED(ped)->m_fightState >= FIGHTSTATE_NO_MOVE) {

			if (animTime > curMove->startFireTime && animTime - currentAssoc->timeStep < curMove->startFireTime &&
				(Ped_IsPlayer((CEntity*)ped) || weapon != WEAPONTYPE_UNARMED)) {

				DMAudio_PlayOneShot(PHYS(ped)->m_audioEntityId, SOUND_MELEE_ATTACK_START, weapon << 8);
			}

			CVector touchingNodePos = V3(0.0f, 0.0f, 0.0f);

			// The node that hits is chosen in C
			Ped_TransformToNode((CPed*)ped, &touchingNodePos, (PedNode)PedFightLogic_StrikeNode(PED(ped)->m_curFightMove));

			Ped_FightStrike((CPed*)ped, &touchingNodePos, fightWithWeapon);
			PED(ped)->m_fightButtonPressure = 0;
			return;
		}

		if (curMove->hitLevel != HITLEVEL_NULL) {
			if (animTime > curMove->endFireTime && weaponInfo->m_AnimToPlay != ASSOCGRP_KNIFE) {
				if (Ped_IsPlayer((CEntity*)ped))
					currentAssoc->speed = 1.0f;
				else
					currentAssoc->speed = 0.8f;
			}

			if (Ped_IsPlayer((CEntity*)ped) && !nPlayerInComboMove && !fightWithWeapon) {
				if (curMove->comboFollowOnTime > 0.0f && PED(ped)->m_fightButtonPressure != 0 && animTime > curMove->comboFollowOnTime) {

					PED(ped)->m_lastFightMove = PED(ped)->m_curFightMove;
					// Notice that it increases fight move index, because we're in combo!
					// Use the complete C animation manager at the original call boundary
					animAssoc = AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, tFightMoves[++PED(ped)->m_curFightMove].animId, 8.0f);
					// Use the complete C association at the original native operation boundary
					AnimAssociation_SetFinishCallback(animAssoc,Ped_FinishFightMoveCB, ped);
					// Use the complete C association at the original native operation boundary
					AnimAssociation_SetCurrentTime(animAssoc,0.1f * animAssoc->hierarchy->totalLength);
					animAssoc->speed = 0.8f;
					PED(ped)->m_fightButtonPressure = 0;
					nPlayerInComboMove = 1;
				}
			}
		}

	} else if (PedWeapon(ped)->m_eWeaponType != WEAPONTYPE_UNARMED && PedWeapon(ped)->m_eWeaponType != WEAPONTYPE_BRASSKNUCKLE && !fightWithWeapon) {
		Ped_EndFight((CPed*)ped, ENDFIGHT_FAST);

	} else if (PED(ped)->m_fightButtonPressure != 0) {
		if (!Ped_IsPlayer((CEntity*)ped))
			Ped_Say((CEntity*)ped, SOUND_PED_ATTACK);

		if (PED(ped)->m_curFightMove != FIGHTMOVE_IDLE)
			PED(ped)->m_lastFightMove = PED(ped)->m_curFightMove;

		PED(ped)->m_curFightMove = Ped_IsPlayer((CEntity*)ped) ? Ped_ChooseAttackPlayer((CPed*)ped, PED(ped)->m_fightButtonPressure, fightWithWeapon) : Ped_ChooseAttackAI((CPed*)ped, PED(ped)->m_fightButtonPressure, fightWithWeapon);

		if (PED(ped)->m_curFightMove != FIGHTMOVE_IDLE) {

			// Use the complete C animation manager at the original call boundary
			animAssoc = AnimManager_BlendAnimation(CLUMP(ped), PED(ped)->m_curFightMove < FIGHTMOVE_MELEE1 ? ASSOCGRP_STD : weaponInfo->m_AnimToPlay,
				tFightMoves[PED(ped)->m_curFightMove].animId, 8.0f);

			// The speed of the animation is chosen in C, it is left as it is for weapons without one
			float newAnimSpeed;
			if (PedFightLogic_FightMoveAnimSpeed(weaponInfo->m_AnimToPlay, PedWeapon(ped)->m_eWeaponType, PED(ped)->m_curFightMove, &newAnimSpeed))
				animAssoc->speed = newAnimSpeed;

			if (PED(ped)->m_fightState == FIGHTSTATE_MOVE_FINISHED && animAssoc->currentTime != 0.0f) {
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetRun(animAssoc);
				if (!Ped_IsPlayer((CEntity*)ped))
					// Use the complete C association at the original native operation boundary
					AnimAssociation_SetCurrentTime(animAssoc,0.0f);
			}
			if (Ped_IsPlayer((CEntity*)ped))
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetCurrentTime(animAssoc,0.08f);

			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetFinishCallback(animAssoc,Ped_FinishFightMoveCB, ped);
			PED(ped)->m_fightButtonPressure = 0;
		}
		PED(ped)->m_fightState = FIGHTSTATE_NO_MOVE;
	} else if (PED(ped)->m_takeAStepAfterAttack && PED(ped)->m_curFightMove != FIGHTMOVE_SHUFFLE_F
#ifndef FIX_BUGS
		&& CheckForPedsOnGroundToAttack(ped, nil) == 4) {
#else
		&& CheckForPedsOnGroundToAttack(ped, nil) == PED_IN_FRONT_OF_ATTACKER) {
#endif
		PED(ped)->m_lastFightMove = PED(ped)->m_curFightMove;
		PED(ped)->m_curFightMove = FIGHTMOVE_SHUFFLE_F;
		animAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), tFightMoves[PED(ped)->m_curFightMove].animId);

		if (animAssoc) {
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetCurrentTime(animAssoc,0.0f);
			animAssoc->blendDelta = 4.0f;
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetRun(animAssoc);
		} else {
			// Use the complete C animation manager at the original call boundary
			animAssoc = AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, tFightMoves[PED(ped)->m_curFightMove].animId, 32.0f);
		}
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetFinishCallback(animAssoc,Ped_FinishFightMoveCB, ped);
		PED(ped)->m_fightState = FIGHTSTATE_NO_MOVE;
		PED(ped)->m_fightButtonPressure = 0;
		PED(ped)->m_takeAStepAfterAttack = false;

	} else if (PED(ped)->m_takeAStepAfterAttack) {
		Ped_EndFight((CPed*)ped, ENDFIGHT_FAST);

	} else if (PED(ped)->m_curFightMove == FIGHTMOVE_IDLE) {
		if ((*Timer_GetTimeInMilliseconds()) > PED(ped)->m_nWaitTimer) {
			Ped_EndFight((CPed*)ped, ENDFIGHT_NORMAL);
		}

	} else {
		PED(ped)->m_lastFightMove = PED(ped)->m_curFightMove;
		PED(ped)->m_curFightMove = FIGHTMOVE_IDLE;
		if (Ped_IsPlayer((CEntity*)ped))
			PED(ped)->m_nWaitTimer = (*Timer_GetTimeInMilliseconds()) + 500;
		else
			PED(ped)->m_nWaitTimer = (*Timer_GetTimeInMilliseconds()) + 2000;
	}
}

int32
Ped_ChooseAttackAI(CPed *ped, uint8 buttonPressure, bool fightWithWeapon)
{
	eWeaponType weapon = PedWeapon(ped)->m_eWeaponType;
	CWeaponInfo *weaponInfo = WeaponInfo_GetWeaponInfo(weapon);
	if (!fightWithWeapon && weapon != WEAPONTYPE_UNARMED && weapon != WEAPONTYPE_BRASSKNUCKLE) {
		return FIGHTMOVE_PUNCH;
	}

	if (!PED(ped)->m_pedInObjective)
		return FIGHTMOVE_IDLE;
	if (buttonPressure == 0)
		return FIGHTMOVE_IDLE;

	CVector distVec = VSub(EntityPos(PED(ped)->m_pedInObjective), EntityPos(ped)); // rouz edit (Claude)
	float dist = VMag(distVec);
	PED(ped)->m_fRotationDest = General_LimitRadianAngle(VHeading(distVec));
	PED(ped)->m_fRotationCur = PED(ped)->m_fRotationDest;

	// The choice itself is made in C, the facts about the target are looked up here
	PedAttackAIInput in;
	in.fightWithWeapon = fightWithWeapon;
	in.pedFlags = PED(ped)->m_pedStats->m_flags;
	in.dist = dist;
	in.targetOnGroundOrGettingUp = ONGROUNDORGETTINGUP(PED(ped)->m_pedInObjective);
	in.nastyGame = Game_nastyGame;
	in.targetIsPlayer = Ped_IsPlayer((CEntity*)PED(ped)->m_pedInObjective);
	in.targetDead = PED(PED(ped)->m_pedInObjective)->m_nPedState == PED_DEAD;
	in.weaponFlagGround2nd = WeaponInfo_IsFlagSet(weaponInfo, WEAPONFLAG_GROUND_2ND);
	in.weaponFlagGround3rd = WeaponInfo_IsFlagSet(weaponInfo, WEAPONFLAG_GROUND_3RD);
	in.curFightMove = PED(ped)->m_curFightMove;
	in.hasSecondFireAnim = !!GetSecondFireAnim(weaponInfo);
	in.hasFinishingAttackAnim = !!GetFinishingAttackAnim(weaponInfo);
	return PedFightLogic_ChooseAttackAI(&in,
		PedHeadNotAboveCB, PED(ped)->m_pedInObjective, General_GetRandomNumber);
}

int32
Ped_ChooseAttackPlayer(CPed *ped, uint8 buttonPressure, bool fightWithWeapon)
{
	CWeaponInfo *weaponInfo = WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType);
	const float maxAttackDist = 2.7f;
	float weaponAttackDist = 2.0f;
	CPed *victimPed = nil;
	CPed *walkUpTo = nil;
	CPed *groundAttackDeadPed = nil;
	CPed *groundAttackAlivePed = nil;
	if (fightWithWeapon)
		weaponAttackDist = weaponInfo->m_fRange;

	bool willWalkUp = false;
	PedFightMoves choosenMove = FIGHTMOVE_IDLE;
	int numPedsWeCanReach = 0;
	if (PED(ped)->m_takeAStepAfterAttack)
		willWalkUp = true;

	float groundAttackDeadAngle, groundAttackAliveAngle, walkAngle, victimAngle, distToVictim;

	for (int i = 0; i < PED(ped)->m_numNearPeds; ++i) {
		CPed *nearPed = PED(ped)->m_nearPeds[i];
		CVector distVec = VSub(EntityPos(nearPed), EntityPos(ped)); // rouz edit (Claude)
		float dist = VMag(distVec);
		if (dist < maxAttackDist) {
			float nearPedAngle = General_LimitRadianAngle(VHeading(distVec));
			PED(ped)->m_fRotationCur = General_LimitRadianAngle(PED(ped)->m_fRotationCur);
			// Delegate the angle to turn to the C implementation
			float neededTurn = PedFightLogic_NeededTurn(nearPedAngle, PED(ped)->m_fRotationCur);

			if (!ONGROUNDORGETTINGUP(nearPed) && PED(nearPed)->m_nWaitState != WAITSTATE_SUN_BATHE_IDLE) {
				if (!willWalkUp || neededTurn <= DEGTORAD(45.0f)) {

					if (neededTurn <= DEGTORAD(30.0f) || PED(nearPed)->m_pedInObjective == ped
						&& (PED(nearPed)->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT || PED(nearPed)->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS)) {

						if (dist < weaponAttackDist) {
							if (!victimPed
								|| PED(nearPed)->m_attackTimer < PED(victimPed)->m_attackTimer && PED(nearPed)->m_attackTimer > (*Timer_GetTimeInMilliseconds()) - 100) {
								victimPed = nearPed;
								victimAngle = nearPedAngle;
								distToVictim = dist;
							}
							++numPedsWeCanReach;
							
						} else {
							if (neededTurn < DEGTORAD(30.0f)) {
								walkUpTo = nearPed;
								walkAngle = nearPedAngle;
							}
						}
					}
				}
			} else if (Game_nastyGame && dist < 1.2f && neededTurn < DEGTORAD(55.0f)) {
				if (!Ped_DyingOrDead((CPed*)nearPed) || groundAttackDeadPed) {
					if (!Ped_IsPedHeadAbovePos((CPed*)nearPed, -0.3f)) {
						groundAttackAlivePed = nearPed;
						groundAttackAliveAngle = nearPedAngle;
					}
				} else {
					groundAttackDeadPed = nearPed;
					groundAttackDeadAngle = nearPedAngle;
				}
				++numPedsWeCanReach;

			} else if (dist > 1.4f && dist < maxAttackDist && neededTurn < DEGTORAD(30.0f)) {
				if (!walkUpTo) {
					walkUpTo = nearPed;
					walkAngle = nearPedAngle;
				}
#ifdef FIX_BUGS
				if(dist < 2.1f)
#endif
				++numPedsWeCanReach;
			}
		}
	}

	if (victimPed) {
		// The direction of the victim is worked out in C
		int16 dir = PedFightLogic_VictimDirection(victimAngle, PED(ped)->m_fRotationCur, numPedsWeCanReach, fightWithWeapon);
		int16 randVal = General_GetRandomNumber() & 3;
		switch (dir) {
			case 0: // forward
				// The move is chosen in C
				choosenMove = (PedFightMoves)PedFightLogic_ChooseForwardMovePlayer(fightWithWeapon, distToVictim, PED(ped)->m_nPedState == PED_FIGHT,
					PedWeapon(ped)->m_eWeaponType, weaponInfo->m_fRange, PED(ped)->m_lastFightMove, PED(ped)->m_curFightMove, !!GetFinishingAttackAnim(weaponInfo), randVal);
				break;
			default:
				// The move for the other directions is chosen in C
				choosenMove = (PedFightMoves)PedFightLogic_DirectionMove(dir);
				break;
		}

		// forward
		if (dir == 0) {
			PED(ped)->m_fRotationDest = General_LimitRadianAngle(victimAngle);
		} else {
			PED(ped)->m_fRotationDest = victimAngle - dir * DEGTORAD(60.0f);
			PED(ped)->m_fRotationDest = General_LimitRadianAngle(PED(ped)->m_fRotationDest);
		}
		
		PED(ped)->m_fRotationCur = PED(ped)->m_fRotationDest;
		Ped_Say((CEntity*)ped, SOUND_PED_ATTACK);

	} else if (groundAttackAlivePed || groundAttackDeadPed) {
		// The move against a ped on the ground is chosen in C
		choosenMove = (PedFightMoves)PedFightLogic_GroundMove(fightWithWeapon, WeaponInfo_IsFlagSet(weaponInfo, WEAPONFLAG_GROUND_2ND), WeaponInfo_IsFlagSet(weaponInfo, WEAPONFLAG_GROUND_3RD));
		if (groundAttackAlivePed)
			PED(ped)->m_fRotationDest = groundAttackAliveAngle;
		else
			PED(ped)->m_fRotationDest = groundAttackDeadAngle;

		PED(ped)->m_fRotationCur = PED(ped)->m_fRotationDest;
		PED(ped)->m_lookTimer = 0;
		if (groundAttackAlivePed)
			Ped_SetLookFlagEntity((CPed*)ped, (CEntity*)groundAttackAlivePed, 1, 0);
		else
			Ped_SetLookFlagEntity((CPed*)ped, (CEntity*)groundAttackDeadPed, 1, 0);

		Ped_SetLookTimer((CPed*)ped, 1500u);

	} else if (walkUpTo) {
		choosenMove = FIGHTMOVE_SHUFFLE_F;
		PED(ped)->m_fRotationCur = PED(ped)->m_fRotationDest = walkAngle;
		PED(ped)->m_lookTimer = 0;
		Ped_SetLookFlagEntity((CPed*)ped, (CEntity*)walkUpTo, true, false);
		Ped_SetLookTimer((CPed*)ped, 1500);

	} else if (fightWithWeapon) {
		// No enemy, fight with space
		// The move is chosen in C
		choosenMove = (PedFightMoves)PedFightLogic_ChooseNoEnemyWeaponMove(PedWeapon(ped)->m_eWeaponType, PED(ped)->m_lastFightMove, !!GetFinishingAttackAnim(weaponInfo));
	} else {
		// Max number GetRandomNumberInRange returns is max-1
		// The move is chosen in C from the random number
#ifdef FIX_BUGS
		choosenMove = (PedFightMoves)PedFightLogic_ChooseRandomUnarmedMove(General_GetRandomNumberInRangeInt(0,4));
#else
		choosenMove = (PedFightMoves)PedFightLogic_ChooseRandomUnarmedMove(General_GetRandomNumberInRangeInt(0,3));
#endif
	}
	return choosenMove;
}

void
Ped_EndFight(CPed *ped, uint8 endType)
{
	if (PED(ped)->m_nPedState != PED_FIGHT)
		return;

	PED(ped)->m_curFightMove = FIGHTMOVE_NULL;
	Ped_RestorePreviousState((CPed*)ped);
	CAnimBlendAssociation *animAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_FIGHT_IDLE);
	if (!animAssoc)
		animAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_MELEE_IDLE_FIGHTMODE);

	if (animAssoc)
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;

	switch (endType) {
		case ENDFIGHT_NORMAL:
			// Use the complete C animation manager at the original call boundary
			AnimManager_BlendAnimation(CLUMP(ped), PED(ped)->m_animGroup, ANIM_STD_IDLE, 8.0f);
			// Use the complete C animation manager at the original call boundary
			AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_FIGHT_2IDLE, 8.0f);
			break;
		case ENDFIGHT_WITH_A_STEP:
			// Use the complete C animation manager at the original call boundary
			AnimManager_BlendAnimation(CLUMP(ped), PED(ped)->m_animGroup, ANIM_STD_IDLE, 1.0f);
			// Use the complete C animation manager at the original call boundary
			AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_STARTWALK, 8.0f);
			break;
		case ENDFIGHT_FAST:
			// Use the complete C animation manager at the original call boundary
			AnimManager_BlendAnimation(CLUMP(ped), PED(ped)->m_animGroup, ANIM_STD_IDLE, 8.0f);
			// Use the complete C animation manager at the original call boundary
			AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_FIGHT_2IDLE, 8.0f)->speed = 2.0f;
			break;
		default:
			break;
	}
	PED(ped)->m_nWaitTimer = 0;
}

void
Ped_PlayHitSound(CPed *ped, CPed *hitTo)
{
	// That was very complicated to reverse for me...
	// First index is our fight move ID (from 1 to 17, total 17), second is the one of we fight with (from 18 to 27, total 10).
	enum {
		S37 = SOUND_FIGHT_37,
		S38 = SOUND_FIGHT_38,
		S39 = SOUND_FIGHT_39,
		S40 = SOUND_FIGHT_40,
		S41 = SOUND_FIGHT_41,
		S42 = SOUND_FIGHT_42,
		S43 = SOUND_FIGHT_43,
		S44 = SOUND_FIGHT_44,
		S45 = SOUND_FIGHT_45,
		S46 = SOUND_FIGHT_46,
		S47 = SOUND_FIGHT_47,
		S48 = SOUND_FIGHT_48,
		NO_SND = SOUND_NO_SOUND
	};
	const uint16 hitSoundsByFightMoves[17][10] = {
	  { S37, S46, S41, S41, S46, S46, S40, S41, S43, S40 },
	  { NO_SND, NO_SND, NO_SND, NO_SND, NO_SND, NO_SND, NO_SND, NO_SND, NO_SND, NO_SND },
	  { NO_SND, NO_SND, NO_SND, NO_SND, NO_SND, NO_SND, NO_SND, NO_SND, NO_SND, NO_SND },
	  { S46, S46, S46, S46, S37, S47, S37, S38, S43, S38 },
	  { S46, S46, S46, S46, S46, S46, S40, S41, S43, S46 },
	  { S46, S46, S46, S46, S46, S46, S40, S41, S43, S40 },
	  { S46, S46, S46, S46, S46, S46, S40, S41, S43, S40 },
	  { S46, S46, S37, S46, S37, S47, S40, S47, S43, S37 },
	  { S46, S46, S46, S46, S46, S46, S43, S44, S43, S43 },
	  { S37, S46, S46, S46, S38, S47, S40, S38, S43, S46 },
	  { S46, S37, S46, S37, S39, S46, S40, S39, S43, S37 },
	  { S46, S37, S46, S46, S38, S47, S40, S38, S43, S46 },
	  { S37, S37, S46, S46, S38, S47, S48, S38, S43, S37 },
	  { S46, S46, S46, S46, S37, S46, S40, S38, S43, S46 },
	  { S46, S46, S46, S37, S39, S46, S40, S39, S43, S46 },
	  { S37, S46, S46, S46, S37, S46, S40, S37, S43, S46 },
	  { S43, S43, S43, S43, S43, S43, S43, S43, S43, S43 }
	};

	eWeaponType weapon = PedWeapon(ped)->m_eWeaponType;
	CWeaponInfo *weaponInfo = WeaponInfo_GetWeaponInfo(weapon);
	if (weaponInfo->m_AnimToPlay == ASSOCGRP_KNIFE) {
		if (PED(ped)->m_curFightMove >= FIGHTMOVE_MELEE1) {
			if (PED(ped)->m_curFightMove == FIGHTMOVE_MELEE3) {
				DMAudio_PlayOneShot(PHYS(ped)->m_audioEntityId, SOUND_WEAPON_BAT_ATTACK, (weapon << 8) | ENTITY_TYPE_PED);
			} else {
				DMAudio_PlayOneShot(PHYS(ped)->m_audioEntityId, SOUND_WEAPON_KNIFE_ATTACK, (weapon << 8) | ENTITY_TYPE_PED);
			}
			return;
		}
	}

	// This is why first dimension is between FightMove 1 and 17.
	if (PED(ped)->m_curFightMove <= FIGHTMOVE_NULL || PED(ped)->m_curFightMove >= FIGHTMOVE_HITFRONT)
		return;

	uint16 soundId;

	// And ped is why second dimension is between 18 and 27.
	if (PED(hitTo)->m_curFightMove > FIGHTMOVE_GROUNDKICK && PED(hitTo)->m_curFightMove < FIGHTMOVE_IDLE2NORM) {
		soundId = hitSoundsByFightMoves[PED(ped)->m_curFightMove - FIGHTMOVE_STDPUNCH][PED(hitTo)->m_curFightMove - FIGHTMOVE_HITFRONT];

	} else {
		if (PED(hitTo)->m_nPedState == PED_DEAD || Ped_UseGroundColModel((CPed*)hitTo)) {	
			soundId = hitSoundsByFightMoves[PED(ped)->m_curFightMove - FIGHTMOVE_STDPUNCH][FIGHTMOVE_HITONFLOOR - FIGHTMOVE_HITFRONT];
		} else {
			soundId = hitSoundsByFightMoves[PED(ped)->m_curFightMove - FIGHTMOVE_STDPUNCH][FIGHTMOVE_HITFRONT - FIGHTMOVE_HITFRONT];
		}
	}

	if (soundId != NO_SND)
		DMAudio_PlayOneShot(PHYS(ped)->m_audioEntityId, soundId, (weapon << 8) | ENTITY_TYPE_PED);
}

bool
Ped_FightStrike(CPed *ped, CVector *touchedNodePosPtr, bool fightWithWeapon)
{
	//+ rouz edit (Claude)
	// The ped and its arguments as the C entry point takes them
	CVector touchedNodePos = *touchedNodePosPtr;
	//- rouz edit (Claude)
	CColModel *hisCol;
	CVector attackDistance;
	float maxDistanceToBeat;
	CPed *nearPed;
	CVector extendedTouchPoint;

	CWeaponInfo *weaponInfo = WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType);
	float radius = tFightMoves[PED(ped)->m_curFightMove].strikeRadius;
	if (fightWithWeapon)
		radius = weaponInfo->m_fRadius;

	if (PED(ped)->m_fightState == FIGHTSTATE_JUST_ATTACKED)
		return false;

	if (ped == (void*)FindPlayerPed() && fightWithWeapon && PedWeapon(ped)->m_eWeaponType != WEAPONTYPE_UNARMED)
		Glass_BreakGlassPhysically(touchedNodePos, radius);

	for (int i = 0; i < PED(ped)->m_numNearPeds; i++) {
		int8 pedFound = 0;
		nearPed = PED(ped)->m_nearPeds[i];
		if (!fightWithWeapon && PedWeapon(ped)->m_eWeaponType != WEAPONTYPE_UNARMED && PedWeapon(ped)->m_eWeaponType != WEAPONTYPE_BRASSKNUCKLE)
			maxDistanceToBeat = Entity_GetBoundRadius(ENT(nearPed)) + radius + 0.1f;
		else
			maxDistanceToBeat = Entity_GetBoundRadius(ENT(nearPed)) + radius;

		if ((ENT(nearPed)->bUsesCollision || PED(nearPed)->m_nPedState == PED_DEAD) && (PED(ped)->m_pedInObjective != (void*)FindPlayerPed() || nearPed == (void*)FindPlayerPed())) {
			CVector nearPedCentre;

			// Have to animate a skinned clump because the initial col model is useless
			hisCol = PedModelInfo_AnimatePedColModelSkinnedWorld((PedModelInfoC*)ModelRegistry_Get(ENT(nearPed)->m_modelIndex), CLUMP(nearPed)); // rouz edit (ChatGPT)

			nearPedCentre = BoundCentre(nearPed);
			CVector potentialAttackDistance = VSub(nearPedCentre, touchedNodePos); // rouz edit (Claude)

			// He can beat us
			if (sq(maxDistanceToBeat) > VMagSqr(potentialAttackDistance)) {

				for (int j = 0; j < hisCol->numSpheres; j++) {
					attackDistance = CVOf(hisCol->spheres[j].bounds.center);
					attackDistance = VSub(attackDistance, touchedNodePos); // rouz edit (Claude)
					CColSphere *hisPieces = hisCol->spheres;
					maxDistanceToBeat = hisPieces[j].bounds.radius + radius;

					// We can beat him too
					if (sq(maxDistanceToBeat) > VMagSqr(attackDistance)) {
						Ped_FightHitPed((CPed*)ped, nearPed, &touchedNodePos, &attackDistance, hisPieces[j].piece);
						pedFound = 1;
						break;
					}
				}
			}
			if (!pedFound && !fightWithWeapon) {
				extendedTouchPoint = VSub(touchedNodePos, EntityPos(ped)); // rouz edit (Claude)
				if (VDot(VSub(touchedNodePos, EntityPos(ped)), VSub(EntityPos(nearPed), EntityPos(ped))) > 0.f) { // rouz edit (Claude)
					if (PED(ped)->m_curFightMove == FIGHTMOVE_GROUNDKICK) {
						extendedTouchPoint = VAdd(extendedTouchPoint, VScale(Forward(ped), tFightMoves[FIGHTMOVE_GROUNDKICK].extendReachMultiplier)); // rouz edit (Claude)
					} else {
						extendedTouchPoint.x *= tFightMoves[PED(ped)->m_curFightMove].extendReachMultiplier;
						extendedTouchPoint.y *= tFightMoves[PED(ped)->m_curFightMove].extendReachMultiplier;
					}
					pedFound = -1;
					extendedTouchPoint = VAdd(extendedTouchPoint, EntityPos(ped)); // rouz edit (Claude)
				}
			}
			if (pedFound == -1) {
				CVector nearPedCentre = BoundCentre(nearPed);
				if (sq(maxDistanceToBeat) > VMagSqr(VSub(nearPedCentre, extendedTouchPoint))) { // rouz edit (Claude)

					for (int j = 0; j < hisCol->numSpheres; j++) {
						attackDistance = CVOf(hisCol->spheres[j].bounds.center);
						attackDistance = VSub(attackDistance, extendedTouchPoint); // rouz edit (Claude)
						CColSphere* hisPieces = hisCol->spheres;
						float maxDistanceToBeat2 = hisPieces[j].bounds.radius + tFightMoves[PED(ped)->m_curFightMove].strikeRadius;

						// We can beat him too
						if (sq(maxDistanceToBeat2) > VMagSqr(attackDistance)) {
							Ped_FightHitPed((CPed*)ped, nearPed, &extendedTouchPoint, &attackDistance, hisPieces[j].piece);
							break;
						}
					}
				}
			}
		}
	}


	if (PED(ped)->m_fightState == FIGHTSTATE_NO_MOVE)
		PED(ped)->m_fightState = FIGHTSTATE_1;

	PV3(PED(ped)->m_vecHitLastPos) = touchedNodePos;
	return false;
}

void
Ped_FightHitPed(CPed *ped, CPed *victim, CVector *touchPointPtr, CVector *dirPtr, int16 piece)
{
	//+ rouz edit (Claude)
	// The ped and its arguments as the C entry point takes them
	CVector touchPoint = *touchPointPtr;
	CVector dir = *dirPtr;
	//- rouz edit (Claude)
	if (Ped_IsPlayer((CEntity*)victim) && PED(victim)->m_nPedState == PED_GETUP)
		return;

	CWeaponInfo *weaponInfo = WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType);
	bool fightingWithWeapon = false;
	int damageMult = tFightMoves[PED(ped)->m_curFightMove].damage * ((General_GetRandomNumber() & 1) + 2) + 1;

	if (WeaponInfo_IsFlagSet(weaponInfo, WEAPONFLAG_FIGHTMODE)) {
		fightingWithWeapon = true;
		if (PED(ped)->m_curFightMove >= FIGHTMOVE_MELEE1) {
			damageMult = weaponInfo->m_nDamage;
			if (PED(ped)->m_curFightMove == FIGHTMOVE_MELEE3 && PedWeapon(ped)->m_eWeaponType != WEAPONTYPE_SCREWDRIVER)
				damageMult *= 5;
		}
	}

	if (Ped_IsPlayer((CEntity*)ped)) {
		if (PLAYER(ped)->m_bAdrenalineActive)
			damageMult = 20;
	} else if (!fightingWithWeapon) {
		damageMult *= PED(ped)->m_pedStats->m_attackStrength;
	}

	float oldVictimHealth = PED(victim)->m_fHealth;
	CVector bloodPos = VAdd(VScale(dir, 0.5f), touchPoint); // rouz edit (Claude)
	CVector2D diff = V2Of(VSub(EntityPos(ped), EntityPos(victim)));
	int direction = PedLocalDir(victim, diff);

	bool brassKnucklePunch = false;
	if (PedWeapon(ped)->m_eWeaponType == WEAPONTYPE_BRASSKNUCKLE) {
		if (PED(ped)->m_curFightMove == FIGHTMOVE_PUNCHHOOK || PED(ped)->m_curFightMove == FIGHTMOVE_PUNCHJAB || PED(ped)->m_curFightMove == FIGHTMOVE_BACKLEFT ||
			PED(ped)->m_curFightMove == FIGHTMOVE_STDPUNCH || PED(ped)->m_curFightMove == FIGHTMOVE_PUNCH) {
			brassKnucklePunch = true;
			damageMult *= 1.5f;
		}
	}
	Ped_ReactToAttack((CEntity*)victim, (CEntity*)ped);

	// Mostly unused. if > 5, ANIM_HIT_BIGSTEP will be run, that's it.
	int unk2;
	if (PedWeapon(ped)->m_eWeaponType != WEAPONTYPE_UNARMED && PedWeapon(ped)->m_eWeaponType != WEAPONTYPE_BRASSKNUCKLE &&
		!Ped_IsPlayer((CEntity*)victim) && !fightingWithWeapon)
		unk2 = 101;
	else
		unk2 = damageMult;

	Ped_StartFightDefend((CEntity*)victim, direction, tFightMoves[PED(ped)->m_curFightMove].hitLevel, unk2);
	Ped_PlayHitSound((CPed*)ped, victim);
	PED(ped)->m_fightState = FIGHTSTATE_JUST_ATTACKED;
	RpAnimBlendClumpGetAssociation(CLUMP(ped), tFightMoves[PED(ped)->m_curFightMove].animId)->speed = 0.6f;

	if (!Ped_DyingOrDead((CPed*)victim)) {
		if(fightingWithWeapon)
			Ped_InflictDamage((CEntity*)victim, (CEntity*)ped, PedWeapon(ped)->m_eWeaponType, damageMult, (ePedPieceTypes)piece, direction);
		else
			Ped_InflictDamage((CEntity*)victim, (CEntity*)ped, WEAPONTYPE_UNARMED, damageMult * 3.0f, (ePedPieceTypes)piece, direction);
	}

	if (Game_nastyGame && weaponInfo->m_AnimToPlay == ASSOCGRP_KNIFE && PED(ped)->m_curFightMove >= FIGHTMOVE_MELEE1
		&& Entity_IsOnScreen((CEntity*)victim)) {

		static float particleRightLen = 0.05f;
		static float particleUpLen = 0.05f;

		// Just for particles. We will restore it below.
		dir = VScale(dir, 1.0f/((20.0f * VMag(dir)))); // rouz edit (Claude)
		if (PED(ped)->m_curFightMove == FIGHTMOVE_MELEE1) {
			float rightMult = -particleRightLen;
			dir = VAdd(dir, VAdd(VScale(Up(ped), particleUpLen), VScale(Right(ped), rightMult))); // rouz edit (Claude)

		} else if (PED(ped)->m_curFightMove == FIGHTMOVE_MELEE2) {
			float upMult = 2.0f * particleUpLen;
			dir = VAdd(dir, VAdd(VScale(Right(ped), particleRightLen), VScale(Up(ped), upMult))); // rouz edit (Claude)
		}
		AddParticle(PARTICLE_BLOOD_SPURT, bloodPos, dir, nil, 0.0f, 0, 0, 0, 0);
		AddParticle(PARTICLE_BLOOD_SPURT, bloodPos, dir, nil, 0.0f, 0, 0, 0, 0);
		if (Ped_IsPlayer((CEntity*)ped)) {
			AddParticle(PARTICLE_BLOOD_SPURT, bloodPos, dir, nil, 0.0f, 0, 0, 0, 0);
			AddParticle(PARTICLE_BLOOD_SPURT, bloodPos, dir, nil, 0.0f, 0, 0, 0, 0);
		}
		if (!(General_GetRandomNumber() & 3)) {
			AddParticle(PARTICLE_TEST, bloodPos, dir, nil, 0.0f, 0, 0, 0, 0);
		}
	} else if (Game_nastyGame && (tFightMoves[PED(ped)->m_curFightMove].hitLevel > HITLEVEL_MEDIUM || fightingWithWeapon)
			&& Entity_IsOnScreen((CEntity*)victim)) {

		// Just for particles. We will restore it below.
		dir = VScale(dir, 1.0f/((10.0f * VMag(dir)))); // rouz edit (Claude)
		for (int i = 0; i < 4; i++) {
			AddParticle(PARTICLE_BLOOD, bloodPos, dir, nil, 0.0f, 0, 0, 0, 0);
		}
	}

	eWeaponType weaponType = PedWeapon(ped)->m_eWeaponType;
	if (!fightingWithWeapon) {
		if (!ONGROUND(victim)) {
			float curVictimHealth = PED(victim)->m_fHealth;
			if (curVictimHealth > 0.0f
				&& (curVictimHealth < 30.0f && oldVictimHealth > 30.0f
					|| weaponType != WEAPONTYPE_UNARMED && weaponType != WEAPONTYPE_BRASSKNUCKLE && Ped_IsPlayer((CEntity*)ped)
					|| PED(victim)->m_pedStats->m_flags & STAT_ONE_HIT_KNOCKDOWN || brassKnucklePunch)) {

				Ped_SetFall((CPed*)victim, 0, (AnimationId)(direction + ANIM_STD_HIGHIMPACT_FRONT), 0);
				if (PED(victim)->m_nPedState == PED_FALL)
					PED(victim)->bIsStanding = false;
			}
		}
	}

	if (PED(victim)->m_nPedState == PED_DIE || !PED(victim)->bIsStanding) {
		dir = VSub(EntityPos(victim), EntityPos(ped)); // rouz edit (Claude)
		dir = VNormalise(dir);
		dir.z = 1.0f;
		PED(victim)->bIsStanding = false;

		// Delegate the strength of the push to the C implementation
		float moveMult = PedLogic_FightMoveMult(damageMult, fightingWithWeapon, PED(ped)->m_curFightMove == FIGHTMOVE_GROUNDKICK, PED(victim)->m_nPedState == PED_DIE);

		MoveForce(victim, VScale(dir, moveMult * 0.6)); // rouz edit (Claude)
	}

	if (weaponType != WEAPONTYPE_KNIFE && weaponType != WEAPONTYPE_MACHETE
		&& weaponType != WEAPONTYPE_KATANA && weaponType != WEAPONTYPE_CHAINSAW) {

		if (PED(victim)->m_nPedType == PEDTYPE_COP)
			Events_RegisterEntity(EVENT_ASSAULT_POLICE, EVENT_ENTITY_PED, (CEntity*)victim, ped, 2000);
		else
			Events_RegisterEntity(EVENT_ASSAULT, EVENT_ENTITY_PED, (CEntity*)victim, ped, 2000);
	} else {
		if (PED(victim)->m_nPedType == PEDTYPE_COP)
			Events_RegisterEntity(EVENT_ASSAULT_NASTYWEAPON_POLICE, EVENT_ENTITY_PED, (CEntity*)victim, ped, 2000);
		else
			Events_RegisterEntity(EVENT_ASSAULT_NASTYWEAPON, EVENT_ENTITY_PED, (CEntity*)victim, ped, 2000);
	}
}

void
Ped_FinishFightMoveCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;

	if (tFightMoves[PED(ped)->m_curFightMove].animId == animAssoc->animId) {
		PED(ped)->m_fightState = FIGHTSTATE_MOVE_FINISHED;
		animAssoc->blendDelta = -1000.0f;
	}
}

void
Ped_LoadFightData(void)
{
	float startFireTime, endFireTime, comboFollowOnTime, strikeRadius, extendReachMultiplier;
	int damage, flags;
	char line[256], moveName[32], animName[32], hitLevel;
	int moveId = 0;

	CAnimBlendAssociation *animAssoc;

	size_t bp, buflen;
	int lp, linelen;

	buflen = FileMgr_LoadFile("DATA\\fistfite.dat", work_buff, sizeof(work_buff), "r");

	for (bp = 0; bp < buflen; ) {
		// read file line by line
		for (linelen = 0; work_buff[bp] != '\n' && bp < buflen; bp++) {
			line[linelen++] = work_buff[bp];
		}
		bp++;
		line[linelen] = '\0';

		// skip white space
		for (lp = 0; line[lp] <= ' ' && line[lp] != '\0'; lp++);

		if (line[lp] == '\0' ||
			line[lp] == '#')
			continue;

		sscanf(
			&line[lp],
			"%s %f %f %f %f %f %c %s %d %d",
			moveName,
			&startFireTime,
			&endFireTime,
			&comboFollowOnTime,
			&strikeRadius,
			&extendReachMultiplier,
			&hitLevel,
			animName,
			&damage,
			&flags);

		if (strncmp(moveName, "ENDWEAPONDATA", 13) == 0)
			return;

		tFightMoves[moveId].startFireTime = startFireTime / 30.0f;
		tFightMoves[moveId].endFireTime = endFireTime / 30.0f;
		tFightMoves[moveId].comboFollowOnTime = comboFollowOnTime / 30.0f;
		tFightMoves[moveId].strikeRadius = strikeRadius;
		tFightMoves[moveId].extendReachMultiplier = extendReachMultiplier;
		tFightMoves[moveId].damage = damage;
		tFightMoves[moveId].flags = flags;

		switch (hitLevel) {
			case 'G':
				tFightMoves[moveId].hitLevel = HITLEVEL_GROUND;
				break;
			case 'H':
				tFightMoves[moveId].hitLevel = HITLEVEL_HIGH;
				break;
			case 'L':
				tFightMoves[moveId].hitLevel = HITLEVEL_LOW;
				break;
			case 'M':
				tFightMoves[moveId].hitLevel = HITLEVEL_MEDIUM;
				break;
			case 'N':
				tFightMoves[moveId].hitLevel = HITLEVEL_NULL;
				break;
			default:
				break;
		}

		if (strcmp(animName, "default") != 0) {
			if (strcmp(animName, "null") != 0) {
				// Use the complete C animation manager at the original call boundary
				animAssoc = AnimManager_GetAnimAssociationByName(ASSOCGRP_STD, animName);
				tFightMoves[moveId].animId = (AnimationId)animAssoc->animId;
			} else {
				tFightMoves[moveId].animId = ANIM_STD_WALK;
			}
		}
		moveId++;
	}
}

void
Ped_SetInvestigateEvent(CPed *ped, int32 event, float posX, float posY, float distanceToCountDone, uint16 time, float angle)
{
	//+ rouz edit (Claude)
	// The ped and its arguments as the C entry point takes them
	CVector2D pos = V2(posX, posY);
	//- rouz edit (Claude)
	if (!Ped_IsPedInControl((CEntity*)ped) || PED(ped)->CharCreatedBy == MISSION_CHAR)
		return;

	PedLogic_SetStoredState(PED(ped));
	PED(ped)->bFindNewNodeAfterStateRestore = false;
	Ped_SetPedState((CEntity*)ped, PED_INVESTIGATE);
	PED(ped)->m_chatTimer = (*Timer_GetTimeInMilliseconds()) + time;
	PED(ped)->m_eventType = event;
	PV2(PED(ped)->m_eventOrThreat) = pos;
	PED(ped)->m_distanceToCountSeekDone = distanceToCountDone;
	PED(ped)->m_fAngleToEvent = angle;

	if (PED(ped)->m_eventType >= EVENT_ICECREAM)
		PED(ped)->m_lookTimer = 0;
	else
		// Use the complete C animation manager at the original call boundary
		AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_HANDSCOWER, 4.0f);

}

_Static_assert(EVENT_EXPLOSION == 13 && EVENT_ICECREAM == 20 && EVENT_SHOPSTALL == 22, "Event types are mirrored in PedFightLogic.c");

void
Ped_InvestigateEvent(CPed *ped)
{
	CAnimBlendAssociation *animAssoc;
	AnimationId animToPlay;
	AssocGroupId animGroup;

	if (PED(ped)->m_nWaitState == WAITSTATE_TURN180)
		return;

	if ((*Timer_GetTimeInMilliseconds()) > PED(ped)->m_chatTimer) {

		if (PED(ped)->m_chatTimer) {
			if (PED(ped)->m_eventType < EVENT_UNK)
				Ped_SetWaitState((CEntity*)ped, WAITSTATE_TURN180, nil);

			PED(ped)->m_chatTimer = 0;
		} else {
			Ped_ClearInvestigateEvent((CPed*)ped);
		}
		return;
	}

	CVector2D vecDist = V2Sub(PV2(PED(ped)->m_eventOrThreat), V2Of(EntityPos(ped))); // rouz edit (Claude)
	float distSqr = V2MagSqr(vecDist);
	if (sq(PED(ped)->m_distanceToCountSeekDone) >= distSqr) {

		PED(ped)->m_fRotationDest = General_GetRadianAngleBetweenPoints(vecDist.x, vecDist.y, 0.0f, 0.0f);
		Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);

		switch (PED(ped)->m_eventType) {
			case EVENT_DEAD_PED:
			case EVENT_HIT_AND_RUN:
			case EVENT_HIT_AND_RUN_COP:

				if ((*Timer_GetTimeInMilliseconds()) > PED(ped)->m_lookTimer) {
					animAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_ROADCROSS);

					if (animAssoc) {
						animAssoc->blendDelta = -8.0f;
						animAssoc->flags |= ASSOC_DELETEFADEDOUT;
						if (PED(ped)->m_pEventEntity)
							Ped_SetLookFlagEntity((CPed*)ped, (CEntity*)PED(ped)->m_pEventEntity, true, false);

						Ped_SetLookTimer((CPed*)ped, General_GetRandomNumberInRangeInt(1500, 4000));

					} else if (General_GetRandomNumber() & 3) {
						Ped_ClearLookFlag((CPed*)ped);
						// Use the complete C animation manager at the original call boundary
						AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_ROADCROSS, 4.0f);

						Ped_SetLookTimer((CPed*)ped, General_GetRandomNumberInRangeInt(1000, 2500));
						Ped_Say((CEntity*)ped, SOUND_PED_CHAT_EVENT);

					} else {
						Ped_ClearInvestigateEvent((CPed*)ped);
					}
				}
				break;
			case EVENT_FIRE:
			case EVENT_EXPLOSION:

				if (PED(ped)->bHasACamera && (*Timer_GetTimeInMilliseconds()) > PED(ped)->m_lookTimer) {
					animAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_IDLE_CAM);
					if (!animAssoc)
						animAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_IDLE);

					if (animAssoc && animAssoc->animId == ANIM_STD_IDLE_CAM) {
						// Use the complete C animation manager at the original call boundary
						AnimManager_BlendAnimation(CLUMP(ped), PED(ped)->m_animGroup, ANIM_STD_IDLE, 4.0f);
						Ped_SetLookTimer((CPed*)ped, General_GetRandomNumberInRangeInt(1000, 2500));

					} else if (General_GetRandomNumber() & 3) {
						// Use the complete C animation manager at the original call boundary
						AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_IDLE_CAM, 4.0f);
						Ped_SetLookTimer((CPed*)ped, General_GetRandomNumberInRangeInt(2500, 5000));
						if (!Game_germanGame)
							Ped_Say((CEntity*)ped, SOUND_PED_CHAT_EVENT);

					} else {
						PED(ped)->m_chatTimer = 0;
					}

				} else if ((*Timer_GetTimeInMilliseconds()) > PED(ped)->m_lookTimer) {
					animAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_IDLE);
					if (!animAssoc)
						animAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_IDLE_HBHB);

					if (!animAssoc)
						animAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_XPRESS_SCRATCH);

					if (animAssoc && animAssoc->animId == ANIM_STD_IDLE) {
						if (General_GetRandomNumber() & 1)
							animToPlay = ANIM_STD_IDLE_HBHB;
						else
							animToPlay = ANIM_STD_XPRESS_SCRATCH;

						// Use the complete C animation manager at the original call boundary
						AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, animToPlay, 4.0f);
						Ped_SetLookTimer((CPed*)ped, General_GetRandomNumberInRangeInt(1500, 4000));

					} else if (animAssoc && animAssoc->animId == ANIM_STD_IDLE_HBHB) {
						animAssoc->blendDelta = -8.0f;
						animAssoc->flags |= ASSOC_DELETEFADEDOUT;
						if (General_GetRandomNumber() & 1) {
							animToPlay = ANIM_STD_IDLE;
							animGroup = PED(ped)->m_animGroup;
						} else {
							animToPlay = ANIM_STD_XPRESS_SCRATCH;
							animGroup = ASSOCGRP_STD;
						}

						// Use the complete C animation manager at the original call boundary
						AnimManager_BlendAnimation(CLUMP(ped), animGroup, animToPlay, 4.0f);
						Ped_SetLookTimer((CPed*)ped, General_GetRandomNumberInRangeInt(1000, 2500));

					} else {
						if (General_GetRandomNumber() & 1) {
							animToPlay = ANIM_STD_IDLE;
							animGroup = PED(ped)->m_animGroup;
						} else {
							animToPlay = ANIM_STD_IDLE_HBHB;
							animGroup = ASSOCGRP_STD;
						}

						// Use the complete C animation manager at the original call boundary
						AnimManager_BlendAnimation(CLUMP(ped), animGroup, animToPlay, 4.0f);
						Ped_SetLookTimer((CPed*)ped, General_GetRandomNumberInRangeInt(1000, 2500));
					}
					if (!Game_germanGame)
						Ped_Say((CEntity*)ped, SOUND_PED_CHAT_EVENT);
				}
				break;
			case EVENT_ICECREAM:
			case EVENT_SHOPSTALL:

				PED(ped)->m_fRotationDest = PED(ped)->m_fAngleToEvent;
				if ((*Timer_GetTimeInMilliseconds()) > PED(ped)->m_lookTimer) {

					if (PED(ped)->m_lookTimer) {
						animAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_ROADCROSS);

						if (animAssoc) {
							animAssoc->blendDelta = -8.0f;
							animAssoc->flags |= ASSOC_DELETEFADEDOUT;
							if (PED(ped)->m_eventType == EVENT_ICECREAM)
								animToPlay = ANIM_STD_CHAT;
							else
								animToPlay = ANIM_STD_XPRESS_SCRATCH;
							// Use the complete C animation manager at the original call boundary
							AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, animToPlay,4.0f);
							Ped_SetLookTimer((CPed*)ped, General_GetRandomNumberInRangeInt(2000, 5000));

						} else {
							animAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_CHAT);
							if (animAssoc) {
								animAssoc->blendDelta = -8.0f;
								animAssoc->flags |= ASSOC_DELETEFADEDOUT;
								Ped_ClearInvestigateEvent((CPed*)ped);
							} else {
								animAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_XPRESS_SCRATCH);
								if (animAssoc) {
									animAssoc->blendDelta = -8.0f;
									animAssoc->flags |= ASSOC_DELETEFADEDOUT;
								}
								Ped_ClearInvestigateEvent((CPed*)ped);
							}
						}
					} else {
						// Use the complete C animation manager at the original call boundary
						AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_ROADCROSS, 4.0f);
						Ped_SetLookTimer((CPed*)ped, General_GetRandomNumberInRangeInt(1000, 2500));
					}
				}
				break;
			default:
				return;
		}
	} else {
		PED(ped)->m_vecSeekPos.x = PED(ped)->m_eventOrThreat.x;
		PED(ped)->m_vecSeekPos.y = PED(ped)->m_eventOrThreat.y;
		PED(ped)->m_vecSeekPos.z = MAT(ped)->pz;
		Ped_Seek((CPed*)ped);

		// Delegate the choice of the move state to the C implementation
		int approach = PedFightLogic_InvestigateApproach(PED(ped)->m_eventType, distSqr, PED(ped)->m_distanceToCountSeekDone);
		if (approach != PEDFIGHT_CHECK_CROWD) {
			Ped_SetMoveState((CEntity*)ped, (eMoveState)approach);
			return;
		}

		bool willStandStill = false;
		for (int i = 0; i < PED(ped)->m_numNearPeds; i++) {
			if (V2MagSqr(V2Sub(PV2(PED(ped)->m_eventOrThreat), V2Of(EntityPos(PED(ped)->m_nearPeds[i])))) < sq(0.4f)) { // rouz edit (Claude)
				Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
				willStandStill = true;
				break;
			}
		}

		if (!willStandStill)
			Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
	}
}

void
Ped_ClearInvestigateEvent(CPed *ped)
{
	CAnimBlendAssociation *animAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_ROADCROSS);
	if (!animAssoc)
		animAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_XPRESS_SCRATCH);
	if (!animAssoc)
		animAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_IDLE_HBHB);
	if (!animAssoc)
		animAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_CHAT);
	if (animAssoc) {
		animAssoc->blendDelta = -8.0f;
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}
	if (PED(ped)->m_eventType > EVENT_EXPLOSION)
		PED(ped)->m_chatTimer = (*Timer_GetTimeInMilliseconds()) + 15000;

	PED(ped)->bGonnaInvestigateEvent = false;
	PED(ped)->m_pEventEntity = nil;
	Ped_ClearLookFlag((CPed*)ped);
	Ped_RestorePreviousState((CPed*)ped);
	if(PED(ped)->m_nMoveState == PEDMOVE_NONE || PED(ped)->m_nMoveState == PEDMOVE_STILL)
		Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
}

bool
Ped_InflictDamage(CEntity *pedEnt, CEntity *damagedBy, int32 method, float damage, int32 pedPiece, uint8 direction)
{
	//+ rouz edit (Claude)
	// The ped and its arguments as the C entry point takes them
	CPed *ped = (CPed*)pedEnt;
	//- rouz edit (Claude)
	CPlayerPed *player = FindPlayerPed();
	float dieDelta = 4.0f;
	float dieSpeed = 0.0f;
	AnimationId dieAnim = ANIM_STD_KO_FRONT;
	bool headShot = false;
	bool willLinger = false;
	int random;

	if (damagedBy == (void*)FindPlayerPed() && damagedBy != pedEnt && damage > 3.0f)
		++World_Players[World_PlayerInFocus].m_nHavocLevel;

	if ((CPed*)player == ped) {
		if (!PLAYER(player)->m_bCanBeDamaged)
			return false;

		if (damagedBy && (ENT(damagedBy)->m_type == ENTITY_TYPE_PED) && PED(damagedBy)->m_nPedType == PEDTYPE_GANG7)
			return false;

		if ((method == WEAPONTYPE_FLAMETHROWER || method == WEAPONTYPE_MOLOTOV) && World_Players[World_PlayerInFocus].m_bFireproof)
			return false;

		PlayerPed_AnnoyPlayerPed((CPed*)player, false);
	}

	if (Ped_DyingOrDead((CPed*)ped))
		return false;

	if (method == WEAPONTYPE_DROWNING && !PED(ped)->bDrownsInWater)
		return false;

	if (!ENT(ped)->bUsesCollision && (!PED(ped)->bInVehicle || PED(ped)->m_nPedState != PED_DRIVING) && method != WEAPONTYPE_DROWNING)
		return false;

	if (ENT(ped)->bOnlyDamagedByPlayer && damagedBy != (CEntity*)player && damagedBy != (CEntity*)FindPlayerVehicle() &&
		method != WEAPONTYPE_DROWNING && method != WEAPONTYPE_EXPLOSION)
		return false;

	float healthImpact;
	if (Ped_IsPlayer((CEntity*)ped))
		healthImpact = damage * 0.33f;
	else
		healthImpact = damage * PED(ped)->m_pedStats->m_defendWeakness;

	if (!Ped_IsPlayer((CEntity*)ped) &&
		(method == WEAPONTYPE_SCREWDRIVER || method == WEAPONTYPE_KNIFE || (method >= WEAPONTYPE_CLEAVER && method <= WEAPONTYPE_CHAINSAW)))
		PED(ped)->m_bleedCounter = 200;

	bool detectDieAnim = true;
	if (PED(ped)->m_nPedState == PED_GETUP) {
		if (!Ped_IsPedHeadAbovePos((CPed*)ped, -0.3f)) {
			// Use the complete C animation plugin API with explicit overload and render arguments
			if (RpAnimBlendClumpGetFirstAssociationWithMask(CLUMP(ped), ASSOC_FRONTAL))
				dieAnim = ANIM_STD_HIT_FLOOR_FRONT;
			else
				dieAnim = ANIM_STD_HIT_FLOOR;
			dieDelta *= 2.0f;
			dieSpeed = 0.5f;
			detectDieAnim = false;
		}
	} else if (PED(ped)->m_nPedState == PED_FALL) {
		// Use the complete C animation plugin API with explicit overload and render arguments
		CAnimBlendAssociation *fallAssoc = RpAnimBlendClumpGetFirstAssociationWithMask(CLUMP(ped), ASSOC_PARTIAL);
		// Use the complete C association at the original native operation boundary
		if (!fallAssoc || AnimAssociation_IsRunning(fallAssoc)) {
			if (fallAssoc && fallAssoc->blendDelta >= 0.0f)
				dieAnim = ANIM_STD_NUM;
			else
				dieAnim = ANIM_STD_KO_FRONT;
		} else {
			if (fallAssoc->flags & ASSOC_FRONTAL)
				dieAnim = ANIM_STD_HIT_FLOOR_FRONT;
			else
				dieAnim = ANIM_STD_HIT_FLOOR;

			dieDelta *= 2.0f;
			dieSpeed = 0.5f;
		}
		detectDieAnim = false;
	}

	if (detectDieAnim) {
		switch (method) {
			case WEAPONTYPE_UNARMED:
			case WEAPONTYPE_BRASSKNUCKLE:
				if (ENT(ped)->bMeleeProof)
					return false;

				if (PED(ped)->m_nPedState == PED_FALL) {
					if (Ped_IsPedHeadAbovePos((CPed*)ped, -0.3f)) {
						dieAnim = ANIM_STD_NUM;
					} else {
						// Use the complete C animation plugin API with explicit overload and render arguments
						if (RpAnimBlendClumpGetFirstAssociationWithMask(CLUMP(ped), ASSOC_FRONTAL))
							dieAnim = ANIM_STD_HIT_FLOOR_FRONT;
						else
							dieAnim = ANIM_STD_HIT_FLOOR;
						dieDelta = dieDelta * 2.0f;
						dieSpeed = 0.5f;
					}
				} else {
					// The animation for the direction of the hit is chosen in C
					dieAnim = (AnimationId)PedLogic_HighImpactAnim(direction, dieAnim);
				}
				break;
			case WEAPONTYPE_SCREWDRIVER:
			case WEAPONTYPE_GOLFCLUB:
			case WEAPONTYPE_NIGHTSTICK:
			case WEAPONTYPE_KNIFE:
			case WEAPONTYPE_BASEBALLBAT:
			case WEAPONTYPE_HAMMER:
			case WEAPONTYPE_CLEAVER:
			case WEAPONTYPE_MACHETE:
			case WEAPONTYPE_KATANA:
			case WEAPONTYPE_CHAINSAW:
				if (ENT(ped)->bMeleeProof)
					return false;

				if (method != WEAPONTYPE_KATANA ||
					damagedBy != (void*)FindPlayerPed()
					|| PED(FindPlayerPed())->m_nPedState != PED_FIGHT
					|| PED(FindPlayerPed())->m_curFightMove != FIGHTMOVE_MELEE1 && PED(FindPlayerPed())->m_curFightMove != FIGHTMOVE_MELEE2
					|| General_GetRandomNumber() & 3) {

					if (PED(ped)->m_nPedState == PED_FALL) {
						if (Ped_IsPedHeadAbovePos((CPed*)ped, -0.3f)) {
							dieAnim = ANIM_STD_NUM;
						} else {
							// Use the complete C animation plugin API with explicit overload and render arguments
							if (RpAnimBlendClumpGetFirstAssociationWithMask(CLUMP(ped), ASSOC_FRONTAL))
								dieAnim = ANIM_STD_HIT_FLOOR_FRONT;
							else
								dieAnim = ANIM_STD_HIT_FLOOR;
							dieDelta = dieDelta * 2.0f;
							dieSpeed = 0.5f;
						}
					} else if (damagedBy != (void*)FindPlayerPed() || PED(FindPlayerPed())->m_curFightMove != FIGHTMOVE_MELEE2) {
						if (damagedBy != (void*)FindPlayerPed() || PED(FindPlayerPed())->m_curFightMove != FIGHTMOVE_MELEE3) {
							// The animation for the direction of the hit is chosen in C
							dieAnim = (AnimationId)PedLogic_HighImpactAnim(direction, dieAnim);
						} else {
							dieAnim = ANIM_STD_KO_SHOT_STOMACH;
						}
					} else {
						dieAnim = ANIM_STD_KO_SHOT_FACE;
					}
				} else {
					dieAnim = ANIM_STD_KO_SHOT_FACE;
					Ped_RemoveBodyPart((CPed*)ped, PED_HEAD, direction);
					headShot = true;
					willLinger = true;
				}
				break;
			case WEAPONTYPE_COLT45:
			case WEAPONTYPE_SHOTGUN:
			case WEAPONTYPE_STUBBY_SHOTGUN:
			case WEAPONTYPE_SPAS12_SHOTGUN:
			case WEAPONTYPE_TEC9:
			case WEAPONTYPE_UZI:
			case WEAPONTYPE_SILENCED_INGRAM:
			case WEAPONTYPE_MP5:
			case WEAPONTYPE_M4:
			case WEAPONTYPE_RUGER:
			case WEAPONTYPE_SNIPERRIFLE:
			case WEAPONTYPE_LASERSCOPE:
			case WEAPONTYPE_M60:
			case WEAPONTYPE_MINIGUN:
			case WEAPONTYPE_UZI_DRIVEBY:

				if (ENT(ped)->bBulletProof)
					return false;

				bool dontRemoveLimb;
				if (Ped_IsPlayer((CEntity*)ped) || PED(ped)->bNoCriticalHits)
					dontRemoveLimb = true;
				else if (method != WEAPONTYPE_M4 && method != WEAPONTYPE_RUGER && method != WEAPONTYPE_SNIPERRIFLE &&
						method != WEAPONTYPE_LASERSCOPE) {
					if (method == WEAPONTYPE_SHOTGUN)
						dontRemoveLimb = General_GetRandomNumber() & 7;
					else
						dontRemoveLimb = General_GetRandomNumber() & 15;
				} else
					dontRemoveLimb = false;

				if (dontRemoveLimb) {
					if (method == WEAPONTYPE_SHOTGUN) {
						// The animation for the direction of the hit is chosen in C
						dieAnim = (AnimationId)PedLogic_HighImpactAnim(direction, dieAnim);
					} else
						dieAnim = ANIM_STD_KO_FRONT;

					willLinger = false;
				} else {
					switch (pedPiece) {
						case PEDPIECE_TORSO:
							willLinger = false;
							dieAnim = ANIM_STD_KO_FRONT;
							break;
						case PEDPIECE_MID:
							willLinger = false;
							dieAnim = ANIM_STD_KO_SHOT_STOMACH;
							break;
						case PEDPIECE_LEFTARM:
							dieAnim = ANIM_STD_KO_SHOT_ARM_L;
							Ped_RemoveBodyPart((CPed*)ped, PED_UPPERARML, direction);
							willLinger = true;
							break;
						case PEDPIECE_RIGHTARM:
							dieAnim = ANIM_STD_KO_SHOT_ARM_R;
							Ped_RemoveBodyPart((CPed*)ped, PED_UPPERARMR, direction);
							willLinger = true;
							break;
						case PEDPIECE_LEFTLEG:
							dieAnim = ANIM_STD_KO_SHOT_LEG_L;
							Ped_RemoveBodyPart((CPed*)ped, PED_UPPERLEGL, direction);
							willLinger = true;
							break;
						case PEDPIECE_RIGHTLEG:
							dieAnim = ANIM_STD_KO_SHOT_LEG_R;
							Ped_RemoveBodyPart((CPed*)ped, PED_UPPERLEGR, direction);
							willLinger = true;
							break;
						case PEDPIECE_HEAD:
							dieAnim = ANIM_STD_KO_SHOT_FACE;
							Ped_RemoveBodyPart((CPed*)ped, PED_HEAD, direction);
							headShot = true;
							willLinger = true;
							break;
						default:
							break;
					}
				}
				break;
			case WEAPONTYPE_GRENADE:
			case WEAPONTYPE_ROCKETLAUNCHER:
			case WEAPONTYPE_EXPLOSION:
				if (ENT(ped)->bExplosionProof)
					return false;

				if (Game_nastyGame && !Ped_IsPlayer((CEntity*)ped) && !PED(ped)->bInVehicle &&
					1.0f + healthImpact > PED(ped)->m_fArmour + PED(ped)->m_fHealth) {

					random = General_GetRandomNumber();
					if (random & 1)
						Ped_RemoveBodyPart((CPed*)ped, PED_UPPERARML, direction);
					if (random & 2)
						Ped_RemoveBodyPart((CPed*)ped, PED_UPPERLEGR, direction);
					if (random & 4)
						Ped_RemoveBodyPart((CPed*)ped, PED_HEAD, direction);
					if (random & 8)
						Ped_RemoveBodyPart((CPed*)ped, PED_UPPERARMR, direction);
					if (random & 0x10)
						Ped_RemoveBodyPart((CPed*)ped, PED_UPPERLEGL, direction);
					if (PED(ped)->bBodyPartJustCameOff)
						willLinger = true;
				}
				// fall through
			case WEAPONTYPE_MOLOTOV:
				if (ENT(ped)->bExplosionProof)
					return false;

				// The animation for the direction of the hit is chosen in C
				dieAnim = (AnimationId)PedLogic_HighImpactAnim(direction, dieAnim);
				break;
			case WEAPONTYPE_FLAMETHROWER:
				if (ENT(ped)->bFireProof)
					return false;

				dieAnim = ANIM_STD_KO_FRONT;
				break;
			case WEAPONTYPE_RAMMEDBYCAR:
			case WEAPONTYPE_RUNOVERBYCAR:
				if (ENT(ped)->bCollisionProof)
					return false;

				random = General_GetRandomNumber() & 3;
				// The animation for a ped hit by a car is chosen in C
				dieAnim = (AnimationId)PedLogic_CarHitDieAnim(random, pedPiece == PEDPIECE_LEFTARM, pedPiece == PEDPIECE_RIGHTARM, pedPiece == PEDPIECE_MID,
					PED(ped)->m_nPedState == PED_DIVE_AWAY, dieAnim);
				if (damagedBy && pedPiece != PEDPIECE_TORSO) {
					CVehicle *vehicle = (CVehicle*)damagedBy;
					if (method == WEAPONTYPE_RAMMEDBYCAR) {
						float vehSpeed = VMag(MOVESPEED(vehicle));
						dieDelta = 8.0f * vehSpeed + 4.0f;
					} else {
						float vehSpeed = VMag(MOVESPEED(vehicle));
						dieDelta = 12.0f * vehSpeed + 4.0f;
						dieSpeed = 16.0f * vehSpeed + 1.0f;
					}
				}
				break;
			case WEAPONTYPE_DROWNING:
				dieAnim = ANIM_STD_DROWN;
				break;
			case WEAPONTYPE_FALL:
				if (ENT(ped)->bCollisionProof)
					return false;

				// The animation for the direction of the hit is chosen in C
				dieAnim = (AnimationId)PedLogic_HighImpactAnim(direction, dieAnim);
				break;
			default:
				break;
		}
	}

	if (PED(ped)->m_fArmour != 0.0f && method != WEAPONTYPE_DROWNING) {
		if ((CPed*)player == ped)
			World_Players[World_PlayerInFocus].m_nTimeLastArmourLoss = (*Timer_GetTimeInMilliseconds());

		if (healthImpact < PED(ped)->m_fArmour) {
			PED(ped)->m_fArmour = PED(ped)->m_fArmour - healthImpact;
			healthImpact = 0.0f;
		} else {
			healthImpact = healthImpact - PED(ped)->m_fArmour;
			PED(ped)->m_fArmour = 0.0f;
		}
	}

	if (healthImpact != 0.0f) {
		if ((CPed*)player == ped)
			World_Players[World_PlayerInFocus].m_nTimeLastHealthLoss = (*Timer_GetTimeInMilliseconds());

		PED(ped)->m_lastWepDam = method;
		PED(ped)->m_lastDamEntity = (CEntity*)damagedBy;
	}

	if (method == WEAPONTYPE_FALL) {
		if (RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_ROLLOUT_LHS)) {
			if (PED(ped)->m_fHealth >= 1.0 && PED(ped)->m_fHealth - healthImpact < 5.0f) {
				// Delegate the limit to the C implementation
				PED(ped)->m_fHealth = General_MinFloat(PED(ped)->m_fHealth, 5.0f);
				return false;
			}
		}
	}

	if (PED(ped)->m_fHealth - healthImpact >= 1.0f && !willLinger) {
		PED(ped)->m_fHealth -= healthImpact;
		return false;
	}

	if (PED(ped)->bInVehicle) {
		if (method != WEAPONTYPE_DROWNING) {
			if (PED(ped)->m_pMyVehicle) {
				CVehicle* pVehicle = PED(ped)->m_pMyVehicle;
				bool bDone = false;
				if ((VEH(PED(ped)->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BIKE)) {
					PED(ped)->m_fHealth = 0.0f;
					Bike_KnockOffRider((CVehicle*)PED(ped)->m_pMyVehicle, method, direction, ped, false);
					bDone = true;
				} else {
					if (Vehicle_GetAppearance((CVehicle*)PED(ped)->m_pMyVehicle) == VEHICLE_APPEARANCE_CAR) {
						if (VEH(PED(ped)->m_pMyVehicle)->pDriver == ped) {
							if (ENT(PED(ped)->m_pMyVehicle)->m_status == STATUS_SIMPLE) {
								ENT(PED(ped)->m_pMyVehicle)->m_status = STATUS_PHYSICS;
								CarCtrl_SwitchVehicleToRealPhysics(PED(ped)->m_pMyVehicle);
							}
							VEH(PED(ped)->m_pMyVehicle)->AutoPilot.m_nCarMission = MISSION_NONE;
							VEH(PED(ped)->m_pMyVehicle)->AutoPilot.m_nCruiseSpeed = 0;
							VEH(PED(ped)->m_pMyVehicle)->AutoPilot.m_nTempAction = TEMPACT_HANDBRAKESTRAIGHT;
							VEH(PED(ped)->m_pMyVehicle)->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + 2000;
						}
					}
					if (Vehicle_CanPedExitCar((CVehicle*)PED(ped)->m_pMyVehicle, true)) {
						Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_LEAVE_CAR_AND_DIE, PED(ped)->m_pMyVehicle);
					} else {
						PED(ped)->m_fHealth = 0.0f;
						if (PED(ped)->m_pMyVehicle && VEH(PED(ped)->m_pMyVehicle)->pDriver == ped) {
							Ped_SetRadioStation((CPed*)ped);
							ENT(PED(ped)->m_pMyVehicle)->m_status = STATUS_ABANDONED;
						}
						Ped_SetDie((CPed*)ped, dieAnim, dieDelta, dieSpeed);

						if (damagedBy == (void*)FindPlayerPed() && damagedBy != pedEnt) {
							World_Players[World_PlayerInFocus].m_nHavocLevel += 10;
							World_Players[World_PlayerInFocus].m_fMediaAttention += 5.f;
						}
					}
				}
				for (int i = 0; i < ARRAY_SIZE(VEH(pVehicle)->pPassengers); i++) {
					CPed* passenger = VEH(pVehicle)->pPassengers[i];
					if (passenger && passenger != ped && damagedBy)
						Ped_ReactToAttack((CEntity*)passenger, (CEntity*)damagedBy);
				}

				CPed *driverOfVeh = VEH(pVehicle)->pDriver;
				if (driverOfVeh && driverOfVeh != ped && damagedBy)
					Ped_ReactToAttack((CEntity*)driverOfVeh, (CEntity*)damagedBy);

				if (damagedBy == (void*)FindPlayerPed() || damagedBy && damagedBy == (CEntity*)FindPlayerVehicle()) {
					Darkel_RegisterKillByPlayer(ped, method, headShot);
					PED(ped)->m_threatEntity = (CEntity*)FindPlayerPed();
				} else {
					Darkel_RegisterKillNotByPlayer(ped, method);
				}
				if (bDone)
					return true;
			}
			PED(ped)->m_fHealth = 1.0f;
			return false;
		}
		PED(ped)->m_fHealth = 0.0f;
		if ((CPed*)player == ped)
			ENT(PED(ped)->m_pMyVehicle)->m_status = STATUS_PLAYER_DISABLED;

		Ped_SetDie((CPed*)ped, ANIM_STD_NUM, 4.0f, 0.0f);
		return true;
	} else {
		PED(ped)->m_fHealth = 0.0f;
		Ped_SetDie((CPed*)ped, dieAnim, dieDelta, dieSpeed);

		if (damagedBy == (CEntity*)player || damagedBy && damagedBy == (CEntity*)FindPlayerVehicle()) {
			Darkel_RegisterKillByPlayer(ped, method, headShot);
			World_Players[World_PlayerInFocus].m_nHavocLevel += 10;
			World_Players[World_PlayerInFocus].m_fMediaAttention += 5.f;
			PED(ped)->m_threatEntity = (CEntity*)player;
		} else {
			Darkel_RegisterKillNotByPlayer(ped, method);
		}
		if (method == WEAPONTYPE_DROWNING) {
			PED(ped)->bIsInTheAir = false;
			if ((void*)FindPlayerPed() == ped)
				Stats_TimesDrowned++;
		}

		return true;
	}
}

static RwObject*
SetPedAtomicVisibilityCB(RwObject* object, void* data)
{
	if (data == nil)
		RpAtomicSetFlags((RpAtomic*)object, 0);
	return object;
}

static RwFrame*
RecurseFrameChildrenVisibilityCB(RwFrame* frame, void* data)
{
	RwFrameForAllObjects(frame, SetPedAtomicVisibilityCB, data);
	RwFrameForAllChildren(frame, RecurseFrameChildrenVisibilityCB, nil);
	return frame;
}

static RwObject*
CloneAtomicToFrameCB(RwObject *frame, void *data)
{
	RpAtomic *newAtomic = RpAtomicClone((RpAtomic*)frame);
	RpAtomicSetFrame(newAtomic, (RwFrame*)data);
	RpClumpAddAtomic(flyingClumpTemp, newAtomic);
	VisibilityPlugins_SetAtomicRenderCallback(newAtomic, nil);
	return frame;
}

static RwFrame*
RecurseFrameChildrenToCloneCB(RwFrame *frame, void *data)
{
	RwFrame *newFrame = RwFrameCreate();
	RwFrameAddChild((RwFrame*)data, newFrame);
	RwFrameTransform(newFrame, RwFrameGetMatrix(frame), rwCOMBINEREPLACE);
	RwFrameForAllObjects(frame, CloneAtomicToFrameCB, newFrame);
	RwFrameForAllChildren(frame, RecurseFrameChildrenToCloneCB, newFrame);
	return newFrame;
}

void
Ped_RemoveBodyPart(CPed *ped, int32 nodeId, int8 direction)
{
	RwFrame *frame;
	CVector pos;

	// Use the C animation frame while retaining the original live SDK objects
	frame = ((RwFrame*)(PED(ped)->m_pFrames[nodeId])->frame);
	if (frame) {
		if (Game_nastyGame) {
			if (Entity_IsOnScreen((CEntity*)ped)) {
				PedIK_GetComponentPosition(&PED(ped)->m_pedIK, (RwV3d*)&pos, nodeId);
				AddParticle(PARTICLE_TEST, pos, V3(0.0f, 0.0f, 0.0f), nil, 0.1f, 0, 0, 0, 0);

				for (int i = 0; i < 16; i++) {
					AddParticle(PARTICLE_BLOOD_SMALL, pos, V3(0.0f, 0.0f, 0.03f), nil, 0.0f, 0, 0, 0, 0);
				}
			}
			PED(ped)->bBodyPartJustCameOff = true;
			PED(ped)->m_bodyPartBleeding = nodeId;
		}
	} else {
		printf("Trying to remove ped component");
	}
}

CObject*
Ped_SpawnFlyingComponent(CPed *ped, int pedNode, int8 direction)
{
	// VC doesn't have detachable limbs :shrug:
	return nil;
}

// III leftover and unused
void
Ped_ApplyHeadShot(CPed *ped, int32 weaponType, CVector pos, bool evenOnPlayer)
{
	CVector pos2 = V3(
		pos.x,
		pos.y,
		pos.z + 0.1f
	);

	if (!Ped_IsPlayer((CEntity*)ped) || evenOnPlayer) {
		++Stats_HeadsPopped;

		// BUG: This condition will always return true. Even fixing it won't work, because these states are unused.
		// if (PED(ped)->m_nPedState != PED_PASSENGER || PED(ped)->m_nPedState != PED_TAXI_PASSENGER) {
			Ped_SetDieDefault((CPed*)ped);
		// }

		PED(ped)->bBodyPartJustCameOff = true;
		PED(ped)->m_nPedStateTimer = (*Timer_GetTimeInMilliseconds()) + 150;

		Ped_RemoveBodyPart((CPed*)ped, PED_HEAD, 0);
		AddParticle(PARTICLE_TEST, pos2, V3(0.0f, 0.0f, 0.0f), nil, 0.2f, 0, 0, 0, 0);

		if (Entity_IsOnScreen((CEntity*)ped)) {
			for(int i=0; i < 32; i++) {
				AddParticle(PARTICLE_BLOOD_SMALL, pos2, V3(0.0f, 0.0f, 0.03f), nil, 0.0f, 0, 0, 0, 0);
			}

			for (int i = 0; i < 16; i++) {
				AddParticle(PARTICLE_DEBRIS2, pos2, V3(0.0f, 0.0f, 0.01f), nil, 0.0f, 0, 0, 0, 0);
			}
		}
	}
}

bool
Ped_IsPedHeadAbovePos(CPed *ped, float zOffset)
{
	return zOffset + MAT(ped)->pz < NodePos(ped, PED_HEAD).z;
}

bool
Ped_PlacePedOnDryLand(CPed *ped)
{
	float waterLevel = 0.0f;
	CEntity *foundEnt = nil;
	CColPoint foundCol;
	float foundColZ;

	WaterLevel_GetWaterLevelNoWaves(MAT(ped)->px, MAT(ped)->py, MAT(ped)->pz, &waterLevel);

	CVector potentialGround = EntityPos(ped);
	potentialGround.z = waterLevel;

	if (!World_TestSphereAgainstWorld(potentialGround, 5.0f, nil, true, false, false, false, false, false))
		return false;

	// Delegate the horizontal direction to the C implementation
	CVector potentialGroundDist = NormalisedHorizontal(VSub(CVOf(gaTempSphereColPoints[0].point), EntityPos(ped))); // rouz edit (Claude)

	CVector posToCheck = VAdd(VScale(potentialGroundDist, 0.5f), CVOf(gaTempSphereColPoints[0].point)); // rouz edit (Claude)
	posToCheck.z = 3.0f + waterLevel;

	if (World_ProcessVerticalLineP(&posToCheck, waterLevel - 1.0f, &foundCol, &foundEnt, true, true, false, true, false, false, nil)) {
		foundColZ = foundCol.point.z;
		if (foundColZ >= waterLevel) {
			posToCheck.z = 0.8f + foundColZ;
			SetPos(ped, posToCheck);
			PED(ped)->bIsStanding = true;
			PED(ped)->bWasStanding = true;
			return true;
		}
	}

	posToCheck = VAdd(VScale(potentialGroundDist, 5.0f), EntityPos(ped)); // rouz edit (Claude)
	posToCheck.z = 3.0f + waterLevel;

	if (!World_ProcessVerticalLineP(&posToCheck, waterLevel - 1.0f, &foundCol, &foundEnt, true, true, false, true, false, false, nil))
		return false;

	foundColZ = foundCol.point.z;
	if (foundColZ < waterLevel)
		return false;

	posToCheck.z = 0.8f + foundColZ;
	SetPos(ped, posToCheck);
	PED(ped)->bIsStanding = true;
	PED(ped)->bWasStanding = true;
	return true;
}

void
Ped_CollideWithPed(CPed *ped, CPed *collideWith)
{
	CAnimBlendAssociation *animAssoc;
	AnimationId animToPlay;

	bool weAreMissionChar = PED(ped)->CharCreatedBy == MISSION_CHAR;
	bool heIsMissionChar = PED(collideWith)->CharCreatedBy == MISSION_CHAR;
	CVector posDiff = VSub(EntityPos(collideWith), EntityPos(ped)); // rouz edit (Claude)
	int waitTime = 0;

	if (weAreMissionChar || !Ped_IsPlayer((CEntity*)collideWith) || PED(collideWith)->m_nPedState != PED_MAKE_CALL) {
		if (PED(ped)->m_nWaitState == WAITSTATE_SUN_BATHE_IDLE) {
			Ped_SetGetUp((CPed*)ped);
			return;
		}
		if (PED(collideWith)->m_nWaitState == WAITSTATE_SUN_BATHE_IDLE) {
			Ped_SetGetUp((CPed*)collideWith);
			return;
		}

		bool weDontLookToHim = VDot(posDiff, Forward(ped)) > 0.0f;
		bool heLooksToUs = VDot(posDiff, Forward(collideWith)) < 0.0f;

		if (PED(ped)->m_nMoveState != PEDMOVE_NONE && PED(ped)->m_nMoveState != PEDMOVE_STILL) {

			if ((!Ped_IsPlayer((CEntity*)ped) || PLAYER(ped)->m_fMoveSpeed <= 1.8f)
				&& (Ped_IsPlayer((CEntity*)ped) || heIsMissionChar && weAreMissionChar || PED(ped)->m_nMoveState != PEDMOVE_RUN && PED(ped)->m_nMoveState != PEDMOVE_SPRINT
					|| PED(ped)->m_objective == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION && PED(ped)->m_pedInObjective == collideWith
					|| PED(collideWith)->m_objective == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION && PED(collideWith)->m_pedInObjective == ped		
					)) {

				if (PED(ped)->m_objective != OBJECTIVE_FOLLOW_CHAR_IN_FORMATION && PED(ped)->m_objective != OBJECTIVE_GOTO_CHAR_ON_FOOT) {

					if ((*Timer_GetTimeInMilliseconds()) > PED(ped)->m_nPedStateTimer) {

						if (heIsMissionChar || !weAreMissionChar && PED(collideWith)->m_nMoveState != PEDMOVE_STILL) {

							if (weAreMissionChar && (PED(ped)->m_nPedState == PED_SEEK_POS || PED(ped)->m_nPedState == PED_SEEK_ENTITY)) {

								if (PED(collideWith)->m_nMoveState != PEDMOVE_STILL
									&& (!Ped_IsPlayer((CEntity*)collideWith) || Ped_IsPlayer((CEntity*)collideWith) && Pad_ArePlayerControlsDisabled(Pad_GetPad(0)))) {
									float seekPosDist = VMagSqr2D(VSub(EntityPos(ped), PV3(PED(ped)->m_vecSeekPos))); // rouz edit (Claude)
									float heAndSeekPosDist = VMagSqr2D(VSub(EntityPos(collideWith), PV3(PED(ped)->m_vecSeekPos))); // rouz edit (Claude)

									if (seekPosDist <= heAndSeekPosDist) {
										waitTime = 1000;
										Ped_SetWaitState((CEntity*)collideWith, WAITSTATE_CROSS_ROAD_LOOK, &waitTime);
										PED(collideWith)->m_nPedStateTimer = (*Timer_GetTimeInMilliseconds()) + waitTime;
									} else {
										waitTime = 500;
										Ped_SetWaitState((CEntity*)ped, WAITSTATE_CROSS_ROAD_LOOK, &waitTime);
										PED(ped)->m_nPedStateTimer = (*Timer_GetTimeInMilliseconds()) + waitTime;
									}
								} else if (PED(collideWith)->m_nMoveState == PEDMOVE_STILL) {
									Ped_SetDirectionToWalkAroundObject((CPed*)ped, (CEntity*)collideWith);
								}
							} else {
								if ((void*)FindPlayerPed() != PED(ped)->m_pedInObjective
									|| PED(ped)->m_objective != OBJECTIVE_KILL_CHAR_ANY_MEANS && PED(ped)->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT
									|| collideWith == PED(ped)->m_pedInObjective) {

									// Delegate the decision to walk around the other ped to the C implementation
									if (PedFightLogic_WalkAroundNotEvade(weAreMissionChar, PED(ped)->m_pedStats->m_fear, PED(collideWith)->m_pedStats->m_temper, Ped_IsPlayer((CEntity*)collideWith),
										PED(collideWith)->m_nMoveState == PEDMOVE_NONE || PED(collideWith)->m_nMoveState == PEDMOVE_STILL,
										Ped_IsPlayer((CEntity*)collideWith) ? PLAYER(collideWith)->m_fMoveSpeed : 0.0f)) {
										Ped_SetDirectionToWalkAroundObject((CPed*)ped, (CEntity*)collideWith);
										if (!weAreMissionChar)
											Ped_Say((CEntity*)ped, SOUND_PED_CHAT);
									} else {
										Ped_SetEvasiveStep((CPed*)ped, (CEntity*)collideWith, 2);
									}
								} else if (PED(collideWith)->m_nMoveState != PEDMOVE_STILL && Weapon_IsTypeMelee(PedWeapon(ped))
									&& PED(collideWith)->m_pedInObjective == PED(ped)->m_pedInObjective) {

									int colliderIndexAtPlayersKillList = -1;
									int ourIndexAtPlayersKillList = -1;
									for (int i = 0; i < ARRAY_SIZE(PLAYER(PED(ped)->m_pedInObjective)->m_pMeleeList); i++) {
										CPed *pedInKillList = PLAYER(PED(ped)->m_pedInObjective)->m_pMeleeList[i];
										if (pedInKillList == ped) {
											ourIndexAtPlayersKillList = i;
										} else if (pedInKillList == collideWith) {
											colliderIndexAtPlayersKillList = i;
										}
									}
									bool weAreCloserToTargetThenCollider = false;
									if (VMagSqr2D(VSub(EntityPos(ped), PV3(PED(ped)->m_vecSeekPos))) < VMagSqr2D(VSub(EntityPos(collideWith), PV3(PED(ped)->m_vecSeekPos)))) // rouz edit (Claude)
										weAreCloserToTargetThenCollider = true;

									if (ourIndexAtPlayersKillList > 0 && !weAreCloserToTargetThenCollider) {
										if (colliderIndexAtPlayersKillList > 0) {
											int time = 300;
											Ped_SetWaitState((CEntity*)ped, WAITSTATE_CROSS_ROAD_LOOK, &time);
											PED(ped)->m_nPedStateTimer = (*Timer_GetTimeInMilliseconds()) + time;

										} else if (PED(collideWith)->m_pedInObjective == (void*)FindPlayerPed()) {
											PlayerPed_RemovePedFromMeleeList((CPed*)PED(ped)->m_pedInObjective, ped);
											int time = 500;
											Ped_SetWaitState((CEntity*)ped, WAITSTATE_CROSS_ROAD_LOOK, &time);
											PED(ped)->m_nPedStateTimer = (*Timer_GetTimeInMilliseconds()) + time;
										}
									} else if (!weAreCloserToTargetThenCollider) {
										int time = 300;
										Ped_SetWaitState((CEntity*)ped, WAITSTATE_CROSS_ROAD_LOOK, &time);
										PED(ped)->m_nPedStateTimer = (*Timer_GetTimeInMilliseconds()) + time;
									} 
								} else {
									Ped_SetDirectionToWalkAroundObject((CPed*)ped, (CEntity*)collideWith);
								}
							}
						} else {
							// Delegate the decision to avoid a fight to the C implementation
							if (PedFightLogic_BumpIsPeaceful(PED(ped)->m_pedStats->m_temper, PED(ped)->m_pedStats->m_fear, PedWeapon(ped)->m_eWeaponType != WEAPONTYPE_UNARMED, weAreMissionChar,
								PED(collideWith)->m_nPedType == PEDTYPE_CIVFEMALE, PED(collideWith)->m_nPedType == PED(ped)->m_nPedType, PedWeapon(collideWith)->m_eWeaponType != WEAPONTYPE_UNARMED)) {
								Ped_SetDirectionToWalkAroundObject((CPed*)ped, (CEntity*)collideWith);
								Ped_Say((CEntity*)ped, SOUND_PED_CHAT);
							} else {
								Ped_TurnBody((CPed*)ped);
								Ped_SetAttack((CPed*)ped, (CEntity*)collideWith);
								PED(ped)->m_fRotationCur = 0.3f + PED(ped)->m_fRotationCur;
								PED(ped)->m_fRotationDest = PED(ped)->m_fRotationCur;
							}
							PED(ped)->m_nPedStateTimer = (*Timer_GetTimeInMilliseconds()) + General_GetRandomNumberInRangeInt(250, 450);
						}
					}
				} else {
					if (PED(ped)->m_pedInObjective && (collideWith == PED(ped)->m_pedInObjective || PED(collideWith)->m_pedInObjective == PED(ped)->m_pedInObjective) && (*Timer_GetTimeInMilliseconds()) > PED(ped)->m_nPedStateTimer) {
						if (heLooksToUs) {
							Ped_SetEvasiveStep((CPed*)ped, (CEntity*)collideWith, 1);
							PED(ped)->m_nPedStateTimer = (*Timer_GetTimeInMilliseconds()) + 3000;
						}
					} else if (weDontLookToHim && Ped_IsPedInControl((CEntity*)ped)) {

						if (PED(ped)->m_pedStats != PED(collideWith)->m_pedStats) {

							if (PED(collideWith)->m_pedStats->m_fear <= 100 - PED(ped)->m_pedStats->m_temper || Ped_IsPlayer((CEntity*)collideWith)
								|| (*Timer_GetTimeInMilliseconds()) < PED(ped)->m_nPedStateTimer) {

								if (Ped_IsPlayer((CEntity*)collideWith)) {
									// He's on our right side
									if (VDot(posDiff,Right(ped)) <= 0.0f)
										PED(ped)->m_fRotationCur -= PED(ped)->m_headingRate;
									else
										PED(ped)->m_fRotationCur += PED(ped)->m_headingRate;
								} else {
									// He's on our right side
									if (VDot(posDiff, Right(collideWith)) <= 0.0f)
										PED(collideWith)->m_fRotationCur -= PED(collideWith)->m_headingRate;
									else
										PED(collideWith)->m_fRotationCur += PED(collideWith)->m_headingRate;
								}
							} else {
								Ped_SetLookFlagEntity((CPed*)ped, (CEntity*)collideWith, false, false);
								Ped_TurnBody((CPed*)ped);
								// Use the complete C animation manager at the original call boundary
								animAssoc = AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_PARTIAL_PUNCH, 8.0f);
								animAssoc->flags |= ASSOC_FADEOUTWHENDONE;
								PED(ped)->m_nPedStateTimer = (*Timer_GetTimeInMilliseconds()) + 2000;
								if (!heIsMissionChar) {
									CVector2D posDiff2D = V2Of(posDiff);
									int direction = PedLocalDir(collideWith, posDiff2D);
									Ped_StartFightDefend((CEntity*)collideWith, direction, HITLEVEL_HIGH, 5);
								}
							}
						}
					}
				}
			} else if (PedFightLogic_ShoveStaggers(PED(collideWith)->m_pedStats->m_defendWeakness, heIsMissionChar, PED(ped)->m_pedStats->m_defendWeakness)) {

				// He looks us and we're not at his right side
				// The animation of the bumped ped and the side it is pushed to are chosen in C
				int forceSide;
				animToPlay = (AnimationId)PedFightLogic_ShoveHitAnim(heLooksToUs, VDot(posDiff,Right(collideWith)) > 0.0f,
					PED(collideWith)->m_nMoveState == PEDMOVE_RUN || PED(collideWith)->m_nMoveState == PEDMOVE_SPRINT, &forceSide);
				if (forceSide != 0) {
					CVector moveForce = forceSide > 0 ? Right(ped) : VScale(Right(ped), -1.0f); // rouz edit (Claude)
					moveForce.z += 0.1f;
					MoveForce(ped, moveForce);
				}

				if (Ped_IsPedInControl((CEntity*)collideWith) && (*Timer_GetTimeInMilliseconds()) > PED(collideWith)->m_nPedStateTimer) {
					// Use the complete C animation manager at the original call boundary
					animAssoc = AnimManager_BlendAnimation(CLUMP(collideWith), ASSOCGRP_STD, animToPlay, 8.0f);
					animAssoc->flags |= ASSOC_FADEOUTWHENDONE;
					PED(collideWith)->m_nPedStateTimer = (*Timer_GetTimeInMilliseconds()) + 1000;
					if (PED(ped)->m_nPedState == PED_ATTACK)
						DMAudio_PlayOneShot(PHYS(ped)->m_audioEntityId, SOUND_49, 0.0f);
				}
			} else {
				// We're at his right side
				// The animation of the knocked down ped and the side it is pushed to are chosen in C
				int forceSide;
				animToPlay = (AnimationId)PedFightLogic_KnockdownAnim(VDot(posDiff, Right(collideWith)) <= 0.0f, heLooksToUs, &forceSide);
				CVector moveForce = forceSide > 0 ? Right(ped) : VScale(Right(ped), -1.0f); // rouz edit (Claude)
				moveForce.z += 0.1f;
				MoveForce(ped, moveForce);

				if (PED(ped)->m_nPedState == PED_ATTACK && Ped_IsPedInControl((CEntity*)collideWith))
					DMAudio_PlayOneShot(PHYS(ped)->m_audioEntityId, SOUND_49, 0.0f);

				Ped_SetFall((CPed*)collideWith, 3000, animToPlay, 0);
			}
		} else {
			if (!Ped_IsPedInControl((CEntity*)ped))
				return;

			if (PED(collideWith)->m_nMoveState == PEDMOVE_NONE || PED(collideWith)->m_nMoveState == PEDMOVE_STILL)
				return;

			if (PED(ped)->m_nPedType != PED(collideWith)->m_nPedType || PED(ped)->m_nPedType == PEDTYPE_CIVMALE || PED(ped)->m_nPedType == PEDTYPE_CIVFEMALE) {

				if (!weAreMissionChar && heLooksToUs && PED(ped)->m_pedStats->m_fear > 100 - PED(collideWith)->m_pedStats->m_temper) {

					if (General_GetRandomNumber() & 1 && (*Timer_GetTimeInMilliseconds()) < PED(ped)->m_nPedStateTimer){
						Ped_SetEvasiveStep((CPed*)ped, (CEntity*)collideWith, 2);
						PED(ped)->m_nPedStateTimer = (*Timer_GetTimeInMilliseconds()) + 3000;
					} else if (PED(collideWith)->m_nMoveState > PEDMOVE_WALK) {
						waitTime = 2000;
						Ped_SetWaitState((CEntity*)ped, WAITSTATE_PLAYANIM_DUCK, &waitTime);
					}
				}
			} else if (heLooksToUs
				&& PED(collideWith)->m_nPedState != PED_STEP_AWAY
				&& PED(ped)->m_nPedState != PED_STEP_AWAY
				&& (*Timer_GetTimeInMilliseconds()) > PED(ped)->m_nPedStateTimer) {

				Ped_SetEvasiveStep((CPed*)ped, (CEntity*)collideWith, 1);
				PED(ped)->m_nPedStateTimer = (*Timer_GetTimeInMilliseconds()) + 3000;
			}
		}

		if (Ped_IsPlayer((CEntity*)ped)) {
			Ped_SetLookFlagEntity((CPed*)ped, (CEntity*)collideWith, true, false);
			Ped_SetLookTimer((CPed*)ped, 800);
		}
	} else {
		bool isRunning = PED(ped)->m_nMoveState == PEDMOVE_RUN || PED(ped)->m_nMoveState == PEDMOVE_SPRINT;
		FindPathAndFlee(ped, (CEntity*)collideWith, 5000, !isRunning);
	}
}

_Static_assert(PEDPIECE_MID == 1 && PEDPIECE_LEFTARM == 2 && PEDPIECE_RIGHTARM == 3 && PEDPIECE_HEAD == 6, "Ped pieces are mirrored in PedFightLogic.c");

void
Ped_KillPedWithCar(CEntity *pedEnt, CEntity *carEnt, float impulse)
{
	//+ rouz edit (Claude)
	// The ped and its arguments as the C entry point takes them
	CPed *ped = (CPed*)pedEnt;
	CVehicle *car = (CVehicle*)carEnt;
	//- rouz edit (Claude)
	VehicleModelInfoC *vehModel;
	CColModel *vehColModel;
	uint8 damageDir;
	PedNode nodeToDamage;
	eWeaponType killMethod;

		// Ignore car-hit damage from the vehicle carrying or just beneath ped ped.
	if ((void*)car == (void*)PED(ped)->m_pCurrentPhysSurface || (rouz.glue_on_vehs && (void*)car == (void*)PED(ped)->m_pCurSurface))
		return;
	
	if (PED(ped)->m_nPedState == PED_FALL || PED(ped)->m_nPedState == PED_DIE) {
		if (!PED(ped)->m_pCollidingEntity || ENT(car)->m_status == STATUS_PLAYER)
			PED(ped)->m_pCollidingEntity = (CEntity*)car;
		return;
	}

	if (PED(ped)->m_nPedState == PED_DEAD)
		return;

	if (PED(ped)->m_pCurSurface) {
		if ((ENT(PED(ped)->m_pCurSurface)->m_type == ENTITY_TYPE_VEHICLE) && ((VEH(PED(ped)->m_pCurSurface)->m_vehType == VEHICLE_TYPE_BOAT)|| Ped_IsPlayer((CEntity*)ped)))
			return;
	}

	CVector distVec = VSub(EntityPos(ped), EntityPos(car)); // rouz edit (Claude)

	if ((impulse > 12.0f || ENT(car)->m_modelIndex == MI_TRAIN) && !Ped_IsPlayer((CEntity*)ped)) {
		nodeToDamage = PED_TORSO;
		killMethod = WEAPONTYPE_RAMMEDBYCAR;
		uint8 randVal = General_GetRandomNumber() & 3;

		if (car == FindPlayerVehicle()) {
			float carSpeed = VMag(MOVESPEED(car));
			// The frequency of the shake is worked out in C
			uint8 shakeFreq = PedFightLogic_CarHitShakeFreq(carSpeed, PHYS(car)->m_fMass);
			Pad_StartShake(Pad_GetPad(0), 40000 / shakeFreq, shakeFreq);
		}
		PED(ped)->bIsStanding = false;
		damageDir = PedLocalDir(ped, V2Of(VNeg(MOVESPEED(ped))));
		vehModel = (VehicleModelInfoC*)ModelRegistry_Get(ENT(car)->m_modelIndex); // rouz edit (ChatGPT)
		vehColModel = EntityColModel(car); // rouz edit (Claude): was passed the model info as an entity
		float carRightAndDistDotProd = VDot(distVec, Right(car));

		// Delegate the classification of the hit to the C implementation
		bool runOver, knockedUp;
		nodeToDamage = (PedNode)PedFightLogic_CarHitClassify(ENT(car)->m_modelIndex == MI_TRAIN, VDot(MOVESPEED(car), Forward(car)), carRightAndDistDotProd,
			VDot(distVec, Forward(car)), vehColModel->boundingBox.max.x, vehColModel->boundingBox.max.y, randVal, &runOver, &knockedUp);
		if (runOver) {
			killMethod = WEAPONTYPE_RUNOVERBYCAR;
			MOVESPEED(ped) = VScale(MOVESPEED(car), 0.9f); // rouz edit (Claude)
			PHYS(ped)->m_vecMoveSpeed.z = 0.0f;
			if (damageDir == 1 || damageDir == 3)
				damageDir = 2;
			if (Game_nastyGame)
				DMAudio_PlayOneShot(PHYS(ped)->m_audioEntityId, SOUND_SPLATTER, 0.0f);
		} else if (knockedUp) {
			float vehColMaxY = vehColModel->boundingBox.max.y;
			float vehColMinY = vehColModel->boundingBox.min.y;
			float vehColMaxZ = vehColModel->boundingBox.max.z;
			float carFrontZ = MAT(car)->fz;
			float carHighestZ, carLength;

			if (carFrontZ < -0.2f) {
				// Highest point of car's back
				carHighestZ = MatTimes(car, V3(0.0f, vehColMinY, vehColMaxZ)).z;
				carLength = vehColMaxY - vehColMinY;

			} else if (carFrontZ > 0.1f) {
				// Highest point of car's front
				carHighestZ = MatTimes(car, V3(0.0f, vehColMaxY, vehColMaxZ)).z;
				float highestZDist = carHighestZ - MAT(ped)->pz;
				if (highestZDist > 0.0f) {
					MAT(ped)->pz += 0.5f * highestZDist;
					carHighestZ += highestZDist * 0.25f;
				}
				carLength = vehColMaxY;

			} else {
				// Highest point of car's front
				carHighestZ = MatTimes(car, V3(0.0f, vehColMaxY, vehColMaxZ)).z;
				carLength = vehColMaxY;
			}

			float pedJumpSpeedToReachHighestZ = (carHighestZ - MAT(ped)->pz) / (carLength / VMag(MOVESPEED(car)));

			// TODO: What are we doing down here?
			float unknown = ((General_GetRandomNumber() % 256) * 0.002 + 1.5) * pedJumpSpeedToReachHighestZ;

			// After ped point distVec isn't really distVec.
			distVec = MOVESPEED(car);
			distVec = VNormalise(distVec);
			distVec = VScale(distVec, 0.2 * unknown); // rouz edit (Claude)

			if (damageDir != 1 && damageDir != 3)
				distVec.z += unknown;
			else
				distVec.z += 1.5f * unknown;

			MOVESPEED(ped) = distVec;
			damageDir += 2;
			if (damageDir > 3)
				damageDir = damageDir - 4;

			if ((VEH(car)->m_vehType == VEHICLE_TYPE_CAR)) {
				CObject *bonnet = Automobile_RemoveBonnetInPedCollision((CVehicle*)car);

				if (bonnet) {
					if (General_GetRandomNumber() & 1) {
						MOVESPEED(bonnet) = VAdd(MOVESPEED(bonnet), MatTimes3x3(car, V3(0.1f, 0.0f, 0.5f))); // rouz edit (Claude)
					} else {
						MOVESPEED(bonnet) = VAdd(MOVESPEED(bonnet), MatTimes3x3(car, V3(-0.1f, 0.0f, 0.5f))); // rouz edit (Claude)
					}
					CVector forceDir = VScale(Up(car), 10.0f); // rouz edit (Claude)
					TurnForce(bonnet, forceDir, Forward(car));
				}
			}
		}

		if (VEH(car)->pDriver) {
			Events_RegisterEntity((PED(ped)->m_nPedType == PEDTYPE_COP ? EVENT_HIT_AND_RUN_COP : EVENT_HIT_AND_RUN), EVENT_ENTITY_PED, (CEntity*)ped, VEH(car)->pDriver, 1000);
		}

		// The piece of the ped that is damaged is chosen in C
		ePedPieceTypes pieceToDamage = (ePedPieceTypes)PedFightLogic_PieceForNode(nodeToDamage);
		Ped_InflictDamage((CEntity*)ped, (CEntity*)car, killMethod, 1000.0f, pieceToDamage, damageDir);

		if (Ped_DyingOrDead((CPed*)ped)
			&& PED(ped)->bIsPedDieAnimPlaying && !PED(ped)->m_pCollidingEntity) {
			PED(ped)->m_pCollidingEntity = (CEntity*)car;
		}
		if (nodeToDamage == PED_MID)
			PED(ped)->bKnockedUpIntoAir = true;
		else
			PED(ped)->bKnockedUpIntoAir = false;

		distVec = VNormalise(distVec);

		distVec = VScale(distVec, PedLogic_CarHitMassScale(PHYS(car)->m_fMass)); // rouz edit (Claude)
		MoveForce(car, VScale(distVec, -100.0f)); // rouz edit (Claude)
		Ped_Say((CEntity*)ped, SOUND_PED_DEFEND);

	} else if (PHYS(ped)->m_vecDamageNormal.z < -0.8f && impulse > 3.0f
		|| impulse > 6.0f && (!Ped_IsPlayer((CEntity*)ped) || impulse > 10.0f)) {

		PED(ped)->bIsStanding = false;
		uint8 fallDirection = PedLocalDir(ped, V2Of(VNeg(MOVESPEED(car))));
		float damage;
		if (Ped_IsPlayer((CEntity*)ped) && ENT(car)->m_modelIndex == MI_TRAIN)
			damage = 150.0f;
		else
			damage = 30.0f;
	
		Ped_InflictDamage((CEntity*)ped, (CEntity*)car, WEAPONTYPE_RAMMEDBYCAR, damage, PEDPIECE_TORSO, fallDirection);
		Ped_SetFall((CPed*)ped, 1000, (AnimationId)(fallDirection + ANIM_STD_HIGHIMPACT_FRONT), true);

		if (ONGROUND(ped) && !PED(ped)->m_pCollidingEntity &&
			(!Ped_IsPlayer((CEntity*)ped) || ENT(ped)->bHasHitWall || ENT(car)->m_modelIndex == MI_TRAIN || PHYS(ped)->m_vecDamageNormal.z < -0.8f)) {

			PED(ped)->m_pCollidingEntity = (CEntity*)car;
		}

		PED(ped)->bKnockedUpIntoAir = false;
		if (ENT(car)->m_modelIndex != MI_TRAIN && !ENT(ped)->bHasHitWall) {
			MOVESPEED(ped) = VScale(MOVESPEED(car), 0.75f); // rouz edit (Claude)
		}
		PHYS(ped)->m_vecMoveSpeed.z = 0.0f;
		distVec = VNormalise(distVec);
		distVec = VScale(distVec, PedLogic_CarHitMassScale(PHYS(car)->m_fMass)); // rouz edit (Claude)
		MoveForce(car, VScale(distVec, -60.0f)); // rouz edit (Claude)
		Ped_Say((CEntity*)ped, SOUND_PED_DEFEND);
	}

	if (Ped_IsGangMember((CPed*)ped)) {
		CPed *driver = VEH(car)->pDriver;
		if (driver && Ped_IsPlayer((CEntity*)driver)
#ifdef FIX_BUGS
			&& (PED(ped)->CharCreatedBy != MISSION_CHAR || PED(ped)->bRespondsToThreats) && (!PED(ped)->m_leader || PED(ped)->m_leader != driver)
#endif
			) {
			Ped_RegisterThreatWithGangPeds((CPed*)ped, (CEntity*)driver);
		}
	}
}

void
Ped_DriveVehicle(CPed *ped)
{
	if (ENT(ped)->bOffscreen)
		return;

	CVehicle *veh = PED(ped)->m_pMyVehicle;
	if ((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE)) {
		CBike *bike = (CBike*)veh;
		float blendDelta = 1.0f;
		float targetUDLean = 0.0f;
		CAnimBlendAssociation *leftAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_BIKE_LEFT);
		CAnimBlendAssociation *rightAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_BIKE_RIGHT);
		CAnimBlendAssociation *stillAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_BIKE_READY);
		CAnimBlendAssociation *fwdAssoc, *backAssoc;
		if (Ped_IsPlayer((CEntity*)ped)) {
			fwdAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_BIKE_LEANF);
			backAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_BIKE_LEANB);
		}
		CAnimBlendAssociation *walkbackAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_BIKE_WALKBACK);
		CAnimBlendAssociation *drivebyAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_BIKE_DRIVEBY_LHS);
		if (!drivebyAssoc)
			drivebyAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_BIKE_DRIVEBY_RHS);
		if (!drivebyAssoc)
			drivebyAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_BIKE_DRIVEBY_FORWARD);

		float velocityFwdDotProd = VDot(MOVESPEED(bike), Forward(bike));
		if (VMagSqr(TURNSPEED(ped)) > 0.09f) {
			Bike_KnockOffRider((CVehicle*)bike, WEAPONTYPE_FALL, 2, ped, false);
			if (VEH(bike)->pPassengers[0])
				Bike_KnockOffRider((CVehicle*)bike, WEAPONTYPE_FALL, 2, VEH(bike)->pPassengers[0], false);
			return;
		}
		if (!drivebyAssoc && General_AbsBelow(velocityFwdDotProd, 0.02f)) {
			if (!stillAssoc || stillAssoc->blendAmount < 1.0 && stillAssoc->blendDelta <= 0.0) {
				// Use the complete C animation manager at the original call boundary
				stillAssoc = AnimManager_BlendAnimation(CLUMP(ped), BIKE(bike)->m_bikeAnimType, ANIM_BIKE_READY, 2.0f);
			}
		} else {
			if (velocityFwdDotProd >= 0.0f) {
				if (stillAssoc && stillAssoc->blendDelta >= 0.0f)
					stillAssoc->blendDelta = -4.0f;
				if (walkbackAssoc && walkbackAssoc->blendDelta >= 0.0f)
					walkbackAssoc->blendDelta = -4.0f;
			} else {
				float maxReverseSpeed = VEH(bike)->pHandling->Transmission.fMaxReverseVelocity;
				if (3.5f * maxReverseSpeed > velocityFwdDotProd && (BIKE(bike)->m_nWheelsOnGround || MAT(bike)->uz < -0.5f)) { // rouz edit (Claude)
					Bike_KnockOffRider((CVehicle*)bike, WEAPONTYPE_FALL, 2, ped, false);
					if (VEH(bike)->pPassengers[0])
						Bike_KnockOffRider((CVehicle*)bike, WEAPONTYPE_FALL, 2, VEH(bike)->pPassengers[0], false);
					return;
				}
				if (VEH(bike)->m_fGasPedal >= 0.0 || velocityFwdDotProd <= maxReverseSpeed * 1.5) {
					if (Ped_IsPlayer((CEntity*)ped) && velocityFwdDotProd < maxReverseSpeed * 1.5)
						targetUDLean = -1.0f;

					if (stillAssoc && stillAssoc->blendDelta >= 0.0f)
						stillAssoc->blendDelta = -4.0f;

					if (walkbackAssoc && walkbackAssoc->blendDelta >= 0.0f) {
						walkbackAssoc->blendDelta = -4.0f;
					}
				} else if (!walkbackAssoc || walkbackAssoc->blendAmount < 1.0f && walkbackAssoc->blendDelta <= 0.0f) {
					// Use the complete C animation manager at the original call boundary
					walkbackAssoc = AnimManager_BlendAnimation(CLUMP(ped), BIKE(bike)->m_bikeAnimType, ANIM_BIKE_WALKBACK, 4.0f);
				}
			}
		}
		if (stillAssoc)
			blendDelta = PedLogic_BlendRemaining(blendDelta, 1.0f, (*Timer_GetTimeStepNonClipped()), stillAssoc->blendDelta, stillAssoc->blendAmount);

		if (drivebyAssoc)
			blendDelta = PedLogic_BlendRemaining(blendDelta, blendDelta, (*Timer_GetTimeStepNonClipped()), drivebyAssoc->blendDelta, drivebyAssoc->blendAmount);

		if (walkbackAssoc)
			blendDelta = PedLogic_BlendRemaining(blendDelta, blendDelta, (*Timer_GetTimeStepNonClipped()), walkbackAssoc->blendDelta, walkbackAssoc->blendAmount);

		float targetLRLean;

		// Smooth the lean amount
		if (targetUDLean == -1.0f) {
			targetLRLean = 0.0f;
		} else {
			targetLRLean = Clamp(BIKE(bike)->m_fLeanLRAngle / BIKE(bike)->pBikeHandling->fFullAnimLean, -1.0f, 1.0f);
		}

		// Delegate the blend of the sideways lean to the C implementation
		BIKE(bike)->m_fPedLeanAmountLR = PedLogic_BikeLeanLRBlend(BIKE(bike)->m_fPedLeanAmountLR, targetLRLean, (*Timer_GetTimeStep()));

		// Delegate the forward/backward lean to the C implementation
		bool setWheelieCam, wheelieCam;
		targetUDLean = PedLogic_BikeLeanUD(Ped_IsPlayer((CEntity*)ped), targetUDLean, targetLRLean, BIKE(bike)->m_fLeanInput, BIKE(bike)->m_aWheelTimer, MAT(bike)->fz,
			BIKE(bike)->pBikeHandling->fStoppieAng, BIKE(bike)->pBikeHandling->fWheelieAng, VEH(bike)->m_fBrakePedal, VEH(bike)->m_fGasPedal, velocityFwdDotProd,
			VEH(bike)->pHandling->Transmission.fMaxCruiseVelocity, &setWheelieCam, &wheelieCam);
		if (setWheelieCam)
			BIKE(bike)->bWheelieCam = wheelieCam;
		if (Ped_IsPlayer((CEntity*)ped)) {
			// Delegate the blend of the forward lean to the C implementation
			BIKE(bike)->m_fPedLeanAmountUD = PedLogic_BikeLeanUDBlend(BIKE(bike)->m_fPedLeanAmountUD, targetUDLean, (*Timer_GetTimeStep()));
		} else {
			BIKE(bike)->m_fPedLeanAmountUD = 0.0f;
		}

		float fwdBackLeanAmount, leftRightLeanAmount;
		// Delegate the weights of the lean animations to the C implementation
		PedLogic_BikeLeanAmounts(BIKE(bike)->m_fPedLeanAmountLR, BIKE(bike)->m_fPedLeanAmountUD, Ped_IsPlayer((CEntity*)ped), &fwdBackLeanAmount, &leftRightLeanAmount);
		float fwdBackBlend = fwdBackLeanAmount * blendDelta;
		float leftRightBlend = leftRightLeanAmount * blendDelta;
		if (Ped_IsPlayer((CEntity*)ped)) {
			if (!fwdAssoc)
				// Use the complete C animation manager at the original call boundary
				fwdAssoc = AnimManager_AddAnimation(CLUMP(ped), BIKE(bike)->m_bikeAnimType, ANIM_BIKE_LEANF);
			if (!backAssoc)
				// Use the complete C animation manager at the original call boundary
				backAssoc = AnimManager_AddAnimation(CLUMP(ped), BIKE(bike)->m_bikeAnimType, ANIM_BIKE_LEANB);

			if (BIKE(bike)->m_fPedLeanAmountUD < 0.0f) {
				backAssoc->blendAmount = fwdBackBlend;
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetCurrentTime(backAssoc,-(BIKE(bike)->m_fPedLeanAmountUD * backAssoc->hierarchy->totalLength));
				backAssoc->flags &= ~ASSOC_RUNNING;
				fwdAssoc->blendAmount = 0.0f;
			} else {
				fwdAssoc->blendAmount = fwdBackBlend;
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetCurrentTime(fwdAssoc,BIKE(bike)->m_fPedLeanAmountUD* fwdAssoc->hierarchy->totalLength);
				fwdAssoc->flags &= ~ASSOC_RUNNING;
				backAssoc->blendAmount = 0.0f;
			}
		}
		if (!leftAssoc)
			// Use the complete C animation manager at the original call boundary
			leftAssoc = AnimManager_AddAnimation(CLUMP(ped), BIKE(bike)->m_bikeAnimType, ANIM_BIKE_LEFT);
		if (!rightAssoc)
			// Use the complete C animation manager at the original call boundary
			rightAssoc = AnimManager_AddAnimation(CLUMP(ped), BIKE(bike)->m_bikeAnimType, ANIM_BIKE_RIGHT);

		if (BIKE(bike)->m_fPedLeanAmountLR < 0.0f) {
			leftAssoc->blendAmount = leftRightBlend;
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetCurrentTime(leftAssoc,-(BIKE(bike)->m_fPedLeanAmountLR * leftAssoc->hierarchy->totalLength));
			leftAssoc->flags &= ~ASSOC_RUNNING;
			rightAssoc->blendAmount = 0.0f;
		} else {
			rightAssoc->blendAmount = leftRightBlend;
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetCurrentTime(rightAssoc,BIKE(bike)->m_fPedLeanAmountLR* rightAssoc->hierarchy->totalLength);
			rightAssoc->flags &= ~ASSOC_RUNNING;
			leftAssoc->blendAmount = 0.0f;
		}
		if (velocityFwdDotProd > 0.3f) {
			RwV3d Xaxis = { 1.0f, 0.0f, 0.0f };
			RwV3d Yaxis = { 0.0f, 1.0f, 0.0f };
			// Use the C animation frame while retaining the original live SDK objects
			RtQuatRotate(&AnimBlendFrame_GetHAnim(PED(ped)->m_pFrames[PED_HEAD])->q, &Xaxis, General_GetRandomNumberInRangeFloat(-6.0f * velocityFwdDotProd, 6.0f * velocityFwdDotProd), rwCOMBINEPOSTCONCAT);
			// Use the C animation frame while retaining the original live SDK objects
			RtQuatRotate(&AnimBlendFrame_GetHAnim(PED(ped)->m_pFrames[PED_HEAD])->q, &Yaxis, General_GetRandomNumberInRangeFloat(-6.0f * velocityFwdDotProd, 6.0f * velocityFwdDotProd), rwCOMBINEPOSTCONCAT);
			PED(ped)->bDontAcceptIKLookAts = true;
		}
		return;
	}

	if (!Ped_IsPlayer((CEntity*)ped))
		return;

	float steerAngle = VEH(PED(ped)->m_pMyVehicle)->m_fSteerAngle;
	CAnimBlendAssociation* lDriveAssoc;
	CAnimBlendAssociation* rDriveAssoc;
	CAnimBlendAssociation* lbAssoc;
	CAnimBlendAssociation* sitAssoc;
	if ((VEH(PED(ped)->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BOAT) && !(VEH(PED(ped)->m_pMyVehicle)->pHandling->Flags & HANDLING_SIT_IN_BOAT)) {
		sitAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_BOAT_DRIVE);

		if (!sitAssoc || sitAssoc->blendAmount < 1.0f) {
			return;
		}

		lDriveAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_BOAT_DRIVE_LEFT);
		rDriveAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_BOAT_DRIVE_RIGHT);
		lbAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_BOAT_LOOKBEHIND);
	} else if (VEH(PED(ped)->m_pMyVehicle)->bLowVehicle) {
		sitAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_CAR_SIT_LO);

		if (!sitAssoc || sitAssoc->blendAmount < 1.0f) {
			return;
		}

		lDriveAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_CAR_DRIVE_LEFT_LO);
		lbAssoc = nil;
		rDriveAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_CAR_DRIVE_RIGHT_LO);
	} else {
		sitAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_CAR_SIT);

		if (!sitAssoc || sitAssoc->blendAmount < 1.0f) {
			return;
		}

		lDriveAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_CAR_DRIVE_LEFT);
		rDriveAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_CAR_DRIVE_RIGHT);
		lbAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_CAR_LOOKBEHIND);
	}

	if (lbAssoc &&
		Camera_GetActiveCamMode() == CAMERA_MODE_1STPERSON
		&& Camera_GetActiveCamDirectionWasLooking() == LOOKING_LEFT) {
		lbAssoc->blendDelta = -1000.0f;
	}

	CAnimBlendAssociation* driveByAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_CAR_DRIVEBY_LEFT);
	if (!driveByAssoc)
		driveByAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_CAR_DRIVEBY_RIGHT);
	if (!driveByAssoc)
		driveByAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_CAR_DRIVEBY_LEFT_LO);
	if (!driveByAssoc)
		driveByAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_STD_CAR_DRIVEBY_RIGHT_LO);

	if (VEH(PED(ped)->m_pMyVehicle)->bLowVehicle || VEH(PED(ped)->m_pMyVehicle)->m_fGasPedal >= 0.0f || driveByAssoc ||
		Vehicle_GetAppearance((CVehicle*)PED(ped)->m_pMyVehicle) == VEHICLE_APPEARANCE_HELI || Vehicle_GetAppearance((CVehicle*)PED(ped)->m_pMyVehicle) == VEHICLE_APPEARANCE_PLANE) {
		if (steerAngle == 0.0f || driveByAssoc) {
			if (lDriveAssoc)
				lDriveAssoc->blendAmount = 0.0f;
			if (rDriveAssoc)
				rDriveAssoc->blendAmount = 0.0f;

		} else if (steerAngle <= 0.0f) {
			if (lDriveAssoc)
				lDriveAssoc->blendAmount = 0.0f;

			if (rDriveAssoc)
				// Delegate the blend of the animation to the C implementation
				rDriveAssoc->blendAmount = PedLogic_DriveBlend(steerAngle, -100.0f);
			else if ((VEH(PED(ped)->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BOAT) && !(VEH(PED(ped)->m_pMyVehicle)->pHandling->Flags & HANDLING_SIT_IN_BOAT))
				// Use the complete C animation manager at the original call boundary
				AnimManager_AddAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_BOAT_DRIVE_RIGHT);
			else if (VEH(PED(ped)->m_pMyVehicle)->bLowVehicle)
				// Use the complete C animation manager at the original call boundary
				AnimManager_AddAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_CAR_DRIVE_RIGHT_LO);
			else
				// Use the complete C animation manager at the original call boundary
				AnimManager_AddAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_CAR_DRIVE_RIGHT);

		} else {
			if (rDriveAssoc)
				rDriveAssoc->blendAmount = 0.0f;

			if (lDriveAssoc)
				// Delegate the blend of the animation to the C implementation
				lDriveAssoc->blendAmount = PedLogic_DriveBlend(steerAngle, 100.0f);
			else if ((VEH(PED(ped)->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BOAT) && !(VEH(PED(ped)->m_pMyVehicle)->pHandling->Flags & HANDLING_SIT_IN_BOAT))
				// Use the complete C animation manager at the original call boundary
				AnimManager_AddAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_BOAT_DRIVE_LEFT);
			else if (VEH(PED(ped)->m_pMyVehicle)->bLowVehicle)
				// Use the complete C animation manager at the original call boundary
				AnimManager_AddAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_CAR_DRIVE_LEFT_LO);
			else
				// Use the complete C animation manager at the original call boundary
				AnimManager_AddAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_CAR_DRIVE_LEFT);
		}

		if (lbAssoc)
			lbAssoc->blendDelta = -4.0f;
	} else {

		if ((Camera_GetActiveCamMode() != CAMERA_MODE_1STPERSON
			|| Camera_GetActiveCamDirectionWasLooking() != LOOKING_LEFT)
			&& (!lbAssoc || lbAssoc->blendAmount < 1.0f && lbAssoc->blendDelta <= 0.0f)) {

			if ((VEH(PED(ped)->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BOAT) && !(VEH(PED(ped)->m_pMyVehicle)->pHandling->Flags & HANDLING_SIT_IN_BOAT))
				// Use the complete C animation manager at the original call boundary
				AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_BOAT_LOOKBEHIND, 4.0f);
			else
				// Use the complete C animation manager at the original call boundary
				AnimManager_BlendAnimation(CLUMP(ped), ASSOCGRP_STD, ANIM_STD_CAR_LOOKBEHIND, 4.0f);
		}
	}
}

void
Ped_RemoveWeaponAnims(CPed *ped, int32 unused, float animDelta)
{	
	CAnimBlendAssociation *weaponAssoc;
	//WeaponInfo_GetWeaponInfo(unused);

	weaponAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_WEAPON_FIRE);
	if (weaponAssoc) {
		weaponAssoc->blendDelta = animDelta;
		weaponAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}
	weaponAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_WEAPON_FIRE_2ND);
	if (weaponAssoc) {
		weaponAssoc->blendDelta = animDelta;
		weaponAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}
	weaponAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_WEAPON_FIRE_3RD);
	if (weaponAssoc) {
		weaponAssoc->blendDelta = animDelta;
		weaponAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}
	weaponAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_WEAPON_RELOAD);
	if (weaponAssoc) {
		weaponAssoc->blendDelta = animDelta;
		weaponAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}
	weaponAssoc = RpAnimBlendClumpGetAssociation(CLUMP(ped), ANIM_MELEE_IDLE_FIGHTMODE);
	if (weaponAssoc) {
		weaponAssoc->flags |= ASSOC_DELETEFADEDOUT;
		if (weaponAssoc->flags & ASSOC_PARTIAL)
			weaponAssoc->blendDelta = animDelta;
		else
			// Use the complete C animation manager at the original call boundary
			AnimManager_BlendAnimation(CLUMP(ped), PED(ped)->m_animGroup, ANIM_STD_IDLE, -animDelta);
	}
}

//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
