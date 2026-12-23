//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#include "common.h"
#include "ColSphere_native.h"
#include "CollisionVector_native.h"

#include "main.h"
#include "TxdStore.h"
#include "Timer.h"
#include "Camera.h"
#include "Timecycle.h"
#include "CutsceneMgr.h"
#include "Automobile.h"
#include "Bike.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "World.h"
#include "Weather.h"
#include "ModelIndices.h"
#include "RenderBuffer.h"
#ifdef FIX_BUGS
#include "Replay.h"
#endif
#include "PointLights.h"
#include "SpecialFX.h"
#include "Script.h"
#include "TimeStep.h"
#include "Shadows.h"
#include "ShadowMath.h"
#include "General.h"
#include "DoubleList.h"
#include "CutsceneObject.h"
#include "CutsceneShadow.h"
#include "Clock.h"
#include "VarConsole.h"
#include "WorldLogic.h"
//+ rouz edit (Claude)
#include "Entity.h"
#include "EntityLayout.h"
#include "Physical.h"
#include "BikeLayout.h"
#include "Vehicle.h"
#include "PlayerInfo.h"
#include "ModelRegistry.h"
#include "BaseModelInfo.h"
#include "CollisionTriangle.h"
#include "Markers3D.h"
#include "Matrix.h"
#include "CameraModes.h"
#include "CutsceneObject.h"
//- rouz edit (Claude)

#ifdef DEBUGMENU
//SETTWEAKPATH("Shadows");
//TWEAKBOOL(gbPrintShite);
#endif

RwImVertexIndex ShadowIndexList[24];

RwTexture *gpShadowCarTex;
RwTexture *gpShadowPedTex;
RwTexture *gpShadowHeliTex;
RwTexture *gpShadowBikeTex;
RwTexture *gpShadowBaronTex;
RwTexture *gpShadowExplosionTex;
RwTexture *gpShadowHeadLightsTex;
RwTexture *gpOutline1Tex;
RwTexture *gpOutline2Tex;
RwTexture *gpOutline3Tex;
RwTexture *gpBloodPoolTex;
RwTexture *gpReflectionTex;
RwTexture *gpWalkDontTex;
RwTexture *gpCrackedGlassTex;
RwTexture *gpPostShadowTex;
RwTexture *gpGoalTex;

//+ rouz edit (Claude)
int16            Shadows_ShadowsStoredToBeRendered;
CStoredShadow    Shadows_asShadowsStored  [MAX_STOREDSHADOWS];
CPolyBunch       Shadows_aPolyBunches     [MAX_POLYBUNCHES];
CStaticShadow    Shadows_aStaticShadows   [MAX_STATICSHADOWS];
CPolyBunch      *Shadows_pEmptyBunchList;
CPermanentShadow Shadows_aPermanentShadows[MAX_PERMAMENTSHADOWS];
#define ShadowsStoredToBeRendered Shadows_ShadowsStoredToBeRendered
#define asShadowsStored Shadows_asShadowsStored
#define aPolyBunches Shadows_aPolyBunches
#define aStaticShadows Shadows_aStaticShadows
#define pEmptyBunchList Shadows_pEmptyBunchList
#define aPermanentShadows Shadows_aPermanentShadows

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define BIKE(e) (&((CBikeStruct*)ENTCHK(e, ENTCHK_BIKE))->bike) // rouz edit (Claude)

static void Shadows_GeneratePolysForStaticShadow(int16 nStaticShadowID);
static void Shadows_CastShadowSectorList(CPtrList *PtrList, float fStartX, float fStartY, float fEndX, float fEndY, CVector *pPosn, float fFrontX, float fFrontY, float fSideX, float fSideY, int16 nIntensity, uint8 nRed, uint8 nGreen, uint8 nBlue, float fZDistance, float fScale, CPolyBunch **ppPolyBunch);
static void Shadows_CastPlayerShadowSectorList(CPtrList *PtrList, float fStartX, float fStartY, float fEndX, float fEndY, CVector *pPosn, float fFrontX, float fFrontY, float fSideX, float fSideY, int16 nIntensity, uint8 nRed, uint8 nGreen, uint8 nBlue, float fZDistance, float fScale, CPolyBunch **ppPolyBunch);
static void Shadows_CastCutsceneShadowSectorList(CPtrList *PtrList, float fStartX, float fStartY, float fEndX, float fEndY, CVector *pPosn, float fFrontX, float fFrontY, float fSideX, float fSideY, int16 nIntensity, uint8 nRed, uint8 nGreen, uint8 nBlue, float fZDistance, float fScale, CPolyBunch **ppPolyBunch, CutsceneShadow *pShadow);
static void Shadows_CastShadowEntityXY(CEntity *pEntity, float fStartX, float fStartY, float fEndX, float fEndY, CVector *pPosn, float fFrontX, float fFrontY, float fSideX, float fSideY, int16 nIntensity, uint8 nRed, uint8 nGreen, uint8 nBlue, float fZDistance, float fScale, CPolyBunch **ppPolyBunch);
static void Shadows_CastShadowEntityXYZ(CEntity *pEntity, CVector *pPosn, float fFrontX, float fFrontY, float fSideX, float fSideY, int16 nIntensity, uint8 nRed, uint8 nGreen, uint8 nBlue, float fZDistance, float fScale, CPolyBunch **ppPolyBunch, CutsceneShadow *pShadow);
static void StaticShadow_Free(CStaticShadow *self);

// Builds a vector
static CVector
V3(float x, float y, float z)
{
	CVector v;
	v.x = x; v.y = y; v.z = z;
	return v;
}

static CVector
VSub(CVector a, CVector b)
{
	return V3(a.x - b.x, a.y - b.y, a.z - b.z);
}

static float
VMagSqr2D(CVector v)
{
	return v.x*v.x + v.y*v.y;
}

static CVector
CollisionVector_ToNative(CollisionVector3 value)
{
	return V3(value.x, value.y, value.z);
}

// The position and axes of an entity
static CVector
EntPos(void *e)
{
	return V3(MAT(e)->px, MAT(e)->py, MAT(e)->pz);
}

static CVector
EntRight(void *e)
{
	return V3(MAT(e)->rx, MAT(e)->ry, MAT(e)->rz);
}

static CVector
EntForward(void *e)
{
	return V3(MAT(e)->fx, MAT(e)->fy, MAT(e)->fz);
}

static CVector
EntUp(void *e)
{
	return V3(MAT(e)->ux, MAT(e)->uy, MAT(e)->uz);
}

// The collision model of an entity, as CEntity::GetColModel
static CColModel *
EntityColModel(void *e)
{
	return (CColModel*)((CBaseModelInfoData*)ModelRegistry_Get(ENT(e)->m_modelIndex))->m_colModel;
}

// The squared ground distance of a point to the camera
static float
DistToCamSqr2D(CVector pos)
{
	CVector cam;
	Camera_GetPosition(&cam);
	return VMagSqr2D(VSub(pos, cam));
}

// The length of the move speed of a physical entity
static float
MoveSpeedMag(void *e)
{
	PhysicalVec *s = &PHYS(e)->m_vecMoveSpeed;
	return Sqrt(s->x*s->x + s->y*s->y + s->z*s->z);
}
//- rouz edit (Claude)

#ifndef MASTER
bool gbCountPolysInShadow;
#endif

void
Shadows_Init(void)
{
	// Use the complete C texture dictionary owner with the original live arguments
	TxdStore_PushCurrentTxd();

	// Use the complete C texture dictionary owner with the original live arguments
	int32 slut = TxdStore_FindTxdSlot("particle");
	// Use the complete C texture dictionary owner with the original live arguments
	TxdStore_SetCurrentTxd(slut);

	gpShadowCarTex        = RwTextureRead("shad_car",     nil);
	gpShadowPedTex        = RwTextureRead("shad_ped",     nil);
	gpShadowHeliTex       = RwTextureRead("shad_heli",    nil);
	gpShadowBikeTex       = RwTextureRead("shad_bike",    nil);
	gpShadowBaronTex      = RwTextureRead("shad_rcbaron", nil);
	gpShadowExplosionTex  = RwTextureRead("shad_exp",     nil);
	gpShadowHeadLightsTex = RwTextureRead("headlight",    nil);
	gpOutline1Tex         = RwTextureRead("outline_64",   nil);
	gpOutline2Tex         = RwTextureRead("outline2_64",  nil);
	gpOutline3Tex         = RwTextureRead("outline3_64",  nil);
	gpBloodPoolTex        = RwTextureRead("bloodpool_64", nil);
	gpReflectionTex       = RwTextureRead("reflection01", nil);
	gpWalkDontTex         = RwTextureRead("walk_dont",    nil);
	gpCrackedGlassTex     = RwTextureRead("wincrack_32",  nil);
	gpPostShadowTex       = RwTextureRead("lamp_shad_64", nil);

	// Use the complete C texture dictionary owner with the original live arguments
	TxdStore_PopCurrentTxd();

	ASSERT(gpShadowCarTex != nil);
	ASSERT(gpShadowPedTex != nil);
	ASSERT(gpShadowHeliTex != nil);
	ASSERT(gpShadowBikeTex != nil);
	ASSERT(gpShadowBaronTex != nil);
	ASSERT(gpShadowExplosionTex != nil);
	ASSERT(gpShadowHeadLightsTex != nil);
	ASSERT(gpOutline1Tex != nil);
	ASSERT(gpOutline2Tex != nil);
	ASSERT(gpOutline3Tex != nil);
	ASSERT(gpBloodPoolTex != nil);
	ASSERT(gpReflectionTex != nil);
	ASSERT(gpWalkDontTex != nil);
	ASSERT(gpCrackedGlassTex != nil);
	ASSERT(gpPostShadowTex != nil);


	ShadowIndexList[0] = 0;
	ShadowIndexList[1] = 2;
	ShadowIndexList[2] = 1;

	ShadowIndexList[3] = 0;
	ShadowIndexList[4] = 3;
	ShadowIndexList[5] = 2;

	ShadowIndexList[6] = 0;
	ShadowIndexList[7] = 4;
	ShadowIndexList[8] = 3;

	ShadowIndexList[9] = 0;
	ShadowIndexList[10] = 5;
	ShadowIndexList[11] = 4;

	ShadowIndexList[12] = 0;
	ShadowIndexList[13] = 6;
	ShadowIndexList[14] = 5;

	ShadowIndexList[15] = 0;
	ShadowIndexList[16] = 7;
	ShadowIndexList[17] = 6;

	ShadowIndexList[18] = 0;
	ShadowIndexList[19] = 8;
	ShadowIndexList[20] = 7;

	ShadowIndexList[21] = 0;
	ShadowIndexList[22] = 9;
	ShadowIndexList[23] = 8;


	for ( int32 i = 0; i < MAX_STATICSHADOWS; i++ )
	{
		aStaticShadows[i].m_nId = 0;
		aStaticShadows[i].m_pPolyBunch = nil;
	}

	pEmptyBunchList = &aPolyBunches[0];

	for ( int32 i = 0; i < MAX_POLYBUNCHES; i++ )
	{
		if ( i == MAX_POLYBUNCHES - 1 )
			aPolyBunches[i].m_pNext = nil;
		else
			aPolyBunches[i].m_pNext = &aPolyBunches[i + 1];
	}

	for ( int32 i = 0; i < MAX_PERMAMENTSHADOWS; i++ )
	{
		aPermanentShadows[i].m_nType = SHADOWTYPE_NONE;
	}

#ifndef MASTER
	VarConsole_AddBool(&VarConsole,"Count polys in shadow", &gbCountPolysInShadow, true); // rouz edit (ChatGPT)
#endif
}

