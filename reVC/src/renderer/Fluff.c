//+ rouz edit (Claude)
// The engine side of the plane trails, plane banners, smoke trails, moving things, scroll bars, escalators and script paths, in C
#include "common.h"
#include "main.h"

#include "RenderBuffer.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "EntityLogic.h"
#include "Physical.h"
#include "Object.h"
#include "ObjectLayout.h"
#include "Fluff.h"
#include "Plane.h"
#include "PlaneNodes.h"
#include "Camera.h"
#include "Coronas.h"
#include "Weather.h"
#include "CutsceneMgr.h"
#include "PlayerInfo.h"
#include "Bones.h"
#include "World.h"
#include "References.h"
#include "Pools.h"
#include "ModelIndices.h"
#include "ModelRegistry.h"
#include "Collision.h"
#include "RpAnimBlend.h"
#include <rphanim.h>
#include "CutsceneState.h"
#include "PedNode.h"
#if defined(LIBRW) && defined(EXTENDED_PIPELINES)
#include "custompipes.h"
#endif
#include <stdlib.h>

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define OBJ(e) (&((CObjectStruct*)ENTCHK(e, ENTCHK_OBJ))->object) // rouz edit (Claude)

// A matrix row or the position as a vector
#define ROW(m, r) (*(CVector*)&(m)->r##x)

static bool
EnvMapRendering(void)
{
#if defined(LIBRW) && defined(EXTENDED_PIPELINES)
	return CustomPipes_IsRenderingEnvMap();
#else
	return false;
#endif
}

static bool
IsEffectSphereVisible(const CVector *center, float radius)
{
	// Let the active auxiliary camera clip effect geometry during environment rendering
	if(EnvMapRendering())
		return true;
	return Camera_IsSphereVisible(center, radius);
}

static bool
SphereVisible(float x, float y, float z, float radius)
{
	CVector c = { x, y, z };
	return Camera_IsSphereVisible(&c, radius);
}

static void
SetRow(CVector *row, float x, float y, float z)
{
	row->x = x; row->y = y; row->z = z;
}

// Initialized at load time to an empty matrix, as the constructor of CMatrix does
static CMatrix EscalatorMatrices[NUM_ESCALATORS];

#include "PlaneTrails_backend.h"
PlaneTrailVector PlaneTrails_BackendVector(const void *position)
{
	const CVector *v=(const CVector *)position;PlaneTrailVector result={v->x,v->y,v->z};return result;
}
void PlaneTrails_BackendWithPosition(PlaneTrailsPositionCallback callback)
{
	// Lend a vector that lives through the callback
	CVector value;PlaneTrailsPosition fields={&value,&value.x,&value.y,&value.z};callback(fields);
}
bool PlaneTrails_BackendRenderingEnvMap(void)
{
	return EnvMapRendering();
}
bool PlaneTrails_BackendSphereVisible(PlaneTrailVector position,float radius)
{
	CVector c={position.x,position.y,position.z};
	return IsEffectSphereVisible(&c,radius);
}
void PlaneTrails_BackendSetRGBA(int32_t index,uint8_t alpha)
{
	RwIm3DVertexSetRGBA(&TempBufferRenderVertices[index],255,255,255,alpha);
}
void PlaneTrails_BackendSetPos(int32_t index,float x,float y,float z)
{
	RwIm3DVertexSetPos(&TempBufferRenderVertices[index],x,y,z);
}
void PlaneTrails_BackendVertexAlpha(void)
{
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,(void *)TRUE);
}
void PlaneTrails_BackendSrcBlend(void)
{
	RwRenderStateSet(rwRENDERSTATESRCBLEND,(void *)rwBLENDSRCALPHA);
}
void PlaneTrails_BackendDestBlend(void)
{
	RwRenderStateSet(rwRENDERSTATEDESTBLEND,(void *)rwBLENDINVSRCALPHA);
}
void PlaneTrails_BackendRasterNull(void)
{
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER,nil);
}
bool PlaneTrails_BackendTransform(int32_t count)
{
	return RwIm3DTransform(TempBufferRenderVertices,count,nil,rwIM3D_VERTEXXYZ|rwIM3D_VERTEXRGBA)!=nil;
}
void PlaneTrails_BackendRenderIndexed(uint16_t *indices,int32_t count)
{
	RwIm3DRenderIndexedPrimitive(rwPRIMTYPELINELIST,indices,count);
}
void PlaneTrails_BackendEnd(void)
{
	RwIm3DEnd();
}
void PlaneTrails_BackendRegisterCorona(uint32_t id,void *position)
{
	Coronas_RegisterCoronaType(id,255,0,0,255,(CVector *)position,5.0f,2000.0f,CORONA_TYPE_NORMAL,CORONA_FLARE_NONE,CORONA_REFLECTION_OFF,CORONA_LOSCHECK_OFF,CORONA_STREAK_OFF,0.0f);
}
void PlaneTrails_BackendUpdateCorona(uint32_t id,void *position)
{
	Coronas_UpdateCoronaCoors(id,(CVector *)position,2000.0f,0.0f);
}
float PlaneTrails_BackendFoggyness(void)
{
	return Weather_Foggyness;
}
float PlaneTrails_BackendCloudCoverage(void)
{
	return Weather_CloudCoverage;
}
float PlaneTrails_BackendRain(void)
{
	return Weather_Rain;
}

