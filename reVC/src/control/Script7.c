//+ rouz edit (Claude)
// Script commands 1200 to 1399, in C
#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "CarCtrl.h"
#include "ColStore.h"
#include "Coronas.h"
#include "CutsceneMgr.h"
#include "DMAudio.h"
#include "Explosion.h"
#include "GameLogic.h"
#include "General.h"
#include "Glass.h"
#include "Fluff.h"
#include "Hud.h"
#include "MBlur.h"
#include "Pad.h"
#include "PathFind.h"
#include "Pickups.h"
#include "Pools.h"
#include "Population.h"
#include "Radar.h"
#include "RoadBlocks.h"
#include "Ropes.h"
#include "SetPieces.h"
#include "SpecialFX.h"
#include "Stats.h"
#include "Streaming.h"
#include "Timecycle.h"
#include "Timer.h"
#include "User.h"
#include "World.h"
#include "Zones.h"
#include "ScriptArea.h"
#include "AnimManager.h"
#include "Text.h"
#include "OnscreenTimer.h"
#include "ModelIndices.h"
#include "ModelRegistry.h"
#include "BaseModelInfo.h"
#include "VehicleModelInfo.h"
#include "PlayerInfo.h"
#include "PlayerPed.h"
#include "Ped.h"
#include "Vehicle.h"
#include "Automobile.h"
#include "AutomobileLayout.h"
#include "AutomobileLogic.h"
#include "Object.h"
#include "Weapon.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "Physical.h"
#include "PhysicalRecords.h"
#include "Placeable.h"
#include <string.h>
#include <ctype.h>

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define OBJ(e) (&((CObjectStruct*)ENTCHK(e, ENTCHK_OBJ))->object) // rouz edit (Claude)
#define AUTO(e) (&((CAutomobileStruct*)ENTCHK(e, ENTCHK_AUTO))->automobile) // rouz edit (Claude)
#define PLAYER(e) ((CPlayerPedData*)((CPedStruct*)ENTCHK(e, ENTCHK_PLAYER) + 1)) // rouz edit (Claude)

// The C view of the running script's fields
#define SCR ((CRunningScriptData*)self)
#define CollectParameters(ip, n) RunningScript_CollectParameters(self, ip, n)
#define StoreParameters(ip, n) RunningScript_StoreParameters(self, ip, n)
#define UpdateCompareFlag(f) RunningScript_UpdateCompareFlag(self, f)
#define CollectNextParameterWithoutIncreasingPC(ip) RunningScript_CollectNextParameterWithoutIncreasingPC(self, ip)
#define GetPointerToScriptVariable(ip, type) RunningScript_GetPointerToScriptVariable(self, ip, type)

// Script parameters seen as floats or vectors
#define PARAMF(i) (*(float*)&ScriptParams[i])
#define PARAMV(i) (*(CVector*)&ScriptParams[i])

// The handling flags of a vehicle, as CVehicle::IsRealHeli and IsRealPlane
#define IS_REAL_HELI(v) (!!(VEH(v)->pHandling->Flags & HANDLING_IS_HELI))
#define IS_REAL_PLANE(v) (!!(VEH(v)->pHandling->Flags & HANDLING_IS_PLANE))
#define IS_CAR(v) (VEH(v)->m_vehType == VEHICLE_TYPE_CAR)
#define IS_BIKE(v) (VEH(v)->m_vehType == VEHICLE_TYPE_BIKE)

// The world position of an entity
static CVector
EntityPos(void *e)
{
	CMatrix *m = MAT(e);
	CVector r = { m->px, m->py, m->pz };
	return r;
}

// Rotates a vector by an entity's matrix without translating it, as Multiply3x3
static CVector
EntityRotate(void *e, CVector v)
{
	CMatrix *m = MAT(e);
	CVector r = {
		m->rx*v.x + m->fx*v.y + m->ux*v.z,
		m->ry*v.x + m->fy*v.y + m->uy*v.z,
		m->rz*v.x + m->fz*v.y + m->uz*v.z };
	return r;
}

// Reads a text label from the script, as CTheScripts::ReadTextLabelFromScript
static void
ReadTextLabelFromScript(uint32 *pIp, char *buf)
{
	strncpy(buf, (const char*)&TheScripts_ScriptSpace[*pIp], KEY_LENGTH_IN_SCRIPT);
}

// Reads a text key from the script and looks it up, as CTheScripts::GetTextByKeyFromScript
static wchar *
GetTextByKeyFromScript(uint32 *pIp)
{
	wchar *text = Text_Get(&TheText, (const char*)&TheScripts_ScriptSpace[*pIp]);
	*pIp += KEY_LENGTH_IN_SCRIPT;
	return text;
}

// Whether an entity lies within a 2D area, as CPlaceable::IsWithinArea
static bool
IsWithinArea(void *e, float x1, float y1, float x2, float y2)
{
	return Placeable_IsWithinArea2D(Entity_GetPlaceable((CEntity*)e), x1, y1, x2, y2);
}

// Whether an entity lies within a 3D box, as CPlaceable::IsWithinArea
static bool
IsWithinArea3D(void *e, float x1, float y1, float z1, float x2, float y2, float z2)
{
	return Placeable_IsWithinArea3D(Entity_GetPlaceable((CEntity*)e), x1, y1, z1, x2, y2, z2);
}

// The level of a vehicle's position, as stored in its zone level
static void
SetZoneLevelFromPosition(CVehicle *pVehicle)
{
	CVector pos = EntityPos(pVehicle);
	PHYS(pVehicle)->m_nZoneLevel = Zones_GetLevelFromPosition(*(ZonesPosition*)&pos);
}

// Places a newly created random char on its car, as both random char commands do
static void
SetupRandomCharInCar(CPed *pPed, CVehicle *pVehicle)
{
	CPedData *pd = PED(pPed);
	CVector pos = EntityPos(pVehicle);
	pd->CharCreatedBy = MISSION_CHAR;
	pd->bRespondsToThreats = false;
	pd->bAllowMedicsToReviveMe = false;
	pd->bIsPlayerFriend = false;
	if (VEH(pVehicle)->bIsBus)
		pd->bRenderPedInCar = false;
	MAT(pPed)->px = pos.x;
	MAT(pPed)->py = pos.y;
	MAT(pPed)->pz = pos.z;
	Placeable_SetOrientation(Entity_GetPlaceable((CEntity*)pPed), 0.0f, 0.0f, 0.0f);
}

