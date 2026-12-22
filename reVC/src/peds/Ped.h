//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CEntity CEntity;
typedef struct CPedData CPedData;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CPed CPed;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CAnimBlendAssociation CAnimBlendAssociation;
typedef struct CObject CObject; // rouz edit (Claude)
#endif // rouz edit (Claude)

#include "RwHelper.h"
#include "AnimManager.h"
#include "Crime.h"
#include "EventList.h"
#include "PedIK.h"
#include "PedType.h"
#include "Physical.h"
#include "Weapon.h"
#include "WeaponInfo.h"
#include "PathFind.h"
#include "Collision.h"

#include "PedConstants.h" // rouz edit (ChatGPT)
#define CHECK_NEARBY_THINGS_MAX_DIST	15.0f
#define ENTER_CAR_MAX_DIST	30.0f
#define CAN_SEE_ENTITY_ANGLE_THRESHOLD	DEGTORAD(60.0f)

struct CAccident;
#ifdef __cplusplus // rouz edit (Claude)
class CObject;
#endif // rouz edit (Claude)
struct CFire;
struct AnimBlendFrameData;
struct CAnimBlendAssociation;
#ifdef __cplusplus // rouz edit (Claude)
struct CPedAttractor; // rouz edit (Claude)
#endif // rouz edit (Claude)

#include "PedAudioData.h"

enum
{
	ATTACK_IN_PROGRESS,
	CANT_ATTACK,
	WATCH_UNTIL_HE_DISAPPEARS,
};
#ifndef __cplusplus // rouz edit (Claude)
typedef struct FightMove FightMove;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef enum FightState FightState;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef enum FightMoveHitLevel FightMoveHitLevel;
#endif // rouz edit (Claude)


enum FightState {
	FIGHTSTATE_MOVE_FINISHED = -2,
	FIGHTSTATE_JUST_ATTACKED,
	FIGHTSTATE_NO_MOVE,
	FIGHTSTATE_1
};
#ifndef __cplusplus // rouz edit (Claude)
typedef enum ePedPieceTypes ePedPieceTypes;
#endif // rouz edit (Claude)

enum
{
	ENDFIGHT_NORMAL,
	ENDFIGHT_WITH_A_STEP,
	ENDFIGHT_FAST
};
#ifndef __cplusplus // rouz edit (Claude)
typedef enum PedLineUpPhase PedLineUpPhase;
#endif // rouz edit (Claude)


enum FightMoveHitLevel
{
	HITLEVEL_NULL,
	HITLEVEL_GROUND,
	HITLEVEL_LOW,
	HITLEVEL_MEDIUM,
	HITLEVEL_HIGH
};

struct FightMove
{
	AnimationId animId;
	float startFireTime;
	float endFireTime;
	float comboFollowOnTime;
	float strikeRadius;
	float extendReachMultiplier;
	uint8 hitLevel; // FightMoveHitLevel
	uint8 damage;
	uint8 flags;
};
#ifndef __cplusplus // rouz edit (Claude)
typedef enum PedOnGroundState PedOnGroundState;
#endif // rouz edit (Claude)

// TODO: This is eFightState on mobile.
#include "PedStates.h"

enum ePedPieceTypes
{
	PEDPIECE_TORSO,
	PEDPIECE_MID,
	PEDPIECE_LEFTARM,
	PEDPIECE_RIGHTARM,
	PEDPIECE_LEFTLEG,
	PEDPIECE_RIGHTLEG,
	PEDPIECE_HEAD,
};

#include "PedWaitStates.h"

#include "PedObjectives.h"

enum PedLineUpPhase {
	LINE_UP_TO_CAR_START,
	LINE_UP_TO_CAR_END,
	LINE_UP_TO_CAR_2, // Buggy. Used for cops arresting you from passenger door
	LINE_UP_TO_CAR_FALL
};

enum PedOnGroundState {
	NO_PED,
	PED_IN_FRONT_OF_ATTACKER,
	PED_ON_THE_FLOOR,
	PED_DEAD_ON_THE_FLOOR
};

#include "PointBlank.h"
#include "PedFormation.h"





//+ rouz edit (Claude): C linkage, Pad.c sets it
#ifdef __cplusplus
extern "C" {
#endif
extern float gfTommyFatness;
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude)
class CVehicle;
#endif // rouz edit (Claude)

#include "PedData.h"
#include "PedLogic.h"

//+ rouz edit (Claude)
// CPed's talking, in PedChat.c
#ifdef __cplusplus
extern "C" {
#endif
bool Ped_ServiceTalkingWhenDead(CEntity *ped);
void Ped_ServiceTalking(CEntity *ped);
void Ped_Say(CEntity *ped, uint16 audio);
bool Ped_RunToReportCrime(CPed *ped, int32 crimeToReport); // rouz edit (Claude): in CivilianPed.c
void Ped_DeadPedMakesTyresBloody(CPed *ped); // rouz edit (Claude): in Automobile.c
extern bool Ped_bNastyLimbsCheat, Ped_bFannyMagnetCheat, Ped_bPedCheat3; // rouz edit (Claude): the CPed cheat statics
//+ rouz edit (Claude)
// The pickups a dead ped leaves, in Pickups.c
void Ped_CreateDeadPedMoney(CPed *ped);
void Ped_CreateDeadPedWeaponPickups(CPed *ped);
void Ped_CreateDeadPedPickupCoors(CPed *ped, float *x, float *y, float *z);
void Ped_GrantAmmo(CPed *ped, int32 weaponType, uint32 ammo);
//- rouz edit (Claude)
#ifndef MASTER
// The debug display, in PedDebug.c
void Ped_SwitchDebugDisplay(void);
int Ped_GetDebugDisplay(void);
void Ped_DebugRenderOnePedText(CEntity *ped);
#endif
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude)
class CPed : public CPhysical, public CPedData
{
public:
	//+ rouz edit (Claude)
	// No vtable: these dispatch on m_entClass in EntityDispatch.cpp
	void Load(uint8*& buf);
	void Save(uint8*& buf);
	void SetMoveAnim(void);
	//- rouz edit (Claude)

	CPed(uint32 pedType);
	~CPed(void);

	void DeleteRwObject_Impl();
	void SetModelIndex_Impl(uint32 mi);
	void ProcessControl_Impl(void);
	void Teleport_Impl(CVector);
	void PreRender_Impl(void);
	void Render_Impl(void);
	bool SetupLighting_Impl(void);
	void RemoveLighting_Impl(bool);
	void FlagToDestroyWhenNextProcessed_Impl(void);
	int32 ProcessEntityCollision_Impl(CEntity*, CColPoint*);

