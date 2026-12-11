//+ rouz edit (ChatGPT)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CColPoint CColPoint;
#endif // rouz edit (Claude)
#include "SurfaceTable.h"
#ifdef __cplusplus
extern "C" {
#endif
uint8_t SurfaceTable_BackendSurfaceA(const CColPoint *point);
uint8_t SurfaceTable_BackendSurfaceB(const CColPoint *point);
#ifdef __cplusplus
}
#endif
//- rouz edit (ChatGPT)
