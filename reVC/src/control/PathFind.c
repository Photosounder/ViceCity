//+ rouz edit (Claude)
// The road and pavement path finder (ThePaths) and the route search of peds, in C
#include "common.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "General.h"
#include "FileMgr.h"	// only needed for empty function
#include "Camera.h"
#include "Vehicle.h"
#include "World.h"
#include "Lines.h"	// for debug
#include "Lists.h"
#include "PathFind.h"
#include "PathLogic.h"
#include "WorldLogic.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "EntityLogic.h"
#include "ModelRegistry.h"
#include "BaseModelInfo.h"
#include "ColModel.h"
#include "VectorMath.h"

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)

bool gbShowPedPaths;
bool gbShowCarPaths;
bool gbShowCarPathsLinks;

CPathFind ThePaths;

#define MAX_DIST INT16_MAX-1
#define MIN_PED_ROUTE_DISTANCE 23.8f


#define NUMTEMPNODES 5000
#define NUMDETACHED_CARS 1024
#define NUMDETACHED_PEDS 1214
#define NUMTEMPEXTERNALNODES 4600

CPathInfoForObject *InfoForTileCars;
CPathInfoForObject *InfoForTilePeds;

CPathInfoForObject *DetachedInfoForTileCars;
CPathInfoForObject *DetachedInfoForTilePeds;
CTempNodeExternal *TempExternalNodes;
int32 NumTempExternalNodes;
int32 NumDetachedPedNodeGroups;
int32 NumDetachedCarNodeGroups;

// Small vector helpers standing in for the CVector operators
static CVector V3(float x, float y, float z) { CVector v = { x, y, z }; return v; }
static CVector VAdd(CVector a, CVector b) { return V3(a.x+b.x, a.y+b.y, a.z+b.z); }
static CVector VSub(CVector a, CVector b) { return V3(a.x-b.x, a.y-b.y, a.z-b.z); }
static CVector VScale(CVector a, float s) { return V3(a.x*s, a.y*s, a.z*s); }
static float VMagSqr(CVector a) { return a.x*a.x + a.y*a.y + a.z*a.z; }
static float VMag(CVector a) { return Sqrt(VMagSqr(a)); }
// CVector2D::Normalise
static void Normalise2D(float *x, float *y)
{
	float sq = *x * *x + *y * *y;
	if(sq > 0.0f){
		float invsqrt = RecipSqrt(sq);
		*x *= invsqrt;
		*y *= invsqrt;
	}else
		*x = 1.0f;
}
// NormalizeXY
static void NormalizeXY2(float *x, float *y)
{
	float l = Sqrt(*x * *x + *y * *y);
	if(l != 0.0f){
		*x /= l;
		*y /= l;
	}else
		*x = 1.0f;
}
// Distance2D(CVector2D, x, y)
static float Dist2D(CVector v, float x, float y) { return Sqrt((v.x-x)*(v.x-x) + (v.y-y)*(v.y-y)); }

// The CPathNode accessors
static CVector NodePos(const CPathNodeData *n) { return V3(n->x/8.0f, n->y/8.0f, n->z/8.0f); }
static void NodeSetPos(CPathNodeData *n, CVector p) { n->x = p.x*8.0f; n->y = p.y*8.0f; n->z = p.z*8.0f; }
static float NodeX(const CPathNodeData *n) { return n->x/8.0f; }
static float NodeY(const CPathNodeData *n) { return n->y/8.0f; }
static float NodeZ(const CPathNodeData *n) { return n->z/8.0f; }
static CPathNodeData *NodePrev(const CPathNodeData *n) { return PathFind_GetNode(n->prevIndex); }
static CPathNodeData *NodeNext(const CPathNodeData *n) { return PathFind_GetNode(n->nextIndex); }
static void NodeSetPrev(CPathNodeData *n, CPathNodeData *node) { n->prevIndex = PathFind_GetIndex(node); }
static void NodeSetNext(CPathNodeData *n, CPathNodeData *node) { n->nextIndex = PathFind_GetIndex(node); }

// The connection accessors of CPathFind
static uint16 ConnectedNode(int id) { return ThePaths.m_connections[id] & 0x3FFF; }
static bool ConnectionCrossesRoad(int id) { return !!(ThePaths.m_connections[id] & 0x8000); }
static bool ConnectionHasTrafficLight(int id) { return !!(ThePaths.m_connections[id] & 0x4000); }

static CColModel *
EntityColModel(void *e)
{
	return (CColModel*)((CBaseModelInfoData*)ModelRegistry_Get(ENT(e)->m_modelIndex))->m_colModel;
}

bool
PedPath_CalcPedRoute(int8 pathType, CVector position, CVector destination, CVector *pointPoses, int16 *pointsFound, int16 maxPoints)
{
	*pointsFound = 0;
	CVector vecDistance = VSub(destination, position);
	// Delegate the check of the distance of the route to the C implementation
	if (PathLogic_RouteTooFar(vecDistance.x, vecDistance.y, vecDistance.z, MIN_PED_ROUTE_DISTANCE))
		return false;
	CVector vecPos = VScale(VAdd(position, destination), 0.5f);
	CVector vecSectorStartPos = V3(vecPos.x - 14.0f, vecPos.y - 14.0f, vecPos.z);
	float vecSectorEndPosX = vecPos.x + 28.0f, vecSectorEndPosY = vecPos.x + 28.0f;
	const int16 nodeStartX = (position.x - vecSectorStartPos.x) / 0.7f;
	const int16 nodeStartY = (position.y - vecSectorStartPos.y) / 0.7f;
	const int16 nodeEndX = (destination.x - vecSectorStartPos.x) / 0.7f;
	const int16 nodeEndY = (destination.y - vecSectorStartPos.y) / 0.7f;
	if (nodeStartX == nodeEndX && nodeStartY == nodeEndY)
		return false;
	CPedPathNode pathNodes[40][40];
	CPedPathNode pathNodesList[416];
	for (int32 x = 0; x < 40; x++) {
		for (int32 y = 0; y < 40; y++) {
			pathNodes[x][y].bBlockade = false;
			pathNodes[x][y].id = INT16_MAX;
			pathNodes[x][y].nodeIdX = x;
			pathNodes[x][y].nodeIdY = y;
		}
	}
	World_AdvanceCurrentScanCode();
	if (pathType != ROUTE_NO_BLOCKADE) {
		// Delegate the range of sectors to the C implementation
		int nStartX, nStartY, nEndX, nEndY;
		World_ClampSectorRange(World_GetSectorIndexX(vecSectorStartPos.x), World_GetSectorIndexX(vecSectorEndPosX), NUMSECTORS_X, &nStartX, &nEndX);
		World_ClampSectorRange(World_GetSectorIndexY(vecSectorStartPos.y), World_GetSectorIndexY(vecSectorEndPosY), NUMSECTORS_Y, &nStartY, &nEndY);
		for (int32 y = nStartY; y <= nEndY; y++) {
			for (int32 x = nStartX; x <= nEndX; x++) {
				CSector *pSector = World_GetSector(x, y);
				PedPath_AddBlockadeSectorList(&pSector->m_lists[ENTITYLIST_VEHICLES], pathNodes, &vecSectorStartPos);
				PedPath_AddBlockadeSectorList(&pSector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], pathNodes, &vecSectorStartPos);
				PedPath_AddBlockadeSectorList(&pSector->m_lists[ENTITYLIST_OBJECTS], pathNodes, &vecSectorStartPos);
				PedPath_AddBlockadeSectorList(&pSector->m_lists[ENTITYLIST_OBJECTS_OVERLAP], pathNodes, &vecSectorStartPos);
			}
		}
	}
	for (int32 i = 0; i < 416; i++) {
		pathNodesList[i].prev = nil;
		pathNodesList[i].next = nil;
	}
	CPedPathNode *pStartPathNode = &pathNodes[nodeStartX][nodeStartY];
	CPedPathNode *pEndPathNode = &pathNodes[nodeEndX][nodeEndY];
	pEndPathNode->bBlockade = false;
	pEndPathNode->id = 0;
	pEndPathNode->prev = nil;
	pEndPathNode->next = pathNodesList;
	pathNodesList[0].prev = pEndPathNode;
	int32 pathNodeIndex = 0;
	CPedPathNode *pPreviousNode = nil;
	for (; pathNodeIndex < 414; pathNodeIndex++)
	{
		pPreviousNode = pathNodesList[pathNodeIndex].prev;
		while (pPreviousNode && pPreviousNode != pStartPathNode) {
			const uint8 nodeIdX = pPreviousNode->nodeIdX;
			const uint8 nodeIdY = pPreviousNode->nodeIdY;
			if (nodeIdX > 0) {
				PedPath_AddNodeToPathList(&pathNodes[nodeIdX - 1][nodeIdY], pathNodeIndex + 5, pathNodesList);
				if (nodeIdY > 0)
					PedPath_AddNodeToPathList(&pathNodes[nodeIdX - 1][nodeIdY - 1], pathNodeIndex + 7, pathNodesList);
				if (nodeIdY < 39)
					PedPath_AddNodeToPathList(&pathNodes[nodeIdX - 1][nodeIdY + 1], pathNodeIndex + 7, pathNodesList);
			}
			if (nodeIdX < 39) {
				PedPath_AddNodeToPathList(&pathNodes[nodeIdX + 1][nodeIdY], pathNodeIndex + 5, pathNodesList);
				if (nodeIdY > 0)
					PedPath_AddNodeToPathList(&pathNodes[nodeIdX + 1][nodeIdY - 1], pathNodeIndex + 7, pathNodesList);
				if (nodeIdY < 39)
					PedPath_AddNodeToPathList(&pathNodes[nodeIdX + 1][nodeIdY + 1], pathNodeIndex + 7, pathNodesList);
			}
			if (nodeIdY > 0)
				PedPath_AddNodeToPathList(&pathNodes[nodeIdX][nodeIdY - 1], pathNodeIndex + 5, pathNodesList);
			if (nodeIdY < 39)
				PedPath_AddNodeToPathList(&pathNodes[nodeIdX][nodeIdY + 1], pathNodeIndex + 5, pathNodesList);
			pPreviousNode = pPreviousNode->prev;
			if (!pPreviousNode)
				break;
		}

		if (pPreviousNode && pPreviousNode == pStartPathNode)
			break;
	}
	if (pathNodeIndex == 414)
		return false;
	CPedPathNode *pPathNode = pStartPathNode;
	for (*pointsFound = 0; pPathNode != pEndPathNode && *pointsFound < maxPoints; ++ *pointsFound) {
		const uint8 nodeIdX = pPathNode->nodeIdX;
		const uint8 nodeIdY = pPathNode->nodeIdY;
		if (nodeIdX > 0 && pathNodes[nodeIdX - 1][nodeIdY].id + 5 == pPathNode->id)
			pPathNode = &pathNodes[nodeIdX - 1][nodeIdY];
		else if (nodeIdX > 39 && pathNodes[nodeIdX + 1][nodeIdY].id + 5 == pPathNode->id)
			pPathNode = &pathNodes[nodeIdX + 1][nodeIdY];
		else if (nodeIdY > 0 && pathNodes[nodeIdX][nodeIdY - 1].id + 5 == pPathNode->id)
			pPathNode = &pathNodes[nodeIdX][nodeIdY - 1];
		else if (nodeIdY > 39 && pathNodes[nodeIdX][nodeIdY + 1].id + 5 == pPathNode->id)
			pPathNode = &pathNodes[nodeIdX][nodeIdY + 1];
		else if (nodeIdX > 0 && nodeIdY > 0 && pathNodes[nodeIdX - 1][nodeIdY - 1].id + 7 == pPathNode->id)
			pPathNode = &pathNodes[nodeIdX - 1][nodeIdY - 1];
		else if (nodeIdX > 0 && nodeIdY < 39 && pathNodes[nodeIdX - 1][nodeIdY + 1].id + 7 == pPathNode->id)
			pPathNode = &pathNodes[nodeIdX - 1][nodeIdY + 1];
		else if (nodeIdX < 39 && nodeIdY > 0 && pathNodes[nodeIdX + 1][nodeIdY - 1].id + 7 == pPathNode->id)
			pPathNode = &pathNodes[nodeIdX + 1][nodeIdY - 1];
		else if (nodeIdX < 39 && nodeIdY < 39 && pathNodes[nodeIdX + 1][nodeIdY + 1].id + 7 == pPathNode->id)
			pPathNode = &pathNodes[nodeIdX + 1][nodeIdY + 1];
		pointPoses[*pointsFound] = vecSectorStartPos;
		pointPoses[*pointsFound].x += pPathNode->nodeIdX * 0.7f;
		pointPoses[*pointsFound].y += pPathNode->nodeIdY * 0.7f;
	}
	return true;
}


