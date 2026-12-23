//+ rouz edit (Claude)
// The medic and fireman peds, in C
#include "common.h"

#include "EmergencyPed.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "PedIK.h"
#include "Weapon.h"
#include "AnimManager.h"
#include "DMAudio.h"
#include "ModelIndices.h"
#include "Vehicle.h"
#include "Fire.h"
#include "General.h"
#include "CarCtrl.h"
#include "Accident.h"
#include "PedLogic.h"
#include "Timer.h"

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define EMERG(e) ((CEmergencyPedData*)((CPedStruct*)ENTCHK(e, ENTCHK_EMERG) + 1)) // rouz edit (Claude)

void
EmergencyPed_Init(CPed *ped, uint32 type)
{
	CEmergencyPedData *em = EMERG(ped);
	switch (type){
		case PEDTYPE_EMERGENCY:
			Entity_SetModelIndex((CEntity*)ped, MI_MEDIC);
			em->m_pRevivedPed = nil;
			em->field_1360 = 0;
			break;
		case PEDTYPE_FIREMAN:
			Entity_SetModelIndex((CEntity*)ped, MI_FIREMAN);
			em->m_pRevivedPed = nil;
			break;
		default:
			break;
	}
	em->m_nEmergencyPedState = EMERGENCY_PED_READY;
	em->m_pAttendedAccident = nil;
	em->m_bStartedToCPR = false;
}

// The distance between two entities, in the order of the original CVector operations
static float
EntityDistance(void *a, void *b)
{
	float dx = MAT(a)->px - MAT(b)->px;
	float dy = MAT(a)->py - MAT(b)->py;
	float dz = MAT(a)->pz - MAT(b)->pz;
	return Sqrt(dx*dx + dy*dy + dz*dz);
}

static bool
InRange(CPed *ped, CPed *victim)
{
	CVehicle *veh = PED(ped)->m_pMyVehicle;
	if (!veh)
		return true;

	if (EntityDistance(veh, victim) > 30.0f)
		return false;

	return true;
}

static EventsVector
EntityEventsPos(void *e)
{
	EventsVector v = { MAT(e)->px, MAT(e)->py, MAT(e)->pz };
	return v;
}

// The middle of the head and torso of a ped
static CVector
PatientPos(CPed *patient)
{
	CVector headPos, midPos, ret;
	PedIK_GetComponentPosition(&PED(patient)->m_pedIK, (RwV3d*)&midPos, PED_MID);
	PedIK_GetComponentPosition(&PED(patient)->m_pedIK, (RwV3d*)&headPos, PED_HEAD);
	ret.x = (headPos.x + midPos.x) * 0.5f;
	ret.y = (headPos.y + midPos.y) * 0.5f;
	ret.z = (headPos.z + midPos.z) * 0.5f;
	return ret;
}

// This function was buggy and incomplete in both III and VC, firemen had to be in 5.0m range of fire etc. etc.
// Copied some code from MedicAI to make it work.
static void
FiremanAI(CPed *ped)
{
	CEmergencyPedData *em = EMERG(ped);
	CPedData *p = PED(ped);
	float fireDist = 0.0f;
	CFire *nearestFire = nil;
	bool attendedIsOngoing = false;
	FireVector pos = { MAT(ped)->px, MAT(ped)->py, MAT(ped)->pz };

	// Look up the nearest fire in the states that need it
	switch (em->m_nEmergencyPedState) {
		case EMERGENCY_PED_READY:
		case EMERGENCY_PED_DETERMINE_NEXT_STATE:
			nearestFire = FireManager_FindNearestFire(&gFireManager, pos, &fireDist);
			break;
		case EMERGENCY_PED_STAND_STILL:
			attendedIsOngoing = em->m_pAttendedFire->m_bIsOngoing;
			nearestFire = FireManager_FindNearestFire(&gFireManager, pos, &fireDist);
			break;
		default:
			break;
	}

	// Check whether the nearest fire is within 30m
	bool fireInRange = false;
	if (nearestFire) {
		float dx = nearestFire->m_vecPos.x - MAT(ped)->px;
		float dy = nearestFire->m_vecPos.y - MAT(ped)->py;
		float dz = nearestFire->m_vecPos.z - MAT(ped)->pz;
		fireInRange = Sqrt(dx*dx + dy*dy + dz*dz) < 30.0f;
	}

	// Delegate the decision to the C implementation
	PedFiremanResult step = PedLogic_FiremanDecide(em->m_nEmergencyPedState, nearestFire != nil, nearestFire == em->m_pAttendedFire, fireDist, attendedIsOngoing,
		fireInRange);

	// Run to the nearest fire
	if (step.chaseNearestFire) {
		CVector firePos;
		firePos.x = nearestFire->m_vecPos.x;
		firePos.y = nearestFire->m_vecPos.y;
		firePos.z = nearestFire->m_vecPos.z;
		Ped_SetPedState((CEntity*)ped, PED_NONE);
		Ped_SetSeekPos(ped, &firePos, 1.0f);
		Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);
		p->bIsRunning = true;
		em->m_pAttendedFire = nearestFire;
	}

	// Stand still near the fire
	if (step.standIdle)
		Ped_SetIdle((CEntity*)ped);

	if (step.sayExtinguishing)
		Ped_Say((CEntity*)ped, SOUND_PED_EXTINGUISHING_FIRE);

	// Give up the fire and walk away
	if (step.stop) {
		p->bIsRunning = false;
		Ped_SetPedState((CEntity*)ped, PED_NONE);
		Ped_SetWanderPath(ped, General_GetRandomNumber() & 7);
		em->m_pAttendedFire = nil;
		Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
	}
	em->m_nEmergencyPedState = (EmergencyPedState)step.newState;
}

