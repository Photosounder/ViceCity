//+ rouz edit (Claude)
// Script commands 1000 to 1199, in C
#include "common.h"

#include "Script.h"
#include "ScriptArea.h"
#include "ScriptCommands.h"

#include "ModelRegistry.h"
#include "Bike.h"
#include "CarCtrl.h"
#include "Cranes.h"
#include "Credits.h"
#include "CutsceneMgr.h"
#include "DMAudio.h"
#include "FileMgr.h"
#include "Fire.h"
#include "Frontend.h"
#include "Garages.h"
#include "General.h"
#ifdef MISSION_REPLAY
#include "GenericGameStorage.h"
#endif
#include "Messages.h"
#include "Pad.h"
#include "Particle.h"
#include "Phones.h"
#include "Population.h"
#include "Pools.h"
#include "Record.h"
#include "Remote.h"
#include "Restart.h"
#include "SpecialFX.h"
#include "Stats.h"
#include "Streaming.h"
#include "Weather.h"
#include "Zones.h"
#include "Gangs.h"
#include "main.h"
#include "GameLogic.h"
#include "Sprite.h"
#include "CarAI.h"
#include "Pickups.h"
#include "Fluff.h"
#include "Camera.h"
#include "World.h"
#include "Radar.h"
#include "Wanted.h"
#include "BaseModelInfo.h"
#include "VehicleModelInfo.h"
#include "AutomobileLayout.h"
#include "AutomobileLogic.h"
#include "BikeLayout.h"
#include "DamageManager.h"
#include "Weapon.h"
#include "ScriptPaths.h"
#include "skeleton.h"
#include <ctype.h>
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

#ifdef USE_DEBUG_SCRIPT_LOADER
extern const char* scriptfile;
#endif

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define PLAYER(e) ((CPlayerPedData*)((CPedStruct*)ENTCHK(e, ENTCHK_PLAYER) + 1)) // rouz edit (Claude)
#define AUTO(e) (&((CAutomobileStruct*)ENTCHK(e, ENTCHK_AUTO))->automobile) // rouz edit (Claude)
#define BIKE(e) (&((CBikeStruct*)ENTCHK(e, ENTCHK_BIKE))->bike) // rouz edit (Claude)
#define GetPointerToScriptVariable(ip, type) RunningScript_GetPointerToScriptVariable(self, ip, type)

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

bool
RunningScript_ThisIsAValidRandomCop(CRunningScript *self, uint32 mi, int cop, int swat, int fbi, int army, int miami)
{
	switch (mi)
	{
	case MI_COP: if (cop) return true; break;
	case MI_SWAT: if (swat) return true; break;
	case MI_FBI: if (fbi) return true; break;
	case MI_ARMY: if (army) return true; break;
	default: if (mi >= MI_VICE1 && mi <= MI_VICE8 && miami) return true; break;
	}
	return false;
}

bool
RunningScript_ThisIsAValidRandomPed(CRunningScript *self, uint32 pedtype, int civ, int gang, int criminal)
{
    switch (pedtype) {
    case PEDTYPE_CIVMALE:
    case PEDTYPE_CIVFEMALE:
        return civ;
    case PEDTYPE_GANG1:
    case PEDTYPE_GANG2:
    case PEDTYPE_GANG3:
    case PEDTYPE_GANG4:
    case PEDTYPE_GANG5:
    case PEDTYPE_GANG6:
    case PEDTYPE_GANG7:
    case PEDTYPE_GANG8:
    case PEDTYPE_GANG9:
        return gang;
    case PEDTYPE_CRIMINAL:
    case PEDTYPE_PROSTITUTE:
        return criminal;
    default:
        return false;
    }
}

