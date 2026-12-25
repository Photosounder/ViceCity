//+ rouz edit (ChatGPT)
#pragma once
typedef struct CEntity CEntity;
typedef struct CPhysicalData CPhysicalData;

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
//- rouz edit (Claude)

#include "PhysicalGravity.h" // rouz edit (Claude)
float Physical_AirDensity(float z); // rouz edit (Claude): air density in kg/m^3 at a height in metres

//+ rouz edit (Claude)
// C entry point: speed of a point of a physical entity, given as its offset from the centre
void Physical_GetSpeedAt(CEntity *physical, const CVector *offset, CVector *out);
CPhysicalData *Physical_GetData(CEntity *physical);
void Physical_AddEntityToMovingList(CEntity *physical);
//- rouz edit (Claude)
//- rouz edit (ChatGPT)
