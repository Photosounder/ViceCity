//+ rouz edit (Claude)
// CEntity's model and RenderWare object handling, formerly in Entity.cpp
#include "common.h"
#include "RwHelper.h"
#include <rphanim.h>
#include <rpskin.h>
#include "ModelIndices.h"
#include "MemoryHeap.h"
#include "Entity.h"
#include "ObjectLayout.h"
#include "SimpleModelInfo.h"
#include "Zones.h"
#include "Glass.h"
#include "Weather.h"
#include "Timer.h"
#include "WindModifiers.h"
#include "WindModifiers_backend.h"
#include "SaveBuf.h"
#include "References.h"
#include "General.h"
#include "Camera.h"
#include "Shadows.h"
#include "Coronas.h"
#include "PointLights.h"
#include "MotionBlurStreaks.h"
#include "TrafficLights.h"
#include "Pickups.h"
#include "Timecycle.h"
#include "World.h"
#ifdef REVC_SOFTWARE_POLYGONS
#include "SoftwarePolygons.h"
#endif
#include "VectorMath.h"
#include <string.h>

int gBuildings;

#define ENT(e) Entity_GetData(e)
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable(e)->m_matrix)

void
Entity_SetModelIndexImpl(CEntity *e, uint32 id)
{
	ENT(e)->m_modelIndex = id;
	ENT(e)->bHasPreRenderEffects = Entity_HasPreRenderEffects(e);
	Entity_CreateRwObject(e);
}

void
Entity_SetModelIndexNoCreateImpl(CEntity *e, uint32 id)
{
	ENT(e)->m_modelIndex = id;
	ENT(e)->bHasPreRenderEffects = Entity_HasPreRenderEffects(e);
}

// The RenderWare matrix of an atomic's or clump's frame
static RwMatrix *
RwObjectFrameMatrix(RwObject *obj)
{
	if(RwObjectGetType(obj) == rpATOMIC)
		return RwFrameGetMatrix(RpAtomicGetFrame((RpAtomic *)obj));
	if(RwObjectGetType(obj) == rpCLUMP)
		return RwFrameGetMatrix(RpClumpGetFrame((RpClump *)obj));
	return NULL;
}

void
Entity_CreateRwObjectImpl(CEntity *e)
{
	void *mi;
	RwObject *obj;

	mi = ModelRegistry_Get(ENT(e)->m_modelIndex);

	PUSH_MEMID(MEMID_WORLD);
	ENT(e)->m_rwObject = ModelInfo_CreateInstance(mi);
	POP_MEMID();

	obj = (RwObject*)ENT(e)->m_rwObject;
	if(obj){
		if(ENT(e)->m_type == ENTITY_TYPE_BUILDING)
			gBuildings++;
		if(RwObjectGetType(obj) == rpATOMIC || RwObjectGetType(obj) == rpCLUMP)
			Matrix_AttachRW(MAT(e), RwObjectFrameMatrix(obj), false);

		BaseModelInfo_AddRef(ModelInfo_GetData(mi));
	}
}

void
Entity_AttachToRwObjectImpl(CEntity *e, void *o)
{
	RwObject *obj = (RwObject*)o;
	ENT(e)->m_rwObject = obj;
	if(obj){
		if(RwObjectGetType(obj) == rpATOMIC || RwObjectGetType(obj) == rpCLUMP)
			Matrix_Attach(MAT(e), RwObjectFrameMatrix(obj), false);

		BaseModelInfo_AddRef(ModelInfo_GetData(ModelRegistry_Get(ENT(e)->m_modelIndex)));
	}
}

void
Entity_DetachFromRwObjectImpl(CEntity *e)
{
	if(ENT(e)->m_rwObject)
		BaseModelInfo_RemoveRef(ModelInfo_GetData(ModelRegistry_Get(ENT(e)->m_modelIndex)));
	ENT(e)->m_rwObject = NULL;
	Matrix_Detach(MAT(e));
}

RpAtomic*
AtomicRemoveAnimFromSkinCB(RpAtomic *atomic, void *data)
{
	if(RpSkinGeometryGetSkin(RpAtomicGetGeometry(atomic))){
		RpHAnimHierarchy *hier = RpSkinAtomicGetHAnimHierarchy(atomic);
		// Destroy the animation left on the skin's hierarchy
		if(hier)
			RpHAnimHierarchyDestroyCurrentAnim(hier);
	}
	return atomic;
}

