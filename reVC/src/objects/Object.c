//+ rouz edit (Claude)
// CObject's construction, destruction, teleport, lighting, initialisation and pool clean-up, in C
#include "common.h"
#include <string.h>
#include "main.h"
#include "Lights.h"
#include "Pools.h"
#include "Radar.h"
#include "World.h"
#include "Object.h"
#include "ObjectLayout.h"
#include "ObjectLogic.h"
#include "ObjectData.h"
#include "ModelRegistry.h"
#include "ModelIndices.h"
#include "BaseModelInfo.h"
#include "Game.h"
#include "General.h"
#include "Timer.h"
#include "Floater.h"
#include "PlayerInfo.h"
#include "AudioScriptObject.h"
#include "soundlist.h"
#include "SharedText.h"
#include "MoneyMessages.h"
#include "Stats.h"
#include "Timecycle.h"
#include "WaterLevel.h"
#include "Particle.h"
#include "ParticleType.h"
#include "VehicleModelInfo.h"
#include <stdio.h>

#define BEACHBALL_MAX_SCORE 250
// the proportion of the ball speed compared to the player speed when it hits the player
#define BEACHBALL_SPEED_PROPORTION 0.4f

#define ENT(e) Entity_GetData(e)
#define PHYS(e) Physical_GetData(e)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define OBJ(e) (&((CObjectStruct*)ENTCHK(e, ENTCHK_OBJ))->object) // rouz edit (Claude)
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable(e)->m_matrix)
#define PLACE(e) Entity_GetPlaceable(e)

static inline CVector V3(float x, float y, float z) { CVector r; r.x = x; r.y = y; r.z = z; return r; }
static inline CVector V3_Add(CVector a, CVector b) { return V3(a.x+b.x, a.y+b.y, a.z+b.z); }
static inline CVector V3_Sub(CVector a, CVector b) { return V3(a.x-b.x, a.y-b.y, a.z-b.z); }
static inline CVector V3_Scale(CVector a, float s) { return V3(a.x*s, a.y*s, a.z*s); }
static inline float Mag2D(float x, float y) { return Sqrt(x*x + y*y); }

int16 Object_nNoTempObjects;
//int16 CObject::nBodyCastHealth = 1000;
float Object_fDistToNearestTree;

static CBaseModelInfoData *
ModelData(int32 id)
{
	return (CBaseModelInfoData*)ModelRegistry_Get(id);
}

void
Object_ConstructModel(CEntity *e, int32 mi, bool createRW)
{
	if (createRW)
		Entity_SetModelIndex(e, mi);
	else
		Entity_SetModelIndexNoCreate(e, mi);
	Object_Init(e);
}

void
Object_ConstructFromDummy(CEntity *e, CEntity *dummy)
{
	CEntityData *d = ENT(dummy);
	Entity_SetModelIndexNoCreate(e, d->m_modelIndex);

	if (d->m_rwObject)
		Entity_AttachToRwObjectImpl(e, d->m_rwObject);
	else
		Entity_SetMatrix(e, MAT(dummy));

	// The object keeps the matrix of its dummy
	memcpy(OBJ(e)->m_objectMatrix.f, MAT(dummy)->f, sizeof(OBJ(e)->m_objectMatrix.f));
	Entity_DetachFromRwObjectImpl(dummy);
	Object_Init(e);
	ENT(e)->m_level = d->m_level;
	ENT(e)->m_area = d->m_area;
}

void
Object_DestructBody(CEntity *e)
{
	CObjectState *o = OBJ(e);
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	Radar_ClearBlipForEntity(BLIP_OBJECT, CPool_GetIndex(Pools_GetObjectPool(), e));
	//- rouz edit (ChatGPT)

	if (o->m_nRefModelIndex != -1)
		BaseModelInfo_RemoveRef(ModelData(o->m_nRefModelIndex)); // rouz edit (ChatGPT)

	if (o->ObjectCreatedBy == TEMP_OBJECT && Object_nNoTempObjects != 0)
		Object_nNoTempObjects--;
}

void
Object_TeleportImpl(CEntity *e, const CVector *pos)
{
	CMatrix *m = MAT(e);
	World_Remove(e);
	m->px = pos->x;
	m->py = pos->y;
	m->pz = pos->z;
	Matrix_UpdateRW(m);
	Entity_UpdateRwFrame(e);
	World_Add(e);
}

bool
Object_SetupLightingImpl(CEntity *e)
{
	CObjectState *o = OBJ(e);
	if (ENT(e)->bRenderScorched) {
		// Use the complete C lighting owner and its borrowed SDK handles
		Lights_WorldReplaceNormalLightsWithScorched(Scene.world, 0.1f);
		return true;
	} else if (o->bIsPickup) {
		// Use the complete C lighting owner and its borrowed SDK handles
		Lights_SetFullAmbient();
		return true;
	} else if (o->bIsWeapon) {
		// Use the complete C lighting owner and its borrowed SDK handles
		Lights_ActivateDirectional();
		// Use the complete C lighting owner and its borrowed SDK handles
		Lights_SetAmbientColoursForPedsCarsAndObjects();
		return true;
	}
	return false;
}