#include "PlaneBanners_backend.h"
PlaneBannerVector PlaneBanners_BackendVector(const void *position)
{
	const CVector *v=(const CVector *)position;PlaneBannerVector result={v->x,v->y,v->z};return result;
}
PlaneBannerVector PlaneBanners_BackendCameraPosition(void)
{
	const CVector *v=Camera_GetPositionPtr();PlaneBannerVector result={v->x,v->y,v->z};return result;
}
bool PlaneBanners_BackendEnvMap(void)
{
	return EnvMapRendering();
}
void * PlaneBanners_BackendEnvCamera(void)
{
#if defined(LIBRW) && defined(EXTENDED_PIPELINES)
	return CustomPipes_GetEnvMapCam();
#else
	return NULL;
#endif
}
void * PlaneBanners_BackendCameraFrame(void *camera)
{
	return RwCameraGetFrame((RwCamera *)camera);
}
void * PlaneBanners_BackendFrameMatrix(void *frame)
{
	return RwFrameGetMatrix((RwFrame *)frame);
}
PlaneBannerVector PlaneBanners_BackendMatrixPosition(void *matrix)
{
	const RwV3d *v=&((RwMatrix *)matrix)->pos;PlaneBannerVector result={v->x,v->y,v->z};return result;
}
bool PlaneBanners_BackendSphereVisible(PlaneBannerVector position,float radius)
{
	return SphereVisible(position.x,position.y,position.z,radius);
}
void PlaneBanners_BackendSetRGBA(int32_t index,uint8_t alpha)
{
	RwIm3DVertexSetRGBA(&TempBufferRenderVertices[index],255,255,255,alpha);
}
void PlaneBanners_BackendSetPos(int32_t index,float x,float y,float z)
{
	RwIm3DVertexSetPos(&TempBufferRenderVertices[index],x,y,z);
}
void PlaneBanners_BackendSetU(int32_t index,float u)
{
	RwIm3DVertexSetU(&TempBufferRenderVertices[index],u);
}
void PlaneBanners_BackendSetV(int32_t index,float v)
{
	RwIm3DVertexSetV(&TempBufferRenderVertices[index],v);
}
void PlaneBanners_BackendZWrite(bool enabled)
{
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,(void *)(uintptr_t)enabled);
}
void PlaneBanners_BackendZTest(bool enabled)
{
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE,(void *)(uintptr_t)enabled);
}
void PlaneBanners_BackendFog(bool enabled)
{
	RwRenderStateSet(rwRENDERSTATEFOGENABLE,(void *)(uintptr_t)enabled);
}
void PlaneBanners_BackendVertexAlpha(bool enabled)
{
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,(void *)(uintptr_t)enabled);
}
void PlaneBanners_BackendSrcBlend(void)
{
	RwRenderStateSet(rwRENDERSTATESRCBLEND,(void *)rwBLENDSRCALPHA);
}
void PlaneBanners_BackendDestBlend(void)
{
	RwRenderStateSet(rwRENDERSTATEDESTBLEND,(void *)rwBLENDINVSRCALPHA);
}
bool PlaneBanners_BackendTransform(int32_t count)
{
	return RwIm3DTransform(TempBufferRenderVertices,count,nil,
#ifdef FIX_BUGS
		rwIM3D_VERTEXXYZ|rwIM3D_VERTEXUV|rwIM3D_VERTEXRGBA
#else
		0
#endif
	)!=nil;
}
void PlaneBanners_BackendRenderIndexed(int32_t count)
{
	RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST,TempBufferRenderIndexList,count);
}
void PlaneBanners_BackendEnd(void)
{
	RwIm3DEnd();
}

