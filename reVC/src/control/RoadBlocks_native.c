//+ rouz edit (Claude)
// Path, world, ped, vehicle, object and matrix operations for the roadblocks, formerly RoadBlocks.cpp
#include "common.h"
#include "RoadBlocks_backend.h"
#include "PathFind.h"
#include "StreamingData.h"
#include "World.h"
#include "Entity.h"
#include "EntityLogic.h"
#include "PedData.h"
#include "Ped.h"
#include "CopPed.h"
#include "PlayerPed.h"
#include "PlayerInfo.h"
#include "VehicleData.h"
#include "Vehicle.h"
#include "Automobile.h"
#include "ObjectState.h"
#include "Object.h"
#include "CarCtrl.h"
#include "VisibilityPlugins.h"
#include "ColModel.h"
#include "Pools.h"
#include "MatrixMath.h"
#include "VectorMath.h"

static RoadBlockVector
RoadBlocks_Vec(float x, float y, float z)
{
	RoadBlockVector result = { x, y, z };

	return result;
}
static CPathNodeData *
RoadBlocks_NodeData(CPathNode *node)
{
	return (CPathNodeData *)node;
}
static CCarPathLinkData *
RoadBlocks_LinkData(CCarPathLink *link)
{
	return (CCarPathLinkData *)link;
}
static CPed *
RoadBlocks_CopPed(CCopPed *cop)
{
	return CopPed_AsPed(cop);
}
static CEntity *
RoadBlocks_CopEntity(CCopPed *cop)
{
	return Ped_AsEntity(CopPed_AsPed(cop));
}
static CPedData *
RoadBlocks_CopData(CCopPed *cop)
{
	return Ped_GetData(CopPed_AsPed(cop));
}
static CEntity *
RoadBlocks_CarEntity(CAutomobile *car)
{
	return Vehicle_AsEntity(Automobile_AsVehicle(car));
}
static CVehicleData *
RoadBlocks_CarData(CAutomobile *car)
{
	return Vehicle_GetData(Automobile_AsVehicle(car));
}
static CMatrix *
RoadBlocks_CarMatrix(CAutomobile *car)
{
	return (CMatrix *)&Entity_GetPlaceable(RoadBlocks_CarEntity(car))->m_matrix;
}