int8
RunningScript_ProcessCommands1200To1299(CRunningScript *self, int32 command)
{
	uint32 *pIp = &SCR->m_nIp;
	switch (command) {
	case COMMAND_IS_INT_VAR_GREATER_THAN_CONSTANT:
	{
		int32* ptr = GetPointerToScriptVariable(pIp, VAR_GLOBAL);
		CollectParameters(pIp, 1);
		UpdateCompareFlag(*ptr > ScriptParams[0]);
		return 0;
	}
	case COMMAND_IS_INT_LVAR_GREATER_THAN_CONSTANT:
	{
		int32* ptr = GetPointerToScriptVariable(pIp, VAR_LOCAL);
		CollectParameters(pIp, 1);
		UpdateCompareFlag(*ptr > ScriptParams[0]);
		return 0;
	}
	case COMMAND_IS_CONSTANT_GREATER_THAN_INT_VAR:
	{
		CollectParameters(pIp, 1);
		int32* ptr = GetPointerToScriptVariable(pIp, VAR_GLOBAL);
		UpdateCompareFlag(ScriptParams[0] > *ptr);
		return 0;
	}
	case COMMAND_IS_CONSTANT_GREATER_THAN_INT_LVAR:
	{
		CollectParameters(pIp, 1);
		int32* ptr = GetPointerToScriptVariable(pIp, VAR_LOCAL);
		UpdateCompareFlag(ScriptParams[0] > *ptr);
		return 0;
	}
	case COMMAND_IS_INT_VAR_GREATER_OR_EQUAL_TO_CONSTANT:
	{
		int32* ptr = GetPointerToScriptVariable(pIp, VAR_GLOBAL);
		CollectParameters(pIp, 1);
		UpdateCompareFlag(*ptr >= ScriptParams[0]);
		return 0;
	}
	case COMMAND_IS_INT_LVAR_GREATER_OR_EQUAL_TO_CONSTANT:
	{
		int32* ptr = GetPointerToScriptVariable(pIp, VAR_LOCAL);
		CollectParameters(pIp, 1);
		UpdateCompareFlag(*ptr >= ScriptParams[0]);
		return 0;
	}
	case COMMAND_IS_CONSTANT_GREATER_OR_EQUAL_TO_INT_VAR:
	{
		CollectParameters(pIp, 1);
		int32* ptr = GetPointerToScriptVariable(pIp, VAR_GLOBAL);
		UpdateCompareFlag(ScriptParams[0] >= *ptr);
		return 0;
	}
	case COMMAND_IS_CONSTANT_GREATER_OR_EQUAL_TO_INT_LVAR:
	{
		CollectParameters(pIp, 1);
		int32* ptr = GetPointerToScriptVariable(pIp, VAR_LOCAL);
		UpdateCompareFlag(ScriptParams[0] >= *ptr);
		return 0;
	}
	case COMMAND_GET_CHAR_WEAPON_IN_SLOT:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		CWeaponData *weapon = &PED(pPed)->m_weapons[ScriptParams[1] - 1];
		ScriptParams[0] = weapon->m_eWeaponType;
		ScriptParams[1] = weapon->m_nAmmoTotal;
		ScriptParams[2] = Pickups_ModelForWeapon((eWeaponType)ScriptParams[0]);
		StoreParameters(pIp, 3);
		return 0;
	}
	case COMMAND_GET_CLOSEST_STRAIGHT_ROAD:
	{
		CollectParameters(pIp, 5);
		int node1, node2;
		float angle;
		PathFind_FindNodePairClosestToCoors(&PARAMV(0), PATH_CAR, &node1, &node2, &angle,
			PARAMF(3), PARAMF(4), true, true, false);
		if (node1 == -1) {
			for (int i = 0; i < 7; i++)
				ScriptParams[i] = 0;
		}
		else {
			PathFind_FindNodeCoorsForScript(node1, &PARAMV(0));
			PathFind_FindNodeCoorsForScript(node2, &PARAMV(3));
			PARAMF(6) = angle;
		}
		StoreParameters(pIp, 7);
		return 0;
	}
	case COMMAND_SET_CAR_FORWARD_SPEED:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		script_assert(pVehicle);
		float speed = PARAMF(1) / GAME_SPEED_TO_CARAI_SPEED;
		// Set the move speed along the vehicle's forward axis
		CMatrix *m = MAT(pVehicle);
		PHYS(pVehicle)->m_vecMoveSpeed.x = m->fx * speed;
		PHYS(pVehicle)->m_vecMoveSpeed.y = m->fy * speed;
		PHYS(pVehicle)->m_vecMoveSpeed.z = m->fz * speed;
		if (IS_REAL_HELI(pVehicle) && IS_CAR(pVehicle))
			AUTO(pVehicle)->m_aWheelSpeed[1] = 0.22f;
		return 0;
	}
	case COMMAND_SET_AREA_VISIBLE:
		CollectParameters(pIp, 1);
		Game_currArea = ScriptParams[0];
		Streaming_RemoveBuildingsNotInArea(ScriptParams[0]);
		return 0;
	case COMMAND_SET_CUTSCENE_ANIM_TO_LOOP:
	{
		char key[KEY_LENGTH_IN_SCRIPT];
		ReadTextLabelFromScript(pIp, key);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		CutsceneMgr_SetCutsceneAnimToLoop(key);
		return 0;
	}
	case COMMAND_MARK_CAR_AS_CONVOY_CAR:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		script_assert(pVehicle);
		VEH(pVehicle)->bPartOfConvoy = ScriptParams[1];
		return 0;
	}
	case COMMAND_RESET_HAVOC_CAUSED_BY_PLAYER:
	{
		CollectParameters(pIp, 1);
		World_Players[ScriptParams[0]].m_nHavocLevel = 0;
		return 0;
	}
	case COMMAND_GET_HAVOC_CAUSED_BY_PLAYER:
	{
		CollectParameters(pIp, 1);
		ScriptParams[0] = World_Players[ScriptParams[0]].m_nHavocLevel;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_CREATE_SCRIPT_ROADBLOCK:
	{
		CollectParameters(pIp, 6);
		RoadBlocks_RegisterScriptRoadBlock(*(RoadBlockVector*)&ScriptParams[0], *(RoadBlockVector*)&ScriptParams[3]);
		return 0;
	}
	case COMMAND_CLEAR_ALL_SCRIPT_ROADBLOCKS:
	{
		RoadBlocks_ClearScriptRoadBlocks();
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_WALK_TO_CHAR:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		CPed* pTargetPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[1]));
		script_assert(pTargetPed);
		PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjectiveEntity(pPed, OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING, pTargetPed);
		return 0;
	}
	//case COMMAND_IS_PICKUP_IN_ZONE:
	case COMMAND_GET_OFFSET_FROM_CHAR_IN_WORLD_COORDS:
	{
		CollectParameters(pIp, 4);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		// Transform the offset into world space
		CVector offset = EntityRotate(pPed, PARAMV(1));
		CVector pos = EntityPos(pPed);
		PARAMF(0) = offset.x + pos.x;
		PARAMF(1) = offset.y + pos.y;
		PARAMF(2) = offset.z + pos.z;
		StoreParameters(pIp, 3);
		return 0;
	}
	case COMMAND_HAS_CHAR_BEEN_PHOTOGRAPHED:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		bool result = false;
		if (PED(pPed)->bHasBeenPhotographed) {
			result = true;
			PED(pPed)->bHasBeenPhotographed = false;
		}
		UpdateCompareFlag(result);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_AIM_GUN_AT_CHAR:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		CPed* pTargetPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[1]));
		script_assert(pTargetPed);
		PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjectiveEntity(pPed, OBJECTIVE_AIM_GUN_AT, pTargetPed);
		return 0;
	}
	case COMMAND_SWITCH_SECURITY_CAMERA:
	{
		CollectParameters(pIp, 1);
		SpecialFX_bVideoCam = ScriptParams[0] != 0;
		return 0;
	}
	//case COMMAND_IS_CHAR_IN_FLYING_VEHICLE:
	case COMMAND_IS_PLAYER_IN_FLYING_VEHICLE:
	{
		CollectParameters(pIp, 1);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		CVehicle *pVehicle = PED(pPed)->m_pMyVehicle;
		UpdateCompareFlag(PED(pPed)->bInVehicle && (Vehicle_GetAppearanceOf(pVehicle) == VEHICLE_APPEARANCE_HELI || Vehicle_GetAppearanceOf(pVehicle) == VEHICLE_APPEARANCE_PLANE));
		return 0;
	}
	//case COMMAND_HAS_SONY_CD_BEEN_READ:
	//case COMMAND_GET_NUMBER_OF_SONY_CDS_READ:
	//case COMMAND_ADD_SHORT_RANGE_BLIP_FOR_COORD_OLD:
	//case COMMAND_ADD_SHORT_RANGE_BLIP_FOR_COORD:
	case COMMAND_ADD_SHORT_RANGE_SPRITE_BLIP_FOR_COORD:
	{
		CollectParameters(pIp, 4);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		Radar_GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
		int id = Radar_SetShortRangeCoordBlip(BLIP_COORD, pos, 5, BLIP_DISPLAY_BOTH);
		Radar_SetBlipSprite(id, ScriptParams[3]);
		ScriptParams[0] = id;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_ADD_MONEY_SPENT_ON_CLOTHES:
		CollectParameters(pIp, 1);
		Stats_MoneySpentOnFashion(ScriptParams[0]);
		return 0;

	case COMMAND_SET_HELI_ORIENTATION:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CVehicle* pHeli = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		script_assert(pHeli && IS_CAR(pHeli) && IS_REAL_HELI(pHeli));
		float fAngle = DEGTORAD(PARAMF(1) - 90.0f);
		// Delegate the angle wrapping to the C implementation
		fAngle = General_RaiseBelow(fAngle, 0.0f, TWOPI);
		fAngle = General_ReduceAbove(fAngle, TWOPI, TWOPI);
		AUTO(pHeli)->m_fHeliOrientation = fAngle;
		return 0;
	}
	case COMMAND_CLEAR_HELI_ORIENTATION:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CVehicle* pHeli = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		script_assert(pHeli && IS_CAR(pHeli) && IS_REAL_HELI(pHeli));
		AUTO(pHeli)->m_fHeliOrientation = -1.0f;
		return 0;
	}
	case COMMAND_PLANE_GOTO_COORDS:
	{
		CollectParameters(pIp, 5);
		// Access raw storage through the C store or pool API
		CVehicle* pPlane = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		script_assert(pPlane && IS_CAR(pPlane) && IS_REAL_PLANE(pPlane));
		Automobile_TellPlaneToGoToCoors((CAutomobileStruct*)pPlane, PARAMF(1), PARAMF(2), PARAMF(3), ScriptParams[4]);
		return 0;
	}
	case COMMAND_GET_NTH_CLOSEST_CAR_NODE:
	{
		CollectParameters(pIp, 4);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		PathFind_FindNodeCoorsForScript(PathFind_FindNthNodeClosestToCoors(&pos, 0, 999999.9f, true, true, ScriptParams[3] - 1, false), &PARAMV(0));
		StoreParameters(pIp, 3);
		return 0;
	}
	//case COMMAND_GET_NTH_CLOSEST_CHAR_NODE:
	case COMMAND_DRAW_WEAPONSHOP_CORONA:
	{
		CollectParameters(pIp, 9);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		Coronas_RegisterCoronaTypeNear((uintptr)self + *pIp, ScriptParams[6], ScriptParams[7], ScriptParams[8], 255, &pos, PARAMF(3),
			150.0f, ScriptParams[4], ScriptParams[5], 1, 0, 0, 0.0f, false, 0.2f);
		return 0;
	}
	case COMMAND_SET_ENABLE_RC_DETONATE_ON_CONTACT:
	{
		CollectParameters(pIp, 1);
		*Vehicle_GetDisableRemoteDetonationOnContactPtr() = (ScriptParams[0] == 0);
		return 0;
	}
	case COMMAND_FREEZE_CHAR_POSITION:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		PHYS(pPed)->bIsFrozen = ScriptParams[1];
		return 0;
	}
	case COMMAND_SET_CHAR_DROWNS_IN_WATER:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		PED(pPed)->bDrownsInWater = ScriptParams[1];
		return 0;
	}
	case COMMAND_SET_OBJECT_RECORDS_COLLISIONS:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
		script_assert(pObject);
		ENT(pObject)->bUseCollisionRecords = ScriptParams[1];
		return 0;
	}
	case COMMAND_HAS_OBJECT_COLLIDED_WITH_ANYTHING:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
		script_assert(pObject);
		UpdateCompareFlag(PHYS(pObject)->m_nCollisionRecords != 0);
		return 0;
	}
	case COMMAND_REMOVE_RC_BUGGY:
	{
		PlayerInfo_BlowUpRCBuggy(&World_Players[World_PlayerInFocus], false);
		return 0;
	}
	//case COMMAND_HAS_PHOTOGRAPH_BEEN_TAKEN:
	case COMMAND_GET_CHAR_ARMOUR:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		ScriptParams[0] = PED(pPed)->m_fArmour;
		StoreParameters(pIp, 1);
		return 0;
	}
	//case COMMAND_SET_CHAR_ARMOUR:
	case COMMAND_SET_HELI_STABILISER:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		script_assert(pVehicle);
		VEH(pVehicle)->bHeliMinimumTilt = ScriptParams[1];
		return 0;
	}
	case COMMAND_SET_CAR_STRAIGHT_LINE_DISTANCE:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		script_assert(pVehicle);
		VEH(pVehicle)->AutoPilot.m_nSwitchDistance = ScriptParams[1];
		return 0;
	}
	case COMMAND_POP_CAR_BOOT:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CVehicle* pCar = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		script_assert(pCar && IS_CAR(pCar));
		Automobile_PopBoot(pCar);
		return 0;
	}
	case COMMAND_SHUT_PLAYER_UP:
	{
		CollectParameters(pIp, 2);
		DMAudio_ShutUpPlayerTalking(!!ScriptParams[1]);
		return 0;
	}
	case COMMAND_SET_PLAYER_MOOD:
	{
		CollectParameters(pIp, 3);
		DMAudio_SetPlayersMood(ScriptParams[1], ScriptParams[2]);
		return 0;
	}
	case COMMAND_REQUEST_COLLISION:
	{
		CollectParameters(pIp, 2);
		CVector2D pos;
		pos.x = PARAMF(0);
		pos.y = PARAMF(1);
		ColStore_RequestCollisionP(&pos);
		return 0;
	}
	case COMMAND_LOCATE_OBJECT_2D:
	case COMMAND_LOCATE_OBJECT_3D:
		RunningScript_LocateObjectCommand(self, command, pIp);
		return 0;
	case COMMAND_IS_OBJECT_IN_WATER:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
		script_assert(pObject);
		UpdateCompareFlag(PHYS(pObject)->bIsInWater);
		return 0;
	}
	//case COMMAND_SET_CHAR_OBJ_STEAL_ANY_CAR_EVEN_MISSION_CAR:
	case COMMAND_IS_OBJECT_IN_AREA_2D:
	case COMMAND_IS_OBJECT_IN_AREA_3D:
		RunningScript_ObjectInAreaCheckCommand(self, command, pIp);
		return 0;
	case COMMAND_SET_CHAR_CROUCH:
	{
		CollectParameters(pIp, 3);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		if (ScriptParams[1]) {
			PED(pPed)->bCrouchWhenShooting = true;
			Ped_SetDuck(pPed, ScriptParams[2], true);
		}
		else {
			Ped_ClearDuckEx(pPed, true);
			PED(pPed)->bCrouchWhenShooting = false;
		}
		return 0;
	}
	case COMMAND_SET_ZONE_CIVILIAN_CAR_INFO:
	{
		char label[12];
		int16 carDensities[CARCLASS_NUM_CAR_CLASSES] = { 0 };
		int16 boatDensities[CARCLASS_NUM_BOAT_CLASSES] = { 0 };
		int i;

		ReadTextLabelFromScript(pIp, label);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		CollectParameters(pIp, 12);
		for (i = 0; i < CARCLASS_NUM_CAR_CLASSES; i++)
			carDensities[i] = ScriptParams[i + 1];
		for (i = 0; i < CARCLASS_NUM_BOAT_CLASSES; i++)
			boatDensities[i] = ScriptParams[i + 1 + CARCLASS_NUM_CAR_CLASSES];
		int zone = Zones_FindZoneByLabelAndReturnIndex(label, ZONE_INFO);
		if (zone < 0) {
			debug("Couldn't find zone - %s\n", label);
			return 0;
		}
		while (zone >= 0) {
			Zones_SetZoneCivilianCarInfo(zone, ScriptParams[0], carDensities, boatDensities);
			zone = Zones_FindNextZoneByLabelAndReturnIndex(label, ZONE_INFO);
		}
		return 0;
	}
	case COMMAND_REQUEST_ANIMATION:
	{
		char key[KEY_LENGTH_IN_SCRIPT];
		ReadTextLabelFromScript(pIp, key);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		// Use the complete C animation manager at the original call boundary
		Streaming_RequestAnim(AnimManager_GetAnimationBlockIndex(key), STREAMFLAGS_SCRIPTOWNED);
		return 0;
	}
	case COMMAND_HAS_ANIMATION_LOADED:
	{
		char key[KEY_LENGTH_IN_SCRIPT];
		ReadTextLabelFromScript(pIp, key);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		// Use the complete C animation manager at the original call boundary
		UpdateCompareFlag(AnimManager_GetAnimationBlockByName(key)->isLoaded);
		return 0;
	}
	case COMMAND_REMOVE_ANIMATION:
	{
		char key[KEY_LENGTH_IN_SCRIPT];
		ReadTextLabelFromScript(pIp, key);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		// Use the complete C animation manager at the original call boundary
		Streaming_RemoveAnim(AnimManager_GetAnimationBlockIndex(key));
		return 0;
	}
	case COMMAND_IS_CHAR_WAITING_FOR_WORLD_COLLISION:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		UpdateCompareFlag(ENT(pPed)->bIsStaticWaitingForCollision);
		return 0;
	}
	case COMMAND_IS_CAR_WAITING_FOR_WORLD_COLLISION:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		script_assert(pVehicle);
		UpdateCompareFlag(ENT(pVehicle)->bIsStaticWaitingForCollision);
		return 0;
	}
	case COMMAND_IS_OBJECT_WAITING_FOR_WORLD_COLLISION:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
		script_assert(pObject);
		UpdateCompareFlag(ENT(pObject)->bIsStaticWaitingForCollision);
		return 0;
	}
	case COMMAND_SET_CHAR_SHUFFLE_INTO_DRIVERS_SEAT:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		Ped_PedShuffle(pPed);
		return 0;
	}
	case COMMAND_ATTACH_CHAR_TO_OBJECT:
	{
		CollectParameters(pIp, 8);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[1]));
		Ped_AttachPedToEntity(pPed, (CEntity*)pObject, &PARAMV(2), ScriptParams[5], DEGTORAD(ScriptParams[6]), ScriptParams[7]);
		return 0;
	}
	case COMMAND_SET_CHAR_AS_PLAYER_FRIEND:
	{
		CollectParameters(pIp, 3);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		PED(pPed)->bIsPlayerFriend = ScriptParams[2];
		return 0;
	}
	//case COMMAND_DISPLAY_NTH_ONSCREEN_COUNTER:
	case COMMAND_DISPLAY_NTH_ONSCREEN_COUNTER_WITH_STRING:
	{
		char onscreen_str[12];
		script_assert(TheScripts_ScriptSpace[(*pIp)++] == ARGUMENT_GLOBALVAR);
		uint16 var = TheScripts_Read2BytesFromScript(pIp);
		CollectParameters(pIp, 2);
		wchar* text = Text_Get(&TheText, (char*)&TheScripts_ScriptSpace[*pIp]); // ???
		(void)text;
		strncpy(onscreen_str, (char*)&TheScripts_ScriptSpace[*pIp], KEY_LENGTH_IN_SCRIPT);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		OnscreenTimer_AddCounter(&OnscreenTimer_state, var, ScriptParams[0], onscreen_str, ScriptParams[1] - 1);
		return 0;
	}
	case COMMAND_ADD_SET_PIECE:
	{
		CollectParameters(pIp, 13);
		SetPieces_AddOne(ScriptParams[0],
			(SetPiecePoint){PARAMF(1), PARAMF(2)}, (SetPiecePoint){PARAMF(3), PARAMF(4)},
			(SetPiecePoint){PARAMF(5), PARAMF(6)}, (SetPiecePoint){PARAMF(7), PARAMF(8)},
			(SetPiecePoint){PARAMF(9), PARAMF(10)}, (SetPiecePoint){PARAMF(11), PARAMF(12)});
		return 0;
	}
	case COMMAND_SET_EXTRA_COLOURS:
	{
		CollectParameters(pIp, 2);
		TimeCycle_StartExtraColour(ScriptParams[0]-1, ScriptParams[1] != 0);
		return 0;
	}
	case COMMAND_CLEAR_EXTRA_COLOURS:
	{
		CollectParameters(pIp, 1);
		TimeCycle_StopExtraColour(ScriptParams[0]);
		return 0;
	}
	//case COMMAND_CLOSE_CAR_BOOT:
	case COMMAND_GET_WHEELIE_STATS:
	{
		CollectParameters(pIp, 1);
		CPlayerInfo* pPlayerInfo = &World_Players[ScriptParams[0]];
		ScriptParams[0] = pPlayerInfo->m_nLastTimeCarSpentOnTwoWheels;
		PARAMF(1) = pPlayerInfo->m_nLastDistanceCarTravelledOnTwoWheels;
		ScriptParams[2] = pPlayerInfo->m_nLastTimeSpentOnWheelie;
		PARAMF(3) = pPlayerInfo->m_nLastDistanceTravelledOnWheelie;
		ScriptParams[4] = pPlayerInfo->m_nLastTimeSpentOnStoppie;
		PARAMF(5) = pPlayerInfo->m_nLastDistanceTravelledOnStoppie;
		StoreParameters(pIp, 6);
		pPlayerInfo->m_nLastTimeCarSpentOnTwoWheels = 0;
		pPlayerInfo->m_nLastDistanceCarTravelledOnTwoWheels = 0.0f;
		pPlayerInfo->m_nLastTimeSpentOnWheelie = 0;
		pPlayerInfo->m_nLastDistanceTravelledOnWheelie = 0.0f;
		pPlayerInfo->m_nLastTimeSpentOnStoppie = 0;
		pPlayerInfo->m_nLastDistanceTravelledOnStoppie = 0.0f;
		return 0;
	}
	//case COMMAND_DISARM_CHAR:
	case COMMAND_BURST_CAR_TYRE:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		if (IS_BIKE(pVehicle)) {
			if (ScriptParams[1] == 2)
				ScriptParams[1] = 0;
			else if (ScriptParams[1] == 3)
				ScriptParams[1] = 1;
			Vehicle_BurstTyre(pVehicle, ScriptParams[1], true);
		}
		else {
			Vehicle_BurstTyre(pVehicle, ScriptParams[1], true);
		}
		return 0;
	}
	case COMMAND_IS_CHAR_OBJ_NO_OBJ:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		UpdateCompareFlag(PED(pPed)->m_prevObjective == OBJECTIVE_NONE && PED(pPed)->m_objective == OBJECTIVE_NONE);
		return 0;
	}
	case COMMAND_IS_PLAYER_WEARING:
	{
		CollectParameters(pIp, 1);
		char key[12];
		ReadTextLabelFromScript(pIp, key);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		for (int i = 0; i < KEY_LENGTH_IN_SCRIPT; i++)
			key[i] = tolower(key[i]);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		UpdateCompareFlag(strcmp(key, ((CBaseModelInfoData*)ModelRegistry_Get(ENT(pPed)->m_modelIndex))->m_name) == 0);
		return 0;
	}
	case COMMAND_SET_PLAYER_CAN_DO_DRIVE_BY:
	{
		CollectParameters(pIp, 2);
		CPlayerInfo* pPlayerInfo = &World_Players[ScriptParams[0]];
		pPlayerInfo->m_bDriveByAllowed = ScriptParams[1];
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_SPRINT_TO_COORD:
	{
		CollectParameters(pIp, 3);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		CVector pos;
		pos.x = PARAMF(1);
		pos.y = PARAMF(2);
		pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjectiveToPos(pPed, OBJECTIVE_SPRINT_TO_AREA, &pos);
		return 0;
	}
	case COMMAND_CREATE_SWAT_ROPE:
	{
		CollectParameters(pIp, 3);
		// Enter the C rope algorithm with the script position
		Ropes_CreateRopeWithSwatComingDown(*(RopesVector*)&ScriptParams[0]);
		return 0;
	}
	//case COMMAND_SET_FIRST_PERSON_CONTROL_CAMERA:
	//case COMMAND_GET_NEAREST_TYRE_TO_POINT:
	case COMMAND_SET_CAR_MODEL_COMPONENTS:
	{
		CollectParameters(pIp, 3);
		VehicleModelInfo_ms_compsToUse[0] = ScriptParams[1];
		VehicleModelInfo_ms_compsToUse[1] = ScriptParams[2];
		return 0;
	}
	case COMMAND_SWITCH_LIFT_CAMERA:
	{
		CollectParameters(pIp, 1);
		SpecialFX_bLiftCam = ScriptParams[0] != 0;
		return 0;
	}
	case COMMAND_CLOSE_ALL_CAR_DOORS:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CVehicle* pCar = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		script_assert(pCar && IS_CAR(pCar));
		Automobile_CloseAllDoors(pCar);
		return 0;
	}
	case COMMAND_GET_DISTANCE_BETWEEN_COORDS_2D:
	{
		CollectParameters(pIp, 4);
		// Delegate the distance to the C implementation
		PARAMF(0) = ScriptMath_Distance2D(PARAMF(0), PARAMF(1), PARAMF(2), PARAMF(3));
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_GET_DISTANCE_BETWEEN_COORDS_3D:
	{
		CollectParameters(pIp, 6);
		// Delegate the distance to the C implementation
		PARAMF(0) = ScriptMath_Distance3D(PARAMF(0), PARAMF(1), PARAMF(2), PARAMF(3), PARAMF(4), PARAMF(5));
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_POP_CAR_BOOT_USING_PHYSICS:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CVehicle* pCar = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		script_assert(pCar && IS_CAR(pCar));
		Automobile_PopBootUsingPhysics(AUTO(pCar));
		return 0;
	}
	//case COMMAND_SET_FIRST_PERSON_WEAPON_CAMERA:
	case COMMAND_IS_CHAR_LEAVING_VEHICLE_TO_DIE:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		UpdateCompareFlag(PED(pPed)->m_objective == OBJECTIVE_LEAVE_CAR_AND_DIE);
		return 0;
	}
	case COMMAND_SORT_OUT_OBJECT_COLLISION_WITH_CAR:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
		script_assert(pObject);
		OBJ(pObject)->m_pCollidingEntity = (CEntity*)((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[1]));
		return 0;
	}
	//case COMMAND_GET_MAX_WANTED_LEVEL:
	case COMMAND_IS_CHAR_WANDER_PATH_CLEAR:
	{
		CollectParameters(pIp, 5);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		CVector pos = EntityPos(pPed);
		UpdateCompareFlag(World_IsWanderPathClearP(&pos, &PARAMV(0), PARAMF(3), 4));
		return 0;
	}
	//case COMMAND_PRINT_HELP_WITH_NUMBER:
	case COMMAND_PRINT_HELP_FOREVER:
	{
		wchar* text = GetTextByKeyFromScript(pIp);
		Hud_SetHelpMessageEx(text, false, true);
		return 0;
	}
	//case COMMAND_PRINT_HELP_FOREVER_WITH_NUMBER:
	default:
		script_assert(0);
	}
	return -1;
}

