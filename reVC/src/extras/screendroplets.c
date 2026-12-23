//+ rouz edit (Claude)
// C version of screendroplets.cpp, the librw vertex buffer and shader are in screendroplets_native.cpp
#include "common.h"

#ifdef SCREEN_DROPLETS

#ifndef LIBRW
#error "Need librw for SCREEN_DROPLETS"
#endif

#include "General.h"
#include "main.h"
#include "RwHelper.h"
#include "Timer.h"
#include "Camera.h"
#include "World.h"
#include "ZoneCull.h"
#include "Weather.h"
#include "ParticleObject.h"
#include "Pad.h"
#include "PlayerInfo.h"
#include "RenderBuffer.h"
#include "postfx.h"
#include "screendroplets.h"
#ifdef REVC_SOFTWARE_POLYGONS
#include "SoftwarePolygons.h" // rouz edit (Claude)
#endif
#include <math.h>
#include <string.h>

static CVector VecSub(CVector a, CVector b) { CVector v = { a.x - b.x, a.y - b.y, a.z - b.z }; return v; }
static float VecDot(CVector a, CVector b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
// The position of a particle object, as CPlaceable::GetPosition
static CVector PObjPos(CParticleObject *pobj) { return *(CVector*)&pobj->placeable.m_matrix.px; }
//- rouz edit (Claude)

// for 640
#define MAXSIZE 15
#define MINSIZE 4

ScreenDropletsVertexUV2 ScreenDroplets_vertexBuffer[TEMPBUFFERVERTSIZE]; // rouz edit (Claude)

int ScreenDroplets_ms_initialised;
RwTexture *ScreenDroplets_ms_maskTex;
RwTexture *ScreenDroplets_ms_screenTex;

bool ScreenDroplets_ms_enabled = true;
bool ScreenDroplets_ms_movingEnabled = true;

ScreenDrop ScreenDroplets_ms_drops[SCREENDROPLETS_MAXDROPS];
int ScreenDroplets_ms_numDrops;
ScreenDropMoving ScreenDroplets_ms_dropsMoving[SCREENDROPLETS_MAXDROPSMOVING];
int ScreenDroplets_ms_numDropsMoving;

CVector ScreenDroplets_ms_prevCamUp;
CVector ScreenDroplets_ms_prevCamPos;
CVector ScreenDroplets_ms_camMoveDelta;
float ScreenDroplets_ms_camMoveDist;
CVector ScreenDroplets_ms_screenMoveDelta;
float ScreenDroplets_ms_screenMoveDist;
float ScreenDroplets_ms_camUpAngle;

int ScreenDroplets_ms_splashDuration;
CParticleObject *ScreenDroplets_ms_splashObject;

void
ScreenDroplets_Initialise(void)
{
	ScreenDroplets_Clear();
	ScreenDroplets_ms_splashDuration = -1;
	ScreenDroplets_ms_splashObject = nil;
}

// Create white circle mask for rain drops
static RwTexture*
CreateDropMask(int32 size)
{
	RwImage *img = RwImageCreate(size, size, 32);
	RwImageAllocatePixels(img);

	uint8 *pixels = RwImageGetPixels(img);
	int32 stride = RwImageGetStride(img);

	for(int y = 0; y < size; y++){
		float yf = ((y + 0.5f)/size - 0.5f)*2.0f;
		for(int x = 0; x < size; x++){
			float xf = ((x + 0.5f)/size - 0.5f)*2.0f;
			memset(&pixels[y*stride + x*4], xf*xf + yf*yf < 1.0f ? 0xFF : 0x00, 4);
		}
	}

	int32 width, height, depth, format;
	RwImageFindRasterFormat(img, rwRASTERTYPETEXTURE, &width, &height, &depth, &format);
	RwRaster *ras = RwRasterCreate(width, height, depth, format);
	RwRasterSetFromImage(ras, img);
	RwImageDestroy(img);
	return RwTextureCreate(ras);
}

void
ScreenDroplets_InitDraw(void)
{
	ScreenDroplets_ms_maskTex = CreateDropMask(64);

	//+ rouz edit (ChatGPT)
	// Allocate the GPU sampling resources only for hardware renderer targets
#ifndef REVC_SOFTWARE_POLYGONS
	ScreenDroplets_ms_screenTex = RwTextureCreate(nil);
	RwTextureSetFilterMode(ScreenDroplets_ms_screenTex, rwFILTERLINEAR);

	ScreenDropletsNative_InitDraw(); // rouz edit (Claude)
	#endif
	//- rouz edit (ChatGPT)

	ScreenDroplets_ms_initialised = 1;
}

void
ScreenDroplets_Shutdown(void)
{
	if(ScreenDroplets_ms_maskTex){
		RwTextureDestroy(ScreenDroplets_ms_maskTex);
		ScreenDroplets_ms_maskTex = nil;
	}
	if(ScreenDroplets_ms_screenTex){
		RwTextureSetRaster(ScreenDroplets_ms_screenTex, nil);
		RwTextureDestroy(ScreenDroplets_ms_screenTex);
		ScreenDroplets_ms_screenTex = nil;
	}
	// Destroy the shader and the UV2 buffers
	ScreenDropletsNative_Shutdown(); // rouz edit (Claude)
}

void
ScreenDroplets_Process(void)
{
	ScreenDroplets_ProcessCameraMovement();
	ScreenDroplets_SprayDrops();
	ScreenDroplets_ProcessMoving();
	ScreenDroplets_Fade();
}

static void
FlushBuffer(void)
{
	if(TempBufferIndicesStored){
		ScreenDropletsNative_Render(TempBufferVerticesStored, TempBufferRenderIndexList, TempBufferIndicesStored); // rouz edit (Claude)
		TempBufferVerticesStored = 0;
		TempBufferIndicesStored = 0;
	}
}

static int
StartStoring(int numIndices, int numVertices, RwImVertexIndex **indexStart) // rouz edit (Claude): the vertices are set by index in screendroplets_native.cpp
{
	int vertOffset;
	if(TempBufferIndicesStored + numIndices >= TEMPBUFFERINDEXSIZE ||
	   TempBufferVerticesStored + numVertices >= TEMPBUFFERVERTSIZE)
		FlushBuffer();
        *indexStart = &TempBufferRenderIndexList[TempBufferIndicesStored];
	vertOffset = TempBufferVerticesStored;
        TempBufferIndicesStored += numIndices;
        TempBufferVerticesStored += numVertices;
	return vertOffset;
}

void
ScreenDroplets_Render(void)
{
	//+ rouz edit (ChatGPT)
	// Capture the post-processed CPU frame before the droplets sample and modify it
#ifdef REVC_SOFTWARE_POLYGONS
	// Use the camera raster dimensions when the software path has no GPU postfx buffer
	//+ rouz edit (ChatGPT)
	// Use the complete C post-processing owner and its live shared state
	RwRaster *sampleRaster = PostFX_pBackBuffer;
	if(!sampleRaster && Scene.camera)
		sampleRaster = RwCameraGetRaster(Scene.camera);
	if(ScreenDroplets_ms_numDrops <= 0 || !sampleRaster || RwRasterGetWidth(sampleRaster) <= 0 ||
	   RwRasterGetHeight(sampleRaster) <= 0 || !SoftwarePolygons_BeginScreenTextureSampling()) // rouz edit (Claude)
		return;
	//- rouz edit (ChatGPT)
#endif
	//- rouz edit (ChatGPT)
	ScreenDrop *drop;

	DefinedState();
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(ScreenDroplets_ms_maskTex));
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, FALSE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, FALSE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);

	//+ rouz edit (ChatGPT)
