//+ rouz edit (Claude)
// Collision subsystem state, the triangle tests that track polygons and the debug drawing of collision models, in C
#include "common.h"
#include "main.h"
#include "Lists.h"
#include "LinkList.h"
#include "Game.h"
#include "General.h"
#include "World.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "Streaming.h"
#include "RenderBuffer.h"
#include "SurfaceTable.h"
#include "Lines.h"
#include "Collision.h"
#include "CollisionTests.h"
#include "CollisionProcess.h"
#include "CollisionTriangle.h"
#include "CollisionModel.h"
#include "Camera.h"
#include "ColStore.h"
#include "ModelRegistry.h"
#include "Timer.h"
#include <stdio.h>
#include <stdlib.h>

#ifdef VU_COLLISION
#error "The VU collision path is PS2 only and was not carried over to C"
#endif

#define ENT(e) Entity_GetData((CEntity*)(e))

static CVector
V3(float x, float y, float z)
{
	CVector v = { x, y, z };
	return v;
}

static CVector
CV(CollisionVector3 c)
{
	return V3(c.x, c.y, c.z);
}

// A matrix times a point
static CVector
MatPoint(const CMatrix *m, CVector v)
{
	return VectorMath_MatrixTimesVector(m->f, v);
}

static float
Cross2D(float ax, float ay, float bx, float by)
{
	return ax*by - ay*bx;
}

eLevelName Collision_ms_collisionInMemory;
CLinkList Collision_ms_colModelCache;

void
Collision_Init(void)
{
	// Zero-initialize list nodes here so CITA records the owning subsystem
	CLinkList_Init(&Collision_ms_colModelCache, (CLink*)calloc(NUMCOLCACHELINKS, sizeof(CLink)), NUMCOLCACHELINKS);
	Collision_ms_collisionInMemory = LEVEL_GENERIC;
	ColStore_Initialise();
}

void
Collision_Shutdown(void)
{
	// Free the subsystem node array and reset its list sentinels
	free(Collision_ms_colModelCache.links);
	CLinkList_Init(&Collision_ms_colModelCache, NULL, 0);
	ColStore_Shutdown();
}

void
Collision_Update(void)
{
}

// unused
eLevelName
GetCollisionInSectorList(CPtrList *list)
{
	CPtrNode *node;
	CEntity *e;
	int level;

	for(node = list->first; node; node = node->next){
		e = (CEntity*)node->item;
		level = ((CColModel*)ModelRegistry_Collision(ModelRegistry_Get(ENT(e)->m_modelIndex)))->level; // rouz edit (ChatGPT)
		if(level != LEVEL_GENERIC)
			return (eLevelName)level;
	}
	return LEVEL_GENERIC;
}

// unused
// Get a level this sector is in based on collision models
eLevelName
GetCollisionInSector(CSector *sect)
{
	int level;

	level = GetCollisionInSectorList(&sect->m_lists[ENTITYLIST_BUILDINGS]);
	if(level == LEVEL_GENERIC)
		level = GetCollisionInSectorList(&sect->m_lists[ENTITYLIST_BUILDINGS_OVERLAP]);
	if(level == LEVEL_GENERIC)
		level = GetCollisionInSectorList(&sect->m_lists[ENTITYLIST_OBJECTS]);
	if(level == LEVEL_GENERIC)
		level = GetCollisionInSectorList(&sect->m_lists[ENTITYLIST_OBJECTS_OVERLAP]);
	if(level == LEVEL_GENERIC)
		level = GetCollisionInSectorList(&sect->m_lists[ENTITYLIST_DUMMIES]);
	if(level == LEVEL_GENERIC)
		level = GetCollisionInSectorList(&sect->m_lists[ENTITYLIST_DUMMIES_OVERLAP]);
	return (eLevelName)level;
}

void
Collision_LoadCollisionWhenINeedIt(bool forceChange)
{
}

