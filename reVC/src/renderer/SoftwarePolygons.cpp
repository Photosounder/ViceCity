//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#if defined(REVC_SOFTWARE_POLYGONS) && defined(RW_GL3)
#include "rwcore.h"
#include "rpworld.h"
#include "SoftwarePolygons.h"
#include "SoftwarePolygons_internal.h" // rouz edit (Claude)

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
// The texture caches are now C tables in SoftwarePolygons_texcache.c // rouz edit (Claude)
// The atomic effect tag sets are now a C table in SoftwarePolygons_post.c // rouz edit (Claude)

extern "C" void *cita_win_malloc(size_t, const char *, const char *, int);
extern "C" void cita_win_free(void *, const char *, const char *, int);
#define SOFTWARE_CIT_MALLOC(size) cita_win_malloc((size), __FILE__, __func__, __LINE__)
#define SOFTWARE_CIT_FREE(ptr) cita_win_free((ptr), __FILE__, __func__, __LINE__)

namespace SoftwarePolygons {
// rouz edit (Claude): maxFramebufferWidthPixels is now SoftwarePolygons_maxFramebufferWidthPixels in SoftwarePolygons_entry.c
// rouz edit (Claude): The stage switches and sampling modes are now in SoftwarePolygons_post.c, read with SoftwarePolygons_Get
// rouz edit (Claude): The "Software Renderer" debug menu tweak of SoftwarePolygons_maxFramebufferWidthPixels is added in TweakVars_AddDBG in re3.c
namespace {

//+ rouz edit (Claude)
// The rasterizer types, framebuffer arrays and frame state live in the C files, see SoftwarePolygons_internal.h
//- rouz edit (Claude)
rw::ObjPipeline *originalPipeline;

rw::Image *readTextureImage(rw::Raster *raster, bool &topDown)
{
	// Decode DXT textures from their native level before sampling on the CPU
	rw::gl3::Gl3Raster *native = (rw::gl3::Gl3Raster*)((rw::uint8*)raster + rw::gl3::nativeRasterOffset);
	if(native->isCompressed){
		int dxt = 0;
		switch(native->internalFormat){
		case GL_COMPRESSED_RGB_S3TC_DXT1_EXT:
		case GL_COMPRESSED_RGBA_S3TC_DXT1_EXT: dxt = 1; break;
		// Decode premultiplied S3TC variants with their identical block layouts
		//+ rouz edit (ChatGPT)
		case GL_COMPRESSED_RGBA_S3TC_DXT3_EXT: dxt = 3; break;
		case GL_COMPRESSED_RGBA_S3TC_DXT5_EXT: dxt = 5; break;
		//- rouz edit (ChatGPT)
		default: return nullptr;
		}
		rw::uint8 *compressed = raster->lock(0, rw::Raster::LOCKREAD);
		if(!compressed)
			return nullptr;
		// Decode complete 4 by 4 blocks, then crop any padded edge texels
		//+ rouz edit (ChatGPT)
		const int blockWidth = (raster->width+3)&~3;
		const int blockHeight = (raster->height+3)&~3;
		rw::Image *decoded = rw::Image::create(blockWidth, blockHeight, 32);
		rw::Image *image = nullptr;
		if(decoded){
			decoded->allocate();
			if(decoded->pixels){
				decoded->setPixelsDXT(dxt, compressed);
				if(blockWidth == raster->width && blockHeight == raster->height)
					image = decoded;
				else{
					image = rw::Image::create(raster->width, raster->height, 32);
					if(image){
						image->allocate();
						if(image->pixels)
							for(int y = 0; y < raster->height; y++)
								std::memcpy(image->pixels+(size_t)y*image->stride,
									decoded->pixels+(size_t)y*decoded->stride, (size_t)raster->width*4);
						else{
							image->destroy();
							image = nullptr;
						}
					}
					decoded->destroy();
				}
				// Preserve opaque RGB DXT1 texels after decoding
				if(image && native->internalFormat == GL_COMPRESSED_RGB_S3TC_DXT1_EXT)
					for(int y = 0; y < image->height; y++)
						for(int x = 0; x < image->width; x++)
							image->pixels[(size_t)y*image->stride + (size_t)x*4 + 3] = 255;
			}else{
				decoded->destroy();
			}
		}
		//- rouz edit (ChatGPT)
		raster->unlock(0);
		topDown = false;
		return image;
	}
	// Convert any readable ordinary GL texture format to RGBA rows with a top image origin
	//+ rouz edit (ChatGPT)
	rw::Image *image = raster->toImage();
	if(image && image->depth != 32)
		image->convertTo32();
	//- rouz edit (ChatGPT)
	topDown = true;
	return image;
}

//+ rouz edit (Claude)
// The librw views the C texture caches in SoftwarePolygons_texcache.c need
extern "C" RwImage *SoftwarePolygons_readTextureImage(RwRaster *raster, bool *topDown) { return readTextureImage(raster, *topDown); }

extern "C" bool SoftwarePolygons_describeRaster(RwRaster *raster, SpRasterInfo *info)
{
	// Accept ordinary GL3 textures and dynamically rendered camera textures
	if(!raster || raster->platform != rw::PLATFORM_GL3 ||
	   (raster->type != rw::Raster::TEXTURE && raster->type != rw::Raster::CAMERATEXTURE))
		return false;
	info->width = raster->width;
	info->height = raster->height;
	info->format = raster->format;
	info->cameraTexture = raster->type == rw::Raster::CAMERATEXTURE;

	// A camera texture being rendered into is not refreshed from itself
	info->renderTarget = rw::engine && rw::engine->currentCamera &&
		rw::engine->currentCamera->frameBuffer == raster;
	return true;
}

extern "C" bool SoftwarePolygons_describeTexture(RwTexture *source, SpTextureInfo *info)
{
	if(!source)
		return false;
	info->raster = source->raster;
	info->filter = source->getFilter();
	info->name = source->name;
	info->mask = source->mask;
	return true;
}

extern "C" uint32_t SoftwarePolygons_textureFilterState(void) { return rw::GetRenderState(rw::TEXTUREFILTER); }

//- rouz edit (Claude)

//+ rouz edit (Claude)
// The rasterizer core lives in SoftwarePolygons_raster.c, this keeps the C++ glue state capture and thin reference wrappers
// The C core mirrors librw enum values, check them here where librw is visible
static_assert(SP_FILTER_NEAREST == (int)rw::Texture::NEAREST && SP_FILTER_LINEAR == (int)rw::Texture::LINEAR &&
	SP_FILTER_MIPNEAREST == (int)rw::Texture::MIPNEAREST && SP_FILTER_MIPLINEAR == (int)rw::Texture::MIPLINEAR &&
	SP_FILTER_LINEARMIPNEAREST == (int)rw::Texture::LINEARMIPNEAREST && SP_FILTER_LINEARMIPLINEAR == (int)rw::Texture::LINEARMIPLINEAR,
	"SP_FILTER_* must match rw::Texture::FilterMode");
static_assert(SP_ADDRESS_WRAP == (int)rw::Texture::WRAP && SP_ADDRESS_MIRROR == (int)rw::Texture::MIRROR &&
	SP_ADDRESS_CLAMP == (int)rw::Texture::CLAMP && SP_ADDRESS_BORDER == (int)rw::Texture::BORDER,
	"SP_ADDRESS_* must match rw::Texture::Addressing");
static_assert(SP_ALPHA_ALWAYS == (int)rw::ALPHAALWAYS && SP_ALPHA_GREATEREQUAL == (int)rw::ALPHAGREATEREQUAL &&
	SP_ALPHA_LESS == (int)rw::ALPHALESS, "SP_ALPHA_* must match rw::AlphaTestFunc");
static_assert(SP_STENCIL_KEEP == (int)rw::STENCILKEEP && SP_STENCIL_ZERO == (int)rw::STENCILZERO &&
	SP_STENCIL_REPLACE == (int)rw::STENCILREPLACE && SP_STENCIL_INCSAT == (int)rw::STENCILINCSAT &&
	SP_STENCIL_DECSAT == (int)rw::STENCILDECSAT && SP_STENCIL_INVERT == (int)rw::STENCILINVERT &&
	SP_STENCIL_INC == (int)rw::STENCILINC && SP_STENCIL_DEC == (int)rw::STENCILDEC,
	"SP_STENCIL_* operations must match rw::StencilOperation");
static_assert(SP_STENCIL_NEVER == (int)rw::STENCILNEVER && SP_STENCIL_LESS == (int)rw::STENCILLESS &&
	SP_STENCIL_EQUAL == (int)rw::STENCILEQUAL && SP_STENCIL_LESSEQUAL == (int)rw::STENCILLESSEQUAL &&
	SP_STENCIL_GREATER == (int)rw::STENCILGREATER && SP_STENCIL_NOTEQUAL == (int)rw::STENCILNOTEQUAL &&
	SP_STENCIL_GREATEREQUAL == (int)rw::STENCILGREATEREQUAL && SP_STENCIL_ALWAYS == (int)rw::STENCILALWAYS,
	"SP_STENCIL_* functions must match rw::StencilFunction");
static_assert(SP_CULL_NONE == (int)rw::CULLNONE && SP_CULL_BACK == (int)rw::CULLBACK && SP_CULL_FRONT == (int)rw::CULLFRONT,
	"SP_CULL_* must match rw::CullMode");
static_assert(SP_BLEND_ZERO == (int)rw::BLENDZERO && SP_BLEND_ONE == (int)rw::BLENDONE &&
	SP_BLEND_SRCCOLOR == (int)rw::BLENDSRCCOLOR && SP_BLEND_INVSRCCOLOR == (int)rw::BLENDINVSRCCOLOR &&
	SP_BLEND_SRCALPHA == (int)rw::BLENDSRCALPHA && SP_BLEND_INVSRCALPHA == (int)rw::BLENDINVSRCALPHA &&
	SP_BLEND_DESTALPHA == (int)rw::BLENDDESTALPHA && SP_BLEND_INVDESTALPHA == (int)rw::BLENDINVDESTALPHA &&
	SP_BLEND_DESTCOLOR == (int)rw::BLENDDESTCOLOR && SP_BLEND_INVDESTCOLOR == (int)rw::BLENDINVDESTCOLOR &&
	SP_BLEND_SRCALPHASAT == (int)rw::BLENDSRCALPHASAT, "SP_BLEND_* must match rw::BlendFunction");
// rouz edit (Claude): the TextureSamplingMode enum is gone, the SOFTPOLY_TEXTURE_SAMPLING_* values in SoftwarePolygons.h are the only ones
static_assert(sizeof(rw::Matrix) == 64 && sizeof(rw::RGBA) == 4 && sizeof(rw::RGBAf) == 16,
	"The C core assumes librw matrix and colour layouts");

//- rouz edit (Claude)

//+ rouz edit (Claude)
// The C state capture reads librw render states by index, check them here where librw is visible
static_assert(SP_RS_FOGENABLE == (int)rw::FOGENABLE && SP_RS_FOGCOLOR == (int)rw::FOGCOLOR &&
	SP_RS_STENCILENABLE == (int)rw::STENCILENABLE && SP_RS_STENCILFAIL == (int)rw::STENCILFAIL &&
	SP_RS_STENCILZFAIL == (int)rw::STENCILZFAIL && SP_RS_STENCILPASS == (int)rw::STENCILPASS &&
	SP_RS_STENCILFUNCTION == (int)rw::STENCILFUNCTION && SP_RS_STENCILFUNCTIONREF == (int)rw::STENCILFUNCTIONREF &&
	SP_RS_STENCILFUNCTIONMASK == (int)rw::STENCILFUNCTIONMASK && SP_RS_STENCILFUNCTIONWRITEMASK == (int)rw::STENCILFUNCTIONWRITEMASK &&
	SP_RS_ALPHATESTFUNC == (int)rw::ALPHATESTFUNC && SP_RS_ALPHATESTREF == (int)rw::ALPHATESTREF &&
	SP_RS_GSALPHATEST == (int)rw::GSALPHATEST && SP_RS_GSALPHATESTREF == (int)rw::GSALPHATESTREF &&
	SP_RS_VERTEXALPHA == (int)rw::VERTEXALPHA && SP_RS_SRCBLEND == (int)rw::SRCBLEND && SP_RS_DESTBLEND == (int)rw::DESTBLEND &&
	SP_RS_ZTESTENABLE == (int)rw::ZTESTENABLE && SP_RS_ZWRITEENABLE == (int)rw::ZWRITEENABLE && SP_RS_CULLMODE == (int)rw::CULLMODE &&
	(int)rwPERSPECTIVE == (int)rw::Camera::PERSPECTIVE,
	"SP_RS_* must match rw::RenderState");
//- rouz edit (Claude)

// rouz edit (Claude): The transparent triangle list and its sorted flush are in SoftwarePolygons_post.c

//+ rouz edit (Claude)
// The CPU light types are shared with SoftwarePolygons_vertex.c
static_assert(SP_LIGHT_DIRECTIONAL == (int)rw::Light::DIRECTIONAL && SP_LIGHT_POINT == (int)rw::Light::POINT &&
	SP_LIGHT_SPOT == (int)rw::Light::SPOT && SP_LIGHT_SOFTSPOT == (int)rw::Light::SOFTSPOT, "light types");
//- rouz edit (Claude)

//+ rouz edit (Claude)
// The librw reads behind SoftwarePolygons_renderAtomicGeometry, which is in SoftwarePolygons_atomic.c
static_assert(sizeof(SpTriangle) == sizeof(rw::Triangle) && offsetof(SpTriangle, matId) == offsetof(rw::Triangle, matId),
	"SpTriangle must match rw::Triangle");
static_assert(SP_GEOMETRY_NORMALS == (int)rw::Geometry::NORMALS && SP_GEOMETRY_LIGHT == (int)rw::Geometry::LIGHT &&
	SP_GEOMETRY_MODULATE == (int)rw::Geometry::MODULATE, "SP_GEOMETRY_* must match rw::Geometry flags");
static_assert(SP_MATFX_NOTHING == (int)rw::MatFX::NOTHING && SP_MATFX_BUMPMAP == (int)rw::MatFX::BUMPMAP &&
	SP_MATFX_ENVMAP == (int)rw::MatFX::ENVMAP && SP_MATFX_BUMPENVMAP == (int)rw::MatFX::BUMPENVMAP &&
	SP_MATFX_DUAL == (int)rw::MatFX::DUAL && SP_MATFX_UVTRANSFORM == (int)rw::MatFX::UVTRANSFORM &&
	SP_MATFX_DUALUVTRANSFORM == (int)rw::MatFX::DUALUVTRANSFORM, "SP_MATFX_* must match rw::MatFX types");
static_assert(SP_LIGHTFLAG_ATOMICS == (int)rw::Light::LIGHTATOMICS, "SP_LIGHTFLAG_ATOMICS must match rw::Light");

extern "C" bool SoftwarePolygons_describeAtomic(RpAtomic *atomic, SpAtomicInfo *info)
{
	// Require the scene camera and CPU vertices in the first morph target
	rw::Camera *camera = rw::engine->currentCamera;
	rw::Geometry *geometry = atomic->geometry;
	if(!camera || !geometry || !geometry->triangles || !geometry->morphTargets ||
	   !geometry->morphTargets[0].vertices)
		return false;
	info->camera = camera;
	info->haveWorld = rw::engine->currentWorld != nullptr;
	info->geometryFlags = geometry->flags;
	info->numVertices = geometry->numVertices;
	info->numTriangles = geometry->numTriangles;
	info->numTexCoordSets = geometry->numTexCoordSets;
	info->numMaterials = geometry->matList.numMaterials;
	info->triangles = (const SpTriangle*)geometry->triangles;
	info->vertices = geometry->morphTargets[0].vertices;
	info->normals = geometry->morphTargets[0].normals;
	// Only the UV sets the geometry has
	for(int i = 0; i < 2; i++)
		info->texCoords[i] = geometry->numTexCoordSets > i ? geometry->texCoords[i] : nullptr;
	info->colors = geometry->colors;
	info->materials = geometry->matList.materials;
	info->viewMatrix = &camera->viewMatrix;
	info->nearPlane = camera->nearPlane;
	info->farPlane = camera->farPlane;
	info->perspective = camera->projection == rw::Camera::PERSPECTIVE;
	info->viewWindowX = camera->viewWindow.x;
	info->viewWindowY = camera->viewWindow.y;
	info->viewOffsetX = camera->viewOffset.x;
	info->viewOffsetY = camera->viewOffset.y;
	info->envMapFlipU = rw::MatFX::envMapFlipU != 0;
	return true;
}

extern "C" bool SoftwarePolygons_describeSkin(RpAtomic *atomic, SpSkinInfo *info)
{
	// Use the skin only when its bones match the atomic's animated hierarchy
	rw::Skin *skin = rw::Skin::get(atomic->geometry);
	rw::HAnimHierarchy *hierarchy = skin ? rw::Skin::getHierarchy(atomic) : nullptr;
	if(!skin || !hierarchy || !hierarchy->matrices || skin->numBones != hierarchy->numNodes)
		return false;
	info->numBones = skin->numBones;
	info->inverseMatrices = (const rw::Matrix*)skin->inverseMatrices;
	info->weights = skin->weights;
	info->indices = skin->indices;
	info->hierarchyMatrices = hierarchy->matrices;
	info->localSpace = (hierarchy->flags & rw::HAnimHierarchy::LOCALSPACEMATRICES) != 0;
	return true;
}

extern "C" void SoftwarePolygons_enumerateLights(RpAtomic *atomic, RpLight **directionals, int *numDirectionals,
	RpLight **locals, int *numLocals, RwRGBAReal *ambient)
{
	// Fill the caller's light arrays the same way librw fills them for its OpenGL vertex shader
	rw::WorldLights worldLights = {};
	worldLights.directionals = directionals;
	worldLights.numDirectionals = *numDirectionals;
	worldLights.locals = locals;
	worldLights.numLocals = *numLocals;
	rw::engine->currentWorld->enumerateLights(atomic, &worldLights);
	*numDirectionals = worldLights.numDirectionals;
	*numLocals = worldLights.numLocals;
	*ambient = worldLights.ambient;
}

extern "C" void SoftwarePolygons_describeLight(RpLight *light, SpLightInfo *info)
{
	info->frame = light->getFrame();
	info->type = light->getType();
	info->flags = light->getFlags();
	info->color = light->color;
	info->radius = light->radius;
	info->minusCosAngle = light->minusCosAngle;
}

extern "C" void SoftwarePolygons_describeMaterial(RpMaterial *material, bool wantMatFX, SpMaterialInfo *info)
{
	*info = {};
	info->color = material->color;
	info->ambient = material->surfaceProps.ambient;
	info->diffuse = material->surfaceProps.diffuse;
	info->specular = material->surfaceProps.specular;
	info->texture = material->texture;
	info->envIndex = -1;
	info->bumpIndex = -1;
	info->envMapApplyLight = rw::MatFX::envMapApplyLight != 0;
	info->envMapUseMatColor = rw::MatFX::envMapUseMatColor != 0;
	info->envMapColor = rw::MatFX::envMapColor;
	rw::MatFX *matfx = wantMatFX ? rw::MatFX::get(material) : nullptr;
	if(!matfx)
		return;
	// Read every effect, the MatFX getters have no side effects
	info->hasMatFX = true;
	info->matfxType = matfx->type;
	matfx->getUVTransformMatrices(&info->baseUVTransform, &info->dualUVTransform);
	info->envIndex = matfx->getEffectIndex(rw::MatFX::ENVMAP);
	if(info->envIndex >= 0){
		const rw::MatFX::Env &environment = matfx->fx[info->envIndex].env;
		info->envTexture = environment.tex;
		info->envFrame = environment.frame;
		info->envCoefficient = environment.coefficient;
		info->envFramebufferAlpha = environment.fbAlpha != 0;
	}
	info->bumpIndex = matfx->getEffectIndex(rw::MatFX::BUMPMAP);
	if(info->bumpIndex >= 0){
		info->bumpTexture = matfx->getBumpTexture();
		info->bumpCoefficient = matfx->getBumpCoefficient();
	}
	info->dualTexture = matfx->getDualTexture();
	info->dualSourceBlend = matfx->getDualSrcBlend();
	info->dualDestinationBlend = matfx->getDualDestBlend();
}

extern "C" bool SoftwarePolygons_invertMatrix(RwMatrix *out, const RwMatrix *in) { return rw::Matrix::invert(out, in) != nullptr; }

// The Neo tweak getters are in SoftwarePolygons_atomic.c // rouz edit (Claude)

// The CPU object pipeline's render callback
void renderAtomic(rw::ObjPipeline *, rw::Atomic *atomic)
{
	SoftwarePolygons_renderAtomicGeometry(atomic);
}
//- rouz edit (Claude)

}

//+ rouz edit (Claude)
// Installs the CPU object pipeline in place of the default OpenGL geometry pipeline, called from C
extern "C" void SoftwarePolygons_Install(void)
{
	// Replace only the default OpenGL geometry pipeline for this prototype
	if(rw::platform != rw::PLATFORM_GL3 || SoftwarePolygons_pipeline)
		return;
	rw::ObjPipeline *pipeline = rw::ObjPipeline::create();
	pipeline->init(rw::PLATFORM_GL3);
	pipeline->impl.render = renderAtomic;
	originalPipeline = rw::engine->driver[rw::PLATFORM_GL3]->defaultPipeline;
	rw::engine->driver[rw::PLATFORM_GL3]->defaultPipeline = pipeline;
	SoftwarePolygons_pipeline = pipeline;
}

// Restores the previous pipeline and destroys the CPU one, called by SoftwarePolygons_Shutdown in SoftwarePolygons_entry.c
extern "C" void SoftwarePolygons_uninstallPipeline(void)
{
	if(SoftwarePolygons_pipeline){
		rw::engine->driver[rw::PLATFORM_GL3]->defaultPipeline = originalPipeline;
		((rw::ObjPipeline *)SoftwarePolygons_pipeline)->destroy();
		SoftwarePolygons_pipeline = nullptr;
		originalPipeline = nullptr;
	}
}

// Submits one atomic through the CPU pipeline, for the C entry points in SoftwarePolygons_entry.c
extern "C" void SoftwarePolygons_renderAtomicCPU(void *atomic)
{
	renderAtomic((rw::ObjPipeline *)SoftwarePolygons_pipeline, (rw::Atomic *)atomic);
}

// Tells whether an atomic has no game visibility callback
extern "C" bool SoftwarePolygons_atomicUsesDefaultRender(void *atomic)
{
	return ((rw::Atomic *)atomic)->renderCB == rw::Atomic::defaultRenderCB;
}
static_assert((int)rpATOMICRENDER == (int)rw::Atomic::RENDER, "atomic render flag");

// rouz edit (Claude): Shutdown, RenderAtomic, RenderClump, RenderVehicleClump, BeginOffscreenFrame, PrimeTexture, ApplyTextureMask, EndOffscreenFrame and BeginFrame are now the SoftwarePolygons_ C functions in SoftwarePolygons_entry.c
// rouz edit (Claude): Attach, FlushTransparentTriangles, the world effects, the immediate paths, the post effects and Present are in SoftwarePolygons_post.c
//- rouz edit (Claude)

}

// rouz edit (Claude): SoftwarePolygons_initTextureSampler is now in SoftwarePolygons_raster.c
//+ rouz edit (Claude)
// rouz edit (Claude): the extern "C" forwarders are gone, the entry points are defined in SoftwarePolygons_entry.c
//- rouz edit (Claude)
#endif
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