#include "SmokeTrails_backend.h"
bool SmokeTrails_BackendEnvMap(void)
{
	return EnvMapRendering();
}
bool SmokeTrails_BackendSphereVisible(SmokeTrailVector position,float radius)
{
	return SphereVisible(position.x,position.y,position.z,radius);
}
bool SmokeTrails_BackendFirstPerson(void)
{
	return Camera_Using1stPersonWeaponMode();
}
void * SmokeTrails_BackendPlayerPed(void)
{
	return FindPlayerPed();
}
void * SmokeTrails_BackendPlayerVehicle(void)
{
	return FindPlayerVehicle();
}
bool SmokeTrails_BackendCutscene(void)
{
	return Cutscene_IsRunning(); // rouz edit (ChatGPT)
}
void * SmokeTrails_BackendClump(void *ped)
{
	// The RenderWare object of the ped as a clump, as CEntity::GetClump
	return ENT(ped)->m_rwObject;
}
void * SmokeTrails_BackendHierarchy(void *clump)
{
	return GetAnimHierarchyFromSkinClump(clump);
}
int32_t SmokeTrails_BackendHeadTag(void)
{
	return ConvertPedNode2BoneTag(PED_HEAD);
}
int32_t SmokeTrails_BackendBoneIndex(void *hier,int32_t tag)
{
	return RpHAnimIDGetIndex((RpHAnimHierarchy *)hier,tag);
}
void * SmokeTrails_BackendMatrixAt(void *hier,int32_t index)
{
	return &RpHAnimHierarchyGetMatrixArray((RpHAnimHierarchy *)hier)[index];
}
void SmokeTrails_BackendWithPoints(SmokeTrailPointsCallback callback)
{
	// Lend two points that live through the callback
	RwV3d start,end;SmokeTrailPoints points={{&start,&start.x,&start.y,&start.z},{&end,&end.x,&end.y,&end.z}};callback(points);
}
void SmokeTrails_BackendTransformPoint(void *point,void *matrix)
{
	RwV3dTransformPoints((RwV3d *)point,(RwV3d *)point,1,(RwMatrix *)matrix);
}
float SmokeTrails_BackendWind(void)
{
	return Weather_Wind;
}
void SmokeTrails_BackendSetRGBA(int32_t index,uint8_t r,uint8_t g,uint8_t b,uint8_t a)
{
	RwIm3DVertexSetRGBA(&TempBufferRenderVertices[index],r,g,b,a);
}
void SmokeTrails_BackendSetPos(int32_t index,float x,float y,float z)
{
	RwIm3DVertexSetPos(&TempBufferRenderVertices[index],x,y,z);
}
void SmokeTrails_BackendVertexAlpha(bool enabled)
{
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,(void *)(uintptr_t)enabled);
}
void SmokeTrails_BackendSrcBlend(void)
{
	RwRenderStateSet(rwRENDERSTATESRCBLEND,(void *)rwBLENDSRCALPHA);
}
void SmokeTrails_BackendDestBlend(void)
{
	RwRenderStateSet(rwRENDERSTATEDESTBLEND,(void *)rwBLENDINVSRCALPHA);
}
void SmokeTrails_BackendRasterNull(void)
{
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER,nil);
}
bool SmokeTrails_BackendTransform(int32_t count)
{
	return RwIm3DTransform(TempBufferRenderVertices,count,nil,rwIM3D_VERTEXXYZ|rwIM3D_VERTEXRGBA)!=nil;
}
void SmokeTrails_BackendRenderIndexed(uint16_t *indices,int32_t count)
{
	RwIm3DRenderIndexedPrimitive(rwPRIMTYPEPOLYLINE,indices,count);
}
void SmokeTrails_BackendEnd(void)
{
	RwIm3DEnd();
}

