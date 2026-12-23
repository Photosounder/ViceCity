#pragma once

//+ rouz edit (Claude)
extern RwTexture *gpCoronaTexture[9];

// The CCoronas constants for C, checked against the class in Coronas.cpp
enum {
	CORONA_TYPE_STAR, CORONA_TYPE_NORMAL, CORONA_TYPE_MOON, CORONA_TYPE_REFLECT, CORONA_TYPE_HEADLIGHT,
	CORONA_TYPE_HEX, CORONA_TYPE_CIRCLE, CORONA_TYPE_RING, CORONA_TYPE_STREAK
};
enum { CORONA_FLARE_NONE, CORONA_FLARE_SUN, CORONA_FLARE_HEADLIGHTS };
enum { CORONA_REFLECTION_OFF, CORONA_REFLECTION_ON };
enum { CORONA_LOSCHECK_OFF, CORONA_LOSCHECK_ON };
enum { CORONA_STREAK_OFF, CORONA_STREAK_ON };
enum { CORONA_SUN_CORE = 1, CORONA_SUN_CORONA };
//- rouz edit (Claude)

typedef struct CEntity CEntity; // rouz edit (Claude)

typedef struct CRegisteredCorona // rouz edit (Claude)
{
	CVector coors;
	uint32 id;
	uint32 lastLOScheck;
	RwTexture *texture;
	float size;
	float someAngle;
	float drawDist;
	float nearDist;
	float heightAboveRoad;
	uint8 red;
	uint8 green;
	uint8 blue;
	uint8 alpha;		// alpha when fully visible
	uint8 fadeAlpha;	// actual value used for rendering, faded
	bool registeredThisFrame;
	int8 flareType;
	int8 reflection;

	uint8 LOScheck : 1;
	uint8 offScreen : 1;
	uint8 firstUpdate : 1;
	uint8 drawStreak : 1;
	uint8 sightClear : 1;
	uint8 useNearDist : 1;
	uint8 renderReflection : 1;

	int16 prevX[6];
	int16 prevY[6];
	uint8 prevRed[6];
	uint8 prevGreen[6];
	uint8 prevBlue[6];
	bool hasValue[6];
} CRegisteredCorona; // rouz edit (Claude)

VALIDATE_SIZE(CRegisteredCorona, 0x68);

//+ rouz edit (Claude)
// The corona state and functions, in Coronas.c
extern float Coronas_LightsMult;
extern float Coronas_SunScreenX;
extern float Coronas_SunScreenY;
extern int Coronas_MoonSize;
extern bool Coronas_SunBlockedByClouds;
extern int Coronas_bChangeBrightnessImmediately;
extern CRegisteredCorona Coronas_aCoronas[NUMCORONAS];

void Coronas_Init(void);
void Coronas_Shutdown(void);
void Coronas_Update(void);
void Coronas_Render(void);
void Coronas_ResetEnvMapCoronas(void);
void Coronas_ProcessLightsForEnvMap(CEntity *entity);
void Coronas_RenderForEnvMap(RwCamera *camera);
void Coronas_RenderReflectionsForEnvMap(RwCamera *camera);
void Coronas_RenderReflections(void);
void Coronas_RenderSunReflection(void);
void Coronas_DoSunAndMoon(void);
void Coronas_RegisterCoronaTexNear(uint32 id, uint8 red, uint8 green, uint8 blue, uint8 alpha,
	const CVector *coors, float size, float drawDist, RwTexture *tex,
	int8 flareType, uint8 reflection, uint8 LOScheck, uint8 drawStreak, float someAngle,
	bool useNearDist, float nearDist);
void Entity_ProcessLightsForEntity(CEntity *entity);
//- rouz edit (Claude)

//+ rouz edit (Claude)
// C entry points into CCoronas::RegisterCorona, with a corona type or a texture, without the near-distance option
void Coronas_RegisterCoronaType(uint32 id, uint8 red, uint8 green, uint8 blue, uint8 alpha, const CVector *coors, float size, float drawDist, uint8 type, int8 flareType, uint8 reflection, uint8 LOScheck, uint8 drawStreak, float someAngle);
void Coronas_RegisterCoronaTypeNear(uint32 id, uint8 red, uint8 green, uint8 blue, uint8 alpha, const CVector *coors, float size, float drawDist, uint8 type, int8 flareType, uint8 reflection, uint8 LOScheck, uint8 drawStreak, float someAngle, bool useNearDist, float nearDist); // rouz edit (Claude)
bool *Coronas_GetSunBlockedByCloudsPtr(void); // rouz edit (Claude)
int Coronas_GetMoonSize(void); // rouz edit (Claude)
float Coronas_GetLightsMult(void); // rouz edit (Claude)
float Coronas_GetSunScreenX(void); // rouz edit (Claude)
float Coronas_GetSunScreenY(void); // rouz edit (Claude)
void Coronas_UpdateCoronaCoors(uint32 id, const CVector *coors, float drawDist, float someAngle); // rouz edit (Claude)
void Coronas_RegisterCoronaTex(uint32 id, uint8 red, uint8 green, uint8 blue, uint8 alpha, const CVector *coors, float size, float drawDist, RwTexture *tex, int8 flareType, uint8 reflection, uint8 LOScheck, uint8 drawStreak, float someAngle);
//- rouz edit (Claude)