void
Collision_SortOutCollisionAfterLoad(void)
{
	// The camera position becomes a 2D position, as the original implicit conversion did
	const CVector *camPos = Camera_GetPositionPtr();
	CVector2D pos = { camPos->x, camPos->y };
	ColStore_LoadCollisionP(&pos);
	Streaming_LoadAllRequestedModels(false);
}

void
Collision_LoadCollisionScreen(eLevelName level)
{
	static Const char *levelNames[] = {
		"",
		"IND_ZON",
		"COM_ZON",
	};

	// Why twice?
	LoadingIslandScreen(levelNames[level]);
	LoadingIslandScreen(levelNames[level]);
}

// Stores the three vertices of a hit triangle in the polygon
static void
StorePoly(CStoredCollPoly *poly, CVector va, CVector vb, CVector vc)
{
	const StoredPolyVertex storedVertex0 = { va.x, va.y, va.z };
	const StoredPolyVertex storedVertex1 = { vb.x, vb.y, vb.z };
	const StoredPolyVertex storedVertex2 = { vc.x, vc.y, vc.z };
	StoredPoly_SetVertex(poly, 0, &storedVertex0);
	StoredPoly_SetVertex(poly, 1, &storedVertex1);
	StoredPoly_SetVertex(poly, 2, &storedVertex2);
	poly->valid = true;
}

// unused
bool
Collision_ProcessVerticalLineTriangleP(const CColLine *line,
	const CompressedVector *verts, const CColTriangle *tri, const CColTrianglePlane *plane,
	CColPoint *point, float *mindist, CStoredCollPoly *poly)
{
	float t;
	CVector normal;

	const CollisionVector3 p0 = line->p0;
	const CVector va = CV(CompressedVector_Get(&verts[tri->a]));
	const CVector vb = CV(CompressedVector_Get(&verts[tri->b]));
	const CVector vc = CV(CompressedVector_Get(&verts[tri->c]));

	// early out bound rect test
	if(p0.x < va.x && p0.x < vb.x && p0.x < vc.x) return false;
	if(p0.x > va.x && p0.x > vb.x && p0.x > vc.x) return false;
	if(p0.y < va.y && p0.y < vb.y && p0.y < vc.y) return false;
	if(p0.y > va.y && p0.y > vb.y && p0.y > vc.y) return false;

	ColTrianglePlane_GetNormal(plane,&normal.x,&normal.y,&normal.z);
	// if points are on the same side, no collision
	if(ColTrianglePlane_CalcPoint(plane,COLLISION_POINT_REF(p0)) * ColTrianglePlane_CalcPoint(plane,COLLISION_POINT_REF(line->p1)) > 0.0f)
		return false;

	// intersection parameter on line
	float h = line->p1.z - p0.z;
	t = -ColTrianglePlane_CalcPoint(plane,COLLISION_POINT_REF(p0)) / (h * normal.z);
	// early out if we're beyond the mindist
	if(t >= *mindist)
		return false;
	CVector p = V3(p0.x, p0.y, p0.z + h*t);

	CVector2D vec1, vec2, vec3, vect;
	switch(plane->dir){
	case DIR_X_POS:
		vec1.x = va.y; vec1.y = va.z;
		vec2.x = vc.y; vec2.y = vc.z;
		vec3.x = vb.y; vec3.y = vb.z;
		vect.x = p.y; vect.y = p.z;
		break;
	case DIR_X_NEG:
		vec1.x = va.y; vec1.y = va.z;
		vec2.x = vb.y; vec2.y = vb.z;
		vec3.x = vc.y; vec3.y = vc.z;
		vect.x = p.y; vect.y = p.z;
		break;
	case DIR_Y_POS:
		vec1.x = va.z; vec1.y = va.x;
		vec2.x = vc.z; vec2.y = vc.x;
		vec3.x = vb.z; vec3.y = vb.x;
		vect.x = p.z; vect.y = p.x;
		break;
	case DIR_Y_NEG:
		vec1.x = va.z; vec1.y = va.x;
		vec2.x = vb.z; vec2.y = vb.x;
		vec3.x = vc.z; vec3.y = vc.x;
		vect.x = p.z; vect.y = p.x;
		break;
	case DIR_Z_POS:
		vec1.x = va.x; vec1.y = va.y;
		vec2.x = vc.x; vec2.y = vc.y;
		vec3.x = vb.x; vec3.y = vb.y;
		vect.x = p.x; vect.y = p.y;
		break;
	case DIR_Z_NEG:
		vec1.x = va.x; vec1.y = va.y;
		vec2.x = vb.x; vec2.y = vb.y;
		vec3.x = vc.x; vec3.y = vc.y;
		vect.x = p.x; vect.y = p.y;
		break;
	default:
		assert(0);
	}
	if(Cross2D(vec2.x-vec1.x, vec2.y-vec1.y, vect.x-vec1.x, vect.y-vec1.y) < 0.0f) return false;
	if(Cross2D(vec3.x-vec1.x, vec3.y-vec1.y, vect.x-vec1.x, vect.y-vec1.y) > 0.0f) return false;
	if(Cross2D(vec3.x-vec2.x, vec3.y-vec2.y, vect.x-vec2.x, vect.y-vec2.y) < 0.0f) return false;
	if(t >= *mindist) return false;
	point->point.x = p.x; point->point.y = p.y; point->point.z = p.z;
	point->normal.x = normal.x; point->normal.y = normal.y; point->normal.z = normal.z;
	point->surfaceA = 0;
	point->pieceA = 0;
	point->surfaceB = tri->surface;
	point->pieceB = 0;
	if(poly)
		StorePoly(poly, va, vb, vc);
	*mindist = t;
	return true;
}

