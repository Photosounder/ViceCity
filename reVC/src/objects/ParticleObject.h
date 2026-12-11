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
#ifndef __cplusplus // rouz edit (Claude)
typedef enum eParticleObjectType eParticleObjectType;
#endif // rouz edit (Claude)

enum eParticleObjectState
{
	POBJECTSTATE_INITIALISED = 0,
	POBJECTSTATE_UPDATE_CLOSE,
	POBJECTSTATE_UPDATE_FAR,
	POBJECTSTATE_FREE,
};
#ifndef __cplusplus // rouz edit (Claude)
typedef enum eParticleObjectState eParticleObjectState;
#endif // rouz edit (Claude)

//+ rouz edit (Claude)
// The data of a particle object after its CPlaceable part, shared with C
#ifdef __cplusplus
class CParticleObject;
class CParticle;
#else
typedef struct CParticleObject CParticleObject;
typedef struct CParticle CParticle;
#endif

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

#ifndef __cplusplus
// C view of the whole particle object
struct CParticleObject {
	CPlaceableData placeable;
	CParticleObjectData pobj;
};
#endif

// CParticleObject's implementations, in ParticleObject.c
#ifdef __cplusplus
extern "C" {
#endif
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
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude)
class CParticleObject : public CPlaceable, public CParticleObjectData
{
public:
	//+ rouz edit (Claude)
	CParticleObject() {
		m_nFrameCounter = 0;
		m_nState = POBJECTSTATE_INITIALISED;
		m_pNext = nil;
		m_pPrev = nil;
		m_nRemoveTimer = 0;
	}
	~CParticleObject() { }

	static void Initialise(void) { ParticleObject_Initialise(); }

	static CParticleObject *AddObject(uint16 type, CVector const &pos, uint8 remove) {
		CRGBA color(0, 0, 0, 0);
		CVector target(0.0f, 0.0f, 0.0f);
		return ParticleObject_AddObjectFull(type, &pos, &target, 0.0f, 0, &color, remove);
	}
	static CParticleObject *AddObject(uint16 type, CVector const &pos, float size, uint8 remove) {
		CRGBA color(0, 0, 0, 0);
		CVector target(0.0f, 0.0f, 0.0f);
		return ParticleObject_AddObjectFull(type, &pos, &target, size, 0, &color, remove);
	}
	static CParticleObject *AddObject(uint16 type, CVector const &pos, CVector const &target, float size, uint8 remove) {
		CRGBA color(0, 0, 0, 0);
		return ParticleObject_AddObjectFull(type, &pos, &target, size, 0, &color, remove);
	}
	static CParticleObject *AddObject(uint16 type, CVector const &pos, CVector const &target, float size, uint32 lifeTime, RwRGBA const &color, uint8 remove) {
		return ParticleObject_AddObjectFull(type, &pos, &target, size, lifeTime, (const CRGBA*)&color, remove);
	}
	static CParticleObject *AddObject(tParticleType type, CVector const &pos, CVector const &target, float size, uint32 lifeTime, uint8 numEffectCycles, uint8 skipFrames, uint16 creationChance, uint8 remove) {
		return ParticleObject_AddObjectParticle(type, &pos, &target, size, lifeTime, numEffectCycles, skipFrames, creationChance, remove);
	}

	void RemoveObject(void) { ParticleObject_RemoveObject(this); }

	static void UpdateAll(void) { ParticleObject_UpdateAll(); }
	void UpdateClose(void) { ParticleObject_UpdateClose(this); } // rouz edit (Claude)
	void UpdateFar(void) { ParticleObject_UpdateFar(this); }

	static bool SaveParticle(uint8 *buffer, uint32 *length) { return ParticleObject_SaveParticle(buffer, length); }
	static bool LoadParticle(uint8 *buffer, uint32 length) { return ParticleObject_LoadParticle(buffer, length); }

	static void RemoveAllExpireableParticleObjects(void) { ParticleObject_RemoveAllExpireableParticleObjects(); }
	static void RemoveAllParticleObjects(void) { ParticleObject_RemoveAllParticleObjects(); }
	static void MoveToList(CParticleObject **from, CParticleObject **to, CParticleObject *obj) { ParticleObject_MoveToList(from, to, obj); }
	//- rouz edit (Claude)
};
static_assert(sizeof(CParticleObject) == sizeof(CPlaceableData) + sizeof(CParticleObjectData), "CParticleObject C layout"); // rouz edit (Claude)
#endif // rouz edit (Claude)

//+ rouz edit (Claude)
// A fire hydrant's audio entity, shared with C
typedef struct CAudioHydrantData {
	int32 AudioEntity;
	CParticleObject *pParticleObject;
} CAudioHydrantData;

#ifdef __cplusplus
extern "C"
#endif
CAudioHydrantData *AudioHydrant_Get(int n);

#ifdef __cplusplus
class CAudioHydrant : public CAudioHydrantData
{
public:
	static bool Add   (CParticleObject *particleobject) { return AudioHydrant_Add(particleobject); }
	static void Remove(CParticleObject *particleobject) { AudioHydrant_Remove(particleobject); }

	static CAudioHydrant *Get(int n) { return (CAudioHydrant *)AudioHydrant_Get(n); }	// for neo screen droplets
};
#endif
//- rouz edit (Claude)

//+ rouz edit (Claude)
// C entry point into CParticleObject::AddObject(type, pos, remove)
#ifdef __cplusplus
extern "C" {
#endif
void ParticleObject_AddObjectAt(uint16 type, const CVector *pos, uint8 remove);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
