//+ rouz edit (Claude)
// The parked car generators, in C
#include "common.h"
#include "ModelRegistry.h"
#include "ModelRegistry_backend.h"

#include "CarGen.h"
#include "CarGenLogic.h"

#include "Camera.h"
#include "CarCtrl.h"
#include "CutsceneState.h"
#include "General.h"
#include "Pool.h"
#include "Pools.h"
#include "Streaming.h"
#include "Timer.h"
#include "PlayerInfo.h"
#include "VisibilityPlugins.h"
#include "World.h"
#include "Zones.h"
#include "Occlusion.h"
#include "SaveBuf.h"
#include "ColModel.h"
#include "ColPoint.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "BikeLayout.h"
#include "EntityStatus.h"
#include "CarLock.h"

#define ENT(e) Entity_GetData(e)
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable(e)->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)

static CVector
GenPos(const CCarGeneratorData *gen)
{
	CVector v;
	v.x = gen->m_vecPos.x;
	v.y = gen->m_vecPos.y;
	v.z = gen->m_vecPos.z;
	return v;
}

uint8 TheCarGenerators_ProcessCounter;
uint32 TheCarGenerators_NumOfCarGenerators;
CCarGenerator TheCarGenerators_CarGeneratorArray[NUM_CARGENS];
uint8 TheCarGenerators_GenerateEvenIfPlayerIsCloseCounter;
uint32 TheCarGenerators_CurrentActiveCount;

void
CarGenerator_SwitchOff(CCarGeneratorData *gen)
{
	// Delegate to the C implementation
	CarGen_SwitchOff(gen, &TheCarGenerators_CurrentActiveCount);
}

void
CarGenerator_SwitchOn(CCarGeneratorData *gen)
{
	// Delegate to the C implementation
	CarGen_SwitchOn(gen, &TheCarGenerators_CurrentActiveCount, (*Timer_GetTimeInMilliseconds()));
}

static CColModel *
ModelColModel(int32 mi)
{
	return (CColModel*)ModelRegistry_Collision(ModelRegistry_Get(mi));
}

static bool
CheckForBlockage(CCarGeneratorData *gen, int32 mi)
{
	int16 entities;
	int i;
	CEntity *pEntities[8];
	CColModel *pColModel = ModelColModel(mi);
	CVector pos = GenPos(gen);
	World_FindObjectsKindaCollidingP(&pos, pColModel->boundingSphere.radius, 1, &entities, 8, pEntities, false, true, true, false, false);
	for (i = 0; i < entities; i++) {
		float entZ = MAT(pEntities[i])->pz;
		CColModel *entCol = ModelColModel(ENT(pEntities[i])->m_modelIndex);
		if (gen->m_vecPos.z + pColModel->boundingBox.min.z < entZ + entCol->boundingBox.max.z + 1.0f &&
			gen->m_vecPos.z + pColModel->boundingBox.max.z > entZ + entCol->boundingBox.min.z - 1.0f) {
			gen->m_bIsBlocking = true;
			return true;
		}
	}
	return false;
}

static bool
CarGenIsVisible(void *context)
{
	// The generator position is on screen and not occluded
	const CVector *pos = (const CVector*)context;
	return Camera_IsSphereVisible(pos, 0.0f) && !Occlusion_IsPositionOccluded(*pos, 0.0f);
}

static bool
CheckIfWithinRangeOfAnyPlayers(CCarGeneratorData *gen)
{
	// Delegate the decision to the C implementation
	CVector centre, speed;
	float dx, dy;
	PlayerInfo_GetCentreOfWorld(World_PlayerInFocus, &centre);
	PlayerInfo_GetPlayerSpeed(&speed);
	dx = centre.x - gen->m_vecPos.x;
	dy = centre.y - gen->m_vecPos.y;
	return CarGen_CheckRange(gen, dx, dy, speed.x, speed.y, Camera_GetGenerationDistMultiplier(),
		gen->m_nModelIndex > 0 && ModelRegistry_IsBoatModel(gen->m_nModelIndex), CarGenIsVisible, &gen->m_vecPos, TheCarGenerators_GenerateEvenIfPlayerIsCloseCounter != 0);
}

