//+ rouz edit (Claude)
// Breaking windows and the falling glass panes, in C
#include "common.h"
#include "ColSphere_native.h"

#include "Glass.h"
#include "GlassLogic.h"
#include "Timer.h"
#include "Object.h"
#include "ObjectLayout.h"
#include "Vehicle.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "Physical.h"
#include "Pools.h"
#include "General.h"
#include "AudioScriptObject.h"
#include "World.h"
#include "WorldLogic.h"
#include "Timecycle.h"
#include "Particle.h"
#include "Camera.h"
#include "RenderBuffer.h"
#include "Shadows.h"
#include "ModelIndices.h"
#include "ModelRegistry.h"
#include "BaseModelInfo.h"
#include "main.h"
#include "soundlist.h"
#include "SurfaceTable.h"
#include "Collision.h"
#include "CollisionTriangle.h"
#if defined(LIBRW) && defined(EXTENDED_PIPELINES)
#include "custompipes.h"
#endif

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define OBJ(e) (&((CObjectStruct*)ENTCHK(e, ENTCHK_OBJ))->object) // rouz edit (Claude)

// A matrix row or the position as a vector
#define ROW(m, r) (*(CVector*)&(m)->r##x)

uint32 Glass_NumGlassEntities;
CEntity *Glass_apEntitiesToBeRendered[NUM_GLASSENTITIES];
CFallingGlassPane Glass_aGlassPanes[NUM_GLASSPANES];

static CVector
V3(float x, float y, float z)
{
	CVector v = { x, y, z };
	return v;
}

static CVector
VSub(CVector a, CVector b)
{
	return V3(a.x - b.x, a.y - b.y, a.z - b.z);
}

static float
VMag(CVector v)
{
	return Sqrt(v.x*v.x + v.y*v.y + v.z*v.z);
}

static float
VDot(CVector a, CVector b)
{
	return a.x*b.x + a.y*b.y + a.z*b.z;
}

static CVector
VScale(float s, CVector v)
{
	return V3(s*v.x, s*v.y, s*v.z);
}

static CVector
VAdd(CVector a, CVector b)
{
	return V3(a.x + b.x, a.y + b.y, a.z + b.z);
}

// A matrix times a point
static CVector
MatPoint(const CMatrix *m, CVector v)
{
	return VectorMath_MatrixTimesVector(m->f, v);
}

// A vertex of a collision model as a vector
static CVector
ColVertex(const CColModel *col, int32 i)
{
	const CollisionVector3 c = CompressedVector_Get(&col->vertices[i]);
	return V3(c.x, c.y, c.z);
}

// The collision model of an entity's model, as CEntity::GetColModel
static CColModel *
GetColModel(void *e)
{
	return (CColModel*)((CBaseModelInfoData*)ModelRegistry_Get(ENT(e)->m_modelIndex))->m_colModel;
}

static void
PlayGlassSound(uint8 id, CVector pos)
{
	PlayOneShotScriptObject(id, pos.x, pos.y, pos.z);
}

// The camera rendering the environment map, when it is being rendered
static RwMatrix *
EnvMapCameraMatrix(void)
{
#if defined(LIBRW) && defined(EXTENDED_PIPELINES)
	if(CustomPipes_IsRenderingEnvMap() && CustomPipes_GetEnvMapCam() != nil){
		RwCamera *effectCamera = CustomPipes_GetEnvMapCam();
		RwFrame *effectFrame = RwCameraGetFrame(effectCamera);
		if(effectFrame && RwFrameGetMatrix(effectFrame))
			return RwFrameGetMatrix(effectFrame);
	}
#endif
	return nil;
}

static CVector
GetGlassRenderCameraPosition(void)
{
	// Use the environment camera position while drawing its reflection scene
	RwMatrix *m = EnvMapCameraMatrix();
	if(m)
		return V3(m->pos.x, m->pos.y, m->pos.z);
	return *Camera_GetPositionPtr();
}

static CVector
GetGlassRenderCameraForward(void)
{
	// Use the environment camera forward axis while drawing its reflection scene
	RwMatrix *m = EnvMapCameraMatrix();
	if(m){
		CVector forward = V3(m->at.x, m->at.y, m->at.z);
		VectorMath_Normalise(&forward);
		return forward;
	}
	CVector forward;
	Camera_GetForward(&forward);
	return forward;
}

typedef struct GlassCoors2D { float x, y; } GlassCoors2D;

GlassCoors2D CentersWithTriangle[NUM_GLASSTRIANGLES];
const GlassCoors2D CoorsWithTriangle[NUM_GLASSTRIANGLES][3] =
{
	{ { 0.0f, 0.0f }, { 0.0f, 1.0f }, { 0.4f, 0.5f } },
	{ { 0.0f, 1.0f }, { 1.0f, 1.0f }, { 0.4f, 0.5f } },
	{ { 0.0f, 0.0f }, { 0.4f, 0.5f }, { 0.7f, 0.0f } },
	{ { 0.7f, 0.0f }, { 0.4f, 0.5f }, { 1.0f, 1.0f } },
	{ { 0.7f, 0.0f }, { 1.0f, 1.0f }, { 1.0f, 0.0f } }
};

