//+ rouz edit (Claude)
// The police, script and Catalina helicopters, in C
#include "common.h"
#include "main.h"

#include "General.h"
#include "Darkel.h"
#include "Stats.h"
#include "ModelIndices.h"
#include "Streaming.h"
#include "Camera.h"
#include "VisibilityPlugins.h"
#include "ZoneCull.h"
#include "Particle.h"
#include "Shadows.h"
#include "Coronas.h"
#include "Explosion.h"
#include "WindModifiers.h"
#include "WindModifiers_backend.h"
#include "Timecycle.h"
#include "TempColModels.h"
#include "World.h"
#include "Population.h"
#include "PlayerPed.h"
#include "PlayerInfo.h"
#include "CopPed.h"
#include "Wanted.h"
#include "DMAudio.h"
#include "Object.h"
#include "ObjectLayout.h"
#include "HandlingMgr.h"
#include "Ropes.h"
#include "Heli.h"
#include "HeliLayout.h"
#include "HeliLogic.h"
#include "Pools.h" // rouz edit (ChatGPT)
#include "Replay.h"
#include "ReplayState.h"
#include "CollisionTests.h"
#include "AnimManager.h"
#include "Game.h"
#include "VehicleLogic.h"
#include "VehicleModelInfo.h"
#include "ClumpModelInfo.h"
#include "BaseModelInfo.h"
#include "ModelRegistry.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "Physical.h"
#include "Timer.h"
#include "VectorMath.h"
#include "MatrixMath.h"
#include "HeliStatus.h"

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define HELI(e) (&((CHeliStruct*)ENTCHK(e, ENTCHK_HELI))->heli) // rouz edit (Claude)
#define COP(e) ((CCopPedData*)((CPedStruct*)ENTCHK(e, ENTCHK_COP) + 1)) // rouz edit (Claude)
#define OBJ(e) (&((CObjectStruct*)ENTCHK(e, ENTCHK_OBJ))->object) // rouz edit (Claude)

CHeli *Heli_pHelis[NUM_HELIS];
int16 Heli_NumRandomHelis;
uint32 Heli_TestForNewRandomHelisTimer;
bool Heli_CatalinaHeliOn;
bool Heli_CatalinaHasBeenShotDown;
bool Heli_ScriptHeliOn;

// The entity's matrix times a vector, as CMatrix * CVector
static CVector
MatTimes(void *e, float x, float y, float z)
{
	CVector v = { x, y, z };
	return VectorMath_MatrixTimesVector((const float (*)[4])MAT(e)->f, v);
}

static CVector
PlayerCoors(void)
{
	CVector v;
	PlayerInfo_GetPlayerCoors(&v);
	return v;
}

static CVector
SwatPosition(int n)
{
	CVector v;
	Heli_FindSwatPositionRelativeToHeli(n, &v.x, &v.y, &v.z);
	return v;
}

static RopesVector
RopeVec(CVector v)
{
	RopesVector r = { v.x, v.y, v.z };
	return r;
}

// Destroys a helicopter and gives its slot back to the vehicle pool
static void
DeleteHeli(CHeli *heli)
{
	World_Remove((CEntity*)heli);
	Entity_DestructEntity((CEntity*)heli);
	CPool_Delete(Pools_GetVehiclePool(), heli);
}

void
Heli_Init(CVehicle *veh, int32 id)
{
	int i;
	VehicleModelInfoC *mi = (VehicleModelInfoC*)ModelRegistry_Get(id); // rouz edit (ChatGPT)
	CPhysicalData *ph = PHYS(veh);
	CHeliData *h = HELI(veh);

	VEH(veh)->m_vehType = VEHICLE_TYPE_HELI;
	VEH(veh)->pHandling = &mod_HandlingManager.HandlingData[(tVehicleType)mi->m_handlingId];
	Entity_SetModelIndex((CEntity*)veh, id);
	h->m_heliStatus = HELI_STATUS_HOVER;
	h->m_pathState = 0;

	ph->m_fMass = 100000000.0f;
	ph->m_fTurnMass = 100000000.0f;
	ph->m_fAirResistance = 0.9994f;
	ph->m_fElasticity = 0.05f;

	h->m_nHeliId = 0;
	h->m_fRotorRotation = 0.0f;
	h->m_nBulletDamage = 0;
	h->m_fAngularSpeed = 0.0f;
	h->m_fRotation = 0.0f;

	h->m_numSwat = 4;

	h->m_nSearchLightTimer = (*Timer_GetTimeInMilliseconds());
	for(i = 0; i < 6; i++){
		h->m_aSearchLightHistoryX[i] = 0.0f;
		h->m_aSearchLightHistoryY[i] = 0.0f;
	}

	for(i = 0; i < 8; i++)
		h->m_fHeliDustZ[i] = -50.0f;

	h->m_nPoliceShoutTimer = (*Timer_GetTimeInMilliseconds());
	ENT(veh)->m_status = STATUS_HELI;
	h->m_bTestRight = true;
	h->m_fTargetOffset = 0.0f;
	h->m_fSearchLightX = h->m_fSearchLightY = 0.0f;

	h->m_aSwatState[0] = h->m_aSwatState[1] = h->m_aSwatState[2] = h->m_aSwatState[3] = 0;

	// BUG: not in game but gets initialized to CDCDCDCD in debug
	h->m_nLastShotTime = 0;
}

void
Heli_SetModelIndex(CVehicle *veh, uint32 id)
{
	Vehicle_SetModelIndexImpl(veh, id);

	// Clear the node array in C before filling it
	Heli_ClearNodes(HELI(veh));
	ClumpModelInfo_FillFrameArray((RpClump*)ENT(veh)->m_rwObject, (RwFrame**)HELI(veh)->m_aHeliNodes);
}

