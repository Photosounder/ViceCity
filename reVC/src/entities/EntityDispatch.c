//+ rouz edit (Claude)
// Entity dispatch on m_entClass, replacing the vtable of CEntity, and the C construction and destruction of every entity class
#include "common.h"
#include "Entity.h"
#include "Building.h"
#include "Treadable.h"
#include "Solid.h"
#include "Dummy.h"
#include "DummyObject.h"
#include "Physical.h"
#include "Object.h"
#include "CutsceneObject.h"
#include "Projectile.h"
#include "Stinger.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "CivilianPed.h"
#include "CopPed.h"
#include "EmergencyPed.h"
#include "Vehicle.h"
#include "Automobile.h"
#include "Bike.h"
#include "Boat.h"
#include "Heli.h"
#include "Plane.h"
#include "Train.h"
#include "Phones.h"
#include "CarGen.h"
#include "Pools.h"
#include "AnimBlendAssocGroup.h"
#include "CutsceneMgr.h"
#include "DummyPed.h"
#include "EntityLayout.h"
#include "AutomobileLayout.h"
#include "BikeLayout.h"
#include "PedLogic.h"
#include "RwHelper.h"
#include <rphanim.h>

#define ENT(e) Entity_GetData((CEntity*)(e))
#define PLACE(e) Entity_GetPlaceable((CEntity*)(e))
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define AUTO(e) (&((CAutomobileStruct*)ENTCHK(e, ENTCHK_AUTO))->automobile) // rouz edit (Claude)
#define BIKE(e) (&((CBikeStruct*)ENTCHK(e, ENTCHK_BIKE))->bike) // rouz edit (Claude)
#define OBJ(e) (&((CObjectStruct*)ENTCHK(e, ENTCHK_OBJ))->object) // rouz edit (Claude)
#define TRAIN(e) ((CTrainData*)((CVehicleStruct*)ENTCHK(e, ENTCHK_TRAIN) + 1)) // rouz edit (Claude)

// The class groups that share an implementation
#define CASE_OBJECTS case ENTCLASS_OBJECT: case ENTCLASS_PROJECTILE: case ENTCLASS_STINGERSEGMENT
#define CASE_PEDS case ENTCLASS_PED: case ENTCLASS_PLAYERPED: case ENTCLASS_CIVILIANPED: case ENTCLASS_COPPED: case ENTCLASS_EMERGENCYPED
#define CASE_VEHICLES case ENTCLASS_VEHICLE: case ENTCLASS_AUTOMOBILE: case ENTCLASS_BIKE: case ENTCLASS_BOAT: case ENTCLASS_HELI: case ENTCLASS_PLANE: case ENTCLASS_TRAIN
#define CASE_PHYSICALS case ENTCLASS_PHYSICAL: CASE_OBJECTS: case ENTCLASS_CUTSCENEOBJECT: CASE_PEDS: CASE_VEHICLES

// Constructors of a CMatrix member, which only clear the attachment
static void
MatrixMember_Construct(CMatrixData *m)
{
	m->m_attachment = nil;
	m->m_hasRwMatrix = false;
}

static void
MatrixMember_Destruct(void *m)
{
	Matrix_Destruct((CMatrix*)m);
}

//+ rouz edit (Claude)
// The constructor chains of the C++ classes, base first

static void
Ctor_Entity(CEntity *e)
{
	// CPlaceable: its matrix member, then its body
	MatrixMember_Construct((CMatrixData*)&PLACE(e)->m_matrix);
	Placeable_Init(PLACE(e));

	// CEntity body
	ENT(e)->m_entClass = ENTCLASS_ENTITY;
	Entity_Construct(e);
}

static void
Ctor_Building(CEntity *e)
{
	Ctor_Entity(e);
	ENT(e)->m_entClass = ENTCLASS_BUILDING;
	ENT(e)->m_type = ENTITY_TYPE_BUILDING;
	ENT(e)->bUsesCollision = true;
}

static void
Ctor_Dummy(CEntity *e)
{
	Ctor_Entity(e);
	ENT(e)->m_entClass = ENTCLASS_DUMMY;
	EntryInfoList_Init(&((CDummyStruct*)e)->m_entryInfoList);
	ENT(e)->m_type = ENTITY_TYPE_DUMMY;
}

static void
Ctor_Physical(CEntity *e)
{
	Ctor_Entity(e);
	ENT(e)->m_entClass = ENTCLASS_PHYSICAL;
	Physical_Construct(e);
}

// CObject up to its body, which differs between its constructors
static void
Ctor_ObjectBase(CEntity *e)
{
	Ctor_Physical(e);
	MatrixMember_Construct((CMatrixData*)&OBJ(e)->m_objectMatrix);
	ENT(e)->m_entClass = ENTCLASS_OBJECT;
}

static void
Ctor_ObjectDefault(CEntity *e)
{
	Ctor_ObjectBase(e);
	Object_InitFields((CObjectStruct*)e);
}

static void
Ctor_Ped(CEntity *e, uint32 pedType)
{
	int i;

	Ctor_Physical(e);

	// The CWeapon members
	for (i = 0; i < (int)(sizeof(PED(e)->m_weapons) / sizeof(PED(e)->m_weapons[0])); i++)
		PED(e)->m_weapons[i].m_bAddRotOffset = false;

	ENT(e)->m_entClass = ENTCLASS_PED;
	Ped_Init((CPed*)e, pedType);
}

static void
Ctor_Vehicle(CEntity *e, uint8 createdBy)
{
	Ctor_Physical(e);
	ENT(e)->m_entClass = ENTCLASS_VEHICLE;
	Vehicle_Construct((CVehicle*)e, createdBy);
}

static void
Ctor_Automobile(void *slot, int32 mi, uint8 createdBy)
{
	CEntity *e = (CEntity*)slot;
	Ctor_Vehicle(e, createdBy);
	ENT(e)->m_entClass = ENTCLASS_AUTOMOBILE;
	Automobile_Init((CVehicle*)e, mi);
}

