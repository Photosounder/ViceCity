//+ rouz edit (Claude)
// The boats and the Skimmer seaplane, in C
#include "common.h"
#include "main.h"

#include "General.h"
#include "Timecycle.h"
#include "Weather.h"
#include "HandlingMgr.h"
#include "CarAI.h"
#include "CarCtrl.h"
#include "RwHelper.h"
#include "ModelIndices.h"
#include "VisibilityPlugins.h"
#include "DMAudio.h"
#include "Camera.h"
#include "Darkel.h"
#include "Explosion.h"
#include "Particle.h"
#include "ParticleObject.h"
#include "WaterLevel.h"
#include "Floater.h"
#include "World.h"
#include "Stats.h"
#include "Pools.h"
#include "Pad.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "PlayerInfo.h"
#include "Weapon.h"
#include "WeaponLogic.h"
#include "WeaponInfo.h"
#include "Object.h"
#include "ObjectLayout.h"
#include "Boat.h"
#include "BoatLayout.h"
#include "BoatLogic.h"
#include "AnimBlendAssociation.h"
#include "AnimManager.h"
#include "RpAnimBlend.h"
#include "Record.h"
#include "Shadows.h"
#include "Wanted.h"
#include "SaveBuf.h"
#include "VehicleLogic.h"
#include "VehicleModelInfo.h"
#include "ClumpModelInfo.h"
#include "BaseModelInfo.h"
#include "ModelRegistry.h"
#include "ColModel.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "Physical.h"
#include "PhysicalForces.h"
#include "Timer.h"
#include "VectorMath.h"
#include "MatrixMath.h"
#if defined(LIBRW) && defined(EXTENDED_PIPELINES)
#include "custompipes.h"
#endif

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define BOAT(e) (&((CBoatStruct*)ENTCHK(e, ENTCHK_BOAT))->boat) // rouz edit (Claude)
#define OBJ(e) (&((CObjectStruct*)ENTCHK(e, ENTCHK_OBJ))->object) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)

#define INVALID_ORIENTATION (-9999.99f)

float Boat_MAX_WAKE_LENGTH = 50.0f;
float Boat_MIN_WAKE_INTERVAL = 2.0f;
float Boat_WAKE_LIFETIME = 150.0f;

static float fShapeLength = 0.4f;
static float fShapeTime = 0.05f;
static float fRangeMult = 0.6f;
static float fTimeMult = 1.2f/150.0f;	// 1.2f/WAKE_LIFETIME

CBoat *Boat_apFrameWakeGeneratingBoats[4];

const uint32 Boat_nSaveStructSize =
#ifdef COMPATIBLE_SAVES
	1216;
#else
	sizeof(CBoatStruct);
#endif

static float fSeaPlaneWaterResistance = 30.0f;

static RwIm3DVertex KeepWaterOutVertices[4];
static RwImVertexIndex KeepWaterOutIndices[6];

