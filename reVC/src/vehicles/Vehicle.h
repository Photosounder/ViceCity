//+ rouz edit (ChatGPT)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CVehicleData CVehicleData;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CEntity CEntity;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CVehicle CVehicle;
typedef struct CPed CPed;
typedef struct CPlayerPed CPlayerPed;
typedef struct CCopPed CCopPed;
#endif // rouz edit (Claude)

#include "Physical.h"
#include "AutoPilot.h"
#include "ModelIndices.h"
#include "AnimationId.h"
#include "WeaponType.h"
#include "Collision.h"
#include "HandlingMgr.h"

#ifdef __cplusplus // rouz edit (Claude)
class CPed;
class CPlayerPed;
class CCopPed;
#endif // rouz edit (Claude)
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
#ifndef __cplusplus // rouz edit (Claude)
typedef enum eFlightModel eFlightModel;
#endif // rouz edit (Claude)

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
#ifndef __cplusplus // rouz edit (Claude)
typedef enum eBikeWheelSpecial eBikeWheelSpecial;
#endif // rouz edit (Claude)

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

#ifdef __cplusplus // rouz edit (Claude)
class CVehicle;
#endif // rouz edit (Claude)
//+ rouz edit (Claude)
// C entry point: a vehicle as its entity pointer
#ifdef __cplusplus
extern "C" {
#endif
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
bool Vehicle_SetUpWheelColModel(CVehicle *vehicle, CColModel *colModel); // rouz edit (Claude): in EntityDispatch.cpp
void Vehicle_RemoveRefsToVehicle(CVehicle *vehicle, CEntity *ent); // rouz edit (Claude): in EntityDispatch.cpp
bool Vehicle_AnyCarCheatActive(void);
bool *Vehicle_GetDisableRemoteDetonationPtr(void);
bool Vehicle_AddPassengerSeat(CVehicle *vehicle, CPed *passenger, uint8 n);
bool *Vehicle_GetDisableRemoteDetonationOnContactPtr(void);
void Vehicle_RemoveDriver(CVehicle *vehicle);
void Vehicle_ProcessOpenDoor(CVehicle *vehicle, uint32 door, uint32 anim, float time);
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
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude)
class CVehicle : public CPhysical, public CVehicleData
{
public:
	//+ rouz edit (Claude)
	// No vtable: these dispatch on m_entClass in EntityDispatch.cpp
	void BlowUpCar(CEntity *ent);
	void BurstTyre(uint8 tyre, bool applyForces);
	void GetComponentWorldPosition(int32 component, CVector &pos);
	float GetHeightAboveRoad(void);
	bool IsClearToDriveAway(void);
	bool IsComponentPresent(int32 component);
	bool IsDoorClosed(eDoors door);
	bool IsDoorFullyOpen(eDoors door);
	bool IsDoorMissing(eDoors door);
	bool IsDoorMissing(uint32 door);
	bool IsDoorReady(eDoors door);
	bool IsDoorReady(uint32 door);
	bool IsOpenTopCar(void);
	bool IsRoomForPedToLeaveCar(uint32 component, CVector *forcedDoorPos);
	void Load(uint8*& buf);
	void OpenDoor(int32 arg0, eDoors door, float arg2);
	void PlayCarHorn(void);
	void ProcessControlInputs(uint8 arg0);
	void ProcessOpenDoor(uint32 arg0, uint32 arg1, float arg2);
	void RemoveRefsToVehicle(CEntity *ent);
	void Save(uint8*& buf);
	void SetComponentRotation(int32 component, CVector rotation);
	bool SetUpWheelColModel(CColModel *colModel);
	//- rouz edit (Claude)

	CVehicle(void) { m_entClass = ENTCLASS_VEHICLE; /* rouz edit (Claude) */
        // Preserve the original autopilot initialization in the fake vehicle constructor
        AutoPilot_Init(&AutoPilot);
    }	// FAKE
	CVehicle(uint8 CreatedBy) { m_entClass = ENTCLASS_VEHICLE; Vehicle_Construct(this, CreatedBy); } // rouz edit (Claude)
	~CVehicle(void) { m_entClass = ENTCLASS_VEHICLE; Vehicle_Destruct(this); } // rouz edit (Claude)
	// from CEntity
	//+ rouz edit (Claude)
	void SetModelIndex_Impl(uint32 id) { Vehicle_SetModelIndexImpl(this, id); }
	bool SetupLighting_Impl(void) { return Vehicle_SetupLightingImpl(this); }
	void RemoveLighting_Impl(bool reset) { Vehicle_RemoveLightingImpl(this, reset); }
	//- rouz edit (Claude)
	void FlagToDestroyWhenNextProcessed_Impl(void) {}