static void
Ctor_Bike(void *slot, int32 mi, uint8 createdBy)
{
	CEntity *e = (CEntity*)slot;
	Ctor_Vehicle(e, createdBy);
	MatrixMember_Construct((CMatrixData*)&BIKE(e)->m_leanMatrix);
	ENT(e)->m_entClass = ENTCLASS_BIKE;
	Bike_Init((CVehicle*)e, mi);
}

static void
Ctor_Boat(void *slot, int32 mi, uint8 owner)
{
	CEntity *e = (CEntity*)slot;
	Ctor_Vehicle(e, owner);
	ENT(e)->m_entClass = ENTCLASS_BOAT;
	Boat_Init((CVehicle*)e, mi);
}

static void
Ctor_Heli(void *slot, int32 id, uint8 createdBy)
{
	CEntity *e = (CEntity*)slot;
	Ctor_Vehicle(e, createdBy);
	ENT(e)->m_entClass = ENTCLASS_HELI;
	Heli_Init((CVehicle*)e, id);
}

static void
Ctor_Plane(void *slot, int32 id, uint8 createdBy)
{
	CEntity *e = (CEntity*)slot;
	Ctor_Vehicle(e, createdBy);
	ENT(e)->m_entClass = ENTCLASS_PLANE;
	Plane_Init((CVehicle*)e, id);
}

static void
Ctor_Train(void *slot, int32 id, uint8 createdBy)
{
	CEntity *e = (CEntity*)slot;
	Ctor_Vehicle(e, createdBy);
	ENT(e)->m_entClass = ENTCLASS_TRAIN;
	Train_Init((CVehicle*)e, id);
}

static void
Ctor_CopPed(void *slot, int32 copType, int32 modifier)
{
	CEntity *e = (CEntity*)slot;
	Ctor_Ped(e, PEDTYPE_COP);
	ENT(e)->m_entClass = ENTCLASS_COPPED;
	CopPed_Init((CPed*)e, copType, modifier);
}

// The destructor chains of the C++ classes, most derived body first

static void
Dtor_Entity(CEntity *e)
{
	ENT(e)->m_entClass = ENTCLASS_ENTITY;
	Entity_Destruct(e);
	MatrixMember_Destruct(&PLACE(e)->m_matrix);
}

static void
Dtor_Dummy(CEntity *e)
{
	ENT(e)->m_entClass = ENTCLASS_DUMMY;
	EntryInfoList_Destroy(&((CDummyStruct*)e)->m_entryInfoList);
	Dtor_Entity(e);
}

static void
Dtor_Physical(CEntity *e)
{
	ENT(e)->m_entClass = ENTCLASS_PHYSICAL;
	Physical_Destruct(e);
	Dtor_Entity(e);
}

static void
Dtor_Object(CEntity *e)
{
	ENT(e)->m_entClass = ENTCLASS_OBJECT;
	Object_DestructBody(e);
	MatrixMember_Destruct(&OBJ(e)->m_objectMatrix);
	Dtor_Physical(e);
}

static void
Dtor_Ped(CEntity *e)
{
	ENT(e)->m_entClass = ENTCLASS_PED;
	Ped_Destruct((CPed*)e);
	Dtor_Physical(e);
}

static void
Dtor_Vehicle(CEntity *e)
{
	ENT(e)->m_entClass = ENTCLASS_VEHICLE;
	Vehicle_Destruct((CVehicle*)e);
	Dtor_Physical(e);
}
//- rouz edit (Claude)

void
Entity_DestructEntity(CEntity *e)
{
	switch(ENT(e)->m_entClass){
	case ENTCLASS_ENTITY: Dtor_Entity(e); break;
	case ENTCLASS_BUILDING: Dtor_Entity(e); break;
	case ENTCLASS_TREADABLE: Dtor_Entity(e); break;
	case ENTCLASS_SOLID: Dtor_Entity(e); break;
	case ENTCLASS_DUMMY: Dtor_Dummy(e); break;
	case ENTCLASS_DUMMYOBJECT: Dtor_Dummy(e); break;
	case ENTCLASS_PHYSICAL: Dtor_Physical(e); break;
	case ENTCLASS_OBJECT: Dtor_Object(e); break;
	case ENTCLASS_CUTSCENEOBJECT:
		ENT(e)->m_entClass = ENTCLASS_CUTSCENEOBJECT;
		CutsceneObject_Destruct(e);
		Dtor_Object(e);
		break;
	case ENTCLASS_PROJECTILE: Dtor_Object(e); break;
	case ENTCLASS_STINGERSEGMENT:
		ENT(e)->m_entClass = ENTCLASS_STINGERSEGMENT;
		StingerSegment_Destruct(e);
		Dtor_Object(e);
		break;
	case ENTCLASS_PED: Dtor_Ped(e); break;
	case ENTCLASS_PLAYERPED:
		ENT(e)->m_entClass = ENTCLASS_PLAYERPED;
		PlayerPed_Destroy((CPed*)e);
		Dtor_Ped(e);
		break;
	case ENTCLASS_CIVILIANPED:
		ENT(e)->m_entClass = ENTCLASS_CIVILIANPED;
		Dtor_Ped(e);
		break;
	case ENTCLASS_COPPED:
		ENT(e)->m_entClass = ENTCLASS_COPPED;
		CopPed_Destroy((CPed*)e);
		Dtor_Ped(e);
		break;
	case ENTCLASS_EMERGENCYPED:
		ENT(e)->m_entClass = ENTCLASS_EMERGENCYPED;
		Dtor_Ped(e);
		break;
	case ENTCLASS_VEHICLE: Dtor_Vehicle(e); break;
	case ENTCLASS_AUTOMOBILE: Dtor_Vehicle(e); break;
	case ENTCLASS_BIKE:
		MatrixMember_Destruct(&BIKE(e)->m_leanMatrix);
		Dtor_Vehicle(e);
		break;
	case ENTCLASS_BOAT: Dtor_Vehicle(e); break;
	case ENTCLASS_HELI: Dtor_Vehicle(e); break;
	case ENTCLASS_PLANE:
		ENT(e)->m_entClass = ENTCLASS_PLANE;
		Entity_DeleteRwObject(e);
		Dtor_Vehicle(e);
		break;
	case ENTCLASS_TRAIN: Dtor_Vehicle(e); break;
	default: assert(0 && "unknown entity class"); break;
	}
}

