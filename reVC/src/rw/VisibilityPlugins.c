//+ rouz edit (Claude)
// The visibility plugins: alpha sorted lists, the atomic render callbacks and the RenderWare plugin data, in C
#include "common.h"

#include "RwHelper.h"
#include "main.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "ModelInfo.h"
#include "ModelRegistry.h"
#include "BaseModelInfo.h"
#include "ClumpModelInfo.h"
#include "SimpleModelInfo.h"
#include "VehicleModelInfo.h"
#include "SimpleModelPolicy.h"
#include "Lights.h"
#include "Renderer.h"
#include "Camera.h"
#include "CameraModes.h"
#include "VisibilityPlugins.h"
#include "RendererLogic.h"
#include "World.h"
#include "PlayerInfo.h"
#include "ColModel.h"
#include "LinkList.h"
#if defined(LIBRW) && defined(EXTENDED_PIPELINES)
#include "custompipes.h"
#else
#define CustomPipes_IsRenderingEnvMap() false
#endif
#include <stdlib.h>

#define ENT(e) Entity_GetData((CEntity*)(e))

// A whole CMloModelInfo as C sees it
typedef struct MloModelInfoC {
	ClumpModelInfoC clump;
	float drawDist;
	int firstInstance;
	int lastInstance;
} MloModelInfoC;

// The plugin data attached to atomics, frames and clumps
typedef union AtomicExt
{
	void *modelInfo;	// used by SimpleModelInfo
	int flags;		// used by ClumpModelInfo
} AtomicExt;

typedef struct FrameExt
{
	// BUG: this is abused to hold a pointer by SetClumpModelInfo
	intptr id;
} FrameExt;

typedef struct ClumpExt
{
	ClumpVisibilityCB visibilityCB;
	int alpha;
} ClumpExt;

//+ rouz edit (ChatGPT)
CSortedLinkList VisibilityPlugins_m_alphaList;
CSortedLinkList VisibilityPlugins_m_alphaBoatAtomicList;
CSortedLinkList VisibilityPlugins_m_alphaEntityList;
CSortedLinkList VisibilityPlugins_m_alphaUnderwaterEntityList;
//- rouz edit (ChatGPT)
#ifdef NEW_RENDERER
//+ rouz edit (ChatGPT)
CSortedLinkList VisibilityPlugins_m_alphaBuildingList;
//- rouz edit (ChatGPT)
#endif

int32 VisibilityPlugins_ms_atomicPluginOffset = -1;
int32 VisibilityPlugins_ms_framePluginOffset = -1;
int32 VisibilityPlugins_ms_clumpPluginOffset = -1;

RwCamera *VisibilityPlugins_ms_pCamera;
RwV3d *VisibilityPlugins_ms_pCameraPosn;
float VisibilityPlugins_ms_cullCompsDist;
float VisibilityPlugins_ms_vehicleLod0Dist;
float VisibilityPlugins_ms_vehicleLod1Dist;
float VisibilityPlugins_ms_vehicleFadeDist;
float VisibilityPlugins_ms_bigVehicleLod0Dist;
float VisibilityPlugins_ms_bigVehicleLod1Dist;
float VisibilityPlugins_ms_pedLod1Dist;
float VisibilityPlugins_ms_pedFadeDist;

#define RENDERCALLBACK AtomicDefaultRenderCallBack

void
VisibilityPlugins_Initialise(void)
{
	// Zero-initialize list nodes here so CITA records the owning subsystem
	//+ rouz edit (ChatGPT)
	CSortedLinkList_Init(&VisibilityPlugins_m_alphaList, (CSortedLink*)calloc(NUMALPHALIST, sizeof(CSortedLink)), NUMALPHALIST);
	//- rouz edit (ChatGPT)
	VisibilityPlugins_m_alphaList.head.item.sort = 0.0f;
	VisibilityPlugins_m_alphaList.tail.item.sort = 100000000.0f;

	// Zero-initialize list nodes here so CITA records the owning subsystem
	//+ rouz edit (ChatGPT)
	CSortedLinkList_Init(&VisibilityPlugins_m_alphaBoatAtomicList, (CSortedLink*)calloc(NUMBOATALPHALIST, sizeof(CSortedLink)), NUMBOATALPHALIST);
	//- rouz edit (ChatGPT)
	VisibilityPlugins_m_alphaBoatAtomicList.head.item.sort = 0.0f;
	VisibilityPlugins_m_alphaBoatAtomicList.tail.item.sort = 100000000.0f;

#ifdef ASPECT_RATIO_SCALE
	// default 150 is not enough for bigger FOVs
	// Zero-initialize list nodes here so CITA records the owning subsystem
	//+ rouz edit (ChatGPT)
	CSortedLinkList_Init(&VisibilityPlugins_m_alphaEntityList, (CSortedLink*)calloc(NUMALPHAENTITYLIST * 3, sizeof(CSortedLink)), NUMALPHAENTITYLIST * 3);
	//- rouz edit (ChatGPT)
#else
	// Zero-initialize list nodes here so CITA records the owning subsystem
	//+ rouz edit (ChatGPT)
	CSortedLinkList_Init(&VisibilityPlugins_m_alphaEntityList, (CSortedLink*)calloc(NUMALPHAENTITYLIST, sizeof(CSortedLink)), NUMALPHAENTITYLIST);
	//- rouz edit (ChatGPT)
#endif // ASPECT_RATIO_SCALE
	VisibilityPlugins_m_alphaEntityList.head.item.sort = 0.0f;
	VisibilityPlugins_m_alphaEntityList.tail.item.sort = 100000000.0f;

	// Zero-initialize list nodes here so CITA records the owning subsystem
	//+ rouz edit (ChatGPT)
	CSortedLinkList_Init(&VisibilityPlugins_m_alphaUnderwaterEntityList, (CSortedLink*)calloc(NUMALPHAUNTERWATERENTITYLIST, sizeof(CSortedLink)), NUMALPHAUNTERWATERENTITYLIST);
	//- rouz edit (ChatGPT)
	VisibilityPlugins_m_alphaUnderwaterEntityList.head.item.sort = 0.0f;
	VisibilityPlugins_m_alphaUnderwaterEntityList.tail.item.sort = 100000000.0f;

#ifdef NEW_RENDERER
	// Zero-initialize list nodes here so CITA records the owning subsystem
	//+ rouz edit (ChatGPT)
	CSortedLinkList_Init(&VisibilityPlugins_m_alphaBuildingList, (CSortedLink*)calloc(NUMALPHAENTITYLIST, sizeof(CSortedLink)), NUMALPHAENTITYLIST);
	//- rouz edit (ChatGPT)
	VisibilityPlugins_m_alphaBuildingList.head.item.sort = 0.0f;
	VisibilityPlugins_m_alphaBuildingList.tail.item.sort = 100000000.0f;
#endif
}

