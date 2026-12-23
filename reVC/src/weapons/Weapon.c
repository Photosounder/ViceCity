//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#include "common.h"
#include "CollisionVector_native.h"
#include "ColSphere_native.h"
#include "ColLine_native.h"

#include "Weapon.h"
#include "WeaponLogic.h"
#include "AnimBlendAssociation.h"
#include "AudioManager.h"
#include "BulletInfo.h"
#include "Camera.h"
#include "Coronas.h"
#include "DMAudio.h"
#include "Explosion.h"
#include "General.h"
#include "Glass.h"
#include "Heli.h"
#include "ModelIndices.h"
#include "Object.h"
#include "Pad.h"
#include "Particle.h"
#include "Ped.h"
#include "PointLights.h"
#include "Pools.h"
#include "ProjectileInfo.h"
#include "RpAnimBlend.h"
#include "ShotInfo.h"
#include "SpecialFX.h"
#include "Stats.h"
#include "TempColModels.h"
#include "Timer.h"
#include "Automobile.h"
#include "Boat.h"
#include "WaterLevel.h"
#include "WeaponInfo.h"
#include "World.h"
#include "SurfaceTable.h"
#include "Bike.h"
#include "Glass.h"
#include "Sprite.h"
#include "Pickups.h"
#include "SaveBuf.h"
//+ rouz edit (Claude)
#include "PlayerPed.h"
#include "PlayerInfo.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "Physical.h"
#include "Vehicle.h"
#include "AutomobileLayout.h"
#include "VehicleModelInfo.h"
#include "BaseModelInfo.h"
#include "ColModel.h"
#include "VectorMath.h"
#include "AudioScriptObject.h" // rouz edit (Claude)
#include "MatrixMath.h"
#include "CollisionTests.h"
#include "CollisionProcess.h" // rouz edit (Claude)
#include "CollisionTriangle.h" // rouz edit (Claude)
#include <stdio.h>
#include <assert.h>

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define AUTO(e) (&((CAutomobileStruct*)ENTCHK(e, ENTCHK_AUTO))->automobile) // rouz edit (Claude)
#define OBJ(e) (&((CObjectStruct*)ENTCHK(e, ENTCHK_OBJ))->object) // rouz edit (Claude)
#define MOVESPEED(e) (*(CVector*)&PHYS(e)->m_vecMoveSpeed)
#define TURNSPEED(e) (*(CVector*)&PHYS(e)->m_vecTurnSpeed)
#define VMI(e) ((VehicleModelInfoC*)ModelRegistry_Get(ENT(e)->m_modelIndex))

// Small vector helpers standing in for the CVector and CVector2D operators
static CVector V3(float x, float y, float z) { CVector v = { x, y, z }; return v; }
static CVector2D V2(float x, float y) { CVector2D v = { x, y }; return v; }
static CVector2D V2Of(CVector a) { return V2(a.x, a.y); }
static CVector VAdd(CVector a, CVector b) { return V3(a.x+b.x, a.y+b.y, a.z+b.z); }
static CVector VSub(CVector a, CVector b) { return V3(a.x-b.x, a.y-b.y, a.z-b.z); }
static CVector VScale(CVector a, float s) { return V3(a.x*s, a.y*s, a.z*s); }
static float VDot(CVector a, CVector b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
static float VMagSqr(CVector a) { return VDot(a, a); }
static float VMag(CVector a) { return Sqrt(VMagSqr(a)); }
static float VMag2D(CVector a) { return Sqrt(a.x*a.x + a.y*a.y); }
static CVector VCross(CVector a, CVector b) { return V3(a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x); }
static CVector2D V2Scale(CVector2D a, float s) { return V2(a.x*s, a.y*s); }
static float V2MagSqr(CVector2D a) { return a.x*a.x + a.y*a.y; }
static float V2Mag(CVector2D a) { return Sqrt(V2MagSqr(a)); }
static CVector2D V2Sub(CVector2D a, CVector2D b) { return V2(a.x-b.x, a.y-b.y); }
static float VHeading(CVector a) { return Atan2(-a.x, a.y); }
static CVector VNeg(CVector a) { return V3(-a.x, -a.y, -a.z); }
static bool VEq(CVector a, CVector b) { return a.x == b.x && a.y == b.y && a.z == b.z; }
static void VNormalise2D(CVector *a) { float inv = RecipSqrt(a->x*a->x + a->y*a->y); a->x *= inv; a->y *= inv; }
// rouz edit (Claude): front seat position as in CVehicleModelInfo::GetFrontSeatPosn
static CVector FrontSeatPosn(VehicleModelInfoC *mi) { return mi->m_vehicleType == VEHICLE_TYPE_BOAT ? mi->m_positions[BOAT_POS_FRONTSEAT] : mi->m_positions[CAR_POS_FRONTSEAT]; }
#define PLAYER(e) ((CPlayerPedData*)((CPedStruct*)ENTCHK(e, ENTCHK_PLAYER) + 1)) // rouz edit (Claude)
static void AddGunFlashBigGunsV(CVector start, CVector end);

// The camera's forward vector
static CVector CamForward(void) { CVector f; Camera_GetForward(&f); return f; }

// The anim choices of CPed for a weapon
static AnimationId PedGetFireAnimGround(CWeaponInfo *weapon, bool kickFloorIfNone)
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
static AnimationId PedGetReloadAnim(CWeaponInfo *weapon) { return WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_RELOAD) ? ANIM_WEAPON_RELOAD : (AnimationId)0; }
static AnimationId PedGetCrouchReloadAnim(CWeaponInfo *weapon) { return WeaponInfo_IsFlagSet(weapon, WEAPONFLAG_RELOAD) ? ANIM_WEAPON_CROUCHRELOAD : (AnimationId)0; }

// CVector::Normalise
static CVector
VNormalise(CVector a)
{
	float sq = VMagSqr(a);
	if(sq > 0.0f)
		return VScale(a, RecipSqrt(sq));
	return V3(1.0f, a.y, a.z);
}

// CVector2D::Normalise
static CVector2D
V2Normalise(CVector2D a)
{
	float sq = V2MagSqr(a);
	if(sq > 0.0f)
		return V2Scale(a, RecipSqrt(sq));
	return V2(1.0f, a.y);
}

// The rows of an entity's matrix
static CVector Right(void *e) { CMatrix *m = MAT(e); return V3(m->rx, m->ry, m->rz); }
static CVector Forward(void *e) { CMatrix *m = MAT(e); return V3(m->fx, m->fy, m->fz); }
static CVector Up(void *e) { CMatrix *m = MAT(e); return V3(m->ux, m->uy, m->uz); }
static CVector EntityPos(void *e) { CMatrix *m = MAT(e); return V3(m->px, m->py, m->pz); }

// GetMatrix() * v, Multiply3x3(GetMatrix(), v) and a matrix times a vector
static CVector MatTimes(void *e, CVector v) { return VectorMath_MatrixTimesVector((const float (*)[4])MAT(e)->f, v); }
static CVector MatTimes3x3(void *e, CVector v) { return VectorMath_MatrixTimesVector3x3((const float (*)[4])MAT(e)->f, v); }
static CVector MTimes(const CMatrix *m, CVector v) { return VectorMath_MatrixTimesVector((const float (*)[4])m->f, v); }

// CPhysical::ApplyMoveForce
static void MoveForce(void *e, CVector j) { Physical_ApplyMoveForce(PHYS(e), j.x, j.y, j.z); }

// The collision model of an entity, as CEntity::GetColModel
static CColModel *
EntityColModel(void *e)
{
	return (CColModel*)((CBaseModelInfoData*)ModelRegistry_Get(ENT(e)->m_modelIndex))->m_colModel;
}

// The centre of an entity's bounding sphere in the world, as CEntity::GetBoundCentre
static CVector
BoundCentre(void *e)
{
	float c[3];
	Entity_GetBoundCentre(Entity_GetPlaceable((CEntity*)e), ENT(e), c);
	return V3(c[0], c[1], c[2]);
}

// The current weapon of a ped, as CPed::GetWeapon
static CWeaponData *PedWeapon(void *p) { return (CWeaponData*)&PED(p)->m_weapons[PED(p)->m_currentWeapon]; }
//- rouz edit (Claude)

//+ rouz edit (Claude)
// CParticle::AddParticle with the vectors passed by value
static CParticle *AddParticleColour(int32 type, CVector pos, CVector dir, CEntity *e, float size, int32 rotSpeed, int32 rot, int32 frame, int32 life) { CRGBA c = { 0 }; return Particle_AddParticleColour(type, &pos, &dir, e, size, &c, rotSpeed, rot, frame, life); } // rouz edit (Claude): AddParticle with a CRGBA(0, 0, 0, 0) colour
static CParticle *AddParticle(int32 type, CVector pos, CVector dir, CEntity *e, float size, int32 rotSpeed, int32 rot, int32 frame, int32 life) { return Particle_AddParticle(type, &pos, &dir, e, size, rotSpeed, rot, frame, life); }

// The collision vectors as CVector and back
static CVector CVOf(CollisionVector3 v) { return V3(v.x, v.y, v.z); }
static CollisionVector3 CVTo(CVector v) { CollisionVector3 r = { v.x, v.y, v.z }; return r; }
//- rouz edit (Claude)

float fReloadAnimSampleFraction[5] = {  0.5f,  0.7f,  0.75f,  0.75f,  0.7f };
float fSeaSparrowAimingAngle = 10.0f;
float fHunterAimingAngle = 30.0f;
float fPlayerAimScaleDist = 5.0f; 
float fPlayerAimScale = 2.5f;

bool Weapon_bPhotographHasBeenTaken;

#ifdef SECUROM
int32 sniperPirateCheck = 0x00797743; // 'Cwy\0' ???
#endif

#ifdef FREE_CAM
static bool
Find3rdPersonCamTargetVectorFromCachedVectors(float dist, CVector pos, CVector *source, CVector *target, CVector camSource, CVector camFront, CVector camUp) // rouz edit (Claude)
{
	//+ rouz edit (Claude)
	if (Pad_GetLookBehindForPed(Pad_GetPad(0))) {
		*source = pos;
		*target = VAdd(VScale(Forward(FindPlayerPed()), dist), *source);
		return false;
	} else {
		float angleX = DEGTORAD((Camera_Get3rdPersonCHairMultX() - 0.5f) * 1.8f * 0.5f * Camera_GetActiveCamFOV() * Draw_GetAspectRatio());
		float angleY = DEGTORAD((0.5f - Camera_Get3rdPersonCHairMultY()) * 1.8f * 0.5f * Camera_GetActiveCamFOV());
		*source = camSource;
		*target = camFront;
		*target = VAdd(*target, VScale(camUp, Tan(angleY)));
		*target = VAdd(*target, VScale(VCross(camFront, camUp), Tan(angleX)));
		*target = VNormalise(*target);
		*source = VAdd(*source, VScale(*target, VDot(VSub(pos, *source), *target)));
		*target = VAdd(VScale(*target, dist), *source);
		return true;
	//- rouz edit (Claude)
	}
}
#endif

CWeaponInfo *
Weapon_GetInfo(CWeaponData *w)
{
	CWeaponInfo *info = WeaponInfo_GetWeaponInfo(w->m_eWeaponType);
	ASSERT(info!=nil);
	return info;
}


void
Weapon_InitialiseWeapons(void)
{
	WeaponInfo_Initialise();
	// Enter the complete C shot operation
	ShotInfo_Initialise();
	Explosion_Initialise();
	ProjectileInfo_Initialise();
	// Call the standalone bullet operation
	BulletInfo_Initialise();
	Weapon_bPhotographHasBeenTaken = false;
}

void
Weapon_ShutdownWeapons(void)
{
	WeaponInfo_Shutdown();
	// Enter the complete C shot operation
	ShotInfo_Shutdown();
	Explosion_Shutdown();
	ProjectileInfo_Shutdown();
	// Call the standalone bullet operation
	BulletInfo_Shutdown();
}

void
Weapon_UpdateWeapons(void)
{
	// Enter the complete C shot operation
	ShotInfo_Update();
	Explosion_Update();
	ProjectileInfo_Update();
	// Call the standalone bullet operation
	BulletInfo_Update();
}


void
Weapon_Initialise(CWeaponData *w, int32 type, int32 ammo)
{
	// Set the slot up in C
	Weapon_Init(w, type, ammo, WeaponInfo_GetWeaponInfo(type)->m_nAmountofAmmunition);
	int32 modelId = WeaponInfo_GetWeaponInfo(w->m_eWeaponType)->m_nModelId;
	int32 model2Id = WeaponInfo_GetWeaponInfo(w->m_eWeaponType)->m_nModel2Id;
	
	if ( modelId != -1 )
		BaseModelInfo_AddRef((CBaseModelInfoData*)ModelRegistry_Get(modelId)); // rouz edit (Claude)
	if ( model2Id != -1 )
		BaseModelInfo_AddRef((CBaseModelInfoData*)ModelRegistry_Get(model2Id)); // rouz edit (Claude)
}

void
Weapon_Shutdown(CWeaponData *w)
{
	int32 modelId = WeaponInfo_GetWeaponInfo(w->m_eWeaponType)->m_nModelId;
	if (modelId != -1)
		BaseModelInfo_RemoveRef((CBaseModelInfoData*)ModelRegistry_Get(modelId)); // rouz edit (Claude)

	int32 model2Id = WeaponInfo_GetWeaponInfo(w->m_eWeaponType)->m_nModel2Id;
	if (model2Id != -1)
		BaseModelInfo_RemoveRef((CBaseModelInfoData*)ModelRegistry_Get(model2Id)); // rouz edit (Claude)

	// Clear the slot in C
	Weapon_ClearSlot(w);

}

bool
Weapon_Fire(CWeaponData *w, CEntity *shooter, CVector *fireSource)
{
	ASSERT(shooter!=nil);

	CVector fireOffset = V3(0.0f, 0.0f, 0.6f);
	CVector *source = fireSource;
#ifdef FIX_BUGS
	static CVector shooterSource;
#else
	CVector shooterSource;
#endif

	if ( !fireSource )
	{
		shooterSource = MatTimes(shooter, fireOffset); // rouz edit (Claude)
		source = &shooterSource;
	}
		
	if ( w->m_bAddRotOffset )
	{
		float heading = RADTODEG(VHeading(Forward(shooter)));
		float angle   = DEGTORAD(heading);
		// Delegate the offset of the source to the C implementation
		float offsetXY[2];
		Weapon_AngleOffset(angle, 0.15f, offsetXY);
		(*source).x += offsetXY[0];
		(*source).y += offsetXY[1];
	}

	if ( w->m_eWeaponState != WEAPONSTATE_READY && w->m_eWeaponState != WEAPONSTATE_FIRING )
		return false;

	bool fired;
	bool addFireRateAsDelay = true;

	if ( Weapon_GetInfo(w)->m_eWeaponFire != WEAPON_FIRE_MELEE )
	{
		if (w->m_nAmmoInClip <= 0) {
			if (w->m_nAmmoTotal <= 0 || w->m_eWeaponState == WEAPONSTATE_RELOADING)
				return false;

			Weapon_ReloadWeapon(w);
		}

		switch ( w->m_eWeaponType )
		{
			case WEAPONTYPE_SHOTGUN:
			case WEAPONTYPE_SPAS12_SHOTGUN:
			case WEAPONTYPE_STUBBY_SHOTGUN:
			{
				addFireRateAsDelay = true;
				fired = Weapon_FireShotgun(w, shooter, source);

				break;
			}

			case WEAPONTYPE_SNIPERRIFLE:
			case WEAPONTYPE_LASERSCOPE:
			{
				if (shooter == (void*)FindPlayerPed())
					fired = Weapon_FireSniper(w, shooter);
				else
					fired = Weapon_FireInstantHit(w, shooter, source);
				
				break;
			}
			
			case WEAPONTYPE_COLT45:
			case WEAPONTYPE_PYTHON:
			case WEAPONTYPE_UZI:
			case WEAPONTYPE_TEC9:
			case WEAPONTYPE_SILENCED_INGRAM:
			case WEAPONTYPE_MP5:
			case WEAPONTYPE_M4:
			case WEAPONTYPE_RUGER:
			case WEAPONTYPE_M60:
			case WEAPONTYPE_MINIGUN:
			case WEAPONTYPE_HELICANNON:
			{
				if ((Camera_GetPlayerWeaponModeMode() == CAMERA_MODE_HELICANNON_1STPERSON || Camera_GetPlayerWeaponModeMode() == CAMERA_MODE_M16_1STPERSON)
					&& shooter == (void*)FindPlayerPed()) {
					addFireRateAsDelay = true;
					fired = Weapon_FireM16_1stPerson(w, shooter);
				} else {
					addFireRateAsDelay = false;
					fired = Weapon_FireInstantHit(w, shooter, source);
				}
				break;
			}

			case WEAPONTYPE_ROCKETLAUNCHER:
			{
				if ( (ENT(shooter)->m_type == ENTITY_TYPE_PED) && PED(shooter)->m_pSeekTarget != nil )
				{
					float distToTarget = VMag(VSub(EntityPos(shooter), EntityPos(PED(shooter)->m_pSeekTarget))); // rouz edit (Claude)

					if ( distToTarget > 8.0f || Ped_IsPlayer((CEntity*)shooter) )
						fired = Weapon_FireProjectile(w, shooter, source, 0.0f);
					else
						fired = false;
				}
				else
					fired = Weapon_FireProjectile(w, shooter, source, 0.0f);

				break;
			}

			case WEAPONTYPE_MOLOTOV:
			case WEAPONTYPE_GRENADE:
			case WEAPONTYPE_DETONATOR_GRENADE:
			case WEAPONTYPE_TEARGAS:
			{
				if ( shooter == (void*)FindPlayerPed() )
				{
					fired = Weapon_FireProjectile(w, shooter, source, PLAYER(shooter)->m_fAttackButtonCounter*0.0375f);
				}
				else if ( (ENT(shooter)->m_type == ENTITY_TYPE_PED) && PED(shooter)->m_pSeekTarget != nil )
				{
					float distToTarget = VMag(VSub(EntityPos(shooter), EntityPos(PED(shooter)->m_pSeekTarget))); // rouz edit (Claude)
					// Delegate the power of the throw to the C implementation
					float power = Weapon_ThrowPower(distToTarget);

					fired = Weapon_FireProjectile(w, shooter, source, power);
				}
				else
					fired = Weapon_FireProjectile(w, shooter, source, 0.3f);

				if (w->m_eWeaponType == WEAPONTYPE_DETONATOR_GRENADE) {
					Ped_GiveWeapon((CPed*)shooter, WEAPONTYPE_DETONATOR, 1, true);
					((CWeaponData*)&PED(shooter)->m_weapons[Ped_GetWeaponSlot((CPed*)shooter, WEAPONTYPE_DETONATOR)])->m_eWeaponState = WEAPONSTATE_READY;
					Ped_SetCurrentWeaponType((CPed*)shooter, WEAPONTYPE_DETONATOR);
				}
				break;
			}

			case WEAPONTYPE_FLAMETHROWER:
			{
				fired = Weapon_FireAreaEffect(w, shooter, source);

				break;
			}

			case WEAPONTYPE_DETONATOR:
			{
				World_UseDetonator(shooter);
				w->m_nAmmoTotal  = 1;
				w->m_nAmmoInClip = w->m_nAmmoTotal;
				fired = true;

				break;
			}
			
			case WEAPONTYPE_CAMERA:
			{
				fired = Weapon_TakePhotograph(w, shooter);

				break;
			}

			default:
			{
				debug("Unknown weapon type, Weapon.cpp");
				break;
			}
		}

		if (fired)
		{
			bool isPlayer = false;

			if ((ENT(shooter)->m_type == ENTITY_TYPE_PED))
			{
				CPed* shooterPed = (CPed*)shooter;
				
				if ( w->m_eWeaponType != WEAPONTYPE_CAMERA )
				{
					PED(shooterPed)->bIsShooting = true;
	
					if (Ped_IsPlayer((CEntity*)shooterPed))
						isPlayer = true;
				}
				
				DMAudio_PlayOneShot(PHYS(shooterPed)->m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);
				
				if ( isPlayer )
				{
					CPed *aimPed = (CPed *)PED(shooterPed)->m_pSeekTarget;
					if ( aimPed )
					{
						if ( (ENT(aimPed)->m_type == ENTITY_TYPE_PED) )
							Ped_Say((CEntity*)shooterPed, SOUND_PED_ON_FIRE);
					}
				}
			}
			
			switch ( w->m_eWeaponType )
			{
				case WEAPONTYPE_COLT45:
				case WEAPONTYPE_PYTHON:
				case WEAPONTYPE_SHOTGUN:
				case WEAPONTYPE_SPAS12_SHOTGUN:
				case WEAPONTYPE_STUBBY_SHOTGUN:
				case WEAPONTYPE_TEC9:
				case WEAPONTYPE_UZI:
				case WEAPONTYPE_SILENCED_INGRAM:
				case WEAPONTYPE_MP5:
				case WEAPONTYPE_M4:
				case WEAPONTYPE_RUGER:
				case WEAPONTYPE_SNIPERRIFLE:
				case WEAPONTYPE_LASERSCOPE:
				case WEAPONTYPE_M60:
				case WEAPONTYPE_MINIGUN:
					Stats_RoundsFiredByPlayer++;
					break;
					
				case WEAPONTYPE_GRENADE:
				case WEAPONTYPE_DETONATOR_GRENADE:
				case WEAPONTYPE_MOLOTOV:
				case WEAPONTYPE_ROCKET:
				case WEAPONTYPE_ROCKETLAUNCHER:
				case WEAPONTYPE_DETONATOR:
				case WEAPONTYPE_HELICANNON:
					Stats_KgsOfExplosivesUsed++;
					break;
			}
	  

			if (w->m_nAmmoInClip > 0)
				w->m_nAmmoInClip--;

			if (w->m_nAmmoTotal > 0 && (w->m_nAmmoTotal < 25000 || isPlayer) && (!isPlayer || Stats_GetPercentageProgress() < 100.0f || w->m_eWeaponType == WEAPONTYPE_DETONATOR))
				w->m_nAmmoTotal--;

			if (w->m_eWeaponState == WEAPONSTATE_READY && w->m_eWeaponType == WEAPONTYPE_FLAMETHROWER)
				DMAudio_PlayOneShot(PHYS(shooter)->m_audioEntityId, SOUND_WEAPON_FLAMETHROWER_FIRE, 0.0f);

			w->m_eWeaponState = WEAPONSTATE_FIRING;

			if (w->m_nAmmoInClip == 0)
			{
				if (w->m_nAmmoTotal == 0) {
					if (Camera_GetActiveCamMode() == CAMERA_MODE_CAMERA)
						Pad_Clear(Pad_GetPad(0), false);

					return true;
				}

				w->m_eWeaponState = WEAPONSTATE_RELOADING;
				w->m_nTimer = (*Timer_GetTimeInMilliseconds()) + Weapon_GetInfo(w)->m_nReload;

				if (shooter == (void*)FindPlayerPed())
				{
					if (World_Players[World_PlayerInFocus].m_bFastReload)
						w->m_nTimer = (*Timer_GetTimeInMilliseconds()) + Weapon_GetInfo(w)->m_nReload / 4;
				}

				return true;
			}

			if ( addFireRateAsDelay )
				w->m_nTimer = (*Timer_GetTimeInMilliseconds()) + Weapon_GetInfo(w)->m_nFiringRate;
			else
				w->m_nTimer = (*Timer_GetTimeInMilliseconds());
		}
	}
	else
	{
		if ( w->m_eWeaponState != WEAPONSTATE_FIRING )
		{
			w->m_nTimer = (*Timer_GetTimeInMilliseconds()) + Weapon_GetInfo(w)->m_nReload;
			w->m_eWeaponState = WEAPONSTATE_FIRING;

			if ((ENT(shooter)->m_type == ENTITY_TYPE_PED) && w->m_eWeaponType != WEAPONTYPE_CHAINSAW)
			{
				DMAudio_PlayOneShot(PHYS(shooter)->m_audioEntityId, SOUND_MELEE_ATTACK_START, w->m_eWeaponType << 8);
			}
		}

		fired = Weapon_FireMelee(w, shooter, source); // rouz edit (Claude)
	}

	if ( w->m_eWeaponType == WEAPONTYPE_UNARMED || w->m_eWeaponType == WEAPONTYPE_BASEBALLBAT )
		return true;
	else
		return fired;
}

