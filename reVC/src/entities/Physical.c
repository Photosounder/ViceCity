//+ rouz edit (Claude)
// CPhysical's construction, sector and moving list membership, and damage record, in C
#include "common.h"
#include <string.h>
#include "World.h"
#include "Physical.h"
#include "SurfaceTypes.h"
#include "GameLevels.h"
#include "EntityLayout.h"
#include "Collision.h"
#include "ColPoint.h"
#include "PlayerInfo.h"
#include "PedConstants.h"
#include "ModelRegistry.h"
#include "main.h"
#include "ModelIndices.h"
#include "ObjectLayout.h"
#include "SurfaceTable.h"
#include "SurfaceTypes.h"
#include "Particle.h"
#include "ParticleType.h"
#include "ParticleObject.h"
#include "Glass.h"
#include "Pickups.h"
#include "Stats.h"
#include "General.h"
#include "Object.h"
#include "PedStates.h"
#include "ColBox.h"
#include "MatrixMath.h"
#include "DMAudio.h"
#include "CarCtrl.h"
#include "AutomobileLayout.h"
#include "BikeLayout.h"
#include "WorldSectors.h"
#include "Camera.h"

#define ENT(e) Entity_GetData(e)
#define PHYS(e) Physical_GetData(e)
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable(e)->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)

//+ rouz edit (Claude)
#include "HandlingFlags.h"

float Physical_fGravity = GTA_GRAVITY;		// the current gravity, real in the realistic physics mode

#define REALISTIC_PED_DRAG_AREA 0.45f		// drag coefficient times frontal area in m^2 of a ped flailing about in the air, falls at 180 km/h
//- rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)

#define PLACE(e) Entity_GetPlaceable(e)

#ifdef WALLCLIMB_CHEAT
bool gGravityCheat;
#endif