void
VisibilityPlugins_Shutdown(void)
{
	// Free the subsystem node array and reset its list sentinels
	//+ rouz edit (ChatGPT)
	free(VisibilityPlugins_m_alphaList.links);
	CSortedLinkList_Init(&VisibilityPlugins_m_alphaList, NULL, 0);
	free(VisibilityPlugins_m_alphaBoatAtomicList.links);
	CSortedLinkList_Init(&VisibilityPlugins_m_alphaBoatAtomicList, NULL, 0);
	free(VisibilityPlugins_m_alphaEntityList.links);
	CSortedLinkList_Init(&VisibilityPlugins_m_alphaEntityList, NULL, 0);
	free(VisibilityPlugins_m_alphaUnderwaterEntityList.links);
	CSortedLinkList_Init(&VisibilityPlugins_m_alphaUnderwaterEntityList, NULL, 0);
	//- rouz edit (ChatGPT)
#ifdef NEW_RENDERER
	// Free the subsystem node array and reset its list sentinels
	//+ rouz edit (ChatGPT)
	free(VisibilityPlugins_m_alphaBuildingList.links);
	CSortedLinkList_Init(&VisibilityPlugins_m_alphaBuildingList, NULL, 0);
	//- rouz edit (ChatGPT)
#endif
}

void
VisibilityPlugins_InitAlphaEntityList(void)
{
	// Use the C linked-list functions and node types
	//+ rouz edit (ChatGPT)
	CSortedLinkList_Clear(&VisibilityPlugins_m_alphaEntityList);
	CSortedLinkList_Clear(&VisibilityPlugins_m_alphaBoatAtomicList);
	CSortedLinkList_Clear(&VisibilityPlugins_m_alphaUnderwaterEntityList);
	//- rouz edit (ChatGPT)
#ifdef NEW_RENDERER
	// Use the C linked-list functions and node types
	//+ rouz edit (ChatGPT)
	CSortedLinkList_Clear(&VisibilityPlugins_m_alphaBuildingList);
	//- rouz edit (ChatGPT)
#endif
}

bool
VisibilityPlugins_InsertEntityIntoSortedList(CEntity *e, float dist)
{
#ifdef FIX_BUGS
	if (!ENT(e)->m_rwObject) return true;
#endif

	CSortedLinkItem item;
	// Access the object payload through the C list node
	//+ rouz edit (ChatGPT)
	item.object = e;
	//- rouz edit (ChatGPT)
	item.sort = dist;
#ifdef NEW_RENDERER
	if(gbNewRenderer && ENT(e)->m_type == ENTITY_TYPE_BUILDING)
		// Use the C linked-list functions and node types
		//+ rouz edit (ChatGPT)
		return !!CSortedLinkList_InsertSorted(&VisibilityPlugins_m_alphaBuildingList, &item);
		//- rouz edit (ChatGPT)
#endif
	// Use the C linked-list functions and node types
	//+ rouz edit (ChatGPT)
	if(ENT(e)->bUnderwater && CSortedLinkList_InsertSorted(&VisibilityPlugins_m_alphaUnderwaterEntityList, &item))
	//- rouz edit (ChatGPT)
		return true;
	// Use the C linked-list functions and node types
	//+ rouz edit (ChatGPT)
	return !!CSortedLinkList_InsertSorted(&VisibilityPlugins_m_alphaEntityList, &item);
	//- rouz edit (ChatGPT)
}

void
VisibilityPlugins_InitAlphaAtomicList(void)
{
	// Use the C linked-list functions and node types
	//+ rouz edit (ChatGPT)
	CSortedLinkList_Clear(&VisibilityPlugins_m_alphaList);
	//- rouz edit (ChatGPT)
}

bool
VisibilityPlugins_InsertAtomicIntoSortedList(RpAtomic *a, float dist)
{
	CSortedLinkItem item;
	// Access the object payload through the C list node
	//+ rouz edit (ChatGPT)
	item.object = a;
	//- rouz edit (ChatGPT)
	item.sort = dist;
	// Use the C linked-list functions and node types
	//+ rouz edit (ChatGPT)
	return !!CSortedLinkList_InsertSorted(&VisibilityPlugins_m_alphaList, &item);
	//- rouz edit (ChatGPT)
}

bool
VisibilityPlugins_InsertAtomicIntoBoatSortedList(RpAtomic *a, float dist)
{
	CSortedLinkItem item;
	// Access the object payload through the C list node
	//+ rouz edit (ChatGPT)
	item.object = a;
	//- rouz edit (ChatGPT)
	item.sort = dist;
	// Use the C linked-list functions and node types
	//+ rouz edit (ChatGPT)
	return !!CSortedLinkList_InsertSorted(&VisibilityPlugins_m_alphaBoatAtomicList, &item);
	//- rouz edit (ChatGPT)
}

// can't increase this yet unfortunately...
// probably have to fix fading for this so material alpha isn't overwritten
#define VEHICLE_LODDIST_MULTIPLIER (Camera_GetGenerationDistMultiplier())

void
VisibilityPlugins_SetRenderWareCamera(RwCamera *camera)
{
	VisibilityPlugins_ms_pCamera = camera;
	VisibilityPlugins_ms_pCameraPosn = RwMatrixGetPos(RwFrameGetMatrix(RwCameraGetFrame(camera)));

	if(Camera_GetActiveCamMode() == CAMERA_MODE_TOPDOWN ||
	   Camera_GetActiveCamMode() == CAMERA_MODE_TOP_DOWN_PED)
		VisibilityPlugins_ms_cullCompsDist = 1000000.0f;
	else
		VisibilityPlugins_ms_cullCompsDist = sq(Camera_GetLODDistMultiplier() * 20.0f);

	VisibilityPlugins_ms_vehicleLod0Dist = sq(70.0f * VEHICLE_LODDIST_MULTIPLIER);
	VisibilityPlugins_ms_vehicleLod1Dist = sq(90.0f * VEHICLE_LODDIST_MULTIPLIER);
	VisibilityPlugins_ms_vehicleFadeDist = sq(100.0f * VEHICLE_LODDIST_MULTIPLIER);
	VisibilityPlugins_ms_bigVehicleLod0Dist = sq(60.0f * VEHICLE_LODDIST_MULTIPLIER);
	VisibilityPlugins_ms_bigVehicleLod1Dist = sq(150.0f * VEHICLE_LODDIST_MULTIPLIER);
	VisibilityPlugins_ms_pedLod1Dist = sq(60.0f * Camera_GetLODDistMultiplier());
	VisibilityPlugins_ms_pedFadeDist = sq(70.0f * Camera_GetLODDistMultiplier());
}