#ifndef REVC_SOFTWARE_POLYGONS
	// Use the complete C post-processing owner and its live shared state
	RwTextureSetRaster(ScreenDroplets_ms_screenTex, PostFX_pBackBuffer);
	ScreenDropletsNative_BeginOverride(ScreenDroplets_ms_screenTex); // rouz edit (Claude)
#endif
	//- rouz edit (ChatGPT)

	// Enter the C shared-buffer algorithm with the original arguments
	RenderBuffer_ClearRenderBuffer();
	for(drop = &ScreenDroplets_ms_drops[0]; drop < &ScreenDroplets_ms_drops[SCREENDROPLETS_MAXDROPS]; drop++)
		if(drop->active)
			ScreenDroplets_AddToRenderList(drop);
	FlushBuffer();

	//+ rouz edit (ChatGPT)
#ifndef REVC_SOFTWARE_POLYGONS
	ScreenDropletsNative_EndOverride(); // rouz edit (Claude)
#endif
	//- rouz edit (ChatGPT)

	RwRenderStateSet(rwRENDERSTATEFOGENABLE, FALSE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, nil);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, FALSE);
}

//+ rouz edit (Claude)
// Moved from screendroplets_native.cpp
static void
ScreenDroplets_SetVertex(int i, float x, float y, float screenz, float z, float recipz, int r, int g, int b, int a, float u, float v, float u2, float v2)
{
	ScreenDropletsVertexUV2 *vert = &ScreenDroplets_vertexBuffer[i];
	RwIm2DVertexSetScreenX(&vert->vert, x);
	RwIm2DVertexSetScreenY(&vert->vert, y);
	RwIm2DVertexSetScreenZ(&vert->vert, screenz);
	RwIm2DVertexSetCameraZ(&vert->vert, z);
	RwIm2DVertexSetRecipCameraZ(&vert->vert, recipz);
	RwIm2DVertexSetIntRGBA(&vert->vert, r, g, b, a);
	RwIm2DVertexSetU(&vert->vert, u, recipz);
	RwIm2DVertexSetV(&vert->vert, v, recipz);
	vert->u2 = u2;
	vert->v2 = v2;
}
//- rouz edit (Claude)