int8
RunningScript_ProcessCommands1000To1099(CRunningScript *self, int32 command)
{
	uint32 *pIp = &SCR->m_nIp;
	switch (command) {
	//case COMMAND_FLASH_RADAR_BLIP:
	/*
	case COMMAND_IS_CHAR_IN_CONTROL:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[0]));
				UpdateCompareFlag(pPed->IsPedInControl());
		return 0;
	}
	*/
	case COMMAND_SET_GENERATE_CARS_AROUND_CAMERA:
		CollectParameters(pIp, 1);
		CarCtrl_bCarsGeneratedAroundCamera = (ScriptParams[0] != 0);
		return 0;
	case COMMAND_CLEAR_SMALL_PRINTS:
		Messages_ClearSmallMessagesOnly();
		return 0;
	/*
	case COMMAND_HAS_MILITARY_CRANE_COLLECTED_ALL_CARS:
		UpdateCompareFlag(CCranes::HaveAllCarsBeenCollectedByMilitaryCrane());
		return 0;
	*/
	case COMMAND_SET_UPSIDEDOWN_CAR_NOT_DAMAGED:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		script_assert(VEH(pVehicle)->m_vehType == VEHICLE_TYPE_CAR);
		AUTO(pVehicle)->bNotDamagedUpsideDown = (ScriptParams[1] != 0);
		return 0;
	}
	case COMMAND_CAN_PLAYER_START_MISSION:
	{
		CollectParameters(pIp, 1);
		CPed* pPlayerPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPlayerPed);
		UpdateCompareFlag(Ped_IsPedInControl((CEntity*)pPlayerPed) || PED(pPlayerPed)->m_nPedState == PED_DRIVING);
		return 0;
	}
	case COMMAND_MAKE_PLAYER_SAFE_FOR_CUTSCENE:
	{
		CollectParameters(pIp, 1);
		CPlayerInfo* pPlayerInfo = &World_Players[ScriptParams[0]];
		Pad_SetDisablePlayerControls(Pad_GetPad(ScriptParams[0]), PLAYERCONTROL_CUTSCENE);
		PlayerInfo_MakePlayerSafe(pPlayerInfo, true);
		Cutscene_StartProcessing(); // rouz edit (ChatGPT)
		return 0;
	}
	case COMMAND_USE_TEXT_COMMANDS:
		CollectParameters(pIp, 1);
		TheScripts_UseTextCommands = (ScriptParams[0] != 0) ? 2 : 1;
		return 0;
	case COMMAND_SET_THREAT_FOR_PED_TYPE:
		CollectParameters(pIp, 2);
		PedType_AddThreat(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_CLEAR_THREAT_FOR_PED_TYPE:
		CollectParameters(pIp, 2);
		PedType_RemoveThreat(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_GET_CAR_COLOURS:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		ScriptParams[0] = VEH(pVehicle)->m_currentColour1;
		ScriptParams[1] = VEH(pVehicle)->m_currentColour2;
		StoreParameters(pIp, 2);
		return 0;
	}
	case COMMAND_SET_ALL_CARS_CAN_BE_DAMAGED:
		CollectParameters(pIp, 1);
		World_SetAllCarsCanBeDamaged(ScriptParams[0] != 0);
		if (!ScriptParams[0])
		{
			// Put out every car fire around the player
			CVector playerPos;
			PlayerInfo_GetPlayerCoors(&playerPos);
			World_ExtinguishAllCarFiresInArea(playerPos, 4000.0f);
		}
		return 0;
	case COMMAND_SET_CAR_CAN_BE_DAMAGED:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				VEH(pVehicle)->bCanBeDamaged = ScriptParams[1] != 0;
		if (!ScriptParams[1])
			Vehicle_ExtinguishCarFire(pVehicle);
		return 0;
	}
	//case COMMAND_MAKE_PLAYER_UNSAFE:
	/*
	case COMMAND_LOAD_COLLISION:
	{
		CollectParameters(pIp, 1);
		Timer_Stop();
		Game_currLevel = (eLevelName)ScriptParams[0];
		ISLAND_LOADING_IS(LOW)
		{
			CStreaming::RemoveUnusedBigBuildings(Game_currLevel);
			CStreaming::RemoveUnusedBuildings(Game_currLevel);
		}
		CCollision::SortOutCollisionAfterLoad();
		ISLAND_LOADING_ISNT(HIGH)
		{
			CStreaming::RequestIslands(Game_currLevel);
			CStreaming::LoadAllRequestedModels(true);
		}
		Timer_Update();
		return 0;
	}
	case COMMAND_GET_BODY_CAST_HEALTH:
	//	ScriptParams[0] = CObject::nBodyCastHealth;
	//	StoreParameters(pIp, 1);
		return 0;
	*/
	case COMMAND_SET_CHARS_CHATTING:
	{
		CollectParameters(pIp, 3);
				// Access raw storage through the C store or pool API
		CPed* pPed1 = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		CPed* pPed2 = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[1]));
				script_assert(pPed1 && pPed2);
		Ped_SetChat(pPed1, (CEntity*)pPed2, ScriptParams[2]);
		Ped_SetChat(pPed2, (CEntity*)pPed1, ScriptParams[2]);
		return 0;
	}
	//case COMMAND_MAKE_PLAYER_SAFE:
	/*
	case COMMAND_SET_CAR_STAYS_IN_CURRENT_LEVEL:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		if (ScriptParams[1])
			VEH(pVehicle)->m_nZoneLevel = Zones_GetLevelFromPosition(ZonesPosition_FromVector(*(&EntityPos(pVehicle))));
		else
			VEH(pVehicle)->m_nZoneLevel = LEVEL_GENERIC;
		return 0;
	}
	case COMMAND_SET_CHAR_STAYS_IN_CURRENT_LEVEL:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		if (ScriptParams[1])
			PED(pPed)->m_nZoneLevel = Zones_GetLevelFromPosition(ZonesPosition_FromVector(*(&EntityPos(pPed))));
		else
			PED(pPed)->m_nZoneLevel = LEVEL_GENERIC;
		return 0;
	}
	*/
	case COMMAND_SET_DRUNK_INPUT_DELAY:
	{
		CollectParameters(pIp, 2);
		assert(ScriptParams[1] < Pad_GetDrunkSteeringBufferSize());
		Pad_SetDrunkInputDelay(Pad_GetPad(ScriptParams[0]), ScriptParams[1]);
		return 0;
	}
	case COMMAND_SET_CHAR_MONEY:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		PED(pPed)->m_nPedMoney = ScriptParams[1];
		PED(pPed)->bMoneyHasBeenGivenByScript = true;
		return 0;
	}
	//case COMMAND_INCREASE_CHAR_MONEY:
	case COMMAND_GET_OFFSET_FROM_OBJECT_IN_WORLD_COORDS:
	{
		CollectParameters(pIp, 4);
				// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
				script_assert(pObject);
		// Transform the offset into world space
		CVector offset = EntityRotate(pObject, PARAMV(1));
		CVector pos = EntityPos(pObject);
		PARAMF(0) = offset.x + pos.x;
		PARAMF(1) = offset.y + pos.y;
		PARAMF(2) = offset.z + pos.z;
		StoreParameters(pIp, 3);
		return 0;
	}
	case COMMAND_REGISTER_LIFE_SAVED:
		Stats_AnotherLifeSavedWithAmbulance();
		return 0;
	case COMMAND_REGISTER_CRIMINAL_CAUGHT:
		Stats_AnotherCriminalCaught();
		return 0;
	case COMMAND_REGISTER_AMBULANCE_LEVEL:
		CollectParameters(pIp, 1);
		Stats_RegisterLevelAmbulanceMission(ScriptParams[0]);
		return 0;
	case COMMAND_REGISTER_FIRE_EXTINGUISHED:
		Stats_AnotherFireExtinguished();
		return 0;
	case COMMAND_TURN_PHONE_ON:
		CollectParameters(pIp, 1);
		gPhoneInfo.m_aPhones[ScriptParams[0]].m_nState = PHONE_STATE_9;
		return 0;
	/*
	case COMMAND_REGISTER_LONGEST_DODO_FLIGHT:
		CollectParameters(pIp, 1);
		Stats_RegisterLongestFlightInDodo(ScriptParams[0]);
		return 0;
	*/
	case COMMAND_GET_OFFSET_FROM_CAR_IN_WORLD_COORDS:
	{
		CollectParameters(pIp, 4);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		// Transform the offset into world space
		CVector offset = EntityRotate(pVehicle, PARAMV(1));
		CVector pos = EntityPos(pVehicle);
		PARAMF(0) = offset.x + pos.x;
		PARAMF(1) = offset.y + pos.y;
		PARAMF(2) = offset.z + pos.z;
		StoreParameters(pIp, 3);
		return 0;
	}
	case COMMAND_SET_TOTAL_NUMBER_OF_KILL_FRENZIES:
		CollectParameters(pIp, 1);
		Stats_SetTotalNumberKillFrenzies(ScriptParams[0]);
		return 0;
	case COMMAND_BLOW_UP_RC_BUGGY:
		PlayerInfo_BlowUpRCBuggy(&World_Players[World_PlayerInFocus], true);
		return 0;
	/*
	case COMMAND_REMOVE_CAR_FROM_CHASE:
		CollectParameters(pIp, 1);
		RecordChase_RemoveCarFromChase(ScriptParams[0]); // rouz edit (ChatGPT)
		return 0;
	*/
	case COMMAND_IS_FRENCH_GAME:
		UpdateCompareFlag(Game_frenchGame);
		return 0;
	case COMMAND_IS_GERMAN_GAME:
		UpdateCompareFlag(Game_germanGame);
		return 0;
	case COMMAND_CLEAR_MISSION_AUDIO:
		CollectParameters(pIp, 1);
		DMAudio_ClearMissionAudio(ScriptParams[0] - 1);
		return 0;
	/*
	case COMMAND_SET_FADE_IN_AFTER_NEXT_ARREST:
		CollectParameters(pIp, 1);
		Restart_bFadeInAfterNextArrest = !!ScriptParams[0]; // rouz edit (ChatGPT)
		return 0;
	case COMMAND_SET_FADE_IN_AFTER_NEXT_DEATH:
		CollectParameters(pIp, 1);
		Restart_bFadeInAfterNextDeath = !!ScriptParams[0]; // rouz edit (ChatGPT)
		return 0;
	case COMMAND_SET_GANG_PED_MODEL_PREFERENCE:
		CollectParameters(pIp, 2);
		Gangs_SetGangPedModelOverride(ScriptParams[0], ScriptParams[1]);
		return 0;
	*/
	case COMMAND_SET_CHAR_USE_PEDNODE_SEEK:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		if (ScriptParams[1])
			PED(pPed)->m_pNextPathNode = nil;
		PED(pPed)->bUsePedNodeSeek = !!ScriptParams[1];
		return 0;
	}
	/*
	case COMMAND_SWITCH_VEHICLE_WEAPONS:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		VEH(pVehicle)->bGunSwitchedOff = !ScriptParams[1];
		return 0;
	}
	case COMMAND_SET_GET_OUT_OF_JAIL_FREE:
		CollectParameters(pIp, 2);
		CWorld::Players[ScriptParams[0]].m_bGetOutOfJailFree = !!ScriptParams[1];
		return 0;
	*/
	case COMMAND_SET_FREE_HEALTH_CARE:
		CollectParameters(pIp, 2);
		World_Players[ScriptParams[0]].m_bGetOutOfHospitalFree = !!ScriptParams[1];
		return 0;
	/*
	case COMMAND_IS_CAR_DOOR_CLOSED:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		UpdateCompareFlag(!pVehicle->IsDoorMissing((eDoors)ScriptParams[1]) && pVehicle->IsDoorClosed((eDoors)ScriptParams[1]));
		return 0;
	}
	*/
	case COMMAND_LOAD_AND_LAUNCH_MISSION:
		return 0;
	case COMMAND_LOAD_AND_LAUNCH_MISSION_INTERNAL:
	{
#ifdef USE_MISSION_REPLAY_OVERRIDE_FOR_NON_MOBILE_SCRIPT
		uint32 oldIp = *pIp;
#endif
		CollectParameters(pIp, 1);

		if (TheScripts_NumberOfExclusiveMissionScripts > 0 && ScriptParams[0] <= UINT16_MAX - 2)
			return 0;
#ifdef MISSION_REPLAY
		missionRetryScriptIndex = ScriptParams[0];
#ifdef USE_MISSION_REPLAY_OVERRIDE_FOR_NON_MOBILE_SCRIPT
		if (!UsingMobileScript && TheScripts_MissionSupportsMissionReplay(missionRetryScriptIndex)){
			if (!AlreadySavedGame) {
				*pIp = oldIp - 2;
				SaveGameForPause(SAVE_TYPE_QUICKSAVE_FOR_SCRIPT);
				AlreadySavedGame = true;
				return 0;
			}
			else {
				AlreadySavedGame = false;
			}
		}
#endif
#endif
		Timer_Suspend();
		int offset = TheScripts_MultiScriptArray[ScriptParams[0]];
#ifdef USE_DEBUG_SCRIPT_LOADER
		int handle = TheScripts_OpenScript();
#else
		FileMgr_ChangeDir("\\");
		int handle = FileMgr_OpenFile("data\\main.scm", "rb");
#endif
		FileMgr_Seek(handle, offset, 0);
		FileMgr_Read(handle, (const char*)&TheScripts_ScriptSpace[SIZE_MAIN_SCRIPT], SIZE_MISSION_SCRIPT);
		FileMgr_CloseFile(handle);
		CRunningScript* pMissionScript = TheScripts_StartNewScript(SIZE_MAIN_SCRIPT);
		Timer_Resume();
		((CRunningScriptData*)pMissionScript)->m_bIsMissionScript = true;
		((CRunningScriptData*)pMissionScript)->m_bMissionFlag = true;
		TheScripts_bAlreadyRunningAMissionScript = true;
		GameLogic_ClearShortCut();
		return 0;
	}
	case COMMAND_SET_OBJECT_DRAW_LAST:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
				script_assert(pObject);
		ENT(pObject)->bDrawLast = !!ScriptParams[1];
		return 0;
	}
	case COMMAND_GET_AMMO_IN_PLAYER_WEAPON:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		ScriptParams[0] = 0;
		for (int i = 0; i < TOTAL_WEAPON_SLOTS; i++) {
			if (PED(pPed)->m_weapons[i].m_eWeaponType == (eWeaponType)ScriptParams[1])
				ScriptParams[0] = PED(pPed)->m_weapons[i].m_nAmmoTotal;
		}
		StoreParameters(pIp, 1);
		return 0;
	}
	/*
	case COMMAND_GET_AMMO_IN_CHAR_WEAPON:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		CWeapon* pWeaponSlot = &PED(pPed)->m_weapons[ScriptParams[1]];
		if (pWeaponSlot->m_eWeaponType == (eWeaponType)ScriptParams[1])
			ScriptParams[0] = pWeaponSlot->m_nAmmoTotal;
		else
			ScriptParams[0] = 0;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_REGISTER_KILL_FRENZY_PASSED:
		Stats_AnotherKillFrenzyPassed();
		return 0;
	case COMMAND_SET_CHAR_SAY:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[0]));
				switch (ScriptParams[1]) {
		case SCRIPT_SOUND_CHUNKY_RUN_SHOUT:
			pPed->Say(SOUND_PED_FLEE_RUN);
			break;
		case SCRIPT_SOUND_SECURITY_GUARD_AWAY_SHOUT:
			pPed->Say(SOUND_PED_FLEE_RUN);
			break;
		case SCRIPT_SOUND_SWAT_PED_SHOUT:
			pPed->Say(SOUND_PED_PURSUIT_SWAT);
			break;
		case SCRIPT_SOUND_AMMUNATION_CHAT_1:
			pPed->Say(SOUND_AMMUNATION_WELCOME_1);
			break;
		case SCRIPT_SOUND_AMMUNATION_CHAT_2:
			pPed->Say(SOUND_AMMUNATION_WELCOME_2);
			break;
		case SCRIPT_SOUND_AMMUNATION_CHAT_3:
			pPed->Say(SOUND_AMMUNATION_WELCOME_3);
			break;
		default:
			break;
		}
		return 0;
	}
	*/
	case COMMAND_SET_NEAR_CLIP:
		CollectParameters(pIp, 1);
		Camera_SetNearClipScript(PARAMF(0));
		return 0;
	case COMMAND_SET_RADIO_CHANNEL:
		CollectParameters(pIp, 2);
		DMAudio_SetRadioChannel(ScriptParams[0], ScriptParams[1]);
		return 0;
	/*
	case COMMAND_OVERRIDE_HOSPITAL_LEVEL:
		CollectParameters(pIp, 1);
		Restart_OverrideHospitalLevel = ScriptParams[0]; // rouz edit (ChatGPT)
		return 0;
	case COMMAND_OVERRIDE_POLICE_STATION_LEVEL:
		CollectParameters(pIp, 1);
		Restart_OverridePoliceStationLevel = ScriptParams[0]; // rouz edit (ChatGPT)
		return 0;
	case COMMAND_FORCE_RAIN:
		CollectParameters(pIp, 1);
		Weather_bScriptsForceRain = !!ScriptParams[0];
		return 0;
	case COMMAND_DOES_GARAGE_CONTAIN_CAR:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[1]));
				script_assert(pVehicle);
		UpdateCompareFlag(CGarages::IsThisCarWithinGarageArea(ScriptParams[0], pVehicle));
		return 0;
	}
	*/
	case COMMAND_SET_CAR_TRACTION:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				float fTraction = PARAMF(1);
		script_assert(VEH(pVehicle)->m_vehType == VEHICLE_TYPE_CAR || VEH(pVehicle)->m_vehType == VEHICLE_TYPE_BIKE);
		if (VEH(pVehicle)->m_vehType == VEHICLE_TYPE_CAR)
			AUTO(pVehicle)->m_fTraction = fTraction;
		else
			BIKE(pVehicle)->m_fTraction = fTraction;
		return 0;
	}
	case COMMAND_ARE_MEASUREMENTS_IN_METRES:
