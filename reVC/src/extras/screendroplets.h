#pragma once

#ifdef SCREEN_DROPLETS

//+ rouz edit (Claude)
// Formerly the static class ScreenDroplets, now C globals and functions in screendroplets.c, the librw part is in screendroplets_native.cpp
typedef struct CParticleObject CParticleObject;

enum {
	SCREENDROPLETS_MAXDROPS = 2000,
	SCREENDROPLETS_MAXDROPSMOVING = 700
};

typedef struct ScreenDrop
{
	float x, y, time;		// shorts on xbox (short float?)
	float size, magnification, lifetime;	// "
	CRGBA color;
	bool active;
	bool fades;
} ScreenDrop;

typedef struct ScreenDropMoving
{
	ScreenDrop *drop;
	float dist;
} ScreenDropMoving;

#ifdef __cplusplus
extern "C" {
#endif
extern int ScreenDroplets_ms_initialised;
extern RwTexture *ScreenDroplets_ms_maskTex;
extern RwTexture *ScreenDroplets_ms_screenTex;
extern bool ScreenDroplets_ms_enabled;
extern bool ScreenDroplets_ms_movingEnabled;
extern ScreenDrop ScreenDroplets_ms_drops[SCREENDROPLETS_MAXDROPS];
extern int ScreenDroplets_ms_numDrops;
extern ScreenDropMoving ScreenDroplets_ms_dropsMoving[SCREENDROPLETS_MAXDROPSMOVING];
extern int ScreenDroplets_ms_numDropsMoving;
extern CVector ScreenDroplets_ms_prevCamUp;
extern CVector ScreenDroplets_ms_prevCamPos;
extern CVector ScreenDroplets_ms_camMoveDelta;
extern float ScreenDroplets_ms_camMoveDist;
extern CVector ScreenDroplets_ms_screenMoveDelta;
extern float ScreenDroplets_ms_screenMoveDist;
extern float ScreenDroplets_ms_camUpAngle;
extern int ScreenDroplets_ms_splashDuration;
extern CParticleObject *ScreenDroplets_ms_splashObject;

void ScreenDroplets_Initialise(void);
void ScreenDroplets_InitDraw(void);
void ScreenDroplets_Shutdown(void);
void ScreenDroplets_Process(void);
void ScreenDroplets_Render(void);
void ScreenDroplets_AddToRenderList(ScreenDrop *drop);
void ScreenDroplets_Clear(void);
ScreenDrop *ScreenDroplets_NewDrop(float x, float y, float size, float lifetime, bool fades, int r, int g, int b);
void ScreenDroplets_SetMoving(ScreenDrop *drop);
void ScreenDroplets_FillScreen(int n);
void ScreenDroplets_FillScreenMoving(float amount, bool isBlood);
void ScreenDroplets_RegisterSplash(CParticleObject *pobj);
void ScreenDroplets_ProcessCameraMovement(void);
void ScreenDroplets_SprayDrops(void);
void ScreenDroplets_NewTrace(ScreenDropMoving *moving);
void ScreenDroplets_MoveDrop(ScreenDropMoving *moving);
void ScreenDroplets_ProcessMoving(void);
void ScreenDroplets_Fade(void);
void ScreenDrop_Fade(ScreenDrop *drop);

//+ rouz edit (Claude)
// The Im2D vertex with a second set of texture coordinates, filled in screendroplets.c and drawn by screendroplets_native.cpp
typedef struct ScreenDropletsVertexUV2 { RwIm2DVertex vert; float u2, v2; } ScreenDropletsVertexUV2;
extern ScreenDropletsVertexUV2 ScreenDroplets_vertexBuffer[];	// TEMPBUFFERVERTSIZE vertices
//- rouz edit (Claude)

// The librw part, in screendroplets_native.cpp
void ScreenDropletsNative_InitDraw(void);
void ScreenDropletsNative_Shutdown(void);
void ScreenDropletsNative_BeginOverride(RwTexture *screenTex);
void ScreenDropletsNative_EndOverride(void);
// rouz edit (Claude): ScreenDropletsNative_SetVertex is now ScreenDroplets_SetVertex in screendroplets.c
void ScreenDropletsNative_Render(int numVertices, RwImVertexIndex *indices, int numIndices);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#endif
