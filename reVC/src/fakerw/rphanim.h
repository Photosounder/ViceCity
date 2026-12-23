#pragma once

#include "rtquat.h"

//struct RpHAnimHierarchy;
#ifdef __cplusplus // rouz edit (Claude)
typedef rw::HAnimHierarchy RpHAnimHierarchy;
#endif // rouz edit (Claude)
//+ rouz edit (Claude)
// C linkage for the RenderWare API, so C files call it through these same declarations
#ifdef __cplusplus
extern "C" {
#endif
//- rouz edit (Claude)
//struct RpHAnimAnimation;
#ifdef __cplusplus // rouz edit (Claude)
typedef rw::Animation RpHAnimAnimation;
#else // rouz edit (Claude)
typedef struct RpHAnimAnimation RpHAnimAnimation;
#endif // rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude): C takes this from RwConstants.h
#define rpHANIMSTDKEYFRAMETYPEID 0x1
#endif // rouz edit (Claude)

// same as rw::HAnimKeyFrame, but we need RtQuat in this one
#ifndef __cplusplus // rouz edit (Claude)
typedef struct RpHAnimStdKeyFrame RpHAnimStdKeyFrame;
typedef struct RpHAnimStdInterpFrame RpHAnimStdInterpFrame;
#endif // rouz edit (Claude)
struct RpHAnimStdKeyFrame
{
	RpHAnimStdKeyFrame *prevFrame;
	RwReal        time;
	RtQuat           q;
	RwV3d            t;
};
// same story, this one only exists in later RW versions
// but we need it for 64 bit builds because offset and size differs!
struct RpHAnimStdInterpFrame
{
	RpHAnimStdKeyFrame *keyFrame1;
	RpHAnimStdKeyFrame *keyFrame2;
	RtQuat           q;
	RwV3d            t;
};

#ifdef __cplusplus // rouz edit (Claude)
enum RpHAnimHierarchyFlag
{
	rpHANIMHIERARCHYSUBHIERARCHY =              rw::HAnimHierarchy::SUBHIERARCHY,
	rpHANIMHIERARCHYNOMATRICES =                rw::HAnimHierarchy::NOMATRICES,

	rpHANIMHIERARCHYUPDATEMODELLINGMATRICES = rw::HAnimHierarchy::UPDATEMODELLINGMATRICES,
	rpHANIMHIERARCHYUPDATELTMS =              rw::HAnimHierarchy::UPDATELTMS,
	rpHANIMHIERARCHYLOCALSPACEMATRICES =      rw::HAnimHierarchy::LOCALSPACEMATRICES
};
#else // rouz edit (Claude)
typedef int RpHAnimHierarchyFlag; // rouz edit (Claude): constants in RwConstants.h
#endif // rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude): C takes these from RwConstants.h
#define rpHANIMPOPPARENTMATRIX      rw::HAnimHierarchy::POP
#define rpHANIMPUSHPARENTMATRIX     rw::HAnimHierarchy::PUSH
#endif // rouz edit (Claude)

RwBool RpHAnimPluginAttach(void);

RwBool RpHAnimFrameSetID(RwFrame *frame, RwInt32 id);
RwInt32 RpHAnimFrameGetID(RwFrame *frame);

RwInt32 RpHAnimIDGetIndex(RpHAnimHierarchy *hierarchy, RwInt32 ID);

RwBool RpHAnimFrameSetHierarchy(RwFrame *frame, RpHAnimHierarchy *hierarchy);
RpHAnimHierarchy *RpHAnimFrameGetHierarchy(RwFrame *frame);

RpHAnimHierarchy *RpHAnimHierarchySetFlags(RpHAnimHierarchy *hierarchy, RpHAnimHierarchyFlag flags);
RpHAnimHierarchyFlag RpHAnimHierarchyGetFlags(RpHAnimHierarchy *hierarchy);

RwBool RpHAnimHierarchySetCurrentAnim(RpHAnimHierarchy *hierarchy, RpHAnimAnimation *anim);
RwBool RpHAnimHierarchySetCurrentAnimTime(RpHAnimHierarchy *hierarchy, RwReal time);
RwBool RpHAnimHierarchySubAnimTime(RpHAnimHierarchy *hierarchy, RwReal time);
RwBool RpHAnimHierarchyAddAnimTime(RpHAnimHierarchy *hierarchy, RwReal time);

RwMatrix *RpHAnimHierarchyGetMatrixArray(RpHAnimHierarchy *hierarchy);
RwBool RpHAnimHierarchyUpdateMatrices(RpHAnimHierarchy *hierarchy);
RwInt32 RpHAnimHierarchyGetNodeID(RpHAnimHierarchy *hierarchy, RwInt32 index); // rouz edit (Claude): HIERNODEID for C
void RpHAnimHierarchyDestroyCurrentAnim(RpHAnimHierarchy *hierarchy); // rouz edit (Claude): destroys and clears the interpolator's current animation
void *RpHAnimHierarchyGetInterpFrame(RpHAnimHierarchy *hierarchy, RwInt32 index); // rouz edit (Claude): rpHANIMHIERARCHYGETINTERPFRAME for C

#define rpHANIMHIERARCHYGETINTERPFRAME( hierarchy, nodeIndex )    \
        ( (void *)( ( (RwUInt8 *)&(hierarchy->interpolator[1]) +                \
                      ((nodeIndex) *                               \
                       hierarchy->interpolator->currentInterpKeyFrameSize) ) ) )


RpHAnimAnimation *RpHAnimAnimationCreate(RwInt32 typeID, RwInt32 numFrames, RwInt32 flags, RwReal duration);
RpHAnimAnimation  *RpHAnimAnimationDestroy(RpHAnimAnimation *animation);
RpHAnimAnimation  *RpHAnimAnimationStreamRead(RwStream *stream);

//+ rouz edit (Claude)
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
