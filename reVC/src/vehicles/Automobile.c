//+ rouz edit (Claude)
// The cars, in C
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

//+ rouz edit (Claude)
// Grip a typical car tyre gets from the game on a dry road, rubber on road 4.5 times the traction of an average traction multiplier of 0.9,
// in the realistic physics mode it stands for a friction coefficient of 1
#define REALISTIC_CAR_TYPICAL_TRACTION 0.9f
#define REALISTIC_CAR_TYPICAL_ADHESION (4.5f * 0.004f * REALISTIC_CAR_TYPICAL_TRACTION / 4.0f)

// In the realistic physics mode a tyre grips with the load its spring carries, the game's fixed grip only gives its friction coefficient
static float
RealisticWheelAdhesion(void *veh, int wheel, float adhesion)
{
	CVehicleData *vd = VEH(veh);
	float bias;

	if (!rouz.realistic_physics)
		return adhesion;
	bias = vd->pHandling->fSuspensionBias;
	if (wheel == CARWHEEL_REAR_LEFT || wheel == CARWHEEL_REAR_RIGHT)
		bias = 1.0f - bias;
	return VehicleLogic_RealisticAdhesion(adhesion, REALISTIC_CAR_TYPICAL_ADHESION, GRAVITY, vd->pHandling->fSuspensionForceLevel,
		AUTO(veh)->m_aSuspensionSpringRatio[wheel], bias, PHYS(veh)->bIsHeavy);
}
//- rouz edit (Claude)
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
//- rouz edit (Claude)

//+ rouz edit (Claude)
// The members of CAutomobile, as C functions on a vehicle
void Automobile_Init(CVehicle *veh, int32 id);
void Automobile_SetModelIndex(CVehicle *veh, uint32 id);
void Automobile_ProcessControl(CVehicle *veh);
void Automobile_Teleport(CVehicle *veh, CVector pos);
void Automobile_PreRender(CVehicle *veh);
void Automobile_Render(CVehicle *veh);
int32 Automobile_ProcessEntityCollision(CVehicle *veh, CEntity *ent, CColPoint *colpoints);
void Automobile_ProcessControlInputs(CVehicle *veh, uint8 pad);
void Automobile_FireTruckControl(CVehicle *veh);
void Automobile_TankControl(CVehicle *veh);
void Automobile_HydraulicControl(CVehicle *veh);
void Automobile_ProcessBuoyancy(CVehicle *veh);
void Automobile_DoDriveByShootings(CVehicle *veh);
void Automobile_DoHoverSuspensionRatios(CVehicle *veh);
int32 Automobile_RcbanditCheckHitWheels(CVehicle *veh);
int32 Automobile_RcbanditCheck1CarWheels(CVehicle *veh, CPtrList *list);
void Automobile_PlaceOnRoadProperly(CVehicle *veh);
void Automobile_VehicleDamage(CEntity *car, float impulse, uint16 damagedPiece);
void Automobile_dmgDrawCarCollidingParticles(CVehicle *veh, CVector pos, float amount);
void Automobile_AddDamagedVehicleParticles(CVehicle *veh);
int32 Automobile_AddWheelDirtAndWater(CVehicle *veh, CColPoint *colpoint, uint32 belowEffectSpeed);
void Automobile_GetComponentWorldPosition(CVehicle *veh, int32 component, CVector *pos);
void Automobile_SetComponentRotation(CVehicle *veh, int32 component, CVector rotation);
void Automobile_OpenDoor(CVehicle *veh, int32 component, eDoors door, float openRatio);
void Automobile_ProcessOpenDoor(CVehicle *veh, uint32 component, uint32 anim, float time);
void Automobile_RemoveRefsToVehicle(CVehicle *veh, CEntity *ent);
void Automobile_BlowUpCar(CVehicle *veh, CEntity *culprit);
bool Automobile_SetUpWheelColModel(CVehicle *veh, CColModel *colModel);
void Automobile_BurstTyre(CVehicle *veh, uint8 wheel, bool applyForces);
bool Automobile_IsRoomForPedToLeaveCar(CVehicle *veh, uint32 component, CVector *doorOffset);
float Automobile_GetHeightAboveRoad(CVehicle *veh);
void Automobile_PlayCarHorn(CVehicle *veh);
void Automobile_PlayHornIfNecessary(CVehicle *veh);
void Automobile_SetupSuspensionLines(CVehicle *veh);
void Automobile_ScanForCrimes(CVehicle *veh);
void Automobile_BlowUpCarsInPath(CVehicle *veh);
bool Automobile_HasCarStoppedBecauseOfLight(CVehicle *veh);
void Ped_DeadPedMakesTyresBloody(CPed *ped);
static void Ped_MakeTyresMuddySectorList(CPed *ped, CPtrList *list);
void Automobile_ProcessAutoBusDoorsC(CVehicle *veh);
void Automobile_ProcessSwingingDoor(CVehicle *veh, int32 component, eDoors door);
void Automobile_Fix(CVehicle *veh);
void Automobile_SetupDamageAfterLoad(CVehicle *veh);
CObject* Automobile_SpawnFlyingComponent(CVehicle *veh, int32 component, uint32 type);
CObject* Automobile_RemoveBonnetInPedCollision(CVehicle *veh);
void Automobile_SetPanelDamage(CEntity *car, int32 component, int32 panel, bool noFlyingComponents);
void Automobile_SetBumperDamage(CVehicle *veh, int32 component, ePanels panel, bool noFlyingComponents);
void Automobile_SetDoorDamage(CEntity *car, int32 component, int32 door, bool noFlyingComponents);
void Automobile_SetComponentVisibility(CVehicle *veh, RwFrame *frame, uint32 flags);
void Automobile_SetupModelNodes(CVehicle *veh);
void Automobile_SetTaxiLight(CVehicle *veh, bool light);
void Automobile_HideAllComps(CVehicle *veh);
void Automobile_ShowAllComps(CVehicle *veh);
void Automobile_SetAllTaxiLights(bool set);
void Automobile_PopBoot(CVehicle *veh);
void Automobile_CloseAllDoors(CVehicle *veh);
CPed* Automobile_KnockPedOutCar(CVehicle *veh, eWeaponType weapon, uint16 door, CPed *ped);
void Automobile_Save(CVehicle *veh, uint8 **buf);
void Automobile_Load(CVehicle *veh, uint8 **buf);
//- rouz edit (Claude)

bool bAllCarCheat;

static RwObject *GetCurrentAtomicObjectCB(RwObject *object, void *data);

bool Automobile_m_sAllTaxiLights;

const uint32 Automobile_nSaveStructSize =
#ifdef COMPATIBLE_SAVES
	1500;
#else
	sizeof(CAutomobileStruct);
#endif

void
Automobile_Init(CVehicle *veh, int32 id)
{
	CAutomobileData *au = AUTO(veh);
	CVehicleData *vd = VEH(veh);
	CPhysicalData *ph = PHYS(veh);
	CEntityData *ed = ENT(veh);
    // Initialize damage before the former door member constructors
    Damage_Init(&au->Damage);
    // Initialize every door at the former member-constructor boundary
    for(int doorIndex=0;doorIndex<VEHICLE_DOOR_COUNT;++doorIndex)
        Door_Init(&au->Doors[doorIndex]);
	int i;

	vd->m_vehType = VEHICLE_TYPE_CAR;

	VehicleModelInfoC *mi = (VehicleModelInfoC*)ModelRegistry_Get(id); // rouz edit (ChatGPT)
	au->m_fFireBlowUpTimer = 0.0f;
	au->m_doingBurnout = 0;
	au->bTaxiLight = Automobile_m_sAllTaxiLights;
	au->bFixedColour = false;
	au->bBigWheels = false;
	au->bWaterTight = false;

	Automobile_SetModelIndex(veh, id);

	// Already done in CVehicle...
	switch(ed->m_modelIndex){
	case MI_HUNTER:
	case MI_ANGEL:
	case MI_FREEWAY:
		vd->m_nRadioStation = V_ROCK;
		break;
	case MI_RCBARON:
	case MI_RCBANDIT:
	case MI_RCRAIDER:
	case MI_RCGOBLIN:
	case MI_TOPFUN:
	case MI_CADDY:
	case MI_BAGGAGE:
		vd->m_nRadioStation = RADIO_OFF;
		break;
	}

	vd->pHandling = (&mod_HandlingManager.HandlingData[(tVehicleType)mi->m_handlingId]);
	vd->pFlyingHandling =  HandlingMgr_GetFlyingPointer(&mod_HandlingManager, (tVehicleType)mi->m_handlingId);

	au->m_auto_unused1 = 20.0f;
	au->m_auto_unused2 = 0;

	VehicleModelInfo_ChooseVehicleColour(mi, &vd->m_currentColour1, &vd->m_currentColour2);

	vd->bIsVan = !!(vd->pHandling->Flags & HANDLING_IS_VAN);
	vd->bIsBig = !!(vd->pHandling->Flags & HANDLING_IS_BIG);
	vd->bIsBus = !!(vd->pHandling->Flags & HANDLING_IS_BUS);
	vd->bLowVehicle = !!(vd->pHandling->Flags & HANDLING_IS_LOW);

	// Doors
	if(vd->bIsBus){
		Door_SetLimits(&au->Doors[DOOR_FRONT_LEFT], -HALFPI, 0.0f, 0, 2);
		Door_SetLimits(&au->Doors[DOOR_FRONT_RIGHT], 0.0f, HALFPI, 1, 2);
	}else{
		Door_SetLimits(&au->Doors[DOOR_FRONT_LEFT], -PI*0.4f, 0.0f, 0, 2);
		Door_SetLimits(&au->Doors[DOOR_FRONT_RIGHT], 0.0f, PI*0.4f, 1, 2);
	}
	if(vd->bIsVan){
		Door_SetLimits(&au->Doors[DOOR_REAR_LEFT], -HALFPI, 0.0f, 1, 2);
		Door_SetLimits(&au->Doors[DOOR_REAR_RIGHT], 0.0f, HALFPI, 0, 2);
	}else{
		Door_SetLimits(&au->Doors[DOOR_REAR_LEFT], -PI*0.4f, 0.0f, 0, 2);
		Door_SetLimits(&au->Doors[DOOR_REAR_RIGHT], 0.0f, PI*0.4f, 1, 2);
	}
	if(vd->pHandling->Flags & HANDLING_REV_BONNET)
		Door_SetLimits(&au->Doors[DOOR_BONNET], -PI*0.3f, 0.0f, 1, 0);
	else
		Door_SetLimits(&au->Doors[DOOR_BONNET], 0.0f, PI*0.3f, 1, 0);
	if(vd->pHandling->Flags & HANDLING_HANGING_BOOT)
		Door_SetLimits(&au->Doors[DOOR_BOOT], -PI*0.4f, 0.0f, 0, 0);
	else if(vd->pHandling->Flags & HANDLING_TAILGATE_BOOT)
		Door_SetLimits(&au->Doors[DOOR_BOOT], 0.0, HALFPI, 1, 0);
	else
		Door_SetLimits(&au->Doors[DOOR_BOOT], -PI*0.3f, 0.0f, 1, 0);
	if(vd->pHandling->Flags & HANDLING_NO_DOORS){
		Damage_SetDoorStatus(&au->Damage, DOOR_FRONT_LEFT, DOOR_STATUS_MISSING);
		Damage_SetDoorStatus(&au->Damage, DOOR_FRONT_RIGHT, DOOR_STATUS_MISSING);
		Damage_SetDoorStatus(&au->Damage, DOOR_REAR_LEFT, DOOR_STATUS_MISSING);
		Damage_SetDoorStatus(&au->Damage, DOOR_REAR_RIGHT, DOOR_STATUS_MISSING);
	}

	for(i = 0; i < 6; i++)
		au->m_randomValues[i] = General_GetRandomNumberInRangeFloat(-0.15f, 0.15f);

	ph->m_fMass = vd->pHandling->fMass;
	ph->m_fTurnMass = vd->pHandling->fTurnMass;
	PVEC(ph->m_vecCentreOfMass) = *(CVector*)&vd->pHandling->CentreOfMass;
	ph->m_fAirResistance = vd->pHandling->Dimension.x*vd->pHandling->Dimension.z/ph->m_fMass;
	ph->m_fElasticity = 0.05f;
	ph->m_fBuoyancy = vd->pHandling->fBuoyancy;

	au->m_fOrientation = au->m_fPlaneSteer = 0.0f;

	au->m_nBusDoorTimerEnd = 0;
	au->m_nBusDoorTimerStart = 0;

	vd->m_fSteerAngle = 0.0f;
	vd->m_fGasPedal = 0.0f;
	vd->m_fBrakePedal = 0.0f;
	au->m_pSetOnFireEntity = nil;
	au->m_fGasPedalAudio = 0.0f;
	au->bNotDamagedUpsideDown = false;
	au->bMoreResistantToDamage = false;
	au->bTankDetonateCars = true;
	au->bStuckInSand = false;
	au->bHeliDestroyed = false;
	au->m_fVelocityChangeForAudio = 0.0f;
	au->m_hydraulicState = 0;

	for(i = 0; i < 4; i++){
		au->m_aGroundPhysical[i] = nil;
		PVEC(au->m_aGroundOffset[i]) = V3(0.0f, 0.0f, 0.0f);
		au->m_aSuspensionSpringRatioPrev[i] = au->m_aSuspensionSpringRatio[i] = 1.0f;
		au->m_aWheelTimer[i] = 0.0f;
		au->m_aWheelRotation[i] = 0.0f;
		au->m_aWheelSpeed[i] = 0.0f;
		au->m_aWheelState[i] = WHEEL_STATE_NORMAL;
		au->m_aWheelSkidmarkType[i] = SKIDMARK_NORMAL;
		au->m_aWheelSkidmarkBloody[i] = false;
	}

	au->m_nWheelsOnGround = 0;
	au->m_nDriveWheelsOnGround = 0;
	au->m_nDriveWheelsOnGroundPrev = 0;
	au->m_fHeightAboveRoad = 0.0f;
	au->m_fTraction = 1.0f;
	au->m_fTireTemperature = 1.0f;

	CColModel *colModel = ((CColModel*)((CBaseModelInfoData*)(mi))->m_colModel);
	if(colModel->lines == nil){
		colModel->lines = (CColLine*)RwMalloc(4*sizeof(CColLine));
		colModel->numLines = 4;
	}

	Automobile_SetupSuspensionLines(veh);

	(ed->m_status = STATUS_SIMPLE);
	ed->bUseCollisionRecords = true;

	vd->m_nNumPassengers = 0;

	if(vd->m_nDoorLock == CARLOCK_UNLOCKED &&
	   (id == MI_POLICE || id == MI_ENFORCER || id == MI_RHINO))
		vd->m_nDoorLock = CARLOCK_LOCKED_INITIALLY;

	au->m_fCarGunLR = 0.0f;
	au->m_fCarGunUD = 0.05f;
	au->m_fPropellerRotation = 0.0f;
	au->m_fHeliOrientation = -1.0f;
	au->m_weaponDoorTimerLeft = 0.0f;
	au->m_weaponDoorTimerRight = au->m_weaponDoorTimerLeft;

	if(ed->m_modelIndex == MI_DODO){
		// Use the C helper and retain the original typed SDK result
		RpAtomicSetFlags((RpAtomic*)((RwObject*)GetFirstObject(au->m_aCarNodes[CAR_WHEEL_LF])), 0);
		CMatrix mat1 = { 0 };
		Matrix_Attach(&mat1, RwFrameGetMatrix(au->m_aCarNodes[CAR_WHEEL_RF]), false);
		CMatrix mat2 = MatOf(RwFrameGetMatrix(au->m_aCarNodes[CAR_WHEEL_LF]));
		MPOS(mat1) = VAdd(MPOS(mat1), V3(MPOS(mat2).x + 0.1f, 0.0f, MPOS(mat2).z)); // rouz edit (Claude)
		Matrix_UpdateRW(&mat1);
	}else if(ed->m_modelIndex == MI_HUNTER){
		// Use the C helper and retain the original typed SDK result
		RpAtomicSetFlags((RpAtomic*)((RwObject*)GetFirstObject(au->m_aCarNodes[CAR_WHEEL_LB])), 0);
		// Use the C helper and retain the original typed SDK result
		RpAtomicSetFlags((RpAtomic*)((RwObject*)GetFirstObject(au->m_aCarNodes[CAR_WHEEL_RB])), 0);
	}else if((!!(vd->pHandling->Flags & HANDLING_IS_HELI))){
		// Use the C helper and retain the original typed SDK result
		RpAtomicSetFlags((RpAtomic*)((RwObject*)GetFirstObject(au->m_aCarNodes[CAR_WHEEL_LF])), 0);
		// Use the C helper and retain the original typed SDK result
		RpAtomicSetFlags((RpAtomic*)((RwObject*)GetFirstObject(au->m_aCarNodes[CAR_WHEEL_RF])), 0);
		// Use the C helper and retain the original typed SDK result
		RpAtomicSetFlags((RpAtomic*)((RwObject*)GetFirstObject(au->m_aCarNodes[CAR_WHEEL_LB])), 0);
		// Use the C helper and retain the original typed SDK result
		RpAtomicSetFlags((RpAtomic*)((RwObject*)GetFirstObject(au->m_aCarNodes[CAR_WHEEL_RB])), 0);
	}else if(ed->m_modelIndex == MI_RHINO){
		ed->bExplosionProof = true;
		ed->bBulletProof = true;
	}
}

void
Automobile_SetModelIndex(CVehicle *veh, uint32 id)
{
	Vehicle_SetModelIndexImpl(veh, id);
	Automobile_SetupModelNodes(veh);
}

#define SAND_SLOWDOWN (0.01f)
float CAR_BALANCE_MULT = 0.3f;
float HELI_ROTOR_DOTPROD_LIMIT = 0.95f;
CVector vecSeaSparrowGunPos = { -0.5f, 2.4f, -0.785f };
CVector vecHunterGunPos = { 0.0f, 4.8f, -1.3f };
CVector vecHunterRocketPos = { 2.5f, 1.0f, -0.5f };
CVector vecDAMAGE_ENGINE_POS_SMALL = { -0.1f, -0.1f, 0.0f };
CVector vecDAMAGE_ENGINE_POS_BIG = { -0.5f, -0.3f, 0.0f };


void
Automobile_ProcessControl(CVehicle *veh)
{
	CAutomobileData *au = AUTO(veh);
	CVehicleData *vd = VEH(veh);
	CPhysicalData *ph = PHYS(veh);
	CEntityData *ed = ENT(veh);
	int i;
	float wheelRot;
	CColModel *colModel;
	float brake = 0.0f;

	// rouz edit, fix wheel rotation bug
	for(i=0; i < 4; i++)
		au->m_aWheelRotation[i] = rangewrap(au->m_aWheelRotation[i], 0., TWOPI);

	if(vd->bUsingSpecialColModel)
		colModel = &World_Players[World_PlayerInFocus].m_ColModel;
	else
		colModel = EntityColModel(veh);
	bool drivingInSand = false;
	vd->bWarnedPeds = false;
	au->m_doingBurnout = 0;
	au->bStuckInSand = false;
	vd->bRestingOnPhysical = false;

	bool carHasNitro = Vehicle_bAllTaxisHaveNitro && ed->m_status == STATUS_PLAYER && IsTaxi(veh);

	if(Replay_IsPlayingBack()) // rouz edit (ChatGPT)
		return;

	// Heli wind
	if((!!(vd->pHandling->Flags & HANDLING_IS_HELI)))
		if((ed->m_status == STATUS_PLAYER || ed->m_status == STATUS_PHYSICS) && au->m_aWheelSpeed[1] > 0.075f ||
		   ed->m_status == STATUS_SIMPLE)
			WindModifiers_RegisterOne(WindModifiers_BackendVector(&POS(veh)), 1);

	Vehicle_UpdatePassengerList(veh);

	// Improve grip of vehicles in certain cases
	// Delegate the improved grip to the C implementation
	bool strongGrip1, strongGrip2;
	bool playerDrivesOtherVehicle = FindPlayerVehicle() && veh != FindPlayerVehicle();
	Automobile_StrongGrip(playerDrivesOtherVehicle, playerDrivesOtherVehicle ? Wanted_GetWantedLevel(PLAYER(FindPlayerPed())->m_pWanted) : 0, vd->AutoPilot.m_nCarMission, FindPlayerVehicle() ? VMag(PlayerSpeed()) : 0.0f, VMag(PVEC(ph->m_vecMoveSpeed)), playerDrivesOtherVehicle ? VMag(VSub(POS(veh), PlayerCoors())) : 0.0f, ed->m_modelIndex == MI_RCBANDIT, ed->m_status != STATUS_PLAYER_REMOTE, &strongGrip1, &strongGrip2); // rouz edit (Claude)

	if(vd->bIsBus)
		Automobile_ProcessAutoBusDoorsC(veh);

	Vehicle_ProcessCarAlarmOf(veh);

	// Scan if this car sees the player committing any crimes
	if(ed->m_status != STATUS_ABANDONED && ed->m_status != STATUS_WRECKED &&
	   ed->m_status != STATUS_PLAYER && ed->m_status != STATUS_PLAYER_REMOTE && ed->m_status != STATUS_PLAYER_DISABLED){
		switch(ed->m_modelIndex)
		case MI_FBIRANCH:
		case MI_POLICE:
		case MI_ENFORCER:
		case MI_SECURICA:
		case MI_RHINO:
		case MI_BARRACKS:
			Automobile_ScanForCrimes(veh);
	}

	// Process driver
	if(vd->pDriver)
		if(Vehicle_IsUpsideDown(veh) && Vehicle_CanPedEnterCar(veh)){
			if(!Ped_IsPlayer((CEntity*)vd->pDriver) &&
			   !(PED(vd->pDriver)->m_leader && PED(PED(vd->pDriver)->m_leader)->bInVehicle) &&
			   PED(vd->pDriver)->CharCreatedBy != MISSION_CHAR)
				Ped_SetObjectiveEntity((CPed*)vd->pDriver, OBJECTIVE_LEAVE_CAR, veh);
		}

	Vehicle_ActivateBombWhenEntered(veh);

	// Process passengers
	if(vd->m_nNumPassengers != 0 && Vehicle_IsUpsideDown(veh) && Vehicle_CanPedEnterCar(veh)){
		for(i = 0; i < vd->m_nNumMaxPassengers; i++)
			if(vd->pPassengers[i])
				if(!Ped_IsPlayer((CEntity*)vd->pPassengers[i]) &&
				   !(PED(vd->pPassengers[i])->m_leader && PED(PED(vd->pPassengers[i])->m_leader)->bInVehicle) &&
				   PED(vd->pPassengers[i])->CharCreatedBy != MISSION_CHAR)
					Ped_SetObjectiveEntity((CPed*)vd->pPassengers[i], OBJECTIVE_LEAVE_CAR, veh);
	}

	// Enter the C rubbish algorithm with the original owner expressions
	Rubbish_StirUp(veh);

	Vehicle_UpdateClumpAlphaOf(veh);

	vd->AutoPilot.m_bSlowedDownBecauseOfCars = false;
	vd->AutoPilot.m_bSlowedDownBecauseOfPeds = false;

	// Set Center of Mass to make car more stable
	if(strongGrip1 || Vehicle_bCheat3)
		PVEC(ph->m_vecCentreOfMass).z = 0.3f*au->m_aSuspensionSpringLength[0] + -1.0f*au->m_fHeightAboveRoad;
	else if(vd->pHandling->Flags & HANDLING_NONPLAYER_STABILISER && ed->m_status == STATUS_PHYSICS)
		PVEC(ph->m_vecCentreOfMass).z = vd->pHandling->CentreOfMass.z - 0.2f*vd->pHandling->Dimension.z;
	else
		PVEC(ph->m_vecCentreOfMass) = *(CVector*)&vd->pHandling->CentreOfMass;

	// Park car
	if(vd->bCanPark && !vd->bParking && vd->VehicleCreatedBy != MISSION_VEHICLE && vd->AutoPilot.m_nCarMission == MISSION_CRUISE &&
	   (((*Timer_GetFrameCounter()) + ed->m_randomSeed)&0xF) == 0 && !IsTaxi(veh)){
		CVector parkPosition = VAdd(VAdd(POS(veh), VScale(RIGHT(veh), 3.0f)), VScale(FWD(veh), 10.0f)); // rouz edit (Claude)
		CEntity *ent = nil;
		CColPoint colpoint;
		if(!ProcessLineOfSight(POS(veh), parkPosition, &colpoint, &ent, true, true, true, false, false, false, false, false) ||
		   ent == (CEntity*)veh)
			CarAI_GetCarToParkAtCoors(veh, &parkPosition);
	}

	// Process depending on status

	bool playerRemote = false;
	switch(ed->m_status){
	case STATUS_PLAYER_REMOTE:
#ifdef FIX_BUGS
		if(Pad_CarGunJustDown(Pad_GetPad(0)) && !Vehicle_bDisableRemoteDetonation){
#else
		if(Pad_WeaponJustDown(Pad_GetPad(0)) && !Vehicle_bDisableRemoteDetonation){
#endif
			Automobile_BlowUpCar(veh, (CEntity*)FindPlayerPed());
			Remote_TakeRemoteControlledCarFromPlayer(true); // rouz edit (ChatGPT)
		}

		if(ed->m_modelIndex == MI_RCBANDIT && !Vehicle_bDisableRemoteDetonationOnContact){
			//CVector pos = GetPosition();
			// FindPlayerCoors unused
			if(Automobile_RcbanditCheckHitWheels(veh) || ph->bIsInWater){
				Remote_TakeRemoteControlledCarFromPlayer(true); // rouz edit (ChatGPT)
				Automobile_BlowUpCar(veh, (CEntity*)FindPlayerPed());
			}
		}

		if(World_Players[World_PlayerInFocus].m_pRemoteVehicle == veh)
			playerRemote = true;
		// fall through
	case STATUS_PLAYER:
		if(playerRemote ||
		   vd->pDriver && PED(vd->pDriver)->m_nPedState != PED_EXIT_CAR && PED(vd->pDriver)->m_nPedState != PED_DRAG_FROM_CAR && PED(vd->pDriver)->m_nPedState != PED_ARRESTED){
			// process control input if controlled by player
			if(playerRemote || PED(vd->pDriver)->m_nPedType == PEDTYPE_PLAYER1)
				Automobile_ProcessControlInputs(veh, 0);

			References_PruneReferences((CEntity*)veh);

			if(ed->m_status == STATUS_PLAYER && !RecordChase_IsRecording()) // rouz edit (ChatGPT)
				Automobile_DoDriveByShootings(veh);

			// Tweak center on mass when driving on two wheels
			int twoWheelTime = World_Players[World_PlayerInFocus].m_nTimeNotFullyOnGround;
			// Delegate the height of the centre of mass to the C implementation
			float centreZ;
			if(Automobile_TwoWheelCentreOfMassZ(vd->pHandling->CentreOfMass.z, twoWheelTime, Pad_GetSteeringLeftRight(Pad_GetPad(0)), CAR_BALANCE_MULT, colModel->boundingBox.max.z,
				UP(veh).z, RIGHT(veh).z, (!!(vd->pHandling->Flags & HANDLING_IS_HELI)) || (!!(vd->pHandling->Flags & HANDLING_IS_PLANE)), &centreZ))
				PVEC(ph->m_vecCentreOfMass).z = centreZ;

			if(Vehicle_bHoverCheat)
				Automobile_DoHoverSuspensionRatios(veh);

			if(au->m_aSuspensionSpringRatio[0] < 1.0f && SurfaceTable_GetAdhesionGroup(au->m_aWheelColPoints[0].surfaceB) == ADHESIVE_SAND || // rouz edit (ChatGPT)
			   au->m_aSuspensionSpringRatio[1] < 1.0f && SurfaceTable_GetAdhesionGroup(au->m_aWheelColPoints[1].surfaceB) == ADHESIVE_SAND || // rouz edit (ChatGPT)
			   au->m_aSuspensionSpringRatio[2] < 1.0f && SurfaceTable_GetAdhesionGroup(au->m_aWheelColPoints[2].surfaceB) == ADHESIVE_SAND || // rouz edit (ChatGPT)
			   au->m_aSuspensionSpringRatio[3] < 1.0f && SurfaceTable_GetAdhesionGroup(au->m_aWheelColPoints[3].surfaceB) == ADHESIVE_SAND){ // rouz edit (ChatGPT)
				if(ed->m_modelIndex != MI_RCBANDIT && ed->m_modelIndex != MI_RHINO){
					// Delegate the slowdown in the sand to the C implementation
					CVector parallelSpeed = VSub(PVEC(ph->m_vecMoveSpeed), VScale(UP(veh), VDot(PVEC(ph->m_vecMoveSpeed), UP(veh)))); // rouz edit (Claude)
					float parallelScale;
					bool stuckInSand;
					float slowdown = Automobile_SandSlowdown(VMagSqr(parallelSpeed), (vd->pHandling->Flags & HANDLING_GOOD_INSAND) != 0, Weather_WetRoads, SAND_SLOWDOWN, &parallelScale, &stuckInSand);
					parallelSpeed = VScale(parallelSpeed, parallelScale); // rouz edit (Claude)
					if(stuckInSand)
						au->bStuckInSand = true;
					MoveForce(veh, VScale(VScale(VScale(parallelSpeed, -(*Timer_GetTimeStep())), slowdown), ph->m_fMass)); // rouz edit (Claude)
					drivingInSand = true;
				}
			}
		}else if(vd->pDriver && Ped_IsPlayer((CEntity*)vd->pDriver) &&
		         (PED(vd->pDriver)->m_nPedState == PED_ARRESTED ||
		          PED(vd->pDriver)->m_nPedState == PED_DRAG_FROM_CAR ||
		          (PED(vd->pDriver)->m_nPedState == PED_EXIT_CAR || PED(vd->pDriver)->m_objective == OBJECTIVE_LEAVE_CAR) && !Vehicle_CanPedJumpOutCar(veh))){
			vd->bIsHandbrakeOn = true;
			vd->m_fBrakePedal = 1.0f;
			vd->m_fGasPedal = 0.0f;
		}
		if(Pad_CarGunJustDown(Pad_GetPad(0)))
			Vehicle_ActivateBomb(veh);
		break;

	case STATUS_SIMPLE:
		CarAI_UpdateCarAI(veh);
		Physical_ProcessControlImpl((CEntity*)veh);
		CarCtrl_UpdateCarOnRails(veh);

		au->m_nWheelsOnGround = 4;
		au->m_nDriveWheelsOnGroundPrev = au->m_nDriveWheelsOnGround;
		au->m_nDriveWheelsOnGround = 4;

		Transmission_CalculateGearForSimpleCar(&vd->pHandling->Transmission, vd->AutoPilot.m_fMaxTrafficSpeed/50.0f, &vd->m_nCurrentGear);

		wheelRot = Vehicle_ProcessWheelRotationOf(veh, WHEEL_STATE_NORMAL, VTMP(FWD(veh)), &PVEC(ph->m_vecMoveSpeed), 0.35f);
		for(i = 0; i < 4; i++)
			au->m_aWheelRotation[i] += wheelRot;

		Automobile_PlayHornIfNecessary(veh);
		Automobile_ReduceHornCounter(VEH(veh));
		vd->bVehicleColProcessed = false;
		vd->bAudioChangingGear = false;
		// that's all we do for simple vehicles
		return;

	case STATUS_PHYSICS:
		CarAI_UpdateCarAI(veh);
		CarCtrl_SteerAICarWithPhysics(veh);
		Automobile_PlayHornIfNecessary(veh);

		if(vd->bIsBeingCarJacked){
			vd->m_fGasPedal = 0.0f;
			vd->m_fBrakePedal = 1.0f;
			vd->bIsHandbrakeOn = true;
		}

		if(au->m_aSuspensionSpringRatio[0] < 1.0f && SurfaceTable_GetAdhesionGroup(au->m_aWheelColPoints[0].surfaceB) == ADHESIVE_SAND || // rouz edit (ChatGPT)
		   au->m_aSuspensionSpringRatio[1] < 1.0f && SurfaceTable_GetAdhesionGroup(au->m_aWheelColPoints[1].surfaceB) == ADHESIVE_SAND || // rouz edit (ChatGPT)
		   au->m_aSuspensionSpringRatio[2] < 1.0f && SurfaceTable_GetAdhesionGroup(au->m_aWheelColPoints[2].surfaceB) == ADHESIVE_SAND || // rouz edit (ChatGPT)
		   au->m_aSuspensionSpringRatio[3] < 1.0f && SurfaceTable_GetAdhesionGroup(au->m_aWheelColPoints[3].surfaceB) == ADHESIVE_SAND){ // rouz edit (ChatGPT)
			if(ed->m_modelIndex != MI_RCBANDIT && ed->m_modelIndex != MI_SANDKING && ed->m_modelIndex != MI_BFINJECT){
				au->bStuckInSand = true;
				if(Weather_WetRoads > 0.0f)
					MoveForce(veh, VScale(VScale(VScale(VScale(PVEC(ph->m_vecMoveSpeed), -(*Timer_GetTimeStep())), SAND_SLOWDOWN), ph->m_fMass), (1.0f - Weather_WetRoads))); // rouz edit (Claude)
				else
					MoveForce(veh, VScale(VScale(VScale(PVEC(ph->m_vecMoveSpeed), -(*Timer_GetTimeStep())), SAND_SLOWDOWN), ph->m_fMass)); // rouz edit (Claude)
			}
		}
		break;

	case STATUS_ABANDONED:
		if(VMagSqr(PVEC(ph->m_vecMoveSpeed)) < SQR(0.1f))
			vd->m_fBrakePedal = 0.2f;
		else
			vd->m_fBrakePedal = 0.0f;
		vd->bIsHandbrakeOn = false;

		vd->m_fSteerAngle = 0.0f;
		vd->m_fGasPedal = 0.0f;
		if(!IsAlarmOn((CVehicle*)veh))
			vd->m_nCarHornTimer = 0;

		if(vd->bIsBeingCarJacked){
			vd->m_fGasPedal = 0.0f;
			vd->m_fBrakePedal = 1.0f;
			vd->bIsHandbrakeOn = true;
		}

		// rouz remote bomb
		if (rouz.remote_bomb && veh == rouz.bomb_veh)
		{
			vd->m_fGasPedal = 1.6f;
			vd->m_fBrakePedal = 0.0f;

			// Set yield
			float yield = 0.f;
			if (Input_GetCharJustDown('B')) // rouz edit (ChatGPT)
				yield = 1.f;

			if (yield > 0.f)
			{
				DMAudio_PlayFrontEndSound(SOUND_WEAPON_SNIPER_SHOT_NO_ZOOM, 1.f);
				Automobile_BlowUpCar(veh, (CEntity*)nil);
				Explosion_AddNative((CEntity*)veh, (CEntity*)nil, EXPLOSION_HELI2, &POS(veh), COLLISION_POINT_REF(POS(veh)), 0, true, -1.0f);
				rouz.remote_bomb = 0;
				rouz.bomb_veh = NULL;
			}
		}

		// rouz remote control
		if (rouz.remote_control && veh == rouz.rc_veh)
		{
			vd->bIsHandbrakeOn = false;

			vd->m_fGasPedal = 1.f * ((float) Input_GetChar('I') - (float) Input_GetChar('K')); // rouz edit (ChatGPT)
			vd->m_fBrakePedal = 1.f * (float) Input_GetChar('K'); // rouz edit (ChatGPT)
			vd->m_fSteerAngle = 30.f*PI/180.f * ((float) Input_GetChar('J') - (float) Input_GetChar('L')); // rouz edit (ChatGPT)

			if (VDot(PVEC(ph->m_vecMoveSpeed), FWD(veh)) <= 0.f)
				vd->m_fBrakePedal = 0.f;

			static CVector player_offset;
			static int player_offset_set=0;
			/*if (Input_GetChar('P')) // rouz edit (ChatGPT)
			{
				if (player_offset_set==0)
				{
					player_offset_set = 1;
					player_offset = FindPlayerPed()->GetPosition() - GetPosition();
				}
				//m_vecMoveSpeed.z = 0.011f;
				FindPlayerPed()->SetPosition(player_offset + GetPosition());
				FindPlayerPed()->m_vecMoveSpeed = m_vecMoveSpeed;
				FindPlayerPed()->GetMatrix().Translate(FindPlayerPed()->m_vecMoveSpeed * (*Timer_GetTimeStep()));
				//FindPlayerPed()->bAffectedByGravity = 0;
				FindPlayerPed()->bIsFrozen = 1;
				FindPlayerPed()->bUsesCollision = 0;
			}
			else
			{
				player_offset_set = 0;
				FindPlayerPed()->bAffectedByGravity = 1;
				FindPlayerPed()->bIsFrozen = 0;
				FindPlayerPed()->bUsesCollision = 1;
			}*/
			//SetTurnSpeed(0.f, 0.0f, 0.01f);
		}
		break;

	case STATUS_WRECKED:
		vd->m_fBrakePedal = 0.05f;
		vd->bIsHandbrakeOn = true;

		vd->m_fSteerAngle = 0.0f;
		vd->m_fGasPedal = 0.0f;
		if(!IsAlarmOn((CVehicle*)veh))
			vd->m_nCarHornTimer = 0;
		break;

	case STATUS_PLAYER_DISABLED:
		if(VMagSqr(PVEC(ph->m_vecMoveSpeed)) < SQR(0.1f) ||
		   (vd->pDriver && Ped_IsPlayer((CEntity*)vd->pDriver) &&
		    (PED(vd->pDriver)->m_nPedState == PED_ARRESTED ||
		     PED(vd->pDriver)->m_nPedState == PED_DRAG_FROM_CAR ||
		     (PED(vd->pDriver)->m_nPedState == PED_EXIT_CAR || PED(vd->pDriver)->m_objective == OBJECTIVE_LEAVE_CAR) && !Vehicle_CanPedJumpOutCar(veh)))){
			vd->bIsHandbrakeOn = true;
			vd->m_fBrakePedal = 1.0f;
			vd->m_fGasPedal = 0.0f;
		}else{
			vd->m_fBrakePedal = 0.0f;
			vd->bIsHandbrakeOn = false;
		}

		vd->m_fSteerAngle = 0.0f;
		vd->m_fGasPedal = 0.0f;
		if(!IsAlarmOn((CVehicle*)veh))
			vd->m_nCarHornTimer = 0;
		break;
	default: break;
	}

	// rouz window control
	rouz_veh_apply_controls_from_window((void *) veh);

	// Skip physics if object is found to have been static recently
	bool skipPhysics = false;
	if (!((rouz.remote_bomb && rouz.bomb_veh == veh) || (rouz.remote_control && rouz.rc_veh == veh)))
	if(!ed->bIsStuck && (ed->m_status == STATUS_ABANDONED || ed->m_status == STATUS_WRECKED)){
		bool makeStatic = false;
		if(!vd->bVehicleColProcessed &&
		   VIsZero(*&PVEC(ph->m_vecMoveSpeed)) &&
		// BUG? m_aSuspensionSpringRatioPrev[3] is checked twice in the game. also, why 3?
		   au->m_aSuspensionSpringRatioPrev[3] != 1.0f)
			makeStatic = true;

		PVEC(ph->m_vecMoveSpeedAvg) = VDiv(VAdd(PVEC(ph->m_vecMoveSpeedAvg), PVEC(ph->m_vecMoveSpeed)), 2.0f); // rouz edit (Claude)
		PVEC(ph->m_vecTurnSpeedAvg) = VDiv(VAdd(PVEC(ph->m_vecTurnSpeedAvg), PVEC(ph->m_vecTurnSpeed)), 2.0f); // rouz edit (Claude)

		// Delegate the test for the car that barely moves to the C implementation
		if(Automobile_IsBarelyMoving(ed->m_status == STATUS_WRECKED, VMagSqr(PVEC(ph->m_vecMoveSpeedAvg)), VMagSqr(PVEC(ph->m_vecTurnSpeedAvg)), (*Timer_GetTimeStep()), ph->m_fDistanceTravelled,
			ph->m_fDamageImpulse > 0.0f && ph->m_pDamageEntity && (ENT(ph->m_pDamageEntity)->m_type == ENTITY_TYPE_PED), makeStatic)){
			ph->m_nStaticFrames++;

			if(ph->m_nStaticFrames > 10 || makeStatic)
				if(!CarCtrl_MapCouldMoveInThisArea(POS(veh).x, POS(veh).y)){
					if(!makeStatic || ph->m_nStaticFrames > 10)
						ph->m_nStaticFrames = 10;

					skipPhysics = true;

					PVEC(ph->m_vecMoveSpeed) = V3(0.0f, 0.0f, 0.0f);
					PVEC(ph->m_vecTurnSpeed) = V3(0.0f, 0.0f, 0.0f);
				}
		}else
			ph->m_nStaticFrames = 0;
		if((!!(vd->pHandling->Flags & HANDLING_IS_HELI)) && au->m_aWheelSpeed[1] > 0.0f){
			skipPhysics = false;
			ph->m_nStaticFrames = 0;
		}
	}

	// Postpone
	for(i = 0; i < 4; i++)
		if(au->m_aGroundPhysical[i]){
			vd->bRestingOnPhysical = true;
			if(!World_bForceProcessControl && ENT(au->m_aGroundPhysical[i])->bIsInSafePosition){
				ed->bWasPostponed = true;
				return;
			}
		}

	if(vd->bRestingOnPhysical){
		skipPhysics = false;
		ph->m_nStaticFrames = 0;
	}

	Automobile_VehicleDamage((CEntity*)veh, 0.0f, 0);

	// special control
	switch(ed->m_modelIndex){
	case MI_FIRETRUCK:
		Automobile_FireTruckControl(veh);
		break;
	case MI_RHINO:
		Automobile_TankControl(veh);
		Automobile_BlowUpCarsInPath(veh);
		break;
	case MI_VOODOO:
		Automobile_HydraulicControl(veh);
		break;
	default:
		if(Vehicle_bCheat3 || carHasNitro){
			// Make vehicle jump when horn is sounded
			if(ed->m_status == STATUS_PLAYER && VMagSqr(PVEC(ph->m_vecMoveSpeed)) > sq(0.2f) &&
			// BUG: game checks [0] four times, instead of all wheels
			   au->m_aSuspensionSpringRatio[0] < 1.0f &&
			   Pad_HornJustDown(Pad_GetPad(0))){

				DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_HYDRAULIC_1, 0.0f);
				DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_JUMP, 1.0f);

				Particle_AddParticle(PARTICLE_ENGINE_STEAM, VTMP(VAdd(CVOf(au->m_aWheelColPoints[0].point), VScale(UP(veh), 0.5f))), VTMP(VScale(PVEC(ph->m_vecMoveSpeed), 1.3f)), nil, 2.5f, 0, 0, 0, 0); // rouz edit (Claude)
				Particle_AddParticle(PARTICLE_ENGINE_SMOKE, VTMP(VAdd(CVOf(au->m_aWheelColPoints[0].point), VScale(UP(veh), 0.5f))), VTMP(VScale(PVEC(ph->m_vecMoveSpeed), 1.2f)), nil, 2.0f, 0, 0, 0, 0); // rouz edit (Claude)

				Particle_AddParticle(PARTICLE_ENGINE_STEAM, VTMP(VAdd(CVOf(au->m_aWheelColPoints[2].point), VScale(UP(veh), 0.5f))), VTMP(VScale(PVEC(ph->m_vecMoveSpeed), 1.3f)), nil, 2.5f, 0, 0, 0, 0); // rouz edit (Claude)
				Particle_AddParticle(PARTICLE_ENGINE_SMOKE, VTMP(VAdd(CVOf(au->m_aWheelColPoints[2].point), VScale(UP(veh), 0.5f))), VTMP(VScale(PVEC(ph->m_vecMoveSpeed), 1.2f)), nil, 2.0f, 0, 0, 0, 0); // rouz edit (Claude)

				Particle_AddParticle(PARTICLE_ENGINE_STEAM, VTMP(VSub(VAdd(CVOf(au->m_aWheelColPoints[0].point), VScale(UP(veh), 0.5f)), FWD(veh))), VTMP(VScale(PVEC(ph->m_vecMoveSpeed), 1.3f)), nil, 2.5f, 0, 0, 0, 0); // rouz edit (Claude)
				Particle_AddParticle(PARTICLE_ENGINE_SMOKE, VTMP(VSub(VAdd(CVOf(au->m_aWheelColPoints[0].point), VScale(UP(veh), 0.5f)), FWD(veh))), VTMP(VScale(PVEC(ph->m_vecMoveSpeed), 1.2f)), nil, 2.0f, 0, 0, 0, 0); // rouz edit (Claude)

				Particle_AddParticle(PARTICLE_ENGINE_STEAM, VTMP(VSub(VAdd(CVOf(au->m_aWheelColPoints[2].point), VScale(UP(veh), 0.5f)), FWD(veh))), VTMP(VScale(PVEC(ph->m_vecMoveSpeed), 1.3f)), nil, 2.5f, 0, 0, 0, 0); // rouz edit (Claude)
				Particle_AddParticle(PARTICLE_ENGINE_SMOKE, VTMP(VSub(VAdd(CVOf(au->m_aWheelColPoints[2].point), VScale(UP(veh), 0.5f)), FWD(veh))), VTMP(VScale(PVEC(ph->m_vecMoveSpeed), 1.2f)), nil, 2.0f, 0, 0, 0, 0); // rouz edit (Claude)

				MoveForce(veh, VScale(VScale(V3(0.0f, 0.0f, 1.0f), ph->m_fMass), 0.4f)); // rouz edit (Claude)
				TurnForce(veh, VScale(VScale(UP(veh), ph->m_fTurnMass), 0.01f), VScale(FWD(veh), 1.0f)); // rouz edit (Claude)
			}
		}
		break;
	}

	if(ed->m_status == STATUS_PHYSICS || ed->m_status == STATUS_SIMPLE)
		if(vd->AutoPilot.m_nCarMission == MISSION_HELI_FLYTOCOORS ||
		   vd->AutoPilot.m_nCarMission == MISSION_PLANE_FLYTOCOORS)
			skipPhysics = true;

	if(skipPhysics){
		ed->bHasContacted = false;
		ed->bIsInSafePosition = false;
		ed->bWasPostponed = false;
		ed->bHasHitWall = false;
		ph->m_nCollisionRecords = 0;
		ed->bHasCollided = false;
		vd->bVehicleColProcessed = false;
		vd->bAudioChangingGear = false;
		ph->m_nDamagePieceType = 0;
		ph->m_fDamageImpulse = 0.0f;
		ph->m_pDamageEntity = nil;
		PVEC(ph->m_vecTurnFriction) = V3(0.0f, 0.0f, 0.0f);
		PVEC(ph->m_vecMoveFriction) = V3(0.0f, 0.0f, 0.0f);
		au->m_fTireTemperature = 1.0f;
	}else{

		// This has to be done if ProcessEntityCollision wasn't called
		if(!vd->bVehicleColProcessed){
			CMatrix mat = MatCopy(&(*MAT(veh)));
			ed->bIsStuck = false;
			ed->bHasContacted = false;
			ed->bIsInSafePosition = false;
			ed->bWasPostponed = false;
			ed->bHasHitWall = false;
			ph->m_fDistanceTravelled = 0.0f;
			ph->m_bIsVehicleBeingShifted = false;
			ph->bSkipLineCol = false;
			Physical_ApplyMoveSpeed(Entity_GetPlaceable((CEntity*)veh), PHYS(veh), (*Timer_GetTimeStep()));
			Physical_ApplyTurnSpeed(Entity_GetPlaceable((CEntity*)veh), PHYS(veh), (*Timer_GetTimeStep()));
			for(i = 0; Physical_CheckCollisionImpl((CEntity*)veh) && i < 5; i++){
				Matrix_Assign(MAT(veh), &mat); // rouz edit (Claude): keep the RW attachment
				Physical_ApplyMoveSpeed(Entity_GetPlaceable((CEntity*)veh), PHYS(veh), (*Timer_GetTimeStep()));
				Physical_ApplyTurnSpeed(Entity_GetPlaceable((CEntity*)veh), PHYS(veh), (*Timer_GetTimeStep()));
			}
			ed->bIsInSafePosition = true;
			ed->bIsStuck = false;
		}

		Physical_ProcessControlImpl((CEntity*)veh);

		Automobile_ProcessBuoyancy(veh);

		// Rescale spring ratios, i.e. subtract wheel radius
		for(i = 0; i < 4; i++){
			// Delegate the rescaling of the spring ratio to the C implementation, 0.0 is fully compressed and 1.0 is fully extended
			au->m_aSuspensionSpringRatio[i] = Automobile_PrevSpringRatio(au->m_aSuspensionSpringRatio[i], au->m_aSuspensionSpringLength[i], au->m_aSuspensionLineLength[i]);
		}

		float fwdSpeed = Abs(VDot(PVEC(ph->m_vecMoveSpeed), FWD(veh)));
		CVector contactPoints[4];	// relative to model
		CVector contactSpeeds[4];	// speed at contact points
		CVector springDirections[4];	// normalized, in world space

		for(i = 0; i < 4; i++){
			// Set spring under certain circumstances
			if(Damage_GetWheelStatus(&au->Damage, i) == WHEEL_STATUS_MISSING)
				au->m_aSuspensionSpringRatio[i] = 1.0f;
			else if(Damage_GetWheelStatus(&au->Damage, i) == WHEEL_STATUS_BURST){
				// wheel more bumpy the faster we are
				if(General_GetRandomNumberInRangeInt(0, (uint16)(40*fwdSpeed) + 98) < 100){
					au->m_aSuspensionSpringRatio[i] += 0.3f*(au->m_aSuspensionLineLength[i]-au->m_aSuspensionSpringLength[i])/au->m_aSuspensionSpringLength[i];
					if(au->m_aSuspensionSpringRatio[i] > 1.0f)
						au->m_aSuspensionSpringRatio[i] = 1.0f;
				}
			}else if(SurfaceTable_GetAdhesionGroup(au->m_aWheelColPoints[i].surfaceB) == ADHESIVE_SAND && // rouz edit (ChatGPT)
			         ed->m_modelIndex != MI_RHINO){
				fwdSpeed *= 0.7f;
				// Delegate the spring ratio in the sand to the C implementation
				au->m_aSuspensionSpringRatio[i] = Automobile_SandSpringRatio(au->m_aSuspensionSpringRatio[i], fwdSpeed, Weather_WetRoads, au->m_aSuspensionLineLength[i], au->m_aSuspensionSpringLength[i]);
			}

			// get points and directions if spring is compressed
			if(au->m_aSuspensionSpringRatio[i] < 1.0f){
				contactPoints[i] = VSub(CVOf(au->m_aWheelColPoints[i].point), POS(veh)); // rouz edit (Claude)
				springDirections[i] = MatTimes3x3(veh, VSub(CVOf(colModel->lines[i].p1), CVOf(colModel->lines[i].p0))); // rouz edit (Claude)
				(springDirections[i] = VNormalise(springDirections[i]));
			}
		}

		// Make springs push up vehicle
		for(i = 0; i < 4; i++){
			if(au->m_aSuspensionSpringRatio[i] < 1.0f){
				float bias = vd->pHandling->fSuspensionBias;
				if(i == CARWHEEL_REAR_LEFT || i == CARWHEEL_REAR_RIGHT)
					bias = 1.0f - bias;

				SpringCollisionAlt(veh, vd->pHandling->fSuspensionForceLevel, springDirections[i], contactPoints[i], au->m_aSuspensionSpringRatio[i], bias, &au->m_aWheelColPoints[i]);

				au->m_aWheelSkidmarkUnk[i] = false;
				if(au->m_aWheelColPoints[i].surfaceB == SURFACE_GRASS ||
				   au->m_aWheelColPoints[i].surfaceB == SURFACE_MUD_DRY)
					au->m_aWheelSkidmarkType[i] = SKIDMARK_MUDDY;
				else if(au->m_aWheelColPoints[i].surfaceB == SURFACE_SAND ||
				        au->m_aWheelColPoints[i].surfaceB == SURFACE_SAND_BEACH){
					au->m_aWheelSkidmarkType[i] = SKIDMARK_SANDY;
					au->m_aWheelSkidmarkUnk[i] = true;
				}else
					au->m_aWheelSkidmarkType[i] = SKIDMARK_NORMAL;
			}else{
				contactPoints[i] = MatTimes3x3(veh, CVOf(colModel->lines[i].p1));
			}
		}

		// Get speed at contact points
		for(i = 0; i < 4; i++){
			contactSpeeds[i] = PointSpeed(veh, contactPoints[i]);
			if(au->m_aGroundPhysical[i]){
				// subtract movement of physical we're standing on
				contactSpeeds[i] = VSub(contactSpeeds[i], PointSpeed(au->m_aGroundPhysical[i], PVEC(au->m_aGroundOffset[i]))); // rouz edit (Claude)
#ifndef FIX_BUGS
				// this shouldn't be reset because we still need it below
				au->m_aGroundPhysical[i] = nil;
#endif
			}
			if(au->m_aSuspensionSpringRatio[i] < 1.0f && au->m_aWheelColPoints[i].normal.z > 0.35f)
				springDirections[i] = VNeg(CVOf(au->m_aWheelColPoints[i].normal)); // rouz edit (Claude)
		}

		// dampen springs
		for(i = 0; i < 4; i++)
			if(au->m_aSuspensionSpringRatio[i] < 0.99999f)
				SpringDampening(veh, vd->pHandling->fSuspensionDampingLevel, springDirections[i], contactPoints[i], contactSpeeds[i]);

		// Get speed at contact points again
		for(i = 0; i < 4; i++){
			contactSpeeds[i] = PointSpeed(veh, contactPoints[i]);
			if(au->m_aGroundPhysical[i]){
				// subtract movement of physical we're standing on
				contactSpeeds[i] = VSub(contactSpeeds[i], PointSpeed(au->m_aGroundPhysical[i], PVEC(au->m_aGroundOffset[i]))); // rouz edit (Claude)
				au->m_aGroundPhysical[i] = nil;
			}
		}

		bool gripCheat = true;
		fwdSpeed = VDot(PVEC(ph->m_vecMoveSpeed), FWD(veh));
		if(!strongGrip1 && !Vehicle_bCheat3)
			gripCheat = false;
		float acceleration = Transmission_CalculateDriveAcceleration(&vd->pHandling->Transmission, &vd->m_fGasPedal, &vd->m_nCurrentGear, &vd->m_fChangeGearTime, &fwdSpeed, gripCheat);
		acceleration /= ph->m_fForceMultiplier;
		//+ rouz edit (Claude)
		// Realistic engines push like real cars, the game's are tuned to its double gravity
		if(rouz.realistic_physics)
			acceleration *= REAL_GRAVITY / GTA_GRAVITY;
		//- rouz edit (Claude)

		if((!!(vd->pHandling->Flags & HANDLING_IS_HELI)) || (!!(vd->pHandling->Flags & HANDLING_IS_PLANE)))
			acceleration = 0.0f;

		if(vd->bAudioChangingGear && vd->m_fGasPedal > 0.4f && vd->m_fBrakePedal < 0.1f && fwdSpeed > 0.15f &&
		   veh == FindPlayerVehicle() && TheCamera.Cams[TheCamera.ActiveCam].Mode != CAMERA_MODE_1STPERSON){
			if(ed->m_status == STATUS_PLAYER && !(vd->pHandling->Flags & HANDLING_IS_BUS)){
				if(au->m_nBusDoorTimerEnd == 0)
					au->m_nBusDoorTimerEnd = 1000;
				else {
					uint32 timeStepInMs = Timer_GetTimeStepInMilliseconds();
					if(au->m_nBusDoorTimerEnd > timeStepInMs)
						au->m_nBusDoorTimerEnd -= timeStepInMs;
					else
						au->m_nBusDoorTimerEnd = 0;
				}
			}

			// Delegate the anti roll force to the C implementation
			if(Automobile_WheelsOnBothSides(au->m_aSuspensionSpringRatio))
				TurnForce(veh, VScale(UP(veh), Automobile_AntiRollStrength(GRAVITY, ph->m_fTurnMass)), VScale(FWD(veh), -1.0f)); // rouz edit (Claude)
		}

		brake = vd->m_fBrakePedal * vd->pHandling->fBrakeDeceleration * (*Timer_GetTimeStep());
		// Delegate the biases of the wheels to the C implementation
		bool neutralHandling = ed->m_status != STATUS_PLAYER && ed->m_status != STATUS_PLAYER_REMOTE && (vd->pHandling->Flags & HANDLING_NEUTRALHANDLING);
		float wheelBiases[4];
		Automobile_WheelBiases(neutralHandling, vd->pHandling->fBrakeBias, vd->pHandling->fTractionBias, wheelBiases);
		float brakeBiasFront = wheelBiases[0];
		float brakeBiasRear  = wheelBiases[1];	// looks like a bug, but it was correct in III...
		float tractionBiasFront = wheelBiases[2];
		float tractionBiasRear  = wheelBiases[3];
		//+ rouz edit (Claude)
		// Realistic grip comes from the load on each wheel, which already shares it between the axles
		if(rouz.realistic_physics)
			tractionBiasFront = tractionBiasRear = 1.0f;
		//- rouz edit (Claude)

		// Count how many wheels are touching the ground

		au->m_nWheelsOnGround = 0;
		au->m_nDriveWheelsOnGroundPrev = au->m_nDriveWheelsOnGround;
		au->m_nDriveWheelsOnGround = 0;

		for(i = 0; i < 4; i++){
			if(au->m_aSuspensionSpringRatio[i] < 1.0f)
				au->m_aWheelTimer[i] = 4.0f;
			else
				// Delegate the countdown of the timer to the C implementation
				au->m_aWheelTimer[i] = VehicleLogic_DecayToZero(au->m_aWheelTimer[i], (*Timer_GetTimeStep()));

			if(au->m_aWheelTimer[i] > 0.0f){
				au->m_nWheelsOnGround++;
				switch(vd->pHandling->Transmission.nDriveType){
				case '4':
					au->m_nDriveWheelsOnGround++;
					break;
				case 'F':
					if(i == CARWHEEL_FRONT_LEFT || i == CARWHEEL_FRONT_RIGHT)
						au->m_nDriveWheelsOnGround++;
					break;
				case 'R':
					if(i == CARWHEEL_REAR_LEFT || i == CARWHEEL_REAR_RIGHT)
						au->m_nDriveWheelsOnGround++;
					break;
				}
			}
		}

		float traction;
		if(ed->m_status == STATUS_PHYSICS)
			traction = 0.004f * au->m_fTraction;
		else
			traction = 0.004f;
		traction *= vd->pHandling->fTractionMultiplier / 4.0f;
		traction /= ph->m_fForceMultiplier;
		if(Vehicle_bCheat3)
			traction *= 4.0f;

		if(FindPlayerVehicle() != veh && (strongGrip1 || Vehicle_bCheat3)){
			traction *= 1.2f;
			acceleration *= 1.4f;
			if(strongGrip2 || Vehicle_bCheat3){
				traction *= 1.3f;
				acceleration *= 1.4f;
			}
		}

		static float fThrust;
		static tWheelState WheelState[4];

		bool rearWheelsFirst = !!(vd->pHandling->Flags & HANDLING_REARWHEEL_1ST);

		// Process front wheels on ground - first try

		if(!rearWheelsFirst){
		if(au->m_aWheelTimer[CARWHEEL_FRONT_LEFT] > 0.0f || au->m_aWheelTimer[CARWHEEL_FRONT_RIGHT] > 0.0f){
			float s = Sin(vd->m_fSteerAngle);
			float c = Cos(vd->m_fSteerAngle);

			CVector wheelFwd, wheelRight, tmp;

			if(au->m_aWheelTimer[CARWHEEL_FRONT_LEFT] > 0.0f){
				if((mod_HandlingManager.HandlingData[vd->pHandling->nIdentifier].Transmission.nDriveType != 'R'))
					fThrust = acceleration;
				else
					fThrust = 0.0f;

				// Delegate the directions of the steered wheel to the C implementation
				{
					CVector fwd0 = FWD(veh);
					CVector n0 = CVOf(au->m_aWheelColPoints[CARWHEEL_FRONT_LEFT].normal);
					Automobile_SteeredWheelAxes(&fwd0, &n0, s, c, &wheelFwd, &wheelRight);
				}

				au->m_aWheelColPoints[CARWHEEL_FRONT_LEFT].surfaceA = SURFACE_WHEELBASE;
				// Delegate the adhesion of the wheel to the C implementation
				float adhesion = Automobile_WheelAdhesion(SurfaceTable_GetAdhesiveLimit(&(au->m_aWheelColPoints[CARWHEEL_FRONT_LEFT])), traction, ed->m_status == STATUS_PLAYER,
					ed->m_status == STATUS_PLAYER ? SurfaceTable_GetWetMultiplier(au->m_aWheelColPoints[CARWHEEL_FRONT_LEFT].surfaceB) : 1.0f);
				adhesion = RealisticWheelAdhesion(veh, CARWHEEL_FRONT_LEFT, adhesion); // rouz edit (Claude)
				WheelState[CARWHEEL_FRONT_LEFT] = au->m_aWheelState[CARWHEEL_FRONT_LEFT];

				if(Damage_GetWheelStatus(&au->Damage, CARWHEEL_FRONT_LEFT) == WHEEL_STATUS_BURST)
					Vehicle_ProcessWheel(veh, &wheelFwd, &wheelRight, &contactSpeeds[CARWHEEL_FRONT_LEFT], &contactPoints[CARWHEEL_FRONT_LEFT], au->m_nWheelsOnGround, fThrust, (brake*brakeBiasFront), (adhesion*tractionBiasFront*au->Damage.m_fWheelDamageEffect), CARWHEEL_FRONT_LEFT, (&au->m_aWheelSpeed[CARWHEEL_FRONT_LEFT]), (&WheelState[CARWHEEL_FRONT_LEFT]), WHEEL_STATUS_BURST);
				else
					Vehicle_ProcessWheel(veh, &wheelFwd, &wheelRight, &contactSpeeds[CARWHEEL_FRONT_LEFT], &contactPoints[CARWHEEL_FRONT_LEFT], au->m_nWheelsOnGround, fThrust, (brake*brakeBiasFront), (adhesion*tractionBiasFront), CARWHEEL_FRONT_LEFT, (&au->m_aWheelSpeed[CARWHEEL_FRONT_LEFT]), (&WheelState[CARWHEEL_FRONT_LEFT]), WHEEL_STATUS_OK);
			}

			if(au->m_aWheelTimer[CARWHEEL_FRONT_RIGHT] > 0.0f){
				if((mod_HandlingManager.HandlingData[vd->pHandling->nIdentifier].Transmission.nDriveType != 'R'))
					fThrust = acceleration;
				else
					fThrust = 0.0f;

				// Delegate the directions of the steered wheel to the C implementation
				{
					CVector fwd0 = FWD(veh);
					CVector n0 = CVOf(au->m_aWheelColPoints[CARWHEEL_FRONT_RIGHT].normal);
					Automobile_SteeredWheelAxes(&fwd0, &n0, s, c, &wheelFwd, &wheelRight);
				}

				au->m_aWheelColPoints[CARWHEEL_FRONT_RIGHT].surfaceA = SURFACE_WHEELBASE;
				// Delegate the adhesion of the wheel to the C implementation
				float adhesion = Automobile_WheelAdhesion(SurfaceTable_GetAdhesiveLimit(&(au->m_aWheelColPoints[CARWHEEL_FRONT_RIGHT])), traction, ed->m_status == STATUS_PLAYER,
					ed->m_status == STATUS_PLAYER ? SurfaceTable_GetWetMultiplier(au->m_aWheelColPoints[CARWHEEL_FRONT_RIGHT].surfaceB) : 1.0f);
				adhesion = RealisticWheelAdhesion(veh, CARWHEEL_FRONT_RIGHT, adhesion); // rouz edit (Claude)
				WheelState[CARWHEEL_FRONT_RIGHT] = au->m_aWheelState[CARWHEEL_FRONT_RIGHT];

				if(Damage_GetWheelStatus(&au->Damage, CARWHEEL_FRONT_RIGHT) == WHEEL_STATUS_BURST)
					Vehicle_ProcessWheel(veh, &wheelFwd, &wheelRight, &contactSpeeds[CARWHEEL_FRONT_RIGHT], &contactPoints[CARWHEEL_FRONT_RIGHT], au->m_nWheelsOnGround, fThrust, (brake*brakeBiasFront), (adhesion*tractionBiasFront*au->Damage.m_fWheelDamageEffect), CARWHEEL_FRONT_RIGHT, (&au->m_aWheelSpeed[CARWHEEL_FRONT_RIGHT]), (&WheelState[CARWHEEL_FRONT_RIGHT]), WHEEL_STATUS_BURST);
				else
					Vehicle_ProcessWheel(veh, &wheelFwd, &wheelRight, &contactSpeeds[CARWHEEL_FRONT_RIGHT], &contactPoints[CARWHEEL_FRONT_RIGHT], au->m_nWheelsOnGround, fThrust, (brake*brakeBiasFront), (adhesion*tractionBiasFront), CARWHEEL_FRONT_RIGHT, (&au->m_aWheelSpeed[CARWHEEL_FRONT_RIGHT]), (&WheelState[CARWHEEL_FRONT_RIGHT]), WHEEL_STATUS_OK);
			}
		}

		// Process front wheels off ground

		if(!(!!(vd->pHandling->Flags & HANDLING_IS_HELI))){
			if(au->m_aWheelTimer[CARWHEEL_FRONT_LEFT] <= 0.0f){
				// Delegate the speed of the wheel to the C implementation
				au->m_aWheelSpeed[CARWHEEL_FRONT_LEFT] = Automobile_FreeWheelSpeed(au->m_aWheelSpeed[CARWHEEL_FRONT_LEFT], acceleration, (mod_HandlingManager.HandlingData[vd->pHandling->nIdentifier].Transmission.nDriveType != 'R'), false);
				au->m_aWheelRotation[CARWHEEL_FRONT_LEFT] += au->m_aWheelSpeed[CARWHEEL_FRONT_LEFT];
			}
			if(au->m_aWheelTimer[CARWHEEL_FRONT_RIGHT] <= 0.0f){
				// Delegate the speed of the wheel to the C implementation
				au->m_aWheelSpeed[CARWHEEL_FRONT_RIGHT] = Automobile_FreeWheelSpeed(au->m_aWheelSpeed[CARWHEEL_FRONT_RIGHT], acceleration, (mod_HandlingManager.HandlingData[vd->pHandling->nIdentifier].Transmission.nDriveType != 'R'), false);
				au->m_aWheelRotation[CARWHEEL_FRONT_RIGHT] += au->m_aWheelSpeed[CARWHEEL_FRONT_RIGHT];
			}
		}
		}

		// Process rear wheels

		if(au->m_aWheelTimer[CARWHEEL_REAR_LEFT] > 0.0f || au->m_aWheelTimer[CARWHEEL_REAR_RIGHT] > 0.0f){
			CVector wheelFwd = FWD(veh);
			CVector wheelRight = RIGHT(veh);	// overwritten for resp. wheel

			float rearBrake = brake;
			float rearTraction = traction;
			if(vd->bIsHandbrakeOn){
#ifdef FIX_BUGS
				// Not sure if this is needed, but brake usually has timestep as a factor
				rearBrake = 20000.0f * Timer_GetTimeStepFix();
#else
				rearBrake = 20000.0f;
#endif
				if(fwdSpeed > 0.1f && vd->pHandling->Flags & HANDLING_HANDBRAKE_TYRE){
					au->m_fTireTemperature += 0.005*(*Timer_GetTimeStep());
					if(au->m_fTireTemperature > 2.0f)
						au->m_fTireTemperature = 2.0f;
				}
			}else if(au->m_doingBurnout && (mod_HandlingManager.HandlingData[vd->pHandling->nIdentifier].Transmission.nDriveType != 'F')){
				rearBrake = 0.0f;
				rearTraction = 0.0f;
				// BUG: missing timestep
				TurnForce(veh, contactPoints[CARWHEEL_REAR_LEFT], VScale(RIGHT(veh), -0.001f * ph->m_fTurnMass * vd->m_fSteerAngle)); // rouz edit (Claude)
			}else if(au->m_fTireTemperature > 1.0f){
				rearTraction *= au->m_fTireTemperature;
			}

			if(au->m_aWheelTimer[CARWHEEL_REAR_LEFT] > 0.0f){
				if((mod_HandlingManager.HandlingData[vd->pHandling->nIdentifier].Transmission.nDriveType != 'F'))
					fThrust = acceleration;
				else
					fThrust = 0.0f;

				// Delegate the directions of the wheel along the surface to the C implementation
				{
					CVector n0 = CVOf(au->m_aWheelColPoints[CARWHEEL_REAR_LEFT].normal);
					CVector fwdOut;
					Automobile_SurfaceWheelAxes(&wheelFwd, &n0, &fwdOut, &wheelRight);
					wheelFwd = V3(fwdOut.x, fwdOut.y, fwdOut.z);
				}

				au->m_aWheelColPoints[CARWHEEL_REAR_LEFT].surfaceA = SURFACE_WHEELBASE;
				// Delegate the adhesion of the wheel to the C implementation
				float adhesion = Automobile_WheelAdhesion(SurfaceTable_GetAdhesiveLimit(&(au->m_aWheelColPoints[CARWHEEL_REAR_LEFT])), rearTraction, ed->m_status == STATUS_PLAYER,
					ed->m_status == STATUS_PLAYER ? SurfaceTable_GetWetMultiplier(au->m_aWheelColPoints[CARWHEEL_REAR_LEFT].surfaceB) : 1.0f);
				adhesion = RealisticWheelAdhesion(veh, CARWHEEL_REAR_LEFT, adhesion); // rouz edit (Claude)
				WheelState[CARWHEEL_REAR_LEFT] = au->m_aWheelState[CARWHEEL_REAR_LEFT];

				if(Damage_GetWheelStatus(&au->Damage, CARWHEEL_REAR_LEFT) == WHEEL_STATUS_BURST)
					Vehicle_ProcessWheel(veh, &wheelFwd, &wheelRight, &contactSpeeds[CARWHEEL_REAR_LEFT], &contactPoints[CARWHEEL_REAR_LEFT], au->m_nWheelsOnGround, fThrust, (rearBrake*brakeBiasRear), (adhesion*tractionBiasRear*au->Damage.m_fWheelDamageEffect), CARWHEEL_REAR_LEFT, (&au->m_aWheelSpeed[CARWHEEL_REAR_LEFT]), (&WheelState[CARWHEEL_REAR_LEFT]), WHEEL_STATUS_BURST);
				else
					Vehicle_ProcessWheel(veh, &wheelFwd, &wheelRight, &contactSpeeds[CARWHEEL_REAR_LEFT], &contactPoints[CARWHEEL_REAR_LEFT], au->m_nWheelsOnGround, fThrust, (rearBrake*brakeBiasRear), (adhesion*tractionBiasRear), CARWHEEL_REAR_LEFT, (&au->m_aWheelSpeed[CARWHEEL_REAR_LEFT]), (&WheelState[CARWHEEL_REAR_LEFT]), WHEEL_STATUS_OK);
			}

#ifdef FIX_BUGS
			// Shouldn't we reset these after the left wheel?
			wheelFwd = FWD(veh);
			wheelRight = RIGHT(veh);	// actually useless
#endif

			if(au->m_aWheelTimer[CARWHEEL_REAR_RIGHT] > 0.0f){
				if((mod_HandlingManager.HandlingData[vd->pHandling->nIdentifier].Transmission.nDriveType != 'F'))
					fThrust = acceleration;
				else
					fThrust = 0.0f;

				// Delegate the directions of the wheel along the surface to the C implementation
				{
					CVector n0 = CVOf(au->m_aWheelColPoints[CARWHEEL_REAR_RIGHT].normal);
					CVector fwdOut;
					Automobile_SurfaceWheelAxes(&wheelFwd, &n0, &fwdOut, &wheelRight);
					wheelFwd = V3(fwdOut.x, fwdOut.y, fwdOut.z);
				}

				au->m_aWheelColPoints[CARWHEEL_REAR_RIGHT].surfaceA = SURFACE_WHEELBASE;
				// Delegate the adhesion of the wheel to the C implementation
				float adhesion = Automobile_WheelAdhesion(SurfaceTable_GetAdhesiveLimit(&(au->m_aWheelColPoints[CARWHEEL_REAR_RIGHT])), rearTraction, ed->m_status == STATUS_PLAYER,
					ed->m_status == STATUS_PLAYER ? SurfaceTable_GetWetMultiplier(au->m_aWheelColPoints[CARWHEEL_REAR_RIGHT].surfaceB) : 1.0f);
				adhesion = RealisticWheelAdhesion(veh, CARWHEEL_REAR_RIGHT, adhesion); // rouz edit (Claude)
				WheelState[CARWHEEL_REAR_RIGHT] = au->m_aWheelState[CARWHEEL_REAR_RIGHT];

				if(Damage_GetWheelStatus(&au->Damage, CARWHEEL_REAR_RIGHT) == WHEEL_STATUS_BURST)
					Vehicle_ProcessWheel(veh, &wheelFwd, &wheelRight, &contactSpeeds[CARWHEEL_REAR_RIGHT], &contactPoints[CARWHEEL_REAR_RIGHT], au->m_nWheelsOnGround, fThrust, (rearBrake*brakeBiasRear), (adhesion*tractionBiasRear*au->Damage.m_fWheelDamageEffect), CARWHEEL_REAR_RIGHT, (&au->m_aWheelSpeed[CARWHEEL_REAR_RIGHT]), (&WheelState[CARWHEEL_REAR_RIGHT]), WHEEL_STATUS_BURST);
				else
					Vehicle_ProcessWheel(veh, &wheelFwd, &wheelRight, &contactSpeeds[CARWHEEL_REAR_RIGHT], &contactPoints[CARWHEEL_REAR_RIGHT], au->m_nWheelsOnGround, fThrust, (rearBrake*brakeBiasRear), (adhesion*tractionBiasRear), CARWHEEL_REAR_RIGHT, (&au->m_aWheelSpeed[CARWHEEL_REAR_RIGHT]), (&WheelState[CARWHEEL_REAR_RIGHT]), WHEEL_STATUS_OK);
			}
		}

		// Delegate the temperature of the tyres to the C implementation
		au->m_fTireTemperature = Automobile_TireTemperature(au->m_fTireTemperature,
			au->m_doingBurnout && (mod_HandlingManager.HandlingData[vd->pHandling->nIdentifier].Transmission.nDriveType != 'F') &&
			(au->m_aWheelState[CARWHEEL_REAR_LEFT] == WHEEL_STATE_SPINNING || au->m_aWheelState[CARWHEEL_REAR_RIGHT] == WHEEL_STATE_SPINNING), (*Timer_GetTimeStep()));

		// Process rear wheels off ground

		if(!(!!(vd->pHandling->Flags & HANDLING_IS_HELI))){
			if(au->m_aWheelTimer[CARWHEEL_REAR_LEFT] <= 0.0f){
				// Delegate the speed of the wheel to the C implementation
				au->m_aWheelSpeed[CARWHEEL_REAR_LEFT] = Automobile_FreeWheelSpeed(au->m_aWheelSpeed[CARWHEEL_REAR_LEFT], acceleration, (mod_HandlingManager.HandlingData[vd->pHandling->nIdentifier].Transmission.nDriveType != 'F'), vd->bIsHandbrakeOn);
				au->m_aWheelRotation[CARWHEEL_REAR_LEFT] += au->m_aWheelSpeed[CARWHEEL_REAR_LEFT];
			}
			if(au->m_aWheelTimer[CARWHEEL_REAR_RIGHT] <= 0.0f){
				// Delegate the speed of the wheel to the C implementation
				au->m_aWheelSpeed[CARWHEEL_REAR_RIGHT] = Automobile_FreeWheelSpeed(au->m_aWheelSpeed[CARWHEEL_REAR_RIGHT], acceleration, (mod_HandlingManager.HandlingData[vd->pHandling->nIdentifier].Transmission.nDriveType != 'F'), vd->bIsHandbrakeOn);
				au->m_aWheelRotation[CARWHEEL_REAR_RIGHT] += au->m_aWheelSpeed[CARWHEEL_REAR_RIGHT];
			}
		}

		// Process front wheels on ground - second try

		if(rearWheelsFirst){
		if(au->m_aWheelTimer[CARWHEEL_FRONT_LEFT] > 0.0f || au->m_aWheelTimer[CARWHEEL_FRONT_RIGHT] > 0.0f){
			float s = Sin(vd->m_fSteerAngle);
			float c = Cos(vd->m_fSteerAngle);

			CVector wheelFwd, wheelRight, tmp;

			if(au->m_aWheelTimer[CARWHEEL_FRONT_LEFT] > 0.0f){
				if((mod_HandlingManager.HandlingData[vd->pHandling->nIdentifier].Transmission.nDriveType != 'R'))
					fThrust = acceleration;
				else
					fThrust = 0.0f;

				// Delegate the directions of the steered wheel to the C implementation
				{
					CVector fwd0 = FWD(veh);
					CVector n0 = CVOf(au->m_aWheelColPoints[CARWHEEL_FRONT_LEFT].normal);
					Automobile_SteeredWheelAxes(&fwd0, &n0, s, c, &wheelFwd, &wheelRight);
				}

				au->m_aWheelColPoints[CARWHEEL_FRONT_LEFT].surfaceA = SURFACE_WHEELBASE;
				// Delegate the adhesion of the wheel to the C implementation
				float adhesion = Automobile_WheelAdhesion(SurfaceTable_GetAdhesiveLimit(&(au->m_aWheelColPoints[CARWHEEL_FRONT_LEFT])), traction, ed->m_status == STATUS_PLAYER,
					ed->m_status == STATUS_PLAYER ? SurfaceTable_GetWetMultiplier(au->m_aWheelColPoints[CARWHEEL_FRONT_LEFT].surfaceB) : 1.0f);
				adhesion = RealisticWheelAdhesion(veh, CARWHEEL_FRONT_LEFT, adhesion); // rouz edit (Claude)
				WheelState[CARWHEEL_FRONT_LEFT] = au->m_aWheelState[CARWHEEL_FRONT_LEFT];

				if(Damage_GetWheelStatus(&au->Damage, CARWHEEL_FRONT_LEFT) == WHEEL_STATUS_BURST)
					Vehicle_ProcessWheel(veh, &wheelFwd, &wheelRight, &contactSpeeds[CARWHEEL_FRONT_LEFT], &contactPoints[CARWHEEL_FRONT_LEFT], au->m_nWheelsOnGround, fThrust, (brake*brakeBiasFront), (adhesion*tractionBiasFront*au->Damage.m_fWheelDamageEffect), CARWHEEL_FRONT_LEFT, (&au->m_aWheelSpeed[CARWHEEL_FRONT_LEFT]), (&WheelState[CARWHEEL_FRONT_LEFT]), WHEEL_STATUS_BURST);
				else
					Vehicle_ProcessWheel(veh, &wheelFwd, &wheelRight, &contactSpeeds[CARWHEEL_FRONT_LEFT], &contactPoints[CARWHEEL_FRONT_LEFT], au->m_nWheelsOnGround, fThrust, (brake*brakeBiasFront), (adhesion*tractionBiasFront), CARWHEEL_FRONT_LEFT, (&au->m_aWheelSpeed[CARWHEEL_FRONT_LEFT]), (&WheelState[CARWHEEL_FRONT_LEFT]), WHEEL_STATUS_OK);
			}

			if(au->m_aWheelTimer[CARWHEEL_FRONT_RIGHT] > 0.0f){
				if((mod_HandlingManager.HandlingData[vd->pHandling->nIdentifier].Transmission.nDriveType != 'R'))
					fThrust = acceleration;
				else
					fThrust = 0.0f;

				// Delegate the directions of the steered wheel to the C implementation
				{
					CVector fwd0 = FWD(veh);
					CVector n0 = CVOf(au->m_aWheelColPoints[CARWHEEL_FRONT_RIGHT].normal);
					Automobile_SteeredWheelAxes(&fwd0, &n0, s, c, &wheelFwd, &wheelRight);
				}

				au->m_aWheelColPoints[CARWHEEL_FRONT_RIGHT].surfaceA = SURFACE_WHEELBASE;
				// Delegate the adhesion of the wheel to the C implementation
				float adhesion = Automobile_WheelAdhesion(SurfaceTable_GetAdhesiveLimit(&(au->m_aWheelColPoints[CARWHEEL_FRONT_RIGHT])), traction, ed->m_status == STATUS_PLAYER,
					ed->m_status == STATUS_PLAYER ? SurfaceTable_GetWetMultiplier(au->m_aWheelColPoints[CARWHEEL_FRONT_RIGHT].surfaceB) : 1.0f);
				adhesion = RealisticWheelAdhesion(veh, CARWHEEL_FRONT_RIGHT, adhesion); // rouz edit (Claude)
				WheelState[CARWHEEL_FRONT_RIGHT] = au->m_aWheelState[CARWHEEL_FRONT_RIGHT];

				if(Damage_GetWheelStatus(&au->Damage, CARWHEEL_FRONT_RIGHT) == WHEEL_STATUS_BURST)
					Vehicle_ProcessWheel(veh, &wheelFwd, &wheelRight, &contactSpeeds[CARWHEEL_FRONT_RIGHT], &contactPoints[CARWHEEL_FRONT_RIGHT], au->m_nWheelsOnGround, fThrust, (brake*brakeBiasFront), (adhesion*tractionBiasFront*au->Damage.m_fWheelDamageEffect), CARWHEEL_FRONT_RIGHT, (&au->m_aWheelSpeed[CARWHEEL_FRONT_RIGHT]), (&WheelState[CARWHEEL_FRONT_RIGHT]), WHEEL_STATUS_BURST);
				else
					Vehicle_ProcessWheel(veh, &wheelFwd, &wheelRight, &contactSpeeds[CARWHEEL_FRONT_RIGHT], &contactPoints[CARWHEEL_FRONT_RIGHT], au->m_nWheelsOnGround, fThrust, (brake*brakeBiasFront), (adhesion*tractionBiasFront), CARWHEEL_FRONT_RIGHT, (&au->m_aWheelSpeed[CARWHEEL_FRONT_RIGHT]), (&WheelState[CARWHEEL_FRONT_RIGHT]), WHEEL_STATUS_OK);
			}
		}

		// Process front wheels off ground

		if (!(!!(vd->pHandling->Flags & HANDLING_IS_HELI))) {
			if(au->m_aWheelTimer[CARWHEEL_FRONT_LEFT] <= 0.0f){
				// Delegate the speed of the wheel to the C implementation
				au->m_aWheelSpeed[CARWHEEL_FRONT_LEFT] = Automobile_FreeWheelSpeed(au->m_aWheelSpeed[CARWHEEL_FRONT_LEFT], acceleration, (mod_HandlingManager.HandlingData[vd->pHandling->nIdentifier].Transmission.nDriveType != 'R'), false);
				au->m_aWheelRotation[CARWHEEL_FRONT_LEFT] += au->m_aWheelSpeed[CARWHEEL_FRONT_LEFT];
			}
			if(au->m_aWheelTimer[CARWHEEL_FRONT_RIGHT] <= 0.0f){
				// Delegate the speed of the wheel to the C implementation
				au->m_aWheelSpeed[CARWHEEL_FRONT_RIGHT] = Automobile_FreeWheelSpeed(au->m_aWheelSpeed[CARWHEEL_FRONT_RIGHT], acceleration, (mod_HandlingManager.HandlingData[vd->pHandling->nIdentifier].Transmission.nDriveType != 'R'), false);
				au->m_aWheelRotation[CARWHEEL_FRONT_RIGHT] += au->m_aWheelSpeed[CARWHEEL_FRONT_RIGHT];
			}
		}
		}

		// Delegate the heights of the wheels to the C implementation
		for(i = 0; i < 4; i++)
			au->m_aWheelPosition[i] = Automobile_WheelPosition(colModel->lines[i].p0.z, au->m_aSuspensionSpringRatio[i], au->m_aSuspensionSpringLength[i], ed->m_modelIndex == MI_VOODOO && vd->bUsingSpecialColModel, au->m_aWheelPosition[i]);
		for(i = 0; i < 4; i++)
			au->m_aWheelState[i] = WheelState[i];
		if(vd->m_fGasPedal < 0.0f){
			if(au->m_aWheelState[CARWHEEL_REAR_LEFT] == WHEEL_STATE_SPINNING)
				au->m_aWheelState[CARWHEEL_REAR_LEFT] = WHEEL_STATE_NORMAL;
			if(au->m_aWheelState[CARWHEEL_REAR_RIGHT] == WHEEL_STATE_SPINNING)
				au->m_aWheelState[CARWHEEL_REAR_RIGHT] = WHEEL_STATE_NORMAL;
		}

		// Process horn

		if(ed->m_status != STATUS_PLAYER){
			if(!IsAlarmOn((CVehicle*)veh))
				Automobile_ReduceHornCounter(VEH(veh));
		}else{
			if(Vehicle_UsesSiren(veh)){
				if(Pads[0].bHornHistory[Pads[0].iCurrHornHistory]){
					if(Pads[0].bHornHistory[(Pads[0].iCurrHornHistory+PAD_HORNHISTORY_SIZE-1) % PAD_HORNHISTORY_SIZE] &&
					   Pads[0].bHornHistory[(Pads[0].iCurrHornHistory+PAD_HORNHISTORY_SIZE-2) % PAD_HORNHISTORY_SIZE])
						vd->m_nCarHornTimer = 1;
					else
						vd->m_nCarHornTimer = 0;
				}else if(Pads[0].bHornHistory[(Pads[0].iCurrHornHistory+PAD_HORNHISTORY_SIZE-1) % PAD_HORNHISTORY_SIZE] &&
				         !Pads[0].bHornHistory[(Pads[0].iCurrHornHistory+1) % PAD_HORNHISTORY_SIZE]){
					vd->m_nCarHornTimer = 0;
					vd->m_bSirenOrAlarm = !vd->m_bSirenOrAlarm;
				}else
					vd->m_nCarHornTimer = 0;
			}else if(ed->m_modelIndex != MI_VOODOO && !Vehicle_bCheat3 && !carHasNitro){
				if(!IsAlarmOn((CVehicle*)veh)){
					if(Pad_GetHorn(&Pads[0]))
						vd->m_nCarHornTimer = 1;
					else
						vd->m_nCarHornTimer = 0;
				}
			}
		}

		// Flying

		bool playRotorSound = false;
		bool isPlane = ed->m_modelIndex == MI_DODO || Vehicle_bAllDodosCheat;
#ifdef FIX_BUGS
		isPlane = isPlane && !(!!(vd->pHandling->Flags & HANDLING_IS_HELI));
#endif
		if(ed->m_status != STATUS_PLAYER && ed->m_status != STATUS_PLAYER_REMOTE && ed->m_status != STATUS_PHYSICS){
			if((!!(vd->pHandling->Flags & HANDLING_IS_HELI))){
				vd->bEngineOn = false;
				// Delegate the slowing of the rotor to the C implementation
				au->m_aWheelSpeed[1] = VehicleLogic_DecayToZero(au->m_aWheelSpeed[1], 0.0005f);
				if(ed->m_modelIndex != MI_RCRAIDER && ed->m_modelIndex != MI_RCGOBLIN)
					if(au->m_aWheelSpeed[1] < 0.154f && au->m_aWheelSpeed[1] > 0.0044f)
						playRotorSound = true;
			}
		}else if(isPlane && VMag(PVEC(ph->m_vecMoveSpeed)) > 0.0f && (*Timer_GetTimeStep()) > 0.0f){
			if(ed->m_modelIndex == MI_DODO)
				Vehicle_FlyingControl(veh, FLIGHT_MODEL_DODO);
			else
				Vehicle_FlyingControl(veh, FLIGHT_MODEL_PLANE);
		}else if(ed->m_modelIndex == MI_RCBARON){
			Vehicle_FlyingControl(veh, FLIGHT_MODEL_RCPLANE);
		}else if((!!(vd->pHandling->Flags & HANDLING_IS_HELI)) || bAllCarCheat){
#ifdef RESTORE_ALLCARSHELI_CHEAT
			if (bAllCarCheat)
				Vehicle_FlyingControl(veh, FLIGHT_MODEL_HELI);
			else
#endif
			{
				// Speed up rotor
				if (au->m_aWheelSpeed[1] < 0.22f && !ph->bIsInWater) {
					if (ed->m_modelIndex == MI_RCRAIDER || ed->m_modelIndex == MI_RCGOBLIN)
						au->m_aWheelSpeed[1] += 0.003f;
					else
						au->m_aWheelSpeed[1] += 0.001f;
				}

				// Fly
				if (au->m_aWheelSpeed[1] > 0.15f) {
					if (ed->m_modelIndex == MI_RCRAIDER || ed->m_modelIndex == MI_RCGOBLIN)
						Vehicle_FlyingControl(veh, FLIGHT_MODEL_RCHELI);
					else if (au->m_nWheelsOnGround < 4 && !(ed->m_modelIndex == MI_SEASPAR && ed->bTouchingWater) ||
						Pad_GetAccelerate(Pad_GetPad(0)) != 0 ||
#ifndef FREE_CAM
						Pad_GetCarGunUpDown(Pad_GetPad(0)) > 1.0f ||
#else
						((!Camera_bFreeCam || (Camera_bFreeCam && !Input_affectedByController)) && Pad_GetCarGunUpDown(Pad_GetPad(0)) > 1.0f) || // rouz edit (ChatGPT)
#endif
						VehicleLogic_AnySpeedAbove(PVEC(ph->m_vecMoveSpeed).x, PVEC(ph->m_vecMoveSpeed).y, PVEC(ph->m_vecMoveSpeed).z, 0.02f)) // Delegated to the C implementation
						Vehicle_FlyingControl(veh, FLIGHT_MODEL_HELI);
				}
			}

			// Blade collision
			if(au->m_aWheelSpeed[1] > 0.015f && au->m_aCarNodes[CAR_BONNET]){
				CMatrix mat = { 0 };
				Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_BONNET]), false);
				if(ed->m_modelIndex == MI_RCRAIDER || ed->m_modelIndex == MI_RCGOBLIN)
					Vehicle_DoBladeCollision(veh, (MPOS(mat)), MAT(veh), ROTOR_TOP, 0.72f, 0.9f);
				else if(ed->m_modelIndex == MI_SPARROW || ed->m_modelIndex == MI_SEASPAR)
					Vehicle_DoBladeCollision(veh, (MPOS(mat)), MAT(veh), ROTOR_TOP, 5.15f, 0.8f);
				else if(ed->m_modelIndex == MI_HUNTER)
					Vehicle_DoBladeCollision(veh, (MPOS(mat)), MAT(veh), ROTOR_TOP, 6.15f, 0.5f);
				else
					Vehicle_DoBladeCollision(veh, (MPOS(mat)), MAT(veh), ROTOR_TOP, 6.15f, 1.0f);
			}

			// Heli weapons
			if(ed->m_modelIndex == MI_HUNTER && ed->m_status == STATUS_PLAYER){
				// Hunter rockets
				if(Pad_CarGunJustDown(Pad_GetPad(0)) && (*Timer_GetTimeInMilliseconds()) > vd->m_nGunFiringTime+350){
					CWeaponData gun; Weapon_Initialise(&gun, WEAPONTYPE_ROCKETLAUNCHER, 100); // rouz edit (Claude)
					// Delegate the lead of the rockets to the C implementation
					CVector rocketLead;
					Automobile_RocketLead(VDot(PVEC(ph->m_vecMoveSpeed), FWD(veh)), &FWD(veh), (*Timer_GetTimeStep()), &rocketLead);
					CVector source = vecHunterRocketPos;
					source = VAdd(MMulV(MAT(veh), source), V3(rocketLead.x, rocketLead.y, rocketLead.z)); // rouz edit (Claude)
					Weapon_FireProjectile(&gun, (CEntity*)veh, (&source), 0.0f);

					source = vecHunterRocketPos;
					source.x = -source.x;
					source = VAdd(MMulV(MAT(veh), source), V3(rocketLead.x, rocketLead.y, rocketLead.z)); // rouz edit (Claude)
					Weapon_FireProjectile(&gun, (CEntity*)veh, (&source), 0.0f);

					Stats_RoundsFiredByPlayer++;
					DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);
					vd->m_nGunFiringTime = (*Timer_GetTimeInMilliseconds());
				// Hunter gun
				}else if(Pad_GetHandBrake(Pad_GetPad(0)) && (*Timer_GetTimeInMilliseconds()) > vd->m_nGunFiringTime+60){
					CWeaponData gun; Weapon_Initialise(&gun, WEAPONTYPE_HELICANNON, 5000); // rouz edit (Claude)
					CVector source = vecHunterGunPos;
					source = VAdd(MMulV(MAT(veh), source), VScale(PVEC(ph->m_vecMoveSpeed), (*Timer_GetTimeStep()))); // rouz edit (Claude)
					Weapon_FireInstantHit(&gun, (CEntity*)veh, (&source));
					Weapon_AddGunshell(&gun, (CEntity*)veh, source, V2(0.0f, 0.1f), 0.025f);
					Stats_RoundsFiredByPlayer++;
					DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);
					vd->m_nGunFiringTime = (*Timer_GetTimeInMilliseconds());
				}
			}else if(ed->m_modelIndex == MI_SEASPAR && ed->m_status == STATUS_PLAYER){
				// Sea sparrow gun
				if(Pad_GetHandBrake(Pad_GetPad(0)) && (*Timer_GetTimeInMilliseconds()) > vd->m_nGunFiringTime+40){
					CWeaponData gun; Weapon_Initialise(&gun, WEAPONTYPE_M4, 5000); // rouz edit (Claude)
					CVector source = vecSeaSparrowGunPos;
					source = VAdd(MMulV(MAT(veh), source), VScale(PVEC(ph->m_vecMoveSpeed), (*Timer_GetTimeStep()))); // rouz edit (Claude)
					Weapon_FireInstantHit(&gun, (CEntity*)veh, (&source));
					Weapon_AddGunshell(&gun, (CEntity*)veh, source, V2(0.0f, 0.1f), 0.025f);
					Stats_RoundsFiredByPlayer++;
					DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);
					vd->m_nGunFiringTime = (*Timer_GetTimeInMilliseconds());
				}
			}

			if(ed->m_modelIndex != MI_RCRAIDER && ed->m_modelIndex != MI_RCGOBLIN)
				if(au->m_aWheelSpeed[1] < 0.154f && au->m_aWheelSpeed[1] > 0.0044f)
					playRotorSound = true;
		}

		// Play rotor sound
		if(playRotorSound && au->m_aCarNodes[CAR_BONNET]){
			CVector camDist = VSub((*Camera_GetPositionPtr()), POS(veh)); // rouz edit (Claude)
			float distSq = VMagSqr(camDist);
			// Delegate the rotor sound check to the C implementation
			if(Automobile_RotorSoundCheck(distSq, au->m_fPropellerRotation, au->m_aWheelRotation[1])){
				CMatrix mat = { 0 };
				Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_BONNET]), false);
				CVector blade = MRIGHT(mat);
				blade = MatTimes3x3(veh, blade);
				// Delegate the distance to the C implementation
				camDist = VDiv(camDist, Automobile_SafeDistance(distSq)); // rouz edit (Claude)
				if(Automobile_RotorBladeInLine(VDot(camDist, blade), HELI_ROTOR_DOTPROD_LIMIT)){
					DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_HELI_BLADE, 0.0f);
					au->m_fPropellerRotation = au->m_aWheelRotation[1];
				}
			}
		}
	}



	// Process car on fire
	// A similar calculation of damagePos is done elsewhere for smoke

	uint8 engineStatus = Damage_GetEngineStatus(&au->Damage);
	CVector damagePos = ((VehicleModelInfoC*)ModelRegistry_Get(ed->m_modelIndex))->m_positions[CAR_POS_HEADLIGHTS]; // rouz edit (ChatGPT)

	switch(Damage_GetDoorStatus(&au->Damage, DOOR_BONNET)){
	case DOOR_STATUS_OK:
	case DOOR_STATUS_SMASHED:
		// Bonnet is still there, smoke comes out at the edge
		damagePos = VAdd(damagePos, vecDAMAGE_ENGINE_POS_SMALL); // rouz edit (Claude)
		break;
	case DOOR_STATUS_SWINGING:
	case DOOR_STATUS_MISSING:
		// Bonnet is gone, smoke comes out at the engine
		damagePos = VAdd(damagePos, vecDAMAGE_ENGINE_POS_BIG); // rouz edit (Claude)
		break;
	}

	// move fire forward if in first person
	if(veh == FindPlayerVehicle() && Camera_GetLookingForwardFirstPerson())
		if(vd->m_fHealth < 250.0f && ed->m_status != STATUS_WRECKED){
			if(ed->m_modelIndex == MI_FIRETRUCK)
				damagePos = VAdd(damagePos, V3(0.0f, 3.0f, -0.2f)); // rouz edit (Claude)
			else
				damagePos = VAdd(damagePos, V3(0.0f, 1.2f, -0.8f)); // rouz edit (Claude)
		}

	damagePos = MMulV(MAT(veh), damagePos); // rouz edit (Claude)
	damagePos.z += 0.15f;

	if(vd->m_fHealth < 250.0f && ed->m_status != STATUS_WRECKED){
		// Car is on fire

		Particle_AddParticle(PARTICLE_CARFLAME, &damagePos, VTMP(V3(0.0f, 0.0f, General_GetRandomNumberInRangeFloat(0.01125f, 0.09f))), nil, 0.63f, 0, 0, 0, 0);

		CVector coors = damagePos;
		coors.x += General_GetRandomNumberInRangeFloat(-0.5625f, 0.5625f),
		coors.y += General_GetRandomNumberInRangeFloat(-0.5625f, 0.5625f),
		coors.z += General_GetRandomNumberInRangeFloat(0.5625f, 2.25f);
		Particle_AddParticle(PARTICLE_CARFLAME_SMOKE, &coors, VTMP(V3(0.0f, 0.0f, 0.0f)), nil, 0.0f, 0, 0, 0, 0);

		Particle_AddParticle(PARTICLE_ENGINE_SMOKE2, &damagePos, VTMP(V3(0.0f, 0.0f, 0.0f)), nil, 0.5f, 0, 0, 0, 0);

		// Blow up car after 5 seconds
		au->m_fFireBlowUpTimer += Timer_GetTimeStepInMilliseconds();
		if(au->m_fFireBlowUpTimer > 5000.0f)
			Automobile_BlowUpCar(veh, (CEntity*)au->m_pSetOnFireEntity);
	}else
		au->m_fFireBlowUpTimer = 0.0f;

	// Decrease car health if engine is damaged badly
	if(engineStatus > ENGINE_STATUS_ON_FIRE && vd->m_fHealth > 250.0f)
		vd->m_fHealth -= 2.0f;

	Vehicle_ProcessDelayedExplosion(veh);


	if(vd->m_bSirenOrAlarm && ((*Timer_GetFrameCounter())&7) == 5 &&
	   Vehicle_UsesSiren(veh) && ed->m_modelIndex != MI_MRWHOOP)
		CarAI_MakeWayForCarWithSiren(veh);


	// Find out how much to shake the pad depending on suspension and ground surface

	float suspShake = 0.0f;
	float surfShake = 0.0f;
	float speedsq = VMagSqr(PVEC(ph->m_vecMoveSpeed));
	for(i = 0; i < 4; i++){
		float suspChange = au->m_aSuspensionSpringRatioPrev[i] - au->m_aSuspensionSpringRatio[i];
		if(suspChange > 0.3f && !drivingInSand && speedsq > SQR(0.2f)){
			if(Damage_GetWheelStatus(&au->Damage, i) == WHEEL_STATUS_BURST)
				DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_JUMP_2, suspChange);
			else
				DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_JUMP, suspChange);
			if(suspChange > suspShake)
				suspShake = suspChange;
		}

		// Delegate the shake from the surface to the C implementation
		surfShake = Automobile_SurfaceShake(au->m_aWheelColPoints[i].surfaceB, surfShake);

		if(veh == FindPlayerVehicle())
// BUG: this only observes one of the wheels
			TheCamera.m_bVehicleSuspenHigh = General_AbsAbove(suspChange, 0.05f);

		au->m_aSuspensionSpringRatioPrev[i] = au->m_aSuspensionSpringRatio[i];
		au->m_aSuspensionSpringRatio[i] = 1.0f;
	}

	// Shake pad

	if(!drivingInSand && (suspShake > 0.0f || surfShake > 0.0f) && ed->m_status == STATUS_PLAYER){
		float speed = VMagSqr(PVEC(ph->m_vecMoveSpeed));
		if(speed > sq(0.1f)){
			speed = Sqrt(speed);
			if(suspShake > 0.0f){
				uint8 freq = Automobile_PadShakeFrequency(suspShake, speed, ph->m_fMass, 100.0f, 250.0f);
				Pad_StartShake(Pad_GetPad(0), (20000.0f*(*Timer_GetTimeStep())/freq), freq);
			}else{
				uint8 freq = Automobile_PadShakeFrequency(surfShake, speed, ph->m_fMass, 40.0f, 150.0f);
				Pad_StartShake(Pad_GetPad(0), (5000.0f*(*Timer_GetTimeStep())/freq), freq);
			}
		}
	}

	vd->bVehicleColProcessed = false;
	vd->bAudioChangingGear = false;

	if(!vd->bWarnedPeds && Vehicle_GetAppearance(veh) != VEHICLE_APPEARANCE_HELI && Vehicle_GetAppearance(veh) != VEHICLE_APPEARANCE_PLANE)
		CarCtrl_ScanForPedDanger(veh);


	// Turn around at the edge of the world
	// TODO: make the numbers defines

	// rouz edit, world edge bounce disabled
	/*float heading;
	if(GetPosition().x > 1950.0f-400.0f){
		if(m_vecMoveSpeed.x > 0.0f)
			m_vecMoveSpeed.x *= -1.0f;
		heading = GetForward().Heading();
		if(heading > 0.0f)	// going west
			SetHeading(-heading);
	}else if(GetPosition().x < -1950.0f-400.0f){
		if(m_vecMoveSpeed.x < 0.0f)
			m_vecMoveSpeed.x *= -1.0f;
		heading = GetForward().Heading();
		if(heading < 0.0f)	// going east
			SetHeading(-heading);
	}
	if(GetPosition().y > 1950.0f){
		if(m_vecMoveSpeed.y > 0.0f)
			m_vecMoveSpeed.y *= -1.0f;
		heading = GetForward().Heading();
		if(heading < HALFPI && heading > 0.0f)
			SetHeading(PI-heading);
		else if(heading > -HALFPI && heading < 0.0f)
			SetHeading(-PI-heading);
	}else if(GetPosition().y < -1950.0f){
		if(m_vecMoveSpeed.y < 0.0f)
			m_vecMoveSpeed.y *= -1.0f;
		heading = GetForward().Heading();
		if(heading > HALFPI)
			SetHeading(PI-heading);
		else if(heading < -HALFPI)
			SetHeading(-PI-heading);
	}*/

	if(ph->bInfiniteMass){
		PVEC(ph->m_vecMoveSpeed) = V3(0.0f, 0.0f, 0.0f);
		PVEC(ph->m_vecTurnSpeed) = V3(0.0f, 0.0f, 0.0f);
		PVEC(ph->m_vecMoveFriction) = V3(0.0f, 0.0f, 0.0f);
		PVEC(ph->m_vecTurnFriction) = V3(0.0f, 0.0f, 0.0f);
	}else if(!skipPhysics &&
	         (vd->m_fGasPedal == 0.0f && brake == 0.0f || ed->m_status == STATUS_WRECKED)){
		// Delegate the check that the vehicle is nearly still to the C implementation
		if(VehicleLogic_AllSpeedsBelow(PVEC(ph->m_vecMoveSpeed).x, PVEC(ph->m_vecMoveSpeed).y, PVEC(ph->m_vecMoveSpeed).z, 0.005f) &&
		   !(ph->m_fDamageImpulse > 0.0f && ph->m_pDamageEntity == (CEntity*)FindPlayerPed()) &&
		   (au->m_aSuspensionSpringRatioPrev[0] < 1.0f || au->m_aSuspensionSpringRatioPrev[1] < 1.0f ||
		    au->m_aSuspensionSpringRatioPrev[2] < 1.0f || au->m_aSuspensionSpringRatioPrev[3] < 1.0f)){
			PVEC(ph->m_vecMoveSpeed) = V3(0.0f, 0.0f, 0.0f);
			PVEC(ph->m_vecTurnSpeed).z = 0.0f;
		}
	}

	if((!!(vd->pHandling->Flags & HANDLING_IS_HELI)) && au->bHeliDestroyed && !ed->bRenderScorched){
		Physical_ApplyMoveForce(PHYS(veh), 0.0f, 0.0f, -2.0f*(*Timer_GetTimeStep()));
		PVEC(ph->m_vecTurnSpeed).z += -0.002f*(*Timer_GetTimeStep());
		PVEC(ph->m_vecTurnSpeed).x += -0.0002f*(*Timer_GetTimeStep());

		RwRGBA col = { 84, 84, 84, 255 };
		Particle_AddParticleColour(PARTICLE_ENGINE_SMOKE, VTMP(MMulV(MAT(veh), V3(0.0f, 0.0f, -10.0f))), VTMP(V3(0.0f, 0.0f, 0.0f)), nil, 0.7f, (const CRGBA*)&col, 0, 0, 0, 3000); // rouz edit (Claude)

		if(World_TestSphereAgainstWorld(POS(veh), 10.0f, (CEntity*)veh, true, false, false, false, false, false) ||
		   POS(veh).z < 6.0f)
			if(!ed->bRenderScorched){	// we already know this is true...
				Explosion_AddNative((CEntity*)veh, (CEntity*)nil, EXPLOSION_CAR, &POS(veh), COLLISION_POINT_REF(POS(veh)), 0, true, -1.0f);
				ed->bRenderScorched = true;
			}
	}
}

#pragma optimize("", on)

void
Automobile_Teleport(CVehicle *veh, CVector pos)
{
	CPhysicalData *ph = PHYS(veh);
	World_Remove((CEntity*)veh);

	(POS(veh) = pos);
	Placeable_SetOrientation(Entity_GetPlaceable((CEntity*)veh), 0.0f, 0.0f, 0.0f);
	(PVEC(ph->m_vecMoveSpeed) = V3(0.0f, 0.0f, 0.0f));
	(PVEC(ph->m_vecTurnSpeed) = V3(0.0f, 0.0f, 0.0f));

	Automobile_ResetSuspension(AUTO(veh));

	World_Add((CEntity*)veh);
}

void
Automobile_PreRender(CVehicle *veh)
{
	CAutomobileData *au = AUTO(veh);
	CVehicleData *vd = VEH(veh);
	CPhysicalData *ph = PHYS(veh);
	CEntityData *ed = ENT(veh);
	int i, j, n;
	VehicleModelInfoC *mi = (VehicleModelInfoC*)ModelRegistry_Get(ed->m_modelIndex); // rouz edit (ChatGPT)

	if(ed->m_modelIndex == MI_RHINO && au->m_aCarNodes[CAR_WINDSCREEN]){
		// Rotate Rhino turret
		CMatrix m = { 0 };
		CVector p;
		Matrix_Attach(&m, RwFrameGetMatrix(au->m_aCarNodes[CAR_WINDSCREEN]), false);
		p = MPOS(m);
		MatSetRotateZ(&m, au->m_fCarGunLR);
		MatTranslate(&m, p);
		Matrix_UpdateRW(&m);
	}

	if(ed->m_modelIndex == MI_RCBANDIT){
		CVector pos = MMulV(MAT(veh), V3(0.218f, -0.444f, 0.391f)); // rouz edit (Claude)
		// Register the C antenna with typed vector copies
		Antennas_RegisterOne((uintptr)veh, Antennas_BackendVector(&UP(veh)), Antennas_BackendVector(&pos), 1.0f);
	}

	float fwdSpeed = VDot(PVEC(ph->m_vecMoveSpeed), FWD(veh))*180.0f;


	// Wheel particles

	if(ed->m_modelIndex == MI_DODO || Vehicle_GetAppearance(veh) != VEHICLE_APPEARANCE_CAR){
		; // nothing
	}else if(ed->m_modelIndex == MI_RCBANDIT){
		for(i = 0; i < 4; i++){
			// Game has same code three times here
			switch(au->m_aWheelState[i]){
			case WHEEL_STATE_SPINNING: case WHEEL_STATE_SKIDDING: case WHEEL_STATE_FIXED: Particle_AddParticle(PARTICLE_RUBBER_SMOKE, VTMP(VAdd(CVOf(au->m_aWheelColPoints[i].point), V3(0.0f, 0.0f, 0.05f))), VTMP(V3(0.0f, 0.0f, 0.0f)), nil, 0.1f, 0, 0, 0, 0); // rouz edit (Claude)
				break;
			default: break;
			}
		}
	}else{
		if(ed->m_status == STATUS_SIMPLE){
			CMatrix mat = { 0 };
			CVector pos;

			Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_WHEEL_RB]), false);
			pos = MPOS(mat);
			pos.z = 1.5f*au->m_aWheelPosition[CARWHEEL_REAR_RIGHT];
			au->m_aWheelColPoints[CARWHEEL_REAR_RIGHT].point = ToCV(MMulV(MAT(veh), pos)); // rouz edit (Claude)
			au->m_aWheelColPoints[CARWHEEL_REAR_RIGHT].surfaceB = SURFACE_DEFAULT;

			Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_WHEEL_LB]), false);
			pos = MPOS(mat);
			pos.z = 1.5f*au->m_aWheelPosition[CARWHEEL_REAR_LEFT];
			au->m_aWheelColPoints[CARWHEEL_REAR_LEFT].point = ToCV(MMulV(MAT(veh), pos)); // rouz edit (Claude)
			au->m_aWheelColPoints[CARWHEEL_REAR_LEFT].surfaceB = SURFACE_DEFAULT;

			Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_WHEEL_RF]), false);
			pos = MPOS(mat);
			pos.z = 1.5f*au->m_aWheelPosition[CARWHEEL_FRONT_RIGHT];
			au->m_aWheelColPoints[CARWHEEL_FRONT_RIGHT].point = ToCV(MMulV(MAT(veh), pos)); // rouz edit (Claude)
			au->m_aWheelColPoints[CARWHEEL_FRONT_RIGHT].surfaceB = SURFACE_DEFAULT;

			Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_WHEEL_LF]), false);
			pos = MPOS(mat);
			pos.z = 1.5f*au->m_aWheelPosition[CARWHEEL_FRONT_LEFT];
			au->m_aWheelColPoints[CARWHEEL_FRONT_LEFT].point = ToCV(MMulV(MAT(veh), pos)); // rouz edit (Claude)
			au->m_aWheelColPoints[CARWHEEL_FRONT_LEFT].surfaceB = SURFACE_DEFAULT;
		}

		int drawParticles = Automobile_SpeedBelow(fwdSpeed, 90.0f);
		if(ed->m_status == STATUS_SIMPLE || ed->m_status == STATUS_PHYSICS ||
		   ed->m_status == STATUS_PLAYER || ed->m_status == STATUS_PLAYER_PLAYBACKFROMBUFFER){
			bool rearSkidding = false;
			if(au->m_aWheelState[CARWHEEL_REAR_LEFT] == WHEEL_STATE_SKIDDING ||
			   au->m_aWheelState[CARWHEEL_REAR_RIGHT] == WHEEL_STATE_SKIDDING)
				rearSkidding = true;

			for(i = 0; i < 4; i++){
				if(au->m_aSuspensionSpringRatioPrev[i] < 1.0f && au->m_aWheelColPoints[i].surfaceB != SURFACE_WATER)
				switch(au->m_aWheelState[i]){
				case WHEEL_STATE_SPINNING:
					if(Automobile_AddWheelDirtAndWater(veh, (&au->m_aWheelColPoints[i]), drawParticles)){
						Particle_AddParticle(PARTICLE_BURNINGRUBBER_SMOKE, VTMP(VAdd(CVOf(au->m_aWheelColPoints[i].point), V3(0.0f, 0.0f, 0.25f))), VTMP(V3(0.0f, 0.0f, 0.0f)), nil, 0.0f, 0, 0, 0, 0); // rouz edit (Claude)

						Particle_AddParticle(PARTICLE_BURNINGRUBBER_SMOKE, VTMP(VAdd(CVOf(au->m_aWheelColPoints[i].point), V3(0.0f, 0.0f, 0.25f))), VTMP(V3(0.0f, 0.0f, 0.05f)), nil, 0.0f, 0, 0, 0, 0); // rouz edit (Claude)
					}

					Particle_AddParticle(PARTICLE_RUBBER_SMOKE, VTMP(VAdd(CVOf(au->m_aWheelColPoints[i].point), V3(0.0f, 0.0f, 0.25f))), VTMP(V3(0.0f, 0.0f, 0.0f)), nil, 0.0f, 0, 0, 0, 0); // rouz edit (Claude)

					if(au->m_aWheelTimer[i] > 0.0f)
						// Enter the C skidmark algorithm with the original owner expressions
						Skidmarks_RegisterOneType((uintptr)veh + i, VTMP(CVOf(au->m_aWheelColPoints[i].point)),
							FWD(veh).x, FWD(veh).y,
							au->m_aWheelSkidmarkType[i], &au->m_aWheelSkidmarkBloody[i]);
					break;

				case WHEEL_STATE_SKIDDING:
					if(i == CARWHEEL_REAR_LEFT || i == CARWHEEL_REAR_RIGHT || rearSkidding){
						// same as below

						if(Automobile_SpeedAbove(fwdSpeed, 5.0f)){
							Automobile_AddWheelDirtAndWater(veh, (&au->m_aWheelColPoints[i]), drawParticles);

							Particle_AddParticle(PARTICLE_RUBBER_SMOKE, VTMP(VAdd(CVOf(au->m_aWheelColPoints[i].point), V3(0.0f, 0.0f, 0.25f))), VTMP(V3(0.0f, 0.0f, 0.0f)), nil, 0.0f, 0, 0, 0, 0); // rouz edit (Claude)
						}

						if(au->m_aWheelTimer[i] > 0.0f)
							// Enter the C skidmark algorithm with the original owner expressions
							Skidmarks_RegisterOneType((uintptr)veh + i, VTMP(CVOf(au->m_aWheelColPoints[i].point)),
								FWD(veh).x, FWD(veh).y,
								au->m_aWheelSkidmarkType[i], &au->m_aWheelSkidmarkBloody[i]);
					}
					break;

				case WHEEL_STATE_FIXED:
					if(Automobile_SpeedAbove(fwdSpeed, 5.0f)){
						Automobile_AddWheelDirtAndWater(veh, (&au->m_aWheelColPoints[i]), drawParticles);

						Particle_AddParticle(PARTICLE_RUBBER_SMOKE, VTMP(VAdd(CVOf(au->m_aWheelColPoints[i].point), V3(0.0f, 0.0f, 0.25f))), VTMP(V3(0.0f, 0.0f, 0.0f)), nil, 0.0f, 0, 0, 0, 0); // rouz edit (Claude)
					}

					if(au->m_aWheelTimer[i] > 0.0f)
						// Enter the C skidmark algorithm with the original owner expressions
						Skidmarks_RegisterOneType((uintptr)veh + i, VTMP(CVOf(au->m_aWheelColPoints[i].point)),
							FWD(veh).x, FWD(veh).y,
							au->m_aWheelSkidmarkType[i], &au->m_aWheelSkidmarkBloody[i]);
					break;

				default:
					if(Automobile_SpeedAbove(fwdSpeed, 5.0f))
						Automobile_AddWheelDirtAndWater(veh, (&au->m_aWheelColPoints[i]), drawParticles);
					if((au->m_aWheelSkidmarkBloody[i] || au->m_aWheelSkidmarkUnk[i]) && au->m_aWheelTimer[i] > 0.0f)
						// Enter the C skidmark algorithm with the original owner expressions
						Skidmarks_RegisterOneType((uintptr)veh + i, VTMP(CVOf(au->m_aWheelColPoints[i].point)),
							FWD(veh).x, FWD(veh).y,
							au->m_aWheelSkidmarkType[i], &au->m_aWheelSkidmarkBloody[i]);
				}

				// Sparks for friction of burst wheels
				if(Damage_GetWheelStatus(&au->Damage, i) == WHEEL_STATUS_BURST && au->m_aSuspensionSpringRatioPrev[i] < 1.0f){
					// Delegate the number of sparks to the C implementation
					int sparkCount = Automobile_BurstWheelSparkCount(VMagSqr(PVEC(ph->m_vecMoveSpeed)), au->m_aWheelColPoints[i].surfaceB);
					if(sparkCount > 0){
						CVector normalSpeed = VScale(CVOf(au->m_aWheelColPoints[i].normal), VDot(CVOf(au->m_aWheelColPoints[i].normal), PVEC(ph->m_vecMoveSpeed))); // rouz edit (Claude)
						CVector frictionSpeed = VSub(PVEC(ph->m_vecMoveSpeed), normalSpeed); // rouz edit (Claude)
						if(i == CARWHEEL_FRONT_LEFT || i == CARWHEEL_REAR_LEFT)
							frictionSpeed = VSub(frictionSpeed, VScale(RIGHT(veh), 0.05f)); // rouz edit (Claude)
						else
							frictionSpeed = VAdd(frictionSpeed, VScale(RIGHT(veh), 0.05f)); // rouz edit (Claude)
						CVector unusedRight = VScale(RIGHT(veh), 0.15f); // rouz edit (Claude)
						CVector sparkDir = VScale(frictionSpeed, 0.25f); // rouz edit (Claude)
						for(int spark = 0; spark < sparkCount; spark++)
							Particle_AddParticle(PARTICLE_SPARK_SMALL, VTMP(CVOf(au->m_aWheelColPoints[i].point)), &sparkDir, nil, 0.0f, 0, 0, 0, 0);
					}
				}
			}
		}
	}

	if(au->m_aCarNodes[CAR_WHEEL_RM]){
		// assume middle wheels are two units before rear ones
		CVector offset = VScale(FWD(veh), 2.0f); // rouz edit (Claude)

		switch(au->m_aWheelState[CARWHEEL_REAR_LEFT]){
		// Game has same code three times here
		case WHEEL_STATE_SPINNING: case WHEEL_STATE_SKIDDING: case WHEEL_STATE_FIXED: Particle_AddParticle(PARTICLE_RUBBER_SMOKE, VTMP(VAdd(VAdd(CVOf(au->m_aWheelColPoints[CARWHEEL_REAR_LEFT].point), V3(0.0f, 0.0f, 0.25f)), offset)), VTMP(V3(0.0f, 0.0f, 0.0f)), nil, 0.0f, 0, 0, 0, 0); // rouz edit (Claude)

			if(au->m_aWheelTimer[CARWHEEL_REAR_LEFT] > 0.0f)
				// Enter the C skidmark algorithm with the original owner expressions
				Skidmarks_RegisterOneType((uintptr)veh + 5, VTMP(VAdd(CVOf(au->m_aWheelColPoints[CARWHEEL_REAR_LEFT].point), offset)), FWD(veh).x, FWD(veh).y, au->m_aWheelSkidmarkType[CARWHEEL_REAR_LEFT], &au->m_aWheelSkidmarkBloody[CARWHEEL_REAR_LEFT]); // rouz edit (Claude)
			break;
		default: break;
		}

		switch(au->m_aWheelState[CARWHEEL_REAR_RIGHT]){
		// Game has same code three times here
		case WHEEL_STATE_SPINNING: case WHEEL_STATE_SKIDDING: case WHEEL_STATE_FIXED: Particle_AddParticle(PARTICLE_RUBBER_SMOKE, VTMP(VAdd(VAdd(CVOf(au->m_aWheelColPoints[CARWHEEL_REAR_RIGHT].point), V3(0.0f, 0.0f, 0.25f)), offset)), VTMP(V3(0.0f, 0.0f, 0.0f)), nil, 0.0f, 0, 0, 0, 0); // rouz edit (Claude)

			if(au->m_aWheelTimer[CARWHEEL_REAR_RIGHT] > 0.0f)
				// Enter the C skidmark algorithm with the original owner expressions
				Skidmarks_RegisterOneType((uintptr)veh + 6, VTMP(VAdd(CVOf(au->m_aWheelColPoints[CARWHEEL_REAR_RIGHT].point), offset)), FWD(veh).x, FWD(veh).y, au->m_aWheelSkidmarkType[CARWHEEL_REAR_RIGHT], &au->m_aWheelSkidmarkBloody[CARWHEEL_REAR_RIGHT]); // rouz edit (Claude)
			break;
		default: break;
		}
	}


	// Rain on roof
	if(!CullZones_CamNoRain() && !CullZones_PlayerNoRain() &&
	   Automobile_SpeedBelow(fwdSpeed, 20.0f) && Weather_Rain > 0.02f){
		CColModel *colModel = EntityColModel(veh);

		for(i = 0; i < colModel->numTriangles; i++){
			CVector p1, p2, p3, c;

			// Invoke the complete C collision owner at the original native lifetime or operation boundary
			p1 = CVOf(ColModel_GetTrianglePoint(colModel,colModel->triangles[i].a));
			p1 = MMulV(MAT(veh), p1); // rouz edit (Claude)
			// Invoke the complete C collision owner at the original native lifetime or operation boundary
			p2 = CVOf(ColModel_GetTrianglePoint(colModel,colModel->triangles[i].b));
			p2 = MMulV(MAT(veh), p2); // rouz edit (Claude)
			// Invoke the complete C collision owner at the original native lifetime or operation boundary
			p3 = CVOf(ColModel_GetTrianglePoint(colModel,colModel->triangles[i].c));
			p3 = MMulV(MAT(veh), p3); // rouz edit (Claude)
			c = VDiv(VAdd(VAdd(p1, p2), p3), 3.0f); // rouz edit (Claude)

			n = 6.0f*Weather_Rain;
			for(j = 0; j <= n; j++)
				Particle_AddParticle(PARTICLE_RAIN_SPLASHUP, VTMP(VAdd(c, V3(General_GetRandomNumberInRangeFloat(-0.4f, 0.4f), General_GetRandomNumberInRangeFloat(-0.4f, 0.4f), 0.0f))), VTMP(V3(0.0f, 0.0f, 0.0f)), nil, 0.0f, 0, 0, General_GetRandomNumber() & 1, 0); // rouz edit (Claude)
		}
	}

	Automobile_AddDamagedVehicleParticles(veh);

	// Exhaust smoke
	if(vd->bEngineOn && !(vd->pHandling->Flags & HANDLING_NO_EXHAUST) && fwdSpeed < 130.0f){
		CVector exhaustPos = mi->m_positions[CAR_POS_EXHAUST];
		CVector pos1, pos2, dir1, dir2;

		if(!VEq(exhaustPos, V3(0.0f, 0.0f, 0.0f))){ // rouz edit (Claude)
			dir1.z = 0.0f;
			dir2.z = 0.0f;
			if(fwdSpeed < 10.0f){
				float steerFwdXY[2];
				Automobile_SteerForward(vd->m_fSteerAngle, steerFwdXY);
				CVector steerFwd = V3(steerFwdXY[0], steerFwdXY[1], 0.0f);
				steerFwd = MatTimes3x3(veh, steerFwd);
				float r = General_GetRandomNumberInRangeFloat(-0.06f, -0.03f);
				dir1.x = steerFwd.x * r;
				dir1.y = steerFwd.y * r;
			}else{
				dir1.x = PVEC(ph->m_vecMoveSpeed).x;
				dir1.y = PVEC(ph->m_vecMoveSpeed).y;
			}

			pos1 = MMulV(MAT(veh), exhaustPos); // rouz edit (Claude)
			if(vd->pHandling->Flags & HANDLING_DBL_EXHAUST){
				pos2 = exhaustPos;
				pos2.x = -pos2.x;
				pos2 = MMulV(MAT(veh), pos2); // rouz edit (Claude)
				dir2 = dir1;
			}

			static float fumesLimit = 2.0f;
			if(General_GetRandomNumberInRangeFloat(1.0f, 3.0f)*(vd->m_fGasPedal+1.1f) > fumesLimit)
				for(i = 0; i < 4;){
					Particle_AddParticle(PARTICLE_EXHAUST_FUMES, &pos1, &dir1, nil, 0.0f, 0, 0, 0, 0);
					if(vd->pHandling->Flags & HANDLING_DBL_EXHAUST)
						Particle_AddParticle(PARTICLE_EXHAUST_FUMES, &pos2, &dir2, nil, 0.0f, 0, 0, 0, 0);

					static float extraFumesLimit = 0.5f;
					if(vd->m_fGasPedal > extraFumesLimit && vd->m_nCurrentGear < 3){
						if(General_GetRandomNumber() & 1)
							Particle_AddParticle(PARTICLE_EXHAUST_FUMES, &pos1, &dir1, nil, 0.0f, 0, 0, 0, 0);
						else if(vd->pHandling->Flags & HANDLING_DBL_EXHAUST)
							Particle_AddParticle(PARTICLE_EXHAUST_FUMES, &pos2, &dir2, nil, 0.0f, 0, 0, 0, 0);
					}

					// Fire on Cuban hermes
					if(ed->m_modelIndex == MI_CUBAN && i == 1 && vd->m_fGasPedal > 0.9f){
						if(vd->m_nCurrentGear == 1 || vd->m_nCurrentGear == 3 && ((*Timer_GetTimeInMilliseconds())%1500) > 750){
							if(General_GetRandomNumber() & 1){
								Particle_AddParticle(PARTICLE_FIREBALL, &pos1, &dir1, nil, 0.05f, 0, 0, 2, 200);
								Particle_AddParticle(PARTICLE_FIREBALL, &pos1, &dir1, nil, 0.05f, 0, 0, 2, 200);
							}else{
								Particle_AddParticle(PARTICLE_FIREBALL, &pos2, &dir2, nil, 0.05f, 0, 0, 2, 200);
								Particle_AddParticle(PARTICLE_FIREBALL, &pos2, &dir2, nil, 0.05f, 0, 0, 2, 200);
							}
						}
					}

					if(ed->m_status == STATUS_PLAYER && ((*Timer_GetFrameCounter())&3) == 0 &&
					   Weather_Rain == 0.0f && i == 0){
						CVector camDist = VSub(POS(veh), (*Camera_GetPositionPtr())); // rouz edit (Claude)
						if(VDot(FWD(veh), camDist) > 0.0f ||
						   Camera_GetLookDirection() == LOOKING_LEFT ||
						   Camera_GetLookDirection() == LOOKING_RIGHT){
							Particle_AddParticle(PARTICLE_HEATHAZE, &pos1, VTMP(V3(0.0f, 0.0f, 0.0f)), nil, 0.0f, 0, 0, 0, 0);
							if(vd->pHandling->Flags & HANDLING_DBL_EXHAUST)
								Particle_AddParticle(PARTICLE_HEATHAZE, &pos2, VTMP(V3(0.0f, 0.0f, 0.0f)), nil, 0.0f, 0, 0, 0, 0);

							Particle_AddParticle(PARTICLE_HEATHAZE, &pos1, VTMP(V3(0.0f, 0.0f, 0.0f)), nil, 0.0f, 0, 0, 0, 0);
							if(vd->pHandling->Flags & HANDLING_DBL_EXHAUST)
								Particle_AddParticle(PARTICLE_HEATHAZE, &pos2, VTMP(V3(0.0f, 0.0f, 0.0f)), nil, 0.0f, 0, 0, 0, 0);
						}
					}

					if(ed->m_modelIndex == MI_CUBAN && i < 1){
						i = 1;
						pos1 = MMulV(MAT(veh), V3(1.134f, -1.276f, -0.56f)); // rouz edit (Claude)
						pos2 = MMulV(MAT(veh), V3(-1.134f, -1.276f, -0.56f)); // rouz edit (Claude)
						dir1 = VAdd(dir1, VScale(RIGHT(veh), 0.05f)); // rouz edit (Claude)
						dir2 = VSub(dir2, VScale(RIGHT(veh), 0.05f)); // rouz edit (Claude)
					}else
						i = 99;
				}
		}
	}


	// Siren and taxi lights
	switch(ed->m_modelIndex){
	case MI_FIRETRUCK:
	case MI_AMBULAN:
	case MI_POLICE:
	case MI_ENFORCER:
		if(vd->m_bSirenOrAlarm){
			CVector pos1, pos2;
			uint8 r1, g1, b1;
			uint8 r2, g2, b2;
			uint8 r, g, b;

			// Delegate the places and the colours of the sirens to the C implementation
			int sirenKind = AUTOMOBILE_SIREN_ENFORCER;
			switch(ed->m_modelIndex){
			case MI_FIRETRUCK: sirenKind = AUTOMOBILE_SIREN_FIRETRUCK; break;
			case MI_AMBULAN: sirenKind = AUTOMOBILE_SIREN_AMBULANCE; break;
			case MI_POLICE: sirenKind = AUTOMOBILE_SIREN_POLICE; break;
			case MI_ENFORCER: sirenKind = AUTOMOBILE_SIREN_ENFORCER; break;
			}
			AutomobileSirenSetup sirenSetup = Automobile_SirenSetup(sirenKind);
			pos1 = V3(sirenSetup.pos1[0], sirenSetup.pos1[1], sirenSetup.pos1[2]);
			pos2 = V3(sirenSetup.pos2[0], sirenSetup.pos2[1], sirenSetup.pos2[2]);
			r1 = sirenSetup.color1[0]; g1 = sirenSetup.color1[1]; b1 = sirenSetup.color1[2];
			r2 = sirenSetup.color2[0]; g2 = sirenSetup.color2[1]; b2 = sirenSetup.color2[2];

			unsigned char sirenColor[3];
			Automobile_SirenLightColor((*Timer_GetTimeInMilliseconds()), sirenSetup.color1, sirenSetup.color2, sirenColor);
			r = sirenColor[0];
			g = sirenColor[1];
			b = sirenColor[2];

			CVector pos = POS(veh);
			float angle = ((*Timer_GetTimeInMilliseconds()) & 0x3FF)*TWOPI/0x3FF;
			float s = 8.0f*Sin(angle);
			float c = 8.0f*Cos(angle);
			//CShadows::StoreCarLightShadow(this, (uintptr)this + 21, gpShadowHeadLightsTex,
			//	&pos, c, s, s, -c, r, g, b, 8.0f);

			// Enter the C point-light algorithm with the original owner expressions
			PointLights_AddLightLegacy(POINTLIGHTS_LIGHT_POINT, VAdd(pos, VScale(UP(veh), 2.0f)), V3(0.0f, 0.0f, 0.0f), 12.0f, r * 0.02f, g * 0.02f, b * 0.02f, POINTLIGHTS_FOG_NONE, true); // rouz edit (Claude)

			pos1 = MMulV(MAT(veh), pos1); // rouz edit (Claude)
			pos2 = MMulV(MAT(veh), pos2); // rouz edit (Claude)

			for(i = 0; i < 4; i++){
				uint8 sirenTimer = (((*Timer_GetTimeInMilliseconds()) + (i<<6))>>8) & 3;
				// Delegate the position of the siren light to the C implementation
				{
					const float p1[3] = { pos1.x, pos1.y, pos1.z };
					const float p2[3] = { pos2.x, pos2.y, pos2.z };
					float po[3];
					Automobile_SirenPosition(p1, p2, i, po);
					pos = V3(po[0], po[1], po[2]);
				}

				switch(sirenTimer){
				case 0:
					Coronas_RegisterCoronaType((uintptr)veh + 21 + i, r1, g1, b1, 255, &pos, 0.4f, 50.0f, CORONA_TYPE_STAR, i == 1 ? CORONA_FLARE_HEADLIGHTS : CORONA_FLARE_NONE, CORONA_REFLECTION_OFF, CORONA_LOSCHECK_OFF, CORONA_STREAK_OFF, 0.0f);
					break;
				case 2:
					Coronas_RegisterCoronaType((uintptr)veh + 21 + i, r2, g2, b2, 255, &pos, 0.4f, 50.0f, CORONA_TYPE_STAR, CORONA_FLARE_NONE, CORONA_REFLECTION_OFF, CORONA_LOSCHECK_OFF, CORONA_STREAK_OFF, 0.0f);
					break;
				default:
					Coronas_UpdateCoronaCoors((uintptr)veh + 21 + i, &pos, 50.0f, 0.0f);
					break;
				}
			}
		}
		break;

	case MI_FBIRANCH:
	case MI_VICECHEE:
		if(vd->m_bSirenOrAlarm){
			CVector pos = MMulV(MAT(veh), V3(0.4f, 0.6f, 0.3f)); // rouz edit (Claude)
			if((*Timer_GetTimeInMilliseconds()) & 0x100 && VDot(FWD(veh), VSub(POS(veh), (*Camera_GetPositionPtr()))) < 0.0f) // rouz edit (Claude)
				if(ed->m_modelIndex == MI_VICECHEE)
					Coronas_RegisterCoronaType((uintptr)veh + 21, 255, 70, 70, 255, &pos, 0.4f, 50.0f, CORONA_TYPE_STAR, CORONA_FLARE_NONE, CORONA_REFLECTION_OFF, CORONA_LOSCHECK_OFF, CORONA_STREAK_OFF, 0.0f);
				else
					Coronas_RegisterCoronaType((uintptr)veh + 21, 0, 0, 255, 255, &pos, 0.4f, 50.0f, CORONA_TYPE_STAR, CORONA_FLARE_NONE, CORONA_REFLECTION_OFF, CORONA_LOSCHECK_OFF, CORONA_STREAK_OFF, 0.0f);
			else
				Coronas_UpdateCoronaCoors((uintptr)veh + 21, &pos, 50.0f, 0.0f);
		}
		break;

	case MI_TAXI:
	case MI_CABBIE:
	case MI_ZEBRA:
	case MI_KAUFMAN:
		if(au->bTaxiLight){
			CVector pos = VAdd(POS(veh), VScale(UP(veh), 0.95f)); // rouz edit (Claude)
			Coronas_RegisterCoronaType((uintptr)veh + 21, 128, 128, 0, 255, &pos, 0.8f, 50.0f, CORONA_TYPE_NORMAL, CORONA_FLARE_NONE, CORONA_REFLECTION_ON, CORONA_LOSCHECK_OFF, CORONA_STREAK_OFF, 0.0f);
			// Enter the C point-light algorithm with the original owner expressions
			PointLights_AddLightLegacy(POINTLIGHTS_LIGHT_POINT,
				pos, V3(0.0f, 0.0f, 0.0f), 10.0f,
				1.0f, 1.0f, 0.5f, POINTLIGHTS_FOG_NONE, true);
		}
		break;
	}

	if(ed->m_modelIndex != MI_RCBANDIT && ed->m_modelIndex != MI_DODO &&
	   ed->m_modelIndex != MI_RHINO && ed->m_modelIndex != MI_RCBARON &&
	   Vehicle_GetAppearance(veh) != VEHICLE_APPEARANCE_HELI) {
	// Process lights

	// Turn lights on/off
	// Delegate the state of the lights to the C implementation
	bool shouldLightsBeOn = VehicleLogic_ShouldLightsBeOn(Clock_GetHours(), Clock_GetMinutes(), ed->m_randomSeed, Weather_Foggyness, Weather_WetRoads);
	vd->bLightsOn = VehicleLogic_NextLightsState(shouldLightsBeOn, vd->bLightsOn, ed->m_status == STATUS_WRECKED, ed->m_status == STATUS_ABANDONED,
		Automobile_CameraIsFarAway((*Camera_GetPositionPtr()).x - POS(veh).x, (*Camera_GetPositionPtr()).y - POS(veh).y, 100.0f));

	// Actually render the lights
	bool alarmOn, alarmOff;
	// Delegate the flashing of the alarm to the C implementation
	VehicleLogic_AlarmFlash(IsAlarmOn((CVehicle*)veh), (*Timer_GetTimeInMilliseconds()), &alarmOn, &alarmOff);
	if(vd->bEngineOn && vd->bLightsOn || alarmOn || alarmOff){
		CVector lookVector = VSub(POS(veh), (*Camera_GetPositionPtr())); // rouz edit (Claude)
		float camDist = VMag(lookVector);
		if(camDist != 0.0f)
			lookVector = VScale(lookVector, 1.0f/camDist); // rouz edit (Claude)
		else
			lookVector = V3(1.0f, 0.0f, 0.0f);

		// 1.0 if directly behind car, -1.0 if in front
		// Delegate the clamping of the behindness and its angle to the C implementation
		float angle;
		float behindness = Automobile_Behindness(VDot(lookVector, FWD(veh)), &angle);	// 0.0 if behind car, PI if in front

		// Headlights

		CVector headLightPos = mi->m_positions[CAR_POS_HEADLIGHTS];
		CVector lightR = MMulV(MAT(veh), headLightPos); // rouz edit (Claude)
		CVector lightL = lightR;
		// Delegate the position of the left light to the C implementation
		{
			CVector right = RIGHT(veh);
			const float lr[3] = { lightL.x, lightL.y, lightL.z };
			const float rt[3] = { right.x, right.y, right.z };
			float ll[3];
			VehicleLogic_MirrorLight(lr, rt, headLightPos.x, ll);
			lightL = V3(ll[0], ll[1], ll[2]);
		}

		// Headlight coronas
		if(VDot(VSub(lightR, (*Camera_GetPositionPtr())), FWD(veh)) < 0.0f && (TheCamera.Cams[TheCamera.ActiveCam].Mode != CAMERA_MODE_1STPERSON || veh != FindPlayerVehicle())){ // rouz edit (Claude)
			// In front of car
			// Delegate the glow of the headlight to the C implementation
			float intensity, size;
			VehicleLogic_HeadlightGlow(behindness, &intensity, &size);

			if(behindness < -0.97f && camDist < 30.0f){
				// Directly in front and not too far away
				if(vd->pHandling->Flags & HANDLING_HALOGEN_LIGHTS){
					if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK)
						Coronas_RegisterCoronaType((uintptr)veh + 6, 150, 150, 195, 255, &lightL, 1.2f, 45.0f*TheCamera.LODDistMultiplier, CORONA_TYPE_HEADLIGHT, CORONA_FLARE_NONE, CORONA_REFLECTION_ON, CORONA_LOSCHECK_OFF, CORONA_STREAK_OFF, angle);
					if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
						Coronas_RegisterCoronaType((uintptr)veh + 7, 150, 150, 195, 255, &lightR, 1.2f, 45.0f*TheCamera.LODDistMultiplier, CORONA_TYPE_HEADLIGHT, CORONA_FLARE_NONE, CORONA_REFLECTION_ON, CORONA_LOSCHECK_OFF, CORONA_STREAK_OFF, angle);
				}else{
					if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK)
						Coronas_RegisterCoronaType((uintptr)veh + 6, 160, 160, 140, 255, &lightL, 1.2f, 45.0f*TheCamera.LODDistMultiplier, CORONA_TYPE_HEADLIGHT, CORONA_FLARE_NONE, CORONA_REFLECTION_ON, CORONA_LOSCHECK_OFF, CORONA_STREAK_OFF, angle);
					if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
						Coronas_RegisterCoronaType((uintptr)veh + 7, 160, 160, 140, 255, &lightR, 1.2f, 45.0f*TheCamera.LODDistMultiplier, CORONA_TYPE_HEADLIGHT, CORONA_FLARE_NONE, CORONA_REFLECTION_ON, CORONA_LOSCHECK_OFF, CORONA_STREAK_OFF, angle);
				}
			}

			if(alarmOff){
				if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK)
					Coronas_RegisterCoronaType((uintptr)veh, 0, 0, 0, 0, &lightL, size, 0.0f, CORONA_TYPE_STREAK, CORONA_FLARE_NONE, CORONA_REFLECTION_ON, CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, angle);
				if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
					Coronas_RegisterCoronaType((uintptr)veh + 1, 0, 0, 0, 0, &lightR, size, 0.0f, CORONA_TYPE_STREAK, CORONA_FLARE_NONE, CORONA_REFLECTION_ON, CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, angle);
			}else{
				if(vd->pHandling->Flags & HANDLING_HALOGEN_LIGHTS){
					if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK)
						Coronas_RegisterCoronaType((uintptr)veh, 190*intensity, 190*intensity, 255*intensity, 255, &lightL, size, 50.0f*TheCamera.LODDistMultiplier, CORONA_TYPE_STREAK, CORONA_FLARE_NONE, CORONA_REFLECTION_ON, CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, angle);
					if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
						Coronas_RegisterCoronaType((uintptr)veh + 1, 190*intensity, 190*intensity, 255*intensity, 255, &lightR, size, 50.0f*TheCamera.LODDistMultiplier, CORONA_TYPE_STREAK, CORONA_FLARE_NONE, CORONA_REFLECTION_ON, CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, angle);
				}else{
					if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK)
						Coronas_RegisterCoronaType((uintptr)veh, 210*intensity, 210*intensity, 195*intensity, 255, &lightL, size, 50.0f*TheCamera.LODDistMultiplier, CORONA_TYPE_STREAK, CORONA_FLARE_NONE, CORONA_REFLECTION_ON, CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, angle);
					if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
						Coronas_RegisterCoronaType((uintptr)veh + 1, 210*intensity, 210*intensity, 195*intensity, 255, &lightR, size, 50.0f*TheCamera.LODDistMultiplier, CORONA_TYPE_STREAK, CORONA_FLARE_NONE, CORONA_REFLECTION_ON, CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, angle);
				}
			}
		}else{
			// Behind car
			if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK)
				Coronas_UpdateCoronaCoors((uintptr)veh, &lightL, 50.0f*TheCamera.LODDistMultiplier, angle);
			if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
				Coronas_UpdateCoronaCoors((uintptr)veh + 1, &lightR, 50.0f*TheCamera.LODDistMultiplier, angle);
		}

		// bright lights
		if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK && !ed->bNoBrightHeadLights)
			// Enter the C bright-light algorithm with the original arguments
			BrightLights_RegisterOneLegacy(lightL, UP(veh), RIGHT(veh), FWD(veh), vd->pHandling->FrontLights + BRIGHTLIGHT_FRONT, 0, 0, 0);
		if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK && !ed->bNoBrightHeadLights)
			// Enter the C bright-light algorithm with the original arguments
			BrightLights_RegisterOneLegacy(lightR, UP(veh), RIGHT(veh), FWD(veh), vd->pHandling->FrontLights + BRIGHTLIGHT_FRONT, 0, 0, 0);

		// Taillights

		CVector tailLightPos = mi->m_positions[CAR_POS_TAILLIGHTS];
		lightR = MMulV(MAT(veh), tailLightPos); // rouz edit (Claude)
		lightL = lightR;
		// Delegate the position of the left light to the C implementation
		{
			CVector right = RIGHT(veh);
			const float lr[3] = { lightL.x, lightL.y, lightL.z };
			const float rt[3] = { right.x, right.y, right.z };
			float ll[3];
			VehicleLogic_MirrorLight(lr, rt, tailLightPos.x, ll);
			lightL = V3(ll[0], ll[1], ll[2]);
		}

		// Taillight coronas
		if(VDot(VSub(lightR, (*Camera_GetPositionPtr())), FWD(veh)) > 0.0f){ // rouz edit (Claude)
			// Behind car
			float intensity = (behindness + 1.0f)*0.4f;
			float size = (behindness + 1.0f)*0.5f;

			if(vd->m_fGasPedal < 0.0f){
				// reversing
				intensity += 0.4f;
				size += 0.3f;
				if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
					Coronas_RegisterCoronaType((uintptr)veh + 14, 128*intensity, 128*intensity, 128*intensity, 255, &lightL, size, 50.0f*TheCamera.LODDistMultiplier, CORONA_TYPE_STREAK, CORONA_FLARE_NONE, CORONA_REFLECTION_ON, CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, angle);
				if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
					Coronas_RegisterCoronaType((uintptr)veh + 15, 128*intensity, 128*intensity, 128*intensity, 255, &lightR, size, 50.0f*TheCamera.LODDistMultiplier, CORONA_TYPE_STREAK, CORONA_FLARE_NONE, CORONA_REFLECTION_ON, CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, angle);
			}else{
				if(vd->m_fBrakePedal > 0.0f){
					intensity += 0.4f;
					size += 0.3f;
				}

				if(alarmOff){
					if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
						Coronas_RegisterCoronaType((uintptr)veh + 14, 0, 0, 0, 0, &lightL, size, 0.0f, CORONA_TYPE_STREAK, CORONA_FLARE_NONE, CORONA_REFLECTION_ON, CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, angle);
					if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
						Coronas_RegisterCoronaType((uintptr)veh + 15, 0, 0, 0, 0, &lightR, size, 0.0f, CORONA_TYPE_STREAK, CORONA_FLARE_NONE, CORONA_REFLECTION_ON, CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, angle);
				}else{
					if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
						Coronas_RegisterCoronaType((uintptr)veh + 14, 128*intensity, 0, 0, 255, &lightL, size, 50.0f*TheCamera.LODDistMultiplier, CORONA_TYPE_STREAK, CORONA_FLARE_NONE, CORONA_REFLECTION_ON, CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, angle);
					if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
						Coronas_RegisterCoronaType((uintptr)veh + 15, 128*intensity, 0, 0, 255, &lightR, size, 50.0f*TheCamera.LODDistMultiplier, CORONA_TYPE_STREAK, CORONA_FLARE_NONE, CORONA_REFLECTION_ON, CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, angle);
				}
			}
		}else{
			// In front of car
			// missing LODDistMultiplier probably a BUG
			if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
				Coronas_UpdateCoronaCoors((uintptr)veh + 14, &lightL, 50.0f, angle);
			if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
				Coronas_UpdateCoronaCoors((uintptr)veh + 15, &lightR, 50.0f, angle);
		}

		// bright lights
		if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
			// Enter the C bright-light algorithm with the original arguments
			BrightLights_RegisterOneLegacy(lightL, UP(veh), RIGHT(veh), FWD(veh), vd->pHandling->RearLights + BRIGHTLIGHT_REAR, 0, 0, 0);
		if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
			// Enter the C bright-light algorithm with the original arguments
			BrightLights_RegisterOneLegacy(lightR, UP(veh), RIGHT(veh), FWD(veh), vd->pHandling->RearLights + BRIGHTLIGHT_REAR, 0, 0, 0);

		// Light shadows
		if(!alarmOff){
			CVector pos = POS(veh);
			CVector2D fwd = V2Of(FWD(veh));
			V2Normalise(&fwd);
			float f = headLightPos.y + 6.0f;
			pos = VAdd(pos, V3(f * fwd.x, f * fwd.y, 2.0f)); // rouz edit (Claude)

			if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK ||
			   Damage_GetLightStatus(&au->Damage, VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
				Shadows_StoreCarLightShadow((CVehicle*)veh, (uintptr)veh + 22, gpShadowHeadLightsTex, &pos, 7.0f*fwd.x, 7.0f*fwd.y, 5.5f*fwd.y, -5.5f*fwd.x, 45, 45, 45, 7.0f);

			f = (tailLightPos.y - 2.5f) - (headLightPos.y + 6.0f);
			pos = VAdd(pos, V3(f * fwd.x, f * fwd.y, 0.0f)); // rouz edit (Claude)
			if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK ||
			   Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
				Shadows_StoreCarLightShadow((CVehicle*)veh, (uintptr)veh + 25, gpShadowExplosionTex, &pos, 3.0f, 0.0f, 0.0f, -3.0f, 35, 0, 0, 4.0f);
		}

		if(veh == FindPlayerVehicle() && !alarmOff){
			if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK ||
			   Damage_GetLightStatus(&au->Damage, VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
				// Enter the C point-light algorithm with the original owner expressions
				PointLights_AddLightLegacy(POINTLIGHTS_LIGHT_DIRECTIONAL, POS(veh), FWD(veh),
					20.0f, 1.0f, 1.0f, 1.0f,
					VMagSqr2D(PVEC(PHYS(FindPlayerVehicle())->m_vecMoveSpeed)) < sq(0.45f) ? POINTLIGHTS_FOG_NORMAL : POINTLIGHTS_FOG_NONE,
					false);
			CVector pos = VSub(POS(veh), VScale(FWD(veh), 4.0f)); // rouz edit (Claude)
			if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK ||
			   Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK) {
				if(vd->m_fBrakePedal > 0.0f)
					// Enter the C point-light algorithm with the original owner expressions
					PointLights_AddLightLegacy(POINTLIGHTS_LIGHT_POINT, pos, V3(0.0f, 0.0f, 0.0f),
						10.0f, 1.0f, 0.0f, 0.0f,
						POINTLIGHTS_FOG_NONE, false);
				else
					// Enter the C point-light algorithm with the original owner expressions
					PointLights_AddLightLegacy(POINTLIGHTS_LIGHT_POINT, pos, V3(0.0f, 0.0f, 0.0f),
						7.0f, 0.6f, 0.0f, 0.0f,
						POINTLIGHTS_FOG_NONE, false);
			}
		}
	}else if(ed->m_status != STATUS_ABANDONED && ed->m_status != STATUS_WRECKED){
		// Lights off

		CVector lightPos = mi->m_positions[CAR_POS_TAILLIGHTS];
		CVector lightR = MMulV(MAT(veh), lightPos); // rouz edit (Claude)
		CVector lightL = lightR;
		// Delegate the position of the left light to the C implementation
		{
			CVector right = RIGHT(veh);
			const float lr[3] = { lightL.x, lightL.y, lightL.z };
			const float rt[3] = { right.x, right.y, right.z };
			float ll[3];
			VehicleLogic_MirrorLight(lr, rt, lightPos.x, ll);
			lightL = V3(ll[0], ll[1], ll[2]);
		}

		if(vd->m_fBrakePedal > 0.0f || vd->m_fGasPedal < 0.0f){
			CVector lookVector = VSub(POS(veh), (*Camera_GetPositionPtr())); // rouz edit (Claude)
			(lookVector = VNormalise(lookVector));
			float behindness = VDot(lookVector, FWD(veh));
			if(behindness > 0.0f){
				if(vd->m_fGasPedal < 0.0f){
					// reversing
					if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
						Coronas_RegisterCoronaType((uintptr)veh + 14, 120, 120, 120, 255, &lightL, 1.2f, 50.0f*TheCamera.LODDistMultiplier, CORONA_TYPE_STAR, CORONA_FLARE_NONE, CORONA_REFLECTION_ON, CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, 0.0f);
					if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
						Coronas_RegisterCoronaType((uintptr)veh + 15, 120, 120, 120, 255, &lightR, 1.2f, 50.0f*TheCamera.LODDistMultiplier, CORONA_TYPE_STAR, CORONA_FLARE_NONE, CORONA_REFLECTION_ON, CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, 0.0f);
					if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
						// Enter the C bright-light algorithm with the original arguments
						BrightLights_RegisterOneLegacy(lightL, UP(veh), RIGHT(veh), FWD(veh), vd->pHandling->RearLights + BRIGHTLIGHT_FRONT, 0, 0, 0);
					if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
						// Enter the C bright-light algorithm with the original arguments
						BrightLights_RegisterOneLegacy(lightR, UP(veh), RIGHT(veh), FWD(veh), vd->pHandling->RearLights + BRIGHTLIGHT_FRONT, 0, 0, 0);
				}else{
					// braking
					if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
						Coronas_RegisterCoronaType((uintptr)veh + 14, 120, 0, 0, 255, &lightL, 1.2f, 50.0f*TheCamera.LODDistMultiplier, CORONA_TYPE_STAR, CORONA_FLARE_NONE, CORONA_REFLECTION_ON, CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, 0.0f);
					if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
						Coronas_RegisterCoronaType((uintptr)veh + 15, 120, 0, 0, 255, &lightR, 1.2f, 50.0f*TheCamera.LODDistMultiplier, CORONA_TYPE_STAR, CORONA_FLARE_NONE, CORONA_REFLECTION_ON, CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, 0.0f);
					if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
						// Enter the C bright-light algorithm with the original arguments
						BrightLights_RegisterOneLegacy(lightL, UP(veh), RIGHT(veh), FWD(veh), vd->pHandling->RearLights + BRIGHTLIGHT_REAR, 0, 0, 0);
					if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
						// Enter the C bright-light algorithm with the original arguments
						BrightLights_RegisterOneLegacy(lightR, UP(veh), RIGHT(veh), FWD(veh), vd->pHandling->RearLights + BRIGHTLIGHT_REAR, 0, 0, 0);
				}
			}else{
				if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
					Coronas_UpdateCoronaCoors((uintptr)veh + 14, &lightL, 50.0f*TheCamera.LODDistMultiplier, 0.0f);
				if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
					Coronas_UpdateCoronaCoors((uintptr)veh + 15, &lightR, 50.0f*TheCamera.LODDistMultiplier, 0.0f);
			}
		}else{
			if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
				Coronas_UpdateCoronaCoors((uintptr)veh + 14, &lightL, 50.0f*TheCamera.LODDistMultiplier, 0.0f);
			if(Damage_GetLightStatus(&au->Damage, VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
				Coronas_UpdateCoronaCoors((uintptr)veh + 15, &lightR, 50.0f*TheCamera.LODDistMultiplier, 0.0f);
		}
	}
	// end of lights
	}

	if ((!!(vd->pHandling->Flags & HANDLING_IS_HELI)))
		Shadows_StoreShadowForVehicleEx(veh, VEH_SHD_TYPE_HELI, nil, false);
	else if ( ed->m_modelIndex == MI_RCBARON)
		Shadows_StoreShadowForVehicleEx(veh, VEH_SHD_TYPE_RCPLANE, nil, false);
	else
		Shadows_StoreShadowForVehicleEx(veh, VEH_SHD_TYPE_CAR, nil, false);

	Vehicle_DoSunGlare(veh);

	// Heli dust
	if((!!(vd->pHandling->Flags & HANDLING_IS_HELI)) && au->m_aWheelSpeed[1] > 0.1125f && POS(veh).z < 30.0f){
		bool foundGround = false;
		float waterZ = -1000.0f;
		float groundZ = World_FindGroundZFor3DCoord(POS(veh).x, POS(veh).y, POS(veh).z, &foundGround);
		if(!WaterLevel_GetWaterLevelXYZ((POS(veh)).x, (POS(veh)).y, (POS(veh)).z, &waterZ, false))
			waterZ = 0.0f;
		// Delegate the higher height to the C implementation
		groundZ = General_MaxFloat(groundZ, waterZ);
		// Delegate the amount of dust to the C implementation
		float rnd = Automobile_HeliDustAmount(au->m_aWheelSpeed[1], (*Timer_GetTimeStep()));
		float radius = 10.0f;
		if(ed->m_modelIndex == MI_RCGOBLIN || ed->m_modelIndex == MI_RCRAIDER)
			radius = 3.0f;
		if(POS(veh).z - groundZ < radius)
			Vehicle_HeliDustGenerate((CEntity*)veh, (radius-(POS(veh).z - groundZ)), groundZ, Ceil(rnd));
	}

	CMatrix mat = { 0 };
	CVector pos;

	bool onlyFrontWheels = false;
	if((!!(vd->pHandling->Flags & HANDLING_IS_HELI))){
		// top rotor
		au->m_aWheelRotation[1] += au->m_aWheelSpeed[1]*(*Timer_GetTimeStep());
		// Delegate the angle wrapping to the C implementation
		au->m_aWheelRotation[1] = General_ReduceAbove(au->m_aWheelRotation[1], TWOPI, TWOPI);
		// rear rotor
		au->m_aWheelRotation[3] += au->m_aWheelSpeed[1]*(*Timer_GetTimeStep());
		// Delegate the angle wrapping to the C implementation
		au->m_aWheelRotation[3] = General_ReduceAbove(au->m_aWheelRotation[3], TWOPI, TWOPI);
		onlyFrontWheels = true;
	}

	CVector contactPoints[4];	// relative to model
	CVector contactSpeeds[4];	// speed at contact points
	float steerFwd[2];
	// Delegate the direction of the front wheels to the C implementation
	Automobile_SteerForward(vd->m_fSteerAngle, steerFwd);
	CVector frontWheelFwd = MatTimes3x3(veh, V3(steerFwd[0], steerFwd[1], 0.0f));
	CVector rearWheelFwd = FWD(veh);
	for(i = 0; i < 4; i++){
		if (au->m_aWheelTimer[i] > 0.0f && (!onlyFrontWheels || i == CARWHEEL_FRONT_LEFT || i == CARWHEEL_FRONT_RIGHT)) {
			contactPoints[i] = VSub(CVOf(au->m_aWheelColPoints[i].point), POS(veh)); // rouz edit (Claude)
			contactSpeeds[i] = PointSpeed(veh, contactPoints[i]);
			if (i == CARWHEEL_FRONT_LEFT || i == CARWHEEL_FRONT_RIGHT)
				au->m_aWheelSpeed[i] = Vehicle_ProcessWheelRotationOf(veh, au->m_aWheelState[i], &frontWheelFwd, &contactSpeeds[i], (0.5f*mi->m_wheelScale));
			else
				au->m_aWheelSpeed[i] = Vehicle_ProcessWheelRotationOf(veh, au->m_aWheelState[i], &rearWheelFwd, &contactSpeeds[i], (0.5f*mi->m_wheelScale));
			au->m_aWheelRotation[i] += au->m_aWheelSpeed[i];
		}
	}

	RwRGBA hoverParticleCol = { 255, 255, 255, 32 };

	// Rear right wheel
	Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_WHEEL_RB]), false);
	pos = MPOS(mat);
	pos.z = au->m_aWheelPosition[CARWHEEL_REAR_RIGHT];
	if(Damage_GetWheelStatus(&au->Damage, CARWHEEL_REAR_RIGHT) == WHEEL_STATUS_BURST)
		MatrixMath_SetRotate(mat.f, au->m_aWheelRotation[CARWHEEL_REAR_RIGHT], 0.0f, Automobile_WheelWobble(au->m_aWheelRotation[CARWHEEL_REAR_RIGHT]));
	else
		MatSetRotateX(&mat, au->m_aWheelRotation[CARWHEEL_REAR_RIGHT]);
	if(ed->m_status == STATUS_PLAYER){
		if(Vehicle_bHoverCheat && au->m_aSuspensionSpringRatioPrev[CARWHEEL_REAR_RIGHT] < 1.0f &&
		   au->m_aWheelColPoints[CARWHEEL_REAR_RIGHT].surfaceB == SURFACE_WATER){
			// hovering on water
			MatrixMath_RotateY(mat.f, -HALFPI);
			if(((*Timer_GetFrameCounter())+CARWHEEL_REAR_RIGHT) & 1){
				Particle_AddParticleColour(PARTICLE_STEAM_NY_SLOWMOTION, VTMP(CVOf(au->m_aWheelColPoints[CARWHEEL_REAR_RIGHT].point)), VTMP(VAdd(VScale(PVEC(ph->m_vecMoveSpeed), 0.5f), VScale(RIGHT(veh), 0.1f))), nil, 0.4f, (const CRGBA*)&hoverParticleCol, 0, 0, 0, 0); // rouz edit (Claude)
			}else{
				Particle_AddParticleColour(PARTICLE_CAR_SPLASH, VTMP(CVOf(au->m_aWheelColPoints[CARWHEEL_REAR_RIGHT].point)), VTMP(VAdd(VAdd(VScale(PVEC(ph->m_vecMoveSpeed), 0.3f), VScale(RIGHT(veh), 0.15f)), V3(0.0f, 0.0f, 0.1f))), nil, 0.15f, (const CRGBA*)&hoverParticleCol, General_GetRandomNumberInRangeFloat(0.0f, 10.0f), General_GetRandomNumberInRangeFloat(0.0f, 90.0f), 1, 0); // rouz edit (Claude)
			}
#ifdef BETTER_ALLCARSAREDODO_CHEAT
		} else if (Vehicle_bAllDodosCheat && au->m_nDriveWheelsOnGround == 0 && au->m_nDriveWheelsOnGroundPrev == 0) {
			MatrixMath_RotateY(mat.f, -HALFPI);
#endif
		}else{
			// tilt wheel depending oh how much it presses on ground
			// Delegate the tilt of the wheel to the C implementation
			MatrixMath_RotateY(mat.f, Automobile_WheelTilt(pos.z, au->m_fHeightAboveRoad, mi->m_wheelScale, ed->m_modelIndex == MI_VOODOO, true));
		}
	}
	if(vd->pHandling->Flags & HANDLING_FAT_REARW)
		MatScale3(&mat, 1.15f*mi->m_wheelScale, mi->m_wheelScale, mi->m_wheelScale);
	else
		MatScale(&mat, mi->m_wheelScale);
	MatTranslate(&mat, pos);
	Matrix_UpdateRW(&mat);

	// Rear left wheel
	Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_WHEEL_LB]), false);
	pos = MPOS(mat);
	pos.z = au->m_aWheelPosition[CARWHEEL_REAR_LEFT];
	if(Damage_GetWheelStatus(&au->Damage, CARWHEEL_REAR_LEFT) == WHEEL_STATUS_BURST)
		MatrixMath_SetRotate(mat.f, -au->m_aWheelRotation[CARWHEEL_REAR_LEFT], 0.0f, PI+Automobile_WheelWobble(au->m_aWheelRotation[CARWHEEL_REAR_LEFT]));
	else
		MatrixMath_SetRotate(mat.f, -au->m_aWheelRotation[CARWHEEL_REAR_LEFT], 0.0f, PI);
	if(ed->m_status == STATUS_PLAYER){
		if(Vehicle_bHoverCheat && au->m_aSuspensionSpringRatioPrev[CARWHEEL_REAR_LEFT] < 1.0f &&
		   au->m_aWheelColPoints[CARWHEEL_REAR_LEFT].surfaceB == SURFACE_WATER){
			// hovering on water
			MatrixMath_RotateY(mat.f, HALFPI);
			if(((*Timer_GetFrameCounter())+CARWHEEL_REAR_LEFT) & 1){
				Particle_AddParticleColour(PARTICLE_STEAM_NY_SLOWMOTION, VTMP(CVOf(au->m_aWheelColPoints[CARWHEEL_REAR_LEFT].point)), VTMP(VSub(VScale(PVEC(ph->m_vecMoveSpeed), 0.5f), VScale(RIGHT(veh), 0.1f))), nil, 0.4f, (const CRGBA*)&hoverParticleCol, 0, 0, 0, 0); // rouz edit (Claude)
			}else{
				Particle_AddParticleColour(PARTICLE_CAR_SPLASH, VTMP(CVOf(au->m_aWheelColPoints[CARWHEEL_REAR_LEFT].point)), VTMP(VAdd(VSub(VScale(PVEC(ph->m_vecMoveSpeed), 0.3f), VScale(RIGHT(veh), 0.15f)), V3(0.0f, 0.0f, 0.1f))), nil, 0.15f, (const CRGBA*)&hoverParticleCol, General_GetRandomNumberInRangeFloat(0.0f, 10.0f), General_GetRandomNumberInRangeFloat(0.0f, 90.0f), 1, 0); // rouz edit (Claude)
			}
#ifdef BETTER_ALLCARSAREDODO_CHEAT
		} else if (Vehicle_bAllDodosCheat && au->m_nDriveWheelsOnGround == 0 && au->m_nDriveWheelsOnGroundPrev == 0) {
			MatrixMath_RotateY(mat.f, HALFPI);
#endif
		}else{
			// tilt wheel depending oh how much it presses on ground
			// Delegate the tilt of the wheel to the C implementation
			MatrixMath_RotateY(mat.f, Automobile_WheelTilt(pos.z, au->m_fHeightAboveRoad, mi->m_wheelScale, ed->m_modelIndex == MI_VOODOO, false));
		}
	}
	if(vd->pHandling->Flags & HANDLING_FAT_REARW)
		MatScale3(&mat, 1.15f*mi->m_wheelScale, mi->m_wheelScale, mi->m_wheelScale);
	else
		MatScale(&mat, mi->m_wheelScale);
	MatTranslate(&mat, pos);
	Matrix_UpdateRW(&mat);

	// Mid right wheel
	if(au->m_aCarNodes[CAR_WHEEL_RM]){
		Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_WHEEL_RM]), false);
		pos = MPOS(mat);
		pos.z = au->m_aWheelPosition[CARWHEEL_REAR_RIGHT];
		if(Damage_GetWheelStatus(&au->Damage, CARWHEEL_REAR_RIGHT) == WHEEL_STATUS_BURST)
			MatrixMath_SetRotate(mat.f, au->m_aWheelRotation[CARWHEEL_REAR_RIGHT], 0.0f, Automobile_WheelWobble(au->m_aWheelRotation[CARWHEEL_REAR_RIGHT]));
		else
			MatSetRotateX(&mat, au->m_aWheelRotation[CARWHEEL_REAR_RIGHT]);
		if(ed->m_status == STATUS_PLAYER){
			if(Vehicle_bHoverCheat && au->m_aSuspensionSpringRatioPrev[CARWHEEL_REAR_RIGHT] < 1.0f &&
			   au->m_aWheelColPoints[CARWHEEL_REAR_RIGHT].surfaceB == SURFACE_WATER){
				// hovering on water
				MatrixMath_RotateY(mat.f, -HALFPI);
#ifdef BETTER_ALLCARSAREDODO_CHEAT
			} else if (Vehicle_bAllDodosCheat && au->m_nDriveWheelsOnGround == 0 && au->m_nDriveWheelsOnGroundPrev == 0) {
				MatrixMath_RotateY(mat.f, -HALFPI);
#endif
			}else{
				// tilt wheel depending oh how much it presses on ground
				// Delegate the tilt of the wheel to the C implementation
				MatrixMath_RotateY(mat.f, Automobile_WheelTilt(pos.z, au->m_fHeightAboveRoad, mi->m_wheelScale, ed->m_modelIndex == MI_VOODOO, true));
			}
		}
		if(vd->pHandling->Flags & HANDLING_FAT_REARW)
			MatScale3(&mat, 1.15f*mi->m_wheelScale, mi->m_wheelScale, mi->m_wheelScale);
		else
			MatScale(&mat, mi->m_wheelScale);
		MatTranslate(&mat, pos);
		Matrix_UpdateRW(&mat);
	}

	// Mid left wheel
	if(au->m_aCarNodes[CAR_WHEEL_LM]){
		Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_WHEEL_LM]), false);
		pos = MPOS(mat);
		pos.z = au->m_aWheelPosition[CARWHEEL_REAR_LEFT];
		if(Damage_GetWheelStatus(&au->Damage, CARWHEEL_REAR_LEFT) == WHEEL_STATUS_BURST)
			MatrixMath_SetRotate(mat.f, -au->m_aWheelRotation[CARWHEEL_REAR_LEFT], 0.0f, PI+Automobile_WheelWobble(au->m_aWheelRotation[CARWHEEL_REAR_LEFT]));
		else
			MatrixMath_SetRotate(mat.f, -au->m_aWheelRotation[CARWHEEL_REAR_LEFT], 0.0f, PI);
		if(ed->m_status == STATUS_PLAYER){
			if(Vehicle_bHoverCheat && au->m_aSuspensionSpringRatioPrev[CARWHEEL_REAR_LEFT] < 1.0f &&
			   au->m_aWheelColPoints[CARWHEEL_REAR_LEFT].surfaceB == SURFACE_WATER){
				// hovering on water
				MatrixMath_RotateY(mat.f, HALFPI);
#ifdef BETTER_ALLCARSAREDODO_CHEAT
			} else if (Vehicle_bAllDodosCheat && au->m_nDriveWheelsOnGround == 0 && au->m_nDriveWheelsOnGroundPrev == 0) {
				MatrixMath_RotateY(mat.f, HALFPI);
#endif
			}else{
				// tilt wheel depending oh how much it presses on ground
				// Delegate the tilt of the wheel to the C implementation
				MatrixMath_RotateY(mat.f, Automobile_WheelTilt(pos.z, au->m_fHeightAboveRoad, mi->m_wheelScale, ed->m_modelIndex == MI_VOODOO, false));
			}
		}
		if(vd->pHandling->Flags & HANDLING_FAT_REARW)
			MatScale3(&mat, 1.15f*mi->m_wheelScale, mi->m_wheelScale, mi->m_wheelScale);
		else
			MatScale(&mat, mi->m_wheelScale);
		MatTranslate(&mat, pos);
		Matrix_UpdateRW(&mat);
	}

	if(ed->m_modelIndex == MI_DODO){
		// Front wheel
		Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_WHEEL_RF]), false);
		pos = MPOS(mat);
		pos.z = au->m_aWheelPosition[CARWHEEL_FRONT_RIGHT];
		if(Damage_GetWheelStatus(&au->Damage, CARWHEEL_FRONT_RIGHT) == WHEEL_STATUS_BURST)
			MatrixMath_SetRotate(mat.f, au->m_aWheelRotation[CARWHEEL_FRONT_RIGHT], 0.0f, vd->m_fSteerAngle+Automobile_WheelWobble(au->m_aWheelRotation[CARWHEEL_FRONT_RIGHT]));
		else
			MatrixMath_SetRotate(mat.f, au->m_aWheelRotation[CARWHEEL_FRONT_RIGHT], 0.0f, vd->m_fSteerAngle);
		MatScale(&mat, mi->m_wheelScale);
		MatTranslate(&mat, pos);
		Matrix_UpdateRW(&mat);

		// Rotate propeller
		if(au->m_aCarNodes[CAR_WINDSCREEN]){
			Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_WINDSCREEN]), false);
			pos = MPOS(mat);
			MatSetRotateY(&mat, au->m_fPropellerRotation);
			MatTranslate(&mat, pos);
			Matrix_UpdateRW(&mat);

			au->m_fPropellerRotation += vd->m_fGasPedal != 0.0f ? TWOPI/13.0f : TWOPI/26.0f;
			if(au->m_fPropellerRotation > TWOPI)
				au->m_fPropellerRotation -= TWOPI;
		}

		// Rudder
		if(Damage_GetDoorStatus(&au->Damage, DOOR_BOOT) != DOOR_STATUS_MISSING && au->m_aCarNodes[CAR_BOOT]){
			Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_BOOT]), false);
			pos = MPOS(mat);
			MatrixMath_SetRotate(mat.f, 0.0f, 0.0f, -vd->m_fSteerAngle);
			MatrixMath_Rotate(mat.f, 0.0f, Sin(vd->m_fSteerAngle)*DEGTORAD(22.0f), 0.0f);
			MatTranslate(&mat, pos);
			Matrix_UpdateRW(&mat);
		}

		Automobile_ProcessSwingingDoor(veh, CAR_DOOR_LF, DOOR_FRONT_LEFT);
		Automobile_ProcessSwingingDoor(veh, CAR_DOOR_RF, DOOR_FRONT_RIGHT);
	}else if(ed->m_modelIndex == MI_RHINO){
		// Front right wheel
		Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_WHEEL_RF]), false);
		pos = MPOS(mat);
		pos.z = au->m_aWheelPosition[CARWHEEL_FRONT_RIGHT];
		// no damaged wheels or steering
		MatrixMath_SetRotate(mat.f, au->m_aWheelRotation[CARWHEEL_FRONT_RIGHT], 0.0f, 0.0f);
		MatScale(&mat, mi->m_wheelScale);
		MatTranslate(&mat, pos);
		Matrix_UpdateRW(&mat);

		// Front left wheel
		Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_WHEEL_LF]), false);
		pos = MPOS(mat);
		pos.z = au->m_aWheelPosition[CARWHEEL_FRONT_LEFT];
		// no damaged wheels or steering
		MatrixMath_SetRotate(mat.f, -au->m_aWheelRotation[CARWHEEL_FRONT_LEFT], 0.0f, PI);
		MatScale(&mat, mi->m_wheelScale);
		MatTranslate(&mat, pos);
		Matrix_UpdateRW(&mat);
	}else if((!!(vd->pHandling->Flags & HANDLING_IS_HELI))){
		// Top rotor
		if(au->m_aCarNodes[CAR_BONNET]){
			Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_BONNET]), false);
			pos = MPOS(mat);
			MatSetRotateZ(&mat, au->m_aWheelRotation[1]);
			MatTranslate(&mat, pos);
			Matrix_UpdateRW(&mat);
		}
		// Blurred top rotor
		if(au->m_aCarNodes[CAR_WINDSCREEN]){
			Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_WINDSCREEN]), false);
			pos = MPOS(mat);
			MatSetRotateZ(&mat, -au->m_aWheelRotation[1]);
			MatTranslate(&mat, pos);
			Matrix_UpdateRW(&mat);
		}
		// Rear rotor
		if(au->m_aCarNodes[CAR_BOOT]){
			Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_BOOT]), false);
			pos = MPOS(mat);
			MatSetRotateX(&mat, au->m_aWheelRotation[3]);
			MatTranslate(&mat, pos);
			Matrix_UpdateRW(&mat);
		}
		// Blurred rear rotor
		if(au->m_aCarNodes[CAR_BUMP_REAR]){
			Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_BUMP_REAR]), false);
			pos = MPOS(mat);
			MatSetRotateX(&mat, -au->m_aWheelRotation[3]);
			MatTranslate(&mat, pos);
			Matrix_UpdateRW(&mat);
		}
	}else{
		// Front right wheel
		Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_WHEEL_RF]), false);
		pos = MPOS(mat);
		pos.z = au->m_aWheelPosition[CARWHEEL_FRONT_RIGHT];
		if(Damage_GetWheelStatus(&au->Damage, CARWHEEL_FRONT_RIGHT) == WHEEL_STATUS_BURST)
			MatrixMath_SetRotate(mat.f, au->m_aWheelRotation[CARWHEEL_FRONT_RIGHT], 0.0f, vd->m_fSteerAngle+Automobile_WheelWobble(au->m_aWheelRotation[CARWHEEL_FRONT_RIGHT]));
		else
			MatrixMath_SetRotate(mat.f, au->m_aWheelRotation[CARWHEEL_FRONT_RIGHT], 0.0f, vd->m_fSteerAngle);
		if(ed->m_status == STATUS_PLAYER){
			if(Vehicle_bHoverCheat && au->m_aSuspensionSpringRatioPrev[CARWHEEL_FRONT_RIGHT] < 1.0f &&
			   au->m_aWheelColPoints[CARWHEEL_FRONT_RIGHT].surfaceB == SURFACE_WATER){
				// hovering on water
				MatrixMath_RotateY(mat.f, -HALFPI);
				if(((*Timer_GetFrameCounter())+CARWHEEL_FRONT_RIGHT) & 1){
					Particle_AddParticleColour(PARTICLE_STEAM_NY_SLOWMOTION, VTMP(CVOf(au->m_aWheelColPoints[CARWHEEL_FRONT_RIGHT].point)), VTMP(VAdd(VScale(PVEC(ph->m_vecMoveSpeed), 0.5f), VScale(RIGHT(veh), 0.1f))), nil, 0.4f, (const CRGBA*)&hoverParticleCol, 0, 0, 0, 0); // rouz edit (Claude)
				}else{
					Particle_AddParticleColour(PARTICLE_CAR_SPLASH, VTMP(CVOf(au->m_aWheelColPoints[CARWHEEL_FRONT_RIGHT].point)), VTMP(VAdd(VAdd(VScale(PVEC(ph->m_vecMoveSpeed), 0.3f), VScale(RIGHT(veh), 0.15f)), V3(0.0f, 0.0f, 0.1f))), nil, 0.15f, (const CRGBA*)&hoverParticleCol, General_GetRandomNumberInRangeFloat(0.0f, 90.0f), General_GetRandomNumberInRangeFloat(0.0f, 10.0f), 1, 0); // rouz edit (Claude)
				}
#ifdef BETTER_ALLCARSAREDODO_CHEAT
			} else if (Vehicle_bAllDodosCheat && au->m_nDriveWheelsOnGround == 0 && au->m_nDriveWheelsOnGroundPrev == 0) {
				MatrixMath_RotateY(mat.f, -HALFPI);
#endif
			}else{
				// tilt wheel depending oh how much it presses on ground
				// Delegate the tilt of the wheel to the C implementation
				MatrixMath_RotateY(mat.f, Automobile_WheelTilt(pos.z, au->m_fHeightAboveRoad, mi->m_wheelScale, ed->m_modelIndex == MI_VOODOO, true));
			}
		}
		if(vd->pHandling->Flags & HANDLING_NARROW_FRONTW)
			MatScale3(&mat, 0.7f*mi->m_wheelScale, mi->m_wheelScale, mi->m_wheelScale);
		else
			MatScale(&mat, mi->m_wheelScale);
		MatTranslate(&mat, pos);
		Matrix_UpdateRW(&mat);

		// Front left wheel
		Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_WHEEL_LF]), false);
		pos = MPOS(mat);
		pos.z = au->m_aWheelPosition[CARWHEEL_FRONT_LEFT];
		if(Damage_GetWheelStatus(&au->Damage, CARWHEEL_FRONT_LEFT) == WHEEL_STATUS_BURST)
			MatrixMath_SetRotate(mat.f, -au->m_aWheelRotation[CARWHEEL_FRONT_LEFT], 0.0f, PI+vd->m_fSteerAngle+Automobile_WheelWobble(au->m_aWheelRotation[CARWHEEL_FRONT_LEFT]));
		else
			MatrixMath_SetRotate(mat.f, -au->m_aWheelRotation[CARWHEEL_FRONT_LEFT], 0.0f, PI+vd->m_fSteerAngle);
		if(ed->m_status == STATUS_PLAYER){
			if(Vehicle_bHoverCheat && au->m_aSuspensionSpringRatioPrev[CARWHEEL_FRONT_LEFT] < 1.0f &&
			   au->m_aWheelColPoints[CARWHEEL_FRONT_LEFT].surfaceB == SURFACE_WATER){
				// hovering on water
				MatrixMath_RotateY(mat.f, HALFPI);
				if(((*Timer_GetFrameCounter())+CARWHEEL_FRONT_LEFT) & 1){
					Particle_AddParticleColour(PARTICLE_STEAM_NY_SLOWMOTION, VTMP(CVOf(au->m_aWheelColPoints[CARWHEEL_FRONT_LEFT].point)), VTMP(VSub(VScale(PVEC(ph->m_vecMoveSpeed), 0.5f), VScale(RIGHT(veh), 0.1f))), nil, 0.4f, (const CRGBA*)&hoverParticleCol, 0, 0, 0, 0); // rouz edit (Claude)
				}else{
					Particle_AddParticleColour(PARTICLE_CAR_SPLASH, VTMP(CVOf(au->m_aWheelColPoints[CARWHEEL_FRONT_LEFT].point)), VTMP(VAdd(VSub(VScale(PVEC(ph->m_vecMoveSpeed), 0.3f), VScale(RIGHT(veh), 0.15f)), V3(0.0f, 0.0f, 0.1f))), nil, 0.15f, (const CRGBA*)&hoverParticleCol, General_GetRandomNumberInRangeFloat(0.0f, 90.0f), General_GetRandomNumberInRangeFloat(0.0f, 10.0f), 1, 0); // rouz edit (Claude)
				}
#ifdef BETTER_ALLCARSAREDODO_CHEAT
			} else if (Vehicle_bAllDodosCheat && au->m_nDriveWheelsOnGround == 0 && au->m_nDriveWheelsOnGroundPrev == 0) {
				MatrixMath_RotateY(mat.f, HALFPI);
#endif
			}else{
				// tilt wheel depending oh how much it presses on ground
				// Delegate the tilt of the wheel to the C implementation
				MatrixMath_RotateY(mat.f, Automobile_WheelTilt(pos.z, au->m_fHeightAboveRoad, mi->m_wheelScale, ed->m_modelIndex == MI_VOODOO, false));
			}
		}
		if(vd->pHandling->Flags & HANDLING_NARROW_FRONTW)
			MatScale3(&mat, 0.7f*mi->m_wheelScale, mi->m_wheelScale, mi->m_wheelScale);
		else
			MatScale(&mat, mi->m_wheelScale);
		MatTranslate(&mat, pos);
		Matrix_UpdateRW(&mat);

		Automobile_ProcessSwingingDoor(veh, CAR_DOOR_LF, DOOR_FRONT_LEFT);
		Automobile_ProcessSwingingDoor(veh, CAR_DOOR_RF, DOOR_FRONT_RIGHT);
		Automobile_ProcessSwingingDoor(veh, CAR_DOOR_LR, DOOR_REAR_LEFT);
		Automobile_ProcessSwingingDoor(veh, CAR_DOOR_RR, DOOR_REAR_RIGHT);
		Automobile_ProcessSwingingDoor(veh, CAR_BONNET, DOOR_BONNET);
		Automobile_ProcessSwingingDoor(veh, CAR_BOOT, DOOR_BOOT);
	}

	if((ed->m_modelIndex == MI_PHEONIX || ed->m_modelIndex == MI_BFINJECT) &&
	   ed->m_status == STATUS_PLAYER && au->m_aCarNodes[CAR_WING_LR]){
		// Delegate the rotation of the propeller to the C implementation
		float rotation = Automobile_WingPropeller(ed->m_modelIndex == MI_BFINJECT, Abs(vd->m_fGasPedal) > 0.0f, &au->m_fPropellerRotation, (*Timer_GetTimeStep()), (*Timer_GetTimeInMilliseconds()));

		Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_WING_LR]), false);
		pos = MPOS(mat);
		if(ed->m_modelIndex == MI_BFINJECT)
			MatSetRotateY(&mat, rotation);
		else
			MatSetRotateX(&mat, rotation);
		MatTranslate(&mat, pos);
		Matrix_UpdateRW(&mat);
	}
}

void
Automobile_Render(CVehicle *veh)
{
	CAutomobileData *au = AUTO(veh);
	CVehicleData *vd = VEH(veh);
	CEntityData *ed = ENT(veh);
	VehicleModelInfoC *mi = (VehicleModelInfoC*)ModelRegistry_Get(ed->m_modelIndex); // rouz edit (ChatGPT)

	VehicleModelInfo_SetVehicleColour(mi, vd->m_currentColour1, vd->m_currentColour2);

	if((!!(vd->pHandling->Flags & HANDLING_IS_HELI))){
		RpAtomic *atomic = nil;
		// Delegate the alpha of the rotors to the C implementation
		int rotorAlpha, blurAlpha;
		Automobile_HeliRotorAlpha(au->m_aWheelSpeed[1], &rotorAlpha, &blurAlpha);

		// Top rotor
		if(au->m_aCarNodes[CAR_BONNET]){
			RwFrameForAllObjects(au->m_aCarNodes[CAR_BONNET], GetCurrentAtomicObjectCB, &atomic);
			if(atomic)
				Vehicle_SetComponentAtomicAlpha(veh, atomic, rotorAlpha);
		}
		atomic = nil;
		// Rear rotor
		if(au->m_aCarNodes[CAR_BOOT]){
			RwFrameForAllObjects(au->m_aCarNodes[CAR_BOOT], GetCurrentAtomicObjectCB, &atomic);
			if(atomic)
				Vehicle_SetComponentAtomicAlpha(veh, atomic, rotorAlpha);
		}
		atomic = nil;
		// Blurred top rotor
		if(au->m_aCarNodes[CAR_WINDSCREEN]){
			RwFrameForAllObjects(au->m_aCarNodes[CAR_WINDSCREEN], GetCurrentAtomicObjectCB, &atomic);
			if(atomic)
				Vehicle_SetComponentAtomicAlpha(veh, atomic, blurAlpha);
		}
		atomic = nil;
		// Blurred rear rotor
		if(au->m_aCarNodes[CAR_BUMP_REAR]){
			RwFrameForAllObjects(au->m_aCarNodes[CAR_BUMP_REAR], GetCurrentAtomicObjectCB, &atomic);
			if(atomic)
				Vehicle_SetComponentAtomicAlpha(veh, atomic, blurAlpha);
		}
	}

	if(Vehicle_bWheelsOnlyCheat){
		// Use the C helper and retain the original typed SDK result
		RpAtomicRender((RpAtomic*)((RwObject*)GetFirstObject(au->m_aCarNodes[CAR_WHEEL_RB])));
		// Use the C helper and retain the original typed SDK result
		RpAtomicRender((RpAtomic*)((RwObject*)GetFirstObject(au->m_aCarNodes[CAR_WHEEL_LB])));
		// Use the C helper and retain the original typed SDK result
		RpAtomicRender((RpAtomic*)((RwObject*)GetFirstObject(au->m_aCarNodes[CAR_WHEEL_RF])));
		// Use the C helper and retain the original typed SDK result
		RpAtomicRender((RpAtomic*)((RwObject*)GetFirstObject(au->m_aCarNodes[CAR_WHEEL_LF])));
		if(au->m_aCarNodes[CAR_WHEEL_RM])
			// Use the C helper and retain the original typed SDK result
			RpAtomicRender((RpAtomic*)((RwObject*)GetFirstObject(au->m_aCarNodes[CAR_WHEEL_RM])));
		if(au->m_aCarNodes[CAR_WHEEL_LM])
			// Use the C helper and retain the original typed SDK result
			RpAtomicRender((RpAtomic*)((RwObject*)GetFirstObject(au->m_aCarNodes[CAR_WHEEL_LM])));
	}else
		Entity_RenderImpl((CEntity*)veh);
}

int32
Automobile_ProcessEntityCollision(CVehicle *veh, CEntity *ent, CColPoint *colpoints)
{
	CAutomobileData *au = AUTO(veh);
	CVehicleData *vd = VEH(veh);
	CPhysicalData *ph = PHYS(veh);
	CEntityData *ed = ENT(veh);
	int i;
	CColModel *colModel;

	if(ed->m_status != STATUS_SIMPLE)
		vd->bVehicleColProcessed = true;

	if(vd->bUsingSpecialColModel)
		colModel = &World_Players[World_PlayerInFocus].m_ColModel;
	else
		colModel = EntityColModel(veh);

	int numWheelCollisions = 0;
	float prevRatios[4] = { 0.0f, 0.0f, 0.0f, 0.0f};
	for(i = 0; i < 4; i++)
		prevRatios[i] = au->m_aSuspensionSpringRatio[i];

	if(ph->m_bIsVehicleBeingShifted || ph->bSkipLineCol || (ENT(ent)->m_type == ENTITY_TYPE_PED) ||
	   ed->m_modelIndex == MI_DODO && (ENT(ent)->m_type == ENTITY_TYPE_VEHICLE))
		colModel->numLines = 0;

	int numCollisions = CollisionModel_ProcessColModels(MAT(veh)->f, colModel, MAT(ent)->f, EntityColModel(ent), colpoints, au->m_aWheelColPoints, au->m_aSuspensionSpringRatio, &Collision_ms_colModelCache);

	// m_aSuspensionSpringRatio are now set to the point where the tyre touches ground.
	// In ProcessControl these will be re-normalized to ignore the tyre radius.

	if(colModel->numLines){
		for(i = 0; i < 4; i++)
			if(au->m_aSuspensionSpringRatio[i] < 1.0f && au->m_aSuspensionSpringRatio[i] < prevRatios[i]){
				numWheelCollisions++;

				// wheel is touching a physical
				if((ENT(ent)->m_type == ENTITY_TYPE_VEHICLE) || (ENT(ent)->m_type == ENTITY_TYPE_OBJECT)){
					CPhysical *phys = (CPhysical*)ent;

					au->m_aGroundPhysical[i] = phys;
					References_RegisterReference((CEntity*)phys, ((CEntity**)&au->m_aGroundPhysical[i]));
					PVEC(au->m_aGroundOffset[i]) = VSub(CVOf(au->m_aWheelColPoints[i].point), POS(phys)); // rouz edit (Claude)
				}

				ph->m_nSurfaceTouched = au->m_aWheelColPoints[i].surfaceB;
				if((ENT(ent)->m_type == ENTITY_TYPE_BUILDING))
					vd->m_pCurGroundEntity = ent;
			}
	}else
		colModel->numLines = 4;

	if(numCollisions > 0 || numWheelCollisions > 0){
		Physical_AddCollisionRecordImpl((CEntity*)veh, ent);
		if(!(ENT(ent)->m_type == ENTITY_TYPE_BUILDING))
			Physical_AddCollisionRecordImpl((CEntity*)((CPhysical*)ent), (CEntity*)veh);

		if(numCollisions > 0)
			if((ENT(ent)->m_type == ENTITY_TYPE_BUILDING) ||
			   (ENT(ent)->m_type == ENTITY_TYPE_OBJECT) && PHYS(((CPhysical*)ent))->bInfiniteMass)
				ed->bHasHitWall = true;
	}

	return numCollisions;
}

static int16 nLastControlInput;
static float fMouseCentreRange = 0.35f;
static float fMouseSteerSens = -0.0035f;
static float fMouseCentreMult = 0.975f;

//+ rouz edit (Claude)
// Slip angle of the front tyres the realistic steering allows on top of the angle that uses all the grip, near their peak grip
#define REALISTIC_STEER_PEAK_SLIP DEGTORAD(4.0f)

// In the realistic physics mode the player steers like a driver who only turns the wheels as far as the tyres can follow,
// the angle that turns the car with all the grip of a dry road at this speed plus a few degrees of slip
static float
RealisticSteerAngle(CVehicle *veh, float steerAngle, float speed)
{
	CVehicleData *vd = VEH(veh);
	CColModel *colModel;
	float wheelBase, mu, maxAngle;

	if (!rouz.realistic_physics)
		return steerAngle;

	// Wheelbase from the spring lines of the left wheels
	colModel = vd->bUsingSpecialColModel ? &World_Players[World_PlayerInFocus].m_ColModel : EntityColModel(veh);
	if (colModel == NULL || colModel->numLines < 4)
		return steerAngle;
	wheelBase = Abs(colModel->lines[CARWHEEL_FRONT_LEFT].p0.y - colModel->lines[CARWHEEL_REAR_LEFT].p0.y);

	// Angle that turns with all the grip at this speed, tan = wheelbase * mu g / v^2
	mu = vd->pHandling->fTractionMultiplier / REALISTIC_CAR_TYPICAL_TRACTION;
	maxAngle = atanf(wheelBase * mu * GRAVITY / Max(speed * speed, 1e-6f)) + REALISTIC_STEER_PEAK_SLIP;
	return Clamp(steerAngle, -maxAngle, maxAngle);
}
//- rouz edit (Claude)

void
Automobile_ProcessControlInputs(CVehicle *veh, uint8 pad)
{
	CAutomobileData *au = AUTO(veh);
	CVehicleData *vd = VEH(veh);
	CPhysicalData *ph = PHYS(veh);
	CEntityData *ed = ENT(veh);
	float speed = VDot(PVEC(ph->m_vecMoveSpeed), FWD(veh));

	if(!Pad_GetExitVehicle(Pad_GetPad(pad)) ||
	   vd->pDriver && PED(vd->pDriver)->m_pVehicleAnim && (PED(vd->pDriver)->m_pVehicleAnim->animId == ANIM_STD_ROLLOUT_LHS ||
	                                          PED(vd->pDriver)->m_pVehicleAnim->animId == ANIM_STD_ROLLOUT_RHS))
		vd->bIsHandbrakeOn = !!Pad_GetHandBrake(Pad_GetPad(pad));
	else
		vd->bIsHandbrakeOn = true;

	// Steer left/right
	if(Camera_m_bUseMouse3rdPerson && !Vehicle_m_bDisableMouseSteering){
		if(Input_GetMouseX() != 0.0f){ // rouz edit (ChatGPT)
			// Delegate the steering with the mouse to the C implementation
			vd->m_fSteerInput = AutomobileLogic_SteerMouse(vd->m_fSteerInput, Input_GetMouseX(), fMouseSteerSens, fMouseCentreRange, fMouseCentreMult, (*Timer_GetTimeStep()));
			nLastControlInput = 2;
		}else if(Pad_GetSteeringLeftRight(Pad_GetPad(pad)) || nLastControlInput != 2){
			// mouse hasn't move, steer with pad like below
			// Delegate the steering step to the C implementation
			vd->m_fSteerInput = AutomobileLogic_SteerPad(vd->m_fSteerInput, Pad_GetSteeringLeftRight(Pad_GetPad(pad)), (*Timer_GetTimeStep()));
			nLastControlInput = 0;
		}
	}else{
		// Delegate the steering step to the C implementation
		vd->m_fSteerInput = AutomobileLogic_SteerPad(vd->m_fSteerInput, Pad_GetSteeringLeftRight(Pad_GetPad(pad)), (*Timer_GetTimeStep()));
		nLastControlInput = 0;
	}
	// Delegate the limit to the C implementation
	vd->m_fSteerInput = VehicleLogic_ClampValue(vd->m_fSteerInput, -1.0f, 1.0f);

	// Accelerate/Brake
	// Delegate the pedals to the C implementation
	bool burnout;
	AutomobileLogic_Pedals(speed, Pad_GetAccelerate(Pad_GetPad(pad)), Pad_GetBrake(Pad_GetPad(pad)), ed->m_modelIndex == MI_DODO, &vd->m_fGasPedal, &vd->m_fBrakePedal, &burnout);
	if(burnout)
		au->m_doingBurnout = 1;

	// Actually turn wheels
	// Delegate the angle of the wheels to the C implementation
	vd->m_fSteerAngle = AutomobileLogic_WheelAngle(vd->m_fSteerInput, vd->pHandling->fSteeringLock);
	vd->m_fSteerAngle = RealisticSteerAngle(veh, vd->m_fSteerAngle, speed);	// rouz edit (Claude)

	if(vd->bComedyControls){
		// Delegate the comedy controls to the C implementation
		vd->m_comedyControlState = AutomobileLogic_ComedyControls(vd->m_comedyControlState, General_GetRandomNumber() % 10, &vd->m_fSteerAngle);
	}else
		vd->m_comedyControlState = 0;

	// Brake if player isn't in control
	// BUG: game always uses pad 0 here
#ifdef FIX_BUGS
	if((Pad_ArePlayerControlsDisabled((Pad_GetPad(pad))))){
#else
	if((Pad_ArePlayerControlsDisabled((Pad_GetPad(0))))){
#endif
		vd->m_fBrakePedal = 1.0f;
		vd->bIsHandbrakeOn = true;
		vd->m_fGasPedal = 0.0f;

		PlayerPed_KeepAreaAroundPlayerClear((CPed*)FindPlayerPed());

		// slow down car immediately
		speed = VMag(PVEC(ph->m_vecMoveSpeed));
		if(speed > 0.28f)
			PVEC(ph->m_vecMoveSpeed) = VScale(PVEC(ph->m_vecMoveSpeed), 0.28f / speed); // rouz edit (Claude)
	}
}

void
Automobile_FireTruckControl(CVehicle *veh)
{
	CAutomobileData *au = AUTO(veh);
	CEntityData *ed = ENT(veh);
	if(veh == FindPlayerVehicle()){
		if(!Pad_GetCarGunFired(Pad_GetPad(0)))
			return;
#ifdef FREE_CAM
		if (!Camera_bFreeCam)
#endif
		{
			au->m_fCarGunLR += Pad_GetCarGunLeftRight(Pad_GetPad(0)) * 0.00025f * (*Timer_GetTimeStep());
			au->m_fCarGunUD += Pad_GetCarGunUpDown(Pad_GetPad(0)) * 0.0001f * (*Timer_GetTimeStep());
		}
		// Delegate the limit to the C implementation
		au->m_fCarGunUD = VehicleLogic_ClampValue(au->m_fCarGunUD, 0.05f, 0.3f);


		CVector cannonPos = V3(0.0f, 1.5f, 1.9f);
		cannonPos = MMulV(MAT(veh), cannonPos); // rouz edit (Claude)
		// Delegate the direction of the cannon to the C implementation
		CVector cannonDirC;
		Automobile_CannonDirection(au->m_fCarGunLR, au->m_fCarGunUD, &cannonDirC);
		CVector cannonDir = V3(cannonDirC.x, cannonDirC.y, cannonDirC.z);
		cannonDir = MatTimes3x3(veh, cannonDir);
		cannonDir.z += (General_GetRandomNumber()&0xF)/1000.0f;
		// Enter the C water-cannon algorithm with the original owner expressions
		WaterCannons_UpdateOneLegacy((uintptr)veh, &cannonPos, &cannonDir);
	}else if(ed->m_status == STATUS_PHYSICS){
		CFire *fire = FireManager_FindFurthestFire_NeverMindFireMen(&gFireManager,FireVec(POS(veh)), 10.0f, 35.0f);
		if(fire == nil)
			return;

		// Target cannon onto fire
		float targetAngle = General_GetATanOfXY(fire->m_vecPos.x-POS(veh).x, fire->m_vecPos.y-POS(veh).y);
		float fwdAngle = General_GetATanOfXY(FWD(veh).x, FWD(veh).y);
		float targetCannonAngle = fwdAngle - targetAngle;
		float angleDelta = (*Timer_GetTimeStep())*0.01f;
		float cannonDelta = targetCannonAngle - au->m_fCarGunLR;
		// Delegate the angle wrapping to the C implementation
		cannonDelta = General_RaiseBelow(cannonDelta, PI, TWOPI);
		cannonDelta = General_ReduceAbove(cannonDelta, PI, TWOPI);
		// Delegate the turning of the cannon towards the fire to the C implementation
		au->m_fCarGunLR = Automobile_CannonTrackStep(au->m_fCarGunLR, targetCannonAngle, cannonDelta, angleDelta);

		// Go up and down a bit
		// Delegate the vertical angle of the cannon to the C implementation
		au->m_fCarGunUD = Automobile_AIFireTruckGunUD((*Timer_GetTimeInMilliseconds()));

		// Spray water every once in a while
		if(((*Timer_GetTimeInMilliseconds())>>10) & 3){
			CVector cannonPos = V3(0.0f, 0.0f, 2.2f);	// different position than player's firetruck!
			cannonPos = MMulV(MAT(veh), cannonPos); // rouz edit (Claude)
			// Delegate the direction of the cannon to the C implementation
			CVector cannonDirC;
			Automobile_CannonDirection(au->m_fCarGunLR, au->m_fCarGunUD, &cannonDirC);
			CVector cannonDir = V3(cannonDirC.x, cannonDirC.y, cannonDirC.z);
			cannonDir = MatTimes3x3(veh, cannonDir);
			cannonDir.z += (General_GetRandomNumber()&0xF)/1000.0f;
			// Enter the C water-cannon algorithm with the original owner expressions
			WaterCannons_UpdateOneLegacy((uintptr)veh, &cannonPos, &cannonDir);
		}
	}
}

void
Automobile_TankControl(CVehicle *veh)
{
	CAutomobileData *au = AUTO(veh);
	CPhysicalData *ph = PHYS(veh);
	int i;

	// These coords are 1 unit higher then they should be relative to model center
	CVector turrentBase = V3(0.0f, -1.394f, 2.296f);
	CVector gunEnd = V3(0.0f, 1.813f, 2.979f);
	CVector baseToEnd = VSub(gunEnd, turrentBase); // rouz edit (Claude)

	if(veh != FindPlayerVehicle())
		return;
	if(World_Players[World_PlayerInFocus].m_WBState != WBSTATE_PLAYING)
		return;

	// Rotate turret
	float prevAngle = au->m_fCarGunLR;
#ifdef FREE_CAM
	if(!Camera_bFreeCam)
#endif
		au->m_fCarGunLR -= Pad_GetCarGunLeftRight(Pad_GetPad(0)) * 0.00015f * (*Timer_GetTimeStep());

	// Delegate the wrapping of the angle of the turret to the C implementation
	au->m_fCarGunLR = Automobile_TankTurretAngle(au->m_fCarGunLR);
	if(au->m_fCarGunLR != prevAngle)
		DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_TANK_TURRET_ROTATE, Abs(au->m_fCarGunLR - prevAngle));

	// Shoot
	if(Pad_CarGunJustDown(Pad_GetPad(0)) &&
	   (*Timer_GetTimeInMilliseconds()) > World_Players[World_PlayerInFocus].m_nTimeTankShotGun + 800){
		World_Players[World_PlayerInFocus].m_nTimeTankShotGun = (*Timer_GetTimeInMilliseconds());

		// more like -sin(angle), cos(angle), i.e. rotated (0,1,0)
		// Delegate the direction of the turret to the C implementation
		float turretXY[2];
		Automobile_TurretDirection(au->m_fCarGunLR, turretXY);
		CVector turretDir = V3(turretXY[0], turretXY[1], 0.0f);
		turretDir = MatTimes3x3(veh, turretDir);

		// Delegate the end of the gun to the C implementation
		CVector rotatedEndC;
		Automobile_TankGunEnd(au->m_fCarGunLR, &baseToEnd, &turrentBase, &rotatedEndC);
		CVector rotatedEnd = V3(rotatedEndC.x, rotatedEndC.y, rotatedEndC.z);

		CVector point1 = MMulV(MAT(veh), rotatedEnd); // rouz edit (Claude)
		CVector point2 = VAdd(point1, VScale(turretDir, 60.0f)); // rouz edit (Claude)
		PVEC(ph->m_vecMoveSpeed) = VSub(PVEC(ph->m_vecMoveSpeed), VScale(turretDir, 0.06f)); // rouz edit (Claude)
		PVEC(ph->m_vecMoveSpeed).z += 0.05f;

		Weapon_DoTankDoomAiming((CEntity*)FindPlayerVehicle(), (CEntity*)FindPlayerPed(), &point1, &point2);
		CColPoint colpoint;
		CEntity *entity = nil;
		ProcessLineOfSight(point1, point2, &colpoint, &entity, true, true, true, true, true, true, false, false);
		if(entity)
			point2 = VSub(CVOf(colpoint.point), VScale(VSub(CVOf(colpoint.point), point1), 0.04f)); // rouz edit (Claude)

		Explosion_AddNative((CEntity*)nil, (CEntity*)FindPlayerPed(), EXPLOSION_TANK_GRENADE, &point2, COLLISION_POINT_REF(point2), 0, true, -1.0f);

		// Add particles on the way to the explosion;
		float shotDist = VMag(VSub(point2, point1)); // rouz edit (Claude)
		int n = shotDist/4.0f;
		RwRGBA black = { 0, 0, 0, 0 };
		for(i = 0; i < n; i++){
			float f = (float)i/n;
			Particle_AddParticleColour(PARTICLE_HELI_DUST, VTMP(VAdd(point1, VScale(VSub(point2, point1), f))), VTMP(V3(0.0f, 0.0f, 0.0f)), nil, 0.1f, (const CRGBA*)&black, 0, 0, 0, 0); // rouz edit (Claude)
		}

		// More particles
		CVector shotDir = VSub(point2, point1); // rouz edit (Claude)
		(shotDir = VNormalise(shotDir));
		for(i = 0; i < 15; i++){
			float f = i/15.0f;
			Particle_AddParticleColour(PARTICLE_GUNSMOKE2, &point1, VTMP(VScale(VScale(shotDir, General_GetRandomNumberInRangeFloat(0.3f, 1.0f)), f)), nil, General_GetRandomNumberInRangeFloat(0.5f, 1.5f) * f, (const CRGBA*)&black, 0, 0, 0, 0); // rouz edit (Claude)
		}

		// And some gun flashes near the gun
		CVector flashPos = point1;
		CVector nullDir = V3(0.0f, 0.0f, 0.0f);
		int lifeSpan = 250;
		if(VMag(PVEC(ph->m_vecMoveSpeed)) > 0.08f){
			lifeSpan = 125;
			flashPos.x += 5.0f*PVEC(ph->m_vecMoveSpeed).x;
			flashPos.y += 5.0f*PVEC(ph->m_vecMoveSpeed).y;
		}
		Particle_AddParticleColour(PARTICLE_GUNFLASH, &flashPos, &nullDir, nil, 0.4f, (const CRGBA*)&black, 0, 0, 0, lifeSpan);
		flashPos = VAdd(flashPos, VScale(shotDir, 0.3f)); // rouz edit (Claude)
		Particle_AddParticleColour(PARTICLE_GUNFLASH, &flashPos, &nullDir, nil, 0.2f, (const CRGBA*)&black, 0, 0, 0, lifeSpan);
		flashPos = VAdd(flashPos, VScale(shotDir, 0.1f)); // rouz edit (Claude)
		Particle_AddParticleColour(PARTICLE_GUNFLASH, &flashPos, &nullDir, nil, 0.15f, (const CRGBA*)&black, 0, 0, 0, lifeSpan);
	}
}

#define HYDRAULIC_UPPER_EXT (-0.16f)
#define HYDRAULIC_LOWER_EXT (0.16f)

void
Automobile_HydraulicControl(CVehicle *veh)
{
	CAutomobileData *au = AUTO(veh);
	CVehicleData *vd = VEH(veh);
	CPhysicalData *ph = PHYS(veh);
	CEntityData *ed = ENT(veh);
	int i;
	float wheelPositions[4];
	VehicleModelInfoC *mi = (VehicleModelInfoC*)ModelRegistry_Get(ed->m_modelIndex); // rouz edit (ChatGPT)
	CColModel *normalColModel = ((CColModel*)((CBaseModelInfoData*)(mi))->m_colModel);
	float wheelRadius = 0.5f*mi->m_wheelScale;
	CPlayerInfo *playerInfo = &World_Players[World_PlayerInFocus];
	CColModel *specialColModel = &playerInfo->m_ColModel;

	if(ed->m_status != STATUS_PLAYER){
		// reset hydraulics for non-player cars

		if(!vd->bUsingSpecialColModel)
			return;
		if(specialColModel != nil)	// this is always true
			for(i = 0; i < 4; i++)
				wheelPositions[i] = specialColModel->lines[i].p0.z - au->m_aSuspensionSpringRatio[i]*au->m_aSuspensionLineLength[i];
		for(i = 0; i < 4; i++){
			au->m_aSuspensionSpringLength[i] = vd->pHandling->fSuspensionUpperLimit - vd->pHandling->fSuspensionLowerLimit;
			au->m_aSuspensionLineLength[i] = normalColModel->lines[i].p0.z - normalColModel->lines[i].p1.z;
			au->m_aSuspensionSpringRatio[i] = (normalColModel->lines[i].p0.z - wheelPositions[i]) / au->m_aSuspensionLineLength[i];
			if(au->m_aSuspensionSpringRatio[i] > 1.0f)
				au->m_aSuspensionSpringRatio[i] = 1.0f;
		}

		if(au->m_hydraulicState == 0)
			DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_HYDRAULIC_1, 0.0f);
		else if(au->m_hydraulicState >= 100)
			DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_HYDRAULIC_2, 0.0f);

		if(playerInfo->m_pVehicleEx == veh)
			playerInfo->m_pVehicleEx = nil;
		vd->bUsingSpecialColModel = false;
		au->m_hydraulicState = 0;
		return;
	}

	// Player car

	float normalUpperLimit = vd->pHandling->fSuspensionUpperLimit;
	float normalLowerLimit = vd->pHandling->fSuspensionLowerLimit;
	float normalSpringLength = normalUpperLimit - normalLowerLimit;
	float extendedUpperLimit = normalUpperLimit - 0.2f;
	float extendedLowerLimit = normalLowerLimit - 0.2f;
	float extendedSpringLength = extendedUpperLimit - extendedLowerLimit;

	if(!vd->bUsingSpecialColModel){
		// Init special col model

		if(playerInfo->m_pVehicleEx && playerInfo->m_pVehicleEx == veh)
			VEH(playerInfo->m_pVehicleEx)->bUsingSpecialColModel = false;
		playerInfo->m_pVehicleEx = veh;
		// Invoke the complete C collision owner at the original native lifetime or operation boundary
		ColModel_Assign(&playerInfo->m_ColModel,normalColModel);
		vd->bUsingSpecialColModel = true;
		specialColModel = &playerInfo->m_ColModel;

		if(au->m_fVelocityChangeForAudio > 0.1f)
			au->m_hydraulicState = 20;
		else{
			au->m_hydraulicState = 0;
			normalUpperLimit += HYDRAULIC_UPPER_EXT;
			normalSpringLength = normalUpperLimit - (normalLowerLimit+HYDRAULIC_LOWER_EXT);
			DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_HYDRAULIC_2, 0.0f);
		}

		// Setup suspension
		float normalLineLength = normalSpringLength + wheelRadius;
		CVector pos;
		for(i = 0; i < 4; i++){
			wheelPositions[i] = normalColModel->lines[i].p0.z - au->m_aSuspensionSpringRatio[i]*au->m_aSuspensionLineLength[i];
			VehicleModelInfo_GetWheelPosn(mi, i, &pos);
			pos.z += normalUpperLimit;
			specialColModel->lines[i].p0 = ToCV(pos);
			pos.z -= normalLineLength;
			specialColModel->lines[i].p1 = ToCV(pos);
			au->m_aSuspensionSpringLength[i] = normalSpringLength;
			au->m_aSuspensionLineLength[i] = normalLineLength;

			// Delegate the update of the spring ratio to the C implementation
			au->m_aSuspensionSpringRatio[i] = Automobile_HydraulicSpringRatio(au->m_aSuspensionSpringRatio[i], specialColModel->lines[i].p0.z, wheelPositions[i], au->m_aSuspensionLineLength[i]);
		}
		DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_HYDRAULIC_2, 0.0f);

		// Adjust col model
		VehicleModelInfo_GetWheelPosn(mi, 0, &pos);
		float minz = pos.z + extendedLowerLimit - wheelRadius;
		if(minz < specialColModel->boundingBox.min.z)
			specialColModel->boundingBox.min.z = minz;
		// Delegate the radius of the vehicle to the C implementation
		CVector radiusMin = CVOf(specialColModel->boundingBox.min);
		CVector radiusMax = CVOf(specialColModel->boundingBox.max);
		float radius = VehicleLogic_BoundingRadius(&radiusMin, &radiusMax);
		if(specialColModel->boundingSphere.radius < radius)
			specialColModel->boundingSphere.radius = radius;
		return;
	}

	if(playerInfo->m_WBState != WBSTATE_PLAYING)
		return;

	bool setPrevRatio = false;
	if(au->m_hydraulicState < 20 && au->m_fVelocityChangeForAudio > 0.2f){
		if(au->m_hydraulicState == 0){
			au->m_hydraulicState = 20;
			DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_HYDRAULIC_1, 0.0f);
			setPrevRatio = true;
		}else{
			au->m_hydraulicState++;
		}
	}else if(au->m_hydraulicState != 0){	// must always be true
		if(au->m_hydraulicState < 21 && au->m_fVelocityChangeForAudio < 0.1f){
			au->m_hydraulicState--;
			if(au->m_hydraulicState == 0)
				DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_HYDRAULIC_2, 0.0f);
		}
	}

	if(Pad_HornJustDown(Pad_GetPad(0))){
		// Switch between normal and extended

		if(au->m_hydraulicState < 100)
			au->m_hydraulicState = 100;
		else{
			if(au->m_fVelocityChangeForAudio > 0.1f)
				au->m_hydraulicState = 20;
			else
				au->m_hydraulicState = 0;
		}

		if(au->m_hydraulicState < 100){
			if(au->m_hydraulicState == 0){
				normalUpperLimit += HYDRAULIC_UPPER_EXT;
				normalLowerLimit += HYDRAULIC_LOWER_EXT;
				normalSpringLength = normalUpperLimit - normalLowerLimit;
			}

			// Reset suspension to normal
			float normalLineLength = normalSpringLength + wheelRadius;
			CVector pos;
			for(i = 0; i < 4; i++){
				wheelPositions[i] = specialColModel->lines[i].p0.z - au->m_aSuspensionSpringRatio[i]*au->m_aSuspensionLineLength[i];
				VehicleModelInfo_GetWheelPosn(mi, i, &pos);
				pos.z += normalUpperLimit;
				specialColModel->lines[i].p0 = ToCV(pos);
				pos.z -= normalLineLength;
				specialColModel->lines[i].p1 = ToCV(pos);
				au->m_aSuspensionSpringLength[i] = normalSpringLength;
				au->m_aSuspensionLineLength[i] = normalLineLength;

				// Delegate the update of the spring ratio to the C implementation
				au->m_aSuspensionSpringRatio[i] = Automobile_HydraulicSpringRatio(au->m_aSuspensionSpringRatio[i], specialColModel->lines[i].p0.z, wheelPositions[i], au->m_aSuspensionLineLength[i]);
			}
			DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_HYDRAULIC_2, 0.0f);
		}else{
			// Reset suspension to extended
			float extendedLineLength = extendedSpringLength + wheelRadius;
			CVector pos;
			for(i = 0; i < 4; i++){
				wheelPositions[i] = specialColModel->lines[i].p0.z - au->m_aSuspensionSpringRatio[i]*au->m_aSuspensionLineLength[i];
				VehicleModelInfo_GetWheelPosn(mi, i, &pos);
				pos.z += extendedUpperLimit;
				specialColModel->lines[i].p0 = ToCV(pos);
				pos.z -= extendedLineLength;
				specialColModel->lines[i].p1 = ToCV(pos);
				au->m_aSuspensionSpringLength[i] = extendedSpringLength;
				au->m_aSuspensionLineLength[i] = extendedLineLength;

				// Delegate the update of the spring ratio to the C implementation
				au->m_aSuspensionSpringRatio[i] = Automobile_HydraulicSpringRatio(au->m_aSuspensionSpringRatio[i], specialColModel->lines[i].p0.z, wheelPositions[i], au->m_aSuspensionLineLength[i]);

				setPrevRatio = true;
			}
			DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_HYDRAULIC_2, 0.0f);
		}
	}else{
		float suspChange[4];
		float maxDelta = 0.0f;

		// Delegate the lift of the wheels to the C implementation
		Automobile_HydraulicWheelLift(Pad_GetCarGunUpDown(Pad_GetPad(0)), Pad_GetCarGunLeftRight(Pad_GetPad(0)), suspChange);

		if(au->m_hydraulicState < 100){
			// Lowered, move wheels up

			if(au->m_hydraulicState == 0){
				normalUpperLimit += HYDRAULIC_UPPER_EXT;
				normalLowerLimit += HYDRAULIC_LOWER_EXT;
				normalSpringLength = normalUpperLimit - normalLowerLimit;
			}

			// Set suspension
			CVector pos;
			for(i = 0; i < 4; i++){
				if(suspChange[i] > 1.0f)
					suspChange[i] = 1.0f;

				float upperLimit = suspChange[i]*(extendedUpperLimit-normalUpperLimit) + normalUpperLimit;
				float springLength = suspChange[i]*(extendedSpringLength-normalSpringLength) + normalSpringLength;
				float lineLength = springLength + wheelRadius;

				wheelPositions[i] = specialColModel->lines[i].p0.z - au->m_aSuspensionSpringRatio[i]*au->m_aSuspensionLineLength[i];
				VehicleModelInfo_GetWheelPosn(mi, i, &pos);
				pos.z += upperLimit;
				specialColModel->lines[i].p0 = ToCV(pos);
				pos.z -= lineLength;
				if(Automobile_LineDeltaExceeds(pos.z, specialColModel->lines[i].p1.z, maxDelta))
					maxDelta = pos.z - specialColModel->lines[i].p1.z;
				specialColModel->lines[i].p1 = ToCV(pos);
				au->m_aSuspensionSpringLength[i] = springLength;
				au->m_aSuspensionLineLength[i] = lineLength;

				// Delegate the update of the spring ratio to the C implementation
				au->m_aSuspensionSpringRatio[i] = Automobile_HydraulicSpringRatio(au->m_aSuspensionSpringRatio[i], specialColModel->lines[i].p0.z, wheelPositions[i], au->m_aSuspensionLineLength[i]);
			}
		}else{
			if(au->m_hydraulicState < 104)
				au->m_hydraulicState++;

			if(au->m_fVelocityChangeForAudio < 0.1f){
				normalUpperLimit += HYDRAULIC_UPPER_EXT;
				normalLowerLimit += HYDRAULIC_LOWER_EXT;
				normalSpringLength = normalUpperLimit - normalLowerLimit;
			}

			// Set suspension
			CVector pos;
			for(i = 0; i < 4; i++){
				if(suspChange[i] > 1.0f)
					suspChange[i] = 1.0f;

				float upperLimit = suspChange[i]*(normalUpperLimit-extendedUpperLimit) + extendedUpperLimit;
				float springLength = suspChange[i]*(normalSpringLength-extendedSpringLength) + extendedSpringLength;
				float lineLength = springLength + wheelRadius;

				wheelPositions[i] = specialColModel->lines[i].p0.z - au->m_aSuspensionSpringRatio[i]*au->m_aSuspensionLineLength[i];
				VehicleModelInfo_GetWheelPosn(mi, i, &pos);
				pos.z += upperLimit;
				specialColModel->lines[i].p0 = ToCV(pos);
				pos.z -= lineLength;
				if(Automobile_LineDeltaExceeds(pos.z, specialColModel->lines[i].p1.z, maxDelta))
					maxDelta = pos.z - specialColModel->lines[i].p1.z;
				specialColModel->lines[i].p1 = ToCV(pos);
				au->m_aSuspensionSpringLength[i] = springLength;
				au->m_aSuspensionLineLength[i] = lineLength;

				// Delegate the update of the spring ratio to the C implementation
				au->m_aSuspensionSpringRatio[i] = Automobile_HydraulicSpringRatio(au->m_aSuspensionSpringRatio[i], specialColModel->lines[i].p0.z, wheelPositions[i], au->m_aSuspensionLineLength[i]);
			}
		}

		float limitDiff = extendedLowerLimit - normalLowerLimit;
		float f;

		// Delegate the loudness of the hydraulics to the C implementation
		if(Automobile_HydraulicSoundLevel(maxDelta, limitDiff, &f)){
			DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_HYDRAULIC_3, f);
			if(f < 0.4f || f > 0.6f)
				setPrevRatio = true;
			if(f < 0.25f)
				DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_HYDRAULIC_2, 0.0f);
			else if(f > 0.75f)
				DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_HYDRAULIC_1, 0.0f);
		}
	}

	if(setPrevRatio)
		for(i = 0; i < 4; i++){
			// Delegate the previous spring ratio to the C implementation
			au->m_aSuspensionSpringRatioPrev[i] = Automobile_PrevSpringRatio(au->m_aSuspensionSpringRatio[i], au->m_aSuspensionSpringLength[i], au->m_aSuspensionLineLength[i]);
		}
}

void
Automobile_ProcessBuoyancy(CVehicle *veh)
{
	CAutomobileData *au = AUTO(veh);
	CVehicleData *vd = VEH(veh);
	CPhysicalData *ph = PHYS(veh);
	CEntityData *ed = ENT(veh);
	int i;
	CVector impulse, point;

	if(Buoyancy_ProcessBuoyancy((CEntity*)veh, ph->m_fBuoyancy, &point, &impulse)){
		ed->bTouchingWater = true;
		// Delegate the ratio of the impulse and the water resistance to the C implementation
		float impulseRatio = Automobile_WaterImpulseRatio(impulse.z, ph->m_fMass, (*Timer_GetTimeStep()));
		float waterResistance = Automobile_WaterResistance(impulseRatio, (*Timer_GetTimeStep()));
		PVEC(ph->m_vecMoveSpeed) = VScale(PVEC(ph->m_vecMoveSpeed), waterResistance); // rouz edit (Claude)
		PVEC(ph->m_vecTurnSpeed) = VScale(PVEC(ph->m_vecTurnSpeed), waterResistance); // rouz edit (Claude)

		bool heliHitWaterHard = false;
		if((!!(vd->pHandling->Flags & HANDLING_IS_HELI)) && au->m_aWheelSpeed[1] > 0.15f){
			if(ed->m_modelIndex == MI_SEASPAR){
				if(impulseRatio > 3.0f){
					au->m_aWheelSpeed[1] = 0.0f;
					heliHitWaterHard = true;
				}
			}else{
				// Delegate the divisor of the impulse to the C implementation
				float strength = Automobile_WaterImpactDivisor(impulseRatio);
				MoveForce(veh, VDiv(VScale(impulse, -2.0f), strength)); // rouz edit (Claude)
				TurnForce(veh, VDiv(VNeg(impulse), strength), point); // rouz edit (Claude)
				if(impulseRatio > 0.9f){
					au->m_aWheelSpeed[1] = 0.0f;
					heliHitWaterHard = true;
				}else
					return;
			}
		}

		ed->bTouchingWater = true;
		MoveForce(veh, impulse);
		TurnForce(veh, impulse, point);
		CVector initialSpeed = PVEC(ph->m_vecMoveSpeed);

		// Delegate the test for the drowning to the C implementation
		if(Automobile_IsDrowning(ed->m_modelIndex == MI_SEASPAR, impulseRatio, UP(veh).z, Vehicle_bHoverCheat && ed->m_status == STATUS_PLAYER && UP(veh).z > 0.1f, heliHitWaterHard,
			au->m_aSuspensionSpringRatio[0] == 1.0f || au->m_aSuspensionSpringRatio[1] == 1.0f || au->m_aSuspensionSpringRatio[2] == 1.0f || au->m_aSuspensionSpringRatio[3] == 1.0f)){
			ph->bIsInWater = true;
			vd->bIsDrowning = true;
			if(PVEC(ph->m_vecMoveSpeed).z < -0.1f)
				PVEC(ph->m_vecMoveSpeed).z = -0.1f;

			if(vd->pDriver){
				PHYS(vd->pDriver)->bIsInWater = true;
				if(Ped_IsPlayer((CEntity*)vd->pDriver) || !au->bWaterTight)
					Ped_InflictDamage((CEntity*)vd->pDriver, nil, WEAPONTYPE_DROWNING, (*Timer_GetTimeStep()), PEDPIECE_TORSO, 0);
			}
			for(i = 0; i < vd->m_nNumMaxPassengers; i++)
				if(vd->pPassengers[i]){
					PHYS(vd->pPassengers[i])->bIsInWater = true;
					if(Ped_IsPlayer((CEntity*)vd->pPassengers[i]) || !au->bWaterTight)
						Ped_InflictDamage((CEntity*)vd->pPassengers[i], nil, WEAPONTYPE_DROWNING, (*Timer_GetTimeStep()), PEDPIECE_TORSO, 0);
				}
		}else{
			ph->bIsInWater = false;
			vd->bIsDrowning = false;
		}
		static uint32 nGenerateRaindrops = 0;
		static uint32 nGenerateWaterCircles = 0;

		if(initialSpeed.z < -0.1f && impulse.z > 0.3f || heliHitWaterHard){
			RwRGBA color;
			// Delegate the colour channels of the splash to the C implementation
			color.red = Automobile_WaterSplashChannel(TimeCycle_GetDirectionalRed(), TimeCycle_GetAmbientRed_Obj());
			color.green = Automobile_WaterSplashChannel(TimeCycle_GetDirectionalGreen(), TimeCycle_GetAmbientGreen_Obj());
			color.blue = Automobile_WaterSplashChannel(TimeCycle_GetDirectionalBlue(), TimeCycle_GetAmbientBlue_Obj());
			color.alpha = General_GetRandomNumberInRangeInt(0, 32) + 128;
			CVector target = V3(0.0f, 0.0f, General_GetRandomNumberInRangeFloat(0.15f, 0.45f));
			ParticleObject_AddObjectFull(POBJECT_CAR_WATER_SPLASH, VTMP(POS(veh)), &target, 0.0f, 75, (const CRGBA*)&color, true);

			nGenerateRaindrops = (*Timer_GetTimeInMilliseconds()) + 300;
			nGenerateWaterCircles = (*Timer_GetTimeInMilliseconds()) + 60;

			if(heliHitWaterHard){
				CVector right = VCross(FWD(veh), V3(0.0f, 0.0f, 1.0f));
				ParticleObject_AddObjectFull(POBJECT_CAR_WATER_SPLASH, VTMP(VAdd(POS(veh), right)), &target, 0.0f, 75, (const CRGBA*)&color, true); // rouz edit (Claude)
				ParticleObject_AddObjectFull(POBJECT_CAR_WATER_SPLASH, VTMP(VSub(POS(veh), right)), &target, 0.0f, 75, (const CRGBA*)&color, true); // rouz edit (Claude)
			}

			if(PVEC(ph->m_vecMoveSpeed).z < -0.2f)
				PVEC(ph->m_vecMoveSpeed).z = -0.2f;
			DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_WATER_FALL, 0.0f);
		}

		if(nGenerateWaterCircles > 0 && nGenerateWaterCircles <= (*Timer_GetTimeInMilliseconds())){
			CVector pos = POS(veh);
			float waterLevel = 0.0f;
			if(WaterLevel_GetWaterLevelXYZ(pos.x, pos.y, pos.z, &waterLevel, false))
				pos.z = waterLevel;
			static RwRGBA black;
			if(pos.z != 0.0f){
				nGenerateWaterCircles = 0;
				pos.z += 1.0f;
				for(i = 0; i < 4; i++){
					CVector p = pos;
					p.x += General_GetRandomNumberInRangeFloat(-2.5f, 2.5f);
					p.y += General_GetRandomNumberInRangeFloat(-2.5f, 2.5f);
					Particle_AddParticleColour(PARTICLE_RAIN_SPLASH_BIGGROW, &p, VTMP(V3(0.0f, 0.0f, 0.0f)), nil, 0.0f, (const CRGBA*)&black, 0, 0, 0, 0);
				}
			}
		}

		if(nGenerateRaindrops > 0 && nGenerateRaindrops <= (*Timer_GetTimeInMilliseconds())){
			CVector pos = POS(veh);
			float waterLevel = 0.0f;
			if(WaterLevel_GetWaterLevelXYZ(pos.x, pos.y, pos.z, &waterLevel, false))
				pos.z = waterLevel;
			static RwRGBA black;
			if(pos.z >= 0.0f){
				nGenerateRaindrops = 0;
				pos.z += 0.5f;
				ParticleObject_AddObjectFull(POBJECT_SPLASHES_AROUND, &pos, VTMP(V3(0.0f, 0.0f, 0.0f)), 6.5f, 2500, (const CRGBA*)&black, true);
			}
		}
	}else{
		ph->bIsInWater = false;
		vd->bIsDrowning = false;
		ed->bTouchingWater = false;

		static RwRGBA splashCol = {155, 155, 185, 196};
		static RwRGBA smokeCol = {255, 255, 255, 255};

		for(i = 0; i < 4; i++){
			if(au->m_aSuspensionSpringRatio[i] < 1.0f && au->m_aWheelColPoints[i].surfaceB == SURFACE_WATER){
				CVector pos = VSub(VAdd(CVOf(au->m_aWheelColPoints[i].point), VScale(UP(veh), 0.3f)), POS(veh)); // rouz edit (Claude)
				CVector vSpeed = PointSpeed(veh, pos);
				vSpeed.z = 0.0f;
				float fSpeed = VMagSqr(vSpeed);
				if(fSpeed > sq(0.05f)){
					fSpeed = Sqrt(fSpeed);

					float size = Automobile_WheelSplashSize(fSpeed);
					CVector right = VAdd(VScale(RIGHT(veh), 0.2f * fSpeed), VScale(vSpeed, 0.2f)); // rouz edit (Claude)

					Particle_AddParticleColour(PARTICLE_PED_SPLASH, VTMP(VAdd(pos, POS(veh))), VTMP(VScale(right, -0.5f)), nil, size, (const CRGBA*)&splashCol, General_GetRandomNumberInRangeFloat(0.0f, 10.0f), General_GetRandomNumberInRangeFloat(0.0f, 90.0f), 1, 0); // rouz edit (Claude)

					Particle_AddParticleColour(PARTICLE_RUBBER_SMOKE, VTMP(VAdd(pos, POS(veh))), VTMP(VScale(right, -0.6f)), nil, size, (const CRGBA*)&smokeCol, 0, 0, 0, 0); // rouz edit (Claude)

					if(((*Timer_GetFrameCounter()) & 0xF) == 0)
						DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_SPLASH, 2000.0f*fSpeed);
				}
			}
		}
	}
}

void
Automobile_DoDriveByShootings(CVehicle *veh)
{
	CAutomobileData *au = AUTO(veh);
	CVehicleData *vd = VEH(veh);
	CAnimBlendAssociation *anim = nil;
	CPlayerInfo* playerInfo = PlayerPed_GetPlayerInfo((CPed*)((CPlayerPed*)vd->pDriver));
	if (playerInfo && !playerInfo->m_bDriveByAllowed)
		return;

	CWeaponData *weapon = PedWeapon(vd->pDriver);
	if(WeaponInfo_GetWeaponInfo(weapon->m_eWeaponType)->m_nWeaponSlot != WEAPONSLOT_SUBMACHINEGUN)
		return;

	Weapon_Update(weapon, PHYS(vd->pDriver)->m_audioEntityId, nil);

	bool lookingLeft = false;
	bool lookingRight = false;
	if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_TOPDOWN ||
	   TheCamera.m_bObbeCinematicCarCamOn){
		if(Pad_GetLookLeft(Pad_GetPad(0)))
			lookingLeft = true;
		if(Pad_GetLookRight(Pad_GetPad(0)))
			lookingRight = true;
	}else{
		if(TheCamera.Cams[TheCamera.ActiveCam].LookingLeft)
			lookingLeft = true;
		if(TheCamera.Cams[TheCamera.ActiveCam].LookingRight)
			lookingRight = true;
	}

	AnimationId rightAnim = ANIM_STD_CAR_DRIVEBY_RIGHT;
	AnimationId leftAnim = ANIM_STD_CAR_DRIVEBY_LEFT;
	if (VEH(PED(vd->pDriver)->m_pMyVehicle)->bLowVehicle) {
		rightAnim = ANIM_STD_CAR_DRIVEBY_RIGHT_LO;
		leftAnim = ANIM_STD_CAR_DRIVEBY_LEFT_LO;
	}

	if(lookingLeft || lookingRight){
		if(lookingLeft){
			anim = RpAnimBlendClumpGetAssociation(((RpClump*)ENT(vd->pDriver)->m_rwObject), rightAnim);
			if(anim)
				anim->blendDelta = -1000.0f;
			anim = RpAnimBlendClumpGetAssociation(((RpClump*)ENT(vd->pDriver)->m_rwObject), leftAnim);
			if(anim == nil || anim->blendDelta < 0.0f)
				// Use the complete C animation manager at the original call boundary
				anim = AnimManager_AddAnimation(((RpClump*)ENT(vd->pDriver)->m_rwObject), ASSOCGRP_STD, leftAnim);
		}else if(VEH(PED(vd->pDriver)->m_pMyVehicle)->pPassengers[0] == nil || TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_1STPERSON){
			anim = RpAnimBlendClumpGetAssociation(((RpClump*)ENT(vd->pDriver)->m_rwObject), leftAnim);
			if(anim)
				anim->blendDelta = -1000.0f;
			anim = RpAnimBlendClumpGetAssociation(((RpClump*)ENT(vd->pDriver)->m_rwObject), rightAnim);
			if(anim == nil || anim->blendDelta < 0.0f)
				// Use the complete C animation manager at the original call boundary
				anim = AnimManager_AddAnimation(((RpClump*)ENT(vd->pDriver)->m_rwObject), ASSOCGRP_STD, rightAnim);
		}

		// Use the complete C association at the original native operation boundary
		if (!anim || !AnimAssociation_IsRunning(anim)) {
			if (Pad_GetCarGunFired(Pad_GetPad(0)) && (*Timer_GetTimeInMilliseconds()) > weapon->m_nTimer) {
				Weapon_FireFromCar(weapon, (CEntity*)veh, lookingLeft, true);
				weapon->m_nTimer = (*Timer_GetTimeInMilliseconds()) + 70;
			}
		}
	}else{
		Weapon_ReloadWeapon(weapon);
		anim = RpAnimBlendClumpGetAssociation(((RpClump*)ENT(vd->pDriver)->m_rwObject), leftAnim);
		if(anim)
			anim->blendDelta = -1000.0f;
		anim = RpAnimBlendClumpGetAssociation(((RpClump*)ENT(vd->pDriver)->m_rwObject), rightAnim);
		if(anim)
			anim->blendDelta = -1000.0f;
	}

	// TODO: what is this?
	if(!lookingLeft && au->m_weaponDoorTimerLeft > 0.0f){
		// Delegate the countdown of the timer to the C implementation
		au->m_weaponDoorTimerLeft = VehicleLogic_DecayToZero(au->m_weaponDoorTimerLeft, (*Timer_GetTimeStep())*0.1f);
		Automobile_ProcessOpenDoor(veh, CAR_DOOR_LF, ANIM_STD_NUM, au->m_weaponDoorTimerLeft);
	}
	if(!lookingRight && au->m_weaponDoorTimerRight > 0.0f){
		// Delegate the countdown of the timer to the C implementation
		au->m_weaponDoorTimerRight = VehicleLogic_DecayToZero(au->m_weaponDoorTimerRight, (*Timer_GetTimeStep())*0.1f);
		Automobile_ProcessOpenDoor(veh, CAR_DOOR_RF, ANIM_STD_NUM, au->m_weaponDoorTimerRight);
	}
}

void
Automobile_DoHoverSuspensionRatios(CVehicle *veh)
{
	int i;

	if(UP(veh).z < 0.1f)
		return;

	CColModel *colmodel = EntityColModel(veh);
	for(i = 0; i < 4; i++){
		float waterZ;
		CVector upper = MMulV(MAT(veh), CVOf(colmodel->lines[i].p0)); // rouz edit (Claude)
		CVector lower = MMulV(MAT(veh), CVOf(colmodel->lines[i].p1)); // rouz edit (Claude)
		// see if touching water, the wheel is changed in C
		if(WaterLevel_GetWaterLevelXYZ((lower).x, (lower).y, (lower).z, &waterZ, false))
			Automobile_HoverWheelInWater(AUTO(veh), i, &upper.x, &lower.x, waterZ);
	}
}

int32
Automobile_RcbanditCheckHitWheels(CVehicle *veh)
{
	int x, xmin, xmax;
	int y, ymin, ymax;

	// Delegate the range of sectors to the C implementation
	World_SectorRange(POS(veh).x - 2.0f, POS(veh).y - 2.0f, POS(veh).x + 2.0f, POS(veh).y + 2.0f, &xmin, &ymin, &xmax, &ymax);

	World_AdvanceCurrentScanCode();

	for(y = ymin; y <= ymax; y++)
		for(x = xmin; x <= xmax; x++){
			CSector *s = World_GetSector(x, y);
			if(Automobile_RcbanditCheck1CarWheels(veh, &s->m_lists[ENTITYLIST_VEHICLES]) ||
			   Automobile_RcbanditCheck1CarWheels(veh, &s->m_lists[ENTITYLIST_VEHICLES_OVERLAP]))
				return 1;
		}
	return 0;
}

int32
Automobile_RcbanditCheck1CarWheels(CVehicle *veh, CPtrList *list)
{
	static CMatrix matW2B = { 0 };
	int i;
	CPtrNode *node;
	CVehicle *car;
	CColModel *colModel = EntityColModel(veh);
	VehicleModelInfoC *mi;

	for(node = (*list).first; node; node = node->next){
		car = (CVehicle*)node->item;
		if(veh != car && (VEH(car)->m_vehType == VEHICLE_TYPE_CAR) && ENT(car)->m_modelIndex != MI_RCBANDIT &&
		   ENT(car)->m_scanCode != World_GetCurrentScanCode()){
			ENT(car)->m_scanCode = World_GetCurrentScanCode();

			// Delegate the check that the other car is close to the C implementation
			if(VehicleLogic_WithinSquare(POS(veh).x, POS(veh).y, POS(car).x, POS(car).y, 10.0f)){
				mi = (VehicleModelInfoC*)ModelRegistry_Get(ENT(car)->m_modelIndex); // rouz edit (ChatGPT)

				for(i = 0; i < 4; i++){
					if(AUTO(car)->m_aSuspensionSpringRatioPrev[i] < 1.0f || ENT(car)->m_status == STATUS_SIMPLE){
						CVector wheelPos;
						CColSphere sph;
						VehicleModelInfo_GetWheelPosn(mi, i, &wheelPos);
						MatrixMath_Invert(matW2B.f, (const float (*)[4])MAT(veh)->f); // rouz edit (Claude)
						sph.bounds.center = ToCV(MMulV(&matW2B, MMulV(MAT(car), wheelPos))); // rouz edit (Claude)
						sph.bounds.radius = mi->m_wheelScale*0.25f;
						if(CollisionTests_TestSphereBox(&sph.bounds, &colModel->boundingBox))
							return 1;
					}
				}
			}
		}
	}
	return 0;
}

void
Automobile_PlaceOnRoadProperly(CVehicle *veh)
{
	CVehicleData *vd = VEH(veh);
	CColPoint point;
	CEntity *entity;
	CColModel *colModel = EntityColModel(veh);
	float lenFwd, lenBack;
	float frontZ, rearZ;

	lenFwd = colModel->boundingBox.max.y;
	lenBack = -colModel->boundingBox.min.y;

	CVector front = V3(POS(veh).x + FWD(veh).x*lenFwd,
	              POS(veh).y + FWD(veh).y*lenFwd,
	              POS(veh).z + 5.0f);
	if(ProcessVerticalLine(front, POS(veh).z - 5.0f, &point, &entity, true, false, false, false, false, false, nil)){
		frontZ = point.point.z;
		vd->m_pCurGroundEntity = entity;
	}else{
		frontZ = vd->m_fMapObjectHeightAhead;
	}

	CVector rear = V3(POS(veh).x - FWD(veh).x*lenBack,
	             POS(veh).y - FWD(veh).y*lenBack,
	             POS(veh).z + 5.0f);
	if(ProcessVerticalLine(rear, POS(veh).z - 5.0f, &point, &entity, true, false, false, false, false, false, nil)){
		rearZ = point.point.z;
		vd->m_pCurGroundEntity = entity;
	}else{
		rearZ = vd->m_fMapObjectHeightBehind;
	}

	float len = lenFwd + lenBack;
	// Delegate the orientation and position of the car on the road to the C implementation
	const float frontXY[2] = { front.x, front.y };
	const float rearXY[2] = { rear.x, rear.y };
	CVector rightC;
	CVector forwardC;
	CVector upC;
	CVector posC;
	Automobile_RoadAlignedMatrix(frontXY, rearXY, frontZ, rearZ, len, Automobile_GetHeightAboveRoad(veh), &rightC, &forwardC, &upC, &posC);
	RIGHT(veh) = V3(rightC.x, rightC.y, rightC.z);
	FWD(veh) = V3(forwardC.x, forwardC.y, forwardC.z);
	UP(veh) = V3(upC.x, upC.y, upC.z);
	POS(veh) = V3(posC.x, posC.y, posC.z);
}

void
Automobile_VehicleDamage(CEntity *car, float impulse, uint16 damagedPiece)
{
	CVehicle *veh = (CVehicle*)car;
	CAutomobileData *au = AUTO(veh);
	CVehicleData *vd = VEH(veh);
	CPhysicalData *ph = PHYS(veh);
	CEntityData *ed = ENT(veh);
	int i;
	float damageMultiplier = 0.333f;

	if(impulse == 0.0f){
		impulse = ph->m_fDamageImpulse;
		damagedPiece = ph->m_nDamagePieceType;
		damageMultiplier = 1.0f;
	}

	if(ed->m_status == STATUS_PLAYER && Stats_GetPercentageProgress() >= 100.0f)
		impulse *= 0.5f;

	CVector pos = V3(0.0f, 0.0f, 0.0f);

	if(!vd->bCanBeDamaged)
		return;

	if(ph->m_pDamageEntity && (ENT(ph->m_pDamageEntity)->m_type == ENTITY_TYPE_PED) && PED(((CPed*)ph->m_pDamageEntity))->bIsStanding){
		// Delegate the impulse of the ped to the C implementation
		impulse = Automobile_PedImpulseReduction(impulse, PVEC(PED(((CPed*)ph->m_pDamageEntity))->m_vecAnimMoveDelta).y, VDot(FWD(veh), PVEC(ph->m_vecDamageNormal)), PHYS(((CPed*)ph->m_pDamageEntity))->m_fMass);
	}

	// damage flipped over car
	if(UP(veh).z < 0.0f && veh != FindPlayerVehicle()){
		if(au->bNotDamagedUpsideDown || ed->m_status == STATUS_PLAYER_REMOTE || ph->bIsInWater)
			return;
		if(ed->m_status != STATUS_WRECKED)
			// Delegate the loss of health to the C implementation
			vd->m_fHealth = VehicleLogic_DecayToZero(vd->m_fHealth, 4.0f*(*Timer_GetTimeStep()));
	}

	float minImpulse = ed->m_modelIndex == MI_RCRAIDER || ed->m_modelIndex == MI_RCGOBLIN ? 1.0f : 25.0f;
	if(impulse > minImpulse && ed->m_status != STATUS_WRECKED){
		if(vd->bIsLawEnforcer &&
		   FindPlayerVehicle() && (CEntity*)FindPlayerVehicle() == ph->m_pDamageEntity &&
		   ed->m_status != STATUS_ABANDONED &&
		   VMag(PVEC(PHYS(FindPlayerVehicle())->m_vecMoveSpeed)) >= VMag(PVEC(ph->m_vecMoveSpeed)) &&
		   VMag(PVEC(PHYS(FindPlayerVehicle())->m_vecMoveSpeed)) > 0.1f)
			PlayerPed_SetWantedLevelNoDrop((CPlayerPed*)FindPlayerPed(), 1);

		if(ed->m_status == STATUS_PLAYER && impulse > 50.0f){
			// Delegate the frequency of the shake to the C implementation
			uint8 freq = Automobile_ShakeFrequency(impulse, ph->m_fMass);
			Pad_StartShake(Pad_GetPad(0), (40000/freq), freq);
		}

		if(ed->m_status != STATUS_PLAYER && ed->bOnlyDamagedByPlayer){
			if(ph->m_pDamageEntity != (CEntity*)FindPlayerPed() &&
			   ph->m_pDamageEntity != (CEntity*)FindPlayerVehicle())
				return;
		}

		if(ph->m_pDamageEntity && (ENT(ph->m_pDamageEntity)->m_type == ENTITY_TYPE_VEHICLE)){
			vd->m_nLastWeaponDamage = WEAPONTYPE_RAMMEDBYCAR;
			vd->m_pLastDamageEntity = ph->m_pDamageEntity;
		}

		if(ed->bCollisionProof)
			return;

		if(ph->m_pDamageEntity){
			if((ENT(ph->m_pDamageEntity)->m_type == ENTITY_TYPE_BUILDING) &&
			   VDot(PVEC(ph->m_vecDamageNormal), UP(veh)) > 0.6f)
				return;
		}

		int oldLightStatus[4];
		for(i = 0; i < 4; i++)
			oldLightStatus[i] = Damage_GetLightStatus(&au->Damage, (eLights)i);

		if(UP(veh).z > 0.0f || VMagSqr(PVEC(ph->m_vecMoveSpeed)) > 0.1f){
			float impulseMult = au->bMoreResistantToDamage ? 0.5f : 4.0f;

			switch(damagedPiece){
			case CAR_PIECE_BUMP_FRONT:
				Automobile_GetComponentWorldPosition(veh, CAR_BUMP_FRONT, &pos);
				Automobile_dmgDrawCarCollidingParticles(veh, pos, (impulse*damageMultiplier));
				if(Damage_ApplyDamage(&au->Damage, COMPONENT_BUMPER_FRONT, impulse*impulseMult, vd->pHandling->fCollisionDamageMultiplier))
					Automobile_SetBumperDamage(veh, CAR_BUMP_FRONT, VEHBUMPER_FRONT, false);
				if(au->m_aCarNodes[CAR_BONNET] && Damage_GetPanelStatus(&au->Damage, VEHBUMPER_FRONT) == PANEL_STATUS_MISSING){
			case CAR_PIECE_BONNET:
					Automobile_GetComponentWorldPosition(veh, CAR_BONNET, &pos);
					Automobile_dmgDrawCarCollidingParticles(veh, pos, (impulse*damageMultiplier));
					if(ed->m_modelIndex != MI_DODO)
					if(Damage_ApplyDamage(&au->Damage, COMPONENT_DOOR_BONNET, impulse*impulseMult, vd->pHandling->fCollisionDamageMultiplier))
						Automobile_SetDoorDamage((CEntity*)veh, CAR_BONNET, DOOR_BONNET, false);
				}
				break;

			case CAR_PIECE_BUMP_REAR:
				Automobile_GetComponentWorldPosition(veh, CAR_BUMP_REAR, &pos);
				Automobile_dmgDrawCarCollidingParticles(veh, pos, (impulse*damageMultiplier));
				if(Damage_ApplyDamage(&au->Damage, COMPONENT_BUMPER_REAR, impulse*impulseMult, vd->pHandling->fCollisionDamageMultiplier))
					Automobile_SetBumperDamage(veh, CAR_BUMP_REAR, VEHBUMPER_REAR, false);
				if(au->m_aCarNodes[CAR_BOOT] && Damage_GetPanelStatus(&au->Damage, VEHBUMPER_REAR) == PANEL_STATUS_MISSING){
			case CAR_PIECE_BOOT:
					Automobile_GetComponentWorldPosition(veh, CAR_BOOT, &pos);
					Automobile_dmgDrawCarCollidingParticles(veh, pos, (impulse*damageMultiplier));
					if(Damage_ApplyDamage(&au->Damage, COMPONENT_DOOR_BOOT, impulse*impulseMult, vd->pHandling->fCollisionDamageMultiplier))
						Automobile_SetDoorDamage((CEntity*)veh, CAR_BOOT, DOOR_BOOT, false);
				}
				break;

			case CAR_PIECE_DOOR_LF:
				Automobile_GetComponentWorldPosition(veh, CAR_DOOR_LF, &pos);
				Automobile_dmgDrawCarCollidingParticles(veh, pos, (impulse*damageMultiplier));
				if(Damage_ApplyDamage(&au->Damage, COMPONENT_DOOR_FRONT_LEFT, impulse*impulseMult, vd->pHandling->fCollisionDamageMultiplier))
					Automobile_SetDoorDamage((CEntity*)veh, CAR_DOOR_LF, DOOR_FRONT_LEFT, false);
				break;
			case CAR_PIECE_DOOR_RF:
				Automobile_GetComponentWorldPosition(veh, CAR_DOOR_RF, &pos);
				Automobile_dmgDrawCarCollidingParticles(veh, pos, (impulse*damageMultiplier));
				if(Damage_ApplyDamage(&au->Damage, COMPONENT_DOOR_FRONT_RIGHT, impulse*impulseMult, vd->pHandling->fCollisionDamageMultiplier))
					Automobile_SetDoorDamage((CEntity*)veh, CAR_DOOR_RF, DOOR_FRONT_RIGHT, false);
				break;
			case CAR_PIECE_DOOR_LR:
				Automobile_GetComponentWorldPosition(veh, CAR_DOOR_LR, &pos);
				Automobile_dmgDrawCarCollidingParticles(veh, pos, (impulse*damageMultiplier));
				if(Damage_ApplyDamage(&au->Damage, COMPONENT_DOOR_REAR_LEFT, impulse*impulseMult, vd->pHandling->fCollisionDamageMultiplier))
					Automobile_SetDoorDamage((CEntity*)veh, CAR_DOOR_LR, DOOR_REAR_LEFT, false);
				break;
			case CAR_PIECE_DOOR_RR:
				Automobile_GetComponentWorldPosition(veh, CAR_DOOR_RR, &pos);
				Automobile_dmgDrawCarCollidingParticles(veh, pos, (impulse*damageMultiplier));
				if(Damage_ApplyDamage(&au->Damage, COMPONENT_DOOR_REAR_RIGHT, impulse*impulseMult, vd->pHandling->fCollisionDamageMultiplier))
					Automobile_SetDoorDamage((CEntity*)veh, CAR_DOOR_RR, DOOR_REAR_RIGHT, false);
				break;

			case CAR_PIECE_WING_LF:
				Automobile_GetComponentWorldPosition(veh, CAR_WING_LF, &pos);
				Automobile_dmgDrawCarCollidingParticles(veh, pos, (impulse*damageMultiplier));
				if(Damage_ApplyDamage(&au->Damage, COMPONENT_PANEL_FRONT_LEFT, impulse*impulseMult, vd->pHandling->fCollisionDamageMultiplier))
					Automobile_SetPanelDamage((CEntity*)veh, CAR_WING_LF, VEHPANEL_FRONT_LEFT, false);
				break;
			case CAR_PIECE_WING_RF:
				Automobile_GetComponentWorldPosition(veh, CAR_WING_RF, &pos);
				Automobile_dmgDrawCarCollidingParticles(veh, pos, (impulse*damageMultiplier));
				if(Damage_ApplyDamage(&au->Damage, COMPONENT_PANEL_FRONT_RIGHT, impulse*impulseMult, vd->pHandling->fCollisionDamageMultiplier))
					Automobile_SetPanelDamage((CEntity*)veh, CAR_WING_RF, VEHPANEL_FRONT_RIGHT, false);
				break;
			case CAR_PIECE_WING_LR:
				Automobile_GetComponentWorldPosition(veh, CAR_WING_LR, &pos);
				Automobile_dmgDrawCarCollidingParticles(veh, pos, (impulse*damageMultiplier));
				if(Damage_ApplyDamage(&au->Damage, COMPONENT_PANEL_REAR_LEFT, impulse*impulseMult, vd->pHandling->fCollisionDamageMultiplier))
					Automobile_SetPanelDamage((CEntity*)veh, CAR_WING_LR, VEHPANEL_REAR_LEFT, false);
				break;
			case CAR_PIECE_WING_RR:
				Automobile_GetComponentWorldPosition(veh, CAR_WING_RR, &pos);
				Automobile_dmgDrawCarCollidingParticles(veh, pos, (impulse*damageMultiplier));
				if(Damage_ApplyDamage(&au->Damage, COMPONENT_PANEL_REAR_RIGHT, impulse*impulseMult, vd->pHandling->fCollisionDamageMultiplier))
					Automobile_SetPanelDamage((CEntity*)veh, CAR_WING_RR, VEHPANEL_REAR_RIGHT, false);
				break;

			case CAR_PIECE_WHEEL_LF:
			case CAR_PIECE_WHEEL_LR:
			case CAR_PIECE_WHEEL_RF:
			case CAR_PIECE_WHEEL_RR:
				break;

			case CAR_PIECE_WINDSCREEN:
				if(Damage_ApplyDamage(&au->Damage, COMPONENT_PANEL_WINDSCREEN, impulse*impulseMult, vd->pHandling->fCollisionDamageMultiplier)){
					uint8 oldStatus = Damage_GetPanelStatus(&au->Damage, VEHPANEL_WINDSCREEN);
					Automobile_SetPanelDamage((CEntity*)veh, CAR_WINDSCREEN, VEHPANEL_WINDSCREEN, false);
					if(oldStatus != Damage_GetPanelStatus(&au->Damage, VEHPANEL_WINDSCREEN)){
					//	DMAudio_PlayOneShot(m_audioEntityId, SOUND_CAR_WINDSHIELD_CRACK, 0.0f);
					}
				}
				break;
			}
		}

		// Delegate the damage to the C implementation
		float damage = Automobile_CollisionDamage(impulse, minImpulse, vd->pHandling->fCollisionDamageMultiplier, damageMultiplier,
			ed->m_modelIndex == MI_SECURICA && ph->m_pDamageEntity && ENT(ph->m_pDamageEntity)->m_status == STATUS_PLAYER,
			ed->m_modelIndex == MI_RCGOBLIN || ed->m_modelIndex == MI_RCRAIDER);

		if(damage > 0.0f){
			if(damage > 5.0f &&
			   vd->pDriver &&
			   ph->m_pDamageEntity && (ENT(ph->m_pDamageEntity)->m_type == ENTITY_TYPE_VEHICLE) &&
			   (veh != FindPlayerVehicle() || VEH(((CVehicle*)ph->m_pDamageEntity))->VehicleCreatedBy == MISSION_VEHICLE) &&
			   VEH(((CVehicle*)ph->m_pDamageEntity))->pDriver){
				if(Vehicle_GetAppearance(veh) == VEHICLE_APPEARANCE_CAR)
					Ped_Say((CEntity*)vd->pDriver, SOUND_PED_CRASH_CAR);
				else
					Ped_Say((CEntity*)vd->pDriver, SOUND_PED_CRASH_VEHICLE);
			}

			// Delegate the health left to the C implementation
			vd->m_fHealth = Automobile_HealthAfterDamage(vd->m_fHealth, damage, veh == FindPlayerVehicle(), vd->bTakeLessDamage, ph->m_pDamageEntity && ph->m_pDamageEntity == (CEntity*)FindPlayerVehicle());
		}

		// play sound if a light broke
		for(i = 0; i < 4; i++)
			if(oldLightStatus[i] != 1 && Damage_GetLightStatus(&au->Damage, (eLights)i) == 1){
				DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_LIGHT_BREAK, i);	// BUG? i?
				break;
			}
	}

	if(vd->m_fHealth < 250.0f){
		// Car is on fire
		if(Damage_GetEngineStatus(&au->Damage) < ENGINE_STATUS_ON_FIRE){
			// Set engine on fire and remember who did this
			Damage_SetEngineStatus(&au->Damage, ENGINE_STATUS_ON_FIRE);
			au->m_fFireBlowUpTimer = 0.0f;
			au->m_pSetOnFireEntity = ph->m_pDamageEntity;
			if(au->m_pSetOnFireEntity)
				References_RegisterReference((CEntity*)au->m_pSetOnFireEntity, (&au->m_pSetOnFireEntity));
		}
	}else{
		if(ed->m_modelIndex == MI_BFINJECT){
			if(vd->m_fHealth < 400.0f)
				Damage_SetEngineStatus(&au->Damage, 200);
			else if(vd->m_fHealth < 600.0f)
				Damage_SetEngineStatus(&au->Damage, 100);
		}
	}
}

void
Automobile_dmgDrawCarCollidingParticles(CVehicle *veh, CVector pos, float amount)
{
	CVehicleData *vd = VEH(veh);
	int i, n;

	if(!Entity_IsOnScreen((CEntity*)veh))
		return;

	// FindPlayerSpeed() unused

	n = (int)amount/20;

	for(i = 0; i < ((n+4)&0x1F); i++)
		Particle_AddParticle(PARTICLE_SPARK_SMALL, &pos, VTMP(V3(General_GetRandomNumberInRangeFloat(-0.1f, 0.1f),
			        General_GetRandomNumberInRangeFloat(-0.1f, 0.1f),
			        0.006f)), nil, 0.0f, 0, 0, 0, 0);

	for(i = 0; i < n+2; i++)
		Particle_AddParticle(PARTICLE_CARCOLLISION_DUST, VTMP(V3(General_GetRandomNumberInRangeFloat(-1.2f, 1.2f) + pos.x,
			        General_GetRandomNumberInRangeFloat(-1.2f, 1.2f) + pos.y,
			        pos.z)), VTMP(V3(0.0f, 0.0f, 0.0f)), nil, 0.5f, 0, 0, 0, 0);

	n = (int)amount/50 + 1;
	for(i = 0; i < n; i++)
		Particle_AddParticleColour(PARTICLE_CAR_DEBRIS, &pos, VTMP(V3(General_GetRandomNumberInRangeFloat(-0.25f, 0.25f),
			        General_GetRandomNumberInRangeFloat(-0.25f, 0.25f),
			        General_GetRandomNumberInRangeFloat(0.1f, 0.25f))), nil, General_GetRandomNumberInRangeFloat(0.02f, 0.08f), (const CRGBA*)&VehicleModelInfo_ms_vehicleColourTable[vd->m_currentColour1], General_GetRandomNumberInRangeInt(-40, 40), 0, General_GetRandomNumberInRangeInt(0, 4), 0);
}

float fDamagePosSpeedShift = 0.4f;
float fSpeedMult[] = {
	0.8f,
	0.75f,
	0.85f,
	0.9f,
	0.85f,
	0.85f
};

void
Automobile_AddDamagedVehicleParticles(CVehicle *veh)
{
	CAutomobileData *au = AUTO(veh);
	CVehicleData *vd = VEH(veh);
	CPhysicalData *ph = PHYS(veh);
	CEntityData *ed = ENT(veh);
	int i, n;

	if(veh == FindPlayerVehicle() && Camera_GetLookingForwardFirstPerson())
		return;
	if(veh != FindPlayerVehicle() && ((*Timer_GetFrameCounter()) + ed->m_randomSeed) & 1)
		return;
	if(vd->m_fHealth >= 650.0f)
		return;

	CVector direction = VScale(PVEC(ph->m_vecMoveSpeed), fSpeedMult[5]); // rouz edit (Claude)
	CVector damagePos = ((VehicleModelInfoC*)ModelRegistry_Get(ed->m_modelIndex))->m_positions[CAR_POS_HEADLIGHTS]; // rouz edit (ChatGPT)

	switch(Damage_GetDoorStatus(&au->Damage, DOOR_BONNET)){
	case DOOR_STATUS_OK:
	case DOOR_STATUS_SMASHED:
		// Bonnet is still there, smoke comes out at the edge
		damagePos = VAdd(damagePos, vecDAMAGE_ENGINE_POS_SMALL); // rouz edit (Claude)
		break;
	case DOOR_STATUS_SWINGING:
	case DOOR_STATUS_MISSING:
		// Bonnet is gone, smoke comes out at the engine
		damagePos = VAdd(damagePos, vecDAMAGE_ENGINE_POS_BIG); // rouz edit (Claude)
		break;
	}

	if(ed->m_modelIndex == MI_BFINJECT)
		damagePos = V3(0.3f, -1.5f, -0.1f);
	else if(ed->m_modelIndex == MI_CADDY)
		damagePos = V3(0.6f, -1.0f, -0.25f);
	else if((!!(vd->pHandling->Flags & HANDLING_IS_HELI))){
		damagePos.x = 0.4f*EntityColModel(veh)->boundingBox.max.x;
		damagePos.y = 0.2f*EntityColModel(veh)->boundingBox.min.y;
		damagePos.z = 0.3f*EntityColModel(veh)->boundingBox.max.z;
	}else
		damagePos.z += fDamagePosSpeedShift*(EntityColModel(veh)->boundingBox.max.z-damagePos.z) * VDot(FWD(veh), PVEC(ph->m_vecMoveSpeed));
	damagePos = MMulV(MAT(veh), damagePos); // rouz edit (Claude)
	damagePos.z += 0.15f;

	bool electric = vd->pHandling->Transmission.nEngineType == 'E';

	if(electric && vd->m_fHealth < 320.0f && vd->m_fHealth > 1.0f){
		direction = VScale(PVEC(ph->m_vecMoveSpeed), 0.85f); // rouz edit (Claude)
		direction = VAdd(direction, VScale(VScale(RIGHT(veh), General_GetRandomNumberInRangeFloat(0.0f, 0.04f)), (1.0f - 2.0f * VMag(PVEC(ph->m_vecMoveSpeed))))); // rouz edit (Claude)
		direction.z += 0.001f;
		n = (General_GetRandomNumber() & 7) + 2;
		for(i = 0; i < n; i++)
			Particle_AddParticle(PARTICLE_SPARK_SMALL, &damagePos, &direction, nil, 0.0f, 0, 0, 0, 0);
		if((((*Timer_GetFrameCounter()) + ed->m_randomSeed) & 7) == 0)
			Particle_AddParticle(PARTICLE_ENGINE_SMOKE2, &damagePos, VTMP(VScale(PVEC(ph->m_vecMoveSpeed), 0.8f)), nil, 0.1f, 0, 0, 0, 1000); // rouz edit (Claude)
	}else if(electric && vd->m_fHealth < 460.0f){
		direction = VScale(PVEC(ph->m_vecMoveSpeed), 0.85f); // rouz edit (Claude)
		direction = VAdd(direction, VScale(VScale(RIGHT(veh), General_GetRandomNumberInRangeFloat(0.0f, 0.04f)), (1.0f - 2.0f * VMag(PVEC(ph->m_vecMoveSpeed))))); // rouz edit (Claude)
		direction.z += 0.001f;
		n = (General_GetRandomNumber() & 3) + 1;
		for(i = 0; i < n; i++)
			Particle_AddParticle(PARTICLE_SPARK_SMALL, &damagePos, &direction, nil, 0.0f, 0, 0, 0, 0);
		if((((*Timer_GetFrameCounter()) + ed->m_randomSeed) & 0xF) == 0)
			Particle_AddParticle(PARTICLE_ENGINE_SMOKE, &damagePos, VTMP(VScale(PVEC(ph->m_vecMoveSpeed), 0.8f)), nil, 0.1f, 0, 0, 0, 1000); // rouz edit (Claude)
	}else if(vd->m_fHealth < 250.0f){
		// nothing
	}else if(vd->m_fHealth < 320.0f){
		Particle_AddParticle(PARTICLE_ENGINE_SMOKE2, &damagePos, VTMP(VScale(direction, fSpeedMult[0])), nil, 0.0f, 0, 0, 0, 0); // rouz edit (Claude)
	}else if(vd->m_fHealth < 390.0f){
		Particle_AddParticle(PARTICLE_ENGINE_STEAM, &damagePos, VTMP(VScale(direction, fSpeedMult[1])), nil, 0.0f, 0, 0, 0, 0); // rouz edit (Claude)
		Particle_AddParticle(PARTICLE_ENGINE_SMOKE, &damagePos, VTMP(VScale(direction, fSpeedMult[2])), nil, 0.0f, 0, 0, 0, 0); // rouz edit (Claude)
	}else if(vd->m_fHealth < 460.0f){
		if((((*Timer_GetFrameCounter()) + ed->m_randomSeed) & 3) == 0 ||
		   (((*Timer_GetFrameCounter()) + ed->m_randomSeed) & 3) == 2)
			Particle_AddParticle(PARTICLE_ENGINE_STEAM, &damagePos, VTMP(VScale(direction, fSpeedMult[3])), nil, 0.0f, 0, 0, 0, 0); // rouz edit (Claude)
	}else{
		int rnd = (*Timer_GetFrameCounter()) + ed->m_randomSeed;
		if(rnd < 10 ||
		   rnd < 70 && rnd > 25 ||
		   rnd < 160 && rnd > 100 ||
		   rnd < 200 && rnd > 175 ||
		   rnd > 235)
			return;
		// Delegate the lift of the smoke to the C implementation
		direction.z += Automobile_SmokeLift(VMag(PVEC(ph->m_vecMoveSpeed)));
		if(electric){
			direction = VScale(PVEC(ph->m_vecMoveSpeed), 0.85f); // rouz edit (Claude)
			direction = VAdd(direction, VScale(VScale(RIGHT(veh), General_GetRandomNumberInRangeFloat(0.0f, 0.04f)), (1.0f - 2.0f * VMag(PVEC(ph->m_vecMoveSpeed))))); // rouz edit (Claude)
			direction.z += 0.001f;
			n = (General_GetRandomNumber() & 2) + 2;
			for(i = 0; i < n; i++)
				Particle_AddParticle(PARTICLE_SPARK_SMALL, &damagePos, &direction, nil, 0.0f, 0, 0, 0, 0);
			if((((*Timer_GetFrameCounter()) + ed->m_randomSeed) & 0xF) == 0)
				Particle_AddParticle(PARTICLE_ENGINE_SMOKE, &damagePos, VTMP(VScale(PVEC(ph->m_vecMoveSpeed), 0.8f)), nil, 0.1f, 0, 0, 0, 1000); // rouz edit (Claude)
		}else{
			if(Camera_GetLookDirection() != LOOKING_FORWARD)
				Particle_AddParticle(PARTICLE_ENGINE_STEAM, &damagePos, &direction, nil, 0.0f, 0, 0, 0, 0);
			else if((((*Timer_GetFrameCounter()) + ed->m_randomSeed) & 1) == 0)
				Particle_AddParticle(PARTICLE_ENGINE_STEAM, &damagePos, VTMP(VScale(PVEC(ph->m_vecMoveSpeed), fSpeedMult[4])), nil, 0.0f, 0, 0, 0, 0); // rouz edit (Claude)
		}
	}
}

int32
Automobile_AddWheelDirtAndWater(CVehicle *veh, CColPoint *colpoint, uint32 belowEffectSpeed)
{
	CPhysicalData *ph = PHYS(veh);
	int i;
	CVector dir;
	static RwRGBA grassCol = { 8, 24, 8, 255 };
	static RwRGBA gravelCol = { 64, 64, 64, 255 };
	static RwRGBA mudCol = { 64, 32, 16, 255 };
	static RwRGBA sandCol = { 170, 165, 140, 255 };
	static RwRGBA waterCol = { 48, 48, 64, 0 };

	if(!belowEffectSpeed &&
	   colpoint->surfaceB != SURFACE_SAND && colpoint->surfaceB != SURFACE_SAND_BEACH)
		return 0;

	switch(colpoint->surfaceB){
	case SURFACE_GRASS:
		dir.x = -0.05f*PVEC(ph->m_vecMoveSpeed).x;
		dir.y = -0.05f*PVEC(ph->m_vecMoveSpeed).y;
		for(i = 0; i < 4; i++){
			dir.z = General_GetRandomNumberInRangeFloat(0.03f, 0.06f);
			Particle_AddParticleColour(PARTICLE_WHEEL_DIRT, VTMP(CVOf(colpoint->point)), &dir, nil, General_GetRandomNumberInRangeFloat(0.02f, 0.1f), (const CRGBA*)&grassCol, 0, 0, 0, 0);
		}
		return 0;
	case SURFACE_GRAVEL:
		dir.x = -0.05f*PVEC(ph->m_vecMoveSpeed).x;
		dir.y = -0.05f*PVEC(ph->m_vecMoveSpeed).y;
		for(i = 0; i < 4; i++){
			dir.z = General_GetRandomNumberInRangeFloat(0.03f, 0.06f);
			Particle_AddParticleColour(PARTICLE_WHEEL_DIRT, VTMP(CVOf(colpoint->point)), &dir, nil, General_GetRandomNumberInRangeFloat(0.05f, 0.09f), (const CRGBA*)&gravelCol, 0, 0, 0, 0);
		}
		return 1;
	case SURFACE_MUD_DRY:
		dir.x = -0.05f*PVEC(ph->m_vecMoveSpeed).x;
		dir.y = -0.05f*PVEC(ph->m_vecMoveSpeed).y;
		for(i = 0; i < 4; i++){
			dir.z = General_GetRandomNumberInRangeFloat(0.03f, 0.06f);
			Particle_AddParticleColour(PARTICLE_WHEEL_DIRT, VTMP(CVOf(colpoint->point)), &dir, nil, General_GetRandomNumberInRangeFloat(0.02f, 0.06f), (const CRGBA*)&mudCol, 0, 0, 0, 0);
		}
		return 0;
	case SURFACE_SAND:
	case SURFACE_SAND_BEACH:
		if((*Timer_GetFrameCounter()) & 2 ||
		   Weather_WetRoads > 0.0f && General_GetRandomNumberInRangeFloat(Weather_WetRoads, 1.01f) > 0.5f)
			return 0;
		dir.x = 0.5f*PVEC(ph->m_vecMoveSpeed).x;
		dir.y = 0.5f*PVEC(ph->m_vecMoveSpeed).y;
		for(i = 0; i < 1; i++){
			dir.z = General_GetRandomNumberInRangeFloat(0.02f, 0.055f);
			Particle_AddParticleColour(PARTICLE_SAND, VTMP(CVOf(colpoint->point)), &dir, nil, 2.0f*VMag(PVEC(ph->m_vecMoveSpeed)), (const CRGBA*)&sandCol, 0, 0, 0, 0);
		}
		return 0;
	default:
		if(Weather_WetRoads > 0.01f){
			if((*Timer_GetFrameCounter()) & 1)
				Particle_AddParticleColour(PARTICLE_WATERSPRAY, VTMP(VAdd(CVOf(colpoint->point), V3(0.0f, 0.0f, 0.25f + 0.25f))), VTMP(V3(0.0f, 0.0f, General_GetRandomNumberInRangeFloat(0.005f, 0.04f))), nil, General_GetRandomNumberInRangeFloat(0.1f, 0.5f), (const CRGBA*)&waterCol, 0, 0, 0, 0); // rouz edit (Claude)
			return 0;
		}
		return 1;
	}
}

void
Automobile_GetComponentWorldPosition(CVehicle *veh, int32 component, CVector *pos)
{
	CAutomobileData *au = AUTO(veh);
	CEntityData *ed = ENT(veh);
	if(au->m_aCarNodes[component] == nil){
		printf("CarNode missing: %d %d\n", ed->m_modelIndex, component);
		return;
	}
	RwMatrix *ltm = RwFrameGetLTM(au->m_aCarNodes[component]);
	(*pos) = *(CVector*)RwMatrixGetPos(ltm);
}



void
Automobile_SetComponentRotation(CVehicle *veh, int32 component, CVector rotation)
{
	CAutomobileData *au = AUTO(veh);
	CMatrix mat = MatOf(RwFrameGetMatrix(au->m_aCarNodes[component]));
	CVector pos = MPOS(mat);
	// BUG: all these set the whole matrix
	MatSetRotateX(&mat, DEGTORAD(rotation.x));
	MatSetRotateY(&mat, DEGTORAD(rotation.y));
	MatSetRotateZ(&mat, DEGTORAD(rotation.z));
	MatTranslate(&mat, pos);
	Matrix_UpdateRW(&mat);
}

void
Automobile_OpenDoor(CVehicle *veh, int32 component, eDoors door, float openRatio)
{
	CAutomobileData *au = AUTO(veh);
	CPhysicalData *ph = PHYS(veh);
	CMatrix mat = MatOf(RwFrameGetMatrix(au->m_aCarNodes[component]));
	CVector pos = MPOS(mat);
	float axes[3] = { 0.0f, 0.0f, 0.0f };
	float wasClosed = false;

	if(Door_IsClosed(&au->Doors[door])){
		// enable angle cull for closed doors
		RwFrameForAllObjects(au->m_aCarNodes[component], VehicleModelInfo_ClearAtomicFlagCB, (void*)ATOMIC_FLAG_NOCULL);
		wasClosed = true;
	}

	Door_Open(&au->Doors[door], openRatio);

	if(wasClosed && Door_RetAngleWhenClosed(&au->Doors[door]) != au->Doors[door].m_fAngle){
		// door opened
		Automobile_HideAllComps(veh);
		// turn off angle cull for swinging door
		RwFrameForAllObjects(au->m_aCarNodes[component], VehicleModelInfo_SetAtomicFlagCB, (void*)ATOMIC_FLAG_NOCULL);
		DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_DOOR_OPEN_BONNET + door, 0.0f);
	}

	if(!wasClosed && openRatio == 0.0f){
		// door closed
		if(Damage_GetDoorStatus(&au->Damage, door) == DOOR_STATUS_SWINGING)
			Damage_SetDoorStatus(&au->Damage, door, DOOR_STATUS_OK);	// huh?
		Automobile_ShowAllComps(veh);
		DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_DOOR_CLOSE_BONNET + door, 0.0f);
	}

	axes[au->Doors[door].m_nAxis] = au->Doors[door].m_fAngle;
	MatrixMath_SetRotate(mat.f, axes[0], axes[1], axes[2]);
	MatTranslate(&mat, pos);
	Matrix_UpdateRW(&mat);
}

static void ProcessDoorOpenAnimation(CVehicle *car, uint32 component, eDoors door, float time, float start, float end)
{
	if(time > start && time < end){
		float ratio = (time - start)/(end - start);
		if(Door_GetAngleOpenRatio(&AUTO(car)->Doors[door]) < ratio)
			Automobile_OpenDoor(car, component, door, ratio);
	}else if(time > end){
		Automobile_OpenDoor(car, component, door, 1.0f);
	}
}

static void ProcessDoorCloseAnimation(CVehicle *car, uint32 component, eDoors door, float time, float start, float end)
{
	if(time > start && time < end){
		float ratio = 1.0f - (time - start)/(end - start);
		if(Door_GetAngleOpenRatio(&AUTO(car)->Doors[door]) > ratio)
			Automobile_OpenDoor(car, component, door, ratio);
	}else if(time > end){
		Automobile_OpenDoor(car, component, door, 0.0f);
	}
}

static void ProcessDoorOpenCloseAnimation(CVehicle *car, uint32 component, eDoors door, float time, float start, float mid, float end)
{
	if(time > start && time < mid){
		// open
		float ratio = (time - start)/(mid - start);
		if(Door_GetAngleOpenRatio(&AUTO(car)->Doors[door]) < ratio)
			Automobile_OpenDoor(car, component, door, ratio);
	}else if(time > mid && time < end){
		// close
		float ratio = 1.0f - (time - mid)/(end - mid);
		if(Door_GetAngleOpenRatio(&AUTO(car)->Doors[door]) > ratio)
			Automobile_OpenDoor(car, component, door, ratio);
	}else if(time > end){
		Automobile_OpenDoor(car, component, door, 0.0f);
	}
}

void
Automobile_ProcessOpenDoor(CVehicle *veh, uint32 component, uint32 anim, float time)
{
	eDoors door;

	switch(component){
	case CAR_DOOR_RF: door = DOOR_FRONT_RIGHT; break;
	case CAR_DOOR_RR: door = DOOR_REAR_RIGHT; break;
	case CAR_DOOR_LF: door = DOOR_FRONT_LEFT; break;
	case CAR_DOOR_LR: door = DOOR_REAR_LEFT; break;
	default: assert(0);
	}

	if(Automobile_IsDoorMissing(AUTO(veh), door))
		return;

	switch(anim){
	case ANIM_STD_QUICKJACK:
	case ANIM_STD_CAR_OPEN_DOOR_LHS:
	case ANIM_STD_CAR_OPEN_DOOR_RHS:
		ProcessDoorOpenAnimation(veh, component, door, time, 0.41f, 0.89f);
		break;
	case ANIM_STD_CAR_CLOSE_DOOR_LHS:
	case ANIM_STD_CAR_CLOSE_DOOR_LO_LHS:
	case ANIM_STD_CAR_CLOSE_DOOR_RHS:
	case ANIM_STD_CAR_CLOSE_DOOR_LO_RHS:
		ProcessDoorCloseAnimation(veh, component, door, time, 0.2f, 0.45f);
		break;
	case ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS:
	case ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LO_LHS:
		ProcessDoorOpenCloseAnimation(veh, component, door, time, 0.1f, 0.6f, 0.95f);
		break;
	case ANIM_STD_GETOUT_LHS:
	case ANIM_STD_GETOUT_LO_LHS:
	case ANIM_STD_GETOUT_RHS:
	case ANIM_STD_GETOUT_LO_RHS:
		ProcessDoorOpenAnimation(veh, component, door, time, 0.06f, 0.43f);
		break;
	case ANIM_STD_CAR_CLOSE_LHS:
	case ANIM_STD_CAR_CLOSE_RHS:
		ProcessDoorCloseAnimation(veh, component, door, time, 0.1f, 0.23f);
		break;
	case ANIM_STD_CAR_PULL_OUT_PED_RHS:
	case ANIM_STD_CAR_PULL_OUT_PED_LO_RHS:
		Automobile_OpenDoor(veh, component, door, 1.0f);
		break;
	case ANIM_STD_COACH_OPEN_LHS:
	case ANIM_STD_COACH_OPEN_RHS:
		ProcessDoorOpenAnimation(veh, component, door, time, 0.66f, 0.8f);
		break;
	case ANIM_STD_COACH_GET_OUT_LHS:
		ProcessDoorOpenAnimation(veh, component, door, time, 0.0f, 0.3f);
		break;
	case ANIM_STD_VAN_OPEN_DOOR_REAR_LHS:
	case ANIM_STD_VAN_OPEN_DOOR_REAR_RHS:
		ProcessDoorOpenAnimation(veh, component, door, time, 0.37f, 0.55f);
		break;
	case ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS:
	case ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS:
		ProcessDoorCloseAnimation(veh, component, door, time, 0.5f, 0.8f);
		break;
	case ANIM_STD_VAN_GET_OUT_REAR_LHS:
	case ANIM_STD_VAN_GET_OUT_REAR_RHS:
		ProcessDoorOpenAnimation(veh, component, door, time, 0.5f, 0.6f);
		break;
	case ANIM_STD_NUM:
		Automobile_OpenDoor(veh, component, door, time);
		break;
	}
}















void
Automobile_RemoveRefsToVehicle(CVehicle *veh, CEntity *ent)
{
	CAutomobileData *au = AUTO(veh);
	int i;
	for(i = 0; i < 4; i++)
		if(au->m_aGroundPhysical[i] == (CPhysical*)ent)
			au->m_aGroundPhysical[i] = nil;
}

void
Automobile_BlowUpCar(CVehicle *veh, CEntity *culprit)
{
	CAutomobileData *au = AUTO(veh);
	CVehicleData *vd = VEH(veh);
	CPhysicalData *ph = PHYS(veh);
	CEntityData *ed = ENT(veh);
	RpAtomic *atomic;

	if(!vd->bCanBeDamaged)
		return;

	if(culprit == (CEntity*)FindPlayerPed() || culprit == (CEntity*)FindPlayerVehicle()){
		World_Players[World_PlayerInFocus].m_nHavocLevel += 20;
		World_Players[World_PlayerInFocus].m_fMediaAttention += 10.0f;
		Stats_PropertyDestroyed += General_GetRandomNumber()%6000 + 4000;
	}

	// explosion pushes vehicle up
	PVEC(ph->m_vecMoveSpeed).z += 0.13f;
	(ed->m_status = STATUS_WRECKED);
	ed->bRenderScorched = true;
	vd->m_nTimeOfDeath = (*Timer_GetTimeInMilliseconds());
	Damage_FuckCarCompletely(&au->Damage);

	if(ed->m_modelIndex != MI_RCBANDIT){
		Automobile_SetBumperDamage(veh, CAR_BUMP_FRONT, VEHBUMPER_FRONT, false);
		Automobile_SetBumperDamage(veh, CAR_BUMP_REAR, VEHBUMPER_REAR, false);
		Automobile_SetDoorDamage((CEntity*)veh, CAR_BONNET, DOOR_BONNET, false);
		Automobile_SetDoorDamage((CEntity*)veh, CAR_BOOT, DOOR_BOOT, false);
		Automobile_SetDoorDamage((CEntity*)veh, CAR_DOOR_LF, DOOR_FRONT_LEFT, false);
		Automobile_SetDoorDamage((CEntity*)veh, CAR_DOOR_RF, DOOR_FRONT_RIGHT, false);
		Automobile_SetDoorDamage((CEntity*)veh, CAR_DOOR_LR, DOOR_REAR_LEFT, false);
		Automobile_SetDoorDamage((CEntity*)veh, CAR_DOOR_RR, DOOR_REAR_RIGHT, false);
		Automobile_SpawnFlyingComponent(veh, CAR_WHEEL_LF, COMPGROUP_WHEEL);
		atomic = nil;
		RwFrameForAllObjects(au->m_aCarNodes[CAR_WHEEL_LF], GetCurrentAtomicObjectCB, &atomic);
		if(atomic)
			RpAtomicSetFlags(atomic, 0);
	}

	vd->m_fHealth = 0.0f;
	vd->m_nBombTimer = 0;
	VEH(veh)->m_bombType = CARBOMB_NONE;

	Camera_CamShake(0.7f, (POS(veh).x), (POS(veh).y), (POS(veh).z));

	Vehicle_KillPedsInVehicle(veh);

	vd->bEngineOn = false;
	vd->bLightsOn = false;
	vd->m_bSirenOrAlarm = false;
	au->bTaxiLight = false;
	if(vd->bIsAmbulanceOnDuty){
		vd->bIsAmbulanceOnDuty = false;
		CarCtrl_NumAmbulancesOnDuty--;
	}
	if(vd->bIsFireTruckOnDuty){
		vd->bIsFireTruckOnDuty = false;
		CarCtrl_NumFiretrucksOnDuty--;
	}
	Vehicle_SetLawEnforcer(veh, false);

	FireManager_StartFireOn(&gFireManager, (CEntity*)veh, culprit, 0.8f, true);
	Darkel_RegisterCarBlownUpByPlayer(veh);
	if(ed->m_modelIndex == MI_RCBANDIT)
		Explosion_AddNative((CEntity*)veh, (CEntity*)culprit, EXPLOSION_CAR_QUICK, &POS(veh), COLLISION_POINT_REF(POS(veh)), 0, true, -1.0f);
	else
		Explosion_AddNative((CEntity*)veh, (CEntity*)culprit, EXPLOSION_CAR, &POS(veh), COLLISION_POINT_REF(POS(veh)), 0, true, -1.0f);
}

bool
Automobile_SetUpWheelColModel(CVehicle *veh, CColModel *colModel)
{
	CAutomobileData *au = AUTO(veh);
	CEntityData *ed = ENT(veh);
	VehicleModelInfoC *mi = (VehicleModelInfoC*)ModelRegistry_Get(ed->m_modelIndex); // rouz edit (ChatGPT)
	CColModel *vehColModel = ((CColModel*)((CBaseModelInfoData*)(mi))->m_colModel);

	if(Vehicle_GetAppearance(veh) == VEHICLE_APPEARANCE_HELI ||
	   Vehicle_GetAppearance(veh) == VEHICLE_APPEARANCE_PLANE)
		return false;

	colModel->boundingSphere = vehColModel->boundingSphere;
	colModel->boundingBox = vehColModel->boundingBox;

	CMatrix mat = { 0 };
	Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_WHEEL_LF]), false);
	{
	    // Keep the native center expression alive at the former member-call boundary
	    CVector sphereCenter0=MPOS(mat);
	    ColSphere_Set(&colModel->spheres[0],mi->m_wheelScale / 2,COLLISION_POINT_REF(sphereCenter0),SURFACE_RUBBER,CAR_PIECE_WHEEL_LF);
	}
	Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_WHEEL_LB]), false);
	{
	    // Keep the native center expression alive at the former member-call boundary
	    CVector sphereCenter1=MPOS(mat);
	    ColSphere_Set(&colModel->spheres[1],mi->m_wheelScale / 2,COLLISION_POINT_REF(sphereCenter1),SURFACE_RUBBER,CAR_PIECE_WHEEL_LR);
	}
	Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_WHEEL_RF]), false);
	{
	    // Keep the native center expression alive at the former member-call boundary
	    CVector sphereCenter2=MPOS(mat);
	    ColSphere_Set(&colModel->spheres[2],mi->m_wheelScale / 2,COLLISION_POINT_REF(sphereCenter2),SURFACE_RUBBER,CAR_PIECE_WHEEL_RF);
	}
	Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_WHEEL_RB]), false);
	{
	    // Keep the native center expression alive at the former member-call boundary
	    CVector sphereCenter3=MPOS(mat);
	    ColSphere_Set(&colModel->spheres[3],mi->m_wheelScale / 2,COLLISION_POINT_REF(sphereCenter3),SURFACE_RUBBER,CAR_PIECE_WHEEL_RR);
	}

	if(au->m_aCarNodes[CAR_WHEEL_LM] != nil && au->m_aCarNodes[CAR_WHEEL_RM] != nil){
		Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_WHEEL_LM]), false);
		{
		    // Keep the native center expression alive at the former member-call boundary
		    CVector sphereCenter4=MPOS(mat);
		    ColSphere_Set(&colModel->spheres[4],mi->m_wheelScale / 2,COLLISION_POINT_REF(sphereCenter4),SURFACE_RUBBER,CAR_PIECE_WHEEL_LR);
		}
		Matrix_Attach(&mat, RwFrameGetMatrix(au->m_aCarNodes[CAR_WHEEL_RM]), false);
		{
		    // Keep the native center expression alive at the former member-call boundary
		    CVector sphereCenter5=MPOS(mat);
		    ColSphere_Set(&colModel->spheres[5],mi->m_wheelScale / 2,COLLISION_POINT_REF(sphereCenter5),SURFACE_RUBBER,CAR_PIECE_WHEEL_RR);
		}
		colModel->numSpheres = 6;
	}else
		colModel->numSpheres = 4;

	return true;
}

float fBurstForceMult = 0.03f;

void
Automobile_BurstTyre(CVehicle *veh, uint8 wheel, bool applyForces)
{
	CAutomobileData *au = AUTO(veh);
	CVehicleData *vd = VEH(veh);
	CPhysicalData *ph = PHYS(veh);
	CEntityData *ed = ENT(veh);
	if(ed->m_modelIndex == MI_RHINO || vd->bTyresDontBurst)
		return;

	switch(wheel){
	case CAR_PIECE_WHEEL_LF: wheel = CARWHEEL_FRONT_LEFT; break;
	case CAR_PIECE_WHEEL_RF: wheel = CARWHEEL_FRONT_RIGHT; break;
	case CAR_PIECE_WHEEL_LR: wheel = CARWHEEL_REAR_LEFT; break;
	case CAR_PIECE_WHEEL_RR: wheel = CARWHEEL_REAR_RIGHT; break;
	}

	int status = Damage_GetWheelStatus(&au->Damage, wheel);
	if(status == WHEEL_STATUS_OK){
		Damage_SetWheelStatus(&au->Damage, wheel, WHEEL_STATUS_BURST);
		Stats_TyresPopped++;
		DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_TYRE_POP, 0.0f);

		if(ed->m_status == STATUS_SIMPLE){
			(ed->m_status = STATUS_PHYSICS);
			CarCtrl_SwitchVehicleToRealPhysics(veh);
		}

		if(applyForces){
			MoveForce(veh, VScale(VScale(RIGHT(veh), ph->m_fMass), General_GetRandomNumberInRangeFloat(-fBurstForceMult, fBurstForceMult))); // rouz edit (Claude)
			TurnForce(veh, VScale(VScale(RIGHT(veh), ph->m_fTurnMass), General_GetRandomNumberInRangeFloat(-fBurstForceMult, fBurstForceMult)), FWD(veh)); // rouz edit (Claude)
		}
	}
}

bool
Automobile_IsRoomForPedToLeaveCar(CVehicle *veh, uint32 component, CVector *doorOffset)
{
	CEntityData *ed = ENT(veh);
	CColPoint colpoint;
	CEntity *ent;
	colpoint.point = ToCV(V3(0.0f, 0.0f, 0.0f));
	VehicleModelInfoC *mi = (VehicleModelInfoC*)ModelRegistry_Get(ed->m_modelIndex); // rouz edit (ChatGPT)

	CVector seatPos;
	switch(component){
	case CAR_DOOR_RF:
		seatPos = (((VehicleModelInfoC*)(mi))->m_vehicleType == VEHICLE_TYPE_BOAT ? ((VehicleModelInfoC*)(mi))->m_positions[BOAT_POS_FRONTSEAT] : ((VehicleModelInfoC*)(mi))->m_positions[CAR_POS_FRONTSEAT]);
		break;
	case CAR_DOOR_LF:
		seatPos = (((VehicleModelInfoC*)(mi))->m_vehicleType == VEHICLE_TYPE_BOAT ? ((VehicleModelInfoC*)(mi))->m_positions[BOAT_POS_FRONTSEAT] : ((VehicleModelInfoC*)(mi))->m_positions[CAR_POS_FRONTSEAT]);
		seatPos.x = -seatPos.x;
		break;
	case CAR_DOOR_RR:
		seatPos = mi->m_positions[CAR_POS_BACKSEAT];
		break;
	case CAR_DOOR_LR:
		seatPos = mi->m_positions[CAR_POS_BACKSEAT];
		seatPos.x = -seatPos.x;
		break;
	}
	seatPos = MMulV(MAT(veh), seatPos); // rouz edit (Claude)

	CVector doorPos; Ped_GetPositionToOpenCarDoor((CVehicle*)veh, component, &doorPos); // rouz edit (Claude)
	if(doorOffset){
		CVector off = *doorOffset;
		if(component == CAR_DOOR_RF || component == CAR_DOOR_RR)
			off.x = -off.x;
		doorPos = VAdd(doorPos, MatTimes3x3(veh, off)); // rouz edit (Claude)
	}

	if(UP(veh).z < 0.0f){
		seatPos.z += 0.5f;
		doorPos.z += 0.5f;
	}

	CVector dist = VSub(doorPos, seatPos); // rouz edit (Claude)

	// Removing that makes this func. return false for van doors.
	doorPos.z += 0.5f;
	float length = VMag(dist);
	// Delegate the scale of the vector to the C implementation
	CVector pedPos = VAdd(seatPos, VScale(dist, VehicleLogic_ExitCheckScale(length))); // rouz edit (Claude)

	if(!LineOfSightClear(seatPos, pedPos, true, false, false, true, false, false, false))
		return false;
	if(World_TestSphereAgainstWorld(doorPos, 0.6f, (CEntity*)veh, true, true, false, true, false, false))
		return false;
	if(ProcessVerticalLine(doorPos, 1000.0f, &colpoint, &ent, true, false, false, true, false, false, nil))
		// Delegate the test for the ceiling to the C implementation
		if(VehicleLogic_ExitBlockedAbove(colpoint.point.z, doorPos.z))
			return false;
	float upperZ = colpoint.point.z;
	if(!ProcessVerticalLine(doorPos, -1000.0f, &colpoint, &ent, true, false, false, true, false, false, nil))
		return false;
	// Delegate the test for the ground to the C implementation
	if(VehicleLogic_ExitBlockedBelow(upperZ, colpoint.point.z))
		return false;
	return true;
}

float
Automobile_GetHeightAboveRoad(CVehicle *veh)
{
	CAutomobileData *au = AUTO(veh);
	return au->m_fHeightAboveRoad;
}

void
Automobile_PlayCarHorn(CVehicle *veh)
{
	CVehicleData *vd = VEH(veh);
	// The honking is decided in C, the driver shouts here
	if (VehicleLogic_PlayCarHorn(VEH(veh), IsAlarmOn((CVehicle*)veh), General_GetRandomNumber) && vd->pDriver)
		Ped_Say((CEntity*)vd->pDriver, SOUND_PED_ANNOYED_DRIVER);
}

void
Automobile_PlayHornIfNecessary(CVehicle *veh)
{
	CVehicleData *vd = VEH(veh);
	if(vd->AutoPilot.m_bSlowedDownBecauseOfPeds ||
	   vd->AutoPilot.m_bSlowedDownBecauseOfCars)
		if(!Automobile_HasCarStoppedBecauseOfLight(veh))
			Automobile_PlayCarHorn(veh);
}



void
Automobile_SetupSuspensionLines(CVehicle *veh)
{
	CAutomobileData *au = AUTO(veh);
	CVehicleData *vd = VEH(veh);
	CEntityData *ed = ENT(veh);
	int i;
	CVector posn;
	VehicleModelInfoC *mi = (VehicleModelInfoC*)ModelRegistry_Get(ed->m_modelIndex); // rouz edit (ChatGPT)
	CColModel *colModel = ((CColModel*)((CBaseModelInfoData*)(mi))->m_colModel);

	// Each suspension line starts at the uppermost wheel position
	// and extends down to the lowermost point on the tyre
	for(i = 0; i < 4; i++){
		VehicleModelInfo_GetWheelPosn(mi, i, &posn);
		au->m_aWheelPosition[i] = posn.z;

		// uppermost wheel position
		posn.z += vd->pHandling->fSuspensionUpperLimit;
		colModel->lines[i].p0 = ToCV(posn);

		// lowermost wheel position
		posn.z += vd->pHandling->fSuspensionLowerLimit - vd->pHandling->fSuspensionUpperLimit;
		// lowest point on tyre
		posn.z -= mi->m_wheelScale*0.5f;
		colModel->lines[i].p1 = ToCV(posn);

		// this is length of the spring at rest
		au->m_aSuspensionSpringLength[i] = vd->pHandling->fSuspensionUpperLimit - vd->pHandling->fSuspensionLowerLimit;
		au->m_aSuspensionLineLength[i] = colModel->lines[i].p0.z - colModel->lines[i].p1.z;
	}

	// Compress spring somewhat to get normal height on road
	au->m_fHeightAboveRoad = au->m_aSuspensionSpringLength[0]*(1.0f - 1.0f/(4.0f*vd->pHandling->fSuspensionForceLevel))
			- colModel->lines[0].p0.z + mi->m_wheelScale*0.5f;
	for(i = 0; i < 4; i++)
		au->m_aWheelPosition[i] = mi->m_wheelScale*0.5f - au->m_fHeightAboveRoad;

	// adjust col model to include suspension lines
	if(colModel->boundingBox.min.z > colModel->lines[0].p1.z)
		colModel->boundingBox.min.z = colModel->lines[0].p1.z;
	// Delegate the radius of the vehicle to the C implementation
	CVector radiusMin = CVOf(colModel->boundingBox.min);
	CVector radiusMax = CVOf(colModel->boundingBox.max);
	float radius = VehicleLogic_BoundingRadius(&radiusMin, &radiusMax);
	if(colModel->boundingSphere.radius < radius)
		colModel->boundingSphere.radius = radius;

	if(ed->m_modelIndex == MI_RCBANDIT){
		colModel->boundingSphere.radius = 2.0f;
		for(i = 0; i < colModel->numSpheres; i++)
			colModel->spheres[i].bounds.radius = 0.3f;
	}
}

// called on police cars
void
Automobile_ScanForCrimes(CVehicle *veh)
{
	if(FindPlayerVehicle() && (VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_CAR))
		if(IsAlarmOn((CVehicle*)veh))
			// if player's alarm is on, increase wanted level
			if(VMagSqr(VSub(POS(FindPlayerVehicle()), POS(veh))) < sq(20.0f)) // rouz edit (Claude)
				PlayerPed_SetWantedLevelNoDrop((CPlayerPed*)World_Players[World_PlayerInFocus].m_pPed, 1);
}

void
Automobile_BlowUpCarsInPath(CVehicle *veh)
{
	CAutomobileData *au = AUTO(veh);
	CPhysicalData *ph = PHYS(veh);
	int i;

	if(VMag(PVEC(ph->m_vecMoveSpeed)) > 0.1f && au->bTankDetonateCars)
		for(i = 0; i < ph->m_nCollisionRecords; i++)
			if(ph->m_aCollisionRecords[i] &&
			   (ENT(ph->m_aCollisionRecords[i])->m_type == ENTITY_TYPE_VEHICLE) &&
			   ENT(ph->m_aCollisionRecords[i])->m_modelIndex != MI_RHINO &&
			   !ENT(ph->m_aCollisionRecords[i])->bRenderScorched){
				if(veh == FindPlayerVehicle())
					Events_RegisterEntity(EVENT_EXPLOSION,EVENT_ENTITY_VEHICLE,(CEntity*)ph->m_aCollisionRecords[i],(CPed*)FindPlayerPed(),2000);
				Vehicle_BlowUpCar((CVehicle*)((CVehicle*)ph->m_aCollisionRecords[i]), (CEntity*)veh);
			}
}

bool
Automobile_HasCarStoppedBecauseOfLight(CVehicle *veh)
{
	CVehicleData *vd = VEH(veh);
	CEntityData *ed = ENT(veh);
	if(ed->m_status != STATUS_SIMPLE && ed->m_status != STATUS_PHYSICS)
		return false;

	// The link tests are done in C
	if(vd->AutoPilot.m_nCurrentRouteNode && vd->AutoPilot.m_nNextRouteNode &&
	   PathLogic_LinkHasTrafficLight(ThePaths.m_pathNodes, ThePaths.m_connections, ThePaths.m_carPathConnections, ThePaths.m_carPathLinks,
			vd->AutoPilot.m_nCurrentRouteNode, vd->AutoPilot.m_nNextRouteNode))
		return true;

	if(vd->AutoPilot.m_nCurrentRouteNode && vd->AutoPilot.m_nPrevRouteNode &&
	   PathLogic_LinkHasTrafficLight(ThePaths.m_pathNodes, ThePaths.m_connections, ThePaths.m_carPathConnections, ThePaths.m_carPathLinks,
			vd->AutoPilot.m_nCurrentRouteNode, vd->AutoPilot.m_nPrevRouteNode))
		return true;

	return false;
}

void
Ped_DeadPedMakesTyresBloody(CPed *ped)
{
	// Delegate the range of sectors to the C implementation
	int32_t minX, minY, maxX, maxY;
	World_SectorRange(POS(ped).x - 2.0f, POS(ped).y - 2.0f, POS(ped).x + 2.0f, POS(ped).y + 2.0f, &minX, &minY, &maxX, &maxY);

	World_AdvanceCurrentScanCode();

	for (int curY = minY; curY <= maxY; curY++) {
		for (int curX = minX; curX <= maxX; curX++) {
			CSector *sector = World_GetSector(curX, curY);
			Ped_MakeTyresMuddySectorList(ped, &sector->m_lists[ENTITYLIST_VEHICLES]);
			Ped_MakeTyresMuddySectorList(ped, &sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP]);
		}
	}
}

static void
Ped_MakeTyresMuddySectorList(CPed *ped, CPtrList *list)
{
	CPhysicalData *ph = PHYS(ped);
	CVehicle *car = nil;
	CBike *bike = nil;
	for (CPtrNode *node = (*list).first; node; node = node->next) {
		CVehicle *veh = (CVehicle*)node->item;
		if (ENT(veh)->m_scanCode != World_GetCurrentScanCode()) {
			ENT(veh)->m_scanCode = World_GetCurrentScanCode();

			// Delegate the check that the other vehicle is close to the C implementation
			if (VehicleLogic_WithinSquare(POS(ped).x, POS(ped).y, POS(veh).x, POS(veh).y, 10.0f)) {
				if ((VEH(veh)->m_vehType == VEHICLE_TYPE_CAR)) {
					bike = nil;
					car = (CVehicle*)veh;
				} else if ((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE)) {
					bike = (CBike*)veh;
					car = nil;
				}
				if (VMagSqr2D(PVEC(PHYS(veh)->m_vecMoveSpeed)) > 0.05f) {
					if (car) {
						for (int wheel = 0; wheel < 4; wheel++) {
							if (!AUTO(car)->m_aWheelSkidmarkBloody[wheel] && AUTO(car)->m_aSuspensionSpringRatio[wheel] < 1.0f) {

								CColModel* vehCol = ((CColModel*)((CBaseModelInfoData*)(VehModelInfo(car)))->m_colModel);
								// Delegate the rough position of the wheel to the C implementation
								VectorMath3 approxWheel = AutomobileLogic_ApproxWheelOffset(wheel, vehCol->boundingBox.max.x, vehCol->boundingBox.max.y, vehCol->boundingBox.min.y);
								CVector approxWheelOffset = V3(approxWheel.x, approxWheel.y, approxWheel.z);

								// I hope so
								CVector wheelPos = MMulV(MAT(car), approxWheelOffset); // rouz edit (Claude)
								if (General_AbsDiffBelow(wheelPos.z, POS(ped).z, 2.0f)) {

									if (VMagSqr2D(VSub(wheelPos, POS(ped))) < 1.0f) { // rouz edit (Claude)
										if (Game_nastyGame) {
											AUTO(car)->m_aWheelSkidmarkBloody[wheel] = true;
											DMAudio_PlayOneShot(PHYS(car)->m_audioEntityId, SOUND_SPLATTER, 0.0f);
										}
										if (PHYS(car)->m_fMass > 500.f) {
											MoveForce(car, V3(0.0f, 0.0f, Automobile_WheelNudgeForce(ph->m_fMass, 0.001f)));

											CVector vehAndWheelDist = VSub(wheelPos, POS(car)); // rouz edit (Claude)
											TurnForce(car, V3(0.0f, 0.0f, Automobile_WheelNudgeForce(ph->m_fTurnMass, 0.0005f)), vehAndWheelDist);
											if (car == FindPlayerVehicle()) {
												Pad_StartShake(Pad_GetPad(0), 300, 70);
											}
										}
									}
								}
							}
						}
					} else if (bike) {
						for (int wheel = 0; wheel < 2; wheel++) {
							if (!BIKE(bike)->m_aWheelSkidmarkBloody[wheel] && BIKE(bike)->m_aSuspensionSpringRatio[wheel] < 1.0f) {

								CColModel* vehCol = ((CColModel*)((CBaseModelInfoData*)(VehModelInfo(bike)))->m_colModel);
								// Delegate the rough position of the wheel to the C implementation
								VectorMath3 approxWheel = AutomobileLogic_ApproxBikeWheelOffset(wheel, vehCol->boundingBox.max.y, vehCol->boundingBox.min.y);
								CVector approxWheelOffset = V3(approxWheel.x, approxWheel.y, approxWheel.z);

								// I hope so
								CVector wheelPos = MMulV(MAT(bike), approxWheelOffset); // rouz edit (Claude)
								if (General_AbsDiffBelow(wheelPos.z, POS(ped).z, 2.0f)) {

									if (VMagSqr2D(VSub(wheelPos, POS(ped))) < 1.0f) { // rouz edit (Claude)
										if (Game_nastyGame) {
											BIKE(bike)->m_aWheelSkidmarkBloody[wheel] = true;
											DMAudio_PlayOneShot(PHYS(bike)->m_audioEntityId, SOUND_SPLATTER, 0.0f);
										}
										if (PHYS(bike)->m_fMass > 100.0f) {
											MoveForce(bike, V3(0.0f, 0.0f, 10.0f));

											CVector vehAndWheelDist = VSub(wheelPos, POS(bike)); // rouz edit (Claude)
											TurnForce(bike, V3(0.0f, 0.0f, 10.0f), vehAndWheelDist);

											if ((CVehicle*)bike == FindPlayerVehicle()) {
												Pad_StartShake(Pad_GetPad(0), 300, 70);
											}
										}
									}
								}
							}
						}
					}
				}
			}
		}
	}
}



void
Automobile_ProcessAutoBusDoorsC(CVehicle *veh)
{
	// The decisions are made in C, the doors are opened here
	const bool doorMissing[2] = { Automobile_IsDoorMissing(AUTO(veh), DOOR_FRONT_LEFT), Automobile_IsDoorMissing(AUTO(veh), DOOR_FRONT_RIGHT) };
	const bool doorClosed[2] = { Automobile_IsDoorClosed(AUTO(veh), DOOR_FRONT_LEFT), Automobile_IsDoorClosed(AUTO(veh), DOOR_FRONT_RIGHT) };
	AutomobileDoorAction actions[2];
	int numActions = Automobile_ProcessAutoBusDoors((CAutomobileStruct*)veh, (*Timer_GetTimeInMilliseconds()), doorMissing, doorClosed, actions);
	for(int i = 0; i < numActions; i++)
		Automobile_OpenDoor(veh, actions[i].component, (eDoors)actions[i].door, actions[i].ratio);
}

void
Automobile_ProcessSwingingDoor(CVehicle *veh, int32 component, eDoors door)
{
	CAutomobileData *au = AUTO(veh);
	CPhysicalData *ph = PHYS(veh);
	if(Damage_GetDoorStatus(&au->Damage, door) != DOOR_STATUS_SWINGING)
		return;

	if (au->m_aCarNodes[component] == nil)
		return;

	CMatrix mat = MatOf(RwFrameGetMatrix(au->m_aCarNodes[component]));
	CVector pos = MPOS(mat);
	float axes[3] = { 0.0f, 0.0f, 0.0f };

	Door_Process(&au->Doors[door], veh);
	axes[au->Doors[door].m_nAxis] = au->Doors[door].m_fAngle;
	MatrixMath_SetRotate(mat.f, axes[0], axes[1], axes[2]);
	MatTranslate(&mat, pos);
	Matrix_UpdateRW(&mat);

	// make wind rip off bonnet
	if(door == DOOR_BONNET && au->Doors[door].m_nDoorState == DOORST_OPEN &&
	   VDot(PVEC(ph->m_vecMoveSpeed), FWD(veh)) > 0.4f){
#ifdef FIX_BUGS
		CObject *comp = Automobile_SpawnFlyingComponent(veh, CAR_BONNET, COMPGROUP_BONNET);
#else
		CObject *comp = Automobile_SpawnFlyingComponent(veh, CAR_BONNET, COMPGROUP_DOOR);
#endif
		// make both doors invisible on car
		Automobile_SetComponentVisibility(veh, au->m_aCarNodes[CAR_BONNET], ATOMIC_FLAG_NONE);
		Damage_SetDoorStatus(&au->Damage, DOOR_BONNET, DOOR_STATUS_MISSING);

		if(comp){
			if(General_GetRandomNumber() & 1)
				PVEC(PHYS(comp)->m_vecMoveSpeed) = VAdd(VAdd(VScale(PVEC(ph->m_vecMoveSpeed), 0.4f), VScale(RIGHT(veh), 0.1f)), VScale(UP(veh), 0.5f)); // rouz edit (Claude)
			else
				PVEC(PHYS(comp)->m_vecMoveSpeed) = VAdd(VSub(VScale(PVEC(ph->m_vecMoveSpeed), 0.4f), VScale(RIGHT(veh), 0.1f)), VScale(UP(veh), 0.5f)); // rouz edit (Claude)
			TurnForce(comp, VScale(UP(veh), 10.0f), FWD(veh)); // rouz edit (Claude)
		}
	}
}

void
Automobile_Fix(CVehicle *veh)
{
	CAutomobileData *au = AUTO(veh);
	CVehicleData *vd = VEH(veh);
	CEntityData *ed = ENT(veh);
	int component;

	Damage_ResetDamageStatus(&au->Damage);

	if(vd->pHandling->Flags & HANDLING_NO_DOORS){
		Damage_SetDoorStatus(&au->Damage, DOOR_FRONT_LEFT, DOOR_STATUS_MISSING);
		Damage_SetDoorStatus(&au->Damage, DOOR_FRONT_RIGHT, DOOR_STATUS_MISSING);
		Damage_SetDoorStatus(&au->Damage, DOOR_REAR_LEFT, DOOR_STATUS_MISSING);
		Damage_SetDoorStatus(&au->Damage, DOOR_REAR_RIGHT, DOOR_STATUS_MISSING);
	}

	vd->bIsDamaged = false;
	RpClumpForAllAtomics((RpClump*)ed->m_rwObject, VehicleModelInfo_HideAllComponentsAtomicCB, (void*)ATOMIC_FLAG_DAM);

	for(component = CAR_BUMP_FRONT; component < NUM_CAR_NODES; component++){
		if(au->m_aCarNodes[component]){
			CMatrix mat = MatOf(RwFrameGetMatrix(au->m_aCarNodes[component]));
			MatSetTranslate(&mat, MPOS(mat));
			Matrix_UpdateRW(&mat);
		}
	}

	for(component = 0; component < 4; component++)
		Damage_SetWheelStatus(&au->Damage, component, WHEEL_STATUS_OK);

	if(ed->m_modelIndex == MI_HUNTER){
		// Use the C helper and retain the original typed SDK result
		RpAtomicSetFlags((RpAtomic*)((RwObject*)GetFirstObject(au->m_aCarNodes[CAR_WHEEL_LB])), 0);
		// Use the C helper and retain the original typed SDK result
		RpAtomicSetFlags((RpAtomic*)((RwObject*)GetFirstObject(au->m_aCarNodes[CAR_WHEEL_RB])), 0);
	}else if((!!(vd->pHandling->Flags & HANDLING_IS_HELI))){
		// Use the C helper and retain the original typed SDK result
		RpAtomicSetFlags((RpAtomic*)((RwObject*)GetFirstObject(au->m_aCarNodes[CAR_WHEEL_LF])), 0);
		// Use the C helper and retain the original typed SDK result
		RpAtomicSetFlags((RpAtomic*)((RwObject*)GetFirstObject(au->m_aCarNodes[CAR_WHEEL_RF])), 0);
		// Use the C helper and retain the original typed SDK result
		RpAtomicSetFlags((RpAtomic*)((RwObject*)GetFirstObject(au->m_aCarNodes[CAR_WHEEL_LB])), 0);
		// Use the C helper and retain the original typed SDK result
		RpAtomicSetFlags((RpAtomic*)((RwObject*)GetFirstObject(au->m_aCarNodes[CAR_WHEEL_RB])), 0);
	}
}

void
Automobile_SetupDamageAfterLoad(CVehicle *veh)
{
	CAutomobileData *au = AUTO(veh);
	if(au->m_aCarNodes[CAR_BUMP_FRONT])
		Automobile_SetBumperDamage(veh, CAR_BUMP_FRONT, VEHBUMPER_FRONT, false);
	if(au->m_aCarNodes[CAR_BONNET])
		Automobile_SetDoorDamage((CEntity*)veh, CAR_BONNET, DOOR_BONNET, false);
	if(au->m_aCarNodes[CAR_BUMP_REAR])
		Automobile_SetBumperDamage(veh, CAR_BUMP_REAR, VEHBUMPER_REAR, false);
	if(au->m_aCarNodes[CAR_BOOT])
		Automobile_SetDoorDamage((CEntity*)veh, CAR_BOOT, DOOR_BOOT, false);
	if(au->m_aCarNodes[CAR_DOOR_LF])
		Automobile_SetDoorDamage((CEntity*)veh, CAR_DOOR_LF, DOOR_FRONT_LEFT, false);
	if(au->m_aCarNodes[CAR_DOOR_RF])
		Automobile_SetDoorDamage((CEntity*)veh, CAR_DOOR_RF, DOOR_FRONT_RIGHT, false);
	if(au->m_aCarNodes[CAR_DOOR_LR])
		Automobile_SetDoorDamage((CEntity*)veh, CAR_DOOR_LR, DOOR_REAR_LEFT, false);
	if(au->m_aCarNodes[CAR_DOOR_RR])
		Automobile_SetDoorDamage((CEntity*)veh, CAR_DOOR_RR, DOOR_REAR_RIGHT, false);
	if(au->m_aCarNodes[CAR_WING_LF])
		Automobile_SetPanelDamage((CEntity*)veh, CAR_WING_LF, VEHPANEL_FRONT_LEFT, false);
	if(au->m_aCarNodes[CAR_WING_RF])
		Automobile_SetPanelDamage((CEntity*)veh, CAR_WING_RF, VEHPANEL_FRONT_RIGHT, false);
	if(au->m_aCarNodes[CAR_WING_LR])
		Automobile_SetPanelDamage((CEntity*)veh, CAR_WING_LR, VEHPANEL_REAR_LEFT, false);
	if(au->m_aCarNodes[CAR_WING_RR])
		Automobile_SetPanelDamage((CEntity*)veh, CAR_WING_RR, VEHPANEL_REAR_RIGHT, false);
}

RwObject*
GetCurrentAtomicObjectCB(RwObject *object, void *data)
{
	RpAtomic *atomic = (RpAtomic*)object;
	assert(RwObjectGetType(object) == rpATOMIC);
	if(RpAtomicGetFlags(atomic) & rpATOMICRENDER)
		*(RpAtomic**)data = atomic;
	return object;
}

CObject*
Automobile_SpawnFlyingComponent(CVehicle *veh, int32 component, uint32 type)
{
	CAutomobileData *au = AUTO(veh);
	CVehicleData *vd = VEH(veh);
	CPhysicalData *ph = PHYS(veh);
	CEntityData *ed = ENT(veh);
	RpAtomic *atomic;
	RwFrame *frame;
	RwMatrix *matrix;
	CObject *obj;

	if(Object_nNoTempObjects >= NUMTEMPOBJECTS)
		return nil;

	atomic = nil;
	RwFrameForAllObjects(au->m_aCarNodes[component], GetCurrentAtomicObjectCB, &atomic);
	if(atomic == nil)
		return nil;

	// Allocate the flying automobile component without invoking C++ new.
	CObjectPool *objectPool = Pools_GetObjectPool();
		// Access raw storage through the C store or pool API
	obj = ((CObject*)CPool_New(objectPool));
	#ifdef FIX_BUGS
	if (!obj) {
				// Access raw storage through the C store or pool API
		for (int32 i = 0; i < CPool_GetSize(objectPool); i++) {
			// Access raw storage through the C store or pool API
			CObject *existing = ((CObject*)CPool_GetSlot(objectPool, i));
					if (existing && OBJ(existing)->ObjectCreatedBy == TEMP_OBJECT) {
								// Access raw storage through the C store or pool API
				int32 handle = CPool_GetIndex(objectPool, existing);
								World_Remove((CEntity*)existing);
				Entity_DestructEntity((CEntity*)existing);
								// Access raw storage through the C store or pool API
				CPool_Delete(objectPool, existing);
				obj = ((CObject*)CPool_NewAt(objectPool, handle));
								break;
			}
		}
	}
	if (obj)
#endif
		Object_ConstructDefault(obj);
	if(obj == nil)
		return nil;

	if(component == CAR_WINDSCREEN){
		Entity_SetModelIndexNoCreate((CEntity*)obj, MI_CAR_BONNET);
	}else switch(type){
	case COMPGROUP_BUMPER:
		Entity_SetModelIndexNoCreate((CEntity*)obj, MI_CAR_BUMPER);
		break;
	case COMPGROUP_WHEEL:
		Entity_SetModelIndexNoCreate((CEntity*)obj, MI_CAR_WHEEL);
		break;
	case COMPGROUP_DOOR:
		Entity_SetModelIndexNoCreate((CEntity*)obj, MI_CAR_DOOR);
		(PVEC(PHYS(obj)->m_vecCentreOfMass) = V3(0.0f, -0.5f, 0.0f));
		ENT(obj)->bDrawLast = true;
		break;
	case COMPGROUP_BONNET:
		Entity_SetModelIndexNoCreate((CEntity*)obj, MI_CAR_BONNET);
		(PVEC(PHYS(obj)->m_vecCentreOfMass) = V3(0.0f, 0.4f, 0.0f));
		break;
	case COMPGROUP_BOOT:
		Entity_SetModelIndexNoCreate((CEntity*)obj, MI_CAR_BOOT);
		(PVEC(PHYS(obj)->m_vecCentreOfMass) = V3(0.0f, -0.3f, 0.0f));
		break;
	case COMPGROUP_PANEL:
	default:
		Entity_SetModelIndexNoCreate((CEntity*)obj, MI_CAR_PANEL);
		break;
	}

	// object needs base model
	Object_RefModelInfo((CEntity*)obj, ed->m_modelIndex);

	// create new atomic
	matrix = RwFrameGetLTM(au->m_aCarNodes[component]);
	frame = RwFrameCreate();
	atomic = RpAtomicClone(atomic);
	*RwFrameGetMatrix(frame) = *matrix;
	RpAtomicSetFrame(atomic, frame);
	VisibilityPlugins_SetAtomicRenderCallback(atomic, nil);
	Entity_AttachToRwObjectImpl((CEntity*)obj, ((RwObject*)atomic));
	ENT(obj)->bDontStream = true;

	// init object
	PHYS(obj)->m_fMass = 10.0f;
	PHYS(obj)->m_fTurnMass = 25.0f;
	PHYS(obj)->m_fAirResistance = 0.97f;
	PHYS(obj)->m_fElasticity = 0.1f;
	PHYS(obj)->m_fBuoyancy = PHYS(obj)->m_fMass*GTA_GRAVITY/0.75f; // rouz edit (Claude)
	OBJ(obj)->ObjectCreatedBy = TEMP_OBJECT;
	(ENT(obj)->bIsStatic = false);
	OBJ(obj)->bIsPickup = false;
	OBJ(obj)->bUseVehicleColours = true;
	OBJ(obj)->m_colour1 = vd->m_currentColour1;
	OBJ(obj)->m_colour2 = vd->m_currentColour2;

	// life time - the more objects the are, the shorter this one will live
	Object_nNoTempObjects++;
	if(Object_nNoTempObjects > 20)
		OBJ(obj)->m_nEndOfLifeTime = (*Timer_GetTimeInMilliseconds()) + 20000/5.0f;
	else if(Object_nNoTempObjects > 10)
		OBJ(obj)->m_nEndOfLifeTime = (*Timer_GetTimeInMilliseconds()) + 20000/2.0f;
	else
		OBJ(obj)->m_nEndOfLifeTime = (*Timer_GetTimeInMilliseconds()) + 20000;

	// Delegate the speed of the component to the C implementation
	Automobile_FlyingComponentSpeed(&PVEC(ph->m_vecMoveSpeed), UP(veh).z, component == COMPGROUP_BONNET || component == COMPGROUP_BOOT || component == CAR_WINDSCREEN, &PVEC(PHYS(obj)->m_vecMoveSpeed));

	PVEC(PHYS(obj)->m_vecTurnSpeed) = VScale(PVEC(ph->m_vecTurnSpeed), 2.0f); // rouz edit (Claude)

	// push component away from car
	CVector dist = VSub(POS(obj), POS(veh)); // rouz edit (Claude)
	(dist = VNormalise(dist));
	if(component == COMPGROUP_BONNET || component == COMPGROUP_BOOT || component == CAR_WINDSCREEN){
		// push these up some
		dist = VAdd(dist, UP(veh)); // rouz edit (Claude)
		if(UP(veh).z > 0.0f){
			// simulate fast upward movement if going fast
			float speed = V2Mag(V2Of(PVEC(ph->m_vecMoveSpeed)));
			MatTranslate(MAT(obj), VScale(UP(veh), speed)); // rouz edit (Claude)
		}
	}
	MoveForce(obj, dist);

	if(type == COMPGROUP_WHEEL){
		PHYS(obj)->m_fTurnMass = 5.0f;
		PVEC(PHYS(obj)->m_vecTurnSpeed).x = 0.5f;
		PHYS(obj)->m_fAirResistance = 0.99f;
	}

	if(ed->m_status == STATUS_WRECKED && Entity_IsVisibleImpl((CEntity*)veh) && VDot(dist, VSub((*Camera_GetPositionPtr()), POS(veh))) > -0.5f){ // rouz edit (Claude)
		dist = VSub((*Camera_GetPositionPtr()), POS(veh)); // rouz edit (Claude)
		(dist = VNormalise(dist));
		dist.z += 0.3f;
		MoveForce(veh, VScale(dist, 5.0f)); // rouz edit (Claude)
	}

	if(CollisionModel_ProcessColModels(MAT(obj)->f, EntityColModel(obj), MAT(veh)->f, EntityColModel(veh), World_m_aTempColPts, nil, nil, &Collision_ms_colModelCache) > 0)
		OBJ(obj)->m_pCollidingEntity = (CEntity*)veh;

	if(ed->bRenderScorched)
		ENT(obj)->bRenderScorched = true;

	World_Add((CEntity*)obj);

	return obj;
}

CObject*
Automobile_RemoveBonnetInPedCollision(CVehicle *veh)
{
	CAutomobileData *au = AUTO(veh);
	CObject *obj;

	if(Damage_GetDoorStatus(&au->Damage, DOOR_BONNET) == DOOR_STATUS_SWINGING &&
	   Door_RetAngleWhenOpen(&au->Doors[DOOR_BONNET])*0.4f < au->Doors[DOOR_BONNET].m_fAngle){
#ifdef FIX_BUGS
		obj = Automobile_SpawnFlyingComponent(veh, CAR_BONNET, COMPGROUP_BONNET);
#else
		obj = Automobile_SpawnFlyingComponent(veh, CAR_BONNET, COMPGROUP_DOOR);
#endif
		// make both doors invisible on car
		Automobile_SetComponentVisibility(veh, au->m_aCarNodes[CAR_BONNET], ATOMIC_FLAG_NONE);
		Damage_SetDoorStatus(&au->Damage, DOOR_BONNET, DOOR_STATUS_MISSING);
		return obj;
	}
	return nil;
}

void
Automobile_SetPanelDamage(CEntity *car, int32 component, int32 panel, bool noFlyingComponents)
{
	CVehicle *veh = (CVehicle*)car;
	CAutomobileData *au = AUTO(veh);
	CPhysicalData *ph = PHYS(veh);
	int status = Damage_GetPanelStatus(&au->Damage, panel);
	if(au->m_aCarNodes[component] == nil)
		return;
	if(status == PANEL_STATUS_SMASHED1){
		if(panel == VEHPANEL_WINDSCREEN)
			DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_WINDSHIELD_CRACK, 0.0f);
		// show damaged part
		Automobile_SetComponentVisibility(veh, au->m_aCarNodes[component], ATOMIC_FLAG_DAM);
	}else if(status == PANEL_STATUS_MISSING){
		if(!noFlyingComponents)
			Automobile_SpawnFlyingComponent(veh, component, COMPGROUP_PANEL);
		else if(panel == VEHPANEL_WINDSCREEN)
			Glass_CarWindscreenShatters(veh, false);
		// hide both
		Automobile_SetComponentVisibility(veh, au->m_aCarNodes[component], ATOMIC_FLAG_NONE);
	}
}

void
Automobile_SetBumperDamage(CVehicle *veh, int32 component, ePanels panel, bool noFlyingComponents)
{
	CAutomobileData *au = AUTO(veh);
	CEntityData *ed = ENT(veh);
	int status = Damage_GetPanelStatus(&au->Damage, panel);
	if(au->m_aCarNodes[component] == nil){
		printf("Trying to damage component %d of %s\n",
			component, ((CBaseModelInfoData*)(((CBaseModelInfoData*)ModelRegistry_Get(ed->m_modelIndex))))->m_name); // rouz edit (ChatGPT)
		return;
	}
	if(status == PANEL_STATUS_SMASHED1){
		// show damaged part
		Automobile_SetComponentVisibility(veh, au->m_aCarNodes[component], ATOMIC_FLAG_DAM);
	}else if(status == PANEL_STATUS_MISSING){
		if(!noFlyingComponents)
			Automobile_SpawnFlyingComponent(veh, component, COMPGROUP_BUMPER);
		// hide both
		Automobile_SetComponentVisibility(veh, au->m_aCarNodes[component], ATOMIC_FLAG_NONE);
	}
}

void
Automobile_SetDoorDamage(CEntity *car, int32 component, int32 door, bool noFlyingComponents)
{
	CVehicle *veh = (CVehicle*)car;
	CAutomobileData *au = AUTO(veh);
	CVehicleData *vd = VEH(veh);
	CEntityData *ed = ENT(veh);
	int status = Damage_GetDoorStatus(&au->Damage, door);
	if(au->m_aCarNodes[component] == nil){
		printf("Trying to damage component %d of %s\n",
			component, ((CBaseModelInfoData*)(((CBaseModelInfoData*)ModelRegistry_Get(ed->m_modelIndex))))->m_name); // rouz edit (ChatGPT)
		return;
	}

	if(!Vehicle_CanDoorsBeDamaged(veh) && status > DOOR_STATUS_SMASHED && door != DOOR_BONNET && door != DOOR_BOOT){
		Damage_SetDoorStatus(&au->Damage, door, DOOR_STATUS_SMASHED);
		status = DOOR_STATUS_SMASHED;
	}

	if(door == DOOR_BOOT && status == DOOR_STATUS_SWINGING && vd->pHandling->Flags & HANDLING_NOSWING_BOOT){
		Damage_SetDoorStatus(&au->Damage, DOOR_BOOT, DOOR_STATUS_MISSING);
		status = DOOR_STATUS_MISSING;
	}

	switch(status){
	case DOOR_STATUS_SMASHED:
		// show damaged part
		Automobile_SetComponentVisibility(veh, au->m_aCarNodes[component], ATOMIC_FLAG_DAM);
		break;
	case DOOR_STATUS_SWINGING:
		// turn off angle cull for swinging doors
		RwFrameForAllObjects(au->m_aCarNodes[component], VehicleModelInfo_SetAtomicFlagCB, (void*)ATOMIC_FLAG_NOCULL);
		break;
	case DOOR_STATUS_MISSING:
		if(!noFlyingComponents){
			if(door == DOOR_BONNET)
				Automobile_SpawnFlyingComponent(veh, component, COMPGROUP_BONNET);
			else if(door == DOOR_BOOT)
				Automobile_SpawnFlyingComponent(veh, component, COMPGROUP_BOOT);
			else
				Automobile_SpawnFlyingComponent(veh, component, COMPGROUP_DOOR);
		}
		// hide both
		Automobile_SetComponentVisibility(veh, au->m_aCarNodes[component], ATOMIC_FLAG_NONE);
		break;
	}
}


static RwObject*
SetVehicleAtomicVisibilityCB(RwObject *object, void *data)
{
	uint32 flags = (uint32)(uintptr)data;
	RpAtomic *atomic = (RpAtomic*)object;
	if((VisibilityPlugins_GetAtomicId(atomic) & (ATOMIC_FLAG_OK|ATOMIC_FLAG_DAM)) == flags)
		RpAtomicSetFlags(atomic, rpATOMICRENDER);
	else
		RpAtomicSetFlags(atomic, 0);
	return object;
}

void
Automobile_SetComponentVisibility(CVehicle *veh, RwFrame *frame, uint32 flags)
{
	CVehicleData *vd = VEH(veh);
	Automobile_HideAllComps(veh);
	vd->bIsDamaged = true;
	RwFrameForAllObjects(frame, SetVehicleAtomicVisibilityCB, (void*)flags);
}

void
Automobile_SetupModelNodes(CVehicle *veh)
{
	CAutomobileData *au = AUTO(veh);
	CEntityData *ed = ENT(veh);
	// Clear the node array in C before filling it
	Automobile_ClearCarNodes(AUTO(veh));
	ClumpModelInfo_FillFrameArray(((RpClump*)ed->m_rwObject), (RwFrame**)au->m_aCarNodes);
}

void
Automobile_SetTaxiLight(CVehicle *veh, bool light)
{
	CAutomobileData *au = AUTO(veh);
	au->bTaxiLight = light;
}



void
Automobile_HideAllComps(CVehicle *veh)
{
	// empty
}

void
Automobile_ShowAllComps(CVehicle *veh)
{
	// empty
}



void
Automobile_SetAllTaxiLights(bool set)
{
	Automobile_m_sAllTaxiLights = set;
}





void
Automobile_PopBoot(CVehicle *veh)
{
	CAutomobileData *au = AUTO(veh);
	switch(Damage_GetDoorStatus(&au->Damage, DOOR_BOOT)){
	case DOOR_STATUS_OK:
	case DOOR_STATUS_SMASHED:
		au->Doors[DOOR_BOOT].m_fAngle = au->Doors[DOOR_BOOT].m_fMinAngle;
		CMatrix mat = MatOf(RwFrameGetMatrix(au->m_aCarNodes[CAR_BOOT]));
		CVector pos = MPOS(mat);
		float axes[3] = { 0.0f, 0.0f, 0.0f };
		axes[au->Doors[DOOR_BOOT].m_nAxis] = au->Doors[DOOR_BOOT].m_fAngle;
		MatrixMath_SetRotate(mat.f, axes[0], axes[1], axes[2]);
		MatTranslate(&mat, pos);
		Matrix_UpdateRW(&mat);
	}
}



void
Automobile_CloseAllDoors(CVehicle *veh)
{
	CEntityData *ed = ENT(veh);
	VehicleModelInfoC *mi = (VehicleModelInfoC*)ModelRegistry_Get(ed->m_modelIndex); // rouz edit (ChatGPT)
	if(!Automobile_IsDoorMissing(AUTO(veh), DOOR_FRONT_LEFT))
		Automobile_OpenDoor(veh, CAR_DOOR_LF, DOOR_FRONT_LEFT, 0.0f);
	if(mi->m_numDoors > 1){
		if(!Automobile_IsDoorMissing(AUTO(veh), DOOR_FRONT_RIGHT))
			Automobile_OpenDoor(veh, CAR_DOOR_RF, DOOR_FRONT_RIGHT, 0.0f);
		if(mi->m_numDoors > 2){
			if(!Automobile_IsDoorMissing(AUTO(veh), DOOR_REAR_LEFT))
				Automobile_OpenDoor(veh, CAR_DOOR_LR, DOOR_REAR_LEFT, 0.0f);
			if(!Automobile_IsDoorMissing(AUTO(veh), DOOR_REAR_RIGHT))
				Automobile_OpenDoor(veh, CAR_DOOR_RR, DOOR_REAR_RIGHT, 0.0f);
		}
	}
}


CPed*
Automobile_KnockPedOutCar(CVehicle *veh, eWeaponType weapon, uint16 door, CPed *ped)
{
	CPhysicalData *ph = PHYS(veh);
	AnimationId anim = ANIM_STD_KO_FRONT;
	if(ped == nil)
		return nil;

	PED(ped)->m_vehDoor = door;
	Ped_SetPedState((CEntity*)ped, PED_IDLE);
	// Use the complete C animation manager at the original call boundary
	AnimManager_BlendAnimation(((RpClump*)ENT(ped)->m_rwObject), PED(ped)->m_animGroup, ANIM_STD_IDLE, 100.0f);
	Ped_PedSetOutCarCB(nil, ped); // rouz edit (Claude)
	Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
	if(UP(veh).z < 0.0f)
		Placeable_SetHeading(Entity_GetPlaceable((CEntity*)ped), General_LimitRadianAngle(VHeading(FWD(veh)) + PI));
	else
		Placeable_SetHeading(Entity_GetPlaceable((CEntity*)ped), VHeading(FWD(veh)));

	switch(weapon){
	case WEAPONTYPE_UNARMED:
	case WEAPONTYPE_UNIDENTIFIED:
		PVEC(PHYS(ped)->m_vecMoveSpeed) = PVEC(ph->m_vecMoveSpeed);
		PED(ped)->m_pCollidingEntity = (CEntity*)veh;
		anim = ANIM_STD_NUM;
		break;

	case WEAPONTYPE_BASEBALLBAT:
	case WEAPONTYPE_RAMMEDBYCAR:
	case WEAPONTYPE_FALL:
		PVEC(PHYS(ped)->m_vecMoveSpeed) = PVEC(ph->m_vecMoveSpeed);
		anim = ANIM_STD_SPINFORWARD_LEFT;
		MoveForce(veh, VAdd(VScale(UP(veh), 4.0f), VScale(RIGHT(veh), 8.0f))); // rouz edit (Claude)
		break;
	}

	if(weapon != WEAPONTYPE_UNARMED){
		Ped_SetFall((CPed*)ped, 1000, anim, 0);
		PED(ped)->bIsStanding = false;
		PED(ped)->m_headingRate = 0.0f;
	}
	PED(ped)->m_pMyVehicle = nil;
	return ped;
}

#ifdef COMPATIBLE_SAVES
void
Automobile_Save(CVehicle *veh, uint8 **buf)
{
	CAutomobileData *au = AUTO(veh);
	Vehicle_SaveImpl(veh, buf);
		// Transfer save data through the C buffer API with explicit sizes
	WriteSaveBuf(&(*buf), &au->Damage, sizeof(au->Damage));
	ZeroSaveBuf(&(*buf), 1500 - 672 - sizeof(CDamageManager));
	}

void
Automobile_Load(CVehicle *veh, uint8 **buf)
{
	CAutomobileData *au = AUTO(veh);
	Vehicle_LoadImpl(veh, buf);
		// Transfer save data through the C buffer API with explicit sizes
	ReadSaveBuf(&au->Damage, &(*buf), sizeof(au->Damage));
	SkipSaveBuf(&(*buf), 1500 - 672 - sizeof(CDamageManager));
		Automobile_SetupDamageAfterLoad(veh);
}
#endif




