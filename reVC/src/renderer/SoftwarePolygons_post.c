//+ rouz edit (Claude)
// Full-frame post effects of the software polygon renderer, moved out of SoftwarePolygons.cpp
#include "common.h"

#if defined(REVC_SOFTWARE_POLYGONS) && defined(RW_GL3)

#include <string.h>
#include <stdlib.h> // rouz edit (Claude)
#include "SoftwarePolygons_internal.h"
#include "RwHelper_backend.h"
#include "SoftwarePolygons.h"

void *cita_win_malloc(size_t, const char *, const char *, int);
void cita_win_free(void *, const char *, const char *, int);

RwRGBA *SoftwarePolygons_previousFramePixels;
int SoftwarePolygons_previousFrameWidth, SoftwarePolygons_previousFrameHeight;
bool SoftwarePolygons_previousFrameValid;
bool SoftwarePolygons_framePending;
RwRaster *SoftwarePolygons_texture;
SpOffscreenTarget SoftwarePolygons_offscreenTarget;
RwCamera *SoftwarePolygons_mainFrameCamera;
RwRGBA *SoftwarePolygons_screenTexturePixels;
int SoftwarePolygons_screenTextureWidth, SoftwarePolygons_screenTextureHeight;
bool SoftwarePolygons_screenTextureValid;
float SoftwarePolygons_atomicAlphaMultiplier = 1.0f;
bool SoftwarePolygons_deferTransparentTriangles, SoftwarePolygons_capturingWorldEffects, SoftwarePolygons_offscreenFrameActive;
const RwIm3DVertex *SoftwarePolygons_immediateVertices;
int SoftwarePolygons_immediateVertexCount;
RwMatrix SoftwarePolygons_immediateMatrix;
bool SoftwarePolygons_immediateHasMatrix;
bool SoftwarePolygons_immediateHasUV;

//+ rouz edit (Claude)
// The stage switches and sampling modes, written by the controls window thread and read by the game thread
_Static_assert(SOFTPOLY_SETTING_COUNT == 15, "one default per SOFTPOLY_ setting");
static volatile int32_t sp_settings[SOFTPOLY_SETTING_COUNT] = {
	SOFTPOLY_TEXTURE_SAMPLING_NEAREST_MIP, SOFTPOLY_TEXTURE_SAMPLING_NEAREST_MIP,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1
};

int SoftwarePolygons_Get(int setting) { return rl_atomic_load_i32(&sp_settings[setting]); }
void SoftwarePolygons_Set(int setting, int value) { rl_atomic_store_i32(&sp_settings[setting], value); }
//- rouz edit (Claude)

static inline unsigned int sp_minu(unsigned int a, unsigned int b) { return b < a ? b : a; }

void SoftwarePolygons_ApplyColourFilter(int mode, int red, int green, int blue, float intensity)
{
	RwRGBA *pixels = SoftwarePolygons_pixels;
	// Reproduce the game's normal or mobile color filter inside the CPU framebuffer
	if(!pixels || !SoftwarePolygons_Get(SOFTPOLY_renderColourFilterStage) || (mode != 2 && mode != 3))
		return;
	const int colors[3] = { red, green, blue };
	uint8_t lookup[3][256];
	for(int channel = 0; channel < 3; channel++){
		const float tint = colors[channel]*intensity*(1.f/255.f);
		const float doubleTint = sp_minf(1.0f, sp_maxf(0.0f, tint*2.0f));
		const float gain = doubleTint*(30.0f*(1.f/255.f))+2.0f*tint;
		const float mobileMult = (colors[channel]-64)/256.0f+1.4f;
		const float mobileAdd = colors[channel]/1536.0f-0.05f;
		for(int value = 0; value < 256; value++){
			const float original = value*(1.f/255.f);
			float filtered = original;
			if(mode == 2){
				// Match the five color filter shader iterations for each input byte
				for(int step = 0; step < 5; step++)
					filtered = sp_maxf(0.0f, sp_minf(1.0f, original*(1.0f-30.0f*(1.f/255.f))+filtered*gain));
			}else
				filtered = sp_maxf(0.0f, sp_minf(1.0f, original*mobileMult+mobileAdd));
			lookup[channel][value] = (uint8_t)(filtered*255.0f+0.5f);
		}
	}
	// Apply the precomputed channel maps to every CPU pixel before texture upload
	const size_t count = (size_t)SoftwarePolygons_width*SoftwarePolygons_height;
	for(size_t i = 0; i < count; i++){
		pixels[i].red = lookup[0][pixels[i].red];
		pixels[i].green = lookup[1][pixels[i].green];
		pixels[i].blue = lookup[2][pixels[i].blue];
	}
}

// Whether the history frame exists and matches the current framebuffer size
static bool previousFrameUsable(void)
{
	return SoftwarePolygons_framePending && SoftwarePolygons_pixels && SoftwarePolygons_previousFramePixels &&
		SoftwarePolygons_previousFrameValid && SoftwarePolygons_previousFrameWidth == SoftwarePolygons_width &&
		SoftwarePolygons_previousFrameHeight == SoftwarePolygons_height;
}

void SoftwarePolygons_ApplyPreviousFrameOverlay(int red, int green, int blue, int alpha)
{
	RwRGBA *pixels = SoftwarePolygons_pixels;
	const RwRGBA *previousFramePixels = SoftwarePolygons_previousFramePixels;
	// Composite the previous software frame with the supplied tint and opacity
	if(!previousFrameUsable() || alpha <= 0)
		return;
	const unsigned int opacity = (unsigned int)sp_mini(255, alpha);
	const unsigned int tint[3] = {
		(unsigned int)sp_maxi(0, sp_mini(255, red)),
		(unsigned int)sp_maxi(0, sp_mini(255, green)),
		(unsigned int)sp_maxi(0, sp_mini(255, blue))
	};
	const size_t count = (size_t)SoftwarePolygons_width*SoftwarePolygons_height;
	for(size_t i = 0; i < count; i++){
		const unsigned int current[3] = { pixels[i].red, pixels[i].green, pixels[i].blue };
		const unsigned int previous[3] = { previousFramePixels[i].red, previousFramePixels[i].green, previousFramePixels[i].blue };
		uint8_t *destination[3] = { &pixels[i].red, &pixels[i].green, &pixels[i].blue };
		for(int channel = 0; channel < 3; channel++){
			const unsigned int numerator = current[channel]*(255-opacity)*255u+
				previous[channel]*tint[channel]*opacity+32512u;
			*destination[channel] = (uint8_t)(numerator/65025u);
		}
	}
}

void SoftwarePolygons_ApplyPreviousFrameBlur(int red, int green, int blue, bool offset)
{
	RwRGBA *pixels = SoftwarePolygons_pixels;
	const RwRGBA *previousFramePixels = SoftwarePolygons_previousFramePixels;
	const int width = SoftwarePolygons_width, height = SoftwarePolygons_height;
	// Reproduce the normal postfx blur overlay with CPU history samples
	if(!previousFrameUsable())
		return;
	const unsigned int tint[3] = {
		(unsigned int)sp_maxi(0, sp_mini(255, red)),
		(unsigned int)sp_maxi(0, sp_mini(255, green)),
		(unsigned int)sp_maxi(0, sp_mini(255, blue))
	};
	const unsigned int doubledTint[3] = {
		sp_minu(255u, tint[0]*2u), sp_minu(255u, tint[1]*2u), sp_minu(255u, tint[2]*2u)
	};
	for(int y = 0; y < height; y++)
		for(int x = 0; x < width; x++){
			const int shiftedX = offset ? sp_maxi(0, x-1) : x;
			const int shiftedY = offset ? sp_maxi(0, y-1) : y;
			const size_t index = (size_t)y*width+x;
			const size_t shiftedIndex = (size_t)shiftedY*width+shiftedX;
			const unsigned int current[3] = { pixels[index].red, pixels[index].green, pixels[index].blue };
			const unsigned int previous[3] = { previousFramePixels[index].red, previousFramePixels[index].green, previousFramePixels[index].blue };
			const unsigned int shifted[3] = { previousFramePixels[shiftedIndex].red, previousFramePixels[shiftedIndex].green, previousFramePixels[shiftedIndex].blue };
			uint8_t *destination[3] = { &pixels[index].red, &pixels[index].green, &pixels[index].blue };
			for(int channel = 0; channel < 3; channel++){
				unsigned int value = (current[channel]*225u*255u+
					shifted[channel]*doubledTint[channel]*30u+32512u)/65025u;
				value = sp_minu(255u, value+(previous[channel]*tint[channel]+127u)/255u);
				value = sp_minu(255u, value+((offset ? shifted[channel] : previous[channel])*tint[channel]+127u)/255u);
				*destination[channel] = (uint8_t)value;
			}
		}
}

