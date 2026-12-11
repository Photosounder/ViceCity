//+ rouz edit (Claude)
// CParticleObject's lists, creation, far update and saving, in C
#include "common.h"
#include <string.h>
#include <stdio.h>
#include <stddef.h>
#include <math.h>

#include "ParticleObject.h"
#include "DoubleList.h"
#include "Timer.h"
#include "Camera.h"
#include "screendroplets.h"
#include "General.h"
#include "Game.h"
#include "DMAudio.h"
#include "Particle.h"

#ifdef COMPATIBLE_SAVES
#define PARTICLE_OBJECT_SIZEOF 0x84
#else
#define PARTICLE_OBJECT_SIZEOF sizeof(CParticleObject)
#endif

#define PO(p) (&(p)->pobj)
#define MAT(p) ((CMatrix*)&(p)->placeable.m_matrix)

CParticleObject gPObjectArray[MAX_PARTICLEOBJECTS];

CParticleObject *ParticleObject_pCloseListHead;
CParticleObject *ParticleObject_pFarListHead;
CParticleObject *ParticleObject_pUnusedListHead;

// Chain every object of the array into the unused list
static void
ResetLists(void)
{
	int32 i;
	ParticleObject_pCloseListHead = NULL;
	ParticleObject_pFarListHead   = NULL;

	ParticleObject_pUnusedListHead = &gPObjectArray[0];

	for ( i = 0; i < MAX_PARTICLEOBJECTS; i++ )
	{
		if ( i == 0 )
			PO(&gPObjectArray[i])->m_pPrev = NULL;
		else
			PO(&gPObjectArray[i])->m_pPrev = &gPObjectArray[i - 1];

		if ( i == MAX_PARTICLEOBJECTS-1 )
			PO(&gPObjectArray[i])->m_pNext = NULL;
		else
			PO(&gPObjectArray[i])->m_pNext = &gPObjectArray[i + 1];

		PO(&gPObjectArray[i])->m_nState = POBJECTSTATE_FREE;
	}
}

void
ParticleObject_Initialise(void)
{
	int32 i;

	// Give every object a unit matrix, as the C++ constructors did
	for ( i = 0; i < MAX_PARTICLEOBJECTS; i++ )
		Placeable_Init(&gPObjectArray[i].placeable);

	ResetLists();
}

static CAudioHydrantData AudioHydrant_List[MAX_AUDIOHYDRANTS] = {
	{ AEHANDLE_NONE, NULL }, { AEHANDLE_NONE, NULL }, { AEHANDLE_NONE, NULL }, { AEHANDLE_NONE, NULL },
	{ AEHANDLE_NONE, NULL }, { AEHANDLE_NONE, NULL }, { AEHANDLE_NONE, NULL }, { AEHANDLE_NONE, NULL },
};
_Static_assert(MAX_AUDIOHYDRANTS == 8, "AudioHydrant_List initialiser count");

CAudioHydrantData *
AudioHydrant_Get(int n)
{
	return &AudioHydrant_List[n];
}

bool
AudioHydrant_Add(CParticleObject *particleobject)
{
	int32 i;
	for ( i = 0; i < MAX_AUDIOHYDRANTS; i++ )
	{
		CAudioHydrantData *h = &AudioHydrant_List[i];
		if ( h->AudioEntity == AEHANDLE_NONE )
		{
			h->AudioEntity = DMAudio_CreateEntity(AUDIOTYPE_FIREHYDRANT, particleobject);

			if ( AEHANDLE_IS_FAILED(h->AudioEntity) )
				return false;

			DMAudio_SetEntityStatus(h->AudioEntity, TRUE);

			h->pParticleObject = particleobject;

			return true;
		}
	}

	return false;
}

void
AudioHydrant_Remove(CParticleObject *particleobject)
{
	int32 i;
	for ( i = 0; i < MAX_AUDIOHYDRANTS; i++ )
	{
		CAudioHydrantData *h = &AudioHydrant_List[i];
		if ( h->pParticleObject == particleobject )
		{
			DMAudio_DestroyEntity(h->AudioEntity);
			h->AudioEntity = AEHANDLE_NONE;
			h->pParticleObject = NULL;
		}
	}
}

static void
SetPosition(CParticleObject *pobj, const CVector *pos)
{
	CMatrix *m = MAT(pobj);
	m->px = pos->x;
	m->py = pos->y;
	m->pz = pos->z;
}

static void
SetEffect(CParticleObjectData *o, tParticleType particleType, uint8 numEffectCycles, uint8 skipFrames, int8 creationChance)
{
	o->m_ParticleType     = particleType;
	o->m_nNumEffectCycles = numEffectCycles;
	o->m_nSkipFrames      = skipFrames;
	o->m_nCreationChance  = creationChance;
}

static void
SetTarget(CParticleObjectData *o, float x, float y, float z)
{
	o->m_vecTarget.x = x;
	o->m_vecTarget.y = y;
	o->m_vecTarget.z = z;
}