static void
DoInternalProcessing(CCarGeneratorData *gen)
{
	int mi;
	CEntity *pVehicle;
	CVehicleData *v;
	CVector pos;

	if (CarCtrl_NumParkedCars >= 10)
		return;
	if (gen->m_nModelIndex >= 0) {
		if (CheckForBlockage(gen, gen->m_nModelIndex)) {
			gen->m_nTimer += 4;
			return;
		}
		Streaming_RequestModel(gen->m_nModelIndex, STREAMFLAGS_DEPENDENCY);
		mi = gen->m_nModelIndex;
	}
	else {
		mi = -gen->m_nModelIndex;
		// Pick a model for the zone when there is none yet or it is not loaded
		if (gen->m_nModelIndex == -1 || !Streaming_HasModelLoaded(mi)) {
			CZoneInfo pZone;
			CVector playerPos;
			ZonesPosition zpos;
			PlayerInfo_GetPlayerCoors(&playerPos);
			zpos.x = playerPos.x; zpos.y = playerPos.y; zpos.z = playerPos.z;
			Zones_GetZoneInfoForTimeOfDay(zpos, &pZone);
			mi = CarCtrl_ChooseCarModel(CarCtrl_ChooseCarRating(&pZone));
			if (mi < 0)
				return;
			gen->m_nModelIndex = -mi;
			gen->m_nColor1 = -1;
			gen->m_nColor2 = -1;
		}
		if (CheckForBlockage(gen, mi)) {
			gen->m_nTimer += 4;
			return;
		}
	}
	if (!Streaming_HasModelLoaded(mi))
		return;

	if (ModelRegistry_IsBoatModel(mi)){
		pVehicle = Vehicle_NewParked(mi, VEHICLE_PARKED_BOAT);
		pos = GenPos(gen);
		if (pos.z <= -100.0f)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		VEH(pVehicle)->bExtendedRange = true;
	}else{
		bool groundFound;
		pos = GenPos(gen);
		if (pos.z > -100.0f){
			pos.z = World_FindGroundZFor3DCoord(pos.x, pos.y, pos.z, &groundFound);
		}else{
			CColPoint cp;
			CEntity *pEntity;
			CVector top;
			top.x = pos.x; top.y = pos.y; top.z = 1000.0f;
			groundFound = World_ProcessVerticalLineP(&top, -1000.0f,
				&cp, &pEntity, true, false, false, false, false, false, NULL);
			if (groundFound)
				pos.z = cp.point.z;
		}
		if (!groundFound) {
			debug("CCarGenerator::DoInternalProcessing - can't find ground z for new car x = %f y = %f \n", gen->m_vecPos.x, gen->m_vecPos.y);
			return;
		}
		if (ModelRegistry_BackendVehicleType(ModelRegistry_Get(mi)) == VEHICLE_TYPE_BIKE) {
			pVehicle = Vehicle_NewParked(mi, VEHICLE_PARKED_BIKE);
			((CBikeStruct*)pVehicle)->bike.bIsStanding = true;
		}
		else
			pVehicle = Vehicle_NewParked(mi, VEHICLE_PARKED_AUTOMOBILE);
		// pVehicle->GetDistanceFromCentreOfMassToBaseOfModel();
		VEH(pVehicle)->bLightsOn = false;
	}
	v = VEH(pVehicle);
	ENT(pVehicle)->bIsStatic = false;
	v->bEngineOn = false;
	pos.z += Entity_GetDistanceFromCentreOfMassToBaseOfModel(ENT(pVehicle));
	MAT(pVehicle)->px = pos.x;
	MAT(pVehicle)->py = pos.y;
	MAT(pVehicle)->pz = pos.z;
	Placeable_SetOrientation(Entity_GetPlaceable(pVehicle), 0.0f, 0.0f, DEGTORAD(gen->m_fAngle));
	ENT(pVehicle)->m_status = STATUS_ABANDONED;
	v->m_nDoorLock = CARLOCK_UNLOCKED;
	World_Add(pVehicle);
	if (General_GetRandomNumberInRangeInt(0, 100) < gen->m_nAlarm)
		v->m_nAlarmState = -1;
	if (General_GetRandomNumberInRangeInt(0, 100) < gen->m_nDoorlock)
		v->m_nDoorLock = CARLOCK_LOCKED;
	if (gen->m_nColor1 != -1 && gen->m_nColor2 != -1) {
		v->m_currentColour1 = gen->m_nColor1;
		v->m_currentColour2 = gen->m_nColor2;
	}
	else if (gen->m_nModelIndex < -1) {
		gen->m_nColor1 = v->m_currentColour1;
		gen->m_nColor2 = v->m_currentColour2;
	}
	VisibilityPlugins_SetClumpAlpha(ENT(pVehicle)->m_rwObject, 0);
	gen->m_nVehicleHandle = CPool_GetIndex(CPools_GetVehiclePool(), pVehicle);
	// Use up a spawn and arm the timer in C
	CarGen_AfterSpawn(gen, &TheCarGenerators_CurrentActiveCount, (*Timer_GetTimeInMilliseconds()));
}

