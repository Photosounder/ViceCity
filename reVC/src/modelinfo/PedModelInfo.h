//+ rouz edit (ChatGPT)
#pragma once

#include "ClumpModelInfo.h"
#include "ColModel.h"
#include "PedType.h"

#include "PedNode.h"

//+ rouz edit (Claude)
// A whole CPedModelInfo as C sees it, asserted in ModelInfo.cpp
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
#ifdef __cplusplus
extern "C" {
#endif
extern RwObjectNameIdAssocation PedModelInfo_pPedIds[PED_NODE_MAX];
void PedModelInfo_Destruct(PedModelInfoC *self);
void PedModelInfo_DeleteRwObject(PedModelInfoC *self);
void PedModelInfo_SetClump(PedModelInfoC *self, RpClump *clump);
void PedModelInfo_CreateHitColModelSkinned(PedModelInfoC *self, RpClump *clump);
CColModel *PedModelInfo_AnimatePedColModelSkinned(PedModelInfoC *self, RpClump *clump);
CColModel *PedModelInfo_AnimatePedColModelSkinnedWorld(PedModelInfoC *self, RpClump *clump);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude)
class CPedModelInfo : public CClumpModelInfo
{
public:
	uint32 m_animGroup;
	ePedType m_pedType;
	ePedStats m_pedStatType;
	uint32 m_carsCanDrive;
	CColModel *m_hitColModel;
	int8 radio1, radio2;

	CPedModelInfo(void) : CClumpModelInfo(MITYPE_PED) { m_hitColModel = nil; }
	//+ rouz edit (Claude): the bodies are in PedModelInfo.c, m_pPedIds is PedModelInfo_pPedIds
	PedModelInfoC *AsC(void) { return (PedModelInfoC *)(void *)this; }
	~CPedModelInfo(void) { PedModelInfo_Destruct(AsC()); }
	void DeleteRwObject_Impl(void) { PedModelInfo_DeleteRwObject(AsC()); }
	void SetClump_Impl(RpClump *clump) { PedModelInfo_SetClump(AsC(), clump); }

	void CreateHitColModelSkinned(RpClump *clump) { PedModelInfo_CreateHitColModelSkinned(AsC(), clump); }
	CColModel *GetHitColModel(void) { return m_hitColModel; }
	CColModel *AnimatePedColModelSkinned(RpClump *clump) { return PedModelInfo_AnimatePedColModelSkinned(AsC(), clump); }
	CColModel *AnimatePedColModelSkinnedWorld(RpClump *clump) { return PedModelInfo_AnimatePedColModelSkinnedWorld(AsC(), clump); }
	//- rouz edit (Claude)
};
static_assert(sizeof(CPedModelInfo) == sizeof(PedModelInfoC), "PedModelInfoC differs from CPedModelInfo"); // rouz edit (Claude)
static_assert(offsetof(PedModelInfoC, m_animGroup) == offsetof(CPedModelInfo, m_animGroup) && offsetof(PedModelInfoC, m_hitColModel) == offsetof(CPedModelInfo, m_hitColModel) && offsetof(PedModelInfoC, radio2) == offsetof(CPedModelInfo, radio2), "PedModelInfoC differs from CPedModelInfo"); // rouz edit (Claude)
#endif // rouz edit (Claude)
//- rouz edit (ChatGPT)