bool
Collision_ProcessLineTriangleP(const CColLine *line,
	const CompressedVector *verts, const CColTriangle *tri, const CColTrianglePlane *plane,
	CColPoint *point, float *mindist, CStoredCollPoly *poly)
{
	// Do the intersection in C and track the polygon here
	float v[9];
	if (!CollisionTriangle_ProcessLineTriangle(line, verts, tri, plane, point, mindist, v))
		return false;
	if (poly)
		StorePoly(poly, V3(v[0], v[1], v[2]), V3(v[3], v[4], v[5]), V3(v[6], v[7], v[8]));
	return true;
}

void
Collision_CalculateTrianglePlanes(CColModel *model)
{
	// Delegate to the C implementation
	CollisionModel_CalculateTrianglePlanes(&Collision_ms_colModelCache, model);
}

void
Collision_RemoveTrianglePlanes(CColModel *model)
{
	if(model->trianglePlanes){
		// Unlink the model from the cache of triangle planes before freeing them
		CLinkList_Remove(&Collision_ms_colModelCache, ColModel_GetLinkPtr(model));
		ColModel_RemoveTrianglePlanes(model);
	}
}

void
Collision_DrawColModelP(const CMatrix *mat, const CColModel *colModel)
{
	int i;
	CVector min, max;
	CVector verts[8];
	CVector c;
	float r;

	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, nil);

	min = CV(colModel->boundingBox.min);
	max = CV(colModel->boundingBox.max);

	verts[0] = MatPoint(mat, V3(min.x, min.y, min.z));
	verts[1] = MatPoint(mat, V3(min.x, min.y, max.z));
	verts[2] = MatPoint(mat, V3(min.x, max.y, min.z));
	verts[3] = MatPoint(mat, V3(min.x, max.y, max.z));
	verts[4] = MatPoint(mat, V3(max.x, min.y, min.z));
	verts[5] = MatPoint(mat, V3(max.x, min.y, max.z));
	verts[6] = MatPoint(mat, V3(max.x, max.y, min.z));
	verts[7] = MatPoint(mat, V3(max.x, max.y, max.z));


	Lines_RenderLineWithClipping(
		verts[0].x, verts[0].y, verts[0].z,
		verts[1].x, verts[1].y, verts[1].z,
		0xFF0000FF, 0xFF0000FF);
	Lines_RenderLineWithClipping(
		verts[1].x, verts[1].y, verts[1].z,
		verts[3].x, verts[3].y, verts[3].z,
		0xFF0000FF, 0xFF0000FF);
	Lines_RenderLineWithClipping(
		verts[3].x, verts[3].y, verts[3].z,
		verts[2].x, verts[2].y, verts[2].z,
		0xFF0000FF, 0xFF0000FF);
	Lines_RenderLineWithClipping(
		verts[2].x, verts[2].y, verts[2].z,
		verts[0].x, verts[0].y, verts[0].z,
		0xFF0000FF, 0xFF0000FF);


	Lines_RenderLineWithClipping(
		verts[4].x, verts[4].y, verts[4].z,
		verts[5].x, verts[5].y, verts[5].z,
		0xFF0000FF, 0xFF0000FF);
	Lines_RenderLineWithClipping(
		verts[5].x, verts[5].y, verts[5].z,
		verts[7].x, verts[7].y, verts[7].z,
		0xFF0000FF, 0xFF0000FF);
	Lines_RenderLineWithClipping(
		verts[7].x, verts[7].y, verts[7].z,
		verts[6].x, verts[6].y, verts[6].z,
		0xFF0000FF, 0xFF0000FF);
	Lines_RenderLineWithClipping(
		verts[6].x, verts[6].y, verts[6].z,
		verts[4].x, verts[4].y, verts[4].z,
		0xFF0000FF, 0xFF0000FF);


	Lines_RenderLineWithClipping(
		verts[0].x, verts[0].y, verts[0].z,
		verts[4].x, verts[4].y, verts[4].z,
		0xFF0000FF, 0xFF0000FF);
	Lines_RenderLineWithClipping(
		verts[1].x, verts[1].y, verts[1].z,
		verts[5].x, verts[5].y, verts[5].z,
		0xFF0000FF, 0xFF0000FF);
	Lines_RenderLineWithClipping(
		verts[2].x, verts[2].y, verts[2].z,
		verts[6].x, verts[6].y, verts[6].z,
		0xFF0000FF, 0xFF0000FF);
	Lines_RenderLineWithClipping(
		verts[3].x, verts[3].y, verts[3].z,
		verts[7].x, verts[7].y, verts[7].z,
		0xFF0000FF, 0xFF0000FF);

	for(i = 0; i < colModel->numSpheres; i++){
		c = MatPoint(mat, CV(colModel->spheres[i].bounds.center));
		r = colModel->spheres[i].bounds.radius;


		Lines_RenderLineWithClipping(
			c.x,   c.y,   c.z-r,
			c.x-r, c.y-r, c.z,
			0xFF00FFFF, 0xFF00FFFF);
		Lines_RenderLineWithClipping(
			c.x,   c.y,   c.z-r,
			c.x-r, c.y+r, c.z,
			0xFF00FFFF, 0xFF00FFFF);
		Lines_RenderLineWithClipping(
			c.x,   c.y,   c.z-r,
			c.x+r, c.y-r, c.z,
			0xFF00FFFF, 0xFF00FFFF);
		Lines_RenderLineWithClipping(
			c.x,   c.y,   c.z-r,
			c.x+r, c.y+r, c.z,
			0xFF00FFFF, 0xFF00FFFF);
		Lines_RenderLineWithClipping(
			c.x-r, c.y-r, c.z,
			c.x,   c.y,   c.z+r,
			0xFF00FFFF, 0xFF00FFFF);
		Lines_RenderLineWithClipping(
			c.x-r, c.y+r, c.z,
			c.x,   c.y,   c.z+r,
			0xFF00FFFF, 0xFF00FFFF);
		Lines_RenderLineWithClipping(
			c.x+r, c.y-r, c.z,
			c.x,   c.y,   c.z+r,
			0xFF00FFFF, 0xFF00FFFF);
		Lines_RenderLineWithClipping(
			c.x+r, c.y+r, c.z,
			c.x,   c.y,   c.z+r,
			0xFF00FFFF, 0xFF00FFFF);
	}

	for(i = 0; i < colModel->numLines; i++){
		verts[0] = CV(colModel->lines[i].p0);
		verts[1] = CV(colModel->lines[i].p1);

		verts[0] = MatPoint(mat, verts[0]);
		verts[1] = MatPoint(mat, verts[1]);


		Lines_RenderLineWithClipping(
			verts[0].x, verts[0].y, verts[0].z,
			verts[1].x, verts[1].y, verts[1].z,
			0x00FFFFFF, 0x00FFFFFF);
	}

	for(i = 0; i < colModel->numBoxes; i++){
		min = CV(colModel->boxes[i].bounds.min);
		max = CV(colModel->boxes[i].bounds.max);

		verts[0] = MatPoint(mat, V3(min.x, min.y, min.z));
		verts[1] = MatPoint(mat, V3(min.x, min.y, max.z));
		verts[2] = MatPoint(mat, V3(min.x, max.y, min.z));
		verts[3] = MatPoint(mat, V3(min.x, max.y, max.z));
		verts[4] = MatPoint(mat, V3(max.x, min.y, min.z));
		verts[5] = MatPoint(mat, V3(max.x, min.y, max.z));
		verts[6] = MatPoint(mat, V3(max.x, max.y, min.z));
		verts[7] = MatPoint(mat, V3(max.x, max.y, max.z));


		Lines_RenderLineWithClipping(
			verts[0].x, verts[0].y, verts[0].z,
			verts[1].x, verts[1].y, verts[1].z,
			0xFFFFFFFF, 0xFFFFFFFF);
		Lines_RenderLineWithClipping(
			verts[1].x, verts[1].y, verts[1].z,
			verts[3].x, verts[3].y, verts[3].z,
			0xFFFFFFFF, 0xFFFFFFFF);
		Lines_RenderLineWithClipping(
			verts[3].x, verts[3].y, verts[3].z,
			verts[2].x, verts[2].y, verts[2].z,
			0xFFFFFFFF, 0xFFFFFFFF);
		Lines_RenderLineWithClipping(
			verts[2].x, verts[2].y, verts[2].z,
			verts[0].x, verts[0].y, verts[0].z,
			0xFFFFFFFF, 0xFFFFFFFF);


		Lines_RenderLineWithClipping(
			verts[4].x, verts[4].y, verts[4].z,
			verts[5].x, verts[5].y, verts[5].z,
			0xFFFFFFFF, 0xFFFFFFFF);
		Lines_RenderLineWithClipping(
			verts[5].x, verts[5].y, verts[5].z,
			verts[7].x, verts[7].y, verts[7].z,
			0xFFFFFFFF, 0xFFFFFFFF);
		Lines_RenderLineWithClipping(
			verts[7].x, verts[7].y, verts[7].z,
			verts[6].x, verts[6].y, verts[6].z,
			0xFFFFFFFF, 0xFFFFFFFF);
		Lines_RenderLineWithClipping(
			verts[6].x, verts[6].y, verts[6].z,
			verts[4].x, verts[4].y, verts[4].z,
			0xFFFFFFFF, 0xFFFFFFFF);


		Lines_RenderLineWithClipping(
			verts[0].x, verts[0].y, verts[0].z,
			verts[4].x, verts[4].y, verts[4].z,
			0xFFFFFFFF, 0xFFFFFFFF);
		Lines_RenderLineWithClipping(
			verts[1].x, verts[1].y, verts[1].z,
			verts[5].x, verts[5].y, verts[5].z,
			0xFFFFFFFF, 0xFFFFFFFF);
		Lines_RenderLineWithClipping(
			verts[2].x, verts[2].y, verts[2].z,
			verts[6].x, verts[6].y, verts[6].z,
			0xFFFFFFFF, 0xFFFFFFFF);
		Lines_RenderLineWithClipping(
			verts[3].x, verts[3].y, verts[3].z,
			verts[7].x, verts[7].y, verts[7].z,
			0xFFFFFFFF, 0xFFFFFFFF);
	}

	for(i = 0; i < colModel->numTriangles; i++){
		// Invoke the complete C collision owner at the original native lifetime or operation boundary
		verts[0] = CV(ColModel_GetTrianglePoint(colModel,colModel->triangles[i].a));
		// Invoke the complete C collision owner at the original native lifetime or operation boundary
		verts[1] = CV(ColModel_GetTrianglePoint(colModel,colModel->triangles[i].b));
		// Invoke the complete C collision owner at the original native lifetime or operation boundary
		verts[2] = CV(ColModel_GetTrianglePoint(colModel,colModel->triangles[i].c));
		verts[0] = MatPoint(mat, verts[0]);
		verts[1] = MatPoint(mat, verts[1]);
		verts[2] = MatPoint(mat, verts[2]);
		Lines_RenderLineWithClipping(
			verts[0].x, verts[0].y, verts[0].z,
			verts[1].x, verts[1].y, verts[1].z,
			0x00FF00FF, 0x00FF00FF);
		Lines_RenderLineWithClipping(
			verts[0].x, verts[0].y, verts[0].z,
			verts[2].x, verts[2].y, verts[2].z,
			0x00FF00FF, 0x00FF00FF);
		Lines_RenderLineWithClipping(
			verts[1].x, verts[1].y, verts[1].z,
			verts[2].x, verts[2].y, verts[2].z,
			0x00FF00FF, 0x00FF00FF);
	}

	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
}