	void SetMoveAnim_Impl(void);

	void AddWeaponModel(int id);
	void AimGun(void);
	void KillPedWithCar(CVehicle *veh, float impulse);
	void Say(uint16 audio) { Ped_Say(this, audio); } // rouz edit (Claude)
	void Say(uint16 audio, int32 time);
	void SetLookFlag(CEntity* target, bool keepTryingToLook, bool cancelPrevious = false);
	void SetLookFlag(float direction, bool keepTryingToLook, bool cancelPrevious = false);
	void SetLookTimer(int time);
	void SetDie(AnimationId anim = ANIM_STD_KO_FRONT, float arg1 = 4.0f, float arg2 = 0.0f);
	void SetDead(void);
	void ApplyHeadShot(eWeaponType weaponType, CVector pos, bool evenOnPlayer);
	void RemoveBodyPart(PedNode nodeId, int8 direction);
	bool OurPedCanSeeThisOne(CEntity *target, bool shootablesDoBlock = false);
	void Avoid(void);
	void Attack(void);
	void ClearAimFlag(void);
	void ClearLookFlag(void);
	void RestorePreviousState(void);
	void ClearAttack(void);
	bool IsPedHeadAbovePos(float zOffset);
	void RemoveWeaponModel(int modelId);
	void SetCurrentWeapon(eWeaponType weaponType);
	void SetCurrentWeapon(int weapon);
	void Duck(void);
	void ClearDuck(bool = false);
	void ClearPointGunAt(void);
	void BeingDraggedFromCar(void);
	void RestartNonPartialAnims(void);
	void LineUpPedWithCar(PedLineUpPhase phase);
	void SetPedPositionInCar(void);
	void PlayFootSteps(void);
	void QuitEnteringCar(void);
	void BuildPedLists(void);
	int32 GiveWeapon(eWeaponType weaponType, uint32 ammo, bool unused = true);
	void CalculateNewOrientation(void);
	float WorkOutHeadingForMovingFirstPerson(float);
	void CalculateNewVelocity(void);
	bool CanSeeEntity(CEntity*, float threshold = CAN_SEE_ENTITY_ANGLE_THRESHOLD);
	void RestorePreviousObjective(void);
	void SetIdle(void);
#ifdef _MSC_VER
#if _MSC_VER >= 1920 && _MSC_VER < 1929
	__declspec(noinline) // workaround for a compiler bug, hooray MS :P
#endif
#endif
	void SetObjective(eObjective, void*);
	void SetObjective(eObjective);
	void SetObjective(eObjective, int16, int16);
	void SetObjective(eObjective, CVector);
	void SetObjective(eObjective, float, const CVector&);
	void ClearChat(void);
	void InformMyGangOfAttack(CEntity*);
	void ReactToAttack(CEntity*);
	void SetDuck(uint32, bool = false);
	void RegisterThreatWithGangPeds(CEntity*);
	bool TurnBody(void);
	void Chat(void);
	void CheckAroundForPossibleCollisions(void);
	void SetSeek(CVector, float);
	void SetSeek(CEntity*, float);
	bool MakePhonecall(void);
	bool FacePhone(void);
	CPed *CheckForDeadPeds(void);
	bool CheckForExplosions(CVector2D &area);
	CPed *CheckForGunShots(void);
	uint8 CheckForPointBlankPeds(CPed*);
	bool CheckIfInTheAir(void);
	void ClearAll(void);
	void SetPointGunAt(CEntity*);
	bool Seek(void);
	bool SetWanderPath(int8);
	bool SetFollowPath(CVector dest, float radius, eMoveState state, CEntity*, CEntity*, int);
	bool SetFollowPathStatic(void);
	bool SetFollowPathDynamic(void);
	void ClearAttackByRemovingAnim(void);
	void SetStoredState(void);
	void StopNonPartialAnims(void);
	bool InflictDamage(CEntity*, eWeaponType, float, ePedPieceTypes, uint8);
	void ClearFlee(void);
	void ClearFall(void);
	void SetGetUp(void);
	void ClearInvestigateEvent(void);
	void ClearLeader(void);
	void ClearLook(void);
	void ClearObjective(void);
	void ClearPause(void);
	void ClearSeek(void);
	void ClearWeapons(void);
	void RestoreGunPosition(void);
	void RestoreHeadingRate(void);
	void SetAimFlag(CEntity* to);
	void SetAimFlag(float angle);
	void SetAmmo(eWeaponType weaponType, uint32 ammo);
	void SetEvasiveStep(CPhysical*, uint8);
	void GrantAmmo(eWeaponType, uint32);
	void SetEvasiveDive(CPhysical*, uint8);
	void SetAttack(CEntity*);
	void StartFightAttack(uint8);
	void SetWaitState(eWaitState, void*);
	bool FightStrike(CVector&, bool);
	void FightHitPed(CPed*, CVector&, CVector&, int16);
	int32 ChooseAttackPlayer(uint8, bool);
	int32 ChooseAttackAI(uint8, bool);
	int GetLocalDirection(const CVector2D &);
	void StartFightDefend(uint8, uint8, uint8);
	void PlayHitSound(CPed*);
	void SetFall(int, AnimationId, uint8);
	void SetFlee(CEntity*, int);
	void SetFlee(CVector2D const &, int);
	void RemoveDrivebyAnims(void);
	void RemoveInCarAnims(void);
	void CollideWithPed(CPed*);
	void SetDirectionToWalkAroundObject(CEntity*);
	bool SetDirectionToWalkAroundVehicle(CVehicle*);
	void RemoveWeaponAnims(int, float);
	void CreateDeadPedMoney(void) { Ped_CreateDeadPedMoney(this); } // rouz edit (Claude)
	void CreateDeadPedWeaponPickups(void) { Ped_CreateDeadPedWeaponPickups(this); } // rouz edit (Claude)
	void CreateDeadPedPickupCoors(float *x, float *y, float *z) { Ped_CreateDeadPedPickupCoors(this, x, y, z); } // rouz edit (Claude)
	void SetAttackTimer(uint32);
	void SetBeingDraggedFromCar(CVehicle*, uint32, bool);
	void SetRadioStation(void);
	void SetBuyIceCream(void);
	void SetChat(CEntity*, uint32);
	void DeadPedMakesTyresBloody(void) { Ped_DeadPedMakesTyresBloody(this); } // rouz edit (Claude): in Automobile.c
	bool DuckAndCover(void);
	void EndFight(uint8);
	void EnterCar(void);
	uint8 GetNearestTrainPedPosition(CVehicle*, CVector&);
	uint8 GetNearestTrainDoor(CVehicle*, CVector&);
	void ExitCar(void);
	void Fight(void);
	bool FindBestCoordsFromNodes(CVector, CVector*);
	void Wait(void);
	void ProcessObjective(void);
	CVector *SeekFollowingPath(void);
	void Flee(void);
	void FollowPath(void);
	CVector GetFormationPosition(void);
	void GetNearestDoor(CVehicle*, CVector&);
	bool GetNearestPassengerDoor(CVehicle*, CVector&);
	int GetNextPointOnRoute(void);
	int GetWeaponSlot(eWeaponType);
	bool CanWeRunAndFireWithWeapon(void);
	void GoToNearestDoor(CVehicle*);
	bool HaveReachedNextPointOnRoute(float);
	void Idle(void);
	void InTheAir(void);
	void SetLanding(void);
	void InvestigateEvent(void);
	bool IsPedDoingDriveByShooting(void);
	bool IsRoomToBeCarJacked(void);
	void SetInvestigateEvent(eEventType, CVector2D, float, uint16, float);
	bool LookForInterestingNodes(void);
	void LookForSexyCars(void);
	void LookForSexyPeds(void);
	void Mug(void);
	void MoveHeadToLook(void);
	void Pause(void);
	void ProcessBuoyancy(void);
	void ServiceTalking(void) { Ped_ServiceTalking(this); } // rouz edit (Claude)
	void SetJump(void);
	void WanderPath(void);
	void ReactToPointGun(CEntity*);
	void SeekCar(void);
	bool PositionPedOutOfCollision(void);
	bool PositionAnyPedOutOfCollision(void);
	bool RunToReportCrime(eCrimeType crime) { return Ped_RunToReportCrime(this, crime); } // rouz edit (Claude)
	bool PlacePedOnDryLand(void);
	bool PossiblyFindBetterPosToSeekCar(CVector*, CVehicle*);
	void UpdateFromLeader(void);
	uint32 ScanForThreats(void);
	void SetEnterCar(CVehicle*, uint32);
	bool WarpPedToNearEntityOffScreen(CEntity*);
	void SetExitCar(CVehicle*, uint32);
	void SetFormation(eFormation);
	bool WillChat(CPed*);
	void SetEnterCar_AllClear(CVehicle*, uint32, uint32);
	void SetSolicit(uint32 time);
	void ScanForInterestingStuff(void);
	void WarpPedIntoCar(CVehicle*);
	void SetCarJack(CVehicle*);
	bool WarpPedToNearLeaderOffScreen(void);
	void Solicit(void);
	void SetExitBoat(CVehicle*);
	void ClearFollowPath();
	void GiveDelayedWeapon(eWeaponType weapon, uint32 ammo);
	void RequestDelayedWeapon();
	void AddInCarAnims(CVehicle* car, bool isDriver);
	bool CanBeDamagedByThisGangMember(CPed*);
	void AnswerMobile(void);
	void BuyIceCream(void);
	void CheckThreatValidity(void);
	void ClearAnswerMobile(void);
	void SetAnswerMobile(void);
	void AttachPedToEntity(CEntity*, CVector, uint16, float, eWeaponType);
	void DettachPedFromEntity();
	void PedShuffle();
	void DriveVehicle();
	void PositionAttachedPed();
	bool CanUseTorsoWhenLooking();
	void ScanForDelayedResponseThreats();