bool
Weapon_FireFromCar(CWeaponData *w, CEntity *shooterEnt, bool left, bool right) // rouz edit (Claude)
{
	//+ rouz edit (Claude)
	// Treat the shooting entity as a vehicle
	CVehicle *shooter = (CVehicle*)shooterEnt;
	//- rouz edit (Claude)
	ASSERT(shooter!=nil);

	if ( w->m_eWeaponState != WEAPONSTATE_READY && w->m_eWeaponState != WEAPONSTATE_FIRING )
		return false;

	if ( w->m_nAmmoInClip <= 0 )
		return false;

	if ( Weapon_FireInstantHitFromCar(w, shooter, left, right) )
	{
		DMAudio_PlayOneShot(PHYS(shooter)->m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);

		if ( w->m_nAmmoInClip > 0 )
			w->m_nAmmoInClip--;

		if ( w->m_nAmmoTotal < 25000 && w->m_nAmmoTotal > 0 && (!shooter || ENT(shooter)->m_status != STATUS_PLAYER || Stats_GetPercentageProgress() < 100.f))
			w->m_nAmmoTotal--;

		w->m_eWeaponState = WEAPONSTATE_FIRING;

		if ( w->m_nAmmoInClip == 0 )
		{
			if ( w->m_nAmmoTotal == 0 )
				return true;

			w->m_eWeaponState = WEAPONSTATE_RELOADING;
			w->m_nTimer = (*Timer_GetTimeInMilliseconds()) + Weapon_GetInfo(w)->m_nReload;

			return true;
		}

		w->m_nTimer = (*Timer_GetTimeInMilliseconds()) + 1000;
	}

	return true;
}

