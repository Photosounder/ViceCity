//+ rouz edit (ChatGPT)
#pragma once
#include <stdint.h>
#include <stdbool.h>
typedef struct TexListTexture TexListTexture;
enum { TEXLIST_MAX_TEXUSED=400 };
extern bool TexList_ms_nTexUsed[TEXLIST_MAX_TEXUSED];
void TexList_Initialise(void);
void TexList_Shutdown(void);
TexListTexture *TexList_SetTexture(int32_t slot,char *name);
int32_t TexList_GetFirstFreeTexture(void);
TexListTexture *TexList_LoadFileNameTexture(char *name);
void TexList_LoadGlobalTextureList(void);
//- rouz edit (ChatGPT)