void
Entity_Add(CEntity *e)
{
	switch(ENT(e)->m_entClass){
	case ENTCLASS_DUMMY: case ENTCLASS_DUMMYOBJECT: DummyEntity_Add((CDummy*)e); return;
	CASE_PHYSICALS: Physical_AddImpl(e); return;
	default: Entity_AddImpl(e); return;
	}
}

void
Entity_Remove(CEntity *e)
{
	switch(ENT(e)->m_entClass){
	case ENTCLASS_DUMMY: case ENTCLASS_DUMMYOBJECT: DummyEntity_Remove((CDummy*)e); return;
	CASE_PHYSICALS: Physical_RemoveImpl(e); return;
	default: Entity_RemoveImpl(e); return;
	}
}

void
Entity_CreateRwObject(CEntity *e)
{
	Entity_CreateRwObjectImpl(e);
}

void
Entity_DeleteRwObject(CEntity *e)
{
	switch(ENT(e)->m_entClass){
	CASE_PEDS: Ped_DeleteRwObjectImpl((CPed*)e); return;
	case ENTCLASS_PLANE: Plane_DeleteRwObject((CVehicle*)e); return;
	default: Entity_DeleteRwObjectImpl(e); return;
	}
}

void
Entity_FlagToDestroyWhenNextProcessed(CEntity *e)
{
	switch(ENT(e)->m_entClass){
	CASE_PEDS: Ped_FlagToDestroyWhenNextProcessedImpl((CPed*)e); return;
	case ENTCLASS_PLANE: ENT(e)->bRemoveFromWorld = true; return;
	default: return;
	}
}

CRect
Entity_GetBoundRectDispatch(CEntity *e)
{
	switch(ENT(e)->m_entClass){
	CASE_PHYSICALS: return Physical_GetBoundRect(PLACE(e), ENT(e));
	default: return Entity_GetBoundRect(PLACE(e), ENT(e));
	}
}

void
Entity_PreRender(CEntity *e)
{
	switch(ENT(e)->m_entClass){
	case ENTCLASS_CUTSCENEOBJECT: CutsceneObject_PreRender(e); return;
	CASE_PEDS: Ped_PreRenderImpl((CPed*)e); return;
	case ENTCLASS_AUTOMOBILE: Automobile_PreRender((CVehicle*)e); return;
	case ENTCLASS_BIKE: Bike_PreRender((CVehicle*)e); return;
	case ENTCLASS_BOAT: Boat_PreRender((CVehicle*)e); return;
	case ENTCLASS_HELI: Heli_PreRender((CVehicle*)e); return;
	case ENTCLASS_PLANE: Plane_PreRender((CVehicle*)e); return;
	case ENTCLASS_TRAIN: Train_PreRender((CVehicle*)e); return;
	default: Entity_PreRenderImpl(e); return;
	}
}

void
Entity_ProcessCollision(CEntity *e)
{
	switch(ENT(e)->m_entClass){
	case ENTCLASS_PLANE: Plane_ProcessCollision((CVehicle*)e); return;
	case ENTCLASS_PHYSICAL: CASE_OBJECTS: case ENTCLASS_CUTSCENEOBJECT: CASE_PEDS:
	case ENTCLASS_VEHICLE: case ENTCLASS_AUTOMOBILE: case ENTCLASS_BIKE: case ENTCLASS_BOAT: case ENTCLASS_HELI: case ENTCLASS_TRAIN:
		Physical_ProcessCollisionImpl(e); return;
	default: return;
	}
}

void
Entity_ProcessControl(CEntity *e)
{
	switch(ENT(e)->m_entClass){
	case ENTCLASS_PHYSICAL: case ENTCLASS_VEHICLE: Physical_ProcessControlImpl(e); return;
	CASE_OBJECTS: Object_ProcessControlImpl(e); return;
	case ENTCLASS_CUTSCENEOBJECT: CutsceneObject_ProcessControl(e); return;
	case ENTCLASS_PED: Ped_ProcessControlBase((CPed*)e); return;
	case ENTCLASS_PLAYERPED: PlayerPed_ProcessControl((CPed*)e); return;
	case ENTCLASS_CIVILIANPED: CivilianPed_ProcessControl((CPed*)e); return;
	case ENTCLASS_COPPED: CopPed_ProcessControl((CPed*)e); return;
	case ENTCLASS_EMERGENCYPED: EmergencyPed_ProcessControl((CPed*)e); return;
	case ENTCLASS_AUTOMOBILE: Automobile_ProcessControl((CVehicle*)e); return;
	case ENTCLASS_BIKE: Bike_ProcessControl((CVehicle*)e); return;
	case ENTCLASS_BOAT: Boat_ProcessControl((CVehicle*)e); return;
	case ENTCLASS_HELI: Heli_ProcessControl((CVehicle*)e); return;
	case ENTCLASS_PLANE: Plane_ProcessControl((CVehicle*)e); return;
	case ENTCLASS_TRAIN: Train_ProcessControl((CVehicle*)e); return;
	default: return;
	}
}

void
Entity_ProcessShift(CEntity *e)
{
	switch(ENT(e)->m_entClass){
	CASE_PHYSICALS: Physical_ProcessShiftImpl(e); return;
	default: return;
	}
}

void
Entity_RemoveLighting(CEntity *e, bool reset)
{
	switch(ENT(e)->m_entClass){
	CASE_OBJECTS: Object_RemoveLightingImpl(e, reset); return;
	case ENTCLASS_CUTSCENEOBJECT: CutsceneObject_RemoveLighting(e, reset); return;
	CASE_PEDS: Ped_RemoveLightingImpl((CPed*)e, reset); return;
	CASE_VEHICLES: Vehicle_RemoveLightingImpl((CVehicle*)e, reset); return;
	default: return;
	}
}

