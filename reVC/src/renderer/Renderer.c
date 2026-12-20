//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#define WITHD3D
#include "common.h"

#include "main.h"
#include "Lights.h"
#include "ModelInfo.h"
#include "SimpleModelPolicy.h" // rouz edit (ChatGPT)
#include "Treadable.h"
#include "Ped.h"
#include "Pools.h" // rouz edit (ChatGPT)
#include "RwHelper.h" // rouz edit (ChatGPT)
#include "Vehicle.h"
#include "Automobile.h" // rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#ifdef REVC_SOFTWARE_POLYGONS
#include "PlayerPed.h"
#include "Plane.h" // rouz edit (ChatGPT)
#include "Antennas.h"
#include "Antennas_backend.h" // rouz edit (ChatGPT)
#include "SpecialFX.h" // rouz edit (ChatGPT)
#endif
//- rouz edit (ChatGPT)
#include "Boat.h"
#include "Heli.h"
#include "Bike.h"
#include "Object.h"
#include "PathFind.h"
#include "Collision.h"
#include "VisibilityPlugins.h"
#include "Clock.h"
#include "World.h"
#include "WorldLogic.h"
#include "Camera.h"
#include "ModelIndices.h"
#include "Streaming.h"
#include "Shadows.h"
#include "PointLights.h"
#include "Coronas.h" // rouz edit (ChatGPT)
#include "Occlusion.h"
#include "Renderer.h"
#include "RendererLogic.h"
#include "General.h"
#include "custompipes.h"
#include "Frontend.h"
#include "CutsceneMgr.h" // rouz edit (ChatGPT)
#include "TimeStep.h" // rouz edit (ChatGPT)
#include "Timecycle.h" // rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#ifdef REVC_SOFTWARE_POLYGONS
#include "SoftwarePolygons.h"
#endif
//- rouz edit (ChatGPT)
//+ rouz edit (Claude)
#include "BikeLayout.h"
#include "HandlingMgr.h"
#include "Game.h"
#include "Timer.h"
#include "SimpleModelInfo.h"
#include "TimeModelInfo.h"
#include "BaseModelInfo.h"
#include "ModelRegistry.h"
#include "ModelIndexData.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "Placeable.h"
#include "Rect.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#define VEH(e) (&((CVehicleStruct*)(e))->vehicle)
#define PED(e) (&((CPedStruct*)(e))->ped)
#define BIKE(e) (&((CBikeStruct*)(e))->bike)

// Small vector helpers standing in for the CVector operators
static CVector V3(float x, float y, float z) { CVector v = { x, y, z }; return v; }
static CVector VSub(CVector a, CVector b) { return V3(a.x-b.x, a.y-b.y, a.z-b.z); }
static CVector VScale(CVector a, float s) { return V3(a.x*s, a.y*s, a.z*s); }
static CVector VDiv(CVector a, float s) { return V3(a.x/s, a.y/s, a.z/s); }
static float VMagSqr(CVector a) { return a.x*a.x + a.y*a.y + a.z*a.z; }
static float VMag(CVector a) { return Sqrt(VMagSqr(a)); }

// The position of an entity, as CPlaceable::GetPosition
static CVector EntityPos(void *e) { CMatrix *m = MAT(e); return V3(m->px, m->py, m->pz); }

// The collision model of an entity, as CEntity::GetColModel
static CColModel *
EntityColModel(void *e)
{
	return (CColModel*)((CBaseModelInfoData*)ModelRegistry_Get(ENT(e)->m_modelIndex))->m_colModel;
}
//- rouz edit (Claude)

bool gbShowPedRoadGroups;
bool gbShowCarRoadGroups;
bool gbShowCollisionPolys;
bool gbShowCollisionPolysReflections;
bool gbShowCollisionPolysNoShadows;
bool gbShowCollisionLines;
bool gbBigWhiteDebugLightSwitchedOn;

bool gbDontRenderBuildings;
bool gbDontRenderBigBuildings;
bool gbDontRenderPeds;
bool gbDontRenderObjects;
bool gbDontRenderVehicles;

// unused
int16 TestCloseThings;
int16 TestBigThings;

//+ rouz edit (ChatGPT)
typedef CSortedLinkItem EntityInfo;
//- rouz edit (ChatGPT)

//+ rouz edit (ChatGPT)
CSortedLinkList gSortedVehiclesAndPeds;
//- rouz edit (ChatGPT)

int32 Renderer_ms_nNoOfVisibleEntities;
CEntity *Renderer_ms_aVisibleEntityPtrs[NUMVISIBLEENTITIES];
CEntity *Renderer_ms_aInVisibleEntityPtrs[NUMINVISIBLEENTITIES];
int32 Renderer_ms_nNoOfInVisibleEntities;
#ifdef NEW_RENDERER
int32 Renderer_ms_nNoOfVisibleVehicles;
CEntity *Renderer_ms_aVisibleVehiclePtrs[NUMVISIBLEENTITIES];
int32 Renderer_ms_nNoOfVisibleBuildings;
CEntity *Renderer_ms_aVisibleBuildingPtrs[NUMVISIBLEENTITIES];
#endif

CVector Renderer_ms_vecCameraPosition;
CVehicle *Renderer_m_pFirstPersonVehicle;
bool Renderer_m_loadingPriority;
float Renderer_ms_lodDistScale = 1.2f;

// unused
BlockedRange Renderer_aBlockedRanges[16];
BlockedRange* Renderer_pFullBlockedRanges;
BlockedRange* Renderer_pEmptyBlockedRanges;

void
Renderer_Init(void)
{
	// Zero-initialize list nodes here so CITA records the owning subsystem
	//+ rouz edit (ChatGPT)
	CSortedLinkList_Init(&gSortedVehiclesAndPeds, (CSortedLink*)calloc(40, sizeof(CSortedLink)), 40);
	//- rouz edit (ChatGPT)
	Renderer_SortBIGBuildings();
}

void
Renderer_Shutdown(void)
{
	// Free the subsystem node array and reset its list sentinels
	//+ rouz edit (ChatGPT)
	free(gSortedVehiclesAndPeds.links);
	CSortedLinkList_Init(&gSortedVehiclesAndPeds, NULL, 0);
	//- rouz edit (ChatGPT)
}

void
Renderer_PreRender(void)
{
	int i;
	// Use the C linked-list functions and node types
	//+ rouz edit (ChatGPT)
	CSortedLink *node;
	//- rouz edit (ChatGPT)

	for(i = 0; i < Renderer_ms_nNoOfVisibleEntities; i++)
		Entity_PreRender((CEntity*)Renderer_ms_aVisibleEntityPtrs[i]);

#ifdef NEW_RENDERER
	if(gbNewRenderer){
		for(i = 0; i < Renderer_ms_nNoOfVisibleVehicles; i++)
			Entity_PreRender((CEntity*)Renderer_ms_aVisibleVehiclePtrs[i]);
		// How is this done with cWorldStream?
		for(i = 0; i < Renderer_ms_nNoOfVisibleBuildings; i++)
			Entity_PreRender((CEntity*)Renderer_ms_aVisibleBuildingPtrs[i]);
		for(node = VisibilityPlugins_m_alphaBuildingList.head.next;
		    node != &VisibilityPlugins_m_alphaBuildingList.tail;
		    node = node->next)
			// Access the object payload through the C list node
			//+ rouz edit (ChatGPT)
			Entity_PreRender((CEntity*)node->item.object); // rouz edit (Claude)
			//- rouz edit (ChatGPT)
	}
#endif

	for (i = 0; i < Renderer_ms_nNoOfInVisibleEntities; i++) {
#ifdef SQUEEZE_PERFORMANCE
		if (Entity_IsVehicle(ENT(Renderer_ms_aInVisibleEntityPtrs[i])) && VEH(Renderer_ms_aInVisibleEntityPtrs[i])->m_vehType == VEHICLE_TYPE_HELI)
#endif
		Entity_PreRender((CEntity*)Renderer_ms_aInVisibleEntityPtrs[i]);
	}

	for(node = VisibilityPlugins_m_alphaEntityList.head.next;
	    node != &VisibilityPlugins_m_alphaEntityList.tail;
	    node = node->next)
		// Access the object payload through the C list node
		//+ rouz edit (ChatGPT)
		Entity_PreRender((CEntity*)node->item.object); // rouz edit (Claude)
		//- rouz edit (ChatGPT)

	Heli_SpecialHeliPreRender(); // rouz edit (Claude)
	Shadows_RenderExtraPlayerShadows(); // rouz edit (Claude)
}

void
Renderer_RenderOneRoad(CEntity *e)
{
#ifndef FINAL
	if(gbDontRenderBuildings)
		return;
#endif
#ifndef MASTER
	if(gbShowCollisionPolys || gbShowCollisionPolysReflections || gbShowCollisionPolysNoShadows)
		Collision_DrawColModel_ColouredP(MAT(e), (CColModel*)ModelRegistry_Collision(ModelRegistry_Get(ENT(e)->m_modelIndex)), ENT(e)->m_modelIndex); // rouz edit (Claude)
	else
#endif
	{
		PUSH_RENDERGROUP(((CBaseModelInfoData*)ModelRegistry_Get(ENT(e)->m_modelIndex))->m_name); // rouz edit (Claude)

		Entity_Render((CEntity*)e);

		POP_RENDERGROUP();
	}
}

//+ rouz edit (ChatGPT)
#ifdef REVC_SOFTWARE_POLYGONS
static void RenderSoftwarePed(CPed *ped);
//+ rouz edit (ChatGPT)
static void RenderSoftwareVehicle(CVehicle *vehicle); // rouz edit (ChatGPT)
static bool IsSoftwareVehicleOccupant(CPed *ped);
static void RenderSoftwareVehicleOccupant(CPed *ped);
//- rouz edit (ChatGPT)
#endif
//- rouz edit (ChatGPT)

void
Renderer_RenderOneNonRoad(CEntity *e)
{
	CPed *ped;
	CVehicle *veh;
	int i;
	bool resetLights;

#ifndef MASTER
	if(gbShowCollisionPolys || gbShowCollisionPolysReflections || gbShowCollisionPolysNoShadows){
		if(!Entity_IsVehicle(ENT(e))){
			Collision_DrawColModel_ColouredP(MAT(e), (CColModel*)ModelRegistry_Collision(ModelRegistry_Get(ENT(e)->m_modelIndex)), ENT(e)->m_modelIndex); // rouz edit (Claude)
			return;
		}
	}else
#endif
#ifndef FINAL
	if(Entity_IsBuilding(ENT(e))){
		if(ENT(e)->bIsBIGBuilding){
			if(gbDontRenderBigBuildings)
				return;
		}else{
			if(gbDontRenderBuildings)
				return;
		}
	}else
#endif
	if(Entity_IsPed(ENT(e))){
		// Keep pedestrians separate from transparent world geometry
		//+ rouz edit (ChatGPT)
#ifdef REVC_SOFTWARE_POLYGONS
		if(!SoftwarePolygons::renderPedsStage.load(std::memory_order_relaxed))
			return;
#endif
		//- rouz edit (ChatGPT)
#ifndef FINAL
		if(gbDontRenderPeds)
			return;
#endif
		ped = (CPed*)e;
//+ rouz edit (ChatGPT)
#ifdef REVC_SOFTWARE_POLYGONS
		// Keep seated passengers in the vehicle pass instead of drawing them twice
		if(ped->m_nPedState == PED_DRIVING || IsSoftwareVehicleOccupant(ped)) // rouz edit (ChatGPT)
#else
		if(PED(ped)->m_nPedState == PED_DRIVING) // rouz edit (Claude)
#endif
//- rouz edit (ChatGPT)
			return;
	}
#ifndef FINAL
	else if(Entity_IsObject(ENT(e)) || Entity_IsDummy(ENT(e))){
		if(gbDontRenderObjects)
			return;
	}else if(Entity_IsVehicle(ENT(e))){
		// re3 addition
		if(gbDontRenderVehicles)
			return;
	}
#endif

#ifdef REVC_SOFTWARE_POLYGONS
	//+ rouz edit (ChatGPT)
	// Route alpha-sorted and first-person vehicle draws through the CPU renderer
	if(e->IsVehicle()){
		// Keep vehicles separate from the transparent sorting option
		//+ rouz edit (ChatGPT)
		if(!SoftwarePolygons::renderVehiclesStage.load(std::memory_order_relaxed))
			return;
		//- rouz edit (ChatGPT)
		RenderSoftwareVehicle((CVehicle*)e);
		return;
	}
	//- rouz edit (ChatGPT)
#endif

	PUSH_RENDERGROUP(((CBaseModelInfoData*)ModelRegistry_Get(ENT(e)->m_modelIndex))->m_name); // rouz edit (Claude)

	resetLights = Entity_SetupLighting((CEntity*)e);

	if(Entity_IsVehicle(ENT(e))){
		// unfortunately can't use GetClump here
		VisibilityPlugins_SetupVehicleVariables((RpClump*)ENT(e)->m_rwObject);
		VisibilityPlugins_InitAlphaAtomicList();
	}

	// Render Peds in vehicle before vehicle itself
	if(Entity_IsVehicle(ENT(e))){
		veh = (CVehicle*)e;
//+ rouz edit (ChatGPT)
#ifdef REVC_SOFTWARE_POLYGONS
		// Use the software occupant path for every ped attached to a rendered seat
		RenderSoftwareVehicleOccupant(veh->pDriver);
		for(i = 0; i < 8; i++)
			RenderSoftwareVehicleOccupant(veh->pPassengers[i]);
#else
		//+ rouz edit (Claude)
		if(VEH(veh)->pDriver && PED(VEH(veh)->pDriver)->m_nPedState == PED_DRIVING)
			Entity_Render((CEntity*)VEH(veh)->pDriver);
		for(i = 0; i < 8; i++)
			if(VEH(veh)->pPassengers[i] && PED(VEH(veh)->pPassengers[i])->m_nPedState == PED_DRIVING)
				Entity_Render((CEntity*)VEH(veh)->pPassengers[i]);
		//- rouz edit (Claude)
#endif
//- rouz edit (ChatGPT)
		SetCullMode(rwCULLMODECULLNONE);
	}
	// Route peds through the wrapper so reflection rendering does not advance render-only animation
	//+ rouz edit (ChatGPT)
#ifdef REVC_SOFTWARE_POLYGONS
	if(e->IsPed())
		RenderSoftwarePed((CPed*)e);
	else
#endif
		Entity_Render((CEntity*)e);
	//- rouz edit (ChatGPT)

	if(Entity_IsVehicle(ENT(e))){
		ENT(e)->bImBeingRendered = true;
		VisibilityPlugins_RenderAlphaAtomics();
		ENT(e)->bImBeingRendered = false;
		SetCullMode(rwCULLMODECULLBACK);
	}

	Entity_RemoveLighting((CEntity*)e, resetLights);

	POP_RENDERGROUP();
}

void
Renderer_RenderFirstPersonVehicle(void)
{
	if(Renderer_m_pFirstPersonVehicle == nil)
		return;
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
	Renderer_RenderOneNonRoad((CEntity*)Renderer_m_pFirstPersonVehicle); // rouz edit (Claude)
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
}

static bool IsRoad(CEntity *e) { return Entity_IsBuilding(ENT(e)) && ((SimpleModelInfoC*)ModelRegistry_Get(ENT(e)->m_modelIndex))->simple.m_wetRoadReflection; } // rouz edit (Claude)

//+ rouz edit (ChatGPT)
#define HIGH_ALTITUDE_STATIC_MAP_RENDER_Z 40.0f

typedef struct HighAltitudeStaticMapInstance
{
	SimpleModelInfoC *modelInfo; // rouz edit (Claude)
	CVector position;
} HighAltitudeStaticMapInstance; // rouz edit (Claude)

static bool gbUseHighAltitudeStaticMapDistance;
static int32 gNumHighAltitudeStaticMapInstances;
static HighAltitudeStaticMapInstance gaHighAltitudeStaticMapInstances[NUMVISIBLEENTITIES];

static bool
ShouldScanFarStaticMapEntities(void)
{
	return (*Camera_GetPositionPtr()).z > HIGH_ALTITUDE_STATIC_MAP_RENDER_Z;
}

static bool
IsLowStaticMapEntity(CEntity *e)
{
	if(!(Entity_IsBuilding(ENT(e)) || Entity_IsObject(ENT(e)) || Entity_IsDummy(ENT(e))) || ENT(e)->bIsBIGBuilding)
		return false;

	CColModel *col = ((CColModel*)ModelRegistry_Collision(ModelRegistry_Get(ENT(e)->m_modelIndex))); // rouz edit (ChatGPT)
	return col && EntityPos(e).z + col->boundingBox.max.z <= HIGH_ALTITUDE_STATIC_MAP_RENDER_Z;
}

static bool
IsHighAltitudeStaticMapEntity(CEntity *e)
{
	if(!(Entity_IsBuilding(ENT(e)) || Entity_IsObject(ENT(e)) || Entity_IsDummy(ENT(e))) || ENT(e)->bIsBIGBuilding)
		return false;

	SimpleModelInfoC *mi = (SimpleModelInfoC*)ModelRegistry_Get(ENT(e)->m_modelIndex); // rouz edit (ChatGPT)
	if(mi->simple.m_drawLast || mi->simple.m_additive || mi->simple.m_noZwrite || ENT(e)->bDrawLast)
		return false;

	return Entity_IsObject(ENT(e)) ? IsLowStaticMapEntity(e) : true;
}

static bool
ShouldForceHighAltitudeStaticMapEntity(CEntity *e)
{
	return IsHighAltitudeStaticMapEntity(e);
}

//+ rouz edit (Claude)
// Whether the forced high-altitude distance applies, in the far scan and also in the near scans while the camera is high,
// so an entity doesn't switch between its LOD and its forced detailed model at the edge of the near region
static bool
UseHighAltitudeStaticMapDistance(void)
{
	return gbUseHighAltitudeStaticMapDistance || ShouldScanFarStaticMapEntities();
}
//- rouz edit (Claude)

static float
GetHighAltitudeLodDistance(CEntity *e, SimpleModelInfoC *mi, float dist) // rouz edit (Claude)
{
	if(UseHighAltitudeStaticMapDistance() && ShouldForceHighAltitudeStaticMapEntity(e)){ // rouz edit (Claude)
		float largestLodDist = SimpleModel_LargestDistance(mi->simple.m_lodDistances, mi->simple.m_numAtomics, mi->simple.m_firstDamaged, mi->simple.m_isDamaged, Camera_GetLODDistMultiplier()); // rouz edit (ChatGPT)
		if(dist > largestLodDist)
			// Delegate the distance to the C implementation
			return Visibility_HighAltitudeLodDistance(largestLodDist);
	}
	return dist;
}