void
Object_RemoveLightingImpl(CEntity *e, bool reset)
{
	(void)e;
	if (reset) {
		// Use the complete C lighting owner and its borrowed SDK handles
		Lights_SetAmbientColours();
		// Use the complete C lighting owner and its borrowed SDK handles
		Lights_DeActivateDirectional();
	}
}

void
Object_RefModelInfo(CEntity *e, int32 modelId)
{
	OBJ(e)->m_nRefModelIndex = modelId;
	BaseModelInfo_AddRef(ModelData(modelId)); // rouz edit (ChatGPT)
}

void
Object_Init(CEntity *e)
{
	CEntityData *ent = ENT(e);
	CObjectState *o = OBJ(e);
	CColPoint point;
	CEntity *outEntity = NULL;
	const CMatrix *m = MAT(e);
	CVector vecPos;

	ent->m_type = ENTITY_TYPE_OBJECT;
	ObjectData_SetObjectData(ent->m_modelIndex, (CObject*)e);
	o->m_nEndOfLifeTime = 0;
	o->ObjectCreatedBy = GAME_OBJECT;
	ent->bIsStatic = true;
	o->bIsPickup = false;
	o->bPickupObjWithMessage = false;
	o->bOutOfStock = false;
	o->bGlassCracked = false;
	o->bGlassBroken = false;
	o->bHasBeenDamaged = false;
	o->bUseVehicleColours = false;
	o->m_nRefModelIndex = -1;
	o->m_colour1 = 0;
	o->m_colour2 = 0;
	o->m_nBonusValue = 0;
	o->bIsWeapon = false;
	o->m_nCostValue = 0;
	o->m_pCollidingEntity = NULL;
	// The surface under the object
	vecPos.x = m->px; vecPos.y = m->py; vecPos.z = m->pz;
	if (World_ProcessVerticalLineP(&vecPos, vecPos.z - 10.0f, &point, &outEntity, true, false, false, false, false, false, NULL))
		o->m_pCurSurface = outEntity;
	else
		o->m_pCurSurface = NULL;

	if (ent->m_modelIndex == MI_BUOY)
		ent->bTouchingWater = true;

	if (ModelData(ent->m_modelIndex)->m_type == MITYPE_WEAPON) // rouz edit (ChatGPT)
		o->bIsWeapon = true;
	o->bIsStreetLight = IsLightObject(ent->m_modelIndex);

	ent->m_area = AREA_EVERYWHERE;
}

// Remove the selected objects from the world and free their pool slots
static void
DeleteSelected(CObjectPool *objectPool, void **selected, int numSelected)
{
	int s;
	for (s = 0; s < numSelected; s++) {
		CEntity *pObject = (CEntity*)selected[s];
		World_Remove(pObject);
		// Destroy and release the object without invoking C++ delete.
		Entity_DestructEntity(pObject);
		// Access raw storage through the C store or pool API
		CPool_Delete(objectPool, pObject);
	}
}

void
Object_DeleteAllMissionObjects(void)
{
	CObjectPool *objectPool = Pools_GetObjectPool();
	// The C implementation picks the objects, their removal follows
	void *selected[NUMOBJECTS * 2];
	int numSelected = Object_SelectByCreation(objectPool, MISSION_OBJECT, selected, ARRAY_SIZE(selected));
	DeleteSelected(objectPool, selected, numSelected);
}

void
Object_DeleteAllTempObjects(void)
{
	CObjectPool *objectPool = Pools_GetObjectPool();
	// The C implementation picks the objects, their removal follows
	void *selected[NUMOBJECTS * 2];
	int numSelected = Object_SelectByCreation(objectPool, TEMP_OBJECT, selected, ARRAY_SIZE(selected));
	DeleteSelected(objectPool, selected, numSelected);
}

void
Object_DeleteAllTempObjectsInArea(const CVector *point, float fRadius)
{
	CObjectPool *objectPool = Pools_GetObjectPool();
	// The C implementation picks the objects, their removal follows
	void *selected[NUMOBJECTS * 2];
	int numSelected = Object_SelectTempInArea(objectPool, point->x, point->y, point->z, fRadius, selected, ARRAY_SIZE(selected));
	DeleteSelected(objectPool, selected, numSelected);
}

bool
IsObjectPointerValid(CObject *pObject)
{
	int index;
	if (!pObject)
		return false;
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	index = CPool_GetJustIndex_NoFreeAssert(Pools_GetObjectPool(), pObject);
	//- rouz edit (ChatGPT)
#ifdef FIX_BUGS
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	if (index < 0 || index >= CPool_GetSize(Pools_GetObjectPool()))
	//- rouz edit (ChatGPT)
#else
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	if (index < 0 || index > CPool_GetSize(Pools_GetObjectPool()))
	//- rouz edit (ChatGPT)
#endif
		return false;
	return ENT((CEntity*)pObject)->bIsBIGBuilding || PHYS((CEntity*)pObject)->m_entryInfoList.first;
}

CEntity *
Object_AsEntity(CObject *object)
{
	return (CEntity*)object;
}

CObjectState *
Object_GetState(CObject *object)
{
	return OBJ(object);
}

CObject *
Object_FromEntity(CEntity *entity)
{
	return (CObject*)entity;
}

