//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (Claude): converted from Population.cpp to C
#include "common.h"
#include "ModelRegistry.h" // rouz edit (ChatGPT)

#include "Game.h"
#include "General.h"
#include "World.h"
#include "Population.h"
#include "CopPed.h"
#include "Wanted.h"
#include "FileMgr.h"
#include "Gangs.h"
#include "ModelIndices.h"
#include "Zones.h"
#include "CivilianPed.h"
#include "EmergencyPed.h"
#include "Replay.h"
#include "Camera.h"
#include "CutsceneMgr.h"
#include "CarCtrl.h"
#include "IniFile.h"
#include "VisibilityPlugins.h"
#include "PedPlacement.h"
#include "DummyObject.h"
#include "Script.h"
#include "Shadows.h"
#include "SurfaceTable.h"
#include "Weather.h"
#include "Darkel.h"
#include "Streaming.h"
#include "Clock.h"
#include "WaterLevel.h"
#include "Pools.h" // rouz edit (ChatGPT)
#include "Vehicle.h"
#include "Ped.h"
#include "PopulationLogic.h"
#include "WorldLogic.h"
#include "Object.h"
#include "ObjectLogic.h"
//+ rouz edit (Claude)
#include "PathFind.h"
#include "PlayerInfo.h"
#include "PlayerPed.h"
#include "Collision.h"
#include "Entity.h"
#include "EntityLogic.h"
#include "EntityLayout.h"
#include "Physical.h"
#include "Matrix.h"
#include "Timer.h"
#include "WeaponInfo.h"
#include "PedModelInfo.h"
#include "VehicleModelInfo.h"
#include "SimpleModelInfo.h"
#include "ModelIndexData.h"
#include <math.h>
#include <string.h>

#define MIN_CREATION_DIST		40.0f // not for start of the game (look at the GeneratePedsAtStartOfGame)
#define CREATION_RANGE			10.0f // added over the MIN_CREATION_DIST.
#define OFFSCREEN_CREATION_MULT	0.5f
#define PED_REMOVE_DIST			(MIN_CREATION_DIST + CREATION_RANGE + 1.0f)
#define PED_REMOVE_DIST_SPECIAL	(MIN_CREATION_DIST + CREATION_RANGE + 15.0f) // for peds with bCullExtraFarAway flag

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define OBJ(e) (&((CObjectStruct*)ENTCHK(e, ENTCHK_OBJ))->object) // rouz edit (Claude)
#define POS(e) (*(CVector*)&MAT(e)->px)
#define PEDMI(mi) ((PedModelInfoC*)ModelRegistry_Get(mi))
#define CLUMP(e) ((RpClump*)ENT(e)->m_rwObject)
#define COLMODEL(e) ((CColModel*)ModelRegistry_Collision(ModelRegistry_Get(ENT(e)->m_modelIndex)))

// Places an entity at a position, as SetPosition
static void
SetPos(void *e, const CVector *p)
{
	MAT(e)->px = p->x;
	MAT(e)->py = p->y;
	MAT(e)->pz = p->z;
}

// Distance between two points in the xy plane
static float
Dist2D(const CVector *a, const CVector *b)
{
	float dx = a->x - b->x, dy = a->y - b->y;
	return sqrtf(dx * dx + dy * dy);
}

// Whether the model of a vehicle is one of the taxis, as CVehicle::IsTaxi
static bool
IsTaxi(CVehicle *car)
{
	int mi = ENT(car)->m_modelIndex;
	return mi == MI_TAXI || mi == MI_CABBIE || mi == MI_ZEBRA || mi == MI_KAUFMAN;
}

// Whether a ped can be created at a position, it must be out of sight or far enough from the player
static bool
FarOrHidden(const CVector *coors, float radius)
{
	CVector playerPos = POS(FindPlayerPed());
	return !Camera_IsSphereVisible(coors, radius) || MIN_CREATION_DIST * Population_PedCreationDistMultiplier() <= Dist2D(coors, &playerPos);
}
//- rouz edit (Claude)




CEntity *gSunbatheObstacles[2];
CEntity *gCoupleObstacles[3];

//+ rouz edit (ChatGPT)
void PopulationCounts_InitialiseLog(bool starting)
{
    // Preserve the original platform-specific initialization messages
    if (starting)
        debug("Initialising CPopulation...\n");
    else
        debug("CPopulation ready\n");
}
//- rouz edit (ChatGPT)

void
Population_RemovePed(CPed *ent)
{
	World_Remove((CEntity*)ent);
//+ rouz edit (ChatGPT)
	// Destroy and release the ped without invoking C++ delete.
	Entity_DestructEntity((CEntity*)ent); // rouz edit (Claude)
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	CPool_Delete(Pools_GetPedPool(), ent);
	//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
}

// returns eCopType


//+ rouz edit (ChatGPT)
void PopulationCounts_UnknownPedType(void)
{
    // Retain the original platform-specific error reporting
    Error("Unknown ped type, UpdatePedCount, Population.cpp");
}
bool PopulationGroups_IsCivilianMale(int32_t model)
{
    // Read the original native pedestrian type after male classification
    return PEDMI(model)->m_pedType == PEDTYPE_CIVMALE; // rouz edit (Claude)
}
bool PopulationGroups_FemaleMatches(int32_t man, int32_t woman)
{
    // Preserve the original model lookup and field access order
    PedModelInfoC *womanInfo = PEDMI(woman); // rouz edit (Claude)
    if (womanInfo->m_pedType == PEDTYPE_CIVFEMALE) {
        // Compare animation and skater status only after both lookups
        PedModelInfoC *manInfo = PEDMI(man); // rouz edit (Claude)
        if (manInfo && womanInfo && manInfo->m_animGroup == womanInfo->m_animGroup) {
            // Keep the two original skater comparisons
            if (manInfo->m_pedStatType != PEDSTAT_SKATER && womanInfo->m_pedStatType != PEDSTAT_SKATER)
                return true;
            if (manInfo->m_pedStatType == PEDSTAT_SKATER && womanInfo->m_pedStatType == PEDSTAT_SKATER)
                return true;
        }
    }
    return false;
}
//- rouz edit (ChatGPT)



void
Population_DealWithZoneChange(eLevelName oldLevel, eLevelName newLevel, bool forceIndustrialZone)
{
}

//+ rouz edit (ChatGPT)
void PopulationHost_Manage(void)
{
    // Run the original population maintenance sequence
    Population_ManagePopulation();
    Population_RemovePedsIfThePoolGetsFull();
    Population_MoveCarsAndPedsOutOfAbandonedZones();
}
bool PopulationHost_PlayerVehicleSpeed(float *speed)
{
    // Read the original player vehicle and its two-dimensional speed
    CVehicle *vehicle = FindPlayerVehicle();
    if (!vehicle)
        return false;
    //+ rouz edit (Claude)
    float sx = PHYS(vehicle)->m_vecMoveSpeed.x, sy = PHYS(vehicle)->m_vecMoveSpeed.y;
    *speed = sqrtf(sx * sx + sy * sy);
    //- rouz edit (Claude)
    return true;
}
float PopulationHost_CameraGenerationMultiplier(void)
{
    // Read the live camera generation distance multiplier
    return Camera_GetGenerationDistMultiplier(); // rouz edit (Claude)
}
void PopulationHost_AddToPopulation(float minDist, float maxDist, float minOffscreen, float maxOffscreen)
{
    // Forward the original four spawn distances
    Population_AddToPopulation(minDist, maxDist, minOffscreen, maxOffscreen);
}
//- rouz edit (ChatGPT)

//+ rouz edit (Claude)
// Takes a new ped slot from the pool, the class constructor is run by the caller
static void *
NewPedSlot(void)
{
	// Access raw storage through the C store or pool API
	void *ped = CPool_New(Pools_GetPedPool());
	assert(ped);
	return ped;
}

// Puts a just constructed ped at its position with no rotation and adds it to the world
static void
PlaceNewPed(CPed *ped, const CVector *coors)
{
	SetPos(ped, coors);
	Placeable_SetOrientation(Entity_GetPlaceable((CEntity*)ped), 0.0f, 0.0f, 0.0f);
	World_Add((CEntity*)ped);
}
//- rouz edit (Claude)

