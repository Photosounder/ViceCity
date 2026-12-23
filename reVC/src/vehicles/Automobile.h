//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#pragma once
typedef struct CVehicle CVehicle;
typedef struct CAutomobile CAutomobile;

#include "Vehicle.h"
#include "DamageManager.h"
#include "Door.h"
#include "Skidmarks.h"

#include "WheelIndices.h"
#include "AutomobileData.h"

//+ rouz edit (Claude): CAutomobile logic lives in Automobile.c, the class only forwards to it
#include "Timer.h"

// The AutomobileLogic.h helpers the forwarders use, declared here since that header brings in PedData.h
typedef struct CAutomobileStruct CAutomobileStruct;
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
//- rouz edit (Claude)

//+ rouz edit (Claude)
// C entry point: a new automobile in the vehicle pool, constructed with the given model and creator, as a vehicle pointer
CVehicle *Automobile_CreateInPool(uint16 model, uint8 createdBy);
CDamageManager *Automobile_GetDamage(CVehicle *car);
void Automobile_Construct(CAutomobile *car, int32 model, int32 createdBy);
void Automobile_Destruct(CAutomobile *car);
CVehicle *Automobile_AsVehicle(CAutomobile *car);
void Automobile_PlaceOnRoadProperly(CVehicle *car); // rouz edit (Claude)
CAutomobile *Automobile_New(int32 mi, uint8 createdBy); // rouz edit (Claude): in EntityDispatch.c
typedef struct CObject CObject; // rouz edit (Claude)
CObject *Automobile_RemoveBonnetInPedCollision(CVehicle *car); // rouz edit (Claude)
CObject *Automobile_SpawnFlyingComponent(CVehicle *veh, int32 component, uint32 type); // rouz edit (Claude)
//- rouz edit (Claude)

COMMON_EXTERN_C CVector vecHunterGunPos; // rouz edit (Claude): C linkage for the C script commands
COMMON_EXTERN_C bool bAllCarCheat; // rouz edit (Claude)
//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)
