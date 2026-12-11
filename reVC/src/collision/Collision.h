//+ rouz edit (ChatGPT)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CColModel CColModel;
#endif // rouz edit (Claude)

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
#ifdef __cplusplus
struct CLinkList; // rouz edit (Claude)
struct CBox; // rouz edit (Claude)
struct CColBox; // rouz edit (Claude)
struct CColLine; // rouz edit (Claude)
struct CColSphere; // rouz edit (Claude)
struct CColTriangle; // rouz edit (Claude)
struct CColTrianglePlane; // rouz edit (Claude)
struct CSphere; // rouz edit (Claude)
struct CStoredCollPoly; // rouz edit (Claude)
#else
typedef struct CLinkList CLinkList;
typedef struct CBox CBox;
typedef struct CColBox CColBox;
typedef struct CColLine CColLine;
typedef struct CColSphere CColSphere;
typedef struct CColTriangle CColTriangle;
typedef struct CColTrianglePlane CColTrianglePlane;
typedef struct CSphere CSphere;
typedef struct CStoredCollPoly CStoredCollPoly;
#endif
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
//+ rouz edit (Claude)
// The reference versions for the C++ files, calling the C implementations
#include "CollisionTests.h"
#include "CollisionProcess.h"
#include "CollisionTriangle.h"
#include "CollisionModel.h"
static inline void Collision_DrawColModel(const CMatrix &mat, const CColModel &colModel) { Collision_DrawColModelP(&mat, &colModel); }
static inline void Collision_DrawColModel_Coloured(const CMatrix &mat, const CColModel &colModel, int32 id) { Collision_DrawColModel_ColouredP(&mat, &colModel, id); }
static inline bool Collision_TestSphereSphere(const CSphere &s1, const CSphere &s2) { return CollisionTests_TestSphereSphere(&s1, &s2); }
static inline bool Collision_TestSphereBox(const CSphere &sph, const CBox &box) { return CollisionTests_TestSphereBox(&sph, &box); }
static inline bool Collision_TestLineBox(const CColLine &line, const CBox &box) { return CollisionTests_TestLineBox(&line, &box); }
static inline bool Collision_TestVerticalLineBox(const CColLine &line, const CBox &box) { return CollisionTests_TestVerticalLineBox(&line, &box); }
static inline bool Collision_TestLineTriangle(const CColLine &line, const CompressedVector *verts, const CColTriangle &tri, const CColTrianglePlane &plane) { return CollisionTriangle_TestLineTriangle(&line, verts, &tri, &plane); }
// If the first point is inside the sphere this test does not register a collision
static inline bool Collision_TestLineSphere(const CColLine &line, const CColSphere &sph) { return CollisionTests_TestLineSphere(&line, &sph); }
static inline bool Collision_TestSphereTriangle(const CColSphere &sphere, const CompressedVector *verts, const CColTriangle &tri, const CColTrianglePlane &plane) { return CollisionTriangle_TestSphereTriangle(&sphere, verts, &tri, &plane); }
static inline bool Collision_TestLineOfSight(const CColLine &line, const CMatrix &matrix, CColModel &model, bool ignoreSeeThrough, bool ignoreShootThrough) { return CollisionModel_TestLineOfSight(&line, matrix.f, &model, ignoreSeeThrough, ignoreShootThrough, &Collision_ms_colModelCache); }
// For spheres mindist is the squared distance to its center, for lines it is between 0 and 1
static inline bool Collision_ProcessSphereSphere(const CColSphere &s1, const CColSphere &s2, CColPoint &point, float &mindistsq) { return CollisionProcess_ProcessSphereSphere(&s1, &s2, &point, &mindistsq); }
static inline bool Collision_ProcessSphereBox(const CColSphere &sph, const CColBox &box, CColPoint &point, float &mindistsq) { return CollisionProcess_ProcessSphereBox(&sph, &box, &point, &mindistsq); }
static inline bool Collision_ProcessLineBox(const CColLine &line, const CColBox &box, CColPoint &point, float &mindist) { return CollisionProcess_ProcessLineBox(&line, &box, &point, &mindist); }
static inline bool Collision_ProcessVerticalLineTriangle(const CColLine &line, const CompressedVector *verts, const CColTriangle &tri, const CColTrianglePlane &plane, CColPoint &point, float &mindist, CStoredCollPoly *poly) { return Collision_ProcessVerticalLineTriangleP(&line, verts, &tri, &plane, &point, &mindist, poly); }
static inline bool Collision_ProcessLineTriangle(const CColLine &line , const CompressedVector *verts, const CColTriangle &tri, const CColTrianglePlane &plane, CColPoint &point, float &mindist, CStoredCollPoly *poly = nil) { return Collision_ProcessLineTriangleP(&line, verts, &tri, &plane, &point, &mindist, poly); }
// If line.p0 lies inside the sphere, no collision is registered
static inline bool Collision_ProcessLineSphere(const CColLine &line, const CColSphere &sphere, CColPoint &point, float &mindist) { return CollisionProcess_ProcessLineSphere(&line, &sphere, &point, &mindist); }
static inline bool Collision_ProcessSphereTriangle(const CColSphere &sph, const CompressedVector *verts, const CColTriangle &tri, const CColTrianglePlane &plane, CColPoint &point, float &mindistsq) { return CollisionTriangle_ProcessSphereTriangle(&sph, verts, &tri, &plane, &point, &mindistsq); }
static inline bool Collision_ProcessLineOfSight(const CColLine &line, const CMatrix &matrix, CColModel &model, CColPoint &point, float &mindist, bool ignoreSeeThrough, bool ignoreShootThrough) { return CollisionModel_ProcessLineOfSight(&line, matrix.f, &model, &point, &mindist, ignoreSeeThrough, ignoreShootThrough, &Collision_ms_colModelCache); }
static inline bool Collision_ProcessVerticalLine(const CColLine &line, const CMatrix &matrix, CColModel &model, CColPoint &point, float &mindist, bool ignoreSeeThrough, bool ignoreShootThrough, CStoredCollPoly *poly) { return CollisionModel_ProcessVerticalLine(&line, matrix.f, &model, &point, &mindist, ignoreSeeThrough, poly, &Collision_ms_colModelCache); }
// Checks model A's spheres and lines against model B's spheres, boxes and triangles, returns the number of A's spheres that collide, the points are in world space
static inline int32 Collision_ProcessColModels(const CMatrix &matrixA, CColModel &modelA, const CMatrix &matrixB, CColModel &modelB, CColPoint *spherepoints, CColPoint *linepoints, float *linedists) { return CollisionModel_ProcessColModels(matrixA.f, &modelA, matrixB.f, &modelB, spherepoints, linepoints, linedists, &Collision_ms_colModelCache); }
static inline float Collision_DistToLine(const CVector *l0, const CVector *l1, const CVector *point) { return CollisionTests_DistToLine(&l0->x, &l1->x, &point->x); }
// Same as above but also returns the point on the line
static inline float Collision_DistToLine(const CVector *l0, const CVector *l1, const CVector *point, CVector &closest) { return Collision_DistToLineClosest(&l0->x, &l1->x, &point->x, &closest.x); }
//- rouz edit (Claude)
#endif
//- rouz edit (Claude)
//- rouz edit (ChatGPT)
