//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#include "common.h"
#include "main.h"
#include "FileMgr.h"
#include "FileLoader.h"
#include "TxdStore.h"
#include "Timer.h"
#include "Weather.h"
#include "Camera.h"
#include "Vehicle.h"
#include "PlayerPed.h"
#include "Boat.h"
#include "World.h"
#include "General.h"
#include "Timecycle.h"
#include "ZoneCull.h"
#include "Clock.h"
#include "Particle.h"
#include "ParticleMgr.h"
#include "RwHelper.h"
#include "Streaming.h"
#include "ColStore.h"
#include "CdStream.h"
#include "Pad.h"
#include "RenderBuffer.h"
#include <rwcore.h>
#include <rpworld.h>
#include <rpmatfx.h>
#include "Occlusion.h"
#include "Replay.h"
#include "WaterLevel.h"
#include "WaterLevelMath.h"
#include "Pools.h" // rouz edit (ChatGPT)
#include "SurfaceTable.h"
#include "WaterCreatures.h"
//+ rouz edit (Claude)
#include "Entity.h"
#include "EntityLayout.h"
#include "ObjectLayout.h"
#include "Object.h"
#include "BoatLayout.h"
#include "ModelRegistry.h"
#include "BaseModelInfo.h"
#include "ModelIndices.h"
#include "ColModel.h"

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define OBJ(e) (&((CObjectStruct*)ENTCHK(e, ENTCHK_OBJ))->object) // rouz edit (Claude)
#define BOAT(e) (&((CBoatStruct*)ENTCHK(e, ENTCHK_BOAT))->boat) // rouz edit (Claude)

// Small vector helpers standing in for the CVector and CVector2D constructors and operators
static CVector V3(float x, float y, float z) { CVector v = { x, y, z }; return v; }
static CVector2D V2(float x, float y) { CVector2D v = { x, y }; return v; }
static CVector2D V2Add(CVector2D a, CVector2D b) { return V2(a.x+b.x, a.y+b.y); }
static CVector2D V2Sub(CVector2D a, CVector2D b) { return V2(a.x-b.x, a.y-b.y); }
static CVector2D V2Scale(CVector2D a, float s) { return V2(a.x*s, a.y*s); }
static float V2MagSqr(CVector2D a) { return a.x*a.x + a.y*a.y; }
static float V2Mag(CVector2D a) { return Sqrt(V2MagSqr(a)); }
static float VMagSqr(CVector a) { return a.x*a.x + a.y*a.y + a.z*a.z; }

// The camera's forward vector, as TheCamera.GetForward()
static CVector CamForward(void) { CVector v; Camera_GetForward(&v); return v; }

// A zero vector to pass by address, as the CVector(0.0f, 0.0f, 0.0f) temporaries
static const CVector WaterZeroVec = { 0.0f, 0.0f, 0.0f };

// The layout of rw::Triangle, which C only sees as an incomplete RpTriangle
typedef struct WaterTriangle { uint16 v[3]; uint16 matId; } WaterTriangle;

// Functions with C++ linkage before, now private to this file
static bool WaterLevel_WaterLevelAccordingToRectangles(float fX, float fY, float *pfOutLevel);
static bool WaterLevel_TestVisibilityForFineWaterBlocks(CVector worldPos);
static void WaterLevel_RenderOneFlatSmallWaterPoly(float fX, float fY, float fZ, RwRGBA color);
static void WaterLevel_RenderOneFlatLargeWaterPoly(float fX, float fY, float fZ, RwRGBA color);
static void WaterLevel_RenderOneFlatHugeWaterPoly(float fX, float fY, float fZ, RwRGBA color);
static void WaterLevel_RenderOneFlatExtraHugeWaterPoly(float fX, float fY, float fZ, RwRGBA color);
static void WaterLevel_RenderOneWavySector(float fX, float fY, float fZ, RwRGBA color, bool bDontRender);
#ifdef PC_WATER
static void WaterLevel_RenderWavyMask(float fX, float fY, float fZ, float fSectorX, float fSectorY, float fCamPosX, float fCamPosY, float fCamDirX, float fCamDirY, RwRGBA color);
static bool WaterLevel_PreCalcWavySector(RwRGBA color);
static bool WaterLevel_PreCalcWavyMask(float fX, float fY, float fZ, float fSectorX, float fSectorY, float fCamPosX, float fCamPosY, float fCamDirX, float fCamDirY, RwRGBA color);
#else
static void WaterLevel_RenderWavyMask(float fX, float fY, float fZ, float fSectorX, float fSectorY, int32 nCamDirX, int32 nCamDirY, RwRGBA color);
#endif
static void WaterLevel_RenderWakeSegment(CVector2D vecA, CVector2D vecB, CVector2D vecC, CVector2D vecD, float fSizeA, float fSizeB, float fAlphaA, float fAlphaB, float fWakeZ);
static void WaterLevel_RenderOneSlopedUnderWaterPoly(float fX, float fY, float fZ, RwRGBA color);
static void WaterLevel_RenderOneFlatSmallWaterPolyBlended(float fX, float fY, float fZ, float fCamX, float fCamY, RwRGBA color, RwRGBA colorTrans, float fDrawDist);
static bool WaterLevel_GetGroundLevel(CVector vecPosn, float *pfOutLevel, ColData *pData, float fDistance);
static bool WaterLevel_IsLocationOutOfWorldBounds_WS(CVector vecPosn, int nOffset);
static bool WaterLevel_GetGroundLevel_WS(CVector vecPosn, float *pfOutLevel, ColData *pData, float fDistance);
static bool WaterLevel_GetWaterDepth(CVector vecPosn, float *pfDepth, float *pfLevelNoWaves, float *pfGroundLevel);
static CEntity *WaterLevel_CreateBeachToy(CVector vec, eBeachToy beachtoy);
//- rouz edit (Claude)
//+ rouz edit (ChatGPT)
#if defined(LIBRW) && defined(EXTENDED_PIPELINES)
#include "custompipes.h"
#endif
//- rouz edit (ChatGPT)

#define RwIm3DVertexSet_RGBA(vert, rgba) RwIm3DVertexSetRGBA(vert, rgba.red, rgba.green, rgba.blue, rgba.alpha) // (RwRGBAAssign(&(_dst)->color, &_src))

float TEXTURE_ADDU;
float TEXTURE_ADDV;

float _TEXTURE_MASK_ADDU;
float _TEXTURE_MASK_ADDV;

float _TEXTURE_WAKE_ADDU;
float _TEXTURE_WAKE_ADDV;

int32 WaterLevel_ms_nNoOfWaterLevels;
float WaterLevel_ms_aWaterZs[48];
//+ rouz edit (Claude)
// Empty bounds as Rect_Init sets them, in left, bottom, right, top field order
#define WATER_RECT_EMPTY { 1000000.0f, -1000000.0f, -1000000.0f, 1000000.0f }
#define WATER_RECT_EMPTY8 WATER_RECT_EMPTY, WATER_RECT_EMPTY, WATER_RECT_EMPTY, WATER_RECT_EMPTY, WATER_RECT_EMPTY, WATER_RECT_EMPTY, WATER_RECT_EMPTY, WATER_RECT_EMPTY
CRect WaterLevel_ms_aWaterRects[48] = { WATER_RECT_EMPTY8, WATER_RECT_EMPTY8, WATER_RECT_EMPTY8, WATER_RECT_EMPTY8, WATER_RECT_EMPTY8, WATER_RECT_EMPTY8 };
//- rouz edit (Claude)
int8 WaterLevel_aWaterBlockList[MAX_LARGE_SECTORS][MAX_LARGE_SECTORS];
int8 WaterLevel_aWaterFineBlockList[MAX_SMALL_SECTORS][MAX_SMALL_SECTORS];
bool WaterLevel_WavesCalculatedThisFrame;


bool WaterLevel_RequireWavySector;
bool WaterLevel_MaskCalculatedThisFrame;
CVector WaterLevel_PreCalculatedMaskPosn;
bool WaterLevel_m_bRenderSeaBed;
int32 WaterLevel_m_nRenderWaterLayers;

RpAtomic *WaterLevel_ms_pWavyAtomic;
RpAtomic *WaterLevel_ms_pMaskAtomic;
//"Custom" Don't Render Water Toggle
bool gbDontRenderWater;


RwTexture *gpWaterTex;
RwTexture *gpWaterEnvTex;
RwTexture *gpWaterEnvBaseTex;
RwTexture *gpWaterWakeTex;

RwRaster *gpWaterRaster;
RwRaster *gpWaterEnvRaster;
RwRaster *gpWaterEnvBaseRaster;
RwRaster *gpWaterWakeRaster;

bool _bSeaLife;
float _fWaterZOffset = WATER_Z_OFFSET;

//+ rouz edit (ChatGPT)
static bool IsRenderingEnvironmentMapWater(void)
{
	// Detect the auxiliary reflection camera without coupling other renderer builds
#if defined(LIBRW) && defined(EXTENDED_PIPELINES)
	return CustomPipes_IsRenderingEnvMap(); // rouz edit (Claude)
#else
	return false;
#endif
}
//- rouz edit (ChatGPT)

//+ rouz edit (ChatGPT)
static CVector GetWaterRenderCameraPosition(void)
{
	CVector pos; // rouz edit (Claude)
	// Use the reflection camera position only while drawing its auxiliary water image
#if defined(LIBRW) && defined(EXTENDED_PIPELINES)
	if(CustomPipes_GetEnvMapCamPos(&pos)) // rouz edit (Claude)
		return pos; // rouz edit (Claude)
#endif
	Camera_GetPosition(&pos); // rouz edit (Claude)
	return pos; // rouz edit (Claude)
}

static CVector GetWaterRenderCameraForward(void)
{
	CVector at; // rouz edit (Claude)
	// Use the reflection camera direction only while drawing its auxiliary water image
#if defined(LIBRW) && defined(EXTENDED_PIPELINES)
	if(CustomPipes_GetEnvMapCamAt(&at)) // rouz edit (Claude)
		return at; // rouz edit (Claude)
#endif
	Camera_GetForward(&at); // rouz edit (Claude)
	return at; // rouz edit (Claude)
}

static bool IsWaterRenderSphereVisible(CVector centre, float radius) // rouz edit (Claude)
{
	// Test water sectors against the active RenderWare camera frustum
#if defined(LIBRW) && defined(EXTENDED_PIPELINES)
	//+ rouz edit (Claude)
	int envVisible = CustomPipes_EnvMapSphereVisible(&centre, radius);
	if(envVisible >= 0)
		return envVisible != 0;
	//- rouz edit (Claude)
#endif
	return Camera_IsSphereVisible(&centre, radius); // rouz edit (Claude)
}
//- rouz edit (ChatGPT)

#ifdef PC_WATER
float fEnvScale               = 0.25f;
#else
float fEnvScale               = 0.5f;
#endif
float fWave2InvLength         = 0.03f;
float fWave2NormScale         = 0.5f;
float fWave2Ampl              = 0.1f;
uint8 nWaterAlpha             = 192;
uint8 nWakeAlpha              = 192;
float fUnder1                 = 4.0;
float fUnder2                 = 2.5;
float fUnder3                 = 1.5;
int nMaskAlpha                = 230;
float fAdd1                   = 180.0f;
float fAdd2                   = 80.0;
float fRedMult                = 0.6f;
float fGreenMult              = 1.0f;
float fBlueMult               = 1.4f;
float fAlphaMult              = 500.0f;
float fAlphaBase              = 30.0f;
float fRandomMoveDiv          = 8.0f;
float fRandomDamp             = 0.99f;
float fNormMult               = 2.0f;
float fNormMultB              = 1.0f;
float fBumpScale              = 1.5;
float fBumpTexRepeat          = 2.0;
float fNormalDirectionScalar1 = 2.0f;
float fNormalDirectionScalar2 = 1.0f;
bool bTestDoNormals           = true;
float fSeaBedZ                =  25.0f;
float aAlphaFade[5]           = { 0.4f, 1.0f, 0.2f, 1.0f, 0.4f};	//CWaterLevel::RenderWakeSegment
float fFlatWaterBlendRange    = 0.05f;
float fStartBlendDistanceAdd  = 64.0f;
float fMinWaterAlphaMult      = -30.0f;


static CVector
NormalisedHorizontal(CVector v) // rouz edit (Claude)
{
	CVector out;

	General_NormalisedHorizontal(&v, &out);
	return out; // rouz edit (Claude)
}

void
WaterLevel_Initialise(Const char *pWaterDat)
{
	WaterLevel_ms_nNoOfWaterLevels = 0;
	
#ifdef MASTER
	int32 hFile = -1;

	do
	{
		hFile = FileMgr_OpenFile("DATA\\waterpro.dat", "rb");
	}
	while ( hFile < 0 );
#else
	int32 hFile = FileMgr_OpenFile("DATA\\waterpro.dat", "rb");
#endif
	
	if (hFile > 0)
	{
		FileMgr_Read(hFile, (char *)&WaterLevel_ms_nNoOfWaterLevels, sizeof(WaterLevel_ms_nNoOfWaterLevels));
		FileMgr_Read(hFile, (char *)WaterLevel_ms_aWaterZs,	sizeof(WaterLevel_ms_aWaterZs));
		FileMgr_Read(hFile, (char *)WaterLevel_ms_aWaterRects, sizeof(WaterLevel_ms_aWaterRects));
		FileMgr_Read(hFile, (char *)WaterLevel_aWaterBlockList, sizeof(WaterLevel_aWaterBlockList));
		FileMgr_Read(hFile, (char *)WaterLevel_aWaterFineBlockList, sizeof(WaterLevel_aWaterFineBlockList));
		FileMgr_CloseFile(hFile);
	}
#ifndef MASTER
	else
	{
		printf("Init waterlevels\n");

		// collision is streamed in VC
		ColStore_LoadAllCollision();

		FileMgr_SetDir("");
		hFile = FileMgr_OpenFile(pWaterDat, "r");

		char *line;

		while ((line = FileLoader_LoadLine(hFile)))
		{
			if (*line && *line != ';' && !strstr(line, "* ;end of file"))
			{
				float z, l, b, r, t;
				sscanf(line, "%f %f %f %f %f", &z, &l, &b, &r, &t);
				WaterLevel_AddWaterLevel(l, b, r, t, z);
			}
		}

		FileMgr_CloseFile(hFile);

		for (int32 x = 0; x < MAX_SMALL_SECTORS; x++)
		{
			for (int32 y = 0; y < MAX_SMALL_SECTORS; y++)
			{
				WaterLevel_aWaterFineBlockList[x][y] = NO_WATER;
			}
		}

		// rasterize water rects read from file
		for (int32 i = 0; i < WaterLevel_ms_nNoOfWaterLevels; i++)
		{
			int32 l = WATER_HUGE_X(WaterLevel_ms_aWaterRects[i].left + WATER_X_OFFSET);
			int32 r = WATER_HUGE_X(WaterLevel_ms_aWaterRects[i].right + WATER_X_OFFSET) + 1.0f;
			int32 t = WATER_HUGE_Y(WaterLevel_ms_aWaterRects[i].top);
			int32 b = WATER_HUGE_Y(WaterLevel_ms_aWaterRects[i].bottom) + 1.0f;

			l = WaterMath_ClampSectorIndex(l, MAX_SMALL_SECTORS - 1);
			r = WaterMath_ClampSectorIndex(r, MAX_SMALL_SECTORS - 1);
			t = WaterMath_ClampSectorIndex(t, MAX_SMALL_SECTORS - 1);
			b = WaterMath_ClampSectorIndex(b, MAX_SMALL_SECTORS - 1);

			for (int32 x = l; x <= r; x++)
			{
				for (int32 y = t; y <= b; y++)
				{
					WaterLevel_aWaterFineBlockList[x][y] = i;
				}
			}
		}

		// remove tiles that are obscured by land
		for (int32 x = 0; x < MAX_SMALL_SECTORS; x++)
		{
			float worldX = WATER_START_X + x * SMALL_SECTOR_SIZE - WATER_X_OFFSET;

			for (int32 y = 0; y < MAX_SMALL_SECTORS; y++)
			{
				if (WaterLevel_aWaterFineBlockList[x][y] >= 0)
				{
					float worldY = WATER_START_Y + y * SMALL_SECTOR_SIZE;

					int32 i;
					for (i = 0; i <= 8; i++)
					{
						for (int32 j = 0; j <= 8; j++)
						{
							CVector worldPos = V3(worldX + i * (SMALL_SECTOR_SIZE / 8), worldY + j * (SMALL_SECTOR_SIZE / 8), WaterLevel_ms_aWaterZs[WaterLevel_aWaterFineBlockList[x][y]]);

							if ((worldPos.x > WORLD_MIN_X && worldPos.x < WORLD_MAX_X) && (worldPos.y > WORLD_MIN_Y && worldPos.y < WORLD_MAX_Y) &&
								(!WaterLevel_WaterLevelAccordingToRectangles(worldPos.x, worldPos.y, nil) || WaterLevel_TestVisibilityForFineWaterBlocks(worldPos)))
								continue;

							// at least one point in the tile wasn't blocked, so don't remove water
							i = 1000;
							break;
						}
					}

					if (i < 1000)
						WaterLevel_aWaterFineBlockList[x][y] = NO_WATER;
				}
			}
		}

		WaterLevel_RemoveIsolatedWater();

		// calculate coarse tiles from fine tiles
		for (int32 x = 0; x < MAX_LARGE_SECTORS; x++)
		{
			for (int32 y = 0; y < MAX_LARGE_SECTORS; y++)
			{
				if (WaterLevel_aWaterFineBlockList[x * 2][y * 2] >= 0)
				{
					WaterLevel_aWaterBlockList[x][y] = WaterLevel_aWaterFineBlockList[x * 2][y * 2];
				}
				else if (WaterLevel_aWaterFineBlockList[x * 2 + 1][y * 2] >= 0)
				{
					WaterLevel_aWaterBlockList[x][y] = WaterLevel_aWaterFineBlockList[x * 2 + 1][y * 2];
				}
				else if (WaterLevel_aWaterFineBlockList[x * 2][y * 2 + 1] >= 0)
				{
					WaterLevel_aWaterBlockList[x][y] = WaterLevel_aWaterFineBlockList[x * 2][y * 2 + 1];
				}
				else if (WaterLevel_aWaterFineBlockList[x * 2 + 1][y * 2 + 1] >= 0)
				{
					WaterLevel_aWaterBlockList[x][y] = WaterLevel_aWaterFineBlockList[x * 2 + 1][y * 2 + 1];
				}
				else
				{
					WaterLevel_aWaterBlockList[x][y] = NO_WATER;
				}
			}
		}

		hFile = FileMgr_OpenFileForWriting("data\\waterpro.dat");

		if (hFile > 0)
		{
			FileMgr_Write(hFile, (char *)&WaterLevel_ms_nNoOfWaterLevels, sizeof(WaterLevel_ms_nNoOfWaterLevels));
			FileMgr_Write(hFile, (char *)WaterLevel_ms_aWaterZs, sizeof(WaterLevel_ms_aWaterZs));
			FileMgr_Write(hFile, (char *)WaterLevel_ms_aWaterRects, sizeof(WaterLevel_ms_aWaterRects));
			FileMgr_Write(hFile, (char *)WaterLevel_aWaterBlockList, sizeof(WaterLevel_aWaterBlockList));
			FileMgr_Write(hFile, (char *)WaterLevel_aWaterFineBlockList, sizeof(WaterLevel_aWaterFineBlockList));

			FileMgr_CloseFile(hFile);
		}

		// collision is streamed in VC
		ColStore_RemoveAllCollision();
	}
#endif
	
	// Use the complete C texture dictionary owner with the original live arguments
	TxdStore_PushCurrentTxd();

	// Use the complete C texture dictionary owner with the original live arguments
	int32 slot = TxdStore_FindTxdSlot("particle");
	// Use the complete C texture dictionary owner with the original live arguments
	TxdStore_SetCurrentTxd(slot);
	
	if ( gpWaterTex == nil )
		gpWaterTex = RwTextureRead("waterclear256", nil);
	gpWaterRaster = RwTextureGetRaster(gpWaterTex);
	
	if ( gpWaterEnvTex == nil )
		gpWaterEnvTex = RwTextureRead("waterreflection2", nil);
	gpWaterEnvRaster = RwTextureGetRaster(gpWaterEnvTex);
	
#ifdef PC_WATER
	if ( gpWaterEnvBaseTex == nil )
		gpWaterEnvBaseTex = RwTextureRead("sandywater", nil);
	gpWaterEnvBaseRaster = RwTextureGetRaster(gpWaterEnvBaseTex);
#endif
	
	if ( gpWaterWakeTex == nil )
		gpWaterWakeTex = RwTextureRead("waterwake", nil);
	gpWaterWakeRaster = RwTextureGetRaster(gpWaterWakeTex);
	
	// Use the complete C texture dictionary owner with the original live arguments
	TxdStore_PopCurrentTxd();

	WaterLevel_CreateWavyAtomic();
	
	printf("Done Initing waterlevels\n");
}

