//+ rouz edit (Claude)
// The model info stores and their backend, formerly ModelInfo.cpp
#include "common.h"
#include <string.h>
#include "General.h"
#include "TempColModels.h"
#include "2dEffect.h"
#include "ModelIndices.h"
#include "SimpleModelInfo.h"
#include "TimeModelInfo.h"
#include "WeaponModelInfo.h"
#include "ClumpModelInfo.h"
#include "PedModelInfo.h"
#include "VehicleModelInfo.h"
#include "ModelRegistry.h"
#include "ModelRegistry_backend.h"
#include "TimeModel_backend.h"

static SimpleModelInfoC simpleModelEntries[SIMPLEMODELSIZE];
static CStore simpleModelStore = { 0, simpleModelEntries, sizeof(SimpleModelInfoC), SIMPLEMODELSIZE };
static TimeModelInfoC timeModelEntries[TIMEMODELSIZE];
static CStore timeModelStore = { 0, timeModelEntries, sizeof(TimeModelInfoC), TIMEMODELSIZE };
static WeaponModelInfoC weaponModelEntries[WEAPONMODELSIZE];
static CStore weaponModelStore = { 0, weaponModelEntries, sizeof(WeaponModelInfoC), WEAPONMODELSIZE };
static ClumpModelInfoC clumpModelEntries[CLUMPMODELSIZE];
static CStore clumpModelStore = { 0, clumpModelEntries, sizeof(ClumpModelInfoC), CLUMPMODELSIZE };
static PedModelInfoC pedModelEntries[PEDMODELSIZE];
static CStore pedModelStore = { 0, pedModelEntries, sizeof(PedModelInfoC), PEDMODELSIZE };
static VehicleModelInfoC vehicleModelEntries[VEHICLEMODELSIZE];
static CStore vehicleModelStore = { 0, vehicleModelEntries, sizeof(VehicleModelInfoC), VEHICLEMODELSIZE };

// Run the constructors the C++ static arrays used to run, once
static void
ConstructStores(void)
{
	static bool constructed;
	int i;

	if(constructed)
		return;
	constructed = true;

	// Simple and time models
	for(i = 0; i < SIMPLEMODELSIZE; i++)
		BaseModelInfo_Init(&simpleModelEntries[i].base, MITYPE_SIMPLE);
	for(i = 0; i < TIMEMODELSIZE; i++){
		BaseModelInfo_Init(&timeModelEntries[i].simple.base, MITYPE_TIME);
		TimeModelData_Init(&timeModelEntries[i].m_timeData);
	}

	// Weapon models
	for(i = 0; i < WEAPONMODELSIZE; i++){
		BaseModelInfo_Init(&weaponModelEntries[i].simple.base, MITYPE_WEAPON);
		weaponModelEntries[i].m_animFile.index = -1;
	}

	// Clump, ped and vehicle models
	for(i = 0; i < CLUMPMODELSIZE; i++){
		BaseModelInfo_Init(&clumpModelEntries[i].base, MITYPE_CLUMP);
		clumpModelEntries[i].m_animFile.index = -1;
	}
	for(i = 0; i < PEDMODELSIZE; i++){
		BaseModelInfo_Init(&pedModelEntries[i].clump.base, MITYPE_PED);
		pedModelEntries[i].clump.m_animFile.index = -1;
		pedModelEntries[i].m_hitColModel = NULL;
	}
	for(i = 0; i < VEHICLEMODELSIZE; i++){
		BaseModelInfo_Init(&vehicleModelEntries[i].clump.base, MITYPE_VEHICLE);
		vehicleModelEntries[i].clump.m_animFile.index = -1;
		VehicleModelInfo_Init(&vehicleModelEntries[i]);
	}
}

void ModelRegistry_BackendLogStores(void)
{
	// Preserve the original store-size diagnostics
	debug("sizeof SimpleModelStore %d\n", (int)sizeof(simpleModelEntries));
	debug("sizeof TimeModelStore %d\n", (int)sizeof(timeModelEntries));
	debug("sizeof WeaponModelStore %d\n", (int)sizeof(weaponModelEntries));
	debug("sizeof ClumpModelStore %d\n", (int)sizeof(clumpModelEntries));
	debug("sizeof VehicleModelStore %d\n", (int)sizeof(vehicleModelEntries));
	debug("sizeof PedModelStore %d\n", (int)sizeof(pedModelEntries));
	debug("sizeof 2deffectsModelStore %d\n", (int)(sizeof(C2dEffect)*TWODFXSIZE));
}

