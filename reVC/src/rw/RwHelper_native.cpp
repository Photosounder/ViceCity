//+ rouz edit (ChatGPT)
// rouz edit (Claude): the forwarders that compile as plain C are in RwHelper_host.c
#define WITHD3D
#include "common.h"
#include <rpskin.h>
#include "RwHelper_backend.h"
#include "rwlayouts.h" // rouz edit (Claude): the C views of librw objects, checked below
#ifdef LIBRW
#include <rpmatfx.h>
#endif
uint32_t RwHelper_HostNodeFlags(void *hierarchy,int32_t index)
{
    // Forward one original SDK operation or access its actual typed metadata
    return HIERNODEINFO((RpHAnimHierarchy*)hierarchy)[index].flags;
}
int32_t RwHelper_HostNumNodes(void *hierarchy)
{
    // Forward one original SDK operation or access its actual typed metadata
    return ((RpHAnimHierarchy*)hierarchy)->numNodes;
}
void * RwHelper_HostAnimationFrame(void *animation,int32_t index)
{
    // Forward one original SDK operation or access its actual typed metadata
    return HANIMFRAME((RpHAnimAnimation*)animation,index);
}
void * RwHelper_HostAtomicClump(void *atomic)
{
    // Forward one original SDK operation or access its actual typed metadata
    return ((RpAtomic*)atomic)->clump;
}
void RwHelper_HostStoreCameraRaster(void *camera,void *raster)
{
    // Forward one original SDK operation or access its actual typed metadata
    ((RwCamera*)camera)->frameBuffer=(RwRaster*)raster;
}
void RwHelper_HostStoreCameraZRaster(void *camera,void *raster)
{
    // Forward one original SDK operation or access its actual typed metadata
    ((RwCamera*)camera)->zBuffer=(RwRaster*)raster;
}
int32_t * RwHelper_HostRasterWidthSlot(void *raster)
{
    // Forward one original SDK operation or access its actual typed metadata
    return &((RwRaster*)raster)->width;
}
int32_t * RwHelper_HostRasterHeightSlot(void *raster)
{
    // Forward one original SDK operation or access its actual typed metadata
    return &((RwRaster*)raster)->height;
}
#ifdef LIBRW
void * RwHelper_HostAtomicGeometryField(void *atomic)
{
    // Forward one original SDK operation or access its actual typed metadata
    return ((RpAtomic*)atomic)->geometry;
}
void * RwHelper_HostInstanceData(void *geometry)
{
    // Forward one original SDK operation or access its actual typed metadata
    return ((rw::Geometry*)geometry)->instData;
}
int32_t RwHelper_HostInstancePlatform(void *instance)
{
    // Forward one original SDK operation or access its actual typed metadata
    return ((rw::InstanceDataHeader*)instance)->platform;
}
void * RwHelper_HostPipeline(void *atomic)
{
    // Forward one original SDK operation or access its actual typed metadata
    return ((RpAtomic*)atomic)->pipeline;
}
void RwHelper_HostSetPipeline(void *atomic,void *pipeline)
{
    // Forward one original SDK operation or access its actual typed metadata
    ((RpAtomic*)atomic)->pipeline=(rw::ObjPipeline*)pipeline;
}
int32_t RwHelper_HostPipelinePlatform(void *pipeline)
{
    // Forward one original SDK operation or access its actual typed metadata
    return ((rw::ObjPipeline*)pipeline)->platform;
}
uint32_t RwHelper_HostPipelinePlugin(void *pipeline)
{
    // Forward one original SDK operation or access its actual typed metadata
    return ((rw::ObjPipeline*)pipeline)->pluginID;
}
void * RwHelper_HostSkinPipeline(int32_t platform)
{
    // Forward one original SDK operation or access its actual typed metadata
    return rw::skinGlobals.pipelines[platform];
}
void * RwHelper_HostMatFXPipeline(int32_t platform)
{
    // Forward one original SDK operation or access its actual typed metadata
    return rw::matFXGlobals.pipelines[platform];
}
int32_t RwHelper_HostPlatform(void)
{
    // Forward one original SDK operation or access its actual typed metadata
    return rw::platform;
}
void RwHelper_HostStorePlatform(int32_t platform)
{
    // Forward one original SDK operation or access its actual typed metadata
    rw::platform=platform;
}
uint32_t RwHelper_HostGeometryFlags(void *geometry)
{
    // Forward one original SDK operation or access its actual typed metadata
    return ((rw::Geometry*)geometry)->flags;
}
void RwHelper_HostUninstance(void *atomic)
{
    // Forward one original SDK operation or access its actual typed metadata
    ((RpAtomic*)atomic)->uninstance();
}
void RwHelper_HostLibSetState(uint32_t state,uint32_t value)
{
    // Forward one original SDK operation or access its actual typed metadata
    rw::SetRenderState((rw::RenderState)state,value);
}
uint32_t RwHelper_HostLibGetState(uint32_t state)
{
    // Forward one original SDK operation or access its actual typed metadata
    return rw::GetRenderState((rw::RenderState)state);
}
//+ rouz edit (Claude)
bool RwHelper_HostIsCurrentCamera(const void *camera)
{
    // Report whether the engine is running with this camera current
    return rw::engine && rw::engine->currentCamera == camera;
}
#if defined(RW_GL3)
uint32_t RwHelper_HostGl3AlphaFlags(void)
{
    // Pack the GL3 state cache alpha test and alpha blend enables
    return (rw::gl3::getAlphaTest() != 0 ? 1u : 0u) | (rw::gl3::getAlphaBlend() != 0 ? 2u : 0u);
}
#endif
//- rouz edit (Claude)
#endif
// rouz edit (Claude): the RwHelper_Host* traversal wrappers are in RwHelper_host.c
//- rouz edit (ChatGPT)