void
WaterLevel_Shutdown()
{
	WaterLevel_DestroyWavyAtomic();

#define _DELETE_TEXTURE(t) if ( t )	\
		{ \
			RwTextureDestroy(t); \
			t = nil; \
		}

	_DELETE_TEXTURE(gpWaterTex);
	_DELETE_TEXTURE(gpWaterEnvTex);
	_DELETE_TEXTURE(gpWaterWakeTex);
	_DELETE_TEXTURE(gpWaterEnvBaseTex);

#undef _DELETE_TEXTURE
}

void
WaterLevel_CreateWavyAtomic()
{
	RpGeometry *wavyGeometry;
	RpGeometry *maskGeometry;
	RpMaterial *wavyMaterial;
	RpMaterial *maskMaterial;
	
	RpTriangle *wavytlist;
	RpTriangle *masktlist;
	
	RpMorphTarget *wavyMorphTarget;
	RpMorphTarget *maskMorphTarget;
	
	RwSphere boundingSphere;
	
	RwV3d *wavyVert;
	RwV3d *wavyNormal;
	
	RwV3d *maskVert;
	RwV3d *maskNormal;
	
	RwFrame *wavyFrame;
	RwFrame *maskFrame;
	
	{
		wavyGeometry = RpGeometryCreate(17*17, 512, rpGEOMETRYTRISTRIP
													|rpGEOMETRYTEXTURED
													|rpGEOMETRYPRELIT
													|rpGEOMETRYNORMALS
													|rpGEOMETRYMODULATEMATERIALCOLOR);
#ifdef PC_WATER
		RpGeometryAddMorphTarget(wavyGeometry);
#endif
	}

	{
		maskGeometry = RpGeometryCreate(33*33, 2048, rpGEOMETRYTRISTRIP
													|rpGEOMETRYTEXTURED
													|rpGEOMETRYPRELIT
													|rpGEOMETRYNORMALS
													|rpGEOMETRYMODULATEMATERIALCOLOR);
#ifdef PC_WATER
		RpGeometryAddMorphTarget(maskGeometry);
#endif
	}
	
	{
		wavyMaterial = RpMaterialCreate();
		RpMaterialSetTexture(wavyMaterial, gpWaterTex);
		RwRGBA watercolor = { 255, 255, 255, 192 };
		RpMaterialSetColor(wavyMaterial, &watercolor);
	}
	
	{
		maskMaterial = RpMaterialCreate();
#ifdef PC_WATER
		RpMaterialSetTexture(maskMaterial, gpWaterEnvBaseTex);
#else
		RpMaterialSetTexture(maskMaterial, gpWaterTex);
#endif
		RwRGBA watercolor = { 255, 255, 255, 192 };
		RpMaterialSetColor(maskMaterial, &watercolor);
	}
	
	{
		wavytlist = RpGeometryGetTriangles(wavyGeometry);
		
		for ( int32 i = 0; i < 16; i++ )
		{
			for ( int32 j = 0; j < 16; j++ )
			{
				const RwUInt16 base = (RwUInt16)((16 + 1)*i+j);
	
				RpGeometryTriangleSetVertexIndices(wavyGeometry, 
						wavytlist,     (RwInt16)base, (RwInt16)(base+1),    (RwInt16)(base+16+2));

				RpGeometryTriangleSetVertexIndices(wavyGeometry, 
						(RpTriangle*)((WaterTriangle*)wavytlist+1), (RwInt16)base, (RwInt16)(base+16+2), (RwInt16)(base+16+1));
	
				RpGeometryTriangleSetMaterial(wavyGeometry, wavytlist,     wavyMaterial);

				RpGeometryTriangleSetMaterial(wavyGeometry, (RpTriangle*)((WaterTriangle*)wavytlist+1), wavyMaterial);
				
				wavytlist = (RpTriangle*)((WaterTriangle*)wavytlist + 2); // rouz edit (Claude)
			}
		}
	}
	
	{
		masktlist = RpGeometryGetTriangles(maskGeometry);
		
		for ( int32 i = 0; i < 32; i++ )
		{
			for ( int32 j = 0; j < 32; j++ )
			{
				const RwUInt16 base = (RwUInt16)((32 + 1)*i+j);
	
				RpGeometryTriangleSetVertexIndices(maskGeometry, 
						masktlist,     (RwInt16)base, (RwInt16)(base+1),    (RwInt16)(base+32+2));

				RpGeometryTriangleSetVertexIndices(maskGeometry,
						(RpTriangle*)((WaterTriangle*)masktlist+1), (RwInt16)base, (RwInt16)(base+32+2), (RwInt16)(base+32+1));
	
				RpGeometryTriangleSetMaterial(maskGeometry, masktlist,     maskMaterial);

				RpGeometryTriangleSetMaterial(maskGeometry, (RpTriangle*)((WaterTriangle*)masktlist+1), maskMaterial);
				
				masktlist = (RpTriangle*)((WaterTriangle*)masktlist + 2); // rouz edit (Claude)
			}
		}
	}

	{
		wavyMorphTarget = RpGeometryGetMorphTarget(wavyGeometry, 0);
		wavyVert = RpMorphTargetGetVertices(wavyMorphTarget);
		wavyNormal = RpMorphTargetGetVertexNormals(wavyMorphTarget);
		
		for ( int32 i = 0; i < 17; i++ )
		{
			for ( int32 j = 0; j < 17; j++ )
			{
				(*wavyVert).x = (float)i * 2.0f;
				(*wavyVert).y = (float)j * 2.0f;
				(*wavyVert).z = 0.0f;
				
				(*wavyNormal).x = 0.0f;
				(*wavyNormal).y = 0.0f;
				(*wavyNormal).z = 1.0f;
				
				wavyVert++;
				wavyNormal++;
			}
		}
		
		RpMorphTargetCalcBoundingSphere(wavyMorphTarget, &boundingSphere);
		RpMorphTargetSetBoundingSphere(wavyMorphTarget, &boundingSphere);
		RpGeometryUnlock(wavyGeometry);
	}
	
	{
		maskMorphTarget = RpGeometryGetMorphTarget(maskGeometry, 0);
		maskVert = RpMorphTargetGetVertices(maskMorphTarget);
		maskNormal = RpMorphTargetGetVertexNormals(maskMorphTarget);
		
		for ( int32 i = 0; i < 33; i++ )
		{
			for ( int32 j = 0; j < 33; j++ )
			{
				(*maskVert).x = (float)i * 2.0f;
				(*maskVert).y = (float)j * 2.0f;
				(*maskVert).z = 0.0f;
				
				(*maskNormal).x = 0.0f;
				(*maskNormal).y = 0.0f;
				(*maskNormal).z = 1.0f;
				
				maskVert++;
				maskNormal++;
			}
		}
		
		RpMorphTargetCalcBoundingSphere(maskMorphTarget, &boundingSphere);
		RpMorphTargetSetBoundingSphere(maskMorphTarget, &boundingSphere);
		RpGeometryUnlock(maskGeometry);
	}
	
	{
		wavyFrame = RwFrameCreate();
		WaterLevel_ms_pWavyAtomic = RpAtomicCreate();
		RpAtomicSetGeometry(WaterLevel_ms_pWavyAtomic, wavyGeometry, 0);
		RpAtomicSetFrame(WaterLevel_ms_pWavyAtomic, wavyFrame);
		RpMaterialDestroy(wavyMaterial);
		RpGeometryDestroy(wavyGeometry);
	}
	
	{
		maskFrame = RwFrameCreate();
		WaterLevel_ms_pMaskAtomic = RpAtomicCreate();
		RpAtomicSetGeometry(WaterLevel_ms_pMaskAtomic, maskGeometry, 0);
		RpAtomicSetFrame(WaterLevel_ms_pMaskAtomic, maskFrame);
		RpMaterialDestroy(maskMaterial);
		RpGeometryDestroy(maskGeometry);
	}
	
	static RwFrame *wakeEnvFrame;
	
	if ( wakeEnvFrame == nil )
	{
		wakeEnvFrame = RwFrameCreate();
		RwMatrixSetIdentity(RwFrameGetMatrix(wakeEnvFrame));
		RwFrameUpdateObjects(wakeEnvFrame);
	}
	
	RpMatFXMaterialSetEffects(maskMaterial, rpMATFXEFFECTENVMAP);
	RpMatFXMaterialSetupEnvMap(maskMaterial, gpWaterEnvTex, wakeEnvFrame, TRUE, fEnvScale);
	RpMatFXAtomicEnableEffects(WaterLevel_ms_pMaskAtomic);
}

void
WaterLevel_DestroyWavyAtomic()
{
#define _DELETE_ATOMIC(a) \
		{ \
			RwFrame *frame; \
			frame = RpAtomicGetFrame(a); \
			RpAtomicDestroy(a); \
			RwFrameDestroy(frame); \
		}

	_DELETE_ATOMIC(WaterLevel_ms_pWavyAtomic);
	_DELETE_ATOMIC(WaterLevel_ms_pMaskAtomic);
	
#undef _DELETE_ATOMIC
}

#ifndef MASTER
void
WaterLevel_AddWaterLevel(float fXLeft, float fYBottom, float fXRight, float fYTop, float fLevel)
{
	WaterLevel_ms_aWaterRects[WaterLevel_ms_nNoOfWaterLevels] = Rect_Make(fXLeft, fYBottom, fXRight, fYTop);
	WaterLevel_ms_aWaterZs[WaterLevel_ms_nNoOfWaterLevels] = fLevel;
	WaterLevel_ms_nNoOfWaterLevels++;
}

static bool
WaterLevel_WaterLevelAccordingToRectangles(float fX, float fY, float *pfOutLevel)
{
	if (WaterLevel_ms_nNoOfWaterLevels <= 0) return false;

	for (int32 i = 0; i < WaterLevel_ms_nNoOfWaterLevels; i++)
	{
		if (fX >= WaterLevel_ms_aWaterRects[i].left && fX <= WaterLevel_ms_aWaterRects[i].right
			&& fY >= WaterLevel_ms_aWaterRects[i].top && fY <= WaterLevel_ms_aWaterRects[i].bottom)
		{
			if (pfOutLevel) *pfOutLevel = WaterLevel_ms_aWaterZs[i];

			return true;
		}
	}

	return false;
}

static bool
WaterLevel_TestVisibilityForFineWaterBlocks(CVector worldPos)
{
	static CVector2D tab[] =
	{
		{ 50.0f, 50.0f },
		{ -50.0f, 50.0f },
		{ -50.0f, -50.0f },
		{ 50.0f, -50.0f },
		{ 50.0f, 0.0f },
		{ -50.0f, 0.0f },
		{ 0.0f, -50.0f },
		{ 0.0f, 50.0f },
	};

	CEntity *entity;
	CColPoint col;
	CVector lineStart, lineEnd;

	lineStart = worldPos;

	if (!World_ProcessVerticalLineP(&lineStart, lineStart.z + 100.0f, &col, &entity, true, false, false, false, true, false, nil))
	{
		lineStart.x += 0.4f;
		lineStart.y += 0.4f;

		if (!World_ProcessVerticalLineP(&lineStart, lineStart.z + 100.0f, &col, &entity, true, false, false, false, true, false, nil))
		{
			return false;
		}
	}

	for (int32 i = 0; i < ARRAY_SIZE(tab); i++)
	{
		lineStart = worldPos;
		lineEnd = worldPos;

		lineEnd.x += tab[i].x;
		lineEnd.y += tab[i].y;
		lineEnd.z += 100.0f;

		if ((lineEnd.x > WORLD_MIN_X && lineEnd.x < WORLD_MAX_X) && (lineEnd.y > WORLD_MIN_Y && lineEnd.y < WORLD_MAX_Y))
		{
			if (!World_ProcessLineOfSightP(&lineStart, &lineEnd, &col, &entity, true, false, false, false, true, false, false, false))
			{
				lineStart.x += 0.4f;
				lineStart.y += 0.4f;
				lineEnd.x += 0.4f;
				lineEnd.y += 0.4f;

				if (!World_ProcessLineOfSightP(&lineStart, &lineEnd, &col, &entity, true, false, false, false, true, false, false, false))
				{
					return false;
				}
			}
		}
	}

	return true;
}

void
WaterLevel_RemoveIsolatedWater()
{
	bool (*isConnected)[MAX_SMALL_SECTORS] = (bool (*)[MAX_SMALL_SECTORS])malloc(sizeof(bool)*MAX_SMALL_SECTORS*MAX_SMALL_SECTORS); // rouz edit (ChatGPT)

	for (int32 x = 0; x < MAX_SMALL_SECTORS; x++)
	{
		for (int32 y = 0; y < MAX_SMALL_SECTORS; y++)
		{
			isConnected[x][y] = false;
		}
	}

	isConnected[0][0] = true;
	bool keepGoing;

	do
	{
		keepGoing = false;

		for (int32 x = 0; x < MAX_SMALL_SECTORS; x++)
		{
			for (int32 y = 0; y < MAX_SMALL_SECTORS; y++)
			{
				if (WaterLevel_aWaterFineBlockList[x][y] < 0 || isConnected[x][y])
					continue;

				if (x > 0 && isConnected[x - 1][y])
				{
					isConnected[x][y] = true;
					keepGoing = true;
				}

				if (y > 0 && isConnected[x][y - 1])
				{
					isConnected[x][y] = true;
					keepGoing = true;
				}

				if (x + 1 < MAX_SMALL_SECTORS && isConnected[x + 1][y])
				{
					isConnected[x][y] = true;
					keepGoing = true;
				}

				if (y + 1 < MAX_SMALL_SECTORS && isConnected[x][y + 1])
				{
					isConnected[x][y] = true;
					keepGoing = true;
				}
			}
		}
	}
	while (keepGoing);

	int32 numRemoved = 0;

	for (int32 x = 0; x < MAX_SMALL_SECTORS; x++)
	{
		for (int32 y = 0; y < MAX_SMALL_SECTORS; y++)
		{
			if (WaterLevel_aWaterFineBlockList[x][y] >= 0 && !isConnected[x][y] && WaterLevel_ms_aWaterZs[WaterLevel_aWaterFineBlockList[x][y]] == 6.0f)
			{
				numRemoved++;
				WaterLevel_aWaterFineBlockList[x][y] = NO_WATER;
			}
		}
	}

	printf("Removed %d isolated patches of water\n", numRemoved);

	free(isConnected); // rouz edit (ChatGPT)
}
#endif

static bool // rouz edit (Claude)
WaterLevel_GetWaterLevelImpl(float fX, float fY, float fZ, float *pfOutLevel, bool bDontCheckZ) // rouz edit (Claude)
{
	int32 x = WATER_TO_SMALL_SECTOR_X(fX + WATER_X_OFFSET);
	int32 y = WATER_TO_SMALL_SECTOR_Y(fY);

	// rouz edit
	int8 nBlock = 0;
	if (x >= 0 && x < MAX_SMALL_SECTORS && y >= 0 && y < MAX_SMALL_SECTORS)
		nBlock = WaterLevel_aWaterFineBlockList[x][y];

	if ( nBlock == NO_WATER )
		return false;

	ASSERT( pfOutLevel != nil );
	*pfOutLevel = WaterLevel_ms_aWaterZs[nBlock];

	// Delegate the waves to the C implementation
	return WaterMath_LevelWithWaves(pfOutLevel, (*Timer_GetTimeInMilliseconds()), Weather_WindClipped, fX, fY, fZ, bDontCheckZ, x, y);
}

bool
WaterLevel_GetWaterLevelNoWaves(float fX, float fY, float fZ, float *pfOutLevel)
{
	int32 x = WATER_TO_SMALL_SECTOR_X(fX + WATER_X_OFFSET);
	int32 y = WATER_TO_SMALL_SECTOR_Y(fY);

	// rouz edit
	int8 nBlock = 0;
	if (x >= 0 && x < MAX_SMALL_SECTORS && y >= 0 && y < MAX_SMALL_SECTORS)
		nBlock = WaterLevel_aWaterFineBlockList[x][y];
		
	if ( nBlock == NO_WATER )
		return false;
	
	ASSERT( pfOutLevel != nil );
	*pfOutLevel = WaterLevel_ms_aWaterZs[nBlock];

	return true;
}

float
WaterLevel_GetWaterWavesOnly(short x, short y)
{
	// Delegate to the C implementation
	return WaterMath_WavesOnly((*Timer_GetTimeInMilliseconds()), Weather_WindClipped, x, y);
}
	   
CVector
WaterLevel_GetWaterNormal(float fX, float fY)
{
	//TODO: BUG ? no x offset
	
	int32 x = WATER_TO_SMALL_SECTOR_X(fX);
	int32 y = WATER_TO_SMALL_SECTOR_Y(fY);
	
	// Delegate the normal to the C implementation
	VectorMath3 norm = WaterMath_Normal((*Timer_GetTimeInMilliseconds()), Weather_WindClipped, fX, fY, x, y);
	return V3(norm.x, norm.y, norm.z);
}


static inline float
_GetWaterDrawDist()
{
	// Scale the water draw distance from the camera currently rendering the water
	return WaterMath_WaterDrawDist(GetWaterRenderCameraPosition().z);
}

static inline float
_GetWavyDrawDist()
{
	return WaterMath_WavyDrawDist(FindPlayerVehicle() && VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_BOAT);
}

static inline void
_GetCamBounds(bool *bUseCamStartY, bool *bUseCamEndY, bool *bUseCamStartX, bool *bUseCamEndX)
{
	// Avoid directional water-sector clipping for cameras looking mostly vertically
	CVector cameraForward = GetWaterRenderCameraForward();
	WaterMath_CamBounds(cameraForward.x, cameraForward.y, cameraForward.z, bUseCamStartY, bUseCamEndY, bUseCamStartX, bUseCamEndX);
}


static inline bool 
_IsColideWithBlock(int32 x, int32 y, int32 *block)
{
	// Delegate to the C implementation
	return WaterMath_CollidesWithBlock((const int8_t (*)[128])WaterLevel_aWaterFineBlockList, x, y, block);
}

static inline float
SectorRadius(float fSize)
{
	return WaterMath_SectorRadius(fSize);
}

//+ rouz edit (ChatGPT)
static inline float
WrapTextureCoordinate(float fCoord)
{
	return fCoord - Floor(fCoord);
}
//+ rouz edit (ChatGPT)

