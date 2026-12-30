//+ rouz edit (Claude)
// The player ped, in C
#include "common.h"

#include "RwHelper.h"
#include "PlayerPed.h"
#include "PlayerSwim.h" // rouz edit (Claude)
#include "PlayerPedLogic.h"
#include "PlayerInfo.h"
#include "Wanted.h"
#include "Fire.h"
#include "DMAudio.h"
#include "Pad.h"
#include "InputState.h"
#include "Camera.h"
#include "CameraModes.h"
#include "WeaponEffects.h"
#include "ModelIndices.h"
#include "ModelIndexData.h"
#include "World.h"
#include "RpAnimBlend.h"
#include "AnimBlendAssociation.h"
#include "AnimManager.h"
#include "General.h"
#include "Pools.h"
#include "Darkel.h"
#include "CarCtrl.h"
#include "MBlur.h"
#include "StreamingData.h"
#include "PopulationGroups.h"
#include "Script.h"
#include "ReplayState.h"
#include "PedPlacement.h"
#include "VarConsole.h"
#include "SaveBuf.h"
#include "Game.h"
#include "Timer.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "EntityLogic.h"
#include "PhysicalLayout.h"
#include "PedLogic.h"
#include "PedIK.h"
#include "Vehicle.h"
#include "Automobile.h"
#include "Weapon.h"
#include "WeaponInfo.h"
#include "WeaponLogic.h"
#include "VectorMath.h"
#include "ObjectState.h"
#include "Object.h"

#define PAD_MOVE_TO_GAME_WORLD_MOVE 60.0f

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#define POS(e) (*(CVector*)&MAT(e)->px)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define PLAYER(e) ((CPlayerPedData*)((CPedStruct*)ENTCHK(e, ENTCHK_PLAYER) + 1)) // rouz edit (Claude)

bool PlayerPed_bDontAllowWeaponChange;
#ifndef MASTER
bool PlayerPed_bDebugPlayerInfo;
#endif

const uint32 PlayerPed_nSaveStructSize =
#ifdef COMPATIBLE_SAVES
	1752;
#else
	sizeof(CPedStruct) + sizeof(CPlayerPedData);
#endif

int32 idleAnimBlockIndex;

static CWeaponData *
GetWeapon(CPed *ped)
{
	return &PED(ped)->m_weapons[PED(ped)->m_currentWeapon];
}

static CWeaponData *
GetWeaponSlot(CPed *ped, int slot)
{
	return &PED(ped)->m_weapons[slot];
}

// CPed::HasWeaponSlot
static bool
HasWeaponSlot(CPed *ped, int slot)
{
	return PED(ped)->m_weapons[slot].m_eWeaponType != WEAPONTYPE_UNARMED;
}

// CPed::InVehicle
static bool
InVehicle(CPed *ped)
{
	return PED(ped)->bInVehicle && PED(ped)->m_pMyVehicle;
}

static void *
GetClump(CPed *ped)
{
	return ENT(ped)->m_rwObject;
}

static AnimationId
GetPrimaryFireAnim(CWeaponInfo *weapon)
{
	return WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_ANIMDETONATE) ? ANIM_STD_DETONATE : ANIM_WEAPON_FIRE;
}

static AnimationId
GetFireAnimGround(CWeaponInfo *weapon, bool kickFloorIfNone)
{
	if (WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_GROUND_2ND))
		return ANIM_WEAPON_CROUCHFIRE;
	else if (WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_GROUND_3RD))
		return ANIM_WEAPON_FIRE_3RD;
	else if (kickFloorIfNone)
		return ANIM_STD_KICKGROUND;
	else
		return (AnimationId)0;
}

static AnimationId
GetMeleeStartAnim(CWeaponInfo *weapon)
{
	return WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_PARTIALATTACK) ? ANIM_MELEE_ATTACK_START : (AnimationId)0;
}

static bool
IsBike(CVehicle *veh)
{
	return VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE;
}

static bool
IsBoat(CVehicle *veh)
{
	return VEH(veh)->m_vehType == VEHICLE_TYPE_BOAT;
}

static bool
IsCar(CVehicle *veh)
{
	return VEH(veh)->m_vehType == VEHICLE_TYPE_CAR;
}

// The firing position, 0.6 above the ped in its own frame
static CVector
GetFirePosition(CPed *ped)
{
	VectorMath3 v = { 0.0f, 0.0f, 0.6f };
	VectorMath3 r = VectorMath_MatrixTimesVector(MAT(ped)->f, v);
	CVector out;
	out.x = r.x;
	out.y = r.y;
	out.z = r.z;
	return out;
}

static float
Magnitude2D(float x, float y)
{
	return Sqrt(x*x + y*y);
}

CPad*
GetPadFromPlayer(CPlayerPed *player)
{
	return Pad_GetPad(0);
}

void
PlayerPed_Destroy(CPed *ped)
{
	// Release the plain wanted record through the original allocator
	if (PLAYER(ped)->m_pWanted) {
		free(PLAYER(ped)->m_pWanted);
		PLAYER(ped)->m_pWanted = nil;
	}
}

void
PlayerPed_Init(CPed *ped)
{
	CPedData *p = PED(ped);
	CPlayerPedData *pl = PLAYER(ped);
	int i;

	pl->m_fMoveSpeed = 0.0f;
	Entity_SetModelIndex((CEntity*)ped, MI_PLAYER);
#ifdef FIX_BUGS
	pl->m_fCurrentStamina = pl->m_fMaxStamina = 150.0f;
#endif
	PlayerPed_SetInitialStateImpl(ped);

	// Allocate and value-initialize the plain wanted record through the original allocator
	pl->m_pWanted = (CWanted*)malloc(sizeof(CWanted));
	assert(pl->m_pWanted);
	Wanted_ConstructValue(pl->m_pWanted);
	Wanted_Initialise(pl->m_pWanted);
	pl->m_pArrestingCop = nil;
	p->m_currentWeapon = WEAPONTYPE_UNARMED;
	pl->m_nSelectedWepSlot = WEAPONSLOT_UNARMED;
	pl->m_nSpeedTimer = 0;
	pl->m_bSpeedTimerFlag = false;
	Ped_SetWeaponLockOnTarget(ped, nil);
	Ped_SetPedState((CEntity*)ped, PED_IDLE);
#ifndef FIX_BUGS
	pl->m_fCurrentStamina = pl->m_fMaxStamina = 150.0f;
#endif
	pl->m_fStaminaProgress = 0.0f;
	pl->m_nEvadeAmount = 0;
	pl->m_pEvadingFrom = nil;
	pl->m_nHitAnimDelayTimer = 0;
	pl->m_fAttackButtonCounter = 0.0f;
	pl->m_bHaveTargetSelected = false;
	pl->m_bHasLockOnTarget = false;
	pl->m_bCanBeDamaged = true;
	pl->m_bNoPosForMeleeAttack = false;
	pl->m_fWalkAngle = 0.0f;
	pl->m_fFPSMoveHeading = 0.0f;
	pl->m_pMinigunTopAtomic = nil;
	pl->m_fGunSpinSpeed = 0.0;
	pl->m_fGunSpinAngle = 0.0;
	pl->m_nPadDownPressedInMilliseconds = 0;
	pl->m_nTargettableObjects[0] = pl->m_nTargettableObjects[1] = pl->m_nTargettableObjects[2] = pl->m_nTargettableObjects[3] = -1;
	pl->unk1 = false;
	for (i = 0; i < 6; i++) {
		pl->m_vecSafePos[i].x = 0.0f;
		pl->m_vecSafePos[i].y = 0.0f;
		pl->m_vecSafePos[i].z = 0.0f;
		pl->m_pPedAtSafePos[i] = nil;
		pl->m_pMeleeList[i] = nil;
	}
	pl->m_nAttackDirToCheck = 0;
	pl->m_nLastBusFareCollected = 0;
	idleAnimBlockIndex = AnimManager_GetAnimationBlockIndex("playidles");
#ifdef FREE_CAM
	pl->m_bFreeAimActive = false;
#endif
}

void
PlayerPed_ClearWeaponTargetImpl(CPed *ped)
{
	if (PED(ped)->m_nPedType == PEDTYPE_PLAYER1) {
		Ped_SetWeaponLockOnTarget(ped, nil);
		Camera_ClearPlayerWeaponMode();
		WeaponEffects_ClearCrossHair();
	}
	Ped_ClearPointGunAt(ped);
}

void
PlayerPed_MakeObjectTargettableImpl(CPed *ped, int32 handle)
{
	int i;
	for (i = 0; i < ARRAY_SIZE(PLAYER(ped)->m_nTargettableObjects); i++) {
		if (((CObject*)CPool_GetAt(Pools_GetObjectPool(), PLAYER(ped)->m_nTargettableObjects[i])) == nil) {
			PLAYER(ped)->m_nTargettableObjects[i] = handle;
			return;
		}
	}
}

// I don't know the actual purpose of parameter
void
PlayerPed_AnnoyPlayerPed(CPed *ped, bool annoyedByPassingEntity)
{
	PedStats *stats = PED(ped)->m_pedStats;
	if (stats->m_temper < 52) {
		stats->m_temper++;
	} else if (annoyedByPassingEntity && stats->m_temper < 55) {
		stats->m_temper++;
	} else if (annoyedByPassingEntity) {
		stats->m_temper = 46;
	}
}

void
PlayerPed_ClearAdrenalineImpl(CPed *ped)
{
	if (PLAYER(ped)->m_bAdrenalineActive && PLAYER(ped)->m_nAdrenalineTime != 0) {
		PLAYER(ped)->m_nAdrenalineTime = 0;
		Timer_SetTimeScale(1.0f);
	}
}

CPlayerInfo *
PlayerPed_GetPlayerInfo(CPed *ped)
{
	if ((CPed*)World_Players[0].m_pPed == ped)
		return &World_Players[0];

	return nil;
}

void
PlayerPed_SetupPlayerPed(int32 index)
{
	// Allocate the player ped from the ped pool and construct it in place
	CPed *player = (CPed*)CPool_New(Pools_GetPedPool());
	assert(player);
	PlayerPed_ConstructInSlot(player);
	World_Players[index].m_pPed = (CPlayerPed*)player;
#ifdef FIX_BUGS
	Entity_RegisterReference((CEntity*)player, (CEntity**)&World_Players[index].m_pPed);
#endif

	Placeable_SetOrientation(Entity_GetPlaceable((CEntity*)player), 0.0f, 0.0f, 0.0f);

	World_Add((CEntity*)player);
	PED(player)->m_wepAccuracy = 100;

#ifndef MASTER
	VarConsole_AddBool(&VarConsole, "Debug PlayerPed", &PlayerPed_bDebugPlayerInfo, true);
	VarConsole_AddBool(&VarConsole, "Tweak Vehicle Handling", &Vehicle_m_bDisplayHandlingInfo, true);
#endif
}

void
PlayerPed_DeactivatePlayerPed(int32 index)
{
	World_Remove((CEntity*)World_Players[index].m_pPed);
}

void
PlayerPed_ReactivatePlayerPed(int32 index)
{
	World_Add((CEntity*)World_Players[index].m_pPed);
}

void
PlayerPed_UseSprintEnergy(CPed *ped)
{
	CPlayerPedData *pl = PLAYER(ped);
	PlayerPedLogic_UseSprintEnergy(&pl->m_fCurrentStamina, &pl->m_fStaminaProgress, &pl->m_fMaxStamina, World_Players[World_PlayerInFocus].m_bInfiniteSprint, pl->m_bAdrenalineActive, (*Timer_GetTimeStep()));
}

void
PlayerPed_MakeChangesForNewWeaponType(CPed *ped, int32 weapon)
{
	CAnimBlendAssociation *weaponAnim;

	if (PED(ped)->m_nPedState == PED_SNIPER_MODE) {
		Ped_RestorePreviousState(ped);
		Camera_ClearPlayerWeaponMode();
	}
	Ped_SetCurrentWeaponType(ped, weapon);
	PLAYER(ped)->m_nSelectedWepSlot = PED(ped)->m_currentWeapon;

	GetWeapon(ped)->m_nAmmoInClip = Min(GetWeapon(ped)->m_nAmmoTotal, WeaponInfo_GetWeaponInfo(GetWeapon(ped)->m_eWeaponType)->m_nAmountofAmmunition);

	if (WeaponInfo_IsFlagSet(WeaponInfo_GetWeaponInfo(GetWeapon(ped)->m_eWeaponType), WEAPONFLAG_CANAIM))
		PlayerPed_ClearWeaponTargetImpl(ped);

	// WEAPONTYPE_SNIPERRIFLE? Wut?
	weaponAnim = RpAnimBlendClumpGetAssociation(GetClump(ped), GetPrimaryFireAnim(WeaponInfo_GetWeaponInfo(WEAPONTYPE_SNIPERRIFLE)));
	if (weaponAnim) {
		AnimAssociation_SetRun(weaponAnim);
		weaponAnim->flags |= ASSOC_FADEOUTWHENDONE;
	}
	Camera_ClearPlayerWeaponMode();
}

void
PlayerPed_MakeChangesForNewWeaponSlotImpl(CPed *ped, int32 slot)
{
	if (slot != -1)
		PlayerPed_MakeChangesForNewWeaponType(ped, PED(ped)->m_weapons[slot].m_eWeaponType);
}

void
PlayerPed_ReApplyMoveAnimsImpl(CPed *ped)
{
	static AnimationId moveAnims[] = { ANIM_STD_WALK, ANIM_STD_RUN, ANIM_STD_RUNFAST, ANIM_STD_IDLE, ANIM_STD_STARTWALK };
	int i;

	for (i = 0; i < ARRAY_SIZE(moveAnims); i++) {
		CAnimBlendAssociation *curMoveAssoc = RpAnimBlendClumpGetAssociation(GetClump(ped), moveAnims[i]);
		if (curMoveAssoc) {
			if (General_faststrcmp(AnimManager_GetAnimAssociationById(PED(ped)->m_animGroup, moveAnims[i])->hierarchy->name, curMoveAssoc->hierarchy->name)) {
				CAnimBlendAssociation *newMoveAssoc = AnimManager_AddAnimation(GetClump(ped), PED(ped)->m_animGroup, moveAnims[i]);
				newMoveAssoc->blendDelta = curMoveAssoc->blendDelta;
				newMoveAssoc->blendAmount = curMoveAssoc->blendAmount;
				curMoveAssoc->blendDelta = -1000.0f;
				curMoveAssoc->flags |= ASSOC_DELETEFADEDOUT;
			}
		}
	}
}