static float CatalinaTargetX[7] = { -478.0, -677.0, -907.0, -1095.0, -1152.0, -1161.0, -1161.0 };
static float CatalinaTargetY[7] = { 227.0, 206.0, 210.0, 242.0, 278.0, 341.0, 341.0 };
static float CatalinaTargetZ[7] = { 77.0, 66.0, 60.0, 53.0, 51.0, 46.0, 30.0 };
static float DamPathX[6] = { -1191.0, -1176.0, -1128.0, -1072.0, -1007.0, -971.0 };
static float DamPathY[6] = { 350.0, 388.0, 429.0, 447.0, 449.0, 416.0 };
static float DamPathZ[6] = { 42.0, 37.0, 28.0, 28.0, 31.0, 33.0 };
static float ShortPathX[4] = { -974.0, -1036.0, -1112.0, -1173.0 };
static float ShortPathY[4] = { 340.0, 312.0, 317.0, 294.0 };
static float ShortPathZ[4] = { 41.0, 38.0, 32.0, 39.0 };
static float LongPathX[7] = { -934.0, -905.0, -906.0, -1063.0, -1204.0, -1233.0, -1207.0 };
static float LongPathY[7] = { 371.0, 362.0, 488.0, 548.0, 451.0, 346.0, 308.0 };
static float LongPathZ[7] = { 57.0, 90.0, 105.0, 100.0, 81.0, 79.0, 70.0 };

static int PathPoint;

// Distance between the target and the helicopter
static float
DistTo(CMatrix *m, const CVector *target)
{
	float dx = target->x - m->px, dy = target->y - m->py, dz = target->z - m->pz;
	return Sqrt(dx*dx + dy*dy + dz*dz);
}

// Whether a sphere around a point beside the helicopter touches a building
static bool
SphereHits(CVehicle *veh, float x, float y, float z)
{
	CVector c = { x, y, z };
	return World_TestSphereAgainstWorld(c, 2.0f, (CEntity*)veh, true, false, false, false, false, false) != nil;
}

