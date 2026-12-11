//+ rouz edit (Claude)
// Coronas, in C
#include "common.h"
#include <assert.h>
#include <math.h>

#include "main.h"
#include "General.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "ModelRegistry.h"
#include "2dEffect.h"
#include "RenderBuffer.h"
#include "TxdStore.h"
#include "Camera.h"
#include "Sprite.h"
#include "Timer.h"
#include "World.h"
#include "Weather.h"
#include "Collision.h"
#include "Timecycle.h"
#include "Coronas.h"
#include "CoronaLogic.h"
#include "PointLights.h"
#include "Shadows.h"
#include "Clock.h"
#include "Bridge.h"
#include "Game.h"
#include "VectorMath.h"
#if defined(LIBRW) && defined(EXTENDED_PIPELINES)
#include "custompipes.h"
#endif

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)

// The vector operations of CVector, spelled out
static CVector
V3(float x, float y, float z)
{
	CVector r = { x, y, z };
	return r;
}

static CVector
VAdd(CVector a, CVector b)
{
	return V3(a.x + b.x, a.y + b.y, a.z + b.z);
}

static CVector
VSub(CVector a, CVector b)
{
	return V3(a.x - b.x, a.y - b.y, a.z - b.z);
}

static CVector
VScale(CVector a, float s)
{
	return V3(a.x * s, a.y * s, a.z * s);
}

static float
VDot(CVector a, CVector b)
{
	return a.x*b.x + a.y*b.y + a.z*b.z;
}

static float
VMagSqr(CVector a)
{
	return a.x*a.x + a.y*a.y + a.z*a.z;
}

static float
VMag(CVector a)
{
	return sqrtf(a.x*a.x + a.y*a.y + a.z*a.z);
}

static float
VMagSqr2D(CVector a)
{
	return a.x*a.x + a.y*a.y;
}

static void
VNormalise(CVector *a)
{
	VectorMath3 v = { a->x, a->y, a->z };
	VectorMath_Normalise(&v);
	a->x = v.x; a->y = v.y; a->z = v.z;
}

// The direction to the sun as a vector
static CVector
SunDir(void)
{
	TimeCycleVector *d = TimeCycle_GetSunDirection();
	return V3(d->x, d->y, d->z);
}

// Transforms a point by a matrix, as CMatrix * CVector
static CVector
MatTimesVec(const CMatrix *m, CVector v)
{
	VectorMath3 in = { v.x, v.y, v.z };
	VectorMath3 r = VectorMath_MatrixTimesVector(m->f, in);
	return V3(r.x, r.y, r.z);
}

// Projects a point to the screen, as CSprite::CalcScreenCoors
static bool
CalcScreenCoors(const CVector *in, CVector *out, float *w, float *h, bool farclip)
{
	return Sprite_CalcScreenCoors(Sprite_VectorRef(&in->x, &in->y, &in->z), Sprite_VectorOut(&out->x, &out->y, &out->z), w, h, farclip);
}

typedef struct FlareDef
{
	float position;
	float size;
	int16 red;
	int16 green;
	int16 blue;
	int16 alpha;
	int16 texture;
} FlareDef;

FlareDef SunFlareDef[] = {
	{ -0.5f, 15.0f, 50, 50, 0, 200, 1 },
	{ -1.0f, 10.0f, 50, 20, 0, 200, 2 },
	{ -1.5f, 15.0f, 50, 0, 0, 200, 3 },
	{ -2.5f, 25.0f, 50, 0, 0, 200, 1 },
	{ 0.5f, 12.5f, 40, 40, 25, 200, 1 },
	{ 0.05f, 20.0f, 30, 22, 9, 200, 2 },
	{ 1.3f, 7.5f, 50, 30, 9, 200, 3 },
	{ 0.0f, 0.0f, 255, 255, 255, 255, 0 }
};

FlareDef HeadLightsFlareDef[] = {
	{ -0.5f, 15.5, 70, 70, 70, 200, 1 },
	{ -1.0f, 10.0, 70, 70, 70, 200, 2 },
	{ -1.5f, 5.5f, 50, 50, 50, 200, 3 },
	{ 0.5f, 12.0f, 50, 50, 50, 200, 1 },
	{ 0.05f, 20.0f, 40, 40, 40, 200, 2 },
	{ 1.3f, 8.0f, 60, 60, 60, 200, 3 },
	{ -2.0f, 12.0f, 50, 50, 50, 200, 1 },
	{ -2.3f, 15.0f, 40, 40, 40, 200, 2 },
	{ -3.0f, 16.0f, 40, 40, 40, 200, 3 },
	{ 0.0f, 0.0f, 255, 255, 255, 255, 0 }
};


RwTexture *gpCoronaTexture[9] = { NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL };

float Coronas_LightsMult = 1.0f;
float Coronas_SunScreenX;
float Coronas_SunScreenY;
int Coronas_MoonSize;
bool Coronas_SunBlockedByClouds;
int Coronas_bChangeBrightnessImmediately;

CRegisteredCorona Coronas_aCoronas[NUMCORONAS];
#define aCoronas Coronas_aCoronas

static CRegisteredCorona aEnvMapCoronas[NUMCORONAS];
static int32 NumEnvMapCoronas;

const char aCoronaSpriteNames[][32] = {
	"coronastar",
	"corona",
	"coronamoon",
	"coronareflect",
	"coronaheadlightline",
	"coronahex",
	"coronacircle",
	"coronaringa",
	"streek"
};

static void RegisteredCorona_Update(CRegisteredCorona *self);

void
Coronas_Init(void)
{
	int i;

	TxdStore_PushCurrentTxd();
	TxdStore_SetCurrentTxd(TxdStore_FindTxdSlot("particle"));

	for(i = 0; i < 9; i++)
		if(gpCoronaTexture[i] == NULL)
			gpCoronaTexture[i] = RwTextureRead(aCoronaSpriteNames[i], NULL);

	TxdStore_PopCurrentTxd();

	for(i = 0; i < NUMCORONAS; i++)
		aCoronas[i].id = 0;
	// Clear camera-local corona records after a full corona subsystem reset
	for(i = 0; i < NUMCORONAS; i++)
		aEnvMapCoronas[i].id = 0;
	// Clear reflection-only light sprites when corona resources are reinitialized
	Coronas_ResetEnvMapCoronas();
}

void
Coronas_ResetEnvMapCoronas(void)
{
	// Start each reflection pass with a fresh set of camera-local corona lights
	NumEnvMapCoronas = 0;
}

void
Coronas_Shutdown(void)
{
	int i;
	for(i = 0; i < 9; i++)
		if(gpCoronaTexture[i]){
			RwTextureDestroy(gpCoronaTexture[i]);
			gpCoronaTexture[i] = NULL;
		}
}

void
Coronas_Update(void)
{
	int i;
	static int LastCamLook = 0;
	int CamLook;

	// Delegate the rise of the brightness to the C implementation
	Coronas_LightsMult = CoronaLogic_LightsMultRise(Coronas_LightsMult, (*Timer_GetTimeStep()));

	// Left, right and behind of the active cam, and the look direction behind
	CamLook = Camera_GetActiveCamLookBits();
	// BUG?
	if(Camera_GetLookDirection() == LOOKING_BEHIND) CamLook |= 8;

	if(LastCamLook != CamLook)
		Coronas_bChangeBrightnessImmediately = 3;
	else
		Coronas_bChangeBrightnessImmediately = Max(Coronas_bChangeBrightnessImmediately-1, 0);
	LastCamLook = CamLook;

	for(i = 0; i < NUMCORONAS; i++)
		if(aCoronas[i].id != 0)
			RegisteredCorona_Update(&aCoronas[i]);
}