// Point a ped's look target at the patient and turn towards it
static void
FacePatient(CPed *ped, CPed *patient)
{
	CPedData *p = PED(ped);
	CVector midPos = PatientPos(patient);
	p->m_fRotationDest = General_GetRadianAngleBetweenPoints(
		midPos.x, midPos.y,
		MAT(ped)->px, MAT(ped)->py);
	p->m_fRotationDest = General_LimitAngle(p->m_fRotationDest);
	p->m_pLookTarget = (CEntity*)patient;
	Entity_RegisterReference(p->m_pLookTarget, &p->m_pLookTarget);
	Ped_TurnBody(ped);
}

static void
MedicAI(CPed *ped)
{
	CEmergencyPedData *em = EMERG(ped);
	CPedData *p = PED(ped);
	CVehicle *veh = p->m_pMyVehicle;
	float distToEmergency;
	if (!p->bInVehicle && Ped_IsPedInControl((CEntity*)ped)) {
		Ped_ScanForDelayedResponseThreats(ped);
		if (p->m_threatFlags && (*Timer_GetTimeInMilliseconds()) > p->m_threatCheckTimer) {
			Ped_CheckThreatValidity(ped);
			p->m_threatFlags = 0;
			p->m_threatCheckTimer = 0;
			CEntity *threat = p->m_threatEntity;
			if (threat && Entity_IsPed(ENT(threat)) && Ped_IsPlayer(threat)) {
				CPedData *tp = PED(threat);
				if (Weapon_IsTypeMelee(&tp->m_weapons[tp->m_currentWeapon])) {
					Ped_SetObjectiveEntity(ped, OBJECTIVE_KILL_CHAR_ON_FOOT, threat);
				} else {
					Ped_SetFleeEntity((CEntity*)ped, threat, 6000);
					Ped_Say((CEntity*)ped, SOUND_PED_FLEE_SPRINT);
				}
				return;
			}
		}
	}

	if (p->bInVehicle && veh) {
		CVehicleData *v = VEH(veh);
		if (v->m_vehType == VEHICLE_TYPE_CAR && p->m_objective != OBJECTIVE_LEAVE_CAR) {
			// Read the speed of the vehicle in the order of the original magnitude
			float vx = PHYS(veh)->m_vecMoveSpeed.x, vy = PHYS(veh)->m_vecMoveSpeed.y, vz = PHYS(veh)->m_vecMoveSpeed.z;
			if (AccidentManager_FindNearestAccident(&gAccidentManager, EntityEventsPos(veh), &distToEmergency)
				&& distToEmergency < 25.0f && Sqrt(vx*vx + vy*vy + vz*vz) < 0.01f) {

				v->AutoPilot.m_nCarMission = MISSION_NONE;
				Ped_SetObjectiveEntity(ped, OBJECTIVE_LEAVE_CAR, veh);
				Ped_Say((CEntity*)ped, SOUND_PED_LEAVE_VEHICLE);
			} else if (v->pDriver == ped && p->m_nPedState == PED_DRIVING
				&& v->AutoPilot.m_nCarMission == MISSION_NONE && !(General_GetRandomNumber() & 31)) {

				bool waitUntilMedicEntersCar = false;
				for (int i = 0; i < p->m_numNearPeds; ++i) {
					CPedData *nearPed = PED(p->m_nearPeds[i]);
					if (nearPed->m_nPedType == PEDTYPE_EMERGENCY) {
						if ((nearPed->m_nPedState == PED_SEEK_CAR || nearPed->m_nPedState == PED_ENTER_CAR)
							&& nearPed->m_pMyVehicle == veh) {
							waitUntilMedicEntersCar = true;
							break;
						}
					}
				}
				if (!waitUntilMedicEntersCar) {
					CarCtrl_JoinCarWithRoadSystem(veh);
					v->AutoPilot.m_nCarMission = MISSION_CRUISE;
					v->m_bSirenOrAlarm = false;
					v->AutoPilot.m_nCruiseSpeed = 12;
					v->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_SLOW_DOWN_FOR_CARS;
					if (v->bIsAmbulanceOnDuty) {
						v->bIsAmbulanceOnDuty = false;
						--CarCtrl_NumAmbulancesOnDuty;
					}
				}
			}
		}
	}

	CVector midPos;
	CAccident *nearestAccident;
	// Read the vehicle again, as the original read it live
	veh = p->m_pMyVehicle;
	if (Ped_IsPedInControl((CEntity*)ped)) {
		switch (em->m_nEmergencyPedState) {
			case EMERGENCY_PED_READY:
				nearestAccident = AccidentManager_FindNearestAccident(&gAccidentManager, EntityEventsPos(ped), &distToEmergency);
				em->field_1360 = 0;
				if (nearestAccident) {
					em->m_pRevivedPed = nearestAccident->m_pVictim;
					Entity_RegisterReference((CEntity*)em->m_pRevivedPed, (CEntity**)&em->m_pRevivedPed);
					midPos = PatientPos(em->m_pRevivedPed);
					Ped_SetObjectiveToPos(ped, OBJECTIVE_GOTO_AREA_ON_FOOT, &midPos);
					p->bIsRunning = true;
					em->m_nEmergencyPedState = EMERGENCY_PED_DETERMINE_NEXT_STATE;
					em->m_pAttendedAccident = nearestAccident;
					++em->m_pAttendedAccident->m_nMedicsAttending;
				} else {
					// Delegate the choice of what to do without an accident to the C implementation
					CPed *vehicleDriver = veh ? VEH(veh)->pDriver : nil;
					switch (PedLogic_MedicIdleAction(veh != nil, p->bInVehicle, p->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER, p->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER,
						p->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT, vehicleDriver != nil, vehicleDriver && PED(vehicleDriver)->m_nPedType == PEDTYPE_EMERGENCY,
						veh && VEH(veh)->m_nGettingInFlags, p->m_nPedState == PED_WANDER_PATH)) {
					case PED_MEDICIDLE_KILL_DRIVER:
						Ped_SetObjectiveEntity(ped, OBJECTIVE_KILL_CHAR_ON_FOOT, vehicleDriver);
						break;
					case PED_MEDICIDLE_ENTER_AS_PASSENGER:
						Ped_SetObjectiveEntity(ped, OBJECTIVE_ENTER_CAR_AS_PASSENGER, veh);
						break;
					case PED_MEDICIDLE_ENTER_AS_DRIVER:
						Ped_SetObjectiveEntity(ped, OBJECTIVE_ENTER_CAR_AS_DRIVER, veh);
						break;
					case PED_MEDICIDLE_WANDER:
						Ped_SetWanderPath(ped, General_GetRandomNumber() & 7);
						break;
					default:
						break;
					}
				}
				break;
			case EMERGENCY_PED_DETERMINE_NEXT_STATE:
				nearestAccident = AccidentManager_FindNearestAccident(&gAccidentManager, EntityEventsPos(ped), &distToEmergency);
				if (nearestAccident) {
					if (nearestAccident != em->m_pAttendedAccident || p->m_nPedState != PED_SEEK_POS) {
						em->m_pRevivedPed = nearestAccident->m_pVictim;
						Entity_RegisterReference((CEntity*)em->m_pRevivedPed, (CEntity**)&em->m_pRevivedPed);
						if (!InRange(ped, em->m_pRevivedPed)) {
							em->m_nEmergencyPedState = EMERGENCY_PED_STOP;
							break;
						}
						midPos = PatientPos(em->m_pRevivedPed);
						Ped_SetObjectiveToPos(ped, OBJECTIVE_GOTO_AREA_ON_FOOT, &midPos);
						p->bIsRunning = true;
						--em->m_pAttendedAccident->m_nMedicsAttending;
						++nearestAccident->m_nMedicsAttending;
						em->m_pAttendedAccident = nearestAccident;
					}
				} else {
					em->m_nEmergencyPedState = EMERGENCY_PED_STOP;
					p->bIsRunning = false;
				}
				// Delegate the arrival at the accident to the C implementation
				if (distToEmergency < 5.0f) {
					bool victimOnFire = PED(em->m_pRevivedPed)->m_pFire != nil;
					bool cprInProgress = !victimOnFire && distToEmergency < 4.5f && distToEmergency >= 1.0f && em->m_pAttendedAccident->m_nMedicsPerformingCPR;
					PedMedicArrival arrival = PedLogic_MedicArrival(distToEmergency, victimOnFire, cprInProgress);
					if (arrival.stopRunning)
						p->bIsRunning = false;
					if (arrival.moveState != PEDMOVE_NONE)
						Ped_SetMoveState((CEntity*)ped, arrival.moveState);
					if (arrival.startCPR)
						em->m_nEmergencyPedState = EMERGENCY_PED_START_CPR;
				}
				break;
			case EMERGENCY_PED_START_CPR:
				if (!em->m_pRevivedPed || PED(em->m_pRevivedPed)->m_fHealth > 0.0f || PED(em->m_pRevivedPed)->bFadeOut) {
					em->m_nEmergencyPedState = EMERGENCY_PED_DETERMINE_NEXT_STATE;
				} else {
					PED(em->m_pRevivedPed)->m_bloodyFootprintCountOrDeathTime = (*Timer_GetTimeInMilliseconds());
					Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
					Ped_SetPedState((CEntity*)ped, PED_CPR);
					p->m_nLastPedState = PED_CPR;
					Ped_SetLookFlagEntity(ped, (CEntity*)em->m_pRevivedPed, 0, false);
					Ped_SetLookTimer(ped, 500);
					Ped_Say((CEntity*)ped, SOUND_PED_HEALING);
					if (em->m_pAttendedAccident->m_nMedicsPerformingCPR) {
						Ped_SetIdle((CEntity*)ped);
						em->m_nEmergencyPedState = EMERGENCY_PED_STAND_STILL;
					} else {
						em->m_nEmergencyPedState = EMERGENCY_PED_FACE_TO_PATIENT;
						// Use the complete C animation manager at the original call boundary
						p->m_pVehicleAnim = AnimManager_BlendAnimation(ENT(ped)->m_rwObject, ASSOCGRP_MEDIC, ANIM_MEDIC_CPR, 4.0f);
						p->bIsDucking = true;
					}
					Ped_SetLookTimer(ped, 2000);
					++em->m_pAttendedAccident->m_nMedicsPerformingCPR;
					em->m_bStartedToCPR = true;
				}
				break;
			case EMERGENCY_PED_FACE_TO_PATIENT:
				if (!em->m_pRevivedPed || PED(em->m_pRevivedPed)->m_fHealth > 0.0f)
					em->m_nEmergencyPedState = EMERGENCY_PED_DETERMINE_NEXT_STATE;
				else {
					FacePatient(ped, em->m_pRevivedPed);

					// Delegate the turn towards the patient to the C implementation
					float turnedRotation = p->m_fRotationCur;
					if (PedLogic_MedicFacesPatient(p->m_fRotationCur, p->m_fRotationDest, &turnedRotation))
						em->m_nEmergencyPedState = EMERGENCY_PED_PERFORM_CPR;
					else
						p->m_fRotationCur = turnedRotation;
				}
				break;
			case EMERGENCY_PED_PERFORM_CPR:
				if (!em->m_pRevivedPed || PED(em->m_pRevivedPed)->m_fHealth > 0.0f) {
					em->m_nEmergencyPedState = EMERGENCY_PED_DETERMINE_NEXT_STATE;
					break;
				}
				FacePatient(ped, em->m_pRevivedPed);
				if ((*Timer_GetTimeInMilliseconds()) <= p->m_lookTimer) {
					Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
					break;
				}
				em->m_nEmergencyPedState = EMERGENCY_PED_STOP_CPR;
				Ped_SetPedState((CEntity*)ped, PED_NONE);
				Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
				p->m_pVehicleAnim = nil;
				{
					CPed *revived = em->m_pRevivedPed;
					CPedData *rp = PED(revived);
					if (!rp->bBodyPartJustCameOff) {
						rp->m_fHealth = 100.0f;
						Ped_SetPedState((CEntity*)revived, PED_NONE);
						rp->m_nLastPedState = PED_WANDER_PATH;
						Ped_SetGetUp(revived);
						ENT(revived)->bUsesCollision = true;
						Ped_SetMoveState((CEntity*)revived, PEDMOVE_WALK);
						Ped_RestartNonPartialAnims(revived);
						rp->bIsPedDieAnimPlaying = false;
						rp->bKnockedUpIntoAir = false;
						rp->m_pCollidingEntity = nil;
						rp->bKnockedOffBike = false;
						Ped_Say((CEntity*)revived, SOUND_PED_ACCIDENTREACTION1);
					}
				}
				break;
			case EMERGENCY_PED_STOP_CPR:
				em->m_nEmergencyPedState = EMERGENCY_PED_STOP;
				p->bIsDucking = true;
				break;
			case EMERGENCY_PED_STAND_STILL:
				// Delegate the decision to look for accidents again to the C implementation
				{
					bool noPed = !em->m_pRevivedPed;
					bool healthy = !noPed && PED(em->m_pRevivedPed)->m_fHealth > 0.0f;
					bool alive = noPed || healthy;
					bool noVictim = !alive && !em->m_pAttendedAccident->m_pVictim;
					bool noCPR = !alive && !em->m_pAttendedAccident->m_nMedicsPerformingCPR;
					bool unattended = !alive && AccidentManager_UnattendedAccidents(&gAccidentManager);
					if (PedLogic_MedicStandStillResumes(noPed, healthy, noVictim, noCPR, unattended))
						em->m_nEmergencyPedState = EMERGENCY_PED_DETERMINE_NEXT_STATE;
				}
				break;
			case EMERGENCY_PED_STOP:
				em->m_bStartedToCPR = false;
				Ped_SetPedState((CEntity*)ped, PED_NONE);
				if (em->m_pAttendedAccident) {
					em->m_pAttendedAccident->m_pVictim = nil;
					--em->m_pAttendedAccident->m_nMedicsAttending;
					em->m_pAttendedAccident = nil;
				}
				Ped_SetWanderPath(ped, General_GetRandomNumber() & 7);
				em->m_pRevivedPed = nil;
				em->m_nEmergencyPedState = EMERGENCY_PED_READY;
				Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
				break;
			default: break;
		}
	}
}

