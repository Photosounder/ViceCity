//+ rouz edit (ChatGPT)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CPed CPed;
typedef struct CPlayerPed CPlayerPed;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CWanted CWanted;
#endif // rouz edit (Claude)

#include "Ped.h"

#ifdef __cplusplus // rouz edit (Claude)
class CPad;
class CCopPed;
class CPlayerPed; // rouz edit (Claude)
#endif // rouz edit (Claude)
struct CWanted;

//+ rouz edit (Claude)
// The player ped's own members, after those of CPed
#ifndef __cplusplus
typedef struct CCopPed CCopPed;
#endif
typedef struct CPlayerPedData {
	CWanted *m_pWanted;
	CCopPed *m_pArrestingCop;
	float m_fMoveSpeed;
	float m_fCurrentStamina;
	float m_fMaxStamina;
	float m_fStaminaProgress;
	int8 m_nSelectedWepSlot;
	bool m_bSpeedTimerFlag;
	uint8 m_nEvadeAmount;
	uint32 m_nSpeedTimer; // m_nStandStillTimer?
	uint32 m_nHitAnimDelayTimer; // m_nShotDelay?
	float m_fAttackButtonCounter;
	bool m_bHaveTargetSelected;	// may have better name
	CEntity *m_pEvadingFrom;	// is this CPhysical?
	int32 m_nTargettableObjects[4];
	uint32 m_nAdrenalineTime;
	uint8 m_nDrunkenness;             // Needed to work out whether we lost target this frame
	uint8 m_nFadeDrunkenness;
	uint8 m_nDrunkCountdown; //countdown in frames when the drunk effect ends
	bool m_bAdrenalineActive;
	bool m_bHasLockOnTarget;
	bool m_bCanBeDamaged;
	bool m_bNoPosForMeleeAttack;
	bool unk1;
	CVector m_vecSafePos[6]; // safe places from the player, for example behind a tree
	CPed *m_pPedAtSafePos[6];
	CPed *m_pMeleeList[6]; // reachable peds at each direction(6)
	int16 m_nAttackDirToCheck;
	float m_fWalkAngle; //angle between heading and walking direction
	float m_fFPSMoveHeading;
	RpAtomic* m_pMinigunTopAtomic; //atomic for the spinning part of the minigun model
	float m_fGunSpinSpeed; // for minigun
	float m_fGunSpinAngle;
	unsigned int m_nPadDownPressedInMilliseconds;
	unsigned int m_nLastBusFareCollected;
#ifdef FREE_CAM
	bool m_bFreeAimActive;
	CVector m_cachedCamSource;
	CVector m_cachedCamFront;
	CVector m_cachedCamUp;
#endif
} CPlayerPedData;
//- rouz edit (Claude)