// Small vector helpers standing in for the CVector operators
static CVector V3(float x, float y, float z) { CVector v = { x, y, z }; return v; }
static CVector VAdd(CVector a, CVector b) { return V3(a.x+b.x, a.y+b.y, a.z+b.z); }
static CVector VSub(CVector a, CVector b) { return V3(a.x-b.x, a.y-b.y, a.z-b.z); }
static CVector VScale(CVector a, float s) { return V3(a.x*s, a.y*s, a.z*s); }
static float VDot(CVector a, CVector b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
static float VMagSqr(CVector a) { return VDot(a, a); }
static float VMag(CVector a) { return Sqrt(VMagSqr(a)); }
static float VHeading(CVector a) { return Atan2(-a.x, a.y); }
static CVector PV(PhysicalVec v) { return V3(v.x, v.y, v.z); }
static PhysicalVec ToPV(CVector v) { PhysicalVec p = { v.x, v.y, v.z }; return p; }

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

static CColModel *
EntityColModel(void *e)
{
	return (CColModel*)((CBaseModelInfoData*)ModelRegistry_Get(ENT(e)->m_modelIndex))->m_colModel;
}

static float
DistSqFromCamera(CVector *pos)
{
	return VisibilityPlugins_GetDistanceSquaredFromCameraPos((RwV3d*)pos);
}

void
Boat_Init(CVehicle *veh, int mi)
{
	int16 i;
	VehicleModelInfoC *minfo = (VehicleModelInfoC*)ModelRegistry_Get(mi);
	CEntityData *e = ENT(veh);
	CPhysicalData *ph = PHYS(veh);
	CVehicleData *v = VEH(veh);
	CBoatData *b = BOAT(veh);

	// Initialize the boom at the former door-constructor boundary
	Door_Init(&b->m_boom);
	v->m_vehType = VEHICLE_TYPE_BOAT;
	b->m_fAccelerate = 0.0f;
	b->m_fBrake = 0.0f;
	b->m_fSteeringLeftRight = 0.0f;
	b->m_nPadID = 0;
	b->m_fMovingRotation = 0.0f;
	b->m_fMovingSpeed = 0.0f;
	b->m_skimmerThingTimer = 0.0f;
	b->m_nPoliceShoutTimer = (*Timer_GetTimeInMilliseconds());
	Entity_SetModelIndex((CEntity*)veh, mi);

	v->pHandling = &mod_HandlingManager.HandlingData[(tVehicleType)minfo->m_handlingId];
	v->pFlyingHandling = HandlingMgr_GetFlyingPointer(&mod_HandlingManager, (tVehicleType)minfo->m_handlingId);
	b->pBoatHandling = HandlingMgr_GetBoatPointer(&mod_HandlingManager, (tVehicleType)minfo->m_handlingId);
	VehicleModelInfo_ChooseVehicleColour(minfo, &v->m_currentColour1, &v->m_currentColour2);

	ph->m_fMass = v->pHandling->fMass;
	ph->m_fTurnMass = v->pHandling->fTurnMass / 2.0f;
	ph->m_vecCentreOfMass.x = v->pHandling->CentreOfMass.x;
	ph->m_vecCentreOfMass.y = v->pHandling->CentreOfMass.y;
	ph->m_vecCentreOfMass.z = v->pHandling->CentreOfMass.z;
	ph->m_fAirResistance = v->pHandling->Dimension.x * v->pHandling->Dimension.z / ph->m_fMass;
	ph->m_fElasticity = 0.1f;
	ph->m_fBuoyancy = v->pHandling->fBuoyancy;
	v->m_fSteerAngle = 0.0f;
	v->m_fGasPedal = 0.0f;
	v->m_fBrakePedal = 0.0f;

	b->m_boat_unused3 = false;

	b->m_fVolumeUnderWater = 7.0f;
	b->m_fPrevVolumeUnderWater = 7.0f;
	b->m_vecBuoyancePoint.x = 0.0f;
	b->m_vecBuoyancePoint.y = 0.0f;
	b->m_vecBuoyancePoint.z = 0.0f;

	b->m_nDeltaVolumeUnderWater = 0;
	b->bBoatInWater = true;
	b->bPropellerInWater = true;

	ph->bIsInWater = true;

	ph->m_phys_unused1 = 0.0f;
	b->m_boat_unused2 = 0;
	b->m_bIsAnchored = true;
	b->m_fOrientation = INVALID_ORIENTATION;
	e->bTouchingWater = true;
	b->m_fDamage = 0.0f;
	b->m_pSetOnFireEntity = nil;
	b->m_nNumWakePoints = 0;

	for (i = 0; i < ARRAY_SIZE(b->m_afWakePointLifeTime); i++)
		b->m_afWakePointLifeTime[i] = 0.0f;

	v->m_nAmmoInClip = 20;

	if(e->m_modelIndex == MI_MARQUIS)
		Door_SetLimits(&b->m_boom, -PI/10.0f, PI/10.0f, 0, 2);
	else
		Door_SetLimits(&b->m_boom, -PI/5.0f, PI/5.0f, 0, 2);
}

void
Boat_SetModelIndex(CVehicle *veh, uint32 id)
{
	Vehicle_SetModelIndexImpl(veh, id);
	Boat_SetupModelNodes(veh);
}

void
Boat_GetComponentWorldPosition(CVehicle *veh, int32 component, CVector *pos)
{
	*pos = *(CVector*)RwMatrixGetPos(RwFrameGetLTM((RwFrame*)BOAT(veh)->m_aBoatNodes[component]));
}

void
Boat_ProcessControl(CVehicle *veh)
{
	CEntityData *e = ENT(veh);
	CPhysicalData *ph = PHYS(veh);
	CVehicleData *v = VEH(veh);
	CBoatData *b = BOAT(veh);
	CMatrix *m = MAT(veh);
	bool onLand = ph->m_fDamageImpulse > 0.0f && ph->m_vecDamageNormal.z > 0.1f;

	Boat_PruneWakeTrail(b, *Timer_GetTimeStep());

	if(e->bRenderScorched)
		ph->m_fBuoyancy *= 0.99f;

#ifdef FIX_BUGS
	if(FindPlayerPed() && Wanted_GetWantedLevel(PlayerPed_GetWanted(FindPlayerPed())) > 0 && e->m_modelIndex == MI_PREDATOR && v->pDriver && IsPolicePedModel(ENT(v->pDriver)->m_modelIndex)) {
#else
	if(Wanted_GetWantedLevel(PlayerPed_GetWanted(FindPlayerPed())) > 0 && e->m_modelIndex == MI_PREDATOR){
#endif
		CVehicle *playerVeh = FindPlayerVehicle();
		if(playerVeh && Vehicle_GetAppearanceOf(playerVeh) == VEHICLE_APPEARANCE_BOAT &&
		   (v->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_FARAWAY ||
		    v->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_CLOSE ||
		    v->AutoPilot.m_nCarMission == MISSION_BLOCKPLAYER_FARAWAY ||
		    v->AutoPilot.m_nCarMission == MISSION_BLOCKPLAYER_CLOSE ||
		    v->AutoPilot.m_nCarMission == MISSION_ATTACKPLAYER) &&
		   (*Timer_GetTimeInMilliseconds()) > b->m_nPoliceShoutTimer){
			DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_PED_VCPA_PLAYER_FOUND, 0.0f);
			b->m_nPoliceShoutTimer = (*Timer_GetTimeInMilliseconds()) + 4500 + (General_GetRandomNumber()&0xFFF);
		}
	}

	int r, g, bl;
	CRGBA dropColor, splashColor, jetColor;
	dropColor.color32 = 0;
	// Delegate the colour channels of the splash to the C implementation
	r = Boat_SprayColorChannel(127.5f, TimeCycle_GetAmbientRed_Obj(), 0.5f, TimeCycle_GetDirectionalRed());
	g = Boat_SprayColorChannel(127.5f, TimeCycle_GetAmbientGreen_Obj(), 0.5f, TimeCycle_GetDirectionalGreen());
	bl = Boat_SprayColorChannel(127.5f, TimeCycle_GetAmbientBlue_Obj(), 0.5f, TimeCycle_GetDirectionalBlue());
	splashColor.r = r;
	splashColor.g = g;
	splashColor.b = bl;
	splashColor.a = General_GetRandomNumberInRangeInt(160, 196);

	// Delegate the colour channels of the jet to the C implementation
	r = Boat_SprayColorChannel(229.5f, TimeCycle_GetAmbientRed(), 0.85f, TimeCycle_GetDirectionalRed());
	g = Boat_SprayColorChannel(229.5f, TimeCycle_GetAmbientGreen(), 0.85f, TimeCycle_GetDirectionalGreen());
	bl = Boat_SprayColorChannel(229.5f, TimeCycle_GetAmbientBlue(), 0.85f, TimeCycle_GetDirectionalBlue());
	jetColor.r = r;
	jetColor.g = g;
	jetColor.b = bl;
	jetColor.a = General_GetRandomNumberInRangeInt(196, 228);

	General_GetRandomNumber();	// unused

	Vehicle_UpdateClumpAlphaOf(veh);
	Vehicle_ProcessCarAlarmOf(veh);

	switch(e->m_status){
	case STATUS_PLAYER:
		b->m_bIsAnchored = false;
		b->m_fOrientation = INVALID_ORIENTATION;
		Boat_ProcessControlInputs(veh, 0);
		if(e->m_modelIndex == MI_PREDATOR)
			Vehicle_DoFixedMachineGuns(veh);

		if (!RecordChase_IsRecording()) // rouz edit (ChatGPT)
			Boat_DoDriveByShootings(veh);
		break;
	case STATUS_SIMPLE:
		b->m_bIsAnchored = false;
		b->m_fOrientation = INVALID_ORIENTATION;
		CarAI_UpdateCarAI(veh);
		Physical_ProcessControlImpl((CEntity*)veh);
		b->bBoatInWater = true;
		b->bPropellerInWater = true;
		ph->bIsInWater = true;
		return;
	case STATUS_PHYSICS:
		b->m_bIsAnchored = false;
		b->m_fOrientation = INVALID_ORIENTATION;
		CarAI_UpdateCarAI(veh);
		CarCtrl_SteerAICarWithPhysics(veh);
		break;
	case STATUS_ABANDONED:
	case STATUS_WRECKED:
		b->bBoatInWater = true;
		b->bPropellerInWater = true;
		ph->bIsInWater = true;
		v->m_fSteerAngle = 0.0;
		v->bIsHandbrakeOn = false;
		v->m_fBrakePedal = 0.5f;
		v->m_fGasPedal = 0.0f;
		if(VMag(VSub(Position(veh), *PlayerInfo_FindPlayerCentreOfWorld_NoSniperShiftP())) > 150.0f){
			ph->m_vecMoveSpeed = ToPV(V3(0.0f, 0.0f, 0.0f));
			ph->m_vecTurnSpeed = ToPV(V3(0.0f, 0.0f, 0.0f));
			return;
		}
		break;
	default: break;
	}

	// rouz window control
	rouz_veh_apply_controls_from_window((void *) veh);

	float collisionDamage = v->pHandling->fCollisionDamageMultiplier * ph->m_fDamageImpulse;
#ifdef FIX_BUGS
	if(e->m_status == STATUS_PLAYER && Stats_GetPercentageProgress() >= 100.0f)
		collisionDamage *= 0.5f;
	if (collisionDamage > 25.0f && e->m_status != STATUS_WRECKED && !e->bCollisionProof) {
#else
	if(collisionDamage > 25.0f && e->m_status != STATUS_WRECKED){
#endif
		float prevHealth = v->m_fHealth;
		if(prevHealth >= 250.0f){
#ifndef FIX_BUGS
			// if collisionDamage < 50 we actually increase health here...
			if(e->m_status == STATUS_PLAYER && Stats_GetPercentageProgress() >= 100.0f)
				collisionDamage *= 0.5f;
#endif
			// Delegate the damage to the health to the C implementation
			BoatCollisionResult collision = Boat_CollisionDamage(v->m_fHealth, collisionDamage, veh == FindPlayerVehicle(), v->bTakeLessDamage, v->pDriver != nil);
			if(collision.driverAnnoyed)
				Ped_Say((CEntity*)v->pDriver, SOUND_PED_ANNOYED_DRIVER);
			v->m_fHealth = collision.health;
			if(collision.setOnFire)
				b->m_pSetOnFireEntity = ph->m_pDamageEntity;
		}
	}

	// Damage particles
	CVector camPos;
	Camera_GetPosition(&camPos);
	if(v->m_fHealth <= 460.0f && e->m_status != STATUS_WRECKED &&
	   VehicleLogic_WithinSquare(m->px, m->py, camPos.x, camPos.y, 200.0f)){
		CVector moveSpeed = PV(ph->m_vecMoveSpeed);
		float speedSq = VMagSqr(moveSpeed);
		CVector smokeDir = VScale(moveSpeed, 0.8f);
		CVector smokePos;
		switch(e->m_modelIndex){
		case MI_SPEEDER:
			smokePos = V3(0.4f, -2.4f, 0.8f);
			smokeDir = VAdd(smokeDir, VScale(Right(veh), 0.05f));
			smokeDir.z += 0.2f*moveSpeed.z;
			break;
		case MI_REEFER:
			smokePos = V3(2.0f, -1.0f, 0.5f);
			smokeDir = VAdd(smokeDir, VScale(Right(veh), 0.07f));
			break;
		case MI_PREDATOR:
		default:
			smokePos = V3(-1.5f, -0.5f, 1.2f);
			smokeDir = VAdd(smokeDir, VScale(Right(veh), -0.08f));
			break;
		}

		smokePos = MatTimes(veh, smokePos);

		// On fire
		if(v->m_fHealth < 250.0f){
			CVector flameDir = V3(0.0f, 0.0f, General_GetRandomNumberInRangeFloat(2.25f/200.0f, 0.09f));
			Particle_AddParticle(PARTICLE_CARFLAME, &smokePos, &flameDir, nil, 0.9f, 0, 0, 0, 0);
			CVector smokePos2 = smokePos;
			smokePos2.x += General_GetRandomNumberInRangeFloat(-2.25f/4.0f, 2.25f/4.0f);
			smokePos2.y += General_GetRandomNumberInRangeFloat(-2.25f/4.0f, 2.25f/4.0f);
			smokePos2.z += General_GetRandomNumberInRangeFloat(2.25f/4.0f, 2.25f);
			CVector zero = V3(0.0f, 0.0f, 0.0f);
			Particle_AddParticle(PARTICLE_ENGINE_SMOKE2, &smokePos2, &zero, nil, 0.0f, 0, 0, 0, 0);

			b->m_fDamage += Timer_GetTimeStepInMilliseconds();
			if(b->m_fDamage > 5000.0f)
				Vehicle_BlowUpCar(veh, b->m_pSetOnFireEntity);
		}

		if(speedSq < 0.25f && ((*Timer_GetFrameCounter()) + e->m_randomSeed) & 1)
			Particle_AddParticle(PARTICLE_ENGINE_STEAM, &smokePos, &smokeDir, nil, 0.0f, 0, 0, 0, 0);
		if(speedSq < 0.25f && v->m_fHealth <= 390.0f){
			CVector dir = VScale(smokeDir, 1.25f);
			Particle_AddParticle(PARTICLE_ENGINE_SMOKE, &smokePos, &dir, nil, 0.0f, 0, 0, 0, 0);
		}
	}

	bool bSeparateTurnForce = e->bHasHitWall;
	Physical_ProcessControlImpl((CEntity*)veh);

	CVector buoyanceImpulse = V3(0.0f, 0.0f, 0.0f);
	CVector buoyancePoint = V3(0.0f, 0.0f, 0.0f);
	if(Buoyancy_ProcessBuoyancyBoat((CEntity*)veh, v->pHandling->fBuoyancy, &buoyancePoint, &buoyanceImpulse, bSeparateTurnForce)){
		float timeStep = *Timer_GetTimeStep();
		// Process boat in water
		if(0.1f * ph->m_fMass * GRAVITY*timeStep < buoyanceImpulse.z){
			b->bBoatInWater = true;
			ph->bIsInWater = true;
			if (Up(veh).z < -0.6f && Abs(ph->m_vecMoveSpeed.x) < 0.05 && Abs(ph->m_vecMoveSpeed.y) < 0.05) {
				v->bIsDrowning = true;
				if (v->pDriver){
					ENT(v->pDriver)->bTouchingWater = true;
					Ped_InflictDamage((CEntity*)v->pDriver, nil, WEAPONTYPE_DROWNING, timeStep, PEDPIECE_TORSO, 0);
				}
			}
			else
				v->bIsDrowning = false;
		}else{
			b->bBoatInWater = false;
			ph->bIsInWater = false;
			v->bIsDrowning = false;
		}

		b->m_fVolumeUnderWater = mod_Buoyancy.m_volumeUnderWater;
		b->m_vecBuoyancePoint.x = buoyancePoint.x;
		b->m_vecBuoyancePoint.y = buoyancePoint.y;
		b->m_vecBuoyancePoint.z = buoyancePoint.z;
		if(e->m_modelIndex == MI_SKIMMER && Up(veh).z < -0.5f && General_AbsBothBelow(ph->m_vecMoveSpeed.x, ph->m_vecMoveSpeed.y, 0.2f))
			MoveForce(veh, VScale(buoyanceImpulse, 0.03f));
		else
			MoveForce(veh, buoyanceImpulse);
		if(bSeparateTurnForce)
			TurnForce(veh, VScale(buoyanceImpulse, 0.4f), buoyancePoint);

		// TODO: what is this?
		if(e->m_modelIndex == MI_SKIMMER)
			if(b->m_skimmerThingTimer != 0.0f ||
			   Forward(veh).z < -0.5f && Up(veh).z > -0.5f && ph->m_vecMoveSpeed.z < -0.15f &&
			   buoyanceImpulse.z > 0.01f*ph->m_fMass * GRAVITY*timeStep &&
			   buoyanceImpulse.z < 0.4f*ph->m_fMass * GRAVITY*timeStep){
				float turnImpulse = -0.00017f*Forward(veh).z*buoyanceImpulse.z * ph->m_fMass*timeStep;
				TurnForce(veh, VScale(Forward(veh), turnImpulse), Up(veh));
				b->bBoatInWater = false;
				//BUG? aren't we forgetting the timestep here?
				float moveImpulse = -0.5f*VDot(PV(ph->m_vecMoveSpeed), Forward(veh)) * ph->m_fMass;
				MoveForce(veh, VScale(Forward(veh), moveImpulse));
				if(b->m_skimmerThingTimer == 0.0f)
					b->m_skimmerThingTimer = (*Timer_GetTimeInMilliseconds()) + 300.0f;
				else if(b->m_skimmerThingTimer < (*Timer_GetTimeInMilliseconds()))
					b->m_skimmerThingTimer = 0.0f;
			}

		if(!onLand && b->bBoatInWater && Up(veh).z > 0.0f){
			float impulse = VMagSqr(PV(ph->m_vecMoveSpeed))*b->pBoatHandling->fAqPlaneForce*buoyanceImpulse.z*timeStep*0.5f;
			if(e->m_modelIndex == MI_SKIMMER)
				impulse *= 1.0f + v->m_fGasPedal;
			else if(v->m_fGasPedal > 0.05f)
				impulse *= v->m_fGasPedal;
			else
				impulse = 0.0f;
			impulse = General_MinFloat(impulse, GRAVITY*b->pBoatHandling->fAqPlaneLimit*ph->m_fMass*timeStep);
			MoveForce(veh, VScale(Up(veh), impulse));
			TurnForce(veh, VScale(Up(veh), impulse), VSub(buoyancePoint, VScale(Forward(veh), b->pBoatHandling->fAqPlaneOffset)));
		}

		// Handle boat moving forward
		float fwdSpeed = 1.0f;
		if(Abs(v->m_fGasPedal) > 0.05f || (fwdSpeed = Sqrt(ph->m_vecMoveSpeed.x*ph->m_vecMoveSpeed.x + ph->m_vecMoveSpeed.y*ph->m_vecMoveSpeed.y)) > 0.01f){
			if(b->bBoatInWater && fwdSpeed > 0.05f)
				Boat_AddWakePoint((CBoatStruct*)veh, m->px, m->py);

			float steerFactor = 1.0f;
			if(e->m_status == STATUS_PLAYER){
				float steerLoss = VDot(PV(ph->m_vecMoveSpeed), Forward(veh))*v->pHandling->fTractionBias;
				if(Pad_GetHandBrake(Pad_GetPad(0)))
					steerLoss *= 0.5f;
				steerFactor -= steerLoss;
				// Delegate the limit to the C implementation
				steerFactor = VehicleLogic_ClampValue(steerFactor, 0.0f, 1.0f);
			}

			CollisionVector3 boundMin = EntityColModel(veh)->boundingBox.min;
			CVector propeller = V3(0.0f, boundMin.y*b->pBoatHandling->fThrustY, boundMin.z*b->pBoatHandling->fThrustZ);
			propeller = MatTimes3x3(veh, propeller);
			CVector propellerWorld = VAdd(Position(veh), propeller);

			// Delegate the sine and cosine of the thrust angle to the C implementation
			float steerSin, steerCos;
			Boat_SteerSinCos(v->m_fSteerAngle, steerFactor, &steerSin, &steerCos);
			float waterLevel;
			WaterLevel_GetWaterLevelXYZ(propellerWorld.x, propellerWorld.y, propellerWorld.z, &waterLevel, true);
			if(propellerWorld.z-0.5f < waterLevel){
				// Delegate the depth of the propeller to the C implementation
				float propellerDepth = Boat_PropellerDepth(waterLevel, propellerWorld.z);
				b->bPropellerInWater = true;

				bool bSlowAhead = false;
				if(Abs(v->m_fGasPedal) > 0.01f && e->m_modelIndex != MI_SKIMMER){
					if(Abs(v->m_fGasPedal) < 0.05f)
						bSlowAhead = true;

					CVector forceDir = MatTimes3x3(veh, V3(-steerSin, steerCos, -Abs(v->m_fSteerAngle)));
					// Delegate the thrust of the propeller to the C implementation
					const float forceDirC[3] = { forceDir.x, forceDir.y, forceDir.z };
					float forceC[3];
					Boat_PropellerThrust(propellerDepth, v->m_fGasPedal, v->pHandling->Transmission.fEngineAcceleration, v->pHandling->fMass, forceDirC, onLand, forceC);
					CVector force = V3(forceC[0], forceC[1], forceC[2]);
					if(onLand){
						MoveForce(veh, VScale(force, timeStep));
					}else{
						MoveForce(veh, VScale(force, timeStep));
						TurnForce(veh, VScale(force, timeStep), VSub(propeller, VScale(Up(veh), b->pBoatHandling->fThrustAppZ)));
						float rightForce = -VDot(Right(veh), force)*v->pHandling->fTractionMultiplier;
						TurnForce(veh, VScale(Right(veh), rightForce * timeStep), Up(veh));
					}

					// Spray some particles
					CVector jetDir = VScale(force, -0.04f);
					if(v->m_fGasPedal > 0.0f){
						if(e->m_status == STATUS_PLAYER){
							// no actual particles for player...
						}else if(Entity_IsVisibleImpl((CEntity*)veh) && (((*Timer_GetFrameCounter()) + e->m_randomSeed) & 1) &&
						         DistSqFromCamera(&propellerWorld) < SQR(70.0f * Camera_GetGenerationDistMultiplier())){
							jetDir.z = 0.015f;
							jetDir.x *= 3.5f;
							jetDir.y *= 3.5f;
							propellerWorld.z += 0.5f;

							Particle_AddParticleColour(PARTICLE_BOAT_SPLASH, &propellerWorld, &jetDir, nil, 1.25f, &jetColor,
								General_GetRandomNumberInRangeInt(0, 5),
								General_GetRandomNumberInRangeInt(0, 90), 1, 500);

							CVector splashDir = VScale(jetDir, 0.75f);
							Particle_AddParticleColour(PARTICLE_CAR_SPLASH, &propellerWorld, &splashDir, nil, 0.5f, &splashColor,
								General_GetRandomNumberInRangeInt(0, 30),
								General_GetRandomNumberInRangeInt(0, 45), 3, 500);
						}
					}
				}else
					bSlowAhead = true;

				if(!onLand && bSlowAhead){
					// Delegate the force of the slowing propeller to the C implementation
					float force = Boat_SlowAheadForce(v->pHandling->fTractionLoss, VDot(PV(ph->m_vecMoveSpeed), Forward(veh)), ph->m_fTurnMass, v->m_fGasPedal, e->m_status == STATUS_PLAYER);
					CVector propellerForce = VScale(MatTimes3x3(veh, V3(-steerSin*force, 0.0f, 0.0f)), propellerDepth);
					MoveForce(veh, VScale(propellerForce, timeStep));
					TurnForce(veh, VScale(propellerForce, timeStep), propeller);
					float rightForce = -steerSin * force * 0.75f/steerFactor * General_MaxFloat(timeStep, 0.01f);
					TurnForce(veh, VScale(Right(veh), rightForce), Up(veh));
				}
			}else
				b->bPropellerInWater = false;

			if(v->pHandling->fSuspensionBias != 0.0f){
				CVector fwd = Forward(veh);
				CVector right = V3(fwd.y, -fwd.x, 0.0f);	// CrossProduct(GetForward(), CVector(0.0f, 0.0f, 1.0f))
				float rightSpeed = VDot(PV(ph->m_vecMoveSpeed), right);
				float impulse = 0.1f*v->pHandling->fSuspensionBias * ph->m_fMass * b->m_fVolumeUnderWater * rightSpeed * timeStep;
				MoveForce(veh, VSub(right, VScale(V3(-right.y, right.x, 0.0f), impulse * 0.3f)));
			}

			if(e->m_status == STATUS_PLAYER && Pad_GetHandBrake(Pad_GetPad(0))){
				float fwdSpeed = VDot(PV(ph->m_vecMoveSpeed), Forward(veh));
				if(fwdSpeed > 0.0f){
					float impulse = -0.1f*v->pHandling->fSuspensionLowerLimit * ph->m_fMass * b->m_fVolumeUnderWater * fwdSpeed * timeStep;
					MoveForce(veh, VScale(Forward(veh), impulse));
				}
			}
		}

		// Slow down or push down boat as it approaches the world limits
		// Delegate the limits of the speed at the edge of the world to the C implementation
		ph->m_vecMoveSpeed.x = Boat_WorldEdgeSpeed(ph->m_vecMoveSpeed.x, m->px, WORLD_MAX_X-100.0f, WORLD_MIN_X+100.0f);	// east and west
		ph->m_vecMoveSpeed.y = Boat_WorldEdgeSpeed(ph->m_vecMoveSpeed.y, m->py, WORLD_MAX_Y-100.0f, WORLD_MIN_Y+100.0f);	// north and south

		if(!onLand && b->bBoatInWater && !bSeparateTurnForce)
			Boat_ApplyWaterResistance(veh);

		if((e->m_modelIndex != MI_SKIMMER || b->m_skimmerThingTimer == 0.0f) && !bSeparateTurnForce){
			// No idea what exactly is going on here besides drag in YZ
			CVector turnSpeed = TimesMat3x3(PV(ph->m_vecTurnSpeed), veh);	// invert - to local space
			// Delegate the drag on the turn speed to the C implementation
			float forceUp = Boat_TurnDrag(b->pBoatHandling->vecTurnRes.x, b->pBoatHandling->vecTurnRes.y, b->pBoatHandling->vecTurnRes.z, timeStep,
				turnSpeed.x, &turnSpeed.y, &turnSpeed.z, ph->m_fTurnMass);
			ph->m_vecTurnSpeed = ToPV(MatTimes3x3(veh, turnSpeed));	// back to world
			CVector com = MatTimes3x3(veh, PV(ph->m_vecCentreOfMass));
			TurnForce(veh, VScale(Up(veh), forceUp), VAdd(com, Forward(veh)));
		}

		b->m_nDeltaVolumeUnderWater = (b->m_fVolumeUnderWater-b->m_fPrevVolumeUnderWater)*10000;

		// Falling into water
		if(!onLand && b->bBoatInWater && Up(veh).z > 0.0f){
			float splashVol = b->m_nDeltaVolumeUnderWater*b->pBoatHandling->fWaveAudioMult;
			if(splashVol > 200.0f)
				DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_CAR_SPLASH, splashVol);

			if(b->m_nDeltaVolumeUnderWater > 200){
				// Delegate the speeds of the splash to the C implementation
				float speedUp, speedFwd;
				Boat_SplashImpulse(b->m_nDeltaVolumeUnderWater, VMagSqr(PV(ph->m_vecMoveSpeed)), ph->m_vecMoveSpeed.z, VDot(PV(ph->m_vecMoveSpeed), Forward(veh)),
					v->pHandling->fBrakeDeceleration, v->pHandling->fBrakeBias, &speedUp, &speedFwd);
				CVector speed = VAdd(VScale(Forward(veh), speedFwd), V3(0.0f, 0.0f, speedUp));
				CVector splashImpulse = VScale(speed, ph->m_fMass);
				MoveForce(veh, splashImpulse);
				TurnForce(veh, splashImpulse, buoyancePoint);
			}
		}

		// Splashes
		float speed = VMag(PV(ph->m_vecMoveSpeed));
		if(speed > 0.05f && Up(veh).x > 0.0f && !Camera_GetLookingForwardFirstPerson() && Entity_IsVisibleImpl((CEntity*)veh) &&
		   (v->AutoPilot.m_nCarMission != MISSION_CRUISE || ((*Timer_GetFrameCounter())&2) == 0)){
			CVector splashPos, splashDir, dir;
			float splashSize, front, waterLevel;
			CVector buoyPoint = V3(b->m_vecBuoyancePoint.x, b->m_vecBuoyancePoint.y, b->m_vecBuoyancePoint.z);

			// Delegate the shape of the splashes of the kind of boat to the C implementation
			int splashKind;
			switch(e->m_modelIndex){
			case MI_RIO: splashKind = BOAT_SPLASH_RIO; break;
			case MI_SQUALO: splashKind = BOAT_SPLASH_SQUALO; break;
			case MI_REEFER: splashKind = BOAT_SPLASH_REEFER; break;
			case MI_COASTG: splashKind = BOAT_SPLASH_COASTG; break;
			case MI_DINGHY: splashKind = BOAT_SPLASH_DINGHY; break;
			default: splashKind = BOAT_SPLASH_DEFAULT; break;
			}
			BoatSplashParams splashParams = Boat_SplashParams(splashKind);

			// Splash on the right side of the bow
			splashSize = splashParams.sizeFactor*speed;
			front = splashParams.frontFactor * EntityColModel(veh)->boundingBox.max.y;
			splashDir = VScale(PV(ph->m_vecMoveSpeed), splashParams.moveFactor);
			splashDir.z += splashParams.upFactor*speed;
			splashDir = VAdd(splashDir, VScale(Right(veh), splashParams.rightFactor*speed));
			splashPos = Position(veh);
			if(splashParams.addBuoyancePoint)
				splashPos = VAdd(splashPos, buoyPoint);
			splashPos = VAdd(splashPos, VScale(Right(veh), splashParams.rightOffset));
			splashPos = VAdd(splashPos, VScale(Forward(veh), front));
			if(splashParams.upOffset != 0.0f)
				splashPos.z += splashParams.upOffset;
			if(splashSize > 0.75f) splashSize = 0.75f;
			if(v->AutoPilot.m_nCarMission == MISSION_CRUISE)
				splashDir = VScale(splashDir, 1.5f);
			static float lifeMult = 1000.0f;
			static float lifeBase = 300.0f;
			splashDir.z += 0.0003f*b->m_nDeltaVolumeUnderWater;
			WaterLevel_GetWaterLevelXYZ(splashPos.x, splashPos.y, splashPos.z, &waterLevel, true);
			if(splashPos.z-waterLevel < 3.0f &&
			   DistSqFromCamera(&splashPos) < SQR(70.0f * Camera_GetGenerationDistMultiplier())){
				splashPos.z = waterLevel + 0.1f;
				dir = VScale(splashDir, 0.75f);
				Particle_AddParticleColour(PARTICLE_CAR_SPLASH, &splashPos, &dir, nil, splashSize+0.1f, &splashColor,
					General_GetRandomNumberInRangeFloat(0.0f, 10.0f), General_GetRandomNumberInRangeFloat(0.0f, 90.0f),
					1, lifeBase + splashDir.z*lifeMult);
				Particle_AddParticleColour(PARTICLE_BOAT_SPLASH, &splashPos, &splashDir, nil, splashSize, &jetColor,
					General_GetRandomNumberInRangeFloat(0.0f, 0.4f), General_GetRandomNumberInRangeFloat(0.0f, 45.0f),
					0, lifeBase + splashDir.z*lifeMult);
			}

			// Splash on the left side of the bow
			splashDir = VScale(PV(ph->m_vecMoveSpeed), splashParams.moveFactor);
			splashDir.z += splashParams.upFactor*speed;
			splashDir = VSub(splashDir, VScale(Right(veh), splashParams.rightFactor*speed));
			splashPos = Position(veh);
			if(splashParams.addBuoyancePoint)
				splashPos = VAdd(splashPos, buoyPoint);
			splashPos = VSub(splashPos, VScale(Right(veh), splashParams.rightOffset));
			splashPos = VAdd(splashPos, VScale(Forward(veh), front));
			if(splashParams.upOffset != 0.0f)
				splashPos.z += splashParams.upOffset;
			if(v->AutoPilot.m_nCarMission == MISSION_CRUISE)
				splashDir = VScale(splashDir, 1.5f);
			splashDir.z += 0.0003f*b->m_nDeltaVolumeUnderWater;
			WaterLevel_GetWaterLevelXYZ(splashPos.x, splashPos.y, splashPos.z, &waterLevel, true);
			if(splashPos.z-waterLevel < 3.0f &&
			   DistSqFromCamera(&splashPos) < SQR(70.0f * Camera_GetGenerationDistMultiplier())){
				splashPos.z = waterLevel + 0.1f;
				dir = VScale(splashDir, 0.75f);
				Particle_AddParticleColour(PARTICLE_CAR_SPLASH, &splashPos, &dir, nil, splashSize+0.1f, &splashColor,
					General_GetRandomNumberInRangeFloat(0.0f, 10.0f), General_GetRandomNumberInRangeFloat(0.0f, 90.0f),
					1, lifeBase + splashDir.z*lifeMult);
				Particle_AddParticleColour(PARTICLE_BOAT_SPLASH, &splashPos, &splashDir, nil, splashSize, &jetColor,
					General_GetRandomNumberInRangeFloat(0.0f, 0.4f), General_GetRandomNumberInRangeFloat(0.0f, 45.0f),
					0, lifeBase + splashDir.z*lifeMult);
			}
		}

		// Spray waterdrops on screen
		if(Camera_GetLookingForwardFirstPerson() && FindPlayerVehicle() && VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_BOAT &&
		   b->m_nDeltaVolumeUnderWater > 0 && numWaterDropOnScreen < 20){
			CVector dropPos;
			CVector dropDir = V3(General_GetRandomNumberInRangeFloat(-0.25f, 0.25f), General_GetRandomNumberInRangeFloat(1.0f, 0.75f), 0.0f);
			float camSpeed = Camera_GetCameraAverageSpeed();

			int frm = General_GetRandomNumber() & 1;
			if(camSpeed < 0.35f){
				dropPos.x = General_GetRandomNumberInRangeInt(50, (int)SCREEN_WIDTH-50);
				dropPos.y = General_GetRandomNumberInRangeInt(50, (int)SCREEN_HEIGHT-50);
			}else{
				dropPos.x = General_GetRandomNumberInRangeInt(200, (int)SCREEN_WIDTH-200);
				dropPos.y = General_GetRandomNumberInRangeInt(150, (int)SCREEN_HEIGHT-150);
			}
			dropPos.z = 1.0f;

			if(camSpeed > 0.35f){
				if((int)SCREEN_WIDTH / 2 < dropPos.x)
					dropPos.x += General_GetRandomNumberInRangeFloat(0.35f, camSpeed)*7.5f;
				else
					dropPos.x -= General_GetRandomNumberInRangeFloat(0.35f, camSpeed)*7.5f;

				if((int)SCREEN_HEIGHT / 2 < dropPos.y)
					dropPos.y += General_GetRandomNumberInRangeFloat(0.35f, camSpeed)*7.5f;
				else
					dropPos.y -= General_GetRandomNumberInRangeFloat(0.35f, camSpeed)*7.5f;
			}

			if(Particle_AddParticleColour(PARTICLE_WATERDROP, &dropPos, &dropDir, nil,
					General_GetRandomNumberInRangeFloat(0.1f, 0.15f), &dropColor, 0, 0, frm, 0))
				numWaterDropOnScreen++;
		}

		if(b->m_fPrevVolumeUnderWater == 0.0f && b->m_fVolumeUnderWater > 0.0f && e->m_modelIndex == MI_SKIMMER){
			CVector splashDir = V3(0.0f, 0.0f, 0.25f*speed);
			CVector splashPos = Position(veh);
			float level;
			WaterLevel_GetWaterLevelXYZ(splashPos.x, splashPos.y, splashPos.z, &level, true);
			splashPos.z = level;
			ParticleObject_AddObjectFull(POBJECT_CAR_WATER_SPLASH, &splashPos, &splashDir, 0.0f, 65, &splashColor, true);
		}

		b->m_fPrevVolumeUnderWater = b->m_fVolumeUnderWater;
	}else{
		b->bBoatInWater = false;
		ph->bIsInWater = false;
#ifdef FIX_BUGS
		v->bIsDrowning = false;
#endif
	}

	if(e->m_modelIndex == MI_SKIMMER && (*Timer_GetTimeStep()) > 0.0f){
		// Delegate the speed of the rotor to the C implementation
		b->m_fMovingSpeed = Boat_SkimmerMovingSpeed(b->m_fMovingSpeed, (*Timer_GetTimeStep()), e->m_status == STATUS_PLAYER);
		if(e->m_status == STATUS_PLAYER)
			Vehicle_FlyingControl(veh, FLIGHT_MODEL_SEAPLANE);
	}else if(*Vehicle_GetCheat8Ptr())
		Vehicle_FlyingControl(veh, FLIGHT_MODEL_PLANE);

	if(b->m_bIsAnchored){
		ph->m_vecMoveSpeed.x = 0.0f;
		ph->m_vecMoveSpeed.y = 0.0f;

		if(b->m_fOrientation == INVALID_ORIENTATION){
			b->m_fOrientation = VHeading(Forward(veh));
		}else{
			// is this some inlined CPlaceable method?
			float px = m->px, py = m->py, pz = m->pz;
			MatrixMath_RotateZ(m->f, b->m_fOrientation - VHeading(Forward(veh)));
			m->px = px;
			m->py = py;
			m->pz = pz;
		}
	}

	Vehicle_ProcessDelayedExplosion(veh);
}

void
Boat_ProcessControlInputs(CVehicle *veh, uint8 pad)
{
	CVehicleData *v = VEH(veh);
	CBoatData *b = BOAT(veh);
	CPad *p;

	b->m_nPadID = pad;
	if(b->m_nPadID > 3)
		b->m_nPadID = 3;
	p = Pad_GetPad(pad);

	b->m_fBrake += (Pad_GetBrake(p)/255.0f - b->m_fBrake)*0.1f;
	// Delegate the limit to the C implementation
	b->m_fBrake = VehicleLogic_ClampValue(b->m_fBrake, 0.0f, 1.0f);

	if(b->m_fBrake < 0.05f){
		b->m_fBrake = 0.0f;
		b->m_fAccelerate += (Pad_GetAccelerate(p)/255.0f - b->m_fAccelerate)*0.1f;
		// Delegate the limit to the C implementation
		b->m_fAccelerate = VehicleLogic_ClampValue(b->m_fAccelerate, 0.0f, 1.0f);
	}else
		b->m_fAccelerate = -b->m_fBrake*0.3f;

	b->m_fSteeringLeftRight += (-Pad_GetSteeringLeftRight(p)/128.0f - b->m_fSteeringLeftRight)*0.2f;
	// Delegate the limit to the C implementation
	b->m_fSteeringLeftRight = VehicleLogic_ClampValue(b->m_fSteeringLeftRight, -1.0f, 1.0f);

	float steeringSq = b->m_fSteeringLeftRight < 0.0f ? -SQR(b->m_fSteeringLeftRight) : SQR(b->m_fSteeringLeftRight);
	v->m_fSteerAngle = v->pHandling->fSteeringLock * DEGTORAD(steeringSq);
	v->m_fGasPedal = b->m_fAccelerate;
}

void
Boat_ApplyWaterResistance(CVehicle *veh)
{
	CEntityData *e = ENT(veh);
	CPhysicalData *ph = PHYS(veh);
	CVehicleData *v = VEH(veh);
	CBoatData *b = BOAT(veh);

	// TODO: figure out how this works
	float fwdSpeed = VDot(PV(ph->m_vecMoveSpeed), Forward(veh));

	// Delegate the factors of the water resistance to the C implementation
	float fx, fy, fz;
	Boat_WaterResistanceFactors(b->m_fVolumeUnderWater, ph->m_fMass, v->pHandling->fSuspensionForceLevel, e->m_modelIndex == MI_SKIMMER, fSeaPlaneWaterResistance, fwdSpeed,
		b->pBoatHandling->vecMoveRes.x, b->pBoatHandling->vecMoveRes.y, b->pBoatHandling->vecMoveRes.z, (*Timer_GetTimeStep()), &fx, &fy, &fz);

	CVector moveSpeed = TimesMat3x3(PV(ph->m_vecMoveSpeed), veh);	// invert - to local space
	moveSpeed.x *= fx;
	moveSpeed.y *= fy;
	moveSpeed.z *= fz;
	float force = (fy - 1.0f) * moveSpeed.y * ph->m_fMass;
	ph->m_vecMoveSpeed = ToPV(MatTimes3x3(veh, moveSpeed));	// back to world

	TurnForce(veh, VScale(Forward(veh), force), VScale(Up(veh), -1.0f));

	// Delegate the vertical resistance to the C implementation
	ph->m_vecMoveSpeed.z = Boat_WaterResistanceVertical(ph->m_vecMoveSpeed.z, fz);
}

static RwObject*
GetBoatAtomicObjectCB(RwObject *object, void *data)
{
	RpAtomic *atomic = (RpAtomic*)object;
	assert(RwObjectGetType(object) == rpATOMIC);
	if(RpAtomicGetFlags(atomic) & rpATOMICRENDER)
		*(RpAtomic**)data = atomic;
	return object;
}

void
Boat_BlowUpCar(CVehicle *veh, CEntity *culprit)
{
	RpAtomic *atomic;
	RwFrame *frame;
	RwMatrix *matrix;
	CObject *obj;
	CEntityData *e = ENT(veh);
	CPhysicalData *ph = PHYS(veh);
	CVehicleData *v = VEH(veh);
	RwFrame *moving = (RwFrame*)BOAT(veh)->m_aBoatNodes[BOAT_MOVING];
	CMatrix *m = MAT(veh);

	if(!v->bCanBeDamaged)
		return;

	// explosion pushes vehicle up
	ph->m_vecMoveSpeed.z += 0.13f;
	e->m_status = STATUS_WRECKED;
	e->bRenderScorched = true;

	v->m_fHealth = 0.0;
	v->m_nBombTimer = 0;
	Camera_CamShake(0.7f, m->px, m->py, m->pz);

	Vehicle_KillPedsInVehicle(veh);

	v->bEngineOn = false;
	v->bLightsOn = false;
	Vehicle_SetLawEnforcer(veh, false);

	CVector pos = Position(veh);
	Explosion_AddNative((CEntity*)veh, culprit, EXPLOSION_BOAT, &pos, COLLISION_POINT_REF(pos), 0, true, -1.0f);
	Darkel_RegisterCarBlownUpByPlayer(veh);
	if(moving == nil)
		return;

	// much like CAutomobile::SpawnFlyingComponent from here on

	atomic = nil;
	RwFrameForAllObjects(moving, GetBoatAtomicObjectCB, &atomic);
	if(atomic == nil)
		return;

	// Allocate the flying boat component without invoking C++ new.
	CObjectPool *objectPool = Pools_GetObjectPool();
	// Access raw storage through the C store or pool API
	obj = ((CObject*)CPool_New(objectPool));
#ifdef FIX_BUGS
	if (!obj) {
		int32 i;
		// Access raw storage through the C store or pool API
		for (i = 0; i < CPool_GetSize(objectPool); i++) {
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
		return;

	CEntityData *oe = ENT(obj);
	CPhysicalData *op = PHYS(obj);
	CObjectState *os = OBJ(obj);

	Entity_SetModelIndexNoCreate((CEntity*)obj, MI_CAR_WHEEL);

	// object needs base model
	Object_RefModelInfo((CEntity*)obj, e->m_modelIndex);

	// create new atomic
	matrix = RwFrameGetLTM(moving);
	frame = RwFrameCreate();
	atomic = RpAtomicClone(atomic);
	*RwFrameGetMatrix(frame) = *matrix;
	RpAtomicSetFrame(atomic, frame);
	VisibilityPlugins_SetAtomicRenderCallback(atomic, nil);
	Entity_AttachToRwObject((CEntity*)obj, atomic);
	oe->bDontStream = true;

	// init object
	op->m_fMass = 10.0f;
	op->m_fTurnMass = 25.0f;
	op->m_fAirResistance = 0.99f;
	op->m_fElasticity = 0.1f;
	op->m_fBuoyancy = op->m_fMass*GTA_GRAVITY/0.75f; // rouz edit (Claude)
	os->ObjectCreatedBy = TEMP_OBJECT;
	oe->bIsStatic = false;
	os->bIsPickup = false;

	// life time
	Object_nNoTempObjects++;
	os->m_nEndOfLifeTime = (*Timer_GetTimeInMilliseconds()) + 20000;

	op->m_vecMoveSpeed = ph->m_vecMoveSpeed;
	if(m->uz > 0.0f)
		op->m_vecMoveSpeed.z = 0.3f;
	else
		op->m_vecMoveSpeed.z = 0.0f;

	op->m_vecTurnSpeed = ToPV(VScale(PV(ph->m_vecTurnSpeed), 2.0f));
	op->m_vecTurnSpeed.x = 0.5f;

	// push component away from boat
	CVector dist = VSub(Position(obj), Position(veh));
	VectorMath_Normalise(&dist);
	if(m->uz > 0.0f)
		dist = VAdd(dist, Up(veh));
	MAT(obj)->px += dist.x;
	MAT(obj)->py += dist.y;
	MAT(obj)->pz += dist.z;

	World_Add((CEntity*)obj);

	atomic = nil;
	RwFrameForAllObjects(moving, GetBoatAtomicObjectCB, &atomic);
	if(atomic)
		RpAtomicSetFlags(atomic, 0);
}

static RpMaterial*
SetCompAlphaCB(RpMaterial *material, void *data)
{
	uint32 alpha = (uint32)(uintptr)data;
	RwRGBA *col = (RwRGBA*)RpMaterialGetColor(material);	// get rid of const
	col->alpha = alpha;
	return material;
}

// CVehicle::SetComponentAtomicAlpha
static void
SetComponentAtomicAlpha(RpAtomic *atomic, int32 alpha)
{
	RpGeometry *geo = RpAtomicGetGeometry(atomic);
	RpGeometrySetFlags(geo, RpGeometryGetFlags(geo) | rpGEOMETRYMODULATEMATERIALCOLOR);
	RpGeometryForAllMaterials(geo, SetCompAlphaCB, (void*)(uintptr)alpha);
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

void
Boat_PreRender(CVehicle *veh)
{
	CMatrix matrix;
	CVector pos;
	RpAtomic *atomic;
	CEntityData *e = ENT(veh);
	CPhysicalData *ph = PHYS(veh);
	CVehicleData *v = VEH(veh);
	CBoatData *b = BOAT(veh);
	void **nodes = (void**)b->m_aBoatNodes;
	float timeStep = *Timer_GetTimeStep();

	matrix.m_attachment = nil;
	matrix.m_hasRwMatrix = false;

	if(e->m_modelIndex == MI_SKIMMER){
		b->m_fMovingRotation += b->m_fMovingSpeed*timeStep;
		if(b->m_fMovingRotation > TWOPI) b->m_fMovingRotation -= TWOPI;
		// Delegate the alpha of the rotor to the C implementation
		int alpha = Boat_SeaplaneRotorAlpha(b->m_fMovingSpeed);
		if(e->m_status == STATUS_PLAYER || e->m_status == STATUS_PLAYER_REMOTE || e->m_status == STATUS_PLAYER_PLAYBACKFROMBUFFER){
			if(nodes[BOAT_RUDDER]){
				float sine = Sin(v->m_fSteerAngle);
				pos = NodeAttach(&matrix, nodes[BOAT_RUDDER]);
				MatrixMath_SetRotate(matrix.f, 0.0f, 0.0f, -v->m_fSteerAngle);
				MatrixMath_Rotate(matrix.f, 0.0f, DEGTORAD(22.0f)*sine, 0.0f);
				NodeUpdate(&matrix, pos);
			}
			if(nodes[BOAT_FLAP_LEFT]){
				pos = NodeAttach(&matrix, nodes[BOAT_FLAP_LEFT]);
				MatrixMath_SetRotateXOnly(matrix.f, -v->m_fSteerAngle);
				NodeUpdate(&matrix, pos);
			}
			if(nodes[BOAT_FLAP_RIGHT]){
				pos = NodeAttach(&matrix, nodes[BOAT_FLAP_RIGHT]);
				MatrixMath_SetRotateXOnly(matrix.f, v->m_fSteerAngle);
				NodeUpdate(&matrix, pos);
			}
			// FIX: Planes can also be controlled with GetCarGunUpDown
			CPad *pad = Pad_GetPad(0);
#ifdef FIX_BUGS
			static float steeringUpDown = 0.0f;
#ifdef FREE_CAM
			if(!Camera_GetFreeCam() || (Camera_GetFreeCam() && !Input_affectedByController)) // rouz edit (ChatGPT)
#endif
			// Delegate the smoothing of the steering to the C implementation
			steeringUpDown = Boat_SmoothSteeringUD(steeringUpDown, (Abs(Pad_GetCarGunUpDown(pad)) > 1.0f ? (-Pad_GetCarGunUpDown(pad)/128.0f) : (-Pad_GetSteeringUpDown(pad)/128.0f)), timeStep);
#ifdef FREE_CAM
			else
				steeringUpDown = -Pad_GetSteeringUpDown(pad)/128.0f;
#endif
#else
			float steeringUpDown = -Pad_GetSteeringUpDown(pad)/128.0f;
#endif
			if(nodes[BOAT_REARFLAP_LEFT]){
				pos = NodeAttach(&matrix, nodes[BOAT_REARFLAP_LEFT]);
				MatrixMath_SetRotateXOnly(matrix.f, steeringUpDown);
				NodeUpdate(&matrix, pos);
			}
			if(nodes[BOAT_REARFLAP_RIGHT]){
				pos = NodeAttach(&matrix, nodes[BOAT_REARFLAP_RIGHT]);
				MatrixMath_SetRotateXOnly(matrix.f, steeringUpDown);
				NodeUpdate(&matrix, pos);
			}
		}
		if(nodes[BOAT_MOVING]){
			pos = NodeAttach(&matrix, nodes[BOAT_MOVING]);
			MatrixMath_SetRotateYOnly(matrix.f, b->m_fMovingRotation);
			NodeUpdate(&matrix, pos);

			atomic = nil;
			RwFrameForAllObjects((RwFrame*)nodes[BOAT_MOVING], GetBoatAtomicObjectCB, &atomic);
			if(atomic)
				SetComponentAtomicAlpha(atomic, alpha);
		}
		if(nodes[BOAT_WINDSCREEN]){
			pos = NodeAttach(&matrix, nodes[BOAT_WINDSCREEN]);
			MatrixMath_SetRotateYOnly(matrix.f, -b->m_fMovingRotation);
			NodeUpdate(&matrix, pos);

			atomic = nil;
			RwFrameForAllObjects((RwFrame*)nodes[BOAT_WINDSCREEN], GetBoatAtomicObjectCB, &atomic);
			if(atomic)
				// Delegate the alpha of the windscreen to the C implementation
				SetComponentAtomicAlpha(atomic, Boat_WindscreenAlpha(alpha));
		}
		Shadows_StoreShadowForVehicle(veh, VEH_SHD_TYPE_SEAPLANE);
	}else if(e->m_modelIndex == MI_COASTG || e->m_modelIndex == MI_DINGHY || e->m_modelIndex == MI_RIO ||
	         e->m_modelIndex == MI_SQUALO || e->m_modelIndex == MI_MARQUIS){
		if(nodes[BOAT_RUDDER]){
			pos = NodeAttach(&matrix, nodes[BOAT_RUDDER]);
			MatrixMath_SetRotateZOnly(matrix.f, -v->m_fSteerAngle);
			NodeUpdate(&matrix, pos);
		}
		if(nodes[BOAT_REARFLAP_LEFT]){
			pos = NodeAttach(&matrix, nodes[BOAT_REARFLAP_LEFT]);
			MatrixMath_SetRotateZOnly(matrix.f, -v->m_fSteerAngle);
			NodeUpdate(&matrix, pos);
		}
		if(nodes[BOAT_REARFLAP_RIGHT]){
			pos = NodeAttach(&matrix, nodes[BOAT_REARFLAP_RIGHT]);
			MatrixMath_SetRotateZOnly(matrix.f, -v->m_fSteerAngle);
			NodeUpdate(&matrix, pos);
		}
	}

	if(e->m_modelIndex == MI_RIO || e->m_modelIndex == MI_MARQUIS){
		float axes[3] = { 0.0f, 0.0f, 0.0f };
		Door_Process(&b->m_boom, veh);
		axes[b->m_boom.m_nAxis] = b->m_boom.m_fAngle;
		pos = NodeAttach(&matrix, nodes[BOAT_FLAP_LEFT]);
		MatrixMath_SetRotate(matrix.f, axes[0], axes[1], axes[2]);
		NodeUpdate(&matrix, pos);
	}

	if(e->m_modelIndex == MI_RIO){
		// That little wind propeller
		if(nodes[BOAT_FLAP_RIGHT]){
			pos = NodeAttach(&matrix, nodes[BOAT_FLAP_RIGHT]);

			float flapHeading = VHeading(V3(matrix.fx, matrix.fy, matrix.fz));
			float boatHeading = VHeading(Forward(veh));

			// Delegate the speed of the propeller to the C implementation
			b->m_fMovingSpeed = Boat_RioPropellerSpeed(flapHeading, boatHeading, Weather_Wind, b->m_fMovingSpeed, timeStep);

			MatrixMath_SetRotateZOnly(matrix.f, flapHeading + b->m_fMovingSpeed*timeStep);
			NodeUpdate(&matrix, pos);
		}
		if(nodes[BOAT_MOVING]){
			pos = NodeAttach(&matrix, nodes[BOAT_MOVING]);
			MatrixMath_SetRotateYOnly(matrix.f, b->m_fMovingRotation);
			NodeUpdate(&matrix, pos);

			CVector wind = VScale(V3(0.707f, 0.707f, 0.0f), (Weather_Wind + 0.15f)*0.4f);
			b->m_fMovingRotation += VMag(VAdd(PV(ph->m_vecMoveSpeed), wind))*timeStep;
		}
	}else if(e->m_modelIndex == MI_PREDATOR || e->m_modelIndex == MI_REEFER){
		if (nodes[BOAT_MOVING] != nil) {
			pos = NodeAttach(&matrix, nodes[BOAT_MOVING]);
			MatrixMath_SetRotateZOnly(matrix.f, b->m_fMovingRotation);
			NodeUpdate(&matrix, pos);
			if (*Vehicle_GetWheelsOnlyCheatPtr()) {
				// Use the C helper and retain the original typed SDK result
				RpAtomicRender((RpAtomic*)GetFirstObject(nodes[BOAT_MOVING]));
			}
		}
		b->m_fMovingRotation += 0.02f * timeStep;
	}

	Matrix_Destruct(&matrix);
}

void
Boat_Render(CVehicle *veh)
{
	CVehicleData *v = VEH(veh);

	VehicleModelInfo_SetVehicleColour((VehicleModelInfoC*)ModelRegistry_Get(ENT(veh)->m_modelIndex), v->m_currentColour1, v->m_currentColour2); // rouz edit (ChatGPT)
	v->m_nSetPieceExtendedRangeTime = (*Timer_GetTimeInMilliseconds()) + 3000;
	if (!*Vehicle_GetWheelsOnlyCheatPtr())
		Entity_RenderImpl((CEntity*)veh);
#ifdef NEW_RENDERER
	if(!gbNewRenderer)
#endif
	Boat_RenderWaterOutPolys(veh);	// not separate function in VC
}

void
Boat_RenderWaterOutPolys(CVehicle *veh)
{
	int16 mi = ENT(veh)->m_modelIndex;
	RwMatrix *ltm = (RwMatrix*)MAT(veh)->m_attachment;

	if(mi == MI_SKIMMER)
		return;
	KeepWaterOutIndices[0] = 0;
	KeepWaterOutIndices[1] = 2;
	KeepWaterOutIndices[2] = 1;
	KeepWaterOutIndices[3] = 1;
	KeepWaterOutIndices[4] = 2;
	KeepWaterOutIndices[5] = 3;
	RwIm3DVertexSetRGBA(&KeepWaterOutVertices[0], 255, 255, 255, 255);
	RwIm3DVertexSetRGBA(&KeepWaterOutVertices[1], 255, 255, 255, 255);
	RwIm3DVertexSetRGBA(&KeepWaterOutVertices[2], 255, 255, 255, 255);
	RwIm3DVertexSetRGBA(&KeepWaterOutVertices[3], 255, 255, 255, 255);
	switch (mi) {
	case MI_RIO:
		RwIm3DVertexSetPos(&KeepWaterOutVertices[0], -1.3f, -1.016f, 0.51f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[1],  1.3f, -1.016f, 0.51f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[2], -1.3f, -2.832f, 0.51f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[3],  1.3f, -2.832f, 0.51f);
		break;
	case MI_SQUALO:
		RwIm3DVertexSetPos(&KeepWaterOutVertices[0], -1.222f,  2.004f, 1.409f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[1],  1.222f,  2.004f, 1.409f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[2], -1.24f,  -1.367f, 0.846f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[3],  1.24f,  -1.367f, 0.846f);
		break;
	case MI_SPEEDER:
		RwIm3DVertexSetPos(&KeepWaterOutVertices[0], -1.15f, 3.61f, 1.03f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[1],  1.15f, 3.61f, 1.03f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[2], -1.15f, 0.06f, 1.03f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[3],  1.15f, 0.06f, 1.03f);
		break;
	case MI_REEFER:
		RwIm3DVertexSetPos(&KeepWaterOutVertices[0], -1.9f,   2.83f, 1.0f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[1],  1.9f,   2.83f, 1.0f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[2], -1.66f, -4.48f, 0.83f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[3],  1.66f, -4.48f, 0.83f);
		break;
	case MI_PREDATOR:
		RwIm3DVertexSetPos(&KeepWaterOutVertices[0], -1.45f,   1.9f, 0.96f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[1],  1.45f,   1.9f, 0.96f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[2], -1.45f, -3.75f, 0.96f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[3],  1.45f, -3.75f, 0.96f);
		break;
	case MI_TROPIC:
		RwIm3DVertexSetPos(&KeepWaterOutVertices[0], -1.886f, -2.347f, 0.787f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[1],  1.886f, -2.347f, 0.787f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[2], -1.886f, -4.67f,  0.842f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[3],  1.886f, -4.67f,  0.842f);
		break;
	case MI_COASTG:
		RwIm3DVertexSetPos(&KeepWaterOutVertices[0], -0.663f, 3.565f, 0.382f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[1],  0.663f, 3.565f, 0.382f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[2], -1.087f, 0.83f,  0.381f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[3],  1.087f, 0.83f,  0.381f);
		break;
	case MI_DINGHY:
		RwIm3DVertexSetPos(&KeepWaterOutVertices[0], -0.797f,  1.641f, 0.573f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[1],  0.797f,  1.641f, 0.573f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[2], -0.865f, -1.444f, 0.509f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[3],  0.865f, -1.444f, 0.509f);
		break;
	case MI_MARQUIS:
		RwIm3DVertexSetPos(&KeepWaterOutVertices[0], -1.246f, -1.373f, 0.787f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[1],  1.246f, -1.373f, 0.787f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[2], -1.023f, -5.322f, 0.787f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[3],  1.023f, -5.322f, 0.787f);
		break;
	default:
		return;
	}
	RwIm3DVertexSetU(&KeepWaterOutVertices[0], 0.0f);
	RwIm3DVertexSetV(&KeepWaterOutVertices[0], 0.0f);
	RwIm3DVertexSetU(&KeepWaterOutVertices[1], 1.0f);
	RwIm3DVertexSetV(&KeepWaterOutVertices[1], 0.0f);
	RwIm3DVertexSetU(&KeepWaterOutVertices[2], 0.0f);
	RwIm3DVertexSetV(&KeepWaterOutVertices[2], 1.0f);
	RwIm3DVertexSetU(&KeepWaterOutVertices[3], 1.0f);
	RwIm3DVertexSetV(&KeepWaterOutVertices[3], 1.0f);
#ifdef NEW_RENDERER
	if(!gbNewRenderer)
#endif
	{
		RwRenderStateSet(rwRENDERSTATETEXTURERASTER, gpWaterRaster);
		RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
		RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
		RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDZERO);
		RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
	}
	if (!*Vehicle_GetWheelsOnlyCheatPtr() && RwIm3DTransform(KeepWaterOutVertices, 4, ltm, rwIM3D_VERTEXUV)) {
		RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, KeepWaterOutIndices, 6);
		RwIm3DEnd();
	}
	bool drawAnotherRect = false;
	if(mi == MI_COASTG){
		drawAnotherRect = true;
		RwIm3DVertexSetPos(&KeepWaterOutVertices[0], -1.087f,  0.831f, 0.381f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[1],  1.087f,  0.831f, 0.381f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[2], -1.097f, -2.977f, 0.381f);
		RwIm3DVertexSetPos(&KeepWaterOutVertices[3],  1.097f, -2.977f, 0.381f);
	}
	if(drawAnotherRect){
		RwIm3DVertexSetU(&KeepWaterOutVertices[0], 0.0f);
		RwIm3DVertexSetV(&KeepWaterOutVertices[0], 0.0f);
		RwIm3DVertexSetU(&KeepWaterOutVertices[1], 1.0f);
		RwIm3DVertexSetV(&KeepWaterOutVertices[1], 0.0f);
		RwIm3DVertexSetU(&KeepWaterOutVertices[2], 0.0f);
		RwIm3DVertexSetV(&KeepWaterOutVertices[2], 1.0f);
		RwIm3DVertexSetU(&KeepWaterOutVertices[3], 1.0f);
		RwIm3DVertexSetV(&KeepWaterOutVertices[3], 1.0f);
		if (!*Vehicle_GetWheelsOnlyCheatPtr() && RwIm3DTransform(KeepWaterOutVertices, 4, ltm, rwIM3D_VERTEXUV)) {
			RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, KeepWaterOutIndices, 6);
			RwIm3DEnd();
		}
	}
#ifdef NEW_RENDERER
	if(!gbNewRenderer)
#endif
	{
		RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)TRUE);
		RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
		RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
	}
}

