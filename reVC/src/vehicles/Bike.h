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
#ifdef __cplusplus
class CBike;
#else
typedef struct CBike CBike;
#endif

#ifdef __cplusplus
extern "C" {
#endif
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
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude)
class CBike : public CVehicle, public CBikeData
{
public:
	//+ rouz edit (Claude): forwarders to Bike.c
	CBike(int32 id, uint8 CreatedBy) : CVehicle(CreatedBy) { m_entClass = ENTCLASS_BIKE; Bike_Init(this, id); }

	// from CEntity
	void SetModelIndex_Impl(uint32 id) { Bike_SetModelIndex(this, id); }
	void ProcessControl_Impl(void) { Bike_ProcessControl(this); }
	void Teleport_Impl(CVector v) { Bike_Teleport(this, &v); }
	void PreRender_Impl(void) { Bike_PreRender(this); }
	void Render_Impl(void) { Bike_Render(this); }

	// from CPhysical
	int32 ProcessEntityCollision_Impl(CEntity *ent, CColPoint *colpoints) { return Bike_ProcessEntityCollision(this, ent, colpoints); }

	// from CVehicle
	void ProcessControlInputs_Impl(uint8 pad) { Bike_ProcessControlInputs(this, pad); }
	void GetComponentWorldPosition_Impl(int32 component, CVector &pos) { Bike_GetComponentWorldPosition(this, component, &pos); }
	bool IsComponentPresent_Impl(int32 component) { return Bike_IsComponentPresent(this, component); }
	void SetComponentRotation_Impl(int32 component, CVector rotation) { Bike_SetComponentRotation(this, component, rotation); }
	bool IsDoorReady_Impl(eDoors door) { return true; }
	bool IsDoorFullyOpen_Impl(eDoors door) { return false; }
	bool IsDoorClosed_Impl(eDoors door) { return false; }
	bool IsDoorMissing_Impl(eDoors door) { return true; }
	void RemoveRefsToVehicle_Impl(CEntity *ent) { Bike_RemoveRefsToVehicle(this, ent); }
	void BlowUpCar_Impl(CEntity *ent) { Bike_BlowUpCar(this, ent); }
	bool SetUpWheelColModel_Impl(CColModel *colModel) { return Bike_SetUpWheelColModel(this, colModel); }
	void BurstTyre_Impl(uint8 tyre, bool applyForces) { Bike_BurstTyre(this, tyre, applyForces); }
	bool IsRoomForPedToLeaveCar_Impl(uint32 component, CVector *doorOffset) { return Bike_IsRoomForPedToLeaveCar(this, component, doorOffset); }
	float GetHeightAboveRoad_Impl(void) { return Bike_GetHeightAboveRoad(this); }
	void PlayCarHorn_Impl(void) { Bike_PlayCarHorn(this); }

	void KnockOffRider(eWeaponType weapon, uint8 direction, CPed *ped, bool bGetBackOn) { Bike_KnockOffRider(this, weapon, direction, ped, bGetBackOn); }
	void VehicleDamage(void) { Bike_VehicleDamage(this); }
	void ProcessBuoyancy(void) { Bike_ProcessBuoyancy(this); }
	void DoDriveByShootings(void) { Bike_DoDriveByShootings(this); }
	void AddDamagedVehicleParticles(void) { Bike_AddDamagedVehicleParticles(this); }
	int32 AddWheelDirtAndWater(CColPoint *colpoint, uint32 belowEffectSpeed) { return Bike_AddWheelDirtAndWater(this, colpoint, belowEffectSpeed); }
	void PlayHornIfNecessary(void) { Bike_PlayHornIfNecessary(this); }
	void ResetSuspension(void) { Bike_ResetSuspensionOf(this); }
	void SetupSuspensionLines(void) { Bike_SetupSuspensionLines(this); }
	void CalculateLeanMatrix(void) { Bike_CalculateLeanMatrixOf(this); }
	void GetCorrectedWorldDoorPosition(CVector &pos, CVector p1, CVector p2) { Bike_GetCorrectedWorldDoorPositionOf(this, &pos, p1, p2); }

	void Fix(void) { Bike_Fix(this); }
	void SetupModelNodes(void) { Bike_SetupModelNodes(this); }
	void ReduceHornCounter(void) { Bike_ReduceHornCounter(this); }

#ifdef COMPATIBLE_SAVES
	void Save_Impl(uint8*& buf) { Bike_Save(this, &buf); }
	void Load_Impl(uint8*& buf) { Bike_Load(this, &buf); }
#endif
	//- rouz edit (Claude)
};

// These functions and function names are made up

inline int8 GetBikeDoorFlag(int32 carnode) {
	switch (carnode) {
	case CAR_DOOR_RR:
	case CAR_DOOR_LR:
		return CAR_DOOR_FLAG_RR | CAR_DOOR_FLAG_LR;
	case CAR_DOOR_RF:
	case CAR_DOOR_LF:
		return CAR_DOOR_FLAG_RF | CAR_DOOR_FLAG_LF;
	default:
		return CAR_DOOR_FLAG_UNKNOWN;
	}
}

// for m_nGettingOutFlags
inline int8 GetBikeDoorFlagInclJumpInFromFront(int32 carnode) {
	switch (carnode) {
		case CAR_DOOR_RR:
		case CAR_DOOR_LR:
			return CAR_DOOR_FLAG_RR | CAR_DOOR_FLAG_LR;
		case CAR_DOOR_RF:
		case CAR_DOOR_LF:
		case CAR_WINDSCREEN:
			return CAR_DOOR_FLAG_RF | CAR_DOOR_FLAG_LF;
		default:
			return CAR_DOOR_FLAG_UNKNOWN;
	}
}
#endif // rouz edit (Claude)
//- rouz edit (ChatGPT)