	void ProcessControlInputs_Impl(uint8) {}
	void GetComponentWorldPosition_Impl(int32 component, CVector &pos) {}
	bool IsComponentPresent_Impl(int32 component) { return false; }
	void SetComponentRotation_Impl(int32 component, CVector rotation) {}
	void OpenDoor_Impl(int32, eDoors door, float) {}
	void ProcessOpenDoor_Impl(uint32, uint32, float) {}
	bool IsDoorReady_Impl(eDoors door) { return false; }
	bool IsDoorFullyOpen_Impl(eDoors door) { return false; }
	bool IsDoorClosed_Impl(eDoors door) { return false; }
	bool IsDoorMissing_Impl(eDoors door) { return false; }
	bool IsDoorReady_ImplU(uint32 door) { return false; }
	bool IsDoorMissing_ImplU(uint32 door) { return false; }
	bool IsOpenTopCar_Impl(void) { return false; }
	void RemoveRefsToVehicle_Impl(CEntity *ent) {}
	void BlowUpCar_Impl(CEntity *ent) {}
	bool SetUpWheelColModel_Impl(CColModel *colModel) { return false; }
	void BurstTyre_Impl(uint8 tyre, bool applyForces) {}
	bool IsRoomForPedToLeaveCar_Impl(uint32 component, CVector *forcedDoorPos) { return false; }
	bool IsClearToDriveAway_Impl(void) { return Vehicle_IsClearToDriveAwayImpl(this); } // rouz edit (Claude)
	float GetHeightAboveRoad_Impl(void) { return Vehicle_GetHeightAboveRoadImpl(this); } // rouz edit (Claude)
	void PlayCarHorn_Impl(void) {}
#ifdef COMPATIBLE_SAVES
	void Save_Impl(uint8*& buf) { Vehicle_SaveImpl(this, &buf); } // rouz edit (Claude)
	void Load_Impl(uint8*& buf) { Vehicle_LoadImpl(this, &buf); } // rouz edit (Claude)
#endif

	//+ rouz edit (Claude)
	// The members below forward to the C implementation in Vehicle.c
	eVehicleAppearance GetVehicleAppearance(void) { return Vehicle_GetAppearance(this); }
	bool IsCar(void) { return m_vehType == VEHICLE_TYPE_CAR; }
	bool IsBoat(void) { return m_vehType == VEHICLE_TYPE_BOAT; }
	bool IsTrain(void) { return m_vehType == VEHICLE_TYPE_TRAIN; }
	bool IsHeli(void) { return m_vehType == VEHICLE_TYPE_HELI; }
	bool IsPlane(void) { return m_vehType == VEHICLE_TYPE_PLANE; }
	bool IsBike(void) { return m_vehType == VEHICLE_TYPE_BIKE; }

	void FlyingControl(eFlightModel flightModel) { Vehicle_FlyingControl(this, flightModel); }
	bool DoBladeCollision(CVector pos, CMatrix &matrix, int16 rotorType, float radius, float damageMult) { return Vehicle_DoBladeCollision(this, pos, &matrix, rotorType, radius, damageMult); }
	bool BladeColSectorList(CPtrList &list, CColModel &rotorColModel, CMatrix &matrix, int16 rotorType, float damageMult) { return Vehicle_BladeColSectorList(this, &list, &rotorColModel, &matrix, rotorType, damageMult); }