#define TEMPBUFFERVERTHILIGHTOFFSET     0
#define TEMPBUFFERINDEXHILIGHTOFFSET    0
#define TEMPBUFFERVERTHILIGHTSIZE       256
#define TEMPBUFFERINDEXHILIGHTSIZE      512

#define TEMPBUFFERVERTSHATTEREDOFFSET   TEMPBUFFERVERTHILIGHTSIZE
#define TEMPBUFFERINDEXSHATTEREDOFFSET  TEMPBUFFERINDEXHILIGHTSIZE
#define TEMPBUFFERVERTSHATTEREDSIZE     384
#define TEMPBUFFERINDEXSHATTEREDSIZE    768

#define TEMPBUFFERVERTREFLECTIONOFFSET  TEMPBUFFERVERTSHATTEREDSIZE
#define TEMPBUFFERINDEXREFLECTIONOFFSET TEMPBUFFERINDEXSHATTEREDSIZE
#define TEMPBUFFERVERTREFLECTIONSIZE    512
#define TEMPBUFFERINDEXREFLECTIONSIZE   1024

int32 TempBufferIndicesStoredHiLight     = 0;
int32 TempBufferVerticesStoredHiLight    = 0;
int32 TempBufferIndicesStoredShattered   = 0;
int32 TempBufferVerticesStoredShattered  = 0;
int32 TempBufferIndicesStoredReflection  = 0;
int32 TempBufferVerticesStoredReflection = 0;

// Sets the colour, texture coordinates and position of one vertex of the temporary buffer
static void
SetVertex(int32 index, uint8 color, float u, float v, CVector pos)
{
	RwIm3DVertexSetRGBA (&TempBufferRenderVertices[index], color, color, color, color);
	RwIm3DVertexSetU    (&TempBufferRenderVertices[index], u);
	RwIm3DVertexSetV    (&TempBufferRenderVertices[index], v);
	RwIm3DVertexSetPos  (&TempBufferRenderVertices[index], pos.x, pos.y, pos.z);
}

// Stores the indices of both sides of the two triangles of a window quad
static void
StoreQuadIndices(int32 indexStart, const CColModel *col, int32 base)
{
	TempBufferRenderIndexList[indexStart + 0]  = col->triangles[0].a + base;
	TempBufferRenderIndexList[indexStart + 1]  = col->triangles[0].b + base;
	TempBufferRenderIndexList[indexStart + 2]  = col->triangles[0].c + base;
	TempBufferRenderIndexList[indexStart + 3]  = col->triangles[1].a + base;
	TempBufferRenderIndexList[indexStart + 4]  = col->triangles[1].b + base;
	TempBufferRenderIndexList[indexStart + 5]  = col->triangles[1].c + base;
	TempBufferRenderIndexList[indexStart + 6]  = col->triangles[0].a + base;
	TempBufferRenderIndexList[indexStart + 7]  = col->triangles[0].c + base;
	TempBufferRenderIndexList[indexStart + 8]  = col->triangles[0].b + base;
	TempBufferRenderIndexList[indexStart + 9]  = col->triangles[1].a + base;
	TempBufferRenderIndexList[indexStart + 10] = col->triangles[1].c + base;
	TempBufferRenderIndexList[indexStart + 11] = col->triangles[1].b + base;
}

// Stores the indices of both sides of one pane triangle
static void
StoreTriIndices(int32 indexStart, int32 base)
{
	TempBufferRenderIndexList[indexStart + 0] = base + 0;
	TempBufferRenderIndexList[indexStart + 1] = base + 1;
	TempBufferRenderIndexList[indexStart + 2] = base + 2;
	TempBufferRenderIndexList[indexStart + 3] = base + 0;
	TempBufferRenderIndexList[indexStart + 4] = base + 2;
	TempBufferRenderIndexList[indexStart + 5] = base + 1;
}

static void
FallingGlassPane_Update(CFallingGlassPane *self)
{
	CMatrix *m = &self->matrix;
	if ( (*Timer_GetTimeInMilliseconds()) >= self->m_nTimer )
	{
		// Delegate to the C implementation
		Glass_StepFallingPane(self->m_bCarGlass, (*Timer_GetTimeStep()), &ROW(m, p), &self->m_vecMoveSpeed, &ROW(m, r), &ROW(m, f), &ROW(m, u), self->m_vecTurn);

		if ( m->pz < self->m_fGroundZ )
		{
			CVector pos;
			CVector dir;

			self->m_bActive = false;

			pos = V3(m->px, m->py, self->m_fGroundZ);

			PlayGlassSound(SCRIPT_SOUND_GLASS_LIGHT_BREAK, pos);

			CRGBA color = RGBA_Make(255, 255, 255, 255);

			if ( !self->m_bCarGlass )
			{
				static int32 nFrameGen = 0;

				for ( int32 i = 0; i < 4; i++ )
				{
					dir.x = General_GetRandomNumberInRangeFloat(-0.35f, 0.35f);
					dir.y = General_GetRandomNumberInRangeFloat(-0.35f, 0.35f);
					dir.z = General_GetRandomNumberInRangeFloat(0.05f, 0.20f);

					// MSVC evaluated the arguments of the original call from right to left
					int32 rotationSpeed = General_GetRandomNumberInRangeInt(-40, 40);
					float size = General_GetRandomNumberInRangeFloat(0.02f, 0.2f);
					Particle_AddParticleColour(PARTICLE_CAR_DEBRIS, &pos, &dir, nil, size, &color, rotationSpeed, 0, ++nFrameGen & 3, 500);
				}
			}
		}
	}
}