void SoftwarePolygons_SavePreviousFrame(bool enabled)
{
	const int width = SoftwarePolygons_width, height = SoftwarePolygons_height;
	// Keep a world-only history frame for motion effects that need temporal input
	if(!enabled || !SoftwarePolygons_framePending || !SoftwarePolygons_pixels){
		SoftwarePolygons_previousFrameValid = false;
		return;
	}
	if(SoftwarePolygons_previousFramePixels &&
	   (SoftwarePolygons_previousFrameWidth != width || SoftwarePolygons_previousFrameHeight != height)){
		cita_win_free(SoftwarePolygons_previousFramePixels, __FILE__, __func__, __LINE__);
		SoftwarePolygons_previousFramePixels = NULL;
		SoftwarePolygons_previousFrameValid = false;
	}
	if(!SoftwarePolygons_previousFramePixels){
		SoftwarePolygons_previousFramePixels = (RwRGBA*)cita_win_malloc((size_t)width*height*sizeof(RwRGBA), __FILE__, __func__, __LINE__);
		if(!SoftwarePolygons_previousFramePixels){
			SoftwarePolygons_previousFrameWidth = SoftwarePolygons_previousFrameHeight = 0;
			SoftwarePolygons_previousFrameValid = false;
			return;
		}
		SoftwarePolygons_previousFrameWidth = width;
		SoftwarePolygons_previousFrameHeight = height;
	}
	memcpy(SoftwarePolygons_previousFramePixels, SoftwarePolygons_pixels, (size_t)width*height*sizeof(RwRGBA));
	SoftwarePolygons_previousFrameValid = true;
}

void SoftwarePolygons_clearFrame(const RwRGBA *top, const RwRGBA *bottom, unsigned int cachedTextures)
{
	RwRGBA *pixels = SoftwarePolygons_pixels;
	const int width = SoftwarePolygons_width, height = SoftwarePolygons_height;
	SoftwarePolygonsFramebuffer *framebuffer = &SoftwarePolygons_framebuffer;
	// Clear the CPU framebuffer to an opaque sky gradient before polygon submission
	for(int y = 0; y < height; y++){
		const float t = height > 1 ? (float)y/(height-1) : 0.0f;
		const RwRGBA clear = {
			(uint8_t)(top->red + (bottom->red-top->red)*t),
			(uint8_t)(top->green + (bottom->green-top->green)*t),
			(uint8_t)(top->blue + (bottom->blue-top->blue)*t),
			255
		};
		RwRGBA *row = pixels + (size_t)y*width;
		for(int x = 0; x < width; x++)
			row[x] = clear;
	}
	// Reset depth and publish the live CPU buffer for debugger inspection
	const size_t count = (size_t)width*height;
	for(size_t i = 0; i < count; i++)
		SoftwarePolygons_depths[i] = 0.0f;
	// Clear stencil before the world pass marks hull openings and similar masks
	memset(SoftwarePolygons_stencils, 0, count);
	// Reset tile bounds alongside per-pixel depth for the new scene frame
	const size_t tileCount = (size_t)SoftwarePolygons_tilesAcross*((height+7)/8);
	for(size_t i = 0; i < tileCount; i++)
		SoftwarePolygons_tileDepthBounds[i] = 0.0f;
	framebuffer->width = width;
	framebuffer->height = height;
	framebuffer->pixels = pixels;
	framebuffer->depths = SoftwarePolygons_depths;
	framebuffer->pipelineCalls = 0;
	framebuffer->missingCpuGeometry = 0;
	framebuffer->submittedAtomics = 0;
	framebuffer->submittedTriangles = 0;
	framebuffer->depthRejectedTriangles = 0;
	framebuffer->triviallyUnclippedTriangles = 0;
	framebuffer->tileDepthRejectedBlocks = 0;
	framebuffer->offscreenTriangles = 0;
	// Reset projected bounds so the debugger shows the current frame only
	framebuffer->nonFiniteTriangles = 0;
	framebuffer->minScreenX = INFINITY;
	framebuffer->maxScreenX = -INFINITY;
	framebuffer->minScreenY = INFINITY;
	framebuffer->maxScreenY = -INFINITY;
	framebuffer->degenerateTriangles = 0;
	framebuffer->culledTriangles = 0;
	framebuffer->coveredPixels = 0;
	framebuffer->simpleOpaqueTriangles = 0;
	framebuffer->simpleOpaquePixels = 0;
	framebuffer->texturedTriangles = 0;
	framebuffer->texturedPixels = 0;
	framebuffer->cachedTextures = cachedTextures;
	framebuffer->textureUploaded = false;
}

void SoftwarePolygons_refractRect(float left, float top, float right, float bottom,
	int screenWidth, int screenHeight, SpTextureSampler *maskSampler, const SpTextureSampler *sceneSampler,
	float leftUOffset, float topVOffset, float rightUOffset, float bottomVOffset, int strength)
{
	RwRGBA *pixels = SoftwarePolygons_pixels;
	const int width = SoftwarePolygons_width, height = SoftwarePolygons_height;
	// Convert logical screen coordinates to the reduced CPU framebuffer
	const float scaleX = (float)width/screenWidth;
	const float scaleY = (float)height/screenHeight;
	const int firstX = sp_maxi(0, (int)floorf(left*scaleX));
	const int lastX = sp_mini(width, (int)ceilf(right*scaleX));
	const int firstY = sp_maxi(0, (int)floorf(top*scaleY));
	const int lastY = sp_mini(height, (int)ceilf(bottom*scaleY));
	// Select a mip level based on the refraction mask footprint at framebuffer resolution
	if(maskSampler)
		maskSampler->lod = sp_estimateScreenTextureLod(maskSampler,
			(right-left)*scaleX, (bottom-top)*scaleY);
	const float inverseWidth = 1.0f/(right-left);
	const float inverseHeight = 1.0f/(bottom-top);
	const float blendStrength = sp_mini(255, strength)*(1.f/255.f);
	// Refract covered pixels while leaving the original scene snapshot unchanged
	for(int y = firstY; y < lastY; y++)
		for(int x = firstX; x < lastX; x++){
			const float screenX = (x+0.5f)/scaleX;
			const float screenY = (y+0.5f)/scaleY;
			const float tx = (screenX-left)*inverseWidth;
			const float ty = (screenY-top)*inverseHeight;
			if(tx < 0.0f || tx > 1.0f || ty < 0.0f || ty > 1.0f)
				continue;
			RwRGBA maskColor = { 255, 255, 255, 255 };
			if(maskSampler && !sp_sampleTexture(maskSampler, tx, ty, &maskColor))
				continue;
			const float amount = blendStrength*maskColor.alpha*(1.f/255.f);
			if(amount <= 0.0f)
				continue;
			const float offsetU = leftUOffset + (rightUOffset-leftUOffset)*tx;
			const float offsetV = topVOffset + (bottomVOffset-topVOffset)*ty;
			RwRGBA refracted;
			if(!sp_sampleTextureLinear(sceneSampler, screenX/screenWidth+offsetU,
			   screenY/screenHeight+offsetV, &refracted))
				continue;
			RwRGBA *destination = &pixels[(size_t)y*width+x];
			destination->red = (uint8_t)(destination->red*(1.0f-amount)+refracted.red*amount);
			destination->green = (uint8_t)(destination->green*(1.0f-amount)+refracted.green*amount);
			destination->blue = (uint8_t)(destination->blue*(1.0f-amount)+refracted.blue*amount);
		}
}

void SoftwarePolygons_blendScreenTexture(float left, float top, float right, float bottom,
	int screenWidth, int screenHeight, SpTextureSampler *sampler,
	int red, int green, int blue, int alpha, bool additive)
{
	RwRGBA *pixels = SoftwarePolygons_pixels;
	const int width = SoftwarePolygons_width, height = SoftwarePolygons_height;
	// Convert logical screen coordinates to the reduced CPU framebuffer
	const float scaleX = (float)width/screenWidth;
	const float scaleY = (float)height/screenHeight;
	const int firstX = sp_maxi(0, (int)floorf(left*scaleX));
	const int lastX = sp_mini(width, (int)ceilf(right*scaleX));
	const int firstY = sp_maxi(0, (int)floorf(top*scaleY));
	const int lastY = sp_mini(height, (int)ceilf(bottom*scaleY));
	// Choose a mip level from the texture footprint in the reduced framebuffer
	sampler->lod = sp_estimateScreenTextureLod(sampler, (right-left)*scaleX, (bottom-top)*scaleY);
	const float inverseWidth = 1.0f/(right-left);
	const float inverseHeight = 1.0f/(bottom-top);
	const float tint[3] = { sp_maxi(0, sp_mini(255, red))*(1.f/255.f),
		sp_maxi(0, sp_mini(255, green))*(1.f/255.f), sp_maxi(0, sp_mini(255, blue))*(1.f/255.f) };
	// Sample and blend the effect texture over each covered framebuffer pixel
	for(int y = firstY; y < lastY; y++)
		for(int x = firstX; x < lastX; x++){
			const float screenX = (x+0.5f)/scaleX;
			const float screenY = (y+0.5f)/scaleY;
			const float tx = (screenX-left)*inverseWidth;
			const float ty = (screenY-top)*inverseHeight;
			if(tx < 0.0f || tx > 1.0f || ty < 0.0f || ty > 1.0f)
				continue;
			RwRGBA texel;
			if(!sp_sampleTexture(sampler, tx, ty, &texel))
				continue;
			const float amount = texel.alpha*sp_mini(255, alpha)/(255.0f*255.0f);
			if(amount <= 0.0f)
				continue;
			RwRGBA *destination = &pixels[(size_t)y*width+x];
			uint8_t *channels[3] = { &destination->red, &destination->green, &destination->blue };
			const float source[3] = { texel.red*tint[0], texel.green*tint[1], texel.blue*tint[2] };
			for(int channel = 0; channel < 3; channel++){
				const float blended = additive ? *channels[channel]+source[channel]*amount :
					*channels[channel]*(1.0f-amount)+source[channel]*amount;
				*channels[channel] = (uint8_t)sp_maxf(0.0f, sp_minf(255.0f, blended));
			}
		}
}