void
Shadows_Shutdown(void)
{
	ASSERT(gpShadowCarTex != nil);
	ASSERT(gpShadowPedTex != nil);
	ASSERT(gpShadowHeliTex != nil);
	ASSERT(gpShadowBikeTex != nil);
	ASSERT(gpShadowBaronTex != nil);
	ASSERT(gpShadowExplosionTex != nil);
	ASSERT(gpShadowHeadLightsTex != nil);
	ASSERT(gpOutline1Tex != nil);
	ASSERT(gpOutline2Tex != nil);
	ASSERT(gpOutline3Tex != nil);
	ASSERT(gpBloodPoolTex != nil);
	ASSERT(gpReflectionTex != nil);
	ASSERT(gpWalkDontTex != nil);
	ASSERT(gpCrackedGlassTex != nil);
	ASSERT(gpPostShadowTex != nil);

	RwTextureDestroy(gpShadowCarTex);
	RwTextureDestroy(gpShadowPedTex);
	RwTextureDestroy(gpShadowHeliTex);
	RwTextureDestroy(gpShadowBikeTex);
	RwTextureDestroy(gpShadowBaronTex);
	RwTextureDestroy(gpShadowExplosionTex);
	RwTextureDestroy(gpShadowHeadLightsTex);
	RwTextureDestroy(gpOutline1Tex);
	RwTextureDestroy(gpOutline2Tex);
	RwTextureDestroy(gpOutline3Tex);
	RwTextureDestroy(gpBloodPoolTex);
	RwTextureDestroy(gpReflectionTex);
	RwTextureDestroy(gpWalkDontTex);
	RwTextureDestroy(gpCrackedGlassTex);
	RwTextureDestroy(gpPostShadowTex);
}

void
Shadows_AddPermanentShadow(uint8 ShadowType, RwTexture *pTexture, CVector *pPosn,
							float fFrontX, float fFrontY, float fSideX, float fSideY,
							int16 nIntensity, uint8 nRed, uint8 nGreen, uint8 nBlue,
							float fZDistance, uint32 nTime, float fScale)
{
	ASSERT(pTexture != nil);
	ASSERT(pPosn != nil);


	// find free slot
	int32 nSlot = 0;
	while ( nSlot < MAX_PERMAMENTSHADOWS && aPermanentShadows[nSlot].m_nType != SHADOWTYPE_NONE )
		nSlot++;

	if ( nSlot < MAX_PERMAMENTSHADOWS )
	{
		aPermanentShadows[nSlot].m_nType        = ShadowType;
		aPermanentShadows[nSlot].m_pTexture     = pTexture;
		aPermanentShadows[nSlot].m_vecPos       = *pPosn;
		aPermanentShadows[nSlot].m_vecFront.x   = fFrontX;
		aPermanentShadows[nSlot].m_vecFront.y   = fFrontY;
		aPermanentShadows[nSlot].m_vecSide.x    = fSideX;
		aPermanentShadows[nSlot].m_vecSide.y    = fSideY;
		aPermanentShadows[nSlot].m_nIntensity   = nIntensity;
		aPermanentShadows[nSlot].m_nRed         = nRed;
		aPermanentShadows[nSlot].m_nGreen       = nGreen;
		aPermanentShadows[nSlot].m_nBlue        = nBlue;
		aPermanentShadows[nSlot].m_fZDistance   = fZDistance;
		aPermanentShadows[nSlot].m_nLifeTime    = nTime;
		aPermanentShadows[nSlot].m_nTimeCreated = (*Timer_GetTimeInMilliseconds());
	}
}

bool
Shadows_StoreStaticShadow(uint32 nID, uint8 ShadowType, RwTexture *pTexture, Const CVector *pPosn,
							float fFrontX, float fFrontY, float fSideX, float fSideY,
							int16 nIntensity, uint8 nRed, uint8 nGreen, uint8 nBlue,
							float fZDistance, float fScale, float fDrawDistance, bool bTempShadow, float fUpDistance)
{
	ASSERT(pPosn != nil);

	float fDistToCamSqr = DistToCamSqr2D(*pPosn); // rouz edit (Claude)

	if ( SQR(fDrawDistance) > fDistToCamSqr || fDrawDistance == 0.0f )
	{
		// Delegate the fading of the static shadow to the C implementation
		{
			int32_t fadeIntensity = nIntensity, fadeRed = nRed, fadeGreen = nGreen, fadeBlue = nBlue;
			ShadowMath_FadeStaticShadow(fDistToCamSqr, fDrawDistance, &fadeIntensity, &fadeRed, &fadeGreen, &fadeBlue);
			nIntensity = fadeIntensity;
			nRed = fadeRed;
			nGreen = fadeGreen;
			nBlue = fadeBlue;
		}

		int32 nSlot;

		nSlot = 0;
		while ( nSlot < MAX_STATICSHADOWS && !(nID == aStaticShadows[nSlot].m_nId && aStaticShadows[nSlot].m_pPolyBunch != nil) )
			nSlot++;

		if ( nSlot < MAX_STATICSHADOWS )
		{
			// Delegate the check of the position of the shadow to the C implementation
			if (ShadowMath_StaticShadowIsNear(pPosn->x, pPosn->y, aStaticShadows[nSlot].m_vecPosn.x, aStaticShadows[nSlot].m_vecPosn.y, fUpDistance))
			{
				aStaticShadows[nSlot].m_bJustCreated     = true;
				aStaticShadows[nSlot].m_nType            = ShadowType;
				aStaticShadows[nSlot].m_pTexture         = pTexture;
				aStaticShadows[nSlot].m_nIntensity       = nIntensity;
				aStaticShadows[nSlot].m_nRed             = nRed;
				aStaticShadows[nSlot].m_nGreen           = nGreen;
				aStaticShadows[nSlot].m_nBlue            = nBlue;
				aStaticShadows[nSlot].m_fZDistance       = fZDistance;
				aStaticShadows[nSlot].m_fScale           = fScale;
				aStaticShadows[nSlot].m_bTemp            = bTempShadow;
				aStaticShadows[nSlot].m_nTimeCreated     = (*Timer_GetTimeInMilliseconds());
				
				return true;
			}
			else if (  ShadowMath_StaticShadowIsSamePlace(pPosn->x, pPosn->y, pPosn->z, aStaticShadows[nSlot].m_vecPosn.x, aStaticShadows[nSlot].m_vecPosn.y, aStaticShadows[nSlot].m_vecPosn.z)

					&& fFrontX == aStaticShadows[nSlot].m_vecFront.x
					&& fFrontY == aStaticShadows[nSlot].m_vecFront.y
					&& fSideX  == aStaticShadows[nSlot].m_vecSide.x
					&& fSideY  == aStaticShadows[nSlot].m_vecSide.y )
			{
				aStaticShadows[nSlot].m_bJustCreated     = true;
				aStaticShadows[nSlot].m_nType            = ShadowType;
				aStaticShadows[nSlot].m_pTexture         = pTexture;
				aStaticShadows[nSlot].m_nIntensity       = nIntensity;
				aStaticShadows[nSlot].m_nRed             = nRed;
				aStaticShadows[nSlot].m_nGreen           = nGreen;
				aStaticShadows[nSlot].m_nBlue            = nBlue;
				aStaticShadows[nSlot].m_fZDistance       = fZDistance;
				aStaticShadows[nSlot].m_fScale           = fScale;
				aStaticShadows[nSlot].m_bTemp            = bTempShadow;
				aStaticShadows[nSlot].m_nTimeCreated     = (*Timer_GetTimeInMilliseconds());
				
				return true;
			}
			else
			{
				StaticShadow_Free(&aStaticShadows[nSlot]);

				aStaticShadows[nSlot].m_nId              = nID;
				aStaticShadows[nSlot].m_nType            = ShadowType;
				aStaticShadows[nSlot].m_pTexture         = pTexture;
				aStaticShadows[nSlot].m_nIntensity       = nIntensity;
				aStaticShadows[nSlot].m_nRed             = nRed;
				aStaticShadows[nSlot].m_nGreen           = nGreen;
				aStaticShadows[nSlot].m_nBlue            = nBlue;
				aStaticShadows[nSlot].m_fZDistance       = fZDistance;
				aStaticShadows[nSlot].m_fScale           = fScale;
				aStaticShadows[nSlot].m_vecPosn          = *pPosn;
				aStaticShadows[nSlot].m_vecFront.x       = fFrontX;
				aStaticShadows[nSlot].m_vecFront.y       = fFrontY;
				aStaticShadows[nSlot].m_vecSide.x        = fSideX;
				aStaticShadows[nSlot].m_vecSide.y        = fSideY;
				aStaticShadows[nSlot].m_bJustCreated     = true;
				aStaticShadows[nSlot].m_bTemp            = bTempShadow;
				aStaticShadows[nSlot].m_nTimeCreated     = (*Timer_GetTimeInMilliseconds());

				Shadows_GeneratePolysForStaticShadow(nSlot);
				
				return aStaticShadows[nSlot].m_pPolyBunch != nil;
			}
		}
		else
		{
			nSlot = 0;
			while ( nSlot < MAX_STATICSHADOWS && aStaticShadows[nSlot].m_pPolyBunch != nil )
				nSlot++;

			if ( nSlot != MAX_STATICSHADOWS )
			{
				aStaticShadows[nSlot].m_nId              = nID;
				aStaticShadows[nSlot].m_nType            = ShadowType;
				aStaticShadows[nSlot].m_pTexture         = pTexture;
				aStaticShadows[nSlot].m_nIntensity       = nIntensity;
				aStaticShadows[nSlot].m_nRed             = nRed;
				aStaticShadows[nSlot].m_nGreen           = nGreen;
				aStaticShadows[nSlot].m_nBlue            = nBlue;
				aStaticShadows[nSlot].m_fZDistance       = fZDistance;
				aStaticShadows[nSlot].m_fScale           = fScale;
				aStaticShadows[nSlot].m_vecPosn          = *pPosn;
				aStaticShadows[nSlot].m_vecFront.x       = fFrontX;
				aStaticShadows[nSlot].m_vecFront.y       = fFrontY;
				aStaticShadows[nSlot].m_vecSide.x        = fSideX;
				aStaticShadows[nSlot].m_vecSide.y        = fSideY;
				aStaticShadows[nSlot].m_bJustCreated     = true;
				aStaticShadows[nSlot].m_bTemp            = bTempShadow;
				aStaticShadows[nSlot].m_nTimeCreated     = (*Timer_GetTimeInMilliseconds());

				Shadows_GeneratePolysForStaticShadow(nSlot);
				
				return aStaticShadows[nSlot].m_pPolyBunch != nil;
			}
		}
	}
	
	return true;
}

void
Shadows_StoreShadowToBeRendered(uint8 ShadowTexture, CVector *pPosn,
								float fFrontX, float fFrontY, float fSideX, float fSideY,
								int16 nIntensity, uint8 nRed, uint8 nGreen, uint8 nBlue)
{
	ASSERT(pPosn != nil);

	switch ( ShadowTexture )
	{
		case SHADOWTEX_NONE:
		{
			break;
		}

		case SHADOWTEX_CAR:
		{
			Shadows_StoreShadowToBeRenderedTex(SHADOWTYPE_DARK, gpShadowCarTex, pPosn,
					fFrontX, fFrontY, fSideX, fSideY,
					nIntensity, nRed, nGreen, nBlue,
					15.0f, false, 1.0f, nil, false);

			break;
		}

		case SHADOWTEX_PED:
		{
			Shadows_StoreShadowToBeRenderedTex(SHADOWTYPE_DARK, gpShadowPedTex, pPosn,
					fFrontX, fFrontY, fSideX, fSideY,
					nIntensity, nRed, nGreen, nBlue,
					15.0f, false, 1.0f, nil, false);

			break;
		}

		case SHADOWTEX_EXPLOSION:
		{
			Shadows_StoreShadowToBeRenderedTex(SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, pPosn,
					fFrontX, fFrontY, fSideX, fSideY,
					nIntensity, nRed, nGreen, nBlue,
					15.0f, false, 1.0f, nil, false);

			break;
		}

		case SHADOWTEX_HELI:
		{
			Shadows_StoreShadowToBeRenderedTex(SHADOWTYPE_DARK, gpShadowHeliTex, pPosn,
					fFrontX, fFrontY, fSideX, fSideY,
					nIntensity, nRed, nGreen, nBlue,
					15.0f, false, 1.0f, nil, false);

			break;
		}

		case SHADOWTEX_HEADLIGHTS:
		{
			Shadows_StoreShadowToBeRenderedTex(SHADOWTYPE_ADDITIVE, gpShadowHeadLightsTex, pPosn,
					fFrontX, fFrontY, fSideX, fSideY,
					nIntensity, nRed, nGreen, nBlue,
					15.0f, false, 1.0f, nil, false);

			break;
		}

		case SHADOWTEX_BLOOD:
		{
			Shadows_StoreShadowToBeRenderedTex(SHADOWTYPE_DARK, gpBloodPoolTex, pPosn,
					fFrontX, fFrontY, fSideX, fSideY,
					nIntensity, nRed, 150, 0,
					15.0f, false, 1.0f, nil, false);

			break;
		}
	}

	//ASSERT(false);
}

