#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CCopPed CCopPed;
typedef struct CPed CPed;
#endif // rouz edit (Claude)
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
#ifdef __cplusplus
extern "C" {
#endif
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
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
class CCopPed : public CPed, public CCopPedData
{
public:
	CCopPed(eCopType copType, int32 modifier = 0) : CPed(PEDTYPE_COP) { m_entClass = ENTCLASS_COPPED; CopPed_Init(this, copType, modifier); }
	~CCopPed() { m_entClass = ENTCLASS_COPPED; CopPed_Destroy(this); }

	void ClearPursuit(void) { CopPed_ClearPursuit(this); }
	void ProcessControl_Impl(void) { CopPed_ProcessControl(this); }
	void SetArrestPlayer(CPed *player) { CopPed_SetArrestPlayer(this, player); }
	void SetPursuit(bool ignoreCopLimit) { CopPed_SetPursuit(this, ignoreCopLimit); }
	void ArrestPlayer(void) { CopPed_ArrestPlayer(this); }
	void ScanForCrimes(void) { CopPed_ScanForCrimes(this); }
	void CopAI(void) { CopPed_CopAI(this); }
	void ProcessHeliSwat(void) { CopPed_ProcessHeliSwat(this); }
	void ProcessStingerCop(void) { CopPed_ProcessStingerCop(this); }
};
#endif
//- rouz edit (Claude)

VALIDATE_SIZE(CCopPed, 0x62C);

//+ rouz edit (Claude)
// C entry points into CCopPed
#ifdef __cplusplus
extern "C" {
#endif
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
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
