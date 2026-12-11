//+ rouz edit (Claude)
// Positions, coronas, particles, shadows, camera, pad and vehicle operations for the explosions, formerly Explosion.cpp
#include "common.h"
#include "Explosion.h"
#include "Explosion_backend.h"
#include "Entity.h"
#include "EntityLogic.h"
#include "VehicleData.h"
#include "Vehicle.h"
#include "CarNodes.h"
#include "BikeNodes.h"
#include "Camera.h"
#include "Coronas.h"
#include "General.h"
#include "Pad.h"
#include "ParticleType.h"
#include "Particle.h"
#include "Shadows.h"
#include "WaterLevel.h"
#include "World.h"

static CVector gaExplosionPositions[NUM_EXPLOSIONS];

static CRGBA
Explosion_Colour(const ExplosionColor *color)
{
	return RGBA_Make(color->red, color->green, color->blue, color->alpha);
}
static CVector
Explosion_Point(CollisionVector3 position)
{
	CVector result = { position.x, position.y, position.z };

	return result;
}
static CVehicle *
Explosion_Vehicle(CEntity *entity)
{
	return Vehicle_FromEntity(entity);
}

ExplosionMutablePosition Explosion_HostMutablePosition(uint32_t index)
{
	ExplosionMutablePosition position = { &gaExplosionPositions[index].x, &gaExplosionPositions[index].y, &gaExplosionPositions[index].z };

	return position;
}
const CVector *Explosion_HostNativePosition(uint32_t index)
{
	return &gaExplosionPositions[index];
}
void Explosion_HostFlashCorona(uint32_t index, uint32_t offset, uint8_t red, uint8_t green, uint8_t blue, float size, float drawDistance, uint32_t textureIndex, bool star, bool reflection)
{
	// The corona id is the address of the explosion record plus an offset, as in the original
	ExplosionRecord *explosion = &gaExplosion[index];

	Coronas_RegisterCoronaTex((uintptr)explosion + offset, red, green, blue, 255, &gaExplosionPositions[index], size, drawDistance, gpCoronaTexture[textureIndex],
		star ? CORONA_TYPE_STAR : CORONA_TYPE_NORMAL, reflection ? CORONA_REFLECTION_ON : CORONA_REFLECTION_OFF, CORONA_LOSCHECK_OFF, CORONA_STREAK_OFF, 0.0f);
}
void Explosion_HostTriggerWorld(const CVector *position, float radius, float power, CEntity *creator, bool processBombTimer)
{
	World_TriggerExplosionP(position, radius, power, creator, processBombTimer);
}
void Explosion_HostCameraShake(float strength, float x, float y, float z)
{
	Camera_CamShake(strength, x, y, z);
}
void Explosion_HostPadShake(int16_t duration, uint8_t intensity, float x, float y, float z)
{
	Pad_StartShakeDistance(Pad_GetPad(0), duration, intensity, x, y, z);
}
void Explosion_HostRegisterReference(CEntity *entity, CEntity **slot)
{
	Entity_RegisterReference(entity, slot);
}
void Explosion_HostDebug(const char *message)
{
	debug("%s", message);
}
CollisionPointRef Explosion_HostCameraPosition(void)
{
	// Camera_GetPosition copies, so point into a static copy refreshed on each call
	static CVector position;

	Camera_GetPosition(&position);
	return COLLISION_POINT_REF(position);
}
void Explosion_HostGrenadeParticle(uint32_t index, const ExplosionColor *color)
{
	CRGBA c = Explosion_Colour(color);
	CVector zero = { 0.0f, 0.0f, 0.0f };

	Particle_AddParticleColour(PARTICLE_EXPLOSION_LFAST, &gaExplosionPositions[index], &zero, NULL, 4.5f, &c, 0, 0, 0, 0);
}
void Explosion_HostRocketParticle(uint32_t index, const ExplosionColor *nativeColor)
{
	CRGBA c = Explosion_Colour(nativeColor);
	CVector zero = { 0.0f, 0.0f, 0.0f };

	Particle_AddParticleColour(PARTICLE_EXPLOSION_LFAST, &gaExplosionPositions[index], &zero, NULL, 5.5f, &c, 0, 0, 0, 0);
}
bool Explosion_HostIsVehicle(CEntity *entity)
{
	return Entity_IsVehicle(Entity_GetData(entity));
}
bool Explosion_HostIsBoat(CEntity *entity)
{
	return Vehicle_GetData(Explosion_Vehicle(entity))->m_vehType == VEHICLE_TYPE_BOAT;
}
void Explosion_HostCreationVehicleComponents(uint32_t index)
{
	CVector position;

	Explosion_CreateVehicleComponents(gaExplosion[index].m_pVictimEntity, &position);
}
bool Explosion_HostVehicleHasPart(CEntity *victim, enum ExplosionVehiclePart part)
{
	int component = part == EXPLOSION_PART_BUMPER ? CAR_BUMP_REAR : part == EXPLOSION_PART_WHEEL ? CAR_WHEEL_LB : CAR_BOOT;

	return Vehicle_IsComponentPresent(Explosion_Vehicle(victim), component);
}
void Explosion_HostVehicleComponentPosition(CEntity *victim, enum ExplosionVehiclePart part, CVector *position)
{
	Vehicle_GetComponentWorldPosition(Explosion_Vehicle(victim), part == EXPLOSION_PART_BIKE_FORK ? BIKE_FORKS_REAR : CAR_BOOT, position);
}
void Explosion_HostVehicleAveragePosition(CEntity *victim, CVector *position)
{
	CVector other;
	CVehicle *vehicle = Explosion_Vehicle(victim);

	Vehicle_GetComponentWorldPosition(vehicle, CAR_BUMP_REAR, position);
	Vehicle_GetComponentWorldPosition(vehicle, CAR_WHEEL_LB, &other);
	position->x += other.x;
	position->y += other.y;
	position->z += other.z;
	position->x /= 2.0f;
	position->y /= 2.0f;
	position->z /= 2.0f;
}
float Explosion_HostVectorX(const CVector *position)
{
	return position->x;
}
void Explosion_HostCreationJet(const CVector *position, float size)
{
	Particle_AddJetExplosion(position, size, 0.5f);
}
void Explosion_HostHeliParticle(CollisionVector3 position, const ExplosionColor *nativeColor, uint32_t kind)
{
	CVector point = Explosion_Point(position);
	CVector zero = { 0.0f, 0.0f, 0.0f };
	CRGBA c = Explosion_Colour(nativeColor);

	if (kind == 0)
		Particle_AddParticleColour(PARTICLE_EXPLOSION_MFAST, &point, &zero, NULL, 2.5f, &c, 0, 0, 0, 0);
	else if (kind == 1)
		Particle_AddParticleColour(PARTICLE_EXPLOSION_LFAST, &point, &zero, NULL, 5.0f, &c, 0, 0, 0, 0);
	else
		Particle_AddJetExplosion(&point, 1.4f, 3.0f);
}
void Explosion_HostBarrelParticle(CollisionVector3 position, const ExplosionColor *nativeColor)
{
	CVector point = Explosion_Point(position);
	CVector zero = { 0.0f, 0.0f, 0.0f };
	CRGBA c = Explosion_Colour(nativeColor);

	Particle_AddParticleColour(PARTICLE_EXPLOSION_MEDIUM, &point, &zero, NULL, 0.0f, &c, 0, 0, 0, 0);
}
float Explosion_HostGroundZ(float x, float y, float z, bool *found)
{
	return World_FindGroundZFor3DCoord(x, y, z, found);
}
bool Explosion_HostWaterLevel(float x, float y, float z, float *level)
{
	return WaterLevel_GetWaterLevelNoWaves(x, y, z, level);
}
void Explosion_HostCreationShadow(CollisionVector3 shadowPosition)
{
	CVector position = Explosion_Point(shadowPosition);

#ifdef FIX_BUGS
	Shadows_AddPermanentShadow(SHADOWTEX_CAR, gpShadowHeliTex, &position, 8.0f, 0.0f, 0.0f, -8.0f, 200, 0, 0, 0, 10.0f, 30000, 1.0f);
#else
	Shadows_AddPermanentShadow(SHADOWTEX_CAR, gpShadowHeliTex, &position, 8.0f, 0.0f, 0.0f, -8.0f, 200, 0, 0, 0, 10.0f, 1, 30000.0f);
#endif
}
void Explosion_AddAtPosition(CEntity *source, enum eExplosionType type, ExplosionPosition position)
{
	// Explosion_AddExplosion(nil, source, type, CVector(position), 0) with its default arguments
	CVector pos = { position.x, position.y, position.z };

	Explosion_AddNative(NULL, source, type, &pos, COLLISION_POINT_REF(pos), 0, true, -1.0f);
}
void Explosion_HostSetPedsOnFire(float x, float y, float z, CEntity *creator)
{
	World_SetPedsOnFire(x, y, z, 6.0f, creator);
}
void Explosion_HostSetCarsOnFire(float x, float y, float z, CEntity *creator)
{
	World_SetCarsOnFire(x, y, z, 6.0f, creator);
}
bool Explosion_HostMolotovGround(CollisionVector3 start, float *groundZ)
{
	CVector point = Explosion_Point(start);
	CColPoint colPoint;
	CEntity *entity;

	if (!World_ProcessVerticalLineP(&point, -1000.0f, &colPoint, &entity, true, false, false, false, true, false, NULL))
		return false;
	*groundZ = colPoint.point.z;
	return true;
}
void Explosion_HostMolotovParticle(CollisionVector3 position, const ExplosionColor *nativeColor)
{
	CRGBA c = Explosion_Colour(nativeColor);
	CVector point = Explosion_Point(position);
	CVector zero = { 0.0f, 0.0f, 0.0f };

	Particle_AddParticleColour(PARTICLE_EXPLOSION_MEDIUM, &point, &zero, NULL, 0.0f, &c, General_GetRandomNumberInRangeFloat(-3.0f, 3.0f), General_GetRandomNumberInRangeFloat(-180.0f, 180.0f), 0, 0);
}
bool Explosion_HostVehicleIsBike(CEntity *victim)
{
	return Vehicle_GetData(Explosion_Vehicle(victim))->m_vehType == VEHICLE_TYPE_BIKE;
}
bool Explosion_HostVehicleHasJetComponent(CEntity *victim, bool bike)
{
	return Vehicle_IsComponentPresent(Explosion_Vehicle(victim), bike ? BIKE_FORKS_REAR : CAR_WING_LR);
}
void Explosion_HostVehicleJetComponent(CEntity *victim, bool bike)
{
	CVector position;

	Vehicle_GetComponentWorldPosition(Explosion_Vehicle(victim), bike ? BIKE_FORKS_REAR : CAR_WING_LR, &position);
	Particle_AddJetExplosion(&position, 0.5f, 0.0f);
}
CollisionPointRef Explosion_HostVictimPosition(CEntity *victim)
{
	// The live matrix position of the victim
	const CPlaceableData *placeable = Entity_GetPlaceable(victim);

	return CollisionPoint_Ref(&placeable->m_matrix.px, &placeable->m_matrix.py, &placeable->m_matrix.pz);
}
void Explosion_HostVehicleBurstParticle(CollisionVector3 position, const ExplosionColor *nativeColor)
{
	CRGBA c = Explosion_Colour(nativeColor);
	CVector point = Explosion_Point(position);
	CVector zero = { 0.0f, 0.0f, 0.0f };

	Particle_AddParticleColour(PARTICLE_EXPLOSION_MEDIUM, &point, &zero, NULL, 3.5f, &c, 0, 0, 0, 0);
}
void Explosion_HostVehicleVictimSmoke(uint32_t index, const ExplosionColor *nativeColor)
{
	CRGBA c = Explosion_Colour(nativeColor);
	const CPlaceableData *placeable = Entity_GetPlaceable(gaExplosion[index].m_pVictimEntity);
	CVector zero = { 0.0f, 0.0f, 0.0f };

	Particle_AddParticleColour(PARTICLE_ENGINE_SMOKE2, (const CVector *)&placeable->m_matrix.px, &zero, NULL, General_GetRandomNumberInRangeFloat(0.5f, 0.8f), &c, 0, 0, 0, 0);
}
void Explosion_HostVehicleSmoke(CollisionVector3 position, float size, const ExplosionColor *nativeColor)
{
	CRGBA c = Explosion_Colour(nativeColor);
	CVector point = Explosion_Point(position);
	CVector up = { 0.0f, 0.0f, 0.11f };

	Particle_AddParticleColour(PARTICLE_ENGINE_SMOKE2, &point, &up, NULL, size, &c, 0, 0, 0, 0);
}
void Explosion_HostBombParticle(CollisionVector3 position, const ExplosionColor *nativeColor)
{
	CRGBA c = Explosion_Colour(nativeColor);
	CVector point = Explosion_Point(position);
	CVector zero = { 0.0f, 0.0f, 0.0f };

	Particle_AddParticleColour(PARTICLE_EXPLOSION_LARGE, &point, &zero, NULL, 0.0f, &c, General_GetRandomNumberInRangeFloat(-3.0f, 3.0f), General_GetRandomNumberInRangeFloat(-180.0f, 180.0f), 0, 0);
}
//- rouz edit (Claude)
