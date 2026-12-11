//+ rouz edit (ChatGPT)
//+ rouz edit (Claude)
// The occlusion volumes, in C
//- rouz edit (Claude)
#include "common.h"
#include "VectorMath.h"
#include "ColModel.h"
#include "ModelRegistry.h"
#include "General.h"
#include "CollisionVector_native.h"

#include "main.h"
#include "Entity.h"
#include "Occlusion.h"
#include "RendererLogic.h"
#include "Game.h"
#include "Camera.h"
#include "Vector.h"
#include "Draw.h"
#include "Timer.h"
#include "RwHelper.h"
#include "VarConsole.h"

//+ rouz edit (Claude)
#define ENT(e) Entity_GetData(e)

// CMatrix * CVector
static CVector
MatTimesVec(const CMatrix *mat, CVector vec)
{
	VectorMath3 v = {vec.x, vec.y, vec.z};
	VectorMath3 r = VectorMath_MatrixTimesVector(mat->f, v);
	CVector out = { r.x, r.y, r.z };
	return out;
}

static CVector
Vec3(float x, float y, float z)
{
	CVector v = { x, y, z };
	return v;
}
//- rouz edit (Claude)

int32 Occlusion_NumOccludersOnMap;
int16 Occlusion_FarAwayList;
int16 Occlusion_NearbyList;
int16 Occlusion_ListWalkThroughFA;
int16 Occlusion_PreviousListWalkThroughFA;
int16 Occlusion_NumActiveOccluders;
COccluder Occlusion_aOccluders[NUMOCCLUSIONVOLUMES];
CActiveOccluder Occlusion_aActiveOccluders[NUMACTIVEOCCLUDERS];

CVector gCenterOnScreen;

float gMinYInOccluder;
float gMinXInOccluder;
float gMaxYInOccluder;
float gMaxXInOccluder;

bool gOccluderCoorsValid[8];
CVector gOccluderCoorsOnScreen[8];
CVector gOccluderCoors[8];

#ifndef MASTER
bool bDispayOccDebugStuff; // disPAY, yeah
#endif

void
Occlusion_Init(void)
{
	Occlusion_NumOccludersOnMap = 0;
#ifndef MASTER
	VarConsole_AddBool(&VarConsole,"Occlusion debug", &bDispayOccDebugStuff, true); // rouz edit (ChatGPT)
#endif
	Occlusion_FarAwayList = -1;
	Occlusion_NearbyList = -1;
	Occlusion_ListWalkThroughFA = -1;
	Occlusion_PreviousListWalkThroughFA = -1;
}

void
Occlusion_AddOne(float x, float y, float z, float width, float length, float height, float angle)
{
	if(Occlusion_NumOccludersOnMap >= NUMOCCLUSIONVOLUMES)
		return;

	Occlusion_aOccluders[Occlusion_NumOccludersOnMap].x = x;
	Occlusion_aOccluders[Occlusion_NumOccludersOnMap].y = y;
	Occlusion_aOccluders[Occlusion_NumOccludersOnMap].z = z;
	Occlusion_aOccluders[Occlusion_NumOccludersOnMap].width = width;
	Occlusion_aOccluders[Occlusion_NumOccludersOnMap].length = length;
	Occlusion_aOccluders[Occlusion_NumOccludersOnMap].height = height;
	// Delegate the angle wrapping to the C implementation
	angle = General_RaiseBelow(angle, 0.0f, 360.0f);
	angle = General_ReduceAbove(angle, 360.0f, 360.0f);
	Occlusion_aOccluders[Occlusion_NumOccludersOnMap].angle = angle/360.0f * UINT16_MAX;
	Occlusion_aOccluders[Occlusion_NumOccludersOnMap].listIndex = Occlusion_FarAwayList;
	Occlusion_FarAwayList = Occlusion_NumOccludersOnMap++;
}

//+ rouz edit (Claude)
static float
Occluder_GetAngle(const COccluder *o)
{
	return o->angle*TWOPI/UINT16_MAX;
}

