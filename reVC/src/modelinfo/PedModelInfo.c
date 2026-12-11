//+ rouz edit (Claude)
// CPedModelInfo, in C on the shared PedModelInfoC layout
#include "common.h"
#include "RwConstants.h"
#include <rphanim.h>
#include <assert.h>
#include <string.h>
#include "ColModel.h"
#include "ColSphere.h"
#include "ColBox.h"
#include "RwHelper.h"
#include "Bones.h"
#include "SurfaceTypes.h"
#include "Ped.h"
#include "VisibilityPlugins.h"
#include "PedModelInfo.h"
#include "custompipes.h"
#ifdef REVC_SOFTWARE_POLYGONS
#include "SoftwarePolygons.h"
#endif
#include "Pools.h"

static void
DestroyHitColModel(PedModelInfoC *self)
{
	// Destroy and release the hit collision model in its pool
	ColModel_Destroy(self->m_hitColModel);
	CPool_Delete(Pools_GetColModelPool(), self->m_hitColModel);
}

void
PedModelInfo_Destruct(PedModelInfoC *self)
{
	if(self->m_hitColModel)
		DestroyHitColModel(self);
}

void
PedModelInfo_DeleteRwObject(PedModelInfoC *self)
{
	ClumpModelInfo_DeleteRwObject(&self->clump);
	if(self->m_hitColModel)
		DestroyHitColModel(self);
	self->m_hitColModel = NULL;
}

// leftover...
RwObjectNameIdAssocation PedModelInfo_pPedIds[PED_NODE_MAX] = {
	{ "Smid",	PED_MID, 0, },	// that is strange...
	{ "Shead",	PED_HEAD, 0, },
	{ "Supperarml",	PED_UPPERARML, 0, },
	{ "Supperarmr",	PED_UPPERARMR, 0, },
	{ "SLhand",	PED_HANDL, 0, },
	{ "SRhand",	PED_HANDR, 0, },
	{ "Supperlegl",	PED_UPPERLEGL, 0, },
	{ "Supperlegr",	PED_UPPERLEGR, 0, },
	{ "Sfootl",	PED_FOOTL, 0, },
	{ "Sfootr",	PED_FOOTR, 0, },
	{ "Slowerlegr",	PED_LOWERLEGR, 0, },
	{ NULL,	0, 0, },
};

void
PedModelInfo_SetClump(PedModelInfoC *self, RpClump *clump)
{
#ifdef EXTENDED_PIPELINES
	// Attach the ped rim-light effect
#ifdef REVC_SOFTWARE_POLYGONS
	SoftwarePolygons_AttachRimlightClump(clump);
#else
	CustomPipes_AttachRimPipeClump(clump);
#endif
#endif
	ClumpModelInfo_SetClump(&self->clump, clump);
	ClumpModelInfo_SetFrameIds(&self->clump, PedModelInfo_pPedIds);	// not needed in VC actually
	if(self->m_hitColModel == NULL)
		PedModelInfo_CreateHitColModelSkinned(self, clump);
	RpClumpForAllAtomics(self->clump.m_clump, ClumpModelInfo_SetAtomicRendererCB, VisibilityPlugins_GetRenderPedCB());
	if(strcmp(self->clump.base.m_name, "player") == 0)
		RpClumpForAllAtomics(self->clump.m_clump, ClumpModelInfo_SetAtomicRendererCB, VisibilityPlugins_GetRenderPlayerCB());
}

typedef struct ColNodeInfo
{
	const char *name;
	int pedNode;
	int pieceType;
	float x, z;
	float radius;
} ColNodeInfo;

#define NUMPEDINFONODES 10
ColNodeInfo m_pColNodeInfos[NUMPEDINFONODES] = {
	{ NULL, PED_HEAD,	PEDPIECE_HEAD,	0.0f,   0.05f, 0.15f },
	{ NULL, PED_MID,		PEDPIECE_TORSO,	0.0f,   0.15f, 0.2f },
	{ NULL, PED_MID,		PEDPIECE_TORSO,	0.0f,  -0.05f, 0.25f },
	{ NULL, PED_MID,		PEDPIECE_MID,	0.0f,  -0.25f, 0.25f },
	{ NULL, PED_UPPERARML,	PEDPIECE_LEFTARM,	0.03f, -0.05f,  0.16f },
	{ NULL, PED_UPPERARMR,	PEDPIECE_RIGHTARM,	-0.03f, -0.05f,  0.16f },
	{ NULL, PED_LOWERLEGL,	PEDPIECE_LEFTLEG,	0.0f,   0.15f, 0.2f },
	{ NULL, PED_LOWERLEGR,	PEDPIECE_RIGHTLEG,	0.0f,   0.15f, 0.2f },
	{ NULL, PED_FOOTL,	PEDPIECE_LEFTLEG,	0.0f,   0.15f, 0.15f },
	{ NULL, PED_FOOTR,	PEDPIECE_RIGHTLEG,	0.0f,   0.15f, 0.15f },
};

// The node's sphere centre: the transformed origin plus the node's offset
static CollisionVector3
NodeCentre(const RwV3d *pos, int i)
{
	CollisionVector3 c = { pos->x + m_pColNodeInfos[i].x, pos->y, pos->z + m_pColNodeInfos[i].z };
	return c;
}

