//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#pragma once

#define MAX_STOREDSHADOWS    48
#define MAX_POLYBUNCHES      380
#define MAX_STATICSHADOWS    48
#define MAX_PERMAMENTSHADOWS 48

struct CPtrList;
struct CutsceneShadow;

enum eShadowType
{
	SHADOWTYPE_NONE = 0,
	SHADOWTYPE_DARK,
	SHADOWTYPE_ADDITIVE,
	SHADOWTYPE_INVCOLOR
};
typedef enum eShadowType eShadowType;
typedef enum eShadowTextureType eShadowTextureType;
typedef enum VEH_SHD_TYPE VEH_SHD_TYPE;

enum eShadowTextureType
{
    SHADOWTEX_NONE = 0,
    SHADOWTEX_CAR,
    SHADOWTEX_PED,
    SHADOWTEX_EXPLOSION,
    SHADOWTEX_HELI,
    SHADOWTEX_HEADLIGHTS,
    SHADOWTEX_BLOOD
};

enum VEH_SHD_TYPE
{
	VEH_SHD_TYPE_CAR = 0,
	VEH_SHD_TYPE_BIKE,
	VEH_SHD_TYPE_HELI,
	VEH_SHD_TYPE_SEAPLANE,
	VEH_SHD_TYPE_RCPLANE,
};

//+ rouz edit (Claude)
// The shadow records are plain structs shared by C and C++
typedef struct CutsceneShadow CutsceneShadow;
typedef struct CEntity CEntity;
typedef struct CVehicle CVehicle;
typedef struct CPed CPed;
typedef struct CCutsceneObject CCutsceneObject;
typedef struct CStoredShadow CStoredShadow;
typedef struct CPolyBunch CPolyBunch;
typedef struct CStaticShadow CStaticShadow;
typedef struct CPermanentShadow CPermanentShadow;

struct CStoredShadow
{
	CVector m_vecPos;
	CVector2D m_vecFront;
	CVector2D m_vecSide;
	float m_fZDistance;
	float m_fScale;
	RwTexture *m_pTexture;
	CutsceneShadow *m_pCutsceneShadow;
	int16 m_nIntensity;
	uint8 m_ShadowType;
	uint8 m_nRed;
	uint8 m_nGreen;
	uint8 m_nBlue;
	struct
	{
		uint8 bDrawOnWater      : 1;
		uint8 bRendered         : 1;
		uint8 bDrawOnBuildings  : 1;
	} m_nFlags;
};

VALIDATE_SIZE(CStoredShadow, 0x30);

struct CPolyBunch
{
	CVector m_aVerts[7];
	struct CPolyBunch *m_pNext;
	int16 m_nNumVerts;
	uint8 m_aU[7];
	uint8 m_aV[7];
};

VALIDATE_SIZE(CPolyBunch, 0x6C);

struct CStaticShadow
{
	uint32 m_nId;
	CPolyBunch *m_pPolyBunch;
	uint32 m_nTimeCreated;
	CVector m_vecPosn;
	CVector2D m_vecFront;
	CVector2D m_vecSide;
	float m_fZDistance;
	float m_fScale;
	RwTexture *m_pTexture;
	int16 m_nIntensity; // unsigned ?
	uint8 m_nType;
	uint8 m_nRed;
	uint8 m_nGreen;
	uint8 m_nBlue;
	bool m_bJustCreated;
	bool m_bRendered;
	bool m_bTemp;
};

VALIDATE_SIZE(CStaticShadow, 0x40);

struct CPermanentShadow
{
	CVector m_vecPos;
	CVector2D m_vecFront;
	CVector2D m_vecSide;
	float m_fZDistance;
	float m_fScale;
	uint32 m_nTimeCreated;
	uint32 m_nLifeTime;
	RwTexture *m_pTexture;
	int16 m_nIntensity;
	uint8 m_nType;	// eShadowType
	uint8 m_nRed;
	uint8 m_nGreen;
	uint8 m_nBlue;
};

VALIDATE_SIZE(CPermanentShadow, 0x38);

extern int16            Shadows_ShadowsStoredToBeRendered;
extern CStoredShadow    Shadows_asShadowsStored  [MAX_STOREDSHADOWS];
extern CPolyBunch       Shadows_aPolyBunches     [MAX_POLYBUNCHES];
extern CStaticShadow    Shadows_aStaticShadows   [MAX_STATICSHADOWS];
extern CPolyBunch      *Shadows_pEmptyBunchList;
extern CPermanentShadow Shadows_aPermanentShadows[MAX_PERMAMENTSHADOWS];

