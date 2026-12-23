//+ rouz edit (ChatGPT)
#pragma once
#include <stdint.h>
#define DEFAULT_SKIN_NAME "$$\"\""
typedef struct RwTextureFields PlayerSkinTexture; // rouz edit (Claude): the C RwTexture of rwlayouts.h
typedef struct RpClumpFields PlayerSkinClump; // rouz edit (Claude): the C RpClump of rwlayouts.h
extern PlayerSkinClump *PlayerSkin_Clump;
extern float PlayerSkin_OldFov;
extern int32_t PlayerSkin_txdSlot;
void PlayerSkin_FindPlayerDff(uint32_t *offset,uint32_t *size);
void PlayerSkin_LoadPlayerDff(void);
void PlayerSkin_Initialise(void);
void PlayerSkin_Shutdown(void);
PlayerSkinTexture *PlayerSkin_GetSkinTexture(const char *name);
void PlayerSkin_BeginFrontendSkinEdit(void);
void PlayerSkin_EndFrontendSkinEdit(void);
void PlayerSkin_RenderFrontendSkinEdit(void);
#ifdef __cplusplus
}
#endif
//- rouz edit (ChatGPT)