CPed*
Population_AddPedP(int32 pedType, uint32 miOrCopType, const CVector *coors, int32 modifier) // rouz edit (Claude)
{
	switch (pedType) {
		case PEDTYPE_CIVMALE:
		case PEDTYPE_CIVFEMALE:
		{
//+ rouz edit (ChatGPT)
			// Allocate the civilian ped without invoking C++ new.
			CPed *ped = (CPed*)NewPedSlot(); // rouz edit (Claude)
			CivilianPed_ConstructInSlot(ped, pedType, miOrCopType); // rouz edit (Claude)
//- rouz edit (ChatGPT)
			PlaceNewPed(ped, coors); // rouz edit (Claude)
			if (Population_givePedsWeapons) { // rouz edit (ChatGPT)
				eWeaponType weapon;

				switch (General_GetRandomNumber() & 3) {
					case 0:
						weapon = WEAPONTYPE_COLT45;
						break;
					case 1:
						weapon = WEAPONTYPE_NIGHTSTICK;
						break;
					case 2:
						weapon = WEAPONTYPE_GOLFCLUB;
						break;
					case 3:
						weapon = WEAPONTYPE_TEC9;
						break;
					default:
						break;
				}
				if (weapon != WEAPONTYPE_UNARMED) {
					Ped_GiveDelayedWeapon(ped, weapon, 25001); // rouz edit (Claude)
					Ped_SetCurrentWeaponSlot(ped, WeaponInfo_GetWeaponInfo(weapon)->m_nWeaponSlot); // rouz edit (Claude)
				}
			}
			return ped;
		}
		case PEDTYPE_COP:
		{
//+ rouz edit (ChatGPT)
			// Allocate the cop ped without invoking C++ new.
			CPed *ped = (CPed*)NewPedSlot(); // rouz edit (Claude)
			CopPed_ConstructInSlot(ped, miOrCopType, modifier); // rouz edit (Claude)
//- rouz edit (ChatGPT)
			PlaceNewPed(ped, coors); // rouz edit (Claude)
			return ped;
		}
		case PEDTYPE_GANG1:
		case PEDTYPE_GANG2:
		case PEDTYPE_GANG3:
		case PEDTYPE_GANG4:
		case PEDTYPE_GANG5:
		case PEDTYPE_GANG6:
		case PEDTYPE_GANG7:
		case PEDTYPE_GANG8:
		case PEDTYPE_GANG9:
		{
//+ rouz edit (ChatGPT)
			// Allocate the gang ped without invoking C++ new.
			CPed *ped = (CPed*)NewPedSlot(); // rouz edit (Claude)
			CivilianPed_ConstructInSlot(ped, pedType, miOrCopType); // rouz edit (Claude)
//- rouz edit (ChatGPT)
			PlaceNewPed(ped, coors); // rouz edit (Claude)

			eWeaponType weapon;
			if (General_GetRandomNumberInRangeInt(0, 100) >= 50)
				weapon = (eWeaponType)Gangs_GetGangInfo(pedType - PEDTYPE_GANG1)->m_Weapon2;
			else
				weapon = (eWeaponType)Gangs_GetGangInfo(pedType - PEDTYPE_GANG1)->m_Weapon1;

			Ped_GiveDelayedWeapon(ped, weapon, 25001); // rouz edit (Claude)
			Ped_SetCurrentWeaponSlot(ped, WeaponInfo_GetWeaponInfo(weapon)->m_nWeaponSlot); // rouz edit (Claude)
			return ped;
		}
		case PEDTYPE_EMERGENCY:
		{
//+ rouz edit (ChatGPT)
			// Allocate the emergency ped without invoking C++ new.
			CPed *ped = (CPed*)NewPedSlot(); // rouz edit (Claude)
			EmergencyPed_ConstructInSlot(ped, PEDTYPE_EMERGENCY); // rouz edit (Claude)
//- rouz edit (ChatGPT)
			PlaceNewPed(ped, coors); // rouz edit (Claude)
			return ped;
		}
		case PEDTYPE_FIREMAN:
		{
//+ rouz edit (ChatGPT)
			// Allocate the fireman ped without invoking C++ new.
			CPed *ped = (CPed*)NewPedSlot(); // rouz edit (Claude)
			EmergencyPed_ConstructInSlot(ped, PEDTYPE_FIREMAN); // rouz edit (Claude)
//- rouz edit (ChatGPT)
			PlaceNewPed(ped, coors); // rouz edit (Claude)
			return ped;
		}
		case PEDTYPE_CRIMINAL:
		case PEDTYPE_PROSTITUTE:
		{
//+ rouz edit (ChatGPT)
			// Allocate the civilian ped without invoking C++ new.
			CPed *ped = (CPed*)NewPedSlot(); // rouz edit (Claude)
			CivilianPed_ConstructInSlot(ped, pedType, miOrCopType); // rouz edit (Claude)
//- rouz edit (ChatGPT)
			PlaceNewPed(ped, coors); // rouz edit (Claude)
			return ped;
		}
		default:
			Error("Unknown ped type, AddPed, Population.cpp");
			return nil;
	}
}

