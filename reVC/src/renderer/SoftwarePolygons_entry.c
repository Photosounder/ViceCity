//+ rouz edit (Claude)
// Frame, shutdown, offscreen and atomic entry points of the software polygon renderer, moved out of SoftwarePolygons.cpp
#include "common.h"

#if defined(REVC_SOFTWARE_POLYGONS) && defined(RW_GL3)

#include <string.h>
#include "SoftwarePolygons_internal.h"
#include "SoftwarePolygons.h"

int SoftwarePolygons_maxFramebufferWidthPixels = 860;

// Uploads the auxiliary CPU image before restoring the main scene framebuffer
static bool sp_endOffscreenFrame(RwRaster *raster)
{
	if(!SoftwarePolygons_offscreenTarget.active)
		return false;

	// Upload the auxiliary image and restore the scene buffers, counters and transparent triangles
	return SoftwarePolygons_endOffscreenTarget(raster);
}

void SoftwarePolygons_EndOffscreenFrame(void *raster)
{
	sp_endOffscreenFrame((RwRaster *)raster);
}

void SoftwarePolygons_Shutdown(void)
{
	// Release CPU and GPU framebuffer storage before the RenderWare engine stops
	// Restore the main scene if shutdown interrupts an auxiliary camera render
	if(SoftwarePolygons_offscreenTarget.active)
		sp_endOffscreenFrame(NULL);

	// Clear auxiliary camera state and free its target buffers
	SoftwarePolygons_releaseOffscreenTarget();

	// Drop pending geometry, model tags, and per-instance material opacity
	SoftwarePolygons_releaseTransparentTriangles();
	SoftwarePolygons_clearAtomicFlags();
	SoftwarePolygons_deferTransparentTriangles = false;
	SoftwarePolygons_atomicAlphaMultiplier = 1.0f;

	// Release decoded material and effect textures while the RenderWare allocator is active
	SoftwarePolygons_releaseTextureCaches();
	SoftwarePolygons_capturingWorldEffects = false;
	SoftwarePolygons_immediateVertices = NULL;
	SoftwarePolygons_immediateVertexCount = 0;

	// Release the scene camera reference before RenderWare shuts down
	SoftwarePolygons_mainFrameCamera = NULL;

	// Free the CPU framebuffer, presentation raster and frame history before shutting down CIT Alloc
	SoftwarePolygons_releaseFrame();

	// Restore the previous pipeline before releasing the CPU render hook
	SoftwarePolygons_uninstallPipeline();
}

void SoftwarePolygons_RenderAtomicAlpha(void *atomic, int alpha)
{
	// Apply an instance fade multiplier only for the duration of this atomic submission
	if(atomic){
		const float previousAlphaMultiplier = SoftwarePolygons_atomicAlphaMultiplier;
		SoftwarePolygons_atomicAlphaMultiplier = sp_maxi(0, sp_mini(255, alpha))*(1.f/255.f);
		SoftwarePolygons_renderAtomicCPU(atomic);
		SoftwarePolygons_atomicAlphaMultiplier = previousAlphaMultiplier;
	}
}

void SoftwarePolygons_RenderAtomic(void *atomic)
{
	SoftwarePolygons_RenderAtomicAlpha(atomic, 255);
}

// Submits one visible clump atomic through the CPU path
static RpAtomic *sp_renderClumpAtomic(RpAtomic *atomic, void *data)
{
	(void)data;
	if(RpAtomicGetFlags(atomic) & rpATOMICRENDER)
		SoftwarePolygons_renderAtomicCPU(atomic);
	return atomic;
}

void SoftwarePolygons_RenderClump(void *clump)
{
	// Submit visible vehicle and ped parts while preserving their frame transforms
	if(!clump)
		return;
	RpClumpForAllAtomics((RpClump *)clump, sp_renderClumpAtomic, NULL);
}

// Lets the vehicle callbacks of one visible atomic select body LODs, wheels and visible components
static RpAtomic *sp_renderVehicleAtomic(RpAtomic *atomic, void *data)
{
	(void)data;
	if(!(RpAtomicGetFlags(atomic) & rpATOMICRENDER))
		return atomic;

	// Submit parts without a game visibility callback through the CPU path
	if(SoftwarePolygons_atomicUsesDefaultRender(atomic))
		SoftwarePolygons_renderAtomicCPU(atomic);
	else
		RpAtomicRender(atomic);
	return atomic;
}

void SoftwarePolygons_RenderVehicleClump(void *clump)
{
	if(!clump)
		return;
	RpClumpForAllAtomics((RpClump *)clump, sp_renderVehicleAtomic, NULL);
}

