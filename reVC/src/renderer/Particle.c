//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#include "common.h"
#include "CollisionVector_native.h" // rouz edit (ChatGPT)

#include "main.h"
#include "General.h"
#include "Timer.h"
#include "TxdStore.h"
#include "Sprite.h"
#include "Camera.h"
#include "Clock.h"
#include "Collision.h"
#include "World.h"
#include "Shadows.h"
#include "Replay.h"
#include "Stats.h"
#include "Weather.h"
#include "MBlur_native.h"
#include "main.h"
#include "AudioScriptObject.h"
#include "ParticleObject.h"
#include "Particle.h"
#include "ParticleLogic.h"
#include "RenderBuffer.h" // rouz edit (ChatGPT)
#include "soundlist.h"
#include "SaveBuf.h"
#include "PlayerInfo.h"
#include "Ped.h"
#include "ModelRegistry.h"
#include "Entity.h"
#include "VectorMath.h"
#include "MatrixMath.h"

#define MAX_PARTICLES_ON_SCREEN   (750)


//(5)
#define MAX_SMOKE_FILES           ARRAY_SIZE(SmokeFiles)

//(5) 
#define MAX_RUBBER_FILES          ARRAY_SIZE(RubberFiles)
//(5)
#define MAX_RAINSPLASH_FILES      ARRAY_SIZE(RainSplashFiles)
//(3)
#define MAX_WATERSPRAY_FILES      ARRAY_SIZE(WatersprayFiles)
//(6)
#define MAX_EXPLOSIONMEDIUM_FILES ARRAY_SIZE(ExplosionMediumFiles)
//(4)
#define MAX_GUNFLASH_FILES        ARRAY_SIZE(GunFlashFiles)
//(2)
#define MAX_RAINSPLASHUP_FILES    ARRAY_SIZE(RainSplashupFiles)
//(4)
#define MAX_BIRDFRONT_FILES       ARRAY_SIZE(BirdfrontFiles)
//(8)
#define MAX_BOAT_FILES            ARRAY_SIZE(BoatFiles)
//(4)
#define MAX_CARDEBRIS_FILES       ARRAY_SIZE(CardebrisFiles)
//(4)
#define MAX_CARSPLASH_FILES       ARRAY_SIZE(CarsplashFiles)

#define MAX_RAINDRIP_FILES       (2)

#define MAX_LEAF_FILES           (2)

	
const char SmokeFiles[][6+1] =
{
	"smoke1",
	"smoke2",
	"smoke3",
	"smoke4",
	"smoke5"
};


const char RubberFiles[][7+1] =
{
	"rubber1",
	"rubber2",
	"rubber3",
	"rubber4",
	"rubber5"
};

const char RainSplashFiles[][7+1] =
{
	"splash1",
	"splash2",
	"splash3",
	"splash4",
	"splash5"
};

const char WatersprayFiles[][11+1] =
{
	"waterspray1",
	"waterspray2",
	"waterspray3"
};

const char ExplosionMediumFiles[][7+1] =
{
	"explo01",
	"explo02",
	"explo03",
	"explo04",
	"explo05",
	"explo06"
};

const char GunFlashFiles[][9+1] =
{
	"gunflash1",
	"gunflash2",
	"gunflash3",
	"gunflash4"
};

const char RainSplashupFiles[][10+1] =
{
	"splash_up1",
	"splash_up2"
};

const char BirdfrontFiles[][8+1] =
{
	"birdf_01",
	"birdf_02",
	"birdf_03",
	"birdf_04"
};

const char BoatFiles[][8+1] =
{
	"boats_01",
	"boats_02",
	"boats_03",
	"boats_04",
	"boats_05",
	"boats_06",
	"boats_07",
	"boats_08"
};

const char CardebrisFiles[][12+1] =
{
	"cardebris_01",
	"cardebris_02",
	"cardebris_03",
	"cardebris_04"
};
				
const char CarsplashFiles[][12+1] =
{
	"carsplash_01",
	"carsplash_02",
	"carsplash_03",
	"carsplash_04"
};

CParticle gParticleArray[MAX_PARTICLES_ON_SCREEN];

RwTexture *gpSmokeTex[MAX_SMOKE_FILES];
RwTexture *gpSmoke2Tex;
RwTexture *gpRubberTex[MAX_RUBBER_FILES];
RwTexture *gpRainSplashTex[MAX_RAINSPLASH_FILES];
RwTexture *gpWatersprayTex[MAX_WATERSPRAY_FILES];
RwTexture *gpExplosionMediumTex[MAX_EXPLOSIONMEDIUM_FILES];
RwTexture *gpGunFlashTex[MAX_GUNFLASH_FILES];
RwTexture *gpRainSplashupTex[MAX_RAINSPLASHUP_FILES];
RwTexture *gpBirdfrontTex[MAX_BIRDFRONT_FILES];
RwTexture *gpBoatTex[MAX_BOAT_FILES];
RwTexture *gpCarDebrisTex[MAX_CARDEBRIS_FILES];
RwTexture *gpCarSplashTex[MAX_CARSPLASH_FILES];

RwTexture *gpBoatWakeTex;
RwTexture *gpFlame1Tex;
RwTexture *gpFlame5Tex;
RwTexture *gpRainDropSmallTex;
RwTexture *gpBloodTex;
RwTexture *gpLeafTex[MAX_LEAF_FILES];
RwTexture *gpCloudTex1;
RwTexture *gpCloudTex4;
RwTexture *gpBloodSmallTex;
RwTexture *gpGungeTex;
RwTexture *gpCollisionSmokeTex;
RwTexture *gpBulletHitTex;
RwTexture *gpGunShellTex;
RwTexture *gpPointlightTex;

RwRaster  *gpSmokeRaster[MAX_SMOKE_FILES];
RwRaster  *gpSmoke2Raster;
RwRaster  *gpRubberRaster[MAX_RUBBER_FILES];
RwRaster  *gpRainSplashRaster[MAX_RAINSPLASH_FILES];
RwRaster  *gpWatersprayRaster[MAX_WATERSPRAY_FILES];
RwRaster  *gpExplosionMediumRaster[MAX_EXPLOSIONMEDIUM_FILES];
RwRaster  *gpGunFlashRaster[MAX_GUNFLASH_FILES];
RwRaster  *gpRainSplashupRaster[MAX_RAINSPLASHUP_FILES];
RwRaster  *gpBirdfrontRaster[MAX_BIRDFRONT_FILES];
RwRaster  *gpBoatRaster[MAX_BOAT_FILES];
RwRaster  *gpCarDebrisRaster[MAX_CARDEBRIS_FILES];
RwRaster  *gpCarSplashRaster[MAX_CARSPLASH_FILES];

RwRaster  *gpBoatWakeRaster;
RwRaster  *gpFlame1Raster;
RwRaster  *gpFlame5Raster;
RwRaster  *gpRainDropSmallRaster;
RwRaster  *gpBloodRaster;
RwRaster  *gpLeafRaster[MAX_LEAF_FILES];
RwRaster  *gpCloudRaster1;
RwRaster  *gpCloudRaster4;
RwRaster  *gpBloodSmallRaster;
RwRaster  *gpGungeRaster;
RwRaster  *gpCollisionSmokeRaster;
RwRaster  *gpBulletHitRaster;
RwRaster  *gpGunShellRaster;
RwRaster  *gpPointlightRaster;

RwTexture *gpRainDropTex;
RwRaster  *gpRainDropRaster;

RwTexture *gpSparkTex;
RwTexture *gpNewspaperTex;
RwTexture *gpGunSmokeTex;
RwTexture *gpDotTex;
RwTexture *gpHeatHazeTex;
RwTexture *gpBeastieTex;
RwTexture *gpRainDripTex[MAX_RAINDRIP_FILES];
RwTexture *gpRainDripDarkTex[MAX_RAINDRIP_FILES];

RwRaster *gpSparkRaster;
RwRaster *gpNewspaperRaster;
RwRaster *gpGunSmokeRaster;
RwRaster *gpDotRaster;
RwRaster *gpHeatHazeRaster;
RwRaster *gpBeastieRaster;
RwRaster *gpRainDripRaster[MAX_RAINDRIP_FILES];
RwRaster *gpRainDripDarkRaster[MAX_RAINDRIP_FILES];

//+ rouz edit (Claude)
float      Particle_ms_afRandTable[PARTICLE_RAND_TABLE_SIZE];
CParticle *Particle_m_pUnusedListHead;
float      Particle_m_SinTable[PARTICLE_SIN_COS_TABLE_SIZE];
float      Particle_m_CosTable[PARTICLE_SIN_COS_TABLE_SIZE];

#define RAND_TABLE_SIZE PARTICLE_RAND_TABLE_SIZE
#define SIN_COS_TABLE_SIZE PARTICLE_SIN_COS_TABLE_SIZE
#define ms_afRandTable Particle_ms_afRandTable
#define m_pUnusedListHead Particle_m_pUnusedListHead
//- rouz edit (Claude)

int32 Randomizer;
int32 nParticleCreationInterval = 1;
float PARTICLE_WIND_TEST_SCALE  = 0.002f;
float fParticleScaleLimit       = 0.5f;

bool clearWaterDrop;
int32 numWaterDropOnScreen;

// rouz edit (Claude): the debug menu tweaks of these are in re3.cpp

