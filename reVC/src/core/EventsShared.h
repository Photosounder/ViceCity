//+ rouz edit (ChatGPT)
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "config.h"
#ifdef __cplusplus
class CEntity;class CPed;
#else
typedef struct CEntity CEntity;typedef struct CPed CPed;
#endif
typedef struct EventsVector {float x,y,z;} EventsVector;
#ifdef __cplusplus
//+ rouz edit (Claude)
// Plain copy of a native vector for C++ callers (formerly in EventList.cpp)
static inline EventsVector Events_VectorFromNative(const CVector &v)
{
    EventsVector result={v.x,v.y,v.z};return result;
}
//- rouz edit (Claude)
#endif
//- rouz edit (ChatGPT)
