//+ rouz edit (Claude)
// Entity dispatch on m_entClass, replacing the vtable of CEntity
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
#include "Phones.h" // rouz edit (Claude)

static_assert(!__is_polymorphic(CEntity), "entities have no vtable");

void
CEntity::DestructEntity(void)
{
	switch(m_entClass){
	case ENTCLASS_ENTITY: ((CEntity*)this)->~CEntity(); break;
	case ENTCLASS_BUILDING: ((CBuilding*)this)->~CBuilding(); break;
	case ENTCLASS_TREADABLE: ((CTreadable*)this)->~CTreadable(); break;
	case ENTCLASS_SOLID: ((CSolid*)this)->~CSolid(); break;
	case ENTCLASS_DUMMY: ((CDummy*)this)->~CDummy(); break;
	case ENTCLASS_DUMMYOBJECT: ((CDummyObject*)this)->~CDummyObject(); break;
	case ENTCLASS_PHYSICAL: ((CPhysical*)this)->~CPhysical(); break;
	case ENTCLASS_OBJECT: ((CObject*)this)->~CObject(); break;
	case ENTCLASS_CUTSCENEOBJECT: ((CCutsceneObject*)this)->~CCutsceneObject(); break;
	case ENTCLASS_PROJECTILE: ((CProjectile*)this)->~CProjectile(); break;
	case ENTCLASS_STINGERSEGMENT: ((CStingerSegment*)this)->~CStingerSegment(); break;
	case ENTCLASS_PED: ((CPed*)this)->~CPed(); break;
	case ENTCLASS_PLAYERPED: ((CPlayerPed*)this)->~CPlayerPed(); break;
	case ENTCLASS_CIVILIANPED: ((CCivilianPed*)this)->~CCivilianPed(); break;
	case ENTCLASS_COPPED: ((CCopPed*)this)->~CCopPed(); break;
	case ENTCLASS_EMERGENCYPED: ((CEmergencyPed*)this)->~CEmergencyPed(); break;
	case ENTCLASS_VEHICLE: ((CVehicle*)this)->~CVehicle(); break;
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->~CAutomobile(); break;
	case ENTCLASS_BIKE: ((CBike*)this)->~CBike(); break;
	case ENTCLASS_BOAT: ((CBoat*)this)->~CBoat(); break;
	case ENTCLASS_HELI: ((CHeli*)this)->~CHeli(); break;
	case ENTCLASS_PLANE: ((CPlane*)this)->~CPlane(); break;
	case ENTCLASS_TRAIN: ((CTrain*)this)->~CTrain(); break;
	default: assert(0 && "unknown entity class"); break;
	}
}

void
CEntity::Add(void)
{
	switch(m_entClass){
	case ENTCLASS_BUILDING: ((CBuilding*)this)->Add_Impl(); return;
	case ENTCLASS_TREADABLE: ((CTreadable*)this)->Add_Impl(); return;
	case ENTCLASS_SOLID: ((CSolid*)this)->Add_Impl(); return;
	case ENTCLASS_DUMMY: ((CDummy*)this)->Add_Impl(); return;
	case ENTCLASS_DUMMYOBJECT: ((CDummyObject*)this)->Add_Impl(); return;
	case ENTCLASS_PHYSICAL: ((CPhysical*)this)->Add_Impl(); return;
	case ENTCLASS_OBJECT: ((CObject*)this)->Add_Impl(); return;
	case ENTCLASS_CUTSCENEOBJECT: ((CCutsceneObject*)this)->Add_Impl(); return;
	case ENTCLASS_PROJECTILE: ((CProjectile*)this)->Add_Impl(); return;
	case ENTCLASS_STINGERSEGMENT: ((CStingerSegment*)this)->Add_Impl(); return;
	case ENTCLASS_PED: ((CPed*)this)->Add_Impl(); return;
	case ENTCLASS_PLAYERPED: ((CPlayerPed*)this)->Add_Impl(); return;
	case ENTCLASS_CIVILIANPED: ((CCivilianPed*)this)->Add_Impl(); return;
	case ENTCLASS_COPPED: ((CCopPed*)this)->Add_Impl(); return;
	case ENTCLASS_EMERGENCYPED: ((CEmergencyPed*)this)->Add_Impl(); return;
	case ENTCLASS_VEHICLE: ((CVehicle*)this)->Add_Impl(); return;
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->Add_Impl(); return;
	case ENTCLASS_BIKE: ((CBike*)this)->Add_Impl(); return;
	case ENTCLASS_BOAT: ((CBoat*)this)->Add_Impl(); return;
	case ENTCLASS_HELI: ((CHeli*)this)->Add_Impl(); return;
	case ENTCLASS_PLANE: ((CPlane*)this)->Add_Impl(); return;
	case ENTCLASS_TRAIN: ((CTrain*)this)->Add_Impl(); return;
	default: Add_Impl(); return;
	}
}

void
CEntity::CreateRwObject(void)
{
	switch(m_entClass){
	case ENTCLASS_BUILDING: ((CBuilding*)this)->CreateRwObject_Impl(); return;
	case ENTCLASS_TREADABLE: ((CTreadable*)this)->CreateRwObject_Impl(); return;
	case ENTCLASS_SOLID: ((CSolid*)this)->CreateRwObject_Impl(); return;
	case ENTCLASS_DUMMY: ((CDummy*)this)->CreateRwObject_Impl(); return;
	case ENTCLASS_DUMMYOBJECT: ((CDummyObject*)this)->CreateRwObject_Impl(); return;
	case ENTCLASS_PHYSICAL: ((CPhysical*)this)->CreateRwObject_Impl(); return;
	case ENTCLASS_OBJECT: ((CObject*)this)->CreateRwObject_Impl(); return;
	case ENTCLASS_CUTSCENEOBJECT: ((CCutsceneObject*)this)->CreateRwObject_Impl(); return;
	case ENTCLASS_PROJECTILE: ((CProjectile*)this)->CreateRwObject_Impl(); return;
	case ENTCLASS_STINGERSEGMENT: ((CStingerSegment*)this)->CreateRwObject_Impl(); return;
	case ENTCLASS_PED: ((CPed*)this)->CreateRwObject_Impl(); return;
	case ENTCLASS_PLAYERPED: ((CPlayerPed*)this)->CreateRwObject_Impl(); return;
	case ENTCLASS_CIVILIANPED: ((CCivilianPed*)this)->CreateRwObject_Impl(); return;
	case ENTCLASS_COPPED: ((CCopPed*)this)->CreateRwObject_Impl(); return;
	case ENTCLASS_EMERGENCYPED: ((CEmergencyPed*)this)->CreateRwObject_Impl(); return;
	case ENTCLASS_VEHICLE: ((CVehicle*)this)->CreateRwObject_Impl(); return;
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->CreateRwObject_Impl(); return;
	case ENTCLASS_BIKE: ((CBike*)this)->CreateRwObject_Impl(); return;
	case ENTCLASS_BOAT: ((CBoat*)this)->CreateRwObject_Impl(); return;
	case ENTCLASS_HELI: ((CHeli*)this)->CreateRwObject_Impl(); return;
	case ENTCLASS_PLANE: ((CPlane*)this)->CreateRwObject_Impl(); return;
	case ENTCLASS_TRAIN: ((CTrain*)this)->CreateRwObject_Impl(); return;
	default: CreateRwObject_Impl(); return;
	}
}

void
CEntity::DeleteRwObject(void)
{
	switch(m_entClass){
	case ENTCLASS_BUILDING: ((CBuilding*)this)->DeleteRwObject_Impl(); return;
	case ENTCLASS_TREADABLE: ((CTreadable*)this)->DeleteRwObject_Impl(); return;
	case ENTCLASS_SOLID: ((CSolid*)this)->DeleteRwObject_Impl(); return;
	case ENTCLASS_DUMMY: ((CDummy*)this)->DeleteRwObject_Impl(); return;
	case ENTCLASS_DUMMYOBJECT: ((CDummyObject*)this)->DeleteRwObject_Impl(); return;
	case ENTCLASS_PHYSICAL: ((CPhysical*)this)->DeleteRwObject_Impl(); return;
	case ENTCLASS_OBJECT: ((CObject*)this)->DeleteRwObject_Impl(); return;
	case ENTCLASS_CUTSCENEOBJECT: ((CCutsceneObject*)this)->DeleteRwObject_Impl(); return;
	case ENTCLASS_PROJECTILE: ((CProjectile*)this)->DeleteRwObject_Impl(); return;
	case ENTCLASS_STINGERSEGMENT: ((CStingerSegment*)this)->DeleteRwObject_Impl(); return;
	case ENTCLASS_PED: ((CPed*)this)->DeleteRwObject_Impl(); return;
	case ENTCLASS_PLAYERPED: ((CPlayerPed*)this)->DeleteRwObject_Impl(); return;
	case ENTCLASS_CIVILIANPED: ((CCivilianPed*)this)->DeleteRwObject_Impl(); return;
	case ENTCLASS_COPPED: ((CCopPed*)this)->DeleteRwObject_Impl(); return;
	case ENTCLASS_EMERGENCYPED: ((CEmergencyPed*)this)->DeleteRwObject_Impl(); return;
	case ENTCLASS_VEHICLE: ((CVehicle*)this)->DeleteRwObject_Impl(); return;
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->DeleteRwObject_Impl(); return;
	case ENTCLASS_BIKE: ((CBike*)this)->DeleteRwObject_Impl(); return;
	case ENTCLASS_BOAT: ((CBoat*)this)->DeleteRwObject_Impl(); return;
	case ENTCLASS_HELI: ((CHeli*)this)->DeleteRwObject_Impl(); return;
	case ENTCLASS_PLANE: ((CPlane*)this)->DeleteRwObject_Impl(); return;
	case ENTCLASS_TRAIN: ((CTrain*)this)->DeleteRwObject_Impl(); return;
	default: DeleteRwObject_Impl(); return;
	}
}

