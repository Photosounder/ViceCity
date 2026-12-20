//+ rouz edit (ChatGPT)
#pragma once
#ifdef __cplusplus // rouz edit (Claude)
#include <atomic> // rouz edit (ChatGPT)
#endif // rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude)
namespace rw { struct Atomic; struct Camera; struct Clump; struct RGBA; struct Raster; struct Texture; } // rouz edit (ChatGPT)

namespace SoftwarePolygons {
//+ rouz edit (ChatGPT)
struct Framebuffer {
	int width, height;
	const rw::RGBA *pixels;
	const float *depths;
	unsigned int pipelineCalls; // rouz edit (ChatGPT)
	unsigned int missingCpuGeometry; // rouz edit (ChatGPT)
	unsigned int submittedAtomics;
	unsigned int submittedTriangles;
	unsigned int depthRejectedTriangles; // rouz edit (ChatGPT)
	unsigned int triviallyUnclippedTriangles, tileDepthRejectedBlocks; // rouz edit (ChatGPT)
	unsigned int offscreenTriangles; // rouz edit (ChatGPT)
	unsigned int nonFiniteTriangles; // rouz edit (ChatGPT)
	float minScreenX, maxScreenX, minScreenY, maxScreenY; // rouz edit (ChatGPT)
	//+ rouz edit (ChatGPT)
	float firstLocal[3], firstWorld[3], firstProjected[3], firstScreen[2];
	float cameraViewWindow[2], cameraViewOffset[2], viewMatrixX[4], viewMatrixY[4];
	//- rouz edit (ChatGPT)
	unsigned int degenerateTriangles; // rouz edit (ChatGPT)
	unsigned int culledTriangles; // rouz edit (ChatGPT)
	unsigned int coveredPixels; // rouz edit (ChatGPT)
	unsigned int simpleOpaqueTriangles, simpleOpaquePixels; // rouz edit (ChatGPT)
	unsigned int texturedTriangles, texturedPixels, cachedTextures; // rouz edit (ChatGPT)
	bool textureUploaded; // rouz edit (ChatGPT)
	unsigned long long totalPipelineCalls; // rouz edit (ChatGPT)
	unsigned long long totalCoveredPixels; // rouz edit (ChatGPT)
	unsigned long long totalUploadedFrames; // rouz edit (ChatGPT)
};
extern Framebuffer framebuffer;
extern int maxFramebufferWidthPixels; // rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
enum TextureSamplingMode {
	TEXTURE_SAMPLING_NEAREST = 0,
	TEXTURE_SAMPLING_BILINEAR = 1,
	TEXTURE_SAMPLING_RENDERWARE = 2,
	TEXTURE_SAMPLING_NEAREST_MIP = 3,
	TEXTURE_SAMPLING_SOLID_COLOR = 4
};
//+ rouz edit (ChatGPT)
extern std::atomic<int> materialTextureSamplingMode;
extern std::atomic<int> worldEffectTextureSamplingMode;
extern std::atomic<int> renderSkyStage;
extern std::atomic<int> renderGeometryStage;
extern std::atomic<int> deferTransparentStage;
extern std::atomic<int> renderWorldEffectsStage;
extern std::atomic<int> renderFogStage;
extern std::atomic<int> renderColourFilterStage;
extern std::atomic<int> renderHudStage;
extern std::atomic<int> renderPedsStage;
extern std::atomic<int> renderVehiclesStage;
extern std::atomic<int> renderWaterStage;
extern std::atomic<int> renderPostEffectsStage;
extern std::atomic<int> renderDynamicLightsStage;
extern std::atomic<int> renderAdvancedMaterialsStage;
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
void Install();
void Shutdown(); // rouz edit (ChatGPT)
void Attach(rw::Atomic *atomic, bool gloss = false, bool rimlight = false, bool vehicle = false); // rouz edit (ChatGPT)
void AttachRimlightClump(rw::Clump *clump); // rouz edit (ChatGPT)
void AttachVehicleClump(rw::Clump *clump); // rouz edit (ChatGPT)
void RenderAtomic(rw::Atomic *atomic, int alpha = 255); // rouz edit (ChatGPT)
void FlushTransparentTriangles(); // rouz edit (ChatGPT)
void RenderClump(rw::Clump *clump); // rouz edit (ChatGPT)
void RenderVehicleClump(rw::Clump *clump); // rouz edit (ChatGPT)
void BeginFrame(rw::Camera *camera, int width, int height, const rw::RGBA &top, const rw::RGBA &bottom); // rouz edit (ChatGPT)
bool FramePending(); // rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
bool BeginOffscreenFrame(rw::Camera *camera, const rw::RGBA &clearColor);
bool BeginOffscreenFrame(rw::Camera *camera, const rw::RGBA &topColor, const rw::RGBA &bottomColor); // rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
bool BeginOffscreenFrame(rw::Camera *camera, rw::Raster *initialRaster);
//- rouz edit (ChatGPT)
void PrimeTexture(rw::Texture *texture);
void ApplyTextureMask(rw::Texture *texture);
bool EndOffscreenFrame(rw::Raster *raster);
//- rouz edit (ChatGPT)
void ApplyColourFilter(int mode, int red, int green, int blue, float intensity); // rouz edit (ChatGPT)
void ApplyPreviousFrameOverlay(int red, int green, int blue, int alpha); // rouz edit (ChatGPT)
void ApplyPreviousFrameBlur(int red, int green, int blue, bool offset); // rouz edit (ChatGPT)
void SavePreviousFrame(bool enabled); // rouz edit (ChatGPT)
void Present();
//+ rouz edit (ChatGPT)
void BeginWorldEffects();
void EndWorldEffects();
bool CapturingWorldEffects();
bool BeginScreenTextureSampling(); // rouz edit (ChatGPT)
void BeginImmediate(const void *vertices, int count, const void *matrix, bool hasUV); // rouz edit (ChatGPT)
void RenderImmediatePrimitive(int primitiveType); // rouz edit (ChatGPT)
void RenderImmediateIndexed(int primitiveType, const unsigned short *indices, int count);
void RenderImmediate2D(int primitiveType, const void *vertices, int vertexCount,
	const unsigned short *indices, int indexCount); // rouz edit (ChatGPT)
void RenderImmediate2DUV2(int primitiveType, const void *vertices, int vertexCount,
	const unsigned short *indices, int indexCount, const float *secondaryUVs,
	int sourceTextureWidth, int sourceTextureHeight); // rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
void RenderScreenRefraction(float left, float top, float right, float bottom,
	int screenWidth, int screenHeight, rw::Raster *maskRaster,
	float leftUOffset, float topVOffset, float rightUOffset, float bottomVOffset, int strength);
void RenderScreenTexture(float left, float top, float right, float bottom,
	int screenWidth, int screenHeight, rw::Raster *raster,
	int red, int green, int blue, int alpha, bool additive);
//- rouz edit (ChatGPT)
void EndImmediate();
//- rouz edit (ChatGPT)
}
#endif // rouz edit (Claude)

