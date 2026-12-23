//+ rouz edit (Claude)
// The civilian peds, in C
#include "common.h"
#include <float.h>
#include "ModelRegistry.h"

#include "CivilianPed.h"
#include "CivilianLogic.h"
#include "PedLogic.h"
#include "PedAttractorMath.h"
#include "Phones.h"
#include "General.h"
#include "PlayerPed.h"
#include "Wanted.h"
#include "DMAudio.h"
#include "WorldLogic.h"
#include "World.h"
#include "Vehicle.h"
#include "SurfaceTable.h"
#include "Weather.h"
#include "CarCtrl.h"
#include "Timer.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "ObjectLayout.h"
#include "EntityStatus.h"
#include "Weapon.h"
#include "ColPoint.h"
#include "ModelIndices.h"

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define CIV(e) ((CCivilianPedData*)((CPedStruct*)ENTCHK(e, ENTCHK_CIV) + 1)) // rouz edit (Claude)

void
CivilianPed_Init(CPed *ped, int32 pedtype, uint32 mi)
{
	CPedData *p = PED(ped);
	CCivilianPedData *civ = CIV(ped);
	Entity_SetModelIndex((CEntity*)ped, mi);
	for (int i = 0; i < ARRAY_SIZE(p->m_nearPeds); i++) {
		p->m_nearPeds[i] = nil;
	}
	civ->m_bLookForVacantCars = false;
	if (pedtype == PEDTYPE_CRIMINAL)
		civ->m_bLookForVacantCars = true;

	civ->m_nLookForVacantCarsCounter = 0;
	civ->m_bJustStoleACar = false;
	civ->m_bStealCarEvenIfThereIsSomeoneInIt = false;
	for (int i = 0; i < ARRAY_SIZE(civ->m_nStealWishList); i++) {
#ifdef FIX_BUGS
		uint32 randomCarModel = General_GetRandomNumberInRangeInt(MI_LANDSTAL, MI_LAST_VEHICLE);
#else
		uint32 randomCarModel = General_GetRandomNumberInRangeInt(MI_LANDSTAL, MI_LANDSTAL + VEHICLEMODELSIZE);
#endif
		if (ModelRegistry_IsCarModel(randomCarModel) || ModelRegistry_IsBikeModel(randomCarModel))
			civ->m_nStealWishList[i] = randomCarModel;
		else
			civ->m_nStealWishList[i] = MI_CHEETAH;
	}
	civ->m_nAttractorCycleState = 0;
	civ->m_bAttractorUnk = (General_GetRandomNumberInRangeFloat(0.0f, 1.0f) < 1.25f);
}

// The squared 2D distance between two entities, in the order of the original CVector operations
static float
DistSqr2D(void *a, void *b)
{
	float dx = MAT(a)->px - MAT(b)->px;
	float dy = MAT(a)->py - MAT(b)->py;
	return dx*dx + dy*dy;
}

