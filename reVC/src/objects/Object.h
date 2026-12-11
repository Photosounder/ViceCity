#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CEntity CEntity;
typedef struct CObjectState CObjectState;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CObject CObject;
#endif // rouz edit (Claude)

#include "Physical.h"
#include "ObjectState.h"
#include "ObjectLogic.h" // rouz edit (Claude)

enum CollisionDamageEffect
{
	DAMAGE_EFFECT_NONE,
	DAMAGE_EFFECT_CHANGE_MODEL,
	DAMAGE_EFFECT_SPLIT_MODEL,
	DAMAGE_EFFECT_SMASH_AND_DAMAGE_TRAFFICLIGHTS,

	DAMAGE_EFFECT_SMASH_COMPLETELY = 20,
	DAMAGE_EFFECT_CHANGE_THEN_SMASH,

	DAMAGE_EFFECT_SMASH_CARDBOARD_COMPLETELY = 50,
	DAMAGE_EFFECT_SMASH_YELLOW_TARGET_COMPLETELY = 51,

	DAMAGE_EFFECT_SMASH_WOODENBOX_COMPLETELY = 60,
	DAMAGE_EFFECT_SMASH_TRAFFICCONE_COMPLETELY = 70,
	DAMAGE_EFFECT_SMASH_BARPOST_COMPLETELY = 80,

	DAMAGE_EFFECT_SMASH_NEWSTANDNEW1 = 91,
	DAMAGE_EFFECT_SMASH_NEWSTANDNEW2 = 92,
	DAMAGE_EFFECT_SMASH_NEWSTANDNEW3 = 93,
	DAMAGE_EFFECT_SMASH_NEWSTANDNEW4 = 94,
	DAMAGE_EFFECT_SMASH_NEWSTANDNEW5 = 95,

	DAMAGE_EFFECT_SMASH_BLACKBAG = 100,
	DAMAGE_EFFECT_SMASH_VEGPALM = 110,
	DAMAGE_EFFECT_BURST_BEACHBALL = 120,
	DAMAGE_EFFECT_SMASH_BEACHLOUNGE_WOOD = 131,
	DAMAGE_EFFECT_SMASH_BEACHLOUNGE_TOWEL = 132,
};
#ifndef __cplusplus // rouz edit (Claude)
typedef enum CollisionDamageEffect CollisionDamageEffect;
#endif // rouz edit (Claude)

//+ rouz edit (Claude)
// CObject's own implementations, in Object.c
#ifdef __cplusplus
class CObject;
extern "C" {
#endif
extern int16 Object_nNoTempObjects;
extern float Object_fDistToNearestTree;
void Object_ConstructModel(CEntity *object, int32 mi, bool createRW);
void Object_ConstructFromDummy(CEntity *object, CEntity *dummy);
void Object_DestructBody(CEntity *object);
void Object_TeleportImpl(CEntity *object, const CVector *pos);
bool Object_SetupLightingImpl(CEntity *object);
void Object_RemoveLightingImpl(CEntity *object, bool reset);
void Object_RefModelInfo(CEntity *object, int32 modelId);
void Object_ProcessControlImpl(CEntity *object);
void Object_ObjectDamage(CObject *object, float amount);
void Object_RenderImpl(CEntity *object);
void Object_Init(CEntity *object);
void Object_DeleteAllMissionObjects(void);
void Object_DeleteAllTempObjects(void);
void Object_DeleteAllTempObjectsInArea(const CVector *point, float fRadius);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude)
class CVehicle;
class CDummyObject;

class CObject : public CPhysical, public CObjectState
{
public:

	//+ rouz edit (Claude)
	CObject(void) { m_entClass = ENTCLASS_OBJECT; Object_InitFields((CObjectStruct*)this); }
	CObject(int32 mi, bool createRW) { m_entClass = ENTCLASS_OBJECT; Object_ConstructModel(this, mi, createRW); }
	CObject(CDummyObject *dummy) { m_entClass = ENTCLASS_OBJECT; Object_ConstructFromDummy(this, (CEntity*)dummy); }
	~CObject(void) { m_entClass = ENTCLASS_OBJECT; Object_DestructBody(this); }

	void ProcessControl_Impl(void) { Object_ProcessControlImpl(this); } // rouz edit (Claude)
	void Teleport_Impl(CVector vecPos) { Object_TeleportImpl(this, &vecPos); }
	void Render_Impl(void) { Object_RenderImpl(this); } // rouz edit (Claude)
	bool SetupLighting_Impl(void) { return Object_SetupLightingImpl(this); }
	void RemoveLighting_Impl(bool reset) { Object_RemoveLightingImpl(this, reset); }

	void ObjectDamage(float amount) { Object_ObjectDamage(this, amount); } // rouz edit (Claude)
	void RefModelInfo(int32 modelId) { Object_RefModelInfo(this, modelId); }
	void Init(void) { Object_Init(this); }
	bool CanBeDeleted(void) { return Object_CanBeDeleted(this); }

	static void DeleteAllMissionObjects() { Object_DeleteAllMissionObjects(); }
	static void DeleteAllTempObjects() { Object_DeleteAllTempObjects(); }
	static void DeleteAllTempObjectsInArea(CVector point, float fRadius) { Object_DeleteAllTempObjectsInArea(&point, fRadius); }
	//- rouz edit (Claude)
};
#endif // rouz edit (Claude)

bool IsObjectPointerValid(CObject* pObject);

//+ rouz edit (Claude)
// C entry points: an object as its entity pointer, and its object state
#ifdef __cplusplus
extern "C" {
#endif
CEntity *Object_AsEntity(CObject *object);
CObject *Object_FromEntity(CEntity *entity);
CObjectState *Object_GetState(CObject *object);
void Object_Construct(CObject *object, int32 modelId, bool createRW);
void Object_ConstructDefault(CObject *object); // rouz edit (Claude): in EntityDispatch.cpp
void Object_ConstructModelInSlot(CObject *object, int32 mi, bool createRW); // rouz edit (Claude): in EntityDispatch.cpp, runs the whole C++ constructor
void Object_Destruct(CObject *object);
int16 *Object_GetNumTempObjectsPtr(void);
void Object_ObjectDamage(CObject *object, float amount);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