static bool
Occluder_NearCamera(const COccluder *o) {
	CVector cam;
	Camera_GetPosition(&cam);
	float dx = cam.x - o->x, dy = cam.y - o->y, dz = cam.z - o->z;
	return Sqrt(dx*dx + dy*dy + dz*dz) - (Occlusion_LargerSide(o->width, o->length) / 2.0f) < 250.0f;
}
//- rouz edit (Claude)

static bool
DoesInfiniteLineCrossFiniteLine(float p1X, float p1Y, float p2X, float p2Y, float lineX, float lineY, float lineDX, float lineDY)
{
	// Delegate to the C implementation
	return Occlusion_CrossesLine(p1X, p1Y, p2X, p2Y, lineX, lineY, lineDX, lineDY);
}

static bool DoesInfiniteLineTouchScreen(float lineX, float lineY, float lineDX, float lineDY) {
	// Delegate to the C implementation
	return Occlusion_LineTouchesScreen(lineX, lineY, lineDX, lineDY, SCREEN_WIDTH, SCREEN_HEIGHT);
}

static bool IsPointInsideLine(float lineX, float lineY, float lineDX, float lineDY, float pX, float pY, float area) { // rouz edit (Claude)
	// Delegate to the C implementation
	return Occlusion_IsPointInsideLine(lineX, lineY, lineDX, lineDY, pX, pY, area);
}

static bool CalcScreenCoorsWH(CVector in, CVector *out, float *outw, float *outh) { // rouz edit (Claude)
	*out = MatTimesVec(Camera_GetViewMatrixPtr(), in); // rouz edit (Claude)

	if (out->z <= 1.0f) return false;
	
	float recip = 1.0f / out->z;
	out->x *= SCREEN_WIDTH * recip;
	out->y *= SCREEN_HEIGHT * recip;

	float fovScale = DefaultFOV / Draw_GetFOV();

	*outw = fovScale * recip * SCREEN_WIDTH;
	*outh = fovScale * recip * SCREEN_HEIGHT;

	return true;
}

static bool CalcScreenCoors(CVector in, CVector *out) { // rouz edit (Claude)
	*out = MatTimesVec(Camera_GetViewMatrixPtr(), in); // rouz edit (Claude)

	if (out->z <= 1.0f) return false;

	float recip = 1.0f / out->z;
	out->x *= SCREEN_WIDTH * recip;
	out->y *= SCREEN_HEIGHT * recip;

	return true;
}

