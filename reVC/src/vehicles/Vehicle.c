//+ rouz edit (Claude)
// The base vehicle, in C
#include "common.h"
#include "main.h"

#include "General.h"
#include "Timer.h"
#include "Pad.h"
#include "Vehicle.h"
#include "VehicleLogic.h"
#include "AutomobileLayout.h"
#include "Pools.h"
#include "HandlingMgr.h"
#include "CarCtrl.h"
#include "Population.h"
#include "ModelIndices.h"
#include "World.h"
#include "WorldLogic.h"
#include "VehicleRules.h"
#include "WheelIndices.h"
#include "Automobile.h"
#include "Lights.h"
#include "PointLights.h"
#include "Renderer.h"
#include "VisibilityPlugins.h"
#include "DMAudio.h"
#include "Radar.h"
#include "Fire.h"
#include "Darkel.h"
#include "Streaming.h"
#include "Camera.h"
#include "Stats.h"
#include "Garages.h"
#include "Wanted.h"
#include "SurfaceTable.h"
#include "Particle.h"
#include "WaterLevel.h"
#include "Timecycle.h"
#include "Weather.h"
#include "Coronas.h"
#include "SaveBuf.h"
#include "InputState.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "PlayerInfo.h"
#include "Weapon.h"
#include "DamageManager.h"
#include "Collision.h"
#include "CollisionModel.h"
#include "ColModel.h"
#include "PedModelInfo.h"
#include "VehicleModelInfo.h"
#include "BaseModelInfo.h"
#include "ModelRegistry.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "Physical.h"
#include "PhysicalForces.h"
#include "VectorMath.h"
#include "Matrix.h"

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define AUTO(e) (&((CAutomobileStruct*)ENTCHK(e, ENTCHK_AUTO))->automobile) // rouz edit (Claude)

// The cheat flags, the class statics of CVehicle refer to these
bool Vehicle_bWheelsOnlyCheat;
bool Vehicle_bAllDodosCheat;
bool Vehicle_bCheat3;
bool Vehicle_bCheat4;
bool Vehicle_bCheat5;
bool Vehicle_bCheat8;
bool Vehicle_bCheat9;
bool Vehicle_bCheat10;
bool Vehicle_bHoverCheat;
bool Vehicle_bAllTaxisHaveNitro;
bool Vehicle_m_bDisableMouseSteering = true;
bool Vehicle_bDisableRemoteDetonation;
bool Vehicle_bDisableRemoteDetonationOnContact;
#ifndef MASTER
bool Vehicle_m_bDisplayHandlingInfo;
#endif

#ifdef FIX_BUGS
// I think they meant that
#define DAMAGE_FLEE_IN_CAR_PROBABILITY_VALUE (MYRAND_MAX * 35 / 100)
#define DAMAGE_FLEE_ON_FOOT_PROBABILITY_VALUE (MYRAND_MAX * 70 / 100)
#else
#define DAMAGE_FLEE_IN_CAR_PROBABILITY_VALUE (35000)
#define DAMAGE_FLEE_ON_FOOT_PROBABILITY_VALUE (70000)
#endif
#define DAMAGE_HEALTH_TO_FLEE_ALWAYS (200.0f)
#define DAMAGE_HEALTH_TO_CATCH_FIRE (250.0f)