//+ rouz edit (Claude)
static float TabSin(int32 value) { return Particle_m_SinTable[value]; }
static float TabCos(int32 value) { return Particle_m_CosTable[value]; }
static CVector V3(float x, float y, float z) { CVector v; v.x = x; v.y = y; v.z = z; return v; }
static CVector VAdd(CVector a, CVector b) { return V3(a.x+b.x, a.y+b.y, a.z+b.z); }
static CVector VSub(CVector a, CVector b) { return V3(a.x-b.x, a.y-b.y, a.z-b.z); }
static CVector VScale(CVector a, float f) { return V3(a.x*f, a.y*f, a.z*f); }
static float VDot(CVector a, CVector b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
static float VMagSqr(CVector a) { return VDot(a, a); }
static float VMag(CVector a) { return Sqrt(VMagSqr(a)); }
static CVector VNormalised(CVector a)
{
	// Same as CVector::Normalise, a zero vector becomes (1,0,0)
	float sq = VMagSqr(a);
	if ( sq > 0.0f )
		return VScale(a, 1.0f / Sqrt(sq));
	return V3(1.0f, 0.0f, 0.0f);
}

// Project a world position to the screen through the C sprite code
static bool ParticleCalcScreenCoors(const CVector *in, CVector *out, float *w, float *h, bool farclip)
{
	return Sprite_CalcScreenCoors(Sprite_VectorRef(&in->x, &in->y, &in->z), Sprite_VectorOut(&out->x, &out->y, &out->z), w, h, farclip);
}

static void ParticleRender2DRotate(float x, float y, float w, float h, const RwRGBA *colour, int16_t intens, float rotation, uint8_t alpha)
{
	Sprite_RenderBufferedOneXLUSprite2D_Rotate_Dimension(x, y, w, h, Sprite_ColourRef(&colour->red, &colour->green, &colour->blue, &colour->alpha), intens, rotation, alpha);
}

static void ParticleRender2D(float x, float y, float w, float h, const RwRGBA *colour, int16_t intens, uint8_t alpha)
{
	Sprite_RenderBufferedOneXLUSprite2D(x, y, w, h, Sprite_ColourRef(&colour->red, &colour->green, &colour->blue, &colour->alpha), intens, alpha);
}

// The weapon type the player is holding
static int32 PlayerWeaponType(void)
{
	CPedData *ped = Ped_GetData((CPed *)FindPlayerPed());
	return ped->m_weapons[ped->m_currentWeapon].m_eWeaponType;
}

// Step to the next particle of a system, unlinking the current one first if asked
static void _Next(CParticle **pParticle, CParticle **pPrevParticle, tParticleSystemData *pPSystemData, bool bRemoveParticle)
{
	if ( bRemoveParticle )
	{
		Particle_RemoveParticle(*pParticle, *pPrevParticle, pPSystemData);

		if ( *pPrevParticle )
			*pParticle = (*pPrevParticle)->m_pNext;
		else
			*pParticle = pPSystemData->m_pParticles;
	}
	else
	{
		*pPrevParticle = *pParticle;
		*pParticle = (*pParticle)->m_pNext;
	}
}
//- rouz edit (Claude)



void Particle_ReloadConfig(void)
{
	debug("Initialising CParticleMgr...");
	
	//+ rouz edit (ChatGPT)
	// Enter the C configuration parser and clear the same particle list slots
	ParticleMgr_Initialise();
	//- rouz edit (ChatGPT)
	
	debug("Initialising CParticle...");
	
	m_pUnusedListHead = gParticleArray;
	
	for ( int32 i = 0; i < MAX_PARTICLES_ON_SCREEN; i++ )
	{
		if ( i == MAX_PARTICLES_ON_SCREEN - 1 )
			gParticleArray[i].m_pNext = nil;
		else
			gParticleArray[i].m_pNext = &gParticleArray[i + 1];
		
		gParticleArray[i].m_vecPosition = V3(0.0f, 0.0f, 0.0f);

		gParticleArray[i].m_vecVelocity = V3(0.0f, 0.0f, 0.0f);

		gParticleArray[i].m_nTimeWhenWillBeDestroyed = 0;

		gParticleArray[i].m_nTimeWhenColorWillBeChanged = 0;

		gParticleArray[i].m_fSize = 0.2f;

		gParticleArray[i].m_fExpansionRate = 0.0f;

		gParticleArray[i].m_nColorIntensity = 255;

		gParticleArray[i].m_nFadeToBlackTimer = 0;

		gParticleArray[i].m_nAlpha = 255;

		gParticleArray[i].m_nFadeAlphaTimer = 0;

		gParticleArray[i].m_nCurrentZRotation = 0;

		gParticleArray[i].m_nZRotationTimer = 0;

		gParticleArray[i].m_fCurrentZRadius = 0.0f;

		gParticleArray[i].m_nZRadiusTimer = 0;

		gParticleArray[i].m_nCurrentFrame = 0;

		gParticleArray[i].m_nAnimationSpeedTimer = 0;

		gParticleArray[i].m_nRotation = 0;

		gParticleArray[i].m_nRotationStep = 0;
	}
}

void Particle_Initialise(void)
{
	Particle_ReloadConfig();

	ParticleObject_Initialise();

	float randVal = -1.0f;
	for ( int32 i = 0; i < RAND_TABLE_SIZE; i++ )
	{
		ms_afRandTable[i] = randVal;
		randVal += 0.1f;
	}
	
	for ( int32 i = 0; i < SIN_COS_TABLE_SIZE; i++ )
	{		
		float angle = DEGTORAD((float)i * (float)(360.0f / SIN_COS_TABLE_SIZE));

		Particle_m_SinTable[i] = Sin(angle);
		Particle_m_CosTable[i] = Cos(angle);
	}
	
	// Use the complete C texture dictionary owner with the original live arguments
	int32 slot = TxdStore_FindTxdSlot("particle");

	// Use the complete C texture dictionary owner with the original live arguments
	TxdStore_PushCurrentTxd();
	// Use the complete C texture dictionary owner with the original live arguments
	TxdStore_SetCurrentTxd(slot);
	
	for ( int32 i = 0; i < MAX_SMOKE_FILES; i++ )
	{
		gpSmokeTex[i] = RwTextureRead(SmokeFiles[i], nil);
		gpSmokeRaster[i] = RwTextureGetRaster(gpSmokeTex[i]);
	}
	
	gpSmoke2Tex = RwTextureRead("smokeII_3", nil);
	gpSmoke2Raster = RwTextureGetRaster(gpSmoke2Tex);
	
	for ( int32 i = 0; i < MAX_RUBBER_FILES; i++ )
	{
		gpRubberTex[i] = RwTextureRead(RubberFiles[i], nil);
		gpRubberRaster[i] = RwTextureGetRaster(gpRubberTex[i]);
	}
	
	for ( int32 i = 0; i < MAX_RAINSPLASH_FILES; i++ )
	{
		gpRainSplashTex[i] = RwTextureRead(RainSplashFiles[i], nil);
		gpRainSplashRaster[i] = RwTextureGetRaster(gpRainSplashTex[i]);
	}
	
	for ( int32 i = 0; i < MAX_WATERSPRAY_FILES; i++ )
	{
		gpWatersprayTex[i] = RwTextureRead(WatersprayFiles[i], nil);
		gpWatersprayRaster[i] = RwTextureGetRaster(gpWatersprayTex[i]);
	}
	
	for ( int32 i = 0; i < MAX_EXPLOSIONMEDIUM_FILES; i++ )
	{
		gpExplosionMediumTex[i] = RwTextureRead(ExplosionMediumFiles[i], nil);
		gpExplosionMediumRaster[i] = RwTextureGetRaster(gpExplosionMediumTex[i]);
	}
	
	for ( int32 i = 0; i < MAX_GUNFLASH_FILES; i++ )
	{
		gpGunFlashTex[i] = RwTextureRead(GunFlashFiles[i], nil);
		gpGunFlashRaster[i] = RwTextureGetRaster(gpGunFlashTex[i]);
	}
	
	gpRainDropTex = RwTextureRead("raindrop4", nil);
	gpRainDropRaster = RwTextureGetRaster(gpRainDropTex);

	
	for ( int32 i = 0; i < MAX_RAINSPLASHUP_FILES; i++ )
	{
		gpRainSplashupTex[i] = RwTextureRead(RainSplashupFiles[i], nil);
		gpRainSplashupRaster[i] = RwTextureGetRaster(gpRainSplashupTex[i]);
	}
	
	for ( int32 i = 0; i < MAX_BIRDFRONT_FILES; i++ )
	{
		gpBirdfrontTex[i] = RwTextureRead(BirdfrontFiles[i], nil);
		gpBirdfrontRaster[i] = RwTextureGetRaster(gpBirdfrontTex[i]);
	}
	
	for ( int32 i = 0; i < MAX_BOAT_FILES; i++ )
	{
		gpBoatTex[i] = RwTextureRead(BoatFiles[i], nil);
		gpBoatRaster[i] = RwTextureGetRaster(gpBoatTex[i]);
	}
	
	for ( int32 i = 0; i < MAX_CARDEBRIS_FILES; i++ )
	{
		gpCarDebrisTex[i] = RwTextureRead(CardebrisFiles[i], nil);
		gpCarDebrisRaster[i] = RwTextureGetRaster(gpCarDebrisTex[i]);
	}
	
	for ( int32 i = 0; i < MAX_CARSPLASH_FILES; i++ )
	{
		gpCarSplashTex[i] = RwTextureRead(CarsplashFiles[i], nil);
		gpCarSplashRaster[i] = RwTextureGetRaster(gpCarSplashTex[i]);
	}

	gpBoatWakeTex = RwTextureRead("boatwake2", nil);
	gpBoatWakeRaster = RwTextureGetRaster(gpBoatWakeTex);
	
	gpFlame1Tex = RwTextureRead("flame1", nil);
	gpFlame1Raster = RwTextureGetRaster(gpFlame1Tex);

	gpFlame5Tex = RwTextureRead("flame5", nil);
	
//#ifdef FIX_BUGS
#if 0
	gpFlame5Raster = RwTextureGetRaster(gpFlame5Tex);
#else
	// this seems to have become more of a design choice
	gpFlame5Raster = RwTextureGetRaster(gpFlame1Tex);	// copy-paste bug ?
#endif

	gpRainDropSmallTex = RwTextureRead("rainsmall", nil);
	gpRainDropSmallRaster = RwTextureGetRaster(gpRainDropSmallTex);

	gpBloodTex = RwTextureRead("blood", nil);
	gpBloodRaster = RwTextureGetRaster(gpBloodTex);

	gpLeafTex[0] = RwTextureRead("gameleaf01_64", nil);
	gpLeafRaster[0] = RwTextureGetRaster(gpLeafTex[0]);
	
	gpLeafTex[1] = RwTextureRead("letter", nil);
	gpLeafRaster[1] = RwTextureGetRaster(gpLeafTex[1]);

	gpCloudTex1 = RwTextureRead("cloud3", nil);
	gpCloudRaster1 = RwTextureGetRaster(gpCloudTex1);

	gpCloudTex4 = RwTextureRead("cloudmasked", nil);
	gpCloudRaster4 = RwTextureGetRaster(gpCloudTex4);

	gpBloodSmallTex = RwTextureRead("bloodsplat2", nil);
	gpBloodSmallRaster = RwTextureGetRaster(gpBloodSmallTex);

	gpGungeTex = RwTextureRead("gunge", nil);
	gpGungeRaster = RwTextureGetRaster(gpGungeTex);

	gpCollisionSmokeTex = RwTextureRead("collisionsmoke", nil);
	gpCollisionSmokeRaster = RwTextureGetRaster(gpCollisionSmokeTex);

	gpBulletHitTex = RwTextureRead("bullethitsmoke", nil);
	gpBulletHitRaster = RwTextureGetRaster(gpBulletHitTex);

	gpGunShellTex = RwTextureRead("gunshell", nil);
	gpGunShellRaster = RwTextureGetRaster(gpGunShellTex);

	gpPointlightTex = RwTextureRead("pointlight", nil);
	gpPointlightRaster = RwTextureGetRaster(gpPointlightTex);
	
	gpSparkTex = RwTextureRead("spark", nil);
	gpSparkRaster = RwTextureGetRaster(gpSparkTex);
	
	gpNewspaperTex = RwTextureRead("newspaper02_64", nil);
	gpNewspaperRaster = RwTextureGetRaster(gpNewspaperTex);
	
	gpGunSmokeTex = RwTextureRead("gunsmoke3", nil);
	gpGunSmokeRaster = RwTextureGetRaster(gpGunSmokeTex);
	
	gpDotTex = RwTextureRead("dot", nil);
	gpDotRaster = RwTextureGetRaster(gpDotTex);
	
	gpHeatHazeTex = RwTextureRead("heathaze", nil);
	gpHeatHazeRaster = RwTextureGetRaster(gpHeatHazeTex);
	
	gpBeastieTex = RwTextureRead("beastie", nil);
	gpBeastieRaster = RwTextureGetRaster(gpBeastieTex);
	
	gpRainDripTex[0] = RwTextureRead("raindrip64", nil);
	gpRainDripRaster[0] = RwTextureGetRaster(gpRainDripTex[0]);
	
	gpRainDripTex[1] = RwTextureRead("raindripb64", nil);
	gpRainDripRaster[1] = RwTextureGetRaster(gpRainDripTex[1]);
	
	gpRainDripDarkTex[0] = RwTextureRead("raindrip64_d", nil);
	gpRainDripDarkRaster[0] = RwTextureGetRaster(gpRainDripDarkTex[0]);
	
	gpRainDripDarkTex[1] = RwTextureRead("raindripb64_d", nil);
	gpRainDripDarkRaster[1] = RwTextureGetRaster(gpRainDripDarkTex[1]);
	
	// Use the complete C texture dictionary owner with the original live arguments
	TxdStore_PopCurrentTxd();
	
	for ( int32 i = 0; i < MAX_PARTICLES; i++ )
	{
		tParticleSystemData *entry = &mod_ParticleSystemManager.m_aParticles[i];
		
		switch ( i )
		{
			case PARTICLE_SPARK:
			case PARTICLE_SPARK_SMALL:
			case PARTICLE_RAINDROP_SMALL:
			case PARTICLE_HELI_ATTACK:
				entry->m_ppRaster = &gpRainDropSmallRaster;
				break;
			
			case PARTICLE_WATER_SPARK:
				entry->m_ppRaster = &gpSparkRaster;
				break;
			
			case PARTICLE_WHEEL_DIRT:
			case PARTICLE_SAND:
			case PARTICLE_STEAM2:
			case PARTICLE_STEAM_NY:
			case PARTICLE_STEAM_NY_SLOWMOTION:
			case PARTICLE_GROUND_STEAM:
			case PARTICLE_ENGINE_STEAM:
			case PARTICLE_PEDFOOT_DUST:
			case PARTICLE_CAR_DUST:
			case PARTICLE_EXHAUST_FUMES:
				entry->m_ppRaster = &gpSmoke2Raster;
				break;
			
			case PARTICLE_WHEEL_WATER:
			case PARTICLE_WATER:
			case PARTICLE_SMOKE:
			case PARTICLE_SMOKE_SLOWMOTION:
			case PARTICLE_DRY_ICE:
			case PARTICLE_GARAGEPAINT_SPRAY:
			case PARTICLE_STEAM:
			case PARTICLE_WATER_CANNON:
			case PARTICLE_EXTINGUISH_STEAM:
			case PARTICLE_HELI_DUST:
			case PARTICLE_PAINT_SMOKE:
			case PARTICLE_BULLETHIT_SMOKE:
				entry->m_ppRaster = gpSmokeRaster;
				break;
			
			case PARTICLE_BLOOD:
				entry->m_ppRaster = &gpBloodRaster;
				break;
			
			case PARTICLE_BLOOD_SMALL:
			case PARTICLE_BLOOD_SPURT:
				entry->m_ppRaster = &gpBloodSmallRaster;
				break;
			
			case PARTICLE_DEBRIS:
			case PARTICLE_TREE_LEAVES:
				entry->m_ppRaster = gpLeafRaster;
				break;
			
			case PARTICLE_DEBRIS2:
				entry->m_ppRaster = &gpGungeRaster;
				break;
			
			case PARTICLE_FLYERS:
				entry->m_ppRaster = &gpNewspaperRaster;
				break;
			
			case PARTICLE_FLAME:
			case PARTICLE_CARFLAME:
				entry->m_ppRaster = &gpFlame1Raster;
				break;
			
			case PARTICLE_FIREBALL:
				entry->m_ppRaster = &gpFlame5Raster;
				break;
			
			case PARTICLE_GUNFLASH:
			case PARTICLE_GUNFLASH_NOANIM:
				entry->m_ppRaster = gpGunFlashRaster;
				break;
			
			
			case PARTICLE_GUNSMOKE:
			case PARTICLE_WATERDROP:
			case PARTICLE_BLOODDROP:
			case PARTICLE_HEATHAZE:
			case PARTICLE_HEATHAZE_IN_DIST:
				entry->m_ppRaster = nil;
				break;
			
			case PARTICLE_GUNSMOKE2:
			case PARTICLE_BOAT_THRUSTJET:
			case PARTICLE_RUBBER_SMOKE:
				entry->m_ppRaster = gpRubberRaster;
				break;
			
			case PARTICLE_CIGARETTE_SMOKE:
				entry->m_ppRaster = &gpGunSmokeRaster;
				break;
			
			case PARTICLE_TEARGAS:
				entry->m_ppRaster = &gpHeatHazeRaster;
				break;
			
			case PARTICLE_SHARD:
			case PARTICLE_RAINDROP:
			case PARTICLE_RAINDROP_2D:
				entry->m_ppRaster = &gpRainDropRaster;
				break;
			
			case PARTICLE_SPLASH:
			case PARTICLE_PED_SPLASH:
			case PARTICLE_CAR_SPLASH:
			case PARTICLE_WATER_HYDRANT:
				entry->m_ppRaster = gpCarSplashRaster;
				break;
			
			case PARTICLE_RAIN_SPLASH:
			case PARTICLE_RAIN_SPLASH_BIGGROW:
				entry->m_ppRaster = gpRainSplashRaster;
				break;
			
			case PARTICLE_RAIN_SPLASHUP:
				entry->m_ppRaster = gpRainSplashupRaster;
				break;
			
			case PARTICLE_WATERSPRAY:
				entry->m_ppRaster = gpWatersprayRaster;
				break;
			
			case PARTICLE_EXPLOSION_MEDIUM:
			case PARTICLE_EXPLOSION_LARGE:
			case PARTICLE_EXPLOSION_MFAST:
			case PARTICLE_EXPLOSION_LFAST:
				entry->m_ppRaster = gpExplosionMediumRaster;
				break;
			
			case PARTICLE_BOAT_SPLASH:
				entry->m_ppRaster = &gpBoatWakeRaster;
				break;
			
			case PARTICLE_ENGINE_SMOKE:
			case PARTICLE_ENGINE_SMOKE2:
			case PARTICLE_CARFLAME_SMOKE:
			case PARTICLE_FIREBALL_SMOKE:
			case PARTICLE_ROCKET_SMOKE:
			case PARTICLE_TEST:
				entry->m_ppRaster = &gpCloudRaster4;
				break;
			
			case PARTICLE_CARCOLLISION_DUST:
			case PARTICLE_BURNINGRUBBER_SMOKE:
				entry->m_ppRaster = &gpCollisionSmokeRaster;
				break;
			
			case PARTICLE_CAR_DEBRIS:
			case PARTICLE_HELI_DEBRIS:
			case PARTICLE_BIRD_DEBRIS:
				entry->m_ppRaster = gpCarDebrisRaster;
				break;
			
			case PARTICLE_GUNSHELL_FIRST:
			case PARTICLE_GUNSHELL:
			case PARTICLE_GUNSHELL_BUMP1:
			case PARTICLE_GUNSHELL_BUMP2:
				entry->m_ppRaster = &gpGunShellRaster;
				break;
			
			
			case PARTICLE_BIRD_FRONT:
				entry->m_ppRaster = gpBirdfrontRaster;
				break;
			
			case PARTICLE_SHIP_SIDE:
				entry->m_ppRaster = gpBoatRaster;
				break;
			
			case PARTICLE_BEASTIE:
				entry->m_ppRaster = &gpBeastieRaster;
				break;
		}
	}

	debug("CParticle ready");
}

void Particle_Shutdown(void)
{
	debug("Shutting down CParticle...");

	for ( int32 i = 0; i < MAX_SMOKE_FILES; i++ )
	{
		RwTextureDestroy(gpSmokeTex[i]);
		gpSmokeTex[i] = nil;
	}

	RwTextureDestroy(gpSmoke2Tex);
	gpSmoke2Tex = nil;
	 
	for ( int32 i = 0; i < MAX_RUBBER_FILES; i++ )
	{
		RwTextureDestroy(gpRubberTex[i]);
		gpRubberTex[i] = nil;
	}
	
	for ( int32 i = 0; i < MAX_RAINSPLASH_FILES; i++ )
	{
		RwTextureDestroy(gpRainSplashTex[i]);
		gpRainSplashTex[i] = nil;
	}
	
	for ( int32 i = 0; i < MAX_WATERSPRAY_FILES; i++ )
	{
		RwTextureDestroy(gpWatersprayTex[i]);
		gpWatersprayTex[i] = nil;
	}
	
	for ( int32 i = 0; i < MAX_EXPLOSIONMEDIUM_FILES; i++ )
	{
		RwTextureDestroy(gpExplosionMediumTex[i]);
		gpExplosionMediumTex[i] = nil;
	}
	
	for ( int32 i = 0; i < MAX_GUNFLASH_FILES; i++ )
	{
		RwTextureDestroy(gpGunFlashTex[i]);
		gpGunFlashTex[i] = nil;
	}
	
	RwTextureDestroy(gpRainDropTex);
	gpRainDropTex = nil;
	
	for ( int32 i = 0; i < MAX_RAINSPLASHUP_FILES; i++ )
	{
		RwTextureDestroy(gpRainSplashupTex[i]);
		gpRainSplashupTex[i] = nil;
	}
	
	for ( int32 i = 0; i < MAX_BIRDFRONT_FILES; i++ )
	{
		RwTextureDestroy(gpBirdfrontTex[i]);
		gpBirdfrontTex[i] = nil;
	}
	
	for ( int32 i = 0; i < MAX_BOAT_FILES; i++ )
	{
		RwTextureDestroy(gpBoatTex[i]);
		gpBoatTex[i] = nil;
	}
	
	for ( int32 i = 0; i < MAX_CARDEBRIS_FILES; i++ )
	{
		RwTextureDestroy(gpCarDebrisTex[i]);
		gpCarDebrisTex[i] = nil;
	}
	
	for ( int32 i = 0; i < MAX_CARSPLASH_FILES; i++ )
	{
		RwTextureDestroy(gpCarSplashTex[i]);
		gpCarSplashTex[i] = nil;
	}
	
	for ( int32 i = 0; i < MAX_RAINDRIP_FILES; i++ )
	{
		RwTextureDestroy(gpRainDripTex[i]);
		gpRainDripTex[i] = nil;

		RwTextureDestroy(gpRainDripDarkTex[i]);
		gpRainDripDarkTex[i] = nil;
	}
	
	RwTextureDestroy(gpBoatWakeTex);
	gpBoatWakeTex = nil;

	RwTextureDestroy(gpFlame1Tex);
	gpFlame1Tex = nil;

	RwTextureDestroy(gpFlame5Tex);
	gpFlame5Tex = nil;
	
	RwTextureDestroy(gpRainDropSmallTex);
	gpRainDropSmallTex = nil;
	
	RwTextureDestroy(gpBloodTex);
	gpBloodTex = nil;
	
	RwTextureDestroy(gpLeafTex[0]);
	gpLeafTex[0] = nil;

	RwTextureDestroy(gpLeafTex[1]);
	gpLeafTex[1] = nil;
	
	RwTextureDestroy(gpCloudTex1);
	gpCloudTex1 = nil;
	
	RwTextureDestroy(gpCloudTex4);
	gpCloudTex4 = nil;
	
	RwTextureDestroy(gpBloodSmallTex);
	gpBloodSmallTex = nil;
	
	RwTextureDestroy(gpGungeTex);
	gpGungeTex = nil;
	
	RwTextureDestroy(gpCollisionSmokeTex);
	gpCollisionSmokeTex = nil;
	
	RwTextureDestroy(gpBulletHitTex);
	gpBulletHitTex = nil;
	
	RwTextureDestroy(gpGunShellTex);
	gpGunShellTex = nil;
	
	RwTextureDestroy(gpPointlightTex);
	gpPointlightTex = nil;

	RwTextureDestroy(gpSparkTex);
	gpSparkTex = nil;
	
	RwTextureDestroy(gpNewspaperTex);
	gpNewspaperTex = nil;

	RwTextureDestroy(gpGunSmokeTex);
	gpGunSmokeTex = nil;
	
	RwTextureDestroy(gpDotTex);
	gpDotTex = nil;
	RwTextureDestroy(gpHeatHazeTex);
	gpHeatHazeTex = nil;
	
	RwTextureDestroy(gpBeastieTex);
	gpBeastieTex = nil;

	int32 slot;

	// Use the complete C texture dictionary owner with the original live arguments
	slot = TxdStore_FindTxdSlot("particle");
	// Use the complete C texture dictionary owner with the original live arguments
	TxdStore_RemoveTxdSlot(slot);

	debug("CParticle shut down");
}


void Particle_AddParticlesAlongLine(int32 type, const CVector *vecStart, const CVector *vecEnd, const CVector *vecDir, float fPower, CEntity *pEntity, float fSize, int32 nRotationSpeed, int32 nRotation, int32 nCurFrame, int32 nLifeSpan)
{
	CVector vecDist = VSub(*vecEnd, *vecStart);
	float fDist = VMag(vecDist);
	// Delegate the number of steps to the C implementation
	int32 nSteps = Particle_LineSteps(fDist, fPower);

	CVector vecStep = VScale(vecDist, 1.0f / (float)nSteps); 

	for ( int32 i = 0; i < nSteps; i++ )
	{
		CVector vecPos = VAdd(VScale(vecStep, (float)i), *vecStart);
		Particle_AddParticle(type, &vecPos, vecDir, pEntity, fSize, nRotationSpeed, nRotation, nCurFrame, nLifeSpan);
	}
}

void Particle_AddParticlesAlongLineColour(int32 type, const CVector *vecStart, const CVector *vecEnd, const CVector *vecDir, float fPower, CEntity *pEntity, float fSize, const CRGBA *color, int32 nRotationSpeed, int32 nRotation, int32 nCurFrame, int32 nLifeSpan)
{
	CVector vecDist = VSub(*vecEnd, *vecStart);
	float fDist = VMag(vecDist);
	// Delegate the number of steps to the C implementation
	int32 nSteps = Particle_LineSteps(fDist, fPower);
	
	CVector vecStep = VScale(vecDist, 1.0f / (float)nSteps); 

	for ( int32 i = 0; i < nSteps; i++ )
	{		
		CVector vecPos = VAdd(VScale(vecStep, (float)i), *vecStart);
		
		Particle_AddParticleColour(type, &vecPos, vecDir, pEntity, fSize, color, nRotationSpeed, nRotation, nCurFrame, nLifeSpan);
	}
}

CParticle *Particle_AddParticle(int32 type, const CVector *vecPos, const CVector *vecDir, CEntity *pEntity, float fSize, int32 nRotationSpeed, int32 nRotation, int32 nCurFrame, int32 nLifeSpan)
{
	CRGBA color = RGBA_Make(0, 0, 0, 0);
	return Particle_AddParticleColour(type, vecPos, vecDir, pEntity, fSize, &color, nRotationSpeed, nRotation, nCurFrame, nLifeSpan);
}

CParticle *Particle_AddParticleColour(int32 type, const CVector *pVecPos, const CVector *pVecDir, CEntity *pEntity, float fSize, const CRGBA *pColor, int32 nRotationSpeed, int32 nRotation, int32 nCurFrame, int32 nLifeSpan)
{
	//+ rouz edit (Claude)
	// Local copies stand in for the original reference parameters
	const CVector vecPos = *pVecPos;
	const CVector vecDir = *pVecDir;
	const RwRGBA color = *(const RwRGBA *)pColor;
	//- rouz edit (Claude)

	if ( Timer_GetIsPaused() )
		return nil;

	if ( ( type == PARTICLE_ENGINE_SMOKE
		|| type == PARTICLE_ENGINE_SMOKE2
		|| type == PARTICLE_ENGINE_STEAM
		|| type == PARTICLE_CARFLAME_SMOKE
		|| type == PARTICLE_RUBBER_SMOKE
		|| type == PARTICLE_BURNINGRUBBER_SMOKE
		|| type == PARTICLE_EXHAUST_FUMES
		|| type == PARTICLE_CARCOLLISION_DUST )
		&& nParticleCreationInterval & (*Timer_GetFrameCounter()) )
	{
		return nil;
	}

	if ( !Replay_IsPlayingBack() ) // rouz edit (ChatGPT)
		Replay_RecordParticle(type, &vecPos, &vecDir, fSize, &color); // rouz edit (Claude)
	
	CParticle *pParticle = m_pUnusedListHead;
	
	if ( pParticle == nil )
		return nil;
	
	tParticleSystemData *psystem = &mod_ParticleSystemManager.m_aParticles[type];
	
	//+ rouz edit (Claude)
	// Skip particles further than the creation range from the camera
	if ( psystem->m_fCreateRange != 0.0f )
	{
		CVector camPos;
		Camera_GetPosition(&camPos);
		if ( psystem->m_fCreateRange < VMagSqr(VSub(camPos, vecPos)) )
			return nil;
	}
	//- rouz edit (Claude)
	
	
	pParticle->m_fSize = psystem->m_fDefaultInitialRadius;
	pParticle->m_fExpansionRate = psystem->m_fExpansionRate;
	
	if ( nLifeSpan != 0 )
		pParticle->m_nTimeWhenWillBeDestroyed = (*Timer_GetTimeInMilliseconds()) + nLifeSpan;
	else
		pParticle->m_nTimeWhenWillBeDestroyed = (*Timer_GetTimeInMilliseconds()) + psystem->m_nLifeSpan;

	pParticle->m_nColorIntensity = psystem->m_nFadeToBlackInitialIntensity;
	
	pParticle->m_nFadeToBlackTimer = psystem->m_nFadeToBlackAmount;
	
	if ( psystem->m_nFadeToBlackTime )
		pParticle->m_nFadeToBlackTimer /= psystem->m_nFadeToBlackTime;
	
	pParticle->m_nAlpha = psystem->m_nFadeAlphaInitialIntensity;
	
	pParticle->m_nFadeAlphaTimer = psystem->m_nFadeAlphaAmount;
	
	if ( psystem->m_nFadeAlphaTime )
		pParticle->m_nFadeAlphaTimer /= psystem->m_nFadeAlphaTime;
	
	pParticle->m_nCurrentZRotation = psystem->m_nZRotationInitialAngle;
	pParticle->m_fCurrentZRadius = psystem->m_fInitialZRadius;
	
	if ( nCurFrame != 0 )
		pParticle->m_nCurrentFrame = nCurFrame;
	else
		pParticle->m_nCurrentFrame = psystem->m_nStartAnimationFrame;
	
	
	pParticle->m_nZRotationTimer = 0;
	pParticle->m_nZRadiusTimer = 0;
	pParticle->m_nAnimationSpeedTimer = 0;
	pParticle->m_fZGround = 0.0f;
	
	if ( type != PARTICLE_HEATHAZE )
		pParticle->m_vecPosition = vecPos;
	else
	{
		CVector screen;
		float w, h;

		if ( !ParticleCalcScreenCoors(&vecPos, &screen, &w, &h, true) )
			return nil;
		
		pParticle->m_vecPosition = screen;
		psystem->m_vecTextureStretch.x = w;
		psystem->m_vecTextureStretch.y = h;
	}
	
	pParticle->m_vecVelocity = vecDir;
	
	pParticle->m_vecParticleMovementOffset = V3(0.0f, 0.0f, 0.0f);
	pParticle->m_nTimeWhenColorWillBeChanged = 0;
	
	if ( color.alpha != 0 )
		pParticle->m_Color = color; // rouz edit (Claude)
	else
	{
		//+ rouz edit (ChatGPT)
		// Copy the original four C color channels into the native particle color
		RwRGBA renderColour={psystem->m_RenderColouring.red,psystem->m_RenderColouring.green,psystem->m_RenderColouring.blue,psystem->m_RenderColouring.alpha};
		pParticle->m_Color = renderColour; // rouz edit (Claude)
		//- rouz edit (ChatGPT)

		if ( psystem->m_ColorFadeTime != 0 )
			pParticle->m_nTimeWhenColorWillBeChanged = (*Timer_GetTimeInMilliseconds()) + psystem->m_ColorFadeTime;

		if ( psystem->m_InitialColorVariation != 0 )
		{
			int32 ColorVariation = General_GetRandomNumberInRangeInt(-psystem->m_InitialColorVariation, psystem->m_InitialColorVariation);
			//float ColorVariation = CGeneral::GetRandomNumberInRange((float)-psystem->m_InitialColorVariation, (float)psystem->m_InitialColorVariation);
  
			// Delegate the variation of the colour to the C implementation
			pParticle->m_Color.red = Particle_VaryColorChannel(pParticle->m_Color.red, ColorVariation);
			
			// Delegate the variation of the colour to the C implementation
			pParticle->m_Color.green = Particle_VaryColorChannel(pParticle->m_Color.green, ColorVariation);
			
			// Delegate the variation of the colour to the C implementation
			pParticle->m_Color.blue = Particle_VaryColorChannel(pParticle->m_Color.blue, ColorVariation);
		}
	}

	pParticle->m_nRotation = nRotation;
		
	if ( nRotationSpeed != 0 )
		pParticle->m_nRotationStep = nRotationSpeed;
	else
		pParticle->m_nRotationStep = psystem->m_nRotationSpeed;
	
	if ( General_GetRandomNumber() & 1 )
		pParticle->m_nRotationStep = -pParticle->m_nRotationStep;
	
	if ( psystem->m_fPositionRandomError != 0.0f )
	{
		pParticle->m_vecPosition.x += psystem->m_fPositionRandomError * ms_afRandTable[General_GetRandomNumber() % RAND_TABLE_SIZE];
		pParticle->m_vecPosition.y += psystem->m_fPositionRandomError * ms_afRandTable[General_GetRandomNumber() % RAND_TABLE_SIZE];
		
		if ( psystem->Flags & RAND_VERT_V )
			pParticle->m_vecPosition.z += psystem->m_fPositionRandomError * ms_afRandTable[General_GetRandomNumber() % RAND_TABLE_SIZE];
	}
	
	if ( psystem->m_fVelocityRandomError != 0.0f )
	{
		pParticle->m_vecVelocity.x += psystem->m_fVelocityRandomError * ms_afRandTable[General_GetRandomNumber() % RAND_TABLE_SIZE];
		pParticle->m_vecVelocity.y += psystem->m_fVelocityRandomError * ms_afRandTable[General_GetRandomNumber() % RAND_TABLE_SIZE];
    
		if ( psystem->Flags & RAND_VERT_V )
			pParticle->m_vecVelocity.z += psystem->m_fVelocityRandomError * ms_afRandTable[General_GetRandomNumber() % RAND_TABLE_SIZE];
	}
	
	if ( psystem->m_fExpansionRateError != 0.0f && !(psystem->Flags & SCREEN_TRAIL) )
		pParticle->m_fExpansionRate += psystem->m_fExpansionRateError * ms_afRandTable[General_GetRandomNumber() % RAND_TABLE_SIZE] + psystem->m_fExpansionRateError;
	
	if ( psystem->m_nRotationRateError != 0 )
		pParticle->m_nRotationStep += General_GetRandomNumberInRangeInt(-psystem->m_nRotationRateError, psystem->m_nRotationRateError);

	if ( psystem->m_nLifeSpanErrorShape != 0 )
	{
		float randVal = ms_afRandTable[General_GetRandomNumber() % RAND_TABLE_SIZE];
		if ( randVal > 0.0f )
			pParticle->m_nTimeWhenWillBeDestroyed += (int32)((float)psystem->m_nLifeSpan * randVal * (float)psystem->m_nLifeSpanErrorShape);
		else
			pParticle->m_nTimeWhenWillBeDestroyed += (int32)((float)psystem->m_nLifeSpan * randVal / (float)psystem->m_nLifeSpanErrorShape);
	}
	
	if ( psystem->Flags & ZCHECK_FIRST )
	{
		static bool bValidGroundFound = false;
		static CVector LastTestCoors;
		static float LastTestGroundZ;
		
		if ( bValidGroundFound 
			&& vecPos.x == LastTestCoors.x 
			&& vecPos.y == LastTestCoors.y 
			&& vecPos.z == LastTestCoors.z )
		{
			pParticle->m_fZGround = LastTestGroundZ;
		}
		else
		{
			bValidGroundFound = false;
			
			CColPoint point;
			CEntity *entity;
			
			CVector lineStart = VAdd(pParticle->m_vecPosition, V3(0.0f, 0.0f, 0.5f)); // rouz edit (Claude)
			if ( !World_ProcessVerticalLineP(
						&lineStart,
						-100.0f, &point, &entity, true, true, false, false, true, false, nil) )
			{
				return nil;
			}
			
			if ( point.point.z >= pParticle->m_vecPosition.z )
				return nil;
			
			pParticle->m_fZGround = point.point.z;
			bValidGroundFound = true;
			LastTestCoors = vecPos;
			LastTestGroundZ = point.point.z;
		}
	}
	
	if ( psystem->Flags & ZCHECK_BUMP )
	{
		static float Z_Ground = 0.0f;
		
		if ( psystem->Flags & ZCHECK_BUMP_FIRST )
		{
			bool bZFound = false;

			Z_Ground = World_FindGroundZFor3DCoord(vecPos.x, vecPos.y, vecPos.z, (bool *)&bZFound);

			if ( bZFound == false )
				return nil;

			pParticle->m_fZGround = Z_Ground;
		}
		
		pParticle->m_fZGround = Z_Ground;
	}
	
	switch ( type )
	{
		case PARTICLE_DEBRIS:
			pParticle->m_vecVelocity.z *= General_GetRandomNumberInRangeFloat(0.5f, 3.0f);
			break;
		
		case PARTICLE_EXPLOSION_MEDIUM:
			pParticle->m_nColorIntensity -= 30 * (General_GetRandomNumber() & 1); // mb "+= -30 * rand" here ?
			pParticle->m_nAnimationSpeedTimer = General_GetRandomNumber() & 7;
			pParticle->m_fSize = General_GetRandomNumberInRangeFloat(0.3f, 0.8f);
			pParticle->m_vecPosition.z -= General_GetRandomNumberInRangeFloat(-0.1f, 0.1f);
			break;
		
		case PARTICLE_EXPLOSION_LARGE:
			pParticle->m_nColorIntensity -= 30 * (General_GetRandomNumber() & 1); // mb "+= -30 * rand" here ?
			pParticle->m_nAnimationSpeedTimer = General_GetRandomNumber() & 7;
			pParticle->m_fSize = General_GetRandomNumberInRangeFloat(0.8f, 1.4f);
			pParticle->m_vecPosition.z -= General_GetRandomNumberInRangeFloat(-0.3f, 0.3f);
			break;
		
		case PARTICLE_WATER_HYDRANT:
			pParticle->m_vecPosition.z += 20.0f * psystem->m_fPositionRandomError * ms_afRandTable[General_GetRandomNumber() % RAND_TABLE_SIZE];
			break;
		default: break;
	}
	
	if ( fSize != 0.0f )
		pParticle->m_fSize = fSize;
	
	m_pUnusedListHead = pParticle->m_pNext;

	pParticle->m_pNext = psystem->m_pParticles;

	psystem->m_pParticles = pParticle;
	
	return pParticle;
}

void Particle_Update(void)
{
	if ( Timer_GetIsPaused() )
		return;

	CRGBA color = RGBA_Make(0, 0, 0, 0);
	
	float fFricDeccel50 = pow(0.50f, (*Timer_GetTimeStep()));
	float fFricDeccel80 = pow(0.80f, (*Timer_GetTimeStep()));
	float fFricDeccel90 = pow(0.90f, (*Timer_GetTimeStep()));
	float fFricDeccel95 = pow(0.95f, (*Timer_GetTimeStep()));
	float fFricDeccel96 = pow(0.96f, (*Timer_GetTimeStep()));
	float fFricDeccel99 = pow(0.99f, (*Timer_GetTimeStep()));
	
	ParticleObject_UpdateAll();
	
	// ejaculation at 23:00, 23:15, 23:30, 23:45 
	if ( Clock_hours == 23 &&
		(	   Clock_minutes == 0 
			|| Clock_minutes == 15 
			|| Clock_minutes == 30
			|| Clock_minutes == 45 ) )
	{
		//+ rouz edit (Claude)
		CVector splashPos = V3(557.03f, -4.0f, 151.46f);
		CVector splashDir = V3(0.0f, 0.0f, 2.5f);
		CRGBA splashColor = RGBA_Make(255, 255, 255, 255);
		//- rouz edit (Claude)
		Particle_AddParticleColour(PARTICLE_CAR_SPLASH,
					&splashPos,
					&splashDir,
					NULL,
					2.0f,
					&splashColor,
					0,
					0,
					1,
					1000);
	}

	for ( int32 i = 0; i < MAX_PARTICLES; i++ )
	{
		tParticleSystemData *psystem = &mod_ParticleSystemManager.m_aParticles[i];
		CParticle *particle = psystem->m_pParticles;
		CParticle *prevParticle = nil;
		bool bRemoveParticle;
		
		if ( particle == nil )
			continue;
				
		for ( ; particle != nil; _Next(&particle, &prevParticle, psystem, bRemoveParticle) )
		{
			CVector vecWind = V3(0.0f, 0.0f, 0.0f);
			
			bRemoveParticle = false;

			CVector vecMoveStep = VScale(particle->m_vecVelocity, (*Timer_GetTimeStep()));
			CVector vecPos = particle->m_vecPosition;
			
			if ( numWaterDropOnScreen == 0 )
				clearWaterDrop = false;
			
			if ( psystem->m_Type == PARTICLE_WATERDROP )
			{
				if ( Game_IsInInterior() || clearWaterDrop == true )
				{
					bRemoveParticle = true;
					continue;
				}
				
				static uint8 nWaterDropCount;
				
				// Delegate to the C implementation
				if ( Particle_WaterDropStep(&nWaterDropCount, (VectorMath3*)&vecMoveStep, Camera_GetCameraAverageSpeed(), vecPos.z) )
					particle->m_nTimeWhenWillBeDestroyed += 1250;
			}
			
			if ( psystem->m_Type == PARTICLE_HEATHAZE || psystem->m_Type == PARTICLE_HEATHAZE_IN_DIST )
			{
				// Delegate to the C implementation
				int32 nSinCosIndex = Particle_SinCosIndex(particle->m_nRotation, SIN_COS_TABLE_SIZE);
				vecMoveStep.x = TabSin(nSinCosIndex);
				vecMoveStep.y = TabSin(nSinCosIndex);
				
				if ( psystem->m_Type == PARTICLE_HEATHAZE_IN_DIST )
					particle->m_nRotation = (int16)((float)particle->m_nRotation + 0.75f);
				else
					particle->m_nRotation = (int16)((float)particle->m_nRotation + 1.0f);
			}
			
			if ( psystem->m_Type == PARTICLE_BEASTIE )
			{
				// Delegate to the C implementation
				int32 nSinCosIndex = Particle_SinCosIndex(particle->m_nRotation, SIN_COS_TABLE_SIZE);
				particle->m_vecVelocity.x = 0.50f * TabCos(nSinCosIndex);
				particle->m_vecVelocity.y = TabCos(nSinCosIndex);
				particle->m_vecVelocity.z = 0.25f * TabSin(nSinCosIndex);
				
				CVector camPos; // rouz edit (Claude)
				Camera_GetPosition(&camPos); // rouz edit (Claude)
				if ( VMag(particle->m_vecVelocity) > 2.0f
						|| vecPos.z > 40.0f
						|| VMag(VSub(camPos, vecPos)) < 60.0f
					)
				{
					bRemoveParticle = true;
					continue;
				}
			}
			
			vecPos = VAdd(vecPos, vecMoveStep);
			
			if ( psystem->m_Type == PARTICLE_FIREBALL )
			{
				  CVector zero = V3(0.0f, 0.0f, 0.0f); // rouz edit (Claude)
				  Particle_AddParticle(PARTICLE_HEATHAZE, &particle->m_vecPosition, &zero,
					nil, particle->m_fSize * 5.0f, 0, 0, 0, 0);
			}
			
			if ( psystem->m_Type == PARTICLE_GUNSMOKE2 )
			{
				if ( (*Timer_GetFrameCounter()) & 10 )
				{
#ifdef FIX_BUGS
					if ( FindPlayerPed() && PlayerWeaponType() == WEAPONTYPE_MINIGUN )
#else
					if ( PlayerWeaponType() == WEAPONTYPE_MINIGUN )
#endif
					{
						CVector zero = V3(0.0f, 0.0f, 0.0f); // rouz edit (Claude)
						Particle_AddParticle(PARTICLE_HEATHAZE, &particle->m_vecPosition, &zero, nil, 0.0f, 0, 0, 0, 0);
					}
				}
			}
			
			if ( Weather_Wind > 0.0f )
			{
				if ( VMag(vecMoveStep) != 0.0f )
				{
					vecWind.x = General_GetRandomNumberInRangeFloat(0.75f, 1.25f) * -Weather_Wind;
					vecWind.y = General_GetRandomNumberInRangeFloat(0.75f, 1.25f) * -Weather_Wind;
					vecWind = VScale(vecWind, PARTICLE_WIND_TEST_SCALE * psystem->m_fWindFactor * (*Timer_GetTimeStep()));
					particle->m_vecVelocity = VAdd(particle->m_vecVelocity, vecWind);
				}
			}
			
			if ( psystem->m_Type == PARTICLE_RAINDROP
				|| psystem->m_Type == PARTICLE_RAINDROP_SMALL
				|| psystem->m_Type == PARTICLE_RAIN_SPLASH
				|| psystem->m_Type == PARTICLE_RAIN_SPLASH_BIGGROW
				|| psystem->m_Type == PARTICLE_CAR_SPLASH
				|| psystem->m_Type == PARTICLE_BOAT_SPLASH
				|| psystem->m_Type == PARTICLE_RAINDROP_2D )
			{
				int32 nMaxDrops = (int32)(6.0f * Camera_GetCameraAverageSpeed() + 1.0f);
				float fDistToCam = 0.0f;
				
				if ( psystem->m_Type == PARTICLE_BOAT_SPLASH || psystem->m_Type == PARTICLE_CAR_SPLASH )
				{
					if ( vecPos.z + particle->m_fSize < 5.0f )
					{
						bRemoveParticle = true;
						continue;
					}
					
					switch ( Camera_GetLookDirection() )
					{
						case LOOKING_LEFT:
						case LOOKING_RIGHT:
						case LOOKING_FORWARD:
							nMaxDrops /= 2;
							break;
						
						default:
							nMaxDrops = 0;
							break;
					}
					
					CVector camPos; // rouz edit (Claude)
					Camera_GetPosition(&camPos); // rouz edit (Claude)
					fDistToCam = VMag(VSub(camPos, vecPos));
				}

				if ( numWaterDropOnScreen < nMaxDrops && numWaterDropOnScreen < 63
					&& fDistToCam < 10.0f
					&& clearWaterDrop == false
					&& !Game_IsInInterior() )
				{
					CVector vecWaterdropTarget;
					vecWaterdropTarget.x = General_GetRandomNumberInRangeFloat(-0.25f, 0.25f);
					vecWaterdropTarget.y = General_GetRandomNumberInRangeFloat(0.1f, 0.75f);
					vecWaterdropTarget.z = -0.01f;
					
					CVector vecWaterdropPos;
					
					if ( Camera_GetCameraAverageSpeed() < 0.35f )
						vecWaterdropPos.x = (float)General_GetRandomNumberInRangeInt(50, (int32)(SCREEN_WIDTH) - 50);
					else
						vecWaterdropPos.x = (float)General_GetRandomNumberInRangeInt(200, (int32)(SCREEN_WIDTH) - 200);
					
					if ( psystem->m_Type == PARTICLE_BOAT_SPLASH || psystem->m_Type == PARTICLE_CAR_SPLASH )
						vecWaterdropPos.y = (float)General_GetRandomNumberInRangeFloat(SCREEN_HEIGHT / 2, SCREEN_HEIGHT);
					else
					{
						if ( Camera_GetCameraAverageSpeed() < 0.35f )
							vecWaterdropPos.y  = (float)General_GetRandomNumberInRangeInt(0, (int32)(SCREEN_HEIGHT));
						else
							vecWaterdropPos.y  = (float)General_GetRandomNumberInRangeInt(150, (int32)(SCREEN_HEIGHT) - 200);
					}
					
					vecWaterdropPos.z = 2.0f;

					if ( Particle_AddParticle(PARTICLE_WATERDROP,
										&vecWaterdropPos,
										&vecWaterdropTarget,
										nil,
										General_GetRandomNumberInRangeFloat(0.1f, 0.15f),
										0,
										0,
										General_GetRandomNumber() & 1,
										0) != nil )
					{
						numWaterDropOnScreen++;
					}
				}
			}
			
			if (  (*Timer_GetTimeInMilliseconds()) > particle->m_nTimeWhenWillBeDestroyed || particle->m_nAlpha == 0 )
			{
				bRemoveParticle = true;
				continue;
			}

			// Delegate to the C implementation
			{
				const uint8_t renderColor[4] = { psystem->m_RenderColouring.red, psystem->m_RenderColouring.green, psystem->m_RenderColouring.blue, psystem->m_RenderColouring.alpha };
				const uint8_t destColor[4] = { psystem->m_FadeDestinationColor.red, psystem->m_FadeDestinationColor.green, psystem->m_FadeDestinationColor.blue, psystem->m_FadeDestinationColor.alpha };
				uint8_t color4[4] = { particle->m_Color.red, particle->m_Color.green, particle->m_Color.blue, particle->m_Color.alpha };
				Particle_UpdateColor((*Timer_GetTimeInMilliseconds()), particle->m_nTimeWhenColorWillBeChanged, psystem->m_ColorFadeTime, renderColor, destColor, color4);
				particle->m_Color.red = color4[0];
				particle->m_Color.green = color4[1];
				particle->m_Color.blue = color4[2];
				particle->m_Color.alpha = color4[3];
			}
			
			if ( psystem->Flags & CLIPOUT2D )
			{
				if ( particle->m_vecPosition.x < -10.0f || particle->m_vecPosition.x > SCREEN_WIDTH + 10.0f
					|| particle->m_vecPosition.y < -10.0f || particle->m_vecPosition.y > SCREEN_HEIGHT + 10.0f )
				{
					bRemoveParticle = true;
					continue;
				}
			}
			
			if ( !(psystem->Flags & SCREEN_TRAIL) )
			{
				float size;
				bool dropVelZ;
				
				// Delegate to the C implementation
				bool keepParticle = Particle_NextSize(particle->m_fSize, particle->m_fExpansionRate, VMag(vecWind), VMag(vecMoveStep),
					psystem->m_Type == PARTICLE_EXHAUST_FUMES || psystem->m_Type == PARTICLE_ENGINE_STEAM,
					psystem->m_Type == PARTICLE_BOAT_SPLASH || psystem->m_Type == PARTICLE_CAR_SPLASH,
					psystem->m_Type == PARTICLE_WATERDROP, vecMoveStep.x, vecMoveStep.z, &size, &dropVelZ);
				if ( dropVelZ )
					particle->m_vecVelocity.z -= 0.15f;
				
				if ( !keepParticle )
				{
					bRemoveParticle = true;
					continue;
				}
				
				particle->m_fSize = size;
			}
			
			switch ( psystem->m_nFrictionDecceleration )
			{
				case 50:
					particle->m_vecVelocity = VScale(particle->m_vecVelocity, fFricDeccel50);
					break;
		
				case 80:
					particle->m_vecVelocity = VScale(particle->m_vecVelocity, fFricDeccel80);
					break;
		
				case 90:
					particle->m_vecVelocity = VScale(particle->m_vecVelocity, fFricDeccel90);
					break;
		
				case 95:
					particle->m_vecVelocity = VScale(particle->m_vecVelocity, fFricDeccel95);
					break;
		
				case 96:
					particle->m_vecVelocity = VScale(particle->m_vecVelocity, fFricDeccel96);
					break;
		
				case 99:
					particle->m_vecVelocity = VScale(particle->m_vecVelocity, fFricDeccel99);
					break;				
			}
			
			if ( psystem->m_fGravitationalAcceleration > 0.0f )
			{
				if ( -50.0f * psystem->m_fGravitationalAcceleration < particle->m_vecVelocity.z )
					particle->m_vecVelocity.z -= psystem->m_fGravitationalAcceleration * (*Timer_GetTimeStep());

				if ( psystem->Flags & ZCHECK_FIRST )
				{
					if ( particle->m_vecPosition.z < particle->m_fZGround )
					{
						switch ( psystem->m_Type )
						{
							case PARTICLE_RAINDROP:
							case PARTICLE_RAINDROP_SMALL:
								{
									bRemoveParticle = true;
									CVector splashPos = V3(particle->m_vecPosition.x, particle->m_vecPosition.y, 0.05f + particle->m_fZGround); // rouz edit (Claude)
									CVector zero = V3(0.0f, 0.0f, 0.0f); // rouz edit (Claude)
									
									if ( General_GetRandomNumber() & 1 )
									{
										Particle_AddParticle(PARTICLE_RAIN_SPLASH, &splashPos, &zero, nil, 0.0f, 0, 0, 0, 0);
									}
									else
									{
										Particle_AddParticle(PARTICLE_RAIN_SPLASHUP, &splashPos, &zero, nil, 0.0f, 0, 0, 0, 0);
									}
									
									continue;
								}
								break;

							case PARTICLE_WHEEL_WATER:
								{
									bRemoveParticle = true;
									CVector splashPos = V3(particle->m_vecPosition.x, particle->m_vecPosition.y, 0.05f + particle->m_fZGround); // rouz edit (Claude)
									CVector zero = V3(0.0f, 0.0f, 0.0f); // rouz edit (Claude)
									
									int32 randVal = General_GetRandomNumber();
									
									if ( randVal & 1 )
									{
										if ( (randVal % 5) == 0 )
										{
											Particle_AddParticle(PARTICLE_RAIN_SPLASH, &splashPos, &zero, nil, 0.0f, 0, 0, 0, 0);
										}
										else
										{
											Particle_AddParticle(PARTICLE_RAIN_SPLASHUP, &splashPos, &zero, nil, 0.0f, 0, 0, 0, 0);
										}
										
									}
									continue;
								}
								break;

							case PARTICLE_BLOOD:
							case PARTICLE_BLOOD_SMALL:
								{
									bRemoveParticle = true;
									
									CVector vecPosn = particle->m_vecPosition;
									vecPosn.z += 1.0f;
									
									Randomizer++;
									int32 randVal = (int32)(Randomizer & 7);
									
									if ( randVal == 5 )
									{
										Shadows_AddPermanentShadow(SHADOWTYPE_DARK, gpBloodPoolTex, &vecPosn,
												0.1f, 0.0f, 0.0f, -0.1f,
												255,
												255, 0, 0,
												4.0f, (General_GetRandomNumber() & 4095) + 2000, 1.0f);
									}
									else if ( randVal == 2 )
									{
										Shadows_AddPermanentShadow(SHADOWTYPE_DARK, gpBloodPoolTex, &vecPosn,
												0.2f, 0.0f, 0.0f, -0.2f,
												255,
												255, 0, 0,
												4.0f, (General_GetRandomNumber() & 4095) + 8000, 1.0f);
									}
									continue;
								}
								break;
							default: break;
						}
					}
				}
				else if ( psystem->Flags & ZCHECK_STEP )
				{
					CColPoint point;
					CEntity *entity;

					if ( World_ProcessVerticalLineP(&particle->m_vecPosition, vecPos.z, &point, &entity, 
														true, true, false, false, true, false, nil) )
					{
						if ( vecPos.z <= point.point.z )
						{
							vecPos.z = point.point.z;
							if ( psystem->m_Type == PARTICLE_DEBRIS2 )
							{
								particle->m_vecVelocity.x *= 0.8f;
								particle->m_vecVelocity.y *= 0.8f;
								particle->m_vecVelocity.z *= -0.4f;
								if ( particle->m_vecVelocity.z < 0.005f )
									particle->m_vecVelocity.z = 0.0f;
							}
						}
					}
				}
				else if ( psystem->Flags & ZCHECK_BUMP )
				{
					if ( particle->m_vecPosition.z < particle->m_fZGround )
					{
						switch ( psystem->m_Type )
						{
							case PARTICLE_GUNSHELL_FIRST:
							case PARTICLE_GUNSHELL:
								{
									bRemoveParticle = true;

									//+ rouz edit (Claude)
									CVector bumpPos = V3(particle->m_vecPosition.x, particle->m_vecPosition.y, 0.05f + particle->m_fZGround);
									CVector bumpDir;
									bumpDir.x = General_GetRandomNumberInRangeFloat(-0.02f, 0.02f);
									bumpDir.y = General_GetRandomNumberInRangeFloat(-0.02f, 0.02f);
									bumpDir.z = General_GetRandomNumberInRangeFloat(0.05f, 0.1f);
									//- rouz edit (Claude)
									Particle_AddParticleColour(PARTICLE_GUNSHELL_BUMP1,
												&bumpPos,
												&bumpDir,
												nil,
												particle->m_fSize, &color, particle->m_nRotationStep, 0, 0, 0);
									
									{
										// Evaluate the game position once before passing its components to C
										const CVector scriptPosition = particle->m_vecPosition;
										PlayOneShotScriptObject(SCRIPT_SOUND_GUNSHELL_DROP, scriptPosition.x, scriptPosition.y, scriptPosition.z);
									}
								}
								break;
							
							case PARTICLE_GUNSHELL_BUMP1:
								{
									bRemoveParticle = true;
									
									//+ rouz edit (Claude)
									CVector bumpPos = V3(particle->m_vecPosition.x, particle->m_vecPosition.y, 0.05f + particle->m_fZGround);
									CVector bumpDir = V3(0.0f, 0.0f, General_GetRandomNumberInRangeFloat(0.03f, 0.06f));
									//- rouz edit (Claude)
									Particle_AddParticleColour(PARTICLE_GUNSHELL_BUMP2,
												&bumpPos,
												&bumpDir,
												nil,
												particle->m_fSize, &color, 0, 0, 0, 0);
									
									{
										// Evaluate the game position once before passing its components to C
										const CVector scriptPosition = particle->m_vecPosition;
										PlayOneShotScriptObject(SCRIPT_SOUND_GUNSHELL_DROP_SOFT, scriptPosition.x, scriptPosition.y, scriptPosition.z);
									}
								}
								break;
								
							case PARTICLE_GUNSHELL_BUMP2:
								{
									bRemoveParticle = true;
									continue;
								}
								break;
							default: break;
						}
					}
				}
			}
			else
			{
				if ( psystem->m_fGravitationalAcceleration < 0.0f )
				{
					if ( -5.0f * psystem->m_fGravitationalAcceleration > particle->m_vecVelocity.z )
						particle->m_vecVelocity.z -= psystem->m_fGravitationalAcceleration * (*Timer_GetTimeStep());
				}
				else
				{
					if ( psystem->Flags & ZCHECK_STEP )
					{
						CColPoint point;
						CEntity *entity;
			
						if ( World_ProcessVerticalLineP(&particle->m_vecPosition, vecPos.z, &point, &entity,
														true, false, false, false, true, false, nil) )
						{
							if ( vecPos.z <= point.point.z )
							{
								vecPos.z = point.point.z;
								if ( psystem->m_Type == PARTICLE_HELI_ATTACK )
								{
									bRemoveParticle = true;
									CVector steamDir = V3(0.0f, 0.0f, 0.05f); // rouz edit (Claude)
									Particle_AddParticle(PARTICLE_STEAM, &vecPos, &steamDir, nil, 0.2f, 0, 0, 0, 0);
									continue;
								}
							}
						}
					}
				}
			}

			// Delegate the timer driven changes to the C implementation
			if ( particle->m_nFadeToBlackTimer != 0 )
				particle->m_nColorIntensity = Particle_FadeToBlack(particle->m_nColorIntensity, particle->m_nFadeToBlackTimer);
			
			if ( particle->m_nFadeAlphaTimer != 0 )
			{
				if ( !Particle_FadeAlpha(&particle->m_nAlpha, particle->m_nFadeAlphaTimer) )
				{
					bRemoveParticle = true;
					continue;
				}
			}
			
			if ( psystem->m_nZRotationAngleChangeAmount != 0 )
				Particle_StepZRotation(&particle->m_nZRotationTimer, psystem->m_nZRotationChangeTime, &particle->m_nCurrentZRotation, psystem->m_nZRotationAngleChangeAmount);
			
			if ( psystem->m_fZRadiusChangeAmount != 0.0f )
				Particle_StepZRadius(&particle->m_nZRadiusTimer, psystem->m_nZRadiusChangeTime, &particle->m_fCurrentZRadius, psystem->m_fZRadiusChangeAmount);
			
			if ( psystem->m_nAnimationSpeed != 0 )
				Particle_StepAnimation(&particle->m_nAnimationSpeedTimer, psystem->m_nAnimationSpeed, &particle->m_nCurrentFrame, psystem->m_nStartAnimationFrame, psystem->m_nFinalAnimationFrame, (psystem->Flags & CYCLE_ANIM) != 0);
			
			if ( particle->m_nRotationStep != 0 )
#ifdef FIX_BUGS
				particle->m_nRotation = General_LimitAngle(particle->m_nRotation + particle->m_nRotationStep);
#else
				particle->m_nRotation += particle->m_nRotationStep;
#endif
			
			if ( particle->m_fCurrentZRadius != 0.0f )
			{
				int32 nSinCosIndex = particle->m_nCurrentZRotation % SIN_COS_TABLE_SIZE;
				
				float fX = (TabCos(nSinCosIndex) - TabSin(nSinCosIndex)) * particle->m_fCurrentZRadius;
				
				float fY = (TabSin(nSinCosIndex) + TabCos(nSinCosIndex)) * particle->m_fCurrentZRadius;

				vecPos = VSub(vecPos, particle->m_vecParticleMovementOffset);

				vecPos = VAdd(vecPos, V3(fX, fY, 0.0f));
				
				particle->m_vecParticleMovementOffset = V3(fX, fY, 0.0f);
			}
			
			particle->m_vecPosition = vecPos;
		}
	}
}

void Particle_Render(void)
{
	PUSH_RENDERGROUP("CParticle::Render");

	RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void *)rwTEXTUREADDRESSWRAP);
	RwRenderStateSet(rwRENDERSTATETEXTUREPERSPECTIVE, (void *)TRUE);
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
	
	// Use the complete C sprite operation with the original argument values
	Sprite_InitSpriteBuffer2D();
	
	uint32 flags = DRAW_OPAQUE;
	
	RwRaster *prevFrame = nil;
	
	for ( int32 i = 0; i < MAX_PARTICLES; i++ )
	{
		tParticleSystemData *psystem = &mod_ParticleSystemManager.m_aParticles[i];
		bool particleBanned = false;
		CParticle *particle = psystem->m_pParticles;
		
		RwRaster **frames = psystem->m_ppRaster;
		tParticleType type = psystem->m_Type;

		if ( type == PARTICLE_ENGINE_SMOKE
			|| type == PARTICLE_ENGINE_SMOKE2
			|| type == PARTICLE_ENGINE_STEAM
			|| type == PARTICLE_CARFLAME_SMOKE
			|| type == PARTICLE_RUBBER_SMOKE
			|| type == PARTICLE_BURNINGRUBBER_SMOKE
			|| type == PARTICLE_EXHAUST_FUMES
			|| type == PARTICLE_CARCOLLISION_DUST )
		{
			particleBanned = true;
		}

		if ( particle )
		{
			if ( (flags & DRAW_OPAQUE) != (psystem->Flags & DRAW_OPAQUE)
				|| (flags & DRAW_DARK) != (psystem->Flags & DRAW_DARK) )
			{
				// Use the complete C sprite operation with the original argument values
				Sprite_FlushSpriteBuffer();
				
				if ( psystem->Flags & DRAW_OPAQUE )
				{
					RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
					RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
				}
				else
				{
					if ( psystem->Flags & DRAW_DARK )
						RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
					else
						RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDONE);
	
					RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDONE);
				}

				flags = psystem->Flags;
			}
			
			if ( frames != nil )
			{
				RwRaster *curFrame = *frames;
				if ( curFrame != prevFrame )
				{
					// Use the complete C sprite operation with the original argument values
					Sprite_FlushSpriteBuffer();
					RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void *)curFrame);
					prevFrame = curFrame;
				}
			}
		}
		
		while ( particle != nil )
		{
			bool canDraw = true;

			if ( particle->m_nAlpha == 0 )
				canDraw = false;
			
			if ( canDraw && psystem->m_nFinalAnimationFrame != 0 && frames != nil )
			{
				RwRaster *curFrame = frames[particle->m_nCurrentFrame];
				if ( prevFrame != curFrame )
				{
					// Use the complete C sprite operation with the original argument values
					Sprite_FlushSpriteBuffer();
					RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void *)curFrame);
					prevFrame = curFrame;
				}
			}
			
			if ( canDraw && psystem->Flags & DRAWTOP2D )
			{
				float screenZ;
#ifdef FIX_BUGS
				bool zIsZero = true;
				if ( particle->m_vecPosition.z != 0.0f ) {
#endif
				// Delegate to the C implementation
				screenZ = Particle_ScreenZ(particle->m_vecPosition.z, Draw_GetNearClipZ(), Draw_GetFarClipZ(), Sprite_GetNearScreenZ(), Sprite_GetFarScreenZ());
#ifdef FIX_BUGS
				zIsZero = false;
				}
#endif
				
				float stretchTexW;
				float stretchTexH;
					
				if ( i == PARTICLE_RAINDROP || i == PARTICLE_RAINDROP_SMALL || i == PARTICLE_RAINDROP_2D )
				{
					stretchTexW = General_GetRandomNumberInRangeFloat(0.1f, 1.0f) * psystem->m_vecTextureStretch.x * (float)particle->m_nCurrentFrame + 63.0f;
					stretchTexH = General_GetRandomNumberInRangeFloat(0.1f, 1.0f) * psystem->m_vecTextureStretch.y * (float)particle->m_nCurrentFrame + 63.0f;
				}
				else
				{
					stretchTexW = General_GetRandomNumberInRangeFloat(0.1f, 1.0f) * psystem->m_vecTextureStretch.x + 63.0f;
					stretchTexH = General_GetRandomNumberInRangeFloat(0.1f, 1.0f) * psystem->m_vecTextureStretch.y + 63.0f;
				}

#ifdef FIX_BUGS
				if (!zIsZero) {
#endif
				
				if ( i == PARTICLE_WATERDROP )
				{
					int32 timeLeft = (particle->m_nTimeWhenWillBeDestroyed - (*Timer_GetTimeInMilliseconds())) / particle->m_nTimeWhenWillBeDestroyed;
					
					stretchTexH += (1.0f - (float)timeLeft ) * psystem->m_vecTextureStretch.y;
					
					RwRect rect;
					
					rect.x = (int32)(particle->m_vecPosition.x - SCREEN_STRETCH_X(particle->m_fSize * stretchTexW));
					rect.y = (int32)(particle->m_vecPosition.y - SCREEN_STRETCH_Y(particle->m_fSize * stretchTexH));
					rect.w = (int32)(particle->m_vecPosition.x + SCREEN_STRETCH_X(particle->m_fSize * stretchTexW));
					rect.h = (int32)(particle->m_vecPosition.y + SCREEN_STRETCH_Y(particle->m_fSize * stretchTexH));
					
					FxType fxtype;

					if ( particle->m_nCurrentFrame != 0 )
						fxtype = FXTYPE_WATER2;
					else
						fxtype = FXTYPE_WATER1;
		
					// Use the complete C motion-blur owner and its live shared state
					MBlur_AddRenderFx(Scene.camera,MBlur_NativeRect(&rect),screenZ,fxtype);
					
					canDraw = false;
				}
				
				if ( i == PARTICLE_BLOODDROP )
				{
					int32 timeLeft = (particle->m_nTimeWhenWillBeDestroyed - (*Timer_GetTimeInMilliseconds())) / particle->m_nTimeWhenWillBeDestroyed;
					
					stretchTexH += (1.0f + (float)timeLeft) * psystem->m_vecTextureStretch.y;
					stretchTexW += (1.0f - (float)timeLeft) * psystem->m_vecTextureStretch.x;

					RwRect rect;

					rect.x = (int32)(particle->m_vecPosition.x - SCREEN_STRETCH_X(particle->m_fSize * stretchTexW));
					rect.y = (int32)(particle->m_vecPosition.y - SCREEN_STRETCH_Y(particle->m_fSize * stretchTexH));
					rect.w = (int32)(particle->m_vecPosition.x + SCREEN_STRETCH_X(particle->m_fSize * stretchTexW));
					rect.h = (int32)(particle->m_vecPosition.y + SCREEN_STRETCH_Y(particle->m_fSize * stretchTexH));
					
					FxType fxtype;
					
					if ( particle->m_nCurrentFrame )
						fxtype = FXTYPE_BLOOD2;
					else
						fxtype = FXTYPE_BLOOD1;
					
					// Use the complete C motion-blur owner and its live shared state
					MBlur_AddRenderFx(Scene.camera,MBlur_NativeRect(&rect),screenZ,fxtype);
					
					canDraw = false;
				}
				
				if ( i == PARTICLE_HEATHAZE_IN_DIST )
				{
					RwRect rect;
					
					rect.x = (int32)(particle->m_vecPosition.x - SCREEN_STRETCH_X(particle->m_fSize * stretchTexW));
					rect.y = (int32)(particle->m_vecPosition.y - SCREEN_STRETCH_Y(particle->m_fSize * stretchTexH * 0.15f));
					rect.w = (int32)(particle->m_vecPosition.x + SCREEN_STRETCH_X(particle->m_fSize * stretchTexW));
					rect.h = (int32)(particle->m_vecPosition.y + SCREEN_STRETCH_Y(particle->m_fSize * stretchTexH * 0.15f));
					
					// Use the complete C motion-blur owner and its live shared state
					MBlur_AddRenderFx(Scene.camera,MBlur_NativeRect(&rect),screenZ,FXTYPE_HEATHAZE);
					
					canDraw = false;
				}
				
				if ( i == PARTICLE_HEATHAZE )
				{
					RwRect rect;
					
					switch ( Camera_GetLookDirection() )
					{
						case LOOKING_LEFT:
							rect.x = (int32)(particle->m_vecPosition.x - SCREEN_STRETCH_X(particle->m_fSize * psystem->m_vecTextureStretch.x * 2.0f));
							rect.y = (int32)(particle->m_vecPosition.y - SCREEN_STRETCH_Y(particle->m_fSize * psystem->m_vecTextureStretch.y));
							rect.w = (int32)(particle->m_vecPosition.x - SCREEN_STRETCH_X(particle->m_fSize * psystem->m_vecTextureStretch.x));
							rect.h = (int32)(particle->m_vecPosition.y + SCREEN_STRETCH_Y(particle->m_fSize * psystem->m_vecTextureStretch.y));
					
							break;

						case LOOKING_RIGHT:
							rect.x = (int32)(particle->m_vecPosition.x + SCREEN_STRETCH_X(particle->m_fSize * psystem->m_vecTextureStretch.x));
							rect.y = (int32)(particle->m_vecPosition.y - SCREEN_STRETCH_Y(particle->m_fSize * psystem->m_vecTextureStretch.y));
							rect.w = (int32)(particle->m_vecPosition.x + SCREEN_STRETCH_X(particle->m_fSize * psystem->m_vecTextureStretch.x * 4.0f));
							rect.h = (int32)(particle->m_vecPosition.y + SCREEN_STRETCH_Y(particle->m_fSize * psystem->m_vecTextureStretch.y));
					
							break;

						default:
							rect.x = (int32)(particle->m_vecPosition.x - SCREEN_STRETCH_X(particle->m_fSize * psystem->m_vecTextureStretch.x));
							rect.y = (int32)(particle->m_vecPosition.y - SCREEN_STRETCH_Y(particle->m_fSize * psystem->m_vecTextureStretch.y));
							rect.w = (int32)(particle->m_vecPosition.x + SCREEN_STRETCH_X(particle->m_fSize * psystem->m_vecTextureStretch.x));
							rect.h = (int32)(particle->m_vecPosition.y + SCREEN_STRETCH_Y(particle->m_fSize * psystem->m_vecTextureStretch.y));
					
							break;
					}
														 
					// Use the complete C motion-blur owner and its live shared state
					MBlur_AddRenderFx(Scene.camera,MBlur_NativeRect(&rect),screenZ,FXTYPE_HEATHAZE);
					
					canDraw = false;
				}
#ifdef FIX_BUGS
				}
				if ( !(zIsZero && (i == PARTICLE_WATERDROP || i == PARTICLE_BLOODDROP || i == PARTICLE_HEATHAZE_IN_DIST || i == PARTICLE_HEATHAZE) ) )
#endif				
				if ( canDraw )
				{
					if ( particle->m_nRotation != 0 )
					{
						ParticleRender2DRotate(
								particle->m_vecPosition.x,
								particle->m_vecPosition.y,
								particle->m_fSize * stretchTexW,
								particle->m_fSize * stretchTexH,
								&particle->m_Color,
								particle->m_nColorIntensity,
								DEGTORAD((float)particle->m_nRotation),
								particle->m_nAlpha);
					}
					else
					{
						ParticleRender2D(
								particle->m_vecPosition.x,
								particle->m_vecPosition.y,
								particle->m_fSize * stretchTexW,
								particle->m_fSize * stretchTexH,
								&particle->m_Color,
								particle->m_nColorIntensity,
								particle->m_nAlpha);
					}
				}
				
				canDraw = false;
			}
			
			if ( canDraw )
			{
				CVector coors;
				float w;
				float h;

				if ( ParticleCalcScreenCoors(&particle->m_vecPosition, &coors, &w, &h, true) )
				{
					
					if ( i == PARTICLE_ENGINE_STEAM
						|| i == PARTICLE_ENGINE_SMOKE
						|| i == PARTICLE_ENGINE_SMOKE2
						|| i == PARTICLE_CARFLAME_SMOKE
						|| i == PARTICLE_CARCOLLISION_DUST
						|| i == PARTICLE_EXHAUST_FUMES
						|| i == PARTICLE_RUBBER_SMOKE
						|| i == PARTICLE_BURNINGRUBBER_SMOKE )
					{
						switch ( Camera_GetLookDirection() )
						{
							case LOOKING_LEFT:
							case LOOKING_RIGHT:
								w += General_GetRandomNumberInRangeFloat(1.0f, 7.5f) * psystem->m_vecTextureStretch.x;
								h += General_GetRandomNumberInRangeFloat(0.1f, 1.0f) * psystem->m_vecTextureStretch.y;
								break;

							default:
								w += General_GetRandomNumberInRangeFloat(0.1f, 1.0f) * psystem->m_vecTextureStretch.x;
								h += General_GetRandomNumberInRangeFloat(0.1f, 1.0f) * psystem->m_vecTextureStretch.y;
								break;
						}
					}
					else if ( i == PARTICLE_WATER_HYDRANT )
					{
						int32 timeLeft = (particle->m_nTimeWhenWillBeDestroyed - (*Timer_GetTimeInMilliseconds())) / particle->m_nTimeWhenWillBeDestroyed;
					
						w += (1.0f - (float)timeLeft) * psystem->m_vecTextureStretch.x;
						h += (1.0f - (float)timeLeft) * psystem->m_vecTextureStretch.y;
					}
					else if ( i == PARTICLE_FLYERS )
					{
						// Delegate the stretched size to the C implementation
						w = Particle_StretchedSize(w, psystem->m_vecTextureStretch.x);
						h = Particle_StretchedSize(h, psystem->m_vecTextureStretch.y);
					}
					else
					{
						w += General_GetRandomNumberInRangeFloat(0.1f, 1.0f) * psystem->m_vecTextureStretch.x;
						h += General_GetRandomNumberInRangeFloat(0.1f, 1.0f) * psystem->m_vecTextureStretch.y;
					}
					
					if ( i == PARTICLE_WATER_HYDRANT
							|| (!particleBanned || SCREEN_WIDTH * fParticleScaleLimit >= w)
							&& SCREEN_HEIGHT * fParticleScaleLimit >= h )
					{
						if ( i == PARTICLE_WATER_HYDRANT )
						{
							RwRect rect;
							
							if ( w > 0.0f )
							{
								rect.x = (int32)(coors.x - SCREEN_STRETCH_X(particle->m_fSize * w));
								rect.w = (int32)(coors.x + SCREEN_STRETCH_X(particle->m_fSize * w));
							}
							else
							{
								rect.w = (int32)(coors.x - SCREEN_STRETCH_X(particle->m_fSize * w));
								rect.x = (int32)(coors.x + SCREEN_STRETCH_X(particle->m_fSize * w));
							}
							
							if ( h > 0.0f )
							{
								rect.y = (int32)(coors.y - SCREEN_STRETCH_Y(particle->m_fSize * h));
								rect.h = (int32)(coors.y + SCREEN_STRETCH_Y(particle->m_fSize * h));
							}
							else
							{
								rect.h = (int32)(coors.y - SCREEN_STRETCH_Y(particle->m_fSize * h));
								rect.y = (int32)(coors.y + SCREEN_STRETCH_Y(particle->m_fSize * h));
							}
							
							float screenZ = (coors.z - Draw_GetNearClipZ())
								// Use the complete C sprite operation with the original argument values
								* (Sprite_GetFarScreenZ() - Sprite_GetNearScreenZ()) * Draw_GetFarClipZ()
								// Use the complete C sprite operation with the original argument values
								/ ( (Draw_GetFarClipZ() - Draw_GetNearClipZ()) * coors.z ) + Sprite_GetNearScreenZ();

							// Use the complete C motion-blur owner and its live shared state
							MBlur_AddRenderFx(Scene.camera,MBlur_NativeRect(&rect),screenZ,FXTYPE_SPLASH1);
						}
						else
						{
							if ( particle->m_nRotation != 0 && i != PARTICLE_BEASTIE )
							{					
								// Use the complete C sprite operation with the original argument values
								Sprite_RenderBufferedOneXLUSprite_Rotate_Dimension(coors.x, coors.y, coors.z,
										particle->m_fSize * w, particle->m_fSize * h,
										particle->m_Color.red,
										particle->m_Color.green,
										particle->m_Color.blue,
										particle->m_nColorIntensity,
										1.0f / coors.z,
										DEGTORAD((float)particle->m_nRotation),
										particle->m_nAlpha);
							}
							else if ( psystem->Flags & SCREEN_TRAIL )
							{
								float fRotation;
								float fTrailLength;
								
								if ( particle->m_fZGround == 0.0f )
								{
									fTrailLength = 0.0f;
									fRotation = 0.0f;
								}
								else
								{
									CVector2D vecDist;
									vecDist.x = coors.x - particle->m_fZGround;
									vecDist.y = coors.y - particle->m_fExpansionRate;
	
									// Delegate the length and rotation of the trail to the C implementation
									float fDist;
									Particle_TrailRotation(vecDist.x, vecDist.y, &fDist, &fRotation);

									fTrailLength = fDist;
									
									float fSpeed = VMag(particle->m_vecVelocity);
									
									float fNewTrailLength = fSpeed * (*Timer_GetTimeStep()) * w * 2.0f;
									
									if ( fDist > fNewTrailLength )
										fTrailLength = fNewTrailLength;
								}
								
								// Use the complete C sprite operation with the original argument values
								Sprite_RenderBufferedOneXLUSprite_Rotate_Dimension(coors.x, coors.y, coors.z,
										particle->m_fSize * w,
										particle->m_fSize * h + fTrailLength * psystem->m_fTrailLengthMultiplier,
										particle->m_Color.red,
										particle->m_Color.green,
										particle->m_Color.blue,
										particle->m_nColorIntensity,
										1.0f / coors.z,
										fRotation,
										particle->m_nAlpha);
				
								particle->m_fZGround = coors.x;				// WTF ?
								particle->m_fExpansionRate =  coors.y;		// WTF ?
							}
							else if ( psystem->Flags & SPEED_TRAIL )
							{
								CVector vecPrevPos = VSub(particle->m_vecPosition, particle->m_vecVelocity);
								float fRotation;
								float fTrailLength;
								CVector vecScreenPosition;
								
								if ( ParticleCalcScreenCoors(&vecPrevPos, &vecScreenPosition, &fTrailLength, &fRotation, true) )
								{
									CVector2D vecDist;
									vecDist.x = coors.x - vecScreenPosition.x;
									vecDist.y = coors.y - vecScreenPosition.y;
									
									// Delegate the length and rotation of the trail to the C implementation
									float fDist;
									Particle_TrailRotation(vecDist.x, vecDist.y, &fDist, &fRotation);

									fTrailLength = fDist;
								}
								else
								{
									fRotation = 0.0f;
									fTrailLength = 0.0f;
								}
								
								// Use the complete C sprite operation with the original argument values
								Sprite_RenderBufferedOneXLUSprite_Rotate_Dimension(coors.x, coors.y, coors.z,
										particle->m_fSize * w,
										particle->m_fSize * h + fTrailLength * psystem->m_fTrailLengthMultiplier,
										particle->m_Color.red,
										particle->m_Color.green,
										particle->m_Color.blue,
										particle->m_nColorIntensity,
										1.0f / coors.z,
										fRotation,
										particle->m_nAlpha);
							}
							else if ( psystem->Flags & VERT_TRAIL )
							{
								float fTrailLength = fabsf(particle->m_vecVelocity.z * 10.0f);
	
								// Use the complete C sprite operation with the original argument values
								Sprite_RenderBufferedOneXLUSprite(coors.x, coors.y, coors.z,
										particle->m_fSize * w,
										(particle->m_fSize + fTrailLength * psystem->m_fTrailLengthMultiplier) * h,
										particle->m_Color.red,
										particle->m_Color.green,
										particle->m_Color.blue,
										particle->m_nColorIntensity,
										1.0f / coors.z,
										particle->m_nAlpha);
							}
							else if ( i == PARTICLE_RAINDROP_SMALL )
							{
								// Use the complete C sprite operation with the original argument values
								Sprite_RenderBufferedOneXLUSprite(coors.x, coors.y, coors.z,
										particle->m_fSize * w * 0.05f,
										particle->m_fSize * h,
										particle->m_Color.red,
										particle->m_Color.green,
										particle->m_Color.blue,
										particle->m_nColorIntensity,
										1.0f / coors.z,
										particle->m_nAlpha);
							}
							/*else if ( i == PARTICLE_BOAT_WAKE )*/
							else
							{							
								// Use the complete C sprite operation with the original argument values
								Sprite_RenderBufferedOneXLUSprite(coors.x, coors.y, coors.z,
										particle->m_fSize * w,
										particle->m_fSize * h,
										particle->m_Color.red,
										particle->m_Color.green,
										particle->m_Color.blue,
										particle->m_nColorIntensity,
										1.0f / coors.z,
										particle->m_nAlpha);
							}
						}
					}
				}
			}
			
			particle = particle->m_pNext;
		}

		// Use the complete C sprite operation with the original argument values
		Sprite_FlushSpriteBuffer();

	}
	
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);

	POP_RENDERGROUP();
}