void
CEntity::FlagToDestroyWhenNextProcessed(void)
{
	switch(m_entClass){
	case ENTCLASS_BUILDING: ((CBuilding*)this)->FlagToDestroyWhenNextProcessed_Impl(); return;
	case ENTCLASS_TREADABLE: ((CTreadable*)this)->FlagToDestroyWhenNextProcessed_Impl(); return;
	case ENTCLASS_SOLID: ((CSolid*)this)->FlagToDestroyWhenNextProcessed_Impl(); return;
	case ENTCLASS_DUMMY: ((CDummy*)this)->FlagToDestroyWhenNextProcessed_Impl(); return;
	case ENTCLASS_DUMMYOBJECT: ((CDummyObject*)this)->FlagToDestroyWhenNextProcessed_Impl(); return;
	case ENTCLASS_PHYSICAL: ((CPhysical*)this)->FlagToDestroyWhenNextProcessed_Impl(); return;
	case ENTCLASS_OBJECT: ((CObject*)this)->FlagToDestroyWhenNextProcessed_Impl(); return;
	case ENTCLASS_CUTSCENEOBJECT: ((CCutsceneObject*)this)->FlagToDestroyWhenNextProcessed_Impl(); return;
	case ENTCLASS_PROJECTILE: ((CProjectile*)this)->FlagToDestroyWhenNextProcessed_Impl(); return;
	case ENTCLASS_STINGERSEGMENT: ((CStingerSegment*)this)->FlagToDestroyWhenNextProcessed_Impl(); return;
	case ENTCLASS_PED: ((CPed*)this)->FlagToDestroyWhenNextProcessed_Impl(); return;
	case ENTCLASS_PLAYERPED: ((CPlayerPed*)this)->FlagToDestroyWhenNextProcessed_Impl(); return;
	case ENTCLASS_CIVILIANPED: ((CCivilianPed*)this)->FlagToDestroyWhenNextProcessed_Impl(); return;
	case ENTCLASS_COPPED: ((CCopPed*)this)->FlagToDestroyWhenNextProcessed_Impl(); return;
	case ENTCLASS_EMERGENCYPED: ((CEmergencyPed*)this)->FlagToDestroyWhenNextProcessed_Impl(); return;
	case ENTCLASS_VEHICLE: ((CVehicle*)this)->FlagToDestroyWhenNextProcessed_Impl(); return;
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->FlagToDestroyWhenNextProcessed_Impl(); return;
	case ENTCLASS_BIKE: ((CBike*)this)->FlagToDestroyWhenNextProcessed_Impl(); return;
	case ENTCLASS_BOAT: ((CBoat*)this)->FlagToDestroyWhenNextProcessed_Impl(); return;
	case ENTCLASS_HELI: ((CHeli*)this)->FlagToDestroyWhenNextProcessed_Impl(); return;
	case ENTCLASS_PLANE: ((CPlane*)this)->FlagToDestroyWhenNextProcessed_Impl(); return;
	case ENTCLASS_TRAIN: ((CTrain*)this)->FlagToDestroyWhenNextProcessed_Impl(); return;
	default: FlagToDestroyWhenNextProcessed_Impl(); return;
	}
}

CRect
CEntity::GetBoundRect(void)
{
	switch(m_entClass){
	case ENTCLASS_BUILDING: return ((CBuilding*)this)->GetBoundRect_Impl();
	case ENTCLASS_TREADABLE: return ((CTreadable*)this)->GetBoundRect_Impl();
	case ENTCLASS_SOLID: return ((CSolid*)this)->GetBoundRect_Impl();
	case ENTCLASS_DUMMY: return ((CDummy*)this)->GetBoundRect_Impl();
	case ENTCLASS_DUMMYOBJECT: return ((CDummyObject*)this)->GetBoundRect_Impl();
	case ENTCLASS_PHYSICAL: return ((CPhysical*)this)->GetBoundRect_Impl();
	case ENTCLASS_OBJECT: return ((CObject*)this)->GetBoundRect_Impl();
	case ENTCLASS_CUTSCENEOBJECT: return ((CCutsceneObject*)this)->GetBoundRect_Impl();
	case ENTCLASS_PROJECTILE: return ((CProjectile*)this)->GetBoundRect_Impl();
	case ENTCLASS_STINGERSEGMENT: return ((CStingerSegment*)this)->GetBoundRect_Impl();
	case ENTCLASS_PED: return ((CPed*)this)->GetBoundRect_Impl();
	case ENTCLASS_PLAYERPED: return ((CPlayerPed*)this)->GetBoundRect_Impl();
	case ENTCLASS_CIVILIANPED: return ((CCivilianPed*)this)->GetBoundRect_Impl();
	case ENTCLASS_COPPED: return ((CCopPed*)this)->GetBoundRect_Impl();
	case ENTCLASS_EMERGENCYPED: return ((CEmergencyPed*)this)->GetBoundRect_Impl();
	case ENTCLASS_VEHICLE: return ((CVehicle*)this)->GetBoundRect_Impl();
	case ENTCLASS_AUTOMOBILE: return ((CAutomobile*)this)->GetBoundRect_Impl();
	case ENTCLASS_BIKE: return ((CBike*)this)->GetBoundRect_Impl();
	case ENTCLASS_BOAT: return ((CBoat*)this)->GetBoundRect_Impl();
	case ENTCLASS_HELI: return ((CHeli*)this)->GetBoundRect_Impl();
	case ENTCLASS_PLANE: return ((CPlane*)this)->GetBoundRect_Impl();
	case ENTCLASS_TRAIN: return ((CTrain*)this)->GetBoundRect_Impl();
	default: return GetBoundRect_Impl();
	}
}

void
CEntity::PreRender(void)
{
	switch(m_entClass){
	case ENTCLASS_BUILDING: ((CBuilding*)this)->PreRender_Impl(); return;
	case ENTCLASS_TREADABLE: ((CTreadable*)this)->PreRender_Impl(); return;
	case ENTCLASS_SOLID: ((CSolid*)this)->PreRender_Impl(); return;
	case ENTCLASS_DUMMY: ((CDummy*)this)->PreRender_Impl(); return;
	case ENTCLASS_DUMMYOBJECT: ((CDummyObject*)this)->PreRender_Impl(); return;
	case ENTCLASS_PHYSICAL: ((CPhysical*)this)->PreRender_Impl(); return;
	case ENTCLASS_OBJECT: ((CObject*)this)->PreRender_Impl(); return;
	case ENTCLASS_CUTSCENEOBJECT: ((CCutsceneObject*)this)->PreRender_Impl(); return;
	case ENTCLASS_PROJECTILE: ((CProjectile*)this)->PreRender_Impl(); return;
	case ENTCLASS_STINGERSEGMENT: ((CStingerSegment*)this)->PreRender_Impl(); return;
	case ENTCLASS_PED: ((CPed*)this)->PreRender_Impl(); return;
	case ENTCLASS_PLAYERPED: ((CPlayerPed*)this)->PreRender_Impl(); return;
	case ENTCLASS_CIVILIANPED: ((CCivilianPed*)this)->PreRender_Impl(); return;
	case ENTCLASS_COPPED: ((CCopPed*)this)->PreRender_Impl(); return;
	case ENTCLASS_EMERGENCYPED: ((CEmergencyPed*)this)->PreRender_Impl(); return;
	case ENTCLASS_VEHICLE: ((CVehicle*)this)->PreRender_Impl(); return;
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->PreRender_Impl(); return;
	case ENTCLASS_BIKE: ((CBike*)this)->PreRender_Impl(); return;
	case ENTCLASS_BOAT: ((CBoat*)this)->PreRender_Impl(); return;
	case ENTCLASS_HELI: ((CHeli*)this)->PreRender_Impl(); return;
	case ENTCLASS_PLANE: ((CPlane*)this)->PreRender_Impl(); return;
	case ENTCLASS_TRAIN: ((CTrain*)this)->PreRender_Impl(); return;
	default: PreRender_Impl(); return;
	}
}

void
CEntity::ProcessCollision(void)
{
	switch(m_entClass){
	case ENTCLASS_BUILDING: ((CBuilding*)this)->ProcessCollision_Impl(); return;
	case ENTCLASS_TREADABLE: ((CTreadable*)this)->ProcessCollision_Impl(); return;
	case ENTCLASS_SOLID: ((CSolid*)this)->ProcessCollision_Impl(); return;
	case ENTCLASS_DUMMY: ((CDummy*)this)->ProcessCollision_Impl(); return;
	case ENTCLASS_DUMMYOBJECT: ((CDummyObject*)this)->ProcessCollision_Impl(); return;
	case ENTCLASS_PHYSICAL: ((CPhysical*)this)->ProcessCollision_Impl(); return;
	case ENTCLASS_OBJECT: ((CObject*)this)->ProcessCollision_Impl(); return;
	case ENTCLASS_CUTSCENEOBJECT: ((CCutsceneObject*)this)->ProcessCollision_Impl(); return;
	case ENTCLASS_PROJECTILE: ((CProjectile*)this)->ProcessCollision_Impl(); return;
	case ENTCLASS_STINGERSEGMENT: ((CStingerSegment*)this)->ProcessCollision_Impl(); return;
	case ENTCLASS_PED: ((CPed*)this)->ProcessCollision_Impl(); return;
	case ENTCLASS_PLAYERPED: ((CPlayerPed*)this)->ProcessCollision_Impl(); return;
	case ENTCLASS_CIVILIANPED: ((CCivilianPed*)this)->ProcessCollision_Impl(); return;
	case ENTCLASS_COPPED: ((CCopPed*)this)->ProcessCollision_Impl(); return;
	case ENTCLASS_EMERGENCYPED: ((CEmergencyPed*)this)->ProcessCollision_Impl(); return;
	case ENTCLASS_VEHICLE: ((CVehicle*)this)->ProcessCollision_Impl(); return;
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->ProcessCollision_Impl(); return;
	case ENTCLASS_BIKE: ((CBike*)this)->ProcessCollision_Impl(); return;
	case ENTCLASS_BOAT: ((CBoat*)this)->ProcessCollision_Impl(); return;
	case ENTCLASS_HELI: ((CHeli*)this)->ProcessCollision_Impl(); return;
	case ENTCLASS_PLANE: ((CPlane*)this)->ProcessCollision_Impl(); return;
	case ENTCLASS_TRAIN: ((CTrain*)this)->ProcessCollision_Impl(); return;
	default: ProcessCollision_Impl(); return;
	}
}