void
Entity_DeleteRwObjectImpl(CEntity *e)
{
	RwFrame *f;
	RwObject *obj;

	Matrix_Detach(MAT(e));
	obj = (RwObject*)ENT(e)->m_rwObject;
	if(obj){
		if(RwObjectGetType(obj) == rpATOMIC){
			f = RpAtomicGetFrame((RpAtomic*)obj);
			RpAtomicDestroy((RpAtomic*)obj);
			RwFrameDestroy(f);
		}else if(RwObjectGetType(obj) == rpCLUMP){
			if(IsClumpSkinned((RpClump*)obj))
				RpClumpForAllAtomics((RpClump*)obj, AtomicRemoveAnimFromSkinCB, NULL);
			RpClumpDestroy((RpClump*)obj);
		}
		ENT(e)->m_rwObject = NULL;
		BaseModelInfo_RemoveRef(ModelInfo_GetData(ModelRegistry_Get(ENT(e)->m_modelIndex)));
		if(ENT(e)->m_type == ENTITY_TYPE_BUILDING)
			gBuildings--;
	}
}

void
Entity_UpdateRwFrame(CEntity *e)
{
	if(ENT(e)->m_rwObject)
		RwFrameUpdateObjects((RwFrame*)rwObjectGetParent(ENT(e)->m_rwObject));
}

void
Entity_UpdateRpHAnimImpl(CEntity *e)
{
	RpClump *clump = (RpClump*)ENT(e)->m_rwObject;
	if(IsClumpSkinned(clump)){
		RpHAnimHierarchy *hier = (RpHAnimHierarchy*)GetAnimHierarchyFromSkinClump(clump);
		RpHAnimHierarchyUpdateMatrices(hier);
	}
}

bool
Entity_HasPreRenderEffects(CEntity *e)
{
	int16 mi = ENT(e)->m_modelIndex;
	return IsTreeModel(mi) ||
	   mi == MI_COLLECTABLE1 ||
	   mi == MI_MONEY ||
	   mi == MI_CARMINE ||
	   mi == MI_NAUTICALMINE ||
	   mi == MI_BRIEFCASE ||
	   mi == MI_GRENADE ||
	   mi == MI_MOLOTOV ||
	   mi == MI_MISSILE ||
	   mi == MI_BEACHBALL ||
	   IsGlass(mi) ||
	   ENT(e)->m_type == ENTITY_TYPE_OBJECT && ((CObjectStruct*)e)->object.bIsPickup ||
	   IsLightWithPreRenderEffects(mi);
}

// The plain data of an entity: there is no vtable, an entity starts with its CPlaceable part
CEntityData *
Entity_GetData(CEntity *entity)
{
	return &((CEntityStruct*)entity)->entity;
}

CPlaceableData *
Entity_GetPlaceable(CEntity *entity)
{
	return &((CEntityStruct*)entity)->placeable;
}

void
Entity_UpdateMatrixRW(CEntity *e)
{
	Matrix_UpdateRW(MAT(e));
}

// CMatrix::operator=, which also refreshes an attached RenderWare matrix
void
Entity_SetMatrix(CEntity *e, const CMatrix *matrix)
{
	CMatrix *m = MAT(e);
	memcpy(m->f, matrix->f, sizeof(m->f));
	if(m->m_attachment)
		Matrix_UpdateRW(m);
}

void
Entity_SetupBigBuilding(CEntity *e)
{
	SimpleModelInfoC *mi;
	CMatrix *m = MAT(e);
	ZonesPosition pos = { m->px, m->py, m->pz };

	mi = (SimpleModelInfoC*)ModelRegistry_Get(ENT(e)->m_modelIndex);
	ENT(e)->bIsBIGBuilding = true;
	ENT(e)->bStreamingDontDelete = true;
	ENT(e)->bUsesCollision = false;
	ENT(e)->m_level = Zones_GetLevelFromPosition(pos);
	if(mi->simple.m_lodDistances[0] <= 2000.0f)
		ENT(e)->bStreamBIGBuilding = true;
	if(mi->simple.m_lodDistances[0] > 2500.0f || mi->simple.m_ignoreDrawDist)
		ENT(e)->m_level = LEVEL_GENERIC;
	else if(ENT(e)->m_level == LEVEL_GENERIC)
		printf("%s isn't in a level\n", mi->base.m_name);
}