void
Entity_Render(CEntity *e)
{
	switch(ENT(e)->m_entClass){
	CASE_OBJECTS: Object_RenderImpl(e); return;
	case ENTCLASS_CUTSCENEOBJECT: CutsceneObject_Render(e); return;
	CASE_PEDS: Ped_RenderImpl((CPed*)e); return;
	case ENTCLASS_AUTOMOBILE: Automobile_Render((CVehicle*)e); return;
	case ENTCLASS_BIKE: Bike_Render((CVehicle*)e); return;
	case ENTCLASS_BOAT: Boat_Render((CVehicle*)e); return;
	case ENTCLASS_HELI: Heli_Render((CVehicle*)e); return;
	case ENTCLASS_PLANE: Plane_Render((CVehicle*)e); return;
	case ENTCLASS_TRAIN: Train_Render((CVehicle*)e); return;
	default: Entity_RenderImpl(e); return;
	}
}

void
Entity_SetModelIndex(CEntity *e, uint32 id)
{
	switch(ENT(e)->m_entClass){
	case ENTCLASS_CUTSCENEOBJECT: CutsceneObject_SetModelIndex(e, id); return;
	CASE_PEDS: Ped_SetModelIndexImpl((CPed*)e, id); return;
	case ENTCLASS_VEHICLE: Vehicle_SetModelIndexImpl((CVehicle*)e, id); return;
	case ENTCLASS_AUTOMOBILE: Automobile_SetModelIndex((CVehicle*)e, id); return;
	case ENTCLASS_BIKE: Bike_SetModelIndex((CVehicle*)e, id); return;
	case ENTCLASS_BOAT: Boat_SetModelIndex((CVehicle*)e, id); return;
	case ENTCLASS_HELI: Heli_SetModelIndex((CVehicle*)e, id); return;
	case ENTCLASS_PLANE: Plane_SetModelIndex((CVehicle*)e, id); return;
	case ENTCLASS_TRAIN: Train_SetModelIndex((CVehicle*)e, id); return;
	default: Entity_SetModelIndexImpl(e, id); return;
	}
}

void
Entity_SetModelIndexNoCreate(CEntity *e, uint32 id)
{
	Entity_SetModelIndexNoCreateImpl(e, id);
}

bool
Entity_SetupLighting(CEntity *e)
{
	switch(ENT(e)->m_entClass){
	CASE_OBJECTS: return Object_SetupLightingImpl(e);
	case ENTCLASS_CUTSCENEOBJECT: return CutsceneObject_SetupLighting(e);
	CASE_PEDS: return Ped_SetupLightingImpl((CPed*)e);
	CASE_VEHICLES: return Vehicle_SetupLightingImpl((CVehicle*)e);
	default: return false;
	}
}

void
Entity_Teleport(CEntity *e, const CVector *pos)
{
	switch(ENT(e)->m_entClass){
	CASE_OBJECTS: case ENTCLASS_CUTSCENEOBJECT: Object_TeleportImpl(e, pos); return;
	CASE_PEDS: Ped_TeleportImpl((CPed*)e, *pos); return;
	case ENTCLASS_AUTOMOBILE: Automobile_Teleport((CVehicle*)e, *pos); return;
	case ENTCLASS_BIKE: Bike_Teleport((CVehicle*)e, pos); return;
	case ENTCLASS_BOAT: Boat_Teleport((CVehicle*)e, pos); return;
	default: return;
	}
}

bool
Building_GetIsATreadable(CEntity *building)
{
	return ENT(building)->m_entClass == ENTCLASS_TREADABLE;
}

int32
Physical_ProcessEntityCollisionDispatch(CEntity *physical, CEntity *ent, CColPoint *colpoints)
{
	switch(ENT(physical)->m_entClass){
	CASE_PEDS: return Ped_ProcessEntityCollisionImpl((CPed*)physical, ent, colpoints);
	case ENTCLASS_AUTOMOBILE: return Automobile_ProcessEntityCollision((CVehicle*)physical, ent, colpoints);
	case ENTCLASS_BIKE: return Bike_ProcessEntityCollision((CVehicle*)physical, ent, colpoints);
	default: return Physical_ProcessEntityCollisionImpl(physical, ent, colpoints);
	}
}

void
Ped_LoadFromBuf(CPed *ped, uint8 **buf)
{
	if (ENT(ped)->m_entClass == ENTCLASS_PLAYERPED)
		PlayerPed_LoadImpl(ped, buf);
	else
		Ped_LoadImpl(ped, buf);
}

void
Ped_SaveToBuf(CPed *ped, uint8 **buf)
{
	if (ENT(ped)->m_entClass == ENTCLASS_PLAYERPED)
		PlayerPed_SaveImpl(ped, buf);
	else
		Ped_SaveImpl(ped, buf);
}

void
Ped_SetMoveAnim(CEntity *ped)
{
	// The player ped's override does nothing
	if (ENT(ped)->m_entClass != ENTCLASS_PLAYERPED)
		Ped_SetMoveAnimImpl((CPed*)ped);
}

// The vehicle methods, the helicopter, plane and train always take the CVehicle defaults

void
Vehicle_BlowUpCar(CVehicle *v, CEntity *culprit)
{
	switch(ENT(v)->m_entClass){
	case ENTCLASS_AUTOMOBILE: Automobile_BlowUpCar(v, culprit); return;
	case ENTCLASS_BIKE: Bike_BlowUpCar(v, culprit); return;
	case ENTCLASS_BOAT: Boat_BlowUpCar(v, culprit); return;
	default: return;
	}
}

void
Vehicle_BurstTyre(CVehicle *v, uint8 tyre, bool applyForces)
{
	switch(ENT(v)->m_entClass){
	case ENTCLASS_AUTOMOBILE: Automobile_BurstTyre(v, tyre, applyForces); return;
	case ENTCLASS_BIKE: Bike_BurstTyre(v, tyre, applyForces); return;
	default: return;
	}
}

void
Vehicle_GetComponentWorldPosition(CVehicle *v, int32 component, CVector *pos)
{
	switch(ENT(v)->m_entClass){
	case ENTCLASS_AUTOMOBILE: Automobile_GetComponentWorldPosition(v, component, pos); return;
	case ENTCLASS_BIKE: Bike_GetComponentWorldPosition(v, component, pos); return;
	case ENTCLASS_BOAT: Boat_GetComponentWorldPosition(v, component, pos); return;
	default: return;
	}
}

