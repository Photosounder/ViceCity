//+ rouz edit (ChatGPT)
#pragma once
typedef struct CStoredCollPoly CStoredCollPoly;
#include "StoredCollPoly.h"
#ifdef VU_COLLISION
bool StoredPoly_BackendLine(const StoredPolyVertex *p0,const StoredPolyVertex *p1,const CStoredCollPoly *poly,const StoredPolyVertex *plane,CollisionVector3 *point);
#endif
//- rouz edit (ChatGPT)
