//+ rouz edit (Claude)
// Script commands 300 to 499, in C
#include "common.h"

#include "Script.h"
#include "ScriptArea.h"
#include "ScriptCommands.h"

#include "Camera.h"
#include "CarCtrl.h"
#include "CarGen.h"
#include "CivilianPed.h"
#include "CopPed.h"
#include "Cranes.h"
#include "DMAudio.h"
#include "EmergencyPed.h"
#include "Garages.h"
#include "General.h"
#include "Messages.h"
#include "Pad.h"
#include "PathFind.h"
#include "PedRoutes.h"
#include "Pools.h"
#include "Population.h"
#include "Radar.h"
#include "Restart.h"
#include "Shadows.h"
#include "User.h"
#include "Wanted.h"
#include "WaterLevel.h"
#include "Weather.h"
#include "World.h"
#include "Zones.h"
#include "Gangs.h"
#include "Text.h"
#include "Timer.h"
#include "OnscreenTimer.h"
#include "ModelIndices.h"
#include "WeaponInfo.h"
#include "AudioScriptObject.h"
#include "PlayerInfo.h"
#include "PlayerPed.h"
#include "Ped.h"
#include "Vehicle.h"
#include "Object.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "Physical.h"
#include "Placeable.h"
#include <string.h>

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define PLAYER(e) ((CPlayerPedData*)((CPedStruct*)ENTCHK(e, ENTCHK_PLAYER) + 1)) // rouz edit (Claude)

// The C view of the running script's fields
#define SCR ((CRunningScriptData*)self)
#define CollectParameters(ip, n) RunningScript_CollectParameters(self, ip, n)
#define StoreParameters(ip, n) RunningScript_StoreParameters(self, ip, n)
#define UpdateCompareFlag(f) RunningScript_UpdateCompareFlag(self, f)
#define CollectNextParameterWithoutIncreasingPC(ip) RunningScript_CollectNextParameterWithoutIncreasingPC(self, ip)

// Script parameters seen as floats or vectors
#define PARAMF(i) (*(float*)&ScriptParams[i])
#define PARAMV(i) (*(CVector*)&ScriptParams[i])

// The world position of an entity
static CVector
EntityPos(void *e)
{
	CMatrix *m = MAT(e);
	CVector r = { m->px, m->py, m->pz };
	return r;
}

// The heading of an entity's forward axis, as CVector::Heading
static float
FwdHeading(void *e)
{
	CMatrix *m = MAT(e);
	return Atan2(-m->fx, m->fy);
}

