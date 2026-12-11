//+ rouz edit (Claude)
// Path link lookups for the autopilot, formerly AutoPilot.cpp, now reading the plain link data
#include "common.h"
#include "AutoPilot_backend.h"
#include "PathFind.h"

CCarPathLink *AutoPilot_BackendLink(uint32_t index)
{
	// Address of the original link in the path finder's array
	return (CCarPathLink *)&PathFind_GetCarPathLinks()[index];
}
float AutoPilot_BackendX(CCarPathLink *link)
{
	// Fixed-point link position, as CCarPathLink::GetX
	return ((const CCarPathLinkData *)link)->x / 8.0f;
}
float AutoPilot_BackendY(CCarPathLink *link)
{
	// Fixed-point link position, as CCarPathLink::GetY
	return ((const CCarPathLinkData *)link)->y / 8.0f;
}
float AutoPilot_BackendDirX(CCarPathLink *link)
{
	// Fixed-point link direction, as CCarPathLink::GetDirX
	return ((const CCarPathLinkData *)link)->dirX / 100.0f;
}
float AutoPilot_BackendDirY(CCarPathLink *link)
{
	// Fixed-point link direction, as CCarPathLink::GetDirY
	return ((const CCarPathLinkData *)link)->dirY / 100.0f;
}
//- rouz edit (Claude)