float WindTabel[] = {
	1.0f, 0.5f, 0.2f, 0.7f, 0.4f, 1.0f, 0.5f, 0.3f,
	0.2f, 0.1f, 0.7f, 0.6f, 0.3f, 1.0f, 0.5f, 0.2f,
};

void
Entity_ModifyMatrixForTreeInWind(CEntity *e)
{
	CMatrix mat;

	if(Timer_GetIsPaused())
		return;

	// A matrix attached to the entity's RenderWare matrix, as CMatrix mat(GetMatrix().m_attachment)
	mat.m_attachment = NULL;
	mat.m_hasRwMatrix = false;
	Matrix_Attach(&mat, MAT(e)->m_attachment, false);

	// Delegate the lean of the tree in the wind to the C implementation
	mat.ux = Entity_TreeWindSway(Weather_Wind, ENT(e)->m_randomSeed, (*Timer_GetTimeInMilliseconds()), (uint16)(uintptr)e, IsPalmTreeModel(ENT(e)->m_modelIndex));
	mat.uy = mat.ux;

	WindModifiers_FindWindModifier(WindModifiers_BackendVector(&MAT(e)->px), &mat.ux, &mat.uy);

	Matrix_UpdateRW(&mat);
	Entity_UpdateRwFrame(e);
	Matrix_Destruct(&mat);
}

// unused
void
Entity_ModifyMatrixForBannerInWind(CEntity *e)
{
	uint16 t;
	float strength, flutter;
	CMatrix *m = MAT(e);
	VectorMath3 fwd, up, right;

	if(Timer_GetIsPaused())
		return;

	if(Weather_Wind < 0.1f)
		strength = 0.2f;
	else if(Weather_Wind < 0.8f)
		strength = 0.43f;
	else
		strength = 0.66f;

	t = ((int)(m->px + m->py) << 10) + 16*(*Timer_GetTimeInMilliseconds());
	// Delegate the flutter to the C implementation
	flutter = Entity_BannerFlutter(t, strength);

	// right = CrossProduct(forward, up) flattened and normalised, up = right * flutter
	fwd.x = m->fx; fwd.y = m->fy; fwd.z = m->fz;
	up.x = m->ux; up.y = m->uy; up.z = m->uz;
	right = VectorMath_Cross(fwd, up);
	right.z = 0.0f;
	VectorMath_Normalise(&right);
	up.x = right.x * flutter;
	up.y = right.y * flutter;
	up.z = Entity_BannerUpZ(flutter);
	right = VectorMath_Cross(fwd, up);
	m->rx = right.x; m->ry = right.y; m->rz = right.z;
	m->ux = up.x; m->uy = up.y; m->uz = up.z;

	Matrix_UpdateRW(m);
	Entity_UpdateRwFrame(e);
}

void
Entity_PreRenderForGlassWindow(CEntity *e)
{
	if(((SimpleModelInfoC*)ModelRegistry_Get(ENT(e)->m_modelIndex))->simple.m_isArtistGlass)
		return;
	Glass_AskForObjectToBeRenderedInGlass(e);
	ENT(e)->bIsVisible = false;
}

RpMaterial*
SetAtomicAlphaCB(RpMaterial *material, void *data)
{
	((RwRGBA*)RpMaterialGetColor(material))->alpha = (uint8)(uintptr)data;
	return material;
}

RpAtomic*
SetClumpAlphaCB(RpAtomic *atomic, void *data)
{
	RpGeometry *geometry = RpAtomicGetGeometry(atomic);
	RpGeometrySetFlags(geometry, RpGeometryGetFlags(geometry) | rpGEOMETRYMODULATEMATERIALCOLOR);
	RpGeometryForAllMaterials(geometry, SetAtomicAlphaCB, data);
	return atomic;
}

void
Entity_SetRwObjectAlpha(CEntity *e, int32 alpha)
{
	RwObject *obj = (RwObject*)ENT(e)->m_rwObject;
	if (obj != NULL) {
		switch (RwObjectGetType(obj)) {
		case rpATOMIC: {
			RpGeometry *geometry = RpAtomicGetGeometry((RpAtomic*)obj);
			RpGeometrySetFlags(geometry, RpGeometryGetFlags(geometry) | rpGEOMETRYMODULATEMATERIALCOLOR);
			RpGeometryForAllMaterials(geometry, SetAtomicAlphaCB, (void*)(intptr)alpha);
			break;
		}
		case rpCLUMP:
			RpClumpForAllAtomics((RpClump*)obj, SetClumpAlphaCB, (void*)(intptr)alpha);
			break;
		}
	}
}

