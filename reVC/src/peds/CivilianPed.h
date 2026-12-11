#pragma once

#include "Ped.h"
#include "2dEffect.h" // rouz edit (Claude)
#include "PedAttractor.h" // rouz edit (Claude)

//+ rouz edit (Claude)
// The civilian ped's own members, after those of CPed
typedef struct CCivilianPedData {
	bool m_bLookForVacantCars;
	uint32 m_nLookForVacantCarsCounter;
	bool m_bStealCarEvenIfThereIsSomeoneInIt; // unused
	bool m_bJustStoleACar;
	uint32 m_nStealWishList[16];
	bool m_bAttractorUnk;
	int32 m_nAttractorCycleState;
} CCivilianPedData;

// CCivilianPed's implementation, in CivilianPed.c
#ifdef __cplusplus
extern "C" {
#endif
void CivilianPed_Init(CPed *ped, int32 pedtype, uint32 mi);
void CivilianPed_ProcessControl(CPed *ped);
void CivilianPed_ConstructInSlot(void *slot, int32 pedType, uint32 mi); // rouz edit (Claude): in EntityDispatch.cpp
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
class CCivilianPed : public CPed, public CCivilianPedData
{
public:
	CCivilianPed(ePedType pedtype, uint32 mi) : CPed(pedtype) { m_entClass = ENTCLASS_CIVILIANPED; CivilianPed_Init(this, pedtype, mi); }
	~CCivilianPed(void) { m_entClass = ENTCLASS_CIVILIANPED; }
	void ProcessControl_Impl(void) { CivilianPed_ProcessControl(this); }
};
#endif
//- rouz edit (Claude)
//VALIDATE_SIZE(CCivilianPed, 0x53C);