static float DistToCameraSq;
static float PitchToCamera;

void
VisibilityPlugins_SetupVehicleVariables(RpClump *vehicle)
{
	if (RwObjectGetType((RwObject*)vehicle) != rpCLUMP)
		return;
	DistToCameraSq = VisibilityPlugins_GetDistanceSquaredFromCamera(RpClumpGetFrame(vehicle));
	RwV3d distToCam;
	RwV3dSub(&distToCam, VisibilityPlugins_ms_pCameraPosn, &RwFrameGetMatrix(RpClumpGetFrame(vehicle))->pos);
	// Delegate the pitch to the camera to the C implementation
	PitchToCamera = Visibility_PitchToCamera(distToCam.x, distToCam.y, distToCam.z);
}

RpMaterial*
SetAlphaCB(RpMaterial *material, void *data)
{
	((RwRGBA*)RpMaterialGetColor(material))->alpha = (uint8)(uintptr)data;
	return material;
}

RpMaterial*
SetTextureCB(RpMaterial *material, void *data)
{
	RpMaterialSetTexture(material, (RwTexture*)data);
	return material;
}

void
//+ rouz edit (ChatGPT)
VisibilityPlugins_RenderAtomicList(CSortedLinkList *list)
//- rouz edit (ChatGPT)
{
	// Access the object payload through the C list node
	//+ rouz edit (ChatGPT)
	CSortedLink *node;
	for(node = list->tail.prev; node != &list->head; node = node->prev)
		RENDERCALLBACK((RpAtomic*)node->item.object);
	//- rouz edit (ChatGPT)
}

void
VisibilityPlugins_RenderAlphaAtomics(void)
{
	// Use the C linked-list functions and node types
	//+ rouz edit (ChatGPT)
	VisibilityPlugins_RenderAtomicList(&VisibilityPlugins_m_alphaList);
	//- rouz edit (ChatGPT)
}

void
VisibilityPlugins_RenderBoatAlphaAtomics(void)
{
	SetCullMode(rwCULLMODECULLNONE);
	// Use the C linked-list functions and node types
	//+ rouz edit (ChatGPT)
	VisibilityPlugins_RenderAtomicList(&VisibilityPlugins_m_alphaBoatAtomicList);
	//- rouz edit (ChatGPT)
	SetCullMode(rwCULLMODECULLBACK);
}

void
//+ rouz edit (ChatGPT)
VisibilityPlugins_RenderFadingEntitiesList(CSortedLinkList *list)
//- rouz edit (ChatGPT)
{
	// Use the C linked-list functions and node types
	//+ rouz edit (ChatGPT)
	CSortedLink *node;
	//- rouz edit (ChatGPT)
	SimpleModelInfoC *mi;
	// Access the object payload through the C list node
	//+ rouz edit (ChatGPT)
	for(node = list->tail.prev; node != &list->head; node = node->prev){
		CEntity *e = (CEntity*)node->item.object;
		CEntityData *ed = ENT(e);
	//- rouz edit (ChatGPT)
		if(ed->m_rwObject == nil)
			continue;
#ifdef EXTENDED_PIPELINES
		if(CustomPipes_IsRenderingEnvMap() && (ed->m_type == ENTITY_TYPE_PED || ed->m_type == ENTITY_TYPE_VEHICLE))
			continue;
#endif
		mi = (SimpleModelInfoC *)ModelRegistry_Get(ed->m_modelIndex); // rouz edit (ChatGPT)
		if(mi->base.m_type == MITYPE_SIMPLE && mi->simple.m_noZwrite)
			RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, FALSE);

		if(ed->bDistanceFade){
			// Use the complete C lighting owner and its borrowed SDK handles
			Lights_DeActivateDirectional();
			// Use the complete C lighting owner and its borrowed SDK handles
			Lights_SetAmbientColours();
			ed->bImBeingRendered = true;
			PUSH_RENDERGROUP(mi->base.m_name);
			VisibilityPlugins_RenderFadingAtomic((RpAtomic*)ed->m_rwObject, node->item.sort);
			POP_RENDERGROUP();
			ed->bImBeingRendered = false;
		}else
			Renderer_RenderOneNonRoad(e);

		if(mi->base.m_type == MITYPE_SIMPLE && mi->simple.m_noZwrite)
			RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
	}
}

void
VisibilityPlugins_RenderFadingEntities(void)
{
	// Use the C linked-list functions and node types
	//+ rouz edit (ChatGPT)
	VisibilityPlugins_RenderFadingEntitiesList(&VisibilityPlugins_m_alphaEntityList);
	//- rouz edit (ChatGPT)
	VisibilityPlugins_RenderBoatAlphaAtomics();
}

void
VisibilityPlugins_RenderFadingUnderwaterEntities(void)
{
	// Use the C linked-list functions and node types
	//+ rouz edit (ChatGPT)
	VisibilityPlugins_RenderFadingEntitiesList(&VisibilityPlugins_m_alphaUnderwaterEntityList);
	//- rouz edit (ChatGPT)
}

RpAtomic*
VisibilityPlugins_RenderWheelAtomicCB(RpAtomic *atomic)
{
	RpAtomic *lodatm;
	float len;
	SimpleModelInfoC *mi;

	mi = VisibilityPlugins_GetAtomicModelInfo(atomic);
	len = Sqrt(DistToCameraSq);
	lodatm = SimpleModelInfo_GetAtomicFromDistance(mi, len * Camera_GetLODDistMultiplier() / VEHICLE_LODDIST_MULTIPLIER);
	if(lodatm){
		if(RpAtomicGetGeometry(lodatm) != RpAtomicGetGeometry(atomic))
			RpAtomicSetGeometry(atomic, RpAtomicGetGeometry(lodatm), rpATOMICSAMEBOUNDINGSPHERE);
		RENDERCALLBACK(atomic);
	}
	return atomic;
}

RpAtomic*
VisibilityPlugins_RenderObjNormalAtomic(RpAtomic *atomic)
{
	RwMatrix *m;
	RwV3d view;
	float len;

	m = RwFrameGetLTM(RpAtomicGetFrame(atomic));
	RwV3dSub(&view, RwMatrixGetPos(m), VisibilityPlugins_ms_pCameraPosn);
	len = RwV3dLength(&view);
	if(RwV3dDotProduct(&view, RwMatrixGetUp(m)) < -0.3f*len && len > 8.0f)
		return atomic;
	RENDERCALLBACK(atomic);
	return atomic;
}