bool
Weapon_FireMelee(CWeaponData *w, CEntity *shooter, CVector *fireSourcePtr) // rouz edit (Claude)
{
	//+ rouz edit (Claude)
	// Local copy of the fire source position
	CVector fireSource = *fireSourcePtr;
	//- rouz edit (Claude)
	ASSERT(shooter!=nil);

	CWeaponInfo *info = Weapon_GetInfo(w);

	bool anim2Playing = false;
	
	if ( PedGetFireAnimGround(info, false) != (AnimationId)0 )
	{
		if ( RpAnimBlendClumpGetAssociation(((RpClump*)ENT(shooter)->m_rwObject), PedGetFireAnimGround(info, false)) )
			anim2Playing = true;
	}
	
	ASSERT((ENT(shooter)->m_type == ENTITY_TYPE_PED));

	CPed *shooterPed = (CPed*)shooter;

	if (shooterPed == (void*)FindPlayerPed())
	{
		if (w->m_eWeaponType == WEAPONTYPE_GOLFCLUB || w->m_eWeaponType == WEAPONTYPE_NIGHTSTICK ||
			(w->m_eWeaponType >= WEAPONTYPE_BASEBALLBAT && w->m_eWeaponType <= WEAPONTYPE_CHAINSAW))
		{	
			Glass_BreakGlassPhysically(fireSource, info->m_fRadius);
			
			if (w->m_eWeaponType == WEAPONTYPE_CHAINSAW)
				Events_RegisterEntity(EVENT_GUNSHOT, EVENT_ENTITY_PED, (CEntity*)FindPlayerPed(), (CPed*)FindPlayerPed(), 1000); // rouz edit (Claude)
		}
	}

	int damageEntityRegistered = 0;

	for ( int32 i = 0; i < PED(shooterPed)->m_numNearPeds; i++ )
	{
		CPed *victimPed = PED(shooterPed)->m_nearPeds[i];
		ASSERT(victimPed!=nil);

		if ( (PED(victimPed)->m_nPedType != PED(shooterPed)->m_nPedType || (CEntity*)victimPed == PED(shooterPed)->m_pSeekTarget) // rouz edit (Claude)
				&& victimPed != PED(shooterPed)->m_leader || !(General_GetRandomNumber() & 31)
				&& (!Ped_IsGangMember((CPed*)shooterPed) || PedLogic_CanBeDamagedByThisGangMember(PED(victimPed), PED(shooterPed)->m_nPedType)) ) // rouz edit (Claude)
		{
			bool collided = false;

			if (PED(victimPed)->m_nPedState == PED_DRIVING && (w->m_eWeaponType == WEAPONTYPE_UNARMED || w->m_eWeaponType == WEAPONTYPE_BRASSKNUCKLE
				|| WeaponInfo_IsFlagSet(info,WEAPONFLAG_FIGHTMODE)))
				continue;

			float victimPedRadius = Entity_GetBoundRadius(ENT(victimPed)) + info->m_fRadius; // rouz edit (Claude)
			if ( ENT(victimPed)->bUsesCollision || (PED(victimPed)->m_nPedState == PED_DEAD) || (PED(victimPed)->m_nPedState == PED_DRIVING) )
			{
				CVector victimPedPos = EntityPos(victimPed);
				if (SQR(victimPedRadius) > VMagSqr(VSub(victimPedPos, fireSource))) // rouz edit (Claude)
				{
					CVector collisionDist;
					CColModel* victimPedCol = &TempColModels_ms_colModelPed1;
					bool useLocalPos = false;
					if (PED(victimPed)->m_nPedState == PED_FALL
						|| PED(victimPed)->m_nPedState == PED_DIE && PED(victimPed)->bIsPedDieAnimPlaying
						|| PED(victimPed)->m_nWaitState == WAITSTATE_SIT_IDLE
						|| PED(victimPed)->m_nWaitState == WAITSTATE_SUN_BATHE_IDLE)
					{
						useLocalPos = true;
						victimPedCol = PedModelInfo_AnimatePedColModelSkinnedWorld((PedModelInfoC*)ModelRegistry_Get(ENT(victimPed)->m_modelIndex), (RpClump*)ENT(victimPed)->m_rwObject); // rouz edit (Claude)
					} else if (Ped_DyingOrDead((CPed*)victimPed)) {
						victimPedCol = &TempColModels_ms_colModelPedGroundHit;
					}

					int32 s = 0;
					while ( s < victimPedCol->numSpheres )
					{
						CColSphere *sphere = &victimPedCol->spheres[s];

						if (useLocalPos)
							collisionDist = VSub(CVOf(sphere->bounds.center), fireSource); // rouz edit (Claude)
						else
							collisionDist = VSub(VAdd(victimPedPos, CVOf(sphere->bounds.center)), fireSource); // rouz edit (Claude)

						if ( SQR(sphere->bounds.radius + info->m_fRadius) > VMagSqr(collisionDist) )
						{
							collided = true;
							break;
						}
						s++;
					}

					if ( !(Ped_IsPlayer((CEntity*)victimPed) && PED(victimPed)->m_nPedState == PED_GETUP) )
					{
						if ( collided )
						{
							float victimPedHealth = PED(victimPed)->m_fHealth;
							CVector bloodPos = VAdd(fireSource, VScale(collisionDist, 0.7f)); // rouz edit (Claude)

							CVector2D posOffset = V2(MAT(shooterPed)->px-victimPedPos.x, MAT(shooterPed)->py-victimPedPos.y);

							int32 localDir = Ped_GetLocalDirection((CEntity*)victimPed, posOffset.x, posOffset.y); // rouz edit (Claude)

							bool isHeavy = w->m_eWeaponType >= WEAPONTYPE_GOLFCLUB && w->m_eWeaponType <= WEAPONTYPE_KATANA && w->m_eWeaponType != WEAPONTYPE_HAMMER;

							if (PHYS(shooterPed)->m_fDamageImpulse == 0.0f)
							{
								PHYS(shooterPed)->m_pDamageEntity = (CEntity*)victimPed; // rouz edit (Claude)
								Entity_RegisterReference((CEntity*)victimPed, &PHYS(shooterPed)->m_pDamageEntity);
							}

							damageEntityRegistered = 3;
							if (PED(victimPed)->bInVehicle)
							{
								CVehicle *victimVeh = PED(victimPed)->m_pMyVehicle;
								if (victimVeh)
								{
									if ((VEH(victimVeh)->m_vehType == VEHICLE_TYPE_BIKE))
									{
										CBike *victimBike = (CBike*)victimVeh;
										Bike_KnockOffRider((CVehicle*)victimBike, w->m_eWeaponType, localDir, (CPed*)victimPed, false); // rouz edit (Claude)
										if (VEH(victimBike)->pDriver)
											Ped_ReactToAttack((CEntity*)VEH(victimBike)->pDriver, (CEntity*)shooterPed); // rouz edit (Claude)
										else
										{
											if (VEH(victimVeh)->pPassengers[0])
												Ped_ReactToAttack((CEntity*)VEH(victimVeh)->pPassengers[0], (CEntity*)shooterPed); // rouz edit (Claude)
										}
										continue;
									}
								}
							}

							if ( !Ped_DyingOrDead((CPed*)victimPed) )
								Ped_ReactToAttack((CEntity*)victimPed, (CEntity*)shooterPed); // rouz edit (Claude)

							uint8 hitLevel = HITLEVEL_HIGH;
							if ( isHeavy && ((PED(victimPed)->m_nPedState == PED_FALL || PED(victimPed)->m_nPedState == PED_DIE || PED(victimPed)->m_nPedState == PED_DEAD) || PED(victimPed)->m_nWaitState == WAITSTATE_SUN_BATHE_IDLE))
								hitLevel = HITLEVEL_GROUND;

							Ped_StartFightDefend((CEntity*)victimPed, localDir, hitLevel, 10); // rouz edit (Claude)

							if ( !Ped_DyingOrDead((CPed*)victimPed) )
							{
								if ( Ped_IsPlayer((CEntity*)shooterPed) && isHeavy && anim2Playing )
									Ped_InflictDamage((CEntity*)victimPed, (CEntity*)shooterPed, w->m_eWeaponType, 100.0f, PEDPIECE_TORSO, localDir); // rouz edit (Claude)
								else if ( Ped_IsPlayer((CEntity*)shooterPed) && PLAYER(shooterPed)->m_bAdrenalineActive )
									Ped_InflictDamage((CEntity*)victimPed, (CEntity*)shooterPed, w->m_eWeaponType, 3.5f*info->m_nDamage, PEDPIECE_TORSO, localDir); // rouz edit (Claude)
								else
								{
									if ( Ped_IsPlayer((CEntity*)victimPed) && isHeavy ) // wtf, it's not fair
										Ped_InflictDamage((CEntity*)victimPed, (CEntity*)shooterPed, w->m_eWeaponType, 2.0f*info->m_nDamage, PEDPIECE_TORSO, localDir); // rouz edit (Claude)
									else
										Ped_InflictDamage((CEntity*)victimPed, (CEntity*)shooterPed, w->m_eWeaponType, info->m_nDamage, PEDPIECE_TORSO, localDir); // rouz edit (Claude)
								}
							}

							if ( Game_nastyGame && Entity_IsOnScreen((CEntity*)victimPed) )
							{
								CVector dir = VScale(collisionDist, RecipSqrtScaled(1.0f, 10.0f * VMagSqr(collisionDist))); // rouz edit (ChatGPT)

								AddParticle(PARTICLE_BLOOD, bloodPos, dir, nil, 0.0f, 0, 0, 0, 0);
								AddParticle(PARTICLE_BLOOD, bloodPos, dir, nil, 0.0f, 0, 0, 0, 0);
								AddParticle(PARTICLE_BLOOD, bloodPos, dir, nil, 0.0f, 0, 0, 0, 0);

								if ( isHeavy )
								{
									dir.x += General_GetRandomNumberInRangeFloat(-0.05f, 0.05f);
									dir.y += General_GetRandomNumberInRangeFloat(-0.05f, 0.05f);
									AddParticle(PARTICLE_BLOOD, bloodPos, dir, nil, 0.0f, 0, 0, 0, 0);

									dir.x += General_GetRandomNumberInRangeFloat(-0.05f, 0.05f);
									dir.y += General_GetRandomNumberInRangeFloat(-0.05f, 0.05f);
									AddParticle(PARTICLE_BLOOD, bloodPos, dir, nil, 0.0f, 0, 0, 0, 0);
								}

								if (w->m_eWeaponType == WEAPONTYPE_CHAINSAW)
								{
									if (PED(victimPed)->m_nPedState != PED_DEAD && !(((*Timer_GetFrameCounter()) + 17) & 1)
										|| PED(victimPed)->m_nPedState == PED_DEAD && !(((*Timer_GetFrameCounter()) + 17) & 3))
									{
										AddParticle(PARTICLE_TEST, bloodPos, V3(0.0f, 0.0f, 0.0f), nil, 0.2f, 0, 0, 0, 0);
									}
									CVector newDir = dir; // rouz edit (Claude)
									newDir.z += 0.2f;
									AddParticle(PARTICLE_BLOOD_SMALL, bloodPos, newDir, nil, 0.0f, 0, 0, 0, 0);
									AddParticle(PARTICLE_BLOOD, bloodPos, newDir, nil, 0.0f, 0, 0, 0, 0);
									newDir.z = dir.z + 0.1f;
									AddParticle(PARTICLE_BLOOD, bloodPos, newDir, nil, 0.0f, 0, 0, 0, 0);
									newDir.x = 0.0f;
									newDir.y = 0.0f;
									newDir.z = 0.01f;
									AddParticle(PARTICLE_DEBRIS2, bloodPos, newDir, nil, 0.0f, 0, 0, 0, 0);

									CVector dropDir = V3(General_GetRandomNumberInRangeFloat(-0.15f, 0.15f), General_GetRandomNumberInRangeFloat(0.1f, 0.35f), 0.f);
									CVector dropPos = V3(General_GetRandomNumberInRangeFloat(SCREEN_STRETCH_X(50.0f), SCREEN_STRETCH_FROM_RIGHT(50.0f)),
										General_GetRandomNumberInRangeFloat(SCREEN_STRETCH_Y(50.0f), SCREEN_STRETCH_FROM_BOTTOM(50.0f)), 1.f);
									AddParticleColour(PARTICLE_BLOODDROP, dropPos, dropDir, nil, General_GetRandomNumberInRangeFloat(0.1f, 0.15f), 0, 0, General_GetRandomNumber() & 1, 0);

								}
								if (info->m_AnimToPlay == ASSOCGRP_KNIFE)
								{
									dir = VAdd(dir, VAdd(VScale(Up(shooterPed), 0.1f), VScale(Right(shooterPed), 0.05f))); // rouz edit (Claude)
									AddParticle(PARTICLE_BLOOD_SPURT, bloodPos, dir, nil, 0.0f, 0, 0, 0, 0);
									AddParticle(PARTICLE_BLOOD_SPURT, bloodPos, dir, nil, 0.0f, 0, 0, 0, 0);
									AddParticle(PARTICLE_BLOOD_SPURT, bloodPos, dir, nil, 0.0f, 0, 0, 0, 0);
								}
							}

							if ( !(PED(victimPed)->m_nPedState == PED_FALL || PED(victimPed)->m_nPedState == PED_DIE || PED(victimPed)->m_nPedState == PED_DEAD) )
							{
								if ( PED(victimPed)->m_fHealth > 0.0f
									&& (PED(victimPed)->m_fHealth < 30.0f && victimPedHealth > 30.0f ||
										(isHeavy || w->m_eWeaponType == WEAPONTYPE_BRASSKNUCKLE) && !Ped_IsPlayer((CEntity*)victimPed)) )
								{
									posOffset = V2Normalise(posOffset);
									PED(victimPed)->bIsStanding = false;
									if(w->m_eWeaponType == WEAPONTYPE_CHAINSAW)
										MoveForce(victimPed, V3(posOffset.x*-2.0f, posOffset.y*-2.0f, 2.0f));
									else
										MoveForce(victimPed, V3(posOffset.x*-5.0f, posOffset.y*-5.0f, 3.0f));

									if ( isHeavy && Ped_IsPlayer((CEntity*)victimPed) )
										Ped_SetFall((CPed*)victimPed, 3000, (AnimationId)(ANIM_STD_HIGHIMPACT_FRONT + localDir), false);
									else
										Ped_SetFall((CPed*)victimPed, 1500, (AnimationId)(ANIM_STD_HIGHIMPACT_FRONT + localDir), false);

									PED(shooterPed)->m_pSeekTarget = (CEntity*)victimPed; // rouz edit (Claude)
									Entity_RegisterReference((CEntity*)PED(shooterPed)->m_pSeekTarget, &PED(shooterPed)->m_pSeekTarget);
								}
							}
							else if ((PED(victimPed)->m_nPedState == PED_DIE) && !anim2Playing)
							{
								posOffset = V2Normalise(posOffset);
								PED(victimPed)->bIsStanding = false;
								if(w->m_eWeaponType == WEAPONTYPE_CHAINSAW)
									MoveForce(victimPed, V3(posOffset.x*-1.0f, posOffset.y*-1.0f, 1.0f));
								else
									MoveForce(victimPed, V3(posOffset.x*-5.0f, posOffset.y*-5.0f, 3.0f));
							}

							w->m_eWeaponState = WEAPONSTATE_MELEE_MADECONTACT;

							if (w->m_eWeaponType != WEAPONTYPE_KNIFE && w->m_eWeaponType != WEAPONTYPE_MACHETE
								&& w->m_eWeaponType != WEAPONTYPE_KATANA && w->m_eWeaponType != WEAPONTYPE_CHAINSAW) {

								if (PED(victimPed)->m_nPedType == PEDTYPE_COP)
									Events_RegisterEntity(EVENT_ASSAULT_POLICE, EVENT_ENTITY_PED, (CEntity*)victimPed, (CPed*)shooterPed, 2000); // rouz edit (Claude)
								else
									Events_RegisterEntity(EVENT_ASSAULT, EVENT_ENTITY_PED, (CEntity*)victimPed, (CPed*)shooterPed, 2000); // rouz edit (Claude)
							} else {
								if (PED(victimPed)->m_nPedType == PEDTYPE_COP)
									Events_RegisterEntity(EVENT_ASSAULT_NASTYWEAPON_POLICE, EVENT_ENTITY_PED, (CEntity*)victimPed, (CPed*)shooterPed, 2000); // rouz edit (Claude)
								else
									Events_RegisterEntity(EVENT_ASSAULT_NASTYWEAPON, EVENT_ENTITY_PED, (CEntity*)victimPed, (CPed*)shooterPed, 2000); // rouz edit (Claude)
							}
						}
					}
				}
			}
		}
	}
	CVehicle *nearVeh = (CVehicle*)World_TestSphereAgainstWorld(fireSource, info->m_fRadius, nil, false, true, false, false, false, false);
	if (nearVeh && (VEH(nearVeh)->m_vehType == VEHICLE_TYPE_CAR))
	{
		CAutomobile *nearCar = (CAutomobile*)nearVeh;
		w->m_eWeaponState = WEAPONSTATE_MELEE_MADECONTACT;
		if (shooterPed == (void*)FindPlayerPed())
		{
			if (Vehicle_IsLawEnforcementVehicle((CVehicle*)nearCar))
			{
				PlayerPed_SetWantedLevelNoDrop((CPlayerPed*)FindPlayerPed(), 1);
			}
			Events_RegisterEntity(EVENT_ASSAULT, EVENT_ENTITY_VEHICLE, (CEntity*)nearCar, (CPed*)shooterPed, 2000); // rouz edit (Claude)
		}
		float oldHealth = VEH(nearCar)->m_fHealth;
		if (w->m_eWeaponType == WEAPONTYPE_CHAINSAW)
		{
			for( int32 i=0; i<4; i++ )
			{
				AddParticle(PARTICLE_SPARK_SMALL, CVOf(gaTempSphereColPoints[0].point), V3(0.0f, 0.0f, 0.3f), nil, 0.0f, 0, 0, 0, 0);
				AddParticle(PARTICLE_SPARK, CVOf(gaTempSphereColPoints[0].point), VScale(CVOf(gaTempSphereColPoints[0].normal), 0.1f), nil, 0.0f, 0, 0, 0, 0); // rouz edit (Claude)
			}
		}
		if (w->m_eWeaponType == WEAPONTYPE_CHAINSAW)
		{
			Automobile_VehicleDamage((CEntity*)nearCar, info->m_nDamage * (0.00075f * VEH(nearCar)->pHandling->fMass), gaTempSphereColPoints[0].pieceB); // rouz edit (Claude)

			AddParticle(PARTICLE_HEATHAZE, CVOf(gaTempSphereColPoints[0].point), V3(0.0f, 0.0f, 0.0f), 0, 0.0f, 0, 0, 0, 0);
		}
		else
		{
			Automobile_VehicleDamage((CEntity*)nearCar, info->m_nDamage* (0.01f * VEH(nearCar)->pHandling->fMass), gaTempSphereColPoints[0].pieceB); // rouz edit (Claude)
		}
		if (VEH(nearCar)->m_fHealth < oldHealth)
		{
			VEH(nearCar)->m_nLastWeaponDamage = w->m_eWeaponType;
			VEH(nearCar)->m_pLastDamageEntity = (CEntity*)shooterPed; // rouz edit (Claude)
		}
		if (PHYS(shooterPed)->m_fDamageImpulse == 0.0f)
		{
			PHYS(shooterPed)->m_pDamageEntity = (CEntity*)nearCar; // rouz edit (Claude)
			Entity_RegisterReference((CEntity*)nearCar, &PHYS(shooterPed)->m_pDamageEntity);
		}
		damageEntityRegistered = 2;
		if (PedWeapon(FindPlayerPed()) == w && VEH(nearCar)->VehicleCreatedBy != MISSION_VEHICLE)
		{
			if (VEH(nearCar)->AutoPilot.m_nDrivingStyle != DRIVINGSTYLE_PLOUGH_THROUGH
				&& (General_GetRandomTrueFalse() || VEH(nearCar)->AutoPilot.m_nCarMission != MISSION_CRUISE))
			{
				int leaveCarDelay = 200;
				CPed *driver = VEH(nearCar)->pDriver;
				if (driver && PED(driver)->CharCreatedBy != MISSION_CHAR)
				{
					if (PED(driver)->m_pedStats->m_temper <= PED(driver)->m_pedStats->m_fear)
					{
						Ped_SetObjective((CPed*)driver, OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
					}
					else
					{
						Ped_SetObjectiveEntity((CPed*)driver, OBJECTIVE_KILL_CHAR_ON_FOOT, FindPlayerPed());
						PED(driver)->m_objectiveTimer = (*Timer_GetTimeInMilliseconds()) + 10000;
						PED(driver)->m_prevObjective = OBJECTIVE_KILL_CHAR_ON_FOOT;
					}
					PED(driver)->m_leaveCarTimer = (*Timer_GetTimeInMilliseconds()) + 200;
					leaveCarDelay = 400;
				}
				for (int j = 0; j < VEH(nearCar)->m_nNumPassengers; ++j)
				{
					CPed *passenger = VEH(nearCar)->pPassengers[j];
					if (passenger && PED(passenger)->CharCreatedBy != MISSION_CHAR)
					{
						Ped_SetObjective((CPed*)VEH(nearCar)->pPassengers[j], OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
						PED(passenger)->m_leaveCarTimer = (*Timer_GetTimeInMilliseconds()) + leaveCarDelay;
						leaveCarDelay += 200;
					}
				}
			}
			else
			{
				CPed *driver = VEH(nearCar)->pDriver;
				if (driver)
				{
					if (PED(driver)->m_objective != OBJECTIVE_LEAVE_CAR && PED(driver)->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT &&
						PED(driver)->m_objective != OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE)
					{
						if (VEH(nearCar)->AutoPilot.m_nDrivingStyle != DRIVINGSTYLE_PLOUGH_THROUGH)
							VEH(nearCar)->AutoPilot.m_nCruiseSpeed = VEH(nearCar)->AutoPilot.m_nCruiseSpeed * 1.5f;

						VEH(nearCar)->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_PLOUGH_THROUGH;
					}
				}
			}
		}
	}
	if (w->m_eWeaponType == WEAPONTYPE_CHAINSAW)
	{
		CEntity *nearStatic = (CEntity*)World_TestSphereAgainstWorld(fireSource, info->m_fRadius, nil, true, false, false, true, false, false);
		if (nearStatic)
		{
			for(int i=0; i < 4; i++) {
				AddParticle(PARTICLE_SPARK_SMALL, CVOf(gaTempSphereColPoints[0].point), V3(0.0f, 0.0f, 0.3f), 0, 0.0f, 0, 0, 0, 0);
				AddParticle(PARTICLE_SPARK, CVOf(gaTempSphereColPoints[0].point), VScale(CVOf(gaTempSphereColPoints[0].normal), 0.1f), 0, 0.0f, 0, 0, 0, 0); // rouz edit (Claude)
			}

			AddParticle(PARTICLE_HEATHAZE, CVOf(gaTempSphereColPoints[0].point), V3(0.0f, 0.0f, 0.0f), 0, 0.0f, 0, 0, 0, 0);
			
			if (!damageEntityRegistered)
			{
				w->m_eWeaponState = WEAPONSTATE_MELEE_MADECONTACT;
				if (PHYS(shooterPed)->m_fDamageImpulse == 0.0f)
				{
					PHYS(shooterPed)->m_pDamageEntity = (CEntity*)nearStatic; // rouz edit (Claude)
					Entity_RegisterReference((CEntity*)nearStatic, &PHYS(shooterPed)->m_pDamageEntity);
				}
			}
			if ((ENT(nearStatic)->m_type == ENTITY_TYPE_OBJECT) && OBJ(nearStatic)->m_nCollisionDamageEffect >= DAMAGE_EFFECT_SMASH_COMPLETELY)
				Object_ObjectDamage((CObject*)nearStatic, 200.0f);
		}
	}

	return true;
}

bool
Weapon_FireInstantHit(CWeaponData *w, CEntity *shooter, CVector *fireSource)
{
	ASSERT(shooter!=nil);
	ASSERT(fireSource!=nil);

	CWeaponInfo *info = Weapon_GetInfo(w);

	CVector source, target;
	CColPoint point;
	CEntity *victim = nil;

	float heading = RADTODEG(VHeading(Forward(shooter)));
	float angle   = DEGTORAD(heading);

	// Delegate the direction to the C implementation
	float aheadXY[2];
	Weapon_AheadFromAngle(angle, aheadXY);
	CVector2D ahead = V2(aheadXY[0], aheadXY[1]);

	CVector vel = MOVESPEED(shooter);
	int32 shooterMoving = false;
	if ( Abs(vel.x) > 0.0f && Abs(vel.y) > 0.0f )
		shooterMoving = true;

	if ( shooter == (void*)FindPlayerPed() )
	{
		static float prev_heading = 0.0f;
		prev_heading = PED(shooter)->m_fRotationCur;
		(void)prev_heading; // rouz edit (Claude)
	}

	if ( (ENT(shooter)->m_type == ENTITY_TYPE_PED) && PED(shooter)->m_pPointGunAt )
	{
		CPed *shooterPed = (CPed *)shooter;
		if ( PED(shooterPed)->m_pedIK.m_flags & PEDIK_GUN_POINTED_SUCCESSFULLY )
		{
			int32 accuracy   = PED(shooterPed)->m_wepAccuracy;
			int32 inaccuracy = 100-accuracy;

			CPed *threatAttack = (CPed*)PED(shooterPed)->m_pPointGunAt;
			if ( (ENT(threatAttack)->m_type == ENTITY_TYPE_PED) )
			{
				PedIK_GetComponentPosition(&PED(threatAttack)->m_pedIK, (RwV3d*)&target, PED_MID); // rouz edit (Claude)
				Ped_ReactToPointGun((CEntity*)threatAttack, (CEntity*)shooter); // rouz edit (Claude)
			}
			else
				target = EntityPos(threatAttack);

			target = VSub(target, *fireSource); // rouz edit (Claude)
			// Delegate the distance with a minimum to the C implementation
			float distToTarget = Weapon_ThreatTargetDistance(VMag(target));
			target = VScale(target, info->m_fRange / distToTarget); // rouz edit (Claude)
			target = VAdd(target, *fireSource); // rouz edit (Claude)

			if (shooter == (void*)FindPlayerPed() && inaccuracy != 0.f)
			{
				// Delegate the inaccuracy of the player to the C implementation
				float newInaccuracy = Weapon_PlayerInaccuracy(fPlayerAimScale, PLAYER(FindPlayerPed())->m_fAttackButtonCounter, inaccuracy, fPlayerAimScaleDist, distToTarget, PED(FindPlayerPed())->bIsDucking);

				target.x += General_GetRandomNumberInRangeFloat(-0.15f, 0.15f) * newInaccuracy;
				target.y += General_GetRandomNumberInRangeFloat(-0.15f, 0.15f) * newInaccuracy;
				target.z += General_GetRandomNumberInRangeFloat(-0.2f, 0.2f) * newInaccuracy;
				PLAYER(FindPlayerPed())->m_fAttackButtonCounter += info->m_nDamage * 0.04f;
			}
			else if (inaccuracy > 0.f)
			{
				if (threatAttack == (void*)FindPlayerPed())
				{
					// Delegate the widening of the inaccuracy to the C implementation
					inaccuracy = Weapon_SpeedInaccuracy(inaccuracy, VMag(MOVESPEED(FindPlayerPed()))); // rouz edit (Claude)
				}
				target.x += General_GetRandomNumberInRangeFloat(-0.2f, 0.2f) * inaccuracy;
				target.y += General_GetRandomNumberInRangeFloat(-0.2f, 0.2f) * inaccuracy;
				target.z += General_GetRandomNumberInRangeFloat(-0.1f, 0.1f) * inaccuracy;
			}

			if (shooter == (void*)FindPlayerPed())
				World_bIncludeDeadPeds = true;

			World_bIncludeBikers = true;
			Weapon_ProcessLineOfSight(fireSource, &target, &point, &victim, w->m_eWeaponType, shooter, true, true, true, true, true, false, false); // rouz edit (Claude)
			World_bIncludeDeadPeds = false;
			World_bIncludeBikers = false;
		}
		else
		{
			target.x = info->m_fRange;
			target.y = 0.0f;
			target.z = 0.0f;

			Ped_TransformToNode((CPed*)shooterPed, &target, PED_HANDR);

			World_bIncludeBikers = true;
			Weapon_ProcessLineOfSight(fireSource, &target, &point, &victim, w->m_eWeaponType, shooter, true, true, true, true, true, false, false); // rouz edit (Claude)
			World_bIncludeBikers = false;
		}
#ifdef FIX_BUGS
		// fix muzzleflash rotation
		heading = General_GetAngleBetweenPoints(fireSource->x, fireSource->y, target.x, target.y); // rouz edit (Claude): source is never set in this branch, the shot starts at fireSource
		angle = DEGTORAD(heading);

		// Delegate the direction to the C implementation
		{
			float aheadXY[2];
			Weapon_AheadFromAngle(angle, aheadXY);
			ahead = V2(aheadXY[0], aheadXY[1]);
		}
#endif
	}
	else if ( shooter == (void*)FindPlayerPed() && Camera_Cam0Using3rdPersonMouseCam()  )
	{
#ifdef FREE_CAM
		if (Camera_GetFreeCam()) {
			CPlayerPed* shooterPed = (CPlayerPed*)shooter;
			Find3rdPersonCamTargetVectorFromCachedVectors(info->m_fRange, *fireSource, &source, &target, PLAYER(shooterPed)->m_cachedCamSource, PLAYER(shooterPed)->m_cachedCamFront, PLAYER(shooterPed)->m_cachedCamUp); // rouz edit (Claude)

			if ((PED(shooterPed)->m_pedIK.m_flags & PEDIK_GUN_POINTED_SUCCESSFULLY) == 0) {
				target.x = info->m_fRange;
				target.y = 0.0f;
				target.z = 0.0f;

				Ped_TransformToNode((CPed*)shooterPed, &target, PED_HANDR);
			}
		} else
#endif
		{
			Camera_Find3rdPersonCamTargetVector(info->m_fRange, *fireSource, &source, &target);
		}

#ifdef FIX_BUGS
		// fix muzzleflash rotation
		heading = General_GetAngleBetweenPoints(source.x, source.y, target.x, target.y);
		angle = DEGTORAD(heading);

		// Delegate the direction to the C implementation
		{
			float aheadXY[2];
			Weapon_AheadFromAngle(angle, aheadXY);
			ahead = V2(aheadXY[0], aheadXY[1]);
		}
#endif
		World_bIncludeBikers = true;
		World_bIncludeDeadPeds = true;
		World_bIncludeCarTyres = true;
		Weapon_ProcessLineOfSight(&source, &target, &point, &victim, w->m_eWeaponType, shooter, true, true, true, true, true, false, false); // rouz edit (Claude)
		World_bIncludeBikers = false;
		World_bIncludeDeadPeds = false;
		World_bIncludeCarTyres = false;

		if (victim)
			Weapon_CheckForShootingVehicleOccupant(&victim, &point, w->m_eWeaponType, &source, &target); // rouz edit (Claude)

		int32 rotSpeed = 1;
		if ( w->m_eWeaponType == WEAPONTYPE_M4 )
			rotSpeed = 4;

		CVector bulletPos;
		if ( Heli_TestBulletCollision(&source, &target, &bulletPos, 4) )
		{
			for ( int32 i = 0; i < 16; i++ )
				AddParticle(PARTICLE_SPARK, bulletPos, V3(0.0f, 0.0f, 0.0f), nil, 0.0f, rotSpeed, 0, 0, 0);
		}
	}
	else
	{
		uint32 model = ENT(shooter)->m_modelIndex;
		if (model == MI_HUNTER || model == MI_SEASPAR || model == MI_SPARROW)
		{
			float inaccuracyMult = 0.6f;
			target = Forward(shooter);
			if (ENT(shooter)->m_status == STATUS_PLAYER)
			{
				target = VScale(target, info->m_fRange); // rouz edit (Claude)
				target = VAdd(target, *fireSource); // rouz edit (Claude)
				Weapon_DoDriveByAutoAiming((CEntity*)FindPlayerPed(), (CVehicle*)shooter, fireSource, &target); // rouz edit (Claude)
				target = VSub(target, *fireSource); // rouz edit (Claude)
				target = VNormalise(target);
				if (model == MI_SEASPAR || model == MI_SPARROW)
					inaccuracyMult = 0.1f;
				else
					inaccuracyMult = 0.3f;
			}
			target.x += General_GetRandomNumberInRangeFloat(-0.2f, 0.2f) * inaccuracyMult;
			target.y += General_GetRandomNumberInRangeFloat(-0.2f, 0.2f) * inaccuracyMult;
			target.z += General_GetRandomNumberInRangeFloat(-0.1f, 0.1f) * inaccuracyMult;

			target = VNormalise(target);
			target = VScale(target, info->m_fRange); // rouz edit (Claude)
			target = VAdd(target, *fireSource); // rouz edit (Claude)
			World_pIgnoreEntity = (CEntity*)shooter; // rouz edit (Claude)
			Weapon_ProcessLineOfSight(fireSource, &target, &point, &victim, w->m_eWeaponType, shooter, true, true, true, true, true, true, false); // rouz edit (Claude)
			World_pIgnoreEntity = nil;

			int32 rotSpeed = 1;
			if (w->m_eWeaponType == WEAPONTYPE_M4)
				rotSpeed = 4;

			CVector bulletPos;
			if (Heli_TestBulletCollision(fireSource, &target, &bulletPos, 4))
			{
				for (int32 i = 0; i < 16; i++)
					AddParticle(PARTICLE_SPARK, bulletPos, V3(0.0f, 0.0f, 0.0f), nil, 0.0f, rotSpeed, 0, 0, 0);
			}
		}
		else
		{
			float shooterHeading = RADTODEG(VHeading(Forward(shooter)));
			float shooterAngle = DEGTORAD(shooterHeading);

			// Delegate the direction to the C implementation
			float rotOffsetXY[2];
			Weapon_AheadFromAngle(shooterAngle, rotOffsetXY);
			CVector2D rotOffset = V2(rotOffsetXY[0], rotOffsetXY[1]);

			target = *fireSource;
			target.x += rotOffset.x * info->m_fRange;
			target.y += rotOffset.y * info->m_fRange;

			Particle_HandleShootableBirdsStuff(shooter, &*fireSource);
			if ((ENT(shooter)->m_type == ENTITY_TYPE_PED) && PED(shooter)->bDoomAim && (shooter != (void*)FindPlayerPed() || !WeaponInfo_IsFlagSet(info,WEAPONFLAG_CANAIM)))
			{
				Weapon_DoDoomAiming(shooter, fireSource, &target);
			}

			World_bIncludeBikers = true;
			Weapon_ProcessLineOfSight(fireSource, &target, &point, &victim, w->m_eWeaponType, shooter, true, true, true, true, true, false, false); // rouz edit (Claude)
			World_bIncludeBikers = false;

			int32 rotSpeed = 1;
			if (w->m_eWeaponType == WEAPONTYPE_M4)
				rotSpeed = 4;

			CVector bulletPos;
			if (Heli_TestBulletCollision(fireSource, &target, &bulletPos, 4))
			{
				for (int32 i = 0; i < 16; i++)
					AddParticle(PARTICLE_SPARK, bulletPos, V3(0.0f, 0.0f, 0.0f), nil, 0.0f, rotSpeed, 0, 0, 0);
			}
		}
	}

	if ( (ENT(shooter)->m_type == ENTITY_TYPE_PED) && victim)
	{
		if ((void*)victim == (void*)PED(shooter)->m_leader) // rouz edit (Claude)
			return false;

		if ((ENT(victim)->m_type == ENTITY_TYPE_PED) && Ped_IsGangMember((CPed*)shooter) && !PedLogic_CanBeDamagedByThisGangMember(PED(victim), PED((CPed*)shooter)->m_nPedType)) // rouz edit (Claude)
			return false;
	}

	if ((ENT(shooter)->m_type == ENTITY_TYPE_PED))
		Events_RegisterEntity(EVENT_GUNSHOT, EVENT_ENTITY_PED, (CEntity*)shooter, (CPed*)shooter, 1000); // rouz edit (Claude)
	else if ((ENT(shooter)->m_type == ENTITY_TYPE_VEHICLE) && VEH(shooter)->pDriver)
		Events_RegisterEntity(EVENT_GUNSHOT, EVENT_ENTITY_VEHICLE, (CEntity*)shooter, (CPed*)VEH(shooter)->pDriver, 1000); // rouz edit (Claude)

	if ( shooter == (void*)FindPlayerPed() )
	{
		if ( !((*Timer_GetFrameCounter()) & 3) )
			Weapon_MakePedsJumpAtShot((CPhysical*)shooter, fireSource, &target);
	}

	switch ( w->m_eWeaponType )
	{
		case WEAPONTYPE_M4:
		case WEAPONTYPE_RUGER:
		case WEAPONTYPE_M60:
		case WEAPONTYPE_MINIGUN:
		case WEAPONTYPE_HELICANNON:
		{
			static uint8 counter = 0;

			if ( info->m_nFiringRate >= 50 || !(++counter & 1) )
			{
#ifdef FIX_BUGS
				AddGunFlashBigGunsV(*fireSource, target);
#else
				AddGunFlashBigGunsV(*fireSource, *fireSource + target);
#endif

				CVector gunshellPos = *fireSource;
				gunshellPos = VSub(gunshellPos, V3(0.65f * ahead.x, 0.65f * ahead.y, 0.0f)); // rouz edit (Claude)
				CVector dir = VCross(V3(ahead.x, ahead.y, 0.0f), V3(0.0f, 0.0f, 5.0f));
				VNormalise2D(&dir); // rouz edit (Claude)
				Weapon_AddGunshell(w, shooter, gunshellPos, V2(dir.x, dir.y), 0.02f);
			}

			break;
		}

		case WEAPONTYPE_UZI:
		case WEAPONTYPE_TEC9:
		case WEAPONTYPE_SILENCED_INGRAM:
		case WEAPONTYPE_MP5:
		{
			// Enter the C point-light algorithm with the original owner expressions
			PointLights_AddLightLegacy(POINTLIGHTS_LIGHT_POINT,
					*fireSource, V3(0.0f, 0.0f, 0.0f), 5.0f,
					1.0f, 0.8f, 0.0f, POINTLIGHTS_FOG_NONE, false);

			CVector gunflashPos = *fireSource;

			if ( shooterMoving )
				gunflashPos = VAdd(gunflashPos, V3(1.5f * vel.x, 1.5f * vel.y, 0.0f)); // rouz edit (Claude)

			AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.07f, 0, 0, 0, 0);
			gunflashPos = VAdd(gunflashPos, V3(0.06f * ahead.x, 0.06f * ahead.y, 0.0f)); // rouz edit (Claude)
			AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.05f, 0, 0, 0, 0);
			gunflashPos = VAdd(gunflashPos, V3(0.04f * ahead.x, 0.04f * ahead.y, 0.0f)); // rouz edit (Claude)
			AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.04f, 0, 0, 0, 0);
			gunflashPos = VAdd(gunflashPos, V3(0.04f * ahead.x, 0.04f * ahead.y, 0.0f)); // rouz edit (Claude)
			AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.03f, 0, 0, 0, 0);
			gunflashPos = VAdd(gunflashPos, V3(0.03f * ahead.x, 0.03f * ahead.y, 0.0f)); // rouz edit (Claude)
			AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.03f, 0, 0, 0, 0);
			gunflashPos = VAdd(gunflashPos, V3(0.03f * ahead.x, 0.03f * ahead.y, 0.0f)); // rouz edit (Claude)
			AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.02f, 0, 0, 0, 0);
			gunflashPos = VAdd(gunflashPos, V3(0.02f * ahead.x, 0.02f * ahead.y, 0.0f)); // rouz edit (Claude)
			AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.01f, 0, 0, 0, 0);

			CVector gunsmokePos = *fireSource;
			float rnd = General_GetRandomNumberInRangeFloat(0.05f, 0.25f);
			AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, V3(ahead.x*rnd, ahead.y*rnd, 0.0f), nil, 0.0f, 0, 0, 0, 0);

			CVector gunshellPos = *fireSource;
			gunshellPos = VSub(gunshellPos, V3(0.2f * ahead.x, 0.2f * ahead.y, 0.0f)); // rouz edit (Claude)
			CVector dir = VCross(V3(ahead.x, ahead.y, 0.0f), V3(0.0f, 0.0f, 5.0f));
			VNormalise2D(&dir); // rouz edit (Claude)
			Weapon_AddGunshell(w, shooter, gunshellPos, V2(dir.x, dir.y), 0.015f);

			break;
		}

		case WEAPONTYPE_COLT45:
		case WEAPONTYPE_PYTHON:
		case WEAPONTYPE_SNIPERRIFLE:
		case WEAPONTYPE_LASERSCOPE:
		{
			// Enter the C point-light algorithm with the original owner expressions
			PointLights_AddLightLegacy(POINTLIGHTS_LIGHT_POINT,
					*fireSource, V3(0.0f, 0.0f, 0.0f), 5.0f,
					1.0f, 0.8f, 0.0f, POINTLIGHTS_FOG_NONE, false);

			CVector gunflashPos = *fireSource;

			if ( shooterMoving )
				gunflashPos = VAdd(gunflashPos, V3(1.5f * vel.x, 1.5f * vel.y, 0.0f)); // rouz edit (Claude)

			AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.06f, 0, 0, 0, 0);
			gunflashPos = VAdd(gunflashPos, V3(0.06f * ahead.x, 0.06f * ahead.y, 0.0f)); // rouz edit (Claude)
			AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.04f, 0, 0, 0, 0);
			gunflashPos = VAdd(gunflashPos, V3(0.04f * ahead.x, 0.04f * ahead.y, 0.0f)); // rouz edit (Claude)
			AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.02f, 0, 0, 0, 0);

			CVector gunsmokePos = *fireSource;
			AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, V3(ahead.x*0.10f, ahead.y*0.10f, 0.0f), nil, 0.005f, 0, 0, 0, 0);
			AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, V3(ahead.x*0.15f, ahead.y*0.15f, 0.0f), nil, 0.015f, 0, 0, 0, 0);
			AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, V3(ahead.x*0.20f, ahead.y*0.20f, 0.0f), nil, 0.025f, 0, 0, 0, 0);

			CVector gunshellPos = *fireSource;
			gunshellPos = VSub(gunshellPos, V3(0.2f * ahead.x, 0.2f * ahead.y, 0.0f)); // rouz edit (Claude)
			CVector dir = VCross(V3(ahead.x, ahead.y, 0.0f), V3(0.0f, 0.0f, 5.0f));
			VNormalise2D(&dir); // rouz edit (Claude)
			Weapon_AddGunshell(w, shooter, gunshellPos, V2(dir.x, dir.y), 0.015f);

			break;
		}
		default: break;
	}

	Weapon_DoBulletImpact(w, shooter, victim, fireSource, &target, &point, ahead);

	return true;
}