	// Static methods
	static CVector GetLocalPositionToOpenCarDoor(CVehicle *veh, uint32 component, float offset);
	static CVector GetPositionToOpenCarDoor(CVehicle *veh, uint32 component, float seatPosMult);
	static CVector GetPositionToOpenCarDoor(CVehicle* veh, uint32 component);
	static void Initialise(void);
	static void SetAnimOffsetForEnterOrExitVehicle(void);
	static void LoadFightData(void);

	// Callbacks
	static void PedGetupCB(CAnimBlendAssociation *assoc, void *arg);
	static void PedStaggerCB(CAnimBlendAssociation *assoc, void *arg);
	static void PedEvadeCB(CAnimBlendAssociation *assoc, void *arg);
	static void FinishDieAnimCB(CAnimBlendAssociation *assoc, void *arg);
	static void FinishedWaitCB(CAnimBlendAssociation *assoc, void *arg);
	static void FinishLaunchCB(CAnimBlendAssociation *assoc, void *arg);
	static void FinishHitHeadCB(CAnimBlendAssociation *assoc, void *arg);
	static void PedAnimGetInCB(CAnimBlendAssociation *assoc, void *arg);
	static void PedAnimDoorOpenCB(CAnimBlendAssociation *assoc, void *arg);
	static void PedAnimPullPedOutCB(CAnimBlendAssociation *assoc, void *arg);
	static void PedAnimDoorCloseCB(CAnimBlendAssociation *assoc, void *arg);
	static void PedSetInCarCB(CAnimBlendAssociation *assoc, void *arg);
	static void PedSetOutCarCB(CAnimBlendAssociation *assoc, void *arg);
	static void PedAnimAlignCB(CAnimBlendAssociation *assoc, void *arg);
	static void PedSetDraggedOutCarCB(CAnimBlendAssociation *assoc, void *arg);
	static void PedAnimStepOutCarCB(CAnimBlendAssociation *assoc, void *arg);
	static void PedSetInTrainCB(CAnimBlendAssociation *assoc, void *arg);
#ifdef GTA_TRAIN
	static void PedSetOutTrainCB(CAnimBlendAssociation *assoc, void *arg);
#endif
	static void FinishedAttackCB(CAnimBlendAssociation *assoc, void *arg);
	static void FinishedReloadCB(CAnimBlendAssociation *assoc, void *arg);
	static void FinishFightMoveCB(CAnimBlendAssociation *assoc, void *arg);
	static void PedAnimDoorCloseRollingCB(CAnimBlendAssociation *assoc, void *arg);
	static void FinishJumpCB(CAnimBlendAssociation *assoc, void *arg);
	static void PedLandCB(CAnimBlendAssociation *assoc, void *arg);
	static void RestoreHeadingRateCB(CAnimBlendAssociation *assoc, void *arg);
	static void PedSetQuickDraggedOutCarPositionCB(CAnimBlendAssociation *assoc, void *arg);
	static void PedSetDraggedOutCarPositionCB(CAnimBlendAssociation *assoc, void *arg);
	static void DeleteSunbatheIdleAnimCB(CAnimBlendAssociation *assoc, void *arg);
	static void PedSetPreviousStateCB(CAnimBlendAssociation *assoc, void *arg);
	static void PedAnimShuffleCB(CAnimBlendAssociation *assoc, void *arg);
	static void PedSetGetInCarPositionCB(CAnimBlendAssociation* assoc, void* arg);