CParticleObject *
ParticleObject_AddObjectFull(uint16 type, const CVector *pos, const CVector *target, float size, uint32 lifeTime, const CRGBA *color, uint8 remove)
{
	CParticleObject *pobj = ParticleObject_pUnusedListHead;
	CParticleObjectData *o;

	if ( pobj == NULL )
	{
		printf("Error: No particle objects available!\n");
		return NULL;
	}

	ParticleObject_MoveToList(&ParticleObject_pUnusedListHead, &ParticleObject_pCloseListHead, pobj);
	o = PO(pobj);

	o->m_nState           = POBJECTSTATE_UPDATE_CLOSE;
	o->m_Type             = (eParticleObjectType)type;

	SetPosition(pobj, pos);
	o->m_vecTarget        = *target;

	o->m_nNumEffectCycles = 1;
	o->m_nSkipFrames      = 1;
	o->m_nCreationChance  = 0;
	o->m_nFrameCounter    = 0;

	o->m_bRemove          = remove;

	o->m_pParticle        = NULL;

	if ( lifeTime != 0 )
		o->m_nRemoveTimer = (*Timer_GetTimeInMilliseconds()) + lifeTime;
	else
		o->m_nRemoveTimer = 0;

	if ( color->a != 0 )
		o->m_Color = *color;
	else
		o->m_Color.a  = 0;

	o->m_fSize            = size;
	o->m_fRandVal         = 0.0f;

	switch ( type )
	{
		case POBJECT_PAVEMENT_STEAM:
		case POBJECT_WALL_STEAM:
			SetEffect(o, PARTICLE_STEAM_NY, 1, 3, 8);
			break;

		case POBJECT_PAVEMENT_STEAM_SLOWMOTION:
		case POBJECT_WALL_STEAM_SLOWMOTION:
			SetEffect(o, PARTICLE_STEAM_NY_SLOWMOTION, 1, 1, 8);
			break;

		case POBJECT_DARK_SMOKE:
			SetEffect(o, PARTICLE_STEAM_NY, 1, 3, 8);
			o->m_Color.r = 16; o->m_Color.g = 16; o->m_Color.b = 16; o->m_Color.a = 255;
			break;

		case POBJECT_WATER_FOUNTAIN_VERT:
			SetEffect(o, PARTICLE_WATER_HYDRANT, 1, 1, 0);
			SetTarget(o, 0.0f, 0.0f, 0.1f);
			break;

		case POBJECT_WATER_FOUNTAIN_HORIZ:
			SetEffect(o, PARTICLE_WATER_HYDRANT, 1, 1, 0);
			break;

		case POBJECT_FIRE_HYDRANT:
			SetEffect(o, PARTICLE_WATER_HYDRANT, 1, 1, 0);
			SetTarget(o, 0.0f, 0.0f, 0.3f);
			o->m_nRemoveTimer     = (*Timer_GetTimeInMilliseconds()) + 5000;
			AudioHydrant_Add(pobj);
			break;

		case POBJECT_CAR_WATER_SPLASH:
		case POBJECT_PED_WATER_SPLASH:
			SetEffect(o, PARTICLE_CAR_SPLASH, 0, 1, 0);
#ifdef SCREEN_DROPLETS
			ScreenDroplets_RegisterSplash(pobj);
#endif
			break;

		case POBJECT_SPLASHES_AROUND:
			SetEffect(o, PARTICLE_SPLASH, 15, 2, 0);
			break;

		case POBJECT_SMALL_FIRE:
			SetEffect(o, PARTICLE_FLAME, 1, 2, 2);
			SetTarget(o, 0.0f, 0.0f, 0.0f);
			break;

		case POBJECT_BIG_FIRE:
			SetEffect(o, PARTICLE_FLAME, 1, 2, 4);
			SetTarget(o, 0.0f, 0.0f, 0.0f);
			break;

		case POBJECT_DRY_ICE:
			SetEffect(o, PARTICLE_SMOKE, 1, 1, 0);
			SetTarget(o, 0.0f, 0.0f, 0.0f);
			break;

		case POBJECT_DRY_ICE_SLOWMOTION:
			SetEffect(o, PARTICLE_SMOKE_SLOWMOTION, 1, 1, 0);
			SetTarget(o, 0.0f, 0.0f, 0.0f);
			break;

		case POBJECT_FIRE_TRAIL:
			SetEffect(o, PARTICLE_EXPLOSION_MEDIUM, 1, 3, 2);
			o->m_fRandVal         = 0.01f;
			break;

		case POBJECT_SMOKE_TRAIL:
			SetEffect(o, PARTICLE_FIREBALL_SMOKE, 1, 1, 2);
			o->m_fRandVal         = 0.02f;
			break;

		case POBJECT_FIREBALL_AND_SMOKE:
			SetEffect(o, PARTICLE_FLAME, 1, 1, 0);
			o->m_fRandVal         = 0.1f;
			break;

		case POBJECT_ROCKET_TRAIL:
			SetEffect(o, PARTICLE_FLAME, 1, 2, 8);
			o->m_fRandVal         = 0.1f;
			break;

		case POBJECT_EXPLOSION_ONCE:
			SetEffect(o, PARTICLE_EXPLOSION_LARGE, 1, 1, 0);
			o->m_nRemoveTimer     = (*Timer_GetTimeInMilliseconds());
			break;
	}

	return pobj;
}

