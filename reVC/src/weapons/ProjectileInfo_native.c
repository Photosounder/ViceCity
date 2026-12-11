//+ rouz edit (Claude)
// Matrix, entity, object, world, particle and weapon operations for the projectiles, formerly ProjectileInfo.cpp
#include "common.h"
#include "Projectile_backend.h"
#include "Entity.h"
#include "EntityLogic.h"
#include "PhysicalData.h"
#include "Physical.h"
#include "ObjectState.h"
#include "Object.h"
#include "Projectile.h"
#include "PedData.h"
#include "Ped.h"
#include "VehicleData.h"
#include "Vehicle.h"
#include "WeaponData.h"
#include "WeaponType.h"
#include "Camera.h"
#include "Explosion.h"
#include "Explosion_backend.h"
#include "World.h"
#include "ParticleType.h"
#include "Particle.h"
#include "Heli.h"
#include "Plane.h"
#include "Pools.h"
#include "MatrixMath.h"
#include "VectorMath.h"

_Static_assert(PROJECTILE_COLLRESPONSE_NONE == COLLRESPONSE_NONE && PROJECTILE_COLLRESPONSE_UNKNOWN5 == COLLRESPONSE_UNKNOWN5 && PROJECTILE_TEMP_OBJECT == TEMP_OBJECT, "Original projectile collision and pool constants");

static ProjectileVector
Projectile_Make(float x, float y, float z)
{
	ProjectileVector result;

	result.x = x;
	result.y = y;
	result.z = z;
	return result;
}
static CEntity *
Projectile_Entity(CProjectile *projectile)
{
	return Object_AsEntity(Projectile_AsObject(projectile));
}
static CPhysicalData *
Projectile_Physical(CProjectile *projectile)
{
	return Physical_GetData(Projectile_Entity(projectile));
}
static const CPlaceableData *
Projectile_Placeable(CEntity *entity)
{
	return Entity_GetPlaceable(entity);
}
// A matrix handed to C as void *, which is the plain data of a CMatrix
static CMatrixData *
Projectile_Matrix(void *matrix)
{
	return (CMatrixData *)matrix;
}
static CWeaponData *
Projectile_DetonatorWeapon(CEntity *entity)
{
	CPed *ped = Ped_FromEntity(entity);

	return &Ped_GetData(ped)->m_weapons[Ped_GetWeaponSlot(ped, WEAPONTYPE_DETONATOR)];
}