void
PedPath_AddNodeToPathList(CPedPathNode *pNodeToAdd, int16 id, CPedPathNode *pNodeList)
{
	if (!pNodeToAdd->bBlockade && id < pNodeToAdd->id) {
		if (pNodeToAdd->id != INT16_MAX)
			PedPath_RemoveNodeFromList(pNodeToAdd);
		PedPath_AddNodeToList(pNodeToAdd, id, pNodeList);
	}
}

void
PedPath_RemoveNodeFromList(CPedPathNode *pNode)
{
	// Delegate to the C implementation
	PathLogic_RemoveNodeFromList(pNode);
}

void
PedPath_AddNodeToList(CPedPathNode *pNode, int16 index, CPedPathNode *pList)
{
	// Delegate to the C implementation
	PathLogic_AddNodeToList(pNode, index, pList);
}

void
PedPath_AddBlockadeSectorList(CPtrList *list, CPedPathNode(*pathNodes)[40], CVector *pPosition)
{
	CPtrNode* listNode = list->first;
	while (listNode) {
		CEntity* pEntity = (CEntity*)listNode->item;
		if (ENT(pEntity)->m_scanCode != World_GetCurrentScanCode() && ENT(pEntity)->bUsesCollision) {
			ENT(pEntity)->m_scanCode = World_GetCurrentScanCode();
			PedPath_AddBlockade(pEntity, pathNodes, pPosition);
		}
		listNode = listNode->next;
	}
}

void
PedPath_AddBlockade(CEntity *pEntity, CPedPathNode(*pathNodes)[40], CVector *pPosition)
{
	const CBox *boundingBox = &EntityColModel(pEntity)->boundingBox;
	const float fBoundMaxY = boundingBox->max.y + 0.3f;
	const float fBoundMinY = boundingBox->min.y - 0.3f;
	const float fBoundMaxX = boundingBox->max.x + 0.3f;
	const CMatrix *mat = MAT(pEntity);
	const float fDistanceX = pPosition->x - mat->px;
	const float fDistanceY = pPosition->y - mat->py;
	const float fBoundRadius = Entity_GetBoundRadius(ENT(pEntity));
	float vecBoundCentre[3];
	Entity_GetBoundCentre(Entity_GetPlaceable(pEntity), ENT(pEntity), vecBoundCentre);
	if (vecBoundCentre[0] + fBoundRadius >= pPosition->x &&
		vecBoundCentre[1] + fBoundRadius >= pPosition->y &&
		vecBoundCentre[0] - fBoundRadius <= pPosition->x + 28.0f &&
		vecBoundCentre[1] - fBoundRadius <= pPosition->y + 28.0f) {
		for (int16 x = 0; x < 40; x++) {
			const float pointX = x * 0.7f + fDistanceX;
			for (int16 y = 0; y < 40; y++) {
				if (!pathNodes[x][y].bBlockade) {
					const float pointY = y * 0.7f + fDistanceY;
					if (fBoundMaxX > Abs(pointX*mat->rx + pointY*mat->ry)) {
						float fDotProduct = pointX*mat->fx + pointY*mat->fy;
						if (fBoundMaxY > fDotProduct && fBoundMinY < fDotProduct)
							pathNodes[x][y].bBlockade = true;
					}
				}
			}
		}
	}
}

// Make sure all externals link TO an internal
static void
SwapConnectionsToBeRightWayRound(CPathInfoForObject *tile)
{
	int e, i;

	for(e = 0; e < 12; e++)
	if(tile[e].type == NodeTypeExtern && tile[e].next < 0)
		for(i = 0; i < 12; i++)
		if(tile[i].type == NodeTypeIntern && tile[i].next == e){
			tile[e].next = i;
			tile[i].next = -1;
			bool tmp = !!tile[e].crossing;
			tile[e].crossing = tile[i].crossing;
			tile[i].crossing = tmp;
		}
}

void
PathFind_Init(void)
{
	int i;

	ThePaths.m_numPathNodes = 0;
	ThePaths.m_numMapObjects = 0;
	ThePaths.m_numConnections = 0;
	ThePaths.m_numCarPathLinks = 0;
	ThePaths.unk = 0;
	NumTempExternalNodes = 0;

	for(i = 0; i < NUM_PATHNODES; i++)
		ThePaths.m_pathNodes[i].distance = MAX_DIST;
}

void
PathFind_AllocatePathFindInfoMem(int16 numPathGroups)
{
	free(InfoForTileCars);
	InfoForTileCars = nil;
	free(InfoForTilePeds);
	InfoForTilePeds = nil;

	// NB: MIAMI doesn't use numPathGroups here but hardcodes PATHNODESIZE
	InfoForTileCars = (CPathInfoForObject*)calloc(12*PATHNODESIZE, sizeof(CPathInfoForObject));
	InfoForTilePeds = (CPathInfoForObject*)calloc(12*PATHNODESIZE, sizeof(CPathInfoForObject));

	free(DetachedInfoForTileCars);
	DetachedInfoForTileCars = nil;
	free(DetachedInfoForTilePeds);
	DetachedInfoForTilePeds = nil;
	DetachedInfoForTileCars = (CPathInfoForObject*)calloc(12*NUMDETACHED_CARS, sizeof(CPathInfoForObject));
	DetachedInfoForTilePeds = (CPathInfoForObject*)calloc(12*NUMDETACHED_PEDS, sizeof(CPathInfoForObject));

	free(TempExternalNodes);
	TempExternalNodes = nil;
	TempExternalNodes = (CTempNodeExternal*)calloc(NUMTEMPEXTERNALNODES, sizeof(CTempNodeExternal));
	NumTempExternalNodes = 0;
	NumDetachedPedNodeGroups = 0;
	NumDetachedCarNodeGroups = 0;
}

void
PathFind_RegisterMapObject(CEntity *mapObject)
{
	ThePaths.m_mapObjects[ThePaths.m_numMapObjects++] = (CTreadable*)mapObject;
}

bool
PathFind_IsPathObject(int id)
{
	return id < PATHNODESIZE && (InfoForTileCars[id*12].type != 0 || InfoForTilePeds[id*12].type != 0);
}

void
PathFind_StoreNodeInfoPed(int16 id, int16 node, int8 type, int8 next, int16 x, int16 y, int16 z, float width, bool crossing, uint8 spawnRate)
{
	int i;

	i = id*12 + node;
	InfoForTilePeds[i].type = type;
	InfoForTilePeds[i].next = next;
	InfoForTilePeds[i].x = x/16.0f;
	InfoForTilePeds[i].y = y/16.0f;
	InfoForTilePeds[i].z = z/16.0f;
	InfoForTilePeds[i].width = PathLogic_TileWidth(width, 15.0f);
	InfoForTilePeds[i].numLeftLanes = 0;
	InfoForTilePeds[i].numRightLanes = 0;
	InfoForTilePeds[i].crossing = crossing;
	InfoForTilePeds[i].speedLimit = 0;
	InfoForTilePeds[i].roadBlock = false;
	InfoForTilePeds[i].disabled = false;
	InfoForTilePeds[i].waterPath = false;
	InfoForTilePeds[i].onlySmallBoats = false;
	InfoForTilePeds[i].betweenLevels = false;
	InfoForTilePeds[i].spawnRate = General_MinInt(spawnRate, 15);

	if(node == 11)
		SwapConnectionsToBeRightWayRound(&InfoForTilePeds[id*12]);
}

void
PathFind_StoreNodeInfoCar(int16 id, int16 node, int8 type, int8 next, int16 x, int16 y, int16 z, float width, int8 numLeft, int8 numRight,
	bool disabled, bool betweenLevels, uint8 speedLimit, bool roadBlock, bool waterPath, uint8 spawnRate)
{
	int i;

	i = id*12 + node;
	InfoForTileCars[i].type = type;
	InfoForTileCars[i].next = next;
	InfoForTileCars[i].x = x/16.0f;
	InfoForTileCars[i].y = y/16.0f;
	InfoForTileCars[i].z = z/16.0f;
	InfoForTileCars[i].width = PathLogic_TileWidth(width, 15.0f);
	InfoForTileCars[i].numLeftLanes = numLeft;
	InfoForTileCars[i].numRightLanes = numRight;
	InfoForTileCars[i].crossing = false;
	InfoForTileCars[i].speedLimit = 0;
	InfoForTileCars[i].roadBlock = false;
	InfoForTileCars[i].disabled = false;
	InfoForTileCars[i].waterPath = false;
	InfoForTileCars[i].onlySmallBoats = false;
	InfoForTileCars[i].betweenLevels = false;
	InfoForTileCars[i].spawnRate = General_MinInt(spawnRate, 15);

	if(node == 11)
		SwapConnectionsToBeRightWayRound(&InfoForTileCars[id*12]);
}

void
PathFind_StoreDetachedNodeInfoPed(int32 node, int8 type, int32 next, float x, float y, float z, float width, bool crossing,
	bool disabled, bool betweenLevels, uint8 spawnRate)
{
	int i;

	if(NumDetachedPedNodeGroups >= NUMDETACHED_PEDS)
		return;

	i = NumDetachedPedNodeGroups*12 + node;
	DetachedInfoForTilePeds[i].type = type;
	DetachedInfoForTilePeds[i].next = next;
	DetachedInfoForTilePeds[i].x = x/16.0f;
	DetachedInfoForTilePeds[i].y = y/16.0f;
	DetachedInfoForTilePeds[i].z = z/16.0f;
	DetachedInfoForTilePeds[i].width = PathLogic_TileWidth(width, 31.0f);
	DetachedInfoForTilePeds[i].numLeftLanes = 0;
	DetachedInfoForTilePeds[i].numRightLanes = 0;
	DetachedInfoForTilePeds[i].crossing = crossing;
	DetachedInfoForTilePeds[i].speedLimit = 0;
	DetachedInfoForTilePeds[i].roadBlock = false;
	DetachedInfoForTilePeds[i].disabled = disabled;
	DetachedInfoForTilePeds[i].waterPath = false;
	DetachedInfoForTilePeds[i].onlySmallBoats = false;
	DetachedInfoForTilePeds[i].betweenLevels = betweenLevels;
	DetachedInfoForTilePeds[i].spawnRate = General_MinInt(spawnRate, 15);

	if(node == 11){
		SwapConnectionsToBeRightWayRound(&DetachedInfoForTilePeds[NumDetachedPedNodeGroups*12]);
		NumDetachedPedNodeGroups++;
	}
}

