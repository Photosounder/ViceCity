//+ rouz edit (ChatGPT)
// Car AI, converted to C (rouz edit (Claude))
#include "common.h"

#include "CarAI.h"
#include "CarAILogic.h"

#include "Accident.h"
#include "AutoPilot.h"
#include "CarCtrl.h"
#include "General.h"
#include "HandlingMgr.h"
#include "ModelIndices.h"
#include "PlayerPed.h"
#include "Wanted.h"
#include "DMAudio.h"
#include "Fire.h"
#include "Pools.h"
#include "Population.h"
#include "Timer.h"
#include "TrafficLights.h"
#include "Vehicle.h"
#include "World.h"
#include "ZoneCull.h"
//+ rouz edit (Claude)
#include "Ped.h"
#include "PlayerInfo.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "Physical.h"
#include "PhysicalRecords.h"
#include "PopulationCounts.h"
#include "EventsShared.h"
#include "soundlist.h"

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)

// The player's position, as FindPlayerCoors
static CVector
PlayerCoors(void)
{
	CVector v;
	PlayerInfo_GetPlayerCoors(&v);
	return v;
}

// The player's speed, as FindPlayerSpeed
static CVector
PlayerSpeed(void)
{
	CVector v;
	PlayerInfo_GetPlayerSpeed(&v);
	return v;
}

// The wanted state of the player in focus
static CWanted *
PlayerWanted(void)
{
	return PlayerPed_GetWanted(FindPlayerPed());
}

// Distance on the ground between a vehicle and a point
static float
Dist2D(CVehicle *v, float x, float y)
{
	float dx = x - MAT(v)->px, dy = y - MAT(v)->py;
	return Sqrt(dx*dx + dy*dy);
}

// Distance on the ground between a vehicle and the player
static float
Dist2DToPlayer(CVehicle *v)
{
	CVector p = PlayerCoors();
	return Dist2D(v, p.x, p.y);
}

// Distance between a vehicle and the player
static float
Dist3DToPlayer(CVehicle *v)
{
	CVector p = PlayerCoors();
	float dx = p.x - MAT(v)->px, dy = p.y - MAT(v)->py, dz = p.z - MAT(v)->pz;
	return Sqrt(dx*dx + dy*dy + dz*dz);
}

static float
MoveSpeedMag(void *e)
{
	PhysicalVec *s = &PHYS(e)->m_vecMoveSpeed;
	return Sqrt(s->x*s->x + s->y*s->y + s->z*s->z);
}

static float
MoveSpeedMag2D(void *e)
{
	PhysicalVec *s = &PHYS(e)->m_vecMoveSpeed;
	return Sqrt(s->x*s->x + s->y*s->y);
}

static bool
HasCollidedWith(void *e, void *other)
{
	return Physical_GetHasCollidedWith(ENT(e), PHYS(e), (CEntity*)other);
}

static CVector
DestCoors(CVehicle *v)
{
	CVector r = { VEH(v)->AutoPilot.m_vecDestinationCoors.x, VEH(v)->AutoPilot.m_vecDestinationCoors.y, VEH(v)->AutoPilot.m_vecDestinationCoors.z };
	return r;
}
//- rouz edit (Claude)

#define DISTANCE_TO_SWITCH_DISTANCE_GOTO 20.0f

float CarAI_FindSwitchDistanceClose(CVehicle* pVehicle)
{
	return VEH(pVehicle)->AutoPilot.m_nSwitchDistance;
}

float CarAI_FindSwitchDistanceFarNormalVehicle(CVehicle* pVehicle)
{
	return CarAI_FindSwitchDistanceClose(pVehicle) + 5.0f;
}

float CarAI_FindSwitchDistanceFar(CVehicle* pVehicle)
{
	// Delegate to the C implementation
	return CarAILogic_FindSwitchDistanceFar(VEH(pVehicle)->AutoPilot.m_nSwitchDistance, VEH(pVehicle)->bIsLawEnforcer);
}

void CarAI_BackToCruisingIfNoWantedLevel(CVehicle* pVehicle)
{
	if (PlayerWanted()->m_bIgnoredByEveryone || VEH(pVehicle)->bIsLawEnforcer &&
		(Wanted_GetWantedLevel(PlayerWanted()) == 0 || PlayerWanted()->m_bIgnoredByCops || CullZones_NoPolice())) {
		CarCtrl_JoinCarWithRoadSystem(pVehicle);
		VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_CRUISE;
		VEH(pVehicle)->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
		VEH(pVehicle)->m_bSirenOrAlarm = false;
		if (CullZones_NoPolice())
			VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_NONE;
	}
}