// CPed::SetFindPathAndFlee, fleeing an entity
static void
SetFindPathAndFleeEntity(CPed *ped, CEntity *fleeFrom, int time, bool walk)
{
	Ped_SetFleeEntity((CEntity*)ped, fleeFrom, time);
	PED(ped)->bUsePedNodeSeek = true;
	PED(ped)->m_pNextPathNode = nil;
	if (walk)
		Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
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

static bool
IsUseAttractorObjective(int32 obj)
{
	return obj == OBJECTIVE_GOTO_ATM_ON_FOOT || obj == OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT ||
		obj == OBJECTIVE_GOTO_PIZZA_ON_FOOT || obj == OBJECTIVE_GOTO_SEAT_ON_FOOT ||
		obj == OBJECTIVE_GOTO_SHELTER_ON_FOOT || obj == OBJECTIVE_GOTO_BUS_STOP_ON_FOOT;
}

static CWeaponData *
GetWeapon(CPed *ped)
{
	return &PED(ped)->m_weapons[PED(ped)->m_currentWeapon];
}

static void
CivilianAI(CPed *ped)
{
	CPedData *p = PED(ped);
	if ((*Timer_GetTimeInMilliseconds()) <= p->m_fleeTimer || p->m_objective != OBJECTIVE_NONE && !p->bRespondsToThreats
		|| !Ped_IsPedInControl((CEntity*)ped))  {

		if (p->m_objective == OBJECTIVE_GUARD_SPOT)
			return;

		if (p->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT || p->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS) {
			if (p->m_pedInObjective && Ped_IsPlayer((CEntity*)p->m_pedInObjective))
				return;
		}
		if ((*Timer_GetTimeInMilliseconds()) <= p->m_lookTimer)
			return;

		Ped_ScanForDelayedResponseThreats(ped);
		if (!p->m_threatFlags || (*Timer_GetTimeInMilliseconds()) <= p->m_threatCheckTimer)
			return;
		Ped_CheckThreatValidity(ped);
		uint32 closestThreatFlag = p->m_threatFlags;
		p->m_threatFlags = 0;
		p->m_threatCheckTimer = 0;
		if (closestThreatFlag == PED_FLAG_EXPLOSION) {
			float angleToFace = General_GetRadianAngleBetweenPoints(
				p->m_eventOrThreat.x,  p->m_eventOrThreat.y,
				MAT(ped)->px, MAT(ped)->py);
			Ped_SetLookFlagAngle(ped, angleToFace, true, false);
			Ped_SetLookTimer(ped, 500);

		} else if (closestThreatFlag == PED_FLAG_GUN) {
			Ped_SetLookFlagEntity(ped, p->m_threatEntity, true, false);
			Ped_SetLookTimer(ped, 500);
		}
		return;
	}
	Ped_ScanForDelayedResponseThreats(ped);
	if (!p->m_threatFlags || (*Timer_GetTimeInMilliseconds()) <= p->m_threatCheckTimer)
		return;
	Ped_CheckThreatValidity(ped);
	uint32 closestThreatFlag = p->m_threatFlags;
	p->m_threatFlags = 0;
	p->m_threatCheckTimer = 0;
	if (closestThreatFlag == PED_FLAG_GUN) {
		if (!p->m_threatEntity || !Entity_IsPed(ENT(p->m_threatEntity)))
			return;

		CEntity *threat = p->m_threatEntity;
		CPed *threatPed = (CPed*)threat;
		float threatDistSqr = DistSqr2D(threat, ped);
		if (p->CharCreatedBy == MISSION_CHAR && p->bCrouchWhenScared) {
			Ped_SetDuck(ped, 10000, true);
			Ped_SetLookFlagEntity(ped, threat, false, false);
			Ped_SetLookTimer(ped, 500);
			return;
		}
		if (p->m_pedStats->m_fear <= p->m_pedStats->m_lawfulness) {
			if (p->m_pedStats->m_temper <= p->m_pedStats->m_fear) {
				if (!Ped_IsPlayer((CEntity*)threatPed) || !Ped_RunToReportCrime(ped, CRIME_POSSESSION_GUN)) {
					if (threatDistSqr < sq(30.0f)) {
						p->bMakeFleeScream = true;
						SetFindPathAndFleeEntity(ped, threat, 10000, false);
					} else {
						SetFindPathAndFleePos(ped, MAT(threat)->px, MAT(threat)->py, 5000, true);
					}
				}
			} else if (p->m_objective != OBJECTIVE_NONE || Weapon_IsTypeMelee(GetWeapon(ped))) {
				SetFindPathAndFleeEntity(ped, threat, 5000, false);
				if (threatDistSqr < sq(20.0f)) {
					Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);
					p->bMakeFleeScream = true;
				} else {
					Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
				}
			} else if (Ped_IsPlayer((CEntity*)threatPed) && Ped_IsGangMember(ped) && p->bCanAttackPlayerWithCops) {
				Ped_SetObjectiveEntity(ped, OBJECTIVE_KILL_CHAR_ON_FOOT, threat);

			} else if (Ped_IsPlayer((CEntity*)threatPed) && PlayerPed_GetWanted(FindPlayerPed())->m_CurrentCops != 0)  {
				SetFindPathAndFleeEntity(ped, threat, 5000, false);
				if (threatDistSqr < sq(30.0f)) {
					Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);
				} else {
					Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
				}
			} else {
				Ped_SetObjectiveEntity(ped, OBJECTIVE_KILL_CHAR_ON_FOOT, threat);
			}
		} else {
			if (threatDistSqr < sq(30.0f)) {
				p->bMakeFleeScream = true;
				SetFindPathAndFleeEntity(ped, threat, 10000, false);
				Ped_SetMoveState((CEntity*)ped, PEDMOVE_SPRINT);
			} else {
				p->bMakeFleeScream = false;
				SetFindPathAndFleeEntity(ped, threat, 5000, false);
				Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);
			}
		}
		Ped_SetLookFlagEntity(ped, threat, false, false);
		Ped_SetLookTimer(ped, 500);
	} else if (closestThreatFlag == PED_FLAG_DEADPEDS) {
		CEntity *event = p->m_pEventEntity;
		float eventDistSqr = DistSqr2D(event, ped);
		if (p->CharCreatedBy == MISSION_CHAR && p->bCrouchWhenScared && eventDistSqr < sq(5.0f)) {
			Ped_SetDuck(ped, 10000, true);

		} else if (PED(event)->bIsDrowning || Ped_IsGangMember(ped) && p->m_nPedType == PED(event)->m_nPedType) {
			if (eventDistSqr < sq(5.0f)) {
				SetFindPathAndFleeEntity(ped, event, 2000, false);
				Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);
			}
		} else if (Ped_IsGangMember(ped) || eventDistSqr > sq(5.0f)) {
			bool investigateDeadPed = true;
			CEntity *killerOfDeadPed = PED(event)->m_threatEntity;
			if (killerOfDeadPed && Entity_IsPed(ENT(killerOfDeadPed))) {
				if (DistSqr2D(killerOfDeadPed, event) < sq(10.0f))
					investigateDeadPed = false;
			}

			if (investigateDeadPed)
				Ped_SetInvestigateEvent(ped, EVENT_DEAD_PED, MAT(event)->px, MAT(event)->py, 1.0f, 20000, 0.0f);

		} else {
			SetFindPathAndFleeEntity(ped, event, 5000, false);
			Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);
		}
	} else if (closestThreatFlag == PED_FLAG_EXPLOSION) {
		float eventDistX = p->m_eventOrThreat.x - MAT(ped)->px;
		float eventDistY = p->m_eventOrThreat.y - MAT(ped)->py;
		float eventDistSqr = eventDistX*eventDistX + eventDistY*eventDistY;
		if (p->CharCreatedBy == MISSION_CHAR && p->bCrouchWhenScared && eventDistSqr < sq(20.0f)) {
			Ped_SetDuck(ped, 10000, true);

		} else if (eventDistSqr < sq(20.0f)) {
			p->bMakeFleeScream = true;
			Ped_SetFleePosition((CEntity*)ped, p->m_eventOrThreat.x, p->m_eventOrThreat.y, 2000);
			float angleToFace = General_GetRadianAngleBetweenPoints(
				p->m_eventOrThreat.x, p->m_eventOrThreat.y,
				MAT(ped)->px, MAT(ped)->py);
			Ped_SetLookFlagAngle(ped, angleToFace, true, false);
			Ped_SetLookTimer(ped, 500);
		} else if (eventDistSqr < sq(40.0f)) {
			if (p->bGonnaInvestigateEvent) {
				if (p->CharCreatedBy != MISSION_CHAR && !Ped_IsGangMember(ped))
					Ped_SetInvestigateEvent(ped, EVENT_EXPLOSION, p->m_eventOrThreat.x, p->m_eventOrThreat.y, 6.0f, 30000, 0.0f);

			} else {
				float eventHeading = General_GetRadianAngleBetweenPoints(eventDistX, eventDistY, 0.0f, 0.0f);
				eventHeading = General_LimitRadianAngle(eventHeading);
				if (eventHeading < 0.0f)
					eventHeading = eventHeading + TWOPI;

				Ped_SetWanderPath(ped, eventHeading / 8.0f);
			}
		}
	} else {
		if (p->m_threatEntity && Entity_IsPed(ENT(p->m_threatEntity))) {
			CEntity *threat = p->m_threatEntity;
			CPedData *tp = PED(threat);
			if (p->m_pedStats->m_fear <= 100 - tp->m_pedStats->m_temper && (tp->m_nPedType != PEDTYPE_COP || rouz.peds_attack_cops)) {
				if (Weapon_IsTypeMelee(GetWeapon((CPed*)threat)) || !Weapon_IsTypeMelee(GetWeapon(ped))) {
					if (Ped_IsPlayer(threat) && Ped_IsGangMember(ped) && p->bCanAttackPlayerWithCops) {
						Ped_SetObjectiveEntity(ped, OBJECTIVE_KILL_CHAR_ON_FOOT, threat);

					} else if (Ped_IsPlayer(threat) && PlayerPed_GetWanted(FindPlayerPed())->m_CurrentCops != 0) {
						if (p->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT || p->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS) {
							SetFindPathAndFleeEntity(ped, threat, 10000, false);
						}
					} else {
						Ped_SetObjectiveEntity(ped, OBJECTIVE_KILL_CHAR_ON_FOOT, threat);
					}
				}
			} else {
				SetFindPathAndFleeEntity(ped, threat, 10000, true);
			}
		}
	}
}

