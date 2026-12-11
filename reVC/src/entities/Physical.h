//+ rouz edit (ChatGPT)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CEntity CEntity;
typedef struct CPhysicalData CPhysicalData;
#endif // rouz edit (Claude)

#include "Lists.h"
#include "Timer.h"
#include "Entity.h"
#include "PhysicalData.h"
//+ rouz edit (Claude)
#include "PhysicalLayout.h"
#include "PhysicalForces.h"
#include "PhysicalRecords.h"
#include "PhysicalSectors.h"

// CPhysical's own implementations, in Physical.c
#ifdef __cplusplus
class CPhysical;
extern "C" {
#endif
void Physical_Construct(CEntity *physical);
void Physical_Destruct(CEntity *physical);
void Physical_AddImpl(CEntity *physical);
void Physical_RemoveImpl(CEntity *physical);
void Physical_RemoveAndAddImpl(CEntity *physical);
void Physical_AddToMovingListImpl(CEntity *physical);
void Physical_RemoveFromMovingListImpl(CEntity *physical);
void Physical_AddCollisionRecordImpl(CEntity *physical, CEntity *ent);
void Physical_PlacePhysicalRelativeToOtherPhysical(CEntity *other, CEntity *phys, const CVector *localPos);
void Physical_ResyncPedsCarriedByVehicle(CEntity *surface);
int32 Physical_ProcessEntityCollisionImpl(CEntity *physical, CEntity *ent, CColPoint *colpoints);
void Physical_ProcessControlImpl(CEntity *physical);
void Physical_ApplyGravityImpl(CEntity *physical);
void Physical_ApplyAirResistanceImpl(CEntity *physical);
int32 Physical_ProcessEntityCollisionDispatch(CEntity *physical, CEntity *ent, CColPoint *colpoints);
bool Physical_ProcessShiftSectorListImpl(CEntity *physical, CPtrList *lists);
bool Physical_CheckCollisionImpl(CEntity *physical);
bool Physical_CheckCollisionSimpleCarImpl(CEntity *physical);
void Physical_ProcessShiftImpl(CEntity *physical);
void Physical_ProcessCollisionImpl(CEntity *physical);
bool Physical_ProcessCollisionSectorListImpl(CEntity *physical, CPtrList *lists);
bool Physical_ProcessCollisionSectorListSimpleCarImpl(CEntity *physical, CPtrList *lists);
bool Physical_ApplyCollisionPair(CEntity *A, CEntity *B, CColPoint *colpoint, float *impulseA, float *impulseB);
void Physical_UnsetIsInSafePosition(CEntity *physical);
bool Physical_ApplyCollisionSurface(CEntity *physical, CColPoint *colpoint, float *impulse);
bool Physical_ApplyCollisionAltImpl(CEntity *physical, CEntity *B, CColPoint *colpoint, float *impulse, CVector *moveSpeed, CVector *turnSpeed);
bool Physical_ApplyFrictionPair(CEntity *A, CEntity *B, float adhesiveLimit, CColPoint *colpoint);
bool Physical_ApplyFrictionSurface(CEntity *physical, float adhesiveLimit, CColPoint *colpoint, CEntity *surface);
void Physical_SetDamagedPieceRecordImpl(CEntity *physical, uint16 piece, float impulse, CEntity *entity, float nx, float ny, float nz);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#define GRAVITY (0.008f)

#ifdef __cplusplus // rouz edit (Claude)
class CTreadable;

class CPhysical : public CEntity, public CPhysicalData
{
public:
	//+ rouz edit (Claude)
	// No vtable: these dispatch on m_entClass in EntityDispatch.cpp
	int32 ProcessEntityCollision(CEntity *ent, CColPoint *colpoints);
	//- rouz edit (Claude)

	CPhysical(void) { m_entClass = ENTCLASS_PHYSICAL; Physical_Construct(this); } // rouz edit (Claude)
	~CPhysical(void) { m_entClass = ENTCLASS_PHYSICAL; Physical_Destruct(this); } // rouz edit (Claude)

	// from CEntity
	//+ rouz edit (Claude)
	void Add_Impl(void) { Physical_AddImpl(this); }
	void Remove_Impl(void) { Physical_RemoveImpl(this); }
	CRect GetBoundRect_Impl(void) { return Physical_GetBoundRect(this, this); }
	//- rouz edit (Claude)
	void ProcessControl_Impl(void) { Physical_ProcessControlImpl(this); } // rouz edit (Claude)
	void ProcessShift_Impl(void) { Physical_ProcessShiftImpl(this); } // rouz edit (Claude)
	void ProcessCollision_Impl(void) { Physical_ProcessCollisionImpl(this); } // rouz edit (Claude)

	int32 ProcessEntityCollision_Impl(CEntity *ent, CColPoint *colpoints) { return Physical_ProcessEntityCollisionImpl(this, ent, colpoints); } // rouz edit (Claude)

	//+ rouz edit (Claude)
	void RemoveAndAdd(void) { Physical_RemoveAndAddImpl(this); }
	void AddToMovingList(void) { Physical_AddToMovingListImpl(this); }
	void RemoveFromMovingList(void) { Physical_RemoveFromMovingListImpl(this); }
	void SetDamagedPieceRecord(uint16 piece, float impulse, CEntity *entity, CVector dir) { Physical_SetDamagedPieceRecordImpl(this, piece, impulse, entity, dir.x, dir.y, dir.z); }
	//- rouz edit (Claude)
	void AddCollisionRecord(CEntity *ent) { Physical_AddCollisionRecordImpl(this, ent); } // rouz edit (Claude)
	bool GetHasCollidedWith(CEntity *ent) { return Physical_GetHasCollidedWith(this, this, ent); } // rouz edit (Claude)
	void RemoveRefsToEntity(CEntity *ent) { Physical_RemoveRefsToEntity(this, ent); } // rouz edit (Claude)
	static void PlacePhysicalRelativeToOtherPhysical(CPhysical *other, CPhysical *phys, CVector localPos) { Physical_PlacePhysicalRelativeToOtherPhysical(other, phys, &localPos); } // rouz edit (Claude)

	// get speed of point p relative to entity center
	CVector GetSpeed(const CVector &r) { VectorMath3 v = {r.x, r.y, r.z}; v = Physical_GetSpeed(this, v); return CVector(v.x, v.y, v.z); } // rouz edit (Claude)
	CVector GetSpeed(void) { return GetSpeed(CVector(0.0f, 0.0f, 0.0f)); }
	float GetMass(const CVector &pos, const CVector &dir) {
		return 1.0f / (CrossProduct(pos, dir).MagnitudeSqr()/m_fTurnMass +
		               1.0f/m_fMass);
	}
	float GetMassTweak(const CVector &pos, const CVector &dir, float t) {
		return 1.0f / (CrossProduct(pos, dir).MagnitudeSqr()/(m_fTurnMass*t) +
		               1.0f/(m_fMass*t));
	}
	void UnsetIsInSafePosition(void) {
		m_vecMoveSpeed *= -1.0f;
		m_vecTurnSpeed *= -1.0f;
		ApplyTurnSpeed();
		ApplyMoveSpeed();
		m_vecMoveSpeed *= -1.0f;
		m_vecTurnSpeed *= -1.0f;
		bIsInSafePosition = false;	
	}

	const CVector &GetMoveSpeed() { return m_vecMoveSpeed; }
	void SetMoveSpeed(float x, float y, float z) {
		m_vecMoveSpeed.x = x;
		m_vecMoveSpeed.y = y;
		m_vecMoveSpeed.z = z;
	}
	void SetMoveSpeed(const CVector& speed) {
		m_vecMoveSpeed = speed;
	}
	void AddToMoveSpeed(float x, float y, float z) {
		m_vecMoveSpeed.x += x;
		m_vecMoveSpeed.y += y;
		m_vecMoveSpeed.z += z;
	}
	void AddToMoveSpeed(const CVector& addition) {
		m_vecMoveSpeed += addition;
	}
	void AddToMoveSpeed(const CVector2D& addition) {
		m_vecMoveSpeed += CVector(addition.x, addition.y, 0.0f);
	}
	const CVector &GetTurnSpeed() { return m_vecTurnSpeed; }
	void SetTurnSpeed(float x, float y, float z) {
		m_vecTurnSpeed.x = x;
		m_vecTurnSpeed.y = y;
		m_vecTurnSpeed.z = z;
	}
	const CVector &GetCenterOfMass() { return m_vecCentreOfMass; }
	void SetCenterOfMass(float x, float y, float z) {
		m_vecCentreOfMass.x = x;
		m_vecCentreOfMass.y = y;
		m_vecCentreOfMass.z = z;
	}

	void ApplyMoveSpeed(void) { Physical_ApplyMoveSpeed(this, this, (*Timer_GetTimeStep())); } // rouz edit (Claude)
	void ApplyTurnSpeed(void) { Physical_ApplyTurnSpeed(this, this, (*Timer_GetTimeStep())); } // rouz edit (Claude)
	// Force actually means Impulse here
	void ApplyMoveForce(float jx, float jy, float jz) { Physical_ApplyMoveForce(this, jx, jy, jz); } // rouz edit (Claude)
	void ApplyMoveForce(const CVector &j) { ApplyMoveForce(j.x, j.y, j.z); }
	// j(x,y,z) is direction of force, p(x,y,z) is point relative to model center where force is applied
	void ApplyTurnForce(float jx, float jy, float jz, float px, float py, float pz) { Physical_ApplyTurnForce(this, this, jx, jy, jz, px, py, pz); } // rouz edit (Claude)
	// j is direction of force, p is point relative to model center where force is applied
	void ApplyTurnForce(const CVector &j, const CVector &p) { ApplyTurnForce(j.x, j.y, j.z, p.x, p.y, p.z); }
	void ApplyFrictionMoveForce(float jx, float jy, float jz) { Physical_ApplyFrictionMoveForce(this, jx, jy, jz); } // rouz edit (Claude)
	void ApplyFrictionMoveForce(const CVector &j) { ApplyFrictionMoveForce(j.x, j.y, j.z); }
	void ApplyFrictionTurnForce(float jx, float jy, float jz, float rx, float ry, float rz) { Physical_ApplyFrictionTurnForce(this, this, jx, jy, jz, rx, ry, rz); } // rouz edit (Claude)
	void ApplyFrictionTurnForce(const CVector &j, const CVector &p) { ApplyFrictionTurnForce(j.x, j.y, j.z, p.x, p.y, p.z); }
	// springRatio: 1.0 fully extended, 0.0 fully compressed
	//+ rouz edit (Claude)
	bool ApplySpringCollision(float springConst, CVector &springDir, CVector &point, float springRatio, float bias) {
		VectorMath3 dir = {springDir.x, springDir.y, springDir.z};
		VectorMath3 p = {point.x, point.y, point.z};
		Physical_ApplySpringCollision(this, this, (*Timer_GetTimeStep()), springConst, dir, p, springRatio, bias);
		return true;
	}
	bool ApplySpringCollisionAlt(float springConst, CVector &springDir, CVector &point, float springRatio, float bias, CColPoint &contact) {
		VectorMath3 dir = {springDir.x, springDir.y, springDir.z};
		VectorMath3 p = {point.x, point.y, point.z};
		Physical_ApplySpringCollisionAlt(this, this, (*Timer_GetTimeStep()), springConst, dir, p, springRatio, bias, &contact);
		return true;
	}
	// What exactly is speed?
	bool ApplySpringDampening(float damping, CVector &springDir, CVector &point, CVector &speed) {
		VectorMath3 dir = {springDir.x, springDir.y, springDir.z};
		VectorMath3 p = {point.x, point.y, point.z};
		VectorMath3 sp = {speed.x, speed.y, speed.z};
		Physical_ApplySpringDampening(this, this, (*Timer_GetTimeStep()), damping, dir, p, sp);
		return true;
	}
	void ApplyGravity(void) { Physical_ApplyGravityImpl(this); }
	void ApplyFriction(void) { Physical_ApplyFriction(this); }
	//- rouz edit (Claude)
	void ApplyAirResistance(void) { Physical_ApplyAirResistanceImpl(this); } // rouz edit (Claude)
	bool ApplyCollision(CPhysical *B, CColPoint &colpoint, float &impulseA, float &impulseB) { return Physical_ApplyCollisionPair(this, B, &colpoint, &impulseA, &impulseB); } // rouz edit (Claude)
	//+ rouz edit (Claude)
	bool ApplyCollision(CColPoint &colpoint, float &impulse) { return Physical_ApplyCollisionSurface(this, &colpoint, &impulse); }
	bool ApplyCollisionAlt(CEntity *B, CColPoint &colpoint, float &impulse, CVector &moveSpeed, CVector &turnSpeed) { return Physical_ApplyCollisionAltImpl(this, B, &colpoint, &impulse, &moveSpeed, &turnSpeed); }
	bool ApplyFriction(CPhysical *B, float adhesiveLimit, CColPoint &colpoint) { return Physical_ApplyFrictionPair(this, B, adhesiveLimit, &colpoint); }
	bool ApplyFriction(float adhesiveLimit, CColPoint &colpoint, CEntity *surface = nil) { return Physical_ApplyFrictionSurface(this, adhesiveLimit, &colpoint, surface); }
	//- rouz edit (Claude)

	bool ProcessShiftSectorList(CPtrList *ptrlists) { return Physical_ProcessShiftSectorListImpl(this, ptrlists); } // rouz edit (Claude)
	bool ProcessCollisionSectorList_SimpleCar(CPtrList *lists) { return Physical_ProcessCollisionSectorListSimpleCarImpl(this, lists); } // rouz edit (Claude)
	bool ProcessCollisionSectorList(CPtrList *lists) { return Physical_ProcessCollisionSectorListImpl(this, lists); } // rouz edit (Claude)
	bool CheckCollision(void) { return Physical_CheckCollisionImpl(this); } // rouz edit (Claude)
	bool CheckCollision_SimpleCar(void) { return Physical_CheckCollisionSimpleCarImpl(this); } // rouz edit (Claude)
};
#endif // rouz edit (Claude)

//+ rouz edit (Claude)
// C entry point: speed of a point of a physical entity, given as its offset from the centre
#ifdef __cplusplus
extern "C" {
#endif
void Physical_GetSpeedAt(CEntity *physical, const CVector *offset, CVector *out);
CPhysicalData *Physical_GetData(CEntity *physical);
void Physical_AddEntityToMovingList(CEntity *physical);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
//- rouz edit (ChatGPT)
