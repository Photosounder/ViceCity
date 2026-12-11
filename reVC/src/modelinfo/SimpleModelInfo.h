#pragma once

#include "BaseModelInfo.h"

//+ rouz edit (Claude)
#ifdef __cplusplus
#define SIMPLEMODELINFO_ATOMIC_TYPE RpAtomic
#else
#define SIMPLEMODELINFO_ATOMIC_TYPE void
#endif

// Plain data of CSimpleModelInfo after its CBaseModelInfo part, the C++ class inherits it
typedef struct CSimpleModelInfoData {
	// atomics[2] is often a pointer to the non-LOD modelinfo
	SIMPLEMODELINFO_ATOMIC_TYPE *m_atomics[3];
	// m_lodDistances[2] holds the near distance for LODs
	float  m_lodDistances[3];
	uint8_t  m_numAtomics;
	uint8_t  m_alpha;
	uint16_t m_firstDamaged   : 2; // 0: no damage model
	                         // 1: 1 and 2 are damage models
	                         // 2: 2 is damage model
	uint16_t  m_wetRoadReflection    : 1;
	uint16_t  m_isDamaged     : 1;

	uint16_t  m_isBigBuilding : 1;
	uint16_t  m_noFade        : 1;
	uint16_t  m_drawLast      : 1;
	uint16_t  m_additive      : 1;

	uint16_t  m_isSubway      : 1;
	uint16_t  m_ignoreLight   : 1;
	uint16_t  m_noZwrite      : 1;
	uint16_t  m_noShadows     : 1;

	uint16_t  m_ignoreDrawDist   : 1;
	uint16_t  m_isCodeGlass      : 1;
	uint16_t  m_isArtistGlass    : 1;
} CSimpleModelInfoData;

// A whole CSimpleModelInfo as C sees it (model infos have no vtable), asserted in ModelInfo.cpp
typedef struct SimpleModelInfoC {
	CBaseModelInfoData base;
	CSimpleModelInfoData simple;
} SimpleModelInfoC;

// C entry points: the simple model data of a model info pointer, and the class's functions (SimpleModelInfo.c)
#ifdef __cplusplus
extern "C" {
#endif
CSimpleModelInfoData *SimpleModelInfo_GetData(void *model);
void SimpleModelInfo_DeleteRwObject(SimpleModelInfoC *self);
void *SimpleModelInfo_CreateInstance(SimpleModelInfoC *self);
void *SimpleModelInfo_CreateInstanceMatrix(SimpleModelInfoC *self, RwMatrix *matrix);
void SimpleModelInfo_Init(SimpleModelInfoC *self);
void SimpleModelInfo_SetAtomic(SimpleModelInfoC *self, int n, RpAtomic *atomic);
RpAtomic *SimpleModelInfo_GetAtomicFromDistance(SimpleModelInfoC *self, float dist);
int SimpleModelInfo_GetAnimFileIndex(SimpleModelInfoC *self);
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
class CSimpleModelInfo : public CBaseModelInfo, public CSimpleModelInfoData
{
public:
	CSimpleModelInfo(void) : CBaseModelInfo(MITYPE_SIMPLE) {}
	CSimpleModelInfo(ModelInfoType id) : CBaseModelInfo(id) {}
	~CSimpleModelInfo() {}
	//+ rouz edit (Claude): the bodies are in SimpleModelInfo.c
	SimpleModelInfoC *AsC(void) { return (SimpleModelInfoC *)(void *)this; }
	void DeleteRwObject_Impl(void) { SimpleModelInfo_DeleteRwObject(AsC()); }
	RwObject *CreateInstance_Impl(void) { return (RwObject *)SimpleModelInfo_CreateInstance(AsC()); }
	RwObject *CreateInstance_Impl(RwMatrix *matrix) { return (RwObject *)SimpleModelInfo_CreateInstanceMatrix(AsC(), matrix); }
	RwObject *GetRwObject_Impl(void) { return (RwObject*)m_atomics[0]; }

	void SetAtomic(int n, RpAtomic *atomic) { ModelInfo_SetAtomic(this, n, atomic); } // dispatches on m_type
	void SetAtomic_Impl(int n, RpAtomic *atomic) { SimpleModelInfo_SetAtomic(AsC(), n, atomic); }

	void Init(void) { SimpleModelInfo_Init(AsC()); }
	// Alpha fading is handled by SimpleModel_IncreaseAlpha
	RpAtomic *GetAtomicFromDistance(float dist) { return SimpleModelInfo_GetAtomicFromDistance(AsC(), dist); }
	//- rouz edit (Claude)



};
static_assert(sizeof(CSimpleModelInfo) == sizeof(SimpleModelInfoC), "SimpleModelInfoC differs from CSimpleModelInfo"); // rouz edit (Claude)
static_assert(offsetof(SimpleModelInfoC, simple) == sizeof(CBaseModelInfo), "SimpleModelInfoC differs from CSimpleModelInfo"); // rouz edit (Claude)
#endif
//- rouz edit (Claude)
//static_assert(sizeof(CSimpleModelInfo) == 0x4C, "CSimpleModelInfo: error");
