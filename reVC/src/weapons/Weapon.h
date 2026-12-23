//+ rouz edit (ChatGPT)
#pragma once
typedef struct CColPoint CColPoint;
typedef struct CEntity CEntity;

#include "WeaponType.h"
#include "WeaponData.h"
#include "WeaponLogic.h" // rouz edit (Claude)

#define CAR_DRIVEBYAUTOAIMING_MAXDIST (2.5f)
#define DOOMAUTOAIMING_MAXDIST    (9000.0f)

struct CColPoint;
struct CWeaponInfo;

//+ rouz edit (Claude)
// The weapon operations, implemented in C on CWeaponData
typedef struct CPed CPed;
typedef struct CPhysical CPhysical;
typedef struct CVehicle CVehicle;
typedef struct CWeaponInfo CWeaponInfo;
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

//- rouz edit (Claude)
//- rouz edit (ChatGPT)
