//+ rouz edit (Claude)
// The cop peds, in C
#include "common.h"

#include "World.h"
#include "PlayerPed.h"
#include "CopPed.h"
#include "PedLogic.h"
#include "CopLogic.h"
#include "Wanted.h"
#include "DMAudio.h"
#include "ModelIndices.h"
#include "Vehicle.h"
#include "RpAnimBlend.h"
#include "AnimBlendAssociation.h"
#include "AnimManager.h"
#include "General.h"
#include "ZoneCull.h"
#include "CarCtrl.h"
#include "Camera.h"
#include "PedPlacement.h"
#include "Ropes.h"
#include "Stinger.h"
#include "Game.h"
#include "Timer.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "EntityLogic.h"
#include "PhysicalForces.h"
#include "MatrixMath.h"
#include "PedIK.h"
#include "Weapon.h"
#include "WeaponInfo.h"
#include "ColPoint.h"

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define COP(e) ((CCopPedData*)((CPedStruct*)ENTCHK(e, ENTCHK_COP) + 1)) // rouz edit (Claude)
#define PLAYER(e) ((CPlayerPedData*)((CPedStruct*)ENTCHK(e, ENTCHK_PLAYER) + 1)) // rouz edit (Claude)

static CWeaponData *
GetWeapon(CPed *ped)
{
	return &PED(ped)->m_weapons[PED(ped)->m_currentWeapon];
}

// The squared distance between two entities, in the order of the original CVector operations
static float
DistSqr(void *a, void *b)
{
	float dx = MAT(a)->px - MAT(b)->px;
	float dy = MAT(a)->py - MAT(b)->py;
	float dz = MAT(a)->pz - MAT(b)->pz;
	return dx*dx + dy*dy + dz*dz;
}

// CPed::SetFindPathAndFlee, fleeing a position
static void
SetFindPathAndFleePos(CPed *ped, float x, float y, int time, bool walk)
{
	Ped_SetFleePosition((CEntity*)ped, x, y, time);
	PED(ped)->bUsePedNodeSeek = true;
	PED(ped)->m_pNextPathNode = nil;
	if (walk)
		Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
}

// CVehicle::IsAlarmOn
static bool
IsAlarmOn(CVehicle *veh)
{
	return VEH(veh)->m_nAlarmState != 0 && VEH(veh)->m_nAlarmState != -1 && ENT(veh)->m_status != STATUS_WRECKED;
}

// The fall back to the street once the abseil is over
static void
LandHeliSwat(CPed *ped)
{
	ENT(ped)->bUsesCollision = true;
	PHYS(ped)->m_vecMoveSpeed.x = 0.f;
	PHYS(ped)->m_vecMoveSpeed.y = 0.f;
	PHYS(ped)->m_vecMoveSpeed.z = 0.f;
	Ped_SetPedState((CEntity*)ped, PED_IDLE);
	COP(ped)->m_nCopType = COP_SWAT;
	Ped_SetInTheAir(ped);
	PED(ped)->bKnockedUpIntoAir = true;
}

void
CopPed_Init(CPed *ped, int32 copType, int32 modifier)
{
	CPedData *p = PED(ped);
	CCopPedData *cop = COP(ped);
	cop->m_nCopType = (eCopType)copType;
	switch (copType) {
	case COP_STREET:
		Entity_SetModelIndex((CEntity*)ped, MI_COP);
		Ped_GiveWeapon(ped, WEAPONTYPE_NIGHTSTICK, 1000, true);
		Ped_GiveDelayedWeapon(ped, WEAPONTYPE_COLT45, 1000);
		p->m_currentWeapon = WEAPONTYPE_UNARMED;
		p->m_fArmour = 0.0f;
		p->m_wepSkills = 208; /* TODO: what is this? seems unused */
		p->m_wepAccuracy = 60;
		break;
	case COP_FBI:
		Entity_SetModelIndex((CEntity*)ped, MI_FBI);
		Ped_GiveDelayedWeapon(ped, WEAPONTYPE_MP5, 1000);
		Ped_SetCurrentWeaponType(ped, WEAPONTYPE_MP5);
		p->m_fArmour = 100.0f;
		p->m_wepSkills = 176; /* TODO: what is this? seems unused */
		p->m_wepAccuracy = 76;
		break;
	case COP_SWAT:
	case COP_HELI_SWAT:
		Entity_SetModelIndex((CEntity*)ped, MI_SWAT);
		Ped_GiveDelayedWeapon(ped, WEAPONTYPE_UZI, 1000);
		Ped_SetCurrentWeaponType(ped, WEAPONTYPE_UZI);
		p->m_fArmour = 50.0f;
		p->m_wepSkills = 32; /* TODO: what is this? seems unused */
		p->m_wepAccuracy = 68;
		break;
	case COP_ARMY:
		Entity_SetModelIndex((CEntity*)ped, MI_ARMY);
		Ped_GiveDelayedWeapon(ped, WEAPONTYPE_MP5, 1000);
		Ped_SetCurrentWeaponType(ped, WEAPONTYPE_MP5);
		p->m_fArmour = 100.0f;
		p->m_wepSkills = 32; /* TODO: what is this? seems unused */
		p->m_wepAccuracy = 84;
		break;
	case COP_MIAMIVICE:
		switch (modifier) {
		case 0: Entity_SetModelIndex((CEntity*)ped, MI_VICE1); break;
		case 1: Entity_SetModelIndex((CEntity*)ped, MI_VICE2); break;
		case 2: Entity_SetModelIndex((CEntity*)ped, MI_VICE3); break;
		case 3: Entity_SetModelIndex((CEntity*)ped, MI_VICE4); break;
		case 4: Entity_SetModelIndex((CEntity*)ped, MI_VICE5); break;
		case 5: Entity_SetModelIndex((CEntity*)ped, MI_VICE6); break;
		case 6: Entity_SetModelIndex((CEntity*)ped, MI_VICE7); break;
		case 7: Entity_SetModelIndex((CEntity*)ped, MI_VICE8); break;
		default: assert(0); break;
		}
		Ped_GiveDelayedWeapon(ped, WEAPONTYPE_UZI, 1000);
		Ped_SetCurrentWeaponType(ped, WEAPONTYPE_UZI);
		p->m_fArmour = 100.0f;
		p->m_wepSkills = 176;
		p->m_wepAccuracy = 76;
		break;
	}
	cop->m_bIsInPursuit = false;
	cop->field_5FE = 1;
	cop->m_bIsDisabledCop = false;
	p->m_attackTimer = 0;
	cop->m_bBeatingSuspect = false;
	cop->m_bStopAndShootDisabledZone = false;
	cop->m_bDragsPlayerFromCar = false;
	cop->m_bZoneDisabled = false;
	cop->field_628 = -1;
	cop->m_nRoadblockVeh = nil;
	cop->m_bThrowsSpikeTrap = false;
	cop->m_pRopeEntity = nil;
	cop->m_fAbseilPos = 0.0f;
	cop->m_nHassleTimer = 0;
	cop->field_61C = 0;
	cop->field_624 = 0;

	// Allocate and construct the cop stinger
	cop->m_pStinger = (CStinger*)malloc(sizeof(CStinger));
	assert(cop->m_pStinger);
	Stinger_Construct(cop->m_pStinger);
	Ped_SetWeaponLockOnTarget(ped, nil);
}

