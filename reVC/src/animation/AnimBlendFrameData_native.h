//+ rouz edit (ChatGPT)
#pragma once
#include "AnimBlendFrameData.h"
#include <string.h>
#ifdef __cplusplus // rouz edit (Claude)
static inline RwFrame *AnimBlendFrame_GetFrame(const AnimBlendFrameData *value)
{
    // Recover the original SDK object without introducing a synthetic frame view
    return static_cast<RwFrame*>(value->frame);
}
#endif // rouz edit (Claude)
#ifdef __cplusplus // rouz edit (Claude)
static inline RpHAnimStdInterpFrame *AnimBlendFrame_GetHAnim(const AnimBlendFrameData *value)
{
    // Keep writes through the actual live SDK pose object
    return static_cast<RpHAnimStdInterpFrame*>(value->hanimFrame);
}
#else // rouz edit (Claude)
#include <rphanim.h> // rouz edit (Claude)
static inline RpHAnimStdInterpFrame *AnimBlendFrame_GetHAnim(const AnimBlendFrameData *value) // rouz edit (Claude)
{
    // Keep writes through the actual live SDK pose object
    return (RpHAnimStdInterpFrame*)value->hanimFrame;
}
#endif // rouz edit (Claude)
#ifdef __cplusplus // rouz edit (Claude)
static inline KeyFrameVector3 AnimBlendFrame_FromNativePosition(const RwV3d &value)
{
    // Transfer all native reset-position coordinate bits without arithmetic
    KeyFrameVector3 result;memcpy(&result.x,&value.x,4);memcpy(&result.y,&value.y,4);memcpy(&result.z,&value.z,4);return result;
}
#endif // rouz edit (Claude)
//- rouz edit (ChatGPT)
