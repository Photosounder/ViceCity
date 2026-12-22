//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CVehicle CVehicle;
typedef struct CAutomobile CAutomobile;
#endif // rouz edit (Claude)

#include "Vehicle.h"
#include "DamageManager.h"
#include "Door.h"
#include "Skidmarks.h"

#ifdef __cplusplus // rouz edit (Claude)
class CObject;
class CAutomobile; // rouz edit (Claude)
#endif // rouz edit (Claude)

#include "WheelIndices.h"
#include "AutomobileData.h"


//+ rouz edit (Claude): CAutomobile logic lives in Automobile.c, the class only forwards to it
#include "Timer.h"

// The AutomobileLogic.h helpers the forwarders use, declared here since that header brings in PedData.h
typedef struct CAutomobileStruct CAutomobileStruct;
#ifdef __cplusplus
extern "C" {
#endif
bool Automobile_IsComponentPresent(const CAutomobileData *self, int comp);
bool Automobile_IsDoorMissing(CAutomobileData *self, int door);
bool Automobile_IsDoorFullyOpen(CAutomobileData *self, int door);
bool Automobile_IsDoorClosed(CAutomobileData *self, int door);
bool Automobile_IsDoorReady(CAutomobileData *self, int door, int gettingInFlags);
bool Automobile_IsDoorReadyByNode(CAutomobileData *self, unsigned node, int gettingInFlags);
bool Automobile_IsDoorMissingByNode(CAutomobileData *self, unsigned node);
bool Automobile_IsOpenTopCar(const CAutomobileStruct *self);
void Automobile_ResetSuspension(CAutomobileData *self);
bool Automobile_GetAllWheelsOffGround(const CAutomobileData *self);
void Automobile_ReduceHornCounter(CVehicleData *vehicle);
void Automobile_TellHeliToGoToCoors(CAutomobileStruct *self, float x, float y, float z, uint8_t speed);
void Automobile_TellPlaneToGoToCoors(CAutomobileStruct *self, float x, float y, float z, uint8_t speed);
void Automobile_PopBootUsingPhysics(CAutomobileData *self);
void Automobile_SetBusDoorTimer(CAutomobileData *self, uint32_t timer, uint8_t type, uint32_t now);
extern const uint32 Automobile_nSaveStructSize;
extern bool Automobile_m_sAllTaxiLights;

void Automobile_Init(CVehicle *veh, int32 id);
void Automobile_SetModelIndex(CVehicle *veh, uint32 id);
void Automobile_ProcessControl(CVehicle *veh);
void Automobile_Teleport(CVehicle *veh, CVector pos);
void Automobile_PreRender(CVehicle *veh);
void Automobile_Render(CVehicle *veh);
int32 Automobile_ProcessEntityCollision(CVehicle *veh, CEntity *ent, CColPoint *colpoints);
void Automobile_ProcessControlInputs(CVehicle *veh, uint8 pad);
void Automobile_FireTruckControl(CVehicle *veh);
void Automobile_TankControl(CVehicle *veh);
void Automobile_HydraulicControl(CVehicle *veh);
void Automobile_ProcessBuoyancy(CVehicle *veh);
void Automobile_DoDriveByShootings(CVehicle *veh);
void Automobile_DoHoverSuspensionRatios(CVehicle *veh);
int32 Automobile_RcbanditCheckHitWheels(CVehicle *veh);
int32 Automobile_RcbanditCheck1CarWheels(CVehicle *veh, CPtrList *list);
void Automobile_VehicleDamage(CEntity *car, float impulse, uint16 damagedPiece);
void Automobile_dmgDrawCarCollidingParticles(CVehicle *veh, CVector pos, float amount);
void Automobile_AddDamagedVehicleParticles(CVehicle *veh);
int32 Automobile_AddWheelDirtAndWater(CVehicle *veh, CColPoint *colpoint, uint32 belowEffectSpeed);
void Automobile_GetComponentWorldPosition(CVehicle *veh, int32 component, CVector *pos);
void Automobile_SetComponentRotation(CVehicle *veh, int32 component, CVector rotation);
void Automobile_OpenDoor(CVehicle *veh, int32 component, eDoors door, float openRatio);
void Automobile_ProcessOpenDoor(CVehicle *veh, uint32 component, uint32 anim, float time);
void Automobile_RemoveRefsToVehicle(CVehicle *veh, CEntity *ent);
void Automobile_BlowUpCar(CVehicle *veh, CEntity *culprit);
bool Automobile_SetUpWheelColModel(CVehicle *veh, CColModel *colModel);
void Automobile_BurstTyre(CVehicle *veh, uint8 wheel, bool applyForces);
bool Automobile_IsRoomForPedToLeaveCar(CVehicle *veh, uint32 component, CVector *doorOffset);
float Automobile_GetHeightAboveRoad(CVehicle *veh);
void Automobile_PlayCarHorn(CVehicle *veh);
void Automobile_PlayHornIfNecessary(CVehicle *veh);
void Automobile_SetupSuspensionLines(CVehicle *veh);
void Automobile_ScanForCrimes(CVehicle *veh);
void Automobile_BlowUpCarsInPath(CVehicle *veh);
bool Automobile_HasCarStoppedBecauseOfLight(CVehicle *veh);
void Automobile_ProcessAutoBusDoorsC(CVehicle *veh);
void Automobile_ProcessSwingingDoor(CVehicle *veh, int32 component, eDoors door);
void Automobile_Fix(CVehicle *veh);
void Automobile_SetupDamageAfterLoad(CVehicle *veh);
void Automobile_SetPanelDamage(CEntity *car, int32 component, int32 panel, bool noFlyingComponents);
void Automobile_SetBumperDamage(CVehicle *veh, int32 component, ePanels panel, bool noFlyingComponents);
void Automobile_SetDoorDamage(CEntity *car, int32 component, int32 door, bool noFlyingComponents);
void Automobile_SetComponentVisibility(CVehicle *veh, RwFrame *frame, uint32 flags);
void Automobile_SetupModelNodes(CVehicle *veh);
void Automobile_SetTaxiLight(CVehicle *veh, bool light);
void Automobile_HideAllComps(CVehicle *veh);
void Automobile_ShowAllComps(CVehicle *veh);
void Automobile_SetAllTaxiLights(bool set);
void Automobile_PopBoot(CVehicle *veh);
void Automobile_CloseAllDoors(CVehicle *veh);
CPed *Automobile_KnockPedOutCar(CVehicle *veh, eWeaponType weapon, uint16 door, CPed *ped);
void Automobile_Save(CVehicle *veh, uint8 **buf);
void Automobile_Load(CVehicle *veh, uint8 **buf);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

//+ rouz edit (Claude)
// C entry point: a new automobile in the vehicle pool, constructed with the given model and creator, as a vehicle pointer
#ifdef __cplusplus
extern "C" {
#endif
CVehicle *Automobile_CreateInPool(uint16 model, uint8 createdBy);
CDamageManager *Automobile_GetDamage(CVehicle *car);
void Automobile_Construct(CAutomobile *car, int32 model, int32 createdBy);
void Automobile_Destruct(CAutomobile *car);
CVehicle *Automobile_AsVehicle(CAutomobile *car);
void Automobile_PlaceOnRoadProperly(CVehicle *car); // rouz edit (Claude)
CAutomobile *Automobile_New(int32 mi, uint8 createdBy); // rouz edit (Claude): in EntityDispatch.cpp
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CObject CObject; // rouz edit (Claude)
#endif // rouz edit (Claude)
CObject *Automobile_RemoveBonnetInPedCollision(CVehicle *car); // rouz edit (Claude)
CObject *Automobile_SpawnFlyingComponent(CVehicle *veh, int32 component, uint32 type); // rouz edit (Claude)
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude)
class CAutomobile : public CVehicle, public CAutomobileData
{
public:
	//+ rouz edit (Claude): forwarders to Automobile.c
	CAutomobile(int32 id, uint8 CreatedBy) : CVehicle(CreatedBy) { m_entClass = ENTCLASS_AUTOMOBILE; Automobile_Init(this, id); }

	// from CEntity
	void SetModelIndex_Impl(uint32 id) { Automobile_SetModelIndex(this, id); }
	void ProcessControl_Impl(void) { Automobile_ProcessControl(this); }
	void Teleport_Impl(CVector v) { Automobile_Teleport(this, v); }
	void PreRender_Impl(void) { Automobile_PreRender(this); }
	void Render_Impl(void) { Automobile_Render(this); }

	// from CPhysical
	int32 ProcessEntityCollision_Impl(CEntity *ent, CColPoint *colpoints) { return Automobile_ProcessEntityCollision(this, ent, colpoints); }

	// from CVehicle
	void ProcessControlInputs_Impl(uint8 pad) { Automobile_ProcessControlInputs(this, pad); }
	void GetComponentWorldPosition_Impl(int32 component, CVector &pos) { Automobile_GetComponentWorldPosition(this, component, &pos); }
	bool IsComponentPresent_Impl(int32 component) { return Automobile_IsComponentPresent(this, component); }
	void SetComponentRotation_Impl(int32 component, CVector rotation) { Automobile_SetComponentRotation(this, component, rotation); }
	void OpenDoor_Impl(int32 component, eDoors door, float openRatio) { Automobile_OpenDoor(this, component, door, openRatio); }
	void ProcessOpenDoor_Impl(uint32 component, uint32 anim, float time) { Automobile_ProcessOpenDoor(this, component, anim, time); }
	bool IsDoorReady_Impl(eDoors door) { return Automobile_IsDoorReady(this, door, m_nGettingInFlags); }
	bool IsDoorFullyOpen_Impl(eDoors door) { return Automobile_IsDoorFullyOpen(this, door); }
	bool IsDoorClosed_Impl(eDoors door) { return Automobile_IsDoorClosed(this, door); }
	bool IsDoorMissing_Impl(eDoors door) { return Automobile_IsDoorMissing(this, door); }
	bool IsDoorReady_ImplU(uint32 door) { return Automobile_IsDoorReadyByNode(this, door, m_nGettingInFlags); }
	bool IsDoorMissing_ImplU(uint32 door) { return Automobile_IsDoorMissingByNode(this, door); }
	bool IsOpenTopCar_Impl(void) { return Automobile_IsOpenTopCar((CAutomobileStruct*)this); }
	void RemoveRefsToVehicle_Impl(CEntity *ent) { Automobile_RemoveRefsToVehicle(this, ent); }
	void BlowUpCar_Impl(CEntity *ent) { Automobile_BlowUpCar(this, ent); }
	bool SetUpWheelColModel_Impl(CColModel *colModel) { return Automobile_SetUpWheelColModel(this, colModel); }
	void BurstTyre_Impl(uint8 tyre, bool applyForces) { Automobile_BurstTyre(this, tyre, applyForces); }
	bool IsRoomForPedToLeaveCar_Impl(uint32 component, CVector *doorOffset) { return Automobile_IsRoomForPedToLeaveCar(this, component, doorOffset); }
	float GetHeightAboveRoad_Impl(void) { return Automobile_GetHeightAboveRoad(this); }
	void PlayCarHorn_Impl(void) { Automobile_PlayCarHorn(this); }

	void FireTruckControl(void) { Automobile_FireTruckControl(this); }
	void TankControl(void) { Automobile_TankControl(this); }
	void HydraulicControl(void) { Automobile_HydraulicControl(this); }
	void VehicleDamage(float impulse, uint16 damagedPiece) { Automobile_VehicleDamage(this, impulse, damagedPiece); }
	void ProcessBuoyancy(void) { Automobile_ProcessBuoyancy(this); }
	void DoDriveByShootings(void) { Automobile_DoDriveByShootings(this); }
	void DoHoverSuspensionRatios(void) { Automobile_DoHoverSuspensionRatios(this); }
	int32 RcbanditCheckHitWheels(void) { return Automobile_RcbanditCheckHitWheels(this); }
	int32 RcbanditCheck1CarWheels(CPtrList &list) { return Automobile_RcbanditCheck1CarWheels(this, &list); }
	void PlaceOnRoadProperly(void) { Automobile_PlaceOnRoadProperly(this); }
	void dmgDrawCarCollidingParticles(const CVector &pos, float amount) { Automobile_dmgDrawCarCollidingParticles(this, pos, amount); }
	void AddDamagedVehicleParticles(void) { Automobile_AddDamagedVehicleParticles(this); }
	int32 AddWheelDirtAndWater(CColPoint *colpoint, uint32 belowEffectSpeed) { return Automobile_AddWheelDirtAndWater(this, colpoint, belowEffectSpeed); }
	void PlayHornIfNecessary(void) { Automobile_PlayHornIfNecessary(this); }
	void ResetSuspension(void) { Automobile_ResetSuspension(this); }
	void SetupSuspensionLines(void) { Automobile_SetupSuspensionLines(this); }
	void ScanForCrimes(void) { Automobile_ScanForCrimes(this); }
	void BlowUpCarsInPath(void) { Automobile_BlowUpCarsInPath(this); }
	bool HasCarStoppedBecauseOfLight(void) { return Automobile_HasCarStoppedBecauseOfLight(this); }
	void SetBusDoorTimer(uint32 timer, uint8 type) { Automobile_SetBusDoorTimer(this, timer, type, *Timer_GetTimeInMilliseconds()); }
	void ProcessAutoBusDoors(void) { Automobile_ProcessAutoBusDoorsC(this); }
	void ProcessSwingingDoor(int32 component, eDoors door) { Automobile_ProcessSwingingDoor(this, component, door); }
	void SetupDamageAfterLoad(void) { Automobile_SetupDamageAfterLoad(this); }
	CObject *SpawnFlyingComponent(int32 component, uint32 type) { return Automobile_SpawnFlyingComponent(this, component, type); }
	CObject *RemoveBonnetInPedCollision(void) { return Automobile_RemoveBonnetInPedCollision(this); }
	void SetPanelDamage(int32 component, ePanels panel, bool noFlyingComponents = false) { Automobile_SetPanelDamage(this, component, panel, noFlyingComponents); }
	void SetBumperDamage(int32 component, ePanels panel, bool noFlyingComponents = false) { Automobile_SetBumperDamage(this, component, panel, noFlyingComponents); }
	void SetDoorDamage(int32 component, eDoors door, bool noFlyingComponents = false) { Automobile_SetDoorDamage(this, component, door, noFlyingComponents); }

	void TellHeliToGoToCoors(float x, float y, float z, uint8 speed) { Automobile_TellHeliToGoToCoors((CAutomobileStruct*)this, x, y, z, speed); }
	void TellPlaneToGoToCoors(float x, float y, float z, uint8 speed) { Automobile_TellPlaneToGoToCoors((CAutomobileStruct*)this, x, y, z, speed); }
	void SetHeliOrientation(float orient) { m_fHeliOrientation = orient; }
	void ClearHeliOrientation(void) { m_fHeliOrientation = -1.0f; }

	void Fix(void) { Automobile_Fix(this); }
	void SetComponentVisibility(RwFrame *frame, uint32 flags) { Automobile_SetComponentVisibility(this, frame, flags); }
	void SetupModelNodes(void) { Automobile_SetupModelNodes(this); }
	void SetTaxiLight(bool light) { Automobile_SetTaxiLight(this, light); }
	bool GetAllWheelsOffGround(void) { return Automobile_GetAllWheelsOffGround(this); }
	void HideAllComps(void) { Automobile_HideAllComps(this); }
	void ShowAllComps(void) { Automobile_ShowAllComps(this); }
	void ReduceHornCounter(void) { Automobile_ReduceHornCounter(this); }

	void PopBoot(void) { Automobile_PopBoot(this); }
	void PopBootUsingPhysics(void) { Automobile_PopBootUsingPhysics(this); }
	void CloseAllDoors(void) { Automobile_CloseAllDoors(this); }
	CPed *KnockPedOutCar(eWeaponType weapon, uint16 door, CPed *ped) { return Automobile_KnockPedOutCar(this, weapon, door, ped); }

#ifdef COMPATIBLE_SAVES
	void Save_Impl(uint8*& buf) { Automobile_Save(this, &buf); }
	void Load_Impl(uint8*& buf) { Automobile_Load(this, &buf); }
#endif

	static void SetAllTaxiLights(bool set) { Automobile_SetAllTaxiLights(set); }
	//- rouz edit (Claude)
};
#endif // rouz edit (Claude)

COMMON_EXTERN_C CVector vecHunterGunPos; // rouz edit (Claude): C linkage for the C script commands
COMMON_EXTERN_C bool bAllCarCheat; // rouz edit (Claude)
//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)