static void
MarkHighAltitudeStaticMapInstance(CEntity *e)
{
	if(!UseHighAltitudeStaticMapDistance() || !ShouldForceHighAltitudeStaticMapEntity(e) || // rouz edit (Claude)
	   gNumHighAltitudeStaticMapInstances >= NUMVISIBLEENTITIES)
		return;

	SimpleModelInfoC *mi = (SimpleModelInfoC*)ModelRegistry_Get(ENT(e)->m_modelIndex); // rouz edit (ChatGPT)
	for(int32 i = 0; i < gNumHighAltitudeStaticMapInstances; i++)
		if(gaHighAltitudeStaticMapInstances[i].modelInfo == mi &&
		   VMagSqr(VSub(gaHighAltitudeStaticMapInstances[i].position, EntityPos(e))) < 1.0f)
			return;

	gaHighAltitudeStaticMapInstances[gNumHighAltitudeStaticMapInstances].modelInfo = mi;
	gaHighAltitudeStaticMapInstances[gNumHighAltitudeStaticMapInstances].position = EntityPos(e);
	gNumHighAltitudeStaticMapInstances++;
}

static bool
IsHighAltitudeStaticMapInstanceQueued(SimpleModelInfoC *mi, CVector position) // rouz edit (Claude)
{
	for(int32 i = 0; i < gNumHighAltitudeStaticMapInstances; i++)
		if(gaHighAltitudeStaticMapInstances[i].modelInfo == mi &&
		   VMagSqr(VSub(gaHighAltitudeStaticMapInstances[i].position, position)) < 1.0f)
			return true;
	return false;
}
//- rouz edit (ChatGPT)

void
Renderer_RenderRoads(void)
{
	int i;
	CEntity *e;

	PUSH_RENDERGROUP("CRenderer::RenderRoads");
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	SetCullMode(rwCULLMODECULLBACK);
	// Use the complete C lighting owner and its borrowed SDK handles
	Lights_DeActivateDirectional();
	// Use the complete C lighting owner and its borrowed SDK handles
	Lights_SetAmbientColours();

	for(i = 0; i < Renderer_ms_nNoOfVisibleEntities; i++){
		e = Renderer_ms_aVisibleEntityPtrs[i];
		if(IsRoad(e))
			Renderer_RenderOneRoad(e);
	}
	POP_RENDERGROUP();
}

//+ rouz edit (Claude)
static bool PutIntoSortedVehicleList(CVehicle *veh)
{
	if(VEH(veh)->m_vehType == VEHICLE_TYPE_BOAT){
		int mode = Camera_GetActiveCamMode();
		if(mode == CAMERA_MODE_WHEELCAM ||
		   mode == CAMERA_MODE_1STPERSON && Camera_GetLookDirection() != LOOKING_FORWARD && Camera_GetLookDirection() != LOOKING_BEHIND ||
		   VisibilityPlugins_GetClumpAlpha((RpClump*)ENT(veh)->m_rwObject) != 255)
			return false;
		return true;
	}else
		return ENT(veh)->bTouchingWater;
}
//- rouz edit (Claude)

//+ rouz edit (ChatGPT)
#if defined(REVC_SOFTWARE_POLYGONS) && defined(EXTENDED_PIPELINES) && defined(LIBRW)
static bool IsVisibleToSoftwareEnvMap(CEntity *entity)
{
	// Test the entity bound against the reflection camera frustum
	if(!entity || !entity->m_rwObject || !entity->bIsVisible ||
	   entity->bRemoveFromWorld || !CustomPipes::EnvMapCam)
		return false;
	rw::Sphere sphere;
	CVector centre = entity->GetBoundCentre();
	sphere.center.x = centre.x;
	sphere.center.y = centre.y;
	sphere.center.z = centre.z;
	sphere.radius = entity->GetBoundRadius();
	return CustomPipes::EnvMapCam->frustumTestSphere(&sphere) != rw::Camera::SPHEREOUTSIDE;
}

//+ rouz edit (ChatGPT)
static void StoreSoftwareReflectionPoleShadow(CEntity *entity)
{
	// Register cached shadows for reflection-visible streetlight and signal poles
	if(!entity)
		return;
	// Compare model indices at runtime because model IDs are assigned while loading
	//+ rouz edit (ChatGPT)
	int modelIndex = entity->GetModelIndex();
	if(modelIndex == MI_TRAFFICLIGHTS)
		CShadows::StoreShadowForPole(entity, 2.957f, 0.147f, 0.0f, 16.0f, 0.4f, 0);
	else if(modelIndex == MI_TRAFFICLIGHTS_MIAMI)
		CShadows::StoreShadowForPole(entity, 4.819f, 1.315f, 0.0f, 16.0f, 0.4f, 0);
	else if(modelIndex == MI_TRAFFICLIGHTS_TWOVERTICAL)
		CShadows::StoreShadowForPole(entity, 7.503f, 0.0f, 0.0f, 16.0f, 0.4f, 0);
	else if(modelIndex == MI_SINGLESTREETLIGHTS1)
		CShadows::StoreShadowForPole(entity, 0.744f, 0.0f, 0.0f, 16.0f, 0.4f, 0);
	else if(modelIndex == MI_SINGLESTREETLIGHTS2)
		CShadows::StoreShadowForPole(entity, 0.043f, 0.0f, 0.0f, 16.0f, 0.4f, 0);
	else if(modelIndex == MI_SINGLESTREETLIGHTS3)
		CShadows::StoreShadowForPole(entity, 1.143f, 0.145f, 0.0f, 16.0f, 0.4f, 0);
	else if(modelIndex == MI_DOUBLESTREETLIGHTS)
		CShadows::StoreShadowForPole(entity, 0.0f, -0.048f, 0.0f, 16.0f, 0.4f, 0);
	//- rouz edit (ChatGPT)
}
//- rouz edit (ChatGPT)

//+ rouz edit (ChatGPT)
static bool IsQueuedForSoftwareUnderwaterFade(CEntity *entity)
{
	// Find underwater entities already queued for the pass rendered beneath transparent water
	// Reject a missing entity before searching the visibility list
	if(!entity)
		return false;
	// Search the queued underwater entries for this entity
	// Use the C linked-list functions and node types
	//+ rouz edit (ChatGPT)
	CSortedLink *node;
	//- rouz edit (ChatGPT)
	for(node = VisibilityPlugins_m_alphaUnderwaterEntityList.head.next;
	    node != &VisibilityPlugins_m_alphaUnderwaterEntityList.tail; node = node->next)
		// Access the object payload through the C list node
		//+ rouz edit (ChatGPT)
		if(node->item.object == entity)
		//- rouz edit (ChatGPT)
			return true;
	// Report when no underwater fade entry matches
	return false;
}
//- rouz edit (ChatGPT)

//+ rouz edit (ChatGPT)
static int CompareEntityInfoByDistance(const void *leftValue, const void *rightValue)
{
	// Order reflection entities from nearest to farthest before reverse drawing
	const EntityInfo *left = (const EntityInfo*)leftValue;
	const EntityInfo *right = (const EntityInfo*)rightValue;
	if(left->sort < right->sort)
		return -1;
	if(left->sort > right->sort)
		return 1;
	return 0;
}
//- rouz edit (ChatGPT)
#endif
//- rouz edit (ChatGPT)

//+ rouz edit (ChatGPT)
#ifdef REVC_SOFTWARE_POLYGONS
//+ rouz edit (ChatGPT)
static RwObject *GetSoftwareVehicleAtomicCB(RwObject *object, void *data)
{
	// Select render-enabled vehicle component atomics for matching alpha setup
	RpAtomic *atomic = (RpAtomic*)object;
	if(RwObjectGetType(object) == rpATOMIC && (RpAtomicGetFlags(atomic) & rpATOMICRENDER))
		*(RpAtomic**)data = atomic;
	return object;
}

static void RenderSoftwareAutomobileEffects(CVehicle *vehicle)
{
	// Reproduce the rotor transparency normally prepared by CAutomobile::Render
	if(!vehicle || !vehicle->IsCar() || !vehicle->IsRealHeli())
		return;
	CAutomobile *automobile = (CAutomobile*)vehicle;
	const int rotorAlpha = (int)((1.5f - Min(1.7f*Max(automobile->m_aWheelSpeed[1], 0.0f)/0.22f, 1.5f))*255.0f);
	const int blurAlpha = (int)(Max(1.5f*automobile->m_aWheelSpeed[1]/0.22f - 0.4f, 0.0f)*150.0f);
	RpAtomic *atomic = nil;
	if(automobile->m_aCarNodes[CAR_BONNET]){
		RwFrameForAllObjects(automobile->m_aCarNodes[CAR_BONNET], GetSoftwareVehicleAtomicCB, &atomic);
		if(atomic)
			vehicle->SetComponentAtomicAlpha(atomic, Min(rotorAlpha, 255));
	}
	atomic = nil;
	if(automobile->m_aCarNodes[CAR_BOOT]){
		RwFrameForAllObjects(automobile->m_aCarNodes[CAR_BOOT], GetSoftwareVehicleAtomicCB, &atomic);
		if(atomic)
			vehicle->SetComponentAtomicAlpha(atomic, Min(rotorAlpha, 255));
	}
	atomic = nil;
	if(automobile->m_aCarNodes[CAR_WINDSCREEN]){
		RwFrameForAllObjects(automobile->m_aCarNodes[CAR_WINDSCREEN], GetSoftwareVehicleAtomicCB, &atomic);
		if(atomic)
			vehicle->SetComponentAtomicAlpha(atomic, Min(blurAlpha, 150));
	}
	atomic = nil;
	if(automobile->m_aCarNodes[CAR_BUMP_REAR]){
		RwFrameForAllObjects(automobile->m_aCarNodes[CAR_BUMP_REAR], GetSoftwareVehicleAtomicCB, &atomic);
		if(atomic)
			vehicle->SetComponentAtomicAlpha(atomic, Min(blurAlpha, 150));
	}
}

static void RenderSoftwarePed(CPed *ped)
{
	// Reuse the current minigun pose during the additional reflection camera pass
	if(!ped)
		return;
#if defined(EXTENDED_PIPELINES) && defined(LIBRW)
	if(CustomPipes::bRenderingEnvMap && ped->IsPlayer()){
		CPlayerPed *player = (CPlayerPed*)ped;
		const float gunSpinSpeed = player->m_fGunSpinSpeed;
		player->m_fGunSpinSpeed = 0.0f;
		ped->Render();
		player->m_fGunSpinSpeed = gunSpinSpeed;
		return;
	}
#endif
	// Keep ordinary software-camera rendering on the standard animation path
	ped->Render();
}
//+ rouz edit (ChatGPT)
static bool IsSoftwareVehicleOccupant(CPed *ped)
{
	// Match CPed::Render's in-vehicle condition while leaving exit animations in the ped pass
	return ped && ped->bInVehicle && ped->m_pMyVehicle &&
		ped->m_nPedState != PED_EXIT_CAR && ped->m_nPedState != PED_DRAG_FROM_CAR;
}
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
#endif
//- rouz edit (ChatGPT)

void
Renderer_RenderEverythingBarRoads(void)
{
	int i;
	CEntity *e;
	EntityInfo ei;

	PUSH_RENDERGROUP("CRenderer::RenderEverythingBarRoads");
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	SetCullMode(rwCULLMODECULLBACK);
	// Use the C linked-list functions and node types
	//+ rouz edit (ChatGPT)
	CSortedLinkList_Clear(&gSortedVehiclesAndPeds);
	//- rouz edit (ChatGPT)

	for(i = 0; i < Renderer_ms_nNoOfVisibleEntities; i++){
		e = Renderer_ms_aVisibleEntityPtrs[i];

		if(IsRoad(e))
			continue;

#ifdef EXTENDED_PIPELINES
		if(CustomPipes_IsRenderingEnvMap() && (Entity_IsPed(ENT(e)) || Entity_IsVehicle(ENT(e))))
			continue;
#endif
		//+ rouz edit (ChatGPT)
		// Let the software reflection pass gather props from its own camera frustum
#if defined(REVC_SOFTWARE_POLYGONS) && defined(EXTENDED_PIPELINES) && defined(LIBRW)
		if(CustomPipes::bRenderingEnvMap && e->IsObject())
			continue;
#endif
		//- rouz edit (ChatGPT)

		if(Entity_IsVehicle(ENT(e)) ||
		   Entity_IsPed(ENT(e)) && VisibilityPlugins_GetClumpAlpha((RpClump*)ENT(e)->m_rwObject) != 255){
			if(Entity_IsVehicle(ENT(e)) && PutIntoSortedVehicleList((CVehicle*)e)){
				// Access the object payload through the C list node
				//+ rouz edit (ChatGPT)
				ei.object = e;
				//- rouz edit (ChatGPT)
				ei.sort = VMagSqr(VSub(Renderer_ms_vecCameraPosition, EntityPos(e)));
				// Use the C linked-list functions and node types
				//+ rouz edit (ChatGPT)
				CSortedLinkList_InsertSorted(&gSortedVehiclesAndPeds, &ei);
				//- rouz edit (ChatGPT)
			}else{
				if(!VisibilityPlugins_InsertEntityIntoSortedList(e, VMag(VSub(Renderer_ms_vecCameraPosition, EntityPos(e))))){
					printf("Ran out of space in alpha entity list");
					Renderer_RenderOneNonRoad(e);
				}
			}
		}else
			Renderer_RenderOneNonRoad(e);
	}
	POP_RENDERGROUP();
}

void
Renderer_RenderBoats(void)
{
	// Use the C linked-list functions and node types
	//+ rouz edit (ChatGPT)
	CSortedLink *node;
	//- rouz edit (ChatGPT)

	PUSH_RENDERGROUP("CRenderer::RenderBoats");
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	SetCullMode(rwCULLMODECULLBACK);
	//+ rouz edit (ChatGPT)
	// Gather reflection-camera boats independently from the main camera visibility list
#if defined(REVC_SOFTWARE_POLYGONS) && defined(EXTENDED_PIPELINES) && defined(LIBRW)
	if(CustomPipes::bRenderingEnvMap && CustomPipes::EnvMapCam){
		CVehiclePool *vehiclePool = Pools_GetVehiclePool();
		if(vehiclePool)
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			for(int32 i = 0; i < CPool_GetSize(vehiclePool); i++){
				// Access raw storage through the C store or pool API
				CVehicle *vehicle = ((CVehicle*)CPool_GetSlot(vehiclePool, i));
			//- rouz edit (ChatGPT)
				if(vehicle && vehicle->IsBoat() && IsVisibleToSoftwareEnvMap(vehicle)){
					// Add the Skimmer's seaplane shadow to the reflection-only effect queue
					//+ rouz edit (ChatGPT)
					if(vehicle->GetModelIndex() == MI_SKIMMER)
						CustomPipes::StoreVehicleShadowForEnvMap(vehicle, VEH_SHD_TYPE_SEAPLANE);
					//- rouz edit (ChatGPT)
					RenderSoftwareVehicle(vehicle);
				}
			}
		POP_RENDERGROUP();
		return;
	}
#endif
	//- rouz edit (ChatGPT)

#ifdef NEW_RENDERER
	int i;
	CEntity *e;
	EntityInfo ei;
	if(gbNewRenderer){
		// Use the C linked-list functions and node types
		//+ rouz edit (ChatGPT)
		CSortedLinkList_Clear(&gSortedVehiclesAndPeds);
		//- rouz edit (ChatGPT)
		// not the real thing
		for(i = 0; i < Renderer_ms_nNoOfVisibleVehicles; i++){
			e = Renderer_ms_aVisibleVehiclePtrs[i];
			if(Entity_IsVehicle(ENT(e)) && PutIntoSortedVehicleList((CVehicle*)e)){
				// Access the object payload through the C list node
				//+ rouz edit (ChatGPT)
				ei.object = e;
				//- rouz edit (ChatGPT)
				ei.sort = VMagSqr(VSub(Renderer_ms_vecCameraPosition, EntityPos(e)));
				// Use the C linked-list functions and node types
				//+ rouz edit (ChatGPT)
				CSortedLinkList_InsertSorted(&gSortedVehiclesAndPeds, &ei);
				//- rouz edit (ChatGPT)
			}
		}
	}
#endif

	for(node = gSortedVehiclesAndPeds.tail.prev;
	    node != &gSortedVehiclesAndPeds.head;
	    node = node->prev){
		// Access the object payload through the C list node
		//+ rouz edit (ChatGPT)
		CVehicle *v = (CVehicle*)node->item.object;
		//- rouz edit (ChatGPT)
		//+ rouz edit (ChatGPT)
#ifdef REVC_SOFTWARE_POLYGONS
		// Submit boat clumps through the CPU renderer
		RenderSoftwareVehicle(v);
#else
		Renderer_RenderOneNonRoad((CEntity*)v); // rouz edit (Claude)
#endif
		//- rouz edit (ChatGPT)
	}
	//+ rouz edit (ChatGPT)
#ifdef REVC_SOFTWARE_POLYGONS
	// Submit translucent boats omitted from the sorted boat list
	for(int32 i = 0; i < Renderer_ms_nNoOfVisibleVehicles; i++){
		CEntity *entity = Renderer_ms_aVisibleVehiclePtrs[i];
		if(entity && entity->IsVehicle() && entity->m_rwObject && ((CVehicle*)entity)->IsBoat() &&
		   !PutIntoSortedVehicleList((CVehicle*)entity))
			RenderSoftwareVehicle((CVehicle*)entity);
	}
#endif
	//- rouz edit (ChatGPT)
	POP_RENDERGROUP();
}

#ifdef NEW_RENDERER
#ifndef LIBRW
#error "Need librw for EXTENDED_PIPELINES"
#endif
#include "WaterLevel.h"

enum {
	// blend passes
	PASS_NOZ,	// no z-write
	PASS_ADD,	// additive
	PASS_BLEND	// normal blend
};

// rouz edit (Claude): SetStencilState moved to custompipes.cpp as WorldRender_SetStencilState

