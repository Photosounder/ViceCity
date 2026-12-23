//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#include "common.h"
#include "ModelRegistry.h" // rouz edit (ChatGPT)
#include "StoredCollPoly_native.h"

#include "CarCtrl.h"

#include "Accident.h"
#include "Automobile.h"
#include "Bike.h"
#include "Camera.h"
#include "CarAI.h"
#include "CarGen.h"
#include "Cranes.h"
#include "Curves.h"
#include "CutsceneMgr.h"
#include "Gangs.h"
#include "Game.h"
#include "Garages.h"
#include "General.h"
#include "IniFile.h"
#include "ModelIndices.h"
#include "PathFind.h"
#include "Ped.h"
#include "PlayerInfo.h"
#include "PlayerPed.h"
#include "Population.h"
#include "Wanted.h"
#include "Pools.h"
#include "Renderer.h"
#include "RoadBlocks.h"
#include "Timer.h"
#include "TrafficLights.h"
#include "Streaming.h"
#include "VisibilityPlugins.h"
#include "Vehicle.h"
#include "Fire.h"
#include "WaterLevel.h"
#include "World.h"
#include "Zones.h"
#include "Pickups.h"
#include "CarCtrlLogic.h"
//+ rouz edit (Claude)
#include "Ped.h"
#include "PlayerPed.h"
#include "PlayerInfo.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "Physical.h"
#include "AutomobileLayout.h"
#include "VehicleModelInfo.h"
#include "BaseModelInfo.h"
#include "ColModel.h"
#include "VectorMath.h"
#include "Lists.h"
#include "EventsShared.h"
#include "CollisionTests.h"
#include "StoredCollPoly.h"
#include <stdio.h>
#include <assert.h>

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define AUTO(e) (&((CAutomobileStruct*)ENTCHK(e, ENTCHK_AUTO))->automobile) // rouz edit (Claude)
#define MOVESPEED(e) (*(CVector*)&PHYS(e)->m_vecMoveSpeed)
#define TURNSPEED(e) (*(CVector*)&PHYS(e)->m_vecTurnSpeed)
#define VMI(e) ((VehicleModelInfoC*)ModelRegistry_Get(ENT(e)->m_modelIndex))