void Particle_RenderForEnvMap(RwCamera *camera)
{
	// Skip particle reflections when the auxiliary camera has no usable frame
	if(camera == nil || RwCameraGetFrame(camera) == nil)
		return;
	RwMatrix *cameraMatrix = RwFrameGetMatrix(RwCameraGetFrame(camera));
	// Skip particle reflections when the auxiliary camera matrix is unavailable
	if(cameraMatrix == nil)
		return;

	// Extract the reflection camera basis for camera-facing particle quads
	CVector cameraPos = V3(cameraMatrix->pos.x, cameraMatrix->pos.y, cameraMatrix->pos.z);
	CVector cameraForward = VNormalised(V3(cameraMatrix->at.x, cameraMatrix->at.y, cameraMatrix->at.z));
	CVector cameraRight = VNormalised(V3(cameraMatrix->right.x, cameraMatrix->right.y, cameraMatrix->right.z));
	CVector cameraUp = VNormalised(V3(cameraMatrix->up.x, cameraMatrix->up.y, cameraMatrix->up.z));

	// Preserve queued world geometry before switching the shared buffer to particles
	// Enter the C shared-buffer algorithm with the original arguments
	RenderBuffer_RenderStuffInBuffer();
	PUSH_RENDERGROUP("CParticle::RenderForEnvMap");
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSWRAP);
	RwRenderStateSet(rwRENDERSTATETEXTUREPERSPECTIVE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);

	// Draw world-space particle systems with their current frame and blend mode
	for(int32 i = 0; i < MAX_PARTICLES; i++){
		tParticleSystemData *system = &mod_ParticleSystemManager.m_aParticles[i];
		RwRaster **frames = system->m_ppRaster;
		uint32 flags = system->Flags;
		// Keep world-positioned hydrant spray while skipping screen-space particle systems // rouz edit (ChatGPT)
		if((flags & DRAWTOP2D) || (frames == nil && system->m_Type != PARTICLE_WATER_HYDRANT)) // rouz edit (ChatGPT)
			continue;
		// Skip particles represented by screen refraction or post-processing overlays // rouz edit (ChatGPT)
		if(system->m_Type == PARTICLE_WATERDROP || system->m_Type == PARTICLE_BLOODDROP ||
		   system->m_Type == PARTICLE_HEATHAZE || system->m_Type == PARTICLE_HEATHAZE_IN_DIST ||
		   system->m_Type == PARTICLE_RAINDROP_2D) // rouz edit (ChatGPT)
			continue;

		CParticle *particle = system->m_pParticles;
		// Skip systems with no live particles
		if(particle == nil)
			continue;

		// Set the particle system's original opaque, dark, or additive blend mode
		// Enter the C shared-buffer algorithm with the original arguments
		RenderBuffer_RenderStuffInBuffer();
		if(flags & DRAW_OPAQUE){
			RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
			RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
		}else{
			RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)(intptr_t)((flags & DRAW_DARK) ? rwBLENDSRCALPHA : rwBLENDONE));
			RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
		}
		// Use the bright additive blend used by the main-view hydrant splash
		//+ rouz edit (ChatGPT)
		if(system->m_Type == PARTICLE_WATER_HYDRANT){
			RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
			RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
		}
		//- rouz edit (ChatGPT)
		RwRaster *activeRaster = nil;
		for(; particle != nil; particle = particle->m_pNext){
			// Skip transparent or zero-size particle entries
			if(particle->m_nAlpha == 0 || particle->m_fSize <= 0.0f)
				continue;
			int frame = system->m_nFinalAnimationFrame == 0 ? 0 :
				Min((int)particle->m_nCurrentFrame, (int)system->m_nFinalAnimationFrame);
			// Preserve the water hydrant's current splash animation frame in reflections
			//+ rouz edit (ChatGPT)
			RwRaster *raster = frames ? frames[frame] : nil;
			if(system->m_Type == PARTICLE_WATER_HYDRANT){
				int splashFrame = Min(frame, MAX_CARSPLASH_FILES-1);
				raster = gpCarSplashRaster[splashFrame];
			}
			//- rouz edit (ChatGPT)
			// Skip untextured frames instead of inheriting another system's raster
			if(raster == nil)
				continue;
			// Flush the previous frame texture before changing the bound raster
			if(raster != activeRaster){
				// Enter the C shared-buffer algorithm with the original arguments
				RenderBuffer_RenderStuffInBuffer();
				RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
				activeRaster = raster;
			}

			// Cull particles outside the reflection camera's near and far planes
			float cameraDepth = VDot(VSub(particle->m_vecPosition, cameraPos), cameraForward);
			if(cameraDepth <= RwCameraGetNearClipPlane(camera) ||
			   cameraDepth >= RwCameraGetFarClipPlane(camera))
				continue;

			// Preserve trail length approximately without touching stored screen-space history
			float halfWidth = particle->m_fSize;
			float halfHeight = particle->m_fSize;
			// Match the main renderer's unrotated beetle and trail handling
			float rotation = system->m_Type == PARTICLE_BEASTIE ? 0.0f :
				DEGTORAD((float)particle->m_nRotation);
			if(particle->m_nRotation == 0 || system->m_Type == PARTICLE_BEASTIE){
				if(flags & VERT_TRAIL)
					halfHeight += fabsf(particle->m_vecVelocity.z*10.0f)*system->m_fTrailLengthMultiplier;
				else if(flags & (SCREEN_TRAIL|SPEED_TRAIL)){
					// Estimate screen trails from world velocity without updating their history fields
					CVector screenVelocity = VSub(particle->m_vecVelocity, VScale(cameraForward, VDot(particle->m_vecVelocity, cameraForward)));
					halfHeight += VMag(screenVelocity)*(*Timer_GetTimeStep())*system->m_fTrailLengthMultiplier;
					float rightVelocity = VDot(screenVelocity, cameraRight);
					float upVelocity = VDot(screenVelocity, cameraUp);
					rotation = Atan2(-rightVelocity, upVelocity);
				}
			}
			// Real cosine and sine of the angle, in C++ these names picked the integer-indexed particle tables // rouz edit (Claude)
			float cosine = Cos(rotation);
			float sine = Sin(rotation);
			CVector horizontal = VAdd(VScale(cameraRight, halfWidth*cosine), VScale(cameraUp, halfWidth*sine));
			CVector vertical = VSub(VScale(cameraUp, halfHeight*cosine), VScale(cameraRight, halfHeight*sine));
			CVector corners[4];
			corners[0] = VAdd(VSub(particle->m_vecPosition, horizontal), vertical);
			corners[1] = VAdd(VAdd(particle->m_vecPosition, horizontal), vertical);
			corners[2] = VSub(VSub(particle->m_vecPosition, horizontal), vertical);
			corners[3] = VSub(VAdd(particle->m_vecPosition, horizontal), vertical);
			int red = particle->m_Color.red*particle->m_nColorIntensity >> 8;
			int green = particle->m_Color.green*particle->m_nColorIntensity >> 8;
			int blue = particle->m_Color.blue*particle->m_nColorIntensity >> 8;
			RwImVertexIndex *indices;
			RwIm3DVertex *vertices;
			// Enter the C shared-buffer algorithm with the original arguments
			RenderBuffer_StartStoringLegacy(6, 4, &indices, &vertices);
			// Fill the textured quad with the particle's current color and alpha
			for(int vertex = 0; vertex < 4; vertex++){
				RwIm3DVertexSetPos(&vertices[vertex], corners[vertex].x, corners[vertex].y, corners[vertex].z);
				RwIm3DVertexSetRGBA(&vertices[vertex], red, green, blue, particle->m_nAlpha);
			}
			RwIm3DVertexSetU(&vertices[0], 0.0f); RwIm3DVertexSetV(&vertices[0], 0.0f);
			RwIm3DVertexSetU(&vertices[1], 1.0f); RwIm3DVertexSetV(&vertices[1], 0.0f);
			RwIm3DVertexSetU(&vertices[2], 0.0f); RwIm3DVertexSetV(&vertices[2], 1.0f);
			RwIm3DVertexSetU(&vertices[3], 1.0f); RwIm3DVertexSetV(&vertices[3], 1.0f);
			indices[0] = 0; indices[1] = 1; indices[2] = 2;
			indices[3] = 2; indices[4] = 1; indices[5] = 3;
			// Enter the C shared-buffer algorithm with the original arguments
			RenderBuffer_StopStoring();
		}
	}

	// Flush reflected particles and restore the standard effect states
	// Enter the C shared-buffer algorithm with the original arguments
	RenderBuffer_RenderStuffInBuffer();
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLBACK);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, nil);
	POP_RENDERGROUP();
}