float
Vehicle_GetHeightAboveRoad(CVehicle *v)
{
	switch(ENT(v)->m_entClass){
	case ENTCLASS_AUTOMOBILE: return Automobile_GetHeightAboveRoad(v);
	case ENTCLASS_BIKE: return Bike_GetHeightAboveRoad(v);
	default: return Vehicle_GetHeightAboveRoadImpl(v);
	}
}

bool
Vehicle_IsClearToDriveAway(CVehicle *v)
{
	return Vehicle_IsClearToDriveAwayImpl(v);
}

bool
Vehicle_IsComponentPresent(CVehicle *v, int32 component)
{
	switch(ENT(v)->m_entClass){
	case ENTCLASS_AUTOMOBILE: return Automobile_IsComponentPresent(AUTO(v), component);
	case ENTCLASS_BIKE: return Bike_IsComponentPresent(BIKE(v), component);
	case ENTCLASS_BOAT: return true;
	default: return false;
	}
}

bool
Vehicle_IsDoorClosed(CVehicle *v, int32 door)
{
	if (ENT(v)->m_entClass == ENTCLASS_AUTOMOBILE)
		return Automobile_IsDoorClosed(AUTO(v), door);
	return false;
}

bool
Vehicle_IsDoorFullyOpen(CVehicle *v, int32 door)
{
	if (ENT(v)->m_entClass == ENTCLASS_AUTOMOBILE)
		return Automobile_IsDoorFullyOpen(AUTO(v), door);
	return false;
}

bool
Vehicle_IsDoorMissing(CVehicle *v, int32 door)
{
	switch(ENT(v)->m_entClass){
	case ENTCLASS_AUTOMOBILE: return Automobile_IsDoorMissing(AUTO(v), door);
	case ENTCLASS_BIKE: return true;
	default: return false;
	}
}

bool
Vehicle_IsDoorMissingByNode(CVehicle *v, uint32 node)
{
	if (ENT(v)->m_entClass == ENTCLASS_AUTOMOBILE)
		return Automobile_IsDoorMissingByNode(AUTO(v), node);
	return false;
}

bool
Vehicle_IsDoorReady(CVehicle *v, int32 door)
{
	switch(ENT(v)->m_entClass){
	case ENTCLASS_AUTOMOBILE: return Automobile_IsDoorReady(AUTO(v), door, VEH(v)->m_nGettingInFlags);
	case ENTCLASS_BIKE: return true;
	default: return false;
	}
}

bool
Vehicle_IsDoorReadyByNode(CVehicle *v, uint32 node)
{
	if (ENT(v)->m_entClass == ENTCLASS_AUTOMOBILE)
		return Automobile_IsDoorReadyByNode(AUTO(v), node, VEH(v)->m_nGettingInFlags);
	return false;
}

bool
Vehicle_IsOpenTopCar(CVehicle *v)
{
	if (ENT(v)->m_entClass == ENTCLASS_AUTOMOBILE)
		return Automobile_IsOpenTopCar((CAutomobileStruct*)v);
	return false;
}

bool
Vehicle_IsRoomForPedToLeaveCar(CVehicle *v, uint32 door, CVector *forcedDoorPos)
{
	switch(ENT(v)->m_entClass){
	case ENTCLASS_AUTOMOBILE: return Automobile_IsRoomForPedToLeaveCar(v, door, forcedDoorPos);
	case ENTCLASS_BIKE: return Bike_IsRoomForPedToLeaveCar(v, door, forcedDoorPos);
	default: return false;
	}
}

void
Vehicle_LoadFromBuf(CVehicle *v, uint8 **buf)
{
	switch(ENT(v)->m_entClass){
	case ENTCLASS_AUTOMOBILE: Automobile_Load(v, buf); return;
	case ENTCLASS_BIKE: Bike_Load(v, buf); return;
	case ENTCLASS_BOAT: Boat_Load(v, buf); return;
	default: Vehicle_LoadImpl(v, buf); return;
	}
}

void
Vehicle_SaveToBuf(CVehicle *v, uint8 **buf)
{
	switch(ENT(v)->m_entClass){
	case ENTCLASS_AUTOMOBILE: Automobile_Save(v, buf); return;
	case ENTCLASS_BIKE: Bike_Save(v, buf); return;
	case ENTCLASS_BOAT: Boat_Save(v, buf); return;
	default: Vehicle_SaveImpl(v, buf); return;
	}
}

void
Vehicle_OpenDoor(CVehicle *v, int32 component, int32 door, float ratio)
{
	if (ENT(v)->m_entClass == ENTCLASS_AUTOMOBILE)
		Automobile_OpenDoor(v, component, (eDoors)door, ratio);
}

void
Vehicle_PlayCarHorn(CVehicle *v)
{
	switch(ENT(v)->m_entClass){
	case ENTCLASS_AUTOMOBILE: Automobile_PlayCarHorn(v); return;
	case ENTCLASS_BIKE: Bike_PlayCarHorn(v); return;
	default: return;
	}
}

void
Vehicle_ProcessControlInputs(CVehicle *v, uint8 pad)
{
	switch(ENT(v)->m_entClass){
	case ENTCLASS_AUTOMOBILE: Automobile_ProcessControlInputs(v, pad); return;
	case ENTCLASS_BIKE: Bike_ProcessControlInputs(v, pad); return;
	case ENTCLASS_BOAT: Boat_ProcessControlInputs(v, pad); return;
	default: return;
	}
}

void
Vehicle_ProcessOpenDoor(CVehicle *v, uint32 door, uint32 anim, float time)
{
	if (ENT(v)->m_entClass == ENTCLASS_AUTOMOBILE)
		Automobile_ProcessOpenDoor(v, door, anim, time);
}

void
Vehicle_RemoveRefsToVehicle(CVehicle *v, CEntity *ent)
{
	switch(ENT(v)->m_entClass){
	case ENTCLASS_AUTOMOBILE: Automobile_RemoveRefsToVehicle(v, ent); return;
	case ENTCLASS_BIKE: Bike_RemoveRefsToVehicle(BIKE(v), ent); return;
	default: return;
	}
}