// Small vector helpers standing in for the CVector operators
static CVector V3(float x, float y, float z) { CVector v = { x, y, z }; return v; }
static CVector VAdd(CVector a, CVector b) { return V3(a.x+b.x, a.y+b.y, a.z+b.z); }
static CVector VSub(CVector a, CVector b) { return V3(a.x-b.x, a.y-b.y, a.z-b.z); }
static CVector VScale(CVector a, float s) { return V3(a.x*s, a.y*s, a.z*s); }
static CVector VNeg(CVector a) { return V3(-a.x, -a.y, -a.z); }
static float VDot(CVector a, CVector b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
static float VMagSqr(CVector a) { return VDot(a, a); }
static float VMag(CVector a) { return Sqrt(VMagSqr(a)); }
static CVector VCross(CVector a, CVector b) { return VectorMath_Cross(a, b); }
static CVector PV(PhysicalVec v) { return V3(v.x, v.y, v.z); }
static PhysicalVec ToPV(CVector v) { PhysicalVec p = { v.x, v.y, v.z }; return p; }
static CVector CV(CollisionVector3 v) { return V3(v.x, v.y, v.z); }

// CVector2D::Normalise
static void
Normalise2D(float *x, float *y)
{
	float sq = *x * *x + *y * *y;
	if(sq > 0.0f){
		float invsqrt = RecipSqrt(sq);
		*x *= invsqrt;
		*y *= invsqrt;
	}else
		*x = 1.0f;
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
static CVector
PointSpeed(void *e, CVector r)
{
	return Physical_GetSpeed(PHYS(e), r);
}

// CPhysical::GetMass(pos, dir)
static float
MassAt(void *e, CVector pos, CVector dir)
{
	CPhysicalData *ph = PHYS(e);
	return 1.0f / (VMagSqr(VCross(pos, dir))/ph->m_fTurnMass + 1.0f/ph->m_fMass);
}

static CColModel *
EntityColModel(void *e)
{
	return (CColModel*)((CBaseModelInfoData*)ModelRegistry_Get(ENT(e)->m_modelIndex))->m_colModel;
}

static bool IsCarV(CVehicle *veh) { return VEH(veh)->m_vehType == VEHICLE_TYPE_CAR; }
static bool IsBikeV(CVehicle *veh) { return VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE; }
static bool IsBoatV(CVehicle *veh) { return VEH(veh)->m_vehType == VEHICLE_TYPE_BOAT; }
static bool IsTrainV(CVehicle *veh) { return VEH(veh)->m_vehType == VEHICLE_TYPE_TRAIN; }

static void
AddParticle(int32 type, CVector pos, CVector dir, CEntity *ent, float size)
{
	Particle_AddParticle(type, &pos, &dir, ent, size, 0, 0, 0, 0);
}

void
Vehicle_Construct(CVehicle *veh, uint8 CreatedBy)
{
	int i;
	CEntityData *e = ENT(veh);
	CVehicleData *v = VEH(veh);

	// Initialize the plain autopilot before any original vehicle constructor statement
	AutoPilot_Init(&v->AutoPilot);

	v->m_nCurrentGear = 1;
	v->m_fChangeGearTime = 0.0f;
	v->m_fSteerInput = 0.0f;
	e->m_type = ENTITY_TYPE_VEHICLE;
	v->VehicleCreatedBy = CreatedBy;
	v->m_nRouteSeed = 0;
	v->bIsLocked = false;
	v->bIsLawEnforcer = false;
	v->bIsAmbulanceOnDuty = false;
	v->bIsFireTruckOnDuty = false;
#ifdef FIX_BUGS
	v->bIsHandbrakeOn = false;
#endif
	CarCtrl_UpdateCarCount(veh, false);
	v->m_fHealth = 1000.0f;
	v->bEngineOn = true;
	v->bFreebies = true;
	v->pDriver = nil;
	v->m_nNumPassengers = 0;
	v->m_nNumGettingIn = 0;
	v->m_nGettingInFlags = 0;
	v->m_nGettingOutFlags = 0;
	v->m_nNumMaxPassengers = ARRAY_SIZE(v->pPassengers);
	for(i = 0; i < v->m_nNumMaxPassengers; i++)
		v->pPassengers[i] = nil;
	v->m_nBombTimer = 0;
	v->m_pBlowUpEntity = nil;
	v->m_nPacManPickupsCarried = 0;
	v->bComedyControls = false;
	v->bCraneMessageDone = false;
	v->bExtendedRange = false;
	v->bTakeLessDamage = false;
	v->bIsDamaged = false;
	v->bFadeOut = false;
	v->bIsBeingCarJacked = false;
	v->m_nTimeOfDeath = 0;
	v->m_pCarFire = nil;
	v->bHasBeenOwnedByPlayer = false;
	v->bCreateRoadBlockPeds = false;
	v->bCanBeDamaged = true;
	v->bUsingSpecialColModel = false;
	v->bOccupantsHaveBeenGenerated = false;
	v->bGunSwitchedOff = false;
	v->m_nGunFiringTime = 0;
	v->m_nTimeBlocked = 0;
	v->bLightsOn = false;
	v->bVehicleColProcessed = false;
	v->m_numPedsUseItAsCover = 0;
	v->bIsCarParkVehicle = false;
	v->bHasAlreadyBeenRecorded = false;
	v->m_bSirenOrAlarm = false;
	v->m_nCarHornTimer = 0;
	v->m_nCarHornPattern = 0;
	v->m_nCarHornDelay = 0;
	v->bPartOfConvoy = false;
	v->bHeliMinimumTilt = false;
	v->bAudioChangingGear = false;
	v->bIsDrowning = false;
	v->bTyresDontBurst = false;
	v->bCreatedAsPoliceVehicle = false;
	v->bRestingOnPhysical = false;
	v->bParking = false;
	v->bCanPark = General_GetRandomNumberInRangeFloat(0.0f, 1.0f) < 0.0f;	// never true. probably doesn't work very well
	v->bIsVan = false;
	v->bIsBus = false;
	v->bIsBig = false;
	v->bLowVehicle = false;

	v->m_bombType = CARBOMB_NONE;
	v->bDriverLastFrame = false;
	v->m_pBombRigger = nil;

	v->m_nSetPieceExtendedRangeTime = 0;
	v->m_nAlarmState = 0;
	v->m_nDoorLock = CARLOCK_UNLOCKED;
	v->m_nLastWeaponDamage = -1;
	v->m_pLastDamageEntity = nil;
	v->m_fMapObjectHeightAhead = v->m_fMapObjectHeightBehind = 0.0f;
	PHYS(veh)->m_audioEntityId = DMAudio_CreateEntity(AUDIOTYPE_PHYSICAL, veh);
	if(PHYS(veh)->m_audioEntityId >= 0)
		DMAudio_SetEntityStatus(PHYS(veh)->m_audioEntityId, TRUE);
	//m_nRadioStation = CGeneral::GetRandomNumber() % NUM_RADIOS;
	switch(e->m_modelIndex){
	case MI_HUNTER:
	case MI_ANGEL:
	case MI_FREEWAY:
		v->m_nRadioStation = V_ROCK;
		break;
	case MI_RCBARON:
	case MI_RCBANDIT:
	case MI_RCRAIDER:
	case MI_RCGOBLIN:
	case MI_TOPFUN:
	case MI_CADDY:
	case MI_BAGGAGE:
		v->m_nRadioStation = RADIO_OFF;
		break;
	default:
		v->m_nRadioStation = General_GetRandomNumber() % NUM_RADIOS;
		break;
	}
	v->m_pCurGroundEntity = nil;
	v->m_bRainAudioCounter = 0;
	v->m_bRainSamplesCounter = 0;
	v->m_comedyControlState = 0;
	v->m_aCollPolys[0].valid = false;
	v->m_aCollPolys[1].valid = false;
	v->AutoPilot.m_nCarMission = MISSION_NONE;
	v->AutoPilot.m_nTempAction = TEMPACT_NONE;
	v->AutoPilot.m_nTimeToStartMission = (*Timer_GetTimeInMilliseconds());
	v->AutoPilot.m_bStayInCurrentLevel = false;
	v->AutoPilot.m_bIgnorePathfinding = false;
	v->AutoPilot.m_nSwitchDistance = 20;
}

void
Vehicle_Destruct(CVehicle *veh)
{
	int i;
	CVehicleData *v = VEH(veh);
	CPhysicalData *ph = PHYS(veh);

	v->m_nAlarmState = 0;
	if (ph->m_audioEntityId >= 0){
		DMAudio_DestroyEntity(ph->m_audioEntityId);
		ph->m_audioEntityId = -5;
	}
	Radar_ClearBlipForEntity(BLIP_CAR, CPool_GetIndex(Pools_GetVehiclePool(), veh));
	if (v->pDriver)
		Entity_FlagToDestroyWhenNextProcessed((CEntity*)v->pDriver);
	for (i = 0; i < v->m_nNumMaxPassengers; i++){
		if (v->pPassengers[i])
			Entity_FlagToDestroyWhenNextProcessed((CEntity*)v->pPassengers[i]);
	}
	if (v->m_pCarFire)
		Fire_Extinguish(v->m_pCarFire);
	CarCtrl_UpdateCarCount(veh, true);
	if (v->bIsAmbulanceOnDuty){
		CarCtrl_NumAmbulancesOnDuty--;
		v->bIsAmbulanceOnDuty = false;
	}
	if (v->bIsFireTruckOnDuty){
		CarCtrl_NumFiretrucksOnDuty--;
		v->bIsFireTruckOnDuty = false;
	}

	//+ rouz edit (Claude)
	// Let go of the cheats' hold on this vehicle, the next vehicle given its place in the pool would otherwise inherit the remote control and the flight
	if (rouz.rc_veh == veh) {
		rouz.rc_veh = NULL;
		rouz.remote_control = 0;
	}
	if (rouz.bomb_veh == veh) {
		rouz.bomb_veh = NULL;
		rouz.remote_bomb = 0;
	}
	if (rouz.glue_veh == veh)
		rouz.glue_veh = NULL;
	if (rouz.ctrl_veh == veh)
		rouz.ctrl_veh = NULL;
	//- rouz edit (Claude)
}

// CVehicle's own SetModelIndex, for the subclasses
void
Vehicle_SetModelIndexImpl(CVehicle *veh, uint32 id)
{
	CVehicleData *v = VEH(veh);
	Entity_SetModelIndexImpl((CEntity*)veh, id);
	v->m_aExtras[0] = VehicleModelInfo_ms_compsUsed[0];
	v->m_aExtras[1] = VehicleModelInfo_ms_compsUsed[1];
	v->m_nNumMaxPassengers = VehicleModelInfo_GetMaximumNumberOfPassengersFromNumberOfDoors(id);
}

bool
Vehicle_SetupLightingImpl(CVehicle *veh)
{
	// Use the complete C lighting owner and its borrowed SDK handles
	Lights_ActivateDirectional();
	Lights_SetAmbientColoursForPedsCarsAndObjects();

	if(ENT(veh)->bRenderScorched){
		Lights_WorldReplaceNormalLightsWithScorched(Scene.world, 0.1f);
	}else{
		CVector coors = Position(veh);
		// Enter the C point-light algorithm with the original owner expressions
		float lighting = PointLights_GenerateLightsAffectingObjectLegacy(&coors);
		if(lighting != 1.0f){
			Lights_SetAmbientAndDirectionalColours(lighting);
			return true;
		}
	}

	return false;
}

void
Vehicle_RemoveLightingImpl(CVehicle *veh, bool reset)
{
	Renderer_RemoveVehiclePedLights((CEntity*)veh, reset);
}

bool
Vehicle_IsClearToDriveAwayImpl(CVehicle *veh)
{
	CColPoint point;
	float length = Box_GetSize(&EntityColModel(veh)->boundingBox).y;
	CEntity *ent = nil;
	CVector front = VScale(Forward(veh), length*0.5f + 3.0f);
	CVector from = VAdd(Position(veh), front);
	CVector to = Position(veh);
	return !World_ProcessLineOfSightP(&from, &to,
			&point, &ent, true, true, false, false, false, true, true, false) ||
		ent == (CEntity*)veh;
}

float
Vehicle_GetHeightAboveRoadImpl(CVehicle *veh)
{
	return -1.0f * EntityColModel(veh)->boundingBox.min.z;
}

void
Vehicle_FlyingControl(CVehicle *veh, int32 flightModel)
{
	CVehicleData *v = VEH(veh);
	CPhysicalData *ph = PHYS(veh);
	float timeStep = *Timer_GetTimeStep();
	CPad *pad = Pad_GetPad(0);

	if(v->pFlyingHandling == nil)
		return;

	switch(flightModel){
	case FLIGHT_MODEL_DODO:
	{
		// This seems pretty magic

		// Move Left/Right
		float moveSpeed = VMag(PV(ph->m_vecMoveSpeed));
		float sideSpeed = VDot(PV(ph->m_vecMoveSpeed), Right(veh));
		// Delegate the forces of the Dodo to the C implementation
		float sideImpulse = VehicleLogic_DodoImpulse(sideSpeed, moveSpeed);
		float fwdSpeed = VDot(PV(ph->m_vecMoveSpeed), Forward(veh));
		float magic = VehicleLogic_DodoMagic(VMagSqr(PV(ph->m_vecMoveSpeed)), fwdSpeed);
		float turnImpulse = VehicleLogic_DodoTurnForce(sideImpulse, 0.003f, v->m_fSteerAngle, 0.001f, magic, ph->m_fTurnMass, timeStep);
		TurnForce(veh, VScale(Right(veh), turnImpulse), VScale(Forward(veh), -4.0f));

		float impulse = VehicleLogic_DodoSideForce(sideImpulse, magic, ph->m_fMass, timeStep);
		MoveForce(veh, VScale(Right(veh), impulse));
		TurnForce(veh, VScale(Right(veh), impulse), VScale(Up(veh), 2.0f));


		// Move Up/Down
		moveSpeed = VMag(PV(ph->m_vecMoveSpeed));
		float upSpeed = VDot(PV(ph->m_vecMoveSpeed), Up(veh));
		float upImpulse = VehicleLogic_DodoImpulse(upSpeed, moveSpeed);
		turnImpulse = VehicleLogic_DodoTurnForce(upImpulse, 0.002f, -Pad_GetSteeringUpDown(pad)/128.0f, 0.001f, magic, ph->m_fTurnMass, timeStep);
		TurnForce(veh, VScale(Up(veh), turnImpulse), VScale(Forward(veh), -4.0f));

		impulse = VehicleLogic_DodoLiftForce(upImpulse, magic, ph->m_fMass, timeStep, GRAVITY, Position(veh).z);
		CVector com = MatTimes3x3(veh, PV(ph->m_vecCentreOfMass));
		MoveForce(veh, VScale(Up(veh), impulse));
		TurnForce(veh, VScale(Up(veh), impulse), VAdd(VScale(Up(veh), 2.0f), com));


		// Delegate the resistance per time step to the C implementation
		ph->m_vecTurnSpeed.y *= VehicleLogic_ResistancePerStep(0.9f, timeStep);


		// Delegate the limits of the speeds to the C implementation
		ph->m_vecMoveSpeed = ToPV(VScale(PV(ph->m_vecMoveSpeed), VehicleLogic_SpeedLimitScale(VMagSqr(PV(ph->m_vecMoveSpeed)), 1.5f)));
		ph->m_vecTurnSpeed = ToPV(VScale(PV(ph->m_vecTurnSpeed), VehicleLogic_SpeedLimitScale(VMagSqr(PV(ph->m_vecTurnSpeed)), 0.2f)));
		break;
	}

	case FLIGHT_MODEL_RCPLANE:
	case FLIGHT_MODEL_SEAPLANE:
	case FLIGHT_MODEL_PLANE_UNUSED:
	case FLIGHT_MODEL_PLANE:
	{
		tFlyingHandlingData *fh = v->pFlyingHandling;
		float fSteerLR = Pad_GetSteeringLeftRight(pad) / 128.0f;
		float fSteerUD = Pad_GetSteeringUpDown(pad) / 128.0f;
		float fGunUD = Abs(Pad_GetCarGunUpDown(pad));
#ifdef FREE_CAM
		if(!Camera_GetFreeCam() || (Camera_GetFreeCam() && !Input_affectedByController))
#endif
		if(fGunUD > 1.0f)
			fSteerUD = -Pad_GetCarGunUpDown(pad) / 128.0f;

		// Delegate the factor that stretches the input of the stick to the C implementation
		float fSteerMult = VehicleLogic_PlaneSteerMultiplier(fSteerUD, fSteerLR);

		fSteerLR *= fSteerMult;
		fSteerUD *= -fSteerMult;

		// thrust
		float fThrust = fh->fThrust;
		float fThrustFallOff = fh->fThrustFallOff;
		float fThrustFallOffBack = fh->fThrustFallOff * 8.0f;
#ifdef BETTER_ALLCARSAREDODO_CHEAT
		if (Vehicle_bAllDodosCheat && !(v->pHandling->Flags & HANDLING_IS_PLANE)) {
			fThrust = v->pHandling->Transmission.fEngineAcceleration
				* (v->pHandling->Transmission.nDriveType == '4' ? 4.0f : 2.0f);
			fThrust = 5.0f * General_MaxFloat(fThrust, fh->fThrust); //tweak: (cars engines too weak to thrust car on air)
			fThrustFallOff = General_MinFloat(0.7f / v->pHandling->Transmission.fMaxVelocity, fThrustFallOff); //tweak: (use 0.7 instead of 1.0 to make cars 30% faster)
			fThrustFallOffBack = -1.0f / v->pHandling->Transmission.fMaxReverseVelocity;
		}
#endif
		float fForwSpeed = VDot(PV(ph->m_vecMoveSpeed), Forward(veh));
		CVector vecTail = VScale(Forward(veh), EntityColModel(veh)->boundingBox.min.y);
		float fPedalState = (Pad_GetAccelerate(pad) - Pad_GetBrake(pad)) / 255.0f;
		// Delegate the acceleration of the engine to the C implementation
		float fThrustAccel = VehicleLogic_PlaneThrustAccel(fPedalState, fForwSpeed, fThrust, fThrustFallOff, fThrustFallOffBack,
			flightModel == FLIGHT_MODEL_PLANE_UNUSED, flightModel == FLIGHT_MODEL_PLANE);
		MoveForce(veh, VScale(VScale(Forward(veh), fThrustAccel), ph->m_fMass * timeStep));

		// left/right
		float fSideSpeed = -VDot(PV(ph->m_vecMoveSpeed), Right(veh));
		// Delegate the sideways acceleration to the C implementation
		float fSideSlipAccel = VehicleLogic_SideSlipAccel(fh->fSideSlip, fSideSpeed);
		MoveForce(veh, VScale(VScale(Right(veh), ph->m_fMass), fSideSlipAccel * timeStep));

		float fYaw = -VDot(PointSpeed(veh, vecTail), Right(veh));
		// Delegate the acceleration around the yaw axis to the C implementation
		float fYawAccel = VehicleLogic_PlaneAxisAccel(fh->fYawStab, fYaw, fh->fYaw, fSteerLR, fForwSpeed);
		TurnForce(veh, VScale(VScale(Right(veh), fYawAccel), ph->m_fTurnMass * timeStep), vecTail);

		float fDirectionMultiplier = 0.0f;
		if (flightModel == FLIGHT_MODEL_RCPLANE) {
			fDirectionMultiplier = Pad_GetLookRight(pad);
			if (Pad_GetLookLeft(pad))
				fDirectionMultiplier = -1;
		}
		// Delegate the acceleration around the roll axis to the C implementation
		float fRollAccel = VehicleLogic_PlaneRollAccel(flightModel == FLIGHT_MODEL_RCPLANE, fDirectionMultiplier, fSteerLR, fh->fRoll);
		TurnForce(veh, VScale(VScale(VScale(VScale(Right(veh), fRollAccel), fForwSpeed), ph->m_fTurnMass), timeStep), Up(veh));

		CVector fwd = Forward(veh);
		CVector vecFRight = VCross(fwd, V3(0.0f, 0.0f, 1.0f));
		CVector vecStabilise = (Up(veh).z > 0.0f) ? vecFRight : VNeg(vecFRight);
		// Delegate the speed of the stabilisation to the C implementation
		float fStabiliseSpeed = VehicleLogic_PlaneRollStabilise(fh->fRollStab, Right(veh).z, VDot(Right(veh), vecStabilise), Forward(veh).z);
		TurnForce(veh, VScale(Right(veh), fStabiliseSpeed * ph->m_fTurnMass), Up(veh)); // no (*Timer_GetTimeStep()), is it right?

		// up/down
		float fTail = -VDot(PointSpeed(veh, vecTail), Up(veh));
		// Delegate the acceleration around the pitch axis to the C implementation
		float fPitchAccel = VehicleLogic_PlaneAxisAccel(fh->fPitchStab, fTail, fh->fPitch, fSteerUD, fForwSpeed);
		TurnForce(veh, VScale(VScale(Up(veh), fPitchAccel * ph->m_fTurnMass), timeStep), vecTail);

		float fLift = VDot(PV(ph->m_vecMoveSpeed), Up(veh)) / General_MaxFloat(0.01f, VMag(PV(ph->m_vecMoveSpeed))); //accel*angle
		// Delegate the lift to the C implementation
		float fLiftAccel = VehicleLogic_PlaneLiftAccel(fh->fFormLift, fh->fAttackLift, fLift, fForwSpeed);
		float fLiftImpulse = fLiftAccel * ph->m_fMass * timeStep;
		if (GRAVITY * timeStep * ph->m_fMass < fLiftImpulse) {
			if (flightModel == FLIGHT_MODEL_RCPLANE && Position(veh).z > 50.0f)
				fLiftImpulse = timeStep * 0.9f*GRAVITY * ph->m_fMass;
			else if (flightModel == FLIGHT_MODEL_SEAPLANE && Position(veh).z > 80.0f)
				fLiftImpulse = timeStep * 0.9f*GRAVITY * ph->m_fMass;
#ifdef BETTER_ALLCARSAREDODO_CHEAT
			else if(Vehicle_bAllDodosCheat && Position(veh).z > 170.0f)
				fLiftImpulse = timeStep * 0.9f * GRAVITY * ph->m_fMass;
#endif
		}
		MoveForce(veh, VScale(Up(veh), fLiftImpulse));

		CVector vecResistance = V3(fh->vecTurnRes.x, fh->vecTurnRes.y, fh->vecTurnRes.z);
		// Delegate the resistance per time step to the C implementation
		float rX = VehicleLogic_ResistancePerStep(vecResistance.x, timeStep);
		float rZ = VehicleLogic_ResistancePerStep(vecResistance.z, timeStep);
		CVector vecTurnSpeed = TimesMat3x3(PV(ph->m_vecTurnSpeed), veh);
		vecTurnSpeed.x *= rX;
		// Delegate the resistance to rolling to the C implementation
		float fResistance = VehicleLogic_PlaneRollResistance(vecTurnSpeed.y, vecResistance.y, fh->vecSpeedRes.y, timeStep);
		vecTurnSpeed.z *= rZ;
		ph->m_vecTurnSpeed = ToPV(MatTimes3x3(veh, vecTurnSpeed));
		TurnForce(veh, VScale(VNeg(Up(veh)), fResistance * ph->m_fTurnMass), VAdd(Right(veh), MatTimes3x3(veh, PV(ph->m_vecCentreOfMass))));


		// Delegate the limits of the speeds to the C implementation
		ph->m_vecMoveSpeed = ToPV(VScale(PV(ph->m_vecMoveSpeed), VehicleLogic_SpeedLimitScale(VMagSqr(PV(ph->m_vecMoveSpeed)), 1.5f)));
		ph->m_vecTurnSpeed = ToPV(VScale(PV(ph->m_vecTurnSpeed), VehicleLogic_SpeedLimitScale(VMagSqr(PV(ph->m_vecTurnSpeed)), 0.2f)));
		break;
	}
	case FLIGHT_MODEL_RCHELI:
	case FLIGHT_MODEL_HELI:
	{
#ifdef RESTORE_ALLCARSHELI_CHEAT
		tFlyingHandlingData* flyingHandling = bAllCarCheat && !(v->pHandling->Flags & HANDLING_IS_HELI) ? HandlingMgr_GetFlyingPointer(&mod_HandlingManager, HANDLING_MAVERICK) : v->pFlyingHandling;
#else
		tFlyingHandlingData* flyingHandling = v->pFlyingHandling;
#endif
		// Delegate the resistance per time step to the C implementation
		float rm = VehicleLogic_ResistancePerStep(flyingHandling->fMoveRes, timeStep);
		ph->m_vecMoveSpeed = ToPV(VScale(PV(ph->m_vecMoveSpeed), rm));
		if (ENT(veh)->m_status != STATUS_PLAYER && ENT(veh)->m_status != STATUS_PLAYER_REMOTE)
			return;
		float fUpSpeed = VDot(PV(ph->m_vecMoveSpeed), Up(veh));
		float fPedalState = (Pad_GetAccelerate(pad) - Pad_GetBrake(pad)) / 255.0f;
		if(flightModel == FLIGHT_MODEL_RCHELI)
			MoveForce(veh, VScale(VScale(V3(0.0f, 0.0f, 0.5f), GRAVITY), ph->m_fMass * timeStep));

		// Delegate the thrust of the helicopter to the C implementation
		float fThrust = VehicleLogic_HeliThrust(fPedalState, flightModel == FLIGHT_MODEL_RCHELI, flyingHandling->fThrust, flyingHandling->fThrustFallOff, fUpSpeed, Position(veh).z);
		MoveForce(veh, VScale(VScale(VScale(Up(veh), GRAVITY), fThrust), ph->m_fMass * timeStep));

		// Delegate the lean of the helicopter to the C implementation
		float upRight, upFwd;
		VehicleLogic_HeliStabilise(Up(veh).z, Right(veh).z, Forward(veh).z, flyingHandling->fFormLift, &upRight, &upFwd);
		float upImpulseRight = -upRight * flyingHandling->fAttackLift * ph->m_fTurnMass * timeStep;
		TurnForce(veh, VScale(Up(veh), upImpulseRight), Right(veh));

		float upImpulseFwd = -upFwd * flyingHandling->fAttackLift * ph->m_fTurnMass * timeStep;
		TurnForce(veh, VScale(Up(veh), upImpulseFwd), Forward(veh));

		float fRoll, fPitch, fYaw;
		if (Vehicle_bCheat5) {
			fPitch = Pad_GetSteeringUpDown(pad) / 128.0f;
			fRoll = Pad_GetLookLeft(pad);
			if (Pad_GetLookRight(pad))
				fRoll = -1.0f;
			fYaw = Pad_GetSteeringLeftRight(pad) / 128.0f;
		} else {
			fPitch = Pad_GetSteeringUpDown(pad) / 128.0f;
			fRoll = -Pad_GetSteeringLeftRight(pad) / 128.0f;
			fYaw = Pad_GetLookRight(pad);
			if (Pad_GetLookLeft(pad))
				fYaw = -1.0f;
#ifdef FREE_CAM
			if (!Camera_GetFreeCam() || (Camera_GetFreeCam() && !Input_affectedByController))
#endif
			if(Abs(Pad_GetCarGunLeftRight(pad)) > 1.0f)
				fYaw = Pad_GetCarGunLeftRight(pad) / 128.0f;
		}
#ifdef FREE_CAM
		if(!Camera_GetFreeCam() || (Camera_GetFreeCam() && !Input_affectedByController))
#endif
		if(Abs(Pad_GetCarGunUpDown(pad)) > 1.0f)
			fPitch = -Pad_GetCarGunUpDown(pad) / 128.0f;
		if (Pad_GetHorn(pad)) {
			fYaw = 0.0f;
			fPitch = VehicleLogic_StabilityClamp(flyingHandling->fPitchStab, VDot(PV(ph->m_vecMoveSpeed), Forward(veh)));
			fRoll = VehicleLogic_StabilityClamp(flyingHandling->fRollStab, VDot(PV(ph->m_vecMoveSpeed), Right(veh)));
		}
		TurnForce(veh, VScale(VScale(VScale(Up(veh), fPitch), flyingHandling->fPitch), ph->m_fTurnMass * timeStep), Forward(veh));
		TurnForce(veh, VScale(VScale(VScale(Up(veh), fRoll), flyingHandling->fRoll), ph->m_fTurnMass * timeStep), Right(veh));

		float fSideSpeed = -VDot(PV(ph->m_vecMoveSpeed), Right(veh));
		// Delegate the sideways acceleration to the C implementation
		float fSideSlipAccel = VehicleLogic_SideSlipAccel(flyingHandling->fSideSlip, fSideSpeed);
		MoveForce(veh, VScale(VScale(Right(veh), ph->m_fMass), fSideSlipAccel * timeStep));
		float fYawAccel = flyingHandling->fYawStab * fSideSpeed * Abs(fSideSpeed) + flyingHandling->fYaw * fYaw;
		TurnForce(veh, VScale(VScale(Right(veh), fYawAccel), ph->m_fTurnMass * timeStep), VNeg(Forward(veh)));

		TurnForce(veh, VScale(VScale(VScale(Forward(veh), fYaw), flyingHandling->fYaw), ph->m_fTurnMass * timeStep), Right(veh));

		// Delegate the resistance per time step to the C implementation
		float rX = VehicleLogic_ResistancePerStep(flyingHandling->vecTurnRes.x, timeStep);
		float rY = VehicleLogic_ResistancePerStep(flyingHandling->vecTurnRes.y, timeStep);
		CVector vecTurnSpeed = TimesMat3x3(PV(ph->m_vecTurnSpeed), veh);
		// Delegate the resistance to yawing to the C implementation
		float fResistance;
		float fResistanceMultiplier = VehicleLogic_HeliYawResistance(vecTurnSpeed.z, flyingHandling->vecTurnRes.z, flyingHandling->vecSpeedRes.z, timeStep, &fResistance);
		vecTurnSpeed.x *= rX;
		vecTurnSpeed.y *= rY;
		vecTurnSpeed.z *= fResistanceMultiplier;
		ph->m_vecTurnSpeed = ToPV(MatTimes3x3(veh, vecTurnSpeed));
		TurnForce(veh, VScale(VNeg(Right(veh)), fResistance * ph->m_fTurnMass), VAdd(Forward(veh), MatTimes3x3(veh, PV(ph->m_vecCentreOfMass))));
		break;
	}
	}
}

static CColModel rotorColModel;
static bool rotorColModelInited;
static CColSphere rotorColSphere;
float ROTOR_SEMI_THICKNESS = 0.05f;
float ROTOR_TURN_SPEED = 0.2f;
float ROTOR_DISGUARD_MULT = 0.3f;
float ROTOR_COL_ELASTICITY = 1.0f;
float ROTOR_COL_TURNMULT = -0.001f;
float ROTOR_DEFAULT_DAMAGE = 100.0f;

static void
DestroyStaticRotorModel(void)
{
	// Release the rotor model through the complete C owner at process exit
	ColModel_Destroy(&rotorColModel);
}

// The rotor model is built on first use and released at exit
static void
InitStaticRotorModel(void)
{
	if(rotorColModelInited)
		return;
	rotorColModelInited = true;
	ColModel_Init(&rotorColModel);
	atexit(DestroyStaticRotorModel);
}

bool
Vehicle_BladeColSectorList(CVehicle *veh, CPtrList *list, CColModel *rotorModel, CMatrix *matrix, int16 rotorType, float damageMult)
{
	int i;
	CPhysicalData *ph = PHYS(veh);
	CVector axis = V3(0.0f, 0.0f, 0.0f);
	CVector turnSpeed = V3(0.0f, 0.0f, 0.0f);
	CVector mRight = V3(matrix->rx, matrix->ry, matrix->rz);
	CVector mFwd = V3(matrix->fx, matrix->fy, matrix->fz);
	CVector mUp = V3(matrix->ux, matrix->uy, matrix->uz);
	CPtrNode *node;
	switch(rotorType){
	case ROTOR_TOP:
		turnSpeed.z = -ROTOR_TURN_SPEED;
		axis = VNeg(mUp);
		break;
	case ROTOR_BOTTOM:
		turnSpeed.z = ROTOR_TURN_SPEED;
		axis = mUp;
		break;

	case ROTOR_FRONT:
		turnSpeed.y = -ROTOR_TURN_SPEED;
		axis = VNeg(mFwd);
		break;
	case ROTOR_BACK:
		turnSpeed.y = ROTOR_TURN_SPEED;
		axis = mFwd;
		break;

	case ROTOR_RIGHT:
		turnSpeed.x = -ROTOR_TURN_SPEED;
		axis = VNeg(mRight);
		break;
	case ROTOR_LEFT:
		turnSpeed.x = ROTOR_TURN_SPEED;
		axis = mRight;
		break;
	}
	turnSpeed = VectorMath_MatrixTimesVector3x3((const float (*)[4])matrix->f, turnSpeed);
	CVector center = CV(rotorModel->boundingSphere.center);
	center = VectorMath_MatrixTimesVector((const float (*)[4])matrix->f, center);

	for(node = list->first; node; node = node->next) {
		CEntity *entity = (CEntity *)node->item;
		CEntityData *ed = ENT(entity);
		if(entity == (CEntity*)veh ||
		   !ed->bUsesCollision ||
		   ed->m_scanCode == World_GetCurrentScanCode())
			continue;

		ed->m_scanCode = World_GetCurrentScanCode();

		int numCollisions;
		CColModel *entityCol;
		if(Entity_IsPed(ed))
			entityCol = PedModelInfo_AnimatePedColModelSkinned((PedModelInfoC*)ModelRegistry_Get(ed->m_modelIndex), (RpClump*)ed->m_rwObject);
		else
			entityCol = EntityColModel(entity);
		if(entityCol)
			numCollisions = CollisionModel_ProcessColModels((const float (*)[4])matrix->f, rotorModel, (const float (*)[4])MAT(entity)->f, entityCol,
				World_m_aTempColPts, nil, nil, &Collision_ms_colModelCache);
		else
			numCollisions = 0;

		if(numCollisions > 0 && Entity_IsPed(ed)){
			CPed *ped = (CPed*)entity;
			CPedData *pd = PED(ped);
			CVector d = VSub(Position(veh), Position(entity));
			float dirX = d.x, dirY = d.y;
			Normalise2D(&dirX, &dirY);
			int localDir = Ped_GetLocalDirection(entity, dirX, dirY);
			if(pd->m_attachedTo == nil){
				pd->bIsStanding = false;
				Physical_ApplyMoveForce(PHYS(ped), -5.0f*dirX, -5.0f*dirY, 5.0f);
			}
			Ped_InflictDamage(entity, (CEntity*)veh, WEAPONTYPE_RUNOVERBYCAR, 1000.0f, PEDPIECE_TORSO, localDir);

			if(Game_nastyGame && Entity_IsOnScreen(entity)){
				for(i = 0; i < 16; i++)
					AddParticle(PARTICLE_BLOOD_SMALL, Position(ped), VScale(V3(dirX, dirY, 1.0f), 0.01f), nil, 0.0f);
				AddParticle(PARTICLE_TEST, Position(ped), V3(0.0f, 0.0f, 0.02f), nil, 0.1f);
				AddParticle(PARTICLE_TEST, VAdd(Position(ped), V3(0.0f, 0.0f, 0.2f)), V3(0.0f, 0.0f, -0.01f), nil, 0.1f);
			}
		}else if(numCollisions > 0 && ed->m_modelIndex != MI_MISSILE){
			float impulse = 0.0f;
			bool hadCollision = false;
			float savedElasticity = ph->m_fElasticity;
			ph->m_fElasticity = ROTOR_COL_ELASTICITY;

			for(i = 0; i < numCollisions; i++){
				CVector colpos = CV(World_m_aTempColPts[i].point);
				CVector colnormal = CV(World_m_aTempColPts[i].normal);
				CVector localColpos = VSub(colpos, center);
				float axisDir = VDot(axis, localColpos);
				float colDir = VDot(colnormal, localColpos);

				// Delegate the check that the collision misses the rotor to the C implementation
				if(VehicleLogic_RotorMissesCollision(axisDir, colDir, ROTOR_SEMI_THICKNESS, ROTOR_DISGUARD_MULT))
					continue;

				hadCollision = true;
				colpos = VSub(colpos, VScale(axis, axisDir));	// get rid of axis component

				CVector tangentSpeed = VCross(turnSpeed, VSub(colpos, center));

				// Particles
				int j;
				for(j = 0; j < 4; j++){
					AddParticle(PARTICLE_SPARK_SMALL, colpos, VScale(VAdd(tangentSpeed, PV(ph->m_vecMoveSpeed)), 1.0f/2.0f), nil, 0.0f);
					AddParticle(PARTICLE_SPARK, colpos, VScale(colnormal, 0.1f), nil, 0.0f);
				}

				// Apply Collision
				if(IsCarV(veh)){
					CAutomobileData *heli = AUTO(veh);
					if(heli->m_aWheelSpeed[1] > 0.15f){
						Physical_ApplyCollisionSurface((CEntity*)veh, &World_m_aTempColPts[i], &impulse);
						TurnForce(veh, VScale(tangentSpeed, ph->m_fTurnMass*ROTOR_COL_TURNMULT), VSub(colpos, center));
						heli->m_aWheelSpeed[1] = 0.15f;
					}else if(heli->m_aWheelSpeed[1] < 0.075f && heli->m_aWheelSpeed[1] > 0.0f)
						heli->m_aWheelSpeed[1] *= -1.0f;
				}

				float damageImpulse = damageMult * General_MaxFloat(impulse, ROTOR_DEFAULT_DAMAGE*ph->m_fMass/3000.0f);
				if(damageImpulse > ph->m_fDamageImpulse)
					Physical_SetDamagedPieceRecordImpl((CEntity*)veh, 0, damageImpulse, entity, colnormal.x, colnormal.y, colnormal.z);

			}

			if(hadCollision && !Entity_IsPed(ed))
				DMAudio_ReportCollision((CEntity*)veh, entity, SURFACE_CAR_PANEL, SURFACE_TARMAC, 50.0f, 0.09f);
			ph->m_fElasticity = savedElasticity;
		}
	}
	return false;
}

bool
Vehicle_DoBladeCollision(CVehicle *veh, CVector pos, CMatrix *matrix, int16 rotorType, float radius, float damageMult)
{
	CVector max = V3(radius, radius, radius);
	CVector min = V3(-radius, -radius, -radius);
	int curX, curY;

	InitStaticRotorModel();

	switch(rotorType){
	case ROTOR_TOP:
	case ROTOR_BOTTOM:
		min.z = -ROTOR_SEMI_THICKNESS;
		max.z = ROTOR_SEMI_THICKNESS;
		break;
	case ROTOR_FRONT:
	case ROTOR_BACK:
		min.y = -ROTOR_SEMI_THICKNESS;
		max.y = ROTOR_SEMI_THICKNESS;
		break;
	case ROTOR_RIGHT:
	case ROTOR_LEFT:
		min.x = -ROTOR_SEMI_THICKNESS;
		max.x = ROTOR_SEMI_THICKNESS;
		break;
	}

	min = VAdd(min, pos);
	max = VAdd(max, pos);
	Box_Set(&rotorColModel.boundingBox, COLLISION_POINT_REF(min), COLLISION_POINT_REF(max));
	Sphere_Set(&rotorColModel.boundingSphere, radius, COLLISION_POINT_REF(pos));
	ColSphere_Set(&rotorColSphere, radius, COLLISION_POINT_REF(pos), 0, 0);
	rotorColModel.spheres = &rotorColSphere;
	rotorColModel.numSpheres = 1;

	pos = VectorMath_MatrixTimesVector((const float (*)[4])matrix->f, pos);
	bool hadCollision = false;
	// Delegate the range of sectors to the C implementation
	int32_t minX, minY, maxX, maxY;
	World_SectorRange(pos.x - radius, pos.y - radius, pos.x + radius, pos.y + radius, &minX, &minY, &maxX, &maxY);

	World_AdvanceCurrentScanCode();
	for(curY = minY; curY <= maxY; curY++) {
		for(curX = minX; curX <= maxX; curX++) {
			CSector *sector = World_GetSector(curX, curY);
			if(Vehicle_BladeColSectorList(veh, &sector->m_lists[ENTITYLIST_BUILDINGS], &rotorColModel, matrix, rotorType, damageMult))
				hadCollision = true;
			if(Vehicle_BladeColSectorList(veh, &sector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], &rotorColModel, matrix, rotorType, damageMult))
				hadCollision = true;
			if(Vehicle_BladeColSectorList(veh, &sector->m_lists[ENTITYLIST_VEHICLES], &rotorColModel, matrix, rotorType, damageMult))
				hadCollision = true;
			if(Vehicle_BladeColSectorList(veh, &sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], &rotorColModel, matrix, rotorType, damageMult))
				hadCollision = true;
			if(Vehicle_BladeColSectorList(veh, &sector->m_lists[ENTITYLIST_PEDS], &rotorColModel, matrix, rotorType, 0.0f))
				hadCollision = true;
			if(Vehicle_BladeColSectorList(veh, &sector->m_lists[ENTITYLIST_PEDS_OVERLAP], &rotorColModel, matrix, rotorType, 0.0f))
				hadCollision = true;
			if(Vehicle_BladeColSectorList(veh, &sector->m_lists[ENTITYLIST_OBJECTS], &rotorColModel, matrix, rotorType, damageMult))
				hadCollision = true;
			if(Vehicle_BladeColSectorList(veh, &sector->m_lists[ENTITYLIST_OBJECTS_OVERLAP], &rotorColModel, matrix, rotorType, damageMult))
				hadCollision = true;
		}
	}
	rotorColModel.spheres = nil;
	rotorColModel.numSpheres = 0;

	return hadCollision;
}