void CarAI_UpdateCarAI(CVehicle* pVehicle)
{
	if (VEH(pVehicle)->bIsLawEnforcer){
		if (VEH(pVehicle)->AutoPilot.m_nCarMission == MISSION_BLOCKCAR_FARAWAY ||
			VEH(pVehicle)->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_FARAWAY ||
			VEH(pVehicle)->AutoPilot.m_nCarMission == MISSION_BLOCKPLAYER_CLOSE ||
			VEH(pVehicle)->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_CLOSE)
			VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = CarAI_FindPoliceCarSpeedForWantedLevel(pVehicle);
	}
	switch (ENT(pVehicle)->m_status){
	case STATUS_PLAYER:
	case STATUS_PLAYER_PLAYBACKFROMBUFFER:
	case STATUS_TRAIN_MOVING:
	case STATUS_TRAIN_NOT_MOVING:
	case STATUS_HELI:
	case STATUS_PLANE:
	case STATUS_PLAYER_REMOTE:
	case STATUS_PLAYER_DISABLED:
		break;
	case STATUS_SIMPLE:
	case STATUS_PHYSICS:
		switch (VEH(pVehicle)->AutoPilot.m_nCarMission) {
		case MISSION_RAMPLAYER_FARAWAY:
			if (CarAI_FindSwitchDistanceClose(pVehicle) > Dist2DToPlayer(pVehicle) ||
				VEH(pVehicle)->AutoPilot.m_bIgnorePathfinding) {
				VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_RAMPLAYER_CLOSE;
				if (Vehicle_UsesSiren(pVehicle))
					VEH(pVehicle)->m_bSirenOrAlarm = true;
			}
			CarAI_BackToCruisingIfNoWantedLevel(pVehicle);
			break;
		case MISSION_RAMPLAYER_CLOSE:
			if (CarAI_FindSwitchDistanceFar(pVehicle) >= Dist2DToPlayer(pVehicle) ||
				VEH(pVehicle)->AutoPilot.m_bIgnorePathfinding) {
				if (FindPlayerVehicle()) {
					if (HasCollidedWith(pVehicle, FindPlayerVehicle())) {
						if (VEH(pVehicle)->AutoPilot.m_nTempAction != TEMPACT_TURNLEFT && VEH(pVehicle)->AutoPilot.m_nTempAction != TEMPACT_TURNRIGHT) {
							if (MoveSpeedMag(FindPlayerVehicle()) < 0.05f) {
								VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_REVERSE;
								VEH(pVehicle)->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + 800;
							}
							else {
								VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_REVERSE;
								VEH(pVehicle)->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + 50;
							}
						}
					}
				}
				if (FindPlayerVehicle() && MoveSpeedMag(FindPlayerVehicle()) < 0.05f)
#ifdef FIX_BUGS
					VEH(pVehicle)->m_nTimeBlocked += Timer_GetTimeStepInMilliseconds();
#else
					VEH(pVehicle)->m_nTimeBlocked += 1000.0f / 60.0f * (*Timer_GetTimeStep());
#endif
				else
					VEH(pVehicle)->m_nTimeBlocked = 0;
				if (!FindPlayerVehicle() || Vehicle_IsUpsideDown(FindPlayerVehicle()) ||
					MoveSpeedMag(FindPlayerVehicle()) < 0.05f && VEH(pVehicle)->m_nTimeBlocked > TIME_COPS_WAIT_TO_EXIT_AFTER_STOPPING) {
					if (VEH(pVehicle)->bIsLawEnforcer &&
						(ENT(pVehicle)->m_modelIndex != MI_RHINO || ENT(pVehicle)->m_randomSeed > 10000) &&
						Dist2DToPlayer(pVehicle) < 10.0f) {
						CarAI_TellOccupantsToLeaveCar(pVehicle);
						VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = 0;
						VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_NONE;
						if (Wanted_GetWantedLevel(PlayerWanted()) <= 1)
							VEH(pVehicle)->m_bSirenOrAlarm = false;
					}
				}
			}
			else if (!CarCtrl_JoinCarWithRoadSystemGotoCoors(pVehicle, PlayerCoors(), true)){
				VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_RAMPLAYER_FARAWAY;
				VEH(pVehicle)->m_bSirenOrAlarm = false;
				VEH(pVehicle)->m_nCarHornTimer = 0;
			}
			if (VEH(pVehicle)->bIsLawEnforcer)
				CarAI_MellowOutChaseSpeed(pVehicle);
			CarAI_BackToCruisingIfNoWantedLevel(pVehicle);
			break;
		case MISSION_BLOCKPLAYER_FARAWAY:
			if (CarAI_FindSwitchDistanceClose(pVehicle) > Dist2DToPlayer(pVehicle) ||
				VEH(pVehicle)->AutoPilot.m_bIgnorePathfinding) {
				VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_BLOCKPLAYER_CLOSE;
				if (Vehicle_UsesSiren(pVehicle))
					VEH(pVehicle)->m_bSirenOrAlarm = true;
			}
			CarAI_BackToCruisingIfNoWantedLevel(pVehicle);
			break;
		case MISSION_BLOCKPLAYER_CLOSE:
			if (CarAI_FindSwitchDistanceFar(pVehicle) >= Dist2DToPlayer(pVehicle) ||
				VEH(pVehicle)->AutoPilot.m_bIgnorePathfinding) {
				if (FindPlayerVehicle() && MoveSpeedMag(FindPlayerVehicle()) < 0.04f)
#ifdef FIX_BUGS
					VEH(pVehicle)->m_nTimeBlocked += Timer_GetTimeStepInMilliseconds();
#else
					VEH(pVehicle)->m_nTimeBlocked += 1000.0f / 60.0f * (*Timer_GetTimeStep());
#endif
				else
					VEH(pVehicle)->m_nTimeBlocked = 0;
				if (!FindPlayerVehicle() || Vehicle_IsUpsideDown(FindPlayerVehicle()) ||
					MoveSpeedMag(FindPlayerVehicle()) < 0.04f && VEH(pVehicle)->m_nTimeBlocked > TIME_COPS_WAIT_TO_EXIT_AFTER_STOPPING) {
					if (VEH(pVehicle)->bIsLawEnforcer &&
						(ENT(pVehicle)->m_modelIndex != MI_RHINO || ENT(pVehicle)->m_randomSeed > 10000) &&
						Dist2DToPlayer(pVehicle) < 10.0f) {
						CarAI_TellOccupantsToLeaveCar(pVehicle);
						VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = 0;
						VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_NONE;
						if (Wanted_GetWantedLevel(PlayerWanted()) <= 1)
							VEH(pVehicle)->m_bSirenOrAlarm = false;
					}
				}
			}else if (!CarCtrl_JoinCarWithRoadSystemGotoCoors(pVehicle, PlayerCoors(), true)) {
				VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_BLOCKPLAYER_FARAWAY;
				VEH(pVehicle)->m_bSirenOrAlarm = false;
				VEH(pVehicle)->m_nCarHornTimer = 0;
			}
			if (VEH(pVehicle)->bIsLawEnforcer)
				CarAI_MellowOutChaseSpeed(pVehicle);
			CarAI_BackToCruisingIfNoWantedLevel(pVehicle);
			break;
		case MISSION_GOTOCOORDS:
			if (Dist2D(pVehicle, DestCoors(pVehicle).x, DestCoors(pVehicle).y) < CarAI_FindSwitchDistanceClose(pVehicle) ||
			  VEH(pVehicle)->AutoPilot.m_bIgnorePathfinding)
				VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_STRAIGHT;
			break;
		case MISSION_GOTOCOORDS_STRAIGHT:
		{
			float distance = Dist2D(pVehicle, DestCoors(pVehicle).x, DestCoors(pVehicle).y);
			if ((VEH(pVehicle)->bIsAmbulanceOnDuty || VEH(pVehicle)->bIsFireTruckOnDuty) && distance < 20.0f)
				VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_EMERGENCYVEHICLE_STOP;
			if (distance < 3.0f){
				VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_NONE;
				VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_NONE;
				if (VEH(pVehicle)->bParking) {
					CarAI_TellOccupantsToLeaveCar(pVehicle);
					VEH(pVehicle)->bParking = false;
				}
			}
			else if (distance > CarAI_FindSwitchDistanceFarNormalVehicle(pVehicle) && !VEH(pVehicle)->AutoPilot.m_bIgnorePathfinding && ((*Timer_GetFrameCounter()) & 7) == 0){
				VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_NONE;
				VEH(pVehicle)->AutoPilot.m_nCarMission = (CarCtrl_JoinCarWithRoadSystemGotoCoors(pVehicle, DestCoors(pVehicle), true)) ?
					MISSION_GOTOCOORDS_STRAIGHT : MISSION_GOTOCOORDS;
			}
			break;
		}
		case MISSION_EMERGENCYVEHICLE_STOP:
			if (MoveSpeedMag2D(pVehicle) < 0.01f){
				if (VEH(pVehicle)->bIsAmbulanceOnDuty){
					float distance = 30.0f;
					if (AccidentManager_FindNearestAccident(&gAccidentManager,(EventsVector){ DestCoors(pVehicle).x, DestCoors(pVehicle).y, DestCoors(pVehicle).z },&distance)){
						CarAI_TellOccupantsToLeaveCar(pVehicle);
						VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_STOP_FOREVER;
					}else{
						CarCtrl_JoinCarWithRoadSystem(pVehicle);
						VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_CRUISE;
						VEH(pVehicle)->m_bSirenOrAlarm = false;
						VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = 17;
						if (VEH(pVehicle)->bIsAmbulanceOnDuty){
							VEH(pVehicle)->bIsAmbulanceOnDuty = false;
							--CarCtrl_NumAmbulancesOnDuty;
						}
					}
				}
				if (VEH(pVehicle)->bIsFireTruckOnDuty) {
					float distance = 30.0f;
					if (FireManager_FindNearestFire(&gFireManager,(FireVector){ DestCoors(pVehicle).x, DestCoors(pVehicle).y, DestCoors(pVehicle).z }, &distance)) {
						CarAI_TellOccupantsToLeaveCar(pVehicle);
						VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_STOP_FOREVER;
					}
					else {
						CarCtrl_JoinCarWithRoadSystem(pVehicle);
						VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_CRUISE;
						VEH(pVehicle)->m_bSirenOrAlarm = false;
						VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = 17;
						if (VEH(pVehicle)->bIsFireTruckOnDuty) {
							VEH(pVehicle)->bIsFireTruckOnDuty = false;
							--CarCtrl_NumFiretrucksOnDuty;
						}
					}
				}
			}
			break;
		case MISSION_GOTOCOORDS_ACCURATE:
			if (Dist2D(pVehicle, DestCoors(pVehicle).x, DestCoors(pVehicle).y) < CarAI_FindSwitchDistanceClose(pVehicle) ||
				VEH(pVehicle)->AutoPilot.m_bIgnorePathfinding)
				VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_GOTO_COORDS_STRAIGHT_ACCURATE;
			break;
		case MISSION_GOTO_COORDS_STRAIGHT_ACCURATE:
		{
			float distance = Dist2D(pVehicle, DestCoors(pVehicle).x, DestCoors(pVehicle).y);
			if (distance < 1.0f) {
				VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_NONE;
				VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_NONE;
				if (VEH(pVehicle)->bParking) {
					CarAI_TellOccupantsToLeaveCar(pVehicle);
					VEH(pVehicle)->bParking = false;
				}
			}
			else if (distance > CarAI_FindSwitchDistanceFarNormalVehicle(pVehicle) && !VEH(pVehicle)->AutoPilot.m_bIgnorePathfinding && ((*Timer_GetFrameCounter()) & 7) == 0) {
				VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_NONE;
				VEH(pVehicle)->AutoPilot.m_nCarMission = (CarCtrl_JoinCarWithRoadSystemGotoCoors(pVehicle, DestCoors(pVehicle), true)) ?
					MISSION_GOTO_COORDS_STRAIGHT_ACCURATE : MISSION_GOTOCOORDS_ACCURATE;
			}
			break;
		}
		case MISSION_RAMCAR_FARAWAY:
			if (VEH(pVehicle)->AutoPilot.m_pTargetCar){
				if (Dist2D(pVehicle, MAT(VEH(pVehicle)->AutoPilot.m_pTargetCar)->px, MAT(VEH(pVehicle)->AutoPilot.m_pTargetCar)->py) < CarAI_FindSwitchDistanceClose(pVehicle) ||
				  VEH(pVehicle)->AutoPilot.m_bIgnorePathfinding)
					VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_RAMCAR_CLOSE;
			}else{
				VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_NONE;
			}
			break;
		case MISSION_RAMCAR_CLOSE:
			if (VEH(pVehicle)->AutoPilot.m_pTargetCar){
#ifdef FIX_BUGS // btw fixed in SA
				if (FindPlayerVehicle() == VEH(pVehicle)->AutoPilot.m_pTargetCar)
#endif
					CarAI_BackToCruisingIfNoWantedLevel(pVehicle);
				if (Dist2D(pVehicle, MAT(VEH(pVehicle)->AutoPilot.m_pTargetCar)->px, MAT(VEH(pVehicle)->AutoPilot.m_pTargetCar)->py) <= CarAI_FindSwitchDistanceFar(pVehicle) ||
				  VEH(pVehicle)->AutoPilot.m_bIgnorePathfinding){
					if (HasCollidedWith(pVehicle, VEH(pVehicle)->AutoPilot.m_pTargetCar)){
						if (MoveSpeedMag(pVehicle) < 0.04f){
							VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_REVERSE;
							VEH(pVehicle)->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + 800;
						}
					}
				}else{
					VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_RAMCAR_FARAWAY;
					CarCtrl_JoinCarWithRoadSystem(pVehicle);
				}
			}else{
				VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_NONE;
			}
			break;
		case MISSION_BLOCKCAR_FARAWAY:
			if (VEH(pVehicle)->AutoPilot.m_pTargetCar){
				if (Dist2D(pVehicle, MAT(VEH(pVehicle)->AutoPilot.m_pTargetCar)->px, MAT(VEH(pVehicle)->AutoPilot.m_pTargetCar)->py) < CarAI_FindSwitchDistanceClose(pVehicle) ||
				  VEH(pVehicle)->AutoPilot.m_bIgnorePathfinding){
					VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_BLOCKCAR_CLOSE;
					if (Vehicle_UsesSiren(pVehicle))
						VEH(pVehicle)->m_bSirenOrAlarm = true;
				}
			}else{
				VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_NONE;
			}
			break;
		case MISSION_BLOCKCAR_CLOSE:
			if (VEH(pVehicle)->AutoPilot.m_pTargetCar){
				if (Dist2D(pVehicle, MAT(VEH(pVehicle)->AutoPilot.m_pTargetCar)->px, MAT(VEH(pVehicle)->AutoPilot.m_pTargetCar)->py) > CarAI_FindSwitchDistanceFar(pVehicle) &&
				  !VEH(pVehicle)->AutoPilot.m_bIgnorePathfinding){
					VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_BLOCKCAR_FARAWAY;
					VEH(pVehicle)->m_bSirenOrAlarm = false;
					VEH(pVehicle)->m_nCarHornTimer = 0;
					CarCtrl_JoinCarWithRoadSystem(pVehicle);
				}
			}else{
				VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_NONE;
			}
			break;
		case MISSION_ATTACKPLAYER:
			if (VEH(pVehicle)->bIsLawEnforcer)
				CarAI_MellowOutChaseSpeedBoat(pVehicle);
			CarAI_BackToCruisingIfNoWantedLevel(pVehicle);
			break;
		case MISSION_SLOWLY_DRIVE_TOWARDS_PLAYER_1:
			if (Dist2D(pVehicle, DestCoors(pVehicle).x, DestCoors(pVehicle).y) < 1.5f)
				VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_SLOWLY_DRIVE_TOWARDS_PLAYER_2;
			CarAI_BackToCruisingIfNoWantedLevel(pVehicle);
			break;
		case MISSION_SLOWLY_DRIVE_TOWARDS_PLAYER_2:
		{
			float distance = Dist2DToPlayer(pVehicle);
			if (distance < 13.0f) {
				CarAI_TellOccupantsToLeaveCar(pVehicle);
				VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = 0;
				VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_STOP_FOREVER;
			}
			if (distance > 70.0f || PlayerWanted()->m_bIgnoredByEveryone ||
				(Wanted_GetWantedLevel(PlayerWanted()) == 0 || PlayerWanted()->m_bIgnoredByCops || CullZones_NoPolice())) {
				CarAI_TellOccupantsToLeaveCar(pVehicle);
				VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = 0;
				VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_STOP_FOREVER;
			}
			break;
		}
		case MISSION_BLOCKPLAYER_FORWARDANDBACK:
		{
			CVector player = PlayerCoors();
			CVector playerSpeed = PlayerSpeed();
			float diffX = player.x - MAT(pVehicle)->px, diffY = player.y - MAT(pVehicle)->py;
			float distance = General_MaxFloat(0.001f, Sqrt(diffX*diffX + diffY*diffY));
			if (!FindPlayerVehicle() || (diffX / distance)*playerSpeed.x + (diffY / distance)*playerSpeed.y > 0.05f)
				VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_BLOCKPLAYER_CLOSE;
			CarAI_BackToCruisingIfNoWantedLevel(pVehicle);
			break;
		}
		default:
			if (VEH(pVehicle)->bIsLawEnforcer && Wanted_GetWantedLevel(PlayerWanted()) > 0 && !CullZones_NoPolice()){
				if (ABS(PlayerCoors().x - MAT(pVehicle)->px) > 10.0f ||
				  ABS(PlayerCoors().y - MAT(pVehicle)->py) > 10.0f){
					VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = CarAI_FindPoliceCarSpeedForWantedLevel(pVehicle);
					ENT(pVehicle)->m_status = STATUS_PHYSICS;
					VEH(pVehicle)->AutoPilot.m_nCarMission = 
						Vehicle_GetAppearanceOf(pVehicle) == VEHICLE_APPEARANCE_BOAT ? CarAI_FindPoliceBoatMissionForWantedLevel() : CarAI_FindPoliceCarMissionForWantedLevel();
					VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_NONE;
					VEH(pVehicle)->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
				}else if (VEH(pVehicle)->AutoPilot.m_nCarMission == MISSION_CRUISE){
					ENT(pVehicle)->m_status = STATUS_PHYSICS;
					CarAI_TellOccupantsToLeaveCar(pVehicle);
					VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = 0;
					VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_NONE;
					if (Wanted_GetWantedLevel(PlayerWanted()) <= 1)
						VEH(pVehicle)->m_bSirenOrAlarm = false;
				}
			}
			break;
		}
		break;
	case STATUS_ABANDONED:
	case STATUS_WRECKED:
		VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_NONE;
		VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = 0;
		break;
	}
	if (VEH(pVehicle)->bIsLawEnforcer && Wanted_GetWantedLevel(PlayerWanted()) >= 1 && CullZones_PoliceAbandonCars()) {
		CarAI_TellOccupantsToLeaveCar(pVehicle);
		VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = 0;
		VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_NONE;
	}
	float flatSpeed = PHYS(pVehicle)->m_vecMoveSpeed.x*PHYS(pVehicle)->m_vecMoveSpeed.x + PHYS(pVehicle)->m_vecMoveSpeed.y*PHYS(pVehicle)->m_vecMoveSpeed.y;
	if (flatSpeed > SQR(0.018f)){
		VEH(pVehicle)->AutoPilot.m_nTimeToStartMission = (*Timer_GetTimeInMilliseconds());
		VEH(pVehicle)->AutoPilot.m_nAntiReverseTimer = (*Timer_GetTimeInMilliseconds());
	}
	if (ENT(pVehicle)->m_status == STATUS_PHYSICS && VEH(pVehicle)->AutoPilot.m_nTempAction == TEMPACT_NONE){
		if (VEH(pVehicle)->AutoPilot.m_nCarMission != MISSION_NONE){
			if (VEH(pVehicle)->AutoPilot.m_nCarMission != MISSION_STOP_FOREVER &&
				VEH(pVehicle)->AutoPilot.m_nCarMission != MISSION_BLOCKPLAYER_HANDBRAKESTOP &&
			  VEH(pVehicle)->AutoPilot.m_nCruiseSpeed != 0 &&
			  (VEH(pVehicle)->VehicleCreatedBy != RANDOM_VEHICLE || VEH(pVehicle)->AutoPilot.m_nCarMission != MISSION_CRUISE)){
				if (VEH(pVehicle)->AutoPilot.m_nDrivingStyle != DRIVINGSTYLE_STOP_FOR_CARS
					&& VEH(pVehicle)->AutoPilot.m_nDrivingStyle != DRIVINGSTYLE_STOP_FOR_CARS_IGNORE_LIGHTS ||
					VEH(pVehicle)->VehicleCreatedBy == MISSION_VEHICLE
					) {
					if ((*Timer_GetTimeInMilliseconds()) - PHYS(pVehicle)->m_nLastTimeCollided > 500)
						VEH(pVehicle)->AutoPilot.m_nAntiReverseTimer = (*Timer_GetTimeInMilliseconds());
					if (flatSpeed < SQR(0.018f) && (*Timer_GetTimeInMilliseconds()) - VEH(pVehicle)->AutoPilot.m_nAntiReverseTimer > 2000){
						VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_REVERSE;
						if (VEH(pVehicle)->AutoPilot.m_nCarMission != MISSION_NONE &&
						  VEH(pVehicle)->AutoPilot.m_nCarMission != MISSION_CRUISE || VEH(pVehicle)->VehicleCreatedBy == MISSION_VEHICLE)
							VEH(pVehicle)->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + 1500;
						else
							VEH(pVehicle)->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + 750;
						VEH(pVehicle)->AutoPilot.m_nAntiReverseTimer = (*Timer_GetTimeInMilliseconds());
						if (VEH(pVehicle)->VehicleCreatedBy == RANDOM_VEHICLE)
							VEH(pVehicle)->AutoPilot.m_nDrivingStyle = General_MaxInt(DRIVINGSTYLE_AVOID_CARS, VEH(pVehicle)->AutoPilot.m_nDrivingStyle);
						Vehicle_PlayCarHorn(pVehicle);
					}
				}
			}
		}
	}
	if ((ENT(pVehicle)->m_randomSeed & 7) == 0){
		if ((*Timer_GetTimeInMilliseconds()) - VEH(pVehicle)->AutoPilot.m_nTimeToStartMission > 30000 &&
		  Timer_GetPreviousTimeInMilliseconds() - VEH(pVehicle)->AutoPilot.m_nTimeToStartMission <= 30000 &&
		  VEH(pVehicle)->AutoPilot.m_nCarMission == MISSION_CRUISE &&
		  !TrafficLights_ShouldCarStopForBridge(pVehicle)){
			ENT(pVehicle)->m_status = STATUS_PHYSICS;
			CarCtrl_SwitchVehicleToRealPhysics(pVehicle);
			VEH(pVehicle)->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
			VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_REVERSE;
			VEH(pVehicle)->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + 400;
		}
	}
	if (VEH(pVehicle)->bIsLawEnforcer) {
		if (VEH(pVehicle)->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_FARAWAY ||
			VEH(pVehicle)->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_CLOSE) {
			if (FindPlayerVehicle() && Vehicle_GetAppearanceOf(FindPlayerVehicle()) == VEHICLE_APPEARANCE_BIKE)
				VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_BLOCKPLAYER_FARAWAY;
		}
	}
	if (MAT(pVehicle)->uz < -0.7f){ // rouz edit (ChatGPT)
		VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_WAIT;
		VEH(pVehicle)->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + 1000;
	}
	if (VEH(pVehicle)->AutoPilot.m_nTempAction == TEMPACT_NONE){
		switch (VEH(pVehicle)->AutoPilot.m_nCarMission){
		case MISSION_RAMPLAYER_FARAWAY:
		case MISSION_RAMPLAYER_CLOSE:
		case MISSION_BLOCKPLAYER_FARAWAY:
		case MISSION_BLOCKPLAYER_CLOSE:
			if (FindPlayerVehicle() && Sqrt(PlayerSpeed().x*PlayerSpeed().x + PlayerSpeed().y*PlayerSpeed().y + PlayerSpeed().z*PlayerSpeed().z) > MoveSpeedMag(pVehicle)){
				if (Sqrt(PlayerSpeed().x*PlayerSpeed().x + PlayerSpeed().y*PlayerSpeed().y + PlayerSpeed().z*PlayerSpeed().z) > 0.1f){
					if (MAT(FindPlayerVehicle())->fx*MAT(pVehicle)->fx + MAT(FindPlayerVehicle())->fy*MAT(pVehicle)->fy > 0.0f){
						CVector player = PlayerCoors();
						CVector playerSpeed = PlayerSpeed();
						float distX = MAT(pVehicle)->px - player.x, distY = MAT(pVehicle)->py - player.y;
						float speedX = playerSpeed.x, speedY = playerSpeed.y;
						if (0.5f * Sqrt(distX*distX + distY*distY) * Sqrt(speedX*speedX + speedY*speedY) < distX*speedX + distY*speedY){
							if (Dist3DToPlayer(pVehicle) > 12.0f){
								VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_WAIT;
								VEH(pVehicle)->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + 500;
							}
						}
					}
				}
			}
			break;
		default: break;
		}
	}
	if (VEH(pVehicle)->pDriver && PED(VEH(pVehicle)->pDriver)->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS){
		if (Dist3DToPlayer(pVehicle) < 15.0f){
			if (!FindPlayerVehicle() || HasCollidedWith(pVehicle, FindPlayerVehicle())){
				VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_WAIT;
				VEH(pVehicle)->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + 3000;
			}
		}
	}
	if (VEH(pVehicle)->m_bSirenOrAlarm){
		if ((uint8)(ENT(pVehicle)->m_randomSeed ^ General_GetRandomNumber()) == 0xAD)
			VEH(pVehicle)->m_nCarHornTimer = 45;
	}
	float target = 1.0f;
	if (VEH(pVehicle)->AutoPilot.m_nCarMission == MISSION_CRUISE)
		target = CarCtrl_FindSpeedMultiplierWithSpeedFromNodes(VEH(pVehicle)->AutoPilot.m_nCruiseSpeedMultiplierType);
	float change = (*Timer_GetTimeStep()) * 0.01f;
	if (General_AbsDiffBelow(VEH(pVehicle)->AutoPilot.m_fCruiseSpeedMultiplier, target, change))
		VEH(pVehicle)->AutoPilot.m_fCruiseSpeedMultiplier = target;
	else if (VEH(pVehicle)->AutoPilot.m_fCruiseSpeedMultiplier > target)
		VEH(pVehicle)->AutoPilot.m_fCruiseSpeedMultiplier -= change;
	else
		VEH(pVehicle)->AutoPilot.m_fCruiseSpeedMultiplier += change;

	if (VEH(pVehicle)->bIsLawEnforcer && Wanted_GetWantedLevel(PlayerWanted()) > 0) {
		if (!FindPlayerVehicle() ||
			Vehicle_GetAppearanceOf(FindPlayerVehicle()) == VEHICLE_APPEARANCE_CAR ||
			Vehicle_GetAppearanceOf(FindPlayerVehicle()) == VEHICLE_APPEARANCE_BIKE) {
			if (Vehicle_GetAppearanceOf(pVehicle) == VEHICLE_APPEARANCE_BOAT) {
				VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_WAIT;
				VEH(pVehicle)->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + 1000;
			}
		}
		else if (Vehicle_GetAppearanceOf(FindPlayerVehicle()) == VEHICLE_APPEARANCE_BOAT) {
			if (Vehicle_GetAppearanceOf(pVehicle) == VEHICLE_APPEARANCE_CAR ||
				Vehicle_GetAppearanceOf(pVehicle) == VEHICLE_APPEARANCE_BIKE) {
				VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_WAIT;
				VEH(pVehicle)->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + 1000;
			}
		}
	}
}