void
CopPed_Destroy(CPed *ped)
{
	CopPed_ClearPursuit(ped);
	Stinger_Remove(COP(ped)->m_pStinger);

	// The stinger has no destructor, release its memory
	free(COP(ped)->m_pStinger);
}

// Parameter should always be CPlayerPed, but it seems they considered making civilians arrestable at some point
// Distance of a cop to its target
static float
CopDistanceToTarget(void *cop)
{
	return COP(cop)->m_fDistanceToTarget;
}

void
CopPed_SetArrestPlayer(CPed *ped, CPed *player)
{
	CPedData *p = PED(ped);
	if (!Ped_IsPedInControl((CEntity*)ped) || !player)
		return;

	CPedData *pl = PED(player);
	Ped_Say((CEntity*)player, SOUND_PED_PLAYER_REACTTOCOP);
	Ped_Say((CEntity*)ped, SOUND_PED_ARREST_COP);

	if (PedLogic_EnteringCar(pl)) {
		if ((*Timer_GetTimeInMilliseconds()) > p->m_nPedStateTimer)
			return;

		// why?
		pl->bGonnaKillTheCarJacker = true;

		// Genius
		PLAYER(FindPlayerPed())->m_bCanBeDamaged = false;
		PLAYER(player)->m_pArrestingCop = (CCopPed*)ped;
		Entity_RegisterReference((CEntity*)ped, (CEntity**)&PLAYER(player)->m_pArrestingCop);

	} else if (pl->m_nPedState != PED_DIE && pl->m_nPedState != PED_DEAD && pl->m_nPedState != PED_ARRESTED) {
		pl->m_nLastPedState = pl->m_nPedState;
		Ped_SetPedState((CEntity*)player, PED_ARRESTED);

		PLAYER(FindPlayerPed())->m_bCanBeDamaged = false;
		PLAYER(player)->m_pArrestingCop = (CCopPed*)ped;
		Entity_RegisterReference((CEntity*)ped, (CEntity**)&PLAYER(player)->m_pArrestingCop);
	}

	Ped_SetPedState((CEntity*)ped, PED_ARREST_PLAYER);
	Ped_SetObjective(ped, OBJECTIVE_NONE);
	p->m_prevObjective = OBJECTIVE_NONE;
	p->bIsPointingGunAt = false;
	p->m_pSeekTarget = (CEntity*)player;
	Entity_RegisterReference(p->m_pSeekTarget, (CEntity**)&p->m_pSeekTarget);
	Ped_SetCurrentWeaponType(ped, WEAPONTYPE_COLT45);
	if (pl->bInVehicle && pl->m_pMyVehicle) {
		CVehicle *veh = pl->m_pMyVehicle;
		VEH(veh)->m_nNumGettingIn = 0;
		VEH(veh)->m_nGettingInFlags = 0;
		VEH(veh)->bIsHandbrakeOn = true;
		ENT(veh)->m_status = STATUS_PLAYER_DISABLED;
	}
	if (GetWeapon(ped)->m_eWeaponType == WEAPONTYPE_UNARMED || GetWeapon(ped)->m_eWeaponType == WEAPONTYPE_BRASSKNUCKLE)
		Ped_SetCurrentWeaponType(ped, WEAPONTYPE_COLT45);
}

void
CopPed_ClearPursuit(CPed *ped)
{
	CPedData *p = PED(ped);
	CCopPedData *cop = COP(ped);
	CPlayerPed *player = FindPlayerPed();
	if (!player)
		return;

	CWanted *wanted = PLAYER(player)->m_pWanted;
	if (!cop->m_bIsInPursuit)
		return;

	cop->m_bIsInPursuit = false;

	// Delegate the removal from the list of cops to the C implementation
	PedLogic_RemoveCopFromPursuit((void**)wanted->m_pCops, wanted->m_MaxCops, &wanted->m_CurrentCops, ped);
	p->m_objective = OBJECTIVE_NONE;
	p->m_prevObjective = OBJECTIVE_NONE;
	p->m_nLastPedState = PED_NONE;
	p->bIsRunning = false;
	p->bNotAllowedToDuck = false;
	p->bKindaStayInSamePlace = false;
	cop->m_bStopAndShootDisabledZone = false;
	cop->m_bDragsPlayerFromCar = false;
	cop->m_bZoneDisabled = false;
	Ped_ClearObjective(ped);
	if (Ped_IsPedInControl((CEntity*)ped)) {
		if (!p->m_pMyVehicle || Wanted_GetWantedLevel(wanted) != 0)  {
			if (p->m_pMyVehicle && DistSqr(p->m_pMyVehicle, ped) < 5.0f*5.0f) {
				p->m_nLastPedState = PED_IDLE;
				Ped_SetSeekEntity(ped, (CEntity*)p->m_pMyVehicle, 2.5f);
			} else {
				p->m_nLastPedState = PED_WANDER_PATH;
				CPlayerPed *fleeFrom = FindPlayerPed();
				SetFindPathAndFleePos(ped, MAT(fleeFrom)->px, MAT(fleeFrom)->py, 10000, true);
			}
		} else {
			Ped_SetObjectiveEntity(ped, OBJECTIVE_ENTER_CAR_AS_DRIVER, p->m_pMyVehicle);
		}
	}
}

