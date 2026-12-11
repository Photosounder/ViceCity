#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CEntity CEntity;
typedef struct CPickup CPickup;
typedef struct CVehicle CVehicle;
typedef struct tPickupMessage tPickupMessage; // rouz edit (Claude)
#endif // rouz edit (Claude)
#include "Weapon.h"

#include "PickupData.h"

//+ rouz edit (Claude)
// A pickup is its plain data, the functions that were its members are in Pickups.c
#ifdef __cplusplus
class CEntity;
class CObject;
class CVehicle;
class CPlayerPed;
class CPickup : public CPickupData {};
#else
struct CPickup { CPickupData d; };
#endif
//- rouz edit (Claude)

VALIDATE_SIZE(CPickup, 0x1C);

struct tPickupMessage
{
	CVector2D m_pos;
	eWeaponType m_weaponType;
	CVector2D m_dist;
	CRGBA m_color;
	uint8 m_bOutOfStock;
	uint8 m_quantity;
	uint16 money;
};

//+ rouz edit (Claude)
// Formerly the static class CPickups, now C globals and functions shared with C
#ifdef __cplusplus
extern "C" {
#endif
extern int32 Pickups_aPickUpsCollected[NUMCOLLECTEDPICKUPS];
extern int16 Pickups_CollectedPickUpIndex;
extern int16 Pickups_NumMessages;
extern tPickupMessage Pickups_aMessages[NUMPICKUPMESSAGES]; // rouz edit (Claude)
extern int32 Pickups_PlayerOnWeaponPickup;
void Pickups_Init();
void Pickups_Update();
void Pickups_RenderPickUpText();
void Pickups_DoCollectableEffects(CEntity *ent);
void Pickups_DoMoneyEffects(CEntity *ent);
void Pickups_DoMineEffects(CEntity *ent);
void Pickups_DoPickUpEffects(CEntity *ent);
int32 Pickups_GenerateNewOne_WeaponType(CVector pos, eWeaponType weaponType, uint8 type, uint32 quantity);
int32 Pickups_GenerateNewOneEx(CVector pos, uint32 modelIndex, uint8 type, uint32 quantity, uint32 rate, bool highPriority, char *pText); // rouz edit (Claude)
CObject *Pickups_GetPickupObject(int32 slot); // rouz edit (Claude)
void Pickups_RemovePickUp(int32 pickupIndex);
void Pickups_AddToCollectedPickupsArray(int32 index);
bool Pickups_IsPickUpPickedUp(int32 pickupId);
int32 Pickups_ModelForWeapon(eWeaponType weaponType);
enum eWeaponType Pickups_WeaponForModel(int32 model);
int32 Pickups_GetActualPickupIndex(int32 index);
int32 Pickups_GetNewUniquePickupIndex(int32 slot);
void Pickups_PassTime(uint32 time);
bool Pickups_GivePlayerGoodiesWithPickUpMI(int16 modelIndex, int playerIndex);
bool Pickups_TestForPickupsInBubble(CVector pos, float range);
bool Pickups_TryToMerge_WeaponType(CVector pos, eWeaponType weapon, uint8 type, uint32 quantity, bool unused);
void Pickups_CreateSomeMoney(CVector, int);
void Pickups_DetonateMinesHitByGunShot(CVector *vec1, CVector *vec2);
void Pickups_Load(uint8 *buf, uint32 size);
void Pickups_Save(uint8 *buf, uint32 *size);
extern bool Pickups_bPickUpcamActivated;
extern CVehicle * Pickups_pPlayerVehicle;
extern CVector Pickups_StaticCamCoors;
extern uint32 Pickups_StaticCamStartTime;
void Pickups_RemoveAllPickupsOfACertainWeaponGroupWithNoAmmo(eWeaponType);
CPickup *Pickups_FindPickUpForThisObject(CEntity*);
//+ rouz edit (Claude)
extern CPickup Pickups_aPickUps[NUMPICKUPS];
void Pickups_RemoveUnnecessaryPickupsP(const CVector *center, float radius);
//- rouz edit (Claude)
#ifdef __cplusplus
}
// Members that C cannot declare yet (references, default arguments, overloads, C++ class values), with C++ linkage
static inline int32 Pickups_GenerateNewOne(CVector pos, uint32 modelIndex, uint8 type, uint32 quantity, uint32 rate = 0, bool highPriority = false, char* pText = nil) { return Pickups_GenerateNewOneEx(pos, modelIndex, type, quantity, rate, highPriority, pText); } // rouz edit (Claude)
static inline void Pickups_RemoveUnnecessaryPickups(const CVector& center, float radius) { Pickups_RemoveUnnecessaryPickupsP(&center, radius); } // rouz edit (Claude)
#endif
//- rouz edit (Claude)

extern uint16 AmmoForWeapon[WEAPONTYPE_TOTALWEAPONS + 1];
extern uint16 AmmoForWeapon_OnStreet[WEAPONTYPE_TOTALWEAPONS + 1];
extern uint16 CostOfWeapon[WEAPONTYPE_TOTALWEAPONS + 3];

extern int32 CollectPickupBuffer;

enum ePacmanPickupType
{
	PACMAN_NONE,
	PACMAN_SCRAMBLE,
	PACMAN_RACE,
};
#ifndef __cplusplus // rouz edit (Claude)
typedef enum ePacmanPickupType ePacmanPickupType;
#endif // rouz edit (Claude)

//+ rouz edit (Claude)
// Plain data, its empty Update is gone
typedef struct CPacManPickup
{
	CVector m_vecPosn;
	CObject *m_pObject;
	uint8 m_eType;
} CPacManPickup;
//- rouz edit (Claude)

//+ rouz edit (Claude)
// Formerly the static class CPacManPickups, now C globals and functions shared with C
#ifdef __cplusplus
extern "C" {
#endif
extern CVector PacManPickups_LastPickUpCoors;
extern int PacManPickups_PillsEatenInRace;
extern bool PacManPickups_bPMActive;
void PacManPickups_Init(void);
void PacManPickups_Update(void);
void PacManPickups_GeneratePMPickUps(CVector, float, int16, uint8);
void PacManPickups_GeneratePMPickUpsForRace(int32);
void PacManPickups_GenerateOnePMPickUp(CVector);
void PacManPickups_Render(void);
void PacManPickups_StartPacManRace(int32);
void PacManPickups_StartPacManRecord(void);
uint32 PacManPickups_QueryPowerPillsEatenInRace(void);
void PacManPickups_ResetPowerPillsEatenInRace(void);
void PacManPickups_ClearPMPickUps(void);
void PacManPickups_CleanUpPacManStuff(void);
void PacManPickups_StartPacManScramble(CVector, float, int16);
uint32 PacManPickups_QueryPowerPillsCarriedByPlayer(void);
void PacManPickups_ResetPowerPillsCarriedByPlayer(void);
extern CPacManPickup PacManPickups_aPMPickUps[NUMPACMANPICKUPS]; // rouz edit (Claude)
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