void CarAI_CarHasReasonToStop(CVehicle* pVehicle)
{
	VEH(pVehicle)->AutoPilot.m_nAntiReverseTimer = (*Timer_GetTimeInMilliseconds());
}

float CarAI_GetCarToGoToCoors(CVehicle* pVehicle, CVector* pTarget)
{
	if (VEH(pVehicle)->AutoPilot.m_nCarMission != MISSION_GOTOCOORDS && VEH(pVehicle)->AutoPilot.m_nCarMission != MISSION_GOTOCOORDS_STRAIGHT){
		VEH(pVehicle)->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
		VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_NONE;
		VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = 20;
		VEH(pVehicle)->AutoPilot.m_nAntiReverseTimer = (*Timer_GetTimeInMilliseconds());
		ENT(pVehicle)->m_status = STATUS_PHYSICS;
		VEH(pVehicle)->AutoPilot.m_nCarMission = (CarCtrl_JoinCarWithRoadSystemGotoCoors(pVehicle, *pTarget, false)) ?
			MISSION_GOTOCOORDS_STRAIGHT : MISSION_GOTOCOORDS;
	}else if (General_AbsDiffAbove(pTarget->x, VEH(pVehicle)->AutoPilot.m_vecDestinationCoors.x, 2.0f) ||
	  General_AbsDiffAbove(pTarget->y, VEH(pVehicle)->AutoPilot.m_vecDestinationCoors.y, 2.0f)){
		VEH(pVehicle)->AutoPilot.m_vecDestinationCoors.x = pTarget->x;
		VEH(pVehicle)->AutoPilot.m_vecDestinationCoors.y = pTarget->y;
		VEH(pVehicle)->AutoPilot.m_vecDestinationCoors.z = pTarget->z;
	}
	return Dist2D(pVehicle, pTarget->x, pTarget->y);
}