void Particle_RemovePSystem(int32 type)
{
	tParticleSystemData *psystemdata = &mod_ParticleSystemManager.m_aParticles[type];
	
	for ( CParticle *particle = psystemdata->m_pParticles; particle; particle = psystemdata->m_pParticles )
		Particle_RemoveParticle(particle, nil, psystemdata);
}

void Particle_RemoveParticle(CParticle *pParticle, CParticle *pPrevParticle, tParticleSystemData *pPSystemData)
{
	if ( pPSystemData->m_Type == PARTICLE_WATERDROP )
		--numWaterDropOnScreen;
	
	if ( pPrevParticle )
		pPrevParticle->m_pNext = pParticle->m_pNext;
	else
		pPSystemData->m_pParticles = pParticle->m_pNext;

	pParticle->m_pNext = m_pUnusedListHead;
	m_pUnusedListHead = pParticle;
}

void Particle_AddJetExplosion(const CVector *pVecPos, float fPower, float fSize)
{
	CRGBA color = RGBA_Make(240, 240, 240, 255);
	const CVector vecPos = *pVecPos; // rouz edit (Claude)

	if ( fPower < 1.0f )
		fPower = 1.0f;
	
	CVector vecRandOffset;
	vecRandOffset.x = General_GetRandomNumberInRangeFloat(-0.4f, 0.4f);
	vecRandOffset.y = General_GetRandomNumberInRangeFloat(-0.4f, 0.4f);
	vecRandOffset.z = General_GetRandomNumberInRangeFloat(0.1f, 0.3f);
	
	vecRandOffset = VScale(vecRandOffset, 2.0f);

	CVector vecStepPos = vecPos;

	for ( int32 i = 0; i < (int32)(fPower * 4.0f); i++ )
	{
		{
			// Random direction of this explosion particle // rouz edit (Claude)
			CVector dir;
			dir.x = General_GetRandomNumberInRangeFloat(-0.02f, 0.02f);
			dir.y = General_GetRandomNumberInRangeFloat(-0.02f, 0.02f);
			dir.z = General_GetRandomNumberInRangeFloat(-0.02f, 0.0f);
			Particle_AddParticleColour(PARTICLE_EXPLOSION_MFAST,
					&vecStepPos,
					&dir,
					nil,
					fSize, &color, 0, 0, 0, 0);
		}

		{
			// Random direction of this explosion particle // rouz edit (Claude)
			CVector dir;
			dir.x = General_GetRandomNumberInRangeFloat(-0.04f, 0.04f);
			dir.y = General_GetRandomNumberInRangeFloat(-0.04f, 0.04f);
			dir.z = General_GetRandomNumberInRangeFloat(0.0f, 0.07f);
			Particle_AddParticleColour(PARTICLE_EXPLOSION_MFAST,
					&vecStepPos,
					&dir,
					nil,
					fSize, &color, 0, 0, 0, 0);
		}

		{
			// Random direction of this explosion particle // rouz edit (Claude)
			CVector dir;
			dir.x = General_GetRandomNumberInRangeFloat(-0.04f, 0.04f);
			dir.y = General_GetRandomNumberInRangeFloat(-0.04f, 0.04f);
			dir.z = General_GetRandomNumberInRangeFloat(0.0f, 0.07f);
			Particle_AddParticleColour(PARTICLE_EXPLOSION_MFAST,
					&vecStepPos,
					&dir,
					nil,
					fSize, &color, 0, 0, 0, 0);
		}
		
		vecStepPos = VAdd(vecStepPos, vecRandOffset);
	}
}