	bool IsPlayer(void) const;
	bool IsFemale(void) { return m_nPedType == PEDTYPE_CIVFEMALE || m_nPedType == PEDTYPE_PROSTITUTE; }
	bool UseGroundColModel(void);
	bool CanSetPedState(void);
	bool IsPedInControl(void);
	bool CanPedDriveOff(void);
	bool CanBeDeleted(void);
	bool CanBeDeletedEvenInVehicle(void);
	bool CanStrafeOrMouseControl(void);
	bool CanPedReturnToState(void);
	void SetMoveState(eMoveState);
	bool IsTemporaryObjective(eObjective objective);
	void SetObjectiveTimer(int);
	bool SelectGunIfArmed(void);
	bool IsPointerValid(void);
	void SortPeds(CPed**, int, int);
	void ForceStoredObjective(eObjective);
	void SetStoredObjective(void);
	void SetLeader(CEntity* leader);
	void SetPedStats(ePedStats);
	bool IsGangMember(void) const;
	void Die(void);
#ifdef GTA_TRAIN
	void EnterTrain(void);
	void ExitTrain(void);
	void SetExitTrain(CVehicle*);
	void SetPedPositionInTrain(void);
	void LineUpPedWithTrain(void);
	void SetEnterTrain(CVehicle*, uint32);
#endif
	void Fall(void);
	bool IsPedShootable(void);
	void Look(void);
	void SetInTheAir(void);
	void RestoreHeadPosition(void);
	void PointGunAt(void);
	bool ServiceTalkingWhenDead(void) { return Ped_ServiceTalkingWhenDead(this); } // rouz edit (Claude)
	void SetShootTimer(uint32);
	void SetSeekCar(CVehicle*, uint32);
	void SetSeekBoatPosition(CVehicle*);
	void WanderRange(void);
	void SetFollowRoute(int16, int16);
	void SeekBoatPosition(void);
	void UpdatePosition(void);
	CObject *SpawnFlyingComponent(int, int8);
	void SetCarJack_AllClear(CVehicle*, uint32, uint32);
	bool CanPedJumpThis(CEntity *unused, CVector *damageNormal = nil);
	void SetNewAttraction(CPedAttractor* pAttractor, const CVector& pos, float, float, int);
	void ClearWaitState(void);
	void Undress(const char*);
	void Dress(void);
	int32 KillCharOnFootMelee(CVector&, CVector&, CVector&);
	int32 KillCharOnFootArmed(CVector&, CVector&, CVector&);
	void SetLook(CEntity* to);
	void SetLook(float direction);

	bool HasWeaponSlot(uint8 slot) { return m_weapons[slot].m_eWeaponType != WEAPONTYPE_UNARMED; }
	CWeapon& GetWeapon(uint8 slot) { return m_weapons[slot]; }
	CWeapon *GetWeapon(void) { return &m_weapons[m_currentWeapon]; }

	PedState GetPedState(void) { return m_nPedState; }
	void SetPedState(PedState state) 
	{
		if (GetPedState() == PED_FOLLOW_PATH && state != PED_FOLLOW_PATH)
			ClearFollowPath();
		m_nPedState = state;
	}
	bool Dead(void) { return m_nPedState == PED_DEAD; }
	bool Dying(void) { return m_nPedState == PED_DIE; }
	bool DyingOrDead(void) { return PedLogic_DyingOrDead(this); }
	bool OnGround(void) { return m_nPedState == PED_FALL || m_nPedState == PED_DIE || m_nPedState == PED_DEAD; }
	bool OnGroundOrGettingUp(void) { return OnGround() || m_nPedState == PED_GETUP; }
	
	bool Driving(void) { return m_nPedState == PED_DRIVING; }
	bool InVehicle(void) { return bInVehicle && m_pMyVehicle; } // True when ped is sitting/standing in vehicle, not in enter/exit state.
	bool EnteringCar(void) { return PedLogic_EnteringCar(this); }
	bool HasAttractor(void);
	bool IsUseAttractorObjective(eObjective obj) {
		return obj == OBJECTIVE_GOTO_ATM_ON_FOOT || obj == OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT ||
			obj == OBJECTIVE_GOTO_PIZZA_ON_FOOT || obj == OBJECTIVE_GOTO_SEAT_ON_FOOT ||
			obj == OBJECTIVE_GOTO_SHELTER_ON_FOOT || obj == OBJECTIVE_GOTO_BUS_STOP_ON_FOOT;
	}

	void ReplaceWeaponWhenExitingVehicle(void);
	void RemoveWeaponWhenEnteringVehicle(void);
	bool IsNotInWreckedVehicle()
	{
		return m_pMyVehicle != nil && ((CEntity*)m_pMyVehicle)->GetStatus() != STATUS_WRECKED;
	}

	// My names. Inlined in VC
	AnimationId GetFireAnimNotDucking(CWeaponInfo* weapon) {
		if (m_nPedType == PEDTYPE_COP && WeaponInfo_IsFlagSet(weapon,WEAPONFLAG_COP3_RD))
			return Get3rdFireAnim(weapon);
		else
			return GetPrimaryFireAnim(weapon);
	}

	static AnimationId Get3rdFireAnim(CWeaponInfo* weapon) {
		if (WeaponInfo_IsFlagSet(weapon,WEAPONFLAG_COP3_RD))
			return ANIM_WEAPON_FIRE_3RD;
		else
			return (AnimationId)0;
	}

	static AnimationId GetFireAnimGround(CWeaponInfo* weapon, bool kickFloorIfNone = true) {
		if (WeaponInfo_IsFlagSet(weapon,WEAPONFLAG_GROUND_2ND))
			return ANIM_WEAPON_CROUCHFIRE;
		else if (WeaponInfo_IsFlagSet(weapon,WEAPONFLAG_GROUND_3RD))
			return ANIM_WEAPON_FIRE_3RD;
		else if (kickFloorIfNone)
			return ANIM_STD_KICKGROUND;
		else
			return (AnimationId)0;
	}