void
ScreenDroplets_AddToRenderList(ScreenDrop *drop)
{
	static float xy[] = {
		-1.0f, -1.0f,
		-1.0f,  1.0f,
		1.0f,  1.0f,
		1.0f, -1.0f
	};
	static float uv[] = {
		0.0f, 0.0f,
		0.0f, 1.0f,
		1.0f, 1.0f,
		1.0f, 0.0f
	};

	// Resolve the source dimensions used to map droplet refraction back to the scene
	//+ rouz edit (ChatGPT)
	// Use the complete C post-processing owner and its live shared state
	RwRaster *sampleRaster = PostFX_pBackBuffer;
	if(!sampleRaster && Scene.camera)
		sampleRaster = RwCameraGetRaster(Scene.camera);
	if(!sampleRaster)
		return;
	const int sampleWidth = RwRasterGetWidth(sampleRaster);
	const int sampleHeight = RwRasterGetHeight(sampleRaster);
	if(sampleWidth <= 0 || sampleHeight <= 0)
		return;
	//- rouz edit (ChatGPT)

	int i;
	RwImVertexIndex *indices;
	int first = StartStoring(6, 4, &indices); // rouz edit (Claude)

	float scale = 0.5f*SCREEN_SCALE_X(drop->size);

	float screenz = RwIm2DGetNearScreenZ();
	float z = RwCameraGetNearClipPlane(Scene.camera);
	float recipz = 1.0f/z;

	float magSize = SCREEN_SCALE_Y(drop->magnification*(300.0f-40.0f) + 40.0f);
	float ul = drop->x - magSize;
	float vt = drop->y - magSize;
	float ur = drop->x + magSize;
	float vb = drop->y + magSize;
	ul = Max(ul, 0.0f)/sampleWidth;
	vt = Max(vt, 0.0f)/sampleHeight;
	ur = Min(ur, SCREEN_WIDTH)/sampleWidth;
	vb = Min(vb, SCREEN_HEIGHT)/sampleHeight;

	for(i = 0; i < 4; i++){
		ScreenDroplets_SetVertex(first + i, drop->x + xy[i*2]*scale, drop->y + xy[i*2+1]*scale, screenz, z, recipz,
			drop->color.r, drop->color.g, drop->color.b, drop->color.a, uv[i*2], uv[i*2+1],
			i < 2 ? ul : ur, i % 3 ? vt : vb); // rouz edit (Claude)
	}
	indices[0] = first + 0;
	indices[1] = first + 1;
	indices[2] = first + 2;
	indices[3] = first + 2;
	indices[4] = first + 3;
	indices[5] = first + 0;
}

void
ScreenDroplets_Clear(void)
{
	ScreenDrop *drop;
	for(drop = &ScreenDroplets_ms_drops[0]; drop < &ScreenDroplets_ms_drops[SCREENDROPLETS_MAXDROPS]; drop++)
		drop->active = false;
	ScreenDroplets_ms_numDrops = 0;
}

