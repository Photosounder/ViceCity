//+ rouz edit (Claude)
// The environment map camera, the Neo material extension and the pipeline setup, moved out of custompipes.cpp
#include "common.h"

#if defined(LIBRW) && defined(EXTENDED_PIPELINES)

#include <string.h>
#include "main.h"
#include "RwHelper.h"
#include "RwHelper_backend.h" // rouz edit (Claude)
#include "rpskin.h" // rouz edit (Claude)
#include "TxdStore.h" // rouz edit (Claude)
#include "TexRead.h"
#include "Timecycle.h"
#include "Weather.h"
#include "ZoneCull.h"
#include "PlayerInfo.h"
#include "Lights.h" // rouz edit (Claude)
#include "custompipes.h"
#ifdef REVC_SOFTWARE_POLYGONS
#include "SoftwarePolygons.h"
#include "PointLights.h"
#endif

int32 CustomPipes_CustomMatOffset;

void*
CustomPipes_CustomMatCtor(void *object, int32 offset, int32 size)
{
	CustomPipesMatExt *ext = CUSTOMPIPES_MATEXT(object);
	ext->glossTex = nil;
	ext->haveGloss = false;
	return object;
}

void*
CustomPipes_CustomMatCopy(void *dst, void *src, int32 offset, int32 size)
{
	CustomPipesMatExt *srcext = CUSTOMPIPES_MATEXT(src);
	CustomPipesMatExt *dstext = CUSTOMPIPES_MATEXT(dst);
	dstext->glossTex = srcext->glossTex;
	dstext->haveGloss = srcext->haveGloss;
	return dst;
}

RwTexDictionary *CustomPipes_neoTxd;

bool CustomPipes_bRenderingEnvMap;
int32 CustomPipes_EnvMapSize = 128;
RwCamera *CustomPipes_EnvMapCam;
RwTexture *CustomPipes_EnvMapTex;
RwTexture *CustomPipes_EnvMaskTex;
static RwIm2DVertex EnvScreenQuad[4];
static RwImVertexIndex QuadIndices[6] = { 0, 1, 2, 0, 2, 3 };

static RwCamera*
CreateEnvMapCam(RpWorld *world)
{
	RwRaster *fbuf = RwRasterCreate(CustomPipes_EnvMapSize, CustomPipes_EnvMapSize, 0, rwRASTERTYPECAMERATEXTURE);
	if(fbuf){
		RwRaster *zbuf = RwRasterCreate(CustomPipes_EnvMapSize, CustomPipes_EnvMapSize, 0, rwRASTERTYPEZBUFFER);
		if(zbuf){
			RwFrame *frame = RwFrameCreate();
			if(frame){
				RwCamera *cam = RwCameraCreate();
				if(cam){
					RwCameraSetRaster(cam, fbuf);
					RwCameraSetZRaster(cam, zbuf);
					RwCameraSetFrame(cam, frame);
					RwCameraSetNearClipPlane(cam, 0.1f);
					RwCameraSetFarClipPlane(cam, 250.0f);
					RwV2d vw = { 2.0f, 2.0f };
					RwCameraSetViewWindow(cam, &vw);
					RpWorldAddCamera(world, cam);
					CustomPipes_EnvMapTex = RwTextureCreate(fbuf);
					RwTextureSetFilterMode(CustomPipes_EnvMapTex, rwFILTERLINEAR);

					RwMatrix *m = RwFrameGetMatrix(frame);
					m->right.x = -1.0f;
					m->up.y = -1.0f;
					RwMatrixUpdate(m);
					return cam;
				}
				RwFrameDestroy(frame);
			}
			RwRasterDestroy(zbuf);
		}
		RwRasterDestroy(fbuf);
	}
	return nil;
}

static void
DestroyCam(RwCamera *cam)
{
	if(cam == nil)
		return;
	if(RwCameraGetRaster(cam)){
		RwRasterDestroy(RwCameraGetRaster(cam));
		RwCameraSetRaster(cam, nil);
	}
	if(RwCameraGetZRaster(cam)){
		RwRasterDestroy(RwCameraGetZRaster(cam));
		RwCameraSetZRaster(cam, nil);
	}
	RwFrame *f = RwCameraGetFrame(cam);
	if(f){
		RwCameraSetFrame(cam, nil);
		RwFrameDestroy(f);
	}
	RpWorldRemoveCamera(RwCameraGetWorld(cam), cam);
	RwCameraDestroy(cam);
}