void
WaterLevel_RenderWater()
{
//"Custom" Don't Render Water Toggle
#ifndef MASTER
	if (gbDontRenderWater)
		return;
#endif
	bool bUseCamEndX   = false;
	bool bUseCamStartY = false;
	
	bool bUseCamStartX = false;
	bool bUseCamEndY   = false;
	
	if ( !Game_CanSeeWaterFromCurrArea() )
		return;
	// Preserve per-frame water state while drawing the auxiliary reflection camera
	//+ rouz edit (ChatGPT)
	const bool renderingEnvMap = IsRenderingEnvironmentMapWater();
	const bool previousWavesCalculated = WaterLevel_WavesCalculatedThisFrame;
	//- rouz edit (ChatGPT)
	
	_GetCamBounds(&bUseCamStartY, &bUseCamEndY, &bUseCamStartX, &bUseCamEndX);

	float fHugeSectorMaxRenderDist    = _GetWaterDrawDist();
	float fHugeSectorMaxRenderDistSqr = SQR(fHugeSectorMaxRenderDist);
	
	float windAddUV = Weather_WindClipped * 0.0005f + 0.0006f;
	
	float fAngle = ((*Timer_GetTimeInMilliseconds()) & 4095) * (TWOPI / 4096.0f);
	
	// Advance water texture coordinates only for the main game camera
	//+ rouz edit (ChatGPT)
	if ( !renderingEnvMap && !Timer_GetIsPaused() ) // rouz edit (ChatGPT)
	{
		// Preserve the original normalized time step without the optional helper declaration
		float timeStep = (*Timer_GetTimeStep()) / (50.0f / 30.0f);

		TEXTURE_ADDU       += windAddUV * timeStep;
		TEXTURE_ADDV       += windAddUV * timeStep;
		
		// Delegate the scrolling of the mask and wake textures to the C implementation
		WaterMath_ScrollTextures(fAngle, windAddUV, timeStep, &_TEXTURE_MASK_ADDU, &_TEXTURE_MASK_ADDV, &_TEXTURE_WAKE_ADDU, &_TEXTURE_WAKE_ADDV);
	}
	
	// Keep texture animation fixed while drawing the auxiliary camera
	if(!renderingEnvMap){
		_TEXTURE_MASK_ADDU = WrapTextureCoordinate(_TEXTURE_MASK_ADDU);
		_TEXTURE_MASK_ADDV = WrapTextureCoordinate(_TEXTURE_MASK_ADDV);
		_TEXTURE_WAKE_ADDU = WrapTextureCoordinate(_TEXTURE_WAKE_ADDU);
		_TEXTURE_WAKE_ADDV = WrapTextureCoordinate(_TEXTURE_WAKE_ADDV);
		TEXTURE_ADDU = WrapTextureCoordinate(TEXTURE_ADDU);
		TEXTURE_ADDV = WrapTextureCoordinate(TEXTURE_ADDV);
	}
	//- rouz edit (ChatGPT)
	
#ifdef PC_WATER
	// Update the water height offset only for the primary camera frame
	if(!renderingEnvMap) // rouz edit (ChatGPT)
		_fWaterZOffset = Weather_WindClipped * 0.5f + 0.25f;
#endif

	RwRGBA color = { 0, 0, 0, 255 };

	color.red   = TimeCycle_GetWaterRed();
	color.green = TimeCycle_GetWaterGreen();
	color.blue  = TimeCycle_GetWaterBlue();

#ifndef PC_WATER
	RwRGBA colorUnderwater = { 0, 0, 0, 255 };
	colorUnderwater.red = (uint32)(0.8f * (float)colorUnderwater.red);
	colorUnderwater.green = (uint32)(0.8f * (float)colorUnderwater.green);
	colorUnderwater.blue = (uint32)(0.8f * (float)colorUnderwater.blue);
#endif

	TempBufferVerticesStored = 0;
	TempBufferIndicesStored = 0;

#ifndef PC_WATER
	WaterLevel_WavesCalculatedThisFrame = false;
#endif
	
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void *)gpWaterRaster);
	RwRenderStateSet(rwRENDERSTATEFOGENABLE,     (void *)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND,      (void *)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND,     (void *)rwBLENDZERO);
	
	// Center sector selection on the camera rendering this water pass
	//+ rouz edit (ChatGPT)
	CVector renderCameraPosition = GetWaterRenderCameraPosition();
	CVector2D camPos = V2(renderCameraPosition.x, renderCameraPosition.y);
	//- rouz edit (ChatGPT)

	int32 nStartX = WATER_TO_HUGE_SECTOR_X(camPos.x - fHugeSectorMaxRenderDist + WATER_X_OFFSET);
	int32 nEndX   = WATER_TO_HUGE_SECTOR_X(camPos.x + fHugeSectorMaxRenderDist + WATER_X_OFFSET) + 1;
	int32 nStartY = WATER_TO_HUGE_SECTOR_Y(camPos.y - fHugeSectorMaxRenderDist);
	int32 nEndY   = WATER_TO_HUGE_SECTOR_Y(camPos.y + fHugeSectorMaxRenderDist) + 1;
	
	if ( bUseCamStartX )
		nStartX = WATER_TO_HUGE_SECTOR_X(camPos.x + WATER_X_OFFSET);
	if ( bUseCamEndX )
		nEndX   = WATER_TO_HUGE_SECTOR_X(camPos.x + WATER_X_OFFSET);
	if ( bUseCamStartY )
		nStartY = WATER_TO_HUGE_SECTOR_Y(camPos.y);
	if ( bUseCamEndY )                             
		nEndY   = WATER_TO_HUGE_SECTOR_Y(camPos.y);

	nStartX = WaterMath_ClampSectorIndex(nStartX, MAX_HUGE_SECTORS - 1);
	nEndX   = WaterMath_ClampSectorIndex(nEndX, MAX_HUGE_SECTORS - 1);
	nStartY = WaterMath_ClampSectorIndex(nStartY, MAX_HUGE_SECTORS - 1);
	nEndY   = WaterMath_ClampSectorIndex(nEndY, MAX_HUGE_SECTORS - 1);
	
	for ( int32 x = nStartX; x <= nEndX; x++ )
	{
		for ( int32 y = nStartY; y <= nEndY; y++ )
		{
			if (   WaterLevel_aWaterBlockList[2*x+0][2*y+0] >= 0
				|| WaterLevel_aWaterBlockList[2*x+1][2*y+0] >= 0
				|| WaterLevel_aWaterBlockList[2*x+0][2*y+1] >= 0
				|| WaterLevel_aWaterBlockList[2*x+1][2*y+1] >= 0 )
			{
				float fX = WATER_FROM_HUGE_SECTOR_X(x) - WATER_X_OFFSET;
				float fY = WATER_FROM_HUGE_SECTOR_Y(y);

				CVector2D vecHugeSectorCentre = V2(fX + HUGE_SECTOR_SIZE/2,fY + HUGE_SECTOR_SIZE/2);

				float fHugeSectorDistToCamSqr = V2MagSqr(V2Sub(camPos, vecHugeSectorCentre));
				
				if ( fHugeSectorMaxRenderDistSqr > fHugeSectorDistToCamSqr )
				{
					if ( IsWaterRenderSphereVisible(V3(vecHugeSectorCentre.x, vecHugeSectorCentre.y, 0.0f), SectorRadius(HUGE_SECTOR_SIZE)) ) // rouz edit (ChatGPT)
					{
#ifndef PC_WATER
						WaterLevel_WavesCalculatedThisFrame = true;
#endif


						float fZ;

						if ( WaterLevel_aWaterBlockList[2*x+0][2*y+0] >= 0 )
							fZ = WaterLevel_ms_aWaterZs[ WaterLevel_aWaterBlockList[2*x+0][2*y+0] ];

						if ( WaterLevel_aWaterBlockList[2*x+1][2*y+0] >= 0 )
							fZ = WaterLevel_ms_aWaterZs[ WaterLevel_aWaterBlockList[2*x+1][2*y+0] ];

						if ( WaterLevel_aWaterBlockList[2*x+0][2*y+1] >= 0 )
							fZ = WaterLevel_ms_aWaterZs[ WaterLevel_aWaterBlockList[2*x+0][2*y+1] ];

						if ( WaterLevel_aWaterBlockList[2*x+1][2*y+1] >= 0 )
							fZ = WaterLevel_ms_aWaterZs[ WaterLevel_aWaterBlockList[2*x+1][2*y+1] ];
						
						if ( fHugeSectorDistToCamSqr >= SQR(500.0f) )
						{
							WaterLevel_RenderOneFlatHugeWaterPoly(fX, fY, fZ, color);
						}
						else
						{
#ifndef PC_WATER
							if (WaterLevel_m_bRenderSeaBed)
								WaterLevel_RenderOneSlopedUnderWaterPoly(fX, fY, fZ, colorUnderwater);
#endif
							// see RenderTransparentWater()
							;
						}
					}
				}
			}
		}
	}
	
	/*
	 -----------      ----------------------       ----------------------
	|    [N]    |    |       [ EndY ]       |     |       [  top ]       |
	|           |    |                      |     |                      |
	|[W] [0] [E]|    |[StartX]  []  [ EndX ]|     |[ left ]  []  [ right]|
	|           |    |                      |     |                      |
	|    [S]    |    |       [StartY]       |     |       [bottom]       |
	 -----------      ----------------------       ----------------------
	
	
	[S] [StartY]  [bottom]
	[N] [EndY]    [top]
	[W] [StartX]  [left]
	[E] [EndX]    [right]
	
	[S]    -> [N] && [W]  -> [E]
	bottom -> top && left -> right
	*/

	for ( int32 x = 0; x < 26; x++ )
	{
		for ( int32 y = 0; y < 5; y++ )
		{
			float fX = WATER_SIGN_X((float)(x) * EXTRAHUGE_SECTOR_SIZE) - 1280.0f - WATER_X_OFFSET;
			float fY = WATER_SIGN_Y((float)(y) * EXTRAHUGE_SECTOR_SIZE) - 1280.0f;
			
			if ( !bUseCamStartY )
			{
				CVector2D vecExtraHugeSectorCentre = V2(fX + EXTRAHUGE_SECTOR_SIZE/2, fY + EXTRAHUGE_SECTOR_SIZE/2);
				
				float fCamDistToSector = V2Mag(V2Sub(vecExtraHugeSectorCentre, camPos));
				
				if ( fCamDistToSector < fHugeSectorMaxRenderDistSqr )
				{
					if ( IsWaterRenderSphereVisible(V3(vecExtraHugeSectorCentre.x, vecExtraHugeSectorCentre.y, 0.0f), SectorRadius(EXTRAHUGE_SECTOR_SIZE)) ) // rouz edit (ChatGPT)
					{
						WaterLevel_RenderOneFlatExtraHugeWaterPoly(
							vecExtraHugeSectorCentre.x - EXTRAHUGE_SECTOR_SIZE/2,
							vecExtraHugeSectorCentre.y - EXTRAHUGE_SECTOR_SIZE/2,
							0.0f,
							color);
					}
				}
			}
			
			if ( !bUseCamEndY )
			{
				CVector2D vecExtraHugeSectorCentre = V2(fX + EXTRAHUGE_SECTOR_SIZE/2, -(fY + EXTRAHUGE_SECTOR_SIZE/2));
				
				float fCamDistToSector = V2Mag(V2Sub(vecExtraHugeSectorCentre, camPos));
				
				if ( fCamDistToSector < fHugeSectorMaxRenderDistSqr )
				{
					if ( IsWaterRenderSphereVisible(V3(vecExtraHugeSectorCentre.x, vecExtraHugeSectorCentre.y, 0.0f), SectorRadius(EXTRAHUGE_SECTOR_SIZE)) ) // rouz edit (ChatGPT)
					{
						WaterLevel_RenderOneFlatExtraHugeWaterPoly(
							vecExtraHugeSectorCentre.x - EXTRAHUGE_SECTOR_SIZE/2,
							vecExtraHugeSectorCentre.y - EXTRAHUGE_SECTOR_SIZE/2,
							0.0f,
							color);
					}
				}
			}
		}
	}
	
	for ( int32 y = 5; y < 21; y++ )
	{
		for ( int32 x = 0; x < 5; x++ )
		{
			float fX = WATER_SIGN_X((float)(x) * EXTRAHUGE_SECTOR_SIZE)  - 1280.0f - WATER_X_OFFSET;
			float fX2 = WATER_SIGN_X((float)(x) * EXTRAHUGE_SECTOR_SIZE) - 1280.0f + WATER_X_OFFSET;
			float fY = WATER_SIGN_Y((float)(y) * EXTRAHUGE_SECTOR_SIZE)  - 1280.0f;
			
			if ( !bUseCamStartX )
			{
				CVector2D vecExtraHugeSectorCentre = V2(fX + EXTRAHUGE_SECTOR_SIZE/2, fY + EXTRAHUGE_SECTOR_SIZE/2);
				
				float fCamDistToSector = V2Mag(V2Sub(vecExtraHugeSectorCentre, camPos));
				
				if ( fCamDistToSector < fHugeSectorMaxRenderDistSqr )
				{
					if ( IsWaterRenderSphereVisible(V3(vecExtraHugeSectorCentre.x, vecExtraHugeSectorCentre.y, 0.0f), SectorRadius(EXTRAHUGE_SECTOR_SIZE)) ) // rouz edit (ChatGPT)
					{
						WaterLevel_RenderOneFlatExtraHugeWaterPoly(
							vecExtraHugeSectorCentre.x - EXTRAHUGE_SECTOR_SIZE/2,
							vecExtraHugeSectorCentre.y - EXTRAHUGE_SECTOR_SIZE/2,
							0.0f,
							color);
					}
				}
			}
			
			if ( !bUseCamEndX )
			{
				CVector2D vecExtraHugeSectorCentre = V2(-(fX2 + EXTRAHUGE_SECTOR_SIZE/2), fY + EXTRAHUGE_SECTOR_SIZE/2);
				
				float fCamDistToSector = V2Mag(V2Sub(vecExtraHugeSectorCentre, camPos));
				
				if ( fCamDistToSector < fHugeSectorMaxRenderDistSqr )
				{
					if ( IsWaterRenderSphereVisible(V3(vecExtraHugeSectorCentre.x, vecExtraHugeSectorCentre.y, 0.0f), SectorRadius(EXTRAHUGE_SECTOR_SIZE)) ) // rouz edit (ChatGPT)
					{
						WaterLevel_RenderOneFlatExtraHugeWaterPoly(
							vecExtraHugeSectorCentre.x - EXTRAHUGE_SECTOR_SIZE/2,
							vecExtraHugeSectorCentre.y - EXTRAHUGE_SECTOR_SIZE/2,
							0.0f,
							color);
					}
				}
			}
		}
	}
	
	WaterLevel_RenderAndEmptyRenderBuffer();

	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
	
	// Avoid spawning distant sea life from an auxiliary reflection render
	if ( !renderingEnvMap && WaterLevel_WavesCalculatedThisFrame ) // rouz edit (ChatGPT)
	{
		WaterLevel_RenderSeaBirds();
		WaterLevel_RenderShipsOnHorizon();
		Particle_HandleShipsAtHorizonStuff();
		WaterLevel_HandleBeachToysStuff();
	}
	
	if ( !renderingEnvMap && _bSeaLife ) // rouz edit (ChatGPT)
		WaterLevel_HandleSeaLifeForms();

	DefinedState();
	// Restore flags changed while building the auxiliary water image
	//+ rouz edit (ChatGPT)
	if(renderingEnvMap)
		WaterLevel_WavesCalculatedThisFrame = previousWavesCalculated;
	//- rouz edit (ChatGPT)
}


void
WaterLevel_RenderTransparentWater(void)
{
	bool bUseCamEndX  = false;
	bool bUseCamStartY = false;
	
	bool bUseCamStartX = false;
	bool bUseCamEndY   = false;
	
	if ( !Game_CanSeeWaterFromCurrArea() )
		return;
	// Preserve the main camera bookkeeping while the reflection camera draws water
	//+ rouz edit (ChatGPT)
	const bool renderingEnvMap = IsRenderingEnvironmentMapWater();
	const bool previousSeaLife = _bSeaLife;
	const bool previousWavesCalculated = WaterLevel_WavesCalculatedThisFrame;
	_bSeaLife = false;
	//- rouz edit (ChatGPT)
	
	PUSH_RENDERGROUP("CWaterLevel::RenderTransparentWater");

	float fWaterDrawDist      = _GetWavyDrawDist();
	float fWaterDrawDistLarge = fWaterDrawDist + 90.0f;
	float fWavySectorMaxRenderDistSqr   = SQR(fWaterDrawDist);
	
	_GetCamBounds(&bUseCamStartY, &bUseCamEndY, &bUseCamStartX, &bUseCamEndX);

	float fHugeSectorMaxRenderDist    = _GetWaterDrawDist();
	float fHugeSectorMaxRenderDistSqr = SQR(fHugeSectorMaxRenderDist);
	
	WaterLevel_RenderBoatWakes();
	
	RwRGBA color;
	
	color.red   = TimeCycle_GetWaterRed();
	color.green = TimeCycle_GetWaterGreen();
	color.blue  = TimeCycle_GetWaterBlue();
	color.alpha = 255;
	
	RwRGBA colorTrans;
	
	colorTrans.red   = TimeCycle_GetWaterRed();
	colorTrans.green = TimeCycle_GetWaterGreen();
	colorTrans.blue  = TimeCycle_GetWaterBlue();
	colorTrans.alpha = TimeCycle_GetWaterAlpha();
	
	TempBufferVerticesStored = 0;
	TempBufferIndicesStored = 0;

#ifndef PC_WATER
	WaterLevel_WavesCalculatedThisFrame = false;
#endif
	
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void *)gpWaterRaster);
#ifndef PC_WATER
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
#endif
	
	// Center sector selection on the camera rendering this water pass
	//+ rouz edit (ChatGPT)
	CVector renderCameraPosition = GetWaterRenderCameraPosition();
	CVector2D camPos = V2(renderCameraPosition.x, renderCameraPosition.y);
	//- rouz edit (ChatGPT)

	int32 nStartX = WATER_TO_HUGE_SECTOR_X(camPos.x - fHugeSectorMaxRenderDist + WATER_X_OFFSET);
	int32 nEndX   = WATER_TO_HUGE_SECTOR_X(camPos.x + fHugeSectorMaxRenderDist + WATER_X_OFFSET) + 1;
	int32 nStartY = WATER_TO_HUGE_SECTOR_Y(camPos.y - fHugeSectorMaxRenderDist         );
	int32 nEndY   = WATER_TO_HUGE_SECTOR_Y(camPos.y + fHugeSectorMaxRenderDist         ) + 1;

	if ( bUseCamStartX )
		nStartX = WATER_TO_HUGE_SECTOR_X(camPos.x + WATER_X_OFFSET);
	if ( bUseCamEndX )
		nEndX   = WATER_TO_HUGE_SECTOR_X(camPos.x + WATER_X_OFFSET);
	if ( bUseCamStartY )
		nStartY = WATER_TO_HUGE_SECTOR_Y(camPos.y         );
	if ( bUseCamEndY )                                      
		nEndY   = WATER_TO_HUGE_SECTOR_Y(camPos.y         );
	
	nStartX = WaterMath_ClampSectorIndex(nStartX, MAX_HUGE_SECTORS - 1);
	nEndX   = WaterMath_ClampSectorIndex(nEndX, MAX_HUGE_SECTORS - 1);
	nStartY = WaterMath_ClampSectorIndex(nStartY, MAX_HUGE_SECTORS - 1);
	nEndY   = WaterMath_ClampSectorIndex(nEndY, MAX_HUGE_SECTORS - 1);
	
	
	for ( int32 x = nStartX; x <= nEndX; x++ )
	{
		for ( int32 y = nStartY; y <= nEndY; y++ )
		{
			if (   WaterLevel_aWaterBlockList[2*x+0][2*y+0] >= 0
				|| WaterLevel_aWaterBlockList[2*x+1][2*y+0] >= 0
				|| WaterLevel_aWaterBlockList[2*x+0][2*y+1] >= 0
				|| WaterLevel_aWaterBlockList[2*x+1][2*y+1] >= 0 )
			{
				float fX = WATER_FROM_HUGE_SECTOR_X(x) - WATER_X_OFFSET;
				float fY = WATER_FROM_HUGE_SECTOR_Y(y);

				CVector2D vecHugeSectorCentre = V2(fX + HUGE_SECTOR_SIZE/2, 					fY + HUGE_SECTOR_SIZE/2);

				float fHugeSectorDistToCamSqr = V2MagSqr(V2Sub(camPos, vecHugeSectorCentre));
				
				if ( fHugeSectorMaxRenderDistSqr > fHugeSectorDistToCamSqr )
				{
					if ( IsWaterRenderSphereVisible(V3(vecHugeSectorCentre.x, vecHugeSectorCentre.y, 0.0f), SectorRadius(HUGE_SECTOR_SIZE)) ) // rouz edit (ChatGPT)
					{
						if ( fHugeSectorDistToCamSqr >= SQR(500.0f) )
						{
							// see RenderWater()
							;
						}
						else
						{
							for ( int32 x2 = 2*x; x2 <= 2*x+1; x2++ )
							{
								for ( int32 y2 = 2*y; y2 <= 2*y+1; y2++ )
								{
									if ( WaterLevel_aWaterBlockList[x2][y2] >= 0 )
									{
										float fLargeX = WATER_FROM_LARGE_SECTOR_X(x2) - WATER_X_OFFSET;
										float fLargeY = WATER_FROM_LARGE_SECTOR_Y(y2);
						
										CVector2D vecLargeSectorCentre = V2(fLargeX + LARGE_SECTOR_SIZE/2, fLargeY + LARGE_SECTOR_SIZE/2);
										
										float fLargeSectorDistToCamSqr = V2MagSqr(V2Sub(camPos, vecLargeSectorCentre));
										
						if ( fLargeSectorDistToCamSqr < fHugeSectorMaxRenderDistSqr )
						{
							if ( IsWaterRenderSphereVisible(V3(vecLargeSectorCentre.x, vecLargeSectorCentre.y, 0.0f), SectorRadius(LARGE_SECTOR_SIZE)) ) // rouz edit (ChatGPT)
							{
												// Render four small(32x32) sectors, or one large(64x64).

												//														
												//	       [N]
												//	    ---------
												//	    |0x1|1x1|
												//	[W] --------- [E]
												//	    |0x0|1x0|
												//	    ---------
												//	       [S]
												//	
												
												float fLargeSectorDrawDistSqr = SQR((fWaterDrawDistLarge + 16.0f));
												
												if ( fLargeSectorDistToCamSqr < fLargeSectorDrawDistSqr )
												{
													_bSeaLife = true;
													
													float fZ;
													
													// WS
													if ( WaterLevel_aWaterFineBlockList[2*x2+0][2*y2+0] >= 0 )
													{
														float fSmallX = fLargeX;
														float fSmallY = fLargeY;
														
														CVector2D vecSmallSectorCentre = V2(fSmallX + SMALL_SECTOR_SIZE/2, fSmallY + SMALL_SECTOR_SIZE/2);
														
														float fSmallSectorDistToCamSqr = V2MagSqr(V2Sub(camPos, vecSmallSectorCentre));
														fZ = WaterLevel_ms_aWaterZs[ WaterLevel_aWaterFineBlockList[2*x2+0][2*y2+0] ];
														
														if ( fSmallSectorDistToCamSqr < fWavySectorMaxRenderDistSqr )
															WaterLevel_RenderOneWavySector(fSmallX, fSmallY, fZ, colorTrans, false);
														else
															WaterLevel_RenderOneFlatSmallWaterPolyBlended(fSmallX, fSmallY, fZ, camPos.x, camPos.y, color, colorTrans, fWaterDrawDist);
													}
													
													// SE
													if ( WaterLevel_aWaterFineBlockList[2*x2+1][2*y2+0] >= 0 )
													{
														float fSmallX = fLargeX + (LARGE_SECTOR_SIZE/2);
														float fSmallY = fLargeY;
														
														CVector2D vecSmallSectorCentre = V2(fSmallX + SMALL_SECTOR_SIZE/2, fSmallY + SMALL_SECTOR_SIZE/2);
														
														float fSmallSectorDistToCamSqr = V2MagSqr(V2Sub(camPos, vecSmallSectorCentre));
														fZ = WaterLevel_ms_aWaterZs[ WaterLevel_aWaterFineBlockList[2*x2+1][2*y2+0] ];
														
														if ( fSmallSectorDistToCamSqr < fWavySectorMaxRenderDistSqr )
															WaterLevel_RenderOneWavySector(fSmallX, fSmallY, fZ, colorTrans, false);
														else
															WaterLevel_RenderOneFlatSmallWaterPolyBlended(fSmallX, fSmallY, fZ, camPos.x, camPos.y, color, colorTrans, fWaterDrawDist);
													}
													
													// WN
													if ( WaterLevel_aWaterFineBlockList[2*x2+0][2*y2+1] >= 0 )
													{
														float fSmallX = fLargeX;
														float fSmallY = fLargeY + (LARGE_SECTOR_SIZE/2);
														
														CVector2D vecSmallSectorCentre = V2(fSmallX + SMALL_SECTOR_SIZE/2,fSmallY + SMALL_SECTOR_SIZE/2);
														
														float fSmallSectorDistToCamSqr = V2MagSqr(V2Sub(camPos, vecSmallSectorCentre));
														fZ = WaterLevel_ms_aWaterZs[ WaterLevel_aWaterFineBlockList[2*x2+0][2*y2+1] ];
														
														if ( fSmallSectorDistToCamSqr < fWavySectorMaxRenderDistSqr )
															WaterLevel_RenderOneWavySector(fSmallX, fSmallY, fZ, colorTrans, false);
														else
															WaterLevel_RenderOneFlatSmallWaterPolyBlended(fSmallX, fSmallY, fZ, camPos.x, camPos.y, color, colorTrans, fWaterDrawDist);
													}
													
													//NE
													if ( WaterLevel_aWaterFineBlockList[2*x2+1][2*y2+1] >= 0 )
													{
														float fSmallX = fLargeX + (LARGE_SECTOR_SIZE/2);
														float fSmallY = fLargeY + (LARGE_SECTOR_SIZE/2);
														
														CVector2D vecSmallSectorCentre = V2(fSmallX + SMALL_SECTOR_SIZE/2, fSmallY + SMALL_SECTOR_SIZE/2);
														
														float fSmallSectorDistToCamSqr = V2MagSqr(V2Sub(camPos, vecSmallSectorCentre));
														fZ = WaterLevel_ms_aWaterZs[ WaterLevel_aWaterFineBlockList[2*x2+1][2*y2+1] ];
														
														if ( fSmallSectorDistToCamSqr < fWavySectorMaxRenderDistSqr )
															WaterLevel_RenderOneWavySector(fSmallX, fSmallY, fZ, colorTrans, false);
														else
															WaterLevel_RenderOneFlatSmallWaterPolyBlended(fSmallX, fSmallY, fZ, camPos.x, camPos.y, color, colorTrans, fWaterDrawDist);
													}
												}
												else
												{
													float fZ;
                                                
													fZ = WaterLevel_ms_aWaterZs[ WaterLevel_aWaterBlockList[x2][y2] ];
                                                
													WaterLevel_RenderOneFlatLargeWaterPoly(fLargeX, fLargeY, fZ, color);
												}
											}
										}
									}
								}
							}
						}
					}
				}
			}
		}
	}
	
	WaterLevel_RenderAndEmptyRenderBuffer();
	