void
Vehicle_SetComponentRotation(CVehicle *v, int32 component, CVector rotation)
{
	switch(ENT(v)->m_entClass){
	case ENTCLASS_AUTOMOBILE: Automobile_SetComponentRotation(v, component, rotation); return;
	case ENTCLASS_BIKE: Bike_SetComponentRotation(v, component, rotation); return;
	default: return;
	}
}

bool
Vehicle_SetUpWheelColModel(CVehicle *v, CColModel *colModel)
{
	switch(ENT(v)->m_entClass){
	case ENTCLASS_AUTOMOBILE: return Automobile_SetUpWheelColModel(v, colModel);
	case ENTCLASS_BIKE: return Bike_SetUpWheelColModel(v, colModel);
	default: return false;
	}
}

uint8 Vehicle_GetTrainTrackId(CVehicle *vehicle) { return TRAIN(vehicle)->m_nTrackId; }

// C entry points that the C++ class wrappers used to provide
void Entity_AttachToRwObject(CEntity *entity, void *obj) { Entity_AttachToRwObjectImpl(entity, obj); }
void Entity_DetachFromRwObject(CEntity *entity) { Entity_DetachFromRwObjectImpl(entity); }
void Entity_SetModelIndexBase(CEntity *entity, uint32 id) { Entity_SetModelIndexImpl(entity, id); }
void Entity_UpdateRpHAnim(CEntity *entity) { Entity_UpdateRpHAnimImpl(entity); }
void Physical_ProcessControlBase(CEntity *entity) { Physical_ProcessControlImpl(entity); }
void Object_RenderBase(CEntity *entity) { Object_RenderImpl(entity); }

// Construction in place, for C callers
void
Projectile_Construct(CProjectile *projectile, int32 model)
{
	CEntity *e = (CEntity*)projectile;
	Ctor_ObjectDefault(e);
	ENT(e)->m_entClass = ENTCLASS_PROJECTILE;
	Projectile_Init(projectile, model);
}

void
Projectile_Destruct(CProjectile *projectile)
{
	// Run the destructor only, the caller frees the pool slot
	Entity_DestructEntity((CEntity*)projectile);
}

void
StingerSegment_Construct(void *slot)
{
	CEntity *e = (CEntity*)slot;
	Ctor_ObjectDefault(e);
	ENT(e)->m_entClass = ENTCLASS_STINGERSEGMENT;
	StingerSegment_Init(e);
}

void
Object_Construct(CObject *object, int32 modelId, bool createRW)
{
	Ctor_ObjectBase((CEntity*)object);
	Object_ConstructModel((CEntity*)object, modelId, createRW);
}

void Object_ConstructDefault(CObject *object) { Ctor_ObjectDefault((CEntity*)object); }
void Object_ConstructModelInSlot(CObject *object, int32 mi, bool createRW) { Object_Construct(object, mi, createRW); }

void
Object_ConstructFromDummyInSlot(void *slot, CEntity *dummy)
{
	Ctor_ObjectBase((CEntity*)slot);
	Object_ConstructFromDummy((CEntity*)slot, dummy);
}

void
CutsceneObject_ConstructInSlot(CEntity *object)
{
	Ctor_ObjectDefault(object);
	ENT(object)->m_entClass = ENTCLASS_CUTSCENEOBJECT;
	CutsceneObject_Init(object);
}

void
DummyObject_ConstructInSlot(void *slot)
{
	Ctor_Dummy((CEntity*)slot);
	ENT(slot)->m_entClass = ENTCLASS_DUMMYOBJECT;
}

void
DummyObject_ConstructFromObjectInSlot(void *slot, CEntity *obj)
{
	DummyObject_ConstructInSlot(slot);
	DummyObject_InitFromObject((CEntity*)slot, obj);
}

void Building_ConstructInSlot(void *slot) { Ctor_Building((CEntity*)slot); }

void
Treadable_ConstructInSlot(void *slot)
{
	Ctor_Building((CEntity*)slot);
	ENT(slot)->m_entClass = ENTCLASS_TREADABLE;
}

void Ped_ConstructInSlot(void *slot, uint32 pedType) { Ctor_Ped((CEntity*)slot, pedType); }

void
PlayerPed_ConstructInSlot(void *slot)
{
	Ctor_Ped((CEntity*)slot, PEDTYPE_PLAYER1);
	ENT(slot)->m_entClass = ENTCLASS_PLAYERPED;
	PlayerPed_Init((CPed*)slot);
}

void
CivilianPed_ConstructInSlot(void *slot, int32 pedType, uint32 mi)
{
	Ctor_Ped((CEntity*)slot, pedType);
	ENT(slot)->m_entClass = ENTCLASS_CIVILIANPED;
	CivilianPed_Init((CPed*)slot, pedType, mi);
}

void CopPed_ConstructInSlot(void *slot, int32 copType, int32 modifier) { Ctor_CopPed(slot, copType, modifier); }

void
EmergencyPed_ConstructInSlot(void *slot, uint32 pedType)
{
	Ctor_Ped((CEntity*)slot, pedType);
	ENT(slot)->m_entClass = ENTCLASS_EMERGENCYPED;
	EmergencyPed_Init((CPed*)slot, pedType);
}

void Automobile_ConstructInSlot(void *slot, int32 mi, uint8 createdBy) { Ctor_Automobile(slot, mi, createdBy); }
void Bike_ConstructInSlot(void *slot, int32 mi, uint8 createdBy) { Ctor_Bike(slot, mi, createdBy); }
void Boat_ConstructInSlot(void *slot, int32 mi, uint8 createdBy) { Ctor_Boat(slot, mi, createdBy); }
void Heli_ConstructInSlot(void *slot, int32 mi, uint8 createdBy) { Ctor_Heli(slot, mi, createdBy); }
void Plane_ConstructInSlot(void *slot, int32 mi, uint8 createdBy) { Ctor_Plane(slot, mi, createdBy); }
void Train_ConstructInSlot(void *slot, int32 mi, uint8 createdBy) { Ctor_Train(slot, mi, createdBy); }
void Stinger_ConstructInSlot(void *slot) { Stinger_Construct((struct CStinger*)slot); }
void Automobile_Construct(CAutomobile *car, int32 model, int32 createdBy) { Ctor_Automobile(car, model, createdBy); }
void Automobile_Destruct(CAutomobile *car) { Entity_DestructEntity((CEntity*)car); }
CVehicle *Automobile_AsVehicle(CAutomobile *car) { return (CVehicle*)car; }
CDamageManager *Automobile_GetDamage(CVehicle *car) { return &AUTO(car)->Damage; }
void Bike_UpdateLeanMatrix(CEntity *bike) { Bike_CalculateLeanMatrixOf((CVehicle*)bike); }