//+ rouz edit (Claude)
// C entry point into SoftwarePolygons::CapturingWorldEffects
#ifdef __cplusplus
extern "C" {
#endif
bool SoftwarePolygons_CapturingWorldEffects(void);
bool SoftwarePolygons_FramePending(void);
bool SoftwarePolygons_BeginOffscreenFrameClear(void *camera, const RwRGBA *clearColour);
bool SoftwarePolygons_BeginOffscreenFrameRaster(void *camera, void *raster);
void SoftwarePolygons_EndOffscreenFrame(void *raster);
void SoftwarePolygons_Attach(void *atomic, bool gloss);
void SoftwarePolygons_AttachRimlightClump(void *clump);
void SoftwarePolygons_AttachVehicleClump(void *clump);
void SoftwarePolygons_RenderAtomic(void *atomic);
void SoftwarePolygons_RenderClump(void *clump);
void SoftwarePolygons_AttachVehicleAtomic(void *atomic);
bool SoftwarePolygons_BeginScreenTextureSampling(void);
void SoftwarePolygons_RenderScreenRefraction(float left, float top, float right, float bottom, int screenWidth, int screenHeight, void *maskRaster, float leftUOffset, float topVOffset, float rightUOffset, float bottomVOffset, int strength);
void SoftwarePolygons_RenderScreenTexture(float left, float top, float right, float bottom, int screenWidth, int screenHeight, void *raster, int red, int green, int blue, int alpha, bool additive);
//+ rouz edit (Claude)
// The stage switches and sampling modes, as indices into the C++ atomics for SoftwarePolygons_Get/Set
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
// The texture sampling modes, the same values as SoftwarePolygons::TextureSamplingMode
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
//- rouz edit (Claude)
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
//- rouz edit (ChatGPT)