//+ rouz edit (ChatGPT)
//+ rouz edit (Claude)
void * RwHelper_HostCameraGrabImage(void *camera)
{
#ifdef LIBRW
    // Copy the camera raster into a new image without its mask
    rw::Image *image = RwCameraGetRaster((RwCamera*)camera)->toImage();
    image->removeMask();
    return image;
#else
    // Copy the camera raster into a new 32-bit image
    RwRaster *raster = RwCameraGetRaster((RwCamera*)camera);
    RwImage *image = RwImageCreate(raster->width, raster->height, 32);
    if (image) {
        RwImageAllocatePixels(image);
        RwImageSetFromRaster(image, raster);
    }
    return image;
#endif
}
//- rouz edit (Claude)
// rouz edit (Claude): the D3D9 debug-marker helpers are at the end of RwHelper_host.c
// rouz edit (Claude): RwHelper_HostConstant is replaced by the literal constants of RwConstants.h, asserted below
#include "RwHelper.h"
//- rouz edit (ChatGPT)

//+ rouz edit (Claude)
#ifdef LIBRW
// Sets the librw MatFX environment map state, moved here from Game.cpp
extern "C" void RwHelper_SetupMatFXEnvMap(void)
{
#ifdef PS2_MATFX
	rw::MatFX::envMapApplyLight = true;
	rw::MatFX::envMapUseMatColor = true;
	rw::MatFX::envMapFlipU = true;
#else
	rw::MatFX::envMapApplyLight = false;
	rw::MatFX::envMapUseMatColor = false;
	rw::MatFX::envMapFlipU = false;
#endif
	rw::RGBA envcol = { 64, 64, 64, 255 };
	rw::MatFX::envMapColor = envcol;
}

// Returns the address of a librw MatFX environment map flag, for the debug menu
extern "C" int32_t *RwHelper_MatFXEnvMapFlag(int which)
{
	static_assert(sizeof(rw::bool32) == sizeof(int32_t), "bool32 layout");
	switch(which){
	case 0: return (int32_t*)&rw::MatFX::envMapApplyLight;
	case 1: return (int32_t*)&rw::MatFX::envMapFlipU;
	default: return (int32_t*)&rw::MatFX::envMapUseMatColor;
	}
}
#endif
//- rouz edit (Claude)