void
PlayerPed_SetInitialStateImpl(CPed *ped)
{
	CPedData *p = PED(ped);
	CPlayerPedData *pl = PLAYER(ped);

	pl->m_nDrunkenness = 0;
	pl->m_nFadeDrunkenness = 0;
	MBlur_ClearDrunkBlur();
	pl->m_nDrunkCountdown = 0;
	pl->m_bAdrenalineActive = false;
	pl->m_nAdrenalineTime = 0;
	Timer_SetTimeScale(1.0f);
	p->m_pSeekTarget = nil;
	p->m_vecSeekPos.x = 0.0f;
	p->m_vecSeekPos.y = 0.0f;
	p->m_vecSeekPos.z = 0.0f;
	p->m_fleeFromPos.x = 0.0f;
	p->m_fleeFromPos.y = 0.0f;
	p->m_fleeFrom = nil;
	p->m_fleeTimer = 0;
	p->m_objective = OBJECTIVE_NONE;
	p->m_prevObjective = OBJECTIVE_NONE;
	ENT(ped)->bUsesCollision = true;
	Ped_ClearAimFlag(ped);
	Ped_ClearLookFlag(ped);
	p->bIsPointingGunAt = false;
	p->bRenderPedInCar = true;
	if (p->m_pFire)
		Fire_Extinguish(p->m_pFire);

	RpAnimBlendClumpRemoveAllAssociations(GetClump(ped));
	Ped_SetPedState((CEntity*)ped, PED_IDLE);
	Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
	p->m_nLastPedState = PED_NONE;
	p->m_animGroup = ASSOCGRP_PLAYER;
	pl->m_fMoveSpeed = 0.0f;
	pl->m_nSelectedWepSlot = WEAPONSLOT_UNARMED;
	pl->m_nEvadeAmount = 0;
	pl->m_pEvadingFrom = nil;
	p->bIsPedDieAnimPlaying = false;
	PlayerPed_SetRealMoveAnim(ped);
	pl->m_bCanBeDamaged = true;
	p->m_pedStats->m_temper = 50;
	pl->m_fWalkAngle = 0.0f;
	if (p->m_attachedTo && !ENT(ped)->bUsesCollision)
		ENT(ped)->bUsesCollision = true;

	p->m_attachedTo = nil;
	p->m_attachWepAmmo = 0;
}

// Destroys an association without the C++ delete
static void
DestroyAssoc(CAnimBlendAssociation *assoc)
{
	AnimAssociation_Destroy(assoc);
	free(assoc);
}

// Whether the tired idle can be played here
static bool
CanPlayTiredIdle(CPed *ped)
{
	return PLAYER(ped)->m_fCurrentStamina < 0.0f && !PED(ped)->bIsAimingGun && !World_TestSphereAgainstWorld(POS(ped), 0.5f,
		nil, true, false, false, false, false, false);
}

void
PlayerPed_SetRealMoveAnim(CPed *ped)
{
	CPedData *p = PED(ped);
	CPlayerPedData *pl = PLAYER(ped);
	void *clump = GetClump(ped);
	CAnimBlendAssociation *curWalkAssoc = RpAnimBlendClumpGetAssociation(clump, ANIM_STD_WALK);
	CAnimBlendAssociation *curRunAssoc = RpAnimBlendClumpGetAssociation(clump, ANIM_STD_RUN);
	CAnimBlendAssociation *curSprintAssoc = RpAnimBlendClumpGetAssociation(clump, ANIM_STD_RUNFAST);
	CAnimBlendAssociation *curWalkStartAssoc = RpAnimBlendClumpGetAssociation(clump, ANIM_STD_STARTWALK);
	CAnimBlendAssociation *curIdleAssoc = RpAnimBlendClumpGetAssociation(clump, ANIM_STD_IDLE);
	CAnimBlendAssociation *curRunStopAssoc = RpAnimBlendClumpGetAssociation(clump, ANIM_STD_RUNSTOP1);
	CAnimBlendAssociation *curRunStopRAssoc = RpAnimBlendClumpGetAssociation(clump, ANIM_STD_RUNSTOP2);
	if (p->bResetWalkAnims) {
		if (curWalkAssoc)
			AnimAssociation_SetCurrentTime(curWalkAssoc, 0.0f);
		if (curRunAssoc)
			AnimAssociation_SetCurrentTime(curRunAssoc, 0.0f);
		if (curSprintAssoc)
			AnimAssociation_SetCurrentTime(curSprintAssoc, 0.0f);
		p->bResetWalkAnims = false;
	}

	if (!curIdleAssoc)
		curIdleAssoc = RpAnimBlendClumpGetAssociation(clump, ANIM_STD_IDLE_TIRED);
	if (!curIdleAssoc)
		curIdleAssoc = RpAnimBlendClumpGetAssociation(clump, ANIM_STD_FIGHT_IDLE);
	if (!curIdleAssoc)
		curIdleAssoc = RpAnimBlendClumpGetAssociation(clump, ANIM_MELEE_IDLE_FIGHTMODE);

	if (!((curRunStopAssoc && AnimAssociation_IsRunning(curRunStopAssoc)) || (curRunStopRAssoc && AnimAssociation_IsRunning(curRunStopRAssoc)))) {

		if ((curRunStopAssoc && curRunStopAssoc->blendDelta >= 0.0f) || (curRunStopRAssoc && curRunStopRAssoc->blendDelta >= 0.0f)) {
			if (curRunStopAssoc) {
				curRunStopAssoc->flags |= ASSOC_DELETEFADEDOUT;
				curRunStopAssoc->blendAmount = 1.0f;
				curRunStopAssoc->blendDelta = -8.0f;
			} else if (curRunStopRAssoc) {
				curRunStopRAssoc->flags |= ASSOC_DELETEFADEDOUT;
				curRunStopRAssoc->blendAmount = 1.0f;
				curRunStopRAssoc->blendDelta = -8.0f;
			}

			Ped_RestoreHeadingRate(ped);
			if (!curIdleAssoc) {
				if (CanPlayTiredIdle(ped))
					curIdleAssoc = AnimManager_BlendAnimation(clump, ASSOCGRP_STD, ANIM_STD_IDLE_TIRED, 8.0f);
				else
					curIdleAssoc = AnimManager_BlendAnimation(clump, p->m_animGroup, ANIM_STD_IDLE, 8.0f);
				p->m_nWaitTimer = (*Timer_GetTimeInMilliseconds()) + General_GetRandomNumberInRangeInt(2500, 4000);
			}
			curIdleAssoc->blendAmount = 0.0f;
			curIdleAssoc->blendDelta = 8.0f;

		} else if (pl->m_fMoveSpeed == 0.0f && !curSprintAssoc) {
			if (!curIdleAssoc) {
				if (CanPlayTiredIdle(ped))
					curIdleAssoc = AnimManager_BlendAnimation(clump, ASSOCGRP_STD, ANIM_STD_IDLE_TIRED, 4.0f);
				else
					curIdleAssoc = AnimManager_BlendAnimation(clump, p->m_animGroup, ANIM_STD_IDLE, 4.0f);

				p->m_nWaitTimer = (*Timer_GetTimeInMilliseconds()) + General_GetRandomNumberInRangeInt(2500, 4000);
			}

			if ((pl->m_fCurrentStamina > 0.0f || p->bIsAimingGun) && curIdleAssoc->animId == ANIM_STD_IDLE_TIRED) {
				AnimManager_BlendAnimation(clump, p->m_animGroup, ANIM_STD_IDLE, 4.0f);

			} else if (p->m_nPedState != PED_FIGHT) {
				if (pl->m_fCurrentStamina < 0.0f && !p->bIsAimingGun && curIdleAssoc->animId != ANIM_STD_IDLE_TIRED
					&& !World_TestSphereAgainstWorld(POS(ped), 0.5f, nil, true, false, false, false, false, false)) {
					AnimManager_BlendAnimation(clump, ASSOCGRP_STD, ANIM_STD_IDLE_TIRED, 4.0f);

				} else if (curIdleAssoc->animId != ANIM_STD_IDLE) {
					AnimManager_BlendAnimation(clump, p->m_animGroup, ANIM_STD_IDLE, 4.0f);
				}
			}
			p->m_nMoveState = PEDMOVE_STILL;

		} else {
			if (curIdleAssoc) {
				CAnimBlendAssociation *tiredIdleAssoc, *fightIdleAnim;
				if (curWalkStartAssoc) {
					curWalkStartAssoc->blendAmount = 1.0f;
					curWalkStartAssoc->blendDelta = 0.0f;
				} else {
					curWalkStartAssoc = AnimManager_AddAnimation(clump, p->m_animGroup, ANIM_STD_STARTWALK);
				}
				if (curWalkAssoc)
					AnimAssociation_SetCurrentTime(curWalkAssoc, 0.0f);
				if (curRunAssoc)
					AnimAssociation_SetCurrentTime(curRunAssoc, 0.0f);

				// Destroy the idle associations
				DestroyAssoc(curIdleAssoc);
				tiredIdleAssoc = RpAnimBlendClumpGetAssociation(clump, ANIM_STD_IDLE_TIRED);
				if (tiredIdleAssoc)
					DestroyAssoc(tiredIdleAssoc);
				fightIdleAnim = RpAnimBlendClumpGetAssociation(clump, ANIM_STD_FIGHT_IDLE);
				if (!fightIdleAnim)
					fightIdleAnim = RpAnimBlendClumpGetAssociation(clump, ANIM_MELEE_IDLE_FIGHTMODE);
				if (fightIdleAnim)
					DestroyAssoc(fightIdleAnim);
				if (curSprintAssoc)
					DestroyAssoc(curSprintAssoc);

				curSprintAssoc = nil;
				p->m_nMoveState = PEDMOVE_WALK;
			}
			if (curRunStopAssoc) {
				DestroyAssoc(curRunStopAssoc);
				Ped_RestoreHeadingRate(ped);
			}
			if (curRunStopRAssoc) {
				DestroyAssoc(curRunStopRAssoc);
				Ped_RestoreHeadingRate(ped);
			}
			if (!curWalkAssoc) {
				curWalkAssoc = AnimManager_AddAnimation(clump, p->m_animGroup, ANIM_STD_WALK);
				curWalkAssoc->blendAmount = 0.0f;
			}
			if (!curRunAssoc) {
				curRunAssoc = AnimManager_AddAnimation(clump, p->m_animGroup, ANIM_STD_RUN);
				curRunAssoc->blendAmount = 0.0f;
			}
			if (curWalkStartAssoc && !(AnimAssociation_IsRunning(curWalkStartAssoc))) {
				DestroyAssoc(curWalkStartAssoc);
				curWalkStartAssoc = nil;
				AnimAssociation_SetRun(curWalkAssoc);
				AnimAssociation_SetRun(curRunAssoc);
			}
			if (p->m_nMoveState == PEDMOVE_SPRINT) {
				if (pl->m_fCurrentStamina < 0.0f && (pl->m_fCurrentStamina <= -150.0f || !curSprintAssoc || curSprintAssoc->blendDelta < 0.0f))
					p->m_nMoveState = PEDMOVE_STILL;

				if (curWalkStartAssoc)
					p->m_nMoveState = PEDMOVE_STILL;
			}

			if (curSprintAssoc && (p->m_nMoveState != PEDMOVE_SPRINT || pl->m_fMoveSpeed < 0.4f)) {
				// Stop sprinting in various conditions
				if (curSprintAssoc->blendAmount == 0.0f) {
					curSprintAssoc->blendDelta = -1000.0f;
					curSprintAssoc->flags |= ASSOC_DELETEFADEDOUT;

				} else if (curSprintAssoc->blendDelta >= 0.0f || curSprintAssoc->blendAmount >= 0.8f) {
					if (pl->m_fMoveSpeed < 0.4f) {
						AnimationId runStopAnim;
						CAnimBlendAssociation *newRunStopAssoc;
						if (AnimAssociation_GetProgress(curSprintAssoc) < 0.5) // double
							runStopAnim = ANIM_STD_RUNSTOP1;
						else
							runStopAnim = ANIM_STD_RUNSTOP2;
						newRunStopAssoc = AnimManager_AddAnimation(clump, ASSOCGRP_STD, runStopAnim);
						newRunStopAssoc->blendAmount = 1.0f;
						AnimAssociation_SetDeleteCallback(newRunStopAssoc, Ped_GetRestoreHeadingRateCB(), ped);
						p->m_headingRate = 0.0f;
						curSprintAssoc->flags |= ASSOC_DELETEFADEDOUT;
						curSprintAssoc->blendDelta = -1000.0f;
						curWalkAssoc->flags &= ~ASSOC_RUNNING;
						curWalkAssoc->blendAmount = 0.0f;
						curWalkAssoc->blendDelta = 0.0f;
						curRunAssoc->flags &= ~ASSOC_RUNNING;
						curRunAssoc->blendAmount = 0.0f;
						curRunAssoc->blendDelta = 0.0f;

					} else if (curSprintAssoc->blendDelta >= 0.0f) { // this condition is absent on mobile
						// Stop sprinting when tired
						curSprintAssoc->flags |= ASSOC_DELETEFADEDOUT;
						curSprintAssoc->blendDelta = -1.0f;
						curRunAssoc->blendDelta = 1.0f;
					}
				} else if (pl->m_fMoveSpeed < 1.0f) {
					curSprintAssoc->blendDelta = -8.0f;
					curRunAssoc->blendDelta = 8.0f;
				}

			} else if (curWalkStartAssoc) {
				// Walk start and walk/run shouldn't run at the same time
				curWalkAssoc->flags &= ~ASSOC_RUNNING;
				curRunAssoc->flags &= ~ASSOC_RUNNING;
				curWalkAssoc->blendAmount = 0.0f;
				curRunAssoc->blendAmount = 0.0f;

			} else if (p->m_nMoveState == PEDMOVE_SPRINT) {
				if (curSprintAssoc) {
					// We have anim, do it
					if (curSprintAssoc->blendDelta < 0.0f) {
						curSprintAssoc->blendDelta = 2.0f;
						curRunAssoc->blendDelta = -2.0f;
					}
				} else {
					// Transition between run-sprint
					curWalkAssoc->blendAmount = 0.0f;
					curRunAssoc->blendAmount = 1.0f;
					curSprintAssoc = AnimManager_BlendAnimation(clump, p->m_animGroup, ANIM_STD_RUNFAST, 2.0f);
				}
				PlayerPed_UseSprintEnergy(ped);
			} else {
				if (pl->m_fMoveSpeed < 1.0f) {
					curWalkAssoc->blendAmount = 1.0f;
					curRunAssoc->blendAmount = 0.0f;
					p->m_nMoveState = PEDMOVE_WALK;
				} else if (pl->m_fMoveSpeed < 2.0f) {
					curWalkAssoc->blendAmount = 2.0f - pl->m_fMoveSpeed;
					curRunAssoc->blendAmount = pl->m_fMoveSpeed - 1.0f;
					p->m_nMoveState = PEDMOVE_RUN;
				} else {
					curWalkAssoc->blendAmount = 0.0f;
					curRunAssoc->blendAmount = 1.0f;
					p->m_nMoveState = PEDMOVE_RUN;
				}
				curWalkAssoc->blendDelta = 0.0f;
				curRunAssoc->blendDelta = 0.0f;
			}
		}
	}
	if (pl->m_bAdrenalineActive) {
		if ((*Timer_GetTimeInMilliseconds()) > pl->m_nAdrenalineTime) {
			pl->m_bAdrenalineActive = false;
			Timer_SetTimeScale(1.0f);
			if (curWalkStartAssoc)
				curWalkStartAssoc->speed = 1.0f;
			if (curWalkAssoc)
				curWalkAssoc->speed = 1.0f;
			if (curRunAssoc)
				curRunAssoc->speed = 1.0f;
			if (curSprintAssoc)
				curSprintAssoc->speed = 1.0f;
		} else {
			Timer_SetTimeScale(1.0f / 3);
			if (curWalkStartAssoc)
				curWalkStartAssoc->speed = 2.0f;
			if (curWalkAssoc)
				curWalkAssoc->speed = 2.0f;
			if (curRunAssoc)
				curRunAssoc->speed = 2.0f;
			if (curSprintAssoc)
				curSprintAssoc->speed = 2.0f;
		}
	} else if (curSprintAssoc) {
		if (Camera_GetActiveCamMode() == CAMERA_MODE_FIXED)
			curSprintAssoc->speed = 0.7f;
		else
			curSprintAssoc->speed = 1.0f;
	}
}

