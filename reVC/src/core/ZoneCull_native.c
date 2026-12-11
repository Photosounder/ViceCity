//+ rouz edit (Claude)
// Camera, player, pool and entity operations for the cull zones, formerly ZoneCull.cpp
#include "common.h"
#include "Entity.h"
#include "Building.h"
#include "VehicleTypes.h"
#include "VehicleData.h"
#include "Vehicle.h"
#include "Pools.h"
#include "Camera.h"
#include "PlayerInfo.h"
#include "ZoneCull.h"

static CullZonesPosition
CullZonesPosition_FromC(const CVector *v)
{
	CullZonesPosition result;

	result.x = v->x;
	result.y = v->y;
	result.z = v->z;
	return result;
}

CullZonesPosition CullZonesHost_GameCamera(void)
{
	CVector v;

	Camera_GetGameCamPosition(&v);
	return CullZonesPosition_FromC(&v);
}
CullZonesPosition CullZonesHost_Player(void)
{
	CVector v;

	PlayerInfo_GetPlayerCoors(&v);
	return CullZonesPosition_FromC(&v);
}
float CullZonesHost_CameraX(void)
{
	CVector v;

	Camera_GetPosition(&v);
	return v.x;
}
float CullZonesHost_CameraY(void)
{
	CVector v;

	Camera_GetPosition(&v);
	return v.y;
}
CPool *CullZonesHost_BuildingPool(void)
{
	return Pools_GetBuildingPool();
}
CPool *CullZonesHost_TreadablePool(void)
{
	return Pools_GetTreadablePool();
}
CPool *CullZonesHost_VehiclePool(void)
{
	return Pools_GetVehiclePool();
}
CEntity *CullZonesHost_Building(void *slot)
{
	return Building_SlotAsEntity(slot);
}
CEntity *CullZonesHost_Treadable(void *slot)
{
	return Treadable_SlotAsEntity(slot);
}
CVehicle *CullZonesHost_Vehicle(void *slot)
{
	return (CVehicle *)slot;
}
bool CullZonesHost_IsSubway(CEntity *entity)
{
	return Entity_GetData(entity)->bIsSubway;
}
bool CullZonesHost_IsTrain(CVehicle *vehicle)
{
	return Vehicle_GetData(vehicle)->m_vehType == VEHICLE_TYPE_TRAIN;
}
uint8_t CullZonesHost_Track(CVehicle *vehicle)
{
	return Vehicle_GetTrainTrackId(vehicle);
}
void CullZonesHost_SetEntityVisible(CEntity *entity, bool visible)
{
	Entity_GetData(entity)->bIsVisible = visible;
}
void CullZonesHost_SetVehicleVisible(CVehicle *entity, bool visible)
{
	Entity_GetData(Vehicle_AsEntity(entity))->bIsVisible = visible;
}
//- rouz edit (Claude)