static void
AddGunFlashBigGunsV(CVector start, CVector end)
{
	// Enter the C point-light algorithm with the original owner expressions
	PointLights_AddLightLegacy(POINTLIGHTS_LIGHT_POINT,
		start, V3(0.0f, 0.0f, 0.0f), 5.0f,
		1.0f, 0.8f, 0.0f, POINTLIGHTS_FOG_NONE, false);
	CVector gunflashPos = start;

	CVector shootVec = VSub(end, start);

	// Wtf did you do there R*?
	shootVec = VNormalise(shootVec);
	CVector2D ahead = V2Of(shootVec); // rouz edit (Claude)
	ahead = V2Normalise(ahead);

	AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.08f, 0, 0, 0, 0);
	gunflashPos = VAdd(gunflashPos, V3(0.06f * ahead.x, 0.06f * ahead.y, 0.0f)); // rouz edit (Claude)
	AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.06f, 0, 0, 0, 0);
	gunflashPos = VAdd(gunflashPos, V3(0.06f * ahead.x, 0.06f * ahead.y, 0.0f)); // rouz edit (Claude)
	AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.06f, 0, 0, 0, 0);

	gunflashPos = start;
	gunflashPos = VAdd(gunflashPos, V3(-0.1f * ahead.x, -0.1f * ahead.y, 0.0f)); // rouz edit (Claude)
	gunflashPos.z += 0.04f;
	AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.04f, 0, 0, 0, 0);
	gunflashPos.z += 0.04f;
	AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.02f, 0, 0, 0, 0);
	gunflashPos.z += 0.03f;
	AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.02f, 0, 0, 0, 0);

	gunflashPos = start;
	gunflashPos = VAdd(gunflashPos, V3(-0.1f * ahead.x, -0.1f * ahead.y, 0.0f)); // rouz edit (Claude)
	gunflashPos.z -= 0.04f;
	AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.04f, 0, 0, 0, 0);
	gunflashPos.z -= 0.04f;
	AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.02f, 0, 0, 0, 0);
	gunflashPos.z -= 0.03f;
	AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.02f, 0, 0, 0, 0);

	CVector offset = VCross(V3(ahead.x, ahead.y, 0.0f), V3(0.0f, 0.0f, 5.0f));
	VNormalise2D(&offset); // rouz edit (Claude)

	gunflashPos = start;
	gunflashPos = VAdd(gunflashPos, V3(-0.1f * ahead.x, -0.1f * ahead.y, 0.0f)); // rouz edit (Claude)
	gunflashPos = VAdd(gunflashPos, V3(0.06f * offset.x, 0.06f * offset.y, 0.0f)); // rouz edit (Claude)
	AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.04f, 0, 0, 0, 0);
	gunflashPos = VAdd(gunflashPos, V3(0.04f * offset.x, 0.04f * offset.y, 0.0f)); // rouz edit (Claude)
	AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.03f, 0, 0, 0, 0);
	gunflashPos = VAdd(gunflashPos, V3(0.03f * offset.x, 0.03f * offset.y, 0.0f)); // rouz edit (Claude)
	AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.02f, 0, 0, 0, 0);

	gunflashPos = start;
	gunflashPos = VAdd(gunflashPos, V3(-0.1f * ahead.x, -0.1f * ahead.y, 0.0f)); // rouz edit (Claude)
	gunflashPos = VSub(gunflashPos, V3(0.06f * offset.x, 0.06f * offset.y, 0.0f)); // rouz edit (Claude)
	AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.04f, 0, 0, 0, 0);
	gunflashPos = VSub(gunflashPos, V3(0.04f * offset.x, 0.04f * offset.y, 0.0f)); // rouz edit (Claude)
	AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.03f, 0, 0, 0, 0);
	gunflashPos = VSub(gunflashPos, V3(0.03f * offset.x, 0.03f * offset.y, 0.0f)); // rouz edit (Claude)
	AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.02f, 0, 0, 0, 0);

	CVector gunsmokePos = start;
	float rnd = General_GetRandomNumberInRangeFloat(0.05f, 0.25f);
	AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, V3(ahead.x * rnd, ahead.y * rnd, 0.0f), nil, 0.0f, 0, 0, 0, 0);
}

void
Weapon_AddGunshell(CWeaponData *w, CEntity *shooter, CVector source, CVector2D direction, float size) // rouz edit (Claude)
{
	ASSERT(shooter!=nil);

	if ( shooter == nil)
		return;

	CVector dir = V3(direction.x*0.05f, direction.y*0.05f, General_GetRandomNumberInRangeFloat(0.02f, 0.08f));

	static CVector prevEntityPosition = { 0.0f, 0.0f, 0.0f }; // rouz edit (Claude)
	CVector entityPosition = EntityPos(shooter);

	CVector diff = VSub(entityPosition, prevEntityPosition);

	if ( Abs(diff.x)+Abs(diff.y)+Abs(diff.z) > 1.5f )
	{
		prevEntityPosition = entityPosition;

		AddParticle(PARTICLE_GUNSHELL_FIRST, source, dir, nil, size, General_GetRandomNumberInRangeFloat(-20.0f, 20.0f), 0, 0, 0);
	}
	else
	{
		AddParticle(PARTICLE_GUNSHELL, source, dir, nil, size, General_GetRandomNumberInRangeFloat(-20.0f, 20.0f), 0, 0, 0);
	}
}


void
Weapon_DoBulletImpact(CWeaponData *w, CEntity *shooter, CEntity *victim,
		CVector *source, CVector *target, CColPoint *point, CVector2D ahead)
{
	ASSERT(shooter!=nil);
	ASSERT(source!=nil);
	ASSERT(target!=nil);
	ASSERT(point!=nil);

	CWeaponInfo *info = Weapon_GetInfo(w);

	if ( victim )
	{
		if (shooter)
		{
			if (shooter && (ENT(shooter)->m_type == ENTITY_TYPE_PED) && PED(shooter)->m_attachedTo == victim)
				return;

			if ((ENT(shooter)->m_type == ENTITY_TYPE_PED) && !Ped_IsPlayer((CEntity*)shooter))
			{
				CPed* shooterPed = (CPed*)shooter;
				CEntity* guyWePointGun = PED(shooterPed)->m_pPointGunAt;
				if (guyWePointGun)
				{
					if (victim != guyWePointGun)
					{
						float distWithAim = VMag(VSub(EntityPos(guyWePointGun), EntityPos(shooter)));
						float distWithBullet = VMag(VSub(CVOf(point->point), EntityPos(shooter)));
						if (distWithAim > 0.1f && distWithBullet > 0.1f)
						{
							// Normalize
							CVector aimDir = VScale(VSub(EntityPos(guyWePointGun), EntityPos(shooter)), (1.0f / distWithAim)); // rouz edit (Claude)
							CVector bulletDir = VScale(VSub(CVOf(point->point), EntityPos(shooter)), (1.0f / distWithBullet)); // rouz edit (Claude)

							float dotProd = VDot(aimDir, bulletDir);
							// Delegate the comparison of the bullet and the aim to the C implementation
							if (Weapon_BulletMatchesAim(dotProd, distWithBullet, distWithAim))
							{
								PED(shooterPed)->bObstacleShowedUpDuringKillObjective = false;
								PED(shooterPed)->m_shotTime = 0;
							}
							else
							{
								PED(shooterPed)->bObstacleShowedUpDuringKillObjective = true;
								PED(shooterPed)->m_shootTimer = 0;
								PED(shooterPed)->m_shotTime = (*Timer_GetTimeInMilliseconds());
								if (distWithAim < 10.0f)
									Ped_SetAttackTimer((CPed*)shooterPed, 1500);
								else
									Ped_SetAttackTimer((CPed*)shooterPed, 3000);
							}
						}
					}
				}
			}
		}
		Glass_WasGlassHitByBullet(victim, CVOf(point->point));

		CVector traceTarget = CVOf(point->point);
		// Enter the C bullet-trace algorithm with the original owner expressions
		BulletTraces_AddWeaponLegacy(source, &traceTarget, w->m_eWeaponType, shooter);

		if ((ENT(victim)->m_type == ENTITY_TYPE_PED) && (ENT(shooter)->m_type == ENTITY_TYPE_VEHICLE) && VEH(shooter)->pDriver)
			shooter = (CEntity*)VEH(shooter)->pDriver; // rouz edit (Claude)

		if ( (ENT(victim)->m_type == ENTITY_TYPE_PED) && (ENT(shooter)->m_type == ENTITY_TYPE_PED) &&
			(PED(shooter)->m_nPedType != PED(victim)->m_nPedType || PED(shooter)->m_nPedType == PEDTYPE_PLAYER2 ||
				!Ped_IsGangMember((CPed*)shooter) && PED(shooter)->m_nPedType != PEDTYPE_COP))
		{
			CPed *victimPed = (CPed *)victim;
			if ( !Ped_DyingOrDead((CPed*)victimPed) && victim != shooter )
			{
				CVector pos = EntityPos(victimPed);

				CVector2D posOffset = V2(source->x-pos.x, source->y-pos.y);
				int32 localDir = Ped_GetLocalDirection((CEntity*)victimPed, posOffset.x, posOffset.y); // rouz edit (Claude)

				Ped_ReactToAttack((CEntity*)victimPed, (CEntity*)shooter); // rouz edit (Claude)

				if ( !Ped_IsPedInControl((CEntity*)victimPed) || PED(victimPed)->bIsDucking )
				{
					Ped_InflictDamage((CEntity*)victimPed, (CEntity*)shooter, w->m_eWeaponType, info->m_nDamage, (ePedPieceTypes)point->pieceB, localDir); // rouz edit (Claude)
				}
				else
				{
					if ( PED(victimPed)->bCanBeShotInVehicle && (Weapon_IsShotgun(w->m_eWeaponType) ||
						(!Ped_IsPlayer((CEntity*)victimPed) && (w->m_eWeaponType == WEAPONTYPE_HELICANNON || w->m_eWeaponType == WEAPONTYPE_M60 || w->m_eWeaponType == WEAPONTYPE_PYTHON))))
					{
						posOffset = V2Normalise(posOffset);
						PED(victimPed)->bIsStanding = false;

						MoveForce(victimPed, V3(posOffset.x*-5.0f, posOffset.y*-5.0f, 5.0f));
						Ped_SetFall((CPed*)victimPed, 1500, (AnimationId)(ANIM_STD_HIGHIMPACT_FRONT + localDir), false);

						Ped_InflictDamage((CEntity*)victimPed, (CEntity*)shooter, w->m_eWeaponType, info->m_nDamage, (ePedPieceTypes)point->pieceB, localDir); // rouz edit (Claude)
					}
					else
					{
						if ( Ped_IsPlayer((CEntity*)victimPed) )
						{
							CPlayerPed *victimPlayer = (CPlayerPed *)victimPed;
							if ( PLAYER(victimPlayer)->m_nHitAnimDelayTimer < (*Timer_GetTimeInMilliseconds()) && PED(victimPed)->m_nPedState != PED_DRIVING )
							{
								Ped_ClearAttackByRemovingAnim((CEntity*)victimPed);

								// Use the complete C animation manager at the original call boundary
								CAnimBlendAssociation *asoc = AnimManager_AddAnimation(((RpClump*)ENT(victimPed)->m_rwObject), ASSOCGRP_STD, (AnimationId)(ANIM_STD_HITBYGUN_FRONT + localDir));
								ASSERT(asoc!=nil);

								asoc->blendAmount = 0.0f;
								asoc->blendDelta  = 8.0f;

								if ( w->m_eWeaponType == WEAPONTYPE_M4 )
									PLAYER(victimPlayer)->m_nHitAnimDelayTimer = (*Timer_GetTimeInMilliseconds()) + 2500;
								else
									PLAYER(victimPlayer)->m_nHitAnimDelayTimer = (*Timer_GetTimeInMilliseconds()) + 1000;
							}
						}
						else
						{
							Ped_ClearAttackByRemovingAnim((CEntity*)victimPed);

							// Use the complete C animation manager at the original call boundary
							CAnimBlendAssociation *asoc = AnimManager_AddAnimation(((RpClump*)ENT(victimPed)->m_rwObject), ASSOCGRP_STD, (AnimationId)(ANIM_STD_HITBYGUN_FRONT + localDir));
							ASSERT(asoc!=nil);

							asoc->blendAmount = 0.0f;
							asoc->blendDelta  = 8.0f;
						}

						Ped_InflictDamage((CEntity*)victimPed, (CEntity*)shooter, w->m_eWeaponType, info->m_nDamage, (ePedPieceTypes)point->pieceB, localDir); // rouz edit (Claude)
					}
				}

				if ( PED(victimPed)->m_nPedType == PEDTYPE_COP )
					Events_RegisterEntity(EVENT_SHOOT_COP, EVENT_ENTITY_PED, (CEntity*)victim, (CPed*)shooter, 10000); // rouz edit (Claude)
				else
					Events_RegisterEntity(EVENT_SHOOT_PED, EVENT_ENTITY_PED, (CEntity*)victim, (CPed*)shooter, 10000); // rouz edit (Claude)

				if ( Game_nastyGame )
				{
					uint8 bloodAmount = 8;
					if ( Weapon_IsShotgun(w->m_eWeaponType) || w->m_eWeaponType == WEAPONTYPE_HELICANNON )
						bloodAmount = 32;

					CVector dir = VScale(VSub(CVOf(point->point), EntityPos(victim)), 0.01f); // rouz edit (Claude)
					dir.z = 0.01f;

					if ( Entity_IsOnScreen((CEntity*)victimPed) )
					{
						for ( uint8 i = 0; i < bloodAmount; i++ )
							AddParticle(PARTICLE_BLOOD_SMALL, CVOf(point->point), dir, nil, 0.0f, 0, 0, 0, 0);
					}

					if (w->m_eWeaponType == WEAPONTYPE_MINIGUN)
					{
						AddParticle(PARTICLE_TEST, CVOf(point->point), V3(0.f, 0.f, 0.f), nil, 0.f, 0, 0, 0, 0);
						AddParticle(PARTICLE_TEST, VAdd(CVOf(point->point), V3(0.2f, -0.2f, 0.f)), V3(0.f, 0.f, 0.f), nil, 0.f, 0, 0, 0, 0); // rouz edit (Claude)
						AddParticle(PARTICLE_TEST, VAdd(CVOf(point->point), V3(-0.2f, 0.2f, 0.f)), V3(0.f, 0.f, 0.f), nil, 0.f, 0, 0, 0, 0); // rouz edit (Claude)
					}
				}
			}
			else
			{
				if ( Game_nastyGame )
				{
					CVector dir = VScale(VSub(CVOf(point->point), EntityPos(victim)), 0.01f); // rouz edit (Claude)
					dir.z = 0.01f;

					if ( Entity_IsOnScreen((CEntity*)victim) )
					{
						for ( int32 i = 0; i < 8; i++ )
							AddParticle(PARTICLE_BLOOD_SMALL, VAdd(CVOf(point->point), V3(0.0f, 0.0f, 0.15f)), dir, nil, 0.0f, 0, 0, 0, 0); // rouz edit (Claude)
					}

					if ( (PED(victimPed)->m_nPedState == PED_DEAD) )
					{
						CAnimBlendAssociation *asoc;
						// Use the complete C animation plugin API with explicit overload and render arguments
						if ( RpAnimBlendClumpGetFirstAssociationWithMask(((RpClump*)ENT(victimPed)->m_rwObject), ASSOC_FRONTAL) )
							// Use the complete C animation manager at the original call boundary
							asoc = AnimManager_BlendAnimation(((RpClump*)ENT(victimPed)->m_rwObject), ASSOCGRP_STD, ANIM_STD_HIT_FLOOR_FRONT, 8.0f);
						else
							// Use the complete C animation manager at the original call boundary
							asoc = AnimManager_BlendAnimation(((RpClump*)ENT(victimPed)->m_rwObject), ASSOCGRP_STD, ANIM_STD_HIT_FLOOR,   8.0f);

						if ( asoc )
						{
							// Use the complete C association at the original native operation boundary
							AnimAssociation_SetCurrentTime(asoc,0.0f);
							asoc->flags |= ASSOC_RUNNING;
							asoc->flags &= ~ASSOC_FADEOUTWHENDONE;
						}
					}
				}
			}
		}
		else
		{
			switch ( ENT(victim)->m_type )
			{
				case ENTITY_TYPE_BUILDING:
				{
					for ( int32 i = 0; i < 16; i++ )
						AddParticle(PARTICLE_SPARK, CVOf(point->point), VScale(CVOf(point->normal), 0.05f), nil, 0.0f, 0, 0, 0, 0); // rouz edit (Claude)

#ifndef FIX_BUGS
					CVector dist = CVOf(point->point) - (*source);
					float distMagnitude = VMag(dist);
					CVector smokePos = CVOf(point->point) - Weapon_WallSmokeBackOff(distMagnitude) * dist / distMagnitude;
#else
				    CVector smokePos = CVOf(point->point);
#endif // !FIX_BUGS

					smokePos.x += General_GetRandomNumberInRangeFloat(-0.2f, 0.2f);
					smokePos.y += General_GetRandomNumberInRangeFloat(-0.2f, 0.2f);
					smokePos.z += General_GetRandomNumberInRangeFloat(-0.2f, 0.2f);

					AddParticle(PARTICLE_BULLETHIT_SMOKE, smokePos, V3(0.0f, 0.0f, 0.0f), nil, 0.0f, 0, 0, 0, 0);

					break;
				}
				case ENTITY_TYPE_VEHICLE:
				{
					if (point->pieceB >= CAR_PIECE_WHEEL_LF && point->pieceB <= CAR_PIECE_WHEEL_RR) {
						Vehicle_BurstTyre((CVehicle*)victim, point->pieceB, true);

						for (int32 i = 0; i < 4; i++)
							AddParticle(PARTICLE_BULLETHIT_SMOKE, CVOf(point->point), VScale(CVOf(point->normal), 0.05f), nil, 0.0f, 0, 0, 0, 0); // rouz edit (Claude)
					}
					else
					{
						Vehicle_InflictDamage((CVehicle*)victim, (CEntity*)shooter, w->m_eWeaponType, info->m_nDamage); // rouz edit (Claude)

						for (int32 i = 0; i < 16; i++)
							AddParticle(PARTICLE_SPARK, CVOf(point->point), VScale(CVOf(point->normal), 0.05f), nil, 0.0f, 0, 0, 0, 0); // rouz edit (Claude)

#ifndef FIX_BUGS
						CVector dist = CVOf(point->point) - (*source);
						CVector offset = dist - Weapon_EffectBackOff(VMag(dist), 0.5f) * V3(ahead.x, ahead.y, 0.0f);
						CVector smokePos = VAdd(*source, offset);
#else
						CVector smokePos = CVOf(point->point);
#endif

						AddParticle(PARTICLE_BULLETHIT_SMOKE, smokePos, V3(0.0f, 0.0f, 0.0f), nil, 0.0f, 0, 0, 0, 0);
					}


					if ( (ENT(shooter)->m_type == ENTITY_TYPE_PED) )
					{
						CPed *shooterPed = (CPed *)shooter;

						if ( PED(shooterPed)->bNotAllowedToDuck )
						{
							if ( PED(shooterPed)->bKindaStayInSamePlace && victim != PED(shooterPed)->m_pPointGunAt )
							{
								PED(shooterPed)->bKindaStayInSamePlace = false;
								PED(shooterPed)->m_duckAndCoverTimer   = (*Timer_GetTimeInMilliseconds()) + 15000;
							}
						}
					}

					break;
				}
				case ENTITY_TYPE_OBJECT:
				{
					for ( int32 i = 0; i < 8; i++ )
						AddParticle(PARTICLE_SPARK, CVOf(point->point), VScale(CVOf(point->normal), 0.05f), nil, 0.0f, 0, 0, 0, 0); // rouz edit (Claude)

					CObject *victimObject = (CObject *)victim;

					if ( !PHYS(victimObject)->bInfiniteMass && OBJ(victimObject)->m_fCollisionDamageMultiplier < 99.9f)
					{
						bool notStatic = !Entity_GetIsStatic(ENT(victimObject));
						if (notStatic && OBJ(victimObject)->m_fUprootLimit <= 0.0f)
						{
							ENT(victimObject)->bIsStatic = false; // rouz edit (Claude)
							Physical_AddToMovingListImpl((CEntity*)victimObject); // rouz edit (Claude)
						}

						notStatic = !Entity_GetIsStatic(ENT(victimObject));
						if (!notStatic)
						{
							CVector moveForce = VScale(CVOf(point->normal), -4.0f); // rouz edit (Claude)
							MoveForce(victimObject, V3(moveForce.x, moveForce.y, moveForce.z));
						}
					} else if (OBJ(victimObject)->m_nCollisionDamageEffect >= DAMAGE_EFFECT_SMASH_COMPLETELY) {
						Object_ObjectDamage((CObject*)victimObject, 50.f);
					}

					break;
				}
				default: break;
			}
		}

		switch ( ENT(victim)->m_type )
		{
			case ENTITY_TYPE_BUILDING:
			{
				{
					// Evaluate the game position once before passing its components to C
					const CVector scriptPosition = CVOf(point->point);
					PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_1, scriptPosition.x, scriptPosition.y, scriptPosition.z);
				}
				break;
			}
			case ENTITY_TYPE_VEHICLE:
			{
				Stats_BulletsThatHit++;
				DMAudio_PlayOneShot(PHYS(victim)->m_audioEntityId, SOUND_WEAPON_HIT_VEHICLE, 1.0f);
				break;
			}
			case ENTITY_TYPE_PED:
			{
				Stats_BulletsThatHit++;
				DMAudio_PlayOneShot(PHYS(victim)->m_audioEntityId, SOUND_WEAPON_HIT_PED, 1.0f);
				Ped_Say((CEntity*)victim, SOUND_PED_BULLET_HIT);
				break;
			}
			case ENTITY_TYPE_OBJECT:
			{
				Stats_BulletsThatHit++;
				{
					// Evaluate the game position once before passing its components to C
					const CVector scriptPosition = CVOf(point->point);
					PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_2, scriptPosition.x, scriptPosition.y, scriptPosition.z);
				}
				break;
			}
			case ENTITY_TYPE_DUMMY:
			{
				{
					// Evaluate the game position once before passing its components to C
					const CVector scriptPosition = CVOf(point->point);
					PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_3, scriptPosition.x, scriptPosition.y, scriptPosition.z);
				}
				break;
			}
			default: break;
		}
	}
	else
		// Enter the C bullet-trace algorithm with the original owner expressions
		BulletTraces_AddWeaponLegacy(source, target, w->m_eWeaponType, shooter);

	if ( shooter == (void*)FindPlayerPed() )
		Pad_StartShakeDistance(Pad_GetPad(0), 240, 128, MAT(FindPlayerPed())->px, MAT(FindPlayerPed())->py, MAT(FindPlayerPed())->pz); // rouz edit (Claude)

	Weapon_BlowUpExplosiveThings(victim);
}