static void UseNearbyAttractors(CPed *ped);
static void EnterVacantNearbyCars(CPed *ped);

// The prostitute's service in the player's car
static void
ProcessHooker(CPed *ped)
{
	CPedData *p = PED(ped);
	CPlayerInfo *player = &World_Players[World_PlayerInFocus];
	CVehicle *veh = p->m_pMyVehicle;
	if ((*Timer_GetTimeInMilliseconds()) > player->m_nNextSexFrequencyUpdateTime) {
		CPed *driver = VEH(veh)->pDriver;
		if (p->m_nPedState == PED_DRIVING
			&& driver && Ped_IsPlayer((CEntity*)driver) && PED(driver)->m_nPedState == PED_DRIVING) {
			CColPoint foundCol;
			CEntity* foundEnt;
			CVector vehPos;
			vehPos.x = MAT(veh)->px;
			vehPos.y = MAT(veh)->py;
			vehPos.z = MAT(veh)->pz;

			World_ProcessVerticalLineP(&vehPos, -100.0f,
				&foundCol, &foundEnt, true, false, false, false, false, false, nil);

			float sx = PHYS(veh)->m_vecMoveSpeed.x, sy = PHYS(veh)->m_vecMoveSpeed.y, sz = PHYS(veh)->m_vecMoveSpeed.z;
			if (sx*sx + sy*sy + sz*sz < sq(0.01f)
				&& foundCol.surfaceB != SURFACE_DEFAULT && foundCol.surfaceB != SURFACE_TARMAC && foundCol.surfaceB != SURFACE_PAVEMENT) {

				if (Vehicle_CarHasRoof(veh)) {
					Physical_ApplyTurnForce(Entity_GetPlaceable((CEntity*)veh), PHYS(veh), 0.0f, 0.0f, General_GetRandomNumberInRangeFloat(-0.8f, -1.2f) * PHYS(ped)->m_fMass,
						MAT(ped)->px - MAT(veh)->px, MAT(ped)->py - MAT(veh)->py, 0.0f);

					DMAudio_PlayOneShot(PHYS(veh)->m_audioEntityId, SOUND_CAR_JERK, 0.0f);
					Ped_Say((CEntity*)driver, SOUND_PED_PLAYER_BEFORESEX);
					Ped_Say((CEntity*)ped, SOUND_PED_PLAYER_BEFORESEX);

					int playerSexFrequency = player->m_nSexFrequency;
					if (player->m_nMoney >= 10 && playerSexFrequency > 250) {
							player->m_nNextSexFrequencyUpdateTime = (*Timer_GetTimeInMilliseconds()) + playerSexFrequency;
							// Delegate the new service delay to the C implementation
							player->m_nSexFrequency = PedLogic_SexFrequencyAfterService(playerSexFrequency);

							// Delegate the health gain of the driver to the C implementation
							PED(driver)->m_fHealth = PedLogic_DriverHealthAfterService(World_Players[0].m_nMaxHealth, PED(driver)->m_fHealth);
							if (player->m_nSexFrequency == 250)
								player->m_nNextSexFrequencyUpdateTime = (*Timer_GetTimeInMilliseconds()) + 3000;
					} else {
						p->bWanderPathAfterExitingCar = true;
						player->m_pHooker = nil;
						Ped_ClearLeader(ped);
						Ped_SetObjectiveEntity(ped, OBJECTIVE_LEAVE_CAR, veh);
						Ped_Say((CEntity*)driver, SOUND_PED_PLAYER_AFTERSEX);
					}
				} else {
					p->bWanderPathAfterExitingCar = true;
					player->m_pHooker = nil;
					PED(driver)->m_fHealth = World_Players[0].m_nMaxHealth + 25.0f;
					Ped_ClearLeader(ped);
					Ped_SetObjectiveEntity(ped, OBJECTIVE_LEAVE_CAR, veh);
					Ped_Say((CEntity*)driver, SOUND_PED_PLAYER_AFTERSEX);
				}
			} else {
				player->m_nNextSexFrequencyUpdateTime = (*Timer_GetTimeInMilliseconds()) + 3000;
				int playerSexFrequency = player->m_nSexFrequency;
				if (playerSexFrequency >= 1000 || playerSexFrequency <= 250)
					player->m_nSexFrequency = 1200;
				else
					player->m_nSexFrequency = 250;
			}
		} else {
			p->bWanderPathAfterExitingCar = true;
			player->m_pHooker = nil;
			Ped_ClearLeader(ped);
			Ped_SetObjectiveEntity(ped, OBJECTIVE_LEAVE_CAR, veh);
		}
	}

	if ((*Timer_GetTimeInMilliseconds()) > player->m_nNextSexMoneyUpdateTime) {
		int playerMoney = player->m_nMoney;
		if (playerMoney <= 1) {
			player->m_nSexFrequency = 250;
		} else {
			player->m_nMoney = Max(0, playerMoney - 1);
		}
		player->m_nNextSexMoneyUpdateTime = (*Timer_GetTimeInMilliseconds()) + 1000;
	}
}