void
Shadows_StoreShadowToBeRenderedTex(uint8 ShadowType, RwTexture *pTexture, CVector *pPosn,
								float fFrontX, float fFrontY, float fSideX, float fSideY,
								int16 nIntensity, uint8 nRed, uint8 nGreen, uint8 nBlue,
								float fZDistance, bool bDrawOnWater, float fScale, void *pShadow, bool bDrawOnBuildings) // rouz edit (Claude)
{
	ASSERT(pTexture != nil);
	ASSERT(pPosn != nil);

	if ( ShadowsStoredToBeRendered < MAX_STOREDSHADOWS )
	{
		asShadowsStored[ShadowsStoredToBeRendered].m_ShadowType              = ShadowType;
		asShadowsStored[ShadowsStoredToBeRendered].m_pTexture                = pTexture;
		asShadowsStored[ShadowsStoredToBeRendered].m_vecPos                  = *pPosn;
		asShadowsStored[ShadowsStoredToBeRendered].m_vecFront.x              = fFrontX;
		asShadowsStored[ShadowsStoredToBeRendered].m_vecFront.y              = fFrontY;
		asShadowsStored[ShadowsStoredToBeRendered].m_vecSide.x               = fSideX;
		asShadowsStored[ShadowsStoredToBeRendered].m_vecSide.y               = fSideY;
		asShadowsStored[ShadowsStoredToBeRendered].m_nIntensity              = nIntensity;
		asShadowsStored[ShadowsStoredToBeRendered].m_nRed                    = nRed;
		asShadowsStored[ShadowsStoredToBeRendered].m_nGreen                  = nGreen;
		asShadowsStored[ShadowsStoredToBeRendered].m_nBlue                   = nBlue;
		asShadowsStored[ShadowsStoredToBeRendered].m_fZDistance              = fZDistance;
		asShadowsStored[ShadowsStoredToBeRendered].m_nFlags.bDrawOnWater     = bDrawOnWater;
		asShadowsStored[ShadowsStoredToBeRendered].m_nFlags.bDrawOnBuildings = bDrawOnBuildings;
		asShadowsStored[ShadowsStoredToBeRendered].m_fScale                  = fScale;
		asShadowsStored[ShadowsStoredToBeRendered].m_pCutsceneShadow         = (CutsceneShadow*)pShadow; // rouz edit (Claude)

		ShadowsStoredToBeRendered++;
	}
}


//+ rouz edit (ChatGPT)
void
Shadows_StoreShadowForVehicleEx(CVehicle *pCar, VEH_SHD_TYPE type,
	const CVector *pCameraPosition, bool forceTemporary)
//- rouz edit (ChatGPT)
{
	ASSERT(pCar != nil);

	if ( TimeCycle_GetShadowStrength() != 0 )
	{
		CVector CarPos = EntPos(pCar); // rouz edit (Claude)
		CColModel *pColModel = EntityColModel(pCar); // rouz edit (Claude)
		// Measure reflection-only shadows from their active camera
		//+ rouz edit (ChatGPT)
		CVector shadowCameraPosition;
		if ( pCameraPosition )
			shadowCameraPosition = *pCameraPosition;
		else
			Camera_GetPosition(&shadowCameraPosition);
		float fDistToCamSqr = VMagSqr2D(VSub(CarPos, shadowCameraPosition));
		//- rouz edit (ChatGPT)

		if ( Cutscene_IsRunning() ) // rouz edit (ChatGPT)
			fDistToCamSqr /= SQR(Camera_GetLODDistMultiplier()) * 4.0f; // rouz edit (Claude)

		// Delegate the draw distance of the vehicle shadow to the C implementation
		float fDrawDistance = ShadowMath_VehicleDrawDistance(type == VEH_SHD_TYPE_SEAPLANE || type == VEH_SHD_TYPE_RCPLANE || type == VEH_SHD_TYPE_HELI);

		if ( fDistToCamSqr < SQR(fDrawDistance) )
		{
			float fDistToCam = Sqrt(fDistToCamSqr);
			
			//fDistToCam == 0             -> 4
			//fDistToCam == fDrawDistance -> 0
			// Delegate the faded strength of the vehicle shadow to the C implementation
			int32 nColorStrength = ShadowMath_CarFadedStrength(fDistToCam, fDrawDistance, TimeCycle_GetShadowStrength());
			
			
			float fVehicleHeight  = CollisionVector_ToNative(Box_GetSize(&pColModel->boundingBox)).y; // rouz edit (Claude)
			float fVehicleWidth   = CollisionVector_ToNative(Box_GetSize(&pColModel->boundingBox)).x; // rouz edit (Claude)
			
			float size = 1.0f;
			
			// Delegate the adjustment of the shadow to the kind of model to the C implementation
			int modelKind = SHADOWMODEL_NONE;
			switch ( ENT(pCar)->m_modelIndex ) // rouz edit (Claude)
			{
				case MI_PIZZABOY:
				case MI_PCJ600:
				case MI_FAGGIO:
					modelKind = SHADOWMODEL_MOPED;
					break;
				case MI_ANGEL:
				case MI_FREEWAY:
				case MI_SANCHEZ:
					modelKind = SHADOWMODEL_BIKE;
					break;
				case MI_HUNTER:
				case MI_SEASPAR:
				case MI_SPARROW:
				case MI_MAVERICK:
				case MI_VCNMAV:
				case MI_POLMAV:
					modelKind = SHADOWMODEL_HELI;
					break;
				case MI_RCGOBLIN:
				case MI_RCRAIDER:
					modelKind = SHADOWMODEL_RCCOPTER;
					break;
				case MI_DODO:
					modelKind = SHADOWMODEL_DODO;
					break;
			}
			ShadowMath_ModelAdjust(modelKind, &fVehicleHeight, &fVehicleWidth, &size);

			CarPos.x -= MAT(pCar)->fx * (((fVehicleHeight/2) - pColModel->boundingBox.max.y)*size); // rouz edit (Claude)
			CarPos.y -= MAT(pCar)->fy * (((fVehicleHeight/2) - pColModel->boundingBox.max.y)*size); // rouz edit (Claude)
			
			RwTexture *tex = gpShadowCarTex;
			switch ( type )
			{
				case VEH_SHD_TYPE_BIKE:
				{
					// Delegate the widening of the shadow of the bike to the C implementation
					float mul = ShadowMath_BikeWidthMultiplier(BIKE(pCar)->m_fLeanLRAngle, ENT(pCar)->m_status == STATUS_PHYSICS, MAT(pCar)->rz); // rouz edit (Claude)
					fVehicleWidth *= mul;
					tex = gpShadowBikeTex;
					break;
				}
				
				case VEH_SHD_TYPE_HELI:
					tex = gpShadowHeliTex;
					break;
				
				case VEH_SHD_TYPE_SEAPLANE:
					nColorStrength = TimeCycle_GetShadowStrength();
					tex = gpShadowBaronTex;
					break;
				
				case VEH_SHD_TYPE_RCPLANE:
					tex = gpShadowBaronTex;
					fVehicleHeight *= 1.5f;
					fVehicleWidth  *= 2.2f;
					break;
				
				case VEH_SHD_TYPE_CAR:
					tex = gpShadowCarTex;
					break;
			}
			
			// Delegate the directions of the shadow of the vehicle to the C implementation
			//+ rouz edit (Claude)
			const float fwdC[3] = { MAT(pCar)->fx, MAT(pCar)->fy, MAT(pCar)->fz };
			const float rightC[3] = { MAT(pCar)->rx, MAT(pCar)->ry, MAT(pCar)->rz };
			const float upC[3] = { MAT(pCar)->ux, MAT(pCar)->uy, MAT(pCar)->uz };
			//- rouz edit (Claude)
			float frontXY[2], sideXY[2];
			ShadowMath_VehicleAxes(type == VEH_SHD_TYPE_BIKE, type == VEH_SHD_TYPE_HELI, fwdC, rightC, upC, frontXY, sideXY);
			float frontx = frontXY[0];
			float fronty = frontXY[1];
			float sidex  = sideXY[0];
			float sidey  = sideXY[1];

			bool bDrawOnBuildings = false;
			//+ rouz edit (Claude)
			if (   ENT(pCar)->m_modelIndex == MI_RCBANDIT
				|| ENT(pCar)->m_modelIndex == MI_RCBARON
				|| ENT(pCar)->m_modelIndex == MI_RCRAIDER
				|| ENT(pCar)->m_modelIndex == MI_RCGOBLIN
				|| pCar == FindPlayerVehicle() )
			//- rouz edit (Claude)
			{
				bDrawOnBuildings = true;
			}
			
			// Keep parked reflection-only vehicles in the temporary camera shadow queue
			//+ rouz edit (ChatGPT)
			if ( forceTemporary || MoveSpeedMag(pCar) * TimeStep_timeStep > 0.1f || bDrawOnBuildings ) // rouz edit (Claude)
			//- rouz edit (ChatGPT)
			{
				if ( MAT(pCar)->uz > 0.0f ) // rouz edit (Claude)
				{
					Shadows_StoreShadowToBeRenderedTex(SHADOWTYPE_DARK, tex, &CarPos,
						frontx * (fVehicleHeight / 2),
						fronty * (fVehicleHeight / 2),
						sidex  * (fVehicleWidth  / 2),
						sidey  * (fVehicleWidth  / 2),
						nColorStrength, nColorStrength, nColorStrength, nColorStrength,
						4.5f, false, 1.0f, nil, bDrawOnBuildings);
				}
				else
				{
					Shadows_StoreShadowToBeRenderedTex(SHADOWTYPE_DARK, tex, &CarPos,
						frontx * (fVehicleHeight / 2),
						fronty * (fVehicleHeight / 2),
						-sidex * (fVehicleWidth  / 2),
						-sidey * (fVehicleWidth  / 2),
						nColorStrength, nColorStrength, nColorStrength, nColorStrength,
						4.5f, false, 1.0f, nil, bDrawOnBuildings);
				}
			}
			else
			{
				if ( MAT(pCar)->uz > 0.0f ) // rouz edit (Claude)
				{
					Shadows_StoreStaticShadow((uintptr)pCar + 1, SHADOWTYPE_DARK, tex, &CarPos,
						frontx * (fVehicleHeight / 2),
						fronty * (fVehicleHeight / 2),
						sidex  * (fVehicleWidth  / 2),
						sidey  * (fVehicleWidth  / 2),
						nColorStrength, nColorStrength, nColorStrength, nColorStrength,
						4.5f, 1.0f, 0.0f, false, 0.1f);
				}
				else
				{
					Shadows_StoreStaticShadow((uintptr)pCar + 1, SHADOWTYPE_DARK, tex, &CarPos,
						frontx * (fVehicleHeight / 2),
						fronty * (fVehicleHeight / 2),
						-sidex * (fVehicleWidth  / 2),
						-sidey * (fVehicleWidth  / 2),
						nColorStrength, nColorStrength, nColorStrength, nColorStrength,
						4.5f, 1.0f, 0.0f, false, 0.1f);
				}
			}
		}
	}
}