static void
FallingGlassPane_Render(CFallingGlassPane *self)
{
	const CMatrix *m = &self->matrix;
	// Compute glass fade from the camera currently rendering this pane
	float distToCamera = VMag(VSub(GetGlassRenderCameraPosition(), ROW(m, p)));

	CVector fwdNorm = ROW(m, f);
	VectorMath_Normalise(&fwdNorm);
	uint8 alpha = Glass_CalcAlphaWithNormal(&fwdNorm);

	// Delegate to the C implementation
	uint8 color = Glass_HiLightColor(alpha, (*Timer_GetTimeInMilliseconds()), self->m_nTimer, self->m_bCarGlass);

	if ( TempBufferIndicesStoredHiLight >= TEMPBUFFERINDEXHILIGHTSIZE-7 || TempBufferVerticesStoredHiLight >= TEMPBUFFERVERTHILIGHTSIZE-4 )
		Glass_RenderHiLightPolys();

	// HiLight Polys

	ASSERT(self->m_nTriIndex < NUM_GLASSTRIANGLES);

	const GlassCoors2D *coors = CoorsWithTriangle[self->m_nTriIndex];
	const GlassCoors2D centre = CentersWithTriangle[self->m_nTriIndex];
	CVector v0 = MatPoint(m, V3(coors[0].x - centre.x, 0.0f, coors[0].y - centre.y));
	CVector v1 = MatPoint(m, V3(coors[1].x - centre.x, 0.0f, coors[1].y - centre.y));
	CVector v2 = MatPoint(m, V3(coors[2].x - centre.x, 0.0f, coors[2].y - centre.y));

	SetVertex(TempBufferVerticesStoredHiLight + 0, color, 0.5f, 0.5f, v0);
	SetVertex(TempBufferVerticesStoredHiLight + 1, color, 0.5f, 0.6f, v1);
	SetVertex(TempBufferVerticesStoredHiLight + 2, color, 0.6f, 0.6f, v2);

	StoreTriIndices(TempBufferIndicesStoredHiLight, TempBufferVerticesStoredHiLight);

	TempBufferVerticesStoredHiLight += 3;
	TempBufferIndicesStoredHiLight  += 6;

	if ( self->m_bShattered )
	{
		if ( TempBufferIndicesStoredShattered >= TEMPBUFFERINDEXSHATTEREDSIZE-7 || TempBufferVerticesStoredShattered >= TEMPBUFFERVERTSHATTEREDSIZE-4 )
			Glass_RenderShatteredPolys();

		// Delegate to the C implementation
		uint8 shatteredColor = Glass_ShatteredColor(distToCamera);
		float step = self->m_fStep;

		SetVertex(TempBufferVerticesStoredShattered + 0, shatteredColor, 4.0f * coors[0].x * step, 4.0f * coors[0].y * step, v0);
		SetVertex(TempBufferVerticesStoredShattered + 1, shatteredColor, 4.0f * coors[1].x * step, 4.0f * coors[1].y * step, v1);
		SetVertex(TempBufferVerticesStoredShattered + 2, shatteredColor, 4.0f * coors[2].x * step, 4.0f * coors[2].y * step, v2);

		StoreTriIndices(TempBufferIndicesStoredShattered, TempBufferVerticesStoredShattered - TEMPBUFFERVERTSHATTEREDOFFSET);

		TempBufferIndicesStoredShattered  += 6;
		TempBufferVerticesStoredShattered += 3;
	}
}

void
Glass_Init(void)
{
	for ( int32 i = 0; i < NUM_GLASSPANES; i++ )
		Glass_aGlassPanes[i].m_bActive = false;

	for ( int32 i = 0; i < NUM_GLASSTRIANGLES; i++  )
	{
		CentersWithTriangle[i].x = (CoorsWithTriangle[i][0].x + CoorsWithTriangle[i][1].x + CoorsWithTriangle[i][2].x) / 3;
		CentersWithTriangle[i].y = (CoorsWithTriangle[i][0].y + CoorsWithTriangle[i][1].y + CoorsWithTriangle[i][2].y) / 3;
	}
}

void
Glass_Update(void)
{
	for ( int32 i = 0; i < NUM_GLASSPANES; i++ )
	{
		if ( Glass_aGlassPanes[i].m_bActive )
			FallingGlassPane_Update(&Glass_aGlassPanes[i]);
	}
}