float fBurstSpeedMax = 0.3f;
float fBurstTyreMod = 0.13f;

void
Vehicle_ProcessWheel(CVehicle *veh, const CVector *wheelFwd, const CVector *wheelRight, const CVector *wheelContactSpeed, const CVector *wheelContactPoint,
	int32 wheelsOnGround, float thrust, float brake, float adhesion, int8 wheelId, float *wheelSpeed, tWheelState *wheelState, uint16 wheelStatus)
{
	CVehicleData *v = VEH(veh);
	CPhysicalData *ph = PHYS(veh);
	// BUG: using statics here is probably a bad idea
	static bool bAlreadySkidding = false;	// this is never reset
	static bool bBraking;
	static bool bDriving;

#ifdef FIX_SIGNIFICANT_BUGS
	bAlreadySkidding = false;
#endif

	// Delegate the friction of the wheel to the C implementation
	float contactSpeedFwd = VDot(*wheelContactSpeed, *wheelFwd);
	float contactSpeedRight = VDot(*wheelContactSpeed, *wheelRight);

	VehicleWheelInput wheelInput;
	wheelInput.contactSpeedFwd = contactSpeedFwd;
	wheelInput.contactSpeedRight = contactSpeedRight;
	wheelInput.wheelsOnGround = wheelsOnGround;
	wheelInput.thrust = thrust;
	wheelInput.brake = brake;
	wheelInput.adhesion = adhesion;
	wheelInput.timeStep = (*Timer_GetTimeStep());
	wheelInput.tractionLoss = v->pHandling->fTractionLoss;
	wheelInput.slippery = rouz.slippery != 0;
	wheelInput.isFrontWheel = wheelId == CARWHEEL_FRONT_LEFT || wheelId == CARWHEEL_FRONT_RIGHT;
	wheelInput.isBurst = wheelStatus == WHEEL_STATUS_BURST;
	wheelInput.burstSpeedMax = fBurstSpeedMax;
	wheelInput.burstTyreMod = fBurstTyreMod;
	wheelInput.gasPedal = v->m_fGasPedal;
	wheelInput.isBike = IsBikeV(veh);
	wheelInput.isRCBandit = ENT(veh)->m_modelIndex == MI_RCBANDIT;
	wheelInput.mass = v->pHandling->fMass;
	wheelInput.wheelFriction = mod_HandlingManager.fWheelFriction;
#ifdef FIX_BUGS
	wheelInput.useTimeStepFix = true;
#else
	wheelInput.useTimeStepFix = false;
#endif
	wheelInput.timeStepFix = Timer_GetTimeStepFix();
	wheelInput.wheelState = *wheelState;
	wheelInput.realistic = rouz.realistic_physics != 0;	// rouz edit (Claude)
	wheelInput.handbrake = v->bIsHandbrakeOn && !wheelInput.isFrontWheel;	// rouz edit (Claude)
	VehicleWheelOutput wheelOutput;
	VehicleLogic_ProcessWheel(&wheelInput, &bAlreadySkidding, &wheelOutput);
	float fwd = wheelOutput.fwd;
	float right = wheelOutput.right;
	*wheelState = (tWheelState)wheelOutput.wheelState;
	bBraking = wheelOutput.braking;
	bDriving = wheelOutput.driving;

	if(fwd != 0.0f || right != 0.0f){
		CVector totalSpeed = VAdd(VScale(*wheelFwd, fwd), VScale(*wheelRight, right));

		CVector turnDirection = totalSpeed;
		bool separateTurnForce = false;	// BUG: not initialized on PC
		if(v->pHandling->fSuspensionAntidiveMultiplier > 0.0f){
			if(bBraking){
				separateTurnForce = true;
				turnDirection = VSub(totalSpeed, VScale(*wheelFwd, v->pHandling->fSuspensionAntidiveMultiplier*fwd));
			}else if(bDriving){
				separateTurnForce = true;
				turnDirection = VSub(totalSpeed, VScale(*wheelFwd, 0.5f*v->pHandling->fSuspensionAntidiveMultiplier*fwd));
			}
		}

		CVector direction = totalSpeed;

		float speed = VMag(totalSpeed);
		float turnSpeed;
		if(separateTurnForce)
			turnSpeed = VMag(turnDirection);
		else
			turnSpeed = speed;
		VectorMath_Normalise(&direction);
		if(separateTurnForce)
			VectorMath_Normalise(&turnDirection);
		else
			turnDirection = direction;

		float impulse = speed*ph->m_fMass;
		float turnImpulse = turnSpeed*MassAt(veh, *wheelContactPoint, turnDirection);

		MoveForce(veh, VScale(direction, impulse));
		TurnForce(veh, VScale(turnDirection, turnImpulse), *wheelContactPoint);
	}
}