#ifdef USE_MEASUREMENTS_IN_METERS
		UpdateCompareFlag(true);
#else
		UpdateCompareFlag(false);
#endif
		return 0;
	case COMMAND_CONVERT_METRES_TO_FEET:
	{
		CollectParameters(pIp, 1);
		float fMeterValue = PARAMF(0);
		float fFeetValue = fMeterValue / METERS_IN_FOOT;
		PARAMF(0) = fFeetValue;
		StoreParameters(pIp, 1);
		return 0;
	}
	/*
	case COMMAND_MARK_ROADS_BETWEEN_LEVELS:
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
		ThePaths.MarkRoadsBetweenLevelsInArea(infX, supX, infY, supY, infZ, supZ);
		return 0;
	}
	case COMMAND_MARK_PED_ROADS_BETWEEN_LEVELS:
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
		ThePaths.PedMarkRoadsBetweenLevelsInArea(infX, supX, infY, supY, infZ, supZ);
		return 0;
	}
	*/
	case COMMAND_SET_CAR_AVOID_LEVEL_TRANSITIONS:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		VEH(pVehicle)->AutoPilot.m_bStayInCurrentLevel = !!ScriptParams[1];
		return 0;
	}
	/*
	case COMMAND_SET_CHAR_AVOID_LEVEL_TRANSITIONS:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[1]));
				script_assert(pPed);
		// not implemented
		return 0;
	}
	case COMMAND_IS_THREAT_FOR_PED_TYPE:
		CollectParameters(pIp, 2);
		UpdateCompareFlag(PedType_IsThreat(ScriptParams[0], ScriptParams[1]));
		return 0;
	*/
	case COMMAND_CLEAR_AREA_OF_CHARS:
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
		World_ClearPedsFromArea(infX, infY, infZ, supX, supY, supZ);
		return 0;
	}
	case COMMAND_SET_TOTAL_NUMBER_OF_MISSIONS:
		CollectParameters(pIp, 1);
		Stats_SetTotalNumberMissions(Game_germanGame ? ScriptParams[0] - 2 : ScriptParams[0]);
		return 0;
	case COMMAND_CONVERT_METRES_TO_FEET_INT:
		CollectParameters(pIp, 1);
		ScriptParams[0] *= FEET_IN_METER;
		StoreParameters(pIp, 1);
		return 0;
	case COMMAND_REGISTER_FASTEST_TIME:
		CollectParameters(pIp, 2);
		Stats_RegisterFastestTime(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_REGISTER_HIGHEST_SCORE:
		CollectParameters(pIp, 2);
		Stats_RegisterHighestScore(ScriptParams[0], ScriptParams[1]);
		return 0;
	//case COMMAND_WARP_CHAR_INTO_CAR_AS_PASSENGER:
	case COMMAND_IS_CAR_PASSENGER_SEAT_FREE:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		UpdateCompareFlag(ScriptParams[1] < VEH(pVehicle)->m_nNumMaxPassengers && VEH(pVehicle)->pPassengers[ScriptParams[1]] == nil);
		return 0;
	}
	/*
	case COMMAND_GET_CHAR_IN_CAR_PASSENGER_SEAT:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		script_assert(ScriptParams[1] >= 0 && ScriptParams[1] < ARRAY_SIZE(VEH(pVehicle)->pPassengers));
		CPed* pPassenger = VEH(pVehicle)->pPassengers[ScriptParams[1]];
				// Access raw storage through the C store or pool API
		ScriptParams[0] = CPool_GetIndex(CPools::GetPedPool(), pPassenger);
				StoreParameters(pIp, 1);
		return 0;
	}
	*/
	case COMMAND_SET_CHAR_IS_CHRIS_CRIMINAL:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		PED(pPed)->bChrisCriminal = !!ScriptParams[1];
		return 0;
	}
	case COMMAND_START_CREDITS:
		// Enter the complete C credits implementation with the original arguments
		Credits_Start();
		return 0;
	case COMMAND_STOP_CREDITS:
		// Enter the complete C credits implementation with the original arguments
		Credits_Stop();
		return 0;
	case COMMAND_ARE_CREDITS_FINISHED:
		// Enter the complete C credits implementation with the original arguments
		UpdateCompareFlag(Credits_AreCreditsDone());
		return 0;
	case COMMAND_CREATE_SINGLE_PARTICLE:
		CollectParameters(pIp, 8);
		Particle_AddParticle(ScriptParams[0], &PARAMV(1),
			&PARAMV(4), nil, PARAMF(7), 0, 0, 0, 0);
		return 0;
	/*
	case COMMAND_SET_CHAR_IGNORE_LEVEL_TRANSITIONS:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		if (ScriptParams[1])
			PED(pPed)->m_nZoneLevel = LEVEL_IGNORE;
		else
			PED(pPed)->m_nZoneLevel = Zones_GetLevelFromPosition(ZonesPosition_FromVector(*(&EntityPos(pPed))));
		return 0;
	}
	case COMMAND_GET_CHASE_CAR:
	{
		CollectParameters(pIp, 1);
		CVehicle* pVehicle = RecordChase_TurnChaseCarIntoScriptCar(ScriptParams[0]); // rouz edit (ChatGPT)
				// Access raw storage through the C store or pool API
		ScriptParams[0] = CPool_GetIndex(CPools::GetVehiclePool(), pVehicle);
				StoreParameters(pIp, 1);
		if (SCR->m_bIsMissionScript)
			CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_CAR);
		return 0;
	}
	case COMMAND_START_BOAT_FOAM_ANIMATION:
		// Enter the C boat-foam algorithm at the original script call point
		BoatFoam_StartBoatFoamAnimation();
		return 0;
	case COMMAND_UPDATE_BOAT_FOAM_ANIMATION:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(CPools::GetObjectPool(), ScriptParams[0]));
				script_assert(pObject);
		// Enter the C boat-foam algorithm at the original script call point
		BoatFoam_UpdateBoatFoamAnimation(&pObject->GetMatrix());
		return 0;
	}
	*/
	case COMMAND_SET_MUSIC_DOES_FADE:
		CollectParameters(pIp, 1);
		Camera_SetIgnoreFadingStuffForMusic(ScriptParams[0] == 0);
		return 0;
	/*
	case COMMAND_SET_INTRO_IS_PLAYING:
		CollectParameters(pIp, 1);
		if (ScriptParams[0]) {
			Game_playingIntro = true;
			Streaming_RemoveCurrentZonesModels(); // rouz edit (ChatGPT)
		} else {
			Game_playingIntro = false;
			DMAudio_ChangeMusicMode(MUSICMODE_GAME);
			int mi;
			(CBaseModelInfo*)ModelRegistry_Find("bridgefukb", 0, MODELINFOSIZE-1, &mi); // rouz edit (ChatGPT)
			Streaming_RequestModel(mi, STREAMFLAGS_DEPENDENCY); // rouz edit (ChatGPT)
			CStreaming::LoadAllRequestedModels(false);
		}
		return 0;
	*/
	case COMMAND_SET_PLAYER_HOOKER:
	{
		CollectParameters(pIp, 2);
		CPlayerInfo* pPlayerInfo = &World_Players[ScriptParams[0]];
		if (ScriptParams[1] < 0) {
			pPlayerInfo->m_pHooker = nil;
			pPlayerInfo->m_nNextSexFrequencyUpdateTime = 0;
			pPlayerInfo->m_nNextSexMoneyUpdateTime = 0;
		} else {
						// Access raw storage through the C store or pool API
			CPed* pHooker = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[1]));
						script_assert(pHooker);
			pPlayerInfo->m_pHooker = (CCivilianPed*)pHooker;
			pPlayerInfo->m_nSexFrequency = 1000;
			pPlayerInfo->m_nNextSexFrequencyUpdateTime = (*Timer_GetTimeInMilliseconds()) + 1000;
			pPlayerInfo->m_nNextSexMoneyUpdateTime = (*Timer_GetTimeInMilliseconds()) + 3000;
		}
		return 0;
	}
	case COMMAND_PLAY_END_OF_GAME_TUNE:
		DMAudio_PlayPreloadedCutSceneMusic();
		return 0;
	case COMMAND_STOP_END_OF_GAME_TUNE:
		DMAudio_StopCutSceneMusic();
		DMAudio_ChangeMusicMode(MUSICMODE_GAME);
		return 0;
	case COMMAND_GET_CAR_MODEL:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		ScriptParams[0] = ENT(pVehicle)->m_modelIndex;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_IS_PLAYER_SITTING_IN_CAR:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[1]));
				UpdateCompareFlag(PED(pPed)->m_nPedState == PED_DRIVING && PED(pPed)->m_objective != OBJECTIVE_LEAVE_CAR && PED(pPed)->m_pMyVehicle == pVehicle);
		return 0;
	}
	case COMMAND_IS_PLAYER_SITTING_IN_ANY_CAR:
	{
		CollectParameters(pIp, 1);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		UpdateCompareFlag(PED(pPed)->m_nPedState == PED_DRIVING && PED(pPed)->m_objective != OBJECTIVE_LEAVE_CAR);
		return 0;
	}
	/*
	case COMMAND_SET_SCRIPT_FIRE_AUDIO:
		CollectParameters(pIp, 2);
		FireManager_SetScriptFireAudio(&gFireManager,ScriptParams[0], !!ScriptParams[1]);
		return 0;
	*/
	case COMMAND_ARE_ANY_CAR_CHEATS_ACTIVATED:
		UpdateCompareFlag(Vehicle_AnyCarCheatActive());
		return 0;
	case COMMAND_SET_CHAR_SUFFERS_CRITICAL_HITS:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		PED(pPed)->bNoCriticalHits = (ScriptParams[1] == 0);
		return 0;
	}
	/*
	case COMMAND_IS_PLAYER_LIFTING_A_PHONE:
	{
		CollectParameters(pIp, 1);
		CPlayerPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		UpdateCompareFlag(PED(pPed)->m_nPedState == PED_MAKE_CALL);
		return 0;
	}
	*/
	case COMMAND_IS_CHAR_SITTING_IN_CAR:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[1]));
				script_assert(pVehicle);
		UpdateCompareFlag(PED(pPed)->m_nPedState == PED_DRIVING && PED(pPed)->m_objective != OBJECTIVE_LEAVE_CAR && PED(pPed)->m_pMyVehicle == pVehicle);
		return 0;
	}
	case COMMAND_IS_CHAR_SITTING_IN_ANY_CAR:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		UpdateCompareFlag(PED(pPed)->m_nPedState == PED_DRIVING && PED(pPed)->m_objective != OBJECTIVE_LEAVE_CAR);
		return 0;
	}
	case COMMAND_IS_PLAYER_ON_FOOT:
	{
		CollectParameters(pIp, 1);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		UpdateCompareFlag(!PED(pPed)->bInVehicle && PED(pPed)->m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER &&
			PED(pPed)->m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER);
		return 0;
	}
	case COMMAND_IS_CHAR_ON_FOOT:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		UpdateCompareFlag(!PED(pPed)->bInVehicle && PED(pPed)->m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER &&
			PED(pPed)->m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER);
		return 0;
	}
	default:
		script_assert(0);
	}
	return -1;
}