//+ rouz edit (Claude)
// C implementation of the player ped, in PlayerPed.c
#ifndef __cplusplus
typedef struct CPad CPad;
#endif
#ifdef __cplusplus
extern "C" {
#endif
extern bool PlayerPed_bDontAllowWeaponChange;
#ifndef MASTER
extern bool PlayerPed_bDebugPlayerInfo;
#endif
extern const uint32 PlayerPed_nSaveStructSize;
void PlayerPed_Init(CPed *ped);
void PlayerPed_Destroy(CPed *ped);
void PlayerPed_ClearWeaponTargetImpl(CPed *ped);
void PlayerPed_MakeObjectTargettableImpl(CPed *ped, int32 handle);
void PlayerPed_AnnoyPlayerPed(CPed *ped, bool annoyedByPassingEntity);
void PlayerPed_ClearAdrenalineImpl(CPed *ped);
struct CPlayerInfo *PlayerPed_GetPlayerInfo(CPed *ped);
void PlayerPed_SetupPlayerPed(int32 index);
void PlayerPed_DeactivatePlayerPed(int32 index);
void PlayerPed_ReactivatePlayerPed(int32 index);
void PlayerPed_UseSprintEnergy(CPed *ped);
void PlayerPed_MakeChangesForNewWeaponType(CPed *ped, int32 weapon);
void PlayerPed_MakeChangesForNewWeaponSlotImpl(CPed *ped, int32 slot);
void PlayerPed_ReApplyMoveAnimsImpl(CPed *ped);
void PlayerPed_SetInitialStateImpl(CPed *ped);
void PlayerPed_SetRealMoveAnim(CPed *ped);
void PlayerPed_RestoreSprintEnergy(CPed *ped, float restoreSpeed);
float PlayerPed_DoWeaponSmoothSpray(CPed *ped);
void PlayerPed_DoStuffToGoOnFireImpl(CPed *ped);
bool PlayerPed_DoesTargetHaveToBeBroken(CPed *ped, CVector target, CWeaponData *weaponUsed);
void PlayerPed_RunningLand(CPed *ped, CPad *padUsed);
bool PlayerPed_IsThisPedAnAimingPriority(CPed *ped, CPed *suspect);
void PlayerPed_PlayerControlSniper(CPed *ped, CPad *padUsed);
void PlayerPed_ProcessWeaponSwitch(CPed *ped, CPad *padUsed);
void PlayerPed_PlayerControlM16(CPed *ped, CPad *padUsed);
void PlayerPed_PlayerControlFighter(CPed *ped, CPad *padUsed);
void PlayerPed_PlayerControl1stPersonRunAround(CPed *ped, CPad *padUsed);
void PlayerPed_KeepAreaAroundPlayerClear(CPed *ped);
void PlayerPed_EvaluateNeighbouringTarget(CPed *ped, CEntity *candidate, CEntity **targetPtr, float *lastCloseness, float distLimit, float angleOffset, bool lookToLeft, bool priority);
void PlayerPed_EvaluateTarget(CPed *ped, CEntity *candidate, CEntity **targetPtr, float *lastCloseness, float distLimit, float angleOffset, bool priority);
bool PlayerPed_CanIKReachThisTarget(CPed *ped, CVector target, CWeaponData *weapon, bool zRotImportant);
void PlayerPed_RotatePlayerToTrackTarget(CPed *ped);
bool PlayerPed_FindNextWeaponLockOnTarget(CPed *ped, CEntity *previousTarget, bool lookToLeft);
bool PlayerPed_FindWeaponLockOnTarget(CPed *ped);
void PlayerPed_ProcessAnimGroups(CPed *ped);
void PlayerPed_ProcessPlayerWeapon(CPed *ped, CPad *padUsed);
bool PlayerPed_MovementDisabledBecauseOfTargeting(CPed *ped);
void PlayerPed_PlayerControlZelda(CPed *ped, CPad *padUsed);
void PlayerPed_FindNewAttackPoints(CPed *ped);
void PlayerPed_ProcessControl(CPed *ped);
bool PlayerPed_DoesPlayerWantNewWeaponImpl(CPed *ped, int32 weapon, bool onlyIfSlotIsEmpty);
void PlayerPed_PlayIdleAnimations(CPed *ped, CPad *padUsed);
void PlayerPed_SetNearbyPedsToInteractWithPlayer(CPed *ped);
void PlayerPed_UpdateMeleeAttackers(CPed *ped);
void PlayerPed_RemovePedFromMeleeList(CPed *ped, CPed *victim);
void PlayerPed_GetMeleeAttackCoords(CPed *ped, CVector *coords, int8 dir, float dist);
int32 PlayerPed_FindMeleeAttackPoint(CPed *ped, CPed *victim, CVector *dist, uint32 *endOfAttackOut);
#ifdef COMPATIBLE_SAVES
void PlayerPed_SaveImpl(CPed *ped, uint8 **buf);
void PlayerPed_LoadImpl(CPed *ped, uint8 **buf);
#endif
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

//+ rouz edit (Claude)
// C entry points into CPlayerPed
#ifdef __cplusplus
extern "C" {
#endif
CPed *PlayerPed_AsPed(CPlayerPed *player);
CWanted *PlayerPed_GetWanted(CPlayerPed *player);
void PlayerPed_SetWantedLevelNoDrop(CPlayerPed *player, int32 level);
void PlayerPed_SetWantedLevel(CPlayerPed *player, int32 level); // rouz edit (Claude)
bool PlayerPed_DoesPlayerWantNewWeapon(CPlayerPed *player, int32 weaponType, bool inCar); // rouz edit (Claude)
void PlayerPed_DoStuffToGoOnFire(CPlayerPed *player);
void PlayerPed_MakeChangesForNewWeaponSlot(CPlayerPed *player, int32 slot);
void PlayerPed_ClearWeaponTarget(CPlayerPed *player);
//+ rouz edit (Claude)
void PlayerPed_Undress(CPlayerPed *player, const char *name);
void PlayerPed_Dress(CPlayerPed *player);
void PlayerPed_MakeObjectTargettable(CPlayerPed *player, int32 handle);
void PlayerPed_ClearAdrenaline(CPlayerPed *player);
struct CPlayerInfo * PlayerPed_GetPlayerInfoForThisPlayerPed(CPlayerPed *player);
void PlayerPed_SetInitialState(CPlayerPed *player);
//- rouz edit (Claude)
int8 *PlayerPed_GetSelectedWepSlotPtr(CPlayerPed *player);
float PlayerPed_GetMoveSpeed(CPlayerPed *player); // rouz edit (Claude)
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude)
//+ rouz edit (Claude)
// The C++ view of the player ped, forwarding to PlayerPed.c
class CPlayerPed : public CPed, public CPlayerPedData
{
public:
	CPlayerPed() : CPed(PEDTYPE_PLAYER1) { m_entClass = ENTCLASS_PLAYERPED; PlayerPed_Init(this); }
	~CPlayerPed() { m_entClass = ENTCLASS_PLAYERPED; PlayerPed_Destroy(this); }
	void SetMoveAnim_Impl() { };

	void ReApplyMoveAnims(void) { PlayerPed_ReApplyMoveAnimsImpl(this); }
	void ClearWeaponTarget(void) { PlayerPed_ClearWeaponTargetImpl(this); }
	void SetWantedLevel(int32 level) { PlayerPed_SetWantedLevel(this, level); }
	void SetWantedLevelNoDrop(int32 level) { PlayerPed_SetWantedLevelNoDrop(this, level); }
	void KeepAreaAroundPlayerClear(void) { PlayerPed_KeepAreaAroundPlayerClear(this); }
	void AnnoyPlayerPed(bool annoyed) { PlayerPed_AnnoyPlayerPed(this, annoyed); }
	void MakeChangesForNewWeapon(int32 slot) { PlayerPed_MakeChangesForNewWeaponSlotImpl(this, slot); }
	void MakeChangesForNewWeapon(eWeaponType weapon) { PlayerPed_MakeChangesForNewWeaponType(this, weapon); }
	void SetInitialState(void) { PlayerPed_SetInitialStateImpl(this); }
	void ProcessControl_Impl(void) { PlayerPed_ProcessControl(this); }
	void ClearAdrenaline(void) { PlayerPed_ClearAdrenalineImpl(this); }
	CPlayerInfo *GetPlayerInfoForThisPlayerPed() { return PlayerPed_GetPlayerInfo(this); }
	void SetRealMoveAnim(void) { PlayerPed_SetRealMoveAnim(this); }
	void DoStuffToGoOnFire(void) { PlayerPed_DoStuffToGoOnFireImpl(this); }
	void MakeObjectTargettable(int32 handle) { PlayerPed_MakeObjectTargettableImpl(this, handle); }
	bool DoesPlayerWantNewWeapon(eWeaponType weapon, bool onlyIfSlotIsEmpty) { return PlayerPed_DoesPlayerWantNewWeaponImpl(this, weapon, onlyIfSlotIsEmpty); }
	void RemovePedFromMeleeList(CPed *victim) { PlayerPed_RemovePedFromMeleeList(this, victim); }
	void GetMeleeAttackCoords(CVector &coords, int8 dir, float dist) { PlayerPed_GetMeleeAttackCoords(this, &coords, dir, dist); }
	int32 FindMeleeAttackPoint(CPed *victim, CVector &dist, uint32 &endOfAttackOut) { return PlayerPed_FindMeleeAttackPoint(this, victim, &dist, &endOfAttackOut); }

	static void SetupPlayerPed(int32 index) { PlayerPed_SetupPlayerPed(index); }
	static void DeactivatePlayerPed(int32 index) { PlayerPed_DeactivatePlayerPed(index); }
	static void ReactivatePlayerPed(int32 index) { PlayerPed_ReactivatePlayerPed(index); }

#ifdef COMPATIBLE_SAVES
	void Save_Impl(uint8*& buf) { PlayerPed_SaveImpl(this, &buf); }
	void Load_Impl(uint8*& buf) { PlayerPed_LoadImpl(this, &buf); }
#endif
};
//- rouz edit (Claude)
#endif // rouz edit (Claude)

//VALIDATE_SIZE(CPlayerPed, 0x5F0);
//- rouz edit (ChatGPT)

