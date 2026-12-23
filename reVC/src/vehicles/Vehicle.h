//+ rouz edit (ChatGPT)
#pragma once
typedef struct CVehicleData CVehicleData;
typedef struct CEntity CEntity;
typedef struct CVehicle CVehicle;
typedef struct CPed CPed;
typedef struct CPlayerPed CPlayerPed;
typedef struct CCopPed CCopPed;

#include "Physical.h"
#include "AutoPilot.h"
#include "ModelIndices.h"
#include "AnimationId.h"
#include "WeaponType.h"
#include "Collision.h"
#include "HandlingMgr.h"

struct CFire;

#include "VehicleCreation.h"

#include "CarNodes.h"

#include "CarLock.h"

#include "VehicleBombTypes.h"

#include "VehicleDoors.h"

#include "VehicleDamageParts.h"

enum
{
	CAR_PIECE_BONNET = 1,
	CAR_PIECE_BOOT,
	CAR_PIECE_BUMP_FRONT,
	CAR_PIECE_BUMP_REAR,
	CAR_PIECE_DOOR_LF,
	CAR_PIECE_DOOR_RF,
	CAR_PIECE_DOOR_LR,
	CAR_PIECE_DOOR_RR,
	CAR_PIECE_WING_LF,
	CAR_PIECE_WING_RF,
	CAR_PIECE_WING_LR,
	CAR_PIECE_WING_RR,
	CAR_PIECE_WHEEL_LF,
	CAR_PIECE_WHEEL_RF,
	CAR_PIECE_WHEEL_LR,
	CAR_PIECE_WHEEL_RR,
	CAR_PIECE_WINDSCREEN,
};
typedef enum eFlightModel eFlightModel;

#include "WheelState.h"

enum eFlightModel
{
	FLIGHT_MODEL_DODO,
	FLIGHT_MODEL_RCPLANE,
	FLIGHT_MODEL_RCHELI,
	FLIGHT_MODEL_SEAPLANE,
	FLIGHT_MODEL_PLANE_UNUSED,
	FLIGHT_MODEL_PLANE,
	FLIGHT_MODEL_HELI
};
typedef enum eBikeWheelSpecial eBikeWheelSpecial;

#include "../modelinfo/VehicleAppearance.h"

// TODO: what is this even?
enum eBikeWheelSpecial
{
	BIKE_WHEELSPEC_0,	// both wheels on ground
	BIKE_WHEELSPEC_1,	// rear wheel on ground
	BIKE_WHEELSPEC_2,	// only front wheel on ground
	BIKE_WHEELSPEC_3,	// can't happen
};

enum
{
	ROTOR_TOP = 3,
	ROTOR_FRONT = 4,
	ROTOR_RIGHT = 5,
	ROTOR_LEFT = 7,
	ROTOR_BACK = 8,
	ROTOR_BOTTOM = 9,
};

#include "VehicleData.h"
#include "VehicleLogic.h"
#include "WheelState.h" // rouz edit (Claude)

//+ rouz edit (Claude)
// C entry point: a vehicle as its entity pointer
//+ rouz edit (Claude)
// Vehicle.c
void DestroyVehicleAndDriverAndPassengers(CVehicle* pVehicle);
bool IsVehiclePointerValid(CVehicle* pVehicle);
extern bool Vehicle_bWheelsOnlyCheat, Vehicle_bAllDodosCheat, Vehicle_bCheat3, Vehicle_bCheat4, Vehicle_bCheat5, Vehicle_bCheat8, Vehicle_bCheat9, Vehicle_bCheat10, Vehicle_bHoverCheat, Vehicle_bAllTaxisHaveNitro;
extern bool Vehicle_m_bDisableMouseSteering, Vehicle_bDisableRemoteDetonation, Vehicle_bDisableRemoteDetonationOnContact;
#ifndef MASTER
extern bool Vehicle_m_bDisplayHandlingInfo;
#endif
extern float ROTOR_SEMI_THICKNESS, ROTOR_TURN_SPEED, ROTOR_DISGUARD_MULT, ROTOR_COL_ELASTICITY, ROTOR_COL_TURNMULT, ROTOR_DEFAULT_DAMAGE;
extern float fBurstSpeedMax, fBurstTyreMod, fBurstBikeSpeedMax, fBurstBikeTyreMod, fTweakBikeWheelTurnForce;
void Vehicle_Construct(CVehicle *vehicle, uint8 CreatedBy);
void Vehicle_Destruct(CVehicle *vehicle);
bool Vehicle_SetupLightingImpl(CVehicle *vehicle);
void Vehicle_RemoveLightingImpl(CVehicle *vehicle, bool reset);
bool Vehicle_IsClearToDriveAwayImpl(CVehicle *vehicle);
float Vehicle_GetHeightAboveRoadImpl(CVehicle *vehicle);
bool Vehicle_DoBladeCollision(CVehicle *vehicle, CVector pos, CMatrix *matrix, int16 rotorType, float radius, float damageMult);
bool Vehicle_BladeColSectorList(CVehicle *vehicle, CPtrList *list, CColModel *rotorModel, CMatrix *matrix, int16 rotorType, float damageMult);
void Vehicle_ProcessWheel(CVehicle *vehicle, const CVector *wheelFwd, const CVector *wheelRight, const CVector *wheelContactSpeed, const CVector *wheelContactPoint,
	int32 wheelsOnGround, float thrust, float brake, float adhesion, int8 wheelId, float *wheelSpeed, tWheelState *wheelState, uint16 wheelStatus);