void
Renderer_RenderOneBuilding(CEntity *ent, float camdist)
{
	if(ENT(ent)->m_rwObject == nil)
		return;

	ENT(ent)->bImBeingRendered = true;	// TODO: this seems wrong, but do we even need it?

	assert(RwObjectGetType(ENT(ent)->m_rwObject) == rpATOMIC);
	RpAtomic *atomic = (RpAtomic*)ENT(ent)->m_rwObject;
	SimpleModelInfoC *mi = (SimpleModelInfoC*)ModelRegistry_Get(ENT(ent)->m_modelIndex); // rouz edit (ChatGPT)
	// Select the world blend pass from the building model flags
	//+ rouz edit (ChatGPT)
	int pass = PASS_BLEND;
	if(mi->simple.m_additive)	// very questionable
		pass = PASS_ADD;
	if(mi->simple.m_noZwrite)
		pass = PASS_NOZ;
	//- rouz edit (ChatGPT)
	//+ rouz edit (ChatGPT)
#ifdef REVC_SOFTWARE_POLYGONS
	// Preserve the building blend mode and distance-fade LOD on the CPU path
	//+ rouz edit (ChatGPT)
	uint32 alpha = 255;
	RpGeometry *originalGeometry = nil;
	if(ent->bDistanceFade){
		RpAtomic *lodAtomic = mi->GetAtomicFromDistance(camdist-FADE_DISTANCE);
		float fadeFactor = (SimpleModel_LargestDistance(mi->m_lodDistances, mi->m_numAtomics, mi->m_firstDamaged, mi->m_isDamaged, TheCamera.LODDistMultiplier)-(camdist-FADE_DISTANCE))/FADE_DISTANCE; // rouz edit (ChatGPT)
		// Delegate the limit to the C implementation
		fadeFactor = General_ClampFloat(fadeFactor, 0.0f, 1.0f);
		alpha = (uint32)(mi->m_alpha*fadeFactor);
		if(alpha < 255 && lodAtomic){
			RpGeometry *fadeGeometry = RpAtomicGetGeometry(lodAtomic);
			if(fadeGeometry){
				originalGeometry = RpAtomicGetGeometry(atomic);
				if(fadeGeometry != originalGeometry)
					RpAtomicSetGeometry(atomic, fadeGeometry, rpATOMICSAMEBOUNDINGSPHERE);
			}else
				alpha = 255;
		}else
			alpha = 255;
	}
	const rw::uint32 oldVertexAlpha = rw::GetRenderState(rw::VERTEXALPHA);
	const rw::uint32 oldDepthWrite = rw::GetRenderState(rw::ZWRITEENABLE);
	const rw::uint32 oldSourceBlend = rw::GetRenderState(rw::SRCBLEND);
	const rw::uint32 oldDestinationBlend = rw::GetRenderState(rw::DESTBLEND);
	// Match the alpha and depth-write settings used by the corresponding blend pass
	if(alpha < 255)
		RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND,
		(void*)(pass == PASS_ADD ? rwBLENDONE : rwBLENDINVSRCALPHA));
	if(pass == PASS_NOZ || alpha < 255)
		RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
	SoftwarePolygons::RenderAtomic(atomic, (int)alpha);
	// Restore the selected LOD geometry and render states after this building
	if(originalGeometry)
		RpAtomicSetGeometry(atomic, originalGeometry, rpATOMICSAMEBOUNDINGSPHERE);
	rw::SetRenderState(rw::VERTEXALPHA, oldVertexAlpha);
	rw::SetRenderState(rw::ZWRITEENABLE, oldDepthWrite);
	rw::SetRenderState(rw::SRCBLEND, oldSourceBlend);
	rw::SetRenderState(rw::DESTBLEND, oldDestinationBlend);
	//- rouz edit (ChatGPT)
	ent->bImBeingRendered = false;
	return;
#endif
	//- rouz edit (ChatGPT)

	if(ENT(ent)->bDistanceFade){
		RpAtomic *lodatm;
		uint32 alpha;

		lodatm = SimpleModelInfo_GetAtomicFromDistance(mi, camdist - FADE_DISTANCE);
		// Delegate the alpha of the distance fade to the C implementation
		alpha = RendererLogic_DistanceFadeAlpha(mi->simple.m_alpha, SimpleModel_LargestDistance(mi->simple.m_lodDistances, mi->simple.m_numAtomics, mi->simple.m_firstDamaged, mi->simple.m_isDamaged, Camera_GetLODDistMultiplier()), camdist, FADE_DISTANCE);

		if(alpha == 255 || lodatm == nil) // rouz edit (ChatGPT)
			WorldRender_AtomicFirstPass(atomic, pass);
		else{
			// not quite sure what this is about, do we have to do that?
			RpGeometry *geo = RpAtomicGetGeometry(lodatm);
			if(geo != RpAtomicGetGeometry(atomic))
				RpAtomicSetGeometry(atomic, geo, rpATOMICSAMEBOUNDINGSPHERE);
			WorldRender_AtomicFullyTransparent(atomic, pass, alpha);
		}
	}else
		WorldRender_AtomicFirstPass(atomic, pass);

	ENT(ent)->bImBeingRendered = false;	// TODO: this seems wrong, but do we even need it?
}

//+ rouz edit (ChatGPT)
#if defined(REVC_SOFTWARE_POLYGONS) && defined(EXTENDED_PIPELINES) && defined(LIBRW)
//+ rouz edit (ChatGPT)
static void RenderSoftwareReflectionBuildingPool(CPool *pool, int pass, const CVector &cameraPosition)
//- rouz edit (ChatGPT)
{
	// Draw loaded building atomics visible only from the reflection camera
	if(!pool)
		return;
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	for(int i = 0; i < CPool_GetSize(pool); i++){
		// Access raw storage through the C store or pool API
		CEntity *entity = ((CEntity*)CPool_GetSlot(pool, i));
	//- rouz edit (ChatGPT)
		if(!IsVisibleToSoftwareEnvMap(entity) || RwObjectGetType(entity->m_rwObject) != rpATOMIC)
			continue;
		if(!entity->bOffscreen &&
		   (entity->bIsBIGBuilding || entity->m_scanCode == World_GetCurrentScanCode()))
			continue;
		if(!IsAreaVisible(entity->m_area))
			continue;

		CSimpleModelInfo *modelInfo = (CSimpleModelInfo*)((CBaseModelInfo*)ModelRegistry_Get(entity->GetModelIndex())); // rouz edit (ChatGPT)
		if(!modelInfo)
			continue;
		if(modelInfo->GetModelType() == MITYPE_TIME){
			CTimeModelInfo *timeInfo = (CTimeModelInfo*)modelInfo;
			if(!Clock_GetIsTimeInRange(timeInfo->m_timeData.timeOn, timeInfo->m_timeData.timeOff)){ // rouz edit (ChatGPT)
				int32 otherModel = timeInfo->m_timeData.otherTimeModelID; // rouz edit (ChatGPT)
				if(otherModel == -1 || ((CBaseModelInfo*)ModelRegistry_Get(otherModel))->GetRwObject()) // rouz edit (ChatGPT)
					continue;
			}
		}

		const float distance = (cameraPosition - entity->GetPosition()).Magnitude();
		const bool roadsPass = entity->bIsBIGBuilding || IsRoad(entity);
		if((pass == 0) != roadsPass)
			continue;
		if(entity->bIsBIGBuilding){
			CSimpleModelInfo *nonLOD = (CSimpleModelInfo*)modelInfo->m_atomics[2]; // rouz edit (ChatGPT)
			// Keep the LOD visible until the queued non-LOD has completely faded in
			if(nonLOD && nonLOD->GetRwObject() && nonLOD->m_alpha == 255 && IsHighAltitudeStaticMapInstanceQueued(nonLOD, entity->GetPosition())) // rouz edit (Claude)
				continue;
			if(distance < (modelInfo->m_lodDistances[2] * TheCamera.LODDistMultiplier) && distance < LOD_DISTANCE){ // rouz edit (ChatGPT)
				if(nonLOD == nil || (nonLOD->GetRwObject() && nonLOD->m_alpha == 255))
					continue;
				if(nonLOD->GetModelType() == MITYPE_TIME){
					CTimeModelInfo *timeNonLOD = (CTimeModelInfo*)nonLOD;
					int32 otherModel = timeNonLOD->m_timeData.otherTimeModelID; // rouz edit (ChatGPT)
					if(otherModel != -1 && ((CBaseModelInfo*)ModelRegistry_Get(otherModel))->GetRwObject()) // rouz edit (ChatGPT)
						continue;
				}
			}
		}

		RpAtomic *drawAtomic = (SimpleModel_FirstAtomicIndex(modelInfo->m_lodDistances, distance, TheCamera.LODDistMultiplier) < 0 ? nil : modelInfo->m_atomics[0]); // rouz edit (ChatGPT)
		if(!drawAtomic && !modelInfo->m_noFade)
			drawAtomic = (SimpleModel_FirstAtomicIndex(modelInfo->m_lodDistances, distance - FADE_DISTANCE, TheCamera.LODDistMultiplier) < 0 ? nil : modelInfo->m_atomics[0]); // rouz edit (ChatGPT)
		if(!drawAtomic)
			continue;
		RpAtomic *atomic = (RpAtomic*)entity->m_rwObject;
		RpGeometry *savedGeometry = RpAtomicGetGeometry(atomic);
		if(RpAtomicGetGeometry(drawAtomic) != savedGeometry)
			RpAtomicSetGeometry(atomic, RpAtomicGetGeometry(drawAtomic), rpATOMICSAMEBOUNDINGSPHERE);
		const bool savedDistanceFade = entity->bDistanceFade;
		entity->bDistanceFade = false;
		Renderer_RenderOneBuilding(entity, distance);
		entity->bDistanceFade = savedDistanceFade;
		if(RpAtomicGetGeometry(atomic) != savedGeometry)
			RpAtomicSetGeometry(atomic, savedGeometry, rpATOMICSAMEBOUNDINGSPHERE);
	}
}

static void RenderSoftwareReflectionBuildings(int pass)
{
	// Use the auxiliary camera position to select visible static building LODs
	if(!CustomPipes::bRenderingEnvMap || !CustomPipes::EnvMapCam ||
	   !CustomPipes::EnvMapCam->getFrame())
		return;
	const CVector cameraPosition(CustomPipes::EnvMapCam->getFrame()->getLTM()->pos);
	RenderSoftwareReflectionBuildingPool(Pools_GetBuildingPool(), pass, cameraPosition);
	RenderSoftwareReflectionBuildingPool(Pools_GetTreadablePool(), pass, cameraPosition);
}
#endif
//- rouz edit (ChatGPT)

void
Renderer_RenderWorld(int pass)
{
	int i;
	CEntity *e;
	// Use the C linked-list functions and node types
	//+ rouz edit (ChatGPT)
	CSortedLink *node;
	//- rouz edit (ChatGPT)

	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)TRUE);
	SetCullMode(rwCULLMODECULLBACK);
	// Use the complete C lighting owner and its borrowed SDK handles
	Lights_DeActivateDirectional();
	// Use the complete C lighting owner and its borrowed SDK handles
	Lights_SetAmbientColours();

	// Temporary...have to figure out sorting better
	switch(pass){
	case 0:
		// Roads
		PUSH_RENDERGROUP("CRenderer::RenderWorld - Roads");
		RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
		for(i = 0; i < Renderer_ms_nNoOfVisibleBuildings; i++){
			e = Renderer_ms_aVisibleBuildingPtrs[i];
			if(ENT(e)->bIsBIGBuilding || IsRoad(e))
				Renderer_RenderOneBuilding(e, 0.0f); // rouz edit (Claude)
		}
		for(node = VisibilityPlugins_m_alphaBuildingList.tail.prev;
		    node != &VisibilityPlugins_m_alphaBuildingList.head;
		    node = node->prev){
			// Access the object payload through the C list node
			//+ rouz edit (ChatGPT)
			e = (CEntity*)node->item.object;
			//- rouz edit (ChatGPT)
			if(ENT(e)->bIsBIGBuilding || IsRoad(e))
				Renderer_RenderOneBuilding(e, node->item.sort);
		}
		// Include reflection-only roads and distant building LODs
		//+ rouz edit (ChatGPT)
#if defined(REVC_SOFTWARE_POLYGONS) && defined(EXTENDED_PIPELINES) && defined(LIBRW)
		RenderSoftwareReflectionBuildings(0);
#endif
		//- rouz edit (ChatGPT)
		POP_RENDERGROUP();
		break;
	case 1:
		// Opaque
		PUSH_RENDERGROUP("CRenderer::RenderWorld - Opaque");
		RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
		for(i = 0; i < Renderer_ms_nNoOfVisibleBuildings; i++){
			e = Renderer_ms_aVisibleBuildingPtrs[i];
			if(!(ENT(e)->bIsBIGBuilding || IsRoad(e)))
				Renderer_RenderOneBuilding(e, 0.0f); // rouz edit (Claude)
		}
		for(node = VisibilityPlugins_m_alphaBuildingList.tail.prev;
		    node != &VisibilityPlugins_m_alphaBuildingList.head;
		    node = node->prev){
			// Access the object payload through the C list node
			//+ rouz edit (ChatGPT)
			e = (CEntity*)node->item.object;
			//- rouz edit (ChatGPT)
			if(!(ENT(e)->bIsBIGBuilding || IsRoad(e)))
				Renderer_RenderOneBuilding(e, node->item.sort);
		}
		// Include reflection-only opaque building atomics
		//+ rouz edit (ChatGPT)
#if defined(REVC_SOFTWARE_POLYGONS) && defined(EXTENDED_PIPELINES) && defined(LIBRW)
		RenderSoftwareReflectionBuildings(1);
#endif
		//- rouz edit (ChatGPT)
		// Now we have iterated through all visible buildings (unsorted and sorted)
		// and the transparency list is done.

		RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
		RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, FALSE);
		WorldRender_RenderBlendPass(PASS_NOZ);
		RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
		POP_RENDERGROUP();
		break;
	case 2:
		// Transparent
		PUSH_RENDERGROUP("CRenderer::RenderWorld - Transparent");
		RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
		RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
		WorldRender_RenderBlendPass(PASS_ADD);
		RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
		WorldRender_RenderBlendPass(PASS_BLEND);
		POP_RENDERGROUP();
		break;
	}
}

void
Renderer_RenderPeds(void)
{
	int i;
	CEntity *e;

	PUSH_RENDERGROUP("CRenderer::RenderPeds");
	//+ rouz edit (ChatGPT)
	// Gather reflection-camera peds independently from the main camera visibility list
#if defined(REVC_SOFTWARE_POLYGONS) && defined(EXTENDED_PIPELINES) && defined(LIBRW)
	if(CustomPipes::bRenderingEnvMap && CustomPipes::EnvMapCam){
		CPedPool *pedPool = Pools_GetPedPool();
		if(pedPool)
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			for(i = 0; i < CPool_GetSize(pedPool); i++){
				// Access raw storage through the C store or pool API
				CPed *ped = ((CPed*)CPool_GetSlot(pedPool, i));
			//- rouz edit (ChatGPT)
				if(IsVisibleToSoftwareEnvMap(ped))
					Renderer_RenderOneNonRoad(ped);
			}
		POP_RENDERGROUP();
		return;
	}
#endif
	//- rouz edit (ChatGPT)
	for(i = 0; i < Renderer_ms_nNoOfVisibleVehicles; i++){
		e = Renderer_ms_aVisibleVehiclePtrs[i];
		if(Entity_IsPed(ENT(e)))
			Renderer_RenderOneNonRoad(e);
	}
	POP_RENDERGROUP();
}

void
Renderer_RenderVehicles(void)
{
	int i;
	CEntity *e;
	EntityInfo ei;
	// Use the C linked-list functions and node types
	//+ rouz edit (ChatGPT)
	CSortedLink *node;
	//- rouz edit (ChatGPT)

	PUSH_RENDERGROUP("CRenderer::RenderVehicles");
	// not the real thing
	for(i = 0; i < Renderer_ms_nNoOfVisibleVehicles; i++){
		e = Renderer_ms_aVisibleVehiclePtrs[i];
		if(!Entity_IsVehicle(ENT(e)))
			continue;
		if(PutIntoSortedVehicleList((CVehicle*)e))
			continue;	// boats handled elsewhere
		// Access the object payload through the C list node
		//+ rouz edit (ChatGPT)
		ei.object = e;
		//- rouz edit (ChatGPT)
		ei.sort = VMagSqr(VSub(Renderer_ms_vecCameraPosition, EntityPos(e)));
		// Use the C linked-list functions and node types
		//+ rouz edit (ChatGPT)
		CSortedLinkList_InsertSorted(&gSortedVehiclesAndPeds, &ei);
		//- rouz edit (ChatGPT)
	}

	for(node = gSortedVehiclesAndPeds.tail.prev;
	    node != &gSortedVehiclesAndPeds.head;
	    node = node->prev)
		// Access the object payload through the C list node
		//+ rouz edit (ChatGPT)
		Renderer_RenderOneNonRoad((CEntity*)node->item.object);
		//- rouz edit (ChatGPT)
	POP_RENDERGROUP();
}

//+ rouz edit (ChatGPT)
#ifdef REVC_SOFTWARE_POLYGONS
static void RenderSoftwareVehicleOccupant(CPed *ped)
{
	// Skip missing peds and peds that are not seated in this vehicle
	if(!ped || (ped->m_nPedState != PED_DRIVING && !IsSoftwareVehicleOccupant(ped))) // rouz edit (ChatGPT)
		return;
	// Respect the independent pedestrian stage for seated occupants
	if(!SoftwarePolygons::renderPedsStage.load(std::memory_order_relaxed)) // rouz edit (ChatGPT)
		return; // rouz edit (ChatGPT)
	// Respect the existing debug switch for pedestrians drawn through vehicle seats
	//+ rouz edit (ChatGPT)
#ifndef FINAL
	if(gbDontRenderPeds)
		return;
#endif
	//- rouz edit (ChatGPT)
	// Draw seated peds here because the ordinary pedestrian pass skips them
	//+ rouz edit (ChatGPT)
	const uint32 oldRenderPedInCar = ped->bRenderPedInCar;
	ped->bRenderPedInCar = true;
	RenderSoftwarePed(ped); // rouz edit (ChatGPT)
	ped->bRenderPedInCar = oldRenderPedInCar;
	//- rouz edit (ChatGPT)
}