void
Object_Destruct(CObject *object)
{
	// Run the destructor only, the caller frees the pool slot
	Entity_DestructEntity((CEntity*)object);
}

int16 *
Object_GetNumTempObjectsPtr(void)
{
	return &Object_nNoTempObjects;
}

float *
Object_GetDistToNearestTreePtr(void)
{
	return &Object_fDistToNearestTree;
}

bool
Object_IsObjectPointerValid(CObject *pObject)
{
	return IsObjectPointerValid(pObject);
}

// The bounce count of the beach ball, shown above it and kept as a high score
static void
ShowBeachballBounces(CEntity *e, int bounces)
{
	MoneyMessageVector pos;
	const CMatrix *m = MAT(e);
	sprintf(gString, "%d", bounces);
	// Enter the C money-message algorithm with the original arguments
	pos.x = m->px; pos.y = m->py; pos.z = m->pz;
	MoneyMessages_RegisterOne(pos, gString, 255, 50, 0, 0.6f, 0.5f);
	Stats_RegisterHighestScore(3, bounces);
}

void
Object_ProcessControlImpl(CEntity *e)
{
	CEntityData *ent = ENT(e);
	CPhysicalData *p = PHYS(e);
	CObjectState *o = OBJ(e);
	const CMatrix *m = MAT(e);
	CVector point, impulse;
	int16 mi;
	if (o->m_nCollisionDamageEffect)
		Object_ObjectDamage((CObject*)e, p->m_fDamageImpulse);
	Physical_ProcessControlImpl(e);
	if (Buoyancy_ProcessBuoyancy(e, p->m_fBuoyancy, &point, &impulse)) {
		float fTimeStep;
		p->bIsInWater = true;
		ent->bIsStatic = false;
		Physical_ApplyMoveForce(p, impulse.x, impulse.y, impulse.z);
		Physical_ApplyTurnForce(PLACE(e), p, impulse.x, impulse.y, impulse.z, point.x, point.y, point.z);
		// Delegate the damping of the speeds to the C implementation
		fTimeStep = ObjectLogic_SpeedDamping(0.97f, (*Timer_GetTimeStep()));
		p->m_vecMoveSpeed.x *= fTimeStep; p->m_vecMoveSpeed.y *= fTimeStep; p->m_vecMoveSpeed.z *= fTimeStep;
		p->m_vecTurnSpeed.x *= fTimeStep; p->m_vecTurnSpeed.y *= fTimeStep; p->m_vecTurnSpeed.z *= fTimeStep;
	}
	mi = ent->m_modelIndex;
	// Damaged barrels and pumps vanish at a random moment
	if ((mi == MI_EXPLODINGBARREL || mi == MI_PETROLPUMP || mi == MI_PETROLPUMP2) && o->bHasBeenDamaged && ent->bIsVisible
		&& (General_GetRandomNumber() & 0x1F) == 10) {
		ent->bExplosionProof = true;
		ent->bIsVisible = false;
		ent->bUsesCollision = false;
		p->bAffectedByGravity = false;
		p->m_vecMoveSpeed.x = 0.0f; p->m_vecMoveSpeed.y = 0.0f; p->m_vecMoveSpeed.z = 0.0f;
	}
	// The RC bomb turns into its direction of motion and slows down
	if (mi == MI_RCBOMB) {
		float fTurnForce = -(p->m_fTurnMass / 20.0f);
		float fScalarTimed;
		Physical_ApplyTurnForce(PLACE(e), p,
			p->m_vecMoveSpeed.x * fTurnForce, p->m_vecMoveSpeed.y * fTurnForce, p->m_vecMoveSpeed.z * fTurnForce,
			-m->fx, -m->fy, -m->fz);
		// Delegate the factor of the speed to the C implementation
		fScalarTimed = ObjectLogic_RCBombSpeedFactor(p->m_vecMoveSpeed.x*p->m_vecMoveSpeed.x + p->m_vecMoveSpeed.y*p->m_vecMoveSpeed.y + p->m_vecMoveSpeed.z*p->m_vecMoveSpeed.z, (*Timer_GetTimeStep()));
		p->m_vecMoveSpeed.x *= fScalarTimed; p->m_vecMoveSpeed.y *= fScalarTimed; p->m_vecMoveSpeed.z *= fScalarTimed;
	}
	// The beach ball rolls, gets kicked by the player and bounces on heads
	if (mi == MI_BEACHBALL) {
		// Delegate the damping of the speeds to the C implementation
		float fTimeStep = ObjectLogic_SpeedDamping(0.95f, (*Timer_GetTimeStep()));
		float fPreviousVecSpeedMag = Mag2D(p->m_vecMoveSpeed.x, p->m_vecMoveSpeed.y);
		p->m_vecMoveSpeed.x *= fTimeStep;
		p->m_vecMoveSpeed.y *= fTimeStep;
		p->m_vecMoveSpeed.z += fPreviousVecSpeedMag - Mag2D(p->m_vecMoveSpeed.x, p->m_vecMoveSpeed.y);
		if (!FindPlayerVehicle()) {
			CVector distance, playerCoors, playerSpeed;
			float playerSpeedMag;
			PlayerInfo_GetPlayerCoors(&playerCoors);
			distance.x = playerCoors.x - m->px;
			distance.y = playerCoors.y - m->py;
			distance.z = playerCoors.z - m->pz;
			// Delegate the test that the ball gets kicked to the C implementation
			PlayerInfo_GetPlayerSpeed(&playerSpeed);
			playerSpeedMag = Sqrt(playerSpeed.x*playerSpeed.x + playerSpeed.y*playerSpeed.y + playerSpeed.z*playerSpeed.z);
			if (ObjectLogic_BeachballKickedByPlayer(distance.z, Mag2D(distance.x, distance.y), fPreviousVecSpeedMag, playerSpeedMag)) {
				VectorMath3 dir;
				float rx, ry;
				playerSpeed.z = 0.0f;
				dir.x = playerSpeed.x; dir.y = playerSpeed.y; dir.z = playerSpeed.z;
				VectorMath_Normalise(&dir);
				p->m_vecMoveSpeed.x = dir.x * BEACHBALL_SPEED_PROPORTION;
				p->m_vecMoveSpeed.y = dir.y * BEACHBALL_SPEED_PROPORTION;
				p->m_vecMoveSpeed.z = 0.3f * BEACHBALL_SPEED_PROPORTION;
				// Evaluate the game position once before passing its components to C
				PlayOneShotScriptObject(SCRIPT_SOUND_HIT_BALL, m->px, m->py, m->pz);
				rx = ((General_GetRandomNumber() % 16) - 7) / 10.0f;
				ry = ((General_GetRandomNumber() % 16) - 7) / 10.0f;
				p->m_vecTurnSpeed.x += rx;
				p->m_vecTurnSpeed.y += ry;
				if (o->m_nBeachballBounces > 0) {
					o->m_nBeachballBounces++;
				}
				if (o->m_nBeachballBounces > 0)
					ShowBeachballBounces(e, o->m_nBeachballBounces);
			}
			// Delegate the test that the ball hits the head to the C implementation
			if (ObjectLogic_BeachballHitsHead(distance.z, p->m_vecMoveSpeed.z, Mag2D(distance.x, distance.y))) {
				p->m_vecMoveSpeed.x += (General_GetRandomNumber() % 8 - 3) / 100.0f;
				p->m_vecMoveSpeed.y += (General_GetRandomNumber() % 8 - 3) / 100.0f;
				// Delegate the upward speed of the kick to the C implementation
				p->m_vecMoveSpeed.z = ObjectLogic_BeachballKickSpeed(p->m_vecMoveSpeed.z);
				// Evaluate the game position once before passing its components to C
				PlayOneShotScriptObject(SCRIPT_SOUND_HIT_BALL, m->px, m->py, m->pz);
				p->m_vecTurnSpeed.x += (General_GetRandomNumber() % 16 - 7) / 10.0f;
				p->m_vecTurnSpeed.y += (General_GetRandomNumber() % 16 - 7) / 10.0f;
				o->m_nBeachballBounces++;
				o->m_nBeachballBounces = General_MinInt(o->m_nBeachballBounces, BEACHBALL_MAX_SCORE);
				ShowBeachballBounces(e, o->m_nBeachballBounces);
			}
		}
	}
	if (ent->bIsBIGBuilding) {
		ent->bIsInSafePosition = true;
	}
}