void
PathFind_StoreDetachedNodeInfoCar(int32 node, int8 type, int32 next, float x, float y, float z, float width, int8 numLeft, int8 numRight,
	bool disabled, bool betweenLevels, uint8 speedLimit, bool roadBlock, bool waterPath, uint8 spawnRate, bool onlySmallBoats)
{
	int i;

	if(NumDetachedCarNodeGroups >= NUMDETACHED_CARS)
		return;

	i = NumDetachedCarNodeGroups*12 + node;
	DetachedInfoForTileCars[i].type = type;
	DetachedInfoForTileCars[i].next = next;
	DetachedInfoForTileCars[i].x = x/16.0f;
	DetachedInfoForTileCars[i].y = y/16.0f;
	DetachedInfoForTileCars[i].z = z/16.0f;
	DetachedInfoForTileCars[i].width = PathLogic_TileWidth(width, 15.0f);
	DetachedInfoForTileCars[i].numLeftLanes = numLeft;
	DetachedInfoForTileCars[i].numRightLanes = numRight;
	DetachedInfoForTileCars[i].crossing = false;
	DetachedInfoForTileCars[i].speedLimit = speedLimit;
	DetachedInfoForTileCars[i].roadBlock = roadBlock;
	DetachedInfoForTileCars[i].disabled = disabled;
	DetachedInfoForTileCars[i].waterPath = waterPath;
	DetachedInfoForTileCars[i].onlySmallBoats = onlySmallBoats;
	DetachedInfoForTileCars[i].betweenLevels = betweenLevels;
	DetachedInfoForTileCars[i].spawnRate = General_MinInt(spawnRate, 15);

	if(node == 11){
		SwapConnectionsToBeRightWayRound(&DetachedInfoForTileCars[NumDetachedCarNodeGroups*12]);
		NumDetachedCarNodeGroups++;
	}
}

void
PathFind_CalcNodeCoors(float x, float y, float z, int32 id, CVector *out)
{
	CVector pos;
	pos.x = x;
	pos.y = y;
	pos.z = z;
	*out = VectorMath_MatrixTimesVector((const float (*)[4])MAT(ThePaths.m_mapObjects[id])->f, pos);
}

bool
PathFind_LoadPathFindData(void)
{
	FileMgr_SetDir("");
	return false;
}

void
PathFind_PreparePathData(void)
{
	int i, j;
	int numExtern, numIntern;
	CTempNode *tempNodes;

	printf("PreparePathData\n");
	if(!PathFind_LoadPathFindData() &&	// empty
	   InfoForTileCars && InfoForTilePeds &&
	   DetachedInfoForTileCars && DetachedInfoForTilePeds && TempExternalNodes){
		tempNodes = (CTempNode*)malloc(sizeof(CTempNode)*NUMTEMPNODES);

		ThePaths.m_numConnections = 0;

		for(i = 0; i < PATHNODESIZE; i++){
			numExtern = 0;
			numIntern = 0;
			for(j = 0; j < 12; j++){
				if(InfoForTileCars[i*12 + j].type == NodeTypeExtern)
					numExtern++;
				if(InfoForTileCars[i*12 + j].type == NodeTypeIntern)
					numIntern++;
			}
			if(numIntern > 1 && numExtern != 2)
				printf("ILLEGAL BLOCK. MORE THAN 1 INTERNALS AND NOT 2 EXTERNALS (Modelindex:%d)\n", i);
		}

		int numExternDetached, numInternDetached;
		for(i = 0; i < NUMDETACHED_CARS; i++){
			numExternDetached = 0;
			numInternDetached = 0;
			for(j = 0; j < 12; j++){
				if(DetachedInfoForTileCars[i*12 + j].type == NodeTypeExtern)
					numExternDetached++;
				if(DetachedInfoForTilePeds[i*12 + j].type == NodeTypeIntern)
					numInternDetached++;
			}
			// no diagnostic here
		}
		(void)numExternDetached; (void)numInternDetached;

		for(i = 0; i < PATHNODESIZE; i++)
			for(j = 0; j < 12; j++)
				if(InfoForTileCars[i*12 + j].type == NodeTypeExtern){
					// MIAMI has MI:%d here but no argument for it
					if(InfoForTileCars[i*12 + j].numLeftLanes < 0)
						printf("ILLEGAL BLOCK. NEGATIVE NUMBER OF LANES (Obj:%d)\n", i);
					if(InfoForTileCars[i*12 + j].numRightLanes < 0)
						printf("ILLEGAL BLOCK. NEGATIVE NUMBER OF LANES (Obj:%d)\n", i);
					if(InfoForTileCars[i*12 + j].numLeftLanes + InfoForTileCars[i*12 + j].numRightLanes <= 0)
						printf("ILLEGAL BLOCK. NO LANES IN NODE (Obj:%d)\n", i);
				}
		for(i = 0; i < NUMDETACHED_CARS; i++)
			for(j = 0; j < 12; j++)
				if(DetachedInfoForTileCars[i*12 + j].type == NodeTypeExtern){
					// MI:%d here but no argument for it
					if(DetachedInfoForTileCars[i*12 + j].numLeftLanes < 0)
						printf("ILLEGAL BLOCK. NEGATIVE NUMBER OF LANES (Obj:%d)\n", i);
					if(DetachedInfoForTileCars[i*12 + j].numRightLanes < 0)
						printf("ILLEGAL BLOCK. NEGATIVE NUMBER OF LANES (Obj:%d)\n", i);
					if(DetachedInfoForTileCars[i*12 + j].numLeftLanes + DetachedInfoForTileCars[i*12 + j].numRightLanes <= 0)
						printf("ILLEGAL BLOCK. NO LANES IN NODE (Obj:%d)\n", i);
				}

		ThePaths.m_numPathNodes = 0;
		PathFind_PreparePathDataForType(PATH_CAR, tempNodes, InfoForTileCars, 1.0f, DetachedInfoForTileCars, NumDetachedCarNodeGroups);
		ThePaths.m_numCarPathNodes = ThePaths.m_numPathNodes;
		PathFind_PreparePathDataForType(PATH_PED, tempNodes, InfoForTilePeds, 1.0f, DetachedInfoForTilePeds, NumDetachedPedNodeGroups);
		ThePaths.m_numPedPathNodes = ThePaths.m_numPathNodes - ThePaths.m_numCarPathNodes;

		free(tempNodes);

		PathFind_CountFloodFillGroups(PATH_CAR);
		PathFind_CountFloodFillGroups(PATH_PED);

		free(InfoForTileCars);
		InfoForTileCars = nil;
		free(InfoForTilePeds);
		InfoForTilePeds = nil;

		free(DetachedInfoForTileCars);
		DetachedInfoForTileCars = nil;
		free(DetachedInfoForTilePeds);
		DetachedInfoForTilePeds = nil;
		free(TempExternalNodes);
		TempExternalNodes = nil;
	}
	printf("Done with PreparePathData\n");
}

/* String together connected nodes in a list by a flood fill algorithm */
void
PathFind_CountFloodFillGroups(uint8 type)
{
	int start, end;
	int i, l;
	uint16 n;
	CPathNodeData *node, *prev;
	CPathNodeData *nodes = ThePaths.m_pathNodes;

	switch(type){
	case PATH_CAR:
		start = 0;
		end = ThePaths.m_numCarPathNodes;
		break;
	case PATH_PED:
		start = ThePaths.m_numCarPathNodes;
		end = start + ThePaths.m_numPedPathNodes;
		break;
	}

	for(i = start; i < end; i++)
		nodes[i].group = 0;

	n = 0;
	for(;;){
		n++;
		if(n > 1500){
			for(i = start; nodes[i].group && i < end; i++);
			printf("NumNodes:%d Accounted for:%d\n", end - start, i - start);
		}

		// Look for unvisited node
		for(i = start; nodes[i].group && i < end; i++);
		if(i == end)
			break;

		node = &nodes[i];
		NodeSetNext(node, nil);
		node->group = n;

		if(node->numLinks == 0){
			if(type == PATH_CAR)
				printf("Single car node: %f %f %f\n",
					NodeX(node), NodeY(node), NodeZ(node));
			else
				printf("Single ped node: %f %f %f\n",
					NodeX(node), NodeY(node), NodeZ(node));
		}

		while(node){
			prev = node;
			node = NodeNext(node);
			for(i = 0; i < prev->numLinks; i++){
				l = ConnectedNode(prev->firstLink + i);
				if(nodes[l].group == 0){
					nodes[l].group = n;
					if(nodes[l].group == 0)
						nodes[l].group = INT8_MIN;
					NodeSetNext(&nodes[l], node);
					node = &nodes[l];
				}
			}
		}
	}

	ThePaths.m_numGroups[type] = n-1;
	printf("GraphType:%d. FloodFill groups:%d\n", type, n);
}

int32 TempListLength;