void SoftwarePolygons_clearOffscreenFrame(const RwRGBA *topColor, const RwRGBA *bottomColor, unsigned int cachedTextures)
{
	RwRGBA *pixels = SoftwarePolygons_pixels;
	const int width = SoftwarePolygons_width, height = SoftwarePolygons_height;
	SoftwarePolygonsFramebuffer *framebuffer = &SoftwarePolygons_framebuffer;
	// Clear the auxiliary target to a vertical sky gradient before submitting geometry
	for(int y = 0; y < height; y++){
		const float t = height > 1 ? (float)y/(height-1) : 0.0f;
		const RwRGBA sky = {
			(uint8_t)(topColor->red+(bottomColor->red-topColor->red)*t),
			(uint8_t)(topColor->green+(bottomColor->green-topColor->green)*t),
			(uint8_t)(topColor->blue+(bottomColor->blue-topColor->blue)*t),
			(uint8_t)(topColor->alpha+(bottomColor->alpha-topColor->alpha)*t)
		};
		RwRGBA *row = pixels+(size_t)y*width;
		for(int x = 0; x < width; x++)
			row[x] = sky;
	}
	// Reset depth, stencil and tile bounds
	const size_t count = (size_t)width*height;
	for(size_t i = 0; i < count; i++)
		SoftwarePolygons_depths[i] = 0.0f;
	memset(SoftwarePolygons_stencils, 0, count);
	const size_t tileCount = (size_t)SoftwarePolygons_tilesAcross*((height+7)/8);
	for(size_t i = 0; i < tileCount; i++)
		SoftwarePolygons_tileDepthBounds[i] = 0.0f;
	// Start the auxiliary pass with zeroed counters
	memset(framebuffer, 0, sizeof *framebuffer);
	framebuffer->width = width;
	framebuffer->height = height;
	framebuffer->pixels = pixels;
	framebuffer->depths = SoftwarePolygons_depths;
	framebuffer->cachedTextures = cachedTextures;
}

void SoftwarePolygons_importImage(const uint8_t *imagePixels, int imageWidth, int imageHeight, int imageStride, bool topDown)
{
	RwRGBA *pixels = SoftwarePolygons_pixels;
	const int width = SoftwarePolygons_width, height = SoftwarePolygons_height;
	// Scale the decoded raster into the CPU target while preserving its row origin
	for(int y = 0; y < height; y++){
		int sourceY = y*imageHeight/height;
		if(!topDown)
			sourceY = imageHeight-1-sourceY;
		for(int x = 0; x < width; x++){
			const int sourceX = x*imageWidth/width;
			const uint8_t *source = imagePixels+(size_t)sourceY*imageStride+(size_t)sourceX*4;
			memcpy(&pixels[(size_t)y*width+x], source, sizeof(RwRGBA));
		}
	}
}

void SoftwarePolygons_multiplyByMask(const SpTextureSampler *sampler)
{
	RwRGBA *pixels = SoftwarePolygons_pixels;
	const int width = SoftwarePolygons_width, height = SoftwarePolygons_height;
	// Multiply every framebuffer pixel by the mask texel covering it
	for(int y = 0; y < height; y++)
		for(int x = 0; x < width; x++){
			RwRGBA mask;
			if(!sp_sampleTexture(sampler, (x+0.5f)/width, (y+0.5f)/height, &mask))
				continue;
			RwRGBA *destination = &pixels[(size_t)y*width+x];
			destination->red = (uint8_t)((unsigned)destination->red*mask.red/255);
			destination->green = (uint8_t)((unsigned)destination->green*mask.green/255);
			destination->blue = (uint8_t)((unsigned)destination->blue*mask.blue/255);
			destination->alpha = (uint8_t)((unsigned)destination->alpha*mask.alpha/255);
		}
}

void SoftwarePolygons_scaleToRaster(uint8_t *destination, int rasterWidth, int rasterHeight, int rasterStride)
{
	const RwRGBA *pixels = SoftwarePolygons_pixels;
	const int width = SoftwarePolygons_width, height = SoftwarePolygons_height;
	// Scale the CPU image into the locked raster, flipping rows to its origin
	for(int y = 0; y < rasterHeight; y++){
		const int sourceY = (rasterHeight-1-y)*height/rasterHeight;
		for(int x = 0; x < rasterWidth; x++){
			const int sourceX = x*width/rasterWidth;
			memcpy(destination+(size_t)y*rasterStride+(size_t)x*sizeof(RwRGBA),
				&pixels[(size_t)sourceY*width+sourceX], sizeof(RwRGBA));
		}
	}
}

#define SP_CIT_MALLOC(size) cita_win_malloc((size), __FILE__, __func__, __LINE__)
#define SP_CIT_FREE(ptr) cita_win_free((ptr), __FILE__, __func__, __LINE__)

//+ rouz edit (Claude)
// The deferred transparent triangles of the active target, the scene's list saved during an auxiliary pass, and the flush order
typedef struct SpTriangleList { SpDeferredTriangle *items; size_t count, capacity; } SpTriangleList;
typedef struct SpTriangleOrder { float depth; uint32_t index; } SpTriangleOrder;
static SpTriangleList sp_transparentTriangles, sp_savedTransparentTriangles;
static SpTriangleOrder *sp_triangleOrder;
static size_t sp_triangleOrderCapacity;

void SoftwarePolygons_deferTriangle(const SpDeferredTriangle *triangle)
{
	SpTriangleList *list = &sp_transparentTriangles;
	// Grow the list geometrically, dropping the triangle if CIT Alloc runs out
	if(list->count == list->capacity){
		const size_t capacity = list->capacity ? list->capacity*2 : 1024;
		SpDeferredTriangle *items = (SpDeferredTriangle*)SP_CIT_MALLOC(capacity*sizeof(SpDeferredTriangle));
		if(!items)
			return;
		if(list->count)
			memcpy(items, list->items, list->count*sizeof(SpDeferredTriangle));
		SP_CIT_FREE(list->items);
		list->items = items;
		list->capacity = capacity;
	}
	list->items[list->count++] = *triangle;
}

// Orders farthest first, keeping submission order between equal depths
static int sp_compareTriangleOrder(const void *a, const void *b)
{
	const SpTriangleOrder *x = (const SpTriangleOrder*)a, *y = (const SpTriangleOrder*)b;
	if(x->depth != y->depth)
		return x->depth > y->depth ? -1 : 1;
	return x->index < y->index ? -1 : x->index > y->index;
}

void SoftwarePolygons_FlushTransparentTriangles(void)
{
	SpTriangleList *list = &sp_transparentTriangles;
	// Grow the sort keys to the list size
	if(list->count > sp_triangleOrderCapacity){
		SpTriangleOrder *order = (SpTriangleOrder*)SP_CIT_MALLOC(list->capacity*sizeof(SpTriangleOrder));
		if(order){
			SP_CIT_FREE(sp_triangleOrder);
			sp_triangleOrder = order;
			sp_triangleOrderCapacity = list->capacity;
		}
	}
	// Composite deferred transparent geometry from farthest to nearest
	if(list->count <= sp_triangleOrderCapacity){
		for(size_t i = 0; i < list->count; i++){
			sp_triangleOrder[i].depth = list->items[i].sortDepth;
			sp_triangleOrder[i].index = (uint32_t)i;
		}
		if(list->count > 1)
			qsort(sp_triangleOrder, list->count, sizeof(SpTriangleOrder), sp_compareTriangleOrder);
		for(size_t i = 0; i < list->count; i++)
			SoftwarePolygons_drawDeferredTriangle(&list->items[sp_triangleOrder[i].index]);
	}
	list->count = 0;
	SoftwarePolygons_deferTransparentTriangles = false;
}

void SoftwarePolygons_clearTransparentTriangles(void)
{
	// Discard the pending transparent triangles while keeping their storage
	sp_transparentTriangles.count = 0;
}

void SoftwarePolygons_releaseTransparentTriangles(void)
{
	// Free both triangle lists and the sort keys
	SP_CIT_FREE(sp_transparentTriangles.items);
	SP_CIT_FREE(sp_savedTransparentTriangles.items);
	SP_CIT_FREE(sp_triangleOrder);
	memset(&sp_transparentTriangles, 0, sizeof sp_transparentTriangles);
	memset(&sp_savedTransparentTriangles, 0, sizeof sp_savedTransparentTriangles);
	sp_triangleOrder = NULL;
	sp_triangleOrderCapacity = 0;
}

