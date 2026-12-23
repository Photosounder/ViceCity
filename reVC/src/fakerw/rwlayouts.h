//+ rouz edit (Claude)
// librw's object layouts as plain structs, the C view of RwObject, RwFrame, RwCamera, RwTexture, RpMaterial, RpLight, RpTriangle, RpMorphTarget, RpGeometry, RpClump, RpAtomic, RpHAnimHierarchy, RpSkin, RwTexDictionary, RtCharset, RpWorld and librw's rw::AnimInterpolator, rw::Animation, rw::KeyFrameHeader, rw::InterpFrameHeader and rw::gl3::Shader, checked against librw in RwHelper_native.cpp
#pragma once
#include <stddef.h>

// librw's rw::Object
struct RwObjectFields { RwUInt8 type, subType, flags, privateFlags; void *parent; };

// librw's rw::LLLink, also its rw::LinkList which is one LLLink heading the list
struct RwLLLinkFields { struct RwLLLinkFields *next, *prev; };

// librw's LLLinkGetData, the struct holding a link
#define RWLLLINK_DATA(lnk, type, field) ((type*)((char*)(lnk) - offsetof(type, field)))

// librw's rw::Frame
struct RwFrameFields {
	struct RwObjectFields object;
	struct RwLLLinkFields inDirtyList;
	struct RwLLLinkFields objectList;
	RwMatrix matrix, ltm;
	struct RwFrameFields *child, *next, *root;
};

// librw's rw::Camera, with its rw::ObjectWithFrame flattened and the parts C doesn't use left untyped
struct RwCameraFields {
	struct RwObjectFields object;
	struct RwLLLinkFields inFrame;
	void *syncCB;
	void (*beginUpdateCB)(struct RwCameraFields *camera), (*endUpdateCB)(struct RwCameraFields *camera);
	RwV2d viewWindow, viewOffset;
	RwReal nearPlane, farPlane, fogPlane;
	RwInt32 projection;
	RwMatrix viewMatrix;
	RwReal zScale, zShift;
	struct { RwReal normal[3], distance; RwUInt8 closestX, closestY, closestZ; } frustumPlanes[6];
	RwV3d frustumCorners[8];
	RwV3d frustumBoundBox[2];
	RwRaster *frameBuffer, *zBuffer;
	RwReal devView[16], devProj[16];
	void *clump;
	struct RwLLLinkFields inClump;
	void *world, *originalSync, *originalBeginUpdate, *originalEndUpdate;
};

// librw's rw::Texture, with its dictionary left untyped
struct RwTextureFields {
	RwRaster *raster;
	void *dict;
	struct RwLLLinkFields inDict;
	char name[32], mask[32];
	RwUInt32 filterAddressing;	// VVVVUUUU FFFFFFFF
	RwInt32 refCount;
	struct RwLLLinkFields inGlobalList;
};

#ifndef __cplusplus
// librw's rw::SurfaceProperties, which C++ uses directly
typedef struct RwSurfaceProperties { RwReal ambient, specular, diffuse; } RwSurfaceProperties;
#endif

// librw's rw::Material, with its texture and pipeline left untyped
struct RpMaterialFields {
	void *texture;
	RwRGBA color;
	RwSurfaceProperties surfaceProps;
	void *pipeline;
	RwInt32 refCount;
};

// librw's rw::Light, with its rw::ObjectWithFrame flattened and its links left untyped
struct RpLightFields {
	struct RwObjectFields object;
	struct RwLLLinkFields inFrame;
	void *syncCB;
	RwReal radius;
	RwRGBAReal color;
	RwReal minusCosAngle;
	struct RwLLLinkFields inWorld;
	void *clump;
	struct RwLLLinkFields inClump;
	void *world;
	void *originalSync;
};

// librw's rw::TexDictionary
struct RwTexDictionaryFields {
	struct RwObjectFields object;
	struct RwLLLinkFields textures;
	struct RwLLLinkFields inGlobalList;
};

// librw's rw::HAnimNodeInfo
struct RpHAnimNodeInfoFields {
	RwInt32 id, index, flags;
	struct RwFrameFields *frame;
};

// librw's rw::AnimInterpolator, followed in memory by its interpolated frames
struct RpHAnimInterpolatorFields {
	void *currentAnim;
	RwReal currentTime;
	void *nextFrame;
	RwInt32 maxInterpKeyFrameSize, currentInterpKeyFrameSize, currentAnimKeyFrameSize, numNodes;
	void *applyCB, *blendCB, *interpCB, *addCB;
};

