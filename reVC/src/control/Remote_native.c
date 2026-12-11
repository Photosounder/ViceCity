//+ rouz edit (Claude)
// Vehicle creation and setup, camera and player state for the remote-controlled car, formerly Remote.cpp
#include "common.h"
#include "Entity.h"
#include "EntityLogic.h"
#include "VehicleData.h"
#include "Vehicle.h"
#include "Automobile.h"
#include "AutoPilot.h"
#include "CarCtrl.h"
#include "Camera.h"
#include "World.h"
#include "PlayerInfo.h"
#include "Pools.h"
#include "MatrixMath.h"
#include "Remote_backend.h"

_Static_assert((int)REMOTE_RANDOM_VEHICLE == (int)RANDOM_VEHICLE, "Original remote-car constant");
_Static_assert((int)REMOTE_MISSION_VEHICLE == (int)MISSION_VEHICLE, "Original remote-car constant");
_Static_assert((int)REMOTE_MISSION_NONE == (int)MISSION_NONE, "Original remote-car constant");
_Static_assert((int)REMOTE_TEMPACT_NONE == (int)TEMPACT_NONE, "Original remote-car constant");
_Static_assert((int)REMOTE_DRIVINGSTYLE_STOP_FOR_CARS == (int)DRIVINGSTYLE_STOP_FOR_CARS, "Original remote-car constant");

RemoteVehicle *Remote_BackendAllocate(uint16_t model)
{
	return Automobile_CreateInPool(model, MISSION_VEHICLE);
}
float Remote_BackendBaseDistance(RemoteVehicle *car)
{
	return Entity_GetDistanceFromCentreOfMassToBaseOfModel(Entity_GetData(Vehicle_AsEntity(car)));
}
float Remote_BackendGroundZ(float x, float y, float z, bool *found)
{
	return World_FindGroundZFor3DCoord(x, y, z, found);
}
void Remote_BackendRotate(RemoteVehicle *car, float rotation)
{
	// CMatrix::SetRotateZOnly on the vehicle matrix
	MatrixMath_SetRotateZOnly(Entity_GetPlaceable(Vehicle_AsEntity(car))->m_matrix.f, rotation);
}
void Remote_BackendPosition(RemoteVehicle *car, float x, float y, float z)
{
	// CPlaceable::SetPosition: the matrix position row
	CPlaceableData *placeable = Entity_GetPlaceable(Vehicle_AsEntity(car));

	placeable->m_matrix.px = x;
	placeable->m_matrix.py = y;
	placeable->m_matrix.pz = z;
}
void Remote_BackendStatus(RemoteVehicle *car, uint8_t status)
{
	Entity_GetData(Vehicle_AsEntity(car))->m_status = status;
}
void Remote_BackendLocked(RemoteVehicle *car, bool value)
{
	Vehicle_GetData(car)->bIsLocked = value;
}
void Remote_BackendJoinRoad(RemoteVehicle *car)
{
	CarCtrl_JoinCarWithRoadSystem(car);
}
uint8_t *Remote_BackendCarMission(RemoteVehicle *car)
{
	return &Vehicle_GetData(car)->AutoPilot.m_nCarMission;
}
uint8_t *Remote_BackendTempAction(RemoteVehicle *car)
{
	return &Vehicle_GetData(car)->AutoPilot.m_nTempAction;
}
uint8_t *Remote_BackendDrivingStyle(RemoteVehicle *car)
{
	return &Vehicle_GetData(car)->AutoPilot.m_nDrivingStyle;
}
uint8_t *Remote_BackendCruiseSpeed(RemoteVehicle *car)
{
	return &Vehicle_GetData(car)->AutoPilot.m_nCruiseSpeed;
}
float *Remote_BackendMaxTrafficSpeed(RemoteVehicle *car)
{
	return &Vehicle_GetData(car)->AutoPilot.m_fMaxTrafficSpeed;
}
int8_t *Remote_BackendNextLane(RemoteVehicle *car)
{
	return &Vehicle_GetData(car)->AutoPilot.m_nNextLane;
}
int8_t *Remote_BackendCurrentLane(RemoteVehicle *car)
{
	return &Vehicle_GetData(car)->AutoPilot.m_nCurrentLane;
}
void Remote_BackendEngineOn(RemoteVehicle *car, bool value)
{
	Vehicle_GetData(car)->bEngineOn = value;
}
void Remote_BackendAddWorld(RemoteVehicle *car)
{
	World_Add(Vehicle_AsEntity(car));
}
RemoteVehicle *Remote_BackendPlayerVehicle(void)
{
	return FindPlayerVehicle();
}
RemoteVehicle **Remote_BackendRemoteSlot(void)
{
	return &World_Players[World_PlayerInFocus].m_pRemoteVehicle;
}
void Remote_BackendRegisterReference(RemoteVehicle *car, RemoteVehicle **slot)
{
	Entity_RegisterReference(Vehicle_AsEntity(car), (CEntity **)slot);
}
int32_t Remote_BackendAppearance(RemoteVehicle *car)
{
	return Vehicle_GetAppearanceOf(car);
}
void Remote_BackendTakeCamera(RemoteVehicle *car, int16_t mode)
{
	Camera_TakeControl(Vehicle_AsEntity(car), mode, INTERPOLATION, CAMCONTROL_SCRIPT);
}
void Remote_BackendZoom(int16_t value)
{
	Camera_SetZoomValueCamStringScript(value);
}
uint8_t *Remote_BackendCreatedBy(RemoteVehicle *car)
{
	return &Vehicle_GetData(car)->VehicleCreatedBy;
}
int32_t *Remote_BackendMissionCars(void)
{
	return &CarCtrl_NumMissionCars;
}
int32_t *Remote_BackendRandomCars(void)
{
	return &CarCtrl_NumRandomCars;
}
uint32_t *Remote_BackendLostTime(void)
{
	return &World_Players[World_PlayerInFocus].m_nTimeLostRemoteCar;
}
bool *Remote_BackendRemoteMode(void)
{
	return &World_Players[World_PlayerInFocus].m_bInRemoteMode;
}
bool *Remote_BackendBlowUp(void)
{
	return &World_Players[World_PlayerInFocus].field_D5;
}
bool *Remote_BackendLostFlag(void)
{
	return &World_Players[World_PlayerInFocus].field_D6;
}
//- rouz edit (Claude)