// A splash of water at a point beside the yacht, on the water surface
static void
YachtSplash(CVector pos, float heightAboveWater, CVector dir, float size, const CRGBA *color)
{
	float fWaterLevel;
	WaterLevel_GetWaterLevelXYZ(pos.x, pos.y, pos.z, &fWaterLevel, true);
	pos.z = fWaterLevel + heightAboveWater;
	Particle_AddParticleColour(PARTICLE_BOAT_SPLASH, &pos, &dir, NULL, size, color,
		General_GetRandomNumberInRangeFloat(0.0f, 0.4f), General_GetRandomNumberInRangeFloat(0.0f, 45.0f), 0, 0);
}

// The splashes of a yacht moving on the water, side is 1 for the right side and -1 for the left
static void
YachtSplashes(CEntity *e, float side, const CRGBA *color)
{
	CPhysicalData *p = PHYS(e);
	const CMatrix *m = MAT(e);
	CVector speed = V3(p->m_vecMoveSpeed.x, p->m_vecMoveSpeed.y, p->m_vecMoveSpeed.z);
	float moveSpeedMagnitude = Sqrt(speed.x*speed.x + speed.y*speed.y + speed.z*speed.z);
	CVector right = V3(m->rx, m->ry, m->rz);
	CVector forward = V3(m->fx, m->fy, m->fz);
	CVector position = V3(m->px, m->py, m->pz);
	CColModel *colModel;
	float scaleMax, scaleMin;
	CVector dir, pos;

	if (moveSpeedMagnitude <= 0.0f)
		return;
	colModel = (CColModel*)ModelRegistry_Collision(ModelRegistry_Get(ENT(e)->m_modelIndex));
	scaleMax = colModel->boundingBox.max.y * 0.85f;

	// The bow wave
	dir = V3_Sub(V3_Add(speed, V3_Scale(right, side * 0.3f)), V3_Scale(forward, 0.5f));
	dir.z += 0.05f * moveSpeedMagnitude;
	pos = V3_Add(V3_Add(V3_Scale(forward, scaleMax), V3_Scale(right, side * 2.25f)), position);
	YachtSplash(pos, 0.75f, dir, 1.2f * moveSpeedMagnitude, color);

	scaleMin = colModel->boundingBox.min.y;

	// The wake at the stern
	dir = V3_Sub(speed, V3_Scale(forward, 0.5f));
	dir.z += 0.05f * moveSpeedMagnitude;

	pos = V3_Add(V3_Add(V3_Scale(forward, scaleMin), V3_Scale(right, side * 4.5f)), position);
	YachtSplash(pos, 0.55f, dir, 0.9f, color);

	pos = V3_Add(V3_Add(V3_Scale(forward, scaleMin * 1.1f), V3_Scale(right, side * 2.25f)), position);
	YachtSplash(pos, 0.55f, dir, 0.9f, color);

	// Only the right side has the fourth splash
	if (side > 0.0f) {
		pos = V3_Add(V3_Sub(V3_Scale(forward, scaleMin * 1.1f), V3_Scale(right, 0.05f)), position);
		YachtSplash(pos, 0.55f, dir, 0.9f, color);
	}
}

