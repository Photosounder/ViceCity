//+ rouz edit (Claude)
// Pool, ped, vehicle, cop and player operations for the wanted level, formerly Wanted.cpp
#include "common.h"
#include "Wanted_backend.h"
#include "Pools.h"
#include "Entity.h"
#include "PedData.h"
#include "PedStates.h"
#include "PedObjectives.h"
#include "Ped.h"
#include "CopPed.h"
#include "VehicleData.h"
#include "Vehicle.h"
#include "PlayerInfo.h"
#include "Darkel.h"
#include "Stats.h"
#include "main.h"
#include "World.h"

bool Wanted_BackendFrenzy(void)
{
	return Darkel_FrenzyOnGoing();
}
int32_t *Wanted_BackendAttained(void)
{
	return &Stats_WantedStarsAttained;
}
int32_t *Wanted_BackendEvaded(void)
{
	return &Stats_WantedStarsEvaded;
}
CPool *Wanted_BackendPedPool(void)
{
	return Pools_GetPedPool();
}
CPool *Wanted_BackendVehiclePool(void)
{
	return Pools_GetVehiclePool();
}
int16_t Wanted_BackendPedModel(CPed *ped)
{
	return Entity_GetData(Ped_AsEntity(ped))->m_modelIndex;
}
int16_t Wanted_BackendVehicleModel(CVehicle *vehicle)
{
	return Entity_GetData(Vehicle_AsEntity(vehicle))->m_modelIndex;
}
WantedVector Wanted_BackendPedPosition(CPed *ped)
{
	const CPlaceableData *placeable = Entity_GetPlaceable(Ped_AsEntity(ped));
	WantedVector result = { placeable->m_matrix.px, placeable->m_matrix.py, placeable->m_matrix.pz };
	return result;
}
WantedVector Wanted_BackendVehiclePosition(CVehicle *vehicle)
{
	const CPlaceableData *placeable = Entity_GetPlaceable(Vehicle_AsEntity(vehicle));
	WantedVector result = { placeable->m_matrix.px, placeable->m_matrix.py, placeable->m_matrix.pz };
	return result;
}
bool Wanted_BackendLawEnforcer(CVehicle *vehicle)
{
	return Vehicle_GetData(vehicle)->bIsLawEnforcer;
}
uint8_t Wanted_BackendVehicleStatus(CVehicle *vehicle)
{
	return Entity_GetData(Vehicle_AsEntity(vehicle))->m_status;
}
CVehicle *Wanted_BackendPlayerVehicle(void)
{
	return FindPlayerVehicle();
}
WantedVector Wanted_BackendPlayerCoors(void)
{
	CVector v;
	WantedVector result;

	PlayerInfo_GetPlayerCoors(&v);
	result.x = v.x;
	result.y = v.y;
	result.z = v.z;
	return result;
}
void Wanted_BackendClearCopState(CCopPed *cop)
{
	// The original resets, in order
	CPedData *ped = Ped_GetData(CopPed_AsPed(cop));

	CopPed_SetIsInPursuit(cop, false);
	ped->m_objective = OBJECTIVE_NONE;
	ped->m_prevObjective = OBJECTIVE_NONE;
	ped->m_nLastPedState = PED_NONE;
}
bool Wanted_BackendCopDying(CCopPed *cop)
{
	return Ped_DyingOrDead(CopPed_AsPed(cop));
}
void Wanted_BackendCopWander(CCopPed *cop, float path)
{
	Ped_SetWanderPath(CopPed_AsPed(cop), path);
}
WantedVector Wanted_BackendNativePosition(const CVector *value)
{
	WantedVector result = { value->x, value->y, value->z };
	return result;
}
void Wanted_BackendError(const char *message)
{
	Error("%s", message);
}
//- rouz edit (Claude)
