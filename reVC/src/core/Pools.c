//+ rouz edit (Claude)
// C version of Pools.cpp, the C++ class sizes and save dispatch come from EntityDispatch.c, only the COMPATIBLE_SAVES save format is kept
#include "common.h"

#include "Pools.h"

#include "Lists.h"
#include "ColModel.h"
#include "AudioScriptObject.h"
#include "Bike.h"
#include "Boat.h"
#include "Automobile.h"
#include "CarCtrl.h"
#ifdef MISSION_REPLAY
#include "GenericGameStorage.h"
#endif
#include "Population.h"
#include "ProjectileInfo.h"
#include "SaveBuf.h"
#include "Streaming.h"
#include "Wanted.h"
#include "World.h"
#include "MemoryHeap.h"
#include "PlayerInfo.h"
#include "Object.h"
#include "Ped.h"
#include "Vehicle.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "ObjectLayout.h"
#include "Placeable.h"
#include "Matrix.h"
#include "ModelRegistry.h"
#include "BaseModelInfo.h"
#include "WeaponInfo.h"
#include <stdio.h>
#include <string.h>

#ifndef COMPATIBLE_SAVES
#error "Pools.c only has the COMPATIBLE_SAVES save format, the raw struct copies of the vanilla format need the C++ classes"
#endif

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define OBJ(e) (&((CObjectStruct*)ENTCHK(e, ENTCHK_OBJ))->object) // rouz edit (Claude)
//- rouz edit (Claude)

CCPtrNodePool *Pools_ms_pPtrNodePool;
CEntryInfoNodePool *Pools_ms_pEntryInfoNodePool;
CPedPool *Pools_ms_pPedPool;
CVehiclePool *Pools_ms_pVehiclePool;
CBuildingPool *Pools_ms_pBuildingPool;
CTreadablePool *Pools_ms_pTreadablePool;
CObjectPool *Pools_ms_pObjectPool;
CDummyPool *Pools_ms_pDummyPool;
CAudioScriptObjectPool *Pools_ms_pAudioScriptObjectPool;
CColModelPool *Pools_ms_pColModelPool;

//+ rouz edit (ChatGPT)
CPool *
CPools_GetAudioScriptObjectPool(void)
{
	// Expose the existing game pool to C audio script code
	return Pools_GetAudioScriptObjectPool();
}
//- rouz edit (ChatGPT)

#if defined GTA_PS2 && !defined MASTER	// or USE_CUSTOM_ALLOCATOR
// not in VC. perhaps ifdef'ed away
#define CHECKMEM(msg) CMemCheck::AllocateMemCheckBlock(msg)
#else
#define CHECKMEM(msg)
#endif

void
Pools_Initialise(void)
{
	//+ rouz edit (Claude)
	// The entry sizes of the C++ classes
	uint32 pedSize, vehicleSize, buildingSize, treadableSize, objectSize, dummySize;
	Pools_GetEntrySizes(&pedSize, &vehicleSize, &buildingSize, &treadableSize, &objectSize, &dummySize);
	//- rouz edit (Claude)
	PUSH_MEMID(MEMID_POOLS);
	CHECKMEM("before pools");
	Pools_ms_pPtrNodePool = CPool_Create(NUMPTRNODES, sizeof(CPtrNode), "PtrNode");
	CHECKMEM("after CPtrNodePool");
	Pools_ms_pEntryInfoNodePool = CPool_Create(NUMENTRYINFOS, sizeof(CEntryInfoNode), "EntryInfoNode");
	CHECKMEM("after CEntryInfoNodePool");
	Pools_ms_pPedPool = CPool_Create(NUMPEDS, pedSize, "Peds"); // rouz edit (Claude)
	CHECKMEM("after CPedPool");
	Pools_ms_pVehiclePool = CPool_Create(NUMVEHICLES, vehicleSize, "Vehicles"); // rouz edit (Claude)
	CHECKMEM("after CVehiclePool");
	Pools_ms_pBuildingPool = CPool_Create(NUMBUILDINGS, buildingSize, "Buildings"); // rouz edit (Claude)
	CHECKMEM("after CBuildingPool");
	Pools_ms_pTreadablePool = CPool_Create(NUMTREADABLES, treadableSize, "Treadables"); // rouz edit (Claude)
	CHECKMEM("after CTreadablePool");
	Pools_ms_pObjectPool = CPool_Create(NUMOBJECTS, objectSize, "Objects"); // rouz edit (Claude)
	CHECKMEM("after CObjectPool");
	Pools_ms_pDummyPool = CPool_Create(NUMDUMMIES, dummySize, "Dummys"); // rouz edit (Claude)
	CHECKMEM("after CDummyPool");
	Pools_ms_pAudioScriptObjectPool = CPool_Create(NUMAUDIOSCRIPTOBJECTS, sizeof(cAudioScriptObject), "AudioScriptObj");
	CHECKMEM("after cAudioScriptObjectPool");
	Pools_ms_pColModelPool = CPool_Create(NUMCOLMODELS, sizeof(CColModel), "ColModel");
	CHECKMEM("after pools");
	POP_MEMID();
}