#include "MovingThings_backend.h"
int32_t MovingThings_BackendSectorsX(void)
{
	return NUMSECTORS_X;
}
int32_t MovingThings_BackendSectorsY(void)
{
	return NUMSECTORS_Y;
}
void * MovingThings_BackendSectorFirst(int32_t x,int32_t y)
{
	return World_GetSector(x,y)->m_lists[ENTITYLIST_BUILDINGS].first;
}
void * MovingThings_BackendBigFirst(int32_t level)
{
	return World_ms_bigBuildingsList[level].first;
}
void * MovingThings_BackendNodeNext(void *node)
{
	return ((CPtrNode *)node)->next;
}
CEntity * MovingThings_BackendNodeEntity(void *node)
{
	return (CEntity *)((CPtrNode *)node)->item;
}
MovingThingVector MovingThings_BackendPosition(CEntity *entity)
{
	const CMatrix *m=MAT(entity);MovingThingVector result={m->px,m->py,m->pz};return result;
}
MovingThingVector MovingThings_BackendCameraPosition(void)
{
	const CVector *v=Camera_GetPositionPtr();MovingThingVector result={v->x,v->y,v->z};return result;
}
float MovingThings_BackendPositionAxis(CEntity *entity,int32_t axis)
{
	const CMatrix *m=MAT(entity);return axis==0?m->px:axis==1?m->py:m->pz;
}
float MovingThings_BackendCameraAxis(int32_t axis)
{
	const CVector *v=Camera_GetPositionPtr();return axis==0?v->x:axis==1?v->y:v->z;
}
void MovingThings_BackendSetRight(CEntity *entity,float x,float y,float z)
{
	SetRow(&ROW(MAT(entity),r),x,y,z);
}
void MovingThings_BackendSetForward(CEntity *entity,float x,float y,float z)
{
	SetRow(&ROW(MAT(entity),f),x,y,z);
}
void MovingThings_BackendSetUp(CEntity *entity,float x,float y,float z)
{
	SetRow(&ROW(MAT(entity),u),x,y,z);
}
void MovingThings_BackendSetPosition(CEntity *entity,float x,float y,float z)
{
	SetRow(&ROW(MAT(entity),p),x,y,z);
}
void MovingThings_BackendUpdateRW(CEntity *entity)
{
	Matrix_UpdateRW(MAT(entity));
}
void MovingThings_BackendUpdateFrame(CEntity *entity)
{
	Entity_UpdateRwFrame(entity);
}
int16_t MovingThings_BackendModelIndex(CEntity *entity)
{
	return ENT(entity)->m_modelIndex;
}
void MovingThings_BackendCorona(MovingThingVector position)
{
	// The type is 0 and the star type lands in the flare argument, as in the original call
	CVector coors={position.x,position.y,position.z};
	Coronas_RegisterCoronaType(43,128,128,100,255,&coors,70.0f,600.0f,0,CORONA_TYPE_STAR,CORONA_REFLECTION_OFF,CORONA_LOSCHECK_OFF,CORONA_STREAK_OFF,0.0f);
}
void MovingThings_BackendPush(const char *name)
{
	PUSH_RENDERGROUP(name);
}
void MovingThings_BackendPop(void)
{
	POP_RENDERGROUP();
}
int16_t MovingThings_BackendModelLIGHTBEAM(void)
{
	return MI_LIGHTBEAM;
}
int16_t MovingThings_BackendModelAIRPORTRADAR(void)
{
	return MI_AIRPORTRADAR;
}
int16_t MovingThings_BackendModelMALLFAN(void)
{
	return MI_MALLFAN;
}
int16_t MovingThings_BackendModelHOTELFAN_NIGHT(void)
{
	return MI_HOTELFAN_NIGHT;
}
int16_t MovingThings_BackendModelHOTELFAN_DAY(void)
{
	return MI_HOTELFAN_DAY;
}
int16_t MovingThings_BackendModelHOTROOMFAN(void)
{
	return MI_HOTROOMFAN;
}
int16_t MovingThings_BackendModelBLIMP_NIGHT(void)
{
	return MI_BLIMP_NIGHT;
}
int16_t MovingThings_BackendModelBLIMP_DAY(void)
{
	return MI_BLIMP_DAY;
}

