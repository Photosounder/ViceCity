//+ rouz edit (ChatGPT)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CPlayerInfo CPlayerInfo;
typedef struct CStoredCollPoly CStoredCollPoly;
#endif // rouz edit (Claude)
#ifdef __cplusplus // rouz edit (Claude)
class CPhysical;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CColPoint CColPoint;
typedef struct CEntity CEntity;
typedef struct CPhysical CPhysical;
typedef struct CSector CSector;
#endif // rouz edit (Claude)

#include "Game.h"
#include "Lists.h"
#include "PlayerInfo.h"
#include "Collision.h"

#include "WorldSectors.h"

VALIDATE_SIZE(CSector, 0x28);

//+ rouz edit (Claude)
// Formerly the static class CWorld, now C globals and functions shared with C
#ifdef __cplusplus
extern "C" {
#endif
extern uint16 World_ms_nCurrentScanCode;
extern CPtrList World_ms_bigBuildingsList[NUM_LEVELS]; // rouz edit (Claude)
extern uint8 World_PlayerInFocus;
extern CEntity * World_pIgnoreEntity;
extern bool World_bIncludeDeadPeds;
extern bool World_bNoMoreCollisionTorque;
extern bool World_bSecondShift;
extern bool World_bForceProcessControl;
extern bool World_bProcessCutsceneOnly;
extern bool World_bDoingCarCollisions;
extern bool World_bIncludeCarTyres;
extern bool World_bIncludeBikers;
void World_Remove(CEntity *entity);
void World_Add(CEntity *entity);
void World_ClearScanCodes(void);
bool World_CameraToIgnoreThisObject(CEntity *ent);
CEntity *World_TestSphereAgainstWorld(CVector centre, float radius, CEntity *entityToIgnore, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSomeObjects);
float World_FindGroundZForCoord(float x, float y);
float World_FindGroundZFor3DCoord(float x, float y, float z, bool *found);
float World_FindRoofZFor3DCoord(float x, float y, float z, bool *found);
void World_RemoveReferencesToDeletedObject(CEntity*);
void World_ClearCarsFromArea(float x1, float y1, float z1, float x2, float y2, float z2);
void World_ClearPedsFromArea(float x1, float y1, float z1, float x2, float y2, float z2);
void World_CallOffChaseForArea(float x1, float y1, float x2, float y2);
void World_RemoveEntityInsteadOfProcessingIt(CEntity* ent);
void World_RemoveFallenPeds();
void World_RemoveFallenCars();
void World_StopAllLawEnforcersInTheirTracks();
void World_SetAllCarsCanBeDamaged(bool);
void World_ExtinguishAllCarFiresInArea(CVector, float);
void World_SetCarsOnFire(float x, float y, float z, float radius, CEntity* reason);
void World_SetPedsChoking(float x, float y, float z, float radius, CEntity* reason);
void World_SetPedsOnFire(float x, float y, float z, float radius, CEntity* reason);
void World_Initialise();
void World_AddParticles();
void World_ShutDown();
void World_ClearForRestart(void);
void World_RepositionCertainDynamicObjects();
void World_RepositionOneObject(CEntity* pEntity);
void World_RemoveStaticObjects();
void World_Process();
void World_UseDetonator(CEntity *pEntity);
extern CPlayerInfo World_Players[NUMPLAYERS]; // rouz edit (Claude)
void World_FindObjectsKindaCollidingP(const CVector *position, float radius, bool bCheck2DOnly, int16 *nCollidingEntities, int16 maxEntitiesToFind, CEntity **aEntities, bool bBuildings, bool bVehicles, bool bPeds, bool bObjects, bool bDummies); // rouz edit (Claude): pointer version for C
void World_FindObjectsInRangeP(const CVector *centre, float radius, bool ignoreZ, int16 *numObjects, int16 lastObject, CEntity **objects, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies); // rouz edit (Claude): pointer version for C
bool World_ProcessVerticalLineP(const CVector *point1, float z2, CColPoint *point, CEntity **entity, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough, CStoredCollPoly *poly); // rouz edit (Claude): pointer version for C
void World_ClearExcitingStuffFromAreaP(const CVector *pos, float radius, bool bRemoveProjectilesAndTidyUpShadows); // rouz edit (Claude)
extern CSector World_ms_aSectors[NUMSECTORS_Y][NUMSECTORS_X]; // rouz edit (Claude)
extern CPtrList World_ms_listMovingEntityPtrs; // rouz edit (Claude)
bool World_ProcessLineOfSightP(const CVector *point1, const CVector *point2, CColPoint *point, CEntity **entity, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough, bool ignoreSomeObjects, bool ignoreShootThrough); // rouz edit (Claude): pointer version for C
bool World_IsWanderPathClearP(const CVector *point1, const CVector *point2, float distance, int maxSteps); // rouz edit (Claude): pointer version for C
bool World_GetIsLineOfSightClearP(const CVector *point1, const CVector *point2, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough, bool ignoreSomeObjects); // rouz edit (Claude): pointer version for C
void World_TriggerExplosionP(const CVector *position, float fRadius, float fPower, CEntity *pCreator, bool bProcessVehicleBombTimer); // rouz edit (Claude): pointer version for C
//+ rouz edit (Claude): pointer versions for C
void World_FindObjectsIntersectingCubeP(const CVector *vecStartPos, const CVector *vecEndPos, int16 *nIntersecting, int16 maxEntitiesToFind, CEntity **aEntities, bool bBuildings, bool bVehicles, bool bPeds, bool bObjects, bool bDummies);
void World_FindObjectsIntersectingAngledCollisionBoxP(const CBox *box, const CMatrix *matrix, const CVector *position, float fStartX, float fStartY, float fEndX, float fEndY, int16 *nEntitiesFound, int16 maxEntitiesToFind, CEntity **aEntities, bool bBuildings, bool bVehicles, bool bPeds, bool bObjects, bool bDummies);
void World_FindObjectsOfTypeInRangeP(uint32 modelId, const CVector *position, float radius, bool bCheck2DOnly, int16 *nEntitiesFound, int16 maxEntitiesToFind, CEntity **aEntities, bool bBuildings, bool bVehicles, bool bPeds, bool bObjects, bool bDummies);
void World_FindObjectsOfTypeInBigBuildingListP(uint32 modelId, int32 level, const CVector *position, float radius, bool bCheck2DOnly, int16 *nEntitiesFound, int16 maxEntitiesToFind, CEntity **aEntities);
void World_FindMissionEntitiesIntersectingCubeP(const CVector *vecStartPos, const CVector *vecEndPos, int16 *nIntersecting, int16 maxEntitiesToFind, CEntity **aEntities, bool bVehicles, bool bPeds, bool bObjects);
//- rouz edit (Claude)
static inline CSector *World_GetSector(int x, int y) { if (x > NUMSECTORS_X - 1 || y > NUMSECTORS_Y - 1) return &World_ms_aSectors[0][0]; return &World_ms_aSectors[y][x]; } // rouz edit (Claude)
extern CColPoint World_m_aTempColPts[MAX_COLLISION_POINTS]; // rouz edit (Claude)
extern CColPoint gaTempSphereColPoints[MAX_COLLISION_POINTS]; // rouz edit (Claude)
#ifdef __cplusplus
}
// Reference forms with default arguments for C++ callers, forwarding to the C pointer versions // rouz edit (Claude)
static inline CPtrList &World_GetBigBuildingList(eLevelName i) { return World_ms_bigBuildingsList[i]; }
static inline CPtrList &World_GetMovingEntityList(void) { return World_ms_listMovingEntityPtrs; }
static inline void World_ClearExcitingStuffFromArea(const CVector &pos, float radius, bool bRemoveProjectilesAndTidyUpShadows) { World_ClearExcitingStuffFromAreaP(&pos, radius, bRemoveProjectilesAndTidyUpShadows); }
static inline bool World_ProcessLineOfSight(const CVector &point1, const CVector &point2, CColPoint &point, CEntity *&entity, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough, bool ignoreSomeObjects = false, bool ignoreShootThrough = false) { return World_ProcessLineOfSightP(&point1, &point2, &point, &entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects, ignoreShootThrough); }
static inline bool World_ProcessVerticalLine(const CVector &point1, float z2, CColPoint &point, CEntity *&entity, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough, CStoredCollPoly *poly) { return World_ProcessVerticalLineP(&point1, z2, &point, &entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, poly); }
static inline bool World_GetIsLineOfSightClear(const CVector &point1, const CVector &point2, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough, bool ignoreSomeObjects = false) { return World_GetIsLineOfSightClearP(&point1, &point2, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects); }
static inline void World_FindObjectsInRange(Const CVector &centre, float radius, bool ignoreZ, int16 *numObjects, int16 lastObject, CEntity **objects, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies) { World_FindObjectsInRangeP(&centre, radius, ignoreZ, numObjects, lastObject, objects, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies); }
static inline void World_FindObjectsOfTypeInRange(uint32 modelId, const CVector& position, float radius, bool bCheck2DOnly, int16* nEntitiesFound, int16 maxEntitiesToFind, CEntity** aEntities, bool bBuildings, bool bVehicles, bool bPeds, bool bObjects, bool bDummies) { World_FindObjectsOfTypeInRangeP(modelId, &position, radius, bCheck2DOnly, nEntitiesFound, maxEntitiesToFind, aEntities, bBuildings, bVehicles, bPeds, bObjects, bDummies); }
static inline void World_FindObjectsKindaColliding(const CVector& position, float radius, bool bCheck2DOnly, int16* nCollidingEntities, int16 maxEntitiesToFind, CEntity** aEntities, bool bBuildings, bool bVehicles, bool bPeds, bool bObjects, bool bDummies) { World_FindObjectsKindaCollidingP(&position, radius, bCheck2DOnly, nCollidingEntities, maxEntitiesToFind, aEntities, bBuildings, bVehicles, bPeds, bObjects, bDummies); }
static inline void World_FindObjectsIntersectingCube(const CVector& vecStartPos, const CVector& vecEndPos, int16* nIntersecting, int16 maxEntitiesToFind, CEntity** aEntities, bool bBuildings, bool bVehicles, bool bPeds, bool bObjects, bool bDummies) { World_FindObjectsIntersectingCubeP(&vecStartPos, &vecEndPos, nIntersecting, maxEntitiesToFind, aEntities, bBuildings, bVehicles, bPeds, bObjects, bDummies); }
static inline void World_FindObjectsIntersectingAngledCollisionBox(const CBox &box, const CMatrix &matrix, const CVector &position, float fStartX, float fStartY, float fEndX, float fEndY, int16 *nEntitiesFound, int16 maxEntitiesToFind, CEntity **aEntities, bool bBuildings, bool bVehicles, bool bPeds, bool bObjects, bool bDummies) { World_FindObjectsIntersectingAngledCollisionBoxP(&box, &matrix, &position, fStartX, fStartY, fEndX, fEndY, nEntitiesFound, maxEntitiesToFind, aEntities, bBuildings, bVehicles, bPeds, bObjects, bDummies); }
static inline void World_FindMissionEntitiesIntersectingCube(const CVector& vecStartPos, const CVector& vecEndPos, int16* nIntersecting, int16 maxEntitiesToFind, CEntity** aEntities, bool bVehicles, bool bPeds, bool bObjects) { World_FindMissionEntitiesIntersectingCubeP(&vecStartPos, &vecEndPos, nIntersecting, maxEntitiesToFind, aEntities, bVehicles, bPeds, bObjects); }
static inline bool World_IsWanderPathClear(CVector const &point1, CVector const &point2, float distance, int maxSteps) { return World_IsWanderPathClearP(&point1, &point2, distance, maxSteps); }
static inline void World_TriggerExplosion(const CVector& position, float fRadius, float fPower, CEntity* pCreator, bool bProcessVehicleBombTimer) { World_TriggerExplosionP(&position, fRadius, fPower, pCreator, bProcessVehicleBombTimer); }
#endif
//+ rouz edit (Claude)
// The scan code helpers, shared with C
static inline uint16 World_GetCurrentScanCode(void) { return World_ms_nCurrentScanCode; }
static inline void World_AdvanceCurrentScanCode(void){
		if(++World_ms_nCurrentScanCode == 0){
			World_ClearScanCodes();
			World_ms_nCurrentScanCode = 1;
		}
	}
//- rouz edit (Claude)
// Sector coordinate helpers, shared with C
static inline float World_GetSectorX(float f) { return ((f - WORLD_MIN_X)/SECTOR_SIZE_X); }
static inline float World_GetSectorY(float f) { return ((f - WORLD_MIN_Y)/SECTOR_SIZE_Y); }
static inline int World_GetSectorIndexX(float f) { return (int)World_GetSectorX(f); }
static inline int World_GetSectorIndexY(float f) { return (int)World_GetSectorY(f); }
static inline float World_GetWorldX(int x) { return x*SECTOR_SIZE_X + WORLD_MIN_X; }
static inline float World_GetWorldY(int y) { return y*SECTOR_SIZE_Y + WORLD_MIN_Y; }
//- rouz edit (Claude)

//- rouz edit (ChatGPT)