void
CEntity::ProcessControl(void)
{
	switch(m_entClass){
	case ENTCLASS_BUILDING: ((CBuilding*)this)->ProcessControl_Impl(); return;
	case ENTCLASS_TREADABLE: ((CTreadable*)this)->ProcessControl_Impl(); return;
	case ENTCLASS_SOLID: ((CSolid*)this)->ProcessControl_Impl(); return;
	case ENTCLASS_DUMMY: ((CDummy*)this)->ProcessControl_Impl(); return;
	case ENTCLASS_DUMMYOBJECT: ((CDummyObject*)this)->ProcessControl_Impl(); return;
	case ENTCLASS_PHYSICAL: ((CPhysical*)this)->ProcessControl_Impl(); return;
	case ENTCLASS_OBJECT: ((CObject*)this)->ProcessControl_Impl(); return;
	case ENTCLASS_CUTSCENEOBJECT: ((CCutsceneObject*)this)->ProcessControl_Impl(); return;
	case ENTCLASS_PROJECTILE: ((CProjectile*)this)->ProcessControl_Impl(); return;
	case ENTCLASS_STINGERSEGMENT: ((CStingerSegment*)this)->ProcessControl_Impl(); return;
	case ENTCLASS_PED: ((CPed*)this)->ProcessControl_Impl(); return;
	case ENTCLASS_PLAYERPED: ((CPlayerPed*)this)->ProcessControl_Impl(); return;
	case ENTCLASS_CIVILIANPED: ((CCivilianPed*)this)->ProcessControl_Impl(); return;
	case ENTCLASS_COPPED: ((CCopPed*)this)->ProcessControl_Impl(); return;
	case ENTCLASS_EMERGENCYPED: ((CEmergencyPed*)this)->ProcessControl_Impl(); return;
	case ENTCLASS_VEHICLE: ((CVehicle*)this)->ProcessControl_Impl(); return;
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->ProcessControl_Impl(); return;
	case ENTCLASS_BIKE: ((CBike*)this)->ProcessControl_Impl(); return;
	case ENTCLASS_BOAT: ((CBoat*)this)->ProcessControl_Impl(); return;
	case ENTCLASS_HELI: ((CHeli*)this)->ProcessControl_Impl(); return;
	case ENTCLASS_PLANE: ((CPlane*)this)->ProcessControl_Impl(); return;
	case ENTCLASS_TRAIN: ((CTrain*)this)->ProcessControl_Impl(); return;
	default: ProcessControl_Impl(); return;
	}
}

void
CEntity::ProcessShift(void)
{
	switch(m_entClass){
	case ENTCLASS_BUILDING: ((CBuilding*)this)->ProcessShift_Impl(); return;
	case ENTCLASS_TREADABLE: ((CTreadable*)this)->ProcessShift_Impl(); return;
	case ENTCLASS_SOLID: ((CSolid*)this)->ProcessShift_Impl(); return;
	case ENTCLASS_DUMMY: ((CDummy*)this)->ProcessShift_Impl(); return;
	case ENTCLASS_DUMMYOBJECT: ((CDummyObject*)this)->ProcessShift_Impl(); return;
	case ENTCLASS_PHYSICAL: ((CPhysical*)this)->ProcessShift_Impl(); return;
	case ENTCLASS_OBJECT: ((CObject*)this)->ProcessShift_Impl(); return;
	case ENTCLASS_CUTSCENEOBJECT: ((CCutsceneObject*)this)->ProcessShift_Impl(); return;
	case ENTCLASS_PROJECTILE: ((CProjectile*)this)->ProcessShift_Impl(); return;
	case ENTCLASS_STINGERSEGMENT: ((CStingerSegment*)this)->ProcessShift_Impl(); return;
	case ENTCLASS_PED: ((CPed*)this)->ProcessShift_Impl(); return;
	case ENTCLASS_PLAYERPED: ((CPlayerPed*)this)->ProcessShift_Impl(); return;
	case ENTCLASS_CIVILIANPED: ((CCivilianPed*)this)->ProcessShift_Impl(); return;
	case ENTCLASS_COPPED: ((CCopPed*)this)->ProcessShift_Impl(); return;
	case ENTCLASS_EMERGENCYPED: ((CEmergencyPed*)this)->ProcessShift_Impl(); return;
	case ENTCLASS_VEHICLE: ((CVehicle*)this)->ProcessShift_Impl(); return;
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->ProcessShift_Impl(); return;
	case ENTCLASS_BIKE: ((CBike*)this)->ProcessShift_Impl(); return;
	case ENTCLASS_BOAT: ((CBoat*)this)->ProcessShift_Impl(); return;
	case ENTCLASS_HELI: ((CHeli*)this)->ProcessShift_Impl(); return;
	case ENTCLASS_PLANE: ((CPlane*)this)->ProcessShift_Impl(); return;
	case ENTCLASS_TRAIN: ((CTrain*)this)->ProcessShift_Impl(); return;
	default: ProcessShift_Impl(); return;
	}
}

void
CEntity::Remove(void)
{
	switch(m_entClass){
	case ENTCLASS_BUILDING: ((CBuilding*)this)->Remove_Impl(); return;
	case ENTCLASS_TREADABLE: ((CTreadable*)this)->Remove_Impl(); return;
	case ENTCLASS_SOLID: ((CSolid*)this)->Remove_Impl(); return;
	case ENTCLASS_DUMMY: ((CDummy*)this)->Remove_Impl(); return;
	case ENTCLASS_DUMMYOBJECT: ((CDummyObject*)this)->Remove_Impl(); return;
	case ENTCLASS_PHYSICAL: ((CPhysical*)this)->Remove_Impl(); return;
	case ENTCLASS_OBJECT: ((CObject*)this)->Remove_Impl(); return;
	case ENTCLASS_CUTSCENEOBJECT: ((CCutsceneObject*)this)->Remove_Impl(); return;
	case ENTCLASS_PROJECTILE: ((CProjectile*)this)->Remove_Impl(); return;
	case ENTCLASS_STINGERSEGMENT: ((CStingerSegment*)this)->Remove_Impl(); return;
	case ENTCLASS_PED: ((CPed*)this)->Remove_Impl(); return;
	case ENTCLASS_PLAYERPED: ((CPlayerPed*)this)->Remove_Impl(); return;
	case ENTCLASS_CIVILIANPED: ((CCivilianPed*)this)->Remove_Impl(); return;
	case ENTCLASS_COPPED: ((CCopPed*)this)->Remove_Impl(); return;
	case ENTCLASS_EMERGENCYPED: ((CEmergencyPed*)this)->Remove_Impl(); return;
	case ENTCLASS_VEHICLE: ((CVehicle*)this)->Remove_Impl(); return;
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->Remove_Impl(); return;
	case ENTCLASS_BIKE: ((CBike*)this)->Remove_Impl(); return;
	case ENTCLASS_BOAT: ((CBoat*)this)->Remove_Impl(); return;
	case ENTCLASS_HELI: ((CHeli*)this)->Remove_Impl(); return;
	case ENTCLASS_PLANE: ((CPlane*)this)->Remove_Impl(); return;
	case ENTCLASS_TRAIN: ((CTrain*)this)->Remove_Impl(); return;
	default: Remove_Impl(); return;
	}
}

void
CEntity::RemoveLighting(bool arg0)
{
	switch(m_entClass){
	case ENTCLASS_BUILDING: ((CBuilding*)this)->RemoveLighting_Impl(arg0); return;
	case ENTCLASS_TREADABLE: ((CTreadable*)this)->RemoveLighting_Impl(arg0); return;
	case ENTCLASS_SOLID: ((CSolid*)this)->RemoveLighting_Impl(arg0); return;
	case ENTCLASS_DUMMY: ((CDummy*)this)->RemoveLighting_Impl(arg0); return;
	case ENTCLASS_DUMMYOBJECT: ((CDummyObject*)this)->RemoveLighting_Impl(arg0); return;
	case ENTCLASS_PHYSICAL: ((CPhysical*)this)->RemoveLighting_Impl(arg0); return;
	case ENTCLASS_OBJECT: ((CObject*)this)->RemoveLighting_Impl(arg0); return;
	case ENTCLASS_CUTSCENEOBJECT: ((CCutsceneObject*)this)->RemoveLighting_Impl(arg0); return;
	case ENTCLASS_PROJECTILE: ((CProjectile*)this)->RemoveLighting_Impl(arg0); return;
	case ENTCLASS_STINGERSEGMENT: ((CStingerSegment*)this)->RemoveLighting_Impl(arg0); return;
	case ENTCLASS_PED: ((CPed*)this)->RemoveLighting_Impl(arg0); return;
	case ENTCLASS_PLAYERPED: ((CPlayerPed*)this)->RemoveLighting_Impl(arg0); return;
	case ENTCLASS_CIVILIANPED: ((CCivilianPed*)this)->RemoveLighting_Impl(arg0); return;
	case ENTCLASS_COPPED: ((CCopPed*)this)->RemoveLighting_Impl(arg0); return;
	case ENTCLASS_EMERGENCYPED: ((CEmergencyPed*)this)->RemoveLighting_Impl(arg0); return;
	case ENTCLASS_VEHICLE: ((CVehicle*)this)->RemoveLighting_Impl(arg0); return;
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->RemoveLighting_Impl(arg0); return;
	case ENTCLASS_BIKE: ((CBike*)this)->RemoveLighting_Impl(arg0); return;
	case ENTCLASS_BOAT: ((CBoat*)this)->RemoveLighting_Impl(arg0); return;
	case ENTCLASS_HELI: ((CHeli*)this)->RemoveLighting_Impl(arg0); return;
	case ENTCLASS_PLANE: ((CPlane*)this)->RemoveLighting_Impl(arg0); return;
	case ENTCLASS_TRAIN: ((CTrain*)this)->RemoveLighting_Impl(arg0); return;
	default: RemoveLighting_Impl(arg0); return;
	}
}

void
CEntity::Render(void)
{
	switch(m_entClass){
	case ENTCLASS_BUILDING: ((CBuilding*)this)->Render_Impl(); return;
	case ENTCLASS_TREADABLE: ((CTreadable*)this)->Render_Impl(); return;
	case ENTCLASS_SOLID: ((CSolid*)this)->Render_Impl(); return;
	case ENTCLASS_DUMMY: ((CDummy*)this)->Render_Impl(); return;
	case ENTCLASS_DUMMYOBJECT: ((CDummyObject*)this)->Render_Impl(); return;
	case ENTCLASS_PHYSICAL: ((CPhysical*)this)->Render_Impl(); return;
	case ENTCLASS_OBJECT: ((CObject*)this)->Render_Impl(); return;
	case ENTCLASS_CUTSCENEOBJECT: ((CCutsceneObject*)this)->Render_Impl(); return;
	case ENTCLASS_PROJECTILE: ((CProjectile*)this)->Render_Impl(); return;
	case ENTCLASS_STINGERSEGMENT: ((CStingerSegment*)this)->Render_Impl(); return;
	case ENTCLASS_PED: ((CPed*)this)->Render_Impl(); return;
	case ENTCLASS_PLAYERPED: ((CPlayerPed*)this)->Render_Impl(); return;
	case ENTCLASS_CIVILIANPED: ((CCivilianPed*)this)->Render_Impl(); return;
	case ENTCLASS_COPPED: ((CCopPed*)this)->Render_Impl(); return;
	case ENTCLASS_EMERGENCYPED: ((CEmergencyPed*)this)->Render_Impl(); return;
	case ENTCLASS_VEHICLE: ((CVehicle*)this)->Render_Impl(); return;
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->Render_Impl(); return;
	case ENTCLASS_BIKE: ((CBike*)this)->Render_Impl(); return;
	case ENTCLASS_BOAT: ((CBoat*)this)->Render_Impl(); return;
	case ENTCLASS_HELI: ((CHeli*)this)->Render_Impl(); return;
	case ENTCLASS_PLANE: ((CPlane*)this)->Render_Impl(); return;
	case ENTCLASS_TRAIN: ((CTrain*)this)->Render_Impl(); return;
	default: Render_Impl(); return;
	}
}

