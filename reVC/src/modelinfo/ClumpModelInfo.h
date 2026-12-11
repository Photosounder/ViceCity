#pragma once
#include "ModelAnimFile.h" // rouz edit (ChatGPT)

#include "BaseModelInfo.h"

struct RwObjectNameIdAssocation
{
	const char *name;
	int32 hierId;
	uint32 flags;
};
#ifndef __cplusplus // rouz edit (Claude)
typedef struct RwObjectNameIdAssocation RwObjectNameIdAssocation;
#endif // rouz edit (Claude)

struct RwObjectNameAssociation
{
	const char *name;
	RwFrame *frame;
};
#ifndef __cplusplus // rouz edit (Claude)
typedef struct RwObjectNameAssociation RwObjectNameAssociation;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct RwObjectIdAssociation RwObjectIdAssociation;
#endif // rouz edit (Claude)

struct RwObjectIdAssociation
{
	int32 id;
	RwFrame *frame;
};

enum {
	CLUMP_FLAG_NO_HIERID = 0x1,
};


//+ rouz edit (Claude)
// A whole CClumpModelInfo as C sees it, asserted in ModelInfo.cpp
typedef struct ClumpModelInfoC {
	CBaseModelInfoData base;
	RpClump *m_clump;
	ModelAnimFile m_animFile;
} ClumpModelInfoC;

// The class's functions, in ClumpModelInfo.c
#ifdef __cplusplus
extern "C" {
#endif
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
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude)
class CClumpModelInfo : public CBaseModelInfo
{
public:
	RpClump *m_clump;
	ModelAnimFile m_animFile; // rouz edit (ChatGPT)

	CClumpModelInfo(void) : CBaseModelInfo(MITYPE_CLUMP) { m_animFile.index = -1; } // rouz edit (ChatGPT)
	CClumpModelInfo(ModelInfoType id) : CBaseModelInfo(id) { m_animFile.index = -1; } // rouz edit (ChatGPT)
	~CClumpModelInfo() {}
	//+ rouz edit (Claude): the bodies are in ClumpModelInfo.c
	ClumpModelInfoC *AsC(void) { return (ClumpModelInfoC *)(void *)this; }
	void DeleteRwObject_Impl(void) { ClumpModelInfo_DeleteRwObject(AsC()); }
	RwObject *CreateInstance_Impl(void) { return (RwObject *)ClumpModelInfo_CreateInstance(AsC()); }
	RwObject *CreateInstance_Impl(RwMatrix *m) { return (RwObject *)ClumpModelInfo_CreateInstanceMatrix(AsC(), m); }
	RwObject *GetRwObject_Impl(void) { return (RwObject*)m_clump; }

	void SetClump(RpClump *clump) { ModelInfo_SetClump(this, clump); } // rouz edit (Claude): dispatches on m_type
	void SetClump_Impl(RpClump *clump) { ClumpModelInfo_SetClump(AsC(), clump); }
	void SetAnimFile_Impl(const char *file) { ModelAnimFile_Set(&m_animFile, file); }
	void ConvertAnimFileIndex_Impl(void) { ModelAnimFile_Convert(&m_animFile); }
	int GetAnimFileIndex_Impl(void) { return m_animFile.index; } // rouz edit (ChatGPT)

	static RpAtomic *SetAtomicRendererCB(RpAtomic *atomic, void *data) { return ClumpModelInfo_SetAtomicRendererCB(atomic, data); }
	void SetFrameIds(RwObjectNameIdAssocation *assocs) { ClumpModelInfo_SetFrameIds(AsC(), assocs); }
	static RwFrame *FindFrameFromNameCB(RwFrame *frame, void *data) { return ClumpModelInfo_FindFrameFromNameCB(frame, data); }
	static RwFrame *FindFrameFromNameWithoutIdCB(RwFrame *frame, void *data) { return ClumpModelInfo_FindFrameFromNameWithoutIdCB(frame, data); }
	static RwFrame *FindFrameFromIdCB(RwFrame *frame, void *data) { return ClumpModelInfo_FindFrameFromIdCB(frame, data); }
	static void FillFrameArray(RpClump *clump, RwFrame **frames) { ClumpModelInfo_FillFrameArray(clump, frames); }
	static RwFrame *FillFrameArrayCB(RwFrame *frame, void *data) { return ClumpModelInfo_FillFrameArrayCB(frame, data); }
	static RwFrame *GetFrameFromId(RpClump *clump, int32 id) { return ClumpModelInfo_GetFrameFromId(clump, id); }
	//- rouz edit (Claude)
};
static_assert(sizeof(CClumpModelInfo) == sizeof(ClumpModelInfoC), "ClumpModelInfoC differs from CClumpModelInfo"); // rouz edit (Claude)
static_assert(offsetof(ClumpModelInfoC, m_clump) == offsetof(CClumpModelInfo, m_clump) && offsetof(ClumpModelInfoC, m_animFile) == offsetof(CClumpModelInfo, m_animFile), "ClumpModelInfoC differs from CClumpModelInfo"); // rouz edit (Claude)
#endif // rouz edit (Claude)
//static_assert(sizeof(CClumpModelInfo) == 0x34, "CClumpModelInfo: error");