#ifdef PC_WATER
	if ( WaterLevel_MaskCalculatedThisFrame
		&& (WaterLevel_m_nRenderWaterLayers == 0 || WaterLevel_m_nRenderWaterLayers == 2 || WaterLevel_m_nRenderWaterLayers == 3) )
	{
		RwV3d pos = { 0.0f, 0.0f, 0.0f };

		pos.x = WaterLevel_PreCalculatedMaskPosn.x;
		pos.y = WaterLevel_PreCalculatedMaskPosn.y;
		pos.z = WaterLevel_PreCalculatedMaskPosn.z;

		RpMatFXMaterialSetEnvMapFrame(RpGeometryGetMaterial(RpAtomicGetGeometry(WaterLevel_ms_pMaskAtomic), 0),
										RwCameraGetFrame(RwCameraGetCurrentCamera()));

		RwFrameTranslate(RpAtomicGetFrame(WaterLevel_ms_pMaskAtomic), &pos, rwCOMBINEREPLACE);
				
		RpAtomicRender(WaterLevel_ms_pMaskAtomic);
	}
#else
	if (!CullZones_WaterFudge())
	{
		// Offset the wavy mask in the active camera's viewing direction
		//+ rouz edit (ChatGPT)
		CVector cameraForward = GetWaterRenderCameraForward();
		int32 signX = 0;
		int32 signY = 0;

		float fCamX = camPos.x - SMALL_SECTOR_SIZE;
		float fCamY = camPos.y - SMALL_SECTOR_SIZE;

		if (cameraForward.x > 0.3f)
			signX = 1;
		else if (cameraForward.x < -0.3f)
			signX = -1;

		fCamX += 0.3f * (float)signX * (float)(SMALL_SECTOR_SIZE * 2.0f); // 19.2f

		if (cameraForward.y > 0.3f)
			signY = 1;
		else if (cameraForward.y < -0.3f)
			signY = -1;

		fCamY += 0.3f * (float)signY * (float)(SMALL_SECTOR_SIZE * 2.0f); // 19.2f

		int32 nBlock;

		int32 BlockX = WATER_TO_SMALL_SECTOR_X(fCamX + WATER_X_OFFSET) + 1;
		int32 BlockY = WATER_TO_SMALL_SECTOR_Y(fCamY) + 1;

		if (_IsColideWithBlock(BlockX, BlockY, &nBlock))
		{
			if (WaterLevel_m_nRenderWaterLayers != 1 && WaterLevel_m_nRenderWaterLayers != 6)
			{
				float fMaskX = Floor(fCamX / 2.0f) * 2.0f;
				float fMaskY = Floor(fCamY / 2.0f) * 2.0f;
				float fWaterZ = WaterLevel_ms_aWaterZs[nBlock];
				float fSectorX = WATER_FROM_SMALL_SECTOR_X(BlockX) - WATER_X_OFFSET;
				float fSectorY = WATER_FROM_SMALL_SECTOR_Y(BlockY);

				WaterLevel_RenderWavyMask(fMaskX, fMaskY, fWaterZ,
					fSectorX, fSectorY,
					signX, signY, colorTrans);
			}
		}
		//- rouz edit (ChatGPT)
	}

	DefinedState();
#endif
	// Restore main-frame water flags after drawing into the reflection target
	//+ rouz edit (ChatGPT)
	if(renderingEnvMap){
		_bSeaLife = previousSeaLife;
		WaterLevel_WavesCalculatedThisFrame = previousWavesCalculated;
	}
	//- rouz edit (ChatGPT)

	POP_RENDERGROUP();
}

static void WaterLevel_RenderOneFlatSmallWaterPoly(float fX, float fY, float fZ, RwRGBA color)
{
	if ( TempBufferIndicesStored >= TEMPBUFFERINDEXSIZE-6 || TempBufferVerticesStored >= TEMPBUFFERVERTSIZE-4 )
		WaterLevel_RenderAndEmptyRenderBuffer();
	
	int32 vidx = TempBufferVerticesStored;
	
	RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 0], fX, fY, fZ - _fWaterZOffset);
	RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 0], TEXTURE_ADDU);
	RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 0], TEXTURE_ADDV);
	RwIm3DVertexSet_RGBA(&TempBufferRenderVertices[vidx + 0], color);

	RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 1], fX, fY + SMALL_SECTOR_SIZE, fZ - _fWaterZOffset);
	RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 1], TEXTURE_ADDU);
	RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 1], TEXTURE_ADDV + 1.0f);
	RwIm3DVertexSet_RGBA(&TempBufferRenderVertices[vidx + 1], color);

	RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 2], fX + SMALL_SECTOR_SIZE, fY + SMALL_SECTOR_SIZE, fZ - _fWaterZOffset);
	RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 2], TEXTURE_ADDU + 1.0f);
	RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 2], TEXTURE_ADDV + 1.0f);
	RwIm3DVertexSet_RGBA(&TempBufferRenderVertices[vidx + 2], color);

	RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 3], fX + SMALL_SECTOR_SIZE, fY, fZ - _fWaterZOffset);
	RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 3], TEXTURE_ADDU + 1.0f);
	RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 3], TEXTURE_ADDV);
	RwIm3DVertexSet_RGBA(&TempBufferRenderVertices[vidx + 3], color);
	
	
	int32 iidx = TempBufferIndicesStored;

	TempBufferRenderIndexList[iidx + 0] = TempBufferVerticesStored + 0;
	TempBufferRenderIndexList[iidx + 1] = TempBufferVerticesStored + 2;
	TempBufferRenderIndexList[iidx + 2] = TempBufferVerticesStored + 1;
	TempBufferRenderIndexList[iidx + 3] = TempBufferVerticesStored + 0;
	TempBufferRenderIndexList[iidx + 4] = TempBufferVerticesStored + 3;
	TempBufferRenderIndexList[iidx + 5] = TempBufferVerticesStored + 2;
	
	TempBufferVerticesStored += 4;
	TempBufferIndicesStored += 6;
}

static void
WaterLevel_RenderOneFlatLargeWaterPoly(float fX, float fY, float fZ, RwRGBA color)
{
	if ( TempBufferIndicesStored >= TEMPBUFFERINDEXSIZE-6 || TempBufferVerticesStored >= TEMPBUFFERVERTSIZE-4 )
		WaterLevel_RenderAndEmptyRenderBuffer();
	
	int32 vidx = TempBufferVerticesStored;
	
	RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 0], fX, fY, fZ - _fWaterZOffset);
	RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 0], TEXTURE_ADDU);
	RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 0], TEXTURE_ADDV);
	RwIm3DVertexSet_RGBA(&TempBufferRenderVertices[vidx + 0], color);

	RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 1], fX, fY + LARGE_SECTOR_SIZE, fZ - _fWaterZOffset);
	RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 1], TEXTURE_ADDU);
	RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 1], TEXTURE_ADDV + 2.0f);
	RwIm3DVertexSet_RGBA(&TempBufferRenderVertices[vidx + 1], color);

	RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 2], fX + LARGE_SECTOR_SIZE, fY + LARGE_SECTOR_SIZE, fZ - _fWaterZOffset);
	RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 2], TEXTURE_ADDU + 2.0f);
	RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 2], TEXTURE_ADDV + 2.0f);
	RwIm3DVertexSet_RGBA(&TempBufferRenderVertices[vidx + 2], color);

	RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 3], fX + LARGE_SECTOR_SIZE, fY, fZ - _fWaterZOffset);
	RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 3], TEXTURE_ADDU + 2.0f);
	RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 3], TEXTURE_ADDV);
	RwIm3DVertexSet_RGBA(&TempBufferRenderVertices[vidx + 3], color);


	int32 iidx = TempBufferIndicesStored;

	TempBufferRenderIndexList[iidx + 0] = TempBufferVerticesStored + 0;
	TempBufferRenderIndexList[iidx + 1] = TempBufferVerticesStored + 2;
	TempBufferRenderIndexList[iidx + 2] = TempBufferVerticesStored + 1;
	TempBufferRenderIndexList[iidx + 3] = TempBufferVerticesStored + 0;
	TempBufferRenderIndexList[iidx + 4] = TempBufferVerticesStored + 3;
	TempBufferRenderIndexList[iidx + 5] = TempBufferVerticesStored + 2;
	
	TempBufferVerticesStored += 4;
	TempBufferIndicesStored += 6;
}

static void
WaterLevel_RenderOneFlatHugeWaterPoly(float fX, float fY, float fZ, RwRGBA color)
{
	if ( TempBufferIndicesStored >= TEMPBUFFERINDEXSIZE-6 || TempBufferVerticesStored >= TEMPBUFFERVERTSIZE-4 )
		WaterLevel_RenderAndEmptyRenderBuffer();
	
	int32 vidx = TempBufferVerticesStored;
	
	RwRGBA c;
	
	c.red = color.red;
	c.green = color.green;
	c.blue = color.blue;
	c.alpha = 255;
	
	RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 0], fX, fY, fZ - _fWaterZOffset);
	RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 0], TEXTURE_ADDU);
	RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 0], TEXTURE_ADDV);
	RwIm3DVertexSet_RGBA(&TempBufferRenderVertices[vidx + 0], c);

	RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 1], fX, fY + HUGE_SECTOR_SIZE, fZ - _fWaterZOffset);
	RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 1], TEXTURE_ADDU);
	RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 1], TEXTURE_ADDV + 4.0f);
	RwIm3DVertexSet_RGBA(&TempBufferRenderVertices[vidx + 1], c);

	RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 2], fX + HUGE_SECTOR_SIZE, fY + HUGE_SECTOR_SIZE, fZ - _fWaterZOffset);
	RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 2], TEXTURE_ADDU + 4.0f);
	RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 2], TEXTURE_ADDV + 4.0f);
	RwIm3DVertexSet_RGBA(&TempBufferRenderVertices[vidx + 2], c);

	RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 3], fX + HUGE_SECTOR_SIZE, fY, fZ - _fWaterZOffset);
	RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 3], TEXTURE_ADDU + 4.0f);
	RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 3], TEXTURE_ADDV);
	RwIm3DVertexSet_RGBA(&TempBufferRenderVertices[vidx + 3], c);


	int32 iidx = TempBufferIndicesStored;

	TempBufferRenderIndexList[iidx + 0] = TempBufferVerticesStored + 0;
	TempBufferRenderIndexList[iidx + 1] = TempBufferVerticesStored + 2;
	TempBufferRenderIndexList[iidx + 2] = TempBufferVerticesStored + 1;
	TempBufferRenderIndexList[iidx + 3] = TempBufferVerticesStored + 0;
	TempBufferRenderIndexList[iidx + 4] = TempBufferVerticesStored + 3;
	TempBufferRenderIndexList[iidx + 5] = TempBufferVerticesStored + 2;
	
	TempBufferVerticesStored += 4;
	TempBufferIndicesStored += 6;
}

static void
WaterLevel_RenderOneFlatExtraHugeWaterPoly(float fX, float fY, float fZ, RwRGBA color)
{
	if ( TempBufferIndicesStored >= TEMPBUFFERINDEXSIZE-6 || TempBufferVerticesStored >= TEMPBUFFERVERTSIZE-4 )
		WaterLevel_RenderAndEmptyRenderBuffer();
	
	int32 vidx = TempBufferVerticesStored;
	
	RwRGBA c;
	
	c.red = color.red;
	c.green = color.green;
	c.blue = color.blue;
	c.alpha = 255;
	
	RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 0], fX, fY, fZ - _fWaterZOffset);
	RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 0], TEXTURE_ADDU);
	RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 0], TEXTURE_ADDV);
	RwIm3DVertexSet_RGBA(&TempBufferRenderVertices[vidx + 0], c);

	RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 1], fX, fY + EXTRAHUGE_SECTOR_SIZE, fZ - _fWaterZOffset);
	RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 1], TEXTURE_ADDU);
	RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 1], TEXTURE_ADDV + 8.0f);
	RwIm3DVertexSet_RGBA(&TempBufferRenderVertices[vidx + 1], c);

	RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 2], fX + EXTRAHUGE_SECTOR_SIZE, fY + EXTRAHUGE_SECTOR_SIZE, fZ - _fWaterZOffset);
	RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 2], TEXTURE_ADDU + 8.0f);
	RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 2], TEXTURE_ADDV + 8.0f);
	RwIm3DVertexSet_RGBA(&TempBufferRenderVertices[vidx + 2], c);
	
	RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 3], fX + EXTRAHUGE_SECTOR_SIZE, fY, fZ - _fWaterZOffset);
	RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 3], TEXTURE_ADDU + 8.0f);
	RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 3], TEXTURE_ADDV);
	RwIm3DVertexSet_RGBA(&TempBufferRenderVertices[vidx + 3], c);


	int32 iidx = TempBufferIndicesStored;

	TempBufferRenderIndexList[iidx + 0] = TempBufferVerticesStored + 0;
	TempBufferRenderIndexList[iidx + 1] = TempBufferVerticesStored + 2;
	TempBufferRenderIndexList[iidx + 2] = TempBufferVerticesStored + 1;
	TempBufferRenderIndexList[iidx + 3] = TempBufferVerticesStored + 0;
	TempBufferRenderIndexList[iidx + 4] = TempBufferVerticesStored + 3;
	TempBufferRenderIndexList[iidx + 5] = TempBufferVerticesStored + 2;
	
	TempBufferVerticesStored += 4;
	TempBufferIndicesStored += 6;
}