// Vector arithmetic on CVector for the collision code
static inline CVector V3(float x, float y, float z) { CVector r; r.x = x; r.y = y; r.z = z; return r; }
static inline CVector V3_FromPhys(PhysicalVec v) { return V3(v.x, v.y, v.z); }
static inline CVector V3_FromCol(CollisionVector3 v) { return V3(v.x, v.y, v.z); }
static inline CVector V3_Add(CVector a, CVector b) { return V3(a.x+b.x, a.y+b.y, a.z+b.z); }
static inline CVector V3_Sub(CVector a, CVector b) { return V3(a.x-b.x, a.y-b.y, a.z-b.z); }
static inline CVector V3_Scale(CVector a, float s) { return V3(a.x*s, a.y*s, a.z*s); }
static inline float V3_Dot(CVector a, CVector b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
static inline float V3_MagSqr(CVector a) { return V3_Dot(a, a); }
static inline float V3_Mag(CVector a) { return Sqrt(V3_MagSqr(a)); }
static inline CVector V3_Cross(CVector a, CVector b) { return V3(a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x); }
static inline CVector V3_Normalised(CVector a)
{
	VectorMath3 v = { a.x, a.y, a.z };
	VectorMath_Normalise(&v);
	return V3(v.x, v.y, v.z);
}
static inline CVector V3_Pos(CEntity *e) { const CMatrix *m = MAT(e); return V3(m->px, m->py, m->pz); }
// The rotation part of the entity matrix applied to a vector
static inline CVector V3_Rotate(CEntity *e, CVector v)
{
	const CMatrix *m = MAT(e);
	return V3(m->rx*v.x + m->fx*v.y + m->ux*v.z,
	          m->ry*v.x + m->fy*v.y + m->uy*v.z,
	          m->rz*v.x + m->fz*v.y + m->uz*v.z);
}

// Speed of a point of a physical entity, given as its offset from the centre
static CVector
Speed(CEntity *e, CVector r)
{
	VectorMath3 v = { r.x, r.y, r.z };
	v = Physical_GetSpeed(PHYS(e), v);
	return V3(v.x, v.y, v.z);
}

// CPhysical::GetMass: the mass felt at a point along a direction
static float
MassAt(CEntity *e, CVector pos, CVector dir)
{
	return 1.0f / (V3_MagSqr(V3_Cross(pos, dir))/PHYS(e)->m_fTurnMass +
	               1.0f/PHYS(e)->m_fMass);
}

static void MoveForce(CEntity *e, CVector j) { Physical_ApplyMoveForce(PHYS(e), j.x, j.y, j.z); }
static void TurnForce(CEntity *e, CVector j, CVector p) { Physical_ApplyTurnForce(PLACE(e), PHYS(e), j.x, j.y, j.z, p.x, p.y, p.z); }
static void FrictionMoveForce(CEntity *e, CVector j) { Physical_ApplyFrictionMoveForce(PHYS(e), j.x, j.y, j.z); }
static void FrictionTurnForce(CEntity *e, CVector j, CVector p) { Physical_ApplyFrictionTurnForce(PLACE(e), PHYS(e), j.x, j.y, j.z, p.x, p.y, p.z); }

static bool
IsKinematicCollisionSurface(CEntity *ent)
{
	return ent && Entity_IsVehicle(ENT(ent)) && VEH(ent)->m_vehType == VEHICLE_TYPE_PLANE;
}

// Speed of a point of a moving surface that collisions are resolved against
static CVector
KinematicCollisionSurfaceSpeed(CEntity *ent, CVector point)
{
	if(IsKinematicCollisionSurface(ent))
		return Speed(ent, V3_Sub(point, V3_Pos(ent)));
	return V3(0.0f, 0.0f, 0.0f);
}

CPhysicalData *
Physical_GetData(CEntity *physical)
{
	return &((CPhysicalStruct*)physical)->physical;
}

void
Physical_AddEntityToMovingList(CEntity *physical)
{
	Physical_AddToMovingListImpl(physical);
}

void
Physical_Construct(CEntity *e)
{
	CPhysicalData *p = PHYS(e);
	PhysicalVec zero = { 0.0f, 0.0f, 0.0f };
	int i;

	// Initialize sector membership at the former list constructor boundary
	EntryInfoList_Init(&p->m_entryInfoList);

#ifdef FIX_BUGS
	p->m_nLastTimeCollided = 0;
#endif

	p->m_fForceMultiplier = 1.0f;
	p->m_vecMoveSpeed = zero;
	p->m_vecTurnSpeed = zero;
	p->m_vecMoveFriction = zero;
	p->m_vecTurnFriction = zero;
	p->m_vecMoveSpeedAvg = zero;
	p->m_vecTurnSpeedAvg = zero;

	p->m_movingListNode = NULL;
	p->m_nStaticFrames = 0;

	p->m_nCollisionRecords = 0;
	for(i = 0; i < 6; i++)
		p->m_aCollisionRecords[i] = NULL;

	p->m_bIsVehicleBeingShifted = false;
	p->bJustCheckCollision = false;

	p->m_nDamagePieceType = 0;
	p->m_fDamageImpulse = 0.0f;
	p->m_pDamageEntity = NULL;
	p->m_vecDamageNormal = zero;

	ENT(e)->bUsesCollision = true;
	p->m_audioEntityId = -5;
	p->m_phys_unused1 = 100.0f;
	p->m_vecCentreOfMass = zero;
	p->m_phys_unused2 = 0;

	p->bIsHeavy = false;
	p->bAffectedByGravity = true;
	p->bInfiniteMass = false;
	p->m_phy_flagA08 = false;
	p->bIsInWater = false;
	p->bHitByTrain = false;
	p->bSkipLineCol = false;

	p->m_fDistanceTravelled = 0.0f;

	p->m_phy_flagA20 = false;

#ifdef FIX_BUGS
	p->m_nSurfaceTouched = SURFACE_DEFAULT;
#endif
	p->m_nZoneLevel = LEVEL_GENERIC;

	p->bIsFrozen = false;
	p->bDontLoadCollision = false;
}

void
Physical_Destruct(CEntity *e)
{
	// Preserve the explicit flush followed by the former member destructor
	EntryInfoList_Flush(&PHYS(e)->m_entryInfoList);
	EntryInfoList_Destroy(&PHYS(e)->m_entryInfoList);
}

void
Physical_AddImpl(CEntity *e)
{
	Physical_Add((CPhysicalStruct*)e, World_GetSector(0, 0));
}

void
Physical_RemoveImpl(CEntity *e)
{
	Physical_Remove((CPhysicalStruct*)e);
}

// Moves an entity sideways, its rendered frame too since some callers already synced it for this frame
static void
ShiftForWrap(CEntity *e, float dx, float dy)
{
	CMatrix *m = MAT(e);
	m->px += dx;
	m->py += dy;
	Matrix_UpdateRW(m);
	Entity_UpdateRwFrame(e);
}

// Moves a vehicle, ped or object whose centre went past an edge of the world over to the opposite edge, keeping its speed
// and orientation, along with the people in it and the camera following it, so the world wraps around instead of ending
static void
Physical_WrapAtWorldEdge(CEntity *e)
{
	CMatrix *m = MAT(e);
	float wrapsX = floorf((m->px - WORLD_MIN_X) / WORLD_SIZE_X);
	float wrapsY = floorf((m->py - WORLD_MIN_Y) / WORLD_SIZE_Y);
	float dx, dy;
	if (!(isfinite(wrapsX) && isfinite(wrapsY)) || (wrapsX == 0.0f && wrapsY == 0.0f))
		return;
	dx = -wrapsX * WORLD_SIZE_X;
	dy = -wrapsY * WORLD_SIZE_Y;
	ShiftForWrap(e, dx, dy);

	// The driver and the passengers ride along
	if (ENT(e)->m_type == ENTITY_TYPE_VEHICLE) {
		CVehicleData *v = VEH(e);
		if (v->pDriver)
			ShiftForWrap((CEntity*)v->pDriver, dx, dy);
		for (int i = 0; i < v->m_nNumMaxPassengers; i++)
			if (v->pPassengers[i])
				ShiftForWrap((CEntity*)v->pPassengers[i], dx, dy);
	}

	Camera_WrapWithEntity(e, dx, dy);
}

void
Physical_RemoveAndAddImpl(CEntity *e)
{
	Physical_WrapAtWorldEdge(e);
	Physical_RemoveAndAdd((CPhysicalStruct*)e, World_GetSector(0, 0));
}

void
Physical_AddToMovingListImpl(CEntity *e)
{
	Physical_AddToMovingList((CPhysicalStruct*)e, &World_ms_listMovingEntityPtrs);
}

void
Physical_RemoveFromMovingListImpl(CEntity *e)
{
	Physical_RemoveFromMovingList((CPhysicalStruct*)e, &World_ms_listMovingEntityPtrs);
}

void
Physical_SetDamagedPieceRecordImpl(CEntity *e, uint16 piece, float impulse, CEntity *entity, float nx, float ny, float nz)
{
	// Record the damage then register the reference
	Physical_SetDamagedPieceRecord(PHYS(e), piece, impulse, entity, nx, ny, nz);
	References_RegisterReference(entity, &PHYS(e)->m_pDamageEntity);
}

void
Physical_GetSpeedAt(CEntity *physical, const CVector *offset, CVector *out)
{
	VectorMath3 v = { offset->x, offset->y, offset->z };
	v = Physical_GetSpeed(PHYS(physical), v);
	out->x = v.x; out->y = v.y; out->z = v.z;
}

// The world position of a point given in the frame of a matrix
static CVector
TransformPoint(const CMatrix *m, const CVector *v)
{
	CVector r;
	r.x = m->rx*v->x + m->fx*v->y + m->ux*v->z + m->px;
	r.y = m->ry*v->x + m->fy*v->y + m->uy*v->z + m->py;
	r.z = m->rz*v->x + m->fz*v->y + m->uz*v->z + m->pz;
	return r;
}

void
Physical_AddCollisionRecordImpl(CEntity *e, CEntity *ent)
{
	// Start the alarm of both vehicles when two vehicles collide
	if(Entity_IsVehicle(ENT(e)) && Entity_IsVehicle(ENT(ent))){
		if(VEH(e)->m_nAlarmState == -1)
			VEH(e)->m_nAlarmState = 15000;
		if(VEH(ent)->m_nAlarmState == -1)
			VEH(ent)->m_nAlarmState = 15000;
	}
	// Delegate flags, time stamp and record keeping to the C implementation
	Physical_AddCollisionRecord(ENT(e), PHYS(e), ENT(ent), ent, (*Timer_GetTimeInMilliseconds()));
}

void
Physical_PlacePhysicalRelativeToOtherPhysical(CEntity *other, CEntity *phys, const CVector *localPos)
{
	CVector worldPos = TransformPoint(MAT(other), localPos);
	float step = 0.9f * (*Timer_GetTimeStep());
	PhysicalVec *otherSpeed = &PHYS(other)->m_vecMoveSpeed;
	CMatrix *m;

	World_Remove(phys);
	Entity_SetMatrix(phys, MAT(other));
	m = MAT(phys);
	m->px = otherSpeed->x*step + worldPos.x;
	m->py = otherSpeed->y*step + worldPos.y;
	m->pz = otherSpeed->z*step + worldPos.z;
	PHYS(phys)->m_vecMoveSpeed = *otherSpeed;
	Matrix_UpdateRW(m);
	Entity_UpdateRwFrame(phys);
	World_Add(phys);
}

void
Physical_ResyncPedsCarriedByVehicle(CEntity *surface)
{
	CPtrNode *node;
	const CMatrix *sm = MAT(surface);

	// Skip surfaces that should keep the original standing behaviour.
	if(!rouz.glue_on_vehs || !Entity_IsVehicle(ENT(surface)) || VEH(surface)->m_vehType == VEHICLE_TYPE_BOAT)
		return;

	// Move each standing ped from its vehicle-local anchor into this vehicle frame.
	for(node = World_ms_listMovingEntityPtrs.first; node; node = node->next) {
		CEntity *ent = (CEntity*)node->item;
		CPedData *ped;
		CVector origin, surfacePoint, offset, surfaceVelocity;
		CMatrix *pm;

		if(!Entity_IsPed(ENT(ent)))
			continue;

		ped = PED(ent);
		if(ped->bInVehicle || ped->m_attachedTo || !ped->bIsStanding || (CEntity*)ped->m_pCurrentPhysSurface != surface)
			continue;

		origin.x = ped->surf_rel_origin.x; origin.y = ped->surf_rel_origin.y; origin.z = ped->surf_rel_origin.z;
		surfacePoint = TransformPoint(sm, &origin);
		ped->m_vecOffsetFromPhysSurface.x = surfacePoint.x - sm->px;
		ped->m_vecOffsetFromPhysSurface.y = surfacePoint.y - sm->py;
		ped->m_vecOffsetFromPhysSurface.z = surfacePoint.z - sm->pz;

		pm = MAT(ent);
		pm->px = surfacePoint.x;
		pm->py = surfacePoint.y;
		pm->pz = surfacePoint.z + FEET_OFFSET;

		offset.x = ped->m_vecOffsetFromPhysSurface.x; offset.y = ped->m_vecOffsetFromPhysSurface.y; offset.z = ped->m_vecOffsetFromPhysSurface.z;
		Physical_GetSpeedAt(surface, &offset, &surfaceVelocity);
		PHYS(ent)->m_vecMoveSpeed.x = surfaceVelocity.x + ped->m_moved.x;
		PHYS(ent)->m_vecMoveSpeed.y = surfaceVelocity.y + ped->m_moved.y;
		PHYS(ent)->m_vecMoveSpeed.z = surfaceVelocity.z;

		Matrix_UpdateRW(pm);
		Entity_UpdateRwFrame(ent);
		Physical_RemoveAndAddImpl(ent);
	}
}

int32
Physical_ProcessEntityCollisionImpl(CEntity *e, CEntity *ent, CColPoint *colpoints)
{
	int32 numSpheres = Collision_ProcessColModelsP(
		MAT(e), (CColModel*)ModelRegistry_Collision(ModelRegistry_Get(ENT(e)->m_modelIndex)),
		MAT(ent), (CColModel*)ModelRegistry_Collision(ModelRegistry_Get(ENT(ent)->m_modelIndex)),
		colpoints);	// No Lines allowed!
	if(numSpheres > 0){
		Physical_AddCollisionRecordImpl(e, ent);
		if(!Entity_IsBuilding(ENT(ent)))	// Can't this catch dummies too?
			Physical_AddCollisionRecordImpl(ent, e);
		if(Entity_IsBuilding(ENT(ent)) || Entity_GetIsStatic(ENT(ent)))
			ENT(e)->bHasHitWall = true;
	}
	return numSpheres;
}

void
Physical_ProcessControlImpl(CEntity *e)
{
	// rouz edit, bIsInWater used to be cleared here for non-peds and no idea why it was disabled for vehicles
	// The first half is handled by the C implementation
	if(!Physical_ProcessControlStart((CPhysicalStruct*)e, (*Timer_GetTimeStep())))
		return;
	Physical_ApplyGravityImpl(e);
	Physical_ApplyFriction(PHYS(e));
	Physical_ApplyAirResistanceImpl(e);
}

void
Physical_ApplyGravityImpl(CEntity *e)
{
	if (rouz_acceleration_cheats(e))
		return;

	if (!PHYS(e)->bAffectedByGravity)
		return;
#ifdef WALLCLIMB_CHEAT
	if (gGravityCheat && e == (CEntity*)FindPlayerVehicle()) {
		static CVector gravityUp = { 0.0f, 0.0f, 1.0f }, surfaceUp = { 0.0f, 0.0f, 1.0f };
		const CMatrix *m = MAT(e);
		CVector pos = { m->px, m->py, m->pz };
		CVector belowCar = { m->px - 2.0f*m->ux, m->py - 2.0f*m->uy, m->pz - 2.0f*m->uz };
		CColPoint point;
		CEntity *entity;
		CVector gOut;
		float g;
		if (World_ProcessLineOfSightP(&pos, &belowCar, &point, &entity, true, false, false, false, false, false, false, false)) {
			surfaceUp.x = point.normal.x; surfaceUp.y = point.normal.y; surfaceUp.z = point.normal.z;
		} else {
			surfaceUp.x = 0.0f; surfaceUp.y = 0.0f; surfaceUp.z = 1.0f;
		}
		// Delegate the blending of the gravity direction to the C implementation
		Physical_BlendGravityUp(&gravityUp, &surfaceUp, (*Timer_GetTimeStep()), &gOut);
		gravityUp = gOut;
		g = GRAVITY * (*Timer_GetTimeStep());
		PHYS(e)->m_vecMoveSpeed.x -= g * gravityUp.x;
		PHYS(e)->m_vecMoveSpeed.y -= g * gravityUp.y;
		PHYS(e)->m_vecMoveSpeed.z -= g * gravityUp.z;
		return;
	}
#endif
	PHYS(e)->m_vecMoveSpeed.z -= GRAVITY * (*Timer_GetTimeStep());
}

//+ rouz edit (Claude)
// Air density in kg/m^3 at a height in metres, thinning out by a factor e every 10.4 km
float
Physical_AirDensity(float z)
{
	return 1.225f * expf(-z / 10400.0f);
}

// Drag coefficient times frontal area in m^2 used by the realistic physics mode, 0 for what keeps the game's own air resistance
// (boats, helicopters, planes and objects)
static float
RealisticDragArea(CEntity *e)
{
	if (Entity_IsPed(ENT(e)))
		return REALISTIC_PED_DRAG_AREA;
	if (Entity_IsVehicle(ENT(e))) {
		CVehicleData *v = VEH(e);
		tHandlingData *h = v->pHandling;
		float frontal = h->Dimension.x * h->Dimension.z;
		float cd;

		// The rider and the bike only fill part of their box, 0.3 to 0.5 m^2 like real ones
		if (v->m_vehType == VEHICLE_TYPE_BIKE)
			return 0.3f * frontal;
		if (v->m_vehType != VEHICLE_TYPE_CAR || (h->Flags & (HANDLING_IS_HELI | HANDLING_IS_PLANE | HANDLING_IS_BOAT)))
			return 0.0f;

		// Drag coefficients of buses and lorries, vans, sports cars and ordinary cars, whose body fills about 85% of its box seen from the front
		if (h->Flags & (HANDLING_IS_BUS | HANDLING_IS_BIG))
			cd = 0.65f;
		else if (h->Flags & HANDLING_IS_VAN)
			cd = 0.45f;
		else if (h->Flags & HANDLING_IS_LOW)
			cd = 0.30f;
		else
			cd = 0.35f;
		return cd * 0.85f * frontal;
	}
	return 0.0f;
}
//- rouz edit (Claude)

void
Physical_ApplyAirResistanceImpl(CEntity *e)
{
	// rouz edit, flight mode
	if (rouz.flight && (e == (CEntity*)FindPlayerVehicle() || (void*)e == rouz.rc_veh))
		return;

	//+ rouz edit (Claude)
	// Real air drag in the realistic physics mode on cars, bikes and peds, a = rho Cd A v^2 / 2m with the metre and the step
	// making the units work out as they are, integrated exactly over the step as v / (1 + k v t), the spin dies down like before
	if (rouz.realistic_physics && ENT(e)->m_status != STATUS_GHOST) {
		float dragArea = RealisticDragArea(e);
		if (dragArea > 0.0f) {
			CPhysicalData *ph = PHYS(e);
			float ts = *Timer_GetTimeStep();
			float k = Physical_AirDensity(MAT(e)->pz) * dragArea / (2.0f * Max(ph->m_fMass, 1.0f));
			float speed = sqrtf(ph->m_vecMoveSpeed.x*ph->m_vecMoveSpeed.x + ph->m_vecMoveSpeed.y*ph->m_vecMoveSpeed.y + ph->m_vecMoveSpeed.z*ph->m_vecMoveSpeed.z);
			float f = 1.0f / (1.0f + k * speed * ts), t = powf(0.99f, ts);
			ph->m_vecMoveSpeed.x *= f; ph->m_vecMoveSpeed.y *= f; ph->m_vecMoveSpeed.z *= f;
			ph->m_vecTurnSpeed.x *= t; ph->m_vecTurnSpeed.y *= t; ph->m_vecTurnSpeed.z *= t;
			return;
		}
	}
	//- rouz edit (Claude)

	// Delegate to the C implementation
	Physical_ApplyAirResistance(PHYS(e), (*Timer_GetTimeStep()), ENT(e)->m_status == STATUS_GHOST);
}

bool
Physical_ApplyCollisionSurface(CEntity *e, CColPoint *colpoint, float *impulse)
{
	CPhysicalData *p = PHYS(e);
	CVector normal = V3_FromCol(colpoint->normal);
	float speed;
	if(ENT(e)->bPedPhysics){
		speed = V3_Dot(V3_FromPhys(p->m_vecMoveSpeed), normal);
		if(speed < 0.0f){
			*impulse = -speed * p->m_fMass;
			MoveForce(e, V3_Scale(normal, *impulse));
			return true;
		}
	}else{
		CVector pointpos = V3_Sub(V3_FromCol(colpoint->point), V3_Pos(e));
		speed = V3_Dot(Speed(e, pointpos), normal);

		if(speed < 0.0f){
			float mass = MassAt(e, pointpos, normal);
			CVector f;
			*impulse = -(p->m_fElasticity + 1.0f) * speed * mass;
			f = V3_Scale(normal, *impulse);
			if(Entity_IsVehicle(ENT(e))){
				f.x *= 1.4f;
				f.y *= 1.4f;
				if(colpoint->normal.z < 0.7f)
					f.z *= 0.3f;
			}
			if(!p->bInfiniteMass){
				MoveForce(e, f);
				if(!Entity_IsVehicle(ENT(e)) || !World_bNoMoreCollisionTorque)
					TurnForce(e, f, pointpos);
			}
			return true;
		}
	}

	return false;
}

bool
Physical_ApplyCollisionAltImpl(CEntity *e, CEntity *B, CColPoint *colpoint, float *impulse, CVector *moveSpeed, CVector *turnSpeed)
{
	CPhysicalData *p = PHYS(e);
	CVector normal = V3_FromCol(colpoint->normal);
	CVector point = V3_FromCol(colpoint->point);
	float normalSpeed;
	CVector speed;
	CVector vImpulse;
	CVector surfaceSpeed = KinematicCollisionSurfaceSpeed(B, point); // rouz edit (ChatGPT)
	CVector relativeMoveSpeed;

	// Resolve carrier obstacles using relative motion even when the vehicle is stuck or shifted
	if (rouz.glue_on_vehs && Entity_IsPed(ENT(e)) && Entity_IsVehicle(ENT(B)) && VEH(B)->m_vehType != VEHICLE_TYPE_BOAT) {
		CPedData *ped = PED(e);
		if ((ped->bIsStanding || ped->bWasStanding) && (CEntity*)ped->m_pCurrentPhysSurface == B)
			surfaceSpeed = Speed(B, V3_Sub(point, V3_Pos(B)));
	}
	relativeMoveSpeed = V3_Sub(V3_FromPhys(p->m_vecMoveSpeed), surfaceSpeed); // rouz edit (ChatGPT)

	if(ENT(e)->m_modelIndex == MI_BEACHBALL && B != (CEntity*)FindPlayerPed())
		((CObjectStruct*)e)->object.m_nBeachballBounces = 0;

	if(ENT(e)->bPedPhysics){
		normalSpeed = V3_Dot(relativeMoveSpeed, normal); // rouz edit (ChatGPT)
		if(normalSpeed < 0.0f){
			*impulse = -normalSpeed * p->m_fMass;
			MoveForce(e, V3_Scale(normal, *impulse));
			return true;
		}
	}else{
		CVector pointpos = V3_Sub(point, V3_Pos(e));
		speed = V3_Sub(Speed(e, pointpos), surfaceSpeed); // rouz edit (ChatGPT)
		normalSpeed = V3_Dot(speed, normal);
		if(normalSpeed < 0.0f){
			int16 elasticityType = 0;
			float mass = MassAt(e, pointpos, normal);
			float minspeed = GRAVITY * (*Timer_GetTimeStep());
			bool isVehicle = Entity_IsVehicle(ENT(e));
			CVector com, turnimpulse;

			if(Entity_IsObject(ENT(e)))
				elasticityType = 1;
			else if(isVehicle && !p->bIsInWater){
				uint8 status = ENT(e)->m_status;
				if(VEH(e)->m_vehType == VEHICLE_TYPE_BIKE && (status == STATUS_ABANDONED || status == STATUS_WRECKED)){
					minspeed *= 1.3f;
					elasticityType = 3;
				}else if(VEH(e)->m_vehType == VEHICLE_TYPE_BOAT){
					minspeed *= 1.2f;
					elasticityType = 4;
				}else if(MAT(e)->uz < -0.3f){
					minspeed *= 1.1f;
					elasticityType = 2;
				}
			}

			// Delegate the impulse of the collision to the C implementation
			*impulse = Physical_CollisionImpulse(elasticityType, ENT(e)->bHasContacted, relativeMoveSpeed.x, relativeMoveSpeed.y, relativeMoveSpeed.z, minspeed, normalSpeed, mass,
				isVehicle && VEH(e)->m_vehType == VEHICLE_TYPE_BOAT && (colpoint->surfaceB == SURFACE_WOOD_SOLID || colpoint->normal.z < 0.5f), p->m_fElasticity);

			// ApplyMoveForce
			vImpulse = V3_Scale(normal, *impulse);
			if(isVehicle){
				if(!ENT(e)->bHasHitWall ||
				   !(V3_MagSqr(V3_FromPhys(p->m_vecMoveSpeed)) > 0.1 || !(Entity_IsBuilding(ENT(B)) || PHYS(B)->bInfiniteMass)))
					*moveSpeed = V3_Add(*moveSpeed, V3_Scale(V3_Scale(vImpulse, 1.2f), 1.0f/p->m_fMass));
				else
					*moveSpeed = V3_Add(*moveSpeed, V3_Scale(vImpulse, 1.0f/p->m_fMass));
				vImpulse = V3_Scale(vImpulse, 0.8f);
			}else
				*moveSpeed = V3_Add(*moveSpeed, V3_Scale(vImpulse, 1.0f/p->m_fMass));

			// ApplyTurnForce
			com = V3_Rotate(e, V3_FromPhys(p->m_vecCentreOfMass));
			turnimpulse = V3_Cross(V3_Sub(pointpos, com), vImpulse);
			*turnSpeed = V3_Add(*turnSpeed, V3_Scale(turnimpulse, 1.0f/p->m_fTurnMass));

			return true;
		}
	}
	return false;
}

// Direction of the sliding speed
static CVector
FrictionDir(CVector vOtherSpeed, float fOtherSpeed)
{
#ifdef FIX_BUGS // division by 0
	(void)fOtherSpeed;
	return V3_Normalised(vOtherSpeed);
#else
	return V3_Scale(vOtherSpeed, 1.0f/fOtherSpeed);
#endif
}

bool
Physical_ApplyFrictionPair(CEntity *A, CEntity *B, float adhesiveLimit, CColPoint *colpoint)
{
	CPhysicalData *pa = PHYS(A), *pb = PHYS(B);
	CVector normal = V3_FromCol(colpoint->normal);
	CVector point = V3_FromCol(colpoint->point);
	CVector speedA, speedB;
	float normalSpeedA, normalSpeedB;
	CVector vOtherSpeedA, vOtherSpeedB;
	float fOtherSpeedA, fOtherSpeedB;
	float speedSum;
	CVector frictionDir;
	float impulseA, impulseB;
	float impulseLimit;
	bool pedA = ENT(A)->bPedPhysics, pedB = ENT(B)->bPedPhysics;
	CVector pointposA = V3(0.0f, 0.0f, 0.0f), pointposB = V3(0.0f, 0.0f, 0.0f);
	float massA, massB;

	// A ped against a vehicle has no friction
	if(pedA && !pedB && Entity_IsVehicle(ENT(B)))
		return false;
	if(pedB && !pedA && Entity_IsVehicle(ENT(A)))
		return false;

	// Speed at the contact point, a ped moves as a whole
	if(pedA)
		speedA = V3_FromPhys(pa->m_vecMoveSpeed);
	else{
		pointposA = V3_Sub(point, V3_Pos(A));
		speedA = Speed(A, pointposA);
	}
	if(pedB)
		speedB = V3_FromPhys(pb->m_vecMoveSpeed);
	else{
		pointposB = V3_Sub(point, V3_Pos(B));
		speedB = Speed(B, pointposB);
	}

	normalSpeedA = V3_Dot(speedA, normal);
	normalSpeedB = V3_Dot(speedB, normal);
	vOtherSpeedA = V3_Sub(speedA, V3_Scale(normal, normalSpeedA));
	vOtherSpeedB = V3_Sub(speedB, V3_Scale(normal, normalSpeedB));

	fOtherSpeedA = V3_Mag(vOtherSpeedA);
	fOtherSpeedB = V3_Mag(vOtherSpeedB);

	frictionDir = FrictionDir(vOtherSpeedA, fOtherSpeedA);

	// Peds use their plain mass, other entities the mass felt at the contact point
	massA = pedA ? pa->m_fMass : MassAt(A, pointposA, frictionDir);
	massB = pedB ? pb->m_fMass : MassAt(B, pointposB, frictionDir);
	speedSum = (massB*fOtherSpeedB + massA*fOtherSpeedA)/(massB + massA);
	if(fOtherSpeedA > speedSum){
		impulseA = (speedSum - fOtherSpeedA) * massA;
		impulseB = (speedSum - fOtherSpeedB) * massB;
		impulseLimit = adhesiveLimit*(*Timer_GetTimeStep());
		if(impulseA < -impulseLimit) impulseA = -impulseLimit;
#ifndef FIX_BUGS
		// The original only clamped A when both are peds
		if(pedA && pedB){
			if(impulseA < -impulseLimit) impulseA = -impulseLimit; // duplicate
		}else
#endif
		if(impulseB > impulseLimit) impulseB = impulseLimit;
		FrictionMoveForce(A, V3_Scale(frictionDir, impulseA));
		if(!pedA)
			FrictionTurnForce(A, V3_Scale(frictionDir, impulseA), pointposA);
		FrictionMoveForce(B, V3_Scale(frictionDir, impulseB));
		if(!pedB)
			FrictionTurnForce(B, V3_Scale(frictionDir, impulseB), pointposB);
		return true;
	}
	return false;
}

bool
Physical_ApplyFrictionSurface(CEntity *e, float adhesiveLimit, CColPoint *colpoint, CEntity *surface)
{
	CPhysicalData *p = PHYS(e);
	CVector normal = V3_FromCol(colpoint->normal);
	CVector point = V3_FromCol(colpoint->point);
	CVector speed;
	CVector surfaceSpeed = KinematicCollisionSurfaceSpeed(surface, point); // rouz edit (ChatGPT)
	float normalSpeed;
	CVector vOtherSpeed;
	float fOtherSpeed;
	CVector frictionDir;
	float fImpulse;
	float impulseLimit;

	if(ENT(e)->bPedPhysics){
		speed = V3_Sub(V3_FromPhys(p->m_vecMoveSpeed), surfaceSpeed); // rouz edit (ChatGPT)
		normalSpeed = V3_Dot(speed, normal); // rouz edit (ChatGPT)
		vOtherSpeed = V3_Sub(speed, V3_Scale(normal, normalSpeed)); // rouz edit (ChatGPT)

		fOtherSpeed = V3_Mag(vOtherSpeed);
		if(fOtherSpeed > 0.0f){
			CVector vImpulse;
			frictionDir = FrictionDir(vOtherSpeed, fOtherSpeed);
			// not really impulse but speed
			// maybe use ApplyFrictionMoveForce instead?
			fImpulse = -fOtherSpeed;
			impulseLimit = adhesiveLimit*(*Timer_GetTimeStep()) / p->m_fMass;
			if(fImpulse < -impulseLimit) fImpulse = -impulseLimit;
			vImpulse = V3_Scale(frictionDir, fImpulse);
			p->m_vecMoveFriction.x += vImpulse.x;
			p->m_vecMoveFriction.y += vImpulse.y;
			return true;
		}
	}else{
		CVector pointpos = V3_Sub(point, V3_Pos(e));
		speed = V3_Sub(Speed(e, pointpos), surfaceSpeed); // rouz edit (ChatGPT)
		normalSpeed = V3_Dot(speed, normal);
		vOtherSpeed = V3_Sub(speed, V3_Scale(normal, normalSpeed));

		fOtherSpeed = V3_Mag(vOtherSpeed);
		if(fOtherSpeed > 0.0f){
			frictionDir = FrictionDir(vOtherSpeed, fOtherSpeed);
			fImpulse = -fOtherSpeed * p->m_fMass;
			impulseLimit = adhesiveLimit*(*Timer_GetTimeStep()) * 1.5;
			if(fImpulse < -impulseLimit) fImpulse = -impulseLimit;
			FrictionMoveForce(e, V3_Scale(frictionDir, fImpulse));
			FrictionTurnForce(e, V3_Scale(frictionDir, fImpulse), pointpos);

			// Sparks from sliding on a hard surface
			if(fOtherSpeed > 0.1f &&
			   colpoint->surfaceB != SURFACE_GRASS && colpoint->surfaceB != SURFACE_MUD_DRY &&
			   SurfaceTable_GetAdhesionGroup(colpoint->surfaceA) == ADHESIVE_HARD){ // rouz edit (ChatGPT)
				CVector v = V3_Scale(V3_Scale(frictionDir, fOtherSpeed), 0.25f);
				int i;
				for(i = 0; i < 4; i++)
					Particle_AddParticle(PARTICLE_SPARK_SMALL, &point, &v, NULL, 0.0f, 0, 0, 0, 0);
			}
			return true;
		}
	}
	return false;
}

bool Ped_IsPlayer(CEntity *ped); // In Ped.cpp, whose header C cannot include
void Ped_KillPedWithCar(CEntity *ped, CEntity *veh, float impulse);

// CPhysical::GetMassTweak: the mass felt at a point along a direction, scaled
static float
MassTweakAt(CEntity *e, CVector pos, CVector dir, float tweak)
{
	return 1.0f / (V3_MagSqr(V3_Cross(pos, dir))/(PHYS(e)->m_fTurnMass*tweak) +
	               1.0f/(PHYS(e)->m_fMass*tweak));
}

void
Physical_UnsetIsInSafePosition(CEntity *e)
{
	CPhysicalData *p = PHYS(e);
	// Step back along the current speeds
	p->m_vecMoveSpeed.x *= -1.0f; p->m_vecMoveSpeed.y *= -1.0f; p->m_vecMoveSpeed.z *= -1.0f;
	p->m_vecTurnSpeed.x *= -1.0f; p->m_vecTurnSpeed.y *= -1.0f; p->m_vecTurnSpeed.z *= -1.0f;
	Physical_ApplyTurnSpeed(PLACE(e), p, (*Timer_GetTimeStep()));
	Physical_ApplyMoveSpeed(PLACE(e), p, (*Timer_GetTimeStep()));
	p->m_vecMoveSpeed.x *= -1.0f; p->m_vecMoveSpeed.y *= -1.0f; p->m_vecMoveSpeed.z *= -1.0f;
	p->m_vecTurnSpeed.x *= -1.0f; p->m_vecTurnSpeed.y *= -1.0f; p->m_vecTurnSpeed.z *= -1.0f;
	ENT(e)->bIsInSafePosition = false;
}

// A static object knocked loose counts as property damage
static void
KnockLooseStatic(CEntity *B)
{
	ENT(B)->bIsStatic = false;
	World_Players[World_PlayerInFocus].m_nHavocLevel += 2;
	Stats_PropertyDestroyed += General_GetRandomNumberInRangeInt(30, 60);
}

// The speed after the collision of a body, from the common speed and the elasticities
static float
BounceSpeed(bool hasHitWall, float speed, float speedSum, float elasticityA, float elasticityB)
{
	if(hasHitWall)
		return speedSum;
	return speedSum - (speed - speedSum) * (elasticityA+elasticityB)/2.0f;
}

bool
Physical_ApplyCollisionPair(CEntity *A, CEntity *B, CColPoint *colpoint, float *impulseA, float *impulseB)
{
	CPhysicalData *pa = PHYS(A), *pb = PHYS(B);
	CEntityData *ea = ENT(A), *eb = ENT(B);
	CObjectState *Bobj = &((CObjectStruct*)B)->object;
	CVector normal = V3_FromCol(colpoint->normal);
	CVector point = V3_FromCol(colpoint->point);
	float eA, eB;
	float speedA, speedB;
	float massFactorA, massFactorB;

	bool foo = false;	// TODO: what does this mean?
	bool ispedcontactA = false;
	bool ispedcontactB = false;

	// Delegate the factor of the mass of A to the C implementation
	massFactorA = Physical_CollisionMassFactorA(eb->bPedPhysics, pa->bIsHeavy);
	if(eb->bPedPhysics){
		// Treat a remembered vehicle surface as carried contact while vehicle glue is active.
		bool bPedCarriedByA = Entity_IsPed(eb) && ((CEntity*)PED(B)->m_pCurrentPhysSurface == A || (Entity_IsVehicle(ea) && rouz.glue_on_vehs && PED(B)->m_pCurSurface == A));
		if(bPedCarriedByA)
			ispedcontactA = true;
	}

	// Delegate the factor of the mass of B to the C implementation
	massFactorB = Physical_CollisionMassFactorB(ea->bPedPhysics, Entity_IsPed(ea) && Ped_IsPlayer(A), Entity_IsVehicle(eb),
		eb->m_status == STATUS_ABANDONED || eb->m_status == STATUS_WRECKED, ea->bHasHitWall, pb->m_fMass, pb->bIsHeavy);
	if(ea->bPedPhysics){
		// Treat a remembered vehicle surface as carried contact while vehicle glue is active.
		bool bPedCarriedByB = Entity_IsPed(ea) && ((CEntity*)PED(A)->m_pCurrentPhysSurface == B || (Entity_IsVehicle(eb) && rouz.glue_on_vehs && PED(A)->m_pCurSurface == B));
		if(bPedCarriedByB)
			ispedcontactB = true;
	}

	if(pb->bInfiniteMass && !pb->m_phy_flagA08){
		ispedcontactB = false;
		foo = true;
	}

	if(Entity_GetIsStatic(eb) && !foo){
		if(ea->bPedPhysics){
			speedA = V3_Dot(V3_FromPhys(pa->m_vecMoveSpeed), normal);
			if(speedA < 0.0f){
				if(Entity_IsObject(eb)){
					*impulseA = -speedA * pa->m_fMass;
					*impulseB = *impulseA;
					if(*impulseA > Bobj->m_fUprootLimit){
						if(IsGlass(eb->m_modelIndex))
							Glass_WindowRespondsToCollision(B, *impulseA, V3_FromPhys(pa->m_vecMoveSpeed), point, false);
						else if(!pb->bInfiniteMass)
							KnockLooseStatic(B);
					}else{
						if(IsGlass(eb->m_modelIndex))
							Glass_WindowRespondsToSoftCollision(B, *impulseA);
						if(!pa->bInfiniteMass)
							MoveForce(A, V3_Scale(V3_Scale(normal, 1.0f + pa->m_fElasticity), *impulseA));
						return true;
					}
				}else if(!pb->bInfiniteMass)
					eb->bIsStatic = false;

				if(pb->bInfiniteMass){
					*impulseA = -speedA * pa->m_fMass;
					*impulseB = 0.0f;
					if(!pa->bInfiniteMass)
						MoveForce(A, V3_Scale(V3_Scale(normal, 1.0f + pa->m_fElasticity), *impulseA));
					return true;
				}
			}
		}else{
			CVector pointposA = V3_Sub(point, V3_Pos(A));
			speedA = V3_Dot(Speed(A, pointposA), normal);
			if(speedA < 0.0f){
				if(Entity_IsObject(eb)){
					if(ea->bHasHitWall)
						eA = -1.0f;
					else
						eA = -(1.0f + pa->m_fElasticity);
					*impulseA = eA * speedA * MassAt(A, pointposA, normal);
					*impulseB = *impulseA;

					if(Bobj->m_nCollisionDamageEffect && *impulseA > 20.0f){
						Object_ObjectDamage((CObject*)B, *impulseA);
						if(!eb->bUsesCollision){
							if(!pa->bInfiniteMass){
								MoveForce(A, V3_Scale(V3_Scale(normal, 0.2f), *impulseA));
								TurnForce(A, V3_Scale(V3_Scale(normal, 0.2f), *impulseA), pointposA);
							}
							return false;
						}
					}

					if((*impulseA > Bobj->m_fUprootLimit || ea->bIsStuck) &&
					   !pb->bInfiniteMass){
						int16 model;
						if(IsGlass(eb->m_modelIndex))
							Glass_WindowRespondsToCollision(B, *impulseA, V3_FromPhys(pa->m_vecMoveSpeed), point, false);
						else
							eb->bIsStatic = false;
						model = eb->m_modelIndex;
						if(model == MI_FIRE_HYDRANT && !Bobj->bHasBeenDamaged){
							CVector pos = V3_Sub(V3_Pos(B), V3(0.0f, 0.0f, 0.5f));
							ParticleObject_AddObjectAt(POBJECT_FIRE_HYDRANT, &pos, true);
							Bobj->bHasBeenDamaged = true;
						}else if((model == MI_PARKINGMETER || model == MI_PARKINGMETER2) && !Bobj->bHasBeenDamaged){
							Pickups_CreateSomeMoney(V3_Pos(A), General_GetRandomNumber()%100);
							Bobj->bHasBeenDamaged = true;
						}else if(Entity_IsObject(eb) && !IsExplosiveThingModel(model))
							Bobj->bHasBeenDamaged = true;
					}else{
						CVector f;
						if(IsGlass(eb->m_modelIndex))
							Glass_WindowRespondsToSoftCollision(B, *impulseA);
						f = V3_Scale(V3_FromCol(*ColPoint_GetNormal(colpoint)), *impulseA);
						if(Entity_IsVehicle(ea) && colpoint->normal.z < 0.7f)
							f.z *= 0.3f;
						if(!pa->bInfiniteMass){
							MoveForce(A, f);
							if(!Entity_IsVehicle(ea) || !World_bNoMoreCollisionTorque)
								TurnForce(A, f, pointposA);
						}
						return true;
					}
				}else if(!pb->bInfiniteMass)
					KnockLooseStatic(B);
			}
		}

		if(Entity_GetIsStatic(eb))
			return false;
		if(!pb->bInfiniteMass && !eb->bIsStaticWaitingForCollision)
			Physical_AddToMovingListImpl(B);
	}

	// B is not static

	if(ea->bPedPhysics && eb->bPedPhysics){
		bool affectB = false;
		float mA = pa->m_fMass;
		float mB = pb->m_fMass;
		float speedSum;

		// negative if A is moving towards B
		speedA = V3_Dot(V3_FromPhys(pa->m_vecMoveSpeed), normal);
		// positive if B is moving towards A
		speedB = V3_Dot(V3_FromPhys(pb->m_vecMoveSpeed), normal);

		if(PED(A)->m_nPedState == PED_FOLLOW_PATH){
			affectB = true;
			speedSum = (2.0f*mA*speedA + mB*speedB)/(2.0f*mA + mB);
		}else{
			// Delegate the limit to the C implementation
			speedSum = General_MaxFloat(speedB, 0.0f);
		}

		if(speedA < speedSum){
			eA = BounceSpeed(ea->bHasHitWall, speedA, speedSum, pa->m_fElasticity, pb->m_fElasticity);
			*impulseA = (eA-speedA) * mA;
			if(!pa->bInfiniteMass)
				MoveForce(A, V3_Scale(normal, *impulseA));
			if(affectB && speedB < speedSum){
				eB = BounceSpeed(eb->bHasHitWall, speedB, speedSum, pa->m_fElasticity, pb->m_fElasticity);
				*impulseB = -(eB-speedB) * mB;
				if(!pb->bInfiniteMass)
					MoveForce(B, V3_Scale(normal, -*impulseB));
			}
			return true;
		}
	}else if(ea->bPedPhysics){
		CVector pointposB = V3_Sub(point, V3_Pos(B));
		float mA, mB, speedSum;
		speedA = V3_Dot(V3_FromPhys(pa->m_vecMoveSpeed), normal);
		speedB = V3_Dot(Speed(B, pointposB), normal);

		mA = pa->m_fMass*massFactorA;
		mB = MassTweakAt(B, pointposB, normal, massFactorB);
		if(foo)
			speedSum = speedB;
		else
			speedSum = (mB*speedB + mA*speedA)/(mA + mB);
		if(speedA < speedSum){
			CVector fA, fB;
			eA = BounceSpeed(ea->bHasHitWall, speedA, speedSum, pa->m_fElasticity, pb->m_fElasticity);
			eB = BounceSpeed(eb->bHasHitWall, speedB, speedSum, pa->m_fElasticity, pb->m_fElasticity);
			*impulseA = (eA - speedA) * mA;
			*impulseB = -(eB - speedB) * mB;
			fA = V3_Scale(normal, *impulseA/massFactorA);
			fB = V3_Scale(normal, -*impulseB/massFactorB);
			// Suppress carrier self-collision impulses while the anchor carries the ped.
			if(ispedcontactB){
				*impulseA = 0.0f;
				*impulseB = 0.0f;
				fA = V3(0.0f, 0.0f, 0.0f);
				fB = V3(0.0f, 0.0f, 0.0f);
			}
			if(!pa->bInfiniteMass){
				if(fA.z < 0.0f) fA.z = 0.0f;
				MoveForce(A, fA);
			}
			if(!pb->bInfiniteMass && !ispedcontactB){
				MoveForce(B, fB);
				TurnForce(B, fB, pointposB);
			}
			return true;
		}
	}else if(eb->bPedPhysics){
		CVector pointposA = V3_Sub(point, V3_Pos(A));
		float mA, mB, speedSum;
		speedA = V3_Dot(Speed(A, pointposA), normal);
		speedB = V3_Dot(V3_FromPhys(pb->m_vecMoveSpeed), normal);

		mA = MassTweakAt(A, pointposA, normal, massFactorA);
		mB = pb->m_fMass*massFactorB;
		speedSum = (mB*speedB + mA*speedA)/(mA + mB);
		if(speedA < speedSum){
			CVector fA, fB;
			eA = BounceSpeed(ea->bHasHitWall, speedA, speedSum, pa->m_fElasticity, pb->m_fElasticity);
			eB = BounceSpeed(eb->bHasHitWall, speedB, speedSum, pa->m_fElasticity, pb->m_fElasticity);
			*impulseA = (eA - speedA) * mA;
			*impulseB = -(eB - speedB) * mB;
			fA = V3_Scale(normal, *impulseA/massFactorA);
			fB = V3_Scale(normal, -*impulseB/massFactorB);
			// Suppress carrier self-collision impulses while the anchor carries the ped.
			if(ispedcontactA){
				*impulseA = 0.0f;
				*impulseB = 0.0f;
				fA = V3(0.0f, 0.0f, 0.0f);
				fB = V3(0.0f, 0.0f, 0.0f);
			}
			if(!pa->bInfiniteMass && !ispedcontactA){
				if(fA.z < 0.0f) fA.z = 0.0f;
				MoveForce(A, fA);
				TurnForce(A, fA, pointposA);
			}
			if(!pb->bInfiniteMass){
				if(fB.z < 0.0f){
					fB.z = 0.0f;
					if(Abs(speedA) < 0.01f)
						fB = V3_Scale(fB, 0.5f);
				}
				MoveForce(B, fB);
			}
			return true;
		}
	}else{
		CVector pointposA = V3_Sub(point, V3_Pos(A));
		CVector pointposB = V3_Sub(point, V3_Pos(B));
		float mA, mB, speedSum;
		speedA = V3_Dot(Speed(A, pointposA), normal);
		speedB = V3_Dot(Speed(B, pointposB), normal);
		mA = MassTweakAt(A, pointposA, normal, massFactorA);
		mB = MassTweakAt(B, pointposB, normal, massFactorB);
		speedSum = (mB*speedB + mA*speedA)/(mA + mB);
		if(speedA < speedSum){
			CVector fA, fB;
			eA = BounceSpeed(ea->bHasHitWall, speedA, speedSum, pa->m_fElasticity, pb->m_fElasticity);
			eB = BounceSpeed(eb->bHasHitWall, speedB, speedSum, pa->m_fElasticity, pb->m_fElasticity);
			*impulseA = (eA - speedA) * mA;
			*impulseB = -(eB - speedB) * mB;
			fA = V3_Scale(normal, *impulseA/massFactorA);
			fB = V3_Scale(normal, -*impulseB/massFactorB);
			if(Entity_IsVehicle(ea) && !ea->bHasHitWall){
				fA.x *= 1.4f;
				fA.y *= 1.4f;
				if(colpoint->normal.z < 0.7f)
					fA.z *= 0.3f;
				if(ea->m_status == STATUS_PLAYER)
					pointposA = V3_Scale(pointposA, 0.8f);
				if(World_bNoMoreCollisionTorque){
					FrictionMoveForce(A, V3_Scale(fA, -0.3f));
					FrictionTurnForce(A, V3_Scale(fA, -0.3f), pointposA);
				}
			}
			if(Entity_IsVehicle(eb) && !eb->bHasHitWall){
				fB.x *= 1.4f;
				fB.y *= 1.4f;
				if(-colpoint->normal.z < 0.7f)
					fB.z *= 0.3f;
				if(eb->m_status == STATUS_PLAYER)
					pointposB = V3_Scale(pointposB, 0.8f);
				if(World_bNoMoreCollisionTorque){
#ifdef FIX_BUGS
					FrictionMoveForce(B, V3_Scale(fB, -0.3f));
					FrictionTurnForce(B, V3_Scale(fB, -0.3f), pointposB);
#else
					FrictionMoveForce(A, V3_Scale(fB, -0.3f));
					FrictionTurnForce(A, V3_Scale(fB, -0.3f), pointposB);
#endif
				}
			}
			if(!pa->bInfiniteMass){
				MoveForce(A, fA);
				TurnForce(A, fA, pointposA);
			}
			if(!pb->bInfiniteMass){
				if(eb->bIsInSafePosition)
					Physical_UnsetIsInSafePosition(B);
				MoveForce(B, fB);
				TurnForce(B, fB, pointposB);
			}
			return true;
		}
	}
	return false;
}

// CMatrix * CVector: the matrix applied to a point
static CVector
MatTimesPoint(const CMatrix *m, CVector v)
{
	VectorMath3 in = { v.x, v.y, v.z };
	VectorMath3 r = VectorMath_MatrixTimesVector((const float (*)[4])m->f, in);
	return V3(r.x, r.y, r.z);
}

// The corner of the bounding box of the entity at its maximum, in world space
static CVector
WorldBoxSize(CEntity *e)
{
	CVector size = V3_FromCol(Box_GetSize(&((CColModel*)ModelRegistry_Collision(ModelRegistry_Get(ENT(e)->m_modelIndex)))->boundingBox)); // rouz edit (ChatGPT)
	return MatTimesPoint(MAT(e), size);
}

// Whether the box of the entity is under the other entity, in which case the two don't shift each other
static bool
BoxIsBelow(CEntity *e, CEntity *other)
{
	CMatrix inv;
	CVector size = WorldBoxSize(e);
	MatrixMath_Invert(inv.f, (const float (*)[4])MAT(other)->f);
	return size.z < MAT(other)->pz || MatTimesPoint(&inv, size).z < 0.0f;
}

static void
Translate(CEntity *e, CVector v)
{
	CMatrix *m = MAT(e);
	m->px += v.x;
	m->py += v.y;
	m->pz += v.z;
}

bool
Physical_ProcessShiftSectorListImpl(CEntity *A, CPtrList *lists)
{
	int i, j;
	CPtrList *list;
	CPtrNode *node;
	CEntity *B;
	CObjectState *Bobj;
	bool canshift;
	float center[3];
	float radius;
	CEntityData *ea = ENT(A);
	const CMatrix *ma = MAT(A);

	int numCollisions;
	int mostColliding;
	CColPoint colpoints[MAX_COLLISION_POINTS];
	CVector shift = V3(0.0f, 0.0f, 0.0f);
	bool doShift = false;
	CEntity *boat = NULL;

	bool skipShift;

	Entity_GetBoundCentre(PLACE(A), ea, center);
	radius = Entity_GetBoundRadius(ea);
	for(i = 0; i <= ENTITYLIST_PEDS_OVERLAP; i++){
		list = &lists[i];
		for(node = list->first; node; node = node->next){
			CEntityData *eb;
			float shiftFactor;
			B = (CEntity*)node->item;
			eb = ENT(B);
			Bobj = &((CObjectStruct*)B)->object;
			skipShift = false;

			if(Entity_IsBuilding(eb) ||
			   Entity_IsObject(eb) && PHYS(B)->bInfiniteMass ||
			   Entity_IsPed(ea) && Entity_IsObject(eb) && Entity_GetIsStatic(eb) && !Bobj->bHasBeenDamaged)
				canshift = true;
			else
				canshift = false;

			if(B == A ||
			   eb->m_scanCode == World_ms_nCurrentScanCode ||
			   !eb->bUsesCollision ||
			   (ea->bHasHitWall && !canshift) ||
			   !Entity_GetIsTouching(PLACE(B), eb, center[0], center[1], center[2], radius))
				continue;

			// This could perhaps be done a bit nicer

			if(Entity_IsBuilding(eb))
				skipShift = false;
			else if(IsLightWithoutShift(ea->m_modelIndex) &&
			  (Entity_IsVehicle(eb) || Entity_IsPed(eb)) &&
			  ma->uz < 0.66f)
				skipShift = true;
			else if((Entity_IsVehicle(ea) || Entity_IsPed(ea)) &&
			  MAT(B)->uz < 0.66f &&
			  IsLightWithoutShift(eb->m_modelIndex))
				skipShift = true;
			else if(Entity_IsObject(ea) && Entity_IsVehicle(eb)){
				CObjectState *Aobj = &((CObjectStruct*)A)->object;
				if(Aobj->ObjectCreatedBy != TEMP_OBJECT &&
				   !Aobj->bHasBeenDamaged &&
				   Entity_GetIsStatic(ea)){
					if(Aobj->m_pCollidingEntity == B)
						Aobj->m_pCollidingEntity = NULL;
				}else if(Aobj->m_pCollidingEntity != B){
					if(BoxIsBelow(A, B)){
						skipShift = true;
						Aobj->m_pCollidingEntity = B;
					}
				} else
					skipShift = true;
			}else if(Entity_IsObject(eb) && Entity_IsVehicle(ea)){
				if(Bobj->ObjectCreatedBy != TEMP_OBJECT &&
				   !Bobj->bHasBeenDamaged &&
				   Entity_GetIsStatic(eb)){
					if(Bobj->m_pCollidingEntity == A)
						Bobj->m_pCollidingEntity = NULL;
				}else if(Bobj->m_pCollidingEntity != A){
					if(BoxIsBelow(B, A))
						skipShift = true;
				} else
					skipShift = true;
			}else if(IsBodyPart(ea->m_modelIndex) && Entity_IsPed(eb))
				skipShift = true;
			else if(Entity_IsPed(ea) && IsBodyPart(eb->m_modelIndex))
				skipShift = true;
			else if(Entity_IsPed(ea) && PED(A)->m_pCollidingEntity == B ||
			        Entity_IsPed(eb) && PED(B)->m_pCollidingEntity == A)
				skipShift = true;
			else if(ea->m_modelIndex == MI_RCBANDIT && Entity_IsVehicle(eb) ||
			        eb->m_modelIndex == MI_RCBANDIT && (Entity_IsPed(ea) || Entity_IsVehicle(ea)))
				skipShift = true;

			if(skipShift)
				continue;

			eb->m_scanCode = World_ms_nCurrentScanCode;
			numCollisions = Physical_ProcessEntityCollisionDispatch(A, B, colpoints);
			if(numCollisions <= 0)
				continue;

			mostColliding = 0;
			for(j = 1; j < numCollisions; j++)
				if (ColPoint_GetDepth(&colpoints[j]) > ColPoint_GetDepth(&colpoints[mostColliding]))
					mostColliding = j;

			// Delegate the factor of the shift to the C implementation
			shiftFactor = Physical_ShiftFactor(World_bSecondShift, false);
			for(j = 0; j < numCollisions; j++){
				CVector s = V3_Scale(V3_Scale(V3_FromCol(*ColPoint_GetNormal(&colpoints[j])), ColPoint_GetDepth(&colpoints[j])), shiftFactor);
				shift = V3_Add(shift, V3(s.x / numCollisions, s.y / numCollisions, s.z / numCollisions));
			}

			if(Entity_IsVehicle(ea) && Entity_IsVehicle(eb)){
				CVector dir = V3_Normalised(V3_Sub(V3_Pos(A), V3_Pos(B)));
				if(dir.z < 0.0f && dir.z < ma->fz && dir.z < ma->rz)
					dir.z = General_MinFloat(0.0f, General_MinFloat(ma->fz, ma->rz));
				shift = V3_Add(shift, V3_Scale(V3_Scale(dir, ColPoint_GetDepth(&colpoints[mostColliding])), 0.5f));
			}else if(Entity_IsPed(ea) && Entity_IsVehicle(eb) && VEH(B)->m_vehType == VEHICLE_TYPE_BOAT){
				CVector dir = V3_FromCol(*ColPoint_GetNormal(&colpoints[mostColliding]));
				float f = General_MinFloat(Abs(dir.z), 0.9f);
				CVector s;
				dir.z = 0.0f;
				dir = V3_Normalised(dir);
				s = V3_Scale(dir, ColPoint_GetDepth(&colpoints[mostColliding]));
				shift = V3_Add(shift, V3(s.x / (1.0f - f), s.y / (1.0f - f), s.z / (1.0f - f)));
				boat = B;
			}else if(Entity_IsPed(eb) && Entity_IsVehicle(ea) && VEH(A)->m_vehType == VEHICLE_TYPE_BOAT){
				CVector dir = V3_Scale(V3_FromCol(*ColPoint_GetNormal(&colpoints[mostColliding])), -1.0f);
				float f = General_MinFloat(Abs(dir.z), 0.9f);
				CVector s;
				dir.z = 0.0f;
				dir = V3_Normalised(dir);
				s = V3_Scale(dir, ColPoint_GetDepth(&colpoints[mostColliding]));
				Translate(B, V3(s.x / (1.0f - f), s.y / (1.0f - f), s.z / (1.0f - f)));
				// BUG? how can that ever happen? A is a Ped
				if(Entity_IsVehicle(eb))
					Physical_ProcessEntityCollisionDispatch(B, A, colpoints);
			}else{
				// Delegate the factor of the shift to the C implementation
				shift = V3_Add(shift, V3_Scale(V3_Scale(V3_FromCol(*ColPoint_GetNormal(&colpoints[mostColliding])), ColPoint_GetDepth(&colpoints[mostColliding])), Physical_ShiftFactor(World_bSecondShift, true)));
			}

			doShift = true;
		}
	}

	if(!doShift)
		return false;
	Translate(A, shift);
	if(boat)
		Physical_ProcessEntityCollisionDispatch(A, boat, colpoints);
	return true;
}

// Apply every collision point between A and B, with friction unless both already had contact forces
static void
CollideWithPoints(CEntity *A, CEntity *B, CColPoint *colPoints, int numCollisions, float *impulseA, float *impulseB, bool friction, float *maxImpulseA, float *maxImpulseB)
{
	int i;
	for(i = 0; i < numCollisions; i++){
		CVector normal, turnDiff, moveDiff;
		float turnSpeedDiff, moveSpeedDiff;
		if(!Physical_ApplyCollisionPair(A, B, &colPoints[i], impulseA, impulseB))
			continue;

		// Keep the largest impulses
		if(maxImpulseA && *impulseA > *maxImpulseA) *maxImpulseA = *impulseA;
		if(maxImpulseB && *impulseB > *maxImpulseB) *maxImpulseB = *impulseB;

		normal = V3_FromCol(colPoints[i].normal);
		if(*impulseA > PHYS(A)->m_fDamageImpulse)
			Physical_SetDamagedPieceRecordImpl(A, colPoints[i].pieceA, *impulseA, B, normal.x, normal.y, normal.z);

		if(*impulseB > PHYS(B)->m_fDamageImpulse)
			Physical_SetDamagedPieceRecordImpl(B, colPoints[i].pieceB, *impulseB, A, normal.x, normal.y, normal.z);

		turnDiff = V3_Sub(V3_FromPhys(PHYS(B)->m_vecTurnSpeed), V3_FromPhys(PHYS(A)->m_vecTurnSpeed));
		moveDiff = V3_Sub(V3_FromPhys(PHYS(B)->m_vecMoveSpeed), V3_FromPhys(PHYS(A)->m_vecMoveSpeed));
		turnSpeedDiff = V3_MagSqr(turnDiff);
		moveSpeedDiff = V3_MagSqr(moveDiff);

		DMAudio_ReportCollision(A, B, colPoints[i].surfaceA, colPoints[i].surfaceB, *impulseA, Physical_AudioSpeedDiff(turnSpeedDiff, moveSpeedDiff));

		if(friction && Physical_ApplyFrictionPair(A, B, SurfaceTable_GetAdhesiveLimit(&colPoints[i])/numCollisions, &colPoints[i])){ // rouz edit (ChatGPT)
			ENT(A)->bHasContacted = true;
			ENT(B)->bHasContacted = true;
		}
	}
}

// Collide with the friction of one entity cleared, restoring it if no contact came out of it
static void
CollideClearingFriction(CEntity *A, CEntity *B, CEntity *cleared, CColPoint *colPoints, int numCollisions, float *impulseA, float *impulseB, float *maxImpulseA, float *maxImpulseB)
{
	CPhysicalData *p = PHYS(cleared);
	PhysicalVec zero = { 0.0f, 0.0f, 0.0f };
	PhysicalVec savedMoveFriction = p->m_vecMoveFriction;
	PhysicalVec savedTurnFriction = p->m_vecTurnFriction;
	p->m_vecMoveFriction = zero;
	p->m_vecTurnFriction = zero;
	ENT(cleared)->bHasContacted = false;

	CollideWithPoints(A, B, colPoints, numCollisions, impulseA, impulseB, true, maxImpulseA, maxImpulseB);

	if(!ENT(cleared)->bHasContacted){
		ENT(cleared)->bHasContacted = true;
		p->m_vecMoveFriction = savedMoveFriction;
		p->m_vecTurnFriction = savedTurnFriction;
	}
}

bool
Physical_ProcessCollisionSectorListSimpleCarImpl(CEntity *A, CPtrList *lists)
{
	static CColPoint aColPoints[MAX_COLLISION_POINTS];
	float radius;
	float center[3];
	int listtype;
	CEntity *B = NULL;
	int numCollisions = 0;
	float impulseA = -1.0f;
	float impulseB = -1.0f;
	bool found = false;

	if(!ENT(A)->bUsesCollision)
		return false;

	radius = Entity_GetBoundRadius(ENT(A));
	Entity_GetBoundCentre(PLACE(A), ENT(A), center);

	for(listtype = 3; listtype >= 0 && !found; listtype--){
		// Go through vehicles and objects
		CPtrList *list = NULL;
		CPtrNode *listnode;
		switch(listtype){
		case 0:	list = &lists[ENTITYLIST_VEHICLES]; break;
		case 1:	list = &lists[ENTITYLIST_VEHICLES_OVERLAP]; break;
		case 2:	list = &lists[ENTITYLIST_OBJECTS]; break;
		case 3:	list = &lists[ENTITYLIST_OBJECTS_OVERLAP]; break;
		}

		// Find first collision in list
		for(listnode = list->first; listnode; listnode = listnode->next){
			CEntityData *eb;
			B = (CEntity*)listnode->item;
			eb = ENT(B);
			if(B != A &&
			   !(Entity_IsObject(eb) && ((CObjectStruct*)B)->object.bIsStreetLight && MAT(B)->uz < 0.66f) &&
			   eb->m_scanCode != World_ms_nCurrentScanCode &&
			   eb->bUsesCollision &&
			   Entity_GetIsTouching(PLACE(B), eb, center[0], center[1], center[2], radius)){
				eb->m_scanCode = World_ms_nCurrentScanCode;
				numCollisions = Physical_ProcessEntityCollisionDispatch(A, B, aColPoints);
				if(numCollisions > 0){
					found = true;
					break;
				}
			}
		}
	}
	// no collision
	if(!found)
		return false;

	if(ENT(A)->bHasContacted && ENT(B)->bHasContacted)
		CollideWithPoints(A, B, aColPoints, numCollisions, &impulseA, &impulseB, false, NULL, NULL);
	else if(ENT(A)->bHasContacted)
		CollideClearingFriction(A, B, A, aColPoints, numCollisions, &impulseA, &impulseB, NULL, NULL);
	else if(ENT(B)->bHasContacted)
		CollideClearingFriction(A, B, B, aColPoints, numCollisions, &impulseA, &impulseB, NULL, NULL);
	else
		CollideWithPoints(A, B, aColPoints, numCollisions, &impulseA, &impulseB, true, NULL, NULL);

	if(ENT(B)->m_status == STATUS_SIMPLE){
		ENT(B)->m_status = STATUS_PHYSICS;
		if(Entity_IsVehicle(ENT(B)))
			CarCtrl_SwitchVehicleToRealPhysics((CVehicle*)B);
	}

	return true;
}

// Report a collision of A against something that doesn't move to the audio
static void
ReportStaticCollision(CEntity *A, CEntity *B, CColPoint *colpoint, float impulse)
{
	float turnSpeedDiff = V3_MagSqr(V3_FromPhys(PHYS(A)->m_vecTurnSpeed));
	float moveSpeedDiff = V3_MagSqr(V3_FromPhys(PHYS(A)->m_vecMoveSpeed));
	DMAudio_ReportCollision(A, B, colpoint->surfaceA, colpoint->surfaceB, impulse, Physical_AudioSpeedDiff(turnSpeedDiff, moveSpeedDiff));
}

static void
RecordDamageA(CEntity *A, CEntity *B, CColPoint *colpoint, float impulseA)
{
	Physical_SetDamagedPieceRecordImpl(A, colpoint->pieceA, impulseA, B, colpoint->normal.x, colpoint->normal.y, colpoint->normal.z);
}

bool
Physical_ProcessCollisionSectorListImpl(CEntity *A, CPtrList *lists)
{
	static CColPoint aColPoints[MAX_COLLISION_POINTS];
	float radius;
	float center[3];
	CPtrList *list;
	CEntity *B;
	CObjectState *Aobj, *Bobj;
	CPedData *Aped, *Bped;
	CEntityData *ea = ENT(A);
	CPhysicalData *pa = PHYS(A);
	int numCollisions;
	int numResponses;
	int i, j;
	bool skipCollision, altcollision;
	bool ret = false;
	float impulseA = -1.0f;
	float impulseB = -1.0f;

	Aobj = &((CObjectStruct*)A)->object;
	Aped = Entity_IsPed(ea) ? PED(A) : NULL; // rouz edit (Claude)

	radius = Entity_GetBoundRadius(ea);
	Entity_GetBoundCentre(PLACE(A), ea, center);

	for(j = 0; j <= ENTITYLIST_PEDS_OVERLAP; j++){
		CPtrNode *listnode;
		list = &lists[j];

		for(listnode = list->first; listnode; listnode = listnode->next){
			CEntityData *eb;
			CPhysicalData *pb;
			B = (CEntity*)listnode->item;
			eb = ENT(B);
			pb = PHYS(B);
			Bobj = &((CObjectStruct*)B)->object;
			Bped = Entity_IsPed(eb) ? PED(B) : NULL; // rouz edit (Claude)

			if(!eb->bUsesCollision ||
			   eb->m_scanCode == World_ms_nCurrentScanCode ||
			   B == A)
				continue;
			if(!Entity_GetIsTouching(PLACE(B), eb, center[0], center[1], center[2], radius)){
				if(Entity_IsObject(ea) && Aobj->m_pCollidingEntity == B)
					Aobj->m_pCollidingEntity = NULL;
				else if(Entity_IsObject(eb) && Bobj->m_pCollidingEntity == A)
					Bobj->m_pCollidingEntity = NULL;
				else if(Entity_IsPed(ea) && Aped->m_pCollidingEntity == B)
					Aped->m_pCollidingEntity = NULL;
				else if(Entity_IsPed(eb) && Bped->m_pCollidingEntity == A)
					Bped->m_pCollidingEntity = NULL;
				continue;
			}

			pa->bSkipLineCol = false;
			skipCollision = false;
			altcollision = false;

			if(Entity_IsBuilding(eb))
				skipCollision = false;
			else if(Entity_IsObject(ea) && Aobj->bIsStreetLight &&
			  (Entity_IsVehicle(eb) || Entity_IsPed(eb)) &&
			  MAT(A)->uz < 0.66f){
				skipCollision = true;
				pa->bSkipLineCol = true;
				Aobj->m_pCollidingEntity = B;
			}else if(Entity_IsObject(eb) && Bobj->bIsStreetLight &&
			  (Entity_IsVehicle(ea) || Entity_IsPed(ea)) &&
			  MAT(B)->uz < 0.66f){
				skipCollision = true;
				pa->bSkipLineCol = true;
				Bobj->m_pCollidingEntity = A;
			}else if(Entity_IsObject(ea) && Entity_IsVehicle(eb)){
				if(ea->m_modelIndex == MI_CAR_BUMPER)
					skipCollision = true;
				else if(Aobj->ObjectCreatedBy == TEMP_OBJECT ||
				   Aobj->bHasBeenDamaged ||
				   !Entity_GetIsStatic(ea)){
					if(Aobj->m_pCollidingEntity == B)
						skipCollision = true;
					else if(Aobj->m_nCollisionDamageEffect < DAMAGE_EFFECT_SMASH_COMPLETELY){
						if(BoxIsBelow(A, B)){
							skipCollision = true;
							Aobj->m_pCollidingEntity = B;
						}
					}
				}
			}else if(Entity_IsObject(eb) && Entity_IsVehicle(ea)){
				if(eb->m_modelIndex == MI_CAR_BUMPER)
					skipCollision = true;
				else if(Bobj->ObjectCreatedBy == TEMP_OBJECT ||
				   Bobj->bHasBeenDamaged ||
				   !Entity_GetIsStatic(eb)){
					if(Bobj->m_pCollidingEntity == A)
						skipCollision = true;
					else if(Bobj->m_nCollisionDamageEffect < DAMAGE_EFFECT_SMASH_COMPLETELY){
						if(BoxIsBelow(B, A))
							skipCollision = true;
					}
				}
			}else if(ea->m_modelIndex == MI_GRENADE && Entity_IsPed(eb) &&
			  MAT(A)->pz < MAT(B)->pz){
				skipCollision = true;
			}else if(eb->m_modelIndex == MI_GRENADE && Entity_IsPed(ea) &&
			  MAT(B)->pz < MAT(A)->pz){
				skipCollision = true;
				pa->bSkipLineCol = true;
			}else if(Entity_IsPed(ea) && Aped->m_pCollidingEntity == B){
				skipCollision = true;
				if(!Aped->bKnockedUpIntoAir || Aped->bKnockedOffBike)
					pa->bSkipLineCol = true;
			}else if(Entity_IsPed(eb) && Bped->m_pCollidingEntity == A){
				skipCollision = true;
				pa->bSkipLineCol = true;
			}else if(ea->m_modelIndex == MI_RCBANDIT && (Entity_IsPed(eb) || Entity_IsVehicle(eb)) ||
			         eb->m_modelIndex == MI_RCBANDIT && (Entity_IsPed(ea) || Entity_IsVehicle(ea))){
				skipCollision = true;
				pa->bSkipLineCol = true;
			}else if(Entity_IsPed(ea) && Entity_IsObject(eb) && Bobj->m_fUprootLimit > 0.0f)
				altcollision = true;


			if(!ea->bUsesCollision || skipCollision){
				eb->m_scanCode = World_ms_nCurrentScanCode;
				numCollisions = Physical_ProcessEntityCollisionDispatch(A, B, aColPoints);
				if(pa->bJustCheckCollision && numCollisions > 0)
					return true;
				if(numCollisions == 0 && A == (CEntity*)FindPlayerPed() && Aped->m_pCollidingEntity == B)
					Aped->m_pCollidingEntity = NULL;
			}else if(Entity_IsBuilding(eb) || eb->bIsStuck || pb->m_phy_flagA08 || altcollision){
				// This is the case where B doesn't move
				CVector moveSpeed, turnSpeed;
				float maxImpulseA;
				bool isVehicle = Entity_IsVehicle(ea);
				bool isBoat = isVehicle && VEH(A)->m_vehType == VEHICLE_TYPE_BOAT;

				eb->m_scanCode = World_ms_nCurrentScanCode;
				numCollisions = Physical_ProcessEntityCollisionDispatch(A, B, aColPoints);
				if(numCollisions <= 0)
					continue;

				moveSpeed = V3(0.0f, 0.0f, 0.0f);
				turnSpeed = V3(0.0f, 0.0f, 0.0f);
				maxImpulseA = 0.0f;
				numResponses = 0;
				if(ea->bHasContacted){
					for(i = 0; i < numCollisions; i++){
						if(!Physical_ApplyCollisionAltImpl(A, B, &aColPoints[i], &impulseA, &moveSpeed, &turnSpeed))
							continue;

						numResponses++;
						if(impulseA > maxImpulseA) maxImpulseA = impulseA;

						if(isVehicle){
							if(!(isBoat && aColPoints[i].surfaceB == SURFACE_WOOD_SOLID) &&
							   impulseA > pa->m_fDamageImpulse)
								RecordDamageA(A, B, &aColPoints[i], impulseA);

							if(SurfaceTable_GetAdhesionGroup(aColPoints[i].surfaceB) == ADHESIVE_SAND) // rouz edit (ChatGPT)
								aColPoints[i].surfaceB = SURFACE_SAND;

							if(MAT(A)->uz < -0.6f &&
							   General_AbsBothBelow(pa->m_vecMoveSpeed.x, pa->m_vecMoveSpeed.y, 0.05f))
								ReportStaticCollision(A, B, &aColPoints[i], 0.1f*impulseA);
							else
								ReportStaticCollision(A, B, &aColPoints[i], impulseA);

						}else{
							if(impulseA > pa->m_fDamageImpulse)
								RecordDamageA(A, B, &aColPoints[i], impulseA);

							ReportStaticCollision(A, B, &aColPoints[i], impulseA);
						}
					}
				}else{
					for(i = 0; i < numCollisions; i++){
						float adhesion;
						if(!Physical_ApplyCollisionAltImpl(A, B, &aColPoints[i], &impulseA, &moveSpeed, &turnSpeed))
							continue;

						numResponses++;
						if(impulseA > maxImpulseA) maxImpulseA = impulseA;
						adhesion = SurfaceTable_GetAdhesiveLimit(&(aColPoints[i])) / numCollisions; // rouz edit (ChatGPT)

						if(isVehicle){
							int group;
							if(isBoat && aColPoints[i].surfaceB == SURFACE_WOOD_SOLID)
								adhesion = 0.0f;
							else if(impulseA > pa->m_fDamageImpulse)
								RecordDamageA(A, B, &aColPoints[i], impulseA);

							if(SurfaceTable_GetAdhesionGroup(aColPoints[i].surfaceB) == ADHESIVE_SAND) // rouz edit (ChatGPT)
								aColPoints[i].surfaceB = SURFACE_SAND;

							// Delegate the impulse reported to the audio to the C implementation
							ReportStaticCollision(A, B, &aColPoints[i],
								Physical_ReportedImpulse(MAT(A)->uz, pa->m_vecMoveSpeed.x, pa->m_vecMoveSpeed.y, impulseA));

							// Delegate the adhesion of the vehicle to the C implementation
							group = SurfaceTable_GetAdhesionGroup(aColPoints[i].surfaceB);
							adhesion = Physical_VehicleAdhesion(adhesion, ea->m_modelIndex == MI_RCBANDIT, isBoat, aColPoints[i].normal.z,
								group == ADHESIVE_LOOSE || group == ADHESIVE_SAND,
								ea->m_status == STATUS_WRECKED, MAT(A)->uz, impulseA);
						}else{
							if(impulseA > pa->m_fDamageImpulse)
								RecordDamageA(A, B, &aColPoints[i], impulseA);

							ReportStaticCollision(A, B, &aColPoints[i], impulseA);
						}

						if(Physical_ApplyFrictionSurface(A, adhesion, &aColPoints[i], B)) // rouz edit (ChatGPT)
							ea->bHasContacted = true;
					}
				}

				if(numResponses){
					CVector m = V3(moveSpeed.x / numResponses, moveSpeed.y / numResponses, moveSpeed.z / numResponses);
					CVector tn = V3(turnSpeed.x / numResponses, turnSpeed.y / numResponses, turnSpeed.z / numResponses);
					pa->m_vecMoveSpeed.x += m.x; pa->m_vecMoveSpeed.y += m.y; pa->m_vecMoveSpeed.z += m.z;
					pa->m_vecTurnSpeed.x += tn.x; pa->m_vecTurnSpeed.y += tn.y; pa->m_vecTurnSpeed.z += tn.z;
					if(!World_bNoMoreCollisionTorque &&
					   ea->m_status == STATUS_PLAYER && isVehicle &&
					   General_AbsBothAbove(pa->m_vecMoveSpeed.x, pa->m_vecMoveSpeed.y, 0.2f) && !pa->bIsInWater){
						CVector tf = V3_Scale(turnSpeed, -0.3f);
						pa->m_vecMoveFriction.x += moveSpeed.x * -0.3f / numCollisions;
						pa->m_vecMoveFriction.y += moveSpeed.y * -0.3f / numCollisions;
						pa->m_vecTurnFriction.x += tf.x / numCollisions;
						pa->m_vecTurnFriction.y += tf.y / numCollisions;
						pa->m_vecTurnFriction.z += tf.z / numCollisions;
					}

					if(Entity_IsObject(eb) && Bobj->m_nCollisionDamageEffect && maxImpulseA > 20.0f)
						Object_ObjectDamage((CObject*)B, maxImpulseA);

					if(!World_bSecondShift)
						return true;
					ret = true;
				}
			}else{
				// B can move
				float maxImpulseA = 0.0f;
				float maxImpulseB = 0.0f;

				eb->m_scanCode = World_ms_nCurrentScanCode;
				numCollisions = Physical_ProcessEntityCollisionDispatch(A, B, aColPoints);
				if(numCollisions <= 0)
					continue;

				if(ea->bHasContacted && eb->bHasContacted)
					CollideWithPoints(A, B, aColPoints, numCollisions, &impulseA, &impulseB, false, &maxImpulseA, &maxImpulseB);
				else if(ea->bHasContacted)
					CollideClearingFriction(A, B, A, aColPoints, numCollisions, &impulseA, &impulseB, &maxImpulseA, &maxImpulseB);
				else if(eb->bHasContacted)
					CollideClearingFriction(A, B, B, aColPoints, numCollisions, &impulseA, &impulseB, &maxImpulseA, &maxImpulseB);
				else
					CollideWithPoints(A, B, aColPoints, numCollisions, &impulseA, &impulseB, true, &maxImpulseA, &maxImpulseB);

				if(Entity_IsPed(eb) && Entity_IsVehicle(ea) &&
				   (!Ped_IsPlayer(B) || eb->bHasHitWall && V3_MagSqr(V3_FromPhys(pa->m_vecMoveSpeed)) > SQR(0.05f)))
					Ped_KillPedWithCar(B, A, maxImpulseB);
				else if(eb->m_modelIndex == MI_TRAIN && Entity_IsPed(ea) &&
				  (!Ped_IsPlayer(A) || ea->bHasHitWall))
					Ped_KillPedWithCar(A, B, maxImpulseA*2.0f);
				else if(Entity_IsObject(eb) && eb->bUsesCollision && Entity_IsVehicle(ea)){
					// BUG? not impulseA?
					if(Bobj->m_nCollisionDamageEffect && maxImpulseB > 20.0f)
						Object_ObjectDamage((CObject*)B, maxImpulseB);
					else if(Bobj->m_nCollisionDamageEffect >= DAMAGE_EFFECT_SMASH_COMPLETELY){
						if(BoxIsBelow(B, A))
							Object_ObjectDamage((CObject*)B, 50.0f);
					}
				}else if(Entity_IsObject(ea) && ea->bUsesCollision && Entity_IsVehicle(eb)){
					if(Aobj->m_nCollisionDamageEffect && maxImpulseB > 20.0f)
						Object_ObjectDamage((CObject*)A, maxImpulseB);
#ifdef FIX_BUGS
					else if(Aobj->m_nCollisionDamageEffect >= DAMAGE_EFFECT_SMASH_COMPLETELY){
#else
					else if(Bobj->m_nCollisionDamageEffect >= DAMAGE_EFFECT_SMASH_COMPLETELY){
#endif
						if(BoxIsBelow(A, B))
							Object_ObjectDamage((CObject*)A, 50.0f);
					}
				}

				if(eb->m_status == STATUS_SIMPLE){
					eb->m_status = STATUS_PHYSICS;
					if(Entity_IsVehicle(eb))
						CarCtrl_SwitchVehicleToRealPhysics((CVehicle*)B);
				}

				if(!World_bSecondShift)
					return true;
				ret = true;
			}

		}
	}

	return ret;
}

// World_AdvanceCurrentScanCode, which C++ has as an inline
static void
AdvanceCurrentScanCode(void)
{
	if(++World_ms_nCurrentScanCode == 0){
		World_ClearScanCodes();
		World_ms_nCurrentScanCode = 1;
	}
}

// A detached copy of the entity matrix, as CMatrix's copy constructor makes
static CMatrix
SaveMatrix(CEntity *e)
{
	CMatrix m;
	memcpy(m.f, MAT(e)->f, sizeof(m.f));
	m.m_attachment = NULL;
	m.m_hasRwMatrix = false;
	return m;
}

static void
Reorthogonalise(CEntity *e)
{
	MatrixMath_Reorthogonalise(MAT(e)->f);
}

static void
ApplySpeeds(CEntity *e)
{
	Physical_ApplyMoveSpeed(PLACE(e), PHYS(e), (*Timer_GetTimeStep()));
	Physical_ApplyTurnSpeed(PLACE(e), PHYS(e), (*Timer_GetTimeStep()));
}

// Put the entity back to a saved matrix, and the peds it carries with it
static void
RestoreMatrix(CEntity *e, const CMatrix *saved)
{
	Entity_SetMatrix(e, saved);
	// Return carried peds with the vehicle when the move is rolled back.
	if(Entity_IsVehicle(ENT(e)))
		Physical_ResyncPedsCarriedByVehicle(e);
}

// The end of a step with no collision: the entity is free where it is
static void
SettleInSafePosition(CEntity *e)
{
	ENT(e)->bIsStuck = false;
	ENT(e)->bIsInSafePosition = true;
	Physical_RemoveAndAddImpl(e);
}

bool
Physical_CheckCollisionImpl(CEntity *e)
{
	CEntryInfoNode *node;

	ENT(e)->bCollisionProcessed = false;
	AdvanceCurrentScanCode();
	for(node = PHYS(e)->m_entryInfoList.first; node; node = node->next)
		if(Physical_ProcessCollisionSectorListImpl(e, node->sector->m_lists))
			return true;
	return false;
}

bool
Physical_CheckCollisionSimpleCarImpl(CEntity *e)
{
	CEntryInfoNode *node;

	ENT(e)->bCollisionProcessed = false;
	AdvanceCurrentScanCode();
	for(node = PHYS(e)->m_entryInfoList.first; node; node = node->next)
		if(Physical_ProcessCollisionSectorListSimpleCarImpl(e, node->sector->m_lists))
			return true;
	return false;
}

float PHYSICAL_SHIFT_SPEED_DAMP = 0.707f;

void
Physical_ProcessShiftImpl(CEntity *e)
{
	CEntityData *ent = ENT(e);
	CPhysicalData *p = PHYS(e);
	p->m_fDistanceTravelled = 0.0f;
	if(ent->m_status == STATUS_SIMPLE){
		SettleInSafePosition(e);
	}else{
		CEntity *surf = Entity_IsPed(ent) ? (CEntity*)PED(e)->m_pCurrentPhysSurface : NULL;
		CMatrix matrix;
		CEntryInfoNode *node;
		bool hasshifted = false;

		// Delegate the test for the damping of the speed to the C implementation
		if(Physical_ShiftIsDamped(ent->bHasHitWall, Entity_IsPed(ent), surf != NULL, surf && PHYS(surf)->bInfiniteMass, surf && PHYS(surf)->m_phy_flagA08, World_bSecondShift)){
			// Delegate the damping of the speeds to the C implementation
			float d = Physical_ShiftDamping(PHYSICAL_SHIFT_SPEED_DAMP, (*Timer_GetTimeStep()));
			p->m_vecMoveSpeed.x *= d; p->m_vecMoveSpeed.y *= d; p->m_vecMoveSpeed.z *= d;
			d = Physical_ShiftDamping(PHYSICAL_SHIFT_SPEED_DAMP, (*Timer_GetTimeStep()));
			p->m_vecTurnSpeed.x *= d; p->m_vecTurnSpeed.y *= d; p->m_vecTurnSpeed.z *= d;
		}

		matrix = SaveMatrix(e);
		ApplySpeeds(e);
		Reorthogonalise(e);
		// Carry standing peds through vehicle shift movement before checking contacts.
		if(Entity_IsVehicle(ent))
			Physical_ResyncPedsCarriedByVehicle(e); // rouz edit (Claude)

		AdvanceCurrentScanCode();

		if(Entity_IsVehicle(ent))
			p->m_bIsVehicleBeingShifted = true;

		for(node = p->m_entryInfoList.first; node; node = node->next)
			hasshifted |= Physical_ProcessShiftSectorListImpl(e, node->sector->m_lists);
		p->m_bIsVehicleBeingShifted = false;
		if(hasshifted){
			bool hadCollision = false;
			AdvanceCurrentScanCode();
			for(node = p->m_entryInfoList.first; node; node = node->next)
				if(Physical_ProcessCollisionSectorListImpl(e, node->sector->m_lists)){
					if(!World_bSecondShift){
						RestoreMatrix(e, &matrix);
						return;
					}
					hadCollision = true;
				}
			if(hadCollision){
				RestoreMatrix(e, &matrix);
				return;
			}
		}
		ent->bIsStuck = false;
		ent->bIsInSafePosition = true;
		p->m_fDistanceTravelled = V3_Mag(V3_Sub(V3_Pos(e), V3(matrix.px, matrix.py, matrix.pz)));
		Physical_RemoveAndAddImpl(e);
	}
}

float HIGHSPEED_ELASTICITY_MULT_PED = 2.0f;
float HIGHSPEED_ELASTICITY_MULT_COPCAR = 2.0f;

// Back to a saved matrix after a probe, keeping the height a ped landed at
static void
RestoreAfterProbe(CEntity *e, CMatrix *savedMatrix)
{
	if(Entity_IsPed(ENT(e)) && PHYS(e)->m_vecMoveSpeed.z == 0.0f &&
	   !PED(e)->bWasStanding &&
	   PED(e)->bIsStanding)
		savedMatrix->pz = MAT(e)->pz;
	Entity_SetMatrix(e, savedMatrix);
}

void
Physical_ProcessCollisionImpl(CEntity *e)
{
	int i;
	CEntityData *ent = ENT(e);
	CPhysicalData *p = PHYS(e);
	bool isPed = Entity_IsPed(ent);
	CPedData *ped = isPed ? PED(e) : NULL; // rouz edit (Claude)
	bool isVehicle = Entity_IsVehicle(ent);
	CMatrix savedMatrix;
	float savedElasticity;
	PhysicalVec savedMoveSpeed;
	float savedTimeStep;
	int8 n;
	float step;
	float distSq;

	p->m_fDistanceTravelled = 0.0f;
	p->m_bIsVehicleBeingShifted = false;
	p->bSkipLineCol = false;

	if(!ent->bUsesCollision){
		SettleInSafePosition(e);
		return;
	}

	if(ent->m_status == STATUS_SIMPLE){
		if(Physical_CheckCollisionSimpleCarImpl(e) && ent->m_status == STATUS_SIMPLE){
			ent->m_status = STATUS_PHYSICS;
			if(isVehicle)
				CarCtrl_SwitchVehicleToRealPhysics((CVehicle*)e);
		}
		SettleInSafePosition(e);
		return;
	}

	// Save current state
	savedMatrix = SaveMatrix(e);
	savedElasticity = p->m_fElasticity;
	savedMoveSpeed = p->m_vecMoveSpeed;
	savedTimeStep = (*Timer_GetTimeStep());

	n = 1;	// The number of steps we divide the time step into
	step = 0.0f;	// divided time step
	distSq = V3_MagSqr(V3_FromPhys(p->m_vecMoveSpeed)) * sq((*Timer_GetTimeStep()));

	if(isPed && (distSq >= sq(0.3f) || Ped_IsPlayer(e))){
		// Delegate the number of steps to the C implementation
		n = Physical_PedCollisionSteps(distSq, Ped_IsPlayer(e), ped->m_pCurrentPhysSurface != NULL);
		step = savedTimeStep / n;
		if(!Ped_IsPlayer(e))
			p->m_fElasticity *= HIGHSPEED_ELASTICITY_MULT_PED;
	}else if(isVehicle && distSq >= sq(0.4f)){
		const CMatrix *m = MAT(e);
		CVector speed = V3_FromPhys(p->m_vecMoveSpeed);
		CVector bbox;
		// Delegate the number of steps to the C implementation
		n = Physical_VehicleCollisionSteps(distSq, ent->m_status == STATUS_PLAYER);
		step = savedTimeStep / n;

		bbox = V3_FromCol(Box_GetSize(&((CColModel*)ModelRegistry_Collision(ModelRegistry_Get(ent->m_modelIndex)))->boundingBox));
		// Delegate the test of a short move to the C implementation
		if(Physical_VehicleMovesLessThanSize(V3_Dot(speed, V3(m->rx, m->ry, m->rz)), V3_Dot(speed, V3(m->fx, m->fy, m->fz)), V3_Dot(speed, V3(m->ux, m->uy, m->uz)),
			(*Timer_GetTimeStep()), bbox.x, bbox.y, bbox.z)){
			// check if we can get away with simplified processing
			bool savedUsesCollision;

			ApplySpeeds(e);
			Reorthogonalise(e);
			// Carry standing peds with this vehicle before the fast collision probe.
			if(isVehicle)
				Physical_ResyncPedsCarriedByVehicle(e); // rouz edit (Claude)
			p->bSkipLineCol = false;
			p->m_bIsVehicleBeingShifted = false;

			p->bJustCheckCollision = true;
			savedUsesCollision = ent->bUsesCollision;
			ent->bUsesCollision = false;
			if(!Physical_CheckCollisionImpl(e)){
				p->bJustCheckCollision = false;
				ent->bUsesCollision = savedUsesCollision;
				if(isVehicle)
					VEH(e)->bVehicleColProcessed = true;

				p->bHitByTrain = false;
				p->m_fDistanceTravelled = V3_Mag(V3_Sub(V3_Pos(e), V3(savedMatrix.px, savedMatrix.py, savedMatrix.pz)));
				p->bSkipLineCol = false;

				ent->bIsStuck = false;
				ent->bIsInSafePosition = true;
				p->m_fElasticity = savedElasticity;
				Physical_RemoveAndAddImpl(e);
				return;
			}
			p->bJustCheckCollision = false;
			ent->bUsesCollision = savedUsesCollision;
			Entity_SetMatrix(e, &savedMatrix);
			p->m_vecMoveSpeed = savedMoveSpeed;
			// Return carried peds when the fast collision probe rolls the vehicle back.
			if(isVehicle)
				Physical_ResyncPedsCarriedByVehicle(e); // rouz edit (Claude)
			if(isVehicle && VEH(e)->bIsLawEnforcer)
				p->m_fElasticity *= HIGHSPEED_ELASTICITY_MULT_COPCAR;
		}
	}else if(Entity_IsObject(ent) && ((CObjectStruct*)e)->object.ObjectCreatedBy != TEMP_OBJECT){
		int responsecase = ((CObjectStruct*)e)->object.m_nSpecialCollisionResponseCases;
		if(responsecase == COLLRESPONSE_LAMPOST){
			CVector speedUp = V3(0.0f, 0.0f, 0.0f);
			CVector speedDown = V3(0.0f, 0.0f, 0.0f);
			CColModel *colModel = (CColModel*)ModelRegistry_Collision(ModelRegistry_Get(ent->m_modelIndex));
			speedUp.z = colModel->boundingBox.max.z;
			speedDown.z = colModel->boundingBox.min.z;
			speedUp = V3_Rotate(e, speedUp);
			speedDown = V3_Rotate(e, speedDown);
			speedUp = Speed(e, speedUp);
			speedDown = Speed(e, speedDown);
			distSq = General_MaxFloat(V3_MagSqr(speedUp), V3_MagSqr(speedDown)) * sq((*Timer_GetTimeStep()));
		}

		// Delegate the number of steps of the object to the C implementation
		n = Physical_ObjectCollisionSteps(distSq, responsecase == COLLRESPONSE_LAMPOST, responsecase == COLLRESPONSE_UNKNOWN5,
			responsecase == COLLRESPONSE_SMALLBOX || responsecase == COLLRESPONSE_FENCEPART);
		step = savedTimeStep / n;
	}

	for(i = 1; i < n; i++){
		Timer_SetTimeStep(i * step);
		ApplySpeeds(e);
		// Carry standing peds through each vehicle collision substep.
		if(isVehicle)
			Physical_ResyncPedsCarriedByVehicle(e); // rouz edit (Claude)
		// TODO: get rid of copy paste?
		if(Physical_CheckCollisionImpl(e)){
			RestoreAfterProbe(e, &savedMatrix);
			Timer_SetTimeStep(savedTimeStep);
			// Return carried peds when this substep collision rolls the vehicle back.
			if(isVehicle)
				Physical_ResyncPedsCarriedByVehicle(e); // rouz edit (Claude)
			p->m_fElasticity = savedElasticity;
			return;
		}
		RestoreAfterProbe(e, &savedMatrix);
		Timer_SetTimeStep(savedTimeStep);
		// Return carried peds after the temporary vehicle substep probe.
		if(isVehicle)
			Physical_ResyncPedsCarriedByVehicle(e); // rouz edit (Claude)
		// Reset the suspension of cars and bikes after the probe
		if(isVehicle){
			if(VEH(e)->m_vehType == VEHICLE_TYPE_CAR){
				float *ratio = ((CAutomobileStruct*)e)->automobile.m_aSuspensionSpringRatio;
				ratio[0] = 1.0f;
				ratio[1] = 1.0f;
				ratio[2] = 1.0f;
				ratio[3] = 1.0f;
			}else if(VEH(e)->m_vehType == VEHICLE_TYPE_BIKE){
				float *ratio = ((CBikeStruct*)e)->bike.m_aSuspensionSpringRatio;
				ratio[0] = 1.0f;
				ratio[1] = 1.0f;
				ratio[2] = 1.0f;
				ratio[3] = 1.0f;
			}
		}
	}

	ApplySpeeds(e);
	Reorthogonalise(e);
	// Carry standing peds with the vehicle before the final collision check.
	if(isVehicle)
		Physical_ResyncPedsCarriedByVehicle(e); // rouz edit (Claude)
	p->m_bIsVehicleBeingShifted = false;
	p->bSkipLineCol = false;
	if(!(p->m_vecMoveSpeed.x == 0.0f && p->m_vecMoveSpeed.y == 0.0f && p->m_vecMoveSpeed.z == 0.0f) ||
	   !(p->m_vecTurnSpeed.x == 0.0f && p->m_vecTurnSpeed.y == 0.0f && p->m_vecTurnSpeed.z == 0.0f) ||
	   p->bHitByTrain ||
	   ent->m_status == STATUS_PLAYER ||
	   isVehicle && VEH(e)->bRestingOnPhysical ||
	   isPed && Ped_IsPlayer(e)){
		if(isVehicle)
			VEH(e)->bVehicleColProcessed = true;
		if(Physical_CheckCollisionImpl(e)){
			RestoreMatrix(e, &savedMatrix);
			p->m_fElasticity = savedElasticity;
			return;
		}
	}
	p->bHitByTrain = false;
	p->m_fDistanceTravelled = V3_Mag(V3_Sub(V3_Pos(e), V3(savedMatrix.px, savedMatrix.py, savedMatrix.pz)));
	p->bSkipLineCol = false;

	ent->bIsStuck = false;
	ent->bIsInSafePosition = true;
	p->m_fElasticity = savedElasticity;
	Physical_RemoveAndAddImpl(e);
}
//- rouz edit (Claude)
