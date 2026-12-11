//+ rouz edit (ChatGPT)
#pragma once
#include <stdint.h> // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CObject CObject;
typedef struct CPed CPed;
typedef struct CVehicle CVehicle;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CPool CPool;
#endif // rouz edit (Claude)

//+ rouz edit (ChatGPT)
#include "Pool.h"
#ifdef __cplusplus
extern "C" {
#endif
CPool *CPools_GetAudioScriptObjectPool(void);
CPool *CPools_GetPtrNodePool(void);
CPool *CPools_GetEntryInfoNodePool(void);
CPool *CPools_GetPedPool(void); // rouz edit (ChatGPT)
CPool *CPools_GetVehiclePool(void); // rouz edit (ChatGPT)
CPool *CPools_GetObjectPool(void); // rouz edit (ChatGPT)
#ifdef __cplusplus
}
//- rouz edit (ChatGPT)

#include "templates.h"
#include "Lists.h"
#include "Treadable.h"
#include "Object.h"
#include "CutsceneObject.h"
#include "PlayerPed.h"
#include "Automobile.h"
#include "DummyPed.h"
#include "AudioScriptObject.h"
#endif // rouz edit (Claude): only the includes are C++, the pool types and Pools_ functions are shared with C

//+ rouz edit (ChatGPT)
typedef CPool CCPtrNodePool;
typedef CPool CEntryInfoNodePool;
typedef CPool CPedPool;
typedef CPool CVehiclePool;
typedef CPool CBuildingPool;
typedef CPool CTreadablePool;
typedef CPool CObjectPool;
typedef CPool CDummyPool;
typedef CPool CAudioScriptObjectPool;
typedef CPool CColModelPool;
//- rouz edit (ChatGPT)

//+ rouz edit (Claude)
// Formerly the static class CPools, now C globals and functions shared with C
#ifdef __cplusplus
extern "C" {
#endif
extern CCPtrNodePool * Pools_ms_pPtrNodePool;
extern CEntryInfoNodePool * Pools_ms_pEntryInfoNodePool;
extern CPedPool * Pools_ms_pPedPool;
extern CVehiclePool * Pools_ms_pVehiclePool;
extern CBuildingPool * Pools_ms_pBuildingPool;
extern CTreadablePool * Pools_ms_pTreadablePool;
extern CObjectPool * Pools_ms_pObjectPool;
extern CDummyPool * Pools_ms_pDummyPool;
extern CAudioScriptObjectPool * Pools_ms_pAudioScriptObjectPool;
extern CColModelPool * Pools_ms_pColModelPool;
void Pools_Initialise(void);
void Pools_ShutDown(void);
int32_t Pools_GetPedRef(CPed *ped);
CPed *Pools_GetPed(int32_t handle);
int32_t Pools_GetVehicleRef(CVehicle *vehicle);
CVehicle *Pools_GetVehicle(int32_t handle);
int32_t Pools_GetObjectRef(CObject *object);
CObject *Pools_GetObject(int32_t handle);
void Pools_CheckPoolsEmpty();
void Pools_MakeSureSlotInObjectPoolIsEmpty(int32_t slot);
void Pools_LoadObjectPool(uint8_t *buf, uint32_t size);
void Pools_LoadPedPool(uint8_t *buf, uint32_t size);
void Pools_LoadVehiclePool(uint8_t *buf, uint32_t size);
void Pools_SaveObjectPool(uint8_t *buf, uint32_t *size);
void Pools_SavePedPool(uint8_t *buf, uint32_t *size);
void Pools_SaveVehiclePool(uint8_t *buf, uint32_t *size);
//+ rouz edit (Claude)
// C++ class sizes and save dispatch, in EntityDispatch.cpp
void Pools_GetEntrySizes(uint32_t *ped, uint32_t *vehicle, uint32_t *building, uint32_t *treadable, uint32_t *object, uint32_t *dummy);
uint32_t Pools_PlayerPedSaveSize(void);
uint32_t Pools_AutomobileSaveSize(void);
uint32_t Pools_BoatSaveSize(void);
uint32_t Pools_BikeSaveSize(void);
void Vehicle_SaveToBuf(CVehicle *vehicle, uint8_t **buf);
void Vehicle_LoadFromBuf(CVehicle *vehicle, uint8_t **buf);
void Ped_SaveToBuf(CPed *ped, uint8_t **buf);
void Ped_LoadFromBuf(CPed *ped, uint8_t **buf);
//- rouz edit (Claude)
#ifdef __cplusplus
}
#endif
// Pool getters, plain C (rouz edit (Claude): moved out of the C++-only part)
static inline CCPtrNodePool *Pools_GetPtrNodePool(void) { return Pools_ms_pPtrNodePool; }
static inline CEntryInfoNodePool *Pools_GetEntryInfoNodePool(void) { return Pools_ms_pEntryInfoNodePool; }
static inline CPedPool *Pools_GetPedPool(void) { return Pools_ms_pPedPool; }
static inline CVehiclePool *Pools_GetVehiclePool(void) { return Pools_ms_pVehiclePool; }
static inline CBuildingPool *Pools_GetBuildingPool(void) { return Pools_ms_pBuildingPool; }
static inline CTreadablePool *Pools_GetTreadablePool(void) { return Pools_ms_pTreadablePool; }
static inline CObjectPool *Pools_GetObjectPool(void) { return Pools_ms_pObjectPool; }
static inline CDummyPool *Pools_GetDummyPool(void) { return Pools_ms_pDummyPool; }
static inline CAudioScriptObjectPool *Pools_GetAudioScriptObjectPool(void) { return Pools_ms_pAudioScriptObjectPool; }
static inline CColModelPool *Pools_GetColModelPool(void) { return Pools_ms_pColModelPool; }
//- rouz edit (Claude)
//- rouz edit (ChatGPT)
