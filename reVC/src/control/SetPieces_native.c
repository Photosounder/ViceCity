//+ rouz edit (Claude)
// Player, vehicle, cop and world operations for the set pieces, formerly SetPieces.cpp
#include "common.h"
#include "SetPieces_backend.h"
#include "Entity.h"
#include "EntityLogic.h"
#include "PhysicalData.h"
#include "Physical.h"
#include "VehicleData.h"
#include "Vehicle.h"
#include "AutoPilot.h"
#include "Automobile.h"
#include "CarAI.h"
#include "PedData.h"
#include "Ped.h"
#include "PedObjectives.h"
#include "PedType.h"
#include "CopPed.h"
#include "PlayerPed.h"
#include "PlayerInfo.h"
#include "Wanted.h"
#include "World.h"
#include "ColModel.h"
#include "BaseModelInfo.h"
#include "ModelIds.h"
#include "VarConsole.h"

_Static_assert((int)SETPIECE_DRIVINGSTYLE_SLOW_DOWN_FOR_CARS == (int)DRIVINGSTYLE_SLOW_DOWN_FOR_CARS, "Original set-piece constant");
_Static_assert((int)SETPIECE_DRIVINGSTYLE_PLOUGH_THROUGH == (int)DRIVINGSTYLE_PLOUGH_THROUGH, "Original set-piece constant");
_Static_assert((int)SETPIECE_DRIVINGSTYLE_AVOID_CARS == (int)DRIVINGSTYLE_AVOID_CARS, "Original set-piece constant");
_Static_assert((int)SETPIECE_MISSION_SLOWLY_DRIVE_TOWARDS_PLAYER_1 == (int)MISSION_SLOWLY_DRIVE_TOWARDS_PLAYER_1, "Original set-piece constant");
_Static_assert((int)SETPIECE_MISSION_BLOCKPLAYER_FORWARDANDBACK == (int)MISSION_BLOCKPLAYER_FORWARDANDBACK, "Original set-piece constant");
_Static_assert((int)SETPIECE_MISSION_RAMCAR_CLOSE == (int)MISSION_RAMCAR_CLOSE, "Original set-piece constant");
_Static_assert((int)SETPIECE_TEMPACT_GOFORWARD == (int)TEMPACT_GOFORWARD, "Original set-piece constant");

static CEntity *
SetPieces_CopEntity(CCopPed *cop)
{
	return Ped_AsEntity(CopPed_AsPed(cop));
}
static CPlaceableData *
SetPieces_VehiclePlaceable(CVehicle *car)
{
	return Entity_GetPlaceable(Vehicle_AsEntity(car));
}
static float
SetPieces_EntityRadius(CEntity *entity)
{
	// CEntity::GetColModel: the collision model of the entity's model info
	const CColModel *col = ModelInfo_GetData(ModelRegistry_Get(Entity_GetData(entity)->m_modelIndex))->m_colModel;

	return col->spheres->bounds.radius;
}

