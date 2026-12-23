//+ rouz edit (Claude)
// Shared C/C++ state of the CPU rasterizer, used by SoftwarePolygons.cpp and SoftwarePolygons_raster.c
// The includer must already have the RenderWare types (RwRGBA, RwRGBAReal, RwMatrix, RwTexture, RwImage, RwRaster)
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <math.h> // rouz edit (Claude): isfinite from math.h works in both C and C++
#include "SoftwarePolygons.h"

// librw's filter, addressing, alpha test, stencil, cull and blend values, checked against librw in SoftwarePolygons.cpp
enum {
	SP_FILTER_NEAREST = 1, SP_FILTER_LINEAR, SP_FILTER_MIPNEAREST, SP_FILTER_MIPLINEAR,
	SP_FILTER_LINEARMIPNEAREST, SP_FILTER_LINEARMIPLINEAR
};
enum { SP_ADDRESS_WRAP = 1, SP_ADDRESS_MIRROR, SP_ADDRESS_CLAMP, SP_ADDRESS_BORDER };
enum { SP_ALPHA_ALWAYS = 0, SP_ALPHA_GREATEREQUAL, SP_ALPHA_LESS };
enum {
	SP_STENCIL_KEEP = 1, SP_STENCIL_ZERO, SP_STENCIL_REPLACE, SP_STENCIL_INCSAT,
	SP_STENCIL_DECSAT, SP_STENCIL_INVERT, SP_STENCIL_INC, SP_STENCIL_DEC
};
enum {
	SP_STENCIL_NEVER = 1, SP_STENCIL_LESS, SP_STENCIL_EQUAL, SP_STENCIL_LESSEQUAL,
	SP_STENCIL_GREATER, SP_STENCIL_NOTEQUAL, SP_STENCIL_GREATEREQUAL, SP_STENCIL_ALWAYS
};
enum { SP_CULL_NONE = 1, SP_CULL_BACK, SP_CULL_FRONT };
// The librw rw::RenderState indices read by the state capture in SoftwarePolygons_post.c // rouz edit (Claude)
enum {
	SP_RS_FOGENABLE = 10, SP_RS_FOGCOLOR = 11,
	SP_RS_STENCILENABLE = 13, SP_RS_STENCILFAIL, SP_RS_STENCILZFAIL, SP_RS_STENCILPASS, SP_RS_STENCILFUNCTION,
	SP_RS_STENCILFUNCTIONREF, SP_RS_STENCILFUNCTIONMASK, SP_RS_STENCILFUNCTIONWRITEMASK,
	SP_RS_ALPHATESTFUNC, SP_RS_ALPHATESTREF, SP_RS_GSALPHATEST, SP_RS_GSALPHATESTREF,
	SP_RS_VERTEXALPHA = 5, SP_RS_SRCBLEND, SP_RS_DESTBLEND, SP_RS_ZTESTENABLE, SP_RS_ZWRITEENABLE, SP_RS_CULLMODE = 12 // rouz edit (Claude)
};
enum { SP_PRIMTYPE_LINELIST = 1, SP_PRIMTYPE_POLYLINE, SP_PRIMTYPE_TRILIST, SP_PRIMTYPE_TRISTRIP,
	SP_PRIMTYPE_TRIFAN, SP_PRIMTYPE_POINTLIST };
enum {
	SP_BLEND_ZERO = 1, SP_BLEND_ONE, SP_BLEND_SRCCOLOR, SP_BLEND_INVSRCCOLOR, SP_BLEND_SRCALPHA,
	SP_BLEND_INVSRCALPHA, SP_BLEND_DESTALPHA, SP_BLEND_INVDESTALPHA, SP_BLEND_DESTCOLOR,
	SP_BLEND_INVDESTCOLOR, SP_BLEND_SRCALPHASAT
};

typedef struct SoftwarePolygonsFramebuffer {
	int width, height;
	const RwRGBA *pixels;
	const float *depths;
	unsigned int pipelineCalls;
	unsigned int missingCpuGeometry;
	unsigned int submittedAtomics;
	unsigned int submittedTriangles;
	unsigned int depthRejectedTriangles;
	unsigned int triviallyUnclippedTriangles, tileDepthRejectedBlocks;
	unsigned int offscreenTriangles;
	unsigned int nonFiniteTriangles;
	float minScreenX, maxScreenX, minScreenY, maxScreenY;
	float firstLocal[3], firstWorld[3], firstProjected[3], firstScreen[2];
	float cameraViewWindow[2], cameraViewOffset[2], viewMatrixX[4], viewMatrixY[4];
	unsigned int degenerateTriangles;
	unsigned int culledTriangles;
	unsigned int coveredPixels;
	unsigned int simpleOpaqueTriangles, simpleOpaquePixels;
	unsigned int texturedTriangles, texturedPixels, cachedTextures;
	bool textureUploaded;
	unsigned long long totalPipelineCalls;
	unsigned long long totalCoveredPixels;
	unsigned long long totalUploadedFrames;
} SoftwarePolygonsFramebuffer;

typedef struct SpScreenVertex {
	float x, y, z;
	float cameraX, cameraY;
	float u, v;
	float u2, v2;
	float dualU, dualV;
	float normalX, normalY, normalZ;
	float glossLightZ;
	float rimRed, rimGreen, rimBlue;
	float vehicleEnvU, vehicleEnvV, vehicleReflectBase;
	float vehicleSpecRed, vehicleSpecGreen, vehicleSpecBlue;
	float lightRed, lightGreen, lightBlue;
	RwRGBA color;
} SpScreenVertex;

typedef struct SpCachedMipLevel {
	uint8_t *pixels;
	int width, height, stride;
} SpCachedMipLevel;

typedef struct SpCachedTexture {
	RwRaster *raster;
	RwImage *image;
	SpCachedMipLevel *mipLevels;
	int mipLevelCount;
	size_t cpuBytes;
	int width, height, format;
	uint32_t filter;
	char name[32], mask[32];
	bool topDown;
	bool opaque;
	unsigned long long lastUsed;
} SpCachedTexture;