void
Heli_ProcessControl(CVehicle *veh)
{
	CHeliData *h = HELI(veh);
	CPhysicalData *ph = PHYS(veh);
	CMatrix *m = MAT(veh);
	int i;

	if(gbModelViewer)
		return;

	WindModifiers_RegisterOne(WindModifiers_BackendVector(&m->px), 1);

	// Find target
	CVector target = { 0.0f, 0.0f, 0.0f };
	float vTargetDistX, vTargetDistY;
	if(h->m_heliType == HELI_TYPE_CATALINA && h->m_heliStatus != HELI_STATUS_SHOT_DOWN){
		switch(h->m_pathState){
		case 0:
		case 1:
		case 2:
		case 3:
		case 4:
		case 5:
			target.x = CatalinaTargetX[h->m_pathState];
			target.y = CatalinaTargetY[h->m_pathState];
			target.z = CatalinaTargetZ[h->m_pathState];
			if(DistTo(m, &target) < 9.0f)
				h->m_pathState++;
			break;
		case 6:
			target.x = CatalinaTargetX[h->m_pathState];
			target.y = CatalinaTargetY[h->m_pathState];
			target.z = CatalinaTargetZ[h->m_pathState];
			if(m->pz > 31.55f)
				break;
			h->m_pathState = 7;
			m->pz = 31.55f;
			ph->m_vecMoveSpeed.x = 0.0f;
			ph->m_vecMoveSpeed.y = 0.0f;
			ph->m_vecMoveSpeed.z = 0.0f;
			break;
		case 7:
			m->pz = 31.55f;
			target.x = m->px;
			target.y = m->py;
			target.z = m->pz;
			break;


		// Take off
		case 8:
			target.x = m->px;
			target.y = m->py;
			target.z = 74.0f;
			if(m->pz < 40.0f)
				break;
			PathPoint = 2;
			h->m_pathState = 9;
			break;
		// Circle around dam
		case 9:
			target.x = DamPathX[PathPoint];
			target.y = DamPathY[PathPoint];
			target.z = DamPathZ[PathPoint];
			if(DistTo(m, &target) < 9.0f){
				PathPoint++;
				if(PathPoint >= 6){
					h->m_pathState = 10;
					PathPoint = 0;
				}
			}
			break;
		case 10:
			target.x = ShortPathX[PathPoint];
			target.y = ShortPathY[PathPoint];
			target.z = ShortPathZ[PathPoint];
			if(DistTo(m, &target) < 9.0f){
				PathPoint++;
				if(PathPoint >= 3){
					h->m_pathState = 9;
					PathPoint = 1;
				}
			}
			break;
		// how do we get here?
		case 11:
			target.x = LongPathX[PathPoint];
			target.y = LongPathY[PathPoint];
			target.z = LongPathZ[PathPoint];
			if(DistTo(m, &target) < 9.0f){
				PathPoint++;
				if(PathPoint >= 7){
					h->m_pathState = 9;
					PathPoint = 0;
				}
			}
			break;


		// Fly away
		case 12:
			target.x = m->px;
			target.y = m->py;
			target.z = 200.0f;
			break;
		}

		vTargetDistX = target.x - m->px;
		vTargetDistY = target.y - m->py;
		h->m_fTargetZ = target.z;
		if(h->m_pathState == 6){
			m->px = m->px*0.99f + target.x*0.01f;
			m->py = m->py*0.99f + target.y*0.01f;
		}
	}else{
		CVector player = PlayerCoors();
		vTargetDistX = player.x - m->px;
		vTargetDistY = player.y - m->py;
		h->m_fTargetZ = player.z;

		// Heli flies away to (0, 0)
		if(h->m_heliStatus == HELI_STATUS_FLY_AWAY && m->pz > 20.0f){
			vTargetDistX = 0.0f - m->px;
			vTargetDistY = 0.0f - m->py;
		}

		// Delegate the height the helicopter flies to to the C implementation
		float groundZ = World_FindGroundZFor3DCoord(m->px, m->py, 1000.0f, nil);
		h->m_fTargetZ = Heli_TargetZ(h->m_heliStatus, groundZ, h->m_fTargetZ, h->m_fTargetOffset);

		// Move up if too low
		if(m->pz - 2.0f < groundZ && h->m_heliStatus != HELI_STATUS_SHOT_DOWN)
			ph->m_vecMoveSpeed.z += (*Timer_GetTimeStep())*0.01f;
		// Delegate the limit to the C implementation
		ph->m_vecMoveSpeed.z = VehicleLogic_ClampValue(ph->m_vecMoveSpeed.z, -0.3f, 0.3f);
	}

	float fTargetDist = Sqrt(vTargetDistX*vTargetDistX + vTargetDistY*vTargetDistY);

	switch(h->m_heliStatus){
	case HELI_STATUS_HOVER:
	case HELI_STATUS_HOVER2:{
		// Delegate the distance that makes the helicopter chase to the C implementation
		float targetHeight = Heli_HoverTargetHeight(h->m_heliType == HELI_TYPE_CATALINA, h->m_nHeliId);
		if(fTargetDist > targetHeight)
			h->m_heliStatus = HELI_STATUS_CHASE_PLAYER;
		}
		if(h->m_numSwat)
			Heli_SendDownSwat(veh);
		break;
	case HELI_STATUS_CHASE_PLAYER:{
		// Delegate the distance that makes the helicopter hover to the C implementation
		float targetHeight = Heli_ChaseTargetHeight(h->m_heliType == HELI_TYPE_CATALINA, h->m_nHeliId);
		CVector player = PlayerCoors();
		if(fTargetDist < 1.0f ||
		   fTargetDist < targetHeight && World_GetIsLineOfSightClearP((CVector*)&m->px, &player, true, false, false, false, false, false, false))
			h->m_heliStatus = HELI_STATUS_HOVER;
		}
		break;
	}

	// Find xy speed
	// Delegate the speed on the ground to the C implementation
	float speed = Heli_ChaseSpeed(fTargetDist, h->m_heliStatus);

	if(fTargetDist != 0.0f){
		vTargetDistX /= fTargetDist;
		vTargetDistY /= fTargetDist;
	}else
		vTargetDistX = 1.0f;
	float targetSpeedX = vTargetDistX * speed;
	float targetSpeedY = vTargetDistY * speed;

	if(h->m_heliStatus == HELI_STATUS_HOVER2 || h->m_heliStatus == HELI_STATUS_SHOT_DOWN){
		bool force = !!(((*Timer_GetFrameCounter()) + ENT(veh)->m_randomSeed) & 8);
		if(h->m_bTestRight){
			if(force || !SphereHits(veh, m->px + 4.0f*m->rx, m->py + 4.0f*m->ry, m->pz + 4.0f*m->rz)){
				if(h->m_heliStatus == HELI_STATUS_SHOT_DOWN){
					h->m_fTargetOffset -= (*Timer_GetTimeStep())*0.05f;
					targetSpeedX -= -vTargetDistX*0.15f;
					targetSpeedY -= vTargetDistY*0.15f;
				}else{
					targetSpeedX -= -vTargetDistX*0.05f;
					targetSpeedY -= vTargetDistY*0.05f;
				}
			}else{
				h->m_bTestRight = false;
				if(h->m_heliStatus == HELI_STATUS_HOVER2)
					h->m_fTargetOffset += 5.0f;
				else
					h->m_fTargetOffset -= 5.0f;
			}
		}else{
			if(force || !SphereHits(veh, m->px - 4.0f*m->rx, m->py - 4.0f*m->ry, m->pz - 4.0f*m->rz)){
				if(h->m_heliStatus == HELI_STATUS_SHOT_DOWN){
					h->m_fTargetOffset -= (*Timer_GetTimeStep())*0.05f;
					targetSpeedX += -vTargetDistX*0.15f;
					targetSpeedY += vTargetDistY*0.15f;
				}else{
					targetSpeedX += -vTargetDistX*0.05f;
					targetSpeedY += vTargetDistY*0.05f;
				}
			}else{
				h->m_bTestRight = true;
				if(h->m_heliStatus == HELI_STATUS_HOVER2)
					h->m_fTargetOffset += 5.0f;
				else
					h->m_fTargetOffset -= 5.0f;
			}
		}

		if(h->m_fTargetOffset > 30.0f)
			h->m_fTargetOffset = 30.0f;

		if(h->m_heliStatus == HELI_STATUS_SHOT_DOWN && force){
			if(SphereHits(veh, m->px + 1.5f*m->fx, m->py + 1.5f*m->fy, m->pz + 1.5f*m->fz) ||
			   SphereHits(veh, m->px - 1.5f*m->fx, m->py - 1.5f*m->fy, m->pz - 1.5f*m->fz))
				h->m_nExplosionTimer = Timer_GetPreviousTimeInMilliseconds();
		}
	}else
		if(h->m_fTargetOffset >= 2.0f)
			h->m_fTargetOffset -= 2.0f;

	// Delegate the update of the speed on the ground to the C implementation
	Heli_UpdateGroundSpeed(targetSpeedX, targetSpeedY, &ph->m_vecMoveSpeed.x, &ph->m_vecMoveSpeed.y, (*Timer_GetTimeStep()));
	m->px += ph->m_vecMoveSpeed.x*(*Timer_GetTimeStep());
	m->py += ph->m_vecMoveSpeed.y*(*Timer_GetTimeStep());

	// Find z target
	if(h->m_heliStatus == HELI_STATUS_FLY_AWAY)
		h->m_fTargetZ = 1000.0f;
	if(((*Timer_GetTimeInMilliseconds()) + 800*h->m_nHeliId) & 0x800)
		h->m_fTargetZ += 2.0f;
	h->m_fTargetZ += h->m_nHeliId*5.0f;

	// Find z speed
	// Delegate the update of the vertical speed to the C implementation
	ph->m_vecMoveSpeed.z = Heli_UpdateVerticalSpeed(h->m_fTargetZ, m->pz, ph->m_vecMoveSpeed.z, (*Timer_GetTimeStep()), h->m_heliStatus);
	m->pz += ph->m_vecMoveSpeed.z*(*Timer_GetTimeStep());

	// Find angular speed
	// Delegate the update of the angular speed and of the rotation to the C implementation
	Heli_UpdateRotation(&h->m_fAngularSpeed, &h->m_fRotation, fTargetDist, vTargetDistX, vTargetDistY, (*Timer_GetTimeStep()));

	// Set matrix
	CVector up = { 3.0f*ph->m_vecMoveSpeed.x, 3.0f*ph->m_vecMoveSpeed.y, 1.0f };
	VectorMath_Normalise(&up);
	// Delegate the direction of the search to the C implementation
	float searchXY[2];
	Heli_SearchDirection(h->m_fRotation, searchXY);
	CVector fwd = { searchXY[0], searchXY[1], 0.0f };	// not really forward
	CVector right = VectorMath_Cross(up, fwd);
	fwd = VectorMath_Cross(up, right);
	m->rx = right.x; m->ry = right.y; m->rz = right.z;
	m->fx = fwd.x; m->fy = fwd.y; m->fz = fwd.z;
	m->ux = up.x; m->uy = up.y; m->uz = up.z;

	// Search light and shooting
	if(h->m_heliStatus == HELI_STATUS_FLY_AWAY || h->m_heliType == HELI_TYPE_CATALINA || CullZones_PlayerNoRain())
		h->m_fSearchLightIntensity = 0.0f;
	else {
		CVector player = PlayerCoors();
		// Update search light history once every 1000ms
		int timeDiff = (*Timer_GetTimeInMilliseconds()) - h->m_nSearchLightTimer;
		while (timeDiff > 1000) {
			CVector playerSpeed;
			PlayerInfo_GetPlayerSpeed(&playerSpeed);
			// Delegate the history of the search light to the C implementation
			Heli_PushSearchLight(h->m_aSearchLightHistoryX, h->m_aSearchLightHistoryY,
				player.x + playerSpeed.x * 50.0f * (h->m_nHeliId + 2),
				player.y + playerSpeed.y * 50.0f * (h->m_nHeliId + 2));

			timeDiff -= 1000;
			h->m_nSearchLightTimer += 1000;
		}
		assert(timeDiff <= 1000);
		float f1 = timeDiff / 1000.0f;
		float f2 = 1.0f - f1;
		h->m_fSearchLightX = h->m_aSearchLightHistoryX[h->m_nHeliId + 2] * f2 + h->m_aSearchLightHistoryX[h->m_nHeliId + 2 - 1] * f1;
		h->m_fSearchLightY = h->m_aSearchLightHistoryY[h->m_nHeliId + 2] * f2 + h->m_aSearchLightHistoryY[h->m_nHeliId + 2 - 1] * f1;

		// Delegate the intensity of the search light to the C implementation
		float slx = h->m_fSearchLightX - m->px, sly = h->m_fSearchLightY - m->py;
		float searchLightDist = Sqrt(slx*slx + sly*sly);
		h->m_fSearchLightIntensity = Heli_SearchLightIntensity(searchLightDist);

		if (h->m_fSearchLightIntensity < 0.9f || sq(player.x - h->m_fSearchLightX) + sq(player.y - h->m_fSearchLightY) > sq(7.0f))
			h->m_nShootTimer = (*Timer_GetTimeInMilliseconds());
		else if ((*Timer_GetTimeInMilliseconds()) > h->m_nPoliceShoutTimer) {
			DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_PED_HELI_PLAYER_FOUND, 0.0f);
			h->m_nPoliceShoutTimer = (*Timer_GetTimeInMilliseconds()) + 4500 + (General_GetRandomNumber() & 0xFFF);
		}
#ifdef FIX_BUGS
		if (!Replay_IsPlayingBack()) // rouz edit (ChatGPT)
#endif
		{
			// Shoot
			CWanted *wanted = PlayerPed_GetWanted(FindPlayerPed());
			// Delegate the time to wait before shooting to the C implementation
			int shootTimeout = Heli_ShootTimeout(h->m_heliType == HELI_TYPE_RANDOM, h->m_heliType == HELI_TYPE_RANDOM ? Wanted_GetWantedLevel(wanted) : 0, h->m_heliType == HELI_TYPE_RANDOM && CullZones_NoPolice());

			if (Wanted_IsIgnored(wanted))
				h->m_nShootTimer = (*Timer_GetTimeInMilliseconds());
			else {
				// Check if line of sight is clear
				if ((*Timer_GetTimeInMilliseconds()) > h->m_nShootTimer + shootTimeout &&
					Timer_GetPreviousTimeInMilliseconds() <= h->m_nShootTimer + shootTimeout) {
					if (World_GetIsLineOfSightClearP((CVector*)&m->px, &player, true, false, false, false, false, false, false)) {
						if (h->m_heliStatus == HELI_STATUS_HOVER2)
							h->m_heliStatus = HELI_STATUS_HOVER;
					}
					else {
						h->m_nShootTimer = (*Timer_GetTimeInMilliseconds());
						if (h->m_heliStatus == HELI_STATUS_HOVER)
							h->m_heliStatus = HELI_STATUS_HOVER2;
					}
				}

				// Shoot!
				if ((*Timer_GetTimeInMilliseconds()) > h->m_nShootTimer + shootTimeout &&
					(*Timer_GetTimeInMilliseconds()) > h->m_nLastShotTime + 200) {
					CVector shotTarget = player;
					// some inaccuracy
					shotTarget.x += ((General_GetRandomNumber() & 0xFF) - 128) / 50.0f;
					shotTarget.y += ((General_GetRandomNumber() & 0xFF) - 128) / 50.0f;
					CVector direction = { player.x - m->px, player.y - m->py, player.z - m->pz };
					VectorMath_Normalise(&direction);
					shotTarget.x += 3.0f * direction.x;
					shotTarget.y += 3.0f * direction.y;
					shotTarget.z += 3.0f * direction.z;
					CVector shotSource = { m->px, m->py, m->pz };
					shotSource.x += 3.0f * direction.x;
					shotSource.y += 3.0f * direction.y;
					shotSource.z += 3.0f * direction.z;
					FireOneInstantHitRound(&shotSource, &shotTarget, 20);
					DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);
					h->m_nLastShotTime = (*Timer_GetTimeInMilliseconds());
				}
			}
		}
	}

	// Process ropes
	for(i = 0; i < 4; i++){
		if(h->m_aSwatState[i] == 0)
			continue;

		h->m_aSwatState[i]--;
		// Enter the C rope algorithm with the original owner expressions
		CVector swatPos = SwatPosition(i);
		Ropes_RegisterRope((uintptr)veh + i, RopeVec(MatTimes(veh, swatPos.x, swatPos.y, swatPos.z)), false);
		if(h->m_aSwatState[i] == 0){
			CVector rel = { 0.05f*swatPos.x, 0.05f*swatPos.y, 0.05f*swatPos.z };
			CVector speed = VectorMath_MatrixTimesVector3x3((const float (*)[4])m->f, rel);
			speed.z = 0.0f;
			// Enter the C rope algorithm with the original owner expressions
			Ropes_SetSpeedOfTopNode((uintptr)veh + i, RopeVec(speed));
		}
	}

	Physical_RemoveAndAddImpl((CEntity*)veh);
	ENT(veh)->bIsInSafePosition = true;
	Matrix_UpdateRW(m);
	Entity_UpdateRwFrame((CEntity*)veh);
}