void
PathFind_PreparePathDataForType(uint8 type, CTempNode *tempnodes, CPathInfoForObject *objectpathinfo,
	float maxdist, CPathInfoForObject *detachednodes, int32 numDetached)
{
	static CVector CoorsXFormed;
	int i, j, k;
	int l1, l2;
	int start;
	float posx, posy;
	float dx, dy;
	float nearestDist;
	int nearestId;
	int oldNumPathNodes, oldNumLinks;
	float dist;
	int iseg, jseg;
	int done, cont;
	int tileStart;
	CPathNodeData *nodes = ThePaths.m_pathNodes;
	CCarPathLinkData *links = ThePaths.m_carPathLinks;

	oldNumPathNodes = ThePaths.m_numPathNodes;
	oldNumLinks = ThePaths.m_numConnections;

#define OBJECTINDEX(n) (mapObjIndices[(n)])
	int16 *mapObjIndices = (int16*)malloc(sizeof(int16)*NUM_PATHNODES);
	NumTempExternalNodes = 0;

	// Calculate internal nodes, store them and connect them to defining object
	for(i = 0; i < ThePaths.m_numMapObjects; i++){
		tileStart = ThePaths.m_numPathNodes;
		start = 12 * ENT(ThePaths.m_mapObjects[i])->m_modelIndex;
		for(j = 0; j < 12; j++){
			if(objectpathinfo[start + j].type == NodeTypeIntern){
				PathFind_CalcNodeCoors(
					objectpathinfo[start + j].x,
					objectpathinfo[start + j].y,
					objectpathinfo[start + j].z,
					i,
					&CoorsXFormed);
				NodeSetPos(&nodes[ThePaths.m_numPathNodes], CoorsXFormed);
				OBJECTINDEX(ThePaths.m_numPathNodes) = i;
				nodes[ThePaths.m_numPathNodes].width = objectpathinfo[start + j].width;
				nodes[ThePaths.m_numPathNodes].speedLimit = objectpathinfo[start + j].speedLimit;
				nodes[ThePaths.m_numPathNodes].spawnRate = objectpathinfo[start + j].spawnRate;
				nodes[ThePaths.m_numPathNodes].bUseInRoadBlock = objectpathinfo[start + j].roadBlock;
				nodes[ThePaths.m_numPathNodes].bDisabled = objectpathinfo[start + j].disabled;
				nodes[ThePaths.m_numPathNodes].bWaterPath = objectpathinfo[start + j].waterPath;
				nodes[ThePaths.m_numPathNodes].bOnlySmallBoats = objectpathinfo[start + j].onlySmallBoats;
				nodes[ThePaths.m_numPathNodes].bBetweenLevels = objectpathinfo[start + j].betweenLevels;
				ThePaths.m_numPathNodes++;
			}
			else if(objectpathinfo[start + j].type == NodeTypeExtern){
				PathFind_CalcNodeCoors(
					objectpathinfo[start + j].x,
					objectpathinfo[start + j].y,
					objectpathinfo[start + j].z,
					i,
					&CoorsXFormed);
				TempExternalNodes[NumTempExternalNodes].pos = CoorsXFormed;
				assert(objectpathinfo[start + j].next >= 0);
				TempExternalNodes[NumTempExternalNodes].next = tileStart + objectpathinfo[start + j].next;
				TempExternalNodes[NumTempExternalNodes].numLeftLanes = objectpathinfo[start + j].numLeftLanes;
				TempExternalNodes[NumTempExternalNodes].numRightLanes = objectpathinfo[start + j].numRightLanes;
				TempExternalNodes[NumTempExternalNodes].width = objectpathinfo[start + j].width;
				TempExternalNodes[NumTempExternalNodes].isCross = !!objectpathinfo[start + j].crossing;
				NumTempExternalNodes++;
			}
		}
	}

	// Same thing for detached nodes
	for(i = 0; i < numDetached; i++){
		tileStart = ThePaths.m_numPathNodes;
		start = 12*i;
		for(j = 0; j < 12; j++){
			if(detachednodes[start + j].type == NodeTypeIntern){
				CVector pos;
				pos.x = detachednodes[start + j].x;
				pos.y = detachednodes[start + j].y;
				pos.z = detachednodes[start + j].z;
				NodeSetPos(&nodes[ThePaths.m_numPathNodes], pos);
				mapObjIndices[ThePaths.m_numPathNodes] = -(i+1);
				nodes[ThePaths.m_numPathNodes].width = detachednodes[start + j].width;
				nodes[ThePaths.m_numPathNodes].speedLimit = detachednodes[start + j].speedLimit;
				nodes[ThePaths.m_numPathNodes].spawnRate = detachednodes[start + j].spawnRate;
				nodes[ThePaths.m_numPathNodes].bUseInRoadBlock = detachednodes[start + j].roadBlock;
				nodes[ThePaths.m_numPathNodes].bDisabled = detachednodes[start + j].disabled;
				nodes[ThePaths.m_numPathNodes].bWaterPath = detachednodes[start + j].waterPath;
				nodes[ThePaths.m_numPathNodes].bOnlySmallBoats = detachednodes[start + j].onlySmallBoats;
				nodes[ThePaths.m_numPathNodes].bBetweenLevels = detachednodes[start + j].betweenLevels;
				ThePaths.m_numPathNodes++;
			}else if(detachednodes[start + j].type == NodeTypeExtern){
				TempExternalNodes[NumTempExternalNodes].pos.x = detachednodes[start + j].x;
				TempExternalNodes[NumTempExternalNodes].pos.y = detachednodes[start + j].y;
				TempExternalNodes[NumTempExternalNodes].pos.z = detachednodes[start + j].z;
				assert(detachednodes[start + j].next >= 0);
				TempExternalNodes[NumTempExternalNodes].next = tileStart + detachednodes[start + j].next;
				TempExternalNodes[NumTempExternalNodes].numLeftLanes = detachednodes[start + j].numLeftLanes;
				TempExternalNodes[NumTempExternalNodes].numRightLanes = detachednodes[start + j].numRightLanes;
				TempExternalNodes[NumTempExternalNodes].width = detachednodes[start + j].width;
				TempExternalNodes[NumTempExternalNodes].isCross = !!detachednodes[start + j].crossing;
				NumTempExternalNodes++;
			}
		}
	}

	// Insert external nodes into TempList
	TempListLength = 0;
	for(i = 0; i < NumTempExternalNodes; i++){
		// find closest unconnected node
		nearestId = -1;
		nearestDist = maxdist;
		for(k = 0; k < TempListLength; k++){
			if(tempnodes[k].linkState != 1)
				continue;
			dx = tempnodes[k].pos.x - TempExternalNodes[i].pos.x;
			if(Abs(dx) < nearestDist){
				dy = tempnodes[k].pos.y - TempExternalNodes[i].pos.y;
				if(Abs(dy) < nearestDist){
					// Delegate the distance to the node to the C implementation
					nearestDist = PathLogic_LargestAxisDistance(dx, dy);
					nearestId = k;
				}
			}
		}

		if(nearestId < 0){
			// None found, add this one to temp list
			tempnodes[TempListLength].pos = TempExternalNodes[i].pos;
			// link to connecting internal node
			tempnodes[TempListLength].link1 = TempExternalNodes[i].next;
			if(type == PATH_CAR){
				tempnodes[TempListLength].numLeftLanes = TempExternalNodes[i].numLeftLanes;
				tempnodes[TempListLength].numRightLanes = TempExternalNodes[i].numRightLanes;
			}
			tempnodes[TempListLength].width = TempExternalNodes[i].width;
			tempnodes[TempListLength].isCross = TempExternalNodes[i].isCross;
			tempnodes[TempListLength++].linkState = 1;
		}else{
			// Found nearest, connect it to our neighbour
			tempnodes[nearestId].link2 = TempExternalNodes[i].next;
			tempnodes[nearestId].linkState = 2;

			// collapse this node with nearest we found
			dx = NodeX(&nodes[tempnodes[nearestId].link1]) - NodeX(&nodes[tempnodes[nearestId].link2]);
			dy = NodeY(&nodes[tempnodes[nearestId].link1]) - NodeY(&nodes[tempnodes[nearestId].link2]);
			tempnodes[nearestId].pos = VScale(VAdd(tempnodes[nearestId].pos, TempExternalNodes[i].pos), 0.5f);
			// Delegate the direction of the collapsed link to the C implementation
			{
				float collapsedDirX, collapsedDirY;
				PathLogic_CollapsedDirection(dx, dy, &collapsedDirX, &collapsedDirY);
				tempnodes[nearestId].dirX = collapsedDirX;
				tempnodes[nearestId].dirY = collapsedDirY;
			}
			tempnodes[nearestId].width = Max(tempnodes[nearestId].width, TempExternalNodes[i].width);
			if(TempExternalNodes[i].isCross)
				tempnodes[nearestId].isCross = true;	// TODO: is this guaranteed to be false otherwise?
			// do something when number of lanes doesn't agree
			if(type == PATH_CAR)
				if(tempnodes[nearestId].numLeftLanes != 0 && tempnodes[nearestId].numRightLanes != 0 &&
				   (TempExternalNodes[i].numLeftLanes == 0 || TempExternalNodes[i].numRightLanes == 0)){
					// why switch left and right here?
					tempnodes[nearestId].numLeftLanes = TempExternalNodes[i].numRightLanes;
					tempnodes[nearestId].numRightLanes = TempExternalNodes[i].numLeftLanes;
				}
		}
	}

	// Loop through previously added internal nodes and link them
	for(i = oldNumPathNodes; i < ThePaths.m_numPathNodes; i++){
		// Init link
		nodes[i].numLinks = 0;
		nodes[i].firstLink = ThePaths.m_numConnections;

		// See if node connects to external nodes
		for(j = 0; j < TempListLength; j++){
			if(tempnodes[j].linkState != 2)
				continue;

			// Add link to other side of the external
			// NB this clears the flags in MIAMI
			if(tempnodes[j].link1 == i)
				ThePaths.m_connections[ThePaths.m_numConnections] = tempnodes[j].link2;
			else if(tempnodes[j].link2 == i)
				ThePaths.m_connections[ThePaths.m_numConnections] = tempnodes[j].link1;
			else
				continue;

			dist = VMag(VSub(NodePos(&nodes[i]), NodePos(&nodes[ConnectedNode(ThePaths.m_numConnections)])));
			// Delegate the distance of the link to the C implementation
			ThePaths.m_distances[ThePaths.m_numConnections] = PathLogic_LinkDistance(dist);
			if(tempnodes[j].isCross)
				ThePaths.m_connections[j] |= 0x8000;	// crosses road flag

			if(type == PATH_CAR){
				// IMPROVE: use a goto here
				// Find existing car path link
				for(k = 0; k < ThePaths.m_numCarPathLinks; k++){
					if(links[k].dirX == tempnodes[j].dirX &&
					   links[k].dirY == tempnodes[j].dirY &&
					   links[k].x == (int)(tempnodes[j].pos.x*8.0f) &&
					   links[k].y == (int)(tempnodes[j].pos.y*8.0f)){
						ThePaths.m_carPathConnections[ThePaths.m_numConnections] = k;
						k = ThePaths.m_numCarPathLinks;
					}
				}
				// k is m_numCarPathLinks+1 if we found one
				if(k == ThePaths.m_numCarPathLinks){
					links[ThePaths.m_numCarPathLinks].dirX = tempnodes[j].dirX;
					links[ThePaths.m_numCarPathLinks].dirY = tempnodes[j].dirY;
					links[ThePaths.m_numCarPathLinks].x = tempnodes[j].pos.x*8.0f;
					links[ThePaths.m_numCarPathLinks].y = tempnodes[j].pos.y*8.0f;
					links[ThePaths.m_numCarPathLinks].trafficLightDirection = false;
					links[ThePaths.m_numCarPathLinks].width = tempnodes[j].width;
					links[ThePaths.m_numCarPathLinks].pathNodeIndex = i;
					links[ThePaths.m_numCarPathLinks].numLeftLanes = tempnodes[j].numLeftLanes;
					links[ThePaths.m_numCarPathLinks].numRightLanes = tempnodes[j].numRightLanes;
					links[ThePaths.m_numCarPathLinks].trafficLightType = 0;
					assert(ThePaths.m_numCarPathLinks <= NUM_CARPATHLINKS);
					ThePaths.m_carPathConnections[ThePaths.m_numConnections] = ThePaths.m_numCarPathLinks++;
				}
			}

			nodes[i].numLinks++;
			ThePaths.m_numConnections++;
		}

		CPathInfoForObject *tile;
		if(mapObjIndices[i] < 0){
			if(type == PATH_CAR)
				tile = &DetachedInfoForTileCars[12 * (-1 - mapObjIndices[i])];
			else
				tile = &DetachedInfoForTilePeds[12 * (-1 - mapObjIndices[i])];
		}else{
			if(type == PATH_CAR)
				tile = &InfoForTileCars[12 * ENT(ThePaths.m_mapObjects[mapObjIndices[i]])->m_modelIndex];
			else
				tile = &InfoForTilePeds[12 * ENT(ThePaths.m_mapObjects[mapObjIndices[i]])->m_modelIndex];
		}

		// Find i inside path segment
		iseg = 0;
		for(j = Max(oldNumPathNodes, i-12); j < i; j++)
			if(OBJECTINDEX(j) == OBJECTINDEX(i))
				iseg++;

		// Add links to other internal nodes
		for(j = Max(oldNumPathNodes, i-12); j < Min(ThePaths.m_numPathNodes, i+12); j++){
			if(OBJECTINDEX(i) != OBJECTINDEX(j) || i == j)
				continue;
			// N.B.: in every path segment, the externals have to be at the end
			jseg = j-i + iseg;

			if(tile[iseg].next == jseg ||
			   tile[jseg].next == iseg){
				// Found a link between i and jConnectionSetCrossesRoad
				// NB this clears the flags in MIAMI
				ThePaths.m_connections[ThePaths.m_numConnections] = j;
				dist = VMag(VSub(NodePos(&nodes[i]), NodePos(&nodes[j])));
				// Delegate the distance of the link to the C implementation
				ThePaths.m_distances[ThePaths.m_numConnections] = PathLogic_LinkDistance(dist);

				if(type == PATH_CAR){
					// Delegate the middle and the direction of the link to the C implementation
					float linkGeometry[4];
					PathLogic_InternalLinkGeometry(NodeX(&nodes[i]), NodeY(&nodes[i]), NodeX(&nodes[j]), NodeY(&nodes[j]), i < j, linkGeometry);
					posx = linkGeometry[0];
					posy = linkGeometry[1];
					dx = linkGeometry[2];
					dy = linkGeometry[3];
					uint8 width = Max(nodes[i].width, nodes[j].width);
					// IMPROVE: use a goto here
					// Find existing car path link
					for(k = 0; k < ThePaths.m_numCarPathLinks; k++){
						if(links[k].dirX == (int)(dx*100.0f) &&
						   links[k].dirY == (int)(dy*100.0f) &&
						   links[k].x == (int)(posx*8.0f) &&
						   links[k].y == (int)(posy*8.0f)){
							ThePaths.m_carPathConnections[ThePaths.m_numConnections] = k;
							k = ThePaths.m_numCarPathLinks;
						}
					}
					// k is m_numCarPathLinks+1 if we found one
					if(k == ThePaths.m_numCarPathLinks){
						links[ThePaths.m_numCarPathLinks].dirX = dx*100.0f;
						links[ThePaths.m_numCarPathLinks].dirY = dy*100.0f;
						links[ThePaths.m_numCarPathLinks].x = posx*8.0f;
						links[ThePaths.m_numCarPathLinks].y = posy*8.0f;
						links[ThePaths.m_numCarPathLinks].trafficLightDirection = false;
						links[ThePaths.m_numCarPathLinks].width = width;
						links[ThePaths.m_numCarPathLinks].pathNodeIndex = i;
						links[ThePaths.m_numCarPathLinks].numLeftLanes = -1;
						links[ThePaths.m_numCarPathLinks].numRightLanes = -1;
						links[ThePaths.m_numCarPathLinks].trafficLightType = 0;
						assert(ThePaths.m_numCarPathLinks <= NUM_CARPATHLINKS);
						ThePaths.m_carPathConnections[ThePaths.m_numConnections] = ThePaths.m_numCarPathLinks++;
					}
				}else{
					// Crosses road
					if((tile[iseg].next == jseg && tile[iseg].crossing) ||
					   (tile[jseg].next == iseg && tile[jseg].crossing))
						ThePaths.m_connections[ThePaths.m_numConnections] |= 0x8000;	// crosses road flag
				}

				nodes[i].numLinks++;
				ThePaths.m_numConnections++;
			}
		}
	}

	if(type == PATH_CAR){
		done = 0;
		// Set number of lanes for all nodes somehow
		// very strange code
		for(k = 0; !done && k < 12; k++){
			done = 1;
			for(i = 0; i < ThePaths.m_numPathNodes; i++){
				if(nodes[i].numLinks != 2)
					continue;
				l1 = ThePaths.m_carPathConnections[nodes[i].firstLink];
				l2 = ThePaths.m_carPathConnections[nodes[i].firstLink+1];

				int8 l1Left = links[l1].numLeftLanes;
				int8 l1Right = links[l1].numRightLanes;
				int8 l2Left = links[l2].numLeftLanes;
				int8 l2Right = links[l2].numRightLanes;
				int8 *l1Leftp, *l1Rightp;
				int8 *l2Leftp, *l2Rightp;
				if(links[l1].pathNodeIndex == i){
					l1Leftp = &l1Left;
					l1Rightp = &l1Right;
				}else{
					l1Leftp = &l1Right;
					l1Rightp = &l1Left;
				}
				if(links[l2].pathNodeIndex == i){
					l2Leftp = &l2Left;
					l2Rightp = &l2Right;
				}else{
					l2Leftp = &l2Right;
					l2Rightp = &l2Left;
				}
				if(*l1Leftp == -1 && *l2Rightp != -1){
					*l1Leftp = *l2Rightp;
					done = 0;
				}
				if(*l1Rightp == -1 && *l2Leftp != -1){
					*l1Rightp = *l2Leftp;
					done = 0;
				}
				if(*l2Leftp == -1 && *l1Rightp != -1){
					*l2Leftp = *l1Rightp;
					done = 0;
				}
				if(*l2Rightp == -1 && *l1Leftp != -1){
					*l2Rightp = *l1Leftp;
					done = 0;
				}
				if(*l1Leftp == -1 && *l2Rightp == -1)
					done = 0;
				if(*l2Leftp == -1 && *l1Rightp == -1)
					done = 0;
				links[l1].numLeftLanes = l1Left;
				links[l1].numRightLanes = l1Right;
				links[l2].numLeftLanes = l2Left;
				links[l2].numRightLanes = l2Right;
			}
		}

		// Fall back to default values for number of lanes
		for(i = 0; i < ThePaths.m_numPathNodes; i++)
			for(j = 0; j < nodes[i].numLinks; j++){
				k = ThePaths.m_carPathConnections[nodes[i].firstLink + j];
				if(links[k].numLeftLanes == -1)
					links[k].numLeftLanes = 0;
				if(links[k].numRightLanes == -1)
					links[k].numRightLanes = 0;
			}
	}

	// Set flags for car nodes
	if(type == PATH_CAR){
		do{
			cont = 0;
			for(i = 0; i < ThePaths.m_numPathNodes; i++){
				// See if node is a dead end, if so, we're not done yet
				if(!nodes[i].bDeadEnd){
					k = 0;
					for(j = 0; j < nodes[i].numLinks; j++)
						if(!nodes[ConnectedNode(nodes[i].firstLink + j)].bDeadEnd)
							k++;
					if(k < 2){
						nodes[i].bDeadEnd = true;
						cont = 1;
					}
				}
			}
		}while(cont);
	}

	// Remove isolated ped nodes
	if(type == PATH_PED)
		for(i = oldNumPathNodes; i < ThePaths.m_numPathNodes; i++){
			if(nodes[i].numLinks != 0)
				continue;

			// Remove node
			for(j = i; j < ThePaths.m_numPathNodes-1; j++)
				nodes[j] = nodes[j+1];

			// Fix links
			for(j = oldNumLinks; j < ThePaths.m_numConnections; j++){
				int node = ConnectedNode(j);
				if(node >= i)
					ThePaths.m_connections[j] = node-1;
			}

			i--;
			ThePaths.m_numPathNodes--;
		}

	free(mapObjIndices);
#undef OBJECTINDEX
}

