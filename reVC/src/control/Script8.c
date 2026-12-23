//+ rouz edit (Claude)
// Script commands 1400 to 1499, in C
#include "common.h"

#include "Script.h"
#include "ScriptCommands.h"

#include "DMAudio.h"
#include "GameLogic.h"
#include "Garages.h"
#include "General.h"
#include "Hud.h"
#include "Pad.h"
#include "Camera.h"
#include "CivilianPed.h"
#include "PedAttractorMath.h"
#include "Frontend.h"
#include "TextLanguages.h"
#ifdef MISSION_REPLAY
#include "GenericGameStorage.h"
#endif
#include "Population.h"
#include "Pools.h"
#include "AnimManager.h"
#include "RpAnimBlend.h"
#include "Stats.h"
#include "VisibilityPlugins.h"
#include "Wanted.h"
#include "WaterLevel.h"
#include "Weapon.h"
#include "World.h"
#include "Zones.h"
#include "CarCtrl.h"
#include "Gangs.h"
#include "PlayerInfo.h"
#include "PlayerPed.h"
#include "Ped.h"
#include "Vehicle.h"
#include "Object.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "EntityLogic.h"
#include "Physical.h"
#include "Placeable.h"
#include "Timer.h"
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

// The RenderWare object of an entity as a clump, as CEntity::GetClump
#define CLUMP(e) ((void*)ENT(e)->m_rwObject)

// Whether an entity lies within a 2D area, as CPlaceable::IsWithinArea
static bool
IsWithinArea(void *e, float x1, float y1, float x2, float y2)
{
	return Placeable_IsWithinArea2D(Entity_GetPlaceable((CEntity*)e), x1, y1, x2, y2);
}

// Sets whether a collision load is required for a script entity, as both car and char flag commands do
static void
SetLoadCollisionFlag(CRunningScript *self, CEntity *e, bool load)
{
	CEntityData *ed = ENT(e);
	if (load) {
		PHYS(e)->bDontLoadCollision = false;
		if (SCR->m_bMissionFlag) {
			World_Remove(e);
			ed->bIsStaticWaitingForCollision = true;
			World_Add(e);
		}
	}
	else {
		PHYS(e)->bDontLoadCollision = true;
		if (ed->bIsStaticWaitingForCollision) {
			ed->bIsStaticWaitingForCollision = false;
			if (!Entity_GetIsStatic(ed))
				Physical_AddToMovingListImpl(e);
		}
	}
}

// Wakes a static object up so it moves again
static void
WakeObject(CObject *pObject)
{
	if (ENT(pObject)->bIsStatic) {
		ENT(pObject)->bIsStatic = false;
		Physical_AddToMovingListImpl((CEntity*)pObject);
	}
}

static float
VecMag(const CVector *v)
{
	return Sqrt(v->x*v->x + v->y*v->y + v->z*v->z);
}

static void
VecNormalise(CVector *v)
{
	float m = VecMag(v);
	if (m > 0.0f) {
		float inv = 1.0f / m;
		v->x *= inv; v->y *= inv; v->z *= inv;
	} else
		v->x = 1.0f;
}

static CVector
VecCross(CVector a, CVector b)
{
	CVector r = { a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x };
	return r;
}