void
Heli_PreRender(CVehicle *veh)
{
	CVector player = PlayerCoors();
	float radius = (MAT(veh)->pz - player.z - 10.0f - 1.0f) * 0.3f + 10.0f;
	// Delegate the strength of the dust to the C implementation
	Vehicle_HeliDustGenerate((CEntity*)veh, radius, player.z, Heli_DustStrength((*Timer_GetTimeStep())));
	Shadows_StoreShadowForVehicle(veh, VEH_SHD_TYPE_HELI);
}

// Spins a rotor frame around one of its axes, keeping its position
static void
SpinRotor(RwFrame *frame, float angle, bool aroundZ)
{
	CMatrix mat;
	mat.m_attachment = nil;
	mat.m_hasRwMatrix = false;
	Matrix_Attach(&mat, RwFrameGetMatrix(frame), false);
	float px = mat.px, py = mat.py, pz = mat.pz;
	if(aroundZ)
		MatrixMath_SetRotateZOnly(mat.f, angle);
	else
		MatrixMath_SetRotateXOnly(mat.f, angle);
	mat.px = 0.0f;
	mat.py = 0.0f;
	mat.pz = 0.0f;
	mat.px += px;
	mat.py += py;
	mat.pz += pz;
	Matrix_UpdateRW(&mat);
	Matrix_Destruct(&mat);
}