static void
Process(CCarGeneratorData *gen)
{
	CEntity *pVehicle;
	if (CarGen_IsDueToSpawn(gen, TheCarGenerators_GenerateEvenIfPlayerIsCloseCounter != 0, (*Timer_GetTimeInMilliseconds())) && CheckIfWithinRangeOfAnyPlayers(gen))
		DoInternalProcessing(gen);
	if (gen->m_nVehicleHandle == -1)
		return;
	pVehicle = (CEntity*)CPool_GetAt(CPools_GetVehiclePool(), gen->m_nVehicleHandle);
	if (!pVehicle){
		gen->m_nVehicleHandle = -1;
		return;
	}
	if (ENT(pVehicle)->m_status != STATUS_PLAYER)
		return;
	CarGen_ReleaseAfterPlayerTookOver(gen);
	VEH(pVehicle)->bExtendedRange = false;
}

void TheCarGenerators_Process()
{
	uint32 i;
	if (FindPlayerTrain() || Cutscene_IsProcessing())
		return;
	if (++TheCarGenerators_ProcessCounter == 4)
		TheCarGenerators_ProcessCounter = 0;
	for (i = TheCarGenerators_ProcessCounter; i < TheCarGenerators_NumOfCarGenerators; i += 4)
		Process(&TheCarGenerators_CarGeneratorArray[i]);
	if (TheCarGenerators_GenerateEvenIfPlayerIsCloseCounter)
		TheCarGenerators_GenerateEvenIfPlayerIsCloseCounter--;
}

int32 TheCarGenerators_CreateCarGenerator(float x, float y, float z, float angle, int32 mi, int16 color1, int16 color2, uint8 force, uint8 alarm, uint8 lock, uint16 min_delay, uint16 max_delay)
{
	if (TheCarGenerators_NumOfCarGenerators < NUM_CARGENS)
		CarGen_Setup(&TheCarGenerators_CarGeneratorArray[TheCarGenerators_NumOfCarGenerators++], x, y, z, angle, mi, color1, color2, force, alarm, lock, min_delay, max_delay, (*Timer_GetTimeInMilliseconds()));
	return TheCarGenerators_NumOfCarGenerators - 1;
}

void TheCarGenerators_Init()
{
	TheCarGenerators_GenerateEvenIfPlayerIsCloseCounter = 0;
	TheCarGenerators_NumOfCarGenerators = 0;
	TheCarGenerators_ProcessCounter = 0;
	TheCarGenerators_CurrentActiveCount = 0;
}

#define GENERAL_DATA_SIZE (sizeof(TheCarGenerators_NumOfCarGenerators) + sizeof(TheCarGenerators_CurrentActiveCount) + sizeof(TheCarGenerators_ProcessCounter) + sizeof(TheCarGenerators_GenerateEvenIfPlayerIsCloseCounter) + sizeof(int16))

