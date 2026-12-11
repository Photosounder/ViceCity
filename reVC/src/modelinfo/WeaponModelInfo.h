#pragma once
#include "ModelAnimFile.h" // rouz edit (ChatGPT)

#include "SimpleModelInfo.h"
#include "WeaponType.h"

//+ rouz edit (Claude)
// A whole CWeaponModelInfo as C sees it, asserted in ModelInfo.cpp
typedef struct WeaponModelInfoC {
	SimpleModelInfoC simple;
	ModelAnimFile m_animFile;
} WeaponModelInfoC;
#ifdef __cplusplus
extern "C" {
#endif
void WeaponModelInfo_Init(WeaponModelInfoC *self);
void WeaponModelInfo_SetAtomic(WeaponModelInfoC *self, int n, RpAtomic *atomic);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude)
class CWeaponModelInfo : public CSimpleModelInfo
{
	ModelAnimFile m_animFile; // rouz edit (ChatGPT)
public:
	CWeaponModelInfo(void) : CSimpleModelInfo(MITYPE_WEAPON) { m_animFile.index = -1; } // rouz edit (ChatGPT)

	//+ rouz edit (Claude): the bodies are in WeaponModelInfo.c
	void SetAnimFile_Impl(const char *file) { ModelAnimFile_Set(&m_animFile, file); }
	void ConvertAnimFileIndex_Impl(void) { ModelAnimFile_Convert(&m_animFile); }
	int GetAnimFileIndex_Impl(void) { return m_animFile.index; }
	void SetAtomic_Impl(int n, RpAtomic *atomic) { WeaponModelInfo_SetAtomic((WeaponModelInfoC *)(void *)this, n, atomic); }

	void Init(void) { WeaponModelInfo_Init((WeaponModelInfoC *)(void *)this); }
	//- rouz edit (Claude)
};
static_assert(sizeof(CWeaponModelInfo) == sizeof(WeaponModelInfoC), "WeaponModelInfoC differs from CWeaponModelInfo"); // rouz edit (Claude)
#endif // rouz edit (Claude)

//+ rouz edit (Claude)
// C entry point: store the weapon type of a weapon model (kept in its third atomic slot, as the original code does)
#ifdef __cplusplus
extern "C" {
#endif
void WeaponModelInfo_SetWeaponOfModel(int32 model, int32 weapon);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