void
PlayerPed_RestoreSprintEnergy(CPed *ped, float restoreSpeed)
{
	if (PLAYER(ped)->m_fCurrentStamina < PLAYER(ped)->m_fMaxStamina)
		PLAYER(ped)->m_fCurrentStamina += restoreSpeed * (*Timer_GetTimeStep()) * 0.5f;
}

float
PlayerPed_DoWeaponSmoothSpray(CPed *ped)
{
	if (PED(ped)->m_nPedState == PED_ATTACK && !PED(ped)->m_pPointGunAt) {
		CWeaponInfo *weaponInfo = WeaponInfo_GetWeaponInfo(GetWeapon(ped)->m_eWeaponType);
		void *clump = GetClump(ped);
		switch (GetWeapon(ped)->m_eWeaponType) {
			case WEAPONTYPE_GOLFCLUB:
			case WEAPONTYPE_NIGHTSTICK:
			case WEAPONTYPE_BASEBALLBAT:
				if (GetFireAnimGround(weaponInfo, false) && RpAnimBlendClumpGetAssociation(clump, GetFireAnimGround(weaponInfo, false)))
					return PI / 176.f;
				else
					return -1.0f;

			case WEAPONTYPE_CHAINSAW:
				if (GetMeleeStartAnim(weaponInfo) && RpAnimBlendClumpGetAssociation(clump, GetMeleeStartAnim(weaponInfo))) {
#ifdef FREE_CAM
					if (Camera_Cam0Using3rdPersonMouseCam()) return -1.0f;
#endif
					return PI / 128.0f;
				}
				else if (GetFireAnimGround(weaponInfo, false) && RpAnimBlendClumpGetAssociation(clump, GetFireAnimGround(weaponInfo, false)))
					return PI / 176.f;
				else
					return PI / 80.f;

			case WEAPONTYPE_PYTHON:
				return PI / 112.f;
			case WEAPONTYPE_SHOTGUN:
			case WEAPONTYPE_SPAS12_SHOTGUN:
			case WEAPONTYPE_STUBBY_SHOTGUN:
				return PI / 112.f;
			case WEAPONTYPE_UZI:
			case WEAPONTYPE_MP5:
				return PI / 112.f;
			case WEAPONTYPE_M4:
			case WEAPONTYPE_RUGER:
				return PI / 112.f;
			case WEAPONTYPE_FLAMETHROWER:
				return PI / 80.f;
			case WEAPONTYPE_M60:
			case WEAPONTYPE_MINIGUN:
			case WEAPONTYPE_HELICANNON:
				return PI / 176.f;
			default:
				return -1.0f;
		}
	} else if (PED(ped)->bIsDucking)
		return PI / 112.f;
	else
		return -1.0f;
}

void
PlayerPed_DoStuffToGoOnFireImpl(CPed *ped)
{
	if (PED(ped)->m_nPedState == PED_SNIPER_MODE)
		Camera_ClearPlayerWeaponMode();
}

bool
PlayerPed_DoesTargetHaveToBeBroken(CPed *ped, CVector target, CWeaponData *weaponUsed)
{
	float dx = target.x - MAT(ped)->px;
	float dy = target.y - MAT(ped)->py;
	float dz = target.z - MAT(ped)->pz;

	return PlayerPedLogic_DoesTargetHaveToBeBroken(Sqrt(dx*dx + dy*dy + dz*dz), WeaponInfo_GetWeaponInfo(weaponUsed->m_eWeaponType)->m_fRange);
}

// Cancels landing anim while running & jumping? I think
void
PlayerPed_RunningLand(CPed *ped, CPad *padUsed)
{
	CAnimBlendAssociation *landAssoc = RpAnimBlendClumpGetAssociation(GetClump(ped), ANIM_STD_FALL_LAND);
	if (landAssoc && landAssoc->currentTime == 0.0f && PLAYER(ped)->m_fMoveSpeed > 1.5f
		&& padUsed && (Pad_GetPedWalkLeftRight(padUsed) != 0.0f || Pad_GetPedWalkUpDown(padUsed) != 0.0f)) {

		landAssoc->blendDelta = -1000.0f;
		landAssoc->flags |= ASSOC_DELETEFADEDOUT;

		AnimAssociation_SetFinishCallback(AnimManager_AddAnimation(GetClump(ped), ASSOCGRP_STD, ANIM_STD_JUMP_LAND), Ped_GetFinishJumpCB(), ped);

		if (PED(ped)->m_nPedState == PED_JUMP)
			Ped_RestorePreviousState(ped);
	}
}

bool
PlayerPed_IsThisPedAnAimingPriority(CPed *ped, CPed *suspect)
{
	CPedData *s = PED(suspect);
	if (!s->bIsPlayerFriend)
		return true;

	if ((CPed*)s->m_pPointGunAt == ped)
		return true;

	switch (s->m_objective) {
		case OBJECTIVE_KILL_CHAR_ON_FOOT:
		case OBJECTIVE_KILL_CHAR_ANY_MEANS:
			if ((CPed*)s->m_pedInObjective == ped)
				return true;

			break;
		default:
			break;
	}
	return s->m_nPedState == PED_ABSEIL;
}

// The ducking controls shared by the sniper and M16 modes
static void
ProcessSniperDuck(CPed *ped, CPad *padUsed)
{
	CPedData *p = PED(ped);
	if (Pad_DuckJustDown(padUsed) && !p->bIsDucking && p->m_nMoveState != PEDMOVE_SPRINT) {
		p->bCrouchWhenShooting = true;
		Ped_SetDuck(ped, 60000, true);
	} else if (p->bIsDucking && (Pad_DuckJustDown(padUsed) || p->m_nMoveState == PEDMOVE_SPRINT)) {
		Ped_ClearDuckEx(ped, true);
		p->bCrouchWhenShooting = false;
	}
}

void
PlayerPed_PlayerControlSniper(CPed *ped, CPad *padUsed)
{
	CPlayerPedData *pl = PLAYER(ped);
	int firingRate;

	PlayerPed_ProcessWeaponSwitch(ped, padUsed);
	Camera_SetPlayerExhaustion((1.0f - (pl->m_fCurrentStamina - -150.0f) / 300.0f) * 0.9f + 0.1f);

	ProcessSniperDuck(ped, padUsed);

	if (!Pad_GetTarget(padUsed) && !PED(ped)->m_attachedTo) {
		Ped_RestorePreviousState(ped);
		Camera_ClearPlayerWeaponMode();
		return;
	}

	firingRate = GetWeapon(ped)->m_eWeaponType == WEAPONTYPE_LASERSCOPE ? 333 : 266;
	if (Pad_WeaponJustDown(padUsed) && (*Timer_GetTimeInMilliseconds()) > GetWeapon(ped)->m_nTimer) {
		CVector firePos = GetFirePosition(ped);
		Weapon_Fire(GetWeapon(ped), (CEntity*)ped, &firePos);
		pl->m_nPadDownPressedInMilliseconds = (*Timer_GetTimeInMilliseconds());
	} else if ((*Timer_GetTimeInMilliseconds()) > pl->m_nPadDownPressedInMilliseconds + firingRate &&
		(*Timer_GetTimeInMilliseconds()) - Timer_GetTimeStepInMilliseconds() < pl->m_nPadDownPressedInMilliseconds + firingRate && Pad_GetWeapon(padUsed)) {

		if (GetWeapon(ped)->m_nAmmoTotal > 0) {
			DMAudio_PlayFrontEndSound(SOUND_WEAPON_AK47_BULLET_ECHO, GetWeapon(ped)->m_eWeaponType);
		}
	}
	Weapon_Update(GetWeapon(ped), PHYS(ped)->m_audioEntityId, nil);
}