void TheCarGenerators_SaveAllCarGenerators(uint8 *buffer, uint32 *size)
{
	const uint32 nGeneralDataSize = GENERAL_DATA_SIZE;
	int i;
	*size = sizeof(int) + nGeneralDataSize + sizeof(uint32) + sizeof(TheCarGenerators_CarGeneratorArray) + SAVE_HEADER_SIZE;
INITSAVEBUF
	WriteSaveHeader(&buffer, 'C', 'G', 'N', '\0', *size - SAVE_HEADER_SIZE);

	WriteSaveBuf(&buffer, &nGeneralDataSize, sizeof(nGeneralDataSize));
	WriteSaveBuf(&buffer, &TheCarGenerators_NumOfCarGenerators, sizeof(TheCarGenerators_NumOfCarGenerators));
	WriteSaveBuf(&buffer, &TheCarGenerators_CurrentActiveCount, sizeof(TheCarGenerators_CurrentActiveCount));
	WriteSaveBuf(&buffer, &TheCarGenerators_ProcessCounter, sizeof(TheCarGenerators_ProcessCounter));
	WriteSaveBuf(&buffer, &TheCarGenerators_GenerateEvenIfPlayerIsCloseCounter, sizeof(TheCarGenerators_GenerateEvenIfPlayerIsCloseCounter));
	{
		// Alignment
		int16 saveValue = 0;
		WriteSaveBuf(&buffer, &saveValue, sizeof(saveValue));
	}
	{
		uint32 saveValue = (uint32)sizeof(TheCarGenerators_CarGeneratorArray);
		WriteSaveBuf(&buffer, &saveValue, sizeof(saveValue));
	}
	for (i = 0; i < NUM_CARGENS; i++)
	{
		// Record assignment, as the C++ code did
		*(CCarGenerator*)buffer = TheCarGenerators_CarGeneratorArray[i];
		SkipSaveBuf(&buffer, sizeof(TheCarGenerators_CarGeneratorArray[i]));
	}
VALIDATESAVEBUF(*size)
}

void TheCarGenerators_LoadAllCarGenerators(uint8* buffer, uint32 size)
{
	const int32 nGeneralDataSize = GENERAL_DATA_SIZE;
	uint32 tmp;
	int i;

	TheCarGenerators_NumOfCarGenerators = 0;
	TheCarGenerators_GenerateEvenIfPlayerIsCloseCounter = 0;
	TheCarGenerators_CurrentActiveCount = 0;
	TheCarGenerators_ProcessCounter = 0;

	TheCarGenerators_Init();
INITSAVEBUF
	CheckSaveHeader(&buffer, 'C', 'G', 'N', '\0', size - SAVE_HEADER_SIZE);
	ReadSaveBuf(&tmp, &buffer, sizeof(tmp));
	assert(tmp == nGeneralDataSize);
	ReadSaveBuf(&TheCarGenerators_NumOfCarGenerators, &buffer, sizeof(TheCarGenerators_NumOfCarGenerators));
	ReadSaveBuf(&TheCarGenerators_CurrentActiveCount, &buffer, sizeof(TheCarGenerators_CurrentActiveCount));
	ReadSaveBuf(&TheCarGenerators_ProcessCounter, &buffer, sizeof(TheCarGenerators_ProcessCounter));
	ReadSaveBuf(&TheCarGenerators_GenerateEvenIfPlayerIsCloseCounter, &buffer, sizeof(TheCarGenerators_GenerateEvenIfPlayerIsCloseCounter));
	SkipSaveBuf(&buffer, 2);
	ReadSaveBuf(&tmp, &buffer, sizeof(tmp));
	assert(tmp == sizeof(TheCarGenerators_CarGeneratorArray));
	for (i = 0; i < NUM_CARGENS; i++)
	{
		// Record assignment, as the C++ code did
		TheCarGenerators_CarGeneratorArray[i] = *(CCarGenerator*)buffer;
		SkipSaveBuf(&buffer, sizeof(TheCarGenerators_CarGeneratorArray[i]));
	}
VALIDATESAVEBUF(size)
}
//- rouz edit (Claude)
