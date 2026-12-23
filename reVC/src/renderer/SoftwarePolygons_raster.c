//+ rouz edit (Claude)
// CPU rasterizer core of the software polygon renderer, moved out of SoftwarePolygons.cpp
#include "common.h"

#if defined(REVC_SOFTWARE_POLYGONS) && defined(RW_GL3)

#include <math.h>
#include "SoftwarePolygons_internal.h"

// std::min and std::max for the argument types the rasterizer compares
#define SP_MIN(a, b) _Generic((a), float: sp_minf, int: sp_mini)((a), (b))
#define SP_MAX(a, b) _Generic((a), float: sp_maxf, int: sp_maxi)((a), (b))

int SoftwarePolygons_width, SoftwarePolygons_height;
RwRGBA *SoftwarePolygons_pixels;
float *SoftwarePolygons_depths;
uint8_t *SoftwarePolygons_stencils;
float *SoftwarePolygons_tileDepthBounds;
int SoftwarePolygons_tilesAcross;
SoftwarePolygonsFramebuffer SoftwarePolygons_framebuffer;

void SoftwarePolygons_initCachedSampler(SpTextureSampler *sampler, const SpCachedTexture *cached, uint32_t filter, bool mipmaps, int addressU, int addressV)
{
	const RwImage *image = cached->image;
	sampler->pixels = RwImageGetPixels(image);
	sampler->width = RwImageGetWidth(image);
	sampler->height = RwImageGetHeight(image);
	sampler->stride = RwImageGetStride(image);
	// Attach mip levels and mip filtering when the caller samples them
	if(mipmaps){
		sampler->mipLevels = cached->mipLevels;
		sampler->mipLevelCount = cached->mipLevelCount;
		sampler->mipmapped = sp_filterUsesMipmaps(filter);
		sampler->mipLinear = sp_filterBlendsMipLevels(filter);
	}
	sampler->topDown = cached->topDown;
	sampler->linear = sp_filterUsesLinear(filter);
	sampler->addressU = addressU;
	sampler->addressV = addressV;
	sampler->wrap = addressU == rwTEXTUREADDRESSWRAP && addressV == rwTEXTUREADDRESSWRAP;
}

void SoftwarePolygons_initTextureSampler(SpTextureSampler *sampler, RwTexture *source, const SpCachedTexture *cached)
{
	SoftwarePolygons_initCachedSampler(sampler, cached, RwTextureGetFilterMode(source), true,
		RwTextureGetAddressingU(source), RwTextureGetAddressingV(source));
}

void SoftwarePolygons_initEffectSampler(SpTextureSampler *sampler, const SpCachedTexture *cached, bool clamp)
{
	// Read the active filter, then clamp or the active addressing with unset modes meaning wrap
	RwUInt32 filter = 0;
	RwRenderStateGet(rwRENDERSTATETEXTUREFILTER, &filter);
	int addressU = rwTEXTUREADDRESSCLAMP, addressV = rwTEXTUREADDRESSCLAMP;
	if(!clamp){
		RwUInt32 u = 0, v = 0;
		RwRenderStateGet(rwRENDERSTATETEXTUREADDRESSU, &u);
		RwRenderStateGet(rwRENDERSTATETEXTUREADDRESSV, &v);
		addressU = u ? (int)u : rwTEXTUREADDRESSWRAP;
		addressV = v ? (int)v : rwTEXTUREADDRESSWRAP;
	}
	SoftwarePolygons_initCachedSampler(sampler, cached, filter, true, addressU, addressV);
}

static float estimateImmediateTextureLod(const SpScreenVertex *a, const SpScreenVertex *b,
	const SpScreenVertex *c, const SpTextureSampler *sampler)
{
	// Estimate perspective-correct texture minification at an immediate triangle center
	if(!sampler || !sampler->mipmapped || sampler->mipLevelCount <= 0 ||
	   sampler->width <= 0 || sampler->height <= 0 || a->z <= 0.0f || b->z <= 0.0f || c->z <= 0.0f)
		return 0.0f;
	const float area = (c->x-a->x)*(b->y-a->y)-(c->y-a->y)*(b->x-a->x);
	if(!isfinite(area) || fabsf(area) < 0.001f)
		return 0.0f;
	const float inverseArea = 1.0f/area;
	const float w0dx = (c->y-b->y)*inverseArea;
	const float w0dy = -(c->x-b->x)*inverseArea;
	const float w1dx = (a->y-c->y)*inverseArea;
	const float w1dy = -(a->x-c->x)*inverseArea;
	const float q0 = 1.0f/a->z, q1 = 1.0f/b->z, q2 = 1.0f/c->z;
	const float u0 = a->u*q0, u1 = b->u*q1, u2 = c->u*q2;
	const float v0 = a->v*q0, v1 = b->v*q1, v2 = c->v*q2;
	const float inverseDepth = (q0+q1+q2)/3.0f;
	const float uOverDepth = (u0+u1+u2)/3.0f;
	const float vOverDepth = (v0+v1+v2)/3.0f;
	const float inverseDepthX = (q0-q2)*w0dx+(q1-q2)*w1dx;
	const float inverseDepthY = (q0-q2)*w0dy+(q1-q2)*w1dy;
	const float uOverDepthX = (u0-u2)*w0dx+(u1-u2)*w1dx;
	const float uOverDepthY = (u0-u2)*w0dy+(u1-u2)*w1dy;
	const float vOverDepthX = (v0-v2)*w0dx+(v1-v2)*w1dx;
	const float vOverDepthY = (v0-v2)*w0dy+(v1-v2)*w1dy;
	const float depthSquared = inverseDepth*inverseDepth;
	if(!(depthSquared > 0.0f) || !isfinite(depthSquared))
		return 0.0f;
	const float duDx = (uOverDepthX*inverseDepth-uOverDepth*inverseDepthX)/depthSquared;
	const float dvDx = (vOverDepthX*inverseDepth-vOverDepth*inverseDepthX)/depthSquared;
	const float duDy = (uOverDepthY*inverseDepth-uOverDepth*inverseDepthY)/depthSquared;
	const float dvDy = (vOverDepthY*inverseDepth-vOverDepth*inverseDepthY)/depthSquared;
	const float footprintX = sqrtf(duDx*duDx*sampler->width*sampler->width+
		dvDx*dvDx*sampler->height*sampler->height);
	const float footprintY = sqrtf(duDy*duDy*sampler->width*sampler->width+
		dvDy*dvDy*sampler->height*sampler->height);
	// Keep nearest mipmaps sharper on steeply angled surfaces such as roads
	//+ rouz edit (ChatGPT)
	const float footprint = !sampler->linear && !sampler->mipLinear
		? sqrtf(SP_MAX(1.0f, footprintX)*SP_MAX(1.0f, footprintY))
		: SP_MAX(footprintX, footprintY);
	//- rouz edit (ChatGPT)
	if(!(footprint > 1.0f) || !isfinite(footprint))
		return 0.0f;
	return SP_MAX(0.0f, SP_MIN((float)sampler->mipLevelCount, log2f(footprint)));
}

static float estimateImmediateLineTextureLod(const SpScreenVertex *a, const SpScreenVertex *b,
	const SpTextureSampler *sampler, float screenLength)
{
	// Estimate a line texture's perspective-correct footprint at its midpoint
	if(!sampler || !sampler->mipmapped || sampler->mipLevelCount <= 0 ||
	   sampler->width <= 0 || sampler->height <= 0 || !(screenLength > 0.0f) ||
	   a->z <= 0.0f || b->z <= 0.0f)
		return 0.0f;
	const float inverseA = 1.0f/a->z, inverseB = 1.0f/b->z;
	const float inverseMid = 0.5f*(inverseA+inverseB);
	const float inverseMidSquared = inverseMid*inverseMid;
	if(!(inverseMidSquared > 0.0f) || !isfinite(inverseMidSquared))
		return 0.0f;
	const float uOverDepthA = a->u*inverseA, uOverDepthB = b->u*inverseB;
	const float vOverDepthA = a->v*inverseA, vOverDepthB = b->v*inverseB;
	const float uOverDepthMid = 0.5f*(uOverDepthA+uOverDepthB);
	const float vOverDepthMid = 0.5f*(vOverDepthA+vOverDepthB);
	const float duPerPixel = ((uOverDepthB-uOverDepthA)*inverseMid-
		uOverDepthMid*(inverseB-inverseA))/inverseMidSquared/screenLength;
	const float dvPerPixel = ((vOverDepthB-vOverDepthA)*inverseMid-
		vOverDepthMid*(inverseB-inverseA))/inverseMidSquared/screenLength;
	const float footprint = sqrtf(duPerPixel*duPerPixel*sampler->width*sampler->width+
		dvPerPixel*dvPerPixel*sampler->height*sampler->height);
	if(!(footprint > 1.0f) || !isfinite(footprint))
		return 0.0f;
	return SP_MAX(0.0f, SP_MIN((float)sampler->mipLevelCount, log2f(footprint)));
}

typedef struct PixelPlane {
	float row, dx, dy;
} PixelPlane;

static bool stencilTestPasses(const SpStencilState *state, uint8_t value)
{
	// Compare the masked reference value with the masked stencil value
	const uint32_t stored = value & state->compareMask;
	const uint32_t reference = state->reference & state->compareMask;
	switch(state->function){
	case SP_STENCIL_NEVER: return false;
	case SP_STENCIL_LESS: return reference < stored;
	case SP_STENCIL_LESSEQUAL: return reference <= stored;
	case SP_STENCIL_GREATER: return reference > stored;
	case SP_STENCIL_EQUAL: return stored == reference;
	case SP_STENCIL_NOTEQUAL: return stored != reference;
	case SP_STENCIL_GREATEREQUAL: return reference >= stored;
	case SP_STENCIL_ALWAYS: return true;
	default: return true;
	}
}

static void applyStencilOperation(const SpStencilState *state, size_t index, uint32_t operation)
{
	// Apply the stencil operation while preserving bits outside its write mask
	if(!SoftwarePolygons_stencils || !state->enabled || operation == SP_STENCIL_KEEP)
		return;
	uint8_t current = SoftwarePolygons_stencils[index];
	uint8_t replacement = current;
	if(operation == SP_STENCIL_ZERO)
		replacement = 0;
	else if(operation == SP_STENCIL_REPLACE)
		replacement = (uint8_t)state->reference;
	else if(operation == SP_STENCIL_INCSAT)
		replacement = current == 255 ? 255 : (uint8_t)(current+1);
	else if(operation == SP_STENCIL_DECSAT)
		replacement = current == 0 ? 0 : (uint8_t)(current-1);
	else if(operation == SP_STENCIL_INVERT)
		replacement = (uint8_t)~current;
	else if(operation == SP_STENCIL_INC)
		replacement = (uint8_t)(current+1);
	else if(operation == SP_STENCIL_DEC)
		replacement = (uint8_t)(current-1);
	SoftwarePolygons_stencils[index] = (uint8_t)((current & (uint8_t)~state->writeMask) |
		(replacement & (uint8_t)state->writeMask));
}

static void applyFogRGBA(RwRGBA *color, float distance, const SpFogState *fog)
{
	// Preserve byte colors while applying the same linear fog to atomic pixels
	float channels[3] = { color->red*(1.f/255.f), color->green*(1.f/255.f), color->blue*(1.f/255.f) };
	sp_applyFog(channels, distance, fog);
	color->red = (uint8_t)(255.0f*channels[0]);
	color->green = (uint8_t)(255.0f*channels[1]);
	color->blue = (uint8_t)(255.0f*channels[2]);
}

int SoftwarePolygons_clipDepthPlane(const SpScreenVertex *input, int count, SpScreenVertex *output, float plane, bool keepGreater)
{
	// Clip in camera space so intersections preserve material and environment coordinates
	int outputCount = 0;
	SpScreenVertex previous = input[count-1];
	bool previousInside = keepGreater ? previous.z >= plane : previous.z <= plane;
	for(int i = 0; i < count; i++){
		const SpScreenVertex *current = &input[i];
		const bool currentInside = keepGreater ? current->z >= plane : current->z <= plane;
		if(previousInside != currentInside){
			const float t = (plane-previous.z)/(current->z-previous.z);
			SpScreenVertex intersection = previous;
			intersection.cameraX += t*(current->cameraX-previous.cameraX);
			intersection.cameraY += t*(current->cameraY-previous.cameraY);
			intersection.z = plane;
			intersection.u += t*(current->u-previous.u);
			intersection.v += t*(current->v-previous.v);
			intersection.u2 += t*(current->u2-previous.u2);
			intersection.v2 += t*(current->v2-previous.v2);
			intersection.dualU += t*(current->dualU-previous.dualU);
			intersection.dualV += t*(current->dualV-previous.dualV);
			// Preserve transformed normals so material-specific environment frames can map clipped vertices
			//+ rouz edit (ChatGPT)
			intersection.normalX += t*(current->normalX-previous.normalX);
			intersection.normalY += t*(current->normalY-previous.normalY);
			intersection.normalZ += t*(current->normalZ-previous.normalZ);
			//- rouz edit (ChatGPT)
			// Preserve gloss and rim lighting inputs when a triangle crosses a depth plane
			//+ rouz edit (ChatGPT)
			intersection.glossLightZ += t*(current->glossLightZ-previous.glossLightZ);
			intersection.rimRed += t*(current->rimRed-previous.rimRed);
			intersection.rimGreen += t*(current->rimGreen-previous.rimGreen);
			intersection.rimBlue += t*(current->rimBlue-previous.rimBlue);
			intersection.vehicleEnvU += t*(current->vehicleEnvU-previous.vehicleEnvU);
			intersection.vehicleEnvV += t*(current->vehicleEnvV-previous.vehicleEnvV);
			intersection.vehicleReflectBase += t*(current->vehicleReflectBase-previous.vehicleReflectBase);
			intersection.vehicleSpecRed += t*(current->vehicleSpecRed-previous.vehicleSpecRed);
			intersection.vehicleSpecGreen += t*(current->vehicleSpecGreen-previous.vehicleSpecGreen);
			intersection.vehicleSpecBlue += t*(current->vehicleSpecBlue-previous.vehicleSpecBlue);
			//- rouz edit (ChatGPT)
			intersection.color.red = (uint8_t)(previous.color.red + t*((float)current->color.red-previous.color.red));
			intersection.color.green = (uint8_t)(previous.color.green + t*((float)current->color.green-previous.color.green));
			intersection.color.blue = (uint8_t)(previous.color.blue + t*((float)current->color.blue-previous.color.blue));
			intersection.color.alpha = (uint8_t)(previous.color.alpha + t*((float)current->color.alpha-previous.color.alpha));
			intersection.lightRed += t*(current->lightRed-previous.lightRed);
			intersection.lightGreen += t*(current->lightGreen-previous.lightGreen);
			intersection.lightBlue += t*(current->lightBlue-previous.lightBlue);
			output[outputCount++] = intersection;
		}
		if(currentInside)
			output[outputCount++] = *current;
		previous = *current;
		previousInside = currentInside;
	}
	return outputCount;
}