static bool
Occluder_ProcessLineSegment(int corner1, int corner2, CActiveOccluder *occl) { // rouz edit (Claude)
	if (!gOccluderCoorsValid[corner1] && !gOccluderCoorsValid[corner2])
		return false;

	float x1, y1, x2, y2;

	CVector p1, p2;
	if (!gOccluderCoorsValid[corner1]) {
		float clipDist1 = General_AbsDiff(MatTimesVec(Camera_GetViewMatrixPtr(), gOccluderCoors[corner1]).z, 1.1f);
		float clipDist2 = General_AbsDiff(MatTimesVec(Camera_GetViewMatrixPtr(), gOccluderCoors[corner2]).z, 1.1f);
		float ratio = clipDist2 / (clipDist1 + clipDist2);
		CVector clippedCoors = Vec3((1.0f - ratio) * gOccluderCoors[corner2].x + ratio * gOccluderCoors[corner1].x,
			(1.0f - ratio) * gOccluderCoors[corner2].y + ratio * gOccluderCoors[corner1].y,
			(1.0f - ratio) * gOccluderCoors[corner2].z + ratio * gOccluderCoors[corner1].z); // rouz edit (Claude)

		if (!CalcScreenCoorsWH(clippedCoors, &p1, &x1, &y1))
			return true;
	}
	else {
		p1 = gOccluderCoorsOnScreen[corner1];
	}

	if (!gOccluderCoorsValid[corner2]) {
		float clipDist1 = General_AbsDiff(MatTimesVec(Camera_GetViewMatrixPtr(), gOccluderCoors[corner1]).z, 1.1f);
		float clipDist2 = General_AbsDiff(MatTimesVec(Camera_GetViewMatrixPtr(), gOccluderCoors[corner2]).z, 1.1f);
		float ratio = clipDist1 / (clipDist1 + clipDist2);
		CVector clippedCoors = Vec3((1.0f - ratio) * gOccluderCoors[corner2].x + ratio * gOccluderCoors[corner1].x,
			(1.0f - ratio) * gOccluderCoors[corner2].y + ratio * gOccluderCoors[corner1].y,
			(1.0f - ratio) * gOccluderCoors[corner2].z + ratio * gOccluderCoors[corner1].z); // rouz edit (Claude)

		if (!CalcScreenCoorsWH(clippedCoors, &p2, &x2, &y2))
			return true;
	}
	else {
		p2 = gOccluderCoorsOnScreen[corner2];
	}

	// Delegate the extension of the bounds of the occluder to the C implementation
	Occlusion_ExtendBounds(&gMinXInOccluder, &gMaxXInOccluder, &gMinYInOccluder, &gMaxYInOccluder, p1.x, p1.y, p2.x, p2.y);

	//+ rouz edit (Claude)
	CVector2D origin, direction;
	origin.x = p1.x;
	origin.y = p1.y;
	direction.x = p2.x - p1.x;
	direction.y = p2.y - p1.y;

	// Make sure lines are counter-clockwise around center
	if (!IsPointInsideLine(origin.x, origin.y, direction.x, direction.y, gCenterOnScreen.x, gCenterOnScreen.y, 0.0f)) {
		origin.x += direction.x;
		origin.y += direction.y;
		direction.x *= -1.0f;
		direction.y *= -1.0f;
	}

	float magnitude = Sqrt(direction.x*direction.x + direction.y*direction.y);

	occl->lines[occl->linesCount].origin = origin;
	occl->lines[occl->linesCount].direction.x = direction.x / magnitude;
	occl->lines[occl->linesCount].direction.y = direction.y / magnitude;
	occl->lines[occl->linesCount].length = magnitude;
	//- rouz edit (Claude)

	if (!DoesInfiniteLineTouchScreen(origin.x, origin.y, direction.x, direction.y))
		return !IsPointInsideLine(origin.x, origin.y, direction.x, direction.y, SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f, 0.0f);

	occl->linesCount++;
	
	return false;
}