// Sets the heading of an entity, as CPlaceable::SetHeading
static void
SetEntityHeading(void *e, float angle)
{
	Placeable_SetHeading(Entity_GetPlaceable((CEntity*)e), angle);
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

int8
RunningScript_ProcessCommands300To399(CRunningScript *self, int32 command)
{
	uint32 *pIp = &SCR->m_nIp;
	switch (command) {
	//case COMMAND_SET_CHAR_INVINCIBLE:
	//case COMMAND_SET_PLAYER_INVINCIBLE:
	//case COMMAND_SET_CHAR_GRAPHIC_TYPE:
	//case COMMAND_SET_PLAYER_GRAPHIC_TYPE:
	/*
	case COMMAND_HAS_PLAYER_BEEN_ARRESTED:
		CollectParameters(pIp, 1);
		UpdateCompareFlag(CWorld::Players[ScriptParams[0]].m_WBState == WBSTATE_BUSTED);
		return 0;
	*/
	//case COMMAND_STOP_CHAR_DRIVING:
	//case COMMAND_KILL_CHAR:
	//case COMMAND_SET_FAVOURITE_CAR_MODEL_FOR_CHAR:
	//case COMMAND_SET_CHAR_OCCUPATION:
	/*
	case COMMAND_CHANGE_CAR_LOCK:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		VEH(pVehicle)->m_nDoorLock = (eCarLock)ScriptParams[1];
		return 0;
	}
	case COMMAND_SHAKE_CAM_WITH_POINT:
		CollectParameters(pIp, 4);
		TheCamera.CamShake(ScriptParams[0] / 1000.0f,
			PARAMF(1),
			PARAMF(2),
			PARAMF(3));
		return 0;
	*/
	case COMMAND_IS_CAR_MODEL:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		UpdateCompareFlag(ENT(pVehicle)->m_modelIndex == ScriptParams[1]);
		return 0;
	}
	//case COMMAND_IS_CAR_REMAP:
	//case COMMAND_HAS_CAR_JUST_SUNK:
	//case COMMAND_SET_CAR_NO_COLLIDE:
	/*
	case COMMAND_IS_CAR_DEAD_IN_AREA_2D:
	{
		CollectParameters(pIp, 6);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		float x1 = PARAMF(1);
		float y1 = PARAMF(2);
		float x2 = PARAMF(3);
		float y2 = PARAMF(4);
		UpdateCompareFlag(pVehicle->GetStatus() == STATUS_WRECKED &&
			pVehicle->IsWithinArea(x1, y1, x2, y2));
		if (ScriptParams[5])
			CTheScripts::HighlightImportantArea((uintptr)this + *pIp, x1, y1, x2, y2, MAP_Z_LOW_LIMIT);
		if (CTheScripts::DbgFlag)
			CTheScripts::DrawDebugSquare(x1, y1, x2, y2);
		return 0;
	}
	case COMMAND_IS_CAR_DEAD_IN_AREA_3D:
	{
		CollectParameters(pIp, 8);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		float x1 = PARAMF(1);
		float y1 = PARAMF(2);
		float z1 = PARAMF(3);
		float x2 = PARAMF(4);
		float y2 = PARAMF(5);
		float z2 = PARAMF(6);
		UpdateCompareFlag(pVehicle->GetStatus() == STATUS_WRECKED &&
			pVehicle->IsWithinArea(x1, y1, z1, x2, y2, z2));
		if (ScriptParams[7])
			CTheScripts::HighlightImportantArea((uintptr)this + *pIp, x1, y1, x2, y2, (z1 + z2) / 2);
		if (CTheScripts::DbgFlag)
			CTheScripts::DrawDebugCube(x1, y1, z1, x2, y2, z2);
		return 0;
	}
	*/
	//case COMMAND_IS_TRAILER_ATTACHED:
	//case COMMAND_IS_CAR_ON_TRAILER:
	//case COMMAND_HAS_CAR_GOT_WEAPON:
	//case COMMAND_PARK:
	//case COMMAND_HAS_PARK_FINISHED:
	//case COMMAND_KILL_ALL_PASSENGERS:
	//case COMMAND_SET_CAR_BULLETPROOF:
	//case COMMAND_SET_CAR_FLAMEPROOF:
	//case COMMAND_SET_CAR_ROCKETPROOF:
	//case COMMAND_IS_CARBOMB_ACTIVE:
	//case COMMAND_GIVE_CAR_ALARM:
	//case COMMAND_PUT_CAR_ON_TRAILER:
	/*
	case COMMAND_IS_CAR_CRUSHED:
		CollectParameters(pIp, 1);
		UpdateCompareFlag(CGarages::HasCarBeenCrushed(ScriptParams[0]));
		return 0;
	*/
	//case COMMAND_CREATE_GANG_CAR:
	case COMMAND_CREATE_CAR_GENERATOR:
	{
		CollectParameters(pIp, 12);
		CVector pos = PARAMV(0);
		if (pos.z > MAP_Z_LOW_LIMIT)
			pos.z += 0.015f;
		ScriptParams[0] = TheCarGenerators_CreateCarGenerator(
			pos.x, pos.y, pos.z, PARAMF(3),
			ScriptParams[4], ScriptParams[5], ScriptParams[6], ScriptParams[7],
			ScriptParams[8], ScriptParams[9], ScriptParams[10], ScriptParams[11]);
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_SWITCH_CAR_GENERATOR:
	{
		CollectParameters(pIp, 2);
		CCarGenerator* pCarGen = &TheCarGenerators_CarGeneratorArray[ScriptParams[0]];
		if (ScriptParams[1] == 0){
			CarGenerator_SwitchOff(pCarGen);
		}else if (ScriptParams[1] <= 100){
			CarGenerator_SwitchOn(pCarGen);
			pCarGen->m_nUsesRemaining = ScriptParams[1];
		}else{
			CarGenerator_SwitchOn(pCarGen);
		}
		return 0;
	}
	/*
	case COMMAND_ADD_PAGER_MESSAGE:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 3);
		Pager_AddMessage(&Pager_state,text, ScriptParams[0], ScriptParams[1], ScriptParams[2]);
		return 0;
	}
	*/
	case COMMAND_DISPLAY_ONSCREEN_TIMER:
	{
		script_assert(TheScripts_ScriptSpace[*pIp] == ARGUMENT_GLOBALVAR);
		(*pIp)++;
		uint16 offset = TheScripts_Read2BytesFromScript(pIp);
		CollectParameters(pIp, 1);
		OnscreenTimer_AddClock(&OnscreenTimer_state,offset, nil, ScriptParams[0] != 0);
		return 0;
	}
	case COMMAND_CLEAR_ONSCREEN_TIMER:
	{
		script_assert(TheScripts_ScriptSpace[*pIp] == ARGUMENT_GLOBALVAR);
		(*pIp)++;
		OnscreenTimer_ClearClock(&OnscreenTimer_state,(uint16)TheScripts_Read2BytesFromScript(pIp));
		return 0;
	}
	case COMMAND_DISPLAY_ONSCREEN_COUNTER:
	{
		script_assert(TheScripts_ScriptSpace[*pIp] == ARGUMENT_GLOBALVAR);
		(*pIp)++;
		int16 counter = TheScripts_Read2BytesFromScript(pIp);
		CollectParameters(pIp, 1);
		OnscreenTimer_AddCounter(&OnscreenTimer_state,counter, ScriptParams[0], nil, 0);
		return 0;
	}
	case COMMAND_CLEAR_ONSCREEN_COUNTER:
	{
		script_assert(TheScripts_ScriptSpace[*pIp] == ARGUMENT_GLOBALVAR);
		(*pIp)++;
		OnscreenTimer_ClearCounter(&OnscreenTimer_state,(uint16)TheScripts_Read2BytesFromScript(pIp));
		return 0;
	}
	case COMMAND_SET_ZONE_CAR_INFO:
	{
		char label[12];
		int16 gangDensities[NUM_GANGS] = { 0 };
		int i;

		ReadTextLabelFromScript(pIp, label);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		CollectParameters(pIp, 12);
		for (i = 0; i < NUM_GANGS; i++)
			gangDensities[i] = ScriptParams[i + 2];
		int zone = Zones_FindZoneByLabelAndReturnIndex(label, ZONE_INFO);
		for (int i = 0; i < NUM_GANGS; i++) {
			if (gangDensities[i] != 0 && Gangs_GetGangInfo(i)->m_nVehicleMI == -1)
				debug("SET_ZONE_CAR_INFO - Gang %d car ratio should be 0 in %s zone\n", i + 1, label);
		}
		if (zone < 0) {
			debug("Couldn't find zone - %s\n", label);
			return 0;
		}
		while (zone >= 0) {
			Zones_SetZoneCarInfo(zone, ScriptParams[0], ScriptParams[1], ScriptParams[11], gangDensities);
			zone = Zones_FindNextZoneByLabelAndReturnIndex(label, ZONE_INFO);
		}
		return 0;
	}
	//case COMMAND_IS_CHAR_IN_GANG_ZONE:
	case COMMAND_IS_CHAR_IN_ZONE:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		char label[12];
		ReadTextLabelFromScript(pIp, label);
		int zone = Zones_FindZoneByLabelAndReturnIndex(label, ZONE_DEFAULT);
		if (zone != -1)
			*pIp += KEY_LENGTH_IN_SCRIPT;
		CVector pos = PED(pPed)->bInVehicle ? EntityPos(PED(pPed)->m_pMyVehicle) : EntityPos(pPed);
		UpdateCompareFlag(Zones_PointLiesWithinZone(*(ZonesPosition*)&pos, Zones_GetNavigationZone(zone)));
		return 0;
	}
	//case COMMAND_SET_CAR_DENSITY:
	//case COMMAND_SET_PED_DENSITY:
	case COMMAND_POINT_CAMERA_AT_PLAYER:
	{
		CollectParameters(pIp, 3);
		// ScriptParams[0] is unused.
		Camera_TakeControl((CEntity*)nil, ScriptParams[1], ScriptParams[2], CAMCONTROL_SCRIPT);
		return 0;
	}
	case COMMAND_POINT_CAMERA_AT_CAR:
	{
		CollectParameters(pIp, 3);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				if (pVehicle)
			Camera_TakeControl((CEntity*)pVehicle, ScriptParams[1], ScriptParams[2], CAMCONTROL_SCRIPT);
		return 0;
	}
	case COMMAND_POINT_CAMERA_AT_CHAR:
	{
		CollectParameters(pIp, 3);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				if (pPed)
			Camera_TakeControl((CEntity*)pPed, ScriptParams[1], ScriptParams[2], CAMCONTROL_SCRIPT);
		return 0;
	}
	case COMMAND_RESTORE_CAMERA:
		Camera_Restore();
		return 0;
	/*
	case COMMAND_SHAKE_PAD:
		CPad::GetPad(ScriptParams[0])->StartShake(ScriptParams[1], ScriptParams[2]);
		return 0;
	*/
	case COMMAND_SET_ZONE_PED_INFO:
	{
		char label[12];
		ReadTextLabelFromScript(pIp, label);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		CollectParameters(pIp, 12);
		int16 zone = Zones_FindZoneByLabelAndReturnIndex(label, ZONE_INFO);
		if (zone < 0) {
			debug("Couldn't find zone - %s\n", label);
			return 0;
		}
		while (zone >= 0) {
			Zones_SetZonePedInfo(zone, ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3],
				ScriptParams[4], ScriptParams[5], ScriptParams[6], ScriptParams[7], ScriptParams[8], ScriptParams[9], ScriptParams[10], ScriptParams[11]);
			zone = Zones_FindNextZoneByLabelAndReturnIndex(label, ZONE_INFO);
		}
		return 0;
	}
	case COMMAND_SET_TIME_SCALE:
		CollectParameters(pIp, 1);
		Timer_SetTimeScale(PARAMF(0));
		return 0;
	/*
	case COMMAND_IS_CAR_IN_AIR:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle && pVehicle->IsCar());
		CAutomobile* pCar = (CAutomobile*)pVehicle;
		UpdateCompareFlag(pCar->GetAllWheelsOffGround());
		return 0;
	}
	*/
	case COMMAND_SET_FIXED_CAMERA_POSITION:
	{
		CollectParameters(pIp, 6);
		Camera_SetCamPositionForFixedMode(&PARAMV(0), &PARAMV(3));
		return 0;
	}
	case COMMAND_POINT_CAMERA_AT_POINT:
	{
		CollectParameters(pIp, 4);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		Camera_TakeControlNoEntity(&pos, ScriptParams[3], CAMCONTROL_SCRIPT);
		return 0;
	}
	case COMMAND_ADD_BLIP_FOR_CAR_OLD:
	{
		CollectParameters(pIp, 3);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		Radar_GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
		ScriptParams[0] = Radar_SetEntityBlip(BLIP_CAR, ScriptParams[0], ScriptParams[1], (eBlipDisplay)ScriptParams[2]);
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_ADD_BLIP_FOR_CHAR_OLD:
	{
		CollectParameters(pIp, 3);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		Radar_GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
		ScriptParams[0] = Radar_SetEntityBlip(BLIP_CHAR, ScriptParams[0], ScriptParams[1], (eBlipDisplay)ScriptParams[2]);
		StoreParameters(pIp, 1);
		return 0;
	}
	/*
	case COMMAND_ADD_BLIP_FOR_OBJECT_OLD:
	{
		CollectParameters(pIp, 3);
				// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(CPools::GetObjectPool(), ScriptParams[0]));
				script_assert(pObject);
		CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
		ScriptParams[0] = CRadar::SetEntityBlip(BLIP_OBJECT, ScriptParams[0], ScriptParams[1], (eBlipDisplay)ScriptParams[2]);
		StoreParameters(pIp, 1);
		return 0;
	}
	*/
	case COMMAND_REMOVE_BLIP:
		CollectParameters(pIp, 1);
		Radar_ClearBlip(ScriptParams[0]);
		return 0;
	case COMMAND_CHANGE_BLIP_COLOUR:
		CollectParameters(pIp, 2);
		Radar_ChangeBlipColour(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_DIM_BLIP:
		CollectParameters(pIp, 2);
		Radar_ChangeBlipBrightness(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_ADD_BLIP_FOR_COORD_OLD:
	{
		CollectParameters(pIp, 5);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		Radar_GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
		ScriptParams[0] = Radar_SetCoordBlip(BLIP_COORD, pos, ScriptParams[3], (eBlipDisplay)ScriptParams[4]);
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_CHANGE_BLIP_SCALE:
		CollectParameters(pIp, 2);
		Radar_ChangeBlipScale(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_SET_FADING_COLOUR:
		CollectParameters(pIp, 3);
		Camera_SetFadeColour(ScriptParams[0], ScriptParams[1], ScriptParams[2]);
		return 0;
	case COMMAND_DO_FADE:
		CollectParameters(pIp, 2);
		Camera_Fade(ScriptParams[0] / 1000.0f, ScriptParams[1]);
		return 0;
	case COMMAND_GET_FADING_STATUS:
		UpdateCompareFlag(Camera_GetFading());
		return 0;
	case COMMAND_ADD_HOSPITAL_RESTART:
	{
		CollectParameters(pIp, 4);
		CVector pos = PARAMV(0);
		float angle = PARAMF(3);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		Restart_AddHospitalRestartPoint(&pos, angle); // rouz edit (ChatGPT)
		return 0;
	}
	case COMMAND_ADD_POLICE_RESTART:
	{
		CollectParameters(pIp, 4);
		CVector pos = PARAMV(0);
		float angle = PARAMF(3);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		Restart_AddPoliceRestartPoint(&pos, angle); // rouz edit (ChatGPT)
		return 0;
	}
	case COMMAND_OVERRIDE_NEXT_RESTART:
	{
		CollectParameters(pIp, 4);
		CVector pos = PARAMV(0);
		float angle = PARAMF(3);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		Restart_OverrideNextRestart(&pos, angle); // rouz edit (ChatGPT)
		return 0;
	}
	/*
	case COMMAND_DRAW_SHADOW:
	{
		CollectParameters(pIp, 10);
		CVector pos = PARAMV(1);
		float angle = PARAMF(4);
		float length = PARAMF(5);
		float x, y;
		if (angle != 0.0f){
			y = Cos(angle) * length;
			x = Sin(angle) * length;
		}else{
			y = length;
			x = 0.0f;
		}
		float frontX = -x;
		float frontY = y;
		float sideX = y;
		float sideY = x;
		CShadows::StoreShadowToBeRendered(ScriptParams[0], &pos, frontX, frontY, sideX, sideY,
			ScriptParams[6], ScriptParams[7], ScriptParams[8], ScriptParams[9]);
		return 0;
	}
	*/
	case COMMAND_GET_PLAYER_HEADING:
	{
		CollectParameters(pIp, 1);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		float angle = PED(pPed)->bInVehicle ? FwdHeading(PED(pPed)->m_pMyVehicle) : FwdHeading(pPed);
		// Delegate the heading in degrees to the C implementation
		angle = ScriptArea_HeadingDegrees(angle);
		PARAMF(0) = angle;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_SET_PLAYER_HEADING:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		if (PED(pPed)->bInVehicle)
			return 0;
		PED(pPed)->m_fRotationDest = PED(pPed)->m_fRotationCur = DEGTORAD(PARAMF(1));
		SetEntityHeading(pPed, DEGTORAD(PARAMF(1)));
		return 0;
	}
	case COMMAND_GET_CHAR_HEADING:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		float angle = PED(pPed)->bInVehicle ? FwdHeading(PED(pPed)->m_pMyVehicle) : FwdHeading(pPed);
		// Delegate the heading in degrees to the C implementation
		angle = ScriptArea_HeadingDegrees(angle);
		PARAMF(0) = angle;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_SET_CHAR_HEADING:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		if (PED(pPed)->bInVehicle)
			return 0;
		PED(pPed)->m_fRotationDest = PED(pPed)->m_fRotationCur = DEGTORAD(PARAMF(1));
		SetEntityHeading(pPed, DEGTORAD(PARAMF(1)));
		return 0;
	}
	case COMMAND_GET_CAR_HEADING:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		float angle = FwdHeading(pVehicle);
		// Delegate the heading in degrees to the C implementation
		angle = ScriptArea_HeadingDegrees(angle);
		PARAMF(0) = angle;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_SET_CAR_HEADING:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		SetEntityHeading(pVehicle, DEGTORAD(PARAMF(1)));
		return 0;
	}
	case COMMAND_GET_OBJECT_HEADING:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
				script_assert(pObject);
		float angle = FwdHeading(pObject);
		// Delegate the heading in degrees to the C implementation
		angle = ScriptArea_HeadingDegrees(angle);
		PARAMF(0) = angle;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_SET_OBJECT_HEADING:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
				script_assert(pObject);
		World_Remove((CEntity*)pObject);
		SetEntityHeading(pObject, DEGTORAD(PARAMF(1)));
		Matrix_UpdateRW(MAT(pObject));
		Entity_UpdateRwFrame((CEntity*)pObject);
		World_Add((CEntity*)pObject);
		return 0;
	}
	/*
	case COMMAND_IS_PLAYER_TOUCHING_OBJECT:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
				// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(CPools::GetObjectPool(), ScriptParams[1]));
				script_assert(pObject);
		CPhysical* pEntityToTest = PED(pPed)->bInVehicle ? (CPhysical*)PED(pPed)->m_pMyVehicle : pPed;
		UpdateCompareFlag(pEntityToTest->GetHasCollidedWith(pObject));
		return 0;
	}
	case COMMAND_IS_CHAR_TOUCHING_OBJECT:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
				// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(CPools::GetObjectPool(), ScriptParams[1]));
				script_assert(pObject);
		CPhysical* pEntityToTest = PED(pPed)->bInVehicle ? (CPhysical*)PED(pPed)->m_pMyVehicle : pPed;
		UpdateCompareFlag(pEntityToTest->GetHasCollidedWith(pObject));
		return 0;
	}
	*/
	case COMMAND_SET_PLAYER_AMMO:
	{
		CollectParameters(pIp, 3);
		Ped_SetAmmo((CPed*)World_Players[0].m_pPed, ScriptParams[1], ScriptParams[2]);
		return 0;
	}
	/*
	case COMMAND_SET_CHAR_AMMO:
	{
		CollectParameters(pIp, 3);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[0]));
				pPed->SetAmmo((eWeaponType)ScriptParams[1], ScriptParams[2]);
		return 0;
	}
	*/
	//case COMMAND_SET_CAR_AMMO:
	//case COMMAND_LOAD_CAMERA_SPLINE:
	//case COMMAND_MOVE_CAMERA_ALONG_SPLINE:
	//case COMMAND_GET_CAMERA_POSITION_ALONG_SPLINE:
	case COMMAND_DECLARE_MISSION_FLAG:
		TheScripts_OnAMissionFlag = (uint16)(++*pIp, TheScripts_Read2BytesFromScript(pIp));
		return 0;
	case COMMAND_DECLARE_MISSION_FLAG_FOR_CONTACT:
		return 0;
	//case COMMAND_DECLARE_BASE_BRIEF_ID_FOR_CONTACT:
	case COMMAND_IS_PLAYER_HEALTH_GREATER:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		UpdateCompareFlag(PED(pPed)->m_fHealth > ScriptParams[1]);
		return 0;
	}
	case COMMAND_IS_CHAR_HEALTH_GREATER:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		UpdateCompareFlag(PED(pPed)->m_fHealth > ScriptParams[1]);
		return 0;
	}
	case COMMAND_IS_CAR_HEALTH_GREATER:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		UpdateCompareFlag(VEH(pVehicle)->m_fHealth > ScriptParams[1]);
		return 0;
	}
	case COMMAND_ADD_BLIP_FOR_CAR:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		Radar_GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
		int handle = Radar_SetEntityBlip(BLIP_CAR, ScriptParams[0], 0, BLIP_DISPLAY_BOTH);
		Radar_ChangeBlipScale(handle, 3);
		ScriptParams[0] = handle;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_ADD_BLIP_FOR_CHAR:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		Radar_GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
		int handle = Radar_SetEntityBlip(BLIP_CHAR, ScriptParams[0], 1, BLIP_DISPLAY_BOTH);
		Radar_ChangeBlipScale(handle, 3);
		ScriptParams[0] = handle;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_ADD_BLIP_FOR_OBJECT:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
				script_assert(pObject);
		Radar_GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
		int handle = Radar_SetEntityBlip(BLIP_OBJECT, ScriptParams[0], 6, BLIP_DISPLAY_BOTH);
		Radar_ChangeBlipScale(handle, 3);
		ScriptParams[0] = handle;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_ADD_BLIP_FOR_CONTACT_POINT:
	{
		CollectParameters(pIp, 3);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		Radar_GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
		int handle = Radar_SetCoordBlip(BLIP_CONTACT_POINT, pos, 2, BLIP_DISPLAY_BOTH);
		Radar_ChangeBlipScale(handle, 3);
		ScriptParams[0] = handle;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_ADD_BLIP_FOR_COORD:
	{
		CollectParameters(pIp, 3);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		Radar_GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
		int handle = Radar_SetCoordBlip(BLIP_COORD, pos, 5, BLIP_DISPLAY_BOTH);
		Radar_ChangeBlipScale(handle, 3);
		ScriptParams[0] = handle;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_CHANGE_BLIP_DISPLAY:
		CollectParameters(pIp, 2);
		Radar_ChangeBlipDisplay(ScriptParams[0], (eBlipDisplay)ScriptParams[1]);
		return 0;
	case COMMAND_ADD_ONE_OFF_SOUND:
	{
		CollectParameters(pIp, 4);
		switch (ScriptParams[3]) {
		case SCRIPT_SOUND_PART_MISSION_COMPLETE:
			DMAudio_PlayFrontEndSound(SOUND_PART_MISSION_COMPLETE, 0);
			return 0;
		case SCRIPT_SOUND_RACE_START_3:
			DMAudio_PlayFrontEndSound(SOUND_RACE_START_3, 0);
			return 0;
		case SCRIPT_SOUND_RACE_START_2:
			DMAudio_PlayFrontEndSound(SOUND_RACE_START_2, 0);
			return 0;
		case SCRIPT_SOUND_RACE_START_1:
			DMAudio_PlayFrontEndSound(SOUND_RACE_START_1, 0);
			return 0;
		case SCRIPT_SOUND_RACE_START_GO:
			DMAudio_PlayFrontEndSound(SOUND_RACE_START_GO, 0);
			return 0;
		case SCRIPT_SOUND_AMMUNATION_BUY_WEAPON:
			DMAudio_PlayFrontEndSound(SOUND_PICKUP_WEAPON_BOUGHT, 0);
			return 0;
		case SCRIPT_SOUND_AMMUNATION_BUY_WEAPON_DENIED:
			DMAudio_PlayFrontEndSound(SOUND_GARAGE_NO_MONEY, 0);
			return 0;
		case SCRIPT_SOUND_IMRAN_ARM_BOMB:
			DMAudio_PlayFrontEndSound(SOUND_AMMUNATION_IMRAN_ARM_BOMB, 0);
			return 0;
		default:
			break;
		}
		if (!DMAudio_IsAudioInitialised())
			return 0;
		// Allocate a pooled audio script object without invoking C++ new.
				// Access raw storage through the C store or pool API
		cAudioScriptObject* obj = ((cAudioScriptObject*)CPool_New(Pools_GetAudioScriptObjectPool()));
				assert(obj);
		AudioScriptObject_Reset(obj);
		// Copy the position components into the C audio script record
		const CVector scriptPosition = PARAMV(0);
		obj->Posn.x = scriptPosition.x;
		obj->Posn.y = scriptPosition.y;
		obj->Posn.z = scriptPosition.z;
		obj->AudioId = ScriptParams[3];
		obj->AudioEntity = AEHANDLE_NONE;
		DMAudio_CreateOneShotScriptObject(obj);
		return 0;
	}
	case COMMAND_ADD_CONTINUOUS_SOUND:
	{
		CollectParameters(pIp, 4);
		if (DMAudio_IsAudioInitialised()) {
			// Allocate a pooled audio script object without invoking C++ new.
						// Access raw storage through the C store or pool API
			cAudioScriptObject* obj = ((cAudioScriptObject*)CPool_New(Pools_GetAudioScriptObjectPool()));
						assert(obj);
			AudioScriptObject_Reset(obj);
			// Copy the position components into the C audio script record
			const CVector scriptPosition = PARAMV(0);
			obj->Posn.x = scriptPosition.x;
			obj->Posn.y = scriptPosition.y;
			obj->Posn.z = scriptPosition.z;
			obj->AudioId = ScriptParams[3];
			obj->AudioEntity = DMAudio_CreateLoopingScriptObject(obj);
						// Access raw storage through the C store or pool API
			ScriptParams[0] = CPool_GetIndex(Pools_GetAudioScriptObjectPool(), obj);
					}
		else
			ScriptParams[0] = -1;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_REMOVE_SOUND:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		cAudioScriptObject* obj = ((cAudioScriptObject*)CPool_GetAt(Pools_GetAudioScriptObjectPool(), ScriptParams[0]));
				if (!obj){
			debug("REMOVE_SOUND - Sound doesn't exist\n");
			return 0;
		}
		DMAudio_DestroyLoopingScriptObject(obj->AudioEntity);
		// Reset and release the pooled audio script object
		AudioScriptObject_Reset(obj);
				// Access raw storage through the C store or pool API
		CPool_Delete(Pools_GetAudioScriptObjectPool(), obj);
				return 0;
	}
	case COMMAND_IS_CAR_STUCK_ON_ROOF:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		UpdateCompareFlag(TheScripts_UpsideDownCarsHasCarBeenUpsideDownForAWhile(ScriptParams[0]));
		return 0;
	}
	default:
		script_assert(0);
	}
	return -1;
}

