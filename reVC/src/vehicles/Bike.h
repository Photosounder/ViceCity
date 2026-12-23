//+ rouz edit (ChatGPT)
#pragma once

#include "Vehicle.h"
#include "Skidmarks.h"
#include "AnimManager.h"

#include "BikeNodes.h"
#include "BikeData.h"

#include "WheelIndices.h"

enum {
	BIKESUSP_F1,
	BIKESUSP_F2,
	BIKESUSP_R1,
	BIKESUSP_R2,
};

//+ rouz edit (Claude): CBike logic lives in Bike.c, the class only forwards to it
typedef struct CBike CBike;

extern const uint32 Bike_nSaveStructSize;
extern float fBikeBurstForceMult;
extern float fBikeBurstFallSpeed;
extern float fBikeBurstFallSpeedPlayer;

bool Bike_IsComponentPresent(const CBikeData *self, int component);
void Bike_RemoveRefsToVehicle(CBikeData *self, const CEntity *ent);
void Bike_Init(CVehicle *veh, int32 id);
void Bike_SetModelIndex(CVehicle *veh, uint32 id);
void Bike_ProcessControl(CVehicle *veh);
void Bike_Teleport(CVehicle *veh, const CVector *pos);
void Bike_PreRender(CVehicle *veh);
void Bike_Render(CVehicle *veh);
int32 Bike_ProcessEntityCollision(CVehicle *veh, CEntity *ent, CColPoint *colpoints);
void Bike_ProcessControlInputs(CVehicle *veh, uint8 pad);
void Bike_ProcessBuoyancy(CVehicle *veh);
void Bike_DoDriveByShootings(CVehicle *veh);
void Bike_VehicleDamage(CVehicle *veh);
void Bike_AddDamagedVehicleParticles(CVehicle *veh);
int32 Bike_AddWheelDirtAndWater(CVehicle *veh, CColPoint *colpoint, uint32 belowEffectSpeed);
void Bike_GetComponentWorldPosition(CVehicle *veh, int32 component, CVector *pos);
void Bike_SetComponentRotation(CVehicle *veh, int32 component, CVector rotation);
void Bike_BlowUpCar(CVehicle *veh, CEntity *culprit);
bool Bike_SetUpWheelColModel(CVehicle *veh, CColModel *colModel);
void Bike_BurstTyre(CVehicle *veh, uint8 wheel, bool applyForces);
bool Bike_IsRoomForPedToLeaveCar(CVehicle *veh, uint32 component, CVector *doorOffset);
float Bike_GetHeightAboveRoad(CVehicle *veh);
void Bike_PlayCarHorn(CVehicle *veh);
void Bike_KnockOffRider(CVehicle *veh, int32 weapon, uint8 direction, CPed *ped, bool bGetBackOn);
void Bike_PlayHornIfNecessary(CVehicle *veh);
void Bike_ResetSuspensionOf(CVehicle *veh);
void Bike_SetupSuspensionLines(CVehicle *veh);
void Bike_CalculateLeanMatrixOf(CVehicle *veh);
void Bike_GetCorrectedWorldDoorPositionOf(CVehicle *veh, CVector *pos, CVector p1, CVector p2);
void Bike_Fix(CVehicle *veh);
void Bike_SetupModelNodes(CVehicle *veh);
void Bike_ReduceHornCounter(CVehicle *veh);
#ifdef COMPATIBLE_SAVES
void Bike_Save(CVehicle *veh, uint8 **buf);
void Bike_Load(CVehicle *veh, uint8 **buf);
#endif
//- rouz edit (Claude)

//- rouz edit (ChatGPT)
