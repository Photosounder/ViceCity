#pragma once

#include "templates.h"

#ifdef __cplusplus // rouz edit (Claude)
class CEntity;
class CSimpleModelInfo;
class CClumpModelInfo;
#else // rouz edit (Claude)
typedef struct CEntity CEntity; // rouz edit (Claude)
#endif // rouz edit (Claude)

typedef bool (*ClumpVisibilityCB)(RpClump*);

//+ rouz edit (Claude)
// Formerly the static class CVisibilityPlugins, now C globals and functions in VisibilityPlugins.c, model infos are passed as void pointers
#ifdef __cplusplus
extern "C" {
#endif
extern CSortedLinkList VisibilityPlugins_m_alphaList;
extern CSortedLinkList VisibilityPlugins_m_alphaBoatAtomicList;
extern CSortedLinkList VisibilityPlugins_m_alphaEntityList;
extern CSortedLinkList VisibilityPlugins_m_alphaUnderwaterEntityList;
#ifdef NEW_RENDERER
extern CSortedLinkList VisibilityPlugins_m_alphaBuildingList;
#endif
extern RwCamera *VisibilityPlugins_ms_pCamera;
extern RwV3d *VisibilityPlugins_ms_pCameraPosn;
extern float VisibilityPlugins_ms_cullCompsDist;
extern float VisibilityPlugins_ms_vehicleLod0Dist;
extern float VisibilityPlugins_ms_vehicleLod1Dist;
extern float VisibilityPlugins_ms_vehicleFadeDist;
extern float VisibilityPlugins_ms_bigVehicleLod0Dist;
extern float VisibilityPlugins_ms_bigVehicleLod1Dist;
extern float VisibilityPlugins_ms_pedLod1Dist;
extern float VisibilityPlugins_ms_pedFadeDist;
extern int32 VisibilityPlugins_ms_atomicPluginOffset;
extern int32 VisibilityPlugins_ms_framePluginOffset;
extern int32 VisibilityPlugins_ms_clumpPluginOffset;

void VisibilityPlugins_Initialise(void);
void VisibilityPlugins_Shutdown(void);
void VisibilityPlugins_InitAlphaEntityList(void);
bool VisibilityPlugins_InsertEntityIntoSortedList(CEntity *e, float dist);
void VisibilityPlugins_InitAlphaAtomicList(void);
bool VisibilityPlugins_InsertAtomicIntoSortedList(RpAtomic *a, float dist);
bool VisibilityPlugins_InsertAtomicIntoBoatSortedList(RpAtomic *a, float dist);
void VisibilityPlugins_SetRenderWareCamera(RwCamera *camera);
void VisibilityPlugins_SetupVehicleVariables(RpClump *vehicle);
RpAtomic *VisibilityPlugins_RenderWheelAtomicCB(RpAtomic *atomic);
RpAtomic *VisibilityPlugins_RenderObjNormalAtomic(RpAtomic *atomic);
RpAtomic *VisibilityPlugins_RenderAlphaAtomic(RpAtomic *atomic, int alpha);
RpAtomic *VisibilityPlugins_RenderWeaponCB(RpAtomic *atomic);
RpAtomic *VisibilityPlugins_RenderFadingAtomic(RpAtomic *atm, float dist);
RpAtomic *VisibilityPlugins_RenderVehicleHiDetailCB(RpAtomic *atomic);
RpAtomic *VisibilityPlugins_RenderVehicleHiDetailAlphaCB(RpAtomic *atomic);
RpAtomic *VisibilityPlugins_RenderVehicleHiDetailCB_BigVehicle(RpAtomic *atomic);
RpAtomic *VisibilityPlugins_RenderVehicleHiDetailAlphaCB_BigVehicle(RpAtomic *atomic);
RpAtomic *VisibilityPlugins_RenderVehicleHiDetailCB_Boat(RpAtomic *atomic);
RpAtomic *VisibilityPlugins_RenderVehicleHiDetailAlphaCB_Boat(RpAtomic *atomic);
RpAtomic *VisibilityPlugins_RenderVehicleLoDetailCB_Boat(RpAtomic *atomic);
RpAtomic *VisibilityPlugins_RenderVehicleLowDetailCB_BigVehicle(RpAtomic *atomic);
RpAtomic *VisibilityPlugins_RenderVehicleLowDetailAlphaCB_BigVehicle(RpAtomic *atomic);
RpAtomic *VisibilityPlugins_RenderVehicleReallyLowDetailCB(RpAtomic *atomic);
RpAtomic *VisibilityPlugins_RenderVehicleReallyLowDetailCB_BigVehicle(RpAtomic *atomic);
RpAtomic *VisibilityPlugins_RenderTrainHiDetailCB(RpAtomic *atomic);
RpAtomic *VisibilityPlugins_RenderTrainHiDetailAlphaCB(RpAtomic *atomic);
RpAtomic *VisibilityPlugins_RenderVehicleRotorAlphaCB(RpAtomic *atomic);
RpAtomic *VisibilityPlugins_RenderVehicleTailRotorAlphaCB(RpAtomic *atomic);
RpAtomic *VisibilityPlugins_RenderPlayerCB(RpAtomic *atomic);
RpAtomic *VisibilityPlugins_RenderPedCB(RpAtomic *atomic);	// for skinned models with only one clump
void VisibilityPlugins_RenderAtomicList(CSortedLinkList *list);
void VisibilityPlugins_RenderAlphaAtomics(void);
void VisibilityPlugins_RenderBoatAlphaAtomics(void);
void VisibilityPlugins_RenderFadingEntitiesList(CSortedLinkList *list);
void VisibilityPlugins_RenderFadingEntities(void);
void VisibilityPlugins_RenderFadingUnderwaterEntities(void);
// All actually unused
bool VisibilityPlugins_DefaultVisibilityCB(RpClump *clump);
bool VisibilityPlugins_FrustumSphereCB(RpClump *clump);
bool VisibilityPlugins_MloVisibilityCB(RpClump *clump);
bool VisibilityPlugins_VehicleVisibilityCB(RpClump *clump);
bool VisibilityPlugins_VehicleVisibilityCB_BigVehicle(RpClump *clump);
float VisibilityPlugins_GetDistanceSquaredFromCameraPos(RwV3d *pos);
float VisibilityPlugins_GetDistanceSquaredFromCamera(RwFrame *frame);
float VisibilityPlugins_GetDotProductWithCameraVector(RwMatrix *atomicMat, RwMatrix *clumpMat, uint32 flags);
void VisibilityPlugins_SetAtomicModelInfo(RpAtomic *atomic, void *modelInfo);
void *VisibilityPlugins_GetAtomicModelInfo(RpAtomic *atomic);
void VisibilityPlugins_SetAtomicFlag(RpAtomic *atomic, int f);
void VisibilityPlugins_ClearAtomicFlag(RpAtomic *atomic, int f);
void VisibilityPlugins_SetAtomicId(RpAtomic *atomic, int id);
int VisibilityPlugins_GetAtomicId(RpAtomic *atomic);
void VisibilityPlugins_SetAtomicRenderCallback(RpAtomic *atomic, RpAtomicCallBackRender cb);
void *VisibilityPlugins_AtomicConstructor(void *object, int32 offset, int32 len);
void *VisibilityPlugins_AtomicDestructor(void *object, int32 offset, int32 len);
void *VisibilityPlugins_AtomicCopyConstructor(void *dst, const void *src, int32 offset, int32 len);
void VisibilityPlugins_SetFrameHierarchyId(RwFrame *frame, intptr id);
intptr VisibilityPlugins_GetFrameHierarchyId(RwFrame *frame);
void *VisibilityPlugins_FrameConstructor(void *object, int32 offset, int32 len);
void *VisibilityPlugins_FrameDestructor(void *object, int32 offset, int32 len);
void *VisibilityPlugins_FrameCopyConstructor(void *dst, const void *src, int32 offset, int32 len);
void VisibilityPlugins_SetClumpModelInfo(RpClump *clump, void *modelInfo);
void *VisibilityPlugins_GetClumpModelInfo(RpClump *clump);
void VisibilityPlugins_SetClumpAlpha(RpClump *clump, int alpha);
int VisibilityPlugins_GetClumpAlpha(RpClump *clump);
bool VisibilityPlugins_IsClumpVisible(RpClump *clump);
void *VisibilityPlugins_ClumpConstructor(void *object, int32 offset, int32 len);
void *VisibilityPlugins_ClumpDestructor(void *object, int32 offset, int32 len);
void *VisibilityPlugins_ClumpCopyConstructor(void *dst, const void *src, int32 offset, int32 len);
bool VisibilityPlugins_PluginAttach(void);
#ifdef __cplusplus
}