void
Boat_Teleport(CVehicle *veh, const CVector *v)
{
	CMatrix *m = MAT(veh);
	CPhysicalData *ph = PHYS(veh);

	World_Remove((CEntity*)veh);
	m->px = v->x;
	m->py = v->y;
	m->pz = v->z;
	Placeable_SetOrientation(Entity_GetPlaceable((CEntity*)veh), 0.0f, 0.0f, 0.0f);
	ph->m_vecMoveSpeed = ToPV(V3(0.0f, 0.0f, 0.0f));
	ph->m_vecTurnSpeed = ToPV(V3(0.0f, 0.0f, 0.0f));
	World_Add((CEntity*)veh);
}

// unused
bool
Boat_IsSectorAffectedByWake(float sectorX, float sectorY, float fSize, CBoat **apBoats)
{
	uint8 numVerts = 0;
	int32 i;
	int j;

	if ( Boat_apFrameWakeGeneratingBoats[0] == NULL )
		return false;

	for ( i = 0; i < 4; i++ )
	{
		CBoat *pBoat = Boat_apFrameWakeGeneratingBoats[i];
		CBoatData *b;
		if ( !pBoat )
			break;
		b = BOAT(pBoat);

		for ( j = 0; j < b->m_nNumWakePoints; j++ )
		{
			 float fDist = (Boat_WAKE_LIFETIME - b->m_afWakePointLifeTime[j]) * fShapeTime + (float)j * fShapeLength + fSize;

			 if ( General_AbsDiffBelow(b->m_avec2dWakePoints[j].x, sectorX, fDist)
				&& General_AbsDiffBelow(b->m_avec2dWakePoints[i].y, sectorY, fDist) )
			 {
				 apBoats[numVerts] = pBoat;
				 numVerts = 1; // += ?
				 break;
			 }
		}
	}

	return numVerts != 0;
}