static void
GetSurfaceColor(uint8 surf, uint8 *pr, uint8 *pg, uint8 *pb)
{
	uint8 r, g, b;
	// game doesn't do this
	r = 255;
	g = 128;
	b = 0;

	switch(SurfaceTable_GetAdhesionGroup(surf)){ // rouz edit (ChatGPT)
	case ADHESIVE_RUBBER:
		r = 255;
		g = 0;
		b = 0;
		break;
	case ADHESIVE_HARD:
		r = 255;
		g = 255;
		b = 128;
		break;
	case ADHESIVE_ROAD:
		r = 128;
		g = 128;
		b = 128;
		break;
	case ADHESIVE_LOOSE:
		r = 0;
		g = 255;
		b = 0;
		break;
	case ADHESIVE_SAND:
		r = 255;
		g = 128;
		b = 128;
		break;
	case ADHESIVE_WET:
		r = 0;
		g = 0;
		b = 255;
		break;
	}

	if(surf == SURFACE_SAND || surf == SURFACE_SAND_BEACH){
		r = 255;
		g = 255;
		b = 0;
	}

	float f = (surf & 0xF)/32.0f + 0.5f;
	r *= f;
	g *= f;
	b *= f;

	if(surf == SURFACE_TRANSPARENT_CLOTH || surf == SURFACE_METAL_CHAIN_FENCE ||
	   surf == SURFACE_TRANSPARENT_STONE || surf == SURFACE_SCAFFOLD_POLE)
		if((*Timer_GetFrameCounter()) & 1){
			r = 0;
			g = 0;
			b = 0;
		}
	*pr = r;
	*pg = g;
	*pb = b;
}