CParticleObject *
ParticleObject_AddObjectParticle(tParticleType type, const CVector *pos, const CVector *target, float size, uint32 lifeTime, uint8 numEffectCycles, uint8 skipFrames, uint16 creationChance, uint8 remove)
{
	CParticleObject *pobj = ParticleObject_pUnusedListHead;
	CParticleObjectData *o;

	ASSERT(pobj != NULL);

	if ( pobj == NULL )
	{
		printf("Error: No particle objects available!\n");
		return NULL;
	}

	ParticleObject_MoveToList(&ParticleObject_pUnusedListHead, &ParticleObject_pCloseListHead, pobj);
	o = PO(pobj);

	o->m_nState           = POBJECTSTATE_UPDATE_CLOSE;
	o->m_Type             = (eParticleObjectType)-1;
	o->m_ParticleType     = type;

	SetPosition(pobj, pos);
	o->m_vecTarget        = *target;

	o->m_nNumEffectCycles = numEffectCycles;
	o->m_nSkipFrames      = skipFrames;
	o->m_nCreationChance  = creationChance;
	o->m_nFrameCounter    = 0;

	o->m_bRemove          = remove;

	if ( lifeTime != 0 )
		o->m_nRemoveTimer = (*Timer_GetTimeInMilliseconds()) + lifeTime;
	else
		o->m_nRemoveTimer = 0;

	o->m_Color.a  = 0;

	o->m_fSize            = size;
	o->m_fRandVal         = 0.0f;

	return pobj;
}

void
ParticleObject_RemoveObject(CParticleObject *pobj)
{
	switch ( PO(pobj)->m_nState )
	{
		case POBJECTSTATE_UPDATE_CLOSE:
		{
			ParticleObject_MoveToList(&ParticleObject_pCloseListHead, &ParticleObject_pUnusedListHead, pobj);
			PO(pobj)->m_nState = POBJECTSTATE_FREE;
			break;
		}
		case POBJECTSTATE_UPDATE_FAR:
		{
			ParticleObject_MoveToList(&ParticleObject_pFarListHead, &ParticleObject_pUnusedListHead, pobj);
			PO(pobj)->m_nState = POBJECTSTATE_FREE;
			break;
		}
	}
}

void
ParticleObject_UpdateAll(void)
{
	// Every close object each frame
	{
		CParticleObject *pobj = ParticleObject_pCloseListHead;
		CParticleObject *nextpobj;
		if ( pobj != NULL )
		{
			do
			{
				nextpobj = PO(pobj)->m_pNext;
				ParticleObject_UpdateClose(pobj);
				pobj = nextpobj;
			}
			while ( nextpobj != NULL );
		}
	}

	// One far object in 32 each frame
	{
		int32 frame = (*Timer_GetFrameCounter()) & 31;
		int32 counter = 0;

		CParticleObject *pobj = ParticleObject_pFarListHead;
		CParticleObject *nextpobj;
		if ( pobj != NULL )
		{
			do
			{
				nextpobj = PO(pobj)->m_pNext;

				if ( counter == frame )
				{
					ParticleObject_UpdateFar(pobj);
					frame += 32;
				}

				counter++;

				pobj = nextpobj;
			}
			while ( nextpobj != NULL );
		}
	}
}

static CVector
V3(float x, float y, float z)
{
	CVector v;
	v.x = x; v.y = y; v.z = z;
	return v;
}

static CVector
GetPos(CParticleObject *pobj)
{
	const CMatrix *m = MAT(pobj);
	return V3(m->px, m->py, m->pz);
}

static float
PCos(int32 angle)
{
	return Particle_GetCosTable()[angle];
}

static float
PSin(int32 angle)
{
	return Particle_GetSinTable()[angle];
}

// The four mirror signs of the splash patterns, in the original order
static const float MirrorX[4] = {  1.0f,  1.0f, -1.0f, -1.0f };
static const float MirrorY[4] = {  1.0f, -1.0f,  1.0f, -1.0f };

static void
UpdatePedWaterSplash(CParticleObject *pobj)
{
	CParticleObjectData *o = PO(pobj);
	CRGBA colorsmoke = { .r = 255, .g = 255, .b = 255, .a = 196 };
	CVector pos = GetPos(pobj);
	CVector vel = o->m_vecTarget;
	int32 i, k;

	// Smoke and droplets in a ring
	for ( i = 0; i < 3; i++ )
	{
		int32 angle = 90 * i;
		float fCos = PCos(angle);
		float fSin = PSin(angle);

		for ( k = 0; k < 4; k++ )
		{
			float c = MirrorX[k] * fCos;
			float s = MirrorY[k] * fSin;
			CVector splashpos = V3(pos.x + 0.75f*c, pos.y + 0.75f*s, pos.z + 0.0f);
			CVector splashvel = V3(vel.x + 0.05f*c, vel.y + 0.05f*s, vel.z + General_GetRandomNumberInRangeFloat(0.04f, 0.08f));

			Particle_AddParticleColour(PARTICLE_RUBBER_SMOKE, &splashpos, &splashvel, NULL,
				General_GetRandomNumberInRangeFloat(0.1f, 0.8f), &colorsmoke, 0, 0, 0, 0);
			Particle_AddParticleColour(PARTICLE_CAR_SPLASH, &splashpos, &splashvel, NULL,
				General_GetRandomNumberInRangeFloat(0.1f, 0.5f), &o->m_Color, 0, 0, 0, 0);
		}
	}

	// Bigger droplets thrown up
	for ( i = 0; i < 1; i++ )
	{
		int32 angle = 180 * (i + 1);
		float fCos = PCos(angle);
		float fSin = PSin(angle);

		for ( k = 0; k < 4; k++ )
		{
			float c = MirrorX[k] * fCos;
			float s = MirrorY[k] * fSin;
			CVector splashpos = V3(pos.x + 0.5f*c, pos.y + 0.5f*s, pos.z + 0.0f);
			CVector splashvel = vel;
			splashvel.x += General_GetRandomNumberInRangeFloat(-0.25f, 0.25f) * c;
			splashvel.y += General_GetRandomNumberInRangeFloat(-0.25f, 0.25f) * s;
			splashvel.z += General_GetRandomNumberInRangeFloat(0.05f, 0.25f);

			Particle_AddParticleColour(PARTICLE_CAR_SPLASH, &splashpos, &splashvel, NULL,
				General_GetRandomNumberInRangeFloat(0.4f, 1.0f), &o->m_Color, 0, 0, 0, 0);
		}
	}
}

