#pragma once

#include "Object.h"

//+ rouz edit (Claude)
// The segment and stinger functions, in Stinger.c
typedef struct CStinger CStinger;
extern uint32 NumOfStingerSegments;
void StingerSegment_Init(CEntity *self);
void StingerSegment_Destruct(CEntity *self);
void StingerSegment_Construct(void *slot);
void Stinger_Construct(struct CStinger *stinger);
void Stinger_Init(struct CStinger *stinger, CEntity *ped);
void Stinger_Remove(struct CStinger *stinger);
void Stinger_Deploy(struct CStinger *stinger, CEntity *ped);
void Stinger_CheckForBurstTyres(struct CStinger *stinger);
void Stinger_Process(struct CStinger *stinger);
//- rouz edit (Claude)

#define NUM_STINGER_SEGMENTS (12)

enum {
	STINGERSTATE_NONE = 0,
	STINGERSTATE_DEPLOYING,
	STINGERSTATE_DEPLOYED,
	STINGERSTATE_UNDEPLOYING,
	STINGERSTATE_REMOVE,
};

//+ rouz edit (Claude): plain data shared with C, the methods forward to Stinger.c
struct CStinger
{
	bool bIsDeployed;
	uint32 m_nTimeOfDeploy;
	CVector m_vPos;
	float m_fMax_Z;
	float m_fMin_Z;
	CVector2D m_vPositions[60];
	CEntity *pSpikes[NUM_STINGER_SEGMENTS];
	CEntity *pOwner;
	uint8 m_nSpikeState;
};
//- rouz edit (Claude)