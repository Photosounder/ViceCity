//+ rouz edit (Claude)
// The motorbikes, in C
#include "common.h"
#include "main.h"

#include "General.h"
#include "Pad.h"
#include "DMAudio.h"
#include "Clock.h"
#include "Timecycle.h"
#include "ZoneCull.h"
#include "Camera.h"
#include "Darkel.h"
#include "Rubbish.h"
#include "Explosion.h"
#include "Particle.h"
#include "ParticleObject.h"
#include "Shadows.h"
#include "PointLights.h"
#include "Coronas.h"
#include "SpecialFX.h"
#include "WaterLevel.h"
#include "Floater.h"
#include "World.h"
#include "SurfaceTable.h"
#include "Weather.h"
#include "Record.h"
#include "CarCtrl.h"
#include "CarAI.h"
#include "HandlingMgr.h"
#include "Script.h"
#include "Stats.h"
#include "Replay.h"
#include "AnimBlendAssociation.h"
#include "AnimManager.h"
#include "RpAnimBlend.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "PlayerInfo.h"
#include "Weapon.h"
#include "WeaponLogic.h"
#include "WeaponInfo.h"
#include "DamageManager.h"
#include "Vehicle.h"
#include "VehicleLogic.h"
#include "AutomobileLogic.h"
#include "Bike.h"
#include "BikeLayout.h"
#include "BikeLogic.h"
#include "Skidmarks.h"
#include "Quaternion.h"
#include "Transmission.h"
#include "RwHelper.h"
#include "ModelIndices.h"
#include "VisibilityPlugins.h"
#include "SaveBuf.h"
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
#include "Debug.h"
#include "References.h"
#include "BrightLights.h"
#include "CollisionModel.h"
#include "CollisionVector.h"
#include "ColSphere.h"
#include "InputState.h"
#include "PedType.h"

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define BIKE(e) (&((CBikeStruct*)ENTCHK(e, ENTCHK_BIKE))->bike) // rouz edit (Claude)

#define FAKESUSPENSION (99999.992f)

const uint32 Bike_nSaveStructSize =
#ifdef COMPATIBLE_SAVES
	1260;
#else
	sizeof(CBikeStruct);
#endif

