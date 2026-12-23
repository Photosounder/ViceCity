//+ rouz edit (ChatGPT)
#pragma once
#include "AnimBlendFrameData.h"
#include <string.h>
#include <rphanim.h> // rouz edit (Claude)
static inline RpHAnimStdInterpFrame *AnimBlendFrame_GetHAnim(const AnimBlendFrameData *value) // rouz edit (Claude)
{
    // Keep writes through the actual live SDK pose object
    return (RpHAnimStdInterpFrame*)value->hanimFrame;
}
//- rouz edit (ChatGPT)