static void RenderSoftwareVehicle(CVehicle *vehicle)
{
	// Skip vehicles without renderable geometry
	if(!vehicle || !vehicle->m_rwObject)
		return;
	// Respect the vehicle stage in every software vehicle pass
	if(!SoftwarePolygons::renderVehiclesStage.load(std::memory_order_relaxed)) // rouz edit (ChatGPT)
		return; // rouz edit (ChatGPT)
	// Respect the renderer's debug visibility switch in every software vehicle pass
	//+ rouz edit (ChatGPT)
#ifndef FINAL
	if(gbDontRenderVehicles)
		return;
#endif
	//- rouz edit (ChatGPT)
	// Preserve CPlane::Render hiding planes during cutscenes
	//+ rouz edit (ChatGPT)
	if(vehicle->IsPlane() && Cutscene_IsRunning()) // rouz edit (ChatGPT)
		return;
	//- rouz edit (ChatGPT)
	// Preserve the caller's culling state while drawing both sides of vehicle meshes
	//+ rouz edit (ChatGPT)
	const rw::uint32 oldCullMode = rw::GetRenderState(rw::CULLMODE);
	rw::SetRenderState(rw::CULLMODE, rw::CULLNONE);
	//- rouz edit (ChatGPT)
	// Render distant atomic vehicle LODs with the regular entity lighting
	//+ rouz edit (ChatGPT)
	if(RwObjectGetType(vehicle->m_rwObject) == rpATOMIC){
		const bool resetLights = vehicle->SetupLighting();
		// Draw seated occupants before the distant vehicle body
		//+ rouz edit (ChatGPT)
		RenderSoftwareVehicleOccupant(vehicle->pDriver);
		for(int passenger = 0; passenger < 8; passenger++)
			RenderSoftwareVehicleOccupant(vehicle->pPassengers[passenger]);
		//- rouz edit (ChatGPT)
		// Apply the current paint colors before rasterizing the distant body
		//+ rouz edit (ChatGPT)
		CBaseModelInfo *modelInfo = ((CBaseModelInfo*)ModelRegistry_Get(vehicle->GetModelIndex())); // rouz edit (ChatGPT)
		if(modelInfo && modelInfo->GetModelType() == MITYPE_VEHICLE){
			((CVehicleModelInfo*)modelInfo)->SetVehicleColour(vehicle->m_currentColour1, vehicle->m_currentColour2);
		}
		//- rouz edit (ChatGPT)
		// Preserve vehicle visibility callbacks while the installed atomic pipeline targets the CPU framebuffer
		vehicle->Render(); // rouz edit (ChatGPT)
		vehicle->RemoveLighting(resetLights);
		rw::SetRenderState(rw::CULLMODE, oldCullMode);
		return;
	}
	//- rouz edit (ChatGPT)
	// Skip other RenderWare object types
	if(RwObjectGetType(vehicle->m_rwObject) != rpCLUMP){
		rw::SetRenderState(rw::CULLMODE, oldCullMode);
		return;
	}
	// Rotate helicopter rotor frames when the software clump path bypasses CHeli::Render
	//+ rouz edit (ChatGPT)
	bool renderingReflection = false;
#if defined(EXTENDED_PIPELINES) && defined(LIBRW)
	renderingReflection = CustomPipes::bRenderingEnvMap;
#endif
	// Keep reflection-only rotor poses temporary so the extra camera pass cannot advance simulation state
	//+ rouz edit (ChatGPT)
	RwFrame *reflectionTopRotor = nil;
	RwFrame *reflectionBackRotor = nil;
	RwFrame *reflectionRhinoTurret = nil;
	RwFrame *reflectionDodoPropeller = nil;
	RwFrame *reflectionDodoRudder = nil;
	RwFrame *reflectionPlaneTopRotor = nil;
	RwFrame *reflectionPlaneBackRotor = nil;
	RwFrame *reflectionRealHeliRotors[4] = { nil, nil, nil, nil };
	RwMatrix savedTopRotorMatrix;
	RwMatrix savedBackRotorMatrix;
	RwMatrix savedRhinoTurretMatrix;
	RwMatrix savedDodoPropellerMatrix;
	RwMatrix savedDodoRudderMatrix;
	RwMatrix savedPlaneTopRotorMatrix;
	RwMatrix savedPlaneBackRotorMatrix;
	RwMatrix savedRealHeliRotorMatrices[4];
	if(vehicle->IsHeli()){
		CHeli *heli = (CHeli*)vehicle;
		CMatrix rotorMatrix;
		CVector rotorPosition;
		if(renderingReflection){
			reflectionTopRotor = heli->m_aHeliNodes[HELI_TOPROTOR];
			reflectionBackRotor = heli->m_aHeliNodes[HELI_BACKROTOR];
			if(reflectionTopRotor){
				RwMatrixCopy(&savedTopRotorMatrix, RwFrameGetMatrix(reflectionTopRotor));
				rotorMatrix.Attach(RwFrameGetMatrix(reflectionTopRotor));
				rotorPosition = rotorMatrix.GetPosition();
				rotorMatrix.SetRotateZ(heli->m_fRotorRotation);
				rotorMatrix.Translate(rotorPosition);
				rotorMatrix.UpdateRW();
				RwFrameUpdateObjects(reflectionTopRotor);
			}
			if(reflectionBackRotor){
				RwMatrixCopy(&savedBackRotorMatrix, RwFrameGetMatrix(reflectionBackRotor));
				rotorMatrix.Attach(RwFrameGetMatrix(reflectionBackRotor));
				rotorPosition = rotorMatrix.GetPosition();
				rotorMatrix.SetRotateX(heli->m_fRotorRotation);
				rotorMatrix.Translate(rotorPosition);
				rotorMatrix.UpdateRW();
				RwFrameUpdateObjects(reflectionBackRotor);
			}
		}else{
			rotorMatrix.Attach(RwFrameGetMatrix(heli->m_aHeliNodes[HELI_TOPROTOR]));
			rotorPosition = rotorMatrix.GetPosition();
			rotorMatrix.SetRotateZ(heli->m_fRotorRotation);
			rotorMatrix.Translate(rotorPosition);
			rotorMatrix.UpdateRW();
			rotorMatrix.Attach(RwFrameGetMatrix(heli->m_aHeliNodes[HELI_BACKROTOR]));
			rotorPosition = rotorMatrix.GetPosition();
			rotorMatrix.SetRotateX(heli->m_fRotorRotation);
			rotorMatrix.Translate(rotorPosition);
			rotorMatrix.UpdateRW();
			heli->m_fRotorRotation += 3.14f/6.5f;
			if(heli->m_fRotorRotation > 6.28f)
				heli->m_fRotorRotation -= 6.28f;
		}
	}
	//- rouz edit (ChatGPT)
	// Draw seated occupants with the vehicle lighting before the body
	//+ rouz edit (ChatGPT)
	const bool resetLights = vehicle->SetupLighting();
	RenderSoftwareVehicleOccupant(vehicle->pDriver);
	for(int passenger = 0; passenger < 8; passenger++)
		RenderSoftwareVehicleOccupant(vehicle->pPassengers[passenger]);
	//- rouz edit (ChatGPT)
	// Apply the current paint colors before rasterizing shared vehicle materials
	//+ rouz edit (ChatGPT)
	CBaseModelInfo *modelInfo = ((CBaseModelInfo*)ModelRegistry_Get(vehicle->GetModelIndex())); // rouz edit (ChatGPT)
	if(modelInfo && modelInfo->GetModelType() == MITYPE_VEHICLE){
		((CVehicleModelInfo*)modelInfo)->SetVehicleColour(vehicle->m_currentColour1, vehicle->m_currentColour2);
	}
	//- rouz edit (ChatGPT)
	// Keep the wheels-only cheat from drawing boat hulls while retaining the patrol boat propeller
	//+ rouz edit (ChatGPT)
	if(CVehicle::bWheelsOnlyCheat && vehicle->IsBoat()){
		CBoat *boat = (CBoat*)vehicle;
		boat->m_nSetPieceExtendedRangeTime = (*Timer_GetTimeInMilliseconds()) + 3000;
		if((boat->GetModelIndex() == MI_PREDATOR || boat->GetModelIndex() == MI_REEFER) && boat->m_aBoatNodes[BOAT_MOVING]){
			RpAtomic *propeller = nil;
			RwFrameForAllObjects(boat->m_aBoatNodes[BOAT_MOVING], GetSoftwareVehicleAtomicCB, &propeller);
			if(propeller)
				SoftwarePolygons::RenderAtomic((rw::Atomic*)propeller);
		}
		vehicle->RemoveLighting(resetLights);
		rw::SetRenderState(rw::CULLMODE, oldCullMode);
		return;
	}
	//- rouz edit (ChatGPT)
	// Match the automobile wheels-only cheat in the software clump path
	//+ rouz edit (ChatGPT)
	if(CVehicle::bWheelsOnlyCheat && vehicle->IsCar()){
		CAutomobile *automobile = (CAutomobile*)vehicle;
		const int wheelNodes[] = { CAR_WHEEL_RB, CAR_WHEEL_LB, CAR_WHEEL_RF, CAR_WHEEL_LF, CAR_WHEEL_RM, CAR_WHEEL_LM };
		for(int wheel = 0; wheel < 6; wheel++){
			if(!automobile->m_aCarNodes[wheelNodes[wheel]])
				continue;
			// Use the C helper and retain the original typed SDK result
			RwObject *object = ((RwObject*)GetFirstObject(automobile->m_aCarNodes[wheelNodes[wheel]]));
			if(object)
				SoftwarePolygons::RenderAtomic((rw::Atomic*)object);
		}
		vehicle->RemoveLighting(resetLights);
		rw::SetRenderState(rw::CULLMODE, oldCullMode);
		return;
	}
	//- rouz edit (ChatGPT)
	// Apply reflection-only vehicle part poses after wheel-cheat exits so every saved matrix is restored
	//+ rouz edit (ChatGPT)
	if(renderingReflection && vehicle->GetModelIndex() == MI_RHINO){
		CAutomobile *tank = (CAutomobile*)vehicle;
		reflectionRhinoTurret = tank->m_aCarNodes[CAR_WINDSCREEN];
		if(reflectionRhinoTurret){
			RwMatrixCopy(&savedRhinoTurretMatrix, RwFrameGetMatrix(reflectionRhinoTurret));
			CMatrix turretMatrix;
			turretMatrix.Attach(RwFrameGetMatrix(reflectionRhinoTurret));
			CVector turretPosition = turretMatrix.GetPosition();
			turretMatrix.SetRotateZ(tank->m_fCarGunLR);
			turretMatrix.Translate(turretPosition);
			turretMatrix.UpdateRW();
			RwFrameUpdateObjects(reflectionRhinoTurret);
		}
	}
	if(renderingReflection && vehicle->GetModelIndex() == MI_DODO){
		CAutomobile *dodo = (CAutomobile*)vehicle;
		CMatrix partMatrix;
		CVector partPosition;
		reflectionDodoPropeller = dodo->m_aCarNodes[CAR_WINDSCREEN];
		if(reflectionDodoPropeller){
			RwMatrixCopy(&savedDodoPropellerMatrix, RwFrameGetMatrix(reflectionDodoPropeller));
			partMatrix.Attach(RwFrameGetMatrix(reflectionDodoPropeller));
			partPosition = partMatrix.GetPosition();
			partMatrix.SetRotateY(dodo->m_fPropellerRotation);
			partMatrix.Translate(partPosition);
			partMatrix.UpdateRW();
			RwFrameUpdateObjects(reflectionDodoPropeller);
		}
		reflectionDodoRudder = dodo->m_aCarNodes[CAR_BOOT];
		if(reflectionDodoRudder && Damage_GetDoorStatus(&dodo->Damage, DOOR_BOOT) != DOOR_STATUS_MISSING){
			RwMatrixCopy(&savedDodoRudderMatrix, RwFrameGetMatrix(reflectionDodoRudder));
			partMatrix.Attach(RwFrameGetMatrix(reflectionDodoRudder));
			partPosition = partMatrix.GetPosition();
			partMatrix.SetRotate(0.0f, 0.0f, -dodo->m_fSteerAngle);
			partMatrix.Rotate(0.0f, Sin(dodo->m_fSteerAngle)*DEGTORAD(22.0f), 0.0f);
			partMatrix.Translate(partPosition);
			partMatrix.UpdateRW();
			RwFrameUpdateObjects(reflectionDodoRudder);
		}else
			reflectionDodoRudder = nil;
	}
	// Spin the airport chopper rotors for reflection-only visibility without advancing their angle
	//+ rouz edit (ChatGPT)
#ifdef CPLANE_ROTORS
	if(renderingReflection && vehicle->GetModelIndex() == MI_CHOPPER){
		CPlane *plane = (CPlane*)vehicle;
		CMatrix rotorMatrix;
		CVector rotorPosition;
		reflectionPlaneTopRotor = plane->m_aPlaneNodes[PLANE_TOPROTOR];
		if(reflectionPlaneTopRotor){
			RwMatrixCopy(&savedPlaneTopRotorMatrix, RwFrameGetMatrix(reflectionPlaneTopRotor));
			rotorMatrix.Attach(RwFrameGetMatrix(reflectionPlaneTopRotor));
			rotorPosition = rotorMatrix.GetPosition();
			rotorMatrix.SetRotateZ(plane->m_fRotorRotation);
			rotorMatrix.Translate(rotorPosition);
			rotorMatrix.UpdateRW();
			RwFrameUpdateObjects(reflectionPlaneTopRotor);
		}
		reflectionPlaneBackRotor = plane->m_aPlaneNodes[PLANE_BACKROTOR];
		if(reflectionPlaneBackRotor){
			RwMatrixCopy(&savedPlaneBackRotorMatrix, RwFrameGetMatrix(reflectionPlaneBackRotor));
			rotorMatrix.Attach(RwFrameGetMatrix(reflectionPlaneBackRotor));
			rotorPosition = rotorMatrix.GetPosition();
			rotorMatrix.SetRotateX(plane->m_fRotorRotation);
			rotorMatrix.Translate(rotorPosition);
			rotorMatrix.UpdateRW();
			RwFrameUpdateObjects(reflectionPlaneBackRotor);
		}
	}
#endif
	//- rouz edit (ChatGPT)
	// Rotate the four rotor components on automobile-based helicopters for this reflection only
	//+ rouz edit (ChatGPT)
	if(renderingReflection && vehicle->IsCar() && ((CAutomobile*)vehicle)->IsRealHeli()){
		CAutomobile *heli = (CAutomobile*)vehicle;
		const int rotorNodes[4] = { CAR_BONNET, CAR_WINDSCREEN, CAR_BOOT, CAR_BUMP_REAR };
		const float rotorAngles[4] = {
			heli->m_aWheelRotation[1], -heli->m_aWheelRotation[1],
			heli->m_aWheelRotation[3], -heli->m_aWheelRotation[3]
		};
		for(int rotor = 0; rotor < 4; rotor++){
			reflectionRealHeliRotors[rotor] = heli->m_aCarNodes[rotorNodes[rotor]];
			if(!reflectionRealHeliRotors[rotor])
				continue;
			RwMatrixCopy(&savedRealHeliRotorMatrices[rotor], RwFrameGetMatrix(reflectionRealHeliRotors[rotor]));
			CMatrix rotorMatrix;
			rotorMatrix.Attach(RwFrameGetMatrix(reflectionRealHeliRotors[rotor]));
			CVector rotorPosition = rotorMatrix.GetPosition();
			if(rotor < 2)
				rotorMatrix.SetRotateZ(rotorAngles[rotor]);
			else
				rotorMatrix.SetRotateX(rotorAngles[rotor]);
			rotorMatrix.Translate(rotorPosition);
			rotorMatrix.UpdateRW();
			RwFrameUpdateObjects(reflectionRealHeliRotors[rotor]);
		}
	}
	//- rouz edit (ChatGPT)
	//- rouz edit (ChatGPT)
	// Preserve the extended range of boat and bike set pieces when bypassing their Render overrides
	//+ rouz edit (ChatGPT)
	if(vehicle->IsBike() || vehicle->IsBoat())
		vehicle->m_nSetPieceExtendedRangeTime = (*Timer_GetTimeInMilliseconds()) + 3000;
	//- rouz edit (ChatGPT)
	// Restore rotor alpha before submitting the automobile clump
	//+ rouz edit (ChatGPT)
	RenderSoftwareAutomobileEffects(vehicle);
	//- rouz edit (ChatGPT)
	// Submit the clump and its deferred translucent parts to the CPU rasterizer
	//+ rouz edit (ChatGPT)
	RpClump *clump = (RpClump*)vehicle->m_rwObject;
	CVisibilityPlugins::SetupVehicleVariables(clump);
	CVisibilityPlugins::InitAlphaAtomicList();
	SoftwarePolygons::RenderVehicleClump(clump);
	CVisibilityPlugins::RenderAlphaAtomics();
	//+ rouz edit (ChatGPT)
#ifdef NEW_RENDERER
	// Preserve the legacy boat hull mask when the software renderer bypasses CBoat::Render
	if(!gbNewRenderer && vehicle->IsBoat())
#else
	// Preserve boat hull masking when the software renderer bypasses CBoat::Render
	if(vehicle->IsBoat())
#endif
		((CBoat*)vehicle)->RenderWaterOutPolys();
	//- rouz edit (ChatGPT)
	// Restore reflection-only helicopter rotor matrices before the main camera continues rendering
	//+ rouz edit (ChatGPT)
	if(reflectionTopRotor){
		RwMatrixCopy(RwFrameGetMatrix(reflectionTopRotor), &savedTopRotorMatrix);
		RwFrameUpdateObjects(reflectionTopRotor);
	}
	if(reflectionBackRotor){
		RwMatrixCopy(RwFrameGetMatrix(reflectionBackRotor), &savedBackRotorMatrix);
		RwFrameUpdateObjects(reflectionBackRotor);
	}
	// Restore the main-view turret matrix after drawing the reflection-only Rhino pose
	//+ rouz edit (ChatGPT)
	if(reflectionRhinoTurret){
		RwMatrixCopy(RwFrameGetMatrix(reflectionRhinoTurret), &savedRhinoTurretMatrix);
		RwFrameUpdateObjects(reflectionRhinoTurret);
	}
	if(reflectionDodoPropeller){
		RwMatrixCopy(RwFrameGetMatrix(reflectionDodoPropeller), &savedDodoPropellerMatrix);
		RwFrameUpdateObjects(reflectionDodoPropeller);
	}
	if(reflectionDodoRudder){
		RwMatrixCopy(RwFrameGetMatrix(reflectionDodoRudder), &savedDodoRudderMatrix);
		RwFrameUpdateObjects(reflectionDodoRudder);
	}
	// Restore the airport chopper's temporary reflection rotor pose
	//+ rouz edit (ChatGPT)
	if(reflectionPlaneTopRotor){
		RwMatrixCopy(RwFrameGetMatrix(reflectionPlaneTopRotor), &savedPlaneTopRotorMatrix);
		RwFrameUpdateObjects(reflectionPlaneTopRotor);
	}
	if(reflectionPlaneBackRotor){
		RwMatrixCopy(RwFrameGetMatrix(reflectionPlaneBackRotor), &savedPlaneBackRotorMatrix);
		RwFrameUpdateObjects(reflectionPlaneBackRotor);
	}
	//- rouz edit (ChatGPT)
	// Restore the automobile helicopter rotor frames after the reflection draw
	//+ rouz edit (ChatGPT)
	for(int rotor = 0; rotor < 4; rotor++)
		if(reflectionRealHeliRotors[rotor]){
			RwMatrixCopy(RwFrameGetMatrix(reflectionRealHeliRotors[rotor]), &savedRealHeliRotorMatrices[rotor]);
			RwFrameUpdateObjects(reflectionRealHeliRotors[rotor]);
		}
	//- rouz edit (ChatGPT)
	//- rouz edit (ChatGPT)
	//- rouz edit (ChatGPT)
	vehicle->RemoveLighting(resetLights);
	rw::SetRenderState(rw::CULLMODE, oldCullMode);
	//- rouz edit (ChatGPT)
}
#endif