// librw's rw::Animation, with its interpolator info left untyped
struct RpHAnimAnimationFields {
	void *interpInfo;
	RwInt32 numFrames, flags;
	RwReal duration;
	void *keyframes, *customData;
};

// librw's rw::KeyFrameHeader and rw::InterpFrameHeader, the start of every keyframe and interpolated frame
struct RpHAnimKeyFrameHeaderFields { struct RpHAnimKeyFrameHeaderFields *prev; RwReal time; };
struct RpHAnimInterpFrameHeaderFields { struct RpHAnimKeyFrameHeaderFields *keyFrame1, *keyFrame2; };

// librw's rw::HAnimHierarchy
struct RpHAnimHierarchyFields {
	RwInt32 flags, numNodes;
	RwMatrix *matrices;
	void *matricesUnaligned;
	struct RpHAnimNodeInfoFields *nodeInfo;
	struct RwFrameFields *parentFrame;
	struct RpHAnimHierarchyFields *parentHierarchy;
	struct RpHAnimInterpolatorFields *interpolator;
};

// librw's rw::Skin, with its split skin data left untyped
struct RpSkinFields {
	RwInt32 numBones, numUsedBones, numWeights;
	RwUInt8 *usedBones;
	RwReal *inverseMatrices;
	RwUInt8 *indices;
	RwReal *weights;
	RwInt32 boneLimit, numMeshes, rleSize;
	void *remapIndices, *rleCount, *rle;
	RwUInt8 *data;
	void *platformData;
	RwInt32 legacyType;
};

#ifndef __cplusplus
// librw's rw::Sphere, which C++ uses directly
typedef struct RwSphere { RwV3d center; RwReal radius; } RwSphere;
#endif

// librw's rw::Triangle
struct RpTriangleFields { RwUInt16 v[3]; RwUInt16 matId; };

// librw's rw::MorphTarget
struct RpMorphTargetFields {
	void *parent;
	RwSphere boundingSphere;
	RwV3d *vertices, *normals;
};

// librw's rw::Geometry, with its texture coordinates, meshes and instance data left untyped
struct RpGeometryFields {
	struct RwObjectFields object;
	RwUInt32 flags;
	RwUInt16 lockedSinceInst;
	RwInt32 numTriangles, numVertices, numMorphTargets, numTexCoordSets;
	struct RpTriangleFields *triangles;
	RwRGBA *colors;
	void *texCoords[8];
	struct RpMorphTargetFields *morphTargets;
	struct { struct RpMaterialFields **materials; RwInt32 numMaterials, space; } matList;
	void *meshHeader, *instData;
	RwInt32 refCount;
};

// librw's rw::Clump
struct RpClumpFields {
	struct RwObjectFields object;
	struct RwLLLinkFields atomics, lights, cameras;
	void *world;
	struct RwLLLinkFields inWorld;
};

// librw's rw::Atomic, with its rw::ObjectWithFrame flattened and the parts C doesn't use left untyped
struct RpAtomicFields {
	struct RwObjectFields object;
	struct RwLLLinkFields inFrame;
	void *syncCB;
	struct RpGeometryFields *geometry;
	RwSphere boundingSphere, worldBoundingSphere;
	struct RpClumpFields *clump;
	struct RwLLLinkFields inClump;
	void *pipeline;
	void (*renderCB)(struct RpAtomicFields *atomic);
	void *world;
	void *originalSync;
};

// librw's rw::Charset::Desc
struct RtCharsetDescFields {
	RwInt32 count;	// num of chars
	RwInt32 tileWidth, tileHeight;	// chars in raster
	RwInt32 width, height;	// of char
	RwInt32 width_internal, height_internal;	// + border
};

// librw's rw::Charset
struct RtCharsetFields {
	struct RtCharsetDescFields desc;
	void *raster;
};

// librw's rw::World, used through casts since C keeps RpWorld opaque
struct RpWorldFields {
	struct RwObjectFields object;
	struct RwLLLinkFields localLights, globalLights, clumps;
};

// librw's rw::gl3::Shader, GLuint and GLint being unsigned int and int
struct RwGL3ShaderFields { unsigned int program; int *uniformLocations; RwUInt32 *serialNums; RwInt32 numUniforms; };
//- rouz edit (Claude)
