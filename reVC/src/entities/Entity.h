//+ rouz edit (ChatGPT)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CEntity CEntity;
#endif // rouz edit (Claude)

#include "ModelInfo.h"
#include "Placeable.h"
#include "EntityData.h"
#include "EntityLogic.h"

struct CReference;
struct CPtrList;
typedef struct CAnimBlendAssociation CAnimBlendAssociation; // rouz edit (Claude)

#include "EntityTypes.h"

#include "EntityStatus.h"

//+ rouz edit (Claude)
// CEntity's own implementations, in Entity.c
#ifdef __cplusplus
class CEntity;
extern "C" {
#endif
extern int gBuildings;
void Entity_SetModelIndexImpl(CEntity *entity, uint32 id);
void Entity_SetModelIndexNoCreateImpl(CEntity *entity, uint32 id);
void Entity_CreateRwObjectImpl(CEntity *entity);
void Entity_DeleteRwObjectImpl(CEntity *entity);
void Entity_AttachToRwObjectImpl(CEntity *entity, void *obj);
void Entity_DetachFromRwObjectImpl(CEntity *entity);
void Entity_UpdateRwFrame(CEntity *entity);
void Entity_UpdateRpHAnimImpl(CEntity *entity);
bool Entity_HasPreRenderEffects(CEntity *entity);
void Entity_CreateRwObject(CEntity *entity);
void Entity_Construct(CEntity *entity);
void Entity_Destruct(CEntity *entity);
void Entity_PreRenderImpl(CEntity *entity);
void Entity_RenderImpl(CEntity *entity);
void Entity_AddImpl(CEntity *entity);
void Entity_RemoveImpl(CEntity *entity);
bool Entity_IsVisibleImpl(CEntity *entity);
bool Entity_IsEntityOccluded(CEntity *entity); // rouz edit (Claude): in Occlusion.c
void Entity_Teleport(CEntity *entity, const CVector *pos); // rouz edit (Claude): in EntityDispatch.cpp
void Entity_FlagToDestroyWhenNextProcessed(CEntity *entity); // rouz edit (Claude): in EntityDispatch.cpp
void Entity_Render(CEntity *entity); // rouz edit (Claude): in EntityDispatch.cpp
CRect Entity_GetBoundRectDispatch(CEntity *entity); // rouz edit (Claude): in EntityDispatch.cpp
void Boat_ConstructInSlot(void *slot, int32 mi, uint8 createdBy); // rouz edit (Claude): in EntityDispatch.cpp
void Bike_ConstructInSlot(void *slot, int32 mi, uint8 createdBy); // rouz edit (Claude): in EntityDispatch.cpp
void Ped_ConstructInSlot(void *slot, uint32 pedType); // rouz edit (Claude): in EntityDispatch.cpp
void PlayerPed_ConstructInSlot(void *slot); // rouz edit (Claude): in EntityDispatch.cpp
//+ rouz edit (Claude): in EntityDispatch.cpp
void CopPed_ConstructInSlot(void *slot, int32 copType, int32 modifier);
void EmergencyPed_ConstructInSlot(void *slot, uint32 pedType);
void Object_ConstructFromDummyInSlot(void *slot, CEntity *dummy);
void DummyObject_ConstructFromObjectInSlot(void *slot, CEntity *obj);
void DummyObject_ConstructInSlot(void *slot);
void Building_ConstructInSlot(void *slot);
void Treadable_ConstructInSlot(void *slot);
//- rouz edit (Claude)
//+ rouz edit (Claude): in EntityDispatch.cpp, for Replay.c
void Automobile_ConstructInSlot(void *slot, int32 mi, uint8 createdBy);
void Train_ConstructInSlot(void *slot, int32 mi, uint8 createdBy);
void Heli_ConstructInSlot(void *slot, int32 mi, uint8 createdBy);
void Plane_ConstructInSlot(void *slot, int32 mi, uint8 createdBy);
void Stinger_ConstructInSlot(void *slot);
void Automobile_SetPanelDamage(CEntity *car, int32 component, int32 panel, bool noFlyingComponents);
void Automobile_SetDoorDamage(CEntity *car, int32 component, int32 door, bool noFlyingComponents);
void Bike_UpdateLeanMatrix(CEntity *bike);
void Automobile_VehicleDamage(CEntity *car, float impulse, uint16 damagedPiece);
void Ped_StartFightDefend(CEntity *ped, uint8 direction, uint8 hitLevel, uint8 unk);
bool Ped_CanSeeEntity(CEntity *ped, CEntity *ent, float threshold);
void PlayerPed_ReApplyMoveAnims(CEntity *player);
uint8 Ped_FindReplayAnimCallbackID(void (*cb)(CAnimBlendAssociation*, void*));
void (*Ped_GetReplayAnimCallback(uint8 id))(CAnimBlendAssociation*, void*);
//- rouz edit (Claude)
bool Entity_IsVisibleComplexImpl(CEntity *entity);
bool Entity_IsOnScreen(CEntity *entity);
bool Entity_GetIsOnScreenComplexImpl(CEntity *entity);
void Entity_SetupBigBuilding(CEntity *entity);
void Entity_ModifyMatrixForTreeInWind(CEntity *entity);
void Entity_ProcessLightsForEntity(CEntity *entity); // rouz edit (Claude)
void Entity_ModifyMatrixForBannerInWind(CEntity *entity);
void Entity_PreRenderForGlassWindow(CEntity *entity);
void Entity_SaveEntityFlags(CEntity *entity, uint8 **buf);
void Entity_LoadEntityFlags(CEntity *entity, uint8 **buf);
void References_RegisterReference(CEntity *entity, CEntity **pent);
void References_CleanUpOldReference(CEntity *entity, CEntity **pent);
void References_ResolveReferences(CEntity *entity);
void References_PruneReferences(CEntity *entity);
void Entity_SetRwObjectAlpha(CEntity *entity, int32 alpha);
void Entity_AddSteamsFromGround(CEntity *entity, CVector *unused); // rouz edit (Claude): in Particle.c
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude)
class CEntity : public CPlaceable, public CEntityData
{
public:
	//+ rouz edit (Claude)
	// No vtable: these dispatch on m_entClass in EntityDispatch.cpp
	void DestructEntity(void);
	void Add(void);
	void CreateRwObject(void);
	void DeleteRwObject(void);
	void FlagToDestroyWhenNextProcessed(void);
	CRect GetBoundRect(void);
	void PreRender(void);
	void ProcessCollision(void);
	void ProcessControl(void);
	void ProcessShift(void);
	void Remove(void);
	void RemoveLighting(bool arg0);
	void Render(void);
	void SetModelIndex(uint32 id);
	void SetModelIndexNoCreate(uint32 id);
	bool SetupLighting(void);
	void Teleport(CVector v);
	//- rouz edit (Claude)
	uint8 GetType() const { return m_type; }
	void SetType(uint8 type) { m_type = type; }
	uint8 GetStatus() const { return m_status; }
	void SetStatus(uint8 status) { m_status = status; }
	CColModel *GetColModel(void) { return ((CBaseModelInfo*)ModelRegistry_Get(m_modelIndex))->GetColModel(); } // rouz edit (ChatGPT)
	bool GetIsStatic(void) const { return Entity_GetIsStatic(this); }
	void SetIsStatic(bool state) { bIsStatic = state; }
#ifdef COMPATIBLE_SAVES
	void SaveEntityFlags(uint8*& buf) { Entity_SaveEntityFlags(this, &buf); } // rouz edit (Claude)
	void LoadEntityFlags(uint8*& buf) { Entity_LoadEntityFlags(this, &buf); } // rouz edit (Claude)
#else
	uint32* GetAddressOfEntityProperties() { /* AWFUL */ return (uint32*)((char*)&m_rwObject + sizeof(m_rwObject)); }
#endif