// I think R* also used goto in here.
void
PlayerPed_ProcessWeaponSwitch(CPed *ped, CPad *padUsed)
{
	CPedData *p = PED(ped);
	CPlayerPedData *pl = PLAYER(ped);
	int16 mode;

	if (Darkel_FrenzyOnGoing() || p->m_attachedTo)
		goto switchDetectDone;

	mode = Camera_GetPlayerWeaponModeMode();
	if (!p->m_pPointGunAt && !PlayerPed_bDontAllowWeaponChange && GetWeapon(ped)->m_eWeaponType != WEAPONTYPE_DETONATOR) {
		if (Pad_CycleWeaponRightJustDown(padUsed)) {

			if (mode != CAMERA_MODE_M16_1STPERSON
				&& mode != CAMERA_MODE_M16_1STPERSON_RUNABOUT
				&& mode != CAMERA_MODE_SNIPER
				&& mode != CAMERA_MODE_SNIPER_RUNABOUT
				&& mode != CAMERA_MODE_ROCKETLAUNCHER
				&& mode != CAMERA_MODE_ROCKETLAUNCHER_RUNABOUT
				&& mode != CAMERA_MODE_CAMERA) {

				for (pl->m_nSelectedWepSlot = p->m_currentWeapon + 1; pl->m_nSelectedWepSlot < TOTAL_WEAPON_SLOTS; ++pl->m_nSelectedWepSlot) {
					if (HasWeaponSlot(ped, pl->m_nSelectedWepSlot) && Weapon_HasWeaponAmmoToBeUsed(GetWeaponSlot(ped, pl->m_nSelectedWepSlot))) {
#ifdef FIX_BUGS
						goto switchDetectDone;
#else
						goto spentAmmoCheck;
#endif
					}
				}
				pl->m_nSelectedWepSlot = 0;
#ifdef FIX_BUGS
				goto switchDetectDone;
#endif
			}
		} else if (Pad_CycleWeaponLeftJustDown(padUsed)) {
			if (mode != CAMERA_MODE_M16_1STPERSON
				&& mode != CAMERA_MODE_SNIPER
				&& mode != CAMERA_MODE_ROCKETLAUNCHER
				&& mode != CAMERA_MODE_CAMERA) {

				// I don't know what kind of loop that was
				pl->m_nSelectedWepSlot = p->m_currentWeapon - 1;
				do {
					if (pl->m_nSelectedWepSlot < 0)
						pl->m_nSelectedWepSlot = TOTAL_WEAPON_SLOTS - 1;

					if (pl->m_nSelectedWepSlot == WEAPONSLOT_UNARMED)
						break;

					if (HasWeaponSlot(ped, pl->m_nSelectedWepSlot) && Weapon_HasWeaponAmmoToBeUsed(GetWeaponSlot(ped, pl->m_nSelectedWepSlot)))
						break;

					--pl->m_nSelectedWepSlot;
				} while (pl->m_nSelectedWepSlot != WEAPONSLOT_UNARMED);
#ifdef FIX_BUGS
				goto switchDetectDone;
#endif

			}
		}
	}

#ifndef FIX_BUGS
spentAmmoCheck:
#endif
	if (WeaponInfo_GetWeaponInfo(GetWeapon(ped)->m_eWeaponType)->m_eWeaponFire != WEAPON_FIRE_MELEE
		&& (!Pad_GetWeapon(padUsed) || GetWeapon(ped)->m_eWeaponType != WEAPONTYPE_MINIGUN)) {
		if (GetWeapon(ped)->m_nAmmoTotal <= 0) {
			mode = Camera_GetPlayerWeaponModeMode();
			if (mode == CAMERA_MODE_M16_1STPERSON
				|| mode == CAMERA_MODE_SNIPER
				|| mode == CAMERA_MODE_ROCKETLAUNCHER)
				return;

			if (GetWeapon(ped)->m_eWeaponType == WEAPONTYPE_DETONATOR
				&& GetWeaponSlot(ped, WEAPONSLOT_PROJECTILE)->m_eWeaponType == WEAPONTYPE_DETONATOR_GRENADE)
				pl->m_nSelectedWepSlot = WEAPONSLOT_PROJECTILE;
			else
				pl->m_nSelectedWepSlot = p->m_currentWeapon - 1;

			for (; pl->m_nSelectedWepSlot >= WEAPONSLOT_UNARMED; --pl->m_nSelectedWepSlot) {

				// BUG: m_nSelectedWepSlot and GetWeapon(..) takes slot in VC but they compared them against weapon types in whole condition! jeez
#ifdef FIX_BUGS
				if (pl->m_nSelectedWepSlot == WEAPONSLOT_MELEE ||
					(GetWeaponSlot(ped, pl->m_nSelectedWepSlot)->m_nAmmoTotal > 0 && (pl->m_nSelectedWepSlot != WEAPONSLOT_PROJECTILE || GetWeaponSlot(ped, WEAPONSLOT_PROJECTILE)->m_eWeaponType == WEAPONTYPE_DETONATOR_GRENADE))) {
#else
				if ((pl->m_nSelectedWepSlot == WEAPONTYPE_BASEBALLBAT && GetWeaponSlot(ped, WEAPONTYPE_BASEBALLBAT)->m_eWeaponType == WEAPONTYPE_BASEBALLBAT)
					|| (GetWeaponSlot(ped, pl->m_nSelectedWepSlot)->m_nAmmoTotal > 0
					&& pl->m_nSelectedWepSlot != WEAPONTYPE_MOLOTOV && pl->m_nSelectedWepSlot != WEAPONTYPE_GRENADE && pl->m_nSelectedWepSlot != WEAPONTYPE_TEARGAS)) {
#endif
					goto switchDetectDone;
				}
			}
			pl->m_nSelectedWepSlot = WEAPONSLOT_UNARMED;
		}
	}

switchDetectDone:
	if (pl->m_nSelectedWepSlot != p->m_currentWeapon) {
		if (p->m_nPedState != PED_ATTACK && p->m_nPedState != PED_AIM_GUN && p->m_nPedState != PED_FIGHT) {
			Ped_RemoveWeaponAnims(ped, p->m_currentWeapon, -1000.0f);
			PlayerPed_MakeChangesForNewWeaponSlotImpl(ped, pl->m_nSelectedWepSlot);
		}
	}
}

void
PlayerPed_PlayerControlM16(CPed *ped, CPad *padUsed)
{
	CPlayerPedData *pl = PLAYER(ped);

	PlayerPed_ProcessWeaponSwitch(ped, padUsed);
	Camera_SetPlayerExhaustion((1.0f - (pl->m_fCurrentStamina - -150.0f) / 300.0f) * 0.9f + 0.1f);

	ProcessSniperDuck(ped, padUsed);

	if (!Pad_GetTarget(padUsed) && !PED(ped)->m_attachedTo) {
		Ped_RestorePreviousState(ped);
		Camera_ClearPlayerWeaponMode();
	}

	if (Pad_GetWeapon(padUsed) && (*Timer_GetTimeInMilliseconds()) > GetWeapon(ped)->m_nTimer) {
		if (GetWeapon(ped)->m_eWeaponState == WEAPONSTATE_OUT_OF_AMMO) {
			DMAudio_PlayFrontEndSound(SOUND_WEAPON_SNIPER_SHOT_NO_ZOOM, 0.f);
			GetWeapon(ped)->m_nTimer = WeaponInfo_GetWeaponInfo(GetWeapon(ped)->m_eWeaponType)->m_nFiringRate + (*Timer_GetTimeInMilliseconds());
		} else {
			CVector firePos = GetFirePosition(ped);
			Weapon_Fire(GetWeapon(ped), (CEntity*)ped, &firePos);
			pl->m_nPadDownPressedInMilliseconds = (*Timer_GetTimeInMilliseconds());
		}
	} else if ((*Timer_GetTimeInMilliseconds()) > GetWeapon(ped)->m_nTimer &&
		(*Timer_GetTimeInMilliseconds()) - Timer_GetTimeStepInMilliseconds() < GetWeapon(ped)->m_nTimer && GetWeapon(ped)->m_eWeaponState != WEAPONSTATE_OUT_OF_AMMO) {
		DMAudio_PlayFrontEndSound(SOUND_WEAPON_AK47_BULLET_ECHO, GetWeapon(ped)->m_eWeaponType);
	}
	Weapon_Update(GetWeapon(ped), PHYS(ped)->m_audioEntityId, nil);
}

// The jump or evasive dive when the jump button is pressed
static void
JumpOrDive(CPed *ped)
{
	CPlayerPedData *pl = PLAYER(ped);
	if (pl->m_nEvadeAmount != 0 && pl->m_pEvadingFrom) {
		Ped_SetEvasiveDive(ped, pl->m_pEvadingFrom, 1);
		pl->m_nEvadeAmount = 0;
		pl->m_pEvadingFrom = nil;
	} else {
		Ped_SetJump(ped);
	}
}

static bool
IsWeaponHeavy(CPed *ped)
{
	return WeaponInfo_IsFlagSet(WeaponInfo_GetWeaponInfo(GetWeapon(ped)->m_eWeaponType), WEAPONFLAG_HEAVY);
}

void
PlayerPed_PlayerControlFighter(CPed *ped, CPad *padUsed)
{
	float leftRight = Pad_GetPedWalkLeftRight(padUsed);
	float upDown = Pad_GetPedWalkUpDown(padUsed);
	float padMove = Magnitude2D(leftRight, upDown);

	if (padMove > 0.0f) {
		PED(ped)->m_fRotationDest = General_GetRadianAngleBetweenPoints(0.0f, 0.0f, -leftRight, upDown) - Camera_GetOrientation();
		PED(ped)->m_takeAStepAfterAttack = padMove > (2 * PAD_MOVE_TO_GAME_WORLD_MOVE);
		if (Pad_GetSprint(padUsed) && padMove > (1 * PAD_MOVE_TO_GAME_WORLD_MOVE))
			PED(ped)->bIsAttacking = false;
	}

	if (!IsWeaponHeavy(ped) && Pad_JumpJustDown(padUsed))
		JumpOrDive(ped);
}

// The jump push while stuck in the air, shared by the Zelda and 1st person controls
static void
ProcessJumpPush(CPed *ped)
{
	CPedData *p = PED(ped);
	CPhysicalData *phys = PHYS(ped);
	if (p->m_nPedState == PED_JUMP) {
		if (p->bIsInTheAir) {
			if (ENT(ped)->bUsesCollision && !p->bHitSteepSlope && (!p->bHitSomethingLastFrame || phys->m_vecDamageNormal.z > 0.6f)
				&& phys->m_fDistanceTravelled < Timer_GetTimeStepInSeconds()
				&& phys->m_vecMoveSpeed.x*phys->m_vecMoveSpeed.x + phys->m_vecMoveSpeed.y*phys->m_vecMoveSpeed.y + phys->m_vecMoveSpeed.z*phys->m_vecMoveSpeed.z < 0.01f) {

				float pushX, pushY;
				PlayerPedLogic_JumpPush(p->m_fRotationCur, &pushX, &pushY);
				Physical_ApplyMoveForce(phys, pushX, pushY, 0.05f);
			}
		} else if (p->bIsLanding) {
			PLAYER(ped)->m_fMoveSpeed = 0.0f;
		}
	}
}

void
PlayerPed_PlayerControl1stPersonRunAround(CPed *ped, CPad *padUsed)
{
	CPedData *p = PED(ped);
	CPlayerPedData *pl = PLAYER(ped);
	float leftRight = Pad_GetPedWalkLeftRight(padUsed);
	float upDown = Pad_GetPedWalkUpDown(padUsed);
	float padMove = Magnitude2D(leftRight, upDown);
	float padMoveInGameUnit = padMove / PAD_MOVE_TO_GAME_WORLD_MOVE;
	if (padMoveInGameUnit > 0.0f) {
		p->m_fRotationDest = General_LimitRadianAngle(Camera_GetOrientation());
		pl->m_fMoveSpeed = PlayerPedLogic_MoveSpeedRamp(padMoveInGameUnit, pl->m_fMoveSpeed, (*Timer_GetTimeStep()));
	} else {
		pl->m_fMoveSpeed = 0.0f;
	}

	ProcessJumpPush(ped);

	if (p->m_nPedState == PED_ANSWER_MOBILE) {
		PlayerPed_SetRealMoveAnim(ped);
		return;
	}

	if (!IsWeaponHeavy(ped) && Pad_GetSprint(padUsed)) {
		p->m_nMoveState = PEDMOVE_SPRINT;
	}
	if (p->m_nPedState != PED_FIGHT)
		PlayerPed_SetRealMoveAnim(ped);

	if (!p->bIsInTheAir && !IsWeaponHeavy(ped) && Pad_JumpJustDown(padUsed) && p->m_nPedState != PED_JUMP) {
		Ped_ClearAttack(ped);
		PlayerPed_ClearWeaponTargetImpl(ped);
		JumpOrDive(ped);
	}

	// FIX: Fact that PlayIdleAnimations only called through PlayerControlZelda was making it visible to only Classic control players. This isn't fair!
#ifdef FIX_BUGS
	if (p->m_nPedState != PED_FIGHT)
		PlayerPed_PlayIdleAnimations(ped, padUsed);
#endif
}

void
PlayerPed_KeepAreaAroundPlayerClear(CPed *ped)
{
	CPedData *p = PED(ped);
	CVector playerPos, pos;
	int16 lastVehicle;
	CEntity *vehicles[8];
	int i;

	Ped_BuildPedLists(ped);
	for (i = 0; i < p->m_numNearPeds; ++i) {
		CPed *nearPed = p->m_nearPeds[i];
		CPedData *n = PED(nearPed);
		if (n->CharCreatedBy == RANDOM_CHAR && n->m_nPedState != PED_DRIVING && !Ped_DyingOrDead(nearPed)) {
			if (Entity_IsOnScreen((CEntity*)nearPed)) {
				if (n->m_objective == OBJECTIVE_NONE) {
					Ped_SetFindPathAndFlee((CEntity*)nearPed, (CEntity*)ped, 5000);
					Ped_SetMoveState((CEntity*)nearPed, PEDMOVE_WALK);
				} else {
					if (PedLogic_EnteringCar(n))
						Ped_QuitEnteringCar(nearPed);

					Ped_ClearObjective(nearPed);
				}
			} else {
				Entity_FlagToDestroyWhenNextProcessed((CEntity*)nearPed);
			}
		}
	}
	playerPos = InVehicle(ped) ? POS(p->m_pMyVehicle) : POS(ped);

	pos = POS(ped);
	World_FindObjectsInRangeP(&pos, CHECK_NEARBY_THINGS_MAX_DIST, true, &lastVehicle, 6, vehicles, false, true, false, false, false);

	for (i = 0; i < lastVehicle; i++) {
		CVehicle *veh = (CVehicle*)vehicles[i];
		CVehicleData *v = VEH(veh);
		if (v->VehicleCreatedBy != MISSION_VEHICLE) {
			if (ENT(veh)->m_status != STATUS_PLAYER && ENT(veh)->m_status != STATUS_PLAYER_DISABLED) {
				float dx = MAT(veh)->px - playerPos.x;
				float dy = MAT(veh)->py - playerPos.y;
				float dz = MAT(veh)->pz - playerPos.z;
				if (dx*dx + dy*dy + dz*dz > 25.0f) {
					v->AutoPilot.m_nTempAction = TEMPACT_WAIT;
					v->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + 5000;
				} else {
					if ((playerPos.x - MAT(veh)->px) * MAT(veh)->fx + (playerPos.y - MAT(veh)->py) * MAT(veh)->fy > 0.0f)
						v->AutoPilot.m_nTempAction = TEMPACT_REVERSE;
					else
						v->AutoPilot.m_nTempAction = TEMPACT_GOFORWARD;

					v->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + 2000;
				}
				CarCtrl_PossiblyRemoveVehicle(veh);
			}
		}
	}
}

void
PlayerPed_EvaluateNeighbouringTarget(CPed *ped, CEntity *candidate, CEntity **targetPtr, float *lastCloseness, float distLimit, float angleOffset, bool lookToLeft, bool priority)
{
	// priority param is unused
	float dx = MAT(candidate)->px - MAT(ped)->px;
	float dy = MAT(candidate)->py - MAT(ped)->py;
	if (Magnitude2D(dx, dy) <= distLimit) {
		if (!PlayerPed_DoesTargetHaveToBeBroken(ped, POS(candidate), GetWeapon(ped))) {
			CVector camPos;
			float angleBetweenUs, closeness;
			Camera_GetPosition(&camPos);
			angleBetweenUs = General_GetATanOfXY(MAT(candidate)->px - camPos.x, MAT(candidate)->py - camPos.y);

			angleBetweenUs = General_LimitAngle(angleBetweenUs - angleOffset);
			closeness = PlayerPedLogic_NeighbourCloseness(angleBetweenUs, lookToLeft);

			if (closeness > *lastCloseness) {
				*targetPtr = candidate;
				*lastCloseness = closeness;
			}
		}
	}
}

void
PlayerPed_EvaluateTarget(CPed *ped, CEntity *candidate, CEntity **targetPtr, float *lastCloseness, float distLimit, float angleOffset, bool priority)
{
	float dx = MAT(candidate)->px - MAT(ped)->px;
	float dy = MAT(candidate)->py - MAT(ped)->py;
	float dist = Magnitude2D(dx, dy);
	if (dist <= distLimit) {
		if (!PlayerPed_DoesTargetHaveToBeBroken(ped, POS(candidate), GetWeapon(ped))) {
			float angleBetweenUs = General_GetATanOfXY(dx, dy);
			float closeness;
			angleBetweenUs = General_LimitAngle(angleBetweenUs - angleOffset);

			closeness = PlayerPedLogic_TargetCloseness(dist, angleBetweenUs, priority);

			if (closeness > *lastCloseness) {
				*targetPtr = candidate;
				*lastCloseness = closeness;
			}
		}
	}
}

bool
PlayerPed_CanIKReachThisTarget(CPed *ped, CVector target, CWeaponData *weapon, bool zRotImportant)
{
	float angleToFace = General_GetRadianAngleBetweenPoints(target.x, target.y, MAT(ped)->px, MAT(ped)->py);
	float angleDiff = General_LimitRadianAngle(angleToFace - PED(ped)->m_fRotationCur);

	bool canAimWithArm = WeaponInfo_IsFlagSet(WeaponInfo_GetWeaponInfo(weapon->m_eWeaponType), WEAPONFLAG_CANAIM_WITHARM);
	return PlayerPedLogic_CanReachTarget(angleDiff, zRotImportant, canAimWithArm, target.z - MAT(ped)->pz, Magnitude2D(target.x - MAT(ped)->px, target.y - MAT(ped)->py));
}

void
PlayerPed_RotatePlayerToTrackTarget(CPed *ped)
{
	CPedData *p = PED(ped);
	float angleToFace, angleDiff;

	if (WeaponInfo_IsFlagSet(WeaponInfo_GetWeaponInfo(GetWeapon(ped)->m_eWeaponType), WEAPONFLAG_CANAIM_WITHARM))
		return;

	angleToFace = General_GetRadianAngleBetweenPoints(
		MAT(p->m_pPointGunAt)->px, MAT(p->m_pPointGunAt)->py,
		MAT(ped)->px, MAT(ped)->py);

	angleDiff = General_LimitRadianAngle(p->m_fRotationCur - angleToFace);
	if (angleDiff < -DEGTORAD(25.0f)) {
		p->m_fRotationCur -= angleDiff + DEGTORAD(25.0f);
		p->m_fRotationDest -= angleDiff + DEGTORAD(25.0f);

	} else if (angleDiff > DEGTORAD(25.0f)) {
		p->m_fRotationCur -= angleDiff - DEGTORAD(25.0f);
		p->m_fRotationDest -= angleDiff - DEGTORAD(25.0f);
	}
}

// Whether a ped in the pool can be picked as a lock on target
static bool
IsPedTargettable(CPed *ped, CPed *pedToCheck, bool shootablesDoBlock)
{
	CPedData *t = PED(pedToCheck);
	return !Ped_DyingOrDead(pedToCheck)
#ifndef AIMING_VEHICLE_OCCUPANTS // Mobile thing
		&& (!t->bInVehicle || (t->m_pMyVehicle && IsBike(t->m_pMyVehicle)))
#endif
		&& (CPed*)t->m_leader != ped && !t->bNeverEverTargetThisPed
		&& Ped_OurPedCanSeeThisOne(ped, (CEntity*)pedToCheck, shootablesDoBlock) && PlayerPed_CanIKReachThisTarget(ped, POS(pedToCheck), GetWeapon(ped), true);
}

bool
PlayerPed_FindNextWeaponLockOnTarget(CPed *ped, CEntity *previousTarget, bool lookToLeft)
{
	CPlayerPedData *pl = PLAYER(ped);
	CEntity *nextTarget = nil;
	float weaponRange = WeaponInfo_GetWeaponInfo(GetWeapon(ped)->m_eWeaponType)->m_fRange;
	float lastCloseness = -10000.0f;
	CVector camPos;
	float referenceBeta;
	int h, i;

	Camera_GetPosition(&camPos);
	referenceBeta = General_GetATanOfXY(MAT(previousTarget)->px - camPos.x, MAT(previousTarget)->py - camPos.y);

	for (h = CPool_GetSize(Pools_GetPedPool()) - 1; h >= 0; h--) {
		CPed *pedToCheck = ((CPed*)CPool_GetSlot(Pools_GetPedPool(), h));
		if (pedToCheck) {
			if (pedToCheck != ped && (CEntity*)pedToCheck != previousTarget) {
				if (IsPedTargettable(ped, pedToCheck, true)) {
					PlayerPed_EvaluateNeighbouringTarget(ped, (CEntity*)pedToCheck, &nextTarget, &lastCloseness,
						weaponRange, referenceBeta, lookToLeft, PlayerPed_IsThisPedAnAimingPriority(ped, pedToCheck));
				}
			}
		}
	}
	for (i = 0; i < ARRAY_SIZE(pl->m_nTargettableObjects); i++) {
		CObject *obj = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), pl->m_nTargettableObjects[i]));
		if (obj && !Object_GetState(obj)->bHasBeenDamaged && PlayerPed_CanIKReachThisTarget(ped, POS(obj), GetWeapon(ped), true))
			PlayerPed_EvaluateNeighbouringTarget(ped, (CEntity*)obj, &nextTarget, &lastCloseness, weaponRange, referenceBeta, lookToLeft, true);
	}
	if (!nextTarget)
		return false;

	Ped_SetWeaponLockOnTarget(ped, nextTarget);
	PlayerPed_bDontAllowWeaponChange = true;
	Ped_SetPointGunAt(ped, nextTarget);
	return true;
}