static void
UpdateCarWaterSplash(CParticleObject *pobj)
{
	CParticleObjectData *o = PO(pobj);
	CRGBA colorsmoke = { .r = 255, .g = 255, .b = 255, .a = 196 };
	CVector pos = GetPos(pobj);
	CVector vel = o->m_vecTarget;
	float size = General_GetRandomNumberInRangeFloat(1.0f, 2.5f);
	int32 i, k;

	// Smoke and droplets in a wide ring
	for ( i = 0; i < 3; i++ )
	{
		int32 angle = 90 * i;
		float fCos = PCos(angle);
		float fSin = PSin(angle);

		for ( k = 0; k < 4; k++ )
		{
			float c = MirrorX[k] * fCos;
			float s = MirrorY[k] * fSin;
			CVector splashpos = V3(pos.x + 2.0f*c, pos.y + 2.0f*s, pos.z + 0.0f);
			CVector splashvel = vel;
			splashvel.x += General_GetRandomNumberInRangeFloat(-0.5f, 0.5f) * c;
			splashvel.y += General_GetRandomNumberInRangeFloat(-0.5f, 0.5f) * s;
			splashvel.z += General_GetRandomNumberInRangeFloat(0.01f, 0.03f);

			Particle_AddParticleColour(PARTICLE_RUBBER_SMOKE, &splashpos, &splashvel, NULL, size, &colorsmoke, 0, 0, 0, 0);
			Particle_AddParticleColour(PARTICLE_CAR_SPLASH, &splashpos, &splashvel, NULL, 0.0f, &o->m_Color, 0, 0, 0, 0);
		}
	}

	// Droplets thrown up
	for ( i = 0; i < 1; i++ )
	{
		int32 angle = 180 * (i + 1);
		float fCos = PCos(angle);
		float fSin = PSin(angle);

		for ( k = 0; k < 4; k++ )
		{
			float c = MirrorX[k] * fCos;
			float s = MirrorY[k] * fSin;
			CVector splashpos = V3(pos.x + 1.25f*c, pos.y + 1.25f*s, pos.z + 0.0f);
			CVector splashvel = vel;
			splashvel.x += General_GetRandomNumberInRangeFloat(-0.1f, 0.1f) * c;
			splashvel.y += General_GetRandomNumberInRangeFloat(-0.1f, 0.1f) * s;
			splashvel.z += General_GetRandomNumberInRangeFloat(0.26f, 0.53f);
			Particle_AddParticleColour(PARTICLE_CAR_SPLASH, &splashpos, &splashvel, NULL, 0.0f, &o->m_Color, 0, 0, 0, 0);
		}
	}
}

// Randomise the non-zero components of the target velocity and emit one particle per effect cycle
static void
EmitRandomised(CParticleObject *pobj, bool withColour)
{
	CParticleObjectData *o = PO(pobj);
	int32 i;

	for ( i = 0; i < o->m_nNumEffectCycles; i++ )
	{
		CVector vel = o->m_vecTarget;
		CVector pos;

		if ( vel.x != 0.0f )
			vel.x += General_GetRandomNumberInRangeFloat(-o->m_fRandVal, o->m_fRandVal);

		if ( vel.y != 0.0f )
			vel.y += General_GetRandomNumberInRangeFloat(-o->m_fRandVal, o->m_fRandVal);

		if ( vel.z != 0.0f )
			vel.z += General_GetRandomNumberInRangeFloat(-o->m_fRandVal, o->m_fRandVal);

		pos = GetPos(pobj);
		if ( withColour )
			Particle_AddParticleColour(o->m_ParticleType, &pos, &vel, NULL, o->m_fSize, &o->m_Color, 0, 0, 0, 0);
		else
			Particle_AddParticle(o->m_ParticleType, &pos, &vel, NULL, o->m_fSize,
				(int32)General_GetRandomNumberInRangeFloat(-6.0f, 6.0f), 0, 0, 0);
	}
}

