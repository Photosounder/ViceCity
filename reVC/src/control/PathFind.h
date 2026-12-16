//+ rouz edit (ChatGPT)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef union CConnectionFlags CConnectionFlags;
typedef struct CTreadable CTreadable;
typedef struct CPathInfoForObject CPathInfoForObject;
typedef struct CTempNode CTempNode;
typedef struct CTempNodeExternal CTempNodeExternal;
#endif // rouz edit (Claude)
#include "PathNodeData.h"

#include "Treadable.h"

#ifdef __cplusplus // rouz edit (Claude)
class CVehicle;
#else // rouz edit (Claude)
typedef struct CVehicle CVehicle; // rouz edit (Claude)
#endif // rouz edit (Claude)
struct CPtrList;

#define LANE_WIDTH 5.0f
#define WIDTH_TO_PED_NODE_WIDTH (31.f/(500.f * 8.f))

enum
{
	NodeTypeExtern = 1,
	NodeTypeIntern = 2,
};

enum
{
	PATH_CAR = 0,
	PATH_PED = 1,
};

enum
{
	SWITCH_OFF = 0,
	SWITCH_ON = 1,
};

enum 
{
	ROUTE_ADD_BLOCKADE = 0,
	ROUTE_NO_BLOCKADE = 1
};

#include "PedPathNode.h"

VALIDATE_SIZE(CPedPathNode, 0x10);

//+ rouz edit (Claude)
// Formerly the static class CPedPath, now C globals and functions shared with C
#ifdef __cplusplus
struct CPedPathNode; // rouz edit (Claude)
struct CPtrList; // rouz edit (Claude)
#else
typedef struct CPedPathNode CPedPathNode;
typedef struct CPtrList CPtrList;
#endif
#ifdef __cplusplus
extern "C" {
#endif
bool PedPath_CalcPedRoute(int8 pathType, CVector position, CVector destination, CVector *pointPoses, int16 *pointsFound, int16 maxPoints);
void PedPath_AddNodeToPathList(CPedPathNode *pNodeToAdd, int16 id, CPedPathNode *pNodeList);
void PedPath_RemoveNodeFromList(CPedPathNode *pNode);
void PedPath_AddNodeToList(CPedPathNode *pNode, int16 index, CPedPathNode *pList);
void PedPath_AddBlockade(CEntity *pEntity, CPedPathNode(*pathNodes)[40], CVector *pPosition);
void PedPath_AddBlockadeSectorList(CPtrList *list, CPedPathNode(*pathNodes)[40], CVector *pPosition);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude)
struct CPathNode : public CPathNodeData
{
	CVector GetPosition(void) { return CVector(x/8.0f, y/8.0f, z/8.0f); }
	void SetPosition(const CVector &p) { x = p.x*8.0f; y = p.y*8.0f; z = p.z*8.0f; }
	float GetX(void) { return x/8.0f; }
	float GetY(void) { return y/8.0f; }
	float GetZ(void) { return z/8.0f; }
	bool HasDivider(void) { return width != 0; }
	float GetDividerWidth(void) { return width/(2*8.0f); }
	float GetPedNodeWidth(void) { return width*WIDTH_TO_PED_NODE_WIDTH; }
	CPathNode *GetPrev(void);
	CPathNode *GetNext(void);
	void SetPrev(CPathNode *node);
	void SetNext(CPathNode *node);
};
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CTempNode CTempNode;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CTempNodeExternal CTempNodeExternal;
#endif // rouz edit (Claude)
#endif // rouz edit (Claude)

union CConnectionFlags
{
	uint8 flags;
	struct {
		uint8 bCrossesRoad : 1;
		uint8 bTrafficLight : 1;
	};
};

#ifdef __cplusplus // rouz edit (Claude)
struct CCarPathLink : public CCarPathLinkData
{

