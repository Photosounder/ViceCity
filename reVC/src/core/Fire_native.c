//+ rouz edit (Claude)
// Entity, ped, vehicle, particle, shadow and event operations for the fires, formerly Fire.cpp
#include "common.h"
#include "Fire_backend.h"
#include "Entity.h"
#include "EntityLogic.h"
#include "PedData.h"
#include "Ped.h"
#include "PedStates.h"
#include "PedWaitStates.h"
#include "PlayerPed.h"
#include "PlayerInfo.h"
#include "VehicleData.h"
#include "Vehicle.h"
#include "VehicleModelInfo.h"
#include "Automobile.h"
#include "DamageManager.h"
#include "WeaponType.h"
#include "ParticleType.h"
#include "Particle.h"
#include "Shadows.h"
#include "EventList.h"
#include "GameLogic.h"
#include "CarAI.h"
#include "VectorMath.h"

static FireVector
Fire_Make(float x, float y, float z)
{
	FireVector result;

	result.x = x;
	result.y = y;
	result.z = z;
	return result;
}
static CVector
Fire_ToC(FireVector v)
{
	CVector result = { v.x, v.y, v.z };

	return result;
}
static CPedData *
Fire_Ped(CEntity *entity)
{
	return Ped_GetData(Ped_FromEntity(entity));
}
static CVehicleData *
Fire_Vehicle(CEntity *entity)
{
	return Vehicle_GetData(Vehicle_FromEntity(entity));
}