//+ rouz edit (ChatGPT)
#ifdef REVC_SOFTWARE_POLYGONS
static void RenderSoftwareReflectionObject(CObject *object)
{
	// Skip missing, hidden, or non-renderable reflection props
	if(!object || !object->m_rwObject || object->bDoNotRender)
		return;
	// Preserve temporary vehicle paint without running object gameplay effects
	if(object->m_nRefModelIndex != -1 && object->ObjectCreatedBy == TEMP_OBJECT && object->bUseVehicleColours){
		CBaseModelInfo *modelInfo = ((CBaseModelInfo*)ModelRegistry_Get(object->m_nRefModelIndex)); // rouz edit (ChatGPT)
		if(modelInfo && modelInfo->GetModelType() == MITYPE_VEHICLE)
			((CVehicleModelInfo*)modelInfo)->SetVehicleColour(object->m_colour1, object->m_colour2);
	}
	// Draw the base entity only so this extra camera pass cannot spawn gameplay particles
	const bool resetLights = object->SetupLighting();
	object->CEntity::Render_Impl();
	object->RemoveLighting(resetLights);
}
#endif
//- rouz edit (ChatGPT)

void
Renderer_RenderSoftwareVehicles(void)
{
#ifdef REVC_SOFTWARE_POLYGONS
	//+ rouz edit (ChatGPT)
	// Gather reflection-camera vehicles independently from the main camera visibility list
#if defined(EXTENDED_PIPELINES) && defined(LIBRW)
	if(CustomPipes::bRenderingEnvMap && CustomPipes::EnvMapCam){
		CVehiclePool *vehiclePool = Pools_GetVehiclePool();
		if(vehiclePool)
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			for(int i = 0; i < CPool_GetSize(vehiclePool); i++){
				// Access raw storage through the C store or pool API
				CVehicle *vehicle = ((CVehicle*)CPool_GetSlot(vehiclePool, i));
			//- rouz edit (ChatGPT)
				if(vehicle && !vehicle->IsBoat() && IsVisibleToSoftwareEnvMap(vehicle))
					RenderSoftwareVehicle(vehicle);
			}
		return;
	}
#endif
	//- rouz edit (ChatGPT)
	// Submit visible vehicle clumps and distant atomic LODs through the CPU path
	for(int i = 0; i < Renderer_ms_nNoOfVisibleVehicles; i++){
		CEntity *entity = Renderer_ms_aVisibleVehiclePtrs[i];
		if(!entity || !entity->IsVehicle() || !entity->m_rwObject)
			continue;
		// Keep sorted water-touching cars in software reflections while preserving the main-pass split
		//+ rouz edit (ChatGPT)
		CVehicle *vehicle = (CVehicle*)entity;
		bool renderInReflection = false;
#if defined(EXTENDED_PIPELINES) && defined(LIBRW)
		renderInReflection = CustomPipes::bRenderingEnvMap;
#endif
		if(vehicle->IsBoat() || (PutIntoSortedVehicleList(vehicle) && !renderInReflection))
			continue;
		RenderSoftwareVehicle(vehicle);
		//- rouz edit (ChatGPT)
	}
#endif
}
//- rouz edit (ChatGPT)

//+ rouz edit (ChatGPT)
#if defined(REVC_SOFTWARE_POLYGONS) && defined(EXTENDED_PIPELINES) && defined(LIBRW)
//+ rouz edit (ChatGPT)
static void RegisterSoftwareReflectionLightPool(CPool *pool)
//- rouz edit (ChatGPT)
{
	// Gather light sources from loaded entities visible to the reflection camera
	if(!pool)
		return;
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	for(int i = 0; i < CPool_GetSize(pool); i++){
		// Access raw storage through the C store or pool API
		CEntity *entity = ((CEntity*)CPool_GetSlot(pool, i));
	//- rouz edit (ChatGPT)
		if(IsVisibleToSoftwareEnvMap(entity))
			CCoronas::ProcessLightsForEnvMap(entity);
	}
}
#endif

void
Renderer_RegisterSoftwareReflectionLights(void)
{
	// Collect reflection-camera point lights before any geometry is shaded
#if defined(REVC_SOFTWARE_POLYGONS) && defined(EXTENDED_PIPELINES) && defined(LIBRW)
	if(!CustomPipes::bRenderingEnvMap || !CustomPipes::EnvMapCam)
		return;
	RegisterSoftwareReflectionLightPool(Pools_GetBuildingPool());
	RegisterSoftwareReflectionLightPool(Pools_GetTreadablePool());
	RegisterSoftwareReflectionLightPool(Pools_GetPedPool());
	RegisterSoftwareReflectionLightPool(Pools_GetVehiclePool());
	RegisterSoftwareReflectionLightPool(Pools_GetObjectPool());
#endif
}

void
Renderer_RenderSoftwareReflectionEntities(void)
{
	// Render reflection-camera actors and props in one back-to-front order
	PUSH_RENDERGROUP("CRenderer::RenderSoftwareReflectionEntities");
#if defined(REVC_SOFTWARE_POLYGONS) && defined(EXTENDED_PIPELINES) && defined(LIBRW)
	if(CustomPipes::bRenderingEnvMap && CustomPipes::EnvMapCam && CustomPipes::EnvMapCam->getFrame()){
		static EntityInfo entities[NUMVISIBLEENTITIES];
		int entityCount = 0;
		const CVector cameraPosition(CustomPipes::EnvMapCam->getFrame()->getLTM()->pos);
		const CVector cameraRight(CustomPipes::EnvMapCam->getFrame()->getLTM()->right);
		CPedPool *pedPool = Pools_GetPedPool();
		CVehiclePool *vehiclePool = Pools_GetVehiclePool();
		CObjectPool *objectPool = Pools_GetObjectPool();
		EntityInfo entityInfo;
		MotionBlurStreak reflectionStreaks[NUMMBLURSTREAKS];
		int reflectionStreakCount = 0;

		// Gather reflection-visible pedestrians that are not rendered as vehicle occupants
		if(pedPool)
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			for(int i = 0; i < CPool_GetSize(pedPool) && entityCount < NUMVISIBLEENTITIES; i++){
				// Access raw storage through the C store or pool API
				CPed *ped = ((CPed*)CPool_GetSlot(pedPool, i));
			//- rouz edit (ChatGPT)
				if(!ped || ped->m_nPedState == PED_DRIVING || IsSoftwareVehicleOccupant(ped) || !IsVisibleToSoftwareEnvMap(ped)) // rouz edit (ChatGPT)
					continue;
				// Add the pedestrian's ground shadow using reflection-camera visibility
				//+ rouz edit (ChatGPT)
				CustomPipes::StorePedShadowForEnvMap(ped);
				//- rouz edit (ChatGPT)
				// Access the object payload through the C sorting record
				//+ rouz edit (ChatGPT)
				entityInfo.object = ped;
				//- rouz edit (ChatGPT)
				entityInfo.sort = (cameraPosition - ped->GetPosition()).MagnitudeSqr();
				entities[entityCount++] = entityInfo;
			}

		// Gather reflection-visible cars and aircraft while leaving boats to their dedicated pass
		if(vehiclePool)
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			for(int i = 0; i < CPool_GetSize(vehiclePool) && entityCount < NUMVISIBLEENTITIES; i++){
				// Access raw storage through the C store or pool API
				CVehicle *vehicle = ((CVehicle*)CPool_GetSlot(vehiclePool, i));
			//- rouz edit (ChatGPT)
				if(!vehicle || vehicle->IsBoat() || !IsVisibleToSoftwareEnvMap(vehicle))
					continue;
				// Add reflection-only vehicle shadows without changing the main scene queue
				//+ rouz edit (ChatGPT)
				VEH_SHD_TYPE shadowType = VEH_SHD_TYPE_CAR;
				if(vehicle->IsBike())
					shadowType = VEH_SHD_TYPE_BIKE;
				else if(vehicle->IsHeli())
					shadowType = VEH_SHD_TYPE_HELI;
				else if(vehicle->GetModelIndex() == MI_RCBARON)
					shadowType = VEH_SHD_TYPE_RCPLANE;
				// Preserve the helicopter searchlight pool when only the reflection camera sees it
				//+ rouz edit (ChatGPT)
				if(vehicle->IsHeli())
					CustomPipes::StoreHeliSearchLightShadowForEnvMap((CHeli*)vehicle);
				//- rouz edit (ChatGPT)
				// Register shadows for parked vehicles visible only to the reflection camera
				CustomPipes::StoreVehicleShadowForEnvMap(vehicle, shadowType); // rouz edit (ChatGPT)
				// Register the RC Bandit's antenna when its normal pre-render pass missed it
				if(vehicle->GetModelIndex() == MI_RCBANDIT){
					CVector antennaPosition = vehicle->GetMatrix() * CVector(0.218f, -0.444f, 0.391f);
					// Queue the C reflection antenna with typed vector copies
					Antennas_RegisterOneForEnvMap((uintptr)vehicle, Antennas_BackendVector(&vehicle->GetUp()), Antennas_BackendVector(&antennaPosition), 1.0f);
				}
				//- rouz edit (ChatGPT)
				// Access the object payload through the C sorting record
				//+ rouz edit (ChatGPT)
				entityInfo.object = vehicle;
				//- rouz edit (ChatGPT)
				entityInfo.sort = (cameraPosition - vehicle->GetPosition()).MagnitudeSqr();
				entities[entityCount++] = entityInfo;
			}

		// Gather reflection-visible props into the same transparency ordering
		if(objectPool)
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			for(int i = 0; i < CPool_GetSize(objectPool) && entityCount < NUMVISIBLEENTITIES; i++){
				// Access raw storage through the C store or pool API
				CObject *object = ((CObject*)CPool_GetSlot(objectPool, i));
			//- rouz edit (ChatGPT)
				// Let queued underwater objects render before transparent reflection water
				if(IsQueuedForSoftwareUnderwaterFade(object) || !IsVisibleToSoftwareEnvMap(object))
					continue;
				// Rebuild throwable streaks omitted by the main-camera pre-render cull
				if((object->GetModelIndex() == MI_GRENADE || object->GetModelIndex() == MI_MOLOTOV) &&
				   // Enter the C motion-blur streak algorithm with the original owner expressions
				   !MotionBlurStreaks_IsRegisteredForCurrentFrame((uintptr)object) &&
				   reflectionStreakCount < NUMMBLURSTREAKS){
					CVector movement = object->m_vecMoveSpeed * TimeStep_timeStep;
					// Skip stationary throwables that would create a zero-area trail
					if(movement.MagnitudeSqr() > 0.000001f){
						MotionBlurStreak *streak = &reflectionStreaks[reflectionStreakCount++];
						streak->m_id = (uintptr)object;
						streak->m_red = object->GetModelIndex() == MI_MOLOTOV ? 0 : 100;
						streak->m_green = 100;
						streak->m_blue = object->GetModelIndex() == MI_MOLOTOV ? 0 : 100;
						CVector currentPosition = object->GetPosition();
						// Copy the original reflection sample into its plain C vector record
						streak->m_pos1[0] = MotionBlurStreaks_FromVector(currentPosition - 0.07f*cameraRight);
						// Copy the original reflection sample into its plain C vector record
						streak->m_pos2[0] = MotionBlurStreaks_FromVector(currentPosition + 0.07f*cameraRight);
						CVector previousPosition = currentPosition - movement;
						// Copy the original reflection sample into its plain C vector record
						streak->m_pos1[1] = MotionBlurStreaks_FromVector(previousPosition - 0.07f*cameraRight);
						// Copy the original reflection sample into its plain C vector record
						streak->m_pos2[1] = MotionBlurStreaks_FromVector(previousPosition + 0.07f*cameraRight);
						streak->m_isValid[0] = true;
						streak->m_isValid[1] = true;
						streak->m_isValid[2] = false;
					}
				}
				// Register pole shadows for objects that only the reflection camera can see
				//+ rouz edit (ChatGPT)
				StoreSoftwareReflectionPoleShadow(object);
				// Preserve the small ground shadow normally registered for beachballs
				if(object->GetModelIndex() == MI_BEACHBALL)
					CustomPipes::StoreBeachBallShadowForEnvMap(object);
				//- rouz edit (ChatGPT)
				// Access the object payload through the C sorting record
				//+ rouz edit (ChatGPT)
				entityInfo.object = object;
				//- rouz edit (ChatGPT)
				entityInfo.sort = (cameraPosition - object->GetPosition()).MagnitudeSqr();
				entities[entityCount++] = entityInfo;
			}

		// Sort entities in N log N time so dense reflection scenes stay affordable
		qsort(entities, entityCount, sizeof(entities[0]), CompareEntityInfoByDistance);

		// Draw farthest entities first while preserving vehicle occupant handling
		for(int i = entityCount - 1; i >= 0; i--){
			// Access the object payload through the C sorting record
			//+ rouz edit (ChatGPT)
			CEntity *entity = (CEntity*)entities[i].object;
			//- rouz edit (ChatGPT)
			if(entity->IsVehicle())
				RenderSoftwareVehicle((CVehicle*)entity);
			else if(entity->IsObject())
				RenderSoftwareReflectionObject((CObject*)entity);
			else
				Renderer_RenderOneNonRoad(entity);
		}
		// Draw the local reflection-only projectile trails with depth testing and scene fog
		if(reflectionStreakCount > 0){
			RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
			RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
			RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)TRUE);
			RwRenderStateSet(rwRENDERSTATEFOGCOLOR,
				(void*)RWRGBALONG(TimeCycle_GetFogRed(), TimeCycle_GetFogGreen(), TimeCycle_GetFogBlue(), 255));
			RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
			RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
			RwRenderStateSet(rwRENDERSTATETEXTURERASTER, nil);
			for(int i = 0; i < reflectionStreakCount; i++)
				// Enter the C motion-blur streak algorithm with the original owner expressions
				MotionBlurStreak_Render(&reflectionStreaks[i]);
			// Restore the baseline depth and fog state for following reflection effects
			RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
			RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
			RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
		}
	}
#endif
	POP_RENDERGROUP();
}
//- rouz edit (ChatGPT)

void
Renderer_RenderTransparentWater(void)
{
	int i;
	CEntity *e;

	PUSH_RENDERGROUP("CRenderer::RenderTransparentWater");
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, nil);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDZERO);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
	WorldRender_SetStencilState(2);

	//+ rouz edit (ChatGPT)
	// Cut reflection water around boats visible only to the environment camera
#if defined(REVC_SOFTWARE_POLYGONS) && defined(EXTENDED_PIPELINES) && defined(LIBRW)
	if(CustomPipes::bRenderingEnvMap && CustomPipes::EnvMapCam){
		CVehiclePool *vehiclePool = Pools_GetVehiclePool();
		if(vehiclePool)
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			for(int32 poolIndex = 0; poolIndex < CPool_GetSize(vehiclePool); poolIndex++){
				// Access raw storage through the C store or pool API
				CVehicle *vehicle = ((CVehicle*)CPool_GetSlot(vehiclePool, poolIndex));
			//- rouz edit (ChatGPT)
				if(vehicle && vehicle->IsBoat() && IsVisibleToSoftwareEnvMap(vehicle))
					((CBoat*)vehicle)->RenderWaterOutPolys();
			}
	}else
#endif
	//- rouz edit (ChatGPT)
	for(i = 0; i < Renderer_ms_nNoOfVisibleVehicles; i++){
		e = Renderer_ms_aVisibleVehiclePtrs[i];
		if(Entity_IsVehicle(ENT(e)) && (VEH(((CVehicle*)e))->m_vehType == VEHICLE_TYPE_BOAT))
			Boat_RenderWaterOutPolys((CVehicle*)e); // rouz edit (Claude)
	}

	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
	WorldRender_SetStencilState(1);

	WaterLevel_RenderTransparentWater();

	WorldRender_SetStencilState(0);
	POP_RENDERGROUP();
}

void
Renderer_ClearForFrame(void)
{
	Renderer_ms_nNoOfVisibleEntities = 0;
	Renderer_ms_nNoOfVisibleVehicles = 0;
	Renderer_ms_nNoOfVisibleBuildings = 0;
	Renderer_ms_nNoOfInVisibleEntities = 0;
	// Use the C linked-list functions and node types
	//+ rouz edit (ChatGPT)
	CSortedLinkList_Clear(&gSortedVehiclesAndPeds);
	//- rouz edit (ChatGPT)

	WorldRender_ClearBlendInsts(PASS_NOZ); // rouz edit (Claude)
	WorldRender_ClearBlendInsts(PASS_ADD); // rouz edit (Claude)
	WorldRender_ClearBlendInsts(PASS_BLEND); // rouz edit (Claude)
}
#endif

void
Renderer_RenderFadingInEntities(void)
{
	PUSH_RENDERGROUP("CRenderer::RenderFadingInEntities");
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	SetCullMode(rwCULLMODECULLBACK);
	// Use the complete C lighting owner and its borrowed SDK handles
	Lights_DeActivateDirectional();
	// Use the complete C lighting owner and its borrowed SDK handles
	Lights_SetAmbientColours();
	VisibilityPlugins_RenderFadingEntities();
	POP_RENDERGROUP();
}

void
Renderer_RenderFadingInUnderwaterEntities(void)
{
	PUSH_RENDERGROUP("CRenderer::RenderFadingInUnderwaterEntities");
	// Use the complete C lighting owner and its borrowed SDK handles
	Lights_DeActivateDirectional();
	// Use the complete C lighting owner and its borrowed SDK handles
	Lights_SetAmbientColours();
	VisibilityPlugins_RenderFadingUnderwaterEntities();
	POP_RENDERGROUP();
}