	void ProcessWheel(CVector &wheelFwd, CVector &wheelRight, CVector &wheelContactSpeed, CVector &wheelContactPoint,
		int32 wheelsOnGround, float thrust, float brake, float adhesion, int8 wheelId, float *wheelSpeed, tWheelState *wheelState, uint16 wheelStatus)
		{ Vehicle_ProcessWheel(this, &wheelFwd, &wheelRight, &wheelContactSpeed, &wheelContactPoint, wheelsOnGround, thrust, brake, adhesion, wheelId, wheelSpeed, wheelState, wheelStatus); }
	void ProcessBikeWheel(CVector &wheelFwd, CVector &wheelRight, CVector &wheelContactSpeed, CVector &wheelContactPoint,
		int32 wheelsOnGround, float thrust, float brake, float adhesion, float destabTraction, int8 wheelId, float *wheelSpeed, tWheelState *wheelState, eBikeWheelSpecial special, uint16 wheelStatus)
		{ Vehicle_ProcessBikeWheel(this, &wheelFwd, &wheelRight, &wheelContactSpeed, &wheelContactPoint, wheelsOnGround, thrust, brake, adhesion, destabTraction, wheelId, wheelSpeed, wheelState, special, wheelStatus); }
	void ExtinguishCarFire(void) { Vehicle_ExtinguishCarFire(this); }
	void ProcessDelayedExplosion(void) { Vehicle_ProcessDelayedExplosion(this); }
	float ProcessWheelRotation(tWheelState state, const CVector &fwd, const CVector &speed, float radius) { return Vehicle_ProcessWheelRotationOf(this, state, &fwd, &speed, radius); }
	int FindTyreNearestPoint(float x, float y) { return Vehicle_FindTyreNearestPointOf(this, x, y); }
	bool IsLawEnforcementVehicle(void) { return Vehicle_IsLawEnforcementVehicle(this); }
	void ChangeLawEnforcerState(uint8 enable) { Vehicle_SetLawEnforcer(this, enable); }
	bool UsesSiren(void) { return Vehicle_UsesSiren(this); }
	bool IsVehicleNormal(void) { return Vehicle_IsVehicleNormal(this); }
	bool CarHasRoof(void) { return Vehicle_CarHasRoof(this); }
	bool IsUpsideDown(void) { return Vehicle_IsUpsideDown(this); }
	bool IsOnItsSide(void) { return Vehicle_IsOnItsSide(this); }
	bool CanBeDeleted(void) { return Vehicle_CanBeDeleted(this); }
	bool CanPedOpenLocks(CPed *ped) { return Vehicle_CanPedOpenLocks(this, ped); }
	bool CanDoorsBeDamaged(void) { return Vehicle_CanDoorsBeDamaged(this); }
	bool CanPedEnterCar(void) { return Vehicle_CanPedEnterCar(this); }
	bool CanPedExitCar(bool jumpExit) { return Vehicle_CanPedExitCar(this, jumpExit); }
	bool CanPedJumpOutCar(void) { return Vehicle_CanPedJumpOutCar(this); }
	bool CanPedJumpOffBike(void) { return Vehicle_CanPedJumpOffBike(this); }
	// do these two actually return something?
	CPed *SetUpDriver(void) { return Vehicle_SetUpDriver(this); }
	CPed *SetupPassenger(int n) { return Vehicle_SetupPassenger(this, n); }
	void SetDriver(CPed *driver) { Vehicle_SetDriver(this, driver); }
	bool AddPassenger(CPed *passenger) { return Vehicle_AddPassenger(this, passenger); }
	bool AddPassenger(CPed *passenger, uint8 n) { return Vehicle_AddPassengerSeat(this, passenger, n); }
	void RemovePassenger(CPed *passenger) { Vehicle_RemovePassenger(this, passenger); }
	void RemoveDriver(void) { Vehicle_RemoveDriver(this); }
	bool IsDriver(CPed *ped) { return Vehicle_IsDriverPed(this, ped); }
	bool IsDriver(int32 model) { return Vehicle_IsDriverModel(this, model); }
	bool IsPassenger(CPed *ped) { return Vehicle_IsPassengerPed(this, ped); }
	bool IsPassenger(int32 model) { return Vehicle_IsPassengerModel(this, model); }
	void UpdatePassengerList(void) { Vehicle_UpdatePassengerList(this); }
	void ProcessCarAlarm(void) { Vehicle_ProcessCarAlarmOf(this); }
	bool IsSphereTouchingVehicle(float sx, float sy, float sz, float radius) { return Vehicle_IsSphereTouchingVehicle(this, sx, sy, sz, radius); }
	bool ShufflePassengersToMakeSpace(void) { return Vehicle_ShufflePassengersToMakeSpace(this); }
	void MakeNonDraggedPedsLeaveVehicle(CPed *ped1, CPed *ped2, CPlayerPed *&player, CCopPed *&cop) { Vehicle_MakeNonDraggedPedsLeaveVehicle(this, ped1, ped2, &player, &cop); }
	void InflictDamage(CEntity *damagedBy, eWeaponType weaponType, float damage, CVector pos = CVector(0.0f, 0.0f, 0.0f)) { Vehicle_InflictDamageAt(this, damagedBy, weaponType, damage, &pos); }
	void DoFixedMachineGuns(void) { Vehicle_DoFixedMachineGuns(this); }
	void FireFixedMachineGuns(void) { Vehicle_FireFixedMachineGuns(this); }
	void ActivateBomb(void) { Vehicle_ActivateBomb(this); }
	void ActivateBombWhenEntered(void) { Vehicle_ActivateBombWhenEntered(this); }
	void KillPedsInVehicle(void) { Vehicle_KillPedsInVehicle(this); }