ScreenDrop*
ScreenDroplets_NewDrop(float x, float y, float size, float lifetime, bool fades, int r, int g, int b)
{
	ScreenDrop *drop;
	int i;

	for(i = 0, drop = ScreenDroplets_ms_drops; i < SCREENDROPLETS_MAXDROPS; i++, drop++)
		if(!ScreenDroplets_ms_drops[i].active)
			goto found;
	return nil;
found:
	ScreenDroplets_ms_numDrops++;
	drop->x = x;
	drop->y = y;
	drop->size = size;
	drop->magnification = (MAXSIZE - size + 1.0f) / (MAXSIZE - MINSIZE + 1.0f);
	drop->fades = fades;
	drop->active = true;
	drop->color.r = r;
	drop->color.g = g;
	drop->color.b = b;
	drop->color.a = 255;
	drop->time = 0.0f;
	drop->lifetime = lifetime;
	return drop;
}

void
ScreenDroplets_SetMoving(ScreenDrop *drop)
{
	ScreenDropMoving *moving;
	for(moving = ScreenDroplets_ms_dropsMoving; moving < &ScreenDroplets_ms_dropsMoving[SCREENDROPLETS_MAXDROPSMOVING]; moving++)
		if(moving->drop == nil)
			goto found;
	return;
found:
	ScreenDroplets_ms_numDropsMoving++;
	moving->drop = drop;
	moving->dist = 0.0f;
}

void
ScreenDroplets_FillScreen(int n)
{
	float x, y, size;
	ScreenDrop *drop;

	if(!ScreenDroplets_ms_initialised)
		return;
	ScreenDroplets_ms_numDrops = 0;
	for(drop = &ScreenDroplets_ms_drops[0]; drop < &ScreenDroplets_ms_drops[SCREENDROPLETS_MAXDROPS]; drop++){
		drop->active = false;
		if(drop < &ScreenDroplets_ms_drops[n]){
			x = General_GetRandomNumber() % (int)SCREEN_WIDTH;
			y = General_GetRandomNumber() % (int)SCREEN_HEIGHT;
			size = General_GetRandomNumberInRangeInt(MINSIZE, MAXSIZE);
			ScreenDroplets_NewDrop(x, y, size, 2000.0f, true, 255, 255, 255);
		}
	}
}

void
ScreenDroplets_FillScreenMoving(float amount, bool isBlood)
{
	int n = (ScreenDroplets_ms_screenMoveDelta.z > 5.0f ? 1.5f : 1.0f)*amount*20.0f;
	float x, y, size;
	ScreenDrop *drop;

	while(n--)
		if(ScreenDroplets_ms_numDrops < SCREENDROPLETS_MAXDROPS && ScreenDroplets_ms_numDropsMoving < SCREENDROPLETS_MAXDROPSMOVING){
			x = General_GetRandomNumber() % (int)SCREEN_WIDTH;
			y = General_GetRandomNumber() % (int)SCREEN_HEIGHT;
			size = General_GetRandomNumberInRangeInt(MINSIZE, MAXSIZE);
			drop = nil;
			if(isBlood)
				drop = ScreenDroplets_NewDrop(x, y, size, 2000.0f, true, 255, 0, 0);
			else
				drop = ScreenDroplets_NewDrop(x, y, size, 2000.0f, true, 255, 255, 255);
			if(drop)
				ScreenDroplets_SetMoving(drop);
		}
}

void
ScreenDroplets_RegisterSplash(CParticleObject *pobj)
{
	CVector dist = VecSub(PObjPos(pobj), ScreenDroplets_ms_prevCamPos); // rouz edit (Claude)
	if(VecDot(dist, dist) < 50.0f){ // rouz edit (Claude)	// 20 originally
		ScreenDroplets_ms_splashDuration = 14;
		ScreenDroplets_ms_splashObject = pobj;
	}
}

