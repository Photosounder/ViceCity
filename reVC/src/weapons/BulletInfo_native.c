//+ rouz edit (Claude)
// World, entity, ped, vehicle, object, particle and audio operations for the bullets, formerly BulletInfo_native.cpp
#include "common.h"
#include "BulletInfo.h"
#include "BulletInfo_backend.h"
#include "Collision.h"
#include "Entity.h"
#include "EntityLogic.h"
#include "PhysicalData.h"
#include "Physical.h"
#include "PhysicalForces.h"
#include "ObjectState.h"
#include "Object.h"
#include "PedData.h"
#include "Ped.h"
#include "VehicleData.h"
#include "Vehicle.h"
#include "Weapon.h"
#include "World.h"
#include "Game.h"
#include "Glass.h"
#include "ParticleType.h"
#include "Particle.h"
#include "Heli.h"

CVector PlayerSniperBulletStart;
CVector PlayerSniperBulletEnd;

static CVector
BulletInfo_ToC(const BulletInfoVector *value)
{
	CVector result = { value->x, value->y, value->z };

	return result;
}
static CVector
BulletInfo_PointToC(CollisionVector3 value)
{
	CVector result = { value.x, value.y, value.z };

	return result;
}
static CPedData *
BulletInfo_Ped(CEntity *entity)
{
	return Ped_GetData(Ped_FromEntity(entity));
}
static CObjectState *
BulletInfo_Object(CEntity *entity)
{
	return Object_GetState(Object_FromEntity(entity));
}

