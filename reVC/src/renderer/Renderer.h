//+ rouz edit (ChatGPT)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CEntity CEntity;
typedef struct CPtrList CPtrList;
typedef struct CVehicle CVehicle;
#endif // rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude)
class CEntity;
#endif // rouz edit (Claude)

#if defined(FIX_BUGS) && !defined(__cplusplus) // rouz edit (Claude)
#define LOD_DISTANCE (300.0f*Camera_GetLODDistMultiplier()) // rouz edit (Claude): the camera through its C accessor
#elif defined(FIX_BUGS) // rouz edit (Claude)
#define LOD_DISTANCE (300.0f*TheCamera.LODDistMultiplier)
#else
#define LOD_DISTANCE 300.0f
#endif
#define FADE_DISTANCE 20.0f
#define STREAM_DISTANCE 30.0f

COMMON_EXTERN_C bool gbShowPedRoadGroups; // rouz edit (Claude): C linkage, defined in Renderer.c
COMMON_EXTERN_C bool gbShowCarRoadGroups; // rouz edit (Claude): C linkage, defined in Renderer.c
COMMON_EXTERN_C bool gbShowCollisionPolys; // rouz edit (Claude): C linkage, Clouds_native.c reads it
COMMON_EXTERN_C bool gbShowCollisionLines; // rouz edit (Claude): C linkage, defined in Renderer.c
COMMON_EXTERN_C bool gbBigWhiteDebugLightSwitchedOn; // rouz edit (Claude): C linkage, defined in Renderer.c

COMMON_EXTERN_C bool gbDontRenderBuildings; // rouz edit (Claude): C linkage, defined in Renderer.c
COMMON_EXTERN_C bool gbDontRenderBigBuildings; // rouz edit (Claude): C linkage, defined in Renderer.c
COMMON_EXTERN_C bool gbDontRenderPeds; // rouz edit (Claude): C linkage, defined in Renderer.c
COMMON_EXTERN_C bool gbDontRenderObjects; // rouz edit (Claude): C linkage, defined in Renderer.c
COMMON_EXTERN_C bool gbDontRenderVehicles; // rouz edit (Claude): C linkage, defined in Renderer.c

#ifdef __cplusplus // rouz edit (Claude)
class CVehicle;
#endif // rouz edit (Claude)
struct CPtrList;

// unused
#ifndef __cplusplus // rouz edit (Claude)
typedef struct BlockedRange BlockedRange;
#endif // rouz edit (Claude)
struct BlockedRange
{
	float a, b;	// unknown
	BlockedRange *prev, *next;
};
#ifndef __cplusplus // rouz edit (Claude)
typedef struct BlockedRange BlockedRange;
#endif // rouz edit (Claude)

//+ rouz edit (Claude)
// Formerly the static class CRenderer, now C globals and functions shared with C
#ifdef __cplusplus
extern "C" {
#endif
extern int32 Renderer_ms_nNoOfVisibleEntities;
extern CEntity * Renderer_ms_aVisibleEntityPtrs[NUMVISIBLEENTITIES];
extern int32 Renderer_ms_nNoOfInVisibleEntities;
extern CEntity * Renderer_ms_aInVisibleEntityPtrs[NUMINVISIBLEENTITIES];
#ifdef NEW_RENDERER
extern int32 Renderer_ms_nNoOfVisibleVehicles;
extern CEntity * Renderer_ms_aVisibleVehiclePtrs[NUMVISIBLEENTITIES];
extern int32 Renderer_ms_nNoOfVisibleBuildings;
extern CEntity * Renderer_ms_aVisibleBuildingPtrs[NUMVISIBLEENTITIES];
#endif
extern CVector Renderer_ms_vecCameraPosition;
extern CVehicle * Renderer_m_pFirstPersonVehicle;
extern BlockedRange Renderer_aBlockedRanges[16];
extern BlockedRange * Renderer_pFullBlockedRanges;
extern BlockedRange * Renderer_pEmptyBlockedRanges;
extern float Renderer_ms_lodDistScale;
extern bool Renderer_m_loadingPriority;
void Renderer_Init(void);
void Renderer_Shutdown(void);
void Renderer_PreRender(void);
void Renderer_RenderRoads(void);
void Renderer_RenderFadingInEntities(void);
void Renderer_RenderFadingInUnderwaterEntities(void);
void Renderer_RenderEverythingBarRoads(void);
void Renderer_RenderBoats(void);
void Renderer_RenderOneRoad(CEntity *);
void Renderer_RenderOneNonRoad(CEntity *);
void Renderer_RenderFirstPersonVehicle(void);
void Renderer_RenderCollisionLines(void);
int32 Renderer_SetupEntityVisibility(CEntity *ent);
int32 Renderer_SetupBigBuildingVisibility(CEntity *ent);
void Renderer_ConstructRenderList(void);
void Renderer_ScanWorld(void);
void Renderer_RequestObjectsInFrustum(void);
void Renderer_ScanSectorPoly(RwV2d *poly, int32 numVertices, void (*scanfunc)(CPtrList *));
void Renderer_ScanFarAwayVehicles(void); // rouz edit (ChatGPT)
void Renderer_ScanSectorList(CPtrList *lists);
void Renderer_ScanSectorList_Priority(CPtrList *lists);
void Renderer_ScanSectorList_Subway(CPtrList *lists);
void Renderer_ScanSectorList_FarStaticMapEntities(CPtrList *lists); // rouz edit (ChatGPT)
void Renderer_ScanSectorList_RequestModels(CPtrList *lists);
void Renderer_ScanFarAwayVehicleModels(void); // rouz edit (ChatGPT)
void Renderer_ScanSectorList_RequestFarStaticMapEntityModels(CPtrList *lists); // rouz edit (ChatGPT)
void Renderer_SortBIGBuildings(void);
void Renderer_SortBIGBuildingsForSectorList(CPtrList *list);
void Renderer_RemoveVehiclePedLights(CEntity *ent, bool reset);
#ifdef NEW_RENDERER
void Renderer_ClearForFrame(void);
void Renderer_RenderPeds(void);
void Renderer_RenderVehicles(void);	// also renders peds in LCS
void Renderer_RenderSoftwareVehicles(void); // rouz edit (ChatGPT)
void Renderer_RegisterSoftwareReflectionLights(void); // rouz edit (ChatGPT)
void Renderer_RenderSoftwareReflectionEntities(void); // rouz edit (ChatGPT)
void Renderer_RenderWorld(int pass);	// like cWorldStream::Render(int)
void Renderer_RenderTransparentWater(void);	// keep-out polys and transparent water
#endif
void Renderer_InsertEntityIntoList(CEntity *ent);
bool Renderer_ShouldModelBeStreamedP(CEntity *ent, const CVector *campos); // rouz edit (Claude)
void Renderer_ScanBigBuildingList(CPtrList *list); // rouz edit (Claude)
bool Renderer_ShouldModelBeStreamed(CEntity *ent, const CVector *campos); // rouz edit (Claude)
#ifdef NEW_RENDERER
void Renderer_RenderOneBuilding(CEntity *ent, float camdist); // rouz edit (Claude)
#endif
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
//- rouz edit (ChatGPT)