void
Object_RenderImpl(CEntity *e)
{
	CObjectState *o = OBJ(e);
	uint8 red, green, blue;
	int alpha;
	CRGBA color;

	if (ENT(e)->bDoNotRender)
		return;

	if (o->m_nRefModelIndex != -1 && o->ObjectCreatedBy == TEMP_OBJECT && o->bUseVehicleColours) {
		VehicleModelInfoC *mi = (VehicleModelInfoC*)ModelRegistry_Get(o->m_nRefModelIndex); // rouz edit (ChatGPT)
		assert(ModelData(o->m_nRefModelIndex)->m_type == MITYPE_VEHICLE);
		VehicleModelInfo_SetVehicleColour(mi, o->m_colour1, o->m_colour2);
	}

	// Delegate the colour channels of the spray to the C implementation
	red = ObjectLogic_RenderColorChannel(TimeCycle_GetDirectionalRed(), TimeCycle_GetAmbientRed_Obj());
	green = ObjectLogic_RenderColorChannel(TimeCycle_GetDirectionalGreen(), TimeCycle_GetAmbientGreen_Obj());
	blue = ObjectLogic_RenderColorChannel(TimeCycle_GetDirectionalBlue(), TimeCycle_GetAmbientBlue_Obj());

	alpha = General_GetRandomNumberInRangeInt(196, 225);

	color.r = red; color.g = green; color.b = blue; color.a = (uint8)alpha;

	if (ENT(e)->m_modelIndex == MI_YT_MAIN_BODY)
		YachtSplashes(e, 1.0f, &color);

	if (ENT(e)->m_modelIndex == MI_YT_MAIN_BODY2)
		YachtSplashes(e, -1.0f, &color);

	Entity_RenderImpl(e);
}

// CMatrix * CVector: the matrix applied to a point
static CVector
MatTimesPoint(const CMatrix *m, CVector v)
{
	VectorMath3 in = { v.x, v.y, v.z };
	VectorMath3 r = VectorMath_MatrixTimesVector((const float (*)[4])m->f, in);
	return V3(r.x, r.y, r.z);
}

static CRGBA
RGBA(uint8 r, uint8 g, uint8 b, uint8 a)
{
	CRGBA c;
	c.r = r; c.g = g; c.b = b; c.a = a;
	return c;
}

// The object disappears and stops taking part in the physics
static void
SmashCompletely(CEntity *e)
{
	CEntityData *ent = ENT(e);
	CPhysicalData *p = PHYS(e);
	ent->bIsVisible = false;
	ent->bUsesCollision = false;
	if (!Entity_GetIsStatic(ent)) {
		Physical_RemoveFromMovingListImpl(e);
	}
	ent->bIsStatic = true;
	ent->bExplosionProof = true;
	p->m_vecMoveSpeed.x = 0.0f; p->m_vecMoveSpeed.y = 0.0f; p->m_vecMoveSpeed.z = 0.0f;
	p->m_vecTurnSpeed.x = 0.0f; p->m_vecTurnSpeed.y = 0.0f; p->m_vecTurnSpeed.z = 0.0f;
}

// A random direction for the debris, drawn in the order x, y, z
static CVector
DebrisDir(float xy, float zmin, float zmax, float zextra)
{
	CVector d;
	d.x = General_GetRandomNumberInRangeFloat(-xy, xy);
	d.y = General_GetRandomNumberInRangeFloat(-xy, xy);
	d.z = General_GetRandomNumberInRangeFloat(zmin, zmax) + zextra;
	return d;
}

static void
AddDebris(int32 type, const CVector *pos, const CVector *dir, float size, CRGBA color, int32 rotationSpeed, int32 curFrame)
{
	Particle_AddParticleColour(type, pos, dir, NULL, size, &color, rotationSpeed, 0, curFrame, 0);
}