	static AnimationId GetPrimaryFireAnim(CWeaponInfo* weapon) {
		if (WeaponInfo_IsFlagSet(weapon,WEAPONFLAG_ANIMDETONATE))
			return ANIM_STD_DETONATE;
		else
			return ANIM_WEAPON_FIRE;
	}

	static AnimationId GetCrouchReloadAnim(CWeaponInfo* weapon) {
		if (WeaponInfo_IsFlagSet(weapon,WEAPONFLAG_RELOAD))
			return ANIM_WEAPON_CROUCHRELOAD;
		else
			return (AnimationId)0;
	}

	static AnimationId GetCrouchFireAnim(CWeaponInfo* weapon) {
		if (WeaponInfo_IsFlagSet(weapon,WEAPONFLAG_CROUCHFIRE))
			return ANIM_WEAPON_CROUCHFIRE;
		else
			return (AnimationId)0;
	}

	static AnimationId GetReloadAnim(CWeaponInfo* weapon) {
		if (WeaponInfo_IsFlagSet(weapon,WEAPONFLAG_RELOAD))
			return ANIM_WEAPON_RELOAD;
		else
			return (AnimationId)0;
	}

	static AnimationId GetFightIdleWithMeleeAnim(CWeaponInfo* weapon) {
		if (WeaponInfo_IsFlagSet(weapon,WEAPONFLAG_FIGHTMODE))
			return ANIM_MELEE_IDLE_FIGHTMODE;
		else
			return (AnimationId)0;
	}

	static AnimationId GetFinishingAttackAnim(CWeaponInfo* weapon) {
		if (WeaponInfo_IsFlagSet(weapon,WEAPONFLAG_FINISH_3RD))
			return ANIM_MELEE_ATTACK_FINISH;
		else
			return (AnimationId)0;
	}

	static AnimationId GetSecondFireAnim(CWeaponInfo* weapon) {
		if (WeaponInfo_IsFlagSet(weapon,WEAPONFLAG_USE_2ND))
			return ANIM_WEAPON_FIRE_2ND;
		else
			return (AnimationId)0;
	}
	
	static AnimationId GetMeleeStartAnim(CWeaponInfo* weapon) {
		if (WeaponInfo_IsFlagSet(weapon,WEAPONFLAG_PARTIALATTACK))
			return ANIM_MELEE_ATTACK_START;
		else
			return (AnimationId)0;
	}

	static AnimationId GetThrowAnim(CWeaponInfo *weapon)
	{
		if (WeaponInfo_IsFlagSet(weapon,WEAPONFLAG_THROW))
			return ANIM_THROWABLE_START_THROW;
		else
			return (AnimationId)0;
	}
	// --

	// My additions, because there were many, many instances of that.
	inline void SetFindPathAndFlee(CEntity *fleeFrom, int time, bool walk = false)
	{
		SetFlee(fleeFrom, time);
		bUsePedNodeSeek = true;
		m_pNextPathNode = nil;
		if (walk)
			SetMoveState(PEDMOVE_WALK);
	}

	inline void SetFindPathAndFlee(CVector2D const &from, int time, bool walk = false)
	{
		SetFlee(from, time);
		bUsePedNodeSeek = true;
		m_pNextPathNode = nil;
		if (walk)
			SetMoveState(PEDMOVE_WALK);
	}
	// --

	inline void SetWeaponLockOnTarget(CEntity *target)
	{
		if (m_pPointGunAt)
			m_pPointGunAt->CleanUpOldReference(&m_pPointGunAt);

		m_pPointGunAt = (CPed*)target;
		if (target)
			((CEntity*)target)->RegisterReference(&m_pPointGunAt);
	}

	// Using this to abstract nodes of skinned and non-skinned meshes
	CVector GetNodePosition(int32 node)
	{
		RwV3d pos = { 0.0f, 0.0f, 0.0f };
		// Use the C helper and retain the original typed SDK result
		RpHAnimHierarchy *hier = ((RpHAnimHierarchy*)GetAnimHierarchyFromSkinClump(GetClump()));
		int32 idx = RpHAnimIDGetIndex(hier, m_pFrames[node]->nodeID);
		RwMatrix *mats = RpHAnimHierarchyGetMatrixArray(hier);
		pos = mats[idx].pos;
		return pos;
	}
	void TransformToNode(CVector &pos, int32 node)
	{
		// Use the C helper and retain the original typed SDK result
		RpHAnimHierarchy *hier = ((RpHAnimHierarchy*)GetAnimHierarchyFromSkinClump(GetClump()));
		int32 idx = RpHAnimIDGetIndex(hier, m_pFrames[node]->nodeID);
		RwMatrix *mats = RpHAnimHierarchyGetMatrixArray(hier);
		RwV3dTransformPoints(&pos, &pos, 1, &mats[idx]);
	}

	// set by 0482:set_threat_reaction_range_multiplier opcode
	static uint16 nThreatReactionRangeMultiplier;

	// set by 0481:set_enter_car_range_multiplier opcode
	static uint16 nEnterCarRangeMultiplier;

	static bool &bNastyLimbsCheat; // rouz edit (Claude): refers to Ped_bNastyLimbsCheat
	static bool &bFannyMagnetCheat; // rouz edit (Claude): refers to Ped_bFannyMagnetCheat
	static bool &bPedCheat3; // rouz edit (Claude): refers to Ped_bPedCheat3
	static CVector2D ms_vec2DFleePosition;

#ifndef MASTER
	// Mobile things
	//+ rouz edit (Claude)
	// The mobile debug drawing was never filled in, these stay empty
	void DebugDrawPedDestination(CPed *, int, int) { }
	void DebugDrawPedDesiredHeading(CPed *, int, int) { }
	void DebugDrawCollisionRadius(float, float, float, float, int) { }
	void DebugDrawVisionRange(CVector, float) { }
	void DebugDrawVisionSimple(CVector, float) { }
	void DebugDrawLook() { }
	void DebugDrawPedPsyche() { }
	void DebugDrawDebugLines() { }

	static void SwitchDebugDisplay(void) { Ped_SwitchDebugDisplay(); }
	static int GetDebugDisplay(void) { return Ped_GetDebugDisplay(); }