// The former class, its functions forward to the C ones
class CVisibilityPlugins
{
public:
	static void Initialise(void) { VisibilityPlugins_Initialise(); }
	static void Shutdown(void) { VisibilityPlugins_Shutdown(); }
	static void InitAlphaEntityList(void) { VisibilityPlugins_InitAlphaEntityList(); }
	static bool InsertEntityIntoSortedList(CEntity *e, float dist) { return VisibilityPlugins_InsertEntityIntoSortedList(e, dist); }
	static void InitAlphaAtomicList(void) { VisibilityPlugins_InitAlphaAtomicList(); }
	static bool InsertAtomicIntoSortedList(RpAtomic *a, float dist) { return VisibilityPlugins_InsertAtomicIntoSortedList(a, dist); }
	static bool InsertAtomicIntoBoatSortedList(RpAtomic *a, float dist) { return VisibilityPlugins_InsertAtomicIntoBoatSortedList(a, dist); }
	static void SetRenderWareCamera(RwCamera *camera) { VisibilityPlugins_SetRenderWareCamera(camera); }
	static void SetupVehicleVariables(RpClump *vehicle) { VisibilityPlugins_SetupVehicleVariables(vehicle); }
	static RpAtomic *RenderAlphaAtomic(RpAtomic *atomic, int alpha) { return VisibilityPlugins_RenderAlphaAtomic(atomic, alpha); }
	static RpAtomic *RenderFadingAtomic(RpAtomic *atm, float dist) { return VisibilityPlugins_RenderFadingAtomic(atm, dist); }
	// The render callbacks are the C functions themselves so their addresses stay the same
	static constexpr RpAtomicCallBackRender RenderWheelAtomicCB = VisibilityPlugins_RenderWheelAtomicCB;
	static constexpr RpAtomicCallBackRender RenderObjNormalAtomic = VisibilityPlugins_RenderObjNormalAtomic;
	static constexpr RpAtomicCallBackRender RenderWeaponCB = VisibilityPlugins_RenderWeaponCB;
	static constexpr RpAtomicCallBackRender RenderVehicleHiDetailCB = VisibilityPlugins_RenderVehicleHiDetailCB;
	static constexpr RpAtomicCallBackRender RenderVehicleHiDetailAlphaCB = VisibilityPlugins_RenderVehicleHiDetailAlphaCB;
	static constexpr RpAtomicCallBackRender RenderVehicleHiDetailCB_BigVehicle = VisibilityPlugins_RenderVehicleHiDetailCB_BigVehicle;
	static constexpr RpAtomicCallBackRender RenderVehicleHiDetailAlphaCB_BigVehicle = VisibilityPlugins_RenderVehicleHiDetailAlphaCB_BigVehicle;
	static constexpr RpAtomicCallBackRender RenderVehicleHiDetailCB_Boat = VisibilityPlugins_RenderVehicleHiDetailCB_Boat;
	static constexpr RpAtomicCallBackRender RenderVehicleHiDetailAlphaCB_Boat = VisibilityPlugins_RenderVehicleHiDetailAlphaCB_Boat;
	static constexpr RpAtomicCallBackRender RenderVehicleLoDetailCB_Boat = VisibilityPlugins_RenderVehicleLoDetailCB_Boat;
	static constexpr RpAtomicCallBackRender RenderVehicleLowDetailCB_BigVehicle = VisibilityPlugins_RenderVehicleLowDetailCB_BigVehicle;
	static constexpr RpAtomicCallBackRender RenderVehicleLowDetailAlphaCB_BigVehicle = VisibilityPlugins_RenderVehicleLowDetailAlphaCB_BigVehicle;
	static constexpr RpAtomicCallBackRender RenderVehicleReallyLowDetailCB = VisibilityPlugins_RenderVehicleReallyLowDetailCB;
	static constexpr RpAtomicCallBackRender RenderVehicleReallyLowDetailCB_BigVehicle = VisibilityPlugins_RenderVehicleReallyLowDetailCB_BigVehicle;
	static constexpr RpAtomicCallBackRender RenderTrainHiDetailCB = VisibilityPlugins_RenderTrainHiDetailCB;
	static constexpr RpAtomicCallBackRender RenderTrainHiDetailAlphaCB = VisibilityPlugins_RenderTrainHiDetailAlphaCB;
	static constexpr RpAtomicCallBackRender RenderVehicleRotorAlphaCB = VisibilityPlugins_RenderVehicleRotorAlphaCB;
	static constexpr RpAtomicCallBackRender RenderVehicleTailRotorAlphaCB = VisibilityPlugins_RenderVehicleTailRotorAlphaCB;
	static constexpr RpAtomicCallBackRender RenderPlayerCB = VisibilityPlugins_RenderPlayerCB;
	static constexpr RpAtomicCallBackRender RenderPedCB = VisibilityPlugins_RenderPedCB;
	static void RenderAtomicList(CSortedLinkList *list) { VisibilityPlugins_RenderAtomicList(list); }
	static void RenderAlphaAtomics(void) { VisibilityPlugins_RenderAlphaAtomics(); }
	static void RenderBoatAlphaAtomics(void) { VisibilityPlugins_RenderBoatAlphaAtomics(); }
	static void RenderFadingEntities(CSortedLinkList *list) { VisibilityPlugins_RenderFadingEntitiesList(list); }
	static void RenderFadingEntities(void) { VisibilityPlugins_RenderFadingEntities(); }
	static void RenderFadingUnderwaterEntities(void) { VisibilityPlugins_RenderFadingUnderwaterEntities(); }
	static bool FrustumSphereCB(RpClump *clump) { return VisibilityPlugins_FrustumSphereCB(clump); }
	static float GetDistanceSquaredFromCamera(RwV3d *pos) { return VisibilityPlugins_GetDistanceSquaredFromCameraPos(pos); }
	static float GetDistanceSquaredFromCamera(RwFrame *frame) { return VisibilityPlugins_GetDistanceSquaredFromCamera(frame); }
	static float GetDotProductWithCameraVector(RwMatrix *atomicMat, RwMatrix *clumpMat, uint32 flags) { return VisibilityPlugins_GetDotProductWithCameraVector(atomicMat, clumpMat, flags); }
	static void SetAtomicModelInfo(RpAtomic *atomic, CSimpleModelInfo *modelInfo) { VisibilityPlugins_SetAtomicModelInfo(atomic, (void*)modelInfo); }
	static CSimpleModelInfo *GetAtomicModelInfo(RpAtomic *atomic) { return (CSimpleModelInfo*)VisibilityPlugins_GetAtomicModelInfo(atomic); }
	static void SetAtomicFlag(RpAtomic *atomic, int f) { VisibilityPlugins_SetAtomicFlag(atomic, f); }
	static void ClearAtomicFlag(RpAtomic *atomic, int f) { VisibilityPlugins_ClearAtomicFlag(atomic, f); }
	static void SetAtomicId(RpAtomic *atomic, int id) { VisibilityPlugins_SetAtomicId(atomic, id); }
	static int GetAtomicId(RpAtomic *atomic) { return VisibilityPlugins_GetAtomicId(atomic); }
	static void SetAtomicRenderCallback(RpAtomic *atomic, RpAtomicCallBackRender cb) { VisibilityPlugins_SetAtomicRenderCallback(atomic, cb); }
	static void SetFrameHierarchyId(RwFrame *frame, intptr id) { VisibilityPlugins_SetFrameHierarchyId(frame, id); }
	static intptr GetFrameHierarchyId(RwFrame *frame) { return VisibilityPlugins_GetFrameHierarchyId(frame); }
	static void SetClumpModelInfo(RpClump *clump, CClumpModelInfo *modelInfo) { VisibilityPlugins_SetClumpModelInfo(clump, (void*)modelInfo); }
	static CClumpModelInfo *GetClumpModelInfo(RpClump *clump) { return (CClumpModelInfo*)VisibilityPlugins_GetClumpModelInfo(clump); }
	static void SetClumpAlpha(RpClump *clump, int alpha) { VisibilityPlugins_SetClumpAlpha(clump, alpha); }
	static int GetClumpAlpha(RpClump *clump) { return VisibilityPlugins_GetClumpAlpha(clump); }
	static bool IsClumpVisible(RpClump *clump) { return VisibilityPlugins_IsClumpVisible(clump); }
	static bool PluginAttach(void) { return VisibilityPlugins_PluginAttach(); }
};
#endif
//- rouz edit (Claude)

