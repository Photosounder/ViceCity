//+ rouz edit (Claude)
// Player weapon and RenderWare constants for the weapon effects, formerly WeaponEffects_native.cpp
#include "common.h"
#include "WeaponEffects_backend.h"
#include "WeaponData.h"
#include "PedData.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "PlayerInfo.h"

int32_t WeaponEffects_HostWeaponType(void)
{
	// CPed::GetWeapon: the weapon in the current slot
	const CPedData *ped = Ped_GetData(PlayerPed_AsPed(FindPlayerPed()));

	return ped->m_weapons[ped->m_currentWeapon].m_eWeaponType;
}
int32_t WeaponEffects_HostConstant(int32_t identity)
{
	switch(identity){
	case WEAPON_EFFECTS_CONST_rwBLENDINVDESTALPHA: return rwBLENDINVDESTALPHA;
	case WEAPON_EFFECTS_CONST_rwBLENDINVSRCALPHA: return rwBLENDINVSRCALPHA;
	case WEAPON_EFFECTS_CONST_rwBLENDSRCALPHA: return rwBLENDSRCALPHA;
	case WEAPON_EFFECTS_CONST_rwRENDERSTATEDESTBLEND: return rwRENDERSTATEDESTBLEND;
	case WEAPON_EFFECTS_CONST_rwRENDERSTATESRCBLEND: return rwRENDERSTATESRCBLEND;
	case WEAPON_EFFECTS_CONST_rwRENDERSTATETEXTURERASTER: return rwRENDERSTATETEXTURERASTER;
	case WEAPON_EFFECTS_CONST_rwRENDERSTATEVERTEXALPHAENABLE: return rwRENDERSTATEVERTEXALPHAENABLE;
	case WEAPON_EFFECTS_CONST_rwRENDERSTATEZTESTENABLE: return rwRENDERSTATEZTESTENABLE;
	case WEAPON_EFFECTS_CONST_rwRENDERSTATEZWRITEENABLE: return rwRENDERSTATEZWRITEENABLE;
	}
	return 0;
}
//- rouz edit (Claude)
