//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#pragma once
typedef struct CEntity CEntity;
typedef struct CPedData CPedData;
typedef struct CPed CPed;
typedef struct CAnimBlendAssociation CAnimBlendAssociation;
typedef struct CObject CObject; // rouz edit (Claude)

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
struct CFire;
struct AnimBlendFrameData;
struct CAnimBlendAssociation;

#include "PedAudioData.h"

enum
{
	ATTACK_IN_PROGRESS,
	CANT_ATTACK,
	WATCH_UNTIL_HE_DISAPPEARS,
};
typedef struct FightMove FightMove;
typedef enum FightState FightState;
typedef enum FightMoveHitLevel FightMoveHitLevel;

enum FightState {
	FIGHTSTATE_MOVE_FINISHED = -2,
	FIGHTSTATE_JUST_ATTACKED,
	FIGHTSTATE_NO_MOVE,
	FIGHTSTATE_1
};
typedef enum ePedPieceTypes ePedPieceTypes;

enum
{
	ENDFIGHT_NORMAL,
	ENDFIGHT_WITH_A_STEP,
	ENDFIGHT_FAST
};
typedef enum PedLineUpPhase PedLineUpPhase;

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
typedef enum PedOnGroundState PedOnGroundState;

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
extern float gfTommyFatness;
//- rouz edit (Claude)

#include "PedData.h"
#include "PedLogic.h"

//+ rouz edit (Claude)
// CPed's talking, in PedChat.c
bool Ped_ServiceTalkingWhenDead(CEntity *ped);
void Ped_ServiceTalking(CEntity *ped);
void Ped_Say(CEntity *ped, uint16 audio);
bool Ped_RunToReportCrime(CPed *ped, int32 crimeToReport); // rouz edit (Claude): in CivilianPed.c
void Ped_DeadPedMakesTyresBloody(CPed *ped); // rouz edit (Claude): in Automobile.c
void Ped_Init(CPed *ped, uint32 pedType); // rouz edit (Claude): the constructor, in Ped.c
void Ped_Destruct(CPed *ped); // rouz edit (Claude): the destructor, in Ped.c
extern bool Ped_bNastyLimbsCheat, Ped_bFannyMagnetCheat, Ped_bPedCheat3; // rouz edit (Claude): the CPed cheat statics
extern uint16 Ped_nThreatReactionRangeMultiplier, Ped_nEnterCarRangeMultiplier; // rouz edit (Claude): the CPed range statics
extern CVector2D Ped_ms_vec2DFleePosition; // rouz edit (Claude)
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
//- rouz edit (Claude)

//+ rouz edit (Claude)
// Defined in Ped.c
void FinishTalkingOnMobileCB(CAnimBlendAssociation* assoc, void* arg);
void StartTalkingOnMobileCB(CAnimBlendAssociation* assoc, void* arg);
void PlayRandomAnimationsFromAnimBlock(CPed* ped, AssocGroupId animGroup, uint32 first, uint32 amount);
bool IsPedPointerValid(CPed*);
bool IsPedPointerValid_NotInWorld(CPed*);
//- rouz edit (Claude)

VALIDATE_SIZE(CPed, 0x5F4);

