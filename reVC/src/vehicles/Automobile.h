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
#endif // rouz edit (Claude)

#include "WheelIndices.h"
#include "AutomobileData.h"


#ifdef __cplusplus // rouz edit (Claude)
class CAutomobile : public CVehicle, public CAutomobileData
{
public:

	static bool m_sAllTaxiLights;

	CAutomobile(int32 id, uint8 CreatedBy);

	// from CEntity
	void SetModelIndex_Impl(uint32 id);
	void ProcessControl_Impl(void);
	void Teleport_Impl(CVector v);
	void PreRender_Impl(void);
	void Render_Impl(void);

	// from CPhysical
	int32 ProcessEntityCollision_Impl(CEntity *ent, CColPoint *colpoints);

	// from CVehicle
	void ProcessControlInputs_Impl(uint8);
	void GetComponentWorldPosition_Impl(int32 component, CVector &pos);
	bool IsComponentPresent_Impl(int32 component);
	void SetComponentRotation_Impl(int32 component, CVector rotation);
	void OpenDoor_Impl(int32 component, eDoors door, float openRatio);
	void ProcessOpenDoor_Impl(uint32, uint32, float);
	bool IsDoorReady_Impl(eDoors door);
	bool IsDoorFullyOpen_Impl(eDoors door);
	bool IsDoorClosed_Impl(eDoors door);
	bool IsDoorMissing_Impl(eDoors door);
	bool IsDoorReady_ImplU(uint32 door);
	bool IsDoorMissing_ImplU(uint32 door);
	bool IsOpenTopCar_Impl(void);
	void RemoveRefsToVehicle_Impl(CEntity *ent);
	void BlowUpCar_Impl(CEntity *ent);
	bool SetUpWheelColModel_Impl(CColModel *colModel);
	void BurstTyre_Impl(uint8 tyre, bool applyForces);
	bool IsRoomForPedToLeaveCar_Impl(uint32 component, CVector *doorOffset);
	float GetHeightAboveRoad_Impl(void);
	void PlayCarHorn_Impl(void);

	void FireTruckControl(void);
	void TankControl(void);
	void HydraulicControl(void);
	void VehicleDamage(float impulse, uint16 damagedPiece);
	void ProcessBuoyancy(void);
	void DoDriveByShootings(void);
	void DoHoverSuspensionRatios(void);
	int32 RcbanditCheckHitWheels(void);
	int32 RcbanditCheck1CarWheels(CPtrList &list);
	void PlaceOnRoadProperly(void);
	void dmgDrawCarCollidingParticles(const CVector &pos, float amount);
	void AddDamagedVehicleParticles(void);
	int32 AddWheelDirtAndWater(CColPoint *colpoint, uint32 belowEffectSpeed);
	void PlayHornIfNecessary(void);
	void ResetSuspension(void);
	void SetupSuspensionLines(void);
	void ScanForCrimes(void);
	void BlowUpCarsInPath(void);
	bool HasCarStoppedBecauseOfLight(void);
	void SetBusDoorTimer(uint32 timer, uint8 type);
	void ProcessAutoBusDoors(void);
	void ProcessSwingingDoor(int32 component, eDoors door);
	void SetupDamageAfterLoad(void);
	CObject *SpawnFlyingComponent(int32 component, uint32 type);
	CObject *RemoveBonnetInPedCollision(void);
	void SetPanelDamage(int32 component, ePanels panel, bool noFlyingComponents = false);
	void SetBumperDamage(int32 component, ePanels panel, bool noFlyingComponents = false);
	void SetDoorDamage(int32 component, eDoors door, bool noFlyingComponents = false);

	void TellHeliToGoToCoors(float x, float y, float z, uint8 speed);
	void TellPlaneToGoToCoors(float x, float y, float z, uint8 speed);
	void SetHeliOrientation(float orient) { m_fHeliOrientation = orient; }
	void ClearHeliOrientation(void) { m_fHeliOrientation = -1.0f; }

	void Fix(void);
	void SetComponentVisibility(RwFrame *frame, uint32 flags);
	void SetupModelNodes(void);
	void SetTaxiLight(bool light);
	bool GetAllWheelsOffGround(void);
	void HideAllComps(void);
	void ShowAllComps(void);
	void ReduceHornCounter(void);

	void PopBoot(void);
	void PopBootUsingPhysics(void);
	void CloseAllDoors(void);
	CPed *KnockPedOutCar(eWeaponType weapon, uint16 door, CPed *ped);

#ifdef COMPATIBLE_SAVES
	void Save_Impl(uint8*& buf);
	void Load_Impl(uint8*& buf);
#endif
	static const uint32 nSaveStructSize;

	static void SetAllTaxiLights(bool set);
};
#endif // rouz edit (Claude)

COMMON_EXTERN_C CVector vecHunterGunPos; // rouz edit (Claude): C linkage for the C script commands
COMMON_EXTERN_C bool bAllCarCheat; // rouz edit (Claude)
//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)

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
void Automobile_PlaceOnRoadProperly(CAutomobile *car);
CAutomobile *Automobile_New(int32 mi, uint8 createdBy); // rouz edit (Claude): in EntityDispatch.cpp
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CObject CObject; // rouz edit (Claude)
#endif // rouz edit (Claude)
CObject *Automobile_RemoveBonnetInPedCollision(CVehicle *car); // rouz edit (Claude)
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