float fBurstBikeSpeedMax = 0.12f;
float fBurstBikeTyreMod = 0.05f;
float fTweakBikeWheelTurnForce = 2.0f;

void
Vehicle_ProcessBikeWheel(CVehicle *veh, const CVector *wheelFwd, const CVector *wheelRight, const CVector *wheelContactSpeed, const CVector *wheelContactPoint,
	int32 wheelsOnGround, float thrust, float brake, float adhesion, float destabTraction, int8 wheelId, float *wheelSpeed, tWheelState *wheelState, int32 special, uint16 wheelStatus)
{
	CVehicleData *v = VEH(veh);
	CPhysicalData *ph = PHYS(veh);
	// BUG: using statics here is probably a bad idea
	static bool bAlreadySkidding = false;	// this is never reset
	static bool bBraking;
	static bool bDriving;
	static bool bReversing;

#ifdef FIX_SIGNIFICANT_BUGS
	bAlreadySkidding = false;
#endif

	// Delegate the friction of the wheel to the C implementation
	float contactSpeedFwd = VDot(*wheelContactSpeed, *wheelFwd);
	float contactSpeedRight;
	if(special == BIKE_WHEELSPEC_2 || special == BIKE_WHEELSPEC_3)
		contactSpeedRight = 0.0f;
	else
		contactSpeedRight = VDot(*wheelContactSpeed, *wheelRight);

	VehicleBikeWheelInput wheelInput;
	wheelInput.contactSpeedFwd = contactSpeedFwd;
	wheelInput.contactSpeedRight = contactSpeedRight;
	wheelInput.wheelsOnGround = wheelsOnGround;
	wheelInput.thrust = thrust;
	wheelInput.brake = brake;
	wheelInput.adhesion = adhesion;
	wheelInput.destabTraction = destabTraction;
	wheelInput.timeStep = (*Timer_GetTimeStep());
	wheelInput.tractionLoss = v->pHandling->fTractionLoss;
	wheelInput.isBurst = wheelStatus == WHEEL_STATUS_BURST;
	wheelInput.burstSpeedMax = fBurstBikeSpeedMax;
	wheelInput.burstTyreMod = fBurstBikeTyreMod;
	wheelInput.gasPedal = v->m_fGasPedal;
	wheelInput.isBike = IsBikeV(veh);
	wheelInput.isRCBandit = ENT(veh)->m_modelIndex == MI_RCBANDIT;
	wheelInput.handlingMass = v->pHandling->fMass;
	wheelInput.mass = ph->m_fMass;
	wheelInput.wheelFriction = mod_HandlingManager.fWheelFriction;
#ifdef FIX_BUGS
	wheelInput.useTimeStepFix = true;
#else
	wheelInput.useTimeStepFix = false;
#endif
	wheelInput.timeStepFix = Timer_GetTimeStepFix();
	wheelInput.wheelState = *wheelState;
	VehicleBikeWheelOutput wheelOutput;
	VehicleLogic_ProcessBikeWheel(&wheelInput, &bAlreadySkidding, &wheelOutput);
	float fwd = wheelOutput.fwd;
	float right = wheelOutput.right;
	*wheelState = (tWheelState)wheelOutput.wheelState;
	bBraking = wheelOutput.braking;
	bDriving = wheelOutput.driving;
	bReversing = wheelOutput.reversing;
	// bDriving is set but never read, as in the original
	(void)bDriving;

	if(fwd != 0.0f || right != 0.0f){
		CVector direction = VAdd(VScale(*wheelFwd, fwd), VScale(*wheelRight, right));

		float speed = VMag(direction);
		VectorMath_Normalise(&direction);

		float impulse = speed*ph->m_fMass;
		float turnImpulse = speed*MassAt(veh, *wheelContactPoint, direction);
		CVector vTurnImpulse = VScale(direction, turnImpulse);
		MoveForce(veh, VScale(direction, impulse));

		float turnRight = VDot(vTurnImpulse, Right(veh));
		float contactRight = VDot(*wheelContactPoint, Right(veh));
		float contactFwd = VDot(*wheelContactPoint, Forward(veh));

		if(wheelId != BIKEWHEEL_REAR || !bBraking && !bReversing)
			TurnForce(veh, VScale(VSub(vTurnImpulse, VScale(Right(veh), turnRight)), fTweakBikeWheelTurnForce),
				VSub(*wheelContactPoint, VScale(Right(veh), contactRight)));

		TurnForce(veh, VScale(Right(veh), turnRight), VScale(Forward(veh), contactFwd));
	}
}