void
Renderer_RenderCollisionLines(void)
{
	int i;

	// game doesn't draw fading in entities
	// this should probably be fixed
	for(i = 0; i < Renderer_ms_nNoOfVisibleEntities; i++){
		CEntity *e = Renderer_ms_aVisibleEntityPtrs[i];
		if(General_AbsDiffBelow(EntityPos(e).x, Renderer_ms_vecCameraPosition.x, 100.0f) &&
		   General_AbsDiffBelow(EntityPos(e).y, Renderer_ms_vecCameraPosition.y, 100.0f))
			Collision_DrawColModelP(MAT(e), EntityColModel(e)); // rouz edit (Claude)
	}
}

enum Visbility
{
	VIS_INVISIBLE,
	VIS_VISIBLE,
	VIS_OFFSCREEN,
	VIS_STREAMME
};

// Time Objects can be time culled if
//   other == -1 || ((CBaseModelInfo*)ModelRegistry_Get(other))->GetRwObject() // rouz edit (ChatGPT)
// i.e. we have to draw even at the wrong time if
//   other != -1 && ((CBaseModelInfo*)ModelRegistry_Get(other))->GetRwObject() == nil // rouz edit (ChatGPT)

#define OTHERUNAVAILABLE (other != -1 && ModelInfo_GetRwObject(ModelRegistry_Get(other)) == nil) // rouz edit (Claude)
#define CANTIMECULL (!OTHERUNAVAILABLE)

int32
Renderer_SetupEntityVisibility(CEntity *ent)
{
	SimpleModelInfoC *mi = (SimpleModelInfoC*)ModelRegistry_Get(ENT(ent)->m_modelIndex); // rouz edit (ChatGPT)
	TimeModelInfoC *ti;
	int32 other;
	float dist;

	bool request = true;
	if(mi->base.m_type == MITYPE_TIME){
 		ti = (TimeModelInfoC*)mi;
		other = ti->m_timeData.otherTimeModelID; // rouz edit (ChatGPT)
		if(Clock_GetIsTimeInRange(ti->m_timeData.timeOn, ti->m_timeData.timeOff)){ // rouz edit (ChatGPT)
			// don't fade in, or between time objects
			if(CANTIMECULL)
				ti->simple.simple.m_alpha = 255;
		}else{
			// Hide if possible
			if(CANTIMECULL){
				Entity_DeleteRwObject((CEntity*)ent);
				return VIS_INVISIBLE;
			}
			// can't cull, so we'll try to draw this one, but don't request
			// it since what we really want is the other one.
			request = false;
		}
	}else{
		if(mi->base.m_type != MITYPE_SIMPLE && mi->base.m_type != MITYPE_WEAPON){
			if((CEntity*)FindPlayerVehicle() == ent && // rouz edit (Claude)
			   Camera_GetActiveCamMode() == CAMERA_MODE_1STPERSON &&
			   !(VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_BIKE && BIKE(FindPlayerVehicle())->bWheelieCam)){ // rouz edit (Claude)
				// Player's vehicle in first person mode
				CVehicle *veh = (CVehicle*)ent;
				int model = ENT(veh)->m_modelIndex;
				int direction = Camera_GetActiveCamDirectionWasLooking();
				if(direction == LOOKING_FORWARD ||
				   ENT(ent)->m_modelIndex == MI_RHINO ||
				   ENT(ent)->m_modelIndex == MI_COACH ||
				   Camera_GetInATunnelAndABigVehicle() ||
				   direction == LOOKING_BEHIND && VEH(veh)->pHandling->Flags & HANDLING_UNKNOWN){ // rouz edit (Claude)
					// rouz edit
					if (rouz.car_first_person)
						return VIS_VISIBLE;
					ENT(ent)->bNoBrightHeadLights = true;
					return VIS_OFFSCREEN;
				}

				if(direction != LOOKING_BEHIND ||
				   !(VEH(veh)->m_vehType == VEHICLE_TYPE_BOAT) || model == MI_REEFER || model == MI_TROPIC || model == MI_PREDATOR || model == MI_SKIMMER){
					Renderer_m_pFirstPersonVehicle = (CVehicle*)ent;
					ENT(ent)->bNoBrightHeadLights = false;
					return VIS_OFFSCREEN;
				}
			}

			// All sorts of Clumps
			if(ENT(ent)->m_rwObject == nil || !ENT(ent)->bIsVisible)
				return VIS_INVISIBLE;
			if(!Entity_IsOnScreen((CEntity*)ent) || Entity_IsEntityOccluded((CEntity*)ent))
				return VIS_OFFSCREEN;
			if(ENT(ent)->bDrawLast){
				dist = VMag(VSub(EntityPos(ent), Renderer_ms_vecCameraPosition));
				VisibilityPlugins_InsertEntityIntoSortedList(ent, dist);
				ENT(ent)->bDistanceFade = false;
				return VIS_INVISIBLE;
			}
			return VIS_VISIBLE;
		}
		if(ENT(ent)->bDontStream){
			if(ENT(ent)->m_rwObject == nil || !ENT(ent)->bIsVisible)
				return VIS_INVISIBLE;
			if(!Entity_IsOnScreen((CEntity*)ent) || Entity_IsEntityOccluded((CEntity*)ent))
				return VIS_OFFSCREEN;
			if(ENT(ent)->bDrawLast){
				dist = VMag(VSub(EntityPos(ent), Renderer_ms_vecCameraPosition));
				VisibilityPlugins_InsertEntityIntoSortedList(ent, dist);
				ENT(ent)->bDistanceFade = false;
				return VIS_INVISIBLE;
			}
			return VIS_VISIBLE;
		}
	}

	// Simple ModelInfo

	if(!IsAreaVisible(ENT(ent)->m_area))
		return VIS_INVISIBLE;

	dist = VMag(VSub(EntityPos(ent), Renderer_ms_vecCameraPosition));

#ifndef FIX_BUGS
	// Whatever this is supposed to do, it breaks fading for objects
	// whose draw dist is > LOD_DISTANCE-FADE_DISTANCE, i.e. 280
	// because decreasing dist here makes the object visible above LOD_DISTANCE
	// before fading normally once below LOD_DISTANCE.
	// aha! this must be a workaround for the fact that we're not taking
	// the LOD multiplier into account here anywhere
	if(LOD_DISTANCE < dist && dist < SimpleModel_LargestDistance(mi->simple.m_lodDistances, mi->simple.m_numAtomics, mi->simple.m_firstDamaged, mi->simple.m_isDamaged, Camera_GetLODDistMultiplier()) + FADE_DISTANCE) // rouz edit (ChatGPT)
		dist += SimpleModel_LargestDistance(mi->simple.m_lodDistances, mi->simple.m_numAtomics, mi->simple.m_firstDamaged, mi->simple.m_isDamaged, Camera_GetLODDistMultiplier()) - LOD_DISTANCE; // rouz edit (ChatGPT)
#endif

	if(Entity_IsObject(ENT(ent)) && ENT(ent)->bRenderDamaged)
		mi->simple.m_isDamaged = true;

	//+ rouz edit (ChatGPT)
	float lodDist = GetHighAltitudeLodDistance(ent, mi, dist);
	RpAtomic *a = SimpleModelInfo_GetAtomicFromDistance(mi, lodDist);
	//- rouz edit (ChatGPT)

	if(a){
		mi->simple.m_isDamaged = false;
		if(ENT(ent)->m_rwObject == nil)
			Entity_CreateRwObject((CEntity*)ent);
		assert(ENT(ent)->m_rwObject);
		RpAtomic *rwobj = (RpAtomic*)ENT(ent)->m_rwObject;
		// Make sure our atomic uses the right geometry and not
		// that of an atomic for another draw distance.
		if(RpAtomicGetGeometry(a) != RpAtomicGetGeometry(rwobj))
			RpAtomicSetGeometry(rwobj, RpAtomicGetGeometry(a), rpATOMICSAMEBOUNDINGSPHERE); // originally 5 (mistake?)
		SimpleModel_IncreaseAlpha(&mi->simple.m_alpha); // rouz edit (ChatGPT)
		if(ENT(ent)->m_rwObject == nil || !ENT(ent)->bIsVisible)
			return VIS_INVISIBLE;

		if(!Entity_IsOnScreen((CEntity*)ent) || Entity_IsEntityOccluded((CEntity*)ent)){
			mi->simple.m_alpha = 255;
			return VIS_OFFSCREEN;
		}

		if(mi->simple.m_alpha != 255){
			VisibilityPlugins_InsertEntityIntoSortedList(ent, dist);
			ENT(ent)->bDistanceFade = true;
			MarkHighAltitudeStaticMapInstance(ent); // rouz edit (ChatGPT)
			return VIS_INVISIBLE;
		}

		if(mi->simple.m_drawLast || ENT(ent)->bDrawLast){
			if(VisibilityPlugins_InsertEntityIntoSortedList(ent, dist)){
				ENT(ent)->bDistanceFade = false;
				MarkHighAltitudeStaticMapInstance(ent); // rouz edit (ChatGPT)
				return VIS_INVISIBLE;
			}
		}
		return VIS_VISIBLE;
	}

	// Object is not loaded, figure out what to do

	if(mi->simple.m_noFade){
		mi->simple.m_isDamaged = false;
		// request model
		if(RendererLogic_WithinStreamDistance(lodDist, SimpleModel_LargestDistance(mi->simple.m_lodDistances, mi->simple.m_numAtomics, mi->simple.m_firstDamaged, mi->simple.m_isDamaged, Camera_GetLODDistMultiplier()), STREAM_DISTANCE) && request) // rouz edit (ChatGPT)
			return VIS_STREAMME;
		return VIS_INVISIBLE;
	}

	// We might be fading

	a = SimpleModelInfo_GetAtomicFromDistance(mi, lodDist - FADE_DISTANCE); // rouz edit (ChatGPT)
	mi->simple.m_isDamaged = false;
	if(a == nil){
		// request model
		if(RendererLogic_WithinStreamDistance(lodDist - FADE_DISTANCE, SimpleModel_LargestDistance(mi->simple.m_lodDistances, mi->simple.m_numAtomics, mi->simple.m_firstDamaged, mi->simple.m_isDamaged, Camera_GetLODDistMultiplier()), STREAM_DISTANCE) && request) // rouz edit (ChatGPT)
			return VIS_STREAMME;
		return VIS_INVISIBLE;
	}

	if(ENT(ent)->m_rwObject == nil)
		Entity_CreateRwObject((CEntity*)ent);
	assert(ENT(ent)->m_rwObject);
	RpAtomic *rwobj = (RpAtomic*)ENT(ent)->m_rwObject;
	if(RpAtomicGetGeometry(a) != RpAtomicGetGeometry(rwobj))
		RpAtomicSetGeometry(rwobj, RpAtomicGetGeometry(a), rpATOMICSAMEBOUNDINGSPHERE); // originally 5 (mistake?)
	SimpleModel_IncreaseAlpha(&mi->simple.m_alpha); // rouz edit (ChatGPT)
	if(ENT(ent)->m_rwObject == nil || !ENT(ent)->bIsVisible)
		return VIS_INVISIBLE;

	if(!Entity_IsOnScreen((CEntity*)ent) || Entity_IsEntityOccluded((CEntity*)ent)){
		mi->simple.m_alpha = 255;
		return VIS_OFFSCREEN;
	}else{
		VisibilityPlugins_InsertEntityIntoSortedList(ent, dist);
		ENT(ent)->bDistanceFade = true;
		// rouz edit (ChatGPT)
		MarkHighAltitudeStaticMapInstance(ent);
		return VIS_OFFSCREEN;	// Why this?
	}
}

int32
Renderer_SetupBigBuildingVisibility(CEntity *ent)
{
	SimpleModelInfoC *mi = (SimpleModelInfoC*)ModelRegistry_Get(ENT(ent)->m_modelIndex); // rouz edit (ChatGPT)
	TimeModelInfoC *ti;
	int32 other;

	if(!IsAreaVisible(ENT(ent)->m_area))
		return VIS_INVISIBLE;

	bool request = true;
	if(mi->base.m_type == MITYPE_TIME){
		ti = (TimeModelInfoC*)mi;
		other = ti->m_timeData.otherTimeModelID; // rouz edit (ChatGPT)
		if(Clock_GetIsTimeInRange(ti->m_timeData.timeOn, ti->m_timeData.timeOff)){ // rouz edit (ChatGPT)
			// don't fade in, or between time objects
			if(CANTIMECULL)
				ti->simple.simple.m_alpha = 255;
		}else{
			// Hide if possible
			if(CANTIMECULL){
				Entity_DeleteRwObject((CEntity*)ent);
				return VIS_INVISIBLE;
			}
			// can't cull, so we'll try to draw this one, but don't request
			// it since what we really want is the other one.
			request = false;
		}
	}else if(mi->base.m_type == MITYPE_VEHICLE)
		return Entity_IsVisibleImpl((CEntity*)ent) ? VIS_VISIBLE : VIS_INVISIBLE;

	float dist = VMag(VSub(Renderer_ms_vecCameraPosition, EntityPos(ent)));
	SimpleModelInfoC *nonLOD = (SimpleModelInfoC*)mi->simple.m_atomics[2]; // rouz edit (Claude)

	// rouz edit (ChatGPT)
	//+ rouz edit (Claude)
	// Keep the LOD visible until the queued non-LOD has completely faded in, so the transition stays smooth at high altitude
	if(nonLOD && ModelInfo_GetRwObject(nonLOD) && nonLOD->simple.m_alpha == 255 && IsHighAltitudeStaticMapInstanceQueued(nonLOD, EntityPos(ent)))
		return VIS_INVISIBLE;
	//- rouz edit (Claude)

	// Find out whether to draw below near distance.
	// This is only the case if there is a non-LOD which is either not
	// loaded or not completely faded in yet.
	if(dist < (mi->simple.m_lodDistances[2] * Camera_GetLODDistMultiplier()) && dist < LOD_DISTANCE){ // rouz edit (ChatGPT)
		// No non-LOD or non-LOD is completely visible.
		if(nonLOD == nil ||
		   ModelInfo_GetRwObject(nonLOD) && nonLOD->simple.m_alpha == 255)
			return VIS_INVISIBLE;

		// But if it is a time object, we'd rather draw the wrong
		// non-LOD than the right LOD.
		if(nonLOD->base.m_type == MITYPE_TIME){
			ti = (TimeModelInfoC*)nonLOD;
			other = ti->m_timeData.otherTimeModelID; // rouz edit (ChatGPT)
			if(other != -1 && ModelInfo_GetRwObject(ModelRegistry_Get(other))) // rouz edit (Claude)
				return VIS_INVISIBLE;
		}
	}

	RpAtomic *a = (SimpleModel_FirstAtomicIndex(mi->simple.m_lodDistances, dist, Camera_GetLODDistMultiplier()) < 0 ? nil : mi->simple.m_atomics[0]); // rouz edit (ChatGPT)
	if(a){
		if(ENT(ent)->m_rwObject == nil)
			Entity_CreateRwObject((CEntity*)ent);
		assert(ENT(ent)->m_rwObject);
		RpAtomic *rwobj = (RpAtomic*)ENT(ent)->m_rwObject;

		// Make sure our atomic uses the right geometry and not
		// that of an atomic for another draw distance.
		if(RpAtomicGetGeometry(a) != RpAtomicGetGeometry(rwobj))
			RpAtomicSetGeometry(rwobj, RpAtomicGetGeometry(a), rpATOMICSAMEBOUNDINGSPHERE); // originally 5 (mistake?)
		SimpleModel_IncreaseAlpha(&mi->simple.m_alpha); // rouz edit (ChatGPT)
		if(!Entity_IsVisibleImpl((CEntity*)ent) || !Entity_GetIsOnScreenComplexImpl((CEntity*)ent) || Entity_IsEntityOccluded((CEntity*)ent)){
			mi->simple.m_alpha = 255;
			return VIS_INVISIBLE;
		}

		if(mi->simple.m_alpha != 255){
			VisibilityPlugins_InsertEntityIntoSortedList(ent, dist);
			ENT(ent)->bDistanceFade = true;
			return VIS_INVISIBLE;
		}

		if(mi->simple.m_drawLast){
			VisibilityPlugins_InsertEntityIntoSortedList(ent, dist);
			ENT(ent)->bDistanceFade = false;
			return VIS_INVISIBLE;
		}
		return VIS_VISIBLE;
	}

	if(mi->simple.m_noFade){
		Entity_DeleteRwObject((CEntity*)ent);
		return VIS_INVISIBLE;
	}


	// get faded atomic
	a = (SimpleModel_FirstAtomicIndex(mi->simple.m_lodDistances, dist - FADE_DISTANCE, Camera_GetLODDistMultiplier()) < 0 ? nil : mi->simple.m_atomics[0]); // rouz edit (ChatGPT)
	if(a == nil){
		if(ENT(ent)->bStreamBIGBuilding && dist-STREAM_DISTANCE < (mi->simple.m_lodDistances[0] * Camera_GetLODDistMultiplier()) && request){ // rouz edit (ChatGPT)
			return Entity_IsOnScreen((CEntity*)ent) ? VIS_STREAMME : VIS_INVISIBLE;
		}else{
			Entity_DeleteRwObject((CEntity*)ent);
			return VIS_INVISIBLE;
		}
	}

	// Fade...
	if(ENT(ent)->m_rwObject == nil)
		Entity_CreateRwObject((CEntity*)ent);
	assert(ENT(ent)->m_rwObject);
	RpAtomic *rwobj = (RpAtomic*)ENT(ent)->m_rwObject;
	if(RpAtomicGetGeometry(a) != RpAtomicGetGeometry(rwobj))
		RpAtomicSetGeometry(rwobj, RpAtomicGetGeometry(a), rpATOMICSAMEBOUNDINGSPHERE); // originally 5 (mistake?)
	SimpleModel_IncreaseAlpha(&mi->simple.m_alpha); // rouz edit (ChatGPT)
	if(!Entity_IsVisibleImpl((CEntity*)ent) || !Entity_GetIsOnScreenComplexImpl((CEntity*)ent) || Entity_IsEntityOccluded((CEntity*)ent)){
		mi->simple.m_alpha = 255;
		return VIS_INVISIBLE;
	}
	VisibilityPlugins_InsertEntityIntoSortedList(ent, dist);
	ENT(ent)->bDistanceFade = true;
	return VIS_INVISIBLE;
}