void
Glass_Render(void)
{
	TempBufferVerticesStoredHiLight    = 0;
	TempBufferIndicesStoredHiLight     = 0;

	TempBufferVerticesStoredShattered  = TEMPBUFFERVERTSHATTEREDOFFSET;
	TempBufferIndicesStoredShattered   = TEMPBUFFERINDEXSHATTEREDOFFSET;

	TempBufferVerticesStoredReflection = TEMPBUFFERVERTREFLECTIONOFFSET;
	TempBufferIndicesStoredReflection  = TEMPBUFFERINDEXREFLECTIONOFFSET;

	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,      (void *)FALSE);
	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,     (void *)rwFILTERLINEAR);
	RwRenderStateSet(rwRENDERSTATEFOGENABLE,         (void *)TRUE);
	RwRenderStateSet(rwRENDERSTATEFOGCOLOR,          (void *)(uintptr_t)RWRGBALONG(TimeCycle_GetFogRed(), TimeCycle_GetFogGreen(), TimeCycle_GetFogBlue(), 255));
	RwRenderStateSet(rwRENDERSTATESRCBLEND,          (void *)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND,         (void *)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);

	PUSH_RENDERGROUP("CGlass::Render");

	for ( int32 i = 0; i < NUM_GLASSPANES; i++ )
	{
		if ( Glass_aGlassPanes[i].m_bActive )
			FallingGlassPane_Render(&Glass_aGlassPanes[i]);
	}

	for ( uint32 i = 0; i < Glass_NumGlassEntities; i++ )
		Glass_RenderEntityInGlass(Glass_apEntitiesToBeRendered[i]);

	POP_RENDERGROUP();

	Glass_NumGlassEntities = 0;

	Glass_RenderHiLightPolys();
	Glass_RenderShatteredPolys();
	Glass_RenderReflectionPolys();

	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)TRUE);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE,  (void *)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND,     (void *)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND,    (void *)rwBLENDINVSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEFOGENABLE,    (void *)FALSE);
}

CFallingGlassPane *
Glass_FindFreePane(void)
{
	for ( int32 i = 0; i < NUM_GLASSPANES; i++ )
	{
		if ( !Glass_aGlassPanes[i].m_bActive )
			return &Glass_aGlassPanes[i];
	}

	return nil;
}

void
Glass_GeneratePanesForWindow(uint32 type, CVector pos, CVector up, CVector right, CVector speed, CVector center,
								float moveSpeed, bool cracked, bool explosion, int32 stepmul, bool carGlass)
{
	float upLen    = VMag(up);
	float rightLen = VMag(right);

	// Delegate to the C implementation
	uint32 ysteps, xsteps;
	Glass_ComputeSteps(upLen, rightLen, stepmul, explosion, &ysteps, &xsteps);

	float upScl    = upLen    / (float)ysteps;
	float rightScl = rightLen / (float)xsteps;

	bool bZFound;
	float groundZ = World_FindGroundZFor3DCoord(pos.x, pos.y, pos.z, &bZFound);
	if ( !bZFound ) groundZ = pos.z - 2.0f;

	for ( uint32 y = 0; y < ysteps; y++  )
	{
		for ( uint32 x = 0; x < xsteps; x++ )
		{
			float stepy = (float)y * upLen    / (float)ysteps;
			float stepx = (float)x * rightLen / (float)xsteps;

			for ( int32 i = 0; i < NUM_GLASSTRIANGLES; i++ )
			{
				CFallingGlassPane *pane = Glass_FindFreePane();
				if ( pane )
				{
					CMatrix *pm = &pane->matrix;
					pane->m_nTriIndex = i;

					// Delegate to the C implementation
					Glass_InitPane(right, up, rightLen, upLen, rightScl, upScl, stepx, stepy, CentersWithTriangle[i].x, CentersWithTriangle[i].y,
						pos, speed, center, moveSpeed,
						&ROW(pm, r), &ROW(pm, u), &ROW(pm, f), &ROW(pm, p),
						&pane->m_vecMoveSpeed, &pane->m_vecTurn);

					switch ( type )
					{
						case 0:
						case 2:
							pane->m_nTimer = (*Timer_GetTimeInMilliseconds());
							break;
						case 1:
						{
							float dist = VMag(VSub(ROW(pm, p), center));
							pane->m_nTimer = (uint32)(dist*100 + (*Timer_GetTimeInMilliseconds()));
							break;
						}
					}

					pane->m_fGroundZ = groundZ;
					pane->m_bShattered = cracked;
					pane->m_fStep = upLen / (float)ysteps;
					pane->m_bCarGlass = carGlass;
					pane->m_bActive = true;
				}
			}
		}
	}
}

void
Glass_AskForObjectToBeRenderedInGlass(CEntity *entity)
{
#ifdef FIX_BUGS
	if ( Glass_NumGlassEntities < NUM_GLASSENTITIES )
#else
	if ( Glass_NumGlassEntities < NUM_GLASSENTITIES-1 )
#endif
	{
		Glass_apEntitiesToBeRendered[Glass_NumGlassEntities++] = entity;
	}
}