int8
RunningScript_ProcessCommands1100To1199(CRunningScript *self, int32 command)
{
	uint32 *pIp = &SCR->m_nIp;
	char tmp[48];
	switch (command) {
	/*
	case COMMAND_LOAD_COLLISION_WITH_SCREEN:
		CollectParameters(pIp, 1);
		Timer_Stop();
		Game_currLevel = (eLevelName)ScriptParams[0];
		if (Game_currLevel != CCollision::ms_collisionInMemory) {
			ISLAND_LOADING_IS(LOW)
			{
				DMAudio_SetEffectsFadeVol(0);
				CPad::StopPadsShaking();
				CCollision::LoadCollisionScreen(Game_currLevel);
				DMAudio_Service();
			}
			CPopulation::DealWithZoneChange(CCollision::ms_collisionInMemory, Game_currLevel, false);

			ISLAND_LOADING_IS(LOW)
			{
				CStreaming::RemoveUnusedBigBuildings(Game_currLevel);
				CStreaming::RemoveUnusedBuildings(Game_currLevel);
			}
			CCollision::SortOutCollisionAfterLoad();

			ISLAND_LOADING_ISNT(HIGH)
				CStreaming::RequestIslands(Game_currLevel);

			ISLAND_LOADING_IS(LOW)
				CStreaming::RequestBigBuildings(Game_currLevel);

			ISLAND_LOADING_ISNT(HIGH)
				CStreaming::LoadAllRequestedModels(true);

			ISLAND_LOADING_IS(LOW)
				DMAudio_SetEffectsFadeVol(127);
		}
		Timer_Update();
		return 0;
	*/
	case COMMAND_LOAD_SPLASH_SCREEN:
		ReadTextLabelFromScript(pIp, tmp);
		for (int i = 0; i < KEY_LENGTH_IN_SCRIPT; i++)
			tmp[i] = tolower(tmp[i]);
		*pIp += 8;
		LoadSplash(tmp);
		return 0;
	/*
	case COMMAND_SET_CAR_IGNORE_LEVEL_TRANSITIONS:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		if (ScriptParams[1])
			VEH(pVehicle)->m_nZoneLevel = LEVEL_IGNORE;
		else
			VEH(pVehicle)->m_nZoneLevel = Zones_GetLevelFromPosition(ZonesPosition_FromVector(*(&EntityPos(pVehicle))));
		return 0;
	}
	case COMMAND_MAKE_CRAIGS_CAR_A_BIT_STRONGER:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		script_assert(VEH(pVehicle)->m_vehType == VEHICLE_TYPE_CAR);
		CAutomobile* pCar = (CAutomobile*)pVehicle;
		pCar->bMoreResistantToDamage = ScriptParams[1];
		return 0;
	}
	*/
	case COMMAND_SET_JAMES_CAR_ON_PATH_TO_PLAYER:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		CVector playerPos;
		PlayerInfo_GetPlayerCoors(&playerPos);
		CarCtrl_JoinCarWithRoadSystemGotoCoors(pVehicle, playerPos, false);
		return 0;
	}
	case COMMAND_LOAD_END_OF_GAME_TUNE:
		DMAudio_ChangeMusicMode(MUSICMODE_CUTSCENE);
		printf("Start preload end of game audio\n");
		DMAudio_PreloadCutSceneMusic(STREAMED_SOUND_CUTSCENE_FINALE);
		printf("End preload end of game audio\n");
		return 0;
	/*
	case COMMAND_ENABLE_PLAYER_CONTROL_CAMERA:
		CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_CAMERA);
		return 0;
	*/
	case COMMAND_SET_OBJECT_ROTATION:
	{
		CollectParameters(pIp, 4);
				// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
				script_assert(pObject);
		World_Remove((CEntity*)pObject);
		Placeable_SetOrientation(Entity_GetPlaceable((CEntity*)pObject),
			DEGTORAD(PARAMF(1)),
			DEGTORAD(PARAMF(2)),
			DEGTORAD(PARAMF(3)));
		Matrix_UpdateRW(MAT(pObject));
		Entity_UpdateRwFrame((CEntity*)pObject);
		World_Add((CEntity*)pObject);
		return 0;
	}
	case COMMAND_GET_DEBUG_CAMERA_COORDINATES:
	{
		CVector source, front;
		Camera_GetDebugCamSourceFront(&source, &front);
		PARAMV(0) = source;
		StoreParameters(pIp, 3);
	}
		return 0;
	/*
	case COMMAND_GET_DEBUG_CAMERA_FRONT_VECTOR:
		PARAMV(0) = TheCamera.Cams[2].Front;
		StoreParameters(pIp, 3);
		return 0;
	case COMMAND_IS_PLAYER_TARGETTING_ANY_CHAR:
	{
		CollectParameters(pIp, 1);
		CPlayerPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		CEntity* pTarget = PED(pPed)->m_pPointGunAt;
		UpdateCompareFlag(pTarget && pTarget->IsPed());
		return 0;
	}
	*/
	case COMMAND_IS_PLAYER_TARGETTING_CHAR:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
				// Access raw storage through the C store or pool API
		CPed* pTestedPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[1]));
				script_assert(pTestedPed);
		CEntity* pTarget = PED(pPed)->m_pPointGunAt;
		bool bTargetting = pTarget && Entity_IsPed(ENT(pTarget)) && pTarget == (CEntity*)pTestedPed;
		// PC shit
		static int nCounter = 0;
		nCounter = General_MaxInt(0, nCounter - 1);
		CWeaponData *weapon = &PED(pPed)->m_weapons[PED(pPed)->m_currentWeapon];
		CVector testedPedPos = EntityPos(pTestedPed);
		CVector camPos, camFwd;
		Camera_GetPosition(&camPos);
		if (!Weapon_IsTypeMelee(weapon) && !bTargetting) {
			if (ScriptMath_Distance3D(testedPedPos.x, testedPedPos.y, testedPedPos.z, camPos.x, camPos.y, camPos.z) < 10.0f) {
				CVector vTestedPos = { testedPedPos.x, testedPedPos.y, testedPedPos.z + 0.4f };
				CVector vScreenPos;
				float w, h;
				// Project the tested ped onto the screen with the C sprite operation
				if (Sprite_CalcScreenCoors(Sprite_VectorRef(&vTestedPos.x, &vTestedPos.y, &vTestedPos.z), Sprite_VectorOut(&vScreenPos.x, &vScreenPos.y, &vScreenPos.z), &w, &h, false)) {
					float crosshairX = Camera_Get3rdPersonCHairMultX() * RsGlobal.maximumWidth;
					float crosshairY = Camera_Get3rdPersonCHairMultY() * RsGlobal.maximumHeight;
					float dx = vScreenPos.x - crosshairX;
					float dy = vScreenPos.y - crosshairY;
					float fScreenDistance = Sqrt(dx*dx + dy*dy);
					if (SCREEN_STRETCH_X(0.45f) > fScreenDistance / w) {
						CColPoint point;
						CEntity* entity;
						// Check the line of sight from just ahead of the camera
						Camera_GetForward(&camFwd);
						CVector lineStart = { camPos.x + 2.0f * camFwd.x, camPos.y + 2.0f * camFwd.y, camPos.z + 2.0f * camFwd.z };
						if (!World_ProcessLineOfSightP(&lineStart,
							&vTestedPos, &point, &entity, true, true, true, true, true, false, false, false) ||
							entity == (CEntity*)pTestedPed) {
							nCounter += 2;
							if (nCounter > 20) {
								bTargetting = true;
								nCounter = 20;
							}
						}
					}
				}
			}
		}
		UpdateCompareFlag(bTargetting);
		return 0;
	}
	/*
	case COMMAND_IS_PLAYER_TARGETTING_OBJECT:
	{
		CollectParameters(pIp, 2);
		CPlayerPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
				// Access raw storage through the C store or pool API
		CObject* pTestedObject = ((CObject*)CPool_GetAt(CPools::GetObjectPool(), ScriptParams[1]));
				script_assert(pTestedObject);
		CEntity* pTarget = PED(pPed)->m_pPointGunAt;
		UpdateCompareFlag(pTarget && pTarget->IsObject() && pTarget == pTestedObject);
		return 0;
	}
	*/
	case COMMAND_TERMINATE_ALL_SCRIPTS_WITH_THIS_NAME:
	{
		ReadTextLabelFromScript(pIp, tmp);
		for (int i = 0; i < KEY_LENGTH_IN_SCRIPT; i++)
			tmp[i] = tolower(tmp[i]);
		*pIp += 8;
		CRunningScript* pScript = TheScripts_pActiveScripts;
		while (pScript) {
			CRunningScript* pNext = ((CRunningScriptData*)pScript)->next;
			if (strcmp(((CRunningScriptData*)pScript)->m_abScriptName, tmp) == 0) {
				RunningScript_RemoveScriptFromList(pScript, &TheScripts_pActiveScripts);
				RunningScript_AddScriptToList(pScript, &TheScripts_pIdleScripts);
			}
			pScript = pNext;
		}
		return 0;
	}
	case COMMAND_DISPLAY_TEXT_WITH_NUMBER:
	{
		CollectParameters(pIp, 2);
		wchar* text = GetTextByKeyFromScript(pIp);
		TheScripts_IntroTextLines[TheScripts_NumberOfIntroTextLinesThisFrame].m_fAtX = PARAMF(0);
		TheScripts_IntroTextLines[TheScripts_NumberOfIntroTextLinesThisFrame].m_fAtY = PARAMF(1);
		CollectParameters(pIp, 1);
		Messages_InsertNumberInString(text, ScriptParams[0], -1, -1, -1, -1, -1,
			TheScripts_IntroTextLines[TheScripts_NumberOfIntroTextLinesThisFrame++].m_Text);
		return 0;
	}
	case COMMAND_DISPLAY_TEXT_WITH_2_NUMBERS:
	{
		CollectParameters(pIp, 2);
		wchar* text = GetTextByKeyFromScript(pIp);
		TheScripts_IntroTextLines[TheScripts_NumberOfIntroTextLinesThisFrame].m_fAtX = PARAMF(0);
		TheScripts_IntroTextLines[TheScripts_NumberOfIntroTextLinesThisFrame].m_fAtY = PARAMF(1);
		CollectParameters(pIp, 2);
		Messages_InsertNumberInString(text, ScriptParams[0], ScriptParams[1], -1, -1, -1, -1,
			TheScripts_IntroTextLines[TheScripts_NumberOfIntroTextLinesThisFrame++].m_Text);
		return 0;
	}
	case COMMAND_FAIL_CURRENT_MISSION:
		TheScripts_FailCurrentMission = 2;