void
Population_AddToPopulation(float minDist, float maxDist, float minDistOffScreen, float maxDistOffScreen)
{
	uint32 pedTypeToAdd;
	int32 modelToAdd;
	int pedAmount;

	CZoneInfo zoneInfo;
	int32 man = -1, woman = -1;
	CPed *gangLeader = nil;
	bool addCop = false;
	bool isSecurityGuard = false;
	bool forceAddingCop = false;
	CPlayerInfo *playerInfo = &World_Players[World_PlayerInFocus];
	CVector playerCentreOfWorld = *PlayerInfo_FindPlayerCentreOfWorldP(World_PlayerInFocus); // rouz edit (Claude)
	Zones_GetZoneInfoForTimeOfDay(*(ZonesPosition*)&playerCentreOfWorld, &zoneInfo); // rouz edit (Claude)
	CWanted *wantedInfo = ((CPlayerPedData*)((CPedStruct*)playerInfo->m_pPed + 1))->m_pWanted; // rouz edit (Claude)

	if (Wanted_GetWantedLevel(wantedInfo) > 2) {
		if (!Game_IsInInterior() && (General_GetRandomNumber() % 32 == 0) && FindPlayerVehicle())
			forceAddingCop = true;

		uint32 maxCops = Game_IsInInterior() ? wantedInfo->m_MaxCops * 1.6f : wantedInfo->m_MaxCops;
		if ((Population_nNumCop < maxCops || forceAddingCop) && // rouz edit (ChatGPT)
			(!PED(playerInfo->m_pPed)->bInVehicle && // rouz edit (Claude)
				(CarCtrl_NumLawEnforcerCars >= wantedInfo->m_MaximumLawEnforcerVehicles
				|| CarCtrl_NumRandomCars >= playerInfo->m_nTrafficMultiplier * CarCtrl_CarDensityMultiplier
				|| CarCtrl_NumFiretrucksOnDuty + CarCtrl_NumAmbulancesOnDuty + CarCtrl_NumParkedCars
				+ CarCtrl_NumMissionCars + CarCtrl_NumLawEnforcerCars + CarCtrl_NumRandomCars >= PopulationLimits_MaxCars) || forceAddingCop)) { // rouz edit (ChatGPT)
			addCop = true;
			minDist = Population_PedCreationDistMultiplier() * MIN_CREATION_DIST; // rouz edit (ChatGPT)
			maxDist = Population_PedCreationDistMultiplier() * (MIN_CREATION_DIST + CREATION_RANGE); // rouz edit (ChatGPT)
		}
	}
	// Delegate the multiplier of the weather to the C implementation
	float missionAndWeatherMult = Population_RainMultiplier(Weather_Rain);

	// Taxi side mission
	if (TheScripts_IsPlayerOnAMission()) {
		CPed *player = (CPed*)FindPlayerPed(); // rouz edit (Claude)
		if (player && PED(player)->bInVehicle && PED(player)->m_pMyVehicle && IsTaxi(PED(player)->m_pMyVehicle)) // rouz edit (Claude)
			missionAndWeatherMult = 1.0f;
	}
	if (Darkel_FrenzyOnGoing())
		missionAndWeatherMult = 1.0f;
	int selectedMaxPeds = Game_IsInInterior() ? PopulationLimits_MaxInteriorPeds : PopulationLimits_MaxPeds; // rouz edit (ChatGPT)

	// Yeah, float
	// Delegate the maximum number of peds to the C implementation
	float maxPossiblePedsForArea = Population_MaxPedsForArea(zoneInfo.pedDensity + zoneInfo.carDensity, playerInfo->m_fRoadDensity, Population_pedDensityMultiplier, // rouz edit (ChatGPT)
		(Darkel_FrenzyOnGoing() ? 1.f : IniFile_PedNumberMultiplier), missionAndWeatherMult, selectedMaxPeds);

	if (Population_nTotalPeds - rouz.driver_ped_count < rouz.ped_mul * maxPossiblePedsForArea || addCop) { // rouz edit (ChatGPT)
		int decisionThreshold = General_GetRandomNumberInRangeInt(0, 1000);
		if (decisionThreshold < zoneInfo.copPedThreshold || addCop) {
			pedTypeToAdd = PEDTYPE_COP;
			modelToAdd = Population_ChoosePolicePedOccupation(); // rouz edit (ChatGPT)
		} else {
			int i = 0;
			for (i = 0; i < NUM_GANGS; i++) {
				if (decisionThreshold < zoneInfo.gangPedThreshold[i]) {
					break;
				}
			}

			if (i == NUM_GANGS) {
				if (General_GetRandomNumberInRangeFloat(0.0f, 1.0f) <= 0.95f) {
					modelToAdd = Population_ChooseCivilianOccupation(zoneInfo.pedGroup); // rouz edit (ChatGPT)

					if (modelToAdd == -1)
						return;
					pedTypeToAdd = PEDMI(modelToAdd)->m_pedType; // rouz edit (Claude)

				} else {
					Population_ChooseCivilianCoupleOccupations(zoneInfo.pedGroup, &man, &woman); // rouz edit (ChatGPT)
					if (man == -1 || woman == -1)
						return;
					pedTypeToAdd = PEDMI(woman)->m_pedType; // rouz edit (Claude)
				}
			} else {
				pedTypeToAdd = PEDTYPE_GANG1 + i;

				if (Population_IsSecurityGuard((ePedType)pedTypeToAdd)) { // rouz edit (ChatGPT)
					isSecurityGuard = true;
					modelToAdd = Population_ChooseGangOccupation(pedTypeToAdd - PEDTYPE_GANG1); // rouz edit (ChatGPT)

					if (modelToAdd == -1)
						return;
					pedTypeToAdd = PEDMI(modelToAdd)->m_pedType; // rouz edit (Claude)

				}
			}
		}
		if (!addCop && Population_allRandomPedsType > PEDTYPE_PLAYER1) // rouz edit (ChatGPT)
			pedTypeToAdd = Population_allRandomPedsType; // rouz edit (ChatGPT)

		if (pedTypeToAdd >= PEDTYPE_GANG1 && pedTypeToAdd <= PEDTYPE_GANG9 && !isSecurityGuard) {
			minDist += 30.0f;
			maxDist += 30.0f;
			pedAmount = Population_ComputeRandomisedGangSize(); // rouz edit (ChatGPT)
		} else
			pedAmount = 1;

		CVector generatedCoors;
		int node1, node2;
		float randomPos;
		bool foundCoors = PathFind_GeneratePedCreationCoors(playerCentreOfWorld.x, playerCentreOfWorld.y, minDist, maxDist, minDistOffScreen, maxDistOffScreen, // rouz edit (Claude)
			&generatedCoors, &node1, &node2, &randomPos, nil);

		if (!foundCoors)
			return;

		// Delegate the spawn rate of the link to the C implementation
		uint8 nodeSpawnRate = Population_NodeSpawnRate(PathFind_GetPathNodes()[node1].spawnRate, PathFind_GetPathNodes()[node2].spawnRate); // rouz edit (Claude)
		int randomRate = General_GetRandomNumber() & 0xF;
		if (randomRate > nodeSpawnRate)
			return;

		PathFind_TakeWidthIntoAccountForCoorsIdx(node1, node2, General_GetRandomNumber(), &generatedCoors.x, &generatedCoors.y); // rouz edit (Claude)
		if (Game_currArea == AREA_MALL && (pedTypeToAdd == PEDTYPE_CIVMALE || pedTypeToAdd == PEDTYPE_CIVFEMALE || pedTypeToAdd == PEDTYPE_CRIMINAL) &&
			General_GetRandomNumberInRangeFloat(0.f, 1.f) > 0.5f) {

			Population_PlaceMallPedsAsStationaryGroupP(&generatedCoors, zoneInfo.pedGroup); // rouz edit (Claude)
			return;
		}

		if (pedTypeToAdd >= PEDTYPE_GANG1 && pedTypeToAdd <= PEDTYPE_GANG9 && !isSecurityGuard) {
			Population_PlaceGangMembersP((ePedType)pedTypeToAdd, pedAmount, &generatedCoors); // rouz edit (Claude)
			return;
		}

		if (man > -1 && woman > -1) {
			Population_PlaceCouple(PEDTYPE_CIVMALE, man, PEDTYPE_CIVFEMALE, woman, generatedCoors);
			return;
		}

		for (int i = 0; i < pedAmount; ++i) {

			if (pedTypeToAdd == PEDTYPE_COP) {
				// Unused code, ChoosePolicePedOccupation returns COP_STREET. Spawning FBI/SWAT/Army done in somewhere else.
				if (modelToAdd == COP_STREET) {
					if (!Streaming_HasModelLoaded(MI_COP)) // rouz edit (ChatGPT)
						return;

				} else if (modelToAdd == COP_FBI) {
					if (!Streaming_HasModelLoaded(MI_COP) || !Streaming_HasModelLoaded(WeaponInfo_GetWeaponInfo(WEAPONTYPE_MP5)->m_nModelId)) // rouz edit (ChatGPT)
						return;

				} else if (modelToAdd == COP_SWAT) {
					if (!Streaming_HasModelLoaded(MI_SWAT) || !Streaming_HasModelLoaded(WeaponInfo_GetWeaponInfo(WEAPONTYPE_UZI)->m_nModelId)) // rouz edit (ChatGPT)
						return;

				} else if (modelToAdd == COP_ARMY) {
					if (!Streaming_HasModelLoaded(MI_ARMY) || // rouz edit (ChatGPT)
						!Streaming_HasModelLoaded(WeaponInfo_GetWeaponInfo(WEAPONTYPE_MP5)->m_nModelId) || !Streaming_HasModelLoaded(WeaponInfo_GetWeaponInfo(WEAPONTYPE_GRENADE)->m_nModelId)) // rouz edit (ChatGPT)
						return;
				}
			} else if (!Streaming_HasModelLoaded(modelToAdd)) { // rouz edit (ChatGPT)
				return;
			}
			generatedCoors.z += 0.7f;

			// What? How can this not be met?
			if (i < pedAmount) {
				// rand()
				// III leftover, unused
				if (gangLeader) {
					// Align gang members in formation. (btw i can't be 0 in here)
					float offsetMin = i * 0.75f;
					float offsetMax = (i + 1.0f) * 0.75f - offsetMin;
					float xOffset = General_GetRandomNumberInRangeFloat(offsetMin, offsetMin + offsetMax);
					float yOffset = General_GetRandomNumberInRangeFloat(offsetMin, offsetMin + offsetMax);
					if (General_GetRandomNumber() & 1)
						xOffset = -xOffset;
					if (General_GetRandomNumber() & 1)
						yOffset = -yOffset;
					generatedCoors.x = xOffset + POS(gangLeader).x; // rouz edit (Claude)
					generatedCoors.y = yOffset + POS(gangLeader).y; // rouz edit (Claude)
				}
			}
			if (!PedPlacement_CIsClear(generatedCoors.x, generatedCoors.y, generatedCoors.z, -1.0f, -1, nil)) // rouz edit (ChatGPT)
				break;

			// Why no love for last gang member?!
			if (i + 1 < pedAmount) {
				bool foundGround;
				float groundZ = World_FindGroundZFor3DCoord(generatedCoors.x, generatedCoors.y, 2.0f + generatedCoors.z, &foundGround) + 0.7f;
				if (!foundGround)
					return;

				// Delegate the raising to the ground to the C implementation
				generatedCoors.z = Population_RaisedToGround(generatedCoors.z, groundZ);
			}
			bool surfaceAndDistIsOk = true;
			if (Camera_IsSphereVisible(&generatedCoors, 2.0f)) { // rouz edit (Claude)
				if (Population_PedCreationDistMultiplier() * MIN_CREATION_DIST > Dist2D(&generatedCoors, &playerCentreOfWorld)) // rouz edit (Claude)
					surfaceAndDistIsOk = false;
			}

			// Place skaters if only they're on tarmac.
			if (PEDMI(modelToAdd)->m_pedStatType == PEDSTAT_SKATER) { // rouz edit (Claude)
				surfaceAndDistIsOk = Population_IsSkateableP(&generatedCoors); // rouz edit (Claude): the same test as below
			}
			if (!surfaceAndDistIsOk)
				break;
			CPed *newPed = Population_AddPedP(pedTypeToAdd, modelToAdd, &generatedCoors, 0); // rouz edit (Claude)
			if (forceAddingCop && PED(newPed)->m_nPedType == PEDTYPE_COP) // rouz edit (Claude)
				CopPed_SetThrowsSpikeTrap((CCopPed*)newPed, true); // rouz edit (Claude)

			bool gonnaSunbathe = false;
			if (Population_IsSunbather(modelToAdd)) { // rouz edit (ChatGPT)
				CEntity* foundEnt = nil;
				CColPoint foundCol;
				//+ rouz edit (Claude)
				CVector above = generatedCoors;
				above.z += 2.f;
				World_ProcessVerticalLineP(&above, generatedCoors.z - 2.0f, &foundCol, &foundEnt, true, false, false, false, false, false, nil);
				//- rouz edit (Claude)
				if (foundEnt) {
					if ((foundCol.surfaceB == SURFACE_CONCRETE_BEACH || foundCol.surfaceB == SURFACE_SAND)
						&& Clock_GetHours() >= 10 && Clock_GetHours() <= 18 && 0.0f == Weather_Rain) {
						gonnaSunbathe = true;
						if (PedPlacement_CIsClear(generatedCoors.x, generatedCoors.y, generatedCoors.z, 3.0f, ARRAY_SIZE(gSunbatheObstacles), gSunbatheObstacles)) { // rouz edit (ChatGPT)
							for (int j = 0; j < ARRAY_SIZE(gSunbatheObstacles); j++) {
								if (gSunbatheObstacles[j] && gSunbatheObstacles[j] != (CEntity*)newPed) // rouz edit (Claude)
									gonnaSunbathe = false;
							}
						}
					}
				}
			}
			if (gonnaSunbathe) {
				float heading = General_GetRandomNumberInRangeFloat(0.f, 1.f) * TWOPI;
				PED(newPed)->m_fRotationDest = heading; // rouz edit (Claude)
				PED(newPed)->m_fRotationCur = heading; // rouz edit (Claude)
				// unused
				// v61 = CGeneral::GetRandomTrueFalse();
				Ped_SetWaitState((CEntity*)newPed, WAITSTATE_SUN_BATHE_IDLE, nil); // rouz edit (Claude)
				CVector toyPos = POS(newPed); // rouz edit (Claude)
				float waterLevel;
				if (WaterLevel_GetGroundLevelP(&toyPos, &waterLevel, nil, 30.0f)) { // rouz edit (Claude)
					toyPos.z = 0.04f + waterLevel;
					CEntity *toy = WaterLevel_CreateBeachToyP(&toyPos, BEACHTOY_ANY_TOWEL); // rouz edit (Claude)
					if (toy)
						Placeable_SetHeading(Entity_GetPlaceable(toy), heading); // rouz edit (Claude)

					if (!(General_GetRandomNumber() & 3)) {
						//+ rouz edit (Claude)
						// The lotion goes at a random spot around the towel
						CVector lotionPos = toyPos;
						lotionPos.x += General_GetRandomNumberInRangeFloat(-2.f, 2.f);
						lotionPos.y += General_GetRandomNumberInRangeFloat(-2.f, 2.f);
						WaterLevel_CreateBeachToyP(&lotionPos, BEACHTOY_LOTION);
						//- rouz edit (Claude)
					}
				}
			} else {
				Ped_SetWanderPath(newPed, General_GetRandomNumberInRangeInt(0, 8)); // rouz edit (Claude)
			}

			if (i != 0) {
				// Gang member
				Ped_SetLeader(newPed, (CEntity*)gangLeader); // rouz edit (Claude)

				Ped_SetPedState((CEntity*)newPed, PED_UNKNOWN); // rouz edit (Claude)
				Ped_SetPedState((CEntity*)gangLeader, PED_UNKNOWN); // rouz edit (Claude)

			} else {
				gangLeader = newPed;
			}
			VisibilityPlugins_SetClumpAlpha(CLUMP(newPed), 0); // rouz edit (Claude)
			/*
			// Pointless, this is already a for loop
			if (i + 1 > pedAmount)
				break;
			if (pedAmount <= 1)
				break; */
		}
	}
}

