#pragma once
typedef struct CCopPed CCopPed;
typedef struct CPed CPed;
#include "Ped.h"

//+ rouz edit (Claude)
// The cop ped's own members, after those of CPed
typedef struct CCopPedData {
	CVehicle* m_nRoadblockVeh;
	float m_fDistanceToTarget;
	bool m_bIsInPursuit;
	bool m_bIsDisabledCop;
	int8 field_5FE;
	bool m_bBeatingSuspect;
	bool m_bStopAndShootDisabledZone;
	bool m_bDragsPlayerFromCar;
	bool m_bZoneDisabled;
	float m_fAbseilPos;
	eCopType m_nCopType;
	bool m_bThrowsSpikeTrap;
	CEntity *m_pRopeEntity;	// CHeli or 1
	uintptr m_nRopeID;
	uint32 m_nHassleTimer;
	uint32 field_61C;
	struct CStinger *m_pStinger;
	int32 field_624;
	int8 field_628;
} CCopPedData;

// CCopPed's implementation, in CopPed.c
void CopPed_Init(CPed *ped, int32 copType, int32 modifier);
void CopPed_Destroy(CPed *ped);
void CopPed_ClearPursuit(CPed *ped);
void CopPed_ProcessControl(CPed *ped);
void CopPed_SetArrestPlayer(CPed *ped, CPed *player);
void CopPed_SetPursuit(CPed *ped, bool ignoreCopLimit);
void CopPed_ArrestPlayer(CPed *ped);
void CopPed_ScanForCrimes(CPed *ped);
void CopPed_CopAI(CPed *ped);
void CopPed_ProcessHeliSwat(CPed *ped);
void CopPed_ProcessStingerCop(CPed *ped);

//- rouz edit (Claude)

VALIDATE_SIZE(CCopPed, 0x62C);

//+ rouz edit (Claude)
// C entry points into CCopPed
CPed *CopPed_AsPed(CCopPed *cop);
void CopPed_SetIsInPursuit(CCopPed *cop, bool inPursuit);
void CopPed_SetThrowsSpikeTrap(CCopPed *cop, bool throws); // rouz edit (Claude)
CCopPed *CopPed_CreateInPool(int32 copType);
void CopPed_DestroyInPool(CCopPed *cop);
void CopPed_Construct(CCopPed *cop, int32 copType);
void CopPed_SetDisabled(CCopPed *cop, bool disabled);
CVehicle **CopPed_GetRoadblockVehPtr(CCopPed *cop);
void CopPed_SetRope(CCopPed *cop, CEntity *ropeEntity);
void CopPed_SetRopeID(CCopPed *cop, uintptr_t id);
//- rouz edit (Claude)