typedef struct SpTextureSampler {
	const uint8_t *pixels;
	int width, height, stride;
	const SpCachedMipLevel *mipLevels;
	int mipLevelCount;
	float lod;
	bool topDown, linear;
	bool mipmapped, mipLinear;
	bool solidColor;
	int wrap;
	int addressU, addressV;
} SpTextureSampler;

typedef struct SpEnvironmentState {
	RwTexture *source;
	const SpCachedTexture *cached;
	RwMatrix normalMatrix;
	RwRGBA color;
	float coefficient;
	RwTexture *bumpSource;
	const SpCachedTexture *bumpCached;
	float bumpCoefficient;
	bool framebufferAlpha, applyLight;
} SpEnvironmentState;

typedef struct SpDualTextureState {
	RwTexture *source;
	const SpCachedTexture *cached;
	float coefficient;
	uint32_t sourceBlend, destinationBlend;
	bool lightmap, usesSecondaryUV;
} SpDualTextureState;

typedef struct SpGlossState {
	RwTexture *source;
	const SpCachedTexture *cached;
	float multiplier;
} SpGlossState;

typedef struct SpVehicleState {
	RwTexture *environmentSource;
	const SpCachedTexture *environmentCached;
	float fresnel, shininess, specularity, lightStrength;
	bool enabled;
} SpVehicleState;

typedef struct SpStencilState {
	uint32_t function, reference, compareMask, writeMask;
	uint32_t fail, depthFail, pass;
	bool enabled;
} SpStencilState;

typedef struct SpFogState {
	float start, end, range;
	RwRGBA color;
	bool enabled;
} SpFogState;

typedef struct SpAlphaTestState {
	bool enabled, gsEmulation;
	uint32_t function, reference, gsReference;
} SpAlphaTestState;

