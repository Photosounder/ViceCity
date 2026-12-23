#pragma once
//+ rouz edit (Claude)
// Formerly C++ classes with std::vector and virtual functions, now C structs used by PedAttractor.c, the attractor kind is a type field
#include "common.h"

#include "2dEffect.h"
#include "Ped.h"
#include "PedAttractorTypes.h"

#define NUM_ATTRACTORS_FOR_ICECREAM_VAN 4

typedef struct CPedAttractor CPedAttractor;
typedef struct CPedAttractorManager CPedAttractorManager;
typedef struct CVehicle CVehicle;

// A growable array of pointers, in place of std::vector
typedef struct PedAttractorPtrVec {
	void **data;
	int32 size;
	int32 cap;
} PedAttractorPtrVec;

typedef struct CVehicleToEffect {
	CVehicle *m_pVehicle;
	C2dEffect m_effects[NUM_ATTRACTORS_FOR_ICECREAM_VAN];
} CVehicleToEffect;

struct CPedAttractor {
	ePedAttractorType type;
	C2dEffect *p2dEffect;
	PedAttractorPtrVec vApproachingQueue;	// CPed pointers
	PedAttractorPtrVec vWaitingQueue;	// CPed pointers
	int32 m_nMaxPedsInAttractor;
	float m_fQueueDistance;
	float m_fTimeInWaitQueue;
	float m_fTimeInApproachingQueue;
	float m_fDistanceToUseAttractor;
	float m_fAcceptableHeading;
	float m_fMaxPositionDisplacement;
	float m_fMaxHeadingDisplacement;
	CVector vecEffectPos;
	CVector vecQueueDir;
	CVector vecUseDir;
};

struct CPedAttractorManager {
	PedAttractorPtrVec vAtmAttractors;
	PedAttractorPtrVec vSeatAttractors;
	PedAttractorPtrVec vStopAttractors;
	PedAttractorPtrVec vPizzaAttractors;
	PedAttractorPtrVec vShelterAttractors;
	PedAttractorPtrVec vIceCreamAttractors;
	CVehicleToEffect *vVehicleToEffect;
	int32 numVehicleToEffect;
	int32 capVehicleToEffect;
};

CPedAttractorManager *GetPedAttractorManager(void);
// The manager's functions, all acting on the single manager
bool PedAttractorManager_HasEmptySlot(const C2dEffect *effect);
bool PedAttractorManager_IsApproachable(C2dEffect *effect, const CMatrix *matrix, int32 unused, CPed *ped);
bool PedAttractorManager_RegisterPedWithAttractor(CPed *ped, C2dEffect *effect, const CMatrix *matrix); // returns whether it registered
CPedAttractor *PedAttractorManager_RegisterPedWithAttractorP(CPed *ped, C2dEffect *effect, const CMatrix *matrix);
const C2dEffect *PedAttractorManager_GetEffectForIceCreamVan(CVehicle *vehicle, const CVector *pos);
bool PedAttractorManager_DeRegisterPed(CPed *ped, CPedAttractor *attractor);
bool PedAttractorManager_BroadcastArrival(CPed *ped, CPedAttractor *attractor);
bool PedAttractorManager_BroadcastDeparture(CPed *ped, CPedAttractor *attractor);
bool PedAttractorManager_IsInQueue(CPed *ped, CPedAttractor *attractor);
bool PedAttractorManager_IsAtHeadOfQueue(CPed *ped, CPedAttractor *attractor);
CVehicle *PedAttractorManager_GetIceCreamVanForEffect(C2dEffect *effect);
void PedAttractorManager_RemoveIceCreamVanEffects(C2dEffect *effect);
float PedAttractor_GetHeadOfQueueWaitTime(CPedAttractor *attractor);
//- rouz edit (Claude)
