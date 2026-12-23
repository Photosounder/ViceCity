//+ rouz edit (Claude)
#pragma once
typedef struct CBox CBox;
typedef struct CColLine CColLine;
typedef struct CColSphere CColSphere;
typedef struct CSphere CSphere;
#include <stdbool.h>
#include "ColBox.h"
#include "ColLine.h"
#include "ColSphere.h"

// Overlap tests between collision primitives
bool CollisionTests_TestSphereSphere(const CSphere *s1, const CSphere *s2);
bool CollisionTests_TestSphereBox(const CSphere *sph, const CBox *box);
bool CollisionTests_TestLineBox(const CColLine *line, const CBox *box);
bool CollisionTests_TestVerticalLineBox(const CColLine *line, const CBox *box);
bool CollisionTests_TestLineSphere(const CColLine *line, const CColSphere *sph);
// Distance of a point to the segment l0-l1 given as xyz triples, the second version also returns the closest point
float CollisionTests_DistToLine(const float *l0, const float *l1, const float *point);
float Collision_DistToLineClosest(const float *l0, const float *l1, const float *point, float *closest);
//- rouz edit (Claude)