//+ rouz edit (Claude)
// C entry points into CPed, taking the ped as its entity pointer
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
void Ped_PedSetOutCarCB(CAnimBlendAssociation *assoc, void *arg);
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
//+ rouz edit (Claude): in EntityDispatch.c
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
void Ped_CalculateNewOrientation(CPed *ped);
bool Ped_IsPedShootable(CPed *ped);
void Ped_RemoveWeaponWhenEnteringVehicle(CPed *ped);
void Ped_StopNonPartialAnims(CPed *ped);
void Ped_SetStoredState(CPed *ped);
uint32 Ped_ScanForThreats(CPed *ped);
void Ped_SayTime(CPed *ped, uint16 audio, int32 time);
void Ped_SetSeekCar(CPed *ped, CVehicle *car, uint32 doorNode);
void Ped_SetLookEntity(CPed *ped, CEntity *to);
void Ped_SetLookAngle(CPed *ped, float direction);
void Ped_PedSetInCarCB(CAnimBlendAssociation *assoc, void *arg);
void Ped_PedSetDraggedOutCarCB(CAnimBlendAssociation *assoc, void *arg);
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
//- rouz edit (Claude)
//+ rouz edit (Claude)
// The CPed members now defined in PedAI.c
void Ped_SetStoredObjective(CPed *ped);
void Ped_ForceStoredObjective(CPed *ped, int32 objective);
bool Ped_IsTemporaryObjective(CPed *ped, int32 objective);
void Ped_SetObjectivePos(CPed *ped, int32 newObj, CVector dest);
void Ped_SetObjectiveHeadingPos(CPed *ped, int32 newObj, float heading, CVector pos);
void Ped_UpdateFromLeader(CPed *ped);
void Ped_ProcessObjective(CPed *ped);
void Ped_SetFollowRoute(CPed *ped, int16 currentPoint, int16 routeType);
int Ped_GetNextPointOnRoute(CPed *ped);
bool Ped_HaveReachedNextPointOnRoute(CPed *ped, float distToCountReached);
void Ped_PedAnimAlignCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_PedAnimDoorOpenCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_PedAnimPullPedOutCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_PedAnimGetInCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_PedAnimDoorCloseCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_PedAnimShuffleCB(CAnimBlendAssociation *assoc, void *arg);
CVector Ped_GetFormationPositionV(CPed *ped);
void Ped_PedAnimStepOutCarCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_SetCarJack_AllClear(CPed *ped, CVehicle *car, uint32 doorNode, uint32 doorFlag);
void Ped_SetBeingDraggedFromCar(CPed *ped, CVehicle *veh, uint32 vehEnterType, bool quickJack);
void Ped_SetEnterCar_AllClear(CPed *ped, CVehicle *car, uint32 doorNode, uint32 doorFlag);
void Ped_SetExitCar(CPed *ped, CVehicle *veh, uint32 wantedDoorNode);
CVector Ped_GetPositionToOpenCarDoorV(CVehicle *veh, uint32 component);
void Ped_GetNearestDoor(CPed *ped, CVehicle *veh, CVector *posToOpen);
bool Ped_GetNearestPassengerDoor(CPed *ped, CVehicle *veh, CVector *posToOpen);
void Ped_GoToNearestDoor(CPed *ped, CVehicle *veh);
void Ped_PedSetGetInCarPositionCB(CAnimBlendAssociation *assoc, void *arg);
void Ped_SetAnimOffsetForEnterOrExitVehicle(void);
void Ped_PedSetQuickDraggedOutCarPositionCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_PedSetDraggedOutCarPositionCB(CAnimBlendAssociation *animAssoc, void *arg);
uint8 Ped_GetNearestTrainDoor(CPed *ped, CVehicle *train, CVector *doorPos);
uint8 Ped_GetNearestTrainPedPosition(CPed *ped, CVehicle *train, CVector *enterPos);
void Ped_PedSetInTrainCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_SetEnterTrain(CPed *ped, CVehicle *train, uint32 unused);
void Ped_EnterTrain(CPed *ped);
void Ped_SetPedPositionInTrain(CPed *ped);
void Ped_LineUpPedWithTrain(CPed *ped);
void Ped_SetExitTrain(CPed *ped, CVehicle *train);
void Ped_ExitTrain(CPed *ped);
void Ped_PedSetOutTrainCB(CAnimBlendAssociation *animAssoc, void *arg);
bool Ped_FindBestCoordsFromNodes(CPed *ped, CVector unused, CVector *bestCoords);
bool Ped_DuckAndCover(CPed *ped);
CVector Ped_GetPositionToOpenCarDoorOffset(CVehicle *veh, uint32 component, float offset);
CVector Ped_GetLocalPositionToOpenCarDoor(CVehicle *veh, uint32 component, float seatPosMult);
void Ped_Duck(CPed *ped);
void Ped_InformMyGangOfAttack(CPed *ped, CEntity *attacker);
void Ped_PedAnimDoorCloseRollingCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_SeekBoatPosition(CPed *ped);
bool Ped_IsRoomToBeCarJacked(CPed *ped);
bool Ped_WarpPedToNearLeaderOffScreen(CPed *ped);
bool Ped_WarpPedToNearEntityOffScreen(CPed *ped, CEntity *warpTo);
int32 Ped_KillCharOnFootArmed(CPed *ped, CVector *ourPos, CVector *targetPos, CVector *distWithTarget);
int32 Ped_KillCharOnFootMelee(CPed *ped, CVector *ourPos, CVector *targetPos, CVector *distWithTarget);
bool Ped_CanBeDamagedByThisGangMember(CPed *ped, CPed *who);
//- rouz edit (Claude)
//+ rouz edit (Claude)
// The CPed members now defined in Ped.c
void Ped_Init(CPed *ped, uint32 pedType);
void Ped_Destruct(CPed *ped);
void Ped_SetModelIndexImpl(CPed *ped, uint32 mi);
void Ped_DeleteRwObjectImpl(CPed *ped);
void Ped_SortPeds(CPed *ped, CPed **list, int min, int max);
void Ped_SetMoveAnimImpl(CPed *ped);
bool Ped_CanUseTorsoWhenLooking(CPed *ped);
void Ped_MoveHeadToLook(CPed *ped);
void Ped_RestoreHeadPosition(CPed *ped);
void Ped_AimGun(CPed *ped);
void Ped_RestoreGunPosition(CPed *ped);
bool Ped_CanWeRunAndFireWithWeapon(CPed *ped);
bool Ped_WillChat(CPed *ped, CPed *stranger);
void Ped_CalculateNewVelocity(CPed *ped);
float Ped_WorkOutHeadingForMovingFirstPerson(CPed *ped, float offset);
void Ped_UpdatePosition(CPed *ped);
void Ped_ProcessBuoyancy(CPed *ped);
int32 Ped_ProcessEntityCollisionImpl(CPed *ped, CEntity *collidingEnt, CColPoint *collidingPoints);
void Ped_PlayFootSteps(CPed *ped);
int Ped_GetLocalDirectionV(CPed *ped, CVector2D posOffset);
bool Ped_SetDirectionToWalkAroundVehicle(CPed *ped, CVehicle *veh);
bool Ped_CanPedReturnToState(CPed *ped);
bool Ped_CanStrafeOrMouseControl(CPed *ped);
void Ped_PedSetPreviousStateCB(CAnimBlendAssociation *assoc, void *arg);
void Ped_PedGetupCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_PedLandCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_PedStaggerCB(CAnimBlendAssociation *animAssoc, void *arg);
bool Ped_CanBeDeleted(CPed *ped);
bool Ped_CanBeDeletedEvenInVehicle(CPed *ped);
void Ped_RequestDelayedWeapon(CPed *ped);
void Ped_PreRenderImpl(CPed *ped);
void Ped_RenderImpl(CPed *ped);
void Ped_CheckAroundForPossibleCollisions(CPed *ped);
void Ped_ClearPause(CPed *ped);
void Ped_Pause(CPed *ped);
void Ped_ClearFall(CPed *ped);
void Ped_Fall(CPed *ped);
void Ped_InTheAir(CPed *ped);
void Ped_SetLanding(CPed *ped);
void Ped_ClearLook(CPed *ped);
void Ped_Look(CPed *ped);
void Ped_SetFleeV2(CPed *ped, CVector2D from, int time);
void Ped_ClearFlee(CPed *ped);
void Ped_Flee(CPed *ped);
void Ped_WanderRange(CPed *ped);
void Ped_WanderPath(CPed *ped);
CVector* Ped_SeekFollowingPath(CPed *ped);
bool Ped_SetFollowPathStatic(CPed *ped);
bool Ped_SetFollowPathDynamic(CPed *ped);
void Ped_FollowPath(CPed *ped);
void Ped_PedEvadeCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_FinishDieAnimCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_Die(CPed *ped);
void Ped_Chat(CPed *ped);
void Ped_ClearChat(CPed *ped);
void Ped_AnswerMobile(CPed *ped);
void Ped_TeleportImpl(CPed *ped, CVector pos);
void Ped_SeekCar(CPed *ped);
bool Ped_CheckForExplosions(CPed *ped, CVector2D *area);
CPed * Ped_CheckForGunShots(CPed *ped);
CPed * Ped_CheckForDeadPeds(CPed *ped);
void Ped_LookForSexyPeds(CPed *ped);
void Ped_LookForSexyCars(CPed *ped);
bool Ped_LookForInterestingNodes(CPed *ped);
void Ped_Wait(CPed *ped);
void Ped_DeleteSunbatheIdleAnimCB(CAnimBlendAssociation *assoc, void *arg);
void Ped_FinishedWaitCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_RestoreHeadingRateCB(CAnimBlendAssociation *assoc, void *arg);
void Ped_FlagToDestroyWhenNextProcessedImpl(CPed *ped);
void Ped_SetSolicit(CPed *ped, uint32 time);
void Ped_SetBuyIceCream(CPed *ped);
void Ped_BuyIceCream(CPed *ped);
bool Ped_PossiblyFindBetterPosToSeekCar(CPed *ped, CVector *pos, CVehicle *veh);
bool Ped_CanPedJumpThis(CPed *ped, CEntity *unused, CVector *damageNormal);
void Ped_FinishLaunchCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_FinishJumpCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_FinishHitHeadCB(CAnimBlendAssociation *animAssoc, void *arg);
bool Ped_SetupLightingImpl(CPed *ped);
void Ped_RemoveLightingImpl(CPed *ped, bool reset);
//- rouz edit (Claude)
//- rouz edit (Claude)

//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
