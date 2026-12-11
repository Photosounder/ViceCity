//+ rouz edit (ChatGPT)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CAnimBlendClumpData CAnimBlendClumpData;
typedef struct CAnimBlendHierarchy CAnimBlendHierarchy;
#endif // rouz edit (Claude)
#include "AnimBlendAssociation.h"
#include "AnimBlendClumpData.h"
#ifdef __cplusplus
extern "C" {
#endif
CAnimBlendClumpData *AnimAssociation_HostClumpData(void *clump);
AnimBlendFrameData *AnimAssociation_HostFindFrame(void *clump,const char *name);
AnimBlendFrameData *AnimAssociation_HostFindBone(void *clump,uint32_t tag);
void AnimAssociation_HostUncompressAnimation(CAnimBlendHierarchy *hierarchy);
#ifdef __cplusplus
}
#endif
//- rouz edit (ChatGPT)