float CarAI_GetCarToParkAtCoors(CVehicle* pVehicle, CVector* pTarget)
{
	CarAI_GetCarToGoToCoors(pVehicle, pTarget);
	VEH(pVehicle)->bParking = true;
	VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = 10;
	return Dist2D(pVehicle, pTarget->x, pTarget->y);
}

void CarAI_AddPoliceCarOccupants(CVehicle* pVehicle)
{
	if (VEH(pVehicle)->bOccupantsHaveBeenGenerated)
		return;
	VEH(pVehicle)->bOccupantsHaveBeenGenerated = true;
	switch (ENT(pVehicle)->m_modelIndex){
	case MI_FBIRANCH:
	case MI_ENFORCER:
		Vehicle_SetUpDriver(pVehicle);
		for (int i = 0; i < 3; i++)
			Vehicle_SetupPassenger(pVehicle, i);
		return;
	case MI_POLICE:
	case MI_RHINO:
	case MI_BARRACKS:
		Vehicle_SetUpDriver(pVehicle);
		if (Wanted_GetWantedLevel(PlayerWanted()) > 1)
			Vehicle_SetupPassenger(pVehicle, 0);
		return;
	case MI_PREDATOR:
		Vehicle_SetUpDriver(pVehicle);
		return;
	case MI_VICECHEE:
	{
		PED(Vehicle_SetUpDriver(pVehicle))->bMiamiViceCop = true;
		PED(Vehicle_SetupPassenger(pVehicle, 0))->bMiamiViceCop = true;
		Population_numMiamiViceCops += 2; // rouz edit (ChatGPT)
		CarCtrl_MiamiViceCycle = (CarCtrl_MiamiViceCycle + 1) % 4;
		CarCtrl_LastTimeMiamiViceGenerated = (*Timer_GetTimeInMilliseconds());
		return;
	}
	default:
		return;
	}
}