RpAtomic*
VisibilityPlugins_RenderAlphaAtomic(RpAtomic *atomic, int alpha)
{
	RpGeometry *geo;
	uint32 flags;

	geo = RpAtomicGetGeometry(atomic);
	flags = RpGeometryGetFlags(geo);
	RpGeometrySetFlags(geo, flags | rpGEOMETRYMODULATEMATERIALCOLOR);
	RpGeometryForAllMaterials(geo, SetAlphaCB, (void*)(uintptr)alpha);
	RENDERCALLBACK(atomic);
	RpGeometryForAllMaterials(geo, SetAlphaCB, (void*)255);
	RpGeometrySetFlags(geo, flags);
	return atomic;
}

RpAtomic*
VisibilityPlugins_RenderWeaponCB(RpAtomic *atomic)
{
	RwMatrix *m;
	RwV3d view;
	float maxdist, distsq;
	SimpleModelInfoC *mi;

	mi = VisibilityPlugins_GetAtomicModelInfo(atomic);
	m = RwFrameGetLTM(RpAtomicGetFrame(atomic));
	RwV3dSub(&view, RwMatrixGetPos(m), VisibilityPlugins_ms_pCameraPosn);
	maxdist = (mi->simple.m_lodDistances[0] * Camera_GetLODDistMultiplier()); // rouz edit (ChatGPT)
	distsq = RwV3dDotProduct(&view, &view);
	if(distsq < maxdist*maxdist)
		RENDERCALLBACK(atomic);
	return atomic;
}

RpAtomic*
VisibilityPlugins_RenderFadingAtomic(RpAtomic *atomic, float camdist)
{
	RpAtomic *lodatm;
	uint32 alpha;
	SimpleModelInfoC *mi;

	mi = VisibilityPlugins_GetAtomicModelInfo(atomic);
	lodatm = SimpleModelInfo_GetAtomicFromDistance(mi, camdist - FADE_DISTANCE);
	if(mi->simple.m_additive)
		RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);

	// Delegate the fading alpha to the C implementation
	alpha = Visibility_FadeAlpha(SimpleModel_LargestDistance(mi->simple.m_lodDistances, mi->simple.m_numAtomics, mi->simple.m_firstDamaged, mi->simple.m_isDamaged, Camera_GetLODDistMultiplier()), camdist, FADE_DISTANCE, mi->simple.m_alpha);
	if(alpha == 255 || lodatm == nil) // rouz edit (ChatGPT)
		RENDERCALLBACK(atomic);
	else{
		RpGeometry *geo = RpAtomicGetGeometry(lodatm);
		uint32 flags = RpGeometryGetFlags(geo);
		RpGeometrySetFlags(geo, flags | rpGEOMETRYMODULATEMATERIALCOLOR);
		RpGeometryForAllMaterials(geo, SetAlphaCB, (void*)(uintptr)alpha);
		if(geo != RpAtomicGetGeometry(atomic))
			RpAtomicSetGeometry(atomic, geo, rpATOMICSAMEBOUNDINGSPHERE); // originally 5 (mistake?)
		RENDERCALLBACK(atomic);
		RpGeometryForAllMaterials(geo, SetAlphaCB, (void*)255);
		RpGeometrySetFlags(geo, flags);
	}

	if(mi->simple.m_additive)
		RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);

	return atomic;
}



RpAtomic*
VisibilityPlugins_RenderVehicleHiDetailCB(RpAtomic *atomic)
{
	RwFrame *clumpframe;
	float dot;
	uint32 flags;

	clumpframe = RpClumpGetFrame(RpAtomicGetClump(atomic));
	if(DistToCameraSq < VisibilityPlugins_ms_vehicleLod0Dist){
		flags = VisibilityPlugins_GetAtomicId(atomic);
		if(Visibility_CompCullCheckNeeded(DistToCameraSq, VisibilityPlugins_ms_cullCompsDist, (flags & ATOMIC_FLAG_NOCULL) != 0, PitchToCamera)){
			dot = VisibilityPlugins_GetDotProductWithCameraVector(RwFrameGetLTM(RpAtomicGetFrame(atomic)),
				RwFrameGetLTM(clumpframe), flags);
			if(Visibility_CompIsHidden(dot, (flags & ATOMIC_FLAG_ANGLECULL) != 0, DistToCameraSq))
				return atomic;
		}
		RENDERCALLBACK(atomic);
	}
	return atomic;
}

RpAtomic*
VisibilityPlugins_RenderVehicleHiDetailAlphaCB(RpAtomic *atomic)
{
	RwFrame *clumpframe;
	float dot;
	uint32 flags;

	clumpframe = RpClumpGetFrame(RpAtomicGetClump(atomic));
	if(DistToCameraSq < VisibilityPlugins_ms_vehicleLod0Dist){
		flags = VisibilityPlugins_GetAtomicId(atomic);
		dot = VisibilityPlugins_GetDotProductWithCameraVector(RwFrameGetLTM(RpAtomicGetFrame(atomic)),
			RwFrameGetLTM(clumpframe), flags);
		if(Visibility_CompCullCheckNeeded(DistToCameraSq, VisibilityPlugins_ms_cullCompsDist, (flags & ATOMIC_FLAG_NOCULL) != 0, PitchToCamera))
			if(Visibility_CompIsHidden(dot, (flags & ATOMIC_FLAG_ANGLECULL) != 0, DistToCameraSq))
				return atomic;

		if(flags & ATOMIC_FLAG_DRAWLAST){
			// sort before clump
			if(!VisibilityPlugins_InsertAtomicIntoSortedList(atomic, DistToCameraSq - 0.0001f))
				RENDERCALLBACK(atomic);
		}else{
			if(!VisibilityPlugins_InsertAtomicIntoSortedList(atomic, DistToCameraSq + dot))
				RENDERCALLBACK(atomic);
		}
	}
	return atomic;
}