void
CEntity::SetModelIndex(uint32 id)
{
	switch(m_entClass){
	case ENTCLASS_BUILDING: ((CBuilding*)this)->SetModelIndex_Impl(id); return;
	case ENTCLASS_TREADABLE: ((CTreadable*)this)->SetModelIndex_Impl(id); return;
	case ENTCLASS_SOLID: ((CSolid*)this)->SetModelIndex_Impl(id); return;
	case ENTCLASS_DUMMY: ((CDummy*)this)->SetModelIndex_Impl(id); return;
	case ENTCLASS_DUMMYOBJECT: ((CDummyObject*)this)->SetModelIndex_Impl(id); return;
	case ENTCLASS_PHYSICAL: ((CPhysical*)this)->SetModelIndex_Impl(id); return;
	case ENTCLASS_OBJECT: ((CObject*)this)->SetModelIndex_Impl(id); return;
	case ENTCLASS_CUTSCENEOBJECT: ((CCutsceneObject*)this)->SetModelIndex_Impl(id); return;
	case ENTCLASS_PROJECTILE: ((CProjectile*)this)->SetModelIndex_Impl(id); return;
	case ENTCLASS_STINGERSEGMENT: ((CStingerSegment*)this)->SetModelIndex_Impl(id); return;
	case ENTCLASS_PED: ((CPed*)this)->SetModelIndex_Impl(id); return;
	case ENTCLASS_PLAYERPED: ((CPlayerPed*)this)->SetModelIndex_Impl(id); return;
	case ENTCLASS_CIVILIANPED: ((CCivilianPed*)this)->SetModelIndex_Impl(id); return;
	case ENTCLASS_COPPED: ((CCopPed*)this)->SetModelIndex_Impl(id); return;
	case ENTCLASS_EMERGENCYPED: ((CEmergencyPed*)this)->SetModelIndex_Impl(id); return;
	case ENTCLASS_VEHICLE: ((CVehicle*)this)->SetModelIndex_Impl(id); return;
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->SetModelIndex_Impl(id); return;
	case ENTCLASS_BIKE: ((CBike*)this)->SetModelIndex_Impl(id); return;
	case ENTCLASS_BOAT: ((CBoat*)this)->SetModelIndex_Impl(id); return;
	case ENTCLASS_HELI: ((CHeli*)this)->SetModelIndex_Impl(id); return;
	case ENTCLASS_PLANE: ((CPlane*)this)->SetModelIndex_Impl(id); return;
	case ENTCLASS_TRAIN: ((CTrain*)this)->SetModelIndex_Impl(id); return;
	default: SetModelIndex_Impl(id); return;
	}
}

void
CEntity::SetModelIndexNoCreate(uint32 id)
{
	switch(m_entClass){
	case ENTCLASS_BUILDING: ((CBuilding*)this)->SetModelIndexNoCreate_Impl(id); return;
	case ENTCLASS_TREADABLE: ((CTreadable*)this)->SetModelIndexNoCreate_Impl(id); return;
	case ENTCLASS_SOLID: ((CSolid*)this)->SetModelIndexNoCreate_Impl(id); return;
	case ENTCLASS_DUMMY: ((CDummy*)this)->SetModelIndexNoCreate_Impl(id); return;
	case ENTCLASS_DUMMYOBJECT: ((CDummyObject*)this)->SetModelIndexNoCreate_Impl(id); return;
	case ENTCLASS_PHYSICAL: ((CPhysical*)this)->SetModelIndexNoCreate_Impl(id); return;
	case ENTCLASS_OBJECT: ((CObject*)this)->SetModelIndexNoCreate_Impl(id); return;
	case ENTCLASS_CUTSCENEOBJECT: ((CCutsceneObject*)this)->SetModelIndexNoCreate_Impl(id); return;
	case ENTCLASS_PROJECTILE: ((CProjectile*)this)->SetModelIndexNoCreate_Impl(id); return;
	case ENTCLASS_STINGERSEGMENT: ((CStingerSegment*)this)->SetModelIndexNoCreate_Impl(id); return;
	case ENTCLASS_PED: ((CPed*)this)->SetModelIndexNoCreate_Impl(id); return;
	case ENTCLASS_PLAYERPED: ((CPlayerPed*)this)->SetModelIndexNoCreate_Impl(id); return;
	case ENTCLASS_CIVILIANPED: ((CCivilianPed*)this)->SetModelIndexNoCreate_Impl(id); return;
	case ENTCLASS_COPPED: ((CCopPed*)this)->SetModelIndexNoCreate_Impl(id); return;
	case ENTCLASS_EMERGENCYPED: ((CEmergencyPed*)this)->SetModelIndexNoCreate_Impl(id); return;
	case ENTCLASS_VEHICLE: ((CVehicle*)this)->SetModelIndexNoCreate_Impl(id); return;
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->SetModelIndexNoCreate_Impl(id); return;
	case ENTCLASS_BIKE: ((CBike*)this)->SetModelIndexNoCreate_Impl(id); return;
	case ENTCLASS_BOAT: ((CBoat*)this)->SetModelIndexNoCreate_Impl(id); return;
	case ENTCLASS_HELI: ((CHeli*)this)->SetModelIndexNoCreate_Impl(id); return;
	case ENTCLASS_PLANE: ((CPlane*)this)->SetModelIndexNoCreate_Impl(id); return;
	case ENTCLASS_TRAIN: ((CTrain*)this)->SetModelIndexNoCreate_Impl(id); return;
	default: SetModelIndexNoCreate_Impl(id); return;
	}
}

bool
CEntity::SetupLighting(void)
{
	switch(m_entClass){
	case ENTCLASS_BUILDING: return ((CBuilding*)this)->SetupLighting_Impl();
	case ENTCLASS_TREADABLE: return ((CTreadable*)this)->SetupLighting_Impl();
	case ENTCLASS_SOLID: return ((CSolid*)this)->SetupLighting_Impl();
	case ENTCLASS_DUMMY: return ((CDummy*)this)->SetupLighting_Impl();
	case ENTCLASS_DUMMYOBJECT: return ((CDummyObject*)this)->SetupLighting_Impl();
	case ENTCLASS_PHYSICAL: return ((CPhysical*)this)->SetupLighting_Impl();
	case ENTCLASS_OBJECT: return ((CObject*)this)->SetupLighting_Impl();
	case ENTCLASS_CUTSCENEOBJECT: return ((CCutsceneObject*)this)->SetupLighting_Impl();
	case ENTCLASS_PROJECTILE: return ((CProjectile*)this)->SetupLighting_Impl();
	case ENTCLASS_STINGERSEGMENT: return ((CStingerSegment*)this)->SetupLighting_Impl();
	case ENTCLASS_PED: return ((CPed*)this)->SetupLighting_Impl();
	case ENTCLASS_PLAYERPED: return ((CPlayerPed*)this)->SetupLighting_Impl();
	case ENTCLASS_CIVILIANPED: return ((CCivilianPed*)this)->SetupLighting_Impl();
	case ENTCLASS_COPPED: return ((CCopPed*)this)->SetupLighting_Impl();
	case ENTCLASS_EMERGENCYPED: return ((CEmergencyPed*)this)->SetupLighting_Impl();
	case ENTCLASS_VEHICLE: return ((CVehicle*)this)->SetupLighting_Impl();
	case ENTCLASS_AUTOMOBILE: return ((CAutomobile*)this)->SetupLighting_Impl();
	case ENTCLASS_BIKE: return ((CBike*)this)->SetupLighting_Impl();
	case ENTCLASS_BOAT: return ((CBoat*)this)->SetupLighting_Impl();
	case ENTCLASS_HELI: return ((CHeli*)this)->SetupLighting_Impl();
	case ENTCLASS_PLANE: return ((CPlane*)this)->SetupLighting_Impl();
	case ENTCLASS_TRAIN: return ((CTrain*)this)->SetupLighting_Impl();
	default: return SetupLighting_Impl();
	}
}

void
CEntity::Teleport(CVector v)
{
	switch(m_entClass){
	case ENTCLASS_BUILDING: ((CBuilding*)this)->Teleport_Impl(v); return;
	case ENTCLASS_TREADABLE: ((CTreadable*)this)->Teleport_Impl(v); return;
	case ENTCLASS_SOLID: ((CSolid*)this)->Teleport_Impl(v); return;
	case ENTCLASS_DUMMY: ((CDummy*)this)->Teleport_Impl(v); return;
	case ENTCLASS_DUMMYOBJECT: ((CDummyObject*)this)->Teleport_Impl(v); return;
	case ENTCLASS_PHYSICAL: ((CPhysical*)this)->Teleport_Impl(v); return;
	case ENTCLASS_OBJECT: ((CObject*)this)->Teleport_Impl(v); return;
	case ENTCLASS_CUTSCENEOBJECT: ((CCutsceneObject*)this)->Teleport_Impl(v); return;
	case ENTCLASS_PROJECTILE: ((CProjectile*)this)->Teleport_Impl(v); return;
	case ENTCLASS_STINGERSEGMENT: ((CStingerSegment*)this)->Teleport_Impl(v); return;
	case ENTCLASS_PED: ((CPed*)this)->Teleport_Impl(v); return;
	case ENTCLASS_PLAYERPED: ((CPlayerPed*)this)->Teleport_Impl(v); return;
	case ENTCLASS_CIVILIANPED: ((CCivilianPed*)this)->Teleport_Impl(v); return;
	case ENTCLASS_COPPED: ((CCopPed*)this)->Teleport_Impl(v); return;
	case ENTCLASS_EMERGENCYPED: ((CEmergencyPed*)this)->Teleport_Impl(v); return;
	case ENTCLASS_VEHICLE: ((CVehicle*)this)->Teleport_Impl(v); return;
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->Teleport_Impl(v); return;
	case ENTCLASS_BIKE: ((CBike*)this)->Teleport_Impl(v); return;
	case ENTCLASS_BOAT: ((CBoat*)this)->Teleport_Impl(v); return;
	case ENTCLASS_HELI: ((CHeli*)this)->Teleport_Impl(v); return;
	case ENTCLASS_PLANE: ((CPlane*)this)->Teleport_Impl(v); return;
	case ENTCLASS_TRAIN: ((CTrain*)this)->Teleport_Impl(v); return;
	default: Teleport_Impl(v); return;
	}
}

bool
CBuilding::GetIsATreadable(void)
{
	switch(m_entClass){
	case ENTCLASS_TREADABLE: return ((CTreadable*)this)->GetIsATreadable_Impl();
	default: return GetIsATreadable_Impl();
	}
}

