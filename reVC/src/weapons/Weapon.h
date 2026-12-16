//+ rouz edit (ChatGPT)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CColPoint CColPoint;
typedef struct CEntity CEntity;
#endif // rouz edit (Claude)

#include "WeaponType.h"
#include "WeaponData.h"

#define CAR_DRIVEBYAUTOAIMING_MAXDIST (2.5f)
#define DOOMAUTOAIMING_MAXDIST    (9000.0f)

#ifdef __cplusplus // rouz edit (Claude)
class CEntity;
class CPhysical;
class CVehicle;
class CPed;
#endif // rouz edit (Claude)
struct CColPoint;
struct CWeaponInfo;

#ifdef __cplusplus // rouz edit (Claude)
class CWeapon : public CWeaponData
{
public:
	static bool bPhotographHasBeenTaken;
	
	CWeapon() {
		m_bAddRotOffset = false;
	}
	CWeapon(eWeaponType type, int32 ammo);
	
	CWeaponInfo *GetInfo();

	static void InitialiseWeapons(void);
	static void ShutdownWeapons  (void);
	static void UpdateWeapons    (void);
	
	void Initialise(eWeaponType type, int32 ammo);
	void Shutdown();
	
	bool Fire          (CEntity *shooter, CVector *fireSource);
	bool FireFromCar   (CVehicle *shooter, bool left, bool right);
	bool FireMelee     (CEntity *shooter, CVector &fireSource);
	bool FireInstantHit(CEntity *shooter, CVector *fireSource);
	
	static void AddGunFlashBigGuns(CVector start, CVector end);
	void AddGunshell   (CEntity *shooter, CVector const &source, CVector2D const &direction, float size);
	void DoBulletImpact(CEntity *shooter, CEntity *victim, CVector *source, CVector *target, CColPoint *point, CVector2D ahead);
	
	bool FireShotgun   (CEntity *shooter, CVector *fireSource);
	bool FireProjectile(CEntity *shooter, CVector *fireSource, float power);
	
	static void GenerateFlameThrowerParticles(CVector pos, CVector dir);
	
	bool FireAreaEffect       (CEntity *shooter, CVector *fireSource);
	bool LaserScopeDot        (CVector *pOutPos, float *pOutSize);
	bool FireSniper           (CEntity *shooter);
	bool TakePhotograph       (CEntity *shooter);
	bool FireM16_1stPerson    (CEntity *shooter);
	bool FireInstantHitFromCar(CVehicle *shooter, bool left, bool right);
	
	static void DoDoomAiming       (CEntity *shooter, CVector *source,   CVector *target);
	static void DoTankDoomAiming   (CEntity *shooter, CEntity *driver,   CVector *source, CVector *target);
	static void DoDriveByAutoAiming(CEntity *driver,  CVehicle *vehicle, CVector *source, CVector *target);
	
	void Reload(void);
	void Update(int32 audioEntity, CPed *pedToAdjustSound);
	bool IsTypeMelee  (void);
	bool IsType2Handed(void);
	
	static void MakePedsJumpAtShot(CPhysical *shooter, CVector *source, CVector *target);
	
	bool HitsGround(CEntity *holder, CVector *fireSource, CEntity *aimingTo);
	static void BlowUpExplosiveThings(CEntity *thing);
	bool HasWeaponAmmoToBeUsed(void);
	
	static bool IsShotgun(int weapon) { return weapon == WEAPONTYPE_SHOTGUN || weapon == WEAPONTYPE_SPAS12_SHOTGUN || weapon == WEAPONTYPE_STUBBY_SHOTGUN; }

	static bool ProcessLineOfSight(CVector const &point1, CVector const &point2, CColPoint &point, CEntity *&entity, eWeaponType type, CEntity *shooter, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough, bool ignoreSomeObjects);

	static void CheckForShootingVehicleOccupant(CEntity **victim, CColPoint *point, eWeaponType weapon, CVector const& source, CVector const& target);

#ifdef COMPATIBLE_SAVES
	void Save(uint8*& buf);
	void Load(uint8*& buf);
#endif
};
#endif // rouz edit (Claude)
VALIDATE_SIZE(CWeapon, 0x18);

COMMON_EXTERN_C void FireOneInstantHitRound(CVector *source, CVector *target, int32 damage); // rouz edit (Claude)
COMMON_EXTERN_C void Weapon_AddGunFlashBigGuns(const CVector *start, const CVector *end); // rouz edit (Claude)
//- rouz edit (ChatGPT)

//+ rouz edit (Claude)
// C entry points into the static CWeapon operations
#ifdef __cplusplus
extern "C" {
#else
typedef struct CPed CPed; // rouz edit (Claude)
#endif
void Weapon_CheckForShootingVehicleOccupant(CEntity **victim, CColPoint *point, int32 weapon, const CVector *source, const CVector *target);
void Weapon_BlowUpExplosiveThings(CEntity *thing);
void Weapon_Update(CWeaponData *weapon, int32 audioEntity, CPed *pedToAdjustSound); // rouz edit (Claude)
void Weapon_InitialiseWeapons(void); // rouz edit (Claude)
void Weapon_Initialise(CWeaponData *weapon, int32 type, int32 ammo); // rouz edit (Claude)
void Weapon_DoTankDoomAiming(CEntity *shooter, CEntity *driver, CVector *source, CVector *target); // rouz edit (Claude)
void Weapon_ShutdownWeapons(void); // rouz edit (Claude)
void Weapon_UpdateWeapons(void); // rouz edit (Claude)
bool Weapon_IsTypeMelee(CWeaponData *weapon); // rouz edit (Claude)
bool Weapon_FireFromCar(CWeaponData *weapon, CEntity *shooter, bool left, bool right); // rouz edit (Claude)
bool Weapon_Fire(CWeaponData *weapon, CEntity *shooter, CVector *fireSource); // rouz edit (Claude)
bool Weapon_LaserScopeDot(CWeaponData *weapon, CVector *pOutPos, float *pOutSize); // rouz edit (Claude)
void Weapon_FireTempInstantHitWithShell(int32 type, int32 ammo, CEntity *shooter, CVector *source, float dirX, float dirY, float shellSize); // rouz edit (Claude)
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
