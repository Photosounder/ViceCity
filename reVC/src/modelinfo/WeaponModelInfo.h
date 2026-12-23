#pragma once
#include "ModelAnimFile.h" // rouz edit (ChatGPT)

#include "SimpleModelInfo.h"
#include "WeaponType.h"

//+ rouz edit (Claude)
// A whole CWeaponModelInfo as C sees it
typedef struct WeaponModelInfoC {
	SimpleModelInfoC simple;
	ModelAnimFile m_animFile;
} WeaponModelInfoC;
void WeaponModelInfo_Init(WeaponModelInfoC *self);
void WeaponModelInfo_SetAtomic(WeaponModelInfoC *self, int n, RpAtomic *atomic);
//- rouz edit (Claude)

//+ rouz edit (Claude)
// C entry point: store the weapon type of a weapon model (kept in its third atomic slot, as the original code does)
void WeaponModelInfo_SetWeaponOfModel(int32 model, int32 weapon);
//- rouz edit (Claude)