bool SoftwarePolygons_triangleUsesAlpha(const SpScreenVertex *a, const SpScreenVertex *b, const SpScreenVertex *c,
	const RwRGBA *color, bool hasVertexColors, const SpCachedTexture *cached,
	const SpCachedTexture *secondaryCached,
	bool vertexAlphaEnabled, float alphaMultiplier)
{
	// Defer triangles whose material, texture, vertex colors, or instance fade needs blending
	return color->alpha < 255 || alphaMultiplier < 1.0f || vertexAlphaEnabled ||
		(cached && !cached->opaque) || (secondaryCached && !secondaryCached->opaque) || (hasVertexColors &&
		(a->color.alpha < 255 || b->color.alpha < 255 || c->color.alpha < 255));
}

typedef struct TriangleRaster {
	float rowW0, rowW1, w0dx, w0dy, w1dx, w1dy;
	PixelPlane inverseDepth, uOverZ, vOverZ;
	PixelPlane envUOverZ, envVOverZ;
	PixelPlane dualUOverZ, dualVOverZ;
	PixelPlane glossLightZOverZ;
	PixelPlane rimRedOverZ, rimGreenOverZ, rimBlueOverZ;
	PixelPlane vehicleEnvUOverZ, vehicleEnvVOverZ, vehicleReflectBaseOverZ;
	PixelPlane vehicleSpecRedOverZ, vehicleSpecGreenOverZ, vehicleSpecBlueOverZ;
	PixelPlane redOverZ, greenOverZ, blueOverZ, alphaOverZ;
	PixelPlane lightRedOverZ, lightGreenOverZ, lightBlueOverZ;
	float ambientRed, ambientGreen, ambientBlue;
	float surfaceDiffuse;
	RwRGBA color, flatShaded;
	SpFogState fog;
	SpStencilState stencil;
	SpAlphaTestState alphaTest;
	uint32_t sourceBlend, destinationBlend;
	float alphaMultiplier;
	const SpTextureSampler *sampler;
	const SpTextureSampler *envSampler;
	const SpTextureSampler *bumpSampler;
	const SpTextureSampler *dualSampler;
	const SpTextureSampler *glossSampler;
	const SpTextureSampler *vehicleEnvSampler;
	RwRGBA envColor;
	float envCoefficient;
	float bumpCoefficient;
	float dualCoefficient;
	float glossMultiplier;
	float vehicleFresnel, vehicleShininess, vehicleSpecularity, vehicleLightStrength;
	uint32_t dualSourceBlend, dualDestinationBlend;
	int left, top, textured, prelit;
	bool alphaBlend, depthWrite, dynamicLighting, rimlight, vehicle, environment, envFramebufferAlpha, envApplyLight;
	bool dualLightmap;
	bool gloss;
	unsigned int coveredCount, texturedCount;
} TriangleRaster;

static float effectBlendFactor(uint32_t mode, float source, float destination, float alpha,
	float destinationAlpha);

static PixelPlane makePixelPlane(const TriangleRaster *raster, float av, float bv, float cv)
{
	// Build the starting value and horizontal and vertical steps for one attribute
	PixelPlane plane;
	plane.row = cv+(av-cv)*raster->rowW0+(bv-cv)*raster->rowW1;
	plane.dx = (av-cv)*raster->w0dx+(bv-cv)*raster->w1dx;
	plane.dy = (av-cv)*raster->w0dy+(bv-cv)*raster->w1dy;
	return plane;
}

static float pixelPlaneAt(const PixelPlane *plane, float offsetX, float offsetY)
{
	// Find the value of a plane at the first pixel of a rectangle
	return plane->row+plane->dx*offsetX+plane->dy*offsetY;
}

static float estimateTextureLod(const TriangleRaster *raster, const PixelPlane *uOverZ,
	const PixelPlane *vOverZ, const SpTextureSampler *sampler, int left, int top, int right, int bottom)
{
	// Estimate minification from perspective-correct UV derivatives near the triangle center
	if(!raster || !uOverZ || !vOverZ || !sampler || !sampler->mipmapped ||
	   sampler->mipLevelCount <= 0 || sampler->width <= 0 || sampler->height <= 0)
		return 0.0f;
	const float centerX = (left+right)*0.5f-raster->left;
	const float centerY = (top+bottom)*0.5f-raster->top;
	const float inverseDepth = pixelPlaneAt(&raster->inverseDepth, centerX, centerY);
	if(!(inverseDepth > 0.0f) || !isfinite(inverseDepth))
		return 0.0f;
	const float inverseDepthSquared = inverseDepth*inverseDepth;
	const float uOverDepth = pixelPlaneAt(uOverZ, centerX, centerY);
	const float vOverDepth = pixelPlaneAt(vOverZ, centerX, centerY);
	const float inverseDepthX = raster->inverseDepth.dx;
	const float inverseDepthY = raster->inverseDepth.dy;
	const float duDx = (uOverZ->dx*inverseDepth-uOverDepth*inverseDepthX)/inverseDepthSquared;
	const float dvDx = (vOverZ->dx*inverseDepth-vOverDepth*inverseDepthX)/inverseDepthSquared;
	const float duDy = (uOverZ->dy*inverseDepth-uOverDepth*inverseDepthY)/inverseDepthSquared;
	const float dvDy = (vOverZ->dy*inverseDepth-vOverDepth*inverseDepthY)/inverseDepthSquared;
	const float footprintX = sqrtf(duDx*duDx*sampler->width*sampler->width+
		dvDx*dvDx*sampler->height*sampler->height);
	const float footprintY = sqrtf(duDy*duDy*sampler->width*sampler->width+
		dvDy*dvDy*sampler->height*sampler->height);
	// Use balanced nearest mip detail for ordinary textured triangles
	//+ rouz edit (ChatGPT)
	const float footprint = !sampler->linear && !sampler->mipLinear
		? sqrtf(SP_MAX(1.0f, footprintX)*SP_MAX(1.0f, footprintY))
		: SP_MAX(footprintX, footprintY);
	//- rouz edit (ChatGPT)
	if(!(footprint > 1.0f) || !isfinite(footprint))
		return 0.0f;
	const float lod = log2f(footprint);
	return SP_MAX(0.0f, SP_MIN((float)sampler->mipLevelCount, lod));
}

static int estimateNearestMipLevel(const TriangleRaster *raster,
	const SpTextureSampler *sampler, int left, int top, int right, int bottom)
{
	// Compute the same perspective footprint without square roots or logarithms
	if(!sampler || sampler->mipLevelCount <= 0 || sampler->width <= 0 || sampler->height <= 0)
		return 0;
	const float centerX = (left+right)*0.5f-raster->left;
	const float centerY = (top+bottom)*0.5f-raster->top;
	const float inverseDepth = pixelPlaneAt(&raster->inverseDepth, centerX, centerY);
	if(!(inverseDepth > 0.0f) || !isfinite(inverseDepth))
		return 0;
	const float inverseDepthSquared = inverseDepth*inverseDepth;
	const float uOverDepth = pixelPlaneAt(&raster->uOverZ, centerX, centerY);
	const float vOverDepth = pixelPlaneAt(&raster->vOverZ, centerX, centerY);
	const float duDx = (raster->uOverZ.dx*inverseDepth-
		uOverDepth*raster->inverseDepth.dx)/inverseDepthSquared;
	const float dvDx = (raster->vOverZ.dx*inverseDepth-
		vOverDepth*raster->inverseDepth.dx)/inverseDepthSquared;
	const float duDy = (raster->uOverZ.dy*inverseDepth-
		uOverDepth*raster->inverseDepth.dy)/inverseDepthSquared;
	const float dvDy = (raster->vOverZ.dy*inverseDepth-
		vOverDepth*raster->inverseDepth.dy)/inverseDepthSquared;
	const float textureWidth = (float)sampler->width;
	const float textureHeight = (float)sampler->height;
	const float footprintX = duDx*duDx*textureWidth*textureWidth+
		dvDx*dvDx*textureHeight*textureHeight;
	const float footprintY = duDy*duDy*textureWidth*textureWidth+
		dvDy*dvDy*textureHeight*textureHeight;
	// Balance both screen directions so a foreshortened road keeps its markings
	//+ rouz edit (ChatGPT)
	const float footprintProduct = SP_MAX(1.0f, footprintX)*SP_MAX(1.0f, footprintY);
	if(!isfinite(footprintProduct))
		return 0;
	// Cross one fourth-power geometric threshold for each nearest mip level
	int level = 0;
	float threshold = 4.0f;
	while(level < sampler->mipLevelCount && footprintProduct >= threshold){
		level++;
		threshold *= 16.0f;
	}
	//- rouz edit (ChatGPT)
	return level;
}

