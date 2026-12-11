//+ rouz edit (Claude)
// CCutsceneObject, formerly CutsceneObject.cpp
#include "common.h"
#include <stdlib.h>
#include "AnimBlendFrameData_native.h"
#include "main.h"
#include "RwHelper.h"
#include "Lights.h"
#include "PointLights.h"
#include "RpAnimBlend.h"
#include "AnimBlendClumpData.h"
#include "Bones.h"
#include "Renderer.h"
#include "ModelIndices.h"
#include "Shadows.h"
#include "Timecycle.h"
#include "Timer.h"
#include "CutsceneShadow.h"
#include "PhysicalForces.h"
#include "FrameUpdate_backend.h"
#include "Entity.h"
#include "CutsceneObject.h"

#define SELF(e) ((CCutsceneObjectStruct*)(e))
#define ENT(e) (&SELF(e)->base.base.base.entity)
#define PHYS(e) (&SELF(e)->base.base.physical)
#define PLACE(e) (&SELF(e)->base.base.base.placeable)

void
CutsceneObject_Init(CEntity *self)
{
	CCutsceneObjectStruct *o = SELF(self);
	ENT(self)->m_status = STATUS_SIMPLE;
	ENT(self)->bUsesCollision = false;
	ENT(self)->bStreamingDontDelete = true;
	o->base.object.ObjectCreatedBy = CUTSCENE_OBJECT;
	PHYS(self)->m_fMass = 1.0f;
	PHYS(self)->m_fTurnMass = 1.0f;

	o->m_pAttachTo = NULL;
	o->m_pAttachmentObject = NULL;
	o->m_pShadow = NULL;
}

void
CutsceneObject_Destruct(CEntity *self)
{
	CCutsceneObjectStruct *o = SELF(self);
	if(o->m_pShadow){
		// Destroy and release the cutscene shadow
		CutsceneShadow_Deinit(o->m_pShadow);
		free(o->m_pShadow);
		o->m_pShadow = NULL;
	}
}

void
CutsceneObject_SetModelIndex(CEntity *self, uint32 id)
{
	void *rwObject;

	Entity_SetModelIndexBase(self, id);
	rwObject = ENT(self)->m_rwObject;
	assert(RwObjectGetType((RwObject*)rwObject) == rpCLUMP);
	RpAnimBlendClumpInit((RpClump*)rwObject);
	(*RPANIMBLENDCLUMPDATA(rwObject))->velocity3d = (CVector*)&PHYS(self)->m_vecMoveSpeed;
	(*RPANIMBLENDCLUMPDATA(rwObject))->frames[0].flag |= ANIM_FRAME_VELOCITY_EXTRACTION_3D;
}

void
CutsceneObject_CreateShadow(CEntity *self)
{
	CCutsceneObjectStruct *o = SELF(self);
	if(IsPedModel(ENT(self)->m_modelIndex)){
		// Allocate and set up the cutscene shadow
		o->m_pShadow = (struct CutsceneShadow*)malloc(sizeof(CutsceneShadow));
		assert(o->m_pShadow);
		CutsceneShadow_Init(o->m_pShadow);
		if(!CutsceneShadow_IsInitialized(o->m_pShadow))
			CutsceneShadow_Create(o->m_pShadow, ENT(self)->m_rwObject, 6, true, 4, true);
	}
}

// The entity matrix becomes a copy of a RenderWare matrix, as GetMatrix() = CMatrix(rwMatrix)
static void
SetMatrixFromRw(CEntity *self, RwMatrix *rw)
{
	CMatrix tmp;
	tmp.m_attachment = NULL;
	Matrix_Attach(&tmp, rw, false);
	Entity_SetMatrix(self, &tmp);
	Matrix_Destruct(&tmp);
}

void
CutsceneObject_ProcessControl(CEntity *self)
{
	CCutsceneObjectStruct *o = SELF(self);
	CVector *speed;
	float scale;

	Physical_ProcessControlBase(self);

	if(o->m_pAttachTo){
		if(o->m_pAttachmentObject)
			SetMatrixFromRw(self, (RwMatrix*)o->m_pAttachTo);
		else
			SetMatrixFromRw(self, RwFrameGetLTM((RwFrame*)o->m_pAttachTo));
	}else{
		// Turn the animation's displacement into a speed
		speed = (CVector*)&PHYS(self)->m_vecMoveSpeed;
		if((*Timer_GetTimeStep()) < 1/100.0f)
			scale = 100.0f;
		else
			scale = 1.0f/(*Timer_GetTimeStep());
		speed->x *= scale;
		speed->y *= scale;
		speed->z *= scale;

		Physical_ApplyMoveSpeed(PLACE(self), PHYS(self), (*Timer_GetTimeStep()));
	}
}