// Small vector helpers standing in for the CVector operators
static CVector V3(float x, float y, float z) { CVector v = { x, y, z }; return v; }
static CVector VAdd(CVector a, CVector b) { return V3(a.x+b.x, a.y+b.y, a.z+b.z); }
static CVector VSub(CVector a, CVector b) { return V3(a.x-b.x, a.y-b.y, a.z-b.z); }
static CVector VScale(CVector a, float s) { return V3(a.x*s, a.y*s, a.z*s); }
static CVector VNeg(CVector a) { return V3(-a.x, -a.y, -a.z); }
static float VDot(CVector a, CVector b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
static float VMagSqr(CVector a) { return VDot(a, a); }
static float VMag(CVector a) { return Sqrt(VMagSqr(a)); }
static float VHeading(CVector a) { return Atan2(-a.x, a.y); }
static CVector VCross(CVector a, CVector b) { return VectorMath_Cross(a, b); }
static CVector PV(PhysicalVec v) { return V3(v.x, v.y, v.z); }
static PhysicalVec ToPV(CVector v) { PhysicalVec p = { v.x, v.y, v.z }; return p; }
static CVector BV(BikeVec3 v) { return V3(v.x, v.y, v.z); }
static BikeVec3 ToBV(CVector v) { BikeVec3 b = { v.x, v.y, v.z }; return b; }
static CVector CV(CollisionVector3 v) { return V3(v.x, v.y, v.z); }

// CVector::Normalise
static CVector
VNormalise(CVector a)
{
	float sq = VMagSqr(a);
	if(sq > 0.0f)
		return VScale(a, RecipSqrt(sq));
	return V3(1.0f, a.y, a.z);
}

// The rows of an entity's matrix
static CVector Right(void *e) { CMatrix *m = MAT(e); return V3(m->rx, m->ry, m->rz); }
static CVector Forward(void *e) { CMatrix *m = MAT(e); return V3(m->fx, m->fy, m->fz); }
static CVector Up(void *e) { CMatrix *m = MAT(e); return V3(m->ux, m->uy, m->uz); }
static CVector Position(void *e) { CMatrix *m = MAT(e); return V3(m->px, m->py, m->pz); }

// Multiply3x3(GetMatrix(), v), Multiply3x3(v, GetMatrix()) and GetMatrix() * v
static CVector MatTimes3x3(void *e, CVector v) { return VectorMath_MatrixTimesVector3x3((const float (*)[4])MAT(e)->f, v); }
static CVector TimesMat3x3(CVector v, void *e) { return VectorMath_VectorTimesMatrix3x3(v, (const float (*)[4])MAT(e)->f); }
static CVector MatTimes(void *e, CVector v) { return VectorMath_MatrixTimesVector((const float (*)[4])MAT(e)->f, v); }

static void MoveForce(void *e, CVector j) { Physical_ApplyMoveForce(PHYS(e), j.x, j.y, j.z); }
static void TurnForce(void *e, CVector j, CVector p) { Physical_ApplyTurnForce(Entity_GetPlaceable((CEntity*)e), PHYS(e), j.x, j.y, j.z, p.x, p.y, p.z); }

// CPhysical::GetSpeed(r)
static CVector PointSpeed(void *e, CVector r) { return Physical_GetSpeed(PHYS(e), r); }

// The spring forces of CPhysical
static void
SpringCollision(void *e, float k, CVector dir, CVector point, float ratio, float bias)
{
	Physical_ApplySpringCollision(Entity_GetPlaceable((CEntity*)e), PHYS(e), *Timer_GetTimeStep(), k, dir, point, ratio, bias);
}

static void
SpringCollisionAlt(void *e, float k, CVector dir, CVector point, float ratio, float bias, CColPoint *contact)
{
	Physical_ApplySpringCollisionAlt(Entity_GetPlaceable((CEntity*)e), PHYS(e), *Timer_GetTimeStep(), k, dir, point, ratio, bias, contact);
}

//+ rouz edit (Claude)
// Grip a typical bike tyre gets from the game on a dry road, rubber on road 4.5 times the traction of a traction multiplier of 1.5,
// in the realistic physics mode it stands for a friction coefficient of 1
#define REALISTIC_BIKE_TYPICAL_ADHESION (4.5f * 0.004f * 1.5f / 4.0f)

// In the realistic physics mode a wheel grips with the load carried by its two springs, the game's fixed grip only gives its friction coefficient
static float
RealisticBikeWheelAdhesion(CVehicle *veh, bool front, float adhesion)
{
	CVehicleData *v = VEH(veh);
	CBikeData *b = BIKE(veh);
	float bias = front ? v->pHandling->fSuspensionBias : 1.0f - v->pHandling->fSuspensionBias;
	int line1 = front ? BIKESUSP_F1 : BIKESUSP_R1, line2 = front ? BIKESUSP_F2 : BIKESUSP_R2;
	float k = v->pHandling->fSuspensionForceLevel;

	if (!rouz.realistic_physics)
		return adhesion;
	return VehicleLogic_RealisticAdhesion(adhesion, REALISTIC_BIKE_TYPICAL_ADHESION, GRAVITY, k, b->m_aSuspensionSpringRatio[line1], bias, false)
		+ VehicleLogic_RealisticAdhesion(adhesion, REALISTIC_BIKE_TYPICAL_ADHESION, GRAVITY, k, b->m_aSuspensionSpringRatio[line2], bias, false);
}
//- rouz edit (Claude)

static void
SpringDampening(void *e, float damping, CVector dir, CVector point, CVector speed)
{
	Physical_ApplySpringDampening(Entity_GetPlaceable((CEntity*)e), PHYS(e), *Timer_GetTimeStep(), damping, dir, point, speed);
}

static CColModel *
EntityColModel(void *e)
{
	return (CColModel*)((CBaseModelInfoData*)ModelRegistry_Get(ENT(e)->m_modelIndex))->m_colModel;
}

static VehicleModelInfoC *
BikeModelInfo(CVehicle *veh)
{
	return (VehicleModelInfoC*)ModelRegistry_Get(ENT(veh)->m_modelIndex);
}

// CVehicle::IsAlarmOn
static bool
IsAlarmOn(CVehicle *veh)
{
	return VEH(veh)->m_nAlarmState != 0 && VEH(veh)->m_nAlarmState != -1 && ENT(veh)->m_status != STATUS_WRECKED;
}

// CParticle::AddParticle with the default arguments
static void
AddParticle(int32 type, CVector pos, CVector dir, float size)
{
	Particle_AddParticle(type, &pos, &dir, nil, size, 0, 0, 0, 0);
}

static void
AddParticleColour(int32 type, CVector pos, CVector dir, float size, RwRGBA col)
{
	Particle_AddParticleColour(type, &pos, &dir, nil, size, (const CRGBA*)&col, 0, 0, 0, 0);
}

// Wheel directions along the surface a wheel stands on, from the forward direction and the surface normal
static void
BikeSurfaceWheelAxes(CVector *wheelFwd, CVector *wheelRight, CVector normal)
{
	CVector fwdOut;

	Automobile_SurfaceWheelAxes(wheelFwd, &normal, &fwdOut, wheelRight);
	*wheelFwd = fwdOut;
}

// The matrix of a frame relative to one of its ancestors
static void
GetRelativeMatrix(RwMatrix *mat, RwFrame *frm, RwFrame *end)
{
	*mat = *RwFrameGetMatrix(frm);
	frm = RwFrameGetParent(frm);
	while(frm){
		RwMatrixTransform(mat, RwFrameGetMatrix(frm), rwCOMBINEPOSTCONCAT);
		frm = RwFrameGetParent(frm);
		if(frm == end)
			frm = nil;
	}
}

void
Bike_Init(CVehicle *veh, int32 id)
{
	int i;
	VehicleModelInfoC *mi = (VehicleModelInfoC*)ModelRegistry_Get(id);
	CEntityData *e = ENT(veh);
	CPhysicalData *ph = PHYS(veh);
	CVehicleData *v = VEH(veh);
	CBikeData *b = BIKE(veh);

	switch(id){
	case MI_ANGEL:
	case MI_FREEWAY:
		b->m_bikeAnimType = ASSOCGRP_BIKE_HARLEY;
		break;
	case MI_PIZZABOY:
	case MI_FAGGIO:
		b->m_bikeAnimType = ASSOCGRP_BIKE_VESPA;
		break;
	case MI_PCJ600:
		b->m_bikeAnimType = ASSOCGRP_BIKE_STANDARD;
		break;
	case MI_SANCHEZ:
		b->m_bikeAnimType = ASSOCGRP_BIKE_DIRT;
		break;
	default: assert(0 && "invalid bike model ID");
	}
	v->m_vehType = VEHICLE_TYPE_BIKE;

	b->m_fFireBlowUpTimer = 0.0f;
	b->m_doingBurnout = 0;
	b->m_bike_flag01 = false;

	Entity_SetModelIndex((CEntity*)veh, id);

	v->pHandling = &mod_HandlingManager.HandlingData[(tVehicleType)mi->m_handlingId];
	b->pBikeHandling = &mod_HandlingManager.BikeHandlingData[mi->m_handlingId-HANDLING_BIKE];
	v->pFlyingHandling = HandlingMgr_GetFlyingPointer(&mod_HandlingManager, (tVehicleType)mi->m_handlingId);

	b->m_bike_unused1 = 20.0f;
	b->m_bike_unused2 = 0;

	VehicleModelInfo_ChooseVehicleColour(mi, &v->m_currentColour1, &v->m_currentColour2);

	b->m_fRearForkLength = 0.0f;
	b->m_fFrontForkY = 0.0;
	b->m_fFrontForkZ = 0.0;
	b->m_fFrontForkSlope = Tan(DEGTORAD(mi->m_bikeSteerAngle));

	ph->m_fMass = v->pHandling->fMass;
	ph->m_fTurnMass = v->pHandling->fTurnMass;
	ph->m_vecCentreOfMass.x = v->pHandling->CentreOfMass.x;
	ph->m_vecCentreOfMass.y = v->pHandling->CentreOfMass.y;
	ph->m_vecCentreOfMass.z = 0.1f;
	ph->m_fAirResistance = v->pHandling->Dimension.x*v->pHandling->Dimension.z/ph->m_fMass;
	ph->m_fElasticity = 0.05f;
	ph->m_fBuoyancy = v->pHandling->fBuoyancy;

	v->m_fSteerAngle = 0.0f;
	b->m_fWheelAngle = 0.0f;
	b->m_fLeanLRAngle = 0.0f;
	b->m_fLeanLRAngle2 = 0.0f;
	v->m_fGasPedal = 0.0f;
	v->m_fBrakePedal = 0.0f;
	b->m_fLeanInput = 0.0f;
	b->m_fPedLeanAmountLR = 0.0f;
	b->m_fPedLeanAmountUD = 0.0f;
	b->m_pSetOnFireEntity = nil;
	v->m_pBombRigger = nil;
	b->m_fGasPedalAudio = 0.0f;
	b->m_bike_flag02 = false;
	b->bWaterTight = false;
	b->bIsBeingPickedUp = false;
	b->bIsStanding = false;
	b->bExtraSpeed = false;
	b->bIsOnFire = false;
	b->bWheelieCam = false;

	b->m_fTireTemperature = 1.0f;
	b->m_fBrakeDestabilization = 0.0f;
	b->m_fVelocityChangeForAudio = 0;

	for(i = 0; i < 2; i++){
		b->m_aWheelRotation[i] = 0.0f;
		b->m_aWheelSpeed[i] = 0.0f;
		b->m_aWheelState[i] = WHEEL_STATE_NORMAL;
		b->m_aWheelSkidmarkType[i] = SKIDMARK_NORMAL;
		b->m_aWheelSkidmarkBloody[i] = false;
		b->m_aWheelSkidmarkUnk[0] = false;
		b->m_wheelStatus[i] = WHEEL_STATUS_OK;
	}

	for(i = 0; i < 4; i++){
		b->m_aGroundPhysical[i] = nil;
		b->m_aGroundOffset[i] = ToBV(V3(0.0f, 0.0f, 0.0f));
		b->m_aSuspensionSpringRatioPrev[i] = b->m_aSuspensionSpringRatio[i] = 1.0f;
		b->m_aWheelTimer[i] = 0.0f;
	}

	b->m_nWheelsOnGround = 0;
	b->m_nDriveWheelsOnGround = 0;
	b->m_nDriveWheelsOnGroundPrev = 0;
	b->m_fHeightAboveRoad = 0.0f;
	b->m_fTraction = 1.0f;

	CColModel *colModel = (CColModel*)((CBaseModelInfoData*)mi)->m_colModel;
	if(colModel->lines == nil){
		colModel->lines = (CColLine*)RwMalloc(4*sizeof(CColLine));
		colModel->numLines = 4;
	}
	// BUG? this would make more sense in the if above
	colModel->lines[0].p0.z = FAKESUSPENSION;

	Bike_SetupSuspensionLines(veh);

	v->AutoPilot.m_nCarMission = MISSION_NONE;
	v->AutoPilot.m_nTempAction = TEMPACT_NONE;
	v->AutoPilot.m_nTimeToStartMission = (*Timer_GetTimeInMilliseconds());
	v->AutoPilot.m_bStayInCurrentLevel = false;

	e->m_status = STATUS_SIMPLE;
	e->bUseCollisionRecords = true;
	v->m_nNumPassengers = 0;
	v->bIsVan = false;
	v->bIsBus = false;
	v->bIsBig = false;
	v->bLowVehicle = false;
	e->bPedPhysics = false;

	b->bLeanMatrixClean = false;
	Matrix_Assign((CMatrix*)&b->m_leanMatrix, MAT(veh));
}

void
Bike_SetModelIndex(CVehicle *veh, uint32 id)
{
	Vehicle_SetModelIndexImpl(veh, id);
	Bike_SetupModelNodes(veh);
}

#define SAND_SLOWDOWN (0.02f)
static CVector vecTestResistance = { 0.9995f, 0.9f, 0.95f };
static float fDAxisX = 1.0f;
static float fDAxisXExtra = 100.0f;
static float fDAxisY = 1000.0f;
static float fInAirXRes = 0.98f;
static float fFlySpeedMult = -0.6f;

// The front wheel on the ground, through the steered wheel direction
static void
ProcessFrontWheel(CVehicle *veh, bool fullMatrix, int frontLine, CVector frontContact, float traction, float brake, float brakeBiasFront, float tractionBiasFront, bool bStuckInSand, float *fThrust, tWheelState *WheelState)
{
	CEntityData *e = ENT(veh);
	CBikeData *b = BIKE(veh);
	int32 spec;
	if(b->m_aWheelTimer[BIKESUSP_R1] > 0.0f || b->m_aWheelTimer[BIKESUSP_R2] > 0.0f)
		spec = BIKE_WHEELSPEC_0;
	else
		spec = BIKE_WHEELSPEC_2;
	// Delegate the direction of the wheel to the C implementation
	float steerXY_wheelFwd[2];
	Automobile_SteerForward(b->m_fWheelAngle, steerXY_wheelFwd);
	CVector wheelFwd = fullMatrix ? MatTimes(veh, V3(steerXY_wheelFwd[0], steerXY_wheelFwd[1], 0.0f)) :
		MatTimes3x3(veh, V3(steerXY_wheelFwd[0], steerXY_wheelFwd[1], 0.0f));
	CVector wheelRight;
	// Delegate the wheel axes along the surface to the C implementation
	BikeSurfaceWheelAxes(&wheelFwd, &wheelRight, CV(b->m_aWheelColPoints[frontLine].normal));

	*fThrust = 0.0f;
	b->m_aWheelColPoints[frontLine].surfaceA = SURFACE_WHEELBASE;
	// Delegate the adhesion of the wheel to the C implementation
	float adhesionDestab;
	float adhesion = Bike_WheelAdhesion(SurfaceTable_GetAdhesiveLimit(&b->m_aWheelColPoints[frontLine]), traction, b->m_fBrakeDestabilization,
		SurfaceTable_GetAdhesionGroup(b->m_aWheelColPoints[frontLine].surfaceB), e->m_status == STATUS_PLAYER,
		e->m_status == STATUS_PLAYER ? SurfaceTable_GetWetMultiplier(b->m_aWheelColPoints[frontLine].surfaceB) : 1.0f,
		b->m_wheelStatus[BIKEWHEEL_FRONT] == WHEEL_STATUS_BURST, &adhesionDestab);
	adhesion = RealisticBikeWheelAdhesion(veh, true, adhesion); // rouz edit (Claude)
	WheelState[BIKEWHEEL_FRONT] = b->m_aWheelState[BIKEWHEEL_FRONT];
	CVector contactSpeed = PointSpeed(veh, frontContact);
	Vehicle_ProcessBikeWheel(veh, &wheelFwd, &wheelRight,
		&contactSpeed, &frontContact,
		2, *fThrust,
		brake*brakeBiasFront,
		adhesion*tractionBiasFront, adhesionDestab,
		BIKEWHEEL_FRONT,
		&b->m_aWheelSpeed[BIKEWHEEL_FRONT],
		&WheelState[BIKEWHEEL_FRONT],
		spec,
		b->m_wheelStatus[BIKEWHEEL_FRONT]);
	if(bStuckInSand && (WheelState[BIKEWHEEL_FRONT] == WHEEL_STATE_SPINNING || WheelState[BIKEWHEEL_FRONT] == WHEEL_STATE_SKIDDING))
		WheelState[BIKEWHEEL_FRONT] = WHEEL_STATE_NORMAL;
}

void
Bike_ProcessControl(CVehicle *veh)
{
	int i;
	float wheelRot;
	float acceleration = 0.0f;
	bool bBalancedByRider = false;
	bool bStuckInSand = false;
	float brake = 0.0f;
	CEntityData *e = ENT(veh);
	CPhysicalData *ph = PHYS(veh);
	CVehicleData *v = VEH(veh);
	CBikeData *b = BIKE(veh);
	CColModel *colModel = EntityColModel(veh);
	float wheelScale = BikeModelInfo(veh)->m_wheelScale;
	v->bWarnedPeds = false;
	b->bLeanMatrixClean = false;
	b->m_doingBurnout = 0;
	b->bExtraSpeed = false;
	v->bRestingOnPhysical = false;

	// rouz edit, fix wheel rotation bug
	for(i=0; i < 2; i++)
		b->m_aWheelRotation[i] = rangewrap(b->m_aWheelRotation[i], 0., TWOPI);

	if(Replay_IsPlayingBack())
		return;

	Vehicle_ProcessCarAlarmOf(veh);

	Vehicle_ActivateBombWhenEntered(veh);

	// Enter the C rubbish algorithm with the original owner expressions
	Rubbish_StirUp(veh);

	Vehicle_UpdateClumpAlphaOf(veh);

	v->AutoPilot.m_bSlowedDownBecauseOfCars = false;
	v->AutoPilot.m_bSlowedDownBecauseOfPeds = false;

	switch(e->m_status){
	case STATUS_PLAYER:
		bBalancedByRider = true;
		b->bIsBeingPickedUp = false;
		if(PED(FindPlayerPed())->m_nPedState != PED_EXIT_CAR && PED(FindPlayerPed())->m_nPedState != PED_DRAG_FROM_CAR){
			Bike_ProcessControlInputs(veh, 0);

			// Lean back
			if(b->m_fLeanInput < 0.0f){
				ph->m_vecCentreOfMass.y = v->pHandling->CentreOfMass.y + b->pBikeHandling->fLeanBakCOM*b->m_fLeanInput;
				CVector com = PV(ph->m_vecCentreOfMass);
#ifdef FIX_BUGS
				// center of mass has to have world space orientation. unfortunately we can't do wheelies
				// at high speed then, flipping y here is like riding south without this fix where wheelies work
				com.y = -com.y;
				com = MatTimes3x3(veh, com);
#endif
				if(v->m_fBrakePedal == 0.0f && !v->bIsHandbrakeOn || b->m_nWheelsOnGround == 0){
					// Delegate the lean back force to the C implementation
					float force = Bike_LeanForce(b->m_fLeanInput, ph->m_fTurnMass, b->pBikeHandling->fLeanBackForce, VMag(PV(ph->m_vecMoveSpeed)));
					force *= Bike_LeanBackGasScale(e->m_modelIndex == MI_SANCHEZ, v->m_fGasPedal);
					TurnForce(veh, VScale(Up(veh), -force*(*Timer_GetTimeStep())), VAdd(com, Forward(veh)));
				}
			}
			// Lean forward
			else
			{
				ph->m_vecCentreOfMass.y = v->pHandling->CentreOfMass.y + b->pBikeHandling->fLeanFwdCOM*b->m_fLeanInput;
				CVector com = PV(ph->m_vecCentreOfMass);
#ifdef FIX_BUGS
				// see above
				com.y = -com.y;
				com = MatTimes3x3(veh, com);
#endif
				if(v->m_fBrakePedal < 0.0f || b->m_nWheelsOnGround == 0){
					// Delegate the lean forward force to the C implementation
					float force = Bike_LeanForce(b->m_fLeanInput, ph->m_fTurnMass, b->pBikeHandling->fLeanFwdForce, VMag(PV(ph->m_vecMoveSpeed)));
					TurnForce(veh, VScale(Up(veh), -force*(*Timer_GetTimeStep())), VAdd(com, Forward(veh)));
				}
			}

			References_PruneReferences((CEntity*)veh);

			if(e->m_status == STATUS_PLAYER && !RecordChase_IsRecording())
				Bike_DoDriveByShootings(veh);

			if(b->m_aSuspensionSpringRatio[0] < 1.0f && SurfaceTable_GetAdhesionGroup(b->m_aWheelColPoints[0].surfaceB) == ADHESIVE_SAND ||
			   b->m_aSuspensionSpringRatio[1] < 1.0f && SurfaceTable_GetAdhesionGroup(b->m_aWheelColPoints[1].surfaceB) == ADHESIVE_SAND ||
			   b->m_aSuspensionSpringRatio[2] < 1.0f && SurfaceTable_GetAdhesionGroup(b->m_aWheelColPoints[2].surfaceB) == ADHESIVE_SAND ||
			   b->m_aSuspensionSpringRatio[3] < 1.0f && SurfaceTable_GetAdhesionGroup(b->m_aWheelColPoints[3].surfaceB) == ADHESIVE_SAND){
				CVector moveSpeed = PV(ph->m_vecMoveSpeed);
				CVector parallelSpeed = VSub(moveSpeed, VScale(Up(veh), VDot(moveSpeed, Up(veh))));
				if(v->m_fGasPedal > 0.3f){
					if(VMagSqr(parallelSpeed) < SQR(0.3f))
						bStuckInSand = true;
					parallelSpeed = VSub(parallelSpeed, VScale(Forward(veh), VDot(parallelSpeed, Forward(veh))));
				}
				MoveForce(veh, VScale(parallelSpeed, -(*Timer_GetTimeStep())*SAND_SLOWDOWN*ph->m_fMass));
			}
		}
		if(Pad_WeaponJustDown(Pad_GetPad(0)))
			Vehicle_ActivateBomb(veh);
		break;

	case STATUS_PLAYER_PLAYBACKFROMBUFFER:
		bBalancedByRider = true;
		break;

	case STATUS_SIMPLE:
	{
		CarAI_UpdateCarAI(veh);
		Physical_ProcessControlImpl((CEntity*)veh);
		CarCtrl_UpdateCarOnRails(veh);

		b->m_nWheelsOnGround = 2;
		b->m_nDriveWheelsOnGroundPrev = b->m_nDriveWheelsOnGround;
		b->m_nDriveWheelsOnGround = 2;

		Transmission_CalculateGearForSimpleCar(&v->pHandling->Transmission, v->AutoPilot.m_fMaxTrafficSpeed/50.0f, &v->m_nCurrentGear);

		CVector fwd = Forward(veh);
		CVector moveSpeed = PV(ph->m_vecMoveSpeed);
		wheelRot = Vehicle_ProcessWheelRotationOf(veh, WHEEL_STATE_NORMAL, &fwd, &moveSpeed, 0.5f*wheelScale);
		for(i = 0; i < 2; i++)
			b->m_aWheelRotation[i] += wheelRot;

		Bike_PlayHornIfNecessary(veh);
		Bike_ReduceHornCounter(veh);
		v->bVehicleColProcessed = false;
		v->bAudioChangingGear = false;
		b->bWheelieCam = false;
		// that's all we do for simple vehicles
		return;
	}

	case STATUS_PHYSICS:
		CarAI_UpdateCarAI(veh);
		CarCtrl_SteerAICarWithPhysics(veh);
		Bike_PlayHornIfNecessary(veh);

		bBalancedByRider = true;
		b->bWheelieCam = false;

		if(v->bIsBeingCarJacked){
			v->m_fGasPedal = 0.0f;
			v->m_fBrakePedal = 1.0f;
			v->bIsHandbrakeOn = true;
		}else
			b->bIsBeingPickedUp = false;
		break;

	case STATUS_ABANDONED:
		v->m_fBrakePedal = 0.0f;
		if(VMagSqr(PV(ph->m_vecMoveSpeed)) < SQR(0.1f) || b->bIsStanding)
			v->bIsHandbrakeOn = true;
		else
			v->bIsHandbrakeOn = false;

		v->m_fGasPedal = 0.0f;
#ifdef FIX_BUGS
		if(!IsAlarmOn(veh))
#endif
			v->m_nCarHornTimer = 0;

		bBalancedByRider = (v->pDriver || v->pPassengers[0] || v->bIsBeingCarJacked) && !b->bIsStanding;
		b->m_fPedLeanAmountLR = 0.0f;
		b->m_fPedLeanAmountUD = 0.0f;
		b->bWheelieCam = false;

		if(v->bIsBeingCarJacked){
			v->m_fGasPedal = 0.0f;
			v->m_fBrakePedal = 1.0f;
			v->bIsHandbrakeOn = true;
		}

		// rouz remote control
		if (rouz.remote_control && veh == rouz.rc_veh)
		{
			v->bIsHandbrakeOn = false;

			v->m_fGasPedal = 1.f * ((float) Input_GetChar('I') - (float) Input_GetChar('K'));
			v->m_fBrakePedal = 1.f * (float) Input_GetChar('K');
			v->m_fSteerAngle = 30.f*PI/180.f * ((float) Input_GetChar('J') - (float) Input_GetChar('L'));

			// Handle reverse
			float fwd_speed = VDot(PV(ph->m_vecMoveSpeed), Forward(veh));
			if (fwd_speed <= 0.f)
			{
				// Brake if we're trying to go forward
				if (v->m_fGasPedal > 0.f && fwd_speed < 0.f)
					v->m_fBrakePedal = 1.f;
				else
					v->m_fBrakePedal = 0.f;
			}

			bBalancedByRider = 1;
			b->bIsStanding = 0;
		}
		break;

	case STATUS_WRECKED:
		v->m_fBrakePedal = 0.05f;
		v->bIsHandbrakeOn = true;

		v->m_fSteerAngle = 0.0f;
		v->m_fGasPedal = 0.0f;
#ifdef FIX_BUGS
		if(!IsAlarmOn(veh))
#endif
			v->m_nCarHornTimer = 0;

		bBalancedByRider = false;
		b->bWheelieCam = false;
		b->m_fPedLeanAmountLR = 0.0f;
		b->m_fPedLeanAmountUD = 0.0f;
		break;

	case STATUS_PLAYER_DISABLED:
		if(VMagSqr(PV(ph->m_vecMoveSpeed)) < SQR(0.1f)){
			v->m_fBrakePedal = 1.0f;
			v->bIsHandbrakeOn = true;
		}else{
			v->m_fBrakePedal = 0.0f;
			v->bIsHandbrakeOn = false;
		}

		v->m_fSteerAngle = 0.0f;
		v->m_fGasPedal = 0.0f;
#ifdef FIX_BUGS
		if(!IsAlarmOn(veh))
#endif
			v->m_nCarHornTimer = 0;

		bBalancedByRider = true;
		b->bWheelieCam = false;
		break;
	}

	if(b->bIsStanding)
		// Delegate the check that the bike tipped over to the C implementation
		if(VehicleLogic_BikeTippedOver(Right(veh).z, Forward(veh).z))
			b->bIsStanding = false;

	if(bBalancedByRider || b->bIsBeingPickedUp || b->bIsStanding){
		// Delegate the turn resistance to the C implementation
		CVector localTurnSpeed = TimesMat3x3(PV(ph->m_vecTurnSpeed), veh);
		float turn[2];
		Bike_TurnResistance(e->m_status == STATUS_PLAYER, b->m_aWheelTimer[BIKESUSP_F1] == 0.0f && b->m_aWheelTimer[BIKESUSP_F2] == 0.0f,
			b->m_aWheelTimer[BIKESUSP_R1] == 0.0f && b->m_aWheelTimer[BIKESUSP_R2] == 0.0f, Forward(veh).z, vecTestResistance.x, vecTestResistance.y,
			fDAxisX, fDAxisXExtra, fDAxisY, fInAirXRes, b->pBikeHandling->fWheelieAng, b->pBikeHandling->fStoppieAng,
			localTurnSpeed.x, localTurnSpeed.y, (*Timer_GetTimeStep()), turn);
		float turnX = turn[0];
		float turnY = turn[1];

		CVector res;
		res = VScale(VNeg(Up(veh)), turnY * ph->m_fTurnMass);
		TurnForce(veh, res, VAdd(Right(veh), MatTimes3x3(veh, PV(ph->m_vecCentreOfMass))));

		res = VScale(Up(veh), turnX * ph->m_fTurnMass);
		TurnForce(veh, res, VAdd(Forward(veh), MatTimes3x3(veh, PV(ph->m_vecCentreOfMass))));

		if(e->m_status != STATUS_PLAYER)
			ph->m_vecCentreOfMass = ToPV(V3(v->pHandling->CentreOfMass.x, v->pHandling->CentreOfMass.y, v->pHandling->CentreOfMass.z));
	}else{
		ph->m_vecCentreOfMass = ToPV(V3(v->pHandling->CentreOfMass.x, v->pHandling->CentreOfMass.y, v->pHandling->CentreOfMass.z));
		ph->m_vecCentreOfMass.z = b->pBikeHandling->fNoPlayerCOMz;
	}

	// rouz window control
	rouz_veh_apply_controls_from_window((void *) veh);

	// Skip physics if object is found to have been static recently
	bool skipPhysics = false;
	if (!((rouz.remote_bomb && rouz.bomb_veh == veh) || (rouz.remote_control && rouz.rc_veh == veh)))
	if(!e->bIsStuck && (e->m_status == STATUS_ABANDONED || e->m_status == STATUS_WRECKED) && !b->bIsBeingPickedUp){
		bool makeStatic = false;
		if(!v->bVehicleColProcessed &&
		   ph->m_vecMoveSpeed.x == 0.0f && ph->m_vecMoveSpeed.y == 0.0f && ph->m_vecMoveSpeed.z == 0.0f &&
		// BUG? m_aSuspensionSpringRatioPrev[3] is checked twice in the game. also, why 3?
		   b->m_aSuspensionSpringRatioPrev[3] != 1.0f)
			makeStatic = true;

		ph->m_vecMoveSpeedAvg = ToPV(VScale(VAdd(PV(ph->m_vecMoveSpeedAvg), PV(ph->m_vecMoveSpeed)), 1.0f/2.0f));
		ph->m_vecTurnSpeedAvg = ToPV(VScale(VAdd(PV(ph->m_vecTurnSpeedAvg), PV(ph->m_vecTurnSpeed)), 1.0f/2.0f));

		// Delegate the test for the bike that barely moves to the C implementation shared with cars
		if(Automobile_IsBarelyMoving(e->m_status == STATUS_WRECKED, VMagSqr(PV(ph->m_vecMoveSpeedAvg)), VMagSqr(PV(ph->m_vecTurnSpeedAvg)), (*Timer_GetTimeStep()), ph->m_fDistanceTravelled,
			false, makeStatic)){
			ph->m_nStaticFrames++;

			if(ph->m_nStaticFrames > 10 || makeStatic)
				if(!CarCtrl_MapCouldMoveInThisArea(MAT(veh)->px, MAT(veh)->py)){
					if(!makeStatic || ph->m_nStaticFrames > 10)
						ph->m_nStaticFrames = 10;

					skipPhysics = true;

					ph->m_vecMoveSpeed = ToPV(V3(0.0f, 0.0f, 0.0f));
					ph->m_vecTurnSpeed = ToPV(V3(0.0f, 0.0f, 0.0f));
				}
		}else
			ph->m_nStaticFrames = 0;
	}

	// Postpone
	for(i = 0; i < 4; i++)
		if(b->m_aGroundPhysical[i]){
			v->bRestingOnPhysical = true;
			if(!World_bForceProcessControl && ENT(b->m_aGroundPhysical[i])->bIsInSafePosition){
				e->bWasPostponed = true;
				return;
			}
		}

	if(v->bRestingOnPhysical){
		skipPhysics = false;
		ph->m_nStaticFrames = 0;
	}

	Bike_VehicleDamage(veh);

	if(skipPhysics){
		e->bHasContacted = false;
		e->bIsInSafePosition = false;
		e->bWasPostponed = false;
		e->bHasHitWall = false;
		ph->m_nCollisionRecords = 0;
		e->bHasCollided = false;
		v->bVehicleColProcessed = false;
		v->bAudioChangingGear = false;
		ph->m_nDamagePieceType = 0;
		ph->m_fDamageImpulse = 0.0f;
		ph->m_pDamageEntity = nil;
		ph->m_vecTurnFriction = ToPV(V3(0.0f, 0.0f, 0.0f));
		ph->m_vecMoveFriction = ToPV(V3(0.0f, 0.0f, 0.0f));
// missing. BUG?
//		m_fTireTemperature = 1.0f;

		if(b->bIsStanding && b->m_fWheelAngle < DEGTORAD(20.0f))
			b->m_fWheelAngle += DEGTORAD(1.0f)*(*Timer_GetTimeStep());
		if(b->bIsStanding){
			float f = Pow(0.97f, (*Timer_GetTimeStep()));
			b->m_fLeanLRAngle2 = b->m_fLeanLRAngle2*f - (General_AsinClamped(Right(veh).z)+DEGTORAD(15.0f))*(1.0f-f);
			b->m_fLeanLRAngle = b->m_fLeanLRAngle2;
		}
	}else{

		// This has to be done if ProcessEntityCollision wasn't called
		if(!v->bVehicleColProcessed){
			CMatrix mat = {0};
			Matrix_Assign(&mat, MAT(veh));
			e->bIsStuck = false;
			e->bHasContacted = false;
			e->bIsInSafePosition = false;
			e->bWasPostponed = false;
			e->bHasHitWall = false;
			ph->m_fDistanceTravelled = 0.0f;
			ph->m_bIsVehicleBeingShifted = false;
			ph->bSkipLineCol = false;
			Physical_ApplyMoveSpeed(Entity_GetPlaceable((CEntity*)veh), ph, *Timer_GetTimeStep());
			Physical_ApplyTurnSpeed(Entity_GetPlaceable((CEntity*)veh), ph, *Timer_GetTimeStep());
			for(i = 0; Physical_CheckCollisionImpl((CEntity*)veh) && i < 5; i++){
				Matrix_Assign(MAT(veh), &mat);
				Physical_ApplyMoveSpeed(Entity_GetPlaceable((CEntity*)veh), ph, *Timer_GetTimeStep());
				Physical_ApplyTurnSpeed(Entity_GetPlaceable((CEntity*)veh), ph, *Timer_GetTimeStep());
			}
			e->bIsInSafePosition = true;
			e->bIsStuck = false;
			Matrix_Destruct(&mat);
		}

		if(!(bBalancedByRider || b->bIsBeingPickedUp || b->bIsStanding)){
			if(Right(veh).z < 0.0f){
				if(v->m_fSteerAngle > -DEGTORAD(25.0f))
					v->m_fSteerAngle -= DEGTORAD(0.5f)*(*Timer_GetTimeStep());
			}else{
				if(v->m_fSteerAngle < DEGTORAD(25.0f))
					v->m_fSteerAngle += DEGTORAD(0.5f)*(*Timer_GetTimeStep());
			}
		}

		// Lean forward speed up
		float savedAirResistance = ph->m_fAirResistance;
		if(e->m_status == STATUS_PLAYER && v->pDriver){
			CAnimBlendAssociation *assoc = RpAnimBlendClumpGetAssociation(ENT(v->pDriver)->m_rwObject, ANIM_BIKE_LEANF);
			if(assoc && assoc->blendAmount > 0.5f &&
			   assoc->currentTime > 0.06f && assoc->currentTime < 0.14f){
				ph->m_fAirResistance *= 0.6f;
				if(v->m_fGasPedal > 0.5f && VDot(PV(ph->m_vecMoveSpeed), Forward(veh)) > 0.25f){
					MoveForce(veh, VScale(Forward(veh), 0.2f*ph->m_fMass*GRAVITY*(*Timer_GetTimeStep())));
					b->bExtraSpeed = true;
				}
			}
		}

		Physical_ProcessControlImpl((CEntity*)veh);
		ph->m_fAirResistance = savedAirResistance;

		Bike_ProcessBuoyancy(veh);

		// Rescale spring ratios, i.e. subtract wheel radius
		for(i = 0; i < 4; i++){
			// Delegate the rescaling of the spring ratio to the C implementation, 0.0 is fully compressed and 1.0 is fully extended
			b->m_aSuspensionSpringRatio[i] = Automobile_PrevSpringRatio(b->m_aSuspensionSpringRatio[i], b->m_aSuspensionSpringLength[i], b->m_aSuspensionLineLength[i]);
		}

		int rnd = 0;
		float fwdSpeed = Abs(VDot(PV(ph->m_vecMoveSpeed), Forward(veh)));
		CVector contactPoints[4];	// relative to model
		CVector contactSpeeds[4];	// speed at contact points
		CVector springDirections[4];	// normalized, in model space

		for(i = 0; i < 4; i++){
			// Set spring under certain circumstances
			if(b->m_wheelStatus[i/2] == WHEEL_STATUS_MISSING)
				b->m_aSuspensionSpringRatio[i] = 1.0f;
			else if(b->m_wheelStatus[i/2] == WHEEL_STATUS_BURST){
				// wheel more bumpy the faster we are
				if(i == BIKESUSP_F1 || i == BIKESUSP_R1)
					rnd = General_GetRandomNumberInRangeInt(0, (uint16)(40*fwdSpeed) + 98) < 100;
				if(rnd){
					b->m_aSuspensionSpringRatio[i] += 0.3f*(b->m_aSuspensionLineLength[i]-b->m_aSuspensionSpringLength[i])/b->m_aSuspensionSpringLength[i];
					if(b->m_aSuspensionSpringRatio[i] > 1.0f)
						b->m_aSuspensionSpringRatio[i] = 1.0f;
				}
			}

			// get points and directions if spring is compressed
			if(b->m_aSuspensionSpringRatio[i] < 1.0f){
				contactPoints[i] = VSub(CV(b->m_aWheelColPoints[i].point), Position(veh));
				springDirections[i] = MatTimes3x3(veh, VSub(CV(colModel->lines[i].p1), CV(colModel->lines[i].p0)));
				springDirections[i] = VNormalise(springDirections[i]);
			}
		}

		b->m_aWheelSkidmarkType[0] = b->m_aWheelSkidmarkType[1] = SKIDMARK_NORMAL;
		b->m_aWheelSkidmarkUnk[0] = b->m_aWheelSkidmarkUnk[1] = false;

		// Make springs push up vehicle
		for(i = 0; i < 4; i++){
			if(b->m_aSuspensionSpringRatio[i] < 1.0f){
				float bias = v->pHandling->fSuspensionBias;
				if(i == BIKESUSP_R1 || i == BIKESUSP_R2)
					bias = 1.0f - bias;

				if(b->m_aWheelColPoints[i].normal.z > 0.35f)
					SpringCollisionAlt(veh, v->pHandling->fSuspensionForceLevel, springDirections[i], contactPoints[i], b->m_aSuspensionSpringRatio[i], bias, &b->m_aWheelColPoints[i]);
				else
					SpringCollision(veh, v->pHandling->fSuspensionForceLevel,
						springDirections[i], contactPoints[i],
						b->m_aSuspensionSpringRatio[i], bias);

				if(b->m_aWheelColPoints[i].surfaceB == SURFACE_GRASS ||
				   b->m_aWheelColPoints[i].surfaceB == SURFACE_MUD_DRY){
					if(i < 2)
						b->m_aWheelSkidmarkType[0] = SKIDMARK_MUDDY;
					else
						b->m_aWheelSkidmarkType[1] = SKIDMARK_MUDDY;
				}else if(b->m_aWheelColPoints[i].surfaceB == SURFACE_SAND ||
				         b->m_aWheelColPoints[i].surfaceB == SURFACE_SAND_BEACH){
					if(i < 2){
						b->m_aWheelSkidmarkType[0] = SKIDMARK_SANDY;
						b->m_aWheelSkidmarkUnk[0] = true;
					}else{
						b->m_aWheelSkidmarkType[1] = SKIDMARK_SANDY;
						b->m_aWheelSkidmarkUnk[1] = true;
					}
				}
			}else{
				contactPoints[i] = MatTimes3x3(veh, CV(colModel->lines[i].p1));
			}
		}

		// Get speed at contact points
		for(i = 0; i < 4; i++){
			contactSpeeds[i] = PointSpeed(veh, contactPoints[i]);
			if(b->m_aGroundPhysical[i]){
				// subtract movement of physical we're standing on
				contactSpeeds[i] = VSub(contactSpeeds[i], PointSpeed(b->m_aGroundPhysical[i], BV(b->m_aGroundOffset[i])));
#ifndef FIX_BUGS
				// this shouldn't be reset because we still need it below
				b->m_aGroundPhysical[i] = nil;
#endif
			}
		}

		CVector normal;
		if(b->m_aSuspensionSpringRatio[0] < 1.0f || b->m_aSuspensionSpringRatio[1] < 1.0f){
			normal = b->m_aSuspensionSpringRatio[0] < 1.0f ? CV(b->m_aWheelColPoints[0].normal) : CV(b->m_aWheelColPoints[1].normal);
			if(normal.z > 0.35f)
				springDirections[0] = VNeg(normal);
			normal = b->m_aSuspensionSpringRatio[1] < 1.0f ? CV(b->m_aWheelColPoints[1].normal) : CV(b->m_aWheelColPoints[0].normal);
			if(normal.z > 0.35f)
				springDirections[1] = VNeg(normal);
		}
		if(b->m_aSuspensionSpringRatio[2] < 1.0f || b->m_aSuspensionSpringRatio[3] < 1.0f){
			normal = b->m_aSuspensionSpringRatio[2] < 1.0f ? CV(b->m_aWheelColPoints[2].normal) : CV(b->m_aWheelColPoints[3].normal);
			if(normal.z > 0.35f)
				springDirections[2] = VNeg(normal);
			normal = b->m_aSuspensionSpringRatio[3] < 1.0f ? CV(b->m_aWheelColPoints[3].normal) : CV(b->m_aWheelColPoints[2].normal);
			if(normal.z > 0.35f)
				springDirections[3] = VNeg(normal);
		}

		// game has dead code here if m_vecMoveSpeed.Magnitude() < 0.01f

		// dampen springs
		for(i = 0; i < 4; i++)
			if(b->m_aSuspensionSpringRatio[i] < 1.0f)
				SpringDampening(veh, v->pHandling->fSuspensionDampingLevel,
					springDirections[i], contactPoints[i], contactSpeeds[i]);

		// Get speed at contact points again
		for(i = 0; i < 4; i++){
			contactSpeeds[i] = PointSpeed(veh, contactPoints[i]);
			if(b->m_aGroundPhysical[i]){
				// subtract movement of physical we're standing on
				contactSpeeds[i] = VSub(contactSpeeds[i], PointSpeed(b->m_aGroundPhysical[i], BV(b->m_aGroundOffset[i])));
				b->m_aGroundPhysical[i] = nil;
			}
		}

		bool gripCheat = true;
		fwdSpeed = VDot(PV(ph->m_vecMoveSpeed), Forward(veh));
		if(!Vehicle_bCheat3)
			gripCheat = false;
		acceleration = Transmission_CalculateDriveAcceleration(&v->pHandling->Transmission, &v->m_fGasPedal, &v->m_nCurrentGear, &v->m_fChangeGearTime, &fwdSpeed, gripCheat);
		acceleration /= ph->m_fForceMultiplier;

		brake = v->m_fBrakePedal * v->pHandling->fBrakeDeceleration * (*Timer_GetTimeStep());
		bool neutralHandling = e->m_status != STATUS_PLAYER && e->m_status != STATUS_PLAYER_REMOTE && (v->pHandling->Flags & HANDLING_NEUTRALHANDLING);
		// Delegate the biases of the wheels to the C implementation
		float wheelBiases[4];
		Bike_WheelBiases(neutralHandling, v->pHandling->fBrakeBias, v->pHandling->fTractionBias, wheelBiases);
		float brakeBiasFront = wheelBiases[0];
		float brakeBiasRear  = wheelBiases[1];
		float tractionBiasFront = wheelBiases[2];
		float tractionBiasRear  = wheelBiases[3];

		// Count how many wheels are touching the ground

		b->m_nWheelsOnGround = 0;
		b->m_nDriveWheelsOnGroundPrev = b->m_nDriveWheelsOnGround;
		b->m_nDriveWheelsOnGround = 0;

		CVector avgNormal = BV(b->m_vecAvgSurfaceNormal);
		for(i = 0; i < 4; i++){
			if(b->m_aSuspensionSpringRatio[i] < 1.0f)
				b->m_aWheelTimer[i] = 4.0f;
			else
				// Delegate the countdown of the timer to the C implementation
				b->m_aWheelTimer[i] = VehicleLogic_DecayToZero(b->m_aWheelTimer[i], (*Timer_GetTimeStep()));

			if(b->m_aWheelTimer[i] > 0.0f){
				b->m_nWheelsOnGround++;
				if(i == BIKESUSP_R1 || i == BIKESUSP_R2)
					b->m_nDriveWheelsOnGround = 1;
				if(b->m_nWheelsOnGround == 1)
					avgNormal = CV(b->m_aWheelColPoints[i].normal);
				else
					avgNormal = VAdd(avgNormal, CV(b->m_aWheelColPoints[i].normal));
			}
		}

		if(b->m_nWheelsOnGround == 0)
			avgNormal = V3(0.0f, 0.0f, 1.0f);
		else{
			avgNormal = VScale(avgNormal, 1.0f/b->m_nWheelsOnGround);
			if(VDot(avgNormal, Up(veh)) < -0.5f)
				avgNormal = VScale(avgNormal, -1.0f);
		}
		b->m_vecAvgSurfaceNormal = ToBV(avgNormal);

		// Find contact points for wheel processing
		int frontLine = b->m_aSuspensionSpringRatio[BIKESUSP_F1] < b->m_aSuspensionSpringRatio[BIKESUSP_F2] ?
			BIKESUSP_F1 : BIKESUSP_F2;
		CVector frontContact = V3(0.0f,
			colModel->lines[BIKESUSP_F1].p0.y,
			colModel->lines[BIKESUSP_F1].p0.z - b->m_aSuspensionSpringRatio[frontLine]*b->m_aSuspensionSpringLength[BIKESUSP_F1] - 0.5f*wheelScale);
		frontContact = MatTimes3x3(veh, frontContact);

		int rearLine = b->m_aSuspensionSpringRatio[BIKESUSP_R1] < b->m_aSuspensionSpringRatio[BIKESUSP_R2] ?
			BIKESUSP_R1 : BIKESUSP_R2;
		CVector rearContact = V3(0.0f,
			colModel->lines[BIKESUSP_R1].p0.y,
			colModel->lines[BIKESUSP_R1].p0.z - b->m_aSuspensionSpringRatio[rearLine]*b->m_aSuspensionSpringLength[BIKESUSP_R1] - 0.5f*wheelScale);
		rearContact = MatTimes3x3(veh, rearContact);

		float traction = 0.004f * b->m_fTraction;
		traction *= v->pHandling->fTractionMultiplier / 4.0f;

		// Turn wheel
		// Delegate the angle of the front wheel to the C implementation
		bool wheelLimitedByGrip = fwdSpeed > 0.01f && b->m_aWheelTimer[BIKESUSP_F1] > 0.0f && b->m_aWheelTimer[BIKESUSP_F2] > 0.0f && e->m_status == STATUS_PLAYER;
		float gripSteer = 0.0f;
		if(wheelLimitedByGrip){
			CColPoint point;
			point.surfaceA = SURFACE_WHEELBASE;
			point.surfaceB = SURFACE_TARMAC;
			gripSteer = SurfaceTable_GetAdhesiveLimit(&point)*4.0f*b->pBikeHandling->fSpeedSteer*traction;
			if(SurfaceTable_GetAdhesionGroup(b->m_aWheelColPoints[rearLine].surfaceB) == ADHESIVE_LOOSE ||
			   SurfaceTable_GetAdhesionGroup(b->m_aWheelColPoints[rearLine].surfaceB) == ADHESIVE_SAND)
				gripSteer *= b->pBikeHandling->fSlipSteer;
		}
		b->m_fWheelAngle = Bike_WheelAngle(e->m_status == STATUS_PLAYER || !b->bIsStanding || b->bIsBeingPickedUp, ph->m_vecMoveSpeed.x, ph->m_vecMoveSpeed.y, v->m_fSteerAngle, b->m_fWheelAngle, b->m_fLeanLRAngle,
			fwdSpeed, e->m_status == STATUS_PLAYER, wheelLimitedByGrip, gripSteer, v->pHandling->fSteeringLock, (*Timer_GetTimeStep()));

		// rouz edit, always turn wheels with remote_control
		if (rouz.remote_control && veh == rouz.rc_veh && e->m_status==STATUS_ABANDONED)
			b->m_fWheelAngle = v->m_fSteerAngle;

		static float fThrust;
		static tWheelState WheelState[2];
		CVector initialMoveSpeed = PV(ph->m_vecMoveSpeed);
		bool rearWheelsFirst = !!(v->pHandling->Flags & HANDLING_REARWHEEL_1ST);

		// Process front wheel - first try

		if(!rearWheelsFirst){
			if(b->m_aWheelTimer[BIKESUSP_F1] > 0.0f || b->m_aWheelTimer[BIKESUSP_F2] > 0.0f){
				// Wheel on ground
				ProcessFrontWheel(veh, false, frontLine, frontContact, traction, brake, brakeBiasFront, tractionBiasFront, bStuckInSand, &fThrust, WheelState);
			}else{
				// Wheel in the air
				b->m_aWheelSpeed[BIKEWHEEL_FRONT] *= 0.95f;
				b->m_aWheelRotation[BIKEWHEEL_FRONT] += b->m_aWheelSpeed[BIKEWHEEL_FRONT];
			}
		}

		// Process rear wheel

		if(b->m_aWheelTimer[BIKESUSP_R1] > 0.0f || b->m_aWheelTimer[BIKESUSP_R2] > 0.0f){
			// Wheel on ground
			float rearBrake;
			float rearTraction;

			CVector wheelFwd = Forward(veh);
			CVector wheelRight = Right(veh);
			// Delegate the wheel axes along the surface to the C implementation
			BikeSurfaceWheelAxes(&wheelFwd, &wheelRight, CV(b->m_aWheelColPoints[rearLine].normal));

#ifdef FIX_BUGS
			// Not sure if this is needed, but brake usually has timestep as a factor
			float handbrakeBrake = 20000.0f * Timer_GetTimeStepFix();
#else
			float handbrakeBrake = 20000.0f;
#endif
			// Delegate the brake and traction of the rear wheel to the C implementation
			int rearGrip = Bike_RearWheelGrip(v->bIsHandbrakeOn, handbrakeBrake, b->m_doingBurnout, b->m_fTireTemperature, v->m_fGasPedal, brake, traction, &rearBrake, &rearTraction);
			if(rearGrip == BIKE_REARGRIP_HANDBRAKE){
				b->m_fTireTemperature = 1.0f;
			}else if(rearGrip == BIKE_REARGRIP_BURNOUT){
				TurnForce(veh, contactPoints[BIKESUSP_R1], VScale(Right(veh), -0.0007f*ph->m_fTurnMass*v->m_fSteerAngle*(*Timer_GetTimeStep())));
			}else if(rearGrip == BIKE_REARGRIP_COLD_TYRES){
				TurnForce(veh, contactPoints[BIKESUSP_R1], VScale(Right(veh), (1.0f-b->m_fTireTemperature)*-0.0007f*ph->m_fTurnMass*v->m_fSteerAngle*(*Timer_GetTimeStep())));
			}

			if(fThrust > 0.0f && brake > 0.0f)
				brake = 0.0f;	// only affects next front wheel. is this intended?
			fThrust = acceleration;
			b->m_aWheelColPoints[rearLine].surfaceA = SURFACE_WHEELBASE;
			// Delegate the adhesion of the wheel to the C implementation
			float adhesionDestab;
			float adhesion = Bike_WheelAdhesion(SurfaceTable_GetAdhesiveLimit(&b->m_aWheelColPoints[rearLine]), rearTraction, b->m_fBrakeDestabilization,
				SurfaceTable_GetAdhesionGroup(b->m_aWheelColPoints[rearLine].surfaceB), e->m_status == STATUS_PLAYER,
				e->m_status == STATUS_PLAYER ? SurfaceTable_GetWetMultiplier(b->m_aWheelColPoints[rearLine].surfaceB) : 1.0f,
				b->m_wheelStatus[BIKEWHEEL_REAR] == WHEEL_STATUS_BURST, &adhesionDestab);
			adhesion = RealisticBikeWheelAdhesion(veh, false, adhesion); // rouz edit (Claude)
			WheelState[BIKEWHEEL_REAR] = b->m_aWheelState[BIKEWHEEL_REAR];
			CVector contactSpeed = PointSpeed(veh, rearContact);
			Vehicle_ProcessBikeWheel(veh, &wheelFwd, &wheelRight,
				&contactSpeed, &rearContact,
				2, fThrust,
				rearBrake*brakeBiasRear,
				adhesion*tractionBiasRear, adhesionDestab,
				BIKEWHEEL_REAR,
				&b->m_aWheelSpeed[BIKEWHEEL_REAR],
				&WheelState[BIKEWHEEL_REAR],
				BIKE_WHEELSPEC_1,
				b->m_wheelStatus[BIKEWHEEL_REAR]);
			if(bStuckInSand && (WheelState[BIKEWHEEL_REAR] == WHEEL_STATE_SPINNING || WheelState[BIKEWHEEL_REAR] == WHEEL_STATE_SKIDDING))
				WheelState[BIKEWHEEL_REAR] = WHEEL_STATE_NORMAL;
		}else{
			// Wheel in the air
			// Delegate the speed of the rear wheel to the C implementation
			b->m_aWheelSpeed[BIKEWHEEL_REAR] = Bike_RearWheelAirSpeed(b->m_aWheelSpeed[BIKEWHEEL_REAR], acceleration, v->bIsHandbrakeOn);
			b->m_aWheelRotation[BIKEWHEEL_REAR] += b->m_aWheelSpeed[BIKEWHEEL_REAR];
		}

		// Delegate the temperature of the tyres to the C implementation
		b->m_fTireTemperature = Automobile_TireTemperature(b->m_fTireTemperature, b->m_doingBurnout && b->m_aWheelState[BIKEWHEEL_REAR] == WHEEL_STATE_SPINNING, (*Timer_GetTimeStep()));

		// Process front wheel - second try

		if(rearWheelsFirst){
			if(b->m_aWheelTimer[BIKESUSP_F1] > 0.0f || b->m_aWheelTimer[BIKESUSP_F2] > 0.0f){
				// Wheel on ground
				ProcessFrontWheel(veh, true, frontLine, frontContact, traction, brake, brakeBiasFront, tractionBiasFront, bStuckInSand, &fThrust, WheelState);
			}else{
				// Wheel in the air
				b->m_aWheelSpeed[BIKEWHEEL_FRONT] *= 0.95f;
				b->m_aWheelRotation[BIKEWHEEL_FRONT] += b->m_aWheelSpeed[BIKEWHEEL_FRONT];
			}
		}

		// Process leaning
		float idleAngle = 0.0f;
		if(v->pDriver){
			CAnimBlendAssociation *assoc = RpAnimBlendClumpGetAssociation(ENT(v->pDriver)->m_rwObject, ANIM_BIKE_READY);
			if(assoc)
				idleAngle = DEGTORAD(10.0f) * assoc->blendAmount;
		}
		// Delegate the lean angle to the C implementation
		float sideAccel = 0.0f;
		if(bBalancedByRider || b->bIsBeingPickedUp){
			CVector avgRight = VCross(Forward(veh), BV(b->m_vecAvgSurfaceNormal));
			avgRight = VNormalise(avgRight);
			b->m_vecAvgSurfaceRight = ToBV(avgRight);
			if(b->m_nWheelsOnGround != 0)
				sideAccel = VDot(VSub(PV(ph->m_vecMoveSpeed), initialMoveSpeed), avgRight);
		}
		b->m_fLeanLRAngle2 = Bike_LeanAngle(bBalancedByRider || b->bIsBeingPickedUp, b->bIsStanding, b->m_nWheelsOnGround, v->m_fSteerAngle, v->pHandling->fSteeringLock, sideAccel,
			b->m_wheelStatus[BIKEWHEEL_FRONT] == WHEEL_STATUS_BURST, b->pBikeHandling->fMaxLean, b->pBikeHandling->fDesLean, idleAngle, Right(veh).z, b->m_fLeanLRAngle2, GRAVITY, (*Timer_GetTimeStep()));
		b->m_fLeanLRAngle = b->m_fLeanLRAngle2;

		// Destabilize steering when braking
		if((b->m_aSuspensionSpringRatio[BIKESUSP_F1] < 1.0f || b->m_aSuspensionSpringRatio[BIKESUSP_F2] < 1.0f) &&
		   v->m_fBrakePedal - v->m_fGasPedal > 0.9f &&
		   fwdSpeed > 0.02f &&
		   !v->bIsHandbrakeOn){
			// Delegate the destabilisation to the C implementation
			b->m_fBrakeDestabilization = Bike_BrakeDestabilization(b->m_fBrakeDestabilization, General_GetRandomNumberInRangeFloat(0.5f, 1.0f), (*Timer_GetTimeStep()));
			TurnForce(veh, contactPoints[BIKESUSP_R1],
				VScale(Right(veh), Bike_BrakeDestabForce(ph->m_fTurnMass, b->m_fBrakeDestabilization, fwdSpeed, b->m_aSuspensionSpringRatio[BIKESUSP_R1] < 1.0f || b->m_aSuspensionSpringRatio[BIKESUSP_R2] < 1.0f)*(*Timer_GetTimeStep())));
		}else
			b->m_fBrakeDestabilization = 0.0f;

		// Update wheel positions from suspension
		// Delegate the heights of the wheels to the C implementation
		b->m_aWheelPosition[BIKEWHEEL_FRONT] = Automobile_WheelPosition(colModel->lines[frontLine].p0.z, b->m_aSuspensionSpringRatio[frontLine], b->m_aSuspensionSpringLength[frontLine], false, b->m_aWheelPosition[BIKEWHEEL_FRONT]);
		b->m_aWheelPosition[BIKEWHEEL_REAR] = Automobile_WheelPosition(colModel->lines[rearLine].p0.z, b->m_aSuspensionSpringRatio[rearLine], b->m_aSuspensionSpringLength[rearLine], false, b->m_aWheelPosition[BIKEWHEEL_REAR]);

		for(i = 0; i < 2; i++)
			b->m_aWheelState[i] = WheelState[i];
		// never spin when moving backwards
		if(v->m_fGasPedal < 0.0f && b->m_aWheelState[BIKEWHEEL_REAR] == WHEEL_STATE_SPINNING)
			b->m_aWheelState[BIKEWHEEL_REAR] = WHEEL_STATE_NORMAL;

		// Process horn

		if(e->m_status != STATUS_PLAYER){
#ifdef FIX_BUGS
			if(!IsAlarmOn(veh))
#endif
				Bike_ReduceHornCounter(veh);
		}else{
#ifdef FIX_BUGS
			if(!IsAlarmOn(veh))
#endif
			{
				if(Pad_GetHorn(Pad_GetPad(0)))
					v->m_nCarHornTimer = 1;
				else
					v->m_nCarHornTimer = 0;
			}
		}
	}

	if(v->m_fHealth < 250.0f && e->m_status != STATUS_WRECKED){
		// Car is on fire

		CVector damagePos, fireDir;

		// move fire forward if in first person
		if(veh == FindPlayerVehicle() && Camera_GetLookingForwardFirstPerson()){
			damagePos = V3(0.0f, 1.2f, -0.4f);
			fireDir = V3(0.0f, 0.0f, General_GetRandomNumberInRangeFloat(0.01125f, 0.09f));
		}else{
			damagePos = BikeModelInfo(veh)->m_positions[CAR_POS_BACKSEAT];
			damagePos.z -= 0.3f;
			fireDir = VScale(Right(veh), General_GetRandomNumberInRangeFloat(0.02025f, 0.09f));
			fireDir = VSub(fireDir, VScale(Forward(veh), General_GetRandomNumberInRangeFloat(0.02025f, 0.18f)));
			fireDir.z = General_GetRandomNumberInRangeFloat(0.00225f, 0.018f);
		}

		damagePos = MatTimes(veh, damagePos);
		AddParticle(PARTICLE_CARFLAME, damagePos, fireDir, 0.9f);

		AddParticle(PARTICLE_ENGINE_SMOKE2, damagePos, V3(0.0f, 0.0f, 0.0f), 0.5f);

		damagePos.x += General_GetRandomNumberInRangeFloat(-0.5625f, 0.5625f),
		damagePos.y += General_GetRandomNumberInRangeFloat(-0.5625f, 0.5625f),
		damagePos.z += General_GetRandomNumberInRangeFloat(0.5625f, 2.25f);
		AddParticle(PARTICLE_CARFLAME_SMOKE, damagePos, V3(0.0f, 0.0f, 0.0f), 0.0f);

		// Blow up car after 5 seconds
		b->m_fFireBlowUpTimer += Timer_GetTimeStepInMilliseconds();
		if(b->m_fFireBlowUpTimer > 5000.0f)
			Bike_BlowUpCar(veh, b->m_pSetOnFireEntity);
	}else
		b->m_fFireBlowUpTimer = 0.0f;

	Vehicle_ProcessDelayedExplosion(veh);

	// Find out how much to shake the pad depending on suspension and ground surface

	float suspShake = 0.0f;
	float surfShake = 0.0f;
	float speedsq = VMagSqr(PV(ph->m_vecMoveSpeed));
	for(i = 0; i < 4; i++){
		float suspChange = b->m_aSuspensionSpringRatioPrev[i] - b->m_aSuspensionSpringRatio[i];
		if(suspChange > 0.3f && (i == BIKESUSP_F1 || i == BIKESUSP_R1) && speedsq > 0.04f){
			if(e->m_status == STATUS_PLAYER || e->m_status == STATUS_PHYSICS){
#ifdef FIX_BUGS
				// only two wheels but 4 suspensions
				if(b->m_wheelStatus[i/2] == WHEEL_STATUS_BURST)
#else
				if(b->m_wheelStatus[i] == WHEEL_STATUS_BURST)
#endif
					DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_JUMP_2, suspChange);
				else
					DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_JUMP, suspChange);
				if(suspChange > suspShake)
					suspShake = suspChange;
			}
		}

		if(veh == FindPlayerVehicle()){
			// Delegate the shake from the surface to the C implementation
			surfShake = Bike_SurfaceShake(b->m_aWheelColPoints[i].surfaceB, surfShake);

// BUG: this only observes one of the wheels
			Camera_SetVehicleSuspenHigh(General_AbsAbove(suspChange, 0.05f));
		}

		b->m_aSuspensionSpringRatioPrev[i] = b->m_aSuspensionSpringRatio[i];
		b->m_aSuspensionSpringRatio[i] = 1.0f;
	}

	// Shake pad

	if((suspShake > 0.0f || surfShake > 0.0f) && e->m_status == STATUS_PLAYER){
		float speed = VMagSqr(PV(ph->m_vecMoveSpeed));
		if(speed > SQR(0.1f)){
			speed = Sqrt(speed);
			if(suspShake > 0.0f){
				uint8 freq = Automobile_PadShakeFrequency(suspShake, speed, ph->m_fMass, 100.0f, 250.0f);
				Pad_StartShake(Pad_GetPad(0), 20000.0f*(*Timer_GetTimeStep())/freq, freq);
			}else{
				uint8 freq = Automobile_PadShakeFrequency(surfShake, speed, ph->m_fMass, 40.0f, 150.0f);
				Pad_StartShake(Pad_GetPad(0), 5000.0f*(*Timer_GetTimeStep())/freq, freq);
			}
		}
	}

	v->bVehicleColProcessed = false;
	v->bAudioChangingGear = false;

	if(!v->bWarnedPeds)
		CarCtrl_ScanForPedDanger(veh);

	if(ph->bInfiniteMass){
		ph->m_vecMoveSpeed = ToPV(V3(0.0f, 0.0f, 0.0f));
		ph->m_vecTurnSpeed = ToPV(V3(0.0f, 0.0f, 0.0f));
		ph->m_vecMoveFriction = ToPV(V3(0.0f, 0.0f, 0.0f));
		ph->m_vecTurnFriction = ToPV(V3(0.0f, 0.0f, 0.0f));
	}else if(!skipPhysics &&
	         (acceleration == 0.0f && brake == 0.0f || e->m_status == STATUS_WRECKED)){
		// Delegate the check that the vehicle is nearly still to the C implementation
		if(VehicleLogic_AllSpeedsBelow(ph->m_vecMoveSpeed.x, ph->m_vecMoveSpeed.y, ph->m_vecMoveSpeed.z, 0.005f)){
			ph->m_vecMoveSpeed = ToPV(V3(0.0f, 0.0f, 0.0f));
			ph->m_vecTurnSpeed.z = 0.0f;
		}
	}

	// Balance bike
	if(bBalancedByRider || b->bIsBeingPickedUp || b->bIsStanding){
		float onSideness = VDot(Right(veh), BV(b->m_vecAvgSurfaceNormal));
		// Delegate the limit to the C implementation
		onSideness = VehicleLogic_ClampValue(onSideness, -1.0f, 1.0f);
		CVector worldCOM = MatTimes3x3(veh, PV(ph->m_vecCentreOfMass));
		// Keep bike upright
		if(bBalancedByRider){
			if (b->m_nWheelsOnGround || rouz.clean_bike_backflips==0)	// rouz edit, allows flying upside down
				TurnForce(veh, VScale(Up(veh), -0.07f*onSideness*ph->m_fTurnMass*(*Timer_GetTimeStep())), VAdd(worldCOM, Right(veh)));
			b->bIsStanding = false;
		}else
			TurnForce(veh, VScale(Up(veh), -0.1f*onSideness*ph->m_fTurnMass*(*Timer_GetTimeStep())), VAdd(worldCOM, Right(veh)));

		// Wheelie/Stoppie stabilization
		if(e->m_status == STATUS_PLAYER){
			if(b->m_aWheelTimer[BIKESUSP_F1] == 0.0f && b->m_aWheelTimer[BIKESUSP_F2] == 0.0f && Forward(veh).z > 0.0 &&
			   !(b->m_aWheelTimer[BIKESUSP_R1] == 0.0f && b->m_aWheelTimer[BIKESUSP_R2] == 0.0f)){
				// Wheelie
				// Delegate the strength of the stabilisation to the C implementation
				float wheelieStab = Bike_WheelieStabilisation(b->pBikeHandling->fWheelieAng, Forward(veh).z, b->pBikeHandling->fWheelieStabMult, VMag(PV(ph->m_vecMoveSpeed)));
				TurnForce(veh, VScale(Up(veh), 0.5f*(*Timer_GetTimeStep())*wheelieStab*ph->m_fTurnMass), VAdd(worldCOM, Forward(veh)));
				TurnForce(veh, VScale(Right(veh), 0.5f*(*Timer_GetTimeStep())*b->m_fWheelAngle*b->pBikeHandling->fWheelieSteer*ph->m_fTurnMass), VAdd(worldCOM, Forward(veh)));
			}else if(b->m_aWheelTimer[BIKESUSP_R1] == 0.0f && b->m_aWheelTimer[BIKESUSP_R2] == 0.0f && Forward(veh).z < 0.0 &&
			         !(b->m_aWheelTimer[BIKESUSP_F1] == 0.0f && b->m_aWheelTimer[BIKESUSP_F2] == 0.0f)){
				// Stoppie
				float speed = VMag(PV(ph->m_vecMoveSpeed));
				// Delegate the strength of the stabilisation to the C implementation
				float stoppieStab = Bike_StoppieStabilisation(b->pBikeHandling->fStoppieAng, Forward(veh).z, b->pBikeHandling->fStoppieStabMult, speed);
				TurnForce(veh, VScale(Up(veh), 0.5f*(*Timer_GetTimeStep())*stoppieStab*ph->m_fTurnMass), VAdd(worldCOM, Forward(veh)));
				TurnForce(veh, VScale(Right(veh), 0.5f*General_MinFloat(5.0f*speed,1.0f)*(*Timer_GetTimeStep())*b->m_fWheelAngle*b->pBikeHandling->fWheelieSteer*ph->m_fTurnMass), VAdd(worldCOM, Forward(veh)));
			}
		}
	}
}