// Inline into the fixed-mode wrappers so unused planes and pixel branches disappear.
#if defined(_MSC_VER)
#define SOFTWARE_POLYGONS_INLINE __forceinline
#elif defined(__GNUC__) || defined(__clang__)
#define SOFTWARE_POLYGONS_INLINE inline __attribute__((always_inline))
#else
#define SOFTWARE_POLYGONS_INLINE inline
#endif
static SOFTWARE_POLYGONS_INLINE void shadeRect(TriangleRaster *raster,
	int rectLeft, int rectTop, int rectRight, int rectBottom,
	int textured, int prelit, int fullCoverage)
{
	// Start each edge and attribute at the rectangle's top left pixel
	const float offsetX = (float)(rectLeft-raster->left);
	const float offsetY = (float)(rectTop-raster->top);
	float rectW0 = raster->rowW0+raster->w0dx*offsetX+raster->w0dy*offsetY;
	float rectW1 = raster->rowW1+raster->w1dx*offsetX+raster->w1dy*offsetY;
	float rowInvz = pixelPlaneAt(&raster->inverseDepth, offsetX, offsetY);
	float rowUoz = pixelPlaneAt(&raster->uOverZ, offsetX, offsetY);
	float rowVoz = pixelPlaneAt(&raster->vOverZ, offsetX, offsetY);
	// Carry reflected and lightmap coordinates across each scanline
	//+ rouz edit (ChatGPT)
	float rowEnvUoz = pixelPlaneAt(&raster->envUOverZ, offsetX, offsetY);
	float rowEnvVoz = pixelPlaneAt(&raster->envVOverZ, offsetX, offsetY);
	float rowDualUoz = pixelPlaneAt(&raster->dualUOverZ, offsetX, offsetY);
	float rowDualVoz = pixelPlaneAt(&raster->dualVOverZ, offsetX, offsetY);
	// Carry the wet-road light direction across scanlines
	//+ rouz edit (ChatGPT)
	float rowGlossLightZoz = pixelPlaneAt(&raster->glossLightZOverZ, offsetX, offsetY);
	float rowRimRedoz = pixelPlaneAt(&raster->rimRedOverZ, offsetX, offsetY);
	float rowRimGreenoz = pixelPlaneAt(&raster->rimGreenOverZ, offsetX, offsetY);
	float rowRimBlueoz = pixelPlaneAt(&raster->rimBlueOverZ, offsetX, offsetY);
	float rowVehicleEnvUoz = pixelPlaneAt(&raster->vehicleEnvUOverZ, offsetX, offsetY);
	float rowVehicleEnvVoz = pixelPlaneAt(&raster->vehicleEnvVOverZ, offsetX, offsetY);
	float rowVehicleReflectBaseoz = pixelPlaneAt(&raster->vehicleReflectBaseOverZ, offsetX, offsetY);
	float rowVehicleSpecRedoz = pixelPlaneAt(&raster->vehicleSpecRedOverZ, offsetX, offsetY);
	float rowVehicleSpecGreenz = pixelPlaneAt(&raster->vehicleSpecGreenOverZ, offsetX, offsetY);
	float rowVehicleSpecBlueoz = pixelPlaneAt(&raster->vehicleSpecBlueOverZ, offsetX, offsetY);
	//- rouz edit (ChatGPT)
	//- rouz edit (ChatGPT)
	float rowRoz = pixelPlaneAt(&raster->redOverZ, offsetX, offsetY);
	float rowGoz = pixelPlaneAt(&raster->greenOverZ, offsetX, offsetY);
	float rowBoz = pixelPlaneAt(&raster->blueOverZ, offsetX, offsetY);
	float rowAoz = pixelPlaneAt(&raster->alphaOverZ, offsetX, offsetY);
	float rowLightRoz = pixelPlaneAt(&raster->lightRedOverZ, offsetX, offsetY);
	float rowLightGoz = pixelPlaneAt(&raster->lightGreenOverZ, offsetX, offsetY);
	float rowLightBoz = pixelPlaneAt(&raster->lightBlueOverZ, offsetX, offsetY);
	unsigned int coveredCount = 0, texturedCount = 0;
	// Delay depth and stencil changes until alpha-tested fragments are known to survive
	//+ rouz edit (ChatGPT)
	const bool lateDepthStencil = raster->alphaTest.enabled && !raster->alphaTest.gsEmulation;
	//- rouz edit (ChatGPT)
	//+ rouz edit (ChatGPT)
	// Choose minification levels for this tile so perspective gradients stay local
	SpTextureSampler blockSampler = {0}, blockEnvSampler = {0}, blockBumpSampler = {0}, blockDualSampler = {0}, blockGlossSampler = {0}, blockVehicleEnvSampler = {0};
	const SpTextureSampler *textureSampler = raster->sampler;
	const SpTextureSampler *envSampler = raster->envSampler;
	const SpTextureSampler *bumpSampler = raster->bumpSampler;
	const SpTextureSampler *dualSampler = raster->dualSampler;
	const SpTextureSampler *glossSampler = raster->glossSampler;
	const SpTextureSampler *vehicleEnvSampler = raster->vehicleEnvSampler;
	if(textureSampler && textureSampler->mipmapped && textureSampler->mipLevelCount > 0){
		blockSampler = *textureSampler;
		blockSampler.lod = estimateTextureLod(raster, &raster->uOverZ, &raster->vOverZ,
			textureSampler, rectLeft, rectTop, rectRight, rectBottom);
		textureSampler = &blockSampler;
	}
	if(envSampler && envSampler->mipmapped && envSampler->mipLevelCount > 0){
		blockEnvSampler = *envSampler;
		blockEnvSampler.lod = estimateTextureLod(raster, &raster->envUOverZ, &raster->envVOverZ,
			envSampler, rectLeft, rectTop, rectRight, rectBottom);
		envSampler = &blockEnvSampler;
	}
	if(bumpSampler && bumpSampler->mipmapped && bumpSampler->mipLevelCount > 0){
		blockBumpSampler = *bumpSampler;
		blockBumpSampler.lod = estimateTextureLod(raster, &raster->uOverZ, &raster->vOverZ,
			bumpSampler, rectLeft, rectTop, rectRight, rectBottom);
		bumpSampler = &blockBumpSampler;
	}
	if(dualSampler && dualSampler->mipmapped && dualSampler->mipLevelCount > 0){
		blockDualSampler = *dualSampler;
		blockDualSampler.lod = estimateTextureLod(raster, &raster->dualUOverZ, &raster->dualVOverZ,
			dualSampler, rectLeft, rectTop, rectRight, rectBottom);
		dualSampler = &blockDualSampler;
	}
	// Select a local gloss mip level using the road's material UV derivatives
	//+ rouz edit (ChatGPT)
	if(glossSampler && glossSampler->mipmapped && glossSampler->mipLevelCount > 0){
		blockGlossSampler = *glossSampler;
		blockGlossSampler.lod = estimateTextureLod(raster, &raster->uOverZ, &raster->vOverZ,
			glossSampler, rectLeft, rectTop, rectRight, rectBottom);
		glossSampler = &blockGlossSampler;
	}
	// Choose a local mip level for the reflected vehicle environment map
	//+ rouz edit (ChatGPT)
	if(vehicleEnvSampler && vehicleEnvSampler->mipmapped && vehicleEnvSampler->mipLevelCount > 0){
		blockVehicleEnvSampler = *vehicleEnvSampler;
		blockVehicleEnvSampler.lod = estimateTextureLod(raster, &raster->vehicleEnvUOverZ,
			&raster->vehicleEnvVOverZ, vehicleEnvSampler, rectLeft, rectTop, rectRight, rectBottom);
		vehicleEnvSampler = &blockVehicleEnvSampler;
	}
	//- rouz edit (ChatGPT)
	//- rouz edit (ChatGPT)
	//- rouz edit (ChatGPT)

	// Advance edges and attributes across each row and shade pixels that pass depth
	for(int y = rectTop; y <= rectBottom; y++){
		float w0 = rectW0, w1 = rectW1;
		float invz = rowInvz, uoz = rowUoz, voz = rowVoz;
	//+ rouz edit (ChatGPT)
		// Advance reflection and lightmap coordinates from this row's origin
		float envUoz = rowEnvUoz, envVoz = rowEnvVoz;
		float dualUoz = rowDualUoz, dualVoz = rowDualVoz;
		// Interpolate the glossy highlight direction at each covered pixel
		//+ rouz edit (ChatGPT)
		float glossLightZoz = rowGlossLightZoz;
		float rimRedoz = rowRimRedoz, rimGreenoz = rowRimGreenoz, rimBlueoz = rowRimBlueoz;
		float vehicleEnvUoz = rowVehicleEnvUoz, vehicleEnvVoz = rowVehicleEnvVoz;
		float vehicleReflectBaseoz = rowVehicleReflectBaseoz;
		float vehicleSpecRedoz = rowVehicleSpecRedoz;
		float vehicleSpecGreenz = rowVehicleSpecGreenz;
		float vehicleSpecBlueoz = rowVehicleSpecBlueoz;
		//- rouz edit (ChatGPT)
	//- rouz edit (ChatGPT)
		float roz = rowRoz, goz = rowGoz, boz = rowBoz, aoz = rowAoz;
		float lightRoz = rowLightRoz, lightGoz = rowLightGoz, lightBoz = rowLightBoz;
		for(int x = rectLeft; x <= rectRight;
			x++, w0 += raster->w0dx, w1 += raster->w1dx, invz += raster->inverseDepth.dx,
				uoz += raster->uOverZ.dx, voz += raster->vOverZ.dx,
				envUoz += raster->envUOverZ.dx, envVoz += raster->envVOverZ.dx,
				dualUoz += raster->dualUOverZ.dx, dualVoz += raster->dualVOverZ.dx,
				glossLightZoz += raster->glossLightZOverZ.dx,
				rimRedoz += raster->rimRedOverZ.dx, rimGreenoz += raster->rimGreenOverZ.dx,
				rimBlueoz += raster->rimBlueOverZ.dx,
				vehicleEnvUoz += raster->vehicleEnvUOverZ.dx,
				vehicleEnvVoz += raster->vehicleEnvVOverZ.dx,
				vehicleReflectBaseoz += raster->vehicleReflectBaseOverZ.dx,
				vehicleSpecRedoz += raster->vehicleSpecRedOverZ.dx,
				vehicleSpecGreenz += raster->vehicleSpecGreenOverZ.dx,
				vehicleSpecBlueoz += raster->vehicleSpecBlueOverZ.dx,
				roz += raster->redOverZ.dx, goz += raster->greenOverZ.dx, boz += raster->blueOverZ.dx,
			aoz += raster->alphaOverZ.dx, lightRoz += raster->lightRedOverZ.dx,
			lightGoz += raster->lightGreenOverZ.dx, lightBoz += raster->lightBlueOverZ.dx){
			if(!fullCoverage && (w0 < 0.0f || w1 < 0.0f || 1.0f-w0-w1 < 0.0f))
				continue;
			const size_t index = (size_t)y*SoftwarePolygons_width+x;
			// Keep the fast early depth and stencil checks for fragments without alpha testing
			//+ rouz edit (ChatGPT)
			if(!lateDepthStencil){
				if(raster->stencil.enabled && !stencilTestPasses(&raster->stencil, SoftwarePolygons_stencils[index])){
					applyStencilOperation(&raster->stencil, index, raster->stencil.fail);
					continue;
				}
				if(!(invz > SoftwarePolygons_depths[index])){
					applyStencilOperation(&raster->stencil, index, raster->stencil.depthFail);
					continue;
				}
			}
			//- rouz edit (ChatGPT)
			const float z = (prelit || textured || raster->environment || raster->bumpSampler || raster->dualSampler || raster->gloss || raster->rimlight || raster->vehicle ||
				raster->fog.enabled || raster->dynamicLighting) ? 1.0f/invz : 0.0f;
			RwRGBA shaded = raster->flatShaded;
			RwRGBA texel = { 255, 255, 255, 255 };
			RwRGBA envTexel = { 0, 0, 0, 255 };
			RwRGBA bumpTexel = { 128, 128, 0, 255 };
			RwRGBA dualTexel = { 255, 255, 255, 255 };
			//+ rouz edit (ChatGPT)
			// Sample the bump map once and offset the base texture and reflection coordinates
			float materialU = uoz*z, materialV = voz*z;
			float bumpOffsetU = 0.0f, bumpOffsetV = 0.0f;
			if(bumpSampler && sp_sampleTexture(bumpSampler, materialU, materialV, &bumpTexel)){
				// Scale the signed bump vector by a bounded number of source texels
				//+ rouz edit (ChatGPT)
				const float bumpMapSize = (float)SP_MAX(1,
					SP_MAX(raster->bumpSampler->width, raster->bumpSampler->height));
				const float bumpScale = isfinite(raster->bumpCoefficient)
					? SP_MAX(-0.05f, SP_MIN(0.05f, raster->bumpCoefficient/bumpMapSize)) : 0.0f;
				//- rouz edit (ChatGPT)
				bumpOffsetU = ((float)bumpTexel.red-128.0f)*(bumpScale/127.0f);
				bumpOffsetV = ((float)bumpTexel.green-128.0f)*(bumpScale/127.0f);
			}
			//- rouz edit (ChatGPT)
			// Sample the material texture and calculate its interpolated opacity
			if(textured){
				//+ rouz edit (ChatGPT)
				// Keep base UVs unchanged when the bump map also drives an environment reflection
				const float baseOffsetU = raster->environment ? 0.0f : bumpOffsetU;
				const float baseOffsetV = raster->environment ? 0.0f : bumpOffsetV;
				//- rouz edit (ChatGPT)
				if(!sp_sampleTexture(textureSampler, materialU+baseOffsetU, materialV+baseOffsetV, &texel))
					continue;
			}
			//+ rouz edit (ChatGPT)
			// Sample the environment map independently so a missing reflection texel keeps the base material
			if(raster->environment)
				sp_sampleTexture(envSampler, envUoz*z+bumpOffsetU, envVoz*z+bumpOffsetV, &envTexel);
			//- rouz edit (ChatGPT)
			// Sample the optional second material texture
			//+ rouz edit (ChatGPT)
			if(dualSampler && raster->dualCoefficient != 0.0f)
				sp_sampleTexture(dualSampler, dualUoz*z, dualVoz*z, &dualTexel);
			//- rouz edit (ChatGPT)
			// Sample the Neo vehicle environment map using its reflected UVs
			//+ rouz edit (ChatGPT)
			RwRGBA vehicleEnvTexel = { 0, 0, 0, 255 };
			if(vehicleEnvSampler)
				sp_sampleTexture(vehicleEnvSampler, vehicleEnvUoz*z, vehicleEnvVoz*z, &vehicleEnvTexel);
			//- rouz edit (ChatGPT)
			// Sample the gloss map with the road material coordinates
			//+ rouz edit (ChatGPT)
			RwRGBA glossTexel = { 0, 0, 0, 0 };
			if(glossSampler)
				sp_sampleTexture(glossSampler, materialU, materialV, &glossTexel);
			//- rouz edit (ChatGPT)
			const float vertexAlpha = prelit ? SP_MAX(0.0f, SP_MIN(1.0f, aoz*z*(1.f/255.f))) : 1.0f;
			const float materialAlpha = (shaded.alpha*(1.f/255.f))*vertexAlpha*(texel.alpha*(1.f/255.f))*raster->alphaMultiplier;
			float sourceAlpha = materialAlpha;
			// Include the generic MatFX pass alpha before the framebuffer alpha test
			//+ rouz edit (ChatGPT)
			if(raster->dualSampler && !raster->dualLightmap && raster->dualCoefficient != 0.0f){
				const float dualAlpha = dualTexel.alpha*(1.f/255.f);
				sourceAlpha = dualAlpha*effectBlendFactor(raster->dualSourceBlend, dualAlpha,
					materialAlpha, dualAlpha, materialAlpha)+materialAlpha*effectBlendFactor(
					raster->dualDestinationBlend, dualAlpha, materialAlpha, dualAlpha, materialAlpha);
				sourceAlpha = SP_MAX(0.0f, SP_MIN(1.0f, sourceAlpha));
			}
			//- rouz edit (ChatGPT)
			// Apply librw's active alpha function and reference before stencil pass operations
			//+ rouz edit (ChatGPT)
			if(raster->alphaTest.enabled && !raster->alphaTest.gsEmulation){
				const float alphaReference = raster->alphaTest.reference*(1.f/255.f);
				if((raster->alphaTest.function == SP_ALPHA_GREATEREQUAL && sourceAlpha < alphaReference) ||
				   (raster->alphaTest.function == SP_ALPHA_LESS && sourceAlpha >= alphaReference))
					continue;
			}
			//- rouz edit (ChatGPT)
			// Preserve binary cutouts for opaque materials and blend fractional alpha
			if(raster->alphaBlend){
				if(sourceAlpha <= 0.0f)
					continue;
			}else if(textured ? (unsigned)shaded.alpha*texel.alpha < 128u*255u : shaded.alpha < 128)
				continue;
			// Apply stencil and depth tests after alpha rejection for masked fragments
			//+ rouz edit (ChatGPT)
			if(lateDepthStencil){
				if(raster->stencil.enabled && !stencilTestPasses(&raster->stencil, SoftwarePolygons_stencils[index])){
					applyStencilOperation(&raster->stencil, index, raster->stencil.fail);
					continue;
				}
				if(!(invz > SoftwarePolygons_depths[index])){
					applyStencilOperation(&raster->stencil, index, raster->stencil.depthFail);
					continue;
				}
			}
			//- rouz edit (ChatGPT)
			// Commit the stencil pass after the fragment survives the material alpha test
			applyStencilOperation(&raster->stencil, index, raster->stencil.pass);
			// Apply perspective corrected prelight and the material color
			//+ rouz edit (ChatGPT)
			// Combine prelight, ambient, and interpolated world lights like librw's vertex shader
			const float baseRed = prelit ? roz*z*(1.f/255.f) : 0.0f;
			const float baseGreen = prelit ? goz*z*(1.f/255.f) : 0.0f;
			const float baseBlue = prelit ? boz*z*(1.f/255.f) : 0.0f;
			const float litRed = SP_MAX(0.0f, SP_MIN(1.0f,
				baseRed+raster->ambientRed+lightRoz*z*raster->surfaceDiffuse+rimRedoz*z));
			const float litGreen = SP_MAX(0.0f, SP_MIN(1.0f,
				baseGreen+raster->ambientGreen+lightGoz*z*raster->surfaceDiffuse+rimGreenoz*z));
			const float litBlue = SP_MAX(0.0f, SP_MIN(1.0f,
				baseBlue+raster->ambientBlue+lightBoz*z*raster->surfaceDiffuse+rimBlueoz*z));
			shaded.red = (uint8_t)(raster->color.red*litRed);
			shaded.green = (uint8_t)(raster->color.green*litGreen);
			shaded.blue = (uint8_t)(raster->color.blue*litBlue);
			//- rouz edit (ChatGPT)
			// Modulate RGB only for texels that passed the alpha test.
			if(textured){
				shaded.red = (uint8_t)((unsigned)shaded.red*texel.red/255);
				shaded.green = (uint8_t)((unsigned)shaded.green*texel.green/255);
				shaded.blue = (uint8_t)((unsigned)shaded.blue*texel.blue/255);
			}
			// Apply the second MatFX texture as either a lightmap or a blend pass
			//+ rouz edit (ChatGPT)
			if(raster->dualSampler && raster->dualCoefficient != 0.0f){
				if(raster->dualLightmap){
					const float lightmap[3] = { dualTexel.red*(1.f/255.f), dualTexel.green*(1.f/255.f),
						dualTexel.blue*(1.f/255.f) };
					uint8_t *channels[3] = { &shaded.red, &shaded.green, &shaded.blue };
					for(int channel = 0; channel < 3; channel++){
						const float multiplier = 1.0f+raster->dualCoefficient*(lightmap[channel]-1.0f);
						*channels[channel] = (uint8_t)(255.0f*SP_MAX(0.0f,
							SP_MIN(1.0f, (*channels[channel]*(1.f/255.f))*multiplier)));
					}
				}else{
					// Blend the generic secondary texture with the base material
					const float dualAlpha = dualTexel.alpha*(1.f/255.f);
					const uint8_t dualChannels[3] = { dualTexel.red, dualTexel.green, dualTexel.blue };
					uint8_t *channels[3] = { &shaded.red, &shaded.green, &shaded.blue };
					// Apply the MatFX blend factors to each shaded color channel
					for(int channel = 0; channel < 3; channel++){
						const float sourceColor = dualChannels[channel]*(1.f/255.f);
						const float destinationColor = *channels[channel]*(1.f/255.f);
						const float blended = sourceColor*effectBlendFactor(raster->dualSourceBlend,
							sourceColor, destinationColor, dualAlpha, materialAlpha)+destinationColor*
							effectBlendFactor(raster->dualDestinationBlend, sourceColor,
							destinationColor, dualAlpha, materialAlpha);
						*channels[channel] = (uint8_t)(255.0f*SP_MAX(0.0f,
							SP_MIN(1.0f, blended)));
					}
				}
			}
			//- rouz edit (ChatGPT)
			// Mix the base vehicle paint with the reflected environment at the shader's Fresnel weight
			//+ rouz edit (ChatGPT)
			if(raster->vehicle && vehicleEnvSampler){
				const float reflectionBase = vehicleReflectBaseoz*z;
				const float reflectionAmount = ((1.0f-raster->vehicleFresnel)*reflectionBase+
					raster->vehicleFresnel)*raster->vehicleShininess;
				shaded.red = (uint8_t)SP_MAX(0.0f, SP_MIN(255.0f,
					shaded.red+(vehicleEnvTexel.red-shaded.red)*reflectionAmount));
				shaded.green = (uint8_t)SP_MAX(0.0f, SP_MIN(255.0f,
					shaded.green+(vehicleEnvTexel.green-shaded.green)*reflectionAmount));
				shaded.blue = (uint8_t)SP_MAX(0.0f, SP_MIN(255.0f,
					shaded.blue+(vehicleEnvTexel.blue-shaded.blue)*reflectionAmount));
			}
			//- rouz edit (ChatGPT)
			// Apply camera fog after texture and prelight modulation
			//+ rouz edit (ChatGPT)
			if(raster->fog.enabled)
				applyFogRGBA(&shaded, z, &raster->fog);
			//- rouz edit (ChatGPT)
			// Match the Neo vehicle shader's premultiplied base and fogged specular output
			//+ rouz edit (ChatGPT)
			if(raster->vehicle){
				float fogVisibility = 1.0f;
				if(raster->fog.enabled && raster->fog.range != 0.0f &&
				   isfinite(raster->fog.range) && isfinite(z))
					fogVisibility = SP_MAX(0.0f, SP_MIN(1.0f,
						(z-raster->fog.end)*raster->fog.range));
				const float specularScale = raster->vehicleSpecularity*raster->vehicleLightStrength*
					fogVisibility*255.0f;
				shaded.red = (uint8_t)SP_MAX(0.0f, SP_MIN(255.0f,
					shaded.red*sourceAlpha+vehicleSpecRedoz*z*specularScale));
				shaded.green = (uint8_t)SP_MAX(0.0f, SP_MIN(255.0f,
					shaded.green*sourceAlpha+vehicleSpecGreenz*z*specularScale));
				shaded.blue = (uint8_t)SP_MAX(0.0f, SP_MIN(255.0f,
					shaded.blue*sourceAlpha+vehicleSpecBlueoz*z*specularScale));
			}
			//- rouz edit (ChatGPT)
			//+ rouz edit (ChatGPT)
			// Blend a MatFX environment pass over its base material and destination
			if(raster->environment){
				float fogVisibility = 1.0f;
				//+ rouz edit (ChatGPT)
				if(raster->fog.enabled && raster->fog.range != 0.0f &&
				   isfinite(raster->fog.range) && isfinite(z))
					fogVisibility = SP_MAX(0.0f, SP_MIN(1.0f,
						(z-raster->fog.end)*raster->fog.range));
				//- rouz edit (ChatGPT)
				const float framebufferAlpha = raster->envFramebufferAlpha ? sourceAlpha : 1.0f;
				const float envFactor = raster->envCoefficient*framebufferAlpha*fogVisibility;
				RwRGBA *destination = &SoftwarePolygons_pixels[index];
				uint8_t *channels[3] = { &destination->red, &destination->green, &destination->blue };
				const uint8_t sourceChannels[3] = { shaded.red, shaded.green, shaded.blue };
				const uint8_t environmentChannels[3] = { raster->envColor.red,
					raster->envColor.green, raster->envColor.blue };
				const uint8_t environmentTexels[3] = { envTexel.red, envTexel.green, envTexel.blue };
				const uint8_t lightChannels[3] = { (uint8_t)(255.0f*(raster->envApplyLight ? litRed : 1.0f)),
					(uint8_t)(255.0f*(raster->envApplyLight ? litGreen : 1.0f)),
					(uint8_t)(255.0f*(raster->envApplyLight ? litBlue : 1.0f)) };
				for(int channel = 0; channel < 3; channel++){
					const float sourceColor = sourceChannels[channel]*(1.f/255.f);
					const float destinationColor = *channels[channel]*(1.f/255.f);
					const float envColor = (environmentChannels[channel]*(1.f/255.f))*
						(environmentTexels[channel]*(1.f/255.f));
					const float envComponent = envColor*(lightChannels[channel]*(1.f/255.f))*envFactor;
					const float blended = sourceColor*sourceAlpha+envComponent+
						(raster->alphaBlend ? destinationColor*(1.0f-sourceAlpha) : 0.0f);
					*channels[channel] = (uint8_t)(255.0f*SP_MAX(0.0f, SP_MIN(1.0f, blended)));
				}
			}else if(raster->alphaBlend){
				// Blend transparent materials over the existing framebuffer color
				RwRGBA *destination = &SoftwarePolygons_pixels[index];
				uint8_t *channels[3] = { &destination->red, &destination->green, &destination->blue };
				const uint8_t sourceChannels[3] = { shaded.red, shaded.green, shaded.blue };
				for(int channel = 0; channel < 3; channel++){
					const float sourceColor = sourceChannels[channel]*(1.f/255.f);
					const float destinationColor = *channels[channel]*(1.f/255.f);
					const float blended = sourceColor*effectBlendFactor(raster->sourceBlend, sourceColor, destinationColor, sourceAlpha, 1.0f)+
						destinationColor*effectBlendFactor(raster->destinationBlend, sourceColor, destinationColor, sourceAlpha, 1.0f);
					*channels[channel] = (uint8_t)(255.0f*SP_MAX(0.0f, SP_MIN(1.0f, blended)));
				}
			}else
				SoftwarePolygons_pixels[index] = shaded;
			// Add the Neo wet-road highlight after the base surface has passed depth testing
			//+ rouz edit (ChatGPT)
			if(glossSampler){
				const float glossZ = glossLightZoz*z;
				const float glossZ2 = glossZ*glossZ;
				float glossAmount = glossZ2*glossZ2*glossZ2*glossZ2*raster->glossMultiplier;
				if(raster->fog.enabled && raster->fog.range != 0.0f &&
				   isfinite(raster->fog.range) && isfinite(z))
					glossAmount *= SP_MAX(0.0f, SP_MIN(1.0f,
						(z-raster->fog.end)*raster->fog.range));
				if(isfinite(glossAmount) && glossAmount != 0.0f){
					RwRGBA *destination = &SoftwarePolygons_pixels[index];
					destination->red = (uint8_t)SP_MAX(0.0f, SP_MIN(255.0f,
						destination->red+glossTexel.red*glossAmount));
					destination->green = (uint8_t)SP_MAX(0.0f, SP_MIN(255.0f,
						destination->green+glossTexel.green*glossAmount));
					destination->blue = (uint8_t)SP_MAX(0.0f, SP_MIN(255.0f,
						destination->blue+glossTexel.blue*glossAmount));
				}
			}
			//- rouz edit (ChatGPT)
			//- rouz edit (ChatGPT)
			// Keep the GS low-alpha pass from replacing the depth written by solid texels
			//+ rouz edit (ChatGPT)
			if(raster->depthWrite && (!raster->alphaTest.gsEmulation ||
			   sourceAlpha >= raster->alphaTest.gsReference*(1.f/255.f)))
				SoftwarePolygons_depths[index] = invz;
			//- rouz edit (ChatGPT)
			SoftwarePolygons_pixels[index].alpha = 255;
			coveredCount++;
			if(textured || raster->dualSampler || raster->glossSampler)
				texturedCount++;
		}
		rectW0 += raster->w0dy;
		rectW1 += raster->w1dy;
		rowInvz += raster->inverseDepth.dy;
		rowUoz += raster->uOverZ.dy;
		rowVoz += raster->vOverZ.dy;
		rowDualUoz += raster->dualUOverZ.dy;
		rowDualVoz += raster->dualVOverZ.dy;
		rowGlossLightZoz += raster->glossLightZOverZ.dy;
		rowRimRedoz += raster->rimRedOverZ.dy;
		rowRimGreenoz += raster->rimGreenOverZ.dy;
		rowRimBlueoz += raster->rimBlueOverZ.dy;
		// Advance Neo vehicle reflection and specular planes with the other perspective attributes
		//+ rouz edit (ChatGPT)
		rowVehicleEnvUoz += raster->vehicleEnvUOverZ.dy;
		rowVehicleEnvVoz += raster->vehicleEnvVOverZ.dy;
		rowVehicleReflectBaseoz += raster->vehicleReflectBaseOverZ.dy;
		rowVehicleSpecRedoz += raster->vehicleSpecRedOverZ.dy;
		rowVehicleSpecGreenz += raster->vehicleSpecGreenOverZ.dy;
		rowVehicleSpecBlueoz += raster->vehicleSpecBlueOverZ.dy;
		//- rouz edit (ChatGPT)
		rowRoz += raster->redOverZ.dy;
		rowGoz += raster->greenOverZ.dy;
		rowBoz += raster->blueOverZ.dy;
		rowAoz += raster->alphaOverZ.dy;
		rowLightRoz += raster->lightRedOverZ.dy;
		rowLightGoz += raster->lightGreenOverZ.dy;
		rowLightBoz += raster->lightBlueOverZ.dy;
	}
	// Accumulate diagnostic counters after the rectangle is finished
	raster->coveredCount += coveredCount;
	raster->texturedCount += texturedCount;
}

