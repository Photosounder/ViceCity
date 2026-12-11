#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CPool CPool;
#endif // rouz edit (Claude)

#include "templates.h"

#include "ColDef.h"

//+ rouz edit (Claude)
// Formerly the static class CColStore, now C globals and functions shared with C
#ifdef __cplusplus
extern "C" {
#endif
extern CPool * ColStore_ms_pColPool;
void ColStore_Initialise(void);
void ColStore_Shutdown(void);
int ColStore_AddColSlot(const char *name);
void ColStore_RemoveColSlot(int32 slot);
int ColStore_FindColSlot(const char *name);
char *ColStore_GetColName(int32 slot);
void ColStore_IncludeModelIndex(int32 slot, int32 modelIndex);
bool ColStore_LoadCol(int32 storeID, uint8 *buffer, int32 bufsize);
void ColStore_RemoveCol(int32 slot);
void ColStore_LoadAllCollision(void);
void ColStore_RemoveAllCollision(void);
CRect *ColStore_GetBoundingBoxP(int32 slot);
void ColStore_AddCollisionNeededAtPosnP(const CVector2D *pos);
void ColStore_LoadCollisionP(const CVector2D *pos);
void ColStore_RequestCollisionP(const CVector2D *pos);
void ColStore_EnsureCollisionIsInMemoryP(const CVector2D *pos);
bool ColStore_HasCollisionLoadedP(const CVector2D *pos);
static inline ColDef *ColStore_GetSlot(int slot) {
	assert(slot >= 0);
	assert(ColStore_ms_pColPool);
	assert(slot < CPool_GetSize(ColStore_ms_pColPool));
	return ((ColDef*)CPool_GetSlot(ColStore_ms_pColPool, slot));
}
#ifdef __cplusplus
}
// Reference forms of the C functions above, for C++ callers
static inline CRect &ColStore_GetBoundingBox(int32 slot) { return *ColStore_GetBoundingBoxP(slot); }
static inline void ColStore_AddCollisionNeededAtPosn(const CVector2D &pos) { ColStore_AddCollisionNeededAtPosnP(&pos); }
static inline void ColStore_LoadCollision(const CVector2D &pos) { ColStore_LoadCollisionP(&pos); }
static inline void ColStore_RequestCollision(const CVector2D &pos) { ColStore_RequestCollisionP(&pos); }
static inline void ColStore_EnsureCollisionIsInMemory(const CVector2D &pos) { ColStore_EnsureCollisionIsInMemoryP(&pos); }
static inline bool ColStore_HasCollisionLoaded(const CVector2D &pos) { return ColStore_HasCollisionLoadedP(&pos); }
#endif
//- rouz edit (Claude)