void
Shadows_StoreCarLightShadow(CVehicle *pCar, int32 nID, RwTexture *pTexture, CVector *pPosn,
							float fFrontX, float fFrontY, float fSideX, float fSideY, uint8 nRed, uint8 nGreen, uint8 nBlue,
							float fMaxViewAngle)
{
	ASSERT(pCar != nil);
	ASSERT(pPosn != nil);

	//+ rouz edit (Claude)
	CVector camPos;
	Camera_GetPosition(&camPos);
	float fDistToCamSqr = VMagSqr2D(VSub(*pPosn, camPos));

	bool bSpecialCam =     Camera_GetActiveCamMode() == CAMERA_MODE_TOPDOWN
						|| Camera_GetActiveCamMode() == CAMERA_MODE_TOP_DOWN_PED
						|| Cutscene_IsRunning(); // rouz edit (ChatGPT)
	float camFrontX, camFrontY;
	Camera_GetCamFrontNorm(&camFrontX, &camFrontY);
	//- rouz edit (Claude)

	float fDrawDistance = 27.0f;

	if ( fDistToCamSqr < SQR(fDrawDistance) || bSpecialCam )
	{
		if ( bSpecialCam || camFrontX*(pPosn->x - camPos.x) + camFrontY*(pPosn->y - camPos.y) > -fMaxViewAngle ) // rouz edit (Claude)
		{
			float fDistToCam = Sqrt(fDistToCamSqr);

			if ( fDistToCam >= (fDrawDistance*(1.0f-(1.0f/4.0f))) && !bSpecialCam ) // BUG? must be 3.0?
			{
				//fDistToCam == 0             -> 3
				//fDistToCam == fDrawDistance -> 0
				// Delegate the fading of the headlight shadow to the C implementation
				int32_t fadeRed = nRed, fadeGreen = nGreen, fadeBlue = nBlue;
				ShadowMath_FadeHeadlightShadow(fDistToCam, fDrawDistance, &fadeRed, &fadeGreen, &fadeBlue);
				nRed = fadeRed;
				nGreen = fadeGreen;
				nBlue = fadeBlue;
			}

			if ( MoveSpeedMag(pCar) * TimeStep_timeStep > 0.4f || pCar == FindPlayerVehicle() ) // rouz edit (Claude)
			{
				Shadows_StoreShadowToBeRenderedTex(SHADOWTYPE_ADDITIVE, pTexture, pPosn,
						fFrontX, fFrontY,
						fSideX, fSideY,
						128, nRed, nGreen, nBlue,
						6.0f, false, 1.0f,
						nil, pCar == FindPlayerVehicle());
			}
			else
			{
				Shadows_StoreStaticShadow((uintptr)pCar + nID, SHADOWTYPE_ADDITIVE, pTexture, pPosn,
						fFrontX, fFrontY,
						fSideX, fSideY,
						128, nRed, nGreen, nBlue,
						6.0f, 1.0f, 27.0f,
						false, 0.4f);
			}
		}
	}
}


#ifdef USE_CUTSCENE_SHADOW_FOR_PED
void
StoreShadowForCutscenePedObject(CPed *pObject, float fDisplacementX, float fDisplacementY,
								float fFrontX, float fFrontY, float fSideX, float fSideY)
{
	ASSERT(pObject != nil);
	
	CutsceneShadow *shadow = pObject->m_pRTShadow;
	
	if ( shadow == nil )
		return;
	
	// Use the C shadow operation with its canonical record and explicit lifecycle
	if ( !CutsceneShadow_IsInitialized(shadow) )
		return;
	
	CVector pos = EntPos(pObject);
	
	float fDistToCamSqr = DistToCamSqr2D(pos); // rouz edit (Claude)
	
	float fDrawDistance = 100.0f;
	
	if ( fDistToCamSqr < SQR(fDrawDistance*0.5f) )
	{
		if ( (void*)pObject == (void*)FindPlayerPed() || Camera_IsSphereVisible(&pos, 2.0f) ) // rouz edit (Claude)
		{
			float fDistToCam = Sqrt(fDistToCamSqr);
			
			// Delegate the faded strength of the shadow to the C implementation
			int32 nColorStrength = ShadowMath_FadedStrength(fDistToCam, fDrawDistance, TimeCycle_GetShadowStrength());

			int32 color = (int32)(nColorStrength * 0.8f);
			
			pos.x += fDisplacementX;
			pos.y += fDisplacementY;
			
			// Use the C shadow operation with its canonical record and explicit lifecycle
			RwTexture *texture = (RwTexture*)CutsceneShadow_GetShadowRwTexture(shadow);
			ASSERT(texture);
			// Use the C shadow operation with its canonical record and explicit lifecycle
			ShadowColour bordercolor = {0, 0, 0, 0};
			// Use the C shadow operation with its canonical record and explicit lifecycle
			CutsceneShadow_DrawBorderAroundTexture(shadow,&bordercolor);
			
			pos.x -= fDisplacementX;
			pos.y -= fDisplacementY;
			
			float angleY = 360.0f - RADTODEG((Clock_minutes
					+60*Clock_hours+Clock_seconds/60)*(HALFPI/360.0f));
			 
			// Use the C shadow operation with its canonical record and explicit lifecycle
			RwFrame *frame = (RwFrame*)CutsceneShadow_SetLightProperties(shadow,angleY, -85.0f, true);
			ASSERT(frame);
			//+ rouz edit (Claude)
			CVector at = *(CVector*)&RwFrameGetMatrix(frame)->at;
			VectorMath_Normalise((VectorMath3*)&at);
			//- rouz edit (Claude)
			
			Shadows_CalcPedShadowValues(at, &fFrontX, &fFrontY, &fSideX, &fSideY, &fDisplacementX, &fDisplacementY);
			
			pos.x -= 2.5f * fDisplacementX;
			pos.y -= 2.5f * fDisplacementY;
			
			Shadows_StoreShadowToBeRenderedTex(SHADOWTYPE_INVCOLOR, texture, &pos,
				fFrontX * 1.5f, fFrontY * 1.5f,
				fSideX  * 1.5f, fSideY  * 1.5f,
				color, color, color, color,
				4.0f, false, 1.0f, shadow, false);
		}
	}
}
#endif


void
Shadows_StoreShadowForPed(CPed *pPed, float fDisplacementX, float fDisplacementY,
							float fFrontX, float fFrontY, float fSideX, float fSideY)
{
	ASSERT(pPed != nil);

	if ( ENT(pPed)->bIsVisible ) // rouz edit (Claude)
	{
		if ( !(PED(pPed)->bInVehicle && PED(pPed)->m_nPedState != PED_DRAG_FROM_CAR && PED(pPed)->m_nPedState != PED_EXIT_CAR) ) // rouz edit (Claude)
		{
			if ( TimeCycle_GetShadowStrength() != 0 )
			{
#ifdef USE_CUTSCENE_SHADOW_FOR_PED
					CutsceneShadow *pShadow = pPed->m_pRTShadow;
				
					if (pShadow)
					{
						// Use the C shadow operation with its canonical record and explicit lifecycle
						if (CutsceneShadow_IsInitialized(pShadow))
							// Use the C shadow operation with its canonical record and explicit lifecycle
							CutsceneShadow_UpdateForCutscene(pShadow);
						::StoreShadowForCutscenePedObject(pPed, fDisplacementX, fDisplacementY, fFrontX, fFrontY, fSideX, fSideY);
					}
					
					return;
#endif

				Shadows_StoreShadowForPedObject((CEntity*)pPed, // rouz edit (Claude)
					fDisplacementX, fDisplacementY,
					fFrontX, fFrontY,
					fSideX, fSideY);
			}
		}
	}
}

void
Shadows_StoreShadowForPedObject(CEntity *pPedObject, float fDisplacementX, float fDisplacementY,
								float fFrontX, float fFrontY, float fSideX, float fSideY)
{	
	ASSERT(pPedObject != nil);

	CVector PedPos = EntPos(pPedObject);

	float fDistToCamSqr = DistToCamSqr2D(PedPos); // rouz edit (Claude)

	float fDrawDistance = 26.0f;

	if ( fDistToCamSqr < SQR(fDrawDistance*0.5f) )
	{
		if ( (void*)pPedObject == (void*)FindPlayerPed() || Camera_IsSphereVisible(&PedPos, 2.0f) != false ) // rouz edit (Claude)
		{
			float fDistToCam = Sqrt(fDistToCamSqr);

			//fDistToCam == 0             ->  2
			//fDistToCam == fDrawDistance -> -2
			// Delegate the faded strength of the shadow to the C implementation
			int32 nColorStrength = ShadowMath_FadedStrength(fDistToCam, fDrawDistance, TimeCycle_GetShadowStrength());

			PedPos.x += fDisplacementX;
			PedPos.y += fDisplacementY;

			Shadows_StoreShadowToBeRenderedTex(SHADOWTYPE_DARK, gpShadowPedTex, &PedPos,
					fFrontX, fFrontY,
					fSideX, fSideY,
					nColorStrength, nColorStrength, nColorStrength, nColorStrength,
					4.0f, false, 1.0f, nil, (void*)pPedObject == (void*)FindPlayerPed()); // rouz edit (Claude)
		}
	}
}


void
Shadows_StoreShadowForCutscenePedObject(CEntity *pObject, float fDisplacementX, float fDisplacementY, // rouz edit (Claude)
								float fFrontX, float fFrontY, float fSideX, float fSideY)
{
#ifdef DISABLE_CUTSCENE_SHADOWS
	return;
#endif
	ASSERT(pObject != nil);
	
	CutsceneShadow *shadow = ((CCutsceneObjectStruct*)pObject)->m_pShadow; // rouz edit (Claude)
	
	if ( shadow == nil )
		return;
	
	// Use the C shadow operation with its canonical record and explicit lifecycle
	if ( !CutsceneShadow_IsInitialized(shadow) )
		return;
	
	CVector pos = EntPos(pObject);
	
	float fDistToCamSqr = DistToCamSqr2D(pos); // rouz edit (Claude)
	
	float fDrawDistance = 100.0f;
	
	if ( fDistToCamSqr < SQR(fDrawDistance*0.5f) )
	{
		if ( (void*)pObject == (void*)FindPlayerPed() || Camera_IsSphereVisible(&pos, 2.0f) ) // rouz edit (Claude)
		{
			float fDistToCam = Sqrt(fDistToCamSqr);
			
			// Delegate the faded strength of the shadow to the C implementation
			int32 nColorStrength = ShadowMath_FadedStrength(fDistToCam, fDrawDistance, TimeCycle_GetShadowStrength());

			int32 color = (int32)(nColorStrength * 0.8f);
			
			pos.x += fDisplacementX;
			pos.y += fDisplacementY;
			
			// Use the C shadow operation with its canonical record and explicit lifecycle
			RwTexture *texture = (RwTexture*)CutsceneShadow_GetShadowRwTexture(shadow);
			ASSERT(texture);
			// Use the C shadow operation with its canonical record and explicit lifecycle
			ShadowColour bordercolor = {0, 0, 0, 0};
			// Use the C shadow operation with its canonical record and explicit lifecycle
			CutsceneShadow_DrawBorderAroundTexture(shadow,&bordercolor);
			
			pos.x -= fDisplacementX;
			pos.y -= fDisplacementY;
			
			float angleY = 360.0f - RADTODEG((Clock_minutes+60*
					Clock_hours+Clock_seconds/60)*(HALFPI/360.0f));
			 
			// Use the C shadow operation with its canonical record and explicit lifecycle
			RwFrame *frame = (RwFrame*)CutsceneShadow_SetLightProperties(shadow,angleY, -85.0f, true);
			ASSERT(frame);
			//+ rouz edit (Claude)
			CVector at = *(CVector*)&RwFrameGetMatrix(frame)->at;
			VectorMath_Normalise((VectorMath3*)&at);
			//- rouz edit (Claude)
			
			Shadows_CalcPedShadowValues(at, &fFrontX, &fFrontY, &fSideX, &fSideY, &fDisplacementX, &fDisplacementY);
			
			pos.x -= 2.5f * fDisplacementX;
			pos.y -= 2.5f * fDisplacementY;
			
			Shadows_StoreShadowToBeRenderedTex(SHADOWTYPE_INVCOLOR, texture, &pos,
				fFrontX * 1.5f, fFrontY * 1.5f,
				fSideX  * 1.5f, fSideY  * 1.5f,
				color, color, color, color,
				4.0f, false, 1.0f, shadow, false);
		}
	}
}

void
Shadows_StoreShadowForTree(CEntity *pTree)
{
	ASSERT(pTree != nil);
}


