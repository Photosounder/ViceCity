//+ rouz edit (Claude)
// Entity, path, world, corona and shadow access for the traffic lights, formerly TrafficLights.cpp
#include "common.h"
#include "TrafficLights_backend.h"
#include "Entity.h"
#include "VehicleData.h"
#include "Vehicle.h"
#include "AutoPilot.h"
#include "Camera.h"
#include "Coronas.h"
#include "PathFind.h"
#include "Shadows.h"
#include "World.h"
#include "VectorMath.h"

static TrafficLightVector
TrafficLights_Make(float x, float y, float z)
{
	TrafficLightVector result;

	result.x = x;
	result.y = y;
	result.z = z;
	return result;
}
static CVector
TrafficLights_ToNative(TrafficLightVector value)
{
	CVector result = { value.x, value.y, value.z };

	return result;
}
static const CMatrixData *
TrafficLights_Matrix(CEntity *entity)
{
	return &Entity_GetPlaceable(entity)->m_matrix;
}
static const CAutoPilot *
TrafficLights_AutoPilot(CVehicle *vehicle)
{
	return &Vehicle_GetData(vehicle)->AutoPilot;
}

float TrafficLights_BackendUpZ(CEntity *entity)
{
	return TrafficLights_Matrix(entity)->uz;
}
bool TrafficLights_BackendDamaged(CEntity *entity)
{
	return Entity_GetData(entity)->bRenderDamaged;
}
int32_t TrafficLights_BackendModel(CEntity *entity)
{
	return Entity_GetData(entity)->m_modelIndex;
}
TrafficLightVector TrafficLights_BackendTransform(CEntity *entity, TrafficLightVector point)
{
	// CMatrix * CVector on the entity matrix
	VectorMath3 v = { point.x, point.y, point.z };
	VectorMath3 r = VectorMath_MatrixTimesVector(TrafficLights_Matrix(entity)->f, v);

	return TrafficLights_Make(r.x, r.y, r.z);
}
TrafficLightVector TrafficLights_BackendCameraForward(void)
{
	CVector v;

	Camera_GetForward(&v);
	return TrafficLights_Make(v.x, v.y, v.z);
}
void TrafficLights_BackendShadow(uintptr_t id, TrafficLightVector position, uint8_t red, uint8_t green, uint8_t blue)
{
	CVector native = TrafficLights_ToNative(position);

	Shadows_StoreStaticShadow(id, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &native, 8.0f, 0.0f, 0.0f, -8.0f, 128, red, green, blue, 12.0f, 1.0f, 40.0f, false, 0.0f);
}
void TrafficLights_BackendCorona(uintptr_t id, uint8_t red, uint8_t green, uint8_t blue, TrafficLightVector position, float size)
{
	CVector native = TrafficLights_ToNative(position);

	Coronas_RegisterCoronaType(id, red, green, blue, 255, &native, size, 50.0f, CORONA_TYPE_STAR, CORONA_FLARE_NONE, CORONA_REFLECTION_ON, CORONA_LOSCHECK_OFF, CORONA_STREAK_OFF, 0.0f);
}
int32_t TrafficLights_BackendNumSectorsX(void)
{
	return NUMSECTORS_X;
}
int32_t TrafficLights_BackendNumSectorsY(void)
{
	return NUMSECTORS_Y;
}
TrafficLightList *TrafficLights_BackendSectorList(int32_t x, int32_t y)
{
	return &World_GetSector(x, y)->m_lists[ENTITYLIST_DUMMIES];
}
TrafficLightNode *TrafficLights_BackendFirst(TrafficLightList *list)
{
	return list->first;
}
TrafficLightNode *TrafficLights_BackendNext(TrafficLightNode *node)
{
	return node->next;
}
CEntity *TrafficLights_BackendNodeEntity(TrafficLightNode *node)
{
	return (CEntity *)node->item;
}
int32_t TrafficLights_BackendCarNodeCount(void)
{
	return ThePaths.m_numCarPathNodes;
}
int32_t TrafficLights_BackendNodeCount(void)
{
	return ThePaths.m_numPathNodes;
}
TrafficLightVector TrafficLights_BackendPathPosition(int32_t index)
{
	// CPathNode::GetPosition: coordinates stored in eighths
	const CPathNodeData *node = &ThePaths.m_pathNodes[index];

	return TrafficLights_Make(node->x / 8.0f, node->y / 8.0f, node->z / 8.0f);
}
int32_t TrafficLights_BackendNumLinks(int32_t index)
{
	return ThePaths.m_pathNodes[index].numLinks;
}
int32_t TrafficLights_BackendFirstLink(int32_t index)
{
	return ThePaths.m_pathNodes[index].firstLink;
}
int32_t TrafficLights_BackendConnectedNode(int32_t index)
{
	// CPathFind::ConnectedNode: the low 14 bits of the connection
	return ThePaths.m_connections[index] & 0x3FFF;
}
int32_t TrafficLights_BackendCarConnection(int32_t index)
{
	return ThePaths.m_carPathConnections[index];
}
uint8_t TrafficLights_BackendLightType(int32_t index)
{
	return ThePaths.m_carPathLinks[index].trafficLightType;
}
void TrafficLights_BackendSetLightType(int32_t index, int32_t type)
{
	ThePaths.m_carPathLinks[index].trafficLightType = type;
}
bool TrafficLights_BackendLightDirection(int32_t index)
{
	return ThePaths.m_carPathLinks[index].trafficLightDirection;
}
void TrafficLights_BackendSetLightDirection(int32_t index, bool direction)
{
	ThePaths.m_carPathLinks[index].trafficLightDirection = direction;
}
int32_t TrafficLights_BackendLinkNode(int32_t index)
{
	return ThePaths.m_carPathLinks[index].pathNodeIndex;
}
bool TrafficLights_BackendCrossesRoad(int32_t index)
{
	// CPathFind::ConnectionCrossesRoad: the top bit of the connection
	return !!(ThePaths.m_connections[index] & 0x8000);
}
void TrafficLights_BackendSetConnectionLight(int32_t index)
{
	// CPathFind::ConnectionSetTrafficLight: the traffic-light bit of the connection
	ThePaths.m_connections[index] |= 0x4000;
}
bool TrafficLights_BackendBridgeLight(int32_t index)
{
	return ThePaths.m_carPathLinks[index].bBridgeLights;
}
TrafficLightVector TrafficLights_BackendLinkPosition(int32_t index)
{
	// CCarPathLink::GetPosition: coordinates stored in eighths
	const CCarPathLinkData *link = &ThePaths.m_carPathLinks[index];

	return TrafficLights_Make(link->x / 8.0f, link->y / 8.0f, 0.0f);
}
TrafficLightVector TrafficLights_BackendLinkDirection(int32_t index)
{
	// CCarPathLink::GetDirection: direction stored in hundredths
	const CCarPathLinkData *link = &ThePaths.m_carPathLinks[index];

	return TrafficLights_Make(link->dirX / 100.0f, link->dirY / 100.0f, 0.0f);
}
TrafficLightVector TrafficLights_BackendVehiclePosition(CVehicle *vehicle)
{
	const CMatrixData *m = TrafficLights_Matrix(Vehicle_AsEntity(vehicle));

	return TrafficLights_Make(m->px, m->py, 0.0f);
}
int32_t TrafficLights_BackendVehicleStatus(CVehicle *vehicle)
{
	return Entity_GetData(Vehicle_AsEntity(vehicle))->m_status;
}
TrafficLightVector TrafficLights_BackendUp(CEntity *entity)
{
	const CMatrixData *m = TrafficLights_Matrix(entity);

	return TrafficLights_Make(m->ux, m->uy, m->uz);
}
TrafficLightVector TrafficLights_BackendRight(CEntity *entity)
{
	const CMatrixData *m = TrafficLights_Matrix(entity);

	return TrafficLights_Make(m->rx, m->ry, m->rz);
}
TrafficLightVector TrafficLights_BackendForward(CEntity *entity)
{
	const CMatrixData *m = TrafficLights_Matrix(entity);

	return TrafficLights_Make(m->fx, m->fy, m->fz);
}
float TrafficLights_BackendForwardX(CEntity *entity)
{
	return TrafficLights_Matrix(entity)->fx;
}
float TrafficLights_BackendForwardY(CEntity *entity)
{
	return TrafficLights_Matrix(entity)->fy;
}
float TrafficLights_BackendPositionX(CEntity *entity)
{
	return TrafficLights_Matrix(entity)->px;
}
float TrafficLights_BackendPositionY(CEntity *entity)
{
	return TrafficLights_Matrix(entity)->py;
}
float TrafficLights_BackendPathX(int32_t index)
{
	return ThePaths.m_pathNodes[index].x / 8.0f;
}
float TrafficLights_BackendPathY(int32_t index)
{
	return ThePaths.m_pathNodes[index].y / 8.0f;
}
int32_t TrafficLights_BackendNextPathNodeInfo(CVehicle *vehicle)
{
	return TrafficLights_AutoPilot(vehicle)->m_nNextPathNodeInfo;
}
int32_t TrafficLights_BackendCurrentPathNodeInfo(CVehicle *vehicle)
{
	return TrafficLights_AutoPilot(vehicle)->m_nCurrentPathNodeInfo;
}
int32_t TrafficLights_BackendPreviousPathNodeInfo(CVehicle *vehicle)
{
	return TrafficLights_AutoPilot(vehicle)->m_nPreviousPathNodeInfo;
}
int32_t TrafficLights_BackendNextRouteNode(CVehicle *vehicle)
{
	return TrafficLights_AutoPilot(vehicle)->m_nNextRouteNode;
}
int32_t TrafficLights_BackendCurrentRouteNode(CVehicle *vehicle)
{
	return TrafficLights_AutoPilot(vehicle)->m_nCurrentRouteNode;
}
int32_t TrafficLights_BackendPrevRouteNode(CVehicle *vehicle)
{
	return TrafficLights_AutoPilot(vehicle)->m_nPrevRouteNode;
}
int32_t TrafficLights_BackendNextDirection(CVehicle *vehicle)
{
	return TrafficLights_AutoPilot(vehicle)->m_nNextDirection;
}
int32_t TrafficLights_BackendCurrentDirection(CVehicle *vehicle)
{
	return TrafficLights_AutoPilot(vehicle)->m_nCurrentDirection;
}
int32_t TrafficLights_BackendPreviousDirection(CVehicle *vehicle)
{
	return TrafficLights_AutoPilot(vehicle)->m_nPreviousDirection;
}
//- rouz edit (Claude)