void
Object_ObjectDamage(CObject *object, float amount)
{
	static int8 nFrameGen = 0;
	CEntity *e = (CEntity*)object;
	CEntityData *ent = ENT(e);
	CObjectState *o = OBJ(e);
	bool bBodyCastDamageEffect = false;
	const CMatrix *m = MAT(e);
	CColModel *colModel = (CColModel*)ModelRegistry_Collision(ModelRegistry_Get(ent->m_modelIndex));
	CVector vecPos;
	float fDirectionZ;
	int32 i;

	if (!o->m_nCollisionDamageEffect || !ent->bUsesCollision)
		return;
	if (!((amount * o->m_fCollisionDamageMultiplier > 150.0f || bBodyCastDamageEffect) && o->m_nCollisionDamageEffect))
		return;

	vecPos = V3(m->px, m->py, m->pz);
	fDirectionZ = 0.0002f * amount;
	switch (o->m_nCollisionDamageEffect) {
		case DAMAGE_EFFECT_CHANGE_MODEL:
			ent->bRenderDamaged = true;
			return;
		case DAMAGE_EFFECT_SPLIT_MODEL:
			return;
		case DAMAGE_EFFECT_SMASH_AND_DAMAGE_TRAFFICLIGHTS:
		{
			static CRGBA debrisColor = { .r = 0xc8, .g = 0xc8, .b = 0xc8, .a = 0xff };
			CVector min, max, temp;
			if (ent->bRenderDamaged) {
				break;
			}
			ent->bRenderDamaged = true;
			min = V3_Scale(V3(colModel->boundingBox.min.x, colModel->boundingBox.min.y, colModel->boundingBox.min.z), 0.85f);
			max = V3_Scale(V3(colModel->boundingBox.max.x, colModel->boundingBox.max.y, colModel->boundingBox.max.z), 0.85f);
			min.z = max.z;
			min = MatTimesPoint(m, min);
			max = MatTimesPoint(m, max);
			temp = V3_Scale(V3_Sub(max, min), 0.02f);
			// Debris along the top of the traffic light
			for (i = 0; i < 50; i++) {
				CVector vecDir = DebrisDir(0.35f, 0.10f, 0.25f, 0.0f);
				int32 currentFrame;
				CVector pos;
				float fSize, fColorFactor;
				CRGBA color;
				int32 nRotationSpeed;
				++nFrameGen;
				currentFrame = nFrameGen & 3;
				pos = V3_Add(min, V3_Scale(temp, (float)i));
				fSize = General_GetRandomNumberInRangeFloat(0.02f, 0.20f);
				fColorFactor = General_GetRandomNumberInRangeFloat(0.6f, 1.2f);
				color = debrisColor;
				color.r *= fColorFactor;
				color.g *= fColorFactor;
				nRotationSpeed = General_GetRandomNumberInRangeFloat(-0.40f, 0.40f);
				AddDebris(PARTICLE_CAR_DEBRIS, &pos, &vecDir, fSize, color, nRotationSpeed, currentFrame);
			}
			// Evaluate the game position once before passing its components to C
			PlayOneShotScriptObject(SCRIPT_SOUND_METAL_COLLISION, min.x, min.y, min.z);
			break;
		}
		case DAMAGE_EFFECT_CHANGE_THEN_SMASH:
			if (!ent->bRenderDamaged) {
				ent->bRenderDamaged = true;
				return;
			}
			// fall through
		case DAMAGE_EFFECT_SMASH_COMPLETELY:
			SmashCompletely(e);
			break;
		case DAMAGE_EFFECT_SMASH_CARDBOARD_COMPLETELY:
		case DAMAGE_EFFECT_SMASH_YELLOW_TARGET_COMPLETELY:
		{
			const CRGBA color = { .r = 96, .g = 48, .b = 0, .a = 255 };
			SmashCompletely(e);
			// Brown or yellow debris
			for (i = 0; i < 25; i++) {
				CVector vecDir = DebrisDir(0.35f, 0.10f, 0.25f, fDirectionZ);
				int32 currentFrame;
				CRGBA randomColor;
				float fSize;
				int32 nRotationSpeed;
				++nFrameGen;
				currentFrame = nFrameGen & 3;
				randomColor = color;
				switch (o->m_nCollisionDamageEffect) {
					case DAMAGE_EFFECT_SMASH_CARDBOARD_COMPLETELY: {
						float fRandom = General_GetRandomNumberInRangeFloat(0.01f, 1.0f);
						randomColor.r *= fRandom;
						randomColor.g *= fRandom;
						randomColor.b *= fRandom;
						break;
					}
					case DAMAGE_EFFECT_SMASH_YELLOW_TARGET_COMPLETELY: {
						randomColor.r = 0xff;
						randomColor.g = 0xfc;
						break;
					}
				}
				fSize = General_GetRandomNumberInRangeFloat(0.02f, 0.20f);
				nRotationSpeed = General_GetRandomNumberInRangeInt(-40, 40);
				AddDebris(PARTICLE_CAR_DEBRIS, &vecPos, &vecDir, fSize, randomColor, nRotationSpeed, currentFrame);
			}
			// Evaluate the game position once before passing its components to C
			PlayOneShotScriptObject(SCRIPT_SOUND_BOX_DESTROYED_2, vecPos.x, vecPos.y, vecPos.z);
			break;
		}
		case DAMAGE_EFFECT_SMASH_WOODENBOX_COMPLETELY:
		{
			static const CRGBA color = { .r = 128, .g = 128, .b = 128, .a = 255 };
			SmashCompletely(e);
			// Grey splinters
			for (i = 0; i < 45; i++) {
				CVector vecDir = DebrisDir(0.35f, 0.10f, 0.25f, fDirectionZ);
				int32 currentFrame;
				float fRandom, fSize;
				CRGBA randomColor;
				int32 nRotationSpeed;
				++nFrameGen;
				currentFrame = nFrameGen & 3;
				fRandom = General_GetRandomNumberInRangeFloat(0.5f, 1.0f);
				randomColor = RGBA((uint8)(color.r * fRandom), (uint8)(color.g * fRandom), (uint8)(color.b * fRandom), color.a);
				fSize = General_GetRandomNumberInRangeFloat(0.02f, 0.20f);
				nRotationSpeed = General_GetRandomNumberInRangeInt(-40, 40);
				AddDebris(PARTICLE_CAR_DEBRIS, &vecPos, &vecDir, fSize, randomColor, nRotationSpeed, currentFrame);
			}
			// Evaluate the game position once before passing its components to C
			PlayOneShotScriptObject(SCRIPT_SOUND_BOX_DESTROYED_1, vecPos.x, vecPos.y, vecPos.z);
			break;
		}
		case DAMAGE_EFFECT_SMASH_TRAFFICCONE_COMPLETELY:
		case DAMAGE_EFFECT_BURST_BEACHBALL:
		case DAMAGE_EFFECT_SMASH_BARPOST_COMPLETELY:
		{
			const CRGBA color1 = { .r = 200, .g = 0, .b = 0, .a = 255 };
			const CRGBA color2 = { .r = 200, .g = 200, .b = 200, .a = 255 };
			int32 count = o->m_nCollisionDamageEffect == DAMAGE_EFFECT_SMASH_BARPOST_COMPLETELY ? 32 : 10;
			SmashCompletely(e);
			// Red and white pieces
			for (i = 0; i < count; i++) {
				CVector vecDir = DebrisDir(0.35f, 0.10f, 0.25f, fDirectionZ);
				int32 currentFrame;
				float fSize;
				int32 nRotationSpeed;
				++nFrameGen;
				currentFrame = nFrameGen & 3;
				fSize = General_GetRandomNumberInRangeFloat(0.02f, 0.20f);
				nRotationSpeed = General_GetRandomNumberInRangeInt(-40, 40);
				AddDebris(PARTICLE_CAR_DEBRIS, &vecPos, &vecDir, fSize, (nFrameGen & 1) ? color1 : color2, nRotationSpeed, currentFrame);
			}
			// Evaluate the game position once before passing its components to C
			if (o->m_nCollisionDamageEffect == DAMAGE_EFFECT_BURST_BEACHBALL)
				PlayOneShotScriptObject(SCRIPT_SOUND_HIT_BALL, vecPos.x, vecPos.y, vecPos.z);
			else if (o->m_nCollisionDamageEffect == DAMAGE_EFFECT_SMASH_BARPOST_COMPLETELY)
				PlayOneShotScriptObject(SCRIPT_SOUND_METAL_COLLISION, vecPos.x, vecPos.y, vecPos.z);
			else
				PlayOneShotScriptObject(SCRIPT_SOUND_TIRE_COLLISION, vecPos.x, vecPos.y, vecPos.z);
			break;
		}
		case DAMAGE_EFFECT_SMASH_NEWSTANDNEW1:
		case DAMAGE_EFFECT_SMASH_NEWSTANDNEW2:
		case DAMAGE_EFFECT_SMASH_NEWSTANDNEW3:
		case DAMAGE_EFFECT_SMASH_NEWSTANDNEW4:
		case DAMAGE_EFFECT_SMASH_NEWSTANDNEW5:
		{
			static const CRGBA secondParticleColors[4] = {
				{ .r = 0xA0, .g = 0x60, .b = 0x60, .a = 0xFF },
				{ .r = 0x60, .g = 0xA0, .b = 0x60, .a = 0xFF },
				{ .r = 0x60, .g = 0x60, .b = 0xA0, .a = 0xFF },
				{ .r = 0xA0, .g = 0xA0, .b = 0xA0, .a = 0xFF }
			};
			unsigned char debrisColors1[4] = { 0, 0, 0, 0 };
			unsigned char debrisColors2[4] = { 0, 0, 0, 0 };
			CRGBA possibleColor1, possibleColor2;
			SmashCompletely(e);
			// Delegate the colours of the debris to the C implementation
			ObjectLogic_SmashDebrisColors(o->m_nCollisionDamageEffect, debrisColors1, debrisColors2);
			possibleColor1 = RGBA(debrisColors1[0], debrisColors1[1], debrisColors1[2], debrisColors1[3]);
			possibleColor2 = RGBA(debrisColors2[0], debrisColors2[1], debrisColors2[2], debrisColors2[3]);
			// Paper and the paint of the stand
			for (i = 0; i < 16; i++) {
				CVector vecDir = DebrisDir(0.35f, 0.10f, 0.15f, fDirectionZ);
				float fSize = General_GetRandomNumberInRangeFloat(0.02f, 0.20f);
				int32 nRotationSpeed = General_GetRandomNumberInRangeInt(-40, 40);
				int32 nCurFrame;
				++nFrameGen;
				nCurFrame = nFrameGen & 0x3;
				AddDebris(PARTICLE_CAR_DEBRIS, &vecPos, &vecDir, fSize, (nFrameGen & 0x1) ? possibleColor1 : possibleColor2, nRotationSpeed, nCurFrame);
				if (!(i % 7)) {
					int32 nSecondRotationSpeed;
					vecDir = V3_Scale(vecDir, 0.5f);
					nSecondRotationSpeed = General_GetRandomNumberInRangeInt(-40, 40);
					AddDebris(PARTICLE_DEBRIS, &vecPos, &vecDir, 0.1f, secondParticleColors[nFrameGen & 3], nSecondRotationSpeed, 1);
				}
			}
			// Evaluate the game position once before passing its components to C
			PlayOneShotScriptObject(SCRIPT_SOUND_METAL_COLLISION, vecPos.x, vecPos.y, vecPos.z);
			break;
		}
		case DAMAGE_EFFECT_SMASH_VEGPALM:
		{
			static const CRGBA primaryColor1 = { .r = 0x39, .g = 0x4D, .b = 0x29, .a = 0xff };
			static const CRGBA primaryColor2 = { .r = 0x94, .g = 0x7D, .b = 0x73, .a = 0xff };
			static const CRGBA secondaryColor = { .r = 0x9A, .g = 0x99, .b = 0x99, .a = 0x3E };
			float fRadius;
			SmashCompletely(e);
			fRadius = colModel->boundingSphere.radius;
			// Leaves and bark up the trunk
			for (i = 0; i < 32; i++) {
				CVector particleDir = DebrisDir(0.25f, -0.05f, 0.05f, fDirectionZ);
				CVector particlePos = vecPos;
				int32 nRotationSpeed, nCurFrame;
				float fSize;
				particlePos.z += General_GetRandomNumberInRangeFloat(0.0f, 1.0f) * fRadius;
				++nFrameGen;
				nRotationSpeed = General_GetRandomNumberInRangeInt(-40, 40);
				nCurFrame = nFrameGen & 0x3;
				fSize = General_GetRandomNumberInRangeFloat(0.02f, 0.20f);
				AddDebris(PARTICLE_CAR_DEBRIS, &particlePos, &particleDir, fSize, (nFrameGen & 1) ? primaryColor1 : primaryColor2, nRotationSpeed, nCurFrame);
				if ((i % 7) == 0)
					AddDebris(PARTICLE_DEBRIS, &particlePos, &particleDir, 0.3f, secondaryColor, nRotationSpeed, 0);
			}
			// Evaluate the game position once before passing its components to C
			PlayOneShotScriptObject(SCRIPT_SOUND_BOX_DESTROYED_2, vecPos.x, vecPos.y, vecPos.z);
			break;
		}
		case DAMAGE_EFFECT_SMASH_BLACKBAG:
		case DAMAGE_EFFECT_SMASH_BEACHLOUNGE_WOOD:
		case DAMAGE_EFFECT_SMASH_BEACHLOUNGE_TOWEL:
		{
			unsigned char debrisColors1[4] = { 0, 0, 0, 0 };
			unsigned char debrisColors2[4] = { 0, 0, 0, 0 };
			CRGBA possibleColor1, possibleColor2;
			SmashCompletely(e);
			// Delegate the colours of the debris to the C implementation
			ObjectLogic_SmashDebrisColors(o->m_nCollisionDamageEffect, debrisColors1, debrisColors2);
			possibleColor1 = RGBA(debrisColors1[0], debrisColors1[1], debrisColors1[2], debrisColors1[3]);
			possibleColor2 = RGBA(debrisColors2[0], debrisColors2[1], debrisColors2[2], debrisColors2[3]);
			// Bits of the bag or the lounger
			for (i = 0; i < 16; i++) {
				CVector vecDir = DebrisDir(0.35f, 0.10f, 0.25f, fDirectionZ);
				int32 nCurFrame;
				float fSize;
				int32 nRotationSpeed;
				++nFrameGen;
				nCurFrame = nFrameGen & 0x3;
				fSize = General_GetRandomNumberInRangeFloat(0.02f, 0.20f);
				nRotationSpeed = General_GetRandomNumberInRangeInt(-40, 40);
				AddDebris(PARTICLE_CAR_DEBRIS, &vecPos, &vecDir, fSize, (nFrameGen & 0x1) ? possibleColor1 : possibleColor2, nRotationSpeed, nCurFrame);
			}
			// Evaluate the game position once before passing its components to C
			if (o->m_nCollisionDamageEffect == DAMAGE_EFFECT_SMASH_BLACKBAG)
				PlayOneShotScriptObject(SCRIPT_SOUND_BOX_DESTROYED_2, vecPos.x, vecPos.y, vecPos.z);
			else if (o->m_nCollisionDamageEffect == DAMAGE_EFFECT_SMASH_BEACHLOUNGE_WOOD)
				PlayOneShotScriptObject(SCRIPT_SOUND_METAL_COLLISION, vecPos.x, vecPos.y, vecPos.z);
			break;
		}
		default:
			DEV("Unhandled collision damage effect id: %d\n", o->m_nCollisionDamageEffect);
			return;
	}
}
//- rouz edit (Claude)