void CarAI_AddAmbulanceOccupants(CVehicle* pVehicle)
{
	Vehicle_SetUpDriver(pVehicle);
	Vehicle_SetupPassenger(pVehicle, 1);
}

void CarAI_AddFiretruckOccupants(CVehicle* pVehicle)
{
	Vehicle_SetUpDriver(pVehicle);
	Vehicle_SetupPassenger(pVehicle, 0);
}

void CarAI_TellOccupantsToLeaveCar(CVehicle* pVehicle)
{
	if (VEH(pVehicle)->pDriver){
		Ped_SetObjectiveEntity(VEH(pVehicle)->pDriver, OBJECTIVE_LEAVE_CAR, pVehicle);
		switch (ENT(pVehicle)->m_modelIndex) {
		case MI_FIRETRUCK:
		case MI_FBICAR:
		case MI_ENFORCER:
		case MI_BARRACKS:
		case MI_RHINO:
		case MI_POLICE:
			break;
		case MI_AMBULAN:
			Ped_Say((CEntity*)VEH(pVehicle)->pDriver, SOUND_PED_LEAVE_VEHICLE);
			break;
		}
	}
	int timer = 100;
	for (int i = 0; i < VEH(pVehicle)->m_nNumMaxPassengers; i++){
		if (VEH(pVehicle)->pPassengers[i]) {
			PED(VEH(pVehicle)->pPassengers[i])->m_leaveCarTimer = timer;
			Ped_SetObjectiveEntity(VEH(pVehicle)->pPassengers[i], OBJECTIVE_LEAVE_CAR, pVehicle);
			timer += General_GetRandomNumberInRangeInt(200, 400);
		}
	}
}

