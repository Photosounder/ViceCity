//+ rouz edit (Claude)
// CClumpModelInfo, in C on the shared ClumpModelInfoC layout
#include "common.h"
#include "RwConstants.h"
#include <rphanim.h>
#include <rpskin.h>
#include <assert.h>
#include "RwHelper.h"
#include "General.h"
#include "NodeName.h"
#include "VisibilityPlugins.h"
#include "ClumpModelInfo.h"
#include "AnimManager.h"

//+ rouz edit (Claude)
// The anim file of the model's own type, vehicles keep theirs outside the clump part like the original virtual
#define GetAnimFileIndex() ModelInfo_GetAnimFileIndex(self)
//- rouz edit (Claude)

void
ClumpModelInfo_DeleteRwObject(ClumpModelInfoC *self)
{
	if(self->m_clump){
		RpClumpDestroy(self->m_clump);
		self->m_clump = NULL;
		BaseModelInfo_RemoveTexDictionaryRef(&self->base);
		if(GetAnimFileIndex() != -1)
			AnimManager_RemoveAnimBlockRef(GetAnimFileIndex());
	}
}

static RpAtomic*
SetHierarchyForSkinAtomic(RpAtomic *atomic, void *data)
{
	RpSkinAtomicSetHAnimHierarchy(atomic, (RpHAnimHierarchy*)data);
	return NULL;
}

RpClump *
ClumpModelInfo_CreateInstance(ClumpModelInfoC *self)
{
	RpClump *clone;
	if(self->m_clump == NULL)
		return NULL;
	clone = RpClumpClone(self->m_clump);
	if(IsClumpSkinned(clone)){
		RpHAnimHierarchy *hier;
		RpHAnimAnimation *anim;

		hier = (RpHAnimHierarchy*)GetAnimHierarchyFromClump(clone);
		assert(hier);
		RpClumpForAllAtomics(clone, SetHierarchyForSkinAtomic, hier);
		anim = (RpHAnimAnimation*)HAnimAnimationCreateForHierarchy(hier);
		RpHAnimHierarchySetCurrentAnim(hier, anim);
		RpHAnimHierarchySetFlags(hier, (RpHAnimHierarchyFlag)(rpHANIMHIERARCHYUPDATEMODELLINGMATRICES|rpHANIMHIERARCHYUPDATELTMS));
	}
	return clone;
}

RpClump *
ClumpModelInfo_CreateInstanceMatrix(ClumpModelInfoC *self, RwMatrix *m)
{
	if(self->m_clump){
		// CreateInstance of the model's own class (vehicles have their own)
		RpClump *clump = (RpClump*)ModelInfo_CreateInstance(self);
		*RwFrameGetMatrix(RpClumpGetFrame(clump)) = *m;
		return clump;
	}
	return NULL;
}

RpAtomic*
ClumpModelInfo_SetAtomicRendererCB(RpAtomic *atomic, void *data)
{
	VisibilityPlugins_SetAtomicRenderCallback(atomic, data);
	return atomic;
}

void
ClumpModelInfo_SetClump(ClumpModelInfoC *self, RpClump *clump)
{
	self->m_clump = clump;
	VisibilityPlugins_SetClumpModelInfo(self->m_clump, self);
	BaseModelInfo_AddTexDictionaryRef(&self->base);
	if(GetAnimFileIndex() != -1)
		AnimManager_AddAnimBlockRef(GetAnimFileIndex());
	if(IsClumpSkinned(clump)){
		int i;
		RpHAnimHierarchy *hier;
		RpAtomic *skinAtomic;
		RpSkin *skin;

		hier = (RpHAnimHierarchy*)GetAnimHierarchyFromClump(clump);
		assert(hier);
		RpClumpForAllAtomics(clump, SetHierarchyForSkinAtomic, hier);
		skinAtomic = (RpAtomic*)GetFirstAtomic(clump);

		assert(skinAtomic);
		skin = RpSkinGeometryGetSkin(RpAtomicGetGeometry(skinAtomic));
		// ignore const
		for(i = 0; i < RpGeometryGetNumVertices(RpAtomicGetGeometry(skinAtomic)); i++){
			RwMatrixWeights *weights = (RwMatrixWeights*)&RpSkinGetVertexBoneWeights(skin)[i];
			float sum = weights->w0 + weights->w1 + weights->w2 + weights->w3;
			weights->w0 /= sum;
			weights->w1 /= sum;
			weights->w2 /= sum;
			weights->w3 /= sum;
		}
		RpHAnimHierarchySetFlags(hier, (RpHAnimHierarchyFlag)(rpHANIMHIERARCHYUPDATEMODELLINGMATRICES|rpHANIMHIERARCHYUPDATELTMS));
	}
}