	CVector2D GetPosition(void) { return CVector2D(x/8.0f, y/8.0f); }
	CVector2D GetDirection(void) { return CVector2D(dirX/100.0f, dirY/100.0f); }
	float GetX(void) { return x/8.0f; }
	float GetY(void) { return y/8.0f; }
	float GetDirX(void) { return dirX/100.0f; }
	float GetDirY(void) { return dirY/100.0f; }
	float GetLaneOffset(void) { return width/(2*8.0f*LANE_WIDTH); }

	float OneWayLaneOffset()
	{
		if (numLeftLanes == 0)
			return 0.5f - 0.5f * numRightLanes;
		if (numRightLanes == 0)
			return 0.5f - 0.5f * numLeftLanes;
		return 0.5f + GetLaneOffset();
	}
};
#endif // rouz edit (Claude)

// This is what we're reading from the files, only temporary
struct CPathInfoForObject
{
	float x;
	float y;
	float z;
	int8 type;
	int8 next;
	int8 numLeftLanes;
	int8 numRightLanes;
	int8 speedLimit;
	uint8 width;

	uint8 crossing : 1;
	uint8 onlySmallBoats : 1;
	uint8 roadBlock : 1;
	uint8 disabled : 1;
	uint8 waterPath : 1;
	uint8 betweenLevels : 1;