	CEntity(void) { m_entClass = ENTCLASS_ENTITY; Entity_Construct(this); } // rouz edit (Claude)
	~CEntity(void) { m_entClass = ENTCLASS_ENTITY; Entity_Destruct(this); } // rouz edit (Claude)

	void Add_Impl(void) { Entity_AddImpl(this); } // rouz edit (Claude)
	void Remove_Impl(void) { Entity_RemoveImpl(this); } // rouz edit (Claude)
	void SetModelIndex_Impl(uint32 id) { Entity_SetModelIndexImpl(this, id); } // rouz edit (Claude)
	void SetModelIndexNoCreate_Impl(uint32 id) { Entity_SetModelIndexNoCreateImpl(this, id); } // rouz edit (Claude)
	void CreateRwObject_Impl(void) { Entity_CreateRwObjectImpl(this); } // rouz edit (Claude)
	void DeleteRwObject_Impl(void) { Entity_DeleteRwObjectImpl(this); } // rouz edit (Claude)
	CRect GetBoundRect_Impl(void) { return Entity_GetBoundRect(this, this); } // rouz edit (Claude)
	void ProcessControl_Impl(void) {}
	void ProcessCollision_Impl(void) {}
	void ProcessShift_Impl(void) {}
	void Teleport_Impl(CVector v) {}
	void PreRender_Impl(void) { Entity_PreRenderImpl(this); } // rouz edit (Claude)
	void Render_Impl(void) { Entity_RenderImpl(this); } // rouz edit (Claude)
	bool SetupLighting_Impl(void) { return false; } // rouz edit (Claude): formerly in Renderer.cpp
	void RemoveLighting_Impl(bool) {} // rouz edit (Claude)
	void FlagToDestroyWhenNextProcessed_Impl(void) {}