int8
RunningScript_ProcessCommands400To499(CRunningScript *self, int32 command)
{
	uint32 *pIp = &SCR->m_nIp;
	switch (command) {
	case COMMAND_ADD_UPSIDEDOWN_CAR_CHECK:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		TheScripts_UpsideDownCarsAddCarToCheck(ScriptParams[0]);
		return 0;
	}
	case COMMAND_REMOVE_UPSIDEDOWN_CAR_CHECK:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		(void)pVehicle; // rouz edit (Claude): looked up but unchecked, as in the original
				TheScripts_UpsideDownCarsRemoveCarFromCheck(ScriptParams[0]);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_WAIT_ON_FOOT:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjective(pPed, OBJECTIVE_WAIT_ON_FOOT);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_FLEE_ON_FOOT_TILL_SAFE:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjective(pPed, OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_GUARD_SPOT:
	{
		CollectParameters(pIp, 4);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		CVector pos = PARAMV(1);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjectiveToPos(pPed, OBJECTIVE_GUARD_SPOT, &pos);
		return 0;
	}
	/*
	case COMMAND_SET_CHAR_OBJ_GUARD_AREA:
	{
		CollectParameters(pIp, 5);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		float infX = PARAMF(1);
		float infY = PARAMF(2);
		float supX = PARAMF(3);
		float supY = PARAMF(4);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infX, &supX);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infY, &supY);
		CVector pos;
		pos.x = (infX + supX) / 2;
		pos.y = (infY + supY) / 2;
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
		// Delegate the radius of the area to the C implementation
		float radius = ScriptArea_Radius(pos.x, pos.y, infX, infY);
		PED(pPed)->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_GUARD_SPOT, pos, radius);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_WAIT_IN_CAR:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjective(pPed, OBJECTIVE_WAIT_IN_CAR);
		return 0;
	}
	*/
	case COMMAND_IS_PLAYER_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_PLAYER_IN_AREA_IN_CAR_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_IN_CAR_2D:
	case COMMAND_IS_PLAYER_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_IN_AREA_IN_CAR_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_IN_CAR_3D:
		RunningScript_PlayerInAreaCheckCommand(self, command, pIp);
		return 0;
	case COMMAND_IS_CHAR_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_CHAR_IN_AREA_IN_CAR_2D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_2D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_IN_CAR_2D:
	case COMMAND_IS_CHAR_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_CHAR_IN_AREA_IN_CAR_3D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_3D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_IN_CAR_3D:
		RunningScript_CharInAreaCheckCommand(self, command, pIp);
		return 0;
	case COMMAND_IS_CAR_STOPPED_IN_AREA_2D:
	case COMMAND_IS_CAR_STOPPED_IN_AREA_3D:
		RunningScript_CarInAreaCheckCommand(self, command, pIp);
		return 0;
	case COMMAND_LOCATE_CAR_2D:
	case COMMAND_LOCATE_STOPPED_CAR_2D:
	case COMMAND_LOCATE_CAR_3D:
	case COMMAND_LOCATE_STOPPED_CAR_3D:
		RunningScript_LocateCarCommand(self, command, pIp);
		return 0;
	case COMMAND_GIVE_WEAPON_TO_PLAYER:
	{
		CollectParameters(pIp, 3);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		PLAYER(pPed)->m_nSelectedWepSlot = Ped_GiveWeapon(pPed, ScriptParams[1], ScriptParams[2], true);
		return 0;
	}
	case COMMAND_GIVE_WEAPON_TO_CHAR:
	{
		CollectParameters(pIp, 3);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		Ped_SetCurrentWeaponSlot(pPed, Ped_GiveWeapon(pPed, ScriptParams[1], ScriptParams[2], true));
		if (PED(pPed)->bInVehicle && PED(pPed)->m_pMyVehicle)
			Ped_RemoveWeaponModel(pPed, WeaponInfo_GetWeaponInfo(PED(pPed)->m_weapons[PED(pPed)->m_currentWeapon].m_eWeaponType)->m_nModelId);
		return 0;
	}
	//case COMMAND_GIVE_WEAPON_TO_CAR:
	case COMMAND_SET_PLAYER_CONTROL:
	{
		CollectParameters(pIp, 2);
		CPlayerInfo* pPlayer = &World_Players[ScriptParams[0]];
		if (ScriptParams[1]){
			PlayerInfo_MakePlayerSafe(pPlayer, false);
			if (strcmp(SCR->m_abScriptName, "serg1") == 0) // Four Iron
				Ped_ClearFollowPath((CPed*)pPlayer->m_pPed);
		}else{
			PlayerInfo_MakePlayerSafe(pPlayer, true);
		}
		return 0;
	}
	case COMMAND_FORCE_WEATHER:
		CollectParameters(pIp, 1);
		Weather_ForceWeather(ScriptParams[0]);
		return 0;
	case COMMAND_FORCE_WEATHER_NOW:
		CollectParameters(pIp, 1);
		Weather_ForceWeatherNow(ScriptParams[0]);
		return 0;
	case COMMAND_RELEASE_WEATHER:
		Weather_ReleaseWeather();
		return 0;
	case COMMAND_SET_CURRENT_PLAYER_WEAPON:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		for (int i = 0; i < TOTAL_WEAPON_SLOTS; i++){
			if (PED(pPed)->m_weapons[i].m_eWeaponType == ScriptParams[1])
				PLAYER(pPed)->m_nSelectedWepSlot = i;
		}
		return 0;
	}
	case COMMAND_SET_CURRENT_CHAR_WEAPON:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				for (int i = 0; i < TOTAL_WEAPON_SLOTS; i++) {
			if (PED(pPed)->m_weapons[i].m_eWeaponType == ScriptParams[1])
				Ped_SetCurrentWeaponSlot(pPed, i);
		}
		return 0;
	}
	//case COMMAND_SET_CURRENT_CAR_WEAPON:
	case COMMAND_GET_OBJECT_COORDINATES:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
				script_assert(pObject);
		PARAMV(0) = EntityPos(pObject);
		StoreParameters(pIp, 3);
		return 0;
	}
	case COMMAND_SET_OBJECT_COORDINATES:
	{
		CollectParameters(pIp, 4);
				// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
				script_assert(pObject);
		CVector pos = PARAMV(1);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		Entity_Teleport((CEntity*)pObject, &pos);
		TheScripts_ClearSpaceForMissionEntityP(&pos, (CEntity*)pObject);
		return 0;
	}
	case COMMAND_GET_GAME_TIMER:
		ScriptParams[0] = (*Timer_GetTimeInMilliseconds());
		StoreParameters(pIp, 1);
		return 0;
	case COMMAND_TURN_CHAR_TO_FACE_COORD:
	{
		CollectParameters(pIp, 4);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		CVehicle* pVehicle;
		CVector pos;
		if (PED(pPed)->bInVehicle)
			pVehicle = PED(pPed)->m_pMyVehicle;
		else
			pVehicle = nil;
		if (pVehicle)
			pos = EntityPos(pVehicle);
		else
			pos = EntityPos(pPed);
		float heading = General_GetATanOfXY(pos.x - PARAMF(1), pos.y - PARAMF(2));
		heading += HALFPI;
		if (heading > TWOPI)
			heading -= TWOPI;
		if (!pVehicle){
			PED(pPed)->m_fRotationCur = heading;
			PED(pPed)->m_fRotationDest = heading;
			SetEntityHeading(pPed, heading);
		}
		return 0;
	}
	case COMMAND_TURN_PLAYER_TO_FACE_COORD:
	{
		CollectParameters(pIp, 4);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		CVehicle* pVehicle;
		CVector pos;
		if (PED(pPed)->bInVehicle)
			pVehicle = PED(pPed)->m_pMyVehicle;
		else
			pVehicle = nil;
		if (pVehicle)
			pos = EntityPos(pVehicle);
		else
			pos = EntityPos(pPed);
		float heading = General_GetATanOfXY(pos.x - PARAMF(1), pos.y - PARAMF(2));
		heading += HALFPI;
		if (heading > TWOPI)
			heading -= TWOPI;
		if (!pVehicle) {
			PED(pPed)->m_fRotationCur = heading;
			PED(pPed)->m_fRotationDest = heading;
			SetEntityHeading(pPed, heading);
		}
		return 0;
	}
	case COMMAND_STORE_WANTED_LEVEL:
	{
		CollectParameters(pIp, 1);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		ScriptParams[0] = Wanted_GetWantedLevel(PLAYER(pPed)->m_pWanted);
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_IS_CAR_STOPPED:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		UpdateCompareFlag(TheScripts_IsVehicleStopped(pVehicle));
		return 0;
	}
	case COMMAND_MARK_CHAR_AS_NO_LONGER_NEEDED:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				TheScripts_CleanUpThisPed(pPed);
		if (SCR->m_bIsMissionScript)
			TheScripts_MissionCleanUpRemoveEntityFromList(ScriptParams[0], CLEANUP_CHAR);
		return 0;
	}
	case COMMAND_MARK_CAR_AS_NO_LONGER_NEEDED:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				TheScripts_CleanUpThisVehicle(pVehicle);
		if (SCR->m_bIsMissionScript)
			TheScripts_MissionCleanUpRemoveEntityFromList(ScriptParams[0], CLEANUP_CAR);
		return 0;
	}
	case COMMAND_MARK_OBJECT_AS_NO_LONGER_NEEDED:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
				TheScripts_CleanUpThisObject(pObject);
		if (SCR->m_bIsMissionScript)
			TheScripts_MissionCleanUpRemoveEntityFromList(ScriptParams[0], CLEANUP_OBJECT);
		return 0;
	}
	case COMMAND_DONT_REMOVE_CHAR:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		TheScripts_MissionCleanUpRemoveEntityFromList(ScriptParams[0], CLEANUP_CHAR);
		return 0;
	}
	case COMMAND_DONT_REMOVE_CAR:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		TheScripts_MissionCleanUpRemoveEntityFromList(ScriptParams[0], CLEANUP_CAR);
		return 0;
	}
	case COMMAND_DONT_REMOVE_OBJECT:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
				script_assert(pObject);
		TheScripts_MissionCleanUpRemoveEntityFromList(ScriptParams[0], CLEANUP_OBJECT);
		return 0;
	}
	case COMMAND_CREATE_CHAR_AS_PASSENGER:
	{
		CollectParameters(pIp, 4);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		switch (ScriptParams[2]) {
		case MI_COP:
			if (ScriptParams[1] == PEDTYPE_COP)
				ScriptParams[2] = COP_STREET;
			break;
		case MI_SWAT:
			if (ScriptParams[1] == PEDTYPE_COP)
				ScriptParams[2] = COP_SWAT;
			break;
		case MI_FBI:
			if (ScriptParams[1] == PEDTYPE_COP)
				ScriptParams[2] = COP_FBI;
			break;
		case MI_ARMY:
			if (ScriptParams[1] == PEDTYPE_COP)
				ScriptParams[2] = COP_ARMY;
			break;
		case MI_MEDIC:
			if (ScriptParams[1] == PEDTYPE_EMERGENCY)
				ScriptParams[2] = PEDTYPE_EMERGENCY;
			break;
		case MI_FIREMAN:
			if (ScriptParams[1] == PEDTYPE_FIREMAN)
				ScriptParams[2] = PEDTYPE_FIREMAN;
			break;
		default:
			break;
		}
		CPed* pPed;
		if (ScriptParams[1] == PEDTYPE_COP) {
			// Allocate the scripted passenger cop without invoking C++ new.
						// Access raw storage through the C store or pool API
			pPed = ((CPed*)CPool_New(Pools_GetPedPool()));
						assert(pPed);
			CopPed_ConstructInSlot(pPed, ScriptParams[2], 0);
		} else if (ScriptParams[1] == PEDTYPE_EMERGENCY || ScriptParams[1] == PEDTYPE_FIREMAN) {
			// Allocate the scripted passenger emergency ped without invoking C++ new.
						// Access raw storage through the C store or pool API
			pPed = ((CPed*)CPool_New(Pools_GetPedPool()));
						assert(pPed);
			EmergencyPed_ConstructInSlot(pPed, ScriptParams[2]);
		} else {
			// Allocate the scripted passenger civilian ped without invoking C++ new.
						// Access raw storage through the C store or pool API
			pPed = ((CPed*)CPool_New(Pools_GetPedPool()));
						assert(pPed);
			CivilianPed_ConstructInSlot(pPed, ScriptParams[1], ScriptParams[2]);
		}
		PED(pPed)->CharCreatedBy = MISSION_CHAR;
		PED(pPed)->bRespondsToThreats = false;
		PED(pPed)->bAllowMedicsToReviveMe = false;
		PED(pPed)->bIsPlayerFriend = false;
		if (VEH(pVehicle)->bIsBus)
			PED(pPed)->bRenderPedInCar = false;
		// Place the new ped on its car
		CVector carPos = EntityPos(pVehicle);
		MAT(pPed)->px = carPos.x;
		MAT(pPed)->py = carPos.y;
		MAT(pPed)->pz = carPos.z;
		Placeable_SetOrientation(Entity_GetPlaceable((CEntity*)pPed), 0.0f, 0.0f, 0.0f);
		Population_nTotalMissionPeds++; // rouz edit (ChatGPT)
		World_Add((CEntity*)pPed);
		if (ScriptParams[3] >= 0)
			Vehicle_AddPassengerSeat(pVehicle, pPed, ScriptParams[3]);
		else
			Vehicle_AddPassenger(pVehicle, pPed);
		PED(pPed)->m_pMyVehicle = pVehicle;
		Entity_RegisterReference((CEntity*)PED(pPed)->m_pMyVehicle, (CEntity**)&PED(pPed)->m_pMyVehicle);
		PED(pPed)->bInVehicle = true;
		Ped_SetPedState((CEntity*)pPed, PED_DRIVING);
		ENT(pPed)->bUsesCollision = false;
		Ped_AddInCarAnims(pPed, pVehicle, false);
		{
			// Store the zone level of the ped's position
			CVector pedPos = EntityPos(pPed);
			PHYS(pPed)->m_nZoneLevel = Zones_GetLevelFromPosition(*(ZonesPosition*)&pedPos);
		}
				// Access raw storage through the C store or pool API
		ScriptParams[0] = CPool_GetIndex(Pools_GetPedPool(), pPed);
				StoreParameters(pIp, 1);
		if (SCR->m_bIsMissionScript)
			TheScripts_MissionCleanUpAddEntityToList(ScriptParams[0], CLEANUP_CHAR);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_KILL_CHAR_ON_FOOT:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
				// Access raw storage through the C store or pool API
		CPed* pTarget = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[1]));
				PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjectiveEntity(pPed, OBJECTIVE_KILL_CHAR_ON_FOOT, pTarget);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_KILL_PLAYER_ON_FOOT:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		CPed* pTarget = (CPed*)World_Players[ScriptParams[1]].m_pPed;
		PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjectiveEntity(pPed, OBJECTIVE_KILL_CHAR_ON_FOOT, pTarget);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_KILL_CHAR_ANY_MEANS:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
				// Access raw storage through the C store or pool API
		CPed* pTarget = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[1]));
				PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjectiveEntity(pPed, OBJECTIVE_KILL_CHAR_ANY_MEANS, pTarget);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_KILL_PLAYER_ANY_MEANS:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		CPed* pTarget = (CPed*)World_Players[ScriptParams[1]].m_pPed;
		PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjectiveEntity(pPed, OBJECTIVE_KILL_CHAR_ANY_MEANS, pTarget);
		return 0;
	}
	/*
	case COMMAND_SET_CHAR_OBJ_FLEE_CHAR_ON_FOOT_TILL_SAFE:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
				// Access raw storage through the C store or pool API
		CPed* pTarget = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[1]));
				PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjectiveEntity(pPed, OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, pTarget);
		return 0;
	}
	*/
	case COMMAND_SET_CHAR_OBJ_FLEE_PLAYER_ON_FOOT_TILL_SAFE:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		CPed* pTarget = (CPed*)World_Players[ScriptParams[1]].m_pPed;
		PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjectiveEntity(pPed, OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, pTarget);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_FLEE_CHAR_ON_FOOT_ALWAYS:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
				// Access raw storage through the C store or pool API
		CPed* pTarget = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[1]));
				PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjectiveEntity(pPed, OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS, pTarget);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_FLEE_PLAYER_ON_FOOT_ALWAYS:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		CPed* pTarget = (CPed*)World_Players[ScriptParams[1]].m_pPed;
		PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjectiveEntity(pPed, OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS, pTarget);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_GOTO_CHAR_ON_FOOT:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
				// Access raw storage through the C store or pool API
		CPed* pTarget = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[1]));
				PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjectiveEntity(pPed, OBJECTIVE_GOTO_CHAR_ON_FOOT, pTarget);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_GOTO_PLAYER_ON_FOOT:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		CPed* pTarget = (CPed*)World_Players[ScriptParams[1]].m_pPed;
		PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjectiveEntity(pPed, OBJECTIVE_GOTO_CHAR_ON_FOOT, pTarget);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_LEAVE_CAR:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[1]));
				PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjectiveEntity(pPed, OBJECTIVE_LEAVE_CAR, pVehicle);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_ENTER_CAR_AS_PASSENGER:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[1]));
				PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjectiveEntity(pPed, OBJECTIVE_ENTER_CAR_AS_PASSENGER, pVehicle);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_ENTER_CAR_AS_DRIVER:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[1]));
				PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjectiveEntity(pPed, OBJECTIVE_ENTER_CAR_AS_DRIVER, pVehicle);
		return 0;
	}
	//case COMMAND_SET_CHAR_OBJ_FOLLOW_CAR_IN_CAR:
	//case COMMAND_SET_CHAR_OBJ_FIRE_AT_OBJECT_FROM_VEHICLE:
	case COMMAND_SET_CHAR_OBJ_DESTROY_OBJECT:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
				// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[1]));
				PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjectiveEntity(pPed, OBJECTIVE_DESTROY_OBJECT, pObject);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_DESTROY_CAR:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[1]));
				PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjectiveEntity(pPed, OBJECTIVE_DESTROY_CAR, pVehicle);
		return 0;
	}
	/*
	case COMMAND_SET_CHAR_OBJ_GOTO_AREA_ON_FOOT:
	{
		CollectParameters(pIp, 5);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		float infX = PARAMF(1);
		float infY = PARAMF(2);
		float supX = PARAMF(3);
		float supY = PARAMF(4);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infX, &supX);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infY, &supY);
		CVector pos;
		pos.x = (infX + supX) / 2;
		pos.y = (infY + supY) / 2;
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
		// Delegate the radius of the area to the C implementation
		float radius = ScriptArea_Radius(pos.x, pos.y, infX, infY);
		PED(pPed)->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, pos, radius);
		return 0;
	}
	*/
	//case COMMAND_SET_CHAR_OBJ_GOTO_AREA_IN_CAR:
	//case COMMAND_SET_CHAR_OBJ_FOLLOW_CAR_ON_FOOT_WITH_OFFSET:
	//case COMMAND_SET_CHAR_OBJ_GUARD_ATTACK:
	case COMMAND_SET_CHAR_AS_LEADER:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
				// Access raw storage through the C store or pool API
		CPed* pTarget = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[1]));
				Ped_SetObjectiveEntity(pPed, OBJECTIVE_SET_LEADER, pTarget);
		return 0;
	}
	case COMMAND_SET_PLAYER_AS_LEADER:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		CPed* pTarget = (CPed*)World_Players[ScriptParams[1]].m_pPed;
		Ped_SetObjectiveEntity(pPed, OBJECTIVE_SET_LEADER, pTarget);
		return 0;
	}
	case COMMAND_LEAVE_GROUP:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		Ped_ClearLeader(pPed);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_FOLLOW_ROUTE:
	{
		CollectParameters(pIp, 3);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjectiveRoute(pPed, OBJECTIVE_FOLLOW_ROUTE, ScriptParams[1], ScriptParams[2]);
		return 0;
	}
	case COMMAND_ADD_ROUTE_POINT:
	{
		CollectParameters(pIp, 4);
		// Copy the collected script position into the C route value
		const CVector routePosition = PARAMV(1);
		const PedRouteVector routePoint = { routePosition.x, routePosition.y, routePosition.z };
		PedRoutes_AddRoutePoint(ScriptParams[0], routePoint);
		return 0;
	}
	case COMMAND_PRINT_WITH_NUMBER_BIG:
	{
		wchar* text = GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 3);
		Messages_AddBigMessageWithNumber(text, ScriptParams[1], ScriptParams[2] - 1, ScriptParams[0], -1, -1, -1, -1, -1);
		return 0;
	}
	case COMMAND_PRINT_WITH_NUMBER:
	{
		wchar* text = GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 3);
		Messages_AddMessageWithNumber(text, ScriptParams[1], ScriptParams[2], ScriptParams[0], -1, -1, -1, -1, -1);
		return 0;
	}
	case COMMAND_PRINT_WITH_NUMBER_NOW:
	{
		wchar* text = GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 3);
		Messages_AddMessageJumpQWithNumber(text, ScriptParams[1], ScriptParams[2], ScriptParams[0], -1, -1, -1, -1, -1);
		return 0;
	}
	//case COMMAND_PRINT_WITH_NUMBER_SOON:
	case COMMAND_SWITCH_ROADS_ON:
	{
		CollectParameters(pIp, 6);
		float infX = PARAMF(0);
		float infY = PARAMF(1);
		float infZ = PARAMF(2);
		float supX = PARAMF(3);
		float supY = PARAMF(4);
		float supZ = PARAMF(5);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infX, &supX);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infY, &supY);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infZ, &supZ);
		PathFind_SwitchRoadsOffInArea(infX, supX, infY, supY, infZ, supZ, false);
		return 0;
	}
	case COMMAND_SWITCH_ROADS_OFF:
	{
		CollectParameters(pIp, 6);
		float infX = PARAMF(0);
		float infY = PARAMF(1);
		float infZ = PARAMF(2);
		float supX = PARAMF(3);
		float supY = PARAMF(4);
		float supZ = PARAMF(5);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infX, &supX);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infY, &supY);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infZ, &supZ);
		PathFind_SwitchRoadsOffInArea(infX, supX, infY, supY, infZ, supZ, true);
		return 0;
	}
	case COMMAND_GET_NUMBER_OF_PASSENGERS:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		ScriptParams[0] = VEH(pVehicle)->m_nNumPassengers;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_GET_MAXIMUM_NUMBER_OF_PASSENGERS:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		ScriptParams[0] = VEH(pVehicle)->m_nNumMaxPassengers;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_SET_CAR_DENSITY_MULTIPLIER:
	{
		CollectParameters(pIp, 1);
		CarCtrl_CarDensityMultiplier = PARAMF(0);
		return 0;
	}
	case COMMAND_SET_CAR_HEAVY:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		if (ScriptParams[1] != 0) {
			PHYS(pVehicle)->bIsHeavy = true;
			PHYS(pVehicle)->m_fMass = 3.0f * VEH(pVehicle)->pHandling->fMass;
			PHYS(pVehicle)->m_fTurnMass = 5.0f * VEH(pVehicle)->pHandling->fTurnMass;
		}
		else {
			PHYS(pVehicle)->bIsHeavy = false;
			PHYS(pVehicle)->m_fMass = VEH(pVehicle)->pHandling->fMass;
			PHYS(pVehicle)->m_fTurnMass = VEH(pVehicle)->pHandling->fTurnMass;
		}
		return 0;
	}
	case COMMAND_CLEAR_CHAR_THREAT_SEARCH:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		PED(pPed)->m_fearFlags = 0;
		return 0;
	}
	/*
	case COMMAND_ACTIVATE_CRANE:
	{
		CollectParameters(pIp, 10);
		float infX = PARAMF(2);
		float infY = PARAMF(3);
		float supX = PARAMF(4);
		float supY = PARAMF(5);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infX, &supX);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infY, &supY);
		CCranes::ActivateCrane(infX, supX, infY, supY,
			PARAMF(6), PARAMF(7), PARAMF(8),
			DEGTORAD(PARAMF(9)), false, false,
			PARAMF(0), PARAMF(1));
		return 0;
	}
	case COMMAND_DEACTIVATE_CRANE:
	{
		CollectParameters(pIp, 2);
		CCranes::DeActivateCrane(PARAMF(0), PARAMF(1));
		return 0;
	}
	*/
	case COMMAND_SET_MAX_WANTED_LEVEL:
	{
		CollectParameters(pIp, 1);
		Wanted_SetMaximumWantedLevel(ScriptParams[0]);
		return 0;
	}
	//case COMMAND_SAVE_VAR_INT:
	//case COMMAND_SAVE_VAR_FLOAT:
	case COMMAND_IS_CAR_IN_AIR_PROPER:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		UpdateCompareFlag(PHYS(pVehicle)->m_nCollisionRecords == 0);
		return 0;
	}
	default:
		script_assert(0);
	}
	return -1;
}
//- rouz edit (Claude)
