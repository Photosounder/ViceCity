//+ rouz edit (Claude)
// Entity, ped, pool, player and wanted-level operations for the event list, formerly EventList.cpp
#include "common.h"
#include "Events_backend.h"
#include "main.h"
#include "Game.h"
#include "Entity.h"
#include "PedData.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "PlayerInfo.h"
#include "Vehicle.h"
#include "Object.h"
#include "Pools.h"
#include "World.h"
#include "Wanted.h"

void Events_BackendDebug(const char *message)
{
	debug("%s", message);
}
void Events_BackendError(const char *message)
{
	Error("%s", message);
}
int32_t Events_BackendPedRef(CEntity *entity)
{
	return Pools_GetPedRef(Ped_FromEntity(entity));
}
int32_t Events_BackendVehicleRef(CEntity *entity)
{
	return Pools_GetVehicleRef(Vehicle_FromEntity(entity));
}
int32_t Events_BackendObjectRef(CEntity *entity)
{
	return Pools_GetObjectRef(Object_FromEntity(entity));
}
CPed *Events_BackendPedFromEntity(CEntity *entity)
{
	return Ped_FromEntity(entity);
}
EventsVector Events_BackendEntityPosition(CEntity *entity)
{
	// The matrix position row of the entity
	const CPlaceableData *placeable = Entity_GetPlaceable(entity);
	EventsVector result = { placeable->m_matrix.px, placeable->m_matrix.py, placeable->m_matrix.pz };
	return result;
}
void Events_BackendRegisterReference(CPed *ped, CPed **slot)
{
	Entity_RegisterReference(Ped_AsEntity(ped), (CEntity **)slot);
}
CPed *Events_BackendPlayer(void)
{
	return PlayerPed_AsPed(FindPlayerPed());
}
bool Events_BackendPedValid(CPed *ped)
{
	return Ped_IsPedPointerValid(ped);
}
int32_t Events_BackendWantedLevel(void)
{
	return Wanted_GetWantedLevel(PlayerPed_GetWanted(FindPlayerPed()));
}
bool Events_BackendChased(CPed *ped)
{
	return Ped_GetData(ped)->bBeingChasedByPolice;
}
bool Events_BackendDyingOrDead(CPed *ped)
{
	return Ped_DyingOrDead(ped);
}
int32_t *Events_BackendMoney(void)
{
	return &World_Players[World_PlayerInFocus].m_nMoney;
}
EventsVector Events_BackendPlayerCoors(void)
{
	CVector v;
	EventsVector result;

	PlayerInfo_GetPlayerCoors(&v);
	result.x = v.x;
	result.y = v.y;
	result.z = v.z;
	return result;
}
EventsVector Events_BackendPlayerPedPosition(void)
{
	return Events_BackendEntityPosition(Ped_AsEntity(PlayerPed_AsPed(FindPlayerPed())));
}
int32_t Events_BackendPolicePresence(EventsVector position, float radius)
{
	WantedVector plain = { position.x, position.y, position.z };

	return Wanted_WorkOutPolicePresence(plain, radius);
}
bool Events_BackendGermanGame(void)
{
	return Game_germanGame;
}
void Events_BackendCrime(enum eCrimeType type, EventsVector position, uint32_t id, bool copsDontCare)
{
	// The crime position is passed as a native vector, as the original did
	CVector native = { position.x, position.y, position.z };
	WantedPositionRef ref = { NULL, &native };

	Wanted_RegisterCrime(PlayerPed_GetWanted(FindPlayerPed()), type, ref, id, copsDontCare);
}
void Events_BackendImmediateCrime(enum eCrimeType type, EventsVector position, uint32_t id, bool copsDontCare)
{
	CVector native = { position.x, position.y, position.z };
	WantedPositionRef ref = { NULL, &native };

	Wanted_RegisterCrime_Immediately(PlayerPed_GetWanted(FindPlayerPed()), type, ref, id, copsDontCare);
}
void Events_BackendWantedNoDrop(int32_t level)
{
	Wanted_SetWantedLevelNoDrop(PlayerPed_GetWanted(FindPlayerPed()), level);
}
void Events_BackendPedWantedNoDrop(int32_t level)
{
	PlayerPed_SetWantedLevelNoDrop(FindPlayerPed(), level);
}
//- rouz edit (Claude)
