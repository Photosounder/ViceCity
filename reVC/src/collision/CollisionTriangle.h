//+ rouz edit (Claude)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CColLine CColLine;
typedef struct CColPoint CColPoint;
typedef struct CColSphere CColSphere;
typedef struct CColTriangle CColTriangle;
typedef struct CColTrianglePlane CColTrianglePlane;
#endif // rouz edit (Claude)
#include <stdbool.h>
#include "ColLine.h"
#include "ColPoint.h"
#include "ColSphere.h"
#include "ColTriangle.h"
#include "CompressedVector.h"

#ifdef __cplusplus
extern "C" {
#endif
// Tests of lines and spheres against a collision triangle, verts is the vertex array of the model
bool CollisionTriangle_TestLineTriangle(const CColLine *line, const CompressedVector *verts, const CColTriangle *tri, const CColTrianglePlane *plane);
bool CollisionTriangle_TestSphereTriangle(const CColSphere *sphere, const CompressedVector *verts, const CColTriangle *tri, const CColTrianglePlane *plane);
// Closest contact, on a hit the three decoded vertices are written to outVerts as nine floats for the caller that tracks the polygon
bool CollisionTriangle_ProcessLineTriangle(const CColLine *line, const CompressedVector *verts, const CColTriangle *tri, const CColTrianglePlane *plane, CColPoint *point, float *mindist, float *outVerts);
bool CollisionTriangle_ProcessSphereTriangle(const CColSphere *sphere, const CompressedVector *verts, const CColTriangle *tri, const CColTrianglePlane *plane, CColPoint *point, float *mindistsq);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