void
CivilianPed_ProcessControl(CPed *ped)
{
	CPedData *p = PED(ped);
	if (p->CharCreatedBy == UNK_CHAR)
		return;

	Ped_ProcessControlBase(ped);

	if (ENT(ped)->bWasPostponed)
		return;

	if (Ped_DyingOrDead(ped))
		return;

	Weapon_Update(GetWeapon(ped), PHYS(ped)->m_audioEntityId, nil);
	switch (p->m_nPedState) {
		case PED_WANDER_RANGE:
		case PED_WANDER_PATH:
			if (Entity_IsVisibleImpl((CEntity*)ped))
				Ped_ScanForInterestingStuff(ped);
			break;
		case PED_SEEK_ENTITY:
			if (!p->m_pSeekTarget) {
				Ped_RestorePreviousState(ped);
				break;
			}
			p->m_vecSeekPos.x = MAT(p->m_pSeekTarget)->px;
			p->m_vecSeekPos.y = MAT(p->m_pSeekTarget)->py;
			p->m_vecSeekPos.z = MAT(p->m_pSeekTarget)->pz;

			// fall through
		case PED_SEEK_POS:
			if (Ped_Seek(ped)) {
				if ((p->m_objective == OBJECTIVE_GOTO_AREA_ON_FOOT || p->m_objective == OBJECTIVE_RUN_TO_AREA || p->m_objective == OBJECTIVE_SPRINT_TO_AREA ||
					IsUseAttractorObjective(p->m_objective)) && p->m_pNextPathNode) {
					p->m_pNextPathNode = nil;

				} else if (p->bRunningToPhone) {
					if (gPhoneInfo.m_aPhones[p->m_phoneId].m_nState != PHONE_STATE_FREE) {
						Ped_RestorePreviousState(ped);
						p->m_phoneId = -1;
					} else {
						gPhoneInfo.m_aPhones[p->m_phoneId].m_nState = PHONE_STATE_REPORTING_CRIME;
						Ped_SetPedState((CEntity*)ped, PED_FACE_PHONE);
					}
				} else if (p->m_objective != OBJECTIVE_KILL_CHAR_ANY_MEANS && p->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT) {
					if (p->m_pedInObjective && p->m_objective == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION) {
						if (Sqrt(p->m_moved.x*p->m_moved.x + p->m_moved.y*p->m_moved.y) == 0.0f) {
							if (PED(p->m_pedInObjective)->m_nMoveState == PEDMOVE_STILL)
								p->m_fRotationDest = PED(p->m_pedInObjective)->m_fRotationCur;
						}
					} else if (p->m_objective == OBJECTIVE_GOTO_CHAR_ON_FOOT
						&& p->m_pedInObjective && PED(p->m_pedInObjective)->m_nMoveState != PEDMOVE_STILL) {
						Ped_SetMoveState((CEntity*)ped, PED(p->m_pedInObjective)->m_nMoveState);
					} else if (p->m_objective == OBJECTIVE_GOTO_AREA_ON_FOOT || p->m_objective == OBJECTIVE_RUN_TO_AREA || p->m_objective == OBJECTIVE_SPRINT_TO_AREA ||
						IsUseAttractorObjective(p->m_objective)) {
						Ped_SetIdle((CEntity*)ped);
					} else {
						Ped_RestorePreviousState(ped);
					}
				}
			}
			break;
		case PED_FACE_PHONE:
			if (Ped_FacePhone(ped))
				Ped_SetPedState((CEntity*)ped, PED_MAKE_CALL);
			break;
		case PED_MAKE_CALL:
			if (Ped_MakePhonecall(ped))
				Ped_SetWanderPath(ped, General_GetRandomNumber() & 7);
			break;
		case PED_MUG:
			Ped_Mug(ped);
			break;
		case PED_SOLICIT:
			Ped_Solicit(ped);
			break;
		case PED_UNKNOWN:
		{
			int pedsInSameState = 0;
			Ped_Idle(ped);
			for (int i = 0; i < p->m_numNearPeds; ++i) {
				CPedData *nearPed = PED(p->m_nearPeds[i]);
				if (nearPed->m_nPedType == p->m_nPedType && nearPed->m_nPedState == PED_UNKNOWN) {
					++pedsInSameState;
				}
			}
			if (pedsInSameState < 5) {
				for (int j = 0; j < p->m_numNearPeds; ++j) {
					CPed *nearPed = p->m_nearPeds[j];
					if (PED(nearPed)->m_nPedType == p->m_nPedType && PED(nearPed)->m_nPedState == PED_WANDER_PATH) {
						Ped_SetPedState((CEntity*)nearPed, PED_UNKNOWN);
					}
				}
			}
			break;
		}
		case PED_DRIVING:
			if (p->m_nPedType != PEDTYPE_PROSTITUTE)
				break;

			if ((void*)World_Players[World_PlayerInFocus].m_pHooker != (void*)ped)
				break;

			ProcessHooker(ped);
			break;
		default:
			break;
	}
	if (Ped_IsPedInControl((CEntity*)ped))
		CivilianAI(ped);

	if (p->CharCreatedBy == RANDOM_CHAR) {
		EnterVacantNearbyCars(ped);
		UseNearbyAttractors(ped);
	}

	if ((*Timer_GetTimeInMilliseconds()) > p->m_timerUnused) {
		p->m_stateUnused = 0;
		p->m_timerUnused = 0;
	}

	if (Sqrt(p->m_moved.x*p->m_moved.x + p->m_moved.y*p->m_moved.y) > 0.0f)
		Ped_Avoid(ped);
}

