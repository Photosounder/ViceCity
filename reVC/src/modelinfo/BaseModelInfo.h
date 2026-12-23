//+ rouz edit (Claude)
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "ModelRegistry.h" // rouz edit (ChatGPT)

#define MAX_MODEL_NAME (21)

#include "ModelInfoType.h" // rouz edit (ChatGPT)

#define BASEMODELINFO_COLMODEL_TYPE void

// Plain data of CBaseModelInfo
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
//- rouz edit (Claude)

//+ rouz edit (Claude)
// C entry point: the plain data of a model info (at offset 0, model infos have no vtable)
CBaseModelInfoData *ModelInfo_GetData(void *model);
//- rouz edit (Claude)
