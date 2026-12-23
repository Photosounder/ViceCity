//+ rouz edit (ChatGPT)
#pragma once
//+ rouz edit (Claude)
typedef struct CColModel CColModel;
typedef struct CEntity CEntity;
typedef struct CPlayerPed CPlayerPed;
typedef struct CVehicle CVehicle;
//- rouz edit (Claude)

#include "ColModel.h"

enum eWastedBustedState
{
	WBSTATE_PLAYING,
	WBSTATE_WASTED,
	WBSTATE_BUSTED,
	WBSTATE_FAILED_CRITICAL_MISSION,
};
typedef enum eWastedBustedState eWastedBustedState; // rouz edit (Claude)

enum eBustedAudioState
{
	BUSTEDAUDIO_NONE,
	BUSTEDAUDIO_LOADING,
	BUSTEDAUDIO_DONE
};
typedef enum eBustedAudioState eBustedAudioState; // rouz edit (Claude)

//+ rouz edit (Claude)
// Fields of CPlayerInfo
#define CPLAYERINFO_FIELDS \
	CPlayerPed *m_pPed; \
	CVehicle *m_pRemoteVehicle; \
	CColModel m_ColModel; \
	CVehicle *m_pVehicleEx; /* vehicle using the col model above */ \
	char m_aPlayerName[70]; \
	int32 m_nMoney; \
	int32 m_nVisibleMoney; \
	int32 m_nCollectedPackages; \
	int32 m_nTotalPackages; \
	uint32 m_nLastBumpPlayerCarTimer; \
	uint32 m_nUnusedTaxiTimer; \
	bool m_bUnusedTaxiThing; \
	uint32 m_nNextSexFrequencyUpdateTime; \
	uint32 m_nNextSexMoneyUpdateTime; \
	int32 m_nSexFrequency; \
	CCivilianPed *m_pHooker; \
	int8 m_WBState; /* eWastedBustedState */ \
	uint32 m_nWBTime; \
	bool m_bInRemoteMode; \
	bool field_D5; \
	bool field_D6; \
	uint32 m_nTimeLostRemoteCar; \
	uint32 m_nTimeLastHealthLoss; \
	uint32 m_nTimeLastArmourLoss; \
	uint32 m_nTimeTankShotGun; \
	int32 m_nUpsideDownCounter; \
	int32 field_EC; \
	int32 m_nTimeCarSpentOnTwoWheels; \
	float m_nDistanceCarTravelledOnTwoWheels; \
	int32 m_nTimeNotFullyOnGround; \
	int32 m_nTimeSpentOnWheelie; \
	float m_nDistanceTravelledOnWheelie; \
	int32 m_nTimeSpentOnStoppie; \
	float m_nDistanceTravelledOnStoppie; \
	int32 m_nCancelWheelStuntTimer; \
	int32 m_nLastTimeCarSpentOnTwoWheels; \
	float m_nLastDistanceCarTravelledOnTwoWheels; \
	int32 m_nLastTimeSpentOnWheelie; \
	float m_nLastDistanceTravelledOnWheelie; \
	int32 m_nLastTimeSpentOnStoppie; \
	float m_nLastDistanceTravelledOnStoppie; \
	int16 m_nTrafficMultiplier; \
	int16 field_12A; \
	float m_fRoadDensity; \
	uint32 m_nPreviousTimeRewardedForExplosion; \
	uint32 m_nExplosionsSinceLastReward; \
	uint32 m_nHavocLevel; \
	float m_fMediaAttention; \
	bool m_bInfiniteSprint; \
	bool m_bFastReload; \
	bool m_bFireproof; \
	uint8 m_nMaxHealth; \
	uint8 m_nMaxArmour; \
	bool m_bGetOutOfJailFree; \
	bool m_bGetOutOfHospitalFree; \
	bool m_bDriveByAllowed; \
	uint8 m_nBustedAudioStatus; \
	int16 m_nCurrentBustedAudio;
#ifdef GTA_PC
#define CPLAYERINFO_SKIN_FIELDS \
	char m_aSkinName[32]; \
	RwTexture *m_pSkinTexture;