#ifdef COMPATIBLE_SAVES
void
Entity_SaveEntityFlags(CEntity *e, uint8 **buf)
{
	CEntityData *d = ENT(e);
	uint32 tmp = 0;
	tmp |= (d->m_type & (BIT(3) - 1));
	tmp |= (d->m_status & (BIT(5) - 1)) << 3;

	if (d->bUsesCollision) tmp |= BIT(8);
	if (d->bCollisionProcessed) tmp |= BIT(9);
	if (d->bIsStatic)  tmp |= BIT(10);
	if (d->bHasContacted) tmp |= BIT(11);
	if (d->bPedPhysics) tmp |= BIT(12);
	if (d->bIsStuck) tmp |= BIT(13);
	if (d->bIsInSafePosition) tmp |= BIT(14);
	if (d->bUseCollisionRecords) tmp |= BIT(15);

	if (d->bWasPostponed) tmp |= BIT(16);
	if (d->bExplosionProof) tmp |= BIT(17);
	if (d->bIsVisible)  tmp |= BIT(18);
	if (d->bHasCollided) tmp |= BIT(19);
	if (d->bRenderScorched) tmp |= BIT(20);
	if (d->bHasBlip) tmp |= BIT(21);
	if (d->bIsBIGBuilding) tmp |= BIT(22);
	if (d->bStreamBIGBuilding) tmp |= BIT(23);

	if (d->bRenderDamaged) tmp |= BIT(24);
	if (d->bBulletProof) tmp |= BIT(25);
	if (d->bFireProof) tmp |= BIT(26);
	if (d->bCollisionProof)  tmp |= BIT(27);
	if (d->bMeleeProof) tmp |= BIT(28);
	if (d->bOnlyDamagedByPlayer) tmp |= BIT(29);
	if (d->bStreamingDontDelete) tmp |= BIT(30);
	if (d->bRemoveFromWorld) tmp |= BIT(31);

	WriteSaveBuf(buf, &tmp, sizeof(tmp));

	tmp = 0;

	if (d->bHasHitWall) tmp |= BIT(0);
	if (d->bImBeingRendered)  tmp |= BIT(1);
	if (d->bTouchingWater) tmp |= BIT(2);
	if (d->bIsSubway) tmp |= BIT(3);
	if (d->bDrawLast) tmp |= BIT(4);
	if (d->bNoBrightHeadLights) tmp |= BIT(5);
	if (d->bDoNotRender) tmp |= BIT(6);
	if (d->bDistanceFade) tmp |= BIT(7);

	if (d->m_flagE1) tmp |= BIT(8);
	if (d->bDontCastShadowsOn) tmp |= BIT(9);
	if (d->bOffscreen) tmp |= BIT(10);
	if (d->bIsStaticWaitingForCollision) tmp |= BIT(11);
	if (d->bDontStream) tmp |= BIT(12);
	if (d->bUnderwater) tmp |= BIT(13);
	if (d->bHasPreRenderEffects) tmp |= BIT(14);
	if (d->bDrawFarAway) tmp |= BIT(15);

	WriteSaveBuf(buf, &tmp, sizeof(tmp));
}