void
Glass_RenderEntityInGlass(CEntity *entity)
{
	ASSERT(entity!=nil);
	CObjectState *os = OBJ(entity);

	if ( os->bGlassBroken )
		return;

	// Compute glass reflection distance from the active render camera
	float distToCamera = VMag(VSub(GetGlassRenderCameraPosition(), ROW(MAT(entity), p)));

	if ( distToCamera > 40.0f )
		return;

	CVector fwdNorm = ROW(MAT(entity), f);
	VectorMath_Normalise(&fwdNorm);
	uint8 alpha = Glass_CalcAlphaWithNormal(&fwdNorm);
	(void)alpha;

	CColModel *col = GetColModel(entity);
	ASSERT(col!=nil);
	if ( col->numTriangles >= 2 )
	{
		CVector a = MatPoint(MAT(entity), ColVertex(col, 0));
		CVector b = MatPoint(MAT(entity), ColVertex(col, 1));
		CVector c = MatPoint(MAT(entity), ColVertex(col, 2));
		CVector d = MatPoint(MAT(entity), ColVertex(col, 3));

		if ( os->bGlassCracked )
		{
			uint8 color = 255;
			if ( distToCamera > 30.0f )
				color = (int32)((1.0f - (distToCamera - 30.0f) * 4.0f / 40.0f) * 255);

			if ( TempBufferIndicesStoredShattered >= TEMPBUFFERINDEXSHATTEREDSIZE-13 || TempBufferVerticesStoredShattered >= TEMPBUFFERVERTSHATTEREDSIZE-5 )
				Glass_RenderShatteredPolys();

			SetVertex(TempBufferVerticesStoredShattered + 0, color, 0.0f, 0.0f, a);
			SetVertex(TempBufferVerticesStoredShattered + 1, color, 16.0f, 0.0f, b);
			SetVertex(TempBufferVerticesStoredShattered + 2, color, 0.0f, 16.0f, c);
			SetVertex(TempBufferVerticesStoredShattered + 3, color, 16.0f, 16.0f, d);

			StoreQuadIndices(TempBufferIndicesStoredShattered, col, TempBufferVerticesStoredShattered - TEMPBUFFERVERTSHATTEREDOFFSET);

			TempBufferIndicesStoredShattered  += 12;
			TempBufferVerticesStoredShattered += 4;
		}

		if ( TempBufferIndicesStoredReflection >= TEMPBUFFERINDEXREFLECTIONSIZE-13 || TempBufferVerticesStoredReflection >= TEMPBUFFERVERTREFLECTIONSIZE-5 )
			Glass_RenderReflectionPolys();

		uint8 color = 100;
		if ( distToCamera > 30.0f )
			color = (int32)((1.0f - (distToCamera - 30.0f) * 4.0f / 40.0f) * 100);

		// Align the glass reflection texture with the camera currently rendering the pane
		CVector cameraForward = GetGlassRenderCameraForward();
		float FwdAngle = General_GetATanOfXY(cameraForward.x, cameraForward.y);
		float v = 2.0f * cameraForward.z * 0.2f;
		float u = (float)(ENT(entity)->m_randomSeed & 15) * 0.02f + (FwdAngle / TWOPI);

		SetVertex(TempBufferVerticesStoredReflection + 0, color, u, v, a);
		SetVertex(TempBufferVerticesStoredReflection + 1, color, u+0.2f, v, b);
		SetVertex(TempBufferVerticesStoredReflection + 2, color, u, v+0.2f, c);
		SetVertex(TempBufferVerticesStoredReflection + 3, color, u+0.2f, v+0.2f, d);

		StoreQuadIndices(TempBufferIndicesStoredReflection, col, TempBufferVerticesStoredReflection - TEMPBUFFERVERTREFLECTIONOFFSET);

		TempBufferIndicesStoredReflection  += 12;
		TempBufferVerticesStoredReflection += 4;
	}
}

int32
Glass_CalcAlphaWithNormal(CVector *normal)
{
	ASSERT(normal!=nil);
	// Calculate pane brightness against the camera currently rendering the glass
	CVector cameraForward = GetGlassRenderCameraForward();
	// Delegate to the C implementation
	return GlassLogic_CalcAlphaWithNormal(*normal, cameraForward);
}

void
Glass_RenderHiLightPolys(void)
{
	if ( TempBufferVerticesStoredHiLight != TEMPBUFFERVERTHILIGHTOFFSET )
	{
		RwRenderStateSet(rwRENDERSTATESRCBLEND,      (void *)rwBLENDONE);
		RwRenderStateSet(rwRENDERSTATEDESTBLEND,     (void *)rwBLENDONE);
		RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void *)RwTextureGetRaster(gpShadowExplosionTex));

		LittleTest();

		if ( RwIm3DTransform(TempBufferRenderVertices, TempBufferVerticesStoredHiLight, nil, rwIM3D_VERTEXUV) )
		{
			RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, TempBufferRenderIndexList, TempBufferIndicesStoredHiLight);
			RwIm3DEnd();
		}

		TempBufferVerticesStoredHiLight = TEMPBUFFERVERTHILIGHTOFFSET;
		TempBufferIndicesStoredHiLight  = TEMPBUFFERINDEXHILIGHTOFFSET;
	}
}