void
Pools_ShutDown(void)
{
	debug("PtrNodes left %d\n", CPool_GetNoOfUsedSpaces(Pools_ms_pPtrNodePool));
	debug("EntryInfoNodes left %d\n", CPool_GetNoOfUsedSpaces(Pools_ms_pEntryInfoNodePool));
	debug("Peds left %d\n", CPool_GetNoOfUsedSpaces(Pools_ms_pPedPool));
	debug("Vehicles left %d\n", CPool_GetNoOfUsedSpaces(Pools_ms_pVehiclePool));
	debug("Buildings left %d\n", CPool_GetNoOfUsedSpaces(Pools_ms_pBuildingPool));
	debug("Treadables left %d\n", CPool_GetNoOfUsedSpaces(Pools_ms_pTreadablePool));
	debug("Objects left %d\n", CPool_GetNoOfUsedSpaces(Pools_ms_pObjectPool));
	debug("Dummys left %d\n", CPool_GetNoOfUsedSpaces(Pools_ms_pDummyPool));
	debug("AudioScriptObjects left %d\n", CPool_GetNoOfUsedSpaces(Pools_ms_pAudioScriptObjectPool));
	debug("ColModels left %d\n", CPool_GetNoOfUsedSpaces(Pools_ms_pColModelPool));
	printf("Shutdown pool started\n");

	CPool_Destroy(Pools_ms_pPtrNodePool);
	CPool_Destroy(Pools_ms_pEntryInfoNodePool);
	CPool_Destroy(Pools_ms_pPedPool);
	CPool_Destroy(Pools_ms_pVehiclePool);
	CPool_Destroy(Pools_ms_pBuildingPool);
	CPool_Destroy(Pools_ms_pTreadablePool);
	CPool_Destroy(Pools_ms_pObjectPool);
	CPool_Destroy(Pools_ms_pDummyPool);
	CPool_Destroy(Pools_ms_pAudioScriptObjectPool);
	CPool_Destroy(Pools_ms_pColModelPool);

	printf("Shutdown pool done\n");
}

int32 Pools_GetPedRef(CPed *ped) { return CPool_GetIndex(Pools_ms_pPedPool, ped); }
CPed *Pools_GetPed(int32 handle) { return (CPed*)CPool_GetAt(Pools_ms_pPedPool, handle); }
int32 Pools_GetVehicleRef(CVehicle *vehicle) { return CPool_GetIndex(Pools_ms_pVehiclePool, vehicle); }
CVehicle *Pools_GetVehicle(int32 handle) { return (CVehicle*)CPool_GetAt(Pools_ms_pVehiclePool, handle); }
int32 Pools_GetObjectRef(CObject *object) { return CPool_GetIndex(Pools_ms_pObjectPool, object); }
CObject *Pools_GetObject(int32 handle) { return (CObject*)CPool_GetAt(Pools_ms_pObjectPool, handle); }

void
Pools_CheckPoolsEmpty()
{
	assert(CPool_GetNoOfUsedSpaces(Pools_ms_pPedPool) == 0);
	assert(CPool_GetNoOfUsedSpaces(Pools_ms_pVehiclePool) == 0);
	printf("pools have been cleared\n");
}