void
Coronas_RegisterCoronaTexNear(uint32 id, uint8 red, uint8 green, uint8 blue, uint8 alpha,
	const CVector *coors, float size, float drawDist, RwTexture *tex,
	int8 flareType, uint8 reflection, uint8 LOScheck, uint8 drawStreak, float someAngle,
	bool useNearDist, float nearDist)
{
	int i;
	CVector toCam = VSub(*Camera_GetPositionPtr(), *coors);

	if(sq(drawDist) < VMagSqr2D(toCam))
		return;

	if(useNearDist){
		float dist = VMag(toCam);
		if(dist < 35.0f)
			return;
		if(dist < 50.0f)
			alpha *= (dist - 35.0f)/(50.0f - 35.0f);
	}

	for(i = 0; i < NUMCORONAS; i++)
		if(aCoronas[i].id == id)
			break;

	if(i == NUMCORONAS){
		// add a new one

		// find empty slot
		for(i = 0; i < NUMCORONAS; i++)
			if(aCoronas[i].id == 0)
				break;
		if(i == NUMCORONAS)
			return;		// no space

		aCoronas[i].fadeAlpha = 0;
		aCoronas[i].offScreen = true;
		aCoronas[i].firstUpdate = true;
		aCoronas[i].renderReflection = false;
		aCoronas[i].lastLOScheck = 0;
		aCoronas[i].sightClear = false;
		aCoronas[i].hasValue[0] = false;
		aCoronas[i].hasValue[1] = false;
		aCoronas[i].hasValue[2] = false;
		aCoronas[i].hasValue[3] = false;
		aCoronas[i].hasValue[4] = false;
		aCoronas[i].hasValue[5] = false;

	}else{
		// use existing one

		if(aCoronas[i].fadeAlpha == 0 && alpha == 0){
			// unregister
			aCoronas[i].id = 0;
			return;
		}
	}

	aCoronas[i].id = id;
	aCoronas[i].red = red;
	aCoronas[i].green = green;
	aCoronas[i].blue = blue;
	aCoronas[i].alpha = alpha;
	aCoronas[i].coors = *coors;
	aCoronas[i].size = size;
	aCoronas[i].someAngle = someAngle;
	aCoronas[i].registeredThisFrame = true;
	aCoronas[i].drawDist = drawDist;
	aCoronas[i].texture = tex;
	aCoronas[i].flareType = flareType;
	aCoronas[i].reflection = reflection;
	aCoronas[i].LOScheck = LOScheck;
	aCoronas[i].drawStreak = drawStreak;
	aCoronas[i].useNearDist = useNearDist;
	aCoronas[i].nearDist = nearDist;
}

void
Coronas_RegisterCoronaTypeNear(uint32 id, uint8 red, uint8 green, uint8 blue, uint8 alpha, const CVector *coors, float size, float drawDist, uint8 type, int8 flareType, uint8 reflection, uint8 LOScheck, uint8 drawStreak, float someAngle, bool useNearDist, float nearDist)
{
	Coronas_RegisterCoronaTexNear(id, red, green, blue, alpha, coors, size, drawDist,
		gpCoronaTexture[type], flareType, reflection, LOScheck, drawStreak, someAngle,
		useNearDist, nearDist);
}

void
Coronas_RegisterCoronaType(uint32 id, uint8 red, uint8 green, uint8 blue, uint8 alpha, const CVector *coors, float size, float drawDist, uint8 type, int8 flareType, uint8 reflection, uint8 LOScheck, uint8 drawStreak, float someAngle)
{
	Coronas_RegisterCoronaTypeNear(id, red, green, blue, alpha, coors, size, drawDist, type, flareType, reflection, LOScheck, drawStreak, someAngle, false, 1.5f);
}

void
Coronas_RegisterCoronaTex(uint32 id, uint8 red, uint8 green, uint8 blue, uint8 alpha, const CVector *coors, float size, float drawDist, RwTexture *tex, int8 flareType, uint8 reflection, uint8 LOScheck, uint8 drawStreak, float someAngle)
{
	Coronas_RegisterCoronaTexNear(id, red, green, blue, alpha, coors, size, drawDist, tex, flareType, reflection, LOScheck, drawStreak, someAngle, false, 1.5f);
}

void
Coronas_UpdateCoronaCoors(uint32 id, const CVector *coors, float drawDist, float someAngle)
{
	int i;

	if(sq(drawDist) < VMagSqr2D(VSub(*Camera_GetPositionPtr(), *coors)))
		return;

	for(i = 0; i < NUMCORONAS; i++)
		if(aCoronas[i].id == id)
			break;

	if(i == NUMCORONAS)
		return;

	if(aCoronas[i].fadeAlpha == 0)
		aCoronas[i].id = 0;	// faded out, remove
	else{
		aCoronas[i].coors = *coors;
		aCoronas[i].someAngle = someAngle;
	}
}

static RwIm2DVertex vertexbufferX[2];

