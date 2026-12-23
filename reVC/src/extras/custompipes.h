#pragma once

#ifdef LIBRW
#ifdef EXTENDED_PIPELINES

//+ rouz edit (Claude)
// The pipeline tunables with C linkage, so C code can read and set them
#ifdef __cplusplus
extern "C" {
#endif
enum {
	CUSTOMPIPES_VEHICLEPIPE_MATFX,
	CUSTOMPIPES_VEHICLEPIPE_NEO
};
extern int32 CustomPipes_VehiclePipeSwitch;
extern float CustomPipes_VehicleShininess;
extern float CustomPipes_VehicleSpecularity;
extern bool CustomPipes_LightmapEnable;
extern float CustomPipes_LightmapMult;
extern bool CustomPipes_GlossEnable;
extern float CustomPipes_GlossMult;
extern bool CustomPipes_RimlightEnable;
extern float CustomPipes_RimlightMult;
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

//+ rouz edit (Claude)
// Interpolated tweak values, implemented in custompipes_tweak.c
typedef struct CustomPipesColor { float r, g, b, a; } CustomPipesColor;
typedef struct CustomPipesInterpolatedFloat {
	float data[24][NUMWEATHERS];
	float curInterpolator;
	float curVal;
} CustomPipesInterpolatedFloat;
typedef struct CustomPipesInterpolatedColor {
	CustomPipesColor data[24][NUMWEATHERS];
	float curInterpolator;
	CustomPipesColor curVal;
} CustomPipesInterpolatedColor;
enum {
	CUSTOMPIPES_TWEAK_FLOAT,
	CUSTOMPIPES_TWEAK_COLOR,	// alpha read as 0-255
	CUSTOMPIPES_TWEAK_LIGHT		// alpha read as 0-100
};
#ifdef __cplusplus
extern "C" {
#endif
void CustomPipes_InitInterpolatedFloat(CustomPipesInterpolatedFloat *v, float init);
float CustomPipes_GetInterpolatedFloat(CustomPipesInterpolatedFloat *v);
void CustomPipes_InitInterpolatedColor(CustomPipesInterpolatedColor *v, const CustomPipesColor *init);
CustomPipesColor CustomPipes_GetInterpolatedColor(CustomPipesInterpolatedColor *v);
char *CustomPipes_ReadTweakValueTable(char *fp, void *interp, int kind);
extern CustomPipesInterpolatedFloat CustomPipes_Fresnel, CustomPipes_Power, CustomPipes_WorldLightmapBlend, CustomPipes_Offset, CustomPipes_Scale, CustomPipes_Scaling;
extern CustomPipesInterpolatedColor CustomPipes_DiffColor, CustomPipes_SpecColor, CustomPipes_RampStart, CustomPipes_RampEnd;
// The Neo vehicle specular lights, laid out like the D3D9 vertex shader light, and the rim light values, set up in custompipes_neo.c
typedef struct CustomPipesSpecLight {
	RwRGBAReal color;
	float pos[4];	// unused
	RwV3d dir;
	float power;
} CustomPipesSpecLight;
void CustomPipes_GetSpecLights(CustomPipesSpecLight lights[1 + NUMEXTRADIRECTIONALS]);
void CustomPipes_GetRimData(int enable, float rimData[4], CustomPipesColor *rampStart, CustomPipesColor *rampEnd);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

//+ rouz edit (Claude)
// The Neo material extension and the environment map state, implemented in custompipes_neo.c
typedef struct CustomPipesMatExt
{
	RwTexture *glossTex;
	bool haveGloss;
} CustomPipesMatExt;
#ifdef __cplusplus
extern "C" {
#endif
extern int32 CustomPipes_CustomMatOffset;
#define CUSTOMPIPES_MATEXT(mat) ((CustomPipesMatExt*)((uint8*)(mat) + CustomPipes_CustomMatOffset))
void *CustomPipes_CustomMatCtor(void *object, int32 offset, int32 size);
void *CustomPipes_CustomMatCopy(void *dst, void *src, int32 offset, int32 size);
RwTexture *CustomPipes_GetGlossTex(RpMaterial *mat);
extern RwTexDictionary *CustomPipes_neoTxd;
extern bool CustomPipes_bRenderingEnvMap;
extern int32 CustomPipes_EnvMapSize;
extern RwCamera *CustomPipes_EnvMapCam;
extern RwTexture *CustomPipes_EnvMapTex;
extern RwTexture *CustomPipes_EnvMaskTex;
// The device pipelines, created in custompipes.cpp
void CustomPipes_CreatePipes(void);
void CustomPipes_DestroyPipes(void);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

//+ rouz edit (Claude)
// The device pipelines, created by the GL or D3D9 backend and attached in custompipes_neo.c
#ifdef __cplusplus
extern "C" rw::ObjPipeline *CustomPipes_VehiclePipe, *CustomPipes_WorldPipe, *CustomPipes_GlossPipe, *CustomPipes_RimPipe, *CustomPipes_RimSkinPipe;
#else
extern void *CustomPipes_VehiclePipe, *CustomPipes_WorldPipe, *CustomPipes_GlossPipe, *CustomPipes_RimPipe, *CustomPipes_RimSkinPipe;
#endif
//- rouz edit (Claude)

//+ rouz edit (Claude)
// C entry points into the environment map state
#ifdef __cplusplus
extern "C" {
#endif
bool CustomPipes_IsRenderingEnvMap(void);
RwCamera *CustomPipes_GetEnvMapCam(void);
bool CustomPipes_GetEnvMapCamPos(CVector *pos);
bool CustomPipes_GetEnvMapCamAt(CVector *at);
int CustomPipes_EnvMapSphereVisible(const CVector *centre, float radius);
void CustomPipes_AttachWorldPipe(RpAtomic *atomic);
void CustomPipes_AttachGlossPipe(RpAtomic *atomic);
void CustomPipes_AttachRimPipeClump(RpClump *clump);
void CustomPipes_AttachVehiclePipeClump(RpClump *clump);
void CustomPipes_CustomPipeInit(void);
void CustomPipes_CustomPipeShutdown(void);
void CustomPipes_SetTxdFindCallback(void);
//+ rouz edit (Claude)
void CustomPipes_CustomPipeRegister(void);
void CustomPipes_CustomPipeRegisterGL(void);
void CustomPipes_EnvMapRender(void);
void CustomPipes_RenderEnvMapScene(void); // rouz edit (Claude)
#ifdef REVC_SOFTWARE_POLYGONS
typedef struct CVehicle CVehicle;
typedef struct CEntity CEntity;
void CustomPipes_CaptureStoredShadowsForEnvMap(void);
void CustomPipes_RenderStoredShadowsForEnvMap(void);
bool CustomPipes_GetEnvMapCamRight(CVector *right);
void CustomPipes_StoreVehicleShadowForEnvMap(CVehicle *vehicle, int32 shadowType);
void CustomPipes_StoreHeliSearchLightShadowForEnvMap(CVehicle *heli);
void CustomPipes_StorePedShadowForEnvMap(CEntity *ped);
void CustomPipes_StoreBeachBallShadowForEnvMap(CEntity *beachBall);
#endif
//- rouz edit (Claude)
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#endif

//+ rouz edit (Claude)
// C entry points into the world renderer, in custompipes.cpp, and its stencil states, in custompipes_neo.c
#ifdef __cplusplus
extern "C" {
#endif
enum {	// The librw stencil values WorldRender_SetStencilState uses
	WORLDRENDER_STENCILKEEP = 1,
	WORLDRENDER_STENCILREPLACE = 3,
	WORLDRENDER_STENCILNOTEQUAL = 6,
	WORLDRENDER_STENCILALWAYS = 8
};
void WorldRender_AtomicFirstPass(RpAtomic *atomic, int pass);
void WorldRender_AtomicFullyTransparent(RpAtomic *atomic, int pass, int fadeAlpha);
void WorldRender_RenderBlendPass(int pass);
void WorldRender_ClearBlendInsts(int pass);
extern int WorldRender_numBlendInsts[3];	// The deferred blend instance counts of the three passes
void WorldRender_SetStencilState(int state);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#endif