// Small vector helpers standing in for the CVector and CVector2D operators
static CVector V3(float x, float y, float z) { CVector v = { x, y, z }; return v; }
static CVector2D V2(float x, float y) { CVector2D v = { x, y }; return v; }
static CVector2D V2Of(CVector a) { return V2(a.x, a.y); }
static CVector VAdd(CVector a, CVector b) { return V3(a.x+b.x, a.y+b.y, a.z+b.z); }
static CVector VSub(CVector a, CVector b) { return V3(a.x-b.x, a.y-b.y, a.z-b.z); }
static CVector VScale(CVector a, float s) { return V3(a.x*s, a.y*s, a.z*s); }
static float VDot(CVector a, CVector b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
static float VMagSqr(CVector a) { return VDot(a, a); }
static float VMag(CVector a) { return Sqrt(VMagSqr(a)); }
static float VMag2D(CVector a) { return Sqrt(a.x*a.x + a.y*a.y); }
static float VMagSqr2D(CVector a) { return a.x*a.x + a.y*a.y; }
static CVector VCross(CVector a, CVector b) { return V3(a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x); }
static CVector2D V2Add(CVector2D a, CVector2D b) { return V2(a.x+b.x, a.y+b.y); }
static CVector2D V2Sub(CVector2D a, CVector2D b) { return V2(a.x-b.x, a.y-b.y); }
static CVector2D V2Scale(CVector2D a, float s) { return V2(a.x*s, a.y*s); }
static float V2Dot(CVector2D a, CVector2D b) { return a.x*b.x + a.y*b.y; }
static float V2MagSqr(CVector2D a) { return V2Dot(a, a); }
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

// The rows of an entity's matrix
static CVector Right(void *e) { CMatrix *m = MAT(e); return V3(m->rx, m->ry, m->rz); }
static CVector Forward(void *e) { CMatrix *m = MAT(e); return V3(m->fx, m->fy, m->fz); }
static CVector Up(void *e) { CMatrix *m = MAT(e); return V3(m->ux, m->uy, m->uz); }
static CVector EntityPos(void *e) { CMatrix *m = MAT(e); return V3(m->px, m->py, m->pz); }
static void SetRight(void *e, CVector v) { CMatrix *m = MAT(e); m->rx = v.x; m->ry = v.y; m->rz = v.z; }
static void SetForward(void *e, CVector v) { CMatrix *m = MAT(e); m->fx = v.x; m->fy = v.y; m->fz = v.z; }
static void SetUp(void *e, CVector v) { CMatrix *m = MAT(e); m->ux = v.x; m->uy = v.y; m->uz = v.z; }
static void SetPos(void *e, CVector v) { CMatrix *m = MAT(e); m->px = v.x; m->py = v.y; m->pz = v.z; }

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

// The player helpers returning vectors by value
static CVector PlayerCoors(void) { CVector v; PlayerInfo_GetPlayerCoors(&v); return v; }
static CVector PlayerSpeed(void) { return *PlayerInfo_FindPlayerSpeedP(); }
static CVector PlayerCentreOfWorld(int32 player) { return *PlayerInfo_FindPlayerCentreOfWorldP(player); }

// The accessors of the path nodes and car path links
static CVector NodePos(const CPathNodeData *n) { return V3(n->x/8.0f, n->y/8.0f, n->z/8.0f); }
static float NodeX(const CPathNodeData *n) { return n->x/8.0f; }
static float NodeY(const CPathNodeData *n) { return n->y/8.0f; }
static float NodeZ(const CPathNodeData *n) { return n->z/8.0f; }
static uint16 ConnectedNode(int id) { return ThePaths.m_connections[id] & 0x3FFF; }
static float LinkX(const CCarPathLinkData *l) { return l->x/8.0f; }
static float LinkY(const CCarPathLinkData *l) { return l->y/8.0f; }
static float LinkDirX(const CCarPathLinkData *l) { return l->dirX/100.0f; }
static float LinkDirY(const CCarPathLinkData *l) { return l->dirY/100.0f; }
static float LinkLaneOffset(const CCarPathLinkData *l) { return l->width/(2*8.0f*LANE_WIDTH); }

// CCarPathLink::OneWayLaneOffset
static float
LinkOneWayLaneOffset(const CCarPathLinkData *l)
{
	if(l->numLeftLanes == 0)
		return 0.5f - 0.5f*l->numRightLanes;
	if(l->numRightLanes == 0)
		return 0.5f - 0.5f*l->numLeftLanes;
	return 0.5f + LinkLaneOffset(l);
}

// The CPathFind members taking vectors by value
static bool PF_TestCoorsCloseness(CVector target, uint8 type, CVector start) { return PathFind_TestCoorsCloseness(&target, type, &start); }
static int32 PF_FindNodeClosestToCoorsFavourDirection(CVector coors, uint8 type, float dirX, float dirY) { return PathFind_FindNodeClosestToCoorsFavourDirection(&coors, type, dirX, dirY); }
static void PF_RemoveBadStartNode(CVector pos, CPathNode **nodes, int16 *n) { PathFind_RemoveBadStartNode(&pos, (CPathNodeData**)nodes, n); }
static void
PF_DoPathSearch(uint8 type, CVector start, int32 startNodeId, CVector target, CPathNode **nodes, int16 *numNodes, int16 maxNumNodes, CVehicle *vehicle, float *dist, float distLimit, int32 forcedTargetNode)
{
	PathFind_DoPathSearch(type, &start, startNodeId, &target, (CPathNodeData**)nodes, numNodes, maxNumNodes, vehicle, dist, distLimit, forcedTargetNode);
}

// World_ProcessVerticalLine with the point passed by value
static bool
ProcessVerticalLine(CVector point, float z2, CColPoint *colPoint, CEntity **entity, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough, CStoredCollPoly *poly)
{
	return World_ProcessVerticalLineP(&point, z2, colPoint, entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, poly);
}

// Conversions between CVector and the plain vector structs of other modules
static CVector V3Of2(CVector2D a, float z) { return V3(a.x, a.y, z); }
static CPed *AddDeadPedInFrontOfCar(CVector pos, CVehicle *culprit) { return Population_AddDeadPedInFrontOfCarP(&pos, culprit); }
static float D2(CVector a, CVector b) { return a.x*b.x + a.y*b.y; }
static CVector2D V2SubV(CVector2D a, CVector b) { return V2(a.x-b.x, a.y-b.y); }
static ZonesPosition ZPos(CVector v) { ZonesPosition r = { v.x, v.y, v.z }; return r; }
static CurvesVector CurvesV(CVector v) { CurvesVector r = { v.x, v.y, v.z }; return r; }
static CVector CurvesToV(CurvesVector v) { return V3(v.x, v.y, v.z); }
static CVector APToV(AutoPilotVector v) { return V3(v.x, v.y, v.z); }
static AutoPilotVector APFromV(CVector v) { AutoPilotVector r = { v.x, v.y, v.z }; return r; }
static FireVector FireFromV(CVector v) { FireVector r = { v.x, v.y, v.z }; return r; }
static CVector FireToV(FireVector v) { return V3(v.x, v.y, v.z); }
static EventsVector EvFromV(CVector v) { EventsVector r = { v.x, v.y, v.z }; return r; }

// CStoredCollPoly::IsValidVerticalLine with the point passed by value
static bool
PolyValidVerticalLine(CVector pos, float z, CColPoint *point, CStoredCollPoly *poly)
{
	return StoredPoly_IsValidVerticalLine(CollisionPoint_Ref(&pos.x, &pos.y, &pos.z), z, point, poly);
}

// CCollision::DistToLine with the points passed by value
static float
DistToLine(CVector l0, CVector l1, CVector point)
{
	return CollisionTests_DistToLine(&l0.x, &l1.x, &point.x);
}

// CarCtrl_GetPositionAlongCurrentCurve and CarCtrl_LimitRadianAngle, formerly inline in CarCtrl.h
static float
CarCtrl_GetPositionAlongCurrentCurve(CVehicle* pVehicle)
{
	uint32 timeInCurve = (*Timer_GetTimeInMilliseconds()) - VEH(pVehicle)->AutoPilot.m_nTimeEnteredCurve;
	return (float)timeInCurve / VEH(pVehicle)->AutoPilot.m_nTimeToSpendOnCurrentCurve;
}

static float
CarCtrl_LimitRadianAngle(float angle)
{
	while (angle < -PI)
		angle += TWOPI;
	while (angle > PI)
		angle -= TWOPI;
	return angle;
}
//- rouz edit (Claude)
#include "WorldLogic.h"

#define DISTANCE_TO_SPAWN_ROADBLOCK_PEDS (51.0f)
#define DISTANCE_TO_SCAN_FOR_DANGER (14.0f)
#define DISTANCE_TO_SCAN_FOR_PED_DANGER (11.0f)
#define SAFE_DISTANCE_TO_PED (3.0f)
#define INFINITE_Z (1000000000.0f)

#define VEHICLE_HEIGHT_DIFF_TO_CONSIDER_WEAVING (4.0f)
#define PED_HEIGHT_DIFF_TO_CONSIDER_WEAVING (4.0f)
#define OBJECT_HEIGHT_DIFF_TO_CONSIDER_WEAVING (8.0f)
#define WIDTH_COEF_TO_WEAVE_SAFELY (1.2f)
#define OBJECT_WIDTH_TO_WEAVE (0.3f)
#define PED_WIDTH_TO_WEAVE (0.8f)

#define PATH_DIRECTION_NONE (0)
#define PATH_DIRECTION_STRAIGHT (1)
#define PATH_DIRECTION_RIGHT (2)
#define PATH_DIRECTION_LEFT (4)

#define ATTEMPTS_TO_FIND_NEXT_NODE (15)

#define DISTANCE_TO_SWITCH_FROM_BLOCK_TO_STOP (5.0f)
#define DISTANCE_TO_SWITCH_FROM_STOP_TO_BLOCK (10.0f)
#define MAX_SPEED_TO_ACCOUNT_IN_INTERCEPTING (0.13f)
#define DISTANCE_TO_NEXT_NODE_TO_CONSIDER_SLOWING_DOWN (40.0f)
#define MAX_ANGLE_TO_STEER_AT_HIGH_SPEED (0.2f)
#define MIN_SPEED_TO_START_LIMITING_STEER (0.45f)
#define DISTANCE_TO_NEXT_NODE_TO_SELECT_NEW (5.0f)
#define DISTANCE_TO_FACING_NEXT_NODE_TO_SELECT_NEW (8.0f)
#define DEFAULT_MAX_STEER_ANGLE (0.5f)
#define MIN_LOWERING_SPEED_COEFFICIENT (0.4f)
#define MAX_ANGLE_FOR_SPEED_LIMITING (1.2f)
#define MIN_ANGLE_FOR_SPEED_LIMITING (0.4f)
#define MIN_ANGLE_FOR_SPEED_LIMITING_BETWEEN_NODES (0.1f)
#define MIN_ANGLE_TO_APPLY_HANDBRAKE (0.7f)
#define MIN_SPEED_TO_APPLY_HANDBRAKE (0.3f)

#define PROBABILITY_OF_DEAD_PED_ACCIDENT (0.005f)
#define DISTANCE_BETWEEN_CAR_AND_DEAD_PED (6.0f)
#define PROBABILITY_OF_PASSENGER_IN_VEHICLE (0.125f)

#define ONSCREEN_DESPAWN_RANGE (120.0f)
#define MINIMAL_DISTANCE_TO_SPAWN_ONSCREEN (100.0f)
#define REQUEST_ONSCREEN_DISTANCE ((ONSCREEN_DESPAWN_RANGE + MINIMAL_DISTANCE_TO_SPAWN_ONSCREEN) / 2)
#define OFFSCREEN_DESPAWN_RANGE (40.0f)
#define EXTENDED_RANGE_DESPAWN_MULTIPLIER (1.5f)

bool CarCtrl_bMadDriversCheat;
int CarCtrl_NumLawEnforcerCars;
int CarCtrl_NumAmbulancesOnDuty;
int CarCtrl_NumFiretrucksOnDuty;
bool CarCtrl_bCarsGeneratedAroundCamera;
float CarCtrl_CarDensityMultiplier = 1.0f;
int32 CarCtrl_NumMissionCars;
int32 CarCtrl_NumRandomCars;
int32 CarCtrl_NumParkedCars;
int32 CarCtrl_NumPermanentCars;
int8 CarCtrl_CountDownToCarsAtStart;
uint32 CarCtrl_LastTimeLawEnforcerCreated;
uint32 CarCtrl_LastTimeFireTruckCreated;
uint32 CarCtrl_LastTimeAmbulanceCreated;
int32 CarCtrl_MiamiViceCycle;
uint32 CarCtrl_LastTimeMiamiViceGenerated;
int32 CarCtrl_TotalNumOfCarsOfRating[CARCLASS_TOTAL_CUSTOM_CLASSES];
int32 CarCtrl_CarArrays[CARCLASS_TOTAL_CUSTOM_CLASSES][MAX_CAR_MODELS_IN_ARRAY];
int32 CarCtrl_NumRequestsOfCarRating[CARCLASS_TOTAL_CUSTOM_CLASSES];
int32 CarCtrl_NumOfLoadedCarsOfRating[CARCLASS_TOTAL_CUSTOM_CLASSES];
int32 CarCtrl_CarFreqArrays[CARCLASS_TOTAL_CUSTOM_CLASSES][MAX_CAR_MODELS_IN_ARRAY];
int32 CarCtrl_LoadedCarsArray[CARCLASS_TOTAL_CUSTOM_CLASSES][MAX_CAR_MODELS_IN_ARRAY];
CVehicle* apCarsToKeep[MAX_CARS_TO_KEEP];
uint32 aCarsToKeepTime[MAX_CARS_TO_KEEP];

void
CarCtrl_GenerateRandomCars()
{
	if (Cutscene_IsRunning()) { // rouz edit (ChatGPT)
		CarCtrl_CountDownToCarsAtStart = 2;
		return;
	}

// rouz
static int prev_num=-1;
if (prev_num != CarCtrl_NumRandomCars)
{
debug("NumRandomCars %d\n", CarCtrl_NumRandomCars);
prev_num = CarCtrl_NumRandomCars;
}

	if (CarCtrl_NumRandomCars < 3000){
		if (CarCtrl_CountDownToCarsAtStart == 0)
			CarCtrl_GenerateOneRandomCar();
		else if (--CarCtrl_CountDownToCarsAtStart == 0) {
			for (int i = 0; i < 100; i++)
				CarCtrl_GenerateOneRandomCar();
			TheCarGenerators_GenerateEvenIfPlayerIsCloseCounter = 20;
		}
	}
	/* Approximately once per 4 seconds. */
	if (((*Timer_GetTimeInMilliseconds()) & 0xFFFFF000) != (Timer_GetPreviousTimeInMilliseconds() & 0xFFFFF000))
		CarCtrl_GenerateEmergencyServicesCar();
}

int debug_cargen=0;

void
CarCtrl_GenerateOneRandomCar()
{
	bool bTopDownCamera = false;
	CPlayerInfo* pPlayer = &World_Players[World_PlayerInFocus];
	CVector vecTargetPos = PlayerCentreOfWorld(World_PlayerInFocus);
	CVector2D vecPlayerSpeed = V2Of(PlayerSpeed());
	CZoneInfo zone;
	Zones_GetZoneInfoForTimeOfDay(ZPos(vecTargetPos), &zone);
	pPlayer->m_nTrafficMultiplier = pPlayer->m_fRoadDensity * zone.carDensity;

	// rouz edit: stops spawning
	if (rouz.ghost_town)
		return;

	// rouz edit: allows more traffic
	if (rouz.unlock_traffic_gen==0)
	{
		if (CarCtrl_NumRandomCars - rouz.veh_locked_count >= pPlayer->m_nTrafficMultiplier * CarCtrl_CarDensityMultiplier * IniFile_CarNumberMultiplier)
			return;
		if (CarCtrl_NumFiretrucksOnDuty + CarCtrl_NumAmbulancesOnDuty + CarCtrl_NumParkedCars + CarCtrl_NumMissionCars + CarCtrl_NumLawEnforcerCars + CarCtrl_NumRandomCars - rouz.veh_locked_count >= PopulationLimits_MaxCars) // rouz edit (ChatGPT)
		return;
	}

	CWanted* pWanted = PlayerPed_GetWanted(pPlayer->m_pPed);
	int carClass;
	int carModel;
	if (Wanted_GetWantedLevel(pWanted) > 1 && CarCtrl_NumLawEnforcerCars < pWanted->m_MaximumLawEnforcerVehicles &&
		pWanted->m_CurrentCops < pWanted->m_MaxCops && !Game_IsInInterior() && (
			Wanted_GetWantedLevel(pWanted) > 3 ||
			Wanted_GetWantedLevel(pWanted) > 2 && (*Timer_GetTimeInMilliseconds()) > CarCtrl_LastTimeLawEnforcerCreated + 5000 ||
			Wanted_GetWantedLevel(pWanted) > 1 && (*Timer_GetTimeInMilliseconds()) > CarCtrl_LastTimeLawEnforcerCreated + 8000)) {
		/* Last pWanted->GetWantedLevel() > 1 is unnecessary but I added it for better readability. */
		/* Wouldn't be surprised it was there originally but was optimized out. */
		carClass = CARCLASS_COPS;
		carModel = CarCtrl_ChoosePoliceCarModel();
	}else{
		carModel = CarCtrl_ChooseModel(&zone, &carClass);
		if (carModel == -1 || (carClass == CARCLASS_COPS && Wanted_GetWantedLevel(pWanted) >= 1))
			/* All cop spawns with wanted level are handled by condition above. */
			/* In particular it means that cop cars never spawn if player has wanted level of 1. */
			return;
	}
	float frontX, frontY;
	float preferredDistance, angleLimit;
	bool invertAngleLimitTest;
	CVector spawnPosition;
	int32 curNodeId, nextNodeId;
	float positionBetweenNodes;
	bool testForCollision;
	CVehicle* pPlayerVehicle = FindPlayerVehicle();
	CVector2D vecPlayerVehicleSpeed;
	float fPlayerVehicleSpeed;
	if (pPlayerVehicle) {
		vecPlayerVehicleSpeed = V2Of(MOVESPEED(FindPlayerVehicle()));
		fPlayerVehicleSpeed = V2Mag(vecPlayerVehicleSpeed);
	}
	if (Camera_GetForwardZ() < -0.9f){
		/* Player uses topdown camera. */
		/* Spawn essentially anywhere. */
		frontX = frontY = 0.707f; /* 45 degrees */
		angleLimit = -1.0f;
		bTopDownCamera = true;
		invertAngleLimitTest = true;
		preferredDistance = OFFSCREEN_DESPAWN_RANGE + 15.0f;
		/* BUG: testForCollision not initialized in original game. */
		testForCollision = false;
	}else if (!pPlayerVehicle){
		/* Player is not in vehicle. */
		testForCollision = true;
		Camera_GetCamFrontNorm(&frontX, &frontY);
		switch ((*Timer_GetFrameCounter()) & 1) {
		case 0:
			/* Spawn a vehicle relatively far away from player. */
			/* Forward to his current direction (camera direction). */
			angleLimit = 0.707f; /* 45 degrees */
			invertAngleLimitTest = true;
			preferredDistance = REQUEST_ONSCREEN_DISTANCE * Camera_GetGenerationDistMultiplier();
			break;
		case 1:
			/* Spawn a vehicle close to player to his side. */
			/* Kinda not within camera angle. */
			angleLimit = 0.707f; /* 45 degrees */
			invertAngleLimitTest = false;
			preferredDistance = OFFSCREEN_DESPAWN_RANGE;
			break;
		}
	}else if (fPlayerVehicleSpeed > 0.4f){ /* 72 km/h */
		/* Player is moving fast in vehicle */
		/* Prefer spawning vehicles very far away from him. */
		frontX = vecPlayerVehicleSpeed.x / fPlayerVehicleSpeed;
		frontY = vecPlayerVehicleSpeed.y / fPlayerVehicleSpeed;
		testForCollision = false;
		switch ((*Timer_GetFrameCounter()) & 3) {
		case 0:
		case 1:
			/* Spawn a vehicle in a very narrow gap in front of a player */
			angleLimit = 0.85f; /* approx 30 degrees */
			invertAngleLimitTest = true;
			preferredDistance = REQUEST_ONSCREEN_DISTANCE * Camera_GetGenerationDistMultiplier();
			break;
		case 2:
			/* Spawn a vehicle relatively far away from player. */
			/* Forward to his current direction (camera direction). */
			angleLimit = 0.707f; /* 45 degrees */
			invertAngleLimitTest = true;
			preferredDistance = REQUEST_ONSCREEN_DISTANCE * Camera_GetGenerationDistMultiplier();
			break;
		case 3:
			/* Spawn a vehicle close to player to his side. */
			/* Kinda not within camera angle. */
			angleLimit = 0.707f; /* 45 degrees */
			invertAngleLimitTest = false;
			preferredDistance = OFFSCREEN_DESPAWN_RANGE;
			break;
		}
	}else if (fPlayerVehicleSpeed > 0.1f){ /* 18 km/h */
		/* Player is moving moderately fast in vehicle */
		/* Spawn more vehicles to player's side. */
		frontX = vecPlayerVehicleSpeed.x / fPlayerVehicleSpeed;
		frontY = vecPlayerVehicleSpeed.y / fPlayerVehicleSpeed;
		testForCollision = false;
		switch ((*Timer_GetFrameCounter()) & 3) {
		case 0:
			/* Spawn a vehicle in a very narrow gap in front of a player */
			angleLimit = 0.85f; /* approx 30 degrees */
			invertAngleLimitTest = true;
			preferredDistance = REQUEST_ONSCREEN_DISTANCE * Camera_GetGenerationDistMultiplier();
			break;
		case 1:
			/* Spawn a vehicle relatively far away from player. */
			/* Forward to his current direction (camera direction). */
			angleLimit = 0.707f; /* 45 degrees */
			invertAngleLimitTest = true;
			preferredDistance = REQUEST_ONSCREEN_DISTANCE * Camera_GetGenerationDistMultiplier();
			break;
		case 2:
		case 3:
			/* Spawn a vehicle close to player to his side. */
			/* Kinda not within camera angle. */
			angleLimit = 0.707f; /* 45 degrees */
			invertAngleLimitTest = false;
			preferredDistance = OFFSCREEN_DESPAWN_RANGE;
			break;
		}
	}else{
		/* Player is in vehicle but moving very slow. */
		/* Then use camera direction instead of vehicle direction. */
		testForCollision = true;
		Camera_GetCamFrontNorm(&frontX, &frontY);
		switch ((*Timer_GetFrameCounter()) & 1) {
		case 0:
			/* Spawn a vehicle relatively far away from player. */
			/* Forward to his current direction (camera direction). */
			angleLimit = 0.707f; /* 45 degrees */
			invertAngleLimitTest = true;
			preferredDistance = REQUEST_ONSCREEN_DISTANCE * Camera_GetGenerationDistMultiplier();
			break;
		case 1:
			/* Spawn a vehicle close to player to his side. */
			/* Kinda not within camera angle. */
			angleLimit = 0.707f; /* 45 degrees */
			invertAngleLimitTest = false;
			preferredDistance = OFFSCREEN_DESPAWN_RANGE;
			break;
		}
	}

if (CarCtrl_NumRandomCars < 4) preferredDistance *= fabsf(sq(General_GetRandomNumberInRangeFloat(0.f, 1.f))) + 0.01f;	// rouz edit: generate cars at close range if there are too few cars (like when starting anew)
	if (!PathFind_GenerateCarCreationCoors(vecTargetPos.x, vecTargetPos.y, frontX, frontY,
		preferredDistance, angleLimit, invertAngleLimitTest, &spawnPosition, &curNodeId, &nextNodeId,
		&positionBetweenNodes, carClass == CARCLASS_COPS && Wanted_GetWantedLevel(pWanted) >= 1))
		return;
	CPathNodeData* pCurNode = &ThePaths.m_pathNodes[curNodeId];
	CPathNodeData* pNextNode = &ThePaths.m_pathNodes[nextNodeId];
	bool bBoatGenerated = false;
	if ((General_GetRandomNumber() & 0xF) > General_MinInt(pCurNode->spawnRate, pNextNode->spawnRate))
	{
		if (debug_cargen) debug("Car gen stopped because spawnRate = min(%d, %d)\n", pCurNode->spawnRate, pNextNode->spawnRate);
		return;
	}
	if (pCurNode->bWaterPath) {
		bBoatGenerated = true;
		if (carClass == CARCLASS_COPS) {
			carModel = MI_PREDATOR;
			carClass = CARCLASS_COPS_BOAT;
			if (!Streaming_HasModelLoaded(MI_PREDATOR)) { // rouz edit (ChatGPT)
				Streaming_RequestModel(MI_PREDATOR, STREAMFLAGS_DEPENDENCY); // rouz edit (ChatGPT)
				return;
			}
		}
		else {
			int i;
			carModel = -1;
			for (i = 10; i > 0 && (carModel == -1 || !Streaming_HasModelLoaded(carModel)); i--) { // rouz edit (ChatGPT)
				carModel = CarCtrl_ChooseBoatModel(CarCtrl_ChooseBoatRating(&zone));
			}
			if (i == 0)
				return;
		}
		if (pCurNode->bOnlySmallBoats || pNextNode->bOnlySmallBoats) {
			if (CarCtrl_BoatWithTallMast(carModel))
				return;
		}
	}
	int16 colliding;
	World_FindObjectsKindaCollidingP(&spawnPosition, bBoatGenerated ? 40.0f : 10.0f, true, &colliding, 2, nil, false, true, true, false, false);
	if (colliding)
	{
		if (debug_cargen) debug("Car gen stopped because colliding\n");
		/* If something is already present in spawn position, do not create vehicle*/
		return;
	}
	if (!bBoatGenerated && !PF_TestCoorsCloseness(vecTargetPos, false, spawnPosition))
	{
		if (debug_cargen) debug("Car gen stopped because TestCoorsCloseness\n");
		//VMI(pVehicle)->SetVehicleColour(68, 68);
		/* Testing if spawn position can reach target position via valid path. */
		return;
	}
	int16 idInNode = 0;

	while (idInNode < pCurNode->numLinks &&
		ConnectedNode(idInNode + pCurNode->firstLink) != nextNodeId)
		idInNode++;
	int16 connectionId = ThePaths.m_carPathConnections[idInNode + pCurNode->firstLink];
	CCarPathLinkData* pPathLink = &ThePaths.m_carPathLinks[connectionId];
	int16 lanesOnCurrentRoad = pPathLink->pathNodeIndex == nextNodeId ? pPathLink->numLeftLanes : pPathLink->numRightLanes;
	VehicleModelInfoC* pModelInfo = (VehicleModelInfoC*)ModelRegistry_Get(carModel); // rouz edit (ChatGPT)
	if (lanesOnCurrentRoad == 0)
	{
		if (debug_cargen) debug("Car gen stopped because lanesOnCurrentRoad\n");
		/* Not spawning vehicle if road is one way and intended direction is opposide to that way. */
		return;
	}
	CVehicle* pVehicle;
//+ rouz edit (ChatGPT)
	if (ModelRegistry_IsBoatModel(carModel)) { // rouz edit (ChatGPT)
		// Allocate the generated boat from the vehicle pool without invoking C++ new.
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		pVehicle = ((CVehicle*)CPool_New(Pools_GetVehiclePool()));
		//- rouz edit (ChatGPT)
		assert(pVehicle);
		Boat_ConstructInSlot(pVehicle, carModel, RANDOM_VEHICLE);
	} else if (ModelRegistry_IsBikeModel(carModel)) { // rouz edit (ChatGPT)
		// Allocate the generated bike from the vehicle pool without invoking C++ new.
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		pVehicle = ((CVehicle*)CPool_New(Pools_GetVehiclePool()));
		//- rouz edit (ChatGPT)
		assert(pVehicle);
		Bike_ConstructInSlot(pVehicle, carModel, RANDOM_VEHICLE);
	} else {
		// Allocate the generated automobile from the vehicle pool without invoking C++ new.
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		pVehicle = ((CVehicle*)CPool_New(Pools_GetVehiclePool()));
		//- rouz edit (ChatGPT)
		assert(pVehicle);
		Automobile_ConstructInSlot(pVehicle, carModel, RANDOM_VEHICLE);
	}
//- rouz edit (ChatGPT)
	VEH(pVehicle)->AutoPilot.m_nPrevRouteNode = 0;
	VEH(pVehicle)->AutoPilot.m_nCurrentRouteNode = curNodeId;
	VEH(pVehicle)->AutoPilot.m_nNextRouteNode = nextNodeId;
	switch (carClass) {
	case CARCLASS_COPS:
		VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_NONE;
		if (Wanted_GetWantedLevel(PlayerPed_GetWanted(World_Players[World_PlayerInFocus].m_pPed)) != 0){
			VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = CarAI_FindPoliceCarSpeedForWantedLevel(pVehicle);
			VEH(pVehicle)->AutoPilot.m_fMaxTrafficSpeed = VEH(pVehicle)->AutoPilot.m_nCruiseSpeed / 2;
			VEH(pVehicle)->AutoPilot.m_nCarMission = CarAI_FindPoliceCarMissionForWantedLevel();
			VEH(pVehicle)->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
		}else{
			VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = General_GetRandomNumberInRangeInt(12, 16);
			VEH(pVehicle)->AutoPilot.m_fMaxTrafficSpeed = VEH(pVehicle)->AutoPilot.m_nCruiseSpeed;
			VEH(pVehicle)->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
			VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_CRUISE;
		}
		if (carModel == MI_FBIRANCH){
			VEH(pVehicle)->m_currentColour1 = 0;
			VEH(pVehicle)->m_currentColour2 = 0;
		}
		VEH(pVehicle)->bCreatedAsPoliceVehicle = true;
		break;
	case CARCLASS_COPS_BOAT:
		VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_NONE;
		VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = General_GetRandomNumberInRangeInt(4, 16);
		VEH(pVehicle)->AutoPilot.m_fMaxTrafficSpeed = VEH(pVehicle)->AutoPilot.m_nCruiseSpeed;
		VEH(pVehicle)->AutoPilot.m_nCarMission = CarAI_FindPoliceBoatMissionForWantedLevel();
		VEH(pVehicle)->bCreatedAsPoliceVehicle = true;
		break;
	default:
		VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = General_GetRandomNumberInRangeInt(9, 14);
		if (carClass == CARCLASS_EXEC)
			VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = General_GetRandomNumberInRangeInt(12, 18);
		else if (carClass == CARCLASS_POOR)
			VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = General_GetRandomNumberInRangeInt(7, 10);
		if (EntityColModel(pVehicle)->boundingBox.max.y - EntityColModel(pVehicle)->boundingBox.min.y > 10.0f || carClass == CARCLASS_BIG) {
			VEH(pVehicle)->AutoPilot.m_nCruiseSpeed *= 3;
			VEH(pVehicle)->AutoPilot.m_nCruiseSpeed /= 4;
		}
		VEH(pVehicle)->AutoPilot.m_fMaxTrafficSpeed = VEH(pVehicle)->AutoPilot.m_nCruiseSpeed;
		VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_CRUISE;
		VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_NONE;
		VEH(pVehicle)->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
		break;
	}
	if (pVehicle && ENT(pVehicle)->m_modelIndex == MI_MRWHOOP)
		VEH(pVehicle)->m_bSirenOrAlarm = true;
	VEH(pVehicle)->AutoPilot.m_nNextPathNodeInfo = connectionId;
	VEH(pVehicle)->AutoPilot.m_nNextLane = VEH(pVehicle)->AutoPilot.m_nCurrentLane = General_GetRandomNumber() % lanesOnCurrentRoad;
	CBox* boundingBox = &((CColModel*)ModelRegistry_Collision(ModelRegistry_Get(ENT(pVehicle)->m_modelIndex)))->boundingBox; // rouz edit (ChatGPT)
	float carLength = 1.0f + (boundingBox->max.y - boundingBox->min.y) / 2;
	float distanceBetweenNodes = VMag2D(VSub(NodePos(pCurNode), NodePos(pNextNode)));
	/* If car is so long that it doesn't fit between two car nodes, place it directly in the middle. */
	/* Otherwise put it at least in a way that full vehicle length fits between two nodes. */
	// Delegate the position between the nodes to the C implementation
	positionBetweenNodes = CarCtrl_PositionBetweenNodes(distanceBetweenNodes, carLength, positionBetweenNodes);
	VEH(pVehicle)->AutoPilot.m_nNextDirection = (curNodeId >= nextNodeId) ? 1 : -1;
	if (pCurNode->numLinks == 1){
		if (debug_cargen) debug("Car gen stopped because pCurNode->numLinks == 1\n");
		/* Do not create vehicle if there is nowhere to go. */
//+ rouz edit (ChatGPT)
		// Destroy and release the generated vehicle without invoking C++ delete.
		Entity_DestructEntity((CEntity*)pVehicle);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPool_Delete(Pools_GetVehiclePool(), pVehicle);
		//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
		return;
	}
	int16 nextConnection = VEH(pVehicle)->AutoPilot.m_nNextPathNodeInfo;
	int16 newLink;
	while (nextConnection == VEH(pVehicle)->AutoPilot.m_nNextPathNodeInfo){
		newLink = General_GetRandomNumber() % pCurNode->numLinks;
		nextConnection = ThePaths.m_carPathConnections[newLink + pCurNode->firstLink];
	}
	VEH(pVehicle)->AutoPilot.m_nCurrentPathNodeInfo = nextConnection;
	VEH(pVehicle)->AutoPilot.m_nCurrentDirection = (ConnectedNode(newLink + pCurNode->firstLink) >= curNodeId) ? 1 : -1;
	CVector2D vecBetweenNodes = V2Of(VSub(NodePos(pNextNode), NodePos(pCurNode)));
	float forwardX, forwardY;
	float distBetweenNodes = V2Mag(vecBetweenNodes);
	if (distanceBetweenNodes == 0.0f){
		forwardX = 1.0f;
		forwardY = 0.0f;
	}else{
		forwardX = vecBetweenNodes.x / distBetweenNodes;
		forwardY = vecBetweenNodes.y / distBetweenNodes;
	}
	/* I think the following might be some form of SetRotateZOnly. */
	/* Setting up direction between two car nodes. */
	SetForward(pVehicle, V3(forwardX, forwardY, 0.0f));
	SetRight(pVehicle, V3(forwardY, -forwardX, 0.0f)); // rouz edit (ChatGPT)
	SetUp(pVehicle, V3(0.0f, 0.0f, 1.0f)); // rouz edit (ChatGPT)

	float currentPathLinkForwardX = VEH(pVehicle)->AutoPilot.m_nCurrentDirection * LinkDirX(&ThePaths.m_carPathLinks[VEH(pVehicle)->AutoPilot.m_nCurrentPathNodeInfo]);
	float currentPathLinkForwardY = VEH(pVehicle)->AutoPilot.m_nCurrentDirection * LinkDirY(&ThePaths.m_carPathLinks[VEH(pVehicle)->AutoPilot.m_nCurrentPathNodeInfo]);
	float nextPathLinkForwardX = VEH(pVehicle)->AutoPilot.m_nNextDirection * LinkDirX(&ThePaths.m_carPathLinks[VEH(pVehicle)->AutoPilot.m_nNextPathNodeInfo]);
	float nextPathLinkForwardY = VEH(pVehicle)->AutoPilot.m_nNextDirection * LinkDirY(&ThePaths.m_carPathLinks[VEH(pVehicle)->AutoPilot.m_nNextPathNodeInfo]);

#ifdef FIX_BUGS
	CCarPathLinkData* pCurrentLink;
	CCarPathLinkData* pNextLink;
	CVector positionOnCurrentLinkIncludingLane;
	CVector positionOnNextLinkIncludingLane;
	float directionCurrentLinkX;
	float directionCurrentLinkY;
	float directionNextLinkX;
	float directionNextLinkY;
	if (positionBetweenNodes < 0.5f) {
		pCurrentLink = &ThePaths.m_carPathLinks[VEH(pVehicle)->AutoPilot.m_nCurrentPathNodeInfo];
		pNextLink = &ThePaths.m_carPathLinks[VEH(pVehicle)->AutoPilot.m_nNextPathNodeInfo];
		positionOnCurrentLinkIncludingLane = V3(
			LinkX(pCurrentLink) + ((VEH(pVehicle)->AutoPilot.m_nCurrentLane + LinkOneWayLaneOffset(pCurrentLink)) * LANE_WIDTH) * currentPathLinkForwardY,
			LinkY(pCurrentLink) - ((VEH(pVehicle)->AutoPilot.m_nCurrentLane + LinkOneWayLaneOffset(pCurrentLink)) * LANE_WIDTH) * currentPathLinkForwardX,
			0.0f);
		positionOnNextLinkIncludingLane = V3(
			LinkX(pNextLink) + ((VEH(pVehicle)->AutoPilot.m_nNextLane + LinkOneWayLaneOffset(pNextLink)) * LANE_WIDTH) * nextPathLinkForwardY,
			LinkY(pNextLink) - ((VEH(pVehicle)->AutoPilot.m_nNextLane + LinkOneWayLaneOffset(pNextLink)) * LANE_WIDTH) * nextPathLinkForwardX,
			0.0f);
		directionCurrentLinkX = LinkDirX(pCurrentLink) * VEH(pVehicle)->AutoPilot.m_nCurrentDirection;
		directionCurrentLinkY = LinkDirY(pCurrentLink) * VEH(pVehicle)->AutoPilot.m_nCurrentDirection;
		directionNextLinkX = LinkDirX(pNextLink) * VEH(pVehicle)->AutoPilot.m_nNextDirection;
		directionNextLinkY = LinkDirY(pNextLink) * VEH(pVehicle)->AutoPilot.m_nNextDirection;
		/* We want to make a path between two links that may not have the same forward directions a curve. */
		VEH(pVehicle)->AutoPilot.m_nTimeToSpendOnCurrentCurve = CarCtrl_CurveTime(Curves_CalcSpeedScaleFactor(
		CurvesV(positionOnCurrentLinkIncludingLane),
		CurvesV(positionOnNextLinkIncludingLane),
		directionCurrentLinkX,
		directionCurrentLinkY,
		directionNextLinkX,
		directionNextLinkY
	), VEH(pVehicle)->AutoPilot.m_fMaxTrafficSpeed);
		VEH(pVehicle)->AutoPilot.m_nTimeEnteredCurve = (*Timer_GetTimeInMilliseconds()) -
			(uint32)((0.5f + positionBetweenNodes) * VEH(pVehicle)->AutoPilot.m_nTimeToSpendOnCurrentCurve);
	}
	else {
		CarCtrl_PickNextNodeRandomly(pVehicle);
		VEH(pVehicle)->AutoPilot.m_nTimeEnteredCurve = (*Timer_GetTimeInMilliseconds()) -
			(uint32)((positionBetweenNodes - 0.5f) * VEH(pVehicle)->AutoPilot.m_nTimeToSpendOnCurrentCurve);

		pCurrentLink = &ThePaths.m_carPathLinks[VEH(pVehicle)->AutoPilot.m_nCurrentPathNodeInfo];
		pNextLink = &ThePaths.m_carPathLinks[VEH(pVehicle)->AutoPilot.m_nNextPathNodeInfo];
		positionOnCurrentLinkIncludingLane = V3(
			LinkX(pCurrentLink) + ((VEH(pVehicle)->AutoPilot.m_nCurrentLane + LinkOneWayLaneOffset(pCurrentLink)) * LANE_WIDTH) * currentPathLinkForwardY,
			LinkY(pCurrentLink) - ((VEH(pVehicle)->AutoPilot.m_nCurrentLane + LinkOneWayLaneOffset(pCurrentLink)) * LANE_WIDTH) * currentPathLinkForwardX,
			0.0f);
		positionOnNextLinkIncludingLane = V3(
			LinkX(pNextLink) + ((VEH(pVehicle)->AutoPilot.m_nNextLane + LinkOneWayLaneOffset(pNextLink)) * LANE_WIDTH) * nextPathLinkForwardY,
			LinkY(pNextLink) - ((VEH(pVehicle)->AutoPilot.m_nNextLane + LinkOneWayLaneOffset(pNextLink)) * LANE_WIDTH) * nextPathLinkForwardX,
			0.0f);
		directionCurrentLinkX = LinkDirX(pCurrentLink) * VEH(pVehicle)->AutoPilot.m_nCurrentDirection;
		directionCurrentLinkY = LinkDirY(pCurrentLink) * VEH(pVehicle)->AutoPilot.m_nCurrentDirection;
		directionNextLinkX = LinkDirX(pNextLink) * VEH(pVehicle)->AutoPilot.m_nNextDirection;
		directionNextLinkY = LinkDirY(pNextLink) * VEH(pVehicle)->AutoPilot.m_nNextDirection;
	}
#else

	CCarPathLinkData* pCurrentLink = &ThePaths.m_carPathLinks[VEH(pVehicle)->AutoPilot.m_nCurrentPathNodeInfo];
	CCarPathLinkData* pNextLink = &ThePaths.m_carPathLinks[VEH(pVehicle)->AutoPilot.m_nNextPathNodeInfo];
	// Delegate the position in the lane to the C implementation
	float positionOnCurrentLinkIncludingLaneXY[2];
	CarCtrl_LanePosition(LinkX(pCurrentLink), LinkY(pCurrentLink), VEH(pVehicle)->AutoPilot.m_nCurrentLane + LinkOneWayLaneOffset(pCurrentLink),
		currentPathLinkForwardX, currentPathLinkForwardY, LANE_WIDTH, positionOnCurrentLinkIncludingLaneXY);
	CVector positionOnCurrentLinkIncludingLane = V3(positionOnCurrentLinkIncludingLaneXY[0], positionOnCurrentLinkIncludingLaneXY[1], 0.0f);
	// Delegate the position in the lane to the C implementation
	float positionOnNextLinkIncludingLaneXY[2];
	CarCtrl_LanePosition(LinkX(pNextLink), LinkY(pNextLink), VEH(pVehicle)->AutoPilot.m_nNextLane + LinkOneWayLaneOffset(pNextLink),
		nextPathLinkForwardX, nextPathLinkForwardY, LANE_WIDTH, positionOnNextLinkIncludingLaneXY);
	CVector positionOnNextLinkIncludingLane = V3(positionOnNextLinkIncludingLaneXY[0], positionOnNextLinkIncludingLaneXY[1], 0.0f);
	float directionCurrentLinkX = LinkDirX(pCurrentLink) * VEH(pVehicle)->AutoPilot.m_nCurrentDirection;
	float directionCurrentLinkY = LinkDirY(pCurrentLink) * VEH(pVehicle)->AutoPilot.m_nCurrentDirection;
	float directionNextLinkX = LinkDirX(pNextLink) * VEH(pVehicle)->AutoPilot.m_nNextDirection;
	float directionNextLinkY = LinkDirY(pNextLink) * VEH(pVehicle)->AutoPilot.m_nNextDirection;
	/* We want to make a path between two links that may not have the same forward directions a curve. */
	VEH(pVehicle)->AutoPilot.m_nTimeToSpendOnCurrentCurve = CarCtrl_CurveTime(Curves_CalcSpeedScaleFactor(
		CurvesV(positionOnCurrentLinkIncludingLane),
		CurvesV(positionOnNextLinkIncludingLane),
		directionCurrentLinkX,
		directionCurrentLinkY,
		directionNextLinkX,
		directionNextLinkY
	), VEH(pVehicle)->AutoPilot.m_fMaxTrafficSpeed);
	VEH(pVehicle)->AutoPilot.m_nTimeEnteredCurve = (*Timer_GetTimeInMilliseconds()) -
		(0.5f + positionBetweenNodes) * VEH(pVehicle)->AutoPilot.m_nTimeToSpendOnCurrentCurve;
#endif

	CVector directionCurrentLink = V3(directionCurrentLinkX, directionCurrentLinkY, 0.0f);
	CVector directionNextLink = V3(directionNextLinkX, directionNextLinkY, 0.0f);
	CVector positionIncludingCurve;
	CVector directionIncludingCurve;
	// Calculate the curve through C and retain the original output assignment order
    {
        // Keep both C outputs separate until the curve calculation completes
        CurvesVector curvePosition, curveDirection;
        Curves_CalcCurvePoint(
            CurvesV(positionOnCurrentLinkIncludingLane),
            CurvesV(positionOnNextLinkIncludingLane),
            CurvesV(directionCurrentLink),
            CurvesV(directionNextLink),
            CarCtrl_GetPositionAlongCurrentCurve(pVehicle),
            VEH(pVehicle)->AutoPilot.m_nTimeToSpendOnCurrentCurve,
            &curvePosition,
            &curveDirection
        );
        // Copy the position first and then the direction into the caller's vectors
        *(&positionIncludingCurve) = V3(curvePosition.x, curvePosition.y, curvePosition.z);
        *(&directionIncludingCurve) = V3(curveDirection.x, curveDirection.y, curveDirection.z);
    }
	CVector vectorBetweenNodes = VSub(NodePos(pCurNode), NodePos(pNextNode));
	CVector finalPosition = VAdd(positionIncludingCurve, VScale(vectorBetweenNodes, 2.0f / VMag(vectorBetweenNodes)));
	finalPosition.z = positionBetweenNodes * NodeZ(pNextNode) +
		(1.0f - positionBetweenNodes) * NodeZ(pCurNode);
	float groundZ = INFINITE_Z;
	CColPoint colPoint;
	CEntity* pEntity;
	if (bBoatGenerated) {
		if (!WaterLevel_GetWaterLevelXYZ(finalPosition.x, finalPosition.y, finalPosition.z, &groundZ, true)) {
//+ rouz edit (ChatGPT)
			// Destroy and release the generated vehicle without invoking C++ delete.
			Entity_DestructEntity((CEntity*)pVehicle);
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CPool_Delete(Pools_GetVehiclePool(), pVehicle);
			//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
			return;
		}
	}
	else {
		if (ProcessVerticalLine(finalPosition, 1000.0f, &colPoint, &pEntity, true, false, false, false, true, false, nil))
			groundZ = colPoint.point.z;
		if (ProcessVerticalLine(finalPosition, -1000.0f, &colPoint, &pEntity, true, false, false, false, true, false, nil)) {
			if (ABS(colPoint.point.z - finalPosition.z) < ABS(groundZ - finalPosition.z))
				groundZ = colPoint.point.z;
		}
	}
	if (groundZ == INFINITE_Z || ABS(groundZ - finalPosition.z) > 7.0f) {
		if (debug_cargen) debug("Car gen stopped because no ground (groundZ = %.2f, finalPosition.z = %.2f)\n", groundZ, finalPosition.z);
		/* Failed to find ground or too far from expected position. */
//+ rouz edit (ChatGPT)
		// Destroy and release the generated vehicle without invoking C++ delete.
		Entity_DestructEntity((CEntity*)pVehicle);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPool_Delete(Pools_GetVehiclePool(), pVehicle);
		//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
		return;
	}
	if (ModelRegistry_IsBoatModel(carModel)) { // rouz edit (ChatGPT)
		finalPosition.z = groundZ;
		VEH(pVehicle)->bExtendedRange = true;
	}
	else
		finalPosition.z = groundZ + Vehicle_GetHeightAboveRoad(pVehicle);
	SetPos(pVehicle, finalPosition);
	MOVESPEED(pVehicle) = VScale(directionIncludingCurve, 1.0f / GAME_SPEED_TO_CARAI_SPEED);
	CVector2D speedDifferenceWithTarget = V2Sub(V2Of(MOVESPEED(pVehicle)), vecPlayerSpeed);
	CVector2D distanceToTarget = V2Of(VSub(positionIncludingCurve, vecTargetPos));
	switch (carClass) {
	case CARCLASS_COPS:
		ENT(pVehicle)->m_status = (VEH(pVehicle)->AutoPilot.m_nCarMission == MISSION_CRUISE) ? STATUS_SIMPLE : STATUS_PHYSICS;
		Vehicle_SetLawEnforcer(pVehicle, 1);
		break;
	case CARCLASS_COPS_BOAT:
		Vehicle_SetLawEnforcer(pVehicle, 1);
		ENT(pVehicle)->m_status = STATUS_PHYSICS;
		break;
	default:
		ENT(pVehicle)->m_status = bBoatGenerated ? STATUS_PHYSICS : STATUS_SIMPLE;
		break;
	}
	VisibilityPlugins_SetClumpAlpha(((RpClump*)ENT(pVehicle)->m_rwObject), 0);
	if (!Entity_IsOnScreen((CEntity*)pVehicle)){
		if (VMag2D(VSub(vecTargetPos, EntityPos(pVehicle))) > OFFSCREEN_DESPAWN_RANGE * (VEH(pVehicle)->bExtendedRange ? EXTENDED_RANGE_DESPAWN_MULTIPLIER : 1.0f)) {
			if (debug_cargen) debug("Car gen stopped because car too far offscreen\n");
			/* Too far away cars that are not visible aren't needed. */
//+ rouz edit (ChatGPT)
			// Destroy and release the generated vehicle without invoking C++ delete.
			Entity_DestructEntity((CEntity*)pVehicle);
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CPool_Delete(Pools_GetVehiclePool(), pVehicle);
			//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
			return;
		}
	}else{
		if (VMag2D(VSub(vecTargetPos, EntityPos(pVehicle))) > Camera_GetGenerationDistMultiplier() * (VEH(pVehicle)->bExtendedRange ? EXTENDED_RANGE_DESPAWN_MULTIPLIER : 1.0f) * ONSCREEN_DESPAWN_RANGE ||
			VMag2D(VSub(vecTargetPos, EntityPos(pVehicle))) < Camera_GetGenerationDistMultiplier() * MINIMAL_DISTANCE_TO_SPAWN_ONSCREEN) {
			if (debug_cargen) debug("Car gen stopped because car too far on screen\n");
//+ rouz edit (ChatGPT)
			// Destroy and release the generated vehicle without invoking C++ delete.
			Entity_DestructEntity((CEntity*)pVehicle);
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CPool_Delete(Pools_GetVehiclePool(), pVehicle);
			//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
			return;
		}
		if (VMag2D(VSub((*Camera_GetPositionPtr()), EntityPos(pVehicle))) < 82.5f * Camera_GetGenerationDistMultiplier() || bTopDownCamera) {
			if (debug_cargen) debug("Car gen stopped because car too far from camera (%.2f)\n", VMag2D(VSub((*Camera_GetPositionPtr()), EntityPos(pVehicle))));
//+ rouz edit (ChatGPT)
			// Destroy and release the generated vehicle without invoking C++ delete.
			Entity_DestructEntity((CEntity*)pVehicle);
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CPool_Delete(Pools_GetVehiclePool(), pVehicle);
			//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
			return;
		}
		if (ENT(pVehicle)->m_modelIndex == MI_MARQUIS) { // so marquis can only spawn if player doesn't see it?
//+ rouz edit (ChatGPT)
			// Destroy and release the generated vehicle without invoking C++ delete.
			Entity_DestructEntity((CEntity*)pVehicle);
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CPool_Delete(Pools_GetVehiclePool(), pVehicle);
			//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
			return;
		}
	}
	VehicleModelInfoC* pVehicleModel = VMI(pVehicle);
	float radiusToTest = EntityColModel(pVehicle)->boundingSphere.radius; // rouz edit (Claude): was passed the model info as an entity
	if (testForCollision){
		World_FindObjectsKindaCollidingP((CVector*)&MAT(pVehicle)->px, radiusToTest + 20.0f, true, &colliding, 2, nil, false, true, false, false, false);
		if (colliding){
			if (debug_cargen) debug("Car gen stopped because extended model sphere colliding\n");
//+ rouz edit (ChatGPT)
			// Destroy and release the generated vehicle without invoking C++ delete.
			Entity_DestructEntity((CEntity*)pVehicle);
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CPool_Delete(Pools_GetVehiclePool(), pVehicle);
			//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
			return;
		}
	}
	World_FindObjectsKindaCollidingP((CVector*)&MAT(pVehicle)->px, radiusToTest, true, &colliding, 2, nil, false, true, false, false, false);
	if (colliding){
		if (debug_cargen) debug("Car gen stopped because model sphere colliding\n");
//+ rouz edit (ChatGPT)
		// Destroy and release the generated vehicle without invoking C++ delete.
		Entity_DestructEntity((CEntity*)pVehicle);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPool_Delete(Pools_GetVehiclePool(), pVehicle);
		//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
		return;
	}
	if (speedDifferenceWithTarget.x * distanceToTarget.x +
		speedDifferenceWithTarget.y * distanceToTarget.y >= 0.0f){
		if (debug_cargen) debug("Car gen stopped because speed difference (%.2f)\n", speedDifferenceWithTarget.x * distanceToTarget.x + speedDifferenceWithTarget.y * distanceToTarget.y);
//+ rouz edit (ChatGPT)
		// Destroy and release the generated vehicle without invoking C++ delete.
		Entity_DestructEntity((CEntity*)pVehicle);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPool_Delete(Pools_GetVehiclePool(), pVehicle);
		//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
		return;
	}
	VehicleModelInfo_AvoidSameVehicleColour(pVehicleModel, &VEH(pVehicle)->m_currentColour1, &VEH(pVehicle)->m_currentColour2);
	World_Add((CEntity*)pVehicle);
	if (carClass == CARCLASS_COPS || carClass == CARCLASS_COPS_BOAT)
		CarAI_AddPoliceCarOccupants(pVehicle);
	else {
		Vehicle_SetUpDriver(pVehicle);
		int32 passengers = 0;
		for (int i = 0; i < VEH(pVehicle)->m_nNumMaxPassengers; i++)
			passengers += (General_GetRandomNumberInRangeFloat(0.0f, 1.0f) < PROBABILITY_OF_PASSENGER_IN_VEHICLE) ? 1 : 0;
		// Use the complete C animation manager at the original call boundary
		if (ModelRegistry_IsCarModel(carModel) && (ModelInfo_GetAnimFileIndex(ModelRegistry_Get(carModel)) == AnimManager_GetAnimationBlockIndex("van") && passengers >= 1)) // rouz edit (ChatGPT)
			passengers = 1;
		for (int i = 0; i < passengers; i++) {
			CPed* pPassenger = Vehicle_SetupPassenger(pVehicle, i);
			if (pPassenger) {
				++Population_nTotalCarPassengerPeds; // rouz edit (ChatGPT)
				PED(pPassenger)->bCarPassenger = true;
			}
		}
	}
	int nMadDrivers;
	switch (Vehicle_GetAppearanceOf(pVehicle)) {
	case VEHICLE_APPEARANCE_BIKE:
		nMadDrivers = 30;
		break;
	case VEHICLE_APPEARANCE_BOAT:
		nMadDrivers = 40;
		break;
	default:
		nMadDrivers = 6;
		break;
	}
	if ((General_GetRandomNumber() & 0x7F) < nMadDrivers || CarCtrl_bMadDriversCheat) {
		ENT(pVehicle)->m_status = STATUS_PHYSICS;
		VEH(pVehicle)->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
		VEH(pVehicle)->AutoPilot.m_nCruiseSpeed += 10;
	}
	if (carClass == CARCLASS_COPS)
		CarCtrl_LastTimeLawEnforcerCreated = (*Timer_GetTimeInMilliseconds());
	if (ENT(pVehicle)->m_modelIndex == MI_CADDY) {
		ENT(pVehicle)->m_status = STATUS_PHYSICS;
		VEH(pVehicle)->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	}
	if (carClass == CARCLASS_COPS && ENT(pVehicle)->m_modelIndex == MI_VICECHEE) {
		VehicleModelInfoC* pVehicleModel = (VehicleModelInfoC*)ModelRegistry_Get(MI_VICECHEE); // rouz edit (ChatGPT)
		switch (CarCtrl_MiamiViceCycle) {
		case 0:
			VehicleModelInfo_SetVehicleColour(pVehicleModel, 53, 77);
			break;
		case 1:
			VehicleModelInfo_SetVehicleColour(pVehicleModel, 15, 77);
			break;
		case 2:
			VehicleModelInfo_SetVehicleColour(pVehicleModel, 41, 77);
			break;
		case 3:
			VehicleModelInfo_SetVehicleColour(pVehicleModel, 61, 77);
			break;
		default:
			break;
		}
	}
	if (General_GetRandomNumberInRangeFloat(0.0f, 1.0f) >= (1 - PROBABILITY_OF_DEAD_PED_ACCIDENT)) {
		if (ModelRegistry_IsCarModel(ENT(pVehicle)->m_modelIndex) && !VEH(pVehicle)->bIsLawEnforcer) { // rouz edit (ChatGPT)
			if (AddDeadPedInFrontOfCar(VAdd(EntityPos(pVehicle), VScale(Forward(pVehicle), DISTANCE_BETWEEN_CAR_AND_DEAD_PED)), pVehicle)) {
				VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = 0;
				MOVESPEED(pVehicle) = V3(0.0f, 0.0f, 0.0f);
				for (int i = 0; i < VEH(pVehicle)->m_nNumPassengers; i++) {
					if (VEH(pVehicle)->pPassengers[i]) {
						Ped_SetObjectiveEntity(VEH(pVehicle)->pPassengers[i], OBJECTIVE_LEAVE_CAR, pVehicle);
						PED(VEH(pVehicle)->pPassengers[i])->m_nLastPedState = PED_WANDER_PATH;
						PED(VEH(pVehicle)->pPassengers[i])->m_vehicleInAccident = pVehicle;
						PED(VEH(pVehicle)->pPassengers[i])->bDeadPedInFrontOfCar = true;
						Entity_RegisterReference((CEntity*)pVehicle, (CEntity**)&PED(VEH(pVehicle)->pPassengers[i])->m_vehicleInAccident);
					}
				}
				if (VEH(pVehicle)->pDriver) {
					Ped_SetObjectiveEntity(VEH(pVehicle)->pDriver, OBJECTIVE_LEAVE_CAR, pVehicle);
					PED(VEH(pVehicle)->pDriver)->m_nLastPedState = PED_WANDER_PATH;
					PED(VEH(pVehicle)->pDriver)->m_vehicleInAccident = pVehicle;
					PED(VEH(pVehicle)->pDriver)->bDeadPedInFrontOfCar = true;
					Entity_RegisterReference((CEntity*)pVehicle, (CEntity**)&PED(VEH(pVehicle)->pDriver)->m_vehicleInAccident);
				}
			}
		}
	}
}

bool
CarCtrl_BoatWithTallMast(int32 mi)
{
	return mi == MI_RIO || mi == MI_TROPIC || mi == MI_MARQUIS;
}

int32
CarCtrl_ChooseBoatModel(int32 rating)
{
	++CarCtrl_NumRequestsOfCarRating[rating];
	return CarCtrl_ChooseCarModel(rating);
}

int32
CarCtrl_ChooseBoatRating(CZoneInfo* pZoneInfo)
{
	// Delegate to the C implementation
	return CarCtrl_ChooseRatingFromThresholds(General_GetRandomNumberInRangeInt(0, 1000), pZoneInfo->boatThreshold, CARCLASS_NUM_BOAT_CLASSES, CARCLASS_FIRST_BOAT_RATING, false);
}

int32
CarCtrl_ChooseCarRating(CZoneInfo* pZoneInfo)
{
	// Delegate to the C implementation
	return CarCtrl_ChooseRatingFromThresholds(General_GetRandomNumberInRangeInt(0, 1000), pZoneInfo->carThreshold, CARCLASS_NUM_CAR_CLASSES, CARCLASS_FIRST_CAR_RATING, true);
}

int32
CarCtrl_ChooseModel(CZoneInfo* pZone, int* pClass) {
	int32 model = -1;
	int32 i;
	for (i = 10; i > 0 && (model == -1 || !Streaming_HasModelLoaded(model)); i--) { // rouz edit (ChatGPT)
		int rnd = General_GetRandomNumberInRangeInt(0, 1000);

		if (rnd < pZone->copThreshold) {
			*pClass = CARCLASS_COPS; 
			model = CarCtrl_ChoosePoliceCarModel();
			continue;
		}

		int32 j;
		for (j = 0; j < CARCLASS_NUM_GANG_CAR_CLASSES; j++) {
			if (rnd < pZone->gangThreshold[j]) {
				*pClass = j + CARCLASS_FIRST_GANG_CAR_RATING;
				model = CarCtrl_ChooseGangCarModel(j);
				break;
			}
		}

		if (j != CARCLASS_NUM_GANG_CAR_CLASSES)
			continue;

		*pClass = CarCtrl_ChooseCarRating(pZone);
		model = CarCtrl_ChooseCarModel(*pClass);
	}
	if (i == 0)
		return -1;
	return model;
}

int32
CarCtrl_ChooseCarModel(int32 vehclass)
{
	++CarCtrl_NumRequestsOfCarRating[vehclass];
	// Delegate to the C implementation
	return CarCtrlLogic_ChooseCarModel(CarCtrl_LoadedCarsArray[vehclass], CarCtrl_CarFreqArrays[vehclass], CarCtrl_NumOfLoadedCarsOfRating[vehclass], General_GetRandomNumberInRangeInt);
}

void
CarCtrl_AddToLoadedVehicleArray(int32 mi, int32 rating, int32 freq)
{
	assert(mi >= 130);
	// Delegate to the C implementation
	CarCtrlLogic_AddToLoadedVehicleArray(CarCtrl_LoadedCarsArray[rating], CarCtrl_CarFreqArrays[rating], &CarCtrl_NumOfLoadedCarsOfRating[rating], mi, freq);
}

void
CarCtrl_RemoveFromLoadedVehicleArray(int mi, int32 rating)
{
	// Delegate to the C implementation
	CarCtrlLogic_RemoveFromLoadedVehicleArray(CarCtrl_LoadedCarsArray[rating], CarCtrl_CarFreqArrays[rating], &CarCtrl_NumOfLoadedCarsOfRating[rating], mi);
}

int32
CarCtrl_ChooseCarModelToLoad(int rating)
{
	return CarCtrl_CarArrays[rating][General_GetRandomNumberInRangeInt(0, CarCtrl_TotalNumOfCarsOfRating[rating])];
}

int32
CarCtrl_ChoosePoliceCarModel(void)
{
	if (Wanted_AreMiamiViceRequired(PlayerPed_GetWanted(FindPlayerPed())) &&
#ifdef FIX_BUGS
		((*Timer_GetTimeInMilliseconds()) > CarCtrl_LastTimeMiamiViceGenerated + 120000 || CarCtrl_LastTimeMiamiViceGenerated == 0) &&
#else
		(*Timer_GetTimeInMilliseconds()) > CarCtrl_LastTimeMiamiViceGenerated + 120000 &&
#endif
		Streaming_HasModelLoaded(MI_VICECHEE)) { // rouz edit (ChatGPT)
		switch (CarCtrl_MiamiViceCycle) {
		case 0:
			if (Streaming_HasModelLoaded(MI_VICE1) && Streaming_HasModelLoaded(MI_VICE2)) // rouz edit (ChatGPT)
				return MI_VICECHEE;
			break;
		case 1:
			if (Streaming_HasModelLoaded(MI_VICE3) && Streaming_HasModelLoaded(MI_VICE4)) // rouz edit (ChatGPT)
				return MI_VICECHEE;
			break;
		case 2:
			if (Streaming_HasModelLoaded(MI_VICE5) && Streaming_HasModelLoaded(MI_VICE6)) // rouz edit (ChatGPT)
				return MI_VICECHEE;
			break;
		case 3:
			if (Streaming_HasModelLoaded(MI_VICE7) && Streaming_HasModelLoaded(MI_VICE8)) // rouz edit (ChatGPT)
				return MI_VICECHEE;
			break;
		default:
			break;
		}
	}
	if (Wanted_AreSwatRequired(PlayerPed_GetWanted(FindPlayerPed())) &&
		Streaming_HasModelLoaded(MI_ENFORCER) && // rouz edit (ChatGPT)
		Streaming_HasModelLoaded(MI_POLICE)) // rouz edit (ChatGPT)
		return ((General_GetRandomNumber() & 0xF) == 0) ? MI_ENFORCER : MI_POLICE;
	if (Wanted_AreFbiRequired(PlayerPed_GetWanted(FindPlayerPed())) &&
		Streaming_HasModelLoaded(MI_FBIRANCH) && // rouz edit (ChatGPT)
		Streaming_HasModelLoaded(MI_FBI)) // rouz edit (ChatGPT)
		return MI_FBIRANCH;
	if (Wanted_AreArmyRequired(PlayerPed_GetWanted(FindPlayerPed())) &&
		Streaming_HasModelLoaded(MI_RHINO) && // rouz edit (ChatGPT)
		Streaming_HasModelLoaded(MI_BARRACKS) && // rouz edit (ChatGPT)
		Streaming_HasModelLoaded(MI_ARMY)) // rouz edit (ChatGPT)
		return General_GetRandomTrueFalse() ? MI_BARRACKS : MI_RHINO;
	return MI_POLICE;
}

int32
CarCtrl_ChooseGangCarModel(int32 gang)
{
	if (Gangs_HaveGangModelsLoaded(gang))
		return Gangs_GetGangVehicleModel(gang);
	return -1;
}

void
CarCtrl_AddToCarArray(int32 id, int32 vehclass)
{
	assert(CarCtrl_TotalNumOfCarsOfRating[vehclass] < MAX_CAR_MODELS_IN_ARRAY);
	CarCtrl_CarArrays[vehclass][CarCtrl_TotalNumOfCarsOfRating[vehclass]++] = id;
}

static bool
VehicleIsInteresting(void *vehicle)
{
	// Vehicles of interest to the player or the police are kept
	return CarCtrl_IsThisVehicleInteresting((CVehicle*)vehicle);
}

static bool
VehicleTargetedByCrane(void *vehicle)
{
	// Vehicles a crane is about to pick up are kept
	return Cranes_IsThisCarBeingTargettedByAnyCrane((CVehicle*)vehicle);
}

void
CarCtrl_RemoveDistantCars()
{
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	for (int i = CPool_GetSize(Pools_GetVehiclePool())-1; i >= 0; i--) {
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
	//- rouz edit (ChatGPT)
		if (!pVehicle)
			continue;
		CarCtrl_PossiblyRemoveVehicle(pVehicle);
		if (VEH(pVehicle)->bCreateRoadBlockPeds){
			if (VMag2D(VSub(EntityPos(pVehicle), PlayerCentreOfWorld(World_PlayerInFocus))) < DISTANCE_TO_SPAWN_ROADBLOCK_PEDS) {
				RoadBlocks_GenerateRoadBlockCopsForCar(pVehicle, VEH(pVehicle)->m_nRoadblockType);
				VEH(pVehicle)->bCreateRoadBlockPeds = false;
			}
		}
	}
}

void
CarCtrl_RemoveCarsIfThePoolGetsFull(void)
{
	if (((*Timer_GetFrameCounter()) & 7) != 3)
		return;
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	if (CPool_GetNoOfFreeSpaces(Pools_GetVehiclePool()) >= 8)
	//- rouz edit (ChatGPT)
		return;
	// The C implementation finds the closest vehicle that can be removed
	CVector camPos = (*Camera_GetPositionPtr());
	CVehicle* pClosestVehicle = (CVehicle*)CarCtrl_FindClosestRemovableCar(Pools_GetVehiclePool(), camPos.x, camPos.y, camPos.z, VehicleIsInteresting, VehicleTargetedByCrane);
	if (pClosestVehicle) {
		World_Remove((CEntity*)pClosestVehicle);
//+ rouz edit (ChatGPT)
		// Destroy and release the closest vehicle without invoking C++ delete.
		Entity_DestructEntity((CEntity*)pClosestVehicle);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPool_Delete(Pools_GetVehiclePool(), pClosestVehicle);
		//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
	}
}

void
CarCtrl_PossiblyRemoveVehicle(CVehicle* pVehicle)
{
#ifdef FIX_BUGS
	if (VEH(pVehicle)->bIsLocked)
		return;
#endif
	CVector vecPlayerPos = PlayerCentreOfWorld(World_PlayerInFocus);
	/* BUG: this variable is initialized only in if-block below but can be used outside of it. */
	if (!CarCtrl_IsThisVehicleInteresting(pVehicle) && !VEH(pVehicle)->bIsLocked &&
		Vehicle_CanBeDeleted(pVehicle) && !Cranes_IsThisCarBeingTargettedByAnyCrane(pVehicle)){
		if (VEH(pVehicle)->bFadeOut && VisibilityPlugins_GetClumpAlpha(((RpClump*)ENT(pVehicle)->m_rwObject)) == 0){
			World_Remove((CEntity*)pVehicle);
//+ rouz edit (ChatGPT)
			// Destroy and release the vehicle without invoking C++ delete.
			Entity_DestructEntity((CEntity*)pVehicle);
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CPool_Delete(Pools_GetVehiclePool(), pVehicle);
			//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
			return;
		}
		float distanceToPlayer = VMag2D(VSub(EntityPos(pVehicle), vecPlayerPos));
		// Delegate the distance of the removal to the C implementation
		bool useOnscreenRange = true;
		bool checkLookingDown = false;
#ifndef EXTENDED_OFFSCREEN_DESPAWN_RANGE
		useOnscreenRange = Entity_IsOnScreen((CEntity*)pVehicle) ||
			TheCamera.Cams[TheCamera.ActiveCam].LookingLeft ||
			TheCamera.Cams[TheCamera.ActiveCam].LookingRight ||
			TheCamera.Cams[TheCamera.ActiveCam].LookingBehind ||
			Camera_GetLookDirection() == 0 ||
			VEH(pVehicle)->VehicleCreatedBy == PARKED_VEHICLE ||
			ENT(pVehicle)->m_modelIndex == MI_AMBULAN ||
			ENT(pVehicle)->m_modelIndex == MI_FIRETRUCK ||
			VEH(pVehicle)->bIsLawEnforcer ||
			VEH(pVehicle)->bIsCarParkVehicle ||
			(*Timer_GetTimeInMilliseconds()) < VEH(pVehicle)->m_nSetPieceExtendedRangeTime;
		checkLookingDown = true;
#endif
		float threshold = CarCtrl_DespawnThreshold(useOnscreenRange, OFFSCREEN_DESPAWN_RANGE, ONSCREEN_DESPAWN_RANGE, Camera_GetGenerationDistMultiplier(),
			checkLookingDown, Camera_GetForwardZ(), VEH(pVehicle)->bExtendedRange, EXTENDED_RANGE_DESPAWN_MULTIPLIER);
		if (distanceToPlayer > threshold && !Garages_IsPointWithinHideOutGarage(EntityPos(pVehicle))){
			if (Entity_IsOnScreen((CEntity*)pVehicle)){
				VEH(pVehicle)->bFadeOut = true;
			}else{
				World_Remove((CEntity*)pVehicle);
//+ rouz edit (ChatGPT)
				// Destroy and release the vehicle without invoking C++ delete.
				Entity_DestructEntity((CEntity*)pVehicle);
				//+ rouz edit (ChatGPT)
				// Access raw storage through the C store or pool API
				CPool_Delete(Pools_GetVehiclePool(), pVehicle);
				//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
			}
			return;
		}
	}
	if ((ENT(pVehicle)->m_status == STATUS_SIMPLE || ENT(pVehicle)->m_status == STATUS_PHYSICS &&
		(VEH(pVehicle)->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS || VEH(pVehicle)->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS_IGNORE_LIGHTS)) &&
		(*Timer_GetTimeInMilliseconds()) - VEH(pVehicle)->AutoPilot.m_nTimeToStartMission > 5000 &&
		!Entity_IsOnScreen((CEntity*)pVehicle) &&
		VMag2D(VSub(EntityPos(pVehicle), vecPlayerPos)) > 22.0f &&
		!CarCtrl_IsThisVehicleInteresting(pVehicle) &&
		!VEH(pVehicle)->bIsLocked &&
		Vehicle_CanBeDeleted(pVehicle) &&
		!TrafficLights_ShouldCarStopForLight(pVehicle, true) &&
		!TrafficLights_ShouldCarStopForBridge(pVehicle) &&
		!Garages_IsPointWithinHideOutGarage(EntityPos(pVehicle))){
		World_Remove((CEntity*)pVehicle);
//+ rouz edit (ChatGPT)
		// Destroy and release the vehicle without invoking C++ delete.
		Entity_DestructEntity((CEntity*)pVehicle);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPool_Delete(Pools_GetVehiclePool(), pVehicle);
		//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
		return;
	}
	if (ENT(pVehicle)->m_status == STATUS_WRECKED) {
		if (VEH(pVehicle)->m_nTimeOfDeath != 0) {
			if ((*Timer_GetTimeInMilliseconds()) > VEH(pVehicle)->m_nTimeOfDeath + 60000 &&
				(*Timer_GetTimeInMilliseconds()) > VEH(pVehicle)->m_nSetPieceExtendedRangeTime &&
				!(Entity_IsOnScreen((CEntity*)pVehicle))) {
				if (VMagSqr(VSub(EntityPos(pVehicle), vecPlayerPos)) > SQR(6.5f)) {
					if (!Garages_IsPointWithinHideOutGarage(EntityPos(pVehicle))) {
						World_Remove((CEntity*)pVehicle);
//+ rouz edit (ChatGPT)
						// Destroy and release the vehicle without invoking C++ delete.
						Entity_DestructEntity((CEntity*)pVehicle);
						//+ rouz edit (ChatGPT)
						// Access raw storage through the C store or pool API
						CPool_Delete(Pools_GetVehiclePool(), pVehicle);
						//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
					}
				}
			}
		}
	}
}

int32
CarCtrl_CountCarsOfType(int32 mi)
{
	// Delegate to the C implementation
	return CarCtrlLogic_CountCarsOfType(Pools_GetVehiclePool(), mi);
}

static CVector GetRandomOffsetForVehicle(CVehicle* pVehicle, bool bNext)
{
	// Delegate to the C implementation
	float o[3];
	CarCtrl_GetRandomOffsetForVehicle((CVehicleStruct*)pVehicle, bNext, o);
	return V3(o[0], o[1], o[2]);
}

void
CarCtrl_UpdateCarOnRails(CVehicle* pVehicle)
{
	if (VEH(pVehicle)->AutoPilot.m_nTempAction == TEMPACT_WAIT){
		MOVESPEED(pVehicle) = V3(0.0f, 0.0f, 0.0f);
		AutoPilot_ModifySpeed(&VEH(pVehicle)->AutoPilot,0.0f);
		if ((*Timer_GetTimeInMilliseconds()) > VEH(pVehicle)->AutoPilot.m_nTempAction){
			VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_NONE;
			VEH(pVehicle)->AutoPilot.m_nAntiReverseTimer = (*Timer_GetTimeInMilliseconds());
			VEH(pVehicle)->AutoPilot.m_nTimeToStartMission = (*Timer_GetTimeInMilliseconds());
		}
		return;
	}
	CarCtrl_SlowCarOnRailsDownForTrafficAndLights(pVehicle);
	if (VEH(pVehicle)->AutoPilot.m_nTimeEnteredCurve + VEH(pVehicle)->AutoPilot.m_nTimeToSpendOnCurrentCurve <= (*Timer_GetTimeInMilliseconds()))
		CarCtrl_PickNextNodeAccordingStrategy(pVehicle);
	if (ENT(pVehicle)->m_status == STATUS_PHYSICS)
		return;
	CCarPathLinkData* pCurrentLink = &ThePaths.m_carPathLinks[VEH(pVehicle)->AutoPilot.m_nCurrentPathNodeInfo];
	CCarPathLinkData* pNextLink = &ThePaths.m_carPathLinks[VEH(pVehicle)->AutoPilot.m_nNextPathNodeInfo];
	float currentPathLinkForwardX = LinkDirX(pCurrentLink) * VEH(pVehicle)->AutoPilot.m_nCurrentDirection;
	float currentPathLinkForwardY = LinkDirY(pCurrentLink) * VEH(pVehicle)->AutoPilot.m_nCurrentDirection;
	float nextPathLinkForwardX = LinkDirX(pNextLink) * VEH(pVehicle)->AutoPilot.m_nNextDirection;
	float nextPathLinkForwardY = LinkDirY(pNextLink) * VEH(pVehicle)->AutoPilot.m_nNextDirection;
	// Delegate the position in the lane to the C implementation
	float positionOnCurrentLinkIncludingLaneXY[2];
	CarCtrl_LanePosition(LinkX(pCurrentLink), LinkY(pCurrentLink), VEH(pVehicle)->AutoPilot.m_nCurrentLane + LinkOneWayLaneOffset(pCurrentLink),
		currentPathLinkForwardX, currentPathLinkForwardY, LANE_WIDTH, positionOnCurrentLinkIncludingLaneXY);
	CVector positionOnCurrentLinkIncludingLane = V3(positionOnCurrentLinkIncludingLaneXY[0], positionOnCurrentLinkIncludingLaneXY[1], 0.0f);
	// Delegate the position in the lane to the C implementation
	float positionOnNextLinkIncludingLaneXY[2];
	CarCtrl_LanePosition(LinkX(pNextLink), LinkY(pNextLink), VEH(pVehicle)->AutoPilot.m_nNextLane + LinkOneWayLaneOffset(pNextLink),
		nextPathLinkForwardX, nextPathLinkForwardY, LANE_WIDTH, positionOnNextLinkIncludingLaneXY);
	CVector positionOnNextLinkIncludingLane = V3(positionOnNextLinkIncludingLaneXY[0], positionOnNextLinkIncludingLaneXY[1], 0.0f);
	CVector directionCurrentLink = GetRandomOffsetForVehicle(pVehicle, false);
	directionCurrentLink = VAdd(directionCurrentLink, V3(currentPathLinkForwardX, currentPathLinkForwardY, 0.0f));
	directionCurrentLink = VNormalise(directionCurrentLink);
	CVector directionNextLink = GetRandomOffsetForVehicle(pVehicle, true);
	directionNextLink = VAdd(directionNextLink, V3(nextPathLinkForwardX, nextPathLinkForwardY, 0.0f));
	directionNextLink = VNormalise(directionNextLink);
	CVector positionIncludingCurve;
	CVector directionIncludingCurve;
	// Calculate the curve through C and retain the original output assignment order
    {
        // Keep both C outputs separate until the curve calculation completes
        CurvesVector curvePosition, curveDirection;
        Curves_CalcCurvePoint(
            CurvesV(positionOnCurrentLinkIncludingLane),
            CurvesV(positionOnNextLinkIncludingLane),
            CurvesV(directionCurrentLink),
            CurvesV(directionNextLink),
            CarCtrl_GetPositionAlongCurrentCurve(pVehicle),
            VEH(pVehicle)->AutoPilot.m_nTimeToSpendOnCurrentCurve,
            &curvePosition,
            &curveDirection
        );
        // Copy the position first and then the direction into the caller's vectors
        *(&positionIncludingCurve) = V3(curvePosition.x, curvePosition.y, curvePosition.z);
        *(&directionIncludingCurve) = V3(curveDirection.x, curveDirection.y, curveDirection.z);
    }
	positionIncludingCurve.z = 15.0f;
	CarCtrl_DragCarToPoint(pVehicle, &positionIncludingCurve);
	MOVESPEED(pVehicle) = VScale(directionIncludingCurve, 1.0f / GAME_SPEED_TO_CARAI_SPEED);
}

float
CarCtrl_FindMaximumSpeedForThisCarInTraffic(CVehicle* pVehicle)
{
	if (VEH(pVehicle)->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_AVOID_CARS ||
		VEH(pVehicle)->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_PLOUGH_THROUGH)
		return AutoPilot_GetCruiseSpeed(&VEH(pVehicle)->AutoPilot);
	float left = MAT(pVehicle)->px - DISTANCE_TO_SCAN_FOR_DANGER;
	float right = MAT(pVehicle)->px + DISTANCE_TO_SCAN_FOR_DANGER;
	float top = MAT(pVehicle)->py - DISTANCE_TO_SCAN_FOR_DANGER;
	float bottom = MAT(pVehicle)->py + DISTANCE_TO_SCAN_FOR_DANGER;
	// Delegate the range of sectors to the C implementation
	int xstart, xend, ystart, yend;
	World_ClampSectorRange(World_GetSectorIndexX(left), World_GetSectorIndexX(right), NUMSECTORS_X, &xstart, &xend);
	World_ClampSectorRange(World_GetSectorIndexY(top), World_GetSectorIndexY(bottom), NUMSECTORS_Y, &ystart, &yend);
	assert(xstart <= xend);
	assert(ystart <= yend);

	float maxSpeed = AutoPilot_GetCruiseSpeed(&VEH(pVehicle)->AutoPilot);

	World_AdvanceCurrentScanCode();

	for (int y = ystart; y <= yend; y++){
		for (int x = xstart; x <= xend; x++){
			CSector* s = World_GetSector(x, y);
			CarCtrl_SlowCarDownForCarsSectorList(&s->m_lists[ENTITYLIST_VEHICLES], pVehicle, left, top, right, bottom, &maxSpeed, AutoPilot_GetCruiseSpeed(&VEH(pVehicle)->AutoPilot));
			CarCtrl_SlowCarDownForCarsSectorList(&s->m_lists[ENTITYLIST_VEHICLES_OVERLAP], pVehicle, left, top, right, bottom, &maxSpeed, AutoPilot_GetCruiseSpeed(&VEH(pVehicle)->AutoPilot));
			CarCtrl_SlowCarDownForPedsSectorList(&s->m_lists[ENTITYLIST_PEDS], pVehicle, left, top, right, bottom, &maxSpeed, AutoPilot_GetCruiseSpeed(&VEH(pVehicle)->AutoPilot));
			CarCtrl_SlowCarDownForPedsSectorList(&s->m_lists[ENTITYLIST_PEDS_OVERLAP], pVehicle, left, top, right, bottom, &maxSpeed, AutoPilot_GetCruiseSpeed(&VEH(pVehicle)->AutoPilot));
		}
	}
	VEH(pVehicle)->bWarnedPeds = true;
	if (VEH(pVehicle)->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS || VEH(pVehicle)->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS_IGNORE_LIGHTS)
		return maxSpeed;
	return (maxSpeed + AutoPilot_GetCruiseSpeed(&VEH(pVehicle)->AutoPilot)) / 2;
}

void
CarCtrl_ScanForPedDanger(CVehicle* pVehicle)
{
	bool storedSlowDownFlag = VEH(pVehicle)->AutoPilot.m_bSlowedDownBecauseOfPeds;
	float left = MAT(pVehicle)->px - DISTANCE_TO_SCAN_FOR_PED_DANGER;
	float right = MAT(pVehicle)->px + DISTANCE_TO_SCAN_FOR_PED_DANGER;
	float top = MAT(pVehicle)->py - DISTANCE_TO_SCAN_FOR_PED_DANGER;
	float bottom = MAT(pVehicle)->py + DISTANCE_TO_SCAN_FOR_PED_DANGER;
	// Delegate the range of sectors to the C implementation
	int xstart, xend, ystart, yend;
	World_ClampSectorRange(World_GetSectorIndexX(left), World_GetSectorIndexX(right), NUMSECTORS_X, &xstart, &xend);
	World_ClampSectorRange(World_GetSectorIndexY(top), World_GetSectorIndexY(bottom), NUMSECTORS_Y, &ystart, &yend);
	assert(xstart <= xend);
	assert(ystart <= yend);

	float maxSpeed = VEH(pVehicle)->AutoPilot.m_nCruiseSpeed;

	World_AdvanceCurrentScanCode();

	for (int y = ystart; y <= yend; y++) {
		for (int x = xstart; x <= xend; x++) {
			CSector* s = World_GetSector(x, y);
			CarCtrl_SlowCarDownForPedsSectorList(&s->m_lists[ENTITYLIST_PEDS], pVehicle, left, top, right, bottom, &maxSpeed, VEH(pVehicle)->AutoPilot.m_nCruiseSpeed);
			CarCtrl_SlowCarDownForPedsSectorList(&s->m_lists[ENTITYLIST_PEDS_OVERLAP], pVehicle, left, top, right, bottom, &maxSpeed, VEH(pVehicle)->AutoPilot.m_nCruiseSpeed);
		}
	}
	VEH(pVehicle)->bWarnedPeds = true;
	VEH(pVehicle)->AutoPilot.m_bSlowedDownBecauseOfPeds = storedSlowDownFlag;
}

void
CarCtrl_SlowCarOnRailsDownForTrafficAndLights(CVehicle* pVehicle)
{
	float maxSpeed;
	if (TrafficLights_ShouldCarStopForLight(pVehicle, false) || TrafficLights_ShouldCarStopForBridge(pVehicle)){
		CarAI_CarHasReasonToStop(pVehicle);
		maxSpeed = 0.0f;
	}else{
		maxSpeed = CarCtrl_FindMaximumSpeedForThisCarInTraffic(pVehicle);
	}
	// The new speed is worked out in C
	float newSpeed;
	if (CarCtrl_AdjustTrafficSpeed(maxSpeed, VEH(pVehicle)->AutoPilot.m_fMaxTrafficSpeed, (*Timer_GetTimeStep()), &newSpeed))
		AutoPilot_ModifySpeed(&VEH(pVehicle)->AutoPilot, newSpeed);
}

void CarCtrl_SlowCarDownForPedsSectorList(CPtrList *lst, CVehicle* pVehicle, float x_inf, float y_inf, float x_sup, float y_sup, float* pSpeed, float curSpeed)
{
	float frontOffset = EntityColModel(pVehicle)->boundingBox.max.y;
	float frontSafe = frontOffset + SAFE_DISTANCE_TO_PED;
	for (CPtrNode* pNode = lst->first; pNode != nil; pNode = pNode->next){
		CPed* pPed = (CPed*)pNode->item;
		if (ENT(pPed)->m_scanCode == World_GetCurrentScanCode())
			continue;
		if (!ENT(pPed)->bUsesCollision)
			continue;
		ENT(pPed)->m_scanCode = World_GetCurrentScanCode();
		CVector vecPedPos = EntityPos(pPed);
		if (vecPedPos.x < x_inf || vecPedPos.x > x_sup)
			continue;
		if (vecPedPos.y < y_inf || vecPedPos.y > y_sup)
			continue;
		if (ABS(vecPedPos.z - MAT(pVehicle)->pz) >= 4.0f)
			continue;
		CVector vecToPed = VSub(vecPedPos, EntityPos(pVehicle));
		float dotDirection = VDot(Forward(pVehicle), vecToPed);
		float dotVelocity = VDot(Forward(pVehicle), MOVESPEED(pVehicle));
		if (dotDirection <= frontOffset) /* If already run him over, don't care */
			continue;
		float distanceUntilHit = dotDirection - frontOffset;
		float movementTowardsPedPerSecond = GAME_SPEED_TO_METERS_PER_SECOND * dotVelocity;
		if (4 * movementTowardsPedPerSecond <= distanceUntilHit)
			/* If car isn't projected to hit a ped in 4 seconds, don't care */
			continue;
		float sidewaysDistance = ABS(VDot(Right(pVehicle), vecToPed)); // rouz edit (ChatGPT)
		float sideLength = EntityColModel(pVehicle)->boundingBox.max.x;
		if (VEH(pVehicle)->m_vehType == VEHICLE_TYPE_BIKE)
			sideLength *= 1.6f;
		if (sideLength + 0.5f < sidewaysDistance)
			/* If car is far enough taking side into account, don't care */
			continue;
		if ((ENT(pPed)->m_type == ENTITY_TYPE_PED)){ /* ...how can it not be? */
			if (PED(pPed)->m_nPedState != PED_STEP_AWAY && PED(pPed)->m_nPedState != PED_DIVE_AWAY){
				if (distanceUntilHit < movementTowardsPedPerSecond){
					/* Very close. Time to evade. */
					// Delegate the choice of the evasion to the C implementation
					if (ENT(pVehicle)->m_modelIndex == MI_RCBANDIT){
						if (dotVelocity * GAME_SPEED_TO_METERS_PER_SECOND / 2 > distanceUntilHit)
							Ped_SetEvasiveStep(pPed, (CEntity*)pVehicle, 0);
					}else{
						int evasion = CarCtrl_PedEvasion(dotVelocity, sideLength, sidewaysDistance);
						if (evasion == CARCTRL_EVADE_STEP)
							Ped_SetEvasiveStep(pPed, (CEntity*)pVehicle, 0);
						else if (evasion == CARCTRL_EVADE_DIVE)
							Ped_SetEvasiveDive(pPed, (CEntity*)pVehicle, 0);
					}
				}else{
					/* Relatively safe but annoying. */
					if (ENT(pVehicle)->m_status == STATUS_PLAYER &&
					  PED(pPed)->m_nPedState != PED_FLEE_ENTITY &&
					  PED(pPed)->CharCreatedBy == RANDOM_CHAR){
						float angleCarToPed = General_GetRadianAngleBetweenPoints(
							MAT(pVehicle)->px, MAT(pVehicle)->py,
							MAT(pPed)->px, MAT(pPed)->py
						);
						angleCarToPed = General_LimitRadianAngle(angleCarToPed);
						PED(pPed)->m_headingRate = General_LimitRadianAngle(PED(pPed)->m_headingRate);
						// Delegate the angle to the C implementation
						float visibilityAngle = CarCtrl_PedVisibilityAngle(angleCarToPed, PED(pPed)->m_headingRate);
						if (visibilityAngle < HALFPI || VEH(pVehicle)->m_nCarHornTimer){
							/* if ped sees the danger or if car horn is on */
							Ped_SetFleeEntity((CEntity*)pPed, (CEntity*)pVehicle, 2000);
							PED(pPed)->bUsePedNodeSeek = false;
							Ped_SetMoveState((CEntity*)pPed, PEDMOVE_RUN);
						}
					}else{
						CPlayerPed* pPlayerPed = (CPlayerPed*)pPed;
						if (Ped_IsPlayer((CEntity*)pPlayerPed) && dotDirection < frontSafe &&
						  Ped_IsPedInControl((CEntity*)pPlayerPed) &&
						  PlayerPed_GetMoveSpeed(pPlayerPed) < 1.0f && !PED(pPlayerPed)->bIsLooking &&
						  (*Timer_GetTimeInMilliseconds()) > PED(pPlayerPed)->m_lookTimer) {
							PlayerPed_AnnoyPlayerPed((CPed*)pPlayerPed, false);
							Ped_SetLookFlagEntity((CPed*)pPlayerPed, (CEntity*)pVehicle, true, false);
							Ped_SetLookTimer((CPed*)pPlayerPed, 1500);
							if ((&PED(pPlayerPed)->m_weapons[PED(pPlayerPed)->m_currentWeapon])->m_eWeaponType == WEAPONTYPE_UNARMED ||
								(&PED(pPlayerPed)->m_weapons[PED(pPlayerPed)->m_currentWeapon])->m_eWeaponType == WEAPONTYPE_BASEBALLBAT ||
								(&PED(pPlayerPed)->m_weapons[PED(pPlayerPed)->m_currentWeapon])->m_eWeaponType == WEAPONTYPE_COLT45 ||
								(&PED(pPlayerPed)->m_weapons[PED(pPlayerPed)->m_currentWeapon])->m_eWeaponType == WEAPONTYPE_UZI) {
								PED(pPlayerPed)->bShakeFist = true;
							}
						}
					}
				}
			}
		}
		/* Ped stuff done. Now vehicle stuff. */
		if (distanceUntilHit < 10.0f){
			if (VEH(pVehicle)->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS ||
			  VEH(pVehicle)->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_SLOW_DOWN_FOR_CARS){
				// Delegate the slowing down for the ped to the C implementation
				*pSpeed = CarCtrl_PedSlowdownSpeed(*pSpeed, distanceUntilHit, curSpeed);
				VEH(pVehicle)->AutoPilot.m_bSlowedDownBecauseOfPeds = true;
				if (distanceUntilHit < 2.0f){
					VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_WAIT;
					VEH(pVehicle)->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + 3000;
				}
			}
		}
	}
}

void CarCtrl_SlowCarDownForCarsSectorList(CPtrList *lst, CVehicle* pVehicle, float x_inf, float y_inf, float x_sup, float y_sup, float* pSpeed, float curSpeed)
{
	for (CPtrNode* pNode = lst->first; pNode != nil; pNode = pNode->next){
		CVehicle* pTestVehicle = (CVehicle*)pNode->item;
		if (pVehicle == pTestVehicle)
			continue;
		if (ENT(pTestVehicle)->m_scanCode == World_GetCurrentScanCode())
			continue;
		if (!ENT(pTestVehicle)->bUsesCollision)
			continue;
		ENT(pTestVehicle)->m_scanCode = World_GetCurrentScanCode();
		CVector boundCenter = BoundCentre(pTestVehicle);
		if (boundCenter.x < x_inf || boundCenter.x > x_sup)
			continue;
		if (boundCenter.y < y_inf || boundCenter.y > y_sup)
			continue;
		if (General_AbsDiffBelow(boundCenter.z, MAT(pVehicle)->pz, 5.0f))
			CarCtrl_SlowCarDownForOtherCar((CEntity*)pTestVehicle, pVehicle, pSpeed, curSpeed);
	}
}

void CarCtrl_SlowCarDownForOtherCar(CEntity* pOtherEntity, CVehicle* pVehicle, float* pSpeed, float curSpeed)
{
	CVector forwardA = Forward(pVehicle);
	// The CVector2D copy is normalised and discarded, as in the original
	if (D2(VSub(EntityPos(pOtherEntity), EntityPos(pVehicle)), forwardA) < 0.0f)
		return;
	CVector forwardB = Forward(pOtherEntity);
	forwardA.z = forwardB.z = 0.0f;
	CVehicle* pOtherVehicle = (CVehicle*)pOtherEntity;
	/* why is the argument CEntity if it's always CVehicle anyway and is casted? */
	float speedOtherX = GAME_SPEED_TO_CARAI_SPEED * MOVESPEED(pOtherVehicle).x;
	float speedOtherY = GAME_SPEED_TO_CARAI_SPEED * MOVESPEED(pOtherVehicle).y;
	float projectionX = speedOtherX - forwardA.x * curSpeed;
	float projectionY = speedOtherY - forwardA.y * curSpeed;
	float proximityA = CarCtrl_TestCollisionBetween2MovingRects(pOtherVehicle, pVehicle, projectionX, projectionY, &forwardA, &forwardB, 0);
	float proximityB = CarCtrl_TestCollisionBetween2MovingRects(pVehicle, pOtherVehicle, -projectionX, -projectionY, &forwardB, &forwardA, 1);
	float minProximity = Min(proximityA, proximityB);
	// Delegate the slowing down to the C implementation
	bool slowedForCar;
	minProximity = CarCtrl_SlowForProximity(minProximity, curSpeed, pSpeed, &slowedForCar);
	if (slowedForCar)
		VEH(pVehicle)->AutoPilot.m_bSlowedDownBecauseOfCars = true;
	if (minProximity >= 0.0f && minProximity < 0.5f && (ENT(pOtherEntity)->m_type == ENTITY_TYPE_VEHICLE) &&
	  (*Timer_GetTimeInMilliseconds()) - VEH(pVehicle)->AutoPilot.m_nTimeToStartMission > 15000 &&
	  (*Timer_GetTimeInMilliseconds()) - VEH(pOtherVehicle)->AutoPilot.m_nTimeToStartMission > 15000){
		/* If cars are standing for 15 seconds, annoy one of them and make avoid cars. */
		if (pOtherEntity != (CEntity*)FindPlayerVehicle() &&
		  D2(Forward(pVehicle), Forward(pOtherVehicle)) < -0.5f &&
		  pVehicle < pOtherVehicle){ /* that comparasion though... */
			// Delegate the speed of the released car to the C implementation
			*pSpeed = CarCtrl_ReleasedSpeed(*pSpeed, curSpeed);
			if (ENT(pVehicle)->m_status == STATUS_SIMPLE){
				ENT(pVehicle)->m_status = STATUS_PHYSICS;
				CarCtrl_SwitchVehicleToRealPhysics(pVehicle);
			}
			VEH(pVehicle)->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
			VEH(pVehicle)->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + 1000;
		}
	}
}

float CarCtrl_TestCollisionBetween2MovingRects(CVehicle* pVehicleA, CVehicle* pVehicleB, float projectionX, float projectionY, CVector* pForwardA, CVector* pForwardB, uint8 id)
{
	CVector2D vecBToA = V2Of(VSub(EntityPos(pVehicleA), EntityPos(pVehicleB)));
	float lenB = EntityColModel(pVehicleB)->boundingBox.max.y;
	float widthB = EntityColModel(pVehicleB)->boundingBox.max.x;
	float backLenB = -EntityColModel(pVehicleB)->boundingBox.min.y;
	float lenA = EntityColModel(pVehicleA)->boundingBox.max.y;
	float widthA = EntityColModel(pVehicleA)->boundingBox.max.x;
	float backLenA = -EntityColModel(pVehicleA)->boundingBox.min.y;
	float proximity = 1.0f;
	float fullWidthB = 2.0f * widthB;
	float fullLenB = lenB + backLenB;
	for (int i = 0; i < 4; i++){
		float testedOffsetX = 0.0f;
		float testedOffsetY = 0.0f;
		// Delegate the offset of the corner to the C implementation
		CarCtrl_CornerOffset(i, vecBToA.x, vecBToA.y, widthA, lenA, backLenA, pForwardB->x, pForwardB->y, &testedOffsetX, &testedOffsetY);
		/* Testing width collision */
		float baseWidthProximity;
		float fullWidthProximity;
		float widthDistance = testedOffsetX * pForwardA->y - testedOffsetY * pForwardA->x;
		float widthProjection = projectionX * pForwardA->y - projectionY * pForwardA->x;
		// Delegate the test of the slab to the C implementation
		CarCtrl_SlabProximity(widthDistance, widthProjection, widthB, widthB, fullWidthB, &baseWidthProximity, &fullWidthProximity);
		/* Testing length collision */
		float baseLengthProximity;
		float fullLengthProximity;
		float lenDistance = testedOffsetX * pForwardA->x + testedOffsetY * pForwardA->y;
		float lenProjection = projectionX * pForwardA->x + projectionY * pForwardA->y;
		CarCtrl_SlabProximity(lenDistance, lenProjection, lenB, backLenB, fullLenB, &baseLengthProximity, &fullLengthProximity);
		// Delegate the combination of the proximities to the C implementation
		proximity = CarCtrl_CombineProximity(proximity, baseWidthProximity, fullWidthProximity, baseLengthProximity, fullLengthProximity);
	}
	return proximity;
}

float CarCtrl_FindAngleToWeaveThroughTraffic(CVehicle* pVehicle, CPhysical* pTarget, float angleToTarget, float angleForward)
{
	// Delegate the distance to scan to the C implementation
	float distanceToTest = CarCtrl_WeaveScanDistance(VMag2D(MOVESPEED(pVehicle)));
	float left = MAT(pVehicle)->px - distanceToTest;
	float right = MAT(pVehicle)->px + distanceToTest;
	float top = MAT(pVehicle)->py - distanceToTest;
	float bottom = MAT(pVehicle)->py + distanceToTest;
	// Delegate the range of sectors to the C implementation
	int xstart, xend, ystart, yend;
	World_ClampSectorRange(World_GetSectorIndexX(left), World_GetSectorIndexX(right), NUMSECTORS_X, &xstart, &xend);
	World_ClampSectorRange(World_GetSectorIndexY(top), World_GetSectorIndexY(bottom), NUMSECTORS_Y, &ystart, &yend);
	assert(xstart <= xend);
	assert(ystart <= yend);

	float angleToWeaveLeft = angleToTarget;
	float angleToWeaveRight = angleToTarget;

	World_AdvanceCurrentScanCode();

	float angleToWeaveLeftLastIteration = -9999.9f;
	float angleToWeaveRightLastIteration = -9999.9f;

	while (angleToWeaveLeft != angleToWeaveLeftLastIteration ||
		   angleToWeaveRight != angleToWeaveRightLastIteration){
		angleToWeaveLeftLastIteration = angleToWeaveLeft;
		angleToWeaveRightLastIteration = angleToWeaveRight;
		for (int y = ystart; y <= yend; y++) {
			for (int x = xstart; x <= xend; x++) {
				CSector* s = World_GetSector(x, y);
				CarCtrl_WeaveThroughCarsSectorList(&s->m_lists[ENTITYLIST_VEHICLES], pVehicle, pTarget,
					left, top, right, bottom, &angleToWeaveLeft, &angleToWeaveRight);
				CarCtrl_WeaveThroughCarsSectorList(&s->m_lists[ENTITYLIST_VEHICLES_OVERLAP], pVehicle, pTarget,
					left, top, right, bottom, &angleToWeaveLeft, &angleToWeaveRight);
				CarCtrl_WeaveThroughPedsSectorList(&s->m_lists[ENTITYLIST_PEDS], pVehicle, pTarget,
					left, top, right, bottom, &angleToWeaveLeft, &angleToWeaveRight);
				CarCtrl_WeaveThroughPedsSectorList(&s->m_lists[ENTITYLIST_PEDS_OVERLAP], pVehicle, pTarget,
					left, top, right, bottom, &angleToWeaveLeft, &angleToWeaveRight);
				CarCtrl_WeaveThroughObjectsSectorList(&s->m_lists[ENTITYLIST_OBJECTS], pVehicle,
					left, top, right, bottom, &angleToWeaveLeft, &angleToWeaveRight);
				CarCtrl_WeaveThroughObjectsSectorList(&s->m_lists[ENTITYLIST_OBJECTS_OVERLAP], pVehicle,
					left, top, right, bottom, &angleToWeaveLeft, &angleToWeaveRight);
			}
		}
	}
	// Delegate the choice of the angle to the C implementation
	return CarCtrl_PickWeaveAngle(angleForward, angleToTarget, angleToWeaveLeft, angleToWeaveRight);
}

void CarCtrl_WeaveThroughCarsSectorList(CPtrList *lst, CVehicle* pVehicle, CPhysical* pTarget, float x_inf, float y_inf, float x_sup, float y_sup, float* pAngleToWeaveLeft, float* pAngleToWeaveRight)
{
	for (CPtrNode* pNode = lst->first; pNode != nil; pNode = pNode->next) {
		CVehicle* pTestVehicle = (CVehicle*)pNode->item;
		if (ENT(pTestVehicle)->m_scanCode == World_GetCurrentScanCode())
			continue;
		if (!ENT(pTestVehicle)->bUsesCollision)
			continue;
		if ((CPhysical*)pTestVehicle == pTarget)
			continue;
		ENT(pTestVehicle)->m_scanCode = World_GetCurrentScanCode();
		if (BoundCentre(pTestVehicle).x < x_inf || BoundCentre(pTestVehicle).x > x_sup)
			continue;
		if (BoundCentre(pTestVehicle).y < y_inf || BoundCentre(pTestVehicle).y > y_sup)
			continue;
		if (CarCtrl_TooFarVertically(MAT(pTestVehicle)->pz - MAT(pVehicle)->pz, VEHICLE_HEIGHT_DIFF_TO_CONSIDER_WEAVING))
			continue;
		if (pTestVehicle != pVehicle && (!VEH(pVehicle)->bPartOfConvoy || !VEH(pTestVehicle)->bPartOfConvoy))
			CarCtrl_WeaveForOtherCar((CEntity*)pTestVehicle, pVehicle, pAngleToWeaveLeft, pAngleToWeaveRight);
	}
}

void CarCtrl_WeaveForOtherCar(CEntity* pOtherEntity, CVehicle* pVehicle, float* pAngleToWeaveLeft, float* pAngleToWeaveRight)
{
	CVehicle* pOtherCar = (CVehicle*)pOtherEntity;
	if (VEH(pVehicle)->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_CLOSE && pOtherEntity == (CEntity*)FindPlayerVehicle())
		return;
	if (VEH(pVehicle)->AutoPilot.m_nCarMission == MISSION_RAMCAR_CLOSE && pOtherEntity == (CEntity*)VEH(pVehicle)->AutoPilot.m_pTargetCar)
		return;
	CVector2D vecDiff = V2Of(VSub(EntityPos(pOtherCar), EntityPos(pVehicle)));
	float angleBetweenVehicles = General_GetATanOfXY(vecDiff.x, vecDiff.y);
	float distance = V2Mag(vecDiff);
	if (distance < 1.0f)
		return;
	// Delegate the test for the reach to the C implementation
	if (CarCtrl_WeaveOutOfReach(D2(VSub(MOVESPEED(pVehicle), MOVESPEED(pOtherCar)), V3Of2(vecDiff, 0.0f)),
		EntityColModel(pOtherCar)->boundingSphere.radius, EntityColModel(pVehicle)->boundingSphere.radius, distance))
		return;
	// Delegate the angle of the normalised forward direction to the C implementation
	float forwardAngle = CarCtrl_ForwardAngle(MAT(pVehicle)->fx, MAT(pVehicle)->fy);
	float angleDiff = angleBetweenVehicles - forwardAngle;
	// Delegate the angle to evade to the C implementation
	float lengthToEvade = CarCtrl_WeaveLengthToEvade(angleDiff, EntityColModel(pOtherCar)->boundingBox.max.y, EntityColModel(pOtherCar)->boundingBox.max.x,
		EntityColModel(pVehicle)->boundingBox.max.x, distance, WIDTH_COEF_TO_WEAVE_SAFELY);
	// Delegate the update of the angles to weave to the C implementation
	CarCtrl_ApplyWeaveAngles(angleBetweenVehicles, lengthToEvade, pAngleToWeaveLeft, pAngleToWeaveRight);
}

void CarCtrl_WeaveThroughPedsSectorList(CPtrList *lst, CVehicle* pVehicle, CPhysical* pTarget, float x_inf, float y_inf, float x_sup, float y_sup, float* pAngleToWeaveLeft, float* pAngleToWeaveRight)
{
	for (CPtrNode* pNode = lst->first; pNode != nil; pNode = pNode->next) {
		CPed* pPed = (CPed*)pNode->item;
		if (ENT(pPed)->m_scanCode == World_GetCurrentScanCode())
			continue;
		if (!ENT(pPed)->bUsesCollision)
			continue;
		if ((CPhysical*)pPed == pTarget)
			continue;
		ENT(pPed)->m_scanCode = World_GetCurrentScanCode();
		if (MAT(pPed)->px < x_inf || MAT(pPed)->px > x_sup)
			continue;
		if (MAT(pPed)->py < y_inf || MAT(pPed)->py > y_sup)
			continue;
		if (CarCtrl_TooFarVertically(MAT(pPed)->pz - MAT(pVehicle)->pz, PED_HEIGHT_DIFF_TO_CONSIDER_WEAVING))
			continue;
		if (PED(pPed)->m_pCurSurface != (CEntity*)pVehicle && PED(pPed)->m_attachedTo != (CEntity*)pVehicle)
			CarCtrl_WeaveForPed((CEntity*)pPed, pVehicle, pAngleToWeaveLeft, pAngleToWeaveRight);
	}

}
void CarCtrl_WeaveForPed(CEntity* pOtherEntity, CVehicle* pVehicle, float* pAngleToWeaveLeft, float* pAngleToWeaveRight)
{
	if (VEH(pVehicle)->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_CLOSE && pOtherEntity == (CEntity*)FindPlayerPed())
		return;
	CPed* pPed = (CPed*)pOtherEntity;
	CVector2D vecDiff = V2Of(VSub(EntityPos(pPed), EntityPos(pVehicle)));
	float angleBetweenVehicleAndPed = General_GetATanOfXY(vecDiff.x, vecDiff.y);
	float distance = V2Mag(vecDiff);
	float lengthToEvade = (WIDTH_COEF_TO_WEAVE_SAFELY * 2 * EntityColModel(pVehicle)->boundingBox.max.x + PED_WIDTH_TO_WEAVE) / distance;
	// Delegate the update of the angles to weave to the C implementation
	CarCtrl_ApplyWeaveAngles(angleBetweenVehicleAndPed, lengthToEvade, pAngleToWeaveLeft, pAngleToWeaveRight);
}

void CarCtrl_WeaveThroughObjectsSectorList(CPtrList *lst, CVehicle* pVehicle, float x_inf, float y_inf, float x_sup, float y_sup, float* pAngleToWeaveLeft, float* pAngleToWeaveRight)
{
	for (CPtrNode* pNode = lst->first; pNode != nil; pNode = pNode->next) {
		CObject* pObject = (CObject*)pNode->item;
		if (ENT(pObject)->m_scanCode == World_GetCurrentScanCode())
			continue;
		if (!ENT(pObject)->bUsesCollision)
			continue;
		ENT(pObject)->m_scanCode = World_GetCurrentScanCode();
		if (MAT(pObject)->px < x_inf || MAT(pObject)->px > x_sup)
			continue;
		if (MAT(pObject)->py < y_inf || MAT(pObject)->py > y_sup)
			continue;
		if (CarCtrl_TooFarVertically(MAT(pObject)->pz - MAT(pVehicle)->pz, OBJECT_HEIGHT_DIFF_TO_CONSIDER_WEAVING))
			continue;
		if (MAT(pObject)->uz > 0.9f) // rouz edit (ChatGPT)
			CarCtrl_WeaveForObject((CEntity*)pObject, pVehicle, pAngleToWeaveLeft, pAngleToWeaveRight);
	}
}

void CarCtrl_WeaveForObject(CEntity* pOtherEntity, CVehicle* pVehicle, float* pAngleToWeaveLeft, float* pAngleToWeaveRight)
{
	float rightCoef;
	float forwardCoef;
	if (ENT(pOtherEntity)->m_modelIndex == MI_TRAFFICLIGHTS){
		rightCoef = 2.957f;
		forwardCoef = 0.147f;
	}else if (ENT(pOtherEntity)->m_modelIndex == MI_SINGLESTREETLIGHTS1){
		rightCoef = 0.744f;
		forwardCoef = 0.0f;
	}else if (ENT(pOtherEntity)->m_modelIndex == MI_SINGLESTREETLIGHTS2){
		rightCoef = 0.043f;
		forwardCoef = 0.0f;
	}else if (ENT(pOtherEntity)->m_modelIndex == MI_SINGLESTREETLIGHTS3){
		rightCoef = 1.143f;
		forwardCoef = 0.145f;
	}else if (ENT(pOtherEntity)->m_modelIndex == MI_DOUBLESTREETLIGHTS){
		rightCoef = 0.0f;
		forwardCoef = -0.048f;
	}else if (IsTreeModel(ENT(pOtherEntity)->m_modelIndex)){
		rightCoef = 0.0f;
		forwardCoef = 0.0f;
	}else if (ENT(pOtherEntity)->m_modelIndex == MI_STREETLAMP1 || ENT(pOtherEntity)->m_modelIndex == MI_STREETLAMP2){
		rightCoef = 0.0f;
		forwardCoef = 0.0f;
	}else
		return;
	CObject* pObject = (CObject*)pOtherEntity;
	CVector2D vecDiff = V2Of(VSub(VAdd(EntityPos(pObject), VAdd(VScale(Right(pObject), rightCoef), VScale(Forward(pObject), forwardCoef))), // rouz edit (ChatGPT)
		EntityPos(pVehicle)));
	float angleBetweenVehicleAndObject = General_GetATanOfXY(vecDiff.x, vecDiff.y);
	float distance = V2Mag(vecDiff);
	float lengthToEvade = (WIDTH_COEF_TO_WEAVE_SAFELY * 2 * EntityColModel(pVehicle)->boundingBox.max.x + OBJECT_WIDTH_TO_WEAVE) / distance;
	// Delegate the update of the angles to weave to the C implementation
	CarCtrl_ApplyWeaveAngles(angleBetweenVehicleAndObject, lengthToEvade, pAngleToWeaveLeft, pAngleToWeaveRight);
}

bool CarCtrl_PickNextNodeAccordingStrategy(CVehicle* pVehicle)
{
	VEH(pVehicle)->AutoPilot.m_nCruiseSpeedMultiplierType = ThePaths.m_pathNodes[VEH(pVehicle)->AutoPilot.m_nNextRouteNode].speedLimit;
	switch (VEH(pVehicle)->AutoPilot.m_nCarMission){
	case MISSION_RAMPLAYER_FARAWAY:
	case MISSION_BLOCKPLAYER_FARAWAY:
		CarCtrl_PickNextNodeToChaseCar(pVehicle,
			PlayerCoors().x,
			PlayerCoors().y,
#ifdef FIX_PATHFIND_BUG
			PlayerCoors().z,
#endif
			FindPlayerVehicle());
		return false;
	case MISSION_GOTOCOORDS:
	case MISSION_GOTOCOORDS_ACCURATE:
		return CarCtrl_PickNextNodeToFollowPath(pVehicle);
	case MISSION_RAMCAR_FARAWAY:
	case MISSION_BLOCKCAR_FARAWAY:
		CarCtrl_PickNextNodeToChaseCar(pVehicle,
			MAT(VEH(pVehicle)->AutoPilot.m_pTargetCar)->px,
			MAT(VEH(pVehicle)->AutoPilot.m_pTargetCar)->py,
#ifdef FIX_PATHFIND_BUG
			MAT(VEH(pVehicle)->AutoPilot.m_pTargetCar)->pz,
#endif
			VEH(pVehicle)->AutoPilot.m_pTargetCar);
		return false;
	default:
		CarCtrl_PickNextNodeRandomly(pVehicle);
		if (PathFind_GetNode(VEH(pVehicle)->AutoPilot.m_nNextRouteNode)->bOnlySmallBoats && CarCtrl_BoatWithTallMast(ENT(pVehicle)->m_modelIndex))
			VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = 0;
		return false;
	}
}

void CarCtrl_PickNextNodeRandomly(CVehicle* pVehicle)
{
	if (VEH(pVehicle)->m_nRouteSeed)
		General_SetRandomSeed(VEH(pVehicle)->m_nRouteSeed);
	int32 prevNode = VEH(pVehicle)->AutoPilot.m_nCurrentRouteNode;
	int32 curNode = VEH(pVehicle)->AutoPilot.m_nNextRouteNode;
	uint8 totalLinks = ThePaths.m_pathNodes[curNode].numLinks;
	CCarPathLinkData* pCurLink = &ThePaths.m_carPathLinks[VEH(pVehicle)->AutoPilot.m_nNextPathNodeInfo];
	// Delegate the lanes and the allowed directions to the C implementation
	int lanesOnCurrentPath;
	bool isOnOneWayRoad;
	CarCtrl_LinkLanes(pCurLink->pathNodeIndex == curNode, pCurLink->numLeftLanes, pCurLink->numRightLanes, &lanesOnCurrentPath, &isOnOneWayRoad);
	uint8 allowedDirections = CarCtrl_AllowedDirections(VEH(pVehicle)->AutoPilot.m_nNextLane, lanesOnCurrentPath);
	int attempt;
	VEH(pVehicle)->AutoPilot.m_nPrevRouteNode = VEH(pVehicle)->AutoPilot.m_nCurrentRouteNode;
	VEH(pVehicle)->AutoPilot.m_nCurrentRouteNode = VEH(pVehicle)->AutoPilot.m_nNextRouteNode;
	CPathNodeData* pPrevPathNode = &ThePaths.m_pathNodes[prevNode];
	CPathNodeData* pCurPathNode = &ThePaths.m_pathNodes[curNode];
	int16 nextLink;
	CCarPathLinkData* pNextLink;
	CPathNodeData* pNextPathNode;
	bool goingAgainstOneWayRoad;
	bool nextNodeIsOneWayRoad;
	uint8 direction;
	for(attempt = 0; attempt < ATTEMPTS_TO_FIND_NEXT_NODE; attempt++){
		if (attempt != 0){
			if (VEH(pVehicle)->AutoPilot.m_nNextRouteNode != prevNode){
				if (direction & allowedDirections){
					pNextPathNode = &ThePaths.m_pathNodes[VEH(pVehicle)->AutoPilot.m_nNextRouteNode];
					// Delegate the test of the node to the C implementation
					if (CarCtrl_NextNodeAcceptable(pNextPathNode->bDeadEnd, pPrevPathNode->bDeadEnd, pNextPathNode->bDisabled, pPrevPathNode->bDisabled,
						pNextPathNode->bBetweenLevels, pPrevPathNode->bBetweenLevels, VEH(pVehicle)->AutoPilot.m_bStayInCurrentLevel, goingAgainstOneWayRoad, isOnOneWayRoad, nextNodeIsOneWayRoad))
						break;
				}
			}
		}
		nextLink = General_GetRandomNumber() % totalLinks;
		VEH(pVehicle)->AutoPilot.m_nNextRouteNode = ConnectedNode(nextLink + pCurPathNode->firstLink);
		direction = CarCtrl_FindPathDirection(prevNode, curNode, VEH(pVehicle)->AutoPilot.m_nNextRouteNode);
		pNextLink = &ThePaths.m_carPathLinks[ThePaths.m_carPathConnections[nextLink + pCurPathNode->firstLink]];
		// Delegate the flags of the road to the C implementation
		CarCtrl_LinkOneWayFlags(pNextLink->pathNodeIndex == curNode, pNextLink->numLeftLanes, pNextLink->numRightLanes, &goingAgainstOneWayRoad, &nextNodeIsOneWayRoad);
	}
	if (attempt >= ATTEMPTS_TO_FIND_NEXT_NODE) {
		/* If we failed 15 times, then remove dead end, one way road and current lane limitations */
		for (attempt = 0; attempt < ATTEMPTS_TO_FIND_NEXT_NODE; attempt++) {
			if (attempt != 0) {
				if (VEH(pVehicle)->AutoPilot.m_nNextRouteNode != prevNode) {
					pNextPathNode = &ThePaths.m_pathNodes[VEH(pVehicle)->AutoPilot.m_nNextRouteNode];
					// Delegate the test of the node to the C implementation
					if (CarCtrl_NextNodeAcceptableRelaxed(pNextPathNode->bDisabled, pPrevPathNode->bDisabled, pNextPathNode->bBetweenLevels, pPrevPathNode->bBetweenLevels,
						VEH(pVehicle)->AutoPilot.m_bStayInCurrentLevel, goingAgainstOneWayRoad))
						break;
				}
			}
			nextLink = General_GetRandomNumber() % totalLinks;
			VEH(pVehicle)->AutoPilot.m_nNextRouteNode = ConnectedNode(nextLink + pCurPathNode->firstLink);
			pNextLink = &ThePaths.m_carPathLinks[ThePaths.m_carPathConnections[nextLink + pCurPathNode->firstLink]];
			{
				bool unusedOneWayRoad;
				CarCtrl_LinkOneWayFlags(pNextLink->pathNodeIndex == curNode, pNextLink->numLeftLanes, pNextLink->numRightLanes, &goingAgainstOneWayRoad, &unusedOneWayRoad);
			}
		}
	}
	if (attempt >= ATTEMPTS_TO_FIND_NEXT_NODE) {
		/* If we failed again, remove no U-turn limitation and remove randomness */
		for (nextLink = 0; nextLink < totalLinks; nextLink++) {
			VEH(pVehicle)->AutoPilot.m_nNextRouteNode = ConnectedNode(nextLink + pCurPathNode->firstLink);
			pNextLink = &ThePaths.m_carPathLinks[ThePaths.m_carPathConnections[nextLink + pCurPathNode->firstLink]];
			{
				bool unusedOneWayRoad;
				CarCtrl_LinkOneWayFlags(pNextLink->pathNodeIndex == curNode, pNextLink->numLeftLanes, pNextLink->numRightLanes, &goingAgainstOneWayRoad, &unusedOneWayRoad);
			}
			if (!goingAgainstOneWayRoad) {
				pNextPathNode = &ThePaths.m_pathNodes[VEH(pVehicle)->AutoPilot.m_nNextRouteNode];
				if ((!pNextPathNode->bDisabled || pPrevPathNode->bDisabled) &&
					(!pNextPathNode->bBetweenLevels || pPrevPathNode->bBetweenLevels || !VEH(pVehicle)->AutoPilot.m_bStayInCurrentLevel))
					/* Nice way to exit loop but this will fail because this is used for indexing! */
					nextLink = 1000;
			}
		}
		if (nextLink < 999)
			/* If everything else failed, turn vehicle around */
			VEH(pVehicle)->AutoPilot.m_nNextRouteNode = prevNode;
	}
	pNextPathNode = &ThePaths.m_pathNodes[VEH(pVehicle)->AutoPilot.m_nNextRouteNode];
	pNextLink = &ThePaths.m_carPathLinks[ThePaths.m_carPathConnections[nextLink + pCurPathNode->firstLink]];
	if (prevNode == VEH(pVehicle)->AutoPilot.m_nNextRouteNode){
		/* We can no longer shift vehicle without physics if we have to turn it around. */
		ENT(pVehicle)->m_status = STATUS_PHYSICS;
		CarCtrl_SwitchVehicleToRealPhysics(pVehicle);
	}
	VEH(pVehicle)->AutoPilot.m_nTimeEnteredCurve += VEH(pVehicle)->AutoPilot.m_nTimeToSpendOnCurrentCurve;
	VEH(pVehicle)->AutoPilot.m_nPreviousPathNodeInfo = VEH(pVehicle)->AutoPilot.m_nCurrentPathNodeInfo;
	VEH(pVehicle)->AutoPilot.m_nCurrentPathNodeInfo = VEH(pVehicle)->AutoPilot.m_nNextPathNodeInfo;
	VEH(pVehicle)->AutoPilot.m_nPreviousDirection = VEH(pVehicle)->AutoPilot.m_nCurrentDirection;
	VEH(pVehicle)->AutoPilot.m_nCurrentDirection = VEH(pVehicle)->AutoPilot.m_nNextDirection;
	VEH(pVehicle)->AutoPilot.m_nCurrentLane = VEH(pVehicle)->AutoPilot.m_nNextLane;
	VEH(pVehicle)->AutoPilot.m_nNextPathNodeInfo = ThePaths.m_carPathConnections[nextLink + pCurPathNode->firstLink];
	int8 lanesOnNextNode;
	if (curNode >= VEH(pVehicle)->AutoPilot.m_nNextRouteNode){
		VEH(pVehicle)->AutoPilot.m_nNextDirection = 1;
		lanesOnNextNode = pNextLink->numLeftLanes;
	}else{
		VEH(pVehicle)->AutoPilot.m_nNextDirection = -1;
		lanesOnNextNode = pNextLink->numRightLanes;
	}
	float currentPathLinkForwardX = VEH(pVehicle)->AutoPilot.m_nCurrentDirection * LinkDirX(pCurLink);
	float nextPathLinkForwardX = VEH(pVehicle)->AutoPilot.m_nNextDirection * LinkDirX(pNextLink);
#ifdef FIX_BUGS
	float currentPathLinkForwardY = VEH(pVehicle)->AutoPilot.m_nCurrentDirection * LinkDirY(pCurLink);
	float nextPathLinkForwardY = VEH(pVehicle)->AutoPilot.m_nNextDirection * LinkDirY(pNextLink);
#endif
	// Work out the change of lane the car wants, the random numbers are drawn as before
	int laneChange = 0;
	if (lanesOnNextNode >= 0){
		if ((General_GetRandomNumber() & 0x600) == 0){
			/* 25% chance vehicle will try to switch lane */
			CVector2D dist = V2Of(VSub(NodePos(pNextPathNode), NodePos(pCurPathNode)));
			if (V2MagSqr(dist) >= SQR(14.0f)){
				if (General_GetRandomTrueFalse())
					laneChange = 1;
				else
					laneChange = -1;
			}
		}
	}
	// Delegate the choice of the lane to the C implementation
	VEH(pVehicle)->AutoPilot.m_nNextLane = CarCtrl_NextLane(VEH(pVehicle)->AutoPilot.m_nNextLane, VEH(pVehicle)->AutoPilot.m_nCurrentLane, lanesOnNextNode, laneChange);
	if (VEH(pVehicle)->AutoPilot.m_bStayInFastLane)
		VEH(pVehicle)->AutoPilot.m_nNextLane = 0;
	CVector positionOnCurrentLinkIncludingLane = V3(
		LinkX(pCurLink) + ((VEH(pVehicle)->AutoPilot.m_nCurrentLane + LinkOneWayLaneOffset(pCurLink)) * LANE_WIDTH)
#ifdef FIX_BUGS
		* currentPathLinkForwardY
#endif
		,LinkY(pCurLink) - ((VEH(pVehicle)->AutoPilot.m_nCurrentLane + LinkOneWayLaneOffset(pCurLink)) * LANE_WIDTH) * currentPathLinkForwardX,
		0.0f);
	CVector positionOnNextLinkIncludingLane = V3(
		LinkX(pNextLink) + ((VEH(pVehicle)->AutoPilot.m_nNextLane + LinkOneWayLaneOffset(pNextLink)) * LANE_WIDTH)
#ifdef FIX_BUGS
		* nextPathLinkForwardY
#endif
		,LinkY(pNextLink) - ((VEH(pVehicle)->AutoPilot.m_nNextLane + LinkOneWayLaneOffset(pNextLink)) * LANE_WIDTH) * nextPathLinkForwardX,
		0.0f);
	float directionCurrentLinkX = LinkDirX(pCurLink) * VEH(pVehicle)->AutoPilot.m_nCurrentDirection;
	float directionCurrentLinkY = LinkDirY(pCurLink) * VEH(pVehicle)->AutoPilot.m_nCurrentDirection;
	float directionNextLinkX = LinkDirX(pNextLink) * VEH(pVehicle)->AutoPilot.m_nNextDirection;
	float directionNextLinkY = LinkDirY(pNextLink) * VEH(pVehicle)->AutoPilot.m_nNextDirection;
	/* We want to make a path between two links that may not have the same forward directions a curve. */
	VEH(pVehicle)->AutoPilot.m_nTimeToSpendOnCurrentCurve = CarCtrl_CurveTime(Curves_CalcSpeedScaleFactor(
		CurvesV(positionOnCurrentLinkIncludingLane),
		CurvesV(positionOnNextLinkIncludingLane),
		directionCurrentLinkX,
		directionCurrentLinkY,
		directionNextLinkX,
		directionNextLinkY
	), VEH(pVehicle)->AutoPilot.m_fMaxTrafficSpeed);
	if (VEH(pVehicle)->AutoPilot.m_nTimeToSpendOnCurrentCurve < 10)
		/* Oh hey there Obbe */
		printf("fout\n");
	// Delegate the minimum time on the curve to the C implementation
	VEH(pVehicle)->AutoPilot.m_nTimeToSpendOnCurrentCurve = CarCtrl_MinCurveTime(VEH(pVehicle)->AutoPilot.m_nTimeToSpendOnCurrentCurve);
}

uint8 CarCtrl_FindPathDirection(int32 prevNode, int32 curNode, int32 nextNode)
{
	// Delegate the direction to the C implementation
	return CarCtrl_PathDirection(NodePos(&ThePaths.m_pathNodes[prevNode]).x, NodePos(&ThePaths.m_pathNodes[prevNode]).y,
		NodePos(&ThePaths.m_pathNodes[curNode]).x, NodePos(&ThePaths.m_pathNodes[curNode]).y,
		NodePos(&ThePaths.m_pathNodes[nextNode]).x, NodePos(&ThePaths.m_pathNodes[nextNode]).y);
}

#ifdef FIX_PATHFIND_BUG
void CarCtrl_PickNextNodeToChaseCar(CVehicle* pVehicle, float targetX, float targetY, float targetZ, CVehicle* pTarget)
#else
void CarCtrl_PickNextNodeToChaseCar(CVehicle* pVehicle, float targetX, float targetY, CVehicle* pTarget)
#endif
{
	if (VEH(pVehicle)->m_nRouteSeed)
		General_SetRandomSeed(VEH(pVehicle)->m_nRouteSeed);
	int prevNode = VEH(pVehicle)->AutoPilot.m_nCurrentRouteNode;
	int curNode = VEH(pVehicle)->AutoPilot.m_nNextRouteNode;
	CPathNodeData* pCurNode = &ThePaths.m_pathNodes[curNode];
	CPathNodeData* pTargetNode[2];
	int16 numNodes;
	float distanceToTargetNode;
	PF_DoPathSearch(0, NodePos(pCurNode), curNode,
#ifdef FIX_PATHFIND_BUG
		V3(targetX, targetY, targetZ),
#else
		V3(targetX, targetY, 0.0f),
#endif
		(CPathNode**)pTargetNode, &numNodes, 2, pVehicle, &distanceToTargetNode, 999999.9f, -1);

	int newNextNode;
	int nextLink;
	if (numNodes != 1 && numNodes != 2 || pTargetNode[0] == pCurNode){
		if (numNodes != 2 || pTargetNode[1] == pCurNode) {
			float currentAngle = General_GetATanOfXY(targetX - MAT(pVehicle)->px, targetY - MAT(pVehicle)->py);
			nextLink = 0;
			float lowestAngleChange = 10.0f;
			int numLinks = pCurNode->numLinks;
			newNextNode = 0;
			for (int i = 0; i < numLinks; i++) {
				int conNode = ConnectedNode(i + pCurNode->firstLink);
				if (conNode == prevNode && i > 1)
					continue;
				CPathNodeData* pTestNode = &ThePaths.m_pathNodes[conNode];
				// Delegate the angle to turn to the C implementation
				float angle = CarCtrl_LinkAngleChange(currentAngle, NodeX(pCurNode), NodeY(pCurNode), NodeX(pTestNode), NodeY(pTestNode));
				if (angle < lowestAngleChange) {
					lowestAngleChange = angle;
					newNextNode = conNode;
					nextLink = i;
				}
			}
		}
		else {
			nextLink = 0;
			newNextNode = (CPathNodeData*)pTargetNode[1] - ThePaths.m_pathNodes;
			for (int i = pCurNode->firstLink; ConnectedNode(i) != newNextNode; i++, nextLink++)
				;
		}
	}
	else {
		nextLink = 0;
		newNextNode = (CPathNodeData*)pTargetNode[0] - ThePaths.m_pathNodes;
		for (int i = pCurNode->firstLink; ConnectedNode(i) != newNextNode; i++, nextLink++)
			;
	}
	CPathNodeData* pNextPathNode = &ThePaths.m_pathNodes[VEH(pVehicle)->AutoPilot.m_nNextRouteNode];
	CCarPathLinkData* pNextLink = &ThePaths.m_carPathLinks[ThePaths.m_carPathConnections[nextLink + pCurNode->firstLink]];
	CCarPathLinkData* pCurLink = &ThePaths.m_carPathLinks[VEH(pVehicle)->AutoPilot.m_nNextPathNodeInfo];
	VEH(pVehicle)->AutoPilot.m_nPrevRouteNode = VEH(pVehicle)->AutoPilot.m_nCurrentRouteNode;
	VEH(pVehicle)->AutoPilot.m_nCurrentRouteNode = VEH(pVehicle)->AutoPilot.m_nNextRouteNode;
	VEH(pVehicle)->AutoPilot.m_nNextRouteNode = newNextNode;
	VEH(pVehicle)->AutoPilot.m_nTimeEnteredCurve += VEH(pVehicle)->AutoPilot.m_nTimeToSpendOnCurrentCurve;
	VEH(pVehicle)->AutoPilot.m_nPreviousPathNodeInfo = VEH(pVehicle)->AutoPilot.m_nCurrentPathNodeInfo;
	VEH(pVehicle)->AutoPilot.m_nCurrentPathNodeInfo = VEH(pVehicle)->AutoPilot.m_nNextPathNodeInfo;
	VEH(pVehicle)->AutoPilot.m_nPreviousDirection = VEH(pVehicle)->AutoPilot.m_nCurrentDirection;
	VEH(pVehicle)->AutoPilot.m_nCurrentDirection = VEH(pVehicle)->AutoPilot.m_nNextDirection;
	VEH(pVehicle)->AutoPilot.m_nCurrentLane = VEH(pVehicle)->AutoPilot.m_nNextLane;
	VEH(pVehicle)->AutoPilot.m_nNextPathNodeInfo = ThePaths.m_carPathConnections[nextLink + pCurNode->firstLink];
	int8 lanesOnNextNode;
	if (curNode >= VEH(pVehicle)->AutoPilot.m_nNextRouteNode) {
		VEH(pVehicle)->AutoPilot.m_nNextDirection = 1;
		lanesOnNextNode = pNextLink->numRightLanes;
	}
	else {
		VEH(pVehicle)->AutoPilot.m_nNextDirection = -1;
		lanesOnNextNode = pNextLink->numLeftLanes;
	}
	float currentPathLinkForwardX = VEH(pVehicle)->AutoPilot.m_nCurrentDirection * LinkDirX(pCurLink);
	float currentPathLinkForwardY = VEH(pVehicle)->AutoPilot.m_nCurrentDirection * LinkDirY(pCurLink);
	float nextPathLinkForwardX = VEH(pVehicle)->AutoPilot.m_nNextDirection * LinkDirX(pNextLink);
	float nextPathLinkForwardY = VEH(pVehicle)->AutoPilot.m_nNextDirection * LinkDirY(pNextLink);
	if (lanesOnNextNode >= 0) {
		CVector2D dist = V2Of(VSub(NodePos(pNextPathNode), NodePos(pCurNode)));
		if (V2MagSqr(dist) >= SQR(7.0f)){
			/* 25% chance vehicle will try to switch lane */
			/* No lane switching if following car from far away */
			/* ...although it's always one of those. */
			if ((General_GetRandomNumber() & 0x600) == 0 &&
			  VEH(pVehicle)->AutoPilot.m_nCarMission != MISSION_RAMPLAYER_FARAWAY &&
			  VEH(pVehicle)->AutoPilot.m_nCarMission != MISSION_BLOCKPLAYER_FARAWAY &&
			  VEH(pVehicle)->AutoPilot.m_nCarMission != MISSION_RAMCAR_FARAWAY &&
			  VEH(pVehicle)->AutoPilot.m_nCarMission != MISSION_BLOCKCAR_FARAWAY){
				if (General_GetRandomTrueFalse())
					VEH(pVehicle)->AutoPilot.m_nNextLane += 1;
				else
					VEH(pVehicle)->AutoPilot.m_nNextLane -= 1;
			}
		}
		// Delegate the limits of the lane to the C implementation
		VEH(pVehicle)->AutoPilot.m_nNextLane = CarCtrl_ClampNextLane(VEH(pVehicle)->AutoPilot.m_nNextLane, lanesOnNextNode);
	}
	else {
		VEH(pVehicle)->AutoPilot.m_nNextLane = VEH(pVehicle)->AutoPilot.m_nCurrentLane;
	}
	if (VEH(pVehicle)->AutoPilot.m_bStayInFastLane)
		VEH(pVehicle)->AutoPilot.m_nNextLane = 0;
	// Delegate the position in the lane to the C implementation
	float positionOnCurrentLinkIncludingLaneXY[2];
	CarCtrl_LanePosition(LinkX(pCurLink), LinkY(pCurLink), VEH(pVehicle)->AutoPilot.m_nCurrentLane + LinkOneWayLaneOffset(pCurLink),
		currentPathLinkForwardX, currentPathLinkForwardY, LANE_WIDTH, positionOnCurrentLinkIncludingLaneXY);
	CVector positionOnCurrentLinkIncludingLane = V3(positionOnCurrentLinkIncludingLaneXY[0], positionOnCurrentLinkIncludingLaneXY[1], 0.0f);
	// Delegate the position in the lane to the C implementation
	float positionOnNextLinkIncludingLaneXY[2];
	CarCtrl_LanePosition(LinkX(pNextLink), LinkY(pNextLink), VEH(pVehicle)->AutoPilot.m_nNextLane + LinkOneWayLaneOffset(pNextLink),
		nextPathLinkForwardX, nextPathLinkForwardY, LANE_WIDTH, positionOnNextLinkIncludingLaneXY);
	CVector positionOnNextLinkIncludingLane = V3(positionOnNextLinkIncludingLaneXY[0], positionOnNextLinkIncludingLaneXY[1], 0.0f);
	float directionCurrentLinkX = LinkDirX(pCurLink) * VEH(pVehicle)->AutoPilot.m_nCurrentDirection;
	float directionCurrentLinkY = LinkDirY(pCurLink) * VEH(pVehicle)->AutoPilot.m_nCurrentDirection;
	float directionNextLinkX = LinkDirX(pNextLink) * VEH(pVehicle)->AutoPilot.m_nNextDirection;
	float directionNextLinkY = LinkDirY(pNextLink) * VEH(pVehicle)->AutoPilot.m_nNextDirection;
	/* We want to make a path between two links that may not have the same forward directions a curve. */
	VEH(pVehicle)->AutoPilot.m_nTimeToSpendOnCurrentCurve = CarCtrl_CurveTime(Curves_CalcSpeedScaleFactor(
		CurvesV(positionOnCurrentLinkIncludingLane),
		CurvesV(positionOnNextLinkIncludingLane),
		directionCurrentLinkX,
		directionCurrentLinkY,
		directionNextLinkX,
		directionNextLinkY
	), VEH(pVehicle)->AutoPilot.m_fMaxTrafficSpeed);
	// Delegate the minimum time on the curve to the C implementation
	VEH(pVehicle)->AutoPilot.m_nTimeToSpendOnCurrentCurve = CarCtrl_MinCurveTime(VEH(pVehicle)->AutoPilot.m_nTimeToSpendOnCurrentCurve);
}

bool CarCtrl_PickNextNodeToFollowPath(CVehicle* pVehicle)
{
	if (VEH(pVehicle)->m_nRouteSeed)
		General_SetRandomSeed(VEH(pVehicle)->m_nRouteSeed);
	int curNode = VEH(pVehicle)->AutoPilot.m_nNextRouteNode;
	CPathNodeData* pCurNode = &ThePaths.m_pathNodes[curNode];
	if (VEH(pVehicle)->AutoPilot.m_nPathFindNodesCount == 0){
		PF_DoPathSearch(0, EntityPos(pVehicle), curNode,
			APToV(VEH(pVehicle)->AutoPilot.m_vecDestinationCoors), VEH(pVehicle)->AutoPilot.m_aPathFindNodesInfo,
			&VEH(pVehicle)->AutoPilot.m_nPathFindNodesCount, NUM_PATH_NODES_IN_AUTOPILOT,
			pVehicle, nil, 999999.9f, -1);
		if (VEH(pVehicle)->AutoPilot.m_nPathFindNodesCount < 2)
			return true;
		AutoPilot_RemoveOnePathNode(&VEH(pVehicle)->AutoPilot);
	}
	CPathNodeData* pNextPathNode = &ThePaths.m_pathNodes[VEH(pVehicle)->AutoPilot.m_nNextRouteNode];
	CCarPathLinkData* pCurLink = &ThePaths.m_carPathLinks[VEH(pVehicle)->AutoPilot.m_nNextPathNodeInfo];
	VEH(pVehicle)->AutoPilot.m_nPrevRouteNode = VEH(pVehicle)->AutoPilot.m_nCurrentRouteNode;
	VEH(pVehicle)->AutoPilot.m_nCurrentRouteNode = VEH(pVehicle)->AutoPilot.m_nNextRouteNode;
	VEH(pVehicle)->AutoPilot.m_nNextRouteNode = (CPathNodeData*)VEH(pVehicle)->AutoPilot.m_aPathFindNodesInfo[0] - ThePaths.m_pathNodes;
	AutoPilot_RemoveOnePathNode(&VEH(pVehicle)->AutoPilot);
	VEH(pVehicle)->AutoPilot.m_nTimeEnteredCurve += VEH(pVehicle)->AutoPilot.m_nTimeToSpendOnCurrentCurve;
	VEH(pVehicle)->AutoPilot.m_nPreviousPathNodeInfo = VEH(pVehicle)->AutoPilot.m_nCurrentPathNodeInfo;
	VEH(pVehicle)->AutoPilot.m_nCurrentPathNodeInfo = VEH(pVehicle)->AutoPilot.m_nNextPathNodeInfo;
	VEH(pVehicle)->AutoPilot.m_nPreviousDirection = VEH(pVehicle)->AutoPilot.m_nCurrentDirection;
	VEH(pVehicle)->AutoPilot.m_nCurrentDirection = VEH(pVehicle)->AutoPilot.m_nNextDirection;
	VEH(pVehicle)->AutoPilot.m_nCurrentLane = VEH(pVehicle)->AutoPilot.m_nNextLane;
	int nextLink = 0;
	for (int i = pCurNode->firstLink; ConnectedNode(i) != VEH(pVehicle)->AutoPilot.m_nNextRouteNode; i++, nextLink++)
		;
	CCarPathLinkData* pNextLink = &ThePaths.m_carPathLinks[ThePaths.m_carPathConnections[nextLink + pCurNode->firstLink]];
	VEH(pVehicle)->AutoPilot.m_nNextPathNodeInfo = ThePaths.m_carPathConnections[nextLink + pCurNode->firstLink];
	int8 lanesOnNextNode;
	if (curNode >= VEH(pVehicle)->AutoPilot.m_nNextRouteNode) {
		VEH(pVehicle)->AutoPilot.m_nNextDirection = 1;
		lanesOnNextNode = pNextLink->numLeftLanes;
	}
	else {
		VEH(pVehicle)->AutoPilot.m_nNextDirection = -1;
		lanesOnNextNode = pNextLink->numRightLanes;
	}
	float currentPathLinkForwardX = VEH(pVehicle)->AutoPilot.m_nCurrentDirection * LinkDirX(pCurLink);
	float currentPathLinkForwardY = VEH(pVehicle)->AutoPilot.m_nCurrentDirection * LinkDirY(pCurLink);
	float nextPathLinkForwardX = VEH(pVehicle)->AutoPilot.m_nNextDirection * LinkDirX(pNextLink);
	float nextPathLinkForwardY = VEH(pVehicle)->AutoPilot.m_nNextDirection * LinkDirY(pNextLink);
	if (lanesOnNextNode >= 0) {
		CVector2D dist = V2Of(VSub(NodePos(pNextPathNode), NodePos(pCurNode)));
		if (V2MagSqr(dist) >= SQR(7.0f) && (General_GetRandomNumber() & 0x600) == 0) {
			if (General_GetRandomTrueFalse())
				VEH(pVehicle)->AutoPilot.m_nNextLane += 1;
			else
				VEH(pVehicle)->AutoPilot.m_nNextLane -= 1;
		}
		// Delegate the limits of the lane to the C implementation
		VEH(pVehicle)->AutoPilot.m_nNextLane = CarCtrl_ClampNextLane(VEH(pVehicle)->AutoPilot.m_nNextLane, lanesOnNextNode);
	}
	else {
		VEH(pVehicle)->AutoPilot.m_nNextLane = VEH(pVehicle)->AutoPilot.m_nCurrentLane;
	}
	if (VEH(pVehicle)->AutoPilot.m_bStayInFastLane)
		VEH(pVehicle)->AutoPilot.m_nNextLane = 0;
	// Delegate the position in the lane to the C implementation
	float positionOnCurrentLinkIncludingLaneXY[2];
	CarCtrl_LanePosition(LinkX(pCurLink), LinkY(pCurLink), VEH(pVehicle)->AutoPilot.m_nCurrentLane + LinkOneWayLaneOffset(pCurLink),
		currentPathLinkForwardX, currentPathLinkForwardY, LANE_WIDTH, positionOnCurrentLinkIncludingLaneXY);
	CVector positionOnCurrentLinkIncludingLane = V3(positionOnCurrentLinkIncludingLaneXY[0], positionOnCurrentLinkIncludingLaneXY[1], 0.0f);
	// Delegate the position in the lane to the C implementation
	float positionOnNextLinkIncludingLaneXY[2];
	CarCtrl_LanePosition(LinkX(pNextLink), LinkY(pNextLink), VEH(pVehicle)->AutoPilot.m_nNextLane + LinkOneWayLaneOffset(pNextLink),
		nextPathLinkForwardX, nextPathLinkForwardY, LANE_WIDTH, positionOnNextLinkIncludingLaneXY);
	CVector positionOnNextLinkIncludingLane = V3(positionOnNextLinkIncludingLaneXY[0], positionOnNextLinkIncludingLaneXY[1], 0.0f);
	float directionCurrentLinkX = LinkDirX(pCurLink) * VEH(pVehicle)->AutoPilot.m_nCurrentDirection;
	float directionCurrentLinkY = LinkDirY(pCurLink) * VEH(pVehicle)->AutoPilot.m_nCurrentDirection;
	float directionNextLinkX = LinkDirX(pNextLink) * VEH(pVehicle)->AutoPilot.m_nNextDirection;
	float directionNextLinkY = LinkDirY(pNextLink) * VEH(pVehicle)->AutoPilot.m_nNextDirection;
	/* We want to make a path between two links that may not have the same forward directions a curve. */
	VEH(pVehicle)->AutoPilot.m_nTimeToSpendOnCurrentCurve = CarCtrl_CurveTime(Curves_CalcSpeedScaleFactor(
		CurvesV(positionOnCurrentLinkIncludingLane),
		CurvesV(positionOnNextLinkIncludingLane),
		directionCurrentLinkX,
		directionCurrentLinkY,
		directionNextLinkX,
		directionNextLinkY
	), VEH(pVehicle)->AutoPilot.m_fMaxTrafficSpeed);
	// Delegate the minimum time on the curve to the C implementation
	VEH(pVehicle)->AutoPilot.m_nTimeToSpendOnCurrentCurve = CarCtrl_MinCurveTime(VEH(pVehicle)->AutoPilot.m_nTimeToSpendOnCurrentCurve);
	return false;
}

void CarCtrl_Init(void)
{
	CarCtrl_NumRandomCars = 0;
	CarCtrl_NumLawEnforcerCars = 0;
	CarCtrl_NumMissionCars = 0;
	CarCtrl_NumParkedCars = 0;
	CarCtrl_NumPermanentCars = 0;
	CarCtrl_NumAmbulancesOnDuty = 0;
	CarCtrl_NumFiretrucksOnDuty = 0;
	CarCtrl_LastTimeFireTruckCreated = 0;
	CarCtrl_LastTimeAmbulanceCreated = 0;
#ifdef FIX_BUGS
	CarCtrl_LastTimeLawEnforcerCreated = 0;
	CarCtrl_LastTimeMiamiViceGenerated = 0;
#endif
	CarCtrl_bCarsGeneratedAroundCamera = false;
	CarCtrl_CountDownToCarsAtStart = 2;
	CarCtrl_CarDensityMultiplier = 1.0f;
	for (int i = 0; i < MAX_CARS_TO_KEEP; i++)
		apCarsToKeep[i] = nil;
	for (int i = 0; i < CARCLASS_TOTAL_CUSTOM_CLASSES; i++){
		for (int j = 0; j < MAX_CAR_MODELS_IN_ARRAY; j++) {
			CarCtrl_LoadedCarsArray[i][j] = -1;
		}
		CarCtrl_NumOfLoadedCarsOfRating[i] = 0;
		CarCtrl_NumRequestsOfCarRating[i] = 0;
		CarCtrl_TotalNumOfCarsOfRating[i] = 0;
	}
}

void CarCtrl_ReInit(void)
{
	CarCtrl_NumRandomCars = 0;
	CarCtrl_NumLawEnforcerCars = 0;
	CarCtrl_NumMissionCars = 0;
	CarCtrl_NumParkedCars = 0;
	CarCtrl_NumPermanentCars = 0;
	CarCtrl_NumAmbulancesOnDuty = 0;
	CarCtrl_NumFiretrucksOnDuty = 0;
#ifdef FIX_BUGS
	CarCtrl_LastTimeFireTruckCreated = 0;
	CarCtrl_LastTimeAmbulanceCreated = 0;
	CarCtrl_LastTimeLawEnforcerCreated = 0;
	CarCtrl_LastTimeMiamiViceGenerated = 0;
#endif
	CarCtrl_CountDownToCarsAtStart = 2;
	CarCtrl_CarDensityMultiplier = 1.0f;
	for (int i = 0; i < MAX_CARS_TO_KEEP; i++)
		apCarsToKeep[i] = nil;
	for (int i = 0; i < CARCLASS_TOTAL_CUSTOM_CLASSES; i++)
		CarCtrl_NumRequestsOfCarRating[i] = 0;
}

void CarCtrl_DragCarToPoint(CVehicle* pVehicle, CVector* pPoint)
{
	CVector2D posBehind = V2Of(VSub(EntityPos(pVehicle), VScale(Forward(pVehicle), 3.0f / 2)));
	CVector2D posTarget = V2Of(*pPoint);
	CVector2D direction = V2Sub(posBehind, posTarget);
	CVector2D midPos = V2Add(posTarget, V2Scale(direction, 3 / V2Mag(direction)));
	float actualAheadZ;
	float actualBehindZ;
	CColPoint point;
	CEntity* pRoadObject;
	if (PolyValidVerticalLine(V3(posTarget.x, posTarget.y, MAT(pVehicle)->pz - 3.0f), MAT(pVehicle)->pz - 3.0f,&point,&VEH(pVehicle)->m_aCollPolys[0])){
		actualAheadZ = point.point.z;
	}else if (ProcessVerticalLine(V3(posTarget.x, posTarget.y, MAT(pVehicle)->pz + 1.5f),
	  MAT(pVehicle)->pz - 2.0f, &point,
	  &pRoadObject, true, false, false, false, false, false, &VEH(pVehicle)->m_aCollPolys[0])){
		actualAheadZ = point.point.z;
		VEH(pVehicle)->m_pCurGroundEntity = pRoadObject;
		if (CarCtrl_ThisRoadObjectCouldMove(ENT(pRoadObject)->m_modelIndex))
			VEH(pVehicle)->m_aCollPolys[0].valid = false;
	}else if (ProcessVerticalLine(V3(posTarget.x, posTarget.y, MAT(pVehicle)->pz + 3.0f),
	  MAT(pVehicle)->pz - 3.0f, &point,
	  &pRoadObject, true, false, false, false, false, false, &VEH(pVehicle)->m_aCollPolys[0])) {
		actualAheadZ = point.point.z;
		VEH(pVehicle)->m_pCurGroundEntity = pRoadObject;
		if (CarCtrl_ThisRoadObjectCouldMove(ENT(pRoadObject)->m_modelIndex))
			VEH(pVehicle)->m_aCollPolys[0].valid = false;
	}else{
		actualAheadZ = VEH(pVehicle)->m_fMapObjectHeightAhead;
	}
	VEH(pVehicle)->m_fMapObjectHeightAhead = actualAheadZ;
	if (PolyValidVerticalLine(V3(midPos.x, midPos.y, MAT(pVehicle)->pz - 3.0f), MAT(pVehicle)->pz - 3.0f,&point,&VEH(pVehicle)->m_aCollPolys[1])){
		actualBehindZ = point.point.z;
	}else if (ProcessVerticalLine(V3(midPos.x, midPos.y, MAT(pVehicle)->pz + 1.5f),
	  MAT(pVehicle)->pz - 2.0f, &point,
	  &pRoadObject, true, false, false, false, false, false, &VEH(pVehicle)->m_aCollPolys[1])){
		actualBehindZ = point.point.z;
		VEH(pVehicle)->m_pCurGroundEntity = pRoadObject;
		if (CarCtrl_ThisRoadObjectCouldMove(ENT(pRoadObject)->m_modelIndex))
			VEH(pVehicle)->m_aCollPolys[1].valid = false;
	}else if (ProcessVerticalLine(V3(midPos.x, midPos.y, MAT(pVehicle)->pz + 3.0f),
	  MAT(pVehicle)->pz - 3.0f, &point,
	  &pRoadObject, true, false, false, false, false, false, &VEH(pVehicle)->m_aCollPolys[1])){
		actualBehindZ = point.point.z;
		VEH(pVehicle)->m_pCurGroundEntity = pRoadObject;
		if (CarCtrl_ThisRoadObjectCouldMove(ENT(pRoadObject)->m_modelIndex))
			VEH(pVehicle)->m_aCollPolys[1].valid = false;
	}else{
		actualBehindZ = VEH(pVehicle)->m_fMapObjectHeightBehind;
	}
	VEH(pVehicle)->m_fMapObjectHeightBehind = actualBehindZ;
	// Delegate the right and forward vectors to the C implementation
	float slopeRight[3], slopeForward[3];
	CarCtrl_RoadSlopeOrientation(midPos.x, midPos.y, posTarget.x, posTarget.y, actualAheadZ, actualBehindZ, slopeRight, slopeForward);
	SetRight(pVehicle, V3(slopeRight[0], slopeRight[1], slopeRight[2])); // rouz edit (ChatGPT)
	SetForward(pVehicle, V3(slopeForward[0], slopeForward[1], slopeForward[2])); // rouz edit (ChatGPT)
	SetUp(pVehicle, VCross(Right(pVehicle), Forward(pVehicle))); // rouz edit (ChatGPT)
	SetPos(pVehicle, VScale(VAdd(V3(midPos.x, midPos.y, actualBehindZ), V3(posTarget.x, posTarget.y, actualAheadZ)), 0.5f));
	MAT(pVehicle)->pz += Vehicle_GetHeightAboveRoad(pVehicle);
}

float CarCtrl_FindSpeedMultiplier(float angleChange, float minAngle, float maxAngle, float coef)
{
	// Delegate to the C implementation
	return CarCtrlLogic_FindSpeedMultiplier(CarCtrl_LimitRadianAngle(angleChange), minAngle, maxAngle, coef);
}

void CarCtrl_SteerAICarWithPhysics(CVehicle* pVehicle)
{
	float swerve;
	float accel;
	float brake;
	bool handbrake;
	switch (VEH(pVehicle)->AutoPilot.m_nTempAction){
	case TEMPACT_WAIT:
		swerve = 0.0f;
		accel = 0.0f;
		brake = 0.2f;
		handbrake = false;
		if ((*Timer_GetTimeInMilliseconds()) > VEH(pVehicle)->AutoPilot.m_nTimeTempAction){
			VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_NONE;
			VEH(pVehicle)->AutoPilot.m_nAntiReverseTimer = (*Timer_GetTimeInMilliseconds());
			VEH(pVehicle)->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds());
		}
		break;
	case TEMPACT_REVERSE:
		CarCtrl_SteerAICarWithPhysics_OnlyMission(pVehicle, &swerve, &accel, &brake, &handbrake);
		handbrake = false;
		swerve = -swerve;
		if (VDot(MOVESPEED(pVehicle), Forward(pVehicle)) > 0.04f){
			accel = 0.0f;
			brake = 0.5f;
		}else{
			accel = -0.5f;
			brake = 0.0f;
		}
		if ((*Timer_GetTimeInMilliseconds()) > VEH(pVehicle)->AutoPilot.m_nTimeTempAction)
			VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_NONE;
		break;
	case TEMPACT_HANDBRAKETURNLEFT:
		swerve = 1.0f;
		accel = 0.0f;
		brake = 0.0f;
		handbrake = true;
		if ((*Timer_GetTimeInMilliseconds()) > VEH(pVehicle)->AutoPilot.m_nTimeTempAction)
			VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_NONE;
		break;
	case TEMPACT_HANDBRAKETURNRIGHT:
		swerve = -1.0f;
		accel = 0.0f;
		brake = 0.0f;
		handbrake = true;
		if ((*Timer_GetTimeInMilliseconds()) > VEH(pVehicle)->AutoPilot.m_nTimeTempAction)
			VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_NONE;
		break;
	case TEMPACT_HANDBRAKESTRAIGHT:
		swerve = 0.0f;
		accel = 0.0f;
		brake = 0.0f;
		handbrake = true;
		if ((*Timer_GetTimeInMilliseconds()) > VEH(pVehicle)->AutoPilot.m_nTimeTempAction)
			VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_NONE;
		break;
	case TEMPACT_TURNLEFT:
		swerve = 1.0f;
		accel = 1.0f;
		brake = 0.0f;
		handbrake = false;
		if ((*Timer_GetTimeInMilliseconds()) > VEH(pVehicle)->AutoPilot.m_nTimeTempAction)
			VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_NONE;
		break;
	case TEMPACT_TURNRIGHT:
		swerve = -1.0f;
		accel = 1.0f;
		brake = 0.0f;
		handbrake = false;
		if ((*Timer_GetTimeInMilliseconds()) > VEH(pVehicle)->AutoPilot.m_nTimeTempAction)
			VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_NONE;
		break;
	case TEMPACT_GOFORWARD:
		swerve = 0.0f;
		accel = 0.5f;
		brake = 0.0f;
		handbrake = false;
		if ((*Timer_GetTimeInMilliseconds()) > VEH(pVehicle)->AutoPilot.m_nTimeTempAction)
			VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_NONE;
		break;
	case TEMPACT_SWERVELEFT:
	case TEMPACT_SWERVERIGHT:
		swerve = (VEH(pVehicle)->AutoPilot.m_nTempAction == TEMPACT_SWERVERIGHT) ? 0.15f : -0.15f;
		accel = 0.0f;
		brake = 0.001f;
		handbrake = false;
		if ((*Timer_GetTimeInMilliseconds()) > VEH(pVehicle)->AutoPilot.m_nTimeTempAction - 1000)
			swerve = -swerve;
		if ((*Timer_GetTimeInMilliseconds()) > VEH(pVehicle)->AutoPilot.m_nTimeTempAction)
			VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_NONE;
		break;
	default:
		CarCtrl_SteerAICarWithPhysics_OnlyMission(pVehicle, &swerve, &accel, &brake, &handbrake);
		break;
	}
	VEH(pVehicle)->m_fSteerAngle = swerve;
	VEH(pVehicle)->bIsHandbrakeOn = handbrake;
	VEH(pVehicle)->m_fGasPedal = accel;
	VEH(pVehicle)->m_fBrakePedal = brake;
}