void
Shadows_StoreShadowForPole(CEntity *pPole, float fOffsetX, float fOffsetY, float fOffsetZ,
								float fPoleHeight, float fPoleWidth, uint32 nID)
{
	ASSERT(pPole != nil);

	if ( TimeCycle_GetShadowStrength() != 0 )
	{
		if ( EntUp(pPole).z < 0.5f )
			return;

		CVector PolePos = EntPos(pPole);

		PolePos.x += fOffsetX * EntRight(pPole).x + fOffsetY * EntForward(pPole).x;
		PolePos.y += fOffsetX * EntRight(pPole).y + fOffsetY * EntForward(pPole).y;
		PolePos.z += fOffsetZ;

		PolePos.x += -TimeCycle_GetSunDirection()->x * (fPoleHeight / 2);
		PolePos.y += -TimeCycle_GetSunDirection()->y * (fPoleHeight / 2);

		Shadows_StoreStaticShadow((uintptr)pPole + nID + _TODOCONST(51), SHADOWTYPE_DARK, gpPostShadowTex, &PolePos,
				-TimeCycle_GetSunDirection()->x * (fPoleHeight / 2),
				-TimeCycle_GetSunDirection()->y * (fPoleHeight / 2),
				TimeCycle_GetShadowSideX()    * fPoleWidth,
				TimeCycle_GetShadowSideY()    * fPoleWidth,
				2 * (int32)((EntUp(pPole).z - 0.5f) * TimeCycle_GetShadowStrength() * 2.0f) / 3,
				0, 0, 0,
				15.0f, 1.0f, 40.0f, false, 0.0f);
	}
}

void
Shadows_SetRenderModeForShadowType(uint8 ShadowType)
{
	switch ( ShadowType )
	{
		case SHADOWTYPE_DARK:
		{
			RwRenderStateSet(rwRENDERSTATESRCBLEND,  (void *)rwBLENDSRCALPHA);
			RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
			break;
		}

		case SHADOWTYPE_ADDITIVE:
		{
			RwRenderStateSet(rwRENDERSTATESRCBLEND,  (void *)rwBLENDONE);
			RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDONE);
			break;
		}

		case SHADOWTYPE_INVCOLOR:
		{
			RwRenderStateSet(rwRENDERSTATESRCBLEND,  (void *)rwBLENDZERO);
			RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCCOLOR);
			break;
		}
	}
}


void
Shadows_RenderStoredShadows(void)
{
	PUSH_RENDERGROUP("CShadows::RenderStoredShadows");

	// Enter the C shared-buffer algorithm with the original arguments
	RenderBuffer_ClearRenderBuffer();

	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,      (void *)FALSE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE,       (void *)TRUE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
	RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS,    (void *)rwTEXTUREADDRESSCLAMP);


	for ( int32 i = 0; i < ShadowsStoredToBeRendered; i++ )
		asShadowsStored[i].m_nFlags.bRendered = false;


	for ( int32 i = 0; i < ShadowsStoredToBeRendered; i++ )
	{
		if ( !asShadowsStored[i].m_nFlags.bRendered )
		{
			Shadows_SetRenderModeForShadowType(asShadowsStored[i].m_ShadowType);

			ASSERT(asShadowsStored[i].m_pTexture != nil);

			RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(asShadowsStored[i].m_pTexture));

			for ( int32 j = i; j < ShadowsStoredToBeRendered; j++ )
			{
				if ( asShadowsStored[i].m_ShadowType   == asShadowsStored[j].m_ShadowType
					&& asShadowsStored[i].m_pTexture == asShadowsStored[j].m_pTexture )
				{
					// Delegate the rectangle covered by the shadow to the C implementation
					CVector shadowPos = asShadowsStored[j].m_vecPos;
					float fStartX, fEndX, fStartY, fEndY;
					ShadowMath_ShadowExtent(shadowPos.x, shadowPos.y, asShadowsStored[j].m_vecFront.x, asShadowsStored[j].m_vecFront.y, asShadowsStored[j].m_vecSide.x, asShadowsStored[j].m_vecSide.y, &fStartX, &fEndX, &fStartY, &fEndY);

					// Delegate the range of sectors to the C implementation
					int nStartX, nStartY, nEndX, nEndY;
					World_ClampSectorRange(World_GetSectorIndexX(fStartX), World_GetSectorIndexX(fEndX), NUMSECTORS_X, &nStartX, &nEndX);
					World_ClampSectorRange(World_GetSectorIndexY(fStartY), World_GetSectorIndexY(fEndY), NUMSECTORS_Y, &nStartY, &nEndY);

					World_AdvanceCurrentScanCode();

					for ( int32 y = nStartY; y <= nEndY; y++ )
					{
						for ( int32 x = nStartX; x <= nEndX; x++ )
						{
							CSector *pCurSector = World_GetSector(x, y);

							ASSERT(pCurSector != nil);
							
							if ( asShadowsStored[j].m_pCutsceneShadow )
							{
								Shadows_CastCutsceneShadowSectorList(&pCurSector->m_lists[ENTITYLIST_BUILDINGS],
										fStartX, fStartY,
										fEndX, fEndY,
										&shadowPos,
										asShadowsStored[j].m_vecFront.x,
										asShadowsStored[j].m_vecFront.y,
										asShadowsStored[j].m_vecSide.x,
										asShadowsStored[j].m_vecSide.y,
										asShadowsStored[j].m_nIntensity,
										asShadowsStored[j].m_nRed,
										asShadowsStored[j].m_nGreen,
										asShadowsStored[j].m_nBlue,
										asShadowsStored[j].m_fZDistance,
										asShadowsStored[j].m_fScale,
										nil,
										asShadowsStored[j].m_pCutsceneShadow);
	
								Shadows_CastCutsceneShadowSectorList(&pCurSector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP],
										fStartX, fStartY,
										fEndX, fEndY,
										&shadowPos,
										asShadowsStored[j].m_vecFront.x,
										asShadowsStored[j].m_vecFront.y,
										asShadowsStored[j].m_vecSide.x,
										asShadowsStored[j].m_vecSide.y,
										asShadowsStored[j].m_nIntensity,
										asShadowsStored[j].m_nRed,
										asShadowsStored[j].m_nGreen,
										asShadowsStored[j].m_nBlue,
										asShadowsStored[j].m_fZDistance,
										asShadowsStored[j].m_fScale,
										nil,
										asShadowsStored[j].m_pCutsceneShadow);
							}
							else if ( asShadowsStored[j].m_nFlags.bDrawOnBuildings )
							{
								Shadows_CastPlayerShadowSectorList(&pCurSector->m_lists[ENTITYLIST_BUILDINGS],
										fStartX, fStartY,
										fEndX, fEndY,
										&shadowPos,
										asShadowsStored[j].m_vecFront.x,
										asShadowsStored[j].m_vecFront.y,
										asShadowsStored[j].m_vecSide.x,
										asShadowsStored[j].m_vecSide.y,
										asShadowsStored[j].m_nIntensity,
										asShadowsStored[j].m_nRed,
										asShadowsStored[j].m_nGreen,
										asShadowsStored[j].m_nBlue,
										asShadowsStored[j].m_fZDistance,
										asShadowsStored[j].m_fScale,
										nil);
	
								Shadows_CastPlayerShadowSectorList(&pCurSector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP],
										fStartX, fStartY,
										fEndX, fEndY,
										&shadowPos,
										asShadowsStored[j].m_vecFront.x,
										asShadowsStored[j].m_vecFront.y,
										asShadowsStored[j].m_vecSide.x,
										asShadowsStored[j].m_vecSide.y,
										asShadowsStored[j].m_nIntensity,
										asShadowsStored[j].m_nRed,
										asShadowsStored[j].m_nGreen,
										asShadowsStored[j].m_nBlue,
										asShadowsStored[j].m_fZDistance,
										asShadowsStored[j].m_fScale,
										nil);
							}
							else
							{
								Shadows_CastShadowSectorList(&pCurSector->m_lists[ENTITYLIST_BUILDINGS],
										fStartX, fStartY,
										fEndX, fEndY,
										&shadowPos,
										asShadowsStored[j].m_vecFront.x,
										asShadowsStored[j].m_vecFront.y,
										asShadowsStored[j].m_vecSide.x,
										asShadowsStored[j].m_vecSide.y,
										asShadowsStored[j].m_nIntensity,
										asShadowsStored[j].m_nRed,
										asShadowsStored[j].m_nGreen,
										asShadowsStored[j].m_nBlue,
										asShadowsStored[j].m_fZDistance,
										asShadowsStored[j].m_fScale,
										nil);
	
								Shadows_CastShadowSectorList(&pCurSector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP],
										fStartX, fStartY,
										fEndX, fEndY,
										&shadowPos,
										asShadowsStored[j].m_vecFront.x,
										asShadowsStored[j].m_vecFront.y,
										asShadowsStored[j].m_vecSide.x,
										asShadowsStored[j].m_vecSide.y,
										asShadowsStored[j].m_nIntensity,
										asShadowsStored[j].m_nRed,
										asShadowsStored[j].m_nGreen,
										asShadowsStored[j].m_nBlue,
										asShadowsStored[j].m_fZDistance,
										asShadowsStored[j].m_fScale,
										nil);
							}
						}
					}

					asShadowsStored[j].m_nFlags.bRendered = true;
				}
			}

			// Enter the C shared-buffer algorithm with the original arguments
			RenderBuffer_RenderStuffInBuffer();
		}
	}

	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,      (void *)TRUE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE,       (void *)TRUE);
	RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS,    (void *)rwTEXTUREADDRESSWRAP);

	ShadowsStoredToBeRendered = 0;

	POP_RENDERGROUP();
}


void
Shadows_RenderStaticShadows(void)
{
	PUSH_RENDERGROUP("CShadows::RenderStaticShadows");

	// Enter the C shared-buffer algorithm with the original arguments
	RenderBuffer_ClearRenderBuffer();

	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,      (void *)FALSE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE,       (void *)TRUE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
	RwRenderStateSet(rwRENDERSTATEFOGENABLE,         (void *)FALSE);

	SetAlphaTest(0);

	for ( int32 i = 0; i < MAX_STATICSHADOWS; i++ )
		aStaticShadows[i].m_bRendered = false;

	for ( int32 i = 0; i < MAX_STATICSHADOWS; i++ )
	{
		if ( aStaticShadows[i].m_pPolyBunch && !aStaticShadows[i].m_bRendered )
		{
			Shadows_SetRenderModeForShadowType(aStaticShadows[i].m_nType);
			RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(aStaticShadows[i].m_pTexture));

			// optimization trick, render all shadows with same renderstate and texture
			for ( int32 j = i; j < MAX_STATICSHADOWS; j++ )
			{
				if ( aStaticShadows[j].m_pPolyBunch != nil
						&& aStaticShadows[i].m_nType    == aStaticShadows[j].m_nType
						&& aStaticShadows[i].m_pTexture == aStaticShadows[j].m_pTexture )
				{
					for ( CPolyBunch *bunch = aStaticShadows[j].m_pPolyBunch; bunch != nil; bunch = bunch->m_pNext )
					{
						RwImVertexIndex *pIndexes;
						RwIm3DVertex *pVerts;

						// Enter the C shared-buffer algorithm with the original arguments
						RenderBuffer_StartStoringLegacy(3 * (bunch->m_nNumVerts - 2), bunch->m_nNumVerts, &pIndexes, &pVerts);

						ASSERT(pIndexes != nil);
						ASSERT(pVerts != nil);

						for ( int32 k = 0; k < bunch->m_nNumVerts; k++ )
						{
							RwIm3DVertexSetRGBA(&pVerts[k],
									aStaticShadows[j].m_nRed,
									aStaticShadows[j].m_nGreen,
									aStaticShadows[j].m_nBlue,
									(int32)(aStaticShadows[j].m_nIntensity * (1.0f - Weather_Foggyness * 0.5f)));

							RwIm3DVertexSetU  (&pVerts[k], bunch->m_aU[k] / 200.0f);
							RwIm3DVertexSetV  (&pVerts[k], bunch->m_aV[k] / 200.0f);
							RwIm3DVertexSetPos(&pVerts[k], bunch->m_aVerts[k].x, bunch->m_aVerts[k].y,  bunch->m_aVerts[k].z + 0.03f);
						}

						for ( int32 k = 0; k < 3 * (bunch->m_nNumVerts - 2); k++ )
							pIndexes[k] = ShadowIndexList[k];

						// Enter the C shared-buffer algorithm with the original arguments
						RenderBuffer_StopStoring();
					}

					aStaticShadows[j].m_bRendered = true;
				}
			}

			// Enter the C shared-buffer algorithm with the original arguments
			RenderBuffer_RenderStuffInBuffer();
		}
	}
	RestoreAlphaTest();

	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,      (void *)TRUE);

	POP_RENDERGROUP();
}


