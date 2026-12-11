//+ rouz edit (Claude)
// Object, world, camera and water operations for the water creatures, formerly WaterCreatures.cpp
#include "common.h"
#include "WaterCreatures_backend.h"
#include "Entity.h"
#include "PhysicalData.h"
#include "Physical.h"
#include "ObjectState.h"
#include "Object.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "PlayerInfo.h"
#include "World.h"
#include "WaterLevel.h"
#include "Camera.h"
#include "MatrixMath.h"
#include "Pools.h"

_Static_assert(TEMP_OBJECT == WATER_CREATURE_TEMP_OBJECT && CONTROLLED_SUB_OBJECT == WATER_CREATURE_CONTROLLED_SUB_OBJECT, "Original native creation tags");

static CPlaceableData *
WaterCreatures_Placeable(CObject *object)
{
	return Entity_GetPlaceable(Object_AsEntity(object));
}
static WaterCreatureVector
WaterCreatures_FromFloats(float x, float y, float z)
{
	WaterCreatureVector result;

	result.x = x;
	result.y = y;
	result.z = z;
	return result;
}

int16_t *WaterCreatures_BackendTempCount(void)
{
	return Object_GetNumTempObjectsPtr();
}
CPool *WaterCreatures_BackendObjectPool(void)
{
	return Pools_GetObjectPool();
}
int8_t WaterCreatures_BackendCreatedBy(CObject *object)
{
	return Object_GetState(object)->ObjectCreatedBy;
}
void WaterCreatures_BackendConstruct(CObject *object, int16_t modelID)
{
	Object_Construct(object, modelID, true);
}
void WaterCreatures_BackendDestroy(CObject *object)
{
	Object_Destruct(object);
}
void WaterCreatures_BackendWorldRemove(CObject *object)
{
	World_Remove(Object_AsEntity(object));
}
void WaterCreatures_BackendWorldAdd(CObject *object)
{
	World_Add(Object_AsEntity(object));
}
void WaterCreatures_BackendSetPosition(CObject *object, const WaterCreaturePosition *position)
{
	// CPlaceable::SetPosition: the matrix position row
	CPlaceableData *placeable = WaterCreatures_Placeable(object);

	placeable->m_matrix.px = position->x;
	placeable->m_matrix.py = position->y;
	placeable->m_matrix.pz = position->z;
}
void WaterCreatures_BackendUpdateRW(CObject *object)
{
	Entity_UpdateMatrixRW(Object_AsEntity(object));
}
void WaterCreatures_BackendRotateZ(CObject *object, float angle)
{
	// CMatrix::SetRotateZOnly on the object matrix
	MatrixMath_SetRotateZOnly(WaterCreatures_Placeable(object)->m_matrix.f, angle);
}
void WaterCreatures_BackendSetCreatedBy(CObject *object, int8_t value)
{
	Object_GetState(object)->ObjectCreatedBy = value;
}
void WaterCreatures_BackendSetStatic(CObject *object, bool value)
{
	Entity_GetData(Object_AsEntity(object))->bIsStatic = value;
}
void WaterCreatures_BackendSetTouchingWater(CObject *object, bool value)
{
	Entity_GetData(Object_AsEntity(object))->bTouchingWater = value;
}
void WaterCreatures_BackendSetUnderwater(CObject *object, bool value)
{
	Entity_GetData(Object_AsEntity(object))->bUnderwater = value;
}
uint32_t *WaterCreatures_BackendEndTime(CObject *object)
{
	return &Object_GetState(object)->m_nEndOfLifeTime;
}
void WaterCreatures_BackendSetAlpha(CObject *object, int32_t value)
{
	Entity_SetRwObjectAlpha(Object_AsEntity(object), value);
}
bool WaterCreatures_BackendOnScreen(CObject *object)
{
	return Entity_IsOnScreen(Object_AsEntity(object));
}
WaterCreatureVector WaterCreatures_BackendPlayerPosition(void)
{
	const CPlaceableData *placeable = Entity_GetPlaceable(Ped_AsEntity(PlayerPed_AsPed(FindPlayerPed())));

	return WaterCreatures_FromFloats(placeable->m_matrix.px, placeable->m_matrix.py, placeable->m_matrix.pz);
}
WaterCreatureVector WaterCreatures_BackendVector(const WaterCreaturePosition *position)
{
	return WaterCreatures_FromFloats(position->x, position->y, position->z);
}
WaterCreatureVector WaterCreatures_BackendPosition(CObject *object)
{
	const CPlaceableData *placeable = WaterCreatures_Placeable(object);

	return WaterCreatures_FromFloats(placeable->m_matrix.px, placeable->m_matrix.py, placeable->m_matrix.pz);
}
WaterCreatureVector WaterCreatures_BackendRight(CObject *object)
{
	const CPlaceableData *placeable = WaterCreatures_Placeable(object);

	return WaterCreatures_FromFloats(placeable->m_matrix.rx, placeable->m_matrix.ry, placeable->m_matrix.rz);
}
const WaterCreaturePosition *WaterCreatures_BackendObjectPosition(CObject *object)
{
	// CMatrix::GetPosition: the position row viewed as a vector
	return (const WaterCreaturePosition *)&WaterCreatures_Placeable(object)->m_matrix.px;
}
bool WaterCreatures_BackendVisible(WaterCreaturePosition *position, float radius)
{
	return Camera_IsSphereVisible(position, radius);
}
bool WaterCreatures_BackendDepth(const WaterCreaturePosition *position, float *depth, float *level, float *ground)
{
	return WaterLevel_GetWaterDepthP(position, depth, level, ground);
}
void WaterCreatures_BackendSetZ(WaterCreaturePosition *position, float value)
{
	position->z = value;
}
void WaterCreatures_BackendSetMoveSpeed(CObject *object, WaterCreatureVector value)
{
	CPhysicalData *physical = Physical_GetData(Object_AsEntity(object));

	physical->m_vecMoveSpeed.x = value.x;
	physical->m_vecMoveSpeed.y = value.y;
	physical->m_vecMoveSpeed.z = value.z;
}
void WaterCreatures_BackendSetTurnSpeed(CObject *object, WaterCreatureVector value)
{
	CPhysicalData *physical = Physical_GetData(Object_AsEntity(object));

	physical->m_vecTurnSpeed.x = value.x;
	physical->m_vecTurnSpeed.y = value.y;
	physical->m_vecTurnSpeed.z = value.z;
}
void WaterCreatures_BackendWithFishPosition(const WaterCreaturePosition *position, WaterCreatureVector player, int32_t modelID, WaterCreatureSpawnCallback callback)
{
	// Keep the fish-position copy alive through visibility, depth, allocation and publication
	CVector fishPos = *position;

	callback(player, &fishPos, modelID);
}
//- rouz edit (Claude)