// Thankfully unused, it would break the game!
void
Pools_MakeSureSlotInObjectPoolIsEmpty(int32 slot)
{
	CObject *object;
	if (CPool_GetIsFree(Pools_ms_pObjectPool, slot)) return;

	object = (CObject*)CPool_GetSlot(Pools_ms_pObjectPool, slot);
	if (OBJ(object)->ObjectCreatedBy == TEMP_OBJECT) {
		World_Remove((CEntity*)object);
		Entity_DestructEntity((CEntity*)object);
		CPool_Delete(Pools_ms_pObjectPool, object);
	} else if (!ProjectileInfo_RemoveIfThisIsAProjectile(object)) {
		// relocate to another slot??
		CObject *newObject = (CObject*)CPool_New(Pools_ms_pObjectPool);
		assert(newObject);
		Object_Construct(newObject, ENT(object)->m_modelIndex, false);
		World_Remove((CEntity*)object);
		memcpy(newObject, object, CPool_GetMaxEntrySize(Pools_ms_pObjectPool));
		World_Add((CEntity*)newObject);
		ENT(object)->m_rwObject = nil;
		Entity_DestructEntity((CEntity*)object);
		CPool_Delete(Pools_ms_pObjectPool, object);
		ENT(newObject)->m_pFirstReference = nil;
	}
}

#define CopyFromBuf(buf, data) ReadSaveBuf(&(data), &(buf), sizeof(data));
#define CopyToBuf(buf, data) WriteSaveBuf(&(buf), &(data), sizeof(data));

void Pools_LoadVehiclePool(uint8* buf, uint32 size)
{
INITSAVEBUF
	int nNumCars, nNumBoats, nNumBikes;
	int i;
	ReadSaveBuf(&nNumCars, &buf, sizeof(nNumCars));
	ReadSaveBuf(&nNumBoats, &buf, sizeof(nNumBoats));
	ReadSaveBuf(&nNumBikes, &buf, sizeof(nNumBikes));
	for (i = 0; i < nNumCars + nNumBoats + nNumBikes; i++) {
		uint32 type;
		int16 model;
		int32 slot;
		CVehicle* pVehicle = nil;

		ReadSaveBuf(&type, &buf, sizeof(type));
		ReadSaveBuf(&model, &buf, sizeof(model));
		Streaming_RequestModel(model, STREAMFLAGS_DEPENDENCY);
		Streaming_LoadAllRequestedModels(false);
		ReadSaveBuf(&slot, &buf, sizeof(slot));
		// Restore the vehicle of the saved type into its saved slot
		if (type == VEHICLE_TYPE_BOAT) {
			pVehicle = (CVehicle*)CPool_NewAt(Pools_ms_pVehiclePool, slot);
			assert(pVehicle);
			Boat_ConstructInSlot(pVehicle, model, RANDOM_VEHICLE);
		} else if (type == VEHICLE_TYPE_CAR) {
			pVehicle = (CVehicle*)CPool_NewAt(Pools_ms_pVehiclePool, slot);
			assert(pVehicle);
			Automobile_Construct((CAutomobile*)pVehicle, model, RANDOM_VEHICLE);
		} else if (type == VEHICLE_TYPE_BIKE) {
			pVehicle = (CVehicle*)CPool_NewAt(Pools_ms_pVehiclePool, slot);
			assert(pVehicle);
			Bike_ConstructInSlot(pVehicle, model, RANDOM_VEHICLE);
		} else
			assert(0);
		--CarCtrl_NumRandomCars;
		Vehicle_LoadFromBuf(pVehicle, &buf);
		World_Add((CEntity*)pVehicle);
	}
VALIDATESAVEBUF(size)
}

