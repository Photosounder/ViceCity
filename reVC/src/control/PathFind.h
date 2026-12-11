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
#ifdef __cplusplus
}
// Members that C cannot declare yet (references, default arguments, overloads, C++ class values), with C++ linkage
void PedPath_AddBlockade(CEntity *pEntity, CPedPathNode(*pathNodes)[40], CVector *pPosition);
void PedPath_AddBlockadeSectorList(CPtrList& list, CPedPathNode(*pathNodes)[40], CVector *pPosition);
void PedPath_AddBuildingBlockade(CEntity*, CPedPathNode(*)[40], CVector*);
void PedPath_AddBuildingBlockadeSectorList(CPtrList&, CPedPathNode(*)[40], CVector*);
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

	void CheckIntegrity(void);
	void SwapConnectionsToBeRightWayRound(void);
};
#endif // rouz edit (Claude)
extern CPathInfoForObject *InfoForTileCars;
extern CPathInfoForObject *InfoForTilePeds;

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

#ifdef __cplusplus // rouz edit (Claude)
class CPathFind
{
public:
	CPATHFIND_FIELDS // rouz edit (Claude)

	void Init(void);
	void AllocatePathFindInfoMem(int16 numPathGroups);
	void RegisterMapObject(CTreadable *mapObject);
	void StoreNodeInfoPed(int16 id, int16 node, int8 type, int8 next, int16 x, int16 y, int16 z, float width, bool crossing, uint8 spawnRate);
	void StoreNodeInfoCar(int16 id, int16 node, int8 type, int8 next, int16 x, int16 y, int16 z, float width, int8 numLeft, int8 numRight,
		bool disabled, bool betweenLevels, uint8 speedLimit, bool roadBlock, bool waterPath, uint8 spawnRate);
	void StoreDetachedNodeInfoPed(int32 node, int8 type, int32 next, float x, float y, float z, float width, bool crossing,
		bool disabled, bool betweenLevels, uint8 spawnRate);
	void StoreDetachedNodeInfoCar(int32 node, int8 type, int32 next, float x, float y, float z, float width, int8 numLeft, int8 numRight,
		bool disabled, bool betweenLevels, uint8 speedLimit, bool roadBlock, bool waterPath, uint8 spawnRate, bool unk);
	void CalcNodeCoors(float x, float y, float z, int32 id, CVector *out);
	bool LoadPathFindData(void);
	void PreparePathData(void);
	void CountFloodFillGroups(uint8 type);
	void PreparePathDataForType(uint8 type, CTempNode *tempnodes, CPathInfoForObject *objectpathinfo,
		float maxdist, CPathInfoForObject *detachednodes, int32 numDetached);

	bool IsPathObject(int id) { return id < PATHNODESIZE && (InfoForTileCars[id*12].type != 0 || InfoForTilePeds[id*12].type != 0); }