static void
EmitEffect(CParticleObject *pobj)
{
	CParticleObjectData *o = PO(pobj);
	int32 i, k;

	switch ( o->m_Type )
	{
		case POBJECT_SMALL_FIRE:
		{
			CVector pos = GetPos(pobj);
			CVector vel = o->m_vecTarget;
			float size  = o->m_fSize;
			CVector flamevel, possmoke;

			flamevel.x = vel.x;
			flamevel.y = vel.y;
			flamevel.z = General_GetRandomNumberInRangeFloat(0.0125f*size, 0.1f*size);

			Particle_AddParticle(PARTICLE_FLAME, &pos, &flamevel, NULL, size, 0, 0, 0, 0);

			possmoke = pos;

			possmoke.x += General_GetRandomNumberInRangeFloat(0.625f*-size, size*0.625f);
			possmoke.y += General_GetRandomNumberInRangeFloat(0.625f*-size, size*0.625f);
			possmoke.z += General_GetRandomNumberInRangeFloat(0.625f* size, size*2.5f);

			Particle_AddParticle(PARTICLE_CARFLAME_SMOKE, &possmoke, &vel, NULL, 0.0f, 0, 0, 0, 0);
			break;
		}

		case POBJECT_BIG_FIRE:
		{
			CVector pos = GetPos(pobj);
			CVector vel = o->m_vecTarget;
			float size  = o->m_fSize;
			float s = 0.7f*size;
			float flamesize;
			CVector flamevel;

			flamevel.x = vel.x;
			flamevel.y = vel.y;
			flamevel.z = General_GetRandomNumberInRangeFloat(0.0125f*s, 0.1f*s);

			flamesize = 0.8f*size;

			Particle_AddParticle(PARTICLE_FLAME, &pos, &flamevel, NULL, flamesize, 0, 0, 0, 0);

			for ( i = 0; i < 4; i++ )
			{
				CVector smokepos = pos;

				smokepos.x += General_GetRandomNumberInRangeFloat(0.625f*-size, 0.625f*size);
				smokepos.y += General_GetRandomNumberInRangeFloat(0.625f*-size, 0.625f*size);
				smokepos.z += General_GetRandomNumberInRangeFloat(0.625f* size, 3.5f  *size);

				Particle_AddParticle(PARTICLE_CARFLAME_SMOKE, &smokepos, &vel, NULL, 0.0f, 0, 0, 0, 0);
			}
			break;
		}

		case POBJECT_FIREBALL_AND_SMOKE:
		{
			CVector pos = GetPos(pobj);
			CVector vel = o->m_vecTarget;
			float size  = o->m_fSize;

			if ( o->m_pParticle == NULL )
			{
				CVector expvel = V3(1.2f*vel.x, 1.2f*vel.y, 1.2f*vel.z);
				float expsize  = 1.2f*size;
				o->m_pParticle = Particle_AddParticle(PARTICLE_EXPLOSION_MEDIUM, &pos, &expvel, NULL, expsize, 0, 0, 0, 0);
			}
			else
			{
				CVector veloffset   = V3(0.35f*vel.x, 0.35f*vel.y, 0.35f*vel.z);
				CVector fireballvel = vel;

				for ( i = 0; i < o->m_nNumEffectCycles; i++ )
				{
					fireballvel.x += General_GetRandomNumberInRangeFloat(-veloffset.x, veloffset.x);
					fireballvel.y += General_GetRandomNumberInRangeFloat(-veloffset.y, veloffset.y);
					fireballvel.z += General_GetRandomNumberInRangeFloat(-veloffset.z, veloffset.z);

					Particle_AddParticle(PARTICLE_FIREBALL_SMOKE, &pos, &fireballvel, NULL, size, 0, 0, 0, 0);
				}
			}
			break;
		}

		case POBJECT_ROCKET_TRAIL:
		{
			CVector vel = o->m_vecTarget;
			float size  = o->m_fSize;

			if ( o->m_pParticle == NULL )
			{
				CVector pos = GetPos(pobj);
				o->m_pParticle = Particle_AddParticle(PARTICLE_EXPLOSION_MEDIUM, &pos, &vel, NULL, size, 0, 0, 0, 0);
			}
			else
			{
				CVector pos = *Particle_GetPosition(o->m_pParticle);
				float fireballsize  = size * 1.5f;
				CVector fireballvel = V3(vel.x * -0.8f, vel.y * -0.8f, vel.z * -0.8f);

				for ( i = 0; i < o->m_nNumEffectCycles; i++ )
					Particle_AddParticle(PARTICLE_FIREBALL_SMOKE, &pos, &fireballvel, NULL, fireballsize, 0, 0, 0, 0);
			}
			break;
		}

		case POBJECT_FIRE_TRAIL:
			EmitRandomised(pobj, false);
			break;

		case POBJECT_PED_WATER_SPLASH:
			UpdatePedWaterSplash(pobj);
			break;

		case POBJECT_CAR_WATER_SPLASH:
			UpdateCarWaterSplash(pobj);
			break;

		case POBJECT_SPLASHES_AROUND:
		{
			CVector pos = GetPos(pobj);
			CVector zero = V3(0.0f, 0.0f, 0.0f);
			float size  = o->m_fSize;

			for ( i = 0; i < o->m_nNumEffectCycles; i++ )
			{
				CVector splashpos = pos;

				splashpos.x += General_GetRandomNumberInRangeFloat(-size, size);
				splashpos.y += General_GetRandomNumberInRangeFloat(-size, size);

				if ( General_GetRandomNumber() & 1 )
					Particle_AddParticleColour(PARTICLE_RAIN_SPLASH,   &splashpos, &zero, NULL, 0.1f,  &o->m_Color, 0, 0, 0, 0);
				else
					Particle_AddParticleColour(PARTICLE_RAIN_SPLASHUP, &splashpos, &zero, NULL, 0.12f, &o->m_Color, 0, 0, 0, 0);
			}
			break;
		}

		case POBJECT_FIRE_HYDRANT:
		{
			CVector pos = GetPos(pobj);
			CVector vel = o->m_vecTarget;
			CVector cam;
			float dx, dy, dz;

			Camera_GetPosition(&cam);
			dx = cam.x - pos.x;
			dy = cam.y - pos.y;
			dz = cam.z - pos.z;
			if ( sqrtf(dx*dx + dy*dy + dz*dz) > 5.0f )
			{
				for ( i = 0; i < 1; i++ )
				{
					int32 angle = 180 * i;
					float fCos = PCos(angle);
					float fSin = PSin(angle);

					for ( k = 0; k < 4; k++ )
					{
						float c = MirrorX[k] * fCos;
						float s = MirrorY[k] * fSin;
						CVector splashpos = V3(pos.x + 0.01f*c, pos.y + 0.01f*s, pos.z + 0.0f);
						CVector splashvel = V3(vel.x + 0.0f, vel.y + 0.0f, vel.z + General_GetRandomNumberInRangeFloat(0.004f, 0.008f));

						Particle_AddParticleColour(PARTICLE_CAR_SPLASH, &splashpos, &splashvel, NULL,
							General_GetRandomNumberInRangeFloat(0.005f, 0.0075f), &o->m_Color, 0, 0, 1, 300);
					}
				}
				for ( i = 0; i < o->m_nNumEffectCycles; i++ )
					Particle_AddParticleColour(o->m_ParticleType, &pos, &vel, NULL, 0.0f, &o->m_Color, 0, 0, 0, 0);
			}
			break;
		}

		case POBJECT_WATER_FOUNTAIN_VERT:
		{
			CVector pos = GetPos(pobj);
			CVector vel = o->m_vecTarget;

			for ( i = 0; i < 2; i++ )
			{
				int32 angle = 180 * i;
				float fCos = PCos(angle);
				float fSin = PSin(angle);

				for ( k = 0; k < 4; k++ )
				{
					float c = MirrorX[k] * fCos;
					float s = MirrorY[k] * fSin;
					CVector splashpos = V3(pos.x + 0.015f*c, pos.y + 0.015f*s, pos.z + 0.0f);
					CVector splashvel = V3(vel.x + 0.015f*c, vel.y + 0.015f*s, vel.z + General_GetRandomNumberInRangeFloat(0.004f, 0.008f));

					Particle_AddParticleColour(PARTICLE_SPLASH, &splashpos, &splashvel, NULL,
						General_GetRandomNumberInRangeFloat(0.001f, 0.005f), &o->m_Color, 0, 0, 1, 1000);
				}
			}
			break;
		}

		case POBJECT_WATER_FOUNTAIN_HORIZ:
		{
			CVector pos = GetPos(pobj);
			CVector vel = o->m_vecTarget;

			for ( i = 0; i < 3; i++ )
				Particle_AddParticleColour(PARTICLE_CAR_SPLASH, &pos, &vel, NULL, 0.001f, &o->m_Color, 0, 0, 1, 1000);
			break;
		}

		default:
		{
			if ( o->m_fRandVal != 0.0f )
				EmitRandomised(pobj, true);
			else
			{
				for ( i = 0; i < o->m_nNumEffectCycles; i++ )
				{
					CVector pos = GetPos(pobj);
					Particle_AddParticleColour(o->m_ParticleType, &pos, &o->m_vecTarget, NULL, o->m_fSize, &o->m_Color, 0, 0, 0, 0);
				}
			}
			break;
		}
	}
}

