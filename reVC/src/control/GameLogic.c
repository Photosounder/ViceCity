//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#include "common.h"

#include "GameLogic.h"
#include "Clock.h"
#include "Stats.h"
#include "Pickups.h"
#include "Timer.h"
#include "Streaming.h"
#include "CutsceneMgr.h"
#include "World.h"
#include "PlayerPed.h"
#include "Wanted.h"
#include "Camera.h"
#include "Messages.h"
#include "CarCtrl.h"
#include "Restart.h"
#include "Pad.h"
#include "References.h"
#include "Fire.h"
#include "Script.h"
#include "Garages.h"
#include "Population.h"
#include "General.h"
#include "DMAudio.h"
#include "Radar.h"
#include "Pools.h"
#include "Hud.h"
#include "Particle.h"
#include "ColStore.h"
#include "Automobile.h"
#include "MBlur.h"
#include "screendroplets.h"
#include "SaveBuf.h"
#include "GameLogicMath.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "EntityStatus.h"
#include "Vehicle.h"
#include "PlayerInfo.h"
#include "Events.h"
#include "Text.h"
#include "Game.h"

//+ rouz edit (Claude)
#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define PLAYER(e) ((CPlayerPedData*)((CPedStruct*)ENTCHK(e, ENTCHK_PLAYER) + 1)) // rouz edit (Claude)

static CVector
Vec3(float x, float y, float z)
{
	CVector v = { x, y, z };
	return v;
}

static CVector
EntityPos(void *e)
{
	return Vec3(MAT(e)->px, MAT(e)->py, MAT(e)->pz);
}

static void
SetEntityPos(void *e, CVector pos)
{
	MAT(e)->px = pos.x;
	MAT(e)->py = pos.y;
	MAT(e)->pz = pos.z;
}

static CVector
PlayerCoors(void)
{
	CVector v;
	PlayerInfo_GetPlayerCoors(&v);
	return v;
}

// Take the dead, busted or failed player out of their vehicle
static void
LeaveVehicle(CPlayerPed *player)
{
	if (PED(player)->bInVehicle) {
		CVehicle *pVehicle = PED(player)->m_pMyVehicle;
		if (pVehicle != nil) {
			if (VEH(pVehicle)->pDriver == (CPed*)player) {
				VEH(pVehicle)->pDriver = nil;
				if (ENT(pVehicle)->m_status != STATUS_WRECKED)
					ENT(pVehicle)->m_status = STATUS_ABANDONED;
			} else
				Vehicle_RemovePassenger(pVehicle, (CPed*)player);
		}
	}
}
//- rouz edit (Claude)

uint8 GameLogic_ActivePlayers;
uint8 GameLogic_ShortCutState;
CAutomobile* GameLogic_pShortCutTaxi;
uint32 GameLogic_NumAfterDeathStartPoints;
CVector GameLogic_ShortCutStart;
float GameLogic_ShortCutStartOrientation;
CVector GameLogic_ShortCutDestination;
float GameLogic_ShortCutDestinationOrientation;
uint32 GameLogic_ShortCutTimer;
CVector GameLogic_AfterDeathStartPoints[NUM_SHORTCUT_START_POINTS];
float GameLogic_AfterDeathStartPointOrientation[NUM_SHORTCUT_START_POINTS];
CVector GameLogic_ShortCutDropOffForMission;
float GameLogic_ShortCutDropOffOrientationForMission;
bool GameLogic_MissionDropOffReadyToBeUsed;

#define SHORTCUT_TAXI_COST (9)
#define TOTAL_BUSTED_AUDIO (28)

void
GameLogic_InitAtStartOfGame()
{
	GameLogic_ActivePlayers = 1;
	GameLogic_ShortCutState = SHORTCUT_NONE;
	GameLogic_pShortCutTaxi = nil;
	GameLogic_NumAfterDeathStartPoints = 0;
}

void
GameLogic_PassTime(uint32 time)
{
	int32 minutes, hours, days;

	// Do the clock arithmetic in C
	GameLogicMath_PassTime(time, Clock_GetMinutes(), Clock_GetHours(), Stats_DaysPassed, &minutes, &hours, &days);
	Stats_DaysPassed = days;

	Clock_SetGameClock(hours, minutes);
	Pickups_PassTime(time * 1000);
}

void 
GameLogic_SortOutStreamingAndMemory(const CVector *pos) // rouz edit (Claude)
{
	Timer_Stop();
	Streaming_FlushRequestList(); // rouz edit (ChatGPT)
	Streaming_DeleteRwObjectsAfterDeathP(pos); // rouz edit (Claude)
	Streaming_RemoveUnusedModelsInLoadedList();
	Game_DrasticTidyUpMemory(true);
	PlayerPed_Undress(World_Players[World_PlayerInFocus].m_pPed, "player"); // rouz edit (Claude)
	Streaming_LoadSceneCollisionP(pos); // rouz edit (Claude)
	Streaming_LoadSceneP(pos); // rouz edit (Claude)
	PlayerPed_Dress(World_Players[World_PlayerInFocus].m_pPed); // rouz edit (Claude)
	Timer_Update();
}