static SOFTWARE_POLYGONS_INLINE void shadeRectSimpleOpaque(TriangleRaster *raster,
	int rectLeft, int rectTop, int rectRight, int rectBottom, int fullCoverage)
{
	// Advance coverage, depth, prelight, and nearest texture coordinates for opaque triangles
	const float offsetX = (float)(rectLeft-raster->left);
	const float offsetY = (float)(rectTop-raster->top);
	float rowW0 = raster->rowW0+raster->w0dx*offsetX+raster->w0dy*offsetY;
	float rowW1 = raster->rowW1+raster->w1dx*offsetX+raster->w1dy*offsetY;
	float rowInvz = pixelPlaneAt(&raster->inverseDepth, offsetX, offsetY);
	float rowRed = pixelPlaneAt(&raster->redOverZ, offsetX, offsetY);
	float rowGreen = pixelPlaneAt(&raster->greenOverZ, offsetX, offsetY);
	float rowBlue = pixelPlaneAt(&raster->blueOverZ, offsetX, offsetY);
	//+ rouz edit (ChatGPT)
	// Keep perspective-correct UVs for the nearest textured path
	const SpTextureSampler *textureSampler = raster->sampler;
	const bool nearestTexture = raster->textured && !textureSampler->solidColor;
	// Select one nearest mip level for the current block before shading pixels
	//+ rouz edit (ChatGPT)
	SpTextureSampler selectedMipSampler = {0};
	if(nearestTexture && textureSampler->mipmapped && textureSampler->mipLevelCount > 0){
		// Select the same nearest level with squared footprint thresholds
		//+ rouz edit (ChatGPT)
		const int level = estimateNearestMipLevel(raster, textureSampler,
			rectLeft, rectTop, rectRight, rectBottom);
		//- rouz edit (ChatGPT)
		selectedMipSampler = *textureSampler;
		if(level > 0){
			const SpCachedMipLevel *mip = &textureSampler->mipLevels[level-1];
			selectedMipSampler.pixels = mip->pixels;
			selectedMipSampler.width = mip->width;
			selectedMipSampler.height = mip->height;
			selectedMipSampler.stride = mip->stride;
		}
		selectedMipSampler.mipmapped = false;
		textureSampler = &selectedMipSampler;
	}
	//- rouz edit (ChatGPT)
	const bool nearestWrap = nearestTexture && textureSampler->wrap;
	// Keep common wrapped texture dimensions and storage outside the pixel loop
	//+ rouz edit (ChatGPT)
	const int texWidth = nearestWrap ? textureSampler->width : 0;
	const int texHeight = nearestWrap ? textureSampler->height : 0;
	const int texStride = nearestWrap ? textureSampler->stride : 0;
	const bool texTopDown = nearestWrap && textureSampler->topDown;
	const uint8_t *texturePixels = nearestWrap ? textureSampler->pixels : NULL;
	//- rouz edit (ChatGPT)
	float rowUoz = nearestTexture ? pixelPlaneAt(&raster->uOverZ, offsetX, offsetY) : 0.0f;
	float rowVoz = nearestTexture ? pixelPlaneAt(&raster->vOverZ, offsetX, offsetY) : 0.0f;
	//- rouz edit (ChatGPT)
	unsigned int covered = 0;
	for(int y = rectTop; y <= rectBottom; y++){
		float w0 = rowW0, w1 = rowW1, invz = rowInvz;
		float red = rowRed, green = rowGreen, blue = rowBlue;
		//+ rouz edit (ChatGPT)
		// Start texture coordinates at the current row
		float uoz = rowUoz, voz = rowVoz;
		//- rouz edit (ChatGPT)
		for(int x = rectLeft; x <= rectRight; x++){
			if((fullCoverage || (w0 >= 0.0f && w1 >= 0.0f && 1.0f-w0-w1 >= 0.0f)) &&
			   invz > SoftwarePolygons_depths[(size_t)y*SoftwarePolygons_width+x]){
				//+ rouz edit (ChatGPT)
				// Fetch the nearest texel before writing colour or depth
				const float z = (raster->prelit || nearestTexture) ? 1.0f/invz : 0.0f;
				RwRGBA texel = { 255, 255, 255, 255 };
				bool haveTexel = true;
				// Read ordinary wrapped textures directly without general sampler dispatch
				//+ rouz edit (ChatGPT)
				if(nearestWrap){
					float texU = uoz*z, texV = 1.0f-voz*z;
					if(isfinite(texU) && isfinite(texV)){
						// Skip wrapping arithmetic for coordinates already in the first period
						//+ rouz edit (ChatGPT)
						if(texU < 0.0f || texU >= 1.0f)
							texU -= floorf(texU);
						if(texV < 0.0f || texV >= 1.0f)
							texV -= floorf(texV);
						const int texX = SP_MIN(texWidth-1, (int)(texU*texWidth));
						int texY = SP_MIN(texHeight-1, (int)(texV*texHeight));
						if(texTopDown)
							texY = texHeight-1-texY;
						const uint8_t *source = texturePixels+(size_t)texY*texStride+(size_t)texX*4;
						//- rouz edit (ChatGPT)
						texel = (RwRGBA){ source[0], source[1], source[2], source[3] };
					}else
						haveTexel = false;
				}else if(nearestTexture)
					haveTexel = sp_sampleTexture(textureSampler, uoz*z, voz*z, &texel);
				else if(raster->textured)
					texel = (RwRGBA){ 128, 128, 128, 255 };
				//- rouz edit (ChatGPT)
				// Shade only pixels with a valid nearest texel
				if(haveTexel){
				//- rouz edit (ChatGPT)
					const float lightRed = SP_MAX(0.0f, SP_MIN(1.0f,
					(raster->prelit ? red*z*(1.0f/255.0f) : 0.0f)+raster->ambientRed));
					const float lightGreen = SP_MAX(0.0f, SP_MIN(1.0f,
					(raster->prelit ? green*z*(1.0f/255.0f) : 0.0f)+raster->ambientGreen));
					const float lightBlue = SP_MAX(0.0f, SP_MIN(1.0f,
					(raster->prelit ? blue*z*(1.0f/255.0f) : 0.0f)+raster->ambientBlue));
					const size_t index = (size_t)y*SoftwarePolygons_width+x;
					// Apply the same byte rounding as the ordinary material path
					//+ rouz edit (ChatGPT)
					uint8_t shadedRed = (uint8_t)(raster->color.red*lightRed);
					uint8_t shadedGreen = (uint8_t)(raster->color.green*lightGreen);
					uint8_t shadedBlue = (uint8_t)(raster->color.blue*lightBlue);
					if(raster->textured){
						// Modulate each channel by its sampled texel
						//+ rouz edit (ChatGPT)
						shadedRed = (uint8_t)((unsigned)shadedRed*texel.red/255);
						shadedGreen = (uint8_t)((unsigned)shadedGreen*texel.green/255);
						shadedBlue = (uint8_t)((unsigned)shadedBlue*texel.blue/255);
						//- rouz edit (ChatGPT)
					}
					SoftwarePolygons_pixels[index] = (RwRGBA){ shadedRed, shadedGreen, shadedBlue, 255 };
					//- rouz edit (ChatGPT)
					SoftwarePolygons_depths[index] = invz;
					covered++;
				//+ rouz edit (ChatGPT)
				// Leave border-addressed pixels untouched when no texel exists
				}
				//- rouz edit (ChatGPT)
			}
			w0 += raster->w0dx;
			w1 += raster->w1dx;
			invz += raster->inverseDepth.dx;
			red += raster->redOverZ.dx;
			green += raster->greenOverZ.dx;
			blue += raster->blueOverZ.dx;
			//+ rouz edit (ChatGPT)
			// Advance perspective texture coordinates with the pixel
			uoz += raster->uOverZ.dx;
			voz += raster->vOverZ.dx;
			//- rouz edit (ChatGPT)
		}
		rowW0 += raster->w0dy;
		rowW1 += raster->w1dy;
		rowInvz += raster->inverseDepth.dy;
		rowRed += raster->redOverZ.dy;
		rowGreen += raster->greenOverZ.dy;
		rowBlue += raster->blueOverZ.dy;
		//+ rouz edit (ChatGPT)
		// Advance texture coordinates with the next row
		rowUoz += raster->uOverZ.dy;
		rowVoz += raster->vOverZ.dy;
		//- rouz edit (ChatGPT)
	}
	raster->coveredCount += covered;
	if(raster->textured)
		raster->texturedCount += covered;
}