// The game-side scene order is CustomPipes_RenderEnvMapScene in custompipes_envmap.c

void
CustomPipes_EnvMapRender(void)
{
	RwCamera *cam = CustomPipes_EnvMapCam;

	if(CustomPipes_VehiclePipeSwitch != CUSTOMPIPES_VEHICLEPIPE_NEO)
		return;
	// Cache the previous environment image before the camera starts writing this frame
#ifdef REVC_SOFTWARE_POLYGONS
	SoftwarePolygons_PrimeTexture(CustomPipes_EnvMapTex);
#endif

	RwCameraEndUpdate(Scene.camera);

	// Neo does this differently, but i'm not quite convinced it's much better
	CVector camPos;
	PlayerInfo_GetPlayerCoors(&camPos);
	RwMatrix *m = RwFrameGetMatrix(RwCameraGetFrame(cam));
	m->pos.x = camPos.x;
	m->pos.y = camPos.y;
	m->pos.z = camPos.z;
	RwFrameTransform(RwCameraGetFrame(cam), RwFrameGetMatrix(RwCameraGetFrame(cam)), rwCOMBINEREPLACE);

	RwRGBA skycol;
	skycol.red = TimeCycle_GetSkyBottomRed();
	skycol.green = TimeCycle_GetSkyBottomGreen();
	skycol.blue = TimeCycle_GetSkyBottomBlue();
	skycol.alpha = 255;
	// Keep a timecycle gradient behind geometry in the software environment map
	RwRGBA skyTop = {
		(RwUInt8)TimeCycle_GetSkyTopRed(),
		(RwUInt8)TimeCycle_GetSkyTopGreen(),
		(RwUInt8)TimeCycle_GetSkyTopBlue(), 255
	};
	// Match the main software framebuffer during visible lightning flashes
	if(Weather_LightningFlash && !CullZones_CamNoRain()){
		skyTop.red = skyTop.green = skyTop.blue = 255;
		skycol.red = skycol.green = skycol.blue = 255;
	}
	RwCameraClear(cam, &skycol, rwCAMERACLEARZ|rwCAMERACLEARIMAGE);
	RwCameraBeginUpdate(cam);
	// Switch software rasterization to a private buffer for the auxiliary camera
#ifdef REVC_SOFTWARE_POLYGONS
	if(!SoftwarePolygons_BeginOffscreenFrameGradient(cam, &skyTop, &skycol)){
		RwCameraEndUpdate(cam);
		RwCameraBeginUpdate(Scene.camera);
		return;
	}
#endif
	// Clear auxiliary point-light registrations before gathering this reflection scene
#ifdef REVC_SOFTWARE_POLYGONS
	PointLights_ResetEnvMapLights();
#endif
	CustomPipes_bRenderingEnvMap = true;
	CustomPipes_RenderEnvMapScene();
	CustomPipes_bRenderingEnvMap = false;

	if(CustomPipes_EnvMaskTex){
		// Apply the same reflection mask directly to the offscreen CPU pixels
#ifdef REVC_SOFTWARE_POLYGONS
		SoftwarePolygons_ApplyTextureMask(CustomPipes_EnvMaskTex);
#else
		RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
		RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDZERO);
		RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDSRCCOLOR);
		RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(CustomPipes_EnvMaskTex));
		RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, EnvScreenQuad, 4, QuadIndices, 6);
		RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
		RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
#endif
	}
	RwCameraEndUpdate(cam);

	// Upload the software environment image and resume the main camera
#ifdef REVC_SOFTWARE_POLYGONS
	SoftwarePolygons_EndOffscreenFrame(RwCameraGetRaster(cam));
	RwCameraBeginUpdate(Scene.camera);
	return;
#endif
	RwCameraBeginUpdate(Scene.camera);

	// debug env map
//	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(CustomPipes_EnvMapTex));
//	RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, EnvScreenQuad, 4, QuadIndices, 6);
}