void
Bike_Teleport(CVehicle *veh, const CVector *pos)
{
	CMatrix *m = MAT(veh);
	CPhysicalData *ph = PHYS(veh);

	World_Remove((CEntity*)veh);

	m->px = pos->x;
	m->py = pos->y;
	m->pz = pos->z;
	Placeable_SetOrientation(Entity_GetPlaceable((CEntity*)veh), 0.0f, 0.0f, 0.0f);
	ph->m_vecMoveSpeed = ToPV(V3(0.0f, 0.0f, 0.0f));
	ph->m_vecTurnSpeed = ToPV(V3(0.0f, 0.0f, 0.0f));

	Bike_ResetSuspensionOf(veh);

	World_Add((CEntity*)veh);
}

// CCoronas::RegisterCorona with the arguments the bike lights always use
static void
BikeCorona(CVehicle *veh, uint32 offset, uint8 r, uint8 g, uint8 b, uint8 a, CVector pos, float size, float dist, uint8 type, uint8 streak, float angle)
{
	Coronas_RegisterCoronaTypeNear((uint32)(uintptr)veh + offset, r, g, b, a, &pos, size, dist, type, CORONA_FLARE_NONE, CORONA_REFLECTION_ON,
		CORONA_LOSCHECK_OFF, streak, angle, false, 1.5f);
}