int32
CPhysical::ProcessEntityCollision(CEntity *ent, CColPoint *colpoints)
{
	switch(m_entClass){
	case ENTCLASS_OBJECT: return ((CObject*)this)->ProcessEntityCollision_Impl(ent, colpoints);
	case ENTCLASS_CUTSCENEOBJECT: return ((CCutsceneObject*)this)->ProcessEntityCollision_Impl(ent, colpoints);
	case ENTCLASS_PROJECTILE: return ((CProjectile*)this)->ProcessEntityCollision_Impl(ent, colpoints);
	case ENTCLASS_STINGERSEGMENT: return ((CStingerSegment*)this)->ProcessEntityCollision_Impl(ent, colpoints);
	case ENTCLASS_PED: return ((CPed*)this)->ProcessEntityCollision_Impl(ent, colpoints);
	case ENTCLASS_PLAYERPED: return ((CPlayerPed*)this)->ProcessEntityCollision_Impl(ent, colpoints);
	case ENTCLASS_CIVILIANPED: return ((CCivilianPed*)this)->ProcessEntityCollision_Impl(ent, colpoints);
	case ENTCLASS_COPPED: return ((CCopPed*)this)->ProcessEntityCollision_Impl(ent, colpoints);
	case ENTCLASS_EMERGENCYPED: return ((CEmergencyPed*)this)->ProcessEntityCollision_Impl(ent, colpoints);
	case ENTCLASS_VEHICLE: return ((CVehicle*)this)->ProcessEntityCollision_Impl(ent, colpoints);
	case ENTCLASS_AUTOMOBILE: return ((CAutomobile*)this)->ProcessEntityCollision_Impl(ent, colpoints);
	case ENTCLASS_BIKE: return ((CBike*)this)->ProcessEntityCollision_Impl(ent, colpoints);
	case ENTCLASS_BOAT: return ((CBoat*)this)->ProcessEntityCollision_Impl(ent, colpoints);
	case ENTCLASS_HELI: return ((CHeli*)this)->ProcessEntityCollision_Impl(ent, colpoints);
	case ENTCLASS_PLANE: return ((CPlane*)this)->ProcessEntityCollision_Impl(ent, colpoints);
	case ENTCLASS_TRAIN: return ((CTrain*)this)->ProcessEntityCollision_Impl(ent, colpoints);
	default: return ProcessEntityCollision_Impl(ent, colpoints);
	}
}

void
CPed::Load(uint8*& buf)
{
	switch(m_entClass){
	case ENTCLASS_PLAYERPED: ((CPlayerPed*)this)->Load_Impl(buf); return;
	case ENTCLASS_CIVILIANPED: ((CCivilianPed*)this)->Load_Impl(buf); return;
	case ENTCLASS_COPPED: ((CCopPed*)this)->Load_Impl(buf); return;
	case ENTCLASS_EMERGENCYPED: ((CEmergencyPed*)this)->Load_Impl(buf); return;
	default: Load_Impl(buf); return;
	}
}

void
CPed::Save(uint8*& buf)
{
	switch(m_entClass){
	case ENTCLASS_PLAYERPED: ((CPlayerPed*)this)->Save_Impl(buf); return;
	case ENTCLASS_CIVILIANPED: ((CCivilianPed*)this)->Save_Impl(buf); return;
	case ENTCLASS_COPPED: ((CCopPed*)this)->Save_Impl(buf); return;
	case ENTCLASS_EMERGENCYPED: ((CEmergencyPed*)this)->Save_Impl(buf); return;
	default: Save_Impl(buf); return;
	}
}

void
CPed::SetMoveAnim(void)
{
	switch(m_entClass){
	case ENTCLASS_PLAYERPED: ((CPlayerPed*)this)->SetMoveAnim_Impl(); return;
	case ENTCLASS_CIVILIANPED: ((CCivilianPed*)this)->SetMoveAnim_Impl(); return;
	case ENTCLASS_COPPED: ((CCopPed*)this)->SetMoveAnim_Impl(); return;
	case ENTCLASS_EMERGENCYPED: ((CEmergencyPed*)this)->SetMoveAnim_Impl(); return;
	default: SetMoveAnim_Impl(); return;
	}
}

void
CVehicle::BlowUpCar(CEntity *ent)
{
	switch(m_entClass){
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->BlowUpCar_Impl(ent); return;
	case ENTCLASS_BIKE: ((CBike*)this)->BlowUpCar_Impl(ent); return;
	case ENTCLASS_BOAT: ((CBoat*)this)->BlowUpCar_Impl(ent); return;
	case ENTCLASS_HELI: ((CHeli*)this)->BlowUpCar_Impl(ent); return;
	case ENTCLASS_PLANE: ((CPlane*)this)->BlowUpCar_Impl(ent); return;
	case ENTCLASS_TRAIN: ((CTrain*)this)->BlowUpCar_Impl(ent); return;
	default: BlowUpCar_Impl(ent); return;
	}
}

void
CVehicle::BurstTyre(uint8 tyre, bool applyForces)
{
	switch(m_entClass){
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->BurstTyre_Impl(tyre, applyForces); return;
	case ENTCLASS_BIKE: ((CBike*)this)->BurstTyre_Impl(tyre, applyForces); return;
	case ENTCLASS_BOAT: ((CBoat*)this)->BurstTyre_Impl(tyre, applyForces); return;
	case ENTCLASS_HELI: ((CHeli*)this)->BurstTyre_Impl(tyre, applyForces); return;
	case ENTCLASS_PLANE: ((CPlane*)this)->BurstTyre_Impl(tyre, applyForces); return;
	case ENTCLASS_TRAIN: ((CTrain*)this)->BurstTyre_Impl(tyre, applyForces); return;
	default: BurstTyre_Impl(tyre, applyForces); return;
	}
}

void
CVehicle::GetComponentWorldPosition(int32 component, CVector &pos)
{
	switch(m_entClass){
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->GetComponentWorldPosition_Impl(component, pos); return;
	case ENTCLASS_BIKE: ((CBike*)this)->GetComponentWorldPosition_Impl(component, pos); return;
	case ENTCLASS_BOAT: ((CBoat*)this)->GetComponentWorldPosition_Impl(component, pos); return;
	case ENTCLASS_HELI: ((CHeli*)this)->GetComponentWorldPosition_Impl(component, pos); return;
	case ENTCLASS_PLANE: ((CPlane*)this)->GetComponentWorldPosition_Impl(component, pos); return;
	case ENTCLASS_TRAIN: ((CTrain*)this)->GetComponentWorldPosition_Impl(component, pos); return;
	default: GetComponentWorldPosition_Impl(component, pos); return;
	}
}

float
CVehicle::GetHeightAboveRoad(void)
{
	switch(m_entClass){
	case ENTCLASS_AUTOMOBILE: return ((CAutomobile*)this)->GetHeightAboveRoad_Impl();
	case ENTCLASS_BIKE: return ((CBike*)this)->GetHeightAboveRoad_Impl();
	case ENTCLASS_BOAT: return ((CBoat*)this)->GetHeightAboveRoad_Impl();
	case ENTCLASS_HELI: return ((CHeli*)this)->GetHeightAboveRoad_Impl();
	case ENTCLASS_PLANE: return ((CPlane*)this)->GetHeightAboveRoad_Impl();
	case ENTCLASS_TRAIN: return ((CTrain*)this)->GetHeightAboveRoad_Impl();
	default: return GetHeightAboveRoad_Impl();
	}
}

bool
CVehicle::IsClearToDriveAway(void)
{
	switch(m_entClass){
	case ENTCLASS_AUTOMOBILE: return ((CAutomobile*)this)->IsClearToDriveAway_Impl();
	case ENTCLASS_BIKE: return ((CBike*)this)->IsClearToDriveAway_Impl();
	case ENTCLASS_BOAT: return ((CBoat*)this)->IsClearToDriveAway_Impl();
	case ENTCLASS_HELI: return ((CHeli*)this)->IsClearToDriveAway_Impl();
	case ENTCLASS_PLANE: return ((CPlane*)this)->IsClearToDriveAway_Impl();
	case ENTCLASS_TRAIN: return ((CTrain*)this)->IsClearToDriveAway_Impl();
	default: return IsClearToDriveAway_Impl();
	}
}

bool
CVehicle::IsComponentPresent(int32 component)
{
	switch(m_entClass){
	case ENTCLASS_AUTOMOBILE: return ((CAutomobile*)this)->IsComponentPresent_Impl(component);
	case ENTCLASS_BIKE: return ((CBike*)this)->IsComponentPresent_Impl(component);
	case ENTCLASS_BOAT: return ((CBoat*)this)->IsComponentPresent_Impl(component);
	case ENTCLASS_HELI: return ((CHeli*)this)->IsComponentPresent_Impl(component);
	case ENTCLASS_PLANE: return ((CPlane*)this)->IsComponentPresent_Impl(component);
	case ENTCLASS_TRAIN: return ((CTrain*)this)->IsComponentPresent_Impl(component);
	default: return IsComponentPresent_Impl(component);
	}
}

bool
CVehicle::IsDoorClosed(eDoors door)
{
	switch(m_entClass){
	case ENTCLASS_AUTOMOBILE: return ((CAutomobile*)this)->IsDoorClosed_Impl(door);
	case ENTCLASS_BIKE: return ((CBike*)this)->IsDoorClosed_Impl(door);
	case ENTCLASS_BOAT: return ((CBoat*)this)->IsDoorClosed_Impl(door);
	case ENTCLASS_HELI: return ((CHeli*)this)->IsDoorClosed_Impl(door);
	case ENTCLASS_PLANE: return ((CPlane*)this)->IsDoorClosed_Impl(door);
	case ENTCLASS_TRAIN: return ((CTrain*)this)->IsDoorClosed_Impl(door);
	default: return IsDoorClosed_Impl(door);
	}
}

bool
CVehicle::IsDoorFullyOpen(eDoors door)
{
	switch(m_entClass){
	case ENTCLASS_AUTOMOBILE: return ((CAutomobile*)this)->IsDoorFullyOpen_Impl(door);
	case ENTCLASS_BIKE: return ((CBike*)this)->IsDoorFullyOpen_Impl(door);
	case ENTCLASS_BOAT: return ((CBoat*)this)->IsDoorFullyOpen_Impl(door);
	case ENTCLASS_HELI: return ((CHeli*)this)->IsDoorFullyOpen_Impl(door);
	case ENTCLASS_PLANE: return ((CPlane*)this)->IsDoorFullyOpen_Impl(door);
	case ENTCLASS_TRAIN: return ((CTrain*)this)->IsDoorFullyOpen_Impl(door);
	default: return IsDoorFullyOpen_Impl(door);
	}
}