static void
WaterLevel_RenderOneWavySector(float fX, float fY, float fZ, RwRGBA color, bool bDontRender)
{
	CVector vecSectorPos = V3(fX + (SMALL_SECTOR_SIZE/2), fY + (SMALL_SECTOR_SIZE/2), fZ + 2.0f);

	if ( Occlusion_IsAABoxOccluded(vecSectorPos, SMALL_SECTOR_SIZE, SMALL_SECTOR_SIZE, 4.0f) )
		return;

#ifdef PC_WATER
	WaterLevel_RequireWavySector = true;
#else
	if (!WaterLevel_WavesCalculatedThisFrame)
	{
		WaterLevel_WavesCalculatedThisFrame = true;

		float fAngle = ((*Timer_GetTimeInMilliseconds()) & 4095) * (TWOPI / 4096.0f);

		RpGeometry *wavyGeometry = RpAtomicGetGeometry(WaterLevel_ms_pWavyAtomic);
		RwTexCoords *wavyTexCoords = RpGeometryGetVertexTexCoords(wavyGeometry, rwTEXTURECOORDINATEINDEX0);
		RpMorphTarget *wavyMorph = RpGeometryGetMorphTarget(wavyGeometry, 0);
		RwRGBA *wavyPreLight = RpGeometryGetPreLightColors(wavyGeometry);
		RwV3d *wavyMorphVerts = RpMorphTargetGetVertices(wavyMorph);
		RwV3d *wavyMorphNormals = RpMorphTargetGetVertexNormals(wavyMorph);

		RpGeometryLock(wavyGeometry, rpGEOMETRYLOCKVERTICES | rpGEOMETRYLOCKNORMALS | rpGEOMETRYLOCKPRELIGHT | rpGEOMETRYLOCKTEXCOORDS);

		RwMatrix *camMat = RwFrameGetLTM(RwCameraGetFrame(RwCameraGetCurrentCamera())); //or curWorld

		float randomDampInv2 = (1.0f - fRandomDamp) * 2.0f;

		float move = 1.0f / 16.0f;
		float randomMove = 1.0f / (16.0f * fRandomMoveDiv);

		float vertMul = 0.5f;

		float wind = Weather_WindClipped * 0.4f + 0.2f;
		float waveWind = Weather_WindClipped * fWave2Ampl + 0.05f;

		// Delegate the slopes of the waves to the C implementation
		float waveA, waveB;
		WaterMath_WaveSlopes(camMat->at.x, camMat->at.y, Weather_WindClipped, fNormalDirectionScalar1, fNormMult, fNormalDirectionScalar2, fNormMultB, fWave2NormScale, &waveA, &waveB);

		CVector vA = { 1.0f, 0.0f, 0.0f };
		CVector vB = { 0.0f, 1.0f, 0.0f };

		for ( int32 i = 0; i < 17; i++ )
		{
			for ( int32 j = 0; j < 17; j++ )
			{
				wavyTexCoords->u = (float)(i) * move + TEXTURE_ADDV;
				wavyTexCoords->v = (float)(j) * move + TEXTURE_ADDU;

				*wavyPreLight = color; // rouz edit (Claude)

				if (i > 0 && i < 16 && j > 0 && j < 16)
				{
					wavyMorphVerts->x += General_GetRandomNumberInRangeFloat(-1.0f, 1.0f) * randomMove;
					wavyMorphVerts->x *= fRandomDamp;
					wavyMorphVerts->x += (float)(i) * randomDampInv2;

					wavyMorphVerts->y += General_GetRandomNumberInRangeFloat(-1.0f, 1.0f) * randomMove;
					wavyMorphVerts->y *= fRandomDamp;
					wavyMorphVerts->y += (float)(j) * randomDampInv2;
				}

				float morphVertXHalf = (i == 16) ? 0.0f : vertMul * wavyMorphVerts->x;
				float morphVertYHalf = (j == 16) ? 0.0f : vertMul * wavyMorphVerts->y;

				// Delegate the angles of the waves to the C implementation
				float waveMulA, waveMulB;
				WaterMath_WaveAngles(morphVertXHalf, morphVertYHalf, fAngle, fWave2InvLength, &waveMulA, &waveMulB);

				// Delegate the heights of the vertex and its tangents to the C implementation
				WaterMath_WaveHeights(waveMulA, waveMulB, wind, waveWind, waveA, waveB, &wavyMorphVerts->z, &vA.z, &vB.z);

				CVector norm = V3(vA.y*vB.z - vA.z*vB.y, vA.z*vB.x - vA.x*vB.z, vA.x*vB.y - vA.y*vB.x); // rouz edit (Claude)
				//+ rouz edit (Claude)
				// Normalise as CVector::Normalise does
				{
					float normSq = VMagSqr(norm);
					if ( normSq > 0.0f )
					{
						float recip = RecipSqrt(normSq);
						norm.x *= recip; norm.y *= recip; norm.z *= recip;
					}
					else
						norm.x = 1.0f;
				}
				//- rouz edit (Claude)

				wavyMorphNormals->x = norm.x;
				wavyMorphNormals->y = norm.y;
				wavyMorphNormals->z = norm.z;

				++wavyPreLight;
				++wavyTexCoords;

				++wavyMorphVerts;
				++wavyMorphNormals;
			}
		}

		RpGeometryUnlock(wavyGeometry);
	}

	float fCentreX = fX + (SMALL_SECTOR_SIZE / 2);
	float fCentreY = fY + (SMALL_SECTOR_SIZE / 2);
#endif
	
#ifdef PC_WATER
	if ( WaterLevel_WavesCalculatedThisFrame )
#endif
	{
		if (bDontRender == false
			&& WaterLevel_m_nRenderWaterLayers != 2
			&& WaterLevel_m_nRenderWaterLayers != 4
			&& WaterLevel_m_nRenderWaterLayers != 6 )
		{
			RwV3d pos = { 0.0f, 0.0f, 0.0f };

			pos.x = fX;
			pos.y = fY;
			pos.z = fZ;
	
			RwFrameTranslate(RpAtomicGetFrame(WaterLevel_ms_pWavyAtomic), &pos, rwCOMBINEREPLACE);
		
			RpAtomicRender(WaterLevel_ms_pWavyAtomic);
		}
	}
}
		
int16
_RoundValue(int32 v)
{
	int16 result = v;
	
	while ( result < 0 )  result += 16;
	while ( result > 16 ) result -= 16;
	
	return result;
}

static void
WaterLevel_RenderWavyMask(float fX, float fY, float fZ,
		float fSectorX, float fSectorY,
#ifdef PC_WATER
		float fCamPosX, float fCamPosY,
		float fCamDirX, float fCamDirY, RwRGBA color)
#else
		int32 nCamDirX, int32 nCamDirY, RwRGBA color)
#endif
{
#ifndef PC_WATER
	bool bRender = true;
	if (WaterLevel_m_nRenderWaterLayers != 0 && WaterLevel_m_nRenderWaterLayers != 2 && WaterLevel_m_nRenderWaterLayers != 3)
		bRender = false;
#endif
	CVector vecSectorPos = V3(fX + (LARGE_SECTOR_SIZE/2), fY + (LARGE_SECTOR_SIZE/2), fZ + 2.0f);

	if ( Occlusion_IsAABoxOccluded(vecSectorPos, LARGE_SECTOR_SIZE, LARGE_SECTOR_SIZE, 4.0f) )
		return;

#ifndef PC_WATER
	float fUOffset = fX - (MAX_LARGE_SECTORS * (int32)Floor(fX / MAX_LARGE_SECTORS));
	float fVOffset = fY - (MAX_LARGE_SECTORS * (int32)Floor(fY / MAX_LARGE_SECTORS));

	int32 nSecsX = (int32)((fX - fSectorX) / 2.0f);
	int32 nSecsY = (int32)((fY - fSectorY) / 2.0f);
#endif
	
	RpGeometry    *wavyGeometry  = RpAtomicGetGeometry(WaterLevel_ms_pWavyAtomic);
	RpMorphTarget *wavyMorph     = RpGeometryGetMorphTarget(wavyGeometry, 0);
	RwV3d *wavyMorphVerts        = RpMorphTargetGetVertices(wavyMorph);
	RwV3d *wavyMorphNormals      = RpMorphTargetGetVertexNormals(wavyMorph);

	RpGeometry    *maskGeometry  = RpAtomicGetGeometry(WaterLevel_ms_pMaskAtomic);
	RwTexCoords   *maskTexCoords = RpGeometryGetVertexTexCoords(maskGeometry, rwTEXTURECOORDINATEINDEX0);
	RwRGBA        *maskPreLight  = RpGeometryGetPreLightColors(maskGeometry);
	RpMorphTarget *maskMorph     = RpGeometryGetMorphTarget(maskGeometry, 0);
	RwV3d *maskMorphVerts        = RpMorphTargetGetVertices(maskMorph);
	RwV3d *maskMorphNormals      = RpMorphTargetGetVertexNormals(maskMorph);

	RpGeometryLock(maskGeometry, rpGEOMETRYLOCKVERTICES|rpGEOMETRYLOCKNORMALS|rpGEOMETRYLOCKPRELIGHT|rpGEOMETRYLOCKTEXCOORDS);
	
#ifndef PC_WATER
	RpMaterial *maskMat = RpGeometryGetMaterial(maskGeometry, 0);
	RpMatFXMaterialSetEnvMapFrame(maskMat, RwCameraGetFrame(RwCameraGetCurrentCamera()));
	RpMatFXMaterialSetEnvMapCoefficient(maskMat, fEnvScale);
	RpMatFXMaterialSetEnvMapFrameBufferAlpha(maskMat, TRUE);
#endif
	
#ifndef PC_WATER
	float fMinSparkZ = (Weather_WindClipped * fWave2Ampl + 0.05f +
		Weather_WindClipped * 0.4f + 0.2) * (1.0f - 0.04f * Weather_SunGlare);

	int32 randval = General_GetRandomNumber();

	float fUVStep = 0.125f;
	float f27 = 2.0f;

	float fMinU = (fUOffset / 16.0f) + _TEXTURE_MASK_ADDU;
	float fMinV = (fVOffset / 16.0f) + _TEXTURE_MASK_ADDV;

	float fAlphaMul = ((float)color.alpha * 0.4f) / 16.0f;

	float fXOffset = 16.0f;
	if (nCamDirX > 0)
		fXOffset = 6.4f;
	else if (nCamDirX < 0)
		fXOffset = 25.6f;

	float fYOffset = 16.0f;
	if (nCamDirY > 0)
		fYOffset = 6.4f;
	else if (nCamDirY < 0)
		fYOffset = 25.6f;

	int16 nX = _RoundValue(nSecsX - 1);
	int16 nY = _RoundValue(nSecsY - 1);
#else
	float fMinSparkZ = (fWave2Ampl * Weather_WindClipped + 0.05f + 
			0.4f * Weather_WindClipped + 0.2) * (1.0f - 0.02f * Weather_SunGlare);

	int32 randval = General_GetRandomNumber() & 255;

	int16 nX = _RoundValue((int32)((fX - fSectorX) * 0.5f) - 1);
	int16 nY = _RoundValue((int32)((fY - fSectorY) * 0.5f) - 1);
#endif
	int16 idxX = nX;
	
	for ( int32 i = 0; i < 17; i++ )
	{
		int16 idxY = nY;

		if ( ++idxX > 16 )
				idxX -= 16;
			
		for ( int32 j = 0; j < 17; j++ )
		{
			if ( ++idxY > 16 )
				idxY -= 16;
			
			const int32 a = (0*16);
			const int32 b = (1*16);
			const int32 c = (33*16);
			const int32 d = (34*16);
			
			int32 base = (i*33+j);
			
#ifndef  PC_WATER
			maskTexCoords[base + a].u = fMinU + ((float)i * fUVStep);
			maskTexCoords[base + a].v = fMinV + ((float)j * fUVStep);

			maskTexCoords[base + b].u = maskTexCoords[base + a].u;
			maskTexCoords[base + b].v = maskTexCoords[base + a].v + (16.0f * fUVStep);

			maskTexCoords[base + c].u = maskTexCoords[base + a].u + (16.0f * fUVStep);
			maskTexCoords[base + c].v = maskTexCoords[base + a].v;

			maskTexCoords[base + d].u = maskTexCoords[base + a].u + (16.0f * fUVStep);
			maskTexCoords[base + d].v = maskTexCoords[base + a].v + (16.0f * fUVStep);
#else
			maskTexCoords[base+a].v = (float)(j) / SMALL_SECTOR_SIZE + ((fCamPosY - fY) / 64);
			maskTexCoords[base+c].v = maskTexCoords[base+a].v;
			maskTexCoords[base+d].v = maskTexCoords[base+a].v + 0.5f;
			maskTexCoords[base+b].v = maskTexCoords[base+d].v;
			
			maskTexCoords[base+a].u = (float)(i) / SMALL_SECTOR_SIZE + ((fCamPosX - fX) / 64);
			maskTexCoords[base+b].u = maskTexCoords[base+a].u;
			maskTexCoords[base+d].u = maskTexCoords[base+a].u + 0.5f;
			maskTexCoords[base+c].u = maskTexCoords[base+d].u;
#endif
			
			maskMorphVerts[base+a].x = (wavyMorphVerts[idxY + (17 * idxX)].x - (float)idxX * 2.0f) + ((float)(i) * 2.0f);
			maskMorphVerts[base+b].x = maskMorphVerts[base+a].x;
			maskMorphVerts[base+c].x = maskMorphVerts[base+a].x + SMALL_SECTOR_SIZE;
			maskMorphVerts[base+d].x = maskMorphVerts[base+c].x;
			
			maskMorphVerts[base+a].y = (wavyMorphVerts[idxY + (17 * idxX)].y - (float)idxY * 2.0f) + ((float)(j) * 2.0f);
			maskMorphVerts[base+c].y = maskMorphVerts[base+a].y;
			maskMorphVerts[base+b].y = maskMorphVerts[base+a].y + SMALL_SECTOR_SIZE;
			maskMorphVerts[base+d].y = maskMorphVerts[base+b].y;
			
			maskMorphVerts[base+a].z = wavyMorphVerts[idxY + (17 * idxX)].z;
			maskMorphVerts[base+d].z = maskMorphVerts[base+a].z;
			maskMorphVerts[base+c].z = maskMorphVerts[base+d].z;
			maskMorphVerts[base+b].z = maskMorphVerts[base+c].z;
			
			//+ rouz edit (ChatGPT)
			// Emit gameplay water spark particles only during the primary camera pass
			#ifndef PC_WATER
			if ( !IsRenderingEnvironmentMapWater() && maskMorphVerts[base].z >= fMinSparkZ )
			#else
			if ( !IsRenderingEnvironmentMapWater() && maskMorphVerts[base].z > fMinSparkZ )
			#endif
			//- rouz edit (ChatGPT)
			{
				switch ( (i + j + randval) & 3 )
				{
					case 0:
						{
							CVector vecPos = V3(fX + maskMorphVerts[base+a].x, fY + maskMorphVerts[base+a].y, fZ + maskMorphVerts[base+a].z + 0.12f);

							{ CVector camFwd = CamForward(); vecPos.x -= 0.05f * camFwd.x; vecPos.y -= 0.05f * camFwd.y; vecPos.z -= 0.05f * camFwd.z; } // rouz edit (Claude)
							
							Particle_AddParticle(PARTICLE_WATER_SPARK,
								&vecPos,
								&WaterZeroVec,
								nil,
								0.0f,
								15,
								General_GetRandomNumberInRangeInt(-90, 90),
								0,
								0);
						}
						break;

					case 1:
						{
							CVector vecPos = V3(fX + maskMorphVerts[base+c].x, fY + maskMorphVerts[base+c].y, fZ + maskMorphVerts[base+c].z + 0.12f);

							{ CVector camFwd = CamForward(); vecPos.x -= 0.05f * camFwd.x; vecPos.y -= 0.05f * camFwd.y; vecPos.z -= 0.05f * camFwd.z; } // rouz edit (Claude)
							
							Particle_AddParticle(PARTICLE_WATER_SPARK,
								&vecPos,
								&WaterZeroVec,
								nil,
								0.0f,
								15,
								General_GetRandomNumberInRangeInt(-90, 90),
								0,
								0);
						}
						break;

					case 2:
						{
							CVector vecPos = V3(fX + maskMorphVerts[base+b].x, fY + maskMorphVerts[base+b].y, fZ + maskMorphVerts[base+b].z + 0.12f);

							{ CVector camFwd = CamForward(); vecPos.x -= 0.05f * camFwd.x; vecPos.y -= 0.05f * camFwd.y; vecPos.z -= 0.05f * camFwd.z; } // rouz edit (Claude)
							
							Particle_AddParticle(PARTICLE_WATER_SPARK,
								&vecPos,
								&WaterZeroVec,
								nil,
								0.0f,
								15,
								General_GetRandomNumberInRangeInt(-90, 90),
								0,
								0);
						}
						break;

					case 3:
						{
							CVector vecPos = V3(fX + maskMorphVerts[base+d].x, fY + maskMorphVerts[base+d].y, fZ + maskMorphVerts[base+d].z + 0.12f);

							{ CVector camFwd = CamForward(); vecPos.x -= 0.05f * camFwd.x; vecPos.y -= 0.05f * camFwd.y; vecPos.z -= 0.05f * camFwd.z; } // rouz edit (Claude)
							
							Particle_AddParticle(PARTICLE_WATER_SPARK,
								&vecPos,
								&WaterZeroVec,
								nil,
								0.0f,
								15,
								General_GetRandomNumberInRangeInt(-90, 90),
								0,
								0);
						}
						break;
				}
			}

			maskMorphNormals[base+a].x = wavyMorphNormals[idxY + (17 * idxX)].x;
			maskMorphNormals[base+a].y = wavyMorphNormals[idxY + (17 * idxX)].y;
			maskMorphNormals[base+a].z = wavyMorphNormals[idxY + (17 * idxX)].z;
			
			maskMorphNormals[base+d].x = maskMorphNormals[base+a].x;
			maskMorphNormals[base+d].y = maskMorphNormals[base+a].y;
			maskMorphNormals[base+d].z = maskMorphNormals[base+a].z;
			
			maskMorphNormals[base+c].x = maskMorphNormals[base+d].x;
			maskMorphNormals[base+c].y = maskMorphNormals[base+d].y;
			maskMorphNormals[base+c].z = maskMorphNormals[base+d].z;
			
			maskMorphNormals[base+b].x = maskMorphNormals[base+c].x;
			maskMorphNormals[base+b].y = maskMorphNormals[base+c].y;
			maskMorphNormals[base+b].z = maskMorphNormals[base+c].z;
	  
			maskPreLight[base+a].red   = color.red;
			maskPreLight[base+a].green = color.green;
			maskPreLight[base+a].blue  = color.blue;
			maskPreLight[base+a].alpha = color.alpha;
			
			maskPreLight[base+d].red   = maskPreLight[base+a].red;
			maskPreLight[base+d].green = maskPreLight[base+a].green;
			maskPreLight[base+d].blue  = maskPreLight[base+a].blue;
			maskPreLight[base+d].alpha = maskPreLight[base+a].alpha;
			
			maskPreLight[base+c].red   = maskPreLight[base+d].red;
			maskPreLight[base+c].green = maskPreLight[base+d].green;
			maskPreLight[base+c].blue  = maskPreLight[base+d].blue;
			maskPreLight[base+c].alpha = maskPreLight[base+d].alpha;
			
			maskPreLight[base+b].red   = maskPreLight[base+c].red;
			maskPreLight[base+b].green = maskPreLight[base+c].green;
			maskPreLight[base+b].blue  = maskPreLight[base+c].blue;
			maskPreLight[base+b].alpha = maskPreLight[base+c].alpha;

#ifndef PC_WATER
			maskPreLight[base + a].alpha = WaterLevel_MaskAlpha(color.alpha, fAlphaMul, (float)i - fXOffset, (float)j - fYOffset);
			maskPreLight[base + b].alpha = WaterLevel_MaskAlpha(color.alpha, fAlphaMul, (float)i - fXOffset, 16.0f + (float)j - fYOffset);
			maskPreLight[base + c].alpha = WaterLevel_MaskAlpha(color.alpha, fAlphaMul, 16.0f + (float)i - fXOffset, (float)j - fYOffset);
			maskPreLight[base + d].alpha = WaterLevel_MaskAlpha(color.alpha, fAlphaMul, 16.0f + (float)i - fXOffset, 16.0f + (float)j - fYOffset);
#endif
		}
	}
	
	RpGeometryUnlock(maskGeometry);

#ifndef PC_WATER
	{
		RwV3d pos = { 0.0f, 0.0f, 0.0f };

		pos.x = fX;
		pos.y = fY;
		pos.z = fZ + 0.05f;

		RwFrameTranslate(RpAtomicGetFrame(WaterLevel_ms_pMaskAtomic), &pos, rwCOMBINEREPLACE);

		if (bRender)
		{
#ifdef PS2
			RpSkyTexCacheFlush();
#endif
			RpAtomicRender(WaterLevel_ms_pMaskAtomic);
		}
	}
#endif
}