void
Glass_RenderShatteredPolys(void)
{
	if ( TempBufferVerticesStoredShattered != TEMPBUFFERVERTSHATTEREDOFFSET )
	{
		RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void *)RwTextureGetRaster(gpCrackedGlassTex));
		RwRenderStateSet(rwRENDERSTATESRCBLEND,      (void *)rwBLENDSRCALPHA);
		RwRenderStateSet(rwRENDERSTATEDESTBLEND,     (void *)rwBLENDINVSRCALPHA);

		LittleTest();

		if ( RwIm3DTransform(&TempBufferRenderVertices[TEMPBUFFERVERTSHATTEREDOFFSET], TempBufferVerticesStoredShattered - TEMPBUFFERVERTSHATTEREDOFFSET, nil, rwIM3D_VERTEXUV) )
		{
			RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, &TempBufferRenderIndexList[TEMPBUFFERINDEXSHATTEREDOFFSET], TempBufferIndicesStoredShattered - TEMPBUFFERINDEXSHATTEREDOFFSET);
			RwIm3DEnd();
		}

		TempBufferIndicesStoredShattered  = TEMPBUFFERINDEXSHATTEREDOFFSET;
		TempBufferVerticesStoredShattered = TEMPBUFFERVERTSHATTEREDOFFSET;
	}
}

void
Glass_RenderReflectionPolys(void)
{
	if ( TempBufferVerticesStoredReflection != TEMPBUFFERVERTREFLECTIONOFFSET )
	{
		RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void *)RwTextureGetRaster(gpShadowHeadLightsTex));
		RwRenderStateSet(rwRENDERSTATESRCBLEND,      (void *)rwBLENDSRCALPHA);
		RwRenderStateSet(rwRENDERSTATEDESTBLEND,     (void *)rwBLENDINVSRCALPHA);

		LittleTest();

		if ( RwIm3DTransform(&TempBufferRenderVertices[TEMPBUFFERVERTREFLECTIONOFFSET], TempBufferVerticesStoredReflection - TEMPBUFFERVERTREFLECTIONOFFSET, nil, rwIM3D_VERTEXUV) )
		{
			RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, &TempBufferRenderIndexList[TEMPBUFFERINDEXREFLECTIONOFFSET], TempBufferIndicesStoredReflection - TEMPBUFFERINDEXREFLECTIONOFFSET);
			RwIm3DEnd();
		}

		TempBufferIndicesStoredReflection  = TEMPBUFFERINDEXREFLECTIONOFFSET;
		TempBufferVerticesStoredReflection = TEMPBUFFERVERTREFLECTIONOFFSET;
	}
}

// Breaks a cracked window of a collision model with two triangles into falling panes
static void
BreakWindowIntoPanes(CEntity *object, const CColModel *col, float minx, float miny, float minz, float maxx, float maxy, float maxz,
	uint32 type, CVector speed, CVector point, bool explosion)
{
	CVector pa = MatPoint(MAT(object), V3(minx, miny, minz));
	CVector pb = MatPoint(MAT(object), V3(maxx, maxy, minz));

	Glass_GeneratePanesForWindow(type,
		pa,
		V3(0.0f, 0.0f, maxz-minz),
		VSub(pb, pa),
		speed, point, 0.1f, !!OBJ(object)->bGlassCracked, explosion, 1, false);
}

void
Glass_WindowRespondsToCollision(CEntity *entity, float amount, CVector speed, CVector point, bool explosion)
{
	ASSERT(entity!=nil);

	CObjectState *os = OBJ(entity);

	if ( os->bGlassBroken )
		return;

	os->bGlassCracked = true;

	CColModel *col = GetColModel(entity);
	ASSERT(col!=nil);

	if ( col->numTriangles == 2 )
	{
		// Delegate to the C implementation
		VectorMath3 boundsMin, boundsMax;
		Glass_WindowBounds(ColVertex(col, 0), ColVertex(col, 1), ColVertex(col, 2), ColVertex(col, 3), &boundsMin, &boundsMax);

		if ( amount > 300.0f )
		{
			PlayGlassSound(SCRIPT_SOUND_GLASS_BREAK_L, ROW(MAT(entity), p));
			BreakWindowIntoPanes(entity, col, boundsMin.x, boundsMin.y, boundsMin.z, boundsMax.x, boundsMax.y, boundsMax.z, 0, speed, point, explosion);
		}
		else
		{
			PlayGlassSound(SCRIPT_SOUND_GLASS_BREAK_S, ROW(MAT(entity), p));
			BreakWindowIntoPanes(entity, col, boundsMin.x, boundsMin.y, boundsMin.z, boundsMax.x, boundsMax.y, boundsMax.z, 1, speed, point, explosion);
		}
	}

	os->bGlassBroken = true;
	ENT(entity)->bIsVisible = false;
	ENT(entity)->bUsesCollision = false;
}

void
Glass_WindowRespondsToSoftCollision(CEntity *entity, float amount)
{
	ASSERT(entity!=nil);

	if ( ENT(entity)->bUsesCollision && amount > 50.0f && !OBJ(entity)->bGlassCracked )
	{
		PlayGlassSound(SCRIPT_SOUND_GLASS_CRACK, ROW(MAT(entity), p));
		OBJ(entity)->bGlassCracked = true;
	}
}