void
Collision_DrawColModel_ColouredP(const CMatrix *mat, const CColModel *colModel, int32 id)
{
	int i;
	int s;
	CVector verts[8];
	CVector min, max;
	uint8 r, g, b;
	RwImVertexIndex *iptr;
	RwIm3DVertex *vptr;

	// Enter the C shared-buffer algorithm with the original arguments
	RenderBuffer_ClearRenderBuffer();
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, nil);

	for(i = 0; i < colModel->numTriangles; i++){
		// Invoke the complete C collision owner at the original native lifetime or operation boundary
		verts[0] = CV(ColModel_GetTrianglePoint(colModel,colModel->triangles[i].a));
		// Invoke the complete C collision owner at the original native lifetime or operation boundary
		verts[1] = CV(ColModel_GetTrianglePoint(colModel,colModel->triangles[i].b));
		// Invoke the complete C collision owner at the original native lifetime or operation boundary
		verts[2] = CV(ColModel_GetTrianglePoint(colModel,colModel->triangles[i].c));
		verts[0] = MatPoint(mat, verts[0]);
		verts[1] = MatPoint(mat, verts[1]);
		verts[2] = MatPoint(mat, verts[2]);

		s = colModel->triangles[i].surface;
		GetSurfaceColor(s, &r, &g, &b);

		if(s > SURFACE_METAL_GATE){
			r = General_GetRandomNumber();
			g = General_GetRandomNumber();
			b = General_GetRandomNumber();
			printf("Illegal surfacetype:%d on MI:%d\n", s, id);
		}

		// Enter the C shared-buffer algorithm with the original arguments
		RenderBuffer_StartStoringLegacy(6, 3, &iptr, &vptr);
		RwIm3DVertexSetRGBA(&vptr[0], r, g, b, 255);
		RwIm3DVertexSetRGBA(&vptr[1], r, g, b, 255);
		RwIm3DVertexSetRGBA(&vptr[2], r, g, b, 255);
		RwIm3DVertexSetU(&vptr[0], 0.0f);
		RwIm3DVertexSetV(&vptr[0], 0.0f);
		RwIm3DVertexSetU(&vptr[1], 0.0f);
		RwIm3DVertexSetV(&vptr[1], 1.0f);
		RwIm3DVertexSetU(&vptr[2], 1.0f);
		RwIm3DVertexSetV(&vptr[2], 1.0f);
		RwIm3DVertexSetPos(&vptr[0], verts[0].x, verts[0].y, verts[0].z);
		RwIm3DVertexSetPos(&vptr[1], verts[1].x, verts[1].y, verts[1].z);
		RwIm3DVertexSetPos(&vptr[2], verts[2].x, verts[2].y, verts[2].z);
		iptr[0] = 0; iptr[1] = 1; iptr[2] = 2;
		iptr[3] = 0; iptr[4] = 2; iptr[5] = 1;
		// Enter the C shared-buffer algorithm with the original arguments
		RenderBuffer_StopStoring();
	}

	for(i = 0; i < colModel->numBoxes; i++){
		min = CV(colModel->boxes[i].bounds.min);
		max = CV(colModel->boxes[i].bounds.max);

		verts[0] = MatPoint(mat, V3(min.x, min.y, min.z));
		verts[1] = MatPoint(mat, V3(min.x, min.y, max.z));
		verts[2] = MatPoint(mat, V3(min.x, max.y, min.z));
		verts[3] = MatPoint(mat, V3(min.x, max.y, max.z));
		verts[4] = MatPoint(mat, V3(max.x, min.y, min.z));
		verts[5] = MatPoint(mat, V3(max.x, min.y, max.z));
		verts[6] = MatPoint(mat, V3(max.x, max.y, min.z));
		verts[7] = MatPoint(mat, V3(max.x, max.y, max.z));

		s = colModel->boxes[i].surface;
		GetSurfaceColor(s, &r, &g, &b);

		// Enter the C shared-buffer algorithm with the original arguments
		RenderBuffer_StartStoringLegacy(36, 8, &iptr, &vptr);
		RwIm3DVertexSetRGBA(&vptr[0], r, g, b, 255);
		RwIm3DVertexSetRGBA(&vptr[1], r, g, b, 255);
		RwIm3DVertexSetRGBA(&vptr[2], r, g, b, 255);
		RwIm3DVertexSetRGBA(&vptr[3], r, g, b, 255);
		RwIm3DVertexSetRGBA(&vptr[4], r, g, b, 255);
		RwIm3DVertexSetRGBA(&vptr[5], r, g, b, 255);
		RwIm3DVertexSetRGBA(&vptr[6], r, g, b, 255);
		RwIm3DVertexSetRGBA(&vptr[7], r, g, b, 255);
		RwIm3DVertexSetU(&vptr[0], 0.0f);
		RwIm3DVertexSetV(&vptr[0], 0.0f);
		RwIm3DVertexSetU(&vptr[1], 0.0f);
		RwIm3DVertexSetV(&vptr[1], 1.0f);
		RwIm3DVertexSetU(&vptr[2], 1.0f);
		RwIm3DVertexSetV(&vptr[2], 1.0f);
		RwIm3DVertexSetU(&vptr[3], 0.0f);
		RwIm3DVertexSetV(&vptr[3], 0.0f);
		RwIm3DVertexSetU(&vptr[4], 0.0f);
		RwIm3DVertexSetV(&vptr[4], 1.0f);
		RwIm3DVertexSetU(&vptr[5], 1.0f);
		RwIm3DVertexSetV(&vptr[5], 1.0f);
		RwIm3DVertexSetU(&vptr[6], 0.0f);
		RwIm3DVertexSetV(&vptr[6], 1.0f);
		RwIm3DVertexSetU(&vptr[7], 1.0f);
		RwIm3DVertexSetV(&vptr[7], 1.0f);
		RwIm3DVertexSetPos(&vptr[0], verts[0].x, verts[0].y, verts[0].z);
		RwIm3DVertexSetPos(&vptr[1], verts[1].x, verts[1].y, verts[1].z);
		RwIm3DVertexSetPos(&vptr[2], verts[2].x, verts[2].y, verts[2].z);
		RwIm3DVertexSetPos(&vptr[3], verts[3].x, verts[3].y, verts[3].z);
		RwIm3DVertexSetPos(&vptr[4], verts[4].x, verts[4].y, verts[4].z);
		RwIm3DVertexSetPos(&vptr[5], verts[5].x, verts[5].y, verts[5].z);
		RwIm3DVertexSetPos(&vptr[6], verts[6].x, verts[6].y, verts[6].z);
		RwIm3DVertexSetPos(&vptr[7], verts[7].x, verts[7].y, verts[7].z);
		iptr[0] = 0; iptr[1] = 1; iptr[2] = 2;
		iptr[3] = 1; iptr[4] = 3; iptr[5] = 2;
		iptr[6] = 1; iptr[7] = 5; iptr[8] = 7;
		iptr[9] = 1; iptr[10] = 7; iptr[11] = 3;
		iptr[12] = 2; iptr[13] = 3; iptr[14] = 7;
		iptr[15] = 2; iptr[16] = 7; iptr[17] = 6;
		iptr[18] = 0; iptr[19] = 5; iptr[20] = 1;
		iptr[21] = 0; iptr[22] = 4; iptr[23] = 5;
		iptr[24] = 0; iptr[25] = 2; iptr[26] = 4;
		iptr[27] = 2; iptr[28] = 6; iptr[29] = 4;
		iptr[30] = 4; iptr[31] = 6; iptr[32] = 7;
		iptr[33] = 4; iptr[34] = 7; iptr[35] = 5;
		// Enter the C shared-buffer algorithm with the original arguments
		RenderBuffer_StopStoring();
	}
 
	// Enter the C shared-buffer algorithm with the original arguments
	RenderBuffer_RenderStuffInBuffer();
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
}

bool
Collision_TestLineBoxP(const CColLine *line, const CBox *box)
{
	return CollisionTests_TestLineBox(line, box);
}

int32
Collision_ProcessColModelsP(const CMatrix *matrixA, CColModel *modelA, const CMatrix *matrixB, CColModel *modelB, CColPoint *spherepoints)
{
	return CollisionModel_ProcessColModels(matrixA->f, modelA, matrixB->f, modelB, spherepoints, nil, nil, &Collision_ms_colModelCache);
}
//- rouz edit (Claude)