bool
Weapon_FireShotgun(CWeaponData *w, CEntity *shooter, CVector *fireSource)
{
	ASSERT(shooter!=nil);
	ASSERT(fireSource!=nil);

	CWeaponInfo *info = Weapon_GetInfo(w);

	float heading = RADTODEG(VHeading(Forward(shooter)));
	float angle   = DEGTORAD(heading);

	// Delegate the direction to the C implementation
	float rotOffsetXY[2];
	Weapon_AheadFromAngle(angle, rotOffsetXY);
	CVector2D rotOffset = V2(rotOffsetXY[0], rotOffsetXY[1]);

	CVector gunflashPos = *fireSource;
	gunflashPos = VAdd(gunflashPos, V3(rotOffset.x * 0.1f, rotOffset.y * 0.1f, 0.0f)); // rouz edit (Claude)
	AddParticle(PARTICLE_GUNFLASH, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.0f, 0, 0, 0, 0);
	gunflashPos = VAdd(gunflashPos, V3(rotOffset.x * 0.1f, rotOffset.y * 0.1f, 0.0f)); // rouz edit (Claude)
	AddParticle(PARTICLE_GUNFLASH, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.15f, 0, 0, 0, 0);
	gunflashPos = VAdd(gunflashPos, V3(rotOffset.x * 0.1f, rotOffset.y * 0.1f, 0.0f)); // rouz edit (Claude)
	AddParticle(PARTICLE_GUNFLASH, gunflashPos, V3(0.0f, 0.0f, 0.0f), nil, 0.2f, 0, 0, 0, 0);
	AddParticle(PARTICLE_GUNFLASH, *fireSource, V3(0.0f, 0.0f, 0.0f), nil, 0.0f, 0, 0, 0, 0);

	CVector gunsmokePos = *fireSource;
	AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, V3(rotOffset.x*0.10f, rotOffset.y*0.10f, 0.0f), nil, 0.1f, 0, 0, 0, 0);
	AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, V3(rotOffset.x*0.15f, rotOffset.y*0.15f, 0.0f), nil, 0.1f, 0, 0, 0, 0);
	AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, V3(rotOffset.x*0.20f, rotOffset.y*0.20f, 0.0f), nil, 0.1f, 0, 0, 0, 0);
	AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, V3(rotOffset.x*0.25f, rotOffset.y*0.25f, 0.0f), nil, 0.1f, 0, 0, 0, 0);

	Events_RegisterEntity(EVENT_GUNSHOT, EVENT_ENTITY_PED, (CEntity*)shooter, (CPed*)shooter, 1000); // rouz edit (Claude)

	// Enter the C point-light algorithm with the original owner expressions
	PointLights_AddLightLegacy(POINTLIGHTS_LIGHT_POINT, *fireSource, V3(0.0, 0.0, 0.0), 5.0f,
							1.0f, 0.8f, 0.0f, POINTLIGHTS_FOG_NONE, false);

	float shooterAngle;

	if ( (ENT(shooter)->m_type == ENTITY_TYPE_PED) && PED(shooter)->m_pPointGunAt != nil )
	{
		CEntity *threatAttack = PED(shooter)->m_pPointGunAt;
		shooterAngle = General_GetAngleBetweenPoints(MAT(threatAttack)->px, MAT(threatAttack)->py,
														(*fireSource).x, (*fireSource).y);
	}
	else
		shooterAngle = RADTODEG(VHeading(Forward(shooter)));

	int shootsAtOnce;
	int checkObstacleOnShootNo;
	float angleRange;
	switch (w->m_eWeaponType) {
		case WEAPONTYPE_SHOTGUN:
			angleRange = DEGTORAD(9.0f);
			checkObstacleOnShootNo = 1;
			shootsAtOnce = 3;
			break;
		case WEAPONTYPE_SPAS12_SHOTGUN:
			angleRange = DEGTORAD(6.0f);
			checkObstacleOnShootNo = 1;
			shootsAtOnce = 3;
			break;
		case WEAPONTYPE_STUBBY_SHOTGUN:
			angleRange = DEGTORAD(18.0f);
			checkObstacleOnShootNo = 2;
			shootsAtOnce = 5;
			break;
		default:
			break;
	}
	bool statUpdated = false;
	float halfAngleRange = angleRange / 2.f;
	float angleBetweenTwoShot = angleRange / (shootsAtOnce - 1.f);

	for ( int32 i = 0; i < shootsAtOnce; i++ )
	{
		float shootAngle = DEGTORAD(RADTODEG(halfAngleRange - angleBetweenTwoShot * i) + shooterAngle);
		// Delegate the direction to the C implementation
		float shootRotXY[2];
		Weapon_AheadFromAngle(shootAngle, shootRotXY);
		CVector2D shootRot = V2(shootRotXY[0], shootRotXY[1]);

		CVector source, target;
		CColPoint point;
		CEntity *victim;

		if ( shooter == (void*)FindPlayerPed() && Camera_Cam0Using3rdPersonMouseCam() )
		{
			CVector Left;
#ifdef FREE_CAM
			if (Camera_GetFreeCam()) {
				CPlayerPed* shooterPed = (CPlayerPed*)shooter;
				Find3rdPersonCamTargetVectorFromCachedVectors(1.0f, *fireSource, &source, &target, PLAYER(shooterPed)->m_cachedCamSource, PLAYER(shooterPed)->m_cachedCamFront, PLAYER(shooterPed)->m_cachedCamUp); // rouz edit (Claude)
				Left = VCross(PLAYER(shooterPed)->m_cachedCamFront, PLAYER(shooterPed)->m_cachedCamUp);
			}
			else
#endif
			{
				Camera_Find3rdPersonCamTargetVector(1.0f, *fireSource, &source, &target);
				Left = VCross((*Camera_GetActiveCamFrontPtr()), (*Camera_GetActiveCamUpPtr()));
			}

			float f = (i - (shootsAtOnce / 2)) * angleBetweenTwoShot;
			target = VSub(VAdd(VScale(Left, f), target), source); // rouz edit (Claude)
			target = VScale(target, info->m_fRange); // rouz edit (Claude)
			target = VAdd(target, source); // rouz edit (Claude)
			World_bIncludeCarTyres = true;
			World_bIncludeBikers = true;
			World_bIncludeDeadPeds = true;
			Weapon_ProcessLineOfSight(&source, &target, &point, &victim, w->m_eWeaponType, shooter, true, true, true, true, true, false, false); // rouz edit (Claude)
			World_bIncludeDeadPeds = false;
			World_bIncludeCarTyres = false;
		}
		else
		{
			target = *fireSource;
			target.x += shootRot.x * info->m_fRange;
			target.y += shootRot.y * info->m_fRange;

			if ( (ENT(shooter)->m_type == ENTITY_TYPE_PED) )
			{
				CPed *shooterPed = (CPed *)shooter;

				if ( PED(shooterPed)->m_pPointGunAt == nil )
					Weapon_DoDoomAiming(shooter, fireSource, &target);
				else
				{
					CVector pos;
					if ((ENT(PED(shooterPed)->m_pPointGunAt)->m_type == ENTITY_TYPE_PED)) {
						PedIK_GetComponentPosition(&PED(PED(shooterPed)->m_pPointGunAt)->m_pedIK, (RwV3d*)&pos, PED_MID); // rouz edit (Claude)
					} else {
						pos = EntityPos(PED(shooterPed)->m_pPointGunAt); // rouz edit (Claude)
					}

					float distToTarget = VMag2D(VSub(pos, (*fireSource))); // rouz edit (Claude)
					target.z += info->m_fRange / distToTarget * (pos.z - target.z);
				}
			}
			if (shooter == (void*)FindPlayerPed())
				World_bIncludeDeadPeds = true;

			World_bIncludeBikers = true;
			Weapon_ProcessLineOfSight(fireSource, &target, &point, &victim, w->m_eWeaponType, shooter, true, true, true, true, true, false, false); // rouz edit (Claude)
			World_bIncludeDeadPeds = false;
		}
		World_bIncludeBikers = false;

		if ( victim )
		{
			Glass_WasGlassHitByBullet(victim, CVOf(point.point));
			Weapon_BlowUpExplosiveThings(victim);
			if (i == checkObstacleOnShootNo)
			{
				if (shooter)
				{
					if ((ENT(shooter)->m_type == ENTITY_TYPE_PED) && !Ped_IsPlayer((CEntity*)shooter))
					{
						CPed *shooterPed = (CPed*)shooter;
						CEntity *guyWePointGun = PED(shooterPed)->m_pPointGunAt;
						if (guyWePointGun)
						{
							if (victim != guyWePointGun)
							{
								float distWithAim = VMag(VSub(EntityPos(guyWePointGun), EntityPos(shooter)));
								float distWithBullet = VMag(VSub(CVOf(point.point), EntityPos(shooter)));
								if (distWithAim > 0.1f && distWithBullet > 0.1f)
								{
									// Normalize
									CVector aimDir = VScale(VSub(EntityPos(guyWePointGun), EntityPos(shooter)), (1.0f / distWithAim)); // rouz edit (Claude)
									CVector bulletDir = VScale(VSub(CVOf(point.point), EntityPos(shooter)), (1.0f / distWithBullet)); // rouz edit (Claude)

									float dotProd = VDot(aimDir, bulletDir);
									// Delegate the comparison of the bullet and the aim to the C implementation
									if (Weapon_BulletMatchesAim(dotProd, distWithBullet, distWithAim))
									{
										PED(shooterPed)->bObstacleShowedUpDuringKillObjective = false;
										PED(shooterPed)->m_shotTime = 0;
									}
									else
									{
										PED(shooterPed)->bObstacleShowedUpDuringKillObjective = true;
										PED(shooterPed)->m_shootTimer = 0;
										PED(shooterPed)->m_shotTime = (*Timer_GetTimeInMilliseconds());
										if (distWithAim < 10.0f)
											Ped_SetAttackTimer((CPed*)shooterPed, 1500);
										else
											Ped_SetAttackTimer((CPed*)shooterPed, 3000);
									}
								}
							}
						}
					}
				}
			}
			// Enter the C bullet-trace algorithm with the original owner expressions
			{
                // Keep the native endpoint alive through the legacy vector reader
                const CVector traceEnd=CVOf(point.point);
                BulletTraces_AddWeaponLegacy(fireSource,&traceEnd,w->m_eWeaponType,shooter);
            }

			if ( (ENT(victim)->m_type == ENTITY_TYPE_PED) )
			{
				CPed *victimPed = (CPed *)victim;
				if ( !Ped_DyingOrDead((CPed*)victimPed) && victim != shooter )
				{
					bool cantStandup = true;

					CVector pos = EntityPos(victimPed);

					CVector2D posOffset = V2((*fireSource).x-pos.x, (*fireSource).y-pos.y);
					int32 localDir = Ped_GetLocalDirection((CEntity*)victimPed, posOffset.x, posOffset.y); // rouz edit (Claude)

					Ped_ReactToAttack((CEntity*)victimPed, (CEntity*)FindPlayerPed()); // rouz edit (Claude)

					posOffset = V2Normalise(posOffset);

					if ( PED(victimPed)->m_getUpTimer > ((*Timer_GetTimeInMilliseconds()) - 3000) || 
						!PED(victimPed)->bCanBeShotInVehicle)
						cantStandup = false;

					if ( PED(victimPed)->bIsStanding && cantStandup )
					{
						PED(victimPed)->bIsStanding = false;

						MoveForce(victimPed, V3(posOffset.x*-6.0f, posOffset.y*-6.0f, 5.0f));
					}
					else
						MoveForce(victimPed, V3(posOffset.x*-2.0f, posOffset.y*-2.0f, 0.0f));

					if ( cantStandup )
						Ped_SetFall((CPed*)victimPed, 1500, (AnimationId)(ANIM_STD_HIGHIMPACT_FRONT + localDir), false);

					Ped_InflictDamage((CEntity*)victimPed, (CEntity*)shooter, w->m_eWeaponType, info->m_nDamage, (ePedPieceTypes)point.pieceB, localDir); // rouz edit (Claude)

					if ( PED(victimPed)->m_nPedType == PEDTYPE_COP )
						Events_RegisterEntity(EVENT_SHOOT_COP, EVENT_ENTITY_PED, (CEntity*)victim, (CPed*)shooter, 10000); // rouz edit (Claude)
					else
						Events_RegisterEntity(EVENT_SHOOT_PED, EVENT_ENTITY_PED, (CEntity*)victim, (CPed*)shooter, 10000); // rouz edit (Claude)

					if ( Game_nastyGame )
					{
						uint8 bloodAmount = 8;
						if ( Weapon_IsShotgun(w->m_eWeaponType) )
							bloodAmount = 32;

						CVector dir = VScale(VSub(CVOf(point.point), EntityPos(victim)), 0.01f); // rouz edit (Claude)
						dir.z = 0.01f;

						if ( Entity_IsOnScreen((CEntity*)victimPed) )
						{
							for ( uint8 i = 0; i < bloodAmount; i++ )
								AddParticle(PARTICLE_BLOOD_SMALL, CVOf(point.point), dir, nil, 0.0f, 0, 0, 0, 0);
						}
					}
				} else {
					if (Game_nastyGame)
					{
						CVector dir = VScale(VSub(CVOf(point.point), EntityPos(victim)), 0.01f); // rouz edit (Claude)
						dir.z = 0.01f;

						if (Entity_IsOnScreen((CEntity*)victimPed))
						{
							for (uint8 i = 0; i < 8; i++)
								AddParticle(PARTICLE_BLOOD_SMALL, VAdd(CVOf(point.point), V3(0.0f, 0.0f, 0.15f)), dir, nil, 0.0f, 0, 0, 0, 0); // rouz edit (Claude)
						}
						if ((PED(victimPed)->m_nPedState == PED_DEAD))
						{
							CAnimBlendAssociation *hitAssoc;
							// Use the complete C animation plugin API with explicit overload and render arguments
							if (RpAnimBlendClumpGetFirstAssociationWithMask(((RpClump*)ENT(victimPed)->m_rwObject), ASSOC_FRONTAL))
							{
								// Use the complete C animation manager at the original call boundary
								hitAssoc = AnimManager_BlendAnimation(((RpClump*)ENT(victimPed)->m_rwObject), ASSOCGRP_STD, ANIM_STD_HIT_FLOOR_FRONT, 8.0f);
							}
							else
							{
								// Use the complete C animation manager at the original call boundary
								hitAssoc = AnimManager_BlendAnimation(((RpClump*)ENT(victimPed)->m_rwObject), ASSOCGRP_STD, ANIM_STD_HIT_FLOOR, 8.0f);
							}
							if (hitAssoc)
							{
								// Use the complete C association at the original native operation boundary
								AnimAssociation_SetCurrentTime(hitAssoc,0.0f);
								// Use the complete C association at the original native operation boundary
								AnimAssociation_SetRun(hitAssoc);
								hitAssoc->flags &= ~ASSOC_DELETEFADEDOUT;
							}
						}
					}
				}
			}
			else
			{
				switch ( ENT(victim)->m_type )
				{
					case ENTITY_TYPE_VEHICLE:
					{
						if (point.pieceB >= CAR_PIECE_WHEEL_LF && point.pieceB <= CAR_PIECE_WHEEL_RR) {
							Vehicle_BurstTyre((CVehicle*)victim, point.pieceB, true);

							for (int32 i = 0; i < 4; i++)
								AddParticle(PARTICLE_BULLETHIT_SMOKE, CVOf(point.point), VScale(CVOf(point.normal), 0.05f), nil, 0.0f, 0, 0, 0, 0); // rouz edit (Claude)
						}
						else
						{
							Vehicle_InflictDamage((CVehicle*)victim, (CEntity*)shooter, w->m_eWeaponType, info->m_nDamage); // rouz edit (Claude)

							for (int32 i = 0; i < 16; i++)
								AddParticle(PARTICLE_SPARK, CVOf(point.point), VScale(CVOf(point.normal), 0.05f), nil, 0.0f, 0, 0, 0, 0); // rouz edit (Claude)

#ifndef FIX_BUGS
							CVector dist = CVOf(point.point) - (*fireSource);
							CVector offset = dist - Weapon_EffectBackOff(VMag(dist), 2.0f) * V3(shootRot.x, shootRot.y, 0.0f);
							CVector smokePos = VAdd(*fireSource, offset);
#else
							CVector smokePos = CVOf(point.point);
#endif

							AddParticle(PARTICLE_BULLETHIT_SMOKE, smokePos, V3(0.0f, 0.0f, 0.0f), nil, 0.0f, 0, 0, 0, 0);
						}
						break;
					}

					case ENTITY_TYPE_BUILDING:
					case ENTITY_TYPE_OBJECT:
					{
						for ( int32 i = 0; i < 16; i++ )
							AddParticle(PARTICLE_SPARK, CVOf(point.point), VScale(CVOf(point.normal), 0.05f), nil, 0.0f, 0, 0, 0, 0); // rouz edit (Claude)

#ifndef FIX_BUGS
						CVector dist = CVOf(point.point) - (*fireSource);
						CVector offset = dist - Weapon_EffectBackOff(VMag(dist), 2.0f) * V3(shootRot.x, shootRot.y, 0.0f);
					    CVector smokePos = VAdd(*fireSource, offset);
#else
					    CVector smokePos = CVOf(point.point);
#endif

						smokePos.x += General_GetRandomNumberInRangeFloat(-0.2f, 0.2f);
						smokePos.y += General_GetRandomNumberInRangeFloat(-0.2f, 0.2f);
						smokePos.z += General_GetRandomNumberInRangeFloat(-0.2f, 0.2f);

						AddParticle(PARTICLE_BULLETHIT_SMOKE, smokePos, V3(0.0f, 0.0f, 0.0f), nil, 0.0f, 0, 0, 0, 0);

						if ( (ENT(victim)->m_type == ENTITY_TYPE_OBJECT) )
						{
							CObject *victimObject = (CObject *)victim;

							if ( !PHYS(victimObject)->bInfiniteMass )
							{
								bool notStatic = !Entity_GetIsStatic(ENT(victimObject));
								if ( notStatic && OBJ(victimObject)->m_fUprootLimit <= 0.0f )
								{
									ENT(victimObject)->bIsStatic = false; // rouz edit (Claude)
									Physical_AddToMovingListImpl((CEntity*)victimObject); // rouz edit (Claude)
								}

								notStatic = !Entity_GetIsStatic(ENT(victimObject));
								if ( !notStatic )
								{
									CVector moveForce = VScale(CVOf(point.normal), -5.0f); // rouz edit (Claude)
									MoveForce(victimObject, V3(moveForce.x, moveForce.y, moveForce.z));
								}
							}
						}

						break;
					}
					default: break;
				}
			}

			switch ( ENT(victim)->m_type )
			{
				case ENTITY_TYPE_BUILDING:
				{
					{
						// Evaluate the game position once before passing its components to C
						const CVector scriptPosition = CVOf(point.point);
						PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_1, scriptPosition.x, scriptPosition.y, scriptPosition.z);
					}
					break;
				}
				case ENTITY_TYPE_VEHICLE:
				{
					if (!statUpdated) {
						Stats_BulletsThatHit++;
						statUpdated = true;
					}
					DMAudio_PlayOneShot(PHYS(victim)->m_audioEntityId, SOUND_WEAPON_HIT_VEHICLE, 1.0f);
					break;
				}
				case ENTITY_TYPE_PED:
				{
					if (!statUpdated) {
						Stats_BulletsThatHit++;
						statUpdated = true;
					}
					DMAudio_PlayOneShot(PHYS(victim)->m_audioEntityId, SOUND_WEAPON_HIT_PED, 1.0f);
					Ped_Say((CEntity*)victim, SOUND_PED_BULLET_HIT);
					break;
				}
				case ENTITY_TYPE_OBJECT:
				{
					if (!statUpdated) {
						Stats_BulletsThatHit++;
						statUpdated = true;
					}
					{
						// Evaluate the game position once before passing its components to C
						const CVector scriptPosition = CVOf(point.point);
						PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_2, scriptPosition.x, scriptPosition.y, scriptPosition.z);
					}
					break;
				}
				case ENTITY_TYPE_DUMMY:
				{
					{
						// Evaluate the game position once before passing its components to C
						const CVector scriptPosition = CVOf(point.point);
						PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_3, scriptPosition.x, scriptPosition.y, scriptPosition.z);
					}
					break;
				}
				default: break;
			}
		}
		else
		{
			// Delegate the end of the bullet trace to the C implementation
			const float fireSourceC[3] = { fireSource->x, fireSource->y, fireSource->z };
			const float targetC[3] = { target.x, target.y, target.z };
			float traceC[3];
			Weapon_TraceTarget(fireSourceC, targetC, info->m_fRange, traceC);
			CVector traceTarget = V3(traceC[0], traceC[1], traceC[2]);
			// Enter the C bullet-trace algorithm with the original owner expressions
			BulletTraces_AddWeaponLegacy(fireSource, &traceTarget, w->m_eWeaponType, shooter);
		}
	}

	if ( shooter == (void*)FindPlayerPed() )
		Pad_StartShakeDistance(Pad_GetPad(0), 240, 128, MAT(FindPlayerPed())->px, MAT(FindPlayerPed())->py, MAT(FindPlayerPed())->pz); // rouz edit (Claude)

	return true;
}

