//+ rouz edit (Claude)
#include "common.h"
#include <stddef.h>
#include "BaseModelInfo.h"
#include "TxdStore.h"
#include "ColModel.h"
#include "Pools.h"
#include "SimpleModelInfo.h"
#include "WeaponModelInfo.h"
#include "ClumpModelInfo.h"
#include "PedModelInfo.h"
#include "VehicleModelInfo.h"

void BaseModelInfo_Init(CBaseModelInfoData *self, int type)
{
	// Start with no collision model, effects, object, references or texture slot
	self->m_colModel = NULL;
	self->m_2dEffectsID = -1;
	self->m_objectId = -1;
	self->m_refCount = 0;
	self->m_txdSlot = -1;
	self->m_type = (uint8_t)type;
	self->m_num2dEffects = 0;
	self->m_bOwnsColModel = false;
}

void BaseModelInfo_ResetAfterShutdown(CBaseModelInfoData *self)
{
	// Forget the texture slot and object after a shutdown
	self->m_txdSlot = -1;
	self->m_objectId = -1;
}

void BaseModelInfo_AddRef(CBaseModelInfoData *self)
{
	// Count the reference and keep the texture dictionary loaded
	self->m_refCount++;
	BaseModelInfo_AddTexDictionaryRef(self);
}

void BaseModelInfo_RemoveRef(CBaseModelInfoData *self)
{
	// Drop the reference and release the texture dictionary
	self->m_refCount--;
	BaseModelInfo_RemoveTexDictionaryRef(self);
}

void BaseModelInfo_SetTexDictionary(CBaseModelInfoData *self, const char *name)
{
	// Find or create the texture slot for this name
	int slot = TxdStore_FindTxdSlot(name);
	if (slot == -1)
		slot = TxdStore_AddTxdSlot(name);
	self->m_txdSlot = (int16_t)slot;
}

void BaseModelInfo_AddTexDictionaryRef(CBaseModelInfoData *self)
{
	// Add a reference to the model's texture slot
	TxdStore_AddRef(self->m_txdSlot);
}

void BaseModelInfo_RemoveTexDictionaryRef(CBaseModelInfoData *self)
{
	// Remove a reference from the model's texture slot
	TxdStore_RemoveRef(self->m_txdSlot);
}

void BaseModelInfo_DeleteCollisionModel(CBaseModelInfoData *self)
{
	// Destroy an owned collision model and return it to its pool
	if(self->m_colModel && self->m_bOwnsColModel){
		ColModel_Destroy((CColModel*)self->m_colModel);
		CPool_Delete(Pools_GetColModelPool(), self->m_colModel);
		self->m_colModel = NULL;
	}
}

int16_t *ModelRegistry_EffectId(void *model)
{
	return &((CBaseModelInfoData*)model)->m_2dEffectsID;
}

uint8_t *ModelRegistry_EffectCount(void *model)
{
	return &((CBaseModelInfoData*)model)->m_num2dEffects;
}

CBaseModelInfoData *ModelInfo_GetData(void *model)
{
	return (CBaseModelInfoData*)model;
}

// Model info dispatch on m_type, replacing the vtable of CBaseModelInfo

void ModelInfo_Shutdown(void *model)
{
	CBaseModelInfoData *self = (CBaseModelInfoData*)model;
	BaseModelInfo_DeleteCollisionModel(self);
	ModelInfo_DeleteRwObject(model);
	// Reset the model effect range through the C policy
	ModelRegistry_ResetEffects(model);
	BaseModelInfo_ResetAfterShutdown(self);
}

void ModelInfo_DeleteRwObject(void *model)
{
	switch(((CBaseModelInfoData*)model)->m_type){
	case MITYPE_SIMPLE: case MITYPE_TIME: case MITYPE_WEAPON: SimpleModelInfo_DeleteRwObject((SimpleModelInfoC*)model); break;
	case MITYPE_PED: PedModelInfo_DeleteRwObject((PedModelInfoC*)model); break;
	case MITYPE_VEHICLE: VehicleModelInfo_DeleteRwObject((VehicleModelInfoC*)model); break;
	default: ClumpModelInfo_DeleteRwObject((ClumpModelInfoC*)model); break;
	}
}

void *ModelInfo_CreateInstance(void *model)
{
	switch(((CBaseModelInfoData*)model)->m_type){
	case MITYPE_SIMPLE: case MITYPE_TIME: case MITYPE_WEAPON: return SimpleModelInfo_CreateInstance((SimpleModelInfoC*)model);
	case MITYPE_VEHICLE: return VehicleModelInfo_CreateInstance((VehicleModelInfoC*)model);
	default: return ClumpModelInfo_CreateInstance((ClumpModelInfoC*)model);
	}
}

void *ModelInfo_CreateInstanceMatrix(void *model, RwMatrix *m)
{
	switch(((CBaseModelInfoData*)model)->m_type){
	case MITYPE_SIMPLE: case MITYPE_TIME: case MITYPE_WEAPON: return SimpleModelInfo_CreateInstanceMatrix((SimpleModelInfoC*)model, m);
	default: return ClumpModelInfo_CreateInstanceMatrix((ClumpModelInfoC*)model, m);
	}
}

void *ModelInfo_GetRwObject(void *model)
{
	switch(((CBaseModelInfoData*)model)->m_type){
	case MITYPE_SIMPLE: case MITYPE_TIME: case MITYPE_WEAPON: return (void*)((SimpleModelInfoC*)model)->simple.m_atomics[0];
	default: return ((ClumpModelInfoC*)model)->m_clump;
	}
}

// The animation file of a model info, NULL for simple and time models
static ModelAnimFile *AnimFileOf(void *model)
{
	switch(((CBaseModelInfoData*)model)->m_type){
	case MITYPE_SIMPLE: case MITYPE_TIME: return NULL;
	case MITYPE_WEAPON: return &((WeaponModelInfoC*)model)->m_animFile;
	case MITYPE_VEHICLE: return &((VehicleModelInfoC*)model)->m_animFile;
	default: return &((ClumpModelInfoC*)model)->m_animFile;
	}
}

void ModelInfo_SetAnimFile(void *model, const char *file)
{
	ModelAnimFile *af = AnimFileOf(model);
	if(af)
		ModelAnimFile_Set(af, file);
}

void ModelInfo_ConvertAnimFileIndex(void *model)
{
	ModelAnimFile *af = AnimFileOf(model);
	if(af)
		ModelAnimFile_Convert(af);
}

int ModelInfo_GetAnimFileIndex(void *model)
{
	ModelAnimFile *af = AnimFileOf(model);
	return af ? af->index : -1;
}

void ModelInfo_SetClump(void *model, RpClump *clump)
{
	switch(((CBaseModelInfoData*)model)->m_type){
	case MITYPE_PED: PedModelInfo_SetClump((PedModelInfoC*)model, clump); break;
	case MITYPE_VEHICLE: VehicleModelInfo_SetClump((VehicleModelInfoC*)model, clump); break;
	default: ClumpModelInfo_SetClump((ClumpModelInfoC*)model, clump); break;
	}
}

void ModelInfo_SetAtomic(void *model, int n, RpAtomic *atomic)
{
	switch(((CBaseModelInfoData*)model)->m_type){
	case MITYPE_WEAPON: WeaponModelInfo_SetAtomic((WeaponModelInfoC*)model, n, atomic); break;
	default: SimpleModelInfo_SetAtomic((SimpleModelInfoC*)model, n, atomic); break;
	}
}
//- rouz edit (Claude)