static void // rouz edit (Claude)
Shadows_GeneratePolysForStaticShadow(int16 nStaticShadowID)
{
	// Delegate the rectangle covered by the shadow to the C implementation
	CVector shadowPos = aStaticShadows[nStaticShadowID].m_vecPosn;
	float fStartX, fEndX, fStartY, fEndY;
	ShadowMath_ShadowExtent(shadowPos.x, shadowPos.y, aStaticShadows[nStaticShadowID].m_vecFront.x, aStaticShadows[nStaticShadowID].m_vecFront.y, aStaticShadows[nStaticShadowID].m_vecSide.x, aStaticShadows[nStaticShadowID].m_vecSide.y, &fStartX, &fEndX, &fStartY, &fEndY);

	// Delegate the range of sectors to the C implementation
	int nStartX, nStartY, nEndX, nEndY;
	World_ClampSectorRange(World_GetSectorIndexX(fStartX), World_GetSectorIndexX(fEndX), NUMSECTORS_X, &nStartX, &nEndX);
	World_ClampSectorRange(World_GetSectorIndexY(fStartY), World_GetSectorIndexY(fEndY), NUMSECTORS_Y, &nStartY, &nEndY);

	World_AdvanceCurrentScanCode();

	for ( int32 y = nStartY; y <= nEndY; y++ )
	{
		for ( int32 x = nStartX; x <= nEndX; x++ )
		{
			CSector *pCurSector = World_GetSector(x, y);

			ASSERT(pCurSector != nil);

			Shadows_CastShadowSectorList(&pCurSector->m_lists[ENTITYLIST_BUILDINGS],
					fStartX, fStartY,
					fEndX, fEndY,
					&shadowPos,
					aStaticShadows[nStaticShadowID].m_vecFront.x,
					aStaticShadows[nStaticShadowID].m_vecFront.y,
					aStaticShadows[nStaticShadowID].m_vecSide.x,
					aStaticShadows[nStaticShadowID].m_vecSide.y,
					0, 0, 0, 0,
					aStaticShadows[nStaticShadowID].m_fZDistance,
					aStaticShadows[nStaticShadowID].m_fScale,
					&aStaticShadows[nStaticShadowID].m_pPolyBunch);

			Shadows_CastShadowSectorList(&pCurSector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP],
					fStartX, fStartY,
					fEndX, fEndY,
					&shadowPos,
					aStaticShadows[nStaticShadowID].m_vecFront.x,
					aStaticShadows[nStaticShadowID].m_vecFront.y,
					aStaticShadows[nStaticShadowID].m_vecSide.x,
					aStaticShadows[nStaticShadowID].m_vecSide.y,
					0, 0, 0, 0,
					aStaticShadows[nStaticShadowID].m_fZDistance,
					aStaticShadows[nStaticShadowID].m_fScale,
					&aStaticShadows[nStaticShadowID].m_pPolyBunch);
		}
	}
}


static void // rouz edit (Claude)
Shadows_CastShadowSectorList(CPtrList *PtrList, float fStartX, float fStartY, float fEndX, float fEndY, CVector *pPosn,
								float fFrontX, float fFrontY, float fSideX, float fSideY,
								int16 nIntensity, uint8 nRed, uint8 nGreen, uint8 nBlue,
								float fZDistance, float fScale, CPolyBunch **ppPolyBunch)
{
	ASSERT(pPosn != nil);

	CPtrNode *pNode = PtrList->first;

	CRect Bound;
	// Initialize rectangle bounds at the former local constructor boundary
	Rect_Init(&Bound);

	while ( pNode != nil )
	{
		CEntity *pEntity = (CEntity *)pNode->item;
		uint16 nScanCode = ENT(pEntity)->m_scanCode; // rouz edit (Claude)
		pNode = pNode->next;

		ASSERT( pEntity != nil );

		if ( nScanCode != World_GetCurrentScanCode() )
		{
			ENT(pEntity)->m_scanCode = World_GetCurrentScanCode(); // rouz edit (Claude)
			
			if ( ENT(pEntity)->bUsesCollision && !ENT(pEntity)->bDontCastShadowsOn) // rouz edit (Claude)
			{
				if ( IsAreaVisible(ENT(pEntity)->m_area) ) // rouz edit (Claude)
				{
					Bound = Entity_GetBoundRectDispatch(pEntity); // rouz edit (Claude)
	
					if ( fStartX < Bound.right
						&& fEndX > Bound.left
						&& fStartY < Bound.bottom
						&& fEndY > Bound.top )
					{
						if ( pPosn->z - fZDistance < EntPos(pEntity).z + EntityColModel(pEntity)->boundingBox.max.z
							&& EntPos(pEntity).z + EntityColModel(pEntity)->boundingBox.min.z < pPosn->z )
						{
							Shadows_CastShadowEntityXY(pEntity,
								fStartX, fStartY,
								fEndX, fEndY,
								pPosn,
								fFrontX, fFrontY,
								fSideX, fSideY,
								nIntensity, nRed, nGreen, nBlue,
								fZDistance, fScale, ppPolyBunch);
						}
					}
				}
			}
		}
	}
}


static void // rouz edit (Claude)
Shadows_CastPlayerShadowSectorList(CPtrList *PtrList, float fStartX, float fStartY, float fEndX, float fEndY, CVector *pPosn,
								float fFrontX, float fFrontY, float fSideX, float fSideY,
								int16 nIntensity, uint8 nRed, uint8 nGreen, uint8 nBlue,
								float fZDistance, float fScale, CPolyBunch **ppPolyBunch)
{
	ASSERT(pPosn != nil);

	CPtrNode *pNode = PtrList->first;

	CRect Bound;
	// Initialize rectangle bounds at the former local constructor boundary
	Rect_Init(&Bound);

	while ( pNode != nil )
	{
		CEntity *pEntity = (CEntity *)pNode->item;
		uint16 nScanCode = ENT(pEntity)->m_scanCode; // rouz edit (Claude)
		pNode = pNode->next;

		ASSERT( pEntity != nil );

		if ( nScanCode != World_GetCurrentScanCode() )
		{
			ENT(pEntity)->m_scanCode = World_GetCurrentScanCode(); // rouz edit (Claude)
			
			if ( ENT(pEntity)->bUsesCollision ) // rouz edit (Claude)
			{
				if ( IsAreaVisible(ENT(pEntity)->m_area) ) // rouz edit (Claude)
				{
					Bound = Entity_GetBoundRectDispatch(pEntity); // rouz edit (Claude)
	
					if ( fStartX < Bound.right
						&& fEndX > Bound.left
						&& fStartY < Bound.bottom
						&& fEndY > Bound.top )
					{
						if ( pPosn->z - fZDistance < EntPos(pEntity).z + EntityColModel(pEntity)->boundingBox.max.z
							&& EntPos(pEntity).z + EntityColModel(pEntity)->boundingBox.min.z < pPosn->z )
						{
							Shadows_CastShadowEntityXY(pEntity,
								fStartX, fStartY,
								fEndX, fEndY,
								pPosn,
								fFrontX, fFrontY,
								fSideX, fSideY,
								nIntensity, nRed, nGreen, nBlue,
								fZDistance, fScale, ppPolyBunch);
						}
					}
				}
			}
		}
	}
}


static void // rouz edit (Claude)
Shadows_CastCutsceneShadowSectorList(CPtrList *PtrList, float fStartX, float fStartY, float fEndX, float fEndY, CVector *pPosn,
								float fFrontX, float fFrontY, float fSideX, float fSideY,
								int16 nIntensity, uint8 nRed, uint8 nGreen, uint8 nBlue,
								float fZDistance, float fScale, CPolyBunch **ppPolyBunch, CutsceneShadow *pShadow)
{
	ASSERT(pPosn != nil);
	ASSERT(pShadow != nil);
	
	CPtrNode *pNode = PtrList->first;

	CRect Bound;
	// Initialize rectangle bounds at the former local constructor boundary
	Rect_Init(&Bound);

	while ( pNode != nil )
	{
		CEntity *pEntity = (CEntity *)pNode->item;
		uint16 nScanCode = ENT(pEntity)->m_scanCode; // rouz edit (Claude)
		pNode = pNode->next;

		ASSERT( pEntity != nil );

		if ( nScanCode != World_GetCurrentScanCode() )
		{
			ENT(pEntity)->m_scanCode = World_GetCurrentScanCode(); // rouz edit (Claude)
			
			if ( ENT(pEntity)->bUsesCollision ) // rouz edit (Claude)
			{
				if ( IsAreaVisible(ENT(pEntity)->m_area) ) // rouz edit (Claude)
				{
					Bound = Entity_GetBoundRectDispatch(pEntity); // rouz edit (Claude)
	
					if ( fStartX < Bound.right
						&& fEndX > Bound.left
						&& fStartY < Bound.bottom
						&& fEndY > Bound.top )
					{
						if ( pPosn->z - fZDistance < EntPos(pEntity).z + EntityColModel(pEntity)->boundingBox.max.z
							&& EntPos(pEntity).z + EntityColModel(pEntity)->boundingBox.min.z < pPosn->z )
						{
							Shadows_CastShadowEntityXYZ(pEntity, pPosn,
								fFrontX, fFrontY,
								fSideX, fSideY,
								nIntensity, nRed, nGreen, nBlue,
								fZDistance, fScale, ppPolyBunch, pShadow);
						}
					}
				}
			}
		}
	}
}