static void
BikeCoronaCoors(CVehicle *veh, uint32 offset, CVector pos, float dist, float angle)
{
	Coronas_UpdateCoronaCoors((uint32)(uintptr)veh + offset, &pos, dist, angle);
}

// m_leanMatrix * v
static CVector
LeanTimes(CBikeData *b, CVector v)
{
	return VectorMath_MatrixTimesVector((const float (*)[4])b->m_leanMatrix.f, v);
}

// The right row of the lean matrix
static CVector
LeanRight(CBikeData *b)
{
	return V3(b->m_leanMatrix.rx, b->m_leanMatrix.ry, b->m_leanMatrix.rz);
}

// Attaches the matrix to a node frame and returns the frame's position
static CVector
NodeAttach(CMatrix *mat, void *node)
{
	Matrix_Attach(mat, RwFrameGetMatrix((RwFrame*)node), false);
	return V3(mat->px, mat->py, mat->pz);
}

// Puts the position back after a SetRotate and writes the node frame
static void
NodeUpdate(CMatrix *mat, CVector pos)
{
	mat->px = pos.x;
	mat->py = pos.y;
	mat->pz = pos.z;
	Matrix_UpdateRW(mat);
}

// CollisionVector_FromNative
static CollisionVector3
ToCV(CVector v)
{
	CollisionVector3 c = { v.x, v.y, v.z };
	return c;
}