float
PathFind_CalcRoadDensity(float x, float y)
{
	// Delegate to the C implementation
	return PathLogic_CalcRoadDensity(ThePaths.m_pathNodes, ThePaths.m_numCarPathNodes, ThePaths.m_connections, ThePaths.m_carPathConnections, ThePaths.m_carPathLinks, x, y);
}

bool
PathFind_TestForPedTrafficLight(CPathNodeData *n1, CPathNodeData *n2)
{
	int i;
	for(i = 0; i < n1->numLinks; i++)
		if(&ThePaths.m_pathNodes[ConnectedNode(n1->firstLink + i)] == n2)
			return ConnectionHasTrafficLight(n1->firstLink + i);
	return false;
}

bool
PathFind_TestCrossesRoad(CPathNodeData *n1, CPathNodeData *n2)
{
	int i;
	for(i = 0; i < n1->numLinks; i++)
		if(&ThePaths.m_pathNodes[ConnectedNode(n1->firstLink + i)] == n2)
			return ConnectionCrossesRoad(n1->firstLink + i);
	return false;
}

void
PathFind_AddNodeToList(CPathNodeData *node, int32 listId)
{
	int i = listId & 0x1FF;
	CPathNodeData *search = &ThePaths.m_searchNodes[i];
	NodeSetNext(node, NodeNext(search));
	NodeSetPrev(node, search);
	if(NodeNext(search))
		NodeSetPrev(NodeNext(search), node);
	NodeSetNext(search, node);
	node->distance = listId;
}

void
PathFind_RemoveNodeFromList(CPathNodeData *node)
{
	NodeSetNext(NodePrev(node), NodeNext(node));
	if(NodeNext(node))
		NodeSetPrev(NodeNext(node), NodePrev(node));
}

void
PathFind_RemoveBadStartNode(const CVector *pos, CPathNodeData **nodes, int16 *n)
{
	int i;
	if(*n < 2)
		return;
	CVector a = VSub(NodePos(nodes[1]), *pos);
	CVector b = VSub(NodePos(nodes[0]), *pos);
	if(a.x*b.x + a.y*b.y < 0.0f){
		(*n)--;
		for(i = 0; i < *n; i++)
			nodes[i] = nodes[i+1];
	}
}

#ifdef GTA_BRIDGE
void
PathFind_SetLinksBridgeLights(float x1, float x2, float y1, float y2, bool enable)
{
	int i;
	for(i = 0; i < ThePaths.m_numCarPathLinks; i++){
		float posx = ThePaths.m_carPathLinks[i].x/8.0f;
		float posy = ThePaths.m_carPathLinks[i].y/8.0f;
		if(x1 < posx && posx < x2 &&
		   y1 < posy && posy < y2)
			ThePaths.m_carPathLinks[i].bBridgeLights = enable;
	}
}
#endif

void
PathFind_SwitchOffNodeAndNeighbours(int32 nodeId, bool disable)
{
	int i, next;
	CPathNodeData *nodes = ThePaths.m_pathNodes;

	nodes[nodeId].bDisabled = disable;
	if(nodes[nodeId].numLinks < 3)
		for(i = 0; i < nodes[nodeId].numLinks; i++){
			next = ConnectedNode(nodes[nodeId].firstLink + i);
			if(nodes[next].bDisabled != disable &&
			   nodes[next].numLinks < 3)
				PathFind_SwitchOffNodeAndNeighbours(next, disable);
		}
}