void Particle_AddYardieDoorSmoke(const CVector *pVecPos, const CMatrix *matMatrix)
{
	CRGBA color = RGBA_Make(0, 0, 0, 0);
	
	//+ rouz edit (Claude)
	// Move the position one unit back and half a unit up in the door's own space
	float invMat[4][4];
	MatrixMath_Invert(invMat, matMatrix->f);
	VectorMath3 inPos = { pVecPos->x, pVecPos->y, pVecPos->z };
	VectorMath3 localPos = VectorMath_MatrixTimesVector((const float (*)[4])invMat, inPos);
	localPos.y += -1.0f;
	localPos.z += 0.5f;
	VectorMath3 basePos = VectorMath_MatrixTimesVector((const float (*)[4])matMatrix->f, localPos);
	CVector vecBasePos = V3(basePos.x, basePos.y, basePos.z);
	//- rouz edit (Claude)
	
	for ( int32 i = 0; i < 5; i++ )
	{
		CVector pos = vecBasePos;

		pos.x += General_GetRandomNumberInRangeFloat(-0.5f, 0.5f);
		pos.y += General_GetRandomNumberInRangeFloat(-0.5f, 0.5f);
		
		CVector zero = V3(0.0f, 0.0f, 0.0f); // rouz edit (Claude)
		Particle_AddParticleColour(PARTICLE_CARCOLLISION_DUST,
					&pos,
					&zero,
					nil,
					0.3f, &color, 0, 0, 0, 0);
	}
}

