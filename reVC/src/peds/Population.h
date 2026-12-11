#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CDummyObject CDummyObject;
typedef struct CObject CObject;
typedef struct CPed CPed;
typedef struct CVehicle CVehicle;
#endif // rouz edit (Claude)
#include "PopulationLimits.h" // rouz edit (ChatGPT)
#include "PopulationGroups.h" // rouz edit (ChatGPT)
#include "PopulationCounts.h" // rouz edit (ChatGPT)

#include "Game.h"
#include "PedType.h"

#ifdef __cplusplus // rouz edit (Claude)
class CPed;
class CVehicle;
class CDummyObject;
class CObject;
#endif // rouz edit (Claude)

//+ rouz edit (Claude)
// Formerly the static class CPopulation, now C globals and functions shared with C
#ifdef __cplusplus
extern "C" {
#endif
void Population_DealWithZoneChange(eLevelName oldLevel, eLevelName newLevel, bool);
CPed *Population_AddPedInCar(CVehicle *car, bool isDriver);
void Population_RemovePed(CPed *ent);
void Population_AddToPopulation(float, float, float, float);
void Population_ManagePopulation(void);
void Population_MoveCarsAndPedsOutOfAbandonedZones(void);
void Population_ConvertToRealObject(CDummyObject*);
void Population_ConvertToDummyObject(CObject*);
void Population_ConvertAllObjectsToDummyObjects(void);
bool Population_TestRoomForDummyObject(CObject*);
bool Population_TestSafeForRealObject(CDummyObject*);
void Population_RemovePedsIfThePoolGetsFull(void);
void Population_PlaceCouple(ePedType, int32, ePedType, int32, CVector);
CPed *Population_AddPedP(int32 pedType, uint32 mi, const CVector *coors, int32 modifier); // rouz edit (Claude): pointer version for C
//+ rouz edit (Claude): pointer versions for C
bool Population_IsSkateableP(const CVector *pos);
void Population_PlaceGangMembersP(ePedType pedType, int32 pedAmount, const CVector *coors);
void Population_PlaceGangMembersInFormationP(ePedType pedType, int32 pedAmount, const CVector *coors);
void Population_PlaceGangMembersInCircleP(ePedType pedType, int32 pedAmount, const CVector *coors);
void Population_PlaceMallPedsAsStationaryGroupP(const CVector *coors, int32 group);
CPed *Population_AddDeadPedInFrontOfCarP(const CVector *pos, CVehicle *pCulprit);
//- rouz edit (Claude)
#ifdef __cplusplus
}
// The reference versions for the C++ files, calling the C implementations
static inline CPed *Population_AddPed(ePedType pedType, uint32 mi, CVector const &coors, int32 modifier = 0) { return Population_AddPedP(pedType, mi, &coors, modifier); }
static inline bool Population_IsSkateable(CVector const &pos) { return Population_IsSkateableP(&pos); }
static inline void Population_PlaceGangMembers(ePedType pedType, int32 pedAmount, CVector const &coors) { Population_PlaceGangMembersP(pedType, pedAmount, &coors); }
static inline void Population_PlaceGangMembersInFormation(ePedType pedType, int32 pedAmount, CVector const &coors) { Population_PlaceGangMembersInFormationP(pedType, pedAmount, &coors); }
static inline void Population_PlaceGangMembersInCircle(ePedType pedType, int32 pedAmount, CVector const &coors) { Population_PlaceGangMembersInCircleP(pedType, pedAmount, &coors); }
static inline void Population_PlaceMallPedsAsStationaryGroup(CVector const &coors, int32 group) { Population_PlaceMallPedsAsStationaryGroupP(&coors, group); }
static inline CPed *Population_AddDeadPedInFrontOfCar(const CVector &pos, CVehicle *pCulprit) { return Population_AddDeadPedInFrontOfCarP(&pos, pCulprit); }
#endif
//- rouz edit (Claude)