int8
RunningScript_ProcessCommands1400To1499(CRunningScript *self, int32 command)
{
	uint32 *pIp = &SCR->m_nIp;
	switch (command) {
	case COMMAND_REGISTER_VIGILANTE_LEVEL:
		CollectParameters(pIp, 1);
		Stats_RegisterLevelVigilanteMission(ScriptParams[0]);
		return 0;
	case COMMAND_CLEAR_ALL_CHAR_ANIMS:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		CPedData *pd = PED(pPed);
		if (!pd->bInVehicle) {
			pd->m_pVehicleAnim = nil;
			Ped_RestartNonPartialAnims(pPed);
			RpAnimBlendClumpRemoveAllAssociations(CLUMP(pPed));
			Ped_SetPedState((CEntity*)pPed, PED_IDLE);
			Ped_SetMoveState((CEntity*)pPed, PEDMOVE_STILL);
			pd->m_nLastPedState = PED_NONE;
			Ped_ClearAimFlag(pPed);
			Ped_ClearLookFlag(pPed);
			pd->bIsPointingGunAt = false;
			if (Ped_IsPlayer((CEntity*)pPed))
				PLAYER(pPed)->m_fMoveSpeed = 0.0f;
			else
				pd->m_nStoredMoveState = PEDMOVE_STILL;
			// Use the complete C animation manager at the original call boundary
			AnimManager_AddAnimation(CLUMP(pPed), pd->m_animGroup, ANIM_STD_IDLE);
			pd->bIsPedDieAnimPlaying = false;
		}
		return 0;
	}
	case COMMAND_SET_MAXIMUM_NUMBER_OF_CARS_IN_GARAGE:
		CollectParameters(pIp, 2);
		Garages_SetMaxNumStoredCars(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_WANTED_STARS_ARE_FLASHING:
	{
		CWanted* pWanted = PLAYER(World_Players[World_PlayerInFocus].m_pPed)->m_pWanted;
		UpdateCompareFlag(pWanted->m_nMinWantedLevel - Wanted_GetWantedLevel(pWanted) > 0);
		return 0;
	}
	case COMMAND_SET_ALLOW_HURRICANES:
		CollectParameters(pIp, 1);
		Stats_NoMoreHurricanes = ScriptParams[0];
		return 0;
	case COMMAND_PLAY_ANNOUNCEMENT:
	{
		CollectParameters(pIp, 1);
		DMAudio_PlayRadioAnnouncement(ScriptParams[0] + STREAMED_SOUND_ANNOUNCE_BRIDGE_CLOSED);
		return 0;
	}
	case COMMAND_SET_PLAYER_IS_IN_STADIUM:
	{
		CollectParameters(pIp, 1);
		TheScripts_bPlayerIsInTheStatium = ScriptParams[0];
		return 0;
	}
	case COMMAND_GET_BUS_FARES_COLLECTED_BY_PLAYER:
	{
		CollectParameters(pIp, 1);
		CPlayerInfo* pPlayerInfo = &World_Players[ScriptParams[0]];
		ScriptParams[0] = PLAYER(pPlayerInfo->m_pPed)->m_nLastBusFareCollected;
		PLAYER(pPlayerInfo->m_pPed)->m_nLastBusFareCollected = 0;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_BUY_ICE_CREAM:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[1]));
		script_assert(pVehicle);
		ScriptParams[0] = 0;
		if (PED(pPed)->m_objective == OBJECTIVE_NONE && !PED(pPed)->bHasAlreadyUsedAttractor) {
			const CVector *pedPos = (const CVector*)&MAT(pPed)->px;
			C2dEffect* pEffect = (C2dEffect*)PedAttractorManager_GetEffectForIceCreamVan(pVehicle, pedPos); // has to be casted, because inner methods are const
			if (pEffect) {
				// Compute the effect position from the van's matrix
				CVector effectPos = { pEffect->pos.x, pEffect->pos.y, pEffect->pos.z };
				CVector pos;
				PedAttractor_ComputeEffectPos(MAT(pVehicle)->f, &effectPos.x, &pos.x);
				float dx = pedPos->x - pos.x, dy = pedPos->y - pos.y, dz = pedPos->z - pos.z;
				if (dx*dx + dy*dy + dz*dz < SQR(20.0f)) {
					if (PedAttractorManager_HasEmptySlot(pEffect) && PedAttractorManager_IsApproachable(pEffect, MAT(pVehicle), 0, pPed)) {
						if (PedAttractorManager_RegisterPedWithAttractor(pPed, pEffect, MAT(pVehicle)))
							ScriptParams[0] = 1;
					}
				}
			}
		}
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_DISPLAY_RADAR:
		CollectParameters(pIp, 1);
		Hud_m_HideRadar = ScriptParams[0] == 0;
		return 0;
	case COMMAND_REGISTER_BEST_POSITION:
		CollectParameters(pIp, 2);
		Stats_RegisterBestPosition(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_IS_PLAYER_IN_INFO_ZONE:
	{
		CollectParameters(pIp, 1);
		CPlayerInfo* pPlayerInfo = &World_Players[ScriptParams[0]];
		char key[KEY_LENGTH_IN_SCRIPT];
		memset(key, 0, KEY_LENGTH_IN_SCRIPT);
		strncpy(key, (const char*)&TheScripts_ScriptSpace[*pIp], KEY_LENGTH_IN_SCRIPT);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		CVector pos;
		PlayerInfo_GetPos(pPlayerInfo, &pos);
		ZonesPosition zpos = { pos.x, pos.y, pos.z };
		CZone* infoZone = Zones_FindInformationZoneForPosition(zpos);
		UpdateCompareFlag(strncmp(key, infoZone->name, 8) == 0); // original code doesn't seem to be using strncmp in here and compare 2 ints instead
		return 0;
	}
	case COMMAND_CLEAR_CHAR_ICE_CREAM_PURCHASE:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		if (PED(pPed)->m_attractor)
			PedAttractorManager_DeRegisterPed(pPed, PED(pPed)->m_attractor);
		return 0;
	}
	case COMMAND_IS_IN_CAR_FIRE_BUTTON_PRESSED:
		UpdateCompareFlag(Pad_GetCarGunFired(Pad_GetPad(0)));
		return 0;
	case COMMAND_HAS_CHAR_ATTEMPTED_ATTRACTOR:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		UpdateCompareFlag(PED(pPed)->bHasAlreadyUsedAttractor);
		return 0;
	}
	case COMMAND_SET_LOAD_COLLISION_FOR_CAR_FLAG:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		script_assert(pVehicle);
		SetLoadCollisionFlag(self, (CEntity*)pVehicle, ScriptParams[1] != 0);
		return 0;
	}
	case COMMAND_SET_LOAD_COLLISION_FOR_CHAR_FLAG:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		SetLoadCollisionFlag(self, (CEntity*)pPed, ScriptParams[1] != 0);
		return 0;
	}
	//case COMMAND_SET_LOAD_COLLISION_FOR_OBJECT_FLAG:
	case COMMAND_ADD_BIG_GUN_FLASH:
	{
		CollectParameters(pIp, 6);
		Weapon_AddGunFlashBigGuns((CVector*)&ScriptParams[0], (CVector*)&ScriptParams[3]);
		return 0;
	}
	case COMMAND_HAS_CHAR_BOUGHT_ICE_CREAM:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		UpdateCompareFlag(PED(pPed)->bBoughtIceCream);
		return 0;
	}
	case COMMAND_GET_PROGRESS_PERCENTAGE:
		*(float*)&ScriptParams[0] = Stats_GetPercentageProgress();
		StoreParameters(pIp, 1);
		return 0;
	case COMMAND_SET_SHORTCUT_PICKUP_POINT:
	{
		CollectParameters(pIp, 4);
		GameLogic_AddShortCutPointAfterDeath(*(CVector*)&ScriptParams[0], *(float*)&ScriptParams[3]);
		return 0;
	}
	case COMMAND_SET_SHORTCUT_DROPOFF_POINT_FOR_MISSION:
	{
		CollectParameters(pIp, 4);
		GameLogic_AddShortCutDropOffPointForMission(*(CVector*)&ScriptParams[0], *(float*)&ScriptParams[3]);
		return 0;
	}
	case COMMAND_GET_RANDOM_ICE_CREAM_CUSTOMER_IN_AREA:
	{
		CollectParameters(pIp, 7);
		int ped_handle = -1;
		CVector pos;
		PlayerInfo_GetPlayerCoors(&pos);
		float x1 = *(float*)&ScriptParams[0];
		float y1 = *(float*)&ScriptParams[1];
		float x2 = *(float*)&ScriptParams[2];
		float y2 = *(float*)&ScriptParams[3];
		// Access raw storage through the C store or pool API
		int i = CPool_GetSize(Pools_GetPedPool());
		while (--i && ped_handle == -1) {
			// Access raw storage through the C store or pool API
			CPed* pPed = ((CPed*)CPool_GetSlot(Pools_GetPedPool(), i));
			if (!pPed)
				continue;
			CPedData *pd = PED(pPed);
			// Access raw storage through the C store or pool API
			if (TheScripts_LastRandomPedId == CPool_GetIndex(Pools_GetPedPool(), pPed))
				continue;
			if (pd->CharCreatedBy != RANDOM_CHAR)
				continue;
			if (!Ped_IsPedInControl((CEntity*)pPed))
				continue;
			if (ENT(pPed)->bRemoveFromWorld)
				continue;
			if (pd->bFadeOut)
				continue;
			if (pd->m_nWaitState != WAITSTATE_FALSE)
				continue;
			if (pd->bHasAlreadyUsedAttractor)
				continue;
			if (pd->m_attractor)
				continue;
			if (!RunningScript_ThisIsAValidRandomPed(self, pd->m_nPedType, ScriptParams[4], ScriptParams[5], ScriptParams[6]))
				continue;
			if (pd->bIsLeader || pd->m_leader)
				continue;
			if (!IsWithinArea(pPed, x1, y1, x2, y2))
				continue;
			if (pos.z - PED_FIND_Z_OFFSET > MAT(pPed)->pz)
				continue;
			if (pos.z + PED_FIND_Z_OFFSET < MAT(pPed)->pz)
				continue;
			// Access raw storage through the C store or pool API
			ped_handle = CPool_GetIndex(Pools_GetPedPool(), pPed);
			TheScripts_LastRandomPedId = ped_handle;
			pd->CharCreatedBy = MISSION_CHAR;
			pd->bRespondsToThreats = false;
			++Population_nTotalMissionPeds; // rouz edit (ChatGPT)
			if (SCR->m_bIsMissionScript)
				TheScripts_MissionCleanUpAddEntityToList(ped_handle, CLEANUP_CHAR);
		}
		ScriptParams[0] = ped_handle;
		StoreParameters(pIp, 1);
		return 0;
	}
	//case COMMAND_GET_RANDOM_ICE_CREAM_CUSTOMER_IN_ZONE:
	case COMMAND_UNLOCK_ALL_CAR_DOORS_IN_AREA:
	{
		CollectParameters(pIp, 4);
		// Access raw storage through the C store or pool API
		uint32 i = CPool_GetSize(Pools_GetVehiclePool());
		float infX = *(float*)&ScriptParams[0];
		float infY = *(float*)&ScriptParams[1];
		float supX = *(float*)&ScriptParams[2];
		float supY = *(float*)&ScriptParams[3];
		while (i--) {
			// Access raw storage through the C store or pool API
			CVehicle* pVehicle = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
			if (!pVehicle)
				continue;
			if (IsWithinArea(pVehicle, infX, infY, supX, supY))
				VEH(pVehicle)->m_nDoorLock = CARLOCK_UNLOCKED;
		}
		return 0;
	}
	case COMMAND_SET_GANG_ATTACK_PLAYER_WITH_COPS:
		CollectParameters(pIp, 2);
		Gangs_SetWillAttackPlayerWithCops((ePedType)((int)PEDTYPE_GANG1 + ScriptParams[0]), !!ScriptParams[1]);
		return 0;
	case COMMAND_SET_CHAR_FRIGHTENED_IN_JACKED_CAR:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		PED(pPed)->bHeldHostageInCar = ScriptParams[1];
		return 0;
	}
	case COMMAND_SET_VEHICLE_TO_FADE_IN:
	{
		CollectParameters(pIp, 2);
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		script_assert(pVehicle);
		VisibilityPlugins_SetClumpAlpha(CLUMP(pVehicle), ScriptParams[1]);
		return 0;
	}
	case COMMAND_REGISTER_ODDJOB_MISSION_PASSED:
		++Stats_MissionsPassed;
		Stats_CheckPointReachedSuccessfully();
		TheScripts_LastMissionPassedTime = (*Timer_GetTimeInMilliseconds());
		GameLogic_RemoveShortCutDropOffPointForMission();
		return 0;
	case COMMAND_IS_PLAYER_IN_SHORTCUT_TAXI:
	{
		CollectParameters(pIp, 1);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		UpdateCompareFlag(PED(pPed)->bInVehicle && PED(pPed)->m_pMyVehicle && PED(pPed)->m_pMyVehicle == (CVehicle*)GameLogic_pShortCutTaxi);
		return 0;
	}
	case COMMAND_IS_CHAR_DUCKING:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		script_assert(pPed);
		UpdateCompareFlag(RpAnimBlendClumpGetAssociation(CLUMP(pPed), ANIM_STD_DUCK_DOWN) != nil);
		return 0;
	}
	case COMMAND_CREATE_DUST_EFFECT_FOR_CUTSCENE_HELI:
	{
		CollectParameters(pIp, 3);
		// Access raw storage through the C store or pool API
		CObject* pHeli = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
		bool found = false;
		float waterLevel = -1000.0f;
		CVector pos = *(const CVector*)&MAT(pHeli)->px;
		float radius = *(float*)&ScriptParams[1];
		float ground = World_FindGroundZFor3DCoord(pos.x, pos.y, pos.z, &found);
		if (!WaterLevel_GetWaterLevelXYZ(pos.x, pos.y, pos.z, &waterLevel, false))
			waterLevel = 0.0f;
		if (waterLevel > ground)
			ground = waterLevel;
		if (ScriptParams[2] > 8)
			ScriptParams[2] = 8;
		Vehicle_HeliDustGenerate((CEntity*)pHeli, (pos.z - ground - 1.0f - radius) * 0.3 + radius, ground, ScriptParams[2]);
		return 0;
	}
	case COMMAND_REGISTER_FIRE_LEVEL:
		CollectParameters(pIp, 1);
		Stats_RegisterLevelFireMission(ScriptParams[0]);
		return 0;
	case COMMAND_IS_AUSTRALIAN_GAME:
		UpdateCompareFlag(false); // should we make some check?
		return 0;
	case COMMAND_DISARM_CAR_BOMB:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		if (VEH(pVehicle)->m_bombType != CARBOMB_NONE) {
			VEH(pVehicle)->m_bombType = CARBOMB_NONE;
			VEH(pVehicle)->m_pBombRigger = nil;
		}
		return 0;
	}