#include "ScrollBar_backend.h"
ScrollBarVector ScrollBar_BackendCameraPosition(void)
{
	const CVector *v=Camera_GetPositionPtr();ScrollBarVector result={v->x,v->y,v->z};return result;
}
bool ScrollBar_BackendSphereVisible(ScrollBarVector value,float radius)
{
	return SphereVisible(value.x,value.y,value.z,radius);
}
void * ScrollBar_BackendTexture(void)
{
	return gpCoronaTexture[0];
}
void ScrollBar_BackendZWrite(bool enabled)
{
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,(void *)(uintptr_t)enabled);
}
void ScrollBar_BackendZTest(bool enabled)
{
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE,(void *)(uintptr_t)enabled);
}
void ScrollBar_BackendVertexAlpha(bool enabled)
{
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,(void *)(uintptr_t)enabled);
}
void ScrollBar_BackendSrcBlend(bool additive)
{
	RwRenderStateSet(rwRENDERSTATESRCBLEND,(void *)(uintptr_t)(additive?rwBLENDONE:rwBLENDSRCALPHA));
}
void ScrollBar_BackendDestBlend(bool additive)
{
	RwRenderStateSet(rwRENDERSTATEDESTBLEND,(void *)(uintptr_t)(additive?rwBLENDONE:rwBLENDINVSRCALPHA));
}
void ScrollBar_BackendLinear(void)
{
	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,(void *)rwFILTERLINEAR);
}
void ScrollBar_BackendFog(bool enabled)
{
	RwRenderStateSet(rwRENDERSTATEFOGENABLE,(void *)(uintptr_t)enabled);
}
void ScrollBar_BackendCull(bool none)
{
	RwRenderStateSet(rwRENDERSTATECULLMODE,(void *)(uintptr_t)(none?rwCULLMODECULLNONE:rwCULLMODECULLBACK));
}
void ScrollBar_BackendPush(const char *name)
{
	PUSH_RENDERGROUP(name);
}
void ScrollBar_BackendPop(void)
{
	POP_RENDERGROUP();
}
void * ScrollBar_BackendCameraFrame(void *camera)
{
	return RwCameraGetFrame((RwCamera *)camera);
}
void * ScrollBar_BackendFrameMatrix(void *frame)
{
	return RwFrameGetMatrix((RwFrame *)frame);
}
ScrollBarBasis ScrollBar_BackendBasis(void *matrix)
{
	const RwMatrix *m=(RwMatrix *)matrix;ScrollBarBasis result={{m->pos.x,m->pos.y,m->pos.z},{m->right.x,m->right.y,m->right.z},{m->up.x,m->up.y,m->up.z},{m->at.x,m->at.y,m->at.z}};return result;
}
float ScrollBar_BackendNearClip(void *camera)
{
	return RwCameraGetNearClipPlane((RwCamera *)camera);
}
float ScrollBar_BackendFarClip(void *camera)
{
	return RwCameraGetFarClipPlane((RwCamera *)camera);
}
void ScrollBar_BackendSetPos(void *vertices,int32_t index,float x,float y,float z)
{
	RwIm3DVertex *v=(RwIm3DVertex *)vertices;RwIm3DVertexSetPos(&v[index],x,y,z);
}
void ScrollBar_BackendSetRGBA(void *vertices,int32_t index,uint8_t r,uint8_t g,uint8_t b,uint8_t a)
{
	RwIm3DVertex *v=(RwIm3DVertex *)vertices;RwIm3DVertexSetRGBA(&v[index],r,g,b,a);
}
void ScrollBar_BackendSetU(void *vertices,int32_t index,float u)
{
	RwIm3DVertex *v=(RwIm3DVertex *)vertices;RwIm3DVertexSetU(&v[index],u);
}
void ScrollBar_BackendSetV(void *vertices,int32_t index,float value)
{
	RwIm3DVertex *v=(RwIm3DVertex *)vertices;RwIm3DVertexSetV(&v[index],value);
}