#ifdef __cplusplus
extern "C" {
#endif
// The CPU framebuffer arrays and statistics, defined in SoftwarePolygons_raster.c
extern int SoftwarePolygons_width, SoftwarePolygons_height;
extern RwRGBA *SoftwarePolygons_pixels;
extern float *SoftwarePolygons_depths;
extern uint8_t *SoftwarePolygons_stencils;
extern float *SoftwarePolygons_tileDepthBounds;
extern int SoftwarePolygons_tilesAcross;
extern SoftwarePolygonsFramebuffer SoftwarePolygons_framebuffer;

// The frame history and pending-frame flag, defined in SoftwarePolygons_post.c
extern RwRGBA *SoftwarePolygons_previousFramePixels;
extern int SoftwarePolygons_previousFrameWidth, SoftwarePolygons_previousFrameHeight;
extern bool SoftwarePolygons_previousFrameValid;
extern bool SoftwarePolygons_framePending;
// The presentation raster the CPU framebuffer is uploaded into, defined in SoftwarePolygons_post.c
extern RwRaster *SoftwarePolygons_texture;

// Fills a sampler from a texture's image, mip levels, filter and addressing, defined in SoftwarePolygons_raster.c
void SoftwarePolygons_initTextureSampler(SpTextureSampler *sampler, RwTexture *source, const SpCachedTexture *cached);
// Fills a sampler from a cached image with a filter mode, optional mip levels and addressing, defined in SoftwarePolygons_raster.c
void SoftwarePolygons_initCachedSampler(SpTextureSampler *sampler, const SpCachedTexture *cached, uint32_t filter, bool mipmaps, int addressU, int addressV);
// Fills a sampler for an effect raster from the active filter and either clamp or the active addressing, defined in SoftwarePolygons_raster.c
void SoftwarePolygons_initEffectSampler(SpTextureSampler *sampler, const SpCachedTexture *cached, bool clamp);

// The rasterizers, defined in SoftwarePolygons_raster.c
int SoftwarePolygons_clipDepthPlane(const SpScreenVertex *input, int count, SpScreenVertex *output, float plane, bool keepGreater);
bool SoftwarePolygons_triangleUsesAlpha(const SpScreenVertex *a, const SpScreenVertex *b, const SpScreenVertex *c,
	const RwRGBA *color, bool hasVertexColors, const SpCachedTexture *cached,
	const SpCachedTexture *secondaryCached, bool vertexAlphaEnabled, float alphaMultiplier);
void SoftwarePolygons_drawTriangle(const SpScreenVertex *a, const SpScreenVertex *b, const SpScreenVertex *c,
	const RwRGBA *color, bool hasVertexColors, const RwRGBAReal *ambient,
	float surfaceAmbient, float surfaceDiffuse, bool dynamicLighting, bool rimlight, bool vehicleAtomic,
	RwTexture *source, const SpCachedTexture *cached, const SpEnvironmentState *environment,
	const SpDualTextureState *dualTexture, const SpGlossState *gloss, const SpVehicleState *vehicle,
	uint32_t cullMode, const SpFogState *fog, const SpStencilState *stencil, const SpAlphaTestState *alphaTest,
	bool vertexAlphaEnabled, bool depthWrite, uint32_t sourceBlend, uint32_t destinationBlend, float alphaMultiplier);
void SoftwarePolygons_drawImmediateTriangle(const SpScreenVertex *a, const SpScreenVertex *b, const SpScreenVertex *c,
	const SpTextureSampler *sampler, uint32_t sourceBlend, uint32_t destinationBlend,
	bool depthTest, bool depthWrite, uint32_t cullMode, const SpFogState *fog, const SpStencilState *stencil,
	const SpAlphaTestState *alphaTest, const SpTextureSampler *secondarySampler);
void SoftwarePolygons_drawImmediate2DPoint(const SpScreenVertex *vertex, const SpTextureSampler *sampler,
	uint32_t sourceBlend, uint32_t destinationBlend, bool depthTest, bool depthWrite,
	const SpFogState *fog, const SpStencilState *stencil, const SpAlphaTestState *alphaTest);
void SoftwarePolygons_drawImmediate2DLine(const SpScreenVertex *a, const SpScreenVertex *b,
	const SpTextureSampler *sampler, uint32_t sourceBlend, uint32_t destinationBlend,
	bool depthTest, bool depthWrite, const SpFogState *fog,
	const SpStencilState *stencil, const SpAlphaTestState *alphaTest);
void SoftwarePolygons_drawImmediateLine(SpScreenVertex a, SpScreenVertex b, const SpTextureSampler *sampler,
	uint32_t sourceBlend, uint32_t destinationBlend, bool depthTest, bool depthWrite, const SpFogState *fog,
	const SpStencilState *stencil, const SpAlphaTestState *alphaTest,
	float nearPlane, float farPlane, bool perspective);
// Draws the untextured flat-depth horizon gradient quad by row spans, false when the batch doesn't qualify
bool SoftwarePolygons_drawImmediateGradientQuad(const SpScreenVertex *v, int primitiveType, int vertexCount,
	const unsigned short *indices, const SpTextureSampler *secondarySampler, const SpCachedTexture *cached,
	uint32_t sourceBlend, uint32_t destinationBlend, bool depthTest, bool depthWrite,
	uint32_t cullMode, const SpFogState *fog, const SpStencilState *stencil, const SpAlphaTestState *alphaTest);

// The frame clear and screen-space effect loops, defined in SoftwarePolygons_post.c
void SoftwarePolygons_clearFrame(const RwRGBA *top, const RwRGBA *bottom, unsigned int cachedTextures);
void SoftwarePolygons_refractRect(float left, float top, float right, float bottom,
	int screenWidth, int screenHeight, SpTextureSampler *maskSampler, const SpTextureSampler *sceneSampler,
	float leftUOffset, float topVOffset, float rightUOffset, float bottomVOffset, int strength);
void SoftwarePolygons_blendScreenTexture(float left, float top, float right, float bottom,
	int screenWidth, int screenHeight, SpTextureSampler *sampler,
	int red, int green, int blue, int alpha, bool additive);
// The offscreen-target pixel loops, defined in SoftwarePolygons_post.c
void SoftwarePolygons_clearOffscreenFrame(const RwRGBA *topColor, const RwRGBA *bottomColor, unsigned int cachedTextures);
void SoftwarePolygons_importImage(const uint8_t *imagePixels, int imageWidth, int imageHeight, int imageStride, bool topDown);
void SoftwarePolygons_multiplyByMask(const SpTextureSampler *sampler);
void SoftwarePolygons_scaleToRaster(uint8_t *destination, int rasterWidth, int rasterHeight, int rasterStride);
// Sizes the CPU framebuffer and presentation raster to the display, keeping the old buffers if allocation fails, defined in SoftwarePolygons_post.c
bool SoftwarePolygons_resizeFrame(int displayWidth, int displayHeight, int maxWidth);
// Frees the CPU framebuffer, presentation raster and frame history, defined in SoftwarePolygons_post.c
void SoftwarePolygons_releaseFrame(void);

// Auxiliary offscreen target and the scene state it replaces while active, see SoftwarePolygons_post.c
typedef struct SpOffscreenTarget {
	RwRGBA *pixels, *savedPixels;
	float *depths, *savedDepths;
	uint8_t *stencils, *savedStencils;
	float *tileDepthBounds, *savedTileDepthBounds;
	int width, height, tilesAcross;
	int savedWidth, savedHeight, savedTilesAcross;
	SoftwarePolygonsFramebuffer savedFramebuffer;
	bool savedFramePending, savedCapturingWorldEffects, savedDeferTransparentTriangles;
	bool savedScreenTextureValid, savedImmediateHasMatrix;
	float savedAtomicAlphaMultiplier;
	const RwIm3DVertex *savedImmediateVertices;
	int savedImmediateVertexCount;
	RwMatrix savedImmediateMatrix;
	bool active;
} SpOffscreenTarget;
extern SpOffscreenTarget SoftwarePolygons_offscreenTarget;
extern RwCamera *SoftwarePolygons_mainFrameCamera;
extern RwRGBA *SoftwarePolygons_screenTexturePixels;
extern int SoftwarePolygons_screenTextureWidth, SoftwarePolygons_screenTextureHeight;
extern bool SoftwarePolygons_screenTextureValid;
extern float SoftwarePolygons_atomicAlphaMultiplier;
extern bool SoftwarePolygons_deferTransparentTriangles, SoftwarePolygons_capturingWorldEffects, SoftwarePolygons_offscreenFrameActive;
extern const RwIm3DVertex *SoftwarePolygons_immediateVertices;
extern int SoftwarePolygons_immediateVertexCount;
extern RwMatrix SoftwarePolygons_immediateMatrix;
extern bool SoftwarePolygons_immediateHasMatrix;
extern bool SoftwarePolygons_immediateHasUV; // rouz edit (Claude)
bool SoftwarePolygons_beginOffscreenTarget(int targetWidth, int targetHeight, const RwRGBA *topColor, const RwRGBA *bottomColor, unsigned int cachedTextures);
bool SoftwarePolygons_endOffscreenTarget(RwRaster *raster);
void SoftwarePolygons_releaseOffscreenTarget(void);
// Uploads the CPU framebuffer into the presentation raster and draws it over the screen, defined in SoftwarePolygons_post.c
void SoftwarePolygons_presentRaster(RwRaster *texture);
//+ rouz edit (Claude)
// Capture the librw stencil, fog and alpha-test states for a draw, defined in SoftwarePolygons_post.c
SpStencilState SoftwarePolygons_getStencilState(void);
SpFogState SoftwarePolygons_getFogState(const RwCamera *camera);
SpAlphaTestState SoftwarePolygons_getAlphaTestState(void);
// Material and effect texture caches, defined in SoftwarePolygons_texcache.c
const SpCachedTexture *SoftwarePolygons_getCachedTexture(RwTexture *source);
const SpCachedTexture *SoftwarePolygons_getCachedEffectTexture(RwRaster *raster);
void SoftwarePolygons_advanceTextureCaches(void);
void SoftwarePolygons_releaseTextureCaches(void);
unsigned int SoftwarePolygons_textureCacheCount(void);
// The librw raster and texture fields the caches compare, filled by SoftwarePolygons.cpp
typedef struct SpRasterInfo { int width, height, format; bool cameraTexture, renderTarget; } SpRasterInfo;
typedef struct SpTextureInfo { RwRaster *raster; uint32_t filter; const char *name, *mask; } SpTextureInfo;
// librw views used by the texture caches, defined in SoftwarePolygons.cpp
RwImage *SoftwarePolygons_readTextureImage(RwRaster *raster, bool *topDown);
bool SoftwarePolygons_describeRaster(RwRaster *raster, SpRasterInfo *info);
bool SoftwarePolygons_describeTexture(RwTexture *source, SpTextureInfo *info);
uint32_t SoftwarePolygons_textureFilterState(void);
//- rouz edit (Claude)
#ifdef __cplusplus
}
#endif