void ModelRegistry_BackendSetBuiltinCollision(void *model, int kind)
{
	// Assign the matching original temporary collision model
	CColModel *models[] = { &TempColModels_ms_colModelDoor1, &TempColModels_ms_colModelBumper1,
		&TempColModels_ms_colModelPanel1, &TempColModels_ms_colModelBonnet1,
		&TempColModels_ms_colModelBoot1, &TempColModels_ms_colModelWheel1,
		&TempColModels_ms_colModelBodyPart1, &TempColModels_ms_colModelBodyPart2 };
	CBaseModelInfoData *base = (CBaseModelInfoData*)model;
	base->m_colModel = models[kind];
	base->m_bOwnsColModel = false;
}

void ModelRegistry_BackendSetBuiltinTexture(void *model)
{
	// Assign the original generic texture dictionary
	BaseModelInfo_SetTexDictionary((CBaseModelInfoData*)model, "generic");
}

void ModelRegistry_BackendSetBuiltinGeometry(void *model)
{
	// Preserve the built-in atomic count and draw distance
	SimpleModelInfoC *simple = (SimpleModelInfoC*)model;
	simple->simple.m_numAtomics = 1;
	simple->simple.m_lodDistances[0] = 80.0f;
}

CStore *ModelRegistry_BackendStore(int kind)
{
	ConstructStores();
	// Resolve each original native store without changing its ownership
	switch(kind){
	case MODEL_STORE_SIMPLE: return &simpleModelStore;
	case MODEL_STORE_TIME: return &timeModelStore;
	case MODEL_STORE_WEAPON: return &weaponModelStore;
	case MODEL_STORE_CLUMP: return &clumpModelStore;
	case MODEL_STORE_VEHICLE: return &vehicleModelStore;
	case MODEL_STORE_PED: return &pedModelStore;
	default: return ModelRegistry_EffectsStore();
	}
}

void ModelRegistry_BackendShutdownEntry(int kind, void *entry)
{
	// Every model kind shuts down through the m_type dispatch
	if(kind >= MODEL_STORE_SIMPLE && kind <= MODEL_STORE_PED)
		ModelInfo_Shutdown(entry);
}

void ModelRegistry_BackendPublish(int id, int kind, void *entry)
{
	// The model info data is at the start of every entry
	ModelRegistry_Set(id, entry);
}

void ModelRegistry_BackendInitEntry(int kind, void *entry)
{
	// Apply the original per-type initialization after publishing the entry
	switch(kind){
	case MODEL_STORE_SIMPLE: SimpleModelInfo_Init((SimpleModelInfoC*)entry); break;
	case MODEL_STORE_TIME: SimpleModelInfo_Init((SimpleModelInfoC*)entry); break;
	case MODEL_STORE_WEAPON: WeaponModelInfo_Init((WeaponModelInfoC*)entry); break;
	case MODEL_STORE_CLUMP: ((ClumpModelInfoC*)entry)->m_clump = NULL; break;
	case MODEL_STORE_PED: ((PedModelInfoC*)entry)->clump.m_clump = NULL; break;
	case MODEL_STORE_VEHICLE: {
		// Reset only the vehicle fields initialized by the original allocator
		VehicleModelInfoC *model = (VehicleModelInfoC*)entry;
		model->clump.m_clump = NULL;
		model->m_vehicleType = -1;
		model->m_wheelId = -1;
		model->m_materials1[0] = NULL;
		model->m_materials2[0] = NULL;
		model->m_bikeSteerAngle = 999.99f;
		break;
	}
	}
}

const char *ModelRegistry_Name(void *model)
{
	return ((CBaseModelInfoData*)model)->m_name;
}

void *ModelRegistry_Collision(void *model)
{
	return ((CBaseModelInfoData*)model)->m_colModel;
}

int ModelRegistry_Type(void *model)
{
	return ((CBaseModelInfoData*)model)->m_type;
}

int ModelRegistry_BackendVehicleType(void *model)
{
	return ((VehicleModelInfoC*)model)->m_vehicleType;
}

// Formerly TimeModelInfo.cpp
TimeModelData *
TimeModel_BackendData(void *model)
{
	return &((TimeModelInfoC*)model)->m_timeData;
}
//- rouz edit (Claude)