void
Bike_PreRender(CVehicle *veh)
{
	int i;
	CEntityData *e = ENT(veh);
	CPhysicalData *ph = PHYS(veh);
	CVehicleData *v = VEH(veh);
	CBikeData *b = BIKE(veh);
	VehicleModelInfoC *mi = BikeModelInfo(veh);
	const CVector *camPos = Camera_GetPositionPtr();
	float lodMult = Camera_GetLODDistMultiplier();
	CColModel *colModel = EntityColModel(veh);

	// Rear wheel smoke and skidmarks
	if(b->m_aWheelState[BIKEWHEEL_REAR] != WHEEL_STATE_NORMAL &&
	   b->m_aWheelColPoints[BIKESUSP_R2].surfaceB != SURFACE_WATER && b->m_aWheelTimer[BIKESUSP_R2] > 0.0f){
		static float smokeSize = 0.2f;
		CVector groundPos = CV(b->m_aWheelColPoints[BIKESUSP_R2].point);
		if(b->m_aSuspensionSpringRatioPrev[BIKESUSP_R1] < 1.0f)
			groundPos = VScale(VAdd(groundPos, CV(b->m_aWheelColPoints[BIKESUSP_R1].point)), 0.5f);
		// Delegate the offset of the smoke to the C implementation
		groundPos = VAdd(groundPos, VScale(Right(veh), Bike_LeanSmokeOffset(b->m_fLeanLRAngle, colModel->boundingBox.min.z)));
		AddParticle(PARTICLE_RUBBER_SMOKE, VAdd(groundPos, V3(0.0f, 0.0f, 0.25f)), V3(0.0f, 0.0f, 0.0f), smokeSize);

		Skidmarks_RegisterOneType((uintptr)veh, &groundPos, Forward(veh).x, Forward(veh).y,
			b->m_aWheelSkidmarkType[BIKEWHEEL_REAR], &b->m_aWheelSkidmarkBloody[BIKEWHEEL_REAR]);

		if(b->m_aWheelState[BIKEWHEEL_REAR] == WHEEL_STATE_SPINNING &&
		   (SurfaceTable_GetAdhesionGroup(b->m_aWheelColPoints[BIKESUSP_R2].surfaceB) == ADHESIVE_HARD ||
		    SurfaceTable_GetAdhesionGroup(b->m_aWheelColPoints[BIKESUSP_R2].surfaceB) == ADHESIVE_ROAD)){
			AddParticle(PARTICLE_BURNINGRUBBER_SMOKE, VAdd(groundPos, V3(0.0f, 0.0f, 0.25f)), V3(0.0f, 0.0f, 0.0f), 0.0f);
			AddParticle(PARTICLE_BURNINGRUBBER_SMOKE, VAdd(groundPos, V3(0.0f, 0.0f, 0.25f)), V3(0.0f, 0.0f, 0.05f), 0.0f);
		}
	}else if(b->m_aWheelSkidmarkBloody[BIKEWHEEL_REAR] || b->m_aWheelSkidmarkUnk[BIKEWHEEL_REAR]){
		CVector groundPos = CV(b->m_aWheelColPoints[BIKESUSP_R2].point);
		// Delegate the offset of the smoke to the C implementation
		groundPos = VAdd(groundPos, VScale(Right(veh), Bike_LeanSmokeOffset(b->m_fLeanLRAngle, colModel->boundingBox.min.z)));

		Skidmarks_RegisterOneType((uintptr)veh, &groundPos, Forward(veh).x, Forward(veh).y,
			b->m_aWheelSkidmarkType[BIKEWHEEL_REAR], &b->m_aWheelSkidmarkBloody[BIKEWHEEL_REAR]);
	}

	// Turn lights on/off
	// Delegate the state of the lights to the C implementation
	bool shouldLightsBeOn = VehicleLogic_ShouldLightsBeOn(Clock_GetHours(), Clock_GetMinutes(), e->m_randomSeed, Weather_Foggyness, Weather_WetRoads);
	v->bLightsOn = VehicleLogic_NextLightsState(shouldLightsBeOn, v->bLightsOn, e->m_status == STATUS_WRECKED, e->m_status == STATUS_ABANDONED,
		General_ManhattanAbove(camPos->x - MAT(veh)->px, camPos->y - MAT(veh)->py, 100.0f));

	// Actually render the lights
	bool alarmOn, alarmOff;
	// Delegate the flashing of the alarm to the C implementation
	VehicleLogic_AlarmFlash(IsAlarmOn(veh), (*Timer_GetTimeInMilliseconds()), &alarmOn, &alarmOff);
	if(v->bEngineOn && v->bLightsOn || alarmOn || alarmOff){
		Bike_CalculateLeanMatrixOf(veh);
		CVector lookVector = VSub(Position(veh), *camPos);
		float camDist = VMag(lookVector);
		if(camDist != 0.0f)
			lookVector = VScale(lookVector, 1.0f/camDist);
		else
			lookVector = V3(1.0f, 0.0f, 0.0f);

		// 1.0 if directly behind car, -1.0 if in front
		float behindness = VDot(lookVector, Forward(veh));
		// 0.0 if behind car, PI if in front
		// Delegate the angle of the view to the C implementation
		float angle = Bike_ViewAngle(behindness);

		// Headlight
		CVector headLightPos = mi->m_positions[CAR_POS_HEADLIGHTS];
		CVector light;
		if(e->m_modelIndex == 152){	// this is the bobcat in VC, but we don't want that effect anyway
			// Rotate the headlight with the handlebars
			float rot[4][4], mat[4][4];
			MatrixMath_SetUnity(rot);
			MatrixMath_SetRotateZOnly(rot, b->m_fWheelAngle);
			MatrixMath_Multiply(mat, (const float (*)[4])b->m_leanMatrix.f, (const float (*)[4])rot);
			light = VectorMath_MatrixTimesVector((const float (*)[4])mat, headLightPos);
		}else
			light = LeanTimes(b, headLightPos);
		if(behindness < 0.0f){
			// In front of bike
			// Delegate the glow of the headlight to the C implementation
			float intensity, size;
			VehicleLogic_HeadlightGlow(behindness, &intensity, &size);

			if(behindness < -0.97f && camDist < 30.0f){
				// Directly in front and not too far away
				if(v->pHandling->Flags & HANDLING_HALOGEN_LIGHTS)
					BikeCorona(veh, 6, 150, 150, 195, 255, light, 1.2f, 45.0f*lodMult, CORONA_TYPE_HEADLIGHT, CORONA_STREAK_OFF, angle);
				else
					BikeCorona(veh, 6, 160, 160, 140, 255, light, 1.2f, 45.0f*lodMult, CORONA_TYPE_HEADLIGHT, CORONA_STREAK_OFF, angle);
			}

			if(alarmOff){
				BikeCorona(veh, 0, 0, 0, 0, 0, light, size, 0.0f, CORONA_TYPE_STREAK, CORONA_STREAK_ON, angle);
			}else{
				if(v->pHandling->Flags & HANDLING_HALOGEN_LIGHTS)
					BikeCorona(veh, 1, 190*intensity, 190*intensity, 255*intensity, 255, light, size, 50.0f*lodMult, CORONA_TYPE_STREAK, CORONA_STREAK_ON, angle);
				else
					BikeCorona(veh, 1, 210*intensity, 210*intensity, 195*intensity, 255, light, size, 50.0f*lodMult, CORONA_TYPE_STREAK, CORONA_STREAK_ON, angle);
			}
		}else{
			BikeCoronaCoors(veh, 0, light, 50.0f*lodMult, angle);
		}

		// bright light
		BrightLights_RegisterOneLegacy(light, Up(veh), Right(veh), Forward(veh), v->pHandling->FrontLights + BRIGHTLIGHT_FRONT, 0, 0, 0);

		// Taillight
		CVector tailLightPos = mi->m_positions[CAR_POS_TAILLIGHTS];
		light = LeanTimes(b, tailLightPos);

		// Taillight corona
		if(behindness > 0.0f){
			// Behind car
			// Delegate the glow of the taillight to the C implementation
			float intensity, size;
			Bike_TailLightGlow(behindness, v->m_fGasPedal >= 0.0f && v->m_fBrakePedal > 0.0f, &intensity, &size);

			if(v->m_fGasPedal < 0.0f){
				// reversing
				// no lights in this case
			}else{
				if(alarmOff)
					BikeCorona(veh, 14, 0, 0, 0, 0, light, size, 0.0f, CORONA_TYPE_STREAK, CORONA_STREAK_ON, angle);
				else
					BikeCorona(veh, 14, 128*intensity, 0, 0, 255, light, size, 50.0f*lodMult, CORONA_TYPE_STREAK, CORONA_STREAK_ON, angle);
			}
		}else{
			BikeCoronaCoors(veh, 14, light, 50.0f*lodMult, angle);
		}

		// bright light
		BrightLights_RegisterOneLegacy(light, Up(veh), Right(veh), Forward(veh), v->pHandling->RearLights + BRIGHTLIGHT_REAR, 0, 0, 0);

		// Light shadows
		if(!alarmOff){
			CVector pos = Position(veh);
			// Normalise the forward direction in 2D like CVector2D::Normalise
			float fwdX = Forward(veh).x, fwdY = Forward(veh).y;
			float sq = fwdX*fwdX + fwdY*fwdY;
			if(sq > 0.0f){
				float invsqrt = RecipSqrt(sq);
				fwdX *= invsqrt;
				fwdY *= invsqrt;
			}else
				fwdX = 1.0f;
			float f = headLightPos.y + 6.0f;
			pos = VAdd(pos, V3(f*fwdX, f*fwdY, 2.0f));
			Shadows_StoreCarLightShadow(veh, (uintptr)veh + 22, gpShadowExplosionTex, &pos,
				7.0f*fwdX, 7.0f*fwdY, 3.5f*fwdY, -3.5f*fwdX, 45, 45, 45, 7.0f);

			f = (tailLightPos.y - 2.5f) - (headLightPos.y + 6.0f);
			pos = VAdd(pos, V3(f*fwdX, f*fwdY, 0.0f));
			Shadows_StoreCarLightShadow(veh, (uintptr)veh + 25, gpShadowExplosionTex, &pos,
				3.0f, 0.0f, 0.0f, -3.0f, 35, 0, 0, 4.0f);
		}

		// Point lights for the player's bike
		if(veh == (CVehicle*)FindPlayerVehicle() && !alarmOff){
			CPhysicalData *pph = PHYS(FindPlayerVehicle());
			PointLights_AddLightLegacy(POINTLIGHTS_LIGHT_DIRECTIONAL, Position(veh), Forward(veh),
				20.0f, 1.0f, 1.0f, 1.0f,
				pph->m_vecMoveSpeed.x*pph->m_vecMoveSpeed.x + pph->m_vecMoveSpeed.y*pph->m_vecMoveSpeed.y < SQR(0.45f) ? POINTLIGHTS_FOG_NORMAL : POINTLIGHTS_FOG_NONE,
				false);
			CVector pos = VSub(Position(veh), VScale(Forward(veh), 4.0f));
			if(v->m_fBrakePedal > 0.0f)
				PointLights_AddLightLegacy(POINTLIGHTS_LIGHT_POINT, pos, V3(0.0f, 0.0f, 0.0f),
					10.0f, 1.0f, 0.0f, 0.0f,
					POINTLIGHTS_FOG_NONE, false);
			else
				PointLights_AddLightLegacy(POINTLIGHTS_LIGHT_POINT, pos, V3(0.0f, 0.0f, 0.0f),
					7.0f, 0.6f, 0.0f, 0.0f,
					POINTLIGHTS_FOG_NONE, false);
		}
	}else if(e->m_status != STATUS_ABANDONED && e->m_status != STATUS_WRECKED){
		// Lights off
		Bike_CalculateLeanMatrixOf(veh);

		CVector tailLightPos = mi->m_positions[CAR_POS_TAILLIGHTS];
		CVector light = LeanTimes(b, tailLightPos);

		if(v->m_fBrakePedal > 0.0f || v->m_fGasPedal < 0.0f){
			CVector lookVector = VNormalise(VSub(Position(veh), *camPos));
			float behindness = VDot(lookVector, Forward(veh));
			if(behindness > 0.0f){
				if(v->m_fGasPedal < 0.0f){
					// reversing
					// no lights in this case
				}else{
					// braking
					BikeCorona(veh, 14, 120, 0, 0, 255, light, 1.2f, 50.0f*lodMult, CORONA_TYPE_STAR, CORONA_STREAK_ON, 0.0f);
					BrightLights_RegisterOneLegacy(light, Up(veh), Right(veh), Forward(veh), v->pHandling->RearLights + BRIGHTLIGHT_REAR, 0, 0, 0);
				}
			}else{
				BikeCoronaCoors(veh, 14, light, 50.0f*lodMult, 0.0f);
			}
		}else{
			BikeCoronaCoors(veh, 14, light, 50.0f*lodMult, 0.0f);
		}
	}

	// Wheel particles
	float fwdSpeed = VDot(PV(ph->m_vecMoveSpeed), Forward(veh))*180.0f;
	int drawParticles = General_AbsBelow(fwdSpeed, 90.0f);
	int susp = BIKESUSP_F1;
	for(i = 0; i < 2; i++){
		if(i == BIKEWHEEL_REAR)
			susp = BIKESUSP_R1;

		// Sparks for friction of burst wheels
		// Delegate the number of sparks to the C implementation
		int sparkCount = Bike_BurstWheelSparkCount(VMagSqr(PV(ph->m_vecMoveSpeed)), b->m_aWheelColPoints[susp].surfaceB);
		if(b->m_wheelStatus[i] == WHEEL_STATUS_BURST && b->m_aSuspensionSpringRatioPrev[susp] < 1.0f && sparkCount > 0){
			CVector normal = CV(b->m_aWheelColPoints[susp].normal);
			CVector normalSpeed = VScale(normal, VDot(normal, PV(ph->m_vecMoveSpeed)));
			CVector frictionSpeed = VSub(PV(ph->m_vecMoveSpeed), normalSpeed);
			CVector sparkDir = VScale(frictionSpeed, 0.25f);
			for(int k = 0; k < sparkCount; k++)
				AddParticle(PARTICLE_SPARK_SMALL, CV(b->m_aWheelColPoints[susp].point), sparkDir, 0.0f);
		}else if(b->m_aSuspensionSpringRatioPrev[i] < 1.0f &&
		         (fwdSpeed > 0.2f || b->m_aWheelState[i] == WHEEL_STATE_SPINNING)){
			if(b->m_aWheelColPoints[susp].surfaceB == SURFACE_GRASS ||
			   b->m_aWheelColPoints[susp].surfaceB == SURFACE_MUD_DRY ||
			   b->m_aWheelColPoints[susp].surfaceB == SURFACE_SAND ||
			   b->m_aWheelColPoints[susp].surfaceB == SURFACE_SAND_BEACH)
				Bike_AddWheelDirtAndWater(veh, &b->m_aWheelColPoints[susp], drawParticles);
		}
	}

	Bike_AddDamagedVehicleParticles(veh);
	Shadows_StoreShadowForVehicle(veh, VEH_SHD_TYPE_BIKE);

	CMatrix mat;
	mat.m_attachment = nil;
	mat.m_hasRwMatrix = false;
	CVector pos;

	// Wheel rotation
	// Delegate the direction of the wheel to the C implementation
	float steerXY[2];
	Automobile_SteerForward(v->m_fSteerAngle, steerXY);
	CVector frontWheelFwd = MatTimes3x3(veh, V3(steerXY[0], steerXY[1], 0.0f));
	CVector rearWheelFwd = Forward(veh);
	if(b->m_aWheelTimer[BIKESUSP_F1] > 0.0f || b->m_aWheelTimer[BIKESUSP_F2] > 0.0f){
		// Delegate the lower ratio to the C implementation
		float springRatio = General_MinFloat(b->m_aSuspensionSpringRatioPrev[BIKESUSP_F1], b->m_aSuspensionSpringRatioPrev[BIKESUSP_F2]);
		CVector contactPoint = V3(0.0f,
			(colModel->lines[BIKESUSP_F1].p0.y - colModel->lines[BIKESUSP_F2].p0.y)/2.0f,
			Bike_WheelContactZ(colModel->lines[BIKESUSP_F1].p0.z, b->m_aSuspensionSpringLength[BIKESUSP_F1], springRatio, mi->m_wheelScale));
		CVector contactSpeed = PointSpeed(veh, contactPoint);
		// Why is wheel state always normal?
		b->m_aWheelSpeed[BIKEWHEEL_FRONT] = Vehicle_ProcessWheelRotationOf(veh, WHEEL_STATE_NORMAL, &frontWheelFwd, &contactSpeed, 0.5f*mi->m_wheelScale);
		b->m_aWheelRotation[BIKEWHEEL_FRONT] += b->m_aWheelSpeed[BIKEWHEEL_FRONT];
	}
	if(b->m_aWheelTimer[BIKESUSP_R1] > 0.0f || b->m_aWheelTimer[BIKESUSP_R2] > 0.0f){
		// Delegate the lower ratio to the C implementation
		float springRatio = General_MinFloat(b->m_aSuspensionSpringRatioPrev[BIKESUSP_R1], b->m_aSuspensionSpringRatioPrev[BIKESUSP_R2]);
		CVector contactPoint = V3(0.0f,
			(colModel->lines[BIKESUSP_R1].p0.y - colModel->lines[BIKESUSP_R2].p0.y)/2.0f,
			Bike_WheelContactZ(colModel->lines[BIKESUSP_R1].p0.z, b->m_aSuspensionSpringLength[BIKESUSP_R1], springRatio, mi->m_wheelScale));
		CVector contactSpeed = PointSpeed(veh, contactPoint);
		b->m_aWheelSpeed[BIKEWHEEL_REAR] = Vehicle_ProcessWheelRotationOf(veh, b->m_aWheelState[BIKEWHEEL_REAR], &rearWheelFwd, &contactSpeed, 0.5f*mi->m_wheelScale);
		b->m_aWheelRotation[BIKEWHEEL_REAR] += b->m_aWheelSpeed[BIKEWHEEL_REAR];
	}

	// Front fork
	if(b->m_aBikeNodes[BIKE_FORKS_FRONT]){
		pos = NodeAttach(&mat, b->m_aBikeNodes[BIKE_FORKS_FRONT]);

		// Make rotation matrix with front fork as axis
		float rot[4][4];
		MatrixMath_SetUnity(rot);
		// Delegate the direction of the fork to the C implementation
		float forkY, forkZ;
		Bike_ForkAxis(mi->m_bikeSteerAngle, &forkY, &forkZ);
		CVector forkAxis = VNormalise(V3(0.0f, forkY, forkZ));	// as if that's not already the case
		CQuaternion quat;
		QuaternionVectorRef axis = { &forkAxis.x, &forkAxis.y, &forkAxis.z };
		Quaternion_SetAxisAngle(&quat, axis, -b->m_fWheelAngle);
		// The RW right, up and at rows are the right, forward and up rows of the matrix
		QuaternionMatrixOut out = {
			{ &rot[0][0], &rot[0][1], &rot[0][2] },
			{ &rot[1][0], &rot[1][1], &rot[1][2] },
			{ &rot[2][0], &rot[2][1], &rot[2][2] } };
		Quaternion_GetMatrix(&quat, out);

		// Transform fork
		memcpy(mat.f, rot, sizeof(rot));
		NodeUpdate(&mat, pos);

		if(b->m_aBikeNodes[BIKE_HANDLEBARS]){
			// Transform handle
			pos = NodeAttach(&mat, b->m_aBikeNodes[BIKE_HANDLEBARS]);
			if(e->m_status == STATUS_ABANDONED || e->m_status == STATUS_WRECKED)
				memcpy(mat.f, rot, sizeof(rot));
			else
				MatrixMath_SetTranslate(mat.f, pos.x, pos.y, pos.z);
			NodeUpdate(&mat, pos);
		}
	}

	// Rear fork
	if(b->m_aBikeNodes[BIKE_FORKS_REAR]){
		pos = NodeAttach(&mat, b->m_aBikeNodes[BIKE_FORKS_REAR]);
		// Delegate the angle of the rear fork to the C implementation
		MatrixMath_SetRotate(mat.f, Bike_RearForkAngle(b->m_aWheelPosition[BIKEWHEEL_REAR], b->m_aWheelBasePosition[BIKEWHEEL_REAR], b->m_fRearForkLength), 0.0f, 0.0f);
		NodeUpdate(&mat, pos);
	}

	// Front wheel
	pos.x = NodeAttach(&mat, b->m_aBikeNodes[BIKE_WHEEL_FRONT]).x;
	// Delegate the position of the front wheel to the C implementation
	Bike_FrontWheelPos(colModel->lines[BIKESUSP_F1].p0.y, colModel->lines[BIKESUSP_F2].p0.y, b->m_aWheelPosition[BIKEWHEEL_FRONT], b->m_aWheelBasePosition[BIKEWHEEL_FRONT],
		b->m_fFrontForkZ, b->m_fFrontForkY, b->m_fFrontForkSlope, &pos.y, &pos.z);
	if(b->m_wheelStatus[BIKEWHEEL_FRONT] == WHEEL_STATUS_BURST)
		// Delegate the wobble of the burst wheel to the C implementation
		MatrixMath_SetRotate(mat.f, b->m_aWheelRotation[BIKEWHEEL_FRONT], 0.0f, Bike_BurstWheelWobble(b->m_aWheelRotation[BIKEWHEEL_FRONT], 0.05f));
	else
		MatrixMath_SetRotateXOnly(mat.f, b->m_aWheelRotation[BIKEWHEEL_FRONT]);
	NodeUpdate(&mat, pos);
	// and mudguard
	NodeAttach(&mat, b->m_aBikeNodes[BIKE_MUDGUARD]);
	NodeUpdate(&mat, pos);

	// Rear wheel
	pos = NodeAttach(&mat, b->m_aBikeNodes[BIKE_WHEEL_REAR]);
	if(b->m_wheelStatus[BIKEWHEEL_REAR] == WHEEL_STATUS_BURST)
		// Delegate the wobble of the burst wheel to the C implementation
		MatrixMath_SetRotate(mat.f, b->m_aWheelRotation[BIKEWHEEL_REAR], 0.0f, Bike_BurstWheelWobble(b->m_aWheelRotation[BIKEWHEEL_REAR], 0.07f));
	else
		MatrixMath_SetRotateXOnly(mat.f, b->m_aWheelRotation[BIKEWHEEL_REAR]);
	NodeUpdate(&mat, pos);

	// Chassis
	if(b->m_aBikeNodes[BIKE_CHASSIS]){
		pos = NodeAttach(&mat, b->m_aBikeNodes[BIKE_CHASSIS]);
		// Delegate the height of the chassis to the C implementation
		pos.z = Bike_ChassisOffsetZ(b->m_fLeanLRAngle, colModel->boundingBox.min.z);
		// Delegate the roll of the chassis to the C implementation
		MatrixMath_SetRotateXOnly(mat.f, Bike_ChassisRoll(b->m_fLeanLRAngle));
		MatrixMath_RotateY(mat.f, b->m_fLeanLRAngle);
		NodeUpdate(&mat, pos);
	}

	// Exhaust smoke
	if(v->bEngineOn && !(v->pHandling->Flags & HANDLING_NO_EXHAUST) && fwdSpeed < 130.0f){
		CVector exhaustPos = mi->m_positions[CAR_POS_EXHAUST];
		CVector pos1, pos2, dir;

		if(exhaustPos.x != 0.0f || exhaustPos.y != 0.0f || exhaustPos.z != 0.0f){
			dir.z = 0.0f;
			if(fwdSpeed < 10.0f){
				// Delegate the direction of the wheel to the C implementation
				Automobile_SteerForward(v->m_fSteerAngle, steerXY);
				CVector steerFwd = MatTimes3x3(veh, V3(steerXY[0], steerXY[1], 0.0f));
				float r = General_GetRandomNumberInRangeFloat(-0.06f, -0.03f);
				dir.x = steerFwd.x * r;
				dir.y = steerFwd.y * r;
			}else{
				dir.x = ph->m_vecMoveSpeed.x;
				dir.y = ph->m_vecMoveSpeed.y;
			}

			bool dblExhaust = false;
			pos1 = MatTimes(veh, exhaustPos);
			if(v->pHandling->Flags & HANDLING_DBL_EXHAUST){
				dblExhaust = true;
				pos2 = exhaustPos;
				pos2.x = -pos2.x;
				pos2 = MatTimes(veh, pos2);
			}

			static float fumesLimit = 2.0f;
			if(General_GetRandomNumberInRangeFloat(1.0f, 3.0f)*(v->m_fGasPedal+1.1f) > fumesLimit){
				AddParticle(PARTICLE_EXHAUST_FUMES, pos1, dir, 0.0f);
				if(dblExhaust)
					AddParticle(PARTICLE_EXHAUST_FUMES, pos2, dir, 0.0f);

				if(e->m_status == STATUS_PLAYER && ((*Timer_GetFrameCounter())&3) == 0 &&
				   Weather_Rain == 0.0f){
					CVector camDist = VSub(Position(veh), *camPos);
					if(VDot(Forward(veh), camDist) > 0.0f ||
					   Camera_GetLookDirection() == LOOKING_LEFT ||
					   Camera_GetLookDirection() == LOOKING_RIGHT){
						if(dblExhaust)
							pos1 = VAdd(VScale(pos1, 0.5f), VScale(pos2, 0.5f));

						if(Camera_GetLookDirection() == LOOKING_LEFT ||
						   Camera_GetLookDirection() == LOOKING_RIGHT)
							pos1 = VSub(pos1, VScale(Forward(veh), 0.2f));

						AddParticle(PARTICLE_HEATHAZE, pos1, V3(0.0f, 0.0f, 0.0f), 0.0f);
					}
				}
			}
		}
	}
}