// std::min and std::max with their exact comparison order
static inline float sp_minf(float a, float b) { return b < a ? b : a; }
static inline float sp_maxf(float a, float b) { return a < b ? b : a; }
static inline int sp_mini(int a, int b) { return b < a ? b : a; }
static inline int sp_maxi(int a, int b) { return a < b ? b : a; }

static inline float sp_addressCoordinate(float value, int mode)
{
	// Map repeating and mirrored UVs into one texture period
	if(mode == SP_ADDRESS_CLAMP)
		return sp_maxf(0.0f, sp_minf(1.0f, value));
	if(mode == SP_ADDRESS_BORDER && (value < 0.0f || value > 1.0f))
		return -1.0f;
	if(mode == SP_ADDRESS_MIRROR){
		float period = fmodf(value, 2.0f);
		if(period < 0.0f) period += 2.0f;
		return period <= 1.0f ? period : 2.0f-period;
	}
	return value - floorf(value);
}

// Match the magnification filter selected by each RenderWare texture
static inline bool sp_filterUsesLinear(uint32_t filter)
{
	// Select linear filtering for modes whose magnification filter is linear
	return filter == SP_FILTER_LINEAR || filter == SP_FILTER_MIPLINEAR ||
		filter == SP_FILTER_LINEARMIPLINEAR;
}

static inline bool sp_filterUsesMipmaps(uint32_t filter)
{
	// Enable minification levels only for RenderWare filters that request them
	return filter == SP_FILTER_MIPNEAREST || filter == SP_FILTER_MIPLINEAR ||
		filter == SP_FILTER_LINEARMIPNEAREST || filter == SP_FILTER_LINEARMIPLINEAR;
}

static inline bool sp_filterBlendsMipLevels(uint32_t filter)
{
	// Interpolate between mip levels for the two linear-mipmap modes
	return filter == SP_FILTER_LINEARMIPNEAREST || filter == SP_FILTER_LINEARMIPLINEAR;
}

static inline void sp_applyTextureSamplingMode(SpTextureSampler *sampler, int mode)
{
	// Override the source filter once per triangle while preserving its address modes
	if(mode == SOFTPOLY_TEXTURE_SAMPLING_NEAREST || mode == SOFTPOLY_TEXTURE_SAMPLING_BILINEAR){
		sampler->linear = mode == SOFTPOLY_TEXTURE_SAMPLING_BILINEAR;
		sampler->mipmapped = false;
		sampler->mipLinear = false;
	}
	// Use one point-sampled texel from the nearest mip level in the new middle mode
	if(mode == SOFTPOLY_TEXTURE_SAMPLING_NEAREST_MIP){
		sampler->linear = false;
		sampler->mipmapped = true;
		sampler->mipLinear = false;
	}
	// Skip texture lookup and mip selection for diagnostic solid-color shading
	if(mode == SOFTPOLY_TEXTURE_SAMPLING_SOLID_COLOR){
		sampler->solidColor = true;
		sampler->mipmapped = false;
	}
}

static inline float sp_estimateScreenTextureLod(const SpTextureSampler *sampler, float pixelWidth, float pixelHeight)
{
	// Estimate texture minification for a rectangle mapped across framebuffer pixels
	if(!sampler->mipmapped || sampler->mipLevelCount <= 0 ||
	   !(pixelWidth > 0.0f) || !(pixelHeight > 0.0f))
		return 0.0f;
	const float footprint = sp_maxf(sampler->width/pixelWidth, sampler->height/pixelHeight);
	if(!(footprint > 1.0f) || !isfinite(footprint))
		return 0.0f;
	return sp_maxf(0.0f, sp_minf((float)sampler->mipLevelCount, log2f(footprint)));
}

