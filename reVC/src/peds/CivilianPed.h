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
void CivilianPed_Init(CPed *ped, int32 pedtype, uint32 mi);
void CivilianPed_ProcessControl(CPed *ped);
void CivilianPed_ConstructInSlot(void *slot, int32 pedType, uint32 mi); // rouz edit (Claude): in EntityDispatch.c

//- rouz edit (Claude)
//VALIDATE_SIZE(CCivilianPed, 0x53C);