static bool
Occluder_ProcessOneOccluder(const COccluder *o, CActiveOccluder *occl) { // rouz edit (Claude)
	float outX, outY;

	occl->linesCount = 0;
	CVector pos = Vec3(o->x, o->y, o->z); // rouz edit (Claude)

	if (!CalcScreenCoorsWH(pos, &gCenterOnScreen, &outX, &outY) || gCenterOnScreen.z < -150.0f || gCenterOnScreen.z > 300.0f) {
		return false;
	}

	occl->radius = Occlusion_LargerSide(o->width, o->length) * 0.35f + gCenterOnScreen.z;

	// Delegate the box and its faces to the C implementation
	float boxPos[3] = { pos.x, pos.y, pos.z };
	CVector cam;
	Camera_GetPosition(&cam); // rouz edit (Claude)
	float boxCam[3] = { cam.x, cam.y, cam.z };
	float boxCorners[8][3];
	bool bFrontFace[6];
	Occluder_BuildBox(boxPos, boxCam, o->length, o->width, o->height, Occluder_GetAngle(o), boxCorners, bFrontFace); // rouz edit (Claude)
	for(int i = 0; i < 8; i++)
		gOccluderCoors[i] = Vec3(boxCorners[i][0], boxCorners[i][1], boxCorners[i][2]); // rouz edit (Claude)

	for(int i = 0; i < 8; i++)
		gOccluderCoorsValid[i] = CalcScreenCoorsWH(gOccluderCoors[i], &gOccluderCoorsOnScreen[i], &outX, &outY); // rouz edit (Claude)

	gMinYInOccluder = 999999.875f;
	gMinXInOccluder = 999999.875f;
	gMaxYInOccluder = -999999.875f;
	gMaxXInOccluder = -999999.875f;

	// Between two differently facing sides we see an edge, so process those
	if (bFrontFace[2] != bFrontFace[0] && Occluder_ProcessLineSegment(0, 4, occl))
		return false;
	if (bFrontFace[3] != bFrontFace[0] && Occluder_ProcessLineSegment(2, 6, occl))
		return false;
	if (bFrontFace[4] != bFrontFace[0] && Occluder_ProcessLineSegment(0, 2, occl))
		return false;
	if (bFrontFace[5] != bFrontFace[0] && Occluder_ProcessLineSegment(4, 6, occl))
		return false;
	if (bFrontFace[2] != bFrontFace[1] && Occluder_ProcessLineSegment(1, 5, occl))
		return false;
	if (bFrontFace[3] != bFrontFace[1] && Occluder_ProcessLineSegment(3, 7, occl))
		return false;
	if (bFrontFace[4] != bFrontFace[1] && Occluder_ProcessLineSegment(1, 3, occl))
		return false;
	if (bFrontFace[5] != bFrontFace[1] && Occluder_ProcessLineSegment(5, 7, occl))
		return false;
	if (bFrontFace[4] != bFrontFace[2] && Occluder_ProcessLineSegment(0, 1, occl))
		return false;
	if (bFrontFace[3] != bFrontFace[4] && Occluder_ProcessLineSegment(2, 3, occl))
		return false;
	if (bFrontFace[5] != bFrontFace[3] && Occluder_ProcessLineSegment(6, 7, occl))
		return false;
	if (bFrontFace[2] != bFrontFace[5] && Occluder_ProcessLineSegment(4, 5, occl))
		return false;

	if (gMaxXInOccluder - gMinXInOccluder < SCREEN_WIDTH * 0.1f ||
		gMaxYInOccluder - gMinYInOccluder < SCREEN_HEIGHT * 0.07f)
		return false;

	return true;
}

bool
Occlusion_OccluderHidesBehind(CActiveOccluder *occl1, CActiveOccluder *occl2) {
	for (int i = 0; i < occl1->linesCount; i++) {
		for (int j = 0; j < occl2->linesCount; j++) {
			if (!IsPointInsideLine(occl2->lines[j].origin.x, occl2->lines[j].origin.y, occl2->lines[j].direction.x,
				occl2->lines[j].direction.y, occl1->lines[i].origin.x, occl1->lines[i].origin.y, 0.0f)) 
					return false;
			
			
			if (!IsPointInsideLine(occl2->lines[j].origin.x, occl2->lines[j].origin.y, occl2->lines[j].direction.x,
				occl2->lines[j].direction.y, (occl1->lines[i].origin.x + occl1->lines[i].direction.x * occl1->lines[i].length),
				(occl1->lines[i].origin.y + occl1->lines[i].direction.y * occl1->lines[i].length), 0.0f)) 
					return false;
		}
	}

	return true;
}

