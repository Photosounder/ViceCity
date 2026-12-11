//+ rouz edit (Claude)
// Entity, ped and world operations for the shot info, formerly ShotInfo_native.cpp
#include "common.h"
#include "ShotInfo_backend.h"
#include "Entity.h"
#include "EntityLogic.h"
#include "Ped.h"
#include "PedStates.h"
#include "World.h"
#include "VectorMath.h"

bool ShotInfo_HostIsPed(CEntity *entity)
{
	return Entity_IsPed(Entity_GetData(entity));
}
bool ShotInfo_HostValid(CEntity *entity)
{
	return Ped_IsPointerValid(entity);
}
int32_t ShotInfo_HostNearCount(CEntity *entity)
{
	return Ped_GetNumNearPeds(entity);
}
CEntity *ShotInfo_HostNearPed(CEntity *entity, int32_t index)
{
	return Ped_GetNearPed(entity, index);
}
bool ShotInfo_HostInControl(CEntity *entity)
{
	return Ped_IsPedInControl(entity);
}
ShotInfoVector ShotInfo_HostPosition(CEntity *entity)
{
	// The matrix position row of the entity
	const CPlaceableData *placeable = Entity_GetPlaceable(entity);
	ShotInfoVector result = { placeable->m_matrix.px, placeable->m_matrix.py, placeable->m_matrix.pz };
	return result;
}
bool ShotInfo_HostFireProof(CEntity *entity)
{
	return Entity_GetData(entity)->bFireProof;
}
bool ShotInfo_HostIsPlayer(CEntity *entity)
{
	return Ped_IsPlayer(entity);
}
void ShotInfo_HostFlee(CEntity *entity, CEntity *source, uint32_t duration)
{
	Ped_SetFindPathAndFlee(entity, source, duration);
}
void ShotInfo_HostSprint(CEntity *entity)
{
	Ped_SetMoveState(entity, PEDMOVE_SPRINT);
}
void ShotInfo_HostCarsOnFire(float x, float y, float z, float radius, CEntity *source)
{
	World_SetCarsOnFire(x, y, z, radius, source);
}
void ShotInfo_HostNormalise(ShotInfoVector *value)
{
	// The same normalisation CVector::Normalise performs
	VectorMath3 vector = { value->x, value->y, value->z };

	VectorMath_Normalise(&vector);
	value->x = vector.x;
	value->y = vector.y;
	value->z = vector.z;
}
void ShotInfo_HostDebug(const char *message)
{
	debug("%s", message);
}
void ShotInfo_HostAssert(const char *expression, const char *file, uint32_t line, const char *function)
{
	re3_assert(expression, file, line, function);
}
//- rouz edit (Claude)
