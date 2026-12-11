//+ rouz edit (Claude)
// Entity, player and pool access for the reference lists, formerly References.cpp
#include "common.h"
#include "Entity.h"
#include "EntityLogic.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "Vehicle.h"
#include "Object.h"
#include "PlayerInfo.h"
#include "World.h"
#include "Pools.h"
#include "References_backend.h"

bool References_BackendIsBuilding(CEntity *entity)
{
	return Entity_IsBuilding(Entity_GetData(entity));
}
CReference **References_BackendFirst(CEntity *entity)
{
	return &Entity_GetData(entity)->m_pFirstReference;
}
CEntity *References_BackendPlayerVehicle(void)
{
	return Vehicle_AsEntity(FindPlayerVehicle());
}
CPlayerPed *References_BackendPlayerPed(void)
{
	return FindPlayerPed();
}
CEntity *References_BackendPlayerEntity(CPlayerPed *ped)
{
	return Ped_AsEntity(PlayerPed_AsPed(ped));
}
void References_BackendRestorePlayer(CPlayerPed *ped)
{
	World_Players[World_PlayerInFocus].m_pPed = ped;
}
CEntity **References_BackendPlayerSlot(void)
{
	return (CEntity **)&World_Players[World_PlayerInFocus].m_pPed;
}
CPool *References_BackendPedPool(void)
{
	return Pools_GetPedPool();
}
CPool *References_BackendVehiclePool(void)
{
	return Pools_GetVehiclePool();
}
CPool *References_BackendObjectPool(void)
{
	return Pools_GetObjectPool();
}
CEntity *References_BackendPed(void *slot)
{
	return Ped_AsEntity((CPed *)slot);
}
CEntity *References_BackendVehicle(void *slot)
{
	return Vehicle_AsEntity((CVehicle *)slot);
}
CEntity *References_BackendObject(void *slot)
{
	return Object_AsEntity((CObject *)slot);
}
//- rouz edit (Claude)