void
Occlusion_ProcessBeforeRendering(void)
{
	Occlusion_NumActiveOccluders = 0;

#ifndef MASTER
	if (gbModelViewer)
		return;
#endif

	if (Game_currArea != AREA_MAIN_MAP)
		return;

	if (Occlusion_ListWalkThroughFA == -1) {
		Occlusion_PreviousListWalkThroughFA = -1;
		Occlusion_ListWalkThroughFA = Occlusion_FarAwayList;
	}

	int i;
	for (i = 0; i < 16 && Occlusion_ListWalkThroughFA != -1; i++) {
		if (Occluder_NearCamera(&Occlusion_aOccluders[Occlusion_ListWalkThroughFA])) {
			int prevListWalkThroughFA = Occlusion_ListWalkThroughFA;

			if (Occlusion_PreviousListWalkThroughFA == -1) {
				Occlusion_FarAwayList = Occlusion_aOccluders[Occlusion_ListWalkThroughFA].listIndex;
			}
			else {
				Occlusion_aOccluders[Occlusion_PreviousListWalkThroughFA].listIndex = Occlusion_aOccluders[Occlusion_ListWalkThroughFA].listIndex;
			}

			int prevNearbyList = Occlusion_NearbyList;
			Occlusion_ListWalkThroughFA = Occlusion_aOccluders[Occlusion_ListWalkThroughFA].listIndex;
			Occlusion_NearbyList = prevListWalkThroughFA;
			Occlusion_aOccluders[prevListWalkThroughFA].listIndex = prevNearbyList;
		}
		else {
			Occlusion_PreviousListWalkThroughFA = Occlusion_ListWalkThroughFA;
			Occlusion_ListWalkThroughFA = Occlusion_aOccluders[Occlusion_ListWalkThroughFA].listIndex;
		}
	}

	int prevNearbyList = -1;
	int tmpNearbyList = Occlusion_NearbyList;
	int indexTmpNearbyList, storeTmpNearbyList, prevFarAwayList;
	while (tmpNearbyList != -1)
	{
		if (Occlusion_NumActiveOccluders < NUMACTIVEOCCLUDERS && Occluder_ProcessOneOccluder(&Occlusion_aOccluders[tmpNearbyList], &Occlusion_aActiveOccluders[Occlusion_NumActiveOccluders]))
			++Occlusion_NumActiveOccluders;

		indexTmpNearbyList = tmpNearbyList;
		if (Occluder_NearCamera(&Occlusion_aOccluders[indexTmpNearbyList]))
		{
			prevNearbyList = tmpNearbyList;
			tmpNearbyList = Occlusion_aOccluders[indexTmpNearbyList].listIndex;

		}
		else
		{
			storeTmpNearbyList = tmpNearbyList;
			if (prevNearbyList == -1) {
				Occlusion_NearbyList = Occlusion_aOccluders[indexTmpNearbyList].listIndex;
			}
			else {
				Occlusion_aOccluders[prevNearbyList].listIndex = Occlusion_aOccluders[indexTmpNearbyList].listIndex;
			}
			tmpNearbyList = Occlusion_aOccluders[indexTmpNearbyList].listIndex;
			prevFarAwayList = Occlusion_FarAwayList;
			Occlusion_FarAwayList = storeTmpNearbyList;
			Occlusion_aOccluders[storeTmpNearbyList].listIndex = prevFarAwayList;
		}
	}

	for (i = 0; i < Occlusion_NumActiveOccluders; i++) {
		for (int j = 0; j < Occlusion_NumActiveOccluders; j++) {
			if (i != j && Occlusion_aActiveOccluders[j].radius < Occlusion_aActiveOccluders[i].radius) {
				if (Occlusion_OccluderHidesBehind(&Occlusion_aActiveOccluders[i], &Occlusion_aActiveOccluders[j])) {
					for (int k = i; k < Occlusion_NumActiveOccluders - 1; k++) {
						for (int l = 0; l < Occlusion_aActiveOccluders[k + 1].linesCount; l++)
							Occlusion_aActiveOccluders[k].lines[l] = Occlusion_aActiveOccluders[k + 1].lines[l];
						Occlusion_aActiveOccluders[k].linesCount = Occlusion_aActiveOccluders[k + 1].linesCount;
						Occlusion_aActiveOccluders[k].radius = Occlusion_aActiveOccluders[k + 1].radius;
					}
					Occlusion_NumActiveOccluders--;
					i--;
					// Taken from Mobile!
#ifdef FIX_BUGS
					if (i == -1) {
						i = 0;
					}
#endif
				}
			}
		}
	}
}

static bool ActiveOccluder_IsPointWithinOcclusionArea(const CActiveOccluder *occl, float pX, float pY, float area) { // rouz edit (Claude)
	const ActiveOccluderLine *lines = occl->lines; // rouz edit (Claude)
	for (int i = 0; i < occl->linesCount; i++) {
		if (!IsPointInsideLine(lines[i].origin.x, lines[i].origin.y, lines[i].direction.x, lines[i].direction.y, pX, pY, area))
			return false;
	}

	return true;
}