static inline bool sp_sampleTextureLinear(const SpTextureSampler *sampler, float u, float v, RwRGBA *texel)
{
	// Bilinearly sample a texture with its configured address modes
	if(!isfinite(u) || !isfinite(v) || sampler->width <= 0 || sampler->height <= 0)
		return false;
	const bool wrapU = sampler->addressU == SP_ADDRESS_WRAP;
	const bool wrapV = sampler->addressV == SP_ADDRESS_WRAP;
	if(wrapU)
		u -= floorf(u);
	else{
		u = sp_addressCoordinate(u, sampler->addressU);
		if(u < 0.0f)
			return false;
	}
	if(wrapV)
		v -= floorf(v);
	else{
		v = sp_addressCoordinate(v, sampler->addressV);
		if(v < 0.0f)
			return false;
	}
	// Convert shader coordinates to the CPU image's row orientation
	const float imageV = sampler->topDown ? v : 1.0f-v;
	float x = u*sampler->width-0.5f;
	float y = imageV*sampler->height-0.5f;
	if(!wrapU)
		x = sp_maxf(0.0f, sp_minf((float)(sampler->width-1), x));
	if(!wrapV)
		y = sp_maxf(0.0f, sp_minf((float)(sampler->height-1), y));
	const int rawX0 = (int)floorf(x), rawY0 = (int)floorf(y);
	const int rawX1 = rawX0+1, rawY1 = rawY0+1;
	// Wrap the neighboring texels with boundary checks because both indices are at most one texel outside the image
	const int x0 = wrapU ? (rawX0 < 0 ? sampler->width-1 : rawX0) : sp_mini(sampler->width-1, rawX0);
	const int x1 = wrapU ? (rawX1 == sampler->width ? 0 : rawX1) : sp_mini(sampler->width-1, rawX1);
	const int y0 = wrapV ? (rawY0 < 0 ? sampler->height-1 : rawY0) : sp_mini(sampler->height-1, rawY0);
	const int y1 = wrapV ? (rawY1 == sampler->height ? 0 : rawY1) : sp_mini(sampler->height-1, rawY1);
	const float tx = x-rawX0, ty = y-rawY0;
	const uint8_t *p00 = sampler->pixels + (size_t)y0*sampler->stride + (size_t)x0*4;
	const uint8_t *p10 = sampler->pixels + (size_t)y0*sampler->stride + (size_t)x1*4;
	const uint8_t *p01 = sampler->pixels + (size_t)y1*sampler->stride + (size_t)x0*4;
	const uint8_t *p11 = sampler->pixels + (size_t)y1*sampler->stride + (size_t)x1*4;
	uint8_t *channels[4] = { &texel->red, &texel->green, &texel->blue, &texel->alpha };
	for(int channel = 0; channel < 4; channel++){
		const float top = p00[channel]*(1.0f-tx) + p10[channel]*tx;
		const float bottom = p01[channel]*(1.0f-tx) + p11[channel]*tx;
		*channels[channel] = (uint8_t)(top*(1.0f-ty) + bottom*ty);
	}
	return true;
}

static inline bool sp_sampleTextureBase(const SpTextureSampler *sampler, float u, float v, RwRGBA *texel)
{
	// Sample using the selected filter after applying RenderWare address modes
	if(!isfinite(u) || !isfinite(v))
		return false;
	// Use the same point or linear filter selected by the RenderWare texture
	if(sampler->linear)
		return sp_sampleTextureLinear(sampler, u, v, texel);
	v = 1.0f-v;
	if(sampler->wrap){
		// The common repeat mode needs no clamp, mirror or border handling.
		u -= floorf(u);
		v -= floorf(v);
	}else{
		u = sp_addressCoordinate(u, sampler->addressU);
		v = sp_addressCoordinate(v, sampler->addressV);
		if(u < 0.0f || v < 0.0f)
			return false;
	}
	const int x = sp_mini(sampler->width-1, (int)(u*sampler->width));
	int y = sp_mini(sampler->height-1, (int)(v*sampler->height));
	// Convert the GL sampler's bottom origin to ordinary CPU image rows
	if(sampler->topDown)
		y = sampler->height-1-y;
	const uint8_t *pixel = sampler->pixels + (size_t)y*sampler->stride + (size_t)x*4;
	texel->red = pixel[0];
	texel->green = pixel[1];
	texel->blue = pixel[2];
	texel->alpha = pixel[3];
	return true;
}

static inline bool sp_sampleTextureLevel(const SpTextureSampler *sampler, int level,
	float u, float v, RwRGBA *texel)
{
	// Select one cached mip level before applying the existing point or bilinear sampler
	SpTextureSampler selected = *sampler;
	if(level > 0){
		const SpCachedMipLevel *mip = &sampler->mipLevels[level-1];
		selected.pixels = mip->pixels;
		selected.width = mip->width;
		selected.height = mip->height;
		selected.stride = mip->stride;
	}
	selected.mipLevels = NULL;
	selected.mipLevelCount = 0;
	selected.mipmapped = false;
	return sp_sampleTextureBase(&selected, u, v, texel);
}

static inline bool sp_sampleTexture(const SpTextureSampler *sampler, float u, float v, RwRGBA *texel)
{
	// Return opaque middle grey so untextured materials remain distinguishable without brightening the scene
	if(sampler->solidColor){
		texel->red = 128;
		texel->green = 128;
		texel->blue = 128;
		texel->alpha = 255;
		return true;
	}
	// Blend neighboring mip levels when the texture footprint is smaller than one screen pixel
	if(!sampler->mipmapped || sampler->mipLevelCount <= 0 || !isfinite(sampler->lod) || sampler->lod <= 0.0f)
		return sp_sampleTextureBase(sampler, u, v, texel);
	const float lod = sp_maxf(0.0f, sp_minf((float)sampler->mipLevelCount, sampler->lod));
	if(!sampler->mipLinear){
		const int level = sp_mini(sampler->mipLevelCount, (int)floorf(lod+0.5f));
		return sp_sampleTextureLevel(sampler, level, u, v, texel);
	}
	const int lowerLevel = (int)floorf(lod);
	const int upperLevel = sp_mini(sampler->mipLevelCount, lowerLevel+1);
	const float levelWeight = lod-lowerLevel;
	// Sample one mip level when its selected weight is exact
	if(levelWeight <= 0.0f || upperLevel == lowerLevel)
		return sp_sampleTextureLevel(sampler, lowerLevel, u, v, texel);
	RwRGBA lower = {0}, upper = {0};
	const bool haveLower = sp_sampleTextureLevel(sampler, lowerLevel, u, v, &lower);
	const bool haveUpper = upperLevel != lowerLevel &&
		sp_sampleTextureLevel(sampler, upperLevel, u, v, &upper);
	if(!haveLower && !haveUpper)
		return false;
	if(!haveLower){
		*texel = upper;
		return true;
	}
	if(!haveUpper || upperLevel == lowerLevel){
		*texel = lower;
		return true;
	}
	// Interpolate all channels between the selected mip samples
	const uint8_t low[4] = { lower.red, lower.green, lower.blue, lower.alpha };
	const uint8_t high[4] = { upper.red, upper.green, upper.blue, upper.alpha };
	uint8_t result[4];
	// Keep straight-alpha colors clean while mixing their mip levels
	const float lowAlpha = low[3]*(1.f/255.f), highAlpha = high[3]*(1.f/255.f);
	const float mixedAlpha = lowAlpha*(1.0f-levelWeight)+highAlpha*levelWeight;
	for(int channel = 0; channel < 3; channel++){
		const float mixedColor = mixedAlpha > 0.0f
			? (low[channel]*lowAlpha*(1.0f-levelWeight)+high[channel]*highAlpha*levelWeight)/mixedAlpha : 0.0f;
		result[channel] = (uint8_t)(mixedColor+0.5f);
	}
	result[3] = (uint8_t)(mixedAlpha*255.0f+0.5f);
	texel->red = result[0];
	texel->green = result[1];
	texel->blue = result[2];
	texel->alpha = result[3];
	return true;
}