bool
Ped_RunToReportCrime(CPed *ped, int32 crimeToReport)
{
	CPedData *p = PED(ped);
	// They changed true into false to make this function unusable. So running to phone actually starts but first frame after that cancels it.
	if (p->m_nPedState == PED_SEEK_POS)
		return false;

	CVector pos;
	pos.x = MAT(ped)->px;
	pos.y = MAT(ped)->py;
	pos.z = MAT(ped)->pz;
	int phoneId = PhoneInfo_FindNearestFreePhone(&gPhoneInfo, &pos);

	if (phoneId == -1)
		return false;

	CPhoneData *phone = (CPhoneData*)&gPhoneInfo.m_aPhones[phoneId];
	if (phone->m_nState != PHONE_STATE_FREE)
		return false;

	p->bRunningToPhone = true;
	CVector phonePos;
	phonePos.x = phone->m_vecPos.x;
	phonePos.y = phone->m_vecPos.y;
	phonePos.z = phone->m_vecPos.z;
	Ped_SetSeekPos(ped, &phonePos, 0.3f);
	Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);
	p->m_phoneId = phoneId;
	p->m_crimeToReportOnPhone = crimeToReport;
	return true;
}

static const int32 gFrequencyOfAttractorAttempt = 11;
static const float gDistanceToSeekAttractors = 50.0f;
static const float gMaxDistanceToAttract = 10.0f;