// Whether a vehicle of the pool is saved, the same test for counting and writing
static bool
IsVehicleSaved(CVehicle *pVehicle)
{
	CVehicleData *veh = VEH(pVehicle);
	bool bHasPassenger = false;
	int j;
	for (j = 0; j < ARRAY_SIZE(veh->pPassengers); j++) {
		if (veh->pPassengers[j])
			bHasPassenger = true;
	}
#ifdef MISSION_REPLAY
	{
		bool bForceSaving = PED(World_Players[World_PlayerInFocus].m_pPed)->m_pMyVehicle == pVehicle && IsQuickSave;
#ifdef FIX_BUGS
		if ((!veh->pDriver && !bHasPassenger) || bForceSaving)
#else
		if (!veh->pDriver && !bHasPassenger)
#endif
			return (veh->m_vehType == VEHICLE_TYPE_CAR || veh->m_vehType == VEHICLE_TYPE_BOAT || veh->m_vehType == VEHICLE_TYPE_BIKE) &&
				(veh->VehicleCreatedBy == MISSION_VEHICLE || bForceSaving);
	}
#else
	if (!veh->pDriver && !bHasPassenger)
		return (veh->m_vehType == VEHICLE_TYPE_CAR || veh->m_vehType == VEHICLE_TYPE_BOAT || veh->m_vehType == VEHICLE_TYPE_BIKE) &&
			veh->VehicleCreatedBy == MISSION_VEHICLE;
#endif
	return false;
}

void Pools_SaveVehiclePool(uint8* buf, uint32* size)
{
INITSAVEBUF
	int nNumCars = 0;
	int nNumBoats = 0;
	int nNumBikes = 0;
	int nPoolSize = CPool_GetSize(Pools_GetVehiclePool());
	int i;
	for (i = 0; i < nPoolSize; i++) {
		CVehicle* pVehicle = (CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i);
		if (!pVehicle || !IsVehicleSaved(pVehicle))
			continue;
		if (VEH(pVehicle)->m_vehType == VEHICLE_TYPE_CAR)
			++nNumCars;
		if (VEH(pVehicle)->m_vehType == VEHICLE_TYPE_BOAT)
			++nNumBoats;
		if (VEH(pVehicle)->m_vehType == VEHICLE_TYPE_BIKE)
			++nNumBikes;
	}
	*size = nNumCars * (sizeof(uint32) + sizeof(int16) + sizeof(int32) + Pools_AutomobileSaveSize()) + sizeof(int) +
		nNumBoats * (sizeof(uint32) + sizeof(int16) + sizeof(int32) + Pools_BoatSaveSize()) + sizeof(int) +
		nNumBikes * (sizeof(uint32) + sizeof(int16) + sizeof(int32) + Pools_BikeSaveSize()) + sizeof(int);
	WriteSaveBuf(&buf, &nNumCars, sizeof(nNumCars));
	WriteSaveBuf(&buf, &nNumBoats, sizeof(nNumBoats));
	WriteSaveBuf(&buf, &nNumBikes, sizeof(nNumBikes));
	for (i = 0; i < nPoolSize; i++) {
		CVehicle* pVehicle = (CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i);
		int16 modelIndex;
		int32 ref;
		if (!pVehicle || !IsVehicleSaved(pVehicle))
			continue;
		WriteSaveBuf(&buf, &VEH(pVehicle)->m_vehType, sizeof(VEH(pVehicle)->m_vehType));
		modelIndex = ENT(pVehicle)->m_modelIndex;
		WriteSaveBuf(&buf, &modelIndex, sizeof(modelIndex));
		ref = Pools_GetVehicleRef(pVehicle);
		WriteSaveBuf(&buf, &ref, sizeof(ref));
		Vehicle_SaveToBuf(pVehicle, &buf);
	}
VALIDATESAVEBUF(*size)
}