#else
#define CPLAYERINFO_SKIN_FIELDS
#endif
typedef struct CCivilianPed CCivilianPed;
typedef struct CPlayerInfo {
	CPLAYERINFO_FIELDS
	CPLAYERINFO_SKIN_FIELDS
} CPlayerInfo;
// The field layout (64-bit values, GTA_PC skin fields included)
#if defined(GTA_PC)
#include "Validate.h" // rouz edit (Claude): REVC_STATIC_ASSERT works in both C and C++
REVC_STATIC_ASSERT(sizeof(void*) != 8 || (sizeof(CPlayerInfo) == 416 && offsetof(CPlayerInfo, m_nMoney) == 200 && offsetof(CPlayerInfo, m_pSkinTexture) == 408), "CPlayerInfo C layout");
#endif
//- rouz edit (Claude)

//+ rouz edit (Claude)
// CPlayerInfo's implementation, in PlayerInfo.c; the CVector lookups return through an out-parameter or a const pointer
typedef struct CPed CPed;
#ifdef __cplusplus
extern "C" {
#endif
CPlayerPed *FindPlayerPed(void);
CVehicle *FindPlayerVehicle(void);
CVehicle *FindPlayerTrain(void);
CEntity *FindPlayerEntity(void);
float FindPlayerHeading(void);
void PlayerInfo_GetPlayerCoors(CVector *out);
void PlayerInfo_GetPlayerSpeed(CVector *out);
void PlayerInfo_GetCentreOfWorld(int32 player, CVector *out);
void PlayerInfo_GetPos(CPlayerInfo *player, CVector *out);
const CVector *PlayerInfo_GetPosP(CPlayerInfo *player);
const CVector *PlayerInfo_FindPlayerSpeedP(void);
const CVector *PlayerInfo_FindPlayerCentreOfWorldP(int32 player);
const CVector *PlayerInfo_FindPlayerCentreOfWorld_NoSniperShiftP(void);
void PlayerInfo_LoadPlayerSkin(CPlayerInfo *player);
void PlayerInfo_SetPlayerSkin(CPlayerInfo *player, const char *skin);
void PlayerInfo_DeletePlayerSkin(CPlayerInfo *player);
void PlayerInfo_MakePlayerSafe(CPlayerInfo *player, bool toggle);
void PlayerInfo_KillPlayer(CPlayerInfo *player);
void PlayerInfo_ArrestPlayer(CPlayerInfo *player);
bool PlayerInfo_InVehicle(CPlayerInfo *player);
CVehicle *PlayerInfo_GetVehicle(CPlayerInfo *player);
void PlayerInfo_Construct(CPlayerInfo *player);
void PlayerInfo_Destruct(CPlayerInfo *player);
void PlayerInfo_Assign(CPlayerInfo *player, const CPlayerInfo *other);
void PlayerInfo_Clear(CPlayerInfo *player);
void PlayerInfo_Process(CPlayerInfo *player);
bool PlayerInfo_IsPlayerInRemoteMode(CPlayerInfo *player);
void PlayerInfo_PlayerFailedCriticalMission(CPlayerInfo *player);
void PlayerInfo_BlowUpRCBuggy(CPlayerInfo *player, bool actually);
void PlayerInfo_CancelPlayerEnteringCars(CPlayerInfo *player, CVehicle *car);
bool PlayerInfo_IsRestartingAfterDeath(CPlayerInfo *player);
bool PlayerInfo_IsRestartingAfterArrest(CPlayerInfo *player);
void PlayerInfo_EvaluateCarPosition(CPlayerInfo *player, CEntity *carToTest, CPed *ped, float carBoundCentrePedDist, float *lastCloseness, CVehicle **closestCarOutput);
void PlayerInfo_LoadPlayerInfo(CPlayerInfo *player, uint8 *buf, uint32 size);
void PlayerInfo_SavePlayerInfo(CPlayerInfo *player, uint8 *buf, uint32 *size);
void PlayerInfo_FindClosestCarSectorList(CPlayerInfo *player, void *carList, CPed *ped, float unk1, float unk2, float unk3, float unk4, float *lastCloseness, CVehicle **closestCarOutput);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
//- rouz edit (ChatGPT)