void
Glass_WasGlassHitByBullet(CEntity *entity, CVector point)
{
	ASSERT(entity!=nil);

	if ( IsGlass(ENT(entity)->m_modelIndex) )
	{
		if ( ENT(entity)->bUsesCollision )
		{
			if ( !OBJ(entity)->bGlassCracked )
			{
				PlayGlassSound(SCRIPT_SOUND_GLASS_CRACK, ROW(MAT(entity), p));
				OBJ(entity)->bGlassCracked = true;
			}
			else
			{
				if ( (General_GetRandomNumber() & 3) == 2 )
					Glass_WindowRespondsToCollision(entity, 0.0f, V3(0.0f, 0.0f, 0.0f), point, false);
			}
		}
	}
}

void
Glass_WindowRespondsToExplosion(CEntity *entity, CVector point)
{
	ASSERT(entity!=nil);

	if ( ENT(entity)->bUsesCollision )
	{
		CVector distToGlass = VSub(ROW(MAT(entity), p), point);

		float fDistToGlass = VMag(distToGlass);

		if ( fDistToGlass < 10.0f )
		{
			// Normalise to the length of the push in the C implementation
			distToGlass = Glass_ExplosionPush(distToGlass, fDistToGlass);
			Glass_WindowRespondsToCollision(entity, 10000.0f, distToGlass, ROW(MAT(entity), p), true);
		}
		else
		{
			if ( fDistToGlass < 30.0f )
				OBJ(entity)->bGlassCracked = true;
		}
	}
}

void
Glass_CarWindscreenShatters(CVehicle *vehicle, bool unk)
{
	ASSERT(vehicle!=nil);

	CColModel *col = GetColModel(vehicle);
	ASSERT(col!=nil);

	if ( col->numTriangles < 2 )
		return;

	CColTriangle *tria = nil;
	int32 triIndex = -1;
	CColTriangle *trib = nil;

	for ( int32 i = 0; i < col->numTriangles; i++ )
	{
		CColTriangle *tri = &col->triangles[i];
		if ( tri->surface == SURFACE_GLASS )
		{
			if ( tria )
			{
				trib = tri;
				break;
			}

			triIndex = i;
			tria = tri;
		}
	}

	if ( trib == nil )
		return;

	Collision_CalculateTrianglePlanes(col);

	CColTrianglePlane *triPlanes = col->trianglePlanes;

	if ( triPlanes == nil )
		return;

	const CMatrix *vm = MAT(vehicle);
	CVector planeNormal;
	ColTrianglePlane_GetNormal(&triPlanes[triIndex],&planeNormal.x,&planeNormal.y,&planeNormal.z);
	planeNormal = VectorMath_MatrixTimesVector3x3(vm->f, planeNormal);

	CVector vec1 = VectorMath_Cross(ROW(vm, r), planeNormal);
	VectorMath_Normalise(&vec1);

	CVector vec2 = VectorMath_Cross(planeNormal, ROW(vm, u));
	VectorMath_Normalise(&vec2);

	CVector v[6];
	float proj1[6];
	float proj2[6];

	v[0] = ColVertex(col, tria->a);
	v[1] = ColVertex(col, tria->b);
	v[2] = ColVertex(col, tria->c);

	v[3] = ColVertex(col, trib->a);
	v[4] = ColVertex(col, trib->b);
	v[5] = ColVertex(col, trib->c);

	for ( int32 i = 0; i < 6; i++ )
		v[i] = MatPoint(vm, v[i]);

	for ( int32 i = 0; i < 6; i++ )
	{
		proj1[i] = VDot(v[i], vec1);
		proj2[i] = VDot(v[i], vec2);
	}

	int32 originIndex = 0;
	float max1 = proj1[0];
	float max2 = proj2[0];
	float origin  = proj1[0] + proj2[0];

	for ( int32 i = 1; i < 6; i++ )
	{
		float o = proj1[i] + proj2[i];
		if ( o < origin )
		{
			origin = o;
			originIndex = i;
		}

		if ( proj1[i] > max1 )
			max1 = proj1[i];
		if ( proj2[i] > max2 )
			max2 = proj2[i];
	}

	float bound1 = max1 - proj1[originIndex];
	float bound2  = max2 - proj2[originIndex];

	PlayGlassSound(SCRIPT_SOUND_GLASS_BREAK_L, ROW(vm, p));

	CVector center = VAdd(VAdd(v[originIndex], VScale(0.5f*bound1, vec1)), VScale(0.5f*bound2, vec2));
	CVector speed = *(CVector*)&PHYS(vehicle)->m_vecMoveSpeed;
	CVector right = VScale(bound2, vec2);
	CVector up    = VScale(bound1, vec1);
	CVector pos   = v[originIndex];

	Glass_GeneratePanesForWindow(2, pos, up, right, speed, center, 0.1f, false, false, 2, true);
}