bool
PlayerPed_FindWeaponLockOnTarget(CPed *ped)
{
	CPedData *p = PED(ped);
	CPlayerPedData *pl = PLAYER(ped);
	CEntity *nextTarget = nil;
	float weaponRange = WeaponInfo_GetWeaponInfo(GetWeapon(ped)->m_eWeaponType)->m_fRange;
	float lastCloseness, referenceBeta;
	int h, i;

	if (p->m_pPointGunAt) {
		float dx = MAT(p->m_pPointGunAt)->px - MAT(ped)->px;
		float dy = MAT(p->m_pPointGunAt)->py - MAT(ped)->py;
		if (Magnitude2D(dx, dy) > weaponRange) {
			Ped_SetWeaponLockOnTarget(ped, nil);
			return false;
		} else {
			return true;
		}
	}

	lastCloseness = -10000.0f;
	referenceBeta = General_GetATanOfXY(MAT(ped)->fx, MAT(ped)->fy);
	for (h = CPool_GetSize(Pools_GetPedPool()) - 1; h >= 0; h--) {
		CPed *pedToCheck = ((CPed*)CPool_GetSlot(Pools_GetPedPool(), h));
		if (pedToCheck) {
			if (pedToCheck != ped) {
				if (IsPedTargettable(ped, pedToCheck, false)) {
					PlayerPed_EvaluateTarget(ped, (CEntity*)pedToCheck, &nextTarget, &lastCloseness,
						weaponRange, referenceBeta, PlayerPed_IsThisPedAnAimingPriority(ped, pedToCheck));
				}
			}
		}
	}
	for (i = 0; i < ARRAY_SIZE(pl->m_nTargettableObjects); i++) {
		CObject *obj = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), pl->m_nTargettableObjects[i]));
		if (obj && !Object_GetState(obj)->bHasBeenDamaged && PlayerPed_CanIKReachThisTarget(ped, POS(obj), GetWeapon(ped), true))
			PlayerPed_EvaluateTarget(ped, (CEntity*)obj, &nextTarget, &lastCloseness, weaponRange, referenceBeta, true);
	}
	if (!nextTarget)
		return false;

	Ped_SetWeaponLockOnTarget(ped, nextTarget);
	PlayerPed_bDontAllowWeaponChange = true;
	Ped_SetPointGunAt(ped, nextTarget);
	Ped_Say((CEntity*)ped, SOUND_PED_AIMING);
	return true;
}

void
PlayerPed_ProcessAnimGroups(CPed *ped)
{
	CPlayerPedData *pl = PLAYER(ped);
	int32 weaponType = GetWeapon(ped)->m_eWeaponType;
	AssocGroupId groupToSet;
#ifdef PC_PLAYER_CONTROLS
	if ((pl->m_fWalkAngle <= -DEGTORAD(50.0f) || pl->m_fWalkAngle >= DEGTORAD(50.0f))
		&& Camera_ActiveCamUsing3rdPersonMouseCam()
		&& PedLogic_CanStrafeOrMouseControl(PED(ped),
#ifdef FREE_CAM
			Camera_GetFreeCam()
#else
			false
#endif
			)) {

		if (pl->m_fWalkAngle >= -DEGTORAD(130.0f) && pl->m_fWalkAngle <= DEGTORAD(130.0f)) {
			if (pl->m_fWalkAngle > 0.0f) {
				if (weaponType == WEAPONTYPE_ROCKETLAUNCHER)
					groupToSet = ASSOCGRP_ROCKETLEFT;
				else if (weaponType == WEAPONTYPE_CHAINSAW ||
					weaponType == WEAPONTYPE_FLAMETHROWER ||
					weaponType == WEAPONTYPE_MINIGUN)
					groupToSet = ASSOCGRP_CHAINSAWLEFT;
				else
					groupToSet = ASSOCGRP_PLAYERLEFT;
			} else {
				if (weaponType == WEAPONTYPE_ROCKETLAUNCHER)
					groupToSet = ASSOCGRP_ROCKETRIGHT;
				else if (weaponType == WEAPONTYPE_CHAINSAW ||
					weaponType == WEAPONTYPE_FLAMETHROWER ||
					weaponType == WEAPONTYPE_MINIGUN)
					groupToSet = ASSOCGRP_CHAINSAWRIGHT;
				else
					groupToSet = ASSOCGRP_PLAYERRIGHT;
			}
		} else {
			if (weaponType == WEAPONTYPE_ROCKETLAUNCHER)
				groupToSet = ASSOCGRP_ROCKETBACK;
			else if (weaponType == WEAPONTYPE_CHAINSAW ||
				weaponType == WEAPONTYPE_FLAMETHROWER ||
				weaponType == WEAPONTYPE_MINIGUN)
				groupToSet = ASSOCGRP_CHAINSAWBACK;
			else
				groupToSet = ASSOCGRP_PLAYERBACK;
		}
	} else
#endif
	{
		if (weaponType == WEAPONTYPE_ROCKETLAUNCHER) {
			groupToSet = ASSOCGRP_PLAYERROCKET;
		} else {
			if (weaponType == WEAPONTYPE_BASEBALLBAT
				 || weaponType == WEAPONTYPE_MACHETE)
				groupToSet = ASSOCGRP_PLAYERBBBAT;
			else if (weaponType == WEAPONTYPE_CHAINSAW ||
				weaponType == WEAPONTYPE_FLAMETHROWER ||
				weaponType == WEAPONTYPE_MINIGUN)
				groupToSet = ASSOCGRP_PLAYERCHAINSAW;
			else if (weaponType != WEAPONTYPE_COLT45 && weaponType != WEAPONTYPE_UZI
				// I hope this is an inlined function...
				&& weaponType != WEAPONTYPE_PYTHON && weaponType != WEAPONTYPE_TEC9
				&& weaponType != WEAPONTYPE_SILENCED_INGRAM && weaponType != WEAPONTYPE_MP5
				&& weaponType != WEAPONTYPE_GOLFCLUB && weaponType != WEAPONTYPE_KATANA
				&& weaponType != WEAPONTYPE_CAMERA) {
				if (!Weapon_IsType2Handed(weaponType)) {
					groupToSet = ASSOCGRP_PLAYER;
				} else {
					groupToSet = ASSOCGRP_PLAYER2ARMED;
				}
			} else {
				groupToSet = ASSOCGRP_PLAYER1ARMED;
			}
		}
	}

	if (PED(ped)->m_animGroup != groupToSet) {
		PED(ped)->m_animGroup = groupToSet;
		PlayerPed_ReApplyMoveAnimsImpl(ped);
	}
}

void
PlayerPed_ProcessPlayerWeapon(CPed *ped, CPad *padUsed)
{
	CPedData *p = PED(ped);
	CPlayerPedData *pl = PLAYER(ped);
	CWeaponInfo *weaponInfo = WeaponInfo_GetWeaponInfo(GetWeapon(ped)->m_eWeaponType);
#ifdef FREE_CAM
	static int8 changedHeadingRate = 0;
	static int8 pointedGun = 0;
#endif

	if (pl->m_bHasLockOnTarget && !p->m_pPointGunAt) {
		Camera_ClearPlayerWeaponMode();
		WeaponEffects_ClearCrossHair();
		Ped_ClearPointGunAt(ped);
	}

	if (Pad_DuckJustDown(padUsed) && !p->bIsDucking && p->m_nMoveState != PEDMOVE_SPRINT) {
#ifdef FIX_BUGS
		// fix tommy being locked into looking at the same spot if you duck just after starting to shoot
		if (!p->m_pPointGunAt)
			Ped_ClearPointGunAt(ped);
#endif
		p->bCrouchWhenShooting = true;
		Ped_SetDuck(ped, 60000, true);
	} else if (p->bIsDucking && (Pad_DuckJustDown(padUsed) || p->m_nMoveState == PEDMOVE_SPRINT ||
		Pad_GetSprint(padUsed) || Pad_JumpJustDown(padUsed) || Pad_ExitVehicleJustDown(padUsed))) {

#ifdef FIX_BUGS
		// same fix as above except for standing up
		if (!p->m_pPointGunAt)
			Ped_ClearPointGunAt(ped);
#endif
		Ped_ClearDuckEx(ped, true);
		p->bCrouchWhenShooting = false;
	}

	if (WeaponInfo_IsFlagSet(weaponInfo, WEAPONFLAG_CANAIM))
		p->m_wepAccuracy = 95;
	else
		p->m_wepAccuracy = 100;

	if (!p->m_pFire) {
		int32 weapon = GetWeapon(ped)->m_eWeaponType;
		if (weapon == WEAPONTYPE_ROCKETLAUNCHER || weapon == WEAPONTYPE_SNIPERRIFLE ||
			weapon == WEAPONTYPE_LASERSCOPE || weapon == WEAPONTYPE_M4 ||
			weapon == WEAPONTYPE_RUGER || weapon == WEAPONTYPE_M60 ||
			weapon == WEAPONTYPE_CAMERA) {

			if (Pad_TargetJustDown(padUsed) || Camera_GetJustJumpedOutOf1stPersonBecauseOfTarget()) {
#ifdef FREE_CAM
				if (Camera_GetFreeCam() && Camera_Cam0Using3rdPersonMouseCam()) {
					p->m_fRotationCur = General_LimitRadianAngle(-Camera_GetOrientation());
					Placeable_SetHeading(Entity_GetPlaceable((CEntity*)ped), p->m_fRotationCur);
				}
#endif
				if (weapon == WEAPONTYPE_ROCKETLAUNCHER)
					Camera_SetNewPlayerWeaponMode(CAMERA_MODE_ROCKETLAUNCHER, 0, 0);
				else if (weapon == WEAPONTYPE_SNIPERRIFLE || weapon == WEAPONTYPE_LASERSCOPE)
					Camera_SetNewPlayerWeaponMode(CAMERA_MODE_SNIPER, 0, 0);
				else if (weapon == WEAPONTYPE_CAMERA)
					Camera_SetNewPlayerWeaponMode(CAMERA_MODE_CAMERA, 0, 0);
				else
					Camera_SetNewPlayerWeaponMode(CAMERA_MODE_M16_1STPERSON, 0, 0);

				pl->m_fMoveSpeed = 0.0f;
				AnimManager_BlendAnimation(GetClump(ped), ASSOCGRP_STD, ANIM_STD_IDLE, 1000.0f);
				Ped_SetPedState((CEntity*)ped, PED_SNIPER_MODE);
				return;
			}
			if (!Camera_Using1stPersonWeaponMode())
				if (weapon == WEAPONTYPE_ROCKETLAUNCHER || weapon == WEAPONTYPE_SNIPERRIFLE || weapon == WEAPONTYPE_LASERSCOPE || weapon == WEAPONTYPE_CAMERA)
					return;
		}
	}

	if (Pad_GetWeapon(padUsed) && p->m_nMoveState != PEDMOVE_SPRINT) {
		if (pl->m_nSelectedWepSlot == p->m_currentWeapon) {
			if (p->m_pPointGunAt) {
				if (p->m_nPedState == PED_ATTACK) {
					pl->m_fAttackButtonCounter *= Pow(0.94f, (*Timer_GetTimeStep()));
				} else {
					pl->m_fAttackButtonCounter = 0.0f;
				}
				Ped_SetAttack(ped, p->m_pPointGunAt);
			} else {
				if (p->m_nPedState == PED_ATTACK) {
					if (Pad_WeaponJustDown(padUsed)) {
						pl->m_bHaveTargetSelected = true;
					} else if (!pl->m_bHaveTargetSelected) {
						pl->m_fAttackButtonCounter += (*Timer_GetTimeStepNonClipped());
					}
				} else {
					pl->m_fAttackButtonCounter = 0.0f;
					pl->m_bHaveTargetSelected = false;
				}
				if (GetWeapon(ped)->m_eWeaponType != WEAPONTYPE_UNARMED && GetWeapon(ped)->m_eWeaponType != WEAPONTYPE_BRASSKNUCKLE &&
					!WeaponInfo_IsFlagSet(weaponInfo, WEAPONFLAG_FIGHTMODE)) {

					if ((GetWeapon(ped)->m_eWeaponType != WEAPONTYPE_DETONATOR && GetWeapon(ped)->m_eWeaponType != WEAPONTYPE_DETONATOR_GRENADE) ||
						Pad_WeaponJustDown(padUsed))
						Ped_SetAttack(ped, nil);

				} else if (Pad_WeaponJustDown(padUsed)) {
					if (pl->m_fMoveSpeed < 1.0f || p->m_nPedState == PED_FIGHT)
						Ped_StartFightAttack(ped, Pad_GetWeapon(padUsed));
					else
						Ped_SetAttack(ped, nil);
				}
			}
		}
	} else {
		p->m_pedIK.m_flags &= ~PEDIK_LOOKAROUND_HEAD_ONLY;
		if (p->m_nPedState == PED_ATTACK) {
			pl->m_bHaveTargetSelected = true;
			p->bIsAttacking = false;
		}
	}

#ifdef FREE_CAM
	if (changedHeadingRate == 2) changedHeadingRate = 1;
	if (pointedGun == 2) pointedGun = 1;

	// Rotate player/arm when shooting. We don't have auto-rotation anymore
	if (Camera_GetUseMouse3rdPerson() && Camera_GetFreeCam() &&
		pl->m_nSelectedWepSlot == p->m_currentWeapon && p->m_nMoveState != PEDMOVE_SPRINT) {

#define CAN_AIM_WITH_ARM (WeaponInfo_IsFlagSet(weaponInfo, WEAPONFLAG_CANAIM_WITHARM) && !p->bIsDucking && !p->bCrouchWhenShooting)
		// Weapons except throwable and melee ones
		if (weaponInfo->m_nWeaponSlot > 2) {
			if ((Pad_GetTarget(padUsed) && CAN_AIM_WITH_ARM) || Pad_GetWeapon(padUsed)) {
				float limitedCam = General_LimitRadianAngle(-Camera_GetOrientation());

				pl->m_cachedCamSource = *Camera_GetActiveCamSourcePtr();
				pl->m_cachedCamFront = *Camera_GetActiveCamFrontPtr();
				pl->m_cachedCamUp = *Camera_GetActiveCamUpPtr();

				// On this one we can rotate arm.
				if (CAN_AIM_WITH_ARM) {
					pointedGun = 2;
					pl->m_bFreeAimActive = true;
					Ped_SetLookFlagAngle(ped, limitedCam, true, true);
					Ped_SetAimFlagAngle(ped, limitedCam);
					Ped_SetLookTimer(ped, INT32_MAX);
					pl->m_fFPSMoveHeading = Camera_Find3rdPersonQuickAimPitch();
					if (p->m_nPedState != PED_ATTACK && p->m_nPedState != PED_AIM_GUN) {
						// This is a seperate ped state just for pointing gun. Used for target button
						Ped_SetPointGunAt(ped, nil);
					}
				} else {
					p->m_fRotationDest = limitedCam;
					changedHeadingRate = 2;
					p->m_headingRate = 12.5f;

					// Anim. fix for shotgun, ak47 and m16 (we must finish rot. it quickly)
					if (WeaponInfo_IsFlagSet(weaponInfo, WEAPONFLAG_CANAIM) && Pad_WeaponJustDown(padUsed)) {
						float limitedRotDest;
						p->m_fRotationCur = General_LimitRadianAngle(p->m_fRotationCur);
						limitedRotDest = PedLogic_WrapDestRotation(p->m_fRotationDest, p->m_fRotationCur);

						p->m_fRotationCur += (limitedRotDest - p->m_fRotationCur) / 2;
					}
				}
			}
		}
#undef CAN_AIM_WITH_ARM
	}
	if (changedHeadingRate == 1) {
		changedHeadingRate = 0;
		Ped_RestoreHeadingRate(ped);
	}
	if (pointedGun == 1) {
		if (p->m_nPedState == PED_ATTACK) {
			if (!Pad_GetWeapon(padUsed) && (p->m_pedIK.m_flags & PEDIK_GUN_POINTED_SUCCESSFULLY) == 0) {
				float limitedCam = General_LimitRadianAngle(-Camera_GetOrientation());

				Ped_SetAimFlagAngle(ped, limitedCam);
				pl->m_fFPSMoveHeading = Camera_Find3rdPersonQuickAimPitch();
				pl->m_bFreeAimActive = true;
			}
		} else {
			pointedGun = 0;
			Ped_ClearPointGunAt(ped);
		}
	}
#endif

	if (Pad_GetTarget(padUsed) && pl->m_nSelectedWepSlot == p->m_currentWeapon && p->m_nMoveState != PEDMOVE_SPRINT && !Camera_Using1stPersonWeaponMode() && WeaponInfo_IsFlagSet(weaponInfo, WEAPONFLAG_CANAIM)) {
		if (p->m_pPointGunAt) {
			// what??
			if (!p->m_pPointGunAt
#ifdef FREE_CAM
				|| (!Camera_GetFreeCam() && Camera_GetUseMouse3rdPerson())
#else
				|| Camera_GetUseMouse3rdPerson()
#endif
			) {
				PlayerPed_ClearWeaponTargetImpl(ped);
				return;
			}

			if (Entity_IsPed(ENT(p->m_pPointGunAt)) && (
#ifndef AIMING_VEHICLE_OCCUPANTS
				(PED(p->m_pPointGunAt)->bInVehicle && (!PED(p->m_pPointGunAt)->m_pMyVehicle || !IsBike(PED(p->m_pPointGunAt)->m_pMyVehicle))) ||
#endif
				(!Game_nastyGame && Ped_DyingOrDead((CPed*)p->m_pPointGunAt)))) {
				PlayerPed_ClearWeaponTargetImpl(ped);
				return;
			}
			if (PlayerPed_DoesTargetHaveToBeBroken(ped, POS(p->m_pPointGunAt), GetWeapon(ped)) ||
				(!p->bCanPointGunAtTarget && !WeaponInfo_IsFlagSet(weaponInfo, WEAPONFLAG_CANAIM_WITHARM))) { // this line isn't on Mobile, idk why
				PlayerPed_ClearWeaponTargetImpl(ped);
				return;
			}

			if (p->m_pPointGunAt) {
				PlayerPed_RotatePlayerToTrackTarget(ped);
			}

			if (p->m_pPointGunAt) {
				if (Pad_ShiftTargetLeftJustDown(padUsed))
					PlayerPed_FindNextWeaponLockOnTarget(ped, p->m_pPointGunAt, true);
				if (Pad_ShiftTargetRightJustDown(padUsed))
					PlayerPed_FindNextWeaponLockOnTarget(ped, p->m_pPointGunAt, false);
			}
			Camera_SetNewPlayerWeaponMode(CAMERA_MODE_SYPHON, 0, 0);
			Camera_UpdateAimingCoors(&POS(p->m_pPointGunAt));

		} else if (!Camera_GetUseMouse3rdPerson()) {
			if (Pad_TargetJustDown(padUsed) || Camera_GetJustJumpedOutOf1stPersonBecauseOfTarget())
				PlayerPed_FindWeaponLockOnTarget(ped);
		}
	} else if (p->m_pPointGunAt) {
		PlayerPed_ClearWeaponTargetImpl(ped);
	}

	if (p->m_pPointGunAt) {
		CVector markPos;
		WeaponEffectsVector position;
		if (Entity_IsPed(ENT(p->m_pPointGunAt))) {
			PedIK_GetComponentPosition(&PED(p->m_pPointGunAt)->m_pedIK, (RwV3d*)&markPos, PED_MID);
		} else {
			markPos = POS(p->m_pPointGunAt);
		}
		position.x = markPos.x;
		position.y = markPos.y;
		position.z = markPos.z;
		if (p->bCanPointGunAtTarget)
			WeaponEffects_MarkTarget(position, 64, 0, 0, 255, 0.8f);
		else
			WeaponEffects_MarkTarget(position, 64, 32, 0, 255, 0.8f);
	}
	pl->m_bHasLockOnTarget = p->m_pPointGunAt != nil;
}

