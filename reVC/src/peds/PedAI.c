//+ rouz edit (Claude)
// The ped AI, in C
#include "common.h"
#include "main.h"

#include "General.h"
#include "RwHelper.h"
#include "Pad.h"
#include "ModelIndices.h"
#include "VisibilityPlugins.h"
#include "DMAudio.h"
#include "Clock.h"
#include "Timecycle.h"
#include "ZoneCull.h"
#include "Camera.h"
#include "Darkel.h"
#include "Rubbish.h"
#include "Fire.h"
#include "CollisionTests.h"
#include "Explosion.h"
#include "Particle.h"
#include "ParticleObject.h"
#include "Glass.h"
#include "Antennas.h"
#include "Antennas_backend.h"
#include "Skidmarks.h"
#include "Skidmarks_backend.h"
#include "WindModifiers.h"
#include "WindModifiers_backend.h"
#include "Shadows.h"
#include "PointLights.h"
#include "Coronas.h"
#include "SpecialFX.h"
#include "WaterCannon.h"
#include "WaterLevel.h"
#include "Floater.h"
#include "WorldLogic.h"
#include "World.h"
#include "SurfaceTable.h"
#include "Weather.h"
#include "HandlingMgr.h"
#include "Record.h"
#include "Remote.h"
#include "Population.h"
#include "CarCtrl.h"
#include "CarAI.h"
#include "Stats.h"
#include "Garages.h"
#include "PathFind.h"
#include "Replay.h"
#include "AnimManager.h"
#include "RpAnimBlend.h"
#include "AnimBlendAssociation.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "PlayerInfo.h"
#include "Object.h"
#include "ObjectLogic.h"
#include "ObjectLayout.h"
#include "Weapon.h"
#include "WeaponLogic.h"
#include "WeaponInfo.h"
#include "DamageManager.h"
#include "Vehicle.h"
#include "VehicleLogic.h"
#include "Automobile.h"
#include "AutomobileLayout.h"
#include "AutomobileLogic.h"
#include "PathLogic.h"
#include "Bike.h"
#include "BikeLayout.h"
#include "Wanted.h"
#include "SaveBuf.h"
#include "Pools.h"
#include "Transmission.h"
#include "VehicleModelInfo.h"
#include "ClumpModelInfo.h"
#include "BaseModelInfo.h"
#include "ModelRegistry.h"
#include "ColModel.h"
#include "Collision.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "Physical.h"
#include "PhysicalForces.h"
#include "Timer.h"
#include "VectorMath.h"
#include "MatrixMath.h"
#include "Matrix.h"
#include "Debug.h"
#include "References.h"
#include "BrightLights.h"
#include "CollisionModel.h"
#include "CollisionVector.h"
#include "ColSphere.h"
#include "InputState.h"
#include "PedType.h"
#include "Events.h"
#include "KeyFrames_native.h"
#include "CollisionVector_native.h"
#include "PedAnimOffset.h"
#include "PedPlacement.h"
#include "Pickups.h"
#include "PickupLogic.h"
#include "Train.h"
#include "PedRoutes.h"
#include "CopPed.h"
#include "Script.h"
#include "Zones.h"
#include "Cranes.h"
#include "PedAttractor.h"
#include "GameLogic.h"
#include "Streaming.h"
#include "PedLogic.h"
#include "PedFightLogic.h"
#include "AnimBlendClumpData.h"
#include <string.h>

#define ENT(e) Entity_GetData((CEntity*)(e))
#define PLACE(e) Entity_GetPlaceable((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define AUTO(e) (&((CAutomobileStruct*)ENTCHK(e, ENTCHK_AUTO))->automobile) // rouz edit (Claude)
#define BIKE(e) (&((CBikeStruct*)ENTCHK(e, ENTCHK_BIKE))->bike) // rouz edit (Claude)
#define OBJ(e) (&((CObjectStruct*)ENTCHK(e, ENTCHK_OBJ))->object) // rouz edit (Claude)
#define PLAYER(e) ((CPlayerPedData*)((CPedStruct*)ENTCHK(e, ENTCHK_PLAYER) + 1)) // rouz edit (Claude)

// The vector members of the C data structs as CVector lvalues
#define PVEC(x) (*(CVector*)&(x))

// The rows of an entity's matrix and of a matrix, as lvalues like CMatrix::GetPosition
#define POS(e) (*(CVector*)&MAT(e)->px)
#define RIGHT(e) (*(CVector*)&MAT(e)->rx)
#define FWD(e) (*(CVector*)&MAT(e)->fx)
#define UP(e) (*(CVector*)&MAT(e)->ux)
#define MPOS(m) (*(CVector*)&(m).px)
#define MRIGHT(m) (*(CVector*)&(m).rx)
#define MFWD(m) (*(CVector*)&(m).fx)
#define MUP(m) (*(CVector*)&(m).ux)

// A temporary vector to point at, for a reference parameter
#define VTMP(v) ((CVector[1]){ v })

// Small vector helpers standing in for the CVector operators
static CVector V3(float x, float y, float z) { CVector v = { x, y, z }; return v; }
static CVector VAdd(CVector a, CVector b) { return V3(a.x+b.x, a.y+b.y, a.z+b.z); }
static CVector VSub(CVector a, CVector b) { return V3(a.x-b.x, a.y-b.y, a.z-b.z); }
static CVector VScale(CVector a, float s) { return V3(a.x*s, a.y*s, a.z*s); }
static CVector VDiv(CVector a, float s) { return V3(a.x/s, a.y/s, a.z/s); }
static CVector VNeg(CVector a) { return V3(-a.x, -a.y, -a.z); }
static bool VEq(CVector a, CVector b) { return a.x == b.x && a.y == b.y && a.z == b.z; }
static float VDot(CVector a, CVector b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
static float VMagSqr(CVector a) { return VDot(a, a); }
static float VMag(CVector a) { return Sqrt(VMagSqr(a)); }
static float VMag2D(CVector a) { return Sqrt(a.x*a.x + a.y*a.y); }
static float VMagSqr2D(CVector a) { return a.x*a.x + a.y*a.y; }
static float VHeading(CVector a) { return Atan2(-a.x, a.y); }
static bool VIsZero(CVector a) { return a.x == 0.0f && a.y == 0.0f && a.z == 0.0f; }
static CVector VCross(CVector a, CVector b) { return VectorMath_Cross(a, b); }
static CVector CVOf(CollisionVector3 v) { return V3(v.x, v.y, v.z); }
static CollisionVector3 ToCV(CVector v) { CollisionVector3 c = { v.x, v.y, v.z }; return c; }
static CVector2D V2(float x, float y) { CVector2D v = { x, y }; return v; }
static CVector2D V2Of(CVector v) { return V2(v.x, v.y); }
static float V2Mag(CVector2D a) { return Sqrt(a.x*a.x + a.y*a.y); }

// CVector2D::Normalise
static void
V2Normalise(CVector2D *a)
{
	float sq = a->x*a->x + a->y*a->y;
	if(sq > 0.0f){
		float invsqrt = RecipSqrt(sq);
		a->x *= invsqrt;
		a->y *= invsqrt;
	}else
		a->x = 1.0f;
}

// CVector::Normalise
static CVector
VNormalise(CVector a)
{
	float sq = VMagSqr(a);
	if(sq > 0.0f)
		return VScale(a, RecipSqrt(sq));
	return V3(1.0f, a.y, a.z);
}

// Multiply3x3(m, v), Multiply3x3(v, m) and m * v, for an entity's matrix and for a matrix
static CVector MatTimes3x3(void *e, CVector v) { return VectorMath_MatrixTimesVector3x3((const float (*)[4])MAT(e)->f, v); }
static CVector TimesMat3x3(CVector v, void *e) { return VectorMath_VectorTimesMatrix3x3(v, (const float (*)[4])MAT(e)->f); }
static CVector MatTimes(void *e, CVector v) { return VectorMath_MatrixTimesVector((const float (*)[4])MAT(e)->f, v); }
static CVector MMul3x3(const CMatrix *m, CVector v) { return VectorMath_MatrixTimesVector3x3((const float (*)[4])m->f, v); }
static CVector MMulV(const CMatrix *m, CVector v) { return VectorMath_MatrixTimesVector((const float (*)[4])m->f, v); }

// The CMatrix members that aren't plain calls
static void MatTranslate(CMatrix *m, CVector v) { m->px += v.x; m->py += v.y; m->pz += v.z; }
static void MatSetTranslate(CMatrix *m, CVector v) { MatrixMath_SetTranslate(m->f, v.x, v.y, v.z); }
static void MatSetTranslateOnly(CMatrix *m, CVector v) { m->px = v.x; m->py = v.y; m->pz = v.z; }
static void MatScale(CMatrix *m, float s) { int i, j; for(i = 0; i < 3; i++) for(j = 0; j < 3; j++) m->f[i][j] *= s; }
static void MatScale3(CMatrix *m, float sx, float sy, float sz) { int i; for(i = 0; i < 3; i++){ m->f[i][0] *= sx; m->f[i][1] *= sy; m->f[i][2] *= sz; } }
static void MatSetRotateX(CMatrix *m, float a) { MatrixMath_SetRotateXOnly(m->f, a); m->px = 0.0f; m->py = 0.0f; m->pz = 0.0f; }
static void MatSetRotateY(CMatrix *m, float a) { MatrixMath_SetRotateYOnly(m->f, a); m->px = 0.0f; m->py = 0.0f; m->pz = 0.0f; }
static void MatSetRotateZ(CMatrix *m, float a) { MatrixMath_SetRotateZOnly(m->f, a); m->px = 0.0f; m->py = 0.0f; m->pz = 0.0f; }
static CMatrix MatOf(void *rw) { CMatrix m = { 0 }; Matrix_Attach(&m, rw, false); return m; }
static CMatrix MatCopy(const CMatrix *src) { CMatrix m = { 0 }; Matrix_Assign(&m, src); return m; }

// The forces of CPhysical with vectors
static void MoveForce(void *e, CVector j) { Physical_ApplyMoveForce(PHYS(e), j.x, j.y, j.z); }
static void TurnForce(void *e, CVector j, CVector p) { Physical_ApplyTurnForce(PLACE(e), PHYS(e), j.x, j.y, j.z, p.x, p.y, p.z); }

// CPhysical::GetSpeed(r)
static void SpringCollisionAlt(void *e, float k, CVector dir, CVector point, float ratio, float bias, CColPoint *contact) { Physical_ApplySpringCollisionAlt(PLACE(e), PHYS(e), *Timer_GetTimeStep(), k, dir, point, ratio, bias, contact); }
static void SpringDampening(void *e, float damping, CVector dir, CVector point, CVector speed) { Physical_ApplySpringDampening(PLACE(e), PHYS(e), *Timer_GetTimeStep(), damping, dir, point, speed); }
static FireVector FireVec(CVector v) { FireVector f = { v.x, v.y, v.z }; return f; }
static CVector PointSpeed(void *e, CVector r) { return Physical_GetSpeed(PHYS(e), r); }

// The collision model of an entity, as CEntity::GetColModel
static CColModel *
EntityColModel(void *e)
{
	return (CColModel*)((CBaseModelInfoData*)ModelRegistry_Get(ENT(e)->m_modelIndex))->m_colModel;
}

// The model info of a vehicle
static VehicleModelInfoC *
VehModelInfo(void *veh)
{
	return (VehicleModelInfoC*)ModelRegistry_Get(ENT(veh)->m_modelIndex);
}

// The current weapon of a ped, as CPed::GetWeapon
static CWeaponData *PedWeapon(void *p) { return (CWeaponData*)&PED(p)->m_weapons[PED(p)->m_currentWeapon]; }

// The player's position and speed, as FindPlayerCoors and FindPlayerSpeed
static CVector PlayerCoors(void) { CVector v; PlayerInfo_GetPlayerCoors(&v); return v; }
static CVector PlayerSpeed(void) { return *PlayerInfo_FindPlayerSpeedP(); }

// The world line tests with the vectors passed by value
static bool
LineOfSightClear(CVector p1, CVector p2, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough, bool ignoreSomeObjects)
{
	return World_GetIsLineOfSightClearP(&p1, &p2, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects);
}
static bool
ProcessLineOfSight(CVector p1, CVector p2, CColPoint *point, CEntity **entity, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough, bool ignoreSomeObjects, bool ignoreShootThrough)
{
	return World_ProcessLineOfSightP(&p1, &p2, point, entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects, ignoreShootThrough);
}
static bool
ProcessVerticalLine(CVector p1, float z2, CColPoint *point, CEntity **entity, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough, CStoredCollPoly *poly)
{
	return World_ProcessVerticalLineP(&p1, z2, point, entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, poly);
}

// CVehicle::IsAlarmOn
static bool
IsAlarmOn(CVehicle *veh)
{
	return VEH(veh)->m_nAlarmState != 0 && VEH(veh)->m_nAlarmState != -1 && ENT(veh)->m_status != STATUS_WRECKED;
}

// CVehicle::IsTaxi
static bool
IsTaxi(void *veh)
{
	int32 mi = ENT(veh)->m_modelIndex;
	return mi == MI_TAXI || mi == MI_CABBIE || mi == MI_ZEBRA || mi == MI_KAUFMAN;
}

// The 2D dot product
static float V2Dot(CVector2D a, CVector2D b) { return a.x*b.x + a.y*b.y; }
static CVector PhysSpeed0(void *e) { CVector z = { 0.0f, 0.0f, 0.0f }, o; Physical_GetSpeedAt((CEntity*)e, &z, &o); return o; }
static float V2MagSqr(CVector2D a) { return a.x*a.x + a.y*a.y; }
static CVector NodePos(const CPathNodeData *n) { return V3(n->x/8.0f, n->y/8.0f, n->z/8.0f); }
static CVector TakeWidthWander(const void *n, uint16 random) { CVector out; PathFind_TakeWidthIntoAccountForWandering((const CPathNodeData*)n, random, &out); return out; }
static ZonesPosition ZPos(CVector v) { ZonesPosition z = { v.x, v.y, v.z }; return z; }
#define COP(e) ((CCopPedData*)((CPedStruct*)ENTCHK(e, ENTCHK_COP) + 1)) // rouz edit (Claude)
// The product m = m * r, keeping the RW attachment of m
static void MatMulInPlace(CMatrix *m, const CMatrix *r) { CMatrix t = { 0 }; MatrixMath_Multiply(t.f, m->f, r->f); Matrix_Assign(m, &t); }

// The animations a weapon uses, as the CPed statics of the same names
static AnimationId GetCrouchReloadAnim(CWeaponInfo *weapon) { return WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_RELOAD) ? ANIM_WEAPON_CROUCHRELOAD : (AnimationId)0; }
static AnimationId GetCrouchFireAnim(CWeaponInfo *weapon) { return WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_CROUCHFIRE) ? ANIM_WEAPON_CROUCHFIRE : (AnimationId)0; }

// CPed::SetFindPathAndFlee from an entity and from a position
static void
FindPathAndFlee(CPed *ped, CEntity *fleeFrom, int32 time, bool walk)
{
	Ped_SetFindPathAndFlee((CEntity*)ped, fleeFrom, time);
	if (walk)
		Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
}
static void
FindPathAndFleePos(CPed *ped, CVector2D from, int32 time, bool walk)
{
	Ped_SetFleePosition((CEntity*)ped, from.x, from.y, time);
	PED(ped)->bUsePedNodeSeek = true;
	PED(ped)->m_pNextPathNode = nil;
	if (walk)
		Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
}

// The door flags of a car door node, as in Vehicle.h and Bike.h
static int8
GetCarDoorFlag(int32 carnode)
{
	switch (carnode) {
	case CAR_DOOR_LF: return CAR_DOOR_FLAG_LF;
	case CAR_DOOR_LR: return CAR_DOOR_FLAG_LR;
	case CAR_DOOR_RF: return CAR_DOOR_FLAG_RF;
	case CAR_DOOR_RR: return CAR_DOOR_FLAG_RR;
	default: return CAR_DOOR_FLAG_UNKNOWN;
	}
}
static int8
GetEnterCarDoorFlag(int32 carnode, uint8 numMaxPassengers)
{
	switch (carnode) {
	case CAR_DOOR_RF: return CAR_DOOR_FLAG_RF;
	case CAR_DOOR_RR: return CAR_DOOR_FLAG_RR;
	case CAR_DOOR_LF: return numMaxPassengers != 0 ? CAR_DOOR_FLAG_LF : CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_LR;
	case CAR_DOOR_LR: return numMaxPassengers != 0 ? CAR_DOOR_FLAG_LR : CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_LR;
	default: return CAR_DOOR_FLAG_UNKNOWN;
	}
}
static int8
GetBikeDoorFlag(int32 carnode)
{
	switch (carnode) {
	case CAR_DOOR_RR: case CAR_DOOR_LR: return CAR_DOOR_FLAG_RR | CAR_DOOR_FLAG_LR;
	case CAR_DOOR_RF: case CAR_DOOR_LF: return CAR_DOOR_FLAG_RF | CAR_DOOR_FLAG_LF;
	default: return CAR_DOOR_FLAG_UNKNOWN;
	}
}
static int8
GetBikeDoorFlagInclJumpInFromFront(int32 carnode)
{
	switch (carnode) {
	case CAR_DOOR_RR: case CAR_DOOR_LR: return CAR_DOOR_FLAG_RR | CAR_DOOR_FLAG_LR;
	case CAR_DOOR_RF: case CAR_DOOR_LF: case CAR_WINDSCREEN: return CAR_DOOR_FLAG_RF | CAR_DOOR_FLAG_LF;
	default: return CAR_DOOR_FLAG_UNKNOWN;
	}
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
// The members of CPed in this file, as C functions on a ped
void Ped_SetObjectiveTimer(CPed *ped, int time);
void Ped_SetStoredObjective(CPed *ped);
void Ped_ForceStoredObjective(CPed *ped, int32 objective);
bool Ped_IsTemporaryObjective(CPed *ped, int32 objective);
void Ped_SetObjective(CPed *ped, int32 newObj);
void Ped_SetObjectiveEntity(CPed *ped, int32 newObj, void *entity);
void Ped_SetObjectiveRoute(CPed *ped, int32 newObj, int16 routePoint, int16 routeType);
void Ped_SetObjectivePos(CPed *ped, int32 newObj, CVector dest);
void Ped_SetObjectiveHeadingPos(CPed *ped, int32 newObj, float heading, CVector pos);
void Ped_ClearObjective(CPed *ped);
void Ped_ClearLeader(CPed *ped);
void Ped_UpdateFromLeader(CPed *ped);
void Ped_RestorePreviousObjective(CPed *ped);
void Ped_ProcessObjective(CPed *ped);
void Ped_SetFollowRoute(CPed *ped, int16 currentPoint, int16 routeType);
int Ped_GetNextPointOnRoute(CPed *ped);
bool Ped_HaveReachedNextPointOnRoute(CPed *ped, float distToCountReached);
bool Ped_CanSeeEntity(CEntity *pedEnt, CEntity *entity, float threshold);
bool Ped_SelectGunIfArmed(CPed *ped);
void Ped_ReactToPointGun(CEntity *pedEnt, CEntity *entWithGun);
void Ped_ReactToAttack(CEntity *pedEnt, CEntity *attacker);
void Ped_PedAnimAlignCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_PedAnimDoorOpenCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_PedAnimPullPedOutCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_PedAnimGetInCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_PedShuffle(CPed *ped);
void Ped_PedAnimDoorCloseCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_PedAnimShuffleCB(CAnimBlendAssociation *assoc, void *arg);
void Ped_SetFormation(CPed *ped, int32 type);
CVector Ped_GetFormationPositionV(CPed *ped);
void Ped_PedAnimStepOutCarCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_LineUpPedWithCar(CPed *ped, int32 phase);
void Ped_SetCarJack(CPed *ped, CVehicle *car);
void Ped_SetCarJack_AllClear(CPed *ped, CVehicle *car, uint32 doorNode, uint32 doorFlag);
void Ped_SetBeingDraggedFromCar(CPed *ped, CVehicle *veh, uint32 vehEnterType, bool quickJack);
void Ped_BeingDraggedFromCar(CPed *ped);
void Ped_SetEnterCar(CPed *ped, CVehicle *car, uint32 unused);
void Ped_SetEnterCar_AllClear(CPed *ped, CVehicle *car, uint32 doorNode, uint32 doorFlag);
void Ped_EnterCar(CPed *ped);
void Ped_QuitEnteringCar(CPed *ped);
void Ped_SetExitBoat(CPed *ped, CVehicle *boat);
void Ped_SetExitCar(CPed *ped, CVehicle *veh, uint32 wantedDoorNode);
void Ped_ExitCar(CPed *ped);
CVector Ped_GetPositionToOpenCarDoorV(CVehicle *veh, uint32 component);
void Ped_GetNearestDoor(CPed *ped, CVehicle *veh, CVector *posToOpen);
bool Ped_GetNearestPassengerDoor(CPed *ped, CVehicle *veh, CVector *posToOpen);
void Ped_GoToNearestDoor(CPed *ped, CVehicle *veh);
void Ped_PedSetGetInCarPositionCB(CAnimBlendAssociation *assoc, void *arg);
void Ped_SetAnimOffsetForEnterOrExitVehicle(void);
void Ped_PedSetQuickDraggedOutCarPositionCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_PedSetDraggedOutCarPositionCB(CAnimBlendAssociation *animAssoc, void *arg);
uint8 Ped_GetNearestTrainDoor(CPed *ped, CVehicle *train, CVector *doorPos);
uint8 Ped_GetNearestTrainPedPosition(CPed *ped, CVehicle *train, CVector *enterPos);
void Ped_PedSetInTrainCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_SetEnterTrain(CPed *ped, CVehicle *train, uint32 unused);
void Ped_EnterTrain(CPed *ped);
void Ped_SetPedPositionInTrain(CPed *ped);
void Ped_LineUpPedWithTrain(CPed *ped);
void Ped_SetExitTrain(CPed *ped, CVehicle *train);
void Ped_ExitTrain(CPed *ped);
void Ped_PedSetOutTrainCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_RegisterThreatWithGangPeds(CPed *ped, CEntity *attacker);
bool Ped_FindBestCoordsFromNodes(CPed *ped, CVector unused, CVector *bestCoords);
bool Ped_DuckAndCover(CPed *ped);
CVector Ped_GetPositionToOpenCarDoorOffset(CVehicle *veh, uint32 component, float offset);
CVector Ped_GetLocalPositionToOpenCarDoor(CVehicle *veh, uint32 component, float seatPosMult);
void Ped_SetDuck(CPed *ped, uint32 time, bool sth);
void Ped_Duck(CPed *ped);
void Ped_ClearDuckEx(CPed *ped, bool clearTimer);
void Ped_InformMyGangOfAttack(CPed *ped, CEntity *attacker);
void Ped_PedAnimDoorCloseRollingCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_SetSeekBoatPosition(CPed *ped, CVehicle *boat);
void Ped_SeekBoatPosition(CPed *ped);
bool Ped_IsRoomToBeCarJacked(CPed *ped);
void Ped_AddInCarAnims(CPed *ped, CVehicle *car, bool isDriver);
void Ped_RemoveDrivebyAnims(CPed *ped);
void Ped_RemoveInCarAnims(CPed *ped);
bool Ped_PositionPedOutOfCollision(CPed *ped);
bool Ped_PositionAnyPedOutOfCollision(CPed *ped);
bool Ped_WarpPedToNearLeaderOffScreen(CPed *ped);
bool Ped_WarpPedToNearEntityOffScreen(CPed *ped, CEntity *warpTo);
int32 Ped_KillCharOnFootArmed(CPed *ped, CVector *ourPos, CVector *targetPos, CVector *distWithTarget);
int32 Ped_KillCharOnFootMelee(CPed *ped, CVector *ourPos, CVector *targetPos, CVector *distWithTarget);
bool Ped_CanBeDamagedByThisGangMember(CPed *ped, CPed *who);
//- rouz edit (Claude)

CVector vecPedCarDoorAnimOffset;
CVector vecPedCarDoorLoAnimOffset;
CVector vecPedVanRearDoorAnimOffset;
CVector vecPedQuickDraggedOutCarAnimOffset;
CVector vecPedDraggedOutCarAnimOffset;
CVector vecPedTrainDoorAnimOffset;
CVector vecPedStdBikeJumpRhsAnimOffset;
CVector vecPedVespaBikeJumpRhsAnimOffset;
CVector vecPedHarleyBikeJumpRhsAnimOffset;
CVector vecPedDirtBikeJumpRhsAnimOffset;
CVector vecPedBikeKickAnimOffset;

void
Ped_SetObjectiveTimer(CPed *ped, int time)
{
	// Delegate to the C implementation
	PedLogic_SetObjectiveTimer(PED(ped), (*Timer_GetTimeInMilliseconds()), time);
}

void
Ped_SetStoredObjective(CPed *ped)
{
	CPedData *pd = PED(ped);
	if (pd->m_objective == pd->m_prevObjective)
		return;

	switch (pd->m_objective) {
		case OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE:
		case OBJECTIVE_KILL_CHAR_ON_FOOT:
		case OBJECTIVE_KILL_CHAR_ANY_MEANS:
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE:
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS:
		case OBJECTIVE_GOTO_CHAR_ON_FOOT:
		case OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING:
		case OBJECTIVE_HASSLE_CHAR:
		case OBJECTIVE_FOLLOW_CHAR_IN_FORMATION:
		case OBJECTIVE_LEAVE_CAR:
		case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
		case OBJECTIVE_ENTER_CAR_AS_DRIVER:
		case OBJECTIVE_GOTO_AREA_ON_FOOT:
		case OBJECTIVE_RUN_TO_AREA:
		case OBJECTIVE_GOTO_SEAT_ON_FOOT:
		case OBJECTIVE_GOTO_ATM_ON_FOOT:
		case OBJECTIVE_GOTO_BUS_STOP_ON_FOOT:
		case OBJECTIVE_GOTO_PIZZA_ON_FOOT:
		case OBJECTIVE_GOTO_SHELTER_ON_FOOT:
		case OBJECTIVE_SPRINT_TO_AREA:
		case OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT:
			return;
		default:
			pd->m_prevObjective = pd->m_objective;
	}
}

void
Ped_ForceStoredObjective(CPed *ped, int32 objective)
{
	CPedData *pd = PED(ped);
	if (objective != OBJECTIVE_ENTER_CAR_AS_DRIVER && objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
		pd->m_prevObjective = pd->m_objective;
		return;
	}

	switch (pd->m_objective) {
		case OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE:
		case OBJECTIVE_KILL_CHAR_ON_FOOT:
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE:
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS:
		case OBJECTIVE_GOTO_CHAR_ON_FOOT:
		case OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING:
		case OBJECTIVE_HASSLE_CHAR:
		case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
		case OBJECTIVE_ENTER_CAR_AS_DRIVER:
		case OBJECTIVE_GOTO_AREA_ON_FOOT:
		case OBJECTIVE_RUN_TO_AREA:
		case OBJECTIVE_GOTO_SEAT_ON_FOOT:
		case OBJECTIVE_GOTO_ATM_ON_FOOT:
		case OBJECTIVE_GOTO_BUS_STOP_ON_FOOT:
		case OBJECTIVE_GOTO_PIZZA_ON_FOOT:
		case OBJECTIVE_GOTO_SHELTER_ON_FOOT:
		case OBJECTIVE_SPRINT_TO_AREA:
		case OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT:
			return;
		default:
			pd->m_prevObjective = pd->m_objective;
	}
}

bool
Ped_IsTemporaryObjective(CPed *ped, int32 objective)
{
	// Delegate to the C implementation
	return PedLogic_IsTemporaryObjective(objective);
}

void
Ped_SetObjective(CPed *ped, int32 newObj)
{
	CPedData *pd = PED(ped);
	if (PedLogic_DyingOrDead(PED(ped)) || pd->m_attachedTo)
		return;

	if (newObj == OBJECTIVE_NONE) {
		if ((pd->m_objective == OBJECTIVE_LEAVE_CAR || pd->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || pd->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER
			|| pd->m_objective == OBJECTIVE_LEAVE_CAR_AND_DIE) && !Ped_IsPlayer((CEntity*)ped) && !Ped_IsPedInControl((CEntity*)ped)) {

			pd->bStartWanderPathOnFoot = true;
		} else {
			pd->m_objective = OBJECTIVE_NONE;
			pd->m_prevObjective = OBJECTIVE_NONE;
		}
	} else if (pd->m_prevObjective != newObj || pd->m_prevObjective == OBJECTIVE_NONE) {
		Ped_SetObjectiveTimer(ped, 0);

		if (pd->m_objective == newObj)
			return;

		if (Ped_IsTemporaryObjective(ped, pd->m_objective)) {
			pd->m_prevObjective = newObj;
		} else {
			if (pd->m_objective != newObj)
				Ped_SetStoredObjective(ped);

			pd->m_objective = newObj;
		}
		pd->bObjectiveCompleted = false;

		switch (newObj) {
			case OBJECTIVE_NONE:
				pd->m_prevObjective = OBJECTIVE_NONE;
				break;
			case OBJECTIVE_HAIL_TAXI:
				pd->m_nWaitTimer = 0;
				Ped_SetIdle((CEntity*)ped);
				Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
				break;
			default:
				break;
		}
	}
}

void
Ped_SetObjectiveEntity(CPed *ped, int32 newObj, void *entity)
{
	CPedData *pd = PED(ped);
	// Delegate the conditions that make setting the objective a no-op to the C implementation
	PedSetObjectiveInput in;
	in.newObjective = newObj;
	in.objective = pd->m_objective;
	in.prevObjective = pd->m_prevObjective;
	in.dyingOrDead = PedLogic_DyingOrDead(PED(ped));
	in.entityIsSelf = entity == ped;
	in.attached = pd->m_attachedTo != nil;
	in.inVehicle = pd->bInVehicle;
	in.pedInObjectiveIsEntity = pd->m_pedInObjective == entity;
	in.carInObjectiveIsEntity = pd->m_carInObjective == entity;
	in.leaderIsEntity = pd->m_leader == entity;
	in.boughtIceCream = pd->bBoughtIceCream;
	if (PedLogic_SetObjectiveIgnored(&in))
		return;

	pd->bObjectiveCompleted = false;
	Ped_ClearPointGunAt(ped);
	pd->m_objectiveTimer = 0;
	if (Ped_IsTemporaryObjective(ped, pd->m_objective) && !Ped_IsTemporaryObjective(ped, newObj)) {
		pd->m_prevObjective = newObj;
	} else {
		if (pd->m_objective != newObj) {
			if (Ped_IsTemporaryObjective(ped, newObj))
				Ped_ForceStoredObjective(ped, newObj);
			else
				Ped_SetStoredObjective(ped);
		}
		pd->m_objective = newObj;
	}

	switch (newObj) {
		case OBJECTIVE_WAIT_ON_FOOT_FOR_COP:
			pd->m_pedInObjective = (CPed*)entity;
			References_RegisterReference((CEntity*)pd->m_pedInObjective, ((CEntity**)&pd->m_pedInObjective));
			Ped_SetIdle((CEntity*)ped);
			Ped_SetLookEntity(ped, (CEntity*)pd->m_pedInObjective);
			break;
		case OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT:

			// In this special case, entity parameter isn't CEntity, but int.
			Ped_SetObjectiveTimer(ped, ((uintptr)entity));
			break;
		case OBJECTIVE_KILL_CHAR_ON_FOOT:
		case OBJECTIVE_KILL_CHAR_ANY_MEANS:
		case OBJECTIVE_MUG_CHAR:
		case OBJECTIVE_KILL_CHAR_ON_BOAT:
			pd->m_pNextPathNode = nil;
			pd->bUsePedNodeSeek = false;

			if (pd->m_pedInObjective)
				References_CleanUpOldReference((CEntity*)pd->m_pedInObjective, ((CEntity**)&pd->m_pedInObjective));
			if (pd->m_pLookTarget)
				References_CleanUpOldReference((CEntity*)pd->m_pLookTarget, (&pd->m_pLookTarget));
			
			pd->m_pLookTarget = (CEntity*)entity;
			pd->m_pedInObjective = (CPed*)entity;
			PVEC(pd->m_vecSeekPos) = V3(0.0f, 0.0f, 0.0f);
			References_RegisterReference((CEntity*)pd->m_pedInObjective, ((CEntity**)&pd->m_pedInObjective));
			// m_pLookTarget = (CEntity*)entity; // duplicate
			References_RegisterReference((CEntity*)pd->m_pLookTarget, ((CEntity**)&pd->m_pLookTarget));
			break;
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE:
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS:
		case OBJECTIVE_GOTO_CHAR_ON_FOOT:
		case OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING:
		case OBJECTIVE_HASSLE_CHAR:
		case OBJECTIVE_GUARD_ATTACK:

			if (pd->m_pedInObjective)
				References_CleanUpOldReference((CEntity*)pd->m_pedInObjective, ((CEntity**)&pd->m_pedInObjective));
			pd->m_pedInObjective = (CPed*)entity;
			PVEC(pd->m_vecSeekPos) = V3(0.0f, 0.0f, 0.0f);
			References_RegisterReference((CEntity*)pd->m_pedInObjective, ((CEntity**)&pd->m_pedInObjective));
			break;
		case OBJECTIVE_FOLLOW_CHAR_IN_FORMATION:
			pd->m_pedInObjective = (CPed*)entity;
			References_RegisterReference((CEntity*)pd->m_pedInObjective, ((CEntity**)&pd->m_pedInObjective));
			pd->m_pedFormation = FORMATION_REAR;
			break;
		case OBJECTIVE_LEAVE_CAR:
		case OBJECTIVE_LEAVE_CAR_AND_DIE:
		case OBJECTIVE_FLEE_CAR:
			pd->m_carInObjective = (CVehicle*)entity;
			References_RegisterReference((CEntity*)pd->m_carInObjective, ((CEntity **)&pd->m_carInObjective));
			if (VEH(pd->m_carInObjective)->bIsBus && pd->m_leaveCarTimer == 0) {
				for (int i = 0; i < VEH(pd->m_carInObjective)->m_nNumMaxPassengers; i++) {
					if (VEH(pd->m_carInObjective)->pPassengers[i] == ped) {
						pd->m_leaveCarTimer = (*Timer_GetTimeInMilliseconds()) + 1200 * i;
						break;
					}
				}
			}

			break;
		case OBJECTIVE_DESTROY_OBJECT:
			Ped_SetWeaponLockOnTarget(ped, (CEntity*)(CEntity*)entity);
			break;
		case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
		case OBJECTIVE_ENTER_CAR_AS_DRIVER:
			if (pd->m_nMoveState == PEDMOVE_STILL)
				Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);

			if ((VEH(((CVehicle*)entity))->m_vehType == VEHICLE_TYPE_BOAT) && !Ped_IsPlayer((CEntity*)ped) && pd->m_pCurrentPhysSurface != entity) {
				Ped_RestorePreviousObjective(ped);
				break;
			}
			// fall through
		case OBJECTIVE_DESTROY_CAR:
		case OBJECTIVE_SOLICIT_VEHICLE:
		case OBJECTIVE_BUY_ICE_CREAM:
			pd->m_carInObjective = (CVehicle*)entity;
			References_RegisterReference((CEntity*)pd->m_carInObjective, ((CEntity**)&pd->m_carInObjective));
			pd->m_pSeekTarget = (CEntity*)pd->m_carInObjective; // rouz edit (Claude)
			References_RegisterReference((CEntity*)pd->m_pSeekTarget, ((CEntity**)&pd->m_pSeekTarget));
			PVEC(pd->m_vecSeekPos) = V3(0.0f, 0.0f, 0.0f);
			if (newObj == OBJECTIVE_SOLICIT_VEHICLE) {
				pd->m_objectiveTimer = (*Timer_GetTimeInMilliseconds()) + 10000;
			} else if (pd->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER && pd->CharCreatedBy == MISSION_CHAR &&
					(ENT(pd->m_carInObjective)->m_status == STATUS_PLAYER_DISABLED || (Pad_ArePlayerControlsDisabled((Pad_GetPad(World_PlayerInFocus)))))) {
				Ped_SetObjectiveTimer(ped, 14000);
			} else {
				pd->m_objectiveTimer = 0;
			}
			break;
		case OBJECTIVE_SET_LEADER:
			Ped_SetLeader(ped, ((CEntity*)entity));
			Ped_RestorePreviousObjective(ped);
			break;
		case OBJECTIVE_AIM_GUN_AT:
			pd->m_pedInObjective = (CPed*)entity;
			References_RegisterReference((CEntity*)pd->m_pedInObjective, ((CEntity**)&pd->m_pedInObjective));
			break;
		case OBJECTIVE_SOLICIT_FOOT:
			pd->m_pedInObjective = (CPed*)entity;
			References_RegisterReference((CEntity*)pd->m_pedInObjective, ((CEntity**)&pd->m_pedInObjective));
			break;
		default:
			break;
	}
}

// Only used in 01E1: SET_CHAR_OBJ_FOLLOW_ROUTE opcode
// IDA fails very badly in here, puts a fake loop and ignores SetFollowRoute call...
void
Ped_SetObjectiveRoute(CPed *ped, int32 newObj, int16 routePoint, int16 routeType)
{
	CPedData *pd = PED(ped);
	if (PedLogic_DyingOrDead(PED(ped)))
		return;

	if (pd->m_prevObjective == newObj && pd->m_prevObjective != OBJECTIVE_NONE)
		return;

	if (pd->m_objective == newObj && newObj == OBJECTIVE_FOLLOW_ROUTE && pd->m_routeLastPoint == routePoint && pd->m_routeType == routeType)
		return;

	Ped_ClearPointGunAt(ped);
	Ped_SetObjectiveTimer(ped, 0);

	pd->bObjectiveCompleted = false;
	if (Ped_IsTemporaryObjective(ped, pd->m_objective)) {
		pd->m_prevObjective = newObj;
	} else {
		if (pd->m_objective != newObj)
			Ped_SetStoredObjective(ped);

		pd->m_objective = newObj;
	}

	if (newObj == OBJECTIVE_FOLLOW_ROUTE) {
		Ped_SetFollowRoute(ped, routePoint, routeType);
	}
}

void
Ped_SetObjectivePos(CPed *ped, int32 newObj, CVector dest)
{
	CPedData *pd = PED(ped);
	if (PedLogic_DyingOrDead(PED(ped)))
		return;

	if (pd->m_prevObjective != OBJECTIVE_NONE && pd->m_prevObjective == newObj)
		return;

	if (pd->m_objective == newObj) {
		if (newObj == OBJECTIVE_GOTO_AREA_ANY_MEANS || newObj == OBJECTIVE_GOTO_AREA_ON_FOOT || newObj == OBJECTIVE_RUN_TO_AREA || newObj == OBJECTIVE_SPRINT_TO_AREA) {
			if (VEq(PVEC(pd->m_nextRoutePointPos), dest)) // rouz edit (Claude)
				return;
		} else if (newObj == OBJECTIVE_GUARD_SPOT) {
			if (VEq(PVEC(pd->m_vecSpotToGuard), dest)) // rouz edit (Claude)
				return;
		}
	}

	Ped_ClearPointGunAt(ped);
	pd->m_objectiveTimer = 0;
	pd->bObjectiveCompleted = false;
	switch (newObj) {
		case OBJECTIVE_GUARD_SPOT:
			PVEC(pd->m_vecSpotToGuard) = dest;
			pd->m_radiusToGuard = 5.0f;
			Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
			break;
		case OBJECTIVE_GUARD_AREA:
		case OBJECTIVE_WAIT_IN_CAR:
		case OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT:
		case OBJECTIVE_KILL_CHAR_ON_FOOT:
		case OBJECTIVE_KILL_CHAR_ANY_MEANS:
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE:
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS:
		case OBJECTIVE_GOTO_CHAR_ON_FOOT:
		case OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING:
		case OBJECTIVE_HASSLE_CHAR:
		case OBJECTIVE_FOLLOW_CHAR_IN_FORMATION:
		case OBJECTIVE_LEAVE_CAR:
		case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
		case OBJECTIVE_ENTER_CAR_AS_DRIVER:
		case OBJECTIVE_FOLLOW_CAR_IN_CAR:
		case OBJECTIVE_FIRE_AT_OBJECT_FROM_VEHICLE:
		case OBJECTIVE_DESTROY_OBJECT:
		case OBJECTIVE_DESTROY_CAR:
		case OBJECTIVE_GOTO_AREA_IN_CAR:
		case OBJECTIVE_FOLLOW_CAR_ON_FOOT_WITH_OFFSET:
		case OBJECTIVE_GUARD_ATTACK:
		case OBJECTIVE_SET_LEADER:
		case OBJECTIVE_FOLLOW_ROUTE:
		case OBJECTIVE_SOLICIT_VEHICLE:
		case OBJECTIVE_HAIL_TAXI:
		case OBJECTIVE_CATCH_TRAIN:
		case OBJECTIVE_BUY_ICE_CREAM:
		case OBJECTIVE_STEAL_ANY_CAR:
		case OBJECTIVE_STEAL_ANY_MISSION_CAR:
		case OBJECTIVE_MUG_CHAR:
		case OBJECTIVE_LEAVE_CAR_AND_DIE:
		case OBJECTIVE_FLEE_CAR:
		case OBJECTIVE_SUN_BATHE:
		case OBJECTIVE_AIM_GUN_AT:
		case OBJECTIVE_WANDER:
		case OBJECTIVE_WAIT_ON_FOOT_AT_SHELTER:
		case OBJECTIVE_KILL_CHAR_ON_BOAT:
		case OBJECTIVE_SOLICIT_FOOT:
		case OBJECTIVE_WAIT_ON_FOOT_AT_BUS_STOP:
			break;
		case OBJECTIVE_GOTO_AREA_ANY_MEANS:
		case OBJECTIVE_GOTO_AREA_ON_FOOT:
		case OBJECTIVE_GOTO_SEAT_ON_FOOT:
		case OBJECTIVE_GOTO_ATM_ON_FOOT:
		case OBJECTIVE_GOTO_BUS_STOP_ON_FOOT:
		case OBJECTIVE_GOTO_PIZZA_ON_FOOT:
		case OBJECTIVE_GOTO_SHELTER_ON_FOOT:
		case OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT:
			pd->bIsRunning = false;
			pd->m_pNextPathNode = nil;
			PVEC(pd->m_nextRoutePointPos) = dest;
			PVEC(pd->m_vecSeekPos) = PVEC(pd->m_nextRoutePointPos);
			pd->m_distanceToCountSeekDone = 0.5f;
			if (newObj == OBJECTIVE_GOTO_ATM_ON_FOOT) {
				pd->m_distanceToCountSeekDone = (pd->m_attractor)->m_fDistanceToUseAttractor;
				pd->m_acceptableHeadingOffset = (pd->m_attractor)->m_fAcceptableHeading;
			}
			if (newObj == OBJECTIVE_GOTO_SEAT_ON_FOOT) {
				pd->m_distanceToCountSeekDone = (pd->m_attractor)->m_fDistanceToUseAttractor;
				pd->m_acceptableHeadingOffset = (pd->m_attractor)->m_fAcceptableHeading;
			}
			if (newObj == OBJECTIVE_GOTO_BUS_STOP_ON_FOOT) {
				pd->m_distanceToCountSeekDone = (pd->m_attractor)->m_fDistanceToUseAttractor;
				pd->m_acceptableHeadingOffset = (pd->m_attractor)->m_fAcceptableHeading;
			}
			if (newObj == OBJECTIVE_GOTO_PIZZA_ON_FOOT) {
				pd->m_distanceToCountSeekDone = (pd->m_attractor)->m_fDistanceToUseAttractor;
				pd->m_acceptableHeadingOffset = (pd->m_attractor)->m_fAcceptableHeading;
			}
			if (newObj == OBJECTIVE_GOTO_SHELTER_ON_FOOT) {
				pd->bIsRunning = true;
				pd->m_distanceToCountSeekDone = (pd->m_attractor)->m_fDistanceToUseAttractor;
				pd->m_acceptableHeadingOffset = (pd->m_attractor)->m_fAcceptableHeading;
			}
			if (newObj == OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT) {
				pd->bIsRunning = true;
				pd->m_distanceToCountSeekDone = (pd->m_attractor)->m_fDistanceToUseAttractor;
				pd->m_acceptableHeadingOffset = (pd->m_attractor)->m_fAcceptableHeading;
			}
			pd->bUsePedNodeSeek = false;
			if (sq(pd->m_distanceToCountSeekDone) > VMagSqr2D(VSub(PVEC(pd->m_nextRoutePointPos), POS(ped)))) { // rouz edit (Claude)
				if (!(pd->m_objective == OBJECTIVE_GOTO_ATM_ON_FOOT || pd->m_objective == OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT ||
			pd->m_objective == OBJECTIVE_GOTO_PIZZA_ON_FOOT || pd->m_objective == OBJECTIVE_GOTO_SEAT_ON_FOOT ||
			pd->m_objective == OBJECTIVE_GOTO_SHELTER_ON_FOOT || pd->m_objective == OBJECTIVE_GOTO_BUS_STOP_ON_FOOT))
					return;
				// Delegate the heading check to the C implementation
				if (PedLogic_FacesAttractor(pd->m_fRotationCur, pd->m_attractorHeading, pd->m_acceptableHeadingOffset))
					return;
			}
			break;
		case OBJECTIVE_RUN_TO_AREA:
		case OBJECTIVE_SPRINT_TO_AREA:
			pd->bIsRunning = true;
			pd->m_pNextPathNode = nil;
			PVEC(pd->m_nextRoutePointPos) = dest;
			PVEC(pd->m_vecSeekPos) = PVEC(pd->m_nextRoutePointPos);
			pd->m_distanceToCountSeekDone = 0.5f;
			pd->bUsePedNodeSeek = true;
			if (sq(pd->m_distanceToCountSeekDone) > VMagSqr2D(VSub(PVEC(pd->m_nextRoutePointPos), POS(ped)))) // rouz edit (Claude)
				return;
			break;
		default: break;
	}

	if (Ped_IsTemporaryObjective(ped, pd->m_objective)) {
		pd->m_prevObjective = newObj;
	} else {
		if (pd->m_objective != newObj)
			Ped_SetStoredObjective(ped);

		pd->m_objective = newObj;
	}
}

void
Ped_SetObjectiveHeadingPos(CPed *ped, int32 newObj, float heading, CVector pos)
{
	CPedData *pd = PED(ped);
	switch (newObj) {
	case OBJECTIVE_GOTO_SEAT_ON_FOOT:
	case OBJECTIVE_GOTO_ATM_ON_FOOT:
	case OBJECTIVE_GOTO_BUS_STOP_ON_FOOT:
	case OBJECTIVE_GOTO_PIZZA_ON_FOOT:
	case OBJECTIVE_GOTO_SHELTER_ON_FOOT:
	case OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT:
		Ped_ClearPointGunAt(ped);
		Ped_SetObjectiveToPos(ped, newObj, &pos);
		pd->m_attractorHeading = heading;
	}
}

void
Ped_ClearObjective(CPed *ped)
{
	CPedData *pd = PED(ped);
	if (Ped_IsPedInControl((CEntity*)ped) || pd->m_nPedState == PED_DRIVING) {
		pd->m_objective = OBJECTIVE_NONE;
		pd->m_pedInObjective = nil;
		pd->m_carInObjective = nil;

		if (pd->m_nPedState == PED_DRIVING && pd->m_pMyVehicle) {
			if (VEH(pd->m_pMyVehicle)->pDriver != ped) {
				if(!Ped_IsPlayer((CEntity*)ped))
					pd->bWanderPathAfterExitingCar = true;

				Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_LEAVE_CAR, pd->m_pMyVehicle);
			}
			pd->m_nLastPedState = PED_NONE;
		} else {
			Ped_SetIdle((CEntity*)ped);
			Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
		}
	} else {
		pd->bClearObjective = true;
	}
}

void
Ped_ClearLeader(CPed *ped)
{
	CPedData *pd = PED(ped);
	if (!pd->m_leader)
		return;

	pd->m_leader = nil;
	if (Ped_IsPedInControl((CEntity*)ped)) {
		Ped_SetObjective((CPed*)ped, OBJECTIVE_NONE);
		if (pd->CharCreatedBy == MISSION_CHAR) {
			Ped_SetIdle((CEntity*)ped);
		} else {
			Ped_SetWanderPath(ped, General_GetRandomNumberInRangeInt(0,8));
		}
	} else if (pd->m_objective != OBJECTIVE_NONE) {
		pd->bClearObjective = true;
	}
}

void
Ped_UpdateFromLeader(CPed *ped)
{
	CPedData *pd = PED(ped);
	if ((*Timer_GetTimeInMilliseconds()) <= pd->m_objectiveTimer)
		return;

	if (!pd->m_leader)
		return;

	CVector leaderDist;
	if ((PED(pd->m_leader)->bInVehicle && PED(pd->m_leader)->m_pMyVehicle))
		leaderDist = VSub(POS(PED(pd->m_leader)->m_pMyVehicle), POS(ped)); // rouz edit (Claude)
	else
		leaderDist = VSub(POS(pd->m_leader), POS(ped)); // rouz edit (Claude)

	if (VMag(leaderDist) > 30.0f) {
		if (pd->bWaitForLeaderToComeCloser) {
			if (Ped_IsPedInControl((CEntity*)ped)) {
				Ped_SetObjective((CPed*)ped, OBJECTIVE_NONE);
				Ped_SetIdle((CEntity*)ped);
				Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
			}
			return;
		}
		pd->bWaitForLeaderToComeCloser = true;
	} else
		pd->bWaitForLeaderToComeCloser = false;

	if (Ped_IsPedInControl((CEntity*)ped)) {
		if (pd->m_nWaitState == WAITSTATE_PLAYANIM_TAXI)
			Ped_WarpPedToNearLeaderOffScreen(ped);

		if (PED(pd->m_leader)->m_nPedState == PED_DEAD) {
			Ped_SetLeader(ped, nil);
			Ped_SetObjective((CPed*)ped, OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
			return;
		}
		if (!PED(pd->m_leader)->bInVehicle) {
			if (PED(pd->m_leader)->m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER) {
				if (pd->bInVehicle) {
					if (pd->m_objective != OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT && pd->m_objective != OBJECTIVE_LEAVE_CAR)
						Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_LEAVE_CAR, pd->m_pMyVehicle);

					return;
				}
				if (pd->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
					Ped_RestorePreviousObjective(ped);
					Ped_RestorePreviousState(ped);
				}
			}
			if (pd->m_nPedType == PEDTYPE_PROSTITUTE && pd->CharCreatedBy == RANDOM_CHAR) {
				Ped_SetLeader(ped, nil);
				return;
			}
		}
		if (!pd->bInVehicle && PED(pd->m_leader)->bInVehicle && PED(pd->m_leader)->m_nPedState == PED_DRIVING) {
			if (pd->m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER && pd->m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER) {
				if (VEH(PED(pd->m_leader)->m_pMyVehicle)->m_nNumPassengers < VEH(PED(pd->m_leader)->m_pMyVehicle)->m_nNumMaxPassengers)
					Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_ENTER_CAR_AS_PASSENGER, PED(pd->m_leader)->m_pMyVehicle);
			}
		} else if (PED(pd->m_leader)->m_objective == OBJECTIVE_NONE || (Ped_IsPlayer((CEntity*)pd->m_leader) && PED(pd->m_leader)->m_objective == OBJECTIVE_WAIT_ON_FOOT)
			|| pd->m_objective == PED(pd->m_leader)->m_objective) {

			if (PED(pd->m_leader)->m_nPedState == PED_ATTACK && !pd->bDontFight) {
				CEntity *lookTargetOfLeader = PED(pd->m_leader)->m_pLookTarget;

				if (lookTargetOfLeader && pd->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT && (ENT(lookTargetOfLeader)->m_type == ENTITY_TYPE_PED) && lookTargetOfLeader != (void*)ped) { // rouz edit (Claude)
					Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_KILL_CHAR_ON_FOOT, lookTargetOfLeader);
					Ped_SetObjectiveTimer(ped, 8000);
					Ped_SetLookFlagEntity(ped, (CEntity*)PED(pd->m_leader)->m_pLookTarget, false, false);
					Ped_SetLookTimer(ped, 500);
				}
			} else {
				if (Ped_IsPedInControl((CEntity*)ped) && pd->m_nPedState != PED_ATTACK) {
					if (PED(pd->m_leader)->m_objective == OBJECTIVE_NONE && pd->m_objective == OBJECTIVE_NONE && PED(pd->m_leader)->m_nPedState == PED_CHAT && pd->m_nPedState == PED_CHAT) {
						Ped_SetObjective((CPed*)ped, OBJECTIVE_NONE);
					} else {
						Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_GOTO_CHAR_ON_FOOT, pd->m_leader);
						Ped_SetObjectiveTimer(ped, 0);
					}
				}
				if (pd->m_nPedState == PED_IDLE && Ped_IsPlayer((CEntity*)pd->m_leader) && !pd->bDontFight) {
					if (Ped_ScanForThreats(ped) && pd->m_threatEntity) {
						pd->m_pLookTarget = pd->m_threatEntity;
						References_RegisterReference((CEntity*)pd->m_pLookTarget, ((CEntity **) &pd->m_pLookTarget));
						Ped_TurnBody(ped);
						if (pd->m_attackTimer < (*Timer_GetTimeInMilliseconds()) && !Weapon_IsTypeMelee(PedWeapon(ped))) {
							Ped_SetWeaponLockOnTarget(ped, (CEntity*)pd->m_threatEntity);
							Ped_SetAttack(ped, pd->m_threatEntity);
						}
					}
				}
			}
		} else {
			// Delegate the choice of what to do about the objective of the leader to the C implementation
			switch (PedLogic_FollowLeaderAction(PED(pd->m_leader)->m_objective)) {
				case LEADER_FOLLOW_COPY_OBJECTIVE:
					Ped_SetObjective((CPed*)ped, PED(pd->m_leader)->m_objective);
					pd->m_objectiveTimer = PED(pd->m_leader)->m_objectiveTimer;
					break;
				case LEADER_FOLLOW_GUARD_SPOT:
					Ped_SetObjectiveToPos(ped, OBJECTIVE_GUARD_SPOT, &PVEC(PED(pd->m_leader)->m_vecSpotToGuard));
					pd->m_objectiveTimer = PED(pd->m_leader)->m_objectiveTimer;
					break;
				case LEADER_FOLLOW_COPY_TARGET_PED:
					if (PED(pd->m_leader)->m_pedInObjective) {
						Ped_SetObjectiveEntity((CPed*)ped, PED(pd->m_leader)->m_objective, PED(pd->m_leader)->m_pedInObjective);
						pd->m_objectiveTimer = PED(pd->m_leader)->m_objectiveTimer;
					}
					break;
				case LEADER_FOLLOW_ENTER_CAR:
					if (PED(pd->m_leader)->m_carInObjective) {
						pd->m_leaveCarTimer = (*Timer_GetTimeInMilliseconds()) + 150;
						Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_ENTER_CAR_AS_PASSENGER, PED(pd->m_leader)->m_carInObjective);
						return;
					}
					break;
				case LEADER_FOLLOW_RETURN:
					return;
				case LEADER_FOLLOW_DROP_LEADER:
					pd->m_leader = nil;
					Ped_SetObjective((CPed*)ped, OBJECTIVE_NONE);
					break;
				default:
					Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_GOTO_CHAR_ON_FOOT, pd->m_leader);
					Ped_SetObjectiveTimer(ped, 0);
					break;
			}
		}
	} else if (pd->bInVehicle) {
		if ((!PED(pd->m_leader)->bInVehicle || PED(pd->m_leader)->m_nPedState == PED_EXIT_CAR) && pd->m_objective != OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT) {

			// Delegate the choice of leaving the car to the C implementation
			if (PedLogic_FollowerLeavesCar(PED(pd->m_leader)->m_objective, pd->m_pMyVehicle == PED(pd->m_leader)->m_pMyVehicle || pd->m_pMyVehicle == PED(pd->m_leader)->m_carInObjective)) {
				if (pd->m_pMyVehicle && pd->m_objective != OBJECTIVE_LEAVE_CAR) {
					pd->m_leaveCarTimer = (*Timer_GetTimeInMilliseconds()) + 250;
					Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_LEAVE_CAR, pd->m_pMyVehicle);
				}
			}
		}
	}
}

void
Ped_RestorePreviousObjective(CPed *ped)
{
	CPedData *pd = PED(ped);
	// Restore in C, leaving the car needs the engine
	if (pd->m_objective == OBJECTIVE_NONE)
		return;
	if (PedLogic_RestorePreviousObjective(PED(ped)))
		Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_LEAVE_CAR, pd->m_pMyVehicle);
	pd->bObjectiveCompleted = false;
}

void
Ped_ProcessObjective(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (pd->bClearObjective && (Ped_IsPedInControl((CEntity*)ped) || pd->m_nPedState == PED_DRIVING)) {
		Ped_ClearObjective(ped);
		pd->bClearObjective = false;
	}
	Ped_UpdateFromLeader(ped);

	CVector carOrOurPos;
	CVector targetCarOrHisPos;
	CVector distWithTarget;

	if (pd->m_objective != OBJECTIVE_NONE && (Ped_IsPedInControl((CEntity*)ped) || pd->m_nPedState == PED_DRIVING)) {
		if (pd->bInVehicle) {
			if (!pd->m_pMyVehicle) {
				pd->bInVehicle = false;
				return;
			}
			carOrOurPos = POS(pd->m_pMyVehicle);
		} else {
			carOrOurPos = POS(ped);
		}

		if (pd->m_pedInObjective) {
			if ((PED(pd->m_pedInObjective)->bInVehicle && PED(pd->m_pedInObjective)->m_pMyVehicle) && PED(pd->m_pedInObjective)->m_nPedState != PED_DRAG_FROM_CAR) {
				targetCarOrHisPos = POS(PED(pd->m_pedInObjective)->m_pMyVehicle);
			} else {
				targetCarOrHisPos = POS(pd->m_pedInObjective);
			}
			distWithTarget = VSub(targetCarOrHisPos, carOrOurPos); // rouz edit (Claude)
		} else if (pd->m_carInObjective) {
			targetCarOrHisPos = POS(pd->m_carInObjective);
			distWithTarget = VSub(targetCarOrHisPos, carOrOurPos); // rouz edit (Claude)
		}

		switch (pd->m_objective) {
			case OBJECTIVE_WAIT_ON_FOOT:
				if (pd->m_nPedState == PED_DRIVING)
					pd->m_objective = OBJECTIVE_NONE;
				else {
					Ped_SetIdle((CEntity*)ped);
					if (pd->m_attractor) {
						if (pd->m_objectiveTimer && (*Timer_GetTimeInMilliseconds()) > pd->m_nWaitTimer) {
							PedAttractorManager_BroadcastDeparture(ped, pd->m_attractor);
							pd->m_objectiveTimer = 0;
						}
					} else {
						pd->m_objective = OBJECTIVE_NONE;
						Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
					}
				}
				break;
			case OBJECTIVE_WAIT_ON_FOOT_FOR_COP:
				if (!pd->m_pedInObjective) {
					pd->m_objective = OBJECTIVE_NONE;
					Ped_SetWanderPath(ped, General_GetRandomNumberInRangeFloat(0.f, 8.f));
				} else if (PED(pd->m_pedInObjective)->m_nPedType == PEDTYPE_COP && PED(pd->m_pedInObjective)->m_nPedState == PED_DEAD) {
					pd->m_objective = OBJECTIVE_NONE;
					Ped_SetWanderPath(ped, General_GetRandomNumberInRangeFloat(0.f, 8.f));
					pd->m_pedInObjective = nil;
				}
				break;
			case OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE:
				if (pd->m_leaveCarTimer >= (*Timer_GetTimeInMilliseconds()))
					break;

				if ((pd->bInVehicle && pd->m_pMyVehicle)) {
					Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_LEAVE_CAR, pd->m_pMyVehicle);
					pd->bFleeAfterExitingCar = true;
				} else if (pd->m_nPedState != PED_FLEE_POS) {
					CVector2D fleePos = V2Of(POS(ped));
					Ped_SetFleePosition((CEntity*)ped, (fleePos).x, (fleePos).y, 10000);
					pd->bUsePedNodeSeek = true;
					pd->m_pNextPathNode = nil;
				}
				break;
			case OBJECTIVE_GUARD_SPOT:
			{
				distWithTarget = VSub(PVEC(pd->m_vecSpotToGuard), POS(ped)); // rouz edit (Claude)
				if (pd->m_pedInObjective) {
					Ped_SetLookFlagEntity(ped, (CEntity*)pd->m_pedInObjective, true, false);
					pd->m_pLookTarget = (CEntity*)pd->m_pedInObjective; // rouz edit (Claude)
					References_RegisterReference((CEntity*)pd->m_pLookTarget, ((CEntity **) &pd->m_pLookTarget));
					Ped_TurnBody(ped);
				}
				float distWithTargetSc = VMag(distWithTarget);
				if (2.0f * pd->m_radiusToGuard >= distWithTargetSc) {
					if (pd->m_pedInObjective && PED(pd->m_pedInObjective)->m_nPedState != PED_DEAD) {
						if (distWithTargetSc <= pd->m_radiusToGuard)
							Ped_SetIdle((CEntity*)ped);
						else {
							CVector seekPos = PVEC(pd->m_vecSpotToGuard);
							Ped_SetSeekPos(ped, &seekPos, pd->m_radiusToGuard);
						}
					} else if ((*Timer_GetTimeInMilliseconds()) > pd->m_lookTimer) {
						int threatType = Ped_ScanForThreats(ped);
						Ped_SetLookTimer(ped, General_GetRandomNumberInRangeInt(500, 1500));

						// Second condition is pointless and isn't there in Mobile.
						if (threatType == PED_FLAG_GUN || (threatType == PED_FLAG_EXPLOSION && pd->m_threatEntity) || pd->m_threatEntity) {
							if ((ENT(pd->m_threatEntity)->m_type == ENTITY_TYPE_PED))
								Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_KILL_CHAR_ON_FOOT, pd->m_threatEntity);
						}
					}
				} else {
					CVector seekPos = PVEC(pd->m_vecSpotToGuard);
					Ped_SetSeekPos(ped, &seekPos, pd->m_radiusToGuard);
				}
				break;
			}
			case OBJECTIVE_WAIT_IN_CAR:
				Ped_SetPedState((CEntity*)ped, PED_DRIVING);
				break;
			case OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT:
				Ped_SetPedState((CEntity*)ped, PED_DRIVING);
				break;
			case OBJECTIVE_KILL_CHAR_ANY_MEANS:
			{
				if (pd->m_pedInObjective) {
					// Delegate the decision to flee from the police to the C implementation
					if (PedLogic_FleesFromPoliceHeat(Ped_IsPlayer((CEntity*)pd->m_pedInObjective), pd->m_nPedType == PEDTYPE_COP, pd->CharCreatedBy == MISSION_CHAR,
						Ped_IsPlayer((CEntity*)pd->m_pedInObjective) ? PLAYER(FindPlayerPed())->m_pWanted->m_CurrentCops : 0, pd->bKindaStayInSamePlace)) {

						Ped_SetObjective((CPed*)ped, OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
						break;
					}
					if ((pd->bInVehicle && pd->m_pMyVehicle)) {
						if (VMag(distWithTarget) >= 20.0f || VMagSqr(PVEC(PHYS(pd->m_pMyVehicle)->m_vecMoveSpeed)) >= sq(0.02f)) {

							if (((VEH(pd->m_pMyVehicle)->pDriver == ped && VEH(pd->m_pMyVehicle)->AutoPilot.m_nCarMission == MISSION_NONE) || VEH(pd->m_pMyVehicle)->AutoPilot.m_nCarMission == MISSION_CRUISE)
								&& !VEH(pd->m_pMyVehicle)->m_nGettingInFlags) {
								(ENT(pd->m_pMyVehicle)->m_status = STATUS_PHYSICS);
								VEH(pd->m_pMyVehicle)->AutoPilot.m_nPrevRouteNode = 0;
								if (pd->m_nPedType == PEDTYPE_COP) {
									// Delegate the speed factor for the wanted level to the C implementation
									VEH(pd->m_pMyVehicle)->AutoPilot.m_nCruiseSpeed = PedLogic_PoliceChaseSpeedFactor(Wanted_GetWantedLevel(PLAYER(FindPlayerPed())->m_pWanted)) * (GAME_SPEED_TO_CARAI_SPEED * VEH(pd->m_pMyVehicle)->pHandling->Transmission.fMaxCruiseVelocity);
									VEH(pd->m_pMyVehicle)->AutoPilot.m_nCarMission = CarAI_FindPoliceCarMissionForWantedLevel();
								} else {
									VEH(pd->m_pMyVehicle)->AutoPilot.m_nCruiseSpeed = GAME_SPEED_TO_CARAI_SPEED * VEH(pd->m_pMyVehicle)->pHandling->Transmission.fMaxCruiseVelocity * 0.8f;
									VEH(pd->m_pMyVehicle)->AutoPilot.m_nCarMission = MISSION_RAMPLAYER_FARAWAY;
								}
								VEH(pd->m_pMyVehicle)->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
							}
						} else {
							bool targetHasVeh = PED(pd->m_pedInObjective)->bInVehicle;
							if (!targetHasVeh || targetHasVeh && Vehicle_CanPedExitCar((CVehicle*)PED(pd->m_pedInObjective)->m_pMyVehicle, false)) {
								VEH(pd->m_pMyVehicle)->AutoPilot.m_nCruiseSpeed = 0;
								VEH(pd->m_pMyVehicle)->AutoPilot.m_nCarMission = MISSION_NONE;
								Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_LEAVE_CAR, pd->m_pMyVehicle);
							}
						}
						break;
					}
					if (VMag(distWithTarget) > 30.0f && !pd->bKindaStayInSamePlace) {
						if (pd->m_pMyVehicle) {
							VEH(pd->m_pMyVehicle)->AutoPilot.m_nCruiseSpeed = 0;
							Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_ENTER_CAR_AS_DRIVER, pd->m_pMyVehicle);
						} else {
							float closestVehDist = 60.0f;
							int16 lastVehicle;
							CEntity* vehicles[8];
							World_FindObjectsInRangeP(&POS(ped), ENTER_CAR_MAX_DIST, true, &lastVehicle, 6, vehicles, false, true, false, false, false);
							CVehicle *foundVeh = nil;
							for(int i = 0; i < lastVehicle; i++) {
								CVehicle *nearVeh = (CVehicle*)vehicles[i];
								/*
								Not used.
								CVector vehSpeed = nearVeh->GetSpeed();
								CVector ourSpeed = GetSpeed();
								*/
								CVector vehDistVec = VSub(POS(nearVeh), POS(ped));
								if (VMag(vehDistVec) < closestVehDist && PED(pd->m_pedInObjective)->m_pMyVehicle != nearVeh
									&& Vehicle_CanPedOpenLocks((CVehicle*)nearVeh, ped) && VEH(nearVeh)->m_fHealth > 250.f) {

									foundVeh = nearVeh;
									closestVehDist = VMag(vehDistVec);
								}
							}
							pd->m_pMyVehicle = foundVeh;
							if (pd->m_pMyVehicle) {
								References_RegisterReference((CEntity*)pd->m_pMyVehicle, ((CEntity **) &pd->m_pMyVehicle));
								VEH(pd->m_pMyVehicle)->AutoPilot.m_nCruiseSpeed = 0;
								Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_ENTER_CAR_AS_DRIVER, pd->m_pMyVehicle);
							} else if (!Entity_IsOnScreen((CEntity*)ped)) {
								CVector ourPos = POS(ped);
								int closestNode = PathFind_FindNodeClosestToCoors(&ourPos, PATH_CAR, 20.0f);
								if (closestNode >= 0) {
									int16 colliding;
									World_FindObjectsKindaCollidingP(VTMP(NodePos(&ThePaths.m_pathNodes[closestNode])), 10.0f, true, &colliding, 2, nil, false, true, true, false, false);
									if (!colliding) {
										CZoneInfo zoneInfo;
										int chosenCarClass;
										Zones_GetZoneInfoForTimeOfDay(ZPos(*(&ourPos)), &zoneInfo);
										int chosenModel = CarCtrl_ChooseModel(&zoneInfo, &chosenCarClass);
										CVehicle *newVeh = nil;
										if (chosenModel != -1) {
											if (ModelRegistry_IsBikeModel(chosenModel)) { // rouz edit (ChatGPT)
												// Allocate the hijack target bike without invoking C++ new.
																								// Access raw storage through the C store or pool API
												newVeh = ((CVehicle*)CPool_New(Pools_GetVehiclePool()));
																								assert(newVeh);
												Bike_ConstructInSlot(newVeh, chosenModel, RANDOM_VEHICLE);
											} else {
												// Allocate the hijack target car without invoking C++ new.
																								// Access raw storage through the C store or pool API
												newVeh = ((CVehicle*)CPool_New(Pools_GetVehiclePool()));
																								assert(newVeh);
												Automobile_ConstructInSlot(newVeh, chosenModel, RANDOM_VEHICLE);
											}
										}
										if (newVeh) {
											POS(newVeh) = NodePos(&ThePaths.m_pathNodes[closestNode]);
											POS(newVeh).z += 4.0f;
											Placeable_SetHeading(Entity_GetPlaceable((CEntity*)newVeh), DEGTORAD(200.0f));
											(ENT(newVeh)->m_status = STATUS_ABANDONED);
											VEH(newVeh)->m_nDoorLock = CARLOCK_UNLOCKED;
											World_Add((CEntity*)newVeh);
											pd->m_pMyVehicle = newVeh;
											if (pd->m_pMyVehicle) {
												References_RegisterReference((CEntity*)pd->m_pMyVehicle, ((CEntity **) &pd->m_pMyVehicle));
												VEH(pd->m_pMyVehicle)->AutoPilot.m_nCruiseSpeed = 0;
												Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_ENTER_CAR_AS_DRIVER, pd->m_pMyVehicle);
											}
										}
									}
								}
							}
						}
						break;
					}
				} else {
					Ped_ClearLookFlag(ped);
					pd->bObjectiveCompleted = true;
				}
			}
			case OBJECTIVE_KILL_CHAR_ON_FOOT:
			{
				if (pd->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT && (pd->bInVehicle && pd->m_pMyVehicle)) {
					Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_LEAVE_CAR, pd->m_pMyVehicle);
					break;
				}
				if (!pd->m_pedInObjective || PedLogic_DyingOrDead(PED(pd->m_pedInObjective))) {
					pd->bObjectiveCompleted = true;
					Ped_ClearLookFlag(ped);
					Ped_SetMoveAnim((CEntity*)ped);
					break;
				}
				if (pd->m_pedInObjective) {
					int status;
					if (Weapon_IsTypeMelee(PedWeapon(ped)))
						status = Ped_KillCharOnFootMelee(ped, &carOrOurPos, &targetCarOrHisPos, &distWithTarget);
					else
						status = Ped_KillCharOnFootArmed(ped, &carOrOurPos, &targetCarOrHisPos, &distWithTarget);

					if (status == WATCH_UNTIL_HE_DISAPPEARS)
						return;
					if (status == CANT_ATTACK)
						break;
				}
				Ped_SetMoveAnim((CEntity*)ped);
				break;
			}
			case OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE:
			case OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS:
			{
				if ((pd->bInVehicle && pd->m_pMyVehicle)) {
					if (pd->m_nPedState == PED_DRIVING)
						Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_LEAVE_CAR, pd->m_pMyVehicle);
				} else if (pd->m_nPedState != PED_FLEE_ENTITY) {
					int time;
					if (pd->m_objective == OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS)
						time = 0;
					else
						time = 6000;

					FindPathAndFlee(ped, (CEntity*)pd->m_pedInObjective, time, false);
					if (pd->m_pedStats == PedStats_records[PEDSTAT_FIREMAN])
						pd->bMakeFleeScream = true;
				}
				break;
			}
			case OBJECTIVE_GOTO_CHAR_ON_FOOT:
			case OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING:
			case OBJECTIVE_HASSLE_CHAR:
			{
				if (pd->m_pedInObjective) {
					float safeDistance = 2.0f;
					if (PED(pd->m_pedInObjective)->bInVehicle)
						safeDistance = 3.0f;
					if (pd->m_objective == OBJECTIVE_HASSLE_CHAR)
						safeDistance = 1.0f;

					float distWithTargetSc = VMag(distWithTarget);
					if (pd->m_nPedStateTimer < (*Timer_GetTimeInMilliseconds())) {
						if (distWithTargetSc <= safeDistance) {
							pd->bScriptObjectiveCompleted = true;
							if (pd->m_nPedState != PED_ATTACK) {
								Ped_SetIdle((CEntity*)ped);
								if (pd->m_pLookTarget)
									References_CleanUpOldReference((CEntity*)pd->m_pLookTarget, (&pd->m_pLookTarget));
								pd->m_pLookTarget = (CEntity*)pd->m_pedInObjective; // rouz edit (Claude)
								References_RegisterReference((CEntity*)pd->m_pLookTarget, ((CEntity **) &pd->m_pLookTarget));
								Ped_TurnBody(ped);
							}
							if (distWithTargetSc > 2.0f)
								Ped_SetMoveState((CEntity*)ped, PED(pd->m_pedInObjective)->m_nMoveState);
							else
								Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);

							if (pd->m_objective == OBJECTIVE_HASSLE_CHAR) {
								Ped_Say((CEntity*)ped, SOUND_PED_COP_ASK_FOR_ID);
								Ped_Say((CEntity*)(pd->m_pedInObjective), SOUND_PED_INNOCENT);
								pd->m_leaveCarTimer = (*Timer_GetTimeInMilliseconds()) + 3000;
								PED(pd->m_pedInObjective)->m_leaveCarTimer = (*Timer_GetTimeInMilliseconds()) + 3000;
								Ped_SetObjective((CPed*)ped, OBJECTIVE_WANDER);
								Ped_SetObjective((CPed*)pd->m_pedInObjective, OBJECTIVE_WANDER);
								CVector2D dist = V2Of(VSub(POS(ped), POS(pd->m_pedInObjective))); // rouz edit (Claude)
								pd->m_nPathDir = General_GetNodeHeadingFromVector(dist.x, dist.y);
								PED(pd->m_pedInObjective)->m_nPathDir = General_GetNodeHeadingFromVector(-dist.x, -dist.y);
							}
						} else {
							Ped_SetSeekEntity(ped, (CEntity*)pd->m_pedInObjective, safeDistance);
							if (distWithTargetSc >= 5.0f) {
								if (pd->m_leader && PED(pd->m_leader)->m_nMoveState == PEDMOVE_SPRINT)
									Ped_SetMoveState((CEntity*)ped, PEDMOVE_SPRINT);
								else
									Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);
							} else {
								if (pd->m_leader && PED(pd->m_leader)->m_nMoveState != PEDMOVE_STILL
									&& PED(pd->m_leader)->m_nMoveState != PEDMOVE_NONE) {
									if (Ped_IsPlayer((CEntity*)pd->m_leader)) {
										if (distWithTargetSc >= 3.0f && PLAYER(FindPlayerPed())->m_fMoveSpeed >= 1.3f)
											Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);
										else
											Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
									} else {
										Ped_SetMoveState((CEntity*)ped, PED(pd->m_leader)->m_nMoveState);
									}
								} else if (distWithTargetSc <= 3.0f) {
									Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
								} else {
									Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);
								}
							}
						}
						if (pd->m_objective == OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING && pd->m_nMoveState > PEDMOVE_STILL)
							Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
					}
				} else {
					Ped_SetObjective((CPed*)ped, OBJECTIVE_NONE);
				}
				break;
			}
			case OBJECTIVE_FOLLOW_CHAR_IN_FORMATION:
			{
				if (pd->m_pedInObjective) {
					CVector posToGo = Ped_GetFormationPositionV(ped);
					distWithTarget = VSub(posToGo, carOrOurPos); // rouz edit (Claude)
					Ped_SetSeekPos(ped, &posToGo, 1.0f);
					if (VMag(distWithTarget) <= 3.0f) {
						Ped_SetSeekPos(ped, &posToGo, 1.0f);
						if (pd->m_pedInObjective && PED(pd->m_pedInObjective)->m_nMoveState != PEDMOVE_STILL)
							Ped_SetMoveState((CEntity*)ped, PED(pd->m_pedInObjective)->m_nMoveState);
					} else {
						Ped_SetSeekPos(ped, &posToGo, 1.0f);
						Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);
					}
				} else {
					Ped_SetObjective((CPed*)ped, OBJECTIVE_NONE);
				}
				break;
			}
			case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
			{
				if (pd->m_carInObjective) {
					if (!pd->bInVehicle && VEH(pd->m_carInObjective)->m_nNumPassengers >= VEH(pd->m_carInObjective)->m_nNumMaxPassengers) {
						Ped_RestorePreviousObjective(ped);
						Ped_RestorePreviousState(ped);
						if (Ped_IsPedInControl((CEntity*)ped))
							pd->m_pMyVehicle = nil;

						break;
					}

					if (pd->m_prevObjective == OBJECTIVE_HAIL_TAXI && !AUTO(((CVehicle *)pd->m_carInObjective))->bTaxiLight) {
						Ped_RestorePreviousObjective(ped);
						Ped_ClearObjective(ped);
						Ped_SetWanderPath(ped, (General_GetRandomNumber() & 7));
						pd->bIsRunning = false;
						break;
					}
					if (pd->m_objectiveTimer && pd->m_objectiveTimer < (*Timer_GetTimeInMilliseconds())) {
						if (!PedLogic_EnteringCar(PED(ped))) {
							bool foundSeat = false;
							if ((VEH(pd->m_carInObjective)->m_vehType == VEHICLE_TYPE_BIKE)) {
								if (!VEH(pd->m_carInObjective)->pPassengers[0] && !(VEH(pd->m_carInObjective)->m_nGettingInFlags & (CAR_DOOR_FLAG_RR | CAR_DOOR_FLAG_LR))) {
									pd->m_vehDoor = CAR_DOOR_RR;
									foundSeat = true;
								}
							} else {
								if (VEH(pd->m_carInObjective)->pPassengers[0] || VEH(pd->m_carInObjective)->m_nGettingInFlags & CAR_DOOR_FLAG_RF) {
									if (VEH(pd->m_carInObjective)->pPassengers[1] || VEH(pd->m_carInObjective)->m_nGettingInFlags & CAR_DOOR_FLAG_LR) {
										if (VEH(pd->m_carInObjective)->pPassengers[2] || VEH(pd->m_carInObjective)->m_nGettingInFlags & CAR_DOOR_FLAG_RR) {
											foundSeat = false;
										} else {
											pd->m_vehDoor = CAR_DOOR_RR;
											foundSeat = true;
										}
									} else {
										pd->m_vehDoor = CAR_DOOR_LR;
										foundSeat = true;
									}
								} else {
									pd->m_vehDoor = CAR_DOOR_RF;
									foundSeat = true;
								}
							}
							for (int i = 2; i < VEH(pd->m_carInObjective)->m_nNumMaxPassengers; ++i) {
								if (!VEH(pd->m_carInObjective)->pPassengers[i] && !(VEH(pd->m_carInObjective)->m_nGettingInFlags & CAR_DOOR_FLAG_RF)) {
									pd->m_vehDoor = CAR_DOOR_RF;
									foundSeat = true;
								}
							}
							if (foundSeat) {
								(POS(ped) = Ped_GetPositionToOpenCarDoorV(pd->m_carInObjective, pd->m_vehDoor));
								Ped_SetEnterCar(ped, pd->m_carInObjective, pd->m_vehDoor);
							}
						}
						pd->m_objectiveTimer = 0;
					}
				}
				// fall through
			}
			case OBJECTIVE_ENTER_CAR_AS_DRIVER:
			{
				if (!pd->m_carInObjective || pd->bInVehicle) {
					if (pd->bInVehicle && pd->m_pMyVehicle != pd->m_carInObjective) {
						Ped_SetExitCar(ped, pd->m_pMyVehicle, 0);
					} else {
						pd->bObjectiveCompleted = true;
						pd->bScriptObjectiveCompleted = true;
						Ped_RestorePreviousState(ped);
					}
				} else {
					if (pd->m_leaveCarTimer > (*Timer_GetTimeInMilliseconds())) {
						Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
						break;
					}
					if (Ped_IsPedInControl((CEntity*)ped)) {
						if (pd->m_prevObjective == OBJECTIVE_KILL_CHAR_ANY_MEANS) {
							if (VMag(distWithTarget) < 20.0f) {
								Ped_RestorePreviousObjective(ped);
								Ped_RestorePreviousState(ped);
								return;
							}
							if (pd->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
								if (VEH(pd->m_carInObjective)->pDriver && !Ped_IsPlayer((CEntity*)ped)) {
									if (PED(VEH(pd->m_carInObjective)->pDriver)->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS && VEH(pd->m_carInObjective)->pDriver != pd->m_pedInObjective) {
										Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_ENTER_CAR_AS_PASSENGER, pd->m_carInObjective);
										VEH(pd->m_carInObjective)->bIsBeingCarJacked = false;
									}
								}
							}
						} else if (pd->m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
							if (VEH(pd->m_carInObjective)->pDriver
								&& (pd->CharCreatedBy != MISSION_CHAR || PED(VEH(pd->m_carInObjective)->pDriver)->CharCreatedBy != RANDOM_CHAR)
								) {
								if (PED(VEH(pd->m_carInObjective)->pDriver)->m_nPedType == pd->m_nPedType) {
									Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_ENTER_CAR_AS_PASSENGER, pd->m_carInObjective);
									VEH(pd->m_carInObjective)->bIsBeingCarJacked = false;
								}
							}
						}
						if (Vehicle_IsUpsideDown((CVehicle*)pd->m_carInObjective) && VEH(pd->m_carInObjective)->m_vehType != VEHICLE_TYPE_BIKE) {
							Ped_RestorePreviousObjective(ped);
							Ped_RestorePreviousState(ped);
							return;
						}
						if (!(VEH(pd->m_carInObjective)->m_vehType == VEHICLE_TYPE_BOAT) || pd->m_nPedState == PED_SEEK_IN_BOAT) {
							if (pd->m_nPedState != PED_SEEK_CAR)
								Ped_SetSeekCar(ped, pd->m_carInObjective, 0);
						} else {
							Ped_SetSeekBoatPosition(ped, pd->m_carInObjective);
						}
						if (pd->m_nMoveState == PEDMOVE_STILL && !pd->bVehEnterDoorIsBlocked)
							Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);

						if (pd->m_carInObjective && VEH(pd->m_carInObjective)->m_fHealth > 0.0f) {
							distWithTarget = VSub(POS(pd->m_carInObjective), POS(ped)); // rouz edit (Claude)
							if (!pd->bInVehicle) {
								if ((*Ped_GetEnterCarRangeMultiplierPtr()) * ENTER_CAR_MAX_DIST < VMag(distWithTarget)) {
									if (!VEH(pd->m_carInObjective)->pDriver && !Entity_IsOnScreen((CEntity*)pd->m_carInObjective) && !Entity_IsOnScreen((CEntity*)ped))
										Ped_WarpPedToNearEntityOffScreen(ped, (CEntity*)pd->m_carInObjective); // rouz edit (Claude)

									if (pd->CharCreatedBy != MISSION_CHAR || pd->m_prevObjective == OBJECTIVE_KILL_CHAR_ANY_MEANS
										|| Ped_IsPlayer((CEntity*)ped) && !(Pad_ArePlayerControlsDisabled((Pad_GetPad(0))))) {
										Ped_RestorePreviousObjective(ped);
										Ped_RestorePreviousState(ped);
										if (Ped_IsPedInControl((CEntity*)ped))
											pd->m_pMyVehicle = nil;
									} else {
										Ped_SetIdle((CEntity*)ped);
										Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
									}
								}
							}
						} else if (!pd->bInVehicle) {
							Ped_RestorePreviousObjective(ped);
							Ped_RestorePreviousState(ped);
							if (Ped_IsPedInControl((CEntity*)ped))
								pd->m_pMyVehicle = nil;
						}
					}
				}
				break;
			}
			case OBJECTIVE_DESTROY_OBJECT:
				if (pd->m_pPointGunAt) {
					if (pd->m_nPedState != PED_ATTACK)
						Ped_SetAttack(ped, pd->m_pPointGunAt);
				} else {
					pd->bScriptObjectiveCompleted = true;
					Ped_RestorePreviousObjective(ped);
				}
				break;
			case OBJECTIVE_DESTROY_CAR:
			{
				if (!pd->m_carInObjective) {
					Ped_ClearLookFlag(ped);
					pd->bObjectiveCompleted = true;
					break;
				}
				float distWithTargetSc = VMag(distWithTarget);
				CWeaponInfo *wepInfo = WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType);
				float wepRange = wepInfo->m_fRange;
				pd->m_pLookTarget = (CEntity*)pd->m_carInObjective; // rouz edit (Claude)
				References_RegisterReference((CEntity*)pd->m_pLookTarget, ((CEntity **) &pd->m_pLookTarget));

				pd->m_pSeekTarget = (CEntity*)pd->m_carInObjective; // rouz edit (Claude)
				References_RegisterReference((CEntity*)pd->m_pSeekTarget, ((CEntity**) &pd->m_pSeekTarget));

				Ped_TurnBody(ped);
				if (VEH(pd->m_carInObjective)->m_fHealth <= 0.0f) {
					Ped_ClearLookFlag(ped);
					pd->bScriptObjectiveCompleted = true;
					break;
				}

				if (pd->m_attackTimer < (*Timer_GetTimeInMilliseconds()) && distWithTargetSc < wepRange) {
					// I hope so
					CVector ourHead = MMulV(MAT(ped), V3(0.5f, 0.0f, 0.6f)); // rouz edit (Claude)
					CVector maxShotPos = VSub(POS(pd->m_carInObjective), ourHead); // rouz edit (Claude)
					maxShotPos = VScale(maxShotPos, wepInfo->m_fRange / VMag(maxShotPos)); // rouz edit (Claude)
					maxShotPos = VAdd(maxShotPos, ourHead); // rouz edit (Claude)

					CColPoint foundCol;
					CEntity *foundEnt;

					World_bIncludeDeadPeds = true;
					ProcessLineOfSight(ourHead, maxShotPos, &foundCol, &foundEnt, true, true, true, true, false, true, false, false);
					World_bIncludeDeadPeds = false;
					if (foundEnt == (void*)pd->m_carInObjective) { // rouz edit (Claude)
						Ped_SetAttack(ped, (CEntity*)pd->m_carInObjective); // rouz edit (Claude)
						Ped_SetWeaponLockOnTarget(ped, (CEntity*)pd->m_carInObjective);
						Ped_SetShootTimer(ped, General_GetRandomNumberInRangeInt(500, 2000));
						if (distWithTargetSc > 10.0f && !pd->bKindaStayInSamePlace) {
							Ped_SetAttackTimer(ped, General_GetRandomNumberInRangeInt(2000, 5000));
						} else {
							Ped_SetAttackTimer(ped, General_GetRandomNumberInRangeInt(50, 300));
							Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
						}
					}
				} else if (pd->m_nPedState != PED_ATTACK && !pd->bKindaStayInSamePlace) {
					if (wepRange <= 5.0f) {
						if (Abs(distWithTarget.x) > wepRange || Abs(distWithTarget.y) > wepRange ||
							(distWithTarget.z > -1.0f && distWithTarget.z < 0.3)) {
							Ped_SetSeekEntity(ped, (CEntity*)pd->m_carInObjective, 3.0f);
							Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);
						} else {
							Ped_SetIdle((CEntity*)ped);
						}
					} else {
						float safeDistance = wepRange * 0.25f;

						Ped_SetSeekEntity(ped, (CEntity*)pd->m_carInObjective, safeDistance);
						Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);
					}
				}
				Ped_SetLookFlagEntity(ped, (CEntity*)pd->m_carInObjective, false, false);
				Ped_TurnBody(ped);
				break;
			}
			case OBJECTIVE_GOTO_AREA_ON_FOOT:
			case OBJECTIVE_RUN_TO_AREA:
			case OBJECTIVE_SPRINT_TO_AREA:
			{
				if ((pd->bInVehicle && pd->m_pMyVehicle)) {
					Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_LEAVE_CAR, pd->m_pMyVehicle);
				} else {
					distWithTarget = VSub(PVEC(pd->m_nextRoutePointPos), POS(ped)); // rouz edit (Claude)
					distWithTarget.z = 0.0f;
					if (sq(pd->m_distanceToCountSeekDone) >= VMagSqr(distWithTarget)) {
						pd->bObjectiveCompleted = true;
						pd->bScriptObjectiveCompleted = true;
						Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
					} else if ((*Timer_GetTimeInMilliseconds()) > pd->m_nPedStateTimer || pd->m_nPedState != PED_SEEK_POS) {
						if (pd->bUsePedNodeSeek) {
							CVector bestCoords = V3(0.0f, 0.0f, 0.0f);
							PVEC(pd->m_vecSeekPos) = PVEC(pd->m_nextRoutePointPos);

							if (!pd->m_pNextPathNode) {
								bool found = Ped_FindBestCoordsFromNodes(ped, PVEC(pd->m_vecSeekPos), (&bestCoords));
								if (pd->m_pNextPathNode) {
									// Because it already does that if it finds better coords.
									if (!found) {
										bestCoords = TakeWidthWander(pd->m_pNextPathNode, ed->m_randomSeed);
									}
									if (VMag2D(VSub(bestCoords, POS(ped))) < pd->m_distanceToCountSeekDone) { // rouz edit (Claude)
										pd->m_pNextPathNode = nil;
										pd->bUsePedNodeSeek = false;
									}
								}
							}
							if (pd->m_pNextPathNode)
								PVEC(pd->m_vecSeekPos) = TakeWidthWander(pd->m_pNextPathNode, ed->m_randomSeed);
						}
						CVector seekPos = PVEC(pd->m_vecSeekPos);
						Ped_SetSeekPos(ped, &PVEC(pd->m_vecSeekPos), pd->m_distanceToCountSeekDone);
					}
				}

				break;
			}
			case OBJECTIVE_GUARD_ATTACK:
			{
				if (pd->m_pedInObjective) {
					Ped_SetLookFlagEntity(ped, (CEntity*)pd->m_pedInObjective, true, false);
					pd->m_pLookTarget = (CEntity*)pd->m_pedInObjective; // rouz edit (Claude)
					References_RegisterReference((CEntity*)pd->m_pLookTarget, ((CEntity **) &pd->m_pLookTarget));
					pd->m_lookTimer = pd->m_attackTimer;
					Ped_TurnBody(ped);
					float distWithTargetSc = VMag(distWithTarget);
					if (distWithTargetSc >= 20.0f) {
						Ped_RestorePreviousObjective(ped);
					} else if (pd->m_attackTimer < (*Timer_GetTimeInMilliseconds())) {
						if (pd->m_nPedState != PED_SEEK_ENTITY && distWithTargetSc >= 2.0f) {
							Ped_SetSeekEntity(ped, (CEntity*)pd->m_pedInObjective, 1.0f);
						} else {
							Ped_SetAttack(ped, (CEntity*)pd->m_pedInObjective); // rouz edit (Claude)
							Ped_SetShootTimer(ped, General_GetRandomNumberInRangeFloat(500.0f, 1500.0f));
						}
						Ped_SetAttackTimer(ped, 1000);
					}
				} else {
					Ped_RestorePreviousObjective(ped);
				}
				break;
			}
			case OBJECTIVE_FOLLOW_ROUTE:
				if (Ped_HaveReachedNextPointOnRoute(ped, 1.0f)) {
					int nextPoint = Ped_GetNextPointOnRoute(ped);
					// Copy the C route position into the pedestrian vector
					const PedRouteVector routePosition = PedRoutes_GetPointPosition(nextPoint);
					PVEC(pd->m_nextRoutePointPos) = V3(routePosition.x, routePosition.y, routePosition.z);
				} else {
					CVector seekPos = PVEC(pd->m_nextRoutePointPos);
					Ped_SetSeekPos(ped, &seekPos, 0.8f);
				}
				break;
			case OBJECTIVE_SOLICIT_VEHICLE:
				if (pd->m_carInObjective) {
					if (pd->m_objectiveTimer <= (*Timer_GetTimeInMilliseconds())) {
						if (!pd->bInVehicle) {
							Ped_SetObjective((CPed*)ped, OBJECTIVE_NONE);
							Ped_SetWanderPath(ped, (General_GetRandomNumber() & 7));
							pd->m_objectiveTimer = (*Timer_GetTimeInMilliseconds()) + 10000;
							if (Ped_IsPedInControl((CEntity*)ped))
								pd->m_pMyVehicle = nil;
						}
					} else {
						if (pd->m_nPedState != PED_FLEE_ENTITY && pd->m_nPedState != PED_SOLICIT)
							Ped_SetSeekCar(ped, pd->m_carInObjective, 0);
					}
				} else {
					Ped_RestorePreviousObjective(ped);
					Ped_RestorePreviousState(ped);
					if (Ped_IsPedInControl((CEntity*)ped))
						pd->m_pMyVehicle = nil;
				}
				break;
			case OBJECTIVE_HAIL_TAXI:
				if (!RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_HAILTAXI) && (*Timer_GetTimeInMilliseconds()) > pd->m_nWaitTimer) {
					Ped_Say((CEntity*)ped, SOUND_PED_TAXI_WAIT);
					// Use the complete C animation manager at the original call boundary
					AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_HAILTAXI, 4.0f);
					pd->m_nWaitTimer = (*Timer_GetTimeInMilliseconds()) + 2000;
				}
				break;
			case OBJECTIVE_CATCH_TRAIN:
			{
				if (pd->m_carInObjective) {
					Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_ENTER_CAR_AS_PASSENGER, pd->m_carInObjective);
				} else {
					CVehicle* trainToEnter = nil;
					float closestCarDist = CHECK_NEARBY_THINGS_MAX_DIST;
					CVector pos = POS(ped);
					int16 lastVehicle;
					CEntity* vehicles[8];

					World_FindObjectsInRangeP(&pos, 10.0f, true, &lastVehicle, 6, vehicles, false, true, false, false, false);
					for (int i = 0; i < lastVehicle; i++) {
						CVehicle* nearVeh = (CVehicle*)vehicles[i];
						if ((VEH(nearVeh)->m_vehType == VEHICLE_TYPE_TRAIN)) {
							CVector vehDistVec = VSub(POS(ped), POS(nearVeh)); // rouz edit (Claude)
							float vehDist = VMag(vehDistVec);
							if (vehDist < closestCarDist && PED(pd->m_pedInObjective)->m_pMyVehicle != nearVeh)
							{
								trainToEnter = nearVeh;
								closestCarDist = vehDist;
							}
						}
					}
					if (trainToEnter) {
						pd->m_carInObjective = trainToEnter;
						References_RegisterReference((CEntity*)pd->m_carInObjective, ((CEntity **) &pd->m_carInObjective));
					}
				}
				break;
			}
			case OBJECTIVE_BUY_ICE_CREAM:
				if (pd->m_carInObjective) {
					if (pd->m_nPedState != PED_FLEE_ENTITY && pd->m_nPedState != PED_BUY_ICECREAM && pd->m_nPedState != PED_CHAT)
						Ped_SetSeekCar(ped, pd->m_carInObjective, 0);
				}
				break;
			case OBJECTIVE_STEAL_ANY_CAR:
			case OBJECTIVE_STEAL_ANY_MISSION_CAR:
			{
				if (pd->bInVehicle) {
					pd->bScriptObjectiveCompleted = true;
					Ped_RestorePreviousObjective(ped);
				} else if (pd->m_carJackTimer < (*Timer_GetTimeInMilliseconds())) {
					CVehicle *carToSteal = nil;
					float closestCarDist = (*Ped_GetEnterCarRangeMultiplierPtr()) * ENTER_CAR_MAX_DIST;
					CVector pos = POS(ped);
					int16 lastVehicle;
					CEntity *vehicles[8];

					World_FindObjectsInRangeP(&pos, closestCarDist, true, &lastVehicle, 6, vehicles, false, true, false, false, false);
					for(int i = 0; i < lastVehicle; i++) {
						CVehicle *nearVeh = (CVehicle*)vehicles[i];
						if (pd->m_objective == OBJECTIVE_STEAL_ANY_MISSION_CAR || VEH(nearVeh)->VehicleCreatedBy != MISSION_VEHICLE) {
							if (VMag(PVEC(PHYS(nearVeh)->m_vecMoveSpeed)) <= 0.1f) {
								if (Vehicle_CanPedOpenLocks((CVehicle*)nearVeh, ped)) {
									CVector vehDistVec = VSub(POS(ped), POS(nearVeh)); // rouz edit (Claude)
									float vehDist = VMag(vehDistVec);
									if (vehDist < closestCarDist) {
										carToSteal = nearVeh;
										closestCarDist = vehDist;
									}
								}
							}
						}
					}
					if (carToSteal) {
						Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_ENTER_CAR_AS_DRIVER, carToSteal);
						pd->m_carJackTimer = (*Timer_GetTimeInMilliseconds()) + 5000;
					} else {
						Ped_RestorePreviousObjective(ped);
						Ped_RestorePreviousState(ped);
					}
				}
				break;
			}
			case OBJECTIVE_MUG_CHAR:
			{
				if (pd->m_pedInObjective) {
					if (Ped_IsPlayer((CEntity*)pd->m_pedInObjective) || PED(pd->m_pedInObjective)->bInVehicle || PED(pd->m_pedInObjective)->m_fHealth <= 0.0f) {
						Ped_ClearObjective(ped);
						return;
					}
					if (PED(pd->m_pedInObjective)->m_nMoveState > PEDMOVE_WALK) {
						Ped_ClearObjective(ped);
						return;
					}
					if (PED(pd->m_pedInObjective)->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT && PED(pd->m_pedInObjective)->m_pedInObjective == ped) {
						Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, pd->m_pedInObjective);
						Ped_SetMoveState((CEntity*)ped, PEDMOVE_SPRINT);
						return;
					}
					if (PED(pd->m_pedInObjective)->m_nPedState == PED_FLEE_ENTITY && pd->m_fleeFrom == (void*)ped // rouz edit (Claude)
						|| PED(pd->m_pedInObjective)->m_objective == OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE && PED(pd->m_pedInObjective)->m_pedInObjective == ped) {
						Ped_ClearObjective(ped);
						FindPathAndFlee(ped, (CEntity*)pd->m_pedInObjective, 15000, true);
						return;
					}
					float distWithTargetScSqr = VMagSqr(distWithTarget);
					if (distWithTargetScSqr <= sq(10.0f)) {
						if (distWithTargetScSqr <= sq(1.4f)) {
							CAnimBlendAssociation *reloadAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_PARTIAL_FUCKU);
							pd->m_fRotationDest = General_GetRadianAngleBetweenPoints(
								POS(pd->m_pedInObjective).x, POS(pd->m_pedInObjective).y,
								POS(ped).x, POS(ped).y);

							if (reloadAssoc || !Ped_IsPedShootable(pd->m_pedInObjective)) {
								if (reloadAssoc &&
									// Use the complete C association at the original native operation boundary
									(!AnimAssociation_IsRunning(reloadAssoc) || AnimAssociation_GetProgress(reloadAssoc) > 0.8f)) {
									// Use the complete C animation manager at the original call boundary
									CAnimBlendAssociation *punchAssoc = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_PARTIAL_PUNCH, 8.0f);
									punchAssoc->flags |= ASSOC_DELETEFADEDOUT;
									punchAssoc->flags |= ASSOC_FADEOUTWHENDONE;
									CVector2D offset = V2(distWithTarget.x, distWithTarget.y);
									int dir = Ped_GetLocalDirection((CEntity*)(pd->m_pedInObjective), (offset).x, (offset).y);
									Ped_StartFightDefend((CEntity*)pd->m_pedInObjective, dir, HITLEVEL_HIGH, 5);
									Ped_ReactToAttack((CEntity*)pd->m_pedInObjective, (CEntity*)ped);
									Ped_Say((CEntity*)(pd->m_pedInObjective), SOUND_PED_ROBBED);
									Ped_Say((CEntity*)ped, SOUND_PED_MUGGING);
									pd->bRichFromMugging = true;

									// FIX: ClearObjective() clears m_pedInObjective, so get it before call
									CPed *victim = pd->m_pedInObjective;
									Ped_ClearObjective(ped);
									if (PED(victim)->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT
										|| PED(victim)->m_pedInObjective != ped) {
										FindPathAndFlee(ped, (CEntity*)victim, 15000, true);
										pd->m_nLastPedState = PED_WANDER_PATH;
									} else {
										Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, victim);
										Ped_SetMoveState((CEntity*)ped, PEDMOVE_SPRINT);
										pd->m_nLastPedState = PED_WANDER_PATH;
									}
								}
							} else {
								eWeaponType weaponType = PedWeapon(ped)->m_eWeaponType;
								if (weaponType != WEAPONTYPE_UNARMED && weaponType != WEAPONTYPE_BASEBALLBAT)
									Ped_SetCurrentWeaponType(ped, WEAPONTYPE_UNARMED);

								// Use the complete C animation manager at the original call boundary
								CAnimBlendAssociation *newReloadAssoc = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_PARTIAL_FUCKU, 8.0f);
								newReloadAssoc->flags |= ASSOC_DELETEFADEDOUT;
								newReloadAssoc->flags |= ASSOC_FADEOUTWHENDONE;
							}
						} else {
							Ped_SetSeekEntity(ped, (CEntity*)pd->m_pedInObjective, 1.0f);
							CAnimBlendAssociation *walkAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_WALK);

							if (walkAssoc)
								walkAssoc->speed = 1.3f;
						}
					} else {
						Ped_ClearObjective(ped);
						Ped_SetWanderPath(ped, (General_GetRandomNumber() & 7));
					}
				} else {
					pd->m_objective = OBJECTIVE_NONE;
					Ped_ClearObjective(ped);
				}
			}
			// fall through
			case OBJECTIVE_WANDER:
				if ((*Timer_GetTimeInMilliseconds()) > pd->m_leaveCarTimer && !pd->bInVehicle) {
					pd->m_leaveCarTimer = 0;
					pd->m_objective = OBJECTIVE_NONE;
					Ped_SetWanderPath(ped, pd->m_nPathDir);
				}
				break;
			case OBJECTIVE_LEAVE_CAR_AND_DIE:
			{
				if ((*Timer_GetTimeInMilliseconds()) > pd->m_leaveCarTimer) {
					if ((pd->bInVehicle && pd->m_pMyVehicle)) {
						if (pd->m_nPedState != PED_EXIT_CAR && pd->m_nPedState != PED_DRAG_FROM_CAR && pd->m_nPedState != PED_EXIT_TRAIN) {
							if ((VEH(pd->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BOAT))
								Ped_SetExitBoat(ped, pd->m_pMyVehicle);
							else if (VEH(pd->m_pMyVehicle)->bIsBus)
								Ped_SetExitCar(ped, pd->m_pMyVehicle, 0);
							else {
								eCarNodes doorNode = CAR_DOOR_LF;
								if (VEH(pd->m_pMyVehicle)->pDriver != ped) {
									if (VEH(pd->m_pMyVehicle)->pPassengers[0] == ped) {
										doorNode = CAR_DOOR_RF;
									} else if (VEH(pd->m_pMyVehicle)->pPassengers[1] == ped) {
										doorNode = CAR_DOOR_LR;
									} else if (VEH(pd->m_pMyVehicle)->pPassengers[2] == ped) {
										doorNode = CAR_DOOR_RR;
									}
								}
								Ped_SetBeingDraggedFromCar(ped, pd->m_pMyVehicle, doorNode, false);
							}
						}
					}
				}
				break;
			}
			case OBJECTIVE_GOTO_AREA_ANY_MEANS:
			{
				distWithTarget = VSub(PVEC(pd->m_nextRoutePointPos), POS(ped)); // rouz edit (Claude)
				distWithTarget.z = 0.0f;
				if ((pd->bInVehicle && pd->m_pMyVehicle)) {
					CarAI_GetCarToGoToCoors(pd->m_pMyVehicle, &PVEC(pd->m_nextRoutePointPos));
					CarCtrl_RegisterVehicleOfInterest(pd->m_pMyVehicle);
					if (VMagSqr(distWithTarget) < sq(20.0f)) {
						VEH(pd->m_pMyVehicle)->AutoPilot.m_nCruiseSpeed = 0;
						Ped_ForceStoredObjective(ped, OBJECTIVE_GOTO_AREA_ANY_MEANS);
						Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_LEAVE_CAR, pd->m_pMyVehicle);
					}
					break;
				}
				if (VMag(distWithTarget) > 30.0f) {
					if (pd->m_pMyVehicle) {
						VEH(pd->m_pMyVehicle)->AutoPilot.m_nCruiseSpeed = 0;
					} else {
						float closestVehDist = SQR(60.0f);
						int16 lastVehicle;
						CEntity* vehicles[8];
						// NB: 25.0f in here is prolly a forgotten setting, all other places now use 30.0f (ENTER_CAR_MAX_DIST)
						World_FindObjectsInRangeP(&POS(ped), 25.0f, true, &lastVehicle, 6, vehicles, false, true, false, false, false);
						CVehicle* foundVeh = nil;
						for (int i = 0; i < lastVehicle; i++) {
							CVehicle* nearVeh = (CVehicle*)vehicles[i];
							/*
							Not used.
							CVector vehSpeed = nearVeh->GetSpeed();
							CVector ourSpeed = GetSpeed();
							*/
							CVector vehDistVec = VSub(POS(nearVeh), POS(ped));
							if (VMagSqr(vehDistVec) < closestVehDist && PED(pd->m_pedInObjective)->m_pMyVehicle != nearVeh) {
								foundVeh = nearVeh;
								closestVehDist = VMagSqr(vehDistVec);
							}
						}
						pd->m_pMyVehicle = foundVeh;
						if (pd->m_pMyVehicle) {
							References_RegisterReference((CEntity*)pd->m_pMyVehicle, ((CEntity **) &pd->m_pMyVehicle));
							VEH(pd->m_pMyVehicle)->AutoPilot.m_nCruiseSpeed = 0;
							Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_ENTER_CAR_AS_DRIVER, pd->m_pMyVehicle);
						}
					}
					break;
				}
				// Falls to different objectives in III and VC
#ifdef FIX_BUGS
				break;
#else
				// fall through
#endif
			}
			case OBJECTIVE_GOTO_SEAT_ON_FOOT:
			case OBJECTIVE_GOTO_ATM_ON_FOOT:
			case OBJECTIVE_GOTO_BUS_STOP_ON_FOOT:
			case OBJECTIVE_GOTO_PIZZA_ON_FOOT:
			case OBJECTIVE_GOTO_SHELTER_ON_FOOT:
			case OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT:
				if ((*Timer_GetTimeInMilliseconds()) > pd->m_objectiveTimer) {
					pd->m_objectiveTimer = 0;
					if (pd->m_attractor)
						PedAttractorManager_DeRegisterPed(ped, pd->m_attractor);
				} else {
					CVector distance = VSub(PVEC(pd->m_nextRoutePointPos), POS(ped)); // rouz edit (Claude)
					distance.z = 0.0f;
					if (pd->m_objective == OBJECTIVE_GOTO_SHELTER_ON_FOOT) {
						if (pd->m_nMoveState == PEDMOVE_RUN && VMagSqr(distance) < SQR(2.0f)) {
							Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
							pd->bIsRunning = false;
						}
						if (Weather_Rain < 0.2f && pd->m_attractor) {
							PedAttractorManager_DeRegisterPed(ped, pd->m_attractor);
							return;
						}
					}
					else if (pd->m_objective == OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT) {
						if (pd->m_nMoveState == PEDMOVE_RUN && VMagSqr(distance) < SQR(4.0f)) {
							Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
							pd->bIsRunning = false;
						}
						CVehicle* pIceCreamVan = PedAttractorManager_GetIceCreamVanForEffect((pd->m_attractor)->p2dEffect);
						if (0.01f * (*Timer_GetTimeStep()) * 5.0f < PHYS(pIceCreamVan)->m_fDistanceTravelled) {
							PedAttractorManager_DeRegisterPed(ped, pd->m_attractor);
							return;
						}
						if (!VEH(pIceCreamVan)->pDriver ||
							!Ped_IsPlayer((CEntity*)VEH(pIceCreamVan)->pDriver) ||
							PED(VEH(pIceCreamVan)->pDriver)->m_nPedState == PED_ARRESTED ||
							PED(VEH(pIceCreamVan)->pDriver)->m_nPedState == PED_DEAD) {
							PedAttractorManager_DeRegisterPed(ped, pd->m_attractor);
							return;
						}
						if (!VEH(pIceCreamVan)->m_bSirenOrAlarm) {
							PedAttractorManager_DeRegisterPed(ped, pd->m_attractor);
							return;
						}
						if (ENT(pIceCreamVan)->m_status == STATUS_WRECKED) {
							PedAttractorManager_DeRegisterPed(ped, pd->m_attractor);
							return;
						}
					}
					if (sq(pd->m_distanceToCountSeekDone) < VMagSqr(distance)) {
						if ((*Timer_GetTimeInMilliseconds()) > pd->m_nPedStateTimer || pd->m_nPedState != PED_SEEK_POS) {
							PVEC(pd->m_vecSeekPos) = PVEC(pd->m_nextRoutePointPos);
							Ped_SetSeekPos(ped, &PVEC(pd->m_vecSeekPos), pd->m_distanceToCountSeekDone);
						}
					}
					else {
						if (!pd->bReachedAttractorHeadingTarget) {
							// Delegate the new heading of the attractor to the C implementation
							pd->m_attractorHeading = PedLogic_AttractorHeading(pd->m_fRotationCur, pd->m_attractorHeading);
							pd->m_fRotationDest = pd->m_attractorHeading;
							pd->m_headingRate = 3.5f;
							pd->bReachedAttractorHeadingTarget = true;
							pd->bTurnedAroundOnAttractor = false;
						}
						// Delegate the heading check to the C implementation
						if (PedLogic_NotFacingAttractor(pd->m_fRotationCur, pd->m_attractorHeading, pd->m_acceptableHeadingOffset))
							Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
						else {
							pd->m_fRotationDest = pd->m_fRotationCur;
							pd->bReachedAttractorHeadingTarget = false;
							pd->bObjectiveCompleted = true;
							pd->bScriptObjectiveCompleted = true;
							Ped_RestoreHeadingRate(ped);
							PedAttractorManager_BroadcastArrival(ped, pd->m_attractor);
							if (PedAttractorManager_IsAtHeadOfQueue(ped, pd->m_attractor)) {
								switch (pd->m_objective) {
								case OBJECTIVE_GOTO_SEAT_ON_FOOT:
									if (!pd->bTurnedAroundOnAttractor) {
										Ped_ClearObjective(ped);
										Ped_SetWaitState((CEntity*)ped, WAITSTATE_SIT_DOWN, 0);
									}
									else {
										Ped_ClearObjective(ped);
										Ped_SetWaitState((CEntity*)ped, WAITSTATE_SIT_DOWN_RVRS, 0);
									}
									break;
								case OBJECTIVE_GOTO_ATM_ON_FOOT:
									Ped_ClearObjective(ped);
									Ped_SetWaitState((CEntity*)ped, WAITSTATE_USE_ATM, 0);
									break;
								case OBJECTIVE_GOTO_BUS_STOP_ON_FOOT:
									Ped_ClearObjective(ped);
									Ped_SetObjective((CPed*)ped, OBJECTIVE_WAIT_ON_FOOT_AT_BUS_STOP);
									break;
								case OBJECTIVE_GOTO_PIZZA_ON_FOOT:
									Ped_ClearObjective(ped);
									pd->m_prevObjective = OBJECTIVE_NONE;
									Ped_SetObjective((CPed*)ped, OBJECTIVE_WAIT_ON_FOOT);
									pd->m_objectiveTimer = (*Timer_GetTimeInMilliseconds()) + PedAttractor_GetHeadOfQueueWaitTime(pd->m_attractor);
									break;
								case OBJECTIVE_GOTO_SHELTER_ON_FOOT:
									pd->m_prevObjective = OBJECTIVE_NONE;
									Ped_SetObjective((CPed*)ped, OBJECTIVE_WAIT_ON_FOOT_AT_SHELTER);
									break;
								case OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT:
									pd->m_prevObjective = OBJECTIVE_NONE;
									Ped_SetObjective((CPed*)ped, OBJECTIVE_WAIT_ON_FOOT_AT_ICE_CREAM_VAN);
									break;
								}
							} else {
								pd->m_prevObjective = OBJECTIVE_NONE;
								Ped_SetObjective((CPed*)ped, OBJECTIVE_WAIT_ON_FOOT);
								pd->m_objectiveTimer = 0;
							}
						}
					}
				}
				return;
			case OBJECTIVE_FLEE_CAR:
				if (!pd->bInVehicle && pd->m_nPedState != PED_FLEE_ENTITY && pd->m_pMyVehicle) {
					Ped_RestorePreviousObjective(ped);
					Ped_SetFleeEntity((CEntity*)ped, (CEntity*)pd->m_pMyVehicle, 6000);
					break;
				}
				// fall through
			case OBJECTIVE_LEAVE_CAR:
				if ((*Timer_GetTimeInMilliseconds()) > pd->m_leaveCarTimer) {
					if ((pd->bInVehicle && pd->m_pMyVehicle) &&
						(FindPlayerPed() != (void*)ped || !Pad_GetAccelerate(Pad_GetPad(0)) || pd->bBusJacked)) { // rouz edit (Claude)

						if (pd->m_nPedState != PED_EXIT_CAR && pd->m_nPedState != PED_DRAG_FROM_CAR && pd->m_nPedState != PED_EXIT_TRAIN
							&& (pd->m_nPedType != PEDTYPE_COP
								|| (VEH(pd->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BOAT)
								|| VMagSqr2D(PVEC(PHYS(pd->m_pMyVehicle)->m_vecMoveSpeed)) < sq(0.005f))) {
#ifdef GTA_TRAIN
							if ((VEH(pd->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_TRAIN))
								Ped_SetExitTrain(ped, pd->m_pMyVehicle);
							else
#endif
							if ((VEH(pd->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BOAT))
								Ped_SetExitBoat(ped, pd->m_pMyVehicle);
							else
								Ped_SetExitCar(ped, pd->m_pMyVehicle, 0);
						}
					} else {
						Ped_RestorePreviousObjective(ped);
					}
				}
				if (pd->bHeldHostageInCar) {
					if (TheScripts_IsPlayerOnAMission()) {
						CVehicle *playerVeh = FindPlayerVehicle();
						if (playerVeh && Vehicle_IsPassengerPed((CVehicle*)playerVeh, ped)) {
							if (pd->m_leaveCarTimer != 0)
								pd->m_leaveCarTimer = 0;
						}
					}
				}
				break;
			case OBJECTIVE_AIM_GUN_AT:
				if (pd->m_pedInObjective) {
					if (!pd->bObstacleShowedUpDuringKillObjective)
						Ped_SetPointGunAt(ped, (CEntity*)pd->m_pedInObjective); // rouz edit (Claude)

					if (pd->m_nMoveState == PEDMOVE_STILL && Ped_IsPedInControl((CEntity*)ped)) {
						Ped_SetLookFlagEntity(ped, (CEntity*)pd->m_pedInObjective, false, false);
						Ped_TurnBody(ped);
					}
				} else {
					Ped_ClearObjective(ped);
				}
				break;
			case OBJECTIVE_WAIT_ON_FOOT_AT_SHELTER:
				Ped_SetIdle((CEntity*)ped);
				if (pd->m_attractor && Weather_Rain < 0.2f)
					PedAttractorManager_DeRegisterPed(ped, pd->m_attractor);
				break;
			case OBJECTIVE_KILL_CHAR_ON_BOAT:
				Ped_SetPedStats(ped, PEDSTAT_TOUGH_GUY);
				if (pd->bInVehicle) {
					if (pd->m_pedInObjective && PED(pd->m_pedInObjective)->m_pCurrentPhysSurface != (void*)pd->m_pMyVehicle) { // rouz edit (Claude)
						pd->bObjectiveCompleted = true;
						Ped_ClearObjective(ped);
						CarCtrl_SwitchVehicleToRealPhysics(pd->m_pMyVehicle);
						VEH(pd->m_pMyVehicle)->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
						VEH(pd->m_pMyVehicle)->AutoPilot.m_nCruiseSpeed = GAME_SPEED_TO_CARAI_SPEED * VEH(pd->m_pMyVehicle)->pHandling->Transmission.fMaxCruiseVelocity;
						(ENT(pd->m_pMyVehicle)->m_status = STATUS_PHYSICS);
					} else {
						Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_LEAVE_CAR, pd->m_pMyVehicle);
					}
				} else if (pd->m_pedInObjective && !PedLogic_DyingOrDead(PED(pd->m_pedInObjective)) &&
					(!pd->m_pCurrentPhysSurface || !PED(pd->m_pedInObjective)->m_pCurrentPhysSurface ||
						PED(pd->m_pedInObjective)->m_pCurrentPhysSurface == pd->m_pCurrentPhysSurface)) {

					CBoat *boatWeAreOn = nil;
					if (pd->m_pCurrentPhysSurface && (ENT(pd->m_pCurrentPhysSurface)->m_type == ENTITY_TYPE_VEHICLE) && (VEH(((CVehicle*)pd->m_pCurrentPhysSurface))->m_vehType == VEHICLE_TYPE_BOAT))
						boatWeAreOn = (CBoat*)pd->m_pCurrentPhysSurface;

					if (boatWeAreOn) {
						Ped_SetObjectiveToPos(ped, OBJECTIVE_RUN_TO_AREA, VTMP(VSub(POS(boatWeAreOn), VScale(FWD(boatWeAreOn), 10.f)))); // rouz edit (Claude)
					} else if (pd->m_pedInObjective) {
						Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS, pd->m_pedInObjective);
					}
					Ped_SetMoveAnim((CEntity*)ped);
				} else {
					Ped_ClearLookFlag(ped);
					Ped_SetMoveAnim((CEntity*)ped);
					if (pd->m_pCurrentPhysSurface && (ENT(pd->m_pCurrentPhysSurface)->m_type == ENTITY_TYPE_VEHICLE))
						Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_ENTER_CAR_AS_DRIVER, pd->m_pCurrentPhysSurface);
				}
				break;
			case OBJECTIVE_SOLICIT_FOOT:
				if (pd->m_pedInObjective) {
					if (pd->m_objectiveTimer < (*Timer_GetTimeInMilliseconds()))
						pd->bScriptObjectiveCompleted = true;
				} else {
					pd->bScriptObjectiveCompleted = true;
				}
				break;
			case OBJECTIVE_WAIT_ON_FOOT_AT_BUS_STOP:
				Ped_SetIdle((CEntity*)ped);
				if (pd->m_attractor) {
					float left = POS(ped).x - 10.0f;
					float right = POS(ped).x + 10.0f;
					float top = POS(ped).y - 10.0f;
					float bottom = POS(ped).y + 10.0f;
					// Delegate the range of sectors to the C implementation
					int xstart, xend, ystart, yend;
					World_ClampSectorRange(World_GetSectorIndexX(left), World_GetSectorIndexX(right), NUMSECTORS_X, &xstart, &xend);
					World_ClampSectorRange(World_GetSectorIndexY(top), World_GetSectorIndexY(bottom), NUMSECTORS_Y, &ystart, &yend);
					assert(xstart <= xend);
					assert(ystart <= yend);

					float minDistance = SQR(10.0f);
					CVehicle* pBus = nil;

					for (int y = ystart; y <= yend; y++) {
						for (int x = xstart; x <= xend; x++) {
							CSector* s = World_GetSector(x, y);
							for (CPtrNode* pNode = s->m_lists[ENTITYLIST_VEHICLES].first; pNode != nil; pNode = pNode->next) {
								CEntity* pEntity = (CEntity*)pNode->item;
								if (!(ENT(pEntity)->m_type == ENTITY_TYPE_VEHICLE))
									continue;
								CVehicle* pVehicle = (CVehicle*)pEntity;
								if (!VEH(pVehicle)->bIsBus)
									continue;
								if (VMagSqr(PVEC(PHYS(pVehicle)->m_vecMoveSpeed)) >= SQR(0.005f))
									continue;
								float distanceSq = VMagSqr(VSub(POS(ped), POS(pVehicle))); // rouz edit (Claude)
								if (distanceSq < minDistance) {
									minDistance = distanceSq;
									pBus = pVehicle;
								}
							}
						}
					}

					if (pBus) {
						if (VEH(pBus)->m_nNumPassengers >= VEH(pBus)->m_nNumMaxPassengers - 1)
							Ped_SetObjective((CPed*)ped, OBJECTIVE_WAIT_ON_FOOT);
						else {
							PedAttractorManager_DeRegisterPed(ped, pd->m_attractor);
							Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_ENTER_CAR_AS_PASSENGER, pBus);
							pd->bDontDragMeOutCar = true;
							pd->bRemoveMeWhenIGotIntoCar = true;
							CPlayerPed *player = FindPlayerPed();
							if (Vehicle_IsPassengerPed((CVehicle*)pBus, (CPed*)player) || Vehicle_IsDriverPed((CVehicle*)pBus, (CPed*)player)) { // rouz edit (Claude)
								pd->bCollectBusFare = true;
							}
						}
					}
				}
				break;
			case OBJECTIVE_WAIT_ON_FOOT_AT_ICE_CREAM_VAN:
			{
				Ped_SetIdle((CEntity*)ped);
				CVehicle* pIceCreamVan = PedAttractorManager_GetIceCreamVanForEffect((pd->m_attractor)->p2dEffect);
				if (pd->m_attractor && pd->m_nWaitState != WAITSTATE_PLAYANIM_CHAT && pIceCreamVan && VEH(pIceCreamVan)->pDriver && Ped_IsPlayer((CEntity*)VEH(pIceCreamVan)->pDriver)) {
					int time = 5000;
					Ped_SetWaitState((CEntity*)ped, WAITSTATE_PLAYANIM_CHAT, (&time));
					break;
				}
				if (!pd->m_attractor)
					break;
				CVehicle* pVan = PedAttractorManager_GetIceCreamVanForEffect((pd->m_attractor)->p2dEffect);
				if (!pVan)
					break;
				if (0.01f * (*Timer_GetTimeStep()) * 5.0f < PHYS(pVan)->m_fDistanceTravelled) {
					PedAttractorManager_DeRegisterPed(ped, pd->m_attractor);
					break;
				}
				if (!VEH(pVan)->pDriver || !Ped_IsPlayer((CEntity*)VEH(pVan)->pDriver) || PED(VEH(pVan)->pDriver)->m_nPedState == PED_ARRESTED || PED(VEH(pVan)->pDriver)->m_nPedState == PED_DEAD) {
					PedAttractorManager_DeRegisterPed(ped, pd->m_attractor);
					break;
				}
				if (!VEH(pVan)->m_bSirenOrAlarm) {
					PedAttractorManager_DeRegisterPed(ped, pd->m_attractor);
					return; // Why?
				}
				if (ENT(pVan)->m_status == STATUS_WRECKED) {
					PedAttractorManager_DeRegisterPed(ped, pd->m_attractor);
					return; // Why?
				}
				break;
			}
		}
		if (pd->bObjectiveCompleted
			|| pd->m_objectiveTimer > 0 && (*Timer_GetTimeInMilliseconds()) > pd->m_objectiveTimer) {
			Ped_RestorePreviousObjective(ped);
			if (pd->m_objectiveTimer > (*Timer_GetTimeInMilliseconds()) || !pd->m_objectiveTimer)
				pd->m_objectiveTimer = (*Timer_GetTimeInMilliseconds()) - 1;

			if (pd->CharCreatedBy != RANDOM_CHAR || pd->bInVehicle) {
				if (Ped_IsPedInControl((CEntity*)ped))
					Ped_RestorePreviousState(ped);
			} else {
				Ped_SetWanderPath(ped, (General_GetRandomNumber() & 7));
			}
			Ped_ClearAimFlag(ped);
			Ped_ClearLookFlag(ped);
		}
	}
}

void
Ped_SetFollowRoute(CPed *ped, int16 currentPoint, int16 routeType)
{
	CPedData *pd = PED(ped);
	pd->m_routeLastPoint = currentPoint;
	pd->m_routeType = routeType;
	pd->m_routePointsBeingPassed = 1;
	pd->m_routePointsPassed = 0;
	pd->m_objective = OBJECTIVE_FOLLOW_ROUTE;
	pd->m_routeStartPoint = PedRoutes_GetRouteStart(currentPoint);
	// Copy the C route position into the pedestrian vector
	const PedRouteVector routePosition = PedRoutes_GetPointPosition(Ped_GetNextPointOnRoute(ped));
	PVEC(pd->m_nextRoutePointPos) = V3(routePosition.x, routePosition.y, routePosition.z);
}

int
Ped_GetNextPointOnRoute(CPed *ped)
{
	// Delegate to the C implementation
	return PedLogic_GetNextPointOnRoute(PED(ped));
}

bool
Ped_HaveReachedNextPointOnRoute(CPed *ped, float distToCountReached)
{
	// Delegate to the C implementation
	return PedLogic_HaveReachedNextPointOnRoute(PED(ped), POS(ped).x, POS(ped).y, distToCountReached);
}

bool
Ped_CanSeeEntity(CEntity *pedEnt, CEntity *entity, float threshold)
{
	CPed *ped = (CPed*)pedEnt;
	CPedData *pd = PED(ped);
	// Delegate to the C implementation
	return PedLogic_CanSeeEntity(pd->m_fRotationCur, POS(entity).x, POS(entity).y, POS(ped).x, POS(ped).y, threshold);
}

// Only used while deciding which gun ped should switch to, if no ammo left.
bool
Ped_SelectGunIfArmed(CPed *ped)
{
	CPedData *pd = PED(ped);
	for (int i = 0; i < TOTAL_WEAPON_SLOTS; i++) {
		if ((pd->m_weapons[i]).m_nAmmoTotal > 0) {
			eWeaponType weaponType = (pd->m_weapons[i]).m_eWeaponType;

			if (weaponType == WEAPONTYPE_COLT45 || weaponType == WEAPONTYPE_UZI || weaponType == WEAPONTYPE_MP5 || weaponType == WEAPONTYPE_M4 ||
				weaponType == WEAPONTYPE_COLT45 || weaponType == WEAPONTYPE_PYTHON || weaponType == WEAPONTYPE_SHOTGUN ||
				weaponType == WEAPONTYPE_SPAS12_SHOTGUN || weaponType == WEAPONTYPE_STUBBY_SHOTGUN ||
				weaponType == WEAPONTYPE_ROCKETLAUNCHER || weaponType == WEAPONTYPE_SNIPERRIFLE || weaponType == WEAPONTYPE_FLAMETHROWER) {
				Ped_SetCurrentWeaponSlot(ped, i);
				return true;
			}
		}
	}
	Ped_SetCurrentWeaponType(ped, WEAPONTYPE_UNARMED);
	return false;
}
void
Ped_ReactToPointGun(CEntity *pedEnt, CEntity *entWithGun)
{
	CPed *ped = (CPed*)pedEnt;
	CPedData *pd = PED(ped);
	CPed *pedWithGun = (CPed*)entWithGun;
	int waitTime;

	// Delegate the conditions for ignoring the gun to the C implementation
	if (PedLogic_IgnoresPointGun(Ped_IsPlayer((CEntity*)ped), Ped_IsPedInControl((CEntity*)ped), pd->CharCreatedBy == MISSION_CHAR && !pd->bCrouchWhenScared, pd->m_leader == pedWithGun, pd->m_nWaitState == WAITSTATE_PLAYANIM_HANDSUP || pd->m_nWaitState == WAITSTATE_PLAYANIM_HANDSCOWER, VMagSqr2D(VSub(POS(ped), POS(pedWithGun))), pd->m_nPedType == PEDTYPE_GANG7 && pedWithGun == (void*)(FindPlayerPed()))) // rouz edit (Claude)
		return;

	if (pd->m_leader) {
		if (FindPlayerPed() == (void*)pd->m_leader) // rouz edit (Claude)
			return;

		Ped_ClearLeader(ped);
	}
	if (pd->m_pedStats->m_flags & STAT_GUN_PANIC
		&& (pd->m_nPedState != PED_ATTACK || Weapon_IsTypeMelee(PedWeapon(ped)))
		&& pd->m_nPedState != PED_FLEE_ENTITY && pd->m_nPedState != PED_AIM_GUN) {

		waitTime = General_GetRandomNumberInRangeInt(3000, 6000);
		Ped_SetWaitState((CEntity*)ped, WAITSTATE_PLAYANIM_HANDSCOWER, (&waitTime));
		Ped_Say((CEntity*)ped, SOUND_PED_HANDS_COWER);
		pd->m_pLookTarget = (CEntity*)pedWithGun; // rouz edit (Claude)
		References_RegisterReference((CEntity*)pd->m_pLookTarget, ((CEntity **) &pd->m_pLookTarget));
		Ped_SetMoveState((CEntity*)ped, PEDMOVE_NONE);

	} else if (pd->m_nPedType != PED(pedWithGun)->m_nPedType) {
		if (Ped_IsGangMember(ped) || pd->m_nPedType == PEDTYPE_EMERGENCY || pd->m_nPedType == PEDTYPE_FIREMAN) {
			Ped_RegisterThreatWithGangPeds(ped, (CEntity*)pedWithGun); // rouz edit (Claude)
		}

		if (pd->m_nPedType == PEDTYPE_COP) {
			if (Ped_IsPlayer((CEntity*)pedWithGun)) {
				Wanted_SetWantedLevelNoDrop(PLAYER(((CPlayerPed*)pedWithGun))->m_pWanted,2);
				if (pd->bCrouchWhenShooting || pd->bKindaStayInSamePlace) {
					Ped_SetDuck(ped, General_GetRandomNumberInRangeInt(1000, 3000), false);
					return;
				}
			}
		}

		if (pd->m_nPedType != PEDTYPE_COP
			&& (pd->m_nPedState != PED_ATTACK || Weapon_IsTypeMelee(PedWeapon(ped)))
			&& (pd->m_nPedState != PED_FLEE_ENTITY || Ped_IsPlayer((CEntity*)pedWithGun) && pd->m_fleeFrom != (void*)pedWithGun) // rouz edit (Claude)
			&& pd->m_nPedState != PED_AIM_GUN && pd->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT) {

			waitTime = General_GetRandomNumberInRangeInt(3000, 6000);
			Ped_SetWaitState((CEntity*)ped, WAITSTATE_PLAYANIM_HANDSUP, (&waitTime));
			Ped_Say((CEntity*)ped, SOUND_PED_HANDS_UP);
			pd->m_pLookTarget = (CEntity*)pedWithGun; // rouz edit (Claude)
			References_RegisterReference((CEntity*)pd->m_pLookTarget, ((CEntity **) &pd->m_pLookTarget));
			Ped_SetMoveState((CEntity*)ped, PEDMOVE_NONE);
			if (pd->m_nPedState == PED_FLEE_ENTITY) {
				pd->m_fleeFrom = (CEntity*)pedWithGun; // rouz edit (Claude)
				References_RegisterReference((CEntity*)pd->m_fleeFrom, ((CEntity **) &pd->m_fleeFrom));
			}

			if (FindPlayerPed() == (void*)pedWithGun && pd->bRichFromMugging) { // rouz edit (Claude)
				int money = General_GetRandomNumberInRangeInt(100, 300);
				// Delegate to the C implementation
				int pickupCount, moneyPerPickup;
				PedLogic_MuggingPickups(money, &pickupCount, &moneyPerPickup);

				for (int i = 0; i < pickupCount; i++) {
					// Delegate the offsets on the ring to the C implementation shared with the pickups of dead peds
					float pickupX = Pickups_DeadPedRingOffset(General_GetRandomNumber(), false) + POS(ped).x;
					float pickupY = Pickups_DeadPedRingOffset(General_GetRandomNumber(), true) + POS(ped).y;
					bool found = false;
					float groundZ = World_FindGroundZFor3DCoord(pickupX, pickupY, POS(ped).z, &found) + 0.5f;
					if (found) {
						Pickups_GenerateNewOneEx(V3(pickupX, pickupY, groundZ), MI_MONEY, PICKUP_MONEY, moneyPerPickup + (General_GetRandomNumber() & 7), 0, false, nil);
					}
				}
				pd->bRichFromMugging = false;
			}
		}
	}
}

void
Ped_ReactToAttack(CEntity *pedEnt, CEntity *attacker)
{
	CPed *ped = (CPed*)pedEnt;
	CPedData *pd = PED(ped);
	// The decision is made in C from the facts below, the effects are applied here
	PedReactToAttackInput in;
	CPed *attackerPed = (ENT(attacker)->m_type == ENTITY_TYPE_PED) ? (CPed*)attacker : nil;
	in.isPlayer = Ped_IsPlayer((CEntity*)ped);
	in.attackerIsPed = (ENT(attacker)->m_type == ENTITY_TYPE_PED);
	in.isGang7 = pd->m_nPedType == PEDTYPE_GANG7;
	in.attackerIsPlayer = attackerPed && Ped_IsPlayer((CEntity*)attackerPed);
	in.pedStateIsFall = pd->m_nPedState == PED_FALL;
	in.driverBranch = pd->m_nPedState == PED_DRIVING && (pd->bInVehicle && pd->m_pMyVehicle)
		&& (VEH(pd->m_pMyVehicle)->pDriver == ped || VEH(pd->m_pMyVehicle)->pDriver && PED(VEH(pd->m_pMyVehicle)->pDriver)->m_nPedState == PED_DRIVING && PED(VEH(pd->m_pMyVehicle)->pDriver)->m_objective != OBJECTIVE_LEAVE_CAR_AND_DIE);
	in.driverSwitchApplies = in.driverBranch && VEH(pd->m_pMyVehicle)->VehicleCreatedBy == RANDOM_VEHICLE
		&& (ENT(pd->m_pMyVehicle)->m_status == STATUS_SIMPLE || ENT(pd->m_pMyVehicle)->m_status == STATUS_PHYSICS)
		&& VEH(pd->m_pMyVehicle)->AutoPilot.m_nCarMission == MISSION_CRUISE;
	in.controllable = Ped_IsPedInControl((CEntity*)ped) || pd->m_nPedState == PED_DRIVING;
	in.respondsToThreats = pd->CharCreatedBy != MISSION_CHAR || pd->bRespondsToThreats;
	in.notFollowingLeader = pd->m_leader != (void*)attacker && (!pd->m_leader || FindPlayerPed() != (void*)pd->m_leader); // rouz edit (Claude)
	in.notAllowedToDuck = pd->bNotAllowedToDuck;
	in.attackerMelee = attackerPed && Weapon_IsTypeMelee(PedWeapon(attackerPed));
	in.crouchOrStay = pd->bCrouchWhenShooting || pd->bKindaStayInSamePlace;
	in.stripper = pd->m_nWaitState == WAITSTATE_STRIPPER;
	in.fearOk = attackerPed && pd->m_pedStats->m_fear <= 100 - PED(attackerPed)->m_pedStats->m_temper;
	in.statsDiffer = attackerPed && pd->m_pedStats != PED(attackerPed)->m_pedStats;
	in.gangOrEmergency = Ped_IsGangMember(ped) || pd->m_nPedType == PEDTYPE_EMERGENCY || pd->m_nPedType == PEDTYPE_FIREMAN;
	in.selfMelee = Weapon_IsTypeMelee(PedWeapon(ped));

	bool registerThreat, sayFleeRun;
	switch (PedLogic_ReactToAttack(&in, &registerThreat, &sayFleeRun)) {
	case PED_REACT_INFORM_GANG_AND_LOOK:
		Ped_InformMyGangOfAttack(ped, attacker);
		Ped_SetLookFlagEntity(ped, (CEntity*)attacker, true, false);
		Ped_SetLookTimer(ped, 700);
		break;
	case PED_REACT_GANG7_FALL:
		Ped_SetFall((CPed*)ped, 15000, (AnimationId)(ANIM_STD_KO_FRONT + General_GetRandomNumberInRangeInt(0, 5)), 0);
		break;
	case PED_REACT_DRIVER_SWITCH_PHYSICS:
		CarCtrl_SwitchVehicleToRealPhysics(pd->m_pMyVehicle);
		VEH(pd->m_pMyVehicle)->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
		VEH(pd->m_pMyVehicle)->AutoPilot.m_nCruiseSpeed = GAME_SPEED_TO_CARAI_SPEED * VEH(pd->m_pMyVehicle)->pHandling->Transmission.fMaxCruiseVelocity;
		(ENT(pd->m_pMyVehicle)->m_status = STATUS_PHYSICS);
		break;
	case PED_REACT_COVER_TIMER:
		pd->m_duckAndCoverTimer = (*Timer_GetTimeInMilliseconds());
		break;
	case PED_REACT_DUCK:
		Ped_SetDuck(ped, General_GetRandomNumberInRangeInt(1000,3000), false);
		break;
	case PED_REACT_STRIPPER_KILL:
		Ped_ClearWaitState(ped);
		Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_KILL_CHAR_ON_FOOT, attacker);
		Ped_SetObjectiveTimer(ped, 20000);
		break;
	case PED_REACT_KILL:
		if (registerThreat)
			Ped_RegisterThreatWithGangPeds(ped, (CEntity*)attackerPed); // rouz edit (Claude)
		Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_KILL_CHAR_ON_FOOT, attacker);
		Ped_SetObjectiveTimer(ped, 20000);
		break;
	case PED_REACT_FLEE_FROM_RANGED:
		if (registerThreat)
			Ped_RegisterThreatWithGangPeds(ped, (CEntity*)attackerPed); // rouz edit (Claude)
		Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, attacker);
		Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);
		break;
	case PED_REACT_FLEE_SCARED:
		Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, attackerPed);
		Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);
		if (sayFleeRun)
			Ped_Say((CEntity*)ped, SOUND_PED_FLEE_RUN);
		break;
	default:
		break;
	}
}

void
Ped_PedAnimAlignCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;

	CVehicle *veh = PED(ped)->m_pMyVehicle;
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;

	if (!(PED(ped)->m_pMyVehicle != nil && ENT(((CEntity*)PED(ped)->m_pMyVehicle))->m_status != STATUS_WRECKED))
		return;

	if (!PedLogic_EnteringCar(PED(ped))) {
		if (PED(ped)->m_nPedState != PED_DRIVING)
			Ped_QuitEnteringCar(ped);

		return;
	}

	if (!PED(ped)->m_vehDoor) {
		Ped_QuitEnteringCar(ped);
		return;
	}

	if (PED(ped)->m_fHealth == 0.0f) {
		Ped_QuitEnteringCar(ped);
		return;
	}
	bool itsVan = !!VEH(veh)->bIsVan;
	bool itsBus = !!VEH(veh)->bIsBus;
	bool itsLow = !!VEH(veh)->bLowVehicle;
	eDoors enterDoor;

	switch (PED(ped)->m_vehDoor) {
		case CAR_DOOR_RF:
			itsVan = false;
			enterDoor = DOOR_FRONT_RIGHT;
			break;
		case CAR_DOOR_RR:
			enterDoor = DOOR_REAR_RIGHT;
			break;
		case CAR_DOOR_LF:
			itsVan = false;
			enterDoor = DOOR_FRONT_LEFT;
			break;
		case CAR_DOOR_LR:
			enterDoor = DOOR_REAR_LEFT;
			break;
		default:
			break;
	}

	if ((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE)) {
		CPed *pedToDragOut = nil;
		if (ENT(veh)->m_status == STATUS_ABANDONED) {
			if (PED(ped)->m_vehDoor == CAR_WINDSCREEN) {
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_BlendAnimation(((RpClump*)ENT(ped)->m_rwObject), BIKE(((CBike*)veh))->m_bikeAnimType, ANIM_BIKE_KICK, 6.0f);
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetFinishCallback(PED(ped)->m_pVehicleAnim,Ped_PedAnimGetInCB, ped);
				BIKE(((CBike*)veh))->bIsBeingPickedUp = true;

			} else if (RIGHT(veh).z >= 0.5f || RIGHT(veh).z <= -0.5f || UP(veh).z <= 0.0f) {
				if (enterDoor == DOOR_FRONT_LEFT || enterDoor == DOOR_REAR_LEFT) {
					if (RIGHT(veh).z > 0.0f)
						// Use the complete C animation manager at the original call boundary
						PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_BIKE_PICKUP_LHS);
					else
						// Use the complete C animation manager at the original call boundary
						PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_BIKE_PULLUP_LHS);

				} else {
					if (RIGHT(veh).z < 0.0f)
						// Use the complete C animation manager at the original call boundary
						PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_BIKE_PICKUP_RHS);
					else
						// Use the complete C animation manager at the original call boundary
						PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_BIKE_PULLUP_RHS);
				}
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetFinishCallback(PED(ped)->m_pVehicleAnim,Ped_PedAnimDoorOpenCB, ped);

			} else {
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), BIKE(((CBike*)veh))->m_bikeAnimType,
					enterDoor == DOOR_FRONT_LEFT || enterDoor == DOOR_REAR_LEFT ? ANIM_BIKE_JUMPON_LHS : ANIM_BIKE_JUMPON_RHS);
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetFinishCallback(PED(ped)->m_pVehicleAnim,Ped_PedAnimGetInCB, ped);
				BIKE(((CBike*)veh))->bIsBeingPickedUp = true;
			}
		} else if (PED(ped)->m_vehDoor == CAR_WINDSCREEN) {
			if (PED(VEH(veh)->pDriver)->m_nPedState != PED_DRIVING || PED(VEH(veh)->pDriver)->bDontDragMeOutCar) {
				Ped_QuitEnteringCar(ped);
			} else {
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_BlendAnimation(((RpClump*)ENT(ped)->m_rwObject), BIKE(((CBike*)veh))->m_bikeAnimType, ANIM_BIKE_KICK, 6.0f);
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetFinishCallback(PED(ped)->m_pVehicleAnim,Ped_PedAnimGetInCB, ped);
				pedToDragOut = VEH(veh)->pDriver;
			}
			BIKE(((CBike*)veh))->bIsBeingPickedUp = true;
		} else {
			if (enterDoor == DOOR_FRONT_LEFT || enterDoor == DOOR_FRONT_RIGHT) {
				if (VEH(veh)->pDriver) {
					if (VMag(PVEC(PHYS(veh)->m_vecMoveSpeed)) > 0.2f) {
						Ped_QuitEnteringCar(ped);
						Ped_SetFall((CPed*)ped, 1000, PED(ped)->m_vehDoor == CAR_DOOR_LF || PED(ped)->m_vehDoor == CAR_DOOR_LR ? ANIM_STD_HIGHIMPACT_RIGHT : ANIM_STD_HIGHIMPACT_LEFT, false);
						return;
					}
					if (PED(VEH(veh)->pDriver)->m_nPedState != PED_DRIVING || PED(VEH(veh)->pDriver)->bDontDragMeOutCar) {
						Ped_QuitEnteringCar(ped);
					} else {
						// Use the complete C animation manager at the original call boundary
						PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, enterDoor == DOOR_FRONT_LEFT ? ANIM_STD_BIKE_ELBOW_LHS : ANIM_STD_BIKE_ELBOW_RHS);
						// Use the complete C association at the original native operation boundary
						AnimAssociation_SetFinishCallback(PED(ped)->m_pVehicleAnim,Ped_PedAnimPullPedOutCB, ped);
						pedToDragOut = VEH(veh)->pDriver;
					}
					BIKE(((CBike*)veh))->bIsBeingPickedUp = true;

				} else {
					// Use the complete C animation manager at the original call boundary
					PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), BIKE(((CBike*)veh))->m_bikeAnimType, enterDoor == DOOR_FRONT_LEFT ? ANIM_BIKE_JUMPON_LHS : ANIM_BIKE_JUMPON_RHS);
					// Use the complete C association at the original native operation boundary
					AnimAssociation_SetFinishCallback(PED(ped)->m_pVehicleAnim,Ped_PedAnimGetInCB, ped);
					BIKE(((CBike*)veh))->bIsBeingPickedUp = true;
				}
			} else {
				if (VEH(veh)->pPassengers[0]) {
					if (VMag(PVEC(PHYS(veh)->m_vecMoveSpeed)) > 0.2f) {
						Ped_QuitEnteringCar(ped);
						Ped_SetFall((CPed*)ped, 1000, PED(ped)->m_vehDoor == CAR_DOOR_LF || PED(ped)->m_vehDoor == CAR_DOOR_LR ? ANIM_STD_HIGHIMPACT_RIGHT : ANIM_STD_HIGHIMPACT_LEFT, false);
						return;
					}
					if (PED(VEH(veh)->pPassengers[0])->m_nPedState != PED_DRIVING || PED(VEH(veh)->pPassengers[0])->bDontDragMeOutCar) {
						Ped_QuitEnteringCar(ped);
					} else {
						// Use the complete C animation manager at the original call boundary
						PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD,
							enterDoor == DOOR_REAR_LEFT ? ANIM_STD_BIKE_ELBOW_LHS : ANIM_STD_BIKE_ELBOW_RHS);
						// Use the complete C association at the original native operation boundary
						AnimAssociation_SetFinishCallback(PED(ped)->m_pVehicleAnim,Ped_PedAnimPullPedOutCB, ped);
						pedToDragOut = VEH(veh)->pPassengers[0];
					}
					BIKE(((CBike*)veh))->bIsBeingPickedUp = true;

				} else {
					// Use the complete C animation manager at the original call boundary
					PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject),
						BIKE(((CBike*)veh))->m_bikeAnimType, enterDoor == DOOR_REAR_LEFT ? ANIM_BIKE_JUMPON_LHS : ANIM_BIKE_JUMPON_RHS);
					// Use the complete C association at the original native operation boundary
					AnimAssociation_SetFinishCallback(PED(ped)->m_pVehicleAnim,Ped_PedAnimGetInCB, ped);
					BIKE(((CBike*)veh))->bIsBeingPickedUp = true;
				}
			}
		}

		if (pedToDragOut) {
			Ped_SetBeingDraggedFromCar((CPed*)pedToDragOut, veh, PED(ped)->m_vehDoor, false);
			if (Ped_IsGangMember((CPed*)pedToDragOut))
				Ped_RegisterThreatWithGangPeds((CPed*)pedToDragOut, (CEntity*)ped); // rouz edit (Claude)

			if (PED(ped)->m_nPedType == PEDTYPE_COP && pedToDragOut == (void*)(FindPlayerPed()) && (VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE)) // rouz edit (Claude)
				COP(ped)->m_bDragsPlayerFromCar = 1;

			if (pedToDragOut == VEH(veh)->pDriver) {
				if (VEH(veh)->pPassengers[0])
					Ped_SetBeingDraggedFromCar((CPed*)VEH(veh)->pPassengers[0], veh, CAR_DOOR_LR, false);
			}
		}
		return;
	}

	if (Vehicle_IsDoorMissing(veh, enterDoor) || Vehicle_IsDoorFullyOpen(veh, enterDoor)) {

		VEH(veh)->AutoPilot.m_nCruiseSpeed = 0;
		if (PED(ped)->m_nPedState == PED_CARJACK || VEH(veh)->m_nNumMaxPassengers == 0 && VEH(veh)->pDriver && enterDoor == DOOR_FRONT_RIGHT) {
			Ped_PedAnimDoorOpenCB(nil, ped);
			return;
		}
		if (enterDoor != DOOR_FRONT_LEFT && enterDoor != DOOR_REAR_LEFT) {
			if (itsVan) {
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_VAN, ANIM_STD_VAN_GET_IN_REAR_RHS);
			} else if (itsBus) {
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_COACH, ANIM_STD_COACH_GET_IN_RHS);
			} else if (itsLow) {
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_RHS);
			} else {
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_RHS);
			}
		} else if (itsVan) {
			// Use the complete C animation manager at the original call boundary
			PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_VAN, ANIM_STD_VAN_GET_IN_REAR_LHS);
		} else if (itsBus) {
			// Use the complete C animation manager at the original call boundary
			PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_COACH, ANIM_STD_COACH_GET_IN_LHS);
		} else if (itsLow) {
			// Use the complete C animation manager at the original call boundary
			PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_LHS);
		} else {
			// Use the complete C animation manager at the original call boundary
			PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);
		}
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetFinishCallback(PED(ped)->m_pVehicleAnim,Ped_PedAnimGetInCB, ped);

	} else if (Vehicle_CanPedOpenLocks(veh, ped)) {

		VEH(veh)->AutoPilot.m_nCruiseSpeed = 0;
		if (enterDoor != DOOR_FRONT_LEFT && enterDoor != DOOR_REAR_LEFT) {
			if (itsVan) {
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_VAN, ANIM_STD_VAN_OPEN_DOOR_REAR_RHS);
			} else if (itsBus) {
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_COACH, ANIM_STD_COACH_OPEN_RHS);
			} else {
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_OPEN_DOOR_RHS);
			}
		} else if (itsVan) {
			// Use the complete C animation manager at the original call boundary
			PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_VAN, ANIM_STD_VAN_OPEN_DOOR_REAR_LHS);
		} else if (itsBus) {
			// Use the complete C animation manager at the original call boundary
			PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_COACH, ANIM_STD_COACH_OPEN_LHS);
		} else {

			if (PED(ped)->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER && VEH(veh)->pDriver) {

				if (!VEH(veh)->bLowVehicle
					&& PED(VEH(veh)->pDriver)->CharCreatedBy != MISSION_CHAR
					&& PED(VEH(veh)->pDriver)->m_nPedState == PED_DRIVING) {

					// Use the complete C animation manager at the original call boundary
					PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_QUICKJACK);
					// Use the complete C association at the original native operation boundary
					AnimAssociation_SetFinishCallback(PED(ped)->m_pVehicleAnim,Ped_PedAnimGetInCB, ped);

					CPlayerPed *player = nil;
					CCopPed *cop = nil;
					Vehicle_MakeNonDraggedPedsLeaveVehicle(veh, VEH(veh)->pDriver, ped, &player, &cop);
					if (player && cop) {
						Ped_QuitEnteringCar((CPed*)cop);
						CopPed_SetArrestPlayer((CPed*)cop, (CPed*)player); // rouz edit (Claude)
					}

					if (player != (void*)(VEH(veh)->pDriver)) { // rouz edit (Claude)
						Ped_SetBeingDraggedFromCar((CPed*)VEH(veh)->pDriver, veh, PED(ped)->m_vehDoor, true);
						if (Ped_IsGangMember((CPed*)VEH(veh)->pDriver))
							Ped_RegisterThreatWithGangPeds((CPed*)VEH(veh)->pDriver, (CEntity*)ped); // rouz edit (Claude)
					}
					return;
				}
			}
			if (Vehicle_IsOpenTopCar(veh) && !VEH(veh)->pDriver && PED(ped)->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_JUMP_IN_LO_LHS);
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetFinishCallback(PED(ped)->m_pVehicleAnim,Ped_PedAnimGetInCB, ped);
				return;
			}
			// Use the complete C animation manager at the original call boundary
			PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_OPEN_DOOR_LHS);
		}
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetFinishCallback(PED(ped)->m_pVehicleAnim,Ped_PedAnimDoorOpenCB, ped);

	} else {
		if (enterDoor != DOOR_FRONT_LEFT && enterDoor != DOOR_REAR_LEFT)
			// Use the complete C animation manager at the original call boundary
			PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CARDOOR_LOCKED_RHS);
		else
			// Use the complete C animation manager at the original call boundary
			PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CARDOOR_LOCKED_LHS);

		PED(ped)->bCancelEnteringCar = true;
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetFinishCallback(PED(ped)->m_pVehicleAnim,Ped_PedAnimDoorOpenCB, ped);
	}
}

void
Ped_PedAnimDoorOpenCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed* ped = (CPed*)arg;

	CVehicle* veh = PED(ped)->m_pMyVehicle;

	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;

	if (!(PED(ped)->m_pMyVehicle != nil && ENT(((CEntity*)PED(ped)->m_pMyVehicle))->m_status != STATUS_WRECKED))
		return;

	if (!PedLogic_EnteringCar(PED(ped))) {
		if(PED(ped)->m_nPedState != PED_DRIVING)
			Ped_QuitEnteringCar(ped);

		return;
	}

	eDoors door;
	CPed *pedInSeat = nil;
	switch (PED(ped)->m_vehDoor) {
		case CAR_DOOR_RF:
			door = DOOR_FRONT_RIGHT;
			pedInSeat = VEH(veh)->pPassengers[0];
			if (!VEH(veh)->pPassengers[0] && PED(ped)->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER)
				pedInSeat = VEH(veh)->pDriver;
			break;
		case CAR_DOOR_RR:
			door = DOOR_REAR_RIGHT;
			pedInSeat = VEH(veh)->pPassengers[2];
			break;
		case CAR_DOOR_LF:
			door = DOOR_FRONT_LEFT;
			pedInSeat = VEH(veh)->pDriver;
			if (VEH(veh)->bIsBus && PED(ped)->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER)
				pedInSeat = nil;
			break;
		case CAR_DOOR_LR:
			door = DOOR_REAR_LEFT;
			pedInSeat = VEH(veh)->pPassengers[1];
			break;
		default: assert(0);
	}

	if (PED(ped)->m_fHealth == 0.0f || (Pad_ArePlayerControlsDisabled((Pad_GetPad(0)))) && pedInSeat && Ped_IsPlayer((CEntity*)pedInSeat)) {
		Ped_QuitEnteringCar(ped);
		return;
	}

	bool isVan = VEH(veh)->bIsVan;
	bool isBus = VEH(veh)->bIsBus;
	bool isLow = VEH(veh)->bLowVehicle;
	bool vehUpsideDown = Vehicle_IsUpsideDown(veh);
	if (PED(ped)->bCancelEnteringCar) {
		if (Ped_IsPlayer((CEntity*)ped)) {
			if (VEH(veh)->pDriver) {
				if (PED(VEH(veh)->pDriver)->m_nPedType == PEDTYPE_COP) {
					PlayerPed_SetWantedLevelNoDrop((CPlayerPed*)FindPlayerPed(), 1);
				}
			}
		}
#ifdef CANCELLABLE_CAR_ENTER
		if (!Vehicle_IsDoorMissing(veh, door) && Vehicle_CanPedOpenLocks(veh, ped) && (VEH(veh)->m_vehType == VEHICLE_TYPE_CAR)) {
			Damage_SetDoorStatus(&AUTO(((CVehicle *)veh))->Damage, door, DOOR_STATUS_SWINGING);
		}
#endif
		Ped_QuitEnteringCar(ped);
		Ped_RestorePreviousObjective(ped);
		PED(ped)->bCancelEnteringCar = false;
		return;
	}
	if (!Vehicle_IsDoorMissing(veh, door) && (VEH(veh)->m_vehType == VEHICLE_TYPE_CAR)) {
		Damage_SetDoorStatus(&AUTO(((CVehicle *)veh))->Damage, door, DOOR_STATUS_SWINGING);
	}

	if (VMag(PVEC(PHYS(veh)->m_vecMoveSpeed)) > 0.2f ||
		(VEH(veh)->m_vehType == VEHICLE_TYPE_CAR) && Vehicle_GetAppearance(veh) == VEHICLE_APPEARANCE_HELI && AUTO(((CVehicle *)veh))->m_nWheelsOnGround == 0) {
		Ped_QuitEnteringCar(ped);
		if (PED(ped)->m_vehDoor != CAR_DOOR_LF && PED(ped)->m_vehDoor != CAR_DOOR_LR)
			Ped_SetFall((CPed*)ped, 1000, ANIM_STD_HIGHIMPACT_LEFT, false);
		else
			Ped_SetFall((CPed*)ped, 1000, ANIM_STD_HIGHIMPACT_RIGHT, false);
		
		return;
	}
	Vehicle_ProcessOpenDoor(veh, PED(ped)->m_vehDoor, ANIM_STD_CAR_OPEN_DOOR_LHS, 1.0f);

	if (PED(ped)->m_vehDoor == CAR_DOOR_LF || PED(ped)->m_vehDoor == CAR_DOOR_RF)
		isVan = false;

	if (PED(ped)->m_nPedState != PED_CARJACK || isBus) {

		if (PED(ped)->m_vehDoor == CAR_DOOR_LF || PED(ped)->m_vehDoor == CAR_DOOR_LR) {
			if ((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE)) {
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), BIKE(((CBike*)veh))->m_bikeAnimType, ANIM_BIKE_JUMPON_LHS);
			} else if (isVan) {
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_VAN, ANIM_STD_VAN_GET_IN_REAR_LHS);
			} else if (isBus) {
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_COACH, ANIM_STD_COACH_GET_IN_LHS);
			} else if (isLow) {
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_LHS);
			} else {
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);
			}
		} else {
			if ((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE)) {
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), BIKE(((CBike*)veh))->m_bikeAnimType, ANIM_BIKE_JUMPON_RHS);
			} else if (isVan) {
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_VAN, ANIM_STD_VAN_GET_IN_REAR_RHS);
			} else if (isBus) {
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_COACH, ANIM_STD_COACH_GET_IN_RHS);
			} else if (isLow) {
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_RHS);
			} else {
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_RHS);
			}

			if (PED(ped)->m_vehDoor == CAR_DOOR_RF && pedInSeat && (VEH(veh)->m_vehType == VEHICLE_TYPE_CAR))
				Ped_SetObjectiveEntity((CPed*)pedInSeat, OBJECTIVE_LEAVE_CAR, veh);
		}
		
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetFinishCallback(PED(ped)->m_pVehicleAnim,Ped_PedAnimGetInCB, ped);
	} else {
		CPed *pedToDragOut = nil;
		switch (PED(ped)->m_vehDoor) {
			case CAR_DOOR_RF: pedToDragOut = VEH(veh)->pPassengers[0]; break;
			case CAR_DOOR_RR: pedToDragOut = VEH(veh)->pPassengers[2]; break;
			case CAR_DOOR_LF: pedToDragOut = VEH(veh)->pDriver; break;
			case CAR_DOOR_LR: pedToDragOut = VEH(veh)->pPassengers[1]; break;
			default: assert(0);
		}

		if (vehUpsideDown) {
			Ped_QuitEnteringCar(ped);
			if (PED(ped)->m_nPedType == PEDTYPE_COP)
				CopPed_SetArrestPlayer((CPed*)((CCopPed*)ped), PED(ped)->m_pedInObjective);
		}

		if (PED(ped)->m_vehDoor != CAR_DOOR_LF && PED(ped)->m_vehDoor != CAR_DOOR_LR) {

			if (pedToDragOut && !PED(pedToDragOut)->bDontDragMeOutCar) {
				if (PED(pedToDragOut)->m_nPedState != PED_DRIVING) {
					Ped_QuitEnteringCar(ped);
					pedToDragOut = nil;
				} else {
					if (isLow)
						// Use the complete C animation manager at the original call boundary
						PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_PULL_OUT_PED_LO_RHS);
					else
						// Use the complete C animation manager at the original call boundary
						PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_PULL_OUT_PED_RHS);

					// Use the complete C association at the original native operation boundary
					AnimAssociation_SetFinishCallback(PED(ped)->m_pVehicleAnim,Ped_PedAnimPullPedOutCB, ped);
				}
			} else if (PED(ped)->m_nPedType == PEDTYPE_COP) {
				Ped_QuitEnteringCar(ped);
				if (PED(ped)->m_pedInObjective && PED(PED(ped)->m_pedInObjective)->m_nPedState == PED_DRIVING) {
					(ENT(veh)->m_status = STATUS_PLAYER_DISABLED);

					if (Ped_IsPlayer((CEntity*)PED(ped)->m_pedInObjective)) {
						CopPed_SetArrestPlayer((CPed*)((CCopPed*)ped), PED(ped)->m_pedInObjective);
					} else {
						Ped_ClearObjective(ped);
						Ped_SetWanderPath(ped, General_GetRandomNumberInRangeFloat(0.f, 8.f));
					}

				} else if (!Vehicle_IsDoorMissing(veh, DOOR_FRONT_RIGHT)) {
					Damage_SetDoorStatus(&AUTO(((CVehicle *)veh))->Damage, DOOR_FRONT_RIGHT, DOOR_STATUS_SWINGING);
				}
			} else {
				if (isLow)
					// Use the complete C animation manager at the original call boundary
					PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_RHS);
				else
					// Use the complete C animation manager at the original call boundary
					PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_RHS);

				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetFinishCallback(PED(ped)->m_pVehicleAnim,Ped_PedAnimGetInCB, ped);
			}
		} else if (pedToDragOut) {

			if (PED(pedToDragOut)->m_nPedState != PED_DRIVING || PED(pedToDragOut)->bDontDragMeOutCar) {
				Ped_QuitEnteringCar(ped);
				pedToDragOut = nil;
			} else {
				if (isLow)
					// Use the complete C animation manager at the original call boundary
					PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_PULL_OUT_PED_LO_LHS);
				else
					// Use the complete C animation manager at the original call boundary
					PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_PULL_OUT_PED_LHS);
					
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetFinishCallback(PED(ped)->m_pVehicleAnim,Ped_PedAnimPullPedOutCB, ped);
			}
		} else {
			if (isLow)
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_LHS);
			else
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);

			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetFinishCallback(PED(ped)->m_pVehicleAnim,Ped_PedAnimGetInCB, ped);
		}

		if (pedToDragOut) {
			CPlayerPed* player = nil;
			CCopPed* cop = nil;
			Vehicle_MakeNonDraggedPedsLeaveVehicle(veh, pedToDragOut, ped, &player, &cop);
			if (player && cop) {
				Ped_QuitEnteringCar((CPed*)cop);
				(ENT(veh)->m_status = STATUS_PLAYER_DISABLED);
				CopPed_SetArrestPlayer((CPed*)cop, (CPed*)player); // rouz edit (Claude)
			}

			if (player != (void*)pedToDragOut) { // rouz edit (Claude)
				Ped_SetBeingDraggedFromCar((CPed*)pedToDragOut, veh, PED(ped)->m_vehDoor, false);
				if (Ped_IsGangMember((CPed*)pedToDragOut))
					Ped_RegisterThreatWithGangPeds((CPed*)pedToDragOut, (CEntity*)ped); // rouz edit (Claude)
			}
		}
	}
	return;
}

void
Ped_PedAnimPullPedOutCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed* ped = (CPed*)arg;

	CVehicle* veh = PED(ped)->m_pMyVehicle;
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;

	if (PedLogic_EnteringCar(PED(ped))) {
		if (!(PED(ped)->m_pMyVehicle != nil && ENT(((CEntity*)PED(ped)->m_pMyVehicle))->m_status != STATUS_WRECKED))
			return;

#ifdef CANCELLABLE_CAR_ENTER
		if (PED(ped)->bCancelEnteringCar) {
			Ped_QuitEnteringCar(ped);
			Ped_RestorePreviousObjective(ped);
			PED(ped)->bCancelEnteringCar = false;
			return;
		}
#endif

		bool isLow = !!VEH(veh)->bLowVehicle;

		int padNo;
		if (Ped_IsPlayer((CEntity*)ped)) {

			// BUG? This will cause crash if m_nPedType is bigger then 1, there are only 2 pads
			// Delegate to the C implementation
			padNo = PedLogic_PadIndexForType(PED(ped)->m_nPedType);
			CPad *pad = Pad_GetPad(padNo);

			if (!(Pad_ArePlayerControlsDisabled((pad)))) {

				if (Pad_GetTarget(pad)
					|| pad->NewState.LeftStickX
					|| pad->NewState.LeftStickY
					|| pad->NewState.DPadUp
					|| pad->NewState.DPadDown
					|| pad->NewState.DPadLeft
					|| pad->NewState.DPadRight) {
					Ped_QuitEnteringCar(ped);
					Ped_RestorePreviousObjective(ped);
					return;
				}
			}
		}

		if (PED(ped)->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
			if (PED(ped)->m_vehDoor == CAR_DOOR_LF || PED(ped)->m_vehDoor == CAR_DOOR_LR) {
				if ((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE))
					// Use the complete C animation manager at the original call boundary
					PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), BIKE(((CBike*)veh))->m_bikeAnimType, ANIM_BIKE_JUMPON_LHS);
				else if (isLow)
					// Use the complete C animation manager at the original call boundary
					PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_LHS);
				else
					// Use the complete C animation manager at the original call boundary
					PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);
			} else {
				if ((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE))
					// Use the complete C animation manager at the original call boundary
					PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), BIKE(((CBike*)veh))->m_bikeAnimType, ANIM_BIKE_JUMPON_RHS);
				else if (isLow)
					// Use the complete C animation manager at the original call boundary
					PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_RHS);
				else
					// Use the complete C animation manager at the original call boundary
					PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_RHS);
			}
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetFinishCallback(PED(ped)->m_pVehicleAnim,Ped_PedAnimGetInCB, ped);
		} else {
			Ped_QuitEnteringCar(ped);
		}
	} else if(PED(ped)->m_nPedState != PED_DRIVING) {
		Ped_QuitEnteringCar(ped);
	}
}

void
Ped_PedAnimGetInCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*) arg;

	CVehicle *veh = PED(ped)->m_pMyVehicle;
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;

	if (!(PED(ped)->m_pMyVehicle != nil && ENT(((CEntity*)PED(ped)->m_pMyVehicle))->m_status != STATUS_WRECKED) || PedLogic_DyingOrDead(PED(ped)))
		return;

	if (!PedLogic_EnteringCar(PED(ped))) {
		if(PED(ped)->m_nPedState != PED_DRIVING)
			Ped_QuitEnteringCar(ped);
		return;
	}

	Ped_RemoveWeaponWhenEnteringVehicle(ped);
	if (Ped_IsPlayer((CEntity*)ped) && PED(ped)->bGonnaKillTheCarJacker && PLAYER(((CPlayerPed*)ped))->m_pArrestingCop) {
		Ped_PedSetInCarCB(nil, ped);
		PED(ped)->m_nLastPedState = PED(ped)->m_nPedState;
		Ped_SetPedState((CEntity*)ped, PED_ARRESTED);
		PED(ped)->bGonnaKillTheCarJacker = false;
		if (veh) {
			VEH(veh)->m_nNumGettingIn = 0;
			VEH(veh)->m_nGettingInFlags = 0;	
			VEH(veh)->bIsHandbrakeOn = true;
			(ENT(veh)->m_status = STATUS_PLAYER_DISABLED);
		}
		return;
	}
	if (Ped_IsPlayer((CEntity*)ped) && PED(ped)->m_vehDoor == CAR_DOOR_LF
		&& (Pad_GetAccelerate(&Pads[0]) >= 255.0f || Pad_GetBrake(&Pads[0]) >= 255.0f)
		&& (VEH(veh)->m_vehType == VEHICLE_TYPE_CAR) && !VEH(veh)->pDriver) {

		if (!animAssoc || animAssoc->animId != ANIM_STD_CAR_JUMP_IN_LO_LHS)
		if (Damage_GetDoorStatus(&AUTO(((CVehicle *)veh))->Damage, DOOR_FRONT_LEFT) != DOOR_STATUS_MISSING)
			Damage_SetDoorStatus(&AUTO(((CVehicle *)veh))->Damage, DOOR_FRONT_LEFT, DOOR_STATUS_SWINGING);

		Ped_PedSetInCarCB(nil, ped);
		return;
	}
	if ((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE)) {
		Ped_PedSetInCarCB(nil, ped);
		return;
	}
	bool isVan = !!VEH(veh)->bIsVan;
	bool isBus = !!VEH(veh)->bIsBus;
	bool isLow = !!VEH(veh)->bLowVehicle;
	eDoors enterDoor;
	switch (PED(ped)->m_vehDoor) {
		case CAR_DOOR_RF:
			isVan = false;
			enterDoor = DOOR_FRONT_RIGHT;
			break;
		case CAR_DOOR_RR:
			enterDoor = DOOR_REAR_RIGHT;
			break;
		case CAR_DOOR_LF:
			isVan = false;
			enterDoor = DOOR_FRONT_LEFT;
			break;
		case CAR_DOOR_LR:
			enterDoor = DOOR_REAR_LEFT;
			break;
		default:
			break;
	}
	bool doorClosed = true;
	if (Vehicle_IsOpenTopCar(veh) && enterDoor == DOOR_FRONT_LEFT && Vehicle_IsDoorClosed(veh, DOOR_FRONT_LEFT)) {
		doorClosed = false;

	} else if (!Vehicle_IsDoorMissing(veh, enterDoor)) {
		if ((VEH(veh)->m_vehType == VEHICLE_TYPE_CAR))
			Damage_SetDoorStatus(&AUTO(((CVehicle *)veh))->Damage, enterDoor, DOOR_STATUS_SWINGING);
	}

	CPed *driver = VEH(veh)->pDriver;
	if (driver && (PED(ped)->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || PED(ped)->m_nPedState == PED_CARJACK)) {
		if (VEH(veh)->bIsBus) {
			Ped_SetObjectiveEntity((CPed*)driver, OBJECTIVE_LEAVE_CAR, veh);
			if (Ped_IsPlayer((CEntity*)driver)) {
				VEH(veh)->bIsHandbrakeOn = true;
				(ENT(veh)->m_status = STATUS_PLAYER_DISABLED);
			}
			PED(driver)->bBusJacked = true;
			VEH(veh)->bIsBeingCarJacked = false;
			Ped_PedSetInCarCB(nil, ped);
			if (PED(ped)->m_nPedType == PEDTYPE_COP
				|| PED(ped)->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT
				|| PED(ped)->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS) {
				Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_LEAVE_CAR, veh);
			}
			PED(ped)->m_leaveCarTimer = (*Timer_GetTimeInMilliseconds()) + 400;
			return;
		}
		if (driver != ped && PED(ped)->m_vehDoor != CAR_DOOR_LF) {
			if (!Ped_IsPlayer((CEntity*)driver)) {
				PED(driver)->bUsePedNodeSeek = true;
				PED(driver)->m_pLastPathNode = nil;
				if (PED(driver)->m_pedStats->m_temper <= PED(driver)->m_pedStats->m_fear
					|| PED(driver)->CharCreatedBy == MISSION_CHAR
					|| VEH(veh)->VehicleCreatedBy == MISSION_VEHICLE) {
					PED(driver)->bFleeAfterExitingCar = true;
				} else {
					PED(driver)->bGonnaKillTheCarJacker = true;
					Ped_SetObjectiveEntity((CPed*)VEH(veh)->pDriver, OBJECTIVE_KILL_CHAR_ON_FOOT, ped);

					if (PED(VEH(veh)->pDriver)->m_nPedType == PEDTYPE_COP && Ped_IsPlayer((CEntity*)ped)) {
						PlayerPed_SetWantedLevelNoDrop((CPlayerPed*)FindPlayerPed(), 1);
					}
				}
			}
			if ((PED(ped)->m_nPedType != PEDTYPE_EMERGENCY || PED(VEH(veh)->pDriver)->m_nPedType != PEDTYPE_EMERGENCY)
				&& (PED(ped)->m_nPedType != PEDTYPE_COP || PED(VEH(veh)->pDriver)->m_nPedType != PEDTYPE_COP)) {
				Ped_SetObjectiveEntity((CPed*)VEH(veh)->pDriver, OBJECTIVE_LEAVE_CAR, veh);
				Ped_Say((CEntity*)(VEH(veh)->pDriver), SOUND_PED_CAR_JACKED);
				Ped_SetRadioStation((CPed*)VEH(veh)->pDriver);
				if (VEH(veh)->m_nDoorLock == CARLOCK_UNLOCKED)
					Ped_Say((CEntity*)ped, SOUND_PED_CAR_JACKING);

			} else {
				PED(ped)->m_objective = OBJECTIVE_ENTER_CAR_AS_PASSENGER;
			}
		}
	}
	if (Vehicle_IsDoorMissing(veh, enterDoor) || !doorClosed || isBus) {
		Ped_PedAnimDoorCloseCB(nil, ped);
	} else {
		if (enterDoor != DOOR_FRONT_LEFT && enterDoor != DOOR_REAR_LEFT) {
			if (isVan) {
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_VAN, ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS);
			} else if (isLow) {
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_DOOR_LO_RHS);
			} else {
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_DOOR_RHS);
			}
		} else if (isVan) {
			// Use the complete C animation manager at the original call boundary
			PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_VAN, ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS);
		} else if (isLow) {
			// Use the complete C animation manager at the original call boundary
			PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_DOOR_LO_LHS);
		} else {
			// Use the complete C animation manager at the original call boundary
			PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_DOOR_LHS);
		}
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetFinishCallback(PED(ped)->m_pVehicleAnim,Ped_PedAnimDoorCloseCB, ped);
	}
}

void
Ped_PedShuffle(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (VEH(pd->m_pMyVehicle)->pPassengers[0] == ped) {
		CPed *driver = VEH(pd->m_pMyVehicle)->pDriver;
		if (!driver || PED(driver)->m_objective == OBJECTIVE_LEAVE_CAR) {
			// Use the complete C animation manager at the original call boundary
			pd->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, VEH(pd->m_pMyVehicle)->bLowVehicle ? ANIM_STD_CAR_SHUFFLE_LO_RHS : ANIM_STD_CAR_SHUFFLE_RHS);
			pd->m_objective = OBJECTIVE_ENTER_CAR_AS_DRIVER;
			Vehicle_RemovePassenger((CVehicle*)pd->m_pMyVehicle, ped);
			pd->bInVehicle = false;
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetFinishCallback(pd->m_pVehicleAnim, Ped_PedSetInCarCB, ped);
		}
	}
}

void
Ped_PedAnimDoorCloseCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;

	CVehicle *veh = (CVehicle *)(PED(ped)->m_pMyVehicle);
	
	if (!(PED(ped)->m_pMyVehicle != nil && ENT(((CEntity*)PED(ped)->m_pMyVehicle))->m_status != STATUS_WRECKED) || PedLogic_DyingOrDead(PED(ped)))
		return;

	if (PedLogic_EnteringCar(PED(ped))) {
		bool isLow = !!VEH(veh)->bLowVehicle;

		if (!VEH(veh)->bIsBus)
			Vehicle_ProcessOpenDoor((CVehicle*)veh, PED(ped)->m_vehDoor, ANIM_STD_CAR_CLOSE_DOOR_LHS, 1.0f);

		// Delegate to the C implementation
		eDoors door = (eDoors)PedLogic_DoorFromNode(PED(ped)->m_vehDoor);

		if (Damage_GetDoorStatus(&AUTO(veh)->Damage, door) == DOOR_STATUS_SWINGING)
			Damage_SetDoorStatus(&AUTO(veh)->Damage, door, DOOR_STATUS_OK);

		if (door == DOOR_FRONT_LEFT || PED(ped)->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER || VEH(veh)->bIsBus || VEH(veh)->m_nNumMaxPassengers == 0) {
			Ped_PedSetInCarCB(nil, ped);
		} else if (PED(ped)->m_vehDoor == CAR_DOOR_RF
				&& (VEH(veh)->m_nGettingInFlags & CAR_DOOR_FLAG_LF ||
					(VEH(veh)->pDriver != nil && 
						(PED(VEH(veh)->pDriver)->m_objective != OBJECTIVE_LEAVE_CAR
							&& PED(VEH(veh)->pDriver)->m_objective != OBJECTIVE_LEAVE_CAR_AND_DIE
							|| !Vehicle_IsRoomForPedToLeaveCar((CVehicle*)veh, CAR_DOOR_LF, nil))))) {

			if (PED(ped)->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || PED(ped)->m_nPedState == PED_CARJACK)
				VEH(veh)->bIsBeingCarJacked = false;

			PED(ped)->m_objective = OBJECTIVE_ENTER_CAR_AS_PASSENGER;
			Ped_PedSetInCarCB(nil, ped);

			Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_LEAVE_CAR, veh);
			if (!Ped_IsPlayer((CEntity*)ped))
				PED(ped)->bFleeAfterExitingCar = true;

			PED(ped)->bUsePedNodeSeek = true;
			PED(ped)->m_pNextPathNode = nil;

		} else {
			if (animAssoc)
				animAssoc->blendDelta = -1000.0f;

			if (isLow)
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_SHUFFLE_LO_RHS);
			else
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_SHUFFLE_RHS);

			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetFinishCallback(PED(ped)->m_pVehicleAnim,Ped_PedSetInCarCB, ped);
		}
	} else if (PED(ped)->m_nPedState != PED_DRIVING) {
		Ped_QuitEnteringCar(ped);
	}
}

void
Ped_PedAnimShuffleCB(CAnimBlendAssociation *assoc, void *arg)
{
	CPed *ped = (CPed*)arg;
	if (PedLogic_EnteringCar(PED(ped))) {
		Ped_PedSetInCarCB(nil, ped);
	} else if (PED(ped)->m_nPedState != PED_DRIVING) {
		Ped_QuitEnteringCar(ped);
	}
}

void
Ped_SetFormation(CPed *ped, int32 type)
{
	CPedData *pd = PED(ped);
	// FIX: Formations in GetFormationPosition were in range 1-8, whereas in here it's 0-7.
	//      To not change the behaviour, range in here tweaked by 1 with the use of enum.

	switch (pd->m_pedFormation) {
		case FORMATION_REAR:
		case FORMATION_REAR_LEFT:
		case FORMATION_REAR_RIGHT:
		case FORMATION_FRONT_LEFT:
		case FORMATION_FRONT_RIGHT:
		case FORMATION_LEFT:
		case FORMATION_RIGHT:
		case FORMATION_FRONT:
			break;
		default:
			Error("Unknown formation type, PedAI.cpp");
			break;
	}
	pd->m_pedFormation = type;
}

CVector
Ped_GetFormationPositionV(CPed *ped)
{
	CPedData *pd = PED(ped);
	if (!pd->m_pedInObjective)
		return POS(ped);

	if (PED(pd->m_pedInObjective)->m_nPedState == PED_DEAD) {
		if (!PED(pd->m_pedInObjective)->m_pedInObjective) {
			pd->m_pedInObjective = nil;
			return POS(ped);
		}
		pd->m_pedInObjective = PED(pd->m_pedInObjective)->m_pedInObjective;
	}

	CVector formationOffset;
	float offset = General_GetRandomNumberInRangeFloat(1.f, 1.25f) * 1.75f;
	// The offset of the formation place is worked out in C
	PedLogic_FormationOffset(pd->m_pedFormation, offset, &formationOffset.x);
	return MMulV(MAT(pd->m_pedInObjective), formationOffset); // rouz edit (Claude)
}

void
Ped_PedAnimStepOutCarCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed* ped = (CPed*)arg;

	CVehicle* veh = PED(ped)->m_pMyVehicle;
	if (animAssoc) {
		if ((animAssoc->animId == ANIM_STD_ROLLOUT_LHS || animAssoc->animId == ANIM_STD_ROLLOUT_RHS) && ped && PED(ped)->m_nPedState == PED_FALL) {
			Ped_RestoreHeadingRate(ped);
			return;
		}
		animAssoc->blendDelta = -1000.0f;
		if (animAssoc->animId == ANIM_BIKE_GETOFF_BACK)
			Ped_RestoreHeadingRate(ped);
	}

	if (!veh) {
		Ped_PedSetOutCarCB(nil, ped);
		return;
	}
	CVector posForZ = POS(ped);
	PedPlacement_CFindZ(posForZ.x, posForZ.y, &posForZ.z); // rouz edit (ChatGPT)
	if (POS(ped).z - 0.5f > posForZ.z) {
		Ped_PedSetOutCarCB(nil, ped);
		return;
	}

	PHYS(veh)->m_nStaticFrames = 0;
	PVEC(PHYS(veh)->m_vecMoveSpeed) = VAdd(PVEC(PHYS(veh)->m_vecMoveSpeed), V3(0.001f, 0.001f, 0.001f)); // rouz edit (Claude)
	PVEC(PHYS(veh)->m_vecTurnSpeed) = VAdd(PVEC(PHYS(veh)->m_vecTurnSpeed), V3(0.001f, 0.001f, 0.001f)); // rouz edit (Claude)
	if (!VEH(veh)->bIsBus)
		Vehicle_ProcessOpenDoor(veh, PED(ped)->m_vehDoor, ANIM_STD_GETOUT_LHS, 1.0f);

	/* 
	// Duplicate and only in PC for some reason
	if (!veh) {
		PedSetOutCarCB(nil, ped);
		return;
	}
	*/
	// Delegate to the C implementation
	eDoors door = (eDoors)PedLogic_DoorFromNode(PED(ped)->m_vehDoor);
	bool closeDoor = !Vehicle_IsDoorMissing(veh, door);

	int padNo;
	if (Ped_IsPlayer((CEntity*)ped)) {

		// BUG? This will cause crash if m_nPedType is bigger then 1, there are only 2 pads
		// Delegate to the C implementation
		padNo = PedLogic_PadIndexForType(PED(ped)->m_nPedType);
		CPad* pad = Pad_GetPad(padNo);
		bool engineIsIntact = (VEH(veh)->m_vehType == VEHICLE_TYPE_CAR) && Damage_GetEngineStatus(&AUTO(((CVehicle *)veh))->Damage) >= 225;
		if (!(Pad_ArePlayerControlsDisabled((pad))) && VEH(veh)->m_nDoorLock != CARLOCK_FORCE_SHUT_DOORS
			&& (Pad_GetTarget(pad)
				|| pad->NewState.LeftStickX
				|| pad->NewState.LeftStickY
				|| pad->NewState.DPadUp
				|| pad->NewState.DPadDown
				|| pad->NewState.DPadLeft
				|| pad->NewState.DPadRight)
			|| VEH(veh)->bIsBus
			|| VEH(veh)->m_pCarFire
			|| engineIsIntact) {
			closeDoor = false;
		}
	}

	if (PED(ped)->m_objective == OBJECTIVE_LEAVE_CAR_AND_DIE)
		closeDoor = false;

	if (!closeDoor) {
		if (!Vehicle_IsDoorMissing(veh, door) && !VEH(veh)->bIsBus) {
			Damage_SetDoorStatus(&AUTO(((CVehicle *)veh))->Damage, door, DOOR_STATUS_SWINGING);
		}
		Ped_PedSetOutCarCB(nil, ped);
		return;
	}

	if (PED(ped)->bFleeAfterExitingCar || PED(ped)->bGonnaKillTheCarJacker) {
#ifdef FIX_BUGS
		if (!Vehicle_IsDoorMissing(veh, door))
			Damage_SetDoorStatus(&AUTO(((CVehicle *)veh))->Damage, door, DOOR_STATUS_SWINGING);
		Ped_PedSetOutCarCB(nil, ped);
		return;
#else
		if (!Vehicle_IsDoorMissing(veh, door))
			Damage_SetDoorStatus(&AUTO(((CVehicle *)veh))->Damage, DOOR_FRONT_LEFT, DOOR_STATUS_SWINGING);
#endif
	} else {
		switch (door) {
			case DOOR_FRONT_LEFT:
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_LHS);
				break;
			case DOOR_FRONT_RIGHT:
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_RHS);
				break;
			case DOOR_REAR_LEFT:
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_LHS);
				break;
			case DOOR_REAR_RIGHT:
				// Use the complete C animation manager at the original call boundary
				PED(ped)->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_RHS);
				break;
			default:
				break;
		}
	}

	if (PED(ped)->m_pVehicleAnim)
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetFinishCallback(PED(ped)->m_pVehicleAnim,Ped_PedSetOutCarCB, ped);
	return;
}

void
Ped_LineUpPedWithCar(CPed *ped, int32 phase)
{
	CPhysicalData *ph = PHYS(ped);
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	bool vehIsUpsideDown = false;
	bool stillGettingInOut = false;
	int vehAnim;
	float seatPosMult = 0.0f;
	float currentZ;
	float adjustedTimeStep;
	CVector autoZPos;

	if (Replay_IsPlayingBack()) // rouz edit (ChatGPT)
		return;

	if (!pd->bChangedSeat && phase != LINE_UP_TO_CAR_2) {
		if ((VEH(pd->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BIKE)) {
			if (RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_BIKE_RIDE) ||
				RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_BIKE_RIDE_P)) {
				Ped_SetPedPositionInCar(ped);
				return;
			}
		} else {
			if (RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_CAR_SIT)) {
				Ped_SetPedPositionInCar(ped);
				return;
			}
			if (RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_CAR_SIT_LO)) {
				Ped_SetPedPositionInCar(ped);
				return;
			}
			if (RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_CAR_SIT_P)) {
				Ped_SetPedPositionInCar(ped);
				return;
			}
			if (RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_CAR_SIT_P_LO)) {
				Ped_SetPedPositionInCar(ped);
				return;
			}
		}
		pd->bChangedSeat = true;
	}
	if (phase == LINE_UP_TO_CAR_FALL) {
		Ped_SetPedPositionInCar(ped);
		autoZPos = POS(ped);
		PedPlacement_CFindZ(autoZPos.x, autoZPos.y, &autoZPos.z); // rouz edit (ChatGPT)
		if (pd->m_pVehicleAnim && (pd->m_pVehicleAnim->animId == ANIM_STD_ROLLOUT_LHS || pd->m_pVehicleAnim->animId == ANIM_STD_ROLLOUT_RHS)
			&& autoZPos.z > POS(ped).z) {
			POS(ped).z = autoZPos.z;
		}
		if (pd->m_pVehicleAnim && pd->m_pVehicleAnim->animId == ANIM_BIKE_HIT) {
			if (autoZPos.z > POS(ped).z)
				// Use the complete C association at the original native operation boundary
				POS(ped).z += AnimAssociation_GetProgress(pd->m_pVehicleAnim) * (autoZPos.z - POS(ped).z);

		} else if (pd->m_pVehicleAnim) {
			if (pd->m_pVehicleAnim->animId == ANIM_BIKE_GETOFF_BACK) {
				if (autoZPos.z > POS(ped).z) {
					POS(ped).z += (pd->m_pVehicleAnim->currentTime * (20.f / 7.f)) * (autoZPos.z - POS(ped).z);
				}
			}
		}
		return;
	}
	if (phase == LINE_UP_TO_CAR_START) {
		PVEC(ph->m_vecMoveSpeed) = V3(0.0f, 0.0f, 0.0f);
	}
	CVehicle *veh = pd->m_pMyVehicle;

	// Not quite right, IsUpsideDown func. checks for <= -0.9f.
	if (UP(veh).z <= -0.8f)
		vehIsUpsideDown = true;

	// Delegate to the C implementation
	pd->m_fRotationDest = PedLogic_CarEntryRotation(pd->m_vehDoor, vehIsUpsideDown, VEH(veh)->bIsBus, VHeading(FWD(veh)));

	// Delegate the working out of the seat position multiplier to the C implementation
	PedSeatPosInput seatInput;
	PedSeatPosResult seatResult;
	seatInput.hasAnim = pd->m_pVehicleAnim != nil;
	seatInput.animId = 0;
	seatInput.progress = seatInput.timeLeft = seatInput.totalLength = seatInput.currentTime = 0.0f;
	if (pd->m_pVehicleAnim) {
		vehAnim = pd->m_pVehicleAnim->animId;
		seatInput.animId = vehAnim;
		seatInput.progress = AnimAssociation_GetProgress(pd->m_pVehicleAnim);
		seatInput.timeLeft = AnimAssociation_GetTimeLeft(pd->m_pVehicleAnim);
		seatInput.totalLength = pd->m_pVehicleAnim->hierarchy->totalLength;
		seatInput.currentTime = pd->m_pVehicleAnim->currentTime;
	}
	seatInput.vehIsBus = veh && (VEH(veh)->m_vehType == VEHICLE_TYPE_CAR) && VEH(veh)->bIsBus;
	seatInput.vehIsBike = (VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE);
	seatInput.inVehicle = pd->bInVehicle;
	PedLogic_CarSeatPosMult(&seatInput, &seatResult);
	seatPosMult = seatResult.seatPosMult;
	float zBlend = seatResult.zBlend;
	bool multExtractedFromAnim = seatResult.multExtractedFromAnim;
	bool multExtractedFromAnimBus = seatResult.multExtractedFromAnimBus;

	CVector neededPos;

	if (phase == LINE_UP_TO_CAR_2) {
		neededPos = POS(ped);
	} else {
		neededPos = Ped_GetPositionToOpenCarDoorOffset(veh, pd->m_vehDoor, seatPosMult);
	}

	autoZPos = neededPos;

	if (PHYS(veh)->bIsInWater) {
		if (VEH(veh)->m_vehType == VEHICLE_TYPE_BOAT && Vehicle_IsUpsideDown(veh))
			autoZPos.z += 1.0f;
	} else {
		PedPlacement_CFindZ(autoZPos.x, autoZPos.y, &autoZPos.z); // rouz edit (ChatGPT)
	}

	if (phase == LINE_UP_TO_CAR_END || phase == LINE_UP_TO_CAR_2) {
		neededPos.z = POS(ped).z;

		// Getting out
		if (!VEH(veh)->bIsBus || (VEH(veh)->bIsBus && vehIsUpsideDown)) {
			float nextZSpeed = PVEC(ph->m_vecMoveSpeed).z - GRAVITY * (*Timer_GetTimeStep());

			// If we're not in ground at next step, apply animation
			if (neededPos.z + nextZSpeed >= autoZPos.z) {
				PVEC(ph->m_vecMoveSpeed).z = nextZSpeed;
				Physical_ApplyMoveSpeed(Entity_GetPlaceable((CEntity*)ped), PHYS(ped), (*Timer_GetTimeStep()));
				// Removing below line breaks the animation
				neededPos.z = POS(ped).z;
			} else {
				neededPos.z = autoZPos.z;
				PVEC(ph->m_vecMoveSpeed) = V3(0.0f, 0.0f, 0.0f);
			}
		}
	}

	if (autoZPos.z > neededPos.z) {
		vehAnim = pd->m_pVehicleAnim->animId;
		if ((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE) && (pd->m_pVehicleAnim && vehAnim != ANIM_BIKE_KICK)) {
			float zBlend;
			if (vehAnim != ANIM_BIKE_GETOFF_LHS && vehAnim != ANIM_BIKE_GETOFF_RHS) {
				if (vehAnim != ANIM_BIKE_JUMPON_LHS && vehAnim != ANIM_BIKE_JUMPON_RHS) {
					zBlend = 0.0f;
				} else {
					float animLength = pd->m_pVehicleAnim->hierarchy->totalLength;
					// Delegate the height blend to the C implementation
					zBlend = PedLogic_EnterCarZBlend(pd->m_pVehicleAnim->currentTime, animLength);
				}
			} else {
				zBlend = 1.0f - seatPosMult;
			}
			float curZ = POS(veh).z + FEET_OFFSET;
			neededPos.z = ((curZ - autoZPos.z) - Vehicle_GetHeightAboveRoad(veh)) * zBlend + autoZPos.z;
		} else if (multExtractedFromAnim) {
			neededPos.z += (autoZPos.z - neededPos.z) * zBlend;
		} else {
			currentZ = POS(ped).z;
			if (pd->m_pVehicleAnim && vehAnim != ANIM_STD_VAN_GET_IN_REAR_LHS && vehAnim != ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS && vehAnim != ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS && vehAnim != ANIM_STD_VAN_GET_IN_REAR_RHS) {
				neededPos.z = autoZPos.z;
				PVEC(ph->m_vecMoveSpeed) = V3(0.0f, 0.0f, 0.0f);
			} else if (neededPos.z < currentZ && pd->m_pVehicleAnim && vehAnim != ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS && vehAnim != ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS) {
				// Delegate the time step of the animation to the C implementation
				adjustedTimeStep = PedLogic_AnimTimeStep(pd->m_pVehicleAnim->timeStep);

				// Smoothly change ped position
				// Use the complete C association at the original native operation boundary
				neededPos.z = PedLogic_SmoothZDown(currentZ, neededPos.z, AnimAssociation_GetTimeLeft(pd->m_pVehicleAnim), adjustedTimeStep);
			}
		}
	} else {
		// We may need to raise up the ped
		if (phase == LINE_UP_TO_CAR_START) {
			currentZ = POS(ped).z;

			if (neededPos.z > currentZ) {
				if (multExtractedFromAnimBus) {
					neededPos.z = (neededPos.z - currentZ) * zBlend + currentZ;
				} else {
					if (pd->m_pVehicleAnim &&
						(vehAnim == ANIM_STD_CAR_GET_IN_RHS || vehAnim == ANIM_STD_CAR_GET_IN_LO_RHS || vehAnim == ANIM_STD_CAR_GET_IN_LHS || vehAnim == ANIM_STD_CAR_GET_IN_LO_LHS
							|| vehAnim == ANIM_STD_QUICKJACK || vehAnim == ANIM_STD_VAN_GET_IN_REAR_LHS || vehAnim == ANIM_STD_VAN_GET_IN_REAR_RHS)) {
						// Delegate the time step of the animation to the C implementation
						adjustedTimeStep = PedLogic_AnimTimeStep(pd->m_pVehicleAnim->timeStep);

						// Smoothly change ped position
						// Use the complete C association at the original native operation boundary
						neededPos.z = PedLogic_SmoothZUp(currentZ, neededPos.z, AnimAssociation_GetTimeLeft(pd->m_pVehicleAnim), adjustedTimeStep);
					} else if (PedLogic_EnteringCar(PED(ped)) || pd->m_nPedState == PED_DRIVING && (VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE)) {
						neededPos.z = Max(currentZ, autoZPos.z);
					}
				}
			}
		}
	}

	if ((*Timer_GetTimeInMilliseconds()) < pd->m_nPedStateTimer)
		stillGettingInOut = VEH(veh)->m_vehType != VEHICLE_TYPE_BOAT || pd->bOnBoat;

	if (!stillGettingInOut) {
		pd->m_fRotationCur = pd->m_fRotationDest;
	} else {
		float limitedDest = General_LimitRadianAngle(pd->m_fRotationDest);
		float timeUntilStateChange = (pd->m_nPedStateTimer - (*Timer_GetTimeInMilliseconds()))/600.0f;

		if (timeUntilStateChange <= 0.0f) {
			PVEC(pd->m_vecOffsetSeek).x = 0.0f;
			PVEC(pd->m_vecOffsetSeek).y = 0.0f;
		}
		PVEC(pd->m_vecOffsetSeek).z = 0.0f;

		neededPos = VSub(neededPos, VScale(PVEC(pd->m_vecOffsetSeek), timeUntilStateChange)); // rouz edit (Claude)

		// Delegate to the C implementation
		limitedDest = PedLogic_WrapDestRotation(limitedDest, pd->m_fRotationCur);
		pd->m_fRotationCur -= (pd->m_fRotationCur - limitedDest) * (1.0f - timeUntilStateChange);
	}

	if (seatPosMult > 0.2f || vehIsUpsideDown || (VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE)) {
		(POS(ped) = neededPos);
		Placeable_SetHeading(Entity_GetPlaceable((CEntity*)ped), pd->m_fRotationCur);
	} else {
		CMatrix vehDoorMat = MatCopy(&(*MAT(veh)));
		MPOS(vehDoorMat) = VAdd(MPOS(vehDoorMat), MMul3x3(&vehDoorMat, Ped_GetLocalPositionToOpenCarDoor(veh, pd->m_vehDoor, 0.0f))); // rouz edit (Claude)

		if (pd->m_vehDoor == CAR_WINDSCREEN || VEH(veh)->bIsBus) {
			CMatrix correctionMat = { 0 };
			if (VEH(veh)->bIsBus && (pd->m_vehDoor == CAR_DOOR_LF || pd->m_vehDoor == CAR_DOOR_LR))
				MatSetRotateZ(&correctionMat, -HALFPI);
			else if (VEH(veh)->bIsBus && (pd->m_vehDoor == CAR_DOOR_RF || pd->m_vehDoor == CAR_DOOR_RR))
				MatSetRotateZ(&correctionMat, HALFPI);
			else
				MatSetRotateZ(&correctionMat, PI);

			MatMulInPlace(&vehDoorMat, &correctionMat);
		}
		Matrix_Assign(MAT(ped), &vehDoorMat);
	}

}

void
Ped_SetCarJack(CPed *ped, CVehicle *car)
{
	CPedData *pd = PED(ped);
	uint8 doorFlag;
	eDoors door;
	CPed *pedInSeat = nil;

	if ((VEH(car)->m_vehType == VEHICLE_TYPE_BOAT))
		return;

	// Delegate the choice of door and seat to the C implementation
	PedCarJackDoor carJackDoor;
	PedLogic_CarJackDoor((VEH(car)->m_vehType == VEHICLE_TYPE_BIKE), pd->m_vehDoor, VEH(car)->pPassengers[0] != nil, pd->m_nPedType == PEDTYPE_COP, &carJackDoor);
	doorFlag = carJackDoor.doorFlag;
	door = (eDoors)carJackDoor.door;
	switch (carJackDoor.seat) {
	case 1: pedInSeat = VEH(car)->pDriver; break;
	case 2: pedInSeat = VEH(car)->pPassengers[0]; break;
	case 3: pedInSeat = VEH(car)->pPassengers[1]; break;
	case 4: pedInSeat = VEH(car)->pPassengers[2]; break;
	default: break;
	}

	if(VEH(car)->bIsBus)
		pedInSeat = VEH(car)->pDriver;

	if (pd->m_fHealth > 0.0f && (Ped_IsPlayer((CEntity*)ped) || pd->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT || pd->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS ||
					pd->CharCreatedBy == MISSION_CHAR ||  (VEH(car)->VehicleCreatedBy != MISSION_VEHICLE && ENT(car)->m_modelIndex != MI_DODO)))
		if (pedInSeat && !Ped_IsPedDoingDriveByShooting((CPed*)pedInSeat) && PED(pedInSeat)->m_nPedState == PED_DRIVING)
			if (pd->m_nPedState != PED_CARJACK && !pd->m_pVehicleAnim)
				if ((Vehicle_IsDoorReady(car, door) || Vehicle_IsDoorFullyOpen(car, door)))
					if (!VEH(car)->bIsBeingCarJacked && !(doorFlag & VEH(car)->m_nGettingInFlags) && !(doorFlag & VEH(car)->m_nGettingOutFlags))
						Ped_SetCarJack_AllClear(ped, car, pd->m_vehDoor, doorFlag);
}

void
Ped_SetCarJack_AllClear(CPed *ped, CVehicle *car, uint32 doorNode, uint32 doorFlag)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (pd->m_nPedState != PED_SEEK_CAR)
		Ped_SetStoredState(ped);

	pd->m_pSeekTarget = (CEntity*)car; // rouz edit (Claude)
	References_RegisterReference((CEntity*)pd->m_pSeekTarget, ((CEntity**)&pd->m_pSeekTarget));
	Ped_SetPedState((CEntity*)ped, PED_CARJACK);
	VEH(car)->bIsBeingCarJacked = true;
	pd->m_pMyVehicle = (CVehicle*)pd->m_pSeekTarget;
	References_RegisterReference((CEntity*)pd->m_pMyVehicle, ((CEntity**)&pd->m_pMyVehicle));
	VEH(((CVehicle*)pd->m_pSeekTarget))->m_nNumGettingIn++;

	if (pd->m_nPedType == PEDTYPE_COP)
		Ped_Say((CEntity*)ped, SOUND_PED_ARREST_COP);
	else if (VEH(car)->m_nDoorLock == CARLOCK_UNLOCKED)
		Ped_SayTime(ped, SOUND_PED_CAR_JACKING, 1000);

	CVector carEnterPos;
	carEnterPos = Ped_GetPositionToOpenCarDoorV(car, pd->m_vehDoor);

	VEH(car)->m_nGettingInFlags |= doorFlag;
	PVEC(pd->m_vecOffsetSeek) = VSub(carEnterPos, POS(ped)); // rouz edit (Claude)
	pd->m_nPedStateTimer = (*Timer_GetTimeInMilliseconds()) + 600;

	if((VEH(car)->m_vehType == VEHICLE_TYPE_BIKE)){
		ed->bUsesCollision = false;
		Ped_PedAnimAlignCB(nil, ped);
	} else {
		// Delegate the height to climb to the C implementation
		float zDiff = PedLogic_ClimbHeight(carEnterPos.z, POS(ped).z);
		ed->bUsesCollision = false;

		if (pd->m_vehDoor == CAR_DOOR_LF || pd->m_vehDoor == CAR_DOOR_LR)
			// Use the complete C animation manager at the original call boundary
			pd->m_pVehicleAnim = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, zDiff > 4.4f ? ANIM_STD_CAR_ALIGNHI_DOOR_LHS : ANIM_STD_CAR_ALIGN_DOOR_LHS, 4.0f);
		else
			// Use the complete C animation manager at the original call boundary
			pd->m_pVehicleAnim = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, zDiff > 4.4f ? ANIM_STD_CAR_ALIGNHI_DOOR_RHS : ANIM_STD_CAR_ALIGN_DOOR_RHS, 4.0f);

		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetFinishCallback(pd->m_pVehicleAnim, Ped_PedAnimAlignCB, ped);
	}
}

void
Ped_SetBeingDraggedFromCar(CPed *ped, CVehicle *veh, uint32 vehEnterType, bool quickJack)
{
	CPhysicalData *ph = PHYS(ped);
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (pd->m_nPedState == PED_DRAG_FROM_CAR)
		return;

	ed->bUsesCollision = false;
	PVEC(ph->m_vecMoveSpeed) = V3(0.0f, 0.0f, 0.0f);
	pd->m_nLastPedState = PED_IDLE;
	Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
	pd->m_pSeekTarget = (CEntity*)veh; // rouz edit (Claude)
	References_RegisterReference((CEntity*)pd->m_pSeekTarget, ((CEntity **) &pd->m_pSeekTarget));

	if ((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE)) {
		BIKE(((CBike*)veh))->bIsBeingPickedUp = true;
		if (VEH(veh)->pPassengers[0] != ped && (vehEnterType != CAR_WINDSCREEN || VEH(veh)->pPassengers[0]))
			pd->m_vehDoor = CAR_DOOR_LF;
		else
			pd->m_vehDoor = CAR_DOOR_LR;
	} else {
		pd->m_vehDoor = vehEnterType;
	}

	if (pd->m_vehDoor == CAR_DOOR_LF) {
		if (VEH(veh)->pDriver && Ped_IsPlayer((CEntity*)VEH(veh)->pDriver))
			(ENT(veh)->m_status = STATUS_PLAYER_DISABLED);
		else
			(ENT(veh)->m_status = STATUS_ABANDONED);
	}
	Ped_RemoveInCarAnims(ped);
	Ped_SetMoveState((CEntity*)ped, PEDMOVE_NONE);
	Ped_LineUpPedWithCar(ped, ((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE) ? LINE_UP_TO_CAR_FALL : LINE_UP_TO_CAR_START));
	pd->m_pVehicleAnim = nil;
	Ped_SetPedState((CEntity*)ped, PED_DRAG_FROM_CAR);
	pd->bChangedSeat = false;
	pd->bWillBeQuickJacked = quickJack;

	Placeable_SetHeading(Entity_GetPlaceable((CEntity*)ped), pd->m_fRotationCur);

	Ped_Say((CEntity*)ped, SOUND_PED_CAR_JACKED);
	Ped_SetRadioStation(ped);

	if((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE))
		VEH(veh)->m_nGettingOutFlags |= GetBikeDoorFlagInclJumpInFromFront(pd->m_vehDoor);
	else
		VEH(veh)->m_nGettingOutFlags |= GetCarDoorFlag(pd->m_vehDoor);
}

void
Ped_BeingDraggedFromCar(CPed *ped)
{
	CPhysicalData *ph = PHYS(ped);
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	AnimationId enterAnim;
	bool dontRunAnim = false;

	if (!pd->m_pVehicleAnim) {
		// Use the complete C animation manager at the original call boundary
		AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), pd->m_animGroup, ANIM_STD_IDLE, 1000.0f);

		AssocGroupId assocGroup;
		if (pd->m_pMyVehicle && (VEH(pd->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BIKE)) {
			enterAnim = ANIM_BIKE_HIT;
			assocGroup = BIKE(((CBike*)pd->m_pMyVehicle))->m_bikeAnimType;

		} else {
			if (pd->m_vehDoor == CAR_DOOR_LF || pd->m_vehDoor == CAR_DOOR_LR) {
				if (pd->bWillBeQuickJacked && pd->m_vehDoor == CAR_DOOR_LF) {
					enterAnim = ANIM_STD_QUICKJACKED;
				} else if (VEH(pd->m_pMyVehicle)->bLowVehicle) {
					enterAnim = ANIM_STD_JACKEDCAR_LO_LHS;
				} else {
					enterAnim = ANIM_STD_JACKEDCAR_LHS;
				}
			} else if (pd->m_vehDoor == CAR_DOOR_RF || pd->m_vehDoor == CAR_DOOR_RR) {
				if (VEH(pd->m_pMyVehicle)->bLowVehicle)
					enterAnim = ANIM_STD_JACKEDCAR_LO_RHS;
				else
					enterAnim = ANIM_STD_JACKEDCAR_RHS;
			} else
				dontRunAnim = true;

			assocGroup = ASSOCGRP_STD;
		}

		if (!dontRunAnim)
			// Use the complete C animation manager at the original call boundary
			pd->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ed->m_rwObject), assocGroup, enterAnim);

		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetFinishCallback(pd->m_pVehicleAnim, Ped_PedSetDraggedOutCarCB, ped);

		if (pd->m_pMyVehicle && (VEH(pd->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BIKE)) {
			Ped_LineUpPedWithCar(ped, LINE_UP_TO_CAR_FALL);
		} else {
			Ped_LineUpPedWithCar(ped, LINE_UP_TO_CAR_START);
		}
		return;

	} else if (pd->m_pVehicleAnim->animId == ANIM_BIKE_HIT) {
		Ped_LineUpPedWithCar(ped, LINE_UP_TO_CAR_FALL);

	} else if (pd->m_pVehicleAnim->currentTime <= 1.4f) {
		PVEC(ph->m_vecMoveSpeed) = V3(0.0f, 0.0f, 0.0f);
		Ped_LineUpPedWithCar(ped, LINE_UP_TO_CAR_START);

	} else {
		Ped_LineUpPedWithCar(ped, LINE_UP_TO_CAR_2);
	}

	static float mult = 5.f;
	if (pd->m_objective == OBJECTIVE_LEAVE_CAR_AND_DIE) {
		if (pd->m_pMyVehicle) {
			Vehicle_ProcessOpenDoor(pd->m_pMyVehicle, pd->m_vehDoor, ANIM_STD_NUM, pd->m_pVehicleAnim->currentTime * mult);
		}
	}
}

void
Ped_SetEnterCar(CPed *ped, CVehicle *car, uint32 unused)
{
	CPedData *pd = PED(ped);
	if (Cranes_IsThisCarBeingCarriedByAnyCrane(car)) {
		Ped_RestorePreviousState(ped);
		Ped_RestorePreviousObjective(ped);
	} else {
		// Delegate the choice of door to the C implementation
		int doorFlagValue, doorValue;
		PedLogic_EnterCarDoor((VEH(car)->m_vehType == VEHICLE_TYPE_BIKE), pd->m_vehDoor, VEH(car)->m_nNumMaxPassengers, &doorFlagValue, &doorValue);
		uint8 doorFlag = doorFlagValue;
		eDoors door = (eDoors)doorValue;
		if (!Ped_IsPedInControl((CEntity*)ped) || pd->m_fHealth <= 0.0f
			|| doorFlag & VEH(car)->m_nGettingInFlags || doorFlag & VEH(car)->m_nGettingOutFlags
			|| VEH(car)->bIsBeingCarJacked || pd->m_pVehicleAnim
			|| doorFlag && !Vehicle_IsDoorReady(car, door) && !Vehicle_IsDoorFullyOpen(car, door))
			Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
		else
			Ped_SetEnterCar_AllClear(ped, car, pd->m_vehDoor, doorFlag);
	}
}

void
Ped_SetEnterCar_AllClear(CPed *ped, CVehicle *car, uint32 doorNode, uint32 doorFlag)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	float zDiff = 0.0f;
	VEH(car)->m_nGettingInFlags |= doorFlag;
	pd->bVehEnterDoorIsBlocked = false;
	if (pd->m_nPedState != PED_SEEK_CAR && pd->m_nPedState != PED_SEEK_IN_BOAT)
		Ped_SetStoredState(ped);

	pd->m_pSeekTarget = (CEntity*)car; // rouz edit (Claude)
	References_RegisterReference((CEntity*)pd->m_pSeekTarget, ((CEntity **) &pd->m_pSeekTarget));
	pd->m_vehDoor = doorNode;
	Ped_SetPedState((CEntity*)ped, PED_ENTER_CAR);
	if (pd->m_vehDoor == CAR_DOOR_RF && pd->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER && !(VEH(car)->m_vehType == VEHICLE_TYPE_BIKE)) {
		VEH(car)->bIsBeingCarJacked = true;
	}

	pd->m_pMyVehicle = (CVehicle*)pd->m_pSeekTarget;
	References_RegisterReference((CEntity*)pd->m_pMyVehicle, ((CEntity**) &pd->m_pMyVehicle));
	VEH(((CVehicle*)pd->m_pSeekTarget))->m_nNumGettingIn++;
	ed->bUsesCollision = false;
	CVector doorOpenPos = Ped_GetPositionToOpenCarDoorV(car, pd->m_vehDoor);

	// Because buses have stairs
	if (!VEH(pd->m_pMyVehicle)->bIsBus)
		zDiff = PedLogic_ClimbHeight(doorOpenPos.z, POS(ped).z);

	PVEC(pd->m_vecOffsetSeek) = VSub(doorOpenPos, POS(ped)); // rouz edit (Claude)
	pd->m_nPedStateTimer = (*Timer_GetTimeInMilliseconds()) + 600;

	if ((VEH(car)->m_vehType == VEHICLE_TYPE_BOAT)) {
		if (VEH(car)->pHandling->Flags & HANDLING_SIT_IN_BOAT)
			// Use the complete C animation manager at the original call boundary
			pd->m_pVehicleAnim = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_SIT, 100.0f);
		else
			// Use the complete C animation manager at the original call boundary
			pd->m_pVehicleAnim = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_BOAT_DRIVE, 100.0f);

		Ped_PedSetInCarCB(nil, ped);
		pd->bVehExitWillBeInstant = true;

	} else if ((VEH(car)->m_vehType == VEHICLE_TYPE_BIKE)) {
		Ped_PedAnimAlignCB(0, ped);
		VEH(car)->AutoPilot.m_nCruiseSpeed = 0;

	} else {
		if (pd->m_vehDoor == CAR_DOOR_LF || pd->m_vehDoor == CAR_DOOR_LR)
			// Use the complete C animation manager at the original call boundary
			pd->m_pVehicleAnim = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, zDiff > 4.4f ? ANIM_STD_CAR_ALIGNHI_DOOR_RHS : ANIM_STD_CAR_ALIGN_DOOR_RHS, 4.0f);
		else
			// Use the complete C animation manager at the original call boundary
			pd->m_pVehicleAnim = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, zDiff > 4.4f ? ANIM_STD_CAR_ALIGNHI_DOOR_LHS : ANIM_STD_CAR_ALIGN_DOOR_LHS, 4.0f);
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetFinishCallback(pd->m_pVehicleAnim, Ped_PedAnimAlignCB, ped);
	}
}

void
Ped_EnterCar(CPed *ped)
{
	CPhysicalData *ph = PHYS(ped);
	CPedData *pd = PED(ped);
	if ((pd->m_pMyVehicle != nil && ENT(((CEntity*)pd->m_pMyVehicle))->m_status != STATUS_WRECKED) && pd->m_fHealth > 0.0f) {
		CVehicle *veh = pd->m_pMyVehicle;

		// Not used.
		// CVector posForDoor = GetPositionToOpenCarDoor(veh, m_vehDoor);

		if (Vehicle_CanPedOpenLocks(veh, ped)) {
			if (pd->m_vehDoor && pd->m_pVehicleAnim) {
				Vehicle_ProcessOpenDoor(veh, pd->m_vehDoor, pd->m_pVehicleAnim->animId, pd->m_pVehicleAnim->currentTime);
			}
		}
		pd->bIsInTheAir = false;
		Ped_LineUpPedWithCar(ped, LINE_UP_TO_CAR_START);
		if ((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE)) {
			CBike *bike = (CBike*)veh;
			if (ENT(bike)->m_status == STATUS_ABANDONED && !BIKE(bike)->bIsBeingPickedUp && pd->m_pVehicleAnim) {
				int anim = pd->m_pVehicleAnim->animId;

				// One is pickup and other one is pullup, not same :p
				if ((anim == ANIM_STD_BIKE_PICKUP_LHS || anim == ANIM_STD_BIKE_PICKUP_RHS) && pd->m_pVehicleAnim->currentTime > 0.4667f)
					BIKE(bike)->bIsBeingPickedUp = true;
				else if ((anim == ANIM_STD_BIKE_PULLUP_LHS || anim == ANIM_STD_BIKE_PULLUP_RHS) && pd->m_pVehicleAnim->currentTime > 0.4667f)
					BIKE(bike)->bIsBeingPickedUp = true;
			} else if (pd->m_nPedState == PED_CARJACK && pd->m_pVehicleAnim) {
				if (pd->m_pVehicleAnim->currentTime > 0.4f && pd->m_pVehicleAnim->currentTime - pd->m_pVehicleAnim->timeStep <= 0.4f) {
					int anim = pd->m_pVehicleAnim->animId;
					if (anim == ANIM_BIKE_KICK) {
						DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_187, 3.0f);
					} else if (anim == ANIM_STD_BIKE_ELBOW_LHS || anim == ANIM_STD_BIKE_ELBOW_RHS) {
						DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_186, 3.0f);
					}
				}
			}
		}
	} else {
		Ped_QuitEnteringCar(ped);
		Ped_SetDie(ped, ANIM_STD_KO_FRONT, 4.0f, 0.0f);
	}
}

void
Ped_QuitEnteringCar(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	CVehicle *veh = pd->m_pMyVehicle;
	if (pd->m_pVehicleAnim)
		pd->m_pVehicleAnim->blendDelta = -1000.0f;
	
	Ped_RestartNonPartialAnims(ped);

	if (!RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_IDLE))
		// Use the complete C animation manager at the original call boundary
		AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), pd->m_animGroup, ANIM_STD_IDLE, 100.0f);
	
	if (veh) {
		if (pd->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || pd->m_nPedState == PED_CARJACK)
			VEH(veh)->bIsBeingCarJacked = false;

		if (VEH(veh)->m_nNumGettingIn != 0)
			VEH(veh)->m_nNumGettingIn--;

		if (pd->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || pd->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER)
			Ped_RestorePreviousObjective(ped);

		if ((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE)) {
			VEH(veh)->m_nGettingInFlags &= ~GetBikeDoorFlag(pd->m_vehDoor);
			BIKE(((CBike*)veh))->bIsBeingPickedUp = false;
		} else
			VEH(veh)->m_nGettingInFlags &= ~GetEnterCarDoorFlag(pd->m_vehDoor, VEH(veh)->m_nNumMaxPassengers);
	}

	ed->bUsesCollision = true;

	if (PedLogic_DyingOrDead(PED(ped))) {
		if (pd->m_pVehicleAnim) {
			pd->m_pVehicleAnim->blendDelta = -4.0f;
			pd->m_pVehicleAnim->flags |= ASSOC_DELETEFADEDOUT;
			pd->m_pVehicleAnim->flags &= ~ASSOC_RUNNING;
		}
	} else
		Ped_SetIdle((CEntity*)ped);

	pd->m_pVehicleAnim = nil;
	
	if (veh) {
		if (VEH(veh)->AutoPilot.m_nCruiseSpeed == 0 && VEH(veh)->VehicleCreatedBy == RANDOM_VEHICLE)
			VEH(veh)->AutoPilot.m_nCruiseSpeed = 17;
	}
}

void
Ped_SetExitBoat(CPed *ped, CVehicle *boat)
{
	CPhysicalData *ph = PHYS(ped);
	CPedData *pd = PED(ped);
	Ped_SetPedState((CEntity*)ped, PED_IDLE);
	CVector newPos = POS(ped);
	Ped_RemoveInCarAnims(ped);
	CColModel* boatCol = EntityColModel(boat);
	if (Vehicle_IsUpsideDown((CVehicle*)boat)) {
		newPos = V3(0.0f, 0.0f, boatCol->boundingBox.min.z);
		newPos = MMulV(MAT(boat), newPos); // rouz edit (Claude)
		newPos.z += 1.0f;
		pd->m_vehDoor = CAR_DOOR_RF;
		Ped_PedSetOutCarCB(nil, ped);
		pd->bIsStanding = true;
		pd->m_pCurSurface = (CEntity*)boat; // rouz edit (Claude)
		References_RegisterReference((CEntity*)pd->m_pCurSurface, ((CEntity**)&pd->m_pCurSurface));
		pd->m_pCurrentPhysSurface = (CPhysical*)boat; // rouz edit (Claude)
	} else {
		if (ENT(boat)->m_modelIndex == MI_SKIMMER) {
			if (!PHYS(boat)->bIsInWater) {
				pd->m_vehDoor = CAR_DOOR_RF;
				Ped_PedSetOutCarCB(nil, ped);
				pd->bIsStanding = true;
				Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
				pd->bTryingToReachDryLand = true;
				float upMult = 1.04f + boatCol->boundingBox.min.z;
				float rightMult = 0.6f * boatCol->boundingBox.max.x;
				newPos = VAdd(VAdd(VScale(UP(boat), upMult), VScale(RIGHT(boat), rightMult)), POS(boat)); // rouz edit (Claude)
				(POS(ped) = newPos);
				if (pd->m_pMyVehicle) {
					Ped_PositionPedOutOfCollision(ped);
				} else {
					pd->m_pMyVehicle = boat;
					Ped_PositionPedOutOfCollision(ped);
					pd->m_pMyVehicle = nil;
				}
				return;
			}

			newPos.z += 2.0f;
		}
		pd->m_vehDoor = CAR_DOOR_RF;
		Ped_PedSetOutCarCB(nil, ped);
		pd->bIsStanding = true;
		pd->m_pCurSurface = (CEntity*)boat; // rouz edit (Claude)
		References_RegisterReference((CEntity*)pd->m_pCurSurface, ((CEntity**)&pd->m_pCurSurface));
		pd->m_pCurrentPhysSurface = (CPhysical*)boat; // rouz edit (Claude)
		CColPoint foundCol;
		CEntity *foundEnt = nil;
		if (ProcessVerticalLine(newPos, newPos.z - 1.4f, &foundCol, &foundEnt, false, true, false, false, false, false, nil))
			newPos.z = FEET_OFFSET + foundCol.point.z;
	}
	(POS(ped) = newPos);
	Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
	PVEC(ph->m_vecMoveSpeed) = PVEC(PHYS(boat)->m_vecMoveSpeed);
}

// wantedDoorNode = 0 means that func. will determine it
void
Ped_SetExitCar(CPed *ped, CVehicle *veh, uint32 wantedDoorNode)
{
	CPhysicalData *ph = PHYS(ped);
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	uint32 optedDoorNode = wantedDoorNode;
	bool teleportNeeded = false;
	bool isLow = !!VEH(veh)->bLowVehicle;

	bool canJumpOut = false;
	if (!Vehicle_CanPedExitCar(veh, false) && !pd->bBusJacked) {
		if (Ped_IsPlayer((CEntity*)ped)) {
			canJumpOut = (VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE) ? Vehicle_CanPedJumpOffBike(veh) : Vehicle_CanPedJumpOutCar(veh);
		}
		if (!canJumpOut) {
			if (VEH(veh)->pDriver) {
				if (Ped_IsPlayer((CEntity*)VEH(veh)->pDriver)) {
					if (VEH(veh)->pDriver != ped) {
						pd->m_leaveCarTimer = (*Timer_GetTimeInMilliseconds()) + 5000;
						pd->bHeldHostageInCar = true;
					}
				} else {
					VEH(veh)->AutoPilot.m_nCruiseSpeed = 0;
					VEH(veh)->AutoPilot.m_nCarMission = MISSION_NONE;
				}
			}
			return;
		}
	}

	if (pd->m_nPedState == PED_EXIT_CAR || pd->m_nPedState == PED_DRAG_FROM_CAR)
		return;

	PVEC(ph->m_vecMoveSpeed) = V3(0.0f, 0.0f, 0.0f);
	PVEC(ph->m_vecTurnSpeed) = V3(0.0f, 0.0f, 0.0f);
	if (wantedDoorNode == 0) {
		// Delegate to the C implementation
		int slot = -1;
		int slotsToCheck = VEH(veh)->m_nNumMaxPassengers > 3 ? VEH(veh)->m_nNumMaxPassengers : 3;
		for (int i = 0; i < slotsToCheck; ++i) {
			if (VEH(veh)->pPassengers[i] == ped) {
				slot = i;
				break;
			}
		}
		optedDoorNode = PedLogic_DefaultExitDoor((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE), canJumpOut, VEH(veh)->bIsBus, VEH(veh)->pDriver == ped, slot);
	}
	bool someoneExitsFromOurExitDoor = false;
	bool someoneEntersFromOurExitDoor = false;
	// Delegate to the C implementation
	PedLogic_ExitDoorBusy((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE), optedDoorNode, VEH(veh)->m_nGettingInFlags, VEH(veh)->m_nGettingOutFlags, &someoneEntersFromOurExitDoor, &someoneExitsFromOurExitDoor);
	if (someoneEntersFromOurExitDoor && pd->m_objective == OBJECTIVE_LEAVE_CAR) {
		Ped_RestorePreviousObjective(ped);
		return;
	}
	if (!someoneExitsFromOurExitDoor || pd->m_nPedType == PEDTYPE_COP && VEH(veh)->bIsBus) {
#if defined GTAVC_JP_PATCH || defined FIX_BUGS
		if (VEH(veh)->pDriver == ped && !Ped_IsPlayer((CEntity*)ped) && veh == (void*)GameLogic_pShortCutTaxi) { // rouz edit (Claude)
			pd->m_objective = OBJECTIVE_NONE;
			return;
		}
#endif
		bool thereIsRoom;
		if (canJumpOut) {
			thereIsRoom = 1;
		} else {
			// Again, unused...
			// CVector exitPos = GetPositionToOpenCarDoor(veh, optedDoorNode);
			thereIsRoom = Vehicle_IsRoomForPedToLeaveCar(veh, optedDoorNode, nil);
		}

		if (!thereIsRoom) {
			bool trySideSeat = false;
			CPed *pedOnSideSeat;
			int firstOptedDoor = optedDoorNode;
			if ((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE)) {
				// Delegate to the C implementation
				optedDoorNode = PedLogic_MirrorDoor(optedDoorNode);
			} else {
				switch (optedDoorNode) {
					case CAR_DOOR_RF:
						if (VEH(veh)->pDriver || VEH(veh)->m_nGettingInFlags & CAR_DOOR_FLAG_LF) {
							pedOnSideSeat = VEH(veh)->pDriver;
							trySideSeat = true;
						} else
							optedDoorNode = CAR_DOOR_LF;

						break;
					case CAR_DOOR_RR:
						if (VEH(veh)->pPassengers[1] || VEH(veh)->m_nGettingInFlags & CAR_DOOR_FLAG_LR) {
							pedOnSideSeat = VEH(veh)->pPassengers[1];
							trySideSeat = true;
						} else
							optedDoorNode = CAR_DOOR_LR;

						break;
					case CAR_DOOR_LF:
						if (VEH(veh)->pPassengers[0] || VEH(veh)->m_nGettingInFlags & CAR_DOOR_FLAG_RF) {
							pedOnSideSeat = VEH(veh)->pPassengers[0];
							trySideSeat = true;
						} else
							optedDoorNode = CAR_DOOR_RF;

						break;
					case CAR_DOOR_LR:
						if (VEH(veh)->pPassengers[2] || VEH(veh)->m_nGettingInFlags & CAR_DOOR_FLAG_RR) {
							pedOnSideSeat = (CPed*)VEH(veh)->pPassengers[2];
							trySideSeat = true;
						} else
							optedDoorNode = CAR_DOOR_RR;

						break;
					default:
						break;
				}
			}
			if (trySideSeat) {
				if (!pedOnSideSeat || !Ped_IsPlayer((CEntity*)ped) && pd->CharCreatedBy != MISSION_CHAR)
					return;

				// Delegate to the C implementation
				optedDoorNode = PedLogic_MirrorDoor(optedDoorNode);
			}
			// ...
			// CVector exitPos = GetPositionToOpenCarDoor(veh, optedDoorNode);
			if (!Vehicle_IsRoomForPedToLeaveCar(veh, optedDoorNode, nil)) {
				if (!Ped_IsPlayer((CEntity*)ped) && pd->CharCreatedBy != MISSION_CHAR)
					return;

				// needed for PositionPedOutOfCollision()
				optedDoorNode = firstOptedDoor;
				pd->m_vehDoor = firstOptedDoor;
				Ped_PositionPedOutOfCollision(ped);
				teleportNeeded = true;
			}
		}

		if (!teleportNeeded && Vehicle_IsOnItsSide(veh)) {
			pd->m_vehDoor = optedDoorNode;
			Ped_PositionPedOutOfCollision(ped);
			teleportNeeded = true;
		}

		if (pd->m_nPedState == PED_FLEE_POS) {
			pd->m_nLastPedState = PED_FLEE_POS;
			pd->m_nPrevMoveState = PEDMOVE_RUN;
			Ped_SetMoveState((CEntity*)ped, PEDMOVE_SPRINT);
		} else {
			pd->m_nLastPedState = PED_IDLE;
			pd->m_nPrevMoveState = PEDMOVE_STILL;
			Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
		}

		ed->bUsesCollision = false;
		pd->m_pSeekTarget = (CEntity*)veh; // rouz edit (Claude)
		References_RegisterReference((CEntity*)pd->m_pSeekTarget, ((CEntity**) &pd->m_pSeekTarget));
		pd->m_vehDoor = optedDoorNode;
		Ped_SetPedState((CEntity*)ped, PED_EXIT_CAR);
		if (pd->m_pVehicleAnim && pd->m_pVehicleAnim->flags & ASSOC_PARTIAL)
			pd->m_pVehicleAnim->blendDelta = -1000.0f;
		Ped_RemoveInCarAnims(ped);
		Ped_SetMoveState((CEntity*)ped, PEDMOVE_NONE);
		// Use the complete C animation manager at the original call boundary
		AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), pd->m_animGroup, ANIM_STD_IDLE, 100.0f);
		VEH(veh)->AutoPilot.m_nCruiseSpeed = 0;

		if (teleportNeeded) {
			Ped_PedSetOutCarCB(nil, ped);
		} else {
			if (UP(veh).z <= -0.8f && !(VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE)) {
				if (pd->m_vehDoor == CAR_DOOR_RF || pd->m_vehDoor == CAR_DOOR_RR) {
					// Use the complete C animation manager at the original call boundary
					pd->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_CRAWLOUT_RHS);
				} else if (pd->m_vehDoor == CAR_DOOR_LF || pd->m_vehDoor == CAR_DOOR_LR) {
					// Use the complete C animation manager at the original call boundary
					pd->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_CRAWLOUT_LHS);
				}
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetFinishCallback(pd->m_pVehicleAnim, Ped_PedSetOutCarCB, ped);

			} else if ((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE)) {
				CBike* bike = (CBike*)veh;
				// Delegate the choice of animation and doors to the C implementation
				int bikeExitAnim;
				if (PedLogic_BikeExitAnim(pd->m_vehDoor, &bikeExitAnim))
					pd->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ed->m_rwObject), BIKE(bike)->m_bikeAnimType, bikeExitAnim);
				int8 exitFlags = PedLogic_BikeExitFlags(pd->m_vehDoor);

				// Passenger get off
				if (pd->m_vehDoor == CAR_BUMP_REAR || pd->m_vehDoor == CAR_BOOT) {
					// Use the complete C association at the original native operation boundary
					AnimAssociation_SetFinishCallback(pd->m_pVehicleAnim, Ped_GetRestoreHeadingRateCB(), ped);
					pd->m_headingRate = 0.0f;

				} else {
					VEH(veh)->m_nGettingOutFlags |= exitFlags;
					// Use the complete C association at the original native operation boundary
					AnimAssociation_SetFinishCallback(pd->m_pVehicleAnim, Ped_PedAnimStepOutCarCB, ped);
				}

			} else {
				// Delegate the choice of animation to the C implementation
				int32 exitGroup, exitAnim;
				if (PedLogic_CarExitAnim(pd->m_vehDoor, canJumpOut, VEH(veh)->bIsBus, VEH(veh)->bIsVan, isLow, &exitGroup, &exitAnim))
					pd->m_pVehicleAnim = AnimManager_AddAnimation(((RpClump*)ed->m_rwObject), exitGroup, exitAnim);
				if (!pd->bBusJacked && !canJumpOut) {
					VEH(veh)->m_nGettingOutFlags |= GetCarDoorFlag(pd->m_vehDoor);
				}
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetFinishCallback(pd->m_pVehicleAnim, canJumpOut ? Ped_GetRestoreHeadingRateCB() : Ped_PedAnimStepOutCarCB, ped);
			}
		}
		pd->bChangedSeat = false;
		if (VEH(veh)->bIsBus)
			pd->bRenderPedInCar = true;

		Ped_SetRadioStation(ped);
		if (VEH(veh)->pDriver == ped) {
			if (Ped_IsPlayer((CEntity*)ped))
				(ENT(veh)->m_status = STATUS_PLAYER_DISABLED);
			else
				(ENT(veh)->m_status = STATUS_ABANDONED);
		}
	}
}

void
Ped_ExitCar(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (!pd->m_pVehicleAnim) {
		if ((pd->bInVehicle && pd->m_pMyVehicle)) {
			if ((VEH(pd->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BIKE)) {
				if (pd->m_vehDoor == CAR_BOOT || pd->m_vehDoor == CAR_BUMP_REAR) {
					Bike_KnockOffRider((CVehicle*)((CBike*)pd->m_pMyVehicle), WEAPONTYPE_UNARMED, 0, ped, false);
				}
			} else if ((VEH(pd->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_CAR)) {
				if (RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_ROLLOUT_LHS)) {
					Automobile_KnockPedOutCar((CVehicle*)((CVehicle *)pd->m_pMyVehicle), WEAPONTYPE_UNIDENTIFIED, CAR_DOOR_LF, ped);
				} else if (RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_ROLLOUT_RHS)) {
					Automobile_KnockPedOutCar((CVehicle*)((CVehicle *)pd->m_pMyVehicle), WEAPONTYPE_UNIDENTIFIED, CAR_DOOR_RF, ped);
				}
			}
		}
		return;
	}

	AnimationId exitAnim = (AnimationId) pd->m_pVehicleAnim->animId;
	float animTime = pd->m_pVehicleAnim->currentTime;

	if (exitAnim == ANIM_BIKE_GETOFF_BACK) {
		if (animTime > 0.35f && pd->m_pMyVehicle && (VEH(pd->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BIKE))
			Bike_KnockOffRider((CVehicle*)((CBike*)pd->m_pMyVehicle), WEAPONTYPE_UNARMED, 0, ped, false);
		else
			Ped_LineUpPedWithCar(ped, LINE_UP_TO_CAR_FALL);

	} else if (exitAnim == ANIM_STD_ROLLOUT_LHS || exitAnim == ANIM_STD_ROLLOUT_RHS) {
		if (animTime > 0.07f && pd->m_pMyVehicle && (VEH(pd->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_CAR)) {
			if (exitAnim == ANIM_STD_ROLLOUT_LHS) {
				Automobile_KnockPedOutCar((CVehicle*)((CVehicle *)pd->m_pMyVehicle), WEAPONTYPE_UNIDENTIFIED, CAR_DOOR_LF, ped);
			} else {
				Automobile_KnockPedOutCar((CVehicle*)((CVehicle *)pd->m_pMyVehicle), WEAPONTYPE_UNIDENTIFIED, CAR_DOOR_RF, ped);
			}
		} else {
			Ped_LineUpPedWithCar(ped, LINE_UP_TO_CAR_FALL);
		}
	} else {
		Vehicle_ProcessOpenDoor(pd->m_pMyVehicle, pd->m_vehDoor, exitAnim, animTime);

		if (pd->m_pSeekTarget) {
			// Car is upside down
			if (UP(pd->m_pMyVehicle).z > -0.8f) {
				if (exitAnim == ANIM_STD_CAR_CLOSE_RHS || exitAnim == ANIM_STD_CAR_CLOSE_LHS || animTime > 0.3f)
					Ped_LineUpPedWithCar(ped, LINE_UP_TO_CAR_END);
				else
					Ped_LineUpPedWithCar(ped, (ENT(pd->m_pMyVehicle)->m_modelIndex == MI_DODO ? LINE_UP_TO_CAR_END : LINE_UP_TO_CAR_START));
			}
			else {
				Ped_LineUpPedWithCar(ped, LINE_UP_TO_CAR_END);
			}
		}

		// If there is someone in front of the door, make him fall while we exit.
		if (pd->m_nPedState == PED_EXIT_CAR) {
			CPed* foundPed = nil;
			for (int i = 0; i < pd->m_numNearPeds; i++) {
				if (VMagSqr2D(VSub(POS(pd->m_nearPeds[i]), POS(ped))) < SQR(0.2f)) { // rouz edit (Claude)
					foundPed = pd->m_nearPeds[i];
					break;
				}
			}
			if(foundPed && (!Ped_IsPlayer((CEntity*)foundPed) || pd->m_nPedType == PEDTYPE_COP || pd->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT || pd->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS))
				if (animTime > 0.4f && Ped_IsPedInControl((CEntity*)foundPed))
					Ped_SetFall((CPed*)foundPed, 1000, ANIM_STD_HIGHIMPACT_FRONT, 1);
		}
	}
}

CVector
Ped_GetPositionToOpenCarDoorV(CVehicle *veh, uint32 component)
{
	CVector doorPos;
	CVector vehDoorOffset;
	VehicleModelInfoC * vehModel = VehModelInfo(veh);

	if ((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE)) {
		CBike* bike = (CBike*)veh;

		if (component == CAR_WINDSCREEN) {
			doorPos = (((VehicleModelInfoC*)(vehModel))->m_vehicleType == VEHICLE_TYPE_BOAT ? ((VehicleModelInfoC*)(vehModel))->m_positions[BOAT_POS_FRONTSEAT] : ((VehicleModelInfoC*)(vehModel))->m_positions[CAR_POS_FRONTSEAT]);
			return MMulV(MAT(bike), VAdd(doorPos, V3(-vecPedBikeKickAnimOffset.x, vecPedBikeKickAnimOffset.y, -vecPedBikeKickAnimOffset.z))); // rouz edit (Claude)
		} else {
			switch (BIKE(bike)->m_bikeAnimType) {
			case ASSOCGRP_BIKE_VESPA:
				vehDoorOffset = vecPedVespaBikeJumpRhsAnimOffset;
				break;
			case ASSOCGRP_BIKE_HARLEY:
				vehDoorOffset = vecPedHarleyBikeJumpRhsAnimOffset;
				break;
			case ASSOCGRP_BIKE_DIRT:
				vehDoorOffset = vecPedDirtBikeJumpRhsAnimOffset;
				break;
			default:
				vehDoorOffset = vecPedStdBikeJumpRhsAnimOffset;
				break;
			}
		}

		doorPos = (((VehicleModelInfoC*)(vehModel))->m_vehicleType == VEHICLE_TYPE_BOAT ? ((VehicleModelInfoC*)(vehModel))->m_positions[BOAT_POS_FRONTSEAT] : ((VehicleModelInfoC*)(vehModel))->m_positions[CAR_POS_FRONTSEAT]);
		if (component == CAR_DOOR_LR || component == CAR_DOOR_RR) {
			doorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
		}

		if (component == CAR_DOOR_LR || component == CAR_DOOR_LF) {
			vehDoorOffset.x *= -1.f;
		}

		CVector correctedPos;
		Bike_GetCorrectedWorldDoorPositionOf((CVehicle*)bike, &correctedPos, vehDoorOffset, doorPos);
		return correctedPos;
	} else {
		// The door position in the local space of the vehicle is worked out by the C implementation
		CVector frontSeat = (((VehicleModelInfoC*)(vehModel))->m_vehicleType == VEHICLE_TYPE_BOAT ? ((VehicleModelInfoC*)(vehModel))->m_positions[BOAT_POS_FRONTSEAT] : ((VehicleModelInfoC*)(vehModel))->m_positions[CAR_POS_FRONTSEAT]);
		CVector backSeat = vehModel->m_positions[CAR_POS_BACKSEAT];
		VectorMath3 local = PedLogic_CarDoorLocalPosition(component, VEH(veh)->bIsVan, VEH(veh)->bLowVehicle, VEH(veh)->pHandling->fSeatOffsetDistance, 1.0f,
			*(VectorMath3*)&frontSeat, *(VectorMath3*)&backSeat, *(VectorMath3*)&vecPedVanRearDoorAnimOffset,
			*(VectorMath3*)&vecPedCarDoorLoAnimOffset, *(VectorMath3*)&vecPedCarDoorAnimOffset);
		CVector diffVec = V3(local.x, local.y, local.z);
		return VAdd(MMul3x3(MAT(veh), diffVec), POS(veh)); // rouz edit (Claude)

		//unused
		//doorPos = Multiply3x3(veh->GetMatrix(), doorPos) + veh->GetMatrix();
	}
}

void
Ped_GetNearestDoor(CPed *ped, CVehicle *veh, CVector *posToOpen)
{
	CPedData *pd = PED(ped);
	CVector *enterOffset = nil;
	if ((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE)) {
		if (pd->m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER) {

			// If bike didn't fall to ground
			if (General_AbsBelow(RIGHT(veh).z, 0.1f)) {
				float angleDiff = VHeading(VSub(POS(ped), POS(veh))) - VHeading(FWD(veh)); // rouz edit (Claude)

				// Delegate the check that the ped is in front of the bike to the C implementation
				if (PedLogic_IsInFrontOfBike(angleDiff)
					&& (Ped_IsPlayer((CEntity*)ped) && PLAYER(((CPlayerPed*)ped))->m_fMoveSpeed > 1.5f && !pd->m_vehDoor ||
						!Ped_IsPlayer((CEntity*)ped) && pd->m_nPedType != PEDTYPE_COP && pd->m_nMoveState == PEDMOVE_RUN
						&& pd->m_pedStats->m_temper > 65
						&& !pd->m_vehDoor || pd->m_vehDoor == CAR_WINDSCREEN)) {
					pd->m_vehDoor = CAR_WINDSCREEN;
					(*posToOpen) = Ped_GetPositionToOpenCarDoorV(veh, CAR_WINDSCREEN);
					return;
				}
			}
		}
	} else if (pd->m_vehDoor == CAR_DOOR_LF && VEH(veh)->pDriver && !VEH(veh)->bLowVehicle && !VEH(veh)->bIsBus) {
		enterOffset = &vecPedQuickDraggedOutCarAnimOffset;
	}

	CVector lfPos = Ped_GetPositionToOpenCarDoorV(veh, CAR_DOOR_LF);
	CVector rfPos = Ped_GetPositionToOpenCarDoorV(veh, CAR_DOOR_RF);

	// Left front door is closer
	if (VMagSqr2D(VSub(lfPos, POS(ped))) < VMagSqr2D(VSub(rfPos, POS(ped)))) { // rouz edit (Claude)

		if (Vehicle_IsRoomForPedToLeaveCar(veh, CAR_DOOR_LF, enterOffset)) {
			pd->m_vehDoor = CAR_DOOR_LF;
			(*posToOpen) = lfPos;
		} else if (Vehicle_IsRoomForPedToLeaveCar(veh, CAR_DOOR_RF, enterOffset)) {
			pd->m_vehDoor = CAR_DOOR_RF;
			(*posToOpen) = rfPos;
		}
	} else {

		if (Vehicle_IsRoomForPedToLeaveCar(veh, CAR_DOOR_RF, enterOffset)) {

			CPed *rfPassenger = VEH(veh)->pPassengers[0];
			if (rfPassenger && !(VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE)
					&& (PED(rfPassenger)->m_leader == ped || PED(rfPassenger)->bDontDragMeOutCar ||
						VEH(veh)->VehicleCreatedBy == MISSION_VEHICLE && pd->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER)
					&& Vehicle_IsRoomForPedToLeaveCar(veh, CAR_DOOR_LF, enterOffset)
				|| (VEH(veh)->m_nGettingInFlags & CAR_DOOR_FLAG_RF) && Vehicle_IsRoomForPedToLeaveCar(veh, CAR_DOOR_LF, enterOffset)) {

				pd->m_vehDoor = CAR_DOOR_LF;
				(*posToOpen) = lfPos;
			} else {
				pd->m_vehDoor = CAR_DOOR_RF;
				(*posToOpen) = rfPos;
			}
		} else if (Vehicle_IsRoomForPedToLeaveCar(veh, CAR_DOOR_LF, enterOffset)) {
			pd->m_vehDoor = CAR_DOOR_LF;
			(*posToOpen) = lfPos;
		}
	}
}

bool
Ped_GetNearestPassengerDoor(CPed *ped, CVehicle *veh, CVector *posToOpen)
{
	CPedData *pd = PED(ped);
	CVector rfPos, lrPos, rrPos;
	bool canEnter = false;

	VehicleModelInfoC *vehModel = (VehicleModelInfoC *)((CBaseModelInfoData*)ModelRegistry_Get(ENT(veh)->m_modelIndex)); // rouz edit (ChatGPT)

	switch (ENT(veh)->m_modelIndex) {
		case MI_BUS:
			pd->m_vehDoor = CAR_DOOR_RF;
			(*posToOpen) = Ped_GetPositionToOpenCarDoorV(veh, CAR_DOOR_RF);
			return true;
		case MI_RHINO:
		default:
			break;
	}

	CVector2D rfPosDist = V2(999.0f, 999.0f);
	CVector2D lrPosDist = V2(999.0f, 999.0f);
	CVector2D rrPosDist = V2(999.0f, 999.0f);

	if ((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE)) {
		if (!VEH(veh)->pPassengers[0]
			&& !(VEH(veh)->m_nGettingInFlags & CAR_DOOR_FLAG_LR)
			&& Vehicle_IsRoomForPedToLeaveCar(veh, CAR_DOOR_LR, nil)) {
			lrPos = Ped_GetPositionToOpenCarDoorV(veh, CAR_DOOR_LR);
			canEnter = true;
			lrPosDist = V2Of(VSub(lrPos, POS(ped))); // rouz edit (Claude)
		}
		if (!VEH(veh)->pPassengers[0]
			&& !(VEH(veh)->m_nGettingInFlags & CAR_DOOR_FLAG_RR)
			&& Vehicle_IsRoomForPedToLeaveCar(veh, CAR_DOOR_RR, nil)) {
			rrPos = Ped_GetPositionToOpenCarDoorV(veh, CAR_DOOR_RR);
			canEnter = true;
			rrPosDist = V2Of(VSub(rrPos, POS(ped))); // rouz edit (Claude)
		}
	} else if (!VEH(veh)->pPassengers[0]
		&& !(VEH(veh)->m_nGettingInFlags & CAR_DOOR_FLAG_RF)
		&& Vehicle_IsRoomForPedToLeaveCar(veh, CAR_DOOR_RF, nil)) {

		rfPos = Ped_GetPositionToOpenCarDoorV(veh, CAR_DOOR_RF);
		canEnter = true;
		rfPosDist = V2Of(VSub(rfPos, POS(ped))); // rouz edit (Claude)
	}

	if (vehModel->m_numDoors == 4) {
		if (!VEH(veh)->pPassengers[1]
			&& !(VEH(veh)->m_nGettingInFlags & CAR_DOOR_FLAG_LR)
			&& Vehicle_IsRoomForPedToLeaveCar(veh, CAR_DOOR_LR, nil)) {
			lrPos = Ped_GetPositionToOpenCarDoorV(veh, CAR_DOOR_LR);
			canEnter = true;
			lrPosDist = V2Of(VSub(lrPos, POS(ped))); // rouz edit (Claude)
		}
		if (!VEH(veh)->pPassengers[2]
			&& !(VEH(veh)->m_nGettingInFlags & CAR_DOOR_FLAG_RR)
			&& Vehicle_IsRoomForPedToLeaveCar(veh, CAR_DOOR_RR, nil)) {
			rrPos = Ped_GetPositionToOpenCarDoorV(veh, CAR_DOOR_RR);
			canEnter = true;
			rrPosDist = V2Of(VSub(rrPos, POS(ped))); // rouz edit (Claude)
		}

		// When the door we should enter is blocked by some object.
		if (!canEnter)
			Vehicle_ShufflePassengersToMakeSpace(veh);
	}

	// Delegate the choice of the nearest door to the C implementation
	switch (PedLogic_NearestDoor(rfPosDist.x, rfPosDist.y, lrPosDist.x, lrPosDist.y, rrPosDist.x, rrPosDist.y)) {
	case 1:
		pd->m_vehDoor = CAR_DOOR_LR;
		(*posToOpen) = lrPos;
		break;
	case 2:
		pd->m_vehDoor = CAR_DOOR_RR;
		(*posToOpen) = rrPos;
		break;
	default:
		pd->m_vehDoor = CAR_DOOR_RF;
		(*posToOpen) = rfPos;
		break;
	}
	return canEnter;
}

void
Ped_GoToNearestDoor(CPed *ped, CVehicle *veh)
{
	CVector posToOpen;
	Ped_GetNearestDoor(ped, veh, &posToOpen);
	Ped_SetSeekPos(ped, &posToOpen, 0.5f);
	Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);
}

// Unused
void
Ped_PedSetGetInCarPositionCB(CAnimBlendAssociation *assoc, void *arg)
{
	CPed* pPed = (CPed*)arg;
	CMatrix mat = MatCopy(&(*MAT(pPed)));
	CVehicle* pVehicle = PED(pPed)->m_pMyVehicle;
	CVector offset = (VEH(pVehicle)->bIsVan && (PED(pPed)->m_vehDoor == CAR_DOOR_RR || PED(pPed)->m_vehDoor == CAR_DOOR_LR)) ? vecPedVanRearDoorAnimOffset : vecPedCarDoorAnimOffset;
	CVector position = VAdd(MMul3x3(&mat, offset), POS(pPed)); // rouz edit (Claude)
	PedPlacement_CFindZ(position.x, position.y, &position.z); // rouz edit (ChatGPT)
	(PVEC(PHYS(pPed)->m_vecMoveSpeed) = V3(0.0f, 0.0f, 0.0f));
	(POS(pPed) = position);
}

void
Ped_SetAnimOffsetForEnterOrExitVehicle(void)
{
	// FIX_BUGS: If there were no translations on enter anims, there were overflows all over this function.

	// Use the complete C animation manager at the original call boundary
	int vanBlock = AnimManager_GetAnimationBlockIndex("van");
	// Use the complete C animation manager at the original call boundary
	int bikesBlock = AnimManager_GetAnimationBlockIndex("bikes");
	// Use the complete C animation manager at the original call boundary
	int bikevBlock = AnimManager_GetAnimationBlockIndex("bikev");
	// Use the complete C animation manager at the original call boundary
	int bikehBlock = AnimManager_GetAnimationBlockIndex("bikeh");
	// Use the complete C animation manager at the original call boundary
	int bikedBlock = AnimManager_GetAnimationBlockIndex("biked");
	Streaming_RequestAnim(vanBlock, STREAMFLAGS_DEPENDENCY); // rouz edit (ChatGPT)
	Streaming_RequestAnim(bikesBlock, STREAMFLAGS_DEPENDENCY); // rouz edit (ChatGPT)
	Streaming_RequestAnim(bikevBlock, STREAMFLAGS_DEPENDENCY); // rouz edit (ChatGPT)
	Streaming_RequestAnim(bikehBlock, STREAMFLAGS_DEPENDENCY); // rouz edit (ChatGPT)
	Streaming_RequestAnim(bikedBlock, STREAMFLAGS_DEPENDENCY); // rouz edit (ChatGPT)
	Streaming_LoadAllRequestedModels(false);
	// Use the complete C animation manager at the original call boundary
	AnimManager_AddAnimBlockRef(vanBlock);
	// Use the complete C animation manager at the original call boundary
	AnimManager_AddAnimBlockRef(bikesBlock);
	// Use the complete C animation manager at the original call boundary
	AnimManager_AddAnimBlockRef(bikevBlock);
	// Use the complete C animation manager at the original call boundary
	AnimManager_AddAnimBlockRef(bikehBlock);
	// Use the complete C animation manager at the original call boundary
	AnimManager_AddAnimBlockRef(bikedBlock);

	// Delegate to the C implementation
	{
		VectorMath3 offset;
		if (PedAnim_LoadOffset(ASSOCGRP_STD, ANIM_STD_JACKEDCAR_LHS, &offset))
			vecPedDraggedOutCarAnimOffset = V3(offset.x, offset.y, offset.z);
	}

	// Delegate to the C implementation
	{
		VectorMath3 offset;
		if (PedAnim_LoadOffset(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS, &offset))
			vecPedCarDoorAnimOffset = V3(offset.x, offset.y, offset.z);
	}

	// Delegate to the C implementation
	{
		VectorMath3 offset;
		if (PedAnim_LoadOffset(ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_LHS, &offset))
			vecPedCarDoorLoAnimOffset = V3(offset.x, offset.y, offset.z);
	}

	// Delegate to the C implementation
	{
		VectorMath3 offset;
		if (PedAnim_LoadOffset(ASSOCGRP_STD, ANIM_STD_QUICKJACKED, &offset))
			vecPedQuickDraggedOutCarAnimOffset = V3(offset.x, offset.y, offset.z);
	}

	// Delegate to the C implementation
	{
		VectorMath3 offset;
		if (PedAnim_LoadOffset(ASSOCGRP_VAN, ANIM_STD_VAN_GET_IN_REAR_LHS, &offset))
			vecPedVanRearDoorAnimOffset = V3(offset.x, offset.y, offset.z);
	}

	// Delegate to the C implementation
	{
		VectorMath3 offset;
		if (PedAnim_LoadOffset(ASSOCGRP_STD, ANIM_STD_TRAIN_GETOUT, &offset))
			vecPedTrainDoorAnimOffset = V3(offset.x, offset.y, offset.z);
	}

	// Delegate to the C implementation
	{
		VectorMath3 offset;
		if (PedAnim_LoadOffset(ASSOCGRP_BIKE_STANDARD, ANIM_BIKE_JUMPON_LHS, &offset))
			vecPedStdBikeJumpRhsAnimOffset = V3(offset.x, offset.y, offset.z);
	}

	// Delegate to the C implementation
	{
		VectorMath3 offset;
		if (PedAnim_LoadOffset(ASSOCGRP_BIKE_VESPA, ANIM_BIKE_JUMPON_LHS, &offset))
			vecPedVespaBikeJumpRhsAnimOffset = V3(offset.x, offset.y, offset.z);
	}

	// Delegate to the C implementation
	{
		VectorMath3 offset;
		if (PedAnim_LoadOffset(ASSOCGRP_BIKE_HARLEY, ANIM_BIKE_JUMPON_LHS, &offset))
			vecPedHarleyBikeJumpRhsAnimOffset = V3(offset.x, offset.y, offset.z);
	}

	// Delegate to the C implementation
	{
		VectorMath3 offset;
		if (PedAnim_LoadOffset(ASSOCGRP_BIKE_DIRT, ANIM_BIKE_JUMPON_LHS, &offset))
			vecPedDirtBikeJumpRhsAnimOffset = V3(offset.x, offset.y, offset.z);
	}

	// Delegate to the C implementation
	{
		VectorMath3 offset;
		if (PedAnim_LoadOffset(ASSOCGRP_BIKE_HARLEY, ANIM_BIKE_KICK, &offset))
			vecPedBikeKickAnimOffset = V3(offset.x, offset.y, offset.z);
	}

	// Use the complete C animation manager at the original call boundary
	AnimManager_RemoveAnimBlockRef(vanBlock);
	// Use the complete C animation manager at the original call boundary
	AnimManager_RemoveAnimBlockRef(bikesBlock);
	// Use the complete C animation manager at the original call boundary
	AnimManager_RemoveAnimBlockRef(bikevBlock);
	// Use the complete C animation manager at the original call boundary
	AnimManager_RemoveAnimBlockRef(bikehBlock);
	// Use the complete C animation manager at the original call boundary
	AnimManager_RemoveAnimBlockRef(bikedBlock);
}

void
Ped_PedSetQuickDraggedOutCarPositionCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;

	CVehicle *veh = PED(ped)->m_pMyVehicle;

	CVector finalPos;
	CVector draggedOutOffset;

	CMatrix pedMat = MatCopy(&(*MAT(ped)));
	ENT(ped)->bUsesCollision = true;
	Ped_RestartNonPartialAnims(ped);
	draggedOutOffset = vecPedQuickDraggedOutCarAnimOffset;
	if (PED(ped)->m_vehDoor == CAR_DOOR_RF || PED(ped)->m_vehDoor == CAR_DOOR_RR)
		draggedOutOffset.x = -draggedOutOffset.x;

	finalPos = VAdd(MMul3x3(&pedMat, draggedOutOffset), POS(ped)); // rouz edit (Claude)
	PedPlacement_CFindZ(finalPos.x, finalPos.y, &finalPos.z); // rouz edit (ChatGPT)
	PVEC(PHYS(ped)->m_vecMoveSpeed) = V3(0.0f, 0.0f, 0.0f);
	(POS(ped) = finalPos);

	if (veh) {
		PED(ped)->m_fRotationDest = VHeading(FWD(veh)) - HALFPI;
		PED(ped)->m_fRotationCur = PED(ped)->m_fRotationDest;
		Ped_CalculateNewOrientation(ped);

		if (!Vehicle_IsRoomForPedToLeaveCar(veh, PED(ped)->m_vehDoor, &vecPedQuickDraggedOutCarAnimOffset))
			Ped_PositionPedOutOfCollision(ped);
	}

	if (!Ped_CanSetPedState((CEntity*)ped))
		return;

	Ped_SetIdle((CEntity*)ped);
	if (veh) {
		if (PED(ped)->bFleeAfterExitingCar) {
			PED(ped)->bFleeAfterExitingCar = false;
			Ped_SetFleePosition((CEntity*)ped, (POS(veh)).x, (POS(veh)).y, 14000);

		} else if (PED(ped)->bWanderPathAfterExitingCar) {
			Ped_SetWanderPath(ped, General_GetRandomNumberInRangeFloat(0.0f, 8.0f));
			PED(ped)->bWanderPathAfterExitingCar = false;

		} else if (PED(ped)->bGonnaKillTheCarJacker) {
			PED(ped)->bGonnaKillTheCarJacker = false;
			if (PED(ped)->m_pedInObjective && General_GetRandomNumber() & 1) {
				if (PED(ped)->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT)
					Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_KILL_CHAR_ON_FOOT, PED(ped)->m_pedInObjective);

			} else {
				CPed *driver = VEH(veh)->pDriver;
				if (!driver || driver == ped || Ped_IsPlayer((CEntity*)driver) && TheScripts_IsPlayerOnAMission()) {
					Ped_SetFleePosition((CEntity*)ped, (POS(veh)).x, (POS(veh)).y, 14000);
				} else {
					Ped_ClearObjective(ped);
					Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_ENTER_CAR_AS_DRIVER, veh);
				}
				PED(ped)->bUsePedNodeSeek = true;
				PED(ped)->m_pNextPathNode = nil;
				Ped_Say((CEntity*)ped, SOUND_PED_FLEE_RUN);
			}
		} else if (PED(ped)->m_pedStats->m_temper > PED(ped)->m_pedStats->m_fear
			&& PED(ped)->CharCreatedBy != MISSION_CHAR && VEH(veh)->VehicleCreatedBy != MISSION_VEHICLE
			&& VEH(veh)->pDriver && Ped_IsPlayer((CEntity*)VEH(veh)->pDriver)
			&& !TheScripts_IsPlayerOnAMission()) {
			Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_ENTER_CAR_AS_DRIVER, veh);

		} else if (PED(ped)->m_pedStats->m_temper > PED(ped)->m_pedStats->m_fear
			&& PED(ped)->CharCreatedBy != MISSION_CHAR && VEH(veh)->VehicleCreatedBy != MISSION_VEHICLE
			&& !VEH(veh)->pDriver && PED(FindPlayerPed())->m_carInObjective == veh
			&& !TheScripts_IsPlayerOnAMission()) {
			Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_ENTER_CAR_AS_DRIVER, veh);

		} else {
			FindPathAndFleePos(ped, V2Of(POS(veh)), 10000, false);
			if (General_GetRandomNumber() & 1 || PED(ped)->m_pedStats->m_fear > 70) {
				Ped_SetMoveState((CEntity*)ped, PEDMOVE_SPRINT);
				Ped_Say((CEntity*)ped, SOUND_PED_FLEE_SPRINT);
			} else {
				Ped_Say((CEntity*)ped, SOUND_PED_FLEE_RUN);
			}
		}
	}
	if (PED(ped)->m_nLastPedState == PED_IDLE)
		PED(ped)->m_nLastPedState = PED_WANDER_PATH;
}

void
Ped_PedSetDraggedOutCarPositionCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;

	ENT(ped)->bUsesCollision = true;
	Ped_RestartNonPartialAnims(ped);

	CMatrix pedMat = MatCopy(&(*MAT(ped)));
	CVector draggedOutOffset;
	if (PED(ped)->m_pMyVehicle && (VEH(PED(ped)->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BIKE)) {
		AssocGroupId animGroup = BIKE(((CBike*)PED(ped)->m_pMyVehicle))->m_bikeAnimType;
		switch (animGroup) {
			case ASSOCGRP_BIKE_VESPA:
				draggedOutOffset = vecPedVespaBikeJumpRhsAnimOffset;
				break;
			case ASSOCGRP_BIKE_HARLEY:
				draggedOutOffset = vecPedHarleyBikeJumpRhsAnimOffset;
				break;
			case ASSOCGRP_BIKE_DIRT:
				draggedOutOffset = vecPedDirtBikeJumpRhsAnimOffset;
				break;
			default:
				draggedOutOffset = vecPedStdBikeJumpRhsAnimOffset;
				break;
		}
	} else {
		draggedOutOffset = V3(vecPedDraggedOutCarAnimOffset.x, vecPedDraggedOutCarAnimOffset.y, 0.0f);
	}
	if (PED(ped)->m_vehDoor == CAR_DOOR_RF || PED(ped)->m_vehDoor == CAR_DOOR_RR)
		draggedOutOffset.x = -draggedOutOffset.x;

	CVector posAfterBeingDragged = MMul3x3(&pedMat, draggedOutOffset);
	posAfterBeingDragged = VAdd(posAfterBeingDragged, POS(ped)); // rouz edit (Claude)
	PedPlacement_CFindZ(posAfterBeingDragged.x, posAfterBeingDragged.y, &posAfterBeingDragged.z); // rouz edit (ChatGPT)
	PVEC(PHYS(ped)->m_vecMoveSpeed) = V3(0.0f, 0.0f, 0.0f);
	(POS(ped) = posAfterBeingDragged);

	if (PED(ped)->m_pMyVehicle && !(VEH(PED(ped)->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BIKE) && !Vehicle_IsRoomForPedToLeaveCar(PED(ped)->m_pMyVehicle, PED(ped)->m_vehDoor, &draggedOutOffset)) {
		Ped_PositionPedOutOfCollision(ped);
	}

	if (!Ped_CanSetPedState((CEntity*)ped))
		return;
	
	if (!PED(ped)->m_pMyVehicle) {
		Ped_SetIdle((CEntity*)ped);
		Ped_SetGetUp(ped);
		return;
	}

	CPed *driver = VEH(PED(ped)->m_pMyVehicle)->pDriver;

	if (Ped_IsPlayer((CEntity*)ped)) {
		Ped_SetIdle((CEntity*)ped);

	} else if (PED(ped)->bFleeAfterExitingCar) {
		PED(ped)->bFleeAfterExitingCar = false;
		Ped_SetFleePosition((CEntity*)ped, (POS(PED(ped)->m_pMyVehicle)).x, (POS(PED(ped)->m_pMyVehicle)).y, 4000);

	} else if (PED(ped)->bWanderPathAfterExitingCar) {
		Ped_SetWanderPath(ped, General_GetRandomNumberInRangeFloat(0.0f, 8.0f));
		PED(ped)->bWanderPathAfterExitingCar = false;

	} else if (PED(ped)->bGonnaKillTheCarJacker) {
		// Kill objective is already set at this point.

		PED(ped)->bGonnaKillTheCarJacker = false;
		if (!PED(ped)->m_pedInObjective || !(General_GetRandomNumber() & 1)) {
			if (!driver || driver == ped || Ped_IsPlayer((CEntity*)driver) && TheScripts_IsPlayerOnAMission()) {
				Ped_SetPedState((CEntity*)ped, PED_NONE);
				PED(ped)->m_nLastPedState = PED_NONE;
				Ped_SetFleePosition((CEntity*)ped, (POS(PED(ped)->m_pMyVehicle)).x, (POS(PED(ped)->m_pMyVehicle)).y, 4000);
			} else {
				Ped_ClearObjective(ped);
				Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_ENTER_CAR_AS_DRIVER, PED(ped)->m_pMyVehicle);
			}
		}

	} else if (PED(ped)->m_pedStats->m_temper > PED(ped)->m_pedStats->m_fear && PED(ped)->CharCreatedBy != MISSION_CHAR
		&& VEH(PED(ped)->m_pMyVehicle)->VehicleCreatedBy != MISSION_VEHICLE && driver
		&& Ped_IsPlayer((CEntity*)driver) && !TheScripts_IsPlayerOnAMission()) {
		Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_ENTER_CAR_AS_DRIVER, PED(ped)->m_pMyVehicle);

	} else if (PED(ped)->m_pedStats->m_temper > PED(ped)->m_pedStats->m_fear && PED(ped)->CharCreatedBy != MISSION_CHAR
		&& VEH(PED(ped)->m_pMyVehicle)->VehicleCreatedBy != MISSION_VEHICLE && !driver
		&& PED(FindPlayerPed())->m_carInObjective == PED(ped)->m_pMyVehicle && !TheScripts_IsPlayerOnAMission())
		Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_ENTER_CAR_AS_DRIVER, PED(ped)->m_pMyVehicle);
	else {
		Ped_SetPedState((CEntity*)ped, PED_NONE);
		PED(ped)->m_nLastPedState = PED_NONE;
		FindPathAndFleePos(ped, V2Of(POS(PED(ped)->m_pMyVehicle)), 10000, false);
	}
	Ped_SetGetUp(ped);
}

uint8
Ped_GetNearestTrainDoor(CPed *ped, CVehicle *train, CVector *doorPos)
{
	Ped_GetNearestTrainPedPosition(ped, train, doorPos);
/*
	// Not used.
	CVehicleModelInfo* trainModel = (CVehicleModelInfo*)((CBaseModelInfo*)ModelRegistry_Get(train->m_modelIndex)); // rouz edit (ChatGPT)
	CMatrix trainMat = CMatrix(train->GetMatrix());

	doorPos = trainModel->m_positions[m_vehDoor];
	doorPos.x -= 1.5f;
	doorPos = Multiply3x3(trainMat, doorPos);
	doorPos += train->GetPosition();
*/
	return 1;
}

uint8
Ped_GetNearestTrainPedPosition(CPed *ped, CVehicle *train, CVector *enterPos)
{
	CPedData *pd = PED(ped);
	CVector enterStepOffset;
	VehicleModelInfoC *trainModel = (VehicleModelInfoC *)((CBaseModelInfoData*)ModelRegistry_Get(ENT(train)->m_modelIndex)); // rouz edit (ChatGPT)
	CMatrix trainMat = MatCopy(MAT(train));
	CVector leftEntryPos, rightEntryPos, midEntryPos;
	float distLeftEntry, distRightEntry, distMidEntry;

	// enterStepOffset = vecPedCarDoorAnimOffset;
	enterStepOffset = V3(1.5f, 0.0f, 0.0f);

	if (VEH(train)->pPassengers[TRAIN_POS_LEFT_ENTRY]) {
		distLeftEntry = 999.0f;
	} else {
		leftEntryPos = VSub(trainModel->m_positions[TRAIN_POS_LEFT_ENTRY], enterStepOffset);
		leftEntryPos = MMul3x3(&trainMat, leftEntryPos);
		leftEntryPos = VAdd(leftEntryPos, POS(train)); // rouz edit (Claude)
		distLeftEntry = VMag(VSub(leftEntryPos, POS(ped))); // rouz edit (Claude)
	}

	if (VEH(train)->pPassengers[TRAIN_POS_MID_ENTRY]) {
		distMidEntry = 999.0f;
	} else {
		midEntryPos = VSub(trainModel->m_positions[TRAIN_POS_MID_ENTRY], enterStepOffset);
		midEntryPos = MMul3x3(&trainMat, midEntryPos);
		midEntryPos = VAdd(midEntryPos, POS(train)); // rouz edit (Claude)
		distMidEntry = VMag(VSub(midEntryPos, POS(ped))); // rouz edit (Claude)
	}

	if (VEH(train)->pPassengers[TRAIN_POS_RIGHT_ENTRY]) {
		distRightEntry = 999.0f;
	} else {
		rightEntryPos = VSub(trainModel->m_positions[TRAIN_POS_RIGHT_ENTRY], enterStepOffset);
		rightEntryPos = MMul3x3(&trainMat, rightEntryPos);
		rightEntryPos = VAdd(rightEntryPos, POS(train)); // rouz edit (Claude)
		distRightEntry = VMag(VSub(rightEntryPos, POS(ped))); // rouz edit (Claude)
	}

	if (distMidEntry < distLeftEntry) {
		if (distMidEntry < distRightEntry) {
			(*enterPos) = midEntryPos;
			pd->m_vehDoor = TRAIN_POS_MID_ENTRY;
		} else {
			(*enterPos) = rightEntryPos;
			pd->m_vehDoor = TRAIN_POS_RIGHT_ENTRY;
		}
	} else if (distRightEntry < distLeftEntry) {
		(*enterPos) = rightEntryPos;
		pd->m_vehDoor = TRAIN_POS_RIGHT_ENTRY;
	} else {
		(*enterPos) = leftEntryPos;
		pd->m_vehDoor = TRAIN_POS_LEFT_ENTRY;
	}

	return 1;
}

void
Ped_PedSetInTrainCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;
	CTrain *veh = (CTrain*)PED(ped)->m_pMyVehicle;

	if (!veh)
		return;

	PED(ped)->bInVehicle = true;
	Ped_SetPedState((CEntity*)ped, PED_DRIVING);
	Ped_RestorePreviousObjective(ped);
	Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
	Train_AddPassenger((CVehicle*)veh, ped); // rouz edit (Claude)
}

#ifdef GTA_TRAIN
void
Ped_SetEnterTrain(CPed *ped, CVehicle *train, uint32 unused)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (pd->m_nPedState == PED_ENTER_TRAIN || !TrainDoor_IsFullyOpen(&((CTrain*)train)->Doors[0]))
		return;

	/*
	// Not used
	CVector enterPos;
	GetNearestTrainPedPosition(train, enterPos);
	*/
	pd->m_fRotationCur = VHeading(FWD(train)) - HALFPI;
	pd->m_pMyVehicle = train;
	References_RegisterReference((CEntity*)pd->m_pMyVehicle, ((CEntity **) &pd->m_pMyVehicle));

	Ped_SetPedState((CEntity*)ped, PED_ENTER_TRAIN);
	// Use the complete C animation manager at the original call boundary
	pd->m_pVehicleAnim = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_TRAIN_GETIN, 4.0f);
	// Use the complete C association at the original native operation boundary
	AnimAssociation_SetFinishCallback(pd->m_pVehicleAnim, Ped_PedSetInTrainCB, ped);
	ed->bUsesCollision = false;
	Ped_LineUpPedWithTrain(ped);
	if (Ped_IsPlayer((CEntity*)ped)) {
		if (PLAYER(((CPlayerPed*)ped))->m_bAdrenalineActive)
			PlayerPed_ClearAdrenalineImpl((CPed*)((CPlayerPed*)ped));
	}
}

void
Ped_EnterTrain(CPed *ped)
{
	Ped_LineUpPedWithTrain(ped);
}

void
Ped_SetPedPositionInTrain(CPed *ped)
{
	Ped_LineUpPedWithTrain(ped);
}

void
Ped_LineUpPedWithTrain(CPed *ped)
{
	CPhysicalData *ph = PHYS(ped);
	CPedData *pd = PED(ped);
	CVector lineUpPos;
	VehicleModelInfoC *trainModel = (VehicleModelInfoC *)((CBaseModelInfoData*)ModelRegistry_Get(ENT(pd->m_pMyVehicle)->m_modelIndex)); // rouz edit (ChatGPT)
	CVector enterOffset = V3(1.5f, 0.0f, -0.2f);

	PVEC(ph->m_vecMoveSpeed) = V3(0.0f, 0.0f, 0.0f);
	pd->m_fRotationCur = VHeading(FWD(pd->m_pMyVehicle)) - HALFPI;
	pd->m_fRotationDest = pd->m_fRotationCur;

	if (!pd->bInVehicle) {
		Ped_GetNearestTrainDoor(ped, pd->m_pMyVehicle, &lineUpPos);
		lineUpPos.z += 0.2f;
	} else {
		if (VEH(pd->m_pMyVehicle)->pPassengers[TRAIN_POS_LEFT_ENTRY] == ped) {

			lineUpPos = trainModel->m_positions[TRAIN_POS_LEFT_ENTRY] - enterOffset;

		} else if (VEH(pd->m_pMyVehicle)->pPassengers[TRAIN_POS_MID_ENTRY] == ped) {

			lineUpPos = trainModel->m_positions[TRAIN_POS_MID_ENTRY] - enterOffset;

		} else if (VEH(pd->m_pMyVehicle)->pPassengers[TRAIN_POS_RIGHT_ENTRY] == ped) {

			lineUpPos = trainModel->m_positions[TRAIN_POS_RIGHT_ENTRY] - enterOffset;
		}
		lineUpPos = MMul3x3(MAT(pd->m_pMyVehicle), lineUpPos);
		lineUpPos += POS(pd->m_pMyVehicle);
	}

	if (pd->m_pVehicleAnim) {
		// Use the complete C association at the original native operation boundary
		float percentageLeft = AnimAssociation_GetTimeLeft(pd->m_pVehicleAnim) / pd->m_pVehicleAnim->hierarchy->totalLength;
		lineUpPos += (POS(ped) - lineUpPos) * percentageLeft;
	}

	(POS(ped) = lineUpPos);
	Placeable_SetHeading(Entity_GetPlaceable((CEntity*)ped), pd->m_fRotationCur);
}

void
Ped_SetExitTrain(CPed *ped, CVehicle *train)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (pd->m_nPedState == PED_EXIT_TRAIN || ENT(train)->m_status != STATUS_TRAIN_NOT_MOVING || !TrainDoor_IsFullyOpen(&((CTrain*)train)->Doors[0]))
		return;

	/*
	// Not used
	CVector exitPos;
	GetNearestTrainPedPosition(train, exitPos);
	*/
	Ped_SetPedState((CEntity*)ped, PED_EXIT_TRAIN);
	// Use the complete C animation manager at the original call boundary
	pd->m_pVehicleAnim = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_TRAIN_GETOUT, 4.0f);
	// Use the complete C association at the original native operation boundary
	AnimAssociation_SetFinishCallback(pd->m_pVehicleAnim, Ped_PedSetOutTrainCB, ped);
	ed->bUsesCollision = false;
	Ped_LineUpPedWithTrain(ped);
}

void
Ped_ExitTrain(CPed *ped)
{
	Ped_LineUpPedWithTrain(ped);
}

void
Ped_PedSetOutTrainCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;

	CVehicle *veh = PED(ped)->m_pMyVehicle;

	if (PED(ped)->m_pVehicleAnim)
		PED(ped)->m_pVehicleAnim->blendDelta = -1000.0f;

	ENT(ped)->bUsesCollision = true;
	PED(ped)->m_pVehicleAnim = nil;
	PED(ped)->bInVehicle = false;
	Ped_SetPedState((CEntity*)ped, PED_IDLE);
	Ped_RestorePreviousObjective(ped);
	Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);

	CMatrix pedMat = MatCopy(&(*MAT(ped)));
	PED(ped)->m_fRotationCur = HALFPI + VHeading(FWD(veh));
	PED(ped)->m_fRotationDest = PED(ped)->m_fRotationCur;
	CVector posAfterExit = MMul3x3(&pedMat, vecPedTrainDoorAnimOffset);
	posAfterExit += POS(ped);
	PedPlacement_CFindZ(posAfterExit.x, posAfterExit.y, &posAfterExit.z); // rouz edit (ChatGPT)
	PVEC(PHYS(ped)->m_vecMoveSpeed) = V3(0.0f, 0.0f, 0.0f);
	(POS(ped) = posAfterExit);
	Placeable_SetHeading(Entity_GetPlaceable((CEntity*)ped), PED(ped)->m_fRotationCur);
	Vehicle_RemovePassenger(veh, ped);
}
#endif

void
Ped_RegisterThreatWithGangPeds(CPed *ped, CEntity *attacker)
{
	CPedData *pd = PED(ped);
	CPed *attackerPed = nil;
	// Delegate the conditions for ignoring the threat to the C implementation
	if (PedLogic_ThreatIgnored(pd->CharCreatedBy == MISSION_CHAR && pd->bIsPlayerFriend && (attacker == (void*)(FindPlayerPed()) || attacker == (void*)(FindPlayerVehicle())), // rouz edit (Claude)
		attacker && pd->m_leader == (void*)attacker, pd->m_nPedType == PEDTYPE_GANG7 && attacker == (void*)(FindPlayerPed()))) // rouz edit (Claude)
		return;

	if (attacker) {
		if (pd->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT && pd->m_objective != OBJECTIVE_KILL_CHAR_ANY_MEANS) {
			if ((ENT(attacker)->m_type == ENTITY_TYPE_PED)) {
				attackerPed = (CPed*)attacker;
			} else if ((ENT(attacker)->m_type == ENTITY_TYPE_VEHICLE)) {
				attackerPed = VEH(((CVehicle*)attacker))->pDriver;
				if (!attackerPed)
					return;
			} else
				return;

			if (attackerPed && (Ped_IsPlayer((CEntity*)attackerPed) || Ped_IsGangMember((CPed*)attackerPed))) {
				for (int i = 0; i < pd->m_numNearPeds; ++i) {
					CPed *nearPed = pd->m_nearPeds[i];
					if (Ped_IsPointerValid((CEntity*)nearPed)) {
						if (PED(nearPed)->CharCreatedBy == RANDOM_CHAR && nearPed != ped && PED(nearPed)->m_nPedType == pd->m_nPedType)
							PED(nearPed)->m_fearFlags |= PedType_GetFlag(PED(attackerPed)->m_nPedType);
					}
				}
			}
		}
	}

	if (attackerPed && Ped_IsPlayer((CEntity*)attackerPed) && (PED(attackerPed)->m_nPedState == PED_CARJACK || PED(attackerPed)->bInVehicle)) {
		if (!PED(attackerPed)->m_pMyVehicle || ENT(PED(attackerPed)->m_pMyVehicle)->m_modelIndex != MI_TOPFUN) {
			int16 lastVehicle;
			CEntity *vehicles[8];
			World_FindObjectsInRangeP(&POS(ped), 30.0f, true, &lastVehicle, 6, vehicles, false, true, false, false, false);

			if (lastVehicle > 8)
				lastVehicle = 8;

			for (int j = 0; j < lastVehicle; ++j) {
				CVehicle *nearVeh = (CVehicle*) vehicles[j];

				// Delegate the choice of the cars that go ram the player to the C implementation
				CPed *nearVehDriver = VEH(nearVeh)->pDriver;
				if (PedLogic_DriverRamsPlayer(VEH(nearVeh)->VehicleCreatedBy != MISSION_VEHICLE, nearVehDriver != nil, nearVehDriver != ped,
					nearVehDriver && PED(nearVehDriver)->m_nPedType == pd->m_nPedType, nearVehDriver && PED(nearVehDriver)->CharCreatedBy == RANDOM_CHAR,
					Vehicle_IsVehicleNormal((CVehicle*)nearVeh) && (VEH(nearVeh)->m_vehType == VEHICLE_TYPE_CAR))) {
					VEH(nearVeh)->AutoPilot.m_nCruiseSpeed = GAME_SPEED_TO_CARAI_SPEED * VEH(nearVeh)->pHandling->Transmission.fMaxCruiseVelocity * 0.8f;
					VEH(nearVeh)->AutoPilot.m_nCarMission = MISSION_RAMPLAYER_FARAWAY;
					(ENT(nearVeh)->m_status = STATUS_PHYSICS);
					VEH(nearVeh)->AutoPilot.m_nTempAction = TEMPACT_NONE;
					VEH(nearVeh)->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
				}
			}
		}
	}
}

// Some helper function which doesn't exist in og game.
static void
SelectClosestNodeForSeek(CPed *ped, CPathNodeData *node, CVector2D closeDist, CVector2D farDist, CPathNodeData *closeNode, CPathNodeData *closeNode2, int runCount)
{
	for (int i = 0; i < node->numLinks; i++) {

		CPathNodeData *testNode = &ThePaths.m_pathNodes[(ThePaths.m_connections[i + node->firstLink] & 0x3FFF)];

		if (testNode && testNode != closeNode && testNode != closeNode2) {
			CVector2D posDiff = V2Of(VSub(PVEC(PED(ped)->m_vecSeekPos), NodePos(testNode))); // rouz edit (Claude)
			float dist = V2MagSqr(posDiff);

			if (V2MagSqr(farDist) > dist) {

				if (V2MagSqr(closeDist) > dist) {
					PED(ped)->m_pNextPathNode = (CPathNode*)((closeNode2 ? closeNode2 : testNode)); // rouz edit (Claude)
					farDist = posDiff;
				} else {
					PED(ped)->m_pNextPathNode = (CPathNode*)closeNode; // rouz edit (Claude)
					closeDist = posDiff;
				}
			}

			if (--runCount > 0)
				SelectClosestNodeForSeek(ped, testNode, closeDist, farDist, closeNode, (closeNode2 ? closeNode2 : testNode), runCount);
		}
	}
}

bool
Ped_FindBestCoordsFromNodes(CPed *ped, CVector unused, CVector *bestCoords)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (pd->m_pNextPathNode || !pd->bUsePedNodeSeek)
		return false;

	CVector ourPos = POS(ped);

	int closestNodeId = PathFind_FindNodeClosestToCoors(&POS(ped), 1, 999999.9f);

	CVector seekObjPos = PVEC(pd->m_vecSeekPos);
	seekObjPos.z += 1.0f;

	if (LineOfSightClear(ourPos, seekObjPos, true, false, false, true, false, false, false))
		return false;

	pd->m_pNextPathNode = nil;

	CVector2D seekPosDist = V2Of(VSub(PVEC(pd->m_vecSeekPos), ourPos)); // rouz edit (Claude)

	CPathNodeData *closestNode = &ThePaths.m_pathNodes[closestNodeId];
	CVector2D closeDist = V2Of(VSub(PVEC(pd->m_vecSeekPos), NodePos(closestNode))); // rouz edit (Claude)

	SelectClosestNodeForSeek(ped, closestNode, closeDist, seekPosDist, closestNode, nil, 3);

	if (pd->m_pNextPathNode) {

		// Function above decided that directly going to next node makes more sense then seeking the object.
		CVector correctedCoords = TakeWidthWander(pd->m_pNextPathNode, ed->m_randomSeed);

		if (VMagSqr2D(VSub(correctedCoords, ourPos)) < V2MagSqr(seekPosDist)) { // rouz edit (Claude)
			*bestCoords = TakeWidthWander(pd->m_pNextPathNode, ed->m_randomSeed);
			return true;
		}
		pd->m_pNextPathNode = nil;
	}

	return false;
}

bool
Ped_DuckAndCover(CPed *ped)
{
	CPedData *pd = PED(ped);
	if (!pd->m_pedInObjective || (*Timer_GetTimeInMilliseconds()) <= pd->m_duckAndCoverTimer)
		return false;

	if (pd->bKindaStayInSamePlace){

		if ((*Timer_GetTimeInMilliseconds()) <= pd->m_leaveCarTimer) {
			if (!pd->m_pLookTarget || pd->m_pLookTarget != (void*)pd->m_pedInObjective) { // rouz edit (Claude)
				pd->m_pLookTarget = (CEntity*)pd->m_pedInObjective; // rouz edit (Claude)
				References_RegisterReference((CEntity*)pd->m_pLookTarget, ((CEntity **) &pd->m_pLookTarget));
			}
			if (!pd->bIsAimingGun)
				Ped_SetAimFlagEntity(ped, (CEntity*)pd->m_pedInObjective);

		} else {
			pd->bKindaStayInSamePlace = false;
			if (pd->bIsDucking)
				Ped_ClearDuckEx(ped, true);

			pd->bCrouchWhenShooting = false;
			pd->bDuckAndCover = false;
			pd->m_headingRate = 10.0f;
			pd->m_duckAndCoverTimer = (*Timer_GetTimeInMilliseconds()) + General_GetRandomNumberInRangeInt(20000,30000);
			if (pd->m_pSeekTarget && (ENT(pd->m_pSeekTarget)->m_type == ENTITY_TYPE_VEHICLE))
				VEH(((CVehicle*)pd->m_pSeekTarget))->m_numPedsUseItAsCover--;
		}
		return false;
	}
	
	int16 lastVehicle = 0;
	CEntity* vehicles[8];

	bool justDucked = false;
	CVehicle *foundVeh = nil;
	float maxDist = 225.0f;
	if (pd->bIsDucking)
		Ped_ClearDuckEx(ped, true);

	pd->bCrouchWhenShooting = false;
	bool duckingWithoutVeh = false;
	if ((*Timer_GetTimeInMilliseconds()) > pd->m_leaveCarTimer) {

		for(int i = 0; i < 6; i++) {
			CPlayerPed *player = (CPlayerPed*)pd->m_pedInObjective;

			if (PLAYER(player)->m_pPedAtSafePos[i] == ped) {
				duckingWithoutVeh = true;
				CVector safePos = PLAYER(player)->m_vecSafePos[i];
				bool notRunningToSafePos = false;

				// Delegate the comparison with the safe position to the C implementation
				VectorMath3 seekPos = { PVEC(pd->m_vecSeekPos).x, PVEC(pd->m_vecSeekPos).y, PVEC(pd->m_vecSeekPos).z };
				VectorMath3 safePosC = { safePos.x, safePos.y, safePos.z };
				notRunningToSafePos = PedLogic_SeekNotAtSafePos(seekPos, safePosC);

				if (!notRunningToSafePos) {
					CVector target = PLAYER(player)->m_vecSafePos[i];
					Ped_SetSeekPos(ped, &target, 1.0f);
					duckingWithoutVeh = true;
					pd->m_attackTimer = (*Timer_GetTimeInMilliseconds()) + 6000;
					pd->bDuckAndCover = true;
				}
				break;
			}
		}
		if (!duckingWithoutVeh) {
			for (int i = 0; i < 6; i++) {
				CPlayerPed* player = (CPlayerPed*)pd->m_pedInObjective;
				if (!PLAYER(player)->m_pPedAtSafePos[i] && PLAYER(player)->m_vecSafePos[i].x != 0.0f) {
					PLAYER(player)->m_pPedAtSafePos[i] = ped;
					CVector target = PLAYER(player)->m_vecSafePos[i];
					Ped_SetSeekPos(ped, &target, 1.0f);
					pd->m_headingRate = 15.0f;
					Ped_ClearPointGunAt(ped);
					duckingWithoutVeh = 1;
					pd->bIsRunning = true;
					pd->bDuckAndCover = true;
					justDucked = true;
					pd->m_leaveCarTimer = (*Timer_GetTimeInMilliseconds()) + 500;
					break;
				}
			}
		}
		if (!duckingWithoutVeh) {
			CVector pos = POS(ped);
			World_FindObjectsInRangeP(&pos, CHECK_NEARBY_THINGS_MAX_DIST, true, &lastVehicle, 6, vehicles, false, true, false, false, false);
		}

		for (int i = 0; i < lastVehicle; i++) {
			CVehicle *veh = (CVehicle*) vehicles[i];
			// Delegate the eligibility of the car as cover to the C implementation
			if (PedLogic_CoverCarEligible((VEH(veh)->m_vehType == VEHICLE_TYPE_CAR), (VEH(veh)->m_vehType == VEHICLE_TYPE_CAR) ? VMag(PVEC(PHYS(veh)->m_vecMoveSpeed)) : 0.0f,
				VEH(veh)->bIsBus, VEH(veh)->bIsVan, VEH(veh)->bIsBig, VEH(veh)->m_numPedsUseItAsCover)) {

				float dist = VMagSqr(VSub(POS(ped), POS(veh))); // rouz edit (Claude)
				if (dist < maxDist) {
					maxDist = dist;
					foundVeh = veh;
				}
			}
		}
		if (foundVeh) {
			// Unused.
			// CVector lfWheelPos, rfWheelPos;
			// foundVeh->GetComponentWorldPosition(CAR_WHEEL_RF, rfWheelPos);
			// foundVeh->GetComponentWorldPosition(CAR_WHEEL_LF, lfWheelPos);
			// 3 persons can use the car as cover, the C implementation finds the correct position for us
			VectorMath3 rightSideC, leftSideC;
			PedLogic_CoverOffsets(VEH(foundVeh)->m_numPedsUseItAsCover, &rightSideC, &leftSideC);
			CVector rightSide = V3(rightSideC.x, rightSideC.y, rightSideC.z), leftSide = V3(leftSideC.x, leftSideC.y, leftSideC.z);

			CMatrix vehMatrix = MatCopy(&(*MAT(foundVeh)));
			CVector duckAtRightSide = VAdd(MMul3x3(&vehMatrix, rightSide), POS(foundVeh)); // rouz edit (Claude)

			CVector duckAtLeftSide = VAdd(MMul3x3(&vehMatrix, leftSide), POS(foundVeh)); // rouz edit (Claude)

			CVector distWithPedRightSide = VSub(POS(pd->m_pedInObjective), duckAtRightSide); // rouz edit (Claude)
			CVector distWithPedLeftSide = VSub(POS(pd->m_pedInObjective), duckAtLeftSide); // rouz edit (Claude)

			CVector duckPos;
			if (PedLogic_CoverPrefersLeft(VMagSqr(distWithPedRightSide), VMagSqr(distWithPedLeftSide)))
				duckPos = duckAtLeftSide;
			else
				duckPos = duckAtRightSide;

			if (World_TestSphereAgainstWorld(duckPos, 0.5f, nil, true, true, true, false, false, false)) {
				Ped_SetSeekPos(ped, &duckPos, 1.0f);
				pd->m_headingRate = 15.0f;
				pd->bIsRunning = true;
				pd->bDuckAndCover = true;
				justDucked = true;
				pd->m_leaveCarTimer = (*Timer_GetTimeInMilliseconds()) + 500;
				if (VEH(foundVeh)->bIsLawEnforcer) {
					pd->m_carInObjective = foundVeh;
					References_RegisterReference((CEntity*)pd->m_carInObjective, ((CEntity**)&pd->m_carInObjective));
				}
				pd->m_pSeekTarget = (CEntity*)foundVeh; // rouz edit (Claude)
				References_RegisterReference((CEntity*)pd->m_pSeekTarget, ((CEntity**)&pd->m_pSeekTarget));
				Ped_ClearPointGunAt(ped);
			} else {
				pd->m_duckAndCoverTimer = (*Timer_GetTimeInMilliseconds()) + General_GetRandomNumberInRangeInt(10000, 15000);
				pd->bDuckAndCover = false;
			}
		} else if (!duckingWithoutVeh) {
			pd->bDuckAndCover = false;
		}
	}

	if (!justDucked && !pd->bDuckAndCover)
		return false;
	
	if (!Ped_Seek(ped)) {
		if (pd->m_nMoveState == PEDMOVE_STILL) {
			pd->bDuckAndCover = false;
			return false;
		} else
			return true;
	}

	pd->bKindaStayInSamePlace = true;
	pd->bDuckAndCover = false;
	PVEC(pd->m_vecSeekPos) = V3(0.0f, 0.0f, 0.0f);
	if (pd->m_pSeekTarget && (ENT(pd->m_pSeekTarget)->m_type == ENTITY_TYPE_VEHICLE))
		VEH(((CVehicle*)pd->m_pSeekTarget))->m_numPedsUseItAsCover++;
	
	Ped_SetIdle((CEntity*)ped);
	Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
	Ped_SetMoveAnim((CEntity*)ped);
	if (!pd->m_pLookTarget || pd->m_pLookTarget != (void*)pd->m_pedInObjective) { // rouz edit (Claude)
		pd->m_pLookTarget = (CEntity*)pd->m_pedInObjective; // rouz edit (Claude)
		References_RegisterReference((CEntity*)pd->m_pLookTarget, ((CEntity **) &pd->m_pLookTarget));
	}

	pd->m_leaveCarTimer = (*Timer_GetTimeInMilliseconds()) + General_GetRandomNumberInRangeInt(3000, 6000);
	pd->bCrouchWhenShooting = true;
	Ped_SetDuck(ped, General_GetRandomNumberInRangeInt(2000, 5000), true);
	return false;
}

CVector
Ped_GetPositionToOpenCarDoorOffset(CVehicle *veh, uint32 component, float offset)
{	
	CVector doorPos;
	CMatrix vehMat = MatCopy(&(*MAT(veh)));

	if ((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE)) {
		VehicleModelInfoC * vehModel = (VehicleModelInfoC*)ModelRegistry_Get(ENT(veh)->m_modelIndex); // rouz edit (ChatGPT)
		CVector vehDoorOffset;
		CBike* bike = (CBike*)veh;
		doorPos = (((VehicleModelInfoC*)(vehModel))->m_vehicleType == VEHICLE_TYPE_BOAT ? ((VehicleModelInfoC*)(vehModel))->m_positions[BOAT_POS_FRONTSEAT] : ((VehicleModelInfoC*)(vehModel))->m_positions[CAR_POS_FRONTSEAT]);

		if (component == CAR_WINDSCREEN) {
#ifdef FIX_BUGS
			return MMulV(MAT(bike), VAdd(doorPos, V3(-vecPedBikeKickAnimOffset.x, vecPedBikeKickAnimOffset.y, -vecPedBikeKickAnimOffset.z))); // rouz edit (Claude)
#else
			return (*MAT(bike)) * (doorPos + vecPedBikeKickAnimOffset);
#endif
		} else {
			switch (BIKE(bike)->m_bikeAnimType) {
			case ASSOCGRP_BIKE_VESPA:
				vehDoorOffset = vecPedVespaBikeJumpRhsAnimOffset;
				break;
			case ASSOCGRP_BIKE_HARLEY:
				vehDoorOffset = vecPedHarleyBikeJumpRhsAnimOffset;
				break;
			case ASSOCGRP_BIKE_DIRT:
				vehDoorOffset = vecPedDirtBikeJumpRhsAnimOffset;
				break;
			default:
				vehDoorOffset = vecPedStdBikeJumpRhsAnimOffset;
				break;
			}
			vehDoorOffset.x += offset * VEH(bike)->pHandling->fSeatOffsetDistance;
			if (component == CAR_DOOR_LR || component == CAR_DOOR_RR) {
				doorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
			}

			if (component == CAR_DOOR_LR || component == CAR_DOOR_LF)
				vehDoorOffset.x *= -1.f;

			CVector correctedPos;
			Bike_GetCorrectedWorldDoorPositionOf((CVehicle*)bike, &correctedPos, vehDoorOffset, doorPos);
			return correctedPos;
		}
	}
	doorPos = MMul3x3(&vehMat, Ped_GetLocalPositionToOpenCarDoor(veh, component, offset));

	return VAdd(POS(veh), doorPos); // rouz edit (Claude)
}

CVector
Ped_GetLocalPositionToOpenCarDoor(CVehicle *veh, uint32 component, float seatPosMult)
{
	VehicleModelInfoC *vehModel; 
	CVector vehDoorPos;
	CVector vehDoorOffset;

	vehModel = (VehicleModelInfoC *)((CBaseModelInfoData*)ModelRegistry_Get(ENT(veh)->m_modelIndex)); // rouz edit (ChatGPT)

	if ((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE)) {
		CBike *bike = (CBike*)veh;
		vehDoorPos = (((VehicleModelInfoC*)(vehModel))->m_vehicleType == VEHICLE_TYPE_BOAT ? ((VehicleModelInfoC*)(vehModel))->m_positions[BOAT_POS_FRONTSEAT] : ((VehicleModelInfoC*)(vehModel))->m_positions[CAR_POS_FRONTSEAT]);

		if (component == CAR_WINDSCREEN) {
			return MMulV(MAT(bike), VAdd(vehDoorPos, vecPedBikeKickAnimOffset)); // rouz edit (Claude)
		} else {
			switch (BIKE(bike)->m_bikeAnimType) {
				case ASSOCGRP_BIKE_VESPA:
					vehDoorOffset = vecPedVespaBikeJumpRhsAnimOffset;
					break;
				case ASSOCGRP_BIKE_HARLEY:
					vehDoorOffset = vecPedHarleyBikeJumpRhsAnimOffset;
					break;
				case ASSOCGRP_BIKE_DIRT:
					vehDoorOffset = vecPedDirtBikeJumpRhsAnimOffset;
					break;
				default:
					vehDoorOffset = vecPedStdBikeJumpRhsAnimOffset;
					break;
			}
			float xOffsetFromAnim = vehDoorOffset.x + seatPosMult * VEH(bike)->pHandling->fSeatOffsetDistance;
			if (component == CAR_DOOR_LR || component == CAR_DOOR_RR) {
				vehDoorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
			}

			if (component == CAR_DOOR_LR || component == CAR_DOOR_LF)
				xOffsetFromAnim *= -1.f;

			return MMulV(MAT(bike), VAdd(vehDoorPos, V3(xOffsetFromAnim, vehDoorOffset.y, vehDoorOffset.z))); // rouz edit (Claude)
		}
	} else {
		// Delegate to the C implementation
		CVector frontSeat = (((VehicleModelInfoC*)(vehModel))->m_vehicleType == VEHICLE_TYPE_BOAT ? ((VehicleModelInfoC*)(vehModel))->m_positions[BOAT_POS_FRONTSEAT] : ((VehicleModelInfoC*)(vehModel))->m_positions[CAR_POS_FRONTSEAT]);
		CVector backSeat = vehModel->m_positions[CAR_POS_BACKSEAT];
		VectorMath3 local = PedLogic_CarDoorLocalPosition(component, VEH(veh)->bIsVan, VEH(veh)->bLowVehicle, VEH(veh)->pHandling->fSeatOffsetDistance, seatPosMult,
			*(VectorMath3*)&frontSeat, *(VectorMath3*)&backSeat, *(VectorMath3*)&vecPedVanRearDoorAnimOffset,
			*(VectorMath3*)&vecPedCarDoorLoAnimOffset, *(VectorMath3*)&vecPedCarDoorAnimOffset);
		return V3(local.x, local.y, local.z);
	}
}

// TODO: what is this parameter for?
void
Ped_SetDuck(CPed *ped, uint32 time, bool sth)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	// Delegate the decision not to start ducking to the C implementation
	uint32 newDuckTimer;
	if (PedLogic_DuckCannotStart(pd->bIsDucking, (*Timer_GetTimeInMilliseconds()), pd->m_duckTimer, sth, time, &newDuckTimer)) {
		pd->m_duckTimer = newDuckTimer;
		return;
	}

	CAnimBlendAssociation *duckAssoc;
	if (pd->bCrouchWhenShooting) {
		// Use the complete C animation manager at the original call boundary
		duckAssoc = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_DUCK_WEAPON, 4.0f);
		duckAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
		pd->bIsDucking = true;
		pd->m_duckTimer = (*Timer_GetTimeInMilliseconds()) + time;
	} else {
		CAnimBlendAssociation *duckAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_DUCK_DOWN);
		if (!duckAssoc || duckAssoc->blendDelta < 0.0f) {
			// Use the complete C animation manager at the original call boundary
			AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_DUCK_DOWN, 4.0f);
			pd->bIsDucking = true;
			pd->m_duckTimer = (*Timer_GetTimeInMilliseconds()) + time;
		}
	}
}

void
Ped_Duck(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if ((*Timer_GetTimeInMilliseconds()) > pd->m_duckTimer)
		Ped_ClearDuckEx(ped, false);
	else if (pd->bIsDucking && pd->bCrouchWhenShooting) {
		CWeaponInfo *weapon = WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType);
		CAnimBlendAssociation *crouchAnim = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_DUCK_WEAPON);
		if (!crouchAnim) {
			if(GetCrouchFireAnim(weapon))
				crouchAnim = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), GetCrouchFireAnim(weapon));
		}
		if (!crouchAnim) {
			if(GetCrouchReloadAnim(weapon))
				crouchAnim = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), GetCrouchReloadAnim(weapon));
		}
		if (!crouchAnim) {
			pd->bIsDucking = false;
#if defined FIX_BUGS || defined FREE_CAM
			if (Ped_IsPlayer((CEntity*)ped))
				pd->bCrouchWhenShooting = false;
#endif
		}
	}
}

void
Ped_ClearDuckEx(CPed *ped, bool clearTimer)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	CAnimBlendAssociation *animAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_DUCK_DOWN);
	if (!animAssoc) {
		animAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_DUCK_LOW);
	}
	if (!animAssoc) {
		animAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_DUCK_WEAPON);
	}

	if (animAssoc) {
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
		animAssoc->blendDelta = -4.0f;
	}
	pd->bIsDucking = false;

	if (clearTimer) {
		pd->m_duckTimer = 0;
	}
}

void
Ped_InformMyGangOfAttack(CPed *ped, CEntity *attacker)
{
	CPedData *pd = PED(ped);
	CPed *attackerPed;

	if (pd->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT || pd->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS)
		return;

	if ((ENT(attacker)->m_type == ENTITY_TYPE_PED)) {
		attackerPed = (CPed*)attacker;
	} else {
		if (!(ENT(attacker)->m_type == ENTITY_TYPE_VEHICLE))
			return;

		attackerPed = VEH(((CVehicle*)attacker))->pDriver;
		if (!attackerPed)
			return;
	}

	if (PED(attackerPed)->m_nPedType == PEDTYPE_COP)
		return;

	for (int i = 0; i < pd->m_numNearPeds; i++)	{
		CPed *nearPed = pd->m_nearPeds[i];
		if (nearPed && nearPed != ped) {
			CPed *leader = PED(nearPed)->m_leader;
			if (leader && leader == ped && PED(nearPed)->m_pedStats->m_fear < PED(nearPed)->m_pedStats->m_temper) {
				Ped_SetObjectiveEntity((CPed*)nearPed, OBJECTIVE_KILL_CHAR_ON_FOOT, attackerPed);
				Ped_SetObjectiveTimer((CPed*)nearPed, 30000);
			}
		}
	}
}

void
Ped_PedAnimDoorCloseRollingCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed* ped = (CPed*)arg;

	CVehicle * veh = (CVehicle *)(PED(ped)->m_pMyVehicle);

	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;

	if (VEH(veh)->bLowVehicle) {
		Vehicle_ProcessOpenDoor((CVehicle*)veh, CAR_DOOR_LF, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LO_LHS, 1.0f);
	} else {
		Vehicle_ProcessOpenDoor((CVehicle*)veh, CAR_DOOR_LF, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS, 1.0f);
	}

	VEH(veh)->m_nGettingOutFlags &= ~CAR_DOOR_FLAG_LF;

	if (Damage_GetDoorStatus(&AUTO(veh)->Damage, DOOR_FRONT_LEFT) == DOOR_STATUS_SWINGING)
		Damage_SetDoorStatus(&AUTO(veh)->Damage, DOOR_FRONT_LEFT, DOOR_STATUS_OK);
}

void
Ped_SetSeekBoatPosition(CPed *ped, CVehicle *boat)
{
	CPedData *pd = PED(ped);
	if (pd->m_nPedState == PED_SEEK_IN_BOAT || VEH(boat)->pDriver || !Ped_IsPedInControl((CEntity*)ped))
		return;

	Ped_SetStoredState(ped);
	pd->m_carInObjective = boat;
	References_RegisterReference((CEntity*)pd->m_carInObjective, ((CEntity **) &pd->m_carInObjective));
	pd->m_pMyVehicle = boat;
	References_RegisterReference((CEntity*)pd->m_pMyVehicle, ((CEntity **) &pd->m_pMyVehicle));
	pd->m_distanceToCountSeekDone = 0.5f;
	Ped_SetPedState((CEntity*)ped, PED_SEEK_IN_BOAT);
}

void
Ped_SeekBoatPosition(CPed *ped)
{
	CPedData *pd = PED(ped);
	if (pd->m_carInObjective && !VEH(pd->m_carInObjective)->pDriver) {
		VehicleModelInfoC *boatModel = VehModelInfo(pd->m_carInObjective);

		CVector enterOffset;
		enterOffset = (((VehicleModelInfoC*)(boatModel))->m_vehicleType == VEHICLE_TYPE_BOAT ? ((VehicleModelInfoC*)(boatModel))->m_positions[BOAT_POS_FRONTSEAT] : ((VehicleModelInfoC*)(boatModel))->m_positions[CAR_POS_FRONTSEAT]);
		enterOffset.x = 0.0f;
		CMatrix boatMat = MatCopy(&(*MAT(pd->m_carInObjective)));
		Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
		PVEC(pd->m_vecSeekPos) = MMulV(&boatMat, enterOffset);
		if (Ped_Seek(ped)) {
			// We arrived to the boat
			pd->m_vehDoor = 0;
			Ped_SetEnterCar(ped, pd->m_carInObjective, 0);
		}
	} else
		Ped_RestorePreviousState(ped);
}

bool
Ped_IsRoomToBeCarJacked(CPed *ped)
{
	CPedData *pd = PED(ped);
	if (!pd->m_pMyVehicle)
		return false;

	CVector offset;
	if ((VEH(pd->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BIKE)) {
		offset = vecPedStdBikeJumpRhsAnimOffset;
	} else if (VEH(pd->m_pMyVehicle)->bLowVehicle || pd->m_nPedType == PEDTYPE_COP) {
		offset = vecPedDraggedOutCarAnimOffset;
	} else {
		offset = vecPedQuickDraggedOutCarAnimOffset;
	}

	offset.z = 0.0f;
	if (Vehicle_IsRoomForPedToLeaveCar(pd->m_pMyVehicle, CAR_DOOR_LF, &offset)) {
		return true;
	}

	return false;
}

void
Ped_AddInCarAnims(CPed *ped, CVehicle *car, bool isDriver)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if ((VEH(car)->m_vehType == VEHICLE_TYPE_BOAT)) {
		if (VEH(car)->pHandling->Flags & HANDLING_SIT_IN_BOAT) {
			// Use the complete C animation manager at the original call boundary
			pd->m_pVehicleAnim = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_SIT, 100.0f);
		} else {
			// Use the complete C animation manager at the original call boundary
			pd->m_pVehicleAnim = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_BOAT_DRIVE, 100.0f);
		}
	} else if ((VEH(car)->m_vehType == VEHICLE_TYPE_BIKE)) {
		if (isDriver) {
			// Use the complete C animation manager at the original call boundary
			pd->m_pVehicleAnim = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), BIKE(((CBike*)car))->m_bikeAnimType, ANIM_BIKE_RIDE, 100.0f);
		} else {
			// Use the complete C animation manager at the original call boundary
			pd->m_pVehicleAnim = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), BIKE(((CBike*)car))->m_bikeAnimType, ANIM_BIKE_RIDE_P, 100.0f);
		}
	} else {
		if (isDriver) {
			if (VEH(car)->bLowVehicle) {
				// Use the complete C animation manager at the original call boundary
				pd->m_pVehicleAnim = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_SIT_LO, 100.0f);
			} else {
				// Use the complete C animation manager at the original call boundary
				pd->m_pVehicleAnim = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_SIT, 100.0f);
			}
		} else {
			if (VEH(car)->bLowVehicle) {
				// Use the complete C animation manager at the original call boundary
				pd->m_pVehicleAnim = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_SIT_P_LO, 100.0f);
			} else {
				// Use the complete C animation manager at the original call boundary
				pd->m_pVehicleAnim = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_SIT_P, 100.0f);
			}
		}
	}

	Ped_StopNonPartialAnims(ped);
}

void
Ped_RemoveDrivebyAnims(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	CAnimBlendAssociation *animAssoc;

	AnimationId LeftAnim = ANIM_STD_CAR_DRIVEBY_LEFT;
	AnimationId RightAnim = ANIM_STD_CAR_DRIVEBY_RIGHT;

	if (VEH(pd->m_pMyVehicle)->pHandling->Flags & HANDLING_IS_BIKE) {
		LeftAnim = ANIM_BIKE_DRIVEBY_RHS;
		RightAnim = ANIM_BIKE_DRIVEBY_LHS;
	} else if (VEH(pd->m_pMyVehicle)->bLowVehicle) {
		LeftAnim = ANIM_STD_CAR_DRIVEBY_LEFT_LO;
		RightAnim = ANIM_STD_CAR_DRIVEBY_RIGHT_LO;
	}

	animAssoc = RpAnimBlendClumpGetAssociation((RpClump*)ed->m_rwObject, ANIM_BIKE_DRIVEBY_RHS);
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
	animAssoc = RpAnimBlendClumpGetAssociation((RpClump*)ed->m_rwObject, ANIM_BIKE_DRIVEBY_LHS);
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
	animAssoc = RpAnimBlendClumpGetAssociation((RpClump*)ed->m_rwObject, ANIM_BIKE_DRIVEBY_FORWARD);
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
}

void
Ped_RemoveInCarAnims(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CAnimBlendAssociation* assoc;

	// Use the complete C animation plugin API with explicit overload and render arguments
	for (assoc = RpAnimBlendClumpGetFirstAssociationWithMask(((RpClump*)ed->m_rwObject), ASSOC_DRIVING); assoc;
		// Use the complete C animation plugin API with explicit overload and render arguments
		assoc = RpAnimBlendGetNextAssociationWithMask(assoc, ASSOC_DRIVING)) {
		assoc->flags |= ASSOC_DELETEFADEDOUT;
		assoc->blendDelta = -1000.0f;
	}
}

bool
Ped_PositionPedOutOfCollision(CPed *ped)
{
	CPhysicalData *ph = PHYS(ped);
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	CVehicle *veh = pd->m_pMyVehicle;
	if (!veh)
		return false;

	if (pd->bDonePositionOutOfCollision)
		return true;

	bool foundAPos = false;
	CColModel *vehCol = EntityColModel(veh);
	CVector vehPos = POS(veh);
	CVector ourPos = POS(ped);
	CVector newPos = ourPos;
	World_pIgnoreEntity = (CEntity*)veh; // rouz edit (Claude)
	ed->bUsesCollision = false;
	ph->bJustCheckCollision = true;
	PVEC(ph->m_vecMoveSpeed) = V3(0.f, 0.f, 0.f);
	// The positions to try are worked out by the C implementation, in the order they are tried
	PedExitInput exitInput;
	exitInput.vehPos = *(VectorMath3*)&vehPos;
	exitInput.ourPos = *(VectorMath3*)&ourPos;
	exitInput.right = *(VectorMath3*)&RIGHT(veh);
	exitInput.forward = *(VectorMath3*)&FWD(veh);
	exitInput.up = *(VectorMath3*)&UP(veh);
	CVector boundsMin = CVOf(vehCol->boundingBox.min);
	CVector boundsMax = CVOf(vehCol->boundingBox.max);
	exitInput.boundsMin = *(VectorMath3*)&boundsMin;
	exitInput.boundsMax = *(VectorMath3*)&boundsMax;
	exitInput.onItsSide = Vehicle_IsOnItsSide(veh);
	exitInput.doorValid = false;
	CVector doorPos;
	if (!exitInput.onItsSide && pd->m_vehDoor != 0) {
		// Try the normal way
		doorPos = Ped_GetPositionToOpenCarDoorV(pd->m_pMyVehicle, pd->m_vehDoor);
		exitInput.doorPos = *(VectorMath3*)&doorPos;
		exitInput.doorValid = true;
	}
	exitInput.exitX = boundsMin.x - 0.355f;
	if (pd->m_vehDoor == CAR_DOOR_RF || pd->m_vehDoor == CAR_DOOR_RR)
		exitInput.exitX = 0.355f + boundsMax.x;
	exitInput.isCarType = VEH(veh)->m_vehType == 0;
	exitInput.feetOffset = FEET_OFFSET;

	for (int candidate = 0; !foundAPos && candidate < PEDEXIT_NUM_CANDIDATES; candidate++) {
		VectorMath3 candidatePos;
		if (!PedLogic_ExitCandidate(candidate, &exitInput, &candidatePos))
			continue;
		newPos = V3(candidatePos.x, candidatePos.y, candidatePos.z);
		MatSetTranslate(MAT(ped), newPos);
		if (!Physical_CheckCollisionImpl((CEntity*)ped)) {
			if (LineOfSightClear(vehPos, newPos, true, false, false, true, false, false, false))
				foundAPos = true;
		}
	}
	PVEC(ph->m_vecMoveSpeed) = V3(0.f, 0.f, 0.f);
	PVEC(ph->m_vecTurnSpeed) = V3(0.f, 0.f, 0.f);
	PVEC(PHYS(veh)->m_vecMoveSpeed) = V3(0.f, 0.f, 0.f);
	PVEC(PHYS(veh)->m_vecTurnSpeed) = V3(0.f, 0.f, 0.f);
	World_pIgnoreEntity = nil;
	ed->bUsesCollision = true;
	ph->bJustCheckCollision = false;
	pd->bDonePositionOutOfCollision = true;
	if (foundAPos)
		return true;
	int foundNode = PathFind_FindNodeClosestToCoorsEx(&vehPos, PATH_PED, 999999.9f, true, false, false, false);
	if (foundNode < 0)
		return false;
	newPos = NodePos(&ThePaths.m_pathNodes[foundNode]);
	PedPlacement_CFindZ(newPos.x, newPos.y, &newPos.z); // rouz edit (ChatGPT)
	MatSetTranslate(MAT(ped), newPos);
	Placeable_SetHeading(Entity_GetPlaceable((CEntity*)ped), (VHeading(FWD(pd->m_pMyVehicle))));
	return true;
}

// "Any" means he shouldn't have to be in vehicle.
bool
Ped_PositionAnyPedOutOfCollision(CPed *ped)
{
	CVehicle *veh;
	CVector posNearVeh;
	CVector posSomewhereClose;
	bool putNearVeh = false;
	bool putSomewhereClose = false;
	int smallestDistNearVeh = 999;
	int smallestDistSomewhereClose = 999;

	CVector potentialPos;
	potentialPos.y = POS(ped).y - 3.5f;
	potentialPos.z = POS(ped).z;

	for (int yTry = 0; yTry < 15; yTry++) {
		potentialPos.x = POS(ped).x - 3.5f;

		for (int xTry = 0; xTry < 15; xTry++) {
			PedPlacement_CFindZ(potentialPos.x, potentialPos.y, &potentialPos.z); // rouz edit (ChatGPT)
			if (!World_TestSphereAgainstWorld(potentialPos, 0.6f, (CEntity*)ped, true, false, false, true, false, false)) {
				float potentialChangeSqr = VMagSqr(VSub(potentialPos, POS(ped))); // rouz edit (Claude)
				veh = (CVehicle*)World_TestSphereAgainstWorld(potentialPos, 0.6f, (CEntity*)ped, false, true, false, false, false, false);
				if (veh) {
					if (potentialChangeSqr < smallestDistNearVeh) {
						posNearVeh = potentialPos;
						putNearVeh = true;
						smallestDistNearVeh = potentialChangeSqr;
					}
				} else if (potentialChangeSqr < smallestDistSomewhereClose) {
					smallestDistSomewhereClose = potentialChangeSqr;
					posSomewhereClose = potentialPos;
					putSomewhereClose = true;
				}
			}
			potentialPos.x += 0.5f;
		}
		potentialPos.y += 0.5f;
	}

	if (!putSomewhereClose && !putNearVeh)
		return false;

	// We refrain from using posNearVeh, probably because of it may be top of the vehicle.
	if (putSomewhereClose) {
		(POS(ped) = posSomewhereClose);
	} else {
		CVector vehSize = CVOf(((CColModel*)((CBaseModelInfoData*)(VehModelInfo(veh)))->m_colModel)->boundingBox.max);
		posNearVeh.z += vehSize.z;
		(POS(ped) = posNearVeh);
	}
	return true;
}

bool
Ped_WarpPedToNearLeaderOffScreen(CPed *ped)
{
	CPedData *pd = PED(ped);
	bool teleported = false;
	if (Entity_IsOnScreen((CEntity*)ped) || pd->m_leaveCarTimer > (*Timer_GetTimeInMilliseconds()))
		return false;

	CVector warpToPos = POS(pd->m_leader);
	CVector distVec = VSub(warpToPos, POS(ped)); // rouz edit (Claude)
	float halfOfDist = VMag(distVec) * 0.5f;
	CVector halfNormalizedDist = VDiv(distVec, halfOfDist); // rouz edit (Claude)

	CVector appropriatePos = POS(ped);
	int tryCount = PedLogic_WarpTryCount(halfOfDist);
	for (int i = 0; i < tryCount; ++i) {
		appropriatePos = VAdd(appropriatePos, halfNormalizedDist); // rouz edit (Claude)
		CVector zCorrectedPos = appropriatePos;
		PedPlacement_CFindZ(zCorrectedPos.x, zCorrectedPos.y, &zCorrectedPos.z); // rouz edit (ChatGPT)

		if (PedLogic_WarpHeightAcceptable(zCorrectedPos.z, warpToPos.z, appropriatePos.z)) {
			appropriatePos.z = zCorrectedPos.z;
			if (!Camera_IsSphereVisible(&appropriatePos, 0.6f)
				&& LineOfSightClear(appropriatePos, warpToPos, true, true, false, true, false, false, false)
				&& !World_TestSphereAgainstWorld(appropriatePos, 0.6f, (CEntity*)ped, true, true, false, true, false, false)) {
				teleported = true;
				Entity_Teleport((CEntity*)ped, &appropriatePos);
			}
		}
	}
	pd->m_leaveCarTimer = (*Timer_GetTimeInMilliseconds()) + 3000;
	return teleported;
}

bool
Ped_WarpPedToNearEntityOffScreen(CPed *ped, CEntity *warpTo)
{
	CPedData *pd = PED(ped);
	bool teleported = false;
	if (Entity_IsOnScreen((CEntity*)ped) || pd->m_leaveCarTimer > (*Timer_GetTimeInMilliseconds()))
		return false;

	CVector warpToPos = POS(warpTo);
	CVector distVec = VSub(warpToPos, POS(ped)); // rouz edit (Claude)
	float halfOfDist = VMag(distVec) * 0.5f;
	CVector halfNormalizedDist = VDiv(distVec, halfOfDist); // rouz edit (Claude)

	CVector appropriatePos = POS(ped);
	int tryCount = PedLogic_WarpTryCount(halfOfDist);
	for (int i = 0; i < tryCount; ++i) {
		appropriatePos = VAdd(appropriatePos, halfNormalizedDist); // rouz edit (Claude)
		CVector zCorrectedPos = appropriatePos;
		PedPlacement_CFindZ(zCorrectedPos.x, zCorrectedPos.y, &zCorrectedPos.z); // rouz edit (ChatGPT)

		if (PedLogic_WarpHeightAcceptable(zCorrectedPos.z, warpToPos.z, appropriatePos.z)) {
			appropriatePos.z = zCorrectedPos.z;
			if (!Camera_IsSphereVisible(&appropriatePos, 0.6f)
				&& LineOfSightClear(appropriatePos, warpToPos, true, true, false, true, false, false, false)
				&& !World_TestSphereAgainstWorld(appropriatePos, 0.6f, (CEntity*)ped, true, true, false, true, false, false)) {
				teleported = true;
				Entity_Teleport((CEntity*)ped, &appropriatePos);
			}
		}
	}
	pd->m_leaveCarTimer = (*Timer_GetTimeInMilliseconds()) + 3000;
	return teleported;
}

int32
Ped_KillCharOnFootArmed(CPed *ped, CVector *ourPos, CVector *targetPos, CVector *distWithTarget)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	bool killPlayerInNoPoliceZone = false;
	if (Ped_IsPlayer((CEntity*)pd->m_pedInObjective) && CullZones_NoPolice())
		killPlayerInNoPoliceZone = true;

	if (!pd->bNotAllowedToDuck || killPlayerInNoPoliceZone) {
		if (pd->m_nPedType == PEDTYPE_COP && !Weapon_IsTypeMelee(PedWeapon(pd->m_pedInObjective)))
			pd->bNotAllowedToDuck = true;
	} else {
		if (!PED(pd->m_pedInObjective)->bInVehicle) {
			if (Weapon_IsTypeMelee(PedWeapon(pd->m_pedInObjective))) {
				pd->bNotAllowedToDuck = false;
				pd->bCrouchWhenShooting = false;
			} else if (Ped_DuckAndCover(ped)) {
				return CANT_ATTACK;
			}
		} else {
			pd->bNotAllowedToDuck = false;
			pd->bCrouchWhenShooting = false;
		}
	}
	if (pd->m_leaveCarTimer > (*Timer_GetTimeInMilliseconds()) && !pd->bKindaStayInSamePlace) {
		Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
		return CANT_ATTACK;
	}
	if (Ped_IsPlayer((CEntity*)pd->m_pedInObjective)) {
		CPlayerPed *player = FindPlayerPed();
		// Delegate the condition for giving up on the player to the C implementation
		if (PedLogic_MeleeVictimIgnored(pd->m_nPedType == PEDTYPE_COP, PLAYER(player)->m_pWanted->m_bIgnoredByCops, PLAYER(player)->m_pWanted->m_bIgnoredByEveryone,
			PHYS(pd->m_pedInObjective)->bIsInWater, PED(pd->m_pedInObjective)->m_nPedState == PED_ARRESTED)) {

			if (pd->m_nPedState != PED_ARREST_PLAYER)
				Ped_SetIdle((CEntity*)ped);

			return CANT_ATTACK;
		}
	}
	// Delegate the decision to flee from the police to the C implementation
	if (PedLogic_FleesFromPoliceHeat(Ped_IsPlayer((CEntity*)pd->m_pedInObjective), pd->m_nPedType == PEDTYPE_COP, pd->CharCreatedBy == MISSION_CHAR,
		Ped_IsPlayer((CEntity*)pd->m_pedInObjective) ? PLAYER(FindPlayerPed())->m_pWanted->m_CurrentCops : 0, false)) {
		Ped_SetObjective((CPed*)ped, OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);

		return CANT_ATTACK;
	}
	if (PED(pd->m_pedInObjective)->m_fHealth <= 0.0f) {
		pd->bObjectiveCompleted = true;
		pd->bScriptObjectiveCompleted = true;
		return CANT_ATTACK;
	}
	CWeaponInfo *wepInfo = WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType);
	float wepRange = wepInfo->m_fRange;
	float wepRangeAdjusted = wepRange / 3.f;

	float distWithTargetSc = VMag((*distWithTarget));
	if (PED(pd->m_pedInObjective)->bInVehicle && PED(pd->m_pedInObjective)->m_nPedState != PED_DRAG_FROM_CAR) {
		CVehicle *vehOfTarget = PED(pd->m_pedInObjective)->m_pMyVehicle;
		if (PHYS(vehOfTarget)->bIsInWater || ENT(vehOfTarget)->m_status == STATUS_PLAYER_DISABLED
			|| Ped_IsPlayer((CEntity*)pd->m_pedInObjective) && (Pad_ArePlayerControlsDisabled((Pad_GetPad(0))))) {
			Ped_SetIdle((CEntity*)ped);
			return WATCH_UNTIL_HE_DISAPPEARS;
		}
		Ped_SetLookFlagEntity(ped, (CEntity*)vehOfTarget, false, false);
		if (pd->m_nMoveState == PEDMOVE_STILL && Ped_IsPedInControl((CEntity*)ped))
			Ped_TurnBody(ped);

		if (pd->m_nPedState != PED_CARJACK) {
			if (PED(pd->m_pedInObjective)->m_nPedState != PED_ARRESTED) {
				// Delegate the condition for shooting at the vehicle to the C implementation
				if (PedLogic_ArmedCanShootVehicle(pd->m_attackTimer, (*Timer_GetTimeInMilliseconds()), distWithTargetSc, wepRange)) {

					Ped_SetAttack(ped, (CEntity*)vehOfTarget); // rouz edit (Claude)
					Ped_SetWeaponLockOnTarget(ped, (CEntity*)vehOfTarget);
					Ped_SetShootTimer(ped, General_GetRandomNumberInRangeInt(500, 2000));
					
					CVector2D dirVehGoing = V2Of(PVEC(PHYS(vehOfTarget)->m_vecMoveSpeed));
					if (V2Mag(dirVehGoing) > 0.2f) {
						CVector2D vehDist = V2Of(VSub(POS(ped), POS(vehOfTarget))); // rouz edit (Claude)
						V2Normalise(&vehDist);
						V2Normalise(&dirVehGoing);
						if (V2Dot(vehDist, dirVehGoing) > 0.8f) {
							Ped_SetAttackTimer(ped, General_GetRandomNumberInRangeInt(200, 500));
							Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
						}
						return ATTACK_IN_PROGRESS;
					}
					if (distWithTargetSc <= pd->m_distanceToCountSeekDone) {
						Ped_SetAttackTimer(ped, General_GetRandomNumberInRangeInt(200, 500));
						Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
					} else {
						Ped_SetAttackTimer(ped, General_GetRandomNumberInRangeInt(2000, 5000));
					}
					return ATTACK_IN_PROGRESS;
				} else if (pd->m_nPedState != PED_ATTACK && !pd->bKindaStayInSamePlace && !killPlayerInNoPoliceZone) {
					if (vehOfTarget) {
						if (pd->m_nPedType == PEDTYPE_COP || VEH(vehOfTarget)->bIsBus) {
							Ped_GoToNearestDoor(ped, vehOfTarget);
						} else {
							// Delegate to the C implementation
							int occupantSlot = pd->m_pedInObjective == VEH(vehOfTarget)->pPassengers[0] ? 0 : pd->m_pedInObjective == VEH(vehOfTarget)->pPassengers[1] ? 1 : pd->m_pedInObjective == VEH(vehOfTarget)->pPassengers[2] ? 2 : -1;
							pd->m_vehDoor = PedLogic_TargetCarDoor(pd->m_pedInObjective == VEH(vehOfTarget)->pDriver || VEH(vehOfTarget)->bIsBus, occupantSlot);
							// Unused
							// GetPositionToOpenCarDoor(vehOfTarget, m_vehDoor);
							Ped_SetSeekCar(ped, vehOfTarget, pd->m_vehDoor);
							Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);
						}
					}
				}
			}
		}
		return ATTACK_IN_PROGRESS;
	}
	if (pd->m_nMoveState == PEDMOVE_STILL && Ped_IsPedInControl((CEntity*)ped)) {
		Ped_SetLookFlagEntity(ped, (CEntity*)pd->m_pedInObjective, false, false);
		Ped_TurnBody(ped);
	}
	if (pd->m_nPedType == PEDTYPE_COP && Ped_IsPlayer((CEntity*)pd->m_pedInObjective)) {
		// Delegate the arrest distance to the C implementation
		bool clearDrag;
		float maxArrestDist = PedLogic_CopMaxArrestDist(COP(ped)->m_bDragsPlayerFromCar, pd->m_nPedState == PED_FALL, pd->m_nPedState == PED_DRAG_FROM_CAR, &clearDrag);
		if (clearDrag)
			COP(ped)->m_bDragsPlayerFromCar = 0;

		if (distWithTargetSc < maxArrestDist) {
			if (PED(pd->m_pedInObjective)->m_getUpTimer > (*Timer_GetTimeInMilliseconds())
				|| PED(pd->m_pedInObjective)->m_nPedState == PED_DRAG_FROM_CAR) {

				CopPed_SetArrestPlayer((CPed*)((CCopPed*)ped), pd->m_pedInObjective);
				return WATCH_UNTIL_HE_DISAPPEARS;
			}
		}
	}
	/*
	if (distWithTargetSc > 0.1f) {
		junk code
	} */

	if (pd->m_shotTime != 0 && pd->m_ceaseAttackTimer != 0) {
		if ((*Timer_GetTimeInMilliseconds()) > pd->m_ceaseAttackTimer + pd->m_shotTime) {
			Ped_ClearLookFlag(ped);
			pd->bObjectiveCompleted = true;
			pd->m_shotTime = 0;
			return CANT_ATTACK;
		}
	}

	if (!pd->bKindaStayInSamePlace && !pd->bStopAndShoot && pd->m_nPedState != PED_ATTACK && !pd->bDuckAndCover && !killPlayerInNoPoliceZone) {
		// Delegate the condition for having to get closer to the C implementation
		if (PedLogic_ArmedMustApproach(distWithTargetSc, wepRange, PED(pd->m_pedInObjective)->m_getUpTimer, (*Timer_GetTimeInMilliseconds()),
			PED(pd->m_pedInObjective)->m_nPedState == PED_ARRESTED, PedLogic_EnteringCar(PED(pd->m_pedInObjective)))) {

			if (PedLogic_EnteringCar(PED(pd->m_pedInObjective)))
				wepRangeAdjusted = 2.0f;

			if (pd->bUsePedNodeSeek) {
				CVector bestCoords = V3(0.0f, 0.0f, 0.0f);
				PVEC(pd->m_vecSeekPos) = POS(pd->m_pedInObjective);

				if (!pd->m_pNextPathNode)
					Ped_FindBestCoordsFromNodes(ped, PVEC(pd->m_vecSeekPos), (&bestCoords));

				if (pd->m_pNextPathNode)
					PVEC(pd->m_vecSeekPos) = TakeWidthWander(pd->m_pNextPathNode, ed->m_randomSeed);

				Ped_SetSeekPos(ped, &PVEC(pd->m_vecSeekPos), pd->m_distanceToCountSeekDone);
			} else {
				Ped_SetSeekEntity(ped, (CEntity*)pd->m_pedInObjective, wepRangeAdjusted);
			}
			if (PED(pd->m_pedInObjective)->m_pCurrentPhysSurface && distWithTargetSc < 5.0f) {
				pd->bStopAndShoot = true;
				pd->b158_8 = true;
				Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
			} else if (pd->b158_8) {
				pd->bStopAndShoot = false;
				pd->b158_8 = false;
			}
			return ATTACK_IN_PROGRESS;
		}
	}
	// Delegate the condition for striking now to the C implementation
	if (PedLogic_MeleeCanStrikeNow(pd->m_attackTimer, (*Timer_GetTimeInMilliseconds()), distWithTargetSc, wepRange,
		PED(pd->m_pedInObjective)->m_nPedState == PED_GETUP, PED(pd->m_pedInObjective)->m_nPedState == PED_DRAG_FROM_CAR)) {

		if (pd->bIsDucking && !pd->bCrouchWhenShooting) {
			CAnimBlendAssociation* duckAnim = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_DUCK_DOWN);
			if (!duckAnim)
				duckAnim = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_DUCK_LOW);
			if (!duckAnim)
				duckAnim = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_DUCK_WEAPON);

			if (duckAnim) {
				duckAnim->flags |= ASSOC_DELETEFADEDOUT;
				duckAnim->blendDelta = -4.0f;
			}
			pd->bIsDucking = false;
			return CANT_ATTACK;
		}
		pd->bObstacleShowedUpDuringKillObjective = false;
		Ped_SetAttack(ped, (CEntity*)pd->m_pedInObjective); // rouz edit (Claude)
		Ped_SetWeaponLockOnTarget(ped, (CEntity*)pd->m_pedInObjective);
		Ped_SetShootTimer(ped, General_GetRandomNumberInRangeFloat(600.0f, 1500.0f));

		int time;
		if (distWithTargetSc <= wepRangeAdjusted)
			time = General_GetRandomNumberInRangeFloat(100.0f, 500.0f);
		else
			time = General_GetRandomNumberInRangeFloat(1500.0f, 3000.0f);

		Ped_SetAttackTimer(ped, time);
	} else {
		if (!PED(pd->m_pedInObjective)->m_pCurrentPhysSurface && pd->b158_8) {
			pd->b158_8 = false;
			pd->bStopAndShoot = false;
		}

		if (pd->m_nPedState != PED_ATTACK && pd->m_nPedState != PED_FIGHT) {
			if (pd->bNotAllowedToDuck && pd->bKindaStayInSamePlace && !pd->bIsDucking && pd->bCrouchWhenShooting) {
				Ped_SetDuck(ped, General_GetRandomNumberInRangeInt(1000, 5000), false);
				return CANT_ATTACK;
			}
			if (pd->bObstacleShowedUpDuringKillObjective) {
				// Delegate the distance to aim from when something is in the way to the C implementation
				wepRangeAdjusted = PedLogic_ObstacleSeekRange(pd->m_nPedType == PEDTYPE_COP, PedWeapon(ped)->m_eWeaponType > WEAPONTYPE_COLT45,
					pd->m_fleeFrom && (ENT(pd->m_fleeFrom)->m_type == ENTITY_TYPE_OBJECT), pd->m_fleeFrom && (ENT(pd->m_fleeFrom)->m_type == ENTITY_TYPE_VEHICLE));
			}
			if (distWithTargetSc <= wepRangeAdjusted) {
				Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
				pd->bIsPointingGunAt = true;
				if (pd->m_nPedState != PED_AIM_GUN && !pd->bDuckAndCover) {
					pd->m_attackTimer = (*Timer_GetTimeInMilliseconds());
					Ped_SetIdle((CEntity*)ped);
				}
			} else {
				if (pd->m_nPedState != PED_SEEK_ENTITY && pd->m_nPedState != PED_SEEK_POS
					&& !pd->bStopAndShoot && !killPlayerInNoPoliceZone && !pd->bKindaStayInSamePlace) {
					Ped_Say((CEntity*)ped, SOUND_PED_ATTACK);
					Ped_SetSeekEntity(ped, (CEntity*)pd->m_pedInObjective, wepRangeAdjusted);
					pd->bIsRunning = true;
					if (pd->m_nPedType == PEDTYPE_COP && PLAYER(FindPlayerPed())->m_pWanted->m_CurrentCops > 1) {
						if (General_GetRandomNumber() & 1)
							Ped_Say((CEntity*)ped, SOUND_PED_GUNAIMEDAT3);
						else
							Ped_Say((CEntity*)ped, SOUND_PED_GUNAIMEDAT2);
					}
				}
			}
		}
	}

	if ((*Timer_GetTimeInMilliseconds()) > pd->m_nPedStateTimer)
		pd->m_fRotationDest = General_GetRadianAngleBetweenPoints(POS(pd->m_pedInObjective).x, POS(pd->m_pedInObjective).y, POS(ped).x, POS(ped).y);
				
	return ATTACK_IN_PROGRESS;
}

int32
Ped_KillCharOnFootMelee(CPed *ped, CVector *ourPos, CVector *targetPos, CVector *distWithTarget)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	bool killPlayerInNoPoliceZone = false;
	float distWithTargetSc = VMag((*distWithTarget));
	CPlayerPed *victimPlayer = nil;
	if (Ped_IsPlayer((CEntity*)pd->m_pedInObjective))
		victimPlayer = (CPlayerPed*)pd->m_pedInObjective;

	if (victimPlayer) {
		// Delegate the condition for a player in a no police zone to the C implementation
		if (PedLogic_NoPoliceZoneKill(CullZones_NoPolice(), PED(pd->m_pedInObjective)->m_pCurrentPhysSurface && PED(pd->m_pedInObjective)->m_pCurrentPhysSurface != pd->m_pCurrentPhysSurface, distWithTargetSc)) {

			if (victimPlayer && PLAYER(victimPlayer)->m_bSpeedTimerFlag && (Ped_IsGangMember(ped) || pd->m_nPedType == PEDTYPE_COP)
				&& pd->CharCreatedBy != MISSION_CHAR) {
				Ped_GiveWeapon(ped, WEAPONTYPE_COLT45, 1000, 1);
				Ped_SetCurrentWeaponType(ped, WEAPONTYPE_COLT45);
				Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
				pd->bStopAndShoot = true;
				pd->b158_8 = true;
				return CANT_ATTACK;
			}
			killPlayerInNoPoliceZone = true;
		}
	}
	pd->bNotAllowedToDuck = false;
	pd->bStopAndShoot = false;
	pd->b158_8 = false;
	if (pd->m_leaveCarTimer > (*Timer_GetTimeInMilliseconds()) && !pd->bKindaStayInSamePlace) {
		Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
		return CANT_ATTACK;
	}
	if (victimPlayer) {
		CPlayerPed *player = FindPlayerPed();
		// Delegate the condition for giving up on the player to the C implementation
		if (PedLogic_MeleeVictimIgnored(pd->m_nPedType == PEDTYPE_COP, PLAYER(player)->m_pWanted->m_bIgnoredByCops, PLAYER(player)->m_pWanted->m_bIgnoredByEveryone,
			PHYS(pd->m_pedInObjective)->bIsInWater, PED(pd->m_pedInObjective)->m_nPedState == PED_ARRESTED)) {

			if (pd->m_nPedState != PED_ARREST_PLAYER)
				Ped_SetIdle((CEntity*)ped);

			return CANT_ATTACK;
		}
	}
	// Delegate the decision to flee from the police to the C implementation
	if (PedLogic_FleesFromPoliceHeat(victimPlayer != nil, pd->m_nPedType == PEDTYPE_COP, pd->CharCreatedBy == MISSION_CHAR,
		victimPlayer ? PLAYER(FindPlayerPed())->m_pWanted->m_CurrentCops : 0, false)) {
		Ped_SetObjective((CPed*)ped, OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);

		return CANT_ATTACK;
	}
	if (PED(pd->m_pedInObjective)->m_fHealth <= 0.0f) {
		pd->bObjectiveCompleted = true;
		pd->bScriptObjectiveCompleted = true;
		return ATTACK_IN_PROGRESS;
	}
	bool canReachVictim = false;
	uint32 endOfAttack = 0;
	CWeaponInfo *wepInfo = WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType);

	// Already calculated at the start
	// float distWithTargetSc = distWithTarget.Magnitude();
	float maxDistToKeep = 0.3f;
	// Delegate the reach of the weapon to the C implementation
	float wepRange = PedLogic_MeleeWeaponRange(wepInfo->m_fRange, PedWeapon(ped)->m_eWeaponType == WEAPONTYPE_UNARMED, Ped_IsPlayer((CEntity*)ped), (pd->m_pedStats->m_flags & STAT_CAN_KICK) != 0);

	if (distWithTargetSc <= 5.f && victimPlayer && !PLAYER(victimPlayer)->m_bNoPosForMeleeAttack) {
	
		if (PedLogic_EnteringCar(PED(pd->m_pedInObjective)) && wepRange > 2.f) {
			PVEC(pd->m_vecSeekPos) = POS(pd->m_pedInObjective);
			wepRange = 1.0f;
			maxDistToKeep = 0.5f;
		} else {
			int8 attackDir = PlayerPed_FindMeleeAttackPoint((CPed*)victimPlayer, ped, distWithTarget, &endOfAttack);
			if (attackDir == -1) {
				PVEC(pd->m_vecSeekPos) = POS(victimPlayer);
				maxDistToKeep = 4.0f;
			} else {
				PlayerPed_GetMeleeAttackCoords((CPed*)victimPlayer, &PVEC(pd->m_vecSeekPos), attackDir, wepRange);
				distWithTargetSc = VMag(VSub(PVEC(pd->m_vecSeekPos), POS(ped))); // rouz edit (Claude)
				canReachVictim = true;
			}
		}
	} else {
		PVEC(pd->m_vecSeekPos) = POS(pd->m_pedInObjective);
		// Delegate the distance to keep to the C implementation
		maxDistToKeep = PedLogic_MaxDistToKeep(wepRange);
		wepRange *= 1.1f;
		if (victimPlayer && PLAYER(victimPlayer)->m_bNoPosForMeleeAttack)
			victimPlayer = nil;
	}

	if (PED(pd->m_pedInObjective)->bInVehicle && PED(pd->m_pedInObjective)->m_nPedState != PED_DRAG_FROM_CAR) {
		CVehicle *vehOfTarget = PED(pd->m_pedInObjective)->m_pMyVehicle;

		if (vehOfTarget){
			if (PHYS(vehOfTarget)->bIsInWater || ENT(vehOfTarget)->m_status == STATUS_PLAYER_DISABLED
				|| Ped_IsPlayer((CEntity*)pd->m_pedInObjective) && (Pad_ArePlayerControlsDisabled((Pad_GetPad(0))))) {
				Ped_SetIdle((CEntity*)ped);
				return WATCH_UNTIL_HE_DISAPPEARS;
			}
			Ped_SetLookFlagEntity(ped, (CEntity*)vehOfTarget, false, false);

			if (pd->m_nPedState != PED_CARJACK) {
				if (PED(pd->m_pedInObjective)->m_nPedState != PED_ARRESTED) {
					if (pd->m_nPedState != PED_ATTACK && !pd->bKindaStayInSamePlace && !killPlayerInNoPoliceZone) {

						if (pd->m_nPedType == PEDTYPE_COP || VEH(vehOfTarget)->bIsBus) {
							Ped_GoToNearestDoor(ped, vehOfTarget);
						} else {
							// Delegate to the C implementation
							int occupantSlot = pd->m_pedInObjective == VEH(vehOfTarget)->pPassengers[0] ? 0 : pd->m_pedInObjective == VEH(vehOfTarget)->pPassengers[1] ? 1 : pd->m_pedInObjective == VEH(vehOfTarget)->pPassengers[2] ? 2 : -1;
							pd->m_vehDoor = PedLogic_TargetCarDoor(pd->m_pedInObjective == VEH(vehOfTarget)->pDriver || VEH(vehOfTarget)->bIsBus, occupantSlot);
							// Unused
							// GetPositionToOpenCarDoor(vehOfTarget, m_vehDoor);
							Ped_SetSeekCar(ped, vehOfTarget, pd->m_vehDoor);
							Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);
						}
					}
				}
			}
		}
		return ATTACK_IN_PROGRESS;
	}
	if (pd->m_nMoveState == PEDMOVE_STILL && Ped_IsPedInControl((CEntity*)ped)) {
		Ped_SetLookFlagEntity(ped, (CEntity*)pd->m_pedInObjective, false, false);
		if(pd->m_nPedState == PED_IDLE || pd->m_nPedState == PED_ATTACK || pd->m_nPedState == PED_FIGHT)
			Ped_TurnBody(ped);
	}
	if (pd->m_nPedType == PEDTYPE_COP && Ped_IsPlayer((CEntity*)pd->m_pedInObjective)) {
		// Delegate the arrest distance to the C implementation
		bool clearDrag;
		float maxArrestDist = PedLogic_CopMaxArrestDist(COP(ped)->m_bDragsPlayerFromCar, pd->m_nPedState == PED_FALL, pd->m_nPedState == PED_DRAG_FROM_CAR, &clearDrag);
		if (clearDrag)
			COP(ped)->m_bDragsPlayerFromCar = 0;

		if (distWithTargetSc < maxArrestDist) {
			if (PED(pd->m_pedInObjective)->m_getUpTimer > (*Timer_GetTimeInMilliseconds())
				|| PED(pd->m_pedInObjective)->m_nPedState == PED_DRAG_FROM_CAR) {

				CopPed_SetArrestPlayer((CPed*)((CCopPed*)ped), pd->m_pedInObjective);
				return WATCH_UNTIL_HE_DISAPPEARS;
			}
		}
	}

	if (distWithTargetSc > maxDistToKeep && !pd->bKindaStayInSamePlace && pd->m_nPedState != PED_ATTACK &&
		(pd->m_nPedState != PED_FIGHT || pd->m_curFightMove == FIGHTMOVE_IDLE) && !killPlayerInNoPoliceZone) {

		bool goForward = false;

		if (pd->m_nPedState == PED_FIGHT) {
			if (canReachVictim) {
				// Delegate the check that the victim is in front to the C implementation
				CVector seekPosForward = PVEC(pd->m_vecSeekPos), victimPosForward = POS(pd->m_pedInObjective), ourPosForward = POS(ped);
				goForward = PedLogic_MeleeGoesForward(*(VectorMath3*)&seekPosForward, *(VectorMath3*)&victimPosForward, *(VectorMath3*)&ourPosForward, wepRange);
			}
		}
		if (goForward) {
			pd->m_curFightMove = FIGHTMOVE_SHUFFLE_F;
			// Use the complete C association at the original native operation boundary
			// Use the complete C animation manager at the original call boundary
			AnimAssociation_SetFinishCallback(AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_FIGHT_SHUFFLE_B, 16.f), Ped_FinishFightMoveCB, ped);
			pd->m_fightState = FIGHTSTATE_NO_MOVE;
			pd->m_fightButtonPressure = 0;
			pd->m_takeAStepAfterAttack = false;

		} else if (pd->bUsePedNodeSeek && !canReachVictim) {
			CVector bestCoords = V3(0.0f, 0.0f, 0.0f);

			if (!pd->m_pNextPathNode)
				Ped_FindBestCoordsFromNodes(ped, PVEC(pd->m_vecSeekPos), (&bestCoords));

			if (pd->m_pNextPathNode)
				PVEC(pd->m_vecSeekPos) = TakeWidthWander(pd->m_pNextPathNode, ed->m_randomSeed);

			Ped_SetSeekPos(ped, &PVEC(pd->m_vecSeekPos), pd->m_distanceToCountSeekDone);
		} else {
			if (canReachVictim)
				Ped_SetSeekPos(ped, &PVEC(pd->m_vecSeekPos), maxDistToKeep);
			else
				Ped_SetSeekEntity(ped, (CEntity*)pd->m_pedInObjective, maxDistToKeep);
		}
		return ATTACK_IN_PROGRESS;
	}

	// Delegate the condition for striking now to the C implementation
	if (PedLogic_MeleeCanStrikeNow(pd->m_attackTimer, (*Timer_GetTimeInMilliseconds()), distWithTargetSc, wepRange,
		PED(pd->m_pedInObjective)->m_nPedState == PED_GETUP, PED(pd->m_pedInObjective)->m_nPedState == PED_DRAG_FROM_CAR)) {

		if (pd->bIsDucking) {
			CAnimBlendAssociation* duckAnim = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_DUCK_DOWN);
			if (!duckAnim)
				duckAnim = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_DUCK_LOW);
			if (!duckAnim)
				duckAnim = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_DUCK_WEAPON);

			if (duckAnim) {
				duckAnim->flags |= ASSOC_DELETEFADEDOUT;
				duckAnim->blendDelta = -4.0f;
			}
			pd->bIsDucking = false;
			return CANT_ATTACK;
		}

		if (canReachVictim || !victimPlayer) {
			Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
			Ped_SetAttack(ped, (CEntity*)pd->m_pedInObjective); // rouz edit (Claude)
			pd->m_fRotationDest = General_GetRadianAngleBetweenPoints(
				POS(pd->m_pedInObjective).x, POS(pd->m_pedInObjective).y,
				POS(ped).x, POS(ped).y);
			Ped_SetShootTimer(ped, General_GetRandomNumberInRangeFloat(0.f, 500.f));

			int time;
			if (endOfAttack <= (*Timer_GetTimeInMilliseconds()))
				time = General_GetRandomNumberInRangeFloat(100.0f, 1500.0f);
			else
				time = endOfAttack - (*Timer_GetTimeInMilliseconds()) + General_GetRandomNumberInRangeFloat(400.0f, 1500.0f);

			Ped_SetAttackTimer(ped, time);
			pd->bObstacleShowedUpDuringKillObjective = false;
		}
		return ATTACK_IN_PROGRESS;
	} else {
		if (!PED(pd->m_pedInObjective)->m_pCurrentPhysSurface && pd->m_pCurrentPhysSurface && pd->b158_8) {
			pd->b158_8 = false;
			pd->bStopAndShoot = false;
		}

		if (pd->m_nPedState != PED_ATTACK && pd->m_nPedState != PED_FIGHT) {
			Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
			if (PedWeapon(ped)->m_eWeaponType == WEAPONTYPE_UNARMED)
				Ped_StartFightAttack(ped, 0);
		}
		return ATTACK_IN_PROGRESS;
	}
}

bool
Ped_CanBeDamagedByThisGangMember(CPed *ped, CPed *who)
{
	// Delegate to the C implementation
	return PedLogic_CanBeDamagedByThisGangMember(PED(ped), PED(who)->m_nPedType);
}

