#pragma once
typedef struct CEntity CEntity;
typedef struct CParticle CParticle; // rouz edit (Claude)
#include "ParticleMgr.h"

//+ rouz edit (Claude)
#define PARTICLE_RAND_TABLE_SIZE 20
#define PARTICLE_SIN_COS_TABLE_SIZE 1024

// The particle fields, shared by the C struct and the C++ class
#define CPARTICLE_FIELDS \
	CVector   m_vecPosition; \
	CVector   m_vecVelocity; \
	uint32    m_nTimeWhenWillBeDestroyed; \
	uint32    m_nTimeWhenColorWillBeChanged; \
	float     m_fZGround; \
	CVector   m_vecParticleMovementOffset; \
	int16     m_nCurrentZRotation; \
	uint16    m_nZRotationTimer; \
	float     m_fCurrentZRadius; \
	uint16    m_nZRadiusTimer; \
	uint8     m_nColorIntensity; \
	uint8     m_nAlpha; \
	float     m_fSize; \
	float     m_fExpansionRate; \
	int16     m_nFadeToBlackTimer; \
	int16     m_nFadeAlphaTimer; \
	int16     m_nAnimationSpeedTimer; \
	int16     m_nRotationStep; \
	int16     m_nRotation; \
	uint8     m_nCurrentFrame; \
	RwRGBA    m_Color; \
	CParticle *m_pNext;

struct CParticle { CPARTICLE_FIELDS };

extern float      Particle_ms_afRandTable[PARTICLE_RAND_TABLE_SIZE];
extern CParticle *Particle_m_pUnusedListHead;
extern float      Particle_m_SinTable[PARTICLE_SIN_COS_TABLE_SIZE];
extern float      Particle_m_CosTable[PARTICLE_SIN_COS_TABLE_SIZE];
extern int32 nParticleCreationInterval;
extern float fParticleScaleLimit;

CParticle *Particle_AddParticle(int32 type, const CVector *pos, const CVector *dir, CEntity *entity, float size, int32 rotationSpeed, int32 rotation, int32 curFrame, int32 lifeSpan);
CParticle *Particle_AddParticleColour(int32 type, const CVector *pos, const CVector *dir, CEntity *entity, float size, const CRGBA *color, int32 rotationSpeed, int32 rotation, int32 curFrame, int32 lifeSpan);
void Particle_AddParticlesAlongLine(int32 type, const CVector *start, const CVector *end, const CVector *dir, float power, CEntity *entity, float size, int32 rotationSpeed, int32 rotation, int32 curFrame, int32 lifeSpan);
void Particle_AddParticlesAlongLineColour(int32 type, const CVector *start, const CVector *end, const CVector *dir, float power, CEntity *entity, float size, const CRGBA *color, int32 rotationSpeed, int32 rotation, int32 curFrame, int32 lifeSpan);
void Particle_ReloadConfig(void);
void Particle_Initialise(void);
void Particle_Shutdown(void);
void Particle_Update(void);
void Particle_Render(void);
void Particle_RenderForEnvMap(RwCamera *camera);
void Particle_RemovePSystem(int32 type);
void Particle_RemoveParticle(CParticle *pParticle, CParticle *pPrevParticle, tParticleSystemData *pPSystemData);
void Particle_AddJetExplosion(const CVector *pos, float power, float size);
void Particle_AddYardieDoorSmoke(const CVector *pos, const CMatrix *matrix);
void Particle_CalWindDir(CVector *vecDirIn, CVector *vecDirOut);
void Particle_HandleShipsAtHorizonStuff(void);
void Particle_HandleShootableBirdsStuff(CEntity *entity, const CVector *camPos);
const float *Particle_GetCosTable(void);
const float *Particle_GetSinTable(void);
const CVector *Particle_GetPosition(const CParticle *particle);
//- rouz edit (Claude)

COMMON_EXTERN_C bool clearWaterDrop; // rouz edit (Claude): C linkage, GameLogic.c sets it
COMMON_EXTERN_C int32 numWaterDropOnScreen; // rouz edit (Claude): C linkage, Boat.c reads it
COMMON_EXTERN_C RwRaster *gpCarSplashRaster[]; // rouz edit (Claude): C linkage, MBlur_native.c reads it
COMMON_EXTERN_C RwRaster *gpHeatHazeRaster; // rouz edit (Claude): C linkage, MBlur_native.c reads it
COMMON_EXTERN_C RwRaster *gpDotRaster; // rouz edit (Claude): C linkage, MBlur_native.c reads it
COMMON_EXTERN_C RwRaster *gpRainDripRaster[]; // rouz edit (Claude): C linkage, MBlur_native.c reads it
COMMON_EXTERN_C RwRaster *gpRainDripDarkRaster[]; // rouz edit (Claude): C linkage, MBlur_native.c reads it

VALIDATE_SIZE(CParticle, 0x58);