RpAtomic*
VisibilityPlugins_RenderVehicleHiDetailCB_BigVehicle(RpAtomic *atomic)
{
	RwFrame *clumpframe;
	float dot;
	uint32 flags;

	clumpframe = RpClumpGetFrame(RpAtomicGetClump(atomic));
	if(DistToCameraSq < VisibilityPlugins_ms_bigVehicleLod0Dist){
		flags = VisibilityPlugins_GetAtomicId(atomic);
		if(Visibility_CompCullCheckNeeded(DistToCameraSq, VisibilityPlugins_ms_cullCompsDist, (flags & ATOMIC_FLAG_NOCULL) != 0, PitchToCamera)){
			dot = VisibilityPlugins_GetDotProductWithCameraVector(RwFrameGetLTM(RpAtomicGetFrame(atomic)),
				RwFrameGetLTM(clumpframe), flags);
			if(dot > 0.0f)
				return atomic;
		}
		RENDERCALLBACK(atomic);
	}
	return atomic;
}

RpAtomic*
VisibilityPlugins_RenderVehicleHiDetailAlphaCB_BigVehicle(RpAtomic *atomic)
{
	RwFrame *clumpframe;
	float dot;
	uint32 flags;

	clumpframe = RpClumpGetFrame(RpAtomicGetClump(atomic));
	if(DistToCameraSq < VisibilityPlugins_ms_bigVehicleLod0Dist){
		flags = VisibilityPlugins_GetAtomicId(atomic);
		dot = VisibilityPlugins_GetDotProductWithCameraVector(RwFrameGetLTM(RpAtomicGetFrame(atomic)),
			RwFrameGetLTM(clumpframe), flags);
		if(Visibility_CompCullCheckNeeded(DistToCameraSq, VisibilityPlugins_ms_cullCompsDist, (flags & ATOMIC_FLAG_NOCULL) != 0, PitchToCamera))
			if(Visibility_CompIsHidden(dot, (flags & ATOMIC_FLAG_ANGLECULL) != 0, DistToCameraSq))
				return atomic;

		if(!VisibilityPlugins_InsertAtomicIntoSortedList(atomic, DistToCameraSq + dot))
			RENDERCALLBACK(atomic);
	}
	return atomic;
}

RpAtomic*
VisibilityPlugins_RenderVehicleHiDetailCB_Boat(RpAtomic *atomic)
{
	if(DistToCameraSq < VisibilityPlugins_ms_vehicleLod0Dist)
		RENDERCALLBACK(atomic);
	return atomic;
}

RpAtomic*
VisibilityPlugins_RenderVehicleHiDetailAlphaCB_Boat(RpAtomic *atomic)
{
	if(DistToCameraSq < VisibilityPlugins_ms_vehicleLod0Dist){
		if(VisibilityPlugins_GetAtomicId(atomic) & ATOMIC_FLAG_DRAWLAST){
			if(!VisibilityPlugins_InsertAtomicIntoBoatSortedList(atomic, DistToCameraSq))
				RENDERCALLBACK(atomic);
		}else
			RENDERCALLBACK(atomic);
	}
	return atomic;
}

RpAtomic*
VisibilityPlugins_RenderVehicleLoDetailCB_Boat(RpAtomic *atomic)
{
	RpClump *clump;
	int32 alpha;

	clump = RpAtomicGetClump(atomic);
	if(DistToCameraSq >= VisibilityPlugins_ms_vehicleLod0Dist){
		alpha = VisibilityPlugins_GetClumpAlpha(clump);
		if(alpha == 255)
			RENDERCALLBACK(atomic);
		else
			VisibilityPlugins_RenderAlphaAtomic(atomic, alpha);
	}
	return atomic;
}

RpAtomic*
VisibilityPlugins_RenderVehicleLowDetailCB_BigVehicle(RpAtomic *atomic)
{
	RwFrame *clumpframe;
	float dot;
	uint32 flags;

	clumpframe = RpClumpGetFrame(RpAtomicGetClump(atomic));
	if(DistToCameraSq >= VisibilityPlugins_ms_bigVehicleLod0Dist &&
	   DistToCameraSq < VisibilityPlugins_ms_bigVehicleLod1Dist){
		flags = VisibilityPlugins_GetAtomicId(atomic);
		if(Visibility_CompCullCheckNeeded(DistToCameraSq, VisibilityPlugins_ms_cullCompsDist, (flags & ATOMIC_FLAG_NOCULL) != 0, PitchToCamera)){
			dot = VisibilityPlugins_GetDotProductWithCameraVector(RwFrameGetLTM(RpAtomicGetFrame(atomic)),
				RwFrameGetLTM(clumpframe), flags);
			if(dot > 0.0f)
				return atomic;
		}
		RENDERCALLBACK(atomic);
	}
	return atomic;
}

RpAtomic*
VisibilityPlugins_RenderVehicleLowDetailAlphaCB_BigVehicle(RpAtomic *atomic)
{
	RwFrame *clumpframe;
	float dot;
	uint32 flags;

	clumpframe = RpClumpGetFrame(RpAtomicGetClump(atomic));
	if(DistToCameraSq >= VisibilityPlugins_ms_bigVehicleLod0Dist &&
	   DistToCameraSq < VisibilityPlugins_ms_bigVehicleLod1Dist){
		flags = VisibilityPlugins_GetAtomicId(atomic);
		dot = VisibilityPlugins_GetDotProductWithCameraVector(RwFrameGetLTM(RpAtomicGetFrame(atomic)),
			RwFrameGetLTM(clumpframe), flags);
		if(dot > 0.0f)
			if(Visibility_CompCullCheckNeeded(DistToCameraSq, VisibilityPlugins_ms_cullCompsDist, (flags & ATOMIC_FLAG_NOCULL) != 0, PitchToCamera))
				return atomic;

		if(!VisibilityPlugins_InsertAtomicIntoSortedList(atomic, DistToCameraSq + dot))
			RENDERCALLBACK(atomic);
	}
	return atomic;
}

RpAtomic*
VisibilityPlugins_RenderVehicleReallyLowDetailCB(RpAtomic *atomic)
{
	RpClump *clump;
	int32 alpha;

	clump = RpAtomicGetClump(atomic);
	if(DistToCameraSq >= VisibilityPlugins_ms_vehicleLod0Dist){
		alpha = VisibilityPlugins_GetClumpAlpha(clump);
		if(alpha == 255)
			RENDERCALLBACK(atomic);
		else
			VisibilityPlugins_RenderAlphaAtomic(atomic, alpha);
	}
	return atomic;

}

RpAtomic*
VisibilityPlugins_RenderVehicleReallyLowDetailCB_BigVehicle(RpAtomic *atomic)
{
	if(DistToCameraSq >= VisibilityPlugins_ms_bigVehicleLod1Dist)
		RENDERCALLBACK(atomic);
	return atomic;
}