static bool
IsAttractedTo(int8 type)
{
	// Delegate to the C implementation
	return Civilian_IsAttractedTo(type, Weather_Rain);
}

/* Probably this was inlined */
static void
FindNearbyAttractorsSectorList(CPed *ped, CPtrList *list, float *minDistance, C2dEffect **pClosestAttractor, CEntity **pAttractorEntity)
{
	for (CPtrNode* pNode = list->first; pNode != nil; pNode = pNode->next) {
		CEntity* pEntity = (CEntity*)pNode->item;
		if (Entity_IsObject(ENT(pEntity)) && (!Entity_GetIsStatic(ENT(pEntity)) || ((CObjectStruct*)pEntity)->object.bHasBeenDamaged))
			continue;
		void* pModelInfo = ModelRegistry_Get(ENT(pEntity)->m_modelIndex);
		for (int i = 0; i < (*ModelRegistry_EffectCount(pModelInfo)); i++) {
			C2dEffect* pEffect = ((C2dEffect*)ModelRegistry_GetEffect(pModelInfo, i));
			if (pEffect->type != EFFECT_PED_ATTRACTOR)
				continue;
			if (!IsAttractedTo(pEffect->pedattr.type))
				continue;
			// CPedAttractorManager::ComputeEffectPos
			CVector pos;
			float effectPos[3] = { pEffect->pos.x, pEffect->pos.y, pEffect->pos.z };
			PedAttractor_ComputeEffectPos(MAT(pEntity)->f, effectPos, &pos.x);
			float dx = pos.x - MAT(ped)->px, dy = pos.y - MAT(ped)->py, dz = pos.z - MAT(ped)->pz;
			if (dx*dx + dy*dy + dz*dz < *minDistance) {
				if (PedAttractorManager_HasEmptySlot(pEffect) && PedAttractorManager_IsApproachable(pEffect, MAT(pEntity), 0, ped)) {
					*pClosestAttractor = pEffect;
					*pAttractorEntity = pEntity;
					dx = pos.x - MAT(ped)->px; dy = pos.y - MAT(ped)->py; dz = pos.z - MAT(ped)->pz;
					*minDistance = dx*dx + dy*dy + dz*dz;
				}
			}
		}
	}
}