void
Coronas_Render(void)
{
	int i, j;
	int screenw, screenh;

	PUSH_RENDERGROUP("CCoronas::Render");

	screenw = RwRasterGetWidth(RwCameraGetRaster(Scene.camera));
	screenh = RwRasterGetHeight(RwCameraGetRaster(Scene.camera));

	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);

	for(i = 0; i < NUMCORONAS; i++){
		CVector spriteCoors;
		float spritew, spriteh;

		for(j = 5; j > 0; j--){
			aCoronas[i].prevX[j] = aCoronas[i].prevX[j-1];
			aCoronas[i].prevY[j] = aCoronas[i].prevY[j-1];
			aCoronas[i].prevRed[j] = aCoronas[i].prevRed[j-1];
			aCoronas[i].prevGreen[j] = aCoronas[i].prevGreen[j-1];
			aCoronas[i].prevBlue[j] = aCoronas[i].prevBlue[j-1];
			aCoronas[i].hasValue[j] = aCoronas[i].hasValue[j-1];
		}
		aCoronas[i].hasValue[0] = false;

		if(aCoronas[i].id == 0 ||
		   aCoronas[i].fadeAlpha == 0 && aCoronas[i].alpha == 0)
			continue;

		if(!CalcScreenCoors(&aCoronas[i].coors, &spriteCoors, &spritew, &spriteh, true)){
			aCoronas[i].offScreen = true;
			aCoronas[i].sightClear = false;
		}else{
			aCoronas[i].offScreen = false;

			if(spriteCoors.x < 0.0f || spriteCoors.y < 0.0f ||
			   spriteCoors.x > screenw || spriteCoors.y > screenh){
				aCoronas[i].offScreen = true;
				aCoronas[i].sightClear = false;
			}else{
				if((*Timer_GetTimeInMilliseconds()) > aCoronas[i].lastLOScheck + 2000){
					aCoronas[i].lastLOScheck = (*Timer_GetTimeInMilliseconds());
					aCoronas[i].sightClear = World_GetIsLineOfSightClearP(
						&aCoronas[i].coors, Camera_GetActiveCamSourcePtr(),
						true, true, false, false, false, true, false);
				}

				// add new streak point
				if(aCoronas[i].sightClear){
					aCoronas[i].prevX[0] = spriteCoors.x;
					aCoronas[i].prevY[0] = spriteCoors.y;
					aCoronas[i].prevRed[0] = aCoronas[i].red;
					aCoronas[i].prevGreen[0] = aCoronas[i].green;
					aCoronas[i].prevBlue[0] = aCoronas[i].blue;
					aCoronas[i].hasValue[0] = true;
				}

				// if distance too big, break streak
				if(aCoronas[i].hasValue[1]){
					// Delegate the check of the streak to the C implementation
					if(CoronaLogic_StreakBroken(aCoronas[i].prevX[0], aCoronas[i].prevX[1], aCoronas[i].prevY[0], aCoronas[i].prevY[1]))
						aCoronas[i].hasValue[0] = false;
				}
			}


			if(aCoronas[i].fadeAlpha && spriteCoors.z < aCoronas[i].drawDist){
				float recipz = 1.0f/spriteCoors.z;
				float fadeDistance = aCoronas[i].drawDist / 2.0f;
				float distanceFade = spriteCoors.z < fadeDistance ? 1.0f : 1.0f - (spriteCoors.z - fadeDistance)/fadeDistance;
				int totalFade = aCoronas[i].fadeAlpha * distanceFade;

				if(aCoronas[i].LOScheck)
					RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
				else
					RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);

				// render corona itself
				if(aCoronas[i].texture){
					// Delegate the scale in the fog to the C implementation
					float fogscale = CoronaLogic_FogScale(Weather_Foggyness, spriteCoors.z);
					if(aCoronas[i].id == CORONA_SUN_CORE)
						spriteCoors.z = 0.95f * RwCameraGetFarClipPlane(Scene.camera);
					RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(aCoronas[i].texture));
					spriteCoors.z -= aCoronas[i].nearDist;

					if(aCoronas[i].texture == gpCoronaTexture[8]){
						// what's this?
						// Delegate the scales of the streak to the C implementation
						float wscale, hscale;
						CoronaLogic_StreakScales(aCoronas[i].someAngle, &wscale, &hscale);

						Sprite_RenderOneXLUSprite(spriteCoors.x, spriteCoors.y, spriteCoors.z,
							spritew * aCoronas[i].size * wscale,
							spriteh * aCoronas[i].size * fogscale * hscale,
							aCoronas[i].red / fogscale,
							aCoronas[i].green / fogscale,
							aCoronas[i].blue / fogscale,
							totalFade,
							recipz,
							255);
					}else{
						Sprite_RenderOneXLUSprite_Rotate_Aspect(
							spriteCoors.x, spriteCoors.y, spriteCoors.z,
							spritew * aCoronas[i].size * fogscale,
							spriteh * aCoronas[i].size * fogscale,
							aCoronas[i].red / fogscale,
							aCoronas[i].green / fogscale,
							aCoronas[i].blue / fogscale,
							totalFade,
							recipz,
							20.0f * recipz,
							255);
					}
				}

				// render flares
				if(aCoronas[i].flareType != CORONA_FLARE_NONE){
					FlareDef *flare = NULL;

					switch(aCoronas[i].flareType){
					case CORONA_FLARE_SUN: flare = SunFlareDef; break;
					case CORONA_FLARE_HEADLIGHTS: flare = HeadLightsFlareDef; break;
					default: assert(0);
					}

					for(; flare->texture; flare++){
						RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(gpCoronaTexture[flare->texture + 4]));
						Sprite_RenderOneXLUSprite(
							(spriteCoors.x - (screenw/2)) * flare->position + (screenw/2),
							(spriteCoors.y - (screenh/2)) * flare->position + (screenh/2),
							spriteCoors.z,
							4.0f*flare->size * spritew/spriteh,
							4.0f*flare->size,
							(flare->red * aCoronas[i].red)>>8,
							(flare->green * aCoronas[i].green)>>8,
							(flare->blue * aCoronas[i].blue)>>8,
							(totalFade * flare->alpha)>>8,
							recipz, 255);
					}
				}
			}
		}
	}

	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);

	// streaks
	for(i = 0; i < NUMCORONAS; i++){
		if(aCoronas[i].id == 0 || !aCoronas[i].drawStreak)
			continue;

		for(j = 0; j < 5; j++){
			int alpha1, alpha2;

			if(!aCoronas[i].hasValue[j] || !aCoronas[i].hasValue[j+1])
				continue;

			alpha1 = (float)(6 - j) / 6 * 128;
			alpha2 = (float)(6 - (j+1)) / 6 * 128;

			RwIm2DVertexSetScreenX(&vertexbufferX[0], aCoronas[i].prevX[j]);
			RwIm2DVertexSetScreenY(&vertexbufferX[0], aCoronas[i].prevY[j]);
			RwIm2DVertexSetIntRGBA(&vertexbufferX[0], aCoronas[i].prevRed[j] * alpha1 / 256, aCoronas[i].prevGreen[j] * alpha1 / 256, aCoronas[i].prevBlue[j] * alpha1 / 256, 255);
			RwIm2DVertexSetScreenX(&vertexbufferX[1], aCoronas[i].prevX[j+1]);
			RwIm2DVertexSetScreenY(&vertexbufferX[1], aCoronas[i].prevY[j+1]);
			RwIm2DVertexSetIntRGBA(&vertexbufferX[1], aCoronas[i].prevRed[j+1] * alpha2 / 256, aCoronas[i].prevGreen[j+1] * alpha2 / 256, aCoronas[i].prevBlue[j+1] * alpha2 / 256, 255);

#ifdef FIX_BUGS
			RwIm2DVertexSetScreenZ(&vertexbufferX[0], RwIm2DGetNearScreenZ());
			RwIm2DVertexSetCameraZ(&vertexbufferX[0], RwCameraGetNearClipPlane(Scene.camera));
			RwIm2DVertexSetRecipCameraZ(&vertexbufferX[0], 1.0f/RwCameraGetNearClipPlane(Scene.camera));
			RwIm2DVertexSetScreenZ(&vertexbufferX[1], RwIm2DGetNearScreenZ());
			RwIm2DVertexSetCameraZ(&vertexbufferX[1], RwCameraGetNearClipPlane(Scene.camera));
			RwIm2DVertexSetRecipCameraZ(&vertexbufferX[1], 1.0f/RwCameraGetNearClipPlane(Scene.camera));
#endif

			RwIm2DRenderLine(vertexbufferX, 2, 0, 1);
		}
	}

	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);

	POP_RENDERGROUP();
}

// Submits a textured quad with the four corners given, in the order top left, top right, bottom left, bottom right
static void
RenderQuad(const CVector *corners, int red, int green, int blue, int alpha)
{
	RwIm3DVertex vertices[4];
	RwImVertexIndex indices[6] = { 0, 1, 2, 2, 1, 3 };
	int vertex;

	for(vertex = 0; vertex < 4; vertex++){
		RwIm3DVertexSetPos(&vertices[vertex], corners[vertex].x, corners[vertex].y, corners[vertex].z);
		RwIm3DVertexSetRGBA(&vertices[vertex], red, green, blue, alpha);
	}
	RwIm3DVertexSetU(&vertices[0], 0.0f); RwIm3DVertexSetV(&vertices[0], 0.0f);
	RwIm3DVertexSetU(&vertices[1], 1.0f); RwIm3DVertexSetV(&vertices[1], 0.0f);
	RwIm3DVertexSetU(&vertices[2], 0.0f); RwIm3DVertexSetV(&vertices[2], 1.0f);
	RwIm3DVertexSetU(&vertices[3], 1.0f); RwIm3DVertexSetV(&vertices[3], 1.0f);
	if(RwIm3DTransform(vertices, 4, NULL, rwIM3D_VERTEXUV)){
		RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, indices, 6);
		RwIm3DEnd();
	}
}

// The corners of a quad centred on pos spanning horizontal and vertical
static void
QuadCorners(CVector *corners, CVector pos, CVector horizontal, CVector vertical)
{
	corners[0] = VAdd(VSub(pos, horizontal), vertical);
	corners[1] = VAdd(VAdd(pos, horizontal), vertical);
	corners[2] = VSub(VSub(pos, horizontal), vertical);
	corners[3] = VSub(VAdd(pos, horizontal), vertical);
}