// Vehicles constructed in a vehicle pool slot
CEntity *
Vehicle_NewParked(int32 mi, int32 kind)
{
	void *slot = CPool_New(Pools_GetVehiclePool());
	assert(slot);
	switch (kind) {
	case VEHICLE_PARKED_BOAT: Ctor_Boat(slot, mi, PARKED_VEHICLE); break;
	case VEHICLE_PARKED_BIKE: Ctor_Bike(slot, mi, PARKED_VEHICLE); break;
	default: Ctor_Automobile(slot, mi, PARKED_VEHICLE); break;
	}
	return (CEntity*)slot;
}

// A new automobile from the vehicle pool, nil when the pool is full
CAutomobile *
Automobile_New(int32 mi, uint8 createdBy)
{
	void *slot = CPool_New(Pools_GetVehiclePool());
	if (slot)
		Ctor_Automobile(slot, mi, createdBy);
	return (CAutomobile*)slot;
}

CVehicle *
Automobile_CreateInPool(uint16 model, uint8 createdBy)
{
	void *slot = CPool_New(Pools_GetVehiclePool());
	assert(slot);
	Ctor_Automobile(slot, model, createdBy);
	return (CVehicle*)slot;
}

CHeli *
Heli_New(int32 id, uint8 createdBy)
{
	void *slot = CPool_New(Pools_GetVehiclePool());
	assert(slot);
	Ctor_Heli(slot, id, createdBy);
	return (CHeli*)slot;
}

CTrain *
Train_New(int32 id, uint8 createdBy)
{
	void *slot = CPool_New(Pools_GetVehiclePool());
	assert(slot);
	Ctor_Train(slot, id, createdBy);
	return (CTrain*)slot;
}

CPlane *
Plane_New(int32 id, uint8 createdBy)
{
	void *slot = CPool_New(Pools_GetVehiclePool());
	assert(slot);
	Ctor_Plane(slot, id, createdBy);
	return (CPlane*)slot;
}

// Cop peds in the ped pool
CCopPed *
CopPed_CreateInPool(int32 copType)
{
	void *slot = CPool_New(Pools_GetPedPool());
	assert(slot);
	Ctor_CopPed(slot, copType, 0);
	return (CCopPed*)slot;
}

void
CopPed_DestroyInPool(CCopPed *cop)
{
	// Run the destructor, then free the pool slot
	Entity_DestructEntity((CEntity*)cop);
	CPool_Delete(Pools_GetPedPool(), cop);
}

void CopPed_Construct(CCopPed *cop, int32 copType) { Ctor_CopPed(cop, copType, 0); }

// The cutscene animation group, initialised before main as in the original static definition
CAnimBlendAssocGroup CutsceneMgr_ms_cutsceneAssociations;

#if !defined(_MSC_VER) && (defined(__GNUC__) || defined(__clang__))
static void CutsceneAssociations_InitialiseGlobal(void) __attribute__((constructor));
#endif
static void CutsceneAssociations_InitialiseGlobal(void)
{
	// Initialise the group and register its destruction at exit
	CutsceneMgr_ms_cutsceneAssociations = AnimGroup_InitStaticCutscene(&CutsceneMgr_ms_cutsceneAssociations);
}
#if defined(_MSC_VER)
#pragma section(".CRT$XCU",read)
__declspec(allocate(".CRT$XCU")) void (__cdecl *const CutsceneAssociations_globalInitializer)(void)=CutsceneAssociations_InitialiseGlobal;
#if defined(_M_IX86)
#pragma comment(linker,"/include:_CutsceneAssociations_globalInitializer")
#else
#pragma comment(linker,"/include:CutsceneAssociations_globalInitializer")
#endif
#elif !defined(__GNUC__) && !defined(__clang__)
#error "Register CutsceneAssociations_InitialiseGlobal with the platform C runtime startup"
#endif

// The ped animation callbacks that replays store by index
static void(*ReplayAnimCallbacks[])(CAnimBlendAssociation*, void*) =
{
	nil, &Ped_PedGetupCB, &Ped_PedStaggerCB, &Ped_PedEvadeCB, &Ped_FinishDieAnimCB,
	&Ped_FinishedWaitCB, &Ped_FinishLaunchCB, &Ped_FinishHitHeadCB, &Ped_PedAnimGetInCB, &Ped_PedAnimDoorOpenCB,
	&Ped_PedAnimPullPedOutCB, &Ped_PedAnimDoorCloseCB, &Ped_PedSetInCarCB, &Ped_PedSetOutCarCB, &Ped_PedAnimAlignCB,
	&Ped_PedSetDraggedOutCarCB, &Ped_PedAnimStepOutCarCB, &Ped_PedSetInTrainCB,
#ifdef GTA_TRAIN
	&Ped_PedSetOutTrainCB,
#endif
	&Ped_FinishedAttackCB,
	&Ped_FinishFightMoveCB, &PhonePutDownCB, &PhonePickUpCB, &Ped_PedAnimDoorCloseRollingCB, &Ped_FinishJumpCB,
	&Ped_PedLandCB, &Ped_RestoreHeadingRateCB, &Ped_PedSetQuickDraggedOutCarPositionCB, &Ped_PedSetDraggedOutCarPositionCB,
	&Ped_PedSetPreviousStateCB, &Ped_FinishedReloadCB, &Ped_PedSetGetInCarPositionCB,
	&Ped_PedAnimShuffleCB, &Ped_DeleteSunbatheIdleAnimCB, &StartTalkingOnMobileCB, &FinishTalkingOnMobileCB
};