CPed*
Population_AddPedInCar(CVehicle* car, bool isDriver)
{
	const int defaultModel = MI_MALE01;
	int miamiViceIndex = 0;
	bool imSureThatModelIsLoaded = true;
	CVector coors;
	PlayerInfo_GetPlayerCoors(&coors); // rouz edit (Claude)
	CZoneInfo zoneInfo;
	int pedType;

	// May be eCopType, model index or non-sense(for medic), AddPed knows that by looking to ped type.
	int preferredModel;

	Zones_GetZoneInfoForTimeOfDay(*(ZonesPosition*)&coors, &zoneInfo); // rouz edit (Claude)
	switch (ENT(car)->m_modelIndex) { // rouz edit (Claude)
		case MI_FIRETRUCK:
			preferredModel = 0;
			pedType = PEDTYPE_FIREMAN;
			break;
		case MI_AMBULAN:
			preferredModel = 0;
			pedType = PEDTYPE_EMERGENCY;
			break;
		case MI_POLICE:
		case MI_PREDATOR:
			preferredModel = COP_STREET;
			pedType = PEDTYPE_COP;
			break;
		case MI_ENFORCER:
			preferredModel = COP_SWAT;
			pedType = PEDTYPE_COP;
			break;
		case MI_RHINO:
		case MI_BARRACKS:
			preferredModel = COP_ARMY;
			pedType = PEDTYPE_COP;
			break;
		case MI_FBIRANCH:
			preferredModel = COP_FBI;
			pedType = PEDTYPE_COP;
			break;
		default:
			if (IsTaxi(car)) { // rouz edit (Claude)
				if (isDriver) {
					pedType = PEDTYPE_CIVMALE;
					preferredModel = MI_TAXI_D;
					break;
				}
				// fall through if not
			} else if (ENT(car)->m_modelIndex == MI_VICECHEE) { // rouz edit (Claude)
				if (VEH(car)->bIsLawEnforcer) { // rouz edit (Claude)
					preferredModel = COP_MIAMIVICE;
					pedType = PEDTYPE_COP;
					miamiViceIndex = (isDriver ? 2 * CarCtrl_MiamiViceCycle : 2 * CarCtrl_MiamiViceCycle + 1);
					break;
				}
				// fall through if not
			}

			int gangOfPed = 0;
			imSureThatModelIsLoaded = false;

			while (gangOfPed < NUM_GANGS && Gangs_GetGangInfo(gangOfPed)->m_nVehicleMI != ENT(car)->m_modelIndex) // rouz edit (Claude)
				gangOfPed++;

			if (gangOfPed < NUM_GANGS) {
				pedType = gangOfPed + PEDTYPE_GANG1;
				preferredModel = Population_ChooseGangOccupation(gangOfPed); // rouz edit (ChatGPT)
			} else if (gangOfPed == NUM_GANGS) {
			    VehicleModelInfoC *carModel = (VehicleModelInfoC*)ModelRegistry_Get(ENT(car)->m_modelIndex); // rouz edit (Claude)
				preferredModel = Population_ChooseCivilianOccupation(zoneInfo.pedGroup); // rouz edit (ChatGPT)
				int i = 15;
				for(; i >= 0; i--) {
					if (ModelInfo_GetRwObject(ModelRegistry_Get(preferredModel))) { // rouz edit (Claude)
						if (!Vehicle_IsPassengerModel(car, preferredModel) && !Vehicle_IsDriverModel(car, preferredModel)) { // rouz edit (Claude)
							if (PEDMI(preferredModel)->m_carsCanDrive & (1 << carModel->m_vehicleClass)) // rouz edit (Claude)
								break;
						}
					}

					preferredModel = Population_ChooseNextCivilianOccupation(zoneInfo.pedGroup); // rouz edit (ChatGPT)
				}
				if (i == -1)
					preferredModel = defaultModel;

				pedType = PEDMI(preferredModel)->m_pedType; // rouz edit (Claude)
			}
			break;
	}
	if (!imSureThatModelIsLoaded && !ModelInfo_GetRwObject(ModelRegistry_Get(preferredModel))) { // rouz edit (Claude)
		preferredModel = defaultModel;
		pedType = PEDMI(defaultModel)->m_pedType; // rouz edit (Claude)
	}

	CPed *newPed = Population_AddPedP(pedType, preferredModel, &POS(car), miamiViceIndex); // rouz edit (Claude)
	ENT(newPed)->bUsesCollision = false; // rouz edit (Claude)

	//+ rouz edit (Claude)
	// Hide the model of the weapon in the ped's hand
	int32 weaponType = PED(newPed)->m_weapons[PED(newPed)->m_currentWeapon].m_eWeaponType;
	if (weaponType != WEAPONTYPE_UNARMED) {
		Ped_RemoveWeaponModel(newPed, WeaponInfo_GetWeaponInfo(weaponType)->m_nModelId);
	}
	//- rouz edit (Claude)

	Ped_AddInCarAnims(newPed, car, isDriver); // rouz edit (Claude)
	return newPed;
}

void
Population_MoveCarsAndPedsOutOfAbandonedZones(void)
{
}

void
Population_ConvertAllObjectsToDummyObjects(void)
{
	// The C implementation picks the objects, the conversion stays here
	void *selected[NUMOBJECTS * 2];
	int numSelected = Object_SelectDeletable(Pools_GetObjectPool(), selected, ARRAY_SIZE(selected));
	for(int s = 0; s < numSelected; s++)
		Population_ConvertToDummyObject((CObject*)selected[s]);
}