static void
Glass_FindWindowSectorList(CPtrList *list, float *dist, CEntity **entity, float x, float y, float z)
{
	ASSERT(dist!=nil);
	ASSERT(entity!=nil);

	CPtrNode *node = list->first;

	while ( node != nil )
	{
		CEntity *ent = (CEntity *)node->item;
		uint16 scanCode = ENT(ent)->m_scanCode;
		node = node->next;

		ASSERT(ent!=nil);

		if ( IsGlass(ENT(ent)->m_modelIndex) )
		{
			if ( scanCode != World_GetCurrentScanCode() )
			{
				ENT(ent)->m_scanCode = World_GetCurrentScanCode();

				float dst = VMag(VSub(V3(x,y,z), ROW(MAT(ent), p)));

				if ( dst < *dist )
				{
					*dist = dst;
					*entity = ent;
				}
			}
		}
	}
}

bool
Glass_HasGlassBeenShatteredAtCoors(float x, float y, float z)
{
	CEntity *entity = nil;
	float dist = 20.0f;

	// Delegate the range of sectors to the C implementation
	int nStartX, nStartY, nEndX, nEndY;
	World_ClampSectorRange(World_GetSectorIndexX(x - 30.0f), World_GetSectorIndexX(x + 30.0f), NUMSECTORS_X, &nStartX, &nEndX);
	World_ClampSectorRange(World_GetSectorIndexY(y - 30.0f), World_GetSectorIndexY(y + 30.0f), NUMSECTORS_Y, &nStartY, &nEndY);

	World_AdvanceCurrentScanCode();

	for ( int32 ys = nStartY; ys <= nEndY; ys++ )
	{
		for ( int32 xs = nStartX; xs <= nEndX; xs++ )
		{
			CSector *sector = World_GetSector(xs, ys);

			ASSERT(sector != nil);

			Glass_FindWindowSectorList(&sector->m_lists[ENTITYLIST_OBJECTS], &dist, &entity, x, y, z);
			Glass_FindWindowSectorList(&sector->m_lists[ENTITYLIST_DUMMIES], &dist, &entity, x, y, z);
		}
	}

	if ( entity )
	{
		if ( ENT(entity)->m_type == ENTITY_TYPE_DUMMY )
			return false;

		return !!OBJ(entity)->bGlassBroken;
	}

	return false;
}

void
Glass_BreakGlassPhysically(CVector pos, float radius)
{
	static uint32 breakTime = 0;

	if ( (*Timer_GetTimeInMilliseconds()) < breakTime + 1000 && (*Timer_GetTimeInMilliseconds()) >= breakTime )
		return;

	CColSphere sphere;
	sphere.piece = 0;
	sphere.bounds.radius = radius;
	sphere.surface = 0;

	// Access raw storage through the C store or pool API
	for ( int32 i = CPool_GetSize(Pools_GetObjectPool()) - 1; i >= 0; i-- )
	{
		// Access raw storage through the C store or pool API
		CEntity *object = ((CEntity*)CPool_GetSlot(Pools_GetObjectPool(), i));
		if (object)
		{
			if ( IsGlass(ENT(object)->m_modelIndex) )
			{
				if ( ENT(object)->bUsesCollision )
				{
					CColModel *col = GetColModel(object);
					ASSERT(col!=nil);

					if ( col->numTriangles < 2 )
						continue;

					bool hit = false;

					const CMatrix *om = MAT(object);
					CVector dist = VSub(pos, ROW(om, p));

					sphere.bounds.center.x = VDot(dist, ROW(om, r));
					sphere.bounds.center.y = VDot(dist, ROW(om, f));
					sphere.bounds.center.z = VDot(dist, ROW(om, u));

					Collision_CalculateTrianglePlanes(col);

					for ( int32 j = 0; j < col->numTriangles; j++ )
					{
						if ( CollisionTriangle_TestSphereTriangle(&sphere,
							col->vertices, &col->triangles[j], &col->trianglePlanes[j]) )
						{
							hit = true;
						}
					}

					if ( hit )
					{
						breakTime = (*Timer_GetTimeInMilliseconds());

						if ( OBJ(object)->bGlassCracked )
						{
							CVector a = ColVertex(col, 0);
							CVector b = ColVertex(col, 1);
							CVector c = ColVertex(col, 2);
							CVector d = ColVertex(col, 3);

							// Delegate the bounds of the quad to the C implementation
							float minx, maxx, miny, maxy, minz, maxz;
							Glass_MinMax4(a.x, b.x, c.x, d.x, &minx, &maxx);
							Glass_MinMax4(a.y, b.y, c.y, d.y, &miny, &maxy);
							Glass_MinMax4(a.z, b.z, c.z, d.z, &minz, &maxz);

							PlayGlassSound(SCRIPT_SOUND_GLASS_BREAK_S, ROW(om, p));

							BreakWindowIntoPanes(object, col, minx, miny, minz, maxx, maxy, maxz, 1, V3(0.0f, 0.0f, 0.0f), pos, false);

							OBJ(object)->bGlassBroken = true;
							ENT(object)->bIsVisible = false;
							ENT(object)->bUsesCollision = false;
						}
						else
						{
							PlayGlassSound(SCRIPT_SOUND_GLASS_CRACK, ROW(om, p));
							OBJ(object)->bGlassCracked = true;
						}
					}
				}
			}
		}
	}
}
//- rouz edit (Claude)
