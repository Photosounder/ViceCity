//+ rouz edit (Claude)
// CWeaponModelInfo, in C on the shared WeaponModelInfoC layout
#include "common.h"
#include "ModelRegistry.h"
#include "WeaponModelInfo.h"
#include "VisibilityPlugins.h"

void
WeaponModelInfo_Init(WeaponModelInfoC *self)
{
	SimpleModelInfo_Init(&self->simple);
	// Initialize the encoded weapon identifier after the base model
	self->simple.simple.m_atomics[2] = NULL;
}

void
WeaponModelInfo_SetAtomic(WeaponModelInfoC *self, int n, RpAtomic *atomic)
{
	SimpleModelInfo_SetAtomic(&self->simple, n, atomic);
	VisibilityPlugins_SetAtomicRenderCallback(atomic, VisibilityPlugins_GetRenderWeaponCB());
}

void
WeaponModelInfo_SetWeaponOfModel(int32 model, int32 weapon)
{
	// The weapon type is kept in the third atomic slot, as the original code does
	((WeaponModelInfoC *)ModelRegistry_Get(model))->simple.simple.m_atomics[2] = (void *)(intptr_t)weapon;
}
//- rouz edit (Claude)