void
Population_ConvertToRealObject(CDummyObject *dummy)
{
	if (!Population_TestSafeForRealObject(dummy))
		return;

//+ rouz edit (ChatGPT)
	// Allocate the real object without invoking C++ new.
	CObjectPool *objectPool = Pools_GetObjectPool();
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	CObject *obj = ((CObject*)CPool_New(objectPool));
	//- rouz edit (ChatGPT)
#ifdef FIX_BUGS
	if (!obj) {
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		for (int32 i = 0; i < CPool_GetSize(objectPool); i++) {
			// Access raw storage through the C store or pool API
			CObject *existing = ((CObject*)CPool_GetSlot(objectPool, i));
		//- rouz edit (ChatGPT)
			if (existing && OBJ(existing)->ObjectCreatedBy == TEMP_OBJECT) { // rouz edit (Claude)
				//+ rouz edit (ChatGPT)
				// Access raw storage through the C store or pool API
				int32 handle = CPool_GetIndex(objectPool, existing);
				//- rouz edit (ChatGPT)
				World_Remove((CEntity*)existing); // rouz edit (Claude)
				Entity_DestructEntity((CEntity*)existing); // rouz edit (Claude)
				//+ rouz edit (ChatGPT)
				// Access raw storage through the C store or pool API
				CPool_Delete(objectPool, existing);
				obj = ((CObject*)CPool_NewAt(objectPool, handle));
				//- rouz edit (ChatGPT)
				break;
			}
		}
	}
	if (obj)
#endif
		Object_ConstructFromDummyInSlot(obj, (CEntity*)dummy); // rouz edit (Claude)
//- rouz edit (ChatGPT)
	if (!obj)
		return;

	World_Remove((CEntity*)dummy); // rouz edit (Claude)
//+ rouz edit (ChatGPT)
	// Destroy and release the dummy without invoking C++ delete.
	Entity_DestructEntity((CEntity*)dummy); // rouz edit (Claude)
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	CPool_Delete(Pools_GetDummyPool(), dummy);
	//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
	World_Add((CEntity*)obj); // rouz edit (Claude)

	int16 mi = ENT(obj)->m_modelIndex; // rouz edit (Claude)
	if (IsGlass(mi) && !SimpleModelInfo_GetData(ModelRegistry_Get(mi))->m_isArtistGlass) { // rouz edit (Claude)
		ENT(obj)->bIsVisible = false; // rouz edit (Claude)
	} else if (mi == MI_BUOY) { // rouz edit (Claude)
		//+ rouz edit (Claude)
		// The buoy floats on the water, so it is a moving physical entity
		ENT(obj)->bIsStatic = false;
		PHYS(obj)->m_vecMoveSpeed.x = 0.0f;
		PHYS(obj)->m_vecMoveSpeed.y = 0.0f;
		PHYS(obj)->m_vecMoveSpeed.z = -0.001f;
		ENT(obj)->bTouchingWater = true;
		Physical_AddToMovingListImpl((CEntity*)obj);
		//- rouz edit (Claude)
	}
}

void
Population_ConvertToDummyObject(CObject *obj)
{
//+ rouz edit (ChatGPT)
	// Allocate the dummy object without invoking C++ new.
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	CDummyObject *dummy = (CDummyObject*)CPool_New(Pools_GetDummyPool()); // rouz edit (Claude)
	//- rouz edit (ChatGPT)
	assert(dummy);
	DummyObject_ConstructFromObjectInSlot(dummy, (CEntity*)obj); // rouz edit (Claude)
//- rouz edit (ChatGPT)

	Matrix_Assign(MAT(dummy), (const CMatrix*)&OBJ(obj)->m_objectMatrix); // rouz edit (Claude)
	Matrix_UpdateRW(MAT(dummy)); // rouz edit (Claude)
	Entity_UpdateRwFrame((CEntity*)dummy); // rouz edit (Claude)

	int16 mi = ENT(obj)->m_modelIndex; // rouz edit (Claude)
	if (IsGlass(mi) && !SimpleModelInfo_GetData(ModelRegistry_Get(mi))->m_isArtistGlass) // rouz edit (Claude)
		ENT(dummy)->bIsVisible = false; // rouz edit (Claude)

	World_Remove((CEntity*)obj); // rouz edit (Claude)
//+ rouz edit (ChatGPT)
	// Destroy and release the real object without invoking C++ delete.
	Entity_DestructEntity((CEntity*)obj); // rouz edit (Claude)
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	CPool_Delete(Pools_GetObjectPool(), obj);
	//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
	World_Add((CEntity*)dummy); // rouz edit (Claude)
}

bool
Population_TestRoomForDummyObject(CObject *obj)
{
	int16 collidingObjs;
	CMatrix *objMat = (CMatrix*)&OBJ(obj)->m_objectMatrix; // rouz edit (Claude)
	World_FindObjectsKindaCollidingP((const CVector*)&objMat->px, Entity_GetBoundRadius(ENT(obj)), // rouz edit (Claude)
		false, &collidingObjs, 2, nil, false, true, true, false, false);

	return collidingObjs == 0;
}

//+ rouz edit (Claude)
// Whether a vehicle in a sector list collides with the dummy
static bool
DummyHitsVehicleInList(CDummyObject *dummy, CColModel *dummyCol, CPtrNode *ptrNode, const float colCentre[3], float colRadius, CColPoint *colPoints)
{
	for (; ptrNode; ptrNode = ptrNode->next) {
		CVehicle *veh = (CVehicle*)ptrNode->item;
		if (ENT(veh)->m_scanCode != World_GetCurrentScanCode()) {
			if (Entity_GetIsTouching(Entity_GetPlaceable((CEntity*)veh), ENT(veh), colCentre[0], colCentre[1], colCentre[2], colRadius)) {
				ENT(veh)->m_scanCode = World_GetCurrentScanCode();
				if (Collision_ProcessColModelsP(MAT(dummy), dummyCol, MAT(veh), COLMODEL(veh), colPoints) > 0)
					return true;
			}
		}
	}
	return false;
}
//- rouz edit (Claude)

bool
Population_TestSafeForRealObject(CDummyObject *dummy)
{
	CColModel *dummyCol = COLMODEL(dummy); // rouz edit (Claude)

	float radius = dummyCol->boundingSphere.radius;
	// Delegate the range of sectors the dummy touches to the C implementation
	int32_t minX, minY, maxX, maxY;
	World_SectorRange(POS(dummy).x - radius, POS(dummy).y - radius, POS(dummy).x + radius, POS(dummy).y + radius, &minX, &minY, &maxX, &maxY); // rouz edit (Claude)

	float colRadius = Entity_GetBoundRadius(ENT(dummy)); // rouz edit (Claude)
	float colCentre[3]; // rouz edit (Claude)
	Entity_GetBoundCentre(Entity_GetPlaceable((CEntity*)dummy), ENT(dummy), colCentre); // rouz edit (Claude)

	static CColPoint aTempColPoints[MAX_COLLISION_POINTS];

	for (int curY = minY; curY <= maxY; curY++) {
		for (int curX = minX; curX <= maxX; curX++) {
			CSector *sector = World_GetSector(curX, curY);

			//+ rouz edit (Claude)
			if (DummyHitsVehicleInList(dummy, dummyCol, sector->m_lists[ENTITYLIST_VEHICLES].first, colCentre, colRadius, aTempColPoints))
				return false;
			if (DummyHitsVehicleInList(dummy, dummyCol, sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP].first, colCentre, colRadius, aTempColPoints))
				return false;
			//- rouz edit (Claude)
		}
	}
	return true;
}

static int
PedClumpAlpha(void *ped)
{
	// Alpha of the ped clump
	return VisibilityPlugins_GetClumpAlpha(CLUMP(ped)); // rouz edit (Claude)
}