static void shadeRectSimpleOpaquePartial(TriangleRaster *raster, int left, int top, int right, int bottom)
{
	// Shade partially covered blocks with edge tests
	shadeRectSimpleOpaque(raster, left, top, right, bottom, 0);
}

static void shadeRectSimpleOpaqueFull(TriangleRaster *raster, int left, int top, int right, int bottom)
{
	// Shade fully covered blocks without edge tests
	shadeRectSimpleOpaque(raster, left, top, right, bottom, 1);
}

#undef SOFTWARE_POLYGONS_INLINE

// Fixed flags let each ordinary C-style function keep only the work it needs.
static void shadeRectFlatPartial(TriangleRaster *raster, int left, int top, int right, int bottom)
{
	shadeRect(raster, left, top, right, bottom, 0, 0, 0);
}

static void shadeRectPrelitPartial(TriangleRaster *raster, int left, int top, int right, int bottom)
{
	shadeRect(raster, left, top, right, bottom, 0, 1, 0);
}

static void shadeRectTexturedPartial(TriangleRaster *raster, int left, int top, int right, int bottom)
{
	shadeRect(raster, left, top, right, bottom, 1, 0, 0);
}

static void shadeRectTexturedPrelitPartial(TriangleRaster *raster, int left, int top, int right, int bottom)
{
	shadeRect(raster, left, top, right, bottom, 1, 1, 0);
}

static void shadeRectFlatFull(TriangleRaster *raster, int left, int top, int right, int bottom)
{
	shadeRect(raster, left, top, right, bottom, 0, 0, 1);
}

static void shadeRectPrelitFull(TriangleRaster *raster, int left, int top, int right, int bottom)
{
	shadeRect(raster, left, top, right, bottom, 0, 1, 1);
}

static void shadeRectTexturedFull(TriangleRaster *raster, int left, int top, int right, int bottom)
{
	shadeRect(raster, left, top, right, bottom, 1, 0, 1);
}

static void shadeRectTexturedPrelitFull(TriangleRaster *raster, int left, int top, int right, int bottom)
{
	shadeRect(raster, left, top, right, bottom, 1, 1, 1);
}