void
Entity_LoadEntityFlags(CEntity *e, uint8 **buf)
{
	CEntityData *d = ENT(e);
	uint32 tmp;
	ReadSaveBuf(&tmp, buf, sizeof(tmp));
	d->m_type = (tmp & ((BIT(3) - 1)));
	d->m_status = ((tmp >> 3) & (BIT(5) - 1));

	d->bUsesCollision = !!(tmp & BIT(8));
	d->bCollisionProcessed = !!(tmp & BIT(9));
	d->bIsStatic = !!(tmp & BIT(10));
	d->bHasContacted = !!(tmp & BIT(11));
	d->bPedPhysics = !!(tmp & BIT(12));
	d->bIsStuck = !!(tmp & BIT(13));
	d->bIsInSafePosition = !!(tmp & BIT(14));
	d->bUseCollisionRecords = !!(tmp & BIT(15));

	d->bWasPostponed = !!(tmp & BIT(16));
	d->bExplosionProof = !!(tmp & BIT(17));
	d->bIsVisible = !!(tmp & BIT(18));
	d->bHasCollided = !!(tmp & BIT(19));
	d->bRenderScorched = !!(tmp & BIT(20));
	d->bHasBlip = !!(tmp & BIT(21));
	d->bIsBIGBuilding = !!(tmp & BIT(22));
	d->bStreamBIGBuilding = !!(tmp & BIT(23));

	d->bRenderDamaged = !!(tmp & BIT(24));
	d->bBulletProof = !!(tmp & BIT(25));
	d->bFireProof = !!(tmp & BIT(26));
	d->bCollisionProof = !!(tmp & BIT(27));
	d->bMeleeProof = !!(tmp & BIT(28));
	d->bOnlyDamagedByPlayer = !!(tmp & BIT(29));
	d->bStreamingDontDelete = !!(tmp & BIT(30));
	d->bRemoveFromWorld = !!(tmp & BIT(31));

	ReadSaveBuf(&tmp, buf, sizeof(tmp));

	d->bHasHitWall = !!(tmp & BIT(0));
	d->bImBeingRendered = !!(tmp & BIT(1));
	d->bTouchingWater = !!(tmp & BIT(2));
	d->bIsSubway = !!(tmp & BIT(3));
	d->bDrawLast = !!(tmp & BIT(4));
	d->bNoBrightHeadLights = !!(tmp & BIT(5));
	d->bDoNotRender = !!(tmp & BIT(6));
	d->bDistanceFade = !!(tmp & BIT(7));

	d->m_flagE1 = !!(tmp & BIT(8));
	d->bDontCastShadowsOn = !!(tmp & BIT(9));
	d->bOffscreen = !!(tmp & BIT(10));
	d->bIsStaticWaitingForCollision = !!(tmp & BIT(11));
	d->bDontStream = !!(tmp & BIT(12));
	d->bUnderwater = !!(tmp & BIT(13));
	d->bHasPreRenderEffects = !!(tmp & BIT(14));
	d->bDrawFarAway = !!(tmp & BIT(15));
}
#endif

float *Object_GetDistToNearestTreePtr(void);
void Entity_ProcessLightsForEntity(CEntity *entity);

void
Entity_Construct(CEntity *e)
{
	// Delegate the field initialisation to the C implementation
	Entity_Init(ENT(e));
	ENT(e)->m_randomSeed = General_GetRandomNumber();
	ENT(e)->m_pFirstReference = NULL;
}

void
Entity_Destruct(CEntity *e)
{
	Entity_DeleteRwObject(e);
	References_ResolveReferences(e);
}

// The entity's matrix pushed to RenderWare and its frame updated
static void
UpdateRwMatrixAndFrame(CEntity *e)
{
	Matrix_UpdateRW(MAT(e));
	Entity_UpdateRwFrame(e);
}

// The camera's position and right vector
static void
CameraPosRight(CVector *pos, CVector *right)
{
	const CMatrix *cm = Camera_GetMatrixPtr();
	if(pos){
		pos->x = cm->px; pos->y = cm->py; pos->z = cm->pz;
	}
	if(right){
		right->x = cm->rx; right->y = cm->ry; right->z = cm->rz;
	}
}

// The ends of a streak 0.07 either side of the entity along the camera's right vector
static void
RegisterStreak(CEntity *e, uint8 r, uint8 g, uint8 b)
{
	CMatrix *m = MAT(e);
	CVector right, p1, p2;
	CameraPosRight(NULL, &right);
	p1.x = m->px - 0.07f * right.x; p1.y = m->py - 0.07f * right.y; p1.z = m->pz - 0.07f * right.z;
	p2.x = m->px + 0.07f * right.x; p2.y = m->py + 0.07f * right.y; p2.z = m->pz + 0.07f * right.z;
	MotionBlurStreaks_RegisterStreakLegacy((uintptr)e, r, g, b, p1, p2);
}

