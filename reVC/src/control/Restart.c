//+ rouz edit (Claude)
// Native position and path node access for the restart points, formerly Restart.cpp
#include "common.h"
#include "Restart_backend.h"
#include "PathFind.h"

RestartPoint Restart_BackendPosition(const RestartPosition *position)
{
	// Read the original still-live native position
	RestartPoint result = { position->x, position->y, position->z };
	return result;
}
void Restart_BackendSetPosition(RestartPosition *position, RestartPoint value)
{
	// Assign the native output object coordinate by coordinate
	position->x = value.x;
	position->y = value.y;
	position->z = value.z;
}
RestartPoint Restart_BackendClosestNode(const RestartPosition *position)
{
	// Preserve the native path search and the selected node's fixed-point conversion, as CPathNode::GetPosition
	const CPathNodeData *node = &PathFind_GetPathNodes()[PathFind_FindNodeClosestToCoors(position, PATH_PED, 999999.9f)];
	RestartPoint point = { node->x / 8.0f, node->y / 8.0f, node->z / 8.0f };
	return point;
}
//- rouz edit (Claude)