void SoftwarePolygons_drawTriangle(const SpScreenVertex *a, const SpScreenVertex *b, const SpScreenVertex *c,
	const RwRGBA *color, bool hasVertexColors, const RwRGBAReal *ambient,
	float surfaceAmbient, float surfaceDiffuse, bool dynamicLighting, bool rimlight, bool vehicleAtomic,
	RwTexture *source, const SpCachedTexture *cached, const SpEnvironmentState *environment,
	const SpDualTextureState *dualTexture, const SpGlossState *gloss, const SpVehicleState *vehicle,
	uint32_t cullMode,
	const SpFogState *fog, const SpStencilState *stencil, const SpAlphaTestState *alphaTest,
	bool vertexAlphaEnabled,
	bool depthWrite, uint32_t sourceBlend, uint32_t destinationBlend, float alphaMultiplier)
{
	// Read the material sampling mode once for every sampler of this triangle
	const int materialTextureSamplingMode = SoftwarePolygons_Get(SOFTPOLY_materialTextureSamplingMode);
	// Reject invalid projected coordinates and degenerate triangles
	if(!isfinite(a->x) || !isfinite(a->y) || !isfinite(b->x) || !isfinite(b->y) ||
	   !isfinite(c->x) || !isfinite(c->y) || !isfinite(a->z) ||
	   !isfinite(b->z) || !isfinite(c->z)){
		SoftwarePolygons_framebuffer.nonFiniteTriangles++;
		return;
	}
	const float area = sp_edge(a, b, c->x, c->y);
	if(!isfinite(area) || fabsf(area) < 0.001f){
		SoftwarePolygons_framebuffer.degenerateTriangles++;
		return;
	}
	// Cull faces with the same winding as RenderWare's OpenGL state
	//+ rouz edit (ChatGPT)
	if((cullMode == SP_CULL_BACK && area < 0.0f) ||
	   (cullMode == SP_CULL_FRONT && area > 0.0f)){
		SoftwarePolygons_framebuffer.culledTriangles++;
		return;
	}
	//- rouz edit (ChatGPT)
	// Clamp the triangle's bounding box to the framebuffer
	const float minX = SP_MIN(a->x, SP_MIN(b->x, c->x));
	const float maxX = SP_MAX(a->x, SP_MAX(b->x, c->x));
	const float minY = SP_MIN(a->y, SP_MIN(b->y, c->y));
	const float maxY = SP_MAX(a->y, SP_MAX(b->y, c->y));
	if(maxX < 0.0f || minX >= SoftwarePolygons_width || maxY < 0.0f || minY >= SoftwarePolygons_height){
		SoftwarePolygons_framebuffer.offscreenTriangles++;
		return;
	}
	const int left = (int)floorf(SP_MAX(0.0f, minX));
	const int right = (int)ceilf(SP_MIN((float)(SoftwarePolygons_width-1), maxX));
	const int top = (int)floorf(SP_MAX(0.0f, minY));
	const int bottom = (int)ceilf(SP_MIN((float)(SoftwarePolygons_height-1), maxY));

	// Prepare edge steps, perspective planes, and constant triangle shading
	TriangleRaster raster = {0};
	raster.left = left;
	raster.top = top;
	raster.textured = cached != NULL;
	raster.prelit = hasVertexColors;
	raster.color = *color;
	raster.flatShaded = *color;
	raster.fog = *fog;
	raster.stencil = *stencil;
	raster.alphaTest = *alphaTest;
	raster.sourceBlend = sourceBlend;
	raster.destinationBlend = destinationBlend;
		raster.alphaMultiplier = alphaMultiplier;
		raster.depthWrite = depthWrite;
		raster.dynamicLighting = dynamicLighting;
		raster.rimlight = rimlight;
		raster.vehicle = vehicleAtomic && vehicle->enabled;
		// Set reflection properties for materials that have a decoded environment map
		//+ rouz edit (ChatGPT)
		raster.environment = !raster.vehicle && environment->cached && environment->coefficient != 0.0f;
		raster.envColor = environment->color;
	raster.envCoefficient = environment->coefficient;
	raster.envFramebufferAlpha = environment->framebufferAlpha;
	raster.envApplyLight = environment->applyLight;
	raster.bumpCoefficient = environment->bumpCoefficient;
	//- rouz edit (ChatGPT)
		// Carry a decoded second texture into the world lightmap fragment path
		//+ rouz edit (ChatGPT)
		raster.dualCoefficient = dualTexture->coefficient;
		raster.dualSourceBlend = dualTexture->sourceBlend;
		raster.dualDestinationBlend = dualTexture->destinationBlend;
		raster.dualLightmap = dualTexture->lightmap;
		//- rouz edit (ChatGPT)
		// Keep the optional wet-road gloss pass attached to the base triangle
		//+ rouz edit (ChatGPT)
		raster.gloss = gloss->cached && isfinite(gloss->multiplier) && gloss->multiplier != 0.0f;
		raster.glossMultiplier = gloss->multiplier;
		//- rouz edit (ChatGPT)
		// Scale vehicle lighting and capture its per-material reflection controls
		//+ rouz edit (ChatGPT)
		raster.vehicleFresnel = vehicle->fresnel;
		raster.vehicleShininess = vehicle->shininess;
		raster.vehicleSpecularity = vehicle->specularity;
		raster.vehicleLightStrength = vehicle->lightStrength;
		//- rouz edit (ChatGPT)
		// Include transparency from the active secondary sampler in this triangle
		//+ rouz edit (ChatGPT)
		raster.alphaBlend = SoftwarePolygons_triangleUsesAlpha(a, b, c, color, hasVertexColors,
			cached, dualTexture->coefficient != 0.0f ? dualTexture->cached : NULL,
			vertexAlphaEnabled, alphaMultiplier);
		//- rouz edit (ChatGPT)
	raster.ambientRed = ambient->red*surfaceAmbient*(raster.vehicle ? raster.vehicleLightStrength : 1.0f);
	raster.ambientGreen = ambient->green*surfaceAmbient*(raster.vehicle ? raster.vehicleLightStrength : 1.0f);
	raster.ambientBlue = ambient->blue*surfaceAmbient*(raster.vehicle ? raster.vehicleLightStrength : 1.0f);
	raster.surfaceDiffuse = surfaceDiffuse*(raster.vehicle ? raster.vehicleLightStrength : 1.0f);
	const float inverseArea = 1.0f/area;
	raster.rowW0 = sp_edge(b, c, left+0.5f, top+0.5f)*inverseArea;
	raster.rowW1 = sp_edge(c, a, left+0.5f, top+0.5f)*inverseArea;
	raster.w0dx = (c->y-b->y)*inverseArea;
	raster.w0dy = (b->x-c->x)*inverseArea;
	raster.w1dx = (a->y-c->y)*inverseArea;
	raster.w1dy = (c->x-a->x)*inverseArea;
	const float az = 1.0f/a->z, bz = 1.0f/b->z, cz = 1.0f/c->z;
	raster.inverseDepth = makePixelPlane(&raster, az, bz, cz);
	SpTextureSampler sampler = {0};
	if(raster.textured){
		SoftwarePolygons_initTextureSampler(&sampler, source, cached);
		sp_applyTextureSamplingMode(&sampler, materialTextureSamplingMode);
		raster.sampler = &sampler;
		// Solid-colour sampling never uses texture coordinates
		//+ rouz edit (ChatGPT)
		if(!sampler.solidColor){
			raster.uOverZ = makePixelPlane(&raster, a->u*az, b->u*bz, c->u*cz);
			raster.vOverZ = makePixelPlane(&raster, a->v*az, b->v*bz, c->v*cz);
		}
		//- rouz edit (ChatGPT)
	}
	//+ rouz edit (ChatGPT)
	// Preserve perspective-correct coordinates when bump or gloss has no base texture
	if(materialTextureSamplingMode != SOFTPOLY_TEXTURE_SAMPLING_SOLID_COLOR && !raster.textured && ((environment->bumpCached && isfinite(environment->bumpCoefficient) &&
	   environment->bumpCoefficient != 0.0f) || raster.gloss)){
		raster.uOverZ = makePixelPlane(&raster, a->u*az, b->u*bz, c->u*cz);
		raster.vOverZ = makePixelPlane(&raster, a->v*az, b->v*bz, c->v*cz);
	}
	//- rouz edit (ChatGPT)
	//+ rouz edit (ChatGPT)
	// Resolve a second perspective-correct sampler for the material environment map
	SpTextureSampler envSampler = {0};
	if(raster.environment){
		SoftwarePolygons_initTextureSampler(&envSampler, environment->source, environment->cached);
		sp_applyTextureSamplingMode(&envSampler, materialTextureSamplingMode);
		raster.envSampler = &envSampler;
		raster.envUOverZ = makePixelPlane(&raster, a->u2*az, b->u2*bz, c->u2*cz);
		raster.envVOverZ = makePixelPlane(&raster, a->v2*az, b->v2*bz, c->v2*cz);
	}
	//+ rouz edit (ChatGPT)
	// Resolve the bump sampler for standalone and environment-mapped bump effects
	SpTextureSampler bumpSampler = {0};
	if(environment->bumpCached &&
	   isfinite(environment->bumpCoefficient) && environment->bumpCoefficient != 0.0f){
		SoftwarePolygons_initTextureSampler(&bumpSampler, environment->bumpSource, environment->bumpCached);
		sp_applyTextureSamplingMode(&bumpSampler, materialTextureSamplingMode);
		raster.bumpSampler = &bumpSampler;
	}
	//- rouz edit (ChatGPT)
	//- rouz edit (ChatGPT)
	// Configure perspective interpolation for the optional second material UV set
	//+ rouz edit (ChatGPT)
	SpTextureSampler dualSampler = {0};
	if(dualTexture->cached && dualTexture->coefficient != 0.0f){
		SoftwarePolygons_initTextureSampler(&dualSampler, dualTexture->source, dualTexture->cached);
		sp_applyTextureSamplingMode(&dualSampler, materialTextureSamplingMode);
		raster.dualSampler = &dualSampler;
		raster.dualUOverZ = makePixelPlane(&raster, a->dualU*az, b->dualU*bz, c->dualU*cz);
		raster.dualVOverZ = makePixelPlane(&raster, a->dualV*az, b->dualV*bz, c->dualV*cz);
	}
	//- rouz edit (ChatGPT)
	// Prepare the cached wet-road gloss texture with its own filter settings
	//+ rouz edit (ChatGPT)
	SpTextureSampler glossSampler = {0};
	if(raster.gloss){
		SoftwarePolygons_initTextureSampler(&glossSampler, gloss->source, gloss->cached);
		sp_applyTextureSamplingMode(&glossSampler, materialTextureSamplingMode);
		raster.glossSampler = &glossSampler;
	}
	//- rouz edit (ChatGPT)
	// Prepare the vehicle's reflected environment texture and UV planes
	//+ rouz edit (ChatGPT)
	SpTextureSampler vehicleEnvSampler = {0};
	if(raster.vehicle && vehicle->environmentCached && vehicle->environmentSource){
		SoftwarePolygons_initTextureSampler(&vehicleEnvSampler, vehicle->environmentSource, vehicle->environmentCached);
		sp_applyTextureSamplingMode(&vehicleEnvSampler, materialTextureSamplingMode);
		raster.vehicleEnvSampler = &vehicleEnvSampler;
	}
	//- rouz edit (ChatGPT)
	if(raster.prelit){
		raster.redOverZ = makePixelPlane(&raster, a->color.red*az, b->color.red*bz, c->color.red*cz);
		raster.greenOverZ = makePixelPlane(&raster, a->color.green*az, b->color.green*bz, c->color.green*cz);
		raster.blueOverZ = makePixelPlane(&raster, a->color.blue*az, b->color.blue*bz, c->color.blue*cz);
		raster.alphaOverZ = makePixelPlane(&raster, a->color.alpha*az, b->color.alpha*bz, c->color.alpha*cz);
	}else{
		raster.alphaOverZ = makePixelPlane(&raster, 255.0f*az, 255.0f*bz, 255.0f*cz);
	}
	// Build optional lighting planes only for enabled shader passes
	//+ rouz edit (ChatGPT)
	if(raster.dynamicLighting){
		raster.lightRedOverZ = makePixelPlane(&raster, a->lightRed*az, b->lightRed*bz, c->lightRed*cz);
		raster.lightGreenOverZ = makePixelPlane(&raster, a->lightGreen*az, b->lightGreen*bz, c->lightGreen*cz);
		raster.lightBlueOverZ = makePixelPlane(&raster, a->lightBlue*az, b->lightBlue*bz, c->lightBlue*cz);
	}
	//- rouz edit (ChatGPT)
	// Interpolate the wet-road highlight direction with the same perspective correction
	//+ rouz edit (ChatGPT)
	if(raster.gloss)
		raster.glossLightZOverZ = makePixelPlane(&raster,
			a->glossLightZ*az, b->glossLightZ*bz, c->glossLightZ*cz);
	// Carry the reflected environment coordinates and specular highlights across pixels
	//+ rouz edit (ChatGPT)
	// Build vehicle reflection and specular planes only for vehicle materials
	//+ rouz edit (ChatGPT)
	if(raster.vehicle){
		raster.vehicleEnvUOverZ = makePixelPlane(&raster, a->vehicleEnvU*az, b->vehicleEnvU*bz, c->vehicleEnvU*cz);
		raster.vehicleEnvVOverZ = makePixelPlane(&raster, a->vehicleEnvV*az, b->vehicleEnvV*bz, c->vehicleEnvV*cz);
		raster.vehicleReflectBaseOverZ = makePixelPlane(&raster,
			a->vehicleReflectBase*az, b->vehicleReflectBase*bz, c->vehicleReflectBase*cz);
		raster.vehicleSpecRedOverZ = makePixelPlane(&raster,
			a->vehicleSpecRed*az, b->vehicleSpecRed*bz, c->vehicleSpecRed*cz);
		raster.vehicleSpecGreenOverZ = makePixelPlane(&raster,
			a->vehicleSpecGreen*az, b->vehicleSpecGreen*bz, c->vehicleSpecGreen*cz);
		raster.vehicleSpecBlueOverZ = makePixelPlane(&raster,
			a->vehicleSpecBlue*az, b->vehicleSpecBlue*bz, c->vehicleSpecBlue*cz);
	}
	//- rouz edit (ChatGPT)
	//- rouz edit (ChatGPT)
	// Interpolate the ped rim-light colors from the same vertex shader inputs
	//+ rouz edit (ChatGPT)
	// Build ped rim-light planes only when the rim pass is active
	//+ rouz edit (ChatGPT)
	if(raster.rimlight){
		raster.rimRedOverZ = makePixelPlane(&raster, a->rimRed*az, b->rimRed*bz, c->rimRed*cz);
		raster.rimGreenOverZ = makePixelPlane(&raster, a->rimGreen*az, b->rimGreen*bz, c->rimGreen*cz);
		raster.rimBlueOverZ = makePixelPlane(&raster, a->rimBlue*az, b->rimBlue*bz, c->rimBlue*cz);
	}
	//- rouz edit (ChatGPT)
	//- rouz edit (ChatGPT)
	//- rouz edit (ChatGPT)

	// Select both coverage paths once per triangle, outside the pixel loop.
	typedef void (*ShadeRect)(TriangleRaster *, int, int, int, int);
	static const ShadeRect partialShaders[] = {
		shadeRectFlatPartial, shadeRectPrelitPartial,
		shadeRectTexturedPartial, shadeRectTexturedPrelitPartial
	};
	static const ShadeRect fullShaders[] = {
		shadeRectFlatFull, shadeRectPrelitFull,
		shadeRectTexturedFull, shadeRectTexturedPrelitFull
	};
	const int shaderIndex = raster.textured*2+raster.prelit;
	// Select a reduced opaque shader when only constant grey and prelight remain
	//+ rouz edit (ChatGPT)
	const bool alphaAlwaysPass = (!raster.alphaTest.gsEmulation || raster.alphaTest.gsReference < 255) &&
		(!raster.alphaTest.enabled || raster.alphaTest.gsEmulation ||
		 raster.alphaTest.function == SP_ALPHA_ALWAYS ||
		 (raster.alphaTest.function == SP_ALPHA_GREATEREQUAL && raster.alphaTest.reference < 255));
	const bool simpleOpaque = raster.depthWrite && !raster.alphaBlend && !raster.stencil.enabled &&
		alphaAlwaysPass && !raster.fog.enabled &&
		!raster.dynamicLighting && !raster.rimlight && !raster.vehicle && !raster.environment &&
		!raster.bumpSampler && !raster.dualSampler && !raster.glossSampler &&
		(!raster.textured || (raster.sampler && (raster.sampler->solidColor ||
			(!raster.sampler->linear && !raster.sampler->mipLinear && cached->opaque))));
	const ShadeRect shadePartial = simpleOpaque ? shadeRectSimpleOpaquePartial : partialShaders[shaderIndex];
	const ShadeRect shadeFull = simpleOpaque ? shadeRectSimpleOpaqueFull : fullShaders[shaderIndex];
	if(simpleOpaque)
		SoftwarePolygons_framebuffer.simpleOpaqueTriangles++;
	//- rouz edit (ChatGPT)
	// Only fully covered opaque blocks can raise a conservative depth bound
	//+ rouz edit (ChatGPT)
	const bool finiteUVs = isfinite(a->u) && isfinite(a->v) &&
		isfinite(b->u) && isfinite(b->v) && isfinite(c->u) && isfinite(c->v) &&
		fabsf(a->u) < 1000000.0f && fabsf(a->v) < 1000000.0f &&
		fabsf(b->u) < 1000000.0f && fabsf(b->v) < 1000000.0f &&
		fabsf(c->u) < 1000000.0f && fabsf(c->v) < 1000000.0f;
	const bool opaqueTile = !raster.stencil.enabled && !raster.alphaBlend && raster.depthWrite && color->alpha >= 128 &&
		(!raster.textured || (cached->opaque && finiteUVs &&
		 sampler.addressU != SP_ADDRESS_BORDER && sampler.addressV != SP_ADDRESS_BORDER));
	//- rouz edit (ChatGPT)

	// Draw small triangles directly and classify eight pixel blocks on larger ones
	if((right-left+1)*(bottom-top+1) <= 256)
		shadePartial(&raster, left, top, right, bottom);
	else{
		const int blockSize = 8;
		const float w2dx = -raster.w0dx-raster.w1dx;
		const float w2dy = -raster.w0dy-raster.w1dy;
		// Align blocks to the framebuffer so other triangles can reuse their depth bounds
		//+ rouz edit (ChatGPT)
		for(int tileTop = top & ~(blockSize-1); tileTop <= bottom; tileTop += blockSize)
			for(int tileLeft = left & ~(blockSize-1); tileLeft <= right; tileLeft += blockSize){
				const int blockLeft = SP_MAX(left, tileLeft);
				const int blockTop = SP_MAX(top, tileTop);
				const int blockRight = SP_MIN(right, tileLeft+blockSize-1);
				const int blockBottom = SP_MIN(bottom, tileTop+blockSize-1);
				const size_t tileIndex = (size_t)(tileTop/blockSize)*SoftwarePolygons_tilesAcross+tileLeft/blockSize;
				const float spanX = (float)(blockRight-blockLeft);
				const float spanY = (float)(blockBottom-blockTop);
				const float originW0 = raster.rowW0+raster.w0dx*(blockLeft-left)+raster.w0dy*(blockTop-top);
				const float originW1 = raster.rowW1+raster.w1dx*(blockLeft-left)+raster.w1dy*(blockTop-top);
				const float originW2 = 1.0f-originW0-originW1;
				const float minW0 = originW0+SP_MIN(0.0f, spanX*raster.w0dx)+SP_MIN(0.0f, spanY*raster.w0dy);
				const float minW1 = originW1+SP_MIN(0.0f, spanX*raster.w1dx)+SP_MIN(0.0f, spanY*raster.w1dy);
				const float minW2 = originW2+SP_MIN(0.0f, spanX*w2dx)+SP_MIN(0.0f, spanY*w2dy);
				const float maxW0 = originW0+SP_MAX(0.0f, spanX*raster.w0dx)+SP_MAX(0.0f, spanY*raster.w0dy);
				const float maxW1 = originW1+SP_MAX(0.0f, spanX*raster.w1dx)+SP_MAX(0.0f, spanY*raster.w1dy);
				const float maxW2 = originW2+SP_MAX(0.0f, spanX*w2dx)+SP_MAX(0.0f, spanY*w2dy);
				const float margin = 0.00001f;
				if(maxW0 < -margin || maxW1 < -margin || maxW2 < -margin)
					continue;
				const int fullCoverage = minW0 > margin && minW1 > margin && minW2 > margin;
				// Skip blocks whose nearest triangle depth is behind every stored pixel
				const float originInvz = pixelPlaneAt(&raster.inverseDepth, (float)(blockLeft-left), (float)(blockTop-top));
				const float depthX = spanX*raster.inverseDepth.dx;
				const float depthY = spanY*raster.inverseDepth.dy;
				const float depthMargin = fabsf(originInvz)*0.00001f+0.0000001f;
				const float maxInvz = originInvz+SP_MAX(0.0f, depthX)+SP_MAX(0.0f, depthY)+depthMargin;
				if(maxInvz <= SoftwarePolygons_tileDepthBounds[tileIndex]){
					SoftwarePolygons_framebuffer.tileDepthRejectedBlocks++;
					continue;
				}
				(fullCoverage ? shadeFull : shadePartial)(&raster, blockLeft, blockTop, blockRight, blockBottom);
				// Advance the lower bound only when the entire tile got an opaque depth candidate
				if(opaqueTile && fullCoverage && blockLeft == tileLeft && blockTop == tileTop &&
				   blockRight == SP_MIN(SoftwarePolygons_width-1, tileLeft+blockSize-1) &&
				   blockBottom == SP_MIN(SoftwarePolygons_height-1, tileTop+blockSize-1)){
					const float minInvz = originInvz+SP_MIN(0.0f, depthX)+SP_MIN(0.0f, depthY)-depthMargin;
					if(isfinite(minInvz) && minInvz > SoftwarePolygons_tileDepthBounds[tileIndex])
						SoftwarePolygons_tileDepthBounds[tileIndex] = minInvz;
				}
			}
		//- rouz edit (ChatGPT)
	}
	// Update framebuffer counters once after the triangle is complete
	SoftwarePolygons_framebuffer.coveredPixels += raster.coveredCount;
	if(simpleOpaque)
		SoftwarePolygons_framebuffer.simpleOpaquePixels += raster.coveredCount;
	SoftwarePolygons_framebuffer.totalCoveredPixels += raster.coveredCount;
	SoftwarePolygons_framebuffer.texturedPixels += raster.texturedCount;
}

static float effectBlendFactor(uint32_t mode, float source, float destination, float alpha,
	float destinationAlpha)
{
	// Resolve the blend factors used by shadows, skidmarks, glass, and rubbish
	switch(mode){
	case SP_BLEND_ZERO: return 0.0f;
	case SP_BLEND_ONE: return 1.0f;
	case SP_BLEND_SRCCOLOR: return source;
	case SP_BLEND_INVSRCCOLOR: return 1.0f-source;
	case SP_BLEND_SRCALPHA: return alpha;
	case SP_BLEND_INVSRCALPHA: return 1.0f-alpha;
	case SP_BLEND_DESTCOLOR: return destination;
	case SP_BLEND_INVDESTCOLOR: return 1.0f-destination;
	case SP_BLEND_DESTALPHA: return destinationAlpha;
	case SP_BLEND_INVDESTALPHA: return 1.0f-destinationAlpha;
	case SP_BLEND_SRCALPHASAT: return SP_MIN(alpha, 1.0f-destinationAlpha);
	default: return 1.0f;
	}
}

