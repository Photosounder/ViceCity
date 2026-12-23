#pragma once

#include "AudioManager.h"
#include "ParticleType.h"
#include "Placeable.h"

#define MAX_PARTICLEOBJECTS 70
#define MAX_AUDIOHYDRANTS   8

enum eParticleObjectType
{
	POBJECT_PAVEMENT_STEAM = 0,
	POBJECT_PAVEMENT_STEAM_SLOWMOTION,
	POBJECT_WALL_STEAM,
	POBJECT_WALL_STEAM_SLOWMOTION,
	POBJECT_DARK_SMOKE,
	POBJECT_FIRE_HYDRANT,
	POBJECT_CAR_WATER_SPLASH,
	POBJECT_PED_WATER_SPLASH,
	POBJECT_SPLASHES_AROUND,
	POBJECT_SMALL_FIRE,
	POBJECT_BIG_FIRE,
	POBJECT_DRY_ICE,
	POBJECT_DRY_ICE_SLOWMOTION,
	POBJECT_WATER_FOUNTAIN_VERT,
	POBJECT_WATER_FOUNTAIN_HORIZ,
	POBJECT_FIRE_TRAIL,
	POBJECT_SMOKE_TRAIL,
	POBJECT_FIREBALL_AND_SMOKE,
	POBJECT_ROCKET_TRAIL,
	POBJECT_EXPLOSION_ONCE,
	POBJECT_CATALINAS_GUNFLASH,
	POBJECT_CATALINAS_SHOTGUNFLASH,
};
typedef enum eParticleObjectType eParticleObjectType;

enum eParticleObjectState
{
	POBJECTSTATE_INITIALISED = 0,
	POBJECTSTATE_UPDATE_CLOSE,
	POBJECTSTATE_UPDATE_FAR,
	POBJECTSTATE_FREE,
};
typedef enum eParticleObjectState eParticleObjectState;

//+ rouz edit (Claude)
// The data of a particle object after its CPlaceable part, shared with C
typedef struct CParticleObject CParticleObject;
typedef struct CParticle CParticle;

typedef struct CParticleObjectData {
	CParticleObject    *m_pNext;
	CParticleObject    *m_pPrev;
	CParticle          *m_pParticle;
	uint32               m_nRemoveTimer;
	eParticleObjectType m_Type;
	tParticleType       m_ParticleType;
	uint8               m_nNumEffectCycles;
	uint8               m_nSkipFrames;
	uint16              m_nFrameCounter;
	uint16              m_nState;
	CVector             m_vecTarget;
	float               m_fRandVal;
	float               m_fSize;
	CRGBA               m_Color;
	uint8               m_bRemove;
	int8                m_nCreationChance;
} CParticleObjectData;

// C view of the whole particle object
struct CParticleObject {
	CPlaceableData placeable;
	CParticleObjectData pobj;
};

// CParticleObject's implementations, in ParticleObject.c
extern CParticleObject gPObjectArray[MAX_PARTICLEOBJECTS];
extern CParticleObject *ParticleObject_pCloseListHead;
extern CParticleObject *ParticleObject_pFarListHead;
extern CParticleObject *ParticleObject_pUnusedListHead;
void ParticleObject_Initialise(void);
CParticleObject *ParticleObject_AddObjectFull(uint16 type, const CVector *pos, const CVector *target, float size, uint32 lifeTime, const CRGBA *color, uint8 remove);
CParticleObject *ParticleObject_AddObjectParticle(tParticleType type, const CVector *pos, const CVector *target, float size, uint32 lifeTime, uint8 numEffectCycles, uint8 skipFrames, uint16 creationChance, uint8 remove);
void ParticleObject_RemoveObject(CParticleObject *pobj);
void ParticleObject_UpdateAll(void);
void ParticleObject_UpdateClose(CParticleObject *pobj);
void ParticleObject_UpdateFar(CParticleObject *pobj);
bool ParticleObject_SaveParticle(uint8 *buffer, uint32 *length);
bool ParticleObject_LoadParticle(uint8 *buffer, uint32 length);
void ParticleObject_RemoveAllExpireableParticleObjects(void);
void ParticleObject_RemoveAllParticleObjects(void);
void ParticleObject_MoveToList(CParticleObject **from, CParticleObject **to, CParticleObject *obj);
bool AudioHydrant_Add(CParticleObject *particleobject);
void AudioHydrant_Remove(CParticleObject *particleobject);
//- rouz edit (Claude)

//+ rouz edit (Claude)
// A fire hydrant's audio entity, shared with C
typedef struct CAudioHydrantData {
	int32 AudioEntity;
	CParticleObject *pParticleObject;
} CAudioHydrantData;

CAudioHydrantData *AudioHydrant_Get(int n);

//- rouz edit (Claude)

//+ rouz edit (Claude)
// C entry point into CParticleObject::AddObject(type, pos, remove)
void ParticleObject_AddObjectAt(uint16 type, const CVector *pos, uint8 remove);
//- rouz edit (Claude)