void
Bike_Render(CVehicle *veh)
{
	CVehicleData *v = VEH(veh);

	VehicleModelInfo_SetVehicleColour(BikeModelInfo(veh), v->m_currentColour1, v->m_currentColour2);
	v->m_nSetPieceExtendedRangeTime = (*Timer_GetTimeInMilliseconds()) + 3000;
	Entity_RenderImpl((CEntity*)veh);
}

int32
Bike_ProcessEntityCollision(CVehicle *veh, CEntity *ent, CColPoint *colpoints)
{
	int i;
	CEntityData *e = ENT(veh);
	CPhysicalData *ph = PHYS(veh);
	CVehicleData *v = VEH(veh);
	CBikeData *b = BIKE(veh);
	CEntityData *other = ENT(ent);
	CColModel *colModel;

	if(e->m_status != STATUS_SIMPLE)
		v->bVehicleColProcessed = true;

	colModel = EntityColModel(veh);

	int numWheelCollisions = 0;
	float prevRatios[4] = { 0.0f, 0.0f, 0.0f, 0.0f};
	for(i = 0; i < 4; i++)
		prevRatios[i] = b->m_aSuspensionSpringRatio[i];

	if(ph->m_bIsVehicleBeingShifted || ph->bSkipLineCol || other->m_type == ENTITY_TYPE_PED ||
	   e->m_modelIndex == MI_DODO && other->m_type == ENTITY_TYPE_VEHICLE)
		colModel->numLines = 0;

	int numCollisions = CollisionModel_ProcessColModels((const float (*)[4])MAT(veh)->f, colModel,
		(const float (*)[4])MAT(ent)->f, EntityColModel(ent),
		colpoints,
		b->m_aWheelColPoints, b->m_aSuspensionSpringRatio, &Collision_ms_colModelCache);

	// m_aSuspensionSpringRatio are now set to the point where the tyre touches ground.
	// In ProcessControl these will be re-normalized to ignore the tyre radius.
	if(colModel->numLines){
		for(i = 0; i < 4; i++){
			if(b->m_aSuspensionSpringRatio[i] < 1.0f && b->m_aSuspensionSpringRatio[i] < prevRatios[i]){
				numWheelCollisions++;

				// wheel is touching a physical
				if(other->m_type == ENTITY_TYPE_VEHICLE || other->m_type == ENTITY_TYPE_OBJECT){
					b->m_aGroundPhysical[i] = (CPhysical*)ent;
					Entity_RegisterReference(ent, (CEntity**)&b->m_aGroundPhysical[i]);
					b->m_aGroundOffset[i] = ToBV(VSub(CV(b->m_aWheelColPoints[i].point), Position(ent)));
				}

				ph->m_nSurfaceTouched = b->m_aWheelColPoints[i].surfaceB;
				if(other->m_type == ENTITY_TYPE_BUILDING)
					v->m_pCurGroundEntity = ent;
			}
		}
	}else
		colModel->numLines = 4;

	if(numCollisions > 0 || numWheelCollisions > 0){
		Physical_AddCollisionRecordImpl((CEntity*)veh, ent);
		if(other->m_type != ENTITY_TYPE_BUILDING)
			Physical_AddCollisionRecordImpl(ent, (CEntity*)veh);

		if(numCollisions > 0)
			if(other->m_type == ENTITY_TYPE_BUILDING ||
			   other->m_type == ENTITY_TYPE_OBJECT && PHYS(ent)->bInfiniteMass)
				e->bHasHitWall = true;
	}

	return numCollisions;
}

static int16 nLastControlInput;
static float fMouseCentreRange = 0.35f;
static float fMouseSteerSens = -0.0035f;
static float fMouseCentreMult = 0.975f;

void
Bike_ProcessControlInputs(CVehicle *veh, uint8 pad)
{
	CEntityData *e = ENT(veh);
	CPhysicalData *ph = PHYS(veh);
	CVehicleData *v = VEH(veh);
	CBikeData *b = BIKE(veh);
	CPad *p = Pad_GetPad(pad);
	float speed;

	if(Pad_GetExitVehicle(p))
		v->bIsHandbrakeOn = true;
	else
		v->bIsHandbrakeOn = !!Pad_GetHandBrake(p);

	// Steer left/right
#ifdef FIX_BUGS
	if(Camera_GetUseMouse3rdPerson() && !Vehicle_m_bDisableMouseSteering){
		if(Input_GetMouseX() != 0.0f){
			// Delegate the steering with the mouse to the C implementation shared with cars
			v->m_fSteerInput = AutomobileLogic_SteerMouse(v->m_fSteerInput, Input_GetMouseX(), fMouseSteerSens, fMouseCentreRange, fMouseCentreMult, (*Timer_GetTimeStep()));
			nLastControlInput = 2;
		}else if(Pad_GetSteeringLeftRight(p) || nLastControlInput != 2){
			// mouse hasn't move, steer with pad like below
			// Delegate the steering step to the C implementation shared with cars
			v->m_fSteerInput = AutomobileLogic_SteerPad(v->m_fSteerInput, Pad_GetSteeringLeftRight(p), (*Timer_GetTimeStep()));
			nLastControlInput = 0;
		}
	}else
#endif
	{
		// Delegate the steering step to the C implementation shared with cars
		v->m_fSteerInput = AutomobileLogic_SteerPad(v->m_fSteerInput, Pad_GetSteeringLeftRight(p), (*Timer_GetTimeStep()));
		nLastControlInput = 0;
	}
	// Delegate the limit to the C implementation
	v->m_fSteerInput = VehicleLogic_ClampValue(v->m_fSteerInput, -1.0f, 1.0f);

	// Lean forward/backward
	float updown;
#ifdef FREE_CAM
	if (Camera_GetFreeCam()) updown = Input_affectedByController ? -Pad_GetSteeringUpDown(p)/128.0f : Pad_GetCarGunUpDown(p)/128.0f;
	else
#endif
	updown = -Pad_GetSteeringUpDown(p)/128.0f + Pad_GetCarGunUpDown(p)/128.0f;
	float lean_mul = 1.f;
	if (rouz.flight && b->m_nWheelsOnGround==0)
		lean_mul = rouz.bike_midair_lean_mul + sinf(fabs(get_horizon_angle_of_attack((void *) veh)));

	// Delegate the lean step to the C implementation
	b->m_fLeanInput = BikeLogic_LeanInput(b->m_fLeanInput, updown, lean_mul, (*Timer_GetTimeStep()));

	// Accelerate/Brake
	// Delegate the pedals to the C implementation
	bool burnout;
	speed = VDot(PV(ph->m_vecMoveSpeed), Forward(veh));
	BikeLogic_Pedals(speed, Pad_GetAccelerate(p), Pad_GetBrake(p), e->m_modelIndex == MI_DODO, &v->m_fGasPedal, &v->m_fBrakePedal, &burnout);
	if(burnout)
		b->m_doingBurnout = 1;

	// Actually turn wheels
	// Delegate the angle of the wheels to the C implementation shared with cars
	v->m_fSteerAngle = AutomobileLogic_WheelAngle(v->m_fSteerInput, v->pHandling->fSteeringLock);

	if(v->bComedyControls){
		// Delegate the pedals and steering of the comedy controls to the C implementation
		BikeLogic_ComedyControls((*Timer_GetTimeInMilliseconds()), &v->m_fGasPedal, &v->m_fBrakePedal, &v->m_fSteerAngle);
		v->bIsHandbrakeOn = false;
	}

	// Brake if player isn't in control
	// BUG: game always uses pad 0 here
	if(Pad_ArePlayerControlsDisabled(p)){
		v->m_fBrakePedal = 1.0f;
		v->bIsHandbrakeOn = true;
		v->m_fGasPedal = 0.0f;

		PlayerPed_KeepAreaAroundPlayerClear((CPed*)FindPlayerPed());

		// slow down car immediately
		speed = VMag(PV(ph->m_vecMoveSpeed));
		if(speed > 0.28f)
			ph->m_vecMoveSpeed = ToPV(VScale(PV(ph->m_vecMoveSpeed), 0.28f/speed));
	}
}

// Drowning damage or knocking off for a rider in the water
static void
DrownRider(CVehicle *veh, CPed *ped)
{
	CBikeData *b = BIKE(veh);

	PHYS(ped)->bIsInWater = true;
	if(Ped_IsPlayer((CEntity*)ped) || !BIKE(veh)->bWaterTight){
		if(b->m_aSuspensionSpringRatio[0] < 1.0f ||
		   b->m_aSuspensionSpringRatio[1] < 1.0f ||
		   b->m_aSuspensionSpringRatio[2] < 1.0f ||
		   b->m_aSuspensionSpringRatio[3] < 1.0f)
			Ped_InflictDamage((CEntity*)ped, nil, WEAPONTYPE_DROWNING, (*Timer_GetTimeStep()), PEDPIECE_TORSO, 0);
		else
			Bike_KnockOffRider(veh, WEAPONTYPE_DROWNING, 0, ped, false);
	}
}

void
Bike_ProcessBuoyancy(CVehicle *veh)
{
	int i;
	CVector impulse, point;
	CEntityData *e = ENT(veh);
	CPhysicalData *ph = PHYS(veh);
	CVehicleData *v = VEH(veh);
	CBikeData *b = BIKE(veh);

	if(Buoyancy_ProcessBuoyancy((CEntity*)veh, ph->m_fBuoyancy, &point, &impulse)){
		e->bTouchingWater = true;
		MoveForce(veh, impulse);
		TurnForce(veh, impulse, point);

		// Delegate the ratio of the impulse and the water resistance to the C implementation shared with cars
		float impulseRatio = Automobile_WaterImpulseRatio(impulse.z, ph->m_fMass, (*Timer_GetTimeStep()));
		float waterResistance = Automobile_WaterResistance(impulseRatio, (*Timer_GetTimeStep()));
		ph->m_vecMoveSpeed = ToPV(VScale(PV(ph->m_vecMoveSpeed), waterResistance));
		ph->m_vecTurnSpeed = ToPV(VScale(PV(ph->m_vecTurnSpeed), waterResistance));

		// Delegate the test for the drowning to the C implementation
		if(Bike_IsDrowning(impulseRatio, b->m_aSuspensionSpringRatio[0] == 1.0f || b->m_aSuspensionSpringRatio[1] == 1.0f ||
			b->m_aSuspensionSpringRatio[2] == 1.0f || b->m_aSuspensionSpringRatio[3] == 1.0f)){
			ph->bIsInWater = true;
			v->bIsDrowning = true;
			if(ph->m_vecMoveSpeed.z < -0.1f)
				ph->m_vecMoveSpeed.z = -0.1f;

			if(v->pDriver)
				DrownRider(veh, v->pDriver);
			for(i = 0; i < v->m_nNumMaxPassengers; i++)
				if(v->pPassengers[i])
					DrownRider(veh, v->pPassengers[i]);
		}else{
			ph->bIsInWater = false;
			v->bIsDrowning = false;
		}
	}else{
		ph->bIsInWater = false;
		v->bIsDrowning = false;
		e->bTouchingWater = false;
	}
}

// Fades out the drive-by animations other than the one kept
static void
FadeDriveByAnims(void *clump, int32 keep)
{
	static const int32 anims[3] = { ANIM_BIKE_DRIVEBY_LHS, ANIM_BIKE_DRIVEBY_RHS, ANIM_BIKE_DRIVEBY_FORWARD };
	for(int i = 0; i < 3; i++)
		if(anims[i] != keep){
			CAnimBlendAssociation *anim = RpAnimBlendClumpGetAssociation(clump, anims[i]);
			if(anim)
				anim->blendDelta = -1000.0f;
		}
}

void
Bike_DoDriveByShootings(CVehicle *veh)
{
	CAnimBlendAssociation *anim;
	CBikeData *b = BIKE(veh);
	CPed *driver = VEH(veh)->pDriver;
	CPad *pad = Pad_GetPad(0);
	CPlayerInfo* playerInfo = PlayerPed_GetPlayerInfoForThisPlayerPed((CPlayerPed*)driver);
	if (playerInfo && !playerInfo->m_bDriveByAllowed)
		return;

	// rouz edit, prevents problems when being a passenger
	if (driver==NULL)
		return;

	void *clump = ENT(driver)->m_rwObject;
	CWeaponData *weapon = &PED(driver)->m_weapons[PED(driver)->m_currentWeapon];
	if(WeaponInfo_GetWeaponInfo(weapon->m_eWeaponType)->m_nWeaponSlot != 5)
		return;

	Weapon_Update(weapon, PHYS(driver)->m_audioEntityId, nil);

	bool lookingLeft = false;
	bool lookingRight = false;
	if(Camera_GetActiveCamMode() == CAMERA_MODE_TOPDOWN ||
	   Camera_GetObbeCinematicCarCamOn()){
		if(Pad_GetLookLeft(pad))
			lookingLeft = true;
		if(Pad_GetLookRight(pad))
			lookingRight = true;
	}else{
		int lookBits = Camera_GetActiveCamLookBits();
		if(lookBits & 1)
			lookingLeft = true;
		if(lookBits & 2)
			lookingRight = true;
	}

	if(lookingLeft || lookingRight || Pad_GetCarGunFired(pad)){
		// Pick the drive-by animation and fade out the others
		int32 animId;
		if(lookingLeft)
			animId = ANIM_BIKE_DRIVEBY_LHS;
		else if(lookingRight)
			animId = ANIM_BIKE_DRIVEBY_RHS;
		else
			animId = ANIM_BIKE_DRIVEBY_FORWARD;
		FadeDriveByAnims(clump, animId);
		anim = RpAnimBlendClumpGetAssociation(clump, animId);
		if(anim == nil || anim->blendDelta < 0.0f)
			// Use the complete C animation manager at the original call boundary
			anim = AnimManager_AddAnimation(clump, b->m_bikeAnimType, animId);

		// Use the complete C association at the original native operation boundary
		if (!anim || !AnimAssociation_IsRunning(anim)) {
			if (Pad_GetCarGunFired(pad) && (*Timer_GetTimeInMilliseconds()) > weapon->m_nTimer) {
				Weapon_FireFromCar(weapon, (CEntity*)veh, lookingLeft, lookingRight);
				weapon->m_nTimer = (*Timer_GetTimeInMilliseconds()) + 70;
			}
		}
	}else{
		Weapon_Reload(weapon, WeaponInfo_GetWeaponInfo(weapon->m_eWeaponType)->m_nAmountofAmmunition);
		FadeDriveByAnims(clump, -1);
	}
}

// Damages a rider hit hard and knocks them off
static void
HurtRider(CVehicle *veh, CPed *ped, float damage)
{
	CPhysicalData *ph = PHYS(veh);
	int dir = Ped_GetLocalDirection((CEntity*)ped, -ph->m_vecDamageNormal.x, -ph->m_vecDamageNormal.y);
	if(PED(ped)->m_fHealth > 0.0f)
		Ped_InflictDamage((CEntity*)ped, ph->m_pDamageEntity, WEAPONTYPE_RAMMEDBYCAR, 0.05f*damage, PEDPIECE_TORSO, dir);
	if(PED(ped)->m_nPedState == PED_DRIVING)
		Bike_KnockOffRider(veh, WEAPONTYPE_RAMMEDBYCAR, dir, ped, false);
}