void
PathFind_SwitchRoadsOffInArea(float x1, float x2, float y1, float y2, float z1, float z2, bool disable)
{
	int i;

	for(i = 0; i < ThePaths.m_numCarPathNodes; i++){
		CVector pos = NodePos(&ThePaths.m_pathNodes[i]);
		if(x1 <= pos.x && pos.x <= x2 &&
		   y1 <= pos.y && pos.y <= y2 &&
		   z1 <= pos.z && pos.z <= z2 &&
			disable != ThePaths.m_pathNodes[i].bDisabled)
			PathFind_SwitchOffNodeAndNeighbours(i, disable);
	}
}

void
PathFind_SwitchPedRoadsOffInArea(float x1, float x2, float y1, float y2, float z1, float z2, bool disable)
{
	int i;

	for(i = ThePaths.m_numCarPathNodes; i < ThePaths.m_numPathNodes; i++){
		CVector pos = NodePos(&ThePaths.m_pathNodes[i]);
		if(x1 <= pos.x && pos.x <= x2 &&
		   y1 <= pos.y && pos.y <= y2 &&
		   z1 <= pos.z && pos.z <= z2 &&
			disable != ThePaths.m_pathNodes[i].bDisabled)
			PathFind_SwitchOffNodeAndNeighbours(i, disable);
	}
}

void
PathFind_SwitchRoadsInAngledArea(float x1, float y1, float z1, float x2, float y2, float z2, float length, uint8 type, uint8 mode)
{
	int i;
	int firstNode, lastNode;

	// this is NOT PATH_CAR
	if(type != 0){
		firstNode = 0;
		lastNode = ThePaths.m_numCarPathNodes;
	}else{
		firstNode = ThePaths.m_numCarPathNodes;
		lastNode = ThePaths.m_numPathNodes;
	}

	if(z1 > z2){
		float tmp = z2;
		z2 = z1;
		z1 = tmp;
	}

	// angle of vector from p2 to p1
	float angle = General_GetRadianAngleBetweenPoints(x1, y1, x2, y2) + HALFPI;
	// Delegate the angle wrapping to the C implementation
	angle = General_RaiseBelow(angle, 0.0f, TWOPI);
	angle = General_ReduceAbove(angle, TWOPI, TWOPI);
	// Delegate the axes of the box to the C implementation
	float boxAxes[5];
	PathLogic_SwitchBoxAxes(x1, y1, x2, y2, angle, length, boxAxes);

	bool disable = mode == SWITCH_OFF;
	for(i = firstNode; i < lastNode; i++){
		CVector pos = NodePos(&ThePaths.m_pathNodes[i]);
		if(pos.z < z1 || pos.z > z2)
			continue;
		// Delegate the test of the box to the C implementation
		if(!PathLogic_NodeInSwitchBox(pos.x - x1, pos.y - y1, boxAxes, length))
			continue;
		if(ThePaths.m_pathNodes[i].bDisabled != disable)
			PathFind_SwitchOffNodeAndNeighbours(i, disable);
	}
}

void
PathFind_MarkRoadsBetweenLevelsNodeAndNeighbours(int32 nodeId)
{
	int i, next;
	CPathNodeData *nodes = ThePaths.m_pathNodes;

	nodes[nodeId].bBetweenLevels = true;
	if(nodes[nodeId].numLinks < 3)
		for(i = 0; i < nodes[nodeId].numLinks; i++){
			next = ConnectedNode(nodes[nodeId].firstLink + i);
			if(!nodes[next].bBetweenLevels &&
			   nodes[next].numLinks < 3)
				PathFind_MarkRoadsBetweenLevelsNodeAndNeighbours(next);
		}
}

void
PathFind_MarkRoadsBetweenLevelsInArea(float x1, float x2, float y1, float y2, float z1, float z2)
{
	int i;

	for(i = 0; i < ThePaths.m_numPathNodes; i++){
		CVector pos = NodePos(&ThePaths.m_pathNodes[i]);
		if(x1 < pos.x && pos.x < x2 &&
		   y1 < pos.y && pos.y < y2 &&
		   z1 < pos.z && pos.z < z2)
			PathFind_MarkRoadsBetweenLevelsNodeAndNeighbours(i);
	}
}

void
PathFind_PedMarkRoadsBetweenLevelsInArea(float x1, float x2, float y1, float y2, float z1, float z2)
{
	int i;

	for(i = ThePaths.m_numCarPathNodes; i < ThePaths.m_numPathNodes; i++){
		CVector pos = NodePos(&ThePaths.m_pathNodes[i]);
		if(x1 < pos.x && pos.x < x2 &&
		   y1 < pos.y && pos.y < y2 &&
		   z1 < pos.z && pos.z < z2)
			PathFind_MarkRoadsBetweenLevelsNodeAndNeighbours(i);
	}
}

// First and last node (exclusive) of the car or ped nodes
static void
NodeRange(uint8 type, int *firstNode, int *lastNode)
{
	switch(type){
	case PATH_CAR:
		*firstNode = 0;
		*lastNode = ThePaths.m_numCarPathNodes;
		break;
	case PATH_PED:
		*firstNode = ThePaths.m_numCarPathNodes;
		*lastNode = ThePaths.m_numPathNodes;
		break;
	}
}

int32
PathFind_FindNodeClosestToCoorsEx(const CVector *coors, uint8 type, float distLimit, bool ignoreDisabled, bool ignoreBetweenLevels, bool ignoreSelected, bool bWaterPath)
{
	int i;
	int firstNode, lastNode;
	float dist;
	float closestDist = 10000.0f;
	int closestNode = 0;
	CPathNodeData *nodes = ThePaths.m_pathNodes;

	NodeRange(type, &firstNode, &lastNode);

	for(i = firstNode; i < lastNode; i++){
		if(ignoreDisabled && nodes[i].bDisabled) continue;
		if(ignoreBetweenLevels && nodes[i].bBetweenLevels) continue;
		if(ignoreSelected && nodes[i].bSelected) continue;
		if(bWaterPath != nodes[i].bWaterPath) continue;
		// Delegate the distance to the node to the C implementation
		dist = PathLogic_NodeDistance(NodeX(&nodes[i]) - coors->x, NodeY(&nodes[i]) - coors->y, NodeZ(&nodes[i]) - coors->z);
		if(dist < closestDist){
			closestDist = dist;
			closestNode = i;
		}
	}
	return closestDist < distLimit ? closestNode : -1;
}

int32
PathFind_FindNodeClosestToCoors(const CVector *coors, uint8 type, float distLimit)
{
	return PathFind_FindNodeClosestToCoorsEx(coors, type, distLimit, false, false, false, false);
}

int32
PathFind_FindNodeClosestToCoorsFavourDirection(const CVector *coors, uint8 type, float dirX, float dirY)
{
	int i;
	int firstNode, lastNode;
	float dist, dX, dY;
	NormalizeXY2(&dirX, &dirY);
	float closestDist = 10000.0f;
	int closestNode = 0;
	CPathNodeData *nodes = ThePaths.m_pathNodes;

	NodeRange(type, &firstNode, &lastNode);

	for(i = firstNode; i < lastNode; i++){
		dX = NodeX(&nodes[i]) - coors->x;
		dY = NodeY(&nodes[i]) - coors->y;
		// Delegate the distance to the node to the C implementation
		dist = PathLogic_NodeDistance(dX, dY, NodeZ(&nodes[i]) - coors->z);
		if(dist < closestDist){
			NormalizeXY2(&dX, &dY);
			dist -= (dX*dirX + dY*dirY - 1.0f)*20.0f;
			if(dist < closestDist){
				closestDist = dist;
				closestNode = i;
			}
		}
	}
	return closestNode;
}

void
PathFind_FindNodePairClosestToCoors(const CVector *coors, uint8 type, int* node1, int* node2, float* angle, float minDist, float maxDist, bool ignoreDisabled, bool ignoreBetweenLevels, bool bWaterPath)
{
	int i, j;
	int firstNode, lastNode, connectedNode;
	float dist;
	float closestDist = 10000.0f;
	int closestNode = 0, closestConnectedNode = 0;
	CPathNodeData *nodes = ThePaths.m_pathNodes;

	NodeRange(type, &firstNode, &lastNode);

	for (i = firstNode; i < lastNode; i++) {
		if (ignoreDisabled && nodes[i].bDisabled) continue;
		if (ignoreBetweenLevels && nodes[i].bBetweenLevels) continue;
		if (bWaterPath != nodes[i].bWaterPath) continue;
		// Delegate the distance to the node to the C implementation
		dist = PathLogic_NodeDistance(NodeX(&nodes[i]) - coors->x, NodeY(&nodes[i]) - coors->y, NodeZ(&nodes[i]) - coors->z);
		if (dist < closestDist) {
			for (j = 0; j < nodes[i].numLinks; j++) {
				connectedNode = ConnectedNode(nodes[i].firstLink + j);
				if (ignoreDisabled && nodes[connectedNode].bDisabled) continue;
				if (ignoreBetweenLevels && nodes[connectedNode].bBetweenLevels) continue;
				if (bWaterPath != nodes[connectedNode].bWaterPath) continue;
				if (VMag(VSub(NodePos(&nodes[connectedNode]), NodePos(&nodes[i]))) > minDist) {
					closestDist = dist;
					closestNode = i;
					closestConnectedNode = connectedNode;
				}
			}
		}
	}
	if (closestDist < maxDist) {
		*node1 = closestNode;
		*node2 = closestConnectedNode;
		CVector dir = V3(NodeX(&nodes[*node2]) - NodeX(&nodes[*node1]), NodeY(&nodes[*node2]) - NodeY(&nodes[*node1]), 0.0f);
		VectorMath_Normalise(&dir);
		// Delegate the heading to the C implementation
		*angle = PathLogic_HeadingDegrees(dir.x, dir.y);
	}
	else {
		*node1 = -1;
		*node2 = -1;
		*angle = 0.0f;
	}
}

int32
PathFind_FindNthNodeClosestToCoors(const CVector *coors, uint8 type, float distLimit, bool ignoreDisabled, bool ignoreBetweenLevels, int N, bool bWaterPath)
{
	int i;
	int firstNode, lastNode;
	NodeRange(type, &firstNode, &lastNode);
	for (i = firstNode; i < lastNode; i++)
		ThePaths.m_pathNodes[i].bSelected = false;

	for (; N > 0; N--) {
		i = PathFind_FindNodeClosestToCoorsEx(coors, type, distLimit, ignoreDisabled, ignoreBetweenLevels, true, bWaterPath);
		if (i < 0)
			return -1;
		ThePaths.m_pathNodes[i].bSelected = true;
	}
	return PathFind_FindNodeClosestToCoorsEx(coors, type, distLimit, ignoreDisabled, ignoreBetweenLevels, true, bWaterPath);
}

void
PathFind_FindNodeCoorsForScript(int32 id, CVector *out)
{
	// Delegate to the C implementation
	PathLogic_FindNodeCoorsForScript(ThePaths.m_pathNodes, ThePaths.m_connections, id, &out->x);
}