#if (defined GTAVC_JP_PATCH || defined SUPPORT_JAPANESE_SCRIPT)
	case COMMAND_IS_JAPANESE_GAME:
#ifdef MORE_LANGUAGES
		UpdateCompareFlag(Frontend_GetPrefsLanguage() == TEXT_LANGUAGE_JAPANESE);
#elif (defined GTAVC_JP_PATCH)
		UpdateCompareFlag(true);
#else
		UpdateCompareFlag(false);
#endif
		return 0;
#elif (!defined GTA_PS2)
	case COMMAND_SET_ONSCREEN_COUNTER_FLASH_WHEN_FIRST_DISPLAYED:
	{
		script_assert(TheScripts_ScriptSpace[(*pIp)++] == ARGUMENT_GLOBALVAR);
		uint16 var = TheScripts_Read2BytesFromScript(pIp);
		(void)var;
		CollectParameters(pIp, 1);
		//OnscreenTimer_state.SetCounterFlashWhenFirstDisplayed(var, ScriptParams[0]);
		return 0;
	}
#endif
#if (defined GTA_PC && !defined GTAVC_JP_PATCH || defined GTA_XBOX || defined SUPPORT_XBOX_SCRIPT || defined GTA_MOBILE || defined SUPPORT_MOBILE_SCRIPT)
	case COMMAND_SHUFFLE_CARD_DECKS:
	{
		CollectParameters(pIp, 1);
		script_assert(ScriptParams[0] >= 0 && ScriptParams[0] <= 6);
		for (int i = 0; i < CARDS_IN_STACK; i++)
			TheScripts_CardStack[i] = 0;
		int16 seq[CARDS_IN_STACK];
		for (int i = 0; i < MAX_DECKS * CARDS_IN_DECK; i++)
			seq[i] = i;
		int cards_left = CARDS_IN_DECK * ScriptParams[0];
		for (int k = 1; k < CARDS_IN_DECK + 1; k++) {
			for (int deck = 0; deck < ScriptParams[0]; deck++) {
				int index = General_GetRandomNumberInRangeInt(0, cards_left);
				TheScripts_CardStack[seq[index]] = k;
				for (int l = index; l < cards_left; l++) {
					if (l + 1 < CARDS_IN_STACK)
						seq[l] = seq[l + 1];
					else
						seq[l] = 0;
				}
				--cards_left;
			}
		}
		TheScripts_CardStackPosition = 0;
		return 0;
	}
	case COMMAND_FETCH_NEXT_CARD:
	{
		if (TheScripts_CardStack[TheScripts_CardStackPosition] == 0)
			TheScripts_CardStackPosition = 0;
		ScriptParams[0] = TheScripts_CardStack[TheScripts_CardStackPosition++];
		if (TheScripts_CardStackPosition == CARDS_IN_DECK * MAX_DECKS)
			TheScripts_CardStackPosition = 0;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_GET_OBJECT_VELOCITY:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
		PhysicalVec *ms = &PHYS(pObject)->m_vecMoveSpeed;
		CVector *out = (CVector*)&ScriptParams[0];
		out->x = GAME_SPEED_TO_METERS_PER_SECOND * ms->x;
		out->y = GAME_SPEED_TO_METERS_PER_SECOND * ms->y;
		out->z = GAME_SPEED_TO_METERS_PER_SECOND * ms->z;
		StoreParameters(pIp, 3);
		return 0;
	}
	case COMMAND_IS_DEBUG_CAMERA_ON:
		UpdateCompareFlag(Camera_IsWorldViewerBeingUsed());
		return 0;
	case COMMAND_ADD_TO_OBJECT_ROTATION_VELOCITY:
	{
		CollectParameters(pIp, 4);
		// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
		PhysicalVec *ts = &PHYS(pObject)->m_vecTurnSpeed;
		const CVector *add = (const CVector*)&ScriptParams[1];
		CVector newSpeed = { ts->x + add->x / GAME_SPEED_TO_METERS_PER_SECOND, ts->y + add->y / GAME_SPEED_TO_METERS_PER_SECOND, ts->z + add->z / GAME_SPEED_TO_METERS_PER_SECOND };
		WakeObject(pObject);
		ts->x = newSpeed.x; ts->y = newSpeed.y; ts->z = newSpeed.z;
		return 0;
	}
	case COMMAND_SET_OBJECT_ROTATION_VELOCITY:
	{
		CollectParameters(pIp, 4);
		// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
		const CVector *set = (const CVector*)&ScriptParams[1];
		CVector newSpeed = { set->x / GAME_SPEED_TO_METERS_PER_SECOND, set->y / GAME_SPEED_TO_METERS_PER_SECOND, set->z / GAME_SPEED_TO_METERS_PER_SECOND };
		WakeObject(pObject);
		PhysicalVec *ts = &PHYS(pObject)->m_vecTurnSpeed;
		ts->x = newSpeed.x; ts->y = newSpeed.y; ts->z = newSpeed.z;
		return 0;
	}
	case COMMAND_IS_OBJECT_STATIC:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
		UpdateCompareFlag(Entity_GetIsStatic(ENT(pObject)));
		return 0;
	}
	case COMMAND_GET_ANGLE_BETWEEN_2D_VECTORS:
	{
		CollectParameters(pIp, 4);
		float v1x = *(float*)&ScriptParams[0], v1y = *(float*)&ScriptParams[1];
		float v2x = *(float*)&ScriptParams[2], v2y = *(float*)&ScriptParams[3];
		float c = (v1x*v2x + v1y*v2y) / (Sqrt(v1x*v1x + v1y*v1y) * Sqrt(v2x*v2x + v2y*v2y));
#ifdef FIX_BUGS // command is a SA leftover where it was fixed to this
		*(float*)&ScriptParams[0] = RADTODEG(Acos(c));
#else
		*(float*)&ScriptParams[0] = Acos(c);
#endif
		return 0;
	}
	case COMMAND_DO_2D_RECTANGLES_COLLIDE:
	{
		CollectParameters(pIp, 8);
		float infX1 = *(float*)&ScriptParams[0] - *(float*)&ScriptParams[2] * 0.5; // NB: not float
		float supX1 = *(float*)&ScriptParams[0] + *(float*)&ScriptParams[2] * 0.5;
		float infX2 = *(float*)&ScriptParams[4] - *(float*)&ScriptParams[6] * 0.5;
		float supX2 = *(float*)&ScriptParams[4] + *(float*)&ScriptParams[6] * 0.5;
		float infY1 = *(float*)&ScriptParams[1] - *(float*)&ScriptParams[3] * 0.5;
		float supY1 = *(float*)&ScriptParams[1] + *(float*)&ScriptParams[3] * 0.5;
		float infY2 = *(float*)&ScriptParams[5] - *(float*)&ScriptParams[7] * 0.5;
		float supY2 = *(float*)&ScriptParams[5] + *(float*)&ScriptParams[7] * 0.5;
		bool collide = true;
		if (infY2 > supY1)
			collide = false;
		if (infY1 > supY2)
			collide = false;
		if (infX2 > supX1)
			collide = false;
		if (infX1 > supX2)
			collide = false;
		UpdateCompareFlag(collide);
		return 0;
	}
	case COMMAND_GET_OBJECT_ROTATION_VELOCITY:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
		PhysicalVec *ts = &PHYS(pObject)->m_vecTurnSpeed;
		CVector *out = (CVector*)&ScriptParams[0];
		out->x = ts->x * GAME_SPEED_TO_METERS_PER_SECOND;
		out->y = ts->y * GAME_SPEED_TO_METERS_PER_SECOND;
		out->z = ts->z * GAME_SPEED_TO_METERS_PER_SECOND;
		StoreParameters(pIp, 3);
		return 0;
	}
	case COMMAND_ADD_VELOCITY_RELATIVE_TO_OBJECT_VELOCITY:
	{
		CollectParameters(pIp, 4);
		// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
		const CVector *add = (const CVector*)&ScriptParams[1];
		float k = (*Timer_GetTimeStep()) / GAME_SPEED_TO_METERS_PER_SECOND;
		CVector vecAddition = { add->x * k, add->y * k, add->z * k };
		if (!ENT(pObject)->bIsStatic) {
			PhysicalVec *ms = &PHYS(pObject)->m_vecMoveSpeed;
			CVector vecCurrSpeed = { ms->x, ms->y, ms->z };
			VecNormalise(&vecCurrSpeed);
			if (vecCurrSpeed.z != 1.0) { // NB: not float!
				CVector up = { 0.0f, 0.0f, 1.0f };
				CVector vx = VecCross(vecCurrSpeed, up);
				VecNormalise(&vx);
				CVector vz = VecCross(vx, vecCurrSpeed);
				VecNormalise(&vz);
				CVector vecNewSpeed = {
					ms->x + vecAddition.x * vx.x + vecAddition.y * vecCurrSpeed.x + vecAddition.z * vecCurrSpeed.x,
					ms->y + vecAddition.x * vx.y + vecAddition.y * vecCurrSpeed.y + vecAddition.z * vecCurrSpeed.y,
					ms->z + vecAddition.x * vx.z + vecAddition.y * vecCurrSpeed.z + vecAddition.z * vecCurrSpeed.z };
				WakeObject(pObject);
				ms->x = vecNewSpeed.x; ms->y = vecNewSpeed.y; ms->z = vecNewSpeed.z;
			}
		}
		return 0;
	}
	case COMMAND_GET_OBJECT_SPEED:
	{
		CollectParameters(pIp, 1);
		// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
		*(float*)&ScriptParams[0] = VecMag((const CVector*)&PHYS(pObject)->m_vecMoveSpeed) * GAME_SPEED_TO_METERS_PER_SECOND;
		StoreParameters(pIp, 1);
		return 0;
	}