#ifdef MISSION_REPLAY
		MissionSkipLevel = 0;
#endif
		return 0;
	case COMMAND_GET_CLOSEST_OBJECT_OF_TYPE:
	{
		return 0;
/*
		CollectParameters(pIp, 5);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
		float range = PARAMF(3);
		int mi = ScriptParams[4] < 0 ? CTheScripts::UsedObjectArray[-ScriptParams[4]].index : ScriptParams[4];
		int16 total;
		CEntity* apEntities[16];
		CWorld::FindObjectsOfTypeInRange(mi, pos, range, true, &total, 16, apEntities, false, false, false, true, true);
		CEntity* pClosestEntity = nil;
		float min_dist = 2.0f * range;
		for (int i = 0; i < total; i++) {
			float dist = ScriptMath_Distance3D(apEntities[i]->GetPosition().x, apEntities[i]->GetPosition().y, apEntities[i]->GetPosition().z, pos.x, pos.y, pos.z);
			if (dist < min_dist) {
				min_dist = dist;
				pClosestEntity = apEntities[i];
			}
		}
		if (pClosestEntity && pClosestEntity->IsDummy()) {
			CPopulation::ConvertToRealObject((CDummyObject*)pClosestEntity);
			CWorld::FindObjectsOfTypeInRange(mi, pos, range, true, &total, 16, apEntities, false, false, false, true, true);
			pClosestEntity = nil;
			float min_dist = 2.0f * range;
			for (int i = 0; i < total; i++) {
				float dist = ScriptMath_Distance3D(apEntities[i]->GetPosition().x, apEntities[i]->GetPosition().y, apEntities[i]->GetPosition().z, pos.x, pos.y, pos.z);
				if (dist < min_dist) {
					min_dist = dist;
					pClosestEntity = apEntities[i];
				}
			}
			if (pClosestEntity->IsDummy())
				pClosestEntity = nil;
		}
		if (pClosestEntity) {
			script_assert(pClosestEntity->IsObject());
			CObject* pObject = (CObject*)pClosestEntity;
			pObject->ObjectCreatedBy = MISSION_OBJECT;
						// Access raw storage through the C store or pool API
			ScriptParams[0] = CPool_GetIndex(CPools::GetObjectPool(), pObject);
					} else {
			ScriptParams[0] = -1;
		}
		StoreParameters(pIp, 1);
		return 0;
*/
	}
	/*
	case COMMAND_PLACE_OBJECT_RELATIVE_TO_OBJECT:
	{
		CollectParameters(pIp, 5);
				// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(CPools::GetObjectPool(), ScriptParams[0]));
				script_assert(pObject);
				// Access raw storage through the C store or pool API
		CObject* pTarget = ((CObject*)CPool_GetAt(CPools::GetObjectPool(), ScriptParams[1]));
				script_assert(pTarget);
		CVector offset = PARAMV(2);
		CPhysical::PlacePhysicalRelativeToOtherPhysical(pTarget, pObject, offset);
		return 0;
	}
	*/
	case COMMAND_SET_ALL_OCCUPANTS_OF_CAR_LEAVE_CAR:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		CarAI_TellOccupantsToLeaveCar(pVehicle);
		return 0;
	}
	case COMMAND_SET_INTERPOLATION_PARAMETERS:
		CollectParameters(pIp, 2);
		Camera_SetParametersForScriptInterpolation(PARAMF(0), 100.0f - PARAMF(0), ScriptParams[1]);
		return 0;
	/*
	case COMMAND_GET_CLOSEST_CAR_NODE_WITH_HEADING_TOWARDS_POINT:
	{
		CollectParameters(pIp, 5);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
		float destX = PARAMF(3);
		float destY = PARAMF(4);
		int32 nid = ThePaths.FindNodeClosestToCoors(pos, 0, 999999.9f, true, true);
		CPathNode* pNode = &ThePaths.m_pathNodes[nid];
		PARAMV(0) = EntityPos(pNode);
		PARAMF(3) = ThePaths.FindNodeOrientationForCarPlacementFacingDestination(nid, destX, destY, true);
		StoreParameters(pIp, 4);
		return 0;
	}
	case COMMAND_GET_CLOSEST_CAR_NODE_WITH_HEADING_AWAY_POINT:
	{
		CollectParameters(pIp, 5);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
		float destX = PARAMF(3);
		float destY = PARAMF(4);
		int32 nid = ThePaths.FindNodeClosestToCoors(pos, 0, 999999.9f, true, true);
		CPathNode* pNode = &ThePaths.m_pathNodes[nid];
		PARAMV(0) = EntityPos(pNode);
		PARAMF(3) = ThePaths.FindNodeOrientationForCarPlacementFacingDestination(nid, destX, destY, false);
		StoreParameters(pIp, 4);
		return 0;
	}
	*/
	case COMMAND_GET_DEBUG_CAMERA_POINT_AT:
	{
		CVector source, front;
		Camera_GetDebugCamSourceFront(&source, &front);
		PARAMF(0) = source.x + front.x;
		PARAMF(1) = source.y + front.y;
		PARAMF(2) = source.z + front.z;
		StoreParameters(pIp, 3);
	}
		return 0;
	case COMMAND_ATTACH_CHAR_TO_CAR:
	{
		CollectParameters(pIp, 8);
				// Access raw storage through the C store or pool API
		CPed *pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		CVehicle *pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[1]));
				Ped_AttachPedToEntity(pPed, (CEntity*)pVehicle, &PARAMV(2), ScriptParams[5], DEGTORAD(PARAMF(6)), ScriptParams[7]);
		return 0;
	}
	case COMMAND_DETACH_CHAR_FROM_CAR:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed *pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				if (pPed && PED(pPed)->m_attachedTo)
			Ped_DettachPedFromEntity(pPed);
		return 0;
	}
	case COMMAND_SET_CAR_CHANGE_LANE: // for some reason changed in SA
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		VEH(pVehicle)->AutoPilot.m_bStayInFastLane = !ScriptParams[1];
		return 0;
	}
	case COMMAND_CLEAR_CHAR_LAST_WEAPON_DAMAGE:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				if (pPed)
			PED(pPed)->m_lastWepDam = -1;
		else
			debug("CLEAR_CHAR_LAST_WEAPON_DAMAGE - Character doesn't exist\n");
		return 0;
	}
	case COMMAND_CLEAR_CAR_LAST_WEAPON_DAMAGE:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				if (pVehicle)
			VEH(pVehicle)->m_nLastWeaponDamage = -1;
		else
			debug("CLEAR_CAR_LAST_WEAPON_DAMAGE - Vehicle doesn't exist\n");
		return 0;
	}
	case COMMAND_GET_RANDOM_COP_IN_AREA:
	{
		CollectParameters(pIp, 9);
		int ped_handle = -1;
		CVector pos;
		PlayerInfo_GetPlayerCoors(&pos);
		float x1 = PARAMF(0);
		float y1 = PARAMF(1);
		float x2 = PARAMF(2);
		float y2 = PARAMF(3);
				// Access raw storage through the C store or pool API
		int i = CPool_GetSize(Pools_GetPedPool());
				while (--i && ped_handle == -1) {
						// Access raw storage through the C store or pool API
			CPed* pPed = ((CPed*)CPool_GetSlot(Pools_GetPedPool(), i));
						if (!pPed)
				continue;
						// Access raw storage through the C store or pool API
			if (TheScripts_LastRandomPedId == CPool_GetIndex(Pools_GetPedPool(), pPed))
							continue;
			if (PED(pPed)->m_nPedType != PEDTYPE_COP)
				continue;
			if (!RunningScript_ThisIsAValidRandomCop(self, ENT(pPed)->m_modelIndex, ScriptParams[4], ScriptParams[5], ScriptParams[6], ScriptParams[7], ScriptParams[8]))
				continue;
			if (PED(pPed)->CharCreatedBy != RANDOM_CHAR)
				continue;
			if (!Ped_IsPedInControl((CEntity*)pPed) && PED(pPed)->m_nPedState != PED_DRIVING && PED(pPed)->m_nPedState != PED_ABSEIL)
				continue;
			if (ENT(pPed)->bRemoveFromWorld)
				continue;
			if (PED(pPed)->bFadeOut)
				continue;
			if (PED(pPed)->bIsLeader || PED(pPed)->m_leader)
				continue;
			if (!Placeable_IsWithinArea2D(Entity_GetPlaceable((CEntity*)pPed), x1, y1, x2, y2))
				continue;
			if (pos.z - COP_PED_FIND_Z_OFFSET > EntityPos(pPed).z)
				continue;
			if (pos.z + COP_PED_FIND_Z_OFFSET < EntityPos(pPed).z)
				continue;
						// Access raw storage through the C store or pool API
			ped_handle = CPool_GetIndex(Pools_GetPedPool(), pPed);
						TheScripts_LastRandomPedId = ped_handle;
			PED(pPed)->CharCreatedBy = MISSION_CHAR;
			PED(pPed)->bRespondsToThreats = false;
			++Population_nTotalMissionPeds; // rouz edit (ChatGPT)
			if (SCR->m_bIsMissionScript)
				TheScripts_MissionCleanUpAddEntityToList(ped_handle, CLEANUP_CHAR);
		}
		ScriptParams[0] = ped_handle;
		StoreParameters(pIp, 1);
		return 0;
	}
	/*
	case COMMAND_GET_RANDOM_COP_IN_ZONE:
	{
		char zone[KEY_LENGTH_IN_SCRIPT];
		strncpy(zone, (const char*)&CTheScripts::ScriptSpace[*pIp], KEY_LENGTH_IN_SCRIPT);
		int nZone = Zones_FindZoneByLabelAndReturnIndex(zone, ZONE_DEFAULT);
		if (nZone != -1)
			*pIp += KEY_LENGTH_IN_SCRIPT;
		CZone* pZone = Zones_GetNavigationZone(nZone);
		int ped_handle = -1;
		CVector pos = FindPlayerCoors();
				// Access raw storage through the C store or pool API
		int i = CPool_GetSize(CPools::GetPedPool());
				while (--i && ped_handle == -1) {
						// Access raw storage through the C store or pool API
			CPed* pPed = ((CPed*)CPool_GetSlot(CPools::GetPedPool(), i));
						if (!pPed)
				continue;
						// Access raw storage through the C store or pool API
			if (CTheScripts::LastRandomPedId == CPool_GetIndex(CPools::GetPedPool(), pPed))
							continue;
			if (PED(pPed)->m_nPedType != PEDTYPE_COP)
				continue;
			if (PED(pPed)->CharCreatedBy != RANDOM_CHAR)
				continue;
			if (!Ped_IsPedInControl((CEntity*)pPed) && PED(pPed)->m_nPedState != PED_DRIVING)
				continue;
			if (ENT(pPed)->bRemoveFromWorld)
				continue;
			if (PED(pPed)->bFadeOut)
				continue;
			if (PED(pPed)->bIsLeader || PED(pPed)->m_leader)
				continue;
			if (!Zones_PointLiesWithinZone(ZonesPosition_FromVector(*(&EntityPos(pPed))), pZone))
				continue;
			if (pos.z - COP_PED_FIND_Z_OFFSET > EntityPos(pPed).z)
				continue;
			if (pos.z + COP_PED_FIND_Z_OFFSET < EntityPos(pPed).z)
				continue;
						// Access raw storage through the C store or pool API
			ped_handle = CPool_GetIndex(CPools::GetPedPool(), pPed);
						CTheScripts::LastRandomPedId = ped_handle;
			PED(pPed)->CharCreatedBy = MISSION_CHAR;
			PED(pPed)->bRespondsToThreats = false;
			++Population_nTotalMissionPeds; // rouz edit (ChatGPT)
			if (SCR->m_bIsMissionScript)
				CTheScripts::MissionCleanUp.AddEntityToList(ped_handle, CLEANUP_CHAR);
		}
		ScriptParams[0] = ped_handle;
		StoreParameters(pIp, 1);
		return 0;
	}
	*/
	case COMMAND_SET_CHAR_OBJ_FLEE_CAR:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[1]));
				script_assert(pVehicle);
		PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjectiveEntity(pPed, OBJECTIVE_FLEE_CAR, pVehicle);
		return 0;
	}
	case COMMAND_GET_DRIVER_OF_CAR:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		CPed* pDriver = VEH(pVehicle)->pDriver;
		if (pDriver)
						// Access raw storage through the C store or pool API
			ScriptParams[0] = CPool_GetIndex(Pools_GetPedPool(), pDriver);
					else
			ScriptParams[0] = -1;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_GET_NUMBER_OF_FOLLOWERS:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pLeader = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pLeader);
		int total = 0;
				// Access raw storage through the C store or pool API
		int i = CPool_GetSize(Pools_GetPedPool());
				while (--i) {
						// Access raw storage through the C store or pool API
			CPed* pPed = ((CPed*)CPool_GetSlot(Pools_GetPedPool(), i));
						if (!pPed)
				continue;
			if (PED(pPed)->m_leader == pLeader)
				total++;
		}
		ScriptParams[0] = total;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_GIVE_REMOTE_CONTROLLED_MODEL_TO_PLAYER:
	{
		CollectParameters(pIp, 6);
		CVector pos = PARAMV(1);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		Remote_GivePlayerRemoteControlledCar(pos.x, pos.y, pos.z, DEGTORAD(PARAMF(4)), ScriptParams[5]); // rouz edit (ChatGPT)
		return 0;
	}
	case COMMAND_GET_CURRENT_PLAYER_WEAPON:
	{
		CollectParameters(pIp, 1);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		ScriptParams[0] = PED(pPed)->m_weapons[PED(pPed)->m_currentWeapon].m_eWeaponType;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_GET_CURRENT_CHAR_WEAPON:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		ScriptParams[0] = PED(pPed)->m_weapons[PED(pPed)->m_currentWeapon].m_eWeaponType;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_LOCATE_CHAR_ANY_MEANS_OBJECT_2D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_OBJECT_2D:
	case COMMAND_LOCATE_CHAR_IN_CAR_OBJECT_2D:
	case COMMAND_LOCATE_CHAR_ANY_MEANS_OBJECT_3D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_OBJECT_3D:
	case COMMAND_LOCATE_CHAR_IN_CAR_OBJECT_3D:
		RunningScript_LocateCharObjectCommand(self, command, pIp);
		return 0;
	case COMMAND_SET_CAR_TEMP_ACTION:
	{
		CollectParameters(pIp, 3);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		VEH(pVehicle)->AutoPilot.m_nTempAction = (uint8)ScriptParams[1];
		VEH(pVehicle)->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + ScriptParams[2];
		return 0;
	}
	/*
	case COMMAND_SET_CAR_HANDBRAKE_TURN_RIGHT:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_HANDBRAKETURNRIGHT;
		VEH(pVehicle)->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + ScriptParams[1];
		return 0;
	}
	case COMMAND_SET_CAR_HANDBRAKE_STOP:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		VEH(pVehicle)->AutoPilot.m_nTempAction = TEMPACT_HANDBRAKESTRAIGHT;
		VEH(pVehicle)->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + ScriptParams[1];
		return 0;
	}
	*/
	case COMMAND_IS_CHAR_ON_ANY_BIKE:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		UpdateCompareFlag(PED(pPed)->bInVehicle&& Vehicle_GetAppearanceOf(PED(pPed)->m_pMyVehicle) == VEHICLE_APPEARANCE_BIKE);
		return 0;
	}
	/*
	case COMMAND_LOCATE_SNIPER_BULLET_2D:
	case COMMAND_LOCATE_SNIPER_BULLET_3D:
		LocateSniperBulletCommand(command, pIp);
		return 0;
	*/
	case COMMAND_GET_NUMBER_OF_SEATS_IN_MODEL:
		CollectParameters(pIp, 1);
		ScriptParams[0] = VehicleModelInfo_GetMaximumNumberOfPassengersFromNumberOfDoors(ScriptParams[0]) + 1;
		StoreParameters(pIp, 1);
		return 0;
	case COMMAND_IS_PLAYER_ON_ANY_BIKE:
	{
		CollectParameters(pIp, 1);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		UpdateCompareFlag(PED(pPed)->bInVehicle && Vehicle_GetAppearanceOf(PED(pPed)->m_pMyVehicle) == VEHICLE_APPEARANCE_BIKE);
		return 0;
	}
	/*
	case COMMAND_IS_CHAR_LYING_DOWN:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		UpdateCompareFlag(PED(pPed)->bFallenDown);
		return 0;
	}
	*/
	case COMMAND_CAN_CHAR_SEE_DEAD_CHAR:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		int pedtype = ScriptParams[1];
		bool can = false;
		for (int i = 0; i < PED(pPed)->m_numNearPeds; i++) {
			CPed* pTestPed = PED(pPed)->m_nearPeds[i];
			if (PED(pTestPed)->m_fHealth <= 0.0f && PED(pTestPed)->m_nPedType == pedtype && Ped_OurPedCanSeeThisOne(pPed, (CEntity*)pTestPed, false))
				can = true;
		}
		UpdateCompareFlag(can);
		return 0;
	}
	case COMMAND_SET_ENTER_CAR_RANGE_MULTIPLIER:
		CollectParameters(pIp, 1);
		*Ped_GetEnterCarRangeMultiplierPtr() = PARAMF(0);
		return 0;
	case COMMAND_SET_THREAT_REACTION_RANGE_MULTIPLIER:
		CollectParameters(pIp, 1);
		*Ped_GetThreatReactionRangeMultiplierPtr() = PARAMF(0);
		return 0;
	case COMMAND_SET_CHAR_CEASE_ATTACK_TIMER:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		PED(pPed)->m_ceaseAttackTimer = ScriptParams[1];
		return 0;
	}
	case COMMAND_GET_REMOTE_CONTROLLED_CAR:
	{
		CollectParameters(pIp, 1);
		CVehicle* pVehicle = World_Players[ScriptParams[0]].m_pRemoteVehicle;
		if (pVehicle)
						// Access raw storage through the C store or pool API
			ScriptParams[0] = CPool_GetIndex(Pools_GetVehiclePool(), pVehicle);
					else
			ScriptParams[0] = -1;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_IS_PC_VERSION:
		UpdateCompareFlag(true);
		return 0;
	//case COMMAND_REPLAY:
	//case COMMAND_IS_REPLAY_PLAYING:
	case COMMAND_IS_MODEL_AVAILABLE:
		CollectParameters(pIp, 1);
		UpdateCompareFlag(ModelRegistry_Get(ScriptParams[0]) != nil);
		return 0;
	case COMMAND_SHUT_CHAR_UP:
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		DMAudio_SetPedTalkingStatus(((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0])), ScriptParams[1] == 0);
				return 0;
	case COMMAND_SET_ENABLE_RC_DETONATE:
		CollectParameters(pIp, 1);
		*Vehicle_GetDisableRemoteDetonationPtr() = !ScriptParams[0];
		return 0;
	case COMMAND_SET_CAR_RANDOM_ROUTE_SEED:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		VEH(pVehicle)->m_nRouteSeed = ScriptParams[1];
		return 0;
	}
	case COMMAND_IS_ANY_PICKUP_AT_COORDS:
	{
		CollectParameters(pIp, 3);
		CVector pos = PARAMV(0);
		UpdateCompareFlag(Pickups_TestForPickupsInBubble(pos, 0.5f));
		return 0;
	}
	case COMMAND_GET_FIRST_PICKUP_COORDS:
	case COMMAND_GET_NEXT_PICKUP_COORDS:
	case COMMAND_REMOVE_ALL_CHAR_WEAPONS:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		Ped_ClearWeapons(pPed);
		return 0;
	}
	case COMMAND_HAS_PLAYER_GOT_WEAPON:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		bool bFound = false;
		for (int i = 0; i < TOTAL_WEAPON_SLOTS; i++) {
			if (PED(pPed)->m_weapons[i].m_eWeaponType == ScriptParams[1]) {
				bFound = true;
				break;
			}
		}
		UpdateCompareFlag(bFound);
		return 0;
	}
	//case COMMAND_HAS_CHAR_GOT_WEAPON:
	//case COMMAND_IS_PLAYER_FACING_CHAR:
	case COMMAND_SET_TANK_DETONATE_CARS:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle && VEH(pVehicle)->m_vehType == VEHICLE_TYPE_CAR);
		AUTO(pVehicle)->bTankDetonateCars = ScriptParams[1];
		return 0;
	}
	case COMMAND_GET_POSITION_OF_ANALOGUE_STICKS:
	{
		CollectParameters(pIp, 1);
		CPad* pPad = Pad_GetPad(ScriptParams[0]);
		Pad_GetNewStickStates(pPad, &ScriptParams[0], &ScriptParams[1], &ScriptParams[2], &ScriptParams[3]);
		StoreParameters(pIp, 4);
		return 0;
	}
	case COMMAND_IS_CAR_ON_FIRE:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		bool bOnFire = false;
		if (VEH(pVehicle)->m_pCarFire)
			bOnFire = true;
		if (VEH(pVehicle)->m_vehType == VEHICLE_TYPE_CAR && Damage_GetEngineStatus(&AUTO(pVehicle)->Damage) >= ENGINE_STATUS_ON_FIRE)
			bOnFire = true;
		if (VEH(pVehicle)->m_fHealth < 250.0f)
			bOnFire = true;
		UpdateCompareFlag(bOnFire);
		return 0;
	}
	case COMMAND_IS_CAR_TYRE_BURST:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		bool bIsBurst = false;
		if (VEH(pVehicle)->m_vehType == VEHICLE_TYPE_BIKE) {
			CBikeData* pBike = BIKE(pVehicle); // rouz edit (Claude)
			if (ScriptParams[1] == 4) {
				for (int i = 0; i < 2; i++) {
					if (pBike->m_wheelStatus[i] == WHEEL_STATUS_BURST)
						bIsBurst = true;
				}
			}
			else {
				if (ScriptParams[1] == 2)
					ScriptParams[1] = 0;
				if (ScriptParams[1] == 3)
					ScriptParams[1] = 1;
				bIsBurst = pBike->m_wheelStatus[ScriptParams[1]] == WHEEL_STATUS_BURST;
			}
		}
		else {
			CAutomobileData* pCar = AUTO(pVehicle);
			if (ScriptParams[1] == 4) {
				for (int i = 0; i < 4; i++) {
					if (Damage_GetWheelStatus(&pCar->Damage, i) == WHEEL_STATUS_BURST)
						bIsBurst = true;
				}
			}
			else
				bIsBurst = Damage_GetWheelStatus(&pCar->Damage, ScriptParams[1] == WHEEL_STATUS_BURST);
		}
		UpdateCompareFlag(bIsBurst);
		return 0;
	}
	//case COMMAND_SET_CAR_DRIVE_STRAIGHT_AHEAD:
	//case COMMAND_SET_CAR_WAIT:
	//case COMMAND_IS_PLAYER_STANDING_ON_A_VEHICLE:
	//case COMMAND_IS_PLAYER_FOOT_DOWN:
	//case COMMAND_IS_CHAR_FOOT_DOWN:
	case COMMAND_INITIALISE_OBJECT_PATH: {
		CollectParameters(pIp, 2);
		int32 counter = 0;
		// Enter the C scripted-path operation at the original call point
		while (counter < 3 && ScriptPaths_aArray[counter].m_state != SCRIPT_PATH_DISABLED) {
			counter++;
		}
		// Enter the C scripted-path operation at the original call point
		ScriptPath_InitialiseOne(&ScriptPaths_aArray[counter],ScriptParams[0], PARAMF(1));
		ScriptParams[0] = counter;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_START_OBJECT_ON_PATH:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CObject *pObj = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
				assert(pObj);
		// Enter the C scripted-path operation at the original call point
		ScriptPath_SetObjectToControl(&ScriptPaths_aArray[ScriptParams[1]],pObj);
		return 0;
	}
	case COMMAND_SET_OBJECT_PATH_SPEED:
	{
		CollectParameters(pIp, 2);
		// Enter the C scripted-path operation at the original call point
		ScriptPaths_aArray[ScriptParams[0]].m_fSpeed = PARAMF(1);
		return 0;
	}
	case COMMAND_SET_OBJECT_PATH_POSITION:
	{
		CollectParameters(pIp, 2);
		// Enter the C scripted-path operation at the original call point
		ScriptPaths_aArray[ScriptParams[0]].m_fPosition = PARAMF(1);
		return 0;
	}
	//case COMMAND_GET_OBJECT_DISTANCE_ALONG_PATH:
	case COMMAND_CLEAR_OBJECT_PATH:
	{
		CollectParameters(pIp, 1);
		// Enter the C scripted-path operation at the original call point
		ScriptPath_Clear(&ScriptPaths_aArray[ScriptParams[0]]);
		return 0;
	}
	case COMMAND_HELI_GOTO_COORDS:
	{
		CollectParameters(pIp, 5);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle && Vehicle_GetAppearanceOf(pVehicle) == VEHICLE_APPEARANCE_HELI);
		Automobile_TellHeliToGoToCoors((CAutomobileStruct*)pVehicle, PARAMF(1), PARAMF(2), PARAMF(3), ScriptParams[4]);
		return 0;
	}
	case COMMAND_IS_INT_VAR_EQUAL_TO_CONSTANT:
	{
		int32* ptr = GetPointerToScriptVariable(pIp, VAR_GLOBAL);
		CollectParameters(pIp, 1);
		UpdateCompareFlag(*ptr == ScriptParams[0]);
		return 0;
	}
	case COMMAND_IS_INT_LVAR_EQUAL_TO_CONSTANT:
	{
		int32* ptr = GetPointerToScriptVariable(pIp, VAR_LOCAL);
		CollectParameters(pIp, 1);
		UpdateCompareFlag(*ptr == ScriptParams[0]);
		return 0;
	}
	case COMMAND_GET_DEAD_CHAR_PICKUP_COORDS:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed *pTarget = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				CVector pos;
		Ped_CreateDeadPedPickupCoors(pTarget, &pos.x, &pos.y, &pos.z);
		PARAMV(0) = pos;
		StoreParameters(pIp, 3);
		return 0;
	}
	case COMMAND_CREATE_PROTECTION_PICKUP:
	{
		CollectParameters(pIp, 5);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y) + PICKUP_PLACEMENT_OFFSET;
		Pickups_GetActualPickupIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
		ScriptParams[0] = Pickups_GenerateNewOneEx(pos, MI_PICKUP_REVENUE, PICKUP_ASSET_REVENUE, ScriptParams[3], ScriptParams[4], false, nil);
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_IS_CHAR_IN_ANY_BOAT:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		UpdateCompareFlag(PED(pPed)->bInVehicle && Vehicle_GetAppearanceOf(PED(pPed)->m_pMyVehicle) == VEHICLE_APPEARANCE_BOAT);
		return 0;
	}
	case COMMAND_IS_PLAYER_IN_ANY_BOAT:
	{
		CollectParameters(pIp, 1);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		UpdateCompareFlag(PED(pPed)->bInVehicle && Vehicle_GetAppearanceOf(PED(pPed)->m_pMyVehicle) == VEHICLE_APPEARANCE_BOAT);
		return 0;
	}
	case COMMAND_IS_CHAR_IN_ANY_HELI:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		UpdateCompareFlag(PED(pPed)->bInVehicle && Vehicle_GetAppearanceOf(PED(pPed)->m_pMyVehicle) == VEHICLE_APPEARANCE_HELI);
		return 0;
	}
	case COMMAND_IS_PLAYER_IN_ANY_HELI:
	{
		CollectParameters(pIp, 1);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		UpdateCompareFlag(PED(pPed)->bInVehicle && Vehicle_GetAppearanceOf(PED(pPed)->m_pMyVehicle) == VEHICLE_APPEARANCE_HELI);
		return 0;
	}
	case COMMAND_IS_CHAR_IN_ANY_PLANE:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		UpdateCompareFlag(PED(pPed)->bInVehicle && Vehicle_GetAppearanceOf(PED(pPed)->m_pMyVehicle) == VEHICLE_APPEARANCE_PLANE);
		return 0;
	}
	case COMMAND_IS_PLAYER_IN_ANY_PLANE:
	{
		CollectParameters(pIp, 1);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		UpdateCompareFlag(PED(pPed)->bInVehicle && Vehicle_GetAppearanceOf(PED(pPed)->m_pMyVehicle) == VEHICLE_APPEARANCE_HELI);
		return 0;
	}
	case COMMAND_IS_CHAR_IN_WATER:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				UpdateCompareFlag(pPed && PHYS(pPed)->bIsInWater);
		return 0;
	}
	case COMMAND_SET_VAR_INT_TO_CONSTANT:
	{
		int32* ptr = GetPointerToScriptVariable(pIp, VAR_GLOBAL);
		CollectParameters(pIp, 1);
		*ptr = ScriptParams[0];
		return 0;
	}
	case COMMAND_SET_LVAR_INT_TO_CONSTANT:
	{
		int32* ptr = GetPointerToScriptVariable(pIp, VAR_LOCAL);
		CollectParameters(pIp, 1);
		*ptr = ScriptParams[0];
		return 0;
	}
	default:
		script_assert(0);
	}
	return -1;
}

//- rouz edit (Claude)