static void
EnvMapInit(void)
{
	if(CustomPipes_neoTxd)
		CustomPipes_EnvMaskTex = RwTexDictionaryFindNamedTexture(CustomPipes_neoTxd, "CarReflectionMask");

	CustomPipes_EnvMapCam = CreateEnvMapCam(Scene.world);

	int width = RwRasterGetWidth(RwCameraGetRaster(CustomPipes_EnvMapCam));
	int height = RwRasterGetHeight(RwCameraGetRaster(CustomPipes_EnvMapCam));
	float screenZ = RwIm2DGetNearScreenZ();
	float nearPlane = RwCameraGetNearClipPlane(CustomPipes_EnvMapCam);
	float recipZ = 1.0f/nearPlane;

	// Lay out the screen quad corners in the original order
	static const float quadUV[4][2] = { { 0.0f, 0.0f }, { 0.0f, 1.0f }, { 1.0f, 1.0f }, { 1.0f, 0.0f } };
	for(int i = 0; i < 4; i++){
		RwIm2DVertex *v = &EnvScreenQuad[i];
		RwIm2DVertexSetScreenX(v, quadUV[i][0] == 0.0f ? 0.0f : width);
		RwIm2DVertexSetScreenY(v, quadUV[i][1] == 0.0f ? 0.0f : height);
		RwIm2DVertexSetScreenZ(v, screenZ);
		RwIm2DVertexSetCameraZ(v, nearPlane);
		RwIm2DVertexSetRecipCameraZ(v, recipZ);
		RwIm2DVertexSetIntRGBA(v, 255, 255, 255, 255);
		RwIm2DVertexSetU(v, quadUV[i][0], recipZ);
		RwIm2DVertexSetV(v, quadUV[i][1], recipZ);
	}
}

static void
EnvMapShutdown(void)
{
	RwTextureSetRaster(CustomPipes_EnvMapTex, nil);
	RwTextureDestroy(CustomPipes_EnvMapTex);
	CustomPipes_EnvMapTex = nil;
	DestroyCam(CustomPipes_EnvMapCam);
	CustomPipes_EnvMapCam = nil;
}

RwTexture*
CustomPipes_GetGlossTex(RpMaterial *mat)
{
	if(CustomPipes_neoTxd == nil)
		return nil;
	CustomPipesMatExt *ext = CUSTOMPIPES_MATEXT(mat);
	if(!ext->haveGloss){
		char glossname[128];
		strcpy(glossname, RwTextureGetName(RpMaterialGetTexture(mat)));
		strcat(glossname, "_gloss");
		ext->glossTex = RwTexDictionaryFindNamedTexture(CustomPipes_neoTxd, glossname);
		ext->haveGloss = true;
	}
	return ext->glossTex;
}

void
CustomPipes_CustomPipeInit(void)
{
	RwStream *stream = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, "neo/neo.txd");
	if(stream == nil)
		printf("Error: couldn't open 'neo/neo.txd'\n");
	else{
		if(RwStreamFindChunk(stream, rwID_TEXDICTIONARY, nil, nil))
			// Use the complete C texture reader with the original live SDK arguments
			CustomPipes_neoTxd = ((RwTexDictionary*)TexRead_ReadDictionary(stream));
		RwStreamClose(stream, nil);
	}

	EnvMapInit();

	CustomPipes_CreatePipes();
}

void
CustomPipes_CustomPipeShutdown(void)
{
	CustomPipes_DestroyPipes();

	EnvMapShutdown();

	if(CustomPipes_neoTxd){
		RwTexDictionaryDestroy(CustomPipes_neoTxd);
		CustomPipes_neoTxd = nil;
	}
}

#ifdef REVC_SOFTWARE_POLYGONS
bool
CustomPipes_GetEnvMapCamRight(CVector *right)
{
	// Report the reflection camera right axis only while drawing the environment map
	if(CustomPipes_bRenderingEnvMap && CustomPipes_EnvMapCam && RwCameraGetFrame(CustomPipes_EnvMapCam)){
		const RwV3d *v = &RwFrameGetLTM(RwCameraGetFrame(CustomPipes_EnvMapCam))->right;
		right->x = v->x;
		right->y = v->y;
		right->z = v->z;
		return true;
	}
	return false;
}
#endif