#endif
#if (defined GTA_MOBILE || defined SUPPORT_MOBILE_SCRIPT)
	case COMMAND_IS_MISSION_SKIP:
#ifdef MISSION_REPLAY
		ScriptParams[0] = MissionSkipLevel;
#else
		ScriptParams[0] = 0;
#endif
		StoreParameters(pIp, 1);
		return 0;
	case COMMAND_SET_IN_AMMUNATION:
		CollectParameters(pIp, 1);
#ifdef MISSION_REPLAY
		IsInAmmunation = ScriptParams[0];
#endif
		return 0;
	case COMMAND_DO_SAVE_GAME:
		CollectParameters(pIp, 1);
#ifdef USE_MISSION_REPLAY_OVERRIDE_FOR_NON_MOBILE_SCRIPT
		UsingMobileScript = true;
#endif
#ifdef MISSION_REPLAY
		SaveGameForPause(ScriptParams[0]);
#endif
		return 0;
	case COMMAND_IS_RETRY:
#ifdef MISSION_REPLAY
		if (strcmp(SCR->m_abScriptName, "porno4") != 0)
			ScriptParams[0] = AllowMissionReplay;
#ifdef FIX_BUGS
		else
			ScriptParams[0] = gbTryingPorn4Again;
#else
		else if (gbTryingPorn4Again)
			ScriptParams[0] = 1;
#endif
#else
		ScriptParams[0] = 0;
#endif
		StoreParameters(pIp, 1);
		return 0;
	case COMMAND_DUMMY:
		return 0;
#endif
#if (defined GTA_XBOX || defined SUPPORT_XBOX_SCRIPT || defined GTA_MOBILE || defined SUPPORT_MOBILE_SCRIPT)
	// it is unknown what these commands do but they don't take parameters
	case COMMAND_MARK_CUTSCENE_START:
		return 0;
	case COMMAND_MARK_CUTSCENE_END:
		return 0;
	case COMMAND_CUTSCENE_SCROLL:
		return 0;
#endif
	default:
		script_assert(0);
	}
	return -1;
}
//- rouz edit (Claude)