void BulletInfo_HostStoreSniperStart(const BulletInfoVector *value)
{
	PlayerSniperBulletStart = BulletInfo_ToC(value);
}
void BulletInfo_HostStoreSniperEnd(const BulletInfoVector *value)
{
	PlayerSniperBulletEnd = BulletInfo_ToC(value);
}
void BulletInfo_HostTestHeli(void)
{
	Heli_TestSniperCollision(&PlayerSniperBulletStart, &PlayerSniperBulletEnd);
}
CollisionPointRef BulletInfo_HostSniperStart(void)
{
	return COLLISION_POINT_REF(PlayerSniperBulletStart);
}
CollisionPointRef BulletInfo_HostSniperEnd(void)
{
	return COLLISION_POINT_REF(PlayerSniperBulletEnd);
}
#ifdef FIX_BUGS
bool BulletInfo_HostTestLineBox(const CColLine *line, const CBox *box)
{
	return Collision_TestLineBoxP(line, box);
}
#endif
bool BulletInfo_HostLineOfSight(const BulletInfoVector *start, const BulletInfoVector *end, CColPoint *point, CEntity **entity, bool buildings, bool vehicles, bool peds, bool objects, bool dummies, bool seeThrough, bool someObjects, bool shootThrough)
{
	CVector nativeStart = BulletInfo_ToC(start), nativeEnd = BulletInfo_ToC(end);

	return World_ProcessLineOfSightP(&nativeStart, &nativeEnd, point, entity, buildings, vehicles, peds, objects, dummies, seeThrough, someObjects, shootThrough);
}
void BulletInfo_HostCheckOccupant(CEntity **entity, CColPoint *point, enum eWeaponType weapon, const BulletInfoVector *start, const BulletInfoVector *end)
{
	CVector nativeStart = BulletInfo_ToC(start), nativeEnd = BulletInfo_ToC(end);

	Weapon_CheckForShootingVehicleOccupant(entity, point, weapon, &nativeStart, &nativeEnd);
}
bool *BulletInfo_HostWorldDeadPeds(void)
{
	return &World_bIncludeDeadPeds;
}
bool *BulletInfo_HostWorldBikers(void)
{
	return &World_bIncludeBikers;
}
bool *BulletInfo_HostWorldCarTyres(void)
{
	return &World_bIncludeCarTyres;
}
CEntity **BulletInfo_HostWorldIgnoreEntity(void)
{
	return &World_pIgnoreEntity;
}
int32_t BulletInfo_HostEntityType(CEntity *entity)
{
	return Entity_GetData(entity)->m_type;
}
int32_t BulletInfo_HostPedAudioId(CEntity *entity)
{
	return Physical_GetData(entity)->m_audioEntityId;
}
int32_t BulletInfo_HostVehicleAudioId(CEntity *entity)
{
	return Physical_GetData(entity)->m_audioEntityId;
}
void BulletInfo_HostPedSay(CEntity *entity, uint16_t sound)
{
	Ped_Say(entity, sound);
}
bool BulletInfo_HostNastyGame(void)
{
	return Game_nastyGame;
}
CollisionPointRef BulletInfo_HostPedPosition(CEntity *entity)
{
	const CPlaceableData *placeable = Entity_GetPlaceable(entity);

	return CollisionPoint_Ref(&placeable->m_matrix.px, &placeable->m_matrix.py, &placeable->m_matrix.pz);
}
bool BulletInfo_HostPedOnScreen(CEntity *entity)
{
	return Entity_IsOnScreen(entity);
}
int32_t BulletInfo_HostPedState(CEntity *entity)
{
	return BulletInfo_Ped(entity)->m_nPedState;
}
void BulletInfo_HostBloodParticle(const CColPoint *point, const BulletInfoVector *direction)
{
	// The original adds a zero offset to the hit point
	CVector pos = BulletInfo_PointToC(point->point);
	CVector dir = BulletInfo_ToC(direction);

	Particle_AddParticle(PARTICLE_BLOOD_SMALL, &pos, &dir, NULL, 0.0f, 0, 0, 0, 0);
}
CEntity *BulletInfo_HostPedAttachedTo(CEntity *entity)
{
	return BulletInfo_Ped(entity)->m_attachedTo;
}
int32_t BulletInfo_HostFirstWheelPiece(void)
{
	return CAR_PIECE_WHEEL_LF;
}
int32_t BulletInfo_HostLastWheelPiece(void)
{
	return CAR_PIECE_WHEEL_RR;
}
void BulletInfo_HostBurstTyre(CEntity *entity, uint8_t piece, bool physical)
{
	Vehicle_BurstTyre(Vehicle_FromEntity(entity), piece, physical);
}
void BulletInfo_HostVehicleDamage(CEntity *entity, CEntity *source, enum eWeaponType weapon, int16_t damage)
{
	Vehicle_InflictDamage(Vehicle_FromEntity(entity), source, weapon, damage);
}
void BulletInfo_HostImpactParticle(const CColPoint *point, int32_t type)
{
	CVector pos = BulletInfo_PointToC(point->point);
	CVector dir = { point->normal.x / 20, point->normal.y / 20, point->normal.z / 20 };

	Particle_AddParticle(type, &pos, &dir, NULL, 0.0f, 0, 0, 0, 0);
}
bool BulletInfo_HostIsVehicle(CEntity *entity)
{
	return Entity_IsVehicle(Entity_GetData(entity));
}
void BulletInfo_HostGlassHit(CEntity *entity, const CColPoint *point)
{
	Glass_WasGlassHitByBullet(entity, BulletInfo_PointToC(point->point));
}
void BulletInfo_HostBlowUpExplosive(CEntity *entity)
{
	Weapon_BlowUpExplosiveThings(entity);
}
bool BulletInfo_HostIsObject(CEntity *entity)
{
	return Entity_IsObject(Entity_GetData(entity));
}
bool BulletInfo_HostObjectInfiniteMass(CEntity *entity)
{
	return Physical_GetData(entity)->bInfiniteMass;
}
float BulletInfo_HostObjectDamageMultiplier(CEntity *entity)
{
	return BulletInfo_Object(entity)->m_fCollisionDamageMultiplier;
}
bool BulletInfo_HostObjectIsStatic(CEntity *entity)
{
	return Entity_GetIsStatic(Entity_GetData(entity));
}
float BulletInfo_HostObjectUprootLimit(CEntity *entity)
{
	return BulletInfo_Object(entity)->m_fUprootLimit;
}
void BulletInfo_HostObjectClearStatic(CEntity *entity)
{
	Entity_GetData(entity)->bIsStatic = false;
}
void BulletInfo_HostObjectAddMoving(CEntity *entity)
{
	Physical_AddEntityToMovingList(entity);
}
void BulletInfo_HostObjectApplyForce(CEntity *entity, float x, float y, float z)
{
	Physical_ApplyMoveForce(Physical_GetData(entity), x, y, z);
}
int32_t BulletInfo_HostObjectDamageEffect(CEntity *entity)
{
	return BulletInfo_Object(entity)->m_nCollisionDamageEffect;
}
int32_t BulletInfo_HostSmashEffect(void)
{
	return DAMAGE_EFFECT_SMASH_COMPLETELY;
}
void BulletInfo_HostObjectDamage(CEntity *entity, float amount)
{
	Object_ObjectDamage(Object_FromEntity(entity), amount);
}
void BulletInfo_HostClearPedAttack(CEntity *entity)
{
	Ped_ClearAttackByRemovingAnim(entity);
}
void *BulletInfo_HostPedClump(CEntity *entity)
{
	// CEntity::GetClump: the RenderWare object as a clump
	return Entity_GetData(entity)->m_rwObject;
}
void BulletInfo_HostDamagePed(CEntity *entity, const CBulletInfo *bullet, const CColPoint *point)
{
	// The hit direction is local to the ped, from the hit point towards the ped position
	const CPlaceableData *placeable = Entity_GetPlaceable(entity);

	Ped_InflictDamage(entity, bullet->m_pSource, bullet->m_eWeaponType, bullet->m_nDamage, point->pieceB,
		Ped_GetLocalDirection(entity, placeable->m_matrix.px - point->point.x, placeable->m_matrix.py - point->point.y));
}
bool BulletInfo_HostPedIsCop(CEntity *entity)
{
	return BulletInfo_Ped(entity)->m_nPedType == PEDTYPE_COP;
}
bool BulletInfo_HostPedDyingOrDead(CEntity *entity)
{
	return Ped_DyingOrDead(Ped_FromEntity(entity));
}
bool BulletInfo_HostPedInControl(CEntity *entity)
{
	return Ped_IsPedInControl(entity);
}
bool BulletInfo_HostPedDucking(CEntity *entity)
{
	return BulletInfo_Ped(entity)->bIsDucking;
}
bool BulletInfo_HostIsPed(CEntity *entity)
{
	return Entity_IsPed(Entity_GetData(entity));
}
bool BulletInfo_HostPedValid(CEntity *entity)
{
	return Ped_IsPointerValid(entity);
}
void BulletInfo_HostDebug(const char *message)
{
	debug("%s", message);
}
//- rouz edit (Claude)