void
Heli_Render(CVehicle *veh)
{
	CHeliData *h = HELI(veh);

	SpinRotor((RwFrame*)h->m_aHeliNodes[HELI_TOPROTOR], h->m_fRotorRotation, true);

	// Delegate the rotation of the rotor to the C implementation
	h->m_fRotorRotation = Heli_NextRotorRotation(h->m_fRotorRotation);

	SpinRotor((RwFrame*)h->m_aHeliNodes[HELI_BACKROTOR], h->m_fRotorRotation, false);

	Entity_RenderImpl((CEntity*)veh);
}

void
Heli_PreRenderAlways(CVehicle *veh)
{
	CHeliData *h = HELI(veh);
	uintptr id = (uintptr)veh;
	CVector shadowPos = { h->m_fSearchLightX, h->m_fSearchLightY, MAT(veh)->pz };
	if(h->m_fSearchLightIntensity > 0.0f){
		Shadows_StoreShadowToBeRenderedTex(SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &shadowPos,
			6.0f, 0.0f, 0.0f, -6.0f,
			80*h->m_fSearchLightIntensity, 80*h->m_fSearchLightIntensity, 80*h->m_fSearchLightIntensity, 80*h->m_fSearchLightIntensity,
			50.0f, true, 1.0f, nil, false);

		CVector front = MatTimes(veh, 0.0f, 7.0f, 0.0f);
		CVector player = PlayerCoors();
		CVector toPlayer = { player.x - front.x, player.y - front.y, player.z - front.z };
		VectorMath_Normalise(&toPlayer);
		float intensity = h->m_fSearchLightIntensity*sq(TimeCycle_GetSpriteBrightness());
		CVector camFwd;
		Camera_GetForward(&camFwd);
		if(toPlayer.x*camFwd.x + toPlayer.y*camFwd.y + toPlayer.z*camFwd.z < -0.8f)
			Coronas_RegisterCoronaType(id, 255*intensity, 255*intensity, 255*intensity, 255,
				&front, 10.0f, 60.0f, CORONA_TYPE_STAR,
				CORONA_FLARE_HEADLIGHTS, CORONA_REFLECTION_OFF, CORONA_LOSCHECK_OFF, CORONA_STREAK_OFF, 0.0f);
		else
			Coronas_RegisterCoronaType(id, 200*intensity, 200*intensity, 200*intensity, 255,
				&front, 8.0f, 60.0f, CORONA_TYPE_STAR,
				CORONA_FLARE_HEADLIGHTS, CORONA_REFLECTION_OFF, CORONA_LOSCHECK_OFF, CORONA_STREAK_OFF, 0.0f);
	}

	CVector back = MatTimes(veh, 0.0f, -9.0f, 0.0f);
	if((*Timer_GetTimeInMilliseconds()) & 0x100)
		Coronas_RegisterCoronaType(id + 2, 255, 0, 0, 255,
			&back, 1.0f, 60.0f, CORONA_TYPE_STAR,
			CORONA_FLARE_NONE, CORONA_REFLECTION_OFF, CORONA_LOSCHECK_OFF, CORONA_STREAK_OFF, 0.0f);
	else
		Coronas_RegisterCoronaType(id + 2, 0, 0, 0, 255,
			&back, 1.0f, 60.0f, CORONA_TYPE_STAR,
			CORONA_FLARE_NONE, CORONA_REFLECTION_OFF, CORONA_LOSCHECK_OFF, CORONA_STREAK_OFF, 0.0f);
}

static RwObject*
GetHeliAtomicObjectCB(RwObject *object, void *data)
{
	RpAtomic *atomic = (RpAtomic*)object;
	assert(RwObjectGetType(object) == rpATOMIC);
	if(RpAtomicGetFlags(atomic) & rpATOMICRENDER)
		*(RpAtomic**)data = atomic;
	return object;
}