void
PedModelInfo_CreateHitColModelSkinned(PedModelInfoC *self, RpClump *clump)
{
	RpHAnimHierarchy *hier = (RpHAnimHierarchy*)GetAnimHierarchyFromSkinClump(clump);
	// Construct the hit collision model in pool storage
	CColModel *colmodel = (CColModel*)CPool_New(Pools_GetColModelPool());
	CColSphere *spheres;
	RwMatrix *invmat, *mat;
	int i;
	assert(colmodel);
	ColModel_Init(colmodel);
	spheres = (CColSphere*)RwMalloc(NUMPEDINFONODES*sizeof(CColSphere));
	invmat = RwMatrixCreate();
	mat = RwMatrixCreate();
	RwMatrixInvert(invmat, RwFrameGetMatrix(RpClumpGetFrame(clump)));

	for(i = 0; i < NUMPEDINFONODES; i++){
		*mat = *invmat;

		// From LCS. Otherwise gives FPE
#ifdef FIX_BUGS
		(void)hier;
		{
			const CollisionVector3 zero = { 0.0f, 0.0f, 0.0f };
			spheres[i].bounds.center = zero;
		}
#else
		{
			int id = ConvertPedNode2BoneTag(m_pColNodeInfos[i].pedNode);	// this is wrong, wtf R* ???
			int idx = RpHAnimIDGetIndex(hier, id);
			RwV3d pos = { 0.0f, 0.0f, 0.0f };

			// This doesn't really work as the positions are not initialized yet
			RwMatrixTransform(mat, &RpHAnimHierarchyGetMatrixArray(hier)[idx], rwCOMBINEPRECONCAT);
			RwV3dTransformPoints(&pos, &pos, 1, mat);
			spheres[i].bounds.center = NodeCentre(&pos, i);
		}
#endif
		spheres[i].bounds.radius = m_pColNodeInfos[i].radius;
		spheres[i].surface = SURFACE_PED;
		spheres[i].piece = m_pColNodeInfos[i].pieceType;
	}
	RwMatrixDestroy(invmat);
	RwMatrixDestroy(mat);
	colmodel->spheres = spheres;
	colmodel->numSpheres = NUMPEDINFONODES;
	{
		// Bounding sphere and box
		const CollisionVector3 sphereCenter0 = { 0.0f, 0.0f, 0.0f };
		const CollisionVector3 boxMinimum0 = { -0.5f, -0.5f, -1.2f };
		const CollisionVector3 boxMaximum0 = { 0.5f, 0.5f, 1.2f };
		Sphere_Set(&colmodel->boundingSphere, 2.0f, COLLISION_POINT_REF(sphereCenter0));
		Box_Set(&colmodel->boundingBox, COLLISION_POINT_REF(boxMinimum0), COLLISION_POINT_REF(boxMaximum0));
	}
	colmodel->level = LEVEL_GENERIC;
	self->m_hitColModel = colmodel;
}

CColModel*
PedModelInfo_AnimatePedColModelSkinned(PedModelInfoC *self, RpClump *clump)
{
	RwMatrix *invmat, *mat;
	CColSphere *spheres;
	RpHAnimHierarchy *hier;
	int i;
	if(self->m_hitColModel == NULL){
		PedModelInfo_CreateHitColModelSkinned(self, clump);
		return self->m_hitColModel;
	}
	spheres = self->m_hitColModel->spheres;
	hier = (RpHAnimHierarchy*)GetAnimHierarchyFromSkinClump(clump);
	invmat = RwMatrixCreate();
	mat = RwMatrixCreate();
	RwMatrixInvert(invmat, RwFrameGetMatrix(RpClumpGetFrame(clump)));

	for(i = 0; i < NUMPEDINFONODES; i++){
		int id = ConvertPedNode2BoneTag(m_pColNodeInfos[i].pedNode);
		int idx = RpHAnimIDGetIndex(hier, id);
		RwV3d pos = { 0.0f, 0.0f, 0.0f };
		*mat = *invmat;

		RwMatrixTransform(mat, &RpHAnimHierarchyGetMatrixArray(hier)[idx], rwCOMBINEPRECONCAT);
		RwV3dTransformPoints(&pos, &pos, 1, mat);
		spheres[i].bounds.center = NodeCentre(&pos, i);
	}
	RwMatrixDestroy(invmat);
	RwMatrixDestroy(mat);
	return self->m_hitColModel;
}

CColModel*
PedModelInfo_AnimatePedColModelSkinnedWorld(PedModelInfoC *self, RpClump *clump)
{
	CColSphere *spheres;
	RpHAnimHierarchy *hier;
	RwMatrix *mat;
	int i;
	if(self->m_hitColModel == NULL)
		PedModelInfo_CreateHitColModelSkinned(self, clump);
	spheres = self->m_hitColModel->spheres;
	hier = (RpHAnimHierarchy*)GetAnimHierarchyFromSkinClump(clump);

	for(i = 0; i < NUMPEDINFONODES; i++){
		int id = ConvertPedNode2BoneTag(m_pColNodeInfos[i].pedNode);
		int idx = RpHAnimIDGetIndex(hier, id);
		RwV3d pos = { 0.0f, 0.0f, 0.0f };

		mat = &RpHAnimHierarchyGetMatrixArray(hier)[idx];
		RwV3dTransformPoints(&pos, &pos, 1, mat);
		spheres[i].bounds.center = NodeCentre(&pos, i);
	}
	return self->m_hitColModel;
}
//- rouz edit (Claude)
