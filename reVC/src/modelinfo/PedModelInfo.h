//+ rouz edit (ChatGPT)
#pragma once

#include "ClumpModelInfo.h"
#include "ColModel.h"
#include "PedType.h"

#include "PedNode.h"

//+ rouz edit (Claude)
// A whole CPedModelInfo as C sees it
typedef struct PedModelInfoC {
	ClumpModelInfoC clump;
	uint32 m_animGroup;
	ePedType m_pedType;
	ePedStats m_pedStatType;
	uint32 m_carsCanDrive;
	CColModel *m_hitColModel;
	int8 radio1, radio2;
} PedModelInfoC;

// The class's functions, in PedModelInfo.c
extern RwObjectNameIdAssocation PedModelInfo_pPedIds[PED_NODE_MAX];
void PedModelInfo_Destruct(PedModelInfoC *self);
void PedModelInfo_DeleteRwObject(PedModelInfoC *self);
void PedModelInfo_SetClump(PedModelInfoC *self, RpClump *clump);
void PedModelInfo_CreateHitColModelSkinned(PedModelInfoC *self, RpClump *clump);
CColModel *PedModelInfo_AnimatePedColModelSkinned(PedModelInfoC *self, RpClump *clump);
CColModel *PedModelInfo_AnimatePedColModelSkinnedWorld(PedModelInfoC *self, RpClump *clump);
//- rouz edit (Claude)

//- rouz edit (ChatGPT)