// TODO: I don't know why they needed that parameter.
void
CopPed_SetPursuit(CPed *ped, bool ignoreCopLimit)
{
	CPedData *p = PED(ped);
	CCopPedData *cop = COP(ped);
	if ((*Timer_GetTimeInMilliseconds()) < cop->field_61C)
		return;

	CWanted *wanted = PLAYER(FindPlayerPed())->m_pWanted;
	if (cop->m_bIsInPursuit || !Ped_IsPedInControl((CEntity*)ped))
		return;

	// Delegate the search of a free slot in the list of cops to the C implementation
	cop->m_bIsInPursuit = PedLogic_AddCopToPursuit((void**)wanted->m_pCops, wanted->m_MaxCops, &wanted->m_CurrentCops, ped, ignoreCopLimit);
	if (cop->m_bIsInPursuit) {
		Ped_ClearObjective(ped);
		p->m_prevObjective = OBJECTIVE_NONE;
		Ped_SetObjectiveEntity(ped, OBJECTIVE_KILL_CHAR_ON_FOOT, FindPlayerPed());
		Ped_SetObjectiveTimer(ped, 0);
		p->bNotAllowedToDuck = true;
		p->bIsRunning = true;
		cop->m_bStopAndShootDisabledZone = false;
	}
}

void
CopPed_ArrestPlayer(CPed *ped)
{
	CPedData *p = PED(ped);
	p->m_pVehicleAnim = nil;
	CPed *suspect = (CPed*)p->m_pSeekTarget;
	if (suspect) {
		CPedData *s = PED(suspect);
		if (Ped_CanSetPedState((CEntity*)suspect))
			Ped_SetPedState((CEntity*)suspect, PED_ARRESTED);

		if (s->bInVehicle && p->m_pMyVehicle && s->m_pMyVehicle == p->m_pMyVehicle) {

			// BUG? I will never understand why they used LINE_UP_TO_CAR_2...
			Ped_LineUpPedWithCar(ped, LINE_UP_TO_CAR_2);
		}

		if (suspect && (s->m_nPedState == PED_ARRESTED || Ped_DyingOrDead(suspect) || PedLogic_EnteringCar(s))) {

			CAnimBlendAssociation *arrestAssoc = RpAnimBlendClumpGetAssociation(ENT(ped)->m_rwObject, ANIM_STD_ARREST);
			if (!arrestAssoc || arrestAssoc->blendDelta < 0.0f)
				// Use the complete C animation manager at the original call boundary
				AnimManager_BlendAnimation(ENT(ped)->m_rwObject, ASSOCGRP_STD, ANIM_STD_ARREST, 4.0f);

			CVector suspMidPos;
			PedIK_GetComponentPosition(&s->m_pedIK, (RwV3d*)&suspMidPos, PED_MID);
			p->m_fRotationDest = General_GetRadianAngleBetweenPoints(suspMidPos.x, suspMidPos.y,
				MAT(ped)->px, MAT(ped)->py);

			p->m_fRotationCur = p->m_fRotationDest;
			Placeable_SetOrientation(Entity_GetPlaceable((CEntity*)ped), 0.0f, 0.0f, p->m_fRotationCur);
		} else {
			CopPed_ClearPursuit(ped);
		}
	} else {
		CopPed_ClearPursuit(ped);
	}
}

void
CopPed_ScanForCrimes(CPed *ped)
{
	CPedData *p = PED(ped);
	CVehicle *playerVeh = FindPlayerVehicle();

	// Look for car alarms
	if (playerVeh && VEH(playerVeh)->m_vehType == VEHICLE_TYPE_CAR) {
		if (IsAlarmOn(playerVeh)) {
			if (DistSqr(playerVeh, ped) < 20.0f*20.0f)
				PlayerPed_SetWantedLevelNoDrop(FindPlayerPed(), 1);
		}
	}

	// Look for stolen cop cars
	if (!COP(ped)->m_bIsInPursuit) {
		CPlayerPed *player = FindPlayerPed();
		CPedData *pl = PED(player);
		if ((p->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || p->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER)
			&& Wanted_GetWantedLevel(PLAYER(player)->m_pWanted) == 0) {

			if (pl->m_pMyVehicle
#ifdef FIX_BUGS
				&& p->m_pMyVehicle == pl->m_pMyVehicle
#endif
				&& VEH(pl->m_pMyVehicle)->bIsLawEnforcer)
				PlayerPed_SetWantedLevelNoDrop(player, 1);
		}
	}
}

// The cop's reaction to a near ped while wandering, true when it starts chasing a criminal
static bool
CopAIConsiderNearPed(CPed *ped, CPed *nearPed)
{
	CPedData *n = PED(nearPed);
	if (n->CharCreatedBy == RANDOM_CHAR) {
		if ((n->m_nPedType == PEDTYPE_CRIMINAL || Ped_IsGangMember(nearPed))
			&& Ped_IsPedInControl((CEntity*)nearPed)) {

			bool anotherCopChasesHim = false;
			if (n->m_nPedState == PED_FLEE_ENTITY) {
				if (n->m_fleeFrom && Entity_IsPed(ENT(n->m_fleeFrom)) &&
					PED(n->m_fleeFrom)->m_nPedType == PEDTYPE_COP) {
					anotherCopChasesHim = true;
				}
			}
			if (!anotherCopChasesHim) {
				Ped_SetObjectiveEntity(ped, OBJECTIVE_KILL_CHAR_ON_FOOT, nearPed);
				Ped_SetObjectiveEntity(nearPed, OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, ped);
				n->bBeingChasedByPolice = true;
				return true;
			}
		} else {
			if (n->m_nPedType != PEDTYPE_COP && !Ped_IsPlayer((CEntity*)nearPed)
				&& Ped_IsPedInControl((CEntity*)nearPed) && COP(ped)->m_nHassleTimer < (*Timer_GetTimeInMilliseconds())) {

				if (n->m_objective == OBJECTIVE_NONE && n->m_nPedState == PED_WANDER_PATH
					&& !n->m_pLookTarget && n->m_lookTimer < (*Timer_GetTimeInMilliseconds())) {

					if (DistSqr(ped, nearPed) < 5.0f*5.0f) {

						CVector from = { MAT(ped)->px, MAT(ped)->py, MAT(ped)->pz };
						CVector to = { MAT(nearPed)->px, MAT(nearPed)->py, MAT(nearPed)->pz };
						if (World_GetIsLineOfSightClearP(&from, &to,
							true, false, false, false, false, false, false)) {
							Ped_Say((CEntity*)ped, SOUND_PED_COP_ASK_FOR_ID);
							Ped_SetObjectiveEntity(ped, OBJECTIVE_HASSLE_CHAR, nearPed);
							Ped_SetObjectiveEntity(nearPed, OBJECTIVE_WAIT_ON_FOOT_FOR_COP, ped);
							COP(ped)->m_nHassleTimer = (*Timer_GetTimeInMilliseconds()) + 100000;
						}
					}
				}
			}
		}
	}
	return false;
}