// unused
float
Boat_IsVertexAffectedByWake(const CVector *vecVertex, CBoat *pBoat)
{
	CBoatData *b = BOAT(pBoat);
	int i;

	for ( i = 0; i < b->m_nNumWakePoints; i++ )
	{
		float fMaxDist = (Boat_WAKE_LIFETIME - b->m_afWakePointLifeTime[i]) * fShapeTime + (float)i * fShapeLength;

		float dx = b->m_avec2dWakePoints[i].x - vecVertex->x;
		float dy = b->m_avec2dWakePoints[i].y - vecVertex->y;

		float fDist = dx*dx + dy*dy;

		if ( fDist < SQR(fMaxDist) )
			return 1.0f - General_MinFloat(fRangeMult * Sqrt(fDist / SQR(fMaxDist)) + (Boat_WAKE_LIFETIME - b->m_afWakePointLifeTime[i]) * fTimeMult, 1.0f);
	}

	return 0.0f;
}

void
Boat_SetupModelNodes(CVehicle *veh)
{
	// Clear the node array in C before filling it
	Boat_ClearNodes(BOAT(veh));
	ClumpModelInfo_FillFrameArray((RpClump*)ENT(veh)->m_rwObject, (RwFrame**)BOAT(veh)->m_aBoatNodes);
}

