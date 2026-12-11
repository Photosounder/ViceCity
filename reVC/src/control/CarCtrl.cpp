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
	static int32 unk = 0;
	bool bTopDownCamera = false;
	CPlayerInfo* pPlayer = &World_Players[World_PlayerInFocus];
	CVector vecTargetPos = FindPlayerCentreOfWorld(World_PlayerInFocus);
	CVector2D vecPlayerSpeed = FindPlayerSpeed();
	CZoneInfo zone;
	Zones_GetZoneInfoForTimeOfDay(ZonesPosition_FromVector(*(&vecTargetPos)), &zone);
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

	CWanted* pWanted = pPlayer->m_pPed->m_pWanted;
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
		vecPlayerVehicleSpeed = FindPlayerVehicle()->GetMoveSpeed();
		fPlayerVehicleSpeed = vecPlayerVehicleSpeed.Magnitude();
	}
	if (TheCamera.GetForward().z < -0.9f){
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
		frontX = TheCamera.CamFrontXNorm;
		frontY = TheCamera.CamFrontYNorm;
		switch ((*Timer_GetFrameCounter()) & 1) {
		case 0:
			/* Spawn a vehicle relatively far away from player. */
			/* Forward to his current direction (camera direction). */
			angleLimit = 0.707f; /* 45 degrees */
			invertAngleLimitTest = true;
			preferredDistance = REQUEST_ONSCREEN_DISTANCE * TheCamera.GenerationDistMultiplier;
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
			preferredDistance = REQUEST_ONSCREEN_DISTANCE * TheCamera.GenerationDistMultiplier;
			break;
		case 2:
			/* Spawn a vehicle relatively far away from player. */
			/* Forward to his current direction (camera direction). */
			angleLimit = 0.707f; /* 45 degrees */
			invertAngleLimitTest = true;
			preferredDistance = REQUEST_ONSCREEN_DISTANCE * TheCamera.GenerationDistMultiplier;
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
			preferredDistance = REQUEST_ONSCREEN_DISTANCE * TheCamera.GenerationDistMultiplier;
			break;
		case 1:
			/* Spawn a vehicle relatively far away from player. */
			/* Forward to his current direction (camera direction). */
			angleLimit = 0.707f; /* 45 degrees */
			invertAngleLimitTest = true;
			preferredDistance = REQUEST_ONSCREEN_DISTANCE * TheCamera.GenerationDistMultiplier;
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
		frontX = TheCamera.CamFrontXNorm;
		frontY = TheCamera.CamFrontYNorm;
		switch ((*Timer_GetFrameCounter()) & 1) {
		case 0:
			/* Spawn a vehicle relatively far away from player. */
			/* Forward to his current direction (camera direction). */
			angleLimit = 0.707f; /* 45 degrees */
			invertAngleLimitTest = true;
			preferredDistance = REQUEST_ONSCREEN_DISTANCE * TheCamera.GenerationDistMultiplier;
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
	if (!ThePaths.GenerateCarCreationCoors(vecTargetPos.x, vecTargetPos.y, frontX, frontY,
		preferredDistance, angleLimit, invertAngleLimitTest, &spawnPosition, &curNodeId, &nextNodeId,
		&positionBetweenNodes, carClass == CARCLASS_COPS && Wanted_GetWantedLevel(pWanted) >= 1))
		return;
	CPathNode* pCurNode = &ThePaths.m_pathNodes[curNodeId];
	CPathNode* pNextNode = &ThePaths.m_pathNodes[nextNodeId];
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
	World_FindObjectsKindaColliding(spawnPosition, bBoatGenerated ? 40.0f : 10.0f, true, &colliding, 2, nil, false, true, true, false, false);
	if (colliding)
	{
		if (debug_cargen) debug("Car gen stopped because colliding\n");
		/* If something is already present in spawn position, do not create vehicle*/
		return;
	}
	if (!bBoatGenerated && !ThePaths.TestCoorsCloseness(vecTargetPos, false, spawnPosition))
	{
		if (debug_cargen) debug("Car gen stopped because TestCoorsCloseness\n");
		//pVehicle->GetModelInfo()->SetVehicleColour(68, 68);
		/* Testing if spawn position can reach target position via valid path. */
		return;
	}
	int16 idInNode = 0;

	while (idInNode < pCurNode->numLinks &&
		ThePaths.ConnectedNode(idInNode + pCurNode->firstLink) != nextNodeId)
		idInNode++;
	int16 connectionId = ThePaths.m_carPathConnections[idInNode + pCurNode->firstLink];
	CCarPathLink* pPathLink = &ThePaths.m_carPathLinks[connectionId];
	int16 lanesOnCurrentRoad = pPathLink->pathNodeIndex == nextNodeId ? pPathLink->numLeftLanes : pPathLink->numRightLanes;
	CVehicleModelInfo* pModelInfo = (CVehicleModelInfo*)((CBaseModelInfo*)ModelRegistry_Get(carModel)); // rouz edit (ChatGPT)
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
		std::allocator<CBoat>().construct((CBoat*)pVehicle, carModel, RANDOM_VEHICLE);
	} else if (ModelRegistry_IsBikeModel(carModel)) { // rouz edit (ChatGPT)
		// Allocate the generated bike from the vehicle pool without invoking C++ new.
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		pVehicle = ((CVehicle*)CPool_New(Pools_GetVehiclePool()));
		//- rouz edit (ChatGPT)
		assert(pVehicle);
		std::allocator<CBike>().construct((CBike*)pVehicle, carModel, RANDOM_VEHICLE);
	} else {
		// Allocate the generated automobile from the vehicle pool without invoking C++ new.
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		pVehicle = ((CVehicle*)CPool_New(Pools_GetVehiclePool()));
		//- rouz edit (ChatGPT)
		assert(pVehicle);
		std::allocator<CAutomobile>().construct((CAutomobile*)pVehicle, carModel, RANDOM_VEHICLE);
	}
//- rouz edit (ChatGPT)
	pVehicle->AutoPilot.m_nPrevRouteNode = 0;
	pVehicle->AutoPilot.m_nCurrentRouteNode = curNodeId;
	pVehicle->AutoPilot.m_nNextRouteNode = nextNodeId;
	switch (carClass) {
	case CARCLASS_COPS:
		pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		if (Wanted_GetWantedLevel(World_Players[World_PlayerInFocus].m_pPed->m_pWanted) != 0){
			pVehicle->AutoPilot.m_nCruiseSpeed = CarAI_FindPoliceCarSpeedForWantedLevel(pVehicle);
			pVehicle->AutoPilot.m_fMaxTrafficSpeed = pVehicle->AutoPilot.m_nCruiseSpeed / 2;
			pVehicle->AutoPilot.m_nCarMission = CarAI_FindPoliceCarMissionForWantedLevel();
			pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
		}else{
			pVehicle->AutoPilot.m_nCruiseSpeed = General_GetRandomNumberInRangeInt(12, 16);
			pVehicle->AutoPilot.m_fMaxTrafficSpeed = pVehicle->AutoPilot.m_nCruiseSpeed;
			pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
			pVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
		}
		if (carModel == MI_FBIRANCH){
			pVehicle->m_currentColour1 = 0;
			pVehicle->m_currentColour2 = 0;
		}
		pVehicle->bCreatedAsPoliceVehicle = true;
		break;
	case CARCLASS_COPS_BOAT:
		pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		pVehicle->AutoPilot.m_nCruiseSpeed = General_GetRandomNumberInRangeInt(4, 16);
		pVehicle->AutoPilot.m_fMaxTrafficSpeed = pVehicle->AutoPilot.m_nCruiseSpeed;
		pVehicle->AutoPilot.m_nCarMission = CarAI_FindPoliceBoatMissionForWantedLevel();
		pVehicle->bCreatedAsPoliceVehicle = true;
		break;
	default:
		pVehicle->AutoPilot.m_nCruiseSpeed = General_GetRandomNumberInRangeInt(9, 14);
		if (carClass == CARCLASS_EXEC)
			pVehicle->AutoPilot.m_nCruiseSpeed = General_GetRandomNumberInRangeInt(12, 18);
		else if (carClass == CARCLASS_POOR)
			pVehicle->AutoPilot.m_nCruiseSpeed = General_GetRandomNumberInRangeInt(7, 10);
		if (pVehicle->GetColModel()->boundingBox.max.y - pVehicle->GetColModel()->boundingBox.min.y > 10.0f || carClass == CARCLASS_BIG) {
			pVehicle->AutoPilot.m_nCruiseSpeed *= 3;
			pVehicle->AutoPilot.m_nCruiseSpeed /= 4;
		}
		pVehicle->AutoPilot.m_fMaxTrafficSpeed = pVehicle->AutoPilot.m_nCruiseSpeed;
		pVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
		pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
		break;
	}
	if (pVehicle && pVehicle->GetModelIndex() == MI_MRWHOOP)
		pVehicle->m_bSirenOrAlarm = true;
	pVehicle->AutoPilot.m_nNextPathNodeInfo = connectionId;
	pVehicle->AutoPilot.m_nNextLane = pVehicle->AutoPilot.m_nCurrentLane = General_GetRandomNumber() % lanesOnCurrentRoad;
	CBox* boundingBox = &((CColModel*)ModelRegistry_Collision(ModelRegistry_Get(pVehicle->GetModelIndex())))->boundingBox; // rouz edit (ChatGPT)
	float carLength = 1.0f + (boundingBox->max.y - boundingBox->min.y) / 2;
	float distanceBetweenNodes = (pCurNode->GetPosition() - pNextNode->GetPosition()).Magnitude2D();
	/* If car is so long that it doesn't fit between two car nodes, place it directly in the middle. */
	/* Otherwise put it at least in a way that full vehicle length fits between two nodes. */
	// Delegate the position between the nodes to the C implementation
	positionBetweenNodes = CarCtrl_PositionBetweenNodes(distanceBetweenNodes, carLength, positionBetweenNodes);
	pVehicle->AutoPilot.m_nNextDirection = (curNodeId >= nextNodeId) ? 1 : -1;
	if (pCurNode->numLinks == 1){
		if (debug_cargen) debug("Car gen stopped because pCurNode->numLinks == 1\n");
		/* Do not create vehicle if there is nowhere to go. */
//+ rouz edit (ChatGPT)
		// Destroy and release the generated vehicle without invoking C++ delete.
		pVehicle->DestructEntity();
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPool_Delete(Pools_GetVehiclePool(), pVehicle);
		//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
		return;
	}
	int16 nextConnection = pVehicle->AutoPilot.m_nNextPathNodeInfo;
	int16 newLink;
	while (nextConnection == pVehicle->AutoPilot.m_nNextPathNodeInfo){
		newLink = General_GetRandomNumber() % pCurNode->numLinks;
		nextConnection = ThePaths.m_carPathConnections[newLink + pCurNode->firstLink];
	}
	pVehicle->AutoPilot.m_nCurrentPathNodeInfo = nextConnection;
	pVehicle->AutoPilot.m_nCurrentDirection = (ThePaths.ConnectedNode(newLink + pCurNode->firstLink) >= curNodeId) ? 1 : -1;
	CVector2D vecBetweenNodes = pNextNode->GetPosition() - pCurNode->GetPosition();
	float forwardX, forwardY;
	float distBetweenNodes = vecBetweenNodes.Magnitude();
	if (distanceBetweenNodes == 0.0f){
		forwardX = 1.0f;
		forwardY = 0.0f;
	}else{
		forwardX = vecBetweenNodes.x / distBetweenNodes;
		forwardY = vecBetweenNodes.y / distBetweenNodes;
	}
	/* I think the following might be some form of SetRotateZOnly. */
	/* Setting up direction between two car nodes. */
	pVehicle->GetForward() = CVector(forwardX, forwardY, 0.0f);
	pVehicle->GetRight() = CVector(forwardY, -forwardX, 0.0f); // rouz edit (ChatGPT)
	pVehicle->GetUp() = CVector(0.0f, 0.0f, 1.0f); // rouz edit (ChatGPT)

	float currentPathLinkForwardX = pVehicle->AutoPilot.m_nCurrentDirection * ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nCurrentPathNodeInfo].GetDirX();
	float currentPathLinkForwardY = pVehicle->AutoPilot.m_nCurrentDirection * ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nCurrentPathNodeInfo].GetDirY();
	float nextPathLinkForwardX = pVehicle->AutoPilot.m_nNextDirection * ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo].GetDirX();
	float nextPathLinkForwardY = pVehicle->AutoPilot.m_nNextDirection * ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo].GetDirY();

#ifdef FIX_BUGS
	CCarPathLink* pCurrentLink;
	CCarPathLink* pNextLink;
	CVector positionOnCurrentLinkIncludingLane;
	CVector positionOnNextLinkIncludingLane;
	float directionCurrentLinkX;
	float directionCurrentLinkY;
	float directionNextLinkX;
	float directionNextLinkY;
	if (positionBetweenNodes < 0.5f) {
		pCurrentLink = &ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nCurrentPathNodeInfo];
		pNextLink = &ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo];
		positionOnCurrentLinkIncludingLane = CVector(
			pCurrentLink->GetX() + ((pVehicle->AutoPilot.m_nCurrentLane + pCurrentLink->OneWayLaneOffset()) * LANE_WIDTH) * currentPathLinkForwardY,
			pCurrentLink->GetY() - ((pVehicle->AutoPilot.m_nCurrentLane + pCurrentLink->OneWayLaneOffset()) * LANE_WIDTH) * currentPathLinkForwardX,
			0.0f);
		positionOnNextLinkIncludingLane = CVector(
			pNextLink->GetX() + ((pVehicle->AutoPilot.m_nNextLane + pNextLink->OneWayLaneOffset()) * LANE_WIDTH) * nextPathLinkForwardY,
			pNextLink->GetY() - ((pVehicle->AutoPilot.m_nNextLane + pNextLink->OneWayLaneOffset()) * LANE_WIDTH) * nextPathLinkForwardX,
			0.0f);
		directionCurrentLinkX = pCurrentLink->GetDirX() * pVehicle->AutoPilot.m_nCurrentDirection;
		directionCurrentLinkY = pCurrentLink->GetDirY() * pVehicle->AutoPilot.m_nCurrentDirection;
		directionNextLinkX = pNextLink->GetDirX() * pVehicle->AutoPilot.m_nNextDirection;
		directionNextLinkY = pNextLink->GetDirY() * pVehicle->AutoPilot.m_nNextDirection;
		/* We want to make a path between two links that may not have the same forward directions a curve. */
		pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve = CarCtrl_CurveTime(Curves_CalcSpeedScaleFactor(
		CurvesVector_FromVector(*(&positionOnCurrentLinkIncludingLane)),
		CurvesVector_FromVector(*(&positionOnNextLinkIncludingLane)),
		directionCurrentLinkX,
		directionCurrentLinkY,
		directionNextLinkX,
		directionNextLinkY
	), pVehicle->AutoPilot.m_fMaxTrafficSpeed);
		pVehicle->AutoPilot.m_nTimeEnteredCurve = (*Timer_GetTimeInMilliseconds()) -
			(uint32)((0.5f + positionBetweenNodes) * pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve);
	}
	else {
		CarCtrl_PickNextNodeRandomly(pVehicle);
		pVehicle->AutoPilot.m_nTimeEnteredCurve = (*Timer_GetTimeInMilliseconds()) -
			(uint32)((positionBetweenNodes - 0.5f) * pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve);

		pCurrentLink = &ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nCurrentPathNodeInfo];
		pNextLink = &ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo];
		positionOnCurrentLinkIncludingLane = CVector(
			pCurrentLink->GetX() + ((pVehicle->AutoPilot.m_nCurrentLane + pCurrentLink->OneWayLaneOffset()) * LANE_WIDTH) * currentPathLinkForwardY,
			pCurrentLink->GetY() - ((pVehicle->AutoPilot.m_nCurrentLane + pCurrentLink->OneWayLaneOffset()) * LANE_WIDTH) * currentPathLinkForwardX,
			0.0f);
		positionOnNextLinkIncludingLane = CVector(
			pNextLink->GetX() + ((pVehicle->AutoPilot.m_nNextLane + pNextLink->OneWayLaneOffset()) * LANE_WIDTH) * nextPathLinkForwardY,
			pNextLink->GetY() - ((pVehicle->AutoPilot.m_nNextLane + pNextLink->OneWayLaneOffset()) * LANE_WIDTH) * nextPathLinkForwardX,
			0.0f);
		directionCurrentLinkX = pCurrentLink->GetDirX() * pVehicle->AutoPilot.m_nCurrentDirection;
		directionCurrentLinkY = pCurrentLink->GetDirY() * pVehicle->AutoPilot.m_nCurrentDirection;
		directionNextLinkX = pNextLink->GetDirX() * pVehicle->AutoPilot.m_nNextDirection;
		directionNextLinkY = pNextLink->GetDirY() * pVehicle->AutoPilot.m_nNextDirection;
	}
#else

	CCarPathLink* pCurrentLink = &ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nCurrentPathNodeInfo];
	CCarPathLink* pNextLink = &ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo];
	// Delegate the position in the lane to the C implementation
	float positionOnCurrentLinkIncludingLaneXY[2];
	CarCtrl_LanePosition(pCurrentLink->GetX(), pCurrentLink->GetY(), pVehicle->AutoPilot.m_nCurrentLane + pCurrentLink->OneWayLaneOffset(),
		currentPathLinkForwardX, currentPathLinkForwardY, LANE_WIDTH, positionOnCurrentLinkIncludingLaneXY);
	CVector positionOnCurrentLinkIncludingLane(positionOnCurrentLinkIncludingLaneXY[0], positionOnCurrentLinkIncludingLaneXY[1], 0.0f);
	// Delegate the position in the lane to the C implementation
	float positionOnNextLinkIncludingLaneXY[2];
	CarCtrl_LanePosition(pNextLink->GetX(), pNextLink->GetY(), pVehicle->AutoPilot.m_nNextLane + pNextLink->OneWayLaneOffset(),
		nextPathLinkForwardX, nextPathLinkForwardY, LANE_WIDTH, positionOnNextLinkIncludingLaneXY);
	CVector positionOnNextLinkIncludingLane(positionOnNextLinkIncludingLaneXY[0], positionOnNextLinkIncludingLaneXY[1], 0.0f);
	float directionCurrentLinkX = pCurrentLink->GetDirX() * pVehicle->AutoPilot.m_nCurrentDirection;
	float directionCurrentLinkY = pCurrentLink->GetDirY() * pVehicle->AutoPilot.m_nCurrentDirection;
	float directionNextLinkX = pNextLink->GetDirX() * pVehicle->AutoPilot.m_nNextDirection;
	float directionNextLinkY = pNextLink->GetDirY() * pVehicle->AutoPilot.m_nNextDirection;
	/* We want to make a path between two links that may not have the same forward directions a curve. */
	pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve = CarCtrl_CurveTime(Curves_CalcSpeedScaleFactor(
		CurvesVector_FromVector(*(&positionOnCurrentLinkIncludingLane)),
		CurvesVector_FromVector(*(&positionOnNextLinkIncludingLane)),
		directionCurrentLinkX,
		directionCurrentLinkY,
		directionNextLinkX,
		directionNextLinkY
	), pVehicle->AutoPilot.m_fMaxTrafficSpeed);
	pVehicle->AutoPilot.m_nTimeEnteredCurve = (*Timer_GetTimeInMilliseconds()) -
		(0.5f + positionBetweenNodes) * pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve;