RpMaterial *SetAlphaCB(RpMaterial *material, void *data);

//+ rouz edit (Claude)
// Atomic render callbacks C can ask for by number
enum {
	VISCB_VEHICLE_HI_DETAIL,
	VISCB_VEHICLE_HI_DETAIL_ALPHA,
	VISCB_VEHICLE_REALLY_LOW_DETAIL,
	VISCB_VEHICLE_HI_DETAIL_BIG,
	VISCB_VEHICLE_HI_DETAIL_ALPHA_BIG,
	VISCB_VEHICLE_LOW_DETAIL_BIG,
	VISCB_VEHICLE_LOW_DETAIL_ALPHA_BIG,
	VISCB_VEHICLE_REALLY_LOW_DETAIL_BIG,
	VISCB_TRAIN_HI_DETAIL,
	VISCB_TRAIN_HI_DETAIL_ALPHA,
	VISCB_VEHICLE_HI_DETAIL_BOAT,
	VISCB_VEHICLE_HI_DETAIL_ALPHA_BOAT,
	VISCB_VEHICLE_LO_DETAIL_BOAT,
	VISCB_VEHICLE_ROTOR_ALPHA,
	VISCB_VEHICLE_TAIL_ROTOR_ALPHA,
	VISCB_WHEEL_ATOMIC,
};

// Render callbacks for C as plain pointers
#ifdef __cplusplus
extern "C" {
#endif
void *VisibilityPlugins_GetRenderPlayerCB(void);
void *VisibilityPlugins_GetRenderWeaponCB(void);
void *VisibilityPlugins_GetRenderPedCB(void);
void *VisibilityPlugins_GetRenderCB(int which);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