void
ScreenDroplets_ProcessCameraMovement(void)
{
	RwMatrix *camMat = RwFrameGetMatrix(RwCameraGetFrame(Scene.camera));
	CVector camPos = *(CVector*)&camMat->pos; // rouz edit (Claude)
	CVector camUp = *(CVector*)&camMat->at; // rouz edit (Claude)
	ScreenDroplets_ms_camMoveDelta = VecSub(camPos, ScreenDroplets_ms_prevCamPos); // rouz edit (Claude)
	ScreenDroplets_ms_camMoveDist = sqrtf(VecDot(ScreenDroplets_ms_camMoveDelta, ScreenDroplets_ms_camMoveDelta)); // rouz edit (Claude)

	ScreenDroplets_ms_prevCamUp = camUp;
	ScreenDroplets_ms_prevCamPos = camPos;

	ScreenDroplets_ms_screenMoveDelta.x = -RwV3dDotProduct(&camMat->right, (RwV3d*)&ScreenDroplets_ms_camMoveDelta);
	ScreenDroplets_ms_screenMoveDelta.y = RwV3dDotProduct(&camMat->up, (RwV3d*)&ScreenDroplets_ms_camMoveDelta);
	ScreenDroplets_ms_screenMoveDelta.z = RwV3dDotProduct(&camMat->at, (RwV3d*)&ScreenDroplets_ms_camMoveDelta);
	ScreenDroplets_ms_screenMoveDelta.x *= 10.0f; // rouz edit (Claude)
	ScreenDroplets_ms_screenMoveDelta.y *= 10.0f; // rouz edit (Claude)
	ScreenDroplets_ms_screenMoveDelta.z *= 10.0f; // rouz edit (Claude)
	ScreenDroplets_ms_screenMoveDist = sqrtf(ScreenDroplets_ms_screenMoveDelta.x*ScreenDroplets_ms_screenMoveDelta.x + ScreenDroplets_ms_screenMoveDelta.y*ScreenDroplets_ms_screenMoveDelta.y); // rouz edit (Claude)

	uint16 mode = Camera_GetActiveCamMode(); // rouz edit (Claude)
	bool isTopDown = mode == CAMERA_MODE_TOPDOWN || mode == CAMERA_MODE_GTACLASSIC || mode == CAMERA_MODE_TOP_DOWN_PED;
	bool isLookingInDirection = FindPlayerVehicle() && mode == CAMERA_MODE_1STPERSON &&
		(Pad_GetLookBehindForCar(Pad_GetPad(0)) || Pad_GetLookLeft(Pad_GetPad(0)) || Pad_GetLookRight(Pad_GetPad(0)));
	ScreenDroplets_ms_enabled = !isTopDown && !isLookingInDirection;
	ScreenDroplets_ms_movingEnabled = !isTopDown && !isLookingInDirection;

	// 0 when looking stright up, 180 when looking up or down
	ScreenDroplets_ms_camUpAngle = RADTODEG(Acos(Clamp(camUp.z, -1.0f, 1.0f)));
}

void
ScreenDroplets_SprayDrops(void)
{
	bool noRain = CullZones_PlayerNoRain() || CullZones_CamNoRain();
	if(!noRain && Weather_Rain > 0.0f && ScreenDroplets_ms_enabled){
		// 180 when looking stright up, 0 when looking up or down
		float angle = 180.0f - ScreenDroplets_ms_camUpAngle;
		angle = Max(angle, 40.0f);	// want at least some rain
		ScreenDroplets_FillScreenMoving((angle - 40.0f) / 150.0f * Weather_Rain * 0.5f, false);
	}

	int i;
	for(i = 0; i < MAX_AUDIOHYDRANTS; i++){
		CAudioHydrantData *hyd = AudioHydrant_Get(i); // rouz edit (Claude)
		if (hyd->pParticleObject){
			CVector dist = VecSub(PObjPos(hyd->pParticleObject), ScreenDroplets_ms_prevCamPos); // rouz edit (Claude)
			if(VecDot(dist, dist) > 40.0f ||
			   VecDot(dist, ScreenDroplets_ms_prevCamUp) < 0.0f) continue; // rouz edit (Claude)

			ScreenDroplets_FillScreenMoving(1.0f, false);
		}
	}

	static int ndrops[] = {
		125, 250, 500, 1000, 1000,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0
	};
	if(ScreenDroplets_ms_splashDuration >= 0){
		if(ScreenDroplets_ms_numDrops < SCREENDROPLETS_MAXDROPS) {
			float numDropMult = 1.0f;
			if(ScreenDroplets_ms_splashObject){
				CVector d = VecSub(PObjPos(ScreenDroplets_ms_splashObject), ScreenDroplets_ms_prevCamPos); // rouz edit (Claude)
				float dist = sqrtf(VecDot(d, d)); // rouz edit (Claude)
				numDropMult = 1.0f - (dist - 5.0f)/15.0f;
				if(numDropMult < 0) numDropMult = 0.0f;	// fix
			}
			int n = ndrops[ScreenDroplets_ms_splashDuration] * numDropMult;
			while(n--)
				if(ScreenDroplets_ms_numDrops < SCREENDROPLETS_MAXDROPS){
					float x = General_GetRandomNumber() % (int)SCREEN_WIDTH;
					float y = General_GetRandomNumber() % (int)SCREEN_HEIGHT;
					float size = General_GetRandomNumberInRangeInt(MINSIZE, MAXSIZE);
					ScreenDroplets_NewDrop(x, y, size, 10000.0f, false, 255, 255, 255);
				}
		}
		ScreenDroplets_ms_splashDuration--;
	}
}

