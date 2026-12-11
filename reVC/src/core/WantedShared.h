//+ rouz edit (ChatGPT)
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "config.h"
#include "AudioCrimes.h"
#ifdef __cplusplus
class CVector;class CPed;class CVehicle;class CCopPed;
#else
typedef struct CVector CVector;typedef struct CPed CPed;typedef struct CVehicle CVehicle;typedef struct CCopPed CCopPed;
#endif
typedef AudioCrimePosition WantedVector;
typedef struct WantedPositionRef {const WantedVector *plain;const CVector *native;} WantedPositionRef;
#ifdef __cplusplus
//+ rouz edit (Claude)
// Native vector helpers for C++ callers (formerly in Wanted.cpp); the reference points at the caller's vector
static inline WantedVector Wanted_VectorFromNative(const CVector &value)
{
    WantedVector result={value.x,value.y,value.z};return result;
}
static inline WantedPositionRef Wanted_ReferenceNative(const CVector &value)
{
    WantedPositionRef result={NULL,&value};return result;
}
//- rouz edit (Claude)
#endif
//- rouz edit (ChatGPT)