bool
CVehicle::IsDoorMissing(eDoors door)
{
	switch(m_entClass){
	case ENTCLASS_AUTOMOBILE: return ((CAutomobile*)this)->IsDoorMissing_Impl(door);
	case ENTCLASS_BIKE: return ((CBike*)this)->IsDoorMissing_Impl(door);
	case ENTCLASS_BOAT: return ((CBoat*)this)->IsDoorMissing_Impl(door);
	case ENTCLASS_HELI: return ((CHeli*)this)->IsDoorMissing_Impl(door);
	case ENTCLASS_PLANE: return ((CPlane*)this)->IsDoorMissing_Impl(door);
	case ENTCLASS_TRAIN: return ((CTrain*)this)->IsDoorMissing_Impl(door);
	default: return IsDoorMissing_Impl(door);
	}
}

bool
CVehicle::IsDoorMissing(uint32 door)
{
	switch(m_entClass){
	case ENTCLASS_AUTOMOBILE: return ((CAutomobile*)this)->IsDoorMissing_ImplU(door);
	case ENTCLASS_BIKE: return ((CBike*)this)->IsDoorMissing_ImplU(door);
	case ENTCLASS_BOAT: return ((CBoat*)this)->IsDoorMissing_ImplU(door);
	case ENTCLASS_HELI: return ((CHeli*)this)->IsDoorMissing_ImplU(door);
	case ENTCLASS_PLANE: return ((CPlane*)this)->IsDoorMissing_ImplU(door);
	case ENTCLASS_TRAIN: return ((CTrain*)this)->IsDoorMissing_ImplU(door);
	default: return IsDoorMissing_ImplU(door);
	}
}

bool
CVehicle::IsDoorReady(eDoors door)
{
	switch(m_entClass){
	case ENTCLASS_AUTOMOBILE: return ((CAutomobile*)this)->IsDoorReady_Impl(door);
	case ENTCLASS_BIKE: return ((CBike*)this)->IsDoorReady_Impl(door);
	case ENTCLASS_BOAT: return ((CBoat*)this)->IsDoorReady_Impl(door);
	case ENTCLASS_HELI: return ((CHeli*)this)->IsDoorReady_Impl(door);
	case ENTCLASS_PLANE: return ((CPlane*)this)->IsDoorReady_Impl(door);
	case ENTCLASS_TRAIN: return ((CTrain*)this)->IsDoorReady_Impl(door);
	default: return IsDoorReady_Impl(door);
	}
}

bool
CVehicle::IsDoorReady(uint32 door)
{
	switch(m_entClass){
	case ENTCLASS_AUTOMOBILE: return ((CAutomobile*)this)->IsDoorReady_ImplU(door);
	case ENTCLASS_BIKE: return ((CBike*)this)->IsDoorReady_ImplU(door);
	case ENTCLASS_BOAT: return ((CBoat*)this)->IsDoorReady_ImplU(door);
	case ENTCLASS_HELI: return ((CHeli*)this)->IsDoorReady_ImplU(door);
	case ENTCLASS_PLANE: return ((CPlane*)this)->IsDoorReady_ImplU(door);
	case ENTCLASS_TRAIN: return ((CTrain*)this)->IsDoorReady_ImplU(door);
	default: return IsDoorReady_ImplU(door);
	}
}

bool
CVehicle::IsOpenTopCar(void)
{
	switch(m_entClass){
	case ENTCLASS_AUTOMOBILE: return ((CAutomobile*)this)->IsOpenTopCar_Impl();
	case ENTCLASS_BIKE: return ((CBike*)this)->IsOpenTopCar_Impl();
	case ENTCLASS_BOAT: return ((CBoat*)this)->IsOpenTopCar_Impl();
	case ENTCLASS_HELI: return ((CHeli*)this)->IsOpenTopCar_Impl();
	case ENTCLASS_PLANE: return ((CPlane*)this)->IsOpenTopCar_Impl();
	case ENTCLASS_TRAIN: return ((CTrain*)this)->IsOpenTopCar_Impl();
	default: return IsOpenTopCar_Impl();
	}
}

bool
CVehicle::IsRoomForPedToLeaveCar(uint32 component, CVector *forcedDoorPos)
{
	switch(m_entClass){
	case ENTCLASS_AUTOMOBILE: return ((CAutomobile*)this)->IsRoomForPedToLeaveCar_Impl(component, forcedDoorPos);
	case ENTCLASS_BIKE: return ((CBike*)this)->IsRoomForPedToLeaveCar_Impl(component, forcedDoorPos);
	case ENTCLASS_BOAT: return ((CBoat*)this)->IsRoomForPedToLeaveCar_Impl(component, forcedDoorPos);
	case ENTCLASS_HELI: return ((CHeli*)this)->IsRoomForPedToLeaveCar_Impl(component, forcedDoorPos);
	case ENTCLASS_PLANE: return ((CPlane*)this)->IsRoomForPedToLeaveCar_Impl(component, forcedDoorPos);
	case ENTCLASS_TRAIN: return ((CTrain*)this)->IsRoomForPedToLeaveCar_Impl(component, forcedDoorPos);
	default: return IsRoomForPedToLeaveCar_Impl(component, forcedDoorPos);
	}
}

void
CVehicle::Load(uint8*& buf)
{
	switch(m_entClass){
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->Load_Impl(buf); return;
	case ENTCLASS_BIKE: ((CBike*)this)->Load_Impl(buf); return;
	case ENTCLASS_BOAT: ((CBoat*)this)->Load_Impl(buf); return;
	case ENTCLASS_HELI: ((CHeli*)this)->Load_Impl(buf); return;
	case ENTCLASS_PLANE: ((CPlane*)this)->Load_Impl(buf); return;
	case ENTCLASS_TRAIN: ((CTrain*)this)->Load_Impl(buf); return;
	default: Load_Impl(buf); return;
	}
}

void
CVehicle::OpenDoor(int32 arg0, eDoors door, float arg2)
{
	switch(m_entClass){
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->OpenDoor_Impl(arg0, door, arg2); return;
	case ENTCLASS_BIKE: ((CBike*)this)->OpenDoor_Impl(arg0, door, arg2); return;
	case ENTCLASS_BOAT: ((CBoat*)this)->OpenDoor_Impl(arg0, door, arg2); return;
	case ENTCLASS_HELI: ((CHeli*)this)->OpenDoor_Impl(arg0, door, arg2); return;
	case ENTCLASS_PLANE: ((CPlane*)this)->OpenDoor_Impl(arg0, door, arg2); return;
	case ENTCLASS_TRAIN: ((CTrain*)this)->OpenDoor_Impl(arg0, door, arg2); return;
	default: OpenDoor_Impl(arg0, door, arg2); return;
	}
}

void
CVehicle::PlayCarHorn(void)
{
	switch(m_entClass){
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->PlayCarHorn_Impl(); return;
	case ENTCLASS_BIKE: ((CBike*)this)->PlayCarHorn_Impl(); return;
	case ENTCLASS_BOAT: ((CBoat*)this)->PlayCarHorn_Impl(); return;
	case ENTCLASS_HELI: ((CHeli*)this)->PlayCarHorn_Impl(); return;
	case ENTCLASS_PLANE: ((CPlane*)this)->PlayCarHorn_Impl(); return;
	case ENTCLASS_TRAIN: ((CTrain*)this)->PlayCarHorn_Impl(); return;
	default: PlayCarHorn_Impl(); return;
	}
}

void
CVehicle::ProcessControlInputs(uint8 arg0)
{
	switch(m_entClass){
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->ProcessControlInputs_Impl(arg0); return;
	case ENTCLASS_BIKE: ((CBike*)this)->ProcessControlInputs_Impl(arg0); return;
	case ENTCLASS_BOAT: ((CBoat*)this)->ProcessControlInputs_Impl(arg0); return;
	case ENTCLASS_HELI: ((CHeli*)this)->ProcessControlInputs_Impl(arg0); return;
	case ENTCLASS_PLANE: ((CPlane*)this)->ProcessControlInputs_Impl(arg0); return;
	case ENTCLASS_TRAIN: ((CTrain*)this)->ProcessControlInputs_Impl(arg0); return;
	default: ProcessControlInputs_Impl(arg0); return;
	}
}

void
CVehicle::ProcessOpenDoor(uint32 arg0, uint32 arg1, float arg2)
{
	switch(m_entClass){
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->ProcessOpenDoor_Impl(arg0, arg1, arg2); return;
	case ENTCLASS_BIKE: ((CBike*)this)->ProcessOpenDoor_Impl(arg0, arg1, arg2); return;
	case ENTCLASS_BOAT: ((CBoat*)this)->ProcessOpenDoor_Impl(arg0, arg1, arg2); return;
	case ENTCLASS_HELI: ((CHeli*)this)->ProcessOpenDoor_Impl(arg0, arg1, arg2); return;
	case ENTCLASS_PLANE: ((CPlane*)this)->ProcessOpenDoor_Impl(arg0, arg1, arg2); return;
	case ENTCLASS_TRAIN: ((CTrain*)this)->ProcessOpenDoor_Impl(arg0, arg1, arg2); return;
	default: ProcessOpenDoor_Impl(arg0, arg1, arg2); return;
	}
}

void
CVehicle::RemoveRefsToVehicle(CEntity *ent)
{
	switch(m_entClass){
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->RemoveRefsToVehicle_Impl(ent); return;
	case ENTCLASS_BIKE: ((CBike*)this)->RemoveRefsToVehicle_Impl(ent); return;
	case ENTCLASS_BOAT: ((CBoat*)this)->RemoveRefsToVehicle_Impl(ent); return;
	case ENTCLASS_HELI: ((CHeli*)this)->RemoveRefsToVehicle_Impl(ent); return;
	case ENTCLASS_PLANE: ((CPlane*)this)->RemoveRefsToVehicle_Impl(ent); return;
	case ENTCLASS_TRAIN: ((CTrain*)this)->RemoveRefsToVehicle_Impl(ent); return;
	default: RemoveRefsToVehicle_Impl(ent); return;
	}
}

void
CVehicle::Save(uint8*& buf)
{
	switch(m_entClass){
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->Save_Impl(buf); return;
	case ENTCLASS_BIKE: ((CBike*)this)->Save_Impl(buf); return;
	case ENTCLASS_BOAT: ((CBoat*)this)->Save_Impl(buf); return;
	case ENTCLASS_HELI: ((CHeli*)this)->Save_Impl(buf); return;
	case ENTCLASS_PLANE: ((CPlane*)this)->Save_Impl(buf); return;
	case ENTCLASS_TRAIN: ((CTrain*)this)->Save_Impl(buf); return;
	default: Save_Impl(buf); return;
	}
}