// Draws one corona as camera-facing geometry for the environment map camera, false if it was skipped
static void
RenderCoronaForEnvMap(const CRegisteredCorona *corona, RwCamera *camera,
	CVector cameraPos, CVector cameraForward, CVector cameraRight, CVector cameraUp)
{
	CVector coronaPos, toCorona, corners[4];
	float coronaDepth, cameraDepth, fadeDistance, distanceFade, widthScale, heightScale;
	int alpha, fogRGB[3];

	// Reposition sun coronas from the reflection camera because they represent a direction
	coronaPos = corona->coors;
	if(corona->id == CORONA_SUN_CORE || corona->id == CORONA_SUN_CORONA)
		coronaPos = VAdd(cameraPos, VScale(SunDir(), 150.0f));
	toCorona = VSub(coronaPos, cameraPos);
	coronaDepth = VDot(toCorona, cameraForward);
	// Apply the regular sprite pass's small depth bias toward the camera
	coronaPos = VSub(coronaPos, VScale(cameraForward, corona->nearDist));
	cameraDepth = coronaDepth - corona->nearDist;
	// Reject coronas outside the auxiliary camera's depth range
	if(cameraDepth <= RwCameraGetNearClipPlane(camera) || cameraDepth >= corona->drawDist ||
	   cameraDepth >= RwCameraGetFarClipPlane(camera))
		return;

	// Apply camera-distance fade and the close-range suppression used by long-distance lights
	fadeDistance = corona->drawDist*0.5f;
	distanceFade = coronaDepth < fadeDistance ? 1.0f :
		1.0f - (coronaDepth-fadeDistance)/fadeDistance;
	if(corona->useNearDist){
		float coronaDistance = VMag(toCorona);
		if(coronaDistance < 35.0f)
			return;
		if(coronaDistance < 50.0f)
			distanceFade *= (coronaDistance-35.0f)/15.0f;
	}
	// Delegate the alpha of the reflected corona to the C implementation
	alpha = CoronaLogic_ReflectionAlpha(corona->fadeAlpha, distanceFade);
	if(alpha <= 0)
		return;

	// Delegate the fog tint and the shape of the reflected corona to the C implementation
	CoronaLogic_ReflectionFog(Weather_Foggyness, coronaDepth, corona->red, corona->green, corona->blue,
		corona->texture == gpCoronaTexture[8], corona->someAngle, fogRGB, &widthScale, &heightScale);
	// Scale the textured quad with distance and preserve the elongated streak sprite proportions
	QuadCorners(corners, coronaPos, VScale(cameraRight, corona->size*widthScale), VScale(cameraUp, corona->size*heightScale));
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(corona->texture));
	RenderQuad(corners, fogRGB[0], fogRGB[1], fogRGB[2], alpha);
}

static void
RenderEnvMapOnlyCorona(const CRegisteredCorona *corona, RwCamera *camera,
	CVector cameraPos, CVector cameraForward, CVector cameraRight, CVector cameraUp)
{
	// Skip invalid and expired reflection-only corona records
	if(!corona || corona->id == 0 || corona->fadeAlpha == 0 || corona->texture == NULL || corona->drawDist <= 0.0f)
		return;
	RenderCoronaForEnvMap(corona, camera, cameraPos, cameraForward, cameraRight, cameraUp);
}

void
Coronas_RenderForEnvMap(RwCamera *camera)
{
	RwMatrix *cameraMatrix;
	CVector cameraPos, cameraForward, cameraRight, cameraUp;
	int i, j;

	// Skip reflection rendering when there is no active camera frame
	if(camera == NULL || RwCameraGetFrame(camera) == NULL)
		return;

	// Read the auxiliary camera basis for world-facing corona quads
	cameraMatrix = RwFrameGetMatrix(RwCameraGetFrame(camera));
	// Skip rendering if the auxiliary camera frame has no matrix
	if(cameraMatrix == NULL)
		return;
	cameraPos = V3(cameraMatrix->pos.x, cameraMatrix->pos.y, cameraMatrix->pos.z);
	cameraForward = V3(cameraMatrix->at.x, cameraMatrix->at.y, cameraMatrix->at.z);
	cameraRight = V3(cameraMatrix->right.x, cameraMatrix->right.y, cameraMatrix->right.z);
	cameraUp = V3(cameraMatrix->up.x, cameraMatrix->up.y, cameraMatrix->up.z);
	VNormalise(&cameraForward);
	VNormalise(&cameraRight);
	VNormalise(&cameraUp);

	// Set additive, depth-tested state for textured light billboards
	PUSH_RENDERGROUP("CCoronas::RenderForEnvMap");
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);

	// Draw active corona textures as camera-facing geometry without touching their histories
	for(i = 0; i < NUMCORONAS; i++){
		bool replacedByEnvMapCorona = false;

		// Skip empty, fully faded, or textureless corona slots
		if(aCoronas[i].id == 0 || aCoronas[i].fadeAlpha == 0 || aCoronas[i].texture == NULL)
			continue;
		for(j = 0; j < NumEnvMapCoronas; j++)
			if(aEnvMapCoronas[j].id == aCoronas[i].id){
				replacedByEnvMapCorona = true;
				break;
			}
		if(replacedByEnvMapCorona)
			continue;

		RenderCoronaForEnvMap(&aCoronas[i], camera, cameraPos, cameraForward, cameraRight, cameraUp);
	}
	// Draw lights visible only to the reflection camera without changing main corona history
	for(i = 0; i < NumEnvMapCoronas; i++)
		RenderEnvMapOnlyCorona(&aEnvMapCoronas[i], camera, cameraPos, cameraForward, cameraRight, cameraUp);

	// Restore standard state after the auxiliary corona pass
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
	RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLBACK);
	POP_RENDERGROUP();
}

// Draws the wet-road reflection of one corona for the environment map camera
static void
RenderWetReflectionForEnvMap(const CRegisteredCorona *corona, RwCamera *camera,
	CVector cameraPos, CVector cameraForward, CVector cameraRight)
{
	CVector reflectionPos, towardCamera, corners[4];
	float groundZ, depth, drawDist, halfWidth, halfLength;
	int intensity, wetRGB[3];

	groundZ = corona->coors.z - corona->heightAboveRoad;
	if(groundZ > cameraPos.z)
		return;

	// Fade the ground reflection by height, wetness, and auxiliary-camera depth
	reflectionPos = V3(corona->coors.x, corona->coors.y, groundZ + 0.02f);
	depth = VDot(VSub(reflectionPos, cameraPos), cameraForward);
	drawDist = CoronaLogic_ReflectionDrawDist(corona->drawDist);
	if(depth <= RwCameraGetNearClipPlane(camera) || depth >= drawDist || depth >= RwCameraGetFarClipPlane(camera))
		return;

	// Delegate the faded colour and the size of the road reflection to the C implementation
	intensity = CoronaLogic_WetReflection(depth, drawDist, corona->heightAboveRoad, Weather_WetRoads, corona->red, corona->green, corona->blue, corona->size, wetRGB, &halfWidth, &halfLength);
	if(intensity <= 0 || (wetRGB[0] == 0 && wetRGB[1] == 0 && wetRGB[2] == 0))
		return;

	// Shape the reflected light streak along the ground toward the camera
	towardCamera = V3(cameraPos.x-reflectionPos.x, cameraPos.y-reflectionPos.y, 0.0f);
	if(VMagSqr(towardCamera) < 0.0001f)
		towardCamera = V3(-cameraForward.x, -cameraForward.y, 0.0f);
	if(VMagSqr(towardCamera) < 0.0001f)
		towardCamera = V3(0.0f, 1.0f, 0.0f);
	VNormalise(&towardCamera);
	QuadCorners(corners, reflectionPos, VScale(cameraRight, halfWidth), VScale(towardCamera, halfLength));
	RenderQuad(corners, wetRGB[0], wetRGB[1], wetRGB[2], 255);
}