float
Vehicle_ProcessWheelRotationOf(CVehicle *veh, int32 state, const CVector *fwd, const CVector *speed, float radius)
{
	// Delegate to the C implementation
	return Vehicle_ProcessWheelRotation(state, VDot(*fwd, *speed), radius, (*Timer_GetTimeStep()));
}

int
Vehicle_FindTyreNearestPointOf(CVehicle *veh, float x, float y)
{
	// The offsets are computed here and the choice made in C
	CVector pos = V3(x - Position(veh).x, y - Position(veh).y, 0.0f);
	return Vehicle_FindTyreNearestPoint(IsBikeV(veh), VDot(Forward(veh), pos), VDot(Right(veh), pos));
}

eVehicleAppearance
Vehicle_GetAppearance(CVehicle *veh)
{
	// Delegate to the C implementation
	return (eVehicleAppearance)Vehicle_GetVehicleAppearance(VEH(veh)->pHandling->Flags);
}

int32
Vehicle_GetAppearanceOf(CVehicle *vehicle)
{
	return Vehicle_GetAppearance(vehicle);
}

void
Vehicle_InflictDamageAt(CVehicle *veh, CEntity *damagedBy, int32 weaponType, float damage, const CVector *pos)
{
	int i;
	CEntityData *e = ENT(veh);
	CVehicleData *v = VEH(veh);

	if (!v->bCanBeDamaged)
		return;
	if(e->m_status == STATUS_PLAYER && Stats_GetPercentageProgress() >= 100.0f)
		damage *= 0.5f;
	if (e->m_status != STATUS_PLAYER && e->bOnlyDamagedByPlayer && (damagedBy != (CEntity*)FindPlayerPed() && damagedBy != (CEntity*)FindPlayerVehicle()))
		return;

	if(damage > 10.0f && (damagedBy == (CEntity*)FindPlayerPed() || damagedBy == (CEntity*)FindPlayerVehicle()) && e->m_status != STATUS_WRECKED){
		World_Players[World_PlayerInFocus].m_nHavocLevel += 2;
		World_Players[World_PlayerInFocus].m_fMediaAttention += 1.0f;
		Stats_PropertyDestroyed += General_GetRandomNumberInRangeInt(5, 25);
	}

	// Delegate the kind of damage of the weapon to the C implementation
	bool bFrightensDriver = false;
	switch (VehicleLogic_DamageProofKind(weaponType)) {
	case VEHICLE_DAMAGE_MELEE:
		if (e->bMeleeProof)
			return;
		break;
	case VEHICLE_DAMAGE_BULLET:
		if (e->bBulletProof)
			return;
		bFrightensDriver = true;
		break;
	case VEHICLE_DAMAGE_EXPLOSION:
		if (e->bExplosionProof)
			return;
		bFrightensDriver = true;
		break;
	case VEHICLE_DAMAGE_FIRE:
		if (e->bFireProof)
			return;
		break;
	case VEHICLE_DAMAGE_COLLISION:
		if (e->bCollisionProof)
			return;
		break;
	default:
		break;
	}
	if(bFrightensDriver && e->m_status == STATUS_PLAYER && v->m_fHealth < 250.0f)
		return;

	// Pop tires
	if(damagedBy && Entity_IsPed(ENT(damagedBy)) && (IsCarV(veh) || IsBikeV(veh))){
		// Delegate the chance to burst a tyre to the C implementation
		int accuracy = VehicleLogic_TyreBurstAccuracy(weaponType, Ped_IsPlayer(damagedBy));
		if(Ped_IsPlayer(damagedBy) && (Camera_GetUseMouse3rdPerson() || Camera_Using1stPersonWeaponMode()))
			accuracy = 0;

		if(accuracy != 0 && !v->bTyresDontBurst && (General_GetRandomNumber()&0x7F) < accuracy){
			if(IsBikeV(veh))
				Vehicle_BurstTyre(veh, Vehicle_FindTyreNearestPointOf(veh, pos->x, pos->y) + CAR_PIECE_WHEEL_LF, false);
			else if(Vehicle_GetAppearance(veh) == VEHICLE_APPEARANCE_CAR)
				Vehicle_BurstTyre(veh, Vehicle_FindTyreNearestPointOf(veh, pos->x, pos->y) + CAR_PIECE_WHEEL_LF, true);
		}
	}

	if (v->m_fHealth > 0.0f) {
		if (v->VehicleCreatedBy == RANDOM_VEHICLE && v->pDriver &&
			(e->m_status == STATUS_SIMPLE || e->m_status == STATUS_PHYSICS) &&
			v->AutoPilot.m_nCarMission == MISSION_CRUISE) {
			if (e->m_randomSeed < DAMAGE_FLEE_IN_CAR_PROBABILITY_VALUE) {
				CarCtrl_SwitchVehicleToRealPhysics(veh);
				v->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
				v->AutoPilot.m_nCruiseSpeed = GAME_SPEED_TO_CARAI_SPEED * v->pHandling->Transmission.fMaxCruiseVelocity;
				e->m_status = STATUS_PHYSICS;
			}
		}
		v->m_nLastWeaponDamage = weaponType;
		v->m_pLastDamageEntity = damagedBy;
		float oldHealth = v->m_fHealth;
		if (v->m_fHealth > damage) {
			v->m_fHealth -= damage;
			if (v->VehicleCreatedBy == RANDOM_VEHICLE && !IsBoatV(veh)){
				switch (e->m_status) {
				case STATUS_SIMPLE:
				case STATUS_PHYSICS:
					if(v->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_PLOUGH_THROUGH ||
					   General_GetRandomNumberInRangeFloat(0.0f, 1.0f) > 0.5f && v->AutoPilot.m_nCarMission == MISSION_CRUISE){
						// Drive away like a maniac
						if(v->pDriver && PED(v->pDriver)->m_objective != OBJECTIVE_LEAVE_CAR){
							if(v->AutoPilot.m_nDrivingStyle != DRIVINGSTYLE_PLOUGH_THROUGH)
								v->AutoPilot.m_nCruiseSpeed *= 1.5f;
							v->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_PLOUGH_THROUGH;
						}
					}else{
						// Leave vehicle
						if (v->pDriver && PED(v->pDriver)->CharCreatedBy != MISSION_CHAR) {
							e->m_status = STATUS_ABANDONED;
							PED(v->pDriver)->bFleeAfterExitingCar = true;
							Ped_SetObjectiveEntity(v->pDriver, OBJECTIVE_LEAVE_CAR, veh);
							Ped_Say((CEntity*)v->pDriver, SOUND_PED_FLEE_SPRINT);
						}
						int time = 200;
						for (i = 0; i < v->m_nNumMaxPassengers; i++) {
							CPed *p = v->pPassengers[i];
							if (p &&
							    PED(p)->m_objective != OBJECTIVE_LEAVE_CAR &&
							    PED(p)->CharCreatedBy != MISSION_CHAR) {
								PED(p)->bFleeAfterExitingCar = true;
								Ped_SetObjectiveEntity(p, OBJECTIVE_LEAVE_CAR, veh);
								PED(p)->m_objectiveTimer = (*Timer_GetTimeInMilliseconds()) + time;
								Ped_Say((CEntity*)p, SOUND_PED_FLEE_SPRINT);
								time += 200;
							}
						}
					}
					break;
				default:
					break;
				}
			}
			if (oldHealth >= DAMAGE_HEALTH_TO_CATCH_FIRE && v->m_fHealth < DAMAGE_HEALTH_TO_CATCH_FIRE) {
				if (IsCarV(veh)) {
					CAutomobileData *pThisCar = AUTO(veh);
					Damage_SetEngineStatus(&pThisCar->Damage, ENGINE_STATUS_ON_FIRE);
					pThisCar->m_pSetOnFireEntity = damagedBy;
					if (damagedBy)
						Entity_RegisterReference(damagedBy, (CEntity**)&pThisCar->m_pSetOnFireEntity);
				}
			}
		}
		else {
			v->m_fHealth = 0.0f;
			if (weaponType == WEAPONTYPE_EXPLOSION) {
				// between 1000 and 3047. Also not very nice: can't be saved by respray or cheat
				v->m_nBombTimer = 1000 + General_GetRandomNumber() & 0x7FF;
				v->m_pBlowUpEntity = damagedBy;
				if (damagedBy)
					Entity_RegisterReference(damagedBy, (CEntity**)&v->m_pBlowUpEntity);
			}
			else
				Vehicle_BlowUpCar(veh, damagedBy);
		}
	}
#ifdef FIX_BUGS // removing dumb case when shooting police car in player's own garage gives wanted level
	if (e->m_modelIndex == MI_POLICE && damagedBy == (CEntity*)FindPlayerPed() && damagedBy != nil && !v->bHasBeenOwnedByPlayer)
#else
	if (e->m_modelIndex == MI_POLICE && damagedBy == (CEntity*)FindPlayerPed())
#endif
		PlayerPed_SetWantedLevelNoDrop(FindPlayerPed(), 1);
}

void
Vehicle_InflictDamage(CVehicle *vehicle, CEntity *damagedBy, int32 weapon, float damage)
{
	CVector pos = V3(0.0f, 0.0f, 0.0f);
	Vehicle_InflictDamageAt(vehicle, damagedBy, weapon, damage, &pos);
}

void
Vehicle_FireFixedMachineGuns(CVehicle *veh)
{
	CVehicleData *v = VEH(veh);
	if ((*Timer_GetTimeInMilliseconds()) <= v->m_nGunFiringTime + 150)
		return;
	CVector source, target, spread;
	// Delegate the direction of the shots to the C implementation
	float dx, dy;
	VehicleLogic_FixedGunDirection(Forward(veh).x, Forward(veh).y, &dx, &dy);

	v->m_nGunFiringTime = (*Timer_GetTimeInMilliseconds());

	source = MatTimes(veh, V3(2.0f, 2.5f, 1.0f));
	target = VAdd(source, VScale(V3(dx, dy, 0.0f), 60.0f));
	spread.x = ((General_GetRandomNumber() & 0xFF) - 128) * 0.015f;
	spread.y = ((General_GetRandomNumber() & 0xFF) - 128) * 0.015f;
	spread.z = ((General_GetRandomNumber() & 0xFF) - 128) * 0.02f;
	target = VAdd(target, spread);
	Weapon_DoTankDoomAiming((CEntity*)veh, (CEntity*)v->pDriver, &source, &target);
	FireOneInstantHitRound(&source, &target, 15);

	source = MatTimes(veh, V3(-2.0f, 2.5f, 1.0f));
	target = VAdd(source, VScale(V3(dx, dy, 0.0f), 60.0f));
	spread.x = ((General_GetRandomNumber() & 0xFF) - 128) * 0.015f;
	spread.y = ((General_GetRandomNumber() & 0xFF) - 128) * 0.015f;
	spread.z = ((General_GetRandomNumber() & 0xFF) - 128) * 0.02f;
	target = VAdd(target, spread);
	Weapon_DoTankDoomAiming((CEntity*)veh, (CEntity*)v->pDriver, &source, &target);
	FireOneInstantHitRound(&source, &target, 15);

	DMAudio_PlayOneShot(PHYS(veh)->m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);

	v->m_nAmmoInClip--;
	if (v->m_nAmmoInClip == 0) {
		v->m_nAmmoInClip = 20;
		v->m_nGunFiringTime = (*Timer_GetTimeInMilliseconds()) + 1400;
	}
}

void
Vehicle_DoFixedMachineGuns(CVehicle *veh)
{
	CVehicleData *v = VEH(veh);
	if(Camera_GetActiveCamDirectionWasLooking() == LOOKING_FORWARD){
		if(Pad_GetCarGunFired(Pad_GetPad(0)) && !v->bGunSwitchedOff){
			Vehicle_FireFixedMachineGuns(veh);
		}else{
			if((*Timer_GetTimeInMilliseconds()) > v->m_nGunFiringTime + 1400)
				v->m_nAmmoInClip = 20;
		}
	}
}

void
Vehicle_ActivateBomb(CVehicle *veh)
{
	CVehicleData *v = VEH(veh);
	if(v->m_bombType == CARBOMB_TIMED){
		v->m_bombType = CARBOMB_TIMEDACTIVE;
		v->m_nBombTimer = 7000;
		v->m_pBlowUpEntity = (CEntity*)FindPlayerPed();
		Garages_TriggerMessage("GA_12", -1, 3000, -1);
		DMAudio_PlayOneShot(PHYS(veh)->m_audioEntityId, SOUND_BOMB_TIMED_ACTIVATED, 1.0f);
	}else if(v->m_bombType == CARBOMB_ONIGNITION){
		v->m_bombType = CARBOMB_ONIGNITIONACTIVE;
		Garages_TriggerMessage("GA_12", -1, 3000, -1);
		DMAudio_PlayOneShot(PHYS(veh)->m_audioEntityId, SOUND_BOMB_ONIGNITION_ACTIVATED, 1.0f);
	}
}