//+ rouz edit (Claude)
// Effect tags per atomic in an open addressing table keyed by the atomic address, linear probing
typedef struct SpAtomicFlagSlot { const void *atomic; unsigned flags; } SpAtomicFlagSlot;
static SpAtomicFlagSlot *sp_atomicFlagSlots;
static size_t sp_atomicFlagCapacity, sp_atomicFlagCount;	// The capacity is zero or a power of two

static size_t sp_hashAtomic(const void *atomic, size_t mask)
{
	uint64_t h = (uint64_t)(uintptr_t)atomic;
	h ^= h >> 33;
	h *= 0xFF51AFD7ED558CCDull;
	h ^= h >> 33;
	return (size_t)h & mask;
}

// Finds the slot holding the atomic or the empty slot where it would go
static size_t sp_findAtomicSlot(const void *atomic)
{
	const size_t mask = sp_atomicFlagCapacity - 1;
	size_t i = sp_hashAtomic(atomic, mask);
	while(sp_atomicFlagSlots[i].atomic && sp_atomicFlagSlots[i].atomic != atomic)
		i = (i + 1) & mask;
	return i;
}

// Doubles the table and reinserts every entry, returns 0 when allocation fails
static int sp_growAtomicFlags(void)
{
	const size_t capacity = sp_atomicFlagCapacity ? sp_atomicFlagCapacity*2 : 256;
	SpAtomicFlagSlot *slots = (SpAtomicFlagSlot*)SP_CIT_MALLOC(capacity*sizeof(SpAtomicFlagSlot));
	if(slots == NULL)
		return 0;
	memset(slots, 0, capacity*sizeof(SpAtomicFlagSlot));

	SpAtomicFlagSlot *old = sp_atomicFlagSlots;
	const size_t oldCapacity = sp_atomicFlagCapacity;
	sp_atomicFlagSlots = slots;
	sp_atomicFlagCapacity = capacity;
	for(size_t i = 0; i < oldCapacity; i++)
		if(old[i].atomic)
			sp_atomicFlagSlots[sp_findAtomicSlot(old[i].atomic)] = old[i];
	SP_CIT_FREE(old);
	return 1;
}

void SoftwarePolygons_setAtomicFlags(const void *atomic, unsigned flags)
{
	if(atomic == NULL)
		return;

	// Update an existing entry in place
	size_t i = sp_atomicFlagCapacity ? sp_findAtomicSlot(atomic) : 0;
	if(sp_atomicFlagCapacity && sp_atomicFlagSlots[i].atomic){
		if(flags){
			sp_atomicFlagSlots[i].flags = flags;
			return;
		}

		// Erase with backward shift so every remaining probe chain stays unbroken
		const size_t mask = sp_atomicFlagCapacity - 1;
		for(size_t j = (i + 1) & mask; sp_atomicFlagSlots[j].atomic; j = (j + 1) & mask){
			const size_t home = sp_hashAtomic(sp_atomicFlagSlots[j].atomic, mask);
			if(((j - home) & mask) >= ((j - i) & mask)){
				sp_atomicFlagSlots[i] = sp_atomicFlagSlots[j];
				i = j;
			}
		}
		sp_atomicFlagSlots[i].atomic = NULL;
		sp_atomicFlagSlots[i].flags = 0;
		sp_atomicFlagCount--;
		return;
	}
	if(flags == 0)
		return;

	// Insert a new entry, keeping the load factor at or below one half
	if((sp_atomicFlagCount + 1)*2 > sp_atomicFlagCapacity){
		if(!sp_growAtomicFlags())
			return;
		i = sp_findAtomicSlot(atomic);
	}
	sp_atomicFlagSlots[i].atomic = atomic;
	sp_atomicFlagSlots[i].flags = flags;
	sp_atomicFlagCount++;
}

unsigned SoftwarePolygons_getAtomicFlags(const void *atomic)
{
	// Empty slots carry no flags so a miss returns zero
	if(atomic == NULL || sp_atomicFlagCapacity == 0)
		return 0;
	return sp_atomicFlagSlots[sp_findAtomicSlot(atomic)].flags;
}

void SoftwarePolygons_clearAtomicFlags(void)
{
	// Free the whole table
	SP_CIT_FREE(sp_atomicFlagSlots);
	sp_atomicFlagSlots = NULL;
	sp_atomicFlagCapacity = sp_atomicFlagCount = 0;
}

// The CPU object pipeline installed by SoftwarePolygons::Install, NULL when it isn't installed
void *SoftwarePolygons_pipeline;

// Tags one atomic and routes it through the CPU pipeline
static void sp_attachAtomic(void *atomic, unsigned flags)
{
	if(atomic == NULL)
		return;
	SoftwarePolygons_setAtomicFlags(atomic, flags);
	if(SoftwarePolygons_pipeline)
		RwHelper_HostSetPipeline(atomic, SoftwarePolygons_pipeline);
}

static RpAtomic *sp_attachClumpAtomic(RpAtomic *atomic, void *flags)
{
	sp_attachAtomic(atomic, *(const unsigned *)flags);
	return atomic;
}

// Tags every atomic of a clump with the same flags
static void sp_attachClump(void *clump, unsigned flags)
{
	if(clump)
		RpClumpForAllAtomics((RpClump *)clump, sp_attachClumpAtomic, &flags);
}

void SoftwarePolygons_Attach(void *atomic, bool gloss) { sp_attachAtomic(atomic, gloss ? SP_ATOMIC_GLOSS : 0); }
void SoftwarePolygons_AttachVehicleAtomic(void *atomic) { sp_attachAtomic(atomic, SP_ATOMIC_VEHICLE); }
void SoftwarePolygons_AttachRimlightClump(void *clump) { sp_attachClump(clump, SP_ATOMIC_RIMLIGHT); }
void SoftwarePolygons_AttachVehicleClump(void *clump) { sp_attachClump(clump, SP_ATOMIC_VEHICLE); }
//- rouz edit (Claude)

// Exchanges the active triangle list with the saved one
static void sp_swapTransparentTriangles(void)
{
	const SpTriangleList list = sp_transparentTriangles;
	sp_transparentTriangles = sp_savedTransparentTriangles;
	sp_savedTransparentTriangles = list;
}
//- rouz edit (Claude)

bool SoftwarePolygons_resizeFrame(int displayWidth, int displayHeight, int maxWidth)
{
	// Limit the CPU framebuffer width while preserving the window's aspect ratio
	const int newWidth = sp_mini(displayWidth, sp_maxi(1, maxWidth));
	const int newHeight = sp_maxi(1, displayHeight*newWidth/displayWidth);
	if(newWidth == SoftwarePolygons_width && newHeight == SoftwarePolygons_height)
		return true;
	// Allocate the colour, depth, stencil and 8 by 8 tile depth bound buffers in CIT Alloc
	const size_t count = (size_t)newWidth*newHeight;
	RwRGBA *newPixels = (RwRGBA*)SP_CIT_MALLOC(count*sizeof(RwRGBA));
	float *newDepths = (float*)SP_CIT_MALLOC(count*sizeof(float));
	uint8_t *newStencils = (uint8_t*)SP_CIT_MALLOC(count*sizeof(uint8_t));
	const int newTilesAcross = (newWidth+7)/8;
	const size_t tileCount = (size_t)newTilesAcross*((newHeight+7)/8);
	float *newTileDepthBounds = (float*)SP_CIT_MALLOC(tileCount*sizeof(float));
	RwRaster *newTexture = NULL;
	if(newPixels && newDepths && newStencils && newTileDepthBounds)
		newTexture = RwRasterCreate(newWidth, newHeight, 32, rwRASTERTYPETEXTURE | rwRASTERFORMAT8888);
	// Keep the previous framebuffer when any new storage is missing
	if(!newTexture){
		SP_CIT_FREE(newPixels);
		SP_CIT_FREE(newDepths);
		SP_CIT_FREE(newStencils);
		SP_CIT_FREE(newTileDepthBounds);
		return false;
	}
	// Replace the previous framebuffer only after all new storage is ready
	if(SoftwarePolygons_texture)
		RwRasterDestroy(SoftwarePolygons_texture);
	SP_CIT_FREE(SoftwarePolygons_pixels);
	SP_CIT_FREE(SoftwarePolygons_depths);
	SP_CIT_FREE(SoftwarePolygons_stencils);
	SP_CIT_FREE(SoftwarePolygons_tileDepthBounds);
	SoftwarePolygons_texture = newTexture;
	SoftwarePolygons_pixels = newPixels;
	SoftwarePolygons_depths = newDepths;
	SoftwarePolygons_stencils = newStencils;
	SoftwarePolygons_tileDepthBounds = newTileDepthBounds;
	SoftwarePolygons_tilesAcross = newTilesAcross;
	SoftwarePolygons_width = newWidth;
	SoftwarePolygons_height = newHeight;
	return true;
}

