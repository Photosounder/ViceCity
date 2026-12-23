//+ rouz edit (Claude)
// The player's state, its stunts and the player lookups, in C
#include "common.h"

#include "Automobile.h"
#include "AutomobileLayout.h"
#include "Bike.h"
#include "BikeLayout.h"
#include "Bridge.h"
#include "Camera.h"
#include "CarCtrl.h"
#include "Cranes.h"
#include "Darkel.h"
#include "Explosion.h"
#include "Explosion_access.h"
#include "Fire.h"
#include "General.h"
#include "Messages.h"
#include "Pad.h"
#include "PathFind.h"
#include "PlayerInfo.h"
#include "PlayerInfoLogic.h"
#include "PlayerPed.h"
#include "PlayerSkin.h"
#include "ProjectileInfo.h"
#include "Remote.h"
#include "Renderer.h"
#include "Replay.h"
#include "ReplayState.h"
#include "Script.h"
#include "Stats.h"
#include "Streaming.h"
#include "Text.h"
#include "Wanted.h"
#include "WorldLogic.h"
#include "World.h"
#include "ZoneCull.h"
#include "main.h"
#include "GameLogic.h"
#include "Game.h"
#include "Ped.h"
#include "Vehicle.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "EntityLogic.h"
#include "Physical.h"
#include "DamageManager.h"
#include "ModelIndices.h"
#include "Timer.h"
#include <string.h>

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define PLAYER(e) ((CPlayerPedData*)((CPedStruct*)ENTCHK(e, ENTCHK_PLAYER) + 1)) // rouz edit (Claude)
#define AUTO(e) (&((CAutomobileStruct*)ENTCHK(e, ENTCHK_AUTO))->automobile) // rouz edit (Claude)
#define BIKE(e) (&((CBikeStruct*)ENTCHK(e, ENTCHK_BIKE))->bike) // rouz edit (Claude)

// The position of an entity, as GetPosition
#define POS(e) ((const CVector*)&MAT(e)->px)

// Whether a ped sits or stands in a vehicle, as CPed::InVehicle
static bool
PedInVehicle(void *ped)
{
	return PED(ped)->bInVehicle && PED(ped)->m_pMyVehicle;
}

void
PlayerInfo_Construct(CPlayerInfo *self)
{
	// Initialize the embedded C collision owner at its original native member-construction boundary
	ColModel_Init(&self->m_ColModel);
}

void
PlayerInfo_Destruct(CPlayerInfo *self)
{
	// Release the embedded C collision owner at its original native member-destruction boundary
	ColModel_Destroy(&self->m_ColModel);
}

void
PlayerInfo_Assign(CPlayerInfo *self, const CPlayerInfo *other)
{
	// Copy native parent fields in their original declaration order around the complete C model assignment
	self->m_pPed=other->m_pPed;
	self->m_pRemoteVehicle=other->m_pRemoteVehicle;
	ColModel_Assign(&self->m_ColModel,&other->m_ColModel);
	self->m_pVehicleEx=other->m_pVehicleEx;
	for(unsigned i=0;i<70;++i) self->m_aPlayerName[i]=other->m_aPlayerName[i];
	self->m_nMoney=other->m_nMoney;
	self->m_nVisibleMoney=other->m_nVisibleMoney;
	self->m_nCollectedPackages=other->m_nCollectedPackages;
	self->m_nTotalPackages=other->m_nTotalPackages;
	self->m_nLastBumpPlayerCarTimer=other->m_nLastBumpPlayerCarTimer;
	self->m_nUnusedTaxiTimer=other->m_nUnusedTaxiTimer;
	self->m_bUnusedTaxiThing=other->m_bUnusedTaxiThing;
	self->m_nNextSexFrequencyUpdateTime=other->m_nNextSexFrequencyUpdateTime;
	self->m_nNextSexMoneyUpdateTime=other->m_nNextSexMoneyUpdateTime;
	self->m_nSexFrequency=other->m_nSexFrequency;
	self->m_pHooker=other->m_pHooker;
	self->m_WBState=other->m_WBState;
	self->m_nWBTime=other->m_nWBTime;
	self->m_bInRemoteMode=other->m_bInRemoteMode;
	self->field_D5=other->field_D5;
	self->field_D6=other->field_D6;
	self->m_nTimeLostRemoteCar=other->m_nTimeLostRemoteCar;
	self->m_nTimeLastHealthLoss=other->m_nTimeLastHealthLoss;
	self->m_nTimeLastArmourLoss=other->m_nTimeLastArmourLoss;
	self->m_nTimeTankShotGun=other->m_nTimeTankShotGun;
	self->m_nUpsideDownCounter=other->m_nUpsideDownCounter;
	self->field_EC=other->field_EC;
	self->m_nTimeCarSpentOnTwoWheels=other->m_nTimeCarSpentOnTwoWheels;
	self->m_nDistanceCarTravelledOnTwoWheels=other->m_nDistanceCarTravelledOnTwoWheels;
	self->m_nTimeNotFullyOnGround=other->m_nTimeNotFullyOnGround;
	self->m_nTimeSpentOnWheelie=other->m_nTimeSpentOnWheelie;
	self->m_nDistanceTravelledOnWheelie=other->m_nDistanceTravelledOnWheelie;
	self->m_nTimeSpentOnStoppie=other->m_nTimeSpentOnStoppie;
	self->m_nDistanceTravelledOnStoppie=other->m_nDistanceTravelledOnStoppie;
	self->m_nCancelWheelStuntTimer=other->m_nCancelWheelStuntTimer;
	self->m_nLastTimeCarSpentOnTwoWheels=other->m_nLastTimeCarSpentOnTwoWheels;
	self->m_nLastDistanceCarTravelledOnTwoWheels=other->m_nLastDistanceCarTravelledOnTwoWheels;
	self->m_nLastTimeSpentOnWheelie=other->m_nLastTimeSpentOnWheelie;
	self->m_nLastDistanceTravelledOnWheelie=other->m_nLastDistanceTravelledOnWheelie;
	self->m_nLastTimeSpentOnStoppie=other->m_nLastTimeSpentOnStoppie;
	self->m_nLastDistanceTravelledOnStoppie=other->m_nLastDistanceTravelledOnStoppie;
	self->m_nTrafficMultiplier=other->m_nTrafficMultiplier;
	self->field_12A=other->field_12A;
	self->m_fRoadDensity=other->m_fRoadDensity;
	self->m_nPreviousTimeRewardedForExplosion=other->m_nPreviousTimeRewardedForExplosion;
	self->m_nExplosionsSinceLastReward=other->m_nExplosionsSinceLastReward;
	self->m_nHavocLevel=other->m_nHavocLevel;
	self->m_fMediaAttention=other->m_fMediaAttention;
	self->m_bInfiniteSprint=other->m_bInfiniteSprint;
	self->m_bFastReload=other->m_bFastReload;
	self->m_bFireproof=other->m_bFireproof;
	self->m_nMaxHealth=other->m_nMaxHealth;
	self->m_nMaxArmour=other->m_nMaxArmour;
	self->m_bGetOutOfJailFree=other->m_bGetOutOfJailFree;
	self->m_bGetOutOfHospitalFree=other->m_bGetOutOfHospitalFree;
	self->m_bDriveByAllowed=other->m_bDriveByAllowed;
	self->m_nBustedAudioStatus=other->m_nBustedAudioStatus;
	self->m_nCurrentBustedAudio=other->m_nCurrentBustedAudio;
#ifdef GTA_PC
	for(unsigned i=0;i<32;++i) self->m_aSkinName[i]=other->m_aSkinName[i];
	self->m_pSkinTexture=other->m_pSkinTexture;
#endif
}