void Vehicle_ProcessBikeWheel(CVehicle *vehicle, const CVector *wheelFwd, const CVector *wheelRight, const CVector *wheelContactSpeed, const CVector *wheelContactPoint,
	int32 wheelsOnGround, float thrust, float brake, float adhesion, float destabTraction, int8 wheelId, float *wheelSpeed, tWheelState *wheelState, int32 special, uint16 wheelStatus);
float Vehicle_ProcessWheelRotationOf(CVehicle *vehicle, int32 state, const CVector *fwd, const CVector *speed, float radius);
int Vehicle_FindTyreNearestPointOf(CVehicle *vehicle, float x, float y);
eVehicleAppearance Vehicle_GetAppearance(CVehicle *vehicle);
void Vehicle_InflictDamageAt(CVehicle *vehicle, CEntity *damagedBy, int32 weaponType, float damage, const CVector *pos);
void Vehicle_FireFixedMachineGuns(CVehicle *vehicle);
void Vehicle_ActivateBomb(CVehicle *vehicle);
void Vehicle_ActivateBombWhenEntered(CVehicle *vehicle);
bool Vehicle_IsRoomForPedToLeaveCar(CVehicle *vehicle, uint32 door, CVector *forcedDoorPos);
bool Vehicle_ShufflePassengersToMakeSpace(CVehicle *vehicle);
void Vehicle_MakeNonDraggedPedsLeaveVehicle(CVehicle *vehicle, CPed *ped1, CPed *ped2, CPlayerPed **player, CCopPed **cop);
bool Vehicle_IsVehicleNormal(CVehicle *vehicle);
bool Vehicle_CanBeDeleted(CVehicle *vehicle);
bool Vehicle_CanPedOpenLocks(CVehicle *vehicle, CPed *ped);
bool Vehicle_CanDoorsBeDamaged(CVehicle *vehicle);
bool Vehicle_CanPedExitCar(CVehicle *vehicle, bool jumpExit);
void Vehicle_SetDriver(CVehicle *vehicle, CPed *driver);
bool Vehicle_IsDriverPed(CVehicle *vehicle, CPed *ped);
bool Vehicle_IsPassengerPed(CVehicle *vehicle, CPed *ped);
void Vehicle_UpdatePassengerList(CVehicle *vehicle);
void Vehicle_SetComponentAtomicAlpha(CVehicle *vehicle, RpAtomic *atomic, int32 alpha);
void Vehicle_DoSunGlare(CVehicle *vehicle);
//- rouz edit (Claude)
bool *Vehicle_GetAllDodosCheatPtr(void); // rouz edit (Claude): CVehicle::bAllDodosCheat
bool *Vehicle_GetAllTaxisHaveNitroPtr(void); // rouz edit (Claude): CVehicle::bAllTaxisHaveNitro
CEntity *Vehicle_AsEntity(CVehicle *vehicle);
CVehicle *Vehicle_FromEntity(CEntity *entity);
CVehicleData *Vehicle_GetData(CVehicle *vehicle);
uint8 Vehicle_GetTrainTrackId(CVehicle *vehicle);
int32 Vehicle_GetAppearanceOf(CVehicle *vehicle);
void Vehicle_SetModelIndexImpl(CVehicle *vehicle, uint32 id); // rouz edit (Claude)
void Vehicle_HeliDustGenerate(CEntity *heli, float radius, float ground, int rnd); // rouz edit (Claude)
float Vehicle_GetHeightAboveRoad(CVehicle *vehicle);
void Vehicle_SetLawEnforcer(CVehicle *vehicle, uint8 enable);
void Vehicle_DestroyInPool(CVehicle *vehicle);
bool Vehicle_IsDriverModel(CVehicle *vehicle, int32 model); // rouz edit (Claude)
bool Vehicle_IsPassengerModel(CVehicle *vehicle, int32 model); // rouz edit (Claude)
void Vehicle_InflictDamage(CVehicle *vehicle, CEntity *damagedBy, int32 weapon, float damage);
bool Vehicle_IsComponentPresent(CVehicle *vehicle, int32 component);
void Vehicle_BurstTyre(CVehicle *vehicle, uint8 tyre, bool applyForces);
//+ rouz edit (Claude)
bool Vehicle_AddPassenger(CVehicle *vehicle, CPed *passenger);
void Vehicle_ExtinguishCarFire(CVehicle *vehicle);
bool Vehicle_SetUpWheelColModel(CVehicle *vehicle, CColModel *colModel); // rouz edit (Claude): in EntityDispatch.c
void Vehicle_RemoveRefsToVehicle(CVehicle *vehicle, CEntity *ent); // rouz edit (Claude): in EntityDispatch.c
bool Vehicle_AnyCarCheatActive(void);
bool *Vehicle_GetDisableRemoteDetonationPtr(void);
bool Vehicle_AddPassengerSeat(CVehicle *vehicle, CPed *passenger, uint8 n);
bool *Vehicle_GetDisableRemoteDetonationOnContactPtr(void);
void Vehicle_RemoveDriver(CVehicle *vehicle);
void Vehicle_ProcessOpenDoor(CVehicle *vehicle, uint32 door, uint32 anim, float time);
bool Vehicle_IsDoorClosed(CVehicle *vehicle, int32 door);
bool Vehicle_IsDoorFullyOpen(CVehicle *vehicle, int32 door);
bool Vehicle_IsDoorMissing(CVehicle *vehicle, int32 door);
bool Vehicle_IsDoorReady(CVehicle *vehicle, int32 door);
bool Vehicle_IsOpenTopCar(CVehicle *vehicle);
//+ rouz edit (Claude): more dispatched methods, in EntityDispatch.c
bool Vehicle_IsDoorMissingByNode(CVehicle *vehicle, uint32 node);
bool Vehicle_IsDoorReadyByNode(CVehicle *vehicle, uint32 node);
void Vehicle_OpenDoor(CVehicle *vehicle, int32 component, int32 door, float ratio);
void Vehicle_ProcessControlInputs(CVehicle *vehicle, uint8 pad);
void Vehicle_SetComponentRotation(CVehicle *vehicle, int32 component, CVector rotation);
//- rouz edit (Claude)
void Automobile_PopBoot(CVehicle *vehicle);
void Automobile_Fix(CVehicle *vehicle); // rouz edit (Claude)
void Automobile_SetTaxiLight(CVehicle *car, bool light); // rouz edit (Claude)
void Automobile_CloseAllDoors(CVehicle *vehicle);
//- rouz edit (Claude)
bool Vehicle_UsesSiren(CVehicle *vehicle);
//+ rouz edit (Claude)
bool Vehicle_CarHasRoof(CVehicle *vehicle);
bool Vehicle_IsLawEnforcementVehicle(CVehicle *vehicle);
bool Vehicle_IsSphereTouchingVehicle(CVehicle *vehicle, float sx, float sy, float sz, float radius); // rouz edit (Claude)
bool Vehicle_IsUpsideDown(CVehicle *vehicle);
bool Vehicle_IsOnItsSide(CVehicle *vehicle);
bool Vehicle_CanPedEnterCar(CVehicle *vehicle);
bool Vehicle_IsClearToDriveAway(CVehicle *vehicle);
//+ rouz edit (Claude)
void Vehicle_RemovePassenger(CVehicle *vehicle, CPed *passenger);
CPed * Vehicle_SetUpDriver(CVehicle *vehicle);
//+ rouz edit (Claude)
CPed *Vehicle_SetupPassenger(CVehicle *vehicle, int n);
void Vehicle_PlayCarHorn(CVehicle *vehicle);
bool Vehicle_CanPedJumpOutCar(CVehicle *vehicle);
bool Vehicle_CanPedJumpOffBike(CVehicle *vehicle);
void Vehicle_BlowUpCar(CVehicle *vehicle, CEntity *culprit);
void Vehicle_DoFixedMachineGuns(CVehicle *vehicle);
void Vehicle_KillPedsInVehicle(CVehicle *vehicle);
void Vehicle_FlyingControl(CVehicle *vehicle, int32 flightModel);
void Vehicle_ProcessDelayedExplosion(CVehicle *vehicle);
void Vehicle_UpdateClumpAlphaOf(CVehicle *vehicle);
void Vehicle_ProcessCarAlarmOf(CVehicle *vehicle);
bool *Vehicle_GetWheelsOnlyCheatPtr(void); // CVehicle::bWheelsOnlyCheat
bool *Vehicle_GetCheat8Ptr(void); // CVehicle::bCheat8
#ifdef COMPATIBLE_SAVES
void Vehicle_SaveImpl(CVehicle *vehicle, uint8 **buf); // CVehicle::Save_Impl without the dispatch
void Vehicle_LoadImpl(CVehicle *vehicle, uint8 **buf);
#endif
//- rouz edit (Claude)
//- rouz edit (Claude)
//- rouz edit (Claude)
void Vehicle_GetComponentWorldPosition(CVehicle *vehicle, int32 component, CVector *pos);
//- rouz edit (Claude)

// Names of functions below are made up by us.

// Used in III and VC.

//- rouz edit (ChatGPT)