#include "Escalators_backend.h"
#include "Escalator_backend.h"
_Static_assert((int)ESCALATOR_TEMP_OBJECT==(int)TEMP_OBJECT && (int)ESCALATOR_CONTROLLED_SUB_OBJECT==(int)CONTROLLED_SUB_OBJECT,"Original object creation tags");
float Escalator_BackendStepHeight(void)
{
	return ((CColModel*)ModelRegistry_Collision(ModelRegistry_Get(MI_ESCALATORSTEP)))->boundingBox.max.z; // rouz edit (ChatGPT)
}
EscalatorVector Escalator_BackendCameraPosition(void)
{
	const CVector *v=Camera_GetPositionPtr();EscalatorVector result={v->x,v->y,v->z};return result;
}
bool Escalator_BackendSphereVisible(EscalatorVector center,float radius)
{
	return SphereVisible(center.x,center.y,center.z,radius);
}
CPool * Escalator_BackendObjectPool(void)
{
	return Pools_GetObjectPool();
}
int8_t Escalator_BackendCreatedBy(CObject *object)
{
	return OBJ(object)->ObjectCreatedBy;
}
void Escalator_BackendConstruct(CObject *object)
{
	Object_ConstructModelInSlot(object,MI_ESCALATORSTEP,TRUE);
}
void Escalator_BackendDestroy(CObject *object)
{
	Entity_DestructEntity((CEntity*)object);
}
void Escalator_BackendWorldAdd(CObject *object)
{
	World_Add((CEntity*)object);
}
void Escalator_BackendWorldRemove(CObject *object)
{
	World_Remove((CEntity*)object);
}
EscalatorVector Escalator_BackendPosition(CObject *object)
{
	const CMatrix *m=MAT(object);EscalatorVector result={m->px,m->py,m->pz};return result;
}
void Escalator_BackendSetPosition(CObject *object,EscalatorVector value)
{
	SetRow(&ROW(MAT(object),p),value.x,value.y,value.z);
}
void Escalator_BackendSetCreatedBy(CObject *object,int8_t value)
{
	OBJ(object)->ObjectCreatedBy=value;
}
void Escalator_BackendAssignMatrix(CObject *object,int32_t index)
{
	Matrix_Assign(MAT(object),&EscalatorMatrices[index]);
}
void Escalator_BackendSetMoveSpeed(CObject *object,EscalatorVector value)
{
	PhysicalVec *v=&PHYS(object)->m_vecMoveSpeed;v->x=value.x;v->y=value.y;v->z=value.z;
}
void Escalator_BackendUpdateRW(CObject *object)
{
	Matrix_UpdateRW(MAT(object));
}
void Escalator_BackendUpdateFrame(CObject *object)
{
	Entity_UpdateRwFrame((CEntity*)object);
}
void Escalator_BackendMatrixUp(int32_t index,EscalatorVector value)
{
	SetRow(&ROW(&EscalatorMatrices[index],u),value.x,value.y,value.z);
}
void Escalator_BackendMatrixForward(int32_t index,EscalatorVector value)
{
	SetRow(&ROW(&EscalatorMatrices[index],f),value.x,value.y,value.z);
}
void Escalator_BackendMatrixRight(int32_t index,EscalatorVector value)
{
	SetRow(&ROW(&EscalatorMatrices[index],r),value.x,value.y,value.z);
}
void Escalator_BackendMatrixPosition(int32_t index,EscalatorVector value)
{
	SetRow(&ROW(&EscalatorMatrices[index],p),value.x,value.y,value.z);
}