static void
UseNearbyAttractors(CPed *ped)
{
	CPedData *p = PED(ped);
	CCivilianPedData *civ = CIV(ped);
	// Only search every few calls, decided in C
	if (!Civilian_AttractorSearchDue(Weather_Rain, civ->m_bAttractorUnk, Ped_HasAttractor(ped), &civ->m_nAttractorCycleState, gFrequencyOfAttractorAttempt))
		return;
	if (!Ped_IsPedInControl((CEntity*)ped))
		return;
	if (p->m_nPedState == PED_FLEE_ENTITY)
		return;

	float left = MAT(ped)->px - gDistanceToSeekAttractors;
	float right = MAT(ped)->px + gDistanceToSeekAttractors;
	float top = MAT(ped)->py - gDistanceToSeekAttractors;
	float bottom = MAT(ped)->py + gDistanceToSeekAttractors;
	// Delegate the range of sectors to the C implementation
	int xstart, xend, ystart, yend;
	World_ClampSectorRange(World_GetSectorIndexX(left), World_GetSectorIndexX(right), NUMSECTORS_X, &xstart, &xend);
	World_ClampSectorRange(World_GetSectorIndexY(top), World_GetSectorIndexY(bottom), NUMSECTORS_Y, &ystart, &yend);
	assert(xstart <= xend);
	assert(ystart <= yend);

	float minDistance = SQR(gMaxDistanceToAttract);
	C2dEffect* pClosestAttractor = nil;
	CEntity* pAttractorEntity = nil;

	for (int y = ystart; y <= yend; y++) {
		for (int x = xstart; x <= xend; x++) {
			CSector* s = World_GetSector(x, y);
			FindNearbyAttractorsSectorList(ped, &s->m_lists[ENTITYLIST_BUILDINGS], &minDistance, &pClosestAttractor, &pAttractorEntity);
			FindNearbyAttractorsSectorList(ped, &s->m_lists[ENTITYLIST_OBJECTS], &minDistance, &pClosestAttractor, &pAttractorEntity);
		}
	}
	if (pClosestAttractor)
		PedAttractorManager_RegisterPedWithAttractor(ped, pClosestAttractor, MAT(pAttractorEntity));
}

