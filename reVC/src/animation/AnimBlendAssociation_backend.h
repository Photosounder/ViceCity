//+ rouz edit (ChatGPT)
#pragma once
typedef struct CAnimBlendClumpData CAnimBlendClumpData;
typedef struct CAnimBlendHierarchy CAnimBlendHierarchy;
#include "AnimBlendAssociation.h"
#include "AnimBlendClumpData.h"
CAnimBlendClumpData *AnimAssociation_HostClumpData(void *clump);
AnimBlendFrameData *AnimAssociation_HostFindFrame(void *clump,const char *name);
AnimBlendFrameData *AnimAssociation_HostFindBone(void *clump,uint32_t tag);
void AnimAssociation_HostUncompressAnimation(CAnimBlendHierarchy *hierarchy);
//- rouz edit (ChatGPT)