CObject*
Heli_SpawnFlyingComponent(CVehicle *veh, int32 component)
{
	RpAtomic *atomic;
	RwFrame *frame;
	RwMatrix *matrix;
	CObject *obj;
	RwFrame *node = (RwFrame*)HELI(veh)->m_aHeliNodes[component];

	if(node == nil)
		return nil;

	atomic = nil;
	RwFrameForAllObjects(node, GetHeliAtomicObjectCB, &atomic);
	if(atomic == nil)
		return nil;

	// Allocate the flying component object without invoking C++ new.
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

	CEntityData *oe = ENT(obj);
	CPhysicalData *op = PHYS(obj);
	CObjectState *os = OBJ(obj);
	CPhysicalData *ph = PHYS(veh);

	Entity_SetModelIndexNoCreate((CEntity*)obj, MI_CAR_WHEEL);
	// object needs base model
	Object_RefModelInfo((CEntity*)obj, ENT(veh)->m_modelIndex);

	// create new atomic
	matrix = RwFrameGetLTM(node);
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
	if(component == HELI_TOPROTOR)
		os->m_nEndOfLifeTime = (*Timer_GetTimeInMilliseconds()) + 1000;
	else
		os->m_nEndOfLifeTime = (*Timer_GetTimeInMilliseconds()) + 3000;

	op->m_vecMoveSpeed = ph->m_vecMoveSpeed;
	if(op->m_vecMoveSpeed.z > 0.0f)
		op->m_vecMoveSpeed.z = 0.3f;
	else
		op->m_vecMoveSpeed.z = 0.0f;

	op->m_vecTurnSpeed.x = ph->m_vecTurnSpeed.x*2.0f;
	op->m_vecTurnSpeed.y = ph->m_vecTurnSpeed.y*2.0f;
	op->m_vecTurnSpeed.z = ph->m_vecTurnSpeed.z*2.0f;

	if(component == HELI_BACKROTOR)
		op->m_vecTurnSpeed.x = 0.5f;
	else if(component == HELI_TOPROTOR || component == HELI_TOPKNOT)
		op->m_vecTurnSpeed.z = 0.5f;
	else
		op->m_vecTurnSpeed.y = 0.5f;

	oe->bRenderScorched = true;

	World_Add((CEntity*)obj);

	atomic = nil;
	RwFrameForAllObjects(node, GetHeliAtomicObjectCB, &atomic);
	if(atomic)
		RpAtomicSetFlags(atomic, 0);

	return obj;
}

bool
Heli_SendDownSwat(CVehicle *veh)
{
	CHeliData *h = HELI(veh);
	CMatrix *m = MAT(veh);
	CVector player = PlayerCoors();
	float dx = m->px - player.x, dy = m->py - player.y, dz = m->pz - player.z;

	if(h->m_numSwat == 0 || !Streaming_HasModelLoaded(MI_SWAT) || // rouz edit (ChatGPT)
	   General_GetRandomNumber() & 0x7F || Sqrt(dx*dx + dy*dy + dz*dz) > 50.0f)
		return false;

	CVector rel = SwatPosition(h->m_numSwat-1);
	CVector pos = VectorMath_MatrixTimesVector3x3((const float (*)[4])m->f, rel);
	pos.x += m->px;
	pos.y += m->py;
	pos.z += m->pz;

	float groundZ = World_FindGroundZFor3DCoord(pos.x, pos.y, pos.z, nil);
	// Enter the C rope algorithm with the original owner expressions
	if(General_AbsDiffBelow(player.z, groundZ, 2.5f) && Ropes_RegisterRope((uintptr)veh + h->m_numSwat-1, RopeVec(pos), false)){
		CCopPed *swat = (CCopPed*)Population_AddPedP(PEDTYPE_COP, COP_HELI_SWAT, &pos, 0);
		ENT(swat)->bUsesCollision = false;
		COP(swat)->m_pRopeEntity = (CEntity*)veh;
		Entity_RegisterReference((CEntity*)veh, &COP(swat)->m_pRopeEntity);
		h->m_numSwat--;
		COP(swat)->m_nRopeID = (uintptr)veh + h->m_numSwat;
		h->m_aSwatState[h->m_numSwat] = 255;
		// Use the complete C animation manager at the original call boundary
		AnimManager_BlendAnimation(ENT(swat)->m_rwObject, ASSOCGRP_STD, ANIM_STD_ABSEIL, 4.0f);
		return true;
	}
	return false;
}


void
Heli_InitHelis(void)
{
	int i;

	Heli_NumRandomHelis = 0;
	Heli_TestForNewRandomHelisTimer = 0;
	Heli_CatalinaHeliOn = false;
	Heli_ScriptHeliOn = false;
	for(i = 0; i < NUM_HELIS; i++)
		Heli_pHelis[i] = nil;

	// Use the ped collision for the chopper, not owned by the model
	CBaseModelInfoData *mi = (CBaseModelInfoData*)ModelRegistry_Get(MI_CHOPPER); // rouz edit (ChatGPT)
	mi->m_colModel = &TempColModels_ms_colModelPed1;
	mi->m_bOwnsColModel = false;
}

CHeli*
Heli_GenerateHeli(bool catalina)
{
	CHeli *heli = nil;
	CVector heliPos;
	int i;

	if(catalina)
		assert(0 && "can't create catalina's heli");
	else {
		// Allocate the heli from the vehicle pool without invoking C++ new.
		heli = Heli_New(MI_CHOPPER, PERMANENT_VEHICLE);
	}

	if(catalina){
		heliPos.x = -224.0f;
		heliPos.y = 201.0f;
		heliPos.z = 83.0f;
	}else{
		heliPos = PlayerCoors();
		float angle = (float)(General_GetRandomNumber() & 0xFF)/0x100 * 6.28f;
		// Delegate the position of the spawn to the C implementation
		Heli_SpawnPosition(heliPos.x, heliPos.y, angle, &heliPos.x, &heliPos.y);
		heliPos.z += 50.0f;
	}
	MatrixMath_SetTranslate(MAT(heli)->f, heliPos.x, heliPos.y, heliPos.z);
	if(catalina)
		MatrixMath_SetRotateZOnly(MAT(heli)->f, DEGTORAD(270.0f));	// game actually uses 3.14 here

	ENT(heli)->m_status = STATUS_ABANDONED;
	VEH(heli)->bIsLocked = true;

	int id = -1;
	bool found = false;
	while(!found){
		id++;
		found = true;
		for(i = 0; i < 4; i++)
			if(Heli_pHelis[i] && HELI(Heli_pHelis[i])->m_nHeliId == id)
				found = false;
	}
	HELI(heli)->m_nHeliId = id;

	World_Add((CEntity*)heli);

	return heli;
}

static void
AddExplosionAt(int32 type, const CVector *pos)
{
	Explosion_AddNative(nil, nil, type, pos, COLLISION_POINT_REF(*pos), 0, true, -1.0f);
}