static bool
IsOnStealWishList(CPed *ped, int32 model)
{
	// Delegate to the C implementation
	return Civilian_IsOnStealWishList(CIV(ped)->m_nStealWishList, ARRAY_SIZE(CIV(ped)->m_nStealWishList), model);
}

static void
EnterVacantNearbyCars(CPed *ped)
{
	CPedData *p = PED(ped);
	CCivilianPedData *civ = CIV(ped);
	if (!civ->m_bLookForVacantCars)
		return;

	if (civ->m_bJustStoleACar && p->bInVehicle && p->m_carInObjective == p->m_pMyVehicle) {
		CVehicleData *v = VEH(p->m_pMyVehicle);
		civ->m_bJustStoleACar = false;
		ENT(p->m_pMyVehicle)->m_status = STATUS_PHYSICS;
		v->AutoPilot.m_nCarMission = MISSION_CRUISE;
		v->AutoPilot.m_nCruiseSpeed = 10;
		v->bEngineOn = true;

	} else if (!p->bHasAlreadyStoleACar) {
		if (civ->m_nLookForVacantCarsCounter == 8) {
			civ->m_nLookForVacantCarsCounter = 0;
			if (Ped_IsPedInControl((CEntity*)ped) && p->m_objective == OBJECTIVE_NONE) {

				CVehicle *foundCar = nil;
				float closestDist = FLT_MAX;
				// Delegate the range of sectors to the C implementation
				int32_t minX, minY, maxX, maxY;
				World_SectorRange(MAT(ped)->px - 10.0f, MAT(ped)->py - 10.0f, MAT(ped)->px + 10.0f, MAT(ped)->py + 10.0f, &minX, &minY, &maxX, &maxY);

				for (int curY = minY; curY <= maxY; curY++) {
					for (int curX = minX; curX <= maxX; curX++) {
						CSector* sector = World_GetSector(curX, curY);
						for (CPtrNode* node = sector->m_lists[ENTITYLIST_VEHICLES].first; node; node = node->next) {
							CVehicle* veh = (CVehicle*)node->item;
							if (veh && VEH(veh)->m_vehType == VEHICLE_TYPE_CAR) {
								CVehicleData *v = VEH(veh);

								// Looks like PARKED_VEHICLE condition isn't there in Mobile.
								if (v->VehicleCreatedBy == RANDOM_VEHICLE || v->VehicleCreatedBy == PARKED_VEHICLE) {
									if (IsOnStealWishList(ped, ENT(veh)->m_modelIndex) && !Vehicle_IsLawEnforcementVehicle(veh)
										&& (civ->m_bStealCarEvenIfThereIsSomeoneInIt || !v->pDriver && !v->m_nNumPassengers)
										&& !v->m_nNumGettingIn && !v->m_nGettingInFlags && !v->m_nGettingOutFlags
										&& !v->m_pCarFire && v->m_fHealth > 800.0f
										&& !Vehicle_IsUpsideDown(veh) && !Vehicle_IsOnItsSide(veh) && Vehicle_CanPedEnterCar(veh)) {
										float dx = MAT(ped)->px - MAT(veh)->px, dy = MAT(ped)->py - MAT(veh)->py, dz = MAT(ped)->pz - MAT(veh)->pz;
										float dist = dx*dx + dy*dy + dz*dz;
										if (dist < sq(10.0f) && dist < closestDist && Vehicle_IsClearToDriveAway(veh)) {
											foundCar = veh;
											closestDist = dist;
										}
									}
								}
							}
						}
					}
				}
				if (foundCar) {
					civ->m_bJustStoleACar = true;
					p->bHasAlreadyStoleACar = true;
					CarCtrl_JoinCarWithRoadSystem(foundCar);
					Ped_SetObjectiveEntity(ped, OBJECTIVE_ENTER_CAR_AS_DRIVER, foundCar);
					Ped_SetObjectiveTimer(ped, 10000);
				}
			}
		} else {
			++civ->m_nLookForVacantCarsCounter;
		}
	}
}
//- rouz edit (Claude)
