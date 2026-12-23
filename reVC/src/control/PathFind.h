//+ rouz edit (ChatGPT)
#pragma once
typedef union CConnectionFlags CConnectionFlags;
typedef struct CTreadable CTreadable;
typedef struct CPathInfoForObject CPathInfoForObject;
typedef struct CTempNode CTempNode;
typedef struct CTempNodeExternal CTempNodeExternal;
#include "PathNodeData.h"

#include "Treadable.h"

typedef struct CVehicle CVehicle; // rouz edit (Claude)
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
typedef struct CPedPathNode CPedPathNode;
typedef struct CPtrList CPtrList;
bool PedPath_CalcPedRoute(int8 pathType, CVector position, CVector destination, CVector *pointPoses, int16 *pointsFound, int16 maxPoints);
void PedPath_AddNodeToPathList(CPedPathNode *pNodeToAdd, int16 id, CPedPathNode *pNodeList);
void PedPath_RemoveNodeFromList(CPedPathNode *pNode);
void PedPath_AddNodeToList(CPedPathNode *pNode, int16 index, CPedPathNode *pList);
void PedPath_AddBlockade(CEntity *pEntity, CPedPathNode(*pathNodes)[40], CVector *pPosition);
void PedPath_AddBlockadeSectorList(CPtrList *list, CPedPathNode(*pathNodes)[40], CVector *pPosition);
//- rouz edit (Claude)

union CConnectionFlags
{
	uint8 flags;
	struct {
		uint8 bCrossesRoad : 1;
		uint8 bTrafficLight : 1;
	};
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
};
//+ rouz edit (Claude)
extern CPathInfoForObject *InfoForTileCars;
extern CPathInfoForObject *InfoForTilePeds;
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
#define PATHFIND_NODE CPathNodeData
#define PATHFIND_LINK CCarPathLinkData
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

typedef struct CPathFind {
	CPATHFIND_FIELDS
} CPathFind;
//- rouz edit (Claude)

//+ rouz edit (Claude)
// The single path finder, with C linkage so C can read its data
extern CPathFind ThePaths;
//- rouz edit (Claude)

//+ rouz edit (Claude)
// C entry points into ThePaths: the node and car link arrays as their plain data, and the closest-node search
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
//- rouz edit (Claude)

//+ rouz edit (Claude)
// The C++ view of ThePaths: its data and inline forwarders to the C functions
//- rouz edit (Claude)

//+ rouz edit (Claude)
// C and C++ must agree on the layout of CPathFind (numbers from the 64-bit layout)
#include <stddef.h>
#define PATHFIND_LAYOUT_OK (sizeof(void*) != 8 || (sizeof(CPathFind) == 357272 && offsetof(CPathFind, m_numPathNodes) == 347000 && offsetof(CPathFind, m_searchNodes) == 347026))
_Static_assert(PATHFIND_LAYOUT_OK, "CPathFind layout differs between C and C++");
//- rouz edit (Claude)

//+ rouz edit (Claude)
extern bool gbShowPedPaths;
extern bool gbShowCarPaths;
extern bool gbShowCarPathsLinks;
//- rouz edit (Claude)
//- rouz edit (ChatGPT)