bool
CustomPipes_IsRenderingEnvMap(void)
{
	return CustomPipes_bRenderingEnvMap;
}

RwCamera *
CustomPipes_GetEnvMapCam(void)
{
	return CustomPipes_EnvMapCam;
}

bool
CustomPipes_GetEnvMapCamPos(CVector *pos)
{
	// Report the reflection camera position only while drawing the environment map
	if(CustomPipes_bRenderingEnvMap && CustomPipes_EnvMapCam && RwCameraGetFrame(CustomPipes_EnvMapCam)){
		const RwV3d *v = &RwFrameGetLTM(RwCameraGetFrame(CustomPipes_EnvMapCam))->pos;
		pos->x = v->x;
		pos->y = v->y;
		pos->z = v->z;
		return true;
	}
	return false;
}

bool
CustomPipes_GetEnvMapCamAt(CVector *at)
{
	// Report the reflection camera direction only while drawing the environment map
	if(CustomPipes_bRenderingEnvMap && CustomPipes_EnvMapCam && RwCameraGetFrame(CustomPipes_EnvMapCam)){
		const RwV3d *v = &RwFrameGetLTM(RwCameraGetFrame(CustomPipes_EnvMapCam))->at;
		at->x = v->x;
		at->y = v->y;
		at->z = v->z;
		return true;
	}
	return false;
}

int
CustomPipes_EnvMapSphereVisible(const CVector *centre, float radius)
{
	// Test against the reflection camera frustum, -1 when it isn't active
	if(CustomPipes_bRenderingEnvMap && CustomPipes_EnvMapCam){
		RwSphere sphere;
		sphere.center.x = centre->x;
		sphere.center.y = centre->y;
		sphere.center.z = centre->z;
		sphere.radius = radius;
		return RwCameraFrustumTestSphere(CustomPipes_EnvMapCam, &sphere) != rwSPHEREOUTSIDE;
	}
	return -1;
}

// The pipeline tunables, formerly in custompipes.cpp
int32 CustomPipes_VehiclePipeSwitch = CUSTOMPIPES_VEHICLEPIPE_MATFX;
float CustomPipes_VehicleShininess = 1.0f;
float CustomPipes_VehicleSpecularity = 1.0f;
bool CustomPipes_LightmapEnable;
float CustomPipes_LightmapMult = 1.0f;
bool CustomPipes_GlossEnable;
float CustomPipes_GlossMult = 1.0f;
bool CustomPipes_RimlightEnable;
float CustomPipes_RimlightMult = 1.0f;

// The device pipelines, set by the GL or D3D9 backend
void *CustomPipes_VehiclePipe, *CustomPipes_WorldPipe, *CustomPipes_GlossPipe, *CustomPipes_RimPipe, *CustomPipes_RimSkinPipe;

void
CustomPipes_AttachWorldPipe(RpAtomic *atomic)
{
	RwHelper_HostSetPipeline(atomic, CustomPipes_WorldPipe);
}

void
CustomPipes_AttachGlossPipe(RpAtomic *atomic)
{
	RwHelper_HostSetPipeline(atomic, CustomPipes_GlossPipe);
}

static RpAtomic *
CustomPipes_AttachRimPipeCB(RpAtomic *atomic, void *data)
{
	// Skinned atomics take the skinned rim pipeline
	if(RpSkinGeometryGetSkin(RpAtomicGetGeometry(atomic)))
		RwHelper_HostSetPipeline(atomic, CustomPipes_RimSkinPipe);
	else
		RwHelper_HostSetPipeline(atomic, CustomPipes_RimPipe);
	return atomic;
}

void
CustomPipes_AttachRimPipeClump(RpClump *clump)
{
	RpClumpForAllAtomics(clump, CustomPipes_AttachRimPipeCB, NULL);
}

static RpAtomic *
CustomPipes_AttachVehiclePipeCB(RpAtomic *atomic, void *data)
{
	RwHelper_HostSetPipeline(atomic, CustomPipes_VehiclePipe);
	return atomic;
}