void
Population_ManagePopulation(void)
{
	if (FindPlayerPed()==NULL)	// rouz edit
		return;

	int frameMod32 = (*Timer_GetFrameCounter()) & 31;
	CVector playerPos = *PlayerInfo_FindPlayerCentreOfWorldP(World_PlayerInFocus); // rouz edit (Claude)

	// Why this code is here?! Delete temporary objects when they got too far, and convert others to "dummy" objects. (like lamp posts)
	// The C implementation decides what happens to the objects of this frame slice, the effects stay here
	void *selectedObjects[NUMOBJECTS * 2];
	int objectActions[NUMOBJECTS * 2];
	int numObjects = Population_SelectObjectActions(Pools_GetObjectPool(), frameMod32, playerPos.x, playerPos.y, playerPos.z,
		(*Timer_GetTimeInMilliseconds()), (const VectorMath3*)Camera_GetFrustumNormals(), (const float (*)[4])Camera_GetCameraMatrixF(), // rouz edit (Claude)
		selectedObjects, objectActions, ARRAY_SIZE(selectedObjects));
	for (int s = 0; s < numObjects; s++) {
		CObject *obj = (CObject*)selectedObjects[s];
		if (objectActions[s] == 1) {
			World_Remove((CEntity*)obj); // rouz edit (Claude)
			// Destroy and release the temporary object without invoking C++ delete.
			Entity_DestructEntity((CEntity*)obj); // rouz edit (Claude)
			// Access raw storage through the C store or pool API
			CPool_Delete(Pools_GetObjectPool(), obj);
		} else if (Population_TestRoomForDummyObject(obj)) {
			Population_ConvertToDummyObject(obj);
		}
	}

	// Convert them back to real objects. Dummy objects don't have collisions, so they need to be converted.
	// The C implementation picks the dummies, the conversion stays here
	void *selectedDummies[NUMDUMMIES * 2];
	int numDummies = Population_SelectDummiesToConvert(Pools_GetDummyPool(), frameMod32, playerPos.x, playerPos.y, playerPos.z, Game_currArea, selectedDummies, ARRAY_SIZE(selectedDummies));
	for (int s = 0; s < numDummies; s++)
		Population_ConvertToRealObject((CDummyObject*)selectedDummies[s]);

	// The C implementation decides what happens to each ped, the effects stay here
	PopulationPedParams pedParams;
	pedParams.px = playerPos.x;
	pedParams.py = playerPos.y;
	pedParams.pz = playerPos.z;
	pedParams.timeMs = (*Timer_GetTimeInMilliseconds());
	pedParams.frenzyOnGoing = Darkel_FrenzyOnGoing();
	pedParams.removeDistSpecial = Population_PedCreationDistMultiplier() * (PED_REMOVE_DIST_SPECIAL * Camera_GetGenerationDistMultiplier()); // rouz edit (Claude)
	pedParams.removeDist = Population_PedCreationDistMultiplier() * PED_REMOVE_DIST * Camera_GetGenerationDistMultiplier(); // rouz edit (Claude)
	pedParams.offscreenDist = Population_PedCreationDistMultiplier() * (MIN_CREATION_DIST + CREATION_RANGE) * OFFSCREEN_CREATION_MULT;
	//+ rouz edit (Claude)
	int16 camMode = Camera_GetActiveCamMode();
	pedParams.offscreenDespawnAllowed = camMode != CAMERA_MODE_SNIPER
		&& camMode != CAMERA_MODE_SNIPER_RUNABOUT
		&& camMode != CAMERA_MODE_CAMERA
		&& !Camera_GetActiveCamLookingLRB();
	pedParams.normals = (const VectorMath3*)Camera_GetFrustumNormals();
	pedParams.cameraMatrix = (const float (*)[4])Camera_GetCameraMatrixF();
	//- rouz edit (Claude)
	pedParams.getClumpAlpha = PedClumpAlpha;
	void *selectedPeds[NUMPEDS * 2];
	int pedActions[NUMPEDS * 2];
	int numPeds = Population_SelectPedActions(Pools_GetPedPool(), &pedParams, selectedPeds, pedActions, ARRAY_SIZE(selectedPeds));
	for (int s = 0; s < numPeds; s++) {
		CPed *ped = (CPed*)selectedPeds[s];
		if (pedActions[s] == 1) {
			Population_RemovePed(ped);
			continue;
		}

		if (PED(ped)->m_nPedState == PED_DEAD && !PED(ped)->bFadeOut) { // rouz edit (Claude)
			CVector pedPos = POS(ped); // rouz edit (Claude)

			float randAngle = (uint8) General_GetRandomNumber() * (3.14f / 128.0f); // Not PI, 3.14
			// Delegate the axes of the outline shadow to the C implementation
			float outlineAxes[4];
			Population_OutlineAxes(randAngle, outlineAxes);
			switch (General_GetRandomNumber() % 3) {
				case 0:
					Shadows_AddPermanentShadow(SHADOWTYPE_DARK, gpOutline1Tex, &pedPos, // rouz edit (Claude)
						outlineAxes[0], outlineAxes[1], outlineAxes[2], outlineAxes[3],
						255, 255, 255, 255, 4.0f, 40000, 1.0f);
					break;
				case 1:
					Shadows_AddPermanentShadow(SHADOWTYPE_DARK, gpOutline2Tex, &pedPos, // rouz edit (Claude)
						outlineAxes[0], outlineAxes[1], outlineAxes[2], outlineAxes[3],
						255, 255, 255, 255, 4.0f, 40000, 1.0f);
					break;
				case 2:
					Shadows_AddPermanentShadow(SHADOWTYPE_DARK, gpOutline3Tex, &pedPos, // rouz edit (Claude)
						outlineAxes[0], outlineAxes[1], outlineAxes[2], outlineAxes[3],
						255, 255, 255, 255, 4.0f, 40000, 1.0f);
					break;
				default:
					break;
			}
		}
		if (Entity_IsOnScreen((CEntity*)ped)) // rouz edit (Claude)
			PED(ped)->bFadeOut = true; // rouz edit (Claude)
		else
			Population_RemovePed(ped);
	}
}

CPed*
Population_AddDeadPedInFrontOfCarP(const CVector *pos, CVehicle* pCulprit) // rouz edit (Claude)
{
	//+ rouz edit (Claude)
	CVector playerPos = POS(FindPlayerPed());
	if (Camera_IsSphereVisible(pos, 2.0f) && MIN_CREATION_DIST * Population_PedCreationDistMultiplier() > Dist2D(pos, &playerPos)) { // rouz edit (ChatGPT)
	//- rouz edit (Claude)
			return nil;
	}

	bool found;
	float z = World_FindGroundZFor3DCoord(pos->x, pos->y, pos->z, &found) + 1.0f; // rouz edit (Claude)
	if (!found)
		return nil;
	// Delegate the raising to the ground to the C implementation
	z = Population_RaisedToGround(z, pos->z); // rouz edit (Claude)
	if (!ModelInfo_GetRwObject(ModelRegistry_Get(MI_MALE01))) // rouz edit (Claude)
		return nil;
	CPed* pPed = Population_AddPedP(PEDTYPE_CIVMALE, MI_MALE01, pos, 0); // rouz edit (Claude)
	Ped_SetDieDefault(pPed); // rouz edit (Claude)
	PED(pPed)->m_nPedMoney = 0; // rouz edit (Claude)
	PED(pPed)->bDeadPedInFrontOfCar = true; // rouz edit (Claude)
	PED(pPed)->m_vehicleInAccident = pCulprit; // rouz edit (Claude)
	Entity_RegisterReference((CEntity*)pCulprit, (CEntity**)&PED(pPed)->m_vehicleInAccident); // rouz edit (Claude)
	CEntity* pEntities[3] = { 0 };
	if (!PedPlacement_CIsClear(pos->x, pos->y, pos->z, 2.0f, 3, pEntities)) { // rouz edit (Claude)
		for (int i = 0; i < 3; i++) {
			if (pEntities[i] && pEntities[i] != (CEntity*)pCulprit && pEntities[i] != (CEntity*)pPed) { // rouz edit (Claude)
				Population_RemovePed(pPed);
				return nil;
			}
		}
	}
	CColPoint colpts[MAX_COLLISION_POINTS];
	if (Collision_ProcessColModelsP(MAT(pCulprit), COLMODEL(pCulprit), MAT(pPed), COLMODEL(pPed), colpts)) { // rouz edit (Claude)
		Population_RemovePed(pPed);
		return nil;
	}
	VisibilityPlugins_SetClumpAlpha(CLUMP(pPed), 0); // rouz edit (Claude)
	return pPed;
}

bool
Population_IsSkateableP(const CVector *pos) // rouz edit (Claude)
{
	CColPoint foundCol;
	CEntity* foundEnt = nil;
	//+ rouz edit (Claude)
	CVector above = *pos;
	above.z += 2.f;
	World_ProcessVerticalLineP(&above, pos->z - 2.0f, &foundCol, &foundEnt, true, false, false, false, false, false, nil);
	//- rouz edit (Claude)
	if (!foundEnt)
		return false;

	return foundCol.surfaceB == SURFACE_TARMAC || foundCol.surfaceB == SURFACE_PAVEMENT;
}



void
Population_RemovePedsIfThePoolGetsFull(void)
{
	if (((*Timer_GetFrameCounter()) & 7) == 5) {
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		if (CPool_GetNoOfFreeSpaces(Pools_GetPedPool()) < 8) {
		//- rouz edit (ChatGPT)
			// Find the ped to remove with the C implementation
			const CVector *camPos = Camera_GetPositionPtr(); // rouz edit (Claude)
			CPed *closestPed = (CPed*)Population_FindClosestDeletablePed(Pools_GetPedPool(), camPos->x, camPos->y, camPos->z); // rouz edit (Claude)
			if (closestPed) {
				Population_RemovePed(closestPed);
			}
		}
	}
}



void
Population_PlaceGangMembersP(ePedType pedType, int pedAmount, const CVector *coors) // rouz edit (Claude)
{
	if (General_GetRandomNumberInRangeFloat(0.f, 1.f) < 0.333f) {
		Population_PlaceGangMembersInFormationP(pedType, pedAmount, coors); // rouz edit (Claude)
	} else {
		Population_PlaceGangMembersInCircleP(pedType, pedAmount, coors); // rouz edit (Claude)
	}
}