static inline float sp_edge(const SpScreenVertex *a, const SpScreenVertex *b, float x, float y)
{
	return (x-a->x)*(b->y-a->y) - (y-a->y)*(b->x-a->x);
}

static inline void sp_applyFog(float color[3], float distance, const SpFogState *fog)
{
	// Blend visible color toward the fog color using librw's linear fog curve
	if(!fog->enabled || fog->range == 0.0f || !isfinite(fog->range) || !isfinite(distance))
		return;
	const float visibility = sp_maxf(0.0f, sp_minf(1.0f, (distance-fog->end)*fog->range));
	const float fogColor[3] = { fog->color.red*(1.f/255.f), fog->color.green*(1.f/255.f), fog->color.blue*(1.f/255.f) };
	for(int channel = 0; channel < 3; channel++)
		color[channel] = fogColor[channel]+(color[channel]-fogColor[channel])*visibility;
}

static inline bool sp_immediateAlphaTestPasses(const SpAlphaTestState *state, float alpha)
{
	// Apply the alpha comparisons supported by the active RenderWare backend
	if(!state->enabled || state->gsEmulation)
		return true;
	const float reference = state->reference*(1.f/255.f);
	if(state->function == SP_ALPHA_GREATEREQUAL)
		return alpha >= reference;
	if(state->function == SP_ALPHA_LESS)
		return alpha < reference;
	return true;
}
// RenderWare light types, checked against librw in SoftwarePolygons.cpp
enum { SP_LIGHT_DIRECTIONAL = 1, SP_LIGHT_POINT = 0x80, SP_LIGHT_SPOT, SP_LIGHT_SOFTSPOT };

// A cached inverse-transpose basis for transforming normals by one object or bone matrix
typedef struct SpNormalTransform {
	RwV3d right, up, at;
	float inverseDeterminant;
	bool valid;
} SpNormalTransform;

// One world light collected for CPU vertex lighting
typedef struct SpCpuLight {
	int type;
	RwV3d position, direction;
	RwRGBAReal color;
	float radius, minusCosAngle;
} SpCpuLight;

// librw's V3d::transformPoints and transformVectors for one vector
static inline void sp_transformPoint(RwV3d *out, const RwV3d *in, const RwMatrix *m)
{
	RwV3d tmp;
	tmp.x = in->x*m->right.x + in->y*m->up.x + in->z*m->at.x + m->pos.x;
	tmp.y = in->x*m->right.y + in->y*m->up.y + in->z*m->at.y + m->pos.y;
	tmp.z = in->x*m->right.z + in->y*m->up.z + in->z*m->at.z + m->pos.z;
	*out = tmp;
}

static inline void sp_transformVector(RwV3d *out, const RwV3d *in, const RwMatrix *m)
{
	RwV3d tmp;
	tmp.x = in->x*m->right.x + in->y*m->up.x + in->z*m->at.x;
	tmp.y = in->x*m->right.y + in->y*m->up.y + in->z*m->at.y;
	tmp.z = in->x*m->right.z + in->y*m->up.z + in->z*m->at.z;
	*out = tmp;
}

static inline SpNormalTransform sp_makeNormalTransform(const RwMatrix *matrix)
{
	// Precompute an inverse-transpose basis for one object or bone matrix
	const RwV3d *right = &matrix->right;
	const RwV3d *up = &matrix->up;
	const RwV3d *at = &matrix->at;
	SpNormalTransform transform;
	transform.inverseDeterminant = 0.0f;
	transform.valid = false;
	transform.right.x = up->y*at->z-up->z*at->y;
	transform.right.y = up->z*at->x-up->x*at->z;
	transform.right.z = up->x*at->y-up->y*at->x;
	transform.up.x = at->y*right->z-at->z*right->y;
	transform.up.y = at->z*right->x-at->x*right->z;
	transform.up.z = at->x*right->y-at->y*right->x;
	transform.at.x = right->y*up->z-right->z*up->y;
	transform.at.y = right->z*up->x-right->x*up->z;
	transform.at.z = right->x*up->y-right->y*up->x;
	const float determinant = right->x*transform.right.x+
		right->y*transform.right.y+right->z*transform.right.z;
	if(isfinite(determinant) && fabsf(determinant) > 0.00000001f){
		transform.inverseDeterminant = 1.0f/determinant;
		transform.valid = true;
	}
	return transform;
}

static inline void sp_transformNormal(RwV3d *output, const RwV3d *normal,
	const SpNormalTransform *transform, const RwMatrix *fallbackMatrix)
{
	// Apply the cached inverse transpose and retain a fallback for singular transforms
	if(transform->valid){
		output->x = (transform->right.x*normal->x+transform->up.x*normal->y+
			transform->at.x*normal->z)*transform->inverseDeterminant;
		output->y = (transform->right.y*normal->x+transform->up.y*normal->y+
			transform->at.y*normal->z)*transform->inverseDeterminant;
		output->z = (transform->right.z*normal->x+transform->up.z*normal->y+
			transform->at.z*normal->z)*transform->inverseDeterminant;
	}else
		sp_transformVector(output, normal, fallbackMatrix);
}