void Particle_CalWindDir(CVector *vecDirIn, CVector *vecDirOut)
{
	vecDirOut->x = (TabCos(128) * vecDirIn->x) + (TabSin(128) * vecDirIn->y);

	vecDirOut->x = (TabCos(128) * vecDirIn->x) + (TabSin(128) * vecDirIn->y) * Weather_Wind;
	vecDirOut->y = (TabSin(128) * vecDirIn->x) - (TabCos(128) * vecDirIn->y) * Weather_Wind;
}

void Particle_HandleShipsAtHorizonStuff(void)
{
	tParticleSystemData *psystemdata = &mod_ParticleSystemManager.m_aParticles[PARTICLE_SHIP_SIDE];

	for ( CParticle *particle = psystemdata->m_pParticles; particle; particle = particle->m_pNext )
	{
		// Delegate to the C implementation
		Particle_ShipFade((*Timer_GetTimeInMilliseconds()), particle->m_nTimeWhenWillBeDestroyed, &particle->m_nAlpha, &particle->m_nFadeAlphaTimer);
	}
}

void Particle_HandleShootableBirdsStuff(CEntity *entity, const CVector *pCamPos)
{
	//+ rouz edit (Claude)
	const CVector camPos = *pCamPos;
	const CMatrix *entityMatrix = (const CMatrix *)&Entity_GetPlaceable(entity)->m_matrix;
	float fHeadingRad = Atan2(-entityMatrix->fx, entityMatrix->fy); // Heading of the forward vector
	//- rouz edit (Claude)
	float fHeading = RADTODEG(fHeadingRad);
	float fBirdAngle = Cos(DEGTORAD(1.5f));
	
	tParticleSystemData *psystem = &mod_ParticleSystemManager.m_aParticles[PARTICLE_BIRD_FRONT];
	CParticle *particle = psystem->m_pParticles;
	CParticle *prevParticle = nil;
	bool bRemoveParticle;
			
	for ( ; particle != nil; _Next(&particle, &prevParticle, psystem, bRemoveParticle) )
	{
		bRemoveParticle = false;
		
		CVector2D vecDist; // rouz edit (Claude)
		vecDist.x = particle->m_vecPosition.x - camPos.x;
		vecDist.y = particle->m_vecPosition.y - camPos.y;

		float fHead = DEGTORAD(fHeading);

		// Delegate the test for the line of the shot to the C implementation
		if ( Particle_BirdIsInLine(fHead, vecDist.x, vecDist.y, fBirdAngle) )
		{
			if ( VMagSqr(VSub(camPos, particle->m_vecPosition)) < 40000.0f )
			{
				Stats_SeagullsKilled++;
				
				bRemoveParticle = true;

				for ( int32 i = 0; i < 8; i++ )
				{	
					//+ rouz edit (Claude)
					CVector debrisDir;
					debrisDir.x = General_GetRandomNumberInRangeFloat(-3.0f, 3.0f);
					debrisDir.y = General_GetRandomNumberInRangeFloat(-3.0f, 3.0f);
					debrisDir.z = General_GetRandomNumberInRangeFloat(-3.0f, 3.0f);
					//- rouz edit (Claude)
					CParticle *pBirdDerbis = Particle_AddParticleColour(PARTICLE_BIRD_DEBRIS,
												&particle->m_vecPosition,
												&debrisDir,
												nil,
												0.3f,
												(const CRGBA *)&particle->m_Color,
												General_GetRandomNumberInRangeInt(20, 40),
												0,
												General_GetRandomNumber() & 3,
												200);
					if ( pBirdDerbis )
						pBirdDerbis->m_nAlpha = particle->m_nAlpha;
				}
			}
		}
	}
	
}