void
EmergencyPed_ProcessControl(CPed *ped)
{
	CPedData *p = PED(ped);
	Ped_ProcessControlBase(ped);
	if (ENT(ped)->bWasPostponed)
		return;

	if(!Ped_DyingOrDead(ped)) {
		Weapon_Update(&p->m_weapons[p->m_currentWeapon], PHYS(ped)->m_audioEntityId, nil);

		if (Ped_IsPedInControl((CEntity*)ped) && Sqrt(p->m_moved.x*p->m_moved.x + p->m_moved.y*p->m_moved.y) > 0.0f)
			Ped_Avoid(ped);

		switch (p->m_nPedState) {
			case PED_SEEK_POS:
				Ped_Seek(ped);
				break;
			case PED_SEEK_ENTITY:
				if (p->m_pSeekTarget) {
					p->m_vecSeekPos.x = MAT(p->m_pSeekTarget)->px;
					p->m_vecSeekPos.y = MAT(p->m_pSeekTarget)->py;
					p->m_vecSeekPos.z = MAT(p->m_pSeekTarget)->pz;
					Ped_Seek(ped);
				} else {
					Ped_ClearSeek(ped);
				}
				break;
			default:
				break;
		}

		switch (p->m_nPedType) {
			case PEDTYPE_EMERGENCY:
				if (Ped_IsPedInControl((CEntity*)ped) || p->m_nPedState == PED_DRIVING)
					MedicAI(ped);
				break;
			case PEDTYPE_FIREMAN:
				if (Ped_IsPedInControl((CEntity*)ped))
					FiremanAI(ped);
				break;
			default:
				return;
		}
	}
}
//- rouz edit (Claude)
