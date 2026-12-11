//+ rouz edit (Claude)
// Player, HUD, vehicle and model reads for the user display, formerly User.cpp
#include "common.h"
#include "GameLogic.h"
#include "Hud.h"
#include "Entity.h"
#include "Vehicle.h"
#include "VehicleModelInfo.h"
#include "World.h"
#include "PlayerInfo.h"
#include "User_backend.h"

ZonesPosition UserDisplay_BackendPlayerPosition(void)
{
	// Capture the original player position once before either navigation-zone query
	CVector position;
	ZonesPosition result;

	PlayerInfo_GetPos(&World_Players[World_PlayerInFocus], &position);
	result.x = position.x;
	result.y = position.y;
	result.z = position.z;
	return result;
}
void UserDisplay_BackendSetZoneName(uint16_t *name)
{
	Hud_SetZoneName(name);
}
uint16_t **UserDisplay_BackendLastZoneName(void)
{
	// Expose the original HUD history slot for the ordered C reset
	return &Hud_m_pLastZoneName;
}
uint32_t *UserDisplay_BackendZoneState(void)
{
	// Expose the original HUD state slot for the following C reset
	return &Hud_m_ZoneState;
}
bool UserDisplay_BackendInVehicle(void)
{
	return PlayerInfo_InVehicle(&World_Players[World_PlayerInFocus]);
}
CVehicle *UserDisplay_BackendVehicle(void)
{
	return PlayerInfo_GetVehicle(&World_Players[World_PlayerInFocus]);
}
CVehicle *UserDisplay_BackendShortCutTaxi(void)
{
	return GameLogic_GetShortCutTaxiVehicle();
}
int16_t UserDisplay_BackendModelIndex(const CVehicle *vehicle)
{
	// The model index of the vehicle's entity data
	return Entity_GetData(Vehicle_AsEntity((CVehicle *)vehicle))->m_modelIndex;
}
char *UserDisplay_BackendGameName(int16_t model)
{
	return VehicleModelInfo_GetGameName(model);
}
void UserDisplay_BackendSetVehicleName(uint16_t *name)
{
	Hud_SetVehicleName(name);
}
//- rouz edit (Claude)