#ifndef MASTER
void SetPieces_BackendRegisterDebug(bool *flag)
{
	VarConsole_AddBool(&VarConsole, "Show set pieces", flag, true);
}
#endif
SetPieceVector SetPieces_BackendPlayerCoors(void)
{
	CVector value;
	SetPieceVector result;

	PlayerInfo_GetPlayerCoors(&value);
	result.x = value.x;
	result.y = value.y;
	result.z = value.z;
	return result;
}
SetPiecePoint SetPieces_BackendPlayerSpeed(void)
{
	CVector value;
	SetPiecePoint result;

	PlayerInfo_GetPlayerSpeed(&value);
	result.x = value.x;
	result.y = value.y;
	return result;
}
int32_t SetPieces_BackendWanted(void)
{
	return Wanted_GetWantedLevel(PlayerPed_GetWanted(FindPlayerPed()));
}
CVehicle *SetPieces_BackendPlayerVehicle(void)
{
	return FindPlayerVehicle();
}
void SetPieces_BackendVehicleStatus(CVehicle *car, uint8_t status)
{
	Entity_GetData(Vehicle_AsEntity(car))->m_status = status;
}
void SetPieces_BackendOccupants(CVehicle *car)
{
	CarAI_AddPoliceCarOccupants(car);
}
void SetPieces_BackendRemoveVehicle(CVehicle *car)
{
	World_Remove(Vehicle_AsEntity(car));
}
void SetPieces_BackendRemoveCop(CCopPed *cop)
{
	World_Remove(SetPieces_CopEntity(cop));
}
void SetPieces_BackendDestroyVehicle(CVehicle *car)
{
	Vehicle_DestroyInPool(car);
}
void SetPieces_BackendDestroyCop(CCopPed *cop)
{
	CopPed_DestroyInPool(cop);
}
uint8_t *SetPieces_BackendCruiseSpeed(CVehicle *car)
{
	return &Vehicle_GetData(car)->AutoPilot.m_nCruiseSpeed;
}
float *SetPieces_BackendMaxSpeed(CVehicle *car)
{
	return &Vehicle_GetData(car)->AutoPilot.m_fMaxTrafficSpeed;
}
uint8_t *SetPieces_BackendDrivingStyle(CVehicle *car)
{
	return &Vehicle_GetData(car)->AutoPilot.m_nDrivingStyle;
}
uint8_t *SetPieces_BackendCarMission(CVehicle *car)
{
	return &Vehicle_GetData(car)->AutoPilot.m_nCarMission;
}
uint8_t *SetPieces_BackendTempAction(CVehicle *car)
{
	return &Vehicle_GetData(car)->AutoPilot.m_nTempAction;
}
uint32_t *SetPieces_BackendTempTime(CVehicle *car)
{
	return &Vehicle_GetData(car)->AutoPilot.m_nTimeTempAction;
}
uint32_t *SetPieces_BackendVehicleRangeTime(CVehicle *car)
{
	return &Vehicle_GetData(car)->m_nSetPieceExtendedRangeTime;
}
float *SetPieces_BackendDestinationX(CVehicle *car)
{
	return &Vehicle_GetData(car)->AutoPilot.m_vecDestinationCoors.x;
}
float *SetPieces_BackendDestinationY(CVehicle *car)
{
	return &Vehicle_GetData(car)->AutoPilot.m_vecDestinationCoors.y;
}
float *SetPieces_BackendDestinationZ(CVehicle *car)
{
	return &Vehicle_GetData(car)->AutoPilot.m_vecDestinationCoors.z;
}
SetPieceVector SetPieces_BackendForward(CVehicle *car)
{
	const CPlaceableData *placeable = SetPieces_VehiclePlaceable(car);
	SetPieceVector result;

	result.x = placeable->m_matrix.fx;
	result.y = placeable->m_matrix.fy;
	result.z = placeable->m_matrix.fz;
	return result;
}
void SetPieces_BackendMoveSpeed(CVehicle *car, SetPieceVector value)
{
	CPhysicalData *physical = Physical_GetData(Vehicle_AsEntity(car));

	physical->m_vecMoveSpeed.x = value.x;
	physical->m_vecMoveSpeed.y = value.y;
	physical->m_vecMoveSpeed.z = value.z;
}
float SetPieces_BackendGroundZ(float x, float y)
{
	return World_FindGroundZForCoord(x, y);
}
void SetPieces_BackendObjectiveCompleted(CCopPed *cop, bool value)
{
	Ped_GetData(CopPed_AsPed(cop))->bScriptObjectiveCompleted = value;
}
void SetPieces_BackendObjective(CCopPed *cop, SetPieceVector value)
{
	CVector position = { value.x, value.y, value.z };

	Ped_SetObjectiveToPos(CopPed_AsPed(cop), OBJECTIVE_GOTO_AREA_ON_FOOT, &position);
}
uint32_t *SetPieces_BackendCopRangeTime(CCopPed *cop)
{
	return &Ped_GetData(CopPed_AsPed(cop))->m_nExtendedRangeTimer;
}
CVehicle *SetPieces_BackendConstructVehicle(void)
{
	return Automobile_CreateInPool(MI_POLICE, RANDOM_VEHICLE);
}
CCopPed *SetPieces_BackendConstructCop(void)
{
	return CopPed_CreateInPool(COP_STREET);
}
bool SetPieces_BackendVerticalLine(SetPieceVector value, float *height)
{
	CVector position = { value.x, value.y, value.z };
	CColPoint point;
	CEntity *entity;
	bool hit = World_ProcessVerticalLineP(&position, -1000.0f, &point, &entity, true, false, false, false, true, false, NULL);

	// Copy only the original valid hit-height output before the C controller decides placement
	if (hit)
		*height = point.point.z;
	return hit;
}
float SetPieces_BackendHeightAboveRoad(CVehicle *car)
{
	return Vehicle_GetHeightAboveRoad(car);
}
void SetPieces_BackendSetForward(CVehicle *car, SetPieceVector value)
{
	CPlaceableData *placeable = SetPieces_VehiclePlaceable(car);

	placeable->m_matrix.fx = value.x;
	placeable->m_matrix.fy = value.y;
	placeable->m_matrix.fz = value.z;
}
void SetPieces_BackendSetRight(CVehicle *car, SetPieceVector value)
{
	CPlaceableData *placeable = SetPieces_VehiclePlaceable(car);

	placeable->m_matrix.rx = value.x;
	placeable->m_matrix.ry = value.y;
	placeable->m_matrix.rz = value.z;
}
void SetPieces_BackendSetUp(CVehicle *car, SetPieceVector value)
{
	CPlaceableData *placeable = SetPieces_VehiclePlaceable(car);

	placeable->m_matrix.ux = value.x;
	placeable->m_matrix.uy = value.y;
	placeable->m_matrix.uz = value.z;
}
void SetPieces_BackendVehiclePosition(CVehicle *car, SetPieceVector value)
{
	// CPlaceable::SetPosition: the matrix position row
	CPlaceableData *placeable = SetPieces_VehiclePlaceable(car);

	placeable->m_matrix.px = value.x;
	placeable->m_matrix.py = value.y;
	placeable->m_matrix.pz = value.z;
}
void SetPieces_BackendCopPosition(CCopPed *cop, SetPieceVector value)
{
	CPlaceableData *placeable = Entity_GetPlaceable(SetPieces_CopEntity(cop));

	placeable->m_matrix.px = value.x;
	placeable->m_matrix.py = value.y;
	placeable->m_matrix.pz = value.z;
}
float SetPieces_BackendVehicleRadius(CVehicle *car)
{
	return SetPieces_EntityRadius(Vehicle_AsEntity(car));
}
float SetPieces_BackendCopRadius(CCopPed *cop)
{
	return SetPieces_EntityRadius(SetPieces_CopEntity(cop));
}
void SetPieces_BackendColliding(SetPieceVector value, float radius, int16_t *total)
{
	CVector position = { value.x, value.y, value.z };

	World_FindObjectsKindaCollidingP(&position, radius, false, total, 16, NULL, false, true, true, false, false);
}
void SetPieces_BackendLawEnforcer(CVehicle *car, uint8_t enabled)
{
	Vehicle_SetLawEnforcer(car, enabled);
}
void SetPieces_BackendAddVehicle(CVehicle *car)
{
	World_Add(Vehicle_AsEntity(car));
}
void SetPieces_BackendAddCop(CCopPed *cop)
{
	World_Add(SetPieces_CopEntity(cop));
}
//- rouz edit (Claude)