void SoftwarePolygons_releaseFrame(void)
{
	if(SoftwarePolygons_texture){
		RwRasterDestroy(SoftwarePolygons_texture);
		SoftwarePolygons_texture = NULL;
	}
	SP_CIT_FREE(SoftwarePolygons_pixels);
	SP_CIT_FREE(SoftwarePolygons_depths);
	SP_CIT_FREE(SoftwarePolygons_stencils);
	SP_CIT_FREE(SoftwarePolygons_tileDepthBounds);
	// Release the temporal framebuffer history
	if(SoftwarePolygons_previousFramePixels)
		SP_CIT_FREE(SoftwarePolygons_previousFramePixels);
	SoftwarePolygons_previousFramePixels = NULL;
	SoftwarePolygons_previousFrameWidth = SoftwarePolygons_previousFrameHeight = 0;
	SoftwarePolygons_previousFrameValid = false;
	SoftwarePolygons_pixels = NULL;
	SoftwarePolygons_depths = NULL;
	SoftwarePolygons_stencils = NULL;
	SoftwarePolygons_tileDepthBounds = NULL;
	SoftwarePolygons_tilesAcross = 0;
	SoftwarePolygons_width = SoftwarePolygons_height = 0;
	memset(&SoftwarePolygons_framebuffer, 0, sizeof SoftwarePolygons_framebuffer);
	// Release the temporary source image used by screen-space refraction effects
	if(SoftwarePolygons_screenTexturePixels)
		SP_CIT_FREE(SoftwarePolygons_screenTexturePixels);
	SoftwarePolygons_screenTexturePixels = NULL;
	SoftwarePolygons_screenTextureWidth = SoftwarePolygons_screenTextureHeight = 0;
	SoftwarePolygons_screenTextureValid = false;
}

void SoftwarePolygons_Present(void)
{
	// Consume this CPU frame before attempting the final texture upload
	if(!SoftwarePolygons_framePending)
		return;
	SoftwarePolygons_framePending = false;
	SoftwarePolygons_capturingWorldEffects = false;
	SoftwarePolygons_immediateVertices = NULL;
	SoftwarePolygons_immediateVertexCount = 0;
	// Upload the CPU framebuffer as a texture and draw it over the scene
	if(!SoftwarePolygons_texture || !SoftwarePolygons_pixels)
		return;
	SoftwarePolygons_presentRaster(SoftwarePolygons_texture);
}

void SoftwarePolygons_BeginWorldEffects(void)
{
	// Enable immediate capture only while a software frame is being assembled
	SoftwarePolygons_capturingWorldEffects = SoftwarePolygons_framePending;
	SoftwarePolygons_immediateVertices = NULL;
	SoftwarePolygons_immediateVertexCount = 0;
}

void SoftwarePolygons_EndWorldEffects(void)
{
	// Stop capturing before the CPU framebuffer is uploaded as a GPU texture
	SoftwarePolygons_capturingWorldEffects = false;
	SoftwarePolygons_immediateVertices = NULL;
	SoftwarePolygons_immediateVertexCount = 0;
}

bool SoftwarePolygons_CapturingWorldEffects(void)
{
	// Accept draws from the main camera or the active CPU offscreen target
	return SoftwarePolygons_framePending && SoftwarePolygons_capturingWorldEffects &&
		(SoftwarePolygons_offscreenTarget.active || RwHelper_HostIsCurrentCamera(SoftwarePolygons_mainFrameCamera));
}

bool SoftwarePolygons_FramePending(void)
{
	// Report whether the current CPU frame still needs its final upload
	return SoftwarePolygons_framePending;
}

bool SoftwarePolygons_beginOffscreenTarget(int targetWidth, int targetHeight, const RwRGBA *topColor, const RwRGBA *bottomColor, unsigned int cachedTextures)
{
	SpOffscreenTarget *target = &SoftwarePolygons_offscreenTarget;
	// Reallocate the auxiliary buffers when the camera raster size changes
	if(targetWidth != target->width || targetHeight != target->height){
		const size_t pixelCount = (size_t)targetWidth*targetHeight;
		const int targetTilesAcross = (targetWidth+7)/8;
		const size_t tileCount = (size_t)targetTilesAcross*((targetHeight+7)/8);
		RwRGBA *newPixels = (RwRGBA*)SP_CIT_MALLOC(pixelCount*sizeof(RwRGBA));
		float *newDepths = (float*)SP_CIT_MALLOC(pixelCount*sizeof(float));
		uint8_t *newStencils = (uint8_t*)SP_CIT_MALLOC(pixelCount*sizeof(uint8_t));
		float *newTileDepthBounds = (float*)SP_CIT_MALLOC(tileCount*sizeof(float));
		if(!newPixels || !newDepths || !newStencils || !newTileDepthBounds){
			SP_CIT_FREE(newPixels);
			SP_CIT_FREE(newDepths);
			SP_CIT_FREE(newStencils);
			SP_CIT_FREE(newTileDepthBounds);
			return false;
		}
		SP_CIT_FREE(target->pixels);
		SP_CIT_FREE(target->depths);
		SP_CIT_FREE(target->stencils);
		SP_CIT_FREE(target->tileDepthBounds);
		target->pixels = newPixels;
		target->depths = newDepths;
		target->stencils = newStencils;
		target->tileDepthBounds = newTileDepthBounds;
		target->width = targetWidth;
		target->height = targetHeight;
		target->tilesAcross = targetTilesAcross;
	}
	// Preserve the active scene target and its counters until the auxiliary pass completes
	target->savedPixels = SoftwarePolygons_pixels;
	target->savedDepths = SoftwarePolygons_depths;
	target->savedStencils = SoftwarePolygons_stencils;
	target->savedTileDepthBounds = SoftwarePolygons_tileDepthBounds;
	target->savedWidth = SoftwarePolygons_width;
	target->savedHeight = SoftwarePolygons_height;
	target->savedTilesAcross = SoftwarePolygons_tilesAcross;
	target->savedFramebuffer = SoftwarePolygons_framebuffer;
	target->savedFramePending = SoftwarePolygons_framePending;
	target->savedCapturingWorldEffects = SoftwarePolygons_capturingWorldEffects;
	target->savedDeferTransparentTriangles = SoftwarePolygons_deferTransparentTriangles;
	target->savedScreenTextureValid = SoftwarePolygons_screenTextureValid;
	target->savedAtomicAlphaMultiplier = SoftwarePolygons_atomicAlphaMultiplier;
	target->savedImmediateVertices = SoftwarePolygons_immediateVertices;
	target->savedImmediateVertexCount = SoftwarePolygons_immediateVertexCount;
	target->savedImmediateMatrix = SoftwarePolygons_immediateMatrix;
	target->savedImmediateHasMatrix = SoftwarePolygons_immediateHasMatrix;
	// Install the auxiliary buffers and clear them to a vertical sky gradient
	SoftwarePolygons_pixels = target->pixels;
	SoftwarePolygons_depths = target->depths;
	SoftwarePolygons_stencils = target->stencils;
	SoftwarePolygons_tileDepthBounds = target->tileDepthBounds;
	SoftwarePolygons_width = target->width;
	SoftwarePolygons_height = target->height;
	SoftwarePolygons_tilesAcross = target->tilesAcross;
	SoftwarePolygons_clearOffscreenFrame(topColor, bottomColor, cachedTextures);
	// Start a fresh capture into the auxiliary target
	SoftwarePolygons_framePending = true;
	SoftwarePolygons_capturingWorldEffects = true;
	SoftwarePolygons_deferTransparentTriangles = false;
	SoftwarePolygons_screenTextureValid = false;
	SoftwarePolygons_atomicAlphaMultiplier = 1.0f;
	SoftwarePolygons_immediateVertices = NULL;
	SoftwarePolygons_immediateVertexCount = 0;
	SoftwarePolygons_immediateHasMatrix = false;
	//+ rouz edit (Claude)
	// Preserve the transparent geometry collected so far until the auxiliary pass completes
	sp_swapTransparentTriangles();
	//- rouz edit (Claude)
	// Mark the auxiliary target active while its CPU pixels are installed
	SoftwarePolygons_offscreenFrameActive = true;
	target->active = true;
	return true;
}