bool Occlusion_IsAABoxOccluded(CVector pos, float width, float length, float height) {

	CVector coors;
	float outW, outH;

	if (!Occlusion_NumActiveOccluders || !CalcScreenCoorsWH(pos, &coors, &outW, &outH))
		return false;

	// Delegate the side and the area to the C implementation
	float side = Occlusion_BoxSide(width, length, height);
	float area = Occlusion_TestArea(outW, outH, side);

	CVector minCorner, maxCorner;

	minCorner.x = pos.x - width / 2.0f;
	minCorner.y = pos.y - length / 2.0f;
	minCorner.z = pos.z - height / 2.0f;

	maxCorner.x = pos.x + width / 2.0f;
	maxCorner.y = pos.y + length / 2.0f;
	maxCorner.z = pos.z + height / 2.0f;

	for (int i = 0; i < Occlusion_NumActiveOccluders; i++) {
		if (Occlusion_OccluderInFront(coors.z, side, Occlusion_aActiveOccluders[i].radius)) {
			if (ActiveOccluder_IsPointWithinOcclusionArea(&Occlusion_aActiveOccluders[i], coors.x, coors.y, area))
				return true;

			if (ActiveOccluder_IsPointWithinOcclusionArea(&Occlusion_aActiveOccluders[i], coors.x, coors.y, 0.0f)) {
				if (CalcScreenCoors(minCorner, &coors) && !ActiveOccluder_IsPointWithinOcclusionArea(&Occlusion_aActiveOccluders[i], coors.x, coors.y, 0.0f)) continue;
				if (CalcScreenCoors(Vec3(maxCorner.x, maxCorner.y, minCorner.z), &coors) && !ActiveOccluder_IsPointWithinOcclusionArea(&Occlusion_aActiveOccluders[i], coors.x, coors.y, 0.0f)) continue;
				if (CalcScreenCoors(Vec3(maxCorner.x, minCorner.y, maxCorner.z), &coors) && !ActiveOccluder_IsPointWithinOcclusionArea(&Occlusion_aActiveOccluders[i], coors.x, coors.y, 0.0f)) continue;
				if (CalcScreenCoorsWH(Vec3(minCorner.x, maxCorner.y, maxCorner.z), &coors, &outW, &outH) && !ActiveOccluder_IsPointWithinOcclusionArea(&Occlusion_aActiveOccluders[i], coors.x, coors.y, 0.0f)) continue;

				return true;
			}
		}
	}

	return false;
}

bool Occlusion_IsPositionOccluded(CVector pos, float side) {

	CVector coors;
	float width, height;

	if (!Occlusion_NumActiveOccluders || !CalcScreenCoorsWH(pos, &coors, &width, &height))
		return false;

	float area = Occlusion_TestArea(width, height, side);

	for (int i = 0; i < Occlusion_NumActiveOccluders; i++) {
		if (Occlusion_OccluderInFront(coors.z, side, Occlusion_aActiveOccluders[i].radius))
			if (ActiveOccluder_IsPointWithinOcclusionArea(&Occlusion_aActiveOccluders[i], coors.x, coors.y, area))
				return true;
	}

	return false;
}

#ifndef MASTER
#include "Lines.h"

RwIm2DVertex vertexbufferT[2];