void
Coronas_RenderReflectionsForEnvMap(RwCamera *camera)
{
	RwMatrix *cameraMatrix;
	CVector cameraPos, cameraForward, cameraRight;
	int i;

	// Skip wet-road light reflections when the weather or reflection camera is unavailable
	if(Weather_WetRoads <= 0.0f || gpCoronaTexture[3] == NULL || camera == NULL || RwCameraGetFrame(camera) == NULL)
		return;

	// Read the reflection camera basis for ground-aligned light streaks
	cameraMatrix = RwFrameGetMatrix(RwCameraGetFrame(camera));
	if(cameraMatrix == NULL)
		return;
	cameraPos = V3(cameraMatrix->pos.x, cameraMatrix->pos.y, cameraMatrix->pos.z);
	cameraForward = V3(cameraMatrix->at.x, cameraMatrix->at.y, cameraMatrix->at.z);
	cameraRight = V3(cameraMatrix->right.x, cameraMatrix->right.y, cameraMatrix->right.z);
	VNormalise(&cameraForward);
	cameraRight.z = 0.0f;
	if(VMagSqr(cameraRight) < 0.0001f)
		cameraRight = V3(1.0f, 0.0f, 0.0f);
	else
		VNormalise(&cameraRight);

	// Set additive depth-tested state for light reflections on wet ground
	PUSH_RENDERGROUP("CCoronas::RenderReflectionsForEnvMap");
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(gpCoronaTexture[3]));

	// Draw cached wet-road reflections without repeating collision queries or changing corona state
	for(i = 0; i < NUMCORONAS; i++){
		if(aCoronas[i].id == 0 || aCoronas[i].reflection == CORONA_REFLECTION_OFF || !aCoronas[i].renderReflection ||
		   aCoronas[i].heightAboveRoad >= 20.0f || (aCoronas[i].fadeAlpha == 0 && aCoronas[i].alpha == 0))
			continue;
		RenderWetReflectionForEnvMap(&aCoronas[i], camera, cameraPos, cameraForward, cameraRight);
	}
	// Reflect wet-road coronas that were registered only for the environment camera
	for(i = 0; i < NumEnvMapCoronas; i++){
		CRegisteredCorona *corona = &aEnvMapCoronas[i];
		CColPoint point;
		CEntity *entity;

		if(corona->id == 0 || corona->reflection == CORONA_REFLECTION_OFF)
			continue;

		// Cache the reflection source height and refresh it periodically
		if(corona->renderReflection){
			if((((*Timer_GetFrameCounter()) + i) & 0xF) == 0 &&
			   World_ProcessVerticalLineP(&corona->coors, -1000.0f, &point, &entity,
					true, false, false, false, true, false, NULL))
				corona->heightAboveRoad = corona->coors.z - point.point.z;
		}else if(World_ProcessVerticalLineP(&corona->coors, -1000.0f, &point, &entity,
				true, false, false, false, true, false, NULL)){
			corona->heightAboveRoad = corona->coors.z - point.point.z;
			corona->renderReflection = true;
		}
		if(!corona->renderReflection || corona->heightAboveRoad >= 20.0f)
			continue;
		RenderWetReflectionForEnvMap(corona, camera, cameraPos, cameraForward, cameraRight);
	}

	// Restore standard state after drawing the wet-road reflections
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
	RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLBACK);
	POP_RENDERGROUP();
}

void
Coronas_RenderReflections(void)
{
	int i;
	CColPoint point;
	CEntity *entity;

	if(Weather_WetRoads > 0.0f){
		PUSH_RENDERGROUP("CCoronas::RenderReflections");

		Sprite_InitSpriteBuffer();

		RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
		RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
		RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
		RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
		RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
		RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
		RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(gpCoronaTexture[3]));

		for(i = 0; i < NUMCORONAS; i++){
			if(aCoronas[i].id == 0 ||
			   aCoronas[i].fadeAlpha == 0 && aCoronas[i].alpha == 0 ||
			   aCoronas[i].reflection == 0)
				continue;

			// check if we want a reflection on this corona
			if(aCoronas[i].renderReflection){
				if((((*Timer_GetFrameCounter()) + i) & 0xF) == 0 &&
				   World_ProcessVerticalLineP(&aCoronas[i].coors, -1000.0f, &point, &entity, true, false, false, false, true, false, NULL))
					aCoronas[i].heightAboveRoad = aCoronas[i].coors.z - point.point.z;
			}else{
				if(World_ProcessVerticalLineP(&aCoronas[i].coors, -1000.0f, &point, &entity, true, false, false, false, true, false, NULL)){
					aCoronas[i].heightAboveRoad = aCoronas[i].coors.z - point.point.z;
					aCoronas[i].renderReflection = true;
				}
			}

			// Don't draw if reflection is too high
			if(aCoronas[i].renderReflection && aCoronas[i].heightAboveRoad < 20.0f){
				CVector coors, spriteCoors;
				float spritew, spriteh;

				// don't draw if camera is below road
				if(aCoronas[i].coors.z - aCoronas[i].heightAboveRoad > Camera_GetPositionPtr()->z)
					continue;

				coors = aCoronas[i].coors;
				coors.z -= 2.0f*aCoronas[i].heightAboveRoad;

				if(CalcScreenCoors(&coors, &spriteCoors, &spritew, &spriteh, true)) {
					// Delegate the draw distance to the C implementation
					float drawDist = CoronaLogic_ReflectionDrawDist(aCoronas[i].drawDist);
					if(spriteCoors.z < drawDist){
						float fadeDistance = drawDist / 2.0f;
						float distanceFade = spriteCoors.z < fadeDistance ? 1.0f : 1.0f - (spriteCoors.z - fadeDistance)/fadeDistance;
						float recipz, heightFade;
						int intensity;
						// Delegate the limit to the C implementation
						distanceFade = General_ClampFloat(distanceFade, 0.0f, 1.0f);
						recipz = 1.0f/RwCameraGetNearClipPlane(Scene.camera);
						heightFade = (20.0f - aCoronas[i].heightAboveRoad)/20.0f;
						intensity = distanceFade*heightFade * 230.0 * Weather_WetRoads;

						Sprite_RenderBufferedOneXLUSprite(
#ifdef FIX_BUGS
							spriteCoors.x, spriteCoors.y, spriteCoors.z,
#else
							spriteCoors.x, spriteCoors.y, RwIm2DGetNearScreenZ(),
#endif
							spritew * aCoronas[i].size * 0.75f,
							spriteh * aCoronas[i].size * 2.0f,
							(intensity * aCoronas[i].red)>>8,
							(intensity * aCoronas[i].green)>>8,
							(intensity * aCoronas[i].blue)>>8,
							255,
							recipz,
							255);
					}
				}
			}
		}
		Sprite_FlushSpriteBuffer();

		RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
		RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
		RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
		RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
		RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);

		POP_RENDERGROUP();
	}else{
		for(i = 0; i < NUMCORONAS; i++)
			aCoronas[i].renderReflection = false;
	}
}