FireVector Fire_BackendReadVector(const void *position)
{
	const CVector *v = (const CVector *)position;

	return Fire_Make(v->x, v->y, v->z);
}
FireVector Fire_BackendPosition(CEntity *entity)
{
	const CPlaceableData *placeable = Entity_GetPlaceable(entity);

	return Fire_Make(placeable->m_matrix.px, placeable->m_matrix.py, placeable->m_matrix.pz);
}
bool Fire_BackendIsPed(CEntity *entity)
{
	return Entity_IsPed(Entity_GetData(entity));
}
bool Fire_BackendIsVehicle(CEntity *entity)
{
	return Entity_IsVehicle(Entity_GetData(entity));
}
bool Fire_BackendIsCar(CEntity *entity)
{
	return Fire_Vehicle(entity)->m_vehType == VEHICLE_TYPE_CAR;
}
CFire *Fire_BackendPedFire(CEntity *entity)
{
	return Fire_Ped(entity)->m_pFire;
}
CFire *Fire_BackendVehicleFire(CEntity *entity)
{
	return Fire_Vehicle(entity)->m_pCarFire;
}
void Fire_BackendSetPedFire(CEntity *entity, CFire *fire)
{
	Fire_Ped(entity)->m_pFire = fire;
}
void Fire_BackendSetVehicleFire(CEntity *entity, CFire *fire)
{
	Fire_Vehicle(entity)->m_pCarFire = fire;
}
int32_t Fire_BackendMoveState(CEntity *entity)
{
	return Fire_Ped(entity)->m_nMoveState;
}
bool Fire_BackendInVehicle(CEntity *entity)
{
	return Fire_Ped(entity)->bInVehicle;
}
CEntity *Fire_BackendMyVehicle(CEntity *entity)
{
	return Vehicle_AsEntity(Fire_Ped(entity)->m_pMyVehicle);
}
void Fire_BackendVehicleHealth(CEntity *entity, float health)
{
	Fire_Vehicle(entity)->m_fHealth = health;
}
CEntity *Fire_BackendPlayerPed(void)
{
	return Ped_AsEntity(PlayerPed_AsPed(FindPlayerPed()));
}
CEntity *Fire_BackendPlayerVehicle(void)
{
	return Vehicle_AsEntity(FindPlayerVehicle());
}
bool Fire_BackendPedDamage(CEntity *entity, CEntity *source, float damage)
{
	return Ped_InflictDamage(entity, source, WEAPONTYPE_FLAMETHROWER, damage, PEDPIECE_TORSO, 0);
}
void Fire_BackendVehicleDamage(CEntity *entity, CEntity *source, float damage)
{
	Vehicle_InflictDamage(Vehicle_FromEntity(entity), source, WEAPONTYPE_FLAMETHROWER, damage);
}
void Fire_BackendScorched(CEntity *entity)
{
	Entity_GetData(entity)->bRenderScorched = true;
}
CEntity *Fire_BackendShortcutTaxi(void)
{
	return Vehicle_AsEntity(GameLogic_GetShortCutTaxiVehicle());
}
bool Fire_BackendShortcutTransition(void)
{
	return GameLogic_ShortCutState == SHORTCUT_TRANSITION;
}
bool Fire_BackendFireProof(CEntity *entity)
{
	return Entity_GetData(entity)->bFireProof;
}
void Fire_BackendPrepareOnFire(CEntity *entity)
{
	PlayerPed_DoStuffToGoOnFire((CPlayerPed *)Ped_FromEntity(entity));
}
int32_t Fire_BackendModel(CEntity *entity)
{
	return Entity_GetData(entity)->m_modelIndex;
}
FireVector Fire_BackendHeadlights(int32_t model)
{
	CVector v;

	VehicleModelInfo_GetPosition(model, CAR_POS_HEADLIGHTS, &v);
	return Fire_Make(v.x, v.y, v.z);
}
FireVector Fire_BackendTransform(CEntity *entity, FireVector position)
{
	// CMatrix * CVector on the entity matrix
	VectorMath3 v = { position.x, position.y, position.z };
	VectorMath3 r = VectorMath_MatrixTimesVector(Entity_GetPlaceable(entity)->m_matrix.f, v);

	return Fire_Make(r.x, r.y, r.z);
}
void Fire_BackendFlame(FireVector position, FireVector velocity, float size)
{
	CVector pos = Fire_ToC(position), dir = Fire_ToC(velocity);

	Particle_AddParticle(PARTICLE_CARFLAME, &pos, &dir, NULL, size, 0, 0, 0, 0);
}
void Fire_BackendSmoke(FireVector position)
{
	CVector pos = Fire_ToC(position), dir = { 0.0f, 0.0f, 0.0f };

	Particle_AddParticle(PARTICLE_CARFLAME_SMOKE, &pos, &dir, NULL, 0.0f, 0, 0, 0, 0);
}
void Fire_BackendSteam(FireVector position, float upward, float size)
{
	CVector pos = Fire_ToC(position), dir = { 0.0f, 0.0f, upward };

	Particle_AddParticle(PARTICLE_STEAM_NY_SLOWMOTION, &pos, &dir, NULL, size, 0, 0, 0, 0);
}
void Fire_BackendShadow(uintptr_t id, FireVector position, int16_t random)
{
	CVector native = Fire_ToC(position);

	Shadows_StoreStaticShadow(id, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &native, 7.0f, 0.0f, 0.0f, -7.0f, 0, random/2, random/2, 0, 10.0f, 1.0f, 40.0f, 0, 0.0f);
}
void Fire_BackendReport(FireVector position)
{
	EventsVector v;

	v.x = position.x;
	v.y = position.y;
	v.z = position.z;
	Events_RegisterPosition(EVENT_FIRE, v, 1000);
}
bool Fire_BackendCanSetState(CEntity *entity)
{
	return Ped_CanSetPedState(entity);
}
int32_t Fire_BackendPedState(CEntity *entity)
{
	return Fire_Ped(entity)->m_nPedState;
}
bool Fire_BackendIsPlayer(CEntity *entity)
{
	return Ped_IsPlayer(entity);
}
void Fire_BackendIdle(CEntity *entity)
{
	Ped_SetIdle(entity);
}
void Fire_BackendLastStateNone(CEntity *entity)
{
	Fire_Ped(entity)->m_nLastPedState = PED_NONE;
}
void Fire_BackendWander(CEntity *entity)
{
	Ped_SetWanderPath(Ped_FromEntity(entity), 0);
}
void Fire_BackendWaitFinish(CEntity *entity)
{
	Ped_SetWaitState(entity, WAITSTATE_FINISH_FLEE, NULL);
}
bool Fire_BackendInControl(CEntity *entity)
{
	return Ped_IsPedInControl(entity);
}
uint8_t Fire_BackendEngineStatus(CEntity *entity)
{
	return Damage_GetEngineStatus(Automobile_GetDamage(Vehicle_FromEntity(entity)));
}
void Fire_BackendSetEngineStatus(CEntity *entity, uint8_t status)
{
	Damage_SetEngineStatus(Automobile_GetDamage(Vehicle_FromEntity(entity)), status);
}
void Fire_BackendFleeEntity(CEntity *entity, CEntity *source)
{
	Ped_SetFleeEntity(entity, source, 10000);
}
void Fire_BackendFleePosition(CEntity *entity, FireVector position)
{
	Ped_SetFleePosition(entity, position.x, position.y, 10000);
}
void Fire_BackendClearFleeFrom(CEntity *entity)
{
	Fire_Ped(entity)->m_fleeFrom = NULL;
}
uint32_t *Fire_BackendFleeTimer(CEntity *entity)
{
	return &Fire_Ped(entity)->m_fleeTimer;
}
void Fire_BackendDrawLastOff(CEntity *entity)
{
	Entity_GetData(entity)->bDrawLast = false;
}
void Fire_BackendSprint(CEntity *entity)
{
	Ped_SetMoveState(entity, PEDMOVE_SPRINT);
}
void Fire_BackendMoveAnim(CEntity *entity)
{
	Ped_SetMoveAnim(entity);
}
void Fire_BackendOnFireState(CEntity *entity)
{
	Ped_SetPedState(entity, PED_ON_FIRE);
}
int32_t Fire_BackendPedType(CEntity *entity)
{
	return Fire_Ped(entity)->m_nPedType;
}
void Fire_BackendCopEvent(CEntity *entity, CEntity *source)
{
	Events_RegisterEntity(EVENT_COP_SET_ON_FIRE, EVENT_ENTITY_PED, entity, Ped_FromEntity(source), 10000);
}
void Fire_BackendPedEvent(CEntity *entity, CEntity *source)
{
	Events_RegisterEntity(EVENT_PED_SET_ON_FIRE, EVENT_ENTITY_PED, entity, Ped_FromEntity(source), 10000);
}
void Fire_BackendVehicleEvent(CEntity *entity, CEntity *source)
{
	Events_RegisterEntity(EVENT_CAR_SET_ON_FIRE, EVENT_ENTITY_VEHICLE, entity, Ped_FromEntity(source), 10000);
}
void Fire_BackendFleeOccupants(CEntity *entity)
{
	CarAI_TellOccupantsToFleeCar(Vehicle_FromEntity(entity));
}
//- rouz edit (Claude)
