//+ rouz edit (ChatGPT)
#pragma once
typedef struct CColModel CColModel;

#include "ColModel.h"
#include "Game.h"	// for eLevelName
#ifdef VU_COLLISION
#include "VuVector.h"
#endif

#include "StoredCollPoly.h"

// If you spawn many tanks at once, you will see that collisions of two entity exceeds 32.
#if defined(FIX_BUGS) && !defined(SQUEEZE_PERFORMANCE)
#define MAX_COLLISION_POINTS 64
#else
#define MAX_COLLISION_POINTS 32
#endif

//+ rouz edit (Claude)
// Formerly the static class CCollision, now C globals and functions shared with C
typedef struct CLinkList CLinkList;
typedef struct CBox CBox;
typedef struct CColBox CColBox;
typedef struct CColLine CColLine;
typedef struct CColSphere CColSphere;
typedef struct CColTriangle CColTriangle;
typedef struct CColTrianglePlane CColTrianglePlane;
typedef struct CSphere CSphere;
typedef struct CStoredCollPoly CStoredCollPoly;
#ifdef __cplusplus
extern "C" {
#endif
extern eLevelName Collision_ms_collisionInMemory;
extern CLinkList Collision_ms_colModelCache;
void Collision_Init(void);
void Collision_Shutdown(void);
void Collision_Update(void);
void Collision_LoadCollisionWhenINeedIt(bool changeLevel);
void Collision_SortOutCollisionAfterLoad(void);
void Collision_LoadCollisionScreen(eLevelName level);
void Collision_CalculateTrianglePlanes(CColModel *model);
void Collision_RemoveTrianglePlanes(CColModel *model);
bool Collision_TestLineBoxP(const CColLine *line, const CBox *box); // rouz edit (Claude): pointer version for C
int32 Collision_ProcessColModelsP(const CMatrix *matrixA, CColModel *modelA, const CMatrix *matrixB, CColModel *modelB, CColPoint *spherepoints); // rouz edit (Claude): pointer version for C, without lines
//+ rouz edit (Claude)
// The functions of Collision.c that the reference versions below call
bool Collision_ProcessVerticalLineTriangleP(const CColLine *line, const CompressedVector *verts, const CColTriangle *tri, const CColTrianglePlane *plane, CColPoint *point, float *mindist, CStoredCollPoly *poly);
bool Collision_ProcessLineTriangleP(const CColLine *line, const CompressedVector *verts, const CColTriangle *tri, const CColTrianglePlane *plane, CColPoint *point, float *mindist, CStoredCollPoly *poly);
void Collision_DrawColModelP(const CMatrix *mat, const CColModel *colModel);
void Collision_DrawColModel_ColouredP(const CMatrix *mat, const CColModel *colModel, int32 id);
//- rouz edit (Claude)
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
//- rouz edit (ChatGPT)
