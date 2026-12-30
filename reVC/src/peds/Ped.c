//+ rouz edit (Claude)
// The ped, in C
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
#include "PlayerSwim.h" // rouz edit (Claude)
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
#include "AnimBlendFrameData_native.h"
#include "StoredCollPoly_native.h"
#include "ColSphere_native.h"
#include "ColLine_native.h"
#include "Bones.h"
#include "Radar.h"
#include "Phones.h"
#include "TrafficLights.h"
#include "Range2D.h"
#include "CutsceneShadow.h"
#include "CameraMath.h"
#include "Lights.h"
#include "Renderer.h"
#if defined(REVC_SOFTWARE_POLYGONS) && defined(EXTENDED_PIPELINES) && defined(LIBRW)
#include "custompipes.h"
#endif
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
// The position of a path node, as CPathNode::SetPosition
static void NodeSetPos(CPathNodeData *n, CVector p) { n->x = p.x*8.0f; n->y = p.y*8.0f; n->z = p.z*8.0f; }
static CVector TakeWidthWander(const void *n, uint16 random) { CVector out; PathFind_TakeWidthIntoAccountForWandering((const CPathNodeData*)n, random, &out); return out; }
static ZonesPosition ZPos(CVector v) { ZonesPosition z = { v.x, v.y, v.z }; return z; }
#define COP(e) ((CCopPedData*)((CPedStruct*)ENTCHK(e, ENTCHK_COP) + 1)) // rouz edit (Claude)
// A PedVec2 field seen as a CVector2D
#define PV2(f) (*(CVector2D*)&(f))
static CVector2D V2Add(CVector2D a, CVector2D b) { return V2(a.x+b.x, a.y+b.y); }
static CVector2D V2Sub(CVector2D a, CVector2D b) { return V2(a.x-b.x, a.y-b.y); }
static CVector2D V2Scale(CVector2D a, float s) { return V2(a.x*s, a.y*s); }
// The product v * m with the transposed 3x3 part of m, as Multiply3x3(vec, mat)
static CVector VMul3x3(CVector v, const CMatrix *m) { return VectorMath_VectorTimesMatrix3x3(v, (const float (*)[4])m->f); }
// The centre of an entity's bounding sphere in the world, as CEntity::GetBoundCentre
static CVector BoundCentre(void *e) { float c[3]; Entity_GetBoundCentre(Entity_GetPlaceable((CEntity*)e), ENT(e), c); return V3(c[0], c[1], c[2]); }
// The product m = m * r, keeping the RW attachment of m
static void MatMulInPlace(CMatrix *m, const CMatrix *r) { CMatrix t = { 0 }; MatrixMath_Multiply(t.f, m->f, r->f); Matrix_Assign(m, &t); }

// The animations a weapon uses, as the CPed statics of the same names
static AnimationId GetCrouchReloadAnim(CWeaponInfo *weapon) { return WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_RELOAD) ? ANIM_WEAPON_CROUCHRELOAD : (AnimationId)0; }
static AnimationId GetCrouchFireAnim(CWeaponInfo *weapon) { return WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_CROUCHFIRE) ? ANIM_WEAPON_CROUCHFIRE : (AnimationId)0; }
static AnimationId GetFireAnimGround(CWeaponInfo *weapon, bool kickFloorIfNone)
{
	if (WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_GROUND_2ND))
		return ANIM_WEAPON_CROUCHFIRE;
	else if (WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_GROUND_3RD))
		return ANIM_WEAPON_FIRE_3RD;
	else if (kickFloorIfNone)
		return ANIM_STD_KICKGROUND;
	else
		return (AnimationId)0;
}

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
void Ped_Init(CPed *ped, uint32 pedType);
void Ped_Destruct(CPed *ped);
void Ped_Initialise(void);
void Ped_SetModelIndexImpl(CPed *ped, uint32 mi);
void Ped_SetPedStats(CPed *ped, int32 pedStat);
void Ped_DeleteRwObjectImpl(CPed *ped);
void Ped_BuildPedLists(CPed *ped);
bool Ped_OurPedCanSeeThisOne(CPed *ped, CEntity *target, bool shootablesDoBlock);
void Ped_SortPeds(CPed *ped, CPed **list, int min, int max);
void Ped_SetMoveState(CEntity *pedEnt, int32 state);
void Ped_SetMoveAnimImpl(CPed *ped);
void Ped_StopNonPartialAnims(CPed *ped);
void Ped_RestartNonPartialAnims(CPed *ped);
void Ped_SetStoredState(CPed *ped);
void Ped_RestorePreviousState(CPed *ped);
uint32 Ped_ScanForThreats(CPed *ped);
void Ped_ScanForDelayedResponseThreats(CPed *ped);
void Ped_CheckThreatValidity(CPed *ped);
bool Ped_CanUseTorsoWhenLooking(CPed *ped);
void Ped_SetLookFlagAngle(CPed *ped, float direction, bool keepTryingToLook, bool cancelPrevious);
void Ped_SetLookFlagEntity(CPed *ped, CEntity *target, bool keepTryingToLook, bool cancelPrevious);
void Ped_ClearLookFlag(CPed *ped);
void Ped_MoveHeadToLook(CPed *ped);
void Ped_RestoreHeadPosition(CPed *ped);
void Ped_SetAimFlagAngle(CPed *ped, float angle);
void Ped_SetAimFlagEntity(CPed *ped, CEntity *to);
void Ped_ClearAimFlag(CPed *ped);
void Ped_AimGun(CPed *ped);
void Ped_RestoreGunPosition(CPed *ped);
bool Ped_CanWeRunAndFireWithWeapon(CPed *ped);
void Ped_ScanForInterestingStuff(CPed *ped);
bool Ped_WillChat(CPed *ped, CPed *stranger);
void Ped_CalculateNewVelocity(CPed *ped);
float Ped_WorkOutHeadingForMovingFirstPerson(CPed *ped, float offset);
void Ped_UpdatePosition(CPed *ped);
void Ped_CalculateNewOrientation(CPed *ped);
void Ped_ClearAll(CPed *ped);
void Ped_ProcessBuoyancy(CPed *ped);
void Ped_ProcessControlBase(CPed *ped);
int32 Ped_ProcessEntityCollisionImpl(CPed *ped, CEntity *collidingEnt, CColPoint *collidingPoints);
static void particleProduceFootSplash(CPed *ped, CVector pos, float size, int times);
static void particleProduceFootDust(CPed *ped, CVector pos, float size, int times);
void Ped_PlayFootSteps(CPed *ped);
int Ped_GetLocalDirectionV(CPed *ped, CVector2D posOffset);
bool Ped_SetDirectionToWalkAroundVehicle(CPed *ped, CVehicle *veh);
void Ped_SetDirectionToWalkAroundObject(CPed *ped, CEntity *obj);
bool Ped_IsPedInControl(CEntity *pedEnt);
bool Ped_IsPedShootable(CPed *ped);
bool Ped_UseGroundColModel(CPed *ped);
bool Ped_CanPedReturnToState(CPed *ped);
bool Ped_CanSetPedState(CEntity *pedEnt);
bool Ped_CanStrafeOrMouseControl(CPed *ped);
void Ped_PedSetPreviousStateCB(CAnimBlendAssociation *assoc, void *arg);
void Ped_PedGetupCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_PedLandCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_PedStaggerCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_PedSetOutCarCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_PedSetDraggedOutCarCB(CAnimBlendAssociation *dragAssoc, void *arg);
void Ped_PedSetInCarCB(CAnimBlendAssociation *animAssoc, void *arg);
bool Ped_CanBeDeleted(CPed *ped);
bool Ped_CanBeDeletedEvenInVehicle(CPed *ped);
void Ped_AddWeaponModel(CPed *ped, int32 id);
static RwObject* RemoveAllModelCB(RwObject *object, void *data);
void Ped_RemoveWeaponModel(CPed *ped, int32 modelId);
void Ped_RequestDelayedWeapon(CPed *ped);
void Ped_GiveDelayedWeapon(CPed *ped, int32 weapon, uint32 ammo);
int32 Ped_GiveWeapon(CPed *ped, int32 weaponType, uint32 ammo, bool unused);
int Ped_GetWeaponSlot(CPed *ped, int32 weaponType);
void Ped_SetCurrentWeaponSlot(CPed *ped, int32 slot);
void Ped_SetCurrentWeaponType(CPed *ped, int32 weaponType);
void Ped_GrantAmmo(CPed *ped, int32 weaponType, uint32 ammo);
void Ped_SetAmmo(CPed *ped, int32 weaponType, uint32 ammo);
void Ped_ClearWeapons(CPed *ped);
void Ped_RemoveWeaponWhenEnteringVehicle(CPed *ped);
void Ped_ReplaceWeaponWhenExitingVehicle(CPed *ped);
void Ped_PreRenderImpl(CPed *ped);
void Ped_RenderImpl(CPed *ped);
void Ped_CheckAroundForPossibleCollisions(CPed *ped);
void Ped_SetIdle(CEntity *pedEnt);
void Ped_Idle(CPed *ped);
void Ped_ClearPause(CPed *ped);
void Ped_Pause(CPed *ped);
void Ped_SetFall(CPed *ped, int32 extraTime, int32 animId, uint8 evenIfNotInControl);
void Ped_ClearFall(CPed *ped);
void Ped_Fall(CPed *ped);
bool Ped_CheckIfInTheAir(CPed *ped);
void Ped_SetInTheAir(CPed *ped);
void Ped_InTheAir(CPed *ped);
void Ped_SetLanding(CPed *ped);
void Ped_SetGetUp(CPed *ped);
void Ped_Mug(CPed *ped);
void Ped_SetLookAngle(CPed *ped, float direction);
void Ped_SetLookEntity(CPed *ped, CEntity *to);
void Ped_SetLookTimer(CPed *ped, int time);
void Ped_SetAttackTimer(CPed *ped, uint32 time);
void Ped_SetShootTimer(CPed *ped, uint32 time);
void Ped_ClearLook(CPed *ped);
void Ped_Look(CPed *ped);
bool Ped_TurnBody(CPed *ped);
void Ped_SetSeekPos(CPed *ped, const CVector *pos, float distanceToCountDone);
void Ped_SetSeekEntity(CPed *ped, CEntity *seeking, float distanceToCountDone);
void Ped_ClearSeek(CPed *ped);
bool Ped_Seek(CPed *ped);
void Ped_SetFleeV2(CPed *ped, CVector2D from, int time);
void Ped_SetFleeEntity(CEntity *pedEnt, CEntity *fleeFrom, int32 time);
void Ped_ClearFlee(CPed *ped);
void Ped_Flee(CPed *ped);
void Ped_WanderRange(CPed *ped);
bool Ped_SetWanderPath(CPed *ped, float pathStateDest);
void Ped_WanderPath(CPed *ped);
void Ped_Avoid(CPed *ped);
CVector* Ped_SeekFollowingPath(CPed *ped);
bool Ped_SetFollowPath(CPed *ped, CVector dest, float radius, int32 state, CEntity *walkAroundEnt, CEntity *targetEnt, int time);
bool Ped_SetFollowPathStatic(CPed *ped);
bool Ped_SetFollowPathDynamic(CPed *ped);
void Ped_ClearFollowPath(CPed *ped);
void Ped_FollowPath(CPed *ped);
void Ped_SetEvasiveStep(CPed *ped, CEntity *reason, uint8 animType);
void Ped_SetEvasiveDive(CPed *ped, CEntity *reason, uint8 onlyRandomJump);
void Ped_PedEvadeCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_SetDie(CPed *ped, int32 animId, float delta, float speed);
void Ped_FinishDieAnimCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_SetDead(CPed *ped);
void Ped_Die(CPed *ped);
void Ped_SetChat(CPed *ped, CEntity *chatWith, uint32 time);
void Ped_Chat(CPed *ped);
void Ped_ClearChat(CPed *ped);
bool Ped_FacePhone(CPed *ped);
bool Ped_MakePhonecall(CPed *ped);
void StartTalkingOnMobileCB(CAnimBlendAssociation *assoc, void *arg);
void FinishTalkingOnMobileCB(CAnimBlendAssociation *assoc, void *arg);
void Ped_SetAnswerMobile(CPed *ped);
void Ped_ClearAnswerMobile(CPed *ped);
void Ped_AnswerMobile(CPed *ped);
void Ped_TeleportImpl(CPed *ped, CVector pos);
void Ped_SetSeekCar(CPed *ped, CVehicle *car, uint32 doorNode);
void Ped_SeekCar(CPed *ped);
bool Ped_CheckForExplosions(CPed *ped, CVector2D *area);
CPed * Ped_CheckForGunShots(CPed *ped);
CPed * Ped_CheckForDeadPeds(CPed *ped);
bool IsPedPointerValid(CPed *pPed);
bool IsPedPointerValid_NotInWorld(CPed *pPed);
bool Ped_IsPointerValid(CEntity *pedEnt);
void Ped_SetPedPositionInCar(CPed *ped);
void Ped_LookForSexyPeds(CPed *ped);
void Ped_LookForSexyCars(CPed *ped);
bool Ped_LookForInterestingNodes(CPed *ped);
void PlayRandomAnimationsFromAnimBlock(CPed *ped, AssocGroupId animGroup, uint32 first, uint32 amount);
void Ped_ClearWaitState(CPed *ped);
void Ped_SetWaitState(CEntity *pedEnt, int32 state, void *time);
void Ped_Wait(CPed *ped);
void Ped_DeleteSunbatheIdleAnimCB(CAnimBlendAssociation *assoc, void *arg);
void Ped_FinishedWaitCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_RestoreHeadingRate(CPed *ped);
void Ped_RestoreHeadingRateCB(CAnimBlendAssociation *assoc, void *arg);
void Ped_FlagToDestroyWhenNextProcessedImpl(CPed *ped);
void Ped_SetSolicit(CPed *ped, uint32 time);
void Ped_Solicit(CPed *ped);
void Ped_SetBuyIceCream(CPed *ped);
void Ped_BuyIceCream(CPed *ped);
bool Ped_PossiblyFindBetterPosToSeekCar(CPed *ped, CVector *pos, CVehicle *veh);
void Ped_SetLeader(CPed *ped, CEntity *leader);
bool Ped_CanPedJumpThis(CPed *ped, CEntity *unused, CVector *damageNormal);
void Ped_SetJump(CPed *ped);
void Ped_FinishLaunchCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_FinishJumpCB(CAnimBlendAssociation *animAssoc, void *arg);
void Ped_FinishHitHeadCB(CAnimBlendAssociation *animAssoc, void *arg);
bool Ped_CanPedDriveOff(CPed *ped);
void Ped_SetRadioStation(CPed *ped);
void Ped_WarpPedIntoCar(CPed *ped, CVehicle *car);
bool Ped_HasAttractor(CPed *ped);
void Ped_SetNewAttraction(CPed *ped, CPedAttractor *pAttractor, const CVector *pos, float heading, float time, int32 qid);
void Ped_AttachPedToEntity(CPed *ped, CEntity *ent, const CVector *offset, uint16 type, float rot, int32 weapon);
void Ped_DettachPedFromEntity(CPed *ped);
void Ped_PositionAttachedPed(CPed *ped);
void Ped_Undress(CPed *ped, const char *name);
void Ped_Dress(CPed *ped);
void Ped_SayTime(CPed *ped, uint16 audio, int32 time);
void Ped_SaveImpl(CPed *ped, uint8 **buf);
void Ped_LoadImpl(CPed *ped, uint8 **buf);
bool Ped_SetupLightingImpl(CPed *ped);
void Ped_RemoveLightingImpl(CPed *ped, bool reset);
//- rouz edit (Claude)

CPed *gapTempPedList[50];
uint16 gnNumTempPedList;

static CColPoint aTempPedColPts[MAX_COLLISION_POINTS];

uint16 Ped_nThreatReactionRangeMultiplier = 1; // rouz edit (Claude)
uint16 Ped_nEnterCarRangeMultiplier = 1; // rouz edit (Claude)

//+ rouz edit (Claude)
bool Ped_bNastyLimbsCheat, Ped_bFannyMagnetCheat, Ped_bPedCheat3;
//- rouz edit (Claude)
CVector2D Ped_ms_vec2DFleePosition; // rouz edit (Claude)


float gfTommyFatness = 1.0f;
void
Ped_Init(CPed *ped, uint32 pedType)
{
	CPhysicalData *ph = PHYS(ped);
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped); ed->m_entClass = ENTCLASS_PED; /* rouz edit (Claude) */
	// Construct the inverse kinematics state now that it lives in the C data struct
	PedIK_Init(&pd->m_pedIK, ped); // rouz edit (Claude)
#ifdef USE_CUTSCENE_SHADOW_FOR_PED
	pd->m_pRTShadow = nil;
#endif
	PV2(pd->m_vecAnimMoveDelta).x = 0.0f;
	PV2(pd->m_vecAnimMoveDelta).y = 0.0f;
	pd->m_fHealth = 100.0f;
	pd->m_fArmour = 0.0f;
	pd->m_nPedType = pedType;
	pd->m_lastSoundStart = 0;
	pd->m_soundStart = 0;
	pd->m_lastQueuedSound = SOUND_NO_SOUND;
	pd->m_queuedSound = SOUND_NO_SOUND;
	pd->m_canTalk = true;

	ed->m_type = ENTITY_TYPE_PED;
	ed->bPedPhysics = true;
	ed->bUseCollisionRecords = true;

	pd->m_objective = OBJECTIVE_NONE;
	pd->m_prevObjective = OBJECTIVE_NONE;
#ifdef FIX_BUGS
	pd->m_objectiveTimer = 0;
#endif
	pd->CharCreatedBy = RANDOM_CHAR;
	pd->m_leader = nil;
	pd->m_pedInObjective = nil;
	pd->m_attractorHeading = 0.0f;
	pd->m_carInObjective = nil;
	pd->m_attractorHeading = 0.0f;
	pd->bInVehicle = false;
	pd->m_pMyVehicle = nil;
	pd->m_pVehicleAnim = nil;
	PVEC(pd->m_vecOffsetSeek).x = 0.0f;
	PVEC(pd->m_vecOffsetSeek).y = 0.0f;
	PVEC(pd->m_vecOffsetSeek).z = 0.0f;
	pd->m_attractor = nil;
	pd->m_positionInQueue = -1;
	pd->m_pedFormation = FORMATION_UNDEFINED;
	pd->m_collidingThingTimer = 0;
	pd->m_nPedStateTimer = 0;
	pd->m_actionX = 0.0f;
	pd->m_actionY = 0.0f;
	pd->m_phoneTalkTimer = 0;
	pd->m_stateUnused = 0;
	pd->m_leaveCarTimer = 0;
	pd->m_getUpTimer = 0;
	pd->m_attackTimer = 0;
	pd->m_timerUnused = 0;
	pd->m_lookTimer = 0;
	pd->m_chatTimer = 0;
	pd->m_shootTimer = 0;
	pd->m_carJackTimer = 0;
	pd->m_duckAndCoverTimer = 0;
	PV2(pd->m_moved) = V2(0.0f, 0.0f);
	pd->m_fRotationCur = 0.0f;
	pd->m_headingRate = 15.0f;
	pd->m_fRotationDest = 0.0f;
	pd->m_vehDoor = CAR_DOOR_LF;
	pd->m_walkAroundType = 0;
	pd->m_pCurrentPhysSurface = nil;
	PVEC(pd->m_vecOffsetFromPhysSurface) = V3(0.0f, 0.0f, 0.0f);
		// Initialise the surface-local carry anchor.
	PVEC(pd->surf_rel_origin) = V3(0.0f, 0.0f, 0.0f);
		pd->m_pSeekTarget = nil;
	PVEC(pd->m_vecSeekPos) = V3(0.0f, 0.0f, 0.0f);
	pd->m_wepSkills = 0;
	pd->m_distanceToCountSeekDone = 1.0f;
	pd->m_acceptableHeadingOffset = 0.1f;
	PVEC(pd->m_followPathDestPos) = V3(0.f, 0.f, 0.f);
	pd->m_followPathAbortDist = 0.0f;
	pd->m_followPathMoveState = PEDMOVE_NONE;
	pd->bRunningToPhone = false;
	pd->m_phoneId = -1;
	pd->m_lastAccident = 0;
	pd->m_fleeFrom = nil;
	PV2(pd->m_fleeFromPos) = V2(0.0f, 0.0f);
	pd->m_fleeTimer = 0;
	pd->m_threatEx = nil;
	PVEC(pd->m_vecSpotToGuard) = V3(0.0f, 0.0f, 0.0f);
	pd->m_radiusToGuard = 0.0f;
	pd->m_nWaitState = WAITSTATE_FALSE;
	pd->m_nWaitTimer = 0;
	pd->m_pCollidingEntity = nil;
	pd->m_nPedState = PED_IDLE;
	pd->m_nLastPedState = PED_NONE;
	pd->m_nMoveState = PEDMOVE_STILL;
#ifdef FIX_BUGS
	pd->m_nPrevMoveState = PEDMOVE_NONE;
#endif
	pd->m_nStoredMoveState = PEDMOVE_NONE;
	pd->m_pFire = nil;
	pd->m_pPointGunAt = nil;
	pd->m_pLookTarget = nil;
	pd->m_fLookDirection = 0.0f;
	pd->m_pCurSurface = nil;
	pd->m_wanderRangeBounds = nil;

	for (int i = 0; i < ARRAY_SIZE(pd->m_pathNodesToGo); i++) {
		pd->m_pathNodesToGo[i] = nil;
	}
	pd->m_nNumPathNodes = 0;
	pd->m_nCurPathNodeId = 0;
	pd->m_nPathDir = 0;
	pd->m_pLastPathNode = nil;
	pd->m_pNextPathNode = nil;
	pd->m_followPathWalkAroundEnt = nil;
	pd->m_followPathTargetEnt = nil;
	pd->m_pathNodeTimer = 0;
	pd->m_pCurPathNode = nil;

	pd->m_threatFlags = 0;
	pd->m_threatCheckTimer = 0;
	pd->m_threatCheckInterval = General_GetRandomNumberInRangeInt(250, 1000);

	pd->m_routeLastPoint = -1;
	pd->m_routeStartPoint = 0;
	pd->m_routePointsPassed = 0;
	pd->m_routeType = 0;

	ph->m_fMass = 70.0f;
	ph->m_fTurnMass = 100.0f;
	ph->m_fAirResistance = 0.4f / ph->m_fMass;
	ph->m_fElasticity = 0.05f;

	pd->m_ceaseAttackTimer = 0;
	pd->m_bodyPartBleeding = -1;

	pd->bIsStanding = false;
	pd->bWasStanding = false;
	pd->bIsAttacking = false;
	pd->bIsPointingGunAt = false;
	pd->bIsLooking = false;
	pd->bKeepTryingToLook = false;
	pd->bIsRestoringLook = false;
	pd->bIsAimingGun = false;

	pd->bIsRestoringGun = false;
	pd->bCanPointGunAtTarget = false;
	pd->bIsTalking = false;
	pd->bIsInTheAir = false;
	pd->bIsLanding = false;
	pd->bIsRunning = false;
	pd->bHitSomethingLastFrame = false;
	pd->bVehEnterDoorIsBlocked = false;

	pd->bCanPedEnterSeekedCar = false;
	pd->bRespondsToThreats = true;
	pd->bRenderPedInCar = true;
	pd->bChangedSeat = false;
	pd->bUpdateAnimHeading = false;
	pd->bBodyPartJustCameOff = false;
	pd->bIsShooting = false;
	pd->bFindNewNodeAfterStateRestore = false;

	pd->bGonnaInvestigateEvent = false;
	pd->bPedIsBleeding = false;
	pd->bStopAndShoot = false;
	pd->bIsPedDieAnimPlaying = false;
	pd->bUsePedNodeSeek = false;
	pd->bObjectiveCompleted = false;
	pd->bScriptObjectiveCompleted = false;

	pd->bKindaStayInSamePlace = false;
	pd->bBeingChasedByPolice = false;
	pd->bNotAllowedToDuck = false;
	pd->bCrouchWhenShooting = false;
	pd->bIsDucking = false;
	pd->bGetUpAnimStarted = false;
	pd->bDoBloodyFootprints = false;
	pd->bFleeAfterExitingCar = false;

	pd->bWanderPathAfterExitingCar = false;
	pd->bIsLeader = false;
	pd->bDontDragMeOutCar = false;
	pd->bWillBeQuickJacked = false;
	pd->bCancelEnteringCar = false;
	pd->bObstacleShowedUpDuringKillObjective = false;
	pd->bDuckAndCover = false;

	pd->bStillOnValidPoly = false;
	pd->bAllowMedicsToReviveMe = true;
	pd->bResetWalkAnims = false;
	pd->bStartWanderPathOnFoot = false;
	pd->bOnBoat = false;
	pd->bBusJacked = false;
	pd->bGonnaKillTheCarJacker = false;
	pd->bFadeOut = false;

	pd->bKnockedUpIntoAir = false;
	pd->bHitSteepSlope = false;
	pd->bCullExtraFarAway = false;
	pd->bClearObjective = false;
	pd->bTryingToReachDryLand = false;
	pd->bCollidedWithMyVehicle = false;
	pd->bRichFromMugging = false;
	pd->bChrisCriminal = false;

	pd->bShakeFist = false;
	pd->bNoCriticalHits = false;
	pd->bVehExitWillBeInstant = false;
	pd->bHasAlreadyBeenRecorded = false;
	pd->bFallenDown = false;
	pd->bDontAcceptIKLookAts = false;
	pd->bReachedAttractorHeadingTarget = false;
	pd->bTurnedAroundOnAttractor = false;
#ifdef KANGAROO_CHEAT
	pd->m_ped_flagI80 = false;
#endif

	pd->bHasAlreadyUsedAttractor = false;
	pd->bHasAlreadyStoleACar = false;
	pd->bCarPassenger = false;
	pd->bFleeWhenStanding = false;
	pd->bGotUpOfMyOwnAccord = false;
	pd->bMiamiViceCop = false;
	pd->bMoneyHasBeenGivenByScript = false;
	pd->bHasBeenPhotographed = false;

	pd->bIsDrowning = false;
	pd->bDrownsInWater = true;
	pd->bWaitForLeaderToComeCloser = false;
	pd->bHeldHostageInCar = false;
	pd->bIsPlayerFriend = true;
	pd->bHeadStuckInCollision = false;
	pd->bDeadPedInFrontOfCar = false;

	pd->m_gangFlags = ~0;

	pd->bStayInCarOnJack = false;

	pd->bDontFight = false;
	pd->bDoomAim = true;
	pd->bCanBeShotInVehicle = true;
	pd->bPushedAlongByCar = false;
	pd->bRemoveMeWhenIGotIntoCar = false;
	pd->bIgnoreThreatsBehindObjects = false;

	pd->bNeverEverTargetThisPed = false;
	pd->bCrouchWhenScared = false;
	pd->bKnockedOffBike = false;
	pd->b158_8 = false;
	pd->bCollectBusFare = false;
	pd->bBoughtIceCream = false;
	pd->bDonePositionOutOfCollision = false;
	pd->bCanAttackPlayerWithCops = false;

	if (General_GetRandomNumber() & 3)
		pd->bHasACamera = false;
	else
		pd->bHasACamera = true;

	if (General_GetRandomNumberInRangeFloat(0.0f, 1.0f) <= 0.95f)
		pd->bCanGiveUpSunbathing = false;
	else
		pd->bCanGiveUpSunbathing = true;

	ph->m_audioEntityId = DMAudio_CreateEntity(AUDIOTYPE_PHYSICAL, ped);
	DMAudio_SetEntityStatus(ph->m_audioEntityId, TRUE);
	pd->m_fearFlags = PedType_GetThreats(pd->m_nPedType);
	pd->m_threatEntity = nil;
	PV2(pd->m_eventOrThreat) = V2(0.0f, 0.0f);
	pd->m_pEventEntity = nil;
	pd->m_fAngleToEvent = 0.0f;
	pd->m_numNearPeds = 0;

	for (int i = 0; i < ARRAY_SIZE(pd->m_nearPeds); i++) {
		pd->m_nearPeds[i] = nil;
	}
	pd->m_maxWeaponTypeAllowed = WEAPONTYPE_UNARMED;
	pd->m_currentWeapon = WEAPONTYPE_UNARMED;
	pd->m_storedWeapon = WEAPONTYPE_UNIDENTIFIED;
	pd->m_delayedWeapon = WEAPONTYPE_UNIDENTIFIED;

	for(int i = 0; i < TOTAL_WEAPON_SLOTS; i++) {
		CWeaponData *weapon = &pd->m_weapons[i]; // rouz edit (Claude)
		weapon->m_eWeaponType = WEAPONTYPE_UNARMED;
		weapon->m_eWeaponState = WEAPONSTATE_READY;
		weapon->m_nAmmoInClip = 0;
		weapon->m_nAmmoTotal = 0;
		weapon->m_nTimer = 0;
	}

	pd->m_curFightMove = pd->m_lastFightMove = FIGHTMOVE_IDLE;
	Ped_GiveWeapon(ped, WEAPONTYPE_UNARMED, 0, true);
	pd->m_wepAccuracy = 60;
	pd->m_lastWepDam = -1;
	pd->m_lastDamEntity = nil;
	pd->m_attachedTo = nil;
	pd->m_attachWepAmmo = 0;
	pd->m_collPoly.valid = false;
	pd->m_fCollisionSpeed = 0.0f;
	pd->m_wepModelID = -1;
	uint16 random = General_GetRandomNumber();
	pd->m_nPedMoney = random % 25;
	if (pd->m_nPedMoney == 23)
		pd->m_nPedMoney = 400;
	pd->m_bleedCounter = 0;
	pd->m_nExtendedRangeTimer = 0;
	pd->m_vehicleInAccident = nil;
	pd->m_attractor = nil;
	pd->m_positionInQueue = -1;
	pd->m_pWeaponModel = nil;
	pd->m_delayedSoundID = -1;
	pd->m_delayedSoundTimer = 0;
	Population_UpdatePedCount((ePedType)pd->m_nPedType, false); // rouz edit (ChatGPT)
	pd->m_lastComment = UINT32_MAX;
}
void
Ped_Destruct(CPed *ped)
{
	CPhysicalData *ph = PHYS(ped);
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped); ed->m_entClass = ENTCLASS_PED; /* rouz edit (Claude) */
#ifdef USE_CUTSCENE_SHADOW_FOR_PED
	if ( pd->m_pRTShadow ) {
		// Destroy and release the ped cutscene shadow without invoking C++ delete.
		// Use the C shadow operation with its canonical record and explicit lifecycle
		CutsceneShadow_Deinit(pd->m_pRTShadow);
		free(pd->m_pRTShadow);
	}
#endif
	World_Remove((CEntity*)ped);
	if (pd->m_attractor)
		PedAttractorManager_DeRegisterPed(ped, pd->m_attractor);
		// Access raw storage through the C store or pool API
	Radar_ClearBlipForEntity(BLIP_CHAR, CPool_GetIndex(Pools_GetPedPool(), ped));
		if ((pd->bInVehicle && pd->m_pMyVehicle)){
		uint8 door_flag = GetCarDoorFlag(pd->m_vehDoor);
		if (VEH(pd->m_pMyVehicle)->pDriver == ped)
			VEH(pd->m_pMyVehicle)->pDriver = nil;
		else {
			// FIX: Passenger counter now being decreased after removing ourself from vehicle.
			Vehicle_RemovePassenger((CVehicle*)pd->m_pMyVehicle, ped);
		}
		if (pd->m_nPedState == PED_EXIT_CAR || pd->m_nPedState == PED_DRAG_FROM_CAR)
			VEH(pd->m_pMyVehicle)->m_nGettingOutFlags &= ~door_flag;
		pd->bInVehicle = false;
		pd->m_pMyVehicle = nil;
	} else if (PedLogic_EnteringCar(PED(ped))) {
		Ped_QuitEnteringCar(ped);
	}
	if (pd->m_pFire)
		Fire_Extinguish(pd->m_pFire);

	Ped_ClearWeapons(ped);
	if (pd->bCarPassenger)
		Population_nTotalCarPassengerPeds--; // rouz edit (ChatGPT)
	if (pd->bMiamiViceCop)
		Population_numMiamiViceCops--; // rouz edit (ChatGPT)
	Population_UpdatePedCount((ePedType)pd->m_nPedType, true); // rouz edit (ChatGPT)
	DMAudio_DestroyEntity(ph->m_audioEntityId);

	// Because of the nature of ped lists in GTA, it can sometimes be outdated.
	// Remove ourself from nearPeds list of the Peds in our nearPeds list.
#ifdef FIX_BUGS
	for(int i = 0; i < pd->m_numNearPeds; i++) {
		CPed *nearPed = pd->m_nearPeds[i];
		assert(nearPed != nil);
		if (!Ped_IsPointerValid((CEntity*)nearPed))
			continue;

		for(int j = 0; j < PED(nearPed)->m_numNearPeds;) {
			assert(j == ARRAY_SIZE(pd->m_nearPeds) - 1 || PED(nearPed)->m_nearPeds[j] || !PED(nearPed)->m_nearPeds[j+1]); // ensure nil comes after nil

			if (PED(nearPed)->m_nearPeds[j] == ped) {
				for (int k = j; k < ARRAY_SIZE(pd->m_nearPeds) - 1; k++) {
					PED(nearPed)->m_nearPeds[k] = PED(nearPed)->m_nearPeds[k + 1];
					PED(nearPed)->m_nearPeds[k + 1] = nil;
				}
				PED(nearPed)->m_nearPeds[ARRAY_SIZE(pd->m_nearPeds) - 1] = nil;
				PED(nearPed)->m_numNearPeds--;
			} else
				j++;
		}
	}
#endif
}

void
Ped_Initialise(void)
{
	debug("Initialising CPed...\n");
	PedType_Initialise();
	Ped_LoadFightData();
	Ped_SetAnimOffsetForEnterOrExitVehicle();
	debug("CPed ready\n");
}

void
Ped_SetModelIndexImpl(CPed *ped, uint32 mi)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	Entity_SetModelIndexImpl((CEntity*)ped, mi);
	RpAnimBlendClumpInit(((RpClump*)ed->m_rwObject));
	RpAnimBlendClumpFillFrameArray(((RpClump*)ed->m_rwObject), pd->m_pFrames);
	PedModelInfoC *modelInfo = (PedModelInfoC *)((CBaseModelInfoData*)ModelRegistry_Get(ed->m_modelIndex)); // rouz edit (ChatGPT)
	Ped_SetPedStats(ped, modelInfo->m_pedStatType);
	pd->m_headingRate = pd->m_pedStats->m_headingChangeRate;
	pd->m_animGroup = (AssocGroupId) modelInfo->m_animGroup;
	// Use the complete C animation manager at the original call boundary
	AnimManager_AddAnimation(((RpClump*)ed->m_rwObject), pd->m_animGroup, ANIM_STD_IDLE);

	if (!Ped_CanUseTorsoWhenLooking(ped))
		pd->m_pedIK.m_flags |= PEDIK_LOOKAROUND_HEAD_ONLY;

	(*RPANIMBLENDCLUMPDATA(ed->m_rwObject))->velocity2d = &PV2(pd->m_vecAnimMoveDelta);

	if(modelInfo->m_hitColModel == nil) // rouz edit (Claude)
		PedModelInfo_CreateHitColModelSkinned(modelInfo, ((RpClump*)ed->m_rwObject));

	Entity_UpdateRpHAnimImpl((CEntity*)ped);
#ifdef USE_CUTSCENE_SHADOW_FOR_PED
	if (!pd->m_pRTShadow)
	{
		// Allocate the ped cutscene shadow without invoking C++ new.
		pd->m_pRTShadow = (CutsceneShadow*)malloc(sizeof(CutsceneShadow));
		assert(pd->m_pRTShadow);
		// Use the C shadow operation with its canonical record and explicit lifecycle
		CutsceneShadow_Init(pd->m_pRTShadow);
		// Use the C shadow operation with its canonical record and explicit lifecycle
		CutsceneShadow_Create(pd->m_pRTShadow,ed->m_rwObject, 10, 1, 1, 1);
		//CutsceneShadow_Create(m_pRTShadow,m_rwObject, 8, 0, 0, 0);
	}
#endif
}

void
Ped_SetPedStats(CPed *ped, int32 pedStat)
{
	CPedData *pd = PED(ped);
	pd->m_pedStats = PedStats_records[pedStat];
}

void
Ped_DeleteRwObjectImpl(CPed *ped)
{
	Entity_DeleteRwObjectImpl((CEntity*)ped);
}

void
Ped_BuildPedLists(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if ((((*Timer_GetFrameCounter()) + ed->m_randomSeed) % 16) == 0) {
		CVector centre = BoundCentre(ped);
		int deadsRegistered = 0;
		CRect rect = Rect_Make(centre.x - 20.f * Ped_nThreatReactionRangeMultiplier,
			centre.y - 20.f * Ped_nThreatReactionRangeMultiplier,
			centre.x + 20.f * Ped_nThreatReactionRangeMultiplier,
			centre.y + 20.f * Ped_nThreatReactionRangeMultiplier);
		int xstart = World_GetSectorIndexX(rect.left);
		int ystart = World_GetSectorIndexY(rect.top);
		int xend = World_GetSectorIndexX(rect.right);
		int yend = World_GetSectorIndexY(rect.bottom);
		gnNumTempPedList = 0;

		for(int y = ystart; y <= yend; y++) {
			for(int x = xstart; x <= xend; x++) {
				for (CPtrNode *pedPtrNode = World_GetSector(x,y)->m_lists[ENTITYLIST_PEDS].first; pedPtrNode; pedPtrNode = pedPtrNode->next) {
					CPed *otherPed = (CPed*)pedPtrNode->item;
					if (otherPed != ped && (!PED(otherPed)->bInVehicle || (PED(otherPed)->m_pMyVehicle && (VEH(PED(otherPed)->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BIKE)))) {

						if (Ped_nThreatReactionRangeMultiplier * 30.0f > VMag2D(VSub(POS(otherPed), POS(ped)))) { // rouz edit (Claude)
							if (PED(otherPed)->m_nPedState == PED_DEAD) {
								if (deadsRegistered > 3)
									continue;
								deadsRegistered++;
							}
#ifdef FIX_BUGS
							// If the gap ped list is full, sort it and truncate it
							// before pushing more unsorted peds
							if( gnNumTempPedList == ARRAY_SIZE(gapTempPedList) - 1 )
							{
								gapTempPedList[gnNumTempPedList] = nil;
								Ped_SortPeds(ped, gapTempPedList, 0, (gnNumTempPedList - 1));
								gnNumTempPedList = ARRAY_SIZE(pd->m_nearPeds);
							}
#endif

							gapTempPedList[gnNumTempPedList] = otherPed;
							gnNumTempPedList++;
							// NOTE: We cannot absolutely fill the gap list, as the list is null-terminated before being passed to SortPeds
							assert(gnNumTempPedList < ARRAY_SIZE(gapTempPedList));
						}
					}
				}
			}
		}
		gapTempPedList[gnNumTempPedList] = nil;
		Ped_SortPeds(ped, gapTempPedList, 0, (gnNumTempPedList - 1));
		for (pd->m_numNearPeds = 0; pd->m_numNearPeds < ARRAY_SIZE(pd->m_nearPeds); pd->m_numNearPeds++) {
			CPed *otherPed = gapTempPedList[pd->m_numNearPeds];
			if (!otherPed)
				break;

			pd->m_nearPeds[pd->m_numNearPeds] = otherPed;
		}
		for (int pedToClear = pd->m_numNearPeds; pedToClear < ARRAY_SIZE(pd->m_nearPeds); pedToClear++)
			pd->m_nearPeds[pedToClear] = nil;
	}

	for(int i = 0; i < ARRAY_SIZE(pd->m_nearPeds); ) {
		bool removePed = false;
		if (pd->m_nearPeds[i]) {
			if (Ped_IsPointerValid((CEntity*)pd->m_nearPeds[i])) {
				float distSqr = VMagSqr2D(VSub(POS(ped), POS(pd->m_nearPeds[i]))); // rouz edit (Claude)
				if (distSqr > sq(Ped_nThreatReactionRangeMultiplier * 30.f)) {
					removePed = true;
				}
			} else {
				removePed = true;
			}
		}

		assert(i == ARRAY_SIZE(pd->m_nearPeds) - 1 || pd->m_nearPeds[i] || !pd->m_nearPeds[i+1]); // ensure nil comes after nil

		if (removePed) {
			// If we arrive here, the ped we're checking isn't "near", so we should remove it.
			for (int j = i; j < ARRAY_SIZE(pd->m_nearPeds) - 1; j++) {
				pd->m_nearPeds[j] = pd->m_nearPeds[j + 1];
				pd->m_nearPeds[j + 1] = nil;
			}
			pd->m_nearPeds[ARRAY_SIZE(pd->m_nearPeds) - 1] = nil;
			pd->m_numNearPeds--;
		} else
			i++;
	}
}

bool
Ped_OurPedCanSeeThisOne(CPed *ped, CEntity *target, bool shootablesDoBlock)
{
	CColPoint colpoint;
	CEntity *ent;

	CVector2D dist = V2Sub(V2Of(POS(target)), V2Of(POS(ped))); // rouz edit (Claude)

	// Delegate the facing and distance checks to the C implementation
	if (!PedLogic_TargetInViewRange(dist.x, dist.y, FWD(ped).x, FWD(ped).y))
		return false;

	// Check line of sight from head
	return !ProcessLineOfSight(VAdd(POS(ped), V3(0.f, 0.f, 1.f)), VAdd(POS(target), V3(0.f, 0.f, 1.f)), &colpoint, &ent, true, false, false, shootablesDoBlock, false, false, false, shootablesDoBlock); // rouz edit (Claude)
}

// Some kind of binary sort
void
Ped_SortPeds(CPed *ped, CPed **list, int min, int max)
{
	// Delegate to the C implementation
	PedLogic_SortPedsByDistance(POS(ped).x, POS(ped).y, POS(ped).z, (void**)list, min, max);
}

void
Ped_SetMoveState(CEntity *pedEnt, int32 state)
{
	CPed *ped = (CPed*)pedEnt;
	CPedData *pd = PED(ped);
	pd->m_nMoveState = state;
}

void
Ped_SetMoveAnimImpl(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (pd->m_nStoredMoveState == pd->m_nMoveState || !Ped_IsPedInControl((CEntity*)ped) || pd->m_attachedTo)
		return;

	if (pd->m_nMoveState == PEDMOVE_NONE) {
		pd->m_nStoredMoveState = PEDMOVE_NONE;
		return;
	}

	AssocGroupId animGroupToUse;
	if (pd->m_leader && Ped_IsPlayer((CEntity*)pd->m_leader))
		animGroupToUse = ASSOCGRP_PLAYER;
	else
		animGroupToUse = pd->m_animGroup;

	// Use the complete C animation plugin API with explicit overload and render arguments
	CAnimBlendAssociation *animAssoc = RpAnimBlendClumpGetFirstAssociationWithMask(((RpClump*)ed->m_rwObject), ASSOC_BLOCK);
	if (!animAssoc) {
		animAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_FIGHT_IDLE);
		if (!animAssoc)
			animAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_MELEE_IDLE_FIGHTMODE);

		if (animAssoc && pd->m_nPedState == PED_FIGHT)
			return;

		if (animAssoc) {
			CAnimBlendAssociation *idleAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_IDLE);
			if (!idleAssoc || idleAssoc->blendDelta <= 0.0f) {
				animAssoc->flags |= ASSOC_DELETEFADEDOUT;
				// Use the complete C animation manager at the original call boundary
				animAssoc = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), animGroupToUse, ANIM_STD_IDLE, 8.0f);
			}
		}
	}
	if (!animAssoc) {
		animAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_IDLE_TIRED);
		if (animAssoc)
			if (pd->m_nWaitState == WAITSTATE_STUCK || pd->m_nWaitState == WAITSTATE_FINISH_FLEE)
				return;

		if (animAssoc) {
			CAnimBlendAssociation *idleAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_IDLE);
			if (!idleAssoc || idleAssoc->blendDelta <= 0.0f) {
				animAssoc->flags |= ASSOC_DELETEFADEDOUT;
				// Use the complete C animation manager at the original call boundary
				animAssoc = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), animGroupToUse, ANIM_STD_IDLE, 4.0f);
			}
		}
	}
	if (!animAssoc) {
		pd->m_nStoredMoveState = pd->m_nMoveState;
		if (pd->m_nMoveState == PEDMOVE_WALK || pd->m_nMoveState == PEDMOVE_RUN || pd->m_nMoveState == PEDMOVE_SPRINT) {
			// Use the complete C animation plugin API with explicit overload and render arguments
			for (CAnimBlendAssociation *assoc = RpAnimBlendClumpGetFirstAssociationWithMask(((RpClump*)ed->m_rwObject), ASSOC_PARTIAL);
				// Use the complete C animation plugin API with explicit overload and render arguments
				assoc; assoc = RpAnimBlendGetNextAssociationWithMask(assoc, ASSOC_PARTIAL)) {

				if (!(assoc->flags & ASSOC_FADEOUTWHENDONE)) {
					assoc->blendDelta = -2.0f;
					assoc->flags |= ASSOC_DELETEFADEDOUT;
				}
			}

			Ped_ClearAimFlag(ped);
			Ped_ClearLookFlag(ped);
		}

		// The animation for the move state is chosen in C
		int moveAnim;
		float moveBlendRate;
		if (PedLogic_MoveAnimForState(pd->m_nMoveState, pd->m_nPedState == PED_FLEE_ENTITY, &moveAnim, &moveBlendRate))
			animAssoc = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), animGroupToUse, (AnimationId)moveAnim, moveBlendRate);

		if (animAssoc) {
			if (pd->m_leader) {
				CAnimBlendAssociation *walkAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ENT(pd->m_leader)->m_rwObject), ANIM_STD_WALK);
				if (!walkAssoc)
					walkAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ENT(pd->m_leader)->m_rwObject), ANIM_STD_RUN);

				if (!walkAssoc)
					walkAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ENT(pd->m_leader)->m_rwObject), ANIM_STD_RUNFAST);

				if (walkAssoc) {
					animAssoc->speed = walkAssoc->speed;
				} else {
					animAssoc->speed = PedLogic_MoveAnimSpeed(pd->CharCreatedBy == MISSION_CHAR, ed->m_randomSeed, MYRAND_MAX);

				}
			} else {
				animAssoc->speed = PedLogic_MoveAnimSpeed(pd->CharCreatedBy == MISSION_CHAR, ed->m_randomSeed, MYRAND_MAX);
			}
		}
	}
}

void
Ped_StopNonPartialAnims(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CAnimBlendAssociation *assoc;

	for (assoc = RpAnimBlendClumpGetFirstAssociation(((RpClump*)ed->m_rwObject)); assoc; assoc = RpAnimBlendGetNextAssociation(assoc)) {
		// Use the complete C association at the original native operation boundary
		if (!AnimAssociation_IsPartial(assoc))
			assoc->flags &= ~ASSOC_RUNNING;
	}
}

void
Ped_RestartNonPartialAnims(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CAnimBlendAssociation *assoc;

	for (assoc = RpAnimBlendClumpGetFirstAssociation(((RpClump*)ed->m_rwObject)); assoc; assoc = RpAnimBlendGetNextAssociation(assoc)) {
		// Use the complete C association at the original native operation boundary
		if (!AnimAssociation_IsPartial(assoc))
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetRun(assoc);
	}
}

void
Ped_SetStoredState(CPed *ped)
{
	// Delegate to the C implementation
	PedLogic_SetStoredState(PED(ped));
}

void
Ped_RestorePreviousState(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (!Ped_CanSetPedState((CEntity*)ped) || pd->m_nPedState == PED_FALL)
		return;

	if (pd->m_nPedState == PED_GETUP && !pd->bGetUpAnimStarted)
		return;

	if ((pd->bInVehicle && pd->m_pMyVehicle)) {
		Ped_SetPedState((CEntity*)ped, PED_DRIVING);
		pd->m_nLastPedState = PED_NONE;
	} else {
		if (pd->m_nLastPedState == PED_NONE) {
			if (!Ped_IsPlayer((CEntity*)ped) && pd->CharCreatedBy != MISSION_CHAR && pd->m_objective == OBJECTIVE_NONE) {
				if (Ped_SetWanderPath(ped, (General_GetRandomNumber() & 7)) != 0)
					return;
			}
			Ped_SetIdle((CEntity*)ped);
			return;
		}

		switch (pd->m_nLastPedState) {
			case PED_IDLE:
				Ped_SetIdle((CEntity*)ped);
				break;
			case PED_WANDER_PATH:
				Ped_SetPedState((CEntity*)ped, PED_WANDER_PATH);
				pd->bIsRunning = false;
				if (pd->bFindNewNodeAfterStateRestore) {
					if (pd->m_pNextPathNode) {
						CVector nextNode = TakeWidthWander(pd->m_pNextPathNode, ed->m_randomSeed);
						CVector diff = VSub(nextNode, POS(ped)); // rouz edit (Claude)
						if (VMagSqr(diff) < sq(7.0f)) {
							Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
							break;
						}
					}
				}
				Ped_SetWanderPath(ped, (pd->m_nPedState == PED_FOLLOW_PATH ? pd->m_nPathDir : General_GetRandomNumber() & 7));
				break;
			default:
				Ped_SetPedState((CEntity*)ped, pd->m_nLastPedState);
				Ped_SetMoveState((CEntity*)ped, (eMoveState) pd->m_nPrevMoveState);
				break;
		}
		pd->m_nLastPedState = PED_NONE;
	}
}

uint32
Ped_ScanForThreats(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	int fearFlags = pd->m_fearFlags;
	CVector ourPos = POS(ped);
	float closestPedDist = 60.0f;
	CVector2D explosionPos = V2Of(POS(ped));
	if (fearFlags & PED_FLAG_EXPLOSION && Ped_CheckForExplosions(ped, &explosionPos)) {
		PV2(pd->m_eventOrThreat) = explosionPos;
		return PED_FLAG_EXPLOSION;
	}

	if (fearFlags & PED_FLAG_GUN) {
		CPed *shooter = Ped_CheckForGunShots(ped);
		if (shooter && PedLogic_ShooterIsThreat(pd->m_nPedType, PED(shooter)->m_nPedType)) {
			if (!Ped_IsGangMember(ped)) {
				pd->m_threatEntity = (CEntity*)shooter; // rouz edit (Claude)
				References_RegisterReference((CEntity*)pd->m_threatEntity, ((CEntity**)&pd->m_threatEntity));
				return PED_FLAG_GUN;
			}

			if (PedLogic_GangFearsShooter((PedType_GetFlag(PED(shooter)->m_nPedType) & fearFlags) != 0, pd->m_nPedType == PEDTYPE_GANG5)) {
				if (pd->m_threatEntity)
					References_CleanUpOldReference((CEntity*)pd->m_threatEntity, (&pd->m_threatEntity));
				pd->m_threatEntity = (CEntity*)shooter; // rouz edit (Claude)
				References_RegisterReference((CEntity*)pd->m_threatEntity, ((CEntity**)&pd->m_threatEntity));
				return PedType_GetFlag(PED(shooter)->m_nPedType);
			}
		}
	}

	CPed *deadPed;
	if (fearFlags & PED_FLAG_DEADPEDS && pd->CharCreatedBy != MISSION_CHAR
		&& (deadPed = Ped_CheckForDeadPeds(ped)) != nil && VMagSqr(VSub(POS(deadPed), ourPos)) < sq(20.0f)
#ifdef FIX_BUGS
		&& !PHYS(deadPed)->bIsInWater
#endif
		) {
		pd->m_pEventEntity = (CEntity*)deadPed; // rouz edit (Claude)
		References_RegisterReference((CEntity*)pd->m_pEventEntity, ((CEntity **) &pd->m_pEventEntity));
		return PED_FLAG_DEADPEDS;
	} else {
		uint32 flagsOfNearPed = 0;

		CPed *pedToFearFrom = nil;
		bool weSawOurEnemy = false;
		bool weMaySeeOurEnemy = false;
		float closestEnemyDist = 60.0f;
		if (((*Timer_GetFrameCounter()) + (uint8)ed->m_randomSeed + 16) & 4) {

			for (int i = 0; i < pd->m_numNearPeds; ++i) {
				if (pd->CharCreatedBy == RANDOM_CHAR && PED(pd->m_nearPeds[i])->CharCreatedBy == MISSION_CHAR && !Ped_IsPlayer((CEntity*)pd->m_nearPeds[i])) {
						continue;
				}

				// BUG: Putting this here will result in returning the flags of farthest ped to us, since m_nearPeds is sorted by distance.
				// 		Fixed at the bottom of the function.
				flagsOfNearPed = PedType_GetFlag(PED(pd->m_nearPeds[i])->m_nPedType);

				if (flagsOfNearPed & fearFlags) {
					if (PED(pd->m_nearPeds[i])->m_fHealth > 0.0f) {
						if (Ped_OurPedCanSeeThisOne(ped, (CEntity*)pd->m_nearPeds[i], (!!pd->bIgnoreThreatsBehindObjects))) { // rouz edit (Claude)
							if (PED(pd->m_nearPeds[i])->m_nPedState == PED_ATTACK) {
								if (PED(pd->m_nearPeds[i])->m_pedInObjective == ped) {

									float enemyDistSqr = VMagSqr2D(VSub(POS(pd->m_nearPeds[i]), ourPos)); // rouz edit (Claude)
									if (sq(closestEnemyDist) > enemyDistSqr) {
										float enemyDist = Sqrt(enemyDistSqr);
										weSawOurEnemy = true;
										closestPedDist = enemyDist;
										closestEnemyDist = enemyDist;
										pedToFearFrom = pd->m_nearPeds[i];
									}
								}
							} else {
								float nearPedDistSqr = VMagSqr2D(VSub(POS(pd->m_nearPeds[i]), ourPos)); // rouz edit (Claude)
								if (sq(closestPedDist) > nearPedDistSqr && !weSawOurEnemy) {
									closestPedDist = Sqrt(nearPedDistSqr);
									pedToFearFrom = pd->m_nearPeds[i];
								}
							}
						} else if (!weSawOurEnemy) {
							CPed *nearPed = pd->m_nearPeds[i];
							if (PED(nearPed)->m_nPedState == PED_ATTACK) {
								CColPoint foundCol;
								CEntity *foundEnt;

								// We don't see him yet but he's behind a ped, vehicle or object
								if (!ProcessLineOfSight(ourPos, POS(nearPed), &foundCol, &foundEnt, true, false, false, !!pd->bIgnoreThreatsBehindObjects, false, false, false, false)) {

									if (PED(nearPed)->m_pedInObjective == ped) {
										float enemyDistSqr = VMagSqr2D(VSub(POS(pd->m_nearPeds[i]), ourPos)); // rouz edit (Claude)
										if (sq(closestEnemyDist) > enemyDistSqr) {
											float enemyDist = Sqrt(enemyDistSqr);
											weMaySeeOurEnemy = true;
											closestPedDist = enemyDist;
											closestEnemyDist = enemyDist;
											pedToFearFrom = pd->m_nearPeds[i];
										}
									} else if (!Weapon_IsTypeMelee(PedWeapon(nearPed)) && !weMaySeeOurEnemy) {
										float nearPedDistSqr = VMagSqr2D(VSub(POS(pd->m_nearPeds[i]), ourPos)); // rouz edit (Claude)
										if (sq(closestPedDist) > nearPedDistSqr) {
											weMaySeeOurEnemy = true;
											closestPedDist = Sqrt(nearPedDistSqr);
											pedToFearFrom = pd->m_nearPeds[i];
										}
									}
								}
							}
						}
					}
				}
			}
		}

		int16 lastVehicle;
		CEntity* vehicles[8];
		World_FindObjectsInRangeP(&ourPos, 20.0f, true, &lastVehicle, 6, vehicles, false, true, false, false, false);
		CVehicle* foundVeh = nil;
		for (int i = 0; i < lastVehicle; i++) {
			CVehicle* nearVeh = (CVehicle*)vehicles[i];

			CPed *driver = VEH(nearVeh)->pDriver;
			if (driver) {

				// BUG: Same bug as above. Fixed at the bottom of function.
				flagsOfNearPed = PedType_GetFlag(PED(driver)->m_nPedType);
				if (flagsOfNearPed & fearFlags) {

					if (PED(driver)->m_fHealth > 0.0f && Ped_OurPedCanSeeThisOne(ped, (CEntity*)(VEH(nearVeh)->pDriver), false)) { // rouz edit (Claude)
						// FIX: Taken from VC
#ifdef FIX_BUGS
						float driverDistSqr = VMagSqr2D(VSub(POS(driver), ourPos)); // rouz edit (Claude)
#else
						float driverDistSqr = VMagSqr((V2Of(ourPos) - explosionPos));
#endif
						if (sq(closestPedDist) > driverDistSqr) {
							closestPedDist = Sqrt(driverDistSqr);
							pedToFearFrom = VEH(nearVeh)->pDriver;
						}
					}
				}
			}
		}
		pd->m_threatEntity = (CEntity*)pedToFearFrom; // rouz edit (Claude)
		if (pd->m_threatEntity)
			References_RegisterReference((CEntity*)pd->m_threatEntity, ((CEntity **) &pd->m_threatEntity));

#ifdef FIX_BUGS
		if (pedToFearFrom)
			flagsOfNearPed = PedType_GetFlag(PED(((CPed*)pd->m_threatEntity))->m_nPedType);
		else
			flagsOfNearPed = 0;
#endif

		return flagsOfNearPed;
	}
}

void
Ped_ScanForDelayedResponseThreats(CPed *ped)
{
	CPedData *pd = PED(ped);
	if (pd->m_threatFlags)
		return;

	pd->m_threatEntity = nil;
	pd->m_pEventEntity = nil;
	pd->m_threatFlags = Ped_ScanForThreats(ped);
	if (pd->m_threatFlags) {
		if (pd->m_threatEntity || pd->m_pEventEntity) {
			pd->m_threatCheckTimer = (*Timer_GetTimeInMilliseconds()) + pd->m_threatCheckInterval;
			return;
		}
		pd->m_threatFlags = 0;
	}
	pd->m_threatCheckTimer = 0;
}

void
Ped_CheckThreatValidity(CPed *ped)
{
	CPedData *pd = PED(ped);
	// Delegate to the C implementation
	PedLogic_CheckThreatValidity(PED(ped), pd->m_threatEntity && !IsEntityPointerValid(pd->m_threatEntity), pd->m_pEventEntity && !IsEntityPointerValid(pd->m_pEventEntity));
}

bool
Ped_CanUseTorsoWhenLooking(CPed *ped)
{
	// Delegate to the C implementation
	return PedLogic_CanUseTorsoWhenLooking(PED(ped));
}

void
Ped_SetLookFlagAngle(CPed *ped, float direction, bool keepTryingToLook, bool cancelPrevious)
{
	// Delegate to the C implementation
	PedLogic_SetLookFlagDirection(PED(ped), (*Timer_GetTimeInMilliseconds()), direction, keepTryingToLook, cancelPrevious);
}

void
Ped_SetLookFlagEntity(CPed *ped, CEntity *target, bool keepTryingToLook, bool cancelPrevious)
{
	CPedData *pd = PED(ped);
	if (pd->m_lookTimer < (*Timer_GetTimeInMilliseconds()) || cancelPrevious) {
		pd->bIsLooking = true;
		pd->bIsRestoringLook = false;
		pd->m_pLookTarget = target;
		References_RegisterReference((CEntity*)pd->m_pLookTarget, ((CEntity**)&pd->m_pLookTarget));
		pd->m_fLookDirection = 999999.0f;
		pd->m_lookTimer = 0;
		pd->bKeepTryingToLook = keepTryingToLook;
		if (Ped_CanUseTorsoWhenLooking(ped)) {
			pd->m_pedIK.m_flags &= ~PEDIK_LOOKAROUND_HEAD_ONLY;
		}
	}
}

void
Ped_ClearLookFlag(CPed *ped)
{
	CPedData *pd = PED(ped);
	if (pd->bIsLooking) {
		pd->bIsLooking = false;
		pd->bIsRestoringLook = true;
		pd->bShakeFist = false;

		if (Ped_CanUseTorsoWhenLooking(ped))
			pd->m_pedIK.m_flags &= ~PEDIK_LOOKAROUND_HEAD_ONLY;

		if (Ped_IsPlayer((CEntity*)ped))
			pd->m_lookTimer = (*Timer_GetTimeInMilliseconds()) + 2000;
		else
			pd->m_lookTimer = (*Timer_GetTimeInMilliseconds()) + 4000;

		if (pd->m_nPedState == PED_LOOK_HEADING || pd->m_nPedState == PED_LOOK_ENTITY) {
			Ped_ClearLook(ped);
		}
	}
}

void
Ped_MoveHeadToLook(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	CVector lookPos;

	if (pd->m_lookTimer && (*Timer_GetTimeInMilliseconds()) > pd->m_lookTimer) {
		Ped_ClearLookFlag(ped);
	}

	if (pd->bIsLooking || pd->bIsRestoringLook)
		if (!Ped_CanUseTorsoWhenLooking(ped))
			pd->m_pedIK.m_flags |= PEDIK_LOOKAROUND_HEAD_ONLY;

	if (pd->m_pLookTarget) {
		if ((ENT(pd->m_pLookTarget)->m_type == ENTITY_TYPE_PED)) {
			PedIK_GetComponentPosition(&PED(((CPed*)pd->m_pLookTarget))->m_pedIK, (RwV3d*)(&lookPos), PED_MID); // rouz edit (Claude)
		} else {
			lookPos = POS(pd->m_pLookTarget);
		}

		if (!PedIK_LookAtPosition((CPedIKData*)&pd->m_pedIK, &lookPos)) {
			if (!pd->bKeepTryingToLook) {
				Ped_ClearLookFlag(ped);
			}
			return;
		}

		if (!pd->bShakeFist || pd->bIsAimingGun || pd->bIsRestoringGun)
			return;

		if (pd->m_nPedState == PED_ANSWER_MOBILE)
			return;

		if (pd->m_lookTimer - (*Timer_GetTimeInMilliseconds()) >= 1000)
			return;

		bool handFreeToMove = false;
		if (!Weapon_IsType2Handed((PedWeapon(ped))->m_eWeaponType) && PedWeapon(ped)->m_eWeaponType != WEAPONTYPE_ROCKETLAUNCHER)
			handFreeToMove = true;

		// Delegate the choice of animation to the C implementation
		bool targetIsPed = (ENT(pd->m_pLookTarget)->m_type == ENTITY_TYPE_PED);
		AnimationId animToPlay = (AnimationId)PedLogic_ChooseFistShakeAnim(Ped_IsPlayer((CEntity*)ped), handFreeToMove, targetIsPed, pd->m_pedStats->m_temper,
			targetIsPed && PED(((CPed*)pd->m_pLookTarget))->m_nPedType == PEDTYPE_COP, !targetIsPed && ENT(pd->m_pLookTarget)->m_modelIndex == MI_POLICE);

		if (animToPlay != ANIM_STD_NUM) {
			// Use the complete C animation manager at the original call boundary
			CAnimBlendAssociation *newAssoc = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, animToPlay, 4.0f);

			if (newAssoc) {
				newAssoc->flags |= ASSOC_FADEOUTWHENDONE;
				newAssoc->flags |= ASSOC_DELETEFADEDOUT;
			}
		}
		pd->bShakeFist = false;
	} else if (pd->m_fLookDirection == 999999.0f) {
		Ped_ClearLookFlag(ped);
	} else if (!PedIK_LookInDirection((CPedIKData*)&pd->m_pedIK, pd->m_fLookDirection, 0.0f)) {
		if (!pd->bKeepTryingToLook)
			Ped_ClearLookFlag(ped);
	}
}

void
Ped_RestoreHeadPosition(CPed *ped)
{
	CPedData *pd = PED(ped);
	if(!Ped_CanUseTorsoWhenLooking(ped))
		pd->m_pedIK.m_flags |= PEDIK_LOOKAROUND_HEAD_ONLY;

	if (PedIK_RestoreLookAt((CPedIKData*)&pd->m_pedIK)) {
		pd->bIsRestoringLook = false;
		if(Ped_CanUseTorsoWhenLooking(ped))
			pd->m_pedIK.m_flags &= ~PEDIK_LOOKAROUND_HEAD_ONLY;
	}
}

void
Ped_SetAimFlagAngle(CPed *ped, float angle)
{
	CPedData *pd = PED(ped);
	pd->bIsAimingGun = true;
	pd->bIsRestoringGun = false;
	pd->m_fLookDirection = angle;
	pd->m_lookTimer = 0;
	pd->m_pLookTarget = nil;
	pd->m_pSeekTarget = nil;

	if (pd->bIsDucking)
		pd->m_pedIK.m_flags &= ~PEDIK_AIMS_WITH_ARM;

	if (WeaponInfo_IsFlagSet(WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType),WEAPONFLAG_CANAIM_WITHARM))
		pd->m_pedIK.m_flags |= PEDIK_AIMS_WITH_ARM;
	else
		pd->m_pedIK.m_flags &= ~PEDIK_AIMS_WITH_ARM;
}

void
Ped_SetAimFlagEntity(CPed *ped, CEntity *to)
{
	CPedData *pd = PED(ped);
	pd->bIsAimingGun = true;
	pd->bIsRestoringGun = false;
	if (pd->m_pLookTarget)
		References_CleanUpOldReference((CEntity*)pd->m_pLookTarget, (&pd->m_pLookTarget));
	pd->m_pLookTarget = to;
	References_RegisterReference((CEntity*)pd->m_pLookTarget, ((CEntity **) &pd->m_pLookTarget));
	if (pd->m_pSeekTarget)
		References_CleanUpOldReference((CEntity*)pd->m_pSeekTarget, (&pd->m_pSeekTarget));
	pd->m_pSeekTarget = to;
	References_RegisterReference((CEntity*)pd->m_pSeekTarget, ((CEntity **) &pd->m_pSeekTarget));
	pd->m_lookTimer = 0;
}

void
Ped_ClearAimFlag(CPed *ped)
{
	CPedData *pd = PED(ped);
	if (pd->bIsAimingGun) {
		pd->bIsAimingGun = false;
		pd->bIsRestoringGun = true;
		pd->m_pedIK.m_flags &= ~PEDIK_AIMS_WITH_ARM;
		pd->m_lookTimer = 0;
	}

	if (Ped_IsPlayer((CEntity*)ped)) {
		PLAYER(((CPlayerPed*)ped))->m_fFPSMoveHeading = 0.0f;
#ifdef FREE_CAM
		PLAYER(((CPlayerPed*)ped))->m_bFreeAimActive = false;
#endif
	}
}

void
Ped_AimGun(CPed *ped)
{
	CPedData *pd = PED(ped);
	CVector vector;

	if (Ped_IsPlayer((CEntity*)ped) && pd->bIsDucking)
		pd->m_pedIK.m_flags &= ~PEDIK_AIMS_WITH_ARM;

	if (pd->m_pSeekTarget) {
		if ((ENT(pd->m_pSeekTarget)->m_type == ENTITY_TYPE_PED)) {
			PedIK_GetComponentPosition(&PED(((CPed*)pd->m_pSeekTarget))->m_pedIK, (RwV3d*)(&vector), PED_MID); // rouz edit (Claude)
		} else {
			vector = POS(pd->m_pSeekTarget);
		}

		if (!Ped_IsPlayer((CEntity*)ped))
			Ped_Say((CEntity*)ped, SOUND_PED_ATTACK);

		pd->bCanPointGunAtTarget = PedIK_PointGunAtPosition((CPedIKData*)&pd->m_pedIK, &vector);
		if (pd->m_pLookTarget != pd->m_pSeekTarget) {
			Ped_SetLookFlagEntity(ped, (CEntity*)pd->m_pSeekTarget, true, true);
		}

	} else {
		if (Ped_IsPlayer((CEntity*)ped)) {
			pd->bCanPointGunAtTarget = PedIK_PointGunInDirection((CPedIKData*)&pd->m_pedIK, pd->m_fLookDirection, (PLAYER(((CPlayerPed*)ped))->m_fFPSMoveHeading));
		} else {
			pd->bCanPointGunAtTarget = PedIK_PointGunInDirection((CPedIKData*)&pd->m_pedIK, pd->m_fLookDirection, 0.0f);
		}
	}
}

void
Ped_RestoreGunPosition(CPed *ped)
{
	CPedData *pd = PED(ped);
	if (pd->bIsLooking) {
		pd->m_pedIK.m_flags &= ~PEDIK_LOOKAROUND_HEAD_ONLY;
		pd->bIsRestoringGun = false;
	} else if (PedIK_RestoreGunPosn((CPedIKData*)&pd->m_pedIK)) {
		pd->bIsRestoringGun = false;
	} else {
		if (Ped_IsPlayer((CEntity*)ped))
			PLAYER(((CPlayerPed*)ped))->m_fFPSMoveHeading = 0.0f;
	}
}

bool
Ped_CanWeRunAndFireWithWeapon(CPed *ped)
{
	return WeaponInfo_IsFlagSet(WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType),WEAPONFLAG_CANAIM_WITHARM);
}

void
Ped_ScanForInterestingStuff(CPed *ped)
{
	CPedData *pd = PED(ped);
	if (!Ped_IsPedInControl((CEntity*)ped))
		return;

	if (pd->m_objective != OBJECTIVE_NONE)
		return;

	if (pd->CharCreatedBy == MISSION_CHAR)
		return;

	Ped_LookForSexyPeds(ped);
	Ped_LookForSexyCars(ped);
	if (Ped_LookForInterestingNodes(ped))
		return;

	if (pd->m_nPedType == PEDTYPE_CRIMINAL && pd->m_carJackTimer < (*Timer_GetTimeInMilliseconds())) {
		// Find a car to steal or a ped to mug if we haven't already decided to steal a car
		if (General_GetRandomNumber() % 100 < 10) {
			CVector pos = POS(ped);
			int16 lastVehicle;
			CEntity *vehicles[8];
			int vehicleValues[8];
			World_FindObjectsInRangeP(&pos, 10.0f, true, &lastVehicle, 6, vehicles, false, true, false, false, false);

			// Value of each vehicle that can be stolen, zero for the others
			for (int i = 0; i < lastVehicle; i++) {
				CVehicle* veh = (CVehicle*)vehicles[i];

				vehicleValues[i] = 0;
				if (VEH(veh)->VehicleCreatedBy != MISSION_VEHICLE) {
					if (VMag(PVEC(PHYS(veh)->m_vecMoveSpeed)) <= 0.1f && Vehicle_IsVehicleNormal(veh) && (VEH(veh)->m_vehType == VEHICLE_TYPE_CAR))
						vehicleValues[i] = VEH(veh)->pHandling->nMonetaryValue;
				}
			}

			// Delegate the choice to the C implementation
			int bestMonetaryValue;
			int mostExpensiveVehAround = PedLogic_PickMostValuableVehicle(vehicleValues, lastVehicle, &bestMonetaryValue);
			if (bestMonetaryValue > 2000 && mostExpensiveVehAround != -1 && vehicles[mostExpensiveVehAround]) {
				Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_ENTER_CAR_AS_DRIVER, vehicles[mostExpensiveVehAround]);
				pd->m_carJackTimer = (*Timer_GetTimeInMilliseconds()) + 5000;
				return;
			}
			pd->m_carJackTimer = (*Timer_GetTimeInMilliseconds()) + 5000;
		} else if (pd->m_objective != OBJECTIVE_MUG_CHAR && !(General_GetRandomNumber() & 7)) {
			CPed *charToMug = nil;
			for (int i = 0; i < pd->m_numNearPeds; ++i) {
				CPed *nearPed = pd->m_nearPeds[i];

				if (VMagSqr(VSub(POS(nearPed), POS(ped))) > sq(7.0f)) // rouz edit (Claude)
					break;

				if (PedLogic_IsMugVictimType(PED(nearPed)->m_nPedType)
					&& PED(nearPed)->CharCreatedBy != MISSION_CHAR
					&& Ped_IsPedShootable(nearPed)
					&& PED(nearPed)->m_objective != OBJECTIVE_MUG_CHAR) {
					charToMug = nearPed;
					break;
				}
			}
			if (charToMug)
				Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_MUG_CHAR, charToMug);

			pd->m_carJackTimer = (*Timer_GetTimeInMilliseconds()) + 5000;
		}
	}

	if (pd->m_nPedState == PED_WANDER_PATH) {
		if (General_GetRandomNumberInRangeFloat(0.0f, 1.0f) < 0.5f) {
			if ((*Timer_GetTimeInMilliseconds()) > pd->m_chatTimer) {
				for (int i = 0; i < pd->m_numNearPeds; i ++) {
					if (pd->m_nearPeds[i] && PED(pd->m_nearPeds[i])->m_nPedState == PED_WANDER_PATH) {
						if (VMag(VSub(POS(ped), POS(pd->m_nearPeds[i]))) < 1.8f && Ped_CanSeeEntity((CEntity*)ped, (CEntity*)pd->m_nearPeds[i], CAN_SEE_ENTITY_ANGLE_THRESHOLD) && Ped_CanSeeEntity((CEntity*)(pd->m_nearPeds[i]), (CEntity*)ped, CAN_SEE_ENTITY_ANGLE_THRESHOLD) && Ped_WillChat(ped, pd->m_nearPeds[i])) { // rouz edit (Claude)

							int time = General_GetRandomNumber() % 4000 + 10000;
							Ped_SetChat(ped, (CEntity*)pd->m_nearPeds[i], time); // rouz edit (Claude)
							Ped_SetChat((CPed*)pd->m_nearPeds[i], (CEntity*)ped, time);
						}
					}
				}
			}
		} else {
			pd->m_chatTimer = (*Timer_GetTimeInMilliseconds()) + 200;
		}
	}
}

bool
Ped_WillChat(CPed *ped, CPed *stranger)
{
	CPhysicalData *ph = PHYS(ped);
	CPedData *pd = PED(ped);
	// The road between the path nodes is looked up here, the rest is decided in C
	bool roadBetween = pd->m_pNextPathNode && pd->m_pLastPathNode && pd->m_pNextPathNode != pd->m_pLastPathNode && PathFind_TestCrossesRoad((CPathNodeData*)pd->m_pNextPathNode, (CPathNodeData*)pd->m_pLastPathNode); // rouz edit (Claude)
	return PedLogic_WillChat(roadBetween, ph->m_nSurfaceTouched, stranger == ped, pd->m_nPedType, PED(stranger)->m_nPedType);
}

void
Ped_CalculateNewVelocity(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (Ped_IsPedInControl((CEntity*)ped)) {
		float headAmount = DEGTORAD(pd->m_headingRate) * (*Timer_GetTimeStep());

		// Delegate to the C implementation
		pd->m_fRotationCur = PedLogic_TurnTowardsDest(pd->m_fRotationCur, pd->m_fRotationDest, headAmount);
	}

	// Delegate the movement from the animation to the C implementation
	float animMoved[2];
	PedLogic_AnimMoved(PV2(pd->m_vecAnimMoveDelta).x, PV2(pd->m_vecAnimMoveDelta).y, pd->m_fRotationCur, (*Timer_GetTimeStep()), animMoved);
	PV2(pd->m_moved).x = animMoved[0];
	PV2(pd->m_moved).y = animMoved[1];

	if ((!Cam_GetWeaponFirstPersonOn(&TheCamera.Cams[TheCamera.ActiveCam]) && !Cam_Using3rdPersonMouseCam(&TheCamera.Cams[0]))
		|| FindPlayerPed() != (void*)ped || !Ped_CanStrafeOrMouseControl(ped)) { // rouz edit (Claude)

		if (FindPlayerPed() == (void*)ped) // rouz edit (Claude)
			PLAYER(FindPlayerPed())->m_fWalkAngle = 0.0f;
		return;
	}

	float walkAngle = Ped_WorkOutHeadingForMovingFirstPerson(ped, pd->m_fRotationCur);
	float pedSpeed = V2Mag(PV2(pd->m_moved));
	float localWalkAngle = General_LimitRadianAngle(walkAngle - pd->m_fRotationCur);

	localWalkAngle = PedLogic_FoldWalkAngle(localWalkAngle);

	// Interestingly this part is responsible for diagonal walking.
	// Delegate the diagonal walking test to the C implementation
	if (PedLogic_IsDiagonalWalk(localWalkAngle)) {
		TheCamera.Cams[TheCamera.ActiveCam].m_fPlayerVelocity = pedSpeed;
		PV2(pd->m_moved) = V2Scale(V2(-Sin(walkAngle), Cos(walkAngle)), pedSpeed); // rouz edit (Claude)
	}

	CAnimBlendAssociation *idleAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_IDLE);
	CAnimBlendAssociation *fightAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_FIGHT_IDLE);
	if(!fightAssoc)
		fightAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_IDLE_TIRED);

	if(!fightAssoc)
		fightAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_MELEE_IDLE_FIGHTMODE);

	if ((!idleAssoc || idleAssoc->blendAmount < 0.5f) && !fightAssoc && !pd->bIsDucking) {
		LimbOrientation newUpperLegs;
		// Delegate the folding of the yaw and the test that the legs get turned to the C implementation
		bool turnLegs = PedLogic_UpperLegsYaw(localWalkAngle, &newUpperLegs.yaw);
		if (turnLegs) {
			newUpperLegs.pitch = 0.1f;
			RwV3d Xaxis = { 1.0f, 0.0f, 0.0f };
			RwV3d Zaxis = { 0.0f, 0.0f, 1.0f };
			// Use the C animation frame while retaining the original live SDK objects
			RtQuatRotate(&AnimBlendFrame_GetHAnim(pd->m_pFrames[PED_UPPERLEGL])->q, &Zaxis, RADTODEG(newUpperLegs.pitch), rwCOMBINEPOSTCONCAT);
			// Use the C animation frame while retaining the original live SDK objects
			RtQuatRotate(&AnimBlendFrame_GetHAnim(pd->m_pFrames[PED_UPPERLEGL])->q, &Xaxis, RADTODEG(newUpperLegs.yaw), rwCOMBINEPOSTCONCAT);
			// Use the C animation frame while retaining the original live SDK objects
			RtQuatRotate(&AnimBlendFrame_GetHAnim(pd->m_pFrames[PED_UPPERLEGR])->q, &Zaxis, RADTODEG(newUpperLegs.pitch), rwCOMBINEPOSTCONCAT);
			// Use the C animation frame while retaining the original live SDK objects
			RtQuatRotate(&AnimBlendFrame_GetHAnim(pd->m_pFrames[PED_UPPERLEGR])->q, &Xaxis, RADTODEG(newUpperLegs.yaw), rwCOMBINEPOSTCONCAT);
			pd->bDontAcceptIKLookAts = true;
		}
	}
}

float
Ped_WorkOutHeadingForMovingFirstPerson(CPed *ped, float offset)
{
	if (!Ped_IsPlayer((CEntity*)ped))
		return 0.0f;

	CPad *pad0 = Pad_GetPad(0);
	float leftRight = Pad_GetPedWalkLeftRight(pad0);
	float upDown = Pad_GetPedWalkUpDown(pad0);

	// Delegate to the C implementation
	return PedLogic_WorkOutHeadingFirstPerson(offset, leftRight, upDown, &PLAYER(((CPlayerPed*)ped))->m_fWalkAngle);
}

void
Ped_UpdatePosition(CPed *ped)
{
	CPhysicalData *ph = PHYS(ped);
	CPedData *pd = PED(ped);
	if (Replay_IsPlayingBack() || !pd->bIsStanding || pd->m_attachedTo) // rouz edit (ChatGPT)
		return;

	CVector2D velocityChange;

	Placeable_SetHeading(Entity_GetPlaceable((CEntity*)ped), pd->m_fRotationCur);
	if (pd->m_pCurrentPhysSurface)
	{
		CVector2D velocityOfSurface;

		// If surface is boat
		if (!Ped_IsPlayer((CEntity*)ped) && (ENT(pd->m_pCurrentPhysSurface)->m_type == ENTITY_TYPE_VEHICLE) && (VEH(((CVehicle*)pd->m_pCurrentPhysSurface))->m_vehType == VEHICLE_TYPE_BOAT))
		{

			// It seems R* didn't like m_vecOffsetFromPhysSurface for boats
			CVector offsetToSurface = VSub(POS(ped), POS(pd->m_pCurrentPhysSurface)); // rouz edit (Claude)
			offsetToSurface.z -= FEET_OFFSET;

			CVector surfaceMoveVelocity = PVEC(PHYS(pd->m_pCurrentPhysSurface)->m_vecMoveSpeed);
			CVector surfaceTurnVelocity = VCross(PVEC(PHYS(pd->m_pCurrentPhysSurface)->m_vecTurnSpeed), offsetToSurface);

			// Also we use that weird formula instead of friction if it's boat
			float slideMult = -VMagSqr(PVEC(PHYS(pd->m_pCurrentPhysSurface)->m_vecTurnSpeed));
			velocityOfSurface = V2Of(VAdd(VScale(VScale(offsetToSurface, slideMult), (*Timer_GetTimeStep())), VAdd(surfaceTurnVelocity, surfaceMoveVelocity))); // rouz edit (Claude)
			PVEC(ph->m_vecMoveSpeed).z = slideMult * offsetToSurface.z * (*Timer_GetTimeStep()) + (surfaceTurnVelocity.z + surfaceMoveVelocity.z);
		}
		// or any other surface
		else
		{
						// Advance the carried foot contact along the vehicle surface before storing its local anchor
			if (rouz.glue_on_vehs && (ENT(pd->m_pCurrentPhysSurface)->m_type == ENTITY_TYPE_VEHICLE)) {
				CMatrix *surfaceMatrix = MAT(pd->m_pCurrentPhysSurface); // rouz edit (Claude)
				CVector surfacePoint = MMulV(surfaceMatrix, PVEC(pd->surf_rel_origin));
				CVector walkStep = VScale(V3(PV2(pd->m_moved).x, PV2(pd->m_moved).y, 0.0f), (*Timer_GetTimeStep())); // rouz edit (Claude)

				// Resolve walking height near the feet using the same reach as standing ground collision
				if (!VIsZero(*&walkStep) && !(VEH(((CVehicle*)pd->m_pCurrentPhysSurface))->m_vehType == VEHICLE_TYPE_BOAT)) {
					CVector nextPoint = VAdd(surfacePoint, walkStep); // rouz edit (Claude)
					// Retain the line record at its original construction boundary
					CColLine groundLine;
					// Capture the complete native expression before initializing line endpoints
					CVector lineConstructorPoint0_0=VAdd(nextPoint, V3(0.0f, 0.0f, FEET_OFFSET - 0.25f)); // rouz edit (Claude)
					// Capture the complete native expression before initializing line endpoints
					CVector lineConstructorPoint0_1=VSub(nextPoint, V3(0.0f, 0.0f, 0.15f * (*Timer_GetTimeStep()))); // rouz edit (Claude)
					// Initialize the line at the former parameterized constructor boundary
					ColLine_Init(&groundLine,COLLISION_POINT_REF(lineConstructorPoint0_0),COLLISION_POINT_REF(lineConstructorPoint0_1));
					CColPoint groundPoint;
					float minDist = 1.0f;

					// Lift or lower the walking step only onto a nearby upward-facing surface
					if (CollisionModel_ProcessVerticalLine(&groundLine, surfaceMatrix->f, EntityColModel(pd->m_pCurrentPhysSurface),
						&groundPoint, &minDist, false, nil, &Collision_ms_colModelCache) && groundPoint.normal.z > 0.35f)
						walkStep.z = groundPoint.point.z - surfacePoint.z;
				}

				// Preserve stationary anchors and retain the resolved height through every vehicle resync
				if (!VIsZero(*&walkStep))
					PVEC(pd->surf_rel_origin) = VAdd(PVEC(pd->surf_rel_origin), VMul3x3(walkStep, surfaceMatrix)); // rouz edit (Claude)
				surfacePoint = MMulV(surfaceMatrix, PVEC(pd->surf_rel_origin));
				PVEC(pd->m_vecOffsetFromPhysSurface) = VSub(surfacePoint, POS(pd->m_pCurrentPhysSurface)); // rouz edit (Claude)

				CVector carriedPos = surfacePoint;
				carriedPos.z += FEET_OFFSET;
				(POS(ped) = carriedPos);
				Matrix_UpdateRW(MAT(ped));
			}

			//debug("m_vecOffsetFromPhysSurface %.3f  %.3f  %.3f\n", m_vecOffsetFromPhysSurface.x, m_vecOffsetFromPhysSurface.y, m_vecOffsetFromPhysSurface.z);
			//debug("m_pCurrentPhysSurface->GetRight() %.3f  %.3f  %.3f\n", m_pCurrentPhysSurface->GetRight().x, m_pCurrentPhysSurface->GetRight().y, m_pCurrentPhysSurface->GetRight().z);
						// Match the ped's vertical speed to the carried vehicle contact point.
			CVector surfaceVelocity = PointSpeed(pd->m_pCurrentPhysSurface, PVEC(pd->m_vecOffsetFromPhysSurface));
			velocityOfSurface = V2Of(surfaceVelocity); // rouz edit (Claude)
			if (rouz.glue_on_vehs && (ENT(pd->m_pCurrentPhysSurface)->m_type == ENTITY_TYPE_VEHICLE))
				PVEC(ph->m_vecMoveSpeed).z = surfaceVelocity.z;

						// Preserve the local carry anchor while vehicle glue is active.
			if (!rouz.glue_on_vehs || !(ENT(pd->m_pCurrentPhysSurface)->m_type == ENTITY_TYPE_VEHICLE)) {
				CVector surf_rot = RIGHT(pd->m_pCurrentPhysSurface);
				surf_rot.x = -surf_rot.x;
				surf_rot.z = -surf_rot.z;
				//if (m_moved.x!=0.f && m_moved.y!=0.f)
					PVEC(pd->surf_rel_origin) = VCross(PVEC(pd->m_vecOffsetFromPhysSurface), surf_rot);
				//debug("surf_rel_origin %.3f  %.3f  %.3f\n", surf_rel_origin.x, surf_rel_origin.y, surf_rel_origin.z);
			}
					}

				// Keep vehicle velocity in the ped's physical speed while the local anchor handles relative placement.
		velocityChange = V2Sub(V2Add(PV2(pd->m_moved), velocityOfSurface), V2Of(PVEC(ph->m_vecMoveSpeed))); // rouz edit (Claude)
				pd->m_fRotationCur += PVEC(PHYS(pd->m_pCurrentPhysSurface)->m_vecTurnSpeed).z * (*Timer_GetTimeStep());
		pd->m_fRotationDest += PVEC(PHYS(pd->m_pCurrentPhysSurface)->m_vecTurnSpeed).z * (*Timer_GetTimeStep());
	}
	else if (ph->m_nSurfaceTouched == SURFACE_STEEP_CLIFF && (PVEC(ph->m_vecDamageNormal).x != 0.0f || PVEC(ph->m_vecDamageNormal).y != 0.0f))
	{
		// Ped got damaged by steep slope
		PVEC(ph->m_vecMoveSpeed) = V3(0.0f, 0.0f, -0.001f);
		// some kind of
		// Delegate to the C implementation
		PedLogic_SteepCliffVelocityChange(PVEC(ph->m_vecDamageNormal).x, PVEC(ph->m_vecDamageNormal).y, PV2(pd->m_moved).x, PV2(pd->m_moved).y, &velocityChange.x, &velocityChange.y);
	}
	else
	{
		velocityChange = V2Sub(PV2(pd->m_moved), V2Of(PVEC(ph->m_vecMoveSpeed))); // rouz edit (Claude)
	}

	// Take time step into account
	if (pd->m_pCurrentPhysSurface && (!PHYS(pd->m_pCurrentPhysSurface)->bInfiniteMass || PHYS(pd->m_pCurrentPhysSurface)->m_phy_flagA08)) {
		// Delegate to the C implementation unless the vehicle glue replaces the limit
		if (rouz.glue_on_vehs==0)
			PedLogic_LimitSurfaceVelocityChange(&velocityChange.x, &velocityChange.y, pd->m_nPedState == PED_DIE && (ENT(pd->m_pCurrentPhysSurface)->m_type == ENTITY_TYPE_VEHICLE),
				!((ENT(pd->m_pCurrentPhysSurface)->m_type == ENTITY_TYPE_VEHICLE) && (VEH(((CVehicle*)pd->m_pCurrentPhysSurface))->m_vehType == VEHICLE_TYPE_BOAT)), (*Timer_GetTimeStep()));
	}
	PVEC(ph->m_vecMoveSpeed).x += velocityChange.x;
	PVEC(ph->m_vecMoveSpeed).y += velocityChange.y;
}

void
Ped_CalculateNewOrientation(CPed *ped)
{
	CPedData *pd = PED(ped);
	if (Replay_IsPlayingBack() || !Ped_IsPedInControl((CEntity*)ped)) // rouz edit (ChatGPT)
		return;

	Placeable_SetHeading(Entity_GetPlaceable((CEntity*)ped), pd->m_fRotationCur);
}

void
Ped_ClearAll(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (!Ped_IsPedInControl((CEntity*)ped) && pd->m_nPedState != PED_DEAD)
		return;

	Ped_SetPedState((CEntity*)ped, PED_NONE);
	Ped_SetMoveState((CEntity*)ped, PEDMOVE_NONE);
	pd->m_pSeekTarget = nil;
	PVEC(pd->m_vecSeekPos) = V3(0.0f, 0.0f, 0.0f);
	PV2(pd->m_fleeFromPos) = V2(0.0f, 0.0f);
	pd->m_fleeFrom = nil;
	pd->m_fleeTimer = 0;
	pd->m_threatEx = nil;
	ed->bUsesCollision = true;
	Ped_ClearPointGunAt(ped);
	pd->bIsPointingGunAt = false;
	pd->bRenderPedInCar = true;
	pd->bKnockedUpIntoAir = false;
	pd->bKnockedOffBike = false;
	pd->m_pCollidingEntity = nil;
}

void
Ped_ProcessBuoyancy(CPed *ped)
{
	CPhysicalData *ph = PHYS(ped);
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	float buoyancyLevel = 1.1f;
	static uint32 nGenerateRaindrops = 0;
	static uint32 nGenerateWaterCircles = 0;
	CRGBA color;

	if (pd->bInVehicle)
		return;

	CVector buoyancyPoint;
	CVector buoyancyImpulse;

	if (PedLogic_DyingOrDead(PED(ped)))
		buoyancyLevel = 1.8f;

	if (Buoyancy_ProcessBuoyancy((CEntity*)ped, GTA_GRAVITY * ph->m_fMass * buoyancyLevel, &buoyancyPoint, &buoyancyImpulse)) {
		ed->bTouchingWater = true;
		CEntity *entity;
		CColPoint point;
		if (ProcessVerticalLine(POS(ped), POS(ped).z - 3.0f, &point, &entity, false, true, false, false, false, false, nil)
			&& (ENT(entity)->m_type == ENTITY_TYPE_VEHICLE) && (VEH(((CVehicle*)entity))->m_vehType == VEHICLE_TYPE_BOAT) && !ENT(entity)->bRenderScorched) {
			ph->bIsInWater = false;
			return;
		}
		color.r = (0.5f * TimeCycle_GetDirectionalRed() + TimeCycle_GetAmbientRed()) * 127.5f;
		color.g = (0.5f * TimeCycle_GetDirectionalBlue() + TimeCycle_GetAmbientBlue()) * 127.5f;
		color.b = (0.5f * TimeCycle_GetDirectionalGreen() + TimeCycle_GetAmbientGreen()) * 127.5f;
		color.a = General_GetRandomNumberInRangeFloat(48.0f, 96.0f);
		ph->bIsInWater = true;
		//+ rouz edit (Claude)
		// The swimming player moves through the water by itself, also after falling in fast
		if (PlayerSwim_HandleWaterContact(ped))
			return;
		//- rouz edit (Claude)
		MoveForce(ped, buoyancyImpulse);
		if (!PedLogic_DyingOrDead(PED(ped))) {
			if (pd->bTryingToReachDryLand && !PlayerSwim_CanSwim(ped)) { // rouz edit (Claude)
				if (buoyancyImpulse.z / ph->m_fMass > GRAVITY * 0.4f * (*Timer_GetTimeStep())) {
					pd->bTryingToReachDryLand = false;
					CVector pos = POS(ped);
					if (Ped_PlacePedOnDryLand(ped)) {
						if (pd->m_fHealth > 20.0f)
							Ped_InflictDamage((CEntity*)ped, nil, WEAPONTYPE_DROWNING, (rouz.drown_mul * 15.0f), PEDPIECE_TORSO, false);

						if (pd->bIsInTheAir) {
							RpAnimBlendClumpSetBlendDeltas(((RpClump*)ed->m_rwObject), ASSOC_PARTIAL, -1000.0f);
							pd->bIsInTheAir = false;
						}
						pos.z = pos.z - 0.8f;
						ParticleObject_AddObjectFull(POBJECT_PED_WATER_SPLASH, &pos, VTMP(V3(0.0f, 0.0f, 0.0f)), 0.0f, 50, (const CRGBA*)&color, true);
						PVEC(ph->m_vecMoveSpeed) = V3(0.0f, 0.0f, 0.0f);
						Ped_SetPedState((CEntity*)ped, PED_IDLE);
						return;
					}
				}
			}
		}
		float speedMult = 0.0f;
		// Delegate the water tests to the C implementation
		if (PedLogic_IsBuoyantlySubmerged(buoyancyImpulse.z, ph->m_fMass, (*Timer_GetTimeStep()), mod_Buoyancy.m_waterlevel, POS(ped).z)) {
			speedMult = PedLogic_WaterSpeedMult((*Timer_GetTimeStep()));
			PVEC(ph->m_vecMoveSpeed).x *= speedMult;
			PVEC(ph->m_vecMoveSpeed).y *= speedMult;
			PVEC(ph->m_vecMoveSpeed).z *= speedMult;
			pd->bIsStanding = false;
			//+ rouz edit (Claude)
			// The swimming player doesn't drown
			if (!PlayerSwim_HandleSubmerged(ped)) {
				pd->bIsDrowning = true;
				Ped_InflictDamage((CEntity*)ped, nil, WEAPONTYPE_DROWNING, (rouz.drown_mul * 3.0f * (*Timer_GetTimeStep())), PEDPIECE_TORSO, 0);
			}
			//- rouz edit (Claude)
		}
		if (PedLogic_IsBuoyancySlowing(buoyancyImpulse.z, ph->m_fMass, (*Timer_GetTimeStep()))) {
			if (speedMult == 0.0f) {
				speedMult = PedLogic_WaterSpeedMult((*Timer_GetTimeStep()));
			}
			PVEC(ph->m_vecMoveSpeed).x *= speedMult;
			PVEC(ph->m_vecMoveSpeed).y *= speedMult;
			bool splash;
			PVEC(ph->m_vecMoveSpeed).z = PedLogic_WaterVerticalSpeed(PVEC(ph->m_vecMoveSpeed).z, &splash);
			if (splash) {
				DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_SPLASH, 0.0f);
				CVector aBitForward = VAdd(VScale(PVEC(ph->m_vecMoveSpeed), 2.2f), POS(ped)); // rouz edit (Claude)
				float level = 0.0f;
				if (WaterLevel_GetWaterLevelXYZ((aBitForward).x, (aBitForward).y, (aBitForward).z, &level, false))
					aBitForward.z = level;

				ParticleObject_AddObjectFull(POBJECT_PED_WATER_SPLASH, &aBitForward, VTMP(V3(0.0f, 0.0f, 0.1f)), 0.0f, 200, (const CRGBA*)&color, true);
				nGenerateRaindrops = (*Timer_GetTimeInMilliseconds()) + 80;
				nGenerateWaterCircles = (*Timer_GetTimeInMilliseconds()) + 100;
			}
		}
		if (nGenerateWaterCircles && (*Timer_GetTimeInMilliseconds()) >= nGenerateWaterCircles) {
			CVector pos = POS(ped);
			float level = 0.0f;
			if (WaterLevel_GetWaterLevelXYZ((pos).x, (pos).y, (pos).z, &level, false))
				pos.z = level;

			if (pos.z != 0.0f) {
				nGenerateWaterCircles = 0;
				for(int i = 0; i < 4; i++) {
					pos.x += General_GetRandomNumberInRangeFloat(-0.75f, 0.75f);
					pos.y += General_GetRandomNumberInRangeFloat(-0.75f, 0.75f);
					Particle_AddParticleColour(PARTICLE_RAIN_SPLASH_BIGGROW, &pos, VTMP(V3(0.0f, 0.0f, 0.0f)), nil, 0.0f, (const CRGBA*)&color, 0, 0, 0, 0);
				}
			}
		}
		if (nGenerateRaindrops && (*Timer_GetTimeInMilliseconds()) >= nGenerateRaindrops) {
			CVector pos = POS(ped);
			float level = 0.0f;
			if (WaterLevel_GetWaterLevelXYZ((pos).x, (pos).y, (pos).z, &level, false))
				pos.z = level;

			if (pos.z >= 0.0f) {
				pos.z += 0.25f;
				nGenerateRaindrops = 0;
				ParticleObject_AddObjectFull(POBJECT_SPLASHES_AROUND, &pos, VTMP(V3(0.0f, 0.0f, 0.0f)), 4.5f, 1500, &(CRGBA){ .r = 0, .g = 0, .b = 0, .a = 0 }, true);
			}
		}
	} else
		ed->bTouchingWater = false;
}

void
Ped_ProcessControlBase(CPed *ped)
{
	CPhysicalData *ph = PHYS(ped);
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	CColPoint foundCol;
	CEntity *foundEnt = nil;

		// Remember the carried surface before this control pass can refresh standing contact.
	CPhysical *previousPhysSurface = pd->m_pCurrentPhysSurface;

	if ((*Timer_GetFrameCounter()) + ed->m_randomSeed % 32 == 0)
		References_PruneReferences((CEntity*)ped);

	int alpha = VisibilityPlugins_GetClumpAlpha(((RpClump*)ed->m_rwObject));
	// Delegate to the C implementation
	alpha = PedLogic_NextClumpAlpha(alpha, pd->bFadeOut);

	VisibilityPlugins_SetClumpAlpha(((RpClump*)ed->m_rwObject), alpha);
	pd->bIsShooting = false;
	pd->bDonePositionOutOfCollision = false;
	Ped_BuildPedLists(ped);
	ph->bIsInWater = false;
	pd->bIsDrowning = false;
	Ped_ProcessBuoyancy(ped);

	if (pd->m_nPedState != PED_ARRESTED) {
		if (pd->m_nPedState == PED_DEAD) {
			Ped_DeadPedMakesTyresBloody(ped);
			if (Game_nastyGame && !ph->bIsInWater) {
				uint32 remainingBloodyFpTime = (*Timer_GetTimeInMilliseconds()) - pd->m_bloodyFootprintCountOrDeathTime;
				float timeDependentDist = PedLogic_DeadBloodRadius(remainingBloodyFpTime);

				for (int i = 0; i < pd->m_numNearPeds; ++i) {
					CPed *nearPed = pd->m_nearPeds[i];
					if (!PedLogic_DyingOrDead(PED(nearPed))) {
						CVector dist = VSub(POS(nearPed), POS(ped)); // rouz edit (Claude)
						if (VMagSqr(dist) < sq(timeDependentDist)) {
							PED(nearPed)->m_bloodyFootprintCountOrDeathTime = 200;
							PED(nearPed)->bDoBloodyFootprints = true;
							if (Ped_IsPlayer((CEntity*)nearPed)) {
								if (!PED(nearPed)->bIsLooking && PED(nearPed)->m_nPedState != PED_ATTACK) {
									int16 camMode = TheCamera.Cams[TheCamera.ActiveCam].Mode;
									// The camera modes that look through a weapon or from the first person are known to the C implementation
									if (!CameraMath_Using1stPersonWeaponMode(camMode) && camMode != CAMERA_MODE_1STPERSON
										&& !Cam_GetWeaponFirstPersonOn(&TheCamera.Cams[TheCamera.ActiveCam])) {

										Ped_SetLookFlagEntity(nearPed, (CEntity*)ped, true, false);
										Ped_SetLookTimer((CPed*)nearPed, 500);
									}
								}
							}
						}
					}
				}

				if (remainingBloodyFpTime > 2000) {
					CVector bloodPos = POS(ped);
					if (remainingBloodyFpTime - 2000 >= 5000) {
						if (!pd->m_deadBleeding) {
							Shadows_AddPermanentShadow(SHADOWTYPE_DARK, gpBloodPoolTex, (&bloodPos), 0.75f, 0.0f, 0.0f, -0.75f, 255, 255, 0, 0, 4.0f, 40000, 1.0f);
							pd->m_deadBleeding = true;
						}
					} else {
						Shadows_StoreStaticShadow(((uintptr)ped + 17), SHADOWTYPE_DARK, gpBloodPoolTex, (&bloodPos), (PedLogic_BloodPoolFade(remainingBloodyFpTime) * 0.75f), 0.0f, 0.0f, (PedLogic_BloodPoolFade(remainingBloodyFpTime) * -0.75f), 255, 255, 0, 0, 4.0f, 1.0f, 40.0f, false, 0.0f);
					}
				}
			}
			if (Ped_ServiceTalkingWhenDead((CEntity*)ped))
				Ped_ServiceTalking((CEntity*)ped);

			if (ph->bIsInWater) {
				pd->bIsStanding = false;
				pd->bWasStanding = false;
				Physical_ProcessControlImpl((CEntity*)ped);
			}
			return;
		}

		pd->bWasStanding = false;
		if (pd->bIsStanding) {
			if (!World_bForceProcessControl) {
				if (pd->m_pCurrentPhysSurface && ENT(pd->m_pCurrentPhysSurface)->bIsInSafePosition) {
					ed->bWasPostponed = true;
					return;
				}
			}
		}

		bool panicResets = !Ped_IsPedInControl((CEntity*)ped) || pd->m_nWaitState != WAITSTATE_FALSE || 0.01f * (*Timer_GetTimeStep()) <= ph->m_fDistanceTravelled
			|| (pd->m_nStoredMoveState != PEDMOVE_WALK && pd->m_nStoredMoveState != PEDMOVE_RUN && pd->m_nStoredMoveState != PEDMOVE_SPRINT);
		pd->m_panicCounter = PedLogic_NextPanicCounter(pd->m_panicCounter, panicResets);

		if (pd->m_fHealth <= 1.0f && pd->m_nPedState <= PED_STATES_NO_AI && !pd->bIsInTheAir && !pd->bIsLanding)
			Ped_SetDie(ped, ANIM_STD_KO_FRONT, 4.0f, 0.0f);

		if (pd->bIsStanding)
			pd->bPushedAlongByCar = false;

		pd->bCollidedWithMyVehicle = false;

		CEntity *collidingEnt = ph->m_pDamageEntity;
		if (!ed->bUsesCollision || ((!collidingEnt || ph->m_fDamageImpulse <= 0.0f) && (!Ped_IsPlayer((CEntity*)ped) || !ed->bIsStuck)) || pd->m_nPedState == PED_DIE) {
			pd->bHitSomethingLastFrame = false;
			if (pd->m_nPedStateTimer <= 500 && pd->bIsInTheAir) {
				if (pd->m_nPedStateTimer)
					pd->m_nPedStateTimer--;
			} else if (pd->m_nPedStateTimer < 1001) {
				pd->m_nPedStateTimer = 0;
			}
		} else if (!PedAttractorManager_IsInQueue(ped, pd->m_attractor)) {
			if (pd->m_panicCounter == 50 && Ped_IsPedInControl((CEntity*)ped)) {
				Ped_SetWaitState((CEntity*)ped, WAITSTATE_STUCK, nil);
				// Leftover
				/*
				if (m_nPedType < PEDTYPE_COP) {

				} else {

				}
				*/
			} else if (collidingEnt) {
				switch ((ENT(collidingEnt)->m_type))
				{
				case ENTITY_TYPE_BUILDING:
				case ENTITY_TYPE_OBJECT:
				{
					CBaseModelInfoData *collidingModel = ((CBaseModelInfoData*)ModelRegistry_Get(ENT(collidingEnt)->m_modelIndex)); // rouz edit (ChatGPT)
					CColModel *collidingCol = ((CColModel*)((CBaseModelInfoData*)(collidingModel))->m_colModel);
					if ((ENT(collidingEnt)->m_type == ENTITY_TYPE_OBJECT) && OBJ(((CObject*)collidingEnt))->m_nSpecialCollisionResponseCases != COLLRESPONSE_FENCEPART
						|| collidingCol->boundingBox.max.x < 3.0f
						&& collidingCol->boundingBox.max.y < 3.0f) {

						if (!Ped_IsPlayer((CEntity*)ped)) {
							Ped_SetDirectionToWalkAroundObject(ped, collidingEnt);
							break;
						}
					}
					if (Ped_IsPlayer((CEntity*)ped)) {
						pd->bHitSomethingLastFrame = true;
						break;
					}

					float angleToFaceWhenHit = General_GetRadianAngleBetweenPoints(
						POS(ped).x,
						POS(ped).y,
						PVEC(ph->m_vecDamageNormal).x + POS(ped).x,
						PVEC(ph->m_vecDamageNormal).y + POS(ped).y);

					// Delegate the angle between the directions to the C implementation
					float neededTurn = PedLogic_AngleDifference(pd->m_fRotationCur, angleToFaceWhenHit);

					float oldDestRot = General_LimitRadianAngle(pd->m_fRotationDest);

					if (pd->m_nPedState == PED_FOLLOW_PATH) {
						if (VDot(PVEC(ph->m_vecDamageNormal), FWD(ped)) < -0.866f && Ped_CanPedJumpThis(ped, collidingEnt, (&PVEC(ph->m_vecDamageNormal)))) {
							Ped_SetJump(ped);
						}
						break;
					}

					if (pd->m_pedInObjective &&
						(pd->m_objective == OBJECTIVE_GOTO_CHAR_ON_FOOT || pd->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT)) {

						if (Ped_IsPlayer((CEntity*)pd->m_pedInObjective)
							&& (neededTurn < DEGTORAD(20.0f) || pd->m_panicCounter > 10)) {
							if (Ped_CanPedJumpThis(ped, collidingEnt, nil)) {
								Ped_SetJump(ped);
							} else if (pd->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT) {
								if (pd->m_nPedType == PEDTYPE_COP && pd->m_nWaitState != WAITSTATE_LOOK_ABOUT)
									COP(ped)->field_624++; // rouz edit (Claude)

								Ped_SetWaitState((CEntity*)ped, WAITSTATE_LOOK_ABOUT, nil);
							} else {
								Ped_SetWaitState((CEntity*)ped, WAITSTATE_PLAYANIM_TAXI, nil);
								pd->m_headingRate = 0.0f;
								Ped_SetLookFlagEntity(ped, (CEntity*)pd->m_pedInObjective, true, false);
								Ped_SetLookTimer(ped, 3000);
								Ped_Say((CEntity*)ped, SOUND_PED_TAXI_CALL);
							}
						} else {
							if (pd->m_pLookTarget)
								References_CleanUpOldReference((CEntity*)pd->m_pLookTarget, (&pd->m_pLookTarget));

							pd->m_pLookTarget = (CEntity*)pd->m_pedInObjective; // rouz edit (Claude)
							References_RegisterReference((CEntity*)pd->m_pLookTarget, ((CEntity **) &pd->m_pLookTarget));
							Ped_TurnBody(ped);
						}
					} else {
						if (pd->m_nPedType != PEDTYPE_COP && neededTurn < DEGTORAD(15.0f) && pd->m_nWaitState == WAITSTATE_FALSE) {
							if ((pd->m_nStoredMoveState == PEDMOVE_RUN || pd->m_nStoredMoveState == PEDMOVE_SPRINT) && PVEC(ph->m_vecDamageNormal).z < 0.3f) {
								CAnimBlendAssociation *runAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_RUN);
								if (!runAssoc)
									runAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_RUNFAST);

								// Use the complete C association at the original native operation boundary
								if (runAssoc && runAssoc->blendAmount > 0.9f && AnimAssociation_IsRunning(runAssoc)) {
									Ped_SetWaitState((CEntity*)ped, WAITSTATE_HITWALL, nil);
								}
							}
						}
						if (pd->m_nPedState == PED_FLEE_POS) {
							CVector2D fleePos = V2Of(POS(collidingEnt));
							uint32 oldFleeTimer = pd->m_fleeTimer;
							Ped_SetFleeV2(ped, fleePos, 5000);
							if (oldFleeTimer != pd->m_fleeTimer)
								pd->m_nPedStateTimer = (*Timer_GetTimeInMilliseconds()) + 500;

						} else {
							if (pd->m_nPedState == PED_FLEE_ENTITY && (neededTurn < DEGTORAD(25.0f) || pd->m_panicCounter > 10)) {
								pd->m_collidingThingTimer = (*Timer_GetTimeInMilliseconds()) + 2500;
								pd->m_collidingEntityWhileFleeing = collidingEnt;
								References_RegisterReference((CEntity*)pd->m_collidingEntityWhileFleeing, ((CEntity **) &pd->m_collidingEntityWhileFleeing));

								if (pd->m_nWaitState != WAITSTATE_HITWALL)
									Ped_SetWaitState((CEntity*)ped, WAITSTATE_TURN180, nil);
								pd->m_nPedStateTimer = (*Timer_GetTimeInMilliseconds()) + 5000;
								Ped_Flee(ped);
							} else {
								if (neededTurn < DEGTORAD(60.0f)) {
									CVector posToHead = VScale(PVEC(ph->m_vecDamageNormal), 4.0f); // rouz edit (Claude)
									posToHead.z = 0.0f;
									posToHead = VAdd(posToHead, POS(ped)); // rouz edit (Claude)
									int closestNodeId = PathFind_FindNodeClosestToCoorsEx(&posToHead, PATH_PED, 999999.9f, false, false, false, false);
									float angleToFace;

									if (pd->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT && pd->m_objective != OBJECTIVE_KILL_CHAR_ANY_MEANS) {
										if (pd->m_nPedState != PED_SEEK_POS && pd->m_nPedState != PED_SEEK_CAR) {
											if (pd->m_nPedState == PED_WANDER_PATH) {
												pd->m_pNextPathNode = (CPathNode*)(&ThePaths.m_pathNodes[closestNodeId]); // rouz edit (Claude)
												CVector bestCoords = TakeWidthWander(pd->m_pNextPathNode, ed->m_randomSeed);
												angleToFace = General_GetRadianAngleBetweenPoints(
													bestCoords.x, bestCoords.y,
													POS(ped).x, POS(ped).y);

											} else if (pd->m_nPedState == PED_FOLLOW_PATH) {
												CVector bestCoords = NodePos((CPathNodeData*)pd->m_pathNodesToGo[pd->m_nCurPathNodeId]); // rouz edit (Claude)
												angleToFace = General_GetRadianAngleBetweenPoints(
													bestCoords.x, bestCoords.y,
													POS(ped).x, POS(ped).y);

											} else {
												if (NodePos(&ThePaths.m_pathNodes[closestNodeId]).x == 0.0f
													|| NodePos(&ThePaths.m_pathNodes[closestNodeId]).y == 0.0f) {
													posToHead = VAdd(VScale(PVEC(ph->m_vecDamageNormal), 3.0f), POS(ped)); // rouz edit (Claude)
													posToHead.x += (General_GetRandomNumber() % 512) / 250.0f - 1.0f;
													posToHead.y += (General_GetRandomNumber() % 512) / 250.0f - 1.0f;
												} else {
													posToHead.x = NodePos(&ThePaths.m_pathNodes[closestNodeId]).x;
													posToHead.y = NodePos(&ThePaths.m_pathNodes[closestNodeId]).y;
													posToHead.z = NodePos(&ThePaths.m_pathNodes[closestNodeId]).z;
												}
												angleToFace = General_GetRadianAngleBetweenPoints(
													posToHead.x, posToHead.y,
													POS(ped).x, POS(ped).y);

												if (pd->m_nPedState != PED_FOLLOW_PATH)
													pd->m_nPedStateTimer = (*Timer_GetTimeInMilliseconds()) + 500;
											}
										} else {
											angleToFace = General_GetRadianAngleBetweenPoints(
												NodePos(&ThePaths.m_pathNodes[closestNodeId]).x,
												NodePos(&ThePaths.m_pathNodes[closestNodeId]).y,
												POS(ped).x,
												POS(ped).y);

											CVector2D distToNode = V2Of(VSub(NodePos(&ThePaths.m_pathNodes[closestNodeId]), POS(ped))); // rouz edit (Claude)
											CVector2D distToSeekPos = V2Of(VSub(PVEC(pd->m_vecSeekPos), POS(ped))); // rouz edit (Claude)

											if (V2Dot(distToNode, distToSeekPos) < 0.0f) {
												pd->m_fRotationCur = pd->m_fRotationDest;
												break;
											}
										}
									} else {
										float angleToFaceAwayDamage = General_GetRadianAngleBetweenPoints(
											PVEC(ph->m_vecDamageNormal).x,
											PVEC(ph->m_vecDamageNormal).y,
											0.0f,
											0.0f);

										// Delegate to the C implementation
										angleToFace = PedLogic_TurnAwayFromDamage(angleToFaceAwayDamage, &pd->m_fRotationCur, pd->m_pedStats->m_headingChangeRate);

										pd->m_nPedStateTimer = (*Timer_GetTimeInMilliseconds()) + 200;
										if (pd->m_nPedType == PEDTYPE_COP) {
											if (pd->m_pedInObjective) {
												float angleToLookCriminal = General_GetRadianAngleBetweenPoints(
													POS(pd->m_pedInObjective).x,
													POS(pd->m_pedInObjective).y,
													POS(ped).x,
													POS(ped).y);

												angleToLookCriminal = General_LimitRadianAngle(angleToLookCriminal);
												angleToFace = General_LimitRadianAngle(angleToFace);

												if (angleToLookCriminal < angleToFace)
													angleToLookCriminal += TWOPI;

												float neededTurnToCriminal = angleToLookCriminal - angleToFace;

												if (neededTurnToCriminal > DEGTORAD(150.0f) && neededTurnToCriminal < DEGTORAD(210.0f)) {
													COP(ped)->m_bStopAndShootDisabledZone = true;
												}
											}
										}
									}
									pd->m_fRotationDest = PedLogic_WrapDestRotation(General_LimitRadianAngle(angleToFace), pd->m_fRotationCur);

									if (oldDestRot == pd->m_fRotationDest && (*Timer_GetTimeInMilliseconds()) > pd->m_nPedStateTimer) {
										pd->m_nPedStateTimer = (*Timer_GetTimeInMilliseconds()) + 200;
										pd->m_fRotationDest += HALFPI;
									}
								}
							}
						}
					}

					if (pd->m_nPedState != PED_WANDER_PATH && pd->m_nPedState != PED_FLEE_ENTITY)
						pd->m_pNextPathNode = nil;

					pd->bHitSomethingLastFrame = true;
					break;
				}
				case ENTITY_TYPE_VEHICLE:
				{
					CVehicle* collidingVeh = ((CVehicle*)collidingEnt);
					float collidingVehSpeedSqr = VMagSqr(PVEC(PHYS(collidingVeh)->m_vecMoveSpeed));

					if (collidingVeh == pd->m_pMyVehicle)
						pd->bCollidedWithMyVehicle = true;

										// Ignore bogus damage impulses from the vehicle carrying or just beneath this ped.
					if (collidingVeh == (void*)pd->m_pCurrentPhysSurface || (rouz.glue_on_vehs && collidingVeh == (void*)pd->m_pCurSurface) || (pd->bWasStanding && collidingVeh == (void*)previousPhysSurface)) { // rouz edit (Claude)
						ph->m_fDamageImpulse = 0.0f;
						ph->m_pDamageEntity = nil;
						pd->bHitSomethingLastFrame = false;
						break;
					}

					float oldHealth = pd->m_fHealth;
					bool playerSufferSound = false;

					if (collidingVehSpeedSqr <= 1.0f / 400.0f) {
						// Delegate the decision to walk around the vehicle to the C implementation
						if (PedLogic_WalksAroundBumpingVehicle(Ped_IsPedInControl((CEntity*)ped), Ped_IsPlayer((CEntity*)ped), pd->m_objective == OBJECTIVE_GOTO_AREA_ON_FOOT
							|| pd->m_objective == OBJECTIVE_RUN_TO_AREA || pd->m_objective == OBJECTIVE_SPRINT_TO_AREA
							|| pd->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || (pd->m_objective == OBJECTIVE_GOTO_ATM_ON_FOOT || pd->m_objective == OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT ||
			pd->m_objective == OBJECTIVE_GOTO_PIZZA_ON_FOOT || pd->m_objective == OBJECTIVE_GOTO_SEAT_ON_FOOT ||
			pd->m_objective == OBJECTIVE_GOTO_SHELTER_ON_FOOT || pd->m_objective == OBJECTIVE_GOTO_BUS_STOP_ON_FOOT))) {

							if (collidingVeh != (void*)pd->m_pCurrentPhysSurface || Ped_IsPlayer((CEntity*)ped)) { // rouz edit (Claude)
								if (!pd->bVehEnterDoorIsBlocked) {
									if (ENT(collidingVeh)->m_status != STATUS_PLAYER || pd->CharCreatedBy == MISSION_CHAR) {

										if (pd->m_nPedState == PED_SEEK_CAR) {
											Ped_SetDirectionToWalkAroundObject(ped, (CEntity*)collidingVeh); // rouz edit (Claude)
											World_Players[World_PlayerInFocus].m_nLastBumpPlayerCarTimer = pd->m_nPedStateTimer;
										} else {
											Ped_SetDirectionToWalkAroundVehicle(ped, collidingVeh);
										}
									} else {
										if ((*Timer_GetTimeInMilliseconds()) >= World_Players[World_PlayerInFocus].m_nLastBumpPlayerCarTimer
											|| pd->m_nPedStateTimer >= (*Timer_GetTimeInMilliseconds())) {

											if (pd->m_nPedState == PED_SEEK_CAR) {
												Ped_SetDirectionToWalkAroundObject(ped, (CEntity*)collidingVeh); // rouz edit (Claude)
												World_Players[World_PlayerInFocus].m_nLastBumpPlayerCarTimer = pd->m_nPedStateTimer;
											} else {
												Ped_SetDirectionToWalkAroundVehicle(ped, collidingVeh);
											}
										} else if (pd->m_fleeFrom != (void*)collidingVeh) { // rouz edit (Claude)
											Ped_SetFleeEntity((CEntity*)ped, (CEntity*)collidingVeh, 4000);
											pd->bUsePedNodeSeek = false;
											Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
										}
									}
								}
							} else {
								float angleLeftToCompleteTurn = Abs(pd->m_fRotationCur - pd->m_fRotationDest);
								if (angleLeftToCompleteTurn < 0.01f && Ped_CanPedJumpThis(ped, (CEntity*)collidingVeh, nil)) { // rouz edit (Claude)
									Ped_SetJump(ped);
								}
							}
						} else if (Ped_IsPlayer((CEntity*)ped) && !pd->bIsInTheAir) {

							if (Ped_IsPedInControl((CEntity*)ped) && PLAYER(((CPlayerPed*)ped))->m_fMoveSpeed == 0.0f
								&& !pd->bIsLooking && (*Timer_GetTimeInMilliseconds()) > pd->m_lookTimer && VEH(collidingVeh)->pDriver) {

								PlayerPed_AnnoyPlayerPed((CPed*)((CPlayerPed*)ped), false);
								Ped_SetLookFlagEntity(ped, (CEntity*)collidingVeh, true, false);
								Ped_SetLookTimer(ped, 1300);

								eWeaponType weaponType = PedWeapon(ped)->m_eWeaponType;
								uint32 weaponSlot = WeaponInfo_GetWeaponInfo(weaponType)->m_nWeaponSlot;
								if (PedLogic_ShakesFistAtDriver(weaponType, weaponSlot)) {
									pd->bShakeFist = true;
								}
							} else {
								Ped_SetLookFlagEntity(ped, (CEntity*)collidingVeh, true, false);
								Ped_SetLookTimer(ped, 500);
							}
						}
					} else {
						// Delegate the impulse the ped feels to the C implementation
						float adjustedImpulse = PedLogic_CarHitAdjustedImpulse(Ped_IsPlayer((CEntity*)ped), pd->bIsStanding, VDot(VScale(FWD(ped), PV2(pd->m_vecAnimMoveDelta).y), PVEC(ph->m_vecDamageNormal)), ph->m_fDamageImpulse, ph->m_fMass); // rouz edit (Claude)
						if (ph->m_fMass / 20.0f < adjustedImpulse)
							DMAudio_PlayOneShot(PHYS(collidingVeh)->m_audioEntityId, SOUND_CAR_PED_COLLISION, adjustedImpulse);

						if (Ped_IsPlayer((CEntity*)ped)) {
							if (adjustedImpulse > 20.0f)
								adjustedImpulse = 20.0f;

							if (adjustedImpulse > 5.0f) {
								if (adjustedImpulse <= 13.0f)
									playerSufferSound = true;
								else
									Ped_Say((CEntity*)ped, SOUND_PED_DAMAGE);
							}

							CColModel *collidingCol = ((CColModel*)ModelRegistry_Collision(ModelRegistry_Get(ENT(collidingVeh)->m_modelIndex))); // rouz edit (ChatGPT)
							CVector colMinVec = CVOf(collidingCol->boundingBox.min);
							CVector colMaxVec = CVOf(collidingCol->boundingBox.max);

							CVector vehColCenterDist = VSub(MMulV(MAT(collidingVeh), VScale(VAdd(colMinVec, colMaxVec), 0.5f)), POS(ped)); // rouz edit (Claude)

							// TLVC = To look vehicle center

							float angleToVehFront = VHeading(FWD(collidingVeh));
							float angleDiffFromLookingFrontTLVC = angleToVehFront - VHeading(vehColCenterDist);
							angleDiffFromLookingFrontTLVC = General_LimitRadianAngle(angleDiffFromLookingFrontTLVC);

							// I don't know why do we use that
							float vehTopRightHeading = Atan2(colMaxVec.x - colMinVec.x, colMaxVec.y - colMinVec.y);

							CVector vehDist = VSub(POS(ped), POS(collidingVeh)); // rouz edit (Claude)
							(vehDist = VNormalise(vehDist));

							// Delegate the check of the side the car comes from to the C implementation
							bool evasiveStep;
							float vehRightVecAndSpeedDotProd = PedLogic_CarHitSideCheck(angleDiffFromLookingFrontTLVC, vehTopRightHeading, collidingVehSpeedSqr,
								VDot(RIGHT(collidingVeh), PVEC(PHYS(collidingVeh)->m_vecMoveSpeed)), VDot(RIGHT(collidingVeh), FWD(ped)),
								VDot(vehDist, PVEC(PHYS(collidingVeh)->m_vecMoveSpeed)), &evasiveStep);
							if (evasiveStep)
								Ped_SetEvasiveStep(ped, (CEntity*)collidingVeh, 1); // rouz edit (Claude)

							if (vehRightVecAndSpeedDotProd <= 0.1f) {
								if (pd->m_nPedState != PED_FIGHT) {
									Ped_SetLookFlagEntity(ped, (CEntity*)collidingVeh, true, false);
									Ped_SetLookTimer(ped, 700);
								}
							} else {
								pd->bIsStanding = false;
								CVector2D collidingEntMoveDir = V2Of(VNeg(PVEC(PHYS(collidingVeh)->m_vecMoveSpeed))); // rouz edit (Claude)
								int dir = Ped_GetLocalDirectionV(ped, collidingEntMoveDir);
								Ped_SetFall((CPed*)ped, 1000, (AnimationId)(dir + ANIM_STD_HIGHIMPACT_FRONT), false);

								float damage;
								if (ENT(collidingVeh)->m_modelIndex == MI_TRAIN) {
									damage = 50.0f;
								} else {
									damage = 20.0f;
								}

								Ped_InflictDamage((CEntity*)ped, (CEntity*)collidingVeh, WEAPONTYPE_RAMMEDBYCAR, damage, PEDPIECE_TORSO, dir); // rouz edit (Claude)
								Ped_Say((CEntity*)ped, SOUND_PED_DAMAGE);
							}
						} else {
							Ped_KillPedWithCar((CEntity*)ped, (CEntity*)collidingVeh, ph->m_fDamageImpulse);
						}

						if (pd->m_pCollidingEntity != collidingEnt)
							pd->bPushedAlongByCar = true;
					}
					if (pd->m_fHealth < oldHealth && playerSufferSound)
						Ped_Say((CEntity*)ped, SOUND_PED_HIT);

					break;
				}
				case ENTITY_TYPE_PED:
				{
					Ped_CollideWithPed(ped, ((CPed*)collidingEnt));
					if (Ped_IsPlayer((CEntity*)((CPed*)collidingEnt))) {
						CPlayerPed *player = ((CPlayerPed*)collidingEnt);
						Ped_Say((CEntity*)ped, SOUND_PED_CHAT);
						if (pd->m_nMoveState > PEDMOVE_STILL && Ped_IsPedInControl((CEntity*)player)) {
							if (PLAYER(player)->m_fMoveSpeed < 1.0f) {
								if (!PED(player)->bIsLooking) {
									if ((*Timer_GetTimeInMilliseconds()) > PED(player)->m_lookTimer) {
										PlayerPed_AnnoyPlayerPed((CPed*)player, false);
										Ped_SetLookFlagEntity((CPed*)player, (CEntity*)ped, true, false);
										Ped_SetLookTimer((CPed*)player, 1300);
										eWeaponType weaponType = PedWeapon(player)->m_eWeaponType;
										uint32 weaponSlot = WeaponInfo_GetWeaponInfo(weaponType)->m_nWeaponSlot;
										if (PedLogic_ShakesFistAtDriver(weaponType, weaponSlot)) {
											PED(player)->bShakeFist = true;
										}
									}
								}
							}
						}
					}
					break;
				}
				default:
					break;
				}
			}
			CVector forceDir;
			if (!pd->bIsInTheAir && pd->m_nPedState != PED_JUMP && ph->m_fDamageImpulse > 0.0f) {
				forceDir = PVEC(ph->m_vecDamageNormal);
				forceDir.z = 0.0f;
				if (!pd->bIsStanding) {
					forceDir = VScale(forceDir, 4.0f); // rouz edit (Claude)
				} else {
					forceDir = VScale(forceDir, 0.5f); // rouz edit (Claude)
				}

				MoveForce(ped, forceDir);
			}
			if ((pd->bIsInTheAir && !PedLogic_DyingOrDead(PED(ped))) || (!pd->bIsStanding && !pd->bWasStanding && pd->m_nPedState == PED_FALL)) {
				if (pd->m_nPedStateTimer > 0 && pd->m_nPedStateTimer <= 1000) {
					forceDir = VSub(POS(ped), PVEC(pd->m_vecHitLastPos)); // rouz edit (Claude)
				} else {
					pd->m_nPedStateTimer = 0;
					PVEC(pd->m_vecHitLastPos) = POS(ped);
					forceDir = V3(0.0f, 0.0f, 0.0f);
				}

				CVector offsetToCheck;
				pd->m_nPedStateTimer++;

				// Delegate the minimum time step to the C implementation
				float adjustedTs = PedLogic_AdjustedTimeStep((*Timer_GetTimeStep()));

				CPad *pad0 = Pad_GetPad(0);
				// Delegate the check that the ped keeps pushing to the C implementation
				if (PedLogic_KeepsPushing(pd->m_nPedStateTimer, adjustedTs, VMagSqr(forceDir), ph->m_nCollisionRecords, forceDir.z)) {

					if (ph->m_nCollisionRecords == 1 && ph->m_aCollisionRecords[0] != nil && (ENT(ph->m_aCollisionRecords[0])->m_type == ENTITY_TYPE_BUILDING)
						&& PedLogic_PushedAgainstWallLong(pd->m_nPedStateTimer, adjustedTs, forceDir.z)) {
						offsetToCheck.x = -forceDir.y;
						offsetToCheck.z = 1.0f;
						offsetToCheck.y = forceDir.x;
						(offsetToCheck = VNormalise(offsetToCheck));

						CVector posToCheck = VAdd(POS(ped), offsetToCheck); // rouz edit (Claude)

						// These are either obstacle or ground to land, I don't know which one.
						float obstacleForFlyingZ, obstacleForFlyingOtherDirZ;
						CColPoint obstacleForFlying, obstacleForFlyingOtherDir;

						// Check is there any room for being knocked up in reverse direction of force
						if (ProcessVerticalLine(posToCheck, -20.0f, &obstacleForFlying, &foundEnt, true, false, false, false, false, false, nil)) {
							obstacleForFlyingZ = obstacleForFlying.point.z;
						} else {
							obstacleForFlyingZ = 500.0f;
						}

						posToCheck = VSub(POS(ped), offsetToCheck); // rouz edit (Claude)

						// Now check for direction of force this time
						if (ProcessVerticalLine(posToCheck, -20.0f, &obstacleForFlyingOtherDir, &foundEnt, true, false, false, false, false, false, nil)) {
							obstacleForFlyingOtherDirZ = obstacleForFlyingOtherDir.point.z;
						} else {
							obstacleForFlyingOtherDirZ = 501.0f;
						}
						int16 flyDir = 0;
						float feetZ = POS(ped).z - FEET_OFFSET;
#ifdef FIX_BUGS
						if (obstacleForFlyingZ > feetZ && obstacleForFlyingZ < 500.0f)
							flyDir = 1;
						else if (obstacleForFlyingOtherDirZ > feetZ && obstacleForFlyingOtherDirZ < 501.0f)
							flyDir = 2;
#else
						if ((obstacleForFlyingZ > feetZ && obstacleForFlyingOtherDirZ < 500.0f) || (obstacleForFlyingZ > feetZ && obstacleForFlyingOtherDirZ > feetZ))
							flyDir = 1;
						else if (obstacleForFlyingOtherDirZ > feetZ && obstacleForFlyingZ < 499.0f)
							flyDir = 2;
#endif

						if (flyDir > 0 && !pd->bHeadStuckInCollision) {
							MatSetTranslateOnly(MAT(ped), flyDir == 2 ? CVOf(obstacleForFlyingOtherDir.point) : CVOf(obstacleForFlying.point));
							POS(ped).z += FEET_OFFSET;
							Matrix_UpdateRW(MAT(ped));
							Ped_SetLanding(ped);
							pd->bIsStanding = true;
						}
						if (obstacleForFlyingZ < obstacleForFlyingOtherDirZ) {
							offsetToCheck = VScale(offsetToCheck, -1.0f); // rouz edit (Claude)
						}
						offsetToCheck.z = 1.0f;
						forceDir = VScale(offsetToCheck, 4.0f); // rouz edit (Claude)
						forceDir.z = 4.0f;
						MoveForce(ped, forceDir);

						// What was that for?? It pushes player inside of collision sometimes and kills him.
#ifdef FIX_BUGS
						if (!Ped_IsPlayer((CEntity*)ped))
#endif
						POS(ped) = VAdd(POS(ped), VScale(offsetToCheck, 0.25f)); // rouz edit (Claude)

						pd->m_fRotationCur = General_GetRadianAngleBetweenPoints(offsetToCheck.x, offsetToCheck.y, 0.0f, 0.0f);
						pd->m_fRotationCur = General_LimitRadianAngle(pd->m_fRotationCur);
						pd->m_fRotationDest = pd->m_fRotationCur;
						Placeable_SetHeading(Entity_GetPlaceable((CEntity*)ped), pd->m_fRotationCur);

						if (pd->m_nPedState != PED_FALL && !pd->bIsPedDieAnimPlaying) {
							Ped_SetFall((CPed*)ped, 1000, ANIM_STD_HIGHIMPACT_BACK, true);
						}
						pd->bIsInTheAir = false;
					} else if (PVEC(ph->m_vecDamageNormal).z > 0.4f) {
						if (pd->m_nPedState == PED_JUMP) {
							if (pd->m_nWaitTimer <= 2000) {
								if (pd->m_nWaitTimer < 1000)
									pd->m_nWaitTimer += Timer_GetTimeStepInMilliseconds();
							} else {
								pd->m_nWaitTimer = 0;
							}
						}
						forceDir = PVEC(ph->m_vecDamageNormal);
						forceDir.z = 0.0f;
						(forceDir = VNormalise(forceDir));
						if (pd->m_nPedState != PED_JUMP || pd->m_nWaitTimer >= 300) {
							MoveForce(ped, VScale(forceDir, 2.0f)); // rouz edit (Claude)
						} else {
							MoveForce(ped, VScale(forceDir, -4.0f)); // rouz edit (Claude)
						}
					}
				} else if (((*Timer_GetFrameCounter()) + ed->m_randomSeed % 256 + 3) & 7) {
					if (Ped_IsPlayer((CEntity*)ped) && pd->m_nPedState != PED_JUMP && Pad_JumpJustDown(pad0)) {
						int16 padWalkX = Pad_GetPedWalkLeftRight(pad0);
						int16 padWalkY = Pad_GetPedWalkUpDown(pad0);
						if (PedLogic_PadIsWalking(padWalkX, padWalkY)) {
							pd->m_fRotationDest = General_GetRadianAngleBetweenPoints(0.0f, 0.0f, -padWalkX, padWalkY);
							pd->m_fRotationDest -= TheCamera.Orientation;
							pd->m_fRotationDest = General_LimitRadianAngle(pd->m_fRotationDest);
							pd->m_fRotationCur = pd->m_fRotationDest;
							Placeable_SetHeading(Entity_GetPlaceable((CEntity*)ped), pd->m_fRotationCur);
						}
						Ped_SetJump(ped);
						pd->m_nPedStateTimer = 0;
						PVEC(pd->m_vecHitLastPos) = POS(ped);

						// Why? forceDir is unused after this point.
						forceDir = V3(0.0f, 0.0f, 0.0f);
					} else if (Ped_IsPlayer((CEntity*)ped)) {
						int16 padWalkX = Pad_GetPedWalkLeftRight(pad0);
						int16 padWalkY = Pad_GetPedWalkUpDown(pad0);
						if (PedLogic_PadIsWalking(padWalkX, padWalkY)) {
							pd->m_fRotationDest = General_GetRadianAngleBetweenPoints(0.0f, 0.0f, -padWalkX, padWalkY);
							pd->m_fRotationDest -= TheCamera.Orientation;
							pd->m_fRotationDest = General_LimitRadianAngle(pd->m_fRotationDest);
							pd->m_fRotationCur = pd->m_fRotationDest;
							Placeable_SetHeading(Entity_GetPlaceable((CEntity*)ped), pd->m_fRotationCur);
						}
						CAnimBlendAssociation *jumpAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_JUMP_GLIDE);

						if (!jumpAssoc)
							jumpAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_FALL_GLIDE);

						if (jumpAssoc) {
							jumpAssoc->blendDelta = -3.0f;
							jumpAssoc->flags |= ASSOC_DELETEFADEDOUT;
						}
						if (pd->m_nPedState == PED_JUMP)
							pd->m_nPedState = PED_IDLE;
					} else {
						CAnimBlendAssociation *jumpAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_JUMP_GLIDE);

						if (!jumpAssoc)
							jumpAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_FALL_GLIDE);

						if (jumpAssoc) {
							jumpAssoc->blendDelta = -3.0f;
							jumpAssoc->flags |= ASSOC_DELETEFADEDOUT;
						}
					}
				} else {
					offsetToCheck = POS(ped);
					offsetToCheck.z += 0.5f;

					if (ProcessVerticalLine(offsetToCheck, POS(ped).z - FEET_OFFSET, &foundCol, &foundEnt, true, true, false, true, false, false, nil)) {
						if (!pd->bHeadStuckInCollision || FEET_OFFSET + foundCol.point.z < POS(ped).z) {
							POS(ped).z = FEET_OFFSET + foundCol.point.z;
							Matrix_UpdateRW(MAT(ped));
							if (pd->bHeadStuckInCollision)
								pd->bHeadStuckInCollision = false;
						}
						Ped_SetLanding(ped);
						pd->bIsStanding = true;
					}
				}
			} else if (pd->m_nPedStateTimer < 1001) {
				pd->m_nPedStateTimer = 0;
			}
		}

		if (pd->bIsDucking)
			Ped_Duck(ped);

		if (pd->bStartWanderPathOnFoot) {
			if (Ped_IsPedInControl((CEntity*)ped)) {
				Ped_ClearAll(ped);
				Ped_SetWanderPath(ped, pd->m_nPathDir);
				pd->bStartWanderPathOnFoot = false;
			} else if (pd->m_nPedState == PED_DRIVING) {
				pd->bWanderPathAfterExitingCar = true;
				Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_LEAVE_CAR, pd->m_pMyVehicle);
				pd->bStartWanderPathOnFoot = false;
			}
		}

		if (!rouz.realistic_physics && PedLogic_InAirDrag(pd->bIsStanding, PVEC(ph->m_vecMoveSpeed).z) && !PlayerSwim_CanFreeFall(ped)) { // rouz edit (Claude): the real air drag does it in the realistic physics mode, and the free fall's own when it's about to take over
			// Delegate the air resistance to the C implementation
			float airResistance = PedLogic_AirResistanceFactor((*Timer_GetTimeStep()));

			PVEC(ph->m_vecMoveSpeed) = VScale(PVEC(ph->m_vecMoveSpeed), airResistance); // rouz edit (Claude)
		}
		// Delegate the decision to process the physics to the C implementation
		if (PedLogic_NeedsPhysicsProcess(Ped_IsPlayer((CEntity*)ped), pd->bIsStanding, PVEC(ph->m_vecMoveSpeed).x, PVEC(ph->m_vecMoveSpeed).y, PVEC(ph->m_vecMoveSpeed).z, pd->m_nMoveState,
			PV2(pd->m_vecAnimMoveDelta).x, PV2(pd->m_vecAnimMoveDelta).y, pd->m_nPedState == PED_JUMP, pd->bIsInTheAir, pd->m_pCurrentPhysSurface != nil)) {

			Physical_ProcessControlImpl((CEntity*)ped);
		} else {
			ed->bHasContacted = false;
			ed->bIsInSafePosition = false;
			ed->bWasPostponed = false;
			ed->bHasHitWall = false;
			ph->m_nCollisionRecords = 0;
			ed->bHasCollided = false;
			ph->m_nDamagePieceType = 0;
			ph->m_fDamageImpulse = 0.0f;
			ph->m_pDamageEntity = nil;
			PVEC(ph->m_vecTurnFriction) = V3(0.0f, 0.0f, 0.0f);
			PVEC(ph->m_vecMoveFriction) = V3(0.0f, 0.0f, 0.0f);
		}

		if (pd->m_nPedState != PED_DIE || pd->bIsPedDieAnimPlaying) {
			Ped_RequestDelayedWeapon(ped);
			Ped_PlayFootSteps(ped);
			if (pd->m_nPedState != PED_DEAD) {
				Ped_CalculateNewVelocity(ped);
				Ped_CalculateNewOrientation(ped);
			}
			Ped_UpdatePosition(ped);
			if (Ped_IsPedInControl((CEntity*)ped) && !pd->bIsStanding && !ph->m_pDamageEntity && !PlayerSwim_IsActive(ped)) { // rouz edit (Claude)
				if (pd->m_attachedTo) {
					pd->bIsInTheAir = false;
				} else if (Ped_CheckIfInTheAir(ped)) {
					Ped_SetInTheAir(ped);
					pd->bHeadStuckInCollision = false;
				}
			}
			if (pd->bHeadStuckInCollision) {
				CVector posToCheck = POS(ped);
				posToCheck.z += 0.9f;
				if (!World_TestSphereAgainstWorld(posToCheck, 0.2f, (CEntity*)ped, true, true, false, true, false, false))
					pd->bHeadStuckInCollision = false;
			}
			Ped_ProcessObjective(ped);
			if (!pd->bIsAimingGun) {
				if (pd->bIsRestoringGun)
					Ped_RestoreGunPosition(ped);
			} else {
				Ped_AimGun(ped);
			}

			if (pd->bIsLooking) {
				Ped_MoveHeadToLook(ped);
			} else if (pd->bIsRestoringLook) {
				Ped_RestoreHeadPosition(ped);
			}

			if (pd->bIsInTheAir)
				Ped_InTheAir(ped);

			if (pd->bUpdateAnimHeading) {
				if (pd->m_nPedState != PED_GETUP && pd->m_nPedState != PED_FALL) {
					pd->m_fRotationCur -= HALFPI;
					pd->m_fRotationDest = pd->m_fRotationCur;
					pd->bUpdateAnimHeading = false;
				}
			}

			if (pd->m_nWaitState != WAITSTATE_FALSE)
				Ped_Wait(ped);

#ifdef CANCELLABLE_CAR_ENTER
			static bool cancelJack = false;
			if (Ped_IsPlayer((CEntity*)ped)) {
				if (PedLogic_EnteringCar(PED(ped)) && pd->m_pVehicleAnim) {
					CPad *pad = Pad_GetPad(0);

					if (!(Pad_ArePlayerControlsDisabled((pad)))) {
						int vehAnim = pd->m_pVehicleAnim->animId;

						int16 padWalkX = Pad_GetPedWalkLeftRight(pad);
						int16 padWalkY = Pad_GetPedWalkUpDown(pad);
						if (PedLogic_PadIsWalking(padWalkX, padWalkY)) {
							if (PedLogic_IsOpenDoorAnim(vehAnim)) {

								if (!VEH(pd->m_pMyVehicle)->pDriver) {
									cancelJack = false;
									pd->bCancelEnteringCar = true;
								} else
									cancelJack = true;
							// Use the complete C association at the original native operation boundary
							} else if (vehAnim == ANIM_STD_QUICKJACK && AnimAssociation_GetTimeLeft(pd->m_pVehicleAnim) > 0.75f) {
								cancelJack = true;
							} else if (PedLogic_IsPullOutAnim(vehAnim)) {
								pd->bCancelEnteringCar = true;
								cancelJack = false;
							}
						}
						// Use the complete C association at the original native operation boundary
						if (cancelJack && vehAnim == ANIM_STD_QUICKJACK && AnimAssociation_GetTimeLeft(pd->m_pVehicleAnim) > 0.75f && AnimAssociation_GetTimeLeft(pd->m_pVehicleAnim) < 0.78f) {
							cancelJack = false;
							Ped_QuitEnteringCar(ped);
							Ped_RestorePreviousObjective(ped);
						}
						if (cancelJack && (PedLogic_IsPullOutAnim(vehAnim))) {
							cancelJack = false;
							pd->bCancelEnteringCar = true;
						}
					}
				} else
					cancelJack = false;
			}
#endif

			switch (pd->m_nPedState) {
				case PED_IDLE:
					Ped_Idle(ped);
					break;
				case PED_LOOK_ENTITY:
				case PED_LOOK_HEADING:
					Ped_Look(ped);
					break;
				case PED_WANDER_RANGE:
					// III has these in here(and they were unused):
					/*
					WanderRange();
					CheckAroundForPossibleCollisions();
					*/
					break;
				case PED_WANDER_PATH:
					Ped_WanderPath(ped);
					break;
				case PED_ENTER_CAR:
				case PED_CARJACK:
				{
					break;
				}
				case PED_FLEE_POS:
					Ped_ms_vec2DFleePosition = PV2(pd->m_fleeFromPos);
					Ped_Flee(ped);
					break;
				case PED_FLEE_ENTITY:
					if (!pd->m_fleeFrom) {
						pd->bMakeFleeScream = false;
						Ped_SetIdle((CEntity*)ped);
						break;
					}

					if ((*Timer_GetTimeInMilliseconds()) <= pd->m_nPedStateTimer)
						break;

					Ped_ms_vec2DFleePosition = V2Of(POS(pd->m_fleeFrom)); // rouz edit (Claude)
					Ped_Flee(ped);
					break;
				case PED_FOLLOW_PATH:
					Ped_FollowPath(ped);
					break;
				case PED_PAUSE:
					Ped_Pause(ped);
					break;
				case PED_ATTACK:
					Ped_Attack(ped);
					break;
				case PED_FIGHT:
					Ped_Fight(ped);
					break;
				case PED_CHAT:
					Ped_Chat(ped);
					break;
				case PED_AIM_GUN:
					if (pd->m_pPointGunAt && (ENT(pd->m_pPointGunAt)->m_type == ENTITY_TYPE_PED)
#ifdef FIX_BUGS
				        && !Weapon_IsTypeMelee(PedWeapon(ped))
#endif
						&& Ped_CanSeeEntity((CEntity*)(((CPed*)pd->m_pPointGunAt)), (CEntity*)ped, CAN_SEE_ENTITY_ANGLE_THRESHOLD * 2)) {
						Ped_ReactToPointGun((CEntity*)((CPed*)pd->m_pPointGunAt), (CEntity*)ped);
					}
					Ped_PointGunAt(ped);
					break;
				case PED_SEEK_CAR:
					Ped_SeekCar(ped);
					break;
				case PED_SEEK_IN_BOAT:
					Ped_SeekBoatPosition(ped);
					break;
				case PED_BUY_ICECREAM:
					Ped_BuyIceCream(ped);
					break;
				case PED_INVESTIGATE:
					Ped_InvestigateEvent(ped);
					break;
				case PED_ON_FIRE:
					if (Ped_IsPlayer((CEntity*)ped))
						break;

					if ((*Timer_GetTimeInMilliseconds()) <= pd->m_fleeTimer) {
						if (pd->m_pFire) {
							if (pd->m_fleeFrom) {
								Ped_ms_vec2DFleePosition = V2Of(POS(pd->m_fleeFrom)); // rouz edit (Claude)
							} else {
								Ped_ms_vec2DFleePosition = PV2(pd->m_fleeFromPos);
							}
							Ped_Flee(ped);
						} else {
							pd->m_nLastPedState = PED_NONE;
							Ped_SetWanderPath(ped, 0);
							Ped_SetWaitState((CEntity*)ped, WAITSTATE_FINISH_FLEE, 0);
						}
					} else {
						if (pd->m_pFire)
							Fire_Extinguish(pd->m_pFire);
					}
					break;
				case PED_ANSWER_MOBILE:
					Ped_AnswerMobile(ped);
					break;
				case PED_FALL:
					Ped_Fall(ped);
					break;
				case PED_GETUP:
					Ped_SetGetUp(ped);
					break;
#ifdef GTA_TRAIN
				case PED_ENTER_TRAIN:
					Ped_EnterTrain(ped);
					break;
				case PED_EXIT_TRAIN:
					Ped_ExitTrain(ped);
					break;
#endif
				case PED_DRIVING:
				{
					if (!pd->m_pMyVehicle) {
						pd->bInVehicle = false;
						Entity_FlagToDestroyWhenNextProcessed((CEntity*)ped);
						return;
					}

#ifdef CAR_AIRBREAK
					if (Ped_IsPlayer((CEntity*)ped)) {
						CPad* pad = Pad_GetPad(0);
						if (!(Pad_ArePlayerControlsDisabled((pad)))) {
							if (Pad_GetHorn(pad)) {
								float c = Cos(pd->m_fRotationCur);
								float s = Sin(pd->m_fRotationCur);
								RIGHT(pd->m_pMyVehicle) = V3(1.0f, 0.0f, 0.0f);
								FWD(pd->m_pMyVehicle) = V3(0.0f, 1.0f, 0.0f);
								UP(pd->m_pMyVehicle) = V3(0.0f, 0.0f, 1.0f);
								if (Pad_GetAccelerate(pad)) {
									MoveForce(pd->m_pMyVehicle, FWD(ped) * 30.0f);
								}
								else if (Pad_GetBrake(pad)) {
									MoveForce(pd->m_pMyVehicle, -FWD(ped) * 30.0f);
								}
								else {
									int16 lr = Pad_GetSteeringLeftRight(pad);
									if (lr < 0) {
										//m_pMyVehicle->ApplyTurnForce(20.0f * -GetRight(), GetForward());
										MoveForce(pd->m_pMyVehicle, -RIGHT(ped) * 30.0f);
									}
									else if (lr > 0) {
										MoveForce(pd->m_pMyVehicle, RIGHT(ped) * 30.0f);
									}
									else {
										Physical_ApplyMoveForce(PHYS(pd->m_pMyVehicle), 0.0f, 0.0f, 50.0f);
									}
								}
							}
						}
					}
#endif

					if (VEH(pd->m_pMyVehicle)->pDriver == ped) {
						Ped_DriveVehicle(ped);
						if (!pd->m_pMyVehicle)
							return;
					} else {
						Ped_LookForSexyPeds(ped);
						Ped_LookForSexyCars(ped);
					}

					if (!Ped_IsPlayer((CEntity*)ped) && (VEH(pd->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BOAT)
						&& PED(FindPlayerPed())->m_pCurrentPhysSurface == (void*)pd->m_pMyVehicle // rouz edit (Claude)
						&& (pd->CharCreatedBy != MISSION_CHAR || !pd->bIsPlayerFriend)) {
						Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_KILL_CHAR_ON_BOAT, FindPlayerPed());
						Ped_Say((CEntity*)ped, SOUND_PED_CAR_JACKED);
					}

					break;
				}
				case PED_DIE:
					Ped_Die(ped);
					break;
				case PED_HANDS_UP:
					if (pd->m_pedStats->m_flags & STAT_GUN_PANIC) {
						if (!RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_HANDSCOWER)) {
							// Use the complete C animation manager at the original call boundary
							AnimManager_AddAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_HANDSCOWER);
							Ped_Say((CEntity*)ped, SOUND_PED_HANDS_COWER);
						}
					} else if (!RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_HANDSUP)) {
						// Use the complete C animation manager at the original call boundary
						AnimManager_AddAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_HANDSUP);
						Ped_Say((CEntity*)ped, SOUND_PED_HANDS_UP);
					}
					break;
				default:
					break;
			}
			Ped_SetMoveAnim((CEntity*)ped);
			if (pd->bPedIsBleeding || pd->m_bleedCounter != 0) {
				if (Game_nastyGame) {
					if (pd->m_bleedCounter != 0)
						pd->m_bleedCounter--;

					if (!((*Timer_GetFrameCounter()) & 3)) {
						CVector cameraDist = VSub(POS(ped), (*Camera_GetPositionPtr())); // rouz edit (Claude)
						if (VMagSqr(cameraDist) < sq(50.0f)) {

							float length = (General_GetRandomNumber() & 127) * 0.0015f + 0.15f;
							CVector bloodPos = V3(
								((General_GetRandomNumber() & 127) - 64) * 0.007f,
								((General_GetRandomNumber() & 127) - 64) * 0.007f,
								1.0f);
							bloodPos = VAdd(bloodPos, POS(ped)); // rouz edit (Claude)

							Shadows_AddPermanentShadow(SHADOWTYPE_DARK, gpBloodPoolTex, (&bloodPos), length, 0.0f, 0.0f, -length, 255, 255, 0, 0, 4.0f, ((General_GetRandomNumber() & 4095) + 2000), 1.0f);
						}
					}
				}
			}
			Ped_ServiceTalking((CEntity*)ped);
			if (pd->bInVehicle && !pd->m_pMyVehicle)
				pd->bInVehicle = false;

			if (pd->bHeldHostageInCar) {
				if (pd->m_pMyVehicle && VEH(pd->m_pMyVehicle)->pDriver && Ped_IsPlayer((CEntity*)VEH(pd->m_pMyVehicle)->pDriver)) {
					Ped_Say((CEntity*)ped, SOUND_PED_FLEE_SPRINT);
				}
			}

			if (pd->m_delayedSoundID >= 0 && (*Timer_GetTimeInMilliseconds()) > pd->m_delayedSoundTimer) {
				Ped_Say((CEntity*)ped, pd->m_delayedSoundID);
				pd->m_delayedSoundID = -1;
				pd->m_delayedSoundTimer = 0;
			}

			// Delegate the fanny magnet test to the C implementation
			if (PedLogic_FannyMagnetPullsPed(Ped_bFannyMagnetCheat, pd->m_nPedType, pd->m_pedStats->m_sexiness, pd->m_leader != nil)) {
				Ped_SetLeader(ped, (CEntity*)(FindPlayerPed())); // rouz edit (Claude)
			}

		} else {
			// Delegate the decision to set the ped dead to the C implementation
			if (PedLogic_ShouldBeSetDead(pd->bIsStanding, pd->m_pCurrentPhysSurface != nil, Ped_IsPlayer((CEntity*)ped), ph->bIsInWater, ed->bUsesCollision)) {
				Ped_SetDead(ped);
			}
			pd->m_pCurrentPhysSurface = nil;
		}
	} else
		Ped_ServiceTalking((CEntity*)ped);
}

int32
Ped_ProcessEntityCollisionImpl(CPed *ped, CEntity *collidingEnt, CColPoint *collidingPoints)
{
	CPhysicalData *ph = PHYS(ped);
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	bool collidedWithBoat = false;
	bool belowTorsoCollided = false;
	float gravityEffect = -0.15f * (*Timer_GetTimeStep());
	CColPoint intersectionPoint;
	CColLine ourLine;

		// Keep the previous surface so same-vehicle contact can preserve its local anchor.
	CPhysical *previousPhysSurface = pd->m_pCurrentPhysSurface;

	CColModel *ourCol = ((CColModel*)ModelRegistry_Collision(ModelRegistry_Get(ed->m_modelIndex))); // rouz edit (ChatGPT)
	CColModel *hisCol = ((CColModel*)ModelRegistry_Collision(ModelRegistry_Get(ENT(collidingEnt)->m_modelIndex))); // rouz edit (ChatGPT)

	if (!ed->bUsesCollision && !ph->bJustCheckCollision)
		return 0;

	if ((ENT(collidingEnt)->m_type == ENTITY_TYPE_VEHICLE) && (VEH(((CVehicle*)collidingEnt))->m_vehType == VEHICLE_TYPE_BOAT))
		collidedWithBoat = true;

	// ofc we're not vehicle
	if (!ph->m_bIsVehicleBeingShifted && !ph->bSkipLineCol && !(ENT(collidingEnt)->m_type == ENTITY_TYPE_PED)) {
		if (!ed->bCollisionProcessed) {
			pd->m_pCurrentPhysSurface = nil;
			if (pd->bIsStanding) {
				pd->bIsStanding = false;
				pd->bWasStanding = true;
			}
			ed->bCollisionProcessed = true;
			pd->m_fCollisionSpeed += VMag2D(PVEC(ph->m_vecMoveSpeed)) * (*Timer_GetTimeStep());
			pd->bStillOnValidPoly = false;
			// Delegate the decision to forget the stored polygon to the C implementation
			if (PedLogic_ForgetsStoredPoly(Ped_IsPlayer((CEntity*)ped), pd->m_fCollisionSpeed, pd->m_nPedState)) {
				pd->m_collPoly.valid = false;
				pd->m_fCollisionSpeed = 0.0f;
				pd->bHitSteepSlope = false;
			} else {
				CVector pos = POS(ped);
				float potentialGroundZ = POS(ped).z - FEET_OFFSET;
				if (pd->bWasStanding) {
					pos.z += -0.25f;
					potentialGroundZ += gravityEffect;
				}
				if (StoredPoly_IsValidVerticalLine(COLLISION_POINT_REF(pos),potentialGroundZ,&intersectionPoint,&pd->m_collPoly)) {
					pd->bStillOnValidPoly = true;
					if(!pd->bHeadStuckInCollision || FEET_OFFSET + intersectionPoint.point.z < POS(ped).z) {
						POS(ped).z = FEET_OFFSET + intersectionPoint.point.z;
						if (pd->bHeadStuckInCollision)
							pd->bHeadStuckInCollision = false;
					}
					PVEC(ph->m_vecMoveSpeed).z = 0.0f;
					pd->bIsStanding = true;
				} else {
					pd->m_collPoly.valid = false;
					pd->m_fCollisionSpeed = 0.0f;
					pd->bHitSteepSlope = false;
				}
			}
		}

		if (!pd->bStillOnValidPoly) {
			CVector potentialCenter = POS(ped);
			potentialCenter.z = POS(ped).z - 0.52f;

			// 0.52f should be a ped's approx. radius
			float totalRadiusWhenCollided = Entity_GetBoundRadius(ENT(collidingEnt)) + 0.52f - gravityEffect;
			if (pd->bWasStanding) {
				if (collidedWithBoat) {
					potentialCenter.z += 2.0f * gravityEffect;
					totalRadiusWhenCollided += Abs(gravityEffect);
				} else {
					potentialCenter.z += gravityEffect;
				}
			}
			if (sq(totalRadiusWhenCollided) > VMagSqr(VSub(potentialCenter, BoundCentre(collidingEnt)))) { // rouz edit (Claude)
				ourLine.p0 = ToCV(POS(ped));
				ourLine.p1 = ToCV(POS(ped));
				ourLine.p1.z = POS(ped).z - FEET_OFFSET;
				if (pd->bWasStanding) {
					ourLine.p1.z = ourLine.p1.z + gravityEffect;
					ourLine.p0.z = ourLine.p0.z + -0.25f;
				}
				float minDist = 1.0f;
				belowTorsoCollided = CollisionModel_ProcessVerticalLine(&ourLine, MAT(collidingEnt)->f, hisCol,
					&intersectionPoint, &minDist, false, &pd->m_collPoly, &Collision_ms_colModelCache);

				if (collidedWithBoat && pd->bWasStanding && !belowTorsoCollided) {
					ourLine.p0.z = ourLine.p1.z;
					ourLine.p1.z = ourLine.p1.z + gravityEffect;
					belowTorsoCollided = CollisionModel_ProcessVerticalLine(&ourLine, MAT(collidingEnt)->f, hisCol,
						&intersectionPoint, &minDist, false, &pd->m_collPoly, &Collision_ms_colModelCache);
				}
				if (belowTorsoCollided) {
						if (!pd->bIsStanding
							|| FEET_OFFSET + intersectionPoint.point.z > POS(ped).z
							|| collidedWithBoat && 3.12f + intersectionPoint.point.z > POS(ped).z) {

							if (!(ENT(collidingEnt)->m_type == ENTITY_TYPE_VEHICLE) && !(ENT(collidingEnt)->m_type == ENTITY_TYPE_OBJECT)) {
								pd->m_pCurSurface = collidingEnt;
								References_RegisterReference((CEntity*)collidingEnt, ((CEntity**)&pd->m_pCurSurface));
								pd->bTryingToReachDryLand = false;
								pd->bOnBoat = false;
							} else {
								pd->m_pCurrentPhysSurface = (CPhysical*)collidingEnt;
								References_RegisterReference((CEntity*)collidingEnt, ((CEntity**)&pd->m_pCurrentPhysSurface));
								PVEC(pd->m_vecOffsetFromPhysSurface) = VSub(CVOf(intersectionPoint.point), POS(collidingEnt)); // rouz edit (Claude)
																// Initialise the local carry anchor when stepping onto a new physical surface.
								bool sameCarrySurface = previousPhysSurface == pd->m_pCurrentPhysSurface || pd->m_pCurSurface == collidingEnt;
								if (!sameCarrySurface || !pd->bWasStanding) {
									CMatrix surfaceInv = { 0 };
									MatrixMath_Invert(surfaceInv.f, MAT(pd->m_pCurrentPhysSurface)->f); // rouz edit (Claude)
									PVEC(pd->surf_rel_origin) = MMulV(&surfaceInv, CVOf(intersectionPoint.point)); // rouz edit (Claude)
								}
																pd->m_pCurSurface = collidingEnt;
								References_RegisterReference((CEntity*)collidingEnt, ((CEntity**)&pd->m_pCurSurface));
								pd->m_collPoly.valid = false;
								if ((ENT(collidingEnt)->m_type == ENTITY_TYPE_VEHICLE) && (VEH(((CVehicle*)collidingEnt))->m_vehType == VEHICLE_TYPE_BOAT)) {
									pd->bOnBoat = true;
								} else {
									pd->bOnBoat = false;
								}
							}

							if (!pd->bHeadStuckInCollision || FEET_OFFSET + intersectionPoint.point.z < POS(ped).z) {
								POS(ped).z = FEET_OFFSET + intersectionPoint.point.z;
								if (pd->bHeadStuckInCollision)
									pd->bHeadStuckInCollision = false;
							}
							ph->m_nSurfaceTouched = intersectionPoint.surfaceB;
							if (ph->m_nSurfaceTouched == SURFACE_STEEP_CLIFF) {
								pd->bHitSteepSlope = true;
								PVEC(ph->m_vecDamageNormal) = CVOf(intersectionPoint.normal);
							}
						}

						float upperSpeedLimit = 0.33f;
						float lowerSpeedLimit = -0.25f;
												// Measure landing impact relative to the vehicle at the actual foot contact
						CVector landingVelocity = PVEC(ph->m_vecMoveSpeed);
						if (rouz.glue_on_vehs && (ENT(collidingEnt)->m_type == ENTITY_TYPE_VEHICLE) && !collidedWithBoat)
							landingVelocity = VSub(landingVelocity, PointSpeed(((CPhysical*)collidingEnt), VSub(CVOf(intersectionPoint.point), POS(collidingEnt)))); // rouz edit (Claude)
						float speed = VMag2D(landingVelocity);
												// Delegate the speed limits of the landing to the C implementation
												PedLogic_LandingLimits(pd->m_nPedState == PED_IDLE, &upperSpeedLimit, &lowerSpeedLimit);
						CAnimBlendAssociation *fallAnim = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_FALL);
												// Use relative impact speed for both landing damage paths and the hit direction
						// Delegate the decision about the landing to the C implementation
						if (PedLogic_LandingHurts(pd->bWasStanding, speed, upperSpeedLimit, pd->bPushedAlongByCar, landingVelocity.z, lowerSpeedLimit, pd->m_pCollidingEntity == collidingEnt)) {

							float damage2;
							float damage = PedLogic_LandingDamage(speed, landingVelocity.z, &damage2);

							uint8 dir = 2; // from backward
							if (General_AbsEitherAbove(landingVelocity.x, landingVelocity.y, 0.01f)) {
								CVector2D offset = V2Of(VNeg(landingVelocity)); // rouz edit (Claude)
								dir = Ped_GetLocalDirectionV(ped, offset);
							}
							if (SurfaceTable_IsSoftLanding(intersectionPoint.surfaceB)) // rouz edit (ChatGPT)
								damage *= 0.5f;

							Ped_InflictDamage((CEntity*)ped, collidingEnt, WEAPONTYPE_FALL, damage, PEDPIECE_TORSO, dir);
							if (Ped_IsPlayer((CEntity*)ped) && damage2 > 5.0f)
								Ped_Say((CEntity*)ped, SOUND_PED_LAND);

						} else if (PedLogic_LandingBumps(pd->bWasStanding, fallAnim != nil, (*Timer_GetTimeStep()), landingVelocity.z)) {
							Ped_InflictDamage((CEntity*)ped, collidingEnt, WEAPONTYPE_FALL, 15.0f, PEDPIECE_TORSO, 2);
						}
												PVEC(ph->m_vecMoveSpeed).z = 0.0f;
						pd->bIsStanding = true;
												// Keep the resolved support height and vertical carrier motion for subsequent collision passes
						if (rouz.glue_on_vehs && pd->m_pCurrentPhysSurface == (void*)collidingEnt // rouz edit (Claude)
							&& (ENT(collidingEnt)->m_type == ENTITY_TYPE_VEHICLE) && !collidedWithBoat) {
							CVector footPoint = VSub(POS(ped), V3(0.0f, 0.0f, FEET_OFFSET)); // rouz edit (Claude)
							CVector anchorPoint = MMulV(MAT(collidingEnt), PVEC(pd->surf_rel_origin)); // rouz edit (Claude)
							PVEC(pd->surf_rel_origin) = VAdd(PVEC(pd->surf_rel_origin), VMul3x3(V3(0.0f, 0.0f, footPoint.z - anchorPoint.z), MAT(collidingEnt))); // rouz edit (Claude)
							PVEC(pd->m_vecOffsetFromPhysSurface) = VSub(footPoint, POS(collidingEnt)); // rouz edit (Claude)
							PVEC(ph->m_vecMoveSpeed).z = PointSpeed(pd->m_pCurrentPhysSurface, PVEC(pd->m_vecOffsetFromPhysSurface)).z;
						}
										} else {
					pd->bOnBoat = false;
				}
			}
		}
	}

	int ourCollidedSpheres = CollisionModel_ProcessColModels(MAT(ped)->f, ourCol, MAT(collidingEnt)->f, hisCol, collidingPoints, nil, nil, &Collision_ms_colModelCache);
		// Let the standing contact support the feet without pushing the carrier and ped apart
	if (rouz.glue_on_vehs && pd->bIsStanding && pd->m_pCurrentPhysSurface == (void*)collidingEnt // rouz edit (Claude)
		&& (ENT(collidingEnt)->m_type == ENTITY_TYPE_VEHICLE) && !collidedWithBoat) {
		float footHeight = POS(ped).z - FEET_OFFSET;
		int solidContacts = 0;
		for (int i = 0; i < ourCollidedSpheres; i++) {
			if (collidingPoints[i].normal.z > 0.35f && collidingPoints[i].point.z <= footHeight + 0.05f)
				continue;
			ColPoint_Assign(&collidingPoints[solidContacts++],&collidingPoints[i]);
		}
		ourCollidedSpheres = solidContacts;
	}
		if (ourCollidedSpheres > 0 || belowTorsoCollided) {
		Physical_AddCollisionRecordImpl((CEntity*)ped, collidingEnt);
		if (!(ENT(collidingEnt)->m_type == ENTITY_TYPE_BUILDING))
			Physical_AddCollisionRecordImpl((CEntity*)((CPhysical*)collidingEnt), (CEntity*)ped);

		if (ourCollidedSpheres > 0 && ((ENT(collidingEnt)->m_type == ENTITY_TYPE_BUILDING) || Entity_GetIsStatic(ENT(collidingEnt)))) {
			ed->bHasHitWall = true;
		}
	}
	if ((ENT(collidingEnt)->m_type == ENTITY_TYPE_BUILDING) || Entity_GetIsStatic(ENT(collidingEnt))) {
		if (pd->bWasStanding) {
			CVector sphereNormal;
			float normalLength;
			for(int sphere = 0; sphere < ourCollidedSpheres; sphere++) {
				sphereNormal = CVOf(collidingPoints[sphere].normal);
				if (sphereNormal.z >= -1.0f || !Ped_IsPlayer((CEntity*)ped)) {
					normalLength = VMag2D(sphereNormal);
					if (normalLength != 0.0f) {
						sphereNormal.x = sphereNormal.x / normalLength;
						sphereNormal.y = sphereNormal.y / normalLength;
					}
				} else {
					float speed = VMag2D(PVEC(ph->m_vecMoveSpeed));
					// Delegate the push direction to the C implementation
					PedLogic_StuckPushDirection(PVEC(ph->m_vecMoveSpeed).x, PVEC(ph->m_vecMoveSpeed).y, speed, &sphereNormal.x, &sphereNormal.y);
					POS(ped).z -= 0.05f;
					pd->bHeadStuckInCollision = true;
				}
				(sphereNormal = VNormalise(sphereNormal));
				collidingPoints[sphere].normal = ToCV(sphereNormal);
				if (collidingPoints[sphere].surfaceB == SURFACE_STEEP_CLIFF)
					pd->bHitSteepSlope = true;
			}
		}
	}
	return ourCollidedSpheres;
}

static void
particleProduceFootSplash(CPed *ped, CVector pos, float size, int times)
{
	for (int i = 0; i < times; i++) {
		CVector adjustedPos = pos;
		adjustedPos.x += General_GetRandomNumberInRangeFloat(-0.1f, 0.1f);
		adjustedPos.y += General_GetRandomNumberInRangeFloat(-0.1f, 0.1f);

		CVector direction = VScale(FWD(ped), -0.05f); // rouz edit (Claude)
		Particle_AddParticleColour(PARTICLE_RAIN_SPLASHUP, &adjustedPos, &direction, nil, size, &(CRGBA){ .r = 32, .g = 32, .b = 32, .a = 32 }, 0, 0, General_GetRandomNumber() & 1, 200);
	}
}

static void
particleProduceFootDust(CPed *ped, CVector pos, float size, int times)
{
	switch (PHYS(ped)->m_nSurfaceTouched)
	{
		case SURFACE_TARMAC:
		case SURFACE_GRAVEL:
		case SURFACE_PAVEMENT:
		case SURFACE_SAND:
		case SURFACE_SAND_BEACH:
		case SURFACE_CONCRETE_BEACH:
			for (int i = 0; i < times; ++i) {
				CVector adjustedPos = pos;
				adjustedPos.x += General_GetRandomNumberInRangeFloat(-0.1f, 0.1f);
				adjustedPos.y += General_GetRandomNumberInRangeFloat(-0.1f, 0.1f);
				// ??
				General_GetRandomNumber();
				General_GetRandomNumber();
				Particle_AddParticleColour(PARTICLE_PEDFOOT_DUST, &adjustedPos, VTMP(V3(0.0f, 0.0f, 0.0f)), nil, size, &(CRGBA){ .r = 0, .g = 0, .b = 0, .a = 0 }, 0, 0, 0, 0);
			}
			break;
		default:
			break;
	}
}

void
Ped_PlayFootSteps(CPed *ped)
{
	CPhysicalData *ph = PHYS(ped);
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	CAnimBlendAssociation *assoc = RpAnimBlendClumpGetFirstAssociation(((RpClump*)ed->m_rwObject));
	CAnimBlendAssociation *walkRunAssoc = nil;
	float walkRunAssocBlend = 0.0f, idleAssocBlend = 0.0f;
	bool isSkater = pd->m_pedStats == PedStats_records[PEDSTAT_SKATER];

	CVector footPosL = { 0.0f, 0.0f, 0.0f }, footPosR = { 0.0f, 0.0f, 0.0f }; // rouz edit (Claude)
	bool footPosLok = false, footPosRok = false;

	if (pd->bDoBloodyFootprints) {
		if (pd->m_bloodyFootprintCountOrDeathTime > 0 && pd->m_bloodyFootprintCountOrDeathTime < 300) {
			pd->m_bloodyFootprintCountOrDeathTime--;

			if (pd->m_bloodyFootprintCountOrDeathTime == 0)
				pd->bDoBloodyFootprints = false;
		}
	}

	if (!pd->bIsStanding)
		return;

	for (; assoc; assoc = RpAnimBlendGetNextAssociation(assoc)) {
		if (assoc->flags & ASSOC_WALK) {
			walkRunAssoc = assoc;
			walkRunAssocBlend += assoc->blendAmount;
		} else if ((assoc->flags & ASSOC_NOWALK) == 0) {
			idleAssocBlend += assoc->blendAmount;
		}
	}

	if (walkRunAssoc && walkRunAssocBlend > 0.5f && idleAssocBlend < 1.0f) {

		float stepStart = 1.f / 15.f;
		float stepEnd = walkRunAssoc->hierarchy->totalLength / 2.0f + stepStart;
		float currentTime = walkRunAssoc->currentTime;

		if (isSkater) {
			// both are unused
			static float stepStartSection = 1.0f;
			static float animSections = 15.f;

			float moveStart, soundVolume, skateTime;
			if (walkRunAssoc->animId == ANIM_STD_WALK) {
				moveStart = 0.0f;
				skateTime = 8.f / 15.f;
			} else {
				moveStart = 0.0f;
				skateTime = 5.f / 15.f;
			}
			switch (SurfaceTable_GetAdhesionGroup(ph->m_nSurfaceTouched)) { // rouz edit (ChatGPT)
				case ADHESIVE_LOOSE:
					if (General_GetRandomNumber() % 128) {
						PV2(pd->m_vecAnimMoveDelta) = V2Scale(PV2(pd->m_vecAnimMoveDelta), 0.5f); // rouz edit (Claude)
					} else {
						Ped_SetFall((CPed*)ped, 0, ANIM_STD_HIGHIMPACT_BACK, false);
					}
					soundVolume = 0.5f;
					break;
				case ADHESIVE_SAND:
					if (General_GetRandomNumber() % 64) {
						PV2(pd->m_vecAnimMoveDelta) = V2Scale(PV2(pd->m_vecAnimMoveDelta), 0.2f); // rouz edit (Claude)
					} else {
						Ped_SetFall((CPed*)ped, 0, ANIM_STD_HIGHIMPACT_BACK, false);
					}
					soundVolume = 0.2f;
					break;
				case ADHESIVE_WET: PV2(pd->m_vecAnimMoveDelta) = V2Scale(PV2(pd->m_vecAnimMoveDelta), 0.3f); // rouz edit (Claude)
					soundVolume = 0.2f;
					break;
				default:
					soundVolume = 1.f;
					break;
			}
			if (soundVolume > 0.2f && currentTime > moveStart && currentTime - walkRunAssoc->timeStep <= moveStart) {
				DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_SKATING, ((int)(127.f * soundVolume) | (walkRunAssoc->animId << 8)));
			} else if (soundVolume > 0.2f) {
				if (currentTime > skateTime && currentTime - walkRunAssoc->timeStep <= skateTime) {
					DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_SKATING, ((int)(127.f * soundVolume) | (walkRunAssoc->animId << 8)));
				}
			}

		} else {
			int stepPart = 0;

			// This section is shortened/optimized for sanity.

			// Delegate the choice of the footstep to the C implementation
			stepPart = PedLogic_FootStepPart(currentTime, walkRunAssoc->timeStep, stepStart, stepEnd);

			if (stepPart != 0) {
				CVector adjustedFootPos;
				if (stepPart == 1) {
					DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_STEP_START, 1.0f);
					Ped_TransformToNode(ped, &footPosL, PED_FOOTL);
					footPosLok = true;
					adjustedFootPos = footPosL;
				} else {
					DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_STEP_END, 1.0f);
					Ped_TransformToNode(ped, &footPosR, PED_FOOTR);
					footPosRok = true;
					adjustedFootPos = footPosR;
				}

				CVector forward = FWD(ped);

				adjustedFootPos.z -= 0.1f;
				adjustedFootPos = VAdd(adjustedFootPos, VScale(forward, 0.2f)); // rouz edit (Claude)

				if (pd->bDoBloodyFootprints) {
					CVector2D top = V2Of(VScale(forward, 0.26f)); // rouz edit (Claude)
					CVector2D right = V2Of(VScale(RIGHT(ped), (stepPart == 1 ? 0.14f : 0.1f))); // rouz edit (Claude)

					Shadows_AddPermanentShadow(SHADOWTYPE_DARK, gpBloodPoolTex, (&adjustedFootPos), top.x, top.y, right.x, right.y, 255, 255, 0, 0, 4.0f, 3000, 1.0f);

					// Delegate the use of the footprints to the C implementation
					if (PedLogic_BloodyFootprintStep(&pd->m_bloodyFootprintCountOrDeathTime))
						pd->bDoBloodyFootprints = false;
				}
				if (PedLogic_IsSandSurface(ph->m_nSurfaceTouched)) {
					CVector2D top = V2Of(VScale(forward, -0.26f)); // rouz edit (Claude)
					CVector2D right = V2Of(VScale(RIGHT(ped), (stepPart == 1 ? 0.1f : 0.14f))); // rouz edit (Claude)

					Shadows_AddPermanentShadow(SHADOWTYPE_DARK, gpShadowPedTex, (&adjustedFootPos), top.x, top.y, right.x, right.y, 120, 250, 250, 50, 4.0f, 5000, 1.0f);
				}
				if (Weather_Rain <= 0.1f || CullZones_CamNoRain() || CullZones_PlayerNoRain()) {
					if (Ped_IsPlayer((CEntity*)ped))
						particleProduceFootDust(ped, adjustedFootPos, 0.0f, 4);

				} else if (stepPart == 2) {
					particleProduceFootSplash(ped, adjustedFootPos, 0.15f, 4);
				}
			}
		}
	}

	if (Ped_IsPlayer((CEntity*)ped) && !walkRunAssoc && pd->bIsLanding) {
		if (!footPosLok)
			Ped_TransformToNode(ped, &footPosL, PED_FOOTL);

		CVector forward = FWD(ped);

		CVector adjustedFootPosL = footPosL;
		adjustedFootPosL.z -= 0.1f;
		adjustedFootPosL = VAdd(adjustedFootPosL, VScale(forward, 0.2f)); // rouz edit (Claude)
		if (pd->bDoBloodyFootprints) {
			CVector2D top = V2Of(VScale(forward, 0.26f)); // rouz edit (Claude)
			CVector2D right = V2Of(VScale(RIGHT(ped), 0.14f)); // rouz edit (Claude)

			Shadows_AddPermanentShadow(SHADOWTYPE_DARK, gpBloodPoolTex, (&adjustedFootPosL), top.x, top.y, right.x, right.y, 255, 255, 0, 0, 4.0f, 3000, 1.0f);

			// Delegate the use of the footprints to the C implementation
			if (PedLogic_BloodyFootprintStep(&pd->m_bloodyFootprintCountOrDeathTime))
				pd->bDoBloodyFootprints = false;
		}
		if (!isSkater) {
			if (PedLogic_IsSandSurface(ph->m_nSurfaceTouched)) {
				CVector2D top = V2Of(VScale(forward, -0.26f)); // rouz edit (Claude)
				CVector2D right = V2Of(VScale(RIGHT(ped), 0.14f)); // rouz edit (Claude)

				Shadows_AddPermanentShadow(SHADOWTYPE_DARK, gpShadowPedTex, (&adjustedFootPosL), top.x, top.y, right.x, right.y, 120, 250, 250, 50, 4.0f, 5000, 1.0f);
			}
		}
		if(!footPosRok)
			Ped_TransformToNode(ped, &footPosR, PED_FOOTR);

		CVector adjustedFootPosR = footPosR;
		adjustedFootPosR.z -= 0.1f;
		adjustedFootPosR = VAdd(adjustedFootPosR, VScale(forward, 0.2f)); // rouz edit (Claude)

		if (pd->bDoBloodyFootprints) {
			CVector2D top = V2Of(VScale(forward, 0.26f)); // rouz edit (Claude)
			CVector2D right = V2Of(VScale(RIGHT(ped), 0.1f)); // rouz edit (Claude)

			Shadows_AddPermanentShadow(SHADOWTYPE_DARK, gpBloodPoolTex, (&adjustedFootPosR), top.x, top.y, right.x, right.y, 255, 255, 0, 0, 4.0f, 3000, 1.0f);

			// Delegate the use of the footprints to the C implementation
			if (PedLogic_BloodyFootprintStep(&pd->m_bloodyFootprintCountOrDeathTime))
				pd->bDoBloodyFootprints = false;
		}
		if (!isSkater) {
			if (PedLogic_IsSandSurface(ph->m_nSurfaceTouched)) {
				CVector2D top = V2Of(VScale(forward, -0.26f)); // rouz edit (Claude)
				CVector2D right = V2Of(VScale(RIGHT(ped), 0.14f)); // rouz edit (Claude)

				Shadows_AddPermanentShadow(SHADOWTYPE_DARK, gpShadowPedTex, (&adjustedFootPosR), top.x, top.y, right.x, right.y, 120, 250, 250, 50, 4.0f, 5000, 1.0f);
			}
		}
	}

	if (ph->m_nSurfaceTouched == SURFACE_WATER) {
		CRGBA rubberSmokeColor = { .r = 255, .g = 255, .b = 255, .a = 196 }; // rouz edit (Claude)
		float pedSpeed = V2Mag(V2Of(PVEC(ph->m_vecMoveSpeed)));
		if (PedLogic_WaterRunSplashes(pedSpeed, (*Timer_GetFrameCounter()))) {
			// Delegate the size of the splashes to the C implementation
			float particleSize = PedLogic_WaterRunParticleSize(pedSpeed);

			CVector particlePos = VAdd(POS(ped), VScale(FWD(ped), 0.3f)); // rouz edit (Claude)
			particlePos.z -= 1.2f;

			CVector particleDir = VScale(PVEC(ph->m_vecMoveSpeed), -0.75f); // rouz edit (Claude)

			particleDir.z = General_GetRandomNumberInRangeFloat(0.01f, 0.03f);
			Particle_AddParticleColour(PARTICLE_CAR_SPLASH, &particlePos, &particleDir, nil, 0.5f * particleSize, &(CRGBA){ .r = 0, .g = 0, .b = 0, .a = 0 }, 0, 0, 0, 0);
			Particle_AddParticleColour(PARTICLE_RUBBER_SMOKE, &particlePos, &particleDir, nil, particleSize, (const CRGBA*)&rubberSmokeColor, 0, 0, 0, 0);
		}

		if (pd->m_nPedState == PED_JUMP) {
			CVector particlePos = POS(ped);
			particlePos.z -= 0.1f;

			CVector particleDir = V3(0.0f, 0.075f, 0.0f);
			Particle_AddParticleColour(PARTICLE_CAR_SPLASH, &particlePos, &particleDir, nil, 0.005f, &(CRGBA){ .r = 0, .g = 0, .b = 0, .a = 0 }, 0, 0, 0, 0);
			particleDir.x += General_GetRandomNumberInRangeFloat(-0.05f, 0.05f);
			particleDir.y += General_GetRandomNumberInRangeFloat(-0.05f, 0.05f);
			particleDir.z -= General_GetRandomNumberInRangeFloat(0.025f, 0.05f);
			Particle_AddParticleColour(PARTICLE_RUBBER_SMOKE, &particlePos, &particleDir, nil, 0.5f, (const CRGBA*)&rubberSmokeColor, 0, 0, 0, 0);
		}
	}
}

// Actually GetLocalDirectionTo(Turn/Look)
int
Ped_GetLocalDirectionV(CPed *ped, CVector2D posOffset)
{
	// Delegate to the C implementation
	return PedLogic_GetLocalDirection(PED(ped), posOffset.x, posOffset.y);
}

bool
Ped_SetDirectionToWalkAroundVehicle(CPed *ped, CVehicle *veh)
{
	CPedData *pd = PED(ped);
	return Ped_SetFollowPath(ped, PVEC(pd->m_vecSeekPos), 0.0f, pd->m_nMoveState, (CEntity*)veh, (CEntity*)pd->m_pedInObjective, (pd->m_nMoveState == PEDMOVE_WALK ? 2000 : 250)); // rouz edit (Claude)
}

void
Ped_SetDirectionToWalkAroundObject(CPed *ped, CEntity *obj)
{
	CPedData *pd = PED(ped);
	float distLimitForTimer = 8.0f;
	CColModel *objCol = ((CColModel*)ModelRegistry_Collision(ModelRegistry_Get(ENT(obj)->m_modelIndex))); // rouz edit (ChatGPT)
	CVector objColMin = CVOf(objCol->boundingBox.min);
	CVector objColMax = CVOf(objCol->boundingBox.max);
	CVector objColCenter = VDiv(VAdd(objColMin, objColMax), 2.0f); // rouz edit (Claude)
	CMatrix objMat = MatCopy(&(*MAT(obj)));
	float dirToSet = VHeading(FWD(obj));
	bool goingToEnterCarAndItsVan = false;
	bool goingToEnterCar = false;
	bool objUpsideDown = false;

	float checkIntervalInDist = (objColMax.y - objColMin.y) * 0.1f;
	float checkIntervalInTime;

	if (pd->m_nMoveState == PEDMOVE_NONE || pd->m_nMoveState == PEDMOVE_STILL)
		return;

	if (pd->CharCreatedBy != MISSION_CHAR && ENT(obj)->m_modelIndex == MI_PHONEBOOTH1) {
		bool isRunning = pd->m_nMoveState == PEDMOVE_RUN || pd->m_nMoveState == PEDMOVE_SPRINT;
		FindPathAndFlee(ped, (CEntity*)obj, 5000, !isRunning);
		return;
	}

	CVector2D adjustedColMin = V2(objColMin.x - 0.35f, objColMin.y - 0.35f);
	CVector2D adjustedColMax = V2(objColMax.x + 0.35f, objColMax.y + 0.35f);

	// Delegate the distance between the checks to the C implementation
	checkIntervalInDist = PedLogic_WalkAroundCheckDist(objColMin.y, objColMax.y, objColMin.z, objColMax.z, adjustedColMin.x, adjustedColMax.x);

	if (MUP(objMat).z < 0.0f)
		objUpsideDown = true;

	if (ENT(obj)->m_modelIndex != MI_TRAFFICLIGHTS && ENT(obj)->m_modelIndex != MI_SINGLESTREETLIGHTS1 && ENT(obj)->m_modelIndex != MI_SINGLESTREETLIGHTS2) {
		objColCenter = MMulV(MAT(obj), objColCenter); // rouz edit (Claude)
	} else {
		checkIntervalInDist = 0.4f;
		if (MUP(objMat).z <= 0.57f) {

			// Specific calculations for traffic lights, didn't get a bit.
			adjustedColMin.x = 1.2f * (adjustedColMin.x < adjustedColMin.y ? adjustedColMin.x : adjustedColMin.y);
			adjustedColMax.x = 1.2f * (adjustedColMax.x > adjustedColMax.y ? adjustedColMax.x : adjustedColMax.y);
			adjustedColMin.y = 1.2f * objColMin.z;
			adjustedColMax.y = 1.2f * objColMax.z;
			dirToSet = VHeading(MUP(objMat));
			MatrixMath_SetUnity(objMat.f);
			MatrixMath_RotateZ(objMat.f, dirToSet);
			MPOS(objMat) = VAdd(MPOS(objMat), POS(obj)); // rouz edit (Claude)
			objColCenter = POS(obj);
		} else {
			objColCenter.x = adjustedColMax.x - 0.25f;
			objColCenter = MMulV(MAT(obj), objColCenter); // rouz edit (Claude)
			distLimitForTimer = 0.75f;
		}
		objUpsideDown = false;
	}
	float oldRotDest = pd->m_fRotationDest;
	float angleToFaceObjCenter = VHeading(VSub(objColCenter, POS(ped))); // rouz edit (Claude)
	float angleDiffBtwObjCenterAndForward = General_LimitRadianAngle(dirToSet - angleToFaceObjCenter);
	float objTopRightHeading = Atan2(adjustedColMax.x - adjustedColMin.x, adjustedColMax.y - adjustedColMin.y);
	// Heading of the ped relative to the direction to the object center, used by the C implementation
	float rotDestRel = General_LimitRadianAngle(pd->m_fRotationDest - angleToFaceObjCenter);

	// Delegate the time between the checks to the C implementation
	checkIntervalInTime = PedLogic_WalkAroundCheckTime(Ped_IsPlayer((CEntity*)ped), Ped_IsPlayer((CEntity*)ped) ? PLAYER(FindPlayerPed())->m_fMoveSpeed : 0.0f, pd->m_nMoveState);
	if (pd->m_pSeekTarget == obj && (ENT(obj)->m_type == ENTITY_TYPE_VEHICLE)) {
		if (pd->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || pd->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER
			|| pd->m_objective == OBJECTIVE_SOLICIT_VEHICLE) {
			goingToEnterCar = true;
			if (Ped_IsPlayer((CEntity*)ped))
				checkIntervalInTime = 0.0f;

			if (VEH(((CVehicle*)obj))->bIsVan)
				goingToEnterCarAndItsVan = true;
		}
	}

	int entityOnTopLeftOfObj = 0;
	int entityOnBottomLeftOfObj = 0;
	int entityOnTopRightOfObj = 0;
	int entityOnBottomRightOfObj = 0;

	if ((*Timer_GetTimeInMilliseconds()) > pd->m_collidingThingTimer || pd->m_collidingEntityWhileFleeing != obj) {
		bool collidingThingChanged = true;
		CEntity *obstacle;

		if (!(ENT(obj)->m_type == ENTITY_TYPE_VEHICLE) || objUpsideDown) {
			collidingThingChanged = false;
		} else {
			float adjustedCheckInterval = 0.7f * checkIntervalInDist;
			CVector posToCheck;

			// Top left of obj
			posToCheck.x = adjustedColMin.x + adjustedCheckInterval;
			posToCheck.y = adjustedColMax.y - adjustedCheckInterval;
			posToCheck.z = 0.0f;
			posToCheck = MMulV(&objMat, posToCheck); // rouz edit (Claude)
			posToCheck.z += 0.6f;
			obstacle = World_TestSphereAgainstWorld(posToCheck, checkIntervalInDist, obj,
				true, true, false, true, false, false);
			// Delegate the kind of the obstacle to the C implementation
			entityOnTopLeftOfObj = PedLogic_ObstacleKind(obstacle != nil, obstacle && (ENT(obstacle)->m_type == ENTITY_TYPE_BUILDING), obstacle && (ENT(obstacle)->m_type == ENTITY_TYPE_VEHICLE));

			// Top right of obj
			posToCheck.x = adjustedColMax.x - adjustedCheckInterval;
			posToCheck.y = adjustedColMax.y - adjustedCheckInterval;
			posToCheck.z = 0.0f;
			posToCheck = MMulV(&objMat, posToCheck); // rouz edit (Claude)
			posToCheck.z += 0.6f;
			obstacle = World_TestSphereAgainstWorld(posToCheck, checkIntervalInDist, obj,
				true, true, false, true, false, false);
			// Delegate the kind of the obstacle to the C implementation
			entityOnTopRightOfObj = PedLogic_ObstacleKind(obstacle != nil, obstacle && (ENT(obstacle)->m_type == ENTITY_TYPE_BUILDING), obstacle && (ENT(obstacle)->m_type == ENTITY_TYPE_VEHICLE));

			// Bottom right of obj
			posToCheck.x = adjustedColMax.x - adjustedCheckInterval;
			posToCheck.y = adjustedColMin.y + adjustedCheckInterval;
			posToCheck.z = 0.0f;
			posToCheck = MMulV(&objMat, posToCheck); // rouz edit (Claude)
			posToCheck.z += 0.6f;
			obstacle = World_TestSphereAgainstWorld(posToCheck, checkIntervalInDist, obj,
				true, true, false, true, false, false);
			// Delegate the kind of the obstacle to the C implementation
			entityOnBottomRightOfObj = PedLogic_ObstacleKind(obstacle != nil, obstacle && (ENT(obstacle)->m_type == ENTITY_TYPE_BUILDING), obstacle && (ENT(obstacle)->m_type == ENTITY_TYPE_VEHICLE));

			// Bottom left of obj
			posToCheck.x = adjustedColMin.x + adjustedCheckInterval;
			posToCheck.y = adjustedColMin.y + adjustedCheckInterval;
			posToCheck.z = 0.0f;
			posToCheck = MMulV(&objMat, posToCheck); // rouz edit (Claude)
			posToCheck.z += 0.6f;
			obstacle = World_TestSphereAgainstWorld(posToCheck, checkIntervalInDist, obj,
				true, true, false, true, false, false);
			// Delegate the kind of the obstacle to the C implementation
			entityOnBottomLeftOfObj = PedLogic_ObstacleKind(obstacle != nil, obstacle && (ENT(obstacle)->m_type == ENTITY_TYPE_BUILDING), obstacle && (ENT(obstacle)->m_type == ENTITY_TYPE_VEHICLE));
		}

		if (!entityOnTopLeftOfObj && !entityOnTopRightOfObj) {
			CVector topLeftCorner = V3(adjustedColMin.x - 0.3f, adjustedColMax.y + 0.3f, 0.0f);
			topLeftCorner = MMulV(&objMat, topLeftCorner); // rouz edit (Claude)
			CVector topRightCorner = V3(adjustedColMax.x + 0.3f, adjustedColMax.y + 0.3f, 0.0f);
			topRightCorner = MMulV(&objMat, topRightCorner); // rouz edit (Claude)
			CColPoint foundCol;
			CEntity *foundEnt;
			if (ProcessLineOfSight(topLeftCorner, topRightCorner, &foundCol, &foundEnt, true, true, false, true, false, false, false, false)) {
				switch ((ENT(foundEnt)->m_type)) {
				case ENTITY_TYPE_VEHICLE:
					entityOnTopRightOfObj = 2;
					entityOnTopLeftOfObj = 2;
					break;
				case ENTITY_TYPE_BUILDING:
					entityOnTopRightOfObj = 1;
					entityOnTopLeftOfObj = 1;
					break;
				case ENTITY_TYPE_OBJECT:
					entityOnTopRightOfObj = 3;
					entityOnTopLeftOfObj = 3;
					break;
				}
			}
		}
		if (!entityOnBottomRightOfObj && !entityOnBottomLeftOfObj) {
			CVector bottomRightCorner = V3(adjustedColMax.x + 0.3f, adjustedColMin.y - 0.3f, 0.0f);
			bottomRightCorner = MMulV(&objMat, bottomRightCorner); // rouz edit (Claude)
			CVector bottomLeftCorner = V3(adjustedColMin.x - 0.3f, adjustedColMin.y - 0.3f, 0.0f);
			bottomLeftCorner = MMulV(&objMat, bottomLeftCorner); // rouz edit (Claude)
			CColPoint foundCol;
			CEntity* foundEnt;
			if (ProcessLineOfSight(bottomRightCorner, bottomLeftCorner, &foundCol, &foundEnt, true, true, false, true, false, false, false, false)) {
				switch ((ENT(foundEnt)->m_type)) {
				case ENTITY_TYPE_VEHICLE:
					entityOnBottomLeftOfObj = 2;
					entityOnBottomRightOfObj = 2;
					break;
				case ENTITY_TYPE_BUILDING:
					entityOnBottomLeftOfObj = 1;
					entityOnBottomRightOfObj = 1;
					break;
				case ENTITY_TYPE_OBJECT:
					entityOnBottomLeftOfObj = 3;
					entityOnBottomRightOfObj = 3;
					break;
				}
			}
		}

		if (entityOnTopLeftOfObj && entityOnTopRightOfObj && entityOnBottomRightOfObj && entityOnBottomLeftOfObj) {
			collidingThingChanged = false;
			entityOnTopLeftOfObj = 0;
			entityOnBottomLeftOfObj = 0;
			entityOnTopRightOfObj = 0;
			entityOnBottomRightOfObj = 0;
		}

		if (!collidingThingChanged) {
			pd->m_walkAroundType = 0;
		} else {
			// Delegate the choice of the side to walk around on to the C implementation
			pd->m_walkAroundType = PedLogic_WalkAroundType(pd->m_walkAroundType, angleDiffBtwObjCenterAndForward, objTopRightHeading, objUpsideDown, goingToEnterCar, pd->m_vehDoor, rotDestRel,
				entityOnTopLeftOfObj, entityOnTopRightOfObj, entityOnBottomRightOfObj, entityOnBottomLeftOfObj);
		}
	}
	pd->m_collidingEntityWhileFleeing = obj;
	References_RegisterReference((CEntity*)pd->m_collidingEntityWhileFleeing, ((CEntity**) &pd->m_collidingEntityWhileFleeing));

	// TODO: This random may need to be changed.
	pd->m_collidingThingTimer = (*Timer_GetTimeInMilliseconds()) + 512 + General_GetRandomNumber();

	CVector localPosToHead;

	// Delegate the choice of the corner to head for to the C implementation
	bool headForMaxX, headForMaxY;
	if (PedLogic_WalkAroundTarget(pd->m_walkAroundType, angleDiffBtwObjCenterAndForward, objTopRightHeading, goingToEnterCar, goingToEnterCarAndItsVan, pd->m_vehDoor, rotDestRel,
		entityOnTopLeftOfObj, entityOnTopRightOfObj, entityOnBottomRightOfObj, entityOnBottomLeftOfObj, &headForMaxX, &headForMaxY))
		return;
	localPosToHead.x = headForMaxX ? adjustedColMax.x : adjustedColMin.x;
	localPosToHead.y = headForMaxY ? adjustedColMax.y : adjustedColMin.y;
	localPosToHead.z = 0.0f;

	if (objUpsideDown)
		localPosToHead.x = localPosToHead.x * -1.0f;

	localPosToHead = MMulV(&objMat, localPosToHead); // rouz edit (Claude)
	pd->m_actionX = localPosToHead.x;
	pd->m_actionY = localPosToHead.y;
	localPosToHead = VSub(localPosToHead, POS(ped)); // rouz edit (Claude)
	pd->m_fRotationDest = General_LimitRadianAngle(VHeading(localPosToHead));

	// Delegate the final rotation and the timer to the C implementation
	pd->m_fRotationDest = PedLogic_WalkAroundFinalRotation(pd->m_fRotationDest, pd->m_fRotationCur, pd->bHitSomethingLastFrame, oldRotDest, dirToSet);

	pd->m_nPedStateTimer = (*Timer_GetTimeInMilliseconds()) + PedLogic_WalkAroundTimer(VMag2D(localPosToHead), distLimitForTimer, checkIntervalInTime);
}

bool
Ped_IsPedInControl(CEntity *pedEnt)
{
	CPed *ped = (CPed*)pedEnt;
	// Delegate to the C implementation
	return PedLogic_IsPedInControl(PED(ped));
}

bool
Ped_IsPedShootable(CPed *ped)
{
	// Delegate to the C implementation
	return PedLogic_IsPedShootable(PED(ped));
}

bool
Ped_UseGroundColModel(CPed *ped)
{
	// Delegate to the C implementation
	return PedLogic_UseGroundColModel(PED(ped));
}

bool
Ped_CanPedReturnToState(CPed *ped)
{
	// Delegate to the C implementation
	return PedLogic_CanPedReturnToState(PED(ped));
}

bool
Ped_CanSetPedState(CEntity *pedEnt)
{
	CPed *ped = (CPed*)pedEnt;
	// Delegate to the C implementation
	return PedLogic_CanSetPedState(PED(ped));
}

bool
Ped_CanStrafeOrMouseControl(CPed *ped)
{
	//+ rouz edit (Claude)
	// Swimming and free falling steer on their own
	if (PlayerSwim_IsActive(ped))
		return false;
	//- rouz edit (Claude)

	// Delegate to the C implementation with the free camera state
#ifdef FREE_CAM
	return PedLogic_CanStrafeOrMouseControl(PED(ped), Camera_bFreeCam);
#else
	return PedLogic_CanStrafeOrMouseControl(PED(ped), false);
#endif
}

void
Ped_PedSetPreviousStateCB(CAnimBlendAssociation *assoc, void *arg)
{
	CPed* ped = (CPed*)arg;
	Ped_RestorePreviousState(ped);
	PED(ped)->m_pVehicleAnim = nil;
}

void
Ped_PedGetupCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed* ped = (CPed*)arg;

	if (PED(ped)->m_nPedState == PED_GETUP)
		RpAnimBlendClumpSetBlendDeltas(((RpClump*)ENT(ped)->m_rwObject), ASSOC_PARTIAL, -1000.0f);

	PED(ped)->bFallenDown = false;
	animAssoc->blendDelta = -1000.0f;
	if (PED(ped)->m_nPedState == PED_GETUP)
		Ped_RestorePreviousState(ped);

	if (PED(ped)->bFleeWhenStanding && PED(ped)->m_threatEx) {
		Ped_SetFleeEntity((CEntity*)ped, (CEntity*)PED(ped)->m_threatEx, 10000);
		Ped_Say((CEntity*)ped, SOUND_PED_FLEE_SPRINT);
		PED(ped)->bFleeWhenStanding = false;
		PED(ped)->m_threatEx = nil;

	} else if (PED(ped)->bGotUpOfMyOwnAccord) {
		Ped_SetObjective((CPed*)ped, OBJECTIVE_NONE);
		Ped_SetWanderPath(ped, General_GetRandomNumberInRangeFloat(0.f, 8.f));
		PED(ped)->bGotUpOfMyOwnAccord = false;

	} else {
		if (PED(ped)->m_nPedState != PED_FLEE_POS && PED(ped)->m_nPedState != PED_FLEE_ENTITY)
			Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
		else
			Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);
		Ped_SetMoveAnim((CEntity*)ped);
	}

	PED(ped)->bGetUpAnimStarted = false;
}

void
Ped_PedLandCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed* ped = (CPed*)arg;

	animAssoc->blendDelta = -1000.0f;
	PED(ped)->bIsLanding = false;

	if (PED(ped)->m_nPedState == PED_JUMP)
		Ped_RestorePreviousState(ped);
}

void
Ped_PedStaggerCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	/*
	CPed *ped = (CPed*)arg;

	if (ped->m_nPedState == PED_STAGGER)
		// nothing
	*/
}
void
Ped_PedSetOutCarCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;

	CVehicle *veh = PED(ped)->m_pMyVehicle;

	bool startedToRun = false;
	ENT(ped)->bUsesCollision = true;
	PED(ped)->m_actionX = 0.0f;
	PED(ped)->m_actionY = 0.0f;
	PED(ped)->bVehExitWillBeInstant = false;
	if (veh && (VEH(veh)->m_vehType == VEHICLE_TYPE_BOAT))
		Physical_ApplyMoveSpeed(Entity_GetPlaceable((CEntity*)ped), PHYS(ped), (*Timer_GetTimeStep()));

	if (PED(ped)->m_objective == OBJECTIVE_LEAVE_CAR)
		Ped_RestorePreviousObjective(ped);
	else if (PED(ped)->m_objective == OBJECTIVE_LEAVE_CAR_AND_DIE) {
		PED(ped)->m_fHealth = 0.0f;
		Ped_SetDie(ped, ANIM_STD_HIT_FLOOR, 4.0f, 0.5f);
	}

	PED(ped)->bInVehicle = false;
	if (veh && ((VEH(veh)->m_vehType == VEHICLE_TYPE_CAR) || (VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE))) {
		World_pIgnoreEntity = (CEntity*)veh; // rouz edit (Claude)
		if (World_TestSphereAgainstWorld(VSub(POS(ped), V3(0.f, 0.f, 0.2f)), 0.4f, (CEntity*)veh, true, true, false, false, false, false) || World_TestSphereAgainstWorld(VAdd(POS(ped), V3(0.f, 0.f, 0.2f)), 0.4f, (CEntity*)veh, true, true, false, false, false, false) || !LineOfSightClear(POS(veh), POS(ped), true, false, false, true, false, false, false)) { // rouz edit (Claude)
			World_pIgnoreEntity = nil;
			Ped_PositionPedOutOfCollision(ped);
		}
		World_pIgnoreEntity = nil;
	}

	if (PED(ped)->m_nPedState == PED_EXIT_CAR) {
		if (PED(ped)->m_nPedType == PEDTYPE_COP) {
			Ped_SetIdle((CEntity*)ped);
			if (COP(ped)->m_nCopType == COP_MIAMIVICE && PED(ped)->m_pMyVehicle && VEH(PED(ped)->m_pMyVehicle)->pDriver == ped) {
				DMAudio_PlayOneShot(PHYS(ped)->m_audioEntityId, SOUND_PED_MIAMIVICE_EXITING_CAR, 0.f);
			}
		} else
			Ped_RestorePreviousState(ped);

		veh = PED(ped)->m_pMyVehicle;
		// Delegate the choice of what to do after the exit to the C implementation
		int followUp = PedLogic_ExitCarFollowUp(PED(ped)->bFleeAfterExitingCar, veh != nil, PED(ped)->bWanderPathAfterExitingCar, PED(ped)->bGonnaKillTheCarJacker,
			PED(ped)->m_objective == OBJECTIVE_NONE, PED(ped)->CharCreatedBy != MISSION_CHAR, PED(ped)->m_nPedState == PED_IDLE, Ped_IsPlayer((CEntity*)ped));
		if (followUp == PED_EXITCAR_FLEE) {
			PED(ped)->bFleeAfterExitingCar = false;
			Ped_SetFleeV2(ped, V2Of(POS(veh)), 12000);
			PED(ped)->bUsePedNodeSeek = true;
			PED(ped)->m_pNextPathNode = nil;
			if (General_GetRandomNumber() & 1 || PED(ped)->m_pedStats->m_fear > 70) {
				Ped_SetMoveState((CEntity*)ped, PEDMOVE_SPRINT);
				Ped_Say((CEntity*)ped, SOUND_PED_FLEE_SPRINT);
			} else {
				Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);
				Ped_Say((CEntity*)ped, SOUND_PED_FLEE_RUN);
			}
			startedToRun = true;

			// This is not a good way to do this...
			PED(ped)->m_nLastPedState = PED_WANDER_PATH;

		} else if (followUp == PED_EXITCAR_WANDER) {
			Ped_SetWanderPath(ped, General_GetRandomNumberInRangeFloat(0.0f, 8.0f));
			PED(ped)->bWanderPathAfterExitingCar = false;
			if (PED(ped)->m_nPedType == PEDTYPE_PROSTITUTE)
				Ped_SetObjectiveTimer(ped, 30000);
			PED(ped)->m_nLastPedState = PED_NONE;

		} else if (followUp == PED_EXITCAR_KILL_CARJACKER) {

			// Kill objective is already given at this point.
			PED(ped)->bGonnaKillTheCarJacker = false;
			if (PED(ped)->m_pedInObjective) {
				if (!(General_GetRandomNumber() & 1)
					&& PED(ped)->m_nPedType != PEDTYPE_COP
					&& (!Ped_IsPlayer((CEntity*)PED(ped)->m_pedInObjective) || !TheScripts_IsPlayerOnAMission())) {
					Ped_ClearObjective(ped);
					Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_ENTER_CAR_AS_DRIVER, veh);
				}
				PED(ped)->m_leaveCarTimer = (*Timer_GetTimeInMilliseconds()) + 1500;
			}
			int waitTime = 1500;
			Ped_SetWaitState((CEntity*)ped, WAITSTATE_PLAYANIM_COWER, (&waitTime));
			Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);
			startedToRun = true;
		} else if (followUp == PED_EXITCAR_WANDER_RANDOM) {
			Ped_SetWanderPath(ped, General_GetRandomNumberInRangeFloat(0.0f, 8.0f));
		}
	} else if (PED(ped)->m_nPedState == PED_DRIVING) {
		PED(ped)->m_nPedState = PED_IDLE;
	}

	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;

	Ped_RestartNonPartialAnims(ped);
	PED(ped)->m_pVehicleAnim = nil;
	//+ rouz edit (Claude)
	// Leave with the vehicle's velocity at the ped's spot instead of stopping dead, ground contact cancels it on foot
	veh = PED(ped)->m_pMyVehicle;
	PVEC(PHYS(ped)->m_vecMoveSpeed) = veh ? PointSpeed(veh, VSub(POS(ped), POS(veh))) : V3(0.0f, 0.0f, 0.0f);

	// Let collision find the ground again, the standing flag is stale from before getting in and would cancel the speed in mid-air
	PED(ped)->bIsStanding = false;
	//- rouz edit (Claude)
	if (veh) {
		if (PED(ped)->m_nPedType == PEDTYPE_PROSTITUTE) {
			if (VEH(veh)->pDriver) {
				if (Ped_IsPlayer((CEntity*)VEH(veh)->pDriver) && PED(ped)->CharCreatedBy == RANDOM_CHAR) {
					World_Players[World_PlayerInFocus].m_nNextSexMoneyUpdateTime = 0;
					World_Players[World_PlayerInFocus].m_nNextSexFrequencyUpdateTime = 0;
					World_Players[World_PlayerInFocus].m_pHooker = nil;
					World_Players[World_PlayerInFocus].m_nMoney -= 100;
					if (World_Players[World_PlayerInFocus].m_nMoney < 0)
						World_Players[World_PlayerInFocus].m_nMoney = 0;
				}
			}
		}
		if (veh && (VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE))
			// BUG?
			VEH(veh)->m_nGettingOutFlags &= ~GetBikeDoorFlag(PED(ped)->m_vehDoor);
		else
			VEH(veh)->m_nGettingOutFlags &= ~GetCarDoorFlag(PED(ped)->m_vehDoor);

		if (VEH(veh)->pDriver == ped) {
			Vehicle_RemoveDriver(veh);
#ifndef FIX_BUGS // RemoveDriver does it anyway
			(ENT(veh)->m_status = STATUS_ABANDONED);
#endif
			if (VEH(veh)->m_nDoorLock == CARLOCK_LOCKED_INITIALLY)
				VEH(veh)->m_nDoorLock = CARLOCK_UNLOCKED;
			if (PED(ped)->m_nPedType == PEDTYPE_COP && Vehicle_IsLawEnforcementVehicle(veh))
				Vehicle_SetLawEnforcer(veh, false);
			if ((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE)) {
				if (Abs(PVEC(PHYS(veh)->m_vecMoveSpeed).x) < 0.1 && Abs(PVEC(PHYS(veh)->m_vecMoveSpeed).y) < 0.1f) {
					BIKE(((CBike*)veh))->bIsStanding = true;
				}
			}
		} else {
			Vehicle_RemovePassenger(veh, ped);
		}

		if (VEH(veh)->bIsBus && !Vehicle_IsUpsideDown(veh) && !Vehicle_IsOnItsSide(veh)) {
			// Delegate the heading after leaving the bus to the C implementation
			float angleAfterExit = PedLogic_BusExitHeading(VHeading(FWD(veh)), PED(ped)->m_vehDoor == CAR_DOOR_LF);
			Placeable_SetHeading(Entity_GetPlaceable((CEntity*)ped), angleAfterExit);
			PED(ped)->m_fRotationDest = angleAfterExit;
			PED(ped)->m_fRotationCur = angleAfterExit;
			if (!PED(ped)->bBusJacked)
				Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
		}
		if (Garages_IsPointWithinAnyGarage(POS(ped)))
			VEH(veh)->bLightsOn = false;
	}

	if (Ped_IsPlayer((CEntity*)ped))
		AudioPlayerEngine_Left(&AudioManager);

	Ped_ReplaceWeaponWhenExitingVehicle(ped);

	PED(ped)->bOnBoat = false;
	if (PED(ped)->bBusJacked) {
		Ped_SetFall((CPed*)ped, 1500, ANIM_STD_HIGHIMPACT_BACK, false);
		PED(ped)->bBusJacked = false;
	}
	PED(ped)->m_nStoredMoveState = PEDMOVE_NONE;
	if (!Ped_IsPlayer((CEntity*)ped)) {
		// It's a shame...
#ifdef FIX_BUGS
		int createdBy = PED(ped)->CharCreatedBy;
#else
		int createdBy = !PED(ped)->CharCreatedBy;
#endif

		if (createdBy == MISSION_CHAR && !startedToRun)
			Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
	}
	PED(ped)->bHeldHostageInCar = false;
}

void
Ped_PedSetDraggedOutCarCB(CAnimBlendAssociation *dragAssoc, void *arg)
{
	CAnimBlendAssociation *quickJackedAssoc;
	CVehicle *vehicle;
	CPed *ped = (CPed*)arg;

	uint8 exitFlags = 0;
	quickJackedAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ENT(ped)->m_rwObject), ANIM_STD_QUICKJACKED);
	if (dragAssoc && dragAssoc->animId == ANIM_BIKE_HIT && PED(ped)->m_pMyVehicle) {
		if (PED(ped)->m_vehDoor == CAR_DOOR_LF || PED(ped)->m_vehDoor == CAR_DOOR_RF) {
			// Use the complete C animation manager at the original call boundary
			AnimManager_BlendAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_BIKE_FALLOFF, 100.0f);
			VEH(PED(ped)->m_pMyVehicle)->m_nGettingOutFlags &= ~(CAR_DOOR_FLAG_RF | CAR_DOOR_FLAG_LF);
		} else {
			// Use the complete C animation manager at the original call boundary
			AnimManager_BlendAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_BIKE_FALLBACK, 100.0f);
			VEH(PED(ped)->m_pMyVehicle)->m_nGettingOutFlags &= ~(CAR_DOOR_FLAG_RR | CAR_DOOR_FLAG_LR);
		}
		Bike_KnockOffRider((CVehicle*)((CBike*)PED(ped)->m_pMyVehicle), WEAPONTYPE_UNIDENTIFIED, 0, ped, true);
		return;
	}

	if (PED(ped)->m_nPedState != PED_ARRESTED) {
		PED(ped)->m_nLastPedState = PED_NONE;
		if (dragAssoc)
			dragAssoc->blendDelta = -1000.0f;
	}
	Ped_RestartNonPartialAnims(ped);
	PED(ped)->m_pVehicleAnim = nil;
	PED(ped)->m_pSeekTarget = nil;
	vehicle = PED(ped)->m_pMyVehicle;

	if (vehicle && (VEH(vehicle)->m_vehType == VEHICLE_TYPE_BIKE))
		exitFlags = GetBikeDoorFlagInclJumpInFromFront(PED(ped)->m_vehDoor);
	else
		exitFlags = GetCarDoorFlag(PED(ped)->m_vehDoor);

	if (vehicle)
		VEH(vehicle)->m_nGettingOutFlags &= ~exitFlags;

	if (vehicle) {
		if (VEH(vehicle)->pDriver == ped) {
			Vehicle_RemoveDriver((CVehicle*)vehicle);
			if (VEH(vehicle)->m_nDoorLock == CARLOCK_LOCKED_INITIALLY)
				VEH(vehicle)->m_nDoorLock = CARLOCK_UNLOCKED;

			if (PED(ped)->m_nPedType == PEDTYPE_COP && Vehicle_IsLawEnforcementVehicle((CVehicle*)vehicle))
				Vehicle_SetLawEnforcer((CVehicle*)vehicle, false);
		} else {
			Vehicle_RemovePassenger((CVehicle*)vehicle, ped);
		}
	}
	PED(ped)->bInVehicle = false;
	if (Ped_IsPlayer((CEntity*)ped))
		AudioPlayerEngine_Left(&AudioManager);

	if (PED(ped)->m_objective == OBJECTIVE_LEAVE_CAR_AND_DIE) {
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetDeleteCallback(dragAssoc,Ped_PedSetDraggedOutCarPositionCB, ped);
		PED(ped)->m_fHealth = 0.0f;
		Ped_SetDie(ped, ANIM_STD_HIT_FLOOR, 1000.0f, 0.5f);
		return;
	}

	if (quickJackedAssoc) {
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetDeleteCallback(dragAssoc,Ped_PedSetQuickDraggedOutCarPositionCB, ped);
	} else {
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetDeleteCallback(dragAssoc,Ped_PedSetDraggedOutCarPositionCB, ped);
		if (Ped_CanSetPedState((CEntity*)ped))
			// Use the complete C animation manager at the original call boundary
			AnimManager_BlendAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_GET_UP, 1000.0f);
	}

	Ped_ReplaceWeaponWhenExitingVehicle(ped);

	PED(ped)->m_nStoredMoveState = PEDMOVE_NONE;
	PED(ped)->bVehExitWillBeInstant = false;
}

void
Ped_PedSetInCarCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;

	CVehicle *veh = PED(ped)->m_pMyVehicle;

	// Pointless code
	if (!veh)
		return;

	// Situation of entering car as a driver while there is already a driver exiting atm.
	CPed *driver = VEH(veh)->pDriver;
	if (driver && PED(driver)->m_nPedState == PED_DRIVING && !VEH(veh)->bIsBus && PED(driver)->m_objective == OBJECTIVE_LEAVE_CAR
		&& (PED(ped)->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || PED(ped)->m_nPedState == PED_CARJACK)) {

		if (!Ped_IsPlayer((CEntity*)ped) && (PED(ped)->CharCreatedBy != MISSION_CHAR || Ped_IsPlayer((CEntity*)driver))) {
			Ped_QuitEnteringCar(ped);
			return;
		}
		if (PED(driver)->CharCreatedBy == MISSION_CHAR) {
			Ped_PedSetOutCarCB(nil, VEH(veh)->pDriver);
			if (PED(driver)->m_pMyVehicle) {
				Ped_PositionPedOutOfCollision((CPed*)driver);
			} else {
				PED(driver)->m_pMyVehicle = veh;
				Ped_PositionPedOutOfCollision((CPed*)driver);
				PED(driver)->m_pMyVehicle = nil;
			}
			VEH(veh)->pDriver = nil;
		} else {
			Ped_SetDead((CPed*)driver);
			Entity_FlagToDestroyWhenNextProcessed((CEntity*)driver);
			VEH(veh)->pDriver = nil;
		}
	}

	if (PED(ped)->bRemoveMeWhenIGotIntoCar) {
		PED(ped)->bRemoveMeWhenIGotIntoCar = false;
		ENT(ped)->bRemoveFromWorld = true;
	}
	if (PED(ped)->bCollectBusFare) {
		PED(ped)->bCollectBusFare = false;
		if (FindPlayerPed())
			PLAYER(FindPlayerPed())->m_nLastBusFareCollected += 5;
	}

	if (!(PED(ped)->m_pMyVehicle != nil && ENT(((CEntity*)PED(ped)->m_pMyVehicle))->m_status != STATUS_WRECKED) || PedLogic_DyingOrDead(PED(ped)))
		return;

	PED(ped)->bInVehicle = true;
	if (PED(ped)->m_nPedType == PEDTYPE_PROSTITUTE) {
		if (VEH(veh)->pDriver) {
			if (Ped_IsPlayer((CEntity*)VEH(veh)->pDriver) && PED(ped)->CharCreatedBy == RANDOM_CHAR) {
				World_Players[World_PlayerInFocus].m_nSexFrequency = 1000;
				World_Players[World_PlayerInFocus].m_nNextSexMoneyUpdateTime = (*Timer_GetTimeInMilliseconds()) + 1000;
				World_Players[World_PlayerInFocus].m_nNextSexFrequencyUpdateTime = (*Timer_GetTimeInMilliseconds()) + 3000;
				World_Players[World_PlayerInFocus].m_pHooker = (CCivilianPed*)ped;
			}
		}
	}
	if (PED(ped)->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || PED(ped)->m_nPedState == PED_CARJACK)
		VEH(veh)->bIsBeingCarJacked = false;

	if (VEH(veh)->m_nNumGettingIn)
		--VEH(veh)->m_nNumGettingIn;

	if (Ped_IsPlayer((CEntity*)ped) && PLAYER(((CPlayerPed*)ped))->m_bAdrenalineActive)
		PlayerPed_ClearAdrenalineImpl((CPed*)((CPlayerPed*)ped));

	if ((VEH(veh)->m_vehType == VEHICLE_TYPE_BOAT)) {
		if (Ped_IsPlayer((CEntity*)ped)) {
			CarCtrl_RegisterVehicleOfInterest(veh);
			if (ENT(veh)->m_status == STATUS_SIMPLE) {
				PVEC(PHYS(veh)->m_vecMoveSpeed) = V3(0.0f, 0.0f, -0.00001f);
				PVEC(PHYS(veh)->m_vecTurnSpeed) = V3(0.0f, 0.0f, 0.0f);
			}
			(ENT(veh)->m_status = STATUS_PLAYER);
			AudioPlayerEngine_Entered(&AudioManager);
		}
		Vehicle_SetDriver(veh, ped);
		if (!VEH(veh)->bEngineOn)
			VEH(veh)->bEngineOn = true;

		Ped_SetPedState((CEntity*)ped, PED_DRIVING);
		Ped_StopNonPartialAnims(ped);
		Ped_RemoveWeaponWhenEnteringVehicle(ped);
		return;
	}

	if (PED(ped)->m_pVehicleAnim)
		PED(ped)->m_pVehicleAnim->blendDelta = -1000.0f;

	PED(ped)->bDoBloodyFootprints = false;
	if (VEH(veh)->m_nAlarmState == -1)
		VEH(veh)->m_nAlarmState = 15000;

	if (Ped_IsPlayer((CEntity*)ped)) {
		if (PED(ped)->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || (VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE)) {
			if (ENT(veh)->m_status == STATUS_SIMPLE) {
				PVEC(PHYS(veh)->m_vecMoveSpeed) = V3(0.0f, 0.0f, 0.0f);
				PVEC(PHYS(veh)->m_vecTurnSpeed) = V3(0.0f, 0.0f, 0.0f);
			}
			(ENT(veh)->m_status = STATUS_PLAYER);
		}
		AudioPlayerEngine_Entered(&AudioManager);
	} else if (PED(ped)->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
		if (ENT(veh)->m_status == STATUS_SIMPLE) {
			PVEC(PHYS(veh)->m_vecMoveSpeed) = V3(0.0f, 0.0f, 0.0f);
			PVEC(PHYS(veh)->m_vecTurnSpeed) = V3(0.0f, 0.0f, 0.0f);
		}
		(ENT(veh)->m_status = STATUS_PHYSICS);
	}

	if (PED(ped)->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
		for (int i = 0; i < VEH(veh)->m_nNumMaxPassengers; ++i) {
			CPed *passenger = VEH(veh)->pPassengers[i];
			if (passenger && !PED(passenger)->bStayInCarOnJack && !PED(passenger)->bHeldHostageInCar && (PED(passenger)->m_leader != ped || !PED(ped)->bIsLeader)) {
				Ped_SetObjectiveEntity((CPed*)passenger, OBJECTIVE_LEAVE_CAR, veh);
				PED(passenger)->m_leaveCarTimer = (*Timer_GetTimeInMilliseconds());
			}
		}
	}

	if (PED(ped)->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || PED(ped)->m_nPedState == PED_CARJACK) {
		Vehicle_SetDriver(veh, ped);
		if (VEH(veh)->VehicleCreatedBy == PARKED_VEHICLE) {
			VEH(veh)->VehicleCreatedBy = RANDOM_VEHICLE;
			++CarCtrl_NumRandomCars;
			--CarCtrl_NumParkedCars;
		}
		if (VEH(veh)->bIsAmbulanceOnDuty) {
			VEH(veh)->bIsAmbulanceOnDuty = false;
			--CarCtrl_NumAmbulancesOnDuty;
		}
		if (VEH(veh)->bIsFireTruckOnDuty) {
			VEH(veh)->bIsFireTruckOnDuty = false;
			--CarCtrl_NumFiretrucksOnDuty;
		}
		if (PED(ped)->m_nPedType == PEDTYPE_COP && Vehicle_IsLawEnforcementVehicle(veh))
			Vehicle_SetLawEnforcer(veh, true);

		if (!VEH(veh)->bEngineOn) {
			VEH(veh)->bEngineOn = true;
			DMAudio_PlayOneShot(PHYS(ped)->m_audioEntityId, SOUND_CAR_ENGINE_START, 1.0f);
		}
		if (PED(ped)->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER && PED(ped)->CharCreatedBy == RANDOM_CHAR
			&& ped != (void*)(FindPlayerPed()) && PED(ped)->m_nPedType != PEDTYPE_EMERGENCY) { // rouz edit (Claude)

			CarCtrl_JoinCarWithRoadSystem(veh);
			VEH(veh)->AutoPilot.m_nCarMission = MISSION_CRUISE;
			VEH(veh)->AutoPilot.m_nTempAction = TEMPACT_NONE;
			VEH(veh)->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
			VEH(veh)->AutoPilot.m_nCruiseSpeed = 25;
		}
		Ped_SetPedState((CEntity*)ped, PED_DRIVING);
		if (PED(ped)->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER) {

			// Delegate the test of the objective to the C implementation
			if (PedLogic_IsGoOnFootObjective(PED(ped)->m_prevObjective))
				PED(ped)->m_prevObjective = OBJECTIVE_NONE;

			Ped_RestorePreviousObjective(ped);
		}

	} else {

		bool slowDown = false;
		if (PED(ped)->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER && VEH(veh)->pDriver && PED(ped)->CharCreatedBy == RANDOM_CHAR)
			slowDown = true;

		// VC also has a dead condition in here.

		// Delegate the choice of the seat to the C implementation
		int passengerSeat = PedLogic_PassengerSeat((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE), VEH(veh)->bIsBus, PED(ped)->m_vehDoor);
		if (passengerSeat >= 0)
			Vehicle_AddPassengerSeat(veh, ped, passengerSeat);
		else
			Vehicle_AddPassenger(veh, ped);
		Ped_SetPedState((CEntity*)ped, PED_DRIVING);
		if (PedLogic_IsGoOnFootObjective(PED(ped)->m_prevObjective))
			PED(ped)->m_prevObjective = OBJECTIVE_NONE;

		Ped_RestorePreviousObjective(ped);

		// VC has conditional OBJECTIVE_LEAVE_CAR here, which runs if it entered the first dead condition.

		if(slowDown)
			VEH(veh)->AutoPilot.m_nCruiseSpeed = 17;
	}

	int8 doorFlag;
	if ((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE)) {
		doorFlag = GetBikeDoorFlagInclJumpInFromFront(PED(ped)->m_vehDoor);
	} else {
		doorFlag = GetEnterCarDoorFlag(PED(ped)->m_vehDoor, VEH(veh)->m_nNumMaxPassengers);
	}

	VEH(veh)->m_nGettingInFlags &= ~doorFlag;

	if (VEH(veh)->bIsBus && !VEH(veh)->m_nGettingInFlags)
		Automobile_SetBusDoorTimer(AUTO(((CVehicle *)veh)), 1000, 1, *Timer_GetTimeInMilliseconds());

	// Delegate the test of the objectives that stay to the C implementation
	if (!PedLogic_KeepsObjectiveInCar(PED(ped)->m_objective))
		Ped_SetObjective((CPed*)ped, OBJECTIVE_NONE);

	Ped_AddInCarAnims(ped, veh, (VEH(veh)->pDriver == ped));
	if (VEH(veh)->bIsBus)
		PED(ped)->bRenderPedInCar = false;

	// FIX: RegisterVehicleOfInterest not just registers the vehicle, but also updates register time. So remove the IsThisVehicleInteresting check.
#ifndef FIX_BUGS
	if (Ped_IsPlayer((CEntity*)ped) && !CarCtrl_IsThisVehicleInteresting(veh) && VEH(veh)->VehicleCreatedBy != MISSION_VEHICLE) {
#else
	if (Ped_IsPlayer((CEntity*)ped) && VEH(veh)->VehicleCreatedBy != MISSION_VEHICLE) {
#endif
		CarCtrl_RegisterVehicleOfInterest(veh);

		if (!VEH(veh)->bHasBeenOwnedByPlayer && VEH(veh)->VehicleCreatedBy != MISSION_VEHICLE)
			Events_RegisterEntity(EVENT_STEAL_CAR,EVENT_ENTITY_VEHICLE,(CEntity*)veh,ped,1500); // rouz edit (Claude)

		VEH(veh)->bHasBeenOwnedByPlayer = true;
	}
	PED(ped)->bChangedSeat = true;
}

bool
Ped_CanBeDeleted(CPed *ped)
{
	// Delegate to the C implementation
	return PedLogic_CanBeDeleted(PED(ped));
}

bool
Ped_CanBeDeletedEvenInVehicle(CPed *ped)
{
	// Delegate to the C implementation
	return PedLogic_CanBeDeletedEvenInVehicle(PED(ped));
}

void
Ped_AddWeaponModel(CPed *ped, int32 id)
{
	CPedData *pd = PED(ped);
	if (id != -1) {
		if (pd->m_pWeaponModel)
			Ped_RemoveWeaponModel(ped, -1);

		pd->m_pWeaponModel = (RpAtomic*)SimpleModelInfo_CreateInstance((SimpleModelInfoC*)ModelRegistry_Get(id)); // rouz edit (ChatGPT)
		BaseModelInfo_AddRef((CBaseModelInfoData*)((CBaseModelInfoData*)ModelRegistry_Get(id))); // rouz edit (ChatGPT)
		pd->m_wepModelID = id;

		if (Ped_IsPlayer((CEntity*)ped) && id == MI_MINIGUN)
			PLAYER(((CPlayerPed*)ped))->m_pMinigunTopAtomic = (RpAtomic*)SimpleModelInfo_CreateInstance((SimpleModelInfoC*)ModelRegistry_Get(MI_MINIGUN2)); // rouz edit (ChatGPT)
	}
}

static RwObject*
RemoveAllModelCB(RwObject *object, void *data)
{
	RpAtomic *atomic = (RpAtomic*)object;
	if (((SimpleModelInfoC *)VisibilityPlugins_GetAtomicModelInfo(atomic))) {
		RpClumpRemoveAtomic(RpAtomicGetClump(atomic), atomic);
		RpAtomicDestroy(atomic);
	}
	return object;
}

void
Ped_RemoveWeaponModel(CPed *ped, int32 modelId)
{
	CPedData *pd = PED(ped);
	// modelId is not used!! This function just removes the current weapon.
	if(pd->m_pWeaponModel){
		if (modelId == -1
			|| ((SimpleModelInfoC *)VisibilityPlugins_GetAtomicModelInfo(pd->m_pWeaponModel)) == (void*)(((CBaseModelInfoData*)ModelRegistry_Get(modelId)))) { // rouz edit (ChatGPT)
			BaseModelInfo_RemoveRef((CBaseModelInfoData*)((SimpleModelInfoC *)VisibilityPlugins_GetAtomicModelInfo(pd->m_pWeaponModel)));
			RwFrame* frm = RpAtomicGetFrame(pd->m_pWeaponModel);
			RpAtomicDestroy(pd->m_pWeaponModel);
			RwFrameDestroy(frm);
			pd->m_pWeaponModel = nil;
		}
	}

	if (Ped_IsPlayer((CEntity*)ped) && (modelId == -1 || modelId == MI_MINIGUN)) {
		//+ rouz edit (Claude)
		// Destroy the minigun top atomic through a pointer to the field, as the C++ reference did
		RpAtomic **atm = &PLAYER(((CPlayerPed*)ped))->m_pMinigunTopAtomic;
		if (*atm) {
			RwFrame *frm = RpAtomicGetFrame(*atm);
			RpAtomicDestroy(*atm);
			RwFrameDestroy(frm);
			*atm = nil;
		}
		//- rouz edit (Claude)
	}
	pd->m_wepModelID = -1;
}

void
Ped_RequestDelayedWeapon(CPed *ped)
{
	CPedData *pd = PED(ped);
	if (pd->m_delayedWeapon != WEAPONTYPE_UNIDENTIFIED) {
		int modelId1 = WeaponInfo_GetWeaponInfo(pd->m_delayedWeapon)->m_nModelId;
		int modelId2 = WeaponInfo_GetWeaponInfo(pd->m_delayedWeapon)->m_nModel2Id;
		if (modelId1 != -1)
			Streaming_RequestModel(modelId1, STREAMFLAGS_DEPENDENCY); // rouz edit (ChatGPT)
		if (modelId2 != -1)
			Streaming_RequestModel(modelId2, STREAMFLAGS_DEPENDENCY); // rouz edit (ChatGPT)

		if ((modelId1 == -1 || Streaming_HasModelLoaded(modelId1)) // rouz edit (ChatGPT)
			&& (modelId2 == -1 || Streaming_HasModelLoaded(modelId2))) { // rouz edit (ChatGPT)
			Ped_GiveWeapon(ped, pd->m_delayedWeapon, pd->m_delayedWeaponAmmo, 1);
			pd->m_delayedWeapon = WEAPONTYPE_UNIDENTIFIED;
		}
	}
}

void
Ped_GiveDelayedWeapon(CPed *ped, int32 weapon, uint32 ammo)
{
	CPedData *pd = PED(ped);
	pd->m_delayedWeapon = weapon;
	pd->m_delayedWeaponAmmo = ammo;
	if (pd->m_delayedWeapon != WEAPONTYPE_UNIDENTIFIED) {
		int modelId1 = WeaponInfo_GetWeaponInfo(pd->m_delayedWeapon)->m_nModelId;
		int modelId2 = WeaponInfo_GetWeaponInfo(pd->m_delayedWeapon)->m_nModel2Id;
		if (modelId1 != -1)
			Streaming_RequestModel(modelId1, STREAMFLAGS_DEPENDENCY); // rouz edit (ChatGPT)
		if (modelId2 != -1)
			Streaming_RequestModel(modelId2, STREAMFLAGS_DEPENDENCY); // rouz edit (ChatGPT)

		if ((modelId1 == -1 || Streaming_HasModelLoaded(modelId1)) // rouz edit (ChatGPT)
			&& (modelId2 == -1 || Streaming_HasModelLoaded(modelId2))) { // rouz edit (ChatGPT)
			Ped_GiveWeapon(ped, pd->m_delayedWeapon, pd->m_delayedWeaponAmmo, true);
			pd->m_delayedWeapon = WEAPONTYPE_UNIDENTIFIED;
		}
	}
}

int32
Ped_GiveWeapon(CPed *ped, int32 weaponType, uint32 ammo, bool unused)
{
	CPedData *pd = PED(ped);
	int slot = Ped_GetWeaponSlot(ped, weaponType);

	if (pd->m_weapons[slot].m_eWeaponType == weaponType) {
		(pd->m_weapons[slot]).m_nAmmoTotal += ammo;
		if (weaponType < WEAPONTYPE_TOTALWEAPONS && weaponType > WEAPONTYPE_UNARMED && WeaponInfo_ms_aMaxAmmoForWeapon[weaponType] >= 0) {

			// Looks like abandoned idea. This block never runs, ms_aMaxAmmoForWeapon is always -1.
			(pd->m_weapons[slot]).m_nAmmoTotal = General_MinInt(WeaponInfo_ms_aMaxAmmoForWeapon[weaponType], (pd->m_weapons[slot]).m_nAmmoTotal);
		} else {
			(pd->m_weapons[slot]).m_nAmmoTotal = General_MinInt(99999, (pd->m_weapons[slot]).m_nAmmoTotal);
		}
		Weapon_ReloadWeapon(&pd->m_weapons[slot]);
		if ((pd->m_weapons[slot]).m_eWeaponState == WEAPONSTATE_OUT_OF_AMMO && (pd->m_weapons[slot]).m_nAmmoTotal > 0)
			(pd->m_weapons[slot]).m_eWeaponState = WEAPONSTATE_READY;
	} else {
		if ((pd->m_weapons[slot].m_eWeaponType != WEAPONTYPE_UNARMED)) {
			if (WeaponInfo_IsWeaponSlotAmmoMergeable(slot))
				ammo += (pd->m_weapons[slot]).m_nAmmoTotal;

			Ped_RemoveWeaponModel(ped, (WeaponInfo_GetWeaponInfo((pd->m_weapons[slot]).m_eWeaponType)->m_nModelId));
			Weapon_Shutdown(&pd->m_weapons[slot]);
		}
		Weapon_Initialise(&pd->m_weapons[slot], weaponType, ammo);
		if (slot == pd->m_currentWeapon && !pd->bInVehicle) {
			Ped_AddWeaponModel(ped, (WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType)->m_nModelId));
		}
	}
	if ((pd->m_weapons[slot]).m_eWeaponState != WEAPONSTATE_OUT_OF_AMMO)
		(pd->m_weapons[slot]).m_eWeaponState = WEAPONSTATE_READY;

	return slot;
}

int
Ped_GetWeaponSlot(CPed *ped, int32 weaponType)
{
	return WeaponInfo_GetWeaponInfo(weaponType)->m_nWeaponSlot;
}

void
Ped_SetCurrentWeaponSlot(CPed *ped, int32 slot)
{
	CPedData *pd = PED(ped);
	if (slot == -1)
		return;

	CWeaponInfo* weaponInfo;
	if (PedWeapon(ped)->m_eWeaponType != WEAPONTYPE_UNARMED) {
		weaponInfo = WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType);
		Ped_RemoveWeaponModel(ped, weaponInfo->m_nModelId);
	}
	pd->m_currentWeapon = slot;

	if (FindPlayerPed() && Ped_IsPlayer((CEntity*)ped))
		PLAYER(((CPlayerPed*)ped))->m_nSelectedWepSlot = pd->m_currentWeapon;

	if ((pd->m_weapons[slot].m_eWeaponType != WEAPONTYPE_UNARMED)) {
		weaponInfo = WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType);
		Ped_AddWeaponModel(ped, weaponInfo->m_nModelId);
	}
}

void
Ped_SetCurrentWeaponType(CPed *ped, int32 weaponType)
{
	Ped_SetCurrentWeaponSlot(ped, WeaponInfo_GetWeaponInfo(weaponType)->m_nWeaponSlot);
}

void
Ped_GrantAmmo(CPed *ped, int32 weaponType, uint32 ammo)
{
	CPedData *pd = PED(ped);
	int slot = WeaponInfo_GetWeaponInfo(weaponType)->m_nWeaponSlot;
	if (slot == -1)
		return;

	// Add the ammo in C, a maximum only counts for real weapon types
	int32 maxAmmo = (weaponType < WEAPONTYPE_TOTALWEAPONS && weaponType > WEAPONTYPE_UNARMED) ? WeaponInfo_ms_aMaxAmmoForWeapon[weaponType] : -1;
	Weapon_GrantAmmo(&(pd->m_weapons[slot]), ammo, maxAmmo);
}

void
Ped_SetAmmo(CPed *ped, int32 weaponType, uint32 ammo)
{
	CPedData *pd = PED(ped);
	int slot = WeaponInfo_GetWeaponInfo(weaponType)->m_nWeaponSlot;
	if (slot == -1)
		return;

	// Set the ammo in C, a maximum only counts for real weapon types
	int32 maxAmmo = (weaponType < WEAPONTYPE_TOTALWEAPONS && weaponType > WEAPONTYPE_UNARMED) ? WeaponInfo_ms_aMaxAmmoForWeapon[weaponType] : -1;
	Weapon_SetAmmo(&(pd->m_weapons[slot]), ammo, maxAmmo);
}

void
Ped_ClearWeapons(CPed *ped)
{
	CPedData *pd = PED(ped);
	Ped_RemoveWeaponModel(ped, -1);
	for (int i = 0; i < ARRAY_SIZE(pd->m_weapons); i++) {
		Weapon_Shutdown(&pd->m_weapons[i]);
	}
	Ped_SetCurrentWeaponType(ped, WEAPONTYPE_UNARMED);
}

void
Ped_RemoveWeaponWhenEnteringVehicle(CPed *ped)
{
	CPedData *pd = PED(ped);
	if (Ped_IsPlayer((CEntity*)ped) && (pd->m_weapons[5].m_eWeaponType != WEAPONTYPE_UNARMED) && (pd->m_weapons[5]).m_nAmmoTotal > 0 && PlayerPed_GetPlayerInfo((CPed*)((CPlayerPed*)ped))->m_bDriveByAllowed) {
		if (pd->m_storedWeapon == WEAPONTYPE_UNIDENTIFIED)
			pd->m_storedWeapon = PedWeapon(ped)->m_eWeaponType;
		Ped_SetCurrentWeaponType(ped, (pd->m_weapons[5]).m_eWeaponType); // rouz edit (Claude): it's a weapon type, the slot setter indexed the weapons with it and crashed
	} else {
		CWeaponInfo *ourWeapon = WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType);
		Ped_RemoveWeaponModel(ped, ourWeapon->m_nModelId);
	}
}
void
Ped_ReplaceWeaponWhenExitingVehicle(CPed *ped)
{
	CPedData *pd = PED(ped);
	eWeaponType weaponType = PedWeapon(ped)->m_eWeaponType;

	// If it's Uzi, we may have stored weapon. Uzi is the only gun we can use in car.
	if (Ped_IsPlayer((CEntity*)ped) && Ped_GetWeaponSlot(ped, weaponType) == WEAPONSLOT_SUBMACHINEGUN) {
		if (pd->m_storedWeapon != WEAPONTYPE_UNIDENTIFIED) {
			Ped_SetCurrentWeaponType(ped, pd->m_storedWeapon); // rouz edit (Claude): the stored weapon is a type, not a slot
			pd->m_storedWeapon = WEAPONTYPE_UNIDENTIFIED;
		}
	} else {
		Ped_AddWeaponModel(ped, (WeaponInfo_GetWeaponInfo(weaponType)->m_nModelId));
	}
}

void
Ped_PreRenderImpl(CPed *ped)
{
	CPhysicalData *ph = PHYS(ped);
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	Shadows_StoreShadowForPed(ped, TimeCycle_m_fShadowDisplacementX[TimeCycle_m_CurrentStoredValue], TimeCycle_m_fShadowDisplacementY[TimeCycle_m_CurrentStoredValue], TimeCycle_m_fShadowFrontX[TimeCycle_m_CurrentStoredValue], TimeCycle_m_fShadowFrontY[TimeCycle_m_CurrentStoredValue], TimeCycle_m_fShadowSideX[TimeCycle_m_CurrentStoredValue], TimeCycle_m_fShadowSideY[TimeCycle_m_CurrentStoredValue]);

	Entity_UpdateRpHAnimImpl((CEntity*)ped);

	bool bIsWindModifierTurnedOn = false;
	float fAnyDirectionShift = 1.0f;
	bool bIsPedDrivingBikeOrOpenTopCar = false;
	if (Ped_IsPlayer((CEntity*)ped) && WindModifiers_FindWindModifier(WindModifiers_BackendVector(&POS(ped)), &fAnyDirectionShift, &fAnyDirectionShift)
		&& !CullZones_PlayerNoRain() && pd->m_nPedState != PED_DRIVING)
		bIsWindModifierTurnedOn = true;

	if (pd->m_nPedState == PED_DRIVING && pd->m_pMyVehicle) {
		if (VEH(pd->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BIKE
			|| (VEH(pd->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_CAR && Vehicle_IsOpenTopCar(pd->m_pMyVehicle)))
			bIsPedDrivingBikeOrOpenTopCar = true;
	}

	bool bIsPedSkydiving = PlayerSwim_IsSkydiving(ped); // rouz edit (Claude)

	if (bIsWindModifierTurnedOn || bIsPedDrivingBikeOrOpenTopCar || bIsPedSkydiving) { // rouz edit (Claude)
		float fWindMult = 0.0f;
		if (bIsPedDrivingBikeOrOpenTopCar) {
			fWindMult = VDot(PVEC(PHYS(pd->m_pMyVehicle)->m_vecMoveSpeed), FWD(ped));
			//+ rouz edit (Claude)
			// Air from any direction flaps the clothes, falling or sliding sideways too, capped at a bike's top speed when it isn't forward
			fWindMult = Max(fWindMult, Min(VMag(PVEC(PHYS(pd->m_pMyVehicle)->m_vecMoveSpeed)), 1.0f));
			//- rouz edit (Claude)
			if (fWindMult > 0.4f) {
				float volume = (fWindMult - 0.4f) / 0.6f;
				DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_SHIRT_WIND_FLAP, volume);
			}
		}

		if (bIsWindModifierTurnedOn)
			// Delegate the limited wind to the C implementation
			fWindMult = PedLogic_LimitedWindMult(fWindMult, fAnyDirectionShift);

		//+ rouz edit (Claude)
		// The air rushing past a free falling body flaps the clothes with the airspeed, no more than at the top speed of a bike
		if (bIsPedSkydiving)
			fWindMult = Max(fWindMult, Min(VMag(PVEC(ph->m_vecMoveSpeed)), 1.0f));
		//- rouz edit (Claude)

		// Use the C helper and retain the original typed SDK result
		RpHAnimHierarchy* hier = ((RpHAnimHierarchy*)GetAnimHierarchyFromSkinClump(((RpClump*)ed->m_rwObject)));
		int32 idx;
		RwV3d scale;
		float fScaleOffset;

		fScaleOffset = fWindMult * 0.2f;
		scale.x = General_GetRandomNumberInRangeFloat(1.0f - fScaleOffset, 1.0f + fScaleOffset);
		scale.y = General_GetRandomNumberInRangeFloat(1.0f - fScaleOffset, 1.0f + fScaleOffset);
		scale.z = General_GetRandomNumberInRangeFloat(1.0f - fScaleOffset, 1.0f + fScaleOffset);

		idx = RpHAnimIDGetIndex(hier, ConvertPedNode2BoneTag(PED_NECK));
		RwMatrix* neck = &RpHAnimHierarchyGetMatrixArray(hier)[idx];
		RwMatrixScale(neck, &scale, rwCOMBINEPRECONCAT);

		fScaleOffset = fWindMult * 0.1f;
		scale.x = General_GetRandomNumberInRangeFloat(1.0f - fScaleOffset, 1.0f + fScaleOffset);
		scale.y = General_GetRandomNumberInRangeFloat(1.0f - fScaleOffset, 1.0f + fScaleOffset);
		scale.z = General_GetRandomNumberInRangeFloat(1.0f - fScaleOffset, 1.0f + fScaleOffset);

		idx = RpHAnimIDGetIndex(hier, ConvertPedNode2BoneTag(PED_CLAVICLEL));
		RwMatrix* clavicleL = &RpHAnimHierarchyGetMatrixArray(hier)[idx];
		RwMatrixScale(clavicleL, &scale, rwCOMBINEPRECONCAT);

		idx = RpHAnimIDGetIndex(hier, ConvertPedNode2BoneTag(PED_CLAVICLER));
		RwMatrix* clavicleR = &RpHAnimHierarchyGetMatrixArray(hier)[idx];
		RwMatrixScale(clavicleR, &scale, rwCOMBINEPRECONCAT);

		idx = RpHAnimIDGetIndex(hier, ConvertPedNode2BoneTag(PED_MID));
		RwMatrix* mid = &RpHAnimHierarchyGetMatrixArray(hier)[idx];
		RwMatrixScale(mid, &scale, rwCOMBINEPRECONCAT);

		fScaleOffset = fWindMult * 0.2f;
		scale.x = General_GetRandomNumberInRangeFloat(1.0f - fScaleOffset, 1.0f + fScaleOffset);
		scale.y = General_GetRandomNumberInRangeFloat(1.0f - fScaleOffset, 1.0f + fScaleOffset);
		scale.z = General_GetRandomNumberInRangeFloat(1.0f - fScaleOffset, 1.0f + fScaleOffset);

		idx = RpHAnimIDGetIndex(hier, ConvertPedNode2BoneTag(PED_UPPERARML));
		RwMatrix* upperArmL = &RpHAnimHierarchyGetMatrixArray(hier)[idx];
		RwMatrixScale(upperArmL, &scale, rwCOMBINEPRECONCAT);

		idx = RpHAnimIDGetIndex(hier, ConvertPedNode2BoneTag(PED_UPPERARMR));
		RwMatrix* upperArmR = &RpHAnimHierarchyGetMatrixArray(hier)[idx];
		RwMatrixScale(upperArmR, &scale, rwCOMBINEPRECONCAT);
	}

	if (pd->bBodyPartJustCameOff && pd->m_bodyPartBleeding == PED_HEAD) {
		// scale head to 0 if shot off
		// Use the C helper and retain the original typed SDK result
		RpHAnimHierarchy* hier = ((RpHAnimHierarchy*)GetAnimHierarchyFromSkinClump(((RpClump*)ed->m_rwObject)));
		int32 idx = RpHAnimIDGetIndex(hier, ConvertPedNode2BoneTag(PED_HEAD));
		RwMatrix* head = &RpHAnimHierarchyGetMatrixArray(hier)[idx];
		RwV3d zero = { 0.0f, 0.0f, 0.0f };
		RwMatrixScale(head, &zero, rwCOMBINEPRECONCAT);
	}

	if (Ped_IsPlayer((CEntity*)ped) && gfTommyFatness != 1.0f) {
		// Use the C helper and retain the original typed SDK result
		RpHAnimHierarchy* hier = ((RpHAnimHierarchy*)GetAnimHierarchyFromSkinClump(((RpClump*)ed->m_rwObject)));
		RwV3d scale;
		static const int fatBones[] = { PED_HEAD, PED_NECK, PED_MID, PED_UPPERLEGL, PED_UPPERLEGR, PED_LOWERLEGR, PED_LOWERLEGL, PED_FOOTL, PED_FOOTR,
			PED_UPPERARML, PED_UPPERARMR, PED_FOREARML, PED_FOREARMR };

		// Delegate the scale of the bones to the C implementation
		scale.x = 1.0f;
		for (int i = 0; i < (int)ARRAY_SIZE(fatBones); i++) {
			scale.y = PedLogic_TommyFatnessScale(fatBones[i], gfTommyFatness);
			scale.z = scale.y;
			int32 idx = RpHAnimIDGetIndex(hier, ConvertPedNode2BoneTag(fatBones[i]));
			RwMatrix* boneMatrix = &RpHAnimHierarchyGetMatrixArray(hier)[idx];
			RwMatrixScale(boneMatrix, &scale, rwCOMBINEPRECONCAT);
		}
	}

	if (pd->bBodyPartJustCameOff && pd->bIsPedDieAnimPlaying && pd->m_bodyPartBleeding != -1 && ((*Timer_GetFrameCounter()) & 7) > 3) {
		CVector bloodDir = V3(0.0f, 0.0f, 0.0f);
		CVector bloodPos = V3(0.0f, 0.0f, 0.0f);

		Ped_TransformToNode(ped, &bloodPos, pd->m_bodyPartBleeding);

		// Delegate the direction of the blood to the C implementation
		const float upC[3] = { UP(ped).x, UP(ped).y, UP(ped).z };
		const float rightC[3] = { RIGHT(ped).x, RIGHT(ped).y, RIGHT(ped).z };
		const float forwardC[3] = { FWD(ped).x, FWD(ped).y, FWD(ped).z };
		float bloodDirC[3];
		PedLogic_BloodSpurtDirection(pd->m_bodyPartBleeding, upC, rightC, forwardC, bloodDirC);
		bloodDir = V3(bloodDirC[0], bloodDirC[1], bloodDirC[2]);
		for(int i = 0; i < 4; i++)
			Particle_AddParticle(PARTICLE_BLOOD_SPURT, &bloodPos, &bloodDir, nil, 0.0f, 0, 0, 0, 0);
	}
	if (Weather_Rain > 0.3f && TheCamera.SoundDistUp > 15.0f) {
		if (VMag(VSub((*Camera_GetPositionPtr()), POS(ped))) < 25.0f) { // rouz edit (Claude)
			bool doSplashUp = true;
			CColModel *ourCol = ((CColModel*)ModelRegistry_Collision(ModelRegistry_Get(ed->m_modelIndex))); // rouz edit (ChatGPT)
			CVector speed = PlayerSpeed();

			if (Abs(speed.x) <= 0.05f && Abs(speed.y) <= 0.05f) {
				if (!(pd->m_nPedState == PED_FALL || pd->m_nPedState == PED_DIE || pd->m_nPedState == PED_DEAD) && pd->m_nPedState != PED_ATTACK && pd->m_nPedState != PED_FIGHT) {
					if (!Ped_IsPedHeadAbovePos(ped, 0.3f) || RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_IDLE_TIRED)) {
						doSplashUp = false;
					}
				} else
					doSplashUp = false;
			} else
				doSplashUp = false;

			if (doSplashUp && ourCol->numSpheres > 0) {
				for(int i = 0; i < ourCol->numSpheres; i++) {
					CColSphere *sphere = &ourCol->spheres[i];
					CVector splashPos;
					switch (sphere->piece) {
						case PEDPIECE_LEFTARM: case PEDPIECE_RIGHTARM: case PEDPIECE_HEAD: splashPos = MMulV(MAT(ped), CVOf(ourCol->spheres[i].bounds.center)); // rouz edit (Claude)
							splashPos.z += 0.7f * sphere->bounds.radius;
							splashPos.x += General_GetRandomNumberInRangeFloat(-0.15f, 0.15f);
							splashPos.y += General_GetRandomNumberInRangeFloat(-0.15f, 0.15f);
							Particle_AddParticle(PARTICLE_RAIN_SPLASHUP, &splashPos, VTMP(V3(0.0f, 0.0f, 0.0f)), nil, 0.0f, 0, 0, General_GetRandomNumber() & 1, 0);
							break;
						default:
							break;
					}
				}
			}
		}
	}
}

CVector vecTestTemp = { -1.0f, -1.0f, -1.0f };

void
Ped_RenderImpl(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (pd->bInVehicle && pd->m_pMyVehicle && pd->m_nPedState != PED_EXIT_CAR && pd->m_nPedState != PED_DRAG_FROM_CAR) {
		if (!pd->bRenderPedInCar)
			return;

		if (!(VEH(pd->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BIKE) && !Ped_IsPlayer((CEntity*)ped)) {
			// Use the active reflection camera when deciding whether a seated ped is too distant
						CVector pedRenderCameraPosition = (*Camera_GetPositionPtr());
#if defined(REVC_SOFTWARE_POLYGONS) && defined(EXTENDED_PIPELINES) && defined(LIBRW)
			CustomPipes_GetEnvMapCamPos(&pedRenderCameraPosition); // rouz edit (Claude)
#endif
			float camDistSq = VMagSqr(VSub(pedRenderCameraPosition, POS(ped))); // rouz edit (Claude)
						if (camDistSq > SQR(((VEH(pd->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BOAT) ? 40.0f : 25.0f) * TheCamera.LODDistMultiplier))
				return;
		}
	}

	Entity_RenderImpl((CEntity*)ped);

	if(pd->m_pWeaponModel){
		// Use the C helper and retain the original typed SDK result
		RpHAnimHierarchy *hier = ((RpHAnimHierarchy*)GetAnimHierarchyFromSkinClump(((RpClump*)ed->m_rwObject)));
		int idx = RpHAnimIDGetIndex(hier, pd->m_pFrames[PED_HANDR]->nodeID);
		RwMatrix *mat = &RpHAnimHierarchyGetMatrixArray(hier)[idx];
		RwFrame *frame = RpAtomicGetFrame(pd->m_pWeaponModel);
		*RwFrameGetMatrix(frame) = *mat;
		RwFrameUpdateObjects(frame);
		RpAtomicRender(pd->m_pWeaponModel);
		if (Ped_IsPlayer((CEntity*)ped)) {
			CPlayerPed *player = (CPlayerPed*)ped;
			if (PLAYER(player)->m_pMinigunTopAtomic) {
				frame = RpAtomicGetFrame(PLAYER(player)->m_pMinigunTopAtomic);
				*RwFrameGetMatrix(frame) = *mat;

				PLAYER(player)->m_fGunSpinAngle = PLAYER(player)->m_fGunSpinSpeed * (*Timer_GetTimeStep()) + PLAYER(player)->m_fGunSpinAngle;
				if (PLAYER(player)->m_fGunSpinAngle > TWOPI)
					PLAYER(player)->m_fGunSpinAngle -= TWOPI;

				CMatrix mgTopMat = { 0 }, localAdjMat = { 0 }; // rouz edit (Claude): detached like the CMatrix constructor, Matrix_Attach reads m_hasRwMatrix and m_attachment
				Matrix_Attach(&mgTopMat, RwFrameGetMatrix(frame), false);
				MatSetRotateX(&localAdjMat, PLAYER(player)->m_fGunSpinAngle);
				MatrixMath_Rotate(localAdjMat.f, DEGTORAD(-4.477f)* vecTestTemp.x, DEGTORAD(29.731f) * vecTestTemp.y, DEGTORAD(1.064f) * vecTestTemp.z);
				MPOS(localAdjMat) = VAdd(MPOS(localAdjMat), V3(0.829f, -0.001f, 0.226f)); // rouz edit (Claude)
				MatMulInPlace(&mgTopMat, &localAdjMat); // rouz edit (Claude)
				Matrix_UpdateRW(&mgTopMat);

				RwFrameUpdateObjects(frame);
				RpAtomicRender(PLAYER(player)->m_pMinigunTopAtomic);
			}
		}
	}
}

void
Ped_CheckAroundForPossibleCollisions(CPed *ped)
{
	CPedData *pd = PED(ped);
	CVector ourCentre, objCentre;
	CEntity *objects[8];
	int16 maxObject;

	if ((*Timer_GetTimeInMilliseconds()) <= pd->m_nPedStateTimer)
		return;

	Entity_GetBoundCentre(PLACE(ped), ENT(ped), &ourCentre.x);

	World_FindObjectsInRangeP(&ourCentre, 10.0f, true, &maxObject, 6, objects, false, true, false, true, false);
	for (int i = 0; i < maxObject; i++) {
		CEntity *object = objects[i];
		if (pd->bRunningToPhone) {
			if (PhoneInfo_PhoneAtThisPosition(&gPhoneInfo, (POS(object)).x, (POS(object)).y))
				break;
		}
		Entity_GetBoundCentre(PLACE(object), ENT(object), &objCentre.x);
		float radius = Entity_GetBoundRadius(ENT(object));
		if (radius > 4.5f || radius < 1.0f)
			radius = 1.0f;

		// Developers gave up calculating Z diff. later according to asm.
		float diff = VMagSqr2D(VSub(ourCentre, objCentre));

		if (sq(radius + 1.0f) > diff)
			pd->m_fRotationDest += DEGTORAD(22.5f);
	}
}

void
Ped_SetIdle(CEntity *pedEnt)
{
	CPed *ped = (CPed*)pedEnt;
	CPedData *pd = PED(ped);
	if (pd->m_nPedState != PED_IDLE && pd->m_nPedState != PED_MUG && pd->m_nPedState != PED_FLEE_ENTITY) {
		if (pd->m_nPedState == PED_AIM_GUN)
			Ped_ClearPointGunAt(ped);

		Ped_SetPedState((CEntity*)ped, PED_IDLE);
		Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
		pd->m_nLastPedState = PED_NONE;
	}
	if (pd->m_nWaitState == WAITSTATE_FALSE) {
		pd->m_nWaitTimer = (*Timer_GetTimeInMilliseconds()) + General_GetRandomNumberInRangeInt(2000, 4000);
	}
}

void
Ped_Idle(CPed *ped)
{
	CPedData *pd = PED(ped);
	CVehicle *veh = pd->m_pMyVehicle;
	if (veh && VEH(veh)->m_nGettingOutFlags && pd->m_vehDoor) {

		if (VEH(veh)->m_nGettingOutFlags & GetCarDoorFlag(pd->m_vehDoor)) {

			if (pd->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT) {

				CVector doorPos = Ped_GetPositionToOpenCarDoorV(veh, pd->m_vehDoor);
				CVector doorDist = VSub(POS(ped), doorPos); // rouz edit (Claude)

				if (VMagSqr(doorDist) < sq(0.5f)) {
					Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
					return;
				}
			}
		}
	}

	if (pd->m_nMoveState != PEDMOVE_STILL && !Ped_IsPlayer((CEntity*)ped))
		Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);

	PV2(pd->m_moved) = V2(0.0f, 0.0f);
}

void
Ped_ClearPause(CPed *ped)
{
	Ped_RestorePreviousState(ped);
}

void
Ped_Pause(CPed *ped)
{
	CPedData *pd = PED(ped);
	PV2(pd->m_moved) = V2(0.0f, 0.0f);
	if ((*Timer_GetTimeInMilliseconds()) > pd->m_leaveCarTimer)
		Ped_ClearPause(ped);
}

void
Ped_SetFall(CPed *ped, int32 extraTime, int32 animId, uint8 evenIfNotInControl)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (pd->m_attachedTo)
		return;

	if (!Ped_IsPedInControl((CEntity*)ped) && (!evenIfNotInControl || PedLogic_DyingOrDead(PED(ped))))
		return;

	Ped_ClearLookFlag(ped);
	Ped_ClearAimFlag(ped);
	Ped_SetStoredState(ped);
	Ped_SetPedState((CEntity*)ped, PED_FALL);
	CAnimBlendAssociation *fallAssoc = nil;
	if (animId == ANIM_STD_NUM) {
		if (Ped_IsPlayer((CEntity*)ped)) {
			fallAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_ROLLOUT_LHS);
			if (!fallAssoc)
				fallAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_ROLLOUT_RHS);
		}
	} else {
		fallAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), animId);

		if (fallAssoc) {
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetCurrentTime(fallAssoc,0.0f);
			fallAssoc->blendAmount = 0.0f;
			fallAssoc->blendDelta = 8.0f;
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetRun(fallAssoc);
		}
		else {
			// Use the complete C animation manager at the original call boundary
			fallAssoc = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, animId, 8.0f);
		}
		if (animId == ANIM_STD_BIKE_FALLBACK)
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetCurrentTime(fallAssoc,0.4f);
	}

	// Delegate the time to get up again to the C implementation
	pd->m_getUpTimer = PedLogic_FallGetUpTimer(extraTime, fallAssoc != nil, Ped_IsPlayer((CEntity*)ped),
		fallAssoc && (fallAssoc->animId == ANIM_STD_ROLLOUT_LHS || fallAssoc->animId == ANIM_STD_ROLLOUT_RHS),
		fallAssoc ? fallAssoc->hierarchy->totalLength : 0.0f, fallAssoc ? fallAssoc->currentTime : 0.0f,
		(*Timer_GetTimeInMilliseconds()), ed->m_randomSeed, (*Timer_GetFrameCounter()));
	pd->bFallenDown = true;
}

void
Ped_ClearFall(CPed *ped)
{
	Ped_SetGetUp(ped);
}

void
Ped_Fall(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (pd->m_getUpTimer != UINT32_MAX && (*Timer_GetTimeInMilliseconds()) > pd->m_getUpTimer && pd->bIsStanding)
		Ped_ClearFall(ped);

	CAnimBlendAssociation *firstPartialAssoc;
	CAnimBlendAssociation *fallAssoc;

	if (Ped_IsPlayer((CEntity*)ped) && (pd->bKnockedUpIntoAir || pd->bKnockedOffBike) && !pd->bIsStanding) {
		// Use the complete C animation plugin API with explicit overload and render arguments
		firstPartialAssoc = RpAnimBlendClumpGetFirstAssociationWithMask(((RpClump*)ed->m_rwObject), ASSOC_PARTIAL);

		// What???
		if (firstPartialAssoc && (firstPartialAssoc->animId == ANIM_STD_FALL_ONBACK || firstPartialAssoc->animId == ANIM_STD_FALL_ONFRONT))
			fallAssoc = firstPartialAssoc;
		else
			fallAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_FALL_ONBACK);

		if (!fallAssoc)
			fallAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_FALL_ONFRONT);

		if (!fallAssoc && firstPartialAssoc && 0.8f * firstPartialAssoc->hierarchy->totalLength < firstPartialAssoc->currentTime) {
			if (firstPartialAssoc->flags & ASSOC_FRONTAL) {
				// Use the complete C animation manager at the original call boundary
				AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_FALL_ONFRONT, 8.0f);
			} else {
				// Use the complete C animation manager at the original call boundary
				AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_FALL_ONBACK, 8.0f);
			}
		} else if (fallAssoc && fallAssoc->blendAmount > 0.3f && fallAssoc->blendDelta >= 0.0f)	{
			float time = fallAssoc->currentTime;

			if (time > 0.667f && time - fallAssoc->timeStep <= 0.667f) {
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetCurrentTime(fallAssoc,0.0f);
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetRun(fallAssoc);
			}
		}
	} else if ((pd->bKnockedUpIntoAir || pd->bKnockedOffBike) && pd->bIsStanding && !pd->bWasStanding) {
		fallAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_FALL_ONBACK);

		if (!fallAssoc)
			fallAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_FALL_ONFRONT);

		if (fallAssoc) {
			pd->bKnockedUpIntoAir = false;
			pd->bKnockedOffBike = false;
			fallAssoc->speed = 3.0f;
			if (Ped_IsPlayer((CEntity*)ped))
				Ped_Say((CEntity*)ped, SOUND_PED_LAND);

		} else {
			// Use the complete C animation plugin API with explicit overload and render arguments
			firstPartialAssoc = RpAnimBlendClumpGetFirstAssociationWithMask(((RpClump*)ed->m_rwObject), ASSOC_PARTIAL);
			// Use the complete C association at the original native operation boundary
			if (firstPartialAssoc && !AnimAssociation_IsRunning(firstPartialAssoc)) {
				pd->bKnockedUpIntoAir = false;
				pd->bKnockedOffBike = false;
			}
		}
	}
}

bool
Ped_CheckIfInTheAir(CPed *ped)
{
	CPedData *pd = PED(ped);
	if (pd->bInVehicle)
		return false;

	CVector pos = POS(ped);
	CColPoint foundColPoint;
	CEntity *foundEntity;

	float startZ = pos.z - 1.54f;
	bool foundGround = ProcessVerticalLine(pos, startZ, &foundColPoint, &foundEntity, true, true, false, true, false, false, nil);
	if (!foundGround && pd->m_nPedState != PED_JUMP)
	{
		pos.z -= FEET_OFFSET;
		if (World_TestSphereAgainstWorld(pos, 0.15f, (CEntity*)ped, true, false, false, false, false, false))
			foundGround = true;
	}
	return !foundGround;
}

void
Ped_SetInTheAir(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (pd->bIsInTheAir)
		return;

	pd->bIsInTheAir = true;
	// Use the complete C animation manager at the original call boundary
	AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_FALL_GLIDE, 4.0f);

	if (pd->m_nPedState == PED_ATTACK) {
		Ped_ClearAttack(ped);
		Ped_ClearPointGunAt(ped);
	} else if (pd->m_nPedState == PED_FIGHT) {
		Ped_EndFight(ped, ENDFIGHT_FAST);
	}

}

void
Ped_InTheAir(CPed *ped)
{
	CPhysicalData *ph = PHYS(ped);
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	CColPoint foundCol;
	CEntity *foundEnt;

		// Finish the landing handoff if collision already accepted this airborne ped as standing.
	if (pd->bIsStanding && !pd->bIsPedDieAnimPlaying && !PedLogic_DyingOrDead(PED(ped))) {
		Ped_SetLanding(ped);
		return;
	}

	CVector ourPos = POS(ped);
	CVector bitBelow = POS(ped);
	bitBelow.z -= 4.04f;

	if (PVEC(ph->m_vecMoveSpeed).z < 0.0f && !pd->bIsPedDieAnimPlaying) {
		if (!PedLogic_DyingOrDead(PED(ped))) {
			if (ProcessLineOfSight(ourPos, bitBelow, &foundCol, &foundEnt, true, true, false, true, false, false, false, false)) {
				if (POS(ped).z - foundCol.point.z < 1.3f || pd->bIsStanding)
					Ped_SetLanding(ped);
			} else if (pd->m_nPedState != PED_ABSEIL && !RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_FALL)) {
				if (PVEC(ph->m_vecMoveSpeed).z < -0.1f)
					// Use the complete C animation manager at the original call boundary
					AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_FALL, 4.0f);
			}
		}
	}
}

void
Ped_SetLanding(CPed *ped)
{
	CPhysicalData *ph = PHYS(ped);
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (PedLogic_DyingOrDead(PED(ped)))
		return;

	CAnimBlendAssociation *fallAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_FALL);
	CAnimBlendAssociation *landAssoc;

	if (fallAssoc && pd->bIsDrowning)
		return;

	RpAnimBlendClumpSetBlendDeltas(((RpClump*)ed->m_rwObject), ASSOC_PARTIAL, -1000.0f);
	if (fallAssoc || pd->m_nPedType == PEDTYPE_COP && pd->bKnockedUpIntoAir) {
		// Use the complete C animation manager at the original call boundary
		landAssoc = AnimManager_AddAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_GET_UP);	// rouz edit, used ANIM_STD_FALL_COLLAPSE before
		DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_FALL_COLLAPSE, 1.0f);

		if (Ped_IsPlayer((CEntity*)ped))
			Ped_Say((CEntity*)ped, SOUND_PED_LAND);

		if (pd->m_nPedType == PEDTYPE_COP) {
			if (pd->bKnockedUpIntoAir)
				pd->bKnockedUpIntoAir = false;
		}

	} else {
		// Use the complete C animation manager at the original call boundary
		landAssoc = AnimManager_AddAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_FALL_LAND);
		DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_FALL_LAND, 1.0f);
	}

	// Use the complete C association at the original native operation boundary
	AnimAssociation_SetFinishCallback(landAssoc, Ped_PedLandCB, ped);
	pd->bIsInTheAir = false;
	pd->bIsLanding = true;
}

void
Ped_SetGetUp(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (pd->m_nPedState == PED_GETUP && pd->bGetUpAnimStarted)
		return;

	if (!Ped_CanSetPedState((CEntity*)ped))
		return;

	if (pd->m_fHealth >= 1.0f || Ped_IsPedHeadAbovePos(ped, -0.3f)) {
		if (pd->bUpdateAnimHeading) {
			pd->m_fRotationCur = General_LimitRadianAngle(pd->m_fRotationCur);
			pd->m_fRotationCur -= HALFPI;
			pd->bUpdateAnimHeading = false;
		}
		if (pd->m_nPedState != PED_GETUP) {
			Ped_SetStoredState(ped);
			Ped_SetPedState((CEntity*)ped, PED_GETUP);
		}

		CVehicle *collidingVeh = (CVehicle*)pd->m_pCollidingEntity;
		//+ rouz edit (ChatGPT)
		// Query cars around the current position through the C placement interface
		const CVector *placementPos = &POS(ped);
		CVehicle *veh = (CVehicle*)PedPlacement_CFindCar(placementPos->x, placementPos->y, placementPos->z);
		//- rouz edit (ChatGPT)
		if (veh && VEH(veh)->m_vehType != VEHICLE_TYPE_BIKE && veh != (void*)pd->m_attachedTo || // rouz edit (Claude)
			collidingVeh && (ENT(collidingVeh)->m_type == ENTITY_TYPE_VEHICLE) && VEH(collidingVeh)->m_vehType != VEHICLE_TYPE_BIKE
			&& ((uint8)((*Timer_GetFrameCounter()) + ed->m_randomSeed + 5) % 8 ||
				 CollisionModel_ProcessColModels(MAT(ped)->f, EntityColModel(ped), MAT(collidingVeh)->f, EntityColModel(collidingVeh), aTempPedColPts, nil, nil, &Collision_ms_colModelCache) > 0)) {

			pd->bGetUpAnimStarted = false;
			if (Ped_IsPlayer((CEntity*)ped))
				Ped_InflictDamage((CEntity*)ped, nil, WEAPONTYPE_RUNOVERBYCAR, (*Timer_GetTimeStep()), PEDPIECE_TORSO, 0);
			else if((Pad_ArePlayerControlsDisabled((Pad_GetPad(0)))))
				Ped_InflictDamage((CEntity*)ped, nil, WEAPONTYPE_RUNOVERBYCAR, 1000.0f, PEDPIECE_TORSO, 0);
			return;
		}
		pd->bGetUpAnimStarted = true;
		pd->m_pCollidingEntity = nil;
		pd->bKnockedUpIntoAir = false;
		pd->bKnockedOffBike = false;
		CAnimBlendAssociation *animAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_RUNFAST);
		if (animAssoc) {
			if (RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_RUN)) {
				// Use the complete C animation manager at the original call boundary
				AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), pd->m_animGroup, ANIM_STD_RUN, 8.0f);
			} else {
				// Use the complete C animation manager at the original call boundary
				AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), pd->m_animGroup, ANIM_STD_IDLE, 8.0f);
			}
			animAssoc->flags |= ASSOC_DELETEFADEDOUT;
		}

		if (pd->m_nWaitState == WAITSTATE_SUN_BATHE_IDLE) {
			pd->m_headingRate = 0.0f;

			// Seemingly they planned to use different getup anims for different conditions, but sadly in final game all getup anims(GETUP1, GETUP2, GETUP3) are same...
			if (pd->bFleeWhenStanding && pd->m_threatEx)
				// Use the complete C animation manager at the original call boundary
				animAssoc = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_GET_UP, 1000.0f);
			else
				// Use the complete C animation manager at the original call boundary
				animAssoc = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_GET_UP, 1000.0f);

		// Use the complete C animation plugin API with explicit overload and render arguments
		} else if (RpAnimBlendClumpGetFirstAssociationWithMask(((RpClump*)ed->m_rwObject), ASSOC_FRONTAL))
			// Use the complete C animation manager at the original call boundary
			animAssoc = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_GET_UP_FRONT, 1000.0f);
		else
			// Use the complete C animation manager at the original call boundary
			animAssoc = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_GET_UP, 1000.0f);

		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetFinishCallback(animAssoc, Ped_PedGetupCB, ped);
	} else {
		pd->m_fHealth = 0.0f;
		Ped_SetDie(ped, ANIM_STD_NUM, 4.0f, 0.0f);
	}
}

void
Ped_Mug(CPed *ped)
{
	CPedData *pd = PED(ped);
	if (pd->m_pSeekTarget && (ENT(pd->m_pSeekTarget)->m_type == ENTITY_TYPE_PED)) {

		if ((*Timer_GetTimeInMilliseconds()) <= pd->m_attackTimer - 2000) {
			if (VMag(VSub(POS(pd->m_pSeekTarget), POS(ped))) > 3.0f) // rouz edit (Claude)
				pd->m_wepSkills = 50;

			Ped_Say((CEntity*)ped, SOUND_PED_MUGGING);
			Ped_Say((CEntity*)(((CPed*)pd->m_pSeekTarget)), SOUND_PED_ROBBED);
		} else {
			Ped_SetWanderPath(ped, (General_GetRandomNumber() & 7));
			Ped_SetFleeEntity((CEntity*)ped, (CEntity*)pd->m_pSeekTarget, 20000);
		}

	} else {
		Ped_SetIdle((CEntity*)ped);
	}
}

// Unused
void
Ped_SetLookAngle(CPed *ped, float direction)
{
	if (Ped_IsPedInControl((CEntity*)ped)) {
		Ped_SetStoredState(ped);
		Ped_SetPedState((CEntity*)ped, PED_LOOK_HEADING);
		Ped_SetLookFlagAngle(ped, direction, false, false);
	}
}

void
Ped_SetLookEntity(CPed *ped, CEntity *to)
{
	if (Ped_IsPedInControl((CEntity*)ped)) {
		Ped_SetStoredState(ped);
		Ped_SetPedState((CEntity*)ped, PED_LOOK_ENTITY);
		Ped_SetLookFlagEntity(ped, (CEntity*)to, false, false);
	}
}

void
Ped_SetLookTimer(CPed *ped, int time)
{
	// Delegate to the C implementation
	PedLogic_SetLookTimer(PED(ped), (*Timer_GetTimeInMilliseconds()), time);
}

void
Ped_SetAttackTimer(CPed *ped, uint32 time)
{
	// Delegate to the C implementation
	PedLogic_SetAttackTimer(PED(ped), (*Timer_GetTimeInMilliseconds()), time);
}

void
Ped_SetShootTimer(CPed *ped, uint32 time)
{
	// Delegate to the C implementation
	PedLogic_SetShootTimer(PED(ped), (*Timer_GetTimeInMilliseconds()), time);
}

void
Ped_ClearLook(CPed *ped)
{
	Ped_RestorePreviousState(ped);
	Ped_ClearLookFlag(ped);
}

void
Ped_Look(CPed *ped)
{
	Ped_TurnBody(ped);
}

bool
Ped_TurnBody(CPed *ped)
{
	// Delegate to the C implementation
	return PedLogic_TurnBody(PED(ped), POS(ped).x, POS(ped).y);
}

void
Ped_SetSeekPos(CPed *ped, const CVector *pos, float distanceToCountDone)
{
	CPedData *pd = PED(ped);
	if (!Ped_IsPedInControl((CEntity*)ped)
		|| (pd->m_nPedState == PED_SEEK_POS && PVEC(pd->m_vecSeekPos).x == (*pos).x && PVEC(pd->m_vecSeekPos).y == (*pos).y) || pd->m_nPedState == PED_FOLLOW_PATH)
		return;

	if (!WeaponInfo_IsFlagSet(WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType),WEAPONFLAG_CANAIM_WITHARM)) {
		Ped_ClearPointGunAt(ped);
	}

	if (pd->m_nPedState != PED_SEEK_POS)
		Ped_SetStoredState(ped);

	Ped_SetPedState((CEntity*)ped, PED_SEEK_POS);
	pd->m_distanceToCountSeekDone = distanceToCountDone;
	PVEC(pd->m_vecSeekPos) = (*pos);
}
void
Ped_SetSeekEntity(CPed *ped, CEntity *seeking, float distanceToCountDone)
{
	CPedData *pd = PED(ped);
	if (!Ped_IsPedInControl((CEntity*)ped))
		return;

	if (pd->m_nPedState == PED_SEEK_ENTITY && pd->m_pSeekTarget == seeking)
		return;

	if (!seeking || pd->m_nPedState == PED_FOLLOW_PATH)
		return;

	if (pd->m_nPedState != PED_SEEK_ENTITY)
		Ped_SetStoredState(ped);

	Ped_SetPedState((CEntity*)ped, PED_SEEK_ENTITY);
	pd->m_distanceToCountSeekDone = distanceToCountDone;
	pd->m_pSeekTarget = seeking;
	References_RegisterReference((CEntity*)pd->m_pSeekTarget, ((CEntity **) &pd->m_pSeekTarget));
	Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
}

void
Ped_ClearSeek(CPed *ped)
{
	CPedData *pd = PED(ped);
	Ped_SetIdle((CEntity*)ped);
	pd->bRunningToPhone = false;
}

bool
Ped_Seek(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	float distanceToCountItDone = pd->m_distanceToCountSeekDone;
	eMoveState nextMove = PEDMOVE_NONE;

	if (pd->m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER) {

		if (pd->m_nPedState != PED_EXIT_TRAIN && pd->m_nPedState != PED_ENTER_TRAIN && pd->m_nPedState != PED_SEEK_IN_BOAT &&
			pd->m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER && pd->m_objective != OBJECTIVE_SOLICIT_VEHICLE && !pd->bDuckAndCover) {

			if ((!pd->m_pedInObjective || !PED(pd->m_pedInObjective)->bInVehicle)
				&& ((*Timer_GetFrameCounter()) + ed->m_randomSeed + 60) % 32 == 0) {

				CEntity *obstacle = World_TestSphereAgainstWorld(PVEC(pd->m_vecSeekPos), 0.4f, nil,
									false, true, false, false, false, false);

				if (obstacle) {
					if (!(ENT(obstacle)->m_type == ENTITY_TYPE_VEHICLE) || (VEH(((CVehicle*)obstacle))->m_vehType == VEHICLE_TYPE_CAR)) {
						distanceToCountItDone = 2.5f;
					} else {
						VehicleModelInfoC *vehModel = (VehicleModelInfoC *)((CBaseModelInfoData*)ModelRegistry_Get(ENT(obstacle)->m_modelIndex)); // rouz edit (ChatGPT)
						float yLength = ((CColModel*)((CBaseModelInfoData*)(vehModel))->m_colModel)->boundingBox.max.y
										- ((CColModel*)((CBaseModelInfoData*)(vehModel))->m_colModel)->boundingBox.min.y;
						distanceToCountItDone = yLength * 0.55f;
					}
				}
			}
		}
	}

	if (!pd->m_pSeekTarget && pd->m_nPedState == PED_SEEK_ENTITY)
		Ped_ClearSeek(ped);

	if (pd->m_objective == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION && !pd->m_pedInObjective) {
		pd->m_objective = OBJECTIVE_NONE;
		Ped_ClearObjective(ped);
		Ped_SetWanderPath(ped, 0);
		return false;
	}

	float seekPosDist = VMag2D(VSub(PVEC(pd->m_vecSeekPos), POS(ped))); // rouz edit (Claude)
	// Delegate the choice of the first move state to the C implementation
	nextMove = (eMoveState)PedLogic_SeekInitialMove(pd->m_objective, seekPosDist, pd->bIsRunning,
		pd->m_objective == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION ? PED(pd->m_pedInObjective)->m_nMoveState : PEDMOVE_STILL);

	if (pd->m_nPedState == PED_SEEK_ENTITY) {
		if ((ENT(pd->m_pSeekTarget)->m_type == ENTITY_TYPE_PED)) {
			if (PED(((CPed*)pd->m_pSeekTarget))->bInVehicle)
				distanceToCountItDone += 2.0f;
		}
	}

	CVector *nextNode = Ped_SeekFollowingPath(ped);

	if (nextNode || seekPosDist >= distanceToCountItDone) {
		if (pd->bIsRunning && nextMove != PEDMOVE_SPRINT)
			nextMove = PEDMOVE_RUN;

		if ((*Timer_GetTimeInMilliseconds()) <= pd->m_nPedStateTimer) {

			if (pd->m_actionX != 0.0f && pd->m_actionY != 0.0f) {

				pd->m_fRotationDest = General_GetRadianAngleBetweenPoints(
					pd->m_actionX, pd->m_actionY,
					POS(ped).x, POS(ped).y);

				// Delegate the adjustment of the move state for a turn to the C implementation
				nextMove = (eMoveState)PedLogic_SeekTurnAdjustMove(nextMove, pd->m_fRotationDest, pd->m_fRotationCur, seekPosDist, pd->bIsRunning);

				CVector2D moveDist = V2(POS(ped).x - pd->m_actionX, POS(ped).y - pd->m_actionY);
				if (V2Mag(moveDist) < 0.5f) {
					pd->m_nPedStateTimer = 0;
					pd->m_actionX = 0.f;
					pd->m_actionY = 0.f;
				}
			}

		} else {
			if (nextNode) {
				pd->m_fRotationDest = General_GetRadianAngleBetweenPoints(
					nextNode->x, nextNode->y,
					POS(ped).x, POS(ped).y);
			} else {
				pd->m_fRotationDest = General_GetRadianAngleBetweenPoints(
					PVEC(pd->m_vecSeekPos).x, PVEC(pd->m_vecSeekPos).y,
					POS(ped).x, POS(ped).y);
			}

			// Delegate the adjustment of the move state for a turn to the C implementation
			nextMove = (eMoveState)PedLogic_SeekPathTurnAdjustMove(nextMove, pd->m_fRotationDest, pd->m_fRotationCur, seekPosDist);
		}

		// Delegate the decision to take the new move state to the C implementation
		if (PedLogic_SeekMayChangeMoveState(pd->m_nPedState, pd->m_nMoveState, nextMove, pd->m_objective, pd->m_nWaitState == WAITSTATE_FALSE)) {

			Ped_SetMoveState((CEntity*)ped, nextMove);
		}

		Ped_SetMoveAnim((CEntity*)ped);
		return false;
	}

	if ((pd->m_objective != OBJECTIVE_FOLLOW_CHAR_IN_FORMATION || PED(pd->m_pedInObjective)->m_nMoveState == PEDMOVE_STILL) && pd->m_nMoveState != PEDMOVE_STILL) {
		pd->m_nPedStateTimer = 0;
		pd->m_actionX = 0.f;
		pd->m_actionY = 0.f;
	}

	if (pd->m_objective == OBJECTIVE_GOTO_AREA_ON_FOOT || pd->m_objective == OBJECTIVE_RUN_TO_AREA || pd->m_objective == OBJECTIVE_SPRINT_TO_AREA ||
		pd->m_objective == OBJECTIVE_GOTO_AREA_ANY_MEANS || (pd->m_objective == OBJECTIVE_GOTO_ATM_ON_FOOT || pd->m_objective == OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT ||
			pd->m_objective == OBJECTIVE_GOTO_PIZZA_ON_FOOT || pd->m_objective == OBJECTIVE_GOTO_SEAT_ON_FOOT ||
			pd->m_objective == OBJECTIVE_GOTO_SHELTER_ON_FOOT || pd->m_objective == OBJECTIVE_GOTO_BUS_STOP_ON_FOOT)) {

		if (pd->m_pNextPathNode)
			pd->m_pNextPathNode = nil;
		else
			pd->bScriptObjectiveCompleted = true;

		pd->bUsePedNodeSeek = true;
	}

	return true;
}

void
Ped_SetFleeV2(CPed *ped, CVector2D from, int time)
{
	CPedData *pd = PED(ped);
	if ((*Timer_GetTimeInMilliseconds()) < pd->m_nPedStateTimer || !Ped_IsPedInControl((CEntity*)ped) || pd->bKindaStayInSamePlace)
		return;

	if (pd->m_nPedState != PED_FLEE_ENTITY) {
		Ped_SetStoredState(ped);
		Ped_SetPedState((CEntity*)ped, PED_FLEE_POS);
		Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);
		PV2(pd->m_fleeFromPos) = from;
	}

	pd->bUsePedNodeSeek = true;
	pd->m_pNextPathNode = nil;
	pd->m_fleeTimer = (*Timer_GetTimeInMilliseconds()) + time;

	float angleToFace = General_GetRadianAngleBetweenPoints(
		POS(ped).x, POS(ped).y,
		from.x, from.y);

	pd->m_fRotationDest = General_LimitRadianAngle(angleToFace);
	// Delegate to the C implementation
	pd->m_fRotationDest = PedLogic_WrapDestRotation(pd->m_fRotationDest, pd->m_fRotationCur);
}

void
Ped_SetFleeEntity(CEntity *pedEnt, CEntity *fleeFrom, int32 time)
{
	CPed *ped = (CPed*)pedEnt;
	CPedData *pd = PED(ped);
	if (!Ped_IsPedInControl((CEntity*)ped) || pd->bKindaStayInSamePlace || !fleeFrom)
		return;

	Ped_SetStoredState(ped);
	Ped_SetPedState((CEntity*)ped, PED_FLEE_ENTITY);
	pd->bUsePedNodeSeek = true;
	Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);
	pd->m_fleeFrom = fleeFrom;
	References_RegisterReference((CEntity*)pd->m_fleeFrom, ((CEntity **) &pd->m_fleeFrom));

	if (time <= 0)
		pd->m_fleeTimer = 0;
	else
		pd->m_fleeTimer = (*Timer_GetTimeInMilliseconds()) + time;

	float angleToFace = General_GetRadianAngleBetweenPoints(
			POS(ped).x, POS(ped).y,
			POS(fleeFrom).x, POS(fleeFrom).y);

	pd->m_fRotationDest = General_LimitRadianAngle(angleToFace);
	// Delegate to the C implementation
	pd->m_fRotationDest = PedLogic_WrapDestRotation(pd->m_fRotationDest, pd->m_fRotationCur);
}

void
Ped_ClearFlee(CPed *ped)
{
	CPedData *pd = PED(ped);
	Ped_RestorePreviousState(ped);
	pd->bUsePedNodeSeek = false;
	pd->m_chatTimer = 0;
	pd->m_fleeTimer = 0;
}

void
Ped_Flee(CPed *ped)
{
	CPhysicalData *ph = PHYS(ped);
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if ((*Timer_GetTimeInMilliseconds()) > pd->m_fleeTimer && pd->m_fleeTimer) {
		bool mayFinishFleeing = true;
		if (pd->m_nPedState == PED_FLEE_ENTITY) {
			if (V2MagSqr(V2Sub(V2Of(POS(ped)), Ped_ms_vec2DFleePosition)) < sq(30.0f))
				mayFinishFleeing = false;
		}

		if (mayFinishFleeing) {
			pd->bMakeFleeScream = false;
			eMoveState moveState = pd->m_nMoveState;
			Ped_ClearFlee(ped);

			if (pd->m_objective == OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE || pd->m_objective == OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS) {
				pd->bBeingChasedByPolice = false;
				Ped_RestorePreviousObjective(ped);
			}

			if ((pd->m_nPedState == PED_IDLE || pd->m_nPedState == PED_WANDER_PATH) && General_GetRandomNumber() & 1) {
				Ped_SetWaitState((CEntity*)ped, (moveState <= PEDMOVE_WALK ? WAITSTATE_CROSS_ROAD_LOOK : WAITSTATE_FINISH_FLEE), nil);
			}
			return;
		}
		pd->m_fleeTimer = (*Timer_GetTimeInMilliseconds()) + 5000;
	}

	if (pd->bMakeFleeScream && !(((*Timer_GetFrameCounter()) + ed->m_randomSeed) & 7)) {
		Ped_Say((CEntity*)ped, SOUND_PED_FLEE_SPRINT);
		pd->bMakeFleeScream = false;
	}

	if (pd->bUsePedNodeSeek) {
		CPathNodeData *realLastNode = nil;
		uint8 nextDirection = 0;
		uint8 curDirectionShouldBe = 9; // means not defined yet

		if (pd->m_nPedStateTimer < (*Timer_GetTimeInMilliseconds())
			&& pd->m_collidingThingTimer < (*Timer_GetTimeInMilliseconds())) {

			if (pd->m_pNextPathNode && (*Timer_GetTimeInMilliseconds()) > pd->m_chatTimer)  {

				curDirectionShouldBe = General_GetNodeHeadingFromVector(POS(ped).x - Ped_ms_vec2DFleePosition.x, POS(ped).y - Ped_ms_vec2DFleePosition.y);
				if (pd->m_nPathDir < curDirectionShouldBe)
					pd->m_nPathDir += 8;

				int dirDiff = pd->m_nPathDir - curDirectionShouldBe;
				if (dirDiff > 2 && dirDiff < 6) {
					realLastNode = nil;
					pd->m_pLastPathNode = pd->m_pNextPathNode;
					pd->m_pNextPathNode = nil;
				}
			}

			if (pd->m_pNextPathNode) {
				PVEC(pd->m_vecSeekPos) = TakeWidthWander(pd->m_pNextPathNode, ed->m_randomSeed);
				if (pd->m_nMoveState == PEDMOVE_RUN)
					pd->bIsRunning = true;

				eMoveState moveState = pd->m_nMoveState;
				if (Ped_Seek(ped)) {
					realLastNode = (CPathNodeData*)pd->m_pLastPathNode; // rouz edit (Claude)
					pd->m_pLastPathNode = pd->m_pNextPathNode;
					pd->m_pNextPathNode = nil;
				}
				pd->bIsRunning = false;
				Ped_SetMoveState((CEntity*)ped, moveState);
			}
		}

		if (!pd->m_pNextPathNode) {
			if (curDirectionShouldBe == 9) {
				curDirectionShouldBe = General_GetNodeHeadingFromVector(POS(ped).x - Ped_ms_vec2DFleePosition.x, POS(ped).y - Ped_ms_vec2DFleePosition.y);
			}
			PathFind_FindNextNodeWandering(PATH_PED, VTMP(POS(ped)), (CPathNodeData**)&pd->m_pLastPathNode, (CPathNodeData**)&pd->m_pNextPathNode, curDirectionShouldBe, &nextDirection);

			if (curDirectionShouldBe < nextDirection)
				curDirectionShouldBe += 8;

			if (pd->m_pNextPathNode && pd->m_pNextPathNode != (void*)realLastNode && pd->m_pNextPathNode != pd->m_pLastPathNode && curDirectionShouldBe - nextDirection != 4) { // rouz edit (Claude)
				pd->m_nPathDir = nextDirection;
				pd->m_chatTimer = (*Timer_GetTimeInMilliseconds()) + 2000;
			} else {
				pd->bUsePedNodeSeek = false;
				Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);
				Ped_Flee(ped);
			}
		}
		return;
	}

	if ((pd->m_nPedState == PED_FLEE_ENTITY || pd->m_nPedState == PED_ON_FIRE) && pd->m_nPedStateTimer < (*Timer_GetTimeInMilliseconds())) {

		float angleToFleeFromPos = General_GetRadianAngleBetweenPoints(
			POS(ped).x,
			POS(ped).y,
			Ped_ms_vec2DFleePosition.x,
			Ped_ms_vec2DFleePosition.y);

		pd->m_fRotationDest = General_LimitRadianAngle(angleToFleeFromPos);

		// Delegate to the C implementation
		pd->m_fRotationDest = PedLogic_WrapDestRotation(pd->m_fRotationDest, pd->m_fRotationCur);
	}

	if ((*Timer_GetTimeInMilliseconds()) >= pd->m_collidingThingTimer)
		return;

	if (!pd->m_collidingEntityWhileFleeing)
		return;

	// Delegate the blend of the headings to the C implementation
	PedLogic_FleeCollisionHeading(pd->m_collidingThingTimer, (*Timer_GetTimeInMilliseconds()), POS(ped).x, POS(ped).y,
		POS(pd->m_collidingEntityWhileFleeing).x, POS(pd->m_collidingEntityWhileFleeing).y, PVEC(ph->m_vecDamageNormal).x, PVEC(ph->m_vecDamageNormal).y,
		&pd->m_fRotationDest, &pd->m_fRotationCur);

}

// "Wander range" state is unused in game, and you can't use it without SetWanderRange anyway
void
Ped_WanderRange(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	bool arrived = Ped_Seek(ped);
	if (arrived) {
		Ped_Idle(ped);
		if ((ed->m_randomSeed + 3 * (*Timer_GetFrameCounter())) % 1000 > 997) {
			//+ rouz edit (ChatGPT)
			// Read the same sampled coordinates from the C range record
			Range2DPoint newCoords2D = Range2D_GetRandomPointInRange(pd->m_wanderRangeBounds);
			//- rouz edit (ChatGPT)
			Ped_SetSeekPos(ped, VTMP(V3(newCoords2D.x, newCoords2D.y, POS(ped).z)), 2.5f);
		}
	}
}

bool
Ped_SetWanderPath(CPed *ped, float pathStateDest)
{
	CPedData *pd = PED(ped);
	uint8 nextPathState;

	if (Ped_IsPlayer((CEntity*)ped))
		return false;

	if (Ped_IsPedInControl((CEntity*)ped)) {
		if (pd->bKindaStayInSamePlace) {
			Ped_SetIdle((CEntity*)ped);
			return false;
		} else {
			pd->m_nPathDir = pathStateDest;
			if (pathStateDest == 0)
				pathStateDest = General_GetRandomNumberInRangeInt(1, 7);

			PathFind_FindNextNodeWandering(PATH_PED, VTMP(POS(ped)), (CPathNodeData**)&pd->m_pLastPathNode, (CPathNodeData**)&pd->m_pNextPathNode, pd->m_nPathDir, &nextPathState);

			// Circular loop until we find a node for current m_nPathDir
			while (!pd->m_pNextPathNode) {
				pd->m_nPathDir = (pd->m_nPathDir+1) % 8;

				// We're at where we started and couldn't find any node
				if (pd->m_nPathDir == pathStateDest) {
					Ped_ClearAll(ped);
					Ped_SetIdle((CEntity*)ped);
					return false;
				}
				PathFind_FindNextNodeWandering(PATH_PED, VTMP(POS(ped)), (CPathNodeData**)&pd->m_pLastPathNode, (CPathNodeData**)&pd->m_pNextPathNode, pd->m_nPathDir, &nextPathState);
			}

			// We did it, save next path state and return true
			pd->m_nPathDir = nextPathState;
			Ped_SetPedState((CEntity*)ped, PED_WANDER_PATH);
			Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
			pd->bIsRunning = false;
			return true;
		}
	} else {
		pd->m_nPathDir = pathStateDest;
		pd->bStartWanderPathOnFoot = true;
		return false;
	}
}

void
Ped_WanderPath(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (!pd->m_pNextPathNode) {
		printf("THIS SHOULDN@T HAPPEN TOO OFTEN\n");
		Ped_SetIdle((CEntity*)ped);
		return;
	}
	if (pd->m_nWaitState == WAITSTATE_FALSE) {
		if (pd->m_nMoveState == PEDMOVE_STILL || pd->m_nMoveState == PEDMOVE_NONE)
			Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
	}
	PVEC(pd->m_vecSeekPos) = TakeWidthWander(pd->m_pNextPathNode, ed->m_randomSeed);
	PVEC(pd->m_vecSeekPos).z += 1.0f;

	// Only returns true when ped is stuck(not stopped) I think, then we should assign new direction or wait state to him.
	if (!Ped_Seek(ped))
		return;

	CPathNodeData *previousLastNode = (CPathNodeData*)pd->m_pLastPathNode; // rouz edit (Claude)
	uint8 randVal = (ed->m_randomSeed + 3 * (*Timer_GetFrameCounter())) % 100;

	// We don't prefer 180-degree turns in normal situations
	uint8 dirWeWouldntPrefer = PedLogic_OppositePathDir(pd->m_nPathDir);

	CPathNodeData *nodeWeWouldntPrefer = nil;
	uint8 dirToSet = 9; // means undefined
	uint8 dirWeWouldntPrefer2 = 9; // means undefined
	uint8 tryCount = 0;

	// Delegate the random turn of the direction to the C implementation
	pd->m_nPathDir = PedLogic_WanderPathDirAdjust(pd->m_nPathDir, randVal);

	pd->m_pLastPathNode = pd->m_pNextPathNode;
	PathFind_FindNextNodeWandering(PATH_PED, VTMP(POS(ped)), (CPathNodeData**)&pd->m_pLastPathNode, (CPathNodeData**)&pd->m_pNextPathNode, pd->m_nPathDir, &dirToSet);

	if (((PedModelInfoC *)((CBaseModelInfoData*)ModelRegistry_Get(ed->m_modelIndex)))->m_pedStatType == PEDSTAT_SKATER) { // rouz edit (ChatGPT)
		if (pd->m_pNextPathNode) {
			CVector unpacked = VDiv(NodePos((CPathNodeData*)pd->m_pNextPathNode), 8.f); // rouz edit (Claude)
			if (!Population_IsSkateableP(&unpacked))
				pd->m_pNextPathNode = nil;
		}
	}

	// NB: SetWanderPath checks for m_nPathDir == dirToStartWith, this one checks for tryCount > 7
	while (!pd->m_pNextPathNode) {
		tryCount++;
		pd->m_nPathDir = (pd->m_nPathDir + 1) % 8;

		// We're at where we started and couldn't find any node
		if (tryCount > 7) {
			if (!nodeWeWouldntPrefer) {
				Ped_ClearAll(ped);
				Ped_SetIdle((CEntity*)ped);
				// Probably this text carried over here after copy-pasting this loop from early version of SetWanderPath.
				Error("Can't find valid path node, SetWanderPath, Ped.cpp");
				return;
			}
			pd->m_pNextPathNode = (CPathNode*)nodeWeWouldntPrefer; // rouz edit (Claude)
			dirToSet = dirWeWouldntPrefer2;
		} else {
			PathFind_FindNextNodeWandering(PATH_PED, VTMP(POS(ped)), (CPathNodeData**)&pd->m_pLastPathNode, (CPathNodeData**)&pd->m_pNextPathNode, pd->m_nPathDir, &dirToSet);
			if (pd->m_pNextPathNode) {
				if (dirToSet == dirWeWouldntPrefer) {
					nodeWeWouldntPrefer = (CPathNodeData*)pd->m_pNextPathNode; // rouz edit (Claude)
					dirWeWouldntPrefer2 = dirToSet;
					pd->m_pNextPathNode = nil;
				}
			}
			if (((PedModelInfoC *)((CBaseModelInfoData*)ModelRegistry_Get(ed->m_modelIndex)))->m_pedStatType == PEDSTAT_SKATER) { // rouz edit (ChatGPT)
				if (pd->m_pNextPathNode) {
					CVector unpacked = VDiv(NodePos((CPathNodeData*)pd->m_pNextPathNode), 8.f); // rouz edit (Claude)
					if (!Population_IsSkateableP(&unpacked))
						pd->m_pNextPathNode = nil;
				}
			}
		}
	}

	pd->m_nPathDir = dirToSet;
	if (pd->m_pLastPathNode == pd->m_pNextPathNode) {
		pd->m_pNextPathNode = (CPathNode*)previousLastNode; // rouz edit (Claude)
		Ped_SetWaitState((CEntity*)ped, WAITSTATE_DOUBLEBACK, nil);
		Ped_Say((CEntity*)ped, SOUND_PED_WAIT_DOUBLEBACK);
	} else if (PathFind_TestForPedTrafficLight((CPathNodeData*)pd->m_pLastPathNode, (CPathNodeData*)pd->m_pNextPathNode)) { // rouz edit (Claude)
		Ped_SetWaitState((CEntity*)ped, WAITSTATE_TRAFFIC_LIGHTS, nil);
	} else if (PathFind_TestCrossesRoad((CPathNodeData*)pd->m_pLastPathNode, (CPathNodeData*)pd->m_pNextPathNode)) { // rouz edit (Claude)
		Ped_SetWaitState((CEntity*)ped, WAITSTATE_CROSS_ROAD, nil);
	} else if (pd->m_pNextPathNode == (void*)previousLastNode) { // rouz edit (Claude)
		Ped_SetWaitState((CEntity*)ped, WAITSTATE_DOUBLEBACK, nil);
		Ped_Say((CEntity*)ped, SOUND_PED_WAIT_DOUBLEBACK);
	}
}
void
Ped_Avoid(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	CPed *nearestPed;

	if(pd->m_pedStats->m_temper > pd->m_pedStats->m_fear && pd->m_pedStats->m_temper > 50)
		return;

	if ((*Timer_GetTimeInMilliseconds()) > pd->m_nPedStateTimer) {

		if (pd->m_nMoveState != PEDMOVE_NONE && pd->m_nMoveState != PEDMOVE_STILL) {
			nearestPed = pd->m_nearPeds[0];

			if (nearestPed && PED(nearestPed)->m_nPedState != PED_DEAD && nearestPed != (void*)pd->m_pSeekTarget && nearestPed != pd->m_pedInObjective) { // rouz edit (Claude)

				// Check if this ped wants to avoid the nearest one
				if (PedType_GetAvoid(pd->m_nPedType) & PedType_GetFlag(PED(nearestPed)->m_nPedType)) {

					// Further codes checks whether the distance between us and ped will be equal or below 1.0, if we walk up to him by 1.25 meters.
					// If so, we want to avoid it, so we turn our body 45 degree and look to somewhere else.

					// Game converts from radians to degress and back again here, doesn't make much sense
					// Delegate the direction the ped faces to the C implementation
					float facingXY[2];
					PedLogic_FacingDirection(pd->m_fRotationCur, facingXY);
					CVector2D forward = V2(facingXY[0], facingXY[1]);
					V2Normalise(&forward);	// this is kinda pointless

					// Move forward 1.25 meters
					CVector2D testPosition = V2Add(V2Of(POS(ped)), V2Scale(forward, 1.25f)); // rouz edit (Claude)

					// Get distance to ped we want to avoid
					CVector2D distToPed = V2Sub(V2Of(POS(nearestPed)), testPosition); // rouz edit (Claude)

					if (V2Mag(distToPed) <= 1.0f && Ped_OurPedCanSeeThisOne(ped, ((CEntity*)nearestPed), false)) {
						pd->m_nPedStateTimer = (*Timer_GetTimeInMilliseconds())
							+ 500 + (ed->m_randomSeed + 3 * (*Timer_GetFrameCounter()))
							% 1000 / 5;

						pd->m_fRotationDest += DEGTORAD(45.0f);
						if (!pd->bIsLooking) {
							Ped_SetLookFlagEntity(ped, (CEntity*)nearestPed, false, false);
							Ped_SetLookTimer(ped, General_GetRandomNumberInRangeInt(500, 800));
						}
					}
				}
			}
		}
	}
}

CVector*
Ped_SeekFollowingPath(CPed *ped)
{
	CPedData *pd = PED(ped);
	static CVector vecNextPathNode;

	if (pd->m_nCurPathNodeId >= pd->m_nNumPathNodes || pd->m_nNumPathNodes == 0)
		return nil;

	vecNextPathNode = NodePos((CPathNodeData*)pd->m_pathNodesToGo[pd->m_nCurPathNodeId]); // rouz edit (Claude)

	if (VMag2D(VSub(vecNextPathNode, POS(ped))) < pd->m_distanceToCountSeekDone) { // rouz edit (Claude)
		pd->m_nCurPathNodeId++;
		if (pd->m_nCurPathNodeId < pd->m_nNumPathNodes)
			pd->m_pCurPathNode = pd->m_pathNodesToGo[pd->m_nCurPathNodeId];
	}
	if (pd->m_nCurPathNodeId == pd->m_nNumPathNodes)
		return nil;
	else
		return &vecNextPathNode;
}

bool
Ped_SetFollowPath(CPed *ped, CVector dest, float radius, int32 state, CEntity *walkAroundEnt, CEntity *targetEnt, int time)
{
	CPedData *pd = PED(ped);
	if (pd->m_nPedState == PED_FOLLOW_PATH) {
		bool stopFollow = false;
		if (walkAroundEnt && walkAroundEnt != pd->m_followPathWalkAroundEnt || !walkAroundEnt && pd->m_followPathWalkAroundEnt
			|| targetEnt && targetEnt != pd->m_followPathTargetEnt || !targetEnt && pd->m_followPathTargetEnt) {
			stopFollow = true;

		} else if (targetEnt) {
			if (VMagSqr(VSub(POS(targetEnt), PVEC(pd->m_followPathDestPos))) > 1.f) // rouz edit (Claude)
				stopFollow = true;

		} else if (!walkAroundEnt && !targetEnt) {
			if (VMagSqr(VSub(dest, PVEC(pd->m_followPathDestPos))) > 1.f) // rouz edit (Claude)
				stopFollow = true;
		}

		if (!stopFollow)
			return false;
	}
	pd->m_pathNodeTimer = (*Timer_GetTimeInMilliseconds()) + time;
	pd->m_followPathWalkAroundEnt = walkAroundEnt;
	pd->m_followPathTargetEnt = targetEnt;
	pd->m_distanceToCountSeekDone = 0.5f;

	bool weHaveTargetPed = targetEnt && (ENT(targetEnt)->m_type == ENTITY_TYPE_PED);
	bool useDestVec = !weHaveTargetPed;

	if (useDestVec)
		PVEC(pd->m_followPathDestPos) = dest;
	else
		PVEC(pd->m_followPathDestPos) = POS(targetEnt);

	if (targetEnt && pd->m_nPedState == PED_SEEK_POS) {
		PVEC(pd->m_followPathDestPos) = PVEC(pd->m_vecSeekPos);
	}

	pd->m_followPathAbortDist = radius > 0.f ? radius : 20.f;

	bool useGivenPedMove = state == PEDMOVE_RUN || state == PEDMOVE_WALK;
	if (useGivenPedMove)
		pd->m_followPathMoveState = state;
	else
		pd->m_followPathMoveState = PEDMOVE_WALK;

	if (pd->m_followPathWalkAroundEnt)
		return Ped_SetFollowPathDynamic(ped);
	else
		return Ped_SetFollowPathStatic(ped);
}

bool
Ped_SetFollowPathStatic(CPed *ped)
{
	CPedData *pd = PED(ped);
	Ped_ClearFollowPath(ped);
	if (sq(pd->m_followPathAbortDist) > VMagSqr(VSub(POS(ped), PVEC(pd->m_followPathDestPos))) && World_IsWanderPathClearP(&POS(ped), &PVEC(pd->m_followPathDestPos), 0.5f, 4)) { // rouz edit (Claude)

		Ped_RestorePreviousState(ped);
		if (pd->m_objective == OBJECTIVE_NONE) {
			if (pd->m_followPathMoveState == PEDMOVE_RUN)
				Ped_SetObjectiveToPos(ped, OBJECTIVE_RUN_TO_AREA, &PVEC(pd->m_followPathDestPos));
			else
				Ped_SetObjectiveToPos(ped, OBJECTIVE_GOTO_AREA_ON_FOOT, &PVEC(pd->m_followPathDestPos));
		}
		Ped_SetPedState((CEntity*)ped, PED_NONE);
	} else {
		PathFind_DoPathSearch(PATH_PED, &POS(ped), -1, &PVEC(pd->m_followPathDestPos), (CPathNodeData**)pd->m_pathNodesToGo, (&pd->m_nNumPathNodes), ARRAY_SIZE(pd->m_pathNodesToGo), nil, nil, 999999.9f, -1);

		if (pd->m_nNumPathNodes != 0) {
			if (pd->m_nNumPathNodes > 0 && pd->m_pathNodesToGo[0] != pd->m_pCurPathNode) {
				for (int i = 0; i < ARRAY_SIZE(pd->m_pathNodesToGo) - 1; i++) {
					pd->m_pathNodesToGo[i] = pd->m_pathNodesToGo[i+1];
				}
				--pd->m_nNumPathNodes;
			}
			for (int i = 0; i < pd->m_nNumPathNodes; ++i) {
				CVector nodePos = NodePos((CPathNodeData*)pd->m_pathNodesToGo[i]); // rouz edit (Claude)
				if (sq(pd->m_followPathAbortDist) > VMagSqr(VSub(nodePos, PVEC(pd->m_followPathDestPos))) && World_IsWanderPathClearP(&nodePos, &PVEC(pd->m_followPathDestPos), 0.5f, 4)) { // rouz edit (Claude)

					pd->m_nNumPathNodes = i + 1;
					break;
				}
			}

			pd->m_nCurPathNodeId = 0;
			if (pd->m_pCurPathNode) {
				for (int j = 0; j < pd->m_nNumPathNodes; ++j) {
					if (pd->m_pathNodesToGo[j] == pd->m_pCurPathNode) {
						pd->m_nCurPathNodeId = j;
						break;
					}
				}
			}
			pd->m_pCurPathNode = pd->m_pathNodesToGo[pd->m_nCurPathNodeId];
			PedState oldLastState = pd->m_nLastPedState;
			pd->m_nLastPedState = PED_NONE;
			Ped_SetStoredState(ped);
			if (pd->m_nLastPedState == PED_NONE)
				pd->m_nLastPedState = oldLastState;

			Ped_SetPedState((CEntity*)ped, PED_FOLLOW_PATH);
			Ped_SetMoveState((CEntity*)ped, pd->m_followPathMoveState);
		} else {
			Ped_RestorePreviousState(ped);
			if (pd->m_objective == OBJECTIVE_NONE) {
				if (pd->m_followPathMoveState == PEDMOVE_RUN)
					Ped_SetObjectiveToPos(ped, OBJECTIVE_RUN_TO_AREA, &PVEC(pd->m_followPathDestPos));
				else
					Ped_SetObjectiveToPos(ped, OBJECTIVE_GOTO_AREA_ON_FOOT, &PVEC(pd->m_followPathDestPos));
			}
			Ped_SetPedState((CEntity*)ped, PED_NONE);
		}
	}
	return true;
}

bool
Ped_SetFollowPathDynamic(CPed *ped)
{
	CPedData *pd = PED(ped);
	CVector colBoxMin = VAdd(CVOf(EntityColModel(pd->m_followPathWalkAroundEnt)->boundingBox.min), V3(-0.35f, -0.35f, 0.f)); // rouz edit (Claude)
	CVector colBoxMax = VAdd(CVOf(EntityColModel(pd->m_followPathWalkAroundEnt)->boundingBox.max), V3(0.35f, 0.35f, 0.f)); // rouz edit (Claude)

	CVector colCornerOffsets[4]; // BL, BR, TR, TL
	colCornerOffsets[0] = V3(colBoxMin.x, colBoxMin.y, 0.f);
	colCornerOffsets[1] = V3(colBoxMax.x, colBoxMin.y, 0.f);
	colCornerOffsets[2] = V3(colBoxMax.x, colBoxMax.y, 0.f);
	colCornerOffsets[3] = V3(colBoxMin.x, colBoxMax.y, 0.f);

	if ((ENT(pd->m_followPathWalkAroundEnt)->m_type == ENTITY_TYPE_VEHICLE) && Vehicle_IsUpsideDown((CVehicle*)((CVehicle*)pd->m_followPathWalkAroundEnt))) {
		CVector old0 = colCornerOffsets[0];
		colCornerOffsets[0] = colCornerOffsets[1];
		colCornerOffsets[1] = old0;
		CVector old2 = colCornerOffsets[2];
		colCornerOffsets[2] = colCornerOffsets[3];
		colCornerOffsets[3] = old2;
	}

	CVector colCornerPos[4]; // global. again BL, BR, TR, TL
	float dotProdCorrection[4];
	CVector colBoxPlaneNormal[4];

	for (int i=0; i<4; i++) {
		colCornerPos[i] = MMulV(MAT(pd->m_followPathWalkAroundEnt), colCornerOffsets[i]); // rouz edit (Claude)
		colCornerPos[i].z = POS(ped).z;
	}

	// Delegate the planes of the box to the C implementation
	VectorMath3 cornersC[4], normalsC[4];
	for (int i=0; i<4; i++) {
		cornersC[i].x = colCornerPos[i].x;
		cornersC[i].y = colCornerPos[i].y;
		cornersC[i].z = colCornerPos[i].z;
	}
	PedLogic_FollowPathPlanes(cornersC, normalsC, dotProdCorrection);
	for (int i=0; i<4; i++)
		colBoxPlaneNormal[i] = V3(normalsC[i].x, normalsC[i].y, normalsC[i].z);

	CVector startVecCandidate = POS(ped);
	CVector targetVecCandidate = PVEC(pd->m_followPathDestPos);
	CVector dirToGo = VSub(targetVecCandidate, startVecCandidate); // rouz edit (Claude)
	(dirToGo = VNormalise(dirToGo));
	CVector ourPos = startVecCandidate;
	// Delegate the clipping of the line to the C implementation
	VectorMath3 startC = { startVecCandidate.x, startVecCandidate.y, startVecCandidate.z };
	VectorMath3 targetC = { targetVecCandidate.x, targetVecCandidate.y, targetVecCandidate.z };
	VectorMath3 ourPosC = { ourPos.x, ourPos.y, ourPos.z };
	VectorMath3 dirToGoC = { dirToGo.x, dirToGo.y, dirToGo.z };
	bool weReGoingGreat = PedLogic_FollowPathClip(normalsC, dotProdCorrection, &startC, &targetC, ourPosC, dirToGoC);
	startVecCandidate = V3(startC.x, startC.y, startC.z);
	targetVecCandidate = V3(targetC.x, targetC.y, targetC.z);

	if (!weReGoingGreat) {
		CVector avgOfColPoints = VDiv(VAdd(VAdd(VAdd(colCornerPos[0], colCornerPos[1]), colCornerPos[2]), colCornerPos[3]), 4.f); // rouz edit (Claude)
		float radius = 0.0f;

		// Find radius of col box of the entity we follow
		for (int i=0; i<4; i++) {
			float cornerDist = VMagSqr(VSub(colCornerPos[i], avgOfColPoints)); // rouz edit (Claude)

			if (cornerDist > radius)
				radius = cornerDist;
		}
		CColSphere followedEntSphere;
		{
		    // Keep the native center expression alive at the former member-call boundary
		    CVector sphereCenter0=avgOfColPoints;
		    ColSphere_Set(&followedEntSphere,Sqrt(radius) * 1.1f,COLLISION_POINT_REF(sphereCenter0),0,0);
		}
		CVector distToDest = VSub(PVEC(pd->m_followPathDestPos), POS(ped)); // rouz edit (Claude)
		distToDest.z = 0.f;

		if (VMag(distToDest) == 0.0f)
			return false;

		(distToDest = VNormalise(distToDest));

		// Entity we follow doesn't go toward destination anymore, abort the following.
		if (!ColSphere_IntersectRay(&followedEntSphere,COLLISION_POINT_REF(POS(ped)),COLLISION_POINT_REF(distToDest),COLLISION_POINT_OUT(startVecCandidate),COLLISION_POINT_OUT(targetVecCandidate))) {
			pd->m_pathNodeTimer = 0;
			if (pd->m_nPedState == PED_FOLLOW_PATH)
				Ped_RestorePreviousState(ped);

			return false;
		}
	}

	// Delegate the search of the planes the line crosses to the C implementation
	int lastPlaneBehindUs, lastPlaneInFrontOfUs;
	startC = (VectorMath3){ startVecCandidate.x, startVecCandidate.y, startVecCandidate.z }; // rouz edit (Claude)
	targetC = (VectorMath3){ targetVecCandidate.x, targetVecCandidate.y, targetVecCandidate.z }; // rouz edit (Claude)
	PedLogic_FollowPathFindPlanes(normalsC, dotProdCorrection, &startC, &targetC, &lastPlaneBehindUs, &lastPlaneInFrontOfUs);
	startVecCandidate = V3(startC.x, startC.y, startC.z);
	targetVecCandidate = V3(targetC.x, targetC.y, targetC.z);

	CVector destsVariant1[5];
	CVector destsVariant2[5];

	// If not, followed entity diverged from route and we should abort the following.
	if (lastPlaneBehindUs >= 0 && lastPlaneInFrontOfUs >= 0) {

		int planeInFrontCircular = (lastPlaneInFrontOfUs + 4) % -4;
		int planeInFrontCircularMinusOne = (lastPlaneInFrontOfUs + 3) % -4;
		int planeInBehindCircular = (lastPlaneBehindUs + 4) % -4;
		int planeInBehindCircularMinusOne = (lastPlaneBehindUs + 3) % -4;

		destsVariant1[0] = POS(ped);
		destsVariant1[1] = colCornerPos[planeInFrontCircularMinusOne];

		int destsVar1LastNode = 2;
		for(; planeInFrontCircularMinusOne != planeInBehindCircular; destsVar1LastNode++) {
			planeInFrontCircularMinusOne = (planeInFrontCircularMinusOne + 3) % -4;
			destsVariant1[destsVar1LastNode] = colCornerPos[planeInFrontCircularMinusOne];
		}
		destsVariant1[destsVar1LastNode] = PVEC(pd->m_followPathDestPos);

		destsVariant2[0] = POS(ped);
		destsVariant2[1] = colCornerPos[planeInFrontCircular];

		int destsVar2LastNode = 2;
		for (; planeInFrontCircular != planeInBehindCircularMinusOne; destsVar2LastNode++) {
			planeInFrontCircular = (planeInFrontCircular + 5) % -4;
			destsVariant2[destsVar2LastNode] = colCornerPos[planeInFrontCircular];
		}
		destsVariant2[destsVar2LastNode] = PVEC(pd->m_followPathDestPos);
		CEntity *foundEnt1 = nil;
		int dests1isOk = true;
		int nodeToStopDestsVar1 = destsVar1LastNode + 1;
		CVector avgOfColPoints2 = VDiv(VAdd(VAdd(VAdd(colCornerPos[0], colCornerPos[1]), colCornerPos[2]), colCornerPos[3]), 4.f); // rouz edit (Claude)

		CVector prevDestVar1 = destsVariant1[0];

		for (int i = 1; i < destsVar1LastNode + 1; i++) {
			CVector *curDestVar1 = &destsVariant1[i];

			CVector routeNormalHalf = VSub(*curDestVar1, prevDestVar1); // rouz edit (Claude)
			routeNormalHalf.z = 0.f;
			(routeNormalHalf = VNormalise(routeNormalHalf));
			routeNormalHalf = VScale(routeNormalHalf, 0.5f); // rouz edit (Claude)

			float oldX = -routeNormalHalf.x;
			routeNormalHalf.z = 0.0f;
			routeNormalHalf.x = routeNormalHalf.y;
			routeNormalHalf.y = oldX;

			if (VDot(VSub(*curDestVar1, avgOfColPoints2), routeNormalHalf) < 0.0f) // rouz edit (Claude)
				routeNormalHalf = VScale(routeNormalHalf, -1.f); // rouz edit (Claude)

			CColPoint foundCol;
			bool foundObstacle = ProcessLineOfSight(prevDestVar1, *curDestVar1, &foundCol, &foundEnt1, true, true, true, true, false, false, false, false);

			if (!foundObstacle)
				foundObstacle = ProcessLineOfSight(VAdd(prevDestVar1, routeNormalHalf), VAdd(*curDestVar1, routeNormalHalf), &foundCol, &foundEnt1, true, true, true, true, false, false, false, false); // rouz edit (Claude)

			if (foundObstacle) {
				if (foundEnt1 == pd->m_followPathWalkAroundEnt || foundEnt1 == (void*)ped || foundEnt1 == pd->m_pSeekTarget) { // rouz edit (Claude)
					foundEnt1 = nil;

				} else {
					if (!(ENT(foundEnt1)->m_type == ENTITY_TYPE_PED)) {
						dests1isOk = false;
						nodeToStopDestsVar1 = i;
						break;
					}
					if (PED(((CPed*)foundEnt1))->m_nPedState == PED_IDLE) {
						dests1isOk = false;
						nodeToStopDestsVar1 = i;
						break;
					}
					if (VDot(VSub(*curDestVar1, prevDestVar1), FWD(foundEnt1)) < 0.f) { // rouz edit (Claude)
						dests1isOk = false;
						nodeToStopDestsVar1 = i;
						break;
					}
					if (PED(((CPed*)foundEnt1))->m_pedInObjective == ped) {
						dests1isOk = false;
						nodeToStopDestsVar1 = i;
						break;
					}
				}
			}
			prevDestVar1 = *curDestVar1;
		}
		CEntity *foundEnt2 = nil;
		int dests2isOk = true;
		int nodeToStopDestsVar2 = destsVar2LastNode + 1;

		CVector prevDestVar2 = destsVariant2[0];

		for (int i = 1; i < destsVar2LastNode + 1; i++) {
			CVector *curDestVar2 = &destsVariant2[i];

			CVector routeNormalHalf = VSub(*curDestVar2, prevDestVar2); // rouz edit (Claude)
			routeNormalHalf.z = 0.f;
			(routeNormalHalf = VNormalise(routeNormalHalf));
			routeNormalHalf = VScale(routeNormalHalf, 0.5f); // rouz edit (Claude)

			float oldX = -routeNormalHalf.x;
			routeNormalHalf.z = 0.0f;
			routeNormalHalf.x = routeNormalHalf.y;
			routeNormalHalf.y = oldX;

			if (VDot(VSub(*curDestVar2, avgOfColPoints2), routeNormalHalf) < 0.0f) // rouz edit (Claude)
				routeNormalHalf = VScale(routeNormalHalf, -1.f); // rouz edit (Claude)

			CColPoint foundCol;
			bool foundObstacle = ProcessLineOfSight(prevDestVar2, *curDestVar2, &foundCol, &foundEnt2, true, true, true, true, false, false, false, false);

			if (!foundObstacle)
				foundObstacle = ProcessLineOfSight(VAdd(prevDestVar2, routeNormalHalf), VAdd(*curDestVar2, routeNormalHalf), &foundCol, &foundEnt2, true, true, true, true, false, false, false, false); // rouz edit (Claude)

				if (foundObstacle) {
					if (foundEnt2 == pd->m_followPathWalkAroundEnt || foundEnt2 == (void*)ped || foundEnt2 == pd->m_pSeekTarget) { // rouz edit (Claude)
						foundEnt2 = 0;
					} else {
						if (!(ENT(foundEnt2)->m_type == ENTITY_TYPE_PED)) {
							dests2isOk = false;
							nodeToStopDestsVar2 = i;
							break;
						}
						if (PED(((CPed*)foundEnt2))->m_nPedState == PED_IDLE) {
							dests2isOk = false;
							nodeToStopDestsVar2 = i;
							break;
						}
						if (VDot(VSub(*curDestVar2, prevDestVar2), FWD(foundEnt2)) < 0.f) { // rouz edit (Claude)
							dests2isOk = false;
							nodeToStopDestsVar2 = i;
								break;
						}
						if (PED(((CPed*)foundEnt2))->m_pedInObjective == ped) {
							dests2isOk = false;
							nodeToStopDestsVar2 = i;
							break;
						}
					}
				}
				prevDestVar2 = *curDestVar2;
		}

		float destTotalLengthVar1 = 0.0f;
		for(int i=0; i < destsVar1LastNode; i++){
			destTotalLengthVar1 += VMag(VSub(destsVariant1[i + 1], destsVariant1[i])); // rouz edit (Claude)
		}

		float destTotalLengthVar2 = 0.0f;
		for (int i = 0; i < destsVar2LastNode; i++) {
			destTotalLengthVar2 += VMag(VSub(destsVariant2[i + 1], destsVariant2[i])); // rouz edit (Claude)
		}

		// Delegate the choice of the route to the C implementation
		int destVariantToUse = PedLogic_FollowPathPickVariant(dests1isOk != 0, dests2isOk != 0, nodeToStopDestsVar1, nodeToStopDestsVar2, destTotalLengthVar1, destTotalLengthVar2,
			foundEnt1 == foundEnt2, foundEnt1 && foundEnt2 && EntityColModel(foundEnt1)->boundingSphere.radius >= EntityColModel(foundEnt2)->boundingSphere.radius);

		if (destVariantToUse == 1) {
			Ped_ClearFollowPath(ped);
			for (int i = 1; i < destsVar1LastNode; i++) {
				CPathNodeData *nextNode = &pd->m_pathNodeObjPool[pd->m_nNumPathNodes]; // rouz edit (Claude)
				NodeSetPos(nextNode, destsVariant1[i]); // rouz edit (Claude)
				pd->m_pathNodesToGo[pd->m_nNumPathNodes++] = (CPathNode*)nextNode; // rouz edit (Claude)
			}
		} else if (destVariantToUse == 2) {
			Ped_ClearFollowPath(ped);
			for (int i = 1; i < destsVar2LastNode; i++) {
				CPathNodeData *nextNode = &pd->m_pathNodeObjPool[pd->m_nNumPathNodes];
				NodeSetPos(nextNode, destsVariant2[i]); // rouz edit (Claude)
				pd->m_pathNodesToGo[pd->m_nNumPathNodes++] = (CPathNode*)nextNode; // rouz edit (Claude)
			}
		}
		if (pd->m_nNumPathNodes != 0) {
			PedState oldLastState = pd->m_nLastPedState;
			pd->m_nLastPedState = PED_NONE;
			Ped_SetStoredState(ped);
			if (pd->m_nLastPedState == PED_NONE)
				pd->m_nLastPedState = oldLastState;

			Ped_SetPedState((CEntity*)ped, PED_FOLLOW_PATH);
			Ped_SetMoveState((CEntity*)ped, pd->m_followPathMoveState);
			return true;

		} else {
			pd->m_pathNodeTimer = 0;
			if (pd->m_nPedState == PED_FOLLOW_PATH)
				Ped_RestorePreviousState(ped);

			return false;
		}
	} else {
		pd->m_pathNodeTimer = 0;
		if (pd->m_nPedState == PED_FOLLOW_PATH)
			Ped_RestorePreviousState(ped);

		return false;
	}
}

void
Ped_ClearFollowPath(CPed *ped)
{
	// Delegate to the C implementation
	PedLogic_ClearFollowPath(PED(ped));
}

void
Ped_FollowPath(CPed *ped)
{
	CPedData *pd = PED(ped);
	pd->m_pCurPathNode = pd->m_pathNodesToGo[pd->m_nCurPathNodeId];
	if (pd->m_pathNodeTimer > 0 && (*Timer_GetTimeInMilliseconds()) > pd->m_pathNodeTimer) {
		Ped_RestorePreviousState(ped);
		Ped_ClearFollowPath(ped);
		pd->m_pathNodeTimer = 0;
	} else {
		if (pd->m_pathNodesToGo[pd->m_nCurPathNodeId]) {
			PVEC(pd->m_vecSeekPos).x = NodePos((CPathNodeData*)pd->m_pathNodesToGo[pd->m_nCurPathNodeId]).x; // rouz edit (Claude)
			PVEC(pd->m_vecSeekPos).y = NodePos((CPathNodeData*)pd->m_pathNodesToGo[pd->m_nCurPathNodeId]).y; // rouz edit (Claude)
			PVEC(pd->m_vecSeekPos).z = POS(ped).z;

			if (Ped_Seek(ped)) {
				if (pd->m_nCurPathNodeId == pd->m_nNumPathNodes) {
					Ped_RestorePreviousState(ped);
					Ped_ClearFollowPath(ped);
					Ped_SetFollowPath(ped, PVEC(pd->m_followPathDestPos), pd->m_followPathAbortDist, pd->m_followPathMoveState, pd->m_followPathWalkAroundEnt, pd->m_followPathTargetEnt, (pd->m_pathNodeTimer - (*Timer_GetTimeInMilliseconds())));
				}
			}
		} else {
			Ped_RestorePreviousState(ped);
			Ped_ClearFollowPath(ped);
			pd->m_pathNodeTimer = 0;
		}
	}
}

void
Ped_SetEvasiveStep(CPed *ped, CEntity *reason, uint8 animType)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	AnimationId stepAnim;

	if (pd->m_nPedState == PED_STEP_AWAY || !Ped_IsPedInControl((CEntity*)ped) || ((Ped_IsPlayer((CEntity*)ped) || !pd->bRespondsToThreats) && animType == 0))
		return;

	float angleToFace = General_GetRadianAngleBetweenPoints(
		POS(reason).x, POS(reason).y,
		POS(ped).x, POS(ped).y);
	angleToFace = General_LimitRadianAngle(angleToFace);
	pd->m_fRotationCur = General_LimitRadianAngle(pd->m_fRotationCur);
	// Delegate the turn that is needed to the C implementation
	float neededTurn = PedFightLogic_NeededTurn(angleToFace, pd->m_fRotationCur);
	bool vehPressedHorn = false;


	if ((ENT(reason)->m_type == ENTITY_TYPE_VEHICLE) && (VEH(((CVehicle*)reason))->m_vehType == VEHICLE_TYPE_CAR)) {
		CVehicle *veh = (CVehicle*)reason;
		if (VEH(veh)->m_nCarHornTimer != 0) {
			vehPressedHorn = true;
			if (!Ped_IsPlayer((CEntity*)ped))
				animType = 1;
		}
	}

	if (neededTurn <= DEGTORAD(90.0f) || ENT(reason)->m_modelIndex == MI_RCBANDIT || vehPressedHorn || animType != 0) {
		Ped_SetLookFlagEntity(ped, (CEntity*)reason, true, false);
		if ((General_GetRandomNumber() & 1) && ENT(reason)->m_modelIndex != MI_RCBANDIT && animType == 0) {
			stepAnim = ANIM_STD_HAILTAXI;

		} else {
			float dangerDirection = General_GetRadianAngleBetweenPoints(
				PHYS(reason)->m_vecMoveSpeed.x, PHYS(reason)->m_vecMoveSpeed.y, // rouz edit (Claude)
				0.0f, 0.0f);

			// Let's turn our back to the "reason"
			// Delegate the heading away from the vehicle to the C implementation
			angleToFace = PedLogic_EvasiveStepAngle(angleToFace, dangerDirection);

			stepAnim = (AnimationId)PedLogic_EvasiveStepAnim(animType);
		}
		if (!RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), stepAnim)) {
			// Use the complete C animation manager at the original call boundary
			CAnimBlendAssociation *stepAssoc = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, stepAnim, 8.0f);
			stepAssoc->flags &= ~ASSOC_DELETEFADEDOUT;
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetFinishCallback(stepAssoc, Ped_PedEvadeCB, ped);

			if (animType == 0)
				Ped_Say((CEntity*)ped, SOUND_PED_EVADE);

			pd->m_fRotationCur = General_LimitRadianAngle(angleToFace);
			Ped_ClearAimFlag(ped);
			Ped_SetStoredState(ped);
			Ped_SetPedState((CEntity*)ped, PED_STEP_AWAY);
		}
	}
}

void
Ped_SetEvasiveDive(CPed *ped, CEntity *reason, uint8 onlyRandomJump)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (!Ped_IsPedInControl((CEntity*)ped) || !pd->bRespondsToThreats)
		return;

	CAnimBlendAssociation *animAssoc;
	float angleToFace, neededTurn;
	bool handsUp = false;

	angleToFace = pd->m_fRotationCur;
	CVehicle *veh = (CVehicle*) reason;
	if ((ENT(reason)->m_type == ENTITY_TYPE_VEHICLE) && VEH(veh)->m_vehType == VEHICLE_TYPE_CAR && VEH(veh)->m_nCarHornTimer != 0 && !Ped_IsPlayer((CEntity*)ped)) {
		onlyRandomJump = true;
	}

	if (onlyRandomJump) {
		if (reason) {
			// Simple version of my bug fix below. Doesn't calculate "danger zone", selects jump direction randomly.
			// Also doesn't include random hands up, sound etc. Only used on player ped and peds running from gun shots.

			float vehDirection = General_GetRadianAngleBetweenPoints(
				PVEC(PHYS(veh)->m_vecMoveSpeed).x, PVEC(PHYS(veh)->m_vecMoveSpeed).y,
				0.0f, 0.0f);
			angleToFace = (General_GetRandomNumber() & 1) * PI + (-0.5f*PI) + vehDirection;
			angleToFace = General_LimitRadianAngle(angleToFace);
		}
	} else {
		if (Ped_IsPlayer((CEntity*)ped)) {
			PLAYER(((CPlayerPed*)ped))->m_nEvadeAmount = 5;
			PLAYER(((CPlayerPed*)ped))->m_pEvadingFrom = reason;
			References_RegisterReference((CEntity*)reason, ((CEntity**) &PLAYER(((CPlayerPed*)ped))->m_pEvadingFrom));
			return;
		}

		angleToFace = General_GetRadianAngleBetweenPoints(
			POS(reason).x, POS(reason).y,
			POS(ped).x, POS(ped).y);
		angleToFace = General_LimitRadianAngle(angleToFace);
		pd->m_fRotationCur = General_LimitRadianAngle(pd->m_fRotationCur);

		// FIX: Peds no more select dive direction randomly. Taken from SetEvasiveStep, last if statement inverted
#ifdef FIX_BUGS
		float vehDirection = General_GetRadianAngleBetweenPoints(
			PVEC(PHYS(veh)->m_vecMoveSpeed).x, PVEC(PHYS(veh)->m_vecMoveSpeed).y,
			0.0f, 0.0f);

		// Let's turn our back to the "reason"
		// Delegate the heading to dive away with to the C implementation
		angleToFace = PedLogic_EvasiveDiveAngle(angleToFace, vehDirection);
#endif

		neededTurn = PedFightLogic_NeededTurn(angleToFace, pd->m_fRotationCur);

		if (neededTurn <= 0.5f*PI) {
			if (General_GetRandomNumber() & 1)
				handsUp = true;
		} else {
			if (General_GetRandomNumber() & 7)
				return;
		}

		// VC's primitve solution to dive direction problem, see above for better one. This part doesn't exist on III at all
#ifndef FIX_BUGS
		angleToFace += HALFPI;
		if (General_GetRandomNumber() & 1)
			angleToFace -= PI;
#endif
		Ped_Say((CEntity*)ped, SOUND_PED_EVADE);
	}

	if (handsUp || !Ped_IsPlayer((CEntity*)ped) && pd->m_pedStats->m_flags & STAT_NO_DIVE) {
		pd->m_fRotationCur = angleToFace;
		Ped_ClearLookFlag(ped);
		Ped_ClearAimFlag(ped);
		Ped_SetLookFlagEntity(ped, (CEntity*)reason, true, false);
		animAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_HANDSUP);
		if (animAssoc)
			return;

		// Use the complete C animation manager at the original call boundary
		animAssoc = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_HANDSUP, 8.0f);
		animAssoc->flags &= ~ASSOC_DELETEFADEDOUT;
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetFinishCallback(animAssoc, Ped_PedEvadeCB, ped);
		Ped_SetStoredState(ped);
		Ped_SetPedState((CEntity*)ped, PED_STEP_AWAY);
	} else {
		pd->m_fRotationCur = angleToFace;
		Ped_ClearLookFlag(ped);
		Ped_ClearAimFlag(ped);
		Ped_SetStoredState(ped);
		Ped_SetPedState((CEntity*)ped, PED_DIVE_AWAY);
		// Use the complete C animation manager at the original call boundary
		animAssoc = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_EVADE_DIVE, 8.0f);
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetFinishCallback(animAssoc, Ped_PedEvadeCB, ped);
	}

	if ((ENT(reason)->m_type == ENTITY_TYPE_VEHICLE) && pd->m_nPedType == PEDTYPE_COP) {
		if (VEH(veh)->pDriver && Ped_IsPlayer((CEntity*)VEH(veh)->pDriver)) {
			CWanted *wanted = PLAYER(FindPlayerPed())->m_pWanted;
			Wanted_RegisterCrime_Immediately(wanted,CRIME_RECKLESS_DRIVING,(WantedPositionRef){ NULL, &POS(ped) },(uintptr)ped,false);
			Wanted_RegisterCrime_Immediately(wanted,CRIME_SPEEDING,(WantedPositionRef){ NULL, &POS(ped) },(uintptr)ped,false);
		}
	}
}

void
Ped_PedEvadeCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed* ped = (CPed*)arg;

	if (!animAssoc) {
		Ped_ClearLookFlag(ped);
		if (PED(ped)->m_nPedState == PED_DIVE_AWAY || PED(ped)->m_nPedState == PED_STEP_AWAY)
			Ped_RestorePreviousState(ped);

	} else if (animAssoc->animId == ANIM_STD_EVADE_DIVE) {
		PED(ped)->bUpdateAnimHeading = true;
		Ped_ClearLookFlag(ped);
		if (PED(ped)->m_nPedState == PED_DIVE_AWAY) {
			PED(ped)->m_getUpTimer = (*Timer_GetTimeInMilliseconds()) + 1;
			Ped_SetPedState((CEntity*)ped, PED_FALL);
		}
		animAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;

	} else if (animAssoc->flags & ASSOC_FADEOUTWHENDONE) {
		Ped_ClearLookFlag(ped);
		if (PED(ped)->m_nPedState == PED_DIVE_AWAY || PED(ped)->m_nPedState == PED_STEP_AWAY)
			Ped_RestorePreviousState(ped);

	} else if (PED(ped)->m_nPedState != PED_ARRESTED) {
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
		if (animAssoc->blendDelta >= 0.0f)
			animAssoc->blendDelta = -4.0f;

		Ped_ClearLookFlag(ped);
		if (PED(ped)->m_nPedState == PED_DIVE_AWAY || PED(ped)->m_nPedState == PED_STEP_AWAY) {
			Ped_RestorePreviousState(ped);
		}
	}
}

void
Ped_SetDie(CPed *ped, int32 animId, float delta, float speed)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (pd->m_attractor)
		PedAttractorManager_DeRegisterPed(ped, pd->m_attractor);
	CPlayerPed *player = FindPlayerPed();
	if (player == (void*)ped) { // rouz edit (Claude)
		if (!PLAYER(player)->m_bCanBeDamaged)
			return;
	}

	pd->m_threatEntity = nil;
	if (PedLogic_DyingOrDead(PED(ped)))
		return;

	CAnimBlendAssociation *dieAssoc = nil;
	if (pd->m_nPedState == PED_FALL || pd->m_nPedState == PED_GETUP)
		delta *=  0.5f;

	Ped_SetStoredState(ped);
	Ped_ClearAll(ped);
	pd->m_fHealth = 0.0f;
	if (pd->m_nPedState == PED_DRIVING) {
		if (!Ped_IsPlayer((CEntity*)ped) && (!pd->m_pMyVehicle || !(VEH(pd->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BIKE)))
			Entity_FlagToDestroyWhenNextProcessed((CEntity*)ped);
	} else if (pd->bInVehicle) {
		if (pd->m_pVehicleAnim)
			pd->m_pVehicleAnim->blendDelta = -1000.0f;
	} else if (PedLogic_EnteringCar(PED(ped))) {
		Ped_QuitEnteringCar(ped);
	}

	Ped_SetPedState((CEntity*)ped, PED_DIE);
	if (animId == ANIM_STD_NUM) {
		pd->bIsPedDieAnimPlaying = false;
	} else {
		// Use the complete C animation manager at the original call boundary
		dieAssoc = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, animId, delta);
		if (speed > 0.0f)
			dieAssoc->speed = speed;

		dieAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
		// Use the complete C association at the original native operation boundary
		if (AnimAssociation_IsRunning(dieAssoc)) {
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetFinishCallback(dieAssoc, Ped_FinishDieAnimCB, ped);
			pd->bIsPedDieAnimPlaying = true;
		}
	}

	Ped_Say((CEntity*)ped, SOUND_PED_DEATH);
	if (pd->m_nLastPedState == PED_ENTER_CAR || pd->m_nLastPedState == PED_CARJACK)
		Ped_QuitEnteringCar(ped);

	if (!pd->bInVehicle)
		Ped_StopNonPartialAnims(ped);

	pd->m_bloodyFootprintCountOrDeathTime = (*Timer_GetTimeInMilliseconds());
	if (!Game_nastyGame && animId == ANIM_STD_HIT_FLOOR) {
		if (dieAssoc) {
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetCurrentTime(dieAssoc,dieAssoc->hierarchy->totalLength - 0.01f);
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetRun(dieAssoc);
		}
	}
}

void
Ped_FinishDieAnimCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;

	if (PED(ped)->bIsPedDieAnimPlaying)
		PED(ped)->bIsPedDieAnimPlaying = false;
}

void
Ped_SetDead(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (!RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_DROWN))
		ed->bUsesCollision = false;

	pd->m_fHealth = 0.0f;
	if (pd->m_nPedState == PED_DRIVING)
		ed->bIsVisible = false;

	Ped_SetPedState((CEntity*)ped, PED_DEAD);
	pd->m_pVehicleAnim = nil;
	pd->m_pCollidingEntity = nil;

	CWeaponInfo *weapon = WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType);
	Ped_RemoveWeaponModel(ped, weapon->m_nModelId);

	pd->m_currentWeapon = WEAPONTYPE_UNARMED;
	Events_RegisterEntity(EVENT_INJURED_PED, EVENT_ENTITY_PED, (CEntity*)ped, nil, 250);
	if (ped != (void*)(FindPlayerPed())) { // rouz edit (Claude)
		Ped_RemoveWeaponAnims(ped, 0, -1000.0f);
		Ped_CreateDeadPedWeaponPickups(ped);
		Ped_CreateDeadPedMoney(ped);
	}

	pd->m_bloodyFootprintCountOrDeathTime = (*Timer_GetTimeInMilliseconds());
	pd->m_deadBleeding = false;
	pd->bDoBloodyFootprints = false;
	pd->bVehExitWillBeInstant = false;
	Events_RegisterEntity(EVENT_DEAD_PED, EVENT_ENTITY_PED, (CEntity*)ped, nil, 1000);
}

void
Ped_Die(CPed *ped)
{
	// UNUSED: This is a perfectly empty function.
}

void
Ped_SetChat(CPed *ped, CEntity *chatWith, uint32 time)
{
	CPedData *pd = PED(ped);
	if (pd->m_nPedState != PED_CHAT) {
		pd->m_nLastPedState = PED_NONE;
		Ped_SetStoredState(ped);
	}

	Ped_SetPedState((CEntity*)ped, PED_CHAT);
	Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
	pd->m_lookTimer = 0;
	Ped_SetLookFlagEntity(ped, (CEntity*)chatWith, true, false);
	pd->m_chatTimer = (*Timer_GetTimeInMilliseconds()) + time;
	pd->m_lookTimer = (*Timer_GetTimeInMilliseconds()) + 3000;
}

void
Ped_Chat(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	// We're already looking to our partner
	if (pd->bIsLooking && Ped_TurnBody(ped))
		Ped_ClearLookFlag(ped);

	if (!pd->m_pLookTarget || !(ENT(pd->m_pLookTarget)->m_type == ENTITY_TYPE_PED)) {
		Ped_ClearChat(ped);
		return;
	}

	CPed *partner = (CPed*) pd->m_pLookTarget;

	if (PED(partner)->m_nPedState != PED_CHAT) {
		Ped_ClearChat(ped);
		pd->m_chatTimer = (*Timer_GetTimeInMilliseconds()) + 30000;
		if (PED(partner)->m_pedInObjective) {
			if (PED(partner)->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT ||
				PED(partner)->m_objective == OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE)
				Ped_ReactToAttack((CEntity*)ped, (CEntity*)(PED(partner)->m_pedInObjective)); // rouz edit (Claude)
		}
		return;
	}
	if (pd->bIsTalking) {
		if (General_GetRandomNumber() < 512) {
			CAnimBlendAssociation *chatAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_CHAT);
			if (chatAssoc) {
				chatAssoc->blendDelta = -4.0f;
				chatAssoc->flags |= ASSOC_DELETEFADEDOUT;
			}
			pd->bIsTalking = false;
		} else
			Ped_Say((CEntity*)ped, SOUND_PED_CHAT);

	} else {

		// Use the complete C animation plugin API with explicit overload and render arguments
		if (General_GetRandomNumber() < 20 && !RpAnimBlendClumpGetFirstAssociationWithMask(((RpClump*)ed->m_rwObject), ASSOC_IDLE)) {
			// Use the complete C animation manager at the original call boundary
			AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_XPRESS_SCRATCH, 4.0f);
		}
		// Use the complete C animation plugin API with explicit overload and render arguments
		if (!pd->bIsTalking && !RpAnimBlendClumpGetFirstAssociationWithMask(((RpClump*)ed->m_rwObject), ASSOC_IDLE)) {
			// Use the complete C animation manager at the original call boundary
			CAnimBlendAssociation *chatAssoc = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_CHAT, 4.0f);
			float chatTime = General_GetRandomNumberInRangeFloat(0.0f, 3.0f);
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetCurrentTime(chatAssoc,chatTime);

			pd->bIsTalking = true;
			Ped_Say((CEntity*)ped, SOUND_PED_CHAT);
		}
	}
	if (pd->m_chatTimer && (*Timer_GetTimeInMilliseconds()) > pd->m_chatTimer) {
		Ped_ClearChat(ped);
		pd->m_chatTimer = (*Timer_GetTimeInMilliseconds()) + 30000;
	}
}

void
Ped_ClearChat(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	CAnimBlendAssociation *animAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_CHAT);
	if (animAssoc) {
		animAssoc->blendDelta = -8.0f;
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}
	pd->bIsTalking = false;
	Ped_ClearLookFlag(ped);
	Ped_RestorePreviousState(ped);
	if (pd->m_objective == OBJECTIVE_BUY_ICE_CREAM) {
		pd->bBoughtIceCream = true;
		Ped_SetObjective((CPed*)ped, OBJECTIVE_NONE);
		Ped_SetWanderPath(ped, General_GetRandomNumberInRangeInt(0, 8));
	}
}

bool
Ped_FacePhone(CPed *ped)
{
	CPedData *pd = PED(ped);
	// FIX: This function was broken since it's left unused early in development.
#ifdef FIX_BUGS
	float phoneDir = General_GetRadianAngleBetweenPoints(
		gPhoneInfo.m_aPhones[pd->m_phoneId].m_vecPos.x, gPhoneInfo.m_aPhones[pd->m_phoneId].m_vecPos.y,
		POS(ped).x, POS(ped).y);

	Ped_SetLookFlagAngle(ped, phoneDir, false, false);
	bool turnDone = Ped_TurnBody(ped);
	if (turnDone) {
		Ped_SetIdle((CEntity*)ped);
		Ped_ClearLookFlag(ped);
		pd->m_phoneTalkTimer = (*Timer_GetTimeInMilliseconds()) + 10000;
	}
	return turnDone;
#else
	float currentRot = RADTODEG(pd->m_fRotationCur);
	float phoneDir = General_GetRadianAngleBetweenPoints(
		gPhoneInfo.m_aPhones[pd->m_phoneId].m_vecPos.x,
		gPhoneInfo.m_aPhones[pd->m_phoneId].m_vecPos.y,
		POS(ped).x,
		POS(ped).y);

	Ped_SetLookFlagAngle(ped, phoneDir, false, false);
	phoneDir = General_LimitAngle(phoneDir);
	PV2(pd->m_moved) = V2(0.0f, 0.0f);

	if (currentRot - 180.0f > phoneDir)
		phoneDir += 2 * 180.0f;
	else if (180.0f + currentRot < phoneDir)
		phoneDir -= 2 * 180.0f;

	float neededTurn = currentRot - phoneDir;

	if (Abs(neededTurn) <= 0.75f) {
		Ped_SetIdle((CEntity*)ped);
		Ped_ClearLookFlag(ped);
		pd->m_phoneTalkTimer = (*Timer_GetTimeInMilliseconds()) + 10000;
		return true;
	} else {
		pd->m_fRotationCur = DEGTORAD(currentRot - neededTurn * 0.2f);
		return false;
	}
#endif
}

bool
Ped_MakePhonecall(CPed *ped)
{
	CPedData *pd = PED(ped);
	if ((*Timer_GetTimeInMilliseconds()) <= pd->m_phoneTalkTimer)
		return false;

	Ped_SetIdle((CEntity*)ped);
	gPhoneInfo.m_aPhones[pd->m_phoneId].m_nState = PHONE_STATE_FREE;
	pd->m_phoneId = -1;
	return true;
}

void
StartTalkingOnMobileCB(CAnimBlendAssociation *assoc, void *arg)
{
	CPed* ped = (CPed*)arg;
	if (PED(ped)->m_nPedState == PED_ANSWER_MOBILE)
		// Use the complete C animation manager at the original call boundary
		AnimManager_BlendAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_PHONE_TALK, 4.0f);
}

void
FinishTalkingOnMobileCB(CAnimBlendAssociation *assoc, void *arg)
{
	CPed *ped = (CPed*)arg;
	if (PED(ped)->m_storedWeapon != WEAPONTYPE_UNIDENTIFIED) {
		Ped_RemoveWeaponModel(ped, MI_MOBILE);
		Ped_SetCurrentWeaponType(ped, PED(ped)->m_storedWeapon); // rouz edit (Claude): the stored weapon is a type, not a slot
		PED(ped)->m_storedWeapon = WEAPONTYPE_UNIDENTIFIED;
	}
	PED(ped)->m_lookTimer = 0;
}

void
Ped_SetAnswerMobile(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (pd->m_nPedState != PED_ANSWER_MOBILE && !PedLogic_DyingOrDead(PED(ped))) {
		Ped_SetPedState((CEntity*)ped, PED_ANSWER_MOBILE);
#ifdef FIX_BUGS
		Ped_ClearLookFlag(ped);
#endif
		Ped_RemoveWeaponAnims(ped, (PedWeapon(ped)->m_eWeaponType), -4.0f);
		// Use the complete C animation manager at the original call boundary
		CAnimBlendAssociation *assoc = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_PHONE_IN, 4.0f);
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetFinishCallback(assoc, StartTalkingOnMobileCB, ped);
		pd->m_lookTimer = INT32_MAX;
		if (pd->m_storedWeapon == WEAPONTYPE_UNIDENTIFIED)
			pd->m_storedWeapon = PedWeapon(ped)->m_eWeaponType;

#ifdef FIX_BUGS
		Ped_SetCurrentWeaponSlot(ped, 0);
#endif
		Ped_RemoveWeaponModel(ped, -1);
	}
}

void
Ped_ClearAnswerMobile(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (pd->m_nLastPedState == PED_ANSWER_MOBILE)
		pd->m_nLastPedState = PED_NONE;

	if (RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_PHONE_TALK)) {
		// Use the complete C animation manager at the original call boundary
		CAnimBlendAssociation *assoc = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_PHONE_OUT, 8.0f);
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetFinishCallback(assoc, FinishTalkingOnMobileCB, ped);
	} else
		FinishTalkingOnMobileCB(nil, ped);

	if (pd->m_nPedState == PED_ANSWER_MOBILE) {
		pd->m_nPedState = PED_IDLE;
		Ped_RestorePreviousState(ped);
		pd->m_pVehicleAnim = nil;
	}
}

void
Ped_AnswerMobile(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (!Ped_IsPedInControl((CEntity*)ped))
		return;

	CAnimBlendAssociation *phoneInAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_PHONE_IN);
	CAnimBlendAssociation *phoneOutAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_PHONE_OUT);
	CAnimBlendAssociation *phoneTalkAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_PHONE_TALK);
	if (phoneInAssoc || phoneTalkAssoc || phoneOutAssoc) {
		if (phoneInAssoc) {
			if (phoneInAssoc->currentTime >= 0.85f && !pd->m_pWeaponModel) {
				CBaseModelInfoData *phoneModel = ((CBaseModelInfoData*)ModelRegistry_Get(MI_MOBILE)); // rouz edit (ChatGPT)
				pd->m_pWeaponModel = (RpAtomic*)((RwObject *)ModelInfo_CreateInstance((phoneModel)));
				BaseModelInfo_AddRef((CBaseModelInfoData*)phoneModel);
				pd->m_wepModelID = MI_MOBILE;

				// They copied AddWeaponModel and forgot that here
				// bool unused = IsPlayer();
			}
		} else if (phoneOutAssoc) {
			if (phoneOutAssoc->currentTime >= 0.5f && phoneOutAssoc->currentTime - phoneOutAssoc->timeStep < 0.5f) {
				Ped_RemoveWeaponModel(ped, MI_MOBILE);
				Ped_SetCurrentWeaponType(ped, pd->m_storedWeapon); // rouz edit (Claude): the stored weapon is a type, not a slot
				pd->m_storedWeapon = WEAPONTYPE_UNIDENTIFIED;
			}
		}
	} else {
		// Use the complete C animation manager at the original call boundary
		AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_PHONE_TALK, 4.0f);
	}
}

void
Ped_TeleportImpl(CPed *ped, CVector pos)
{
	CPhysicalData *ph = PHYS(ped);
	CPedData *pd = PED(ped);
	World_Remove((CEntity*)ped);
	(POS(ped) = pos);
	pd->bIsStanding = false;
	pd->m_nPedStateTimer = 0;
	pd->m_actionX = 0.0f;
	pd->m_actionY = 0.0f;
	ph->m_pDamageEntity = nil;
	World_Add((CEntity*)ped);
}

void
Ped_SetSeekCar(CPed *ped, CVehicle *car, uint32 doorNode)
{
	CPedData *pd = PED(ped);
	if (pd->m_nPedState == PED_SEEK_CAR)
		return;

	if (!Ped_CanSetPedState((CEntity*)ped) || pd->m_nPedState == PED_DRIVING)
		return;

	Ped_SetStoredState(ped);
	pd->m_pSeekTarget = (CEntity*)car; // rouz edit (Claude)
	References_RegisterReference((CEntity*)pd->m_pSeekTarget, ((CEntity**) &pd->m_pSeekTarget));
	pd->m_carInObjective = car;
	References_RegisterReference((CEntity*)pd->m_carInObjective, ((CEntity**) &pd->m_carInObjective));
	pd->m_pMyVehicle = car;
	References_RegisterReference((CEntity*)pd->m_pMyVehicle, ((CEntity**) &pd->m_pMyVehicle));
	// m_pSeekTarget->RegisterReference((CEntity**) &m_pSeekTarget);
	pd->m_vehDoor = doorNode;
	pd->m_distanceToCountSeekDone = 0.5f;
	Ped_SetPedState((CEntity*)ped, PED_SEEK_CAR);

}

void
Ped_SeekCar(CPed *ped)
{
	CPedData *pd = PED(ped);
	CVehicle *vehToSeek = pd->m_carInObjective;
	CVector dest = V3(0.0f, 0.0f, 0.0f);
	if (!vehToSeek) {
		Ped_RestorePreviousState(ped);
		return;
	}

	if (pd->m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
		if (!(VEH(vehToSeek)->m_vehType == VEHICLE_TYPE_BIKE) && pd->m_vehDoor && pd->m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER) {
			if (Ped_IsRoomToBeCarJacked(ped)) {
				dest = Ped_GetPositionToOpenCarDoorV(vehToSeek, pd->m_vehDoor);
			} else if (pd->m_nPedType == PEDTYPE_COP) {
				dest = Ped_GetPositionToOpenCarDoorV(vehToSeek, CAR_DOOR_RF);
			} else {
				Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
			}
		} else
			Ped_GetNearestDoor(ped, vehToSeek, &dest);
	} else {
		if (pd->m_carJackTimer > (*Timer_GetTimeInMilliseconds())) {
			Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
			return;
		}
		if (ENT(vehToSeek)->m_modelIndex == MI_COACH) {
			Ped_GetNearestDoor(ped, vehToSeek, &dest);
		} else {
			if ((VEH(vehToSeek)->m_vehType == VEHICLE_TYPE_TRAIN)) {
				if (ENT(vehToSeek)->m_status != STATUS_TRAIN_NOT_MOVING) {
					Ped_RestorePreviousObjective(ped);
					Ped_RestorePreviousState(ped);
					return;
				}
				if (!Ped_GetNearestTrainDoor(ped, vehToSeek, &dest)) {
					Ped_RestorePreviousObjective(ped);
					Ped_RestorePreviousState(ped);
					return;
				}
			} else {
				if (!Ped_GetNearestPassengerDoor(ped, vehToSeek, &dest)) {
					if (VEH(vehToSeek)->m_nNumPassengers == VEH(vehToSeek)->m_nNumMaxPassengers) {
						Ped_RestorePreviousObjective(ped);
						Ped_RestorePreviousState(ped);
					} else {
						Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
					}
					pd->bVehEnterDoorIsBlocked = true;
					return;
				}
				pd->bVehEnterDoorIsBlocked = false;
			}
		}
	}

	if (dest.x == 0.0f && dest.y == 0.0f) {
#ifdef FIX_BUGS
		if ((!Ped_IsPlayer((CEntity*)ped) && pd->CharCreatedBy != MISSION_CHAR) || VEH(vehToSeek)->VehicleCreatedBy != MISSION_VEHICLE || VEH(vehToSeek)->pDriver || !Vehicle_CanPedOpenLocks((CVehicle*)vehToSeek, ped)) {
#else
		if ((!Ped_IsPlayer((CEntity*)ped) && pd->CharCreatedBy != MISSION_CHAR) || VEH(vehToSeek)->VehicleCreatedBy != MISSION_VEHICLE || VEH(vehToSeek)->pDriver) {
#endif
			Ped_RestorePreviousState(ped);
			if (Ped_IsPlayer((CEntity*)ped)) {
				Ped_ClearObjective(ped);
			} else if (pd->CharCreatedBy == RANDOM_CHAR) {
				pd->m_carJackTimer = (*Timer_GetTimeInMilliseconds()) + 30000;
			}
			Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
			Camera_ClearPlayerWeaponMode();
			CarCtrl_RemoveFromInterestingVehicleList(vehToSeek);
			return;
		}
		dest = POS(vehToSeek);
		if (pd->bCollidedWithMyVehicle) {
			Ped_WarpPedIntoCar(ped, pd->m_pMyVehicle);
			return;
		}
	}
	bool foundBetterPosToSeek = Ped_PossiblyFindBetterPosToSeekCar(ped, (&dest), vehToSeek);
	PVEC(pd->m_vecSeekPos) = dest;
	float distToDestSqr = VMagSqr(VSub(PVEC(pd->m_vecSeekPos), POS(ped))); // rouz edit (Claude)

	// Delegate the choice of the move state to the C implementation
	int seekMoveState = PedLogic_SeekCarMoveState(pd->bIsRunning, VEH(vehToSeek)->pDriver != nil, distToDestSqr, PVEC(PHYS(vehToSeek)->m_vecMoveSpeed).x, PVEC(PHYS(vehToSeek)->m_vecMoveSpeed).y);
	if (seekMoveState != PEDMOVE_NONE)
		Ped_SetMoveState((CEntity*)ped, (eMoveState)seekMoveState);

	// Delegate the decision that the ped may enter the car to the C implementation
	int canEnter = PedLogic_CanEnterSeekedCar(distToDestSqr, EntityColModel(vehToSeek)->boundingBox.max.x);
	if (canEnter != 2)
		pd->bCanPedEnterSeekedCar = canEnter != 0;

	if (VEH(vehToSeek)->m_nGettingInFlags & GetCarDoorFlag(pd->m_vehDoor))
		pd->bVehEnterDoorIsBlocked = true;
	else
		pd->bVehEnterDoorIsBlocked = false;

	// Arrived to the car
	if (Ped_Seek(ped)) {
		if (!foundBetterPosToSeek) {
			if (1.6f + POS(ped).z > dest.z && POS(ped).z - 0.5f < dest.z) {
#ifdef GTA_TRAIN
				if ((VEH(vehToSeek)->m_vehType == VEHICLE_TYPE_TRAIN)) {
					Ped_SetEnterTrain(ped, vehToSeek, pd->m_vehDoor);
				} else
#endif
				{
					pd->m_fRotationCur = pd->m_fRotationDest;
					if (!pd->bVehEnterDoorIsBlocked) {
						(ENT(vehToSeek)->bIsStatic = false);
						if (pd->m_objective == OBJECTIVE_SOLICIT_VEHICLE) {
							Ped_SetSolicit(ped, 1000);
						} else if (pd->m_objective == OBJECTIVE_BUY_ICE_CREAM) {
							Ped_SetBuyIceCream(ped);
						} else if (VEH(vehToSeek)->m_nNumGettingIn < VEH(vehToSeek)->m_nNumMaxPassengers + 1
							&& Vehicle_CanPedEnterCar((CVehicle*)vehToSeek)) {

							// Delegate the choice of what to do at the door to the C implementation
							switch (PedLogic_SeekCarEnterAction(ENT(vehToSeek)->m_status, (VEH(vehToSeek)->m_vehType == VEHICLE_TYPE_BIKE), VEH(vehToSeek)->bIsBus, pd->m_vehDoor, pd->m_leader && pd->m_leader == VEH(vehToSeek)->pDriver,
								VEH(vehToSeek)->pDriver != nil, VEH(vehToSeek)->pPassengers[0] != nil, VEH(vehToSeek)->pPassengers[1] != nil, VEH(vehToSeek)->pPassengers[2] != nil, Ped_IsPlayer((CEntity*)ped),
								VEH(vehToSeek)->pPassengers[0] && PED(VEH(vehToSeek)->pPassengers[0])->bDontDragMeOutCar, pd->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER)) {
							case PED_SEEKCAR_ENTER:
								Ped_SetEnterCar(ped, vehToSeek, pd->m_vehDoor);
								break;
							case PED_SEEKCAR_CARJACK:
								Ped_SetCarJack(ped, vehToSeek);
								break;
							case PED_SEEKCAR_CARJACK_FLEE_DRIVER:
								Ped_SetCarJack(ped, vehToSeek);
								PED(VEH(vehToSeek)->pDriver)->bFleeAfterExitingCar = true;
								break;
							case PED_SEEKCAR_IDLE:
								Ped_SetIdle((CEntity*)ped);
								break;
							case PED_SEEKCAR_RETURN:
								return;
							default:
								break;
							}
						} else {
							Ped_RestorePreviousState(ped);
						}
					} else {
						Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
					}
				}
			}
		}
	}
}

bool
Ped_CheckForExplosions(CPed *ped, CVector2D *area)
{
	CPedData *pd = PED(ped);
	int event = 0;
	if (Events_FindClosestEvent(EVENT_EXPLOSION,(EventsVector){ POS(ped).x, POS(ped).y, POS(ped).z },&event)) {
		(*area).x = gaEvent[event].posn.x;
		(*area).y = gaEvent[event].posn.y;
		CEntity *actualEntity = nil;

		switch (gaEvent[event].entityType) {
			case EVENT_ENTITY_PED:
				actualEntity = (CEntity*)(Pools_GetPed(gaEvent[event].entityRef)); // rouz edit (Claude)
				break;
			case EVENT_ENTITY_VEHICLE:
				actualEntity = (CEntity*)(Pools_GetVehicle(gaEvent[event].entityRef)); // rouz edit (Claude)
				break;
			case EVENT_ENTITY_OBJECT:
				actualEntity = (CEntity*)(Pools_GetObject(gaEvent[event].entityRef)); // rouz edit (Claude)
				break;
			default:
				break;
		}

		if (actualEntity) {
			pd->m_pEventEntity = actualEntity;
			References_RegisterReference((CEntity*)pd->m_pEventEntity, ((CEntity **) &pd->m_pEventEntity));
			pd->bGonnaInvestigateEvent = true;
		} else
			pd->bGonnaInvestigateEvent = false;

		Events_ClearEvent(event);
		return true;
	} else if (Events_FindClosestEvent(EVENT_FIRE,(EventsVector){ POS(ped).x, POS(ped).y, POS(ped).z },&event)) {
		(*area).x = gaEvent[event].posn.x;
		(*area).y = gaEvent[event].posn.y;
		Events_ClearEvent(event);
		pd->bGonnaInvestigateEvent = false;
		return true;
	}

	pd->bGonnaInvestigateEvent = false;
	return false;
}

CPed *
Ped_CheckForGunShots(CPed *ped)
{
	CPedData *pd = PED(ped);
	int event;
	if (Events_FindClosestEvent(EVENT_GUNSHOT,(EventsVector){ POS(ped).x, POS(ped).y, POS(ped).z },&event)) {
		if (gaEvent[event].entityType == EVENT_ENTITY_PED) {
			// Probably due to we don't want peds to go gunshot area? (same on VC)
			pd->bGonnaInvestigateEvent = false;
			return Pools_GetPed(gaEvent[event].entityRef);
		}
	}
	pd->bGonnaInvestigateEvent = false;
	return nil;
}

CPed *
Ped_CheckForDeadPeds(CPed *ped)
{
	CPedData *pd = PED(ped);
	int event;
	if (Events_FindClosestEvent(EVENT_DEAD_PED,(EventsVector){ POS(ped).x, POS(ped).y, POS(ped).z },&event)) {
		int pedHandle = gaEvent[event].entityRef;
		if (pedHandle && gaEvent[event].entityType == EVENT_ENTITY_PED) {
			pd->bGonnaInvestigateEvent = true;
			return Pools_GetPed(pedHandle);
		}
	}
	pd->bGonnaInvestigateEvent = false;
	return nil;
}



bool
IsPedPointerValid(CPed *pPed)
{
	if (!IsPedPointerValid_NotInWorld(pPed))
		return false;
	if (PED(pPed)->bInVehicle && PED(pPed)->m_pMyVehicle)
		return IsEntityPointerValid((CEntity*)(PED(pPed)->m_pMyVehicle)); // rouz edit (Claude)
	return PHYS(pPed)->m_entryInfoList.first || pPed == (void*)(FindPlayerPed()); // rouz edit (Claude)
}

bool
IsPedPointerValid_NotInWorld(CPed *pPed)
{
	if (!pPed)
		return false;
		// Access raw storage through the C store or pool API
	int index = CPool_GetJustIndex_NoFreeAssert(Pools_GetPedPool(), pPed);
	#ifdef FIX_BUGS
	if (index < 0 || index >= NUMPEDS)
#else
	if (index < 0 || index > NUMPEDS)
#endif
		return false;
	return true;
}

bool
Ped_IsPointerValid(CEntity *pedEnt)
{
	CPed *ped = (CPed*)pedEnt;
	CPhysicalData *ph = PHYS(ped);
		// Access raw storage through the C store or pool API
	int pedIndex = CPool_GetIndex(Pools_GetPedPool(), ped) >> 8;
		if (pedIndex < 0 || pedIndex >= NUMPEDS)
		return false;

	if (ph->m_entryInfoList.first || FindPlayerPed() == (void*)ped) // rouz edit (Claude)
		return true;

	return false;
}

void
Ped_SetPedPositionInCar(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	bool notYet = false;
	if (Replay_IsPlayingBack()) // rouz edit (ChatGPT)
		return;

	if (pd->bChangedSeat) {
		if ((VEH(pd->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BIKE)) {
			if (RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_BIKE_JUMPON_LHS)
				|| RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_BIKE_JUMPON_RHS)
				|| RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_BIKE_KICK)) {
				Ped_LineUpPedWithCar(ped, LINE_UP_TO_CAR_START);
				return;
			}
			pd->bChangedSeat = false;
		} else {
			if (RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_CAR_GET_IN_LHS)
				|| RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_CAR_GET_IN_LO_LHS)
				|| RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_CAR_CLOSE_DOOR_LHS)
				|| RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_CAR_CLOSE_DOOR_LO_LHS)
				|| RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_CAR_SHUFFLE_RHS)
				|| RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_CAR_SHUFFLE_LO_RHS)
				|| RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS)
				|| RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS)
				|| RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_VAN_GET_IN_REAR_LHS)
				|| RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_VAN_GET_IN_REAR_RHS)
				|| RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_COACH_GET_IN_LHS)
				|| RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_COACH_GET_IN_RHS)
				|| RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_CAR_JUMP_IN_LO_LHS)) {
				notYet = true;
			}
		}
		if (notYet) {
			Ped_LineUpPedWithCar(ped, LINE_UP_TO_CAR_START);
			pd->bChangedSeat = false;
			return;
		}
	}
	VehicleModelInfoC *vehModel = (VehicleModelInfoC *)((CBaseModelInfoData*)ModelRegistry_Get(ENT(pd->m_pMyVehicle)->m_modelIndex)); // rouz edit (ChatGPT)
	CMatrix newMat = MatCopy(&(*MAT(pd->m_pMyVehicle)));
	CVector seatPos;
	if (VEH(pd->m_pMyVehicle)->pDriver == ped) {
		seatPos = (((VehicleModelInfoC*)(vehModel))->m_vehicleType == VEHICLE_TYPE_BOAT ? ((VehicleModelInfoC*)(vehModel))->m_positions[BOAT_POS_FRONTSEAT] : ((VehicleModelInfoC*)(vehModel))->m_positions[CAR_POS_FRONTSEAT]);
		if (!(VEH(pd->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BOAT) && !(VEH(pd->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BIKE))
			seatPos.x = -seatPos.x;

	} else if (VEH(pd->m_pMyVehicle)->pPassengers[0] == ped) {
		seatPos = (VEH(pd->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BIKE) ? vehModel->m_positions[CAR_POS_BACKSEAT]: (((VehicleModelInfoC*)(vehModel))->m_vehicleType == VEHICLE_TYPE_BOAT ? ((VehicleModelInfoC*)(vehModel))->m_positions[BOAT_POS_FRONTSEAT] : ((VehicleModelInfoC*)(vehModel))->m_positions[CAR_POS_FRONTSEAT]);

	} else if (VEH(pd->m_pMyVehicle)->pPassengers[1] == ped) {
		seatPos = vehModel->m_positions[CAR_POS_BACKSEAT];
		seatPos.x = -seatPos.x;

	} else {
		if (VEH(pd->m_pMyVehicle)->pPassengers[2] == ped) {
			seatPos = vehModel->m_positions[CAR_POS_BACKSEAT];
		} else {
			seatPos = (((VehicleModelInfoC*)(vehModel))->m_vehicleType == VEHICLE_TYPE_BOAT ? ((VehicleModelInfoC*)(vehModel))->m_positions[BOAT_POS_FRONTSEAT] : ((VehicleModelInfoC*)(vehModel))->m_positions[CAR_POS_FRONTSEAT]);
		}
	}
	if ((VEH(pd->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BIKE)) {
		Bike_CalculateLeanMatrixOf((CVehicle*)((CBike*)pd->m_pMyVehicle));
		Matrix_Assign(&newMat, (CMatrix*)&BIKE(((CBike*)pd->m_pMyVehicle))->m_leanMatrix); // rouz edit (Claude)
	}
	MPOS(newMat) = VAdd(MPOS(newMat), MMul3x3(&newMat, seatPos)); // rouz edit (Claude)
	// Already done below (SetTranslate(0.0f, 0.0f, 0.0f))
	// tempMat.SetUnity();

	// Rear seats on vans don't face to front, so rotate them HALFPI.
	if (VEH(pd->m_pMyVehicle)->bIsVan) {
		CMatrix tempMat = { 0 };
		if (VEH(pd->m_pMyVehicle)->pPassengers[1] == ped) {
			pd->m_fRotationCur = VHeading(FWD(pd->m_pMyVehicle)) - HALFPI;
			MatrixMath_SetTranslate(tempMat.f, 0.0f, 0.0f, 0.0f);
			MatrixMath_RotateZ(tempMat.f, -HALFPI);
			MatTranslate(&tempMat, V3(0.0f, 0.6f, 0.0f));
			MatMulInPlace(&newMat, &tempMat); // rouz edit (Claude)
		} else if (VEH(pd->m_pMyVehicle)->pPassengers[2] == ped) {
			pd->m_fRotationCur = VHeading(FWD(pd->m_pMyVehicle)) + HALFPI;
			MatrixMath_SetTranslate(tempMat.f, 0.0f, 0.0f, 0.0f);
			MatrixMath_RotateZ(tempMat.f, HALFPI);
			MatMulInPlace(&newMat, &tempMat); // rouz edit (Claude)
		} else {
			pd->m_fRotationCur = VHeading(FWD(pd->m_pMyVehicle));
		}
	} else {
		pd->m_fRotationCur = VHeading(FWD(pd->m_pMyVehicle));
	}
	Matrix_Assign(MAT(ped), &newMat); // rouz edit (Claude)
}

void
Ped_LookForSexyPeds(CPed *ped)
{
	CPedData *pd = PED(ped);
	if ((!Ped_IsPedInControl((CEntity*)ped) && pd->m_nPedState != PED_DRIVING)
		|| pd->m_lookTimer >= (*Timer_GetTimeInMilliseconds()) ||
#ifdef FIX_BUGS
	   (pd->m_nPedType != PEDTYPE_CIVMALE) && !(pd->m_nPedType == PEDTYPE_CIVFEMALE || pd->m_nPedType == PEDTYPE_PROSTITUTE) && (pd->m_nPedType != PEDTYPE_CRIMINAL) && !Ped_IsGangMember(ped)
#else
		pd->m_nPedType != PEDTYPE_CIVMALE
#endif
		)
		return;

	for (int i = 0; i < pd->m_numNearPeds; i++) {
		if (Ped_CanSeeEntity((CEntity*)ped, (CEntity*)pd->m_nearPeds[i], CAN_SEE_ENTITY_ANGLE_THRESHOLD)) {
			if (VMag(VSub(POS(ped), POS(pd->m_nearPeds[i]))) < 10.0f) { // rouz edit (Claude)
				CPed *nearPed = pd->m_nearPeds[i];
				if((PED(nearPed)->m_pedStats->m_sexiness > pd->m_pedStats->m_sexiness)
#ifdef FIX_BUGS
				   && (((pd->m_nPedType == PEDTYPE_CIVFEMALE || pd->m_nPedType == PEDTYPE_PROSTITUTE) && !(PED(nearPed)->m_nPedType == PEDTYPE_CIVFEMALE || PED(nearPed)->m_nPedType == PEDTYPE_PROSTITUTE)) || (!(pd->m_nPedType == PEDTYPE_CIVFEMALE || pd->m_nPedType == PEDTYPE_PROSTITUTE) && (PED(nearPed)->m_nPedType == PEDTYPE_CIVFEMALE || PED(nearPed)->m_nPedType == PEDTYPE_PROSTITUTE)))) {
#else
				   && PED(nearPed)->m_nPedType == PEDTYPE_CIVFEMALE) {
#endif

					Ped_SetLookFlagEntity(ped, (CEntity*)nearPed, true, false);
					pd->m_lookTimer = (*Timer_GetTimeInMilliseconds()) + 4000;
#ifdef FIX_BUGS
					Ped_Say((CEntity*)ped, (pd->m_nPedType == PEDTYPE_CIVFEMALE || pd->m_nPedType == PEDTYPE_PROSTITUTE) ? SOUND_PED_CHAT_SEXY_FEMALE : SOUND_PED_CHAT_SEXY_MALE);
#else
					Ped_Say((CEntity*)ped, SOUND_PED_CHAT_SEXY_MALE);
#endif
					return;
				}
			}
		}
	}
	pd->m_lookTimer = (*Timer_GetTimeInMilliseconds()) + 10000;
}

void
Ped_LookForSexyCars(CPed *ped)
{
	CPedData *pd = PED(ped);
	CEntity *vehicles[8];
	CVehicle *veh;
	int foundVehId = 0;
	int bestPriceYet = 0;
	int16 lastVehicle;

	if (!Ped_IsPedInControl((CEntity*)ped) && pd->m_nPedState != PED_DRIVING)
		return;

	if (pd->m_lookTimer < (*Timer_GetTimeInMilliseconds())) {
		World_FindObjectsInRangeP(&POS(ped), 10.0f, true, &lastVehicle, 6, vehicles, false, true, false, false, false);

		for (int vehId = 0; vehId < lastVehicle; vehId++) {
			veh = (CVehicle*)vehicles[vehId];
			if (veh != pd->m_pMyVehicle && bestPriceYet < VEH(veh)->pHandling->nMonetaryValue) {
				foundVehId = vehId;
				bestPriceYet = VEH(veh)->pHandling->nMonetaryValue;
			}
		}
		if (lastVehicle > 0 && bestPriceYet > 40000)
			Ped_SetLookFlagEntity(ped, (CEntity*)vehicles[foundVehId], false, false);

		pd->m_lookTimer = (*Timer_GetTimeInMilliseconds()) + 10000;
	}
}

bool
Ped_LookForInterestingNodes(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	CBaseModelInfoData *model;
	CPtrNode *ptrNode;
	CVector effectDist;
	C2dEffect *effect;
	CMatrix *objMat;

	if (((*Timer_GetFrameCounter()) + (ed->m_randomSeed % 256)) & 7 || (*Timer_GetTimeInMilliseconds()) <= pd->m_chatTimer) {
		return false;
	}
	bool found = false;
	uint8 randVal = General_GetRandomNumber() % 256;

	// Delegate the range of sectors to the C implementation
	int32_t minX, minY, maxX, maxY;
	World_SectorRange(POS(ped).x - CHECK_NEARBY_THINGS_MAX_DIST, POS(ped).y - CHECK_NEARBY_THINGS_MAX_DIST, POS(ped).x + CHECK_NEARBY_THINGS_MAX_DIST, POS(ped).y + CHECK_NEARBY_THINGS_MAX_DIST, &minX, &minY, &maxX, &maxY);

	for (int curY = minY; curY <= maxY && !found; curY++) {
		for (int curX = minX; curX <= maxX && !found; curX++) {
			CSector *sector = World_GetSector(curX, curY);

			for (ptrNode = sector->m_lists[ENTITYLIST_VEHICLES].first; ptrNode && !found; ptrNode = ptrNode->next) {
				CVehicle *veh = (CVehicle*)ptrNode->item;
				model = (CBaseModelInfoData*)(VehModelInfo(veh)); // rouz edit (Claude)
				if ((*ModelRegistry_EffectCount(model)) != 0) { // rouz edit (ChatGPT)
					for (int e = 0; e < (*ModelRegistry_EffectCount(model)); e++) { // rouz edit (ChatGPT)
						effect = ((C2dEffect*)ModelRegistry_GetEffect(model, e)); // rouz edit (ChatGPT)
						if (effect->type == EFFECT_ATTRACTOR && effect->attractor.probability >= randVal) {
							objMat = &(*MAT(veh));
							CVector effectPos = MMulV(MAT(veh), CVOf(effect->pos)); // rouz edit (ChatGPT)
							effectDist = VSub(effectPos, POS(ped)); // rouz edit (Claude)
							if (VMagSqr(effectDist) < sq(8.0f)) {
								found = true;
								break;
							}
						}
					}
				}
			}
			for (ptrNode = sector->m_lists[ENTITYLIST_OBJECTS].first; ptrNode && !found; ptrNode = ptrNode->next) {
				CObject *obj = (CObject*)ptrNode->item;
				model = ((CBaseModelInfoData*)ModelRegistry_Get(ENT(obj)->m_modelIndex)); // rouz edit (ChatGPT)
				if ((*ModelRegistry_EffectCount(model)) != 0) { // rouz edit (ChatGPT)
					for (int e = 0; e < (*ModelRegistry_EffectCount(model)); e++) { // rouz edit (ChatGPT)
						effect = ((C2dEffect*)ModelRegistry_GetEffect(model, e)); // rouz edit (ChatGPT)
						if (effect->type == EFFECT_ATTRACTOR && effect->attractor.probability >= randVal) {
							objMat = &(*MAT(obj));
							CVector effectPos = MMulV(MAT(obj), CVOf(effect->pos)); // rouz edit (ChatGPT)
							effectDist = VSub(effectPos, POS(ped)); // rouz edit (Claude)
							if (VMagSqr(effectDist) < sq(8.0f)) {
								found = true;
								break;
							}
						}
					}
				}
			}
			for (ptrNode = sector->m_lists[ENTITYLIST_BUILDINGS].first; ptrNode && !found; ptrNode = ptrNode->next) {
				CEntity *building = (CEntity*)ptrNode->item; // rouz edit (Claude)
				model = ((CBaseModelInfoData*)ModelRegistry_Get((ENT(building)->m_modelIndex))); // rouz edit (ChatGPT)
				if ((*ModelRegistry_EffectCount(model)) != 0) { // rouz edit (ChatGPT)
					for (int e = 0; e < (*ModelRegistry_EffectCount(model)); e++) { // rouz edit (ChatGPT)
						effect = ((C2dEffect*)ModelRegistry_GetEffect(model, e)); // rouz edit (ChatGPT)
						if (effect->type == EFFECT_ATTRACTOR && effect->attractor.probability >= randVal) {
							objMat = MAT(building); // rouz edit (Claude)
							CVector effectPos = MMulV(MAT(building), CVOf(effect->pos)); // rouz edit (ChatGPT)
							effectDist = VSub(effectPos, POS(ped)); // rouz edit (Claude)
							if (VMagSqr(effectDist) < sq(8.0f)) {
								found = true;
								break;
							}
						}
					}
				}
			}
			for (ptrNode = sector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP].first; ptrNode && !found; ptrNode = ptrNode->next) {
				CEntity *building = (CEntity*)ptrNode->item; // rouz edit (Claude)
				model = ((CBaseModelInfoData*)ModelRegistry_Get((ENT(building)->m_modelIndex))); // rouz edit (ChatGPT)
				if ((*ModelRegistry_EffectCount(model)) != 0) { // rouz edit (ChatGPT)
					for (int e = 0; e < (*ModelRegistry_EffectCount(model)); e++) { // rouz edit (ChatGPT)
						effect = ((C2dEffect*)ModelRegistry_GetEffect(model, e)); // rouz edit (ChatGPT)
						if (effect->type == EFFECT_ATTRACTOR && effect->attractor.probability >= randVal) {
							objMat = MAT(building); // rouz edit (Claude)
							CVector effectPos = MMulV(MAT(building), CVOf(effect->pos)); // rouz edit (ChatGPT)
							effectDist = VSub(effectPos, POS(ped)); // rouz edit (Claude)
							if (VMagSqr(effectDist) < sq(8.0f)) {
								found = true;
								break;
							}
						}
					}
				}
			}
		}
	}

	if (!found)
		return false;

	CVector effectFrontLocal = MMul3x3(&*objMat, CVOf(effect->attractor.dir)); // rouz edit (ChatGPT)
	float angleToFace = General_GetRadianAngleBetweenPoints(effectFrontLocal.x, effectFrontLocal.y, 0.0f, 0.0f);
	randVal = General_GetRandomNumber() % 256;
	if (randVal <= ed->m_randomSeed % 256) {
		pd->m_chatTimer = (*Timer_GetTimeInMilliseconds()) + 2000;
		Ped_SetLookFlagAngle(ped, angleToFace, true, false);
		Ped_SetLookTimer(ped, 1000);
		return false;
	}

	CVector2D effectPos = V2Of(MMulV(objMat, CVOf(effect->pos))); // rouz edit (ChatGPT)
	switch (effect->attractor.type) {
		case ATTRACTORTYPE_ICECREAM:
			Ped_SetInvestigateEvent(ped, EVENT_ICECREAM, effectPos.x, effectPos.y, 0.1f, 15000, angleToFace);
			break;
		case ATTRACTORTYPE_STARE:
			Ped_SetInvestigateEvent(ped, EVENT_SHOPSTALL, effectPos.x, effectPos.y, 1.0f, General_GetRandomNumberInRangeInt(8000, 10 * effect->attractor.probability + 8500), angleToFace);
			break;
		default:
			return true;
	}
	return true;
}

void
PlayRandomAnimationsFromAnimBlock(CPed *ped, AssocGroupId animGroup, uint32 first, uint32 amount)
{
	if (!Ped_IsPedInControl((CEntity*)ped))
		return;

	// Use the complete C animation manager at the original call boundary
	const char *groupName = AnimManager_GetAnimGroupName(animGroup);
	// Use the complete C animation manager at the original call boundary
	CAnimBlock *animBlock = AnimManager_GetAnimationBlockByName(groupName);
	CAnimBlendAssociation *assoc;
	for (assoc = RpAnimBlendClumpGetFirstAssociation(((RpClump*)ENT(ped)->m_rwObject)); assoc; assoc = RpAnimBlendGetNextAssociation(assoc)) {
		int first = animBlock->firstIndex;
		// Use the complete C animation manager at the original call boundary
		int index = assoc->hierarchy - AnimManager_GetAnimationById(0);
		if (index >= first && index < first + animBlock->numAnims) {
			break;
		}
	}

	if ((*Timer_GetTimeInMilliseconds()) > PED(ped)->m_nWaitTimer && assoc)
		assoc->flags &= ~ASSOC_REPEAT;

	if (!assoc || assoc->blendDelta < 0.0f) {
		int selectedAnimOffset;
		do
			selectedAnimOffset = General_GetRandomNumberInRangeInt(0, amount);
		while (assoc && first + selectedAnimOffset == assoc->animId);

		// Use the complete C animation manager at the original call boundary
		assoc = AnimManager_BlendAnimation(((RpClump*)ENT(ped)->m_rwObject), animGroup, (AnimationId)(first + selectedAnimOffset), 3.0f);

		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetFinishCallback(assoc,Ped_FinishedWaitCB, ped);
		if (assoc->flags & ASSOC_REPEAT)
			PED(ped)->m_nWaitTimer = (*Timer_GetTimeInMilliseconds()) + General_GetRandomNumberInRangeInt(3000, 8000);
		else
			PED(ped)->m_nWaitTimer = (*Timer_GetTimeInMilliseconds()) + 8000;
	}
}

void
Ped_ClearWaitState(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	CAnimBlendAssociation *assoc;
	switch (pd->m_nWaitState) {
		case WAITSTATE_PLAYANIM_CHAT:
		case WAITSTATE_SIT_DOWN:
		case WAITSTATE_SIT_DOWN_RVRS:
		case WAITSTATE_SIT_UP:
		case WAITSTATE_SIT_IDLE:
		case WAITSTATE_USE_ATM:
			if ((*Timer_GetTimeInMilliseconds()) <= pd->m_nWaitTimer) {
				if (pd->m_nWaitState == WAITSTATE_USE_ATM) {
					assoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_ATM);
					if (assoc)
						assoc->blendDelta = -8.0f;
					if (pd->m_attractor)
						PedAttractorManager_DeRegisterPed(ped, pd->m_attractor);

				} else if (pd->m_nWaitState == WAITSTATE_PLAYANIM_CHAT) {
					assoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_CHAT);
					if (assoc)
						assoc->blendDelta = -8.0f;
					if (pd->m_attractor)
						PedAttractorManager_DeRegisterPed(ped, pd->m_attractor);

				} else if (pd->m_nWaitState == WAITSTATE_SIT_DOWN || pd->m_nWaitState == WAITSTATE_SIT_DOWN_RVRS || pd->m_nWaitState == WAITSTATE_SIT_IDLE || pd->m_nWaitState == WAITSTATE_SIT_UP) {
					switch (pd->m_nWaitState) {
						case WAITSTATE_SIT_DOWN:
							assoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_SEAT_DOWN);
							if (assoc)
								assoc->blendDelta = -8.0f;
							break;
						case WAITSTATE_SIT_IDLE:
							assoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_SEAT_IDLE);
							if (assoc)
								assoc->blendDelta = -8.0f;
							break;
						case WAITSTATE_SIT_UP:
							assoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_SEAT_UP);
							if (assoc)
								assoc->blendDelta = -8.0f;
							break;
						default:
							break;
					}
					if (pd->m_attractor)
						PedAttractorManager_DeRegisterPed(ped, pd->m_attractor);
				}
			}
			break;
		case WAITSTATE_RIOT:
		{
			// Use the complete C animation manager at the original call boundary
			CAnimBlock* riotAnimBlock = AnimManager_GetAnimationBlockByName("riot");

			for (assoc = RpAnimBlendClumpGetFirstAssociation(((RpClump*)ed->m_rwObject)); assoc; assoc = RpAnimBlendGetNextAssociation(assoc)) {
				int first = riotAnimBlock->firstIndex;
				// Use the complete C animation manager at the original call boundary
				int index = assoc->hierarchy - AnimManager_GetAnimationById(0);
				if (index >= first && index < first + riotAnimBlock->numAnims) {
					assoc->blendDelta = -1000.0f;
				}
			}
			break;
		}
		case WAITSTATE_FAST_FALL:
			if (RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_HIGHIMPACT_FRONT))
				Ped_SetGetUp(ped);

			break;
		case WAITSTATE_BOMBER:
			assoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_DETONATE);
			if (assoc)
				assoc->blendDelta = -8.0f;
			break;
		case WAITSTATE_STRIPPER:
		{
			// Use the complete C animation manager at the original call boundary
			CAnimBlock* stripAnimBlock = AnimManager_GetAnimationBlockByName("strip");

			for (assoc = RpAnimBlendClumpGetFirstAssociation(((RpClump*)ed->m_rwObject)); assoc; assoc = RpAnimBlendGetNextAssociation(assoc)) {
				int first = stripAnimBlock->firstIndex;
				// Use the complete C animation manager at the original call boundary
				int index = assoc->hierarchy - AnimManager_GetAnimationById(0);
				if (index >= first && index < first + stripAnimBlock->numAnims) {
					assoc->blendDelta = -1000.0f;
				}
			}
			break;
		}
		case WAITSTATE_LANCESITTING:
			assoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_SUNBATHE_IDLE);
			if (assoc)
				assoc->blendDelta = -8.0f;
			break;
		case WAITSTATE_PLAYANIM_HANDSUP_SIMPLE:
			assoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_HANDSUP);
			if (assoc)
				assoc->blendDelta = -8.0f;
			break;
		default:
			break;
	}
	pd->m_nWaitState = WAITSTATE_FALSE;
}

void
Ped_SetWaitState(CEntity *pedEnt, int32 state, void *time)
{
	CPed *ped = (CPed*)pedEnt;
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	CAnimBlendAssociation *animAssoc;

	if (!Ped_IsPedInControl((CEntity*)ped))
		return;

	if (pd->m_nWaitState == WAITSTATE_RIOT && state != WAITSTATE_FALSE)
		return;

	if (state != pd->m_nWaitState)
		Ped_FinishedWaitCB(nil, ped);

	PedWaitStateEffects fx;
	if (state == WAITSTATE_FAST_FALL) {
		Ped_SetFall((CPed*)ped, -1, ANIM_STD_HIGHIMPACT_FRONT, true);
	} else if (state == WAITSTATE_GROUND_ATTACK) {
		CWeaponInfo* currentWeapon = WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType);
		if (currentWeapon) {
			if (GetFireAnimGround(currentWeapon, false)) {
				if (!RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), GetFireAnimGround(currentWeapon, false))) {
					// Delegate the duration of the wait to the C implementation
					pd->m_nWaitTimer = (*Timer_GetTimeInMilliseconds()) + PedLogic_WaitStateTimerMs(state, time != nil, time ? *(int*)time : 0);
					// Use the complete C animation manager at the original call boundary
					CAnimBlendAssociation* newAnim = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject),
						currentWeapon->m_AnimToPlay, GetFireAnimGround(currentWeapon, false), 8.0f);
					// Use the complete C association at the original native operation boundary
					AnimAssociation_SetDeleteCallback(newAnim, Ped_FinishedWaitCB, ped);
				}
			}
		}
	} else if (!PedLogic_WaitStateEffects(state, &fx)) {
		Ped_ClearWaitState(ped);
		Ped_RestoreHeadingRate(ped);
		return;
	} else {
		// Apply the effects of the wait state that the C implementation chose
		if (fx.moveStill)
			Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
		if (fx.moveAnim)
			Ped_SetMoveAnim((CEntity*)ped);
		if (fx.headingRate >= 0.0f)
			pd->m_headingRate = fx.headingRate;
		if (fx.hasTimer)
			pd->m_nWaitTimer = (*Timer_GetTimeInMilliseconds()) + PedLogic_WaitStateTimerMs(state, time != nil, time ? *(int*)time : 0);
		if (fx.animGroup >= 0) {
			// Use the complete C animation manager at the original call boundary
			animAssoc = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), (AssocGroupId)fx.animGroup, (AnimationId)fx.anim, fx.blendRate);
			if (fx.flagsMode == PEDWAIT_FLAGS_DELETE_AND_FADE_OUT) {
				animAssoc->flags |= ASSOC_DELETEFADEDOUT;
				animAssoc->flags |= ASSOC_FADEOUTWHENDONE;
			} else if (fx.flagsMode == PEDWAIT_FLAGS_DELETE_NO_FADE_OUT) {
				animAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
				animAssoc->flags |= ASSOC_DELETEFADEDOUT;
			}
			// Use the complete C association at the original native operation boundary
			switch (fx.callback) {
			case PEDWAIT_CB_FINISH_FINISHED:
				AnimAssociation_SetFinishCallback(animAssoc, Ped_FinishedWaitCB, ped);
				break;
			case PEDWAIT_CB_DELETE_FINISHED:
				AnimAssociation_SetDeleteCallback(animAssoc, Ped_FinishedWaitCB, ped);
				break;
#ifdef FIX_BUGS
			case PEDWAIT_CB_FINISH_RESTORE_HEADING:
				AnimAssociation_SetFinishCallback(animAssoc, Ped_RestoreHeadingRateCB, ped);
				break;
#endif
			case PEDWAIT_CB_DELETE_SUNBATHE:
				AnimAssociation_SetDeleteCallback(animAssoc, Ped_DeleteSunbatheIdleAnimCB, ped);
				break;
			default:
				break;
			}
		}
		// Random char as passenger? Cop, medic etc.?
		if (fx.carJackCheck && pd->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER && pd->CharCreatedBy == RANDOM_CHAR && pd->m_nPedState == PED_SEEK_CAR) {
			Ped_ClearObjective(ped);
			Ped_RestorePreviousState(ped);
			pd->m_carJackTimer = (*Timer_GetTimeInMilliseconds()) + 30000;
		}
	}
	pd->m_nWaitState = state;
}

void
Ped_Wait(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	AnimationId mustHaveAnim = ANIM_STD_NUM;
	CAnimBlendAssociation *animAssoc;
	CPed *pedWeLook;

	if (PedLogic_DyingOrDead(PED(ped))) {
		Ped_ClearWaitState(ped);
		Ped_RestoreHeadingRate(ped);
		return;
	}

	switch (pd->m_nWaitState) {

		case WAITSTATE_TRAFFIC_LIGHTS:
			if ((*Timer_GetTimeInMilliseconds()) > pd->m_nWaitTimer) {
				if (TrafficLights_LightForPeds() == PED_LIGHTS_WALK) {
					Ped_ClearWaitState(ped);
					Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
				}
			}
			break;

		case WAITSTATE_CROSS_ROAD:
			if ((*Timer_GetTimeInMilliseconds()) > pd->m_nWaitTimer) {
				if (General_GetRandomNumber() & 1 || !pd->m_nWaitTimer)
					Ped_ClearWaitState(ped);
				else
					Ped_SetWaitState((CEntity*)ped, WAITSTATE_CROSS_ROAD_LOOK, nil);

				animAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_IDLE_HBHB);
				if (animAssoc) {
					animAssoc->blendDelta = -8.0f;
					animAssoc->flags |= ASSOC_DELETEFADEDOUT;
				}
			}
			break;

		case WAITSTATE_CROSS_ROAD_LOOK:
			if ((*Timer_GetTimeInMilliseconds()) > pd->m_nWaitTimer) {
				Ped_ClearWaitState(ped);
				animAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_ROADCROSS);
				if (animAssoc) {
					animAssoc->blendDelta = -8.0f;
					animAssoc->flags |= ASSOC_DELETEFADEDOUT;
				}
			}
			break;

		case WAITSTATE_DOUBLEBACK:
			if ((*Timer_GetTimeInMilliseconds()) <= pd->m_nWaitTimer) {
				uint32 timeLeft = pd->m_nWaitTimer - (*Timer_GetTimeInMilliseconds());
				if (PedLogic_DoubleBackScratch(timeLeft)) {
					pd->m_nWaitTimer -= 500;
					// Use the complete C animation manager at the original call boundary
					AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_XPRESS_SCRATCH, 4.0f);
				}
			} else {
				Ped_ClearWaitState(ped);
				Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
			}
			break;

		case WAITSTATE_HITWALL:
			if ((*Timer_GetTimeInMilliseconds()) <= pd->m_nWaitTimer) {
				if (pd->m_collidingThingTimer > (*Timer_GetTimeInMilliseconds())) {
					pd->m_collidingThingTimer = (*Timer_GetTimeInMilliseconds()) + 2500;
				}
			} else {
				Ped_ClearWaitState(ped);
			}
			break;

		case WAITSTATE_TURN180:
			if ((*Timer_GetTimeInMilliseconds()) > pd->m_nWaitTimer) {
				Ped_ClearWaitState(ped);
				pd->m_fRotationCur = pd->m_fRotationCur + PI;
				if (pd->m_nPedState == PED_INVESTIGATE)
					Ped_ClearInvestigateEvent(ped);
			}

			if (pd->m_collidingThingTimer > (*Timer_GetTimeInMilliseconds())) {
				pd->m_collidingThingTimer = (*Timer_GetTimeInMilliseconds()) + 2500;
			}
			break;

		case WAITSTATE_SURPRISE:
			if ((*Timer_GetTimeInMilliseconds()) > pd->m_nWaitTimer) {
				if (RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_HIT_WALL)) {
					// Use the complete C animation manager at the original call boundary
					animAssoc = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_XPRESS_SCRATCH, 4.0f);
					// Use the complete C association at the original native operation boundary
					AnimAssociation_SetFinishCallback(animAssoc, Ped_FinishedWaitCB, ped);
					pd->m_nWaitTimer = (*Timer_GetTimeInMilliseconds()) + 5000;
				} else {
					Ped_ClearWaitState(ped);
				}
			}
			break;

		case WAITSTATE_STUCK:
			if ((*Timer_GetTimeInMilliseconds()) <= pd->m_nWaitTimer)
				break;

			animAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_IDLE_TIRED);

			if (!animAssoc)
				animAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_TURN180);
			if (!animAssoc)
				animAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_XPRESS_SCRATCH);
			if (!animAssoc)
				animAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_ROADCROSS);

			if (animAssoc) {
				// Use the complete C association at the original native operation boundary
				if (AnimAssociation_IsPartial(animAssoc)) {
					animAssoc->blendDelta = -8.0f;
					animAssoc->flags |= ASSOC_DELETEFADEDOUT;
				} else {
					animAssoc->flags |= ASSOC_DELETEFADEDOUT;
					// Use the complete C animation manager at the original call boundary
					AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), pd->m_animGroup, ANIM_STD_IDLE, 4.0f);
				}

				if (animAssoc->animId == ANIM_STD_TURN180) {
					pd->m_fRotationCur = General_LimitRadianAngle(PI + pd->m_fRotationCur);
					Ped_ClearWaitState(ped);
					Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
					pd->m_nStoredMoveState = PEDMOVE_NONE;
					pd->m_panicCounter = 0;
					return;
				}
			}

			AnimationId animToPlay;

			// The animation of the stuck ped is chosen in C from a random number
			animToPlay = (AnimationId)PedLogic_StuckWaitAnim(General_GetRandomNumber());

			// Use the complete C animation manager at the original call boundary
			animAssoc = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, animToPlay, 4.0f);

			if (animToPlay == ANIM_STD_TURN180)
				// Use the complete C association at the original native operation boundary
				AnimAssociation_SetFinishCallback(animAssoc, Ped_FinishedWaitCB, ped);

			pd->m_nWaitTimer = (*Timer_GetTimeInMilliseconds()) + General_GetRandomNumberInRangeInt(1500, 5000);
			break;

		case WAITSTATE_LOOK_ABOUT:
			if ((*Timer_GetTimeInMilliseconds()) > pd->m_nWaitTimer) {
				Ped_ClearWaitState(ped);
				animAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_IDLE_HBHB);
				if (animAssoc) {
					animAssoc->blendDelta = -8.0f;
					animAssoc->flags |= ASSOC_DELETEFADEDOUT;
				}
			}
			break;

		case WAITSTATE_PLAYANIM_HANDSUP:
		case WAITSTATE_PLAYANIM_HANDSCOWER:
			mustHaveAnim = (AnimationId)PedLogic_WaitStateMustHaveAnim(pd->m_nWaitState);

			animAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), mustHaveAnim);
			pedWeLook = (CPed*) pd->m_pLookTarget;

			// Delegate the condition for keeping the hands up to the C implementation
			if (PedLogic_HandsUpKeepsWaiting(!pd->m_pLookTarget || !(ENT(pd->m_pLookTarget)->m_type == ENTITY_TYPE_PED), pd->m_pLookTarget && (ENT(pd->m_pLookTarget)->m_type == ENTITY_TYPE_PED) && PED(pedWeLook)->m_pPointGunAt,
				pd->m_nPedState == PED_FLEE_ENTITY || pd->m_nPedState == PED_ATTACK, (*Timer_GetTimeInMilliseconds()) <= pd->m_nWaitTimer, animAssoc != nil)) {

				if (pedWeLook)
					Ped_TurnBody(ped);
			} else {
				Ped_ClearWaitState(ped);
				pd->m_nWaitTimer = 0;
				// Delegate the choice of the reaction to the C implementation
				bool lookIsPed = pd->m_pLookTarget && (ENT(pd->m_pLookTarget)->m_type == ENTITY_TYPE_PED);
				switch (PedLogic_HandsUpReaction(lookIsPed, pd->m_nPedState == PED_FLEE_ENTITY || pd->m_nPedState == PED_ATTACK, pd->bCrouchWhenScared,
					lookIsPed && pd->m_pedStats->m_fear <= 100 - PED(pedWeLook)->m_pedStats->m_temper, Weapon_IsTypeMelee(PedWeapon(ped)), (pd->m_pedStats->m_flags & STAT_GUN_PANIC) != 0)) {
				case HANDSUP_REACT_CROUCH:
					if (pd->bIsDucking) {
						Ped_ClearDuckEx(ped, false);
						Ped_SetDuck(ped, 10000, true);
					}
					break;
				case HANDSUP_REACT_MELEE_PANIC:
					Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, pd->m_pLookTarget);
					if (pd->m_nPedState == PED_FLEE_ENTITY || pd->m_nPedState == PED_FLEE_POS) {

						pd->bUsePedNodeSeek = true;
						pd->m_pNextPathNode = nil;
					}
					if (pd->m_nMoveState != PEDMOVE_RUN)
						Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);

					if (pd->m_nPedType != PEDTYPE_COP) {
						Ped_ProcessObjective(ped);
						Ped_SetMoveState((CEntity*)ped, PEDMOVE_WALK);
					}
					break;
				case HANDSUP_REACT_MELEE_WANDER:
					Ped_SetObjective((CPed*)ped, OBJECTIVE_NONE);
					Ped_SetWanderPath(ped, General_GetRandomNumberInRangeFloat(0.0f, 8.0f));
					break;
				case HANDSUP_REACT_KILL:
					Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_KILL_CHAR_ON_FOOT, pd->m_pLookTarget);
					Ped_SetObjectiveTimer(ped, 20000);
					break;
				case HANDSUP_REACT_FLEE:
					Ped_SetObjectiveEntity((CPed*)ped, OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, pd->m_pLookTarget);
					if (pd->m_nPedState == PED_FLEE_ENTITY || pd->m_nPedState == PED_FLEE_POS)
					{
						pd->bUsePedNodeSeek = true;
						pd->m_pNextPathNode = nil;
					}
					Ped_SetMoveState((CEntity*)ped, PEDMOVE_RUN);
					Ped_Say((CEntity*)ped, SOUND_PED_FLEE_RUN);
					break;
				default:
					break;
				}
				animAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), mustHaveAnim);
				if (animAssoc) {
					animAssoc->blendDelta = -4.0f;
					animAssoc->flags |= ASSOC_DELETEFADEDOUT;
				}
			}
			break;
		case WAITSTATE_PLAYANIM_COWER:
		case WAITSTATE_PLAYANIM_DUCK:
		case WAITSTATE_PLAYANIM_TAXI:
		case WAITSTATE_PLAYANIM_CHAT:
			mustHaveAnim = (AnimationId)PedLogic_WaitStateMustHaveAnim(pd->m_nWaitState);

			if ((*Timer_GetTimeInMilliseconds()) > pd->m_nWaitTimer) {
				animAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), mustHaveAnim);
				if (animAssoc) {
					animAssoc->blendDelta = -4.0f;
					animAssoc->flags |= ASSOC_DELETEFADEDOUT;
				}
				if (pd->m_attractor && pd->m_objective == OBJECTIVE_WAIT_ON_FOOT_AT_ICE_CREAM_VAN) {
					PedAttractorManager_BroadcastDeparture(ped, pd->m_attractor);
					pd->bBoughtIceCream = true;
				}
				Ped_ClearWaitState(ped);
			} else if (pd->m_nWaitState == WAITSTATE_PLAYANIM_TAXI) {
				if (pd->m_pedInObjective) {
					if (pd->m_objective == OBJECTIVE_GOTO_CHAR_ON_FOOT || pd->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT) {

						if (pd->m_pLookTarget)
							References_CleanUpOldReference((CEntity*)pd->m_pLookTarget, (&pd->m_pLookTarget));
						pd->m_pLookTarget = (CEntity*)pd->m_pedInObjective; // rouz edit (Claude)
						References_RegisterReference((CEntity*)pd->m_pLookTarget, ((CEntity **) &pd->m_pLookTarget));
						Ped_TurnBody(ped);
					}
				}
			}
			break;

		case WAITSTATE_FINISH_FLEE:
			animAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_IDLE_TIRED);
			if (animAssoc) {
				if ((*Timer_GetTimeInMilliseconds()) > pd->m_nWaitTimer) {
					animAssoc->flags |= ASSOC_DELETEFADEDOUT;
					// Use the complete C animation manager at the original call boundary
					AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), pd->m_animGroup, ANIM_STD_IDLE, 4.0f);
					int timer = 2000;
					Ped_ClearWaitState(ped);
					Ped_SetWaitState((CEntity*)ped, WAITSTATE_CROSS_ROAD_LOOK, (&timer));
				}
			} else {
				Ped_ClearWaitState(ped);
			}
			break;
		case WAITSTATE_SIT_DOWN:
			if ((*Timer_GetTimeInMilliseconds()) > pd->m_nWaitTimer) {
				Ped_ClearWaitState(ped);
				Ped_SetWaitState((CEntity*)ped, WAITSTATE_SIT_IDLE, 0);
			}
			break;
		//case WAITSTATE_SIT_DOWN_RVRS:
		case WAITSTATE_SIT_UP:
			if ((*Timer_GetTimeInMilliseconds()) > pd->m_nWaitTimer) {
				if (pd->m_attractor)
					PedAttractorManager_BroadcastDeparture(ped, pd->m_attractor);
				Ped_ClearWaitState(ped);
				if (pd->bFleeWhenStanding) {
					if (pd->m_threatEx) {
						Ped_SetFleeEntity((CEntity*)ped, (CEntity*)pd->m_threatEx, 10000);
						pd->bFleeWhenStanding = false;
						pd->m_threatEx = nil;
						Ped_Say((CEntity*)ped, SOUND_PED_FLEE_SPRINT);
					}
				}
			}
			break;
		case WAITSTATE_SIT_IDLE:
			if (pd->bTurnedAroundOnAttractor) {
				pd->m_fRotationCur += PI;
				pd->m_fRotationCur = General_LimitRadianAngle(pd->m_fRotationCur);
				pd->m_fRotationDest = pd->m_fRotationCur;
				pd->bTurnedAroundOnAttractor = false;
			}
			if ((*Timer_GetTimeInMilliseconds()) > pd->m_nWaitTimer) {
				Ped_ClearWaitState(ped);
				Ped_SetWaitState((CEntity*)ped, WAITSTATE_SIT_UP, 0);
			} else {
				if (pd->m_fleeFrom && (ENT(pd->m_fleeFrom)->m_type == ENTITY_TYPE_VEHICLE)) {
					pd->m_pNextPathNode = nil;
					pd->m_threatEx = pd->m_threatEntity;
					pd->bFleeWhenStanding = true;
					Ped_ClearWaitState(ped);
					Ped_SetWaitState((CEntity*)ped, WAITSTATE_SIT_UP, 0);
				} else {
					uint32 threatFlag = Ped_ScanForThreats(ped);
					if (threatFlag == PED_FLAG_GUN || threatFlag == PED_FLAG_EXPLOSION || threatFlag == PED_FLAG_DEADPEDS) {
						pd->m_pNextPathNode = nil;
						pd->m_threatEx = pd->m_threatEntity;
						pd->bFleeWhenStanding = true;
						Ped_ClearWaitState(ped);
						Ped_SetWaitState((CEntity*)ped, WAITSTATE_SIT_UP, 0);
					}
				}
			}
			break;
		case WAITSTATE_USE_ATM:
			if ((*Timer_GetTimeInMilliseconds()) > pd->m_nWaitTimer) {
				if (pd->m_attractor)
					PedAttractorManager_BroadcastDeparture(ped, pd->m_attractor);
				Ped_ClearWaitState(ped);
			}
			break;
		case WAITSTATE_SUN_BATHE_IDLE:
			if ((*Timer_GetTimeInMilliseconds()) > pd->m_nWaitTimer && pd->bCanGiveUpSunbathing) {
				pd->m_pNextPathNode = nil;
				pd->bGotUpOfMyOwnAccord = true;
				Ped_SetGetUp(ped);
				Ped_ClearWaitState(ped);

			} else if (Weather_Rain <= 0.1f) {
				if (Clock_GetHours() <= 18 || General_GetRandomNumberInRangeFloat(0.f, 1.0f) < 0.005f) {
					uint32 threatFlag = Ped_ScanForThreats(ped);
					if (threatFlag == PED_FLAG_GUN || threatFlag == PED_FLAG_EXPLOSION || threatFlag == PED_FLAG_DEADPEDS) {
						// Get up in case of danger
						pd->m_pNextPathNode = nil;
						pd->m_threatEx = pd->m_threatEntity;
						pd->bFleeWhenStanding = true;
						Ped_SetGetUp(ped);
						Ped_ClearWaitState(ped);
					}
					CPlayerPed *player = FindPlayerPed();
					if (player) {
						// Get up if player coming towards us with a car
						if ((PED(player)->bInVehicle && PED(player)->m_pMyVehicle)){
							CVector vehSpeedPerSec = VScale(PVEC(PHYS(PED(player)->m_pMyVehicle)->m_vecMoveSpeed), GAME_SPEED_TO_METERS_PER_SECOND); // rouz edit (Claude)
							CVector vehPos = POS(PED(player)->m_pMyVehicle);
							CVector ourPos = POS(ped);
							float timeUntilVehReachPed = VDot(VSub(ourPos, vehPos), vehSpeedPerSec) / VMagSqr(vehSpeedPerSec); // rouz edit (Claude)
							if (timeUntilVehReachPed > 0.0 && timeUntilVehReachPed < 8.0f) {
								if (VMag(VSub(ourPos, VAdd(VScale(vehSpeedPerSec, timeUntilVehReachPed), vehPos))) < 5.0f) { // rouz edit (Claude)
									pd->m_pNextPathNode = nil;
									pd->m_threatEx = (CEntity*)player; // rouz edit (Claude)
									pd->bFleeWhenStanding = true;
									Ped_SetGetUp(ped);
									Ped_ClearWaitState(ped);
								}
							}
						}
					}
				} else {
					pd->m_pNextPathNode = nil;
					pd->bGotUpOfMyOwnAccord = true;
					Ped_SetGetUp(ped);
					Ped_ClearWaitState(ped);
				}
			} else {
				pd->m_pNextPathNode = nil;
				pd->bGotUpOfMyOwnAccord = true;
				Ped_SetGetUp(ped);
				Ped_ClearWaitState(ped);
			}
			break;
		case WAITSTATE_RIOT:
			if (pd->m_nPedState == PED_FLEE_ENTITY || pd->m_nPedState == PED_ATTACK) {
				Ped_ClearWaitState(ped);
				break;
			}

			PlayRandomAnimationsFromAnimBlock(ped, ASSOCGRP_RIOT, ANIM_RIOT_ANGRY, ANIM_RIOT_FUCKYOU - ANIM_RIOT_ANGRY + 1);
			if (Ped_IsPedInControl((CEntity*)ped) && General_GetRandomNumberInRangeFloat(0.f,1.f) < 0.25f
				&& Population_CanJeerAtStripper(ed->m_modelIndex)) { // rouz edit (ChatGPT)
				for (int i = 0; i < pd->m_numNearPeds; ++i) {
					CPed *nearPed = pd->m_nearPeds[i];
					if (nearPed) {
						if (VMagSqr(VSub(POS(ped), POS(nearPed))) < sq(10.f)) { // rouz edit (Claude)
							for (int anim = ANIM_STRIP_A; anim <= ANIM_STRIP_G; anim++) {
								if (RpAnimBlendClumpGetAssociation(((RpClump*)ENT(nearPed)->m_rwObject), anim))
									Ped_Say((CEntity*)ped, SOUND_PED_JEER);
							}
						}
					}
				}
			}
			break;
		case WAITSTATE_BOMBER:
			if ((*Timer_GetTimeInMilliseconds()) > pd->m_nWaitTimer)
				Ped_ClearWaitState(ped);
			break;
		case WAITSTATE_STRIPPER:
			PlayRandomAnimationsFromAnimBlock(ped, ASSOCGRP_STRIP, ANIM_STRIP_A, ANIM_STRIP_G - ANIM_STRIP_A + 1);
			break;
		case WAITSTATE_PLAYANIM_HANDSUP_SIMPLE:
			if ((*Timer_GetTimeInMilliseconds()) > pd->m_nWaitTimer)
				Ped_ClearWaitState(ped);
			break;
		default:
			break;
	}

	if(!pd->m_nWaitState)
		Ped_RestoreHeadingRate(ped);
}

void
Ped_DeleteSunbatheIdleAnimCB(CAnimBlendAssociation *assoc, void *arg)
{
	CPed *ped = (CPed*) arg;

	if ((*Timer_GetTimeInMilliseconds()) <= PED(ped)->m_nWaitTimer
		&& !PED(ped)->bGotUpOfMyOwnAccord && !PED(ped)->bFleeWhenStanding && !PED(ped)->m_threatEx) {
		PED(ped)->m_pNextPathNode = nil;
		PED(ped)->bFleeWhenStanding = true;
		PED(ped)->m_threatEx = (CEntity*)(FindPlayerPed()); // rouz edit (Claude)
		Ped_SetGetUp(ped);
		Ped_ClearWaitState(ped);
	}
	PED(ped)->m_nWaitTimer = 0;
	Ped_RestoreHeadingRate(ped);
	Ped_Wait(ped);
}

void
Ped_FinishedWaitCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;

	PED(ped)->m_nWaitTimer = 0;
	Ped_RestoreHeadingRate(ped);
	Ped_Wait(ped);
}

void
Ped_RestoreHeadingRate(CPed *ped)
{
	// Delegate to the C implementation
	PedLogic_RestoreHeadingRate(PED(ped));
}

void
Ped_RestoreHeadingRateCB(CAnimBlendAssociation *assoc, void *arg)
{
	Ped_RestoreHeadingRate((CPed*)((CPed*)arg));
}

void
Ped_FlagToDestroyWhenNextProcessedImpl(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	ed->bRemoveFromWorld = true;
	if (!(pd->bInVehicle && pd->m_pMyVehicle))
		return;
	if (VEH(pd->m_pMyVehicle)->pDriver == ped){
		VEH(pd->m_pMyVehicle)->pDriver = nil;
		if (Ped_IsPlayer((CEntity*)ped) && ENT(pd->m_pMyVehicle)->m_status != STATUS_WRECKED)
			(ENT(pd->m_pMyVehicle)->m_status = STATUS_ABANDONED);
	}else{
		Vehicle_RemovePassenger((CVehicle*)pd->m_pMyVehicle, ped);
	}
	pd->bInVehicle = false;
	pd->m_pMyVehicle = nil;

	if (pd->CharCreatedBy == MISSION_CHAR)
		Ped_SetPedState((CEntity*)ped, PED_DEAD);
	else
		Ped_SetPedState((CEntity*)ped, PED_NONE);
	pd->m_pVehicleAnim = nil;
}

void
Ped_SetSolicit(CPed *ped, uint32 time)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (pd->m_nPedState == PED_SOLICIT || !Ped_IsPedInControl((CEntity*)ped) || !pd->m_carInObjective)
		return;

	if (pd->CharCreatedBy != MISSION_CHAR && VEH(pd->m_carInObjective)->m_nNumGettingIn == 0
		&& (*Timer_GetTimeInMilliseconds()) < pd->m_objectiveTimer) {
		if (pd->m_vehDoor == CAR_DOOR_LF) {
			pd->m_fRotationDest = VHeading(FWD(pd->m_carInObjective)) - HALFPI;
		} else {
			pd->m_fRotationDest = VHeading(FWD(pd->m_carInObjective)) + HALFPI;
		}

		if (General_AbsDiffBelow(pd->m_fRotationDest, pd->m_fRotationCur, HALFPI)) {
			pd->m_chatTimer = (*Timer_GetTimeInMilliseconds()) + time;

			if(!VEH(pd->m_carInObjective)->bIsVan && !VEH(pd->m_carInObjective)->bIsBus)
				// Use the complete C animation manager at the original call boundary
				pd->m_pVehicleAnim = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_CAR_HOOKERTALK, 4.0f);

			Ped_SetPedState((CEntity*)ped, PED_SOLICIT);
		}
	}
}

void
Ped_Solicit(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (pd->m_chatTimer >= (*Timer_GetTimeInMilliseconds()) && pd->m_carInObjective) {
		CVector doorPos = Ped_GetPositionToOpenCarDoorOffset(pd->m_carInObjective, pd->m_vehDoor, 0.0f);
		Ped_Say((CEntity*)ped, SOUND_PED_SOLICIT);
		if (FindPlayerVehicle() == pd->m_carInObjective) {
			Ped_Say((CEntity*)((CPed*)FindPlayerPed()), SOUND_PED_SOLICIT);
		}
		Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);

		// Game uses GetAngleBetweenPoints and converts it to radian
		pd->m_fRotationDest = General_GetRadianAngleBetweenPoints(
			doorPos.x, doorPos.y,
			POS(ped).x, POS(ped).y);

		if (pd->m_fRotationDest < 0.0f) {
			pd->m_fRotationDest += TWOPI;
		} else if (pd->m_fRotationDest > TWOPI) {
			pd->m_fRotationDest -= TWOPI;
		}

		if (VMagSqr(VSub(POS(ped), doorPos)) <= 1.0f) // rouz edit (Claude)
			return;
		CAnimBlendAssociation *talkAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_CAR_HOOKERTALK);
		if (talkAssoc) {
			talkAssoc->blendDelta = -1000.0f;
			talkAssoc->flags |= ASSOC_DELETEFADEDOUT;
		}
		Ped_RestorePreviousState(ped);
		Ped_RestorePreviousObjective(ped);
		Ped_SetObjectiveTimer(ped, 10000);
	} else if (!pd->m_carInObjective) {
		Ped_RestorePreviousState(ped);
		Ped_RestorePreviousObjective(ped);
		Ped_SetObjectiveTimer(ped, 10000);
	} else if (World_Players[World_PlayerInFocus].m_nMoney <= 100) {
		pd->m_carInObjective = nil;
	} else {
		pd->m_pVehicleAnim = nil;
		Ped_SetLeader(ped, (CEntity*)(VEH(pd->m_carInObjective)->pDriver)); // rouz edit (Claude)
		Ped_Say((CEntity*)ped, SOUND_PED_SOLICIT);
	}
}

void
Ped_SetBuyIceCream(CPed *ped)
{
	CPedData *pd = PED(ped);
	if (pd->m_nPedState == PED_BUY_ICECREAM || !Ped_IsPedInControl((CEntity*)ped))
		return;

	if (!pd->m_carInObjective)
		return;

	Ped_SetPedState((CEntity*)ped, PED_BUY_ICECREAM);
}

void
Ped_BuyIceCream(CPed *ped)
{
	CPedData *pd = PED(ped);
	if (pd->m_carInObjective) {
		CPed *driver = VEH(pd->m_carInObjective)->pDriver;
		if (driver && (*Timer_GetTimeInMilliseconds()) > pd->m_chatTimer) {
			Ped_SetChat(ped, (CEntity*)driver, 8000); // rouz edit (Claude)
			Ped_SetChat((CPed*)driver, (CEntity*)ped, 8000);
			return;
		}
		Ped_SetObjective((CPed*)ped, OBJECTIVE_NONE);
		Ped_SetWanderPath(ped, General_GetRandomNumberInRangeInt(0, 8));
	} else {
		Ped_SetObjective((CPed*)ped, OBJECTIVE_NONE);
		Ped_SetWanderPath(ped, General_GetRandomNumberInRangeInt(0, 8));
	}
}

bool
Ped_PossiblyFindBetterPosToSeekCar(CPed *ped, CVector *pos, CVehicle *veh)
{
	CPedData *pd = PED(ped);
	bool foundIt = false;

	CVector helperPos = POS(ped);
	helperPos.z = pos->z - 0.5f;

	CVector foundPos = *pos;
	foundPos.z -= 0.5f;

	// If there is another car between target car and us.
	if (World_TestSphereAgainstWorld(VDiv(VAdd(foundPos, helperPos), 2.0f), 0.25f, (CEntity*)veh, false, true, false, false, false, false)) { // rouz edit (Claude)

		CColModel *vehCol = ((CColModel*)((CBaseModelInfoData*)(VehModelInfo(veh)))->m_colModel);
		CollisionVector3 *colMin = &vehCol->boundingBox.min;
		CollisionVector3 *colMax = &vehCol->boundingBox.max;

		CVector leftRearPos = V3(colMin->x - 0.5f, colMin->y - 0.5f, 0.0f);
		CVector rightRearPos = V3(0.5f + colMax->x, colMin->y - 0.5f, 0.0f);
		CVector leftFrontPos = V3(colMin->x - 0.5f, 0.5f + colMax->y, 0.0f);
		CVector rightFrontPos = V3(0.5f + colMax->x, 0.5f + colMax->y, 0.0f);

		leftRearPos = MMulV(MAT(veh), leftRearPos); // rouz edit (Claude)
		rightRearPos = MMulV(MAT(veh), rightRearPos); // rouz edit (Claude)
		leftFrontPos = MMulV(MAT(veh), leftFrontPos); // rouz edit (Claude)
		rightFrontPos = MMulV(MAT(veh), rightFrontPos); // rouz edit (Claude)

		// Makes helperPos veh-ped distance vector.
		helperPos = VSub(helperPos, POS(veh)); // rouz edit (Claude)

		// ?!? I think it's absurd to use this unless another function like SeekCar finds next pos. with it and we're trying to simulate it's behaviour.
		// On every run it returns another pos. for ped, with same distance to the veh.
		// Sequence of positions are not guaranteed, it depends on global pos. (So sometimes it returns positions to make ped draw circle, sometimes don't)
		helperPos = MMulV(MAT(veh), helperPos); // rouz edit (Claude)

		float vehForwardHeading = VHeading(FWD(veh));

		// Delegate the choice of the corner to head for to the C implementation
		const float cornersC[8] = { leftRearPos.x, leftRearPos.y, rightRearPos.x, rightRearPos.y, leftFrontPos.x, leftFrontPos.y, rightFrontPos.x, rightFrontPos.y };
		switch (PedLogic_PickSeekCarCorner(pd->m_vehDoor, helperPos.x, helperPos.y, cornersC, vehForwardHeading)) {
		case PED_CARCORNER_LEFT_REAR:
			foundPos = leftRearPos;
			foundIt = true;
			break;
		case PED_CARCORNER_RIGHT_REAR:
			foundPos = rightRearPos;
			foundIt = true;
			break;
		case PED_CARCORNER_LEFT_FRONT:
			foundPos = leftFrontPos;
			foundIt = true;
			break;
		case PED_CARCORNER_RIGHT_FRONT:
			foundPos = rightFrontPos;
			foundIt = true;
			break;
		default:
			break;
		}
	}
	if (!foundIt)
		return false;

	helperPos = VSub(POS(ped), foundPos); // rouz edit (Claude)
	helperPos.z = 0.0f;
	if (VMagSqr(helperPos) <= sq(0.5f))
		return false;

	pos->x = foundPos.x;
	pos->y = foundPos.y;
	return true;
}

void
Ped_SetLeader(CPed *ped, CEntity *leader)
{
	CPedData *pd = PED(ped);
	pd->m_leader = (CPed*)leader;

	if (pd->m_leader) {
		PED(pd->m_leader)->bIsLeader = true;
		References_RegisterReference((CEntity*)pd->m_leader, ((CEntity**)&pd->m_leader));
	}
}

bool
Ped_CanPedJumpThis(CPed *ped, CEntity *unused, CVector *damageNormal)
{
	CPhysicalData *ph = PHYS(ped);
	if (ph->m_nSurfaceTouched == SURFACE_WATER)
		return true;

	CVector pos = POS(ped);
	CVector forwardOffset = FWD(ped);
	if (damageNormal && damageNormal->z > 0.17f) {
		if (damageNormal->z > 0.9f)
			return false;

		CColModel *ourCol = EntityColModel(ped);
		pos.z = ourCol->spheres->bounds.center.z - ourCol->spheres->bounds.radius * damageNormal->z + pos.z;
		pos.z = pos.z + 0.05f;
		float collPower = VMag2D(*damageNormal);
		if (damageNormal->z > 0.5f) {
			CVector invDamageNormal = V3(-damageNormal->x, -damageNormal->y, 0.0f);
			invDamageNormal = VScale(invDamageNormal, 1.0f / collPower); // rouz edit (Claude)
			CVector estimatedJumpDist = VAdd(invDamageNormal, VScale(VScale(invDamageNormal, collPower), ourCol->spheres->bounds.radius)); // rouz edit (Claude)
			// Delegate the scale of the offset to the C implementation
			forwardOffset = VScale(estimatedJumpDist, PedLogic_JumpOffsetScale(collPower)); // rouz edit (Claude)
		} else {
			forwardOffset = VAdd(forwardOffset, VScale(forwardOffset, collPower * ourCol->spheres->bounds.radius)); // rouz edit (Claude)
		}
	} else {
		pos.z -= 0.15f;
	}

	CVector forwardPos = VAdd(pos, forwardOffset); // rouz edit (Claude)
	return LineOfSightClear(pos, forwardPos, true, false, false, true, false, false, false);
}

void
Ped_SetJump(CPed *ped)
{
	CPhysicalData *ph = PHYS(ped);
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (!pd->bInVehicle && pd->m_nPedState != PED_JUMP && !RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_JUMP_LAUNCH) &&
		(ph->m_nSurfaceTouched != SURFACE_STEEP_CLIFF || VDot(FWD(ped), PVEC(ph->m_vecDamageNormal)) >= 0.0f)) {

		Ped_SetStoredState(ped);
		Ped_SetPedState((CEntity*)ped, PED_JUMP);
		// Use the complete C animation manager at the original call boundary
		CAnimBlendAssociation *jumpAssoc = AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), ASSOCGRP_STD, ANIM_STD_JUMP_LAUNCH, 8.0f);
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetFinishCallback(jumpAssoc, Ped_FinishLaunchCB, ped);
		pd->m_fRotationDest = pd->m_fRotationCur;
	}
}

void
Ped_FinishLaunchCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;

	if (PED(ped)->m_nPedState != PED_JUMP)
		return;

	CVector forward = VAdd(VScale(FWD(ped), 0.09f), POS(ped)); // rouz edit (Claude)
	forward.z += ((CColModel*)ModelRegistry_Collision(ModelRegistry_Get(ENT(ped)->m_modelIndex)))->spheres[2].bounds.center.z + 0.35f; // rouz edit (ChatGPT)

	CEntity *obstacle = World_TestSphereAgainstWorld(forward, 0.25f, nil, true, true, false, true, false, false);
	if (!obstacle) {
		// Forward of forward
		forward = VAdd(forward, VScale(FWD(ped), 0.15f)); // rouz edit (Claude)
		forward.z += 0.15f;
		obstacle = World_TestSphereAgainstWorld(forward, 0.25f, nil, true, true, false, true, false, false);
	}

	if (!obstacle && CullZones_CamStairsForPlayer() && CullZones_FindZoneWithStairsAttributeForPlayer())
		obstacle = (CEntity*)ped; // rouz edit (Claude)

	if (obstacle) {
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
		// Use the complete C animation manager at the original call boundary
		CAnimBlendAssociation *handsCoverAssoc = AnimManager_BlendAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_HIT_WALL, 8.0f);
		handsCoverAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetFinishCallback(handsCoverAssoc,Ped_FinishHitHeadCB, ped);
		PED(ped)->bIsLanding = true;
		return;
	}

	float velocityFromAnim = 0.1f;
	CAnimBlendAssociation *sprintAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ENT(ped)->m_rwObject), ANIM_STD_RUNFAST);

	if (sprintAssoc) {
		velocityFromAnim = 0.05f * sprintAssoc->blendAmount + 0.17f;
	} else {
		CAnimBlendAssociation *runAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ENT(ped)->m_rwObject), ANIM_STD_RUN);
		if (runAssoc) {
			velocityFromAnim = 0.07f * runAssoc->blendAmount + 0.1f;
		}
	}

	velocityFromAnim *= rouz.ped_jump_fwd;	// rouz edit

	//+ rouz edit (Claude)
	// Under a weaker gravity the jump goes as high and as far as before by leaving slower, it just takes longer
	float jumpScale = sqrtf(GRAVITY_RATIO);
	velocityFromAnim *= jumpScale;
	//- rouz edit (Claude)

	if (Ped_IsPlayer((CEntity*)ped) || PED(ped)->m_pedInObjective && Ped_IsPlayer((CEntity*)PED(ped)->m_pedInObjective))
		Physical_ApplyMoveForce(PHYS(ped), 0.0f, 0.0f, rouz.ped_jump_vert*8.5f * jumpScale);	// rouz edit
	else
		Physical_ApplyMoveForce(PHYS(ped), 0.0f, 0.0f, 4.5f * jumpScale); // rouz edit (Claude)

	if (sq(velocityFromAnim) > VMagSqr2D(PVEC(PHYS(ped)->m_vecMoveSpeed)) || PED(ped)->m_pCurrentPhysSurface) {

#ifdef FREE_CAM
		if (Cam_Using3rdPersonMouseCam(&TheCamera.Cams[0]) && !Camera_bFreeCam) {
#else
		if (Cam_Using3rdPersonMouseCam(&TheCamera.Cams[0])) {
#endif
			float fpsAngle = Ped_WorkOutHeadingForMovingFirstPerson(ped, PED(ped)->m_fRotationCur);
			// Delegate the speed from the angle to the C implementation
			float jumpSpeed[2];
			PedLogic_SpeedFromAngle(velocityFromAnim, fpsAngle, jumpSpeed);
			PVEC(PHYS(ped)->m_vecMoveSpeed).x = jumpSpeed[0];
			PVEC(PHYS(ped)->m_vecMoveSpeed).y = jumpSpeed[1];
		} else {
			// Delegate the speed from the angle to the C implementation
			float jumpSpeed[2];
			PedLogic_SpeedFromAngle(velocityFromAnim, PED(ped)->m_fRotationCur, jumpSpeed);
			PVEC(PHYS(ped)->m_vecMoveSpeed).x = jumpSpeed[0];
			PVEC(PHYS(ped)->m_vecMoveSpeed).y = jumpSpeed[1];
		}

		if (PED(ped)->m_pCurrentPhysSurface) {
			PVEC(PHYS(ped)->m_vecMoveSpeed).x += PVEC(PHYS(PED(ped)->m_pCurrentPhysSurface)->m_vecMoveSpeed).x;
			PVEC(PHYS(ped)->m_vecMoveSpeed).y += PVEC(PHYS(PED(ped)->m_pCurrentPhysSurface)->m_vecMoveSpeed).y;
		}
	}

	PED(ped)->bIsStanding = false;
	PED(ped)->bIsInTheAir = true;
	animAssoc->blendDelta = -1000.0f;
	// Use the complete C animation manager at the original call boundary
	AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject), ASSOCGRP_STD, ANIM_STD_JUMP_GLIDE);

	if (PED(ped)->bDoBloodyFootprints) {
		CVector bloodPos = V3(0.0f, 0.0f, 0.0f);
		Ped_TransformToNode(ped, &bloodPos, PED_FOOTL);

		bloodPos.z -= 0.1f;
		bloodPos = VAdd(bloodPos, VScale(FWD(ped), 0.2f)); // rouz edit (Claude)

		Shadows_AddPermanentShadow(SHADOWTYPE_DARK, gpBloodPoolTex, (&bloodPos), (0.26f * FWD(ped).x), (0.26f * FWD(ped).y), (0.14f * RIGHT(ped).x), (0.14f * RIGHT(ped).y), 255, 255, 0, 0, 4.0f, 3000, 1.0f);

		bloodPos = V3(0.0f, 0.0f, 0.0f);
		Ped_TransformToNode(ped, &bloodPos, PED_FOOTR);

		bloodPos.z -= 0.1f;
		bloodPos = VAdd(bloodPos, VScale(FWD(ped), 0.2f)); // rouz edit (Claude)
		Shadows_AddPermanentShadow(SHADOWTYPE_DARK, gpBloodPoolTex, (&bloodPos), (0.26f * FWD(ped).x), (0.26f * FWD(ped).y), (0.14f * RIGHT(ped).x), (0.14f * RIGHT(ped).y), 255, 255, 0, 0, 4.0f, 3000, 1.0f);

		if (PED(ped)->m_bloodyFootprintCountOrDeathTime <= 40) {
			PED(ped)->m_bloodyFootprintCountOrDeathTime = 0;
			PED(ped)->bDoBloodyFootprints = false;
		} else {
			PED(ped)->m_bloodyFootprintCountOrDeathTime -= 40;
		}
	}
}

void
Ped_FinishJumpCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;

	PED(ped)->bResetWalkAnims = true;
	PED(ped)->bIsLanding = false;

	animAssoc->blendDelta = -1000.0f;
}

void
Ped_FinishHitHeadCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed*)arg;

	if (animAssoc) {
		animAssoc->blendDelta = -4.0f;
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}

	if (PED(ped)->m_nPedState == PED_JUMP)
		Ped_RestorePreviousState(ped);

	PED(ped)->bIsLanding = false;
}

bool
Ped_CanPedDriveOff(CPed *ped)
{
	// Delegate to the C implementation
	return PedLogic_CanPedDriveOff(PED(ped), (*Timer_GetTimeInMilliseconds()));
}
void
Ped_SetRadioStation(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	PedModelInfoC * modelInfo = (PedModelInfoC *)((CBaseModelInfoData*)ModelRegistry_Get(ed->m_modelIndex)); // rouz edit (ChatGPT)

	if (Ped_IsPlayer((CEntity*)ped) || !pd->m_pMyVehicle || VEH(pd->m_pMyVehicle)->pDriver != ped)
		return;

	if (ed->m_modelIndex != MI_PGA && ed->m_modelIndex != MI_PGB) {
		if (VEH(pd->m_pMyVehicle)->m_nRadioStation != modelInfo->radio1 && VEH(pd->m_pMyVehicle)->m_nRadioStation != modelInfo->radio2) {
			if (General_GetRandomTrueFalse())
				VEH(pd->m_pMyVehicle)->m_nRadioStation = modelInfo->radio1;
			else
				VEH(pd->m_pMyVehicle)->m_nRadioStation = modelInfo->radio2;
		}
	} else {
		VEH(pd->m_pMyVehicle)->m_nRadioStation = DMAudio_GetFavouriteRadioStation();
	}
}

void
Ped_WarpPedIntoCar(CPed *ped, CVehicle *car)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	pd->bInVehicle = true;
	pd->m_pMyVehicle = car;
	References_RegisterReference((CEntity*)pd->m_pMyVehicle, ((CEntity **) &pd->m_pMyVehicle));
	pd->m_carInObjective = car;
	References_RegisterReference((CEntity*)pd->m_carInObjective, ((CEntity **) &pd->m_carInObjective));
	Ped_SetPedState((CEntity*)ped, PED_DRIVING);
	ed->bUsesCollision = false;
	pd->bIsInTheAir = false;
	pd->bVehExitWillBeInstant = true;
	if (pd->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
		Vehicle_SetDriver((CVehicle*)car, ped); // rouz edit (Claude)
		References_RegisterReference((CEntity*)VEH(car)->pDriver, ((CEntity **) &VEH(car)->pDriver));

	} else if (pd->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
		if ((VEH(car)->m_vehType == VEHICLE_TYPE_BIKE) && !VEH(car)->pPassengers[0]) {
			VEH(car)->pPassengers[0] = ped;
			References_RegisterReference((CEntity*)VEH(car)->pPassengers[0], ((CEntity**) &VEH(car)->pPassengers[0]));
		}
		for (int i = 0; i < 4; i++) {
			if (!VEH(car)->pPassengers[i]) {
				VEH(car)->pPassengers[i] = ped;
				References_RegisterReference((CEntity*)VEH(car)->pPassengers[i], ((CEntity **) &VEH(car)->pPassengers[i]));
				break;
			}
		}
	} else
		return;

	if (Ped_IsPlayer((CEntity*)ped)) {
		(ENT(car)->m_status = STATUS_PLAYER);
		AudioPlayerEngine_Entered(&AudioManager);
		CarCtrl_RegisterVehicleOfInterest(car);
	} else {
		(ENT(car)->m_status = STATUS_PHYSICS);
	}

	World_Remove((CEntity*)ped);
	(POS(ped) = POS(car));
	World_Add((CEntity*)ped);

	if (VEH(car)->bIsAmbulanceOnDuty) {
		VEH(car)->bIsAmbulanceOnDuty = false;
		--CarCtrl_NumAmbulancesOnDuty;
	}
	if (VEH(car)->bIsFireTruckOnDuty) {
		VEH(car)->bIsFireTruckOnDuty = false;
		--CarCtrl_NumFiretrucksOnDuty;
	}
	if (!VEH(car)->bEngineOn) {
		VEH(car)->bEngineOn = true;
		DMAudio_PlayOneShot(PHYS(car)->m_audioEntityId, SOUND_CAR_ENGINE_START, 1.0f);
	}

	RpAnimBlendClumpSetBlendDeltas(((RpClump*)ed->m_rwObject), ASSOC_PARTIAL, -1000.0f);

	Ped_AddInCarAnims(ped, car, (VEH(car)->pDriver == ped));
	Ped_RemoveWeaponWhenEnteringVehicle(ped);

	if (VEH(car)->bIsBus)
		pd->bRenderPedInCar = false;

	pd->bChangedSeat = true;
}

bool
Ped_HasAttractor(CPed *ped)
{
	// Delegate to the C implementation
	return PedLogic_HasAttractor(PED(ped));
}

void
Ped_SetNewAttraction(CPed *ped, CPedAttractor *pAttractor, const CVector *pos, float heading, float time, int32 qid)
{
	CPedData *pd = PED(ped);
	if (!pd->m_attractor)
		pd->m_attractor = pAttractor;
	if (pd->m_attractor != pAttractor)
		return;
	switch ((pAttractor)->p2dEffect->pedattr.type) {
	case ATTRACTOR_ATM: Ped_SetObjectiveHeadingPos(ped, OBJECTIVE_GOTO_ATM_ON_FOOT, heading, *pos); break;
	case ATTRACTOR_SEAT: Ped_SetObjectiveHeadingPos(ped, OBJECTIVE_GOTO_SEAT_ON_FOOT, heading, *pos); break;
	case ATTRACTOR_STOP: Ped_SetObjectiveHeadingPos(ped, OBJECTIVE_GOTO_BUS_STOP_ON_FOOT, heading, *pos); break;
	case ATTRACTOR_PIZZA: Ped_SetObjectiveHeadingPos(ped, OBJECTIVE_GOTO_PIZZA_ON_FOOT, heading, *pos); break;
	case ATTRACTOR_SHELTER: Ped_SetObjectiveHeadingPos(ped, OBJECTIVE_GOTO_SHELTER_ON_FOOT, heading, *pos); break;
	case ATTRACTOR_ICECREAM: Ped_SetObjectiveHeadingPos(ped, OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT, heading, *pos); break;
	default: return;
	}
	Ped_SetObjectiveTimer(ped, time);
	pd->m_positionInQueue = qid;
}

void
Ped_AttachPedToEntity(CPed *ped, CEntity *ent, const CVector *offset, uint16 type, float rot, int32 weapon)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	if (!ent || pd->bInVehicle)
		return;

	pd->m_attachedTo = ent;
	References_RegisterReference((CEntity*)pd->m_attachedTo, (&pd->m_attachedTo));
	PVEC(pd->m_vecAttachOffset) = (*offset);
	pd->m_attachType = type;
	pd->m_attachRotStep = rot;
	if (Ped_IsPlayer((CEntity*)ped)) {
		ed->bUsesCollision = false;
	} else if ((ENT(ent)->m_type == ENTITY_TYPE_VEHICLE)) {
		pd->m_pCollidingEntity = ent;
	}

	if (Ped_IsPlayer((CEntity*)ped)) {
		pd->m_objective = OBJECTIVE_NONE;
		pd->m_prevObjective = OBJECTIVE_NONE;
	}
	Ped_SetStoredState(ped);
	Ped_SetPedState((CEntity*)ped, PED_IDLE);
	// Use the complete C animation manager at the original call boundary
	AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), pd->m_animGroup, ANIM_STD_IDLE, 1000.0f);

	if (pd->m_storedWeapon == WEAPONTYPE_UNIDENTIFIED) {
		pd->m_storedWeapon = PedWeapon(ped)->m_eWeaponType;
		pd->m_attachWepAmmo = PedWeapon(ped)->m_nAmmoTotal;
	}
	if (Ped_IsPlayer((CEntity*)ped)) {
		Ped_GiveWeapon(ped, weapon, 30000, 1);
#ifndef FIX_BUGS
		PLAYER(((CPlayerPed*)ped))->m_nSelectedWepSlot = weapon;
#else
		PLAYER(((CPlayerPed*)ped))->m_nSelectedWepSlot = Ped_GetWeaponSlot(ped, weapon);
#endif
		PlayerPed_MakeChangesForNewWeaponType((CPed*)((CPlayerPed*)ped), weapon); // rouz edit (Claude): it's a weapon type, not a slot
		Camera_SetNewPlayerWeaponMode((CAMERA_MODE_HELICANNON_1STPERSON), 0, 0);
		Ped_SetPedState((CEntity*)ped, PED_SNIPER_MODE);
	} else {
		Ped_GiveWeapon(ped, weapon, 30000, true);
		Ped_SetCurrentWeaponType(ped, weapon); // rouz edit (Claude): it's a weapon type, not a slot
	}

	Ped_PositionAttachedPed(ped);
}

void
Ped_DettachPedFromEntity(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	CEntity* pVehicleAttachedTo = pd->m_attachedTo;
	pd->m_attachedTo = nil;
	if (pd->m_nPedState == PED_DIE) {
		pd->m_pCollidingEntity = pVehicleAttachedTo;
		MoveForce(ped, VAdd(VScale(FWD(pVehicleAttachedTo), -4.0f), V3(0.0f, 0.0f, 4.0f))); // rouz edit (Claude)
		pd->bIsStanding = false;
	} else if (pd->m_nPedState != PED_DEAD) {
		Ped_RestorePreviousState(ped);
		// Use the complete C animation manager at the original call boundary
		AnimManager_BlendAnimation(((RpClump*)ed->m_rwObject), pd->m_animGroup, ANIM_STD_IDLE, 1000.0f);
		ed->bUsesCollision = true;
		if (pd->m_storedWeapon != WEAPONTYPE_UNIDENTIFIED) {
			PedWeapon(ped)->m_nAmmoInClip = 0;
			PedWeapon(ped)->m_nAmmoTotal = 0;
			Ped_SetCurrentWeaponType(ped, pd->m_storedWeapon); // rouz edit (Claude): the stored weapon is a type, not a slot
			PedWeapon(ped)->m_nAmmoTotal = pd->m_attachWepAmmo;
			pd->m_storedWeapon = WEAPONTYPE_UNIDENTIFIED;
		}
	}
}

void
Ped_PositionAttachedPed(CPed *ped)
{
	CPhysicalData *ph = PHYS(ped);
	CPedData *pd = PED(ped);
	if(!pd->m_attachedTo)
		return;

	//+ rouz edit (Claude)
	// Detached matrices copying only the values, as CMatrix operator= did, so that the attached entity's RwMatrix isn't written to
	CMatrix rotMatrix = { 0 }, targetMat = { 0 };
	Matrix_Assign(&targetMat, MAT(pd->m_attachedTo));
	//- rouz edit (Claude)
	MPOS(targetMat) = VAdd(MPOS(targetMat), MMul3x3(MAT(pd->m_attachedTo), PVEC(pd->m_vecAttachOffset))); // rouz edit (Claude)
	float objAngle = VHeading(FWD(pd->m_attachedTo));

	if (!Ped_IsPlayer((CEntity*)ped)) {
		float targetAngle = objAngle;
		switch (pd->m_attachType) {
			case 1:
				targetAngle += HALFPI;
				break;
			case 2:
				targetAngle += PI;
				break;
			case 3:
				targetAngle -= HALFPI;
				break;
			default:
				break;
		}
		targetAngle = General_LimitRadianAngle(targetAngle);
		pd->m_fRotationCur = General_LimitRadianAngle(pd->m_fRotationCur);
		float neededTurn = pd->m_fRotationCur - targetAngle;

		if (neededTurn > PI)
			neededTurn -= TWOPI;
		else if (neededTurn < -PI)
			neededTurn += TWOPI;

		if (neededTurn > pd->m_attachRotStep)
			pd->m_fRotationCur = General_LimitRadianAngle(targetAngle + pd->m_attachRotStep);
		else if (-pd->m_attachRotStep > neededTurn)
			pd->m_fRotationCur = General_LimitRadianAngle(targetAngle - pd->m_attachRotStep);
		else
			pd->m_fRotationCur = General_LimitRadianAngle(pd->m_fRotationCur);
	}
	MatSetRotateZ(&rotMatrix, pd->m_fRotationCur - objAngle);
	MatMulInPlace(&targetMat, &rotMatrix); // rouz edit (Claude)
	Matrix_Assign(MAT(ped), &targetMat);
	if ((ENT(pd->m_attachedTo)->m_type == ENTITY_TYPE_VEHICLE) || (ENT(pd->m_attachedTo)->m_type == ENTITY_TYPE_OBJECT)) {
		PVEC(ph->m_vecMoveSpeed) = PVEC(PHYS(((CPhysical*)pd->m_attachedTo))->m_vecMoveSpeed);
		PVEC(ph->m_vecTurnSpeed) = PVEC(PHYS(((CPhysical*)pd->m_attachedTo))->m_vecTurnSpeed);
	}
}

void
Ped_Undress(CPed *ped, const char *name)
{
	CEntityData *ed = ENT(ped);
	int mi = ed->m_modelIndex;
	CAnimBlendAssociation* pAnim = RpAnimBlendClumpGetAssociation(((RpClump*)ed->m_rwObject), ANIM_STD_PHONE_OUT);
	if (pAnim)
		FinishTalkingOnMobileCB(pAnim, ped);

	Entity_DeleteRwObject((CEntity*)ped); // rouz edit (Claude)
	if (Ped_IsPlayer((CEntity*)ped))
		mi = MI_PLAYER;
	Streaming_RequestSpecialModel(mi, name, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_SCRIPTOWNED);
	World_Remove((CEntity*)ped);
}

void
Ped_Dress(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	CPedData *pd = PED(ped);
	int mi = ed->m_modelIndex;
	ed->m_modelIndex = -1;
	Entity_SetModelIndex((CEntity*)ped, mi); // rouz edit (Claude)
	pd->m_nPedState = PED_IDLE;
	pd->m_nLastPedState = PED_NONE;
	pd->m_objective = OBJECTIVE_NONE;
	pd->m_prevObjective = OBJECTIVE_NONE;
	pd->m_nWaitState = WAITSTATE_FALSE;
	World_Add((CEntity*)ped);
	Ped_RestoreHeadingRate(ped);
}

void
Ped_SayTime(CPed *ped, uint16 audio, int32 time)
{
	CPedData *pd = PED(ped);
	if (pd->m_delayedSoundID == -1) {
		pd->m_delayedSoundID = audio;
		pd->m_delayedSoundTimer = (*Timer_GetTimeInMilliseconds()) + time;
	}
}

#ifdef COMPATIBLE_SAVES
#define CopyFromBuf(buf, data) ReadSaveBuf(&(data), &(buf), sizeof(data));
#define CopyToBuf(buf, data) WriteSaveBuf(&(buf), &(data), sizeof(data));
void
Ped_SaveImpl(CPed *ped, uint8 **buf)
{
	CPedData *pd = PED(ped);
		// Transfer save data through the C buffer API with explicit sizes
	ZeroSaveBuf(&(*buf), 52);
		CopyToBuf((*buf), POS(ped).x);
	CopyToBuf((*buf), POS(ped).y);
	CopyToBuf((*buf), POS(ped).z);
		// Transfer save data through the C buffer API with explicit sizes
	ZeroSaveBuf(&(*buf), 288);
		CopyToBuf((*buf), pd->CharCreatedBy);
		// Transfer save data through the C buffer API with explicit sizes
	ZeroSaveBuf(&(*buf), 499);
		CopyToBuf((*buf), pd->m_fHealth);
	CopyToBuf((*buf), pd->m_fArmour);
		// Transfer save data through the C buffer API with explicit sizes
	ZeroSaveBuf(&(*buf), 172);
		for (int i = 0; i < 10; i++) // has to be hardcoded
		Weapon_Save(&pd->m_weapons[i], buf);
		// Transfer save data through the C buffer API with explicit sizes
	ZeroSaveBuf(&(*buf), 252);
	}

void
Ped_LoadImpl(CPed *ped, uint8 **buf)
{
	CPedData *pd = PED(ped);
		// Transfer save data through the C buffer API with explicit sizes
	SkipSaveBuf(&(*buf), 52);
		CopyFromBuf((*buf), POS(ped).x);
	CopyFromBuf((*buf), POS(ped).y);
	CopyFromBuf((*buf), POS(ped).z);
		// Transfer save data through the C buffer API with explicit sizes
	SkipSaveBuf(&(*buf), 288);
		CopyFromBuf((*buf), pd->CharCreatedBy);
		// Transfer save data through the C buffer API with explicit sizes
	SkipSaveBuf(&(*buf), 499);
		CopyFromBuf((*buf), pd->m_fHealth);
	CopyFromBuf((*buf), pd->m_fArmour);
		// Transfer save data through the C buffer API with explicit sizes
	SkipSaveBuf(&(*buf), 172);
		pd->m_currentWeapon = WEAPONTYPE_UNARMED;

	CWeaponData bufWeapon; // rouz edit (Claude)
	for (int i = 0; i < 10; i++) { // has to be hardcoded
		Weapon_Load(&bufWeapon, buf);

		if (bufWeapon.m_eWeaponType != WEAPONTYPE_UNARMED) {
			int modelId = WeaponInfo_GetWeaponInfo(bufWeapon.m_eWeaponType)->m_nModelId;
			if (modelId != -1) {
				Streaming_RequestModel(modelId, STREAMFLAGS_DEPENDENCY); // rouz edit (ChatGPT)
				int modelId2 = WeaponInfo_GetWeaponInfo(bufWeapon.m_eWeaponType)->m_nModel2Id;
				if (modelId2 != -1)
					Streaming_RequestModel(modelId2, STREAMFLAGS_DEPENDENCY); // rouz edit (ChatGPT)

				Streaming_LoadAllRequestedModels(false);
			}
			Ped_GiveWeapon(ped, bufWeapon.m_eWeaponType, bufWeapon.m_nAmmoTotal, false);
		}
	}
		// Transfer save data through the C buffer API with explicit sizes
	SkipSaveBuf(&(*buf), 252);
	}
#undef CopyFromBuf
#undef CopyToBuf
#endif

//+ rouz edit (Claude): formerly in Renderer.cpp
bool
Ped_SetupLightingImpl(CPed *ped)
{
	CEntityData *ed = ENT(ped);
	// Use the complete C lighting owner and its borrowed SDK handles
	Lights_ActivateDirectional();
	// Use the complete C lighting owner and its borrowed SDK handles
	Lights_SetAmbientColoursForPedsCarsAndObjects();

#ifndef MASTER
	// Originally this was being called through iteration of Sectors, but putting it here is better.
	if (Ped_GetDebugDisplay() != 0 && !Ped_IsPlayer((CEntity*)ped))
		Ped_DebugRenderOnePedText((CEntity*)ped);
#endif

	if (ed->bRenderScorched) {
		// Use the complete C lighting owner and its borrowed SDK handles
		Lights_WorldReplaceNormalLightsWithScorched(Scene.world, 0.1f);
	} else {
		// Note that this lightMult is only affected by LIGHT_DARKEN. If there's no LIGHT_DARKEN, it will be 1.0.
		// Enter the C point-light algorithm with the original owner expressions
		float lightMult = PointLights_GenerateLightsAffectingObjectLegacy(&POS(ped));
		if (lightMult != 1.0f) {
			// Use the complete C lighting owner and its borrowed SDK handles
			Lights_SetAmbientAndDirectionalColours(lightMult);
			return true;
		}
	}
	return false;
}

void
Ped_RemoveLightingImpl(CPed *ped, bool reset)
{
	CEntityData *ed = ENT(ped);
	if (!ed->bRenderScorched) {
		Renderer_RemoveVehiclePedLights((CEntity*)ped, reset);
		if (reset)
			// Use the complete C lighting owner and its borrowed SDK handles
			Lights_ReSetAmbientAndDirectionalColours();
	}
	// Use the complete C lighting owner and its borrowed SDK handles
	Lights_SetAmbientColours();
	// Use the complete C lighting owner and its borrowed SDK handles
	Lights_DeActivateDirectional();
}
//- rouz edit (Claude)