void
CVehicle::SetComponentRotation(int32 component, CVector rotation)
{
	switch(m_entClass){
	case ENTCLASS_AUTOMOBILE: ((CAutomobile*)this)->SetComponentRotation_Impl(component, rotation); return;
	case ENTCLASS_BIKE: ((CBike*)this)->SetComponentRotation_Impl(component, rotation); return;
	case ENTCLASS_BOAT: ((CBoat*)this)->SetComponentRotation_Impl(component, rotation); return;
	case ENTCLASS_HELI: ((CHeli*)this)->SetComponentRotation_Impl(component, rotation); return;
	case ENTCLASS_PLANE: ((CPlane*)this)->SetComponentRotation_Impl(component, rotation); return;
	case ENTCLASS_TRAIN: ((CTrain*)this)->SetComponentRotation_Impl(component, rotation); return;
	default: SetComponentRotation_Impl(component, rotation); return;
	}
}

bool
CVehicle::SetUpWheelColModel(CColModel *colModel)
{
	switch(m_entClass){
	case ENTCLASS_AUTOMOBILE: return ((CAutomobile*)this)->SetUpWheelColModel_Impl(colModel);
	case ENTCLASS_BIKE: return ((CBike*)this)->SetUpWheelColModel_Impl(colModel);
	case ENTCLASS_BOAT: return ((CBoat*)this)->SetUpWheelColModel_Impl(colModel);
	case ENTCLASS_HELI: return ((CHeli*)this)->SetUpWheelColModel_Impl(colModel);
	case ENTCLASS_PLANE: return ((CPlane*)this)->SetUpWheelColModel_Impl(colModel);
	case ENTCLASS_TRAIN: return ((CTrain*)this)->SetUpWheelColModel_Impl(colModel);
	default: return SetUpWheelColModel_Impl(colModel);
	}
}

//+ rouz edit (Claude)
// Formerly in Vehicle.cpp: the class statics refer to the C globals in Vehicle.c
bool &CVehicle::bWheelsOnlyCheat = Vehicle_bWheelsOnlyCheat;
bool &CVehicle::bAllDodosCheat = Vehicle_bAllDodosCheat;
bool &CVehicle::bCheat3 = Vehicle_bCheat3;
bool &CVehicle::bCheat4 = Vehicle_bCheat4;
bool &CVehicle::bCheat5 = Vehicle_bCheat5;
bool &CVehicle::bCheat8 = Vehicle_bCheat8;
bool &CVehicle::bCheat9 = Vehicle_bCheat9;
bool &CVehicle::bCheat10 = Vehicle_bCheat10;
bool &CVehicle::bHoverCheat = Vehicle_bHoverCheat;
bool &CVehicle::bAllTaxisHaveNitro = Vehicle_bAllTaxisHaveNitro;
bool &CVehicle::m_bDisableMouseSteering = Vehicle_m_bDisableMouseSteering;
bool &CVehicle::bDisableRemoteDetonation = Vehicle_bDisableRemoteDetonation;
bool &CVehicle::bDisableRemoteDetonationOnContact = Vehicle_bDisableRemoteDetonationOnContact;
#ifndef MASTER
bool &CVehicle::m_bDisplayHandlingInfo = Vehicle_m_bDisplayHandlingInfo;
#endif

// Formerly in Vehicle.cpp: C entry points into the vehicle dispatch
uint8 Vehicle_GetTrainTrackId(CVehicle *vehicle) { return ((CTrain *)vehicle)->m_nTrackId; }
float Vehicle_GetHeightAboveRoad(CVehicle *vehicle) { return vehicle->GetHeightAboveRoad(); }
bool Vehicle_IsComponentPresent(CVehicle *vehicle, int32 component) { return vehicle->IsComponentPresent(component); }
void Vehicle_GetComponentWorldPosition(CVehicle *vehicle, int32 component, CVector *pos) { vehicle->GetComponentWorldPosition(component, *pos); }
void Vehicle_BurstTyre(CVehicle *vehicle, uint8 tyre, bool applyForces) { vehicle->BurstTyre(tyre, applyForces); }
bool Vehicle_IsClearToDriveAway(CVehicle *vehicle) { return vehicle->IsClearToDriveAway(); }
void Vehicle_PlayCarHorn(CVehicle *vehicle) { vehicle->PlayCarHorn(); }
void Vehicle_BlowUpCar(CVehicle *vehicle, CEntity *culprit) { vehicle->BlowUpCar(culprit); }
void Vehicle_ProcessOpenDoor(CVehicle *vehicle, uint32 door, uint32 anim, float time) { vehicle->ProcessOpenDoor(door, (AnimationId)anim, time); }
bool Vehicle_IsRoomForPedToLeaveCar(CVehicle *vehicle, uint32 door, CVector *forcedDoorPos) { return vehicle->IsRoomForPedToLeaveCar(door, forcedDoorPos); }
//- rouz edit (Claude)

// C entry points into the entity dispatch
void Entity_DeleteRwObject(CEntity *entity) { entity->DeleteRwObject(); }
void Entity_SetModelIndex(CEntity *entity, uint32 id) { entity->SetModelIndex(id); }
void Entity_SetModelIndexNoCreate(CEntity *entity, uint32 id) { entity->SetModelIndexNoCreate(id); }
void Entity_AttachToRwObject(CEntity *entity, void *obj) { entity->AttachToRwObject((RwObject *)obj); }
void Entity_DetachFromRwObject(CEntity *entity) { entity->DetachFromRwObject(); }
//+ rouz edit (Claude): for World.c
void Entity_Add(CEntity *entity) { entity->Add(); }
void Entity_Remove(CEntity *entity) { entity->Remove(); }
void Entity_ProcessControl(CEntity *entity) { entity->ProcessControl(); }
void Entity_ProcessCollision(CEntity *entity) { entity->ProcessCollision(); }
void Entity_ProcessShift(CEntity *entity) { entity->ProcessShift(); }
bool Building_GetIsATreadable(CEntity *building) { return ((CBuilding *)building)->GetIsATreadable(); }
bool Vehicle_SetUpWheelColModel(CVehicle *vehicle, CColModel *colModel) { return vehicle->SetUpWheelColModel(colModel); }
void Vehicle_RemoveRefsToVehicle(CVehicle *vehicle, CEntity *ent) { vehicle->RemoveRefsToVehicle(ent); }
void Ped_EnterCar(CPed *ped) { ped->EnterCar(); }
void Ped_ExitCar(CPed *ped) { ped->ExitCar(); }
void Ped_BeingDraggedFromCar(CPed *ped) { ped->BeingDraggedFromCar(); }
void Ped_SetPedPositionInCar(CPed *ped) { ped->SetPedPositionInCar(); }
void Ped_PositionAttachedPed(CPed *ped) { ped->PositionAttachedPed(); }
void Ped_RegisterThreatWithGangPeds(CPed *ped, CEntity *attacker) { ped->RegisterThreatWithGangPeds(attacker); }
//- rouz edit (Claude)
//+ rouz edit (Claude): for Renderer.c
void Entity_PreRender(CEntity *entity) { entity->PreRender(); }
bool Entity_SetupLighting(CEntity *entity) { return entity->SetupLighting(); }
void Entity_RemoveLighting(CEntity *entity, bool reset) { entity->RemoveLighting(reset); }
//- rouz edit (Claude)

// Formerly in Projectile.cpp: construction and destruction in place
#include <new>
void
Projectile_Construct(CProjectile *projectile, int32 model)
{
	new(projectile) CProjectile(model);
}

void
Projectile_Destruct(CProjectile *projectile)
{
	// Run the destructor only, the caller frees the pool slot
	projectile->DestructEntity();
}

// C entry points into the base-class implementations a C override calls
void Entity_SetModelIndexBase(CEntity *entity, uint32 id) { entity->CEntity::SetModelIndex_Impl(id); }
void Entity_UpdateRpHAnim(CEntity *entity) { entity->UpdateRpHAnim(); }
void Physical_ProcessControlBase(CEntity *entity) { ((CPhysical *)entity)->CPhysical::ProcessControl_Impl(); }
void Object_RenderBase(CEntity *entity) { ((CObject *)entity)->CObject::Render_Impl(); }

// Formerly in Stinger.cpp: construction of a stinger segment in its pool slot
void StingerSegment_Construct(void *slot) { new(slot) CStingerSegment(); }
void Entity_DestructEntity(CEntity *entity) { entity->DestructEntity(); }
void Entity_CreateRwObject(CEntity *entity) { entity->CreateRwObject(); }
//- rouz edit (Claude)