float
PathFind_FindNodeOrientationForCarPlacement(int32 nodeId)
{
	// Delegate to the C implementation
	return PathLogic_FindNodeOrientationForCarPlacement(ThePaths.m_pathNodes, ThePaths.m_connections, nodeId);
}

float
PathFind_FindNodeOrientationForCarPlacementFacingDestination(int32 nodeId, float x, float y, bool towards)
{
	// Delegate to the C implementation
	return PathLogic_FindNodeOrientationForCarPlacementFacingDestination(ThePaths.m_pathNodes, ThePaths.m_connections, nodeId, x, y, towards);
}

bool
PathFind_GenerateCarCreationCoors(float x, float y, float dirX, float dirY, float spawnDist, float angleLimit, bool forward, CVector *pPosition, int32 *pNode1, int32 *pNode2, float *pPositionBetweenNodes, bool ignoreDisabled)
{
	int i, j;
	int node1, node2;
	float dist1, dist2, d1, d2;
	CPathNodeData *nodes = ThePaths.m_pathNodes;

	if(ThePaths.m_numCarPathNodes == 0)
		return false;

	for(i = 0; i < 500; i++){
		node1 = (General_GetRandomNumber()>>3) % ThePaths.m_numCarPathNodes;
		if(nodes[node1].bDisabled && !ignoreDisabled)
			continue;
		dist1 = Dist2D(NodePos(&nodes[node1]), x, y);
		if(dist1 < Max(spawnDist + 70.0f, spawnDist * 1.7f)){
			// Delegate the distance from the spawn distance to the C implementation
			d1 = PathLogic_SpawnDelta(dist1, spawnDist, nodes[node1].bWaterPath);
			for(j = 0; j < nodes[node1].numLinks; j++){
				node2 = ConnectedNode(nodes[node1].firstLink + j);
				if(nodes[node2].bDisabled && !ignoreDisabled)
					continue;
				dist2 = Dist2D(NodePos(&nodes[node2]), x, y);
				// Delegate the distance from the spawn distance to the C implementation
				d2 = PathLogic_SpawnDelta(dist2, spawnDist, nodes[node2].bWaterPath);
				if(d1*d2 < 0.0f){
					// nodes are on different sides of spawn distance
					// Delegate the crossing position to the C implementation
					float f2 = PathLogic_CrossFraction(d1, d2);
					float f1 = 1.0f - f2;
					*pPositionBetweenNodes = f2;
					CVector pos = VAdd(VScale(NodePos(&nodes[node1]), f1), VScale(NodePos(&nodes[node2]), f2));
					float dist2dX = pos.x - x, dist2dY = pos.y - y;
					Normalise2D(&dist2dX, &dist2dY);	// done manually in the game
					float dot = dist2dX*dirX + dist2dY*dirY;
					if(forward){
						if(dot > angleLimit){
							*pNode1 = node1;
							*pNode2 = node2;
							*pPosition = pos;
							return true;
						}
					}else{
						if(dot <= angleLimit){
							*pNode1 = node1;
							*pNode2 = node2;
							*pPosition = pos;
							return true;
						}
					}
				}
			}
		}
	}
	return false;
}

bool
PathFind_GeneratePedCreationCoors(float x, float y, float minDist, float maxDist, float minDistOffScreen, float maxDistOffScreen, CVector *pPosition, int32 *pNode1, int32 *pNode2, float *pPositionBetweenNodes, CMatrix *camMatrix)
{
	int i;
	int node1, node2;
	float node1_dist, node2_dist;
	static int32 node_cnt;
	CPathNodeData *nodes = ThePaths.m_pathNodes;

	if(ThePaths.m_numPedPathNodes == 0)
		return false;

	for(i = 0; i < 230; i++){
		if (node_cnt++ >= ThePaths.m_numPedPathNodes)
			node_cnt = 0;
		node1 = node_cnt + ThePaths.m_numCarPathNodes;
		node1_dist = Dist2D(NodePos(&nodes[node1]), x, y);
		if(node1_dist < maxDist+30.0f){
			if(nodes[node1].numLinks != 0)
				break;
		}
	}
	if (i >= 230)
		return false;

	for(i = 0; i < nodes[node1].numLinks; i++){
		int link = nodes[node1].firstLink + i;
		if(ConnectionCrossesRoad(link))
			continue;
		node2 = ConnectedNode(link);
		if(nodes[node1].bDisabled || nodes[node2].bDisabled)
			continue;
		node2_dist = Dist2D(NodePos(&nodes[node2]), x, y);
		if ((node1_dist < maxDist || node2_dist < maxDist) && (node1_dist > minDistOffScreen || node2_dist > minDistOffScreen))
			break;
	}
	if(i >= nodes[node1].numLinks)
		return false;

	for(i = 0; i < 5; i++){
		float f2 = (General_GetRandomNumber()&0xFF)/256.0f;
		float f1 = 1.0f - f2;
		*pPositionBetweenNodes = f2;
		CVector pos = VAdd(VScale(NodePos(&nodes[node1]), f1), VScale(NodePos(&nodes[node2]), f2));
		if(Dist2D(pos, x, y) < maxDist+20.0f){
			pos.x += ((General_GetRandomNumber()&0xFF)-128)*0.01f;
			pos.y += ((General_GetRandomNumber()&0xFF)-128)*0.01f;
			float dist = Dist2D(pos, x, y);

			bool visible;
			if(camMatrix)
				visible = Camera_IsSphereVisibleMat(&pos, 2.0f, camMatrix);
			else
				visible = Camera_IsSphereVisible(&pos, 2.0f);
			if(!visible){
				minDist = minDistOffScreen;
				maxDist = maxDistOffScreen;
			}
			if((visible && (minDist < dist && dist < maxDist)) ||
				(!visible && (minDistOffScreen < dist && dist < maxDistOffScreen))){
				*pNode1 = node1;
				*pNode2 = node2;
				*pPosition = pos;

				bool found;
				float groundZ = World_FindGroundZFor3DCoord(pos.x, pos.y, pos.z+2.0f, &found);
				if(!found)
					return false;
				if(PathLogic_TooFarFromGround(groundZ, pos.z))
					return false;
				pPosition->z = groundZ;
				return true;
			}
		}
	}
	return false;
}

void
PathFind_FindNextNodeWandering(uint8 type, const CVector *coors, CPathNodeData **lastNode, CPathNodeData **nextNode, uint8 curDir, uint8 *nextDir)
{
	int i;
	CPathNodeData *node;
	CPathNodeData *nodes = ThePaths.m_pathNodes;

	if(lastNode == nil || (node = *lastNode) == nil || VMagSqr(VSub(*coors, NodePos(*lastNode))) > 7.0f){
		int32 nodeIdx = PathFind_FindNodeClosestToCoors(coors, type, 999999.88f);
		node = &nodes[nodeIdx];
	}

	// Delegate the vector of the direction to the C implementation
	float curDirX, curDirY;
	PathLogic_CompassVector(curDir, &curDirX, &curDirY);
	*nextNode = 0;
	float bestDot = -999999.0f;
	for(i = 0; i < node->numLinks; i++){
		int next = ConnectedNode(node->firstLink+i);
		if(!node->bDisabled && nodes[next].bDisabled)
			continue;
		CVector pedCoors = *coors;
		pedCoors.z += 1.0f;
		CVector nodeCoors = NodePos(&nodes[next]);
		nodeCoors.z += 1.0f;
		if(!World_GetIsLineOfSightClearP(&pedCoors, &nodeCoors, true, false, false, false, false, false, false))
			continue;
		CVector nodeDelta = VSub(NodePos(&nodes[next]), NodePos(node));
		float nodeDirX = nodeDelta.x, nodeDirY = nodeDelta.y;
		Normalise2D(&nodeDirX, &nodeDirY);
		float dot = nodeDirX*curDirX + nodeDirY*curDirY;
		if(dot >= bestDot){
			*nextNode = &nodes[next];
			bestDot = dot;

			// Delegate the compass direction to the C implementation
			*nextDir = PathLogic_WanderDirection(nodeDirX, nodeDirY);
		}
	}
	if(*nextNode == nil){
		*nextDir = 0;
		*nextNode = node;
	}
}

static CPathNodeData *apNodesToBeCleared[6525];

void
PathFind_DoPathSearch(uint8 type, const CVector *start, int32 startNodeId, const CVector *target, CPathNodeData **nodes, int16 *pNumNodes, int16 maxNumNodes, CVehicle *vehicle, float *pDist, float distLimit, int32 targetNodeId)
{
	int i, j;
	CPathNodeData *pathNodes = ThePaths.m_pathNodes;

	// Find target
	if(targetNodeId < 0)
		targetNodeId = PathFind_FindNodeClosestToCoors(target, type, distLimit);
	if(targetNodeId < 0) {
		*pNumNodes = 0;
		if(pDist) *pDist = 100000.0f;
		return;
	}

	// Find start
	if(startNodeId < 0)
		startNodeId = PathFind_FindNodeClosestToCoors(start, type, 999999.88f);
	if(startNodeId < 0) {
		*pNumNodes = 0;
		if(pDist) *pDist = 100000.0f;
		return;
	}
	if(startNodeId == targetNodeId){
		*pNumNodes = 0;
		if(pDist) *pDist = 0.0f;
		return;
	}
	if(pathNodes[startNodeId].group != pathNodes[targetNodeId].group) {
		*pNumNodes = 0;
		if(pDist) *pDist = 100000.0f;
		return;
	}

	for(i = 0; i < ARRAY_SIZE(ThePaths.m_searchNodes); i++)
		NodeSetNext(&ThePaths.m_searchNodes[i], nil);
	PathFind_AddNodeToList(&pathNodes[targetNodeId], 0);
	int numNodesToBeCleared = 0;
	apNodesToBeCleared[numNodesToBeCleared++] = &pathNodes[targetNodeId];

	// Dijkstra's algorithm
	// Find distances
	int numPathsFound = 0;
	for(i = 0; numPathsFound == 0; i = (i+1) & 0x1FF){
		CPathNodeData *node;
		for(node = NodeNext(&ThePaths.m_searchNodes[i]); node; node = NodeNext(node)){
			if(node == &pathNodes[startNodeId])
				numPathsFound = 1;

			for(j = 0; j < node->numLinks; j++){
				int next = ConnectedNode(node->firstLink + j);
				int dist = node->distance + ThePaths.m_distances[node->firstLink + j];
				if(dist < pathNodes[next].distance){
					if(pathNodes[next].distance != MAX_DIST)
						PathFind_RemoveNodeFromList(&pathNodes[next]);
					if(pathNodes[next].distance == MAX_DIST)
						apNodesToBeCleared[numNodesToBeCleared++] = &pathNodes[next];
					PathFind_AddNodeToList(&pathNodes[next], dist);
				}
			}

			PathFind_RemoveNodeFromList(node);
		}
	}

	// Find out whence to start tracing back
	CPathNodeData *curNode;
	curNode = &pathNodes[startNodeId];
	*pNumNodes = 0;
	if(pDist)
		*pDist = pathNodes[startNodeId].distance;

	nodes[(*pNumNodes)++] = curNode;
	// Trace back to target and update list of nodes
	while(*pNumNodes < maxNumNodes && curNode != &pathNodes[targetNodeId])
		for(i = 0; i < curNode->numLinks; i++){
			int next = ConnectedNode(curNode->firstLink + i);
			if(curNode->distance - ThePaths.m_distances[curNode->firstLink + i] == pathNodes[next].distance){
				curNode = &pathNodes[next];
				nodes[(*pNumNodes)++] = curNode;
				i = 29030;	// could have used a break...
			}
		}

	for(i = 0; i < numNodesToBeCleared; i++)
		apNodesToBeCleared[i]->distance = MAX_DIST;
}