void
CustomPipes_AttachVehiclePipeClump(RpClump *clump)
{
	RpClumpForAllAtomics(clump, CustomPipes_AttachVehiclePipeCB, NULL);
}

// The interpolated tweak values of the pipelines, formerly C++ objects in custompipes.cpp
CustomPipesInterpolatedFloat CustomPipes_Fresnel, CustomPipes_Power, CustomPipes_WorldLightmapBlend, CustomPipes_Offset, CustomPipes_Scale, CustomPipes_Scaling;
CustomPipesInterpolatedColor CustomPipes_DiffColor, CustomPipes_SpecColor, CustomPipes_RampStart, CustomPipes_RampEnd;

// Give the tweak values the defaults their C++ constructors set, before any pipeline exists
static void
CustomPipes_InitTweakValues(void)
{
	static const CustomPipesColor diffColor = { 0.0f, 0.0f, 0.0f, 0.0f };
	static const CustomPipesColor specColor = { 0.7f, 0.7f, 0.7f, 1.0f };
	static const CustomPipesColor rampStart = { 0.0f, 0.0f, 0.0f, 1.0f };
	static const CustomPipesColor rampEnd = { 1.0f, 1.0f, 1.0f, 1.0f };

	CustomPipes_InitInterpolatedFloat(&CustomPipes_Fresnel, 0.4f);
	CustomPipes_InitInterpolatedFloat(&CustomPipes_Power, 18.0f);
	CustomPipes_InitInterpolatedColor(&CustomPipes_DiffColor, &diffColor);
	CustomPipes_InitInterpolatedColor(&CustomPipes_SpecColor, &specColor);
	CustomPipes_InitInterpolatedFloat(&CustomPipes_WorldLightmapBlend, 1.0f);
	CustomPipes_InitInterpolatedColor(&CustomPipes_RampStart, &rampStart);
	CustomPipes_InitInterpolatedColor(&CustomPipes_RampEnd, &rampEnd);
	CustomPipes_InitInterpolatedFloat(&CustomPipes_Offset, 0.5f);
	CustomPipes_InitInterpolatedFloat(&CustomPipes_Scale, 1.5f);
	CustomPipes_InitInterpolatedFloat(&CustomPipes_Scaling, 2.0f);
}

// The material plugin registration, formerly in custompipes.cpp
void
CustomPipes_CustomPipeRegister(void)
{
	// The tweak values were set up by static constructors before main
	CustomPipes_InitTweakValues();

#if defined(RW_GL3) || defined(RW_WDGL)
	CustomPipes_CustomPipeRegisterGL();
#endif

	CustomPipes_CustomMatOffset = RpMaterialRegisterPlugin(sizeof(CustomPipesMatExt), MAKECHUNKID(rwVENDORID_ROCKSTAR, 0x80),
		CustomPipes_CustomMatCtor, NULL, (RwPluginObjectCopy)CustomPipes_CustomMatCopy);
}

// Load textures from generic as fallback, formerly in custompipes.cpp
static RwTexDictionary *CustomPipes_GenericTxd;
static RwTextureCallBackFind CustomPipes_DefaultFindCB;

static RwTexture *
CustomPipes_CustomFindCB(const RwChar *name)
{
	RwTexture *res = CustomPipes_DefaultFindCB(name);
	if(res == NULL)
		res = RwTexDictionaryFindNamedTexture(CustomPipes_GenericTxd, name);
	return res;
}

void
CustomPipes_SetTxdFindCallback(void)
{
	int slot = TxdStore_FindTxdSlot("generic");
	TxdStore_AddRef(slot);
	// TODO: function for this
	CustomPipes_GenericTxd = (RwTexDictionary*)TxdStore_GetSlot(slot)->texDict;
	assert(CustomPipes_GenericTxd);
	if(CustomPipes_DefaultFindCB == NULL)
		CustomPipes_DefaultFindCB = RwTextureGetFindCallBack();
	RwTextureSetFindCallBack(CustomPipes_CustomFindCB);
}