bool
PlayerPed_MovementDisabledBecauseOfTargeting(CPed *ped)
{
	return PED(ped)->m_pPointGunAt && !WeaponInfo_IsFlagSet(WeaponInfo_GetWeaponInfo(GetWeapon(ped)->m_eWeaponType), WEAPONFLAG_CANAIM_WITHARM);
}

void
PlayerPed_PlayerControlZelda(CPed *ped, CPad *padUsed)
{
	CPedData *p = PED(ped);
	CPlayerPedData *pl = PLAYER(ped);
	float smoothSprayRate = PlayerPed_DoWeaponSmoothSpray(ped);
	float camOrientation = Camera_GetOrientation();
	float leftRight = Pad_GetPedWalkLeftRight(padUsed);
	float upDown = Pad_GetPedWalkUpDown(padUsed);
	float padMoveInGameUnit;
	bool smoothSprayWithoutMove = false;

	if (PlayerPed_MovementDisabledBecauseOfTargeting(ped)) {
		upDown = 0.0f;
		leftRight = 0.0f;
	}

	if (smoothSprayRate > 0.0f && upDown > 0.0f) {
		padMoveInGameUnit = 0.0f;
		smoothSprayWithoutMove = true;
	} else {
		padMoveInGameUnit = Magnitude2D(leftRight, upDown) / PAD_MOVE_TO_GAME_WORLD_MOVE;
	}

#ifdef FREE_CAM
	if (Camera_Cam0Using3rdPersonMouseCam() && smoothSprayRate > 0.0f) {
		padMoveInGameUnit = 0.0f;
		smoothSprayWithoutMove = false;
	}
#endif

	if (padMoveInGameUnit > 0.0f || smoothSprayWithoutMove) {
		float padHeading = General_GetRadianAngleBetweenPoints(0.0f, 0.0f, -leftRight, upDown);
		float neededTurn = General_LimitRadianAngle(padHeading - camOrientation);
		if (smoothSprayRate > 0.0f) {
			p->m_fRotationDest = p->m_fRotationCur - leftRight / 128.0f * smoothSprayRate * (*Timer_GetTimeStep());
		} else {
			p->m_fRotationDest = neededTurn;
		}

		pl->m_fMoveSpeed = PlayerPedLogic_MoveSpeedRamp(padMoveInGameUnit, pl->m_fMoveSpeed, (*Timer_GetTimeStep()));

	} else {
		pl->m_fMoveSpeed = 0.0f;
	}

	ProcessJumpPush(ped);

	if (p->m_nPedState == PED_ANSWER_MOBILE) {
		PlayerPed_SetRealMoveAnim(ped);
		return;
	}

	if (!IsWeaponHeavy(ped) && Pad_GetSprint(padUsed)) {
		CPhysical *surf = (CPhysical*)p->m_pCurrentPhysSurface;
		if (!surf || (!PHYS(surf)->bInfiniteMass || PHYS(surf)->m_phy_flagA08))
			p->m_nMoveState = PEDMOVE_SPRINT;
	}

	if (p->m_nPedState != PED_FIGHT)
		PlayerPed_SetRealMoveAnim(ped);

	if (!p->bIsInTheAir && !IsWeaponHeavy(ped)
		&& Pad_JumpJustDown(padUsed) && p->m_nPedState != PED_JUMP) {
		Ped_ClearAttack(ped);
		PlayerPed_ClearWeaponTargetImpl(ped);
		JumpOrDive(ped);
	}
	PlayerPed_PlayIdleAnimations(ped, padUsed);
}

// Finds nice positions for peds to duck and shoot player. And it's inside PlayerPed, this is treachery!
void
PlayerPed_FindNewAttackPoints(CPed *ped)
{
	CPlayerPedData *pl = PLAYER(ped);
	CEntity *entities[6];
	int16 numEnts;
	float rightMult, fwdMult;
	int i;

	for (i = 0; i < ARRAY_SIZE(pl->m_pPedAtSafePos); i++) {
		CPed *safeNeighbour = pl->m_pPedAtSafePos[i];
		if (safeNeighbour) {
			if (PED(safeNeighbour)->m_nPedState == PED_DEAD || (CPed*)PED(safeNeighbour)->m_pedInObjective != ped) {
				pl->m_vecSafePos[i].x = 0.0f;
				pl->m_vecSafePos[i].y = 0.0f;
				pl->m_vecSafePos[i].z = 0.0f;
				pl->m_pPedAtSafePos[i] = nil;
			}
		} else {
			pl->m_vecSafePos[i].x = 0.0f;
			pl->m_vecSafePos[i].y = 0.0f;
			pl->m_vecSafePos[i].z = 0.0f;
		}
	}
	World_FindObjectsInRangeP(&POS(ped), 18.0f, true, &numEnts, 6, entities, true, false, false, true, false);
	for (i = 0; i < numEnts; ++i) {
		CEntity *ent = entities[i];
		int16 mi = ENT(ent)->m_modelIndex;
		CMatrix *m = MAT(ent);
		VectorMath3 dirTowardsUs;
		CVector entAttackPoint, attackerPos;

		if (!Entity_IsObject(ENT(ent)) || Object_GetState((CObject*)ent)->m_nSpecialCollisionResponseCases == COLLRESPONSE_FENCEPART)
			if (!IsTreeModel(mi))
				continue;

		if (mi == MI_TRAFFICLIGHTS) {
			rightMult = 2.957f;
			fwdMult = 0.147f;

		} else if (mi == MI_SINGLESTREETLIGHTS1) {
			rightMult = 0.744f;
			fwdMult = 0.0f;

		} else if (mi == MI_SINGLESTREETLIGHTS2) {
			rightMult = 0.043f;
			fwdMult = 0.0f;

		} else if (mi == MI_SINGLESTREETLIGHTS3) {
			rightMult = 1.143f;
			fwdMult = 0.145f;

		} else if (mi == MI_DOUBLESTREETLIGHTS) {
			rightMult = 0.744f;
			fwdMult = 0.0f;

		} else if (mi == MI_LAMPPOST1) {
			rightMult = 0.744f;
			fwdMult = 0.0f;

		} else if (mi == MI_TRAFFICLIGHT01) {
			rightMult = 2.957f;
			fwdMult = 0.147f;

		} else if (mi == MI_LITTLEHA_POLICE) {
			rightMult = 0.0f;
			fwdMult = 0.0f;

		} else if (mi == MI_PARKBENCH) {
			rightMult = 0.0f;
			fwdMult = 0.0f;

		} else if (IsTreeModel(mi)) {
			rightMult = 0.0f;
			fwdMult = 0.0f;
		} else
			continue;

		entAttackPoint.x = rightMult * m->rx + fwdMult * m->fx + m->px;
		entAttackPoint.y = rightMult * m->ry + fwdMult * m->fy + m->py;
		entAttackPoint.z = m->pz;
		// For now it's dist, not attackerPos
		dirTowardsUs.x = MAT(ped)->px - entAttackPoint.x;
		dirTowardsUs.y = MAT(ped)->py - entAttackPoint.y;
		dirTowardsUs.z = MAT(ped)->pz - entAttackPoint.z;
		VectorMath_Normalise(&dirTowardsUs);
		dirTowardsUs.x *= 2.0f;
		dirTowardsUs.y *= 2.0f;
		dirTowardsUs.z *= 2.0f;
		// To make cop farther from us
		attackerPos.x = entAttackPoint.x - dirTowardsUs.x;
		attackerPos.y = entAttackPoint.y - dirTowardsUs.y;
		attackerPos.z = entAttackPoint.z - dirTowardsUs.z;
		PedPlacement_CFindZ(attackerPos.x, attackerPos.y, &attackerPos.z);
		if (PedPlacement_CIsClear(attackerPos.x, attackerPos.y, attackerPos.z, -1.0f, -1, nil))
			pl->m_vecSafePos[i] = attackerPos;
	}
}

