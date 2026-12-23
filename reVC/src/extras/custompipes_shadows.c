//+ rouz edit (Claude)
// Reflection-only temporary shadows for the software-polygon environment map, moved out of custompipes.cpp
#include "common.h"

#if defined(LIBRW) && defined(EXTENDED_PIPELINES) && defined(REVC_SOFTWARE_POLYGONS)

#include "custompipes.h"
#include "Shadows.h"
#include "ShadowMath.h"
#include "Timecycle.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "Placeable.h"
#include "HeliLayout.h"

#define SHADOW_ENTITY_MATRIX(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)

static CStoredShadow EnvMapStoredShadows[MAX_STOREDSHADOWS];
static int16 EnvMapStoredShadowCount;
static CStoredShadow EnvMapAdditionalShadows[MAX_STOREDSHADOWS];
static int16 EnvMapAdditionalShadowCount;

static CVector
ShadowEntityPosition(void *entity)
{
	CMatrix *m = SHADOW_ENTITY_MATRIX(entity);
	CVector pos;

	pos.x = m->px;
	pos.y = m->py;
	pos.z = m->pz;
	return pos;
}

static bool
SameShadowGeometry(const CStoredShadow *stored, const CStoredShadow *shadow)
{
	// Delegate the comparison of the geometry to the C implementation
	float a[7] = { stored->m_vecPos.x, stored->m_vecPos.y, stored->m_vecPos.z, stored->m_vecFront.x, stored->m_vecFront.y, stored->m_vecSide.x, stored->m_vecSide.y };
	float b[7] = { shadow->m_vecPos.x, shadow->m_vecPos.y, shadow->m_vecPos.z, shadow->m_vecFront.x, shadow->m_vecFront.y, shadow->m_vecSide.x, shadow->m_vecSide.y };

	return ShadowMath_SameGeometry(a, b);
}

static bool
IsDuplicateEnvMapShadow(const CStoredShadow *shadow)
{
	int16 i;

	// Compare the shadow geometry so main-view shadows are not added twice
	for(i = 0; i < EnvMapStoredShadowCount; i++){
		CStoredShadow *stored = &EnvMapStoredShadows[i];
		if(stored->m_pTexture == shadow->m_pTexture &&
		   stored->m_ShadowType == shadow->m_ShadowType &&
		   SameShadowGeometry(stored, shadow))
			return true;
	}

	// Compare earlier reflection-only shadows before adding another entry
	for(i = 0; i < EnvMapAdditionalShadowCount; i++){
		CStoredShadow *stored = &EnvMapAdditionalShadows[i];
		if(stored->m_pTexture == shadow->m_pTexture &&
		   stored->m_ShadowType == shadow->m_ShadowType &&
		   SameShadowGeometry(stored, shadow))
			return true;
	}

	return false;
}

// The main-view shadow queue state saved around a reflection-only registration
typedef struct
{
	int16 count;
	CStoredShadow first;
} SavedShadowQueue;

static void
IsolateShadowQueue(SavedShadowQueue *saved)
{
	// Empty the queue so the next registration lands in slot 0
	saved->count = Shadows_ShadowsStoredToBeRendered;
	if(saved->count > 0)
		saved->first = Shadows_asShadowsStored[0];
	Shadows_ShadowsStoredToBeRendered = 0;
}

static void
KeepShadowAndRestoreQueue(const SavedShadowQueue *saved)
{
	// Keep a new temporary shadow only when it is not already present in the reflection set
	if(Shadows_ShadowsStoredToBeRendered > 0){
		CStoredShadow shadow = Shadows_asShadowsStored[0];
		if(!IsDuplicateEnvMapShadow(&shadow))
			EnvMapAdditionalShadows[EnvMapAdditionalShadowCount++] = shadow;
	}

	// Restore the queue contents so the reflection cannot alter the main scene
	if(saved->count > 0)
		Shadows_asShadowsStored[0] = saved->first;
	Shadows_ShadowsStoredToBeRendered = saved->count;
}