void Pools_SaveObjectPool(uint8* buf, uint32* size)
{
INITSAVEBUF
	int nObjects = 0;
	int nPoolSize;
	int i;
	ProjectileInfo_RemoveAllProjectiles();
	Object_DeleteAllTempObjects();
	nPoolSize = CPool_GetSize(Pools_GetObjectPool());
	for (i = 0; i < nPoolSize; i++) {
		CObject* pObject = (CObject*)CPool_GetSlot(Pools_GetObjectPool(), i);
		if (!pObject)
			continue;
		if (OBJ(pObject)->ObjectCreatedBy == MISSION_OBJECT)
			++nObjects;
	}
	*size = nObjects * (sizeof(int16) + sizeof(int) + sizeof(CCompressedMatrixSaved) +
		sizeof(float) + sizeof(CCompressedMatrixSaved) + sizeof(int8) + 7 * sizeof(bool) + sizeof(int16) +
		+ sizeof(int8) * 2 + sizeof(float) + sizeof(int8) + sizeof(int8) +
		sizeof(uint32) + 2 * sizeof(uint32)) + sizeof(int);
	CopyToBuf(buf, nObjects);
	for (i = 0; i < nPoolSize; i++) {
		CObject* pObject = (CObject*)CPool_GetSlot(Pools_GetObjectPool(), i);
		CObjectState *obj;
		if (!pObject)
			continue;
		obj = OBJ(pObject);
		if (obj->ObjectCreatedBy == MISSION_OBJECT) {
			bool bIsPickup = obj->bIsPickup;
			bool bPickupObjWithMessage = obj->bPickupObjWithMessage;
			bool bOutOfStock = obj->bOutOfStock;
			bool bGlassCracked = obj->bGlassCracked;
			bool bGlassBroken = obj->bGlassBroken;
			bool bHasBeenDamaged = obj->bHasBeenDamaged;
			bool bUseVehicleColours = obj->bUseVehicleColours;
			CCompressedMatrixSaved tmp; // rouz edit (Claude): the 24 byte layout saves use
			int32 ref;
			CopyToBuf(buf, ENT(pObject)->m_modelIndex);
			ref = Pools_GetObjectRef(pObject);
			CopyToBuf(buf, ref);
			memset(&tmp, 0, sizeof(tmp)); // rouz edit (Claude)
			CompressedMatrix_CompressFromFullMatrix(&tmp.m, MAT(pObject));
			CopyToBuf(buf, tmp);
			CopyToBuf(buf, obj->m_fUprootLimit);
			CompressedMatrix_CompressFromFullMatrix(&tmp.m, (CMatrix*)&obj->m_objectMatrix);
			CopyToBuf(buf, tmp);
			CopyToBuf(buf, obj->ObjectCreatedBy);
			CopyToBuf(buf, bIsPickup);
			CopyToBuf(buf, bPickupObjWithMessage);
			CopyToBuf(buf, bOutOfStock);
			CopyToBuf(buf, bGlassCracked);
			CopyToBuf(buf, bGlassBroken);
			CopyToBuf(buf, bHasBeenDamaged);
			CopyToBuf(buf, bUseVehicleColours);
			CopyToBuf(buf, obj->m_nCostValue);
			CopyToBuf(buf, obj->m_nBonusValue);
			SkipSaveBuf(&buf, 1);
			CopyToBuf(buf, obj->m_fCollisionDamageMultiplier);
			CopyToBuf(buf, obj->m_nCollisionDamageEffect);
			CopyToBuf(buf, obj->m_nSpecialCollisionResponseCases);
			CopyToBuf(buf, obj->m_nEndOfLifeTime);
			Entity_SaveEntityFlags((CEntity*)pObject, &buf);
		}
	}
VALIDATESAVEBUF(*size)
}

// A zeroed matrix that owns nothing, for decompressing into
static void
InitTempMatrix(CMatrix *m)
{
	memset(m, 0, sizeof(*m));
	m->m_attachment = nil;
	m->m_hasRwMatrix = false;
}