//+ rouz edit (Claude)
static CVector CollisionVector_ToNative(CollisionVector3 value)
{
	return V3(value.x, value.y, value.z);
}

static void AddSteamObject(uint16 type, const CVector *pos, const CVector *dir, float size)
{
	CRGBA color = RGBA_Make(0, 0, 0, 0);
	ParticleObject_AddObjectFull(type, pos, dir, size, 0, &color, false);
}

void
Entity_AddSteamsFromGround(CEntity *entity, CVector *unused)
{
	int i, n;
	C2dEffect *effect;
	CVector pos, dir;
	CVector zero = V3(0.0f, 0.0f, 0.0f);
	int32 modelIndex = Entity_GetData(entity)->m_modelIndex;
	const CMatrix *matrix = (const CMatrix *)&Entity_GetPlaceable(entity)->m_matrix;

	n = (*ModelRegistry_EffectCount(ModelRegistry_Get(modelIndex)));
	for(i = 0; i < n; i++){
		effect = ((C2dEffect*)ModelRegistry_GetEffect(ModelRegistry_Get(modelIndex), i));
		if(effect->type != EFFECT_PARTICLE)
			continue;

		// Place the effect with the entity matrix
		{
			CVector local = CollisionVector_ToNative(effect->pos);
			VectorMath3 in = { local.x, local.y, local.z };
			VectorMath3 out = VectorMath_MatrixTimesVector((const float (*)[4])matrix->f, in);
			pos = V3(out.x, out.y, out.z);
		}
		dir = CollisionVector_ToNative(effect->particle.dir);
		switch(effect->particle.particleType){
		case 0:
			AddSteamObject(POBJECT_PAVEMENT_STEAM, &pos, &dir, effect->particle.scale);
			break;
		case 1:
			AddSteamObject(POBJECT_WALL_STEAM, &pos, &dir, effect->particle.scale);
			break;
		case 2:
			AddSteamObject(POBJECT_DRY_ICE, &pos, &zero, effect->particle.scale);
			break;
		case 3:
			AddSteamObject(POBJECT_SMALL_FIRE, &pos, &dir, effect->particle.scale);
			break;
		case 4:
			AddSteamObject(POBJECT_DARK_SMOKE, &pos, &dir, effect->particle.scale);
			break;
		case 5:
			AddSteamObject(POBJECT_WATER_FOUNTAIN_VERT, &pos, &dir, effect->particle.scale);
			break;
		case 6:
			AddSteamObject(POBJECT_WATER_FOUNTAIN_HORIZ, &pos, &dir, effect->particle.scale);
			break;
		}
	}
}
//- rouz edit (Claude)

//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)

//+ rouz edit (Claude)
#include "Weather_backend.h"
typedef char Particle_TrigTableSizeCheck[(WEATHER_TRIG_TABLE_SIZE == PARTICLE_SIN_COS_TABLE_SIZE) ? 1 : -1]; // Weather_native.c indexes the particle angle tables

const float *
Particle_GetCosTable(void)
{
	return Particle_m_CosTable;
}

const float *
Particle_GetSinTable(void)
{
	return Particle_m_SinTable;
}

const CVector *
Particle_GetPosition(const CParticle *particle)
{
	return &particle->m_vecPosition;
}
//- rouz edit (Claude)