	float CalcRoadDensity(float x, float y);
	bool TestForPedTrafficLight(CPathNode *n1, CPathNode *n2);
	bool TestCrossesRoad(CPathNode *n1, CPathNode *n2);
	void AddNodeToList(CPathNode *node, int32 listId);
	void RemoveNodeFromList(CPathNode *node);
	void RemoveBadStartNode(CVector pos, CPathNode **nodes, int16 *n);
	void SetLinksBridgeLights(float, float, float, float, bool);
	void SwitchOffNodeAndNeighbours(int32 nodeId, bool disable);
	void SwitchRoadsOffInArea(float x1, float x2, float y1, float y2, float z1, float z2, bool disable);
	void SwitchPedRoadsOffInArea(float x1, float x2, float y1, float y2, float z1, float z2, bool disable);
	void SwitchRoadsInAngledArea(float x1, float y1, float z1, float x2, float y2, float z2, float length, uint8 type, uint8 enable);
	void MarkRoadsBetweenLevelsNodeAndNeighbours(int32 nodeId);
	void MarkRoadsBetweenLevelsInArea(float x1, float x2, float y1, float y2, float z1, float z2);
	void PedMarkRoadsBetweenLevelsInArea(float x1, float x2, float y1, float y2, float z1, float z2);
	int32 FindNodeClosestToCoors(CVector coors, uint8 type, float distLimit, bool ignoreDisabled = false, bool ignoreBetweenLevels = false, bool ignoreSelected = false, bool bWaterPath = false);
	int32 FindNodeClosestToCoorsFavourDirection(CVector coors, uint8 type, float dirX, float dirY);
	void FindNodePairClosestToCoors(CVector coors, uint8 type, int* node1, int* node2, float* angle, float minDist, float maxDist, bool ignoreDisabled = false, bool ignoreBetweenLevels = false, bool bWaterPath = false);
	int32 FindNthNodeClosestToCoors(CVector coors, uint8 type, float distLimit, bool ignoreDisabled, bool ignoreBetweenLevels, int N, bool bWaterPath = false);
	CVector FindNodeCoorsForScript(int32 id);
	float FindNodeOrientationForCarPlacement(int32 nodeId);
	float FindNodeOrientationForCarPlacementFacingDestination(int32 nodeId, float x, float y, bool towards);
	bool GenerateCarCreationCoors(float x, float y, float dirX, float dirY, float spawnDist, float angleLimit, bool forward, CVector *pPosition, int32 *pNode1, int32 *pNode2, float *pPositionBetweenNodes, bool ignoreDisabled = false);
	bool GeneratePedCreationCoors(float x, float y, float minDist, float maxDist, float minDistOffScreen, float maxDistOffScreen, CVector *pPosition, int32 *pNode1, int32 *pNode2, float *pPositionBetweenNodes, CMatrix *camMatrix);
	void FindNextNodeWandering(uint8, CVector, CPathNode**, CPathNode**, uint8, uint8*);
	void DoPathSearch(uint8 type, CVector start, int32 startNodeId, CVector target, CPathNode **nodes, int16 *numNodes, int16 maxNumNodes, CVehicle *vehicle, float *dist, float distLimit, int32 forcedTargetNode);
	bool TestCoorsCloseness(CVector target, uint8 type, CVector start);
	void Save(uint8 *buf, uint32 *size);
	void Load(uint8 *buf, uint32 size);

	static CVector TakeWidthIntoAccountForWandering(CPathNode*, uint16);
	static void TakeWidthIntoAccountForCoors(CPathNode*, CPathNode*, uint16, float*, float*);

	CPathNode *GetNode(int16 index);
	int16 GetIndex(CPathNode *node);

	uint16 ConnectedNode(int id) { return m_connections[id] & 0x3FFF; }
	bool ConnectionCrossesRoad(int id) { return !!(m_connections[id] & 0x8000); }
	bool ConnectionHasTrafficLight(int id) { return !!(m_connections[id] & 0x4000); }
	void ConnectionSetTrafficLight(int id) { m_connections[id] |= 0x4000; }

	void DisplayPathData(void);

	// Following methods are present on mobile but are unused. TODO: implement them
	void SavePathFindData(void);
	void ComputeRoute(uint8, const CVector&, const CVector&, CRoute*); // rouz edit (ChatGPT)
	void RecordNodesClosestToCoors(CVector, uint8, int, CPathNode**, float, bool, bool, bool);
	void RecordNodesInCircle(const CVector&, float, uint8, int, CPathNode**, bool, bool, bool, bool);
	void ArrangeOneNodeList(CPathInfoForObject*, int16);
	void ArrangeNodes(int16);
	void RegisterMarker(CVector*);
	void Shutdown(void);
};
#endif // rouz edit (Claude)

//+ rouz edit (Claude)
// The single path finder, with C linkage so C can read its data
#ifdef __cplusplus
extern "C" {
#endif
extern CPathFind ThePaths;
#ifdef __cplusplus
}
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
//- rouz edit (Claude)
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude)
inline CPathNode *CPathNode::GetPrev(void) { return ThePaths.GetNode(prevIndex); }
inline CPathNode *CPathNode::GetNext(void) { return ThePaths.GetNode(nextIndex); }
inline void CPathNode::SetPrev(CPathNode *node) { prevIndex = ThePaths.GetIndex(node); }
inline void CPathNode::SetNext(CPathNode *node) { nextIndex = ThePaths.GetIndex(node); }
#endif // rouz edit (Claude)

extern bool gbShowPedPaths;
extern bool gbShowCarPaths;
extern bool gbShowCarPathsLinks;
//- rouz edit (ChatGPT)