void
PlayerPed_ProcessControl(CPed *ped)
{
	CPedData *p = PED(ped);
	CPlayerPedData *pl = PLAYER(ped);
	CPad *padUsed;
	float moveSpeed2D;

	// Mobile has some debug/abandoned cheat thing in here: "gbFrankenTommy"

	if (pl->m_nEvadeAmount != 0)
		--pl->m_nEvadeAmount;

	if (pl->m_nEvadeAmount == 0)
		pl->m_pEvadingFrom = nil;

	if (Wanted_GetWantedLevel(pl->m_pWanted) > 0)
		PlayerPed_FindNewAttackPoints(ped);

	PlayerPed_UpdateMeleeAttackers(ped);

	// rouz edit, glue to veh
	if (rouz.glue_veh && Ped_IsPlayer((CEntity*)ped))
	{
		CPed *player = (CPed*)FindPlayerPed();
		CVehicle *veh = (CVehicle *) rouz.glue_veh;

		PED(player)->bIsStanding = true;
		PED(player)->bWasStanding = true;
		PED(player)->bIsInTheAir = false;
		PHYS(player)->bIsFrozen = 0;

		MAT(player)->px = MAT(veh)->px + 0.0f;
		MAT(player)->py = MAT(veh)->py + 0.0f;
		MAT(player)->pz = MAT(veh)->pz + 2.0f;
		PHYS(player)->m_vecMoveSpeed.x = PHYS(veh)->m_vecMoveSpeed.x + 0.0f;
		PHYS(player)->m_vecMoveSpeed.y = PHYS(veh)->m_vecMoveSpeed.y + 0.0f;
		PHYS(player)->m_vecMoveSpeed.z = PHYS(veh)->m_vecMoveSpeed.z + 0.0f;
		Physical_ApplyMoveSpeed(Entity_GetPlaceable((CEntity*)player), PHYS(player), (*Timer_GetTimeStep()));
	}

	// rouz edit, health regen
	if (rouz.health_regen && Ped_IsPlayer((CEntity*)ped))
	{
		CPed *player = (CPed*)FindPlayerPed();

		if (player)
		{
			// Initialise
			if (rouz.base_player_health == 0.)
				rouz.base_player_health = PED(player)->m_fHealth;

			// If health has just gone down
			if (rouz.prev_player_health > PED(player)->m_fHealth)
			{
				rouz.base_player_health = PED(player)->m_fHealth;
				rouz.health_drop_time = get_game_time();
			}

			PED(player)->m_fHealth = mix(World_Players[0].m_nMaxHealth, rouz.base_player_health, gaussian((get_game_time() - rouz.health_drop_time) / 30.));

			rouz.prev_player_health = PED(player)->m_fHealth;
		}
	}

	if (p->m_pCurrentPhysSurface && Entity_IsVehicle(ENT(p->m_pCurrentPhysSurface)) && IsBoat((CVehicle*)p->m_pCurrentPhysSurface)) {
		p->bTryingToReachDryLand = true;

	} else if (!(((uint8)(*Timer_GetFrameCounter()) + ENT(ped)->m_randomSeed) & 0xF)) {
		CVehicle *nearVeh = (CVehicle*)World_TestSphereAgainstWorld(POS(ped), 7.0f, nil, false, true, false, false, false, false);
		if (nearVeh && IsBoat(nearVeh))
			p->bTryingToReachDryLand = true;
		else
			p->bTryingToReachDryLand = false;
	}

	if (pl->m_nFadeDrunkenness) {
		if (pl->m_nDrunkenness - 1 > 0) {
			--pl->m_nDrunkenness;
		} else {
			pl->m_nDrunkenness = 0;
			MBlur_ClearDrunkBlur();
			pl->m_nFadeDrunkenness = 0;
		}
	}
	if (pl->m_nDrunkenness != 0) {
		MBlur_SetDrunkBlur(pl->m_nDrunkenness / 255.f);
	}
	//+ rouz edit (Claude)
	// The free fall picks up what the collisions did to the speed
	PlayerSwim_BeforeControl(ped);
	//- rouz edit (Claude)
	Ped_ProcessControlBase(ped);
	PlayerPed_SetNearbyPedsToInteractWithPlayer(ped);
	if (ENT(ped)->bWasPostponed)
		return;

	padUsed = GetPadFromPlayer((CPlayerPed*)ped);
	Wanted_Update(pl->m_pWanted);
	References_PruneReferences((CEntity*)ped);

	//+ rouz edit (Claude)
	// Swimming and free falling replace the rest of the player control
	if (PlayerSwim_ProcessPlayer(ped, padUsed)) {
		if (!ENT(ped)->bIsVisible)
			Entity_UpdateRpHAnim((CEntity*)ped);
		return;
	}
	//- rouz edit (Claude)

	if (GetWeapon(ped)->m_eWeaponType == WEAPONTYPE_MINIGUN) {
		CWeaponInfo *weaponInfo = WeaponInfo_GetWeaponInfo(GetWeapon(ped)->m_eWeaponType);
		CAnimBlendAssociation *fireAnim = RpAnimBlendClumpGetAssociation(GetClump(ped), GetPrimaryFireAnim(weaponInfo));
		if (fireAnim && fireAnim->currentTime - fireAnim->timeStep < weaponInfo->m_fAnimLoopEnd && p->m_nPedState == PED_ATTACK) {
			if (pl->m_fGunSpinSpeed < 0.45f) {
				pl->m_fGunSpinSpeed = PlayerPedLogic_GunSpinUp(pl->m_fGunSpinSpeed, (*Timer_GetTimeStep()));
			}

			if (Pad_GetWeapon(padUsed) && GetWeapon(ped)->m_nAmmoTotal > 0 && fireAnim->currentTime >= weaponInfo->m_fAnimLoopStart) {
				DMAudio_PlayOneShot(PHYS(ped)->m_audioEntityId, SOUND_WEAPON_MINIGUN_ATTACK, 0.0f);
			} else {
				DMAudio_PlayOneShot(PHYS(ped)->m_audioEntityId, SOUND_WEAPON_MINIGUN_2, pl->m_fGunSpinSpeed * (20.f / 9));
			}
		} else {
			if (pl->m_fGunSpinSpeed > 0.0f) {
				if (pl->m_fGunSpinSpeed >= 0.45f) {
					DMAudio_PlayOneShot(PHYS(ped)->m_audioEntityId, SOUND_WEAPON_MINIGUN_3, 0.0f);
				}
				pl->m_fGunSpinSpeed = PlayerPedLogic_GunSpinDown(pl->m_fGunSpinSpeed, (*Timer_GetTimeStep()));
			}
		}
	}
	if (GetWeapon(ped)->m_eWeaponType == WEAPONTYPE_CHAINSAW && p->m_nPedState != PED_ATTACK && !p->bInVehicle) {
		DMAudio_PlayOneShot(PHYS(ped)->m_audioEntityId, SOUND_WEAPON_CHAINSAW_IDLE, 0.0f);
	}

	if (p->m_nMoveState != PEDMOVE_RUN && p->m_nMoveState != PEDMOVE_SPRINT)
		PlayerPed_RestoreSprintEnergy(ped, 1.0f);
	else if (p->m_nMoveState == PEDMOVE_RUN)
		PlayerPed_RestoreSprintEnergy(ped, 0.3f);

	if (p->m_nPedState == PED_DEAD) {
		PlayerPed_ClearWeaponTargetImpl(ped);
		return;
	}
	if (p->m_nPedState == PED_DIE) {
		PlayerPed_ClearWeaponTargetImpl(ped);
		if ((*Timer_GetTimeInMilliseconds()) > p->m_bloodyFootprintCountOrDeathTime + 4000)
			Ped_SetDead(ped);
		return;
	}
	if (p->m_nPedState == PED_DRIVING && p->m_objective != OBJECTIVE_LEAVE_CAR) {
		if (!Replay_IsPlayingBack() || p->m_pMyVehicle) {
			CVehicle *myVeh = p->m_pMyVehicle;
			if (IsCar(myVeh) && Damage_GetDoorStatus(Automobile_GetDamage(myVeh), DOOR_FRONT_LEFT) == DOOR_STATUS_SWINGING) {
				CAnimBlendAssociation *rollDoorAssoc = RpAnimBlendClumpGetAssociation(GetClump(ped), ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS);

				if (VEH(myVeh)->m_nGettingOutFlags & CAR_DOOR_FLAG_LF || rollDoorAssoc || (rollDoorAssoc = RpAnimBlendClumpGetAssociation(GetClump(ped), ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LO_LHS))) {
					if (rollDoorAssoc)
						Vehicle_ProcessOpenDoor(myVeh, CAR_DOOR_LF, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS, rollDoorAssoc->currentTime);

				} else {
					// These comparisons are wrong, they return uint16
					if (padUsed && (Pad_GetAccelerate(padUsed) != 0.0f || Pad_GetSteeringLeftRight(padUsed) != 0.0f || Pad_GetBrake(padUsed) != 0.0f)) {
						if (rollDoorAssoc)
							Vehicle_ProcessOpenDoor(myVeh, CAR_DOOR_LF, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS, rollDoorAssoc->currentTime);

					} else {
						VEH(myVeh)->m_nGettingOutFlags |= CAR_DOOR_FLAG_LF;
						if (VEH(myVeh)->bLowVehicle)
							rollDoorAssoc = AnimManager_AddAnimation(GetClump(ped), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LO_LHS);
						else
							rollDoorAssoc = AnimManager_AddAnimation(GetClump(ped), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS);

						AnimAssociation_SetFinishCallback(rollDoorAssoc, Ped_GetPedAnimDoorCloseRollingCB(), ped);
					}
				}
			}
		}
		return;
	}
	if (p->m_objective == OBJECTIVE_NONE)
		p->m_nMoveState = PEDMOVE_STILL;
	if (p->bIsLanding)
		PlayerPed_RunningLand(ped, padUsed);

	if (padUsed && Pad_WeaponJustDown(padUsed) && !Camera_Using1stPersonWeaponMode()) {
		// ...Really?
		int32 playerWeapon = GetWeapon((CPed*)FindPlayerPed())->m_eWeaponType;
		if (playerWeapon == WEAPONTYPE_SNIPERRIFLE || playerWeapon == WEAPONTYPE_LASERSCOPE) {
			DMAudio_PlayFrontEndSound(SOUND_WEAPON_SNIPER_SHOT_NO_ZOOM, 0);
		} else if (playerWeapon == WEAPONTYPE_ROCKETLAUNCHER) {
			DMAudio_PlayFrontEndSound(SOUND_WEAPON_ROCKET_SHOT_NO_ZOOM, 0);
		}
	}

	switch (p->m_nPedState) {
		case PED_NONE:
		case PED_IDLE:
		case PED_FLEE_POS:
		case PED_FLEE_ENTITY:
		case PED_ATTACK:
		case PED_FIGHT:
		case PED_AIM_GUN:
		case PED_ANSWER_MOBILE:
			if (!RpAnimBlendClumpGetFirstAssociationWithMask(GetClump(ped), ASSOC_BLOCK) && !p->m_attachedTo) {
				if (Camera_Using1stPersonWeaponMode()) {
					if (padUsed)
						PlayerPed_PlayerControlSniper(ped, padUsed);

				} else if (Camera_Cam0Using3rdPersonMouseCam()
#ifdef FREE_CAM
					&& !Camera_GetFreeCam()
#endif
					) {
					if (padUsed)
						PlayerPed_PlayerControl1stPersonRunAround(ped, padUsed);

				} else if (p->m_nPedState == PED_FIGHT) {
					if (padUsed)
						PlayerPed_PlayerControlFighter(ped, padUsed);

				} else if (padUsed) {
					PlayerPed_PlayerControlZelda(ped, padUsed);
				}
			}
			if (Ped_IsPedInControl((CEntity*)ped) && p->m_nPedState != PED_ANSWER_MOBILE && padUsed)
				PlayerPed_ProcessPlayerWeapon(ped, padUsed);
			break;
		case PED_SEEK_ENTITY:
			*(CVector*)&p->m_vecSeekPos = POS(p->m_pSeekTarget);

			// fall through
		case PED_SEEK_POS:
			switch (p->m_nMoveState) {
				case PEDMOVE_WALK:
					pl->m_fMoveSpeed = 1.0f;
					break;
				case PEDMOVE_RUN:
					pl->m_fMoveSpeed = 1.8f;
					break;
				case PEDMOVE_SPRINT:
					pl->m_fMoveSpeed = 2.5f;
					break;
				default:
					pl->m_fMoveSpeed = 0.0f;
					break;
			}
			PlayerPed_SetRealMoveAnim(ped);
			if (Ped_Seek(ped)) {
				Ped_RestorePreviousState(ped);
				Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
			}
			break;
		case PED_SNIPER_MODE:
			if (GetWeapon(ped)->m_eWeaponType == WEAPONTYPE_SNIPERRIFLE || GetWeapon(ped)->m_eWeaponType == WEAPONTYPE_LASERSCOPE) {
				if (padUsed)
					PlayerPed_PlayerControlSniper(ped, padUsed);

			} else if (padUsed) {
				PlayerPed_PlayerControlM16(ped, padUsed);
			}
			break;
		case PED_SEEK_CAR:
		case PED_SEEK_IN_BOAT:
			if (p->bVehEnterDoorIsBlocked || p->bKindaStayInSamePlace) {
				pl->m_fMoveSpeed = 0.0f;
			} else {
				pl->m_fMoveSpeed = PlayerPedLogic_SeekMoveSpeed(Magnitude2D(p->m_vecSeekPos.x - MAT(ped)->px, p->m_vecSeekPos.y - MAT(ped)->py));
			}
			if (padUsed && !Pad_ArePlayerControlsDisabled(padUsed)) {
				if (Pad_GetTarget(padUsed) || Pad_GetLeftStickXJustDown(padUsed) || Pad_GetLeftStickYJustDown(padUsed) ||
					Pad_GetDPadUpJustDown(padUsed) || Pad_GetDPadDownJustDown(padUsed) || Pad_GetDPadLeftJustDown(padUsed) ||
					Pad_GetDPadRightJustDown(padUsed)) {

					Ped_RestorePreviousState(ped);
					if (p->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER || p->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
						Ped_RestorePreviousObjective(ped);
					}
				}
			}
			if (padUsed && Pad_GetSprint(padUsed))
				p->m_nMoveState = PEDMOVE_SPRINT;
			PlayerPed_SetRealMoveAnim(ped);
			break;
		case PED_JUMP:
			if (padUsed)
				PlayerPed_PlayerControlZelda(ped, padUsed);
			if (p->bIsLanding)
				break;

			// This has been added later it seems
			return;
		case PED_FALL:
		case PED_GETUP:
		case PED_ENTER_TRAIN:
		case PED_EXIT_TRAIN:
		case PED_CARJACK:
		case PED_DRAG_FROM_CAR:
		case PED_ENTER_CAR:
		case PED_STEAL_CAR:
		case PED_EXIT_CAR:
			PlayerPed_ClearWeaponTargetImpl(ped);
			break;
		case PED_ARRESTED:
			if (p->m_nLastPedState == PED_DRAG_FROM_CAR && p->m_pVehicleAnim)
				Ped_BeingDraggedFromCar(ped);
			break;
		default:
			break;
	}
	if (padUsed && PedLogic_IsPedShootable(p) && p->m_nPedState != PED_ANSWER_MOBILE && p->m_nLastPedState != PED_ANSWER_MOBILE) {
		PlayerPed_ProcessWeaponSwitch(ped, padUsed);
		Weapon_Update(GetWeapon(ped), PHYS(ped)->m_audioEntityId, ped);
	}
	PlayerPed_ProcessAnimGroups(ped);
	if (padUsed) {
		if (Camera_GetActiveCamMode() == CAMERA_MODE_FOLLOWPED
			&& Camera_GetActiveCamDirectionWasLooking() == LOOKING_BEHIND) {

			CVector *front = Camera_GetActiveCamFrontPtr();
			float camAngle, lookAngle;
			p->m_lookTimer = 0;
			camAngle = General_LimitRadianAngle(Atan2(-front->x, front->y));
			if (p->m_nPedState != PED_ATTACK && PlayerPedLogic_LookBehindAngle(camAngle, p->m_fRotationCur, p->m_fLookDirection, p->bIsDucking, &lookAngle)) {
				camAngle = lookAngle;
				Ped_SetLookFlagAngle(ped, camAngle, true, false);
				Ped_SetLookTimer(ped, Timer_GetTimeStepInMilliseconds() * 5.0f);
			} else {
				Ped_ClearLookFlag(ped);
			}
		}
	}
	if (p->m_nMoveState == PEDMOVE_SPRINT && p->bIsLooking) {
		Ped_ClearLookFlag(ped);
		Ped_SetLookTimer(ped, 250);
	}

	moveSpeed2D = Magnitude2D(PHYS(ped)->m_vecMoveSpeed.x, PHYS(ped)->m_vecMoveSpeed.y);
	if (moveSpeed2D < 0.1f) {
		if (pl->m_nSpeedTimer) {
			if ((*Timer_GetTimeInMilliseconds()) > pl->m_nSpeedTimer)
				pl->m_bSpeedTimerFlag = true;
		} else {
			pl->m_nSpeedTimer = (*Timer_GetTimeInMilliseconds()) + 500;
		}
	} else {
		pl->m_nSpeedTimer = 0;
		pl->m_bSpeedTimerFlag = false;
	}

	if (PlayerPed_bDontAllowWeaponChange && (CPed*)FindPlayerPed() == ped) {
		if (!Pad_GetTarget(Pad_GetPad(0)))
			PlayerPed_bDontAllowWeaponChange = false;
	}

	if (p->m_nPedState != PED_SNIPER_MODE && (GetWeapon(ped)->m_eWeaponState == WEAPONSTATE_FIRING || p->m_nPedState == PED_ATTACK))
		pl->m_nPadDownPressedInMilliseconds = (*Timer_GetTimeInMilliseconds());

	if (!ENT(ped)->bIsVisible)
		Entity_UpdateRpHAnim((CEntity*)ped);
}

bool
PlayerPed_DoesPlayerWantNewWeaponImpl(CPed *ped, int32 weapon, bool onlyIfSlotIsEmpty)
{
	// GetPadFromPlayer(); // unused
	uint32 slot = WeaponInfo_GetWeaponInfo(weapon)->m_nWeaponSlot;

	if (!HasWeaponSlot(ped, slot) || GetWeaponSlot(ped, slot)->m_eWeaponType == weapon)
		return true;

	if (onlyIfSlotIsEmpty)
		return false;

	// Check if he's using that slot right now.
	return (PED(ped)->m_nPedState != PED_ATTACK && PED(ped)->m_nPedState != PED_AIM_GUN) || slot != PED(ped)->m_currentWeapon;
}

typedef struct animAndGroup {
	AnimationId animId;
	AssocGroupId groupId;
} animAndGroup;

