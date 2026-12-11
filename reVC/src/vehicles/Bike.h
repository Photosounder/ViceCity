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

#ifdef __cplusplus // rouz edit (Claude)
class CBike : public CVehicle, public CBikeData
{
public:

	CBike(int32 id, uint8 CreatedBy);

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
	bool IsDoorReady_Impl(eDoors door);
	bool IsDoorFullyOpen_Impl(eDoors door);
	bool IsDoorClosed_Impl(eDoors door);
	bool IsDoorMissing_Impl(eDoors door);
	void RemoveRefsToVehicle_Impl(CEntity *ent);
	void BlowUpCar_Impl(CEntity *ent);
	bool SetUpWheelColModel_Impl(CColModel *colModel);
	void BurstTyre_Impl(uint8 tyre, bool applyForces);
	bool IsRoomForPedToLeaveCar_Impl(uint32 component, CVector *doorOffset);
	float GetHeightAboveRoad_Impl(void);
	void PlayCarHorn_Impl(void);

	void KnockOffRider(eWeaponType weapon, uint8 direction, CPed *ped, bool bGetBackOn);
	void VehicleDamage(void);
	void ProcessBuoyancy(void);
	void DoDriveByShootings(void);
	void AddDamagedVehicleParticles(void);
	int32 AddWheelDirtAndWater(CColPoint *colpoint, uint32 belowEffectSpeed);
	void PlayHornIfNecessary(void);
	void ResetSuspension(void);
	void SetupSuspensionLines(void);
	void CalculateLeanMatrix(void);
	void GetCorrectedWorldDoorPosition(CVector &pos, CVector p1, CVector p2);

	void Fix(void);
	void SetupModelNodes(void);
	void ReduceHornCounter(void);

#ifdef COMPATIBLE_SAVES
	void Save_Impl(uint8*& buf);
	void Load_Impl(uint8*& buf);
#endif
	static const uint32 nSaveStructSize;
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
