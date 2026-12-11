#pragma once

#include <rphanim.h>

//struct RpSkin;
#ifdef __cplusplus // rouz edit (Claude)
typedef rw::Skin RpSkin;
#endif // rouz edit (Claude)
//+ rouz edit (Claude)
// C linkage for the RenderWare API, so C files call it through these same declarations
#ifdef __cplusplus
extern "C" {
#endif
//- rouz edit (Claude)

struct RwMatrixWeights
{
	RwReal w0;
	RwReal w1;
	RwReal w2;
	RwReal w3;
};
#ifndef __cplusplus // rouz edit (Claude)
typedef struct RwMatrixWeights RwMatrixWeights;
#endif // rouz edit (Claude)

RwBool RpSkinPluginAttach(void);

RwUInt32 RpSkinGetNumBones( RpSkin *skin );
const RwMatrixWeights *RpSkinGetVertexBoneWeights( RpSkin *skin );
const RwUInt32 *RpSkinGetVertexBoneIndices( RpSkin *skin );
const RwMatrix *RpSkinGetSkinToBoneMatrices( RpSkin *skin );

RpSkin *RpSkinGeometryGetSkin( RpGeometry *geometry );

RpAtomic *RpSkinAtomicSetHAnimHierarchy( RpAtomic *atomic, RpHAnimHierarchy *hierarchy );
RpHAnimHierarchy *RpSkinAtomicGetHAnimHierarchy( const RpAtomic *atomic );

//+ rouz edit (Claude)
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