void
Boat_FillBoatList(void)
{
	int16 frameId = 0;
	int i;
	int16 j;
	// Select boats from the reflection camera's view when building a reflected wake list
	CVector cameraPosition, cameraForward;
	Camera_GetPosition(&cameraPosition);
	Camera_GetForward(&cameraForward);
#if defined(LIBRW) && defined(EXTENDED_PIPELINES)
	if(CustomPipes_IsRenderingEnvMap() && CustomPipes_GetEnvMapCam()){
		RwCamera *effectCamera = CustomPipes_GetEnvMapCam();
		RwFrame *effectFrame = RwCameraGetFrame(effectCamera);
		if(effectFrame && RwFrameGetMatrix(effectFrame)){
			RwMatrix *effectMatrix = RwFrameGetMatrix(effectFrame);
			cameraPosition = V3(effectMatrix->pos.x, effectMatrix->pos.y, effectMatrix->pos.z);
			cameraForward = V3(effectMatrix->at.x, effectMatrix->at.y, effectMatrix->at.z);
			VectorMath_Normalise(&cameraForward);
		}
	}
#endif
	Boat_apFrameWakeGeneratingBoats[0] = nil;
	Boat_apFrameWakeGeneratingBoats[1] = nil;
	Boat_apFrameWakeGeneratingBoats[2] = nil;
	Boat_apFrameWakeGeneratingBoats[3] = nil;
	float camPosX = cameraPosition.x, camPosY = cameraPosition.y;
	float camFwdX = cameraForward.x, camFwdY = cameraForward.y;
	float camDist = Sqrt(camFwdX*camFwdX + camFwdY*camFwdY);
	if(camDist > 0.0f){
		camFwdX /= camDist;
		camFwdY /= camDist;
	}
	// Access raw storage through the C store or pool API
	for (i = CPool_GetSize(Pools_GetVehiclePool()) - 1; i >= 0; i--) {
		// Access raw storage through the C store or pool API
		CBoat *boat = (CBoat *)(((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i)));
		if (boat && VEH(boat)->m_vehType == VEHICLE_TYPE_BOAT) {
			if (BOAT(boat)->m_nNumWakePoints != 0) {
				float camToBoatX = MAT(boat)->px - camPosX;
				float camToBoatY = MAT(boat)->py - camPosY;

				// Delegate the view range test to the C implementation
				float distSq;
				if(!Boat_WakeInViewRange(camToBoatX, camToBoatY, camFwdX, camFwdY, &distSq))
					continue;
				if (frameId >= ARRAY_SIZE(Boat_apFrameWakeGeneratingBoats)) {
					float slotDistSq[ARRAY_SIZE(Boat_apFrameWakeGeneratingBoats)];
					for (j = 0; j < ARRAY_SIZE(Boat_apFrameWakeGeneratingBoats); j++){
						float dx = MAT(Boat_apFrameWakeGeneratingBoats[j])->px - camPosX;
						float dy = MAT(Boat_apFrameWakeGeneratingBoats[j])->py - camPosY;
						slotDistSq[j] = dx*dx + dy*dy;
					}

					// Delegate the choice of the boat to replace to the C implementation
					int slot = Boat_PickWakeSlotToReplace(slotDistSq, ARRAY_SIZE(Boat_apFrameWakeGeneratingBoats), distSq, ENT(boat)->m_status == STATUS_PLAYER);
					if (slot != -1)
						Boat_apFrameWakeGeneratingBoats[slot] = boat;
				} else {
					Boat_apFrameWakeGeneratingBoats[frameId++] = boat;
				}
			}
		}
	}
}