void CarCtrl_SteerAICarWithPhysics_OnlyMission(CVehicle* pVehicle, float* pSwerve, float* pAccel, float* pBrake, bool* pHandbrake)
{
	switch (VEH(pVehicle)->AutoPilot.m_nCarMission) {
	case MISSION_NONE:
		*pSwerve = 0.0f;
		*pAccel = 0.0f;
		*pBrake = 0.5f;
		*pHandbrake = true;
		return;
	case MISSION_CRUISE:
	case MISSION_RAMPLAYER_FARAWAY:
	case MISSION_BLOCKPLAYER_FARAWAY:
	case MISSION_GOTOCOORDS:
	case MISSION_GOTOCOORDS_ACCURATE:
	case MISSION_RAMCAR_FARAWAY:
	case MISSION_BLOCKCAR_FARAWAY:
		if (VEH(pVehicle)->AutoPilot.m_bIgnorePathfinding) {
			*pSwerve = 0.0f;
			*pAccel = 1.0f;
			*pBrake = 0.0f;
			*pHandbrake = false;
		}else
			CarCtrl_SteerAICarWithPhysicsFollowPath(pVehicle, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_RAMPLAYER_CLOSE:
	{
		CVector2D targetPos = V2Of(PlayerCoors());
		if (FindPlayerVehicle()){
			if (ENT(pVehicle)->m_randomSeed & 1 && VDot(Forward(FindPlayerVehicle()), Forward(pVehicle)) > 0.5f){
				float targetWidth = EntityColModel(FindPlayerVehicle())->boundingBox.max.x;
				float ownWidth = EntityColModel(pVehicle)->boundingBox.max.x;
				if (ENT(pVehicle)->m_randomSeed & 2){
					targetPos = V2Add(targetPos, V2Of(VScale(Right(FindPlayerVehicle()), targetWidth + ownWidth - 0.2f)));
				}else{
					targetPos = V2Sub(targetPos, V2Of(VScale(Right(FindPlayerVehicle()), targetWidth + ownWidth - 0.2f)));
				}
				float targetSpeed = VMag(MOVESPEED(FindPlayerVehicle()));
				float distanceToTarget = V2Mag(V2Sub(V2Of(EntityPos(pVehicle)), targetPos));
				if (12.0f * targetSpeed + 2.0f > distanceToTarget && VEH(pVehicle)->AutoPilot.m_nTempAction == TEMPACT_NONE){
					VEH(pVehicle)->AutoPilot.m_nTempAction = (ENT(pVehicle)->m_randomSeed & 2) ? TEMPACT_TURNLEFT : TEMPACT_TURNRIGHT;
					VEH(pVehicle)->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + 250;
				}
			}else{
				targetPos = V2Add(targetPos, V2Of(VScale(Right(FindPlayerVehicle()), 1.0f / 160 * ((ENT(pVehicle)->m_randomSeed & 0xFF) - 128))));
			}
		}
		CarCtrl_SteerAICarWithPhysicsHeadingForTarget(pVehicle, (CPhysical*)FindPlayerVehicle(), targetPos.x, targetPos.y, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	}
	case MISSION_BLOCKPLAYER_CLOSE:
		CarCtrl_SteerAICarWithPhysicsTryingToBlockTarget(pVehicle, PlayerCoors().x, PlayerCoors().y,
			PlayerSpeed().x, PlayerSpeed().y, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_BLOCKPLAYER_HANDBRAKESTOP:
		CarCtrl_SteerAICarWithPhysicsTryingToBlockTarget_Stop(pVehicle, PlayerCoors().x, PlayerCoors().y,
			PlayerSpeed().x, PlayerSpeed().y, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_WAITFORDELETION:
	case MISSION_HELI_LAND:
		return;
	case MISSION_GOTOCOORDS_STRAIGHT:
	case MISSION_GOTO_COORDS_STRAIGHT_ACCURATE:
		CarCtrl_SteerAICarWithPhysicsHeadingForTarget(pVehicle, nil,
			VEH(pVehicle)->AutoPilot.m_vecDestinationCoors.x, VEH(pVehicle)->AutoPilot.m_vecDestinationCoors.y,
			pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_EMERGENCYVEHICLE_STOP:
	case MISSION_STOP_FOREVER:
		*pSwerve = 0.0f;
		*pAccel = 0.0f;
		*pHandbrake = true;
		*pBrake = 0.5f;
		return;
	case MISSION_GOTOCOORDS_ASTHECROWSWIMS:
		CarCtrl_SteerAIBoatWithPhysicsHeadingForTarget(pVehicle,
			VEH(pVehicle)->AutoPilot.m_vecDestinationCoors.x, VEH(pVehicle)->AutoPilot.m_vecDestinationCoors.y,
			pSwerve, pAccel, pBrake);
		*pHandbrake = false;
		return;
	case MISSION_RAMCAR_CLOSE:
		CarCtrl_SteerAICarWithPhysicsHeadingForTarget(pVehicle, (CPhysical*)VEH(pVehicle)->AutoPilot.m_pTargetCar,
			MAT(VEH(pVehicle)->AutoPilot.m_pTargetCar)->px, MAT(VEH(pVehicle)->AutoPilot.m_pTargetCar)->py,
			pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_BLOCKCAR_CLOSE:
		CarCtrl_SteerAICarWithPhysicsTryingToBlockTarget(pVehicle,
			MAT(VEH(pVehicle)->AutoPilot.m_pTargetCar)->px,
			MAT(VEH(pVehicle)->AutoPilot.m_pTargetCar)->py,
			MOVESPEED(VEH(pVehicle)->AutoPilot.m_pTargetCar).x,
			MOVESPEED(VEH(pVehicle)->AutoPilot.m_pTargetCar).y,
			pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_BLOCKCAR_HANDBRAKESTOP:
		CarCtrl_SteerAICarWithPhysicsTryingToBlockTarget_Stop(pVehicle,
			MAT(VEH(pVehicle)->AutoPilot.m_pTargetCar)->px,
			MAT(VEH(pVehicle)->AutoPilot.m_pTargetCar)->py,
			MOVESPEED(VEH(pVehicle)->AutoPilot.m_pTargetCar).x,
			MOVESPEED(VEH(pVehicle)->AutoPilot.m_pTargetCar).y,
			pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_HELI_FLYTOCOORS:
		CarCtrl_SteerAIHeliTowardsTargetCoors((CAutomobile*)pVehicle);
		return;
	case MISSION_ATTACKPLAYER:
		CarCtrl_SteerAIBoatWithPhysicsAttackingPlayer(pVehicle, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_PLANE_FLYTOCOORS:
		CarCtrl_SteerAIPlaneTowardsTargetCoors((CAutomobile*)pVehicle);
		return;
	case MISSION_SLOWLY_DRIVE_TOWARDS_PLAYER_1:
		CarCtrl_SteerAICarWithPhysicsHeadingForTarget(pVehicle, nil,
			VEH(pVehicle)->AutoPilot.m_vecDestinationCoors.x, VEH(pVehicle)->AutoPilot.m_vecDestinationCoors.y,
			pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_SLOWLY_DRIVE_TOWARDS_PLAYER_2:
		CarCtrl_SteerAICarWithPhysicsHeadingForTarget(pVehicle, nil, PlayerCoors().x, PlayerCoors().y,
			pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_BLOCKPLAYER_FORWARDANDBACK:
		CarCtrl_SteerAICarBlockingPlayerForwardAndBack(pVehicle, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	default:
		assert(0);
		return;
	}
}

void CarCtrl_SteerAICarBlockingPlayerForwardAndBack(CVehicle* pVehicle, float* pSwerve, float* pAccel, float* pBrake, bool* pHandbrake)
{
	*pSwerve = 0.0f;
	*pHandbrake = false;
	CVector player = VAdd(PlayerSpeed(), VScale(Forward(FindPlayerEntity()), 0.1f));
	player.z = 0.0f;
	CVector right = V3(MAT(pVehicle)->rx, MAT(pVehicle)->ry, 0.0f); // rouz edit (ChatGPT)
	right = VNormalise(right);
	CVector forward = V3(MAT(pVehicle)->fx, MAT(pVehicle)->fy, 0.0f);
	forward = VNormalise(forward);
	float dpPlayerAndRight = VDot(player, right);
	if (dpPlayerAndRight == 0.0f)
		dpPlayerAndRight = 0.01f;
	float dpDiffAndRight = -VDot(VSub(PlayerCoors(), EntityPos(pVehicle)), right) / dpPlayerAndRight;
	if (dpDiffAndRight < 0.0f) {
		*pAccel = 0.0f;
		*pBrake = 0.0f;
		return;
	}
	float dpSpeedAndForward = VDot(MOVESPEED(pVehicle), forward);
	float dpPlayerAndForward = VDot(player, forward);
	float dpDiffAndForward = VDot(VSub(PlayerCoors(), EntityPos(pVehicle)), forward);
	// Delegate the pedals to the C implementation
	CarCtrl_BlockForwardBackPedals(dpPlayerAndForward, dpDiffAndRight, dpDiffAndForward, dpSpeedAndForward, pAccel, pBrake, pHandbrake);
}

void CarCtrl_SteerAIBoatWithPhysicsHeadingForTarget(CVehicle* pVehicle, float targetX, float targetY, float* pSwerve, float* pAccel, float* pBrake)
{
	float angleToTarget = General_GetATanOfXY(targetX - MAT(pVehicle)->px, targetY - MAT(pVehicle)->py);
	// Delegate the angle of the normalised forward direction to the C implementation
	float angleForward = CarCtrl_ForwardAngle(MAT(pVehicle)->fx, MAT(pVehicle)->fy);
	float steerAngle = CarCtrl_LimitRadianAngle(angleToTarget - angleForward);
	steerAngle = Clamp(steerAngle, -DEFAULT_MAX_STEER_ANGLE, DEFAULT_MAX_STEER_ANGLE);
#ifdef FIX_BUGS
	float speedTarget = AutoPilot_GetCruiseSpeed(&VEH(pVehicle)->AutoPilot);
#else
	float speedTarget = VEH(pVehicle)->AutoPilot.m_nCruiseSpeed;
#endif
	float currentSpeed = VMag(MOVESPEED(pVehicle)) * GAME_SPEED_TO_CARAI_SPEED;
	float speedDiff = speedTarget - currentSpeed;
	// Delegate the acceleration to the C implementation
	*pAccel = CarCtrl_BoatAccel(speedDiff, currentSpeed);
	if (speedDiff <= 0.0f)
		steerAngle *= -1;
	*pBrake = 0.0f;
	*pSwerve = steerAngle;
}

void CarCtrl_SteerAIBoatWithPhysicsAttackingPlayer(CVehicle* pVehicle, float* pSwerve, float* pAccel, float* pBrake, bool* pHandbrake)
{
	float distanceToPlayer = VMag(VSub(PlayerCoors(), EntityPos(pVehicle)));
	// Delegate the projection of the aim to the C implementation
	float projection = CarCtrl_BoatProjection(distanceToPlayer);
	CVector2D vecToProjection = V2Of(VAdd(PlayerCoors(), VScale(PlayerSpeed(), projection * GAME_SPEED_TO_CARAI_SPEED)));
	float angleToTarget = General_GetATanOfXY(vecToProjection.x - MAT(pVehicle)->px, vecToProjection.y - MAT(pVehicle)->py);
	// Delegate the angle of the normalised forward direction to the C implementation
	float angleForward = CarCtrl_ForwardAngle(MAT(pVehicle)->fx, MAT(pVehicle)->fy);
	float steerAngle = CarCtrl_LimitRadianAngle(angleToTarget - angleForward);
#ifdef FIX_BUGS
	float speedTarget = AutoPilot_GetCruiseSpeed(&VEH(pVehicle)->AutoPilot);
#else
	float speedTarget = VEH(pVehicle)->AutoPilot.m_nCruiseSpeed;
#endif
	float currentSpeed = VMag(MOVESPEED(pVehicle)) * GAME_SPEED_TO_CARAI_SPEED;
	float speedDiff = speedTarget - currentSpeed;
	// Delegate the acceleration to the C implementation
	*pAccel = CarCtrl_BoatAccel(speedDiff, currentSpeed);
	*pBrake = 0.0f;
	*pSwerve = steerAngle;
	*pHandbrake = false;
	if (ENT(pVehicle)->m_modelIndex == MI_PREDATOR && distanceToPlayer < 40.0f && steerAngle < 0.15f)
		Vehicle_FireFixedMachineGuns(pVehicle);
}

float CarCtrl_FindMaxSteerAngle(CVehicle* pVehicle)
{
	return ENT(pVehicle)->m_modelIndex == MI_ENFORCER ? 0.7f : DEFAULT_MAX_STEER_ANGLE;
}

void CarCtrl_SteerAIHeliTowardsTargetCoors(CAutomobile* pHeli)
{
	if (AUTO(pHeli)->m_aWheelSpeed[1] < 0.22f)
		AUTO(pHeli)->m_aWheelSpeed[1] += 0.001f;
	if (AUTO(pHeli)->m_aWheelSpeed[1] < 0.15f)
		return;
	CVector2D vecToTarget = V2Of(VSub(APToV(VEH(pHeli)->AutoPilot.m_vecDestinationCoors), EntityPos(pHeli)));
	float distanceToTarget = V2Mag(vecToTarget);
#ifdef FIX_BUGS
	float speed = AutoPilot_GetCruiseSpeed(&VEH(pHeli)->AutoPilot) * 0.01f;
#else
	float speed = VEH(pHeli)->AutoPilot.m_nCruiseSpeed * 0.01f;
#endif
	// Delegate the scale of the speed to the C implementation
	speed *= CarCtrl_HeliSpeedScale(distanceToTarget);
	vecToTarget = V2Normalise(vecToTarget);
	CVector2D vecAdvanceThisFrame = V2Scale(vecToTarget, speed);
	// Delegate the air resistance to the C implementation
	float resistance = CarCtrl_AirResistance(0.997f, (*Timer_GetTimeStep()));
	MOVESPEED(pHeli).x *= resistance;
	MOVESPEED(pHeli).y *= resistance;
	CVector2D vecSpeedDirection = V2SubV(vecAdvanceThisFrame, MOVESPEED(pHeli));
	float vecSpeedChangeLength = V2Mag(vecSpeedDirection);
	vecSpeedDirection = V2Normalise(vecSpeedDirection);
	float changeMultiplier = 0.002f * (*Timer_GetTimeStep());
	if (distanceToTarget < 5.0f)
		changeMultiplier /= 5.0f;
	if (vecSpeedChangeLength < changeMultiplier)
		MOVESPEED(pHeli) = V3(vecAdvanceThisFrame.x, vecAdvanceThisFrame.y, MOVESPEED(pHeli).z);
	else
		MOVESPEED(pHeli) = VAdd(MOVESPEED(pHeli), V3Of2(V2Scale(vecSpeedDirection, changeMultiplier), 0.0f));
	MAT(pHeli)->px += (*Timer_GetTimeStep()) * MOVESPEED(pHeli).x;
	MAT(pHeli)->py += (*Timer_GetTimeStep()) * MOVESPEED(pHeli).y;
	float ZTarget = VEH(pHeli)->AutoPilot.m_vecDestinationCoors.z;
	if ((*Timer_GetTimeInMilliseconds()) & 0x800) // switch every ~2 seconds
		ZTarget += 2.0f;
	float ZSpeedTarget = (ZTarget - MAT(pHeli)->pz) * 0.01f;
	float ZSpeedChangeTarget = ZSpeedTarget - MOVESPEED(pHeli).z;
	// Delegate the vertical speed to the C implementation
	if (!AUTO(pHeli)->bHeliDestroyed)
		MOVESPEED(pHeli) = V3(MOVESPEED(pHeli).x, MOVESPEED(pHeli).y, CarCtrl_HeliZSpeed(MOVESPEED(pHeli).z, ZSpeedTarget, (*Timer_GetTimeStep()), false));
	MAT(pHeli)->pz += (*Timer_GetTimeStep()) * MOVESPEED(pHeli).z;
	// Delegate the air resistance to the C implementation
	TURNSPEED(pHeli).z *= CarCtrl_AirResistance(0.99f, (*Timer_GetTimeStep()));
	float ZTurnSpeedTarget;
	if (distanceToTarget < 8.0f && AUTO(pHeli)->m_fHeliOrientation < 0.0f)
		ZTurnSpeedTarget = 0.0f;
	else {
		float fAngleTarget = General_GetATanOfXY(vecToTarget.x, vecToTarget.y) + PI;
		if (AUTO(pHeli)->m_fHeliOrientation >= 0.0f)
			fAngleTarget = AUTO(pHeli)->m_fHeliOrientation;
		fAngleTarget -= AUTO(pHeli)->m_fOrientation;
		// Delegate the wrap of the angle to the C implementation
		CarCtrl_WrapAngleUp(&fAngleTarget);
		// Delegate the wrap of the angle to the C implementation
		CarCtrl_WrapAngleDown(&fAngleTarget);
		// Delegate the turn speed to aim at to the C implementation
		ZTurnSpeedTarget = CarCtrl_HeliTurnSpeedTarget(fAngleTarget);
	}
	// Delegate the approach of the turn speed to the C implementation
	TURNSPEED(pHeli).z = CarCtrl_ApproachValue(TURNSPEED(pHeli).z, ZTurnSpeedTarget, 0.0002f * (*Timer_GetTimeStep()));
	AUTO(pHeli)->m_fOrientation += TURNSPEED(pHeli).z * (*Timer_GetTimeStep());
	CVector up;
	if (VEH(pHeli)->bHeliMinimumTilt)
		up = V3(0.5f * MOVESPEED(pHeli).x, 0.5f * MOVESPEED(pHeli).y, 1.0f);
	else
		up = V3(3.0f * MOVESPEED(pHeli).x, 3.0f * MOVESPEED(pHeli).y, 1.0f);
	up = VNormalise(up);
	// Delegate the direction of the helicopter to the C implementation
	float headingXY[2];
	CarCtrl_OrientationDirection(AUTO(pHeli)->m_fOrientation, headingXY);
	CVector forward = V3(headingXY[0], headingXY[1], 0.0f);
	CVector right = VCross(up, forward);
	forward = VCross(up, right);
	SetRight(pHeli, right);
	SetForward(pHeli, forward);
	SetUp(pHeli, up);
}

void CarCtrl_SteerAIPlaneTowardsTargetCoors(CAutomobile* pPlane)
{
	CVector2D vecToTarget = V2Of(VSub(APToV(VEH(pPlane)->AutoPilot.m_vecDestinationCoors), EntityPos(pPlane)));
	float fForwardZ = (VEH(pPlane)->AutoPilot.m_vecDestinationCoors.z - MAT(pPlane)->pz) / V2Mag(vecToTarget);
	// Delegate the limit to the C implementation
	fForwardZ = General_ClampFloat(fForwardZ, -0.3f, 0.3f);
	float angle = General_GetATanOfXY(vecToTarget.x, vecToTarget.y);
	// Delegate the angle wrapping to the C implementation
	angle = General_ReduceAbove(angle, TWOPI, TWOPI);
	float difference = CarCtrl_LimitRadianAngle(angle - AUTO(pPlane)->m_fOrientation);
	// Delegate the steering of the plane to the C implementation
	AUTO(pPlane)->m_fPlaneSteer = CarCtrl_PlaneSteer(difference, AUTO(pPlane)->m_fPlaneSteer, (*Timer_GetTimeStep()));
	AUTO(pPlane)->m_fOrientation += AUTO(pPlane)->m_fPlaneSteer * (*Timer_GetTimeStep());
	CVector up = V3(0.0f, 0.0f, 1.0f);
	up = VNormalise(up);
	// Delegate the direction of the plane to the C implementation
	float headingXY[2];
	CarCtrl_OrientationDirection(AUTO(pPlane)->m_fOrientation, headingXY);
	CVector forward = V3(headingXY[0], headingXY[1], fForwardZ);
	forward = VNormalise(forward);
	CVector right = VCross(up, forward);
	right.z -= 5.0f * AUTO(pPlane)->m_fPlaneSteer;
	right = VNormalise(right);
	up = VCross(forward, right);
	up = VNormalise(up);
	right = VCross(forward, up);
	SetRight(pPlane, right);
	SetForward(pPlane, forward);
	SetUp(pPlane, up);
	// Delegate the split between the old and the new speed to the C implementation
	float newSplit = CarCtrl_PlaneSpeedSplit((*Timer_GetTimeStep()));
	float oldSplit = 1.0f - newSplit;
#ifdef FIX_BUGS
	MOVESPEED(pPlane) = VAdd(VScale(MOVESPEED(pPlane), oldSplit), VScale(forward, AutoPilot_GetCruiseSpeed(&VEH(pPlane)->AutoPilot) * 0.01f * newSplit));
#else
	MOVESPEED(pPlane) = VAdd(VScale(MOVESPEED(pPlane), oldSplit), VScale(forward, VEH(pPlane)->AutoPilot.m_nCruiseSpeed * 0.01f * newSplit));
#endif
	TURNSPEED(pPlane) = V3(0.0f, 0.0f, 0.0f);
}

void CarCtrl_SteerAICarWithPhysicsFollowPath(CVehicle* pVehicle, float* pSwerve, float* pAccel, float* pBrake, bool* pHandbrake)
{
	CVector2D forward = V2Of(Forward(pVehicle));
	forward = V2Normalise(forward);
	CCarPathLinkData* pCurrentLink = &ThePaths.m_carPathLinks[VEH(pVehicle)->AutoPilot.m_nCurrentPathNodeInfo];
	CCarPathLinkData* pNextLink = &ThePaths.m_carPathLinks[VEH(pVehicle)->AutoPilot.m_nNextPathNodeInfo];
	CVector2D currentPathLinkForward = V2(LinkDirX(pCurrentLink) * VEH(pVehicle)->AutoPilot.m_nCurrentDirection,
		LinkDirY(pCurrentLink) * VEH(pVehicle)->AutoPilot.m_nCurrentDirection);
	float nextPathLinkForwardX = LinkDirX(pNextLink) * VEH(pVehicle)->AutoPilot.m_nNextDirection;
	float nextPathLinkForwardY = LinkDirY(pNextLink) * VEH(pVehicle)->AutoPilot.m_nNextDirection;
	CVector2D positionOnCurrentLinkIncludingLane = V2(LinkX(pCurrentLink) + ((VEH(pVehicle)->AutoPilot.m_nCurrentLane + LinkOneWayLaneOffset(pCurrentLink)) * LANE_WIDTH) * currentPathLinkForward.y,
		LinkY(pCurrentLink) - ((VEH(pVehicle)->AutoPilot.m_nCurrentLane + LinkOneWayLaneOffset(pCurrentLink)) * LANE_WIDTH) * currentPathLinkForward.x);
	CVector2D positionOnNextLinkIncludingLane = V2(LinkX(pNextLink) + ((VEH(pVehicle)->AutoPilot.m_nNextLane + LinkOneWayLaneOffset(pNextLink)) * LANE_WIDTH) * nextPathLinkForwardY,
		LinkY(pNextLink) - ((VEH(pVehicle)->AutoPilot.m_nNextLane + LinkOneWayLaneOffset(pNextLink)) * LANE_WIDTH) * nextPathLinkForwardX);
	CVector2D distanceToNextNode = V2Sub(V2Of(EntityPos(pVehicle)), positionOnCurrentLinkIncludingLane);
	float scalarDistanceToNextNode = V2Mag(distanceToNextNode);
	CVector2D distanceBetweenNodes = V2Sub(positionOnNextLinkIncludingLane, positionOnCurrentLinkIncludingLane);
	float dp = V2Dot(distanceBetweenNodes, distanceToNextNode);
	if (scalarDistanceToNextNode < DISTANCE_TO_NEXT_NODE_TO_SELECT_NEW ||
	  dp > 0.0f && scalarDistanceToNextNode < DISTANCE_TO_FACING_NEXT_NODE_TO_SELECT_NEW ||
	  dp / (scalarDistanceToNextNode * V2Mag(distanceBetweenNodes)) > 0.7f ||
	  VEH(pVehicle)->AutoPilot.m_nNextPathNodeInfo == VEH(pVehicle)->AutoPilot.m_nCurrentPathNodeInfo){
		if (CarCtrl_PickNextNodeAccordingStrategy(pVehicle)) {
			switch (VEH(pVehicle)->AutoPilot.m_nCarMission){
			case MISSION_GOTOCOORDS:
				VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_STRAIGHT;
				CarCtrl_SteerAICarWithPhysicsHeadingForTarget(pVehicle, nil, VEH(pVehicle)->AutoPilot.m_vecDestinationCoors.x,
					VEH(pVehicle)->AutoPilot.m_vecDestinationCoors.y, pSwerve, pAccel, pBrake, pHandbrake);
				return;
			case MISSION_GOTOCOORDS_ACCURATE:
				VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_GOTO_COORDS_STRAIGHT_ACCURATE;
				CarCtrl_SteerAICarWithPhysicsHeadingForTarget(pVehicle, nil, VEH(pVehicle)->AutoPilot.m_vecDestinationCoors.x,
					VEH(pVehicle)->AutoPilot.m_vecDestinationCoors.y, pSwerve, pAccel, pBrake, pHandbrake);
				return;
			default: break;
			}
		}
		pCurrentLink = &ThePaths.m_carPathLinks[VEH(pVehicle)->AutoPilot.m_nCurrentPathNodeInfo];
		scalarDistanceToNextNode = V2Mag(V2(
			LinkX(pCurrentLink) + ((VEH(pVehicle)->AutoPilot.m_nCurrentLane + LinkOneWayLaneOffset(pCurrentLink)) * LANE_WIDTH) * currentPathLinkForward.y - MAT(pVehicle)->px,
			LinkY(pCurrentLink) - ((VEH(pVehicle)->AutoPilot.m_nCurrentLane + LinkOneWayLaneOffset(pCurrentLink)) * LANE_WIDTH) * currentPathLinkForward.x - MAT(pVehicle)->py));		
		pNextLink = &ThePaths.m_carPathLinks[VEH(pVehicle)->AutoPilot.m_nNextPathNodeInfo];
		currentPathLinkForward.x = LinkDirX(pCurrentLink) * VEH(pVehicle)->AutoPilot.m_nCurrentDirection;
		currentPathLinkForward.y = LinkDirY(pCurrentLink) * VEH(pVehicle)->AutoPilot.m_nCurrentDirection;
		nextPathLinkForwardX = LinkDirX(pNextLink) * VEH(pVehicle)->AutoPilot.m_nNextDirection;
		nextPathLinkForwardY = LinkDirY(pNextLink) * VEH(pVehicle)->AutoPilot.m_nNextDirection;
	}
	positionOnCurrentLinkIncludingLane.x = LinkX(pCurrentLink) + ((VEH(pVehicle)->AutoPilot.m_nCurrentLane + LinkOneWayLaneOffset(pCurrentLink)) * LANE_WIDTH) * currentPathLinkForward.y;
	positionOnCurrentLinkIncludingLane.y = LinkY(pCurrentLink) - ((VEH(pVehicle)->AutoPilot.m_nCurrentLane + LinkOneWayLaneOffset(pCurrentLink)) * LANE_WIDTH) * currentPathLinkForward.x;
	CVector2D projectedPosition = V2Sub(positionOnCurrentLinkIncludingLane, V2Scale(currentPathLinkForward, scalarDistanceToNextNode * 0.4f));
	if (scalarDistanceToNextNode > DISTANCE_TO_NEXT_NODE_TO_CONSIDER_SLOWING_DOWN){
		projectedPosition.x = positionOnCurrentLinkIncludingLane.x;
		projectedPosition.y = positionOnCurrentLinkIncludingLane.y;
	}
	CVector2D distanceToProjectedPosition = V2SubV(projectedPosition, EntityPos(pVehicle));
	float angleCurrentLink = General_GetATanOfXY(distanceToProjectedPosition.x, distanceToProjectedPosition.y);
	float angleForward = General_GetATanOfXY(forward.x, forward.y);
	if (VEH(pVehicle)->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_AVOID_CARS)
		angleCurrentLink = CarCtrl_FindAngleToWeaveThroughTraffic(pVehicle, nil, angleCurrentLink, angleForward);
	float steerAngle = CarCtrl_LimitRadianAngle(angleCurrentLink - angleForward);
	float maxAngle = CarCtrl_FindMaxSteerAngle(pVehicle);
	// Delegate the limit of the steering angle to the C implementation
	steerAngle = CarCtrl_LimitSteer(steerAngle, maxAngle);
	if (VMag(MOVESPEED(pVehicle)) > MIN_SPEED_TO_START_LIMITING_STEER)
		// Delegate the limit of the steering angle to the C implementation
		steerAngle = CarCtrl_LimitSteer(steerAngle, MAX_ANGLE_TO_STEER_AT_HIGH_SPEED);
	float currentForwardSpeed = VDot(MOVESPEED(pVehicle), Forward(pVehicle)) * GAME_SPEED_TO_CARAI_SPEED;
	float speedStyleMultiplier;
	switch (VEH(pVehicle)->AutoPilot.m_nDrivingStyle) {
	case DRIVINGSTYLE_STOP_FOR_CARS:
	case DRIVINGSTYLE_SLOW_DOWN_FOR_CARS:
	case DRIVINGSTYLE_STOP_FOR_CARS_IGNORE_LIGHTS:
		speedStyleMultiplier = CarCtrl_FindMaximumSpeedForThisCarInTraffic(pVehicle);
#ifdef FIX_BUGS
		if (AutoPilot_GetCruiseSpeed(&VEH(pVehicle)->AutoPilot) != 0)
			speedStyleMultiplier /= AutoPilot_GetCruiseSpeed(&VEH(pVehicle)->AutoPilot);
#else
		speedStyleMultiplier /= VEH(pVehicle)->AutoPilot.m_nCruiseSpeed;
#endif
		break;
	default:
		speedStyleMultiplier = 1.0f;
		break;
	}
	switch (VEH(pVehicle)->AutoPilot.m_nDrivingStyle) {
	case DRIVINGSTYLE_STOP_FOR_CARS:
	case DRIVINGSTYLE_SLOW_DOWN_FOR_CARS:
		if (TrafficLights_ShouldCarStopForLight(pVehicle, false)){
			CarAI_CarHasReasonToStop(pVehicle);
			speedStyleMultiplier = 0.0f;
		}
		break;
	default:
		break;
	}
	if (TrafficLights_ShouldCarStopForBridge(pVehicle)){
		CarAI_CarHasReasonToStop(pVehicle);
		speedStyleMultiplier = 0.0f;
	}
	CVector2D trajectory = V2(LinkX(pCurrentLink) + ((VEH(pVehicle)->AutoPilot.m_nCurrentLane + LinkOneWayLaneOffset(pCurrentLink)) * LANE_WIDTH) * currentPathLinkForward.y,
		LinkY(pCurrentLink) - ((VEH(pVehicle)->AutoPilot.m_nCurrentLane + LinkOneWayLaneOffset(pCurrentLink)) * LANE_WIDTH) * currentPathLinkForward.x);
	trajectory = V2SubV(trajectory, EntityPos(pVehicle));
	float speedAngleMultiplier = CarCtrl_FindSpeedMultiplier(
		General_GetATanOfXY(trajectory.x, trajectory.y) - angleForward,
		MIN_ANGLE_FOR_SPEED_LIMITING, MAX_ANGLE_FOR_SPEED_LIMITING, MIN_LOWERING_SPEED_COEFFICIENT);
	float tmpWideMultiplier = CarCtrl_FindSpeedMultiplier(
		General_GetATanOfXY(currentPathLinkForward.x, currentPathLinkForward.y) -
		General_GetATanOfXY(nextPathLinkForwardX, nextPathLinkForwardY),
		MIN_ANGLE_FOR_SPEED_LIMITING_BETWEEN_NODES, MAX_ANGLE_FOR_SPEED_LIMITING, MIN_LOWERING_SPEED_COEFFICIENT);
	// Delegate the multiplier of the speed from the nodes to the C implementation
	float speedNodesMultiplier = CarCtrl_SpeedNodesMultiplier(scalarDistanceToNextNode, VEH(pVehicle)->AutoPilot.m_nCruiseSpeed, tmpWideMultiplier, DISTANCE_TO_NEXT_NODE_TO_CONSIDER_SLOWING_DOWN);
	// Delegate the multiplier of the speed to the C implementation
	float speedMultiplier = CarCtrl_SpeedMultiplier(speedStyleMultiplier, speedAngleMultiplier, speedNodesMultiplier);
	float speed = VEH(pVehicle)->AutoPilot.m_nCruiseSpeed * speedMultiplier;
	float speedDifference = speed - currentForwardSpeed;
	// Delegate the accelerator and the brake to the C implementation
	CarCtrl_PathAccelBrake(speed, speedDifference, currentForwardSpeed, pAccel, pBrake);
	*pSwerve = steerAngle;
	*pHandbrake = false;
}

void CarCtrl_SteerAICarWithPhysicsHeadingForTarget(CVehicle* pVehicle, CPhysical* pTarget, float targetX, float targetY, float* pSwerve, float* pAccel, float* pBrake, bool* pHandbrake)
{
	*pHandbrake = false;
	float angleToTarget = General_GetATanOfXY(targetX - MAT(pVehicle)->px, targetY - MAT(pVehicle)->py);
	// Delegate the angle of the normalised forward direction to the C implementation
	float angleForward = CarCtrl_ForwardAngle(MAT(pVehicle)->fx, MAT(pVehicle)->fy);
	if (VEH(pVehicle)->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_AVOID_CARS)
		angleToTarget = CarCtrl_FindAngleToWeaveThroughTraffic(pVehicle, pTarget, angleToTarget, angleForward);
	float steerAngle = CarCtrl_LimitRadianAngle(angleToTarget - angleForward);
	if (VMag(MOVESPEED(pVehicle)) > MIN_SPEED_TO_APPLY_HANDBRAKE)
		if (ABS(steerAngle) > MIN_ANGLE_TO_APPLY_HANDBRAKE)
			*pHandbrake = true;
	float maxAngle = CarCtrl_FindMaxSteerAngle(pVehicle);
	// Delegate the limit of the steering angle to the C implementation
	steerAngle = CarCtrl_LimitSteer(steerAngle, maxAngle);
	float speedMultiplier = CarCtrl_FindSpeedMultiplier(General_GetATanOfXY(targetX - MAT(pVehicle)->px, targetY - MAT(pVehicle)->py) - angleForward,
		MIN_ANGLE_FOR_SPEED_LIMITING, MAX_ANGLE_FOR_SPEED_LIMITING, MIN_LOWERING_SPEED_COEFFICIENT);
	float speedTarget = VEH(pVehicle)->AutoPilot.m_nCruiseSpeed * speedMultiplier;
	float currentSpeed = VMag(MOVESPEED(pVehicle)) * GAME_SPEED_TO_CARAI_SPEED;
	float speedDiff = speedTarget - currentSpeed;
	// Delegate the accelerator and the brake to the C implementation
	CarCtrl_TargetAccelBrake(speedDiff, currentSpeed, pAccel, pBrake);
	*pSwerve = steerAngle;
}

void CarCtrl_SteerAICarWithPhysicsTryingToBlockTarget(CVehicle* pVehicle, float targetX, float targetY, float targetSpeedX, float targetSpeedY, float* pSwerve, float* pAccel, float* pBrake, bool* pHandbrake)
{
	CVector2D targetPos = V2(targetX, targetY);
	CVector2D offset = V2(targetSpeedX, targetSpeedY);
	float trajectoryLen = V2Mag(offset);
	if (trajectoryLen > MAX_SPEED_TO_ACCOUNT_IN_INTERCEPTING)
		offset = V2Scale(offset, MAX_SPEED_TO_ACCOUNT_IN_INTERCEPTING / trajectoryLen);
	targetPos = V2Add(targetPos, V2Scale(offset, GAME_SPEED_TO_CARAI_SPEED));
	VEH(pVehicle)->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	CarCtrl_SteerAICarWithPhysicsHeadingForTarget(pVehicle, nil, targetPos.x, targetPos.y, pSwerve, pAccel, pBrake, pHandbrake);
	if (V2MagSqr(V2SubV(targetPos, EntityPos(pVehicle))) < SQR(DISTANCE_TO_SWITCH_FROM_BLOCK_TO_STOP))
		VEH(pVehicle)->AutoPilot.m_nCarMission = (VEH(pVehicle)->AutoPilot.m_nCarMission == MISSION_BLOCKCAR_CLOSE) ?
			MISSION_BLOCKCAR_HANDBRAKESTOP : MISSION_BLOCKPLAYER_HANDBRAKESTOP;
}

void CarCtrl_SteerAICarWithPhysicsTryingToBlockTarget_Stop(CVehicle* pVehicle, float targetX, float targetY, float targetSpeedX, float targetSpeedY, float* pSwerve, float* pAccel, float* pBrake, bool* pHandbrake)
{
	*pSwerve = 0.0f;
	*pAccel = 0.0f;
	*pBrake = 1.0f;
	*pHandbrake = true;
	float distanceToTargetSqr = V2MagSqr(V2SubV(V2(targetX, targetY), EntityPos(pVehicle)));
	if (distanceToTargetSqr > SQR(DISTANCE_TO_SWITCH_FROM_STOP_TO_BLOCK)){
		VEH(pVehicle)->AutoPilot.m_nCarMission = (VEH(pVehicle)->AutoPilot.m_nCarMission == MISSION_BLOCKCAR_HANDBRAKESTOP) ?
			MISSION_BLOCKCAR_CLOSE : MISSION_BLOCKPLAYER_CLOSE;
		return;
	}
	if (VEH(pVehicle)->AutoPilot.m_nCarMission == MISSION_BLOCKCAR_HANDBRAKESTOP){
		if (VMagSqr2D(MOVESPEED(pVehicle)) < SQR(0.01f) &&
		  V2MagSqr(V2(targetSpeedX, targetSpeedY)) < SQR(0.02f) &&
		  VEH(pVehicle)->bIsLawEnforcer){
			CarAI_TellOccupantsToLeaveCar(pVehicle);
			VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = 0;
			VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_NONE;
		}
	}else{
		if (FindPlayerVehicle() && VMag(MOVESPEED(FindPlayerVehicle())) < 0.05f)
#ifdef FIX_BUGS
			VEH(pVehicle)->m_nTimeBlocked += Timer_GetTimeStepInMilliseconds();
#else
			VEH(pVehicle)->m_nTimeBlocked += 1000.0f / 60.0f * (*Timer_GetTimeStep()); // very doubtful constant
#endif
		else
			VEH(pVehicle)->m_nTimeBlocked = 0;
		if (FindPlayerVehicle() == nil || Vehicle_IsUpsideDown(FindPlayerVehicle()) ||
		  VMag(MOVESPEED(FindPlayerVehicle())) < 0.05f &&
		  VEH(pVehicle)->m_nTimeBlocked > TIME_COPS_WAIT_TO_EXIT_AFTER_STOPPING){
			if (VEH(pVehicle)->bIsLawEnforcer && distanceToTargetSqr < SQR(DISTANCE_TO_SWITCH_FROM_STOP_TO_BLOCK)){
				CarAI_TellOccupantsToLeaveCar(pVehicle);
				VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = 0;
				VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_NONE;
			}
		}
	}
}

void
CarCtrl_RegisterVehicleOfInterest(CVehicle* pVehicle)
{
	// Delegate the registration of the vehicle to the C implementation
	CarCtrl_RegisterKept((void **)apCarsToKeep, aCarsToKeepTime, MAX_CARS_TO_KEEP, pVehicle, (*Timer_GetTimeInMilliseconds()));
}

bool
CarCtrl_IsThisVehicleInteresting(CVehicle* pVehicle)
{
	// Delegate to the C implementation
	return CarCtrl_IsInPointerList((void *const *)apCarsToKeep, MAX_CARS_TO_KEEP, pVehicle);
}

void CarCtrl_RemoveFromInterestingVehicleList(CVehicle* pVehicle)
{
	// Delegate to the C implementation
	CarCtrl_RemoveFromPointerList((void **)apCarsToKeep, MAX_CARS_TO_KEEP, pVehicle);
}

void CarCtrl_ClearInterestingVehicleList()
{
	for (int i = 0; i < MAX_CARS_TO_KEEP; i++) {
		apCarsToKeep[i] = nil;
	}
}

void CarCtrl_SwitchVehicleToRealPhysics(CVehicle* pVehicle)
{
	VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_CRUISE;
	VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_NONE;
	VEH(pVehicle)->AutoPilot.m_nAntiReverseTimer = (*Timer_GetTimeInMilliseconds());
	VEH(pVehicle)->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds());
}

void CarCtrl_JoinCarWithRoadSystem(CVehicle* pVehicle)
{
	VEH(pVehicle)->AutoPilot.m_nPrevRouteNode = VEH(pVehicle)->AutoPilot.m_nCurrentRouteNode = VEH(pVehicle)->AutoPilot.m_nNextRouteNode = 0;
	VEH(pVehicle)->AutoPilot.m_nCurrentPathNodeInfo = VEH(pVehicle)->AutoPilot.m_nPreviousPathNodeInfo = VEH(pVehicle)->AutoPilot.m_nNextPathNodeInfo = 0;
	int nodeId = PF_FindNodeClosestToCoorsFavourDirection(EntityPos(pVehicle), 0, MAT(pVehicle)->fx, MAT(pVehicle)->fy);
	CPathNodeData* pNode = &ThePaths.m_pathNodes[nodeId];
	int prevNodeId = -1;
	float minDistance = 999999.9f;
	for (int i = 0; i < pNode->numLinks; i++){
		int candidateId = ConnectedNode(i + pNode->firstLink);
		CPathNodeData* pCandidateNode = &ThePaths.m_pathNodes[candidateId];
		float distance = VMag2D(VSub(NodePos(pCandidateNode), NodePos(pNode)));
		if (distance < minDistance){
			minDistance = distance;
			prevNodeId = candidateId;
		}
	}
	if (prevNodeId < 0)
		return;
	CVector2D forward = V2Of(Forward(pVehicle));
	CPathNodeData* pPrevNode = &ThePaths.m_pathNodes[prevNodeId];
	if (forward.x == 0.0f && forward.y == 0.0f)
		forward.x = 1.0f;
	if (V2Dot(V2Of(VSub(NodePos(pNode), NodePos(pPrevNode))), forward) < 0.0f){
		int tmp;
		tmp = prevNodeId;
		prevNodeId = nodeId;
		nodeId = tmp;
	}
	VEH(pVehicle)->AutoPilot.m_nPrevRouteNode = 0;
	VEH(pVehicle)->AutoPilot.m_nCurrentRouteNode = prevNodeId;
	VEH(pVehicle)->AutoPilot.m_nNextRouteNode = nodeId;
	VEH(pVehicle)->AutoPilot.m_nPathFindNodesCount = 0;
	CarCtrl_FindLinksToGoWithTheseNodes(pVehicle);
	VEH(pVehicle)->AutoPilot.m_nNextLane = VEH(pVehicle)->AutoPilot.m_nCurrentLane = 0;
}

bool CarCtrl_JoinCarWithRoadSystemGotoCoors(CVehicle* pVehicle, CVector vecTarget, bool isProperNow)
{
	VEH(pVehicle)->AutoPilot.m_vecDestinationCoors = APFromV(vecTarget);
	PF_DoPathSearch(0, EntityPos(pVehicle), -1, vecTarget, VEH(pVehicle)->AutoPilot.m_aPathFindNodesInfo,
		&VEH(pVehicle)->AutoPilot.m_nPathFindNodesCount, NUM_PATH_NODES_IN_AUTOPILOT, pVehicle, nil, 999999.9f, -1);
	PF_RemoveBadStartNode(EntityPos(pVehicle),
		VEH(pVehicle)->AutoPilot.m_aPathFindNodesInfo, &VEH(pVehicle)->AutoPilot.m_nPathFindNodesCount);
	if (VEH(pVehicle)->AutoPilot.m_nPathFindNodesCount < 2){
		VEH(pVehicle)->AutoPilot.m_nPrevRouteNode = VEH(pVehicle)->AutoPilot.m_nCurrentRouteNode = VEH(pVehicle)->AutoPilot.m_nNextRouteNode = 0;
		VEH(pVehicle)->AutoPilot.m_nPathFindNodesCount = 0;
		return true;
	}
	VEH(pVehicle)->AutoPilot.m_nPrevRouteNode = 0;
	VEH(pVehicle)->AutoPilot.m_nCurrentRouteNode = (CPathNodeData*)VEH(pVehicle)->AutoPilot.m_aPathFindNodesInfo[0] - ThePaths.m_pathNodes;
	AutoPilot_RemoveOnePathNode(&VEH(pVehicle)->AutoPilot);
	VEH(pVehicle)->AutoPilot.m_nNextRouteNode = (CPathNodeData*)VEH(pVehicle)->AutoPilot.m_aPathFindNodesInfo[0] - ThePaths.m_pathNodes;
	AutoPilot_RemoveOnePathNode(&VEH(pVehicle)->AutoPilot);
	CarCtrl_FindLinksToGoWithTheseNodes(pVehicle);
	VEH(pVehicle)->AutoPilot.m_nNextLane = VEH(pVehicle)->AutoPilot.m_nCurrentLane = 0;
	return false;
}

void CarCtrl_FindLinksToGoWithTheseNodes(CVehicle* pVehicle)
{
	if (VEH(pVehicle)->m_nRouteSeed)
		General_SetRandomSeed(VEH(pVehicle)->m_nRouteSeed);
	int nextLink;
	CPathNodeData* pCurNode = &ThePaths.m_pathNodes[VEH(pVehicle)->AutoPilot.m_nCurrentRouteNode];
	for (nextLink = 0; nextLink < 12; nextLink++)
		if (ConnectedNode(nextLink + pCurNode->firstLink) == VEH(pVehicle)->AutoPilot.m_nNextRouteNode)
			break;
	VEH(pVehicle)->AutoPilot.m_nNextPathNodeInfo = ThePaths.m_carPathConnections[nextLink + pCurNode->firstLink];
	VEH(pVehicle)->AutoPilot.m_nNextDirection = (VEH(pVehicle)->AutoPilot.m_nCurrentRouteNode >= VEH(pVehicle)->AutoPilot.m_nNextRouteNode) ? 1 : -1;
	int curLink;
	int curConnection;
	if (pCurNode->numLinks == 1) {
		curLink = 0;
		curConnection = ThePaths.m_carPathConnections[pCurNode->firstLink];
	}else{
		int closestLink = -1;
		float md = 999999.9f;

		for (curLink = 0; curLink < pCurNode->numLinks; curLink++) {
			int node = ConnectedNode(curLink + pCurNode->firstLink);
			CPathNodeData* pNode = &ThePaths.m_pathNodes[node];
			if (node == VEH(pVehicle)->AutoPilot.m_nNextRouteNode)
				continue;
			CVector vCurPos = NodePos(pCurNode);
			CVector vNextPos = NodePos(pNode);
			float dist = DistToLine(vCurPos, vNextPos, EntityPos(pVehicle));
			if (dist < md) {
				md = dist;
				closestLink = curLink;
			}
		}
		curConnection = ThePaths.m_carPathConnections[closestLink + pCurNode->firstLink];
	}
	VEH(pVehicle)->AutoPilot.m_nCurrentPathNodeInfo = curConnection;
	VEH(pVehicle)->AutoPilot.m_nCurrentDirection = (ConnectedNode(curLink + pCurNode->firstLink) >= VEH(pVehicle)->AutoPilot.m_nCurrentRouteNode) ? 1 : -1;
}

void CarCtrl_GenerateEmergencyServicesCar(void)
{
	if (Wanted_GetWantedLevel(PlayerPed_GetWanted(FindPlayerPed())) > 3)
		return;
	if (Game_IsInInterior())
		return;
	if (CarCtrl_NumFiretrucksOnDuty + CarCtrl_NumAmbulancesOnDuty + CarCtrl_NumParkedCars + CarCtrl_NumMissionCars +
		CarCtrl_NumLawEnforcerCars + CarCtrl_NumRandomCars > PopulationLimits_MaxCars) // rouz edit (ChatGPT)
		return;
	if (CarCtrl_NumAmbulancesOnDuty == 0 && rouz.no_ambulance == 0){
		if (AccidentManager_CountActiveAccidents(&gAccidentManager) < 2){
			if (Streaming_HasModelLoaded(MI_AMBULAN)) // rouz edit (ChatGPT)
				Streaming_SetModelIsDeletable(MI_MEDIC); // rouz edit (ChatGPT)
		}else{
			float distance = 30.0f;
			CAccident* pNearestAccident = AccidentManager_FindNearestAccident(&gAccidentManager,EvFromV(PlayerCoors()),&distance);
			if (pNearestAccident){
				if (CarCtrl_CountCarsOfType(MI_AMBULAN) < 2 && (*Timer_GetTimeInMilliseconds()) > CarCtrl_LastTimeAmbulanceCreated + 30000){
					Streaming_RequestModel(MI_AMBULAN, STREAMFLAGS_DEPENDENCY); // rouz edit (ChatGPT)
					Streaming_RequestModel(MI_MEDIC, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
					if (Streaming_HasModelLoaded(MI_AMBULAN) && Streaming_HasModelLoaded(MI_MEDIC)){ // rouz edit (ChatGPT)
						if (CarCtrl_GenerateOneEmergencyServicesCar(MI_AMBULAN, EntityPos(pNearestAccident->m_pVictim))){
							CarCtrl_LastTimeAmbulanceCreated = (*Timer_GetTimeInMilliseconds());
						}
					}
				}
			}
		}
	}
	if (CarCtrl_NumFiretrucksOnDuty == 0){
		if (FireManager_GetTotalActiveFires(&gFireManager) < 3){
			if (Streaming_HasModelLoaded(MI_FIRETRUCK)) // rouz edit (ChatGPT)
				Streaming_SetModelIsDeletable(MI_FIREMAN); // rouz edit (ChatGPT)
		}else{
			float distance = 30.0f;
			CFire* pNearestFire = FireManager_FindNearestFire(&gFireManager,FireFromV(PlayerCoors()), &distance);
			if (pNearestFire) {
				if (CarCtrl_CountCarsOfType(MI_FIRETRUCK) < 2 && (*Timer_GetTimeInMilliseconds()) > CarCtrl_LastTimeFireTruckCreated + 35000){
					Streaming_RequestModel(MI_FIRETRUCK, STREAMFLAGS_DEPENDENCY); // rouz edit (ChatGPT)
					Streaming_RequestModel(MI_FIREMAN, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
					if (Streaming_HasModelLoaded(MI_FIRETRUCK) && Streaming_HasModelLoaded(MI_FIREMAN)){ // rouz edit (ChatGPT)
						if (CarCtrl_GenerateOneEmergencyServicesCar(MI_FIRETRUCK, FireToV(pNearestFire->m_vecPos))){
							CarCtrl_LastTimeFireTruckCreated = (*Timer_GetTimeInMilliseconds());
#ifdef SECUROM
							if ((myrand() & 7) == 5){
								// if pirated game
								Pickups_Init();
							}
#endif
						}
					}
				}
			}
		}
	}
}

bool CarCtrl_GenerateOneEmergencyServicesCar(uint32 mi, CVector vecPos)
{
	CVector pPlayerPos = PlayerCentreOfWorld(World_PlayerInFocus);
	bool created = false;
	int attempts = 0;
	CVector spawnPos;
	int curNode, nextNode;
	float posBetweenNodes;
	while (!created && attempts < 5){
		if (PathFind_GenerateCarCreationCoors(pPlayerPos.x, pPlayerPos.y, 0.707f, 0.707f,
			REQUEST_ONSCREEN_DISTANCE, -1.0f, true, &spawnPos, &curNode, &nextNode, &posBetweenNodes, false)){
			int16 colliding[2];
			if (!PathFind_GetNode(curNode)->bWaterPath) {
				World_FindObjectsKindaCollidingP(&spawnPos, 10.0f, true, colliding, 2, nil, false, true, true, false, false);
				if (colliding[0] == 0)
					created = true;
			}
		}
		attempts += 1;
	}
	if (attempts >= 5)
		return false;
//+ rouz edit (ChatGPT)
	// Allocate the emergency automobile from the vehicle pool without invoking C++ new.
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	CAutomobile* pVehicle = (CAutomobile*)((CVehicle*)CPool_New(Pools_GetVehiclePool()));
	//- rouz edit (ChatGPT)
	assert(pVehicle);
	Automobile_ConstructInSlot(pVehicle, mi, RANDOM_VEHICLE);
//- rouz edit (ChatGPT)
	VEH(pVehicle)->AutoPilot.m_vecDestinationCoors = APFromV(vecPos);
	SetPos(pVehicle, spawnPos);
	VEH(pVehicle)->AutoPilot.m_nCarMission = (CarCtrl_JoinCarWithRoadSystemGotoCoors((CVehicle*)pVehicle, vecPos, false)) ? MISSION_GOTOCOORDS_STRAIGHT : MISSION_GOTOCOORDS;
	VEH(pVehicle)->AutoPilot.m_fMaxTrafficSpeed = VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = 25;
	VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_NONE;
	VEH(pVehicle)->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	CVector2D direction = V2Of(VSub(vecPos, spawnPos));
	direction = V2Normalise(direction);
	SetForward(pVehicle, V3(direction.x, direction.y, 0.0f));
	SetRight(pVehicle, V3(direction.y, -direction.x, 0.0f)); // rouz edit (ChatGPT)
	SetUp(pVehicle, V3(0.0f, 0.0f, 1.0f)); // rouz edit (ChatGPT)
	spawnPos.z = posBetweenNodes * NodeZ(&ThePaths.m_pathNodes[curNode]) + (1.0f - posBetweenNodes) * NodeZ(&ThePaths.m_pathNodes[nextNode]);
	float groundZ = INFINITE_Z;
	CColPoint colPoint;
	CEntity* pEntity;
	if (ProcessVerticalLine(spawnPos, 1000.0f, &colPoint, &pEntity, true, false, false, false, true, false, nil))
		groundZ = colPoint.point.z;
	if (ProcessVerticalLine(spawnPos, -1000.0f, &colPoint, &pEntity, true, false, false, false, true, false, nil)) {
		if (ABS(colPoint.point.z - spawnPos.z) < ABS(groundZ - spawnPos.z))
			groundZ = colPoint.point.z;
	}
	if (groundZ == INFINITE_Z) {
//+ rouz edit (ChatGPT)
		// Destroy and release the emergency automobile without invoking C++ delete.
		Entity_DestructEntity((CEntity*)pVehicle);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPool_Delete(Pools_GetVehiclePool(), pVehicle);
		//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
		return false;
	}
	spawnPos.z = groundZ + -EntityColModel(pVehicle)->boundingBox.min.z;
	SetPos(pVehicle, spawnPos);
	MOVESPEED(pVehicle) = V3(0.0f, 0.0f, 0.0f);
	ENT(pVehicle)->m_status = STATUS_PHYSICS;
	switch (mi){
	case MI_FIRETRUCK:
		VEH(pVehicle)->bIsFireTruckOnDuty = true;
		++CarCtrl_NumFiretrucksOnDuty;
		CarAI_AddFiretruckOccupants((CVehicle*)pVehicle);
		break;
	case MI_AMBULAN:
		VEH(pVehicle)->bIsAmbulanceOnDuty = true;
		++CarCtrl_NumAmbulancesOnDuty;
		CarAI_AddAmbulanceOccupants((CVehicle*)pVehicle);
		break;
	}
	VEH(pVehicle)->m_bSirenOrAlarm = true;
	World_Add((CEntity*)pVehicle);
	printf("CREATED EMERGENCY VEHICLE\n");
	return true;
}

void CarCtrl_UpdateCarCount(CVehicle* pVehicle, bool remove)
{
	if (remove){
		switch (VEH(pVehicle)->VehicleCreatedBy){
		case RANDOM_VEHICLE:
			if (VEH(pVehicle)->bIsLawEnforcer) {
				if (--CarCtrl_NumLawEnforcerCars < 0)
					CarCtrl_NumLawEnforcerCars = 0;
			}
			if (--CarCtrl_NumRandomCars < 0)
				CarCtrl_NumRandomCars = 0;
			return;
		case MISSION_VEHICLE:
			if (--CarCtrl_NumMissionCars < 0)
				CarCtrl_NumMissionCars = 0;
			return;
		case PARKED_VEHICLE:
			if (--CarCtrl_NumParkedCars < 0)
				CarCtrl_NumParkedCars = 0;
			return;
		case PERMANENT_VEHICLE:
			if (--CarCtrl_NumPermanentCars < 0)
				CarCtrl_NumPermanentCars = 0;
			return;
		}
	}
	else{
		switch (VEH(pVehicle)->VehicleCreatedBy){
		case RANDOM_VEHICLE:
			if (VEH(pVehicle)->bIsLawEnforcer)
				++CarCtrl_NumLawEnforcerCars;
			++CarCtrl_NumRandomCars;
			return;
		case MISSION_VEHICLE:
			++CarCtrl_NumMissionCars;
			return;
		case PARKED_VEHICLE:
			++CarCtrl_NumParkedCars;
			return;
		case PERMANENT_VEHICLE:
			++CarCtrl_NumPermanentCars;
			return;
		}
	}
}

bool CarCtrl_ThisRoadObjectCouldMove(int16 mi)
{
#ifdef GTA_BRIDGE
	return mi == MI_BRIDGELIFT || mi == MI_BRIDGEROADSEGMENT;
#else
	return false;
#endif
}

bool CarCtrl_MapCouldMoveInThisArea(float x, float y)
{
#ifdef GTA_BRIDGE	// actually they forgot that in VC...
	// bridge moves up and down
	return x > -342.0f && x < -219.0f &&
		y > -677.0f && y < -580.0f;
#else
	return false;
#endif
}

float CarCtrl_FindSpeedMultiplierWithSpeedFromNodes(int8 type)
{
	// Delegate to the C implementation
	return CarCtrlLogic_FindSpeedMultiplierWithSpeedFromNodes(type);
}

//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