	bool IsBuilding(void) { return Entity_IsBuilding(this); }
	bool IsVehicle(void) { return Entity_IsVehicle(this); }
	bool IsPed(void) { return Entity_IsPed(this); }
	bool IsObject(void) { return Entity_IsObject(this); }
	bool IsDummy(void) { return Entity_IsDummy(this); }

	RpAtomic *GetAtomic(void) {
		assert(RwObjectGetType(m_rwObject) == rpATOMIC);
		return (RpAtomic*)m_rwObject;
	}
	RpClump *GetClump(void) {
		assert(RwObjectGetType(m_rwObject) == rpCLUMP);
		return (RpClump*)m_rwObject;
	}

	//+ rouz edit (Claude)
	void GetBoundCentre(CVUVECTOR &out) { float c[3]; Entity_GetBoundCentre(this, this, c); out = CVUVECTOR(c[0], c[1], c[2]); }
	CVector GetBoundCentre(void) { float c[3]; Entity_GetBoundCentre(this, this, c); return CVector(c[0], c[1], c[2]); }
	float GetBoundRadius(void) { return Entity_GetBoundRadius(this); }
	float GetDistanceFromCentreOfMassToBaseOfModel(void) { return Entity_GetDistanceFromCentreOfMassToBaseOfModel(this); }
	bool GetIsTouching(CVUVECTOR const &center, float r) { return Entity_GetIsTouching(this, this, center.x, center.y, center.z, r); }
	bool GetIsOnScreen(void) { return Entity_IsOnScreen(this); }
	bool GetIsOnScreenComplex(void) { return Entity_GetIsOnScreenComplexImpl(this); }
	bool IsVisible(void) { return Entity_IsVisibleImpl(this); }
	bool IsVisibleComplex(void) { return Entity_IsVisibleComplexImpl(this); }
	//- rouz edit (Claude)
	bool IsEntityOccluded(void) { return Entity_IsEntityOccluded(this); } // rouz edit (Claude)
	int16 GetModelIndex(void) const { return m_modelIndex; }
	void UpdateRwFrame(void) { Entity_UpdateRwFrame(this); } // rouz edit (Claude)
	void SetupBigBuilding(void) { Entity_SetupBigBuilding(this); } // rouz edit (Claude)
	bool HasPreRenderEffects(void) { return Entity_HasPreRenderEffects(this); } // rouz edit (Claude)