#include "ScriptPaths_backend.h"
_Static_assert(sizeof(CPlaneNode)==SCRIPT_PATH_NODE_SIZE,"Original native node serialization stride");
float ScriptPaths_BackendNodeT(ScriptPath *path,int32_t index)
{
	return path->m_pNode[index].t;
}
float ScriptPaths_BackendNodeAxis(ScriptPath *path,int32_t index,int32_t axis)
{
	const CVector *v=(const CVector *)&path->m_pNode[index].p;return axis==0?v->x:axis==1?v->y:v->z;
}
void ScriptPaths_BackendFreeNodes(CPlaneNode *nodes)
{
	free(nodes);
}
CPlaneNode * ScriptPaths_BackendLoadNodes(const char *file,int32_t *count,float *length)
{
	return Plane_LoadPath(file,count,length,false);
}
CPlaneNode * ScriptPaths_BackendAllocateNodes(int32_t count)
{
	return (CPlaneNode *)malloc(sizeof(CPlaneNode)*count);
}
void ScriptPaths_BackendReadNode(CPlaneNode *nodes,int32_t index,const void *buffer)
{
	nodes[index]=*(const CPlaneNode *)buffer;
}
void ScriptPaths_BackendWriteNode(void *buffer,CPlaneNode *nodes,int32_t index)
{
	*(CPlaneNode *)buffer=nodes[index];
}
CPool * ScriptPaths_BackendObjectPool(void)
{
	return Pools_GetObjectPool();
}
void ScriptPaths_BackendClearPhysics(CObject *object)
{
	PHYS(object)->m_phy_flagA08=false;
}
void ScriptPaths_BackendRegister(CObject *object,CObject **slot)
{
	References_RegisterReference((CEntity*)object,(CEntity **)slot);
}
ScriptPathVector ScriptPaths_BackendPosition(CObject *object)
{
	const CMatrix *m=MAT(object);ScriptPathVector result={m->px,m->py,m->pz};return result;
}
ScriptPathVector ScriptPaths_BackendForward(CObject *object)
{
	const CMatrix *m=MAT(object);ScriptPathVector result={m->fx,m->fy,m->fz};return result;
}
void ScriptPaths_BackendSetPosition(CObject *object,ScriptPathVector value)
{
	SetRow(&ROW(MAT(object),p),value.x,value.y,value.z);
}
void ScriptPaths_BackendUpdateRW(CObject *object)
{
	Matrix_UpdateRW(MAT(object));
}
void ScriptPaths_BackendUpdateFrame(CObject *object)
{
	Entity_UpdateRwFrame((CEntity*)object);
}
bool ScriptPaths_BackendBigBuilding(CObject *object)
{
	return ENT(object)->bIsBIGBuilding;
}
void ScriptPaths_BackendRemoveAndAdd(CObject *object)
{
	Physical_RemoveAndAddImpl((CEntity*)object);
}
ScriptPathVector ScriptPaths_BackendPreviousPosition(void *matrix)
{
	const CMatrix *m=(const CMatrix *)matrix;ScriptPathVector result={m->px,m->py,m->pz};return result;
}
ScriptPathVector ScriptPaths_BackendPreviousForward(void *matrix)
{
	const CMatrix *m=(const CMatrix *)matrix;ScriptPathVector result={m->fx,m->fy,m->fz};return result;
}
void ScriptPaths_BackendSetRight(CObject *object,ScriptPathVector value)
{
	SetRow(&ROW(MAT(object),r),value.x,value.y,value.z);
}
void ScriptPaths_BackendSetUp(CObject *object,ScriptPathVector value)
{
	SetRow(&ROW(MAT(object),u),value.x,value.y,value.z);
}
void ScriptPaths_BackendSetForward(CObject *object,ScriptPathVector value)
{
	SetRow(&ROW(MAT(object),f),value.x,value.y,value.z);
}
void ScriptPaths_BackendSetMoveSpeed(CObject *object,ScriptPathVector value)
{
	PhysicalVec *v=&PHYS(object)->m_vecMoveSpeed;v->x=value.x;v->y=value.y;v->z=value.z;
}
void ScriptPaths_BackendSetTurnSpeed(CObject *object,ScriptPathVector value)
{
	PhysicalVec *v=&PHYS(object)->m_vecTurnSpeed;v->x=value.x;v->y=value.y;v->z=value.z;
}
void ScriptPaths_BackendSetMoveFriction(CObject *object,ScriptPathVector value)
{
	PhysicalVec *v=&PHYS(object)->m_vecMoveFriction;v->x=value.x;v->y=value.y;v->z=value.z;
}
void ScriptPaths_BackendSetTurnFriction(CObject *object,ScriptPathVector value)
{
	PhysicalVec *v=&PHYS(object)->m_vecTurnFriction;v->x=value.x;v->y=value.y;v->z=value.z;
}
void ScriptPaths_BackendWithPrevious(ScriptPath *path,int32_t index,ScriptPathGeometry geometry,ScriptPathObjectCallback callback)
{
	// Keep a copy of the matrix alive through the complete per-object update sequence, as the original CMatrix copy did
	CMatrix previous;
	previous.m_attachment=nil;
	previous.m_hasRwMatrix=false;
	Matrix_Assign(&previous,MAT(path->m_pObjects[index]));
	callback(path,index,geometry,&previous);
	Matrix_Destruct(&previous);
}
//- rouz edit (Claude)
