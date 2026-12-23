//+ rouz edit (ChatGPT)
#pragma once
typedef struct CEntity CEntity;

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
void Entity_Teleport(CEntity *entity, const CVector *pos); // rouz edit (Claude): in EntityDispatch.c
void Entity_FlagToDestroyWhenNextProcessed(CEntity *entity); // rouz edit (Claude): in EntityDispatch.c
void Entity_Render(CEntity *entity); // rouz edit (Claude): in EntityDispatch.c
CRect Entity_GetBoundRectDispatch(CEntity *entity); // rouz edit (Claude): in EntityDispatch.c
void Boat_ConstructInSlot(void *slot, int32 mi, uint8 createdBy); // rouz edit (Claude): in EntityDispatch.c
void Bike_ConstructInSlot(void *slot, int32 mi, uint8 createdBy); // rouz edit (Claude): in EntityDispatch.c
void Ped_ConstructInSlot(void *slot, uint32 pedType); // rouz edit (Claude): in EntityDispatch.c
void PlayerPed_ConstructInSlot(void *slot); // rouz edit (Claude): in EntityDispatch.c
//+ rouz edit (Claude): in EntityDispatch.c
void CopPed_ConstructInSlot(void *slot, int32 copType, int32 modifier);
void EmergencyPed_ConstructInSlot(void *slot, uint32 pedType);
void Object_ConstructFromDummyInSlot(void *slot, CEntity *dummy);
void DummyObject_ConstructFromObjectInSlot(void *slot, CEntity *obj);
void DummyObject_ConstructInSlot(void *slot);
void Building_ConstructInSlot(void *slot);
void Treadable_ConstructInSlot(void *slot);
//- rouz edit (Claude)
//+ rouz edit (Claude): in EntityDispatch.c, for Replay.c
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
//- rouz edit (Claude)

//+ rouz edit (Claude)
// C entry points: the entity pointer check, and the two plain-data parts of an entity
// (C cannot find them inside a CEntity itself, because of the C++ class layout)
bool IsEntityPointerValid(CEntity*);
CEntityData *Entity_GetData(CEntity *entity);
CPlaceableData *Entity_GetPlaceable(CEntity *entity);
void Entity_RegisterReference(CEntity *entity, CEntity **slot);
bool Entity_IsOnScreen(CEntity *entity);
void Entity_SetRwObjectAlpha(CEntity *entity, int32 alpha);
void Entity_UpdateMatrixRW(CEntity *entity);
void Entity_SetMatrix(CEntity *entity, const CMatrix *matrix);
void Entity_DestructEntity(CEntity *entity); // rouz edit (Claude): runs the destructor of the actual class
void Entity_DeleteRwObject(CEntity *entity); // rouz edit (Claude): the dispatched methods, in EntityDispatch.c
void Entity_SetModelIndex(CEntity *entity, uint32 id);
void Entity_SetModelIndexNoCreate(CEntity *entity, uint32 id);
void Entity_AttachToRwObject(CEntity *entity, void *obj);
void Entity_DetachFromRwObject(CEntity *entity);
void Entity_SetModelIndexBase(CEntity *entity, uint32 id); // rouz edit (Claude): CEntity::SetModelIndex_Impl
void Entity_UpdateRpHAnim(CEntity *entity);
void Physical_ProcessControlBase(CEntity *entity); // rouz edit (Claude): CPhysical::ProcessControl_Impl
void Object_RenderBase(CEntity *entity); // rouz edit (Claude): CObject::Render_Impl
//+ rouz edit (Claude): more dispatched methods, in EntityDispatch.c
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
//- rouz edit (Claude)

//- rouz edit (ChatGPT)