	void AttachToRwObject(RwObject *obj) { Entity_AttachToRwObjectImpl(this, obj); } // rouz edit (Claude)
	void DetachFromRwObject(void) { Entity_DetachFromRwObjectImpl(this); } // rouz edit (Claude)

	void RegisterReference(CEntity **pent) { References_RegisterReference(this, pent); } // rouz edit (Claude)
	void ResolveReferences(void) { References_ResolveReferences(this); } // rouz edit (Claude)
	void PruneReferences(void) { References_PruneReferences(this); } // rouz edit (Claude)
	void CleanUpOldReference(CEntity **pent) { References_CleanUpOldReference(this, pent); } // rouz edit (Claude)

	void UpdateRpHAnim(void) { Entity_UpdateRpHAnimImpl(this); } // rouz edit (Claude)

	void PreRenderForGlassWindow(void) { Entity_PreRenderForGlassWindow(this); } // rouz edit (Claude)
	void AddSteamsFromGround(CVector *unused) { Entity_AddSteamsFromGround(this, unused); } // rouz edit (Claude)
	void ModifyMatrixForTreeInWind(void) { Entity_ModifyMatrixForTreeInWind(this); } // rouz edit (Claude)
	void ModifyMatrixForBannerInWind(void) { Entity_ModifyMatrixForBannerInWind(this); } // rouz edit (Claude)
	void ProcessLightsForEntity(void) { Entity_ProcessLightsForEntity(this); } // rouz edit (Claude)
	void SetRwObjectAlpha(int32 alpha) { Entity_SetRwObjectAlpha(this, alpha); } // rouz edit (Claude)
};
#endif // rouz edit (Claude)

//+ rouz edit (Claude)
// C entry points: the entity pointer check, and the two plain-data parts of an entity
// (C cannot find them inside a CEntity itself, because of the C++ class layout)
#ifdef __cplusplus
extern "C" {
#endif
bool IsEntityPointerValid(CEntity*);
CEntityData *Entity_GetData(CEntity *entity);
CPlaceableData *Entity_GetPlaceable(CEntity *entity);
void Entity_RegisterReference(CEntity *entity, CEntity **slot);
bool Entity_IsOnScreen(CEntity *entity);
void Entity_SetRwObjectAlpha(CEntity *entity, int32 alpha);
void Entity_UpdateMatrixRW(CEntity *entity);
void Entity_SetMatrix(CEntity *entity, const CMatrix *matrix);
void Entity_DestructEntity(CEntity *entity); // rouz edit (Claude): runs the destructor of the actual class
void Entity_DeleteRwObject(CEntity *entity); // rouz edit (Claude): the dispatched methods, in EntityDispatch.cpp
void Entity_SetModelIndex(CEntity *entity, uint32 id);
void Entity_SetModelIndexNoCreate(CEntity *entity, uint32 id);
void Entity_AttachToRwObject(CEntity *entity, void *obj);
void Entity_DetachFromRwObject(CEntity *entity);
void Entity_SetModelIndexBase(CEntity *entity, uint32 id); // rouz edit (Claude): CEntity::SetModelIndex_Impl
void Entity_UpdateRpHAnim(CEntity *entity);
void Physical_ProcessControlBase(CEntity *entity); // rouz edit (Claude): CPhysical::ProcessControl_Impl
void Object_RenderBase(CEntity *entity); // rouz edit (Claude): CObject::Render_Impl
//+ rouz edit (Claude): more dispatched methods, in EntityDispatch.cpp
void Entity_Add(CEntity *entity);
void Entity_Remove(CEntity *entity);
void Entity_ProcessControl(CEntity *entity);
void Entity_ProcessCollision(CEntity *entity);
void Entity_ProcessShift(CEntity *entity);
bool Building_GetIsATreadable(CEntity *building);
void Entity_PreRender(CEntity *entity);
bool Entity_SetupLighting(CEntity *entity);
void Entity_RemoveLighting(CEntity *entity, bool reset);
//- rouz edit (Claude)
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

//- rouz edit (ChatGPT)
