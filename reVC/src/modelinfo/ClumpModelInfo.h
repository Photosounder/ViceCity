#pragma once
#include "ModelAnimFile.h" // rouz edit (ChatGPT)

#include "BaseModelInfo.h"

struct RwObjectNameIdAssocation
{
	const char *name;
	int32 hierId;
	uint32 flags;
};
typedef struct RwObjectNameIdAssocation RwObjectNameIdAssocation;

struct RwObjectNameAssociation
{
	const char *name;
	RwFrame *frame;
};
typedef struct RwObjectNameAssociation RwObjectNameAssociation;
typedef struct RwObjectIdAssociation RwObjectIdAssociation;

struct RwObjectIdAssociation
{
	int32 id;
	RwFrame *frame;
};

enum {
	CLUMP_FLAG_NO_HIERID = 0x1,
};


//+ rouz edit (Claude)
// A whole CClumpModelInfo
typedef struct ClumpModelInfoC {
	CBaseModelInfoData base;
	RpClump *m_clump;
	ModelAnimFile m_animFile;
} ClumpModelInfoC;

// The class's functions, in ClumpModelInfo.c
void ClumpModelInfo_DeleteRwObject(ClumpModelInfoC *self);
RpClump *ClumpModelInfo_CreateInstance(ClumpModelInfoC *self);
RpClump *ClumpModelInfo_CreateInstanceMatrix(ClumpModelInfoC *self, RwMatrix *m);
void ClumpModelInfo_SetClump(ClumpModelInfoC *self, RpClump *clump);
void ClumpModelInfo_SetFrameIds(ClumpModelInfoC *self, RwObjectNameIdAssocation *assocs);
RpAtomic *ClumpModelInfo_SetAtomicRendererCB(RpAtomic *atomic, void *data);
RwFrame *ClumpModelInfo_FindFrameFromNameCB(RwFrame *frame, void *data);
RwFrame *ClumpModelInfo_FindFrameFromNameWithoutIdCB(RwFrame *frame, void *data);
RwFrame *ClumpModelInfo_FindFrameFromIdCB(RwFrame *frame, void *data);
void ClumpModelInfo_FillFrameArray(RpClump *clump, RwFrame **frames);
RwFrame *ClumpModelInfo_FillFrameArrayCB(RwFrame *frame, void *data);
RwFrame *ClumpModelInfo_GetFrameFromId(RpClump *clump, int32 id);
//- rouz edit (Claude)