void
Heli_UpdateHelis(void)
{
	int i, j;

	if (FindPlayerPed()==NULL)	// rouz edit
		return;

	// Spawn new police helis
	int numHelisRequired =
#ifdef FIX_BUGS
		Replay_IsPlayingBack() ? 0 : // rouz edit (ChatGPT)
#endif
		Wanted_NumOfHelisRequired(PlayerPed_GetWanted(FindPlayerPed()));
	if(CullZones_PlayerNoRain() || Game_IsInInterior())
		numHelisRequired = 0;
	if(Streaming_HasModelLoaded(MI_CHOPPER) && (*Timer_GetTimeInMilliseconds()) > Heli_TestForNewRandomHelisTimer){ // rouz edit (ChatGPT)
		// Spawn a police heli
		Heli_TestForNewRandomHelisTimer = (*Timer_GetTimeInMilliseconds()) + 15000;
		if(Heli_NumRandomHelis < numHelisRequired){
			Heli_NumRandomHelis++;
			CHeli *heli = Heli_GenerateHeli(false);
			HELI(heli)->m_heliType = HELI_TYPE_RANDOM;
			if(Heli_pHelis[HELI_RANDOM0] == nil)
				Heli_pHelis[HELI_RANDOM0] = heli;
			else if(Heli_pHelis[HELI_RANDOM1] == nil)
				Heli_pHelis[HELI_RANDOM1] = heli;
			//else
			//	assert(0 && "too many helis");	// rouz edit, no such thing a too many helis
		}
	}

	// Handle script heli
	if(Heli_ScriptHeliOn){
		if(Streaming_HasModelLoaded(MI_CHOPPER) && Heli_pHelis[HELI_SCRIPT] == nil){ // rouz edit (ChatGPT)
			Heli_pHelis[HELI_SCRIPT] = Heli_GenerateHeli(false);
			HELI(Heli_pHelis[HELI_SCRIPT])->m_heliType = HELI_TYPE_SCRIPT;
		}else
			Streaming_RequestModel(MI_CHOPPER, 0); // rouz edit (ChatGPT)
	}else{
		if(Heli_pHelis[HELI_SCRIPT])
			HELI(Heli_pHelis[HELI_SCRIPT])->m_heliStatus = HELI_STATUS_FLY_AWAY;
	}

	// Delete helis that we no longer need
	for(i = 0; i < NUM_HELIS; i++)
		if(Heli_pHelis[i] && HELI(Heli_pHelis[i])->m_heliStatus == HELI_STATUS_FLY_AWAY && MAT(Heli_pHelis[i])->pz > 150.0f){
			// Destroy and release the heli without invoking C++ delete.
			DeleteHeli(Heli_pHelis[i]);
			Heli_pHelis[i] = nil;
			if(i != HELI_SCRIPT && i != HELI_CATALINA)
				Heli_NumRandomHelis--;
		}

	// Handle explosions
	for(i = 0; i < NUM_HELIS; i++){
		CHeli *heli = Heli_pHelis[i];
		if(heli && HELI(heli)->m_heliStatus == HELI_STATUS_SHOT_DOWN && (*Timer_GetTimeInMilliseconds()) > HELI(heli)->m_nExplosionTimer){
			// Second part of explosion
			static int nFrameGen;
			CRGBA colors[8];
			CMatrix *m = MAT(heli);

			Camera_CamShake(0.7f, m->px, m->py, m->pz);

			colors[0] = (CRGBA){ .r = 0, .g = 0, .b = 0, .a = 255 };
			colors[1] = (CRGBA){ .r = 224, .g = 224, .b = 224, .a = 255 };
			colors[2] = (CRGBA){ .r = 0, .g = 0, .b = 0, .a = 255 };
			colors[3] = (CRGBA){ .r = 0, .g = 0, .b = 0, .a = 255 };
			colors[4] = (CRGBA){ .r = 66, .g = 162, .b = 252, .a = 255 };
			colors[5] = (CRGBA){ .r = 0, .g = 0, .b = 0, .a = 255 };
			colors[6] = (CRGBA){ .r = 0, .g = 0, .b = 0, .a = 255 };
			colors[7] = (CRGBA){ .r = 0, .g = 0, .b = 0, .a = 255 };

			CVector pos = { m->px, m->py, m->pz };
			CVector dir;
			for(j = 0; j < 40; j++){
				dir.x = General_GetRandomNumberInRangeFloat(-2.0f, 2.0f);
				dir.y = General_GetRandomNumberInRangeFloat(-2.0f, 2.0f);
				dir.z = General_GetRandomNumberInRangeFloat(0.0f, 2.0f);
				int rotSpeed = General_GetRandomNumberInRangeInt(10, 30);
				if(General_GetRandomNumber() & 1)
					rotSpeed = -rotSpeed;
				int f = ++nFrameGen & 3;
				Particle_AddParticleColour(PARTICLE_HELI_DEBRIS, &pos, &dir,
					nil, General_GetRandomNumberInRangeFloat(0.1f, 1.0f),
					&colors[nFrameGen&7], rotSpeed, 0, f, 0);
			}

			AddExplosionAt(EXPLOSION_HELI, &pos);

			Heli_SpawnFlyingComponent((CVehicle*)heli, HELI_SKID_LEFT);
			Heli_SpawnFlyingComponent((CVehicle*)heli, HELI_SKID_RIGHT);
			Heli_SpawnFlyingComponent((CVehicle*)heli, HELI_TOPROTOR);

			Darkel_RegisterCarBlownUpByPlayer((CVehicle*)heli);
			// Destroy and release the heli without invoking C++ delete.
			DeleteHeli(heli);
			Heli_pHelis[i] = nil;
			if(i != HELI_SCRIPT && i != HELI_CATALINA)
				Heli_NumRandomHelis--;
			if(i == HELI_CATALINA)
				Heli_CatalinaHasBeenShotDown = true;

			Stats_PeopleKilledByPlayer += 2;
			Stats_PedsKilledOfThisType[PEDTYPE_COP] += 2;
			World_Players[World_PlayerInFocus].m_nMoney += 250;
			CPlayerPed *ped = World_Players[World_PlayerInFocus].m_pPed;
			pos.x = MAT(ped)->px;
			pos.y = MAT(ped)->py;
			pos.z = MAT(ped)->pz;
			WantedPositionRef ref = { NULL, &pos };
			Wanted_RegisterCrime_Immediately(PlayerPed_GetWanted(ped), CRIME_SHOOT_HELI, ref, i + 19843, false);

			Heli_TestForNewRandomHelisTimer = (*Timer_GetTimeInMilliseconds()) + 50000;
		}else if(heli && HELI(heli)->m_heliStatus == HELI_STATUS_SHOT_DOWN && (*Timer_GetTimeInMilliseconds())+7000 > HELI(heli)->m_nExplosionTimer){
			// First part of explosion
			if(Timer_GetPreviousTimeInMilliseconds()+7000 < HELI(heli)->m_nExplosionTimer){
				CMatrix *m = MAT(heli);
				Heli_SpawnFlyingComponent((CVehicle*)heli, HELI_BACKROTOR);
				Heli_SpawnFlyingComponent((CVehicle*)heli, HELI_TAIL);
				HELI(heli)->m_fAngularSpeed *= -2.5f;
				ENT(heli)->bRenderScorched = true;

				Camera_CamShake(0.4f, m->px, m->py, m->pz);

				CVector pos = { m->px - 2.5f*m->fx, m->py - 2.5f*m->fy, m->pz - 2.5f*m->fz };
				AddExplosionAt(EXPLOSION_HELI2, &pos);
			}else
				HELI(heli)->m_fAngularSpeed *= 1.03f;
		}
	}

	// Find police helis to remove
	for(i = 0; i < 2; i++)
		if(Heli_pHelis[i] && HELI(Heli_pHelis[i])->m_heliStatus != HELI_STATUS_FLY_AWAY){
			if(numHelisRequired > 0)
				numHelisRequired--;
			else
				HELI(Heli_pHelis[i])->m_heliStatus = HELI_STATUS_FLY_AWAY;
		}

	// Remove all helis if in a tunnel or under water
	if(PlayerCoors().z < - 2.0f)
		for(i = 0; i < NUM_HELIS; i++)
			if(Heli_pHelis[i] && HELI(Heli_pHelis[i])->m_heliStatus != HELI_STATUS_SHOT_DOWN)
				HELI(Heli_pHelis[i])->m_heliStatus = HELI_STATUS_FLY_AWAY;
}