bool SoftwarePolygons_endOffscreenTarget(RwRaster *raster)
{
	SpOffscreenTarget *target = &SoftwarePolygons_offscreenTarget;
	bool uploaded = false;
	//+ rouz edit (Claude)
	// Restore the transparent geometry collected before the offscreen pass
	SoftwarePolygons_clearTransparentTriangles();
	sp_swapTransparentTriangles();
	//- rouz edit (Claude)
	// Upload the auxiliary CPU image before restoring the main scene framebuffer
	if(raster && RwRasterGetWidth(raster) > 0 && RwRasterGetHeight(raster) > 0){
		uint8_t *destination = RwRasterLock(raster, 0, rwRASTERLOCKWRITE | rwRASTERLOCKNOFETCH);
		if(destination){
			SoftwarePolygons_scaleToRaster(destination, RwRasterGetWidth(raster), RwRasterGetHeight(raster), RwRasterGetStride(raster));
			RwRasterUnlock(raster);
			uploaded = true;
		}
	}
	// Restore the scene buffers and counters saved when the offscreen pass began
	SoftwarePolygons_pixels = target->savedPixels;
	SoftwarePolygons_depths = target->savedDepths;
	SoftwarePolygons_stencils = target->savedStencils;
	SoftwarePolygons_tileDepthBounds = target->savedTileDepthBounds;
	SoftwarePolygons_width = target->savedWidth;
	SoftwarePolygons_height = target->savedHeight;
	SoftwarePolygons_tilesAcross = target->savedTilesAcross;
	SoftwarePolygons_framebuffer = target->savedFramebuffer;
	SoftwarePolygons_framePending = target->savedFramePending;
	SoftwarePolygons_capturingWorldEffects = target->savedCapturingWorldEffects;
	SoftwarePolygons_deferTransparentTriangles = target->savedDeferTransparentTriangles;
	SoftwarePolygons_screenTextureValid = target->savedScreenTextureValid;
	SoftwarePolygons_atomicAlphaMultiplier = target->savedAtomicAlphaMultiplier;
	SoftwarePolygons_immediateVertices = target->savedImmediateVertices;
	SoftwarePolygons_immediateVertexCount = target->savedImmediateVertexCount;
	SoftwarePolygons_immediateMatrix = target->savedImmediateMatrix;
	SoftwarePolygons_immediateHasMatrix = target->savedImmediateHasMatrix;
	target->active = false;
	// Return cache refreshes to the main software frame cadence
	SoftwarePolygons_offscreenFrameActive = false;
	return uploaded;
}

void SoftwarePolygons_releaseOffscreenTarget(void)
{
	SpOffscreenTarget *target = &SoftwarePolygons_offscreenTarget;
	// Clear auxiliary camera state before freeing its target buffers
	SoftwarePolygons_offscreenFrameActive = false;
	SP_CIT_FREE(target->pixels);
	SP_CIT_FREE(target->depths);
	SP_CIT_FREE(target->stencils);
	SP_CIT_FREE(target->tileDepthBounds);
	memset(target, 0, sizeof *target);
}

bool SoftwarePolygons_BeginScreenTextureSampling(void)
{
	const int width = SoftwarePolygons_width, height = SoftwarePolygons_height;
	// Snapshot the finished scene so refractive screen effects read stable pixels
	if(!SoftwarePolygons_framePending || !SoftwarePolygons_CapturingWorldEffects() || !SoftwarePolygons_pixels || width <= 0 || height <= 0)
		return false;
	SoftwarePolygons_screenTextureValid = false;
	if(SoftwarePolygons_screenTextureWidth != width || SoftwarePolygons_screenTextureHeight != height){
		const size_t count = (size_t)width*height;
		RwRGBA *newPixels = (RwRGBA*)SP_CIT_MALLOC(count*sizeof(RwRGBA));
		if(!newPixels)
			return false;
		if(SoftwarePolygons_screenTexturePixels)
			SP_CIT_FREE(SoftwarePolygons_screenTexturePixels);
		SoftwarePolygons_screenTexturePixels = newPixels;
		SoftwarePolygons_screenTextureWidth = width;
		SoftwarePolygons_screenTextureHeight = height;
	}
	// Preserve this frame before the first droplet modifies the CPU framebuffer
	memcpy(SoftwarePolygons_screenTexturePixels, SoftwarePolygons_pixels, (size_t)width*height*sizeof(RwRGBA));
	SoftwarePolygons_screenTextureValid = true;
	return true;
}

static uint32_t sp_getState(RwRenderState state)
{
	RwUInt32 value = 0;
	RwRenderStateGet(state, &value);
	return value;
}

static void sp_setState(RwRenderState state, uint32_t value)
{
	RwRenderStateSet(state, (void *)(uintptr_t)value);
}

void SoftwarePolygons_presentRaster(RwRaster *texture)
{
	const RwRGBA *pixels = SoftwarePolygons_pixels;
	const int width = SoftwarePolygons_width, height = SoftwarePolygons_height;
	uint8_t *destination = RwRasterLock(texture, 0, rwRASTERLOCKWRITE | rwRASTERLOCKNOFETCH);
	if(!destination)
		return;
	// Convert CPU rows to the texture's row origin during the final upload
	const int stride = RwRasterGetStride(texture);
	for(int y = 0; y < height; y++)
		memcpy(destination + (size_t)y*stride, &pixels[(size_t)(height-1-y)*width], (size_t)width*sizeof(RwRGBA));
	RwRasterUnlock(texture);
	SoftwarePolygons_framebuffer.textureUploaded = true;
	SoftwarePolygons_framebuffer.totalUploadedFrames++;

	// Preserve render states for the caller after the final upload
	const uint32_t alphaFuncState = rwALPHATESTFUNC; // rouz edit (Claude)
	const uint32_t oldZTest = sp_getState(rwRENDERSTATEZTESTENABLE);
	const uint32_t oldZWrite = sp_getState(rwRENDERSTATEZWRITEENABLE);
	const uint32_t oldVertexAlpha = sp_getState(rwRENDERSTATEVERTEXALPHAENABLE);
	const uint32_t oldSrcBlend = sp_getState(rwRENDERSTATESRCBLEND);
	const uint32_t oldDestBlend = sp_getState(rwRENDERSTATEDESTBLEND);
	const uint32_t oldCull = sp_getState(rwRENDERSTATECULLMODE);
	const uint32_t oldFilter = sp_getState(rwRENDERSTATETEXTUREFILTER);
	const uint32_t oldAlphaFunc = RwHelper_HostLibGetState(alphaFuncState);
	const uint32_t oldFog = sp_getState(rwRENDERSTATEFOGENABLE);
	void *oldTexture = NULL;
	RwRenderStateGet(rwRENDERSTATETEXTURERASTER, &oldTexture);
	sp_setState(rwRENDERSTATEZTESTENABLE, 0);
	sp_setState(rwRENDERSTATEZWRITEENABLE, 0);
	sp_setState(rwRENDERSTATEVERTEXALPHAENABLE, 1);
	sp_setState(rwRENDERSTATESRCBLEND, rwBLENDSRCALPHA);
	sp_setState(rwRENDERSTATEDESTBLEND, rwBLENDINVSRCALPHA);
	sp_setState(rwRENDERSTATECULLMODE, rwCULLMODECULLNONE);
	sp_setState(rwRENDERSTATETEXTUREFILTER, rwFILTERNEAREST);
	RwHelper_HostLibSetState(alphaFuncState, rwALPHAALWAYS); // rouz edit (Claude)
	sp_setState(rwRENDERSTATEFOGENABLE, 0);
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, texture);

	// Present a full screen textured quad through the existing Im2D path
	RwCamera *camera = RwCameraGetCurrentCamera();
	const float screenWidth = (float)RwRasterGetWidth(RwCameraGetRaster(camera));
	const float screenHeight = (float)RwRasterGetHeight(RwCameraGetRaster(camera));
	const float nearPlane = RwCameraGetNearClipPlane(camera);
	const float xs[4] = { 0.0f, 0.0f, screenWidth, screenWidth };
	const float ys[4] = { 0.0f, screenHeight, screenHeight, 0.0f };
	const float us[4] = { 0.0f, 0.0f, 1.0f, 1.0f };
	const float vs[4] = { 0.0f, 1.0f, 1.0f, 0.0f };
	RwIm2DVertex vertices[4];
	for(int i = 0; i < 4; i++){
		RwIm2DVertexSetScreenX(&vertices[i], xs[i]);
		RwIm2DVertexSetScreenY(&vertices[i], ys[i]);
		RwIm2DVertexSetScreenZ(&vertices[i], RwIm2DGetNearScreenZ());
		RwIm2DVertexSetCameraZ(&vertices[i], nearPlane);
		RwIm2DVertexSetRecipCameraZ(&vertices[i], 1.0f/nearPlane);
		RwIm2DVertexSetIntRGBA(&vertices[i], 255, 255, 255, 255);
		RwIm2DVertexSetU(&vertices[i], us[i], 1.0f);
		RwIm2DVertexSetV(&vertices[i], vs[i], 1.0f);
	}
	RwIm2DRenderPrimitive(rwPRIMTYPETRIFAN, vertices, 4);
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, oldTexture);
	sp_setState(rwRENDERSTATEFOGENABLE, oldFog);
	RwHelper_HostLibSetState(alphaFuncState, oldAlphaFunc);
	sp_setState(rwRENDERSTATETEXTUREFILTER, oldFilter);
	sp_setState(rwRENDERSTATECULLMODE, oldCull);
	sp_setState(rwRENDERSTATEDESTBLEND, oldDestBlend);
	sp_setState(rwRENDERSTATESRCBLEND, oldSrcBlend);
	sp_setState(rwRENDERSTATEVERTEXALPHAENABLE, oldVertexAlpha);
	sp_setState(rwRENDERSTATEZWRITEENABLE, oldZWrite);
	sp_setState(rwRENDERSTATEZTESTENABLE, oldZTest);
}