#ifdef PC_WATER
void
WaterLevel_PreCalcWaterGeometry(void)
{
	if ( !WaterLevel_RequireWavySector )
	{
		WaterLevel_WavesCalculatedThisFrame = false;
		WaterLevel_MaskCalculatedThisFrame = false;
		return;
	}
	
	WaterLevel_RequireWavySector = false;
	WaterLevel_WavesCalculatedThisFrame = true;
	
	RwRGBA color;
	
	color.red   = TimeCycle_GetWaterRed();
	color.green = TimeCycle_GetWaterGreen();
	color.blue  = TimeCycle_GetWaterBlue();
	color.alpha = TimeCycle_GetWaterAlpha();
	
	WaterLevel_PreCalcWavySector(color);
	
	if ( CullZones_WaterFudge() )
	{
		WaterLevel_MaskCalculatedThisFrame = false;
		return;
	}
	
	// Build the wavy-mask direction from the camera rendering water
	//+ rouz edit (ChatGPT)
	// Delegate the horizontal direction to the C implementation
	CVector CamFwdDir = NormalisedHorizontal(GetWaterRenderCameraForward());
	
	CVector renderCameraPosition = GetWaterRenderCameraPosition();
	float fCamX = renderCameraPosition.x - SMALL_SECTOR_SIZE;
	float fCamY = renderCameraPosition.y - SMALL_SECTOR_SIZE;
	//- rouz edit (ChatGPT)
	
	//1.4144272f; 1.4144f;
	float signX = CamFwdDir.x * 1.4144272f;
	float signY = CamFwdDir.y * 1.4144272f;
	
	// Delegate the limit to the C implementation
	signX = General_ClampFloat(signX, -1.0f, 1.0f);
	fCamX += 0.4f * signX * (float)(SMALL_SECTOR_SIZE * 2.0f);

	// Delegate the limit to the C implementation
	signY = General_ClampFloat(signY, -1.0f, 1.0f);
	fCamY += 0.4f * signY * (float)(SMALL_SECTOR_SIZE * 2.0f);
	
	int32 nBlock;
	
	int32 BlockX = WATER_TO_SMALL_SECTOR_X(fCamX + WATER_X_OFFSET) + 1;
	int32 BlockY = WATER_TO_SMALL_SECTOR_Y(fCamY                 ) + 1;
	
	ASSERT( BlockX >= 0 && BlockX < MAX_SMALL_SECTORS );
	ASSERT( BlockY >= 0 && BlockY < MAX_SMALL_SECTORS );
	
	if ( _IsColideWithBlock(BlockX, BlockY, &nBlock) )
	{
		float fMaskX = Floor(fCamX / 2.0f) * 2.0f;
		float fMaskY = Floor(fCamY / 2.0f) * 2.0f;

		float fSectorX = WATER_FROM_SMALL_SECTOR_X(BlockX) - WATER_X_OFFSET;
		float fSectorY = WATER_FROM_SMALL_SECTOR_Y(BlockY);
		
		if ( WaterLevel_PreCalcWavyMask( fMaskX, fMaskY, WaterLevel_ms_aWaterZs[nBlock],
				fSectorX, fSectorY, fCamX, fCamY, CamFwdDir.x, CamFwdDir.y, color ) )
        {
			WaterLevel_PreCalculatedMaskPosn.x = fMaskX;
			WaterLevel_PreCalculatedMaskPosn.y = fMaskY;
			WaterLevel_PreCalculatedMaskPosn.z = WaterLevel_ms_aWaterZs[nBlock] + 0.05f;
			
			WaterLevel_MaskCalculatedThisFrame = true;
		}
		else
			WaterLevel_MaskCalculatedThisFrame = false;
	}
	else
		WaterLevel_MaskCalculatedThisFrame = false;
}

static bool
WaterLevel_PreCalcWavySector(RwRGBA color)
{	
	float fAngle = ((*Timer_GetTimeInMilliseconds()) & 4095) * (TWOPI / 4096.0f);
	
	RpGeometry *wavyGeometry   = RpAtomicGetGeometry(WaterLevel_ms_pWavyAtomic);

	RwTexCoords *wavyTexCoords = RpGeometryGetVertexTexCoords(wavyGeometry, rwTEXTURECOORDINATEINDEX0);
	RpMorphTarget *wavyMorph   = RpGeometryGetMorphTarget(wavyGeometry, 0);
	
	RwRGBA *wavyPreLight       = RpGeometryGetPreLightColors(wavyGeometry);
	RwV3d *wavyMorphVerts      = RpMorphTargetGetVertices(wavyMorph);
	RwV3d *wavyMorphNormals    = RpMorphTargetGetVertexNormals(wavyMorph);
	
	if ( !WaterLevel_m_bRenderSeaBed )
		RpGeometryLock(wavyGeometry, rpGEOMETRYLOCKVERTICES
									|rpGEOMETRYLOCKNORMALS
									|rpGEOMETRYLOCKPRELIGHT
									|rpGEOMETRYLOCKTEXCOORDS);
	
	// Keep wave normals consistent with the active camera pass
	//+ rouz edit (ChatGPT)
	CVector camPosUp = GetWaterRenderCameraForward();
	//- rouz edit (ChatGPT)
		
	float randomDampInv2 = (1.0f - fRandomDamp) * 2.0f;
	
	float randomMove = 1.0f / (16.0f * fRandomMoveDiv);
	
	float wind     = Weather_WindClipped * 0.4f + 0.2f;
	float waveWind = Weather_WindClipped * fWave2Ampl + 0.05f;

	// Delegate the slopes of the waves to the C implementation
	float waveA, waveB;
	WaterMath_WaveSlopes(camPosUp.x, camPosUp.y, Weather_WindClipped, fNormalDirectionScalar1, fNormMult, fNormalDirectionScalar2, fNormMultB, fWave2NormScale, &waveA, &waveB);

	
	CVector vA = { 1.0f, 0.0f, 0.0f };
	CVector vB = { 0.0f, 1.0f, 0.0f };
			
	for ( int32 i = 0; i < 17; i++ )
	{
		for ( int32 j = 0; j < 17; j++ )
		{
			wavyTexCoords->u = ((float)(i) / 16.0f) + TEXTURE_ADDV;
			wavyTexCoords->v = ((float)(j) / 16.0f) + TEXTURE_ADDU;

			*wavyPreLight = color; // rouz edit (Claude)
			
			if ( i > 0 && i < 16 && j > 0 && j < 16 )
			{
				wavyMorphVerts->x += General_GetRandomNumberInRangeFloat(-1.0f, 1.0f) * randomMove;
				wavyMorphVerts->x *= fRandomDamp;
				wavyMorphVerts->x += (float)(i) * randomDampInv2;
				
				wavyMorphVerts->y += General_GetRandomNumberInRangeFloat(-1.0f, 1.0f) * randomMove;
				wavyMorphVerts->y *= fRandomDamp;
				wavyMorphVerts->y += (float)(j) * randomDampInv2;
			}
			
			float morphVertXHalf = ( i == 16 ) ? 0.0f : 0.5f * wavyMorphVerts->x;
			float morphVertYHalf = ( j == 16 ) ? 0.0f : 0.5f * wavyMorphVerts->y;
			
			// Delegate the angles of the waves to the C implementation
			float waveMulA, waveMulB;
			WaterMath_WaveAngles(morphVertXHalf, morphVertYHalf, fAngle, fWave2InvLength, &waveMulA, &waveMulB);
	
			// Delegate the heights of the vertex and its tangents to the C implementation
			WaterMath_WaveHeights(waveMulA, waveMulB, wind, waveWind, waveA, waveB, &wavyMorphVerts->z, &vA.z, &vB.z);

			CVector norm = CrossProduct(vA, vB);
			norm.Normalise();

			wavyMorphNormals->x = norm.x;
			wavyMorphNormals->y = norm.y;
			wavyMorphNormals->z = norm.z;

			++wavyPreLight;
			++wavyTexCoords;

			++wavyMorphVerts;
			++wavyMorphNormals;
		}
	}

	RpGeometryUnlock(wavyGeometry);
	
	return true;
}

static bool
WaterLevel_PreCalcWavyMask(float fX, float fY, float fZ,
		float fSectorX, float fSectorY,
		float fCamPosX, float fCamPosY,
		float fCamDirX, float fCamDirY,
		RwRGBA color)
{
	CVector vecSectorPos = V3(fX + (MAX_LARGE_SECTORS/2), fY + (MAX_LARGE_SECTORS/2), fZ + 2.0f);
	
	if ( Occlusion_IsAABoxOccluded(vecSectorPos, MAX_LARGE_SECTORS, MAX_LARGE_SECTORS, 4.0f) )
		return false;
	
	Floor(fX / MAX_LARGE_SECTORS);
	Floor(fY / MAX_LARGE_SECTORS);
	
	RpGeometry    *wavyGeometry  = RpAtomicGetGeometry(WaterLevel_ms_pWavyAtomic);
	RpMorphTarget *wavyMorph     = RpGeometryGetMorphTarget(wavyGeometry, 0);
	RwV3d *wavyMorphVerts        = RpMorphTargetGetVertices(wavyMorph);
	RwV3d *wavyMorphNormals      = RpMorphTargetGetVertexNormals(wavyMorph);
	
	RpGeometry    *maskGeometry  = RpAtomicGetGeometry(WaterLevel_ms_pMaskAtomic);
	RwTexCoords   *maskTexCoords = RpGeometryGetVertexTexCoords(maskGeometry, rwTEXTURECOORDINATEINDEX0);
	RwRGBA        *maskPreLight  = RpGeometryGetPreLightColors(maskGeometry);
	RpMorphTarget *maskMorph     = RpGeometryGetMorphTarget(maskGeometry, 0);
	RwV3d *maskMorphVerts        = RpMorphTargetGetVertices(maskMorph);
	RwV3d *maskMorphNormals      = RpMorphTargetGetVertexNormals(maskMorph);

	if ( !WaterLevel_m_bRenderSeaBed )
		RpGeometryLock(maskGeometry, rpGEOMETRYLOCKVERTICES | rpGEOMETRYLOCKNORMALS | rpGEOMETRYLOCKPRELIGHT | rpGEOMETRYLOCKTEXCOORDS);
	
	
	float fMinSparkZ = (fWave2Ampl * Weather_WindClipped + 0.05f + 
			0.4f * Weather_WindClipped + 0.2) * (1.0f - 0.02f * Weather_SunGlare);
	
	int32 randval = General_GetRandomNumber() & 255;

	int16 nX = _RoundValue((int32)((fX - fSectorX) * 0.5f) - 1);
	int16 nY = _RoundValue((int32)((fY - fSectorY) * 0.5f) - 1);
	
	int16 idxX = nX;

	for ( int32 i = 0; i < 17; i++ )
	{		
		int16 idxY = nY;

		if ( ++idxX > 16 )
				idxX -= 16;
			
		for ( int32 j = 0; j < 17; j++ )
		{
			if ( ++idxY > 16 )
				idxY -= 16;
			
			const int32 a = (0*16);
			const int32 b = (1*16);
			const int32 c = (33*16);
			const int32 d = (34*16);
			
			int32 base = (i*33+j);
			
			maskTexCoords[base+a].v = (float)(j) / 32 + ((fCamPosY - fY) / 64);
			maskTexCoords[base+c].v = maskTexCoords[base+a].v;
			maskTexCoords[base+d].v = maskTexCoords[base+a].v + 0.5f;
			maskTexCoords[base+b].v = maskTexCoords[base+d].v;
			
			maskTexCoords[base+a].u = (float)(i) / 32 + ((fCamPosX - fX) / 64);
			maskTexCoords[base+b].u = maskTexCoords[base+a].u;
			maskTexCoords[base+d].u = maskTexCoords[base+a].u + 0.5f;
			maskTexCoords[base+c].u = maskTexCoords[base+d].u;
			
			maskMorphVerts[base+a].x = (wavyMorphVerts[idxY + (17 * idxX)].x - (float)idxX * 2.0f) + ((float)(i) * 2.0f);
			maskMorphVerts[base+b].x = maskMorphVerts[base+a].x;
			maskMorphVerts[base+c].x = maskMorphVerts[base+a].x + SMALL_SECTOR_SIZE;
			maskMorphVerts[base+d].x = maskMorphVerts[base+c].x;
			
			maskMorphVerts[base+a].y = (wavyMorphVerts[idxY + (17 * idxX)].y - (float)idxY * 2.0f) + ((float)(j) * 2.0f);
			maskMorphVerts[base+c].y = maskMorphVerts[base+a].y;
			maskMorphVerts[base+b].y = maskMorphVerts[base+a].y + SMALL_SECTOR_SIZE;
			maskMorphVerts[base+d].y = maskMorphVerts[base+b].y;
			
			maskMorphVerts[base+a].z = wavyMorphVerts[idxY + (17 * idxX)].z;
			maskMorphVerts[base+d].z = maskMorphVerts[base+a].z;
			maskMorphVerts[base+c].z = maskMorphVerts[base+d].z;
			maskMorphVerts[base+b].z = maskMorphVerts[base+c].z;
			
			//+ rouz edit (ChatGPT)
			// Emit gameplay water spark particles only during the primary camera pass
			if ( !IsRenderingEnvironmentMapWater() && maskMorphVerts[base].z > fMinSparkZ )
			//- rouz edit (ChatGPT)
			{
				switch ( (i + j + randval) & 3 )
				{
					case 0:
						{
							CVector vecPos = V3(fX + maskMorphVerts[base+a].x, fY + maskMorphVerts[base+a].y, fZ + maskMorphVerts[base+a].z + 0.12f);

							{ CVector camFwd = CamForward(); vecPos.x -= 0.05f * camFwd.x; vecPos.y -= 0.05f * camFwd.y; vecPos.z -= 0.05f * camFwd.z; } // rouz edit (Claude)
							
							Particle_AddParticle(PARTICLE_WATER_SPARK,
								&vecPos,
								&WaterZeroVec,
								nil,
								0.0f,
								15,
								General_GetRandomNumberInRangeInt(-90, 90),
								0,
								0);
						}
						break;

					case 1:
						{
							CVector vecPos = V3(fX + maskMorphVerts[base+c].x, fY + maskMorphVerts[base+c].y, fZ + maskMorphVerts[base+c].z + 0.12f);

							{ CVector camFwd = CamForward(); vecPos.x -= 0.05f * camFwd.x; vecPos.y -= 0.05f * camFwd.y; vecPos.z -= 0.05f * camFwd.z; } // rouz edit (Claude)
							
							Particle_AddParticle(PARTICLE_WATER_SPARK,
								&vecPos,
								&WaterZeroVec,
								nil,
								0.0f,
								15,
								General_GetRandomNumberInRangeInt(-90, 90),
								0,
								0);
						}
						break;

					case 2:
						{
							CVector vecPos = V3(fX + maskMorphVerts[base+b].x, fY + maskMorphVerts[base+b].y, fZ + maskMorphVerts[base+b].z + 0.12f);

							{ CVector camFwd = CamForward(); vecPos.x -= 0.05f * camFwd.x; vecPos.y -= 0.05f * camFwd.y; vecPos.z -= 0.05f * camFwd.z; } // rouz edit (Claude)
							
							Particle_AddParticle(PARTICLE_WATER_SPARK,
								&vecPos,
								&WaterZeroVec,
								nil,
								0.0f,
								15,
								General_GetRandomNumberInRangeInt(-90, 90),
								0,
								0);
						}
						break;

					case 3:
						{
							CVector vecPos = V3(fX + maskMorphVerts[base+d].x, fY + maskMorphVerts[base+d].y, fZ + maskMorphVerts[base+d].z + 0.12f);

							{ CVector camFwd = CamForward(); vecPos.x -= 0.05f * camFwd.x; vecPos.y -= 0.05f * camFwd.y; vecPos.z -= 0.05f * camFwd.z; } // rouz edit (Claude)
							
							Particle_AddParticle(PARTICLE_WATER_SPARK,
								&vecPos,
								&WaterZeroVec,
								nil,
								0.0f,
								15,
								General_GetRandomNumberInRangeInt(-90, 90),
								0,
								0);
						}
						break;
				}
			}

			maskMorphNormals[base+a].x = wavyMorphNormals[idxY + (17 * idxX)].x;
			maskMorphNormals[base+a].y = wavyMorphNormals[idxY + (17 * idxX)].y;
			maskMorphNormals[base+a].z = wavyMorphNormals[idxY + (17 * idxX)].z;
			
			maskMorphNormals[base+d].x = maskMorphNormals[base+a].x;
			maskMorphNormals[base+d].y = maskMorphNormals[base+a].y;
			maskMorphNormals[base+d].z = maskMorphNormals[base+a].z;
			
			maskMorphNormals[base+c].x = maskMorphNormals[base+d].x;
			maskMorphNormals[base+c].y = maskMorphNormals[base+d].y;
			maskMorphNormals[base+c].z = maskMorphNormals[base+d].z;
			
			maskMorphNormals[base+b].x = maskMorphNormals[base+c].x;
			maskMorphNormals[base+b].y = maskMorphNormals[base+c].y;
			maskMorphNormals[base+b].z = maskMorphNormals[base+c].z;
	  
			maskPreLight[base+a].red   = color.red;
			maskPreLight[base+a].green = color.green;
			maskPreLight[base+a].blue  = color.blue;
			maskPreLight[base+a].alpha = color.alpha;
			
			maskPreLight[base+d].red   = maskPreLight[base+a].red;
			maskPreLight[base+d].green = maskPreLight[base+a].green;
			maskPreLight[base+d].blue  = maskPreLight[base+a].blue;
			maskPreLight[base+d].alpha = maskPreLight[base+a].alpha;
			
			maskPreLight[base+c].red   = maskPreLight[base+d].red;
			maskPreLight[base+c].green = maskPreLight[base+d].green;
			maskPreLight[base+c].blue  = maskPreLight[base+d].blue;
			maskPreLight[base+c].alpha = maskPreLight[base+d].alpha;
			
			maskPreLight[base+b].red   = maskPreLight[base+c].red;
			maskPreLight[base+b].green = maskPreLight[base+c].green;
			maskPreLight[base+b].blue  = maskPreLight[base+c].blue;
			maskPreLight[base+b].alpha = maskPreLight[base+c].alpha;
		}
	}
	
	RpGeometryUnlock(maskGeometry);
	return true;
}
#endif

void
WaterLevel_RenderBoatWakes(void)
{
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void *)gpWaterWakeRaster);
#ifndef PC_WATER
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
#endif

#ifdef _XBOX
	// TODO save and restore rwRENDERSTATESRCBLEND rwRENDERSTATEDESTBLEND
#endif

	// Preserve the main camera's wake selection while choosing boats for a reflection render
	//+ rouz edit (ChatGPT)
	CBoat *savedWakeBoats[ARRAY_SIZE(Boat_apFrameWakeGeneratingBoats)];
	bool restoreWakeBoatList = false;
#if defined(LIBRW) && defined(EXTENDED_PIPELINES)
	if(CustomPipes_IsRenderingEnvMap() && CustomPipes_GetEnvMapCam()){ // rouz edit (Claude)
		// Copy the main camera list before FillBoatList replaces it for the reflection camera
		for(int32 i = 0; i < ARRAY_SIZE(Boat_apFrameWakeGeneratingBoats); i++)
			savedWakeBoats[i] = Boat_apFrameWakeGeneratingBoats[i]; // rouz edit (Claude)
		restoreWakeBoatList = true;
	}
#endif
	//- rouz edit (ChatGPT)
	Boat_FillBoatList();
	
	float fWakeZ = 5.97f;
	float fWakeLifeTimeMult = 0.01f / Boat_WAKE_LIFETIME;
	
	for ( int32 idx = 0; idx < ARRAY_SIZE(Boat_apFrameWakeGeneratingBoats); idx++ )
	{
		CBoat *pBoat = Boat_apFrameWakeGeneratingBoats[idx]; // rouz edit (Claude)

		if ( pBoat == nil )
			break;

		CVector2D vecDistA = V2(MAT(pBoat)->fx, MAT(pBoat)->fy); // rouz edit (Claude)


		float fSize = ((CColModel*)((CBaseModelInfoData*)ModelRegistry_Get(ENT(pBoat)->m_modelIndex))->m_colModel)->boundingBox.max.z
				* 0.65f;
		
		if ( ENT(pBoat)->m_modelIndex == MI_SKIMMER)
			fSize *= 0.4f;
		
		float fAplhaA = 255.0f;
		float fSizeA = fSize;
		float fAplhaB;
		float fSizeB;
		
		for ( int32 wake = 1; wake < BOAT(pBoat)->m_nNumWakePoints; wake++ )
		{
			bool bRender = true;
			
			float fTimeleft = Boat_WAKE_LIFETIME - BOAT(pBoat)->m_afWakePointLifeTime[wake];

			// Delegate the size of the wake point to the C implementation
			fSizeB = WaterMath_WakeSizeInIntervals(wake, fSize, fWakeLifeTimeMult, fTimeleft, Boat_MIN_WAKE_INTERVAL);
			
			if ( wake == BOAT(pBoat)->m_nNumWakePoints - 1 )
			{
				// set alpha to 0 if it's last point
				fAplhaB = 0.0f;
			}
			else
			{
				// clip (-100, 500), less lifetime - less val
				// Delegate the alpha of the wake point to the C implementation
				fAplhaB = WaterMath_WakeAlpha(Boat_WAKE_LIFETIME, BOAT(pBoat)->m_afWakePointLifeTime[wake]);
			}

			CVector2D vecDistB = V2(BOAT(pBoat)->m_avec2dWakePoints[wake - 1].x - BOAT(pBoat)->m_avec2dWakePoints[wake].x, BOAT(pBoat)->m_avec2dWakePoints[wake - 1].y - BOAT(pBoat)->m_avec2dWakePoints[wake].y); // rouz edit (Claude)

			float fScal = V2MagSqr(vecDistB);
			
			// normalize if distance between points is greater than 3

			// Delegate the normalisation of the direction to the C implementation
			{
				float dirB[2] = { vecDistB.x, vecDistB.y };
				bRender = WaterMath_NormaliseWakeDirection(dirB, fScal);
				vecDistB.x = dirB[0];
				vecDistB.y = dirB[1];
			}
			
			// Delegate the corners of the wake segment to the C implementation
			const float wakeA[2] = { BOAT(pBoat)->m_avec2dWakePoints[wake - 1].x, BOAT(pBoat)->m_avec2dWakePoints[wake - 1].y };
			const float wakeB[2] = { BOAT(pBoat)->m_avec2dWakePoints[wake].x, BOAT(pBoat)->m_avec2dWakePoints[wake].y };
			const float distAC[2] = { vecDistA.x, vecDistA.y };
			const float distBC[2] = { vecDistB.x, vecDistB.y };
			float cornersC[8];
			WaterMath_WakeSegmentCorners(wakeA, wakeB, fSizeA, fSizeB, distAC, distBC, cornersC);
			CVector2D vecAA = V2(cornersC[0], cornersC[1]);
			CVector2D vecAB = V2(cornersC[2], cornersC[3]);
			CVector2D vecBA = V2(cornersC[4], cornersC[5]);
			CVector2D vecBB = V2(cornersC[6], cornersC[7]);
			
			if ( bRender )
				WaterLevel_RenderWakeSegment(vecAA, vecAB, vecBA, vecBB, fSizeA, fSizeB, fAplhaA, fAplhaB, fWakeZ);
			
			vecDistA = vecDistB;
			fSizeA = fSizeB;
			
			fAplhaB = fAplhaA;
		}
	}
	
	WaterLevel_RenderAndEmptyRenderBuffer();
	// Restore the main camera's wake selection after drawing reflection wakes
	//+ rouz edit (ChatGPT)
	if(restoreWakeBoatList){
		for(int32 i = 0; i < ARRAY_SIZE(Boat_apFrameWakeGeneratingBoats); i++)
			Boat_apFrameWakeGeneratingBoats[i] = savedWakeBoats[i]; // rouz edit (Claude)
	}
	//- rouz edit (ChatGPT)
}