void
Vehicle_ActivateBombWhenEntered(CVehicle *veh)
{
	CVehicleData *v = VEH(veh);
	if(v->pDriver){
		if(!v->bDriverLastFrame && v->m_bombType == CARBOMB_ONIGNITIONACTIVE){
			// If someone enters the car and there is a bomb, detonate
			v->m_nBombTimer = 1000;
			v->m_pBlowUpEntity = v->m_pBombRigger;
			if(v->m_pBlowUpEntity)
				Entity_RegisterReference(v->m_pBlowUpEntity, (CEntity**)&v->m_pBlowUpEntity);
			DMAudio_PlayOneShot(PHYS(veh)->m_audioEntityId, SOUND_BOMB_TICK, 1.0f);
		}
		v->bDriverLastFrame = true;
	}else
		v->bDriverLastFrame = false;
}

void
Vehicle_ExtinguishCarFire(CVehicle *veh)
{
	CVehicleData *v = VEH(veh);
	if(ENT(veh)->m_status != STATUS_WRECKED)
		// Delegate the limit to the C implementation
		v->m_fHealth = General_MaxFloat(v->m_fHealth, 300.0f);
	if(v->m_pCarFire)
		Fire_Extinguish(v->m_pCarFire);
	if(IsCarV(veh)){
		CAutomobileData *car = AUTO(veh);
		if(Damage_GetEngineStatus(&car->Damage) >= ENGINE_STATUS_ON_FIRE)
			Damage_SetEngineStatus(&car->Damage, ENGINE_STATUS_ON_FIRE-10);
		car->m_fFireBlowUpTimer = 0.0f;
	}
}

// Whether a ped can leave through a door, for the seat shuffling in C
static bool
RoomToLeaveThroughDoor(void *context, uint32_t door)
{
	return Vehicle_IsRoomForPedToLeaveCar((CVehicle*)context, door, nil);
}

bool
Vehicle_ShufflePassengersToMakeSpace(CVehicle *veh)
{
	// The seat shuffling is done in C, asking this vehicle whether a ped can leave through a door
	return VehicleLogic_ShufflePassengersToMakeSpace(VEH(veh), RoomToLeaveThroughDoor, veh);
}

void
Vehicle_MakeNonDraggedPedsLeaveVehicle(CVehicle *veh, CPed *ped1, CPed *ped2, CPlayerPed **player, CCopPed **cop)
{
	int i;
	CVehicleData *v = VEH(veh);
	*player = nil;
	*cop = nil;

	if(Ped_IsPlayer((CEntity*)ped1) && PED(ped2)->m_nPedType == PEDTYPE_COP &&
	   Wanted_GetWantedLevel(PlayerPed_GetWanted((CPlayerPed*)ped1)) > 0 &&
	   PED(ped2)->m_pedInObjective == ped1){
		*player = (CPlayerPed*)ped1;
		*cop = (CCopPed*)ped2;
		return;
	}

	bool ped1IsDriver = ped1 == v->pDriver;

	// Just what the hell is this weird code?
	CPed *peds[9];
	CPed *peds2[9];
	int numPeds = 0;
	int numPeds2 = 0;
	for(i = 0; i < v->m_nNumMaxPassengers; i++){
		CPed *p = v->pPassengers[i];
		if(p && p != ped1 && !PED(p)->bStayInCarOnJack){
			peds[numPeds++] = p;
			// uhh what?
			if(i > 0 || ped1IsDriver)
				peds2[numPeds2++] = p;
		}
	}

	// So we're copying this array for no reason...
	CPed *peds3[9];
	int numPeds3 = 0;
	for(i = 0; i < numPeds; i++){
		if(Ped_IsPlayer((CEntity*)peds[i]) && PED(ped2)->m_nPedType == PEDTYPE_COP &&
		   Wanted_GetWantedLevel(PlayerPed_GetWanted((CPlayerPed*)peds[i])) > 0 &&
		   PED(ped2)->m_pedInObjective == peds[i]){
			*player = (CPlayerPed*)peds[i];
			*cop = (CCopPed*)ped2;
			return;
		}
		peds3[numPeds3++] = peds[i];
	}

	int time = 1800;
	for(i = 0; i < numPeds3; i++){
		PED(peds3[i])->m_leaveCarTimer = (*Timer_GetTimeInMilliseconds()) + time;
		Ped_SetObjectiveEntity(peds3[i], OBJECTIVE_LEAVE_CAR, veh);
		time += General_GetRandomNumberInRangeFloat(300.0f, 600.0f);
	}

	if(IsCarV(veh) && numPeds2 > 0 && General_GetRandomTrueFalse())
		for(i = 0; i < numPeds2; i++){
			uint32 pedType = PED(peds2[i])->m_nPedType;
			// CPed::IsFemale
			if(pedType == PEDTYPE_CIVFEMALE || pedType == PEDTYPE_PROSTITUTE || General_GetRandomTrueFalse()){
				PED(peds2[i])->m_leaveCarTimer = (*Timer_GetTimeInMilliseconds()) + 10000;
				PED(peds2[i])->bHeldHostageInCar = true;
				PED(peds2[i])->bFleeAfterExitingCar = true;
			}
		}
}

void
Vehicle_ProcessDelayedExplosion(CVehicle *veh)
{
	CVehicleData *v = VEH(veh);
	if(v->m_nBombTimer == 0)
		return;

	int tick = (*Timer_GetTimeStep())/60.0f*1000.0f;
	int16 prev = v->m_nBombTimer;
	if(tick > v->m_nBombTimer)
		v->m_nBombTimer = 0;
	else
		v->m_nBombTimer -= tick;

	if(IsCarV(veh) && v->m_bombType == CARBOMB_TIMEDACTIVE && (v->m_nBombTimer & 0xFE00) != (prev & 0xFE00))
		DMAudio_PlayOneShot(PHYS(veh)->m_audioEntityId, SOUND_CAR_BOMB_TICK, 0.0f);

	if (v->m_nBombTimer == 0)
		Vehicle_BlowUpCar(veh, v->m_pBlowUpEntity);
}

bool
Vehicle_IsLawEnforcementVehicle(CVehicle *veh)
{
	// Delegate to the C implementation
	return Vehicle_IsLawEnforcementModel(ENT(veh)->m_modelIndex);
}

bool
Vehicle_UsesSiren(CVehicle *veh)
{
	// Delegate to the C implementation
	return Vehicle_UsesSirenModel(ENT(veh)->m_modelIndex);
}

bool
Vehicle_IsVehicleNormal(CVehicle *veh)
{
	CVehicleData *v = VEH(veh);
	if (!v->pDriver || v->m_nNumPassengers != 0 || ENT(veh)->m_status == STATUS_WRECKED)
		return false;
	return ((VehicleModelInfoC*)ModelRegistry_Get(ENT(veh)->m_modelIndex))->m_vehicleClass != -1;
}

bool Vehicle_CarHasRoof(CVehicle *veh) { return VehicleLogic_CarHasRoof(VEH(veh)); }
bool Vehicle_IsUpsideDown(CVehicle *veh) { return VehicleLogic_IsUpsideDown(Entity_GetPlaceable((CEntity*)veh)); }
bool Vehicle_IsOnItsSide(CVehicle *veh) { return VehicleLogic_IsOnItsSide(Entity_GetPlaceable((CEntity*)veh)); }
bool Vehicle_CanBeDeleted(CVehicle *veh) { return VehicleLogic_CanBeDeleted(VEH(veh)); }
bool Vehicle_CanPedOpenLocks(CVehicle *veh, CPed *ped) { return VehicleLogic_CanPedOpenLocks(VEH(veh), Ped_IsPlayer((CEntity*)ped)); }
bool Vehicle_CanDoorsBeDamaged(CVehicle *veh) { return VehicleLogic_CanDoorsBeDamaged(VEH(veh)); }
bool Vehicle_CanPedEnterCar(CVehicle *veh) { return VehicleLogic_CanPedEnterCar(Entity_GetPlaceable((CEntity*)veh), PHYS(veh), VEH(veh)); }
bool Vehicle_CanPedExitCar(CVehicle *veh, bool jumpExit) { return VehicleLogic_CanPedExitCar(Entity_GetPlaceable((CEntity*)veh), PHYS(veh), VEH(veh), jumpExit); }

bool
Vehicle_CanPedJumpOutCar(CVehicle *veh)
{
	return true;	// rouz edit
	if(Up(veh).z < 0.3f)
		return false;
	float speed = VMagSqr(PV(PHYS(veh)->m_vecMoveSpeed));
	return speed < 0.1f || speed > 0.5f ? false : true;
}

bool
Vehicle_CanPedJumpOffBike(CVehicle *veh)
{
	return true; // rouz edit
	if(VEH(veh)->pPassengers[0])
		return false;
	return VMagSqr(PV(PHYS(veh)->m_vecMoveSpeed)) < 0.07f ? false : true;
}

void
Vehicle_SetLawEnforcer(CVehicle *veh, uint8 enable)
{
	// Delegate to the C implementation, the flag is a bit field so it goes through a temporary
	bool isLawEnforcer = VEH(veh)->bIsLawEnforcer;
	Vehicle_ChangeLawEnforcerState(&isLawEnforcer, &CarCtrl_NumLawEnforcerCars, enable != 0);
	VEH(veh)->bIsLawEnforcer = isLawEnforcer;
}

CPed *
Vehicle_SetUpDriver(CVehicle *veh)
{
	CVehicleData *v = VEH(veh);
	if(v->pDriver)
		return v->pDriver;
	if(v->VehicleCreatedBy != RANDOM_VEHICLE)
		return nil;

	v->pDriver = Population_AddPedInCar(veh, true);
	PED(v->pDriver)->m_pMyVehicle = veh;
	Entity_RegisterReference((CEntity*)PED(v->pDriver)->m_pMyVehicle, (CEntity**)&PED(v->pDriver)->m_pMyVehicle);
	PED(v->pDriver)->bInVehicle = true;
	Ped_SetPedState((CEntity*)v->pDriver, PED_DRIVING);
	if(v->bIsBus)
		PED(v->pDriver)->bRenderPedInCar = false;
	return v->pDriver;
}

CPed *
Vehicle_SetupPassenger(CVehicle *veh, int n)
{
	int i;
	CVehicleData *v = VEH(veh);
	int32 mi = ENT(veh)->m_modelIndex;

	if(v->pPassengers[n])
		return v->pPassengers[n];

	// IsTaxi() || IsLimo()
	if((mi == MI_TAXI || mi == MI_CABBIE || mi == MI_ZEBRA || mi == MI_KAUFMAN || mi == MI_STRETCH || mi == MI_LOVEFIST) && n == 0)
		v->pPassengers[0] = nil;
	else{
		CPed *passenger = Population_AddPedInCar(veh, false);
		v->pPassengers[n] = passenger;
		PED(passenger)->m_pMyVehicle = veh;
		Entity_RegisterReference((CEntity*)PED(passenger)->m_pMyVehicle, (CEntity**)&PED(v->pPassengers[n])->m_pMyVehicle);
		PED(passenger)->bInVehicle = true;
		Ped_SetPedState((CEntity*)passenger, PED_DRIVING);

		if(PED(passenger)->m_nPedType == PEDTYPE_CIVMALE || PED(passenger)->m_nPedType == PEDTYPE_CIVFEMALE)
			for(i = 0; i < n; i++)
				if(v->pPassengers[i] && v->pPassengers[n] &&
				   (PED(v->pPassengers[i])->m_nPedType == PEDTYPE_CIVMALE || PED(v->pPassengers[i])->m_nPedType == PEDTYPE_CIVFEMALE) &&
				   ENT(passenger)->m_modelIndex == ENT(v->pPassengers[i])->m_modelIndex){
					v->pPassengers[n] = nil;
					Population_RemovePed(passenger);
				}
	}
	if(v->bIsBus && v->pPassengers[n])
		PED(v->pPassengers[n])->bRenderPedInCar = false;
	++v->m_nNumPassengers;
	return v->pPassengers[n];
}

void
Vehicle_SetDriver(CVehicle *veh, CPed *driver)
{
	CVehicleData *v = VEH(veh);
	v->pDriver = driver;
	Entity_RegisterReference((CEntity*)v->pDriver, (CEntity**)&v->pDriver);

	if(v->bFreebies && driver == (CPed*)FindPlayerPed()){
		v->bFreebies = false;
		switch(ENT(veh)->m_modelIndex){
		case MI_AMBULAN:
			// Delegate the health of the freebie to the C implementation
			PED(FindPlayerPed())->m_fHealth = VehicleLogic_AmbulanceFreebieHealth(PED(FindPlayerPed())->m_fHealth, World_Players[0].m_nMaxHealth);
			break;

		case MI_TAXI:
		case MI_CABBIE:
		case MI_ZEBRA:
		case MI_KAUFMAN:
			World_Players[World_PlayerInFocus].m_nMoney += 12;
			break;

		case MI_POLICE:
			Streaming_RequestModel(MI_SHOTGUN, STREAMFLAGS_DONT_REMOVE);
			v->bFreebies = true;
			break;

		case MI_ENFORCER:
			// Delegate the armour of the freebie to the C implementation
			PED(driver)->m_fArmour = VehicleLogic_EnforcerFreebieArmour(PED(driver)->m_fArmour, World_Players[0].m_nMaxArmour);
			break;

		case MI_CADDY:
			if(!(Ped_IsPlayer((CEntity*)driver) && PlayerPed_DoesPlayerWantNewWeapon((CPlayerPed*)driver, WEAPONTYPE_GOLFCLUB, true)))
				Streaming_RequestModel(MI_GOLFCLUB, STREAMFLAGS_DONT_REMOVE);
			break;
		}
	}

	if(IsBikeV(veh))
		MoveForce(veh, VScale(Up(veh), -0.02f*PHYS(driver)->m_fMass));
	else
		Physical_ApplyTurnForce(Entity_GetPlaceable((CEntity*)veh), PHYS(veh), 0.0f, 0.0f, -0.02f*PHYS(driver)->m_fMass,
			Position(driver).x - Position(veh).x,
			Position(driver).y - Position(veh).y,
			0.0f);
}