void
CustomPipes_GetSpecLights(CustomPipesSpecLight lights[1 + NUMEXTRADIRECTIONALS])
{
	memset(lights, 0, sizeof(CustomPipesSpecLight)*(1 + NUMEXTRADIRECTIONALS));
	for(int i = 0; i < 1+NUMEXTRADIRECTIONALS; i++)
		lights[i].power = 1.0f;
	float power = CustomPipes_GetInterpolatedFloat(&CustomPipes_Power);
	CustomPipesColor speccol = CustomPipes_GetInterpolatedColor(&CustomPipes_SpecColor);
	lights[0].color.red = speccol.r;
	lights[0].color.green = speccol.g;
	lights[0].color.blue = speccol.b;
	// The main directional light gives the first specular light
	lights[0].dir = RwFrameGetLTM(RpLightGetFrame((RpLight*)Lights_Direct))->at;
	lights[0].power = power;
	for(int i = 0; i < NUMEXTRADIRECTIONALS; i++){
		RpLight *light = (RpLight*)Lights_ExtraDirectionals[i];
		// The extra directional lights that light atomics give the others
		if(RpLightGetFlags(light) & rpLIGHTLIGHTATOMICS){
			lights[1+i].color = *RpLightGetColor(light);
			lights[1+i].dir = RwFrameGetLTM(RpLightGetFrame(light))->at;
			lights[1+i].power = power*2.0f;
		}
	}
}

void
CustomPipes_GetRimData(int enable, float rimData[4], CustomPipesColor *rampStart, CustomPipesColor *rampEnd)
{
	rimData[0] = CustomPipes_GetInterpolatedFloat(&CustomPipes_Offset);
	rimData[1] = CustomPipes_GetInterpolatedFloat(&CustomPipes_Scale);
	if(enable)
		rimData[2] = CustomPipes_GetInterpolatedFloat(&CustomPipes_Scaling)*CustomPipes_RimlightMult;
	else
		rimData[2] = 0.0f;
	rimData[3] = 0.0f;
	*rampStart = CustomPipes_GetInterpolatedColor(&CustomPipes_RampStart);
	*rampEnd = CustomPipes_GetInterpolatedColor(&CustomPipes_RampEnd);
}

#endif

#if defined(LIBRW) && defined(NEW_RENDERER)
#define WORLDRENDER_RS(state, value) RwRenderStateSet(state, (void*)(uintptr_t)(value))

// The number of deferred blend instances of each pass, filled by the device world renderer
int WorldRender_numBlendInsts[3];

void
WorldRender_ClearBlendInsts(int pass)
{
	WorldRender_numBlendInsts[pass] = 0;
}

// The stencil states of the world renderer, formerly in CRenderer
void
WorldRender_SetStencilState(int state)
{
	switch(state){
	// disable stencil
	case 0:
		WORLDRENDER_RS(rwRENDERSTATESTENCILENABLE, FALSE);
		break;
	// test against stencil
	case 1:
		WORLDRENDER_RS(rwRENDERSTATESTENCILENABLE, TRUE);
		WORLDRENDER_RS(rwRENDERSTATESTENCILFUNCTION, WORLDRENDER_STENCILNOTEQUAL);
		WORLDRENDER_RS(rwRENDERSTATESTENCILPASS, WORLDRENDER_STENCILKEEP);
		WORLDRENDER_RS(rwRENDERSTATESTENCILFAIL, WORLDRENDER_STENCILKEEP);
		WORLDRENDER_RS(rwRENDERSTATESTENCILZFAIL, WORLDRENDER_STENCILKEEP);
		WORLDRENDER_RS(rwRENDERSTATESTENCILFUNCTIONMASK, 0xFF);
		WORLDRENDER_RS(rwRENDERSTATESTENCILFUNCTIONREF, 0xFF);
		break;
	// write to stencil
	case 2:
		WORLDRENDER_RS(rwRENDERSTATESTENCILENABLE, TRUE);
		WORLDRENDER_RS(rwRENDERSTATESTENCILFUNCTION, WORLDRENDER_STENCILALWAYS);
		WORLDRENDER_RS(rwRENDERSTATESTENCILPASS, WORLDRENDER_STENCILREPLACE);
		WORLDRENDER_RS(rwRENDERSTATESTENCILFUNCTIONREF, 0xFF);
		break;
	}
}
#endif
//- rouz edit (Claude)