void
GameLogic_Update()
{
	CVector vecRestartPos;
	float fRestartFloat;

#ifdef MISSION_REPLAY
	// what a place to check!
	if (gbTryingPorn4Again) {
		const char *scriptName = TheScripts_GetActiveScriptName(); // rouz edit (Claude)
		if (scriptName && !General_faststricmp(scriptName, "porno4"))
			gbTryingPorn4Again = false;
	}
#endif

	if (Cutscene_IsProcessing()) return; // rouz edit (ChatGPT)

	GameLogic_UpdateShortCut();
	CPlayerInfo *pPlayerInfo = &World_Players[World_PlayerInFocus]; // rouz edit (Claude)
	CVector playerPos;

	switch (pPlayerInfo->m_WBState) {
	case WBSTATE_PLAYING:
		if (PED(pPlayerInfo->m_pPed)->m_nPedState == PED_DEAD) {
			PlayerPed_ClearAdrenaline(pPlayerInfo->m_pPed);
			PlayerInfo_KillPlayer(pPlayerInfo);
		}
		if (PED(pPlayerInfo->m_pPed)->m_nPedState == PED_ARRESTED) {
			PlayerPed_ClearAdrenaline(pPlayerInfo->m_pPed);
			PlayerInfo_ArrestPlayer(pPlayerInfo);
		}
		break;
	case WBSTATE_WASTED:
#ifdef MISSION_REPLAY
		if (((*Timer_GetTimeInMilliseconds()) - pPlayerInfo->m_nWBTime > AddExtraDeathDelay() + 0x800) && (Timer_GetPreviousTimeInMilliseconds() - pPlayerInfo->m_nWBTime <= AddExtraDeathDelay() + 0x800)) {
#else
		if (((*Timer_GetTimeInMilliseconds()) - pPlayerInfo->m_nWBTime > 0x800) && (Timer_GetPreviousTimeInMilliseconds() - pPlayerInfo->m_nWBTime <= 0x800)) {
#endif
			Camera_SetFadeColour(200, 200, 200);
			Camera_Fade(2.0f, FADE_OUT);
		}

#ifdef MISSION_REPLAY
		if ((*Timer_GetTimeInMilliseconds()) - pPlayerInfo->m_nWBTime >= AddExtraDeathDelay() + 0x1000) {
#else
		if ((*Timer_GetTimeInMilliseconds()) - pPlayerInfo->m_nWBTime >= 0x1000) {
#endif
			pPlayerInfo->m_WBState = WBSTATE_PLAYING;
			if (pPlayerInfo->m_bGetOutOfHospitalFree) {
				pPlayerInfo->m_bGetOutOfHospitalFree = false;
			} else {
				pPlayerInfo->m_nMoney = General_MaxInt(0, pPlayerInfo->m_nMoney - 100);
				Ped_ClearWeapons((CPed*)pPlayerInfo->m_pPed);
			}

			LeaveVehicle(pPlayerInfo->m_pPed); // rouz edit (Claude)
			Events_Initialise();
#ifdef SCREEN_DROPLETS
			ScreenDroplets_Initialise(); // rouz edit (Claude)
#endif
			Messages_ClearMessages();
			CarCtrl_ClearInterestingVehicleList();
			PlayerInfo_GetPos(pPlayerInfo, &playerPos); // rouz edit (Claude)
			World_ClearExcitingStuffFromAreaP(&playerPos, 4000.0f, true); // rouz edit (Claude)
			Restart_FindClosestHospitalRestartPoint(&playerPos, &vecRestartPos, &fRestartFloat); // rouz edit (ChatGPT)
			Restart_OverrideHospitalLevel = LEVEL_GENERIC; // rouz edit (ChatGPT)
			Restart_OverridePoliceStationLevel = LEVEL_GENERIC; // rouz edit (ChatGPT)
			GameLogic_PassTime(720);
			GameLogic_RestorePlayerStuffDuringResurrection(pPlayerInfo->m_pPed, vecRestartPos, fRestartFloat);
			GameLogic_AfterDeathArrestSetUpShortCutTaxi();
			PlayerInfo_GetPos(pPlayerInfo, &playerPos); // rouz edit (Claude)
			GameLogic_SortOutStreamingAndMemory(&playerPos); // rouz edit (Claude)
			Camera_SetCamShakeForce(0.0f); // rouz edit (Claude)
			Camera_SetMotionBlur(0, 0, 0, 0, MOTION_BLUR_NONE); // rouz edit (Claude)
			Pad_StopShaking(Pad_GetPad(0), 0); // rouz edit (Claude)
			References_RemoveReferencesToPlayer();
			Population_countDownToPedsAtStart = 10; // rouz edit (ChatGPT)
			CarCtrl_CountDownToCarsAtStart = 10;
			Pad_SetDisablePlayerControlsRaw(Pad_GetPad(World_PlayerInFocus), PLAYERCONTROL_ENABLED); // rouz edit (Claude)
			if (Restart_bFadeInAfterNextDeath) {  // rouz edit (ChatGPT)
				Camera_SetFadeColour(200, 200, 200);
				Camera_Fade(4.0f, FADE_IN);
			} else
				Restart_bFadeInAfterNextDeath = true; // rouz edit (ChatGPT)
		}
		break;
	case WBSTATE_BUSTED:
#ifdef MISSION_REPLAY
		if (((*Timer_GetTimeInMilliseconds()) - pPlayerInfo->m_nWBTime > AddExtraDeathDelay() + 0x800) && (Timer_GetPreviousTimeInMilliseconds() - pPlayerInfo->m_nWBTime <= AddExtraDeathDelay() + 0x800)) {
#else
		if (((*Timer_GetTimeInMilliseconds()) - pPlayerInfo->m_nWBTime > 0x800) && (Timer_GetPreviousTimeInMilliseconds() - pPlayerInfo->m_nWBTime <= 0x800)) {
#endif
			Camera_SetFadeColour(0, 0, 0);
			Camera_Fade(2.0f, FADE_OUT);
		}


		if (!TheScripts_IsPlayerOnAMission() && pPlayerInfo->m_nBustedAudioStatus == BUSTEDAUDIO_NONE) {
			if (General_GetRandomNumberInRangeInt(0, 4) == 0)
				pPlayerInfo->m_nBustedAudioStatus = BUSTEDAUDIO_DONE;
			else {
				pPlayerInfo->m_nBustedAudioStatus = BUSTEDAUDIO_LOADING;
				char name[12];
				sprintf(name, pPlayerInfo->m_nCurrentBustedAudio >= 10 ? "bust_%d" : "bust_0%d", pPlayerInfo->m_nCurrentBustedAudio);
				DMAudio_ClearMissionAudio(0);
				DMAudio_PreloadMissionAudio(0, name);
				pPlayerInfo->m_nCurrentBustedAudio = pPlayerInfo->m_nCurrentBustedAudio % TOTAL_BUSTED_AUDIO + 1;
			}
		}
		if ((*Timer_GetTimeInMilliseconds()) - pPlayerInfo->m_nWBTime > 4000 &&
			pPlayerInfo->m_nBustedAudioStatus == BUSTEDAUDIO_LOADING &&
			DMAudio_GetMissionAudioLoadingStatus(0) == 1) {
			DMAudio_PlayLoadedMissionAudio(0);
			pPlayerInfo->m_nBustedAudioStatus = BUSTEDAUDIO_DONE;
		}
		
#ifdef MISSION_REPLAY
		if ((*Timer_GetTimeInMilliseconds()) - pPlayerInfo->m_nWBTime >= AddExtraDeathDelay() + 0x1000) {
#else
		if ((*Timer_GetTimeInMilliseconds()) - pPlayerInfo->m_nWBTime >= 0x1000) {
#endif
#ifdef FIX_BUGS
			pPlayerInfo->m_nBustedAudioStatus = BUSTEDAUDIO_NONE;
#endif
			pPlayerInfo->m_WBState = WBSTATE_PLAYING;
			int takeMoney;

			switch (Wanted_GetWantedLevel(PLAYER(pPlayerInfo->m_pPed)->m_pWanted)) {
			case 0:
			case 1:
				takeMoney = 100;
				break;
			case 2:
				takeMoney = 200;
				break;
			case 3:
				takeMoney = 400;
				break;
			case 4:
				takeMoney = 600;
				break;
			case 5:
				takeMoney = 900;
				break;
			case 6:
				takeMoney = 1500;
				break;
			}
			if (pPlayerInfo->m_bGetOutOfJailFree) {
				pPlayerInfo->m_bGetOutOfJailFree = false;
			} else {
				pPlayerInfo->m_nMoney = General_MaxInt(0, pPlayerInfo->m_nMoney - takeMoney);
				Ped_ClearWeapons((CPed*)pPlayerInfo->m_pPed);
			}

			LeaveVehicle(pPlayerInfo->m_pPed); // rouz edit (Claude)
			Events_Initialise();
#ifdef SCREEN_DROPLETS
			ScreenDroplets_Initialise(); // rouz edit (Claude)
#endif
			Messages_ClearMessages();
			CarCtrl_ClearInterestingVehicleList();
			PlayerInfo_GetPos(pPlayerInfo, &playerPos); // rouz edit (Claude)
			World_ClearExcitingStuffFromAreaP(&playerPos, 4000.0f, true); // rouz edit (Claude)
			Restart_FindClosestPoliceRestartPoint(&playerPos, &vecRestartPos, &fRestartFloat); // rouz edit (ChatGPT)
			Restart_OverrideHospitalLevel = LEVEL_GENERIC; // rouz edit (ChatGPT)
			Restart_OverridePoliceStationLevel = LEVEL_GENERIC; // rouz edit (ChatGPT)
			GameLogic_PassTime(720);
			GameLogic_RestorePlayerStuffDuringResurrection(pPlayerInfo->m_pPed, vecRestartPos, fRestartFloat);
			GameLogic_AfterDeathArrestSetUpShortCutTaxi();
			Ped_ClearWeapons((CPed*)pPlayerInfo->m_pPed);
			PlayerInfo_GetPos(pPlayerInfo, &playerPos); // rouz edit (Claude)
			GameLogic_SortOutStreamingAndMemory(&playerPos); // rouz edit (Claude)
			Camera_SetCamShakeForce(0.0f); // rouz edit (Claude)
			Camera_SetMotionBlur(0, 0, 0, 0, MOTION_BLUR_NONE); // rouz edit (Claude)
			Pad_StopShaking(Pad_GetPad(0), 0); // rouz edit (Claude)
			References_RemoveReferencesToPlayer();
			Population_countDownToPedsAtStart = 10; // rouz edit (ChatGPT)
			CarCtrl_CountDownToCarsAtStart = 10;
			Pad_SetDisablePlayerControlsRaw(Pad_GetPad(World_PlayerInFocus), PLAYERCONTROL_ENABLED); // rouz edit (Claude)
			if (Restart_bFadeInAfterNextArrest) { // rouz edit (ChatGPT)
				Camera_SetFadeColour(0, 0, 0);
				Camera_Fade(4.0f, FADE_IN);
			} else
				Restart_bFadeInAfterNextArrest = true; // rouz edit (ChatGPT)
		}
		break;
	case WBSTATE_FAILED_CRITICAL_MISSION:
#ifdef MISSION_REPLAY
		if (((*Timer_GetTimeInMilliseconds()) - pPlayerInfo->m_nWBTime > AddExtraDeathDelay() + 0x800) && (Timer_GetPreviousTimeInMilliseconds() - pPlayerInfo->m_nWBTime <= AddExtraDeathDelay() + 0x800)) {
#else
		if (((*Timer_GetTimeInMilliseconds()) - pPlayerInfo->m_nWBTime > 0x800) && (Timer_GetPreviousTimeInMilliseconds() - pPlayerInfo->m_nWBTime <= 0x800)) {
#endif
			Camera_SetFadeColour(0, 0, 0);
			Camera_Fade(2.0f, FADE_OUT);
		}
#ifdef MISSION_REPLAY
		if ((*Timer_GetTimeInMilliseconds()) - pPlayerInfo->m_nWBTime >= AddExtraDeathDelay() + 0x1000) {
#else
		if ((*Timer_GetTimeInMilliseconds()) - pPlayerInfo->m_nWBTime >= 0x1000) {
#endif
			pPlayerInfo->m_WBState = WBSTATE_PLAYING;
			LeaveVehicle(pPlayerInfo->m_pPed); // rouz edit (Claude)
			Events_Initialise();
#ifdef SCREEN_DROPLETS
			ScreenDroplets_Initialise(); // rouz edit (Claude)
#endif
			Messages_ClearMessages();
			CarCtrl_ClearInterestingVehicleList();
			PlayerInfo_GetPos(pPlayerInfo, &playerPos); // rouz edit (Claude)
			World_ClearExcitingStuffFromAreaP(&playerPos, 4000.0f, true); // rouz edit (Claude)
			Restart_FindClosestPoliceRestartPoint(&playerPos, &vecRestartPos, &fRestartFloat); // rouz edit (ChatGPT)
			Restart_OverridePoliceStationLevel = LEVEL_GENERIC; // rouz edit (ChatGPT)
			Restart_OverrideHospitalLevel = LEVEL_GENERIC; // rouz edit (ChatGPT)
			GameLogic_RestorePlayerStuffDuringResurrection(pPlayerInfo->m_pPed, vecRestartPos, fRestartFloat);
			PlayerInfo_GetPos(pPlayerInfo, &playerPos); // rouz edit (Claude)
			GameLogic_SortOutStreamingAndMemory(&playerPos); // rouz edit (Claude)
			Camera_SetCamShakeForce(0.0f); // rouz edit (Claude)
			Camera_SetMotionBlur(0, 0, 0, 0, MOTION_BLUR_NONE); // rouz edit (Claude)
			Pad_StopShaking(Pad_GetPad(0), 0); // rouz edit (Claude)
			References_RemoveReferencesToPlayer();
			Population_countDownToPedsAtStart = 10; // rouz edit (ChatGPT)
			CarCtrl_CountDownToCarsAtStart = 10;
			Pad_SetDisablePlayerControlsRaw(Pad_GetPad(World_PlayerInFocus), PLAYERCONTROL_ENABLED); // rouz edit (Claude)
			Camera_SetFadeColour(0, 0, 0);
			Camera_Fade(4.0f, FADE_IN);
		}
		break;
	case 4:
		return;
	}
}

void
GameLogic_RestorePlayerStuffDuringResurrection(CPlayerPed *pPlayerPed, CVector pos, float angle)
{
	//+ rouz edit (Claude)
	CPedData *p = PED(pPlayerPed);
	CPlayerPedData *pp = PLAYER(pPlayerPed);
	GameLogic_ClearShortCut();
	CPlayerInfo* pPlayerInfo = PlayerPed_GetPlayerInfoForThisPlayerPed(pPlayerPed);
	p->m_fHealth = pPlayerInfo->m_nMaxHealth;
	p->m_fArmour = 0.0f;
	ENT(pPlayerPed)->bIsVisible = true;
	p->m_bloodyFootprintCountOrDeathTime = 0;
	p->bDoBloodyFootprints = false;
	pp->m_nDrunkenness = 0;
	pp->m_nFadeDrunkenness = 0;
	// Use the complete C motion-blur owner and its live shared state
	MBlur_ClearDrunkBlur();
	pp->m_nDrunkCountdown = 0;
	PlayerPed_ClearAdrenaline(pPlayerPed);
	pp->m_fCurrentStamina = pp->m_fMaxStamina;
	if (p->m_pFire)
		Fire_Extinguish(p->m_pFire);
	p->bInVehicle = false;
	p->m_pMyVehicle = nil;
	p->m_pVehicleAnim = nil;
	Wanted_Reset(pp->m_pWanted);
	p->bCancelEnteringCar = false;
	Ped_RestartNonPartialAnims((CPed*)pPlayerPed);
	PlayerInfo_MakePlayerSafe(pPlayerInfo, false);
	ENT(pPlayerPed)->bRemoveFromWorld = false;
	PlayerPed_ClearWeaponTarget(pPlayerPed);
	PlayerPed_SetInitialState(pPlayerPed);
	CarCtrl_ClearInterestingVehicleList();
	CVector teleportPos = Vec3(pos.x + 0.0f, pos.y + 0.0f, pos.z + 1.0f);
	Entity_Teleport((CEntity*)pPlayerPed, &teleportPos);
	PHYS(pPlayerPed)->m_vecMoveSpeed.x = 0.0f;
	PHYS(pPlayerPed)->m_vecMoveSpeed.y = 0.0f;
	PHYS(pPlayerPed)->m_vecMoveSpeed.z = 0.0f;
	p->m_fRotationCur = DEGTORAD(angle);
	p->m_fRotationDest = p->m_fRotationCur;
	Placeable_SetHeading(Entity_GetPlaceable((CEntity*)pPlayerPed), p->m_fRotationCur);
	TheScripts_ClearSpaceForMissionEntityP(&pos, (CEntity*)pPlayerPed);
	World_ClearExcitingStuffFromAreaP(&pos, 4000.0f, true);
	Ped_RestoreHeadingRate((CPed*)pPlayerPed);
	Game_currArea = AREA_MAIN_MAP;
	Streaming_RemoveBuildingsNotInArea(AREA_MAIN_MAP);
	Camera_SetCameraDirectlyInFrontForFollowPed_CamOnAString();
	Camera_Restore();
	References_RemoveReferencesToPlayer();
	Garages_PlayerArrestedOrDied();
	Stats_CheckPointReachedUnsuccessfully();
	World_Remove((CEntity*)pPlayerPed);
	World_Add((CEntity*)pPlayerPed);
	Hud_ResetWastedText();
	Streaming_StreamZoneModelsP(&pos);
	clearWaterDrop = true;
	//- rouz edit (Claude)
}

void
GameLogic_ClearShortCut()
{
	if (GameLogic_pShortCutTaxi) {
		if (VEH(GameLogic_pShortCutTaxi)->VehicleCreatedBy == MISSION_VEHICLE) {
			VEH(GameLogic_pShortCutTaxi)->VehicleCreatedBy = RANDOM_VEHICLE;
			--CarCtrl_NumMissionCars;
			++CarCtrl_NumRandomCars;
		}
				// Access raw storage through the C store or pool API
		Radar_ClearBlipForEntity(BLIP_CAR, CPool_GetIndex(Pools_GetVehiclePool(), GameLogic_pShortCutTaxi));
				GameLogic_pShortCutTaxi = nil;
	}
	Pad_SetEnablePlayerControls(Pad_GetPad(0), PLAYERCONTROL_SHORTCUT_TAXI); // rouz edit (Claude)
}

void
GameLogic_SetUpShortCut(CVector vStartPos, float fStartAngle, CVector vEndPos, float fEndAngle)
{
	GameLogic_ClearShortCut();
	GameLogic_ShortCutState = SHORTCUT_INIT;
	GameLogic_ShortCutStart = vStartPos;
	GameLogic_ShortCutStartOrientation = fStartAngle;
	GameLogic_ShortCutDestination = vEndPos;
	GameLogic_ShortCutDestinationOrientation = fEndAngle;
	Streaming_RequestModel(MI_KAUFMAN, 0); // rouz edit (ChatGPT)
}

void
GameLogic_AbandonShortCutIfTaxiHasBeenMessedWith()
{
	if (!GameLogic_pShortCutTaxi)
		return;
	// Decide in C, the driver tests are only valid with a driver
	CPed *driver = VEH(GameLogic_pShortCutTaxi)->pDriver; // rouz edit (Claude)
	if (GameLogic_TaxiHasBeenMessedWith(driver != nil, driver && Ped_DyingOrDead(driver),
		driver && PED(driver)->m_nPedState == PED_DRAG_FROM_CAR, driver && PED(driver)->m_nPedState == PED_ON_FIRE,
		driver && PED(driver)->m_objective == OBJECTIVE_LEAVE_CAR_AND_DIE, VEH(GameLogic_pShortCutTaxi)->m_fHealth, ENT(GameLogic_pShortCutTaxi)->bRenderScorched)) // rouz edit (Claude)
		GameLogic_ClearShortCut();
}

void
GameLogic_AbandonShortCutIfPlayerMilesAway()
{
	if (!GameLogic_pShortCutTaxi)
		return;
	//+ rouz edit (Claude)
	CVector playerCoors = PlayerCoors();
	float dx = playerCoors.x - MAT(GameLogic_pShortCutTaxi)->px;
	float dy = playerCoors.y - MAT(GameLogic_pShortCutTaxi)->py;
	float dz = playerCoors.z - MAT(GameLogic_pShortCutTaxi)->pz;
	//- rouz edit (Claude)
	if (Sqrt(dx*dx + dy*dy + dz*dz) > 120.0f)
		GameLogic_ClearShortCut();
}

void
GameLogic_UpdateShortCut()
{
	switch (GameLogic_ShortCutState) {
	case SHORTCUT_INIT:
		if (!Streaming_HasModelLoaded(MI_KAUFMAN)) { // rouz edit (ChatGPT)
			Streaming_RequestModel(MI_KAUFMAN, 0); // rouz edit (ChatGPT)
			return;
		}
		// Allocate the shortcut taxi without invoking C++ new.
				// Access raw storage through the C store or pool API
		GameLogic_pShortCutTaxi = Automobile_New(MI_KAUFMAN, RANDOM_VEHICLE); // rouz edit (Claude)
		if (!GameLogic_pShortCutTaxi)
			return;
		//+ rouz edit (Claude)
		SetEntityPos(GameLogic_pShortCutTaxi, GameLogic_ShortCutStart);
		Placeable_SetHeading(Entity_GetPlaceable((CEntity*)GameLogic_pShortCutTaxi), DEGTORAD(GameLogic_ShortCutStartOrientation));
		Automobile_PlaceOnRoadProperly((CVehicle*)GameLogic_pShortCutTaxi); // rouz edit (Claude)
		ENT(GameLogic_pShortCutTaxi)->m_status = STATUS_PHYSICS;
		VEH(GameLogic_pShortCutTaxi)->AutoPilot.m_nCarMission = MISSION_STOP_FOREVER;
		VEH(GameLogic_pShortCutTaxi)->AutoPilot.m_nCruiseSpeed = 0;
		Vehicle_SetUpDriver((CVehicle*)GameLogic_pShortCutTaxi);
		//- rouz edit (Claude)
		VEH(GameLogic_pShortCutTaxi)->VehicleCreatedBy = MISSION_VEHICLE;
		++CarCtrl_NumMissionCars;
		--CarCtrl_NumRandomCars;
		TheScripts_ClearSpaceForMissionEntityP(&GameLogic_ShortCutStart, (CEntity*)GameLogic_pShortCutTaxi); // rouz edit (Claude)
		World_Add((CEntity*)GameLogic_pShortCutTaxi); // rouz edit (Claude)
				// Access raw storage through the C store or pool API
		Radar_SetEntityBlip(BLIP_CAR, CPool_GetIndex(Pools_GetVehiclePool(), GameLogic_pShortCutTaxi), 0, BLIP_DISPLAY_MARKER_ONLY);
				GameLogic_ShortCutState = SHORTCUT_IDLE;
		break;
	case SHORTCUT_IDLE:
		if (PED(FindPlayerPed())->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER && PED(FindPlayerPed())->m_carInObjective == (CVehicle*)GameLogic_pShortCutTaxi) { // rouz edit (Claude)
			Pad_SetDisablePlayerControls(Pad_GetPad(0), PLAYERCONTROL_SHORTCUT_TAXI); // rouz edit (Claude)
			Ped_SetObjectiveEntity((CPed*)FindPlayerPed(), OBJECTIVE_ENTER_CAR_AS_PASSENGER, GameLogic_pShortCutTaxi); // rouz edit (Claude)
			GameLogic_ShortCutState = SHORTCUT_GETTING_IN;
		}
		GameLogic_AbandonShortCutIfTaxiHasBeenMessedWith();
		GameLogic_AbandonShortCutIfPlayerMilesAway();
		break;
	case SHORTCUT_GETTING_IN:
		if (VEH(GameLogic_pShortCutTaxi)->pPassengers[0] == (CPed*)FindPlayerPed() ||
			VEH(GameLogic_pShortCutTaxi)->pPassengers[1] == (CPed*)FindPlayerPed() ||
			VEH(GameLogic_pShortCutTaxi)->pPassengers[2] == (CPed*)FindPlayerPed()) {
			VEH(GameLogic_pShortCutTaxi)->AutoPilot.m_nTempAction = TEMPACT_GOFORWARD;
			VEH(GameLogic_pShortCutTaxi)->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + 2500;
			Camera_SetFadeColour(0, 0, 0);
			Camera_Fade(2.5f, FADE_OUT);
			GameLogic_ShortCutState = SHORTCUT_TRANSITION;
			GameLogic_ShortCutTimer = (*Timer_GetTimeInMilliseconds()) + 3000;
			Messages_AddBigMessage(Text_Get(&TheText,"TAXI"), 4500, 1);
		}
		GameLogic_AbandonShortCutIfTaxiHasBeenMessedWith();
		break;
	case SHORTCUT_TRANSITION:
		if ((*Timer_GetTimeInMilliseconds()) > GameLogic_ShortCutTimer) {
			Timer_Suspend();
			//+ rouz edit (Claude)
			CVector2D destination2D;
			destination2D.x = GameLogic_ShortCutDestination.x;
			destination2D.y = GameLogic_ShortCutDestination.y;
			ColStore_RequestCollisionP(&destination2D);
			Streaming_LoadSceneCollisionP(&GameLogic_ShortCutDestination);
			Streaming_LoadSceneP(&GameLogic_ShortCutDestination);
			//- rouz edit (Claude)
			TheScripts_ClearSpaceForMissionEntityP(&GameLogic_ShortCutDestination, (CEntity*)GameLogic_pShortCutTaxi); // rouz edit (Claude)
			//+ rouz edit (Claude)
			Entity_Teleport((CEntity*)GameLogic_pShortCutTaxi, &GameLogic_ShortCutDestination);
			Placeable_SetHeading(Entity_GetPlaceable((CEntity*)GameLogic_pShortCutTaxi), DEGTORAD(GameLogic_ShortCutDestinationOrientation));
			Automobile_PlaceOnRoadProperly((CVehicle*)GameLogic_pShortCutTaxi); // rouz edit (Claude)
			PHYS(GameLogic_pShortCutTaxi)->m_vecMoveSpeed.x = MAT(GameLogic_pShortCutTaxi)->fx * 0.4f;
			PHYS(GameLogic_pShortCutTaxi)->m_vecMoveSpeed.y = MAT(GameLogic_pShortCutTaxi)->fy * 0.4f;
			PHYS(GameLogic_pShortCutTaxi)->m_vecMoveSpeed.z = MAT(GameLogic_pShortCutTaxi)->fz * 0.4f;
			//- rouz edit (Claude)
			GameLogic_ShortCutTimer = (*Timer_GetTimeInMilliseconds()) + 1500;
			Camera_SetFadeColour(0, 0, 0);
			Camera_Fade(1.0f, FADE_IN);
			GameLogic_ShortCutState = SHORTCUT_ARRIVING;
			Timer_Resume();
		}
		break;
	case SHORTCUT_ARRIVING:
		if ((*Timer_GetTimeInMilliseconds()) > GameLogic_ShortCutTimer) {
			World_Players[World_PlayerInFocus].m_nMoney = General_MaxInt(0, World_Players[World_PlayerInFocus].m_nMoney - SHORTCUT_TAXI_COST);
			Ped_SetObjectiveEntity((CPed*)FindPlayerPed(), OBJECTIVE_LEAVE_CAR, GameLogic_pShortCutTaxi); // rouz edit (Claude)
			PED(FindPlayerPed())->m_carInObjective = (CVehicle*)GameLogic_pShortCutTaxi; // rouz edit (Claude)
			GameLogic_ShortCutState = SHORTCUT_GETTING_OUT;
		}
		GameLogic_AbandonShortCutIfTaxiHasBeenMessedWith();
		break;
	case SHORTCUT_GETTING_OUT:
		if (VEH(GameLogic_pShortCutTaxi)->pPassengers[0] != (CPed*)FindPlayerPed() &&
			VEH(GameLogic_pShortCutTaxi)->pPassengers[1] != (CPed*)FindPlayerPed() &&
			VEH(GameLogic_pShortCutTaxi)->pPassengers[2] != (CPed*)FindPlayerPed()) {
			Pad_SetEnablePlayerControls(Pad_GetPad(0), PLAYERCONTROL_SHORTCUT_TAXI); // rouz edit (Claude)
			VEH(GameLogic_pShortCutTaxi)->AutoPilot.m_nCarMission = MISSION_CRUISE;
			VEH(GameLogic_pShortCutTaxi)->AutoPilot.m_nCruiseSpeed = 18;
			CarCtrl_JoinCarWithRoadSystem((CVehicle*)GameLogic_pShortCutTaxi); // rouz edit (Claude)
			VEH(GameLogic_pShortCutTaxi)->VehicleCreatedBy = RANDOM_VEHICLE;
			++CarCtrl_NumRandomCars;
			--CarCtrl_NumMissionCars;
						// Access raw storage through the C store or pool API
			Radar_ClearBlipForEntity(BLIP_CAR, CPool_GetIndex(Pools_GetVehiclePool(), GameLogic_pShortCutTaxi));
						GameLogic_ShortCutState = SHORTCUT_NONE;
			GameLogic_pShortCutTaxi = nil;
		}
		GameLogic_AbandonShortCutIfTaxiHasBeenMessedWith();
		break;
	}
}

void
GameLogic_AddShortCutPointAfterDeath(CVector point, float angle)
{
	if (GameLogic_NumAfterDeathStartPoints >= NUM_SHORTCUT_START_POINTS)
		return;
	GameLogic_AfterDeathStartPoints[GameLogic_NumAfterDeathStartPoints] = point;
	GameLogic_AfterDeathStartPointOrientation[GameLogic_NumAfterDeathStartPoints] = angle;
	GameLogic_NumAfterDeathStartPoints++;
}

void
GameLogic_AddShortCutDropOffPointForMission(CVector point, float angle)
{
	GameLogic_ShortCutDropOffForMission = point;
	GameLogic_ShortCutDropOffOrientationForMission = angle;
	GameLogic_MissionDropOffReadyToBeUsed = true;
}

void
GameLogic_RemoveShortCutDropOffPointForMission()
{
	GameLogic_MissionDropOffReadyToBeUsed = false;
}

void
GameLogic_AfterDeathArrestSetUpShortCutTaxi()
{
	if (!GameLogic_MissionDropOffReadyToBeUsed)
		return;
	// Find the nearest start point in C
	float fDistanceToPoint;
	CVector playerCoors = PlayerCoors(); // rouz edit (Claude)
	int nClosestPoint = GameLogic_FindClosestPoint((const float*)GameLogic_AfterDeathStartPoints, NUM_SHORTCUT_START_POINTS,
		playerCoors.x, playerCoors.y, playerCoors.z, &fDistanceToPoint);
	if (fDistanceToPoint < 100.0f)
		GameLogic_SetUpShortCut(GameLogic_AfterDeathStartPoints[nClosestPoint],
			GameLogic_AfterDeathStartPointOrientation[nClosestPoint],
			GameLogic_ShortCutDropOffForMission,
			GameLogic_ShortCutDropOffOrientationForMission);
	GameLogic_MissionDropOffReadyToBeUsed = false;
}

void
GameLogic_Save(uint8* buf, uint32* size)
{
INITSAVEBUF
		// Transfer save data through the C buffer API with explicit sizes
	WriteSaveBuf(&buf, &GameLogic_NumAfterDeathStartPoints, sizeof(GameLogic_NumAfterDeathStartPoints));
		*size += sizeof(GameLogic_NumAfterDeathStartPoints);
	for (int i = 0; i < NUM_SHORTCUT_START_POINTS; i++) {
				// Transfer save data through the C buffer API with explicit sizes
		WriteSaveBuf(&buf, &GameLogic_AfterDeathStartPoints[i].x, sizeof(GameLogic_AfterDeathStartPoints[i].x));
				*size += sizeof(GameLogic_AfterDeathStartPoints[i].x);
				// Transfer save data through the C buffer API with explicit sizes
		WriteSaveBuf(&buf, &GameLogic_AfterDeathStartPoints[i].y, sizeof(GameLogic_AfterDeathStartPoints[i].y));
				*size += sizeof(GameLogic_AfterDeathStartPoints[i].y);
				// Transfer save data through the C buffer API with explicit sizes
		WriteSaveBuf(&buf, &GameLogic_AfterDeathStartPoints[i].z, sizeof(GameLogic_AfterDeathStartPoints[i].z));
				*size += sizeof(GameLogic_AfterDeathStartPoints[i].z);
				// Transfer save data through the C buffer API with explicit sizes
		WriteSaveBuf(&buf, &GameLogic_AfterDeathStartPointOrientation[i], sizeof(GameLogic_AfterDeathStartPointOrientation[i]));
				*size += sizeof(GameLogic_AfterDeathStartPointOrientation[i]);
	}
VALIDATESAVEBUF(*size)
}

void
GameLogic_Load(uint8* buf, uint32 size)
{
INITSAVEBUF
		// Transfer save data through the C buffer API with explicit sizes
	ReadSaveBuf(&GameLogic_NumAfterDeathStartPoints, &buf, sizeof(GameLogic_NumAfterDeathStartPoints));
		for (int i = 0; i < NUM_SHORTCUT_START_POINTS; i++) {
				// Transfer save data through the C buffer API with explicit sizes
		ReadSaveBuf(&GameLogic_AfterDeathStartPoints[i].x, &buf, sizeof(GameLogic_AfterDeathStartPoints[i].x));
		ReadSaveBuf(&GameLogic_AfterDeathStartPoints[i].y, &buf, sizeof(GameLogic_AfterDeathStartPoints[i].y));
		ReadSaveBuf(&GameLogic_AfterDeathStartPoints[i].z, &buf, sizeof(GameLogic_AfterDeathStartPoints[i].z));
		ReadSaveBuf(&GameLogic_AfterDeathStartPointOrientation[i], &buf, sizeof(GameLogic_AfterDeathStartPointOrientation[i]));
			}
VALIDATESAVEBUF(size)
}

//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)

//+ rouz edit (Claude)
CVehicle *
GameLogic_GetShortCutTaxiVehicle(void)
{
	return (CVehicle*)GameLogic_pShortCutTaxi;
}
//- rouz edit (Claude)
