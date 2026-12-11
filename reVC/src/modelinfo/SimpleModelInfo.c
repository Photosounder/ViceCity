//+ rouz edit (Claude)
// CSimpleModelInfo, in C on the shared SimpleModelInfoC layout
#include "common.h"
#include "RwConstants.h"
#include "Camera.h"
#include "ModelInfoType.h"
#include "SimpleModelInfo.h"
#include "WeaponModelInfo.h"
#include "SimpleModelPolicy.h"
#include "AnimManager.h"
#include "custompipes.h"
#ifdef REVC_SOFTWARE_POLYGONS
#include "SoftwarePolygons.h"
#endif

CSimpleModelInfoData *
SimpleModelInfo_GetData(void *model)
{
	return &((SimpleModelInfoC *)model)->simple;
}

int
SimpleModelInfo_GetAnimFileIndex(SimpleModelInfoC *self)
{
	// Only weapon models have an animation file among the simple ones
	return self->base.m_type == MITYPE_WEAPON ? ((WeaponModelInfoC *)self)->m_animFile.index : -1;
}

void
SimpleModelInfo_DeleteRwObject(SimpleModelInfoC *self)
{
	int i;
	RwFrame *f;
	for(i = 0; i < self->simple.m_numAtomics; i++)
		if(self->simple.m_atomics[i]){
			f = RpAtomicGetFrame((RpAtomic *)self->simple.m_atomics[i]);
			RpAtomicDestroy((RpAtomic *)self->simple.m_atomics[i]);
			RwFrameDestroy(f);
			self->simple.m_atomics[i] = NULL;
			BaseModelInfo_RemoveTexDictionaryRef(&self->base);
			if(SimpleModelInfo_GetAnimFileIndex(self) != -1)
				AnimManager_RemoveAnimBlockRef(SimpleModelInfo_GetAnimFileIndex(self));
		}
}

void *
SimpleModelInfo_CreateInstance(SimpleModelInfoC *self)
{
	RpAtomic *atomic;
	if(self->simple.m_atomics[0] == NULL)
		return NULL;
	atomic = RpAtomicClone((RpAtomic *)self->simple.m_atomics[0]);
	RpAtomicSetFrame(atomic, RwFrameCreate());
	return atomic;
}

void *
SimpleModelInfo_CreateInstanceMatrix(SimpleModelInfoC *self, RwMatrix *matrix)
{
	RpAtomic *atomic;
	RwFrame *frame;

	if(self->simple.m_atomics[0] == NULL)
		return NULL;
	atomic = RpAtomicClone((RpAtomic *)self->simple.m_atomics[0]);
	frame = RwFrameCreate();
	*RwFrameGetMatrix(frame) = *matrix;
	RpAtomicSetFrame(atomic, frame);
	return atomic;
}

void
SimpleModelInfo_Init(SimpleModelInfoC *self)
{
	CSimpleModelInfoData *s = &self->simple;
	s->m_atomics[0] = NULL;
	s->m_atomics[1] = NULL;
	s->m_atomics[2] = NULL;
	s->m_numAtomics = 0;
	s->m_firstDamaged  = 0;
	s->m_wetRoadReflection    = 0;
	s->m_isDamaged     = 0;
	s->m_isBigBuilding = 0;
	s->m_noFade        = 0;
	s->m_drawLast      = 0;
	s->m_additive      = 0;
	s->m_isSubway      = 0;
	s->m_ignoreLight   = 0;
	s->m_noZwrite      = 0;
	s->m_noShadows     = 0;
	s->m_ignoreDrawDist  = 0;
	s->m_isCodeGlass     = 0;
	s->m_isArtistGlass   = 0;
}

void
SimpleModelInfo_SetAtomic(SimpleModelInfoC *self, int n, RpAtomic *atomic)
{
	RpGeometry *geo;
	BaseModelInfo_AddTexDictionaryRef(&self->base);
	self->simple.m_atomics[n] = atomic;
	if(SimpleModelInfo_GetAnimFileIndex(self) != -1)
		AnimManager_AddAnimBlockRef(SimpleModelInfo_GetAnimFileIndex(self));
	geo = RpAtomicGetGeometry(atomic);
	if(self->simple.m_ignoreLight)
		RpGeometrySetFlags(geo, RpGeometryGetFlags(geo) & ~rpGEOMETRYLIGHT);
	if(RpGeometryGetFlags(geo) & rpGEOMETRYNORMALS &&
	   RpGeometryGetNumTriangles(geo) > 200)
		debug("%s has %d polys\n", self->base.m_name, RpGeometryGetNumTriangles(geo));

#ifdef EXTENDED_PIPELINES
#ifdef REVC_SOFTWARE_POLYGONS
	// Attach world models to the CPU pipeline and preserve wet-road gloss state
	SoftwarePolygons_Attach(atomic, self->simple.m_wetRoadReflection != 0);
#else
	// Attach the gloss or world pipeline
	if(self->simple.m_wetRoadReflection)
		CustomPipes_AttachGlossPipe(atomic);
	else
		CustomPipes_AttachWorldPipe(atomic);
#endif
#endif
}

RpAtomic *
SimpleModelInfo_GetAtomicFromDistance(SimpleModelInfoC *self, float dist)
{
	// Resolve the selected atomic after the C level-of-detail search
	CSimpleModelInfoData *s = &self->simple;
	int index = SimpleModel_AtomicIndex(s->m_lodDistances, s->m_numAtomics, s->m_firstDamaged, s->m_isDamaged, dist, Camera_GetLODDistMultiplier());
	return index < 0 ? NULL : (RpAtomic *)s->m_atomics[index];
}
//- rouz edit (Claude)
