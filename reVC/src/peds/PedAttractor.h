#pragma once
//+ rouz edit (Claude)
// Formerly C++ classes with std::vector and virtual functions, now C structs used by PedAttractor.c, the attractor kind is a type field
#include "common.h"

#include "2dEffect.h"
#include "Ped.h"
#include "PedAttractorTypes.h"

#define NUM_ATTRACTORS_FOR_ICECREAM_VAN 4

#ifndef __cplusplus
typedef struct CPedAttractor CPedAttractor;
typedef struct CPedAttractorManager CPedAttractorManager;
typedef struct CVehicle CVehicle;
#endif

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
#ifdef __cplusplus
	C2dEffect *GetEffect() const { return p2dEffect; }
	const CVector &GetEffectPos() const { return vecEffectPos; }
	int32 GetMaxPedsInAttractor() const { return m_nMaxPedsInAttractor; }
	float GetDistanceToCountSeekDone() const { return m_fDistanceToUseAttractor; }
	float GetAcceptableHeading() const { return m_fAcceptableHeading; }
	int32 GetNoOfRegisteredPeds() const { return vWaitingQueue.size + vApproachingQueue.size; }
	int32 ComputeFreeSlot() const { return vWaitingQueue.size; }
	float GetHeadOfQueueWaitTime();
#endif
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
#ifdef __cplusplus
	bool BroadcastArrival(CPed *pPed, CPedAttractor *pAttractor);
	bool BroadcastDeparture(CPed *pPed, CPedAttractor *pAttractor);
	bool DeRegisterPed(CPed *pPed, CPedAttractor *pAttractor);
	bool IsInQueue(CPed *pPed, CPedAttractor *pAttractor);
	bool IsAtHeadOfQueue(CPed *pPed, CPedAttractor *pAttractor);
	bool HasEmptySlot(const C2dEffect *pEffect);
	bool IsApproachable(C2dEffect *pEffect, const CMatrix &matrix, int32 unused, CPed *pPed);
	CPedAttractor *RegisterPedWithAttractor(CPed *pPed, C2dEffect *pEffect, const CMatrix &matrix);
	const C2dEffect *GetEffectForIceCreamVan(CVehicle *pVehicle, const CVector &pos);
	CVehicle *GetIceCreamVanForEffect(C2dEffect *pEffect);
	void RemoveIceCreamVanEffects(C2dEffect *pEffect);
#endif
};

#ifdef __cplusplus
extern "C" {
#endif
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
#ifdef __cplusplus
}

// The C++ member functions forward to the C ones
inline float CPedAttractor::GetHeadOfQueueWaitTime() { return PedAttractor_GetHeadOfQueueWaitTime(this); }
inline bool CPedAttractorManager::BroadcastArrival(CPed *pPed, CPedAttractor *pAttractor) { return PedAttractorManager_BroadcastArrival(pPed, pAttractor); }
inline bool CPedAttractorManager::BroadcastDeparture(CPed *pPed, CPedAttractor *pAttractor) { return PedAttractorManager_BroadcastDeparture(pPed, pAttractor); }
inline bool CPedAttractorManager::DeRegisterPed(CPed *pPed, CPedAttractor *pAttractor) { return PedAttractorManager_DeRegisterPed(pPed, pAttractor); }
inline bool CPedAttractorManager::IsInQueue(CPed *pPed, CPedAttractor *pAttractor) { return PedAttractorManager_IsInQueue(pPed, pAttractor); }
inline bool CPedAttractorManager::IsAtHeadOfQueue(CPed *pPed, CPedAttractor *pAttractor) { return PedAttractorManager_IsAtHeadOfQueue(pPed, pAttractor); }
inline bool CPedAttractorManager::HasEmptySlot(const C2dEffect *pEffect) { return PedAttractorManager_HasEmptySlot(pEffect); }
inline bool CPedAttractorManager::IsApproachable(C2dEffect *pEffect, const CMatrix &matrix, int32 unused, CPed *pPed) { return PedAttractorManager_IsApproachable(pEffect, &matrix, unused, pPed); }
inline CPedAttractor *CPedAttractorManager::RegisterPedWithAttractor(CPed *pPed, C2dEffect *pEffect, const CMatrix &matrix) { return PedAttractorManager_RegisterPedWithAttractorP(pPed, pEffect, &matrix); }
inline const C2dEffect *CPedAttractorManager::GetEffectForIceCreamVan(CVehicle *pVehicle, const CVector &pos) { return PedAttractorManager_GetEffectForIceCreamVan(pVehicle, &pos); }
inline CVehicle *CPedAttractorManager::GetIceCreamVanForEffect(C2dEffect *pEffect) { return PedAttractorManager_GetIceCreamVanForEffect(pEffect); }
inline void CPedAttractorManager::RemoveIceCreamVanEffects(C2dEffect *pEffect) { PedAttractorManager_RemoveIceCreamVanEffects(pEffect); }
#endif
//- rouz edit (Claude)