void
ParticleObject_UpdateClose(CParticleObject *pobj)
{
	CParticleObjectData *o = PO(pobj);

	// Move to the far or unused list once the camera is 100 units away
	if ( !Game_playingIntro )
	{
		const CMatrix *m = MAT(pobj);
		CVector cam;
		float dx, dy;
		Camera_GetPosition(&cam);
		dx = m->px - cam.x;
		dy = m->py - cam.y;
		if ( dx*dx + dy*dy > SQR(100.0f) )
		{
			if ( o->m_bRemove )
			{
				if ( o->m_Type == POBJECT_FIRE_HYDRANT )
					AudioHydrant_Remove(pobj);

				ParticleObject_MoveToList(&ParticleObject_pCloseListHead, &ParticleObject_pUnusedListHead, pobj);
				o->m_nState = POBJECTSTATE_FREE;
			}
			else
			{
				ParticleObject_MoveToList(&ParticleObject_pCloseListHead, &ParticleObject_pFarListHead, pobj);
				o->m_nState = POBJECTSTATE_UPDATE_FAR;
			}

			return;
		}
	}

	// Emit the effect every m_nSkipFrames frames, subject to the creation chance
	if ( ++o->m_nFrameCounter >= o->m_nSkipFrames )
	{
		int32 randVal = 0;
		o->m_nFrameCounter = 0;

		if ( o->m_nCreationChance != 0 )
			randVal = General_GetRandomNumber() % o->m_nCreationChance;

		if (   o->m_nCreationChance == 0
			|| randVal == 0 && o->m_nCreationChance < 0
			|| randVal != 0 && o->m_nCreationChance > 0)
		{
			EmitEffect(pobj);
		}
	}

	// Expire
	if ( o->m_nRemoveTimer != 0 && o->m_nRemoveTimer < (*Timer_GetTimeInMilliseconds()) )
	{
		ParticleObject_MoveToList(&ParticleObject_pCloseListHead, &ParticleObject_pUnusedListHead, pobj);
		o->m_nState = POBJECTSTATE_FREE;

		if ( o->m_Type == POBJECT_FIRE_HYDRANT )
			AudioHydrant_Remove(pobj);
	}
}