void Shadows_Init(void);
void Shadows_Shutdown(void);
void Shadows_StoreShadowToBeRendered(uint8 ShadowTexture, CVector *pPosn, float fFrontX, float fFrontY, float fSideX, float fSideY, int16 nIntensity, uint8 nRed, uint8 nGreen, uint8 nBlue);
void Shadows_StoreShadowForVehicleEx(CVehicle *pCar, VEH_SHD_TYPE type, const CVector *pCameraPosition, bool forceTemporary);
void Shadows_StoreCarLightShadow(CVehicle *pCar, int32 nID, RwTexture *pTexture, CVector *pPosn, float fFrontX, float fFrontY, float fSideX, float fSideY, uint8 nRed, uint8 nGreen, uint8 nBlue, float fMaxViewAngle);
void Shadows_StoreShadowForPed(CPed *pPed, float fDisplacementX, float fDisplacementY, float fFrontX, float fFrontY, float fSideX, float fSideY);
void Shadows_StoreShadowForTree(CEntity *pTree);
void Shadows_SetRenderModeForShadowType(uint8 ShadowType);
void Shadows_RenderStoredShadows(void);
void Shadows_RenderStaticShadows(void);
void Shadows_UpdateStaticShadows(void);
void Shadows_UpdatePermanentShadows(void);
void Shadows_CalcPedShadowValues(CVector vecLightDir, float *pfFrontX, float *pfFrontY, float *pfSideX, float *pfSideY, float *pfDisplacementX, float *pfDisplacementY);
void Shadows_RenderExtraPlayerShadows(void);
void Shadows_TidyUpShadows(void);
//- rouz edit (Claude)

extern RwTexture *gpShadowCarTex;
extern RwTexture *gpShadowPedTex;
extern RwTexture *gpShadowHeliTex;
extern RwTexture *gpShadowBikeTex;
extern RwTexture *gpShadowBaronTex;
extern RwTexture *gpShadowExplosionTex;
extern RwTexture *gpShadowHeadLightsTex;
extern RwTexture *gpOutline1Tex;
extern RwTexture *gpOutline2Tex;
extern RwTexture *gpOutline3Tex;
extern RwTexture *gpBloodPoolTex;
extern RwTexture *gpReflectionTex;
extern RwTexture *gpWalkDontTex;
extern RwTexture *gpCrackedGlassTex;
extern RwTexture *gpPostShadowTex;
extern RwTexture *gpGoalTex;
//+ rouz edit (Claude)
// C entry point into CShadows::StoreStaticShadow
void Shadows_AddPermanentShadow(uint8 ShadowType, RwTexture *pTexture, CVector *pPosn, float fFrontX, float fFrontY, float fSideX, float fSideY, int16 nIntensity, uint8 nRed, uint8 nGreen, uint8 nBlue, float fZDistance, uint32 nTime, float fScale);
bool Shadows_StoreStaticShadow(uint32 nID, uint8 ShadowType, RwTexture *pTexture, const CVector *pPosn, float fFrontX, float fFrontY, float fSideX, float fSideY, int16 nIntensity, uint8 nRed, uint8 nGreen, uint8 nBlue, float fZDistance, float fScale, float fDrawDistance, bool bTempShadow, float fUpDistance);
void Shadows_RenderIndicatorShadow(uint32 nID, uint8 ShadowType, RwTexture *pTexture, CVector *pPosn, float fFrontX, float fFrontY, float fSideX, float fSideY, int16 nIntensity); // rouz edit (Claude)
//- rouz edit (Claude)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)

//+ rouz edit (Claude)
// C entry points into CShadows' ped object shadows
void Shadows_StoreShadowForVehicle(void *pCar, int type); // rouz edit (Claude)
void Shadows_StoreShadowToBeRenderedTex(uint8 ShadowType, RwTexture *pTexture, CVector *pPosn, float fFrontX, float fFrontY, float fSideX, float fSideY, int16 nIntensity, uint8 nRed, uint8 nGreen, uint8 nBlue, float fZDistance, bool bDrawOnWater, float fScale, void *pShadow, bool bDrawOnBuildings);
void Shadows_StoreShadowForPole(CEntity *pPole, float fOffsetX, float fOffsetY, float fOffsetZ, float fPoleHeight, float fPoleWidth, uint32 nID);
void Shadows_StoreShadowForPedObject(CEntity *pPedObject, float fDisplacementX, float fDisplacementY, float fFrontX, float fFrontY, float fSideX, float fSideY);
void Shadows_StoreShadowForCutscenePedObject(CEntity *pObject, float fDisplacementX, float fDisplacementY, float fFrontX, float fFrontY, float fSideX, float fSideY);
//- rouz edit (Claude)

//+ rouz edit (Claude)
// C++ forwarders into the C shadow implementation
//- rouz edit (Claude)