void
Coronas_RenderSunReflection(void)
{
	// Anchor the reflected sun streak to the active environment camera during capture
	CVector reflectionCameraPosition = *Camera_GetPositionPtr();
	float sunZDir;
#if defined(LIBRW) && defined(EXTENDED_PIPELINES)
	if(CustomPipes_IsRenderingEnvMap() && CustomPipes_GetEnvMapCam() != NULL){
		RwCamera *effectCamera = CustomPipes_GetEnvMapCam();
		RwFrame *effectFrame = RwCameraGetFrame(effectCamera);
		if(effectFrame && RwFrameGetMatrix(effectFrame)){
			RwV3d *p = &RwFrameGetMatrix(effectFrame)->pos;
			reflectionCameraPosition = V3(p->x, p->y, p->z);
		}
	}
#endif
	sunZDir = TimeCycle_GetSunDirection()->z;
	if(sunZDir > -0.05f){
		// Delegate the intensity of the reflection to the C implementation
		float intensity = CoronaLogic_SunReflectionIntensity(sunZDir, Weather_CloudCoverage, Weather_Foggyness, Weather_Wind);
		if(intensity > 0.0f){
			int r = (TimeCycle_GetSunCoreRed() + TimeCycle_GetSunCoronaRed())*intensity*0.25f;
			int g = (TimeCycle_GetSunCoreGreen() + TimeCycle_GetSunCoronaGreen())*intensity*0.25f;
			int b = (TimeCycle_GetSunCoreBlue() + TimeCycle_GetSunCoronaBlue())*intensity*0.25f;
			CVector sunPos, sunDir;
			int i;

			// Position the reflection streak relative to the camera rendering this pass
			sunPos = VAdd(VScale(SunDir(), 40.0f), reflectionCameraPosition);
			sunPos.z = 0.5f*Weather_Wind + 6.1f;
			sunDir = SunDir();
			sunDir.z = 0.0;
			VNormalise(&sunDir);

			TempBufferIndicesStored = 6;
			TempBufferRenderIndexList[0] = 2;
			TempBufferRenderIndexList[1] = 1;
			TempBufferRenderIndexList[2] = 0;
			TempBufferRenderIndexList[3] = 2;
			TempBufferRenderIndexList[4] = 3;
			TempBufferRenderIndexList[5] = 1;

			// 60 unit square in sun direction
			TempBufferVerticesStored = 4;
			RwIm3DVertexSetRGBA(&TempBufferRenderVertices[0], r, g, b, 255);
			RwIm3DVertexSetPos(&TempBufferRenderVertices[0],
				sunPos.x + 30.0f*sunDir.y,
				sunPos.y - 30.0f*sunDir.x,
				sunPos.z);
			RwIm3DVertexSetRGBA(&TempBufferRenderVertices[1], r, g, b, 255);
			RwIm3DVertexSetPos(&TempBufferRenderVertices[1],
				sunPos.x - 30.0f*sunDir.y,
				sunPos.y + 30.0f*sunDir.x,
				sunPos.z);
			RwIm3DVertexSetRGBA(&TempBufferRenderVertices[2], r, g, b, 255);
			RwIm3DVertexSetPos(&TempBufferRenderVertices[2],
				sunPos.x + 60.0f*sunDir.x + 30.0f*sunDir.y,
				sunPos.y + 60.0f*sunDir.y - 30.0f*sunDir.x,
				sunPos.z);
			RwIm3DVertexSetRGBA(&TempBufferRenderVertices[3], r, g, b, 255);
			RwIm3DVertexSetPos(&TempBufferRenderVertices[3],
				sunPos.x + 60.0f*sunDir.x - 30.0f*sunDir.y,
				sunPos.y + 60.0f*sunDir.y + 30.0f*sunDir.x,
				sunPos.z);

			RwIm3DVertexSetU(&TempBufferRenderVertices[0], 0.0f);
			RwIm3DVertexSetV(&TempBufferRenderVertices[0], 1.0f);
			RwIm3DVertexSetU(&TempBufferRenderVertices[1], 1.0f);
			RwIm3DVertexSetV(&TempBufferRenderVertices[1], 1.0f);
			RwIm3DVertexSetU(&TempBufferRenderVertices[2], 0.0f);
			RwIm3DVertexSetV(&TempBufferRenderVertices[2], 0.5f);
			RwIm3DVertexSetU(&TempBufferRenderVertices[3], 1.0f);
			RwIm3DVertexSetV(&TempBufferRenderVertices[3], 0.5f);

			for(i = 0; i < 20; i++){
				float fwdLen, sideLen;

				TempBufferRenderIndexList[TempBufferIndicesStored + 0] = TempBufferVerticesStored;
				TempBufferRenderIndexList[TempBufferIndicesStored + 1] = TempBufferVerticesStored-1;
				TempBufferRenderIndexList[TempBufferIndicesStored + 2] = TempBufferVerticesStored-2;
				TempBufferRenderIndexList[TempBufferIndicesStored + 3] = TempBufferVerticesStored;
				TempBufferRenderIndexList[TempBufferIndicesStored + 4] = TempBufferVerticesStored+1;
				TempBufferRenderIndexList[TempBufferIndicesStored + 5] = TempBufferVerticesStored-1;
				TempBufferIndicesStored += 6;

				// What a weird way to do it...
				// Delegate the size of the segment to the C implementation
				CoronaLogic_SunReflectionSegment(i, (*Timer_GetTimeInMilliseconds()), &fwdLen, &sideLen);

				RwIm3DVertexSetRGBA(&TempBufferRenderVertices[TempBufferVerticesStored+0], r, g, b, 255);
				RwIm3DVertexSetPos(&TempBufferRenderVertices[TempBufferVerticesStored+0],
					sunPos.x + fwdLen*sunDir.x + sideLen*sunDir.y,
					sunPos.y + fwdLen*sunDir.y - sideLen*sunDir.x,
					sunPos.z);

				RwIm3DVertexSetRGBA(&TempBufferRenderVertices[TempBufferVerticesStored+1], r, g, b, 255);
				RwIm3DVertexSetPos(&TempBufferRenderVertices[TempBufferVerticesStored+1],
					sunPos.x + fwdLen*sunDir.x - sideLen*sunDir.y,
					sunPos.y + fwdLen*sunDir.y + sideLen*sunDir.x,
					sunPos.z);

				RwIm3DVertexSetU(&TempBufferRenderVertices[TempBufferVerticesStored+0], 0.0f);
				RwIm3DVertexSetV(&TempBufferRenderVertices[TempBufferVerticesStored+0], 0.5f);
				RwIm3DVertexSetU(&TempBufferRenderVertices[TempBufferVerticesStored+1], 1.0f);
				RwIm3DVertexSetV(&TempBufferRenderVertices[TempBufferVerticesStored+1], 0.5f);
				TempBufferVerticesStored += 2;
			}


			RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
			RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
			RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
			RwRenderStateSet(rwRENDERSTATEFOGTYPE, (void*)rwFOGTYPELINEAR);
			RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
			RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
			RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
			RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(gpCoronaTexture[4]));
			if(RwIm3DTransform(TempBufferRenderVertices, TempBufferVerticesStored, NULL, rwIM3D_VERTEXUV)){
				RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, TempBufferRenderIndexList, TempBufferIndicesStored);
				RwIm3DEnd();
			}
			RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
			RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
			RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
			RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
			RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
			RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
			TempBufferVerticesStored = 0;
			TempBufferIndicesStored = 0;
		}
	}
}

void
Coronas_DoSunAndMoon(void)
{
	// yeah, moon is done somewhere else....

	CVector sunCoors = VAdd(VScale(SunDir(), 150.0f), *Camera_GetPositionPtr());
	CVector spriteCoors;
	float spritew, spriteh;

	if(TimeCycle_GetSunDirection()->z > -0.2f){
		float size = ((General_GetRandomNumber()&0xFF) * 0.005f + 10.0f) * TimeCycle_GetSunSize();
		Coronas_RegisterCoronaType(CORONA_SUN_CORE,
			TimeCycle_GetSunCoreRed(), TimeCycle_GetSunCoreGreen(), TimeCycle_GetSunCoreBlue(),
			255, &sunCoors, size,
			999999.88f, CORONA_TYPE_STAR, CORONA_FLARE_NONE, CORONA_REFLECTION_OFF, CORONA_LOSCHECK_OFF, CORONA_STREAK_OFF, 0.0f);

		if(TimeCycle_GetSunDirection()->z > 0.0f && !Game_IsInInterior())
			Coronas_RegisterCoronaType(CORONA_SUN_CORONA,
				TimeCycle_GetSunCoronaRed(), TimeCycle_GetSunCoronaGreen(), TimeCycle_GetSunCoronaBlue(),
				255, &sunCoors, 25.0f * TimeCycle_GetSunSize(),
				999999.88f, CORONA_TYPE_STAR, CORONA_FLARE_SUN, CORONA_REFLECTION_OFF, CORONA_LOSCHECK_ON, CORONA_STREAK_OFF, 0.0f);
	}

	if(CalcScreenCoors(&sunCoors, &spriteCoors, &spritew, &spriteh, true)) {
		Coronas_SunScreenX = spriteCoors.x;
		Coronas_SunScreenY = spriteCoors.y;
	}else{
		Coronas_SunScreenX = 1000000.0f;
		Coronas_SunScreenY = 1000000.0f;
	}
}

static void
RegisteredCorona_Update(CRegisteredCorona *self)
{
	bool blocked, visible;

	// The line of sight and cloud test, evaluated only when it is needed as before
	blocked = self->LOScheck &&
	   (Coronas_SunBlockedByClouds && self->id == CORONA_SUN_CORONA ||
	    !World_GetIsLineOfSightClearP(&self->coors, Camera_GetPositionPtr(), true, false, false, false, false, false, false));

	// The fade itself is done in C
	visible = CoronaLogic_UpdateFade(&self->alpha, &self->fadeAlpha, self->registeredThisFrame, blocked, self->offScreen, Coronas_bChangeBrightnessImmediately, (*Timer_GetTimeStep()));

	// darken scene when the sun is visible
	if(visible && self->id == CORONA_SUN_CORONA)
		// Delegate the drop of the brightness to the C implementation
		Coronas_LightsMult = CoronaLogic_LightsMultDrop(Coronas_LightsMult, (*Timer_GetTimeStep()));

	// remove if invisible
	if(self->fadeAlpha == 0 && !self->firstUpdate)
		self->id = 0;
	self->firstUpdate = false;
	self->registeredThisFrame = false;
}