//+ rouz edit (Claude)
// Check that the literal RenderWare constants C uses match the real RenderWare headers
#include "RwConstants.h"
#define RWCONSTANTS_CHECK(name, value) static_assert((int)name == value, #name " differs from RwConstants.h");
RWCONSTANTS_LIST(RWCONSTANTS_CHECK)
#undef RWCONSTANTS_CHECK
#ifdef LIBRW
static_assert(rwSTENCILKEEP == rw::STENCILKEEP && rwSTENCILREPLACE == rw::STENCILREPLACE && rwSTENCILDEC == rw::STENCILDEC, "librw stencil operations differ from RwConstants.h"); // rouz edit (Claude)
static_assert(rwSTENCILEQUAL == rw::STENCILEQUAL && rwSTENCILALWAYS == rw::STENCILALWAYS, "librw stencil comparisons differ from RwConstants.h"); // rouz edit (Claude)
static_assert(rwALPHATESTFUNC == rw::ALPHATESTFUNC && rwALPHATESTREF == rw::ALPHATESTREF && rwGSALPHATEST == rw::GSALPHATEST, "librw alpha test states differ from RwConstants.h"); // rouz edit (Claude)
static_assert(rwALPHAALWAYS == rw::ALPHAALWAYS && rwALPHAGREATEREQUAL == rw::ALPHAGREATEREQUAL, "librw alpha test functions differ from RwConstants.h"); // rouz edit (Claude)
static_assert(rw::Matrix::IDENTITY == 0x20000 && rw::Matrix::TYPEORTHONORMAL == 3, "librw matrix flags differ from the RwMatrix functions in fake_math.c"); // rouz edit (Claude)
static_assert(rwLIBID_SKIN == rw::ID_SKIN && rwLIBID_MATFX == rw::ID_MATFX && (uint32_t)rpGEOMETRYNATIVE == (uint32_t)rw::Geometry::NATIVE, "librw plugin ids or the native geometry flag differ from RwConstants.h"); // rouz edit (Claude)
#else // rouz edit (Claude)
static_assert(rwD3DRS_ALPHAREF == D3DRS_ALPHAREF && rwD3DRS_ALPHAFUNC == D3DRS_ALPHAFUNC && rwD3DCMP_GREATER == D3DCMP_GREATER && rwD3DCMP_GREATEREQUAL == D3DCMP_GREATEREQUAL, "Direct3D alpha test values differ from RwConstants.h"); // rouz edit (Claude)
#endif
static_assert(rpGEOMETRYMODULATEMATERIALCOLOR == 0x40, "MARKERS3D_GEOMETRY_MODULATE_MATERIAL_COLOR in Markers3D_backend.h");
// The C view of RwMatrix in common.h has librw's layout
static_assert(sizeof(RwIm2DVertex) == 28 && offsetof(RwIm2DVertex, u) == 20 && sizeof(RwIm3DVertex) == 24 && offsetof(RwIm3DVertex, u) == 16, "Immediate mode vertex layout differs from common.h");
//+ rouz edit (Claude)
// The vertex fields that the C vertex setters in fake_api.c write
#if defined(LIBRW) && defined(RW_GL3)
static_assert(offsetof(RwIm2DVertex, w) == 12 && offsetof(RwIm2DVertex, r) == 16 && offsetof(RwIm2DVertex, a) == 19 && offsetof(RwIm2DVertex, v) == 24 && offsetof(RwIm3DVertex, r) == 12 && offsetof(RwIm3DVertex, a) == 15 && offsetof(RwIm3DVertex, v) == 20, "GL3 immediate mode vertex fields differ from common.h");
#elif defined(LIBRW) && defined(RW_D3D9)
static_assert(offsetof(RwIm2DVertex, w) == 12 && offsetof(RwIm2DVertex, color) == 16 && offsetof(RwIm2DVertex, v) == 24 && offsetof(RwIm3DVertex, color) == 12 && offsetof(RwIm3DVertex, v) == 20, "D3D9 immediate mode vertex fields differ from common.h");
#endif
//- rouz edit (Claude)
//+ rouz edit (Claude)
// The C views of RwImage and RwRaster in common.h have librw's layout
#ifdef LIBRW
#define RWLAYOUT_ALIGNP(x) (((x) + sizeof(void *) - 1) / sizeof(void *) * sizeof(void *))
#define RWLAYOUT_RASTERPIX RWLAYOUT_ALIGNP(36)
#define RWLAYOUT_RASTERPARENT RWLAYOUT_ALIGNP(RWLAYOUT_RASTERPIX + 3*sizeof(void *) + 12)
static_assert(offsetof(rw::Image, flags) == 0 && offsetof(rw::Image, width) == 4 && offsetof(rw::Image, height) == 8 && offsetof(rw::Image, depth) == 12 && offsetof(rw::Image, bpp) == 16 && offsetof(rw::Image, stride) == 20 && offsetof(rw::Image, pixels) == 24 && offsetof(rw::Image, palette) == 24 + sizeof(void *) && sizeof(rw::Image) == 24 + 2*sizeof(void *), "rw::Image layout differs from common.h");
static_assert(offsetof(rw::Raster, platform) == 0 && offsetof(rw::Raster, type) == 4 && offsetof(rw::Raster, flags) == 8 && offsetof(rw::Raster, privateFlags) == 12 && offsetof(rw::Raster, format) == 16 && offsetof(rw::Raster, width) == 20 && offsetof(rw::Raster, height) == 24 && offsetof(rw::Raster, depth) == 28 && offsetof(rw::Raster, stride) == 32, "rw::Raster layout differs from common.h");
static_assert(offsetof(rw::Raster, pixels) == RWLAYOUT_RASTERPIX && offsetof(rw::Raster, palette) == RWLAYOUT_RASTERPIX + sizeof(void *) && offsetof(rw::Raster, originalPixels) == RWLAYOUT_RASTERPIX + 2*sizeof(void *) && offsetof(rw::Raster, originalWidth) == RWLAYOUT_RASTERPIX + 3*sizeof(void *) && offsetof(rw::Raster, originalStride) == RWLAYOUT_RASTERPIX + 3*sizeof(void *) + 8, "rw::Raster layout differs from common.h");
static_assert(offsetof(rw::Raster, parent) == RWLAYOUT_RASTERPARENT && offsetof(rw::Raster, offsetX) == RWLAYOUT_RASTERPARENT + sizeof(void *) && offsetof(rw::Raster, offsetY) == RWLAYOUT_RASTERPARENT + sizeof(void *) + 4 && sizeof(rw::Raster) == RWLAYOUT_ALIGNP(RWLAYOUT_RASTERPARENT + sizeof(void *) + 8), "rw::Raster layout differs from common.h");
#endif
// The C views of RwObject and RwCamera in rwlayouts.h have librw's layout
#ifdef LIBRW
#define RWLAYOUT_SAME(C, f, R, g) (offsetof(C, f) == offsetof(R, g) && sizeof(((C*)0)->f) == sizeof(((R*)0)->g)) // same offset and same width
static_assert(sizeof(RwObjectFields) == sizeof(rw::Object) && RWLAYOUT_SAME(RwObjectFields, type, rw::Object, type) && RWLAYOUT_SAME(RwObjectFields, subType, rw::Object, subType) && RWLAYOUT_SAME(RwObjectFields, flags, rw::Object, flags) && RWLAYOUT_SAME(RwObjectFields, privateFlags, rw::Object, privateFlags) && RWLAYOUT_SAME(RwObjectFields, parent, rw::Object, parent), "rw::Object layout differs from rwlayouts.h");
static_assert(sizeof(RwCameraFields) == sizeof(rw::Camera) && RWLAYOUT_SAME(RwCameraFields, object, rw::Camera, object.object) && RWLAYOUT_SAME(RwCameraFields, inFrame, rw::Camera, object.inFrame) && RWLAYOUT_SAME(RwCameraFields, syncCB, rw::Camera, object.syncCB) && RWLAYOUT_SAME(RwCameraFields, beginUpdateCB, rw::Camera, beginUpdateCB) && RWLAYOUT_SAME(RwCameraFields, endUpdateCB, rw::Camera, endUpdateCB), "rw::Camera layout differs from rwlayouts.h");
static_assert(RWLAYOUT_SAME(RwCameraFields, viewWindow, rw::Camera, viewWindow) && RWLAYOUT_SAME(RwCameraFields, viewOffset, rw::Camera, viewOffset) && RWLAYOUT_SAME(RwCameraFields, nearPlane, rw::Camera, nearPlane) && RWLAYOUT_SAME(RwCameraFields, farPlane, rw::Camera, farPlane) && RWLAYOUT_SAME(RwCameraFields, fogPlane, rw::Camera, fogPlane) && RWLAYOUT_SAME(RwCameraFields, projection, rw::Camera, projection) && RWLAYOUT_SAME(RwCameraFields, viewMatrix, rw::Camera, viewMatrix) && RWLAYOUT_SAME(RwCameraFields, zScale, rw::Camera, zScale) && RWLAYOUT_SAME(RwCameraFields, zShift, rw::Camera, zShift), "rw::Camera layout differs from rwlayouts.h");
static_assert(RWLAYOUT_SAME(RwCameraFields, frustumPlanes, rw::Camera, frustumPlanes) && sizeof(((RwCameraFields*)0)->frustumPlanes) == sizeof(((rw::Camera*)0)->frustumPlanes) && RWLAYOUT_SAME(RwCameraFields, frustumCorners, rw::Camera, frustumCorners) && RWLAYOUT_SAME(RwCameraFields, frustumBoundBox, rw::Camera, frustumBoundBox) && RWLAYOUT_SAME(RwCameraFields, frameBuffer, rw::Camera, frameBuffer) && RWLAYOUT_SAME(RwCameraFields, zBuffer, rw::Camera, zBuffer), "rw::Camera layout differs from rwlayouts.h");
static_assert(RWLAYOUT_SAME(RwCameraFields, devView, rw::Camera, devView) && RWLAYOUT_SAME(RwCameraFields, devProj, rw::Camera, devProj) && RWLAYOUT_SAME(RwCameraFields, clump, rw::Camera, clump) && RWLAYOUT_SAME(RwCameraFields, inClump, rw::Camera, inClump) && RWLAYOUT_SAME(RwCameraFields, world, rw::Camera, world) && RWLAYOUT_SAME(RwCameraFields, originalSync, rw::Camera, originalSync) && RWLAYOUT_SAME(RwCameraFields, originalBeginUpdate, rw::Camera, originalBeginUpdate) && RWLAYOUT_SAME(RwCameraFields, originalEndUpdate, rw::Camera, originalEndUpdate), "rw::Camera layout differs from rwlayouts.h");
static_assert(sizeof(RwFrameFields) == sizeof(rw::Frame) && RWLAYOUT_SAME(RwFrameFields, object, rw::Frame, object) && RWLAYOUT_SAME(RwFrameFields, inDirtyList, rw::Frame, inDirtyList) && sizeof(((RwFrameFields*)0)->inDirtyList) == sizeof(rw::LLLink) && RWLAYOUT_SAME(RwFrameFields, objectList, rw::Frame, objectList) && sizeof(((RwFrameFields*)0)->objectList) == sizeof(rw::LinkList) && RWLAYOUT_SAME(RwFrameFields, matrix, rw::Frame, matrix) && RWLAYOUT_SAME(RwFrameFields, ltm, rw::Frame, ltm) && RWLAYOUT_SAME(RwFrameFields, child, rw::Frame, child) && RWLAYOUT_SAME(RwFrameFields, next, rw::Frame, next) && RWLAYOUT_SAME(RwFrameFields, root, rw::Frame, root), "rw::Frame layout differs from rwlayouts.h");
static_assert(sizeof(RpMaterialFields) == sizeof(rw::Material) && RWLAYOUT_SAME(RpMaterialFields, texture, rw::Material, texture) && RWLAYOUT_SAME(RpMaterialFields, color, rw::Material, color) && RWLAYOUT_SAME(RpMaterialFields, surfaceProps, rw::Material, surfaceProps) && RWLAYOUT_SAME(RpMaterialFields, pipeline, rw::Material, pipeline) && RWLAYOUT_SAME(RpMaterialFields, refCount, rw::Material, refCount), "rw::Material layout differs from rwlayouts.h");
static_assert(sizeof(RpLightFields) == sizeof(rw::Light) && RWLAYOUT_SAME(RpLightFields, object, rw::Light, object.object) && RWLAYOUT_SAME(RpLightFields, inFrame, rw::Light, object.inFrame) && RWLAYOUT_SAME(RpLightFields, syncCB, rw::Light, object.syncCB) && RWLAYOUT_SAME(RpLightFields, radius, rw::Light, radius) && RWLAYOUT_SAME(RpLightFields, color, rw::Light, color) && RWLAYOUT_SAME(RpLightFields, minusCosAngle, rw::Light, minusCosAngle) && RWLAYOUT_SAME(RpLightFields, inWorld, rw::Light, inWorld) && RWLAYOUT_SAME(RpLightFields, clump, rw::Light, clump) && RWLAYOUT_SAME(RpLightFields, inClump, rw::Light, inClump) && RWLAYOUT_SAME(RpLightFields, world, rw::Light, world) && RWLAYOUT_SAME(RpLightFields, originalSync, rw::Light, originalSync), "rw::Light layout differs from rwlayouts.h");
static_assert(sizeof(RwSurfaceProperties) == 12 && offsetof(RwSurfaceProperties, ambient) == 0 && offsetof(RwSurfaceProperties, specular) == 4 && offsetof(RwSurfaceProperties, diffuse) == 8 && sizeof(RwRGBA) == 4 && sizeof(RwRGBAReal) == 16, "librw surface properties or colours differ from their C copies");
static_assert(sizeof(RwSphere) == 16 && offsetof(RwSphere, center) == 0 && offsetof(RwSphere, radius) == 12 && sizeof(RpTriangleFields) == sizeof(rw::Triangle) && RWLAYOUT_SAME(RpTriangleFields, v, rw::Triangle, v) && RWLAYOUT_SAME(RpTriangleFields, matId, rw::Triangle, matId), "rw::Sphere or rw::Triangle layout differs from rwlayouts.h");
static_assert(sizeof(RpMorphTargetFields) == sizeof(rw::MorphTarget) && RWLAYOUT_SAME(RpMorphTargetFields, parent, rw::MorphTarget, parent) && RWLAYOUT_SAME(RpMorphTargetFields, boundingSphere, rw::MorphTarget, boundingSphere) && RWLAYOUT_SAME(RpMorphTargetFields, vertices, rw::MorphTarget, vertices) && RWLAYOUT_SAME(RpMorphTargetFields, normals, rw::MorphTarget, normals), "rw::MorphTarget layout differs from rwlayouts.h");
static_assert(sizeof(RpGeometryFields) == sizeof(rw::Geometry) && RWLAYOUT_SAME(RpGeometryFields, object, rw::Geometry, object) && RWLAYOUT_SAME(RpGeometryFields, flags, rw::Geometry, flags) && RWLAYOUT_SAME(RpGeometryFields, lockedSinceInst, rw::Geometry, lockedSinceInst) && RWLAYOUT_SAME(RpGeometryFields, numTriangles, rw::Geometry, numTriangles) && RWLAYOUT_SAME(RpGeometryFields, numVertices, rw::Geometry, numVertices) && RWLAYOUT_SAME(RpGeometryFields, numMorphTargets, rw::Geometry, numMorphTargets) && RWLAYOUT_SAME(RpGeometryFields, numTexCoordSets, rw::Geometry, numTexCoordSets), "rw::Geometry layout differs from rwlayouts.h");
static_assert(RWLAYOUT_SAME(RpGeometryFields, triangles, rw::Geometry, triangles) && RWLAYOUT_SAME(RpGeometryFields, colors, rw::Geometry, colors) && RWLAYOUT_SAME(RpGeometryFields, texCoords, rw::Geometry, texCoords) && sizeof(((RpGeometryFields*)0)->texCoords) == sizeof(((rw::Geometry*)0)->texCoords) && RWLAYOUT_SAME(RpGeometryFields, morphTargets, rw::Geometry, morphTargets) && RWLAYOUT_SAME(RpGeometryFields, matList.materials, rw::Geometry, matList.materials) && RWLAYOUT_SAME(RpGeometryFields, matList.numMaterials, rw::Geometry, matList.numMaterials) && RWLAYOUT_SAME(RpGeometryFields, matList.space, rw::Geometry, matList.space) && sizeof(((RpGeometryFields*)0)->matList) == sizeof(rw::MaterialList), "rw::Geometry layout differs from rwlayouts.h");
static_assert(RWLAYOUT_SAME(RpGeometryFields, meshHeader, rw::Geometry, meshHeader) && RWLAYOUT_SAME(RpGeometryFields, instData, rw::Geometry, instData) && RWLAYOUT_SAME(RpGeometryFields, refCount, rw::Geometry, refCount) && rwNARWTEXTURECOORDINATEINDEX == 0 && rwTEXTURECOORDINATEINDEX0 == 1, "rw::Geometry layout differs from rwlayouts.h");
static_assert(sizeof(RpClumpFields) == sizeof(rw::Clump) && RWLAYOUT_SAME(RpClumpFields, object, rw::Clump, object) && RWLAYOUT_SAME(RpClumpFields, atomics, rw::Clump, atomics) && RWLAYOUT_SAME(RpClumpFields, lights, rw::Clump, lights) && RWLAYOUT_SAME(RpClumpFields, cameras, rw::Clump, cameras) && RWLAYOUT_SAME(RpClumpFields, world, rw::Clump, world) && RWLAYOUT_SAME(RpClumpFields, inWorld, rw::Clump, inWorld) && sizeof(rw::LinkList) == 2*sizeof(void*), "rw::Clump layout differs from rwlayouts.h");
static_assert(sizeof(RpAtomicFields) == sizeof(rw::Atomic) && RWLAYOUT_SAME(RpAtomicFields, object, rw::Atomic, object.object) && RWLAYOUT_SAME(RpAtomicFields, inFrame, rw::Atomic, object.inFrame) && RWLAYOUT_SAME(RpAtomicFields, syncCB, rw::Atomic, object.syncCB) && RWLAYOUT_SAME(RpAtomicFields, geometry, rw::Atomic, geometry) && RWLAYOUT_SAME(RpAtomicFields, boundingSphere, rw::Atomic, boundingSphere) && RWLAYOUT_SAME(RpAtomicFields, worldBoundingSphere, rw::Atomic, worldBoundingSphere) && RWLAYOUT_SAME(RpAtomicFields, clump, rw::Atomic, clump), "rw::Atomic layout differs from rwlayouts.h");
static_assert(RWLAYOUT_SAME(RpAtomicFields, inClump, rw::Atomic, inClump) && RWLAYOUT_SAME(RpAtomicFields, pipeline, rw::Atomic, pipeline) && RWLAYOUT_SAME(RpAtomicFields, renderCB, rw::Atomic, renderCB) && RWLAYOUT_SAME(RpAtomicFields, world, rw::Atomic, world) && RWLAYOUT_SAME(RpAtomicFields, originalSync, rw::Atomic, originalSync), "rw::Atomic layout differs from rwlayouts.h");
static_assert(sizeof(RpHAnimNodeInfoFields) == sizeof(rw::HAnimNodeInfo) && RWLAYOUT_SAME(RpHAnimNodeInfoFields, id, rw::HAnimNodeInfo, id) && RWLAYOUT_SAME(RpHAnimNodeInfoFields, index, rw::HAnimNodeInfo, index) && RWLAYOUT_SAME(RpHAnimNodeInfoFields, flags, rw::HAnimNodeInfo, flags) && RWLAYOUT_SAME(RpHAnimNodeInfoFields, frame, rw::HAnimNodeInfo, frame), "rw::HAnimNodeInfo layout differs from rwlayouts.h");
static_assert(sizeof(RpHAnimHierarchyFields) == sizeof(rw::HAnimHierarchy) && RWLAYOUT_SAME(RpHAnimHierarchyFields, flags, rw::HAnimHierarchy, flags) && RWLAYOUT_SAME(RpHAnimHierarchyFields, numNodes, rw::HAnimHierarchy, numNodes) && RWLAYOUT_SAME(RpHAnimHierarchyFields, matrices, rw::HAnimHierarchy, matrices) && RWLAYOUT_SAME(RpHAnimHierarchyFields, matricesUnaligned, rw::HAnimHierarchy, matricesUnaligned) && RWLAYOUT_SAME(RpHAnimHierarchyFields, nodeInfo, rw::HAnimHierarchy, nodeInfo) && RWLAYOUT_SAME(RpHAnimHierarchyFields, parentFrame, rw::HAnimHierarchy, parentFrame) && RWLAYOUT_SAME(RpHAnimHierarchyFields, parentHierarchy, rw::HAnimHierarchy, parentHierarchy) && RWLAYOUT_SAME(RpHAnimHierarchyFields, interpolator, rw::HAnimHierarchy, interpolator), "rw::HAnimHierarchy layout differs from rwlayouts.h");
static_assert(sizeof(RpSkinFields) == sizeof(rw::Skin) && RWLAYOUT_SAME(RpSkinFields, numBones, rw::Skin, numBones) && RWLAYOUT_SAME(RpSkinFields, numUsedBones, rw::Skin, numUsedBones) && RWLAYOUT_SAME(RpSkinFields, numWeights, rw::Skin, numWeights) && RWLAYOUT_SAME(RpSkinFields, usedBones, rw::Skin, usedBones) && RWLAYOUT_SAME(RpSkinFields, inverseMatrices, rw::Skin, inverseMatrices) && RWLAYOUT_SAME(RpSkinFields, indices, rw::Skin, indices) && RWLAYOUT_SAME(RpSkinFields, weights, rw::Skin, weights) && RWLAYOUT_SAME(RpSkinFields, boneLimit, rw::Skin, boneLimit), "rw::Skin layout differs from rwlayouts.h");
static_assert(RWLAYOUT_SAME(RpSkinFields, numMeshes, rw::Skin, numMeshes) && RWLAYOUT_SAME(RpSkinFields, rleSize, rw::Skin, rleSize) && RWLAYOUT_SAME(RpSkinFields, remapIndices, rw::Skin, remapIndices) && RWLAYOUT_SAME(RpSkinFields, rleCount, rw::Skin, rleCount) && RWLAYOUT_SAME(RpSkinFields, rle, rw::Skin, rle) && RWLAYOUT_SAME(RpSkinFields, data, rw::Skin, data) && RWLAYOUT_SAME(RpSkinFields, platformData, rw::Skin, platformData) && RWLAYOUT_SAME(RpSkinFields, legacyType, rw::Skin, legacyType) && sizeof(rw::bool32) == 4, "rw::Skin layout differs from rwlayouts.h");
static_assert(sizeof(RwLLLinkFields) == sizeof(rw::LLLink) && RWLAYOUT_SAME(RwLLLinkFields, next, rw::LLLink, next) && RWLAYOUT_SAME(RwLLLinkFields, prev, rw::LLLink, prev) && sizeof(rw::LinkList) == sizeof(rw::LLLink) && offsetof(rw::LinkList, link) == 0 && RWLAYOUT_SAME(RpAtomicFields, inFrame, rw::ObjectWithFrame, inFrame) && offsetof(rw::ObjectWithFrame, object) == 0, "rw::LLLink layout differs from rwlayouts.h");
static_assert(sizeof(RwTexDictionaryFields) == sizeof(rw::TexDictionary) && RWLAYOUT_SAME(RwTexDictionaryFields, object, rw::TexDictionary, object) && RWLAYOUT_SAME(RwTexDictionaryFields, textures, rw::TexDictionary, textures) && RWLAYOUT_SAME(RwTexDictionaryFields, inGlobalList, rw::TexDictionary, inGlobalList), "rw::TexDictionary layout differs from rwlayouts.h");
static_assert(sizeof(RpHAnimInterpolatorFields) == sizeof(rw::AnimInterpolator) && RWLAYOUT_SAME(RpHAnimInterpolatorFields, currentAnim, rw::AnimInterpolator, currentAnim) && RWLAYOUT_SAME(RpHAnimInterpolatorFields, currentTime, rw::AnimInterpolator, currentTime) && RWLAYOUT_SAME(RpHAnimInterpolatorFields, nextFrame, rw::AnimInterpolator, nextFrame) && RWLAYOUT_SAME(RpHAnimInterpolatorFields, maxInterpKeyFrameSize, rw::AnimInterpolator, maxInterpKeyFrameSize) && RWLAYOUT_SAME(RpHAnimInterpolatorFields, currentInterpKeyFrameSize, rw::AnimInterpolator, currentInterpKeyFrameSize) && RWLAYOUT_SAME(RpHAnimInterpolatorFields, currentAnimKeyFrameSize, rw::AnimInterpolator, currentAnimKeyFrameSize) && RWLAYOUT_SAME(RpHAnimInterpolatorFields, numNodes, rw::AnimInterpolator, numNodes), "rw::AnimInterpolator layout differs from rwlayouts.h");
static_assert(RWLAYOUT_SAME(RpHAnimInterpolatorFields, applyCB, rw::AnimInterpolator, applyCB) && RWLAYOUT_SAME(RpHAnimInterpolatorFields, blendCB, rw::AnimInterpolator, blendCB) && RWLAYOUT_SAME(RpHAnimInterpolatorFields, interpCB, rw::AnimInterpolator, interpCB) && RWLAYOUT_SAME(RpHAnimInterpolatorFields, addCB, rw::AnimInterpolator, addCB), "rw::AnimInterpolator layout differs from rwlayouts.h");
static_assert(sizeof(RpHAnimAnimationFields) == sizeof(rw::Animation) && RWLAYOUT_SAME(RpHAnimAnimationFields, interpInfo, rw::Animation, interpInfo) && RWLAYOUT_SAME(RpHAnimAnimationFields, numFrames, rw::Animation, numFrames) && RWLAYOUT_SAME(RpHAnimAnimationFields, flags, rw::Animation, flags) && RWLAYOUT_SAME(RpHAnimAnimationFields, duration, rw::Animation, duration) && RWLAYOUT_SAME(RpHAnimAnimationFields, keyframes, rw::Animation, keyframes) && RWLAYOUT_SAME(RpHAnimAnimationFields, customData, rw::Animation, customData), "rw::Animation layout differs from rwlayouts.h");
static_assert(sizeof(RpHAnimKeyFrameHeaderFields) == sizeof(rw::KeyFrameHeader) && RWLAYOUT_SAME(RpHAnimKeyFrameHeaderFields, prev, rw::KeyFrameHeader, prev) && RWLAYOUT_SAME(RpHAnimKeyFrameHeaderFields, time, rw::KeyFrameHeader, time) && sizeof(RpHAnimInterpFrameHeaderFields) == sizeof(rw::InterpFrameHeader) && RWLAYOUT_SAME(RpHAnimInterpFrameHeaderFields, keyFrame1, rw::InterpFrameHeader, keyFrame1) && RWLAYOUT_SAME(RpHAnimInterpFrameHeaderFields, keyFrame2, rw::InterpFrameHeader, keyFrame2), "rw::KeyFrameHeader or rw::InterpFrameHeader layout differs from rwlayouts.h");
static_assert(sizeof(RtCharsetDescFields) == sizeof(rw::Charset::Desc) && RWLAYOUT_SAME(RtCharsetDescFields, count, rw::Charset::Desc, count) && RWLAYOUT_SAME(RtCharsetDescFields, tileWidth, rw::Charset::Desc, tileWidth) && RWLAYOUT_SAME(RtCharsetDescFields, tileHeight, rw::Charset::Desc, tileHeight) && RWLAYOUT_SAME(RtCharsetDescFields, width, rw::Charset::Desc, width) && RWLAYOUT_SAME(RtCharsetDescFields, height, rw::Charset::Desc, height) && RWLAYOUT_SAME(RtCharsetDescFields, width_internal, rw::Charset::Desc, width_internal) && RWLAYOUT_SAME(RtCharsetDescFields, height_internal, rw::Charset::Desc, height_internal), "rw::Charset::Desc layout differs from rwlayouts.h");
static_assert(sizeof(RtCharsetFields) == sizeof(rw::Charset) && RWLAYOUT_SAME(RtCharsetFields, desc, rw::Charset, desc) && RWLAYOUT_SAME(RtCharsetFields, raster, rw::Charset, raster), "rw::Charset layout differs from rwlayouts.h");
static_assert(sizeof(RpWorldFields) == sizeof(rw::World) && RWLAYOUT_SAME(RpWorldFields, object, rw::World, object) && RWLAYOUT_SAME(RpWorldFields, localLights, rw::World, localLights) && RWLAYOUT_SAME(RpWorldFields, globalLights, rw::World, globalLights) && RWLAYOUT_SAME(RpWorldFields, clumps, rw::World, clumps), "rw::World layout differs from rwlayouts.h");
static_assert(sizeof(RwTextureFields) == sizeof(rw::Texture) && RWLAYOUT_SAME(RwTextureFields, raster, rw::Texture, raster) && RWLAYOUT_SAME(RwTextureFields, dict, rw::Texture, dict) && RWLAYOUT_SAME(RwTextureFields, inDict, rw::Texture, inDict) && sizeof(((RwTextureFields*)0)->inDict) == sizeof(rw::LLLink) && RWLAYOUT_SAME(RwTextureFields, name, rw::Texture, name) && RWLAYOUT_SAME(RwTextureFields, mask, rw::Texture, mask) && RWLAYOUT_SAME(RwTextureFields, filterAddressing, rw::Texture, filterAddressing) && RWLAYOUT_SAME(RwTextureFields, refCount, rw::Texture, refCount) && RWLAYOUT_SAME(RwTextureFields, inGlobalList, rw::Texture, inGlobalList), "rw::Texture layout differs from rwlayouts.h");
#ifdef RW_GL3
static_assert(sizeof(RwGL3ShaderFields) == sizeof(rw::gl3::Shader) && RWLAYOUT_SAME(RwGL3ShaderFields, program, rw::gl3::Shader, program) && RWLAYOUT_SAME(RwGL3ShaderFields, uniformLocations, rw::gl3::Shader, uniformLocations) && RWLAYOUT_SAME(RwGL3ShaderFields, serialNums, rw::gl3::Shader, serialNums) && RWLAYOUT_SAME(RwGL3ShaderFields, numUniforms, rw::gl3::Shader, numUniforms), "rw::gl3::Shader layout differs from rwlayouts.h");
#endif
#endif
//- rouz edit (Claude)
static_assert(sizeof(RwMatrix) == 64 && offsetof(RwMatrix, flags) == 12 && offsetof(RwMatrix, up) == 16 && offsetof(RwMatrix, at) == 32 && offsetof(RwMatrix, pos) == 48, "RwMatrix layout differs from common.h");
static_assert(sizeof(CVector) == sizeof(RwV3d) && offsetof(CVector, x) == offsetof(RwV3d, x) && offsetof(CVector, y) == offsetof(RwV3d, y) && offsetof(CVector, z) == offsetof(RwV3d, z), "CVector layout differs from RwV3d"); // rouz edit (Claude)
static_assert(sizeof(rwFrameList) == sizeof(void *) * 2 && offsetof(rwFrameList, numFrames) == 0 && offsetof(rwFrameList, frames) == sizeof(void *), "rwFrameList layout differs from rwcore.h"); // rouz edit (Claude)
#ifdef LIBRW
static_assert(sizeof(RwVideoMode) == 16 && offsetof(RwVideoMode, depth) == 8 && offsetof(RwVideoMode, flags) == 12 && sizeof(RwSubSystemInfo) == 80 && rwVIDEOMODEEXCLUSIVE == 1, "RwVideoMode and RwSubSystemInfo layout differs from the C copies in rwplcore.h"); // rouz edit (Claude)
#endif
#if defined RW_GL3 && !defined LIBRW_SDL2
static_assert(offsetof(rw::EngineOpenParams, window) == 0 && offsetof(rw::EngineOpenParams, width) == sizeof(void *) && offsetof(rw::EngineOpenParams, height) == sizeof(void *) + 4 && offsetof(rw::EngineOpenParams, windowtitle) == sizeof(void *) + 8 && sizeof(rw::EngineOpenParams) == sizeof(void *) * 2 + 8, "rw::EngineOpenParams layout differs from the C copy in glfw.c"); // rouz edit (Claude)
#endif
//- rouz edit (Claude)