CVector lastPlayerPos;

void
PlayerInfo_Clear(CPlayerInfo *self)
{
	self->m_pPed = nil;
	self->m_pRemoteVehicle = nil;
	if (self->m_pVehicleEx) {
		VEH(self->m_pVehicleEx)->bUsingSpecialColModel = false;
		self->m_pVehicleEx = nil;
	}
	self->m_nVisibleMoney = 0;
	self->m_nMoney = self->m_nVisibleMoney;
	self->m_WBState = WBSTATE_PLAYING;
	self->m_nWBTime = 0;
	self->m_nTrafficMultiplier = 0;
	self->m_fRoadDensity = 1.0f;
	self->m_bInRemoteMode = false;
	self->field_D5 = false;
	self->field_D6 = false;
	self->m_bUnusedTaxiThing = false;
	self->m_nUnusedTaxiTimer = 0;
	self->m_nCollectedPackages = 0;
	self->m_nTotalPackages = 3;
	self->m_nTimeLastHealthLoss = 0;
	self->m_nTimeLastArmourLoss = 0;
	self->m_nNextSexFrequencyUpdateTime = 0;
	self->m_nNextSexMoneyUpdateTime = 0;
	self->m_nSexFrequency = 0;
	self->m_pHooker = nil;
	self->m_nTimeTankShotGun = 0;
	self->field_EC = 0;
	self->m_nUpsideDownCounter = 0;
	self->m_nTimeCarSpentOnTwoWheels = 0;
	self->m_nDistanceCarTravelledOnTwoWheels = 0;
	self->m_nTimeNotFullyOnGround = 0;
	self->m_nTimeSpentOnWheelie = 0;
	self->m_nDistanceTravelledOnWheelie = 0.0f;
	self->m_nTimeSpentOnStoppie = 0;
	self->m_nDistanceTravelledOnStoppie = 0.0f;
	self->m_nCancelWheelStuntTimer = 0;
	self->m_nLastTimeCarSpentOnTwoWheels = 0;
	self->m_nLastDistanceCarTravelledOnTwoWheels = 0;
	self->m_nLastTimeSpentOnWheelie = 0;
	self->m_nLastDistanceTravelledOnWheelie = 0;
	self->m_nLastTimeSpentOnStoppie = 0;
	self->m_nLastDistanceTravelledOnStoppie = 0;
	self->m_bInfiniteSprint = false;
	self->m_bFastReload = false;
	self->m_bFireproof = false;
	self->m_nMaxHealth = self->m_nMaxArmour = 100;
	self->m_bGetOutOfJailFree = false;
	self->m_bGetOutOfHospitalFree = false;
	self->m_bDriveByAllowed = true;
	self->m_nPreviousTimeRewardedForExplosion = 0;
	self->m_nExplosionsSinceLastReward = 0;
	self->m_nHavocLevel = 0;
	self->m_fMediaAttention = 0.0f;
	self->m_nCurrentBustedAudio = 1;
	self->m_nBustedAudioStatus = BUSTEDAUDIO_NONE;
}

// Ends a two wheels stunt, recording it when it lasted long enough
static void
EndTwoWheels(CPlayerInfo *self)
{
	if (self->m_nTimeCarSpentOnTwoWheels >= 2000) {
		self->m_nLastTimeCarSpentOnTwoWheels = self->m_nTimeCarSpentOnTwoWheels;
		self->m_nLastDistanceCarTravelledOnTwoWheels = self->m_nDistanceCarTravelledOnTwoWheels;
		if (Stats_Longest2Wheel < self->m_nTimeCarSpentOnTwoWheels / 1000)
			Stats_Longest2Wheel = self->m_nTimeCarSpentOnTwoWheels / 1000;
		if (Stats_Longest2WheelDist < self->m_nDistanceCarTravelledOnTwoWheels)
			Stats_Longest2WheelDist = self->m_nDistanceCarTravelledOnTwoWheels;
	}
	self->m_nTimeCarSpentOnTwoWheels = 0;
	self->m_nDistanceCarTravelledOnTwoWheels = 0;
	self->m_nCancelWheelStuntTimer = 0;
}

// Ends a wheelie, recording it when it lasted long enough
static void
EndWheelie(CPlayerInfo *self)
{
	if (self->m_nTimeSpentOnWheelie >= 5000) {
		self->m_nLastTimeSpentOnWheelie = self->m_nTimeSpentOnWheelie;
		self->m_nLastDistanceTravelledOnWheelie = self->m_nDistanceTravelledOnWheelie;
		if (Stats_LongestWheelie < self->m_nTimeSpentOnWheelie / 1000)
			Stats_LongestWheelie = self->m_nTimeSpentOnWheelie / 1000;
		if (Stats_LongestWheelieDist < self->m_nDistanceTravelledOnWheelie)
			Stats_LongestWheelieDist = self->m_nDistanceTravelledOnWheelie;
	}
	self->m_nTimeSpentOnWheelie = 0;
	self->m_nDistanceTravelledOnWheelie = 0;
	self->m_nCancelWheelStuntTimer = 0;
}