void
PlayerPed_PlayIdleAnimations(CPed *ped, CPad *padUsed)
{
	CPedData *p = PED(ped);
	CAnimBlendAssociation *assoc;
	static const animAndGroup idleAnims[] = {
		{ANIM_PLAYER_IDLE1, ASSOCGRP_PLAYER_IDLE},
		{ANIM_PLAYER_IDLE2, ASSOCGRP_PLAYER_IDLE},
		{ANIM_PLAYER_IDLE3, ASSOCGRP_PLAYER_IDLE},
		{ANIM_PLAYER_IDLE4, ASSOCGRP_PLAYER_IDLE},
		{ANIM_STD_XPRESS_SCRATCH, ASSOCGRP_STD},
	};
	static int32 lastTime = 0;
	static int32 lastAnim = -1;
	bool hasIdleAnim = false;
	CAnimBlock *idleAnimBlock;
	uint32 sinceLastInput;

	if (Camera_GetWideScreenOn() || p->bIsDucking)
		return;

	idleAnimBlock = AnimManager_GetAnimationBlockById(idleAnimBlockIndex);
	sinceLastInput = Input_TimeSinceLastInput(Pad_GetLastTimeTouched(padUsed));
	if (sinceLastInput <= 30000) {
		if (idleAnimBlock->isLoaded) {
			for (assoc = RpAnimBlendClumpGetFirstAssociation(GetClump(ped)); assoc; assoc = RpAnimBlendGetNextAssociation(assoc)) {
				if (assoc->flags & ASSOC_IDLE) {
					hasIdleAnim = true;
					assoc->blendDelta = -8.0f;
				}
			}
			if (!hasIdleAnim)
				Streaming_RemoveAnim(idleAnimBlockIndex);
		} else {
			lastTime = 0;
		}
	} else {
		Streaming_RequestAnim(idleAnimBlockIndex, STREAMFLAGS_DONT_REMOVE);
		if (idleAnimBlock->isLoaded) {
			for (assoc = RpAnimBlendClumpGetFirstAssociation(GetClump(ped)); assoc; assoc = RpAnimBlendGetNextAssociation(assoc)) {
				int firstIdle = idleAnimBlock->firstIndex;
				int index = assoc->hierarchy - AnimManager_GetAnimationById(0);
				if (index >= firstIdle && index < firstIdle + idleAnimBlock->numAnims) {
					hasIdleAnim = true;
					break;
				}
			}

			if (!hasIdleAnim && !p->bIsLooking && !p->bIsRestoringLook && sinceLastInput - lastTime > 25000) {
				int anim;
				do
					anim = General_GetRandomNumberInRangeInt(0, ARRAY_SIZE(idleAnims));
				while (lastAnim == anim);

				assoc = AnimManager_BlendAnimation(GetClump(ped), idleAnims[anim].groupId, idleAnims[anim].animId, 8.0f);
				assoc->flags |= ASSOC_IDLE;
				lastAnim = anim;
				lastTime = sinceLastInput;
			}
		}
	}
}

void
PlayerPed_SetNearbyPedsToInteractWithPlayer(CPed *ped)
{
	CPedData *p = PED(ped);
	int i;

	if (Game_noProstitutes)
		return;

	for (i = 0; i < p->m_numNearPeds; ++i) {
		CPed *nearPed = p->m_nearPeds[i];
		if (nearPed && PED(nearPed)->m_objectiveTimer < (*Timer_GetTimeInMilliseconds()) && !TheScripts_IsPlayerOnAMission()) {
			int mi = ENT(nearPed)->m_modelIndex;
			if (Population_CanSolicitPlayerOnFoot(mi)) {
				CMatrix *nm = MAT(nearPed), *mm = MAT(ped);
				float distX = nm->px - mm->px, distY = nm->py - mm->py, distZ = nm->pz - mm->pz;
				VectorMath3 dirToMe;
				dirToMe.x = mm->px - nm->px;
				dirToMe.y = mm->py - nm->py;
				dirToMe.z = mm->pz - nm->pz;
				VectorMath_Normalise(&dirToMe);
				if (dirToMe.x*nm->fx + dirToMe.y*nm->fy + dirToMe.z*nm->fz > 0.707 && mm->fx*nm->fx + mm->fy*nm->fy + mm->fz*nm->fz < -0.707 // those are double
					&& distX*distX + distY*distY + distZ*distZ < 9.0f && PED(nearPed)->m_objective == OBJECTIVE_NONE) {
					Ped_SetObjectiveEntity(nearPed, OBJECTIVE_SOLICIT_FOOT, ped);
					PED(nearPed)->m_objectiveTimer = (*Timer_GetTimeInMilliseconds()) + 10000;
					Ped_Say((CEntity*)nearPed, SOUND_PED_SOLICIT);
				}
			} else if (Population_CanSolicitPlayerInCar(mi)) {
				if (InVehicle(ped) && Vehicle_IsVehicleNormal(p->m_pMyVehicle)) {
					if (IsCar(p->m_pMyVehicle)) {
						float dx = MAT(nearPed)->px - MAT(p->m_pMyVehicle)->px;
						float dy = MAT(nearPed)->py - MAT(p->m_pMyVehicle)->py;
						float dz = MAT(nearPed)->pz - MAT(p->m_pMyVehicle)->pz;
						if (dx*dx + dy*dy + dz*dz < 25.0f && Vehicle_IsRoomForPedToLeaveCar(p->m_pMyVehicle, CAR_DOOR_LF, nil) && PED(nearPed)->m_objective == OBJECTIVE_NONE) {
							Ped_SetObjectiveEntity(nearPed, OBJECTIVE_SOLICIT_VEHICLE, p->m_pMyVehicle);
						}
					}
				}
			}
		}
	}
}

void
PlayerPed_UpdateMeleeAttackers(CPed *ped)
{
	CPlayerPedData *pl = PLAYER(ped);
	CVector attackCoord;
	int i;

	if ((((*Timer_GetFrameCounter()) + ENT(ped)->m_randomSeed + 7) & 3) == 0) {
		PlayerPed_GetMeleeAttackCoords(ped, &attackCoord, pl->m_nAttackDirToCheck, 2.0f);

		// Check if there is any vehicle/building inbetween us and m_nAttackDirToCheck. Peds will be able to attack us from those available directions.
		if (World_GetIsLineOfSightClearP(&POS(ped), &attackCoord, true, true, false, true, false, false, false)
			&& !World_TestSphereAgainstWorld(attackCoord, 0.4f, (CEntity*)pl->m_pMeleeList[pl->m_nAttackDirToCheck], true, true, false, true, false, false)) {
			if (pl->m_pMeleeList[pl->m_nAttackDirToCheck] == ped)
				pl->m_pMeleeList[pl->m_nAttackDirToCheck] = nil; // mark it as available
		} else {
			pl->m_pMeleeList[pl->m_nAttackDirToCheck] = ped; // slot not available. useful for m_bNoPosForMeleeAttack
		}
		if (++pl->m_nAttackDirToCheck >= ARRAY_SIZE(pl->m_pMeleeList))
			pl->m_nAttackDirToCheck = 0;
	}
	// 6 directions
	for (i = 0; i < ARRAY_SIZE(pl->m_pMeleeList); ++i) {
		CPed *victim = pl->m_pMeleeList[i];
		if (victim && victim != ped) {
			CPedData *v = PED(victim);
			if (v->m_nPedState != PED_DEAD && (CPed*)v->m_pedInObjective == ped) {
				if (v->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT || v->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS || v->m_objective == OBJECTIVE_KILL_CHAR_ON_BOAT) {
					float dx, dy, dz;
					PlayerPed_GetMeleeAttackCoords(ped, &attackCoord, i, 2.0f);
					dx = attackCoord.x - MAT(ped)->px;
					dy = attackCoord.y - MAT(ped)->py;
					dz = attackCoord.z - MAT(ped)->pz;
					if (dx*dx + dy*dy + dz*dz > 12.25f)
						pl->m_pMeleeList[i] = nil;
				} else {
					pl->m_pMeleeList[i] = nil;
				}
			} else {
				pl->m_pMeleeList[i] = nil;
			}
		}
	}
	pl->m_bNoPosForMeleeAttack = pl->m_pMeleeList[0] == ped && pl->m_pMeleeList[1] == ped && pl->m_pMeleeList[2] == ped
#ifdef FIX_BUGS
		&& pl->m_pMeleeList[3] == ped
#endif
		&& pl->m_pMeleeList[4] == ped && pl->m_pMeleeList[5] == ped;
}

void
PlayerPed_RemovePedFromMeleeList(CPed *ped, CPed *victim)
{
	uint16 i;
	for (i = 0; i < ARRAY_SIZE(PLAYER(ped)->m_pMeleeList); i++) {
		if (PLAYER(ped)->m_pMeleeList[i] == victim) {
			PLAYER(ped)->m_pMeleeList[i] = nil;
			PED(victim)->m_attackTimer = 0;
			return;
		}
	}
}

void
PlayerPed_GetMeleeAttackCoords(CPed *ped, CVector *coords, int8 dir, float dist)
{
	float offX, offY;
	*coords = POS(ped);
	PlayerPedLogic_MeleeAttackOffset(dir, dist, &offX, &offY);
	coords->x += offX;
	coords->y += offY;
}

int32
PlayerPed_FindMeleeAttackPoint(CPed *ped, CPed *victim, CVector *dist, uint32 *endOfAttackOut)
{
	CPlayerPedData *pl = PLAYER(ped);
	bool thereIsAnEmptySlot = false;
	int dirToAttack = -1;
	int i;

	*endOfAttackOut = 0;
	for (i = 0; i < ARRAY_SIZE(pl->m_pMeleeList); i++) {
		CPed *pedAtThisDir = pl->m_pMeleeList[i];
		if (pedAtThisDir) {
			if (pedAtThisDir == victim) {
				dirToAttack = i;
			} else {
				if (PED(pedAtThisDir)->m_attackTimer > *endOfAttackOut)
					*endOfAttackOut = PED(pedAtThisDir)->m_attackTimer;
			}
		} else {
			thereIsAnEmptySlot = true;
		}
	}

	// We don't have victim ped in our melee list
	if (dirToAttack == -1 && thereIsAnEmptySlot) {
		int wantedDir = PlayerPedLogic_MeleeWantedDir(dist->x, dist->y);

		// And we have another ped at the direction of victim ped, so store victim to next empty direction to it's real direction. (Bollocks)
		if (pl->m_pMeleeList[wantedDir]) {
			int preferredDir = wantedDir;
			bool occupied[6];
			int closestDirToPreferred;

			for (i = 0; i < 6; i++)
				occupied[i] = pl->m_pMeleeList[i] != nil;
			closestDirToPreferred = PlayerPedLogic_ClosestFreeMeleeDir(occupied, preferredDir);
			if (closestDirToPreferred > 0)
				dirToAttack = closestDirToPreferred;
		} else {

			// Luckily the direction of victim ped is already empty, good
			dirToAttack = wantedDir;
		}

		if (dirToAttack != -1) {
			pl->m_pMeleeList[dirToAttack] = victim;
			Entity_RegisterReference((CEntity*)victim, (CEntity**)&pl->m_pMeleeList[dirToAttack]);
			if (*endOfAttackOut > (*Timer_GetTimeInMilliseconds()))
				PED(victim)->m_attackTimer = *endOfAttackOut + General_GetRandomNumberInRangeInt(1000, 2000);
			else
				PED(victim)->m_attackTimer = (*Timer_GetTimeInMilliseconds()) + General_GetRandomNumberInRangeInt(500, 1000);
		}
	}
	return dirToAttack;
}

#ifdef COMPATIBLE_SAVES
void
PlayerPed_SaveImpl(CPed *ped, uint8 **buf)
{
	CPlayerPedData *pl = PLAYER(ped);
	Ped_SaveImpl(ped, buf);
	ZeroSaveBuf(buf, 16);
	WriteSaveBuf(buf, &pl->m_fMaxStamina, sizeof(pl->m_fMaxStamina));
	ZeroSaveBuf(buf, 28);
	WriteSaveBuf(buf, &pl->m_nTargettableObjects[0], sizeof(pl->m_nTargettableObjects[0]));
	WriteSaveBuf(buf, &pl->m_nTargettableObjects[1], sizeof(pl->m_nTargettableObjects[1]));
	WriteSaveBuf(buf, &pl->m_nTargettableObjects[2], sizeof(pl->m_nTargettableObjects[2]));
	WriteSaveBuf(buf, &pl->m_nTargettableObjects[3], sizeof(pl->m_nTargettableObjects[3]));
	ZeroSaveBuf(buf, 164);
}

void
PlayerPed_LoadImpl(CPed *ped, uint8 **buf)
{
	CPlayerPedData *pl = PLAYER(ped);
	Ped_LoadImpl(ped, buf);
	SkipSaveBuf(buf, 16);
	ReadSaveBuf(&pl->m_fMaxStamina, buf, sizeof(pl->m_fMaxStamina));
	SkipSaveBuf(buf, 28);
	ReadSaveBuf(&pl->m_nTargettableObjects[0], buf, sizeof(pl->m_nTargettableObjects[0]));
	ReadSaveBuf(&pl->m_nTargettableObjects[1], buf, sizeof(pl->m_nTargettableObjects[1]));
	ReadSaveBuf(&pl->m_nTargettableObjects[2], buf, sizeof(pl->m_nTargettableObjects[2]));
	ReadSaveBuf(&pl->m_nTargettableObjects[3], buf, sizeof(pl->m_nTargettableObjects[3]));
	SkipSaveBuf(buf, 164);
}
#endif

// The C entry points that take the player ped itself
CPed *
PlayerPed_AsPed(CPlayerPed *player)
{
	return (CPed*)player;
}

CWanted *
PlayerPed_GetWanted(CPlayerPed *player)
{
	return PLAYER(player)->m_pWanted;
}

void
PlayerPed_SetWantedLevelNoDrop(CPlayerPed *player, int32 level)
{
	Wanted_SetWantedLevelNoDrop(PLAYER(player)->m_pWanted, level);
}

void
PlayerPed_SetWantedLevel(CPlayerPed *player, int32 level)
{
	Wanted_SetWantedLevel(PLAYER(player)->m_pWanted, level);
}

bool
PlayerPed_DoesPlayerWantNewWeapon(CPlayerPed *player, int32 weaponType, bool inCar)
{
	return PlayerPed_DoesPlayerWantNewWeaponImpl((CPed*)player, weaponType, inCar);
}

void
PlayerPed_DoStuffToGoOnFire(CPlayerPed *player)
{
	PlayerPed_DoStuffToGoOnFireImpl((CPed*)player);
}

void
PlayerPed_MakeChangesForNewWeaponSlot(CPlayerPed *player, int32 slot)
{
	PlayerPed_MakeChangesForNewWeaponSlotImpl((CPed*)player, slot);
}

void
PlayerPed_ClearWeaponTarget(CPlayerPed *player)
{
	PlayerPed_ClearWeaponTargetImpl((CPed*)player);
}

void
PlayerPed_Undress(CPlayerPed *player, const char *name)
{
	Ped_Undress((CPed*)player, name);
}

void
PlayerPed_Dress(CPlayerPed *player)
{
	Ped_Dress((CPed*)player);
}

void
PlayerPed_MakeObjectTargettable(CPlayerPed *player, int32 handle)
{
	PlayerPed_MakeObjectTargettableImpl((CPed*)player, handle);
}

void
PlayerPed_ClearAdrenaline(CPlayerPed *player)
{
	PlayerPed_ClearAdrenalineImpl((CPed*)player);
}

CPlayerInfo *
PlayerPed_GetPlayerInfoForThisPlayerPed(CPlayerPed *player)
{
	return PlayerPed_GetPlayerInfo((CPed*)player);
}

void
PlayerPed_SetInitialState(CPlayerPed *player)
{
	PlayerPed_SetInitialStateImpl((CPed*)player);
}

int8 *
PlayerPed_GetSelectedWepSlotPtr(CPlayerPed *player)
{
	return &PLAYER(player)->m_nSelectedWepSlot;
}

//+ rouz edit (Claude)
float
PlayerPed_GetMoveSpeed(CPlayerPed *player)
{
	return PLAYER(player)->m_fMoveSpeed;
}
//- rouz edit (Claude)

void
PlayerPed_ReApplyMoveAnims(CEntity *player)
{
	PlayerPed_ReApplyMoveAnimsImpl((CPed*)player);
}
//- rouz edit (Claude)