bool
Weapon_FireProjectile(CWeaponData *w, CEntity *shooter, CVector *fireSource, float power)
{
	ASSERT(shooter!=nil);
	ASSERT(fireSource!=nil);

	CVector source, target;
	eWeaponType projectileType = w->m_eWeaponType;

	if ( w->m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER )
	{
		source = *fireSource;
		projectileType = WEAPONTYPE_ROCKET;

		if ( (ENT(shooter)->m_type == ENTITY_TYPE_PED) && Ped_IsPlayer((CEntity*)shooter) )
		{
			int16 mode = Camera_GetActiveCamMode();
			if (!( mode == CAMERA_MODE_M16_1STPERSON
				|| mode == CAMERA_MODE_SNIPER
				|| mode == CAMERA_MODE_ROCKETLAUNCHER
				|| mode == CAMERA_MODE_M16_1STPERSON_RUNABOUT
				|| mode == CAMERA_MODE_SNIPER_RUNABOUT
				|| mode == CAMERA_MODE_ROCKETLAUNCHER_RUNABOUT) )
			{
				return false;
			}

			*fireSource = VAdd(*fireSource, (*Camera_GetActiveCamFrontPtr())); // rouz edit (Claude)
		}
		else
			*fireSource = VAdd(*fireSource, Forward(shooter)); // rouz edit (Claude)

		target = *fireSource;
	}
	else
	{
		float dot = VDot(VSub(*fireSource, EntityPos(shooter)), Forward(shooter)); // rouz edit (Claude)

		if ( dot < 0.3f )
			*fireSource = VAdd(*fireSource, VScale(Forward(shooter), (0.3f - dot))); // rouz edit (Claude)

		target = *fireSource;

		if ( target.z - MAT(shooter)->pz > 0.0f )
			target = VAdd(target, VScale(Forward(shooter), 0.6f)); // rouz edit (Claude)

		source = VSub(*fireSource, EntityPos(shooter)); // rouz edit (Claude)

		source = VSub(*fireSource, VScale(Forward(shooter), VDot(source, Forward(shooter)))); // rouz edit (Claude)
	}

	if ( !World_GetIsLineOfSightClearP(&source, &target, true, true, false, true, false, false, false) ) // rouz edit (Claude)
	{
		if ( w->m_eWeaponType != WEAPONTYPE_GRENADE )
			ProjectileInfo_RemoveNotAdd(shooter, projectileType, &(*fireSource));
		else
		{
			if ( (ENT(shooter)->m_type == ENTITY_TYPE_PED) )
			{
				source = VSub(EntityPos(shooter), Forward(shooter)); // rouz edit (Claude)
				source.z -= 0.4f;

				if ( !World_TestSphereAgainstWorld(source, 0.5f, nil, false, false, true, false, false, false) )
					ProjectileInfo_AddProjectile(shooter, WEAPONTYPE_GRENADE, &(source), 0.0f);
				else
					ProjectileInfo_RemoveNotAdd(shooter, WEAPONTYPE_GRENADE, &(*fireSource));
			}
		}
	}
	else
		ProjectileInfo_AddProjectile(shooter, projectileType, &(*fireSource), power);
	
			
	World_pIgnoreEntity = nil;
		
	if ( (ENT(shooter)->m_type == ENTITY_TYPE_PED) )
		Events_RegisterEntity(EVENT_GUNSHOT, EVENT_ENTITY_PED, (CEntity*)shooter, (CPed*)(CPed *)shooter, 1000); // rouz edit (Claude)
	else if ( (ENT(shooter)->m_type == ENTITY_TYPE_VEHICLE) && VEH(shooter)->pDriver )
		Events_RegisterEntity(EVENT_GUNSHOT, EVENT_ENTITY_VEHICLE, (CEntity*)shooter, (CPed*)VEH(shooter)->pDriver, 1000); // rouz edit (Claude)

	return true;
}

void
Weapon_GenerateFlameThrowerParticles(CVector pos, CVector dir)
{
	dir = VScale(dir, 0.7f); // rouz edit (Claude)
	AddParticle(PARTICLE_FIREBALL, pos, dir, nil, 0.0f, 0, 0, 0, 0);

	dir = VScale(dir, 0.7f); // rouz edit (Claude)
	AddParticle(PARTICLE_FIREBALL, pos, dir, nil, 0.0f, 0, 0, 0, 0);

	dir = VScale(dir, 0.7f); // rouz edit (Claude)
	AddParticle(PARTICLE_FIREBALL, pos, dir, nil, 0.0f, 0, 0, 0, 0);

	dir = VScale(dir, 0.7f); // rouz edit (Claude)
	AddParticle(PARTICLE_FIREBALL, pos, dir, nil, 0.0f, 0, 0, 0, 0);

	dir = VScale(dir, 0.7f); // rouz edit (Claude)
	AddParticle(PARTICLE_FIREBALL, pos, dir, nil, 0.0f, 0, 0, 0, 0);
}

bool
Weapon_FireAreaEffect(CWeaponData *w, CEntity *shooter, CVector *fireSource)
{
	ASSERT(shooter!=nil);
	ASSERT(fireSource!=nil);

	CWeaponInfo *info = Weapon_GetInfo(w);

	float heading = RADTODEG(VHeading(Forward(shooter)));

	CVector source;
	CVector target;
	CVector dir;

	if ( shooter == (void*)FindPlayerPed() && Camera_Cam0Using3rdPersonMouseCam() )
	{
#ifdef FREE_CAM
		if (Camera_GetFreeCam()) {
			CPlayerPed* shooterPed = (CPlayerPed*)shooter;
			Find3rdPersonCamTargetVectorFromCachedVectors(info->m_fRange, *fireSource, &source, &target, PLAYER(shooterPed)->m_cachedCamSource, PLAYER(shooterPed)->m_cachedCamFront, PLAYER(shooterPed)->m_cachedCamUp); // rouz edit (Claude)
		}
		else
#endif
		{
			Camera_Find3rdPersonCamTargetVector(info->m_fRange, *fireSource, &source, &target);
		}
		float norm = (1.0f / info->m_fRange);
		dir = VScale(VSub(target, source), norm); // rouz edit (Claude)
	}
	else
	{
		float angle = DEGTORAD(heading);
		// Delegate the direction of the shot to the C implementation
		float dirXY[2];
		Weapon_AngleOffset(angle, 0.5f, dirXY);
		dir         = V3(dirXY[0], dirXY[1], 0.0f);
		target = VAdd(*fireSource, dir); // rouz edit (Claude)
	}

	//+ rouz edit (Claude)
	// Register the shot with the shot info system
	{
		ShotInfoVector first = { fireSource->x, fireSource->y, fireSource->z }, last = { target.x, target.y, target.z };
		ShotInfo_AddShot(shooter, w->m_eWeaponType, first, last);
	}
	//- rouz edit (Claude)
	Weapon_GenerateFlameThrowerParticles(*fireSource, dir);
		
	if ( shooter == (CEntity *)FindPlayerPed() )
	{
		for ( int32 i = 0; i < PED(FindPlayerPed())->m_numNearPeds; i++ )
		{
			if ( PED(PED(FindPlayerPed())->m_nearPeds[i])->CharCreatedBy == RANDOM_CHAR )
			{
				if ( Ped_IsPedInControl((CEntity*)PED(FindPlayerPed())->m_nearPeds[i]) && PED(PED(FindPlayerPed())->m_nearPeds[i])->m_nPedState != PED_FLEE_ENTITY ) // rouz edit (Claude)
					Ped_SetFleeEntity((CEntity*)PED(FindPlayerPed())->m_nearPeds[i], (CEntity*)shooter, 10000); // rouz edit (Claude)
			}
		}
	}

	return true;
}

bool
Weapon_LaserScopeDot(CWeaponData *w, CVector *pOutPos, float *pOutSize)
{
	CWeaponInfo *info = Weapon_GetInfo(w);
	
	float range = info->m_fRange;
	
	CVector source, target;
	CEntity *foundEnt = nil;
	CColPoint foundCol;
	
	source = VAdd(VScale((*Camera_GetActiveCamFrontPtr()), 0.5f), (*Camera_GetActiveCamSourcePtr())); // rouz edit (Claude)
	target = (*Camera_GetActiveCamFrontPtr());
	target = VNormalise(target);
	target = VScale(target, range); // rouz edit (Claude)
	target = VAdd(target, source); // rouz edit (Claude)
	
	if ( World_ProcessLineOfSightP(&source, &target, &foundCol, &foundEnt, true, true, true, true, false, false, false, false) ) // rouz edit (Claude)
	{
		CVector pos = CVOf(foundCol.point);
		float sw, sh; // rouz edit (Claude)
		
		if ( Sprite_CalcScreenCoors(Sprite_VectorRef(&foundCol.point.x, &foundCol.point.y, &foundCol.point.z), Sprite_VectorOut(&pos.x, &pos.y, &pos.z), &sw, &sh, true) ) // rouz edit (Claude)
		{
			*pOutPos = pos;
			*pOutSize = sw * 0.05f; // rouz edit (Claude)
			
			Coronas_RegisterCoronaType((uintptr)w + 7, 128, 0, 0, 255, &pos, 1.2f, 50.0f, CORONA_TYPE_STAR, CORONA_FLARE_NONE, CORONA_REFLECTION_ON, CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, 0.0f); // rouz edit (Claude)
			
			return true;
		}
	}
		
	return false;
}

bool
Weapon_FireSniper(CWeaponData *w, CEntity *shooter)
{
	ASSERT(shooter!=nil);
	
	if ( (CEntity *)(void*)FindPlayerPed() == shooter )
	{
		int16 mode = Camera_GetActiveCamMode();
		if (!( mode == CAMERA_MODE_M16_1STPERSON
			|| mode == CAMERA_MODE_SNIPER
			|| mode == CAMERA_MODE_CAMERA
			|| mode == CAMERA_MODE_ROCKETLAUNCHER
			|| mode == CAMERA_MODE_M16_1STPERSON_RUNABOUT
			|| mode == CAMERA_MODE_SNIPER_RUNABOUT
			|| mode == CAMERA_MODE_ROCKETLAUNCHER_RUNABOUT) )
		{
			return false;
		}
	}

#ifdef SECUROM
	if (sniperPirateCheck){
		// if not pirated game
		// sniperPirateCheck = 0;
	}
#endif

#ifndef FIX_BUGS
	CWeaponInfo *info = Weapon_GetInfo(w); //unused
#endif


	CVector source = (*Camera_GetActiveCamSourcePtr());
	CVector dir    = (*Camera_GetActiveCamFrontPtr());

	if ( VDot(dir, V3(0.0f, -0.9894f, 0.145f)) > 0.997f )
		Coronas_MoonSize = (Coronas_MoonSize+1) & 7; // rouz edit (Claude)

	dir = VNormalise(dir);
	dir = VScale(dir, 16.0f); // rouz edit (Claude)

#ifdef SECUROM
	if (sniperPirateCheck) return true;
#endif

	// Call the standalone bullet operation
	// Copy the existing by-value vector arguments into C-style records
	BulletInfoVector bulletSource = { source.x, source.y, source.z };
	BulletInfoVector bulletDirection = { dir.x, dir.y, dir.z };
	BulletInfo_AddBullet(shooter, w->m_eWeaponType, bulletSource, bulletDirection);

	if ( shooter == (void*)FindPlayerPed() )
	{
		Pad_StartShakeDistance(Pad_GetPad(0), 240, 128, MAT(FindPlayerPed())->px, MAT(FindPlayerPed())->py, MAT(FindPlayerPed())->pz); // rouz edit (Claude)
			
		Particle_HandleShootableBirdsStuff(shooter, &source);

		Camera_CamShakeNoPos(0.2f);
	}

	if ( (ENT(shooter)->m_type == ENTITY_TYPE_PED) )
		Events_RegisterEntity(EVENT_GUNSHOT, EVENT_ENTITY_PED, (CEntity*)shooter, (CPed*)shooter, 1000); // rouz edit (Claude)
	else if ( (ENT(shooter)->m_type == ENTITY_TYPE_VEHICLE) && VEH(shooter)->pDriver )
		Events_RegisterEntity(EVENT_GUNSHOT, EVENT_ENTITY_VEHICLE, (CEntity*)shooter, (CPed*)VEH(shooter)->pDriver, 1000); // rouz edit (Claude)

	return true;
}

bool
Weapon_TakePhotograph(CWeaponData *w, CEntity *shooter)
{
	if ( Camera_GetActiveCamMode() == CAMERA_MODE_CAMERA )
	{
		SpecialFX_bSnapShotActive = true;
		SpecialFX_SnapShotFrames = 0;
		Stats_PhotosTaken++;
		Weapon_bPhotographHasBeenTaken = true;
		
				// Access raw storage through the C store or pool API
		for ( int32 i = CPool_GetSize(Pools_GetPedPool()) - 1; i >= 0; i--)
				{
						// Access raw storage through the C store or pool API
			CPed *ped = ((CPed*)CPool_GetSlot(Pools_GetPedPool(), i));
						if ( ped )
			{
				if (VMag(VSub(EntityPos(ped), (*Camera_GetPositionPtr()))) < 125.0f) // rouz edit (Claude)
				{
					CVector pedPos = EntityPos(ped);
					pedPos.z += 0.8f;
					
					CVector pos;
					float w, h;
					
					if ( Sprite_CalcScreenCoors(Sprite_VectorRef(&pedPos.x, &pedPos.y, &pedPos.z), Sprite_VectorOut(&pos.x, &pos.y, &pos.z), &w, &h, false) ) // rouz edit (Claude)
					{
						if (   SCREEN_WIDTH  * 0.1f < pos.x && SCREEN_WIDTH  * 0.9f > pos.x
							&& SCREEN_HEIGHT * 0.1f < pos.y && SCREEN_HEIGHT * 0.9f > pos.y )
						{
							CVector source, target;
							CEntity *foundEnt = nil;
							CColPoint foundCol;
	
							target = pedPos;
							source = VAdd(VScale(CamForward(), 2.0f), (*Camera_GetPositionPtr())); // rouz edit (Claude)
							
							if ( World_ProcessLineOfSightP(&source, &target, &foundCol, &foundEnt, true, true, true, true, true, true, false, false) ) // rouz edit (Claude)
							{
								if ( foundEnt != (CEntity*)ped )
									continue;
							}
							
							PED(ped)->bHasBeenPhotographed = true;
						}
					}
				}
			}
		}
		
		return true;
	}
	
	return false;
}

bool
Weapon_FireM16_1stPerson(CWeaponData *w, CEntity *shooter)
{
	ASSERT(shooter!=nil);

	int16 mode = Camera_GetActiveCamMode();

	if (!( mode == CAMERA_MODE_M16_1STPERSON
		|| mode == CAMERA_MODE_SNIPER
		|| mode == CAMERA_MODE_CAMERA
		|| mode == CAMERA_MODE_ROCKETLAUNCHER
		|| mode == CAMERA_MODE_M16_1STPERSON_RUNABOUT
		|| mode == CAMERA_MODE_SNIPER_RUNABOUT
		|| mode == CAMERA_MODE_ROCKETLAUNCHER_RUNABOUT
		|| mode == CAMERA_MODE_HELICANNON_1STPERSON) )
	{
		return false;
	}

	CWeaponInfo *info = Weapon_GetInfo(w);

	World_bIncludeCarTyres = true;
	World_bIncludeBikers   = true;

	CColPoint point;
	CEntity *victim;

	World_pIgnoreEntity = (CEntity*)shooter; // rouz edit (Claude)
	World_bIncludeDeadPeds = true;


	CVector source = (*Camera_GetActiveCamSourcePtr());
	CVector target = VAdd(VScale((*Camera_GetActiveCamFrontPtr()), info->m_fRange), source); // rouz edit (Claude)

	if (Weapon_ProcessLineOfSight(&source, &target, &point, &victim, w->m_eWeaponType, shooter, true, true, true, true, true, true, false)) { // rouz edit (Claude)
		Weapon_CheckForShootingVehicleOccupant(&victim, &point, w->m_eWeaponType, &source, &target); // rouz edit (Claude)
	}
	World_pIgnoreEntity = nil;
	World_bIncludeDeadPeds = false;
	World_bIncludeBikers = false;
	World_bIncludeCarTyres = false;

	CVector2D front = V2((*Camera_GetActiveCamFrontPtr()).x, (*Camera_GetActiveCamFrontPtr()).y);
	front = V2Normalise(front);

	Weapon_DoBulletImpact(w, shooter, victim, &source, &target, &point, front);

	CVector bulletPos;

	if ( Heli_TestBulletCollision(&source, &target, &bulletPos, (w->m_eWeaponType == WEAPONTYPE_M60 || w->m_eWeaponType == WEAPONTYPE_HELICANNON ? 20 : 4)) )
	{
		for ( int32 i = 0; i < 16; i++ )
			AddParticle(PARTICLE_SPARK, bulletPos, V3(0.0f, 0.0f, 0.0f), nil, 0.0f, 0, 0, 0, 0);
	}

	if ( shooter == (void*)FindPlayerPed() )
	{
		float mult;
		switch (w->m_eWeaponType) {
			case WEAPONTYPE_M4:
				mult = 0.0003f;
				break;
			case WEAPONTYPE_RUGER:
				mult = 0.00015f;
				break;
			case WEAPONTYPE_HELICANNON:
			case WEAPONTYPE_M60:
				mult = 0.0003f;
				break;
			default:
				mult = 0.0002f;
				break;
		}

		if (PED(FindPlayerPed())->bIsDucking || PED(FindPlayerPed())->m_attachedTo)
			mult *= 0.3f;

		//+ rouz edit (Claude)
		// Jolt the active camera angles, rolling the beta offset first
		float betaDelta = (float)((General_GetRandomNumber() & 127) - 64) * mult;
		float alphaDelta = (float)((General_GetRandomNumber() & 127) - 64) * mult;
		Camera_AddActiveCamBetaAlpha(betaDelta, alphaDelta);
		//- rouz edit (Claude)

		// Delegate the frequency of the shake to the C implementation
		uint8 shakeFreq = Weapon_ShakeFrequency(info->m_nFiringRate);
		Pad_StartShake(Pad_GetPad(0), 20000.0f * (*Timer_GetTimeStep()) / shakeFreq, shakeFreq); // rouz edit (Claude)
	}

	return true;
}