// Whether a 2D effect light is on and whether it flickers this frame, as in CEntity::ProcessLightsForEntity
static void
LightState(const C2dEffect *effect, uint16 randomSeed, uint32 flashTimer1, uint32 flashTimer2, uint32 flashTimer3, bool *pLightOn, bool *pLightFlickering)
{
	bool lightOn = false;
	bool lightFlickering = false;

	switch(effect->light.lightType){
	case LIGHT_ON:
		lightOn = true;
		break;
	case LIGHT_ON_NIGHT:
		if(Clock_GetHours() > 18 || Clock_GetHours() < 7)
			lightOn = true;
		break;
	case LIGHT_FLICKER:
		if(((*Timer_GetTimeInMilliseconds()) ^ randomSeed) & 0x60)
			lightOn = true;
		else
			lightFlickering = true;
		if(((*Timer_GetTimeInMilliseconds())>>11 ^ randomSeed) & 3)
			lightOn = true;
		break;
	case LIGHT_FLICKER_NIGHT:
		if(Clock_GetHours() > 18 || Clock_GetHours() < 7 || Weather_WetRoads > 0.5f){
			if(((*Timer_GetTimeInMilliseconds()) ^ randomSeed) & 0x60)
				lightOn = true;
			else
				lightFlickering = true;
			if(((*Timer_GetTimeInMilliseconds())>>11 ^ randomSeed) & 3)
				lightOn = true;
		}
		break;
	case LIGHT_FLASH1:
		if(((*Timer_GetTimeInMilliseconds()) + flashTimer1) & 0x200)
			lightOn = true;
		break;
	case LIGHT_FLASH1_NIGHT:
		if(Clock_GetHours() > 18 || Clock_GetHours() < 7)
			if(((*Timer_GetTimeInMilliseconds()) + flashTimer1) & 0x200)
				lightOn = true;
		break;
	case LIGHT_FLASH2:
		if(((*Timer_GetTimeInMilliseconds()) + flashTimer2) & 0x400)
			lightOn = true;
		break;
	case LIGHT_FLASH2_NIGHT:
		if(Clock_GetHours() > 18 || Clock_GetHours() < 7)
			if(((*Timer_GetTimeInMilliseconds()) + flashTimer2) & 0x400)
				lightOn = true;
		break;
	case LIGHT_FLASH3:
		if(((*Timer_GetTimeInMilliseconds()) + flashTimer3) & 0x800)
			lightOn = true;
		break;
	case LIGHT_FLASH3_NIGHT:
		if(Clock_GetHours() > 18 || Clock_GetHours() < 7)
			if(((*Timer_GetTimeInMilliseconds()) + flashTimer3) & 0x800)
				lightOn = true;
		break;
	case LIGHT_RANDOM_FLICKER:
		if(randomSeed > 16)
			lightOn = true;
		else{
			if(((*Timer_GetTimeInMilliseconds()) ^ randomSeed*8) & 0x60)
				lightOn = true;
			else
				lightFlickering = true;
			if(((*Timer_GetTimeInMilliseconds())>>11 ^ randomSeed*8) & 3)
				lightOn = true;
		}
		break;
	case LIGHT_RANDOM_FLICKER_NIGHT:
		if(Clock_GetHours() > 18 || Clock_GetHours() < 7){
			if(randomSeed > 16)
				lightOn = true;
			else{
				if(((*Timer_GetTimeInMilliseconds()) ^ randomSeed*8) & 0x60)
					lightOn = true;
				else
					lightFlickering = true;
				if(((*Timer_GetTimeInMilliseconds())>>11 ^ randomSeed*8) & 3)
					lightOn = true;
			}
		}
		break;
	case LIGHT_BRIDGE_FLASH1:
		if(Bridge_ShouldLightsBeFlashing() && (*Timer_GetTimeInMilliseconds()) & 0x200)
			lightOn = true;
		break;
	case LIGHT_BRIDGE_FLASH2:
		if(Bridge_ShouldLightsBeFlashing() && ((*Timer_GetTimeInMilliseconds()) & 0x1FF) < 60)
			lightOn = true;
		break;
	}
	*pLightOn = lightOn;
	*pLightFlickering = lightFlickering;
}

// The point and fog lights of a 2D effect light, as in CEntity::ProcessLightsForEntity
static void
AddEffectPointLights(const C2dEffect *effect, CVector pos, bool lightOn)
{
	bool alreadyProcessedFog = false;
	CVector zero = V3(0.0f, 0.0f, 0.0f);

	if(effect->light.range != 0.0f && lightOn){
		if(effect->col.r == 0 && effect->col.g == 0 && effect->col.b == 0){
			PointLights_AddLightLegacy(POINTLIGHTS_LIGHT_POINT,
				pos, zero,
				effect->light.range,
				0.0f, 0.0f, 0.0f,
				POINTLIGHTS_FOG_NONE, true);
		}else{
			PointLights_AddLightLegacy(POINTLIGHTS_LIGHT_POINT,
				pos, zero,
				effect->light.range,
				effect->col.r*TimeCycle_GetSpriteBrightness()/255.0f,
				effect->col.g*TimeCycle_GetSpriteBrightness()/255.0f,
				effect->col.b*TimeCycle_GetSpriteBrightness()/255.0f,
				(effect->light.flags & LIGHTFLAG_FOG) >> 1,
				true);
			alreadyProcessedFog = true;
		}
	}

	if(!alreadyProcessedFog){
		if(effect->light.flags & LIGHTFLAG_FOG_ALWAYS){
			PointLights_AddLightLegacy(POINTLIGHTS_LIGHT_FOGONLY_ALWAYS,
				pos, zero,
				0.0f,
				effect->col.r/255.0f, effect->col.g/255.0f, effect->col.b/255.0f,
				POINTLIGHTS_FOG_ALWAYS, true);
		}else if(effect->light.flags & LIGHTFLAG_FOG_NORMAL && lightOn && effect->light.range == 0.0f){
			PointLights_AddLightLegacy(POINTLIGHTS_LIGHT_FOGONLY,
				pos, zero,
				0.0f,
				effect->col.r/255.0f, effect->col.g/255.0f, effect->col.b/255.0f,
				POINTLIGHTS_FOG_NORMAL, true);
		}
	}
}

