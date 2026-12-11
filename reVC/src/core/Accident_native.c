//+ rouz edit (Claude)
// Ped, world and pool reads for the accident events, formerly Accident.cpp
#include "common.h"
#include "Events_backend.h"
#include "main.h"
#include "Entity.h"
#include "PhysicalData.h"
#include "Physical.h"
#include "PedData.h"
#include "PedLogic.h"
#include "Ped.h"
#include "Pools.h"
#include "World.h"

_Static_assert((int)EVENTS_MISSION_CHAR == (int)MISSION_CHAR, "Original native pedestrian creation code");

bool Events_BackendIsPlayer(CPed *ped)
{
	return Ped_IsPlayer(Ped_AsEntity(ped));
}
uint8_t Events_BackendCreatedBy(CPed *ped)
{
	return Ped_GetData(ped)->CharCreatedBy;
}
bool Events_BackendScorched(CPed *ped)
{
	return Entity_GetData(Ped_AsEntity(ped))->bRenderScorched;
}
bool Events_BackendBodyPart(CPed *ped)
{
	return Ped_GetData(ped)->bBodyPartJustCameOff;
}
bool Events_BackendAllowRevive(CPed *ped)
{
	return Ped_GetData(ped)->bAllowMedicsToReviveMe;
}
bool Events_BackendInWater(CPed *ped)
{
	return Physical_GetData(Ped_AsEntity(ped))->bIsInWater;
}
bool Events_BackendHasSurface(CPed *ped)
{
	return Ped_GetData(ped)->m_pCurrentPhysSurface != nil;
}
EventsVector Events_BackendPedPosition(CPed *ped)
{
	// The matrix position row of the ped
	const CPlaceableData *placeable = Entity_GetPlaceable(Ped_AsEntity(ped));
	EventsVector result = { placeable->m_matrix.px, placeable->m_matrix.py, placeable->m_matrix.pz };
	return result;
}
float Events_BackendPedZ(CPed *ped)
{
	return Entity_GetPlaceable(Ped_AsEntity(ped))->m_matrix.pz;
}
bool Events_BackendVerticalLine(EventsVector position, float endZ)
{
	CVector point = { position.x, position.y, position.z };
	CColPoint collision;
	CEntity *entity;

	return World_ProcessVerticalLineP(&point, endZ, &collision, &entity, true, false, false, false, false, false, nil);
}
void Events_BackendSetLastAccident(CPed *ped, CAccident *accident)
{
	Ped_GetData(ped)->m_lastAccident = accident;
}
CPed *Events_BackendPed(int32_t reference)
{
	return Pools_GetPed(reference);
}
float Events_BackendHealth(CPed *ped)
{
	return Ped_GetData(ped)->m_fHealth;
}
//- rouz edit (Claude)