RpAtomic*
VisibilityPlugins_RenderTrainHiDetailCB(RpAtomic *atomic)
{
	RwFrame *clumpframe;
	float dot;
	uint32 flags;

	clumpframe = RpClumpGetFrame(RpAtomicGetClump(atomic));
	if(DistToCameraSq < VisibilityPlugins_ms_bigVehicleLod1Dist){
		flags = VisibilityPlugins_GetAtomicId(atomic);
		if(Visibility_CompCullCheckNeeded(DistToCameraSq, VisibilityPlugins_ms_cullCompsDist, (flags & ATOMIC_FLAG_NOCULL) != 0, PitchToCamera)){
			dot = VisibilityPlugins_GetDotProductWithCameraVector(RwFrameGetLTM(RpAtomicGetFrame(atomic)),
				RwFrameGetLTM(clumpframe), flags);
			if(Visibility_CompIsHidden(dot, (flags & ATOMIC_FLAG_ANGLECULL) != 0, DistToCameraSq))
				return atomic;
		}
		RENDERCALLBACK(atomic);
	}
	return atomic;
}

RpAtomic*
VisibilityPlugins_RenderTrainHiDetailAlphaCB(RpAtomic *atomic)
{
	RwFrame *clumpframe;
	float dot;
	uint32 flags;

	clumpframe = RpClumpGetFrame(RpAtomicGetClump(atomic));
	if(DistToCameraSq < VisibilityPlugins_ms_bigVehicleLod1Dist){
		flags = VisibilityPlugins_GetAtomicId(atomic);
		dot = VisibilityPlugins_GetDotProductWithCameraVector(RwFrameGetLTM(RpAtomicGetFrame(atomic)),
			RwFrameGetLTM(clumpframe), flags);
		if(Visibility_CompCullCheckNeeded(DistToCameraSq, VisibilityPlugins_ms_cullCompsDist, (flags & ATOMIC_FLAG_NOCULL) != 0, PitchToCamera))
			if(Visibility_CompIsHidden(dot, (flags & ATOMIC_FLAG_ANGLECULL) != 0, DistToCameraSq))
				return atomic;

		if(flags & ATOMIC_FLAG_DRAWLAST){
			if(!VisibilityPlugins_InsertAtomicIntoSortedList(atomic, DistToCameraSq))
				RENDERCALLBACK(atomic);
		}else{
			if(!VisibilityPlugins_InsertAtomicIntoSortedList(atomic, DistToCameraSq + dot))
				RENDERCALLBACK(atomic);
		}
	}
	return atomic;
}

RpAtomic*
VisibilityPlugins_RenderVehicleRotorAlphaCB(RpAtomic *atomic)
{
	RwFrame *clumpframe;
	float dot;
	RwV3d cam2atm;

	clumpframe = RpClumpGetFrame(RpAtomicGetClump(atomic));
	if(DistToCameraSq < VisibilityPlugins_ms_bigVehicleLod1Dist){
		RwV3dSub(&cam2atm, &RwFrameGetLTM(RpAtomicGetFrame(atomic))->pos, VisibilityPlugins_ms_pCameraPosn);
		dot = RwV3dDotProduct(&cam2atm, &RwFrameGetLTM(clumpframe)->at);
		if(!VisibilityPlugins_InsertAtomicIntoSortedList(atomic, DistToCameraSq + dot*20.0f))
			RENDERCALLBACK(atomic);
	}
	return atomic;
}

RpAtomic*
VisibilityPlugins_RenderVehicleTailRotorAlphaCB(RpAtomic *atomic)
{
	RwMatrix *clumpMat, *atmMat;
	float dot;
	RwV3d cam2atm;

	if(DistToCameraSq < VisibilityPlugins_ms_bigVehicleLod0Dist){
		atmMat = RwFrameGetLTM(RpAtomicGetFrame(atomic));
		clumpMat = RwFrameGetLTM(RpClumpGetFrame(RpAtomicGetClump(atomic)));
		RwV3dSub(&cam2atm, &atmMat->pos, VisibilityPlugins_ms_pCameraPosn);
		dot = RwV3dDotProduct(&cam2atm, &clumpMat->up) + RwV3dDotProduct(&cam2atm, &clumpMat->right);
		if(!VisibilityPlugins_InsertAtomicIntoSortedList(atomic, DistToCameraSq - dot))
			RENDERCALLBACK(atomic);
	}
	return atomic;
}

RpAtomic*
VisibilityPlugins_RenderPlayerCB(RpAtomic *atomic)
{
	if(World_Players[0].m_pSkinTexture)
		RpGeometryForAllMaterials(RpAtomicGetGeometry(atomic), SetTextureCB, World_Players[0].m_pSkinTexture);
	RENDERCALLBACK(atomic);
	return atomic;
}

RpAtomic*
VisibilityPlugins_RenderPedCB(RpAtomic *atomic)
{
	RpClump *clump;
	float dist;
	int32 alpha;

	clump = RpAtomicGetClump(atomic);
	dist = VisibilityPlugins_GetDistanceSquaredFromCamera(RpClumpGetFrame(clump));
	if(dist < VisibilityPlugins_ms_pedLod1Dist){
		alpha = VisibilityPlugins_GetClumpAlpha(clump);
		if(alpha == 255)
			RENDERCALLBACK(atomic);
		else
			VisibilityPlugins_RenderAlphaAtomic(atomic, alpha);
	}
	return atomic;
}

float
VisibilityPlugins_GetDistanceSquaredFromCameraPos(RwV3d *pos)
{
	RwV3d dist;
	RwV3dSub(&dist, pos, VisibilityPlugins_ms_pCameraPosn);
	return RwV3dDotProduct(&dist, &dist);
}

float
VisibilityPlugins_GetDistanceSquaredFromCamera(RwFrame *frame)
{
	RwMatrix *m;
	RwV3d dist;
	m = RwFrameGetLTM(frame);
	RwV3dSub(&dist, RwMatrixGetPos(m), VisibilityPlugins_ms_pCameraPosn);
	return RwV3dDotProduct(&dist, &dist);
}