void CarAI_TellOccupantsToFleeCar(CVehicle* pVehicle)
{
	if (VEH(pVehicle)->pDriver && !Ped_IsPlayer((CEntity*)VEH(pVehicle)->pDriver)) {
		Ped_SetObjective(VEH(pVehicle)->pDriver, OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
		switch (ENT(pVehicle)->m_modelIndex) {
		case MI_FIRETRUCK:
		case MI_FBIRANCH:
		case MI_ENFORCER:
		case MI_BARRACKS:
		case MI_RHINO:
		case MI_POLICE:
			break;
		case MI_AMBULAN:
			Ped_Say((CEntity*)VEH(pVehicle)->pDriver, SOUND_PED_LEAVE_VEHICLE);
			break;
		}
	}
	int timer = 100;
	for (int i = 0; i < VEH(pVehicle)->m_nNumMaxPassengers; i++) {
		if (VEH(pVehicle)->pPassengers[i]) {
			PED(VEH(pVehicle)->pPassengers[i])->m_leaveCarTimer = timer;
			Ped_SetObjective(VEH(pVehicle)->pPassengers[i], OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
			timer += General_GetRandomNumberInRangeInt(200, 400);
		}
	}
}

void CarAI_TellCarToRamOtherCar(CVehicle* pVehicle, CVehicle* pTarget)
{
	VEH(pVehicle)->AutoPilot.m_pTargetCar = pTarget;
	Entity_RegisterReference((CEntity*)pTarget, (CEntity**)&VEH(pVehicle)->AutoPilot.m_pTargetCar);
	VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_RAMCAR_FARAWAY;
	VEH(pVehicle)->bEngineOn = true;
	VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = General_MaxInt(6, VEH(pVehicle)->AutoPilot.m_nCruiseSpeed);
}

void CarAI_TellCarToBlockOtherCar(CVehicle* pVehicle, CVehicle* pTarget)
{
	VEH(pVehicle)->AutoPilot.m_pTargetCar = pTarget;
	Entity_RegisterReference((CEntity*)pTarget, (CEntity**)&VEH(pVehicle)->AutoPilot.m_pTargetCar);
	VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_BLOCKCAR_FARAWAY;
	VEH(pVehicle)->bEngineOn = true;
	VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = General_MaxInt(6, VEH(pVehicle)->AutoPilot.m_nCruiseSpeed);
}

uint8 CarAI_FindPoliceCarMissionForWantedLevel()
{
	// Delegate to the C implementation
	return CarAILogic_FindPoliceCarMissionForWantedLevel(Wanted_GetWantedLevel(PlayerPed_GetWanted(World_Players[World_PlayerInFocus].m_pPed)), General_GetRandomNumber);
}

uint8 CarAI_FindPoliceBoatMissionForWantedLevel()
{
	// Delegate to the C implementation
	return CarAILogic_FindPoliceBoatMissionForWantedLevel(Wanted_GetWantedLevel(PlayerPed_GetWanted(World_Players[World_PlayerInFocus].m_pPed)));
}

int32 CarAI_FindPoliceCarSpeedForWantedLevel(CVehicle* pVehicle)
{
	// Delegate to the C implementation
	return CarAILogic_FindPoliceCarSpeedForWantedLevel(Wanted_GetWantedLevel(PlayerPed_GetWanted(World_Players[World_PlayerInFocus].m_pPed)), VEH(pVehicle)->pHandling->Transmission.fMaxVelocity, General_GetRandomNumberInRangeInt);
}

void CarAI_MellowOutChaseSpeed(CVehicle* pVehicle)
{
	// Delegate to the C implementation
	VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = CarAILogic_MellowOutChaseSpeed(Wanted_GetWantedLevel(PlayerPed_GetWanted(World_Players[World_PlayerInFocus].m_pPed)), VEH(pVehicle)->AutoPilot.m_nCruiseSpeed,
		Dist3DToPlayer(pVehicle), FindPlayerVehicle() != nil, MoveSpeedMag(FindPlayerPed()));
}

void CarAI_MellowOutChaseSpeedBoat(CVehicle* pVehicle)
{
	// Delegate to the C implementation
	VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = CarAILogic_MellowOutChaseSpeedBoat(Wanted_GetWantedLevel(PlayerPed_GetWanted(World_Players[World_PlayerInFocus].m_pPed)), VEH(pVehicle)->AutoPilot.m_nCruiseSpeed);
}

void CarAI_MakeWayForCarWithSiren(CVehicle *pVehicle)
{
	float flatSpeed = MoveSpeedMag2D(pVehicle);
	if (flatSpeed < 0.1f)
		return;
	PhysicalVec *moveSpeed = &PHYS(pVehicle)->m_vecMoveSpeed;
	float forwardX = moveSpeed->x / flatSpeed, forwardY = moveSpeed->y / flatSpeed;
	float projection = flatSpeed * 45 + 20;
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	int i = CPool_GetSize(Pools_GetVehiclePool());
	//- rouz edit (ChatGPT)
	while (--i >= 0) {
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* vehicle = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
		//- rouz edit (ChatGPT)
		if (!vehicle)
			continue;
		if (!(VEH(vehicle)->m_vehType == VEHICLE_TYPE_CAR) && !(VEH(vehicle)->m_vehType == VEHICLE_TYPE_BIKE))
			continue;
		if (ENT(vehicle)->m_status != STATUS_SIMPLE && ENT(vehicle)->m_status != STATUS_PHYSICS)
			continue;
		if (VEH(vehicle)->VehicleCreatedBy != RANDOM_VEHICLE)
			continue;
		if (VEH(vehicle)->bIsLawEnforcer || VEH(vehicle)->bIsAmbulanceOnDuty || VEH(vehicle)->bIsFireTruckOnDuty)
			continue;
		if (vehicle == pVehicle)
			continue;
		if (VEH(vehicle)->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_AVOID_CARS)
			return;
		if (General_AbsDiffAtLeast(MAT(pVehicle)->pz, MAT(vehicle)->pz, 5.0f))
			continue;
		float distanceX = MAT(vehicle)->px - MAT(pVehicle)->px, distanceY = MAT(vehicle)->py - MAT(pVehicle)->py;
		if (Sqrt(distanceX*distanceX + distanceY*distanceY) >= projection)
			continue;
		if (MoveSpeedMag2D(vehicle) <= 0.05f)
			continue;
		float correlation = (forwardX*distanceX + forwardY*distanceY) / Sqrt(distanceX*distanceX + distanceY*distanceY);
		if (correlation <= 0.0f)
			continue;
		if (correlation > 0.8f && forwardX*MAT(vehicle)->fx + forwardY*MAT(vehicle)->fy > 0.7f){
			if (VEH(vehicle)->AutoPilot.m_nTempAction != TEMPACT_SWERVELEFT && VEH(vehicle)->AutoPilot.m_nTempAction != TEMPACT_SWERVERIGHT){
				VEH(vehicle)->AutoPilot.m_nTempAction = (distanceX * forwardY - distanceY * forwardX > 0.0f) ?
					TEMPACT_SWERVELEFT : TEMPACT_SWERVERIGHT;
				VEH(vehicle)->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + 2000;
			}
			ENT(vehicle)->m_status = STATUS_PHYSICS;
		}else{
			if (PHYS(vehicle)->m_vecMoveSpeed.x*distanceX + PHYS(vehicle)->m_vecMoveSpeed.y*distanceY < 0.0f && VEH(vehicle)->AutoPilot.m_nTempAction != TEMPACT_WAIT){
				VEH(vehicle)->AutoPilot.m_nTempAction = TEMPACT_WAIT;
				VEH(vehicle)->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + 2000;
			}
		}
	}
}

//- rouz edit (ChatGPT)