// The push a ped gives a vehicle when getting in as a passenger
static void
PassengerPush(CVehicle *veh, CPed *passenger)
{
	if(IsBikeV(veh))
		TurnForce(veh, VScale(Up(veh), -0.02f*PHYS(passenger)->m_fMass), VScale(Forward(veh), -0.1f));
	else
		Physical_ApplyTurnForce(Entity_GetPlaceable((CEntity*)veh), PHYS(veh), 0.0f, 0.0f, -0.2f*PHYS(passenger)->m_fMass,
			Position(passenger).x - Position(veh).x,
			Position(passenger).y - Position(veh).y,
			0.0f);
}

bool
Vehicle_AddPassenger(CVehicle *veh, CPed *passenger)
{
	PassengerPush(veh, passenger);

	// Seat the passenger in C
	return VehicleLogic_AddPassengerToFirstFreeSeat(VEH(veh), passenger);
}

bool
Vehicle_AddPassengerSeat(CVehicle *veh, CPed *passenger, uint8 n)
{
	if(VEH(veh)->bIsBus)
		return Vehicle_AddPassenger(veh, passenger);

	PassengerPush(veh, passenger);

	// Seat the passenger in C
	return VehicleLogic_AddPassengerToSeat(VEH(veh), passenger, n);
}

void
Vehicle_RemoveDriver(CVehicle *veh)
{
	CVehicleData *v = VEH(veh);
#ifdef FIX_BUGS
	if (ENT(veh)->m_status != STATUS_WRECKED)
#endif
		ENT(veh)->m_status = STATUS_ABANDONED;
	if(v->pDriver == (CPed*)FindPlayerPed()){
		if(ENT(veh)->m_modelIndex == MI_POLICE && Streaming_HasModelLoaded(MI_SHOTGUN)){
			if(v->bFreebies){
				if(PlayerPed_DoesPlayerWantNewWeapon((CPlayerPed*)v->pDriver, WEAPONTYPE_SHOTGUN, true))
					Ped_GiveWeapon(v->pDriver, WEAPONTYPE_SHOTGUN, 5, true);
				else
					Ped_GrantAmmo(v->pDriver, WEAPONTYPE_SHOTGUN, 5);
				v->bFreebies = false;
			}
			Streaming_SetModelIsDeletable(MI_SHOTGUN);
		}else if(ENT(veh)->m_modelIndex == MI_CADDY && Streaming_HasModelLoaded(MI_GOLFCLUB)){
			if(PlayerPed_DoesPlayerWantNewWeapon((CPlayerPed*)v->pDriver, WEAPONTYPE_GOLFCLUB, true))
				Ped_GiveWeapon(v->pDriver, WEAPONTYPE_GOLFCLUB, 1, true);
			Streaming_SetModelIsDeletable(MI_GOLFCLUB);
		}
	}
	v->pDriver = nil;
}

void
Vehicle_RemovePassenger(CVehicle *veh, CPed *p)
{
	// Delegate to the C implementation
	VehicleLogic_RemovePassenger(VEH(veh), p, IsTrainV(veh));
}

bool Vehicle_IsDriverPed(CVehicle *veh, CPed *ped) { return VehicleLogic_IsDriver(VEH(veh), ped); }
bool Vehicle_IsPassengerPed(CVehicle *veh, CPed *ped) { return VehicleLogic_IsPassenger(VEH(veh), ped); }

bool
Vehicle_IsDriverModel(CVehicle *veh, int32 model)
{
	CPed *driver = VEH(veh)->pDriver;
	return driver && ENT(driver)->m_modelIndex == model;
}

bool
Vehicle_IsPassengerModel(CVehicle *veh, int32 model)
{
	int i;
	CVehicleData *v = VEH(veh);
	for(i = 0; i < 8; i++)
		if(v->pPassengers[i] && ENT(v->pPassengers[i])->m_modelIndex == model)
			return true;
	return false;
}

void Vehicle_UpdatePassengerList(CVehicle *veh) { VehicleLogic_UpdatePassengerList(VEH(veh)); }
void Vehicle_ProcessCarAlarmOf(CVehicle *veh) { VehicleLogic_ProcessCarAlarm(VEH(veh), Timer_GetTimeStepInMilliseconds()); }

bool
Vehicle_IsSphereTouchingVehicle(CVehicle *veh, float sx, float sy, float sz, float radius)
{
	float x, y, z;
	// sphere relative to vehicle
	CVector sph = VSub(V3(sx, sy, sz), Position(veh));
	CColModel *colmodel = EntityColModel(veh);

	x = VDot(sph, Right(veh));
	if(colmodel->boundingBox.min.x - radius > x ||
	   colmodel->boundingBox.max.x + radius < x)
		return false;
	y = VDot(sph, Forward(veh));
	if(colmodel->boundingBox.min.y - radius > y ||
	   colmodel->boundingBox.max.y + radius < y)
		return false;
	z = VDot(sph, Up(veh));
	if(colmodel->boundingBox.min.z - radius > z ||
	   colmodel->boundingBox.max.z + radius < z)
		return false;

	return true;
}

static RpMaterial*
SetCompAlphaCB(RpMaterial *material, void *data)
{
	uint32 alpha = (uint32)(uintptr)data;
	RwRGBA *col = (RwRGBA*)RpMaterialGetColor(material);	// get rid of const
	col->alpha = alpha;
	return material;
}

void
Vehicle_SetComponentAtomicAlpha(CVehicle *veh, RpAtomic *atomic, int32 alpha)
{
	RpGeometry *geo = RpAtomicGetGeometry(atomic);
	RpGeometrySetFlags(geo, RpGeometryGetFlags(geo) | rpGEOMETRYMODULATEMATERIALCOLOR);
	RpGeometryForAllMaterials(geo, SetCompAlphaCB, (void*)(uintptr)alpha);
}

void
Vehicle_UpdateClumpAlphaOf(CVehicle *veh)
{
	RpClump *clump = (RpClump*)ENT(veh)->m_rwObject;
	int clumpAlpha = VisibilityPlugins_GetClumpAlpha(clump);

	// The next alpha is worked out in C
	clumpAlpha = Vehicle_UpdateClumpAlpha(clumpAlpha, VEH(veh)->bFadeOut);
	VisibilityPlugins_SetClumpAlpha(clump, clumpAlpha);
}

void
Vehicle_HeliDustGenerate(CEntity *heli, float radius, float ground, int rnd)
{
	int i;
	float angle;
	CColPoint point;
	CEntity *entity;
	uint8 r, g, b;

	if(heli == nil)
		return;

	uint8 surface = SURFACE_TARMAC;
	int frm = (*Timer_GetFrameCounter()) & 7;
	float testLowZ = ground - 10.0f;
	float dustSize = 0.0f;
	float baseSize = 1.0f;
	float offset = 1.0f;	// when heli is tilted
	float particleZ = -101.0f;
	int n = 0;

	if(ENT(heli)->m_modelIndex == MI_RCGOBLIN || ENT(heli)->m_modelIndex == MI_RCRAIDER){
		radius = 3.0f;
		dustSize = 0.04f;
		baseSize = 0.07f;
		offset = 0.3f;
	}

	CVector heliPos = Position(heli);

	if(Entity_IsVehicle(ENT(heli)) && IsCarV((CVehicle*)heli)){
		heliPos.x -= (heliPos.z - ground)*Up(heli).x*offset*0.5f;
		heliPos.y -= (heliPos.z - ground)*Up(heli).y*offset*0.5f;
	}

	float steamSize = 0.25f * radius * baseSize;
	float splashSize = 0.3f * radius * baseSize;

	i = 0;
	for(i = 0; i < 32+rnd; i++){
		angle = i * TWOPI/32.0f;
		CVector pos = V3(radius*Cos(angle), radius*Sin(angle), 0.0f);
		CVector dir = VScale(V3(pos.x, pos.y, 1.0f), 0.01f);
		pos = VAdd(pos, heliPos);

		if(i < 32 && i == 4*frm){
			if(World_ProcessVerticalLineP(&pos, testLowZ, &point, &entity, true, false, false, false, true, false, nil)){
				n = rnd;
				particleZ = point.point.z;
				surface = point.surfaceB;
			}else
				n = 0;

			float waterLevel = 0.0f;
			if(WaterLevel_GetWaterLevelXYZ(pos.x, pos.y, pos.z, &waterLevel, false) && waterLevel > particleZ){
				surface = SURFACE_WATER;
				n = rnd;
				particleZ = waterLevel;
			}
		}

		if(n){
			pos.z = particleZ;
			if(surface == SURFACE_WATER){
				// Delegate the colour of the spray to the C implementation
				r = VehicleLogic_HeliWaterChannel(TimeCycle_GetDirectionalRed(), TimeCycle_GetAmbientRed_Obj());
				g = VehicleLogic_HeliWaterChannel(TimeCycle_GetDirectionalGreen(), TimeCycle_GetAmbientGreen_Obj());
				b = VehicleLogic_HeliWaterChannel(TimeCycle_GetDirectionalBlue(), TimeCycle_GetAmbientBlue_Obj());
				CRGBA col1 = { .r = r, .g = g, .b = b, .a = (uint8)General_GetRandomNumberInRangeInt(8, 32) };
				CRGBA col2 = { .r = 255, .g = 255, .b = 255, .a = 32 };

				if(n&1)
					Particle_AddParticleColour(PARTICLE_STEAM_NY_SLOWMOTION, &pos, &dir, nil, steamSize, &col2, 0, 0, 0, 0);
				else
					Particle_AddParticleColour(PARTICLE_CAR_SPLASH, &pos, &dir, nil, splashSize, &col1,
						General_GetRandomNumberInRangeFloat(0.0f, 10.0f),
						General_GetRandomNumberInRangeFloat(0.0f, 90.0f), 1, 0);
			}else{
				// Delegate the colour of the dust to the C implementation
				VehicleLogic_HeliDustColor(surface, &r, &g, &b);
				CRGBA col = { .r = r, .g = g, .b = b, .a = 32 };
				if(heliPos.z - pos.z < 20.0f)
					Particle_AddParticleColour(PARTICLE_HELI_DUST, &pos, &dir, nil, dustSize, &col, 0, 0, 0, 0);
			}

			n--;
		}
	}
}

#define GLARE_MIN_DIST (13.0f)
#define GLARE_FULL_DIST (30.0f)
#define GLARE_MIN_ANGLE (0.99f)
#define GLARE_FULL_ANGLE (0.995f)

void
Vehicle_DoSunGlare(CVehicle *veh)
{
	if(ENT(veh)->bRenderScorched || Position(veh).z < 0.0f ||
	   Vehicle_GetAppearance(veh) != VEHICLE_APPEARANCE_CAR || Weather_SunGlare <= 0.0f)
		return;

	CVector camPos;
	Camera_GetPosition(&camPos);
	CVector camDir = VSub(camPos, Position(veh));
	float dist = VMag(camDir);
	camDir = VScale(camDir, 2.0f/dist);
	TimeCycleVector *sunDir = TimeCycle_GetSunDirection();
	CVector glareVec = VAdd(camDir, V3(sunDir->x, sunDir->y, sunDir->z));
	CVector localGlareVec;
	localGlareVec.x = VDot(glareVec, Right(veh));
	localGlareVec.y = VDot(glareVec, Forward(veh));
	localGlareVec.z = 0.0;
	VectorMath_Normalise(&localGlareVec);

	float fwdX = Forward(veh).x, fwdY = Forward(veh).y;
	Normalise2D(&fwdX, &fwdY);
	float camX = camDir.x, camY = camDir.y;
	Normalise2D(&camX, &camY);
	float fwdness = Abs(fwdX*camX + fwdY*camY);

	// Delegate the strength of the glare to the C implementation
	float strength;
	if(!VehicleLogic_SunGlareStrength(fwdness, dist, &strength))
		return;

	float intens = 0.8f * strength * Weather_SunGlare;
	int r = VehicleLogic_SunGlareChannel(intens, TimeCycle_GetSunCoreRed());
	int g = VehicleLogic_SunGlareChannel(intens, TimeCycle_GetSunCoreGreen());
	int b = VehicleLogic_SunGlareChannel(intens, TimeCycle_GetSunCoreBlue());

	CColModel *colmodel = EntityColModel(veh);
	Collision_CalculateTrianglePlanes(colmodel);

	int i;
	for(i = 0; i < colmodel->numTriangles-2; i += 2){
		int a1 = colmodel->triangles[i].a;
		int b1 = colmodel->triangles[i].b;
		int c1 = colmodel->triangles[i].c;
		int a2 = colmodel->triangles[i+1].a;
		int b2 = colmodel->triangles[i+1].b;
		int c2 = colmodel->triangles[i+1].c;
		CVector vert1 = CV(CompressedVector_Get(&colmodel->vertices[a1]));
		CVector vert4 = V3(0.0f, 0.0f, 0.0f);
		// Need an upward surface
		if(vert1.z <= 0.0f)
			continue;

		// Delegate the search of the fourth vertex of the quad to the C implementation
		int fourthVertex = 0;
		int numTri2Verts = VehicleLogic_FindQuadVertex(a1, b1, c1, a2, b2, c2, &fourthVertex);
		if(numTri2Verts == 1)
			vert4 = CV(CompressedVector_Get(&colmodel->vertices[fourthVertex]));
		// Need exactly one vertex from tri2 for a quad with tri1
		if(numTri2Verts != 1)
			continue;

		CVector vb = CV(CompressedVector_Get(&colmodel->vertices[b1]));
		CVector vc = CV(CompressedVector_Get(&colmodel->vertices[c1]));
		CVector mid = VScale(VAdd(VAdd(VAdd(vert1, vb), vc), vert4), 1.0f/4.0f);
		float dy = mid.y - vert1.y;
		float dx = mid.x - vert1.x;
		// Delegate the distance of the glare to the C implementation
		float gdist = VehicleLogic_GlareDistance(dx, dy);
		if(gdist > 0.6f){
			CVector pos = VAdd(MatTimes(veh, VAdd(VScale(localGlareVec, gdist), mid)), camDir);
			Coronas_RegisterCoronaType((uintptr)veh + 27 + i,
				r, g, b, 255,
				&pos, 0.9f*Weather_SunGlare, 90.0f,
				CORONA_TYPE_STAR, CORONA_FLARE_NONE,
				CORONA_REFLECTION_OFF, CORONA_LOSCHECK_OFF,
				CORONA_STREAK_OFF, 0.0f);
		}
	}
}