bool SoftwarePolygons_BeginOffscreenFrameGradient(void *camera, const RwRGBA *topColor, const RwRGBA *bottomColor)
{
	// Accept auxiliary camera renders before the main software frame has started
	RwRaster *frameBuffer = camera ? RwCameraGetRaster((RwCamera *)camera) : NULL;
	if(SoftwarePolygons_offscreenTarget.active || !camera || !frameBuffer ||
	   RwRasterGetWidth(frameBuffer) <= 0 || RwRasterGetHeight(frameBuffer) <= 0)
		return false;

	// Allocate, install and clear the auxiliary target, saving the scene state and its transparent triangles
	return SoftwarePolygons_beginOffscreenTarget(RwRasterGetWidth(frameBuffer), RwRasterGetHeight(frameBuffer),
		topColor, bottomColor, SoftwarePolygons_textureCacheCount());
}

bool SoftwarePolygons_BeginOffscreenFrameClear(void *camera, const RwRGBA *clearColour)
{
	// Preserve the existing solid-clear API for auxiliary renders without a sky gradient
	return SoftwarePolygons_BeginOffscreenFrameGradient(camera, clearColour, clearColour);
}

bool SoftwarePolygons_BeginOffscreenFrameRaster(void *camera, void *raster)
{
	// Import an existing camera raster before applying a partial software pass
	const RwRGBA clearColor = { 0, 0, 0, 0 };
	RwRaster *initialRaster = (RwRaster *)raster;
	if(!initialRaster || RwRasterGetWidth(initialRaster) <= 0 || RwRasterGetHeight(initialRaster) <= 0 ||
	   !SoftwarePolygons_BeginOffscreenFrameClear(camera, &clearColor))
		return false;
	bool topDown = true;
	RwImage *image = SoftwarePolygons_readTextureImage(initialRaster, &topDown);

	// Restore the main framebuffer if the source raster cannot be decoded
	if(!image || !RwImageGetPixels(image) || RwImageGetWidth(image) <= 0 || RwImageGetHeight(image) <= 0 ||
	   RwImageGetStride(image) < RwImageGetWidth(image)*4){
		if(image)
			RwImageDestroy(image);
		sp_endOffscreenFrame(NULL);
		return false;
	}

	// Scale the decoded raster into the CPU target
	SoftwarePolygons_importImage(RwImageGetPixels(image), RwImageGetWidth(image), RwImageGetHeight(image), RwImageGetStride(image), topDown);
	RwImageDestroy(image);
	return true;
}

void SoftwarePolygons_PrimeTexture(void *texture)
{
	// Decode dynamic camera textures before a render pass begins writing into them
	if(texture)
		SoftwarePolygons_getCachedTexture((RwTexture *)texture);
}

void SoftwarePolygons_ApplyTextureMask(void *texture)
{
	// Multiply an offscreen image by the mask texture used on the hardware environment pass
	RwTexture *source = (RwTexture *)texture;
	if(!SoftwarePolygons_offscreenTarget.active || !source || !SoftwarePolygons_pixels ||
	   SoftwarePolygons_width <= 0 || SoftwarePolygons_height <= 0)
		return;
	const SpCachedTexture *cached = SoftwarePolygons_getCachedTexture(source);
	if(!cached || !cached->image || !RwImageGetPixels(cached->image))
		return;
	SpTextureSampler sampler;
	memset(&sampler, 0, sizeof sampler);
	SoftwarePolygons_initCachedSampler(&sampler, cached, RwTextureGetFilterMode(source), false,
		RwTextureGetAddressingU(source), RwTextureGetAddressingV(source));

	// Multiply the target by the mask
	SoftwarePolygons_multiplyByMask(&sampler);
}

void SoftwarePolygons_BeginFrame(void *camera, int displayWidth, int displayHeight, const RwRGBA *top, const RwRGBA *bottom)
{
	// Retire any previous pending frame before validating the new dimensions
	SoftwarePolygons_framePending = false;
	SoftwarePolygons_capturingWorldEffects = false;

	// Clear the previous camera owner before preparing a new scene frame
	SoftwarePolygons_mainFrameCamera = NULL;

	// Discard stale transparent geometry before collecting this scene's triangles
	SoftwarePolygons_clearTransparentTriangles();
	SoftwarePolygons_deferTransparentTriangles = false;

	// Invalidate the previous scene snapshot before clearing this frame
	SoftwarePolygons_screenTextureValid = false;

	// Keep the first implementation at a bounded CPU raster resolution
	if(!camera || displayWidth <= 0 || displayHeight <= 0)
		return;

	// Retire decoded material and effect textures after the scene stops using them
	SoftwarePolygons_advanceTextureCaches();

	// Size the CPU framebuffer and presentation raster, keeping the old ones if allocation fails
	if(!SoftwarePolygons_resizeFrame(displayWidth, displayHeight, SoftwarePolygons_maxFramebufferWidthPixels))
		return;

	// Clear the framebuffer, depth, stencil and tile bounds and reset the stats
	SoftwarePolygons_clearFrame(top, bottom, SoftwarePolygons_textureCacheCount());

	// Keep the framebuffer active until the end-of-frame presentation, bound to the camera that owns it
	SoftwarePolygons_framePending = true;
	SoftwarePolygons_mainFrameCamera = (RwCamera *)camera;
	SoftwarePolygons_deferTransparentTriangles = true;
}

#endif
//- rouz edit (Claude)