void
CopPed_CopAI(CPed *ped)
{
	CPedData *p = PED(ped);
	CCopPedData *cop = COP(ped);
	CWanted *wanted = PLAYER(FindPlayerPed())->m_pWanted;
	int wantedLevel = Wanted_GetWantedLevel(wanted);
	CEntity *playerOrHisVeh = FindPlayerVehicle() ? (CEntity*)FindPlayerVehicle() : (CEntity*)FindPlayerPed();

	if (wanted->m_bIgnoredByEveryone || wanted->m_bIgnoredByCops) {
		if (p->m_nPedState != PED_ARREST_PLAYER)
			CopPed_ClearPursuit(ped);

		return;
	}
	if (CullZones_NoPolice() && cop->m_bIsInPursuit && !cop->m_bIsDisabledCop) {
		if (p->bHitSomethingLastFrame) {
			cop->m_bZoneDisabled = true;
			cop->m_bIsDisabledCop = true;
			p->bKindaStayInSamePlace = true;
			p->bIsRunning = false;
			p->bNotAllowedToDuck = false;
			p->bCrouchWhenShooting = false;
			Ped_SetIdle((CEntity*)ped);
			Ped_ClearObjective(ped);
			CopPed_ClearPursuit(ped);
			p->m_prevObjective = OBJECTIVE_NONE;
			p->m_nLastPedState = PED_NONE;
			Ped_SetAttackTimer(ped, 0);

			// Safe distance for disabled zone? Or to just make game easier?
			if (cop->m_fDistanceToTarget > 15.0f)
				cop->m_bStopAndShootDisabledZone = true;
		}
	} else if (cop->m_bZoneDisabled && !CullZones_NoPolice()) {
		cop->m_bZoneDisabled = false;
		cop->m_bIsDisabledCop = false;
		cop->m_bStopAndShootDisabledZone = false;
		p->bKindaStayInSamePlace = false;
		p->bCrouchWhenShooting = false;
		p->bDuckAndCover = false;
		CopPed_ClearPursuit(ped);
	}
	if (wantedLevel > 0) {
		if (!cop->m_bIsDisabledCop) {
			// Turn and shoot the player's vehicle, if possible
			if (!cop->m_bIsInPursuit && !Weapon_IsTypeMelee(GetWeapon(ped)) && FindPlayerVehicle() && cop->m_fDistanceToTarget < WeaponInfo_GetWeaponInfo(GetWeapon(ped)->m_eWeaponType)->m_fRange) {
				CVehicle *pv = FindPlayerVehicle();
				if (Sqrt(PHYS(pv)->m_vecMoveSpeed.x*PHYS(pv)->m_vecMoveSpeed.x + PHYS(pv)->m_vecMoveSpeed.y*PHYS(pv)->m_vecMoveSpeed.y) > 0.1f) {
					pv = FindPlayerVehicle();
					CVector2D distToVeh = { MAT(ped)->px - MAT(pv)->px, MAT(ped)->py - MAT(pv)->py };
					float msq = distToVeh.x*distToVeh.x + distToVeh.y*distToVeh.y;

					// CVector2D::Normalise
					if (msq > 0.0f) {
						float invsqrt = RecipSqrt(msq);
						distToVeh.x *= invsqrt;
						distToVeh.y *= invsqrt;
					} else
						distToVeh.x = 1.0f;
					pv = FindPlayerVehicle();
					CVector2D vehSpeed = { PHYS(pv)->m_vecMoveSpeed.x, PHYS(pv)->m_vecMoveSpeed.y };
					msq = vehSpeed.x*vehSpeed.x + vehSpeed.y*vehSpeed.y;
					if (msq > 0.0f) {
						float invsqrt = RecipSqrt(msq);
						vehSpeed.x *= invsqrt;
						vehSpeed.y *= invsqrt;
					} else
						vehSpeed.x = 1.0f;

					if (distToVeh.x*vehSpeed.x + distToVeh.y*vehSpeed.y > 0.8f) {
						Ped_SetLookFlagEntity(ped, playerOrHisVeh, true, false);
						Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
						if (Ped_TurnBody(ped)) {
							Ped_SetAttack(ped, (CEntity*)FindPlayerVehicle());
							Ped_SetShootTimer(ped, General_GetRandomNumberInRangeFloat(500.0f, 1000.0f));
							Ped_SetAttackTimer(ped, General_GetRandomNumberInRangeFloat(200.0f, 300.0f));
						}
					} else if (p->m_nPedState == PED_ATTACK)
						Ped_RestorePreviousState(ped);
				}
			}

			if (!cop->m_bIsInPursuit || wanted->m_CurrentCops > wanted->m_MaxCops) {
				int oldCopNum = wanted->m_CurrentCops;
				int maxCops = wanted->m_MaxCops;
				void *copFarthestToTarget;

				// Delegate the decision about the pursuit to the C implementation
				switch (PedLogic_CopPursuitAction(cop->m_bIsInPursuit, (void**)wanted->m_pCops, oldCopNum, maxCops, ped, cop->m_fDistanceToTarget, CopDistanceToTarget, &copFarthestToTarget)) {
				case PED_COPPURSUIT_CLEAR_SELF:
					CopPed_ClearPursuit(ped);
					break;
				case PED_COPPURSUIT_CLEAR_FARTHEST:
					CopPed_ClearPursuit((CPed*)copFarthestToTarget);
					break;
				case PED_COPPURSUIT_JOIN:
					CopPed_SetPursuit(ped, true);
					break;
				case PED_COPPURSUIT_CLEAR_FARTHEST_AND_JOIN:
					CopPed_ClearPursuit((CPed*)copFarthestToTarget);
					CopPed_SetPursuit(ped, true);
					break;
				default:
					break;
				}
			} else
				CopPed_SetPursuit(ped, false);

			if (!cop->m_bIsInPursuit)
				return;

			if (wantedLevel > 1 && GetWeapon(ped)->m_eWeaponType == WEAPONTYPE_UNARMED)
				Ped_SetCurrentWeaponType(ped, WEAPONTYPE_COLT45);
			else if (wantedLevel == 1 && GetWeapon(ped)->m_eWeaponType == WEAPONTYPE_UNARMED && !PED(FindPlayerPed())->m_pCurrentPhysSurface) {
				// i.e. if player is on top of car, cop will still use colt45.
				Ped_SetCurrentWeaponType(ped, Ped_GetWeaponSlot(ped, WEAPONTYPE_NIGHTSTICK) >= 0 ? WEAPONTYPE_NIGHTSTICK : WEAPONTYPE_UNARMED);
			}

			if (cop->m_bBeatingSuspect && GetWeapon(ped)->m_eWeaponType == WEAPONTYPE_NIGHTSTICK)
				Ped_Say((CEntity*)ped, SOUND_PED_PULLOUTWEAPON);

			if (FindPlayerVehicle()) {
				if (cop->m_bBeatingSuspect) {
					--wanted->m_CopsBeatingSuspect;
					cop->m_bBeatingSuspect = false;
				}
				CVector speed;
				PlayerInfo_GetPlayerSpeed(&speed);
				if (cop->m_fDistanceToTarget * Sqrt(speed.x*speed.x + speed.y*speed.y + speed.z*speed.z) > 4.0f)
					CopPed_ClearPursuit(ped);
			}
			return;
		}
		Ped_SetCurrentWeaponType(ped, WEAPONTYPE_COLT45);
		CWeaponInfo *weaponInfo = WeaponInfo_GetWeaponInfo(GetWeapon(ped)->m_eWeaponType);
		float weaponRange = weaponInfo->m_fRange;
		Ped_SetLookFlagEntity(ped, playerOrHisVeh, true, false);
		Ped_TurnBody(ped);
		if (!p->bIsDucking || p->bCrouchWhenShooting && WeaponInfo_IsFlagSet(weaponInfo, WEAPONFLAG_CROUCHFIRE)) {
			if (p->m_attackTimer >= (*Timer_GetTimeInMilliseconds())) {
				if (p->m_nPedState != PED_ATTACK && p->m_nPedState != PED_FIGHT && !cop->m_bZoneDisabled) {
					CVector targetDist = { MAT(playerOrHisVeh)->px - MAT(ped)->px, MAT(playerOrHisVeh)->py - MAT(ped)->py, MAT(playerOrHisVeh)->pz - MAT(ped)->pz };
					if (cop->m_fDistanceToTarget > 30.0f) {
						if (p->bIsDucking)
							Ped_ClearDuck(ped);

						// Target is coming onto us
						CPhysicalData *tp = PHYS(playerOrHisVeh);
						if (tp->m_vecMoveSpeed.x*targetDist.x + tp->m_vecMoveSpeed.y*targetDist.y + tp->m_vecMoveSpeed.z*targetDist.z > 0.0f) {
							cop->m_bIsDisabledCop = false;
							p->bKindaStayInSamePlace = false;
							p->bNotAllowedToDuck = false;
							p->bDuckAndCover = false;
							CopPed_SetPursuit(ped, false);
							Ped_SetObjectiveEntity(ped, OBJECTIVE_KILL_CHAR_ANY_MEANS, FindPlayerPed());
						}
					} else if (cop->m_fDistanceToTarget < 5.0f
							&& (!FindPlayerVehicle() || (PHYS(FindPlayerVehicle())->m_vecMoveSpeed.x*PHYS(FindPlayerVehicle())->m_vecMoveSpeed.x
								+ PHYS(FindPlayerVehicle())->m_vecMoveSpeed.y*PHYS(FindPlayerVehicle())->m_vecMoveSpeed.y
								+ PHYS(FindPlayerVehicle())->m_vecMoveSpeed.z*PHYS(FindPlayerVehicle())->m_vecMoveSpeed.z) < (1.f/200.f)*(1.f/200.f))) {
						cop->m_bIsDisabledCop = false;
						p->bKindaStayInSamePlace = false;
						p->bNotAllowedToDuck = false;
						p->bDuckAndCover = false;
					} else {
						float dotProd;
						if (cop->m_nRoadblockVeh) {
							CVehicle *rb = cop->m_nRoadblockVeh;
							float ax = MAT(playerOrHisVeh)->px - MAT(rb)->px;
							float ay = MAT(playerOrHisVeh)->py - MAT(rb)->py;
							float bx = MAT(ped)->px - MAT(rb)->px;
							float by = MAT(ped)->py - MAT(rb)->py;
							dotProd = ax*bx + ay*by;
						} else
							dotProd = -1.0f;

						if(dotProd < 0.0f) {
							if (p->bIsDucking)
								Ped_ClearDuck(ped);
							cop->m_bIsDisabledCop = false;
							p->bKindaStayInSamePlace = false;
							p->bNotAllowedToDuck = false;
							p->bCrouchWhenShooting = false;
							p->bDuckAndCover = false;
							CopPed_SetPursuit(ped, false);
						} else {
							p->bIsPointingGunAt = true;
						}
					}
				}
			} else {
				if (cop->m_fDistanceToTarget < weaponRange) {
					CVector gunPos = { weaponInfo->m_vecFireOffset.x, weaponInfo->m_vecFireOffset.y, weaponInfo->m_vecFireOffset.z };
					Ped_TransformToNode(ped, &gunPos, PED_HANDR);

					CColPoint foundCol;
					CEntity *foundEnt;
					CVector targetPos = { MAT(playerOrHisVeh)->px, MAT(playerOrHisVeh)->py, MAT(playerOrHisVeh)->pz };
					if (!World_ProcessLineOfSightP(&gunPos, &targetPos, &foundCol, &foundEnt,
						false, true, false, false, true, false, false, false)
						|| foundEnt && foundEnt == playerOrHisVeh) {

						Ped_SetWeaponLockOnTarget(ped, playerOrHisVeh);
						Ped_SetAttack(ped, playerOrHisVeh);
						Ped_SetShootTimer(ped, General_GetRandomNumberInRangeInt(500, 1000));
					}
					Ped_SetAttackTimer(ped, General_GetRandomNumberInRangeInt(200, 300));
				}
				Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
			}
		}
	} else {
		if (!cop->m_bIsDisabledCop || cop->m_bZoneDisabled) {
			if (p->m_nPedState != PED_AIM_GUN) {
				if (cop->m_bIsInPursuit)
					CopPed_ClearPursuit(ped);

				if (Ped_IsPedInControl((CEntity*)ped)) {
					// Entering the vehicle
					if (p->m_pMyVehicle && !p->bInVehicle) {
						if (Vehicle_IsLawEnforcementVehicle(p->m_pMyVehicle)) {
							CPed *driver = VEH(p->m_pMyVehicle)->pDriver;
							if (driver) {
								if (PED(driver)->m_nPedType == PEDTYPE_COP) {
									if (p->m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER)
										Ped_SetObjectiveEntity(ped, OBJECTIVE_ENTER_CAR_AS_PASSENGER, p->m_pMyVehicle);
								} else if (Ped_IsPlayer((CEntity*)driver)) {
									PlayerPed_SetWantedLevelNoDrop(FindPlayerPed(), 1);
								}
							} else if (p->m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER) {
								Ped_SetObjectiveEntity(ped, OBJECTIVE_ENTER_CAR_AS_DRIVER, p->m_pMyVehicle);
							}
						} else {
							p->m_pMyVehicle = nil;
							Ped_ClearObjective(ped);
							Ped_SetWanderPath(ped, General_GetRandomNumber() & 7);
						}
					} else {
						if (p->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT && p->m_objective != OBJECTIVE_HASSLE_CHAR && p->CharCreatedBy == RANDOM_CHAR) {
							for (int i = 0; i < p->m_numNearPeds; i++) {
								if (CopAIConsiderNearPed(ped, p->m_nearPeds[i]))
									return;
							}
						}
					}
				}
			}
		} else {
			if (cop->m_bIsInPursuit && p->m_nPedState != PED_AIM_GUN)
				CopPed_ClearPursuit(ped);

			cop->m_bIsDisabledCop = false;
			p->bKindaStayInSamePlace = false;
			p->bNotAllowedToDuck = false;
			p->bCrouchWhenShooting = false;
			p->bDuckAndCover = false;
			if (p->bIsDucking)
				Ped_ClearDuck(ped);
			if (p->m_pMyVehicle)
				Ped_SetObjectiveEntity(ped, OBJECTIVE_ENTER_CAR_AS_DRIVER, p->m_pMyVehicle);
		}
	}
}