bool
Weapon_FireInstantHitFromCar(CWeaponData *w, CVehicle *shooter, bool left, bool right)
{
	CWeaponInfo *info = Weapon_GetInfo(w);

	VehicleModelInfoC *modelInfo = VMI(shooter); // rouz edit (Claude)
	
	CVector source, target;
	
	if ( (VEH(shooter)->m_vehType == VEHICLE_TYPE_BIKE) )
	{
		if ( VEH(shooter)->pDriver )
		{
			source = V3(info->m_vecFireOffset.x, info->m_vecFireOffset.y, info->m_vecFireOffset.z);
			
			Ped_TransformToNode((CPed*)VEH(shooter)->pDriver, &source, PED_HANDR);
			source = VAdd(source, VScale(MOVESPEED(shooter), (*Timer_GetTimeStep()))); // rouz edit (Claude)
			
			if ( left )
				target = VSub(source, VScale(Right(shooter), info->m_fRange)); // rouz edit (Claude)
			else if ( right )
				target = VAdd(source, VScale(Right(shooter), info->m_fRange)); // rouz edit (Claude)
			else
				target = VAdd(source, VScale(Forward(shooter), info->m_fRange)); // rouz edit (Claude)
				
		}
		else if ( left )
		{
			source = MatTimes(shooter, V3(-EntityColModel(shooter)->boundingBox.max.x + -0.25f,
													(float)(General_GetRandomNumber() & 255) * 0.001f + FrontSeatPosn(modelInfo).y - 0.05f,
													FrontSeatPosn(modelInfo).z + 0.63f)); // rouz edit (Claude)
			source = VAdd(source, VScale(MOVESPEED(shooter), (*Timer_GetTimeStep()))); // rouz edit (Claude)
	
	
			target = MatTimes(shooter, V3(-info->m_fRange,
														FrontSeatPosn(modelInfo).y,
														FrontSeatPosn(modelInfo).z + 0.6f)); // rouz edit (Claude)
		}
		else if ( right )
		{
			source = MatTimes(shooter, V3(EntityColModel(shooter)->boundingBox.max.x + 0.25f,
													(float)(General_GetRandomNumber() & 255) * 0.001f + FrontSeatPosn(modelInfo).y - 0.18f,
													FrontSeatPosn(modelInfo).z + 0.52f)); // rouz edit (Claude)
			source = VAdd(source, VScale(MOVESPEED(shooter), (*Timer_GetTimeStep()))); // rouz edit (Claude)
	
			target = MatTimes(shooter, V3(info->m_fRange,
														FrontSeatPosn(modelInfo).y,
														FrontSeatPosn(modelInfo).z + 0.5f)); // rouz edit (Claude)
		}
		else
		{
			source = MatTimes(shooter, V3((float)(General_GetRandomNumber() & 255) * 0.001f + -0.4f,
													FrontSeatPosn(modelInfo).y + EntityColModel(shooter)->boundingBox.max.y + 0.2f,
													FrontSeatPosn(modelInfo).z + 0.55f)); // rouz edit (Claude)
			source = VAdd(source, VScale(MOVESPEED(shooter), (*Timer_GetTimeStep()))); // rouz edit (Claude)
	
			target = MatTimes(shooter, V3(0.0f,
													info->m_fRange,
													FrontSeatPosn(modelInfo).z + 0.5f)); // rouz edit (Claude)
		}
	}
	else
	{
		if ( left )
			source = V3(info->m_vecFireOffset.x, info->m_vecFireOffset.y, info->m_vecFireOffset.z);
		else
		{
			source = VScale(V3(info->m_vecFireOffset.x, info->m_vecFireOffset.y, info->m_vecFireOffset.z), 1.8f); // rouz edit (Claude)
			source.z -= 0.1f;
		}
		
		Ped_TransformToNode((CPed*)VEH(shooter)->pDriver, &source, PED_HANDR);
		source = VAdd(source, VScale(MOVESPEED(shooter), (*Timer_GetTimeStep()))); // rouz edit (Claude)
		
		if ( left )
			target = VSub(source, VScale(Right(shooter), info->m_fRange)); // rouz edit (Claude)
		else
			target = VAdd(source, VScale(Right(shooter), info->m_fRange)); // rouz edit (Claude)
	}

	target = VAdd(target, V3((float)(General_GetRandomNumber()&255)*0.01f-1.28f,
						(float)(General_GetRandomNumber()&255)*0.01f-1.28f,
						(float)(General_GetRandomNumber()&255)*0.01f-1.28f)); // rouz edit (Claude)

	Weapon_DoDriveByAutoAiming((CEntity*)FindPlayerPed(), shooter, &source, &target); // rouz edit (Claude)

	Events_RegisterEntity(EVENT_GUNSHOT, EVENT_ENTITY_PED, (CEntity*)FindPlayerPed(), (CPed*)FindPlayerPed(), 1000); // rouz edit (Claude)

	if ( !Camera_GetLookingLRBFirstPerson() )
	{
		if ( !(VEH(shooter)->m_vehType == VEHICLE_TYPE_BIKE) )
			AddParticle(PARTICLE_GUNFLASH, source, V3(0.0f, 0.0f, 0.0f), nil, 0.0f, 0, 0, 0, 0);
		else
			AddParticle(PARTICLE_GUNFLASH_NOANIM, source, VScale(MOVESPEED(shooter), 1.4f), nil, 0.0f, 0, 0, 0, 0); // rouz edit (Claude)
	}
	else
		AddParticle(PARTICLE_GUNFLASH_NOANIM, source, VScale(MOVESPEED(shooter), 1.6f), nil, 0.18f, 0, 0, 0, 0); // rouz edit (Claude)

	Events_RegisterEntity(EVENT_GUNSHOT, EVENT_ENTITY_VEHICLE, (CEntity*)shooter, (CPed*)FindPlayerPed(), 1000); // rouz edit (Claude)

	// Enter the C point-light algorithm with the original owner expressions
	PointLights_AddLightLegacy(POINTLIGHTS_LIGHT_POINT, source, V3(0.0f, 0.0f, 0.0f), 5.0f,
		1.0f, 0.8f, 0.0f, POINTLIGHTS_FOG_NONE, false);

	CColPoint point;
	CEntity *victim;
	
	World_bIncludeBikers = true;
	World_pIgnoreEntity = (CEntity*)shooter; // rouz edit (Claude)  
	Weapon_ProcessLineOfSight(&source, &target, &point, &victim, w->m_eWeaponType, (CEntity*)shooter, true, true, true, true, true, true, false); // rouz edit (Claude)
	World_pIgnoreEntity = (CEntity*)NULL; // rouz edit (Claude)
	World_bIncludeBikers = false;

	if ( !((*Timer_GetFrameCounter()) & 3) )
		Weapon_MakePedsJumpAtShot((CPhysical*)shooter, &source, &target); // rouz edit (Claude)

	if ( victim )
	{
		CVector traceTarget = CVOf(point.point);
		// Enter the C bullet-trace algorithm with the original owner expressions
		BulletTraces_AddWeaponLegacy(&source, &traceTarget, w->m_eWeaponType, shooter);

		if ( (ENT(victim)->m_type == ENTITY_TYPE_PED) )
		{
			CPed *victimPed = (CPed*)victim;

			if ( !Ped_DyingOrDead((CPed*)victimPed) && victim != (CEntity *)shooter )
			{
				CVector pos = EntityPos(victimPed);

				CVector2D posOffset = V2(source.x-pos.x, source.y-pos.y);
				int32 localDir = Ped_GetLocalDirection((CEntity*)victimPed, posOffset.x, posOffset.y); // rouz edit (Claude)

				Ped_ReactToAttack((CEntity*)victimPed, (CEntity*)FindPlayerPed()); // rouz edit (Claude)
				Ped_ClearAttackByRemovingAnim((CEntity*)victimPed);

				// Use the complete C animation manager at the original call boundary
				CAnimBlendAssociation *asoc = AnimManager_AddAnimation(((RpClump*)ENT(victimPed)->m_rwObject), ASSOCGRP_STD, (AnimationId)(ANIM_STD_HITBYGUN_FRONT + localDir));
				ASSERT(asoc!=nil);
				asoc->blendAmount = 0.0f;
				asoc->blendDelta  = 8.0f;

				Ped_InflictDamage((CEntity*)victimPed, (CEntity*)shooter, WEAPONTYPE_UZI_DRIVEBY, 3*info->m_nDamage, (ePedPieceTypes)point.pieceB, localDir); // rouz edit (Claude)

				pos.z += 0.8f;

				if ( Entity_IsOnScreen((CEntity*)victimPed) )
				{
					if ( Game_nastyGame )
					{
						for ( int32 i = 0; i < 4; i++ )
						{
							CVector dir;
							dir.x = General_GetRandomNumberInRangeFloat(-0.1f, 0.1f);
							dir.y = General_GetRandomNumberInRangeFloat(-0.1f, 0.1f);
							dir.z = General_GetRandomNumberInRangeFloat(-0.1f, 0.1f);

							AddParticle(PARTICLE_BLOOD, pos, dir, nil, 0.0f, 0, 0, 0, 0);
						}
					}
				}

				if ( PED(victimPed)->m_nPedType == PEDTYPE_COP )
					Events_RegisterEntity(EVENT_SHOOT_COP, EVENT_ENTITY_PED, (CEntity*)victimPed, (CPed*)FindPlayerPed(), 10000); // rouz edit (Claude)
				else
					Events_RegisterEntity(EVENT_SHOOT_PED, EVENT_ENTITY_PED, (CEntity*)victimPed, (CPed*)FindPlayerPed(), 10000); // rouz edit (Claude)
			}
		}
		else if ( (ENT(victim)->m_type == ENTITY_TYPE_VEHICLE) )
			Vehicle_InflictDamage((CVehicle*)victim, (CEntity*)FindPlayerPed(), WEAPONTYPE_UZI_DRIVEBY, info->m_nDamage); // rouz edit (Claude)
		else
			Glass_WasGlassHitByBullet(victim, CVOf(point.point));

		switch ( ENT(victim)->m_type )
		{
			case ENTITY_TYPE_BUILDING:
			{
				{
					// Evaluate the game position once before passing its components to C
					const CVector scriptPosition = CVOf(point.point);
					PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_1, scriptPosition.x, scriptPosition.y, scriptPosition.z);
				}
				break;
			}
			case ENTITY_TYPE_VEHICLE:
			{
				DMAudio_PlayOneShot(PHYS(victim)->m_audioEntityId, SOUND_WEAPON_HIT_VEHICLE, 1.0f);
				break;
			}
			case ENTITY_TYPE_PED:
			{
				DMAudio_PlayOneShot(PHYS(victim)->m_audioEntityId, SOUND_WEAPON_HIT_PED, 1.0f);
				Ped_Say((CEntity*)victim, SOUND_PED_BULLET_HIT);
				break;
			}
			case ENTITY_TYPE_OBJECT:
			{
				{
					// Evaluate the game position once before passing its components to C
					const CVector scriptPosition = CVOf(point.point);
					PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_2, scriptPosition.x, scriptPosition.y, scriptPosition.z);
				}
				break;
			}
			case ENTITY_TYPE_DUMMY:
			{
				{
					// Evaluate the game position once before passing its components to C
					const CVector scriptPosition = CVOf(point.point);
					PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_3, scriptPosition.x, scriptPosition.y, scriptPosition.z);
				}
				break;
			}
			default: break;
		}
	}
	else
	{
		float norm = 30.0f/info->m_fRange;
		CVector traceTarget = VAdd(VScale(VSub(target, source), norm), source); // rouz edit (Claude)
		// Enter the C bullet-trace algorithm with the original owner expressions
		BulletTraces_AddWeaponLegacy(&source, &traceTarget, w->m_eWeaponType, shooter);
	}

	if ( shooter == FindPlayerVehicle() )
		Pad_StartShakeDistance(Pad_GetPad(0), 240, 128, MAT(FindPlayerVehicle())->px, MAT(FindPlayerVehicle())->py, MAT(FindPlayerVehicle())->pz); // rouz edit (Claude)

	return true;
}

void
Weapon_DoDoomAiming(CEntity *shooter, CVector *source, CVector *target)
{
	ASSERT(shooter!=nil);
	ASSERT(source!=nil);
	ASSERT(target !=nil);

#ifndef FIX_BUGS
	CEntity entity; // unused
#endif

	CPed *shooterPed = (CPed*)shooter;

	int16 lastEntity;
	CEntity *entities[16];
	World_FindObjectsInRangeP(source, VMag(VSub(*target, *source)), true, &lastEntity, 15, entities, false, true, true, false, false); // rouz edit (Claude)

	float closestEntityDist = 10000.0f;
	int16 closestEntity;

	for ( int32 i = 0; i < lastEntity; i++ )
	{
		CEntity *victim = entities[i];
		ASSERT(victim!=nil);

		if ( (CEntity*)shooterPed != victim && Ped_CanSeeEntity((CEntity*)shooterPed, victim, DEGTORAD(22.5f)) ) // rouz edit (Claude)
		{
			// Delegate the auto aiming formula to the C implementation
			if ( !WeaponLogic_AutoAimIgnoresStatus(ENT(victim)->m_status, true) )
			{
				float distToVictim   = VMag2D(VSub(EntityPos(shooterPed), EntityPos(victim))); // rouz edit (Claude)
				float distToVictimZ  = Abs(MAT(shooterPed)->pz-MAT(victim)->pz);

				if ( WeaponLogic_AutoAimWithinCone(1.5f, distToVictimZ, distToVictim) )
				{
					float entityDist = WeaponLogic_AutoAimDist(distToVictim, distToVictimZ);

					if ( entityDist < closestEntityDist )
					{
						closestEntityDist = entityDist;
						closestEntity = i;
					}
				}
			}
		}
	}

	CColPoint foundCol;
	CEntity *foundEnt;
	if (closestEntityDist < DOOMAUTOAIMING_MAXDIST
		&& !World_ProcessLineOfSightP(source, (CVector*)&MAT(entities[closestEntity])->px, &foundCol, &foundEnt, true, false, false, false, false, false, false, true)) // rouz edit (Claude)
	{
		CEntity *victim = entities[closestEntity];
		ASSERT(victim !=nil);

		float distToTarget = VMag2D(VSub(*target, *source));
		float distToSource = VMag2D(VSub(EntityPos(victim), *source));

		float victimZ = WeaponLogic_AutoAimVictimZ(MAT(victim)->pz, (ENT(victim)->m_type == ENTITY_TYPE_PED) && PED(victim)->bIsDucking);

		(*target).z = WeaponLogic_AutoAimTargetZ(distToTarget, distToSource, victimZ, (*source).z);
	}
}

void
Weapon_DoTankDoomAiming(CEntity *shooter, CEntity *driver, CVector *source, CVector *target)
{
	ASSERT(shooter!=nil);
	ASSERT(driver!=nil);
	ASSERT(source!=nil);
	ASSERT(target!=nil);

#ifndef FIX_BUGS
	CEntity entity; // unused
#endif

	int16 lastEntity;
	CEntity *entities[16];
	World_FindObjectsInRangeP(source, VMag(VSub(*target, *source)), true, &lastEntity, 15, entities, false, true, false, false, false); // rouz edit (Claude)

	float closestEntityDist = 10000.0f;
	int16 closestEntity;

	float normZ = (target->z - source->z) / VMag(VSub(*target, *source)); // rouz edit (Claude)

	for ( int32 i = 0; i < lastEntity; i++ )
	{
		CEntity *victim = entities[i];

		ASSERT(victim!=nil);

		if ( shooter != victim && driver != victim )
		{
			// Delegate the auto aiming formula to the C implementation
			if ( !WeaponLogic_AutoAimIgnoresStatus(ENT(victim)->m_status, false) )
			{
				if ( !((ENT(victim)->m_type == ENTITY_TYPE_VEHICLE) && ENT(victim)->bRenderScorched) )
				{
					float distToVictim  = VMag2D(VSub(EntityPos(shooter), EntityPos(victim))); // rouz edit (Claude)
					float distToVictimZ = Abs(MAT(shooter)->pz - (distToVictim*normZ + MAT(victim)->pz));

					if ( WeaponLogic_AutoAimWithinCone(3.0f, distToVictimZ, distToVictim) )
					{
						CVector tmp = V3(MAT(victim)->px, MAT(victim)->py, 0.0f);
						if ( CollisionTests_DistToLine(&source->x, &target->x, &tmp.x) < // rouz edit (Claude)
								 Entity_GetBoundRadius(ENT(victim))*3.0f ) // rouz edit (Claude)
						{
							float vehicleDist = WeaponLogic_AutoAimDist(distToVictim, distToVictimZ);
							if ( vehicleDist < closestEntityDist )
							{
								closestEntityDist = vehicleDist;
								closestEntity = i;
							}
						}
					}
				}
			}
		}
	}

	if ( closestEntityDist < DOOMAUTOAIMING_MAXDIST )
	{
		CEntity *victim = entities[closestEntity];
		ASSERT(victim!=nil);

		float distToTarget = VMag2D(VSub(*target, *source));
		float distToSource = VMag2D(VSub(EntityPos(victim), *source));

		(*target).z = WeaponLogic_AutoAimTargetZ(distToTarget, distToSource, 0.3f + MAT(victim)->pz, (*source).z);
	}
}


void
Weapon_DoDriveByAutoAiming(CEntity *driver, CVehicle *vehicle, CVector *source, CVector *target)
{
	ASSERT(driver!=nil);
	ASSERT(source!=nil);
	ASSERT(target!=nil);

#ifndef FIX_BUGS
	CEntity entity; // unused
#endif

	CPed *shooterPed = (CPed*)driver;
	(void)shooterPed; // rouz edit (Claude)

	int16 lastEntity;
	CEntity *peds[16];
	World_FindObjectsInRangeP(source, VMag(VSub(*target, *source)), true, &lastEntity, 15, peds, false, false, true, false, false); // rouz edit (Claude)

	float closestEntityDist = 10000.0f;
	int16 closestEntity;

	for ( int32 i = 0; i < lastEntity; i++ )
	{
		CPed *victim = (CPed*)peds[i];
		ASSERT(victim!=nil);

		if (driver != (CEntity*)victim && !Ped_DyingOrDead((CPed*)victim) && PED(victim)->m_attachedTo != (CEntity*)vehicle) // rouz edit (Claude)
		{
			float lineDist = CollisionTests_DistToLine(&source->x, &target->x, &MAT(victim)->px); // rouz edit (Claude)

			// Delegate the auto aiming formula to the C implementation
			uint32 model = ENT(vehicle)->m_modelIndex;
			float pedDist = WeaponLogic_DriveByPedDist(model == MI_HUNTER || model == MI_SEASPAR || model == MI_SPARROW, lineDist,
				VMag(VSub(EntityPos(victim), EntityPos(vehicle))), VMag(VSub(EntityPos(victim), EntityPos(driver))));

			if (VDot(VSub(*target, *source), VSub(EntityPos(victim), *source)) > 0.0f && pedDist < closestEntityDist) // rouz edit (Claude)
			{
				closestEntity = i;
				closestEntityDist = pedDist;
			}
		}
	}
	uint32 model = ENT(vehicle)->m_modelIndex;
	// Delegate the auto aiming formula to the C implementation
	float maxAimDistance = WeaponLogic_DriveByMaxAimDist(model == MI_HUNTER, model == MI_SEASPAR || model == MI_SPARROW,
		fHunterAimingAngle, fSeaSparrowAimingAngle, CAR_DRIVEBYAUTOAIMING_MAXDIST);

	if ( closestEntityDist < maxAimDistance )
	{
		CEntity *victim = peds[closestEntity];
		ASSERT(victim!=nil);

		float distToTarget = VMag(VSub(*source, *target));
		float distToSource = VMag(VSub(*source, EntityPos(victim)));
		*target = VAdd(VScale(VSub(EntityPos(victim), *source), (distToTarget / distToSource)), *source); // rouz edit (Claude)
	}
}

void
Weapon_ReloadWeapon(CWeaponData *w)
{
	// Delegate to the C implementation
	Weapon_Reload(w, Weapon_GetInfo(w)->m_nAmountofAmmunition);
}