static void // rouz edit (Claude)
Shadows_CastShadowEntityXY(CEntity *pEntity,  float fStartX, float fStartY, float fEndX, float fEndY, CVector *pPosn,
							float fFrontX, float fFrontY, float fSideX, float fSideY,
							int16 nIntensity, uint8 nRed, uint8 nGreen, uint8 nBlue,
							float fZDistance, float fScale, CPolyBunch **ppPolyBunch)
{
	ASSERT(pEntity != nil);
	ASSERT(pPosn != nil);

	static CVector List   [20];
	static CVector Texture[20];
	static CVector Points [4];

	CColModel *pCol = EntityColModel(pEntity);
	ASSERT(pCol != nil);

#ifndef MASTER
	if ( gbPrintShite )
		printf("MI:%d Triangles:%d Coors:%f %f BBoxXY:%f %f\n",
			ENT(pEntity)->m_modelIndex,
			pCol->numTriangles,
			EntPos(pEntity).x,
			EntPos(pEntity).y,
			CollisionVector_ToNative(Box_GetSize(&pCol->boundingBox)).x,
			CollisionVector_ToNative(Box_GetSize(&pCol->boundingBox)).y);
#endif
	
	Collision_CalculateTrianglePlanes(pCol);

	// Delegate the shadow quad and its bounds to the C implementation
	CVector posRelToEntity = VSub(*pPosn, EntPos(pEntity)); // rouz edit (Claude)
	float MinX, MaxX, MinY, MaxY;
	ShadowMath_ProjectQuad(fFrontX, fFrontY, fSideX, fSideY, EntRight(pEntity).x, EntRight(pEntity).y, EntForward(pEntity).x, EntForward(pEntity).y,
		posRelToEntity.x, posRelToEntity.y, (VectorMath3*)Points, &MinX, &MaxX, &MinY, &MaxY);

	float MaxZ = pPosn->z - EntPos(pEntity).z;
	float MinZ = MaxZ - fZDistance;

	for ( int32 i = 0; i < pCol->numTriangles; i++ )
	{
		CColTrianglePlane *pColTriPlanes = pCol->trianglePlanes;
		ASSERT(pColTriPlanes != nil);

		CVector normal;
		ColTrianglePlane_GetNormal(&pColTriPlanes[i],&normal.x,&normal.y,&normal.z);
		if ( General_AbsAbove(normal.z, 0.1f) )
		{
			CColTriangle *pColTri = pCol->triangles;
			ASSERT(pColTri != nil);

			CVector PointA, PointB, PointC;

			// Invoke the complete C collision owner at the original native lifetime or operation boundary
			PointA = CollisionVector_ToNative(ColModel_GetTrianglePoint(pCol,pColTri[i].a));
			// Invoke the complete C collision owner at the original native lifetime or operation boundary
			PointB = CollisionVector_ToNative(ColModel_GetTrianglePoint(pCol,pColTri[i].b));
			// Invoke the complete C collision owner at the original native lifetime or operation boundary
			PointC = CollisionVector_ToNative(ColModel_GetTrianglePoint(pCol,pColTri[i].c));

			if (   (PointA.x > MinX || PointB.x > MinX || PointC.x > MinX)
				&& (PointA.x < MaxX || PointB.x < MaxX || PointC.x < MaxX)
				&& (PointA.y > MinY || PointB.y > MinY || PointC.y > MinY)
				&& (PointA.y < MaxY || PointB.y < MaxY || PointC.y < MaxY)
				&& (PointA.z < MaxZ || PointB.z < MaxZ || PointC.z < MaxZ)
				&& (PointA.z > MinZ || PointB.z > MinZ || PointC.z > MinZ) )

			{
				// Delegate the clipping of the shadow quad to the triangle to the C implementation
				int32 numVerts3 = ShadowMath_ClipQuadToTriangle((VectorMath3*)List, (VectorMath3*)Texture, (const VectorMath3*)Points,
					*(VectorMath3*)&PointA, *(VectorMath3*)&PointB, *(VectorMath3*)&PointC);

				if ( numVerts3 >= 3 )
				{
					CVector norm;

					ColTrianglePlane_GetNormal(&pColTriPlanes[i],&norm.x,&norm.y,&norm.z);

					// Delegate the placement of the polygon on the triangle plane and in the world to the C implementation
					CVector entityPos = EntPos(pEntity);
					ShadowMath_ClippedToWorld((VectorMath3*)List, numVerts3, *(VectorMath3*)&norm, *(VectorMath3*)&PointA, EntForward(pEntity).x, EntForward(pEntity).y,
						EntRight(pEntity).x, EntRight(pEntity).y, *(VectorMath3*)&entityPos); // rouz edit (Claude)


					if ( ppPolyBunch != nil )
					{
						if ( pEmptyBunchList != nil )
						{
							CPolyBunch *pBunch = pEmptyBunchList;
							ASSERT(pBunch != nil);
							pEmptyBunchList = pEmptyBunchList->m_pNext;
							pBunch->m_pNext = *ppPolyBunch;
							*ppPolyBunch = pBunch;
	
							pBunch->m_nNumVerts = numVerts3;
	
							for ( int32 j = 0; j < numVerts3; j++ )
							{
								int32 in = j + 10;
	
								pBunch->m_aVerts[j] = List[in];
	
								pBunch->m_aU[j] = (int32)(Texture[in].x * 200.0f);
								pBunch->m_aV[j] = (int32)(Texture[in].y * 200.0f);
							}
						}
					}
					else
					{
						RwImVertexIndex *pIndexes;
						RwIm3DVertex *pVerts;

						// Enter the C shared-buffer algorithm with the original arguments
						RenderBuffer_StartStoringLegacy(3 * (numVerts3 - 2), numVerts3, &pIndexes, &pVerts);

						ASSERT(pIndexes != nil);
						ASSERT(pVerts != nil);


						for ( int32 j = 0; j < numVerts3; j++ )
						{
							int32 in = j + 10;

							RwIm3DVertexSetRGBA(&pVerts[j], nRed, nGreen, nBlue, nIntensity);
							RwIm3DVertexSetU   (&pVerts[j], Texture[in].x*fScale);
							RwIm3DVertexSetV   (&pVerts[j], Texture[in].y*fScale);
							RwIm3DVertexSetPos (&pVerts[j], List[in].x, List[in].y, List[in].z + 0.03f);
						}

						for ( int32 j = 0; j < 3*(numVerts3 - 2); j++ )
							pIndexes[j] = ShadowIndexList[j];

						// Enter the C shared-buffer algorithm with the original arguments
						RenderBuffer_StopStoring();
					}
				}
			}
		}
	}
}


typedef struct _ProjectionParam
{
	RwV3d               at;     /* Camera at vector */
	RwMatrix            invMatrix; /* Transforms to shadow camera space */
	RwUInt8             shadowValue; /* Shadow opacity value */
	RwBool              fade;   /* Shadow fades with distance */
	RwUInt32            numIm3DBatch; /* Number of buffer flushes */
	RwMatrix            entityMatrix;
}
ProjectionParam;

RwV3d *ShadowRenderTriangleCB(RwV3d *points, RwV3d *normal, ProjectionParam *param)
{
	RwV3d vIn[3];
	RwV3d vShad[3];
	
	RwV3dTransformPoints(&vIn[0], points, 3, &param->entityMatrix);
	
	/*
	 *  Reject backfacing triangles
	 *  This reject the triangles parallel to the light as well 
	 */
	if (RwV3dDotProduct(normal, &param->at) > 0.0f)
	{
		return points;
	}
	
	RwV3dTransformPoints(&vShad[0], &vIn[0], 3, &param->invMatrix);
	
	/*
	 *  Reject triangles behind the camera (z test). Note that any world 
	 *  triangles lying in front of the camera but before the object may 
	 *  have a shadow applied. To minimize such artefacts, this test could 
	 *  be modified to use a specific value rather than 0.0f, perhaps
	 *  to reject triangles behind the center plane of the object.
	 *
	 *  Reject triangles that lie entirely outside the shadow texture range
	 *  (x,y test).
	 */
	if (((vShad[0].z < 0.0f) && (vShad[1].z < 0.0f)
		&& (vShad[2].z < 0.0f)) || ((vShad[0].x < 0.0f)
									&& (vShad[1].x < 0.0f)
									&& (vShad[2].x < 0.0f))
		|| ((vShad[0].x > 1.0f) && (vShad[1].x > 1.0f)
			&& (vShad[2].x > 1.0f)) || ((vShad[0].y < 0.0f)
										&& (vShad[1].y < 0.0f)
										&& (vShad[2].y < 0.0f))
		|| ((vShad[0].y > 1.0f) && (vShad[1].y > 1.0f)
			&& (vShad[2].y > 1.0f)))
	{
		return points;
	}
	
	RwIm3DVertex *imv = nil;
	RwImVertexIndex *imi = nil;
	
	// Enter the C shared-buffer algorithm with the original arguments
	RenderBuffer_StartStoringLegacy(3, 3, &imi, &imv);
	
	/*
	 *  Set the immediate mode vertices for this triangle
	 */
	
	RwIm3DVertexSetPos(imv, vIn[0].x, vIn[0].y, vIn[0].z);
	RwIm3DVertexSetPos(imv + 1, vIn[1].x, vIn[1].y, vIn[1].z);
	RwIm3DVertexSetPos(imv + 2, vIn[2].x, vIn[2].y, vIn[2].z);
	
	RwIm3DVertexSetU(imv, vShad[0].x);
	RwIm3DVertexSetU(imv + 1, vShad[1].x);
	RwIm3DVertexSetU(imv + 2, vShad[2].x);
	
	RwIm3DVertexSetV(imv, vShad[0].y);
	RwIm3DVertexSetV(imv + 1, vShad[1].y);
	RwIm3DVertexSetV(imv + 2, vShad[2].y);
	
	/*
	 *  Do we fade out the shadow with distance?
	 */
	if (param->fade)
	{
		RwReal              fadeVal;
		RwUInt8             val;
		
		fadeVal = 1.0f - vShad[0].z * vShad[0].z;
		val =
			(fadeVal <
			0.0f) ? 0 : (RwUInt8) (fadeVal * param->shadowValue);
		RwIm3DVertexSetRGBA(imv, val, val, val, val);
		
		fadeVal = 1.0f - vShad[1].z * vShad[1].z;
		val =
			(fadeVal <
			0.0f) ? 0 : (RwUInt8) (fadeVal * param->shadowValue);
		RwIm3DVertexSetRGBA(imv + 1, val, val, val, val);
		
		fadeVal = 1.0f - vShad[2].z * vShad[2].z;
		val =
			(fadeVal <
			0.0f) ? 0 : (RwUInt8) (fadeVal * param->shadowValue);
		RwIm3DVertexSetRGBA(imv + 2, val, val, val, val);
	}
	else
	{
		RwUInt8             val = param->shadowValue;
		
		RwIm3DVertexSetRGBA(imv, val, val, val, val);
		RwIm3DVertexSetRGBA(imv + 1, val, val, val, val);
		RwIm3DVertexSetRGBA(imv + 2, val, val, val, val);
	}

	/*
	 *  Update buffer position 
	 */
	imi[0] = 0;
	imi[1] = 1;
	imi[2] = 2;
	
	// Enter the C shared-buffer algorithm with the original arguments
	RenderBuffer_StopStoring();
	
	return points;
}

static void // rouz edit (Claude)
Shadows_CastShadowEntityXYZ(CEntity *pEntity, CVector *pPosn,
								float fFrontX, float fFrontY, float fSideX, float fSideY,
								int16 nIntensity, uint8 nRed, uint8 nGreen, uint8 nBlue,
								float fZDistance, float fScale, CPolyBunch **ppPolyBunch, CutsceneShadow *pShadow)
{
	ASSERT(pEntity != nil);
	ASSERT(pPosn != nil);
	
	if ( pShadow )
	{
		ProjectionParam proj;
		RwV3d scl;
		RwV3d tr;
		
		// Use the C shadow operation with its canonical record and explicit lifecycle
		ShadowCamera *shadow = CutsceneShadow_GetShadowCamera(pShadow,CUTSCENE_SHADOW_RASTER);
		CColModel *collision  = EntityColModel(pEntity);
		
		Collision_CalculateTrianglePlanes(collision);
		
		RwMatrix mat;
		// Use the C shadow operation with its canonical record and explicit lifecycle
		mat = *RwFrameGetMatrix(RwCameraGetFrame((RwCamera*)ShadowCamera_GetRwCamera(shadow)));
		
		RwV3d        Xaxis = { 1.0f, 0.0f, 0.0f };

		RwMatrixRotate(&mat, &Xaxis, -45.0f, rwCOMBINEPRECONCAT);
		
		proj.at = mat.at;
		Matrix_CopyToRwMatrix(MAT(pEntity), &proj.entityMatrix); // rouz edit (Claude)

		RwMatrixInvert(&proj.invMatrix, &mat);		
		// Use the C shadow operation with its canonical record and explicit lifecycle
		RwReal radius = RwCameraGetViewWindow((RwCamera*)ShadowCamera_GetRwCamera(shadow))->x;
		
		scl.x = scl.y = -0.5f / (radius*0.9f);
		scl.z = 1.0f / (radius*0.8f);
		RwMatrixScale(&proj.invMatrix, &scl, rwCOMBINEPOSTCONCAT);
		
		tr.x = 0.5f;
		tr.y = tr.z = 0.0f;
		RwMatrixTranslate(&proj.invMatrix, &tr, rwCOMBINEPOSTCONCAT);
		
		proj.shadowValue = nIntensity;
		proj.fade = 0;
		
		RwMatrix matrix;
		Matrix_CopyToRwMatrix(MAT(pEntity), &matrix); // rouz edit (Claude)
		RwMatrix invMatrix;
		RwMatrixInvert(&invMatrix, &matrix);
		

		// Use the C shadow operation with its canonical record and explicit lifecycle
		const ShadowSphere baseSphere=CutsceneShadow_GetBaseSphere(pShadow);
		// Use the C shadow operation with its canonical record and explicit lifecycle
		//+ rouz edit (Claude)
		CVector center = V3(baseSphere.center.x - fFrontX * 1.1f, baseSphere.center.y - fFrontY * 1.1f, baseSphere.center.z - 0.5f);
		
		CSphere sphere;
		Sphere_Set(&sphere,2.0f,COLLISION_POINT_REF(center));

		RwV3d point;
		RwV3dTransformPoints(&point, (RwV3d*)&center, 1, &invMatrix);
		
		CColSphere colSphere;
		CVector sphereCenter1 = V3(point.x, point.y, point.z);
		ColSphere_Set(&colSphere,2.0f,COLLISION_POINT_REF(sphereCenter1),0,0);
		//- rouz edit (Claude)
		
		int i = 0;
		while ( i < collision->numTriangles )
        {
			CVector p[3];

			// Invoke the complete C collision owner at the original native lifetime or operation boundary
			p[0] = CollisionVector_ToNative(ColModel_GetTrianglePoint(collision,collision->triangles[i].a));
			// Invoke the complete C collision owner at the original native lifetime or operation boundary
			p[1] = CollisionVector_ToNative(ColModel_GetTrianglePoint(collision,collision->triangles[i].b));
			// Invoke the complete C collision owner at the original native lifetime or operation boundary
			p[2] = CollisionVector_ToNative(ColModel_GetTrianglePoint(collision,collision->triangles[i].c));
			
			if ( CollisionTriangle_TestSphereTriangle(&colSphere, collision->vertices, &collision->triangles[i], &collision->trianglePlanes[i]) ) // rouz edit (Claude)
			{
				CVector n;
                // Read the complete normal through the representation-independent C operation
                ColTrianglePlane_GetNormal(&collision->trianglePlanes[i],&n.x,&n.y,&n.z);
				//+ rouz edit (Claude)
				for ( int k = 0; k < 3; k++ )
				{
					p[k].x += n.x * 0.028f;
					p[k].y += n.y * 0.028f;
					p[k].z += n.z * 0.028f;
				}

				if ( !ShadowRenderTriangleCB((RwV3d*)p, (RwV3d*)&n, &proj) )
				//- rouz edit (Claude)
					break;
			}
			i++;
		}
	}
}