#endif

	CVector directionCurrentLink(directionCurrentLinkX, directionCurrentLinkY, 0.0f);
	CVector directionNextLink(directionNextLinkX, directionNextLinkY, 0.0f);
	CVector positionIncludingCurve;
	CVector directionIncludingCurve;
	// Calculate the curve through C and retain the original output assignment order
    {
        // Keep both C outputs separate until the curve calculation completes
        CurvesVector curvePosition, curveDirection;
        Curves_CalcCurvePoint(
            CurvesVector_FromVector(*(&positionOnCurrentLinkIncludingLane)),
            CurvesVector_FromVector(*(&positionOnNextLinkIncludingLane)),
            CurvesVector_FromVector(*(&directionCurrentLink)),
            CurvesVector_FromVector(*(&directionNextLink)),
            CarCtrl_GetPositionAlongCurrentCurve(pVehicle),
            pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve,
            &curvePosition,
            &curveDirection
        );
        // Copy the position first and then the direction into the caller's vectors
        *(&positionIncludingCurve) = CVector(curvePosition.x, curvePosition.y, curvePosition.z);
        *(&directionIncludingCurve) = CVector(curveDirection.x, curveDirection.y, curveDirection.z);
    }
	CVector vectorBetweenNodes = pCurNode->GetPosition() - pNextNode->GetPosition();
	CVector finalPosition = positionIncludingCurve + vectorBetweenNodes * 2.0f / vectorBetweenNodes.Magnitude();
	finalPosition.z = positionBetweenNodes * pNextNode->GetZ() +
		(1.0f - positionBetweenNodes) * pCurNode->GetZ();
	float groundZ = INFINITE_Z;
	CColPoint colPoint;
	CEntity* pEntity;
	if (bBoatGenerated) {
		if (!WaterLevel_GetWaterLevel(finalPosition, &groundZ, true)) {
//+ rouz edit (ChatGPT)
			// Destroy and release the generated vehicle without invoking C++ delete.
			pVehicle->DestructEntity();
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CPool_Delete(Pools_GetVehiclePool(), pVehicle);
			//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
			return;
		}
	}
	else {
		if (World_ProcessVerticalLine(finalPosition, 1000.0f, colPoint, pEntity, true, false, false, false, true, false, nil))
			groundZ = colPoint.point.z;
		if (World_ProcessVerticalLine(finalPosition, -1000.0f, colPoint, pEntity, true, false, false, false, true, false, nil)) {
			if (ABS(colPoint.point.z - finalPosition.z) < ABS(groundZ - finalPosition.z))
				groundZ = colPoint.point.z;
		}
	}
	if (groundZ == INFINITE_Z || ABS(groundZ - finalPosition.z) > 7.0f) {
		if (debug_cargen) debug("Car gen stopped because no ground (groundZ = %.2f, finalPosition.z = %.2f)\n", groundZ, finalPosition.z);
		/* Failed to find ground or too far from expected position. */
//+ rouz edit (ChatGPT)
		// Destroy and release the generated vehicle without invoking C++ delete.
		pVehicle->DestructEntity();
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPool_Delete(Pools_GetVehiclePool(), pVehicle);
		//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
		return;
	}
	if (ModelRegistry_IsBoatModel(carModel)) { // rouz edit (ChatGPT)
		finalPosition.z = groundZ;
		pVehicle->bExtendedRange = true;
	}
	else
		finalPosition.z = groundZ + pVehicle->GetHeightAboveRoad();
	pVehicle->SetPosition(finalPosition);
	pVehicle->SetMoveSpeed(directionIncludingCurve / GAME_SPEED_TO_CARAI_SPEED);
	CVector2D speedDifferenceWithTarget = (CVector2D)pVehicle->GetMoveSpeed() - vecPlayerSpeed;
	CVector2D distanceToTarget = positionIncludingCurve - vecTargetPos;
	switch (carClass) {
	case CARCLASS_COPS:
		pVehicle->SetStatus((pVehicle->AutoPilot.m_nCarMission == MISSION_CRUISE) ? STATUS_SIMPLE : STATUS_PHYSICS);
		pVehicle->ChangeLawEnforcerState(1);
		break;
	case CARCLASS_COPS_BOAT:
		pVehicle->ChangeLawEnforcerState(1);
		pVehicle->SetStatus(STATUS_PHYSICS);
		break;
	default:
		bBoatGenerated ? pVehicle->SetStatus(STATUS_PHYSICS) : pVehicle->SetStatus(STATUS_SIMPLE);
		break;
	}
	CVisibilityPlugins::SetClumpAlpha(pVehicle->GetClump(), 0);
	if (!pVehicle->GetIsOnScreen()){
		if ((vecTargetPos - pVehicle->GetPosition()).Magnitude2D() > OFFSCREEN_DESPAWN_RANGE * (pVehicle->bExtendedRange ? EXTENDED_RANGE_DESPAWN_MULTIPLIER : 1.0f)) {
			if (debug_cargen) debug("Car gen stopped because car too far offscreen\n");
			/* Too far away cars that are not visible aren't needed. */
//+ rouz edit (ChatGPT)
			// Destroy and release the generated vehicle without invoking C++ delete.
			pVehicle->DestructEntity();
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CPool_Delete(Pools_GetVehiclePool(), pVehicle);
			//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
			return;
		}
	}else{
		if ((vecTargetPos - pVehicle->GetPosition()).Magnitude2D() > TheCamera.GenerationDistMultiplier * (pVehicle->bExtendedRange ? EXTENDED_RANGE_DESPAWN_MULTIPLIER : 1.0f) * ONSCREEN_DESPAWN_RANGE ||
			(vecTargetPos - pVehicle->GetPosition()).Magnitude2D() < TheCamera.GenerationDistMultiplier * MINIMAL_DISTANCE_TO_SPAWN_ONSCREEN) {
			if (debug_cargen) debug("Car gen stopped because car too far on screen\n");
//+ rouz edit (ChatGPT)
			// Destroy and release the generated vehicle without invoking C++ delete.
			pVehicle->DestructEntity();
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CPool_Delete(Pools_GetVehiclePool(), pVehicle);
			//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
			return;
		}
		if ((TheCamera.GetPosition() - pVehicle->GetPosition()).Magnitude2D() < 82.5f * TheCamera.GenerationDistMultiplier || bTopDownCamera) {
			if (debug_cargen) debug("Car gen stopped because car too far from camera (%.2f)\n", (TheCamera.GetPosition() - pVehicle->GetPosition()).Magnitude2D());
//+ rouz edit (ChatGPT)
			// Destroy and release the generated vehicle without invoking C++ delete.
			pVehicle->DestructEntity();
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CPool_Delete(Pools_GetVehiclePool(), pVehicle);
			//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
			return;
		}
		if (pVehicle->GetModelIndex() == MI_MARQUIS) { // so marquis can only spawn if player doesn't see it?
//+ rouz edit (ChatGPT)
			// Destroy and release the generated vehicle without invoking C++ delete.
			pVehicle->DestructEntity();
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CPool_Delete(Pools_GetVehiclePool(), pVehicle);
			//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
			return;
		}
	}
	CVehicleModelInfo* pVehicleModel = pVehicle->GetModelInfo();
	float radiusToTest = pVehicleModel->GetColModel()->boundingSphere.radius;
	if (testForCollision){
		World_FindObjectsKindaColliding(pVehicle->GetPosition(), radiusToTest + 20.0f, true, &colliding, 2, nil, false, true, false, false, false);
		if (colliding){
			if (debug_cargen) debug("Car gen stopped because extended model sphere colliding\n");
//+ rouz edit (ChatGPT)
			// Destroy and release the generated vehicle without invoking C++ delete.
			pVehicle->DestructEntity();
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CPool_Delete(Pools_GetVehiclePool(), pVehicle);
			//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
			return;
		}
	}
	World_FindObjectsKindaColliding(pVehicle->GetPosition(), radiusToTest, true, &colliding, 2, nil, false, true, false, false, false);
	if (colliding){
		if (debug_cargen) debug("Car gen stopped because model sphere colliding\n");
//+ rouz edit (ChatGPT)
		// Destroy and release the generated vehicle without invoking C++ delete.
		pVehicle->DestructEntity();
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
		pVehicle->DestructEntity();
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPool_Delete(Pools_GetVehiclePool(), pVehicle);
		//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
		return;
	}
	pVehicleModel->AvoidSameVehicleColour(&pVehicle->m_currentColour1, &pVehicle->m_currentColour2);
	World_Add(pVehicle);
	if (carClass == CARCLASS_COPS || carClass == CARCLASS_COPS_BOAT)
		CarAI_AddPoliceCarOccupants(pVehicle);
	else {
		pVehicle->SetUpDriver();
		int32 passengers = 0;
		for (int i = 0; i < pVehicle->m_nNumMaxPassengers; i++)
			passengers += (General_GetRandomNumberInRangeFloat(0.0f, 1.0f) < PROBABILITY_OF_PASSENGER_IN_VEHICLE) ? 1 : 0;
		// Use the complete C animation manager at the original call boundary
		if (ModelRegistry_IsCarModel(carModel) && (((CBaseModelInfo*)ModelRegistry_Get(carModel))->GetAnimFileIndex() == AnimManager_GetAnimationBlockIndex("van") && passengers >= 1)) // rouz edit (ChatGPT)
			passengers = 1;
		for (int i = 0; i < passengers; i++) {
			CPed* pPassenger = pVehicle->SetupPassenger(i);
			if (pPassenger) {
				++Population_nTotalCarPassengerPeds; // rouz edit (ChatGPT)
				pPassenger->bCarPassenger = true;
			}
		}
	}
	int nMadDrivers;
	switch (pVehicle->GetVehicleAppearance()) {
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
		pVehicle->SetStatus(STATUS_PHYSICS);
		pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
		pVehicle->AutoPilot.m_nCruiseSpeed += 10;
	}
	if (carClass == CARCLASS_COPS)
		CarCtrl_LastTimeLawEnforcerCreated = (*Timer_GetTimeInMilliseconds());
	if (pVehicle->GetModelIndex() == MI_CADDY) {
		pVehicle->SetStatus(STATUS_PHYSICS);
		pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	}
	if (carClass == CARCLASS_COPS && pVehicle->GetModelIndex() == MI_VICECHEE) {
		CVehicleModelInfo* pVehicleModel = (CVehicleModelInfo*)((CBaseModelInfo*)ModelRegistry_Get(MI_VICECHEE)); // rouz edit (ChatGPT)
		switch (CarCtrl_MiamiViceCycle) {
		case 0:
			pVehicleModel->SetVehicleColour(53, 77);
			break;
		case 1:
			pVehicleModel->SetVehicleColour(15, 77);
			break;
		case 2:
			pVehicleModel->SetVehicleColour(41, 77);
			break;
		case 3:
			pVehicleModel->SetVehicleColour(61, 77);
			break;
		default:
			break;
		}
	}
	if (General_GetRandomNumberInRangeFloat(0.0f, 1.0f) >= (1 - PROBABILITY_OF_DEAD_PED_ACCIDENT)) {
		if (ModelRegistry_IsCarModel(pVehicle->GetModelIndex()) && !pVehicle->bIsLawEnforcer) { // rouz edit (ChatGPT)
			if (Population_AddDeadPedInFrontOfCar(pVehicle->GetPosition() + pVehicle->GetForward() * DISTANCE_BETWEEN_CAR_AND_DEAD_PED, pVehicle)) {
				pVehicle->AutoPilot.m_nCruiseSpeed = 0;
				pVehicle->SetMoveSpeed(0.0f, 0.0f, 0.0f);
				for (int i = 0; i < pVehicle->m_nNumPassengers; i++) {
					if (pVehicle->pPassengers[i]) {
						pVehicle->pPassengers[i]->SetObjective(OBJECTIVE_LEAVE_CAR, pVehicle);
						pVehicle->pPassengers[i]->m_nLastPedState = PED_WANDER_PATH;
						pVehicle->pPassengers[i]->m_vehicleInAccident = pVehicle;
						pVehicle->pPassengers[i]->bDeadPedInFrontOfCar = true;
						pVehicle->RegisterReference((CEntity**)&pVehicle->pPassengers[i]->m_vehicleInAccident);
					}
				}
				if (pVehicle->pDriver) {
					pVehicle->pDriver->SetObjective(OBJECTIVE_LEAVE_CAR, pVehicle);
					pVehicle->pDriver->m_nLastPedState = PED_WANDER_PATH;
					pVehicle->pDriver->m_vehicleInAccident = pVehicle;
					pVehicle->pDriver->bDeadPedInFrontOfCar = true;
					pVehicle->RegisterReference((CEntity**)&pVehicle->pDriver->m_vehicleInAccident);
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
	if (Wanted_AreMiamiViceRequired(FindPlayerPed()->m_pWanted) &&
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
	if (Wanted_AreSwatRequired(FindPlayerPed()->m_pWanted) &&
		Streaming_HasModelLoaded(MI_ENFORCER) && // rouz edit (ChatGPT)
		Streaming_HasModelLoaded(MI_POLICE)) // rouz edit (ChatGPT)
		return ((General_GetRandomNumber() & 0xF) == 0) ? MI_ENFORCER : MI_POLICE;
	if (Wanted_AreFbiRequired(FindPlayerPed()->m_pWanted) &&
		Streaming_HasModelLoaded(MI_FBIRANCH) && // rouz edit (ChatGPT)
		Streaming_HasModelLoaded(MI_FBI)) // rouz edit (ChatGPT)
		return MI_FBIRANCH;
	if (Wanted_AreArmyRequired(FindPlayerPed()->m_pWanted) &&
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
		if (pVehicle->bCreateRoadBlockPeds){
			if ((pVehicle->GetPosition() - FindPlayerCentreOfWorld(World_PlayerInFocus)).Magnitude2D() < DISTANCE_TO_SPAWN_ROADBLOCK_PEDS) {
				RoadBlocks_GenerateRoadBlockCopsForCar(pVehicle, pVehicle->m_nRoadblockType);
				pVehicle->bCreateRoadBlockPeds = false;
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
	const CVector &camPos = TheCamera.GetPosition();
	CVehicle* pClosestVehicle = (CVehicle*)CarCtrl_FindClosestRemovableCar(Pools_GetVehiclePool(), camPos.x, camPos.y, camPos.z, VehicleIsInteresting, VehicleTargetedByCrane);
	if (pClosestVehicle) {
		World_Remove(pClosestVehicle);
//+ rouz edit (ChatGPT)
		// Destroy and release the closest vehicle without invoking C++ delete.
		pClosestVehicle->DestructEntity();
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
	if (pVehicle->bIsLocked)
		return;
#endif
	CVector vecPlayerPos = FindPlayerCentreOfWorld(World_PlayerInFocus);
	/* BUG: this variable is initialized only in if-block below but can be used outside of it. */
	if (!CarCtrl_IsThisVehicleInteresting(pVehicle) && !pVehicle->bIsLocked &&
		pVehicle->CanBeDeleted() && !Cranes_IsThisCarBeingTargettedByAnyCrane(pVehicle)){
		if (pVehicle->bFadeOut && CVisibilityPlugins::GetClumpAlpha(pVehicle->GetClump()) == 0){
			World_Remove(pVehicle);
//+ rouz edit (ChatGPT)
			// Destroy and release the vehicle without invoking C++ delete.
			pVehicle->DestructEntity();
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CPool_Delete(Pools_GetVehiclePool(), pVehicle);
			//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
			return;
		}
		float distanceToPlayer = (pVehicle->GetPosition() - vecPlayerPos).Magnitude2D();
		// Delegate the distance of the removal to the C implementation
		bool useOnscreenRange = true;
		bool checkLookingDown = false;
#ifndef EXTENDED_OFFSCREEN_DESPAWN_RANGE
		useOnscreenRange = pVehicle->GetIsOnScreen() ||
			TheCamera.Cams[TheCamera.ActiveCam].LookingLeft ||
			TheCamera.Cams[TheCamera.ActiveCam].LookingRight ||
			TheCamera.Cams[TheCamera.ActiveCam].LookingBehind ||
			TheCamera.GetLookDirection() == 0 ||
			pVehicle->VehicleCreatedBy == PARKED_VEHICLE ||
			pVehicle->GetModelIndex() == MI_AMBULAN ||
			pVehicle->GetModelIndex() == MI_FIRETRUCK ||
			pVehicle->bIsLawEnforcer ||
			pVehicle->bIsCarParkVehicle ||
			(*Timer_GetTimeInMilliseconds()) < pVehicle->m_nSetPieceExtendedRangeTime;
		checkLookingDown = true;
#endif
		float threshold = CarCtrl_DespawnThreshold(useOnscreenRange, OFFSCREEN_DESPAWN_RANGE, ONSCREEN_DESPAWN_RANGE, TheCamera.GenerationDistMultiplier,
			checkLookingDown, TheCamera.GetForward().z, pVehicle->bExtendedRange, EXTENDED_RANGE_DESPAWN_MULTIPLIER);
		if (distanceToPlayer > threshold && !Garages_IsPointWithinHideOutGarage(pVehicle->GetPosition())){
			if (pVehicle->GetIsOnScreen()){
				pVehicle->bFadeOut = true;
			}else{
				World_Remove(pVehicle);
//+ rouz edit (ChatGPT)
				// Destroy and release the vehicle without invoking C++ delete.
				pVehicle->DestructEntity();
				//+ rouz edit (ChatGPT)
				// Access raw storage through the C store or pool API
				CPool_Delete(Pools_GetVehiclePool(), pVehicle);
				//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
			}
			return;
		}
	}
	if ((pVehicle->GetStatus() == STATUS_SIMPLE || pVehicle->GetStatus() == STATUS_PHYSICS &&
		(pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS || pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS_IGNORE_LIGHTS)) &&
		(*Timer_GetTimeInMilliseconds()) - pVehicle->AutoPilot.m_nTimeToStartMission > 5000 &&
		!pVehicle->GetIsOnScreen() &&
		(pVehicle->GetPosition() - vecPlayerPos).Magnitude2D() > 22.0f &&
		!CarCtrl_IsThisVehicleInteresting(pVehicle) &&
		!pVehicle->bIsLocked &&
		pVehicle->CanBeDeleted() &&
		!TrafficLights_ShouldCarStopForLight(pVehicle, true) &&
		!TrafficLights_ShouldCarStopForBridge(pVehicle) &&
		!Garages_IsPointWithinHideOutGarage(pVehicle->GetPosition())){
		World_Remove(pVehicle);
//+ rouz edit (ChatGPT)
		// Destroy and release the vehicle without invoking C++ delete.
		pVehicle->DestructEntity();
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPool_Delete(Pools_GetVehiclePool(), pVehicle);
		//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
		return;
	}
	if (pVehicle->GetStatus() == STATUS_WRECKED) {
		if (pVehicle->m_nTimeOfDeath != 0) {
			if ((*Timer_GetTimeInMilliseconds()) > pVehicle->m_nTimeOfDeath + 60000 &&
				(*Timer_GetTimeInMilliseconds()) > pVehicle->m_nSetPieceExtendedRangeTime &&
				!(pVehicle->GetIsOnScreen())) {
				if ((pVehicle->GetPosition() - vecPlayerPos).MagnitudeSqr() > SQR(6.5f)) {
					if (!Garages_IsPointWithinHideOutGarage(pVehicle->GetPosition())) {
						World_Remove(pVehicle);
//+ rouz edit (ChatGPT)
						// Destroy and release the vehicle without invoking C++ delete.
						pVehicle->DestructEntity();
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
	return CVector(o[0], o[1], o[2]);
}

void
CarCtrl_UpdateCarOnRails(CVehicle* pVehicle)
{
	if (pVehicle->AutoPilot.m_nTempAction == TEMPACT_WAIT){
		pVehicle->SetMoveSpeed(0.0f, 0.0f, 0.0f);
		AutoPilot_ModifySpeed(&pVehicle->AutoPilot,0.0f);
		if ((*Timer_GetTimeInMilliseconds()) > pVehicle->AutoPilot.m_nTempAction){
			pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
			pVehicle->AutoPilot.m_nAntiReverseTimer = (*Timer_GetTimeInMilliseconds());
			pVehicle->AutoPilot.m_nTimeToStartMission = (*Timer_GetTimeInMilliseconds());
		}
		return;
	}
	CarCtrl_SlowCarOnRailsDownForTrafficAndLights(pVehicle);
	if (pVehicle->AutoPilot.m_nTimeEnteredCurve + pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve <= (*Timer_GetTimeInMilliseconds()))
		CarCtrl_PickNextNodeAccordingStrategy(pVehicle);
	if (pVehicle->GetStatus() == STATUS_PHYSICS)
		return;
	CCarPathLink* pCurrentLink = &ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nCurrentPathNodeInfo];
	CCarPathLink* pNextLink = &ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo];
	float currentPathLinkForwardX = pCurrentLink->GetDirX() * pVehicle->AutoPilot.m_nCurrentDirection;
	float currentPathLinkForwardY = pCurrentLink->GetDirY() * pVehicle->AutoPilot.m_nCurrentDirection;
	float nextPathLinkForwardX = pNextLink->GetDirX() * pVehicle->AutoPilot.m_nNextDirection;
	float nextPathLinkForwardY = pNextLink->GetDirY() * pVehicle->AutoPilot.m_nNextDirection;
	// Delegate the position in the lane to the C implementation
	float positionOnCurrentLinkIncludingLaneXY[2];
	CarCtrl_LanePosition(pCurrentLink->GetX(), pCurrentLink->GetY(), pVehicle->AutoPilot.m_nCurrentLane + pCurrentLink->OneWayLaneOffset(),
		currentPathLinkForwardX, currentPathLinkForwardY, LANE_WIDTH, positionOnCurrentLinkIncludingLaneXY);
	CVector positionOnCurrentLinkIncludingLane(positionOnCurrentLinkIncludingLaneXY[0], positionOnCurrentLinkIncludingLaneXY[1], 0.0f);
	// Delegate the position in the lane to the C implementation
	float positionOnNextLinkIncludingLaneXY[2];
	CarCtrl_LanePosition(pNextLink->GetX(), pNextLink->GetY(), pVehicle->AutoPilot.m_nNextLane + pNextLink->OneWayLaneOffset(),
		nextPathLinkForwardX, nextPathLinkForwardY, LANE_WIDTH, positionOnNextLinkIncludingLaneXY);
	CVector positionOnNextLinkIncludingLane(positionOnNextLinkIncludingLaneXY[0], positionOnNextLinkIncludingLaneXY[1], 0.0f);
	CVector directionCurrentLink = GetRandomOffsetForVehicle(pVehicle, false);
	directionCurrentLink += CVector(currentPathLinkForwardX, currentPathLinkForwardY, 0.0f);
	directionCurrentLink.Normalise();
	CVector directionNextLink = GetRandomOffsetForVehicle(pVehicle, true);
	directionNextLink += CVector(nextPathLinkForwardX, nextPathLinkForwardY, 0.0f);
	directionNextLink.Normalise();
	CVector positionIncludingCurve;
	CVector directionIncludingCurve;
	// Calculate the curve through C and retain the original output assignment order
    {
        // Keep both C outputs separate until the curve calculation completes
        CurvesVector curvePosition, curveDirection;
        Curves_CalcCurvePoint(
            CurvesVector_FromVector(*(&positionOnCurrentLinkIncludingLane)),
            CurvesVector_FromVector(*(&positionOnNextLinkIncludingLane)),
            CurvesVector_FromVector(*(&directionCurrentLink)),
            CurvesVector_FromVector(*(&directionNextLink)),
            CarCtrl_GetPositionAlongCurrentCurve(pVehicle),
            pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve,
            &curvePosition,
            &curveDirection
        );
        // Copy the position first and then the direction into the caller's vectors
        *(&positionIncludingCurve) = CVector(curvePosition.x, curvePosition.y, curvePosition.z);
        *(&directionIncludingCurve) = CVector(curveDirection.x, curveDirection.y, curveDirection.z);
    }
	positionIncludingCurve.z = 15.0f;
	CarCtrl_DragCarToPoint(pVehicle, &positionIncludingCurve);
	pVehicle->SetMoveSpeed(directionIncludingCurve / GAME_SPEED_TO_CARAI_SPEED);
}

float
CarCtrl_FindMaximumSpeedForThisCarInTraffic(CVehicle* pVehicle)
{
	if (pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_AVOID_CARS ||
		pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_PLOUGH_THROUGH)
		return AutoPilot_GetCruiseSpeed(&pVehicle->AutoPilot);
	float left = pVehicle->GetPosition().x - DISTANCE_TO_SCAN_FOR_DANGER;
	float right = pVehicle->GetPosition().x + DISTANCE_TO_SCAN_FOR_DANGER;
	float top = pVehicle->GetPosition().y - DISTANCE_TO_SCAN_FOR_DANGER;
	float bottom = pVehicle->GetPosition().y + DISTANCE_TO_SCAN_FOR_DANGER;
	// Delegate the range of sectors to the C implementation
	int xstart, xend, ystart, yend;
	World_ClampSectorRange(World_GetSectorIndexX(left), World_GetSectorIndexX(right), NUMSECTORS_X, &xstart, &xend);
	World_ClampSectorRange(World_GetSectorIndexY(top), World_GetSectorIndexY(bottom), NUMSECTORS_Y, &ystart, &yend);
	assert(xstart <= xend);
	assert(ystart <= yend);

	float maxSpeed = AutoPilot_GetCruiseSpeed(&pVehicle->AutoPilot);

	World_AdvanceCurrentScanCode();

	for (int y = ystart; y <= yend; y++){
		for (int x = xstart; x <= xend; x++){
			CSector* s = World_GetSector(x, y);
			CarCtrl_SlowCarDownForCarsSectorList(s->m_lists[ENTITYLIST_VEHICLES], pVehicle, left, top, right, bottom, &maxSpeed, AutoPilot_GetCruiseSpeed(&pVehicle->AutoPilot));
			CarCtrl_SlowCarDownForCarsSectorList(s->m_lists[ENTITYLIST_VEHICLES_OVERLAP], pVehicle, left, top, right, bottom, &maxSpeed, AutoPilot_GetCruiseSpeed(&pVehicle->AutoPilot));
			CarCtrl_SlowCarDownForPedsSectorList(s->m_lists[ENTITYLIST_PEDS], pVehicle, left, top, right, bottom, &maxSpeed, AutoPilot_GetCruiseSpeed(&pVehicle->AutoPilot));
			CarCtrl_SlowCarDownForPedsSectorList(s->m_lists[ENTITYLIST_PEDS_OVERLAP], pVehicle, left, top, right, bottom, &maxSpeed, AutoPilot_GetCruiseSpeed(&pVehicle->AutoPilot));
		}
	}
	pVehicle->bWarnedPeds = true;
	if (pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS || pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS_IGNORE_LIGHTS)
		return maxSpeed;
	return (maxSpeed + AutoPilot_GetCruiseSpeed(&pVehicle->AutoPilot)) / 2;
}

void
CarCtrl_ScanForPedDanger(CVehicle* pVehicle)
{
	bool storedSlowDownFlag = pVehicle->AutoPilot.m_bSlowedDownBecauseOfPeds;
	float left = pVehicle->GetPosition().x - DISTANCE_TO_SCAN_FOR_PED_DANGER;
	float right = pVehicle->GetPosition().x + DISTANCE_TO_SCAN_FOR_PED_DANGER;
	float top = pVehicle->GetPosition().y - DISTANCE_TO_SCAN_FOR_PED_DANGER;
	float bottom = pVehicle->GetPosition().y + DISTANCE_TO_SCAN_FOR_PED_DANGER;
	// Delegate the range of sectors to the C implementation
	int xstart, xend, ystart, yend;
	World_ClampSectorRange(World_GetSectorIndexX(left), World_GetSectorIndexX(right), NUMSECTORS_X, &xstart, &xend);
	World_ClampSectorRange(World_GetSectorIndexY(top), World_GetSectorIndexY(bottom), NUMSECTORS_Y, &ystart, &yend);
	assert(xstart <= xend);
	assert(ystart <= yend);

	float maxSpeed = pVehicle->AutoPilot.m_nCruiseSpeed;

	World_AdvanceCurrentScanCode();

	for (int y = ystart; y <= yend; y++) {
		for (int x = xstart; x <= xend; x++) {
			CSector* s = World_GetSector(x, y);
			CarCtrl_SlowCarDownForPedsSectorList(s->m_lists[ENTITYLIST_PEDS], pVehicle, left, top, right, bottom, &maxSpeed, pVehicle->AutoPilot.m_nCruiseSpeed);
			CarCtrl_SlowCarDownForPedsSectorList(s->m_lists[ENTITYLIST_PEDS_OVERLAP], pVehicle, left, top, right, bottom, &maxSpeed, pVehicle->AutoPilot.m_nCruiseSpeed);
		}
	}
	pVehicle->bWarnedPeds = true;
	pVehicle->AutoPilot.m_bSlowedDownBecauseOfPeds = storedSlowDownFlag;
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
	if (CarCtrl_AdjustTrafficSpeed(maxSpeed, pVehicle->AutoPilot.m_fMaxTrafficSpeed, (*Timer_GetTimeStep()), &newSpeed))
		AutoPilot_ModifySpeed(&pVehicle->AutoPilot, newSpeed);
}

void CarCtrl_SlowCarDownForPedsSectorList(CPtrList& lst, CVehicle* pVehicle, float x_inf, float y_inf, float x_sup, float y_sup, float* pSpeed, float curSpeed)
{
	float frontOffset = pVehicle->GetModelInfo()->GetColModel()->boundingBox.max.y;
	float frontSafe = frontOffset + SAFE_DISTANCE_TO_PED;
	for (CPtrNode* pNode = lst.first; pNode != nil; pNode = pNode->next){
		CPed* pPed = (CPed*)pNode->item;
		if (pPed->m_scanCode == World_GetCurrentScanCode())
			continue;
		if (!pPed->bUsesCollision)
			continue;
		pPed->m_scanCode = World_GetCurrentScanCode();
		CVector vecPedPos = pPed->GetPosition();
		if (vecPedPos.x < x_inf || vecPedPos.x > x_sup)
			continue;
		if (vecPedPos.y < y_inf || vecPedPos.y > y_sup)
			continue;
		if (ABS(vecPedPos.z - pVehicle->GetPosition().z) >= 4.0f)
			continue;
		CVector vecToPed = vecPedPos - pVehicle->GetPosition();
		float dotDirection = DotProduct(pVehicle->GetForward(), vecToPed);
		float dotVelocity = DotProduct(pVehicle->GetForward(), pVehicle->GetMoveSpeed());
		if (dotDirection <= frontOffset) /* If already run him over, don't care */
			continue;
		float distanceUntilHit = dotDirection - frontOffset;
		float movementTowardsPedPerSecond = GAME_SPEED_TO_METERS_PER_SECOND * dotVelocity;
		if (4 * movementTowardsPedPerSecond <= distanceUntilHit)
			/* If car isn't projected to hit a ped in 4 seconds, don't care */
			continue;
		float sidewaysDistance = ABS(DotProduct(pVehicle->GetRight(), vecToPed)); // rouz edit (ChatGPT)
		float sideLength = pVehicle->GetModelInfo()->GetColModel()->boundingBox.max.x;
		if (pVehicle->m_vehType == VEHICLE_TYPE_BIKE)
			sideLength *= 1.6f;
		if (sideLength + 0.5f < sidewaysDistance)
			/* If car is far enough taking side into account, don't care */
			continue;
		if (pPed->IsPed()){ /* ...how can it not be? */
			if (pPed->GetPedState() != PED_STEP_AWAY && pPed->GetPedState() != PED_DIVE_AWAY){
				if (distanceUntilHit < movementTowardsPedPerSecond){
					/* Very close. Time to evade. */
					// Delegate the choice of the evasion to the C implementation
					if (pVehicle->GetModelIndex() == MI_RCBANDIT){
						if (dotVelocity * GAME_SPEED_TO_METERS_PER_SECOND / 2 > distanceUntilHit)
							pPed->SetEvasiveStep(pVehicle, 0);
					}else{
						int evasion = CarCtrl_PedEvasion(dotVelocity, sideLength, sidewaysDistance);
						if (evasion == CARCTRL_EVADE_STEP)
							pPed->SetEvasiveStep(pVehicle, 0);
						else if (evasion == CARCTRL_EVADE_DIVE)
							pPed->SetEvasiveDive(pVehicle, 0);
					}
				}else{
					/* Relatively safe but annoying. */
					if (pVehicle->GetStatus() == STATUS_PLAYER &&
					  pPed->GetPedState() != PED_FLEE_ENTITY &&
					  pPed->CharCreatedBy == RANDOM_CHAR){
						float angleCarToPed = General_GetRadianAngleBetweenPoints(
							pVehicle->GetPosition().x, pVehicle->GetPosition().y,
							pPed->GetPosition().x, pPed->GetPosition().y
						);
						angleCarToPed = General_LimitRadianAngle(angleCarToPed);
						pPed->m_headingRate = General_LimitRadianAngle(pPed->m_headingRate);
						// Delegate the angle to the C implementation
						float visibilityAngle = CarCtrl_PedVisibilityAngle(angleCarToPed, pPed->m_headingRate);
						if (visibilityAngle < HALFPI || pVehicle->m_nCarHornTimer){
							/* if ped sees the danger or if car horn is on */
							pPed->SetFlee(pVehicle, 2000);
							pPed->bUsePedNodeSeek = false;
							pPed->SetMoveState(PEDMOVE_RUN);
						}
					}else{
						CPlayerPed* pPlayerPed = (CPlayerPed*)pPed;
						if (pPlayerPed->IsPlayer() && dotDirection < frontSafe &&
						  pPlayerPed->IsPedInControl() &&
						  pPlayerPed->m_fMoveSpeed < 1.0f && !pPlayerPed->bIsLooking &&
						  (*Timer_GetTimeInMilliseconds()) > pPlayerPed->m_lookTimer) {
							pPlayerPed->AnnoyPlayerPed(false);
							pPlayerPed->SetLookFlag(pVehicle, true);
							pPlayerPed->SetLookTimer(1500);
							if (pPlayerPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED ||
								pPlayerPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_BASEBALLBAT ||
								pPlayerPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_COLT45 ||
								pPlayerPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_UZI) {
								pPlayerPed->bShakeFist = true;
							}
						}
					}
				}
			}
		}
		/* Ped stuff done. Now vehicle stuff. */
		if (distanceUntilHit < 10.0f){
			if (pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS ||
			  pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_SLOW_DOWN_FOR_CARS){
				// Delegate the slowing down for the ped to the C implementation
				*pSpeed = CarCtrl_PedSlowdownSpeed(*pSpeed, distanceUntilHit, curSpeed);
				pVehicle->AutoPilot.m_bSlowedDownBecauseOfPeds = true;
				if (distanceUntilHit < 2.0f){
					pVehicle->AutoPilot.m_nTempAction = TEMPACT_WAIT;
					pVehicle->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + 3000;
				}
			}
		}
	}
}

void CarCtrl_SlowCarDownForCarsSectorList(CPtrList& lst, CVehicle* pVehicle, float x_inf, float y_inf, float x_sup, float y_sup, float* pSpeed, float curSpeed)
{
	for (CPtrNode* pNode = lst.first; pNode != nil; pNode = pNode->next){
		CVehicle* pTestVehicle = (CVehicle*)pNode->item;
		if (pVehicle == pTestVehicle)
			continue;
		if (pTestVehicle->m_scanCode == World_GetCurrentScanCode())
			continue;
		if (!pTestVehicle->bUsesCollision)
			continue;
		pTestVehicle->m_scanCode = World_GetCurrentScanCode();
		CVector boundCenter = pTestVehicle->GetBoundCentre();
		if (boundCenter.x < x_inf || boundCenter.x > x_sup)
			continue;
		if (boundCenter.y < y_inf || boundCenter.y > y_sup)
			continue;
		if (General_AbsDiffBelow(boundCenter.z, pVehicle->GetPosition().z, 5.0f))
			CarCtrl_SlowCarDownForOtherCar(pTestVehicle, pVehicle, pSpeed, curSpeed);
	}
}

void CarCtrl_SlowCarDownForOtherCar(CEntity* pOtherEntity, CVehicle* pVehicle, float* pSpeed, float curSpeed)
{
	CVector forwardA = pVehicle->GetForward();
	((CVector2D)forwardA).Normalise();
	if (DotProduct2D(pOtherEntity->GetPosition() - pVehicle->GetPosition(), forwardA) < 0.0f)
		return;
	CVector forwardB = pOtherEntity->GetForward();
	((CVector2D)forwardB).Normalise();
	forwardA.z = forwardB.z = 0.0f;
	CVehicle* pOtherVehicle = (CVehicle*)pOtherEntity;
	/* why is the argument CEntity if it's always CVehicle anyway and is casted? */
	float speedOtherX = GAME_SPEED_TO_CARAI_SPEED * pOtherVehicle->GetMoveSpeed().x;
	float speedOtherY = GAME_SPEED_TO_CARAI_SPEED * pOtherVehicle->GetMoveSpeed().y;
	float projectionX = speedOtherX - forwardA.x * curSpeed;
	float projectionY = speedOtherY - forwardA.y * curSpeed;
	float proximityA = CarCtrl_TestCollisionBetween2MovingRects(pOtherVehicle, pVehicle, projectionX, projectionY, &forwardA, &forwardB, 0);
	float proximityB = CarCtrl_TestCollisionBetween2MovingRects(pVehicle, pOtherVehicle, -projectionX, -projectionY, &forwardB, &forwardA, 1);
	float minProximity = Min(proximityA, proximityB);
	// Delegate the slowing down to the C implementation
	bool slowedForCar;
	minProximity = CarCtrl_SlowForProximity(minProximity, curSpeed, pSpeed, &slowedForCar);
	if (slowedForCar)
		pVehicle->AutoPilot.m_bSlowedDownBecauseOfCars = true;
	if (minProximity >= 0.0f && minProximity < 0.5f && pOtherEntity->IsVehicle() &&
	  (*Timer_GetTimeInMilliseconds()) - pVehicle->AutoPilot.m_nTimeToStartMission > 15000 &&
	  (*Timer_GetTimeInMilliseconds()) - pOtherVehicle->AutoPilot.m_nTimeToStartMission > 15000){
		/* If cars are standing for 15 seconds, annoy one of them and make avoid cars. */
		if (pOtherEntity != FindPlayerVehicle() &&
		  DotProduct2D(pVehicle->GetForward(), pOtherVehicle->GetForward()) < -0.5f &&
		  pVehicle < pOtherVehicle){ /* that comparasion though... */
			// Delegate the speed of the released car to the C implementation
			*pSpeed = CarCtrl_ReleasedSpeed(*pSpeed, curSpeed);
			if (pVehicle->GetStatus() == STATUS_SIMPLE){
				pVehicle->SetStatus(STATUS_PHYSICS);
				CarCtrl_SwitchVehicleToRealPhysics(pVehicle);
			}
			pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
			pVehicle->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + 1000;
		}
	}
}

float CarCtrl_TestCollisionBetween2MovingRects(CVehicle* pVehicleA, CVehicle* pVehicleB, float projectionX, float projectionY, CVector* pForwardA, CVector* pForwardB, uint8 id)
{
	CVector2D vecBToA = pVehicleA->GetPosition() - pVehicleB->GetPosition();
	float lenB = pVehicleB->GetModelInfo()->GetColModel()->boundingBox.max.y;
	float widthB = pVehicleB->GetModelInfo()->GetColModel()->boundingBox.max.x;
	float backLenB = -pVehicleB->GetModelInfo()->GetColModel()->boundingBox.min.y;
	float lenA = pVehicleA->GetModelInfo()->GetColModel()->boundingBox.max.y;
	float widthA = pVehicleA->GetModelInfo()->GetColModel()->boundingBox.max.x;
	float backLenA = -pVehicleA->GetModelInfo()->GetColModel()->boundingBox.min.y;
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
	float distanceToTest = CarCtrl_WeaveScanDistance(pVehicle->GetMoveSpeed().Magnitude2D());
	float left = pVehicle->GetPosition().x - distanceToTest;
	float right = pVehicle->GetPosition().x + distanceToTest;
	float top = pVehicle->GetPosition().y - distanceToTest;
	float bottom = pVehicle->GetPosition().y + distanceToTest;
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
				CarCtrl_WeaveThroughCarsSectorList(s->m_lists[ENTITYLIST_VEHICLES], pVehicle, pTarget,
					left, top, right, bottom, &angleToWeaveLeft, &angleToWeaveRight);
				CarCtrl_WeaveThroughCarsSectorList(s->m_lists[ENTITYLIST_VEHICLES_OVERLAP], pVehicle, pTarget,
					left, top, right, bottom, &angleToWeaveLeft, &angleToWeaveRight);
				CarCtrl_WeaveThroughPedsSectorList(s->m_lists[ENTITYLIST_PEDS], pVehicle, pTarget,
					left, top, right, bottom, &angleToWeaveLeft, &angleToWeaveRight);
				CarCtrl_WeaveThroughPedsSectorList(s->m_lists[ENTITYLIST_PEDS_OVERLAP], pVehicle, pTarget,
					left, top, right, bottom, &angleToWeaveLeft, &angleToWeaveRight);
				CarCtrl_WeaveThroughObjectsSectorList(s->m_lists[ENTITYLIST_OBJECTS], pVehicle,
					left, top, right, bottom, &angleToWeaveLeft, &angleToWeaveRight);
				CarCtrl_WeaveThroughObjectsSectorList(s->m_lists[ENTITYLIST_OBJECTS_OVERLAP], pVehicle,
					left, top, right, bottom, &angleToWeaveLeft, &angleToWeaveRight);
			}
		}
	}
	// Delegate the choice of the angle to the C implementation
	return CarCtrl_PickWeaveAngle(angleForward, angleToTarget, angleToWeaveLeft, angleToWeaveRight);
}

void CarCtrl_WeaveThroughCarsSectorList(CPtrList& lst, CVehicle* pVehicle, CPhysical* pTarget, float x_inf, float y_inf, float x_sup, float y_sup, float* pAngleToWeaveLeft, float* pAngleToWeaveRight)
{
	for (CPtrNode* pNode = lst.first; pNode != nil; pNode = pNode->next) {
		CVehicle* pTestVehicle = (CVehicle*)pNode->item;
		if (pTestVehicle->m_scanCode == World_GetCurrentScanCode())
			continue;
		if (!pTestVehicle->bUsesCollision)
			continue;
		if (pTestVehicle == pTarget)
			continue;
		pTestVehicle->m_scanCode = World_GetCurrentScanCode();
		if (pTestVehicle->GetBoundCentre().x < x_inf || pTestVehicle->GetBoundCentre().x > x_sup)
			continue;
		if (pTestVehicle->GetBoundCentre().y < y_inf || pTestVehicle->GetBoundCentre().y > y_sup)
			continue;
		if (CarCtrl_TooFarVertically(pTestVehicle->GetPosition().z - pVehicle->GetPosition().z, VEHICLE_HEIGHT_DIFF_TO_CONSIDER_WEAVING))
			continue;
		if (pTestVehicle != pVehicle && (!pVehicle->bPartOfConvoy || !pTestVehicle->bPartOfConvoy))
			CarCtrl_WeaveForOtherCar(pTestVehicle, pVehicle, pAngleToWeaveLeft, pAngleToWeaveRight);
	}
}

void CarCtrl_WeaveForOtherCar(CEntity* pOtherEntity, CVehicle* pVehicle, float* pAngleToWeaveLeft, float* pAngleToWeaveRight)
{
	CVehicle* pOtherCar = (CVehicle*)pOtherEntity;
	if (pVehicle->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_CLOSE && pOtherEntity == FindPlayerVehicle())
		return;
	if (pVehicle->AutoPilot.m_nCarMission == MISSION_RAMCAR_CLOSE && pOtherEntity == pVehicle->AutoPilot.m_pTargetCar)
		return;
	CVector2D vecDiff = pOtherCar->GetPosition() - pVehicle->GetPosition();
	float angleBetweenVehicles = General_GetATanOfXY(vecDiff.x, vecDiff.y);
	float distance = vecDiff.Magnitude();
	if (distance < 1.0f)
		return;
	// Delegate the test for the reach to the C implementation
	if (CarCtrl_WeaveOutOfReach(DotProduct2D(pVehicle->GetMoveSpeed() - pOtherCar->GetMoveSpeed(), vecDiff),
		pOtherCar->GetColModel()->boundingSphere.radius, pVehicle->GetColModel()->boundingSphere.radius, distance))
		return;
	// Delegate the angle of the normalised forward direction to the C implementation
	float forwardAngle = CarCtrl_ForwardAngle(pVehicle->GetForward().x, pVehicle->GetForward().y);
	float angleDiff = angleBetweenVehicles - forwardAngle;
	// Delegate the angle to evade to the C implementation
	float lengthToEvade = CarCtrl_WeaveLengthToEvade(angleDiff, pOtherCar->GetColModel()->boundingBox.max.y, pOtherCar->GetColModel()->boundingBox.max.x,
		pVehicle->GetColModel()->boundingBox.max.x, distance, WIDTH_COEF_TO_WEAVE_SAFELY);
	// Delegate the update of the angles to weave to the C implementation
	CarCtrl_ApplyWeaveAngles(angleBetweenVehicles, lengthToEvade, pAngleToWeaveLeft, pAngleToWeaveRight);
}

void CarCtrl_WeaveThroughPedsSectorList(CPtrList& lst, CVehicle* pVehicle, CPhysical* pTarget, float x_inf, float y_inf, float x_sup, float y_sup, float* pAngleToWeaveLeft, float* pAngleToWeaveRight)
{
	for (CPtrNode* pNode = lst.first; pNode != nil; pNode = pNode->next) {
		CPed* pPed = (CPed*)pNode->item;
		if (pPed->m_scanCode == World_GetCurrentScanCode())
			continue;
		if (!pPed->bUsesCollision)
			continue;
		if (pPed == pTarget)
			continue;
		pPed->m_scanCode = World_GetCurrentScanCode();
		if (pPed->GetPosition().x < x_inf || pPed->GetPosition().x > x_sup)
			continue;
		if (pPed->GetPosition().y < y_inf || pPed->GetPosition().y > y_sup)
			continue;
		if (CarCtrl_TooFarVertically(pPed->GetPosition().z - pVehicle->GetPosition().z, PED_HEIGHT_DIFF_TO_CONSIDER_WEAVING))
			continue;
		if (pPed->m_pCurSurface != pVehicle && pPed->m_attachedTo != pVehicle)
			CarCtrl_WeaveForPed(pPed, pVehicle, pAngleToWeaveLeft, pAngleToWeaveRight);
	}

}
void CarCtrl_WeaveForPed(CEntity* pOtherEntity, CVehicle* pVehicle, float* pAngleToWeaveLeft, float* pAngleToWeaveRight)
{
	if (pVehicle->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_CLOSE && pOtherEntity == FindPlayerPed())
		return;
	CPed* pPed = (CPed*)pOtherEntity;
	CVector2D vecDiff = pPed->GetPosition() - pVehicle->GetPosition();
	float angleBetweenVehicleAndPed = General_GetATanOfXY(vecDiff.x, vecDiff.y);
	float distance = vecDiff.Magnitude();
	float lengthToEvade = (WIDTH_COEF_TO_WEAVE_SAFELY * 2 * pVehicle->GetColModel()->boundingBox.max.x + PED_WIDTH_TO_WEAVE) / distance;
	// Delegate the update of the angles to weave to the C implementation
	CarCtrl_ApplyWeaveAngles(angleBetweenVehicleAndPed, lengthToEvade, pAngleToWeaveLeft, pAngleToWeaveRight);
}

void CarCtrl_WeaveThroughObjectsSectorList(CPtrList& lst, CVehicle* pVehicle, float x_inf, float y_inf, float x_sup, float y_sup, float* pAngleToWeaveLeft, float* pAngleToWeaveRight)
{
	for (CPtrNode* pNode = lst.first; pNode != nil; pNode = pNode->next) {
		CObject* pObject = (CObject*)pNode->item;
		if (pObject->m_scanCode == World_GetCurrentScanCode())
			continue;
		if (!pObject->bUsesCollision)
			continue;
		pObject->m_scanCode = World_GetCurrentScanCode();
		if (pObject->GetPosition().x < x_inf || pObject->GetPosition().x > x_sup)
			continue;
		if (pObject->GetPosition().y < y_inf || pObject->GetPosition().y > y_sup)
			continue;
		if (CarCtrl_TooFarVertically(pObject->GetPosition().z - pVehicle->GetPosition().z, OBJECT_HEIGHT_DIFF_TO_CONSIDER_WEAVING))
			continue;
		if (pObject->GetUp().z > 0.9f) // rouz edit (ChatGPT)
			CarCtrl_WeaveForObject(pObject, pVehicle, pAngleToWeaveLeft, pAngleToWeaveRight);
	}
}

void CarCtrl_WeaveForObject(CEntity* pOtherEntity, CVehicle* pVehicle, float* pAngleToWeaveLeft, float* pAngleToWeaveRight)
{
	float rightCoef;
	float forwardCoef;
	if (pOtherEntity->GetModelIndex() == MI_TRAFFICLIGHTS){
		rightCoef = 2.957f;
		forwardCoef = 0.147f;
	}else if (pOtherEntity->GetModelIndex() == MI_SINGLESTREETLIGHTS1){
		rightCoef = 0.744f;
		forwardCoef = 0.0f;
	}else if (pOtherEntity->GetModelIndex() == MI_SINGLESTREETLIGHTS2){
		rightCoef = 0.043f;
		forwardCoef = 0.0f;
	}else if (pOtherEntity->GetModelIndex() == MI_SINGLESTREETLIGHTS3){
		rightCoef = 1.143f;
		forwardCoef = 0.145f;
	}else if (pOtherEntity->GetModelIndex() == MI_DOUBLESTREETLIGHTS){
		rightCoef = 0.0f;
		forwardCoef = -0.048f;
	}else if (IsTreeModel(pOtherEntity->GetModelIndex())){
		rightCoef = 0.0f;
		forwardCoef = 0.0f;
	}else if (pOtherEntity->GetModelIndex() == MI_STREETLAMP1 || pOtherEntity->GetModelIndex() == MI_STREETLAMP2){
		rightCoef = 0.0f;
		forwardCoef = 0.0f;
	}else
		return;
	CObject* pObject = (CObject*)pOtherEntity;
	CVector2D vecDiff = pObject->GetPosition() +
		rightCoef * pObject->GetRight() + // rouz edit (ChatGPT)
		forwardCoef * pObject->GetForward() -
		pVehicle->GetPosition();
	float angleBetweenVehicleAndObject = General_GetATanOfXY(vecDiff.x, vecDiff.y);
	float distance = vecDiff.Magnitude();
	float lengthToEvade = (WIDTH_COEF_TO_WEAVE_SAFELY * 2 * pVehicle->GetColModel()->boundingBox.max.x + OBJECT_WIDTH_TO_WEAVE) / distance;
	// Delegate the update of the angles to weave to the C implementation
	CarCtrl_ApplyWeaveAngles(angleBetweenVehicleAndObject, lengthToEvade, pAngleToWeaveLeft, pAngleToWeaveRight);
}

bool CarCtrl_PickNextNodeAccordingStrategy(CVehicle* pVehicle)
{
	pVehicle->AutoPilot.m_nCruiseSpeedMultiplierType = ThePaths.m_pathNodes[pVehicle->AutoPilot.m_nNextRouteNode].speedLimit;
	switch (pVehicle->AutoPilot.m_nCarMission){
	case MISSION_RAMPLAYER_FARAWAY:
	case MISSION_BLOCKPLAYER_FARAWAY:
		CarCtrl_PickNextNodeToChaseCar(pVehicle,
			FindPlayerCoors().x,
			FindPlayerCoors().y,
#ifdef FIX_PATHFIND_BUG
			FindPlayerCoors().z,
#endif
			FindPlayerVehicle());
		return false;
	case MISSION_GOTOCOORDS:
	case MISSION_GOTOCOORDS_ACCURATE:
		return CarCtrl_PickNextNodeToFollowPath(pVehicle);
	case MISSION_RAMCAR_FARAWAY:
	case MISSION_BLOCKCAR_FARAWAY:
		CarCtrl_PickNextNodeToChaseCar(pVehicle,
			pVehicle->AutoPilot.m_pTargetCar->GetPosition().x,
			pVehicle->AutoPilot.m_pTargetCar->GetPosition().y,
#ifdef FIX_PATHFIND_BUG
			pVehicle->AutoPilot.m_pTargetCar->GetPosition().z,
#endif
			pVehicle->AutoPilot.m_pTargetCar);
		return false;
	default:
		CarCtrl_PickNextNodeRandomly(pVehicle);
		if (ThePaths.GetNode(pVehicle->AutoPilot.m_nNextRouteNode)->bOnlySmallBoats && CarCtrl_BoatWithTallMast(pVehicle->GetModelIndex()))
			pVehicle->AutoPilot.m_nCruiseSpeed = 0;
		return false;
	}
}

void CarCtrl_PickNextNodeRandomly(CVehicle* pVehicle)
{
	if (pVehicle->m_nRouteSeed)
		General_SetRandomSeed(pVehicle->m_nRouteSeed);
	int32 prevNode = pVehicle->AutoPilot.m_nCurrentRouteNode;
	int32 curNode = pVehicle->AutoPilot.m_nNextRouteNode;
	uint8 totalLinks = ThePaths.m_pathNodes[curNode].numLinks;
	CCarPathLink* pCurLink = &ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo];
	// Delegate the lanes and the allowed directions to the C implementation
	static_assert(PATH_DIRECTION_NONE == 0 && PATH_DIRECTION_STRAIGHT == 1 && PATH_DIRECTION_RIGHT == 2 && PATH_DIRECTION_LEFT == 4, "Path directions differ from the C implementation");
	int lanesOnCurrentPath;
	bool isOnOneWayRoad;
	CarCtrl_LinkLanes(pCurLink->pathNodeIndex == curNode, pCurLink->numLeftLanes, pCurLink->numRightLanes, &lanesOnCurrentPath, &isOnOneWayRoad);
	uint8 allowedDirections = CarCtrl_AllowedDirections(pVehicle->AutoPilot.m_nNextLane, lanesOnCurrentPath);
	int attempt;
	pVehicle->AutoPilot.m_nPrevRouteNode = pVehicle->AutoPilot.m_nCurrentRouteNode;
	pVehicle->AutoPilot.m_nCurrentRouteNode = pVehicle->AutoPilot.m_nNextRouteNode;
	CPathNode* pPrevPathNode = &ThePaths.m_pathNodes[prevNode];
	CPathNode* pCurPathNode = &ThePaths.m_pathNodes[curNode];
	int16 nextLink;
	CCarPathLink* pNextLink;
	CPathNode* pNextPathNode;
	bool goingAgainstOneWayRoad;
	bool nextNodeIsOneWayRoad;
	uint8 direction;
	for(attempt = 0; attempt < ATTEMPTS_TO_FIND_NEXT_NODE; attempt++){
		if (attempt != 0){
			if (pVehicle->AutoPilot.m_nNextRouteNode != prevNode){
				if (direction & allowedDirections){
					pNextPathNode = &ThePaths.m_pathNodes[pVehicle->AutoPilot.m_nNextRouteNode];
					// Delegate the test of the node to the C implementation
					if (CarCtrl_NextNodeAcceptable(pNextPathNode->bDeadEnd, pPrevPathNode->bDeadEnd, pNextPathNode->bDisabled, pPrevPathNode->bDisabled,
						pNextPathNode->bBetweenLevels, pPrevPathNode->bBetweenLevels, pVehicle->AutoPilot.m_bStayInCurrentLevel, goingAgainstOneWayRoad, isOnOneWayRoad, nextNodeIsOneWayRoad))
						break;
				}
			}
		}
		nextLink = General_GetRandomNumber() % totalLinks;
		pVehicle->AutoPilot.m_nNextRouteNode = ThePaths.ConnectedNode(nextLink + pCurPathNode->firstLink);
		direction = CarCtrl_FindPathDirection(prevNode, curNode, pVehicle->AutoPilot.m_nNextRouteNode);
		pNextLink = &ThePaths.m_carPathLinks[ThePaths.m_carPathConnections[nextLink + pCurPathNode->firstLink]];
		// Delegate the flags of the road to the C implementation
		CarCtrl_LinkOneWayFlags(pNextLink->pathNodeIndex == curNode, pNextLink->numLeftLanes, pNextLink->numRightLanes, &goingAgainstOneWayRoad, &nextNodeIsOneWayRoad);
	}
	if (attempt >= ATTEMPTS_TO_FIND_NEXT_NODE) {
		/* If we failed 15 times, then remove dead end, one way road and current lane limitations */
		for (attempt = 0; attempt < ATTEMPTS_TO_FIND_NEXT_NODE; attempt++) {
			if (attempt != 0) {
				if (pVehicle->AutoPilot.m_nNextRouteNode != prevNode) {
					pNextPathNode = &ThePaths.m_pathNodes[pVehicle->AutoPilot.m_nNextRouteNode];
					// Delegate the test of the node to the C implementation
					if (CarCtrl_NextNodeAcceptableRelaxed(pNextPathNode->bDisabled, pPrevPathNode->bDisabled, pNextPathNode->bBetweenLevels, pPrevPathNode->bBetweenLevels,
						pVehicle->AutoPilot.m_bStayInCurrentLevel, goingAgainstOneWayRoad))
						break;
				}
			}
			nextLink = General_GetRandomNumber() % totalLinks;
			pVehicle->AutoPilot.m_nNextRouteNode = ThePaths.ConnectedNode(nextLink + pCurPathNode->firstLink);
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
			pVehicle->AutoPilot.m_nNextRouteNode = ThePaths.ConnectedNode(nextLink + pCurPathNode->firstLink);
			pNextLink = &ThePaths.m_carPathLinks[ThePaths.m_carPathConnections[nextLink + pCurPathNode->firstLink]];
			{
				bool unusedOneWayRoad;
				CarCtrl_LinkOneWayFlags(pNextLink->pathNodeIndex == curNode, pNextLink->numLeftLanes, pNextLink->numRightLanes, &goingAgainstOneWayRoad, &unusedOneWayRoad);
			}
			if (!goingAgainstOneWayRoad) {
				pNextPathNode = &ThePaths.m_pathNodes[pVehicle->AutoPilot.m_nNextRouteNode];
				if ((!pNextPathNode->bDisabled || pPrevPathNode->bDisabled) &&
					(!pNextPathNode->bBetweenLevels || pPrevPathNode->bBetweenLevels || !pVehicle->AutoPilot.m_bStayInCurrentLevel))
					/* Nice way to exit loop but this will fail because this is used for indexing! */
					nextLink = 1000;
			}
		}
		if (nextLink < 999)
			/* If everything else failed, turn vehicle around */
			pVehicle->AutoPilot.m_nNextRouteNode = prevNode;
	}
	pNextPathNode = &ThePaths.m_pathNodes[pVehicle->AutoPilot.m_nNextRouteNode];
	pNextLink = &ThePaths.m_carPathLinks[ThePaths.m_carPathConnections[nextLink + pCurPathNode->firstLink]];
	if (prevNode == pVehicle->AutoPilot.m_nNextRouteNode){
		/* We can no longer shift vehicle without physics if we have to turn it around. */
		pVehicle->SetStatus(STATUS_PHYSICS);
		CarCtrl_SwitchVehicleToRealPhysics(pVehicle);
	}
	pVehicle->AutoPilot.m_nTimeEnteredCurve += pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve;
	pVehicle->AutoPilot.m_nPreviousPathNodeInfo = pVehicle->AutoPilot.m_nCurrentPathNodeInfo;
	pVehicle->AutoPilot.m_nCurrentPathNodeInfo = pVehicle->AutoPilot.m_nNextPathNodeInfo;
	pVehicle->AutoPilot.m_nPreviousDirection = pVehicle->AutoPilot.m_nCurrentDirection;
	pVehicle->AutoPilot.m_nCurrentDirection = pVehicle->AutoPilot.m_nNextDirection;
	pVehicle->AutoPilot.m_nCurrentLane = pVehicle->AutoPilot.m_nNextLane;
	pVehicle->AutoPilot.m_nNextPathNodeInfo = ThePaths.m_carPathConnections[nextLink + pCurPathNode->firstLink];
	int8 lanesOnNextNode;
	if (curNode >= pVehicle->AutoPilot.m_nNextRouteNode){
		pVehicle->AutoPilot.m_nNextDirection = 1;
		lanesOnNextNode = pNextLink->numLeftLanes;
	}else{
		pVehicle->AutoPilot.m_nNextDirection = -1;
		lanesOnNextNode = pNextLink->numRightLanes;
	}
	float currentPathLinkForwardX = pVehicle->AutoPilot.m_nCurrentDirection * pCurLink->GetDirX();
	float nextPathLinkForwardX = pVehicle->AutoPilot.m_nNextDirection * pNextLink->GetDirX();
#ifdef FIX_BUGS
	float currentPathLinkForwardY = pVehicle->AutoPilot.m_nCurrentDirection * pCurLink->GetDirY();
	float nextPathLinkForwardY = pVehicle->AutoPilot.m_nNextDirection * pNextLink->GetDirY();
#endif
	// Work out the change of lane the car wants, the random numbers are drawn as before
	int laneChange = 0;
	if (lanesOnNextNode >= 0){
		if ((General_GetRandomNumber() & 0x600) == 0){
			/* 25% chance vehicle will try to switch lane */
			CVector2D dist = pNextPathNode->GetPosition() - pCurPathNode->GetPosition();
			if (dist.MagnitudeSqr() >= SQR(14.0f)){
				if (General_GetRandomTrueFalse())
					laneChange = 1;
				else
					laneChange = -1;
			}
		}
	}
	// Delegate the choice of the lane to the C implementation
	pVehicle->AutoPilot.m_nNextLane = CarCtrl_NextLane(pVehicle->AutoPilot.m_nNextLane, pVehicle->AutoPilot.m_nCurrentLane, lanesOnNextNode, laneChange);
	if (pVehicle->AutoPilot.m_bStayInFastLane)
		pVehicle->AutoPilot.m_nNextLane = 0;
	CVector positionOnCurrentLinkIncludingLane(
		pCurLink->GetX() + ((pVehicle->AutoPilot.m_nCurrentLane + pCurLink->OneWayLaneOffset()) * LANE_WIDTH)
#ifdef FIX_BUGS
		* currentPathLinkForwardY
#endif
		,pCurLink->GetY() - ((pVehicle->AutoPilot.m_nCurrentLane + pCurLink->OneWayLaneOffset()) * LANE_WIDTH) * currentPathLinkForwardX,
		0.0f);
	CVector positionOnNextLinkIncludingLane(
		pNextLink->GetX() + ((pVehicle->AutoPilot.m_nNextLane + pNextLink->OneWayLaneOffset()) * LANE_WIDTH)
#ifdef FIX_BUGS
		* nextPathLinkForwardY
#endif
		,pNextLink->GetY() - ((pVehicle->AutoPilot.m_nNextLane + pNextLink->OneWayLaneOffset()) * LANE_WIDTH) * nextPathLinkForwardX,
		0.0f);
	float directionCurrentLinkX = pCurLink->GetDirX() * pVehicle->AutoPilot.m_nCurrentDirection;
	float directionCurrentLinkY = pCurLink->GetDirY() * pVehicle->AutoPilot.m_nCurrentDirection;
	float directionNextLinkX = pNextLink->GetDirX() * pVehicle->AutoPilot.m_nNextDirection;
	float directionNextLinkY = pNextLink->GetDirY() * pVehicle->AutoPilot.m_nNextDirection;
	/* We want to make a path between two links that may not have the same forward directions a curve. */
	pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve = CarCtrl_CurveTime(Curves_CalcSpeedScaleFactor(
		CurvesVector_FromVector(*(&positionOnCurrentLinkIncludingLane)),
		CurvesVector_FromVector(*(&positionOnNextLinkIncludingLane)),
		directionCurrentLinkX,
		directionCurrentLinkY,
		directionNextLinkX,
		directionNextLinkY
	), pVehicle->AutoPilot.m_fMaxTrafficSpeed);
	if (pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve < 10)
		/* Oh hey there Obbe */
		printf("fout\n");
	// Delegate the minimum time on the curve to the C implementation
	pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve = CarCtrl_MinCurveTime(pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve);
}

uint8 CarCtrl_FindPathDirection(int32 prevNode, int32 curNode, int32 nextNode)
{
	// Delegate the direction to the C implementation
	static_assert(PATH_DIRECTION_NONE == 0 && PATH_DIRECTION_STRAIGHT == 1 && PATH_DIRECTION_RIGHT == 2 && PATH_DIRECTION_LEFT == 4, "Path directions differ from the C implementation");
	return CarCtrl_PathDirection(ThePaths.m_pathNodes[prevNode].GetPosition().x, ThePaths.m_pathNodes[prevNode].GetPosition().y,
		ThePaths.m_pathNodes[curNode].GetPosition().x, ThePaths.m_pathNodes[curNode].GetPosition().y,
		ThePaths.m_pathNodes[nextNode].GetPosition().x, ThePaths.m_pathNodes[nextNode].GetPosition().y);
}

#ifdef FIX_PATHFIND_BUG
void CarCtrl_PickNextNodeToChaseCar(CVehicle* pVehicle, float targetX, float targetY, float targetZ, CVehicle* pTarget)
#else
void CarCtrl_PickNextNodeToChaseCar(CVehicle* pVehicle, float targetX, float targetY, CVehicle* pTarget)
#endif
{
	if (pVehicle->m_nRouteSeed)
		General_SetRandomSeed(pVehicle->m_nRouteSeed);
	int prevNode = pVehicle->AutoPilot.m_nCurrentRouteNode;
	int curNode = pVehicle->AutoPilot.m_nNextRouteNode;
	CPathNode* pPrevNode = &ThePaths.m_pathNodes[prevNode];
	CPathNode* pCurNode = &ThePaths.m_pathNodes[curNode];
	CPathNode* pTargetNode[2];
	int16 numNodes;
	float distanceToTargetNode;
	ThePaths.DoPathSearch(0, pCurNode->GetPosition(), curNode,
#ifdef FIX_PATHFIND_BUG
		CVector(targetX, targetY, targetZ),
#else
		CVector(targetX, targetY, 0.0f),
#endif
		pTargetNode, &numNodes, 2, pVehicle, &distanceToTargetNode, 999999.9f, -1);

	int newNextNode;
	int nextLink;
	if (numNodes != 1 && numNodes != 2 || pTargetNode[0] == pCurNode){
		if (numNodes != 2 || pTargetNode[1] == pCurNode) {
			float currentAngle = General_GetATanOfXY(targetX - pVehicle->GetPosition().x, targetY - pVehicle->GetPosition().y);
			nextLink = 0;
			float lowestAngleChange = 10.0f;
			int numLinks = pCurNode->numLinks;
			newNextNode = 0;
			for (int i = 0; i < numLinks; i++) {
				int conNode = ThePaths.ConnectedNode(i + pCurNode->firstLink);
				if (conNode == prevNode && i > 1)
					continue;
				CPathNode* pTestNode = &ThePaths.m_pathNodes[conNode];
				// Delegate the angle to turn to the C implementation
				float angle = CarCtrl_LinkAngleChange(currentAngle, pCurNode->GetX(), pCurNode->GetY(), pTestNode->GetX(), pTestNode->GetY());
				if (angle < lowestAngleChange) {
					lowestAngleChange = angle;
					newNextNode = conNode;
					nextLink = i;
				}
			}
		}
		else {
			nextLink = 0;
			newNextNode = pTargetNode[1] - ThePaths.m_pathNodes;
			for (int i = pCurNode->firstLink; ThePaths.ConnectedNode(i) != newNextNode; i++, nextLink++)
				;
		}
	}
	else {
		nextLink = 0;
		newNextNode = pTargetNode[0] - ThePaths.m_pathNodes;
		for (int i = pCurNode->firstLink; ThePaths.ConnectedNode(i) != newNextNode; i++, nextLink++)
			;
	}
	CPathNode* pNextPathNode = &ThePaths.m_pathNodes[pVehicle->AutoPilot.m_nNextRouteNode];
	CCarPathLink* pNextLink = &ThePaths.m_carPathLinks[ThePaths.m_carPathConnections[nextLink + pCurNode->firstLink]];
	CCarPathLink* pCurLink = &ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo];
	pVehicle->AutoPilot.m_nPrevRouteNode = pVehicle->AutoPilot.m_nCurrentRouteNode;
	pVehicle->AutoPilot.m_nCurrentRouteNode = pVehicle->AutoPilot.m_nNextRouteNode;
	pVehicle->AutoPilot.m_nNextRouteNode = newNextNode;
	pVehicle->AutoPilot.m_nTimeEnteredCurve += pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve;
	pVehicle->AutoPilot.m_nPreviousPathNodeInfo = pVehicle->AutoPilot.m_nCurrentPathNodeInfo;
	pVehicle->AutoPilot.m_nCurrentPathNodeInfo = pVehicle->AutoPilot.m_nNextPathNodeInfo;
	pVehicle->AutoPilot.m_nPreviousDirection = pVehicle->AutoPilot.m_nCurrentDirection;
	pVehicle->AutoPilot.m_nCurrentDirection = pVehicle->AutoPilot.m_nNextDirection;
	pVehicle->AutoPilot.m_nCurrentLane = pVehicle->AutoPilot.m_nNextLane;
	pVehicle->AutoPilot.m_nNextPathNodeInfo = ThePaths.m_carPathConnections[nextLink + pCurNode->firstLink];
	int8 lanesOnNextNode;
	if (curNode >= pVehicle->AutoPilot.m_nNextRouteNode) {
		pVehicle->AutoPilot.m_nNextDirection = 1;
		lanesOnNextNode = pNextLink->numRightLanes;
	}
	else {
		pVehicle->AutoPilot.m_nNextDirection = -1;
		lanesOnNextNode = pNextLink->numLeftLanes;
	}
	float currentPathLinkForwardX = pVehicle->AutoPilot.m_nCurrentDirection * pCurLink->GetDirX();
	float currentPathLinkForwardY = pVehicle->AutoPilot.m_nCurrentDirection * pCurLink->GetDirY();
	float nextPathLinkForwardX = pVehicle->AutoPilot.m_nNextDirection * pNextLink->GetDirX();
	float nextPathLinkForwardY = pVehicle->AutoPilot.m_nNextDirection * pNextLink->GetDirY();
	if (lanesOnNextNode >= 0) {
		CVector2D dist = pNextPathNode->GetPosition() - pCurNode->GetPosition();
		if (dist.MagnitudeSqr() >= SQR(7.0f)){
			/* 25% chance vehicle will try to switch lane */
			/* No lane switching if following car from far away */
			/* ...although it's always one of those. */
			if ((General_GetRandomNumber() & 0x600) == 0 &&
			  pVehicle->AutoPilot.m_nCarMission != MISSION_RAMPLAYER_FARAWAY &&
			  pVehicle->AutoPilot.m_nCarMission != MISSION_BLOCKPLAYER_FARAWAY &&
			  pVehicle->AutoPilot.m_nCarMission != MISSION_RAMCAR_FARAWAY &&
			  pVehicle->AutoPilot.m_nCarMission != MISSION_BLOCKCAR_FARAWAY){
				if (General_GetRandomTrueFalse())
					pVehicle->AutoPilot.m_nNextLane += 1;
				else
					pVehicle->AutoPilot.m_nNextLane -= 1;
			}
		}
		// Delegate the limits of the lane to the C implementation
		pVehicle->AutoPilot.m_nNextLane = CarCtrl_ClampNextLane(pVehicle->AutoPilot.m_nNextLane, lanesOnNextNode);
	}
	else {
		pVehicle->AutoPilot.m_nNextLane = pVehicle->AutoPilot.m_nCurrentLane;
	}
	if (pVehicle->AutoPilot.m_bStayInFastLane)
		pVehicle->AutoPilot.m_nNextLane = 0;
	// Delegate the position in the lane to the C implementation
	float positionOnCurrentLinkIncludingLaneXY[2];
	CarCtrl_LanePosition(pCurLink->GetX(), pCurLink->GetY(), pVehicle->AutoPilot.m_nCurrentLane + pCurLink->OneWayLaneOffset(),
		currentPathLinkForwardX, currentPathLinkForwardY, LANE_WIDTH, positionOnCurrentLinkIncludingLaneXY);
	CVector positionOnCurrentLinkIncludingLane(positionOnCurrentLinkIncludingLaneXY[0], positionOnCurrentLinkIncludingLaneXY[1], 0.0f);
	// Delegate the position in the lane to the C implementation
	float positionOnNextLinkIncludingLaneXY[2];
	CarCtrl_LanePosition(pNextLink->GetX(), pNextLink->GetY(), pVehicle->AutoPilot.m_nNextLane + pNextLink->OneWayLaneOffset(),
		nextPathLinkForwardX, nextPathLinkForwardY, LANE_WIDTH, positionOnNextLinkIncludingLaneXY);
	CVector positionOnNextLinkIncludingLane(positionOnNextLinkIncludingLaneXY[0], positionOnNextLinkIncludingLaneXY[1], 0.0f);
	float directionCurrentLinkX = pCurLink->GetDirX() * pVehicle->AutoPilot.m_nCurrentDirection;
	float directionCurrentLinkY = pCurLink->GetDirY() * pVehicle->AutoPilot.m_nCurrentDirection;
	float directionNextLinkX = pNextLink->GetDirX() * pVehicle->AutoPilot.m_nNextDirection;
	float directionNextLinkY = pNextLink->GetDirY() * pVehicle->AutoPilot.m_nNextDirection;
	/* We want to make a path between two links that may not have the same forward directions a curve. */
	pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve = CarCtrl_CurveTime(Curves_CalcSpeedScaleFactor(
		CurvesVector_FromVector(*(&positionOnCurrentLinkIncludingLane)),
		CurvesVector_FromVector(*(&positionOnNextLinkIncludingLane)),
		directionCurrentLinkX,
		directionCurrentLinkY,
		directionNextLinkX,
		directionNextLinkY
	), pVehicle->AutoPilot.m_fMaxTrafficSpeed);
	// Delegate the minimum time on the curve to the C implementation
	pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve = CarCtrl_MinCurveTime(pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve);
}

bool CarCtrl_PickNextNodeToFollowPath(CVehicle* pVehicle)
{
	if (pVehicle->m_nRouteSeed)
		General_SetRandomSeed(pVehicle->m_nRouteSeed);
	int curNode = pVehicle->AutoPilot.m_nNextRouteNode;
	CPathNode* pCurNode = &ThePaths.m_pathNodes[curNode];
	if (pVehicle->AutoPilot.m_nPathFindNodesCount == 0){
		ThePaths.DoPathSearch(0, pVehicle->GetPosition(), curNode,
			AutoPilot_ToVector(pVehicle->AutoPilot.m_vecDestinationCoors), pVehicle->AutoPilot.m_aPathFindNodesInfo,
			&pVehicle->AutoPilot.m_nPathFindNodesCount, NUM_PATH_NODES_IN_AUTOPILOT,
			pVehicle, nil, 999999.9f, -1);
		if (pVehicle->AutoPilot.m_nPathFindNodesCount < 2)
			return true;
		AutoPilot_RemoveOnePathNode(&pVehicle->AutoPilot);
	}
	CPathNode* pNextPathNode = &ThePaths.m_pathNodes[pVehicle->AutoPilot.m_nNextRouteNode];
	CCarPathLink* pCurLink = &ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo];
	pVehicle->AutoPilot.m_nPrevRouteNode = pVehicle->AutoPilot.m_nCurrentRouteNode;
	pVehicle->AutoPilot.m_nCurrentRouteNode = pVehicle->AutoPilot.m_nNextRouteNode;
	pVehicle->AutoPilot.m_nNextRouteNode = pVehicle->AutoPilot.m_aPathFindNodesInfo[0] - ThePaths.m_pathNodes;
	AutoPilot_RemoveOnePathNode(&pVehicle->AutoPilot);
	pVehicle->AutoPilot.m_nTimeEnteredCurve += pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve;
	pVehicle->AutoPilot.m_nPreviousPathNodeInfo = pVehicle->AutoPilot.m_nCurrentPathNodeInfo;
	pVehicle->AutoPilot.m_nCurrentPathNodeInfo = pVehicle->AutoPilot.m_nNextPathNodeInfo;
	pVehicle->AutoPilot.m_nPreviousDirection = pVehicle->AutoPilot.m_nCurrentDirection;
	pVehicle->AutoPilot.m_nCurrentDirection = pVehicle->AutoPilot.m_nNextDirection;
	pVehicle->AutoPilot.m_nCurrentLane = pVehicle->AutoPilot.m_nNextLane;
	int nextLink = 0;
	for (int i = pCurNode->firstLink; ThePaths.ConnectedNode(i) != pVehicle->AutoPilot.m_nNextRouteNode; i++, nextLink++)
		;
	CCarPathLink* pNextLink = &ThePaths.m_carPathLinks[ThePaths.m_carPathConnections[nextLink + pCurNode->firstLink]];
	pVehicle->AutoPilot.m_nNextPathNodeInfo = ThePaths.m_carPathConnections[nextLink + pCurNode->firstLink];
	int8 lanesOnNextNode;
	if (curNode >= pVehicle->AutoPilot.m_nNextRouteNode) {
		pVehicle->AutoPilot.m_nNextDirection = 1;
		lanesOnNextNode = pNextLink->numLeftLanes;
	}
	else {
		pVehicle->AutoPilot.m_nNextDirection = -1;
		lanesOnNextNode = pNextLink->numRightLanes;
	}
	float currentPathLinkForwardX = pVehicle->AutoPilot.m_nCurrentDirection * pCurLink->GetDirX();
	float currentPathLinkForwardY = pVehicle->AutoPilot.m_nCurrentDirection * pCurLink->GetDirY();
	float nextPathLinkForwardX = pVehicle->AutoPilot.m_nNextDirection * pNextLink->GetDirX();
	float nextPathLinkForwardY = pVehicle->AutoPilot.m_nNextDirection * pNextLink->GetDirY();
	if (lanesOnNextNode >= 0) {
		CVector2D dist = pNextPathNode->GetPosition() - pCurNode->GetPosition();
		if (dist.MagnitudeSqr() >= SQR(7.0f) && (General_GetRandomNumber() & 0x600) == 0) {
			if (General_GetRandomTrueFalse())
				pVehicle->AutoPilot.m_nNextLane += 1;
			else
				pVehicle->AutoPilot.m_nNextLane -= 1;
		}
		// Delegate the limits of the lane to the C implementation
		pVehicle->AutoPilot.m_nNextLane = CarCtrl_ClampNextLane(pVehicle->AutoPilot.m_nNextLane, lanesOnNextNode);
	}
	else {
		pVehicle->AutoPilot.m_nNextLane = pVehicle->AutoPilot.m_nCurrentLane;
	}
	if (pVehicle->AutoPilot.m_bStayInFastLane)
		pVehicle->AutoPilot.m_nNextLane = 0;
	// Delegate the position in the lane to the C implementation
	float positionOnCurrentLinkIncludingLaneXY[2];
	CarCtrl_LanePosition(pCurLink->GetX(), pCurLink->GetY(), pVehicle->AutoPilot.m_nCurrentLane + pCurLink->OneWayLaneOffset(),
		currentPathLinkForwardX, currentPathLinkForwardY, LANE_WIDTH, positionOnCurrentLinkIncludingLaneXY);
	CVector positionOnCurrentLinkIncludingLane(positionOnCurrentLinkIncludingLaneXY[0], positionOnCurrentLinkIncludingLaneXY[1], 0.0f);
	// Delegate the position in the lane to the C implementation
	float positionOnNextLinkIncludingLaneXY[2];
	CarCtrl_LanePosition(pNextLink->GetX(), pNextLink->GetY(), pVehicle->AutoPilot.m_nNextLane + pNextLink->OneWayLaneOffset(),
		nextPathLinkForwardX, nextPathLinkForwardY, LANE_WIDTH, positionOnNextLinkIncludingLaneXY);
	CVector positionOnNextLinkIncludingLane(positionOnNextLinkIncludingLaneXY[0], positionOnNextLinkIncludingLaneXY[1], 0.0f);
	float directionCurrentLinkX = pCurLink->GetDirX() * pVehicle->AutoPilot.m_nCurrentDirection;
	float directionCurrentLinkY = pCurLink->GetDirY() * pVehicle->AutoPilot.m_nCurrentDirection;
	float directionNextLinkX = pNextLink->GetDirX() * pVehicle->AutoPilot.m_nNextDirection;
	float directionNextLinkY = pNextLink->GetDirY() * pVehicle->AutoPilot.m_nNextDirection;
	/* We want to make a path between two links that may not have the same forward directions a curve. */
	pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve = CarCtrl_CurveTime(Curves_CalcSpeedScaleFactor(
		CurvesVector_FromVector(*(&positionOnCurrentLinkIncludingLane)),
		CurvesVector_FromVector(*(&positionOnNextLinkIncludingLane)),
		directionCurrentLinkX,
		directionCurrentLinkY,
		directionNextLinkX,
		directionNextLinkY
	), pVehicle->AutoPilot.m_fMaxTrafficSpeed);
	// Delegate the minimum time on the curve to the C implementation
	pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve = CarCtrl_MinCurveTime(pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve);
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
	CVector2D posBehind = (CVector2D)pVehicle->GetPosition() - 3 * pVehicle->GetForward() / 2;
	CVector2D posTarget = *pPoint;
	CVector2D direction = posBehind - posTarget;
	CVector2D midPos = posTarget + direction * 3 / direction.Magnitude();
	float actualAheadZ;
	float actualBehindZ;
	CColPoint point;
	CEntity* pRoadObject;
	if (StoredPoly_IsValidVerticalLine(StoredPoly_PositionRef(CVector(posTarget.x, posTarget.y, pVehicle->GetPosition().z - 3.0f)),pVehicle->GetPosition().z - 3.0f,&point,&pVehicle->m_aCollPolys[0])){
		actualAheadZ = point.point.z;
	}else if (World_ProcessVerticalLine(CVector(posTarget.x, posTarget.y, pVehicle->GetPosition().z + 1.5f),
	  pVehicle->GetPosition().z - 2.0f, point,
	  pRoadObject, true, false, false, false, false, false, &pVehicle->m_aCollPolys[0])){
		actualAheadZ = point.point.z;
		pVehicle->m_pCurGroundEntity = pRoadObject;
		if (CarCtrl_ThisRoadObjectCouldMove(pRoadObject->GetModelIndex()))
			pVehicle->m_aCollPolys[0].valid = false;
	}else if (World_ProcessVerticalLine(CVector(posTarget.x, posTarget.y, pVehicle->GetPosition().z + 3.0f),
	  pVehicle->GetPosition().z - 3.0f, point,
	  pRoadObject, true, false, false, false, false, false, &pVehicle->m_aCollPolys[0])) {
		actualAheadZ = point.point.z;
		pVehicle->m_pCurGroundEntity = pRoadObject;
		if (CarCtrl_ThisRoadObjectCouldMove(pRoadObject->GetModelIndex()))
			pVehicle->m_aCollPolys[0].valid = false;
	}else{
		actualAheadZ = pVehicle->m_fMapObjectHeightAhead;
	}
	pVehicle->m_fMapObjectHeightAhead = actualAheadZ;
	if (StoredPoly_IsValidVerticalLine(StoredPoly_PositionRef(CVector(midPos.x, midPos.y, pVehicle->GetPosition().z - 3.0f)),pVehicle->GetPosition().z - 3.0f,&point,&pVehicle->m_aCollPolys[1])){
		actualBehindZ = point.point.z;
	}else if (World_ProcessVerticalLine(CVector(midPos.x, midPos.y, pVehicle->GetPosition().z + 1.5f),
	  pVehicle->GetPosition().z - 2.0f, point,
	  pRoadObject, true, false, false, false, false, false, &pVehicle->m_aCollPolys[1])){
		actualBehindZ = point.point.z;
		pVehicle->m_pCurGroundEntity = pRoadObject;
		if (CarCtrl_ThisRoadObjectCouldMove(pRoadObject->GetModelIndex()))
			pVehicle->m_aCollPolys[1].valid = false;
	}else if (World_ProcessVerticalLine(CVector(midPos.x, midPos.y, pVehicle->GetPosition().z + 3.0f),
	  pVehicle->GetPosition().z - 3.0f, point,
	  pRoadObject, true, false, false, false, false, false, &pVehicle->m_aCollPolys[1])){
		actualBehindZ = point.point.z;
		pVehicle->m_pCurGroundEntity = pRoadObject;
		if (CarCtrl_ThisRoadObjectCouldMove(pRoadObject->GetModelIndex()))
			pVehicle->m_aCollPolys[1].valid = false;
	}else{
		actualBehindZ = pVehicle->m_fMapObjectHeightBehind;
	}
	pVehicle->m_fMapObjectHeightBehind = actualBehindZ;
	// Delegate the right and forward vectors to the C implementation
	float slopeRight[3], slopeForward[3];
	CarCtrl_RoadSlopeOrientation(midPos.x, midPos.y, posTarget.x, posTarget.y, actualAheadZ, actualBehindZ, slopeRight, slopeForward);
	pVehicle->GetRight() = CVector(slopeRight[0], slopeRight[1], slopeRight[2]); // rouz edit (ChatGPT)
	pVehicle->GetForward() = CVector(slopeForward[0], slopeForward[1], slopeForward[2]); // rouz edit (ChatGPT)
	pVehicle->GetUp() = CrossProduct(pVehicle->GetRight(), pVehicle->GetForward()); // rouz edit (ChatGPT)
	pVehicle->SetPosition((CVector(midPos.x, midPos.y, actualBehindZ) + CVector(posTarget.x, posTarget.y, actualAheadZ)) / 2);
	pVehicle->GetMatrix().GetPosition().z += pVehicle->GetHeightAboveRoad();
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
	switch (pVehicle->AutoPilot.m_nTempAction){
	case TEMPACT_WAIT:
		swerve = 0.0f;
		accel = 0.0f;
		brake = 0.2f;
		handbrake = false;
		if ((*Timer_GetTimeInMilliseconds()) > pVehicle->AutoPilot.m_nTimeTempAction){
			pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
			pVehicle->AutoPilot.m_nAntiReverseTimer = (*Timer_GetTimeInMilliseconds());
			pVehicle->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds());
		}
		break;
	case TEMPACT_REVERSE:
		CarCtrl_SteerAICarWithPhysics_OnlyMission(pVehicle, &swerve, &accel, &brake, &handbrake);
		handbrake = false;
		swerve = -swerve;
		if (DotProduct(pVehicle->GetMoveSpeed(), pVehicle->GetForward()) > 0.04f){
			accel = 0.0f;
			brake = 0.5f;
		}else{
			accel = -0.5f;
			brake = 0.0f;
		}
		if ((*Timer_GetTimeInMilliseconds()) > pVehicle->AutoPilot.m_nTimeTempAction)
			pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		break;
	case TEMPACT_HANDBRAKETURNLEFT:
		swerve = 1.0f;
		accel = 0.0f;
		brake = 0.0f;
		handbrake = true;
		if ((*Timer_GetTimeInMilliseconds()) > pVehicle->AutoPilot.m_nTimeTempAction)
			pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		break;
	case TEMPACT_HANDBRAKETURNRIGHT:
		swerve = -1.0f;
		accel = 0.0f;
		brake = 0.0f;
		handbrake = true;
		if ((*Timer_GetTimeInMilliseconds()) > pVehicle->AutoPilot.m_nTimeTempAction)
			pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		break;
	case TEMPACT_HANDBRAKESTRAIGHT:
		swerve = 0.0f;
		accel = 0.0f;
		brake = 0.0f;
		handbrake = true;
		if ((*Timer_GetTimeInMilliseconds()) > pVehicle->AutoPilot.m_nTimeTempAction)
			pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		break;
	case TEMPACT_TURNLEFT:
		swerve = 1.0f;
		accel = 1.0f;
		brake = 0.0f;
		handbrake = false;
		if ((*Timer_GetTimeInMilliseconds()) > pVehicle->AutoPilot.m_nTimeTempAction)
			pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		break;
	case TEMPACT_TURNRIGHT:
		swerve = -1.0f;
		accel = 1.0f;
		brake = 0.0f;
		handbrake = false;
		if ((*Timer_GetTimeInMilliseconds()) > pVehicle->AutoPilot.m_nTimeTempAction)
			pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		break;
	case TEMPACT_GOFORWARD:
		swerve = 0.0f;
		accel = 0.5f;
		brake = 0.0f;
		handbrake = false;
		if ((*Timer_GetTimeInMilliseconds()) > pVehicle->AutoPilot.m_nTimeTempAction)
			pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		break;
	case TEMPACT_SWERVELEFT:
	case TEMPACT_SWERVERIGHT:
		swerve = (pVehicle->AutoPilot.m_nTempAction == TEMPACT_SWERVERIGHT) ? 0.15f : -0.15f;
		accel = 0.0f;
		brake = 0.001f;
		handbrake = false;
		if ((*Timer_GetTimeInMilliseconds()) > pVehicle->AutoPilot.m_nTimeTempAction - 1000)
			swerve = -swerve;
		if ((*Timer_GetTimeInMilliseconds()) > pVehicle->AutoPilot.m_nTimeTempAction)
			pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		break;
	default:
		CarCtrl_SteerAICarWithPhysics_OnlyMission(pVehicle, &swerve, &accel, &brake, &handbrake);
		break;
	}
	pVehicle->m_fSteerAngle = swerve;
	pVehicle->bIsHandbrakeOn = handbrake;
	pVehicle->m_fGasPedal = accel;
	pVehicle->m_fBrakePedal = brake;
}

void CarCtrl_SteerAICarWithPhysics_OnlyMission(CVehicle* pVehicle, float* pSwerve, float* pAccel, float* pBrake, bool* pHandbrake)
{
	switch (pVehicle->AutoPilot.m_nCarMission) {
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
		if (pVehicle->AutoPilot.m_bIgnorePathfinding) {
			*pSwerve = 0.0f;
			*pAccel = 1.0f;
			*pBrake = 0.0f;
			*pHandbrake = false;
		}else
			CarCtrl_SteerAICarWithPhysicsFollowPath(pVehicle, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_RAMPLAYER_CLOSE:
	{
		CVector2D targetPos = FindPlayerCoors();
		if (FindPlayerVehicle()){
			if (pVehicle->m_randomSeed & 1 && DotProduct(FindPlayerVehicle()->GetForward(), pVehicle->GetForward()) > 0.5f){
				float targetWidth = FindPlayerVehicle()->GetColModel()->boundingBox.max.x;
				float ownWidth = pVehicle->GetColModel()->boundingBox.max.x;
				if (pVehicle->m_randomSeed & 2){
					targetPos += (targetWidth + ownWidth - 0.2f) * FindPlayerVehicle()->GetRight();
				}else{
					targetPos -= (targetWidth + ownWidth - 0.2f) * FindPlayerVehicle()->GetRight();
				}
				float targetSpeed = FindPlayerVehicle()->GetMoveSpeed().Magnitude();
				float distanceToTarget = ((CVector2D)pVehicle->GetPosition() - targetPos).Magnitude();
				if (12.0f * targetSpeed + 2.0f > distanceToTarget && pVehicle->AutoPilot.m_nTempAction == TEMPACT_NONE){
					pVehicle->AutoPilot.m_nTempAction = (pVehicle->m_randomSeed & 2) ? TEMPACT_TURNLEFT : TEMPACT_TURNRIGHT;
					pVehicle->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + 250;
				}
			}else{
				targetPos += FindPlayerVehicle()->GetRight() / 160 * ((pVehicle->m_randomSeed & 0xFF) - 128);
			}
		}
		CarCtrl_SteerAICarWithPhysicsHeadingForTarget(pVehicle, FindPlayerVehicle(), targetPos.x, targetPos.y, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	}
	case MISSION_BLOCKPLAYER_CLOSE:
		CarCtrl_SteerAICarWithPhysicsTryingToBlockTarget(pVehicle, FindPlayerCoors().x, FindPlayerCoors().y,
			FindPlayerSpeed().x, FindPlayerSpeed().y, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_BLOCKPLAYER_HANDBRAKESTOP:
		CarCtrl_SteerAICarWithPhysicsTryingToBlockTarget_Stop(pVehicle, FindPlayerCoors().x, FindPlayerCoors().y,
			FindPlayerSpeed().x, FindPlayerSpeed().y, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_WAITFORDELETION:
	case MISSION_HELI_LAND:
		return;
	case MISSION_GOTOCOORDS_STRAIGHT:
	case MISSION_GOTO_COORDS_STRAIGHT_ACCURATE:
		CarCtrl_SteerAICarWithPhysicsHeadingForTarget(pVehicle, nil,
			pVehicle->AutoPilot.m_vecDestinationCoors.x, pVehicle->AutoPilot.m_vecDestinationCoors.y,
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
			pVehicle->AutoPilot.m_vecDestinationCoors.x, pVehicle->AutoPilot.m_vecDestinationCoors.y,
			pSwerve, pAccel, pBrake);
		*pHandbrake = false;
		return;
	case MISSION_RAMCAR_CLOSE:
		CarCtrl_SteerAICarWithPhysicsHeadingForTarget(pVehicle, pVehicle->AutoPilot.m_pTargetCar,
			pVehicle->AutoPilot.m_pTargetCar->GetPosition().x, pVehicle->AutoPilot.m_pTargetCar->GetPosition().y,
			pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_BLOCKCAR_CLOSE:
		CarCtrl_SteerAICarWithPhysicsTryingToBlockTarget(pVehicle,
			pVehicle->AutoPilot.m_pTargetCar->GetPosition().x,
			pVehicle->AutoPilot.m_pTargetCar->GetPosition().y,
			pVehicle->AutoPilot.m_pTargetCar->GetMoveSpeed().x,
			pVehicle->AutoPilot.m_pTargetCar->GetMoveSpeed().y,
			pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_BLOCKCAR_HANDBRAKESTOP:
		CarCtrl_SteerAICarWithPhysicsTryingToBlockTarget_Stop(pVehicle,
			pVehicle->AutoPilot.m_pTargetCar->GetPosition().x,
			pVehicle->AutoPilot.m_pTargetCar->GetPosition().y,
			pVehicle->AutoPilot.m_pTargetCar->GetMoveSpeed().x,
			pVehicle->AutoPilot.m_pTargetCar->GetMoveSpeed().y,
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
			pVehicle->AutoPilot.m_vecDestinationCoors.x, pVehicle->AutoPilot.m_vecDestinationCoors.y,
			pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_SLOWLY_DRIVE_TOWARDS_PLAYER_2:
		CarCtrl_SteerAICarWithPhysicsHeadingForTarget(pVehicle, nil, FindPlayerCoors().x, FindPlayerCoors().y,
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
	CVector player = FindPlayerSpeed() + 0.1f * FindPlayerEntity()->GetForward();
	player.z = 0.0f;
	CVector right(pVehicle->GetRight().x, pVehicle->GetRight().y, 0.0f); // rouz edit (ChatGPT)
	right.Normalise();
	CVector forward(pVehicle->GetForward().x, pVehicle->GetForward().y, 0.0f);
	forward.Normalise();
	float dpPlayerAndRight = DotProduct(player, right);
	if (dpPlayerAndRight == 0.0f)
		dpPlayerAndRight = 0.01f;
	float dpDiffAndRight = -DotProduct((FindPlayerCoors() - pVehicle->GetPosition()), right) / dpPlayerAndRight;
	if (dpDiffAndRight < 0.0f) {
		*pAccel = 0.0f;
		*pBrake = 0.0f;
		return;
	}
	float dpSpeedAndForward = DotProduct(pVehicle->GetMoveSpeed(), forward);
	float dpPlayerAndForward = DotProduct(player, forward);
	float dpDiffAndForward = DotProduct((FindPlayerCoors() - pVehicle->GetPosition()), forward);
	// Delegate the pedals to the C implementation
	CarCtrl_BlockForwardBackPedals(dpPlayerAndForward, dpDiffAndRight, dpDiffAndForward, dpSpeedAndForward, pAccel, pBrake, pHandbrake);
}

void CarCtrl_SteerAIBoatWithPhysicsHeadingForTarget(CVehicle* pVehicle, float targetX, float targetY, float* pSwerve, float* pAccel, float* pBrake)
{
	float angleToTarget = General_GetATanOfXY(targetX - pVehicle->GetPosition().x, targetY - pVehicle->GetPosition().y);
	// Delegate the angle of the normalised forward direction to the C implementation
	float angleForward = CarCtrl_ForwardAngle(pVehicle->GetForward().x, pVehicle->GetForward().y);
	float steerAngle = CarCtrl_LimitRadianAngle(angleToTarget - angleForward);
	steerAngle = Clamp(steerAngle, -DEFAULT_MAX_STEER_ANGLE, DEFAULT_MAX_STEER_ANGLE);
#ifdef FIX_BUGS
	float speedTarget = AutoPilot_GetCruiseSpeed(&pVehicle->AutoPilot);
#else
	float speedTarget = pVehicle->AutoPilot.m_nCruiseSpeed;
#endif
	float currentSpeed = pVehicle->GetMoveSpeed().Magnitude() * GAME_SPEED_TO_CARAI_SPEED;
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
	float distanceToPlayer = (FindPlayerCoors() - pVehicle->GetPosition()).Magnitude();
	// Delegate the projection of the aim to the C implementation
	float projection = CarCtrl_BoatProjection(distanceToPlayer);
	CVector2D vecToProjection = FindPlayerCoors() + FindPlayerSpeed() * projection * GAME_SPEED_TO_CARAI_SPEED;
	float angleToTarget = General_GetATanOfXY(vecToProjection.x - pVehicle->GetPosition().x, vecToProjection.y - pVehicle->GetPosition().y);
	// Delegate the angle of the normalised forward direction to the C implementation
	float angleForward = CarCtrl_ForwardAngle(pVehicle->GetForward().x, pVehicle->GetForward().y);
	float steerAngle = CarCtrl_LimitRadianAngle(angleToTarget - angleForward);
#ifdef FIX_BUGS
	float speedTarget = AutoPilot_GetCruiseSpeed(&pVehicle->AutoPilot);
#else
	float speedTarget = pVehicle->AutoPilot.m_nCruiseSpeed;
#endif
	float currentSpeed = pVehicle->GetMoveSpeed().Magnitude() * GAME_SPEED_TO_CARAI_SPEED;
	float speedDiff = speedTarget - currentSpeed;
	// Delegate the acceleration to the C implementation
	*pAccel = CarCtrl_BoatAccel(speedDiff, currentSpeed);
	*pBrake = 0.0f;
	*pSwerve = steerAngle;
	*pHandbrake = false;
	if (pVehicle->GetModelIndex() == MI_PREDATOR && distanceToPlayer < 40.0f && steerAngle < 0.15f)
		pVehicle->FireFixedMachineGuns();
}

float CarCtrl_FindMaxSteerAngle(CVehicle* pVehicle)
{
	return pVehicle->GetModelIndex() == MI_ENFORCER ? 0.7f : DEFAULT_MAX_STEER_ANGLE;
}

void CarCtrl_SteerAIHeliTowardsTargetCoors(CAutomobile* pHeli)
{
	if (pHeli->m_aWheelSpeed[1] < 0.22f)
		pHeli->m_aWheelSpeed[1] += 0.001f;
	if (pHeli->m_aWheelSpeed[1] < 0.15f)
		return;
	CVector2D vecToTarget = AutoPilot_ToVector(pHeli->AutoPilot.m_vecDestinationCoors) - pHeli->GetPosition();
	float distanceToTarget = vecToTarget.Magnitude();
#ifdef FIX_BUGS
	float speed = AutoPilot_GetCruiseSpeed(&pHeli->AutoPilot) * 0.01f;
#else
	float speed = pHeli->AutoPilot.m_nCruiseSpeed * 0.01f;
#endif
	// Delegate the scale of the speed to the C implementation
	speed *= CarCtrl_HeliSpeedScale(distanceToTarget);
	vecToTarget.Normalise();
	CVector2D vecAdvanceThisFrame(vecToTarget * speed);
	// Delegate the air resistance to the C implementation
	float resistance = CarCtrl_AirResistance(0.997f, (*Timer_GetTimeStep()));
	pHeli->m_vecMoveSpeed.x *= resistance;
	pHeli->m_vecMoveSpeed.y *= resistance;
	CVector2D vecSpeedDirection = vecAdvanceThisFrame - pHeli->m_vecMoveSpeed;
	float vecSpeedChangeLength = vecSpeedDirection.Magnitude();
	vecSpeedDirection.Normalise();
	float changeMultiplier = 0.002f * (*Timer_GetTimeStep());
	if (distanceToTarget < 5.0f)
		changeMultiplier /= 5.0f;
	if (vecSpeedChangeLength < changeMultiplier)
		pHeli->SetMoveSpeed(vecAdvanceThisFrame.x, vecAdvanceThisFrame.y, pHeli->GetMoveSpeed().z);
	else
		pHeli->AddToMoveSpeed(vecSpeedDirection * changeMultiplier);
	pHeli->GetMatrix().Translate((*Timer_GetTimeStep()) * pHeli->GetMoveSpeed().x, (*Timer_GetTimeStep()) * pHeli->GetMoveSpeed().y, 0.0f);
	float ZTarget = pHeli->AutoPilot.m_vecDestinationCoors.z;
	if ((*Timer_GetTimeInMilliseconds()) & 0x800) // switch every ~2 seconds
		ZTarget += 2.0f;
	float ZSpeedTarget = (ZTarget - pHeli->GetPosition().z) * 0.01f;
	float ZSpeedChangeTarget = ZSpeedTarget - pHeli->GetMoveSpeed().z;
	// Delegate the vertical speed to the C implementation
	if (!pHeli->bHeliDestroyed)
		pHeli->SetMoveSpeed(pHeli->GetMoveSpeed().x, pHeli->GetMoveSpeed().y, CarCtrl_HeliZSpeed(pHeli->GetMoveSpeed().z, ZSpeedTarget, (*Timer_GetTimeStep()), false));
	pHeli->GetMatrix().Translate(0.0f, 0.0f, (*Timer_GetTimeStep()) * pHeli->GetMoveSpeed().z);
	// Delegate the air resistance to the C implementation
	pHeli->m_vecTurnSpeed.z *= CarCtrl_AirResistance(0.99f, (*Timer_GetTimeStep()));
	float ZTurnSpeedTarget;
	if (distanceToTarget < 8.0f && pHeli->m_fHeliOrientation < 0.0f)
		ZTurnSpeedTarget = 0.0f;
	else {
		float fAngleTarget = General_GetATanOfXY(vecToTarget.x, vecToTarget.y) + PI;
		if (pHeli->m_fHeliOrientation >= 0.0f)
			fAngleTarget = pHeli->m_fHeliOrientation;
		fAngleTarget -= pHeli->m_fOrientation;
		// Delegate the wrap of the angle to the C implementation
		CarCtrl_WrapAngleUp(&fAngleTarget);
		// Delegate the wrap of the angle to the C implementation
		CarCtrl_WrapAngleDown(&fAngleTarget);
		// Delegate the turn speed to aim at to the C implementation
		ZTurnSpeedTarget = CarCtrl_HeliTurnSpeedTarget(fAngleTarget);
	}
	// Delegate the approach of the turn speed to the C implementation
	pHeli->m_vecTurnSpeed.z = CarCtrl_ApproachValue(pHeli->GetTurnSpeed().z, ZTurnSpeedTarget, 0.0002f * (*Timer_GetTimeStep()));
	pHeli->m_fOrientation += pHeli->GetTurnSpeed().z * (*Timer_GetTimeStep());
	CVector up;
	if (pHeli->bHeliMinimumTilt)
		up = CVector(0.5f * pHeli->GetMoveSpeed().x, 0.5f * pHeli->GetMoveSpeed().y, 1.0f);
	else
		up = CVector(3.0f * pHeli->GetMoveSpeed().x, 3.0f * pHeli->GetMoveSpeed().y, 1.0f);
	up.Normalise();
	// Delegate the direction of the helicopter to the C implementation
	float headingXY[2];
	CarCtrl_OrientationDirection(pHeli->m_fOrientation, headingXY);
	CVector forward(headingXY[0], headingXY[1], 0.0f);
	CVector right = CrossProduct(up, forward);
	forward = CrossProduct(up, right);
	pHeli->GetMatrix().GetRight() = right;
	pHeli->GetMatrix().GetForward() = forward;
	pHeli->GetMatrix().GetUp() = up;
}

void CarCtrl_SteerAIPlaneTowardsTargetCoors(CAutomobile* pPlane)
{
	CVector2D vecToTarget = AutoPilot_ToVector(pPlane->AutoPilot.m_vecDestinationCoors) - pPlane->GetPosition();
	float fForwardZ = (pPlane->AutoPilot.m_vecDestinationCoors.z - pPlane->GetPosition().z) / vecToTarget.Magnitude();
	// Delegate the limit to the C implementation
	fForwardZ = General_ClampFloat(fForwardZ, -0.3f, 0.3f);
	float angle = General_GetATanOfXY(vecToTarget.x, vecToTarget.y);
	// Delegate the angle wrapping to the C implementation
	angle = General_ReduceAbove(angle, TWOPI, TWOPI);
	float difference = CarCtrl_LimitRadianAngle(angle - pPlane->m_fOrientation);
	// Delegate the steering of the plane to the C implementation
	pPlane->m_fPlaneSteer = CarCtrl_PlaneSteer(difference, pPlane->m_fPlaneSteer, (*Timer_GetTimeStep()));
	pPlane->m_fOrientation += pPlane->m_fPlaneSteer * (*Timer_GetTimeStep());
	CVector up(0.0f, 0.0f, 1.0f);
	up.Normalise();
	// Delegate the direction of the plane to the C implementation
	float headingXY[2];
	CarCtrl_OrientationDirection(pPlane->m_fOrientation, headingXY);
	CVector forward(headingXY[0], headingXY[1], fForwardZ);
	forward.Normalise();
	CVector right = CrossProduct(up, forward);
	right.z -= 5.0f * pPlane->m_fPlaneSteer;
	right.Normalise();
	up = CrossProduct(forward, right);
	up.Normalise();
	right = CrossProduct(forward, up);
	pPlane->GetMatrix().GetRight() = right;
	pPlane->GetMatrix().GetForward() = forward;
	pPlane->GetMatrix().GetUp() = up;
	// Delegate the split between the old and the new speed to the C implementation
	float newSplit = CarCtrl_PlaneSpeedSplit((*Timer_GetTimeStep()));
	float oldSplit = 1.0f - newSplit;
#ifdef FIX_BUGS
	pPlane->m_vecMoveSpeed = pPlane->m_vecMoveSpeed * oldSplit + AutoPilot_GetCruiseSpeed(&pPlane->AutoPilot) * 0.01f * forward * newSplit;
#else
	pPlane->m_vecMoveSpeed = pPlane->m_vecMoveSpeed * oldSplit + pPlane->AutoPilot.m_nCruiseSpeed * 0.01f * forward * newSplit;
#endif
	pPlane->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
}

void CarCtrl_SteerAICarWithPhysicsFollowPath(CVehicle* pVehicle, float* pSwerve, float* pAccel, float* pBrake, bool* pHandbrake)
{
	CVector2D forward = pVehicle->GetForward();
	forward.Normalise();
	CCarPathLink* pCurrentLink = &ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nCurrentPathNodeInfo];
	CCarPathLink* pNextLink = &ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo];
	CVector2D currentPathLinkForward(pCurrentLink->GetDirX() * pVehicle->AutoPilot.m_nCurrentDirection,
		pCurrentLink->GetDirY() * pVehicle->AutoPilot.m_nCurrentDirection);
	float nextPathLinkForwardX = pNextLink->GetDirX() * pVehicle->AutoPilot.m_nNextDirection;
	float nextPathLinkForwardY = pNextLink->GetDirY() * pVehicle->AutoPilot.m_nNextDirection;
	CVector2D positionOnCurrentLinkIncludingLane(
		pCurrentLink->GetX() + ((pVehicle->AutoPilot.m_nCurrentLane + pCurrentLink->OneWayLaneOffset()) * LANE_WIDTH) * currentPathLinkForward.y,
		pCurrentLink->GetY() - ((pVehicle->AutoPilot.m_nCurrentLane + pCurrentLink->OneWayLaneOffset()) * LANE_WIDTH) * currentPathLinkForward.x);
	CVector2D positionOnNextLinkIncludingLane(
		pNextLink->GetX() + ((pVehicle->AutoPilot.m_nNextLane + pNextLink->OneWayLaneOffset()) * LANE_WIDTH) * nextPathLinkForwardY,
		pNextLink->GetY() - ((pVehicle->AutoPilot.m_nNextLane + pNextLink->OneWayLaneOffset()) * LANE_WIDTH) * nextPathLinkForwardX);
	CVector2D distanceToNextNode = (CVector2D)pVehicle->GetPosition() - positionOnCurrentLinkIncludingLane;
	float scalarDistanceToNextNode = distanceToNextNode.Magnitude();
	CVector2D distanceBetweenNodes = positionOnNextLinkIncludingLane - positionOnCurrentLinkIncludingLane;
	float dp = DotProduct2D(distanceBetweenNodes, distanceToNextNode);
	if (scalarDistanceToNextNode < DISTANCE_TO_NEXT_NODE_TO_SELECT_NEW ||
	  dp > 0.0f && scalarDistanceToNextNode < DISTANCE_TO_FACING_NEXT_NODE_TO_SELECT_NEW ||
	  dp / (scalarDistanceToNextNode * distanceBetweenNodes.Magnitude()) > 0.7f ||
	  pVehicle->AutoPilot.m_nNextPathNodeInfo == pVehicle->AutoPilot.m_nCurrentPathNodeInfo){
		if (CarCtrl_PickNextNodeAccordingStrategy(pVehicle)) {
			switch (pVehicle->AutoPilot.m_nCarMission){
			case MISSION_GOTOCOORDS:
				pVehicle->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_STRAIGHT;
				CarCtrl_SteerAICarWithPhysicsHeadingForTarget(pVehicle, nil, pVehicle->AutoPilot.m_vecDestinationCoors.x,
					pVehicle->AutoPilot.m_vecDestinationCoors.y, pSwerve, pAccel, pBrake, pHandbrake);
				return;
			case MISSION_GOTOCOORDS_ACCURATE:
				pVehicle->AutoPilot.m_nCarMission = MISSION_GOTO_COORDS_STRAIGHT_ACCURATE;
				CarCtrl_SteerAICarWithPhysicsHeadingForTarget(pVehicle, nil, pVehicle->AutoPilot.m_vecDestinationCoors.x,
					pVehicle->AutoPilot.m_vecDestinationCoors.y, pSwerve, pAccel, pBrake, pHandbrake);
				return;
			default: break;
			}
		}
		pCurrentLink = &ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nCurrentPathNodeInfo];
		scalarDistanceToNextNode = CVector2D(
			pCurrentLink->GetX() + ((pVehicle->AutoPilot.m_nCurrentLane + pCurrentLink->OneWayLaneOffset()) * LANE_WIDTH) * currentPathLinkForward.y - pVehicle->GetPosition().x,
			pCurrentLink->GetY() - ((pVehicle->AutoPilot.m_nCurrentLane + pCurrentLink->OneWayLaneOffset()) * LANE_WIDTH) * currentPathLinkForward.x - pVehicle->GetPosition().y).Magnitude();		
		pNextLink = &ThePaths.m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo];
		currentPathLinkForward.x = pCurrentLink->GetDirX() * pVehicle->AutoPilot.m_nCurrentDirection;
		currentPathLinkForward.y = pCurrentLink->GetDirY() * pVehicle->AutoPilot.m_nCurrentDirection;
		nextPathLinkForwardX = pNextLink->GetDirX() * pVehicle->AutoPilot.m_nNextDirection;
		nextPathLinkForwardY = pNextLink->GetDirY() * pVehicle->AutoPilot.m_nNextDirection;
	}
	positionOnCurrentLinkIncludingLane.x = pCurrentLink->GetX() + ((pVehicle->AutoPilot.m_nCurrentLane + pCurrentLink->OneWayLaneOffset()) * LANE_WIDTH) * currentPathLinkForward.y;
	positionOnCurrentLinkIncludingLane.y = pCurrentLink->GetY() - ((pVehicle->AutoPilot.m_nCurrentLane + pCurrentLink->OneWayLaneOffset()) * LANE_WIDTH) * currentPathLinkForward.x;
	CVector2D projectedPosition = positionOnCurrentLinkIncludingLane - currentPathLinkForward * scalarDistanceToNextNode * 0.4f;
	if (scalarDistanceToNextNode > DISTANCE_TO_NEXT_NODE_TO_CONSIDER_SLOWING_DOWN){
		projectedPosition.x = positionOnCurrentLinkIncludingLane.x;
		projectedPosition.y = positionOnCurrentLinkIncludingLane.y;
	}
	CVector2D distanceToProjectedPosition = projectedPosition - pVehicle->GetPosition();
	float angleCurrentLink = General_GetATanOfXY(distanceToProjectedPosition.x, distanceToProjectedPosition.y);
	float angleForward = General_GetATanOfXY(forward.x, forward.y);
	if (pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_AVOID_CARS)
		angleCurrentLink = CarCtrl_FindAngleToWeaveThroughTraffic(pVehicle, nil, angleCurrentLink, angleForward);
	float steerAngle = CarCtrl_LimitRadianAngle(angleCurrentLink - angleForward);
	float maxAngle = CarCtrl_FindMaxSteerAngle(pVehicle);
	// Delegate the limit of the steering angle to the C implementation
	steerAngle = CarCtrl_LimitSteer(steerAngle, maxAngle);
	if (pVehicle->GetMoveSpeed().Magnitude() > MIN_SPEED_TO_START_LIMITING_STEER)
		// Delegate the limit of the steering angle to the C implementation
		steerAngle = CarCtrl_LimitSteer(steerAngle, MAX_ANGLE_TO_STEER_AT_HIGH_SPEED);
	float currentForwardSpeed = DotProduct(pVehicle->GetMoveSpeed(), pVehicle->GetForward()) * GAME_SPEED_TO_CARAI_SPEED;
	float speedStyleMultiplier;
	switch (pVehicle->AutoPilot.m_nDrivingStyle) {
	case DRIVINGSTYLE_STOP_FOR_CARS:
	case DRIVINGSTYLE_SLOW_DOWN_FOR_CARS:
	case DRIVINGSTYLE_STOP_FOR_CARS_IGNORE_LIGHTS:
		speedStyleMultiplier = CarCtrl_FindMaximumSpeedForThisCarInTraffic(pVehicle);
#ifdef FIX_BUGS
		if (AutoPilot_GetCruiseSpeed(&pVehicle->AutoPilot) != 0)
			speedStyleMultiplier /= AutoPilot_GetCruiseSpeed(&pVehicle->AutoPilot);
#else
		speedStyleMultiplier /= pVehicle->AutoPilot.m_nCruiseSpeed;
#endif
		break;
	default:
		speedStyleMultiplier = 1.0f;
		break;
	}
	switch (pVehicle->AutoPilot.m_nDrivingStyle) {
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
	CVector2D trajectory(pCurrentLink->GetX() + ((pVehicle->AutoPilot.m_nCurrentLane + pCurrentLink->OneWayLaneOffset()) * LANE_WIDTH) * currentPathLinkForward.y,
		pCurrentLink->GetY() - ((pVehicle->AutoPilot.m_nCurrentLane + pCurrentLink->OneWayLaneOffset()) * LANE_WIDTH) * currentPathLinkForward.x);
	trajectory -= pVehicle->GetPosition();
	float speedAngleMultiplier = CarCtrl_FindSpeedMultiplier(
		General_GetATanOfXY(trajectory.x, trajectory.y) - angleForward,
		MIN_ANGLE_FOR_SPEED_LIMITING, MAX_ANGLE_FOR_SPEED_LIMITING, MIN_LOWERING_SPEED_COEFFICIENT);
	float tmpWideMultiplier = CarCtrl_FindSpeedMultiplier(
		General_GetATanOfXY(currentPathLinkForward.x, currentPathLinkForward.y) -
		General_GetATanOfXY(nextPathLinkForwardX, nextPathLinkForwardY),
		MIN_ANGLE_FOR_SPEED_LIMITING_BETWEEN_NODES, MAX_ANGLE_FOR_SPEED_LIMITING, MIN_LOWERING_SPEED_COEFFICIENT);
	// Delegate the multiplier of the speed from the nodes to the C implementation
	float speedNodesMultiplier = CarCtrl_SpeedNodesMultiplier(scalarDistanceToNextNode, pVehicle->AutoPilot.m_nCruiseSpeed, tmpWideMultiplier, DISTANCE_TO_NEXT_NODE_TO_CONSIDER_SLOWING_DOWN);
	// Delegate the multiplier of the speed to the C implementation
	float speedMultiplier = CarCtrl_SpeedMultiplier(speedStyleMultiplier, speedAngleMultiplier, speedNodesMultiplier);
	float speed = pVehicle->AutoPilot.m_nCruiseSpeed * speedMultiplier;
	float speedDifference = speed - currentForwardSpeed;
	// Delegate the accelerator and the brake to the C implementation
	CarCtrl_PathAccelBrake(speed, speedDifference, currentForwardSpeed, pAccel, pBrake);
	*pSwerve = steerAngle;
	*pHandbrake = false;
}

void CarCtrl_SteerAICarWithPhysicsHeadingForTarget(CVehicle* pVehicle, CPhysical* pTarget, float targetX, float targetY, float* pSwerve, float* pAccel, float* pBrake, bool* pHandbrake)
{
	*pHandbrake = false;
	float angleToTarget = General_GetATanOfXY(targetX - pVehicle->GetPosition().x, targetY - pVehicle->GetPosition().y);
	// Delegate the angle of the normalised forward direction to the C implementation
	float angleForward = CarCtrl_ForwardAngle(pVehicle->GetForward().x, pVehicle->GetForward().y);
	if (pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_AVOID_CARS)
		angleToTarget = CarCtrl_FindAngleToWeaveThroughTraffic(pVehicle, pTarget, angleToTarget, angleForward);
	float steerAngle = CarCtrl_LimitRadianAngle(angleToTarget - angleForward);
	if (pVehicle->GetMoveSpeed().Magnitude() > MIN_SPEED_TO_APPLY_HANDBRAKE)
		if (ABS(steerAngle) > MIN_ANGLE_TO_APPLY_HANDBRAKE)
			*pHandbrake = true;
	float maxAngle = CarCtrl_FindMaxSteerAngle(pVehicle);
	// Delegate the limit of the steering angle to the C implementation
	steerAngle = CarCtrl_LimitSteer(steerAngle, maxAngle);
	float speedMultiplier = CarCtrl_FindSpeedMultiplier(General_GetATanOfXY(targetX - pVehicle->GetPosition().x, targetY - pVehicle->GetPosition().y) - angleForward,
		MIN_ANGLE_FOR_SPEED_LIMITING, MAX_ANGLE_FOR_SPEED_LIMITING, MIN_LOWERING_SPEED_COEFFICIENT);
	float speedTarget = pVehicle->AutoPilot.m_nCruiseSpeed * speedMultiplier;
	float currentSpeed = pVehicle->GetMoveSpeed().Magnitude() * GAME_SPEED_TO_CARAI_SPEED;
	float speedDiff = speedTarget - currentSpeed;
	// Delegate the accelerator and the brake to the C implementation
	CarCtrl_TargetAccelBrake(speedDiff, currentSpeed, pAccel, pBrake);
	*pSwerve = steerAngle;
}

void CarCtrl_SteerAICarWithPhysicsTryingToBlockTarget(CVehicle* pVehicle, float targetX, float targetY, float targetSpeedX, float targetSpeedY, float* pSwerve, float* pAccel, float* pBrake, bool* pHandbrake)
{
	CVector2D targetPos(targetX, targetY);
	CVector2D offset(targetSpeedX, targetSpeedY);
	float trajectoryLen = offset.Magnitude();
	if (trajectoryLen > MAX_SPEED_TO_ACCOUNT_IN_INTERCEPTING)
		offset *= MAX_SPEED_TO_ACCOUNT_IN_INTERCEPTING / trajectoryLen;
	targetPos += offset * GAME_SPEED_TO_CARAI_SPEED;
	pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	CarCtrl_SteerAICarWithPhysicsHeadingForTarget(pVehicle, nil, targetPos.x, targetPos.y, pSwerve, pAccel, pBrake, pHandbrake);
	if ((targetPos - pVehicle->GetPosition()).MagnitudeSqr() < SQR(DISTANCE_TO_SWITCH_FROM_BLOCK_TO_STOP))
		pVehicle->AutoPilot.m_nCarMission = (pVehicle->AutoPilot.m_nCarMission == MISSION_BLOCKCAR_CLOSE) ?
			MISSION_BLOCKCAR_HANDBRAKESTOP : MISSION_BLOCKPLAYER_HANDBRAKESTOP;
}

void CarCtrl_SteerAICarWithPhysicsTryingToBlockTarget_Stop(CVehicle* pVehicle, float targetX, float targetY, float targetSpeedX, float targetSpeedY, float* pSwerve, float* pAccel, float* pBrake, bool* pHandbrake)
{
	*pSwerve = 0.0f;
	*pAccel = 0.0f;
	*pBrake = 1.0f;
	*pHandbrake = true;
	float distanceToTargetSqr = (CVector2D(targetX, targetY) - pVehicle->GetPosition()).MagnitudeSqr();
	if (distanceToTargetSqr > SQR(DISTANCE_TO_SWITCH_FROM_STOP_TO_BLOCK)){
		pVehicle->AutoPilot.m_nCarMission = (pVehicle->AutoPilot.m_nCarMission == MISSION_BLOCKCAR_HANDBRAKESTOP) ?
			MISSION_BLOCKCAR_CLOSE : MISSION_BLOCKPLAYER_CLOSE;
		return;
	}
	if (pVehicle->AutoPilot.m_nCarMission == MISSION_BLOCKCAR_HANDBRAKESTOP){
		if (((CVector2D)pVehicle->GetMoveSpeed()).MagnitudeSqr() < SQR(0.01f) &&
		  CVector2D(targetSpeedX, targetSpeedY).MagnitudeSqr() < SQR(0.02f) &&
		  pVehicle->bIsLawEnforcer){
			CarAI_TellOccupantsToLeaveCar(pVehicle);
			pVehicle->AutoPilot.m_nCruiseSpeed = 0;
			pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
		}
	}else{
		if (FindPlayerVehicle() && FindPlayerVehicle()->GetMoveSpeed().Magnitude() < 0.05f)
#ifdef FIX_BUGS
			pVehicle->m_nTimeBlocked += Timer_GetTimeStepInMilliseconds();
#else
			pVehicle->m_nTimeBlocked += 1000.0f / 60.0f * (*Timer_GetTimeStep()); // very doubtful constant
#endif
		else
			pVehicle->m_nTimeBlocked = 0;
		if (FindPlayerVehicle() == nil || FindPlayerVehicle()->IsUpsideDown() ||
		  FindPlayerVehicle()->GetMoveSpeed().Magnitude() < 0.05f &&
		  pVehicle->m_nTimeBlocked > TIME_COPS_WAIT_TO_EXIT_AFTER_STOPPING){
			if (pVehicle->bIsLawEnforcer && distanceToTargetSqr < SQR(DISTANCE_TO_SWITCH_FROM_STOP_TO_BLOCK)){
				CarAI_TellOccupantsToLeaveCar(pVehicle);
				pVehicle->AutoPilot.m_nCruiseSpeed = 0;
				pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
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
	pVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
	pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
	pVehicle->AutoPilot.m_nAntiReverseTimer = (*Timer_GetTimeInMilliseconds());
	pVehicle->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds());
}

void CarCtrl_JoinCarWithRoadSystem(CVehicle* pVehicle)
{
	pVehicle->AutoPilot.m_nPrevRouteNode = pVehicle->AutoPilot.m_nCurrentRouteNode = pVehicle->AutoPilot.m_nNextRouteNode = 0;
	pVehicle->AutoPilot.m_nCurrentPathNodeInfo = pVehicle->AutoPilot.m_nPreviousPathNodeInfo = pVehicle->AutoPilot.m_nNextPathNodeInfo = 0;
	int nodeId = ThePaths.FindNodeClosestToCoorsFavourDirection(pVehicle->GetPosition(), 0, pVehicle->GetForward().x, pVehicle->GetForward().y);
	CPathNode* pNode = &ThePaths.m_pathNodes[nodeId];
	int prevNodeId = -1;
	float minDistance = 999999.9f;
	for (int i = 0; i < pNode->numLinks; i++){
		int candidateId = ThePaths.ConnectedNode(i + pNode->firstLink);
		CPathNode* pCandidateNode = &ThePaths.m_pathNodes[candidateId];
		float distance = (pCandidateNode->GetPosition() - pNode->GetPosition()).Magnitude2D();
		if (distance < minDistance){
			minDistance = distance;
			prevNodeId = candidateId;
		}
	}
	if (prevNodeId < 0)
		return;
	CVector2D forward = pVehicle->GetForward();
	CPathNode* pPrevNode = &ThePaths.m_pathNodes[prevNodeId];
	if (forward.x == 0.0f && forward.y == 0.0f)
		forward.x = 1.0f;
	if (DotProduct2D(pNode->GetPosition() - pPrevNode->GetPosition(), forward) < 0.0f){
		int tmp;
		tmp = prevNodeId;
		prevNodeId = nodeId;
		nodeId = tmp;
	}
	pVehicle->AutoPilot.m_nPrevRouteNode = 0;
	pVehicle->AutoPilot.m_nCurrentRouteNode = prevNodeId;
	pVehicle->AutoPilot.m_nNextRouteNode = nodeId;
	pVehicle->AutoPilot.m_nPathFindNodesCount = 0;
	CarCtrl_FindLinksToGoWithTheseNodes(pVehicle);
	pVehicle->AutoPilot.m_nNextLane = pVehicle->AutoPilot.m_nCurrentLane = 0;
}

bool CarCtrl_JoinCarWithRoadSystemGotoCoors(CVehicle* pVehicle, CVector vecTarget, bool isProperNow)
{
	pVehicle->AutoPilot.m_vecDestinationCoors = AutoPilot_FromVector(vecTarget);
	ThePaths.DoPathSearch(0, pVehicle->GetPosition(), -1, vecTarget, pVehicle->AutoPilot.m_aPathFindNodesInfo,
		&pVehicle->AutoPilot.m_nPathFindNodesCount, NUM_PATH_NODES_IN_AUTOPILOT, pVehicle, nil, 999999.9f, -1);
	ThePaths.RemoveBadStartNode(pVehicle->GetPosition(),
		pVehicle->AutoPilot.m_aPathFindNodesInfo, &pVehicle->AutoPilot.m_nPathFindNodesCount);
	if (pVehicle->AutoPilot.m_nPathFindNodesCount < 2){
		pVehicle->AutoPilot.m_nPrevRouteNode = pVehicle->AutoPilot.m_nCurrentRouteNode = pVehicle->AutoPilot.m_nNextRouteNode = 0;
		pVehicle->AutoPilot.m_nPathFindNodesCount = 0;
		return true;
	}
	pVehicle->AutoPilot.m_nPrevRouteNode = 0;
	pVehicle->AutoPilot.m_nCurrentRouteNode = pVehicle->AutoPilot.m_aPathFindNodesInfo[0] - ThePaths.m_pathNodes;
	AutoPilot_RemoveOnePathNode(&pVehicle->AutoPilot);
	pVehicle->AutoPilot.m_nNextRouteNode = pVehicle->AutoPilot.m_aPathFindNodesInfo[0] - ThePaths.m_pathNodes;
	AutoPilot_RemoveOnePathNode(&pVehicle->AutoPilot);
	CarCtrl_FindLinksToGoWithTheseNodes(pVehicle);
	pVehicle->AutoPilot.m_nNextLane = pVehicle->AutoPilot.m_nCurrentLane = 0;
	return false;
}

void CarCtrl_FindLinksToGoWithTheseNodes(CVehicle* pVehicle)
{
	if (pVehicle->m_nRouteSeed)
		General_SetRandomSeed(pVehicle->m_nRouteSeed);
	int nextLink;
	CPathNode* pCurNode = &ThePaths.m_pathNodes[pVehicle->AutoPilot.m_nCurrentRouteNode];
	for (nextLink = 0; nextLink < 12; nextLink++)
		if (ThePaths.ConnectedNode(nextLink + pCurNode->firstLink) == pVehicle->AutoPilot.m_nNextRouteNode)
			break;
	pVehicle->AutoPilot.m_nNextPathNodeInfo = ThePaths.m_carPathConnections[nextLink + pCurNode->firstLink];
	pVehicle->AutoPilot.m_nNextDirection = (pVehicle->AutoPilot.m_nCurrentRouteNode >= pVehicle->AutoPilot.m_nNextRouteNode) ? 1 : -1;
	int curLink;
	int curConnection;
	if (pCurNode->numLinks == 1) {
		curLink = 0;
		curConnection = ThePaths.m_carPathConnections[pCurNode->firstLink];
	}else{
		int closestLink = -1;
		float md = 999999.9f;

		for (curLink = 0; curLink < pCurNode->numLinks; curLink++) {
			int node = ThePaths.ConnectedNode(curLink + pCurNode->firstLink);
			CPathNode* pNode = &ThePaths.m_pathNodes[node];
			if (node == pVehicle->AutoPilot.m_nNextRouteNode)
				continue;
			CVector vCurPos = pCurNode->GetPosition();
			CVector vNextPos = pNode->GetPosition();
			float dist = Collision_DistToLine(&vCurPos, &vNextPos, &pVehicle->GetPosition());
			if (dist < md) {
				md = dist;
				closestLink = curLink;
			}
		}
		curConnection = ThePaths.m_carPathConnections[closestLink + pCurNode->firstLink];
	}
	pVehicle->AutoPilot.m_nCurrentPathNodeInfo = curConnection;
	pVehicle->AutoPilot.m_nCurrentDirection = (ThePaths.ConnectedNode(curLink + pCurNode->firstLink) >= pVehicle->AutoPilot.m_nCurrentRouteNode) ? 1 : -1;
}

void CarCtrl_GenerateEmergencyServicesCar(void)
{
	if (Wanted_GetWantedLevel(FindPlayerPed()->m_pWanted) > 3)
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
			CAccident* pNearestAccident = AccidentManager_FindNearestAccident(&gAccidentManager,Events_VectorFromNative(FindPlayerCoors()),&distance);
			if (pNearestAccident){
				if (CarCtrl_CountCarsOfType(MI_AMBULAN) < 2 && (*Timer_GetTimeInMilliseconds()) > CarCtrl_LastTimeAmbulanceCreated + 30000){
					Streaming_RequestModel(MI_AMBULAN, STREAMFLAGS_DEPENDENCY); // rouz edit (ChatGPT)
					Streaming_RequestModel(MI_MEDIC, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
					if (Streaming_HasModelLoaded(MI_AMBULAN) && Streaming_HasModelLoaded(MI_MEDIC)){ // rouz edit (ChatGPT)
						if (CarCtrl_GenerateOneEmergencyServicesCar(MI_AMBULAN, pNearestAccident->m_pVictim->GetPosition())){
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
			CFire* pNearestFire = FireManager_FindNearestFire(&gFireManager,Fire_VectorFromNative(FindPlayerCoors()), &distance);
			if (pNearestFire) {
				if (CarCtrl_CountCarsOfType(MI_FIRETRUCK) < 2 && (*Timer_GetTimeInMilliseconds()) > CarCtrl_LastTimeFireTruckCreated + 35000){
					Streaming_RequestModel(MI_FIRETRUCK, STREAMFLAGS_DEPENDENCY); // rouz edit (ChatGPT)
					Streaming_RequestModel(MI_FIREMAN, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
					if (Streaming_HasModelLoaded(MI_FIRETRUCK) && Streaming_HasModelLoaded(MI_FIREMAN)){ // rouz edit (ChatGPT)
						if (CarCtrl_GenerateOneEmergencyServicesCar(MI_FIRETRUCK, Fire_VectorToNative(pNearestFire->m_vecPos))){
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
	CVector pPlayerPos = FindPlayerCentreOfWorld(World_PlayerInFocus);
	bool created = false;
	int attempts = 0;
	CVector spawnPos;
	int curNode, nextNode;
	float posBetweenNodes;
	while (!created && attempts < 5){
		if (ThePaths.GenerateCarCreationCoors(pPlayerPos.x, pPlayerPos.y, 0.707f, 0.707f,
			REQUEST_ONSCREEN_DISTANCE, -1.0f, true, &spawnPos, &curNode, &nextNode, &posBetweenNodes, false)){
			int16 colliding[2];
			if (!ThePaths.GetNode(curNode)->bWaterPath) {
				World_FindObjectsKindaColliding(spawnPos, 10.0f, true, colliding, 2, nil, false, true, true, false, false);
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
	std::allocator<CAutomobile>().construct(pVehicle, mi, RANDOM_VEHICLE);
//- rouz edit (ChatGPT)
	pVehicle->AutoPilot.m_vecDestinationCoors = AutoPilot_FromVector(vecPos);
	pVehicle->SetPosition(spawnPos);
	pVehicle->AutoPilot.m_nCarMission = (CarCtrl_JoinCarWithRoadSystemGotoCoors(pVehicle, vecPos, false)) ? MISSION_GOTOCOORDS_STRAIGHT : MISSION_GOTOCOORDS;
	pVehicle->AutoPilot.m_fMaxTrafficSpeed = pVehicle->AutoPilot.m_nCruiseSpeed = 25;
	pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
	pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	CVector2D direction = vecPos - spawnPos;
	direction.Normalise();
	pVehicle->GetForward() = CVector(direction.x, direction.y, 0.0f);
	pVehicle->GetRight() = CVector(direction.y, -direction.x, 0.0f); // rouz edit (ChatGPT)
	pVehicle->GetUp() = CVector(0.0f, 0.0f, 1.0f); // rouz edit (ChatGPT)
	spawnPos.z = posBetweenNodes * ThePaths.m_pathNodes[curNode].GetZ() + (1.0f - posBetweenNodes) * ThePaths.m_pathNodes[nextNode].GetZ();
	float groundZ = INFINITE_Z;
	CColPoint colPoint;
	CEntity* pEntity;
	if (World_ProcessVerticalLine(spawnPos, 1000.0f, colPoint, pEntity, true, false, false, false, true, false, nil))
		groundZ = colPoint.point.z;
	if (World_ProcessVerticalLine(spawnPos, -1000.0f, colPoint, pEntity, true, false, false, false, true, false, nil)) {
		if (ABS(colPoint.point.z - spawnPos.z) < ABS(groundZ - spawnPos.z))
			groundZ = colPoint.point.z;
	}
	if (groundZ == INFINITE_Z) {
//+ rouz edit (ChatGPT)
		// Destroy and release the emergency automobile without invoking C++ delete.
		pVehicle->DestructEntity();
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPool_Delete(Pools_GetVehiclePool(), pVehicle);
		//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
		return false;
	}
	spawnPos.z = groundZ + pVehicle->GetDistanceFromCentreOfMassToBaseOfModel();
	pVehicle->SetPosition(spawnPos);
	pVehicle->SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
	pVehicle->SetStatus(STATUS_PHYSICS);
	switch (mi){
	case MI_FIRETRUCK:
		pVehicle->bIsFireTruckOnDuty = true;
		++CarCtrl_NumFiretrucksOnDuty;
		CarAI_AddFiretruckOccupants(pVehicle);
		break;
	case MI_AMBULAN:
		pVehicle->bIsAmbulanceOnDuty = true;
		++CarCtrl_NumAmbulancesOnDuty;
		CarAI_AddAmbulanceOccupants(pVehicle);
		break;
	}
	pVehicle->m_bSirenOrAlarm = true;
	World_Add(pVehicle);
	printf("CREATED EMERGENCY VEHICLE\n");
	return true;
}

void CarCtrl_UpdateCarCount(CVehicle* pVehicle, bool remove)
{
	if (remove){
		switch (pVehicle->VehicleCreatedBy){
		case RANDOM_VEHICLE:
			if (pVehicle->bIsLawEnforcer) {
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
		switch (pVehicle->VehicleCreatedBy){
		case RANDOM_VEHICLE:
			if (pVehicle->bIsLawEnforcer)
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