void
Bike_VehicleDamage(CVehicle *veh)
{
	CEntityData *e = ENT(veh);
	CPhysicalData *ph = PHYS(veh);
	CVehicleData *v = VEH(veh);
	CBikeData *b = BIKE(veh);
	float impulse = ph->m_fDamageImpulse;
	// Delegate the speed of the collision to the C implementation
	float colSpeed = Bike_CollisionSpeed(impulse, ph->m_fMass, e->m_status == STATUS_PLAYER, v->VehicleCreatedBy == MISSION_VEHICLE);

	if(!v->bCanBeDamaged)
		return;

	if(e->m_status == STATUS_PLAYER && Stats_GetPercentageProgress() >= 100.0f)
		impulse *= 0.5f;

	if(b->bIsStanding && impulse > 20.0f)
		b->bIsStanding = false;

	// Inflict damage on the driver and passenger
	if(v->pDriver && PED(v->pDriver)->m_nPedState == PED_DRIVING && colSpeed > 10.0f){
		CVector normal = PV(ph->m_vecDamageNormal);
		// Delegate the damage of the rider to the C implementation
		float damage = Bike_RiderDamage(VDot(normal, Forward(veh)), VDot(normal, Right(veh)), VDot(normal, Up(veh)),
			normal.z, e->m_modelIndex == MI_SANCHEZ, colSpeed);

		if(Ped_IsPlayer((CEntity*)v->pDriver) && CullZones_CamStairsForPlayer() && CullZones_FindZoneWithStairsAttributeForPlayer())
			damage = 0.0f;

		if(damage > 75.0f){
			if(v->pDriver)
				HurtRider(veh, v->pDriver, damage);
			if(v->pPassengers[0])
				HurtRider(veh, v->pPassengers[0], damage);
		}
	}

	if(impulse > 25.0f && e->m_status != STATUS_WRECKED){
		float damage = (impulse-25.0f)*v->pHandling->fCollisionDamageMultiplier;
		if(damage > 0.0f){
			CEntity *dmgEnt = ph->m_pDamageEntity;
			if(damage > 5.0f &&
			   v->pDriver &&
			   dmgEnt && ENT(dmgEnt)->m_type == ENTITY_TYPE_VEHICLE &&
			   (veh != (CVehicle*)FindPlayerVehicle() || VEH(dmgEnt)->VehicleCreatedBy == MISSION_VEHICLE) &&
			   VEH(dmgEnt)->pDriver)
					Ped_Say((CEntity*)v->pDriver, SOUND_PED_CRASH_VEHICLE);

			// Delegate the health left to the C implementation shared with cars
			v->m_fHealth = Automobile_HealthAfterDamage(v->m_fHealth, damage, veh == (CVehicle*)FindPlayerVehicle(), v->bTakeLessDamage, dmgEnt && dmgEnt == (CEntity*)FindPlayerVehicle());
		}
	}

	if(v->m_fHealth < 250.0f){
		// Car is on fire
		if(!b->bIsOnFire){
			// Set engine on fire and remember who did this
			b->bIsOnFire = true;
			b->m_fFireBlowUpTimer = 0.0f;
			b->m_pSetOnFireEntity = ph->m_pDamageEntity;
			if(b->m_pSetOnFireEntity)
				Entity_RegisterReference(b->m_pSetOnFireEntity, &b->m_pSetOnFireEntity);
		}
	}
}

void
Bike_AddDamagedVehicleParticles(CVehicle *veh)
{
	CEntityData *e = ENT(veh);
	CPhysicalData *ph = PHYS(veh);
	CVehicleData *v = VEH(veh);
	CBikeData *b = BIKE(veh);

	if(veh == (CVehicle*)FindPlayerVehicle() && Camera_GetLookingForwardFirstPerson())
		return;
	if(veh != (CVehicle*)FindPlayerVehicle() && ((*Timer_GetFrameCounter()) + e->m_randomSeed) & 1)
		return;
	if(v->m_fHealth >= 650.0f)
		return;

	CVector direction = VScale(PV(ph->m_vecMoveSpeed), 0.5f);
	CVector damagePos = BikeModelInfo(veh)->m_positions[CAR_POS_FRONTSEAT];

	damagePos.z -= 0.4f;
	damagePos = MatTimes(veh, damagePos);

	Bike_CalculateLeanMatrixOf(veh);

	if(v->m_fHealth < 250.0f){
		// fire, done in processControl
	}else if(v->m_fHealth < 320.0f){
		direction = VScale(direction, 0.2f);
		AddParticle(PARTICLE_ENGINE_SMOKE2, damagePos, VAdd(direction, VScale(LeanRight(b), 0.02f)), 0.0f);
	}else if(v->m_fHealth < 390.0f){
		// Delegate the test for the frame to the C implementation
		if(Bike_SteamFrame((*Timer_GetFrameCounter()) + e->m_randomSeed))
			AddParticle(PARTICLE_ENGINE_STEAM, damagePos, VAdd(direction, VScale(LeanRight(b), 0.05f)), 0.0f);
		direction = VScale(direction, 0.3f);
		AddParticle(PARTICLE_ENGINE_SMOKE, damagePos, VAdd(direction, VScale(LeanRight(b), 0.04f)), 0.0f);
	}else if(v->m_fHealth < 460.0f){
		// Delegate the test for the pause to the C implementation
		if(Bike_SteamSkipsFrame((*Timer_GetFrameCounter()) + e->m_randomSeed))
			return;
		direction.z += 0.05f;
		if(Camera_GetLookDirection() != LOOKING_FORWARD){
			CVector dir = VAdd(direction, VScale(LeanRight(b), 0.08f));
			Particle_AddParticle(PARTICLE_ENGINE_STEAM, &damagePos, &dir, nil, 0.1f, 0, 0, 0, 1000);
		}else if((((*Timer_GetFrameCounter()) + e->m_randomSeed) & 1) == 0){
			direction = VScale(PV(ph->m_vecMoveSpeed), 0.8f);
			CVector dir = VAdd(direction, VScale(LeanRight(b), 0.07f));
			Particle_AddParticle(PARTICLE_ENGINE_STEAM, &damagePos, &dir, nil, 0.1f, 0, 0, 0, 1000);
		}
	}else if(Bike_SteamFrame((*Timer_GetFrameCounter()) + e->m_randomSeed)){
		AddParticle(PARTICLE_ENGINE_STEAM, VAdd(damagePos, VScale(LeanRight(b), 0.06f)), direction, 0.0f);
	}
}

int32
Bike_AddWheelDirtAndWater(CVehicle *veh, CColPoint *colpoint, uint32 belowEffectSpeed)
{
	int i;
	CVector dir;
	CPhysicalData *ph = PHYS(veh);
	static float minSize = 0.02f;
	static float maxSize = 0.04f;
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
		dir.x = -0.05f*ph->m_vecMoveSpeed.x;
		dir.y = -0.05f*ph->m_vecMoveSpeed.y;
		for(i = 0; i < 4; i++){
			dir.z = General_GetRandomNumberInRangeFloat(0.03f, 0.04f);
			AddParticleColour(PARTICLE_WHEEL_DIRT, CV(colpoint->point), dir,
				General_GetRandomNumberInRangeFloat(minSize, maxSize), grassCol);
		}
		return 0;
	case SURFACE_GRAVEL:
		dir.x = -0.05f*ph->m_vecMoveSpeed.x;
		dir.y = -0.05f*ph->m_vecMoveSpeed.y;
		for(i = 0; i < 4; i++){
			dir.z = General_GetRandomNumberInRangeFloat(0.03f, 0.04f);
			AddParticleColour(PARTICLE_WHEEL_DIRT, CV(colpoint->point), dir,
				General_GetRandomNumberInRangeFloat(minSize, maxSize), gravelCol);
		}
		return 1;
	case SURFACE_MUD_DRY:
		dir.x = -0.05f*ph->m_vecMoveSpeed.x;
		dir.y = -0.05f*ph->m_vecMoveSpeed.y;
		for(i = 0; i < 4; i++){
			dir.z = General_GetRandomNumberInRangeFloat(0.03f, 0.04f);
			AddParticleColour(PARTICLE_WHEEL_DIRT, CV(colpoint->point), dir,
				General_GetRandomNumberInRangeFloat(minSize, maxSize), mudCol);
		}
		return 0;
	case SURFACE_SAND:
	case SURFACE_SAND_BEACH:
		if((*Timer_GetFrameCounter()) & 2)
			return 0;
		dir.x = 0.75f*ph->m_vecMoveSpeed.x;
		dir.y = 0.75f*ph->m_vecMoveSpeed.y;
		for(i = 0; i < 1; i++){
			dir.z = General_GetRandomNumberInRangeFloat(0.02f, 0.055f);
			AddParticleColour(PARTICLE_SAND, CV(colpoint->point), dir,
				0.8f*VMag(PV(ph->m_vecMoveSpeed)), sandCol);
		}
		return 0;
	default:
		if(Weather_WetRoads > 0.01f){
			AddParticleColour(
				PARTICLE_WATERSPRAY,
				VAdd(CV(colpoint->point), V3(0.0f, 0.0f, 0.5f)),
				V3(0.0f, 0.0f, General_GetRandomNumberInRangeFloat(0.005f, 0.04f)),
				General_GetRandomNumberInRangeFloat(0.1f, 0.5f), waterCol);
			return 0;
		}
		return 1;
	}
}

void
Bike_GetComponentWorldPosition(CVehicle *veh, int32 component, CVector *pos)
{
	CBikeData *b = BIKE(veh);

	if(b->m_aBikeNodes[component] == nil){
		printf("BikeNode missing: %d %d\n", ENT(veh)->m_modelIndex, component);
		return;
	}
	RwMatrix *ltm = RwFrameGetLTM((RwFrame*)b->m_aBikeNodes[component]);
	RwV3d *p = RwMatrixGetPos(ltm);
	*pos = V3(p->x, p->y, p->z);
}

void
Bike_SetComponentRotation(CVehicle *veh, int32 component, CVector rotation)
{
	CMatrix mat;
	mat.m_attachment = nil;
	mat.m_hasRwMatrix = false;
	CVector pos = NodeAttach(&mat, BIKE(veh)->m_aBikeNodes[component]);
	// BUG: all these set the whole matrix
	MatrixMath_SetRotateXOnly(mat.f, DEGTORAD(rotation.x));
	MatrixMath_SetRotateYOnly(mat.f, DEGTORAD(rotation.y));
	MatrixMath_SetRotateZOnly(mat.f, DEGTORAD(rotation.z));
	NodeUpdate(&mat, pos);
}

void
Bike_BlowUpCar(CVehicle *veh, CEntity *culprit)
{
	CEntityData *e = ENT(veh);
	CPhysicalData *ph = PHYS(veh);
	CVehicleData *v = VEH(veh);

	if(!v->bCanBeDamaged)
		return;

#ifdef FIX_BUGS
	// taken from CAutomobile. maybe tweak values?
	if(culprit == (CEntity*)FindPlayerPed() || culprit == (CEntity*)FindPlayerVehicle()){
		World_Players[World_PlayerInFocus].m_nHavocLevel += 20;
		World_Players[World_PlayerInFocus].m_fMediaAttention += 10.0f;
		Stats_PropertyDestroyed += General_GetRandomNumber()%6000 + 4000;
	}
#endif

	// explosion pushes vehicle up
	ph->m_vecMoveSpeed.z += 0.13f;
	e->m_status = STATUS_WRECKED;
	e->bRenderScorched = true;

	v->m_fHealth = 0.0f;
	v->m_nBombTimer = 0;

	CVector pos = Position(veh);
	Camera_CamShake(0.7f, pos.x, pos.y, pos.z);

	Vehicle_KillPedsInVehicle(veh);

	v->bEngineOn = false;
	v->bLightsOn = false;
	Vehicle_SetLawEnforcer(veh, false);

	Explosion_AddNative((CEntity*)veh, culprit, EXPLOSION_CAR, &pos, COLLISION_POINT_REF(pos), 0, true, -1.0f);
	Darkel_RegisterCarBlownUpByPlayer(veh);
}

bool
Bike_SetUpWheelColModel(CVehicle *veh, CColModel *colModel)
{
	CBikeData *b = BIKE(veh);
	RwMatrix *mat = RwMatrixCreate();
	VehicleModelInfoC *mi = BikeModelInfo(veh);
	CColModel *vehColModel = EntityColModel(veh);

	colModel->boundingSphere = vehColModel->boundingSphere;
	colModel->boundingBox = vehColModel->boundingBox;

	GetRelativeMatrix(mat, (RwFrame*)b->m_aBikeNodes[BIKE_WHEEL_FRONT], (RwFrame*)b->m_aBikeNodes[BIKE_CHASSIS]);
	ColSphere_Set(&colModel->spheres[0], 0.5f*mi->m_wheelScale, COLLISION_POINT_REF(*RwMatrixGetPos(mat)), SURFACE_RUBBER, CAR_PIECE_WHEEL_LF);
	GetRelativeMatrix(mat, (RwFrame*)b->m_aBikeNodes[BIKE_WHEEL_REAR], (RwFrame*)b->m_aBikeNodes[BIKE_CHASSIS]);
	ColSphere_Set(&colModel->spheres[1], 0.5f*mi->m_wheelScale, COLLISION_POINT_REF(*RwMatrixGetPos(mat)), SURFACE_RUBBER, CAR_PIECE_WHEEL_LR);
	colModel->numSpheres = 2;
#ifdef FIX_BUGS
	RwMatrixDestroy(mat);
#endif
	return true;
}

float fBikeBurstForceMult = 0.02f;
float fBikeBurstFallSpeed = 0.3f;
float fBikeBurstFallSpeedPlayer = 0.55f;