void
Shadows_UpdateStaticShadows(void)
{
	for ( int32 i = 0; i < MAX_STATICSHADOWS; i++ )
	{
		if ( aStaticShadows[i].m_pPolyBunch != nil && !aStaticShadows[i].m_bJustCreated
			&& (!aStaticShadows[i].m_bTemp || (*Timer_GetTimeInMilliseconds()) > aStaticShadows[i].m_nTimeCreated + 5000) )
		{
			StaticShadow_Free(&aStaticShadows[i]);
		}

		aStaticShadows[i].m_bJustCreated = false;
	}
}

void
Shadows_UpdatePermanentShadows(void)
{
	for ( int32 i = 0; i < MAX_PERMAMENTSHADOWS; i++ )
	{
		if ( aPermanentShadows[i].m_nType != SHADOWTYPE_NONE )
		{
			uint32 timePassed = (*Timer_GetTimeInMilliseconds()) - aPermanentShadows[i].m_nTimeCreated;

			if ( timePassed >= aPermanentShadows[i].m_nLifeTime )
				aPermanentShadows[i].m_nType = SHADOWTYPE_NONE;
			else
			{
				bool bOk;
				if ( timePassed >= (aPermanentShadows[i].m_nLifeTime * 3 / 4) )
				{
					// timePassed == 0                                -> 4
					// timePassed == aPermanentShadows[i].m_nLifeTime -> 0
					float fMult = 1.0f - (float)(timePassed - (aPermanentShadows[i].m_nLifeTime * 3 / 4)) / (aPermanentShadows[i].m_nLifeTime / 4);

					bOk = Shadows_StoreStaticShadow((uintptr)&aPermanentShadows[i],
						aPermanentShadows[i].m_nType,
						aPermanentShadows[i].m_pTexture,
						&aPermanentShadows[i].m_vecPos,
						aPermanentShadows[i].m_vecFront.x,
						aPermanentShadows[i].m_vecFront.y,
						aPermanentShadows[i].m_vecSide.x,
						aPermanentShadows[i].m_vecSide.y,
						(int32)(aPermanentShadows[i].m_nIntensity * fMult),
						(int32)(aPermanentShadows[i].m_nRed       * fMult),
						(int32)(aPermanentShadows[i].m_nGreen     * fMult),
						(int32)(aPermanentShadows[i].m_nBlue      * fMult),
						aPermanentShadows[i].m_fZDistance,
						1.0f, 40.0f, false, 0.0f);
				}
				else
				{
					bOk = Shadows_StoreStaticShadow((uintptr)&aPermanentShadows[i],
						aPermanentShadows[i].m_nType,
						aPermanentShadows[i].m_pTexture,
						&aPermanentShadows[i].m_vecPos,
						aPermanentShadows[i].m_vecFront.x,
						aPermanentShadows[i].m_vecFront.y,
						aPermanentShadows[i].m_vecSide.x,
						aPermanentShadows[i].m_vecSide.y,
						aPermanentShadows[i].m_nIntensity,
						aPermanentShadows[i].m_nRed,
						aPermanentShadows[i].m_nGreen,
						aPermanentShadows[i].m_nBlue,
						aPermanentShadows[i].m_fZDistance,
						1.0f, 40.0f, false, 0.0f);
				}
				
				if ( !bOk )
					aPermanentShadows[i].m_nType = SHADOWTYPE_NONE;
			}
		}
	}
}

static void // rouz edit (Claude)
StaticShadow_Free(CStaticShadow *self)
{
	// Give the polygon bunches back to the empty list in C
	SList_MoveChainToFront((void**)&self->m_pPolyBunch, (void**)&pEmptyBunchList, offsetof(CPolyBunch, m_pNext));

	self->m_nId = 0;
}

void
Shadows_CalcPedShadowValues(CVector vecLightDir,
							float *pfFrontX, float *pfFrontY,
							float *pfSideX, float *pfSideY,
							float *pfDisplacementX, float *pfDisplacementY)
{
	ASSERT(pfFrontX != nil);
	ASSERT(pfFrontY != nil);
	ASSERT(pfSideX != nil);
	ASSERT(pfSideY != nil);
	ASSERT(pfDisplacementX != nil);
	ASSERT(pfDisplacementY != nil);

	// Delegate to the C implementation
	ShadowMath_CalcPedShadowValues(vecLightDir.x, vecLightDir.y, pfFrontX, pfFrontY, pfSideX, pfSideY, pfDisplacementX, pfDisplacementY);
}


void
Shadows_RenderExtraPlayerShadows(void)
{
#ifdef FIX_BUGS
	if (Replay_IsPlayingBack()) // rouz edit (ChatGPT)
		return;
#endif
	if ( TimeCycle_GetLightShadowStrength() != 0 )
	{
		CVehicle *pCar = FindPlayerVehicle();
		if ( pCar == nil )
			; // R* cut it out for playerped
		else
		{
			if ( ENT(pCar)->m_modelIndex != MI_RCBANDIT 
				//+ rouz edit (Claude)
				&& Vehicle_GetAppearanceOf(pCar) != VEHICLE_APPEARANCE_BIKE
				&& VEH(pCar)->m_vehType != VEHICLE_TYPE_BIKE && VEH(pCar)->m_vehType != VEHICLE_TYPE_PLANE && VEH(pCar)->m_vehType != VEHICLE_TYPE_BOAT )
				//- rouz edit (Claude)
			{
				CVector playerCoors; // rouz edit (Claude)
				PlayerInfo_GetPlayerCoors(&playerCoors); // rouz edit (Claude)
				for ( int32 i = 0; i < PointLights_NumLights; i++ )
				{
					if (  PointLights_aLights[i].type == POINTLIGHTS_LIGHT_POINT
						&& PointLights_aLights[i].castExtraShadows
						&&(0.0f != PointLights_aLights[i].red
						|| 0.0f != PointLights_aLights[i].green
						|| 0.0f != PointLights_aLights[i].blue) )
					{
						//+ rouz edit (Claude)
						CVector vecLight = VSub(PointLights_VectorToLegacy(PointLights_aLights[i].coors), playerCoors);
						float fLightDist = Sqrt(vecLight.x*vecLight.x + vecLight.y*vecLight.y + vecLight.z*vecLight.z);
						//- rouz edit (Claude)
						float fRadius = PointLights_aLights[i].radius;

						if ( fLightDist < fRadius )
						{
							// fLightDist == 0       -> 2.0f
							// fLightDist == fRadius -> 0.0f
							float fMult = (1.0f - (2.0f * fLightDist - fRadius) / fRadius);

							int32 nColorStrength;
							if ( fLightDist < fRadius*0.5f )
								nColorStrength = (5*TimeCycle_GetLightShadowStrength()/8);
							else
								nColorStrength = (int32)((5*TimeCycle_GetLightShadowStrength()/8) * fMult);

							float fInv = 1.0f / fLightDist;
							vecLight.x *= fInv;
							vecLight.y *= fInv;
							vecLight.z *= fInv;

							CVector shadowPos = EntPos(pCar);

							shadowPos.x -= vecLight.x * 1.2f;
							shadowPos.y -= vecLight.y * 1.2f;

							float fVehicleWidth   = CollisionVector_ToNative(Box_GetSize(&EntityColModel(pCar)->boundingBox)).x;
							float fVehicleHeight  = CollisionVector_ToNative(Box_GetSize(&EntityColModel(pCar)->boundingBox)).y;

							shadowPos.x -= ((fVehicleHeight/2) - EntityColModel(pCar)->boundingBox.max.y)
											* EntForward(pCar).x;

							shadowPos.y -= ((fVehicleHeight/2) - EntityColModel(pCar)->boundingBox.max.y)
											* EntForward(pCar).y;

							if ( MAT(pCar)->uz > 0.0f ) // rouz edit (Claude)
							{
								Shadows_StoreShadowToBeRenderedTex(SHADOWTYPE_DARK, gpShadowCarTex, &shadowPos,
									EntForward(pCar).x * (fVehicleHeight/2),
									EntForward(pCar).y * (fVehicleHeight/2),
									EntRight(pCar).x   * (fVehicleWidth/3),
									EntRight(pCar).y   * (fVehicleWidth/3),
									nColorStrength, 0, 0, 0,
									4.5f, false, 1.0f, nil, false);
							}
							else
							{
								Shadows_StoreShadowToBeRenderedTex(SHADOWTYPE_DARK, gpShadowCarTex, &shadowPos,
									EntForward(pCar).x * (fVehicleHeight/2),
									EntForward(pCar).y * (fVehicleHeight/2),
									-EntRight(pCar).x  * (fVehicleWidth/2),
									-EntRight(pCar).y  * (fVehicleWidth/2),
									nColorStrength, 0, 0, 0,
									4.5f, false, 1.0f, nil, false);
							}
						}
					}
				}
			}
		}
	}
}

void
Shadows_TidyUpShadows(void)
{
	for ( int32 i = 0; i < MAX_PERMAMENTSHADOWS; i++ )
		aPermanentShadows[i].m_nType = SHADOWTYPE_NONE;
}

void
Shadows_RenderIndicatorShadow(uint32 nID, uint8 ShadowType, RwTexture *pTexture,  CVector *pPosn,
								float fFrontX, float fFrontY, float fSideX, float fSideY,
								int16 nIntensity)
{
	ASSERT(pPosn != nil);

	// Enter the C 3D-marker controller with the original arguments
	Markers3D_PlaceMarkerSetLegacyInput(nID, MARKERTYPE_CYLINDER, pPosn, Max(fFrontX, -fSideY), // rouz edit (Claude)
		SPHERE_MARKER_R, SPHERE_MARKER_G, SPHERE_MARKER_B,
		SPHERE_MARKER_A, SPHERE_MARKER_PULSE_PERIOD, 0.2f, 0);
}

//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)

//+ rouz edit (Claude)
// C entry point with the default camera and queue
void
Shadows_StoreShadowForVehicle(void *pCar, int type)
{
	Shadows_StoreShadowForVehicleEx((CVehicle*)pCar, (VEH_SHD_TYPE)type, nil, false);
}
//- rouz edit (Claude)