	void DebugDrawLookAtPoints() { }
	void DebugRenderOnePedText(void) { Ped_DebugRenderOnePedText(this); }
	void DebugRenderClosePedText() { }
	//- rouz edit (Claude)
#endif

#ifdef COMPATIBLE_SAVES
	void Save_Impl(uint8*& buf);
	void Load_Impl(uint8*& buf);
#endif
};
#endif // rouz edit (Claude)

void FinishTalkingOnMobileCB(CAnimBlendAssociation* assoc, void* arg);
void StartTalkingOnMobileCB(CAnimBlendAssociation* assoc, void* arg);
void PlayRandomAnimationsFromAnimBlock(CPed* ped, AssocGroupId animGroup, uint32 first, uint32 amount);

VALIDATE_SIZE(CPed, 0x5F4);

bool IsPedPointerValid(CPed*);
bool IsPedPointerValid_NotInWorld(CPed*);

//+ rouz edit (Claude)
// C entry points into CPed, taking the ped as its entity pointer
#ifdef __cplusplus
extern "C" {
#endif
bool Ped_IsPointerValid(CEntity *ped);
CPedData *Ped_GetData(CPed *ped);
CEntity *Ped_AsEntity(CPed *ped);
CPed *Ped_FromEntity(CEntity *entity);
bool Ped_IsPedPointerValid(CPed *ped);
bool Ped_DyingOrDead(CPed *ped);
bool Ped_SetWanderPath(CPed *ped, float path);
void Ped_SetNewAttraction(CPed *ped, CPedAttractor *attractor, const CVector *pos, float heading, float time, int32 qid); // rouz edit (Claude)
int32 Ped_GetNumNearPeds(CEntity *ped);
CEntity *Ped_GetNearPed(CEntity *ped, int32 index);
bool Ped_IsPedInControl(CEntity *ped);
bool Ped_IsPlayer(CEntity *ped);
void Ped_KillPedWithCar(CEntity *ped, CEntity *veh, float impulse); // rouz edit (Claude)
void Ped_SetFindPathAndFlee(CEntity *ped, CEntity *fleeFrom, int32 time);
void Ped_SetMoveState(CEntity *ped, int32 state);
void Ped_SetObjectiveToPos(CPed *ped, int32 objective, const CVector *pos);
bool Ped_InflictDamage(CEntity *ped, CEntity *damagedBy, int32 weapon, float damage, int32 piece, uint8 direction);
bool Ped_CanSetPedState(CEntity *ped);
void Ped_SetIdle(CEntity *ped);
void Ped_SetWaitState(CEntity *ped, int32 state, void *time);
void Ped_SetFleeEntity(CEntity *ped, CEntity *fleeFrom, int32 time);
void Ped_SetFleePosition(CEntity *ped, float x, float y, int32 time);
void Ped_ReactToAttack(CEntity *ped, CEntity *attacker); // rouz edit (Claude)
void Ped_ReactToPointGun(CEntity *ped, CEntity *entWithGun); // rouz edit (Claude)
void Ped_SetMoveAnim(CEntity *ped);
void Ped_SetPedState(CEntity *ped, int32 state);
int32 Ped_GetWeaponSlot(CPed *ped, int32 weaponType);
void Ped_RemoveWeaponAnims(CPed *ped, int32 weaponType, float delta);
int32 Ped_GiveWeapon(CPed *ped, int32 weaponType, uint32 ammo, bool unused);
void Ped_SetCurrentWeaponType(CPed *ped, int32 weaponType);
void Ped_SetCurrentWeaponSlot(CPed *ped, int32 slot);
void Ped_AddWeaponModel(CPed *ped, int32 id); // rouz edit (Claude)
void Ped_SetAmmo(CPed *ped, int32 weaponType, uint32 ammo);
void Ped_RemoveWeaponModel(CPed *ped, int32 modelId);
void Ped_RemoveDrivebyAnims(CPed *ped);
void Ped_SetWeaponLockOnTarget(CPed *ped, CEntity *target);
void Ped_SetAttack(CPed *ped, CEntity *target);
//+ rouz edit (Claude)
void Ped_ClearPointGunAt(CPed *ped);
void Ped_SetPointGunAt(CPed *ped, CEntity *target);
void Ped_SetEvasiveDive(CPed *ped, CEntity *reason, uint8 onlyRandomJump);
void Ped_SetEvasiveStep(CPed *ped, CEntity *reason, uint8 animType); // rouz edit (Claude)
void Ped_SetJump(CPed *ped);
void Ped_ClearAttack(CPed *ped);
void Ped_StartFightAttack(CPed *ped, uint8 buttonPressure);
void Ped_SetAimFlagAngle(CPed *ped, float angle);
void Ped_BuildPedLists(CPed *ped);
#ifdef COMPATIBLE_SAVES
void Ped_SaveImpl(CPed *ped, uint8 **buf);
void Ped_LoadImpl(CPed *ped, uint8 **buf);
#endif
void (*Ped_GetRestoreHeadingRateCB(void))(CAnimBlendAssociation*, void*);
void (*Ped_GetFinishJumpCB(void))(CAnimBlendAssociation*, void*);
void (*Ped_GetPedAnimDoorCloseRollingCB(void))(CAnimBlendAssociation*, void*);
//- rouz edit (Claude)
void Ped_SetFall(CPed *ped, int32 time, int32 animation, uint8 speedMode);
bool Ped_CheckIfInTheAir(CPed *ped);
void Ped_ClearAttackByRemovingAnim(CEntity *ped);
int32 Ped_GetLocalDirection(CEntity *ped, float x, float y);
//+ rouz edit (Claude)
void Ped_ProcessControlBase(CPed *ped);
void Ped_Avoid(CPed *ped);
bool Ped_Seek(CPed *ped);
void Ped_ClearSeek(CPed *ped);
void Ped_SetSeekPos(CPed *ped, const CVector *pos, float distanceToCountDone);
void Ped_SetObjectiveEntity(CPed *ped, int32 objective, void *entity);
void Ped_ScanForDelayedResponseThreats(CPed *ped);
void Ped_CheckThreatValidity(CPed *ped);
void Ped_SetLookFlagEntity(CPed *ped, CEntity *target, bool keepTryingToLook, bool cancelPrevious);
void Ped_SetLookTimer(CPed *ped, int time);
bool Ped_TurnBody(CPed *ped);
void Ped_SetGetUp(CPed *ped);
void Ped_RestartNonPartialAnims(CPed *ped);
void Ped_ClearAimFlag(CPed *ped); // rouz edit (Claude)
void Ped_ClearLookFlag(CPed *ped); // rouz edit (Claude)
void Ped_SetDuck(CPed *ped, uint32 time, bool sit);
void Ped_SetInvestigateEvent(CPed *ped, int32 event, float x, float y, float distanceToCountDone, uint16 time, float angle);
bool Ped_IsGangMember(CPed *ped);
void Ped_ScanForInterestingStuff(CPed *ped);
void Ped_RestorePreviousState(CPed *ped);
bool Ped_FacePhone(CPed *ped);
bool Ped_MakePhonecall(CPed *ped);
void Ped_Mug(CPed *ped);
void Ped_Solicit(CPed *ped);
void Ped_Idle(CPed *ped);
void Ped_ClearLeader(CPed *ped);
void Ped_SetObjectiveTimer(CPed *ped, int time);
bool Ped_HasAttractor(CPed *ped);
void Ped_SetLookFlagAngle(CPed *ped, float direction, bool keepTryingToLook, bool cancelPrevious);
//+ rouz edit (Claude)
void Ped_ClearWeapons(CPed *ped);
void Ped_RestoreHeadingRate(CPed *ped);
void Ped_GiveDelayedWeapon(CPed *ped, int32 weaponType, uint32 ammo);
void Ped_SetObjective(CPed *ped, int32 objective);
void Ped_SetObjectiveRoute(CPed *ped, int32 objective, int16 route, int16 mode); // rouz edit (Claude)
void Ped_ClearObjective(CPed *ped);
//+ rouz edit (Claude)
void Ped_ClearAll(CPed *ped);
bool Ped_SetFollowPath(CPed *ped, CVector dest, float radius, int32 state, CEntity *walkAroundEnt, CEntity *targetEnt, int time);
bool Ped_PositionAnyPedOutOfCollision(CPed *ped);
//- rouz edit (Claude)
//+ rouz edit (Claude)
void Ped_SetLeader(CPed *ped, CEntity *leader);
void Ped_SetChat(CPed *ped, CEntity *chatWith, uint32 time);
void Ped_SetFormation(CPed *ped, int32 formation);
void Ped_GetFormationPosition(CPed *ped, CVector *out);
void Ped_SetDieDefault(CPed *ped); // SetDie with its default arguments
void Ped_SetDie(CPed *ped, int32 anim, float delta, float speed);
void Ped_PedSetOutCarCB(CPed *ped);
bool Ped_PositionPedOutOfCollision(CPed *ped);
void Ped_GetPositionToOpenCarDoor(CVehicle *veh, uint32 component, CVector *out);
void Ped_AddInCarAnims(CPed *ped, CVehicle *car, bool isDriver);
//- rouz edit (Claude)
//+ rouz edit (Claude)
void Ped_SetExitBoat(CPed *ped, CVehicle *veh);
void Ped_SetSeekBoatPosition(CPed *ped, CVehicle *veh);
void Ped_SetEnterCar(CPed *ped, CVehicle *veh, uint32 door);
void Ped_QuitEnteringCar(CPed *ped);
bool Ped_IsPedDoingDriveByShooting(CPed *ped); // rouz edit (Claude)
#ifdef __cplusplus
inline bool CPed::IsPedDoingDriveByShooting(void) { return Ped_IsPedDoingDriveByShooting(this); } // rouz edit (Claude)
#endif
//+ rouz edit (Claude): in EntityDispatch.cpp
void Ped_EnterCar(CPed *ped);
void Ped_ExitCar(CPed *ped);
void Ped_BeingDraggedFromCar(CPed *ped);
void Ped_SetPedPositionInCar(CPed *ped);
void Ped_PositionAttachedPed(CPed *ped);
void Ped_RegisterThreatWithGangPeds(CPed *ped, CEntity *attacker);
//- rouz edit (Claude)
//- rouz edit (Claude)
void Ped_SetSeekEntity(CPed *ped, CEntity *seek, float distanceToCountDone);
void Ped_LineUpPedWithCar(CPed *ped, int32 phase);
void Ped_ClearDuck(CPed *ped);
//+ rouz edit (Claude)
void Ped_ClearDuckEx(CPed *ped, bool clearTimer);
void Ped_DettachPedFromEntity(CPed *ped);
bool Ped_OurPedCanSeeThisOne(CPed *ped, CEntity *target, bool shootablesDoBlock);
uint16 *Ped_GetEnterCarRangeMultiplierPtr(void);
uint16 *Ped_GetThreatReactionRangeMultiplierPtr(void);
void Ped_PedShuffle(CPed *ped);
void Ped_AttachPedToEntity(CPed *ped, CEntity *ent, const CVector *offset, uint16 type, float rot, int32 weapon);
void Ped_SetAnswerMobile(CPed *ped);
void Ped_ClearAnswerMobile(CPed *ped);
void Ped_ClearWaitState(CPed *ped);
void Ped_ClearFollowPath(CPed *ped);
void Ped_Undress(CPed *ped, const char *name);
void Ped_Dress(CPed *ped);
void Ped_RemoveInCarAnims(CPed *ped);
void Ped_ReplaceWeaponWhenExitingVehicle(CPed *ped);
void Ped_WarpPedIntoCar(CPed *ped, CVehicle *veh);
void Ped_SetDead(CPed *ped);
void Ped_SetPedStats(CPed *ped, int32 stats);
//- rouz edit (Claude)
void Ped_RestorePreviousObjective(CPed *ped);
void Ped_SetCarJack(CPed *ped, CVehicle *veh);
bool Ped_CanPedDriveOff(CPed *ped);
void Ped_SetInTheAir(CPed *ped);
void Ped_SetShootTimer(CPed *ped, uint32 time);
void Ped_SetAttackTimer(CPed *ped, uint32 time);
void Ped_TransformToNode(CPed *ped, CVector *pos, int32 node);
void Ped_Initialise(void);
//- rouz edit (Claude)
//- rouz edit (Claude)
//+ rouz edit (Claude): in PedFight.c
void Ped_PointGunAt(CPed *ped);
void Ped_FinishedAttackCB(CAnimBlendAssociation *attackAssoc, void *arg);
void Ped_FinishedReloadCB(CAnimBlendAssociation *reloadAssoc, void *arg);
void Ped_FinishFightMoveCB(CAnimBlendAssociation *animAssoc, void *arg);
uint8 Ped_CheckForPointBlankPeds(CPed *ped, CPed *pedToVerify);
void Ped_Attack(CPed *ped);
void Ped_Fight(CPed *ped);
int32 Ped_ChooseAttackAI(CPed *ped, uint8 buttonPressure, bool fightWithWeapon);
int32 Ped_ChooseAttackPlayer(CPed *ped, uint8 buttonPressure, bool fightWithWeapon);
void Ped_EndFight(CPed *ped, uint8 endType);
void Ped_PlayHitSound(CPed *ped, CPed *hitTo);
bool Ped_FightStrike(CPed *ped, CVector *touchedNodePos, bool fightWithWeapon);
void Ped_FightHitPed(CPed *ped, CPed *victim, CVector *touchPoint, CVector *dir, int16 piece);
void Ped_LoadFightData(void);
void Ped_InvestigateEvent(CPed *ped);
void Ped_ClearInvestigateEvent(CPed *ped);
void Ped_RemoveBodyPart(CPed *ped, int32 nodeId, int8 direction);
CObject *Ped_SpawnFlyingComponent(CPed *ped, int pedNode, int8 direction);
void Ped_ApplyHeadShot(CPed *ped, int32 weaponType, CVector pos, bool evenOnPlayer);
bool Ped_IsPedHeadAbovePos(CPed *ped, float zOffset);
bool Ped_PlacePedOnDryLand(CPed *ped);
void Ped_CollideWithPed(CPed *ped, CPed *collideWith);
void Ped_DriveVehicle(CPed *ped);
// C++ members PedFight.c calls, in Ped.cpp
void Ped_SetAimFlagEntity(CPed *ped, CEntity *to);
bool Ped_SelectGunIfArmed(CPed *ped);
void Ped_SetDirectionToWalkAroundObject(CPed *ped, CEntity *obj);
void Ped_SetRadioStation(CPed *ped);
bool Ped_UseGroundColModel(CPed *ped);
#ifdef __cplusplus
// The CPed members now defined in PedFight.c
inline void CPed::SetPointGunAt(CEntity *to) { Ped_SetPointGunAt(this, to); }
inline void CPed::PointGunAt(void) { Ped_PointGunAt(this); }
inline void CPed::ClearPointGunAt(void) { Ped_ClearPointGunAt(this); }
inline void CPed::SetAttack(CEntity *victim) { Ped_SetAttack(this, victim); }
inline void CPed::ClearAttack(void) { Ped_ClearAttack(this); }
inline void CPed::ClearAttackByRemovingAnim(void) { Ped_ClearAttackByRemovingAnim(this); }
inline void CPed::FinishedAttackCB(CAnimBlendAssociation *assoc, void *arg) { Ped_FinishedAttackCB(assoc, arg); }
inline void CPed::FinishedReloadCB(CAnimBlendAssociation *assoc, void *arg) { Ped_FinishedReloadCB(assoc, arg); }
inline void CPed::FinishFightMoveCB(CAnimBlendAssociation *assoc, void *arg) { Ped_FinishFightMoveCB(assoc, arg); }
inline uint8 CPed::CheckForPointBlankPeds(CPed *pedToVerify) { return Ped_CheckForPointBlankPeds(this, pedToVerify); }
inline void CPed::Attack(void) { Ped_Attack(this); }
inline void CPed::StartFightAttack(uint8 buttonPressure) { Ped_StartFightAttack(this, buttonPressure); }
inline void CPed::StartFightDefend(uint8 direction, uint8 hitLevel, uint8 unk) { Ped_StartFightDefend(this, direction, hitLevel, unk); }
inline void CPed::Fight(void) { Ped_Fight(this); }
inline int32 CPed::ChooseAttackAI(uint8 buttonPressure, bool fightWithWeapon) { return Ped_ChooseAttackAI(this, buttonPressure, fightWithWeapon); }
inline int32 CPed::ChooseAttackPlayer(uint8 buttonPressure, bool fightWithWeapon) { return Ped_ChooseAttackPlayer(this, buttonPressure, fightWithWeapon); }
inline void CPed::EndFight(uint8 endType) { Ped_EndFight(this, endType); }
inline void CPed::PlayHitSound(CPed *hitTo) { Ped_PlayHitSound(this, hitTo); }
inline bool CPed::FightStrike(CVector &touchedNodePos, bool fightWithWeapon) { return Ped_FightStrike(this, &touchedNodePos, fightWithWeapon); }
inline void CPed::FightHitPed(CPed *victim, CVector &touchPoint, CVector &dir, int16 piece) { Ped_FightHitPed(this, victim, &touchPoint, &dir, piece); }
inline void CPed::LoadFightData(void) { Ped_LoadFightData(); }
inline void CPed::SetInvestigateEvent(eEventType event, CVector2D pos, float distanceToCountDone, uint16 time, float angle) { Ped_SetInvestigateEvent(this, event, pos.x, pos.y, distanceToCountDone, time, angle); }
inline void CPed::InvestigateEvent(void) { Ped_InvestigateEvent(this); }
inline void CPed::ClearInvestigateEvent(void) { Ped_ClearInvestigateEvent(this); }
inline bool CPed::InflictDamage(CEntity *damagedBy, eWeaponType method, float damage, ePedPieceTypes pedPiece, uint8 direction) { return Ped_InflictDamage(this, damagedBy, method, damage, pedPiece, direction); }
inline void CPed::RemoveBodyPart(PedNode nodeId, int8 direction) { Ped_RemoveBodyPart(this, nodeId, direction); }
inline CObject *CPed::SpawnFlyingComponent(int pedNode, int8 direction) { return Ped_SpawnFlyingComponent(this, pedNode, direction); }
inline void CPed::ApplyHeadShot(eWeaponType weaponType, CVector pos, bool evenOnPlayer) { Ped_ApplyHeadShot(this, weaponType, pos, evenOnPlayer); }
inline bool CPed::IsPedHeadAbovePos(float zOffset) { return Ped_IsPedHeadAbovePos(this, zOffset); }
inline bool CPed::PlacePedOnDryLand(void) { return Ped_PlacePedOnDryLand(this); }
inline void CPed::CollideWithPed(CPed *collideWith) { Ped_CollideWithPed(this, collideWith); }
inline void CPed::KillPedWithCar(CVehicle *veh, float impulse) { Ped_KillPedWithCar(this, (CEntity*)veh, impulse); }
inline void CPed::DriveVehicle(void) { Ped_DriveVehicle(this); }
inline void CPed::RemoveWeaponAnims(int unused, float animDelta) { Ped_RemoveWeaponAnims(this, unused, animDelta); }
#endif
//- rouz edit (Claude)
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