void
ScreenDroplets_NewTrace(ScreenDropMoving *moving)
{
	if(ScreenDroplets_ms_numDrops < SCREENDROPLETS_MAXDROPS){
		moving->dist = 0.0f;
		ScreenDroplets_NewDrop(moving->drop->x, moving->drop->y, MINSIZE, 500.0f, true,
			moving->drop->color.r, moving->drop->color.g, moving->drop->color.b);
	}
}

void
ScreenDroplets_MoveDrop(ScreenDropMoving *moving)
{
	ScreenDrop *drop = moving->drop;
	if(!ScreenDroplets_ms_movingEnabled)
		return;
	if(!drop->active){
		moving->drop = nil;
		ScreenDroplets_ms_numDropsMoving--;
		return;
	}
	if(ScreenDroplets_ms_screenMoveDelta.z > 0.0f && ScreenDroplets_ms_camMoveDist > 0.3f){
		if(ScreenDroplets_ms_screenMoveDist > 0.5f && Camera_GetActiveCamMode() != CAMERA_MODE_1STPERSON){
			// movement when camera turns
			moving->dist += ScreenDroplets_ms_screenMoveDist;
			if(moving->dist > 20.0f && drop->color.a > 100)
				ScreenDroplets_NewTrace(moving);

			drop->x -= ScreenDroplets_ms_screenMoveDelta.x;
			drop->y += ScreenDroplets_ms_screenMoveDelta.y;
		}else{
			// movement out of center 
			float d = ScreenDroplets_ms_screenMoveDelta.z*0.2f;
			float dx, dy, sum;
			dx = drop->x - SCREEN_WIDTH*0.5f + ScreenDroplets_ms_screenMoveDelta.x;
			if(Camera_GetActiveCamMode() == CAMERA_MODE_1STPERSON)
				dy = drop->y - SCREEN_HEIGHT*1.2f - ScreenDroplets_ms_screenMoveDelta.y;
			else
				dy = drop->y - SCREEN_HEIGHT*0.5f - ScreenDroplets_ms_screenMoveDelta.y;
			sum = fabs(dx) + fabs(dy);
			if(sum > 0.001f){
				dx /= sum;
				dy /= sum;
			}
			moving->dist += d;
			if(moving->dist > 20.0f && drop->color.a > 100)
				ScreenDroplets_NewTrace(moving);
			drop->x += dx * d;
			drop->y += dy * d;
		}

		if(drop->x < 0.0f || drop->y < 0.0f ||
		   drop->x > SCREEN_WIDTH || drop->y > SCREEN_HEIGHT){
			moving->drop = nil;
			ScreenDroplets_ms_numDropsMoving--;
		}
	}
}

void
ScreenDroplets_ProcessMoving(void)
{
	ScreenDropMoving *moving;
	if(!ScreenDroplets_ms_movingEnabled)
		return;
	for(moving = ScreenDroplets_ms_dropsMoving; moving < &ScreenDroplets_ms_dropsMoving[SCREENDROPLETS_MAXDROPSMOVING]; moving++)
		if(moving->drop)
			ScreenDroplets_MoveDrop(moving);
}

void
ScreenDroplets_Fade(void)
{
	ScreenDrop *drop;
	for(drop = &ScreenDroplets_ms_drops[0]; drop < &ScreenDroplets_ms_drops[SCREENDROPLETS_MAXDROPS]; drop++)
		if(drop->active)
			ScreenDrop_Fade(drop); // rouz edit (Claude)
}

void
ScreenDrop_Fade(ScreenDrop *self)
{
	int delta = Timer_GetTimeStepInMilliseconds();
	self->time += delta;
	if(self->time < self->lifetime){
		self->color.a = 255 - self->time/self->lifetime*255;
	}else if(self->fades){
		ScreenDroplets_ms_numDrops--;
		self->active = false;
	}
}



#endif