	uint8 spawnRate : 4;
};
//+ rouz edit (Claude)
#ifdef __cplusplus
extern "C" {
#endif
extern CPathInfoForObject *InfoForTileCars;
extern CPathInfoForObject *InfoForTilePeds;
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

struct CTempNode
{
	CVector pos;
	int8 dirX;	// *100
	int8 dirY;
	int16 link1;
	int16 link2;
	int8 numLeftLanes;
	int8 numRightLanes;
	uint8 width;
	bool isCross;
	int8 linkState;
};

struct CTempNodeExternal	// made up name
{
	CVector pos;
	int16 next;
	int8 numLeftLanes;
	int8 numRightLanes;
	uint8 width;
	bool isCross;
};

//+ rouz edit (ChatGPT)
#include "Route.h"
//- rouz edit (ChatGPT)


//+ rouz edit (Claude)
// Data of CPathFind, shared with C: C sees a plain struct of these fields, C++ the class with its methods
#ifdef __cplusplus
#define PATHFIND_NODE CPathNode
#define PATHFIND_LINK CCarPathLink
#else
#define PATHFIND_NODE CPathNodeData
#define PATHFIND_LINK CCarPathLinkData
#endif
#define CPATHFIND_FIELDS \
	PATHFIND_NODE m_pathNodes[NUM_PATHNODES]; \
	PATHFIND_LINK m_carPathLinks[NUM_CARPATHLINKS]; \
	CTreadable *m_mapObjects[NUM_MAPOBJECTS]; \
	uint16_t m_connections[NUM_PATHCONNECTIONS];	/* and flags */ \
	uint8_t m_distances[NUM_PATHCONNECTIONS]; \
	int16_t m_carPathConnections[NUM_PATHCONNECTIONS]; \
 \
	int32_t m_numPathNodes; \
	int32_t m_numCarPathNodes; \
	int32_t m_numPedPathNodes; \
	int16_t m_numMapObjects; \
	int16_t m_numConnections; \
	int32_t m_numCarPathLinks; \
	int32_t unk; \
	uint8_t m_numGroups[2]; \
	PATHFIND_NODE m_searchNodes[512];

#ifndef __cplusplus
typedef struct CPathFind {
	CPATHFIND_FIELDS
} CPathFind;
#endif
//- rouz edit (Claude)


//+ rouz edit (Claude)
// The single path finder, with C linkage so C can read its data
#ifdef __cplusplus
class CPathFind; // rouz edit (Claude)
extern "C" {
#endif
extern CPathFind ThePaths;
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)


//+ rouz edit (Claude)
// C entry points into ThePaths: the node and car link arrays as their plain data, and the closest-node search
#ifdef __cplusplus
extern "C" {
#endif
CPathNodeData *PathFind_GetPathNodes(void);
void PathFind_Init(void); // rouz edit (Claude)
void PathFind_AllocatePathFindInfoMem(int16 numPathGroups); // rouz edit (Claude)
CCarPathLinkData *PathFind_GetCarPathLinks(void);
int32 PathFind_FindNodeClosestToCoors(const CVector *coors, uint8 type, float distLimit);
//+ rouz edit (Claude)
int32 PathFind_FindNodeClosestToCoorsEx(const CVector *coors, uint8 type, float distLimit, bool ignoreDisabled, bool ignoreBetweenLevels, bool ignoreSelected, bool bWaterPath);
float PathFind_CalcRoadDensity(float x, float y);
void PathFind_Save(uint8 *buf, uint32 *size); // rouz edit (Claude)
bool PathFind_GeneratePedCreationCoors(float x, float y, float minDist, float maxDist, float minDistOffScreen, float maxDistOffScreen, CVector *pPosition, int32 *pNode1, int32 *pNode2, float *pPositionBetweenNodes, CMatrix *camMatrix); // rouz edit (Claude)
void PathFind_TakeWidthIntoAccountForCoorsIdx(int32 node1, int32 node2, uint16 random, float *x, float *y); // rouz edit (Claude): by node index
//+ rouz edit (Claude)
void PathFind_FindNodePairClosestToCoors(const CVector *coors, uint8 type, int *node1, int *node2, float *angle, float minDist, float maxDist, bool ignoreDisabled, bool ignoreBetweenLevels, bool bWaterPath);
void PathFind_FindNodeCoorsForScript(int32 id, CVector *out);
float PathFind_FindNodeOrientationForCarPlacement(int32 nodeId); // rouz edit (Claude)
void PathFind_SwitchPedRoadsOffInArea(float x1, float x2, float y1, float y2, float z1, float z2, bool disable); // rouz edit (Claude)
void PathFind_GetNodePosition(int32 id, CVector *out); // rouz edit (Claude)
void PathFind_SwitchRoadsOffInArea(float x1, float x2, float y1, float y2, float z1, float z2, bool disable);
int32 PathFind_FindNthNodeClosestToCoors(const CVector *coors, uint8 type, float distLimit, bool ignoreDisabled, bool ignoreBetweenLevels, int N, bool bWaterPath);
//- rouz edit (Claude)
//+ rouz edit (Claude)
void PathFind_RegisterMapObject(CEntity *mapObject);
bool PathFind_IsPathObject(int id);
void PathFind_StoreNodeInfoPed(int16 id, int16 node, int8 type, int8 next, int16 x, int16 y, int16 z, float width, bool crossing, uint8 spawnRate);
void PathFind_StoreNodeInfoCar(int16 id, int16 node, int8 type, int8 next, int16 x, int16 y, int16 z, float width, int8 numLeft, int8 numRight,
	bool disabled, bool betweenLevels, uint8 speedLimit, bool roadBlock, bool waterPath, uint8 spawnRate);
void PathFind_StoreDetachedNodeInfoPed(int32 node, int8 type, int32 next, float x, float y, float z, float width, bool crossing,
	bool disabled, bool betweenLevels, uint8 spawnRate);
void PathFind_StoreDetachedNodeInfoCar(int32 node, int8 type, int32 next, float x, float y, float z, float width, int8 numLeft, int8 numRight,
	bool disabled, bool betweenLevels, uint8 speedLimit, bool roadBlock, bool waterPath, uint8 spawnRate, bool unk);
//- rouz edit (Claude)
void PathFind_Load(uint8 *buf, uint32 size); // rouz edit (Claude)
//+ rouz edit (Claude)
// The rest of ThePaths, now implemented in C
void PathFind_CalcNodeCoors(float x, float y, float z, int32 id, CVector *out);
bool PathFind_LoadPathFindData(void);
void PathFind_PreparePathData(void);
void PathFind_CountFloodFillGroups(uint8 type);
void PathFind_PreparePathDataForType(uint8 type, CTempNode *tempnodes, CPathInfoForObject *objectpathinfo,
	float maxdist, CPathInfoForObject *detachednodes, int32 numDetached);
bool PathFind_TestForPedTrafficLight(CPathNodeData *n1, CPathNodeData *n2);
bool PathFind_TestCrossesRoad(CPathNodeData *n1, CPathNodeData *n2);
void PathFind_AddNodeToList(CPathNodeData *node, int32 listId);
void PathFind_RemoveNodeFromList(CPathNodeData *node);
void PathFind_RemoveBadStartNode(const CVector *pos, CPathNodeData **nodes, int16 *n);
#ifdef GTA_BRIDGE
void PathFind_SetLinksBridgeLights(float x1, float x2, float y1, float y2, bool enable);
#endif
void PathFind_SwitchOffNodeAndNeighbours(int32 nodeId, bool disable);
void PathFind_SwitchRoadsInAngledArea(float x1, float y1, float z1, float x2, float y2, float z2, float length, uint8 type, uint8 mode);
void PathFind_MarkRoadsBetweenLevelsNodeAndNeighbours(int32 nodeId);
void PathFind_MarkRoadsBetweenLevelsInArea(float x1, float x2, float y1, float y2, float z1, float z2);
void PathFind_PedMarkRoadsBetweenLevelsInArea(float x1, float x2, float y1, float y2, float z1, float z2);
int32 PathFind_FindNodeClosestToCoorsFavourDirection(const CVector *coors, uint8 type, float dirX, float dirY);
float PathFind_FindNodeOrientationForCarPlacementFacingDestination(int32 nodeId, float x, float y, bool towards);
bool PathFind_GenerateCarCreationCoors(float x, float y, float dirX, float dirY, float spawnDist, float angleLimit, bool forward, CVector *pPosition, int32 *pNode1, int32 *pNode2, float *pPositionBetweenNodes, bool ignoreDisabled);
void PathFind_FindNextNodeWandering(uint8 type, const CVector *coors, CPathNodeData **lastNode, CPathNodeData **nextNode, uint8 curDir, uint8 *nextDir);
void PathFind_DoPathSearch(uint8 type, const CVector *start, int32 startNodeId, const CVector *target, CPathNodeData **nodes, int16 *pNumNodes, int16 maxNumNodes, CVehicle *vehicle, float *pDist, float distLimit, int32 targetNodeId);
bool PathFind_TestCoorsCloseness(const CVector *target, uint8 type, const CVector *start);
void PathFind_DisplayPathData(void);
void PathFind_TakeWidthIntoAccountForWandering(const CPathNodeData *nextNode, uint16 random, CVector *out);
void PathFind_TakeWidthIntoAccountForCoors(const CPathNodeData *node1, const CPathNodeData *node2, uint16 random, float *x, float *y);
CPathNodeData *PathFind_GetNode(int16 index);
int16 PathFind_GetIndex(const CPathNodeData *node);
//- rouz edit (Claude)
//- rouz edit (Claude)
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

//+ rouz edit (Claude)
// The C++ view of ThePaths: its data and inline forwarders to the C functions
#ifdef __cplusplus
#define PN(n) ((CPathNodeData*)(n))
class CPathFind
{
public:
	CPATHFIND_FIELDS

	void Init(void) { PathFind_Init(); }
	void AllocatePathFindInfoMem(int16 numPathGroups) { PathFind_AllocatePathFindInfoMem(numPathGroups); }
	void RegisterMapObject(CTreadable *mapObject) { PathFind_RegisterMapObject((CEntity*)mapObject); }
	void StoreNodeInfoPed(int16 id, int16 node, int8 type, int8 next, int16 x, int16 y, int16 z, float width, bool crossing, uint8 spawnRate)
	{ PathFind_StoreNodeInfoPed(id, node, type, next, x, y, z, width, crossing, spawnRate); }
	void StoreNodeInfoCar(int16 id, int16 node, int8 type, int8 next, int16 x, int16 y, int16 z, float width, int8 numLeft, int8 numRight,
		bool disabled, bool betweenLevels, uint8 speedLimit, bool roadBlock, bool waterPath, uint8 spawnRate)
	{ PathFind_StoreNodeInfoCar(id, node, type, next, x, y, z, width, numLeft, numRight, disabled, betweenLevels, speedLimit, roadBlock, waterPath, spawnRate); }
	void StoreDetachedNodeInfoPed(int32 node, int8 type, int32 next, float x, float y, float z, float width, bool crossing,
		bool disabled, bool betweenLevels, uint8 spawnRate)
	{ PathFind_StoreDetachedNodeInfoPed(node, type, next, x, y, z, width, crossing, disabled, betweenLevels, spawnRate); }
	void StoreDetachedNodeInfoCar(int32 node, int8 type, int32 next, float x, float y, float z, float width, int8 numLeft, int8 numRight,
		bool disabled, bool betweenLevels, uint8 speedLimit, bool roadBlock, bool waterPath, uint8 spawnRate, bool unk)
	{ PathFind_StoreDetachedNodeInfoCar(node, type, next, x, y, z, width, numLeft, numRight, disabled, betweenLevels, speedLimit, roadBlock, waterPath, spawnRate, unk); }
	void CalcNodeCoors(float x, float y, float z, int32 id, CVector *out) { PathFind_CalcNodeCoors(x, y, z, id, out); }
	bool LoadPathFindData(void) { return PathFind_LoadPathFindData(); }
	void PreparePathData(void) { PathFind_PreparePathData(); }
	void CountFloodFillGroups(uint8 type) { PathFind_CountFloodFillGroups(type); }
	void PreparePathDataForType(uint8 type, CTempNode *tempnodes, CPathInfoForObject *objectpathinfo,
		float maxdist, CPathInfoForObject *detachednodes, int32 numDetached)
	{ PathFind_PreparePathDataForType(type, tempnodes, objectpathinfo, maxdist, detachednodes, numDetached); }

	bool IsPathObject(int id) { return PathFind_IsPathObject(id); }

	float CalcRoadDensity(float x, float y) { return PathFind_CalcRoadDensity(x, y); }
	bool TestForPedTrafficLight(CPathNode *n1, CPathNode *n2) { return PathFind_TestForPedTrafficLight(PN(n1), PN(n2)); }
	bool TestCrossesRoad(CPathNode *n1, CPathNode *n2) { return PathFind_TestCrossesRoad(PN(n1), PN(n2)); }
	void AddNodeToList(CPathNode *node, int32 listId) { PathFind_AddNodeToList(PN(node), listId); }
	void RemoveNodeFromList(CPathNode *node) { PathFind_RemoveNodeFromList(PN(node)); }
	void RemoveBadStartNode(CVector pos, CPathNode **nodes, int16 *n) { PathFind_RemoveBadStartNode(&pos, (CPathNodeData**)nodes, n); }
#ifdef GTA_BRIDGE
	void SetLinksBridgeLights(float x1, float x2, float y1, float y2, bool enable) { PathFind_SetLinksBridgeLights(x1, x2, y1, y2, enable); }
#endif
	void SwitchOffNodeAndNeighbours(int32 nodeId, bool disable) { PathFind_SwitchOffNodeAndNeighbours(nodeId, disable); }
	void SwitchRoadsOffInArea(float x1, float x2, float y1, float y2, float z1, float z2, bool disable) { PathFind_SwitchRoadsOffInArea(x1, x2, y1, y2, z1, z2, disable); }
	void SwitchPedRoadsOffInArea(float x1, float x2, float y1, float y2, float z1, float z2, bool disable) { PathFind_SwitchPedRoadsOffInArea(x1, x2, y1, y2, z1, z2, disable); }
	void SwitchRoadsInAngledArea(float x1, float y1, float z1, float x2, float y2, float z2, float length, uint8 type, uint8 enable)
	{ PathFind_SwitchRoadsInAngledArea(x1, y1, z1, x2, y2, z2, length, type, enable); }
	void MarkRoadsBetweenLevelsNodeAndNeighbours(int32 nodeId) { PathFind_MarkRoadsBetweenLevelsNodeAndNeighbours(nodeId); }
	void MarkRoadsBetweenLevelsInArea(float x1, float x2, float y1, float y2, float z1, float z2) { PathFind_MarkRoadsBetweenLevelsInArea(x1, x2, y1, y2, z1, z2); }
	void PedMarkRoadsBetweenLevelsInArea(float x1, float x2, float y1, float y2, float z1, float z2) { PathFind_PedMarkRoadsBetweenLevelsInArea(x1, x2, y1, y2, z1, z2); }
	int32 FindNodeClosestToCoors(CVector coors, uint8 type, float distLimit, bool ignoreDisabled = false, bool ignoreBetweenLevels = false, bool ignoreSelected = false, bool bWaterPath = false)
	{ return PathFind_FindNodeClosestToCoorsEx(&coors, type, distLimit, ignoreDisabled, ignoreBetweenLevels, ignoreSelected, bWaterPath); }
	int32 FindNodeClosestToCoorsFavourDirection(CVector coors, uint8 type, float dirX, float dirY) { return PathFind_FindNodeClosestToCoorsFavourDirection(&coors, type, dirX, dirY); }
	void FindNodePairClosestToCoors(CVector coors, uint8 type, int* node1, int* node2, float* angle, float minDist, float maxDist, bool ignoreDisabled = false, bool ignoreBetweenLevels = false, bool bWaterPath = false)
	{ PathFind_FindNodePairClosestToCoors(&coors, type, node1, node2, angle, minDist, maxDist, ignoreDisabled, ignoreBetweenLevels, bWaterPath); }
	int32 FindNthNodeClosestToCoors(CVector coors, uint8 type, float distLimit, bool ignoreDisabled, bool ignoreBetweenLevels, int N, bool bWaterPath = false)
	{ return PathFind_FindNthNodeClosestToCoors(&coors, type, distLimit, ignoreDisabled, ignoreBetweenLevels, N, bWaterPath); }
	CVector FindNodeCoorsForScript(int32 id) { CVector out; PathFind_FindNodeCoorsForScript(id, &out); return out; }
	float FindNodeOrientationForCarPlacement(int32 nodeId) { return PathFind_FindNodeOrientationForCarPlacement(nodeId); }
	float FindNodeOrientationForCarPlacementFacingDestination(int32 nodeId, float x, float y, bool towards) { return PathFind_FindNodeOrientationForCarPlacementFacingDestination(nodeId, x, y, towards); }
	bool GenerateCarCreationCoors(float x, float y, float dirX, float dirY, float spawnDist, float angleLimit, bool forward, CVector *pPosition, int32 *pNode1, int32 *pNode2, float *pPositionBetweenNodes, bool ignoreDisabled = false)
	{ return PathFind_GenerateCarCreationCoors(x, y, dirX, dirY, spawnDist, angleLimit, forward, pPosition, pNode1, pNode2, pPositionBetweenNodes, ignoreDisabled); }
	bool GeneratePedCreationCoors(float x, float y, float minDist, float maxDist, float minDistOffScreen, float maxDistOffScreen, CVector *pPosition, int32 *pNode1, int32 *pNode2, float *pPositionBetweenNodes, CMatrix *camMatrix)
	{ return PathFind_GeneratePedCreationCoors(x, y, minDist, maxDist, minDistOffScreen, maxDistOffScreen, pPosition, pNode1, pNode2, pPositionBetweenNodes, camMatrix); }
	void FindNextNodeWandering(uint8 type, CVector coors, CPathNode **lastNode, CPathNode **nextNode, uint8 curDir, uint8 *nextDir)
	{ PathFind_FindNextNodeWandering(type, &coors, (CPathNodeData**)lastNode, (CPathNodeData**)nextNode, curDir, nextDir); }
	void DoPathSearch(uint8 type, CVector start, int32 startNodeId, CVector target, CPathNode **nodes, int16 *numNodes, int16 maxNumNodes, CVehicle *vehicle, float *dist, float distLimit, int32 forcedTargetNode)
	{ PathFind_DoPathSearch(type, &start, startNodeId, &target, (CPathNodeData**)nodes, numNodes, maxNumNodes, vehicle, dist, distLimit, forcedTargetNode); }
	bool TestCoorsCloseness(CVector target, uint8 type, CVector start) { return PathFind_TestCoorsCloseness(&target, type, &start); }
	void Save(uint8 *buf, uint32 *size) { PathFind_Save(buf, size); }
	void Load(uint8 *buf, uint32 size) { PathFind_Load(buf, size); }

	static CVector TakeWidthIntoAccountForWandering(CPathNode *nextNode, uint16 random) { CVector out; PathFind_TakeWidthIntoAccountForWandering(PN(nextNode), random, &out); return out; }
	static void TakeWidthIntoAccountForCoors(CPathNode *node1, CPathNode *node2, uint16 random, float *x, float *y) { PathFind_TakeWidthIntoAccountForCoors(PN(node1), PN(node2), random, x, y); }

	CPathNode *GetNode(int16 index) { return (CPathNode*)PathFind_GetNode(index); }
	int16 GetIndex(CPathNode *node) { return PathFind_GetIndex(PN(node)); }

	uint16 ConnectedNode(int id) { return m_connections[id] & 0x3FFF; }
	bool ConnectionCrossesRoad(int id) { return !!(m_connections[id] & 0x8000); }
	bool ConnectionHasTrafficLight(int id) { return !!(m_connections[id] & 0x4000); }
	void ConnectionSetTrafficLight(int id) { m_connections[id] |= 0x4000; }

	void DisplayPathData(void) { PathFind_DisplayPathData(); }
};
#undef PN

inline CPathNode *CPathNode::GetPrev(void) { return (CPathNode*)PathFind_GetNode(prevIndex); }
inline CPathNode *CPathNode::GetNext(void) { return (CPathNode*)PathFind_GetNode(nextIndex); }
inline void CPathNode::SetPrev(CPathNode *node) { prevIndex = PathFind_GetIndex(node); }
inline void CPathNode::SetNext(CPathNode *node) { nextIndex = PathFind_GetIndex(node); }

// The C views of the arrays rely on the C++ structs adding no data
static_assert(sizeof(CPathNode) == sizeof(CPathNodeData), "CPathNode must stay its plain data");
static_assert(sizeof(CCarPathLink) == sizeof(CCarPathLinkData), "CCarPathLink must stay its plain data");
#endif
//- rouz edit (Claude)

//+ rouz edit (Claude)
// C and C++ must agree on the layout of CPathFind (numbers from the 64-bit layout)
#include <stddef.h>
#define PATHFIND_LAYOUT_OK (sizeof(void*) != 8 || (sizeof(CPathFind) == 357272 && offsetof(CPathFind, m_numPathNodes) == 347000 && offsetof(CPathFind, m_searchNodes) == 347026))
#ifdef __cplusplus
static_assert(PATHFIND_LAYOUT_OK, "CPathFind layout differs between C and C++");
#else
_Static_assert(PATHFIND_LAYOUT_OK, "CPathFind layout differs between C and C++");
#endif
//- rouz edit (Claude)

//+ rouz edit (Claude)
#ifdef __cplusplus
extern "C" {
#endif
extern bool gbShowPedPaths;
extern bool gbShowCarPaths;
extern bool gbShowCarPathsLinks;
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
//- rouz edit (ChatGPT)