// The cop's remarks about the number of cops around the player
static void
CopTalkAboutPursuit(CPed *ped, CPlayerPed *player)
{
	CPedData *pl = PED(player);
	if (PLAYER(player)->m_pWanted->m_CurrentCops == 1) {
		Ped_Say((CEntity*)ped, SOUND_PED_COP_ALONE);
	} else {
		int numCopsNear = 0;
		for (int i = 0; i < pl->m_numNearPeds; ++i) {
			CPed *nearPed = pl->m_nearPeds[i];
			if (PED(nearPed)->m_nPedType == PEDTYPE_COP && PED(nearPed)->m_nPedState != PED_DEAD)
				++numCopsNear;
		}
		if (numCopsNear <= 3) {
			Ped_Say((CEntity*)ped, SOUND_PED_COP_LITTLECOPSAROUND);
			if (!pl->bInVehicle) {
				if (DistSqr(player, ped) < 20.0f*20.0f) {
					Ped_Say((CEntity*)player, SOUND_PED_PLAYER_FARFROMCOPS);
					if (pl->m_nPedState != PED_ATTACK && pl->m_nPedState != PED_AIM_GUN) {
						Ped_SetLookFlagEntity((CPed*)player, (CEntity*)ped, false, false);
						Ped_SetLookTimer((CPed*)player, 1000);
					}
				}
			}
		} else if ((General_GetRandomNumber() % 16) == 1) {
			Ped_Say((CEntity*)ped, SOUND_PED_COP_MANYCOPSAROUND);
		}
	}
}