void Pools_LoadObjectPool(uint8* buf, uint32 size)
{
INITSAVEBUF
	int nObjects;
	int i;
	CopyFromBuf(buf, nObjects);
	for (i = 0; i < nObjects; i++) {
		int16 mi;
		int ref;
		// The saved fields are read into a scratch state, as the original read them into a scratch CObject
		CObjectState st;
		CMatrix matrix, objectMatrix;
		CCompressedMatrixSaved tmp; // rouz edit (Claude): the 24 byte layout saves use
		int8 bitFlag;
		CObject* pObject;
		CObjectState *obj;
		memset(&st, 0, sizeof(st));
		InitTempMatrix(&matrix);
		InitTempMatrix(&objectMatrix);
		CopyFromBuf(buf, mi);
		CopyFromBuf(buf, ref);
		CopyFromBuf(buf, tmp);
		CompressedMatrix_DecompressIntoFullMatrix(&tmp.m, &matrix);
		CopyFromBuf(buf, st.m_fUprootLimit);
		CopyFromBuf(buf, tmp);
		CompressedMatrix_DecompressIntoFullMatrix(&tmp.m, &objectMatrix);
		CopyFromBuf(buf, st.ObjectCreatedBy);
		CopyFromBuf(buf, bitFlag);
		st.bIsPickup = bitFlag;
		CopyFromBuf(buf, bitFlag);
		st.bPickupObjWithMessage = bitFlag;
		CopyFromBuf(buf, bitFlag);
		st.bOutOfStock = bitFlag;
		CopyFromBuf(buf, bitFlag);
		st.bGlassCracked = bitFlag;
		CopyFromBuf(buf, bitFlag);
		st.bGlassBroken = bitFlag;
		CopyFromBuf(buf, bitFlag);
		st.bHasBeenDamaged = bitFlag;
		CopyFromBuf(buf, bitFlag);
		st.bUseVehicleColours = bitFlag;
		CopyFromBuf(buf, st.m_nCostValue);
		CopyFromBuf(buf, st.m_nBonusValue);
		SkipSaveBuf(&buf, 1);
		CopyFromBuf(buf, st.m_fCollisionDamageMultiplier);
		CopyFromBuf(buf, st.m_nCollisionDamageEffect);
		CopyFromBuf(buf, st.m_nSpecialCollisionResponseCases);
		CopyFromBuf(buf, st.m_nEndOfLifeTime);
		if (CPool_GetSlot(Pools_GetObjectPool(), ref >> 8))
			Population_ConvertToDummyObject((CObject*)CPool_GetSlot(Pools_GetObjectPool(), ref >> 8));
		// Restore the object into its saved slot
		pObject = (CObject*)CPool_NewAt(Pools_GetObjectPool(), ref);
		assert(pObject);
		Object_Construct(pObject, mi, false);
		Matrix_Assign(MAT(pObject), &matrix);
		Entity_LoadEntityFlags((CEntity*)pObject, &buf);
		obj = OBJ(pObject);
		obj->m_fUprootLimit = st.m_fUprootLimit;
		Matrix_Assign((CMatrix*)&obj->m_objectMatrix, &objectMatrix);
		obj->ObjectCreatedBy = st.ObjectCreatedBy;
		obj->bIsPickup = st.bIsPickup;
		obj->bPickupObjWithMessage = st.bPickupObjWithMessage;
		obj->bOutOfStock = st.bOutOfStock;
		obj->bGlassCracked = st.bGlassCracked;
		obj->bGlassBroken = st.bGlassBroken;
		obj->bHasBeenDamaged = st.bHasBeenDamaged;
		obj->bUseVehicleColours = st.bUseVehicleColours;
		obj->m_fCollisionDamageMultiplier = st.m_fCollisionDamageMultiplier;
		obj->m_nCollisionDamageEffect = st.m_nCollisionDamageEffect;
		obj->m_nSpecialCollisionResponseCases = st.m_nSpecialCollisionResponseCases;
		obj->m_nEndOfLifeTime = st.m_nEndOfLifeTime;
		ENT(pObject)->bHasCollided = false;
		obj->m_nCostValue = st.m_nCostValue;
		obj->m_nBonusValue = st.m_nBonusValue;
		World_Add((CEntity*)pObject);
		Matrix_Destruct(&matrix);
		Matrix_Destruct(&objectMatrix);
	}
VALIDATESAVEBUF(size)
}

// Whether a ped of the pool is saved, the same test for counting and writing
static bool
IsPedSaved(CPed *pPed)
{
#ifdef MISSION_REPLAY
	return (!PED(pPed)->bInVehicle || (pPed == (CPed*)World_Players[World_PlayerInFocus].m_pPed && IsQuickSave)) && PED(pPed)->m_nPedType == PEDTYPE_PLAYER1;
#else
	return !PED(pPed)->bInVehicle && PED(pPed)->m_nPedType == PEDTYPE_PLAYER1;
#endif
}