float
VisibilityPlugins_GetDotProductWithCameraVector(RwMatrix *atomicMat, RwMatrix *clumpMat, uint32 flags)
{
	// Vehicle forward is the y axis (RwMatrix.up)
	// Vehicle right is the x axis (RwMatrix.right)

	// Delegate the dot product with the camera vector to the C implementation
	const CVector atomicPos = { RwMatrixGetPos(atomicMat)->x, RwMatrixGetPos(atomicMat)->y, RwMatrixGetPos(atomicMat)->z };
	const CVector cameraPos = { VisibilityPlugins_ms_pCameraPosn->x, VisibilityPlugins_ms_pCameraPosn->y, VisibilityPlugins_ms_pCameraPosn->z };
	const CVector clumpForward = { RwMatrixGetUp(clumpMat)->x, RwMatrixGetUp(clumpMat)->y, RwMatrixGetUp(clumpMat)->z };
	const CVector clumpRight = { RwMatrixGetRight(clumpMat)->x, RwMatrixGetRight(clumpMat)->y, RwMatrixGetRight(clumpMat)->z };
	return Visibility_DotWithCameraVector(&atomicPos, &cameraPos, &clumpForward, &clumpRight, flags);
}

/* These are all unused */

bool
VisibilityPlugins_DefaultVisibilityCB(RpClump *clump)
{
	return true;
}

bool
VisibilityPlugins_FrustumSphereCB(RpClump *clump)
{
	RwSphere sphere;
	RwFrame *frame = RpClumpGetFrame(clump);

	ClumpModelInfoC *modelInfo = (ClumpModelInfoC*)VisibilityPlugins_GetFrameHierarchyId(frame);
	const CColModel *col = (const CColModel*)modelInfo->base.m_colModel;
	sphere.radius = col->boundingSphere.radius;
	sphere.center.x = col->boundingSphere.center.x;
	sphere.center.y = col->boundingSphere.center.y;
	sphere.center.z = col->boundingSphere.center.z;
	RwV3dTransformPoints(&sphere.center, &sphere.center, 1, RwFrameGetLTM(frame));
	return RwCameraFrustumTestSphere(VisibilityPlugins_ms_pCamera, &sphere) != rwSPHEREOUTSIDE;
}

bool
VisibilityPlugins_MloVisibilityCB(RpClump *clump)
{
	RwFrame *frame = RpClumpGetFrame(clump);
	MloModelInfoC *modelInfo = (MloModelInfoC*)VisibilityPlugins_GetFrameHierarchyId(frame);
	if (SQR(modelInfo->drawDist) < VisibilityPlugins_GetDistanceSquaredFromCamera(frame))
		return false;
	return VisibilityPlugins_FrustumSphereCB(clump);
}

bool
VisibilityPlugins_VehicleVisibilityCB(RpClump *clump)
{
	RwFrame *frame = RpClumpGetFrame(clump);
	if (VisibilityPlugins_ms_vehicleLod1Dist < VisibilityPlugins_GetDistanceSquaredFromCamera(frame))
		return false;
	return VisibilityPlugins_FrustumSphereCB(clump);
}

bool
VisibilityPlugins_VehicleVisibilityCB_BigVehicle(RpClump *clump)
{
	return VisibilityPlugins_FrustumSphereCB(clump);
}




//
// RW Plugins
//

enum
{
	ID_VISIBILITYATOMIC = MAKECHUNKID(rwVENDORID_ROCKSTAR, 0x00),
	ID_VISIBILITYCLUMP  = MAKECHUNKID(rwVENDORID_ROCKSTAR, 0x01),
	ID_VISIBILITYFRAME  = MAKECHUNKID(rwVENDORID_ROCKSTAR, 0x02),
};

bool
VisibilityPlugins_PluginAttach(void)
{
	VisibilityPlugins_ms_atomicPluginOffset = RpAtomicRegisterPlugin(sizeof(AtomicExt),
		ID_VISIBILITYATOMIC,
		VisibilityPlugins_AtomicConstructor, VisibilityPlugins_AtomicDestructor, VisibilityPlugins_AtomicCopyConstructor);

	VisibilityPlugins_ms_framePluginOffset = RwFrameRegisterPlugin(sizeof(FrameExt),
		ID_VISIBILITYFRAME,
		VisibilityPlugins_FrameConstructor, VisibilityPlugins_FrameDestructor, VisibilityPlugins_FrameCopyConstructor);

	VisibilityPlugins_ms_clumpPluginOffset = RpClumpRegisterPlugin(sizeof(ClumpExt),
		ID_VISIBILITYCLUMP,
		VisibilityPlugins_ClumpConstructor, VisibilityPlugins_ClumpDestructor, VisibilityPlugins_ClumpCopyConstructor);
	return VisibilityPlugins_ms_atomicPluginOffset != -1 && VisibilityPlugins_ms_clumpPluginOffset != -1;
}

#define ATOMICEXT(o) (RWPLUGINOFFSET(AtomicExt, o, VisibilityPlugins_ms_atomicPluginOffset))
#define FRAMEEXT(o) (RWPLUGINOFFSET(FrameExt, o, VisibilityPlugins_ms_framePluginOffset))
#define CLUMPEXT(o) (RWPLUGINOFFSET(ClumpExt, o, VisibilityPlugins_ms_clumpPluginOffset))

//
// Atomic
//

void*
VisibilityPlugins_AtomicConstructor(void *object, int32 offset, int32 len)
{
	ATOMICEXT(object)->modelInfo = nil;
	return object;
}

void*
VisibilityPlugins_AtomicDestructor(void *object, int32 offset, int32 len)
{
	return object;
}

void*
VisibilityPlugins_AtomicCopyConstructor(void *dst, const void *src, int32 offset, int32 len)
{
	*ATOMICEXT(dst) = *ATOMICEXT(src);
	return dst;
}

void
VisibilityPlugins_SetAtomicModelInfo(RpAtomic *atomic,
                                       void *modelInfo)
{
	AtomicExt *ext = ATOMICEXT(atomic);
	ext->modelInfo = modelInfo;
}

void*
VisibilityPlugins_GetAtomicModelInfo(RpAtomic *atomic)
{
	return ATOMICEXT(atomic)->modelInfo;
}

void
VisibilityPlugins_SetAtomicFlag(RpAtomic *atomic, int f)
{
	ATOMICEXT(atomic)->flags |= f;
}

void
VisibilityPlugins_ClearAtomicFlag(RpAtomic *atomic, int f)
{
	ATOMICEXT(atomic)->flags &= ~f;
}

void
VisibilityPlugins_SetAtomicId(RpAtomic *atomic, int id)
{
	ATOMICEXT(atomic)->flags = id;
}

int
VisibilityPlugins_GetAtomicId(RpAtomic *atomic)
{
	return ATOMICEXT(atomic)->flags;
}

void
VisibilityPlugins_SetAtomicRenderCallback(RpAtomic *atomic, RpAtomicCallBackRender cb)
{
	if(cb == nil)
		cb = RENDERCALLBACK;	// not necessary
	RpAtomicSetRenderCallBack(atomic, cb);
}