static RpMaterial*
MaterialSetAlpha(RpMaterial *material, void *data)
{
	((RwRGBA*)RpMaterialGetColor(material))->alpha = (uint8)(uintptr)data;
	return material;
}

void
CutsceneObject_PreRender(CEntity *self)
{
	CCutsceneObjectStruct *o = SELF(self);
	RwObject *rwObject = (RwObject*)ENT(self)->m_rwObject;
	int v = TimeCycle_m_CurrentStoredValue;

	if(o->m_pAttachTo){
		if(o->m_pAttachmentObject){
			Entity_UpdateRpHAnim((CEntity*)o->m_pAttachmentObject);
			SetMatrixFromRw(self, (RwMatrix*)o->m_pAttachTo);
		}else
			SetMatrixFromRw(self, RwFrameGetLTM((RwFrame*)o->m_pAttachTo));

		if(RwObjectGetType(rwObject) == rpCLUMP && IsClumpSkinned((RpClump*)rwObject)){
			// The atomic's bounding sphere follows the root bone
			RpAtomic *atomic = (RpAtomic*)GetFirstAtomic((RpClump*)rwObject);
			KeyFrameVectorOut t = FrameUpdate_HostPoseTranslation((*RPANIMBLENDCLUMPDATA(rwObject))->frames[0].hanimFrame);
			RwV3d *centre = &RpAtomicGetBoundingSphere(atomic)->center;
			centre->x = *t.x;
			centre->y = *t.y;
			centre->z = *t.z;
		}
	}

	if(RwObjectGetType(rwObject) == rpCLUMP)
		Entity_UpdateRpHAnim(self);

	if(IsPedModel(ENT(self)->m_modelIndex)){
		RpGeometry *geometry;
		if(o->m_pShadow == NULL){
			Shadows_StoreShadowForPedObject(self,
				TimeCycle_m_fShadowDisplacementX[v], TimeCycle_m_fShadowDisplacementY[v],
				TimeCycle_m_fShadowFrontX[v], TimeCycle_m_fShadowFrontY[v],
				TimeCycle_m_fShadowSideX[v], TimeCycle_m_fShadowSideY[v]);
		}else{
			if(CutsceneShadow_IsInitialized(o->m_pShadow))
				CutsceneShadow_UpdateForCutscene(o->m_pShadow);

			Shadows_StoreShadowForCutscenePedObject(self,
				TimeCycle_m_fShadowDisplacementX[v], TimeCycle_m_fShadowDisplacementY[v],
				TimeCycle_m_fShadowFrontX[v], TimeCycle_m_fShadowFrontY[v],
				TimeCycle_m_fShadowSideX[v], TimeCycle_m_fShadowSideY[v]);
		}

		// For some reason xbox/android limbs are transparent here...
		geometry = RpAtomicGetGeometry((RpAtomic*)GetFirstAtomic((RpClump*)rwObject));
		RpGeometrySetFlags(geometry, RpGeometryGetFlags(geometry) | rpGEOMETRYMODULATEMATERIALCOLOR);
		RpGeometryForAllMaterials(geometry, MaterialSetAlpha, (void*)255);
	}
}

void
CutsceneObject_Render(CEntity *self)
{
	SetCullMode(rwCULLMODECULLNONE);
	Object_RenderBase(self);
	SetCullMode(rwCULLMODECULLBACK);
}

bool
CutsceneObject_SetupLighting(CEntity *self)
{
	Lights_ActivateDirectional();
	Lights_SetAmbientColoursForPedsCarsAndObjects();

	if(ENT(self)->bRenderScorched){
		Lights_WorldReplaceNormalLightsWithScorched(Scene.world, 0.1f);
	}else{
		PlaceableMatrix *m = &PLACE(self)->m_matrix;
		CVector coors = { m->px, m->py, m->pz };
		float lighting = PointLights_GenerateLightsAffectingObjectLegacy(&coors);
		if(lighting != 1.0f){
			Lights_SetAmbientAndDirectionalColours(lighting);
			return true;
		}
	}

	return false;
}

void
CutsceneObject_RemoveLighting(CEntity *self, bool reset)
{
	Renderer_RemoveVehiclePedLights(self, reset);
}
//- rouz edit (Claude)