void
Population_PlaceGangMembersInFormationP(ePedType pedType, int pedAmount, const CVector *coors) // rouz edit (Claude)
{
	CPed *createdPeds[5];

	if (FarOrHidden(coors, 3.0f)) { // rouz edit (Claude)
		if (PedPlacement_CIsClear(coors->x, coors->y, coors->z, 3.0f, -1, nil)) { // rouz edit (Claude)
			bool leaderFoundGround;
			float leaderGroundZ = World_FindGroundZFor3DCoord(coors->x, coors->y, coors->z, &leaderFoundGround) + 1.0f; // rouz edit (Claude)
			if (leaderFoundGround) {
				float finalZ = coors->z > leaderGroundZ ? coors->z : leaderGroundZ; // rouz edit (Claude)
				CVector leaderCoors = { coors->x, coors->y, finalZ }; // rouz edit (Claude)
				int leaderModel = Population_ChooseGangOccupation(pedType - PEDTYPE_GANG1); // rouz edit (ChatGPT)
				if (ModelInfo_GetRwObject(ModelRegistry_Get(leaderModel))) { // rouz edit (Claude)
					CPed *leader = Population_AddPedP(pedType, leaderModel, &leaderCoors, 0); // rouz edit (Claude)
					if (leader) {
						Ped_SetObjective(leader, OBJECTIVE_NONE); // rouz edit (Claude)
						Ped_SetWanderPath(leader, General_GetRandomNumberInRangeInt(0, 8)); // rouz edit (Claude)
						PED(leader)->bIsLeader = true; // rouz edit (Claude)
						if (Gangs_GetWillAttackPlayerWithCops(pedType))
							PED(leader)->bCanAttackPlayerWithCops = true; // rouz edit (Claude)

						int pedIdx = 1;
						createdPeds[0] = leader;
						for (int i = 1; i < pedAmount; ++i) {
							int memberModel = Population_ChooseGangOccupation(pedType - PEDTYPE_GANG1); // rouz edit (ChatGPT)
							if (!ModelInfo_GetRwObject(ModelRegistry_Get(memberModel))) // rouz edit (Claude)
								continue;

							CPed* memberPed = Population_AddPedP(pedType, memberModel, &leaderCoors, 0); // rouz edit (Claude)
							if (!memberPed)
								continue;

							Ped_SetObjectiveEntity(memberPed, OBJECTIVE_FOLLOW_CHAR_IN_FORMATION, leader); // rouz edit (Claude)
							Ped_SetFormation(memberPed, i); // rouz edit (Claude)
							CVector formationPos;
							Ped_GetFormationPosition(memberPed, &formationPos); // rouz edit (Claude)
							CVector finalFormationPos = formationPos;
							bool formationFoundGround;
							float formationGroundZ = World_FindGroundZFor3DCoord(formationPos.x, formationPos.y, 1.0f + formationPos.z, &formationFoundGround) + 1.0f;

							// Delegate the raising to the ground to the C implementation
							finalFormationPos.z = Population_RaisedToGround(finalFormationPos.z, formationGroundZ);
							if (formationFoundGround) {
								if (Abs(finalFormationPos.z - POS(leader).z) <= 1.0f) { // rouz edit (Claude)
									if (World_GetIsLineOfSightClearP(&finalFormationPos, &POS(leader), true, false, false, false, false, false, false)) { // rouz edit (Claude)
										SetPos(memberPed, &finalFormationPos); // rouz edit (Claude)
										createdPeds[pedIdx++] = memberPed;
										if (Gangs_GetWillAttackPlayerWithCops(pedType))
											PED(leader)->bCanAttackPlayerWithCops = true; // rouz edit (Claude)

										VisibilityPlugins_SetClumpAlpha(CLUMP(memberPed), 0); // rouz edit (Claude)
										continue;
									}
								}
							}
							Population_RemovePed(memberPed);
						}
						if (pedIdx >= 3) {
							for (int j = 1; j < pedIdx; ++j)
								Ped_SetLeader(createdPeds[j], (CEntity*)createdPeds[0]); // rouz edit (Claude)

						} else {
							for (int k = 0; k < pedIdx; ++k) {
								Population_RemovePed(createdPeds[k]);
							}
						}
					}
				}
			}
		}
	}
}

//+ rouz edit (Claude)
// Pairs up the peds of a group to chat with each other, a middle one left over stands still, then they follow the first
static void
SetUpChattingGroup(CPed **createdPeds, int pedIdx)
{
	for (int j = 0; j < pedIdx / 2; ++j) {
		Ped_SetChat(createdPeds[j], (CEntity*)createdPeds[pedIdx - 1 - j], 100000);
		Ped_SetChat(createdPeds[pedIdx - 1 - j], (CEntity*)createdPeds[j], 100000);
	}

	// Make that extra guy in the middle stand there(PED_UNKNOWN locks him) and do nothing :lmao:
	if (pedIdx % 2 != 0) {
		CPed *tmim = createdPeds[(pedIdx - 1) / 2];
		float angle = General_GetRadianAngleBetweenPoints(
			POS(tmim).x, POS(tmim).y,
			POS(createdPeds[0]).x, POS(createdPeds[0]).y);
		Placeable_SetHeading(Entity_GetPlaceable((CEntity*)tmim), angle);
		Ped_SetPedState((CEntity*)tmim, PED_UNKNOWN);
	}
	PED(createdPeds[0])->bIsLeader = true;

	for (int l = 1; l < pedIdx; ++l)
		Ped_SetLeader(createdPeds[l], (CEntity*)createdPeds[0]);
}
//- rouz edit (Claude)

void
Population_PlaceGangMembersInCircleP(ePedType pedType, int pedAmount, const CVector *coors) // rouz edit (Claude)
{
	CPed *createdPeds[5];

	if (pedAmount < 2)
		return;

	// Delegate the radius of the circle to the C implementation
	float circleR = Population_CircleRadius(pedAmount);

	if (FarOrHidden(coors, circleR)) { // rouz edit (Claude)

		if (PedPlacement_CIsClear(coors->x, coors->y, coors->z, circleR, -1, nil)) { // rouz edit (Claude)
			int pedIdx = 0;
			CVector leaderPos;
#ifdef FIX_BUGS
			bool createLeader = true;
#endif

			for (int i = 0; i < pedAmount; i++) {
				float angleRandom = General_GetRandomNumberInRangeFloat(-0.2f, 0.2f);
				float radiusRandom = General_GetRandomNumberInRangeFloat(-0.2f, 0.2f);

				// Delegate the position on the circle to the C implementation
				float xOffset, yOffset;
				Population_CircleOffset(i, angleRandom, radiusRandom, pedAmount, circleR, &xOffset, &yOffset);
				bool foundGround;
				float groundZ = World_FindGroundZFor3DCoord(xOffset + coors->x, yOffset + coors->y, coors->z + 1.0, &foundGround) + 1.0f; // rouz edit (Claude)
				if (foundGround) {
					CVector finalPos = { coors->x + xOffset, coors->y + yOffset, coors->z > groundZ ? coors->z : groundZ }; // rouz edit (Claude)
#ifndef FIX_BUGS
					const bool createLeader = i == 0;
#endif
					if (createLeader)
						leaderPos = finalPos;

					int gangModel = Population_ChooseGangOccupation(pedType - PEDTYPE_GANG1); // rouz edit (ChatGPT)
					if (ModelInfo_GetRwObject(ModelRegistry_Get(gangModel))) { // rouz edit (Claude)
						CEntity* obstacles[6] = { nil, nil, nil, nil, nil, nil };
						PedPlacement_CIsClear(finalPos.x, finalPos.y, finalPos.z, ((CColModel*)ModelRegistry_Collision(ModelRegistry_Get(gangModel)))->boundingSphere.radius, ARRAY_SIZE(obstacles), obstacles); // rouz edit (ChatGPT)
						// Delegate the check for obstacles that are not our own peds to the C implementation
						bool foundObstacle = Population_HasRealObstacle((void *const *)obstacles, ARRAY_SIZE(obstacles), (void *const *)createdPeds, pedIdx);
						bool memberCanSeeLeader = createLeader ? true : World_GetIsLineOfSightClearP(&finalPos, &leaderPos, true, false, false, false, false, false, false); // rouz edit (Claude)

						bool notTooHighFromLeader = createLeader ? true : !General_AbsDiffAtLeast(finalPos.z, leaderPos.z, 1.0f);

						if (!foundObstacle && memberCanSeeLeader && notTooHighFromLeader) {
							CPed* newPed = Population_AddPedP(pedType, gangModel, &finalPos, 0); // rouz edit (Claude)
							if (newPed) {
								createdPeds[pedIdx++] = newPed;
								float angle = General_GetRadianAngleBetweenPoints(
									coors->x, coors->y,
									finalPos.x, finalPos.y); // rouz edit (Claude)
								PED(newPed)->m_fRotationDest = angle; // rouz edit (Claude)
								PED(newPed)->m_fRotationCur = angle; // rouz edit (Claude)
								if (Gangs_GetWillAttackPlayerWithCops(pedType))
									PED(newPed)->bCanAttackPlayerWithCops = true; // rouz edit (Claude)

								VisibilityPlugins_SetClumpAlpha(CLUMP(newPed), 0); // rouz edit (Claude)
#ifdef FIX_BUGS
								createLeader = false;
#endif
							}
							// No.
#ifndef FIX_BUGS
							else
								World_Remove(nil);
#endif
						}
					}
				}
			}
			if (pedIdx >= 3) {
				SetUpChattingGroup(createdPeds, pedIdx); // rouz edit (Claude)
			} else {
				for (int k = 0; k < pedIdx; ++k) {
					Population_RemovePed(createdPeds[k]);
				}
			}
		}
	}
}