void
Renderer_ConstructRenderList(void)
{
	Occlusion_ProcessBeforeRendering();
#ifdef NEW_RENDERER
	if(!gbNewRenderer)
#endif
{
	Renderer_ms_nNoOfVisibleEntities = 0;
	Renderer_ms_nNoOfInVisibleEntities = 0;
}
	Renderer_ms_vecCameraPosition = (*Camera_GetPositionPtr());
	//+ rouz edit (ChatGPT)
	gNumHighAltitudeStaticMapInstances = 0;
	gbUseHighAltitudeStaticMapDistance = false;
	//- rouz edit (ChatGPT)

	// unused
	Renderer_pFullBlockedRanges = nil;
	Renderer_pEmptyBlockedRanges = Renderer_aBlockedRanges;
	for(int i = 0; i < 16; i++){
		Renderer_aBlockedRanges[i].prev = &Renderer_aBlockedRanges[i-1];
		Renderer_aBlockedRanges[i].next = &Renderer_aBlockedRanges[i+1];
	}
	Renderer_aBlockedRanges[0].prev = nil;
	Renderer_aBlockedRanges[15].next = nil;

	// unused
	TestCloseThings = 0;
	TestBigThings = 0;

	Renderer_ScanWorld();
}

//+ rouz edit (Claude)
void
LimitFrustumVector(CVector *vec1, const CVector *vec2, float l)
{
	float f;
	f = (l - vec2->z) / (vec1->z - vec2->z);
	vec1->x = f*(vec1->x - vec2->x) + vec2->x;
	vec1->y = f*(vec1->y - vec2->y) + vec2->y;
	vec1->z = f*(vec1->z - vec2->z) + vec2->z;
}
//- rouz edit (Claude)

enum Corners
{
	CORNER_CAM = 0,
	CORNER_FAR_TOPLEFT,
	CORNER_FAR_TOPRIGHT,
	CORNER_FAR_BOTRIGHT,
	CORNER_FAR_BOTLEFT,
//+ rouz edit (ChatGPT)
	CORNER_LOD_TOPLEFT,
	CORNER_LOD_TOPRIGHT,
	CORNER_LOD_BOTRIGHT,
	CORNER_LOD_BOTLEFT,
	CORNER_PRIO_TOPLEFT,
	CORNER_PRIO_TOPRIGHT,
	CORNER_PRIO_BOTRIGHT,
	CORNER_PRIO_BOTLEFT,
	CORNER_COUNT,
};

static void
SetSectorPolyPoint(RwV2d *point, const CVector *coors) // rouz edit (Claude)
{
	point->x = World_GetSectorX(coors->x); // rouz edit (Claude)
	point->y = World_GetSectorY(coors->y); // rouz edit (Claude)
}

static void
ScanSectorFrustum(CVector *vectors, int32 firstCorner, void (*scanfunc)(CPtrList *))
{
	RwV2d poly[3];
	int32 i;

	SetSectorPolyPoint(&poly[0], &vectors[CORNER_CAM]); // rouz edit (Claude)
	for(i = 0; i < 4; i++){
		SetSectorPolyPoint(&poly[1], &vectors[firstCorner + i]); // rouz edit (Claude)
		SetSectorPolyPoint(&poly[2], &vectors[firstCorner + ((i + 1) & 3)]); // rouz edit (Claude)
		Renderer_ScanSectorPoly(poly, 3, scanfunc);
	}
}
//- rouz edit (ChatGPT)

void
Renderer_ScanWorld(void)
{
	float f = RwCameraGetFarClipPlane(Camera_GetRwCamera());
	RwV2d vw = *RwCameraGetViewWindow(Camera_GetRwCamera());
	CVector vectors[CORNER_COUNT]; // rouz edit (ChatGPT)
	RwMatrix *cammatrix;

	memset(vectors, 0, sizeof(vectors));
	vectors[CORNER_FAR_TOPLEFT].x = -vw.x * f;
	vectors[CORNER_FAR_TOPLEFT].y = vw.y * f;
	vectors[CORNER_FAR_TOPLEFT].z = f;
	vectors[CORNER_FAR_TOPRIGHT].x = vw.x * f;
	vectors[CORNER_FAR_TOPRIGHT].y = vw.y * f;
	vectors[CORNER_FAR_TOPRIGHT].z = f;
	vectors[CORNER_FAR_BOTRIGHT].x = vw.x * f;
	vectors[CORNER_FAR_BOTRIGHT].y = -vw.y * f;
	vectors[CORNER_FAR_BOTRIGHT].z = f;
	vectors[CORNER_FAR_BOTLEFT].x = -vw.x * f;
	vectors[CORNER_FAR_BOTLEFT].y = -vw.y * f;
	vectors[CORNER_FAR_BOTLEFT].z = f;

	cammatrix = RwFrameGetMatrix(RwCameraGetFrame(Camera_GetRwCamera()));

	Renderer_m_pFirstPersonVehicle = nil;
	VisibilityPlugins_InitAlphaEntityList();
	World_AdvanceCurrentScanCode();

	// unused
	static CVector prevPos;
	static CVector prevFwd;
	static bool smallMovement;
	(void)smallMovement; // rouz edit (Claude): unused, as in the original
	//+ rouz edit (Claude)
	{
		// Compare the camera with its previous position and direction
		CVector camFwd;
		Camera_GetForward(&camFwd);
		smallMovement = VMagSqr(VSub(*Camera_GetPositionPtr(), prevPos)) < SQR(4.0f) &&
			camFwd.x*prevFwd.x + camFwd.y*prevFwd.y + camFwd.z*prevFwd.z > 0.98f;
		prevPos = *Camera_GetPositionPtr();
		prevFwd = camFwd;
	}
	//- rouz edit (Claude)

	//+ rouz edit (ChatGPT)
	vectors[CORNER_LOD_TOPLEFT] = VDiv(VScale(vectors[CORNER_FAR_TOPLEFT], LOD_DISTANCE), f); // rouz edit (Claude)
	vectors[CORNER_LOD_TOPRIGHT] = VDiv(VScale(vectors[CORNER_FAR_TOPRIGHT], LOD_DISTANCE), f); // rouz edit (Claude)
	vectors[CORNER_LOD_BOTRIGHT] = VDiv(VScale(vectors[CORNER_FAR_BOTRIGHT], LOD_DISTANCE), f); // rouz edit (Claude)
	vectors[CORNER_LOD_BOTLEFT] = VDiv(VScale(vectors[CORNER_FAR_BOTLEFT], LOD_DISTANCE), f); // rouz edit (Claude)

	for(int32 i = 0; i < 4; i++){
		vectors[CORNER_PRIO_TOPLEFT + i].x = vectors[CORNER_LOD_TOPLEFT + i].x * 0.2f;
		vectors[CORNER_PRIO_TOPLEFT + i].y = vectors[CORNER_LOD_TOPLEFT + i].y * 0.2f;
		vectors[CORNER_PRIO_TOPLEFT + i].z = vectors[CORNER_LOD_TOPLEFT + i].z;
	}
	RwV3dTransformPoints((RwV3d*)vectors, (RwV3d*)vectors, ARRAY_SIZE(vectors), cammatrix); // rouz edit (Claude)
	//- rouz edit (ChatGPT)

	Renderer_m_loadingPriority = false;
	if(Camera_GetActiveCamMode() == CAMERA_MODE_TOPDOWN ||
#ifdef FIX_BUGS
	   Camera_GetActiveCamMode() == CAMERA_MODE_GTACLASSIC ||
#endif
	   Camera_GetActiveCamMode() == CAMERA_MODE_TOP_DOWN_PED){
		CRect rect;
		// Initialize rectangle bounds at the former local constructor boundary
		Rect_Init(&rect);
		int x1, x2, y1, y2;
		LimitFrustumVector(&vectors[CORNER_FAR_TOPLEFT], &vectors[CORNER_CAM], -100.0f); // rouz edit (Claude)
		// Pass the native point once while retaining live coordinate reads
		const CVector *rectanglePoint0 = &vectors[CORNER_FAR_TOPLEFT]; // rouz edit (Claude)
		Rect_ContainPoint(&rect, &rectanglePoint0->x, &rectanglePoint0->y); // rouz edit (Claude)
		LimitFrustumVector(&vectors[CORNER_FAR_TOPRIGHT], &vectors[CORNER_CAM], -100.0f); // rouz edit (Claude)
		// Pass the native point once while retaining live coordinate reads
		const CVector *rectanglePoint1 = &vectors[CORNER_FAR_TOPRIGHT]; // rouz edit (Claude)
		Rect_ContainPoint(&rect, &rectanglePoint1->x, &rectanglePoint1->y); // rouz edit (Claude)
		LimitFrustumVector(&vectors[CORNER_FAR_BOTRIGHT], &vectors[CORNER_CAM], -100.0f); // rouz edit (Claude)
		// Pass the native point once while retaining live coordinate reads
		const CVector *rectanglePoint2 = &vectors[CORNER_FAR_BOTRIGHT]; // rouz edit (Claude)
		Rect_ContainPoint(&rect, &rectanglePoint2->x, &rectanglePoint2->y); // rouz edit (Claude)
		LimitFrustumVector(&vectors[CORNER_FAR_BOTLEFT], &vectors[CORNER_CAM], -100.0f); // rouz edit (Claude)
		// Pass the native point once while retaining live coordinate reads
		const CVector *rectanglePoint3 = &vectors[CORNER_FAR_BOTLEFT]; // rouz edit (Claude)
		Rect_ContainPoint(&rect, &rectanglePoint3->x, &rectanglePoint3->y); // rouz edit (Claude)
		// Delegate the range of sectors to the C implementation
		World_SectorRange(rect.left, rect.top, rect.right, rect.bottom, &x1, &y1, &x2, &y2);
		for(; x1 <= x2; x1++)
			for(int y = y1; y <= y2; y++)
				Renderer_ScanSectorList(World_GetSector(x1, y)->m_lists);
	}else{
#ifdef GTA_TRAIN
		CVehicle *train = FindPlayerTrain();
		if(train && EntityPos(train).z < 0.0f){
			// rouz edit (ChatGPT)
			ScanSectorFrustum(vectors, CORNER_LOD_TOPLEFT, Renderer_ScanSectorList_Subway);
		}else
#endif
		{
			//+ rouz edit (ChatGPT)
			if(f > LOD_DISTANCE){
				// priority
				ScanSectorFrustum(vectors, CORNER_PRIO_TOPLEFT, Renderer_ScanSectorList_Priority);

				// below LOD
				ScanSectorFrustum(vectors, CORNER_LOD_TOPLEFT, Renderer_ScanSectorList);

				// rouz edit (ChatGPT)
				if(ShouldScanFarStaticMapEntities())
					ScanSectorFrustum(vectors, CORNER_FAR_TOPLEFT, Renderer_ScanSectorList_FarStaticMapEntities);
			}else{
				ScanSectorFrustum(vectors, CORNER_FAR_TOPLEFT, Renderer_ScanSectorList);
			}
			//- rouz edit (ChatGPT)
			
#ifdef NO_ISLAND_LOADING
			if (Frontend_GetPrefsIslandLoading() == ISLAND_LOADING_HIGH) { // rouz edit (Claude)
				Renderer_ScanBigBuildingList(&World_ms_bigBuildingsList[LEVEL_BEACH]); // rouz edit (Claude)
				Renderer_ScanBigBuildingList(&World_ms_bigBuildingsList[LEVEL_MAINLAND]); // rouz edit (Claude)
			} else 
#endif
			{
#ifdef FIX_BUGS
			if(Collision_ms_collisionInMemory != LEVEL_GENERIC)
#endif
				Renderer_ScanBigBuildingList(&World_ms_bigBuildingsList[Game_currLevel]); // rouz edit (Claude)
			}
			Renderer_ScanBigBuildingList(&World_ms_bigBuildingsList[LEVEL_GENERIC]); // rouz edit (Claude)
		}
	}
	Renderer_ScanFarAwayVehicles(); // rouz edit (ChatGPT)
}

void
Renderer_RequestObjectsInFrustum(void)
{
	float f = RwCameraGetFarClipPlane(Camera_GetRwCamera());
	RwV2d vw = *RwCameraGetViewWindow(Camera_GetRwCamera());
	CVector vectors[CORNER_COUNT]; // rouz edit (ChatGPT)
	RwMatrix *cammatrix;

	memset(vectors, 0, sizeof(vectors));
	vectors[CORNER_FAR_TOPLEFT].x = -vw.x * f;
	vectors[CORNER_FAR_TOPLEFT].y = vw.y * f;
	vectors[CORNER_FAR_TOPLEFT].z = f;
	vectors[CORNER_FAR_TOPRIGHT].x = vw.x * f;
	vectors[CORNER_FAR_TOPRIGHT].y = vw.y * f;
	vectors[CORNER_FAR_TOPRIGHT].z = f;
	vectors[CORNER_FAR_BOTRIGHT].x = vw.x * f;
	vectors[CORNER_FAR_BOTRIGHT].y = -vw.y * f;
	vectors[CORNER_FAR_BOTRIGHT].z = f;
	vectors[CORNER_FAR_BOTLEFT].x = -vw.x * f;
	vectors[CORNER_FAR_BOTLEFT].y = -vw.y * f;
	vectors[CORNER_FAR_BOTLEFT].z = f;

	cammatrix = RwFrameGetMatrix(RwCameraGetFrame(Camera_GetRwCamera()));

	World_AdvanceCurrentScanCode();
	Renderer_ms_vecCameraPosition = (*Camera_GetPositionPtr());

	//+ rouz edit (ChatGPT)
	vectors[CORNER_LOD_TOPLEFT] = VDiv(VScale(vectors[CORNER_FAR_TOPLEFT], LOD_DISTANCE), f); // rouz edit (Claude)
	vectors[CORNER_LOD_TOPRIGHT] = VDiv(VScale(vectors[CORNER_FAR_TOPRIGHT], LOD_DISTANCE), f); // rouz edit (Claude)
	vectors[CORNER_LOD_BOTRIGHT] = VDiv(VScale(vectors[CORNER_FAR_BOTRIGHT], LOD_DISTANCE), f); // rouz edit (Claude)
	vectors[CORNER_LOD_BOTLEFT] = VDiv(VScale(vectors[CORNER_FAR_BOTLEFT], LOD_DISTANCE), f); // rouz edit (Claude)

	for(int32 i = 0; i < 4; i++){
		vectors[CORNER_PRIO_TOPLEFT + i].x = vectors[CORNER_LOD_TOPLEFT + i].x * 0.2f;
		vectors[CORNER_PRIO_TOPLEFT + i].y = vectors[CORNER_LOD_TOPLEFT + i].y * 0.2f;
		vectors[CORNER_PRIO_TOPLEFT + i].z = vectors[CORNER_LOD_TOPLEFT + i].z;
	}
	RwV3dTransformPoints((RwV3d*)vectors, (RwV3d*)vectors, ARRAY_SIZE(vectors), cammatrix); // rouz edit (Claude)
	//- rouz edit (ChatGPT)

	if(Camera_GetActiveCamMode() == CAMERA_MODE_TOPDOWN ||
#ifdef FIX_BUGS
	   Camera_GetActiveCamMode() == CAMERA_MODE_GTACLASSIC ||
#endif
	   Camera_GetActiveCamMode() == CAMERA_MODE_TOP_DOWN_PED){
		CRect rect;
		// Initialize rectangle bounds at the former local constructor boundary
		Rect_Init(&rect);
		int x1, x2, y1, y2;
		LimitFrustumVector(&vectors[CORNER_FAR_TOPLEFT], &vectors[CORNER_CAM], -100.0f); // rouz edit (Claude)
		// Pass the native point once while retaining live coordinate reads
		const CVector *rectanglePoint4 = &vectors[CORNER_FAR_TOPLEFT]; // rouz edit (Claude)
		Rect_ContainPoint(&rect, &rectanglePoint4->x, &rectanglePoint4->y); // rouz edit (Claude)
		LimitFrustumVector(&vectors[CORNER_FAR_TOPRIGHT], &vectors[CORNER_CAM], -100.0f); // rouz edit (Claude)
		// Pass the native point once while retaining live coordinate reads
		const CVector *rectanglePoint5 = &vectors[CORNER_FAR_TOPRIGHT]; // rouz edit (Claude)
		Rect_ContainPoint(&rect, &rectanglePoint5->x, &rectanglePoint5->y); // rouz edit (Claude)
		LimitFrustumVector(&vectors[CORNER_FAR_BOTRIGHT], &vectors[CORNER_CAM], -100.0f); // rouz edit (Claude)
		// Pass the native point once while retaining live coordinate reads
		const CVector *rectanglePoint6 = &vectors[CORNER_FAR_BOTRIGHT]; // rouz edit (Claude)
		Rect_ContainPoint(&rect, &rectanglePoint6->x, &rectanglePoint6->y); // rouz edit (Claude)
		LimitFrustumVector(&vectors[CORNER_FAR_BOTLEFT], &vectors[CORNER_CAM], -100.0f); // rouz edit (Claude)
		// Pass the native point once while retaining live coordinate reads
		const CVector *rectanglePoint7 = &vectors[CORNER_FAR_BOTLEFT]; // rouz edit (Claude)
		Rect_ContainPoint(&rect, &rectanglePoint7->x, &rectanglePoint7->y); // rouz edit (Claude)
		// Delegate the range of sectors to the C implementation
		World_SectorRange(rect.left, rect.top, rect.right, rect.bottom, &x1, &y1, &x2, &y2);
		for(; x1 <= x2; x1++)
			for(int y = y1; y <= y2; y++)
				Renderer_ScanSectorList_RequestModels(World_GetSector(x1, y)->m_lists);
	}else{
		//+ rouz edit (ChatGPT)
		if(f > LOD_DISTANCE){
			ScanSectorFrustum(vectors, CORNER_LOD_TOPLEFT, Renderer_ScanSectorList_RequestModels);
			if(ShouldScanFarStaticMapEntities())
				ScanSectorFrustum(vectors, CORNER_FAR_TOPLEFT, Renderer_ScanSectorList_RequestFarStaticMapEntityModels);
		}else{
			ScanSectorFrustum(vectors, CORNER_FAR_TOPLEFT, Renderer_ScanSectorList_RequestModels);
		}
		//- rouz edit (ChatGPT)
	}
	Renderer_ScanFarAwayVehicleModels(); // rouz edit (ChatGPT)
}

// rouz edit (Claude): CEntity and CPed SetupLighting_Impl/RemoveLighting_Impl moved to Entity.h and Ped.cpp

float
CalcNewDelta(RwV2d *a, RwV2d *b)
{
	return (b->x - a->x) / (b->y - a->y);
}

#ifdef FIX_BUGS
#define TOINT(x) ((int)Floor(x))
#else
#define TOINT(x) ((int)(x))
#endif

// Gives the lists of a sector to the function that scans them
typedef struct ScanSectorContext { void (*scanfunc)(CPtrList *); } ScanSectorContext; // rouz edit (Claude)