uint8
Ped_FindReplayAnimCallbackID(void (*cb)(CAnimBlendAssociation*, void*))
{
	int i;

	// Look the callback up in the table
	for (i = 0; i < (int)(sizeof(ReplayAnimCallbacks) / sizeof(*ReplayAnimCallbacks)); i++){
		if (ReplayAnimCallbacks[i] == cb)
			return i;
	}

	return 0;
}

void (*Ped_GetReplayAnimCallback(uint8 id))(CAnimBlendAssociation*, void*)
{
	return ReplayAnimCallbacks[id];
}

// The pool entry sizes and save sizes that Pools.c needs
void
Pools_GetEntrySizes(uint32 *ped, uint32 *vehicle, uint32 *building, uint32 *treadable, uint32 *object, uint32 *dummy)
{
	*ped = sizeof(CPlayerPedStruct);
	*vehicle = sizeof(CAutomobileStruct);
	*building = sizeof(CEntityStruct);
	*treadable = sizeof(CEntityStruct);
	*object = sizeof(CCutsceneObjectStruct);
	*dummy = sizeof(CDummyPedStruct);
}
uint32 Pools_PlayerPedSaveSize(void) { return PlayerPed_nSaveStructSize; }
uint32 Pools_AutomobileSaveSize(void) { return Automobile_nSaveStructSize; }
uint32 Pools_BoatSaveSize(void) { return Boat_nSaveStructSize; }
uint32 Pools_BikeSaveSize(void) { return Bike_nSaveStructSize; }

// Ped entry points
int32 Ped_GetNumNearPeds(CEntity *ped) { return PED(ped)->m_numNearPeds; }
CEntity *Ped_GetNearPed(CEntity *ped, int32 index) { return (CEntity*)PED(ped)->m_nearPeds[index]; }
bool Ped_IsPlayer(CEntity *ped) { return PedLogic_IsPlayer(PED(ped)); }
CPedData *Ped_GetData(CPed *ped) { return PED(ped); }
CEntity *Ped_AsEntity(CPed *ped) { return (CEntity*)ped; }
CPed *Ped_FromEntity(CEntity *entity) { return (CPed*)entity; }
bool Ped_IsPedPointerValid(CPed *ped) { return IsPedPointerValid(ped); }
bool Ped_DyingOrDead(CPed *ped) { return PedLogic_DyingOrDead(PED(ped)); }
bool Ped_IsGangMember(CPed *ped) { return PedLogic_IsGangMember(PED(ped)); }
void Ped_SetObjectiveToPos(CPed *ped, int32 objective, const CVector *pos) { Ped_SetObjectivePos(ped, objective, *pos); }

void
Ped_SetFindPathAndFlee(CEntity *ped, CEntity *fleeFrom, int32 time)
{
	Ped_SetFleeEntity(ped, fleeFrom, time);
	PED(ped)->bUsePedNodeSeek = true;
	PED(ped)->m_pNextPathNode = nil;
}

void
Ped_SetFleePosition(CEntity *ped, float x, float y, int32 time)
{
	CVector2D from = { x, y };
	Ped_SetFleeV2((CPed*)ped, from, time);
}

void
Ped_SetPedState(CEntity *ped, int32 state)
{
	// Leaving the follow path state clears the path
	if (PED(ped)->m_nPedState == PED_FOLLOW_PATH && state != PED_FOLLOW_PATH)
		Ped_ClearFollowPath((CPed*)ped);
	PED(ped)->m_nPedState = state;
}

int32
Ped_GetLocalDirection(CEntity *ped, float x, float y)
{
	CVector2D offset = { x, y };
	return Ped_GetLocalDirectionV((CPed*)ped, offset);
}

void Ped_GetFormationPosition(CPed *ped, CVector *out) { *out = Ped_GetFormationPositionV(ped); }
void Ped_SetDieDefault(CPed *ped) { Ped_SetDie(ped, ANIM_STD_KO_FRONT, 4.0f, 0.0f); }
void Ped_GetPositionToOpenCarDoor(CVehicle *veh, uint32 component, CVector *out) { *out = Ped_GetPositionToOpenCarDoorV(veh, component); }
void Ped_ClearDuck(CPed *ped) { Ped_ClearDuckEx(ped, false); }
uint16 *Ped_GetEnterCarRangeMultiplierPtr(void) { return &Ped_nEnterCarRangeMultiplier; }
uint16 *Ped_GetThreatReactionRangeMultiplierPtr(void) { return &Ped_nThreatReactionRangeMultiplier; }

void
Ped_TransformToNode(CPed *ped, CVector *pos, int32 node)
{
	RpHAnimHierarchy *hier = (RpHAnimHierarchy*)GetAnimHierarchyFromSkinClump(ENT(ped)->m_rwObject);
	int32 idx = RpHAnimIDGetIndex(hier, PED(ped)->m_pFrames[node]->nodeID);
	RwMatrix *mats = RpHAnimHierarchyGetMatrixArray(hier);
	RwV3dTransformPoints((RwV3d*)pos, (RwV3d*)pos, 1, &mats[idx]);
}

void
Ped_SetWeaponLockOnTarget(CPed *ped, CEntity *target)
{
	// Move the reference from the old target to the new one
	if (PED(ped)->m_pPointGunAt)
		References_CleanUpOldReference(PED(ped)->m_pPointGunAt, &PED(ped)->m_pPointGunAt);

	PED(ped)->m_pPointGunAt = target;
	if (target)
		References_RegisterReference(target, &PED(ped)->m_pPointGunAt);
}

void (*Ped_GetRestoreHeadingRateCB(void))(CAnimBlendAssociation*, void*) { return Ped_RestoreHeadingRateCB; }
void (*Ped_GetFinishJumpCB(void))(CAnimBlendAssociation*, void*) { return Ped_FinishJumpCB; }
void (*Ped_GetPedAnimDoorCloseRollingCB(void))(CAnimBlendAssociation*, void*) { return Ped_PedAnimDoorCloseRollingCB; }
//- rouz edit (Claude)
