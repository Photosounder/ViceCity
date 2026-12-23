//+ rouz edit (ChatGPT)
#pragma once

// rouz edit (Claude): the SoftwarePolygons C++ namespace API is now the SoftwarePolygons_ C functions below, defined in SoftwarePolygons_entry.c

//+ rouz edit (Claude)
// C test for whether world effects are being captured into the CPU framebuffer
#ifdef __cplusplus
extern "C" {
#endif
bool SoftwarePolygons_CapturingWorldEffects(void);
bool SoftwarePolygons_FramePending(void);
//+ rouz edit (Claude)
// The immediate 3D batch entry points, defined in SoftwarePolygons_post.c
void SoftwarePolygons_BeginImmediate(const void *vertices, int count, const void *matrix, bool hasUV);
void SoftwarePolygons_RenderImmediateIndexed(int primitiveType, const unsigned short *indices, int count);
void SoftwarePolygons_RenderImmediatePrimitive(int primitiveType);
void SoftwarePolygons_EndImmediate(void);
// The screen-space immediate entry points, defined in SoftwarePolygons_post.c
void SoftwarePolygons_RenderImmediate2D(int primitiveType, const void *vertices, int vertexCount,
	const unsigned short *indices, int indexCount);
void SoftwarePolygons_RenderImmediate2DUV2(int primitiveType, const void *vertices, int vertexCount,
	const unsigned short *indices, int indexCount, const float *secondaryUVs,
	int sourceTextureWidth, int sourceTextureHeight);
//- rouz edit (Claude)
bool SoftwarePolygons_BeginOffscreenFrameClear(void *camera, const RwRGBA *clearColour);
bool SoftwarePolygons_BeginOffscreenFrameGradient(void *camera, const RwRGBA *topColor, const RwRGBA *bottomColor); // rouz edit (Claude)
void SoftwarePolygons_PrimeTexture(void *texture); // rouz edit (Claude)
void SoftwarePolygons_ApplyTextureMask(void *texture); // rouz edit (Claude)
bool SoftwarePolygons_BeginOffscreenFrameRaster(void *camera, void *raster);
void SoftwarePolygons_EndOffscreenFrame(void *raster);
void SoftwarePolygons_Attach(void *atomic, bool gloss);
void SoftwarePolygons_AttachRimlightClump(void *clump);
void SoftwarePolygons_AttachVehicleClump(void *clump);
void SoftwarePolygons_RenderAtomic(void *atomic);
void SoftwarePolygons_RenderAtomicAlpha(void *atomic, int alpha); // rouz edit (Claude)
void SoftwarePolygons_RenderVehicleClump(void *clump); // rouz edit (Claude)
void SoftwarePolygons_RenderClump(void *clump);
void SoftwarePolygons_AttachVehicleAtomic(void *atomic);
bool SoftwarePolygons_BeginScreenTextureSampling(void);
void SoftwarePolygons_RenderScreenRefraction(float left, float top, float right, float bottom, int screenWidth, int screenHeight, void *maskRaster, float leftUOffset, float topVOffset, float rightUOffset, float bottomVOffset, int strength);
void SoftwarePolygons_RenderScreenTexture(float left, float top, float right, float bottom, int screenWidth, int screenHeight, void *raster, int red, int green, int blue, int alpha, bool additive);
//+ rouz edit (Claude)
// The stage switches and sampling modes, as indices for SoftwarePolygons_Get/Set in SoftwarePolygons_post.c
enum {
	SOFTPOLY_materialTextureSamplingMode = 0,
	SOFTPOLY_worldEffectTextureSamplingMode,
	SOFTPOLY_renderSkyStage,
	SOFTPOLY_renderGeometryStage,
	SOFTPOLY_deferTransparentStage,
	SOFTPOLY_renderWorldEffectsStage,
	SOFTPOLY_renderFogStage,
	SOFTPOLY_renderColourFilterStage,
	SOFTPOLY_renderHudStage,
	SOFTPOLY_renderPedsStage,
	SOFTPOLY_renderVehiclesStage,
	SOFTPOLY_renderWaterStage,
	SOFTPOLY_renderPostEffectsStage,
	SOFTPOLY_renderDynamicLightsStage,
	SOFTPOLY_renderAdvancedMaterialsStage,
	SOFTPOLY_SETTING_COUNT
};
// The texture sampling modes // rouz edit (Claude)
enum {
	SOFTPOLY_TEXTURE_SAMPLING_NEAREST = 0,
	SOFTPOLY_TEXTURE_SAMPLING_BILINEAR = 1,
	SOFTPOLY_TEXTURE_SAMPLING_RENDERWARE = 2,
	SOFTPOLY_TEXTURE_SAMPLING_NEAREST_MIP = 3,
	SOFTPOLY_TEXTURE_SAMPLING_SOLID_COLOR = 4
};
int SoftwarePolygons_Get(int setting);
void SoftwarePolygons_Set(int setting, int value);
void SoftwarePolygons_BeginFrame(void *camera, int width, int height, const RwRGBA *top, const RwRGBA *bottom);
void SoftwarePolygons_FlushTransparentTriangles(void);
void SoftwarePolygons_Present(void);
void SoftwarePolygons_BeginWorldEffects(void);
void SoftwarePolygons_EndWorldEffects(void);
void SoftwarePolygons_ApplyColourFilter(int mode, int red, int green, int blue, float intensity);
void SoftwarePolygons_ApplyPreviousFrameOverlay(int red, int green, int blue, int alpha);
void SoftwarePolygons_ApplyPreviousFrameBlur(int red, int green, int blue, bool offset);
void SoftwarePolygons_SavePreviousFrame(bool enabled);
void SoftwarePolygons_Install(void);
void SoftwarePolygons_Shutdown(void);
//- rouz edit (Claude)
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
//- rouz edit (ChatGPT)