void
Population_PlaceCouple(ePedType manType, int32 manModel, ePedType womanType, int32 womanModel, CVector coors)
{
	// Homosexuality filter!!!! Homophobic R* >>>:(
	if (manType != PEDTYPE_CIVMALE || womanType != PEDTYPE_CIVFEMALE)
		return;

	if (FarOrHidden(&coors, 1.5f)) { // rouz edit (Claude)
		if (PedPlacement_CIsClear(coors.x, coors.y, coors.z, ((CColModel*)ModelRegistry_Collision(ModelRegistry_Get(manModel)))->boundingSphere.radius, -1, nil)) { // rouz edit (ChatGPT)
			bool manFoundGround;
			float manGroundZ = World_FindGroundZFor3DCoord(coors.x, coors.y, coors.z, &manFoundGround) + 1.0f;
			if (manFoundGround) {
				CVector correctedManPos = coors;
				// Delegate the raising to the ground to the C implementation
				correctedManPos.z = Population_RaisedToGround(coors.z, manGroundZ);
				if (ModelInfo_GetRwObject(ModelRegistry_Get(manModel))) { // rouz edit (Claude)
					CPed *man = Population_AddPedP(PEDTYPE_CIVMALE, manModel, &correctedManPos, 0); // rouz edit (Claude)
					if (man) {
						Ped_SetObjective(man, OBJECTIVE_NONE); // rouz edit (Claude)
						Ped_SetWanderPath(man, General_GetRandomNumberInRangeInt(0, 8)); // rouz edit (Claude)
						PED(man)->bIsLeader = true; // rouz edit (Claude)
						VisibilityPlugins_SetClumpAlpha(CLUMP(man), 0); // rouz edit (Claude)

						if (ModelInfo_GetRwObject(ModelRegistry_Get(womanModel))) { // rouz edit (Claude)
							CPed* woman = Population_AddPedP(PEDTYPE_CIVFEMALE, womanModel, &correctedManPos, 0); // will set the correct position later // rouz edit (Claude)
							if (woman) {
								Ped_SetObjectiveEntity(woman, OBJECTIVE_FOLLOW_CHAR_IN_FORMATION, man); // rouz edit (Claude)
								Ped_SetFormation(woman, FORMATION_RIGHT); // rouz edit (Claude)

								CVector formationPos;
								Ped_GetFormationPosition(woman, &formationPos); // rouz edit (Claude)
								CVector womanPos = formationPos;
								bool womanFoundGround;
								float formationGroundZ = World_FindGroundZFor3DCoord(formationPos.x, formationPos.y, 1.0f + formationPos.z, &womanFoundGround) + 1.0f;

								if (womanFoundGround) {
									CVector correctedWomanPos = womanPos;
									// Delegate the raising to the ground to the C implementation
									correctedWomanPos.z = Population_RaisedToGround(womanPos.z, formationGroundZ);
									SetPos(woman, &correctedWomanPos); // rouz edit (Claude)

									// What's the point of this??
									CEntity* obstacles[3];
									memcpy(obstacles, gCoupleObstacles, sizeof(gCoupleObstacles));

									PedPlacement_CIsClear(womanPos.x, womanPos.y, womanPos.z, ((CColModel*)ModelRegistry_Collision(ModelRegistry_Get(womanModel)))->boundingSphere.radius, ARRAY_SIZE(obstacles), obstacles); // rouz edit (ChatGPT)
									for (int i = 0; i < ARRAY_SIZE(obstacles); i++) {
										CEntity *obstacle = obstacles[i];
										if (obstacle) {

											// We found a real obstacle, so let's break and we can delete them...
											if (obstacle != (CEntity*)man && obstacle != (CEntity*)woman) // rouz edit (Claude)
												break;
										}
										if (i == ARRAY_SIZE(obstacles) - 1) {
											VisibilityPlugins_SetClumpAlpha(CLUMP(woman), 0); // rouz edit (Claude)
											return;
										}
									}
								}
								Population_RemovePed(woman);
								Population_RemovePed(man);
							}
						}
					}
				}
			}
		}
	}
}

// Mostly copy paste of PlaceGangMembersInFormation.
void
Population_PlaceMallPedsAsStationaryGroupP(const CVector *coors, int32 group) // rouz edit (Claude)
{
#ifdef FIX_BUGS
	CPed *createdPeds[6];
#else
	CPed *createdPeds[5];
#endif

	if (Game_currArea != AREA_MALL)
		return;

	int pedAmount = General_GetRandomNumberInRangeInt(0, 4) + 3;

	// Delegate the radius of the circle to the C implementation
	float circleR = Population_CircleRadius(pedAmount);

	if (FarOrHidden(coors, circleR)) { // rouz edit (Claude)

		if (PedPlacement_CIsClear(coors->x, coors->y, coors->z, circleR, -1, nil)) { // rouz edit (Claude)
			int pedIdx = 0;
			CVector leaderPos;
#ifdef FIX_BUGS
			bool createLeader = true;
#endif

			for (int i = 0; i < pedAmount; i++) {
				float angleRandom = General_GetRandomNumberInRangeFloat(-0.2f, 0.2f);
				float radiusRandom = General_GetRandomNumberInRangeFloat(-0.2f, 0.2f);
				// Delegate the position on the circle to the C implementation
				float xOffset, yOffset;
				Population_CircleOffset(i, angleRandom, radiusRandom, pedAmount, circleR, &xOffset, &yOffset);
				bool foundGround;
				float groundZ = World_FindGroundZFor3DCoord(xOffset + coors->x, yOffset + coors->y, coors->z + 1.0, &foundGround) + 1.0f; // rouz edit (Claude)
				if (foundGround) {
					CVector finalPos = { coors->x + xOffset, coors->y + yOffset, coors->z > groundZ ? coors->z : groundZ }; // rouz edit (Claude)

#ifndef FIX_BUGS
					const bool createLeader = i == 0;
#endif
					if (createLeader)
						leaderPos = finalPos;

					int pedModel = Population_ChooseCivilianOccupation(group); // rouz edit (ChatGPT)
					PedModelInfoC *pedModelInfo = PEDMI(pedModel); // rouz edit (Claude)

					if (ModelInfo_GetRwObject(pedModelInfo)) { // rouz edit (Claude)
						CEntity* obstacles[6] = { nil, nil, nil, nil, nil, nil };
						PedPlacement_CIsClear(finalPos.x, finalPos.y, finalPos.z, ((CColModel*)ModelRegistry_Collision(ModelRegistry_Get(pedModel)))->boundingSphere.radius, ARRAY_SIZE(obstacles), obstacles); // rouz edit (ChatGPT)
						bool foundObstacle = false;
						for (int m = 0; m < ARRAY_SIZE(obstacles); m++) {
							CEntity* obstacle = obstacles[m];
							if (obstacle) {
								bool obstacleIsHarmless = false;
								for (int n = 0; n < pedIdx; n++) {
									if (obstacle == (CEntity*)createdPeds[n]) // rouz edit (Claude)
										obstacleIsHarmless = true;
								}
								if (!obstacleIsHarmless) {
									foundObstacle = true;
									break;
								}
							}
						}
						bool memberCanSeeLeader = createLeader ? true : World_GetIsLineOfSightClearP(&finalPos, &leaderPos, true, false, false, false, false, false, false); // rouz edit (Claude)

						bool notTooHighFromLeader = createLeader ? true : !General_AbsDiffAtLeast(finalPos.z, leaderPos.z, 1.0f);

						if (!foundObstacle && memberCanSeeLeader && notTooHighFromLeader) {
							CPed *newPed = Population_AddPedP(pedModelInfo->m_pedType, pedModel, &finalPos, 0); // rouz edit (Claude)
							if (newPed) {
								createdPeds[pedIdx++] = newPed;
								float angle = General_GetRadianAngleBetweenPoints(
									coors->x, coors->y,
									finalPos.x, finalPos.y); // rouz edit (Claude)
								PED(newPed)->m_fRotationDest = angle; // rouz edit (Claude)
								PED(newPed)->m_fRotationCur = angle; // rouz edit (Claude)
								PED(newPed)->m_fearFlags = 0; // rouz edit (Claude)
								VisibilityPlugins_SetClumpAlpha(CLUMP(newPed), 0); // rouz edit (Claude)
#ifdef FIX_BUGS
								createLeader = false;
#endif
							}
							// No.
#ifndef FIX_BUGS
							else
								World_Remove(nil);
#endif
						}
					}
				}
			}
			if (pedIdx >= 3) {
				SetUpChattingGroup(createdPeds, pedIdx); // rouz edit (Claude)
			} else {
				for (int k = 0; k < pedIdx; ++k) {
					Population_RemovePed(createdPeds[k]);
				}
			}
		}
	}
}

//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)
