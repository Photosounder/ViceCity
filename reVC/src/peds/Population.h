#pragma once
typedef struct CDummyObject CDummyObject;
typedef struct CObject CObject;
typedef struct CPed CPed;
typedef struct CVehicle CVehicle;
#include "PopulationLimits.h" // rouz edit (ChatGPT)
#include "PopulationGroups.h" // rouz edit (ChatGPT)
#include "PopulationCounts.h" // rouz edit (ChatGPT)

#include "Game.h"
#include "PedType.h"

//+ rouz edit (Claude)
// Formerly the static class CPopulation, now C globals and functions shared with C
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
//- rouz edit (Claude)
