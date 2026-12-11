//+ rouz edit (ChatGPT)
#pragma once
#include "ColLine.h"
#include "CollisionVector_native.h"
#include "VuVector.h"
#ifdef __cplusplus // rouz edit (Claude)
static inline CVuVector ColLine_ToVu(const CColLine &line,unsigned endpoint)
{
    // Preserve every quadword bit including the original fourth lane
    CVuVector value;
    memcpy(&value,(const unsigned char*)&line+endpoint*16,16);
    return value;
}
#endif // rouz edit (Claude)
//- rouz edit (ChatGPT)