static inline float
_GetWindedWave(float fX, float fY)
{
	float fAngle = ((*Timer_GetTimeInMilliseconds()) & 4095) * (TWOPI / 4096.0f);	
	float x = WATER_HUGE_X(fX + WATER_X_OFFSET);
	float y = WATER_HUGE_Y(fY);
	
	float fWindFactor = (Weather_WindClipped * 0.4f + 0.2f);
	float fWave = Sin(( (x - Floor(x)) + (y - Floor(y)) ) * TWOPI + fAngle);

	return fWindFactor * fWave;
}

static void
WaterLevel_RenderWakeSegment(CVector2D vecA, CVector2D vecB, CVector2D vecC, CVector2D vecD,
		float fSizeA, float fSizeB,
		float fAlphaA, float fAlphaB,
		float fWakeZ)
{
	for ( int32 i = 0; i < 4; i++ )
	{
		if ( TempBufferIndicesStored >= TEMPBUFFERINDEXSIZE-6 || TempBufferVerticesStored >= TEMPBUFFERVERTSIZE-4 )
			WaterLevel_RenderAndEmptyRenderBuffer();
		
		float fCurStep = (float)i       / 4;
		float fNxtStep = (float)(i + 1) / 4;
		
		float fLeftCurStep = 1.0f - fCurStep;
		float fLeftNxtStep = 1.0f - fNxtStep;

		uint8 AlphaA = (uint32)(fAlphaA * aAlphaFade[i]    );
		uint8 AlphaB = (uint32)(fAlphaA * aAlphaFade[i + 1]);
		uint8 AlphaC = (uint32)(fAlphaB * aAlphaFade[i + 1]);
		uint8 AlphaD = (uint32)(fAlphaB * aAlphaFade[i]    );

		CVector2D PosA = V2Add(V2Scale(vecB, fCurStep), V2Scale(vecA, fLeftCurStep));
		CVector2D PosB = V2Add(V2Scale(vecB, fNxtStep), V2Scale(vecA, fLeftNxtStep));
		CVector2D PosC = V2Add(V2Scale(vecC, fNxtStep), V2Scale(vecD, fLeftNxtStep));
		CVector2D PosD = V2Add(V2Scale(vecC, fCurStep), V2Scale(vecD, fLeftCurStep));

		float fUA = (PosA.x / 4) + _TEXTURE_WAKE_ADDU;
		float fVA = (PosA.y / 4) + _TEXTURE_WAKE_ADDV;

		float fUB = (PosB.x / 4) + _TEXTURE_WAKE_ADDU;
		float fVB = (PosB.y / 4) + _TEXTURE_WAKE_ADDV;

		float fUC = (PosC.x / 4) + _TEXTURE_WAKE_ADDU;
		float fVC = (PosC.y / 4) + _TEXTURE_WAKE_ADDV;

		float fUD = (PosD.x / 4) + _TEXTURE_WAKE_ADDU;
		float fVD = (PosD.y / 4) + _TEXTURE_WAKE_ADDV;
		
#define MIN4(a, b, c, d) (Min((a), Min((b), Min((c), (d)))))
		float fMinU = Floor(MIN4(fUA, fUB, fUC, fUD));
		float fMinV = Floor(MIN4(fVA, fVB, fVC, fVD));
#undef MIN4

		float fZA = _GetWindedWave(PosA.x, PosA.y) + fWakeZ;
		float fZB = _GetWindedWave(PosB.x, PosB.y) + fWakeZ;
		float fZC = _GetWindedWave(PosC.x, PosC.y) + fWakeZ;
		float fZD = _GetWindedWave(PosD.x, PosD.y) + fWakeZ;
	
		int32 vidx = TempBufferVerticesStored;
	
		RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 0], PosA.x, PosA.y, fZA);
		RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 0], fUA - fMinU);
		RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 0], fVA - fMinV);
		RwIm3DVertexSetRGBA (&TempBufferRenderVertices[vidx + 0], 255, 255, 255, AlphaA);

		RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 1], PosB.x, PosB.y, fZB);
		RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 1], fUB - fMinU);
		RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 1], fVB - fMinV);
		RwIm3DVertexSetRGBA (&TempBufferRenderVertices[vidx + 1], 255, 255, 255, AlphaB);

		RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 2], PosC.x, PosC.y, fZC);
		RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 2], fUC - fMinU);
		RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 2], fVC - fMinV);
		RwIm3DVertexSetRGBA (&TempBufferRenderVertices[vidx + 2], 255, 255, 255, AlphaC);

		RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 3], PosD.x, PosD.y, fZD);
		RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 3], fUD - fMinU);
		RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 3], fVD - fMinV);
		RwIm3DVertexSetRGBA (&TempBufferRenderVertices[vidx + 3], 255, 255, 255, AlphaD);
		
		int32 iidx = TempBufferIndicesStored;
	
		TempBufferRenderIndexList[iidx + 0] = TempBufferVerticesStored + 0;
		TempBufferRenderIndexList[iidx + 1] = TempBufferVerticesStored + 2;
		TempBufferRenderIndexList[iidx + 2] = TempBufferVerticesStored + 1;
		TempBufferRenderIndexList[iidx + 3] = TempBufferVerticesStored + 0;
		TempBufferRenderIndexList[iidx + 4] = TempBufferVerticesStored + 3;
		TempBufferRenderIndexList[iidx + 5] = TempBufferVerticesStored + 2;
		
		TempBufferVerticesStored += 4;
	
		TempBufferIndicesStored += 6;
	}
}

static void
WaterLevel_RenderOneSlopedUnderWaterPoly(float fX, float fY, float fZ, RwRGBA color)
{
	// Fade the underwater slope relative to the camera rendering it
	//+ rouz edit (ChatGPT)
	CVector renderCameraPosition = GetWaterRenderCameraPosition();
	CVector2D camPos = V2(renderCameraPosition.x, renderCameraPosition.y);
	//- rouz edit (ChatGPT)
	
	float fDistA = V2Mag(V2Sub(V2(fX, fY), camPos))                                       + -140.0f;
	float fDistB = V2Mag(V2Sub(V2(fX, fY + HUGE_SECTOR_SIZE), camPos))                    + -140.0f;
	float fDistC = V2Mag(V2Sub(V2(fX + HUGE_SECTOR_SIZE, fY + HUGE_SECTOR_SIZE), camPos)) + -140.0f;
	float fDistD = V2Mag(V2Sub(V2(fX + HUGE_SECTOR_SIZE, fY), camPos))                    + -140.0f;
	
#ifndef PC_WATER
#define CALCSEABED(v, d) \
		{ \
			if ( d < 0.0f ) \
				v = 0.1f + fSeaBedZ; \
			else if ( d > 240.0f ) \
				v = 0.1f; \
			else \
				v = 0.1f + ((fSeaBedZ * (240.0f - d)) / 240.0f); \
		}
#else
	#define CALCSEABED(v, d)	\
		{	\
		v = 0.1f;	\
		if ( d < 0.0f )	\
			v += fSeaBedZ;	\
		else if ( d <= 240.0f )	\
			v += (fSeaBedZ / 240.0f) * (240.0f - d);	\
		}
#endif
	float fSeaBedA, fSeaBedB, fSeaBedC, fSeaBedD;
	
	CALCSEABED(fSeaBedA, fDistA);
	CALCSEABED(fSeaBedB, fDistB);
	CALCSEABED(fSeaBedC, fDistC);
	CALCSEABED(fSeaBedD, fDistD);
	
	#undef CALCSEABED
	
	if ( TempBufferIndicesStored >= TEMPBUFFERINDEXSIZE-6 || TempBufferVerticesStored >= TEMPBUFFERVERTSIZE-4 )
		WaterLevel_RenderAndEmptyRenderBuffer();
	
	int32 vidx = TempBufferVerticesStored;
	
	RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 0], fX, fY, fZ - _fWaterZOffset - fSeaBedA);
	RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 0], 0.0f);
	RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 0], 0.0f);
	RwIm3DVertexSetRGBA(&TempBufferRenderVertices[vidx + 0], color.red, color.green, color.blue, 255);
	
	RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 1], fX, fY + HUGE_SECTOR_SIZE, fZ - _fWaterZOffset - fSeaBedB);
	RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 1], 0.0f);
	RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 1], 4.0f);
	RwIm3DVertexSetRGBA(&TempBufferRenderVertices[vidx + 1], color.red, color.green, color.blue, 255);
	
	RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 2], fX + HUGE_SECTOR_SIZE, fY + HUGE_SECTOR_SIZE, fZ - _fWaterZOffset - fSeaBedC);
	RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 2], 4.0f);
	RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 2], 4.0f);
	RwIm3DVertexSetRGBA(&TempBufferRenderVertices[vidx + 2], color.red, color.green, color.blue, 255);
	
	RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 3], fX + HUGE_SECTOR_SIZE, fY, fZ - _fWaterZOffset - fSeaBedD);
	RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 3], 4.0f);
	RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 3], 0.0f);
	RwIm3DVertexSetRGBA(&TempBufferRenderVertices[vidx + 3], color.red, color.green, color.blue, 255);
	
	int32 iidx = TempBufferIndicesStored;

	TempBufferRenderIndexList[iidx + 0] = TempBufferVerticesStored + 0;
	TempBufferRenderIndexList[iidx + 1] = TempBufferVerticesStored + 2;
	TempBufferRenderIndexList[iidx + 2] = TempBufferVerticesStored + 1;
	TempBufferRenderIndexList[iidx + 3] = TempBufferVerticesStored + 0;
	TempBufferRenderIndexList[iidx + 4] = TempBufferVerticesStored + 3;
	TempBufferRenderIndexList[iidx + 5] = TempBufferVerticesStored + 2;
	
	TempBufferVerticesStored += 4;

	TempBufferIndicesStored += 6;
}

static void
WaterLevel_RenderOneFlatSmallWaterPolyBlended(float fX, float fY, float fZ, float fCamX, float fCamY,
		RwRGBA color, RwRGBA colorTrans,
		float fDrawDist)
{
	if ( TempBufferIndicesStored >= TEMPBUFFERINDEXSIZE-6 || TempBufferVerticesStored >= TEMPBUFFERVERTSIZE-4 )
		WaterLevel_RenderAndEmptyRenderBuffer();
	
	int32 vidx = TempBufferVerticesStored;
	
	float fBlendDrawDist = fDrawDist + fStartBlendDistanceAdd;
	
	float fDistStartX = SQR(fX                       - fCamX);
	float fDistStartY = SQR(fY                       - fCamY);
	float fDistEndX   = SQR((fX + SMALL_SECTOR_SIZE) - fCamX);
	float fDistEndY   = SQR((fY + SMALL_SECTOR_SIZE) - fCamY);
	
	
	// Delegate the alpha blend of the corner to the C implementation
	float fAlphaBlendMulA = WaterMath_FlatWaterBlend(fDistStartX, fDistStartY, fFlatWaterBlendRange, fBlendDrawDist, fMinWaterAlphaMult);
	// Delegate the alpha blend of the corner to the C implementation
	float fAlphaBlendMulB = WaterMath_FlatWaterBlend(fDistStartX, fDistEndY, fFlatWaterBlendRange, fBlendDrawDist, fMinWaterAlphaMult);
	// Delegate the alpha blend of the corner to the C implementation
	float fAlphaBlendMulC = WaterMath_FlatWaterBlend(fDistEndX, fDistEndY, fFlatWaterBlendRange, fBlendDrawDist, fMinWaterAlphaMult);
	// Delegate the alpha blend of the corner to the C implementation
	float fAlphaBlendMulD = WaterMath_FlatWaterBlend(fDistEndX, fDistStartY, fFlatWaterBlendRange, fBlendDrawDist, fMinWaterAlphaMult);


	RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 0], fX, fY, fZ - _fWaterZOffset);
	RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 0], TEXTURE_ADDU);
	RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 0], TEXTURE_ADDV);
	RwIm3DVertexSetRGBA(&TempBufferRenderVertices[vidx + 0], color.red, color.green, color.blue,
		(colorTrans.alpha + (color.alpha - colorTrans.alpha) * (uint8)(int32)fAlphaBlendMulA));
	
	RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 1], fX, fY + SMALL_SECTOR_SIZE, fZ - _fWaterZOffset);
	RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 1], TEXTURE_ADDU);
	RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 1], TEXTURE_ADDV + 1.0f);
	RwIm3DVertexSetRGBA(&TempBufferRenderVertices[vidx + 1], color.red, color.green, color.blue,
		(colorTrans.alpha + (color.alpha - colorTrans.alpha) * (uint8)(int32)fAlphaBlendMulB));
	
	RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 2], fX + SMALL_SECTOR_SIZE, fY + SMALL_SECTOR_SIZE, fZ - _fWaterZOffset);
	RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 2], TEXTURE_ADDU + 1.0f);
	RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 2], TEXTURE_ADDV + 1.0f);
	RwIm3DVertexSetRGBA(&TempBufferRenderVertices[vidx + 2], color.red, color.green, color.blue,
		(colorTrans.alpha + (color.alpha - colorTrans.alpha) * (uint8)(int32)fAlphaBlendMulC));
	
	RwIm3DVertexSetPos  (&TempBufferRenderVertices[vidx + 3], fX + SMALL_SECTOR_SIZE, fY, fZ - _fWaterZOffset);
	RwIm3DVertexSetU    (&TempBufferRenderVertices[vidx + 3], TEXTURE_ADDU + 1.0f);
	RwIm3DVertexSetV    (&TempBufferRenderVertices[vidx + 3], TEXTURE_ADDV);
	RwIm3DVertexSetRGBA(&TempBufferRenderVertices[vidx + 3], color.red, color.green, color.blue,
		(colorTrans.alpha + (color.alpha - colorTrans.alpha) * (uint8)(int32)fAlphaBlendMulD));


	int32 iidx = TempBufferIndicesStored;

	TempBufferRenderIndexList[iidx + 0] = TempBufferVerticesStored + 0;
	TempBufferRenderIndexList[iidx + 1] = TempBufferVerticesStored + 2;
	TempBufferRenderIndexList[iidx + 2] = TempBufferVerticesStored + 1;
	TempBufferRenderIndexList[iidx + 3] = TempBufferVerticesStored + 0;
	TempBufferRenderIndexList[iidx + 4] = TempBufferVerticesStored + 3;
	TempBufferRenderIndexList[iidx + 5] = TempBufferVerticesStored + 2;
	
	TempBufferVerticesStored += 4;

	TempBufferIndicesStored += 6;
}

float
WaterLevel_CalcDistanceToWater(float fX, float fY)
{
	const float fSectorMaxRenderDist = 250.0f;
	
	int32 nStartX = WATER_TO_SMALL_SECTOR_X(fX - fSectorMaxRenderDist + WATER_X_OFFSET) - 1;
	int32 nEndX   = WATER_TO_SMALL_SECTOR_X(fX + fSectorMaxRenderDist + WATER_X_OFFSET) + 1;
	int32 nStartY = WATER_TO_SMALL_SECTOR_Y(fY - fSectorMaxRenderDist) - 1;
	int32 nEndY   = WATER_TO_SMALL_SECTOR_Y(fY + fSectorMaxRenderDist) + 1;
	
	nStartX = WaterMath_ClampSectorIndex(nStartX, MAX_SMALL_SECTORS - 1);
	nEndX   = WaterMath_ClampSectorIndex(nEndX, MAX_SMALL_SECTORS - 1);
	nStartY = WaterMath_ClampSectorIndex(nStartY, MAX_SMALL_SECTORS - 1);
	nEndY   = WaterMath_ClampSectorIndex(nEndY, MAX_SMALL_SECTORS - 1);
	
	float fDistSqr = 1.0e10f;
	
	for ( int32 x = nStartX; x <= nEndX; x++ )
	{
		for ( int32 y = nStartY; y <= nEndY; y++ )
		{
			if ( WaterLevel_aWaterFineBlockList[x][y] >= 0 )
			{				
				float fSectorX = WATER_FROM_SMALL_SECTOR_X(x) - WATER_X_OFFSET;
				float fSectorY = WATER_FROM_SMALL_SECTOR_Y(y);
				
				CVector2D vecDist = V2(fSectorX + SMALL_SECTOR_SIZE - fX, fSectorY + SMALL_SECTOR_SIZE - fY);
				
				fDistSqr = Min(V2MagSqr(vecDist), fDistSqr);
			}
		}
	}

	return Clamp(Sqrt(fDistSqr) - 23.0f, 0.0f, fSectorMaxRenderDist);
}

void
WaterLevel_RenderAndEmptyRenderBuffer()
{
	if ( TempBufferVerticesStored )
	{
		LittleTest();

		if ( RwIm3DTransform(TempBufferRenderVertices, TempBufferVerticesStored, nil, rwIM3D_VERTEXUV) )
		{
			RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, TempBufferRenderIndexList, TempBufferIndicesStored);
			RwIm3DEnd();
		}
	}
	
	TempBufferIndicesStored = 0;
	TempBufferVerticesStored = 0;
}

static bool
WaterLevel_GetGroundLevel(CVector vecPosn, float *pfOutLevel, ColData *pData, float fDistance)
{
	CColPoint point;
	CEntity *entity;
	
	CVector lineTop = V3(vecPosn.x, vecPosn.y, vecPosn.z + fDistance); // rouz edit (Claude)
	if ( !World_ProcessVerticalLineP(&lineTop, // rouz edit (Claude)
			-fDistance, &point, &entity, true, false, false, false, true, false, nil) )
		return false;
		
	*pfOutLevel = point.point.z;
	
	if ( pData != nil )
	{
		pData->SurfaceType = point.surfaceB;
		pData->PieceType   = point.pieceB;
	}
	
	return true;
}

static bool
WaterLevel_IsLocationOutOfWorldBounds_WS(CVector vecPosn, int nOffset)
{
	int32 x = (int32)((vecPosn.x / 50.0f) + 48.0f);
	int32 y = (int32)((vecPosn.y / 50.0f) + 40.0f);
	
	return x < nOffset || x >= 80 - nOffset || y < nOffset || y >= 80 - nOffset;
}

static bool
WaterLevel_GetGroundLevel_WS(CVector vecPosn, float *pfOutLevel, ColData *pData, float fDistance)
{
	if ( WaterLevel_IsLocationOutOfWorldBounds_WS(vecPosn, 0) )
		return false;
	else
		return WaterLevel_GetGroundLevel(vecPosn, pfOutLevel, pData, fDistance);
}