void
CustomPipes_CaptureStoredShadowsForEnvMap(void)
{
	int16 i;

	// Copy the frame's temporary shadows before the main pass clears them
	EnvMapStoredShadowCount = Shadows_ShadowsStoredToBeRendered;
	for(i = 0; i < EnvMapStoredShadowCount; i++)
		EnvMapStoredShadows[i] = Shadows_asShadowsStored[i];
	EnvMapAdditionalShadowCount = 0;
}

void
CustomPipes_StoreVehicleShadowForEnvMap(CVehicle *vehicle, int32 shadowType)
{
	CVector cameraPosition, vehiclePosition;
	SavedShadowQueue saved;
	uint32 shadowId;
	int i;

	// Add a camera-relative temporary shadow when the reflection pass lacks a cached static one
	if(!CustomPipes_IsRenderingEnvMap() || vehicle == nil || EnvMapAdditionalShadowCount >= MAX_STOREDSHADOWS)
		return;
	// Require a usable reflection camera matrix before evaluating shadow distance
	if(!CustomPipes_GetEnvMapCamPos(&cameraPosition))
		return;

	// Reuse a cached static vehicle shadow when the main view already registered it
	vehiclePosition = ShadowEntityPosition(vehicle);
	shadowId = (uint32)((uintptr)vehicle + 1);
	for(i = 0; i < MAX_STATICSHADOWS; i++)
		if(Shadows_aStaticShadows[i].m_nId == shadowId && Shadows_aStaticShadows[i].m_pPolyBunch != nil){
			float dx = Shadows_aStaticShadows[i].m_vecPosn.x - vehiclePosition.x;
			float dy = Shadows_aStaticShadows[i].m_vecPosn.y - vehiclePosition.y;
			if(dx*dx + dy*dy < 25.0f)
				return;
		}

	// Register the shadow using the reflection camera and keep it out of static main-view state
	IsolateShadowQueue(&saved);
	Shadows_StoreShadowForVehicleEx(vehicle, (VEH_SHD_TYPE)shadowType, &cameraPosition, true);
	KeepShadowAndRestoreQueue(&saved);
}

void
CustomPipes_StoreHeliSearchLightShadowForEnvMap(CVehicle *heli)
{
	CHeliData *heliData;
	CVector shadowPosition;
	SavedShadowQueue saved;
	float intensity;

	// Add an active helicopter searchlight pool to the isolated reflection shadow list
	if(!CustomPipes_IsRenderingEnvMap() || heli == nil || EnvMapAdditionalShadowCount >= MAX_STOREDSHADOWS ||
	   CustomPipes_GetEnvMapCam() == nil)
		return;
	heliData = &((CHeliStruct*)heli)->heli;
	if(heliData->m_fSearchLightIntensity <= 0.0f)
		return;

	shadowPosition.x = heliData->m_fSearchLightX;
	shadowPosition.y = heliData->m_fSearchLightY;
	shadowPosition.z = ShadowEntityPosition(heli).z;
	intensity = 80*heliData->m_fSearchLightIntensity;
	IsolateShadowQueue(&saved);
	Shadows_StoreShadowToBeRenderedTex(SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &shadowPosition,
		6.0f, 0.0f, 0.0f, -6.0f,
		intensity, intensity, intensity, intensity,
		50.0f, true, 1.0f, nil, false);
	KeepShadowAndRestoreQueue(&saved);
}