// Kills one occupant when the vehicle explodes
static void
KillOccupant(CPed *ped)
{
	Darkel_RegisterKillByPlayer(ped, WEAPONTYPE_EXPLOSION, false);
	if(PED(ped)->m_nPedState == PED_DRIVING){
		Ped_SetDead(ped);
		if(!Ped_IsPlayer((CEntity*)ped))
			Entity_FlagToDestroyWhenNextProcessed((CEntity*)ped);
	}else
		Ped_SetDieDefault(ped);
}

void
Vehicle_KillPedsInVehicle(CVehicle *veh)
{
	int i;
	CVehicleData *v = VEH(veh);
	if(v->pDriver)
		KillOccupant(v->pDriver);
	for(i = 0; i < v->m_nNumMaxPassengers; i++){
		if(v->pPassengers[i])
			KillOccupant(v->pPassengers[i]);
	}
}

void
DestroyVehicleAndDriverAndPassengers(CVehicle* pVehicle)
{
	int i;
	CVehicleData *v = VEH(pVehicle);
	if (v->pDriver) {
		Darkel_RegisterKillByPlayer(v->pDriver, WEAPONTYPE_UNIDENTIFIED, false);
		Entity_FlagToDestroyWhenNextProcessed((CEntity*)v->pDriver);
	}
	for (i = 0; i < v->m_nNumMaxPassengers; i++) {
		if (v->pPassengers[i]) {
			Darkel_RegisterKillByPlayer(v->pPassengers[i], WEAPONTYPE_UNIDENTIFIED, false);
			Entity_FlagToDestroyWhenNextProcessed((CEntity*)v->pPassengers[i]);
		}
	}
	World_Remove((CEntity*)pVehicle);
	Vehicle_DestroyInPool(pVehicle);
}

void
Vehicle_DestroyInPool(CVehicle *vehicle)
{
	// Run the destructor, then free the pool slot, without the class operator delete
	Entity_DestructEntity((CEntity*)vehicle);
	CPool_Delete(Pools_GetVehiclePool(), vehicle);
}

#ifdef COMPATIBLE_SAVES
// Writes the x, y and z of a matrix row after a 4 byte pad
static void
SaveRow(uint8 **buf, float x, float y, float z)
{
	ZeroSaveBuf(buf, 4);
	WriteSaveBuf(buf, &x, sizeof(x));
	WriteSaveBuf(buf, &y, sizeof(y));
	WriteSaveBuf(buf, &z, sizeof(z));
}

// Reads the x, y and z of a matrix row after a 4 byte pad
static void
LoadRow(uint8 **buf, float *x, float *y, float *z)
{
	SkipSaveBuf(buf, 4);
	ReadSaveBuf(x, buf, sizeof(*x));
	ReadSaveBuf(y, buf, sizeof(*y));
	ReadSaveBuf(z, buf, sizeof(*z));
}

void
Vehicle_SaveImpl(CVehicle *veh, uint8 **buf)
{
	CVehicleData *v = VEH(veh);
	CMatrix *m = MAT(veh);
	SaveRow(buf, m->rx, m->ry, m->rz);
	SaveRow(buf, m->fx, m->fy, m->fz);
	SaveRow(buf, m->ux, m->uy, m->uz);
	SaveRow(buf, m->px, m->py, m->pz);
	ZeroSaveBuf(buf, 16);
	Entity_SaveEntityFlags((CEntity*)veh, buf);
	ZeroSaveBuf(buf, 208);
	AutoPilot_Save(&v->AutoPilot, buf);
	WriteSaveBuf(buf, &v->m_currentColour1, sizeof(v->m_currentColour1));
	WriteSaveBuf(buf, &v->m_currentColour2, sizeof(v->m_currentColour2));
	ZeroSaveBuf(buf, 2);
	WriteSaveBuf(buf, &v->m_nAlarmState, sizeof(v->m_nAlarmState));
	ZeroSaveBuf(buf, 42);
	WriteSaveBuf(buf, &v->m_nNumMaxPassengers, sizeof(v->m_nNumMaxPassengers));
	ZeroSaveBuf(buf, 3);
	WriteSaveBuf(buf, &v->field_1D0[0], sizeof(v->field_1D0[0]));
	WriteSaveBuf(buf, &v->field_1D0[1], sizeof(v->field_1D0[1]));
	WriteSaveBuf(buf, &v->field_1D0[2], sizeof(v->field_1D0[2]));
	WriteSaveBuf(buf, &v->field_1D0[3], sizeof(v->field_1D0[3]));
	ZeroSaveBuf(buf, 8);
	WriteSaveBuf(buf, &v->m_fSteerAngle, sizeof(v->m_fSteerAngle));
	WriteSaveBuf(buf, &v->m_fGasPedal, sizeof(v->m_fGasPedal));
	WriteSaveBuf(buf, &v->m_fBrakePedal, sizeof(v->m_fBrakePedal));
	WriteSaveBuf(buf, &v->VehicleCreatedBy, sizeof(v->VehicleCreatedBy));
	uint8 flags = 0;
	if (v->bIsLawEnforcer) flags |= BIT(0);
	if (v->bIsLocked) flags |= BIT(3);
	if (v->bEngineOn) flags |= BIT(4);
	if (v->bIsHandbrakeOn) flags |= BIT(5);
	if (v->bLightsOn) flags |= BIT(6);
	if (v->bFreebies) flags |= BIT(7);
	WriteSaveBuf(buf, &flags, sizeof(flags));
	ZeroSaveBuf(buf, 10);
	WriteSaveBuf(buf, &v->m_fHealth, sizeof(v->m_fHealth));
	WriteSaveBuf(buf, &v->m_nCurrentGear, sizeof(v->m_nCurrentGear));
	ZeroSaveBuf(buf, 3);
	WriteSaveBuf(buf, &v->m_fChangeGearTime, sizeof(v->m_fChangeGearTime));
	ZeroSaveBuf(buf, 12);
	WriteSaveBuf(buf, &v->m_nTimeOfDeath, sizeof(v->m_nTimeOfDeath));
	ZeroSaveBuf(buf, 2);
	WriteSaveBuf(buf, &v->m_nBombTimer, sizeof(v->m_nBombTimer));
	ZeroSaveBuf(buf, 12);
	WriteSaveBuf(buf, &v->m_nDoorLock, sizeof(v->m_nDoorLock));
	ZeroSaveBuf(buf, 108);
}

void
Vehicle_LoadImpl(CVehicle *veh, uint8 **buf)
{
	CVehicleData *v = VEH(veh);
	CMatrix tmp;
	memset(&tmp, 0, sizeof(tmp));
	LoadRow(buf, &tmp.rx, &tmp.ry, &tmp.rz);
	LoadRow(buf, &tmp.fx, &tmp.fy, &tmp.fz);
	LoadRow(buf, &tmp.ux, &tmp.uy, &tmp.uz);
	LoadRow(buf, &tmp.px, &tmp.py, &tmp.pz);
	Matrix_Assign(MAT(veh), &tmp);
	SkipSaveBuf(buf, 16);
	Entity_LoadEntityFlags((CEntity*)veh, buf);
	SkipSaveBuf(buf, 208);
	AutoPilot_Load(&v->AutoPilot, buf);
	ReadSaveBuf(&v->m_currentColour1, buf, sizeof(v->m_currentColour1));
	ReadSaveBuf(&v->m_currentColour2, buf, sizeof(v->m_currentColour2));
	SkipSaveBuf(buf, 2);
	ReadSaveBuf(&v->m_nAlarmState, buf, sizeof(v->m_nAlarmState));
	SkipSaveBuf(buf, 42);
	ReadSaveBuf(&v->m_nNumMaxPassengers, buf, sizeof(v->m_nNumMaxPassengers));
	SkipSaveBuf(buf, 3);
	ReadSaveBuf(&v->field_1D0[0], buf, sizeof(v->field_1D0[0]));
	ReadSaveBuf(&v->field_1D0[1], buf, sizeof(v->field_1D0[1]));
	ReadSaveBuf(&v->field_1D0[2], buf, sizeof(v->field_1D0[2]));
	ReadSaveBuf(&v->field_1D0[3], buf, sizeof(v->field_1D0[3]));
	SkipSaveBuf(buf, 8);
	ReadSaveBuf(&v->m_fSteerAngle, buf, sizeof(v->m_fSteerAngle));
	ReadSaveBuf(&v->m_fGasPedal, buf, sizeof(v->m_fGasPedal));
	ReadSaveBuf(&v->m_fBrakePedal, buf, sizeof(v->m_fBrakePedal));
	ReadSaveBuf(&v->VehicleCreatedBy, buf, sizeof(v->VehicleCreatedBy));
	uint8 flags;
	ReadSaveBuf(&flags, buf, sizeof(flags));
	v->bIsLawEnforcer = !!(flags & BIT(0));
	v->bIsLocked = !!(flags & BIT(3));
	v->bEngineOn = !!(flags & BIT(4));
	v->bIsHandbrakeOn = !!(flags & BIT(5));
	v->bLightsOn = !!(flags & BIT(6));
	v->bFreebies = !!(flags & BIT(7));
	SkipSaveBuf(buf, 10);
	ReadSaveBuf(&v->m_fHealth, buf, sizeof(v->m_fHealth));
	ReadSaveBuf(&v->m_nCurrentGear, buf, sizeof(v->m_nCurrentGear));
	SkipSaveBuf(buf, 3);
	ReadSaveBuf(&v->m_fChangeGearTime, buf, sizeof(v->m_fChangeGearTime));
	SkipSaveBuf(buf, 12);
	ReadSaveBuf(&v->m_nTimeOfDeath, buf, sizeof(v->m_nTimeOfDeath));
	SkipSaveBuf(buf, 2);
	ReadSaveBuf(&v->m_nBombTimer, buf, sizeof(v->m_nBombTimer));
	SkipSaveBuf(buf, 12);
	ReadSaveBuf(&v->m_nDoorLock, buf, sizeof(v->m_nDoorLock));
	SkipSaveBuf(buf, 108);
}
#endif

bool
IsVehiclePointerValid(CVehicle* pVehicle)
{
	if (!pVehicle)
		return false;
	int index = CPool_GetJustIndex_NoFreeAssert(Pools_GetVehiclePool(), pVehicle);
#ifdef FIX_BUGS
	if (index < 0 || index >= NUMVEHICLES)
#else
	if (index < 0 || index > NUMVEHICLES)
#endif
		return false;
	return VEH(pVehicle)->m_vehType == VEHICLE_TYPE_PLANE || PHYS(pVehicle)->m_entryInfoList.first;
}

bool
Vehicle_IsVehiclePointerValid(CVehicle *pVehicle)
{
	return IsVehiclePointerValid(pVehicle);
}

CEntity *Vehicle_AsEntity(CVehicle *vehicle) { return (CEntity*)vehicle; }
CVehicle *Vehicle_FromEntity(CEntity *entity) { return (CVehicle*)entity; }
CVehicleData *Vehicle_GetData(CVehicle *vehicle) { return VEH(vehicle); }

bool *Vehicle_GetAllDodosCheatPtr(void) { return &Vehicle_bAllDodosCheat; }
bool *Vehicle_GetAllTaxisHaveNitroPtr(void) { return &Vehicle_bAllTaxisHaveNitro; }
bool *Vehicle_GetDisableRemoteDetonationOnContactPtr(void) { return &Vehicle_bDisableRemoteDetonationOnContact; }
bool *Vehicle_GetDisableRemoteDetonationPtr(void) { return &Vehicle_bDisableRemoteDetonation; }
bool *Vehicle_GetWheelsOnlyCheatPtr(void) { return &Vehicle_bWheelsOnlyCheat; }
bool *Vehicle_GetCheat8Ptr(void) { return &Vehicle_bCheat8; }
bool Vehicle_AnyCarCheatActive(void) { return Vehicle_bAllDodosCheat || Vehicle_bCheat3 || Vehicle_bHoverCheat || Vehicle_bCheat8 || Vehicle_bCheat9; }
//- rouz edit (Claude)