void
Entity_ProcessLightsForEntity(CEntity *e)
{
	int i, n;
	C2dEffect *effect;
	CVector pos;
	bool lightOn, lightFlickering;
	uint32 flashTimer1, flashTimer2, flashTimer3;
	void *mi;

	if(ENT(e)->bRenderDamaged || !ENT(e)->bIsVisible || MAT(e)->uz < 0.96f)
		return;

	flashTimer1 = 0;
	flashTimer2 = 0;
	flashTimer3 = 0;

	mi = ModelRegistry_Get(ENT(e)->m_modelIndex);
	n = *ModelRegistry_EffectCount(mi);
	for(i = 0; i < n; i++, flashTimer1 += 0x80, flashTimer2 += 0x100, flashTimer3 += 0x200){
		effect = (C2dEffect*)ModelRegistry_GetEffect(mi, i);

		switch(effect->type){
		case EFFECT_LIGHT:
			pos = MatTimesVec(MAT(e), V3(effect->pos.x, effect->pos.y, effect->pos.z));

			LightState(effect, ENT(e)->m_randomSeed, flashTimer1, flashTimer2, flashTimer3, &lightOn, &lightFlickering);

			if(effect->light.flags & LIGHTFLAG_HIDE_OBJECT){
				if(lightOn)
					ENT(e)->bDoNotRender = false;
				else
					ENT(e)->bDoNotRender = true;
				return;
			}

			// Corona
			if(lightOn)
				Coronas_RegisterCoronaTexNear((uintptr)e + i,
					effect->col.r, effect->col.g, effect->col.b, 255,
					&pos, effect->light.size, effect->light.dist,
					(RwTexture*)effect->light.corona, effect->light.flareType, effect->light.roadReflection,
					effect->light.flags&LIGHTFLAG_LOSCHECK, CORONA_STREAK_OFF, 0.0f,
					!!(effect->light.flags&LIGHTFLAG_LONG_DIST), 1.5f);
			else if(lightFlickering)
				Coronas_RegisterCoronaTexNear((uintptr)e + i,
					0, 0, 0, 255,
					&pos, effect->light.size, effect->light.dist,
					(RwTexture*)effect->light.corona, effect->light.flareType, effect->light.roadReflection,
					effect->light.flags&LIGHTFLAG_LOSCHECK, CORONA_STREAK_OFF, 0.0f,
					!!(effect->light.flags&LIGHTFLAG_LONG_DIST), 1.5f);

			// Pointlight
			AddEffectPointLights(effect, pos, lightOn);

			// Light shadow
			if(effect->light.shadowSize != 0.0f){
				if(lightOn){
					Shadows_StoreStaticShadow((uintptr)e + i, SHADOWTYPE_ADDITIVE,
						(RwTexture*)effect->light.shadow, &pos,
						effect->light.shadowSize, 0.0f,
						0.0f, -effect->light.shadowSize,
						128,
						effect->col.r*TimeCycle_GetSpriteBrightness()*effect->light.shadowIntensity/255.0f,
						effect->col.g*TimeCycle_GetSpriteBrightness()*effect->light.shadowIntensity/255.0f,
						effect->col.b*TimeCycle_GetSpriteBrightness()*effect->light.shadowIntensity/255.0f,
						15.0f, 1.0f, 40.0f, false, 0.0f);
				}else if(lightFlickering){
					Shadows_StoreStaticShadow((uintptr)e + i, SHADOWTYPE_ADDITIVE,
						(RwTexture*)effect->light.shadow, &pos,
						effect->light.shadowSize, 0.0f,
						0.0f, -effect->light.shadowSize,
						0, 0.0f, 0.0f, 0.0f,
						15.0f, 1.0f, 40.0f, false, 0.0f);
				}
			}
			break;

		case EFFECT_SUNGLARE:
			if(Weather_SunGlare >= 0.0f){
				CVector glareDir, camDir;
				float dist, camAngle;
				CVector gpos = MatTimesVec(MAT(e), V3(effect->pos.x, effect->pos.y, effect->pos.z));
				glareDir = VSub(gpos, V3(MAT(e)->px, MAT(e)->py, MAT(e)->pz));
				VNormalise(&glareDir);
				camDir = VSub(*Camera_GetPositionPtr(), gpos);
				dist = VMag(camDir);
				camDir = VScale(camDir, 2.0f/dist);
				glareDir = VAdd(glareDir, camDir);
				VNormalise(&glareDir);
				camAngle = -VDot(glareDir, SunDir());
				if(camAngle > 0.0f){
					// Delegate the colour and the size of the glare to the C implementation
					float glareRGB[3], glareSize;
					CoronaLogic_SunGlare(camAngle, Weather_SunGlare, dist, TimeCycle_GetSunCoreRed(), TimeCycle_GetSunCoreGreen(), TimeCycle_GetSunCoreBlue(), glareRGB, &glareSize);
					gpos = VAdd(gpos, camDir);
					Coronas_RegisterCoronaType((uintptr)e + 33 + i,
						glareRGB[0],
						glareRGB[1],
						glareRGB[2],
						255,
						&gpos, glareSize, 120.0f,
						CORONA_TYPE_STAR, CORONA_FLARE_NONE,
						CORONA_REFLECTION_OFF, CORONA_LOSCHECK_OFF,
						CORONA_STREAK_OFF, 0.0f);
				}
			}
			break;
		}
	}
}

#if defined(REVC_SOFTWARE_POLYGONS) && defined(EXTENDED_PIPELINES) && defined(LIBRW)
void
Coronas_ProcessLightsForEnvMap(CEntity *entity)
{
	void *modelInfo;
	uint32 flashTimer1, flashTimer2, flashTimer3;
	int i, coronaIndex;

	// Skip entities that do not contribute their regular 2D effects
	if(!entity || ENT(entity)->bRenderDamaged || !ENT(entity)->bIsVisible || MAT(entity)->uz < 0.96f)
		return;
	modelInfo = ModelRegistry_Get(ENT(entity)->m_modelIndex);
	if(!modelInfo)
		return;

	// Match the main scene's clock and flicker phase for point and fog lights
	flashTimer1 = 0;
	flashTimer2 = 0;
	flashTimer3 = 0;
	for(i = 0; i < (*ModelRegistry_EffectCount(modelInfo)); i++, flashTimer1 += 0x80, flashTimer2 += 0x100, flashTimer3 += 0x200){
		C2dEffect *effect = (C2dEffect*)ModelRegistry_GetEffect(modelInfo, i);
		bool lightOn, lightFlickering, registeredInMainView;
		CVector pos;
		uint32 coronaId;

		if(effect->type != EFFECT_LIGHT || (effect->light.flags & LIGHTFLAG_HIDE_OBJECT))
			continue;

		// Determine whether this 2D light is active during the current frame, a flickering light counts as on
		LightState(effect, ENT(entity)->m_randomSeed, flashTimer1, flashTimer2, flashTimer3, &lightOn, &lightFlickering);
		if(!lightOn && !(effect->light.flags & LIGHTFLAG_FOG_ALWAYS))
			continue;

		// Register reflection-only point lights, fog, and corona sprites
		pos = MatTimesVec(MAT(entity), V3(effect->pos.x, effect->pos.y, effect->pos.z));
		// Keep reflection-only corona bulbs separate from the main camera's history
		coronaId = (uint32)((uintptr)entity + i);
		registeredInMainView = false;
		for(coronaIndex = 0; coronaIndex < NUMCORONAS; coronaIndex++)
			if(aCoronas[coronaIndex].id == coronaId && aCoronas[coronaIndex].registeredThisFrame){
				registeredInMainView = true;
				break;
			}
		if(lightOn && effect->light.corona && !registeredInMainView && NumEnvMapCoronas < NUMCORONAS){
			CRegisteredCorona *corona = &aEnvMapCoronas[NumEnvMapCoronas++];
			if(corona->id != coronaId){
				corona->renderReflection = false;
				corona->heightAboveRoad = 0.0f;
			}
			corona->coors = pos;
			corona->id = coronaId;
			corona->texture = (RwTexture*)effect->light.corona;
			corona->size = effect->light.size;
			corona->someAngle = 0.0f;
			corona->drawDist = effect->light.dist;
			corona->nearDist = 1.5f;
			corona->red = effect->col.r;
			corona->green = effect->col.g;
			corona->blue = effect->col.b;
			corona->fadeAlpha = 255;
			corona->reflection = effect->light.roadReflection;
			corona->useNearDist = !!(effect->light.flags & LIGHTFLAG_LONG_DIST);
		}
		// Add the point light, and standalone fog effects only when the point light did not carry them
		AddEffectPointLights(effect, pos, lightOn);
	}
}
#endif

bool *
Coronas_GetSunBlockedByCloudsPtr(void)
{
	return &Coronas_SunBlockedByClouds;
}

int
Coronas_GetMoonSize(void)
{
	return Coronas_MoonSize;
}

float
Coronas_GetSunScreenX(void)
{
	return Coronas_SunScreenX;
}

float
Coronas_GetSunScreenY(void)
{
	return Coronas_SunScreenY;
}

float
Coronas_GetLightsMult(void)
{
	return Coronas_LightsMult;
}
//- rouz edit (Claude)