static CPathNodeData *pNodeList[32];
static int16 DummyResult;
static int16 DummyResult2;

bool
PathFind_TestCoorsCloseness(const CVector *target, uint8 type, const CVector *start)
{
	float dist;

	if(type == PATH_CAR)
		PathFind_DoPathSearch(type, start, -1, target, pNodeList, &DummyResult, 32, nil, &dist, 999999.88f, -1);
	else
		PathFind_DoPathSearch(type, start, -1, target, nil, &DummyResult2, 0, nil, &dist, 50.0f, -1);
#ifdef FIX_BUGS
	// dist has GenerationDistMultiplier as a factor, so our reference dist should have it too
	if(type == PATH_CAR)
		return dist < 150.0f*Camera_GetGenerationDistMultiplier();
	else
		return dist < 100.0f*Camera_GetGenerationDistMultiplier();
#else
	if(type == PATH_CAR)
		return dist < 150.0f;
	else
		return dist < 100.0f;
#endif
}

void
PathFind_Save(uint8 *buf, uint32 *size)
{
	int i;
	int n = ThePaths.m_numPathNodes/8 + 1;

	*size = 2*n;

	for(i = 0; i < ThePaths.m_numPathNodes; i++)
		if(ThePaths.m_pathNodes[i].bDisabled)
			buf[i/8] |= 1 << i%8;
		else
			buf[i/8] &= ~(1 << i%8);

	for(i = 0; i < ThePaths.m_numPathNodes; i++)
		if(ThePaths.m_pathNodes[i].bBetweenLevels)
			buf[i/8 + n] |= 1 << i%8;
		else
			buf[i/8 + n] &= ~(1 << i%8);
}

void
PathFind_Load(uint8 *buf, uint32 size)
{
	int i;
	int n = ThePaths.m_numPathNodes/8 + 1;

	for(i = 0; i < ThePaths.m_numPathNodes; i++)
		if(buf[i/8] & (1 << i%8))
			ThePaths.m_pathNodes[i].bDisabled = true;
		else
			ThePaths.m_pathNodes[i].bDisabled = false;

	for(i = 0; i < ThePaths.m_numPathNodes; i++)
		if(buf[i/8 + n] & (1 << i%8))
			ThePaths.m_pathNodes[i].bBetweenLevels = true;
		else
			ThePaths.m_pathNodes[i].bBetweenLevels = false;

#ifdef SECUROM
	// if pirated game
	for(i = 0; i < ThePaths.m_numPathNodes; i++)
		ThePaths.m_pathNodes[i].bDisabled = true;
#endif
}

void
PathFind_DisplayPathData(void)
{
	// Not the function from mobile but my own!

	int i, j, k;
	CPathNodeData *nodes = ThePaths.m_pathNodes;
	CCarPathLinkData *links = ThePaths.m_carPathLinks;
	// Draw 50 units around camera
	CVector pos;
	Camera_GetPosition(&pos);
	const float maxDist = 50.0f;

	// Render car path nodes
	if(gbShowCarPaths)
	for(i = 0; i < ThePaths.m_numCarPathNodes; i++){
		if(VMagSqr(VSub(NodePos(&nodes[i]), pos)) > SQR(maxDist))
			continue;

		CVector n1 = NodePos(&nodes[i]);
		n1.z += 0.3f;

		// Draw node itself
		// Draw the original endpoints and colors through the C line API
		Lines_RenderLineWithClipping(n1.x, n1.y, n1.z,
			n1.x, n1.y, n1.z + 1.0f,
			0xFFFFFFFF, 0xFFFFFFFF);

		for(j = 0; j < nodes[i].numLinks; j++){
			k = ConnectedNode(nodes[i].firstLink + j);
			CVector n2 = NodePos(&nodes[k]);
			n2.z += 0.3f;
			// Draw links to neighbours
			// Draw the original endpoints and colors through the C line API
			Lines_RenderLineWithClipping(n1.x, n1.y, n1.z,
				n2.x, n2.y, n2.z,
				0xFFFFFFFF, 0xFFFFFFFF);
		}
	}

	// Render car path nodes
	if(gbShowCarPathsLinks)
	for(i = 0; i < ThePaths.m_numCarPathLinks; i++){
		float n1x = links[i].x/8.0f, n1y = links[i].y/8.0f;
		if((n1x - pos.x)*(n1x - pos.x) + (n1y - pos.y)*(n1y - pos.y) > SQR(maxDist))
			continue;

		int ni = links[i].pathNodeIndex;
		CVector pn1 = NodePos(&nodes[ni]);
		pn1.z += 0.3f;
		CVector n1 = V3(n1x, n1y, pn1.z);
		n1.z += 0.3f;

		// Draw car node itself
		// Draw the original endpoints and colors through the C line API
		Lines_RenderLineWithClipping(n1.x, n1.y, n1.z,
			n1.x, n1.y, n1.z + 1.0f,
			0xFFFFFFFF, 0xFFFFFFFF);
		// Draw the original endpoints and colors through the C line API
		Lines_RenderLineWithClipping(n1.x, n1.y, n1.z + 0.5f,
			n1.x+links[i].dirX/100.0f, n1.y+links[i].dirY/100.0f, n1.z + 0.5f,
			0xFFFFFFFF, 0xFFFFFFFF);

		// Draw connection to car path node
		// Draw the original endpoints and colors through the C line API
		Lines_RenderLineWithClipping(n1.x, n1.y, n1.z,
			pn1.x, pn1.y, pn1.z,
			0xFF0000FF, 0xFFFFFFFF);

		// traffic light type
		uint32 col = 0xFF;
		if((links[i].trafficLightType&0x7F) == 1)
			col += 0xFF000000;
		if((links[i].trafficLightType&0x7F) == 2)
			col += 0x00FF0000;
		if(links[i].trafficLightType & 0x80)
			col += 0x0000FF00;
		// Draw the original endpoints and colors through the C line API
		Lines_RenderLineWithClipping(n1.x+0.2f, n1.y, n1.z,
			n1.x+0.2f, n1.y, n1.z + 1.0f,
			col, col);

		for(j = 0; j < nodes[ni].numLinks; j++){
			k = ThePaths.m_carPathConnections[nodes[ni].firstLink + j];
			int nk = links[k].pathNodeIndex;
			CVector pn2 = NodePos(&nodes[nk]);
			pn2.z += 0.3f;
			CVector n2 = V3(links[k].x/8.0f, links[k].y/8.0f, pn2.z);
			n2.z += 0.3f;

			// Draw links to neighbours
			// Draw the original endpoints and colors through the C line API
			Lines_RenderLineWithClipping(n1.x, n1.y, n1.z,
				n2.x, n2.y, n2.z,
				0xFF00FFFF, 0xFF00FFFF);
		}
	}

	// Render ped path nodes
	if(gbShowPedPaths)
	for(i = ThePaths.m_numCarPathNodes; i < ThePaths.m_numPathNodes; i++){
		if(VMagSqr(VSub(NodePos(&nodes[i]), pos)) > SQR(maxDist))
			continue;

		CVector n1 = NodePos(&nodes[i]);
		n1.z += 0.3f;

		// Draw node itself
		// Draw the original endpoints and colors through the C line API
		Lines_RenderLineWithClipping(n1.x, n1.y, n1.z,
			n1.x, n1.y, n1.z + 1.0f,
			0xFFFFFFFF, 0xFFFFFFFF);

		for(j = 0; j < nodes[i].numLinks; j++){
			k = ConnectedNode(nodes[i].firstLink + j);
			CVector n2 = NodePos(&nodes[k]);
			n2.z += 0.3f;
			// Draw links to neighbours
			// Draw the original endpoints and colors through the C line API
			Lines_RenderLineWithClipping(n1.x, n1.y, n1.z,
				n2.x, n2.y, n2.z,
				0xFFFFFFFF, 0xFFFFFFFF);

			// Draw connection flags
			CVector mid = VScale(VAdd(n1, n2), 1.0f/2.0f);
			uint32 col = 0xFF;
			if(ConnectionCrossesRoad(nodes[i].firstLink + j))
				col += 0x00FF0000;
			if(ConnectionHasTrafficLight(nodes[i].firstLink + j))
				col += 0xFF000000;
			// Draw the original endpoints and colors through the C line API
			Lines_RenderLineWithClipping(mid.x, mid.y, mid.z,
				mid.x, mid.y, mid.z + 1.0f,
				col, col);
		}
	}
}

void
PathFind_TakeWidthIntoAccountForWandering(const CPathNodeData *nextNode, uint16 random, CVector *out)
{
	CVector pos = NodePos(nextNode);

	// The spread is worked out in C
	float dx, dy;
	PathLogic_WanderOffset(nextNode->width*WIDTH_TO_PED_NODE_WIDTH, random, &dx, &dy);
	*out = V3(dx + pos.x, dy + pos.y, pos.z);
}

void
PathFind_TakeWidthIntoAccountForCoors(const CPathNodeData *node1, const CPathNodeData *node2, uint16 random, float *x, float *y)
{
	// The spread is worked out in C
	float dx, dy;
	PathLogic_WidthOffsetBetweenNodes(node1->width, node2->width, WIDTH_TO_PED_NODE_WIDTH, random, &dx, &dy);
	*x += dx;
	*y += dy;
}

void
PathFind_TakeWidthIntoAccountForCoorsIdx(int32 node1, int32 node2, uint16 random, float *x, float *y)
{
	PathFind_TakeWidthIntoAccountForCoors(&ThePaths.m_pathNodes[node1], &ThePaths.m_pathNodes[node2], random, x, y);
}

CPathNodeData*
PathFind_GetNode(int16 index)
{
	if(index < 0)
		return nil;
	if(index < ARRAY_SIZE(ThePaths.m_searchNodes))
		return &ThePaths.m_searchNodes[index];
	return &ThePaths.m_pathNodes[index - ARRAY_SIZE(ThePaths.m_searchNodes)];
}

int16
PathFind_GetIndex(const CPathNodeData *node)
{
	if(node == nil)
		return -1;
	if(node >= &ThePaths.m_searchNodes[0] && node < &ThePaths.m_searchNodes[ARRAY_SIZE(ThePaths.m_searchNodes)])
		return node - ThePaths.m_searchNodes;
	else
		return (node - ThePaths.m_pathNodes) + ARRAY_SIZE(ThePaths.m_searchNodes);
}

CPathNodeData *
PathFind_GetPathNodes(void)
{
	return ThePaths.m_pathNodes;
}

CCarPathLinkData *
PathFind_GetCarPathLinks(void)
{
	return ThePaths.m_carPathLinks;
}

void
PathFind_GetNodePosition(int32 id, CVector *out)
{
	*out = NodePos(&ThePaths.m_pathNodes[id]);
}
//- rouz edit (Claude)