void
Heli_SpecialHeliPreRender(void)
{
	int i;
	for(i = 0; i < NUM_HELIS; i++)
		if(Heli_pHelis[i])
			Heli_PreRenderAlways((CVehicle*)Heli_pHelis[i]);
}

bool
Heli_TestRocketCollision(CVector *rocketPos)
{
	int i;
	bool hit = false;

	for(i = 0; i < NUM_HELIS; i++){
		CHeli *heli = Heli_pHelis[i];
		if(heli && !ENT(heli)->bExplosionProof){
			float dx = rocketPos->x - MAT(heli)->px, dy = rocketPos->y - MAT(heli)->py, dz = rocketPos->z - MAT(heli)->pz;
			if(dx*dx + dy*dy + dz*dz < sq(8.0f)){
				// Bring it down in C
				Heli_ShootDown(HELI(heli), General_GetRandomTrueFalse(), (*Timer_GetTimeInMilliseconds()) + 10000);
				hit = true;
			}
		}
	}
	return hit;
}

bool
Heli_TestBulletCollision(CVector *line0, CVector *line1, CVector *bulletPos, int32 damage)
{
	int i;
	bool hit = false;

	for(i = 0; i < NUM_HELIS; i++){
		CHeli *heli = Heli_pHelis[i];
		if(heli && !ENT(heli)->bBulletProof && CollisionTests_DistToLine(&line0->x, &line1->x, &MAT(heli)->px) < 5.0f){
			// Find the bullet position in C
			Heli_BulletPosition(&line0->x, &line1->x, &MAT(heli)->px, &bulletPos->x);

			if(Heli_AddBulletDamage(HELI(heli), damage))
				Heli_ShootDown(HELI(heli), General_GetRandomTrueFalse(), (*Timer_GetTimeInMilliseconds()) + 10000);

			hit = true;
		}
	}
	return hit;
}

bool
Heli_TestSniperCollision(CVector *line0, CVector *line1)
{
	int i;
	bool hit = false;

	for(i = 0; i < NUM_HELIS; i++){
		CHeli *heli = Heli_pHelis[i];
		if(heli && !ENT(heli)->bBulletProof) {
			CVector pilotPos = MatTimes(heli, -0.43f, 1.49f, 1.5f);
			if(CollisionTests_DistToLine(&line0->x, &line1->x, &pilotPos.x) < 0.8f){
				Heli_ShootDown(HELI(heli), General_GetRandomTrueFalse(), (*Timer_GetTimeInMilliseconds()) + 9999999);
				HELI(heli)->m_numSwat = 0;

				hit = true;
			}
		}
	}
	return hit;
}

void
Heli_StartCatalinaFlyBy(void)
{
	Heli_CatalinaHeliOn = true;
	Heli_CatalinaHasBeenShotDown = false;
}

void
Heli_RemoveCatalinaHeli(void)
{
	Heli_CatalinaHeliOn = false;
	if(Heli_pHelis[HELI_CATALINA]){
		// Destroy and release Catalina's heli without invoking C++ delete.
		DeleteHeli(Heli_pHelis[HELI_CATALINA]);
		Heli_pHelis[HELI_CATALINA] = nil;
	}
}

CHeli *Heli_FindPointerToCatalinasHeli(void) { return Heli_pHelis[HELI_CATALINA]; }
void Heli_CatalinaTakeOff(void) { HELI(Heli_pHelis[HELI_CATALINA])->m_pathState = 8; }
void Heli_MakeCatalinaHeliFlyAway(void) { HELI(Heli_pHelis[HELI_CATALINA])->m_pathState = 12; }
bool Heli_HasCatalinaBeenShotDown(void) { return Heli_CatalinaHasBeenShotDown; }

void Heli_ActivateHeli(bool activate) { Heli_ScriptHeliOn = activate; }
//- rouz edit (Claude)