void
CopPed_ProcessControl(CPed *ped)
{
	CPedData *p = PED(ped);
	CCopPedData *cop = COP(ped);
	if (cop->m_nCopType == COP_HELI_SWAT)
		CopPed_ProcessHeliSwat(ped);

	Ped_ProcessControlBase(ped);

	if (cop->m_bThrowsSpikeTrap) {
		if (Game_currArea != AREA_MALL)
			CopPed_ProcessStingerCop(ped);
		return;
	}

	if (cop->m_pStinger && cop->m_pStinger->bIsDeployed && cop->m_pStinger->m_nSpikeState == STINGERSTATE_DEPLOYED && Game_currArea != AREA_MALL)
		Stinger_Process(cop->m_pStinger);

	if (ENT(ped)->bWasPostponed)
		return;

	if (p->m_nPedState == PED_DEAD) {
		CopPed_ClearPursuit(ped);
		p->m_objective = OBJECTIVE_NONE;
		return;
	}
	if (p->m_nPedState == PED_DIE)
		return;

	if (p->m_nPedState == PED_ARREST_PLAYER) {
		CopPed_ArrestPlayer(ped);
		return;
	}
	Weapon_Update(GetWeapon(ped), PHYS(ped)->m_audioEntityId, nil);
	if (Sqrt(p->m_moved.x*p->m_moved.x + p->m_moved.y*p->m_moved.y) > 0.0f)
		Ped_Avoid(ped);

	CEntity *playerOrHisVeh = FindPlayerVehicle() ? (CEntity*)FindPlayerVehicle() : (CEntity*)FindPlayerPed();
	CPlayerPed *player = FindPlayerPed();
	CPedData *pl = PED(player);

	cop->m_fDistanceToTarget = Sqrt(DistSqr(playerOrHisVeh, ped));
	if (pl->m_nPedState == PED_ARRESTED || Ped_DyingOrDead((CPed*)player)) {
		if (cop->m_fDistanceToTarget < 5.0f) {
			CopPed_SetArrestPlayer(ped, (CPed*)player);
			return;
		}
		if (Ped_IsPedInControl((CEntity*)ped))
			Ped_SetIdle((CEntity*)ped);
	}

	if (cop->m_bIsInPursuit) {
		if (pl->m_nPedState != PED_ARRESTED && !Ped_DyingOrDead((CPed*)player))
			CopTalkAboutPursuit(ped, player);
	}

	if (Ped_IsPedInControl((CEntity*)ped)) {
		CopPed_CopAI(ped);
	} else if (p->bInVehicle && p->m_pMyVehicle) {
		CVehicleData *v = VEH(p->m_pMyVehicle);
		if (v->pDriver == ped && v->AutoPilot.m_nCarMission == MISSION_NONE &&
			Ped_CanPedDriveOff(ped) && v->VehicleCreatedBy != MISSION_VEHICLE) {

			CarCtrl_JoinCarWithRoadSystem(p->m_pMyVehicle);
			v->AutoPilot.m_nCarMission = MISSION_CRUISE;
			v->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
			v->AutoPilot.m_nCruiseSpeed = 17;
		}
	}
	if (Ped_IsPedInControl((CEntity*)ped) || p->m_nPedState == PED_DRIVING)
		CopPed_ScanForCrimes(ped);

	// They may have used goto to jump here in case of PED_ATTACK.
	if (p->m_nPedState == PED_IDLE || p->m_nPedState == PED_ATTACK) {
		if (p->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT &&
			player && PedLogic_EnteringCar(pl) && cop->m_fDistanceToTarget < 1.3f) {
			CopPed_SetArrestPlayer(ped, (CPed*)player);
		}
	} else {
		if (p->m_nPedState == PED_SEEK_POS) {
			if (pl->m_nPedState == PED_ARRESTED) {
				Ped_SetIdle((CEntity*)ped);
				Ped_SetLookFlagEntity(ped, (CEntity*)player, false, false);
				Ped_SetLookTimer(ped, 1000);
				Ped_RestorePreviousObjective(ped);
			} else {
				if (pl->m_pMyVehicle && VEH(pl->m_pMyVehicle)->m_nNumGettingIn != 0) {
					p->m_distanceToCountSeekDone = 1.3f;
				}

				if (!p->bDuckAndCover && Ped_Seek(ped)) {
					CVehicle *playerVeh = FindPlayerVehicle();

					// Delegate the choice of what to do at the position to the C implementation
					switch (PedLogic_CopSeekPosArrival(playerVeh != nil, player && PedLogic_EnteringCar(pl), MAT(ped)->pz, p->m_vecSeekPos.z,
						playerVeh && Vehicle_CanPedEnterCar(playerVeh) && VEH(playerVeh)->m_nNumGettingIn == 0)) {
					case PED_COPSEEK_ARREST:
						CopPed_SetArrestPlayer(ped, (CPed*)player);
						break;
					case PED_COPSEEK_STILL:
						Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
						break;
					case PED_COPSEEK_CARJACK:
						Ped_SetCarJack(ped, playerVeh);
						break;
					default:
						break;
					}
				}
			}
		} else if (p->m_nPedState == PED_SEEK_ENTITY) {
			if (!p->m_pSeekTarget) {
				Ped_RestorePreviousState(ped);
			} else {
				p->m_vecSeekPos.x = MAT(p->m_pSeekTarget)->px;
				p->m_vecSeekPos.y = MAT(p->m_pSeekTarget)->py;
				p->m_vecSeekPos.z = MAT(p->m_pSeekTarget)->pz;
				if (Ped_Seek(ped)) {
					// Delegate the choice between the arrest and going back to the C implementation
					if (PedLogic_CopSeekEntityArrival(p->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT, cop->m_fDistanceToTarget, player ? (int)pl->m_nPedState : -1) == PED_COPARRIVAL_ARREST)
						CopPed_SetArrestPlayer(ped, (CPed*)player);
					else
						Ped_RestorePreviousState(ped);
				}
			}
		}
	}

	if (p->m_pPointGunAt)
		Ped_Say((CEntity*)ped, SOUND_PED_COP_TARGETING);

	if (cop->m_bStopAndShootDisabledZone) {
		bool dontShoot = false;
		if (Entity_IsOnScreen((CEntity*)ped)) {
			if ((((*Timer_GetFrameCounter()) + ENT(ped)->m_randomSeed) & 0x1F) == 17) {
				CEntity* foundBuilding = nil;
				CColPoint foundCol;
				CVector lookPos = { MAT(ped)->px + 0.0f, MAT(ped)->py + 0.0f, MAT(ped)->pz + 0.7f };
				CVector camPos;
				Camera_GetGameCamPosition(&camPos);
				World_ProcessLineOfSightP(&camPos, &lookPos, &foundCol, &foundBuilding,
					true, false, false, false, false, false, false, false);

				// He's at least 15.0 far, in disabled zone, collided into somewhere (that's why m_bStopAndShootDisabledZone set),
				// and now has building on front of him. He's stupid, we don't need him.
				if (foundBuilding) {
					Entity_FlagToDestroyWhenNextProcessed((CEntity*)ped);
					dontShoot = true;
				}
			}
		} else {
			Entity_FlagToDestroyWhenNextProcessed((CEntity*)ped);
			dontShoot = true;
		}

		if (!dontShoot) {
			p->bStopAndShoot = true;
			p->bKindaStayInSamePlace = true;
			p->bIsPointingGunAt = true;
			Ped_SetAttack(ped, (CEntity*)p->m_pedInObjective);
		}
	}

	if (cop->field_624 >= 2 && p->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT) {
		CVector centre = { MAT(ped)->px + 0.f, MAT(ped)->py + 0.f, MAT(ped)->pz + 0.65f };
		if (World_TestSphereAgainstWorld(centre, 0.35f, (CEntity*)ped, true, false, false, false, false, false)) {
			cop->field_624 = 0;
			cop->m_bStopAndShootDisabledZone = true;
			CopPed_ClearPursuit(ped);
			Ped_SetObjective(ped, OBJECTIVE_NONE);
			Ped_SetWanderPath(ped, General_GetRandomNumberInRangeInt(0,8));
			cop->field_61C = (*Timer_GetTimeInMilliseconds()) + 30000;
		} else {
			cop->field_624 = 0;
			if (Weapon_IsTypeMelee(GetWeapon(ped))) {
				// TODO(Miami): enum
				for (int i = 3; i < 7; i++) {
					if (p->m_weapons[i].m_eWeaponType != WEAPONTYPE_UNARMED) {
						Ped_SetCurrentWeaponSlot(ped, i);
						break;
					}
				}
				Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
				p->bStopAndShoot = true;
			}
		}
	} else if ((*Timer_GetTimeStep()) / 100.f <= PHYS(ped)->m_fDistanceTravelled)
		cop->field_624 = 0;
}

