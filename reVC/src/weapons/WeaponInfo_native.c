//+ rouz edit (Claude)
// Native operations for the weapon info, formerly WeaponInfo.cpp
#include "common.h"
#include "WeaponInfo_backend.h"
#include "main.h"
#include "AnimManager.h"
#include "WeaponType.h"
#include "WeaponModelInfo.h"

bool WeaponInfo_BackendIsShotgun(int32_t weapon)
{
	// The test of CWeapon::IsShotgun
	return weapon == WEAPONTYPE_SHOTGUN || weapon == WEAPONTYPE_SPAS12_SHOTGUN || weapon == WEAPONTYPE_STUBBY_SHOTGUN;
}
void WeaponInfo_BackendSetModelWeapon(int32_t model, int32_t weapon)
{
	WeaponModelInfo_SetWeaponOfModel(model, weapon);
}
const char *WeaponInfo_BackendAnimGroupName(enum AssocGroupId group)
{
	return AnimManager_GetAnimGroupName(group);
}
void WeaponInfo_BackendInitialising(void)
{
	debug("Initialising CWeaponInfo...\n");
}
void WeaponInfo_BackendLoading(void)
{
	debug("Loading weapon data...\n");
}
void WeaponInfo_BackendReady(void)
{
	debug("CWeaponInfo ready\n");
}
void WeaponInfo_BackendShuttingDown(void)
{
	debug("Shutting down CWeaponInfo...\n");
}
void WeaponInfo_BackendShutDown(void)
{
	debug("CWeaponInfo shut down\n");
}
void WeaponInfo_BackendUnknownFireType(void)
{
	Error("Unknown weapon fire type, WeaponInfo.cpp");
}
//- rouz edit (Claude)