	void SetComponentAtomicAlpha(RpAtomic *atomic, int32 alpha) { Vehicle_SetComponentAtomicAlpha(this, atomic, alpha); }
	void UpdateClumpAlpha(void) { Vehicle_UpdateClumpAlphaOf(this); }

	static void HeliDustGenerate(CEntity *heli, float radius, float ground, int rnd) { Vehicle_HeliDustGenerate(heli, radius, ground, rnd); }
	void DoSunGlare(void) { Vehicle_DoSunGlare(this); }
	//- rouz edit (Claude)

	bool IsAlarmOn(void) { return m_nAlarmState != 0 && m_nAlarmState != -1 && GetStatus() != STATUS_WRECKED; }
	CVehicleModelInfo* GetModelInfo() { return (CVehicleModelInfo*)((CBaseModelInfo*)ModelRegistry_Get(GetModelIndex())); } // rouz edit (ChatGPT)
	bool IsTaxi(void) { return GetModelIndex() == MI_TAXI || GetModelIndex() == MI_CABBIE || GetModelIndex() == MI_ZEBRA || GetModelIndex() == MI_KAUFMAN; }
	bool IsLimo(void) { return GetModelIndex() == MI_STRETCH || GetModelIndex() == MI_LOVEFIST; }
	bool IsRealHeli(void) { return !!(pHandling->Flags & HANDLING_IS_HELI); }
	bool IsRealPlane(void) { return !!(pHandling->Flags & HANDLING_IS_PLANE); }

	static bool &bWheelsOnlyCheat; // rouz edit (Claude): refers to Vehicle_bWheelsOnlyCheat
	static bool &bAllDodosCheat; // rouz edit (Claude): refers to Vehicle_bAllDodosCheat
	static bool &bCheat3; // rouz edit (Claude): refers to Vehicle_bCheat3
	static bool &bCheat4; // rouz edit (Claude): refers to Vehicle_bCheat4
	static bool &bCheat5; // rouz edit (Claude): refers to Vehicle_bCheat5
	static bool &bCheat8; // rouz edit (Claude): refers to Vehicle_bCheat8
	static bool &bCheat9; // rouz edit (Claude): refers to Vehicle_bCheat9
	static bool &bCheat10; // rouz edit (Claude): refers to Vehicle_bCheat10
	static bool &bHoverCheat; // rouz edit (Claude): refers to Vehicle_bHoverCheat
	static bool &bAllTaxisHaveNitro; // rouz edit (Claude): refers to Vehicle_bAllTaxisHaveNitro
	static bool &m_bDisableMouseSteering; // rouz edit (Claude): refers to Vehicle_m_bDisableMouseSteering
	static bool &bDisableRemoteDetonation; // rouz edit (Claude): refers to Vehicle_bDisableRemoteDetonation
	static bool &bDisableRemoteDetonationOnContact; // rouz edit (Claude): refers to Vehicle_bDisableRemoteDetonationOnContact
#ifndef MASTER
	static bool &m_bDisplayHandlingInfo; // rouz edit (Claude): refers to Vehicle_m_bDisplayHandlingInfo
#endif
};
#endif // rouz edit (Claude)


// Names of functions below are made up by us.

// Used in III and VC.
#ifdef __cplusplus // rouz edit (Claude)
inline int8 GetCarDoorFlag(int32 carnode) {
	switch (carnode) {
	case CAR_DOOR_LF:
		return CAR_DOOR_FLAG_LF;
	case CAR_DOOR_LR:
		return CAR_DOOR_FLAG_LR;
	case CAR_DOOR_RF:
		return CAR_DOOR_FLAG_RF;
	case CAR_DOOR_RR:
		return CAR_DOOR_FLAG_RR;
	default:
		return CAR_DOOR_FLAG_UNKNOWN;
	}
}

// VC. Accounts the case numMaxPassengers == 0, only for m_nGettingInFlags.
inline int8 GetEnterCarDoorFlag(int32 carnode, uint8 numMaxPassengers) {
	switch (carnode) {
	case CAR_DOOR_RF:
		return CAR_DOOR_FLAG_RF;
	case CAR_DOOR_RR:
		return CAR_DOOR_FLAG_RR;
	case CAR_DOOR_LF:
		if (numMaxPassengers != 0)
			return CAR_DOOR_FLAG_LF;
		else
			return CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_LR;
	case CAR_DOOR_LR:
		if (numMaxPassengers != 0)
			return CAR_DOOR_FLAG_LR;
		else
			return CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_LR;
	default:
		return CAR_DOOR_FLAG_UNKNOWN;
	}
}
#endif // rouz edit (Claude)


//- rouz edit (ChatGPT)