void
Entity_PreRenderImpl(CEntity *e)
{
	int16 mi = ENT(e)->m_modelIndex;
	CMatrix *m = MAT(e);

	if ((*ModelRegistry_EffectCount(ModelRegistry_Get(mi))) != 0)
		Entity_ProcessLightsForEntity(e);

	if(!ENT(e)->bHasPreRenderEffects)
		return;

	switch(ENT(e)->m_type){
	case ENTITY_TYPE_BUILDING:
		if(IsTreeModel(mi)){
			CVector cam;
			float dx, dy, dist;
			float *nearest = Object_GetDistToNearestTreePtr();
			CameraPosRight(&cam, NULL);
			dx = cam.x - m->px;
			dy = cam.y - m->py;
			dist = Sqrt(dx*dx + dy*dy);
			*nearest = General_MinFloat(*nearest, dist);
			Entity_ModifyMatrixForTreeInWind(e);
		}
		break;
	case ENTITY_TYPE_OBJECT:
		if(mi == MI_COLLECTABLE1){
			Pickups_DoCollectableEffects(e);
			UpdateRwMatrixAndFrame(e);
		}else if(mi == MI_MONEY){
			Pickups_DoMoneyEffects(e);
			UpdateRwMatrixAndFrame(e);
		}else if(mi == MI_NAUTICALMINE ||
		         mi == MI_CARMINE ||
		         mi == MI_BRIEFCASE){
			if(((CObjectStruct*)e)->object.bIsPickup){
				Pickups_DoMineEffects(e);
				UpdateRwMatrixAndFrame(e);
			}
		}else if(mi == MI_MISSILE){
			CVector pos = { m->px, m->py, m->pz };
			CVector zero = { 0.0f, 0.0f, 0.0f };
			float flicker = (General_GetRandomNumber() & 0xF)/(float)0x10;
			Shadows_StoreShadowToBeRenderedTex(SHADOWTYPE_ADDITIVE,
				gpShadowExplosionTex, &pos,
				8.0f, 0.0f, 0.0f, -8.0f,
				255, 200.0f*flicker, 160.0f*flicker, 120.0f*flicker,
				20.0f, false, 1.0f, NULL, false);
			PointLights_AddLightLegacy(POINTLIGHTS_LIGHT_POINT,
				pos, zero,
				8.0f,
				1.0f*flicker,
				0.8f*flicker,
				0.6f*flicker,
				POINTLIGHTS_FOG_NONE, true);
			Coronas_RegisterCoronaTex((uintptr)e,
				255.0f*flicker, 220.0f*flicker, 190.0f*flicker, 255,
				&pos, 6.0f*flicker, 80.0f, gpCoronaTexture[CORONA_TYPE_STAR],
				CORONA_FLARE_NONE, CORONA_REFLECTION_ON,
				CORONA_LOSCHECK_OFF, CORONA_STREAK_OFF, 0.0f);
		}else if(IsGlass(mi)){
			Entity_PreRenderForGlassWindow(e);
		}else if (((CObjectStruct*)e)->object.bIsPickup) {
			Pickups_DoPickUpEffects(e);
			UpdateRwMatrixAndFrame(e);
		} else if (mi == MI_GRENADE) {
			RegisterStreak(e, 100, 100, 100);
		} else if (mi == MI_MOLOTOV) {
			RegisterStreak(e, 0, 100, 0);
		}else if(mi == MI_BEACHBALL){
			CVector pos = { m->px, m->py, m->pz };
			Shadows_StoreShadowToBeRenderedTex(SHADOWTYPE_DARK,
				gpShadowPedTex, &pos,
				0.4f, 0.0f, 0.0f, 0.4f,
				TimeCycle_GetShadowStrength(),
				TimeCycle_GetShadowStrength(),
				TimeCycle_GetShadowStrength(),
				TimeCycle_GetShadowStrength(),
				20.0f, false, 1.0f, NULL, false);
		}
		// fall through
	case ENTITY_TYPE_DUMMY:
		if(mi == MI_TRAFFICLIGHTS){
			TrafficLights_DisplayActualLight(e);
			Shadows_StoreShadowForPole(e, 2.957f, 0.147f, 0.0f, 16.0f, 0.4f, 0);
		}else if(mi == MI_TRAFFICLIGHTS_VERTICAL){
			TrafficLights_DisplayActualLight(e);
		}else if(mi == MI_TRAFFICLIGHTS_MIAMI){
			TrafficLights_DisplayActualLight(e);
			Shadows_StoreShadowForPole(e, 4.819f, 1.315f, 0.0f, 16.0f, 0.4f, 0);
		}else if(mi == MI_TRAFFICLIGHTS_TWOVERTICAL){
			TrafficLights_DisplayActualLight(e);
			Shadows_StoreShadowForPole(e, 7.503f, 0.0f, 0.0f, 16.0f, 0.4f, 0);
		}else if(mi == MI_SINGLESTREETLIGHTS1)
			Shadows_StoreShadowForPole(e, 0.744f, 0.0f, 0.0f, 16.0f, 0.4f, 0);
		else if(mi == MI_SINGLESTREETLIGHTS2)
			Shadows_StoreShadowForPole(e, 0.043f, 0.0f, 0.0f, 16.0f, 0.4f, 0);
		else if(mi == MI_SINGLESTREETLIGHTS3)
			Shadows_StoreShadowForPole(e, 1.143f, 0.145f, 0.0f, 16.0f, 0.4f, 0);
		else if(mi == MI_DOUBLESTREETLIGHTS)
			Shadows_StoreShadowForPole(e, 0.0f, -0.048f, 0.0f, 16.0f, 0.4f, 0);
		break;
	}
}