void
CustomPipes_StorePedShadowForEnvMap(CEntity *ped)
{
	CVector cameraPosition, shadowPosition;
	SavedShadowQueue saved;
	const float drawDistance = 26.0f;
	float dx, dy, distanceSquared, distance, fade;
	int intensity;

	// Use reflection-camera distance without relying on the main camera's visibility test
	if(!CustomPipes_IsRenderingEnvMap() || ped == nil || EnvMapAdditionalShadowCount >= MAX_STOREDSHADOWS ||
	   TimeCycle_GetShadowStrength() == 0 || !CustomPipes_GetEnvMapCamPos(&cameraPosition))
		return;

	// Match the game's pedestrian shadow range and sunlight fade
	shadowPosition = ShadowEntityPosition(ped);
	dx = shadowPosition.x - cameraPosition.x;
	dy = shadowPosition.y - cameraPosition.y;
	distanceSquared = dx*dx + dy*dy;
	if(distanceSquared >= SQR(drawDistance * 0.5f))
		return;
	distance = Sqrt(distanceSquared);
	fade = 1.0f - (4.0f / drawDistance) * (distance - drawDistance * 0.25f);
	intensity = distance >= drawDistance * 0.25f ?
		(int)(TimeCycle_GetShadowStrength() * fade) : TimeCycle_GetShadowStrength();
	shadowPosition.x += TimeCycle_GetShadowDisplacementX();
	shadowPosition.y += TimeCycle_GetShadowDisplacementY();

	// Isolate the generated shadow so it cannot change the main scene queue
	IsolateShadowQueue(&saved);
	Shadows_StoreShadowToBeRenderedTex(SHADOWTYPE_DARK, gpShadowPedTex, &shadowPosition,
		TimeCycle_GetShadowFrontX(), TimeCycle_GetShadowFrontY(),
		TimeCycle_GetShadowSideX(), TimeCycle_GetShadowSideY(),
		intensity, intensity, intensity, intensity, 4.0f, false, 1.0f, nil, false);
	KeepShadowAndRestoreQueue(&saved);
}

void
CustomPipes_StoreBeachBallShadowForEnvMap(CEntity *beachBall)
{
	CVector shadowPosition;
	SavedShadowQueue saved;

	// Add the beachball's normal compact ground shadow to the reflection queue
	if(!CustomPipes_IsRenderingEnvMap() || beachBall == nil || EnvMapAdditionalShadowCount >= MAX_STOREDSHADOWS ||
	   TimeCycle_GetShadowStrength() == 0 || CustomPipes_GetEnvMapCam() == nil)
		return;
	shadowPosition = ShadowEntityPosition(beachBall);
	// Isolate registration so this reflection effect does not consume the main queue
	IsolateShadowQueue(&saved);
	Shadows_StoreShadowToBeRenderedTex(SHADOWTYPE_DARK, gpShadowPedTex, &shadowPosition,
		0.4f, 0.0f, 0.0f, 0.4f,
		TimeCycle_GetShadowStrength(), TimeCycle_GetShadowStrength(),
		TimeCycle_GetShadowStrength(), TimeCycle_GetShadowStrength(),
		20.0f, false, 1.0f, nil, false);
	KeepShadowAndRestoreQueue(&saved);
}

void
CustomPipes_RenderStoredShadowsForEnvMap(void)
{
	static CStoredShadow savedShadows[MAX_STOREDSHADOWS];
	int16 savedCount, reflectionShadowCount, i;

	// Skip the reflection pass when neither scene produced temporary shadows
	if(EnvMapStoredShadowCount <= 0 && EnvMapAdditionalShadowCount <= 0)
		return;

	// Preserve any live queue while swapping in the cached reflection shadows
	savedCount = Shadows_ShadowsStoredToBeRendered;
	for(i = 0; i < savedCount; i++)
		savedShadows[i] = Shadows_asShadowsStored[i];
	for(i = 0; i < EnvMapStoredShadowCount; i++)
		Shadows_asShadowsStored[i] = EnvMapStoredShadows[i];
	reflectionShadowCount = EnvMapStoredShadowCount;
	for(i = 0; i < EnvMapAdditionalShadowCount && reflectionShadowCount < MAX_STOREDSHADOWS; i++)
		Shadows_asShadowsStored[reflectionShadowCount++] = EnvMapAdditionalShadows[i];
	Shadows_ShadowsStoredToBeRendered = reflectionShadowCount;

	// Render the cached shadows through the existing software-compatible path
	Shadows_RenderStoredShadows();

	// Restore the main pass queue and discard this frame's reflection snapshot
	for(i = 0; i < savedCount; i++)
		Shadows_asShadowsStored[i] = savedShadows[i];
	Shadows_ShadowsStoredToBeRendered = savedCount;
	EnvMapStoredShadowCount = 0;
	EnvMapAdditionalShadowCount = 0;
}

#endif
//- rouz edit (Claude)