// Everything the per-vertex transform and lighting loop of renderAtomic reads
typedef struct SpVertexJob {
	int numVertices;
	const RwV3d *vertices, *normals;
	const RwTexCoords *texCoords0, *texCoords1;
	const RwRGBA *colors;
	// Skinning, with boneMatrices NULL for unskinned geometry
	const float *weights;
	const uint8_t *indices;
	const RwMatrix *boneMatrices;
	const SpNormalTransform *boneNormalTransforms;
	int boneCount;
	// Object and camera transforms
	const RwMatrix *model, *modelView, *viewMatrix;
	SpNormalTransform modelNormalTransform;
	float nearPlane;
	bool perspective;
	float viewWindowX, viewWindowY, viewOffsetX, viewOffsetY;
	// Lighting and the optional Neo material inputs
	bool needsVertexNormals, dynamicLighting, geometryLit;
	const SpCpuLight *lights;
	int lightCount;
	bool vehicleAtomic, rimlightAtomic, glossAtomic;
	RwV3d vehicleEyePosition, vehicleSpecDirections[5];
	RwRGBAReal vehicleSpecColors[5];
	float vehicleSpecPowers[5];
	RwV3d rimViewDirection;
	float rimOffset, rimScale, rimIntensity, rimRampStart[3], rimRampEnd[3];
	RwV3d glossEyePosition, glossLightDirection;
} SpVertexJob;

#ifdef __cplusplus
extern "C" {
#endif
// Transforms, lights and projects every vertex of an atomic into zero-initialised output, defined in SoftwarePolygons_vertex.c
void SoftwarePolygons_transformVertices(const SpVertexJob *job, SpScreenVertex *transformed);
#ifdef __cplusplus
}
#endif
// One material's resolved colors, textures, effects and UV transforms, shared by all its triangles in an atomic
typedef struct SpMaterialState {
	RwRGBA color;
	RwRGBA blendColor;
	float surfaceAmbient, surfaceDiffuse;
	RwTexture *source;
	const SpCachedTexture *cached;
	SpEnvironmentState environment;
	SpDualTextureState dualTexture;
	SpGlossState gloss;
	SpVehicleState vehicleState;
	RwMatrix *baseUVTransform;
	RwMatrix *dualUVTransform;
	bool resolved;
} SpMaterialState;

// A transparent triangle retained until the opaque world has been drawn
typedef struct SpDeferredTriangle {
	SpScreenVertex vertices[3];
	RwRGBA color;
	bool hasVertexColors;
	RwRGBAReal ambient;
	float surfaceAmbient, surfaceDiffuse;
	RwTexture *source;
	const SpCachedTexture *cached;
	SpEnvironmentState environment;
	SpDualTextureState dualTexture;
	SpGlossState gloss;
	SpVehicleState vehicleState;
	uint32_t cullMode;
	SpFogState fog;
	SpStencilState stencil;
	SpAlphaTestState alphaTest;
	bool vertexAlphaEnabled, depthWrite, dynamicLighting, rimlight, vehicle;
	uint32_t sourceBlend, destinationBlend;
	float alphaMultiplier, sortDepth;
} SpDeferredTriangle;

// The render state captured once per atomic for all of its triangles
typedef struct SpAtomicDrawState {
	float nearPlane, farPlane;
	bool perspective, hasVertexColors;
	RwRGBAReal ambient;
	bool dynamicLighting, rimlight, vehicle;
	uint32_t cullMode;
	SpFogState fog;
	SpStencilState stencil;
	SpAlphaTestState alphaTest;
	bool vertexAlphaEnabled, depthWrite;
	uint32_t sourceBlend, destinationBlend;
	float alphaMultiplier;
	// Sorted transparency, with the callback that retains a deferred triangle
	bool deferTransparent;
	void (*defer)(const SpDeferredTriangle *triangle);
	bool envMapFlipU;
} SpAtomicDrawState;

// Applies a RenderWare affine transform to one texture coordinate pair
static inline void sp_transformTextureCoordinate(const RwMatrix *matrix, float *u, float *v)
{
	if(!matrix || !u || !v)
		return;
	RwV3d source = { *u, *v, 0.0f };
	RwV3d transformed;
	sp_transformPoint(&transformed, &source, matrix);
	*u = transformed.x;
	*v = transformed.y;
}

