//+ rouz edit (Claude)
// Font, stats, player weapon and model operations for the kill frenzies, formerly Darkel.cpp
#include "common.h"
#include "Darkel_backend.h"
#include "Entity.h"
#include "PedData.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "PlayerInfo.h"
#include "WeaponData.h"
#include "WeaponInfo.h"
#include "Vehicle.h"
#include "PopulationCounts.h"
#include "GameLogic.h"
#include "Stats.h"
#include "Font.h"
#include "BaseModelInfo.h"

// CWeapon adds no data or virtuals to CWeaponData, so C reads a weapon through its data
static CWeaponData *
Darkel_Weapon(CWeapon *weapon)
{
	return (CWeaponData *)weapon;
}
static CPedData *
Darkel_Player(CPlayerPed *player)
{
	return Ped_GetData(PlayerPed_AsPed(player));
}

void Darkel_BackendJustifyOff(void)
{
	Font_SetJustifyOff();
}
void Darkel_BackendBackgroundOff(void)
{
	Font_SetBackgroundOff();
}
void Darkel_BackendCentreSize(float size)
{
	Font_SetCentreSize(size);
}
void Darkel_BackendCentreOn(void)
{
	Font_SetCentreOn();
}
void Darkel_BackendPropOn(void)
{
	Font_SetPropOn();
}
void Darkel_BackendScale(float x, float y)
{
	Font_SetScale(x, y);
}
void Darkel_BackendColor(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
	Font_SetColor(RGBA_Make(r, g, b, a));
}
void Darkel_BackendFontStyle(int16_t style)
{
	Font_SetFontStyle(style);
}
void Darkel_BackendPrint(float x, float y, uint16_t *text)
{
	Font_PrintString(x, y, text);
}
void Darkel_BackendCentreOff(void)
{
	Font_SetCentreOff();
}
void Darkel_BackendRightJustifyOn(void)
{
	Font_SetRightJustifyOn();
}
int32_t Darkel_BackendVehicleModel(CVehicle *vehicle)
{
	return Entity_GetData(Vehicle_AsEntity(vehicle))->m_modelIndex;
}
int32_t Darkel_BackendVehicleAppearance(CVehicle *vehicle)
{
	return Vehicle_GetAppearanceOf(vehicle);
}
int32_t Darkel_BackendPedModel(CPed *ped)
{
	return Entity_GetData(Ped_AsEntity(ped))->m_modelIndex;
}
bool Darkel_BackendChrisCriminal(CPed *ped)
{
	return Ped_GetData(ped)->bChrisCriminal;
}
uint32_t Darkel_BackendPedType(CPed *ped)
{
	return Ped_GetData(ped)->m_nPedType;
}
int32_t *Darkel_BackendCarsExploded(void)
{
	return &Stats_CarsExploded;
}
int32_t *Darkel_BackendHelisDestroyed(void)
{
	return &Stats_HelisDestroyed;
}
int32_t *Darkel_BackendBoatsExploded(void)
{
	return &Stats_BoatsExploded;
}
int32_t *Darkel_BackendPeopleKilledByPlayer(void)
{
	return &Stats_PeopleKilledByPlayer;
}
int32_t *Darkel_BackendPedsKilledOfThisType(void)
{
	return Stats_PedsKilledOfThisType;
}
int32_t *Darkel_BackendHeadsPopped(void)
{
	return &Stats_HeadsPopped;
}
int32_t *Darkel_BackendKillsSinceLastCheckpoint(void)
{
	return &Stats_KillsSinceLastCheckpoint;
}
int32_t *Darkel_BackendPeopleKilledByOthers(void)
{
	return &Stats_PeopleKilledByOthers;
}
int32_t *Darkel_BackendRandomPedType(void)
{
	return &Population_allRandomPedsType;
}
void Darkel_BackendClearShortCut(void)
{
	GameLogic_ClearShortCut();
}
void Darkel_BackendRemoveDropOff(void)
{
	GameLogic_RemoveShortCutDropOffPointForMission();
}
CPlayerPed *Darkel_BackendPlayer(void)
{
	return FindPlayerPed();
}
CVehicle *Darkel_BackendPlayerVehicle(void)
{
	return FindPlayerVehicle();
}
CWeapon *Darkel_BackendCurrentWeapon(CPlayerPed *player)
{
	// CPed::GetWeapon: the weapon in the current slot
	CPedData *ped = Darkel_Player(player);

	return (CWeapon *)&ped->m_weapons[ped->m_currentWeapon];
}
CWeapon *Darkel_BackendWeaponAt(CPlayerPed *player, uint8_t slot)
{
	return (CWeapon *)&Darkel_Player(player)->m_weapons[slot];
}
int32_t Darkel_BackendWeaponSlot(CPlayerPed *player, enum eWeaponType type)
{
	return Ped_GetWeaponSlot(PlayerPed_AsPed(player), type);
}
enum eWeaponType Darkel_BackendWeaponType(CWeapon *weapon)
{
	return Darkel_Weapon(weapon)->m_eWeaponType;
}
int32_t Darkel_BackendAmmoTotal(CWeapon *weapon)
{
	return Darkel_Weapon(weapon)->m_nAmmoTotal;
}
void Darkel_BackendRemoveWeaponAnims(CPlayerPed *player, int32_t type, float delta)
{
	Ped_RemoveWeaponAnims(PlayerPed_AsPed(player), type, delta);
}
void Darkel_BackendGiveWeapon(CPlayerPed *player, enum eWeaponType type, uint32_t ammo, bool unused)
{
	Ped_GiveWeapon(PlayerPed_AsPed(player), type, ammo, unused);
}
void Darkel_BackendCurrentType(CPlayerPed *player, enum eWeaponType type)
{
	Ped_SetCurrentWeaponType(PlayerPed_AsPed(player), type);
}
void Darkel_BackendCurrentSlot(CPlayerPed *player, int32_t slot)
{
	Ped_SetCurrentWeaponSlot(PlayerPed_AsPed(player), slot);
}
int8_t Darkel_BackendSelectedSlot(CPlayerPed *player)
{
	return *PlayerPed_GetSelectedWepSlotPtr(player);
}
uint8_t Darkel_BackendCurrentSlotIndex(CPlayerPed *player)
{
	return Darkel_Player(player)->m_currentWeapon;
}
void Darkel_BackendMakeChanges(CPlayerPed *player, int32_t slot)
{
	PlayerPed_MakeChangesForNewWeaponSlot(player, slot);
}
void Darkel_BackendSetAmmo(CPlayerPed *player, enum eWeaponType type, uint32_t ammo)
{
	Ped_SetAmmo(PlayerPed_AsPed(player), type, ammo);
}
void Darkel_BackendClearTarget(CPlayerPed *player)
{
	PlayerPed_ClearWeaponTarget(player);
}
void Darkel_BackendAddRef(CBaseModelInfo *model)
{
	BaseModelInfo_AddRef(ModelInfo_GetData(model));
}
void Darkel_BackendRemoveRef(CBaseModelInfo *model)
{
	BaseModelInfo_RemoveRef(ModelInfo_GetData(model));
}
void Darkel_BackendRemoveModel(CPlayerPed *player, int32_t model)
{
	Ped_RemoveWeaponModel(PlayerPed_AsPed(player), model);
}
void Darkel_BackendSetWeaponType(CWeapon *weapon, enum eWeaponType type)
{
	Darkel_Weapon(weapon)->m_eWeaponType = type;
}
void Darkel_BackendSetAmmoTotal(CWeapon *weapon, int32_t ammo)
{
	Darkel_Weapon(weapon)->m_nAmmoTotal = ammo;
}
void Darkel_BackendSetAmmoInClip(CWeapon *weapon, int32_t ammo)
{
	Darkel_Weapon(weapon)->m_nAmmoInClip = ammo;
}
void Darkel_BackendSetWeaponState(CWeapon *weapon, enum eWeaponState state)
{
	Darkel_Weapon(weapon)->m_eWeaponState = state;
}
void Darkel_BackendSetSelectedSlot(CPlayerPed *player, uint32_t slot)
{
	*PlayerPed_GetSelectedWepSlotPtr(player) = slot;
}
void Darkel_BackendRemoveDriveby(CPlayerPed *player)
{
	Ped_RemoveDrivebyAnims(PlayerPed_AsPed(player));
}
void Darkel_BackendFrenzyPassed(void)
{
	Stats_AnotherKillFrenzyPassed();
}
CWanted *Darkel_BackendWanted(CPlayerPed *player)
{
	return PlayerPed_GetWanted(player);
}
void Darkel_BackendRemoveSlotModel(int32_t slot)
{
	// The model of the weapon in that slot, through CWeapon::GetInfo
	CPed *ped = PlayerPed_AsPed(FindPlayerPed());

	Ped_RemoveWeaponModel(ped, WeaponInfo_GetWeaponInfo(Ped_GetData(ped)->m_weapons[slot].m_eWeaponType)->m_nModelId);
}
//- rouz edit (Claude)