void SoftwarePolygons_drawImmediateTriangle(const SpScreenVertex *a, const SpScreenVertex *b, const SpScreenVertex *c,
	const SpTextureSampler *sampler, uint32_t sourceBlend, uint32_t destinationBlend,
	bool depthTest, bool depthWrite, uint32_t cullMode, const SpFogState *fog, const SpStencilState *stencil,
	const SpAlphaTestState *alphaTest, const SpTextureSampler *secondarySampler)
{
	// Reject invalid or offscreen effect triangles before rasterizing pixels
	const float area = sp_edge(a, b, c->x, c->y);
	if(!isfinite(area) || fabsf(area) < 0.001f)
		return;
	// Match the atomic rasterizer's front-face rule for immediate effect triangles
	//+ rouz edit (ChatGPT)
	if((cullMode == SP_CULL_BACK && area < 0.0f) ||
	   (cullMode == SP_CULL_FRONT && area > 0.0f)){
		SoftwarePolygons_framebuffer.culledTriangles++;
		return;
	}
	//- rouz edit (ChatGPT)
	const float minX = SP_MIN(a->x, SP_MIN(b->x, c->x));
	const float maxX = SP_MAX(a->x, SP_MAX(b->x, c->x));
	const float minY = SP_MIN(a->y, SP_MIN(b->y, c->y));
	const float maxY = SP_MAX(a->y, SP_MAX(b->y, c->y));
	if(!isfinite(minX) || !isfinite(maxX) || !isfinite(minY) || !isfinite(maxY) ||
	   maxX < 0.0f || minX >= SoftwarePolygons_width || maxY < 0.0f || minY >= SoftwarePolygons_height)
		return;
	const int left = (int)floorf(SP_MAX(0.0f, minX));
	const int right = (int)ceilf(SP_MIN((float)(SoftwarePolygons_width-1), maxX));
	const int top = (int)floorf(SP_MAX(0.0f, minY));
	const int bottom = (int)ceilf(SP_MIN((float)(SoftwarePolygons_height-1), maxY));
	const float inverseArea = 1.0f/area;
	const float az = 1.0f/a->z, bz = 1.0f/b->z, cz = 1.0f/c->z;
	// Keep shared screen-space layers at exactly the same depth across both triangles
	//+ rouz edit (ChatGPT)
	const bool flatDepth = a->z == b->z && b->z == c->z;
	//- rouz edit (ChatGPT)
	//+ rouz edit (ChatGPT)
	// Pick a mip level from this world or screen effect triangle's UV footprint
	SpTextureSampler mipSampler = {0};
	const SpTextureSampler *drawSampler = sampler;
	if(sampler && sampler->mipmapped && sampler->mipLevelCount > 0){
		mipSampler = *sampler;
		mipSampler.lod = estimateImmediateTextureLod(a, b, c, sampler);
		drawSampler = &mipSampler;
	}
	//- rouz edit (ChatGPT)
	// Delay depth and stencil changes until alpha-tested effects survive their texture sample
	//+ rouz edit (ChatGPT)
	const bool lateDepthStencil = alphaTest->enabled && !alphaTest->gsEmulation;
	//- rouz edit (ChatGPT)
	// Interpolate vertex color and UVs in perspective before applying blend states
	//+ rouz edit (ChatGPT)
	// Step barycentric edges across short spans and rows instead of evaluating two edge equations per pixel
	const float w0dx = (c->y-b->y)*inverseArea;
	const float w0dy = (b->x-c->x)*inverseArea;
	const float w1dx = (a->y-c->y)*inverseArea;
	const float w1dy = (c->x-a->x)*inverseArea;
	float rowW0 = sp_edge(b, c, left+0.5f, top+0.5f)*inverseArea;
	float rowW1 = sp_edge(c, a, left+0.5f, top+0.5f)*inverseArea;
	for(int y = top; y <= bottom; y++, rowW0 += w0dy, rowW1 += w1dy)
		for(int spanLeft = left; spanLeft <= right; spanLeft += 32){
			const int spanRight = SP_MIN(right, spanLeft+31);
			float w0 = rowW0+(spanLeft-left)*w0dx;
			float w1 = rowW1+(spanLeft-left)*w1dx;
			for(int x = spanLeft; x <= spanRight; x++, w0 += w0dx, w1 += w1dx){
				const float w2 = 1.0f-w0-w1;
				if(w0 < 0.0f || w1 < 0.0f || w2 < 0.0f)
					continue;
				const float invz = flatDepth ? az : w0*az+w1*bz+w2*cz;
				const size_t pixelIndex = (size_t)y*SoftwarePolygons_width+x;
				if(invz <= 0.0f)
					continue;
				// Keep early tests for effects whose alpha cannot discard a fragment
				//+ rouz edit (ChatGPT)
				if(!lateDepthStencil){
					if(stencil->enabled && !stencilTestPasses(stencil, SoftwarePolygons_stencils[pixelIndex])){
						applyStencilOperation(stencil, pixelIndex, stencil->fail);
						continue;
					}
					if(depthTest && invz < SoftwarePolygons_depths[pixelIndex]){
						applyStencilOperation(stencil, pixelIndex, stencil->depthFail);
						continue;
					}
				}
				//- rouz edit (ChatGPT)
				const float weightA = w0*az/invz;
				const float weightB = w1*bz/invz;
				const float weightC = w2*cz/invz;
				RwRGBA texel = { 255, 255, 255, 255 };
				if(drawSampler && !sp_sampleTexture(drawSampler,
				    weightA*a->u+weightB*b->u+weightC*c->u,
				    weightA*a->v+weightB*b->v+weightC*c->v, &texel))
					continue;
				//+ rouz edit (ChatGPT)
				// Combine the droplet mask with the saved scene sample before blending
				RwRGBA secondaryTexel = { 255, 255, 255, 255 };
				if(secondarySampler && !sp_sampleTextureLinear(secondarySampler,
				    weightA*a->u2+weightB*b->u2+weightC*c->u2,
				    weightA*a->v2+weightB*b->v2+weightC*c->v2, &secondaryTexel))
					continue;
				const float alpha = (weightA*a->color.alpha+weightB*b->color.alpha+weightC*c->color.alpha)*texel.alpha*secondaryTexel.alpha/(255.0f*255.0f*255.0f);
				if(alpha <= 0.0f)
					continue;
				// Apply the captured alpha test before committing stencil or color
				//+ rouz edit (ChatGPT)
				if(alphaTest->enabled && !alphaTest->gsEmulation){
					const float alphaReference = alphaTest->reference*(1.f/255.f);
					if((alphaTest->function == SP_ALPHA_GREATEREQUAL && alpha < alphaReference) ||
					   (alphaTest->function == SP_ALPHA_LESS && alpha >= alphaReference))
						continue;
				}
				// Apply late stencil and depth tests after texture alpha rejection
				//+ rouz edit (ChatGPT)
				if(lateDepthStencil){
					if(stencil->enabled && !stencilTestPasses(stencil, SoftwarePolygons_stencils[pixelIndex])){
						applyStencilOperation(stencil, pixelIndex, stencil->fail);
						continue;
					}
					if(depthTest && invz < SoftwarePolygons_depths[pixelIndex]){
						applyStencilOperation(stencil, pixelIndex, stencil->depthFail);
						continue;
					}
				}
				//- rouz edit (ChatGPT)
				applyStencilOperation(stencil, pixelIndex, stencil->pass);
				//- rouz edit (ChatGPT)
				float source[3] = {
					(weightA*a->color.red+weightB*b->color.red+weightC*c->color.red)*texel.red*secondaryTexel.red/(255.0f*255.0f*255.0f),
					(weightA*a->color.green+weightB*b->color.green+weightC*c->color.green)*texel.green*secondaryTexel.green/(255.0f*255.0f*255.0f),
					(weightA*a->color.blue+weightB*b->color.blue+weightC*c->color.blue)*texel.blue*secondaryTexel.blue/(255.0f*255.0f*255.0f)
				};
				//- rouz edit (ChatGPT)
				// Apply the current camera fog before blending the effect into the scene
				//+ rouz edit (ChatGPT)
				sp_applyFog(source, 1.0f/invz, fog);
				//- rouz edit (ChatGPT)
				RwRGBA *destination = &SoftwarePolygons_pixels[pixelIndex];
				uint8_t *channels[3] = { &destination->red, &destination->green, &destination->blue };
				for(int channel = 0; channel < 3; channel++){
					const float target = *channels[channel]*(1.f/255.f);
					const float mixed = source[channel]*effectBlendFactor(sourceBlend, source[channel], target, alpha, 1.0f)+
						target*effectBlendFactor(destinationBlend, source[channel], target, alpha, 1.0f);
					*channels[channel] = (uint8_t)(255.0f*SP_MAX(0.0f, SP_MIN(1.0f, mixed)));
				}
				// Preserve the GS threshold when immediate effect triangles write depth
				//+ rouz edit (ChatGPT)
				if(depthWrite && (!alphaTest->gsEmulation || alpha >= alphaTest->gsReference*(1.f/255.f)))
					SoftwarePolygons_depths[pixelIndex] = invz;
				//- rouz edit (ChatGPT)
				SoftwarePolygons_framebuffer.coveredPixels++;
				SoftwarePolygons_framebuffer.totalCoveredPixels++;
			}
		}
	//- rouz edit (ChatGPT)
}

void SoftwarePolygons_drawImmediate2DPoint(const SpScreenVertex *vertex, const SpTextureSampler *sampler,
	uint32_t sourceBlend, uint32_t destinationBlend, bool depthTest, bool depthWrite,
	const SpFogState *fog, const SpStencilState *stencil, const SpAlphaTestState *alphaTest)
{
	// Blend one screen-space point into the CPU framebuffer
	// Reject invalid coordinates and points outside the framebuffer
	if(!isfinite(vertex->x) || !isfinite(vertex->y) || !isfinite(vertex->z))
		return;
	if(vertex->x < 0.0f || vertex->x >= SoftwarePolygons_width || vertex->y < 0.0f || vertex->y >= SoftwarePolygons_height || vertex->z <= 0.0f)
		return;
	const int x = (int)floorf(vertex->x);
	const int y = (int)floorf(vertex->y);
	const float inverseZ = 1.0f/vertex->z;
	const size_t index = (size_t)y*SoftwarePolygons_width+x;
	// Keep early depth and stencil failures out of point texture sampling
	//+ rouz edit (ChatGPT)
	const bool lateDepthStencil = alphaTest->enabled && !alphaTest->gsEmulation;
	if(!lateDepthStencil){
		if(stencil->enabled && !stencilTestPasses(stencil, SoftwarePolygons_stencils[index])){
			applyStencilOperation(stencil, index, stencil->fail);
			return;
		}
		if(depthTest && inverseZ < SoftwarePolygons_depths[index]){
			applyStencilOperation(stencil, index, stencil->depthFail);
			return;
		}
	}
	//- rouz edit (ChatGPT)
	RwRGBA texel = { 255, 255, 255, 255 };
	if(sampler && !sp_sampleTexture(sampler, vertex->u, vertex->v, &texel))
		return;
	const float alpha = vertex->color.alpha*texel.alpha/(255.0f*255.0f);
	// Discard transparent points that fail the bound alpha test
	//+ rouz edit (ChatGPT)
	if(alpha <= 0.0f || !sp_immediateAlphaTestPasses(alphaTest, alpha))
		return;
	//- rouz edit (ChatGPT)
	// Run deferred point tests after alpha rejection, matching triangle effects
	//+ rouz edit (ChatGPT)
	if(lateDepthStencil){
		if(stencil->enabled && !stencilTestPasses(stencil, SoftwarePolygons_stencils[index])){
			applyStencilOperation(stencil, index, stencil->fail);
			return;
		}
		if(depthTest && inverseZ < SoftwarePolygons_depths[index]){
			applyStencilOperation(stencil, index, stencil->depthFail);
			return;
		}
	}
	applyStencilOperation(stencil, index, stencil->pass);
	//- rouz edit (ChatGPT)
	float source[3] = {
		vertex->color.red*texel.red/(255.0f*255.0f),
		vertex->color.green*texel.green/(255.0f*255.0f),
		vertex->color.blue*texel.blue/(255.0f*255.0f)
	};
	// Apply the current camera fog before blending the point into the scene
	//+ rouz edit (ChatGPT)
	sp_applyFog(source, vertex->z, fog);
	//- rouz edit (ChatGPT)
	RwRGBA *destination = &SoftwarePolygons_pixels[index];
	uint8_t *channels[3] = { &destination->red, &destination->green, &destination->blue };
	for(int channel = 0; channel < 3; channel++){
		const float target = *channels[channel]*(1.f/255.f);
		const float mixed = source[channel]*effectBlendFactor(sourceBlend, source[channel], target, alpha, 1.0f)+
			target*effectBlendFactor(destinationBlend, source[channel], target, alpha, 1.0f);
		*channels[channel] = (uint8_t)(255.0f*SP_MAX(0.0f, SP_MIN(1.0f, mixed)));
	}
	// Preserve the GS alpha threshold before writing point depth
	//+ rouz edit (ChatGPT)
	if(depthWrite && (!alphaTest->gsEmulation || alpha >= alphaTest->gsReference*(1.f/255.f)))
		SoftwarePolygons_depths[index] = inverseZ;
	//- rouz edit (ChatGPT)
	SoftwarePolygons_framebuffer.coveredPixels++;
	SoftwarePolygons_framebuffer.totalCoveredPixels++;
}