void Occlusion_Render() {
	if (!bDispayOccDebugStuff || !((*Timer_GetTimeInMilliseconds()) & 0x200))
		return;

	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, FALSE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, FALSE);

	float recipz = 1.0f/RwCameraGetNearClipPlane(Scene.camera);
	for (int i = 0; i < Occlusion_NumActiveOccluders; i++) {
		for (int j = 0; j < Occlusion_aActiveOccluders[i].linesCount; j++) {
			RwIm2DVertexSetScreenX(&vertexbufferT[0], Occlusion_aActiveOccluders[i].lines[j].origin.x);
			RwIm2DVertexSetScreenY(&vertexbufferT[0], Occlusion_aActiveOccluders[i].lines[j].origin.y);
			RwIm2DVertexSetScreenZ(&vertexbufferT[0], RwIm2DGetNearScreenZ());
			RwIm2DVertexSetCameraZ(&vertexbufferT[0], RwCameraGetNearClipPlane(Scene.camera));
			RwIm2DVertexSetRecipCameraZ(&vertexbufferT[0], recipz);

			RwIm2DVertexSetScreenX(&vertexbufferT[1],
				Occlusion_aActiveOccluders[i].lines[j].origin.x + Occlusion_aActiveOccluders[i].lines[j].direction.x * Occlusion_aActiveOccluders[i].lines[j].length);
			RwIm2DVertexSetScreenY(&vertexbufferT[1],
				Occlusion_aActiveOccluders[i].lines[j].origin.y + Occlusion_aActiveOccluders[i].lines[j].direction.y * Occlusion_aActiveOccluders[i].lines[j].length);
			RwIm2DVertexSetScreenZ(&vertexbufferT[1], RwIm2DGetNearScreenZ());
			RwIm2DVertexSetCameraZ(&vertexbufferT[1], RwCameraGetNearClipPlane(Scene.camera));
			RwIm2DVertexSetRecipCameraZ(&vertexbufferT[1], recipz);

			RwIm2DVertexSetIntRGBA(&vertexbufferT[0], 255, 255, 0, 255);
			RwIm2DVertexSetIntRGBA(&vertexbufferT[1], 255, 255, 0, 255);
			RwIm2DRenderLine(vertexbufferT, 2, 0, 1);
		}
	}

	DefinedState();
}
#endif

//+ rouz edit (Claude)
bool Entity_IsEntityOccluded(CEntity *entity) {

	CVector coors;
	float width, height;
	float centre[3];
	Entity_GetBoundCentre(Entity_GetPlaceable(entity), ENT(entity), centre);

	if (Occlusion_NumActiveOccluders == 0 || !CalcScreenCoorsWH(Vec3(centre[0], centre[1], centre[2]), &coors, &width, &height))
		return false;

	float area = Occlusion_LargerSide(width, height) * Entity_GetBoundRadius(ENT(entity)) * 0.9f;

	for (int i = 0; i < Occlusion_NumActiveOccluders; i++) {
		if (coors.z - (Entity_GetBoundRadius(ENT(entity)) * 0.85f) > Occlusion_aActiveOccluders[i].radius) {
			if (ActiveOccluder_IsPointWithinOcclusionArea(&Occlusion_aActiveOccluders[i], coors.x, coors.y, area)) {
				return true;
			}

			if (ActiveOccluder_IsPointWithinOcclusionArea(&Occlusion_aActiveOccluders[i], coors.x, coors.y, 0.0f)) {
				const CMatrix *mat = (const CMatrix*)&Entity_GetPlaceable(entity)->m_matrix;
				CColModel *col = (CColModel*)ModelRegistry_Collision(ModelRegistry_Get(ENT(entity)->m_modelIndex));
				CVector min = MatTimesVec(mat, Vec3(col->boundingBox.min.x, col->boundingBox.min.y, col->boundingBox.min.z));
				CVector max = MatTimesVec(mat, Vec3(col->boundingBox.max.x, col->boundingBox.max.y, col->boundingBox.max.z));

				if (CalcScreenCoors(min, &coors) && !ActiveOccluder_IsPointWithinOcclusionArea(&Occlusion_aActiveOccluders[i], coors.x, coors.y, 0.0f)) continue;
				if (CalcScreenCoors(Vec3(max.x, max.y, min.z), &coors) && !ActiveOccluder_IsPointWithinOcclusionArea(&Occlusion_aActiveOccluders[i], coors.x, coors.y, 0.0f)) continue;
				if (CalcScreenCoors(Vec3(max.x, min.y, max.z), &coors) && !ActiveOccluder_IsPointWithinOcclusionArea(&Occlusion_aActiveOccluders[i], coors.x, coors.y, 0.0f)) continue;
				if (CalcScreenCoors(Vec3(min.x, max.y, max.z), &coors) && !ActiveOccluder_IsPointWithinOcclusionArea(&Occlusion_aActiveOccluders[i], coors.x, coors.y, 0.0f)) continue;

				return true;
			}
		}
	}

	return false;
}
//- rouz edit (Claude)
//- rouz edit (ChatGPT)