int8
RunningScript_ProcessCommands1300To1399(CRunningScript *self, int32 command)
{
	uint32 *pIp = &SCR->m_nIp;
	switch (command) {
	case COMMAND_SET_CHAR_CAN_BE_DAMAGED_BY_MEMBERS_OF_GANG:
	{
		CollectParameters(pIp, 3);
		// Access raw storage through the C store or pool API
		CPed* pTarget = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pTarget);
		uint8 flag = 1 << (uint8)ScriptParams[1];
		if (ScriptParams[2])
			PED(pTarget)->m_gangFlags |= flag;
		else
			PED(pTarget)->m_gangFlags &= ~flag;

		return 0;
	}
	case COMMAND_LOAD_AND_LAUNCH_MISSION_EXCLUSIVE:
		return 0;
	//case COMMAND_IS_MISSION_AUDIO_PLAYING:
	case COMMAND_CREATE_LOCKED_PROPERTY_PICKUP:
	{
		CollectParameters(pIp, 3);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y) + PICKUP_PLACEMENT_OFFSET;
		char key[KEY_LENGTH_IN_SCRIPT];
		ReadTextLabelFromScript(pIp, key);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		// Text_Get(&TheText,key);
		Pickups_GetActualPickupIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
		ScriptParams[0] = Pickups_GenerateNewOneEx(pos, MI_PICKUP_PROPERTY, PICKUP_PROPERTY_LOCKED, 0, 0, false, key);
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_CREATE_FORSALE_PROPERTY_PICKUP:
	{
		CollectParameters(pIp, 4);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y) + PICKUP_PLACEMENT_OFFSET;
		char key[KEY_LENGTH_IN_SCRIPT];
		ReadTextLabelFromScript(pIp, key);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		// Text_Get(&TheText,key);
		Pickups_GetActualPickupIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
		ScriptParams[0] = Pickups_GenerateNewOneEx(pos, MI_PICKUP_PROPERTY_FORSALE, PICKUP_PROPERTY_FORSALE, ScriptParams[3], 0, false, key);
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_FREEZE_CAR_POSITION:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		script_assert(pVehicle);
		PHYS(pVehicle)->bIsFrozen = ScriptParams[1];
		PHYS(pVehicle)->bInfiniteMass = ScriptParams[1];
		return 0;
	}
	case COMMAND_HAS_CHAR_BEEN_DAMAGED_BY_CHAR:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		CPed* pTestedPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[1]));
		bool result = false;
		if (pPed) {
			CEntity *lastDam = PED(pPed)->m_lastDamEntity;
			if (lastDam) {
				if (lastDam == (CEntity*)pTestedPed)
					result = true;
				if (PED(pTestedPed)->bInVehicle && lastDam == (CEntity*)PED(pTestedPed)->m_pMyVehicle)
					result = true;
			}
		}else
			debug("HAS_CHAR_BEEN_DAMAGED_BY_CHAR - First character doesn't exist\n");
		UpdateCompareFlag(result);
		return 0;
	}
	//case COMMAND_HAS_CHAR_BEEN_DAMAGED_BY_CAR:
	//case COMMAND_HAS_CAR_BEEN_DAMAGED_BY_CHAR:
	//case COMMAND_HAS_CAR_BEEN_DAMAGED_BY_CAR:
	//case COMMAND_GET_RADIO_CHANNEL:
	//case COMMAND_DISPLAY_TEXT_WITH_3_NUMBERS:
	//case COMMAND_IS_CAR_DROWNING_IN_WATER:
	case COMMAND_IS_CHAR_DROWNING_IN_WATER:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		UpdateCompareFlag(pPed && PED(pPed)->bIsDrowning);
		return 0;
	}
	case COMMAND_DISABLE_CUTSCENE_SHADOWS:
	{
		CutsceneMgr_ms_useCutsceneShadows = false;
		return 0;
	}
	case COMMAND_HAS_GLASS_BEEN_SHATTERED_NEARBY:
	{
		CollectParameters(pIp, 3);

		bool shattered = false;
		if ( Glass_HasGlassBeenShatteredAtCoors(PARAMF(0), PARAMF(1), PARAMF(2)) )
			shattered = true;

		UpdateCompareFlag(shattered);
		return 0;
	}
	case COMMAND_ATTACH_CUTSCENE_OBJECT_TO_BONE:
	{
		CollectParameters(pIp, 3);
		// Access raw storage through the C store or pool API
		CutsceneMgr_AttachObjectToBone(((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0])), ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[1])), ScriptParams[2]);
		return 0;
	}
	case COMMAND_ATTACH_CUTSCENE_OBJECT_TO_COMPONENT:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CObject *obj1 = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
		CObject *obj2 = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[1]));

		char key[KEY_LENGTH_IN_SCRIPT];
		ReadTextLabelFromScript(pIp, key);
		*pIp += KEY_LENGTH_IN_SCRIPT;

		CutsceneMgr_AttachObjectToFrame(obj1, (CEntity*)obj2, key);
		return 0;
	}
	case COMMAND_SET_CHAR_STAY_IN_CAR_WHEN_JACKED:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		PED(pPed)->bStayInCarOnJack = ScriptParams[1];
		return 0;
	}
	//case COMMAND_IS_MISSION_AUDIO_LOADING:
	case COMMAND_ADD_MONEY_SPENT_ON_WEAPONS:
		CollectParameters(pIp, 1);
		Stats_MoneySpentOnWeapons(ScriptParams[0]);
		return 0;
	case COMMAND_ADD_MONEY_SPENT_ON_PROPERTY:
		CollectParameters(pIp, 1);
		Stats_MoneySpentOnProperty(ScriptParams[0]);
		return 0;
	//case COMMAND_ADD_MONEY_SPENT_ON_AUTO_PAINTING:
	case COMMAND_SET_CHAR_ANSWERING_MOBILE:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		if (ScriptParams[1])
			Ped_SetAnswerMobile(pPed);
		else
			Ped_ClearAnswerMobile(pPed);
		return 0;
	}
	case COMMAND_SET_PLAYER_DRUNKENNESS:
	{
		CollectParameters(pIp, 2);
		CPlayerInfo* pPlayerInfo = &World_Players[ScriptParams[0]];
		CPlayerPedData *player = PLAYER(pPlayerInfo->m_pPed);
		player->m_nDrunkenness = ScriptParams[1];
		player->m_nFadeDrunkenness = 0;
		if (player->m_nDrunkenness == 0)
			// Use the complete C motion-blur owner and its live shared state
			MBlur_ClearDrunkBlur();
		return 0;
	}
	//case COMMAND_GET_PLAYER_DRUNKENNESS:
	//case COMMAND_SET_PLAYER_DRUG_LEVEL:
	//case COMMAND_GET_PLAYER_DRUG_LEVEL:
	//case COMMAND_ADD_LOAN_SHARK_VISITS:
	case COMMAND_ADD_STORES_KNOCKED_OFF:
		CollectParameters(pIp, 1);
		Stats_NumOfStoresKnockedOff(ScriptParams[0]);
		return 0;
	//case COMMAND_ADD_MOVIE_STUNTS:
	case COMMAND_ADD_NUMBER_OF_ASSASSINATIONS:
		CollectParameters(pIp, 1);
		Stats_NumOfAssassinations(ScriptParams[0]);
		return 0;
	case COMMAND_ADD_PIZZAS_DELIVERED:
		CollectParameters(pIp, 1);
		Stats_NumOfPizzasDelivered(ScriptParams[0]);
		return 0;
	//case COMMAND_ADD_GARBAGE_PICKUPS:
	case COMMAND_ADD_ICE_CREAMS_SOLD:
		CollectParameters(pIp, 1);
		Stats_NumOfIceCreamSold(ScriptParams[0]);
		return 0;
	//case COMMAND_SET_TOP_SHOOTING_RANGE_SCORE:
	//case COMMAND_ADD_SHOOTING_RANGE_RANK:
	//case COMMAND_ADD_MONEY_SPENT_ON_GAMBLING:
	//case COMMAND_ADD_MONEY_WON_ON_GAMBLING:
	//case COMMAND_SET_LARGEST_GAMBLING_WIN:
	case COMMAND_SET_CHAR_IN_PLAYERS_GROUP_CAN_FIGHT:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		PED(pPed)->bDontFight = !ScriptParams[1];
		return 0;
	}
	case COMMAND_CLEAR_CHAR_WAIT_STATE:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		Ped_ClearWaitState(pPed);
		return 0;
	}
	case COMMAND_GET_RANDOM_CAR_OF_TYPE_IN_AREA_NO_SAVE:
	{
		CollectParameters(pIp, 5);
		int handle = -1;
		// Access raw storage through the C store or pool API
		uint32 i = CPool_GetSize(Pools_GetVehiclePool());
		float infX = PARAMF(0);
		float infY = PARAMF(1);
		float supX = PARAMF(2);
		float supY = PARAMF(3);
		while (i--) {
			// Access raw storage through the C store or pool API
			CVehicle* pVehicle = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
			if (!pVehicle)
				continue;
			if (Vehicle_GetAppearanceOf(pVehicle) != VEHICLE_APPEARANCE_CAR && Vehicle_GetAppearanceOf(pVehicle) != VEHICLE_APPEARANCE_BIKE)
				continue;
			if (ScriptParams[4] != ENT(pVehicle)->m_modelIndex && ScriptParams[4] >= 0)
				continue;
			if (VEH(pVehicle)->VehicleCreatedBy != RANDOM_VEHICLE)
				continue;
			if (!IsWithinArea(pVehicle, infX, infY, supX, supY))
				continue;
			// Access raw storage through the C store or pool API
			handle = CPool_GetIndex(Pools_GetVehiclePool(), pVehicle);
		}
		ScriptParams[0] = handle;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_SET_CAN_BURST_CAR_TYRES:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		script_assert(pVehicle);
		VEH(pVehicle)->bTyresDontBurst = !ScriptParams[1];
		return 0;
	}
	case COMMAND_SET_PLAYER_AUTO_AIM:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		PED(pPed)->bDoomAim = ScriptParams[1];
		return 0;
	}
	case COMMAND_FIRE_HUNTER_GUN:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CVehicle *pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		if ((*Timer_GetTimeInMilliseconds()) > VEH(pVehicle)->m_nGunFiringTime + 150) {
			// Place the gun in world space, one step ahead of the vehicle
			CMatrix *m = MAT(pVehicle);
			PhysicalVec *speed = &PHYS(pVehicle)->m_vecMoveSpeed;
			float step = *Timer_GetTimeStep();
			CVector local = EntityRotate(pVehicle, vecHunterGunPos);
			CVector worldGunPos = {
				local.x + m->px + step * speed->x,
				local.y + m->py + step * speed->y,
				local.z + m->pz + step * speed->z };
			Weapon_FireTempInstantHitWithShell(WEAPONTYPE_HELICANNON, 5000, (CEntity*)pVehicle, &worldGunPos, 0.f, 0.1f, 0.025f);
			DMAudio_PlayOneShot(PHYS(pVehicle)->m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.f);
			VEH(pVehicle)->m_nGunFiringTime = (*Timer_GetTimeInMilliseconds());
		}
		return 0;
	}
	case COMMAND_SET_PROPERTY_AS_OWNED:
		CollectParameters(pIp, 1);
		Stats_AddPropertyAsOwned(ScriptParams[0]);
		return 0;
	case COMMAND_ADD_BLOOD_RING_KILLS:
		CollectParameters(pIp, 1);
		Stats_AddNumBloodRingKills(ScriptParams[0]);
		return 0;
	case COMMAND_SET_LONGEST_TIME_IN_BLOOD_RING:
		CollectParameters(pIp, 1);
		Stats_LongestTimeInBloodRing(ScriptParams[0]);
		return 0;
	case COMMAND_REMOVE_EVERYTHING_FOR_HUGE_CUTSCENE:
	{
		CutsceneMgr_RemoveEverythingFromTheWorldForTheBiggestFuckoffCutsceneEver();
		return 0;
	}
	case COMMAND_IS_PLAYER_TOUCHING_VEHICLE:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[1]));
		CEntity* pTestedEntity = (CEntity*)pPed;
		if (PED(pPed)->bInVehicle && PED(pPed)->m_pMyVehicle)
			pTestedEntity = (CEntity*)PED(pPed)->m_pMyVehicle;
		UpdateCompareFlag(Physical_GetHasCollidedWith(ENT(pTestedEntity), PHYS(pTestedEntity), (CEntity*)pVehicle));
		return 0;
	}
	//case COMMAND_IS_CHAR_TOUCHING_VEHICLE:
	case COMMAND_CHECK_FOR_PED_MODEL_AROUND_PLAYER:
	{
		CollectParameters(pIp, 6);
		const CVector *pp = PlayerInfo_GetPosP(&World_Players[ScriptParams[0]]);
		CVector d1 = { pp->x - PARAMF(1), pp->y - PARAMF(2), pp->z - PARAMF(3) };
		CVector d2 = { pp->x + PARAMF(1), pp->y + PARAMF(2), pp->z + PARAMF(3) };
		// Access raw storage through the C store or pool API
		int i = CPool_GetSize(Pools_GetPedPool());
		bool result = false;
		while (i--) {
			// Access raw storage through the C store or pool API
			CPed* pPed = ((CPed*)CPool_GetSlot(Pools_GetPedPool(), i));
			if (!pPed)
				continue;
			if (ScriptParams[4] != ENT(pPed)->m_modelIndex && ScriptParams[5] != ENT(pPed)->m_modelIndex)
				continue;
			if (IsWithinArea3D(pPed, d1.x, d1.y, d1.z, d2.x, d2.y, d2.z))
				result = true;
		}
		UpdateCompareFlag(result);
		return 0;
	}
	case COMMAND_CLEAR_CHAR_FOLLOW_PATH:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		if (PED(pPed)->m_nPedState == PED_FOLLOW_PATH) {
			Ped_RestorePreviousState(pPed);
			Ped_ClearFollowPath(pPed);
		}
		return 0;
	}
	case COMMAND_SET_CHAR_CAN_BE_SHOT_IN_VEHICLE:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		PED(pPed)->bCanBeShotInVehicle = ScriptParams[1];
		return 0;
	}
	case COMMAND_ATTACH_CUTSCENE_OBJECT_TO_VEHICLE:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CutsceneMgr_AttachObjectToParent(((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0])), ((CEntity*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[1])));
		return 0;
	}
	case COMMAND_LOAD_MISSION_TEXT:
	{
		char key[8];
		ReadTextLabelFromScript(pIp, key);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		Text_LoadMissionText(&TheText, key);
		return 0;
	}
	case COMMAND_SET_TONIGHTS_EVENT:
	{
		CollectParameters(pIp, 1);
		// Publish the stadium event to the canonical C scrolling-sign state
		ScrollBar_TonightsEvent = ScriptParams[0];
		return 0;
	}
	case COMMAND_CLEAR_CHAR_LAST_DAMAGE_ENTITY:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		if (pPed)
			PED(pPed)->m_lastDamEntity = nil;
		else
			debug("CLEAR_CHAR_LAST_DAMAGE_ENTITY - Character doesn't exist\n");
		return 0;
	}
	//case COMMAND_CLEAR_CAR_LAST_DAMAGE_ENTITY:
	case COMMAND_FREEZE_OBJECT_POSITION:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
		script_assert(pObject);
		PHYS(pObject)->bIsFrozen = ScriptParams[1];
		PHYS(pObject)->bInfiniteMass = ScriptParams[1];
		return 0;
	}
	case COMMAND_SET_PLAYER_HAS_MET_DEBBIE_HARRY:
	{
		CollectParameters(pIp, 1);
		TheScripts_bPlayerHasMetDebbieHarry = ScriptParams[0];
		return 0;
	}
	case COMMAND_SET_RIOT_INTENSITY:
	{
		CollectParameters(pIp, 1);
		TheScripts_RiotIntensity = ScriptParams[0];
		return 0;
	}
	//case COMMAND_IS_CAR_IN_ANGLED_AREA_2D:
	//case COMMAND_IS_CAR_IN_ANGLED_AREA_3D:
	//case COMMAND_REMOVE_WEAPON_FROM_CHAR:
	case COMMAND_SET_UP_TAXI_SHORTCUT:
	{
		CollectParameters(pIp, 8);
		GameLogic_SetUpShortCut(PARAMV(0), PARAMF(3), PARAMV(4), PARAMF(7));
		return 0;
	}
	case COMMAND_CLEAR_TAXI_SHORTCUT:
		GameLogic_ClearShortCut();
		return 0;
	//case COMMAND_SET_CHAR_OBJ_GOTO_CAR_ON_FOOT:
	//case COMMAND_GET_CLOSEST_WATER_NODE:
	case COMMAND_ADD_PORN_LEAFLET_TO_RUBBISH:
		CollectParameters(pIp, 1);
		Stats_PamphletMissionPassed = ScriptParams[0];
		return 0;
	case COMMAND_CREATE_CLOTHES_PICKUP:
	{
		CollectParameters(pIp, 4);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y) + PICKUP_PLACEMENT_OFFSET;
		Pickups_GetActualPickupIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
		ScriptParams[0] = Pickups_GenerateNewOneEx(pos, MI_PICKUP_CLOTHES, PICKUP_ON_STREET, ScriptParams[3], 0, false, nil);
		StoreParameters(pIp, 1);
		return 0;
	}
	//case COMMAND_CHANGE_BLIP_THRESHOLD:
	case COMMAND_MAKE_PLAYER_FIRE_PROOF:
	{
		CollectParameters(pIp, 2);
		CPlayerInfo* pPlayerInfo = &World_Players[ScriptParams[0]];
		pPlayerInfo->m_bFireproof = ScriptParams[1];
		return 0;
	}
	case COMMAND_INCREASE_PLAYER_MAX_HEALTH:
	{
		CollectParameters(pIp, 2);
		CPlayerInfo* pPlayerInfo = &World_Players[ScriptParams[0]];
		pPlayerInfo->m_nMaxHealth += ScriptParams[1];
		PED(pPlayerInfo->m_pPed)->m_fHealth = pPlayerInfo->m_nMaxHealth;
		return 0;
	}
	case COMMAND_INCREASE_PLAYER_MAX_ARMOUR:
	{
		CollectParameters(pIp, 2);
		CPlayerInfo* pPlayerInfo = &World_Players[ScriptParams[0]];
		pPlayerInfo->m_nMaxArmour += ScriptParams[1];
		PED(pPlayerInfo->m_pPed)->m_fArmour = pPlayerInfo->m_nMaxArmour;
		return 0;
	}
	case COMMAND_CREATE_RANDOM_CHAR_AS_DRIVER:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		CPed* pPed = Population_AddPedInCar(pVehicle, true);
		CPedData *pd = PED(pPed);
		CVehicleData *vd = VEH(pVehicle);
		SetupRandomCharInCar(pPed, pVehicle);
		Ped_SetPedState((CEntity*)pPed, PED_DRIVING);
		// Link the driver and the car to each other
		pd->m_pMyVehicle = pVehicle;
		Entity_RegisterReference((CEntity*)pd->m_pMyVehicle, (CEntity**)&pd->m_pMyVehicle);
		vd->pDriver = pPed;
		Entity_RegisterReference((CEntity*)vd->pDriver, (CEntity**)&vd->pDriver);
		pd->bInVehicle = true;
		ENT(pVehicle)->m_status = STATUS_PHYSICS;
		if (vd->m_vehType == VEHICLE_TYPE_BOAT)
			vd->AutoPilot.m_nCarMission = MISSION_CRUISE;
		vd->bEngineOn = true;
		SetZoneLevelFromPosition(pVehicle);
		Population_nTotalMissionPeds++;
		// Access raw storage through the C store or pool API
		ScriptParams[0] = CPool_GetIndex(Pools_GetPedPool(), pPed);
		StoreParameters(pIp, 1);
		if (SCR->m_bIsMissionScript)
			TheScripts_MissionCleanUpAddEntityToList(ScriptParams[0], CLEANUP_CHAR);
		return 0;
	}
	case COMMAND_CREATE_RANDOM_CHAR_AS_PASSENGER:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		CPed* pPed = Population_AddPedInCar(pVehicle, false);
		CPedData *pd = PED(pPed);
		SetupRandomCharInCar(pPed, pVehicle);
		Population_nTotalMissionPeds++;
		SetZoneLevelFromPosition(pVehicle);
		if (ScriptParams[1] >= 0)
			Vehicle_AddPassengerSeat(pVehicle, pPed, ScriptParams[1]);
		else
			Vehicle_AddPassenger(pVehicle, pPed);

		// Link the passenger to the car
		pd->m_pMyVehicle = pVehicle;
		Entity_RegisterReference((CEntity*)pd->m_pMyVehicle, (CEntity**)&pd->m_pMyVehicle);
		pd->bInVehicle = true;
		Ped_SetPedState((CEntity*)pPed, PED_DRIVING);
		// Access raw storage through the C store or pool API
		ScriptParams[0] = CPool_GetIndex(Pools_GetPedPool(), pPed);
		StoreParameters(pIp, 1);
		if (SCR->m_bIsMissionScript)
			TheScripts_MissionCleanUpAddEntityToList(ScriptParams[0], CLEANUP_CHAR);
		return 0;
	}
	case COMMAND_SET_CHAR_IGNORE_THREATS_BEHIND_OBJECTS:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		PED(pPed)->bIgnoreThreatsBehindObjects = ScriptParams[1];
		return 0;
	}
	case COMMAND_ENSURE_PLAYER_HAS_DRIVE_BY_WEAPON:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		CPedData *pd = PED(pPed);
		if (pd->bInVehicle) {
			CWeaponData *smg = &pd->m_weapons[WEAPONSLOT_SUBMACHINEGUN];
			if (smg->m_eWeaponType) {
				if (smg->m_nAmmoTotal < ScriptParams[1])
					Ped_SetAmmo(pPed, smg->m_eWeaponType, ScriptParams[1]);
			}
			else {
				Ped_GiveWeapon(pPed, WEAPONTYPE_UZI, ScriptParams[1], true);
				if (pd->m_storedWeapon == WEAPONTYPE_UNIDENTIFIED)
					pd->m_storedWeapon = pd->m_weapons[pd->m_currentWeapon].m_eWeaponType;
				Ped_SetCurrentWeaponType(pPed, WEAPONTYPE_UZI);
			}
		}
		return 0;
	}
	case COMMAND_MAKE_HELI_COME_CRASHING_DOWN:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CVehicle* pHeli = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		script_assert(pHeli && IS_CAR(pHeli) && IS_REAL_HELI(pHeli));
		AUTO(pHeli)->bHeliDestroyed = true;
		return 0;
	}
	case COMMAND_ADD_EXPLOSION_NO_SOUND:
	{
		CollectParameters(pIp, 4);
		CVector pos = PARAMV(0);
		Explosion_AddNative(nil, nil, (eExplosionType)ScriptParams[3], &pos, COLLISION_POINT_REF(pos), 0, false, -1.0f);
		return 0;
	}
	case COMMAND_SET_OBJECT_AREA_VISIBLE:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
		script_assert(pObject);
		ENT(pObject)->m_area = ScriptParams[1];
		return 0;
	}
	//case COMMAND_WAS_VEHICLE_EVER_POLICE:
	case COMMAND_SET_CHAR_NEVER_TARGETTED:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		PED(pPed)->bNeverEverTargetThisPed = ScriptParams[1];
		return 0;
	}
	case COMMAND_LOAD_UNCOMPRESSED_ANIM:
	{
		char key[KEY_LENGTH_IN_SCRIPT];
		ReadTextLabelFromScript(pIp, key);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		CutsceneMgr_LoadAnimationUncompressed(key);
		return 0;
	}
	case COMMAND_WAS_CUTSCENE_SKIPPED:
	{
		UpdateCompareFlag(CutsceneMgr_ms_wasCutsceneSkipped);
		return 0;
	}
	case COMMAND_SET_CHAR_CROUCH_WHEN_THREATENED:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		PED(pPed)->bCrouchWhenScared = true;
		return 0;
	}
	case COMMAND_IS_CHAR_IN_ANY_POLICE_VEHICLE:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		CVehicle *pVehicle = PED(pPed)->m_pMyVehicle;
		UpdateCompareFlag(PED(pPed)->bInVehicle && pVehicle &&
			Vehicle_IsLawEnforcementVehicle(pVehicle) &&
			ENT(pVehicle)->m_modelIndex != MI_PREDATOR);
		return 0;
	}
	case COMMAND_DOES_CHAR_EXIST:
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		UpdateCompareFlag(((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0])) != 0);
		return 0;
	//case COMMAND_DOES_VEHICLE_EXIST:
	//case COMMAND_ADD_SHORT_RANGE_BLIP_FOR_CONTACT_POINT:
	case COMMAND_ADD_SHORT_RANGE_SPRITE_BLIP_FOR_CONTACT_POINT:
	{
		CollectParameters(pIp, 4);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		Radar_GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
		int id = Radar_SetShortRangeCoordBlip(BLIP_COORD, pos, 2, BLIP_DISPLAY_BOTH);
		Radar_SetBlipSprite(id, ScriptParams[3]);
		ScriptParams[0] = id;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_IS_CHAR_STUCK:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		UpdateCompareFlag(PED(pPed)->m_nWaitState == WAITSTATE_STUCK);
		return 0;
	}
	case COMMAND_SET_ALL_TAXIS_HAVE_NITRO:
	{
		CollectParameters(pIp, 1);
		*Vehicle_GetAllTaxisHaveNitroPtr() = ScriptParams[0] != 0;
		return 0;
	}
	case COMMAND_SET_CHAR_STOP_SHOOT_DONT_SEEK_ENTITY:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		if (ScriptParams[1]) {
			PED(pPed)->bKindaStayInSamePlace = true;
			PED(pPed)->bStopAndShoot = true;
		}
		else {
			PED(pPed)->bKindaStayInSamePlace = false;
			PED(pPed)->bStopAndShoot = false;
		}
		PED(pPed)->m_nLastPedState = PED_NONE;
		return 0;
	}
	case COMMAND_FREEZE_CAR_POSITION_AND_DONT_LOAD_COLLISION:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		script_assert(pVehicle);
		if (ScriptParams[1]) {
			PHYS(pVehicle)->bIsFrozen = true;
			PHYS(pVehicle)->bInfiniteMass = true;
			if (SCR->m_bIsMissionScript) {
				World_Remove((CEntity*)pVehicle);
				ENT(pVehicle)->bIsStaticWaitingForCollision = true;
				World_Add((CEntity*)pVehicle);
			}
		}
		else {
			PHYS(pVehicle)->bIsFrozen = false;
			PHYS(pVehicle)->bInfiniteMass = false;
		}
		return 0;
	}
	//case COMMAND_FREEZE_CHAR_POSITION_AND_DONT_LOAD_COLLISION:
	//case COMMAND_FREEZE_OBJECT_POSITION_AND_DONT_LOAD_COLLISION:
	//case COMMAND_SET_FADE_AND_JUMPCUT_AFTER_RC_EXPLOSION:
	default:
		script_assert(0);
	}
	return -1;
}
//- rouz edit (Claude)