SpStencilState SoftwarePolygons_getStencilState(void)
{
	// Capture the current RenderWare stencil test and write operations
	SpStencilState state;
	memset(&state, 0, sizeof(state));
	state.enabled = RwHelper_HostLibGetState(SP_RS_STENCILENABLE) != 0;
	if(!state.enabled)
		return state;
	state.function = RwHelper_HostLibGetState(SP_RS_STENCILFUNCTION);
	state.reference = RwHelper_HostLibGetState(SP_RS_STENCILFUNCTIONREF) & 0xFF;
	state.compareMask = RwHelper_HostLibGetState(SP_RS_STENCILFUNCTIONMASK) & 0xFF;
	state.writeMask = RwHelper_HostLibGetState(SP_RS_STENCILFUNCTIONWRITEMASK) & 0xFF;
	state.fail = RwHelper_HostLibGetState(SP_RS_STENCILFAIL);
	state.depthFail = RwHelper_HostLibGetState(SP_RS_STENCILZFAIL);
	state.pass = RwHelper_HostLibGetState(SP_RS_STENCILPASS);
	return state;
}

SpFogState SoftwarePolygons_getFogState(const RwCamera *camera)
{
	// Capture the camera fog range and RenderWare's packed fog color
	SpFogState fog;
	memset(&fog, 0, sizeof(fog));
	if(!camera)
		return fog;
	fog.enabled = RwHelper_HostLibGetState(SP_RS_FOGENABLE) != 0 && SoftwarePolygons_Get(SOFTPOLY_renderFogStage) != 0;
	fog.start = RwCameraGetFogDistance(camera);
	fog.end = RwCameraGetFarClipPlane(camera);
	fog.range = fog.start != fog.end ? 1.0f/(fog.start-fog.end) : 0.0f;
	const uint32_t packed = RwHelper_HostLibGetState(SP_RS_FOGCOLOR);
	fog.color.red = (uint8_t)packed;
	fog.color.green = (uint8_t)(packed >> 8);
	fog.color.blue = (uint8_t)(packed >> 16);
	fog.color.alpha = (uint8_t)(packed >> 24);
	return fog;
}

SpAlphaTestState SoftwarePolygons_getAlphaTestState(void)
{
	// Capture GL and GS alpha-test settings used by the active draw
	const uint32_t glFlags = RwHelper_HostGl3AlphaFlags();
	SpAlphaTestState state;
	memset(&state, 0, sizeof(state));
	state.enabled = (glFlags & 1u) != 0;
	state.gsEmulation = RwHelper_HostLibGetState(SP_RS_GSALPHATEST) != 0 && (glFlags & 2u) != 0;
	state.function = RwHelper_HostLibGetState(SP_RS_ALPHATESTFUNC);
	state.reference = RwHelper_HostLibGetState(SP_RS_ALPHATESTREF);
	state.gsReference = RwHelper_HostLibGetState(SP_RS_GSALPHATESTREF);
	return state;
}

void SoftwarePolygons_BeginImmediate(const void *vertices, int count, const void *matrix, bool hasUV)
{
	// Retain the batch vertices and optional local transform until its indexed draw
	SoftwarePolygons_immediateVertices = (const RwIm3DVertex*)vertices;
	SoftwarePolygons_immediateVertexCount = count;
	SoftwarePolygons_immediateHasMatrix = matrix != NULL;
	// Capture whether this batch supplies texture coordinates
	SoftwarePolygons_immediateHasUV = hasUV;
	if(matrix)
		SoftwarePolygons_immediateMatrix = *(const RwMatrix*)matrix;
}

void SoftwarePolygons_RenderImmediateIndexed(int primitiveType, const unsigned short *indices, int count)
{
	// Accept triangle lists with CPU vertices during an active camera update
	RwCamera *camera = RwCameraGetCurrentCamera();
	if(!SoftwarePolygons_CapturingWorldEffects() || !camera || !SoftwarePolygons_immediateVertices || SoftwarePolygons_immediateVertexCount <= 0 ||
	   !indices || count <= 0 || !SoftwarePolygons_pixels ||
	   (primitiveType != SP_PRIMTYPE_TRILIST && primitiveType != SP_PRIMTYPE_LINELIST &&
	    primitiveType != SP_PRIMTYPE_POLYLINE && primitiveType != SP_PRIMTYPE_TRISTRIP &&
	    primitiveType != SP_PRIMTYPE_TRIFAN && primitiveType != SP_PRIMTYPE_POINTLIST))
		return;
	// Capture fog settings and per-vertex alpha for this immediate world-effect batch
	const SpFogState fog = SoftwarePolygons_getFogState(camera);
	const bool vertexAlphaEnabled = RwHelper_HostLibGetState(SP_RS_VERTEXALPHA) != 0;
	// Resolve the effect texture and blend state once per indexed batch
	RwRaster *raster = NULL;
	if(SoftwarePolygons_immediateHasUV)
		RwRenderStateGet(rwRENDERSTATETEXTURERASTER, &raster);
	const SpCachedTexture *cached = SoftwarePolygons_getCachedEffectTexture(raster);
	// Skip a textured effect when its raster cannot be decoded on the CPU
	if(raster && !cached)
		return;
	SpTextureSampler sampler;
	memset(&sampler, 0, sizeof(sampler));
	if(cached){
		// Apply the active point, linear, or mipmapped filter and addressing to world effect textures
		SoftwarePolygons_initEffectSampler(&sampler, cached, false);
		sp_applyTextureSamplingMode(&sampler, SoftwarePolygons_Get(SOFTPOLY_worldEffectTextureSamplingMode));
	}
	const uint32_t sourceBlend = RwHelper_HostLibGetState(SP_RS_SRCBLEND);
	const uint32_t destinationBlend = RwHelper_HostLibGetState(SP_RS_DESTBLEND);
	const bool depthTest = RwHelper_HostLibGetState(SP_RS_ZTESTENABLE) != 0;
	const bool depthWrite = RwHelper_HostLibGetState(SP_RS_ZWRITEENABLE) != 0;
	// Capture the cull mode, stencil rules and alpha-test settings once for this batch
	const uint32_t cullMode = RwHelper_HostLibGetState(SP_RS_CULLMODE);
	const SpStencilState stencil = SoftwarePolygons_getStencilState();
	const SpAlphaTestState alphaTest = SoftwarePolygons_getAlphaTestState();
	// Project and rasterize the batch in SoftwarePolygons_vertex.c
	SpImmediate3DJob job;
	memset(&job, 0, sizeof(job));
	job.vertices = SoftwarePolygons_immediateVertices;
	job.vertexCount = SoftwarePolygons_immediateVertexCount;
	job.modelView = *RwCameraGetViewMatrix(camera);
	if(SoftwarePolygons_immediateHasMatrix)
		RwMatrixMultiply(&job.modelView, &SoftwarePolygons_immediateMatrix, RwCameraGetViewMatrix(camera));
	job.primitiveType = primitiveType;
	job.indices = indices;
	job.count = count;
	job.nearPlane = RwCameraGetNearClipPlane(camera);
	job.farPlane = RwCameraGetFarClipPlane(camera);
	job.perspective = RwCameraGetProjection(camera) == rwPERSPECTIVE;
	job.vertexAlphaEnabled = vertexAlphaEnabled;
	job.sampler = cached ? &sampler : NULL;
	job.sourceBlend = sourceBlend;
	job.destinationBlend = destinationBlend;
	job.depthTest = depthTest;
	job.depthWrite = depthWrite;
	job.cullMode = cullMode;
	job.fog = fog;
	job.stencil = stencil;
	job.alphaTest = alphaTest;
	SoftwarePolygons_renderImmediate3D(&job);
}

// Sequential indices 0..n-1 for nonindexed immediate geometry, filled up to the longest batch seen
static unsigned short sp_sequentialIndices[65535];
static int sp_sequentialIndexCount;

void SoftwarePolygons_RenderImmediatePrimitive(int primitiveType)
{
	// Generate sequential indices for nonindexed immediate geometry
	const int count = SoftwarePolygons_immediateVertexCount;
	if(count <= 0 || count > 65535)
		return;
	for(; sp_sequentialIndexCount < count; sp_sequentialIndexCount++)
		sp_sequentialIndices[sp_sequentialIndexCount] = (unsigned short)sp_sequentialIndexCount;
	SoftwarePolygons_RenderImmediateIndexed(primitiveType, sp_sequentialIndices, count);
}

void SoftwarePolygons_EndImmediate(void)
{
	// Release references to an immediate batch after its RenderWare end call
	SoftwarePolygons_immediateVertices = NULL;
	SoftwarePolygons_immediateVertexCount = 0;
	// Forget texture-coordinate state after ending this batch
	SoftwarePolygons_immediateHasUV = false;
}

static void sp_initScreenSampler(SpTextureSampler *sampler)
{
	// Sample the saved scene snapshot top-down with clamp addressing
	memset(sampler, 0, sizeof(*sampler));
	sampler->pixels = (const uint8_t*)SoftwarePolygons_screenTexturePixels;
	sampler->width = SoftwarePolygons_screenTextureWidth;
	sampler->height = SoftwarePolygons_screenTextureHeight;
	sampler->stride = SoftwarePolygons_screenTextureWidth*4;
	sampler->topDown = true;
	sampler->addressU = SP_ADDRESS_CLAMP;
	sampler->addressV = SP_ADDRESS_CLAMP;
}