void
ParticleObject_UpdateFar(CParticleObject *pobj)
{
	CParticleObjectData *o = PO(pobj);
	const CMatrix *m = MAT(pobj);
	CVector cam;
	float dx, dy;

	if ( o->m_nRemoveTimer != 0 && o->m_nRemoveTimer < (*Timer_GetTimeInMilliseconds()) )
	{
		ParticleObject_MoveToList(&ParticleObject_pFarListHead, &ParticleObject_pUnusedListHead, pobj);
		o->m_nState = POBJECTSTATE_FREE;

		if ( o->m_Type == POBJECT_FIRE_HYDRANT )
			AudioHydrant_Remove(pobj);
	}

	// Back to the close list when the camera comes near
	Camera_GetPosition(&cam);
	dx = m->px - cam.x;
	dy = m->py - cam.y;
	if ( dx*dx + dy*dy < SQR(100.0f)/*10000.0f*/ )
	{
		ParticleObject_MoveToList(&ParticleObject_pFarListHead, &ParticleObject_pCloseListHead, pobj);
		o->m_nState = POBJECTSTATE_UPDATE_CLOSE;
	}
}

#ifdef COMPATIBLE_SAVES
static void
SaveOneParticle(CParticleObject *p, uint8 **pbuffer)
{
	uint8 *buffer = *pbuffer;
	CParticleObjectData *o = PO(p);
#define SkipBuf(buf, num) buf += num
#define ZeroBuf(buf, num) memset(buf, 0, num); SkipBuf(buf, num)
#define CopyToBuf(buf, data) memcpy(buf, &data, sizeof(data)); SkipBuf(buf, sizeof(data))
	// CPlaceable
	{
		CopyToBuf(buffer, MAT(p)->f);
		ZeroBuf(buffer, 4);
		CopyToBuf(buffer, MAT(p)->m_hasRwMatrix);
		ZeroBuf(buffer, 3);
	}

	// CParticleObject
	{
		ZeroBuf(buffer, 4);
		ZeroBuf(buffer, 4);
		ZeroBuf(buffer, 4);
		CopyToBuf(buffer, o->m_nRemoveTimer);
		CopyToBuf(buffer, o->m_Type);
		CopyToBuf(buffer, o->m_ParticleType);
		CopyToBuf(buffer, o->m_nNumEffectCycles);
		CopyToBuf(buffer, o->m_nSkipFrames);
		CopyToBuf(buffer, o->m_nFrameCounter);
		CopyToBuf(buffer, o->m_nState);
		ZeroBuf(buffer, 2);
		CopyToBuf(buffer, o->m_vecTarget);
		CopyToBuf(buffer, o->m_fRandVal);
		CopyToBuf(buffer, o->m_fSize);
		CopyToBuf(buffer, o->m_Color);
		CopyToBuf(buffer, o->m_bRemove);
		CopyToBuf(buffer, o->m_nCreationChance);
		ZeroBuf(buffer, 2);
	}
#undef SkipBuf
#undef ZeroBuf
#undef CopyToBuf
	*pbuffer = buffer;
}
#endif

// Write one particle object of a list to the save buffer
static void
SaveList(CParticleObject *head, uint8 **buffer)
{
	CParticleObject *p;
	for ( p = head; p != NULL; p = PO(p)->m_pNext )
	{
#ifdef COMPATIBLE_SAVES
		SaveOneParticle(p, buffer);
#else
		memcpy(*buffer, p, sizeof(CParticleObject));
		*buffer += sizeof(CParticleObject);
#endif
	}
}

bool
ParticleObject_SaveParticle(uint8 *buffer, uint32 *length)
{
	int32 numObjects = 0;
	int32 objectsLength, dataLength;
	CParticleObject *p;

	ASSERT( buffer != NULL );
	ASSERT( length != NULL );

	for ( p = ParticleObject_pCloseListHead; p != NULL; p = PO(p)->m_pNext )
		++numObjects;

	for ( p = ParticleObject_pFarListHead; p != NULL; p = PO(p)->m_pNext )
		++numObjects;

	*(int32 *)buffer = numObjects;
	buffer += sizeof(int32);

	objectsLength = PARTICLE_OBJECT_SIZEOF * (numObjects + 1);
	dataLength = objectsLength + sizeof(int32);

	SaveList(ParticleObject_pCloseListHead, &buffer);
	SaveList(ParticleObject_pFarListHead, &buffer);

	*length = dataLength;

	return true;
}

