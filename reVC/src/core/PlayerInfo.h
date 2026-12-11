//+ rouz edit (ChatGPT)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CColModel CColModel;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CEntity CEntity;
typedef struct CPlayerPed CPlayerPed;
typedef struct CVehicle CVehicle;
#endif // rouz edit (Claude)

#include "ColModel.h"

enum eWastedBustedState
{
	WBSTATE_PLAYING,
	WBSTATE_WASTED,
	WBSTATE_BUSTED,
	WBSTATE_FAILED_CRITICAL_MISSION,
};
#ifndef __cplusplus // rouz edit (Claude)
typedef enum eWastedBustedState eWastedBustedState;
#endif // rouz edit (Claude)

enum eBustedAudioState
{
	BUSTEDAUDIO_NONE,
	BUSTEDAUDIO_LOADING,
	BUSTEDAUDIO_DONE
};
#ifndef __cplusplus // rouz edit (Claude)
typedef enum eBustedAudioState eBustedAudioState;
#endif // rouz edit (Claude)

//+ rouz edit (Claude)
// Fields of CPlayerInfo, shared with C: C sees a struct with these fields, C++ a class that derives from CPlayerInfoData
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
#ifdef __cplusplus
class CEntity;
class CPed;
class CVehicle;
class CPlayerPed;
class CCivilianPed;
typedef struct CPlayerInfoData {
	CPLAYERINFO_FIELDS
	CPLAYERINFO_SKIN_FIELDS
} CPlayerInfoData;
#else
typedef struct CCivilianPed CCivilianPed;
typedef struct CPlayerInfo {
	CPLAYERINFO_FIELDS
	CPLAYERINFO_SKIN_FIELDS
} CPlayerInfo;
#endif
// The C and C++ views must lay the fields out identically (checked by each language; 64-bit values, GTA_PC skin fields included)
#if defined(GTA_PC) && !defined(__cplusplus)
#include <stddef.h>
_Static_assert(sizeof(void*) != 8 || (sizeof(CPlayerInfo) == 416 && offsetof(CPlayerInfo, m_nMoney) == 200 && offsetof(CPlayerInfo, m_pSkinTexture) == 408), "CPlayerInfo C layout");
#endif
//- rouz edit (Claude)

//+ rouz edit (Claude)
// CPlayerInfo's implementation, in PlayerInfo.c; the lookups returning a CVector by value or by reference stay C++ inlines over C variants
#ifdef __cplusplus
class CPlayerInfo;
extern "C" {
#else
typedef struct CPed CPed;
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

#ifdef __cplusplus
class CPlayerInfo : public CPlayerInfoData
{
public:
	CPlayerInfo(void) { PlayerInfo_Construct(this); }
	~CPlayerInfo(void) { PlayerInfo_Destruct(this); }
	CPlayerInfo &operator=(const CPlayerInfo &other) { PlayerInfo_Assign(this, &other); return *this; }

	void MakePlayerSafe(bool toggle) { PlayerInfo_MakePlayerSafe(this, toggle); }
	const CVector &GetPos() { return *PlayerInfo_GetPosP(this); }
	void Process(void) { PlayerInfo_Process(this); }
	void KillPlayer(void) { PlayerInfo_KillPlayer(this); }
	void ArrestPlayer(void) { PlayerInfo_ArrestPlayer(this); }
	bool IsPlayerInRemoteMode(void) { return PlayerInfo_IsPlayerInRemoteMode(this); }
	void PlayerFailedCriticalMission(void) { PlayerInfo_PlayerFailedCriticalMission(this); }
	void Clear(void) { PlayerInfo_Clear(this); }
	void BlowUpRCBuggy(bool actually) { PlayerInfo_BlowUpRCBuggy(this, actually); }
	void CancelPlayerEnteringCars(CVehicle *car) { PlayerInfo_CancelPlayerEnteringCars(this, car); }
	bool IsRestartingAfterDeath(void) { return PlayerInfo_IsRestartingAfterDeath(this); }
	bool IsRestartingAfterArrest(void) { return PlayerInfo_IsRestartingAfterArrest(this); }
	void EvaluateCarPosition(CEntity *car, CPed *ped, float dist, float *lastCloseness, CVehicle **closest) { PlayerInfo_EvaluateCarPosition(this, car, ped, dist, lastCloseness, closest); }
	void LoadPlayerInfo(uint8 *buf, uint32 size) { PlayerInfo_LoadPlayerInfo(this, buf, size); }
	void SavePlayerInfo(uint8 *buf, uint32* size) { PlayerInfo_SavePlayerInfo(this, buf, size); }
	void FindClosestCarSectorList(CPtrList &list, CPed *ped, float unk1, float unk2, float unk3, float unk4, float *lastCloseness, CVehicle **closest) { PlayerInfo_FindClosestCarSectorList(this, &list, ped, unk1, unk2, unk3, unk4, lastCloseness, closest); }

#ifdef GTA_PC
	void LoadPlayerSkin() { PlayerInfo_LoadPlayerSkin(this); }
	void SetPlayerSkin(const char *skin) { PlayerInfo_SetPlayerSkin(this, skin); }
	void DeletePlayerSkin() { PlayerInfo_DeletePlayerSkin(this); }
#endif
};
static_assert(sizeof(CPlayerInfo) == sizeof(CPlayerInfoData), "CPlayerInfo must hold no data beyond CPlayerInfoData so C sees the same layout");
#ifdef GTA_PC
static_assert(sizeof(void*) != 8 || (sizeof(CPlayerInfo) == 416 && offsetof(CPlayerInfoData, m_nMoney) == 200 && offsetof(CPlayerInfoData, m_pSkinTexture) == 408), "CPlayerInfo C++ layout");
#endif

static inline CVector FindPlayerCoors(void) { CVector v; PlayerInfo_GetPlayerCoors(&v); return v; }
static inline const CVector &FindPlayerSpeed(void) { return *PlayerInfo_FindPlayerSpeedP(); }
static inline const CVector &FindPlayerCentreOfWorld(int32 player) { return *PlayerInfo_FindPlayerCentreOfWorldP(player); }
static inline const CVector &FindPlayerCentreOfWorld_NoSniperShift(void) { return *PlayerInfo_FindPlayerCentreOfWorld_NoSniperShiftP(); }
#endif
//- rouz edit (Claude)
//- rouz edit (ChatGPT)