int32_t RoadBlocks_BackendNumCarNodes(void)
{
	return ThePaths.m_numCarPathNodes;
}
CPathNode *RoadBlocks_BackendNode(int32_t node)
{
	return (CPathNode *)&ThePaths.m_pathNodes[node];
}
bool RoadBlocks_BackendNodeUse(CPathNode *node)
{
	return RoadBlocks_NodeData(node)->bUseInRoadBlock;
}
uint8_t RoadBlocks_BackendNodeLinks(CPathNode *node)
{
	return RoadBlocks_NodeData(node)->numLinks;
}
int16_t RoadBlocks_BackendNodeFirstLink(CPathNode *node)
{
	return RoadBlocks_NodeData(node)->firstLink;
}
bool RoadBlocks_BackendNodeDivider(CPathNode *node)
{
	// CPathNode::HasDivider
	return RoadBlocks_NodeData(node)->width != 0;
}
float RoadBlocks_BackendNodeDividerWidth(CPathNode *node)
{
	// CPathNode::GetDividerWidth
	return RoadBlocks_NodeData(node)->width/(2*8.0f);
}
RoadBlockVector RoadBlocks_BackendNodePosition(CPathNode *node)
{
	// CPathNode::GetPosition
	const CPathNodeData *data = RoadBlocks_NodeData(node);

	return RoadBlocks_Vec(data->x/8.0f, data->y/8.0f, data->z/8.0f);
}
int32_t RoadBlocks_BackendConnection(int32_t link)
{
	return ThePaths.m_carPathConnections[link];
}
CCarPathLink *RoadBlocks_BackendLink(int32_t link)
{
	return (CCarPathLink *)&ThePaths.m_carPathLinks[link];
}
int8_t RoadBlocks_BackendLinkLeft(CCarPathLink *link)
{
	return RoadBlocks_LinkData(link)->numLeftLanes;
}
int8_t RoadBlocks_BackendLinkRight(CCarPathLink *link)
{
	return RoadBlocks_LinkData(link)->numRightLanes;
}
float RoadBlocks_BackendLinkX(CCarPathLink *link)
{
	return RoadBlocks_LinkData(link)->x/8.0f;
}
float RoadBlocks_BackendLinkY(CCarPathLink *link)
{
	return RoadBlocks_LinkData(link)->y/8.0f;
}
RoadBlockVector RoadBlocks_BackendPlayerCoors(void)
{
	CVector coors;

	PlayerInfo_GetPlayerCoors(&coors);

	return RoadBlocks_Vec(coors.x, coors.y, coors.z);
}
CVehicle *RoadBlocks_BackendPlayerVehicle(void)
{
	return FindPlayerVehicle();
}
CEntity *RoadBlocks_BackendVehicleEntity(CVehicle *vehicle)
{
	return Vehicle_AsEntity(vehicle);
}
CEntity *RoadBlocks_BackendPlayerEntity(void)
{
	return Ped_AsEntity(PlayerPed_AsPed(FindPlayerPed()));
}
CWanted *RoadBlocks_BackendWanted(void)
{
	return PlayerPed_GetWanted(FindPlayerPed());
}
uint8_t RoadBlocks_BackendDensity(void)
{
	return PlayerPed_GetWanted(FindPlayerPed())->m_RoadblockDensity;
}
bool RoadBlocks_BackendModelLoaded(int32_t model)
{
	return Streaming_HasModelLoaded(model);
}
void RoadBlocks_BackendRequestModel(int32_t model, int32_t flags)
{
	Streaming_RequestModel(model, flags);
}
float RoadBlocks_BackendColRadius(CColModel *model)
{
	return model->boundingSphere.radius;
}
float RoadBlocks_BackendColMinZ(CColModel *model)
{
	return model->boundingBox.min.z;
}
float RoadBlocks_BackendVehicleRadius(CVehicle *vehicle)
{
	return Entity_GetBoundRadius(Entity_GetData(Vehicle_AsEntity(vehicle)));
}
int32_t RoadBlocks_BackendVehicleModel(CVehicle *vehicle)
{
	return Entity_GetData(Vehicle_AsEntity(vehicle))->m_modelIndex;
}
CPool *RoadBlocks_BackendPedPool(void)
{
	return CPools_GetPedPool();
}
CPool *RoadBlocks_BackendVehiclePool(void)
{
	return CPools_GetVehiclePool();
}
CPool *RoadBlocks_BackendObjectPool(void)
{
	return CPools_GetObjectPool();
}
CCopPed *RoadBlocks_BackendConstructCop(CCopPed *cop, int32_t type)
{
	CopPed_Construct(cop, type);
	return cop;
}
CAutomobile *RoadBlocks_BackendConstructCar(CAutomobile *car, int32_t model, int32_t createdBy)
{
	Automobile_Construct(car, model, createdBy);
	return car;
}
void RoadBlocks_BackendConstructObject(CObject *object, int32_t model, bool create)
{
	Object_Construct(object, model, create);
}
void RoadBlocks_BackendDestroyCar(CAutomobile *car)
{
	Automobile_Destruct(car);
}
void RoadBlocks_BackendDestroyObject(CObject *object)
{
	Object_Destruct(object);
}
void RoadBlocks_BackendCopWeapon(CCopPed *cop, int32_t weapon)
{
	Ped_SetCurrentWeaponType(RoadBlocks_CopPed(cop), weapon);
}
void RoadBlocks_BackendCopPosition(CCopPed *cop, RoadBlockVector point)
{
	// CPlaceable::SetPosition
	CPlaceableData *placeable = Entity_GetPlaceable(RoadBlocks_CopEntity(cop));

	placeable->m_matrix.px = point.x;
	placeable->m_matrix.py = point.y;
	placeable->m_matrix.pz = point.z;
}
void RoadBlocks_BackendCopOrientation(CCopPed *cop, float x, float y, float z)
{
	Placeable_SetOrientation(Entity_GetPlaceable(RoadBlocks_CopEntity(cop)), x, y, z);
}
void RoadBlocks_BackendCopIdle(CCopPed *cop)
{
	Ped_SetIdle(RoadBlocks_CopEntity(cop));
}
void RoadBlocks_BackendCopDisabled(CCopPed *cop, bool value)
{
	CopPed_SetDisabled(cop, value);
}
void RoadBlocks_BackendCopStay(CCopPed *cop, bool value)
{
	RoadBlocks_CopData(cop)->bKindaStayInSamePlace = value;
}
void RoadBlocks_BackendCopNoDuck(CCopPed *cop, bool value)
{
	RoadBlocks_CopData(cop)->bNotAllowedToDuck = value;
}
void RoadBlocks_BackendCopCrouch(CCopPed *cop, bool value)
{
	RoadBlocks_CopData(cop)->bCrouchWhenShooting = value;
}
void RoadBlocks_BackendCopCull(CCopPed *cop, bool value)
{
	RoadBlocks_CopData(cop)->bCullExtraFarAway = value;
}
uint32_t *RoadBlocks_BackendCopRange(CCopPed *cop)
{
	return &RoadBlocks_CopData(cop)->m_nExtendedRangeTimer;
}
CVehicle **RoadBlocks_BackendCopRoadVehicle(CCopPed *cop)
{
	return CopPed_GetRoadblockVehPtr(cop);
}
CVehicle **RoadBlocks_BackendCopVehicle(CCopPed *cop)
{
	return &RoadBlocks_CopData(cop)->m_pMyVehicle;
}
void RoadBlocks_BackendCopRoadReference(CCopPed *cop)
{
	CVehicle **slot = CopPed_GetRoadblockVehPtr(cop);

	Entity_RegisterReference(Vehicle_AsEntity(*slot), (CEntity **)slot);
}
void RoadBlocks_BackendCopVehicleReference(CVehicle *vehicle, CCopPed *cop)
{
	Entity_RegisterReference(Vehicle_AsEntity(vehicle), (CEntity **)&RoadBlocks_CopData(cop)->m_pMyVehicle);
}
void RoadBlocks_BackendCopLockOn(CCopPed *cop, CEntity *target)
{
	Ped_SetWeaponLockOnTarget(RoadBlocks_CopPed(cop), target);
}
void RoadBlocks_BackendCopAttack(CCopPed *cop, CEntity *target)
{
	Ped_SetAttack(RoadBlocks_CopPed(cop), target);
}
void RoadBlocks_BackendCopAlpha(CCopPed *entity, int32_t alpha)
{
	VisibilityPlugins_SetClumpAlpha(Entity_GetData(RoadBlocks_CopEntity(entity))->m_rwObject, alpha);
}
void RoadBlocks_BackendAddCop(CCopPed *entity)
{
	World_Add(RoadBlocks_CopEntity(entity));
}
void RoadBlocks_BackendVehicleAlpha(CAutomobile *entity, int32_t alpha)
{
	VisibilityPlugins_SetClumpAlpha(Entity_GetData(RoadBlocks_CarEntity(entity))->m_rwObject, alpha);
}
void RoadBlocks_BackendAddVehicle(CAutomobile *entity)
{
	World_Add(RoadBlocks_CarEntity(entity));
}
void RoadBlocks_BackendColliding(RoadBlockVector point, float radius, int16_t *count)
{
	CVector position = { point.x, point.y, point.z };

	World_FindObjectsKindaCollidingP(&position, radius, 0, count, 2, NULL, false, true, true, false, false);
}
float RoadBlocks_BackendGroundZ(float x, float y, float z, bool *found)
{
	return World_FindGroundZFor3DCoord(x, y, z, found);
}
void RoadBlocks_BackendCarStatus(CAutomobile *car, int32_t status)
{
	Entity_GetData(RoadBlocks_CarEntity(car))->m_status = status;
}
void RoadBlocks_BackendCarMatrix(CAutomobile *car, CMatrix *matrix)
{
	Entity_SetMatrix(RoadBlocks_CarEntity(car), matrix);
}
void RoadBlocks_BackendCarOnRoad(CAutomobile *car)
{
	Automobile_PlaceOnRoadProperly((CVehicle*)car); // rouz edit (Claude)
}
void RoadBlocks_BackendCarStatic(CAutomobile *car, bool value)
{
	Entity_GetData(RoadBlocks_CarEntity(car))->bIsStatic = value;
}
void RoadBlocks_BackendCarUpdateRW(CAutomobile *car)
{
	Entity_UpdateMatrixRW(RoadBlocks_CarEntity(car));
}
void RoadBlocks_BackendCarLock(CAutomobile *car, int32_t value)
{
	RoadBlocks_CarData(car)->m_nDoorLock = value;
}
void RoadBlocks_BackendCarJoinRoad(CAutomobile *car)
{
	CarCtrl_JoinCarWithRoadSystem(Automobile_AsVehicle(car));
}
void RoadBlocks_BackendCarLocked(CAutomobile *car, bool value)
{
	RoadBlocks_CarData(car)->bIsLocked = value;
}
void RoadBlocks_BackendCarExtended(CAutomobile *car, bool value)
{
	RoadBlocks_CarData(car)->bExtendedRange = value;
}
void RoadBlocks_BackendCarSiren(CAutomobile *car, bool value)
{
	RoadBlocks_CarData(car)->m_bSirenOrAlarm = value;
}
void RoadBlocks_BackendCarCreatePeds(CAutomobile *car, bool value)
{
	RoadBlocks_CarData(car)->bCreateRoadBlockPeds = value;
}
uint8_t *RoadBlocks_BackendCarMission(CAutomobile *car)
{
	return &RoadBlocks_CarData(car)->AutoPilot.m_nCarMission;
}
uint8_t *RoadBlocks_BackendCarTempAction(CAutomobile *car)
{
	return &RoadBlocks_CarData(car)->AutoPilot.m_nTempAction;
}
int8_t *RoadBlocks_BackendCarNextLane(CAutomobile *car)
{
	return &RoadBlocks_CarData(car)->AutoPilot.m_nNextLane;
}
int8_t *RoadBlocks_BackendCarCurrentLane(CAutomobile *car)
{
	return &RoadBlocks_CarData(car)->AutoPilot.m_nCurrentLane;
}
uint8_t *RoadBlocks_BackendCarCruiseSpeed(CAutomobile *car)
{
	return &RoadBlocks_CarData(car)->AutoPilot.m_nCruiseSpeed;
}
float *RoadBlocks_BackendCarMaxSpeed(CAutomobile *car)
{
	return &RoadBlocks_CarData(car)->AutoPilot.m_fMaxTrafficSpeed;
}
uint8_t *RoadBlocks_BackendCarRoadblockType(CAutomobile *car)
{
	return &RoadBlocks_CarData(car)->m_nRoadblockType;
}
uint32_t *RoadBlocks_BackendCarRange(CAutomobile *car)
{
	return &RoadBlocks_CarData(car)->m_nSetPieceExtendedRangeTime;
}
bool RoadBlocks_BackendCarUsesSiren(CAutomobile *car)
{
	return Vehicle_UsesSiren(Automobile_AsVehicle(car));
}
float RoadBlocks_BackendCarUpZ(CAutomobile *car)
{
	return RoadBlocks_CarMatrix(car)->uz;
}
int8_t RoadBlocks_BackendObjectCreated(CObject *object)
{
	return Object_GetState(object)->ObjectCreatedBy;
}
RoadBlockVector RoadBlocks_BackendCarRight(CAutomobile *car)
{
	const CMatrix *matrix = RoadBlocks_CarMatrix(car);

	return RoadBlocks_Vec(matrix->rx, matrix->ry, matrix->rz);
}
RoadBlockVector RoadBlocks_BackendCarPosition(CAutomobile *car)
{
	const CMatrix *matrix = RoadBlocks_CarMatrix(car);

	return RoadBlocks_Vec(matrix->px, matrix->py, matrix->pz);
}
void RoadBlocks_BackendRemoveObject(CObject *object)
{
	World_Remove(Object_AsEntity(object));
}
void RoadBlocks_BackendObjectMatrix(CObject *object, CMatrix *matrix)
{
	Entity_SetMatrix(Object_AsEntity(object), matrix);
}
void RoadBlocks_BackendObjectCreatedSet(CObject *object, int8_t value)
{
	Object_GetState(object)->ObjectCreatedBy = value;
}
uint32_t *RoadBlocks_BackendObjectLife(CObject *object)
{
	return &Object_GetState(object)->m_nEndOfLifeTime;
}
void RoadBlocks_BackendAddObject(CObject *object)
{
	World_Add(Object_AsEntity(object));
}
CMatrix *RoadBlocks_BackendMatrixConstruct(RoadBlockMatrixStorage *storage)
{
	// CMatrix::CMatrix(void): no RenderWare matrix attached
	CMatrix *matrix = (CMatrix *)storage;

	matrix->m_attachment = NULL;
	matrix->m_hasRwMatrix = false;
	return matrix;
}
void RoadBlocks_BackendMatrixDestroy(CMatrix *matrix)
{
	// CMatrix::~CMatrix only frees an owned RenderWare matrix, which a matrix built here never has
	(void)matrix;
}
void RoadBlocks_BackendMatrixTranslate(CMatrix *matrix, float x, float y, float z)
{
	MatrixMath_SetTranslate(matrix->f, x, y, z);
}
void RoadBlocks_BackendMatrixTranslateOnly(CMatrix *matrix, RoadBlockVector point)
{
	matrix->px = point.x;
	matrix->py = point.y;
	matrix->pz = point.z;
}
void RoadBlocks_BackendMatrixRotateZ(CMatrix *matrix, float angle)
{
	MatrixMath_RotateZ(matrix->f, angle);
}
void RoadBlocks_BackendMatrixRight(CMatrix *matrix, RoadBlockVector point)
{
	matrix->rx = point.x;
	matrix->ry = point.y;
	matrix->rz = point.z;
}
void RoadBlocks_BackendMatrixForward(CMatrix *matrix, RoadBlockVector point)
{
	matrix->fx = point.x;
	matrix->fy = point.y;
	matrix->fz = point.z;
}
void RoadBlocks_BackendMatrixUp(CMatrix *matrix, RoadBlockVector point)
{
	matrix->ux = point.x;
	matrix->uy = point.y;
	matrix->uz = point.z;
}
RoadBlockVector RoadBlocks_BackendMatrixPosition(CMatrix *matrix)
{
	return RoadBlocks_Vec(matrix->px, matrix->py, matrix->pz);
}
float *RoadBlocks_BackendMatrixX(CMatrix *matrix)
{
	return &matrix->px;
}
float *RoadBlocks_BackendMatrixY(CMatrix *matrix)
{
	return &matrix->py;
}
float *RoadBlocks_BackendMatrixZ(CMatrix *matrix)
{
	return &matrix->pz;
}
RoadBlockVector RoadBlocks_BackendVehicleTransform(CVehicle *vehicle, RoadBlockVector point)
{
	// CMatrix * CVector with the vehicle matrix
	const CPlaceableData *placeable = Entity_GetPlaceable(Vehicle_AsEntity(vehicle));
	CVector local = { point.x, point.y, point.z };
	CVector world = VectorMath_MatrixTimesVector(placeable->m_matrix.f, local);

	return RoadBlocks_Vec(world.x, world.y, world.z);
}
void RoadBlocks_BackendAssertFailed(const char *expression, const char *file, unsigned line, const char *function)
{
	re3_assert(expression, file, line, function);
}
//- rouz edit (Claude)