static bool
WaterLevel_GetWaterDepth(CVector vecPosn, float *pfDepth, float *pfLevelNoWaves, float *pfGroundLevel)
{
	float fLevelNoWaves;
	float fGroundLevel;
	
	if ( !WaterLevel_GetWaterLevelNoWaves(vecPosn.x, vecPosn.y, vecPosn.z, &fLevelNoWaves) )
		return false;
	
	if ( !WaterLevel_GetGroundLevel(vecPosn, &fGroundLevel, nil, 30.0f) )
		fGroundLevel = -100.0;
	
	if ( pfDepth != nil )
		*pfDepth = fLevelNoWaves - fGroundLevel;

	if ( pfLevelNoWaves != nil )
		*pfLevelNoWaves = fLevelNoWaves;

	if ( pfGroundLevel != nil )
		*pfGroundLevel = fGroundLevel;
	
	return true;
}

void
WaterLevel_RenderSeaBirds()
{
	CVector cur_pos; Camera_GetPosition(&cur_pos); // rouz edit (Claude)
	
	if ( !CullZones_CamNoRain()
		&& !CullZones_PlayerNoRain()
		&& (Weather_NewWeatherType == WEATHER_SUNNY || Weather_NewWeatherType == WEATHER_EXTRA_SUNNY)
		&& Clock_hours > 6 && Clock_hours < 20 )
	{
		static CVector prev_pos = { 0.0f, 0.0f, 0.0f };
		static CVector prev_front = { 0.0f, 0.0f, 0.0f };
		static int32 timecounter;

		if ( WaterLevel_MovedFarther(prev_pos.x - cur_pos.x, prev_pos.y - cur_pos.y, prev_pos.z - cur_pos.z, 1.5f) )
		{
			prev_pos = cur_pos;
			timecounter = (*Timer_GetTimeInMilliseconds());
		}
		else if ( ((*Timer_GetTimeInMilliseconds()) - timecounter) > 5000 )
		{
			static int32 birdgenTime = 0;
			
			if ( ((*Timer_GetTimeInMilliseconds()) - birdgenTime) > 1000 )
			{
				birdgenTime = (*Timer_GetTimeInMilliseconds());
				
				CVector vecPos = cur_pos;
				
				float fAngle = General_GetRandomNumberInRangeFloat(90.0f, 150.0f);
				
				uint16 nSinCosIdx = General_GetRandomNumber() % (PARTICLE_SIN_COS_TABLE_SIZE-1);
				
				float fCos = Particle_m_CosTable[nSinCosIdx];
				float fSin = Particle_m_SinTable[nSinCosIdx];

				vecPos.x += (fCos - fSin) * fAngle;
				vecPos.y += (fSin + fCos) * fAngle;
				vecPos.z += General_GetRandomNumberInRangeFloat(10.0f, 30.0f);
				
				CVector vecDir = V3(General_GetRandomNumberInRangeFloat(-1.0f, 1.0f), General_GetRandomNumberInRangeFloat(-1.0f, 1.0f), 0.0f);
				
				Particle_AddParticle(PARTICLE_BIRD_FRONT, &vecPos, &vecDir, nil, 0.0f, 0, 0, 0, 0);
			}
		}
	}
}

void
WaterLevel_RenderShipsOnHorizon()
{
#ifdef FIX_BUGS
	CVector cur_pos; PlayerInfo_GetPlayerCoors(&cur_pos); // rouz edit (Claude)
#else
	CVector cur_pos = *(CVector*)&MAT(FindPlayerPed())->px; // rouz edit (Claude)
#endif

	static CVector prev_pos = { 0.0f, 0.0f, 0.0f };
	static CVector prev_front = { 0.0f, 0.0f, 0.0f };
	static int32 timecounter;

	if ( WaterLevel_MovedFarther(prev_pos.x - cur_pos.x, prev_pos.y - cur_pos.y, prev_pos.z - cur_pos.z, 1.5f) )
	{
		prev_pos = cur_pos;
		timecounter = (*Timer_GetTimeInMilliseconds());
	}
	else if ( ((*Timer_GetTimeInMilliseconds()) - timecounter) > 5000 )
	{
		static int32 shipgenTime = 0;
		
		if ( ((*Timer_GetTimeInMilliseconds()) - shipgenTime) > 4000 )
		{
			shipgenTime = (*Timer_GetTimeInMilliseconds());
			
			CVector vecPos = cur_pos;
			
			float fAngle = General_GetRandomNumberInRangeFloat(450.0f, 750.0f);
			
			uint16 nSinCosIdx = General_GetRandomNumber() % (PARTICLE_SIN_COS_TABLE_SIZE-1);
			
			float fCos = Particle_m_CosTable[nSinCosIdx];
			float fSin = Particle_m_SinTable[nSinCosIdx];

			vecPos.x += (fCos - fSin) * fAngle;
			vecPos.y += (fSin + fCos) * fAngle;
			
			float fLevelNoWaves;
			
			if ( WaterLevel_GetWaterLevelNoWaves(vecPos.x, vecPos.y, vecPos.z, &fLevelNoWaves) )
			{
				if ( WaterLevel_IsLocationOutOfWorldBounds_WS(vecPos, 1) )
				{
					vecPos.z  = fLevelNoWaves + 9.5f;
					
					CVector vecDir = V3(General_GetRandomNumberInRangeFloat(-0.1f, 0.1f), 0.0f, 0.0f);
					
					Particle_AddParticle(PARTICLE_SHIP_SIDE, &vecPos, &vecDir,
						nil, 0.0f, 0, 0, General_GetRandomNumber() & 7, 0);
				}
			}
		}
	}
}

void
WaterLevel_HandleSeaLifeForms()
{
	if ( Replay_IsPlayingBack() ) // rouz edit (ChatGPT)
		return;
	
	CVector cur_pos = *(CVector*)&MAT(FindPlayerPed())->px; // rouz edit (Claude)

	static CVector prev_pos = { 0.0f, 0.0f, 0.0f };
	static int32 timecounter;
	
	if ( WaterLevel_MovedFarther(prev_pos.x - cur_pos.x, prev_pos.y - cur_pos.y, prev_pos.z - cur_pos.z, 1.5f) )
	{
		prev_pos = cur_pos;
		timecounter = (*Timer_GetTimeInMilliseconds());
	}
	else if ( ((*Timer_GetTimeInMilliseconds()) - timecounter) > 5000 )
	{
	if ( WaterCreatures_IsSpaceForMoreWaterCreatures() ) // rouz edit (ChatGPT)
		{
			for ( int32 i = 0; i < 3; i++ )
			{
				CVector vecPos = cur_pos;
				
				float fAngle = General_GetRandomNumberInRangeFloat(15.0f, 30.0f);
				
				uint16 nSinCosIdx = General_GetRandomNumber() % (PARTICLE_SIN_COS_TABLE_SIZE-1);
				
				float fCos = Particle_m_CosTable[nSinCosIdx];
				float fSin = Particle_m_SinTable[nSinCosIdx];
				
				vecPos.x += (fCos - fSin) * fAngle;
				vecPos.y += (fSin + fCos) * fAngle;
				
				WaterCreatures_CreateOne(&vecPos, -1); // rouz edit (ChatGPT)
			}
		}
	}
	
	WaterCreatures_UpdateAll(); // rouz edit (ChatGPT)
}

void
WaterLevel_HandleBeachToysStuff(void)
{
#ifdef FIX_BUGS
	CVector cur_pos; PlayerInfo_GetPlayerCoors(&cur_pos); // rouz edit (Claude)
#else
	CVector cur_pos = *(CVector*)&MAT(FindPlayerPed())->px; // rouz edit (Claude)
#endif
	
	static bool bBeachBallInit = true;
	static CVector FirstBeachBallPos;
	static bool bLoungeInit = true;
	static CVector FirstLoungePos;
	//+ rouz edit (Claude)
	// Set the first positions on the first call, as the C++ local statics were
	static bool bFirstPosInit = false;
	if ( !bFirstPosInit )
	{
		FirstBeachBallPos = cur_pos;
		FirstLoungePos = cur_pos;
		bFirstPosInit = true;
	}
	//- rouz edit (Claude)
	static CVector prev_pos = { 0.0f, 0.0f, 0.0f };
	static int32 timecounter;

	if ( WaterLevel_MovedFarther(prev_pos.x - cur_pos.x, prev_pos.y - cur_pos.y, prev_pos.z - cur_pos.z, 1.5f) )
	{
		prev_pos = cur_pos;
		timecounter = (*Timer_GetTimeInMilliseconds());
	}
	else if ( ((*Timer_GetTimeInMilliseconds()) - timecounter) > 5000 )
	{
		//+ rouz edit (Claude)
		// Set the toy generation time on first use, as the C++ local static was
		static int32 toygenTime;
		static bool toygenTimeInit = false;
		if ( !toygenTimeInit )
		{
			toygenTime = (*Timer_GetTimeInMilliseconds());
			toygenTimeInit = true;
		}
		//- rouz edit (Claude)
		
		if ( ((*Timer_GetTimeInMilliseconds()) - toygenTime) > 20000 )
		{
			toygenTime = (*Timer_GetTimeInMilliseconds());
			
			if ( bBeachBallInit ||  VMagSqr(V3(cur_pos.x - FirstBeachBallPos.x, cur_pos.y - FirstBeachBallPos.y, cur_pos.z - FirstBeachBallPos.z)) > 6400.0f )
			{
				for ( int32 i = 0; i < 3; i++ )
				{
					CVector vecPos = cur_pos;
					
					float fAngle = General_GetRandomNumberInRangeFloat(20.0f, 35.0f);
					
					uint16 nSinCosIdx = General_GetRandomNumber() % (PARTICLE_SIN_COS_TABLE_SIZE-1);
					
					float fCos = Particle_m_CosTable[nSinCosIdx];
					float fSin = Particle_m_SinTable[nSinCosIdx];
					
					vecPos.x += (fCos - fSin) * fAngle;
					vecPos.y += (fSin + fCos) * fAngle;
					
					if ( Camera_IsSphereVisible(&vecPos, 1.0f) )
					{
						float fWaterLevel;
						
						if ( !WaterLevel_GetWaterLevelImpl(vecPos.x, vecPos.y, vecPos.z, &fWaterLevel, false) )
						{
							float fGroundLevel;
							ColData coldata;
							
							if ( WaterLevel_GetGroundLevel(vecPos, &fGroundLevel, &coldata, 30.0f) )
							{
								if ( coldata.SurfaceType == SURFACE_SAND )
								{
									CEntity *toy = WaterLevel_CreateBeachToy(vecPos, BEACHTOY_BALL);
									
									if ( toy )
									{
										FirstBeachBallPos = cur_pos;
										bBeachBallInit = false;
										i = 10;
									}
								}
							}
						}
					}
				}
			}
			
			if ( bLoungeInit ||  VMagSqr(V3(cur_pos.x - FirstLoungePos.x, cur_pos.y - FirstLoungePos.y, cur_pos.z - FirstLoungePos.z)) > 6400.0f )
			{
				for ( int32 i = 0; i < 5; i++ )
				{
					CVector vecPos = cur_pos;
					
					float fAngle = General_GetRandomNumberInRangeFloat(20.0f, 35.0f);
					
					uint16 nSinCosIdx = General_GetRandomNumber() % (PARTICLE_SIN_COS_TABLE_SIZE-1);
					
					float fCos = Particle_m_CosTable[nSinCosIdx];
					float fSin = Particle_m_SinTable[nSinCosIdx];
					
					vecPos.x += (fCos - fSin) * fAngle;
					vecPos.y += (fSin + fCos) * fAngle;
					
					if ( Camera_IsSphereVisible(&vecPos, 2.0f) )
					{
						float fWaterLevel;
						
						if ( !WaterLevel_GetWaterLevelImpl(vecPos.x, vecPos.y, vecPos.z, &fWaterLevel, false) )
						{
							float fGroundLevel;
							ColData coldata;
							
							if ( WaterLevel_GetGroundLevel(vecPos, &fGroundLevel, &coldata, 30.0f) )
							{
								if ( coldata.SurfaceType == SURFACE_SAND )
								{
									CEntity *toy = WaterLevel_CreateBeachToy(vecPos, BEACHTOY_ANY_LOUNGE);
									if ( toy )
									{
										Placeable_SetHeading(Entity_GetPlaceable(toy), DEGTORAD(General_GetRandomNumberInRangeFloat(0.0f, 359.0f))); // rouz edit (Claude)
										FirstLoungePos = cur_pos;
										bLoungeInit = false;
									}
								}
							}
						}
					}
				}
			}
		}
	}
}

static CEntity *
WaterLevel_CreateBeachToy(CVector vec, eBeachToy beachtoy)
{
	if (Object_nNoTempObjects >= NUMTEMPOBJECTS)
		return nil;

	int finalToy = beachtoy;
	bool isStatic = false;
	int model = MI_BEACHBALL;
	switch (beachtoy) {
		case BEACHTOY_ANY_LOUNGE:
			switch ( General_GetRandomNumber() & 7 ) {
				case 1:
				case 7:
					finalToy = BEACHTOY_LOUNGE_WOOD_UP;
					break;
				case 3:
				case 5:
					finalToy = BEACHTOY_LOUNGE_TOWEL_UP;
					break;
				default:
					finalToy = BEACHTOY_LOUNGE_WOOD_ON;
					break;
			}
			break;
		case BEACHTOY_ANY_TOWEL:
			switch ( General_GetRandomNumber() & 7 ) {
				case 1:
				case 7:
					finalToy = BEACHTOY_TOWEL2;
					break;
				case 2:
				case 6:
					finalToy = BEACHTOY_TOWEL3;
					break;
				case 3:
				case 5:
					finalToy = BEACHTOY_TOWEL4;
					break;
				default:
					finalToy = BEACHTOY_TOWEL1;
					break;
			}
			if (Object_nNoTempObjects >= 35) {
				return nil;
			}
		default:
			break;
	}
	switch (finalToy) {
		case BEACHTOY_BALL:
			isStatic = false;
			model = MI_BEACHBALL;
			break;
		case BEACHTOY_LOUNGE_WOOD_UP:
			isStatic = false;
			model = MI_LOUNGE_WOOD_UP;
			break;
		case BEACHTOY_LOUNGE_TOWEL_UP:
			isStatic = false;
			model = MI_LOUNGE_TOWEL_UP;
			break;
		case BEACHTOY_LOUNGE_WOOD_ON:
			isStatic = false;
			model = MI_LOUNGE_WOOD_DN;
			break;
		case BEACHTOY_LOTION:
			model = MI_LOTION;
			isStatic = true;
			break;
		case BEACHTOY_TOWEL1:
			model = MI_BEACHTOWEL01;
			isStatic = true;
			break;
		case BEACHTOY_TOWEL2:
			model = MI_BEACHTOWEL02;
			isStatic = true;
			break;
		case BEACHTOY_TOWEL3:
			model = MI_BEACHTOWEL03;
			isStatic = true;
			break;
		case BEACHTOY_TOWEL4:
			model = MI_BEACHTOWEL04;
			isStatic = true;
			break;
		default:
			break;
	}
//+ rouz edit (ChatGPT)
	// Allocate the beach toy without invoking C++ new.
	CObjectPool *objectPool = Pools_GetObjectPool();
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	CObject *toy = ((CObject*)CPool_New(objectPool));
	//- rouz edit (ChatGPT)
#ifdef FIX_BUGS
	if (!toy) {
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		for (int32 i = 0; i < CPool_GetSize(objectPool); i++) {
			// Access raw storage through the C store or pool API
			CObject *existing = ((CObject*)CPool_GetSlot(objectPool, i));
		//- rouz edit (ChatGPT)
			if (existing && OBJ(existing)->ObjectCreatedBy == TEMP_OBJECT) { // rouz edit (Claude)
				//+ rouz edit (ChatGPT)
				// Access raw storage through the C store or pool API
				int32 handle = CPool_GetIndex(objectPool, existing);
				//- rouz edit (ChatGPT)
				World_Remove((CEntity*)existing); // rouz edit (Claude)
				Entity_DestructEntity((CEntity*)existing); // rouz edit (Claude)
				//+ rouz edit (ChatGPT)
				// Access raw storage through the C store or pool API
				CPool_Delete(objectPool, existing);
				toy = ((CObject*)CPool_NewAt(objectPool, handle));
				//- rouz edit (ChatGPT)
				break;
			}
		}
	}
	if (toy)
#endif
		Object_ConstructModelInSlot(toy, model, true); // rouz edit (Claude)
//- rouz edit (ChatGPT)
	if (toy) {
		//+ rouz edit (Claude)
		MAT(toy)->px = vec.x;
		MAT(toy)->py = vec.y;
		MAT(toy)->pz = vec.z;
		Matrix_UpdateRW(MAT(toy));
		*(CVector*)&PHYS(toy)->m_vecMoveSpeed = V3(0.f, 0.f, 0.f);
		*(CVector*)&PHYS(toy)->m_vecTurnSpeed = V3(0.f, 0.f, 0.f);
		OBJ(toy)->ObjectCreatedBy = TEMP_OBJECT;
		ENT(toy)->bIsStatic = isStatic;
		Object_nNoTempObjects++;
		OBJ(toy)->m_nEndOfLifeTime = (*Timer_GetTimeInMilliseconds()) + 43200000;
		World_Add((CEntity*)toy);
		return (CEntity*)toy;
		//- rouz edit (Claude)
	} else
		return nil;
}

//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)

//+ rouz edit (Claude)
bool
WaterLevel_GetWaterDepthP(const CVector *vecPosn, float *pfDepth, float *pfLevelNoWaves, float *pfGroundLevel)
{
	return WaterLevel_GetWaterDepth(*vecPosn, pfDepth, pfLevelNoWaves, pfGroundLevel);
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
bool
WaterLevel_GetWaterLevelXYZ(float fX, float fY, float fZ, float *pfOutLevel, bool bDontCheckZ)
{
	return WaterLevel_GetWaterLevelImpl(fX, fY, fZ, pfOutLevel, bDontCheckZ); // rouz edit (Claude)
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
// Cell of the 2 m grid of the wavy water vertices that holds a point, counted from the water area's corner
void
WaterLevel_GetWavyGridIndex(float fX, float fY, int32 *gx, int32 *gy)
{
	*gx = (int32)Floor(WATER_UNSIGN_X(fX + WATER_X_OFFSET) / 2.0f);
	*gy = (int32)Floor(WATER_UNSIGN_Y(fY) / 2.0f);
}

// A vertex of the wavy water as drawn this frame, false where it was drawn flat or not at all,
// all wavy sectors draw the same 17x17 mesh whose last row is the first one of the next sector
bool
WaterLevel_GetWavyVertex(int32 gx, int32 gy, CVector *pos)
{
	if (!WaterLevel_WavesCalculatedThisFrame || WaterLevel_ms_pWavyAtomic == nil || gx < 0 || gy < 0)
		return false;

	int32 sx = gx / 16, sy = gy / 16;
	if (sx >= MAX_SMALL_SECTORS || sy >= MAX_SMALL_SECTORS || WaterLevel_aWaterFineBlockList[sx][sy] == NO_WATER)
		return false;

	// Only the sectors near the camera are wavy, as RenderTransparentWater picks them
	float fSectorX = WATER_FROM_SMALL_SECTOR_X(sx) - WATER_X_OFFSET;
	float fSectorY = WATER_FROM_SMALL_SECTOR_Y(sy);
	CVector camPos = GetWaterRenderCameraPosition();
	if (V2MagSqr(V2(camPos.x - (fSectorX + SMALL_SECTOR_SIZE/2), camPos.y - (fSectorY + SMALL_SECTOR_SIZE/2))) >= SQR(_GetWavyDrawDist()))
		return false;

	// The mesh vertices are moved about a little, their heights hold both waves
	RwV3d *verts = RpMorphTargetGetVertices(RpGeometryGetMorphTarget(RpAtomicGetGeometry(WaterLevel_ms_pWavyAtomic), 0));
	RwV3d *v = &verts[(gx % 16) * 17 + (gy % 16)];
	*pos = V3(fSectorX + v->x, fSectorY + v->y, WaterLevel_ms_aWaterZs[WaterLevel_aWaterFineBlockList[sx][sy]] + v->z);
	return true;
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
bool WaterLevel_GetGroundLevelP(const CVector *vecPosn, float *pfOutLevel, ColData *pData, float fDistance) { return WaterLevel_GetGroundLevel(*vecPosn, pfOutLevel, pData, fDistance); }
CEntity *WaterLevel_CreateBeachToyP(const CVector *vec, eBeachToy beachtoy) { return WaterLevel_CreateBeachToy(*vec, beachtoy); }
//- rouz edit (Claude)