//
// Frame
//

void*
VisibilityPlugins_FrameConstructor(void *object, int32 offset, int32 len)
{
	FRAMEEXT(object)->id = 0;
	return object;
}

void*
VisibilityPlugins_FrameDestructor(void *object, int32 offset, int32 len)
{
	return object;
}

void*
VisibilityPlugins_FrameCopyConstructor(void *dst, const void *src, int32 offset, int32 len)
{
	*FRAMEEXT(dst) = *FRAMEEXT(src);
	return dst;
}

void
VisibilityPlugins_SetFrameHierarchyId(RwFrame *frame, intptr id)
{
	FRAMEEXT(frame)->id = id;
}

intptr
VisibilityPlugins_GetFrameHierarchyId(RwFrame *frame)
{
	return FRAMEEXT(frame)->id;
}


//
// Clump
//

void*
VisibilityPlugins_ClumpConstructor(void *object, int32 offset, int32 len)
{
	ClumpExt *ext = CLUMPEXT(object);
	ext->visibilityCB = VisibilityPlugins_DefaultVisibilityCB;
	ext->alpha = 0xFF;
	return object;
}

void*
VisibilityPlugins_ClumpDestructor(void *object, int32 offset, int32 len)
{
	return object;
}

void*
VisibilityPlugins_ClumpCopyConstructor(void *dst, const void *src, int32 offset, int32 len)
{
	CLUMPEXT(dst)->visibilityCB = CLUMPEXT(src)->visibilityCB;
	return dst;
}

void
VisibilityPlugins_SetClumpModelInfo(RpClump *clump, void *modelInfo)
{
	VehicleModelInfoC *vmi;
	VisibilityPlugins_SetFrameHierarchyId(RpClumpGetFrame(clump), (intptr)modelInfo);

	// Unused
	switch (((CBaseModelInfoData*)modelInfo)->m_type) {
	case MITYPE_MLO:
		CLUMPEXT(clump)->visibilityCB = VisibilityPlugins_MloVisibilityCB;
		break;
	case MITYPE_VEHICLE:
		vmi = (VehicleModelInfoC*)modelInfo;
		if(vmi->m_vehicleType == VEHICLE_TYPE_TRAIN ||
		   vmi->m_vehicleType == VEHICLE_TYPE_HELI ||
		   vmi->m_vehicleType == VEHICLE_TYPE_PLANE)
			CLUMPEXT(clump)->visibilityCB = VisibilityPlugins_VehicleVisibilityCB_BigVehicle;
		else
			CLUMPEXT(clump)->visibilityCB = VisibilityPlugins_VehicleVisibilityCB;
		break;
	default: break;
	}
}

void*
VisibilityPlugins_GetClumpModelInfo(RpClump *clump)
{
	return (void*)VisibilityPlugins_GetFrameHierarchyId(RpClumpGetFrame(clump));
}

void
VisibilityPlugins_SetClumpAlpha(RpClump *clump, int alpha)
{
	CLUMPEXT(clump)->alpha = alpha;
}

int
VisibilityPlugins_GetClumpAlpha(RpClump *clump)
{
	return CLUMPEXT(clump)->alpha;
}

bool
VisibilityPlugins_IsClumpVisible(RpClump *clump)
{
	return CLUMPEXT(clump)->visibilityCB(clump);
}
//- rouz edit (ChatGPT)


//+ rouz edit (Claude)
void *
VisibilityPlugins_GetRenderCB(int which)
{
	// Map the C callback number onto the render callback
	switch(which){
	case VISCB_VEHICLE_HI_DETAIL: return (void *)VisibilityPlugins_RenderVehicleHiDetailCB;
	case VISCB_VEHICLE_HI_DETAIL_ALPHA: return (void *)VisibilityPlugins_RenderVehicleHiDetailAlphaCB;
	case VISCB_VEHICLE_REALLY_LOW_DETAIL: return (void *)VisibilityPlugins_RenderVehicleReallyLowDetailCB;
	case VISCB_VEHICLE_HI_DETAIL_BIG: return (void *)VisibilityPlugins_RenderVehicleHiDetailCB_BigVehicle;
	case VISCB_VEHICLE_HI_DETAIL_ALPHA_BIG: return (void *)VisibilityPlugins_RenderVehicleHiDetailAlphaCB_BigVehicle;
	case VISCB_VEHICLE_LOW_DETAIL_BIG: return (void *)VisibilityPlugins_RenderVehicleLowDetailCB_BigVehicle;
	case VISCB_VEHICLE_LOW_DETAIL_ALPHA_BIG: return (void *)VisibilityPlugins_RenderVehicleLowDetailAlphaCB_BigVehicle;
	case VISCB_VEHICLE_REALLY_LOW_DETAIL_BIG: return (void *)VisibilityPlugins_RenderVehicleReallyLowDetailCB_BigVehicle;
	case VISCB_TRAIN_HI_DETAIL: return (void *)VisibilityPlugins_RenderTrainHiDetailCB;
	case VISCB_TRAIN_HI_DETAIL_ALPHA: return (void *)VisibilityPlugins_RenderTrainHiDetailAlphaCB;
	case VISCB_VEHICLE_HI_DETAIL_BOAT: return (void *)VisibilityPlugins_RenderVehicleHiDetailCB_Boat;
	case VISCB_VEHICLE_HI_DETAIL_ALPHA_BOAT: return (void *)VisibilityPlugins_RenderVehicleHiDetailAlphaCB_Boat;
	case VISCB_VEHICLE_LO_DETAIL_BOAT: return (void *)VisibilityPlugins_RenderVehicleLoDetailCB_Boat;
	case VISCB_VEHICLE_ROTOR_ALPHA: return (void *)VisibilityPlugins_RenderVehicleRotorAlphaCB;
	case VISCB_VEHICLE_TAIL_ROTOR_ALPHA: return (void *)VisibilityPlugins_RenderVehicleTailRotorAlphaCB;
	case VISCB_WHEEL_ATOMIC: return (void *)VisibilityPlugins_RenderWheelAtomicCB;
	}
	assert(0 && "unknown render callback");
	return nil;
}

void *VisibilityPlugins_GetRenderPlayerCB(void) { return (void *)VisibilityPlugins_RenderPlayerCB; }
void *VisibilityPlugins_GetRenderWeaponCB(void) { return (void *)VisibilityPlugins_RenderWeaponCB; }
void *VisibilityPlugins_GetRenderPedCB(void) { return (void *)VisibilityPlugins_RenderPedCB; }
//- rouz edit (Claude)
