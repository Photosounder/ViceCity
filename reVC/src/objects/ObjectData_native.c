//+ rouz edit (Claude)
// Model info access and object setup for the object data, formerly ObjectData_native.cpp
#include "common.h"
#include "ModelRegistry.h"
#include "BaseModelInfo.h"
#include "Entity.h"
#include "Physical.h"
#include "ObjectState.h"
#include "Object.h"
#include "ObjectData.h"

void ObjectData_BackendSetModelObjectID(void *model, int16_t id)
{
	// Set the object info index on the native model info
	ModelInfo_GetData(model)->m_objectId = id;
}
int16_t ObjectData_BackendGetModelObjectID(int32_t modelId)
{
	// Read the object info index of the native model info
	return ModelInfo_GetData(ModelRegistry_Get(modelId))->m_objectId;
}
void ObjectData_SetObjectData(int32_t modelId, CObject *object)
{
	const CObjectInfo *objinfo;
	CEntity *entity;
	CPhysicalData *physical;
	CObjectState *state;

	if(ObjectData_BackendGetModelObjectID(modelId) == -1)
		return;
	objinfo = ObjectData_Info(ObjectData_BackendGetModelObjectID(modelId));
	entity = Object_AsEntity(object);
	physical = Physical_GetData(entity);
	state = Object_GetState(object);

	// Copy the object info in the original order
	physical->m_fMass = objinfo->m_fMass;
	physical->m_fTurnMass = objinfo->m_fTurnMass;
	physical->m_fAirResistance = objinfo->m_fAirResistance;
	physical->m_fElasticity = objinfo->m_fElasticity;
	physical->m_fBuoyancy = objinfo->m_fBuoyancy;
	state->m_fUprootLimit = objinfo->m_fUprootLimit;
	state->m_fCollisionDamageMultiplier = objinfo->m_fCollisionDamageMultiplier;
	state->m_nCollisionDamageEffect = objinfo->m_nCollisionDamageEffect;
	state->m_nSpecialCollisionResponseCases = objinfo->m_nSpecialCollisionResponseCases;
	state->m_bCameraToAvoidThisObject = objinfo->m_bCameraToAvoidThisObject;

	// Objects heavy enough to be immovable
	if(physical->m_fMass >= 99998.0f){
		physical->bInfiniteMass = true;
		physical->m_phy_flagA08 = true;
		physical->bAffectedByGravity = false;
		Entity_GetData(entity)->bExplosionProof = true;
	}
}
//- rouz edit (Claude)