#ifdef __cplusplus
extern "C" {
#endif
// The per-triangle stages of renderAtomic, defined in SoftwarePolygons_vertex.c
int SoftwarePolygons_clipTriangle(const SpScreenVertex *a, const SpScreenVertex *b, const SpScreenVertex *c,
	const SpAtomicDrawState *draw, SpScreenVertex *polygon);
void SoftwarePolygons_drawMaterialPolygon(const SpScreenVertex *polygon, int polygonCount,
	const SpMaterialState *state, const SpAtomicDrawState *draw);
void SoftwarePolygons_drawDeferredTriangle(const SpDeferredTriangle *triangle);
//+ rouz edit (Claude)
// Retain, discard and free the deferred transparent triangles, defined in SoftwarePolygons_post.c
void SoftwarePolygons_deferTriangle(const SpDeferredTriangle *triangle);
void SoftwarePolygons_clearTransparentTriangles(void);
void SoftwarePolygons_releaseTransparentTriangles(void);
//- rouz edit (Claude)
//+ rouz edit (Claude)
// Per atomic effect tags set by SoftwarePolygons_Attach, defined in SoftwarePolygons_post.c
#define SP_ATOMIC_GLOSS		1u
#define SP_ATOMIC_RIMLIGHT	2u
#define SP_ATOMIC_VEHICLE	4u
void SoftwarePolygons_setAtomicFlags(const void *atomic, unsigned flags);	// Flags 0 removes the atomic
unsigned SoftwarePolygons_getAtomicFlags(const void *atomic);
void SoftwarePolygons_clearAtomicFlags(void);
extern void *SoftwarePolygons_pipeline;	// The CPU rw::ObjPipeline, set by SoftwarePolygons_Install
// The C++ views of the pipeline and atomics, defined in SoftwarePolygons.cpp
void SoftwarePolygons_renderAtomicCPU(void *atomic);
bool SoftwarePolygons_atomicUsesDefaultRender(void *atomic);
void SoftwarePolygons_uninstallPipeline(void);
// The framebuffer width limit, a debug menu tweak, defined in SoftwarePolygons_entry.c
extern int SoftwarePolygons_maxFramebufferWidthPixels;
//- rouz edit (Claude)

// One indexed immediate 3D batch with its render state already captured
typedef struct SpImmediate3DJob {
	const RwIm3DVertex *vertices;
	int vertexCount;
	RwMatrix modelView;
	int primitiveType;
	const unsigned short *indices;
	int count;
	float nearPlane, farPlane;
	bool perspective, vertexAlphaEnabled;
	const SpTextureSampler *sampler;
	uint32_t sourceBlend, destinationBlend;
	bool depthTest, depthWrite;
	uint32_t cullMode;
	SpFogState fog;
	SpStencilState stencil;
	SpAlphaTestState alphaTest;
} SpImmediate3DJob;
// Projects an immediate 3D batch and rasterizes its lines, points or triangles
void SoftwarePolygons_renderImmediate3D(const SpImmediate3DJob *job);

// One screen-space immediate batch with its render state already captured
typedef struct SpImmediate2DJob {
	const RwIm2DVertex *vertices;
	int vertexCount;
	const unsigned short *indices;
	int indexCount;
	int primitiveType;
	float scaleX, scaleY;
	float nearPlane, farPlane;
	const float *secondaryUVs;
	const SpTextureSampler *secondarySampler;
	float secondaryScaleX, secondaryScaleY;
	bool vertexAlphaEnabled;
	const SpTextureSampler *sampler;
	const SpCachedTexture *cached;
	uint32_t sourceBlend, destinationBlend;
	bool depthTest, depthWrite;
	uint32_t cullMode;
	SpFogState fog;
	SpStencilState stencil;
	SpAlphaTestState alphaTest;
} SpImmediate2DJob;
// Converts a screen-space batch to CPU pixels and rasterizes its lines, points or triangles
void SoftwarePolygons_renderImmediate2D(const SpImmediate2DJob *job);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

//+ rouz edit (Claude)
// The librw geometry, skin, light and material fields renderAtomic reads, checked against librw in SoftwarePolygons.cpp
enum {
	SP_GEOMETRY_NORMALS = 0x10,
	SP_GEOMETRY_LIGHT = 0x20,
	SP_GEOMETRY_MODULATE = 0x40
};
enum {
	SP_MATFX_NOTHING, SP_MATFX_BUMPMAP, SP_MATFX_ENVMAP, SP_MATFX_BUMPENVMAP,
	SP_MATFX_DUAL, SP_MATFX_UVTRANSFORM, SP_MATFX_DUALUVTRANSFORM
};
enum { SP_LIGHTFLAG_ATOMICS = 1 };

typedef struct SpTriangle { uint16_t v[3]; uint16_t matId; } SpTriangle;

// The camera and geometry an atomic is drawn with
typedef struct SpAtomicInfo {
	RwCamera *camera;
	bool haveWorld;
	uint32_t geometryFlags;
	int numVertices, numTriangles, numTexCoordSets, numMaterials;
	const SpTriangle *triangles;
	const RwV3d *vertices, *normals;
	const RwTexCoords *texCoords[2];	// NULL past numTexCoordSets
	const RwRGBA *colors;
	RpMaterial **materials;
	const RwMatrix *viewMatrix;
	float nearPlane, farPlane;
	bool perspective;
	float viewWindowX, viewWindowY, viewOffsetX, viewOffsetY;
	bool envMapFlipU;
} SpAtomicInfo;

// The skin weights and the animated hierarchy matrices of a skinned atomic
typedef struct SpSkinInfo {
	int numBones;
	const RwMatrix *inverseMatrices;
	const float *weights;
	const uint8_t *indices;
	const RwMatrix *hierarchyMatrices;
	bool localSpace;
} SpSkinInfo;

typedef struct SpLightInfo {
	RwFrame *frame;
	int type;
	uint32_t flags;
	RwRGBAReal color;
	float radius, minusCosAngle;
} SpLightInfo;

// A material and its MatFX data, without MatFX the effect fields are zero and the effect indices -1
typedef struct SpMaterialInfo {
	RwRGBA color;
	float ambient, diffuse, specular;
	RwTexture *texture;
	bool hasMatFX;
	uint32_t matfxType;
	RwMatrix *baseUVTransform, *dualUVTransform;
	int envIndex;
	RwTexture *envTexture;
	RwFrame *envFrame;
	float envCoefficient;
	bool envFramebufferAlpha;
	int bumpIndex;
	RwTexture *bumpTexture;
	float bumpCoefficient;
	RwTexture *dualTexture;
	uint32_t dualSourceBlend, dualDestinationBlend;
	bool envMapApplyLight, envMapUseMatColor;
	RwRGBA envMapColor;
} SpMaterialInfo;

#ifdef __cplusplus
extern "C" {
#endif
// librw views for renderAtomic, defined in SoftwarePolygons.cpp
bool SoftwarePolygons_describeAtomic(RpAtomic *atomic, SpAtomicInfo *info);	// False without a camera or CPU geometry
bool SoftwarePolygons_describeSkin(RpAtomic *atomic, SpSkinInfo *info);	// False unless the skin matches its hierarchy
void SoftwarePolygons_enumerateLights(RpAtomic *atomic, RpLight **directionals, int *numDirectionals,
	RpLight **locals, int *numLocals, RwRGBAReal *ambient);
void SoftwarePolygons_describeLight(RpLight *light, SpLightInfo *info);
void SoftwarePolygons_describeMaterial(RpMaterial *material, bool wantMatFX, SpMaterialInfo *info);
bool SoftwarePolygons_invertMatrix(RwMatrix *out, const RwMatrix *in);
void SoftwarePolygons_getRimTweaks(float start[4], float end[4], float *offset, float *scale, float *scaling);
void SoftwarePolygons_getVehicleTweaks(float *power, float *fresnel, float specular[4]);
float SoftwarePolygons_getWorldLightmapBlend(void);
// Draws one atomic through the CPU rasterizer, defined in SoftwarePolygons_atomic.c
void SoftwarePolygons_renderAtomicGeometry(RpAtomic *atomic);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