void Pools_SavePedPool(uint8* buf, uint32* size)
{
INITSAVEBUF
	int nNumPeds = 0;
	int nPoolSize = CPool_GetSize(Pools_GetPedPool());
	int i;
	for (i = 0; i < nPoolSize; i++) {
		CPed* pPed = (CPed*)CPool_GetSlot(Pools_GetPedPool(), i);
		if (!pPed)
			continue;
		if (IsPedSaved(pPed))
			nNumPeds++;
	}
	*size = sizeof(int) + nNumPeds * (sizeof(uint32) + sizeof(int16) + sizeof(int) + Pools_PlayerPedSaveSize() +
		sizeof(Wanted_MaximumWantedLevel) + sizeof(Wanted_nMaximumWantedLevel) + MAX_MODEL_NAME);
	CopyToBuf(buf, nNumPeds);
	for (i = 0; i < nPoolSize; i++) {
		CPed* pPed = (CPed*)CPool_GetSlot(Pools_GetPedPool(), i);
		if (!pPed)
			continue;
		if (IsPedSaved(pPed)) {
			int32 ref;
			CopyToBuf(buf, PED(pPed)->m_nPedType);
			CopyToBuf(buf, ENT(pPed)->m_modelIndex);
			ref = Pools_GetPedRef(pPed);
			CopyToBuf(buf, ref);
			Ped_SaveToBuf(pPed, &buf);
			CopyToBuf(buf, Wanted_MaximumWantedLevel);
			CopyToBuf(buf, Wanted_nMaximumWantedLevel);
			memcpy(buf, ModelRegistry_Name(ModelRegistry_Get(ENT(pPed)->m_modelIndex)), MAX_MODEL_NAME);
			SkipSaveBuf(&buf, MAX_MODEL_NAME);
		}
	}
VALIDATESAVEBUF(*size);
}

void Pools_LoadPedPool(uint8* buf, uint32 size)
{
INITSAVEBUF
	int nPeds;
	int i;
	CopyFromBuf(buf, nPeds);
	for (i = 0; i < nPeds; i++) {
		uint32 pedtype;
		int16 model;
		int ref;
		CPed* pPed = nil;
		char name[MAX_MODEL_NAME];

		CopyFromBuf(buf, pedtype);
		CopyFromBuf(buf, model);
		CopyFromBuf(buf, ref);
		// Unfortunate hack: player model is stored after ped structure.
		// It could be avoided by just using "player" because in practice it is always true.
		memcpy(name, buf + Pools_PlayerPedSaveSize() + 2 * sizeof(int32), MAX_MODEL_NAME);
		Streaming_RequestSpecialModel(model, name, STREAMFLAGS_DONT_REMOVE);
		Streaming_LoadAllRequestedModels(false);

		if (pedtype == PEDTYPE_PLAYER1) {
			// Restore the player ped into its saved slot
			pPed = (CPed*)CPool_NewAt(Pools_GetPedPool(), ref);
			assert(pPed);
			PlayerPed_ConstructInSlot(pPed);
		} else
			assert(0);

		Ped_LoadFromBuf(pPed, &buf);
		if (pedtype == PEDTYPE_PLAYER1) {
			CopyFromBuf(buf, Wanted_MaximumWantedLevel);
			CopyFromBuf(buf, Wanted_nMaximumWantedLevel);
			SkipSaveBuf(&buf, MAX_MODEL_NAME);
		}

		if (pedtype == PEDTYPE_PLAYER1) {
			PED(pPed)->m_wepAccuracy = 100;
			World_Players[0].m_pPed = (CPlayerPed*)pPed;
		}
		World_Add((CEntity*)pPed);
	}
VALIDATESAVEBUF(size)
}

#undef CopyFromBuf
#undef CopyToBuf

CPool *CPools_GetPedPool(void) { return Pools_GetPedPool(); }
CPool *CPools_GetVehiclePool(void) { return Pools_GetVehiclePool(); }
CPool *CPools_GetObjectPool(void) { return Pools_GetObjectPool(); }
CPool *CPools_GetPtrNodePool(void) { return Pools_GetPtrNodePool(); }
CPool *CPools_GetEntryInfoNodePool(void) { return Pools_GetEntryInfoNodePool(); }