void
Boat_DoDriveByShootings(CVehicle *veh)
{
	CAnimBlendAssociation *anim = nil;
	CPed *driver = VEH(veh)->pDriver;
	void *clump = ENT(driver)->m_rwObject;
	CPad *pad = Pad_GetPad(0);
	CPlayerInfo* playerInfo = PlayerPed_GetPlayerInfoForThisPlayerPed((CPlayerPed*)driver);
	if (playerInfo && !playerInfo->m_bDriveByAllowed)
		return;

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

	if(lookingLeft || lookingRight){
		if(lookingLeft){
			anim = RpAnimBlendClumpGetAssociation(clump, ANIM_STD_CAR_DRIVEBY_RIGHT);
			if(anim)
				anim->blendDelta = -1000.0f;
			anim = RpAnimBlendClumpGetAssociation(clump, ANIM_STD_CAR_DRIVEBY_LEFT);
			if(anim == nil || anim->blendDelta < 0.0f)
				// Use the complete C animation manager at the original call boundary
				anim = AnimManager_AddAnimation(clump, ASSOCGRP_STD, ANIM_STD_CAR_DRIVEBY_LEFT);
		}else if(VEH(PED(driver)->m_pMyVehicle)->pPassengers[0] == nil || Camera_GetActiveCamMode() == CAMERA_MODE_1STPERSON){
			anim = RpAnimBlendClumpGetAssociation(clump, ANIM_STD_CAR_DRIVEBY_LEFT);
			if(anim)
				anim->blendDelta = -1000.0f;
			anim = RpAnimBlendClumpGetAssociation(clump, ANIM_STD_CAR_DRIVEBY_RIGHT);
			if(anim == nil || anim->blendDelta < 0.0f)
				// Use the complete C animation manager at the original call boundary
				anim = AnimManager_AddAnimation(clump, ASSOCGRP_STD, ANIM_STD_CAR_DRIVEBY_RIGHT);
		}

		// Use the complete C association at the original native operation boundary
		if (!anim || !AnimAssociation_IsRunning(anim)) {
			if (Pad_GetCarGunFired(pad) && (*Timer_GetTimeInMilliseconds()) > weapon->m_nTimer) {
				Weapon_FireFromCar(weapon, (CEntity*)veh, lookingLeft, true);
				weapon->m_nTimer = (*Timer_GetTimeInMilliseconds()) + 70;
			}
		}
	}else{
		Weapon_Reload(weapon, WeaponInfo_GetWeaponInfo(weapon->m_eWeaponType)->m_nAmountofAmmunition);
		anim = RpAnimBlendClumpGetAssociation(clump, ANIM_STD_CAR_DRIVEBY_LEFT);
		if(anim)
			anim->blendDelta = -1000.0f;
		anim = RpAnimBlendClumpGetAssociation(clump, ANIM_STD_CAR_DRIVEBY_RIGHT);
		if(anim)
			anim->blendDelta = -1000.0f;
	}
}

#ifdef COMPATIBLE_SAVES
void
Boat_Save(CVehicle *veh, uint8 **buf)
{
	Vehicle_SaveImpl(veh, buf);
	// Transfer save data through the C buffer API with explicit sizes
	ZeroSaveBuf(buf, 1216 - 672);
}

void
Boat_Load(CVehicle *veh, uint8 **buf)
{
	Vehicle_LoadImpl(veh, buf);
	// Transfer save data through the C buffer API with explicit sizes
	SkipSaveBuf(buf, 1216 - 672);
}
#endif
//- rouz edit (Claude)