static void sp_renderImmediate2D(int primitiveType, const void *vertexData, int vertexCount,
	const unsigned short *indices, int indexCount, const float *secondaryUVs,
	const SpTextureSampler *secondarySampler, float secondaryScaleX, float secondaryScaleY)
{
	// Accept screen-space primitives only during the software world-effects pass
	RwCamera *camera = RwCameraGetCurrentCamera();
	if(!SoftwarePolygons_CapturingWorldEffects() || !camera || !RwCameraGetRaster(camera) || !vertexData ||
	   RwRasterGetWidth(RwCameraGetRaster(camera)) <= 0 || RwRasterGetHeight(RwCameraGetRaster(camera)) <= 0 ||
	   vertexCount <= 0 || !SoftwarePolygons_pixels || (indices && indexCount <= 0) ||
	   (secondaryUVs && !secondarySampler))
		return;
	// Capture fog settings and per-vertex alpha for this screen-space effect batch
	const SpFogState fog = SoftwarePolygons_getFogState(camera);
	const bool vertexAlphaEnabled = RwHelper_HostLibGetState(SP_RS_VERTEXALPHA) != 0;
	// Convert RenderWare screen coordinates into the reduced CPU framebuffer
	const RwRaster *frameBuffer = RwCameraGetRaster(camera);
	const float scaleX = (float)SoftwarePolygons_width/RwRasterGetWidth(frameBuffer);
	const float scaleY = (float)SoftwarePolygons_height/RwRasterGetHeight(frameBuffer);
	// Resolve texture, blend, and depth state once for this screen-space batch
	RwRaster *raster = NULL;
	RwRenderStateGet(rwRENDERSTATETEXTURERASTER, &raster);
	const SpCachedTexture *cached = SoftwarePolygons_getCachedEffectTexture(raster);
	if(raster && !cached)
		return;
	SpTextureSampler sampler;
	memset(&sampler, 0, sizeof(sampler));
	// Apply the active point, linear, or mipmapped filter and addressing to screen effect textures
	if(cached)
		SoftwarePolygons_initEffectSampler(&sampler, cached, false);
	const uint32_t sourceBlend = RwHelper_HostLibGetState(SP_RS_SRCBLEND);
	const uint32_t destinationBlend = RwHelper_HostLibGetState(SP_RS_DESTBLEND);
	const bool depthTest = RwHelper_HostLibGetState(SP_RS_ZTESTENABLE) != 0;
	const bool depthWrite = RwHelper_HostLibGetState(SP_RS_ZWRITEENABLE) != 0;
	// Capture the cull mode, stencil rules and alpha-test settings once for this batch
	const uint32_t cullMode = RwHelper_HostLibGetState(SP_RS_CULLMODE);
	const SpStencilState stencil = SoftwarePolygons_getStencilState();
	const SpAlphaTestState alphaTest = SoftwarePolygons_getAlphaTestState();
	// Convert and rasterize the batch in SoftwarePolygons_vertex.c
	SpImmediate2DJob job;
	memset(&job, 0, sizeof(job));
	job.vertices = (const RwIm2DVertex*)vertexData;
	job.vertexCount = vertexCount;
	job.indices = indices;
	job.indexCount = indexCount;
	job.primitiveType = primitiveType;
	job.scaleX = scaleX;
	job.scaleY = scaleY;
	job.nearPlane = RwCameraGetNearClipPlane(camera);
	job.farPlane = RwCameraGetFarClipPlane(camera);
	job.secondaryUVs = secondaryUVs;
	job.secondarySampler = secondarySampler;
	job.secondaryScaleX = secondaryScaleX;
	job.secondaryScaleY = secondaryScaleY;
	job.vertexAlphaEnabled = vertexAlphaEnabled;
	job.sampler = cached ? &sampler : NULL;
	job.cached = cached;
	job.sourceBlend = sourceBlend;
	job.destinationBlend = destinationBlend;
	job.depthTest = depthTest;
	job.depthWrite = depthWrite;
	job.cullMode = cullMode;
	job.fog = fog;
	job.stencil = stencil;
	job.alphaTest = alphaTest;
	SoftwarePolygons_renderImmediate2D(&job);
}

void SoftwarePolygons_RenderImmediate2D(int primitiveType, const void *vertices, int vertexCount,
	const unsigned short *indices, int indexCount)
{
	// Preserve the ordinary single-texture screen primitive path
	sp_renderImmediate2D(primitiveType, vertices, vertexCount, indices, indexCount, NULL, NULL, 1.0f, 1.0f);
}

void SoftwarePolygons_RenderImmediate2DUV2(int primitiveType, const void *vertices, int vertexCount,
	const unsigned short *indices, int indexCount, const float *secondaryUVs,
	int sourceTextureWidth, int sourceTextureHeight)
{
	// Require the CPU scene snapshot and valid source texture dimensions
	RwCamera *camera = RwCameraGetCurrentCamera();
	if(!SoftwarePolygons_CapturingWorldEffects() || !secondaryUVs || !SoftwarePolygons_screenTextureValid || !SoftwarePolygons_screenTexturePixels ||
	   !camera || !RwCameraGetRaster(camera) ||
	   RwRasterGetWidth(RwCameraGetRaster(camera)) <= 0 || RwRasterGetHeight(RwCameraGetRaster(camera)) <= 0 ||
	   sourceTextureWidth <= 0 || sourceTextureHeight <= 0)
		return;
	// Use linear clamp sampling to reproduce the screen texture's configured filter
	SpTextureSampler screenSampler;
	sp_initScreenSampler(&screenSampler);
	const RwRaster *frameBuffer = RwCameraGetRaster(camera);
	sp_renderImmediate2D(primitiveType, vertices, vertexCount, indices, indexCount, secondaryUVs,
		&screenSampler, (float)sourceTextureWidth/RwRasterGetWidth(frameBuffer),
		(float)sourceTextureHeight/RwRasterGetHeight(frameBuffer));
}

void SoftwarePolygons_RenderScreenRefraction(float left, float top, float right, float bottom, int screenWidth, int screenHeight, void *maskRaster, float leftUOffset, float topVOffset, float rightUOffset, float bottomVOffset, int strength)
{
	// Apply a masked, bilinear sample of the saved scene inside one screen rectangle
	if(!SoftwarePolygons_framePending || !SoftwarePolygons_CapturingWorldEffects() || !SoftwarePolygons_screenTextureValid || !SoftwarePolygons_pixels ||
	   SoftwarePolygons_width <= 0 || SoftwarePolygons_height <= 0 || screenWidth <= 0 || screenHeight <= 0 ||
	   right <= left || bottom <= top || strength <= 0)
		return;
	// Resolve the optional effect mask and the stable scene snapshot once per rectangle
	SpTextureSampler maskSampler;
	memset(&maskSampler, 0, sizeof(maskSampler));
	const SpCachedTexture *mask = SoftwarePolygons_getCachedEffectTexture((RwRaster*)maskRaster);
	// Configure texture sampling with the active mip filter and clamp addressing when the mask raster is available on the CPU
	if(mask)
		SoftwarePolygons_initEffectSampler(&maskSampler, mask, true);
	SpTextureSampler sceneSampler;
	sp_initScreenSampler(&sceneSampler);
	// Refract the covered framebuffer pixels
	SoftwarePolygons_refractRect(left, top, right, bottom, screenWidth, screenHeight,
		mask ? &maskSampler : NULL, &sceneSampler, leftUOffset, topVOffset, rightUOffset, bottomVOffset, strength);
}

void SoftwarePolygons_RenderScreenTexture(float left, float top, float right, float bottom, int screenWidth, int screenHeight, void *raster, int red, int green, int blue, int alpha, bool additive)
{
	// Blend one cached effect texture across a screen-space rectangle
	if(!SoftwarePolygons_framePending || !SoftwarePolygons_CapturingWorldEffects() || !SoftwarePolygons_pixels || !raster ||
	   SoftwarePolygons_width <= 0 || SoftwarePolygons_height <= 0 || screenWidth <= 0 || screenHeight <= 0 ||
	   right <= left || bottom <= top || alpha <= 0)
		return;
	// Resolve the texture and use clamp addressing for screen overlays
	const SpCachedTexture *cached = SoftwarePolygons_getCachedEffectTexture((RwRaster*)raster);
	if(!cached)
		return;
	// Copy the decoded effect raster into the sampler with the active mip filter and clamp addressing
	SpTextureSampler sampler;
	memset(&sampler, 0, sizeof(sampler));
	SoftwarePolygons_initEffectSampler(&sampler, cached, true);
	// Sample and blend the effect texture
	SoftwarePolygons_blendScreenTexture(left, top, right, bottom, screenWidth, screenHeight,
		&sampler, red, green, blue, alpha, additive);
}

#endif
//- rouz edit (Claude)
