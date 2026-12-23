#pragma once

#include "BaseModelInfo.h"

//+ rouz edit (Claude)
#define SIMPLEMODELINFO_ATOMIC_TYPE void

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

// A whole CSimpleModelInfo as C sees it (model infos have no vtable)
typedef struct SimpleModelInfoC {
	CBaseModelInfoData base;
	CSimpleModelInfoData simple;
} SimpleModelInfoC;

// C entry points: the simple model data of a model info pointer, and the class's functions (SimpleModelInfo.c)
CSimpleModelInfoData *SimpleModelInfo_GetData(void *model);
void SimpleModelInfo_DeleteRwObject(SimpleModelInfoC *self);
void *SimpleModelInfo_CreateInstance(SimpleModelInfoC *self);
void *SimpleModelInfo_CreateInstanceMatrix(SimpleModelInfoC *self, RwMatrix *matrix);
void SimpleModelInfo_Init(SimpleModelInfoC *self);
void SimpleModelInfo_SetAtomic(SimpleModelInfoC *self, int n, RpAtomic *atomic);
RpAtomic *SimpleModelInfo_GetAtomicFromDistance(SimpleModelInfoC *self, float dist);
int SimpleModelInfo_GetAnimFileIndex(SimpleModelInfoC *self);

//- rouz edit (Claude)
//static_assert(sizeof(CSimpleModelInfo) == 0x4C, "CSimpleModelInfo: error");