// Ends a stoppie, recording it when it lasted long enough
static void
EndStoppie(CPlayerInfo *self)
{
	if (self->m_nTimeSpentOnStoppie >= 2000) {
		self->m_nLastTimeSpentOnStoppie = self->m_nTimeSpentOnStoppie;
		self->m_nLastDistanceTravelledOnStoppie = self->m_nDistanceTravelledOnStoppie;
		if (Stats_LongestStoppie < self->m_nTimeSpentOnStoppie / 1000)
			Stats_LongestStoppie = self->m_nTimeSpentOnStoppie / 1000;
		if (Stats_LongestStoppieDist < self->m_nDistanceTravelledOnStoppie)
			Stats_LongestStoppieDist = self->m_nDistanceTravelledOnStoppie;
	}
	self->m_nTimeSpentOnStoppie = 0;
	self->m_nDistanceTravelledOnStoppie = 0;
	self->m_nCancelWheelStuntTimer = 0;
}

static float
MoveSpeedMag(void *e)
{
	PhysicalVec *v = &PHYS(e)->m_vecMoveSpeed;
	return Sqrt(v->x*v->x + v->y*v->y + v->z*v->z);
}

void
PlayerInfo_Process(CPlayerInfo *self)
{
#ifdef FIX_BUGS
	if (Replay_IsPlayingBack()) // rouz edit (ChatGPT)
		return;
#endif
	CPed *ped = (CPed*)self->m_pPed;
	CPedData *pd = PED(ped);

	// Unused taxi feature. Gives you a dollar for every second with a passenger. Can be toggled via 0x29A opcode.
	bool startTaxiTimer = true;
	if (self->m_bUnusedTaxiThing && pd->bInVehicle) {
		CVehicle *veh = pd->m_pMyVehicle;
		int32 mi = ENT(veh)->m_modelIndex;
		if ((mi == MI_TAXI || mi == MI_CABBIE || mi == MI_ZEBRA || mi == MI_KAUFMAN)
			&& VEH(veh)->pDriver == ped && VEH(veh)->m_nNumPassengers != 0) {
			for (uint32 timePassed = (*Timer_GetTimeInMilliseconds()) - self->m_nUnusedTaxiTimer; timePassed >= 1000; self->m_nUnusedTaxiTimer += 1000) {
				timePassed -= 1000;
				++self->m_nMoney;
			}
			startTaxiTimer = false;
		}
	}
	if (startTaxiTimer)
		self->m_nUnusedTaxiTimer = (*Timer_GetTimeInMilliseconds());

	if (!PedInVehicle(ped)) {
		self->m_nTimeCarSpentOnTwoWheels = 0;
		self->m_nTimeNotFullyOnGround = 0;
		self->m_nTimeSpentOnWheelie = 0;
		self->m_nTimeSpentOnStoppie = 0;
		self->m_nCancelWheelStuntTimer = 0;
	} else if (VEH(pd->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_CAR) {
		CVehicle *car = pd->m_pMyVehicle;
		CAutomobileData *ad = AUTO(car);
		CPhysicalData *cp = PHYS(car);

		if (ad->m_nWheelsOnGround < 3)
			self->m_nTimeNotFullyOnGround += Timer_GetTimeStepInMilliseconds();
		else
			self->m_nTimeNotFullyOnGround = 0;

		if (ad->m_aSuspensionSpringRatioPrev[2] == 1.f && ad->m_aSuspensionSpringRatioPrev[3] == 1.f) {
			if (ad->m_aSuspensionSpringRatioPrev[0] < 1.0f && ad->m_aSuspensionSpringRatioPrev[1] < 1.0f && cp->m_fDamageImpulse == 0.0f) {
				self->m_nTimeCarSpentOnTwoWheels += Timer_GetTimeStepInMilliseconds();
				self->m_nDistanceCarTravelledOnTwoWheels += cp->m_fDistanceTravelled;
				// Delegate the countdown of the timer to the C implementation
				self->m_nCancelWheelStuntTimer = PlayerInfo_CancelStuntTimer(self->m_nCancelWheelStuntTimer, Timer_GetTimeStepInMilliseconds(), 0.5f);

			} else {
				if (self->m_nTimeCarSpentOnTwoWheels != 0 && self->m_nCancelWheelStuntTimer < 500) {
					self->m_nCancelWheelStuntTimer += Timer_GetTimeStepInMilliseconds();
				} else {
					EndTwoWheels(self);
				}
			}
		} else if (ad->m_aSuspensionSpringRatioPrev[0] == 1.0f && ad->m_aSuspensionSpringRatioPrev[1] == 1.0f) {
#ifdef FIX_BUGS
			if (ad->m_aSuspensionSpringRatioPrev[2] < 1.f
#else
			if (ad->m_aSuspensionSpringRatioPrev[1] < 1.f
#endif
				&& ad->m_aSuspensionSpringRatioPrev[3] < 1.f && 0.0f == cp->m_fDamageImpulse) {
				self->m_nTimeCarSpentOnTwoWheels += Timer_GetTimeStepInMilliseconds();
				self->m_nDistanceCarTravelledOnTwoWheels += cp->m_fDistanceTravelled;
				// Delegate the countdown of the timer to the C implementation
				self->m_nCancelWheelStuntTimer = PlayerInfo_CancelStuntTimer(self->m_nCancelWheelStuntTimer, Timer_GetTimeStepInMilliseconds(), 0.2f);

			} else if (self->m_nTimeCarSpentOnTwoWheels != 0 && self->m_nCancelWheelStuntTimer < 500) {
				self->m_nCancelWheelStuntTimer += Timer_GetTimeStepInMilliseconds();

			} else {
				EndTwoWheels(self);
			}
		} else if (self->m_nTimeCarSpentOnTwoWheels != 0) {
			EndTwoWheels(self);
		}
		self->m_nTimeSpentOnWheelie = 0;
		self->m_nTimeSpentOnStoppie = 0;
	} else if (VEH(pd->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BIKE) {
		CVehicle *bike = pd->m_pMyVehicle;
		CBikeData *bd = BIKE(bike);
		CPhysicalData *bp = PHYS(bike);
		if (bd->m_aSuspensionSpringRatioPrev[0] == 1.0f && bd->m_aSuspensionSpringRatioPrev[1] == 1.0f) {
			if (bd->m_aSuspensionSpringRatioPrev[2] < 1.0f
				|| (bd->m_aSuspensionSpringRatioPrev[3] < 1.0f && 0.0f == bp->m_fDamageImpulse)) {
				self->m_nTimeSpentOnWheelie += Timer_GetTimeStepInMilliseconds();
				self->m_nDistanceTravelledOnWheelie += bp->m_fDistanceTravelled;
				// Delegate the countdown of the timer to the C implementation
				self->m_nCancelWheelStuntTimer = PlayerInfo_CancelStuntTimer(self->m_nCancelWheelStuntTimer, Timer_GetTimeStepInMilliseconds(), 0.2f);

			} else {
				if (self->m_nTimeSpentOnWheelie != 0 && self->m_nCancelWheelStuntTimer < 500) {
					self->m_nCancelWheelStuntTimer += Timer_GetTimeStepInMilliseconds();
				} else {
					EndWheelie(self);
				}
			}
		} else if (self->m_nTimeSpentOnWheelie != 0) {
			EndWheelie(self);

		} else if (bd->m_aSuspensionSpringRatioPrev[2] == 1.0f && bd->m_aSuspensionSpringRatioPrev[3] == 1.0f
			&& 0.0f == bp->m_fDamageImpulse) {
			self->m_nTimeSpentOnStoppie += Timer_GetTimeStepInMilliseconds();
			self->m_nDistanceTravelledOnStoppie += bp->m_fDistanceTravelled;
			// Delegate the countdown of the timer to the C implementation
			self->m_nCancelWheelStuntTimer = PlayerInfo_CancelStuntTimer(self->m_nCancelWheelStuntTimer, Timer_GetTimeStepInMilliseconds(), 0.2f);

		} else {
			if (self->m_nTimeSpentOnStoppie != 0 && self->m_nCancelWheelStuntTimer < 500) {
				self->m_nCancelWheelStuntTimer += Timer_GetTimeStepInMilliseconds();
			} else {
				EndStoppie(self);
			}
		}
		self->m_nTimeCarSpentOnTwoWheels = 0;
		self->m_nTimeNotFullyOnGround = 0;
	} else {
		self->m_nTimeCarSpentOnTwoWheels = 0;
		self->m_nTimeNotFullyOnGround = 0;
		self->m_nTimeSpentOnWheelie = 0;
		self->m_nTimeSpentOnStoppie = 0;
		self->m_nCancelWheelStuntTimer = 0;
	}

	// The effect that makes money counter does while earning/losing money
	if (self->m_nVisibleMoney != self->m_nMoney) {
		int diff = self->m_nMoney - self->m_nVisibleMoney;
		int diffAbs = Abs(diff);
		int changeBy;

		if (diffAbs > 100000)
			changeBy = 12345;
		else if (diffAbs > 10000)
			changeBy = 1234;
		else if (diffAbs > 1000)
			changeBy = 123;
		else if (diffAbs > 50)
			changeBy = 42;
		else
			changeBy = 1;

		if (diff < 0)
			self->m_nVisibleMoney -= changeBy;
		else
			self->m_nVisibleMoney += changeBy;
	}

	if (!((*Timer_GetFrameCounter()) & 15)) {
		const CVector *playerPos = pd->bInVehicle ? POS(pd->m_pMyVehicle) : POS(ped);
		self->m_fRoadDensity = PathFind_CalcRoadDensity(playerPos->x, playerPos->y);
	}

	// Delegate the limit to the C implementation
	self->m_fRoadDensity = General_ClampFloat(self->m_fRoadDensity, 0.5f, 1.45f);

	// Because vehicle enter/exit use same key binding.
	bool enterOrExitVeh;
	if (pd->bVehExitWillBeInstant && pd->bInVehicle)
		enterOrExitVeh = Pad_ExitVehicleJustDown(Pad_GetPad(0));
	else
		enterOrExitVeh = Pad_GetExitVehicle(Pad_GetPad(0));

	if (enterOrExitVeh && pd->m_nPedState != PED_ANSWER_MOBILE && pd->m_nPedState != PED_SNIPER_MODE && pd->m_nPedState != PED_ROCKET_MODE) {
		if (pd->bInVehicle) {
			if (!self->m_pRemoteVehicle) {
				CEntity *surfaceBelowVeh = VEH(pd->m_pMyVehicle)->m_pCurGroundEntity;
				if (!surfaceBelowVeh || !Bridge_ThisIsABridgeObjectMovingUp(ENT(surfaceBelowVeh)->m_modelIndex)) {
					CVehicle *veh = pd->m_pMyVehicle;
					CVehicleData *vd = VEH(veh);
					if (vd->m_vehType != VEHICLE_TYPE_BOAT || vd->m_nDoorLock == CARLOCK_LOCKED_PLAYER_INSIDE) {
						if (ENT(veh)->m_status != STATUS_WRECKED && ENT(veh)->m_status != STATUS_TRAIN_MOVING && vd->m_nDoorLock != CARLOCK_LOCKED_PLAYER_INSIDE) {
							bool canJumpOff = false;
							if (vd->m_vehType == VEHICLE_TYPE_BIKE) {
								canJumpOff = Vehicle_CanPedJumpOffBike(veh);
							} else if (vd->pDriver == ped) {
								canJumpOff = Vehicle_CanPedJumpOutCar(veh);
							}

							if (canJumpOff || MoveSpeedMag(veh) < 0.1f) {
								if (!PHYS(veh)->bIsInWater)
									Ped_SetObjectiveEntity(ped, OBJECTIVE_LEAVE_CAR, veh);

							} else if (ENT(veh)->m_status != STATUS_PLAYER && veh != (CVehicle*)GameLogic_pShortCutTaxi) {
								vd->AutoPilot.m_nTempAction = TEMPACT_WAIT;
								vd->AutoPilot.m_nTimeTempAction = (*Timer_GetTimeInMilliseconds()) + 1000;
							}
						}
					} else {
						Ped_SetExitBoat(ped, veh);
						pd->bTryingToReachDryLand = true;
					}
				}
			}
		} else {
			// Enter vehicle
			if (Pad_ExitVehicleJustDown(Pad_GetPad(0))) {
				bool weAreOnBoat = false;
				float lastCloseness = 0.0f;
				CVehicle *carBelow = nil;
				CEntity *surfaceBelow = (CEntity*)pd->m_pCurrentPhysSurface;
				if (surfaceBelow && Entity_IsVehicle(ENT(surfaceBelow))) {
					carBelow = (CVehicle*)surfaceBelow;
					if (VEH(carBelow)->m_vehType == VEHICLE_TYPE_BOAT && ENT(carBelow)->m_modelIndex != MI_SKIMMER) {
						weAreOnBoat = true;
						pd->bOnBoat = true;
						if (ENT(carBelow)->m_status != STATUS_WRECKED && MAT(carBelow)->uz > 0.3f)
							Ped_SetSeekBoatPosition(ped, carBelow);
					}
				}
				// Find closest car
				if (!weAreOnBoat) {
					float minX = MAT(ped)->px - 10.0f;
					float maxX = 10.0f + MAT(ped)->px;
					float minY = MAT(ped)->py - 10.0f;
					float maxY = 10.0f + MAT(ped)->py;

					// Delegate the range of sectors to the C implementation
					int32_t minXSector, minYSector, maxXSector, maxYSector;
					World_SectorRange(minX, minY, maxX, maxY, &minXSector, &minYSector, &maxXSector, &maxYSector);

					World_AdvanceCurrentScanCode();

					for (int curY = minYSector; curY <= maxYSector; curY++) {
						for (int curX = minXSector; curX <= maxXSector; curX++) {
							CSector *sector = World_GetSector(curX, curY);
							PlayerInfo_FindClosestCarSectorList(self, &sector->m_lists[ENTITYLIST_VEHICLES], ped,
								minX, minY, maxX, maxY, &lastCloseness, &carBelow);
							PlayerInfo_FindClosestCarSectorList(self, &sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], ped,
								minX, minY, maxX, maxY, &lastCloseness, &carBelow);
						}
					}
				}
				// carBelow is now closest vehicle
				if (carBelow && !weAreOnBoat) {
					if (ENT(carBelow)->m_status == STATUS_TRAIN_NOT_MOVING) {
						Ped_SetObjectiveEntity(ped, OBJECTIVE_ENTER_CAR_AS_PASSENGER, carBelow);
					} else if (VEH(carBelow)->m_vehType == VEHICLE_TYPE_BOAT) {
						if (!VEH(carBelow)->pDriver) {
							pd->m_vehDoor = 0;
							Ped_SetEnterCar(ped, carBelow, pd->m_vehDoor);
						}
					} else {
						Ped_SetObjectiveEntity(ped, OBJECTIVE_ENTER_CAR_AS_DRIVER, carBelow);
					}
				}
			}
		}
	}

	if (self->m_bInRemoteMode) {
		uint32 timeWithoutRemoteCar = (*Timer_GetTimeInMilliseconds()) - self->m_nTimeLostRemoteCar;
		if (Timer_GetPreviousTimeInMilliseconds() - self->m_nTimeLostRemoteCar < 1000 && timeWithoutRemoteCar >= 1000 && self->m_WBState == WBSTATE_PLAYING && self->field_D6) {
			Camera_SetFadeColour(0, 0, 0);
			Camera_Fade(1.0f, FADE_OUT);
		}
		if (timeWithoutRemoteCar > 2000) {
			if (self->m_WBState == WBSTATE_PLAYING && self->field_D6) {
				Camera_RestoreWithJumpCut();
				Camera_SetFadeColour(0, 0, 0);
				Camera_Fade(1.0f, FADE_IN);
				Camera_Process();
				Timer_Stop();
				const CVector *camPos = Camera_GetPositionPtr();
				CullZonesPosition cullPos = { camPos->x, camPos->y, camPos->z };
				CullZones_ForceCullZoneCoors(cullPos);
				Renderer_RequestObjectsInFrustum();
				Streaming_LoadAllRequestedModels(false);
				Timer_Update();
			}
			self->m_bInRemoteMode = false;
			ENT(World_Players[World_PlayerInFocus].m_pRemoteVehicle)->bRemoveFromWorld = true;
			World_Players[World_PlayerInFocus].m_pRemoteVehicle = nil;
			if (FindPlayerVehicle()) {
				ENT(FindPlayerVehicle())->m_status = STATUS_PLAYER;
			}
		}
	}
	if (!((*Timer_GetFrameCounter()) & 31)) {
		CVehicle *veh = FindPlayerVehicle();
		if (veh && pd->bInVehicle && MAT(veh)->uz < 0.0f
			&& MoveSpeedMag(veh) < 0.05f && (VEH(veh)->m_vehType == VEHICLE_TYPE_CAR || VEH(veh)->m_vehType == VEHICLE_TYPE_BOAT) && !PHYS(veh)->bIsInWater) {

			if (MAT(veh)->uz < -0.5f) {
				self->m_nUpsideDownCounter += 2;
			} else {
				self->m_nUpsideDownCounter++;
			}
		} else {
			self->m_nUpsideDownCounter = 0;
		}

		if (self->m_nUpsideDownCounter > 6 && VEH(veh)->bCanBeDamaged) {
			VEH(veh)->m_fHealth = 249.0f < VEH(veh)->m_fHealth ? 249.0f : VEH(veh)->m_fHealth;
			if (VEH(veh)->m_vehType == VEHICLE_TYPE_CAR) {
				Damage_SetEngineStatus(&AUTO(veh)->Damage, 225);
				AUTO(veh)->m_pSetOnFireEntity = nil;
			}
		}
	}
	if (FindPlayerVehicle()) {
		CVehicle *veh = FindPlayerVehicle();
		CPhysicalData *vp = PHYS(veh);
		vp->m_nZoneLevel = LEVEL_IGNORE;
		for (int i = 0; i < ARRAY_SIZE(VEH(veh)->pPassengers); i++) {
			if (VEH(veh)->pPassengers[i])
				PHYS(VEH(veh)->pPassengers[i])->m_nZoneLevel = LEVEL_GENERIC;
		}
		if(ENT(veh)->m_modelIndex == MI_CADDY)
			Stats_DistanceTravelledByGolfCart += vp->m_fDistanceTravelled;
		else {
			int32 appearance = Vehicle_GetAppearanceOf(veh);
			if(appearance == VEHICLE_APPEARANCE_HELI)
				Stats_DistanceTravelledByHelicoptor += vp->m_fDistanceTravelled;
			if (appearance == VEHICLE_APPEARANCE_PLANE)
				Stats_DistanceTravelledByPlane += vp->m_fDistanceTravelled;
			if (appearance == VEHICLE_APPEARANCE_CAR)
				Stats_DistanceTravelledByCar += vp->m_fDistanceTravelled;
			if (appearance == VEHICLE_APPEARANCE_BIKE)
				Stats_DistanceTravelledByBike += vp->m_fDistanceTravelled;
			if (appearance == VEHICLE_APPEARANCE_BOAT)
				Stats_DistanceTravelledByBoat += vp->m_fDistanceTravelled;

			if (appearance == VEHICLE_APPEARANCE_PLANE) {
				if (MoveSpeedMag(veh) > 0.2f) {
					Stats_FlightTime += (*Timer_GetTimeStep()) * 16.f; // what a weird choice
				}
			}
		}
	} else {
		Stats_DistanceTravelledOnFoot += PHYS(FindPlayerPed())->m_fDistanceTravelled;
	}

	CWanted *wanted = PLAYER(ped)->m_pWanted;
	if (Wanted_GetWantedLevel(wanted) && !TheScripts_IsPlayerOnAMission()) {
		float maxDelta = 0.0f;
		static bool movedSignificantly = true;
		static bool thereIsACarPathNear = true;
		// there was one more guard without variable's itself???

		if ((*Timer_GetTimeInMilliseconds()) / 20000 != Timer_GetPreviousTimeInMilliseconds() / 20000) {
			CVector player;
			PlayerInfo_GetPlayerCoors(&player);
			float dx = lastPlayerPos.x - player.x, dy = lastPlayerPos.y - player.y, dz = lastPlayerPos.z - player.z;
			float posChange = Sqrt(dx*dx + dy*dy + dz*dz);
			movedSignificantly = posChange >= 10.0f;
			PlayerInfo_GetPlayerCoors(&lastPlayerPos);
			PlayerInfo_GetPlayerCoors(&player);
			thereIsACarPathNear = PathFind_FindNodeClosestToCoorsEx(&player, PATH_CAR, 60.0f, true, false, false, false) != 0;
		}
		switch (Wanted_GetWantedLevel(wanted)) {
			case 1:
				maxDelta = 31.f;
				break;
			case 2:
				maxDelta = 62.f;
				break;
			case 3:
				maxDelta = 125.f;
				break;
			case 4:
				maxDelta = 250.f;
				break;
			case 5:
				maxDelta = 500.f;
				break;
			case 6:
				maxDelta = 1000.f;
				break;
			default:
				break;
		}
		float increaseDelta = maxDelta - self->m_fMediaAttention;
		float increaseAttentionBy = (*Timer_GetTimeStep()) * 0.0001f * increaseDelta;
		if (increaseAttentionBy < 0.0f
			|| movedSignificantly && thereIsACarPathNear && !CullZones_NoPolice() && !CullZones_PoliceAbandonCars() && Game_currArea == AREA_MAIN_MAP) {
			self->m_fMediaAttention += increaseAttentionBy;
		}
	} else {
		self->m_fMediaAttention = 0.0f;
	}
	// Delegate the highest chase value to the C implementation
	Stats_HighestChaseValue = General_MaxFloat(self->m_fMediaAttention, Stats_HighestChaseValue);

	// Delegate the limits of the money to the C implementation
	self->m_nMoney = General_MinInt(999999999, self->m_nMoney);
	self->m_nVisibleMoney = General_MinInt(999999999, self->m_nVisibleMoney);
}

bool
PlayerInfo_IsPlayerInRemoteMode(CPlayerInfo *self)
{
	return self->m_pRemoteVehicle || self->m_bInRemoteMode;
}

void
PlayerInfo_SavePlayerInfo(CPlayerInfo *self, uint8 *buf, uint32 *size)
{
	// Interesting
	*size = sizeof(CPlayerInfo);

#define CopyToBuf(buf, data) memcpy(buf, &data, sizeof(data)); buf += sizeof(data);
	CopyToBuf(buf, World_Players[World_PlayerInFocus].m_nMoney);
	CopyToBuf(buf, World_Players[World_PlayerInFocus].m_WBState);
	CopyToBuf(buf, World_Players[World_PlayerInFocus].m_nWBTime);
	CopyToBuf(buf, World_Players[World_PlayerInFocus].m_nTrafficMultiplier);
	CopyToBuf(buf, World_Players[World_PlayerInFocus].m_fRoadDensity);
	CopyToBuf(buf, World_Players[World_PlayerInFocus].m_nVisibleMoney);
	CopyToBuf(buf, World_Players[World_PlayerInFocus].m_nCollectedPackages);
	CopyToBuf(buf, World_Players[World_PlayerInFocus].m_nTotalPackages);
	CopyToBuf(buf, World_Players[World_PlayerInFocus].m_bInfiniteSprint);
	CopyToBuf(buf, World_Players[World_PlayerInFocus].m_bFastReload);
	CopyToBuf(buf, World_Players[World_PlayerInFocus].m_bFireproof);
	CopyToBuf(buf, World_Players[World_PlayerInFocus].m_nMaxHealth);
	CopyToBuf(buf, World_Players[World_PlayerInFocus].m_nMaxArmour);
	CopyToBuf(buf, World_Players[World_PlayerInFocus].m_bGetOutOfJailFree);
	CopyToBuf(buf, World_Players[World_PlayerInFocus].m_bGetOutOfHospitalFree);
	CopyToBuf(buf, World_Players[World_PlayerInFocus].m_bDriveByAllowed);
	CopyToBuf(buf, World_Players[World_PlayerInFocus].m_aPlayerName);
	CopyToBuf(buf, World_Players[World_PlayerInFocus].m_nBustedAudioStatus);
	CopyToBuf(buf, World_Players[World_PlayerInFocus].m_nCurrentBustedAudio);
#undef CopyToBuf
}

void
PlayerInfo_LoadPlayerInfo(CPlayerInfo *self, uint8 *buf, uint32 size)
{
#define CopyFromBuf(buf, data) memcpy(&data, buf, sizeof(data)); buf += sizeof(data);
	CopyFromBuf(buf, World_Players[World_PlayerInFocus].m_nMoney);
	CopyFromBuf(buf, World_Players[World_PlayerInFocus].m_WBState);
	CopyFromBuf(buf, World_Players[World_PlayerInFocus].m_nWBTime);
	CopyFromBuf(buf, World_Players[World_PlayerInFocus].m_nTrafficMultiplier);
	CopyFromBuf(buf, World_Players[World_PlayerInFocus].m_fRoadDensity);
	CopyFromBuf(buf, World_Players[World_PlayerInFocus].m_nVisibleMoney);
	CopyFromBuf(buf, World_Players[World_PlayerInFocus].m_nCollectedPackages);
	CopyFromBuf(buf, World_Players[World_PlayerInFocus].m_nTotalPackages);
	CopyFromBuf(buf, World_Players[World_PlayerInFocus].m_bInfiniteSprint);
	CopyFromBuf(buf, World_Players[World_PlayerInFocus].m_bFastReload);
	CopyFromBuf(buf, World_Players[World_PlayerInFocus].m_bFireproof);
	CopyFromBuf(buf, World_Players[World_PlayerInFocus].m_nMaxHealth);
	CopyFromBuf(buf, World_Players[World_PlayerInFocus].m_nMaxArmour);
	CopyFromBuf(buf, World_Players[World_PlayerInFocus].m_bGetOutOfJailFree);
	CopyFromBuf(buf, World_Players[World_PlayerInFocus].m_bGetOutOfHospitalFree);
	CopyFromBuf(buf, World_Players[World_PlayerInFocus].m_bDriveByAllowed);
	CopyFromBuf(buf, World_Players[World_PlayerInFocus].m_aPlayerName);
	CopyFromBuf(buf, World_Players[World_PlayerInFocus].m_nBustedAudioStatus);
	CopyFromBuf(buf, World_Players[World_PlayerInFocus].m_nCurrentBustedAudio)
#undef CopyFromBuf
}

void
PlayerInfo_FindClosestCarSectorList(CPlayerInfo *self, void *carList, CPed* ped, float unk1, float unk2, float unk3, float unk4, float* lastCloseness, CVehicle** closestCarOutput)
{
	for (CPtrNode* node = ((CPtrList*)carList)->first; node; node = node->next) {
		CVehicle *car = (CVehicle*)node->item;
		CEntityData *ce = ENT(car);
		if(ce->m_scanCode != World_GetCurrentScanCode()) {
			if (!ce->bUsesCollision || !Entity_IsVehicle(ce))
				continue;

			ce->m_scanCode = World_GetCurrentScanCode();
			// The candidate test is done in C once the centre is known
			float carCentre[3];
			Entity_GetBoundCentre(Entity_GetPlaceable((CEntity*)car), ce, carCentre);
			if (PlayerInfoLogic_IsCarCandidate(ce->m_status, MAT(car)->uz, Entity_IsVehicle(ce) && VEH(car)->m_vehType == VEHICLE_TYPE_BIKE, VEH(car)->m_vehType == VEHICLE_TYPE_CAR, MAT(ped)->pz, carCentre[2])) {
				{
					float dx = MAT(ped)->px - carCentre[0], dy = MAT(ped)->py - carCentre[1];
					float dist = Sqrt(dx*dx + dy*dy);
					if (dist <= 10.0f && !Cranes_IsThisCarBeingCarriedByAnyCrane(car)) {
						PlayerInfo_EvaluateCarPosition(self, (CEntity*)car, ped, dist, lastCloseness, closestCarOutput);
					}
				}
			}
		}
	}
}

// lastCloseness is passed to other calls of this function
void
PlayerInfo_EvaluateCarPosition(CPlayerInfo *self, CEntity *carToTest, CPed *player, float carBoundCentrePedDist, float *lastCloseness, CVehicle **closestCarOutput)
{
	// Delegate to the C implementation
	if (PlayerInfoLogic_EvaluateCarPosition(MAT(carToTest)->px, MAT(carToTest)->py, MAT(player)->px, MAT(player)->py,
		MAT(player)->fx, MAT(player)->fy, carBoundCentrePedDist, lastCloseness))
		*closestCarOutput = (CVehicle*)carToTest;
}

const CVector *
PlayerInfo_GetPosP(CPlayerInfo *self)
{
#ifdef FIX_BUGS
	if (!self->m_pPed)
		return Camera_GetPositionPtr();
#endif
	if (PedInVehicle(self->m_pPed))
		return POS(PED(self->m_pPed)->m_pMyVehicle);
	return POS(self->m_pPed);
}

void
PlayerInfo_GetPlayerCoors(CVector *out)
{
#ifdef FIX_BUGS
	if (Replay_IsPlayingBack()) { // rouz edit (ChatGPT)
		*out = *Camera_GetPositionPtr();
		return;
	}
#endif
	CPlayerPed *ped = FindPlayerPed();

	//rouzic edit, ped can be NULL when dying
	if (ped==NULL)
	{
		// The original returned a default-constructed CVector, which leaves its components unset
		return;
	}

	if(PedInVehicle(ped))
		*out = *POS(PED(ped)->m_pMyVehicle);
	else
		*out = *POS(ped);
}

const CVector *
PlayerInfo_FindPlayerSpeedP(void)
{
#ifdef FIX_BUGS
	static CVector vecTmpVector = { 0.0f, 0.0f, 0.0f };
	if (Replay_IsPlayingBack()) // rouz edit (ChatGPT)
		return &vecTmpVector;
#endif
	CPlayerPed *ped = FindPlayerPed();
	if(PedInVehicle(ped))
		return (const CVector*)&PHYS(PED(ped)->m_pMyVehicle)->m_vecMoveSpeed;
	else
		return (const CVector*)&PHYS(ped)->m_vecMoveSpeed;
}

void
PlayerInfo_GetPlayerSpeed(CVector *out)
{
	*out = *PlayerInfo_FindPlayerSpeedP();
}

CVehicle *
FindPlayerVehicle(void)
{
	CPlayerPed *ped = FindPlayerPed();
	if(ped && PedInVehicle(ped)) return PED(ped)->m_pMyVehicle;
	return nil;
}

CEntity *
FindPlayerEntity(void)
{
	CPlayerPed *ped = FindPlayerPed();
	if(PedInVehicle(ped))
		return (CEntity*)PED(ped)->m_pMyVehicle;
	else
		return (CEntity*)ped;
}

CVehicle *
FindPlayerTrain(void)
{
	if(FindPlayerVehicle() && VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_TRAIN)
		return FindPlayerVehicle();
	else
		return nil;
}

CPlayerPed *
FindPlayerPed(void)
{
	return World_Players[World_PlayerInFocus].m_pPed;
}

const CVector *
PlayerInfo_FindPlayerCentreOfWorldP(int32 player)
{
#ifdef FIX_BUGS
	if(Replay_IsPlayingBack()) return Camera_GetPositionPtr(); // rouz edit (ChatGPT)
#endif
	if(CarCtrl_bCarsGeneratedAroundCamera) return Camera_GetPositionPtr();
	if(World_Players[player].m_pRemoteVehicle) return POS(World_Players[player].m_pRemoteVehicle);
	if(FindPlayerVehicle()) return POS(FindPlayerVehicle());
	return POS(World_Players[player].m_pPed);
}

const CVector *
PlayerInfo_FindPlayerCentreOfWorld_NoSniperShiftP(void)
{
#ifdef FIX_BUGS
	if (Replay_IsPlayingBack()) return Camera_GetPositionPtr(); // rouz edit (ChatGPT)
#endif
	if(CarCtrl_bCarsGeneratedAroundCamera) return Camera_GetPositionPtr();
	if(World_Players[World_PlayerInFocus].m_pRemoteVehicle)
		return POS(World_Players[World_PlayerInFocus].m_pRemoteVehicle);
	if(FindPlayerVehicle()) return POS(FindPlayerVehicle());
	return POS(FindPlayerPed());
}

// The heading of an entity's forward vector, as CVector::Heading
static float
ForwardHeading(void *e)
{
	return Atan2(-MAT(e)->fx, MAT(e)->fy);
}

float
FindPlayerHeading(void)
{
	if(World_Players[World_PlayerInFocus].m_pRemoteVehicle)
		return ForwardHeading(World_Players[World_PlayerInFocus].m_pRemoteVehicle);
	if(FindPlayerVehicle()) return ForwardHeading(FindPlayerVehicle());
	return ForwardHeading(FindPlayerPed());
}

bool
PlayerInfo_IsRestartingAfterDeath(CPlayerInfo *self)
{
	return self->m_WBState == WBSTATE_WASTED;
}

bool
PlayerInfo_IsRestartingAfterArrest(CPlayerInfo *self)
{
	return self->m_WBState == WBSTATE_BUSTED;
}

void
PlayerInfo_KillPlayer(CPlayerInfo *self)
{
	if (self->m_WBState != WBSTATE_PLAYING) return;

	self->m_WBState = WBSTATE_WASTED;
	self->m_nWBTime = (*Timer_GetTimeInMilliseconds());
	Darkel_ResetOnPlayerDeath();
	Messages_AddBigMessage(Text_Get(&TheText,"DEAD"), 4000, 2);
	Stats_TimesDied++;
}

void
PlayerInfo_ArrestPlayer(CPlayerInfo *self)
{
	if (self->m_WBState != WBSTATE_PLAYING) return;

	self->m_WBState = WBSTATE_BUSTED;
	self->m_nWBTime = (*Timer_GetTimeInMilliseconds());
	self->m_nBustedAudioStatus = BUSTEDAUDIO_NONE;
	Darkel_ResetOnPlayerDeath();
	Messages_AddBigMessage(Text_Get(&TheText,"BUSTED"), 5000, 2);
	Stats_TimesArrested++;
}

void
PlayerInfo_PlayerFailedCriticalMission(CPlayerInfo *self)
{
	if (self->m_WBState != WBSTATE_PLAYING)
		return;
	self->m_WBState = WBSTATE_FAILED_CRITICAL_MISSION;
	self->m_nWBTime = (*Timer_GetTimeInMilliseconds());
	Darkel_ResetOnPlayerDeath();
}

void
PlayerInfo_CancelPlayerEnteringCars(CPlayerInfo *self, CVehicle *car)
{
	CPedData *pd = PED(self->m_pPed);
	if (!car || car == pd->m_pMyVehicle) {
		if (PedLogic_EnteringCar(pd))
			Ped_QuitEnteringCar((CPed*)self->m_pPed);
	}
	if (pd->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER || pd->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER)
		Ped_ClearObjective((CPed*)self->m_pPed);
}

void
PlayerInfo_MakePlayerSafe(CPlayerInfo *self, bool toggle)
{
	CEntityData *pe = ENT(self->m_pPed);
	if (toggle) {
		PLAYER(self->m_pPed)->m_pWanted->m_bIgnoredByEveryone = true;
		World_StopAllLawEnforcersInTheirTracks();
		Pad_SetDisablePlayerControls(Pad_GetPad(0), PLAYERCONTROL_PLAYERINFO);
		Pad_StopPadsShaking();
		pe->bBulletProof = true;
		pe->bFireProof = true;
		pe->bCollisionProof = true;
		pe->bMeleeProof = true;
		pe->bOnlyDamagedByPlayer = true;
		pe->bExplosionProof = true;
		PLAYER(self->m_pPed)->m_bCanBeDamaged = false;
		PlayerPed_ClearAdrenaline(self->m_pPed);
		PlayerInfo_CancelPlayerEnteringCars(self, nil);
		const CVector *pos = PlayerInfo_GetPosP(self);
		FireVector firePos = { pos->x, pos->y, pos->z };
		FireManager_ExtinguishPoint(&gFireManager, firePos, 4000.0f);
		// Evaluate the original position once before passing its C value
		const CVector explosionNativePosition = *PlayerInfo_GetPosP(self);
		ExplosionPosition explosionPosition = {explosionNativePosition.x,explosionNativePosition.y,explosionNativePosition.z};
		Explosion_RemoveAllExplosionsInArea(explosionPosition, 4000.0f);
		ProjectileInfo_RemoveAllProjectiles();
		World_SetAllCarsCanBeDamaged(false);
		World_ExtinguishAllCarFiresInArea(*PlayerInfo_GetPosP(self), 4000.0f);
		Replay_DisableReplays();

	} else {
		PLAYER(self->m_pPed)->m_pWanted->m_bIgnoredByEveryone = false;
		Pad_SetEnablePlayerControls(Pad_GetPad(0), PLAYERCONTROL_PLAYERINFO);
		pe->bBulletProof = false;
		pe->bFireProof = false;
		pe->bCollisionProof = false;
		pe->bMeleeProof = false;
		pe->bOnlyDamagedByPlayer = false;
		pe->bExplosionProof = false;
		PLAYER(self->m_pPed)->m_bCanBeDamaged = true;
		World_SetAllCarsCanBeDamaged(true);
		Replay_EnableReplays();
	}
}

void
PlayerInfo_BlowUpRCBuggy(CPlayerInfo *self, bool actually)
{
	if (!self->m_pRemoteVehicle || ENT(self->m_pRemoteVehicle)->bRemoveFromWorld)
		return;

	Remote_TakeRemoteControlledCarFromPlayer(actually); // rouz edit (ChatGPT)
	if (actually)
		Vehicle_BlowUpCar(self->m_pRemoteVehicle, (CEntity*)FindPlayerPed());
}

#ifdef GTA_PC
void
PlayerInfo_SetPlayerSkin(CPlayerInfo *self, const char *skin)
{
	strncpy(self->m_aSkinName, skin, 32);
	PlayerInfo_LoadPlayerSkin(self);
}

void
PlayerInfo_LoadPlayerSkin(CPlayerInfo *self)
{
	PlayerInfo_DeletePlayerSkin(self);

	self->m_pSkinTexture = PlayerSkin_GetSkinTexture(self->m_aSkinName); // rouz edit (ChatGPT)
}

void
PlayerInfo_DeletePlayerSkin(CPlayerInfo *self)
{
	if (self->m_pSkinTexture) {
		RwTextureDestroy(self->m_pSkinTexture);
		self->m_pSkinTexture = nil;
	}
}
#endif

void
PlayerInfo_GetPos(CPlayerInfo *player, CVector *out)
{
	*out = *PlayerInfo_GetPosP(player);
}

bool
PlayerInfo_InVehicle(CPlayerInfo *player)
{
	return PedInVehicle(player->m_pPed);
}

CVehicle *
PlayerInfo_GetVehicle(CPlayerInfo *player)
{
	return PED(player->m_pPed)->m_pMyVehicle;
}

void
PlayerInfo_GetCentreOfWorld(int32 player, CVector *out)
{
	*out = *PlayerInfo_FindPlayerCentreOfWorldP(player);
}
//- rouz edit (Claude)