static void
ScanSectorCallback(int32 x, int32 y, void *context)
{
	((ScanSectorContext*)context)->scanfunc(World_GetSector(x, y)->m_lists);
}

void
Renderer_ScanSectorPoly(RwV2d *poly, int32 numVertices, void (*scanfunc)(CPtrList *))
{
	// Delegate the scan conversion of the polygon to the C implementation
	ScanSectorContext context = { scanfunc };
	RendererLogic_ScanSectorPoly((const RendererV2*)poly, numVertices, NUMSECTORS_X, NUMSECTORS_Y, ScanSectorCallback, &context);
}

void
Renderer_InsertEntityIntoList(CEntity *ent)
{
#ifdef FIX_BUGS
	if (!ENT(ent)->m_rwObject) return;
#endif

#ifdef NEW_RENDERER
	// TODO: there are more flags being checked here
	//+ rouz edit (ChatGPT)
	if(gbNewRenderer && (Entity_IsVehicle(ENT(ent)) || Entity_IsPed(ENT(ent)))){
		if(Renderer_ms_nNoOfVisibleVehicles >= NUMVISIBLEENTITIES)
			return;
		Renderer_ms_aVisibleVehiclePtrs[Renderer_ms_nNoOfVisibleVehicles++] = ent;
	}else if(gbNewRenderer && Entity_IsBuilding(ENT(ent))){
		if(Renderer_ms_nNoOfVisibleBuildings >= NUMVISIBLEENTITIES)
			return;
		Renderer_ms_aVisibleBuildingPtrs[Renderer_ms_nNoOfVisibleBuildings++] = ent;
	}else
#endif
	{
		if(Renderer_ms_nNoOfVisibleEntities >= NUMVISIBLEENTITIES)
			return;
		Renderer_ms_aVisibleEntityPtrs[Renderer_ms_nNoOfVisibleEntities++] = ent;
	}
	//- rouz edit (ChatGPT)
}

void
Renderer_ScanBigBuildingList(CPtrList *list) // rouz edit (Claude)
{
	CPtrNode *node;
	CEntity *ent;
	int vis;

	int f = (*Timer_GetFrameCounter()) & 3;
	for(node = list->first; node; node = node->next){ // rouz edit (Claude)
		ent = (CEntity*)node->item;
		if(ENT(ent)->bOffscreen || (ENT(ent)->m_randomSeed&3) != f){
			ENT(ent)->bOffscreen = true;
			vis = Renderer_SetupBigBuildingVisibility(ent);
		}else
			vis = VIS_VISIBLE;
		switch(vis){
		case VIS_VISIBLE:
			Renderer_InsertEntityIntoList(ent);
			ENT(ent)->bOffscreen = false;
			break;
		case VIS_STREAMME:
			if(!Streaming_ms_disableStreaming)
				Streaming_RequestModel(ENT(ent)->m_modelIndex, 0); // rouz edit (ChatGPT)
			break;
		}
	}
}

//+ rouz edit (ChatGPT)
void
Renderer_ScanFarAwayVehicles(void)
{
	CVehiclePool *vehiclePool = Pools_GetVehiclePool();
	CEntity *ent;
	int vis;

	if(vehiclePool == nil)
		return;

	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	for(int i = 0; i < CPool_GetSize(vehiclePool); i++){
		// Access raw storage through the C store or pool API
		ent = (CEntity*)CPool_GetSlot(vehiclePool, i); // rouz edit (Claude)
	//- rouz edit (ChatGPT)
		if(ent == nil ||
		   !ENT(ent)->bDrawFarAway ||
		   ENT(ent)->m_scanCode == World_GetCurrentScanCode())
			continue;

		ENT(ent)->m_scanCode = World_GetCurrentScanCode();
		vis = Renderer_SetupBigBuildingVisibility(ent);
		switch(vis){
		case VIS_VISIBLE:
			Renderer_InsertEntityIntoList(ent);
			ENT(ent)->bOffscreen = false;
			break;
		case VIS_STREAMME:
			if(!Streaming_ms_disableStreaming)
				Streaming_RequestModel(ENT(ent)->m_modelIndex, 0); // rouz edit (ChatGPT)
			break;
		}
	}
}
//- rouz edit (ChatGPT)

void
Renderer_ScanSectorList(CPtrList *lists)
{
	CPtrNode *node;
	CPtrList *list;
	CEntity *ent;
	int i;
	float dx, dy;

	for(i = 0; i < NUMSECTORENTITYLISTS; i++){
		list = &lists[i];
		for(node = list->first; node; node = node->next){
			ent = (CEntity*)node->item;
			if(ENT(ent)->m_scanCode == World_GetCurrentScanCode())
				continue;	// already seen
			ENT(ent)->m_scanCode = World_GetCurrentScanCode();
			ENT(ent)->bOffscreen = false;

			switch(Renderer_SetupEntityVisibility(ent)){
			case VIS_VISIBLE:
				Renderer_InsertEntityIntoList(ent);
				break;
			case VIS_INVISIBLE:
				if(!IsGlass(ENT(ent)->m_modelIndex))
					break;
				// fall through
			case VIS_OFFSCREEN:
				ENT(ent)->bOffscreen = true;
				dx = Renderer_ms_vecCameraPosition.x - EntityPos(ent).x;
				dy = Renderer_ms_vecCameraPosition.y - EntityPos(ent).y;
				if(dx > -30.0f && dx < 30.0f &&
				   dy > -30.0f && dy < 30.0f &&
				   Renderer_ms_nNoOfInVisibleEntities < NUMINVISIBLEENTITIES - 1)
					Renderer_ms_aInVisibleEntityPtrs[Renderer_ms_nNoOfInVisibleEntities++] = ent;
				break;
			case VIS_STREAMME:
				if(!Streaming_ms_disableStreaming)
					if(!Renderer_m_loadingPriority || Streaming_numModelsRequested < 10) // rouz edit (ChatGPT)
						Streaming_RequestModel(ENT(ent)->m_modelIndex, 0); // rouz edit (ChatGPT)
				break;
			}
		}
	}
}

void
Renderer_ScanSectorList_Priority(CPtrList *lists)
{
	CPtrNode *node;
	CPtrList *list;
	CEntity *ent;
	int i;
	float dx, dy;

	for(i = 0; i < NUMSECTORENTITYLISTS; i++){
		list = &lists[i];
		for(node = list->first; node; node = node->next){
			ent = (CEntity*)node->item;
			if(ENT(ent)->m_scanCode == World_GetCurrentScanCode())
				continue;	// already seen
			ENT(ent)->m_scanCode = World_GetCurrentScanCode();
			ENT(ent)->bOffscreen = false;

			switch(Renderer_SetupEntityVisibility(ent)){
			case VIS_VISIBLE:
				Renderer_InsertEntityIntoList(ent);
				break;
			case VIS_INVISIBLE:
				if(!IsGlass(ENT(ent)->m_modelIndex))
					break;
				// fall through
			case VIS_OFFSCREEN:
				ENT(ent)->bOffscreen = true;
				dx = Renderer_ms_vecCameraPosition.x - EntityPos(ent).x;
				dy = Renderer_ms_vecCameraPosition.y - EntityPos(ent).y;
				if(dx > -30.0f && dx < 30.0f &&
				   dy > -30.0f && dy < 30.0f &&
				   Renderer_ms_nNoOfInVisibleEntities < NUMINVISIBLEENTITIES - 1)
					Renderer_ms_aInVisibleEntityPtrs[Renderer_ms_nNoOfInVisibleEntities++] = ent;
				break;
			case VIS_STREAMME:
				if(!Streaming_ms_disableStreaming){
					Streaming_RequestModel(ENT(ent)->m_modelIndex, 0); // rouz edit (ChatGPT)
					if(Streaming_modelInfo[ENT(ent)->m_modelIndex].m_loadState != STREAMSTATE_LOADED) // rouz edit (ChatGPT)
						Renderer_m_loadingPriority = true;
				}
				break;
			}
		}
	}
}

//+ rouz edit (ChatGPT)
void
Renderer_ScanSectorList_FarStaticMapEntities(CPtrList *lists)
{
	CPtrNode *node;
	CPtrList *list;
	CEntity *ent;
	int i;
	static int32 listIDs[] = {
		ENTITYLIST_BUILDINGS,
		ENTITYLIST_BUILDINGS_OVERLAP,
		ENTITYLIST_OBJECTS,
		ENTITYLIST_OBJECTS_OVERLAP,
		ENTITYLIST_DUMMIES,
		ENTITYLIST_DUMMIES_OVERLAP,
	};
	float dx, dy;

	for(i = 0; i < ARRAY_SIZE(listIDs); i++){
		list = &lists[listIDs[i]];
		for(node = list->first; node; node = node->next){
			ent = (CEntity*)node->item;
			if(ENT(ent)->m_scanCode == World_GetCurrentScanCode())
				continue;	// already seen
			if(!ShouldForceHighAltitudeStaticMapEntity(ent))
				continue;
			ENT(ent)->m_scanCode = World_GetCurrentScanCode();
			ENT(ent)->bOffscreen = false;

			gbUseHighAltitudeStaticMapDistance = true;
			switch(Renderer_SetupEntityVisibility(ent)){
			case VIS_VISIBLE:
				MarkHighAltitudeStaticMapInstance(ent);
				Renderer_InsertEntityIntoList(ent);
				break;
			case VIS_INVISIBLE:
				if(!IsGlass(ENT(ent)->m_modelIndex))
					break;
				// fall through
			case VIS_OFFSCREEN:
				ENT(ent)->bOffscreen = true;
				dx = Renderer_ms_vecCameraPosition.x - EntityPos(ent).x;
				dy = Renderer_ms_vecCameraPosition.y - EntityPos(ent).y;
				if(dx > -30.0f && dx < 30.0f &&
				   dy > -30.0f && dy < 30.0f &&
				   Renderer_ms_nNoOfInVisibleEntities < NUMINVISIBLEENTITIES - 1)
					Renderer_ms_aInVisibleEntityPtrs[Renderer_ms_nNoOfInVisibleEntities++] = ent;
				break;
			case VIS_STREAMME:
				if(!Streaming_ms_disableStreaming)
					if(!Renderer_m_loadingPriority || Streaming_numModelsRequested < 10) // rouz edit (ChatGPT)
						Streaming_RequestModel(ENT(ent)->m_modelIndex, 0); // rouz edit (ChatGPT)
				break;
			}
			gbUseHighAltitudeStaticMapDistance = false;
		}
	}
}
//- rouz edit (ChatGPT)

#ifdef GTA_TRAIN
void
Renderer_ScanSectorList_Subway(CPtrList *lists)
{
	CPtrNode *node;
	CPtrList *list;
	CEntity *ent;
	int i;
	float dx, dy;

	for(i = 0; i < NUMSECTORENTITYLISTS; i++){
		list = &lists[i];
		for(node = list->first; node; node = node->next){
			ent = (CEntity*)node->item;
			if(ENT(ent)->m_scanCode == World_GetCurrentScanCode())
				continue;	// already seen
			ENT(ent)->m_scanCode = World_GetCurrentScanCode();
			ENT(ent)->bOffscreen = false;
			switch(Renderer_SetupEntityVisibility(ent)){
			case VIS_VISIBLE:
				Renderer_InsertEntityIntoList(ent);
				break;
			case VIS_OFFSCREEN:
				ENT(ent)->bOffscreen = true;
				dx = Renderer_ms_vecCameraPosition.x - EntityPos(ent).x;
				dy = Renderer_ms_vecCameraPosition.y - EntityPos(ent).y;
				if(dx > -30.0f && dx < 30.0f &&
				   dy > -30.0f && dy < 30.0f &&
				   Renderer_ms_nNoOfInVisibleEntities < NUMINVISIBLEENTITIES - 1)
					Renderer_ms_aInVisibleEntityPtrs[Renderer_ms_nNoOfInVisibleEntities++] = ent;
				break;
			}
		}
	}
}
#endif

void
Renderer_ScanSectorList_RequestModels(CPtrList *lists)
{
	CPtrNode *node;
	CPtrList *list;
	CEntity *ent;
	int i;

	for(i = 0; i < NUMSECTORENTITYLISTS; i++){
		list = &lists[i];
		for(node = list->first; node; node = node->next){
			ent = (CEntity*)node->item;
			if(ENT(ent)->m_scanCode == World_GetCurrentScanCode())
				continue;	// already seen
			ENT(ent)->m_scanCode = World_GetCurrentScanCode();
			if(Renderer_ShouldModelBeStreamed(ent, &Renderer_ms_vecCameraPosition))
				Streaming_RequestModel(ENT(ent)->m_modelIndex, 0); // rouz edit (ChatGPT)
		}
	}
}

//+ rouz edit (ChatGPT)
void
Renderer_ScanFarAwayVehicleModels(void)
{
	CVehiclePool *vehiclePool = Pools_GetVehiclePool();
	CEntity *ent;

	if(vehiclePool == nil)
		return;

	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	for(int i = 0; i < CPool_GetSize(vehiclePool); i++){
		// Access raw storage through the C store or pool API
		ent = (CEntity*)CPool_GetSlot(vehiclePool, i); // rouz edit (Claude)
	//- rouz edit (ChatGPT)
		if(ent == nil ||
		   !ENT(ent)->bDrawFarAway ||
		   ENT(ent)->m_scanCode == World_GetCurrentScanCode())
			continue;

		ENT(ent)->m_scanCode = World_GetCurrentScanCode();
		if(Renderer_ShouldModelBeStreamed(ent, &Renderer_ms_vecCameraPosition))
			Streaming_RequestModel(ENT(ent)->m_modelIndex, 0); // rouz edit (ChatGPT)
	}
}
//- rouz edit (ChatGPT)

//+ rouz edit (ChatGPT)
void
Renderer_ScanSectorList_RequestFarStaticMapEntityModels(CPtrList *lists)
{
	CPtrNode *node;
	CPtrList *list;
	CEntity *ent;
	int i;
	static int32 listIDs[] = {
		ENTITYLIST_BUILDINGS,
		ENTITYLIST_BUILDINGS_OVERLAP,
		ENTITYLIST_OBJECTS,
		ENTITYLIST_OBJECTS_OVERLAP,
		ENTITYLIST_DUMMIES,
		ENTITYLIST_DUMMIES_OVERLAP,
	};

	for(i = 0; i < ARRAY_SIZE(listIDs); i++){
		list = &lists[listIDs[i]];
		for(node = list->first; node; node = node->next){
			ent = (CEntity*)node->item;
			if(ENT(ent)->m_scanCode == World_GetCurrentScanCode())
				continue;	// already seen
			if(!ShouldForceHighAltitudeStaticMapEntity(ent))
				continue;
			ENT(ent)->m_scanCode = World_GetCurrentScanCode();

			gbUseHighAltitudeStaticMapDistance = true;
			if(Renderer_ShouldModelBeStreamed(ent, &Renderer_ms_vecCameraPosition))
				Streaming_RequestModel(ENT(ent)->m_modelIndex, 0); // rouz edit (ChatGPT)
			gbUseHighAltitudeStaticMapDistance = false;
		}
	}
}
//- rouz edit (ChatGPT)

// Put big buildings in front
// This seems pointless because the sector lists shouldn't have big buildings in the first place
void
Renderer_SortBIGBuildings(void)
{
	int x, y;
	for(y = 0; y < NUMSECTORS_Y; y++)
		for(x = 0; x < NUMSECTORS_X; x++){
			Renderer_SortBIGBuildingsForSectorList(&World_GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS]);
			Renderer_SortBIGBuildingsForSectorList(&World_GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS_OVERLAP]);
		}
}

void
Renderer_SortBIGBuildingsForSectorList(CPtrList *list)
{
	CPtrNode *node;
	CEntity *ent;

	for(node = list->first; node; node = node->next){
		ent = (CEntity*)node->item;
		if(ENT(ent)->bIsBIGBuilding){
			PtrList_RemoveNode(list, node);
			PtrList_InsertNode(list, node);
		}
	}
}

bool
Renderer_ShouldModelBeStreamed(CEntity *ent, const CVector *campos) // rouz edit (Claude)
{
	if(!IsAreaVisible(ENT(ent)->m_area))
		return false;
	//+ rouz edit (Claude)
	TimeModelInfoC *ti = (TimeModelInfoC *)ModelRegistry_Get(ENT(ent)->m_modelIndex);
	SimpleModelInfoC *mi = &ti->simple;
	//- rouz edit (Claude)
	if(mi->base.m_type == MITYPE_TIME)
		if(!Clock_GetIsTimeInRange(ti->m_timeData.timeOn, ti->m_timeData.timeOff)) // rouz edit (Claude)
			return false;
	float dist = VMag(VSub(EntityPos(ent), *campos)); // rouz edit (Claude)

	// rouz edit (ChatGPT)
	if(UseHighAltitudeStaticMapDistance() && ShouldForceHighAltitudeStaticMapEntity(ent)) // rouz edit (Claude)
		return true;

	if(mi->simple.m_noFade)
		return RendererLogic_WithinStreamDistance(dist, SimpleModel_LargestDistance(mi->simple.m_lodDistances, mi->simple.m_numAtomics, mi->simple.m_firstDamaged, mi->simple.m_isDamaged, Camera_GetLODDistMultiplier()), STREAM_DISTANCE); // rouz edit (ChatGPT)
	else
		return RendererLogic_WithinStreamDistance(dist - FADE_DISTANCE, SimpleModel_LargestDistance(mi->simple.m_lodDistances, mi->simple.m_numAtomics, mi->simple.m_firstDamaged, mi->simple.m_isDamaged, Camera_GetLODDistMultiplier()), STREAM_DISTANCE); // rouz edit (ChatGPT)
}

//+ rouz edit (Claude)
bool
Renderer_ShouldModelBeStreamedP(CEntity *ent, const CVector *campos)
{
	return Renderer_ShouldModelBeStreamed(ent, campos); // rouz edit (Claude)
}
//- rouz edit (Claude)

void
Renderer_RemoveVehiclePedLights(CEntity *ent, bool reset)
{
	if(!ENT(ent)->bRenderScorched){
		// Enter the C point-light algorithm with the original owner expressions
		PointLights_RemoveLightsAffectingObject();
		if(reset)
			// Use the complete C lighting owner and its borrowed SDK handles
			Lights_ReSetAmbientAndDirectionalColours();
	}
	// Use the complete C lighting owner and its borrowed SDK handles
	Lights_SetAmbientColours();
	// Use the complete C lighting owner and its borrowed SDK handles
	Lights_DeActivateDirectional();
}

//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