void
CopPed_ProcessHeliSwat(CPed *ped)
{
	CCopPedData *cop = COP(ped);
	CVector bestPos = { MAT(ped)->px, MAT(ped)->py, MAT(ped)->pz };
	Ped_SetPedState((CEntity*)ped, PED_ABSEIL);
	PedPlacement_CFindZ(bestPos.x, bestPos.y, &bestPos.z); // rouz edit (ChatGPT)
	if (MAT(ped)->pz - 2.0f >= bestPos.z && cop->m_pRopeEntity) {
		CPhysicalData *ph = PHYS(ped);
		cop->m_fAbseilPos += 0.003f * (*Timer_GetTimeStep());
		ph->m_vecMoveSpeed.z = -0.03f;
		ph->m_vecTurnSpeed.x = 0.f;
		ph->m_vecTurnSpeed.y = 0.f;
		ph->m_vecTurnSpeed.z = (ENT(ped)->m_randomSeed % 32) * 0.003f - 0.05f;
		Physical_ApplyTurnSpeed(Entity_GetPlaceable((CEntity*)ped), ph, (*Timer_GetTimeStep()));
		MatrixMath_Reorthogonalise(MAT(ped)->f);
		CVector posOnRope;

		// Enter the C rope algorithm with the original owner expressions
		if (Ropes_FindCoorsAlongRopeToVector(cop->m_nRopeID, cop->m_fAbseilPos, &posOnRope)) {
			MAT(ped)->px = posOnRope.x;
			MAT(ped)->py = posOnRope.y;
			MAT(ped)->pz = posOnRope.z;
		} else {
			LandHeliSwat(ped);
		}
		Ped_Say((CEntity*)ped, SOUND_PED_COP_HELIPILOTPHRASE);
	} else {
		LandHeliSwat(ped);
	}
}

void
CopPed_ProcessStingerCop(CPed *ped)
{
	CPedData *p = PED(ped);
	CCopPedData *cop = COP(ped);
	if (cop->m_pStinger->bIsDeployed || FindPlayerVehicle() && (VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_CAR || VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_BIKE)) {
		if (cop->m_pStinger->bIsDeployed) {
			Stinger_Process(cop->m_pStinger);
		} else {
			CVehicle *pv = FindPlayerVehicle();
			float vehDistX = MAT(ped)->px - MAT(pv)->px;
			float vehDistY = MAT(ped)->py - MAT(pv)->py;
			pv = FindPlayerVehicle();
			float dirX = PHYS(pv)->m_vecMoveSpeed.x;
			float dirY = PHYS(pv)->m_vecMoveSpeed.y;
			pv = FindPlayerVehicle();

			// Decide in C whether and where to face before throwing the stinger
			float angle;
			if (CopLogic_ShouldDeployStinger(vehDistX, vehDistY, dirX, dirY, Atan2(-MAT(pv)->fx, MAT(pv)->fy), &angle)) {
				Placeable_SetHeading(Entity_GetPlaceable((CEntity*)ped), angle);
				p->m_fRotationCur = angle;
				p->m_fRotationDest = angle;
				Stinger_Deploy(cop->m_pStinger, (CEntity*)ped);
			}
		}
	} else {
		CopPed_ClearPursuit(ped);
	}
}

CPed *
CopPed_AsPed(CCopPed *cop)
{
	return (CPed*)cop;
}

void
CopPed_SetIsInPursuit(CCopPed *cop, bool inPursuit)
{
	COP(cop)->m_bIsInPursuit = inPursuit;
}

void
CopPed_SetDisabled(CCopPed *cop, bool disabled)
{
	COP(cop)->m_bIsDisabledCop = disabled;
}

CVehicle **
CopPed_GetRoadblockVehPtr(CCopPed *cop)
{
	return &COP(cop)->m_nRoadblockVeh;
}

void
CopPed_SetRope(CCopPed *cop, CEntity *ropeEntity)
{
	COP(cop)->m_pRopeEntity = ropeEntity;
}

void
CopPed_SetRopeID(CCopPed *cop, uintptr_t id)
{
	COP(cop)->m_nRopeID = id;
}

void
CopPed_SetThrowsSpikeTrap(CCopPed *cop, bool throws)
{
	COP(cop)->m_bThrowsSpikeTrap = throws;
}
//- rouz edit (Claude)
