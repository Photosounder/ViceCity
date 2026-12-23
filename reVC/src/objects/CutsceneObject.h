//+ rouz edit (ChatGPT)
#pragma once

#include "Object.h"

struct CutsceneShadow;

//+ rouz edit (Claude)
#include "ObjectLayout.h"
typedef struct CCutsceneObject CCutsceneObject;

// A whole CCutsceneObject as C sees it
typedef struct CCutsceneObjectStruct {
	CObjectStruct base;
	struct CutsceneShadow *m_pShadow;
	void *m_pAttachTo;
	CObject *m_pAttachmentObject;
} CCutsceneObjectStruct;

// The class's functions, in CutsceneObject.c
void CutsceneObject_Init(CEntity *self);
void CutsceneObject_Destruct(CEntity *self);
void CutsceneObject_SetModelIndex(CEntity *self, uint32 id);
void CutsceneObject_CreateShadow(CEntity *self);
void CutsceneObject_ConstructInSlot(CEntity *object); // rouz edit (Claude): in EntityDispatch.c
void CutsceneObject_ProcessControl(CEntity *self);
void CutsceneObject_PreRender(CEntity *self);
void CutsceneObject_Render(CEntity *self);
bool CutsceneObject_SetupLighting(CEntity *self);
void CutsceneObject_RemoveLighting(CEntity *self, bool reset);
//- rouz edit (Claude)

//- rouz edit (ChatGPT)