ProjectileVector Projectile_BackendReadVector(const void *position)
{
	const CVector *v = (const CVector *)position;

	return Projectile_Make(v->x, v->y, v->z);
}
void Projectile_BackendWithMatrix(void (*operation)(void *, void *), void *context)
{
	// CMatrix(void): no RenderWare attachment, so nothing to release afterwards
	CMatrixData matrix;

	matrix.m_attachment = NULL;
	matrix.m_hasRwMatrix = false;
	operation(&matrix, context);
}
int32_t Projectile_BackendModel(CEntity *entity)
{
	return Entity_GetData(entity)->m_modelIndex;
}
void Projectile_BackendEntityMatrix(void *matrix, CEntity *entity)
{
	// CMatrix::operator= on a matrix without attachment copies the rows only
	memcpy(Projectile_Matrix(matrix)->f, Projectile_Placeable(entity)->m_matrix.f, sizeof(Projectile_Matrix(matrix)->f));
}
void Projectile_BackendMatrixPosition(void *matrix, ProjectileVector position)
{
	CMatrixData *m = Projectile_Matrix(matrix);

	m->px = position.x;
	m->py = position.y;
	m->pz = position.z;
}
void Projectile_BackendMatrixTranslate(void *matrix, float x, float y, float z)
{
	MatrixMath_SetTranslate(Projectile_Matrix(matrix)->f, x, y, z);
}
void Projectile_BackendMatrixRotate(void *matrix, float x, float y, float z)
{
	MatrixMath_Rotate(Projectile_Matrix(matrix)->f, x, y, z);
}
void Projectile_BackendMatrixRotateZ(void *matrix, float z)
{
	MatrixMath_RotateZ(Projectile_Matrix(matrix)->f, z);
}
void Projectile_BackendMatrixTranslateBy(void *matrix, ProjectileVector position)
{
	CMatrixData *m = Projectile_Matrix(matrix);

	m->px += position.x;
	m->py += position.y;
	m->pz += position.z;
}
void Projectile_BackendCameraForward(void *matrix)
{
	CMatrixData *m = Projectile_Matrix(matrix);
	CVector front, up;

	Camera_GetActiveCamFrontUp(&front, &up);
	m->fx = front.x;
	m->fy = front.y;
	m->fz = front.z;
}
void Projectile_BackendCameraUp(void *matrix)
{
	CMatrixData *m = Projectile_Matrix(matrix);
	CVector front, up;

	Camera_GetActiveCamFrontUp(&front, &up);
	m->ux = up.x;
	m->uy = up.y;
	m->uz = up.z;
}
void Projectile_BackendCameraRight(void *matrix)
{
	// CrossProduct(Up, Front) of the active camera
	CMatrixData *m = Projectile_Matrix(matrix);
	CVector front, up;
	VectorMath3 a, b, r;

	Camera_GetActiveCamFrontUp(&front, &up);
	a.x = up.x; a.y = up.y; a.z = up.z;
	b.x = front.x; b.y = front.y; b.z = front.z;
	r = VectorMath_Cross(a, b);
	m->rx = r.x;
	m->ry = r.y;
	m->rz = r.z;
}
ProjectileVector Projectile_BackendMatrixVelocity(void *matrix, float velocity)
{
	VectorMath3 v = { 0.0f, velocity, 0.0f };
	VectorMath3 r = VectorMath_MatrixTimesVector3x3(Projectile_Matrix(matrix)->f, v);

	return Projectile_Make(r.x, r.y, r.z);
}
ProjectileVector Projectile_BackendMoveSpeed(CEntity *entity)
{
	const CPhysicalData *physical = Physical_GetData(entity);

	return Projectile_Make(physical->m_vecMoveSpeed.x, physical->m_vecMoveSpeed.y, physical->m_vecMoveSpeed.z);
}
ProjectileVector Projectile_BackendForward(CEntity *entity)
{
	const CPlaceableData *p = Projectile_Placeable(entity);

	return Projectile_Make(p->m_matrix.fx, p->m_matrix.fy, p->m_matrix.fz);
}
ProjectileVector Projectile_BackendUp(CEntity *entity)
{
	const CPlaceableData *p = Projectile_Placeable(entity);

	return Projectile_Make(p->m_matrix.ux, p->m_matrix.uy, p->m_matrix.uz);
}
bool Projectile_BackendIsPlayer(CEntity *entity)
{
	return Ped_IsPlayer(entity);
}
bool Projectile_BackendIsPed(CEntity *entity)
{
	return Entity_IsPed(Entity_GetData(entity));
}
bool Projectile_BackendIsVehicle(CEntity *entity)
{
	return Entity_IsVehicle(Entity_GetData(entity));
}
bool Projectile_BackendPointerValid(CEntity *entity)
{
	return Ped_IsPointerValid(entity);
}
CEntity *Projectile_BackendSeekTarget(CEntity *entity)
{
	return Ped_GetData(Ped_FromEntity(entity))->m_pSeekTarget;
}
const void *Projectile_BackendEntityPosition(CEntity *entity)
{
	return &Projectile_Placeable(entity)->m_matrix.px;
}
const void *Projectile_BackendPosition(CProjectile *projectile)
{
	return &Projectile_Placeable(Projectile_Entity(projectile))->m_matrix.px;
}
CPool *Projectile_BackendObjectPool(void)
{
	return Pools_GetObjectPool();
}
int8_t Projectile_BackendCreatedBy(CObject *object)
{
	return Object_GetState(object)->ObjectCreatedBy;
}
void Projectile_BackendDestroyObject(CObject *object)
{
	Object_Destruct(object);
}
void Projectile_BackendConstruct(CProjectile *projectile, int32_t model)
{
	Projectile_Construct(projectile, model);
}
void Projectile_BackendDestroy(CProjectile *projectile)
{
	Projectile_Destruct(projectile);
}
void Projectile_BackendSetMatrix(CProjectile *projectile, void *matrix)
{
	// CMatrix::operator=: copy the rows, then refresh the RenderWare matrix if attached
	CEntity *entity = Projectile_Entity(projectile);
	CPlaceableData *placeable = Entity_GetPlaceable(entity);

	memcpy(placeable->m_matrix.f, Projectile_Matrix(matrix)->f, sizeof(placeable->m_matrix.f));
	if (placeable->m_matrix.m_attachment)
		Entity_UpdateMatrixRW(entity);
}
void Projectile_BackendSetSpeed(CProjectile *projectile, ProjectileVector speed)
{
	CPhysicalData *physical = Projectile_Physical(projectile);

	physical->m_vecMoveSpeed.x = speed.x;
	physical->m_vecMoveSpeed.y = speed.y;
	physical->m_vecMoveSpeed.z = speed.z;
}
void Projectile_BackendGravity(CProjectile *projectile, bool gravity)
{
	Projectile_Physical(projectile)->bAffectedByGravity = gravity;
}
float *Projectile_BackendElasticity(CProjectile *projectile)
{
	return &Projectile_Physical(projectile)->m_fElasticity;
}
void Projectile_BackendCollisionResponse(CProjectile *projectile, int8_t response)
{
	Object_GetState(Projectile_AsObject(projectile))->m_nSpecialCollisionResponseCases = response;
}
void Projectile_BackendAdd(CProjectile *projectile)
{
	World_Add(Projectile_Entity(projectile));
}
void Projectile_BackendRemove(CProjectile *projectile)
{
	World_Remove(Projectile_Entity(projectile));
}
void Projectile_BackendRemoveObject(CObject *object)
{
	World_Remove(Object_AsEntity(object));
}
CEntity *Projectile_BackendColliding(CEntity *entity)
{
	return Ped_GetData(Ped_FromEntity(entity))->m_pCollidingEntity;
}
void Projectile_BackendSetColliding(CEntity *entity, CProjectile *projectile)
{
	Ped_GetData(Ped_FromEntity(entity))->m_pCollidingEntity = Projectile_Entity(projectile);
}
CEntity *Projectile_BackendDriver(CEntity *entity)
{
	return Ped_AsEntity(Vehicle_GetData(Vehicle_FromEntity(entity))->pDriver);
}
void Projectile_BackendProjectileExplosion(CEntity *source, enum eExplosionType type, CProjectile *projectile)
{
	// Explosion_AddExplosion(nil, source, type, projectile position, 0) with its default arguments
	const CVector *pos = (const CVector *)Projectile_BackendPosition(projectile);

	Explosion_AddNative(NULL, source, type, pos, COLLISION_POINT_REF(*pos), 0, true, -1.0f);
}
ProjectileVector Projectile_BackendProjectileSpeed(CProjectile *projectile)
{
	const CPhysicalData *physical = Projectile_Physical(projectile);

	return Projectile_Make(physical->m_vecMoveSpeed.x, physical->m_vecMoveSpeed.y, physical->m_vecMoveSpeed.z);
}
void Projectile_BackendScaleSpeed(CProjectile *projectile, float scale)
{
	CPhysicalData *physical = Projectile_Physical(projectile);

	physical->m_vecMoveSpeed.x *= scale;
	physical->m_vecMoveSpeed.y *= scale;
	physical->m_vecMoveSpeed.z *= scale;
}
bool Projectile_BackendCollided(CProjectile *projectile)
{
	return Entity_GetData(Projectile_Entity(projectile))->bHasCollided;
}
void Projectile_BackendIgnore(CProjectile *projectile)
{
	World_pIgnoreEntity = Projectile_Entity(projectile);
}
bool Projectile_BackendLineClear(ProjectileVector from, ProjectileVector to)
{
	CVector a = { from.x, from.y, from.z };
	CVector b = { to.x, to.y, to.z };

	return World_GetIsLineOfSightClearP(&a, &b, true, true, true, true, false, false, false);
}
bool Projectile_BackendHeliCollision(ProjectileVector *position)
{
	CVector v = { position->x, position->y, position->z };
	bool result = Heli_TestRocketCollision(&v);

	*position = Projectile_Make(v.x, v.y, v.z);
	return result;
}
bool Projectile_BackendPlaneCollision(ProjectileVector *position)
{
	CVector v = { position->x, position->y, position->z };
	bool result = Plane_TestRocketCollision(&v);

	*position = Projectile_Make(v.x, v.y, v.z);
	return result;
}
void Projectile_BackendTearGas(const void *position, ProjectileVector velocity)
{
	CVector dir = { velocity.x, velocity.y, velocity.z };

	Particle_AddParticle(PARTICLE_TEARGAS, (const CVector *)position, &dir, NULL, 0.0f, 0, 0, 0, 0);
}
void Projectile_BackendSmoke(ProjectileVector from, ProjectileVector to)
{
	// The original argument list: power 0.7, no entity, size 0, rotation speed 0, rotation 3000
	CVector a = { from.x, from.y, from.z };
	CVector b = { to.x, to.y, to.z };
	CVector zero = { 0.0f, 0.0f, 0.0f };

	Particle_AddParticlesAlongLine(PARTICLE_ROCKET_SMOKE, &a, &b, &zero, 0.7f, NULL, 0, 0, 3000, 0, 0);
}
void Projectile_BackendChoking(float x, float y, float z, CEntity *source)
{
	World_SetPedsChoking(x, y, z, 6.0f, source);
}
enum eWeaponType Projectile_BackendDetonatorType(CEntity *entity)
{
	return Projectile_DetonatorWeapon(entity)->m_eWeaponType;
}
uint32_t Projectile_BackendDetonatorAmmo(CEntity *entity)
{
	return Projectile_DetonatorWeapon(entity)->m_nAmmoTotal;
}
bool Projectile_BackendSameObject(CProjectile *projectile, CObject *object)
{
	return Projectile_AsObject(projectile) == object;
}
void Projectile_BackendDebug(const char *message)
{
	debug("%s", message);
}
void Projectile_BackendUndefined(void)
{
	Error("Undefined projectile type, AddProjectile, ProjectileInfo.cpp");
}
//- rouz edit (Claude)