bool
ParticleObject_LoadParticle(uint8 *buffer, uint32 length)
{
	int32 numObjects, i;

	ASSERT( buffer != NULL );

	ParticleObject_RemoveAllParticleObjects();

	numObjects = *(int32 *)buffer;
	buffer += sizeof(int32);

	if ( length != PARTICLE_OBJECT_SIZEOF * (numObjects + 1) + sizeof(int32) )
		return false;

	if ( numObjects == 0 )
		return true;

	i = 0;
	while ( i < numObjects )
	{
		CParticleObject *dst = ParticleObject_pUnusedListHead;
		CParticleObjectData *d;
#ifndef COMPATIBLE_SAVES
		CParticleObject *src = (CParticleObject *)buffer;
		CParticleObjectData *s = PO(src);
		CVector srcPos;
		buffer += sizeof(CParticleObject);
#endif

		if ( dst == NULL )
			return false;

		ParticleObject_MoveToList(&ParticleObject_pUnusedListHead, &ParticleObject_pCloseListHead, dst);
		d = PO(dst);

#ifndef COMPATIBLE_SAVES
		d->m_nState           = POBJECTSTATE_UPDATE_CLOSE;
		d->m_Type             = s->m_Type;
		d->m_ParticleType     = s->m_ParticleType;
		srcPos.x = MAT(src)->px; srcPos.y = MAT(src)->py; srcPos.z = MAT(src)->pz;
		SetPosition(dst, &srcPos);
		d->m_vecTarget        = s->m_vecTarget;
		d->m_nFrameCounter    = s->m_nFrameCounter;
		d->m_bRemove          = s->m_bRemove;
		d->m_pParticle        = NULL;
		d->m_nRemoveTimer     = s->m_nRemoveTimer;
		d->m_Color            = s->m_Color;
		d->m_fSize            = s->m_fSize;
		d->m_fRandVal         = s->m_fRandVal;
		d->m_nNumEffectCycles = s->m_nNumEffectCycles;
		d->m_nSkipFrames      = s->m_nSkipFrames;
		d->m_nCreationChance  = s->m_nCreationChance;
#else
		d->m_nState = POBJECTSTATE_UPDATE_CLOSE;
		d->m_pParticle = NULL;

#define SkipBuf(buf, num) buf += num
#define CopyFromBuf(buf, data) memcpy(&data, buf, sizeof(data)); SkipBuf(buf, sizeof(data))
		// CPlaceable
		{
			CMatrixData matrix;
			CVector pos;
			CopyFromBuf(buffer, matrix.f);
			SkipBuf(buffer, 4);
			CopyFromBuf(buffer, matrix.m_hasRwMatrix);
			SkipBuf(buffer, 3);
			pos.x = matrix.px; pos.y = matrix.py; pos.z = matrix.pz;
			SetPosition(dst, &pos);
		}

		// CParticleObject
		{
			SkipBuf(buffer, 4);
			SkipBuf(buffer, 4);
			SkipBuf(buffer, 4);
			CopyFromBuf(buffer, d->m_nRemoveTimer);
			CopyFromBuf(buffer, d->m_Type);
			CopyFromBuf(buffer, d->m_ParticleType);
			CopyFromBuf(buffer, d->m_nNumEffectCycles);
			CopyFromBuf(buffer, d->m_nSkipFrames);
			CopyFromBuf(buffer, d->m_nFrameCounter);
			SkipBuf(buffer, 2);
			SkipBuf(buffer, 2);
			CopyFromBuf(buffer, d->m_vecTarget);
			CopyFromBuf(buffer, d->m_fRandVal);
			CopyFromBuf(buffer, d->m_fSize);
			CopyFromBuf(buffer, d->m_Color);
			CopyFromBuf(buffer, d->m_bRemove);
			CopyFromBuf(buffer, d->m_nCreationChance);
			SkipBuf(buffer, 2);
		}
#undef CopyFromBuf
#undef SkipBuf
#endif

		i++;
	}

	return true;
}

// Free the objects of a list that have a lifetime
static void
RemoveExpireable(CParticleObject **list)
{
	CParticleObject *pobj = *list;
	CParticleObject *nextpobj;
	if ( pobj != NULL )
	{
		do
		{
			nextpobj = PO(pobj)->m_pNext;
			if ( PO(pobj)->m_nRemoveTimer != 0 )
			{
				ParticleObject_MoveToList(list, &ParticleObject_pUnusedListHead, pobj);
				PO(pobj)->m_nState = POBJECTSTATE_FREE;
			}
			pobj = nextpobj;
		}
		while ( nextpobj != NULL );
	}
}

void
ParticleObject_RemoveAllExpireableParticleObjects(void)
{
	RemoveExpireable(&ParticleObject_pCloseListHead);
	RemoveExpireable(&ParticleObject_pFarListHead);
}

void
ParticleObject_RemoveAllParticleObjects(void)
{
	ResetLists();
}

void
ParticleObject_MoveToList(CParticleObject **from, CParticleObject **to, CParticleObject *obj)
{
	ASSERT( from != NULL );
	ASSERT( to   != NULL );
	ASSERT( obj  != NULL );

	// Delegate to the C implementation
	DList_MoveToList((void**)from, (void**)to, obj, offsetof(CParticleObject, pobj.m_pPrev), offsetof(CParticleObject, pobj.m_pNext));
}

void
ParticleObject_AddObjectAt(uint16 type, const CVector *pos, uint8 remove)
{
	CRGBA color = { 0 };
	CVector target = { 0.0f, 0.0f, 0.0f };
	ParticleObject_AddObjectFull(type, pos, &target, 0.0f, 0, &color, remove);
}
//- rouz edit (Claude)