void
Weapon_Update(CWeaponData *w, int32 audioEntity, CPed *pedToAdjustSound)
{
	CWeaponInfo *info = Weapon_GetInfo(w);

	switch ( w->m_eWeaponState )
	{
		case WEAPONSTATE_MELEE_MADECONTACT:
		{
			w->m_eWeaponState = WEAPONSTATE_READY;
			break;
		}

		case WEAPONSTATE_FIRING:
		{
			if ( Weapon_IsShotgun(w->m_eWeaponType) && AEHANDLE_IS_OK(audioEntity) )
			{
				// The pump sample is timed in C
				if ( Weapon_SampleDue(w->m_nTimer, WeaponInfo_ms_aReloadSampleTime[w->m_eWeaponType], Timer_GetPreviousTimeInMilliseconds(), (*Timer_GetTimeInMilliseconds())) )
					DMAudio_PlayOneShot(audioEntity, SOUND_WEAPON_RELOAD, 0.0f);
			}

			// The state change is decided in C, the pickups are removed here
			if ( Weapon_UpdateFiring(w, (*Timer_GetTimeInMilliseconds()), Weapon_GetInfo(w)->m_eWeaponFire == WEAPON_FIRE_MELEE) )
				Pickups_RemoveAllPickupsOfACertainWeaponGroupWithNoAmmo(w->m_eWeaponType);

			break;
		}

		case WEAPONSTATE_RELOADING:
		{
			if  ( AEHANDLE_IS_OK(audioEntity) && w->m_eWeaponType < WEAPONTYPE_TOTALWEAPONS)
			{
				CAnimBlendAssociation *reloadAssoc = nil;
				if (pedToAdjustSound) {
					if (PedGetReloadAnim(info) && (!World_Players[World_PlayerInFocus].m_bFastReload || !Ped_IsPlayer((CEntity*)pedToAdjustSound))) {
						reloadAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ENT(pedToAdjustSound)->m_rwObject), PedGetReloadAnim(info));
						if (!reloadAssoc) {
							reloadAssoc = RpAnimBlendClumpGetAssociation(((RpClump*)ENT(pedToAdjustSound)->m_rwObject), PedGetCrouchReloadAnim(info));
						}
					}
				}
				// Use the complete C association at the original native operation boundary
				if (reloadAssoc && AnimAssociation_IsRunning(reloadAssoc) && reloadAssoc->blendAmount > 0.2f) {
					float soundStart = Weapon_ReloadAnimSoundStart(info->m_AnimToPlay, fReloadAnimSampleFraction);
					// Use the complete C association at the original native operation boundary
					if (AnimAssociation_GetProgress(reloadAssoc) >= soundStart && (reloadAssoc->currentTime - reloadAssoc->timeStep) / reloadAssoc->hierarchy->totalLength < soundStart)
						DMAudio_PlayOneShot(audioEntity, SOUND_WEAPON_RELOAD, w->m_eWeaponType);
					// Use the complete C association at the original native operation boundary
					if ((*Timer_GetTimeInMilliseconds()) > w->m_nTimer && AnimAssociation_GetProgress(reloadAssoc) < 0.9f) {
						w->m_nTimer = (*Timer_GetTimeInMilliseconds());
					}
				} else {
					if (Weapon_SampleDue(w->m_nTimer, WeaponInfo_ms_aReloadSampleTime[w->m_eWeaponType], Timer_GetPreviousTimeInMilliseconds(), (*Timer_GetTimeInMilliseconds())))
						DMAudio_PlayOneShot(audioEntity, SOUND_WEAPON_RELOAD, w->m_eWeaponType);
				}
			}

			// Finish the reload in C
			Weapon_UpdateReloading(w, (*Timer_GetTimeInMilliseconds()), info->m_nAmountofAmmunition);

			break;
		}
		default: break;
	}
}

void
FireOneInstantHitRound(CVector *source, CVector *target, int32 damage)
{
	ASSERT(source!=nil);
	ASSERT(target!=nil);

	AddParticle(PARTICLE_GUNFLASH, *source, V3(0.0f, 0.0f, 0.0f), nil, 0.0f, 0, 0, 0, 0);

	// Enter the C point-light algorithm with the original owner expressions
	PointLights_AddLightLegacy(POINTLIGHTS_LIGHT_POINT,
		*source, V3(0.0f, 0.0f, 0.0f), 5.0f,
		1.0f, 0.8f, 0.0f, POINTLIGHTS_FOG_NONE, false);

	CColPoint point;
	CEntity *victim;
	World_ProcessLineOfSightP(source, target, &point, &victim, true, true, true, true, true, true, false, false); // rouz edit (Claude)

	AddParticle(PARTICLE_HELI_ATTACK, *source, VScale(VSub((*target), (*source)), 0.15f), nil, 0.0f, 0, 0, 0, 0); // rouz edit (Claude)

	if ( victim )
	{
		if ( (ENT(victim)->m_type == ENTITY_TYPE_PED) )
		{
			CPed *victimPed = (CPed *)victim;
			if ( !Ped_DyingOrDead((CPed*)victimPed) )
			{
				CVector pos = EntityPos(victimPed);

				CVector2D posOffset = V2((*source).x-pos.x, (*source).y-pos.y);
				int32 localDir = Ped_GetLocalDirection((CEntity*)victimPed, posOffset.x, posOffset.y); // rouz edit (Claude)

				Ped_ClearAttackByRemovingAnim((CEntity*)victimPed);

				// Use the complete C animation manager at the original call boundary
				CAnimBlendAssociation *asoc = AnimManager_AddAnimation(((RpClump*)ENT(victimPed)->m_rwObject), ASSOCGRP_STD, (AnimationId)(ANIM_STD_HITBYGUN_FRONT + localDir));
				ASSERT(asoc!=nil);
				asoc->blendAmount = 0.0f;
				asoc->blendDelta  = 8.0f;

				Ped_InflictDamage((CEntity*)victimPed, nil, WEAPONTYPE_UZI, damage, (ePedPieceTypes)point.pieceB, localDir);

				pos.z += 0.8f;

				if ( Entity_IsOnScreen((CEntity*)victimPed) )
				{
					if ( Game_nastyGame )
					{
						for ( int32 i = 0; i < 4; i++ )
						{
							CVector dir;
							dir.x = General_GetRandomNumberInRangeFloat(-0.1f, 0.1f);
							dir.y = General_GetRandomNumberInRangeFloat(-0.1f, 0.1f);
							dir.z = General_GetRandomNumberInRangeFloat(-0.1f, 0.1f);

							AddParticle(PARTICLE_BLOOD, pos, dir, nil, 0.0f, 0, 0, 0, 0);
						}
					}
				}
			}
		}
		else if ( (ENT(victim)->m_type == ENTITY_TYPE_VEHICLE) )
			Vehicle_InflictDamage((CVehicle*)victim, nil, WEAPONTYPE_UZI, damage); // rouz edit (Claude)
		//BUG ? no CGlass::WasGlassHitByBullet

		switch ( ENT(victim)->m_type )
		{
			case ENTITY_TYPE_BUILDING:
			{
				{
					// Evaluate the game position once before passing its components to C
					const CVector scriptPosition = CVOf(point.point);
					PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_1, scriptPosition.x, scriptPosition.y, scriptPosition.z);
				}
				AddParticle(PARTICLE_SMOKE, CVOf(point.point), V3(0.0f, 0.0f, 0.01f), nil, 0.0f, 0, 0, 0, 0);
				break;
			}
			case ENTITY_TYPE_VEHICLE:
			{
				Stats_BulletsThatHit++;
				DMAudio_PlayOneShot(PHYS(victim)->m_audioEntityId, SOUND_WEAPON_HIT_VEHICLE, 1.0f);
				break;
			}
			case ENTITY_TYPE_PED:
			{
				Stats_BulletsThatHit++;
				DMAudio_PlayOneShot(PHYS(victim)->m_audioEntityId, SOUND_WEAPON_HIT_PED, 1.0f);
				Ped_Say((CEntity*)victim, SOUND_PED_BULLET_HIT);
				break;
			}
			case ENTITY_TYPE_OBJECT:
			{
				Stats_BulletsThatHit++;
				{
					// Evaluate the game position once before passing its components to C
					const CVector scriptPosition = CVOf(point.point);
					PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_2, scriptPosition.x, scriptPosition.y, scriptPosition.z);
				}
				break;
			}
			case ENTITY_TYPE_DUMMY:
			{
				{
					// Evaluate the game position once before passing its components to C
					const CVector scriptPosition = CVOf(point.point);
					PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_3, scriptPosition.x, scriptPosition.y, scriptPosition.z);
				}
				break;
			}
			default: break;
		}
	}
	else
	{
		float waterLevel;
		if ( WaterLevel_GetWaterLevelXYZ((*target).x, (*target).y, (*target).z + 10.0f, &waterLevel, false) ) // rouz edit (Claude)
		{
			AddParticle(PARTICLE_BOAT_SPLASH, V3((*target).x, (*target).y, waterLevel), V3(0.0f, 0.0f, 0.01f), nil, 0.0f, 0, 0, 0, 0);
			{
				// Evaluate the game position once before passing its components to C
				const CVector scriptPosition = CVOf(point.point);
				PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_WATER, scriptPosition.x, scriptPosition.y, scriptPosition.z); // no sound(empty)
			}
		}
	}
}

bool
Weapon_IsTypeMelee(CWeaponData *w)
{
	return WeaponInfo_GetWeaponInfo(w->m_eWeaponType)->m_eWeaponFire == WEAPON_FIRE_MELEE;
}


void
Weapon_MakePedsJumpAtShot(CPhysical *shooter, CVector *source, CVector *target)
{
	ASSERT(shooter!=nil);
	ASSERT(source!=nil);
	ASSERT(target!=nil);

	// Delegate the box around the shot to the C implementation
	CVector boxMin;
	CVector boxMax;
	Weapon_ShotBox(source, target, &boxMin, &boxMax);

		// Access raw storage through the C store or pool API
	for ( int32 i = CPool_GetSize(Pools_GetPedPool()) - 1; i >= 0; i--)
		{
				// Access raw storage through the C store or pool API
		CPed *ped = ((CPed*)CPool_GetSlot(Pools_GetPedPool(), i));
		
		if ( ped )
		{
			if ( Weapon_PositionInBox((CVector*)&MAT(ped)->px, &boxMin, &boxMax) )
			{
				if ( ped != (void*)FindPlayerPed() && !((uint8)(ENT(ped)->m_randomSeed ^ General_GetRandomNumber()) & 31) )
					Ped_SetEvasiveDive((CPed*)ped, (CEntity*)shooter, 1);
			}
		}
	}
}

bool
Weapon_HitsGround(CWeaponData *w, CEntity *holder, CVector *fireSource, CEntity *aimingTo)
{
	ASSERT(holder!=nil);
	ASSERT(aimingTo!=nil);

	if (!(ENT(holder)->m_type == ENTITY_TYPE_PED) || !PED(holder)->m_pSeekTarget)
		return false;

	CWeaponInfo *info = Weapon_GetInfo(w);

	CVector adjustedOffset = V3(info->m_vecFireOffset.x, info->m_vecFireOffset.y, info->m_vecFireOffset.z);
	adjustedOffset.z += 0.6f;

	CVector source, target;
	CEntity *foundEnt = nil;
	CColPoint foundCol;

	if (fireSource)
		source = *fireSource;
	else
		source = MatTimes(holder, adjustedOffset); // rouz edit (Claude)

	CEntity *aimEntity = aimingTo ? aimingTo : PED(holder)->m_pSeekTarget;
	ASSERT(aimEntity!=nil);

	target = EntityPos(aimEntity);
	target.z += 0.6f;

	World_ProcessLineOfSightP(&source, &target, &foundCol, &foundEnt, true, false, false, false, false, false, false, false); // rouz edit (Claude)
	if (foundEnt && (ENT(foundEnt)->m_type == ENTITY_TYPE_BUILDING)) {
		// That was supposed to be Magnitude, according to leftover code in assembly
		float diff = (foundCol.point.z - source.z);
		if (diff < 0.0f && diff > -3.0f)
			return true;
	}

	return false;
}

void
Weapon_BlowUpExplosiveThings(CEntity *thing)
{
#ifdef FIX_BUGS
	if ( thing && (ENT(thing)->m_type == ENTITY_TYPE_OBJECT) )
#else
	if ( thing )
#endif
	{
		CObject *object = (CObject*)thing;
		int32 mi = ENT(object)->m_modelIndex;
		if ( IsExplosiveThingModel(mi) && !OBJ(object)->bHasBeenDamaged && (ENT(object)->m_type == ENTITY_TYPE_OBJECT) )
		{
			OBJ(object)->bHasBeenDamaged = true;

			{ CVector explPos = VAdd(EntityPos(object), V3(0.0f,0.0f,0.5f)); Explosion_AddNative((CEntity*)object, (CEntity*)FindPlayerPed(), EXPLOSION_BARREL, &explPos, COLLISION_POINT_REF(explPos), 100, true, -1.0f); }; // rouz edit (Claude) // rouz edit (Claude)

			if ( MI_EXPLODINGBARREL == mi )
				MOVESPEED(object).z += 0.55f;
			else
				MOVESPEED(object).z += 0.45f;

			MOVESPEED(object).x += (float)((General_GetRandomNumber()&255) - 128) * 0.0002f;
			MOVESPEED(object).y += (float)((General_GetRandomNumber()&255) - 128) * 0.0002f;

			if ( Entity_GetIsStatic(ENT(object)))
			{
				ENT(object)->bIsStatic = false; // rouz edit (Claude)
				Physical_AddToMovingListImpl((CEntity*)object); // rouz edit (Claude)
			}
		}
	}
}


bool
Ped_IsPedDoingDriveByShooting(CPed *ped) // rouz edit (Claude)
{
	//+ rouz edit (Claude)
#ifdef FIX_BUGS
	if ((void*)FindPlayerPed() == ped && WeaponInfo_GetWeaponInfo(PedWeapon(ped)->m_eWeaponType)->m_nWeaponSlot == WEAPONSLOT_SUBMACHINEGUN) {
#else
	if ((void*)FindPlayerPed() == ped && PedWeapon(ped)->m_eWeaponType == WEAPONTYPE_UZI) {
#endif
		// Looking left or right from the active cam
		if (Camera_GetActiveCamLookBits() & 3)
			return true;
	}
	//- rouz edit (Claude)
	return false;
}


bool
Weapon_ProcessLineOfSight(const CVector *point1, const CVector *point2, CColPoint *point, CEntity **entity, int32 type, CEntity *shooter, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough, bool ignoreSomeObjects) // rouz edit (Claude)
{
	return World_ProcessLineOfSightP(point1, point2, point, entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, false, ignoreSomeObjects, true); // rouz edit (Claude)
}


void
Weapon_CheckForShootingVehicleOccupant(CEntity **victim, CColPoint *point, int32 weapon, const CVector *source, const CVector *target) // rouz edit (Claude)
{
	if (!(ENT(*victim)->m_type == ENTITY_TYPE_VEHICLE)) // rouz edit (Claude)
		return;

	CColSphere headSphere;

	CVehicle *veh = (CVehicle*)*victim;
	CColPoint origPoint=ColPoint_CopyValue(*point);
	float radius = 1.0f;
	bool found = false;
	// Retain the line record at its original construction boundary
	CColLine shootLine;
	// Initialize the line at the former parameterized constructor boundary
	ColLine_Init(&shootLine,COLLISION_POINT_REF(*source),COLLISION_POINT_REF(*target)); // rouz edit (Claude)

	if (VEH(veh)->pDriver && PED(VEH(veh)->pDriver)->bCanBeShotInVehicle) {
		CVector pos = V3(0.f, 0.f, 0.f);
		Ped_TransformToNode((CPed*)VEH(veh)->pDriver, &pos, PED_HEAD);
		{
		    // Keep the native center expression alive at the former member-call boundary
		    CVector sphereCenter0 = VAdd(pos, V3(0.f, 0.f, 0.1f)); // rouz edit (Claude)
		    ColSphere_Set(&headSphere,0.2f,COLLISION_POINT_REF(sphereCenter0),0,PEDPIECE_HEAD);
		}
		if (CollisionProcess_ProcessLineSphere(&shootLine, &headSphere, point, &radius)) { // rouz edit (Claude)
			*victim = (CEntity*)VEH(veh)->pDriver; // rouz edit (Claude)
			found = true;
		}
	}

	for(int i = 0; i < ARRAY_SIZE(VEH(veh)->pPassengers); i++) {
		CPed *passenger = VEH(veh)->pPassengers[i];
		if (passenger && PED(passenger)->bCanBeShotInVehicle) {
			CVector pos = V3(0.f, 0.f, 0.f);
			Ped_TransformToNode((CPed*)passenger, &pos, PED_HEAD);
			{
			    // Keep the native center expression alive at the former member-call boundary
			    CVector sphereCenter1 = VAdd(pos, V3(0.f, 0.f, 0.1f)); // rouz edit (Claude)
			    ColSphere_Set(&headSphere,0.2f,COLLISION_POINT_REF(sphereCenter1),0,PEDPIECE_HEAD);
			}
			if (CollisionProcess_ProcessLineSphere(&shootLine, &headSphere, point, &radius)) { // rouz edit (Claude)
				*victim = (CEntity*)passenger; // rouz edit (Claude)
				found = true;
			}
		}
	}
	if ((VEH(veh)->m_vehType == VEHICLE_TYPE_CAR)) {
		CVector distVec = VSub(*target, *source); // rouz edit (Claude)
		if (VDot(distVec, Forward(veh)) < 0.0f && VDot(distVec, Up(veh)) <= 0.0f) {
			CColModel *colModel = EntityColModel(veh);
			if (colModel->numTriangles > 0) {
				bool passesGlass = false;
				CMatrix invVehMat;
				//+ rouz edit (Claude)
				MatrixMath_Invert(invVehMat.f, (const float (*)[4])MAT(veh)->f);
				shootLine.p0 = CVTo(MTimes(&invVehMat, CVOf(shootLine.p0)));
				shootLine.p1 = CVTo(MTimes(&invVehMat, CVOf(shootLine.p1)));
				//- rouz edit (Claude)
				Collision_CalculateTrianglePlanes(colModel);
				for (int i = 0; i < colModel->numTriangles; i++) {
					if (colModel->triangles[i].surface == SURFACE_GLASS &&
						CollisionTriangle_TestLineTriangle(&shootLine, colModel->vertices, &colModel->triangles[i], &colModel->trianglePlanes[i])) { // rouz edit (Claude)
						passesGlass = true;
						break;
					}
				}
				CAutomobile *car = (CAutomobile*)veh;

				// No need to damage windscreen if there isn't one.
				if (passesGlass && Damage_ProgressPanelDamage(&AUTO(car)->Damage, VEHPANEL_WINDSCREEN)) {
					if (Damage_GetPanelStatus(&AUTO(car)->Damage, VEHPANEL_WINDSCREEN) == PANEL_STATUS_SMASHED2)
						Damage_ProgressPanelDamage(&AUTO(car)->Damage, VEHPANEL_WINDSCREEN);

					Automobile_SetPanelDamage((CEntity*)car, CAR_WINDSCREEN, VEHPANEL_WINDSCREEN, true); // rouz edit (Claude)
					DMAudio_PlayOneShot(PHYS(veh)->m_audioEntityId, SOUND_CAR_WINDSHIELD_CRACK, 0.f);
				}
			}
		}
	}

	if (!found) {
		*victim = (CEntity*)veh; // rouz edit (Claude)
		ColPoint_Assign(&*point,&origPoint);
	}
}

#ifdef COMPATIBLE_SAVES
//+ rouz edit (Claude)
#define CopyFromBuf(buf, data) ReadSaveBuf(&(data), buf, sizeof(data));
#define CopyToBuf(buf, data) WriteSaveBuf(buf, &(data), sizeof(data));
void
Weapon_Save(CWeaponData *w, uint8 **buf)
{
	CopyToBuf(buf, w->m_eWeaponType);
	CopyToBuf(buf, w->m_eWeaponState);
	CopyToBuf(buf, w->m_nAmmoInClip);
	CopyToBuf(buf, w->m_nAmmoTotal);
	CopyToBuf(buf, w->m_nTimer);
	CopyToBuf(buf, w->m_bAddRotOffset);
	// Transfer save data through the C buffer API with explicit sizes
	ZeroSaveBuf(buf, 3);
}

void
Weapon_Load(CWeaponData *w, uint8 **buf)
{
	CopyFromBuf(buf, w->m_eWeaponType);
	CopyFromBuf(buf, w->m_eWeaponState);
	CopyFromBuf(buf, w->m_nAmmoInClip);
	CopyFromBuf(buf, w->m_nAmmoTotal);
	CopyFromBuf(buf, w->m_nTimer);
	CopyFromBuf(buf, w->m_bAddRotOffset);
	// Transfer save data through the C buffer API with explicit sizes
	SkipSaveBuf(buf, 3);
}

#undef CopyFromBuf
#undef CopyToBuf
//- rouz edit (Claude)
#endif

//+ rouz edit (Claude)
// The shotgun test of CWeapon::IsShotgun
bool
Weapon_IsShotgun(int weapon)
{
	return weapon == WEAPONTYPE_SHOTGUN || weapon == WEAPONTYPE_SPAS12_SHOTGUN || weapon == WEAPONTYPE_STUBBY_SHOTGUN;
}

// The big gun flash for the C files
void
Weapon_AddGunFlashBigGuns(const CVector *start, const CVector *end)
{
	AddGunFlashBigGunsV(*start, *end);
}

// Fires one instant hit from a temporary weapon and ejects a gun shell, as the hunter gun script command does
void
Weapon_FireTempInstantHitWithShell(int32 type, int32 ammo, CEntity *shooter, CVector *source, float dirX, float dirY, float shellSize)
{
	CWeaponData gun;
	CVector2D dir = V2(dirX, dirY);

	// Set up the temporary weapon as the CWeapon constructor did
	Weapon_Initialise(&gun, type, ammo);
	gun.m_bAddRotOffset = false;

	Weapon_FireInstantHit(&gun, shooter, source);
	Weapon_AddGunshell(&gun, shooter, *source, dir, shellSize);
}
//- rouz edit (Claude)
//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