//+ rouz edit (Claude)
extern "C" int32
Physical_ProcessEntityCollisionDispatch(CEntity *physical, CEntity *ent, CColPoint *colpoints)
{
	return ((CPhysical*)physical)->ProcessEntityCollision(ent, colpoints);
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
// Construct a CObject in a pool slot, moved from Object.cpp
#include <memory>
void
Object_Construct(CObject *object, int32 modelId, bool createRW)
{
	std::allocator<CObject>().construct(object, modelId, createRW);
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
// Construct a parked boat, bike or automobile in a vehicle pool slot, moved from CarGen.cpp
#include "CarGen.h"
#include "Pools.h"
CEntity *
Vehicle_NewParked(int32 mi, int32 kind)
{
	CVehicle *vehicle;
	switch (kind) {
	case VEHICLE_PARKED_BOAT: {
		CBoat *pBoat = (CBoat*)((CVehicle*)CPool_New(Pools_GetVehiclePool()));
		assert(pBoat);
		std::allocator<CBoat>().construct(pBoat, mi, PARKED_VEHICLE);
		vehicle = pBoat;
		break;
	}
	case VEHICLE_PARKED_BIKE: {
		CBike *pBike = (CBike*)((CVehicle*)CPool_New(Pools_GetVehiclePool()));
		assert(pBike);
		std::allocator<CBike>().construct(pBike, mi, PARKED_VEHICLE);
		vehicle = pBike;
		break;
	}
	default: {
		CAutomobile *pCar = (CAutomobile*)((CVehicle*)CPool_New(Pools_GetVehiclePool()));
		assert(pCar);
		std::allocator<CAutomobile>().construct(pCar, mi, PARKED_VEHICLE);
		vehicle = pCar;
		break;
	}
	}
	return vehicle;
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
// A new automobile from the vehicle pool, nil when the pool is full
CAutomobile *
Automobile_New(int32 mi, uint8 createdBy)
{
	CAutomobile *car = (CAutomobile*)((CVehicle*)CPool_New(Pools_GetVehiclePool()));
	if (car)
		std::allocator<CAutomobile>().construct(car, mi, createdBy);
	return car;
}

void
Entity_Teleport(CEntity *entity, const CVector *pos)
{
	entity->Teleport(*pos);
}

// A new helicopter from the vehicle pool
CHeli *
Heli_New(int32 id, uint8 createdBy)
{
	CHeli *heli = (CHeli*)((CVehicle*)CPool_New(Pools_GetVehiclePool()));
	assert(heli);
	std::allocator<CHeli>().construct(heli, id, createdBy);
	return heli;
}

// A default CObject constructed in a pool slot
void
Object_ConstructDefault(CObject *object)
{
	std::allocator<CObject>().construct(object);
}

// Constructs an object of a model in its pool slot
void
Object_ConstructModelInSlot(CObject *object, int32 mi, bool createRW)
{
	std::allocator<CObject>().construct(object, mi, createRW);
}

// A new train wagon from the vehicle pool
CTrain *
Train_New(int32 id, uint8 createdBy)
{
	CTrain *train = (CTrain*)((CVehicle*)CPool_New(Pools_GetVehiclePool()));
	assert(train);
	std::allocator<CTrain>().construct(train, id, createdBy);
	return train;
}

// A default CCutsceneObject constructed in an object pool slot
void
CutsceneObject_ConstructInSlot(CEntity *object)
{
	std::allocator<CCutsceneObject>().construct((CCutsceneObject*)object);
}

// The cutscene animation group, initialised before main as in the original static definition
#include "AnimBlendAssocGroup.h"
#include "CutsceneMgr.h"
CAnimBlendAssocGroup CutsceneMgr_ms_cutsceneAssociations=AnimGroup_InitStaticCutscene(&CutsceneMgr_ms_cutsceneAssociations);

// A new plane from the vehicle pool
CPlane *
Plane_New(int32 id, uint8 createdBy)
{
	CPlane *plane = (CPlane*)((CVehicle*)CPool_New(Pools_GetVehiclePool()));
	assert(plane);
	std::allocator<CPlane>().construct(plane, id, createdBy);
	return plane;
}

void
Entity_FlagToDestroyWhenNextProcessed(CEntity *entity)
{
	entity->FlagToDestroyWhenNextProcessed();
}

void
Entity_Render(CEntity *entity)
{
	entity->Render();
}

CRect
Entity_GetBoundRectDispatch(CEntity *entity)
{
	return entity->GetBoundRect();
}

// Constructions in raw pool slots, for C callers
void Boat_ConstructInSlot(void *slot, int32 mi, uint8 createdBy) { std::allocator<CBoat>().construct((CBoat*)slot, mi, createdBy); }
void Bike_ConstructInSlot(void *slot, int32 mi, uint8 createdBy) { std::allocator<CBike>().construct((CBike*)slot, mi, createdBy); }
void Ped_ConstructInSlot(void *slot, uint32 pedType) { std::allocator<CPed>().construct((CPed*)slot, pedType); }
void CivilianPed_ConstructInSlot(void *slot, int32 pedType, uint32 mi) { std::allocator<CCivilianPed>().construct((CCivilianPed*)slot, (ePedType)pedType, mi); } // rouz edit (Claude)
void PlayerPed_ConstructInSlot(void *slot) { std::allocator<CPlayerPed>().construct((CPlayerPed*)slot); }
//+ rouz edit (Claude)
void CopPed_ConstructInSlot(void *slot, int32 copType, int32 modifier) { std::allocator<CCopPed>().construct((CCopPed*)slot, (eCopType)copType, modifier); }
void EmergencyPed_ConstructInSlot(void *slot, uint32 pedType) { std::allocator<CEmergencyPed>().construct((CEmergencyPed*)slot, pedType); }
void Object_ConstructFromDummyInSlot(void *slot, CEntity *dummy) { std::allocator<CObject>().construct((CObject*)slot, (CDummyObject*)dummy); }
void DummyObject_ConstructFromObjectInSlot(void *slot, CEntity *obj) { std::allocator<CDummyObject>().construct((CDummyObject*)slot, (CObject*)obj); }
void DummyObject_ConstructInSlot(void *slot) { std::allocator<CDummyObject>().construct((CDummyObject*)slot); }
void Building_ConstructInSlot(void *slot) { std::allocator<CBuilding>().construct((CBuilding*)slot); }
void Treadable_ConstructInSlot(void *slot) { std::allocator<CTreadable>().construct((CTreadable*)slot); }
//- rouz edit (Claude)

//+ rouz edit (Claude)
// Constructions and member calls that Replay.c needs
void Automobile_ConstructInSlot(void *slot, int32 mi, uint8 createdBy) { std::allocator<CAutomobile>().construct((CAutomobile*)slot, mi, createdBy); }
//+ rouz edit (Claude): the C entries that were in Automobile.cpp
CVehicle *Automobile_CreateInPool(uint16 model, uint8 createdBy) { CAutomobile *car = (CAutomobile*)((CVehicle*)CPool_New(Pools_GetVehiclePool())); assert(car); std::allocator<CAutomobile>().construct(car, model, createdBy); return car; }
CDamageManager *Automobile_GetDamage(CVehicle *car) { return &((CAutomobile*)car)->Damage; }
void Automobile_Construct(CAutomobile *car, int32 model, int32 createdBy) { std::allocator<CAutomobile>().construct(car, model, createdBy); }
void Automobile_Destruct(CAutomobile *car) { car->DestructEntity(); }
CVehicle *Automobile_AsVehicle(CAutomobile *car) { return car; }
//- rouz edit (Claude)
void Train_ConstructInSlot(void *slot, int32 mi, uint8 createdBy) { std::allocator<CTrain>().construct((CTrain*)slot, mi, createdBy); }
void Heli_ConstructInSlot(void *slot, int32 mi, uint8 createdBy) { std::allocator<CHeli>().construct((CHeli*)slot, mi, createdBy); }
void Plane_ConstructInSlot(void *slot, int32 mi, uint8 createdBy) { std::allocator<CPlane>().construct((CPlane*)slot, mi, createdBy); }
void Stinger_ConstructInSlot(void *slot) { std::allocator<CStinger>().construct((CStinger*)slot); }
// Automobile_SetPanelDamage and Automobile_SetDoorDamage are in Automobile.c // rouz edit (Claude)
void Bike_UpdateLeanMatrix(CEntity *bike) { ((CBike*)bike)->CalculateLeanMatrix(); }
// Member calls that Weapon.c needs
// Automobile_VehicleDamage is in Automobile.c // rouz edit (Claude)
bool Ped_CanSeeEntity(CEntity *ped, CEntity *ent, float threshold) { return ((CPed*)ped)->CanSeeEntity(ent, threshold); }
// PlayerPed_ReApplyMoveAnims is in PlayerPed.c // rouz edit (Claude)

// The ped animation callbacks that replays store by index
static void(*ReplayAnimCallbacks[])(CAnimBlendAssociation*, void*) =
{
	nil, &CPed::PedGetupCB, &CPed::PedStaggerCB, &CPed::PedEvadeCB, &CPed::FinishDieAnimCB,
	&CPed::FinishedWaitCB, &CPed::FinishLaunchCB, &CPed::FinishHitHeadCB, &CPed::PedAnimGetInCB, &CPed::PedAnimDoorOpenCB,
	&CPed::PedAnimPullPedOutCB, &CPed::PedAnimDoorCloseCB, &CPed::PedSetInCarCB, &CPed::PedSetOutCarCB, &CPed::PedAnimAlignCB,
	&CPed::PedSetDraggedOutCarCB, &CPed::PedAnimStepOutCarCB, &CPed::PedSetInTrainCB,
#ifdef GTA_TRAIN
	&CPed::PedSetOutTrainCB,
#endif
	&CPed::FinishedAttackCB,
	&CPed::FinishFightMoveCB, &PhonePutDownCB, &PhonePickUpCB, &CPed::PedAnimDoorCloseRollingCB, &CPed::FinishJumpCB,
	&CPed::PedLandCB, &CPed::RestoreHeadingRateCB, &CPed::PedSetQuickDraggedOutCarPositionCB, &CPed::PedSetDraggedOutCarPositionCB,
	&CPed::PedSetPreviousStateCB, &CPed::FinishedReloadCB, &CPed::PedSetGetInCarPositionCB,
	&CPed::PedAnimShuffleCB, &CPed::DeleteSunbatheIdleAnimCB, &StartTalkingOnMobileCB, &FinishTalkingOnMobileCB
};

uint8
Ped_FindReplayAnimCallbackID(void (*cb)(CAnimBlendAssociation*, void*))
{
	// Look the callback up in the table
	for (int i = 0; i < sizeof(ReplayAnimCallbacks) / sizeof(*ReplayAnimCallbacks); i++){
		if (ReplayAnimCallbacks[i] == cb)
			return i;
	}

	return 0;
}

void (*Ped_GetReplayAnimCallback(uint8 id))(CAnimBlendAssociation*, void*)
{
	return ReplayAnimCallbacks[id];
}
//- rouz edit (Claude)

// Cop peds in the ped pool, constructed and destroyed without the class operators new and delete
CCopPed *
CopPed_CreateInPool(int32 copType)
{
	CCopPed *cop = (CCopPed *)((CPed *)CPool_New(Pools_GetPedPool()));
	assert(cop);
	std::allocator<CCopPed>().construct(cop, (eCopType)copType);
	return cop;
}

void
CopPed_DestroyInPool(CCopPed *cop)
{
	// Run the destructor, then free the pool slot
	cop->DestructEntity();
	CPool_Delete(Pools_GetPedPool(), (CPed *)cop);
}

void
CopPed_Construct(CCopPed *cop, int32 copType)
{
	std::allocator<CCopPed>().construct(cop, (eCopType)copType);
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
// C++ sizes and the save dispatch that Pools.c needs
#include "DummyPed.h"
extern "C" {
void
Pools_GetEntrySizes(uint32 *ped, uint32 *vehicle, uint32 *building, uint32 *treadable, uint32 *object, uint32 *dummy)
{
	*ped = sizeof(CPlayerPed);
	*vehicle = sizeof(CAutomobile);
	*building = sizeof(CBuilding);
	*treadable = sizeof(CTreadable);
	*object = sizeof(CCutsceneObject);
	*dummy = sizeof(CDummyPed);
}
uint32 Pools_PlayerPedSaveSize(void) { return PlayerPed_nSaveStructSize; } // rouz edit (Claude)
uint32 Pools_AutomobileSaveSize(void) { return Automobile_nSaveStructSize; } // rouz edit (Claude)
uint32 Pools_BoatSaveSize(void) { return Boat_nSaveStructSize; } // rouz edit (Claude)
uint32 Pools_BikeSaveSize(void) { return Bike_nSaveStructSize; }
void Vehicle_SaveToBuf(CVehicle *vehicle, uint8 **buf) { vehicle->Save(*buf); }
void Vehicle_LoadFromBuf(CVehicle *vehicle, uint8 **buf) { vehicle->Load(*buf); }
void Ped_SaveToBuf(CPed *ped, uint8 **buf) { ped->Save(*buf); }
void Ped_LoadFromBuf(CPed *ped, uint8 **buf) { ped->Load(*buf); }
}
//- rouz edit (Claude)