void
ClumpModelInfo_SetFrameIds(ClumpModelInfoC *self, RwObjectNameIdAssocation *assocs)
{
	int32 i;
	RwObjectNameAssociation objname;

	for(i = 0; assocs[i].name; i++)
		if((assocs[i].flags & CLUMP_FLAG_NO_HIERID) == 0){
			objname.frame = NULL;
			objname.name = assocs[i].name;
			RwFrameForAllChildren(RpClumpGetFrame(self->m_clump), ClumpModelInfo_FindFrameFromNameWithoutIdCB, &objname);
			if(objname.frame)
				VisibilityPlugins_SetFrameHierarchyId(objname.frame, assocs[i].hierId);
		}
}

RwFrame*
ClumpModelInfo_FindFrameFromIdCB(RwFrame *frame, void *data)
{
	RwObjectIdAssociation *assoc = (RwObjectIdAssociation*)data;

	if(VisibilityPlugins_GetFrameHierarchyId(frame) == assoc->id){
		assoc->frame = frame;
		return NULL;
	}
	RwFrameForAllChildren(frame, ClumpModelInfo_FindFrameFromIdCB, assoc);
	return assoc->frame ? NULL : frame;
}

// unused
RwFrame*
ClumpModelInfo_FindFrameFromNameCB(RwFrame *frame, void *data)
{
	RwObjectNameAssociation *assoc = (RwObjectNameAssociation*)data;

	if(!General_faststricmp(GetFrameNodeName(frame), assoc->name)){
		assoc->frame = frame;
		return NULL;
	}
	RwFrameForAllChildren(frame, ClumpModelInfo_FindFrameFromNameCB, assoc);
	return assoc->frame ? NULL : frame;
}

RwFrame*
ClumpModelInfo_FindFrameFromNameWithoutIdCB(RwFrame *frame, void *data)
{
	RwObjectNameAssociation *assoc = (RwObjectNameAssociation*)data;

	if(VisibilityPlugins_GetFrameHierarchyId(frame) == 0 &&
	   !General_faststricmp(GetFrameNodeName(frame), assoc->name)){
		assoc->frame = frame;
		return NULL;
	}
	RwFrameForAllChildren(frame, ClumpModelInfo_FindFrameFromNameWithoutIdCB, assoc);
	return assoc->frame ? NULL : frame;
}

RwFrame*
ClumpModelInfo_FillFrameArrayCB(RwFrame *frame, void *data)
{
	int32 id;
	RwFrame **frames = (RwFrame**)data;
	id = (int32)VisibilityPlugins_GetFrameHierarchyId(frame);
	if(id > 0)
		frames[id] = frame;
	RwFrameForAllChildren(frame, ClumpModelInfo_FillFrameArrayCB, data);
	return frame;
}

void
ClumpModelInfo_FillFrameArray(RpClump *clump, RwFrame **frames)
{
	RwFrameForAllChildren(RpClumpGetFrame(clump), ClumpModelInfo_FillFrameArrayCB, frames);
}

RwFrame*
ClumpModelInfo_GetFrameFromId(RpClump *clump, int32 id)
{
	RwObjectIdAssociation assoc;
	assoc.id = id;
	assoc.frame = NULL;
	RwFrameForAllChildren(RpClumpGetFrame(clump), ClumpModelInfo_FindFrameFromIdCB, &assoc);
	return assoc.frame;
}
//- rouz edit (Claude)
