//+ rouz edit (ChatGPT)
#pragma once

#include "Object.h"

struct CutsceneShadow;

//+ rouz edit (Claude)
#include "ObjectLayout.h"
#ifndef __cplusplus
typedef struct CCutsceneObject CCutsceneObject;
#endif

// A whole CCutsceneObject as C sees it
typedef struct CCutsceneObjectStruct {
	CObjectStruct base;
	struct CutsceneShadow *m_pShadow;
	void *m_pAttachTo;
	CObject *m_pAttachmentObject;
} CCutsceneObjectStruct;

// The class's functions, in CutsceneObject.c
#ifdef __cplusplus
extern "C" {
#endif
void CutsceneObject_Init(CEntity *self);
void CutsceneObject_Destruct(CEntity *self);
void CutsceneObject_SetModelIndex(CEntity *self, uint32 id);
void CutsceneObject_CreateShadow(CEntity *self);
void CutsceneObject_ConstructInSlot(CEntity *object); // rouz edit (Claude): in EntityDispatch.cpp
void CutsceneObject_ProcessControl(CEntity *self);
void CutsceneObject_PreRender(CEntity *self);
void CutsceneObject_Render(CEntity *self);
bool CutsceneObject_SetupLighting(CEntity *self);
void CutsceneObject_RemoveLighting(CEntity *self, bool reset);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude)
class CCutsceneObject : public CObject
{
public:
	CutsceneShadow *m_pShadow;
	void     *m_pAttachTo;
	CObject  *m_pAttachmentObject;

	//+ rouz edit (Claude): the bodies are in CutsceneObject.c
	CCutsceneObject(void) { m_entClass = ENTCLASS_CUTSCENEOBJECT; CutsceneObject_Init(this); }
	~CCutsceneObject(void) { m_entClass = ENTCLASS_CUTSCENEOBJECT; CutsceneObject_Destruct(this); }

	void SetModelIndex_Impl(uint32 id) { CutsceneObject_SetModelIndex(this, id); }
	void CreateShadow(void) { CutsceneObject_CreateShadow(this); }
	void ProcessControl_Impl(void) { CutsceneObject_ProcessControl(this); }
	void PreRender_Impl(void) { CutsceneObject_PreRender(this); }
	void Render_Impl(void) { CutsceneObject_Render(this); }
	bool SetupLighting_Impl(void) { return CutsceneObject_SetupLighting(this); }
	void RemoveLighting_Impl(bool reset) { CutsceneObject_RemoveLighting(this, reset); }
	//- rouz edit (Claude)
};
static_assert(sizeof(CCutsceneObject) == sizeof(CCutsceneObjectStruct) && offsetof(CCutsceneObject, m_pShadow) == offsetof(CCutsceneObjectStruct, m_pShadow) && offsetof(CCutsceneObject, m_pAttachmentObject) == offsetof(CCutsceneObjectStruct, m_pAttachmentObject), "CCutsceneObjectStruct differs from CCutsceneObject"); // rouz edit (Claude)
#endif // rouz edit (Claude)
//- rouz edit (ChatGPT)