void
Entity_RenderImpl(CEntity *e)
{
	RwObject *obj = (RwObject*)ENT(e)->m_rwObject;
	if(obj){
		ENT(e)->bImBeingRendered = true;
		if(RwObjectGetType(obj) == rpATOMIC){
			// Submit visible static entity geometry to the CPU renderer
#ifdef REVC_SOFTWARE_POLYGONS
			SoftwarePolygons_RenderAtomic(obj);
#else
			RpAtomicRender((RpAtomic*)obj);
#endif
		}else{
			// Submit vehicle and ped clump parts through the CPU path
#ifdef REVC_SOFTWARE_POLYGONS
			SoftwarePolygons_RenderClump(obj);
#else
			RpClumpRender((RpClump*)obj);
#endif
		}
		ENT(e)->bImBeingRendered = false;
	}
}

// Pointer checks of the entity classes, declared here to keep the class headers out
bool IsBuildingPointerValid(void *building);
bool IsDummyPointerValid(void *dummy);
bool Ped_IsPedPointerValid(void *ped);
bool Vehicle_IsVehiclePointerValid(void *vehicle);
bool Object_IsObjectPointerValid(void *object);

#define FRUSTUM_NORMALS ((const VectorMath3*)Camera_GetFrustumNormals())
#define CAMERA_MATRIX_F ((const float (*)[4])Camera_GetCameraMatrixF())

void
Entity_AddImpl(CEntity *e)
{
	Entity_AddToSectors(e, Entity_GetPlaceable(e), ENT(e), World_GetSector(0, 0));
}

void
Entity_RemoveImpl(CEntity *e)
{
	Entity_RemoveFromSectors(e, Entity_GetPlaceable(e), ENT(e), World_GetSector(0, 0));
}

bool
Entity_IsVisibleImpl(CEntity *e)
{
	return Entity_IsVisible(Entity_GetPlaceable(e), ENT(e), FRUSTUM_NORMALS, CAMERA_MATRIX_F);
}

bool
Entity_IsVisibleComplexImpl(CEntity *e)
{
	return Entity_IsVisibleComplex(Entity_GetPlaceable(e), ENT(e), FRUSTUM_NORMALS, CAMERA_MATRIX_F);
}

bool
Entity_IsOnScreen(CEntity *e)
{
	return Entity_GetIsOnScreen(Entity_GetPlaceable(e), ENT(e), FRUSTUM_NORMALS, CAMERA_MATRIX_F);
}

bool
Entity_GetIsOnScreenComplexImpl(CEntity *e)
{
	return Entity_GetIsOnScreenComplex(Entity_GetPlaceable(e), ENT(e), FRUSTUM_NORMALS, CAMERA_MATRIX_F);
}

bool
IsEntityPointerValid(CEntity *e)
{
	if (!e)
		return false;
	switch (ENT(e)->m_type) {
	case ENTITY_TYPE_NOTHING: return false;
	case ENTITY_TYPE_BUILDING: return IsBuildingPointerValid(e);
	case ENTITY_TYPE_VEHICLE: return Vehicle_IsVehiclePointerValid(e);
	case ENTITY_TYPE_PED: return Ped_IsPedPointerValid(e);
	case ENTITY_TYPE_OBJECT: return Object_IsObjectPointerValid(e);
	case ENTITY_TYPE_DUMMY: return IsDummyPointerValid(e);
	}
	return false;
}

void
Entity_RegisterReference(CEntity *e, CEntity **slot)
{
	References_RegisterReference(e, slot);
}
//- rouz edit (Claude)