void
Bike_BurstTyre(CVehicle *veh, uint8 wheel, bool applyForces)
{
	CEntityData *e = ENT(veh);
	CPhysicalData *ph = PHYS(veh);
	CVehicleData *v = VEH(veh);
	CBikeData *b = BIKE(veh);

	if(v->bTyresDontBurst)
		return;

	switch(wheel){
	case CAR_PIECE_WHEEL_LF: wheel = BIKEWHEEL_FRONT; break;
	case CAR_PIECE_WHEEL_LR: wheel = BIKEWHEEL_REAR; break;
	}

	if(b->m_wheelStatus[wheel] == WHEEL_STATUS_OK){
		b->m_wheelStatus[wheel] = WHEEL_STATUS_BURST;
#ifdef FIX_BUGS
		Stats_TyresPopped++;
#endif
		DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_TYRE_POP, 0.0f);

		if(e->m_status == STATUS_SIMPLE){
			e->m_status = STATUS_PHYSICS;
			CarCtrl_SwitchVehicleToRealPhysics(veh);
		}

		if(applyForces){
			MoveForce(veh, VScale(Right(veh), ph->m_fMass * General_GetRandomNumberInRangeFloat(-0.02f, 0.02f)));
			TurnForce(veh, VScale(Right(veh), ph->m_fTurnMass * General_GetRandomNumberInRangeFloat(-0.02f, 0.02f)), Forward(veh));
		}

		// This code checks piece types originally so it is never triggered
		// as we have converted them to wheel indices above already.
		if(v->pDriver){
#ifdef FIX_SIGNIFICANT_BUGS
			if(wheel == BIKEWHEEL_FRONT && (b->m_aSuspensionSpringRatioPrev[BIKESUSP_F1] < 1.0f || b->m_aSuspensionSpringRatioPrev[BIKESUSP_F2] < 1.0f) ||
			   wheel == BIKEWHEEL_REAR && (b->m_aSuspensionSpringRatioPrev[BIKESUSP_R1] < 1.0f || b->m_aSuspensionSpringRatioPrev[BIKESUSP_R2] < 1.0f)){
#else
			if(wheel == CAR_PIECE_WHEEL_LF && (b->m_aSuspensionSpringRatioPrev[BIKESUSP_F1] < 1.0f || b->m_aSuspensionSpringRatioPrev[BIKESUSP_F2] < 1.0f) ||
			   wheel == CAR_PIECE_WHEEL_LR && (b->m_aSuspensionSpringRatioPrev[BIKESUSP_R1] < 1.0f || b->m_aSuspensionSpringRatioPrev[BIKESUSP_R2] < 1.0f)){
#endif
				float speedSq = VMagSqr(PV(ph->m_vecMoveSpeed));
				// Delegate the test for the speed to the C implementation
				if(Bike_BurstThrowsRider(speedSq, e->m_status == STATUS_PLAYER, fBikeBurstFallSpeed, fBikeBurstFallSpeedPlayer)){
#ifdef FIX_SIGNIFICANT_BUGS
					if(wheel == BIKEWHEEL_FRONT){
#else
					if(wheel == CAR_PIECE_WHEEL_LF){
#endif
						Bike_KnockOffRider(veh, WEAPONTYPE_RAMMEDBYCAR, 0, v->pDriver, false);
						if(v->pPassengers[0])
							Bike_KnockOffRider(veh, WEAPONTYPE_RAMMEDBYCAR, 0, v->pPassengers[0], false);
					}else
						TurnForce(veh, VScale(Right(veh), 2.0f*fBikeBurstForceMult*ph->m_fTurnMass), Forward(veh));
				}
			}
		}
	}
}

bool
Bike_IsRoomForPedToLeaveCar(CVehicle *veh, uint32 component, CVector *doorOffset)
{
	CColPoint colpoint;
	CEntity *ent;
	memset(&colpoint, 0, sizeof(colpoint));
	VehicleModelInfoC *mi = BikeModelInfo(veh);

	CVector seatPos = mi->m_positions[CAR_POS_FRONTSEAT];
	if(component == CAR_DOOR_RR || component == CAR_DOOR_LR)
		seatPos = mi->m_positions[CAR_POS_BACKSEAT];
	if(component == CAR_DOOR_LF || component == CAR_DOOR_LR)
		seatPos.x = -seatPos.x;
	seatPos = MatTimes(veh, seatPos);

	CVector doorPos;
	Ped_GetPositionToOpenCarDoor(veh, component, &doorPos);
	if(doorOffset){
		CVector off = *doorOffset;
		if(component == CAR_DOOR_RF || component == CAR_DOOR_RR)
			off.x = -off.x;
		doorPos = VAdd(doorPos, MatTimes3x3(veh, off));
	}

	if(Up(veh).z < 0.0f){
		seatPos.z += 0.5f;
		doorPos.z += 0.5f;
	}

	CVector dist = VSub(doorPos, seatPos);

	// Removing that makes thiProcessEntityCollisions func. return false for van doors.
	doorPos.z += 0.5f;
	float length = VMag(dist);
	// Delegate the scale of the vector to the C implementation
	CVector pedPos = VAdd(seatPos, VScale(dist, VehicleLogic_ExitCheckScale(length)));

	if(!World_GetIsLineOfSightClearP(&seatPos, &pedPos, true, false, false, true, false, false, false))
		return false;
	if(World_TestSphereAgainstWorld(doorPos, 0.6f, (CEntity*)veh, true, true, false, true, false, false))
		return false;
	if(World_ProcessVerticalLineP(&doorPos, 1000.0f, &colpoint, &ent, true, false, false, true, false, false, nil))
		// Delegate the test for the ceiling to the C implementation
		if(VehicleLogic_ExitBlockedAbove(colpoint.point.z, doorPos.z))
			return false;
	float upperZ = colpoint.point.z;
	if(!World_ProcessVerticalLineP(&doorPos, -1000.0f, &colpoint, &ent, true, false, false, true, false, false, nil))
		return false;
	// Delegate the test for the ground to the C implementation
	if(VehicleLogic_ExitBlockedBelow(upperZ, colpoint.point.z))
		return false;
	return true;
}

float
Bike_GetHeightAboveRoad(CVehicle *veh)
{
	return BIKE(veh)->m_fHeightAboveRoad;
}

void
Bike_PlayCarHorn(CVehicle *veh)
{
	CVehicleData *v = VEH(veh);

	// Delegate the horn timing to the C implementation
	if(VehicleLogic_PlayCarHorn(v, IsAlarmOn(veh), General_GetRandomNumber) && v->pDriver)
		Ped_Say((CEntity*)v->pDriver, SOUND_PED_ANNOYED_DRIVER);
}

// Sphere test used to find whether a knocked off rider landed in collision
static CEntity *
KnockOffSphere(CVector pos, float z, float radius)
{
	return World_TestSphereAgainstWorld(VAdd(pos, V3(0.0f, 0.0f, z)), radius, nil, true, false, false, false, false, false);
}

void
Bike_KnockOffRider(CVehicle *veh, int32 weapon, uint8 direction, CPed *ped, bool bGetBackOn)
{
	CPhysicalData *ph = PHYS(veh);
	CVehicleData *v = VEH(veh);
	CBikeData *b = BIKE(veh);
	int32 anim = ANIM_STD_KO_FRONT;
	if(ped == nil)
		return;

	CPedData *pd = PED(ped);
	CPhysicalData *pph = PHYS(ped);
	if(!Ped_IsPlayer((CEntity*)ped)){
		if(bGetBackOn){
			// Delegate the choice of the objective to the C implementation
			bool temperAboveFear = pd->m_pedStats->m_temper > pd->m_pedStats->m_fear;
			bool pedNotMission = pd->CharCreatedBy != MISSION_CHAR;
			bool bikeNotMission = pedNotMission && VEH(pd->m_pMyVehicle)->VehicleCreatedBy != MISSION_VEHICLE;
			bool playerGoesForBike = temperAboveFear && bikeNotMission && PED(FindPlayerPed())->m_carInObjective == pd->m_pMyVehicle;
			switch(Bike_KnockOffRiderObjective(temperAboveFear, pedNotMission, bikeNotMission, playerGoesForBike, !TheScripts_IsPlayerOnAMission())){
			case BIKE_KNOCKOFF_ENTER_AS_DRIVER:
				Ped_SetObjectiveEntity(ped, OBJECTIVE_ENTER_CAR_AS_DRIVER, pd->m_pMyVehicle);
				break;
			case BIKE_KNOCKOFF_WANDER:
				Ped_SetObjectiveEntity(ped, OBJECTIVE_WANDER, pd->m_pMyVehicle);
				pd->m_nPathDir = General_GetRandomNumberInRangeInt(0, 8);
				break;
			default:
				break;
			}
		}else if(pd->m_leader == nil){
			if(v->pDriver == ped)
				Ped_SetObjectiveEntity(ped, OBJECTIVE_ENTER_CAR_AS_DRIVER, veh);
			else
				Ped_SetObjectiveEntity(ped, OBJECTIVE_ENTER_CAR_AS_PASSENGER, veh);
		}
	}

	if(ENT(ped)->m_type == ENTITY_TYPE_PED){
		CAnimBlendAssociation *assoc;
		// Use the complete C animation plugin API with explicit overload and render arguments
		for(assoc = RpAnimBlendClumpGetFirstAssociationWithMask(ENT(ped)->m_rwObject, ASSOC_DRIVING);
		    assoc;
		    assoc = RpAnimBlendGetNextAssociation(assoc))
			assoc->flags |= ASSOC_DELETEFADEDOUT;
	}

	if (ped == (CPed*)FindPlayerPed() && rouz.cant_fall_off_bike)	// FIXME makes you stuck if you get jacked
		return;

	Ped_SetPedState((CEntity*)ped, PED_IDLE);
	// Use the complete C animation manager at the original call boundary
	AnimManager_BlendAnimation(ENT(ped)->m_rwObject, pd->m_animGroup, ANIM_STD_IDLE, 100.0f);
	pd->m_vehDoor = CAR_DOOR_LF;
	Ped_PedSetOutCarCB(nil, ped); // rouz edit (Claude)
	Ped_SetMoveState((CEntity*)ped, PEDMOVE_STILL);
	// Delegate the heading of the ped to the C implementation
	Placeable_SetHeading(Entity_GetPlaceable((CEntity*)ped), Bike_KnockOffHeading(Up(veh).z, VHeading(Forward(veh))));

	CVector bikeSpeed = PV(ph->m_vecMoveSpeed);
	switch(weapon){
	case WEAPONTYPE_UNARMED:
	case WEAPONTYPE_UNIDENTIFIED:
		pph->m_vecMoveSpeed = ph->m_vecMoveSpeed;
		pd->m_pCollidingEntity = (CEntity*)veh;
		anim = ANIM_STD_NUM;
		break;

	case WEAPONTYPE_BASEBALLBAT:
	default:
		switch(direction){
		case 0:
			anim = ANIM_STD_BIKE_FALLBACK;
			pph->m_vecMoveSpeed = ToPV(V3(0.0f, 0.0f, 0.1f));
			if(VMagSqr(bikeSpeed) < SQR(0.3f))
				MoveForce(ped, VSub(VScale(Up(veh), 5.0f), VScale(Forward(veh), 6.0f)));
			pd->m_pCollidingEntity = (CEntity*)veh;
			break;
		case 1:
		case 2:
			if(VMagSqr(bikeSpeed) > SQR(0.3f)){
				anim = ANIM_STD_HIGHIMPACT_LEFT;
				pph->m_vecMoveSpeed = ToPV(VScale(bikeSpeed, 0.3f));
				MoveForce(ped, VAdd(VScale(Up(veh), 5.0f), VScale(Right(veh), 6.0f)));
			}else{
				anim = ANIM_STD_SPINFORWARD_LEFT;
				pph->m_vecMoveSpeed = ph->m_vecMoveSpeed;
				MoveForce(ped, VAdd(VScale(Up(veh), 4.0f), VScale(Right(veh), 8.0f)));
			}
			// BUG or is it intentionally missing?
			//ped->m_pCollidingEntity = this;
			break;
		case 3:
			if(VMagSqr(bikeSpeed) > SQR(0.3f)){
				anim = ANIM_STD_HIGHIMPACT_RIGHT;
				pph->m_vecMoveSpeed = ToPV(VScale(bikeSpeed, 0.3f));
				MoveForce(ped, VSub(VScale(Up(veh), 5.0f), VScale(Right(veh), 6.0f)));
			}else{
				anim = ANIM_STD_SPINFORWARD_RIGHT;
				pph->m_vecMoveSpeed = ph->m_vecMoveSpeed;
				MoveForce(ped, VSub(VScale(Up(veh), 4.0f), VScale(Right(veh), 8.0f)));
			}
			// BUG or is it intentionally missing?
			//ped->m_pCollidingEntity = this;
			break;
		}
		break;

	case WEAPONTYPE_DROWNING:{
		RwRGBA color;
		anim = ANIM_STD_FALL;
		pph->m_vecMoveSpeed = ToPV(VScale(bikeSpeed, 0.2f));
		pph->m_vecMoveSpeed.z = 0.0f;
		pd->m_pCollidingEntity = (CEntity*)veh;
		// Delegate the colour channels of the splash to the C implementation
		color.red = Automobile_WaterSplashChannel(TimeCycle_GetDirectionalRed(), TimeCycle_GetAmbientRed_Obj());
		color.green = Automobile_WaterSplashChannel(TimeCycle_GetDirectionalGreen(), TimeCycle_GetAmbientGreen_Obj());
		color.blue = Automobile_WaterSplashChannel(TimeCycle_GetDirectionalBlue(), TimeCycle_GetAmbientBlue_Obj());
		color.alpha = General_GetRandomNumberInRangeInt(48, 96);
		DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_SPLASH, 0.0f);
		CVector splashPos = VAdd(Position(ped), VScale(PV(pph->m_vecMoveSpeed), 2.2f));
		float waterZ = 0.0f;
		if(WaterLevel_GetWaterLevelXYZ(splashPos.x, splashPos.y, splashPos.z, &waterZ, false))
			splashPos.z = waterZ;
		CVector splashDir = V3(0.0f, 0.0f, 0.1f);
		ParticleObject_AddObjectFull(POBJECT_PED_WATER_SPLASH, &splashPos, &splashDir,
			0.0f, 200, (const CRGBA*)&color, true);
		break;
	}

	case WEAPONTYPE_FALL: {
		pph->m_vecMoveSpeed = PHYS(pd->m_pMyVehicle)->m_vecMoveSpeed;
		// Delegate the force on the ground to the C implementation
		float forceXY = Bike_KnockOffForceXY(ph->m_fDamageImpulse, pph->m_fMass, ph->m_fMass);
		MoveForce(ped, V3(ph->m_vecDamageNormal.x*forceXY, ph->m_vecDamageNormal.y*forceXY,
			General_GetRandomNumberInRangeFloat(3.0f, 7.0f)));
		pd->m_pCollidingEntity = (CEntity*)veh;
		switch(direction){
		case 0: anim = ANIM_STD_HIGHIMPACT_BACK; break;
		case 1: anim = ANIM_STD_SPINFORWARD_RIGHT; break;
		case 2: anim = ANIM_STD_BIKE_FALLBACK; break;
		case 3: anim = ANIM_STD_SPINFORWARD_LEFT; break;
		}
		if(b->m_nWheelsOnGround == 0)
			pd->bKnockedOffBike = true;
		break;
	}

	case WEAPONTYPE_RAMMEDBYCAR: {
		pph->m_vecMoveSpeed = PHYS(pd->m_pMyVehicle)->m_vecMoveSpeed;
		static float minForceZ = 8.0f;
		static float maxForceZ = 15.0f;
		// Delegate the force on the ground to the C implementation
		float forceXY = Bike_KnockOffForceXY(ph->m_fDamageImpulse, pph->m_fMass, ph->m_fMass);
		MoveForce(ped, V3(ph->m_vecDamageNormal.x*forceXY, ph->m_vecDamageNormal.y*forceXY,
			General_GetRandomNumberInRangeFloat(minForceZ, maxForceZ)));
		pd->m_pCollidingEntity = (CEntity*)veh;
		switch(direction){
		case 0: anim = ANIM_STD_HIGHIMPACT_BACK; break;
		case 1: anim = ANIM_STD_SPINFORWARD_RIGHT; break;
		case 2: anim = ANIM_STD_HIGHIMPACT_FRONT; break;
		case 3: anim = ANIM_STD_SPINFORWARD_LEFT; break;
		}
		pd->bKnockedOffBike = true;
		if(Ped_IsPlayer((CEntity*)ped))
			Ped_Say((CEntity*)ped, SOUND_PED_DAMAGE);
		break;
	}
	}

	if(weapon == WEAPONTYPE_DROWNING){
		pd->bIsStanding = false;
		pd->bWasStanding = false;
		pd->bIsInTheAir = true;
		pph->bIsInWater = true;
		ENT(ped)->bTouchingWater = true;
		// Use the complete C animation manager at the original call boundary
		AnimManager_BlendAnimation(ENT(ped)->m_rwObject, ASSOCGRP_STD, ANIM_STD_FALL, 4.0f);
	}else if(weapon != WEAPONTYPE_UNARMED){
		if(pd->m_fHealth > 0.0f)
			Ped_SetFall(ped, 1000, anim, 0);
		else
			Ped_SetDie(ped, anim, 4.0f, 0.0f);
		pd->bIsStanding = false;
	}

	// Look for collision where the rider is and where they're going
	CVector pedPos = Position(ped);
	CVector nextPos = VAdd(pedPos, VScale(PV(pph->m_vecMoveSpeed), (*Timer_GetTimeStep())));
	CEntity *ent = KnockOffSphere(pedPos, 0.5f, 0.4f);
	if(ent == nil)
		ent = KnockOffSphere(pedPos, 0.8f, 0.4f);
	if(ent == nil)
		ent = KnockOffSphere(nextPos, 0.5f, 0.4f);
	if(ent == nil)
		ent = KnockOffSphere(nextPos, 0.8f, 0.4f);
	if(ent){
		CColPoint point;
		ent = nil;
		if(World_ProcessVerticalLineP(&pedPos, pedPos.z-2.0f, &point, &ent, true, false, false, false, false, false, nil)){
			if(pd->m_pMyVehicle == nil){
				pd->m_pMyVehicle = veh;
				Ped_PositionPedOutOfCollision(ped);
				pd->m_pMyVehicle = nil;
			}else
				Ped_PositionPedOutOfCollision(ped);
		}else
			MAT(ped)->pz -= 2.0f;
		pd->m_pCollidingEntity = (CEntity*)pd->m_pMyVehicle;
		pd->bKnockedOffBike = true;
		pd->bHeadStuckInCollision = true;
	}else if(weapon == WEAPONTYPE_RAMMEDBYCAR){
		if(KnockOffSphere(pedPos, 1.3f, 0.6f) == nil)
			MAT(ped)->pz += 0.5f;
	}
	pd->m_pMyVehicle = nil;
}

void
Bike_PlayHornIfNecessary(CVehicle *veh)
{
	CVehicleData *v = VEH(veh);

	if(v->AutoPilot.m_bSlowedDownBecauseOfPeds ||
	   v->AutoPilot.m_bSlowedDownBecauseOfCars)
		Bike_PlayCarHorn(veh);
}

void
Bike_ResetSuspensionOf(CVehicle *veh)
{
	Bike_ResetSuspension(BIKE(veh));
}

void
Bike_SetupSuspensionLines(CVehicle *veh)
{
	int i;
	CVector posn;
	float suspOffset = 0.0f;
	RwFrame *node = nil;
	CVehicleData *v = VEH(veh);
	CBikeData *b = BIKE(veh);
	VehicleModelInfoC *mi = BikeModelInfo(veh);
	CColModel *colModel = EntityColModel(veh);
	RwMatrix *mat = RwMatrixCreate();

	bool initialized = colModel->lines[0].p0.z != FAKESUSPENSION;

	for(i = 0; i < 4; i++){
		if(initialized){
			posn = CV(colModel->lines[i].p0);
			if(i < 2)
				posn.z = b->m_aWheelBasePosition[0];
			else
				posn.z = b->m_aWheelBasePosition[1];
		}else{
			switch(i){
			case BIKESUSP_F1:
				node = (RwFrame*)b->m_aBikeNodes[BIKE_WHEEL_FRONT];
				suspOffset = 0.25f*mi->m_wheelScale;
				break;
			case BIKESUSP_F2:
				node = (RwFrame*)b->m_aBikeNodes[BIKE_WHEEL_FRONT];
				suspOffset = -0.25f*mi->m_wheelScale;
				break;
			case BIKESUSP_R1:
				node = (RwFrame*)b->m_aBikeNodes[BIKE_WHEEL_REAR];
				suspOffset = 0.25f*mi->m_wheelScale;
				break;
			case BIKESUSP_R2:
				node = (RwFrame*)b->m_aBikeNodes[BIKE_WHEEL_REAR];
				suspOffset = -0.25f*mi->m_wheelScale;
				break;
			}

			GetRelativeMatrix(mat, node, node);
			posn = V3(RwMatrixGetPos(mat)->x, RwMatrixGetPos(mat)->y, RwMatrixGetPos(mat)->z);
			if(i == BIKESUSP_F1)
				b->m_aWheelBasePosition[BIKEWHEEL_FRONT] = posn.z;
			else if(i == BIKESUSP_R1){
				b->m_aWheelBasePosition[BIKEWHEEL_REAR] = posn.z;

				GetRelativeMatrix(mat, (RwFrame*)b->m_aBikeNodes[BIKE_FORKS_REAR], (RwFrame*)b->m_aBikeNodes[BIKE_FORKS_REAR]);
				float dz = posn.z - RwMatrixGetPos(mat)->z;
				float dy = posn.y - RwMatrixGetPos(mat)->y;
				// Delegate the length of the fork to the C implementation
				b->m_fRearForkLength = Bike_RearForkLength(dy, dz);
				assert(b->m_fRearForkLength != 0.0f);	// we want to divide by this
			}
			posn.y += suspOffset;
		}

		// uppermost wheel position
		posn.z += v->pHandling->fSuspensionUpperLimit;
		colModel->lines[i].p0 = ToCV(posn);

		// lowermost wheel position
		posn.z += v->pHandling->fSuspensionLowerLimit - v->pHandling->fSuspensionUpperLimit;
		// lowest point on tyre
		posn.z -= mi->m_wheelScale*0.5f;
		colModel->lines[i].p1 = ToCV(posn);

		// this is length of the spring at rest
		b->m_aSuspensionSpringLength[i] = v->pHandling->fSuspensionUpperLimit - v->pHandling->fSuspensionLowerLimit;
		b->m_aSuspensionLineLength[i] = colModel->lines[i].p0.z - colModel->lines[i].p1.z;
	}

	if(!initialized){
		GetRelativeMatrix(mat, (RwFrame*)b->m_aBikeNodes[BIKE_FORKS_FRONT], (RwFrame*)b->m_aBikeNodes[BIKE_FORKS_FRONT]);
		b->m_fFrontForkY = RwMatrixGetPos(mat)->y;
		b->m_fFrontForkZ = RwMatrixGetPos(mat)->z;
	}

	// Compress spring somewhat to get normal height on road
	// Delegate the height above the road to the C implementation
	b->m_fHeightAboveRoad = Bike_HeightAboveRoad(b->m_aSuspensionSpringLength[0], v->pHandling->fSuspensionForceLevel, colModel->lines[0].p0.z, mi->m_wheelScale);
	for(i = 0; i < 2; i++)
		b->m_aWheelPosition[i] = mi->m_wheelScale*0.5f - b->m_fHeightAboveRoad;

	// adjust col model to include suspension lines
	if(colModel->boundingBox.min.z > colModel->lines[0].p1.z)
		colModel->boundingBox.min.z = colModel->lines[0].p1.z;
	// Delegate the radius of the vehicle to the C implementation
	CVector radiusMin = CV(colModel->boundingBox.min);
	CVector radiusMax = CV(colModel->boundingBox.max);
	float radius = VehicleLogic_BoundingRadius(&radiusMin, &radiusMax);
	if(colModel->boundingSphere.radius < radius)
		colModel->boundingSphere.radius = radius;

#ifdef FIX_BUGS
	RwMatrixDestroy(mat);
#endif
}

void
Bike_CalculateLeanMatrixOf(CVehicle *veh)
{
	CBikeData *b = BIKE(veh);

	if(b->bLeanMatrixClean)
		return;

	// The matrix starts as that of the bike and the rest is done in C
	Matrix_Assign((CMatrix*)&b->m_leanMatrix, MAT(veh));
	CVector up = Up(veh);
	Bike_CalculateLeanMatrix(&b->m_leanMatrix, b->m_fLeanLRAngle, &up.x, EntityColModel(veh)->boundingBox.min.z);
	b->bLeanMatrixClean = true;
}

void
Bike_GetCorrectedWorldDoorPositionOf(CVehicle *veh, CVector *pos, CVector p1, CVector p2)
{
	// Delegate to the C implementation
	CColModel *colModel = EntityColModel(veh);
	CVector fwd = Forward(veh), up = Up(veh), bikePos = Position(veh);
	Bike_GetCorrectedWorldDoorPosition(&fwd.x, &up.x, &bikePos.x,
		colModel->boundingBox.max.x, colModel->boundingBox.max.z, &p1.x, &p2.x, &pos->x);
}

void
Bike_Fix(CVehicle *veh)
{
	CBikeData *b = BIKE(veh);

	VEH(veh)->bIsDamaged = false;
	b->bIsOnFire = false;
	b->m_wheelStatus[0] = WHEEL_STATUS_OK;
	b->m_wheelStatus[1] = WHEEL_STATUS_OK;
}

void
Bike_SetupModelNodes(CVehicle *veh)
{
	// Clear the node array in C before filling it
	Bike_ClearNodes(BIKE(veh));
	ClumpModelInfo_FillFrameArray((RpClump*)ENT(veh)->m_rwObject, (RwFrame**)BIKE(veh)->m_aBikeNodes);
}

void
Bike_ReduceHornCounter(CVehicle *veh)
{
	CVehicleData *v = VEH(veh);

	if(v->m_nCarHornTimer != 0)
		v->m_nCarHornTimer--;
}

#ifdef COMPATIBLE_SAVES
void
Bike_Save(CVehicle *veh, uint8 **buf)
{
	Vehicle_SaveImpl(veh, buf);
	// Transfer save data through the C buffer API with explicit sizes
	ZeroSaveBuf(buf, 1260 - 672);
}

void
Bike_Load(CVehicle *veh, uint8 **buf)
{
	Vehicle_LoadImpl(veh, buf);
	// Transfer save data through the C buffer API with explicit sizes
	SkipSaveBuf(buf, 1260 - 672);
}
#endif
//- rouz edit (Claude)