void SoftwarePolygons_drawImmediate2DLine(const SpScreenVertex *a, const SpScreenVertex *b,
	const SpTextureSampler *sampler, uint32_t sourceBlend, uint32_t destinationBlend,
	bool depthTest, bool depthWrite, const SpFogState *fog,
	const SpStencilState *stencil, const SpAlphaTestState *alphaTest)
{
	// Clip screen-space effect lines to the framebuffer before stepping
	if(SoftwarePolygons_width <= 0 || SoftwarePolygons_height <= 0 || !isfinite(a->x) || !isfinite(a->y) ||
	   !isfinite(b->x) || !isfinite(b->y) || !isfinite(a->z) ||
	   !isfinite(b->z) || a->z <= 0.0f || b->z <= 0.0f)
		return;
	const float dx = b->x-a->x;
	const float dy = b->y-a->y;
	// Reject overflowing screen deltas before clipping the segment
	if(!isfinite(dx) || !isfinite(dy))
		return;
	float enter = 0.0f, leave = 1.0f;
	const float clipP[4] = { -dx, dx, -dy, dy };
	const float clipQ[4] = { a->x, (float)(SoftwarePolygons_width-1)-a->x, a->y, (float)(SoftwarePolygons_height-1)-a->y };
	// Apply each framebuffer edge to the visible interval along the segment
	for(int edgeIndex = 0; edgeIndex < 4; edgeIndex++){
		if(clipP[edgeIndex] == 0.0f){
			if(clipQ[edgeIndex] < 0.0f)
				return;
		}else{
			const float intersection = clipQ[edgeIndex]/clipP[edgeIndex];
			if(!isfinite(intersection))
				return;
			if(clipP[edgeIndex] < 0.0f)
				enter = SP_MAX(enter, intersection);
			else
				leave = SP_MIN(leave, intersection);
			if(enter > leave)
				return;
		}
	}
	const float clippedSpan = SP_MAX(fabsf(dx*(leave-enter)), fabsf(dy*(leave-enter)));
	// Bound work after clipping in case malformed coordinates overflowed the interval
	if(!isfinite(clippedSpan) || clippedSpan <= 0.0f || clippedSpan > 4.0f*(SoftwarePolygons_width+SoftwarePolygons_height))
		return;
	const int steps = SP_MAX(1, (int)ceilf(clippedSpan));
	const float inverseA = 1.0f/a->z;
	const float inverseB = 1.0f/b->z;
	// Reject invalid reciprocal depths before interpolating fragment attributes
	if(!isfinite(inverseA) || !isfinite(inverseB))
		return;
	// Select a mip level from the perspective-correct line texture footprint
	//+ rouz edit (ChatGPT)
	SpTextureSampler mipSampler = {0};
	const SpTextureSampler *drawSampler = sampler;
	if(sampler && sampler->mipmapped){
		mipSampler = *sampler;
		mipSampler.lod = estimateImmediateLineTextureLod(a, b, sampler, sqrtf(dx*dx+dy*dy));
		drawSampler = &mipSampler;
	}
	//- rouz edit (ChatGPT)
	// Delay line depth and stencil tests until texture alpha is available when needed
	//+ rouz edit (ChatGPT)
	const bool lateDepthStencil = alphaTest->enabled && !alphaTest->gsEmulation;
	//- rouz edit (ChatGPT)
	// Step across the line and apply its texture, depth, and blend state
	for(int step = 0; step <= steps; step++){
		const float t = (float)step/steps;
		const float segmentT = enter+t*(leave-enter);
		const int x = (int)floorf(a->x+segmentT*dx);
		const int y = (int)floorf(a->y+segmentT*dy);
		if(x < 0 || x >= SoftwarePolygons_width || y < 0 || y >= SoftwarePolygons_height)
			continue;
		const float inverseZ = (1.0f-segmentT)*inverseA+segmentT*inverseB;
		const size_t index = (size_t)y*SoftwarePolygons_width+x;
		if(inverseZ <= 0.0f)
			continue;
		// Keep early line depth and stencil failures out of texture sampling
		//+ rouz edit (ChatGPT)
		if(!lateDepthStencil){
			if(stencil->enabled && !stencilTestPasses(stencil, SoftwarePolygons_stencils[index])){
				applyStencilOperation(stencil, index, stencil->fail);
				continue;
			}
			if(depthTest && inverseZ < SoftwarePolygons_depths[index]){
				applyStencilOperation(stencil, index, stencil->depthFail);
				continue;
			}
		}
		//- rouz edit (ChatGPT)
		const float weightA = (1.0f-segmentT)*inverseA/inverseZ;
		const float weightB = segmentT*inverseB/inverseZ;
		RwRGBA texel = { 255, 255, 255, 255 };
		if(drawSampler && !sp_sampleTexture(drawSampler,
		    weightA*a->u+weightB*b->u, weightA*a->v+weightB*b->v, &texel))
			continue;
		const float alpha = (weightA*a->color.alpha+weightB*b->color.alpha)*texel.alpha/(255.0f*255.0f);
		// Discard transparent lines that fail the bound alpha test
		//+ rouz edit (ChatGPT)
		if(alpha <= 0.0f || !sp_immediateAlphaTestPasses(alphaTest, alpha))
			continue;
		//- rouz edit (ChatGPT)
		// Run deferred line tests after alpha rejection, matching triangle effects
		//+ rouz edit (ChatGPT)
		if(lateDepthStencil){
			if(stencil->enabled && !stencilTestPasses(stencil, SoftwarePolygons_stencils[index])){
				applyStencilOperation(stencil, index, stencil->fail);
				continue;
			}
			if(depthTest && inverseZ < SoftwarePolygons_depths[index]){
				applyStencilOperation(stencil, index, stencil->depthFail);
				continue;
			}
		}
		applyStencilOperation(stencil, index, stencil->pass);
		//- rouz edit (ChatGPT)
		float source[3] = {
			(weightA*a->color.red+weightB*b->color.red)*texel.red/(255.0f*255.0f),
			(weightA*a->color.green+weightB*b->color.green)*texel.green/(255.0f*255.0f),
			(weightA*a->color.blue+weightB*b->color.blue)*texel.blue/(255.0f*255.0f)
		};
		// Apply the current camera fog before blending the line into the scene
		//+ rouz edit (ChatGPT)
		sp_applyFog(source, 1.0f/inverseZ, fog);
		//- rouz edit (ChatGPT)
		RwRGBA *destination = &SoftwarePolygons_pixels[index];
		uint8_t *channels[3] = { &destination->red, &destination->green, &destination->blue };
		for(int channel = 0; channel < 3; channel++){
			const float target = *channels[channel]*(1.f/255.f);
			const float mixed = source[channel]*effectBlendFactor(sourceBlend, source[channel], target, alpha, 1.0f)+
				target*effectBlendFactor(destinationBlend, source[channel], target, alpha, 1.0f);
			*channels[channel] = (uint8_t)(255.0f*SP_MAX(0.0f, SP_MIN(1.0f, mixed)));
		}
		// Preserve the GS alpha threshold before writing line depth
		//+ rouz edit (ChatGPT)
		if(depthWrite && (!alphaTest->gsEmulation || alpha >= alphaTest->gsReference*(1.f/255.f)))
			SoftwarePolygons_depths[index] = inverseZ;
		//- rouz edit (ChatGPT)
		SoftwarePolygons_framebuffer.coveredPixels++;
		SoftwarePolygons_framebuffer.totalCoveredPixels++;
	}
}

static SpScreenVertex interpolateLineVertex(const SpScreenVertex *from, const SpScreenVertex *to, float t)
{
	// Interpolate clipped endpoints while preserving their vertex colors
	SpScreenVertex v = *from;
	v.cameraX += t*(to->cameraX-from->cameraX);
	v.cameraY += t*(to->cameraY-from->cameraY);
	v.z += t*(to->z-from->z);
	v.u += t*(to->u-from->u);
	v.v += t*(to->v-from->v);
	v.color.red = (uint8_t)(from->color.red+t*((float)to->color.red-from->color.red));
	v.color.green = (uint8_t)(from->color.green+t*((float)to->color.green-from->color.green));
	v.color.blue = (uint8_t)(from->color.blue+t*((float)to->color.blue-from->color.blue));
	v.color.alpha = (uint8_t)(from->color.alpha+t*((float)to->color.alpha-from->color.alpha));
	return v;
}

void SoftwarePolygons_drawImmediateLine(SpScreenVertex a, SpScreenVertex b, const SpTextureSampler *sampler, uint32_t sourceBlend,
	uint32_t destinationBlend, bool depthTest, bool depthWrite, const SpFogState *fog,
	const SpStencilState *stencil, const SpAlphaTestState *alphaTest,
	float nearPlane, float farPlane, bool perspective)
{
	// Clip world lines to the valid camera depth range before projecting them
	if(!isfinite(a.z) || !isfinite(b.z) || !isfinite(nearPlane) ||
	   !isfinite(farPlane) || nearPlane <= 0.0f || farPlane <= nearPlane)
		return;
	if((a.z < nearPlane && b.z < nearPlane) || (a.z > farPlane && b.z > farPlane))
		return;
	// Move clipped endpoints onto the near and far planes while preserving color
	if(a.z < nearPlane){ float t=(nearPlane-a.z)/(b.z-a.z); a=interpolateLineVertex(&a,&b,t); }
	if(b.z < nearPlane){ float t=(nearPlane-b.z)/(a.z-b.z); b=interpolateLineVertex(&b,&a,t); }
	if(a.z > farPlane){ float t=(farPlane-a.z)/(b.z-a.z); a=interpolateLineVertex(&a,&b,t); }
	if(b.z > farPlane){ float t=(farPlane-b.z)/(a.z-b.z); b=interpolateLineVertex(&b,&a,t); }
	const float divisorA = perspective ? a.z : 1.0f;
	const float divisorB = perspective ? b.z : 1.0f;
	// Map clipped world endpoints to the CPU framebuffer's row origin
	a.x = SoftwarePolygons_width*a.cameraX/divisorA; a.y = SoftwarePolygons_height-SoftwarePolygons_height*a.cameraY/divisorA;
	b.x = SoftwarePolygons_width*b.cameraX/divisorB; b.y = SoftwarePolygons_height-SoftwarePolygons_height*b.cameraY/divisorB;
	// Submit the projected world line through the viewport-clipped rasterizer
	SoftwarePolygons_drawImmediate2DLine(&a, &b, sampler, sourceBlend, destinationBlend,
		depthTest, depthWrite, fog, stencil, alphaTest);
}


bool SoftwarePolygons_drawImmediateGradientQuad(const SpScreenVertex *v, int primitiveType, int vertexCount,
	const unsigned short *indices, const SpTextureSampler *secondarySampler, const SpCachedTexture *cached,
	uint32_t sourceBlend, uint32_t destinationBlend, bool depthTest, bool depthWrite,
	uint32_t cullMode, const SpFogState *fog, const SpStencilState *stencil, const SpAlphaTestState *alphaTest)
{
	RwRGBA *pixels = SoftwarePolygons_pixels;
	const int width = SoftwarePolygons_width, height = SoftwarePolygons_height;
	// Accept the untextured flat-depth gradient fan emitted by the horizon bands
	if(primitiveType != SP_PRIMTYPE_TRIFAN || vertexCount != 4 || indices || cached || secondarySampler ||
	   depthTest || depthWrite || stencil->enabled || sourceBlend != SP_BLEND_SRCALPHA ||
	   destinationBlend != SP_BLEND_INVSRCALPHA)
		return false;
	if(v[0].color.red != v[1].color.red || v[0].color.green != v[1].color.green ||
	   v[0].color.blue != v[1].color.blue || v[0].color.alpha != v[1].color.alpha ||
	   v[2].color.red != v[3].color.red || v[2].color.green != v[3].color.green ||
	   v[2].color.blue != v[3].color.blue || v[2].color.alpha != v[3].color.alpha ||
	   v[0].z != v[1].z || v[0].z != v[2].z || v[0].z != v[3].z)
		return false;
	for(int i = 0; i < 4; i++)
		if(!isfinite(v[i].x) || !isfinite(v[i].y) || !isfinite(v[i].z))
			return false;
	const SpScreenVertex *bottomLeft = &v[0], *bottomRight = &v[1];
	const SpScreenVertex *topRight = &v[2], *topLeft = &v[3];
	if(fabsf(topLeft->x+bottomRight->x-topRight->x-bottomLeft->x) > 0.25f ||
	   fabsf(topLeft->y+bottomRight->y-topRight->y-bottomLeft->y) > 0.25f)
		return false;
	const float area = sp_edge(&v[0], &v[1], v[2].x, v[2].y);
	const float secondArea = sp_edge(&v[0], &v[2], v[3].x, v[3].y);
	if(!isfinite(area) || !isfinite(secondArea) || fabsf(area) < 0.001f ||
	   fabsf(secondArea) < 0.001f || area*secondArea <= 0.0f)
		return false;
	if((cullMode == SP_CULL_BACK && area < 0.0f) || (cullMode == SP_CULL_FRONT && area > 0.0f)){
		SoftwarePolygons_framebuffer.culledTriangles += 2;
		return true;
	}

	// Build an affine top-to-bottom colour gradient and fog its endpoints once
	const float topX = topRight->x-topLeft->x, topY = topRight->y-topLeft->y;
	const float determinant = topX*(bottomLeft->y-topLeft->y)-topY*(bottomLeft->x-topLeft->x);
	if(fabsf(determinant) < 0.001f)
		return false;
	const float stepX = -topY/determinant;
	const float stepY = topX/determinant;
	float topColor[3] = { topLeft->color.red/255.0f, topLeft->color.green/255.0f, topLeft->color.blue/255.0f };
	float bottomColor[3] = { bottomLeft->color.red/255.0f, bottomLeft->color.green/255.0f, bottomLeft->color.blue/255.0f };
	sp_applyFog(topColor, topLeft->z, fog);
	sp_applyFog(bottomColor, topLeft->z, fog);
	const float topAlpha = topLeft->color.alpha/255.0f;
	const float alphaStep = (bottomLeft->color.alpha-topLeft->color.alpha)/255.0f;
	const float minY = sp_minf(sp_minf(v[0].y,v[1].y),sp_minf(v[2].y,v[3].y));
	const float maxY = sp_maxf(sp_maxf(v[0].y,v[1].y),sp_maxf(v[2].y,v[3].y));
	const int firstY = sp_maxi(0, (int)ceilf(minY-0.5f));
	const int lastY = sp_mini(height-1, (int)floorf(maxY-0.5f));
	if(lastY < firstY)
		return true;

	// Intersect each framebuffer row with the quad and shade only its covered span
	for(int y = firstY; y <= lastY; y++){
		const float sampleY = y+0.5f;
		float firstX = INFINITY;
		float lastX = -INFINITY;
		for(int side = 0; side < 4; side++){
			const SpScreenVertex *a = &v[side], *b = &v[(side+1)&3];
			if(sampleY < sp_minf(a->y,b->y) || sampleY >= sp_maxf(a->y,b->y))
				continue;
			const float hitX = a->x+(sampleY-a->y)*(b->x-a->x)/(b->y-a->y);
			firstX = sp_minf(firstX, hitX);
			lastX = sp_maxf(lastX, hitX);
		}
		if(!isfinite(firstX) || !isfinite(lastX) || lastX < 0.0f || firstX >= width)
			continue;
		const int firstPixel = sp_maxi(0, (int)ceilf(firstX-0.5f));
		const int lastPixel = sp_mini(width-1, (int)floorf(lastX-0.5f));
		float t = stepX*(firstPixel+0.5f-topLeft->x)+stepY*(sampleY-topLeft->y);
		for(int x = firstPixel; x <= lastPixel; x++, t += stepX){
			const float factor = sp_maxf(0.0f, sp_minf(1.0f,t));
			const float alpha = topAlpha+alphaStep*factor;
			if(alpha <= 0.0f || !sp_immediateAlphaTestPasses(alphaTest, alpha))
				continue;
			RwRGBA *destination = &pixels[(size_t)y*width+x];
			float color[3];
			for(int channel = 0; channel < 3; channel++)
				color[channel] = topColor[channel]+(bottomColor[channel]-topColor[channel])*factor;
			if(alpha >= 1.0f){
				destination->red = (uint8_t)(255.0f*color[0]);
				destination->green = (uint8_t)(255.0f*color[1]);
				destination->blue = (uint8_t)(255.0f*color[2]);
			}else{
				destination->red = (uint8_t)(255.0f*color[0]*alpha+destination->red*(1.0f-alpha));
				destination->green = (uint8_t)(255.0f*color[1]*alpha+destination->green*(1.0f-alpha));
				destination->blue = (uint8_t)(255.0f*color[2]*alpha+destination->blue*(1.0f-alpha));
			}
			SoftwarePolygons_framebuffer.coveredPixels++;
			SoftwarePolygons_framebuffer.totalCoveredPixels++;
		}
	}
	return true;
}


#endif
//- rouz edit (Claude)
