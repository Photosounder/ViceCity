//+ rouz edit (ChatGPT)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CColPoint CColPoint;
typedef struct CEntity CEntity;
#endif // rouz edit (Claude)

#include "WeaponType.h"
#include "WeaponData.h"
#include "WeaponLogic.h" // rouz edit (Claude)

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

//+ rouz edit (Claude)
// The weapon operations, implemented in C on CWeaponData
#ifdef __cplusplus
extern "C" {
#else
typedef struct CPed CPed;
typedef struct CPhysical CPhysical;
typedef struct CVehicle CVehicle;
typedef struct CWeaponInfo CWeaponInfo;
#endif
extern bool Weapon_bPhotographHasBeenTaken;
struct CWeaponInfo *Weapon_GetInfo(CWeaponData *w);
void Weapon_InitialiseWeapons(void);
void Weapon_ShutdownWeapons(void);
void Weapon_UpdateWeapons(void);
void Weapon_Initialise(CWeaponData *w, int32 type, int32 ammo);
void Weapon_Shutdown(CWeaponData *w);
bool Weapon_Fire(CWeaponData *w, CEntity *shooter, CVector *fireSource);
bool Weapon_FireFromCar(CWeaponData *w, CEntity *shooter, bool left, bool right);
bool Weapon_FireMelee(CWeaponData *w, CEntity *shooter, CVector *fireSource);
bool Weapon_FireInstantHit(CWeaponData *w, CEntity *shooter, CVector *fireSource);
void Weapon_AddGunFlashBigGuns(const CVector *start, const CVector *end);
void Weapon_AddGunshell(CWeaponData *w, CEntity *shooter, CVector source, CVector2D direction, float size);
void Weapon_DoBulletImpact(CWeaponData *w, CEntity *shooter, CEntity *victim, CVector *source, CVector *target, CColPoint *point, CVector2D ahead);
bool Weapon_FireShotgun(CWeaponData *w, CEntity *shooter, CVector *fireSource);
bool Weapon_FireProjectile(CWeaponData *w, CEntity *shooter, CVector *fireSource, float power);
void Weapon_GenerateFlameThrowerParticles(CVector pos, CVector dir);
bool Weapon_FireAreaEffect(CWeaponData *w, CEntity *shooter, CVector *fireSource);
bool Weapon_LaserScopeDot(CWeaponData *w, CVector *pOutPos, float *pOutSize);
bool Weapon_FireSniper(CWeaponData *w, CEntity *shooter);
bool Weapon_TakePhotograph(CWeaponData *w, CEntity *shooter);
bool Weapon_FireM16_1stPerson(CWeaponData *w, CEntity *shooter);
bool Weapon_FireInstantHitFromCar(CWeaponData *w, CVehicle *shooter, bool left, bool right);
void Weapon_DoDoomAiming(CEntity *shooter, CVector *source, CVector *target);
void Weapon_DoTankDoomAiming(CEntity *shooter, CEntity *driver, CVector *source, CVector *target);
void Weapon_DoDriveByAutoAiming(CEntity *driver, CVehicle *vehicle, CVector *source, CVector *target);
void Weapon_ReloadWeapon(CWeaponData *w);
void Weapon_Update(CWeaponData *w, int32 audioEntity, CPed *pedToAdjustSound);
bool Weapon_IsTypeMelee(CWeaponData *w);
void Weapon_MakePedsJumpAtShot(CPhysical *shooter, CVector *source, CVector *target);
bool Weapon_HitsGround(CWeaponData *w, CEntity *holder, CVector *fireSource, CEntity *aimingTo);
void Weapon_BlowUpExplosiveThings(CEntity *thing);
bool Weapon_IsShotgun(int weapon);
bool Weapon_ProcessLineOfSight(const CVector *point1, const CVector *point2, CColPoint *point, CEntity **entity, int32 type, CEntity *shooter, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough, bool ignoreSomeObjects);
void Weapon_CheckForShootingVehicleOccupant(CEntity **victim, CColPoint *point, int32 weapon, const CVector *source, const CVector *target);
void Weapon_FireTempInstantHitWithShell(int32 type, int32 ammo, CEntity *shooter, CVector *source, float dirX, float dirY, float shellSize);
void Weapon_Save(CWeaponData *w, uint8 **buf);
void Weapon_Load(CWeaponData *w, uint8 **buf);
void FireOneInstantHitRound(CVector *source, CVector *target, int32 damage);
bool Ped_IsPedDoingDriveByShooting(CPed *ped);
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
// The C++ face of a weapon slot, forwarding to the C operations
class CWeapon : public CWeaponData
{
public:
	CWeapon() {
		m_bAddRotOffset = false;
	}
	CWeapon(eWeaponType type, int32 ammo) {
		Weapon_Initialise(this, type, ammo);
		m_bAddRotOffset = false;
	}

	CWeaponInfo *GetInfo() { return Weapon_GetInfo(this); }

	static void InitialiseWeapons(void) { Weapon_InitialiseWeapons(); }
	static void ShutdownWeapons(void) { Weapon_ShutdownWeapons(); }
	static void UpdateWeapons(void) { Weapon_UpdateWeapons(); }

	void Initialise(eWeaponType type, int32 ammo) { Weapon_Initialise(this, type, ammo); }
	void Shutdown() { Weapon_Shutdown(this); }

	bool Fire(CEntity *shooter, CVector *fireSource) { return Weapon_Fire(this, shooter, fireSource); }
	bool FireFromCar(CVehicle *shooter, bool left, bool right) { return Weapon_FireFromCar(this, (CEntity*)shooter, left, right); }
	bool FireInstantHit(CEntity *shooter, CVector *fireSource) { return Weapon_FireInstantHit(this, shooter, fireSource); }
	bool FireProjectile(CEntity *shooter, CVector *fireSource, float power) { return Weapon_FireProjectile(this, shooter, fireSource, power); }
	void AddGunshell(CEntity *shooter, CVector const &source, CVector2D const &direction, float size) { Weapon_AddGunshell(this, shooter, source, direction, size); }
	bool LaserScopeDot(CVector *pOutPos, float *pOutSize) { return Weapon_LaserScopeDot(this, pOutPos, pOutSize); }

	static void DoTankDoomAiming(CEntity *shooter, CEntity *driver, CVector *source, CVector *target) { Weapon_DoTankDoomAiming(shooter, driver, source, target); }

	void Reload(void) { Weapon_ReloadWeapon(this); }
	void Update(int32 audioEntity, CPed *pedToAdjustSound) { Weapon_Update(this, audioEntity, pedToAdjustSound); }
	bool IsTypeMelee(void) { return Weapon_IsTypeMelee(this); }
	bool IsType2Handed(void) { return Weapon_IsType2Handed(m_eWeaponType); }
	bool HasWeaponAmmoToBeUsed(void) { return Weapon_HasWeaponAmmoToBeUsed(this); }

	static bool IsShotgun(int weapon) { return Weapon_IsShotgun(weapon); }

#ifdef COMPATIBLE_SAVES
	void Save(uint8*& buf) { Weapon_Save(this, &buf); }
	void Load(uint8*& buf) { Weapon_Load(this, &buf); }
#endif
};
VALIDATE_SIZE(CWeapon, 0x18);
#endif
//- rouz edit (Claude)
//- rouz edit (ChatGPT)
