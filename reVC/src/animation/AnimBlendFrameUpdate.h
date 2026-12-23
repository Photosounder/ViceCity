//+ rouz edit (ChatGPT)
#pragma once
typedef struct CAnimBlendClumpData CAnimBlendClumpData;
typedef struct CAnimBlendNode CAnimBlendNode;
#include "AnimBlendNode.h"
#include "AnimBlendFrameData.h"
struct CAnimBlendClumpData;
typedef struct AnimBlendFrameUpdateData {
    int foobar;
    CAnimBlendNode *nodes[16];
} AnimBlendFrameUpdateData;
extern struct CAnimBlendClumpData *gpAnimBlendClump;
void FrameUpdateCallBackNonSkinned(AnimBlendFrameData *frame,void *arg);
void FrameUpdateCallBackWithVelocityExtractionNonSkinned(AnimBlendFrameData *frame,void *arg);
void FrameUpdateCallBackWith3dVelocityExtractionNonSkinned(AnimBlendFrameData *frame,void *arg);
void FrameUpdateCallBackSkinned(AnimBlendFrameData *frame,void *arg);
void FrameUpdateCallBackWithVelocityExtractionSkinned(AnimBlendFrameData *frame,void *arg);
void FrameUpdateCallBackWith3dVelocityExtractionSkinned(AnimBlendFrameData *frame,void *arg);
void FrameUpdateCallBackOffscreen(AnimBlendFrameData *frame,void *arg);
void FrameUpdateCallBackNonSkinnedCompressed(AnimBlendFrameData *frame,void *arg);
void FrameUpdateCallBackSkinnedCompressed(AnimBlendFrameData *frame,void *arg);
//- rouz edit (ChatGPT)
