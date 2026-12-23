//+ rouz edit (Claude)
#pragma once
#include <stdint.h>
#include <stdbool.h>

typedef struct CObjectInfo
{
	float m_fMass;
	float m_fTurnMass;
	float m_fAirResistance;
	float m_fElasticity;
	float m_fBuoyancy;
	float m_fUprootLimit;
	float m_fCollisionDamageMultiplier;
	uint8_t m_nCollisionDamageEffect;
	uint8_t m_nSpecialCollisionResponseCases;
	bool m_bCameraToAvoidThisObject;
} CObjectInfo;

void ObjectData_Initialise(const char *filename);
const CObjectInfo *ObjectData_Info(int id);
// Native model access used by the C reader
void ObjectData_BackendSetModelObjectID(void *model, int16_t id);
int16_t ObjectData_BackendGetModelObjectID(int32_t modelId);
//+ rouz edit (Claude)
typedef struct CObject CObject;
// Copy the object info of a model into the physics and object state of an object
void ObjectData_SetObjectData(int32_t modelId, CObject *object);
//- rouz edit (Claude)
//- rouz edit (Claude)
