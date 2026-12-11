//+ rouz edit (Claude)
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "ModelRegistry.h" // rouz edit (ChatGPT)

#define MAX_MODEL_NAME (21)

#include "ModelInfoType.h" // rouz edit (ChatGPT)

#ifdef __cplusplus
struct CColModel;
struct C2dEffect; // rouz edit (ChatGPT)
#define BASEMODELINFO_COLMODEL_TYPE CColModel
#else
#define BASEMODELINFO_COLMODEL_TYPE void
#endif

// Plain data of CBaseModelInfo, the C++ class adds the virtual interface on top
typedef struct CBaseModelInfoData {
	char         m_name[MAX_MODEL_NAME];
	uint8_t      m_type;
	uint8_t      m_num2dEffects;
	bool         m_bOwnsColModel;
	BASEMODELINFO_COLMODEL_TYPE *m_colModel;
	int16_t      m_2dEffectsID;
	int16_t      m_objectId;
	uint16_t     m_refCount;
	int16_t      m_txdSlot;
} CBaseModelInfoData;

#ifdef __cplusplus
extern "C" {
#endif
void BaseModelInfo_Init(CBaseModelInfoData *self, int type);
void BaseModelInfo_ResetAfterShutdown(CBaseModelInfoData *self);
void BaseModelInfo_AddRef(CBaseModelInfoData *self);
void BaseModelInfo_RemoveRef(CBaseModelInfoData *self);
void BaseModelInfo_SetTexDictionary(CBaseModelInfoData *self, const char *name);
void BaseModelInfo_AddTexDictionaryRef(CBaseModelInfoData *self);
void BaseModelInfo_RemoveTexDictionaryRef(CBaseModelInfoData *self);
void BaseModelInfo_DeleteCollisionModel(CBaseModelInfoData *self);
// Model info dispatch on m_type, replacing the vtable of CBaseModelInfo
void ModelInfo_Shutdown(void *model);
void ModelInfo_DeleteRwObject(void *model);
void *ModelInfo_CreateInstanceMatrix(void *model, RwMatrix *m);
void ModelInfo_SetAnimFile(void *model, const char *file);
void ModelInfo_ConvertAnimFileIndex(void *model);
int ModelInfo_GetAnimFileIndex(void *model);
void ModelInfo_SetClump(void *model, RpClump *clump);
void ModelInfo_SetAtomic(void *model, int n, RpAtomic *atomic);
void *ModelInfo_GetRwObject(void *model);
void *ModelInfo_CreateInstance(void *model);
#ifdef __cplusplus
}

class CBaseModelInfo : public CBaseModelInfoData
{
public:
	CBaseModelInfo(ModelInfoType type) { BaseModelInfo_Init(this, type); }
	//+ rouz edit (Claude)
	// No vtable: these dispatch on m_type in BaseModelInfo.c
	void Shutdown(void) { ModelInfo_Shutdown(this); }
	void DeleteRwObject(void) { ModelInfo_DeleteRwObject(this); }
	RwObject *CreateInstance(void) { return (RwObject *)ModelInfo_CreateInstance(this); }
	RwObject *CreateInstance(RwMatrix *m) { return (RwObject *)ModelInfo_CreateInstanceMatrix(this, m); }
	RwObject *GetRwObject(void) { return (RwObject *)ModelInfo_GetRwObject(this); }
	void SetAnimFile(const char *file) { ModelInfo_SetAnimFile(this, file); }
	void ConvertAnimFileIndex(void) { ModelInfo_ConvertAnimFileIndex(this); }
	int GetAnimFileIndex(void) { return ModelInfo_GetAnimFileIndex(this); }
	//- rouz edit (Claude)

	// one day it becomes virtual
	uint8 GetModelType() const { return m_type; }
	bool IsBuilding(void) { return m_type == MITYPE_SIMPLE || m_type == MITYPE_TIME; }
	bool IsSimple(void) { return m_type == MITYPE_SIMPLE || m_type == MITYPE_TIME || m_type == MITYPE_WEAPON; }
	bool IsClump(void) { return m_type == MITYPE_CLUMP || m_type == MITYPE_PED || m_type == MITYPE_VEHICLE;	}
	char *GetModelName(void) { return m_name; }
	void SetModelName(const char *name) { strncpy(m_name, name, MAX_MODEL_NAME); }
	void SetColModel(CColModel *col, bool owns = false){
		m_colModel = col; m_bOwnsColModel = owns; }
	CColModel *GetColModel(void) { return m_colModel; }
	bool DoesOwnColModel(void) { return m_bOwnsColModel; }
	void DeleteCollisionModel(void) { BaseModelInfo_DeleteCollisionModel(this); }
	void ClearTexDictionary(void) { m_txdSlot = -1; }
	int16 GetObjectID(void) { return m_objectId; }
	void SetObjectID(int16 id) { m_objectId = id; }
	int16 GetTxdSlot(void) { return m_txdSlot; }
	void AddRef(void) { BaseModelInfo_AddRef(this); }
	void RemoveRef(void) { BaseModelInfo_RemoveRef(this); }
	void SetTexDictionary(const char *name) { BaseModelInfo_SetTexDictionary(this, name); }
	void AddTexDictionaryRef(void) { BaseModelInfo_AddTexDictionaryRef(this); }
	void RemoveTexDictionaryRef(void) { BaseModelInfo_RemoveTexDictionaryRef(this); }
	uint16 GetNumRefs() const { return m_refCount; }
};
static_assert(!__is_polymorphic(CBaseModelInfo), "model infos have no vtable"); // rouz edit (Claude)
static_assert(offsetof(CBaseModelInfo, m_name) == 0, "the C data of a model info is at its start"); // rouz edit (Claude)
#endif
//- rouz edit (Claude)

//+ rouz edit (Claude)
// C entry point: the plain data of a model info (at offset 0, model infos have no vtable)
#ifdef __cplusplus
extern "C" {
#endif
CBaseModelInfoData *ModelInfo_GetData(void *model);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
