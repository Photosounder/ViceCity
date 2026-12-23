//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#include "common.h"
//+ rouz edit (Claude)
// Pickups, in C
#include <string.h>
#include "main.h"
#include "Camera.h"
#include "Coronas.h"
#include "Darkel.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "ObjectLayout.h"
#include "ObjectState.h"
#include "Explosion.h"
#include "Font.h"
#include "Garages.h"
#include "General.h"
#include "ModelIndices.h"
#include "ModelRegistry.h"
#include "BaseModelInfo.h"
#include "WeaponModelInfo.h"
#include "Object.h"
#include "Pad.h"
#include "Pickups.h"
#include "PickupLogic.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "PlayerInfo.h"
#include "Vehicle.h"
#include "Wanted.h"
#include "Weapon.h"
#include "WeaponLogic.h"
#include "ColBox.h"
#include "WeaponInfo.h"
#include "DMAudio.h"
#include "Fire.h"
#include "PointLights.h"
#include "Pools.h"
#include "Replay.h"
#include "SaveBuf.h"
#include "Script.h"
#include "Shadows.h"
#include "SpecialFX.h"
#include "Sprite.h"
#include "Text.h"
#include "Timer.h"
#include "WaterLevel.h"
#include "World.h"
#include "Hud.h"
#include "Messages.h"
#include "Streaming.h"
#include "Collision.h"
#include "CollisionTests.h"
#include "CollisionVector.h"
#include "MatrixMath.h"
#include "VectorMath.h"
#ifdef MONEY_MESSAGES
#include "MoneyMessages.h"
#endif

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define PLAYER(e) ((CPlayerPedData*)((CPedStruct*)ENTCHK(e, ENTCHK_PLAYER) + 1)) // rouz edit (Claude)
#define OBJ(e) (&((CObjectStruct*)ENTCHK(e, ENTCHK_OBJ))->object) // rouz edit (Claude)
// The position of a pickup as a vector
#define PUPOS(p) (*(CVector*)&(p)->m_vecPos)

// The world position of an entity
static CVector
EntityPos(void *e)
{
	CMatrix *m = MAT(e);
	CVector r = { m->px, m->py, m->pz };
	return r;
}

// Moves an entity, as CPlaceable::SetPosition
static void
SetEntityPos(void *e, CVector v)
{
	CMatrix *m = MAT(e);
	m->px = v.x;
	m->py = v.y;
	m->pz = v.z;
}

// Makes a vector
static CVector
Vec3(float x, float y, float z)
{
	CVector r = { x, y, z };
	return r;
}

// The distance between two points
static float
Dist3(CVector a, CVector b)
{
	return sqrtf((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z));
}

// The distance between two points on the ground
static float
Dist2(CVector a, CVector b)
{
	return sqrtf((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y));
}

// The position of the player, as FindPlayerCoors
static CVector
PlayerCoors(void)
{
	CVector v;
	PlayerInfo_GetPlayerCoors(&v);
	return v;
}

// The weapon type a weapon model stores in its third atomic
static eWeaponType
WeaponOfModel(int32 mi)
{
	return (eWeaponType)(uintptr)((WeaponModelInfoC*)ModelRegistry_Get(mi))->simple.simple.m_atomics[2];
}

// Transforms a point by a matrix, as CMatrix * CVector
static CVector
MatTimesVec(const CMatrix *m, CVector v)
{
	VectorMath3 in = { v.x, v.y, v.z };
	VectorMath3 r = VectorMath_MatrixTimesVector(m->f, in);
	return Vec3(r.x, r.y, r.z);
}

// The collision model of an entity, as CEntity::GetColModel
static CColModel *
EntityColModel(void *e)
{
	return (CColModel*)((CBaseModelInfoData*)ModelRegistry_Get(ENT(e)->m_modelIndex))->m_colModel;
}

// Destroys an object of the object pool and gives its slot back
static void
DeleteObject(CObject *object)
{
	Entity_DestructEntity((CEntity*)object);
	CPool_Delete(Pools_GetObjectPool(), object);
}

static void Pickup_GetRidOfObjects(CPickupData *self);
//- rouz edit (Claude)

#ifdef COMPATIBLE_SAVES
#define PICKUPS_SAVE_SIZE 0x4440
#else
#define PICKUPS_SAVE_SIZE sizeof(Pickups_aPickUps)
#endif

CPickup Pickups_aPickUps[NUMPICKUPS];
int16 Pickups_NumMessages;
int32 Pickups_aPickUpsCollected[NUMCOLLECTEDPICKUPS];
int16 Pickups_CollectedPickUpIndex;

int32 Pickups_PlayerOnWeaponPickup;
int32 CollectPickupBuffer;

// unused
bool Pickups_bPickUpcamActivated;
CVehicle *Pickups_pPlayerVehicle;
CVector Pickups_StaticCamCoors;
uint32 Pickups_StaticCamStartTime;

tPickupMessage Pickups_aMessages[NUMPICKUPMESSAGES];

uint16 AmmoForWeapon[WEAPONTYPE_TOTALWEAPONS + 1] = { 0,  1,  1,  1,   1,   1,   1,   1,   1,   1,  1,  1, 8,   8,   8,    8, 8,   68, 24,
													 32, 28, 20, 200, 120, 120, 120, 120, 120, 40, 28, 8, 300, 200, 1000, 1, 400, 36, 0 };

uint16 AmmoForWeapon_OnStreet[WEAPONTYPE_TOTALWEAPONS + 1] = { 0,  1,  1,  1,   1,  1,  1,  1,  1,  1,  1,  1, 4,   4,   4,   4, 4,   34, 12,
															  16, 14, 10, 100, 60, 60, 60, 60, 60, 20, 14, 4, 150, 100, 500, 1, 400, 36, 0 };

uint16 CostOfWeapon[WEAPONTYPE_TOTALWEAPONS + 3] = { 0,     10,    10,   10,   10,   10,    10,   10,    10,  10,  10,  10,   1000, 1000,
													1000,  500,   8000, 250,  400,  1200,  1250, 1250,  800, 800, 650, 1200, 5000, 400,
													10000, 10000, 8000, 8000, 8000, 10000, 1000, 11000, 500, 20,  10,  0 };

static struct
{
	uint8 r,g,b;
	float unk;
} aPickupColors[] = {
	{ 128, 128, 128, 1.0f },
	{ 128, 128, 128, 1.0f },
	{ 97, 194, 247, 1.0f },
	{ 97, 194, 247, 1.0f },
	{ 97, 194, 247, 1.0f },
	{ 97, 194, 247, 1.0f },
	{ 97, 194, 247, 1.0f },
	{ 97, 194, 247, 1.0f },
	{ 97, 194, 247, 1.0f },
	{ 97, 194, 247, 1.0f },
	{ 97, 194, 247, 1.0f },
	{ 97, 194, 247, 1.0f },
	{ 27, 89, 130, 1.0f },
	{ 27, 89, 130, 1.0f },
	{ 27, 89, 130, 1.0f },
	{ 27, 89, 130, 1.0f },
	{ 27, 89, 130, 1.0f },
	{ 149, 194, 24, 1.0f },
	{ 149, 194, 24, 1.0f },
	{ 45, 155, 90, 1.0f },
	{ 45, 155, 90, 1.0f },
	{ 45, 155, 90, 1.0f },
	{ 255, 227, 79, 1.0f },
	{ 255, 227, 79, 1.0f },
	{ 255, 227, 79, 1.0f },
	{ 255, 227, 79, 1.0f },
	{ 254, 137, 0, 1.0f },
	{ 254, 137, 0, 1.0f },
	{ 249, 131, 215, 1.0f },
	{ 249, 131, 215, 1.0f },
	{ 164, 40, 178, 1.0f },
	{ 164, 40, 178, 1.0f },
	{ 164, 40, 178, 1.0f },
	{ 164, 40, 178, 1.0f },
	{ 69, 69, 69, 1.0f },
	{ 69, 69, 69, 1.0f },
	{ 69, 69, 69, 1.0f },
	{ 255, 100, 100, 1.0f },
	{ 128, 255, 128, 1.0f },
	{ 100, 100, 255, 1.0f },
	{ 255, 255, 100, 1.0f },
	{ 255, 100, 100, 1.0f },
	{ 100, 255, 100, 1.0f },
	{ 255, 255, 255, 1.0f }
};


void
ModifyStringLabelForControlSetting(char *str)
{
	int len = (int)strlen(str);
	if (len <= 2)
		return;

	if (str[len - 2] != '_')
		return;

	switch (*Pad_GetModePtr(Pad_GetPad(0))) {
		case 0:
		case 1:
			str[len - 1] = 'L';
			break;
		case 2:
			str[len - 1] = 'T';
			break;
		case 3:
			str[len - 1] = 'C';
			break;
		default:
			return;
	}
}

static void
Pickup_ExtractAmmoFromPickup(CPickupData *self, CPlayerPed *player)
{
	eWeaponType weaponType = Pickups_WeaponForModel(ENT(self->m_pObject)->m_modelIndex);
	
	if (self->m_eType == PICKUP_IN_SHOP || !WeaponInfo_IsWeaponSlotAmmoMergeable(WeaponInfo_GetWeaponInfo(weaponType)->m_nWeaponSlot))
		return;

	uint32 ammo = self->m_nQuantity;
	if (ammo == 0) {
		if (!self->m_bWasAmmoCollected)
			ammo = AmmoForWeapon_OnStreet[weaponType];
		else
			goto removeAmmo;
	}
	Ped_GrantAmmo((CPed*)player, weaponType, ammo);
	DMAudio_PlayOneShot(PHYS(player)->m_audioEntityId, SOUND_WEAPON_RELOAD, weaponType); // BUG? weapon type as volume, wtf?
removeAmmo:
	self->m_nQuantity = 0;
	self->m_bWasAmmoCollected = true;
}

static void
Pickup_Remove(CPickupData *self)
{
	Pickup_GetRidOfObjects(self);
	self->m_bRemoved = true;
	self->m_eType = PICKUP_NONE;
}

static CObject *
Pickup_GiveUsAPickUpObject(CPickupData *self, CObject **ppObject, CObject **ppExtraObject, int32 handle, int32 extraHandle)
{
	// The objects are written back through the pointers on return, as the C++ references did
	CObject *object, *extraObject;
	object = extraObject = nil;

	int32 modelId = -1;
	if (((CBaseModelInfoData*)ModelRegistry_Get(self->m_eModelIndex))->m_type == MITYPE_WEAPON) { // rouz edit (ChatGPT)
		CWeaponInfo *weaponInfo = WeaponInfo_GetWeaponInfo(WeaponOfModel(self->m_eModelIndex)); // rouz edit (ChatGPT)
		modelId = weaponInfo->m_nModelId;
		if (modelId == self->m_eModelIndex)
			modelId = weaponInfo->m_nModel2Id;
	}

	if (handle >= 0) {
		Pools_MakeSureSlotInObjectPoolIsEmpty(handle);
		if (extraHandle >= 0)
			Pools_MakeSureSlotInObjectPoolIsEmpty(extraHandle);
		if (object == nil) {
			// Allocate the handled pickup object without invoking C++ new.
						// Access raw storage through the C store or pool API
			object = ((CObject*)CPool_NewAt(Pools_GetObjectPool(), handle));
						assert(object);
			Object_ConstructModelInSlot(object, self->m_eModelIndex, false);
		}

		if (extraHandle >= 0 && modelId != -1 && extraObject == nil) {
			// Allocate the handled extra pickup object without invoking C++ new.
						// Access raw storage through the C store or pool API
			extraObject = ((CObject*)CPool_NewAt(Pools_GetObjectPool(), extraHandle));
						assert(extraObject);
			Object_ConstructModelInSlot(extraObject, modelId, false);
		}
	} else {
		// Allocate the pickup object without invoking C++ new.
		CObjectPool *objectPool = Pools_GetObjectPool();
				// Access raw storage through the C store or pool API
		object = ((CObject*)CPool_New(objectPool));
		#ifdef FIX_BUGS
		if (!object) {
						// Access raw storage through the C store or pool API
			for (int32 i = 0; i < CPool_GetSize(objectPool); i++) {
				// Access raw storage through the C store or pool API
				CObject *existing = ((CObject*)CPool_GetSlot(objectPool, i));
							if (existing && OBJ(existing)->ObjectCreatedBy == TEMP_OBJECT) {
										// Access raw storage through the C store or pool API
					int32 tempHandle = CPool_GetIndex(objectPool, existing);
										World_Remove((CEntity*)existing);
					Entity_DestructEntity((CEntity*)existing);
										// Access raw storage through the C store or pool API
					CPool_Delete(objectPool, existing);
					object = ((CObject*)CPool_NewAt(objectPool, tempHandle));
										break;
				}
			}
		}
		if (object)
#endif
			Object_ConstructModelInSlot(object, self->m_eModelIndex, false);
		if (modelId != -1) {
			// Allocate the extra pickup object without invoking C++ new.
						// Access raw storage through the C store or pool API
			extraObject = ((CObject*)CPool_New(objectPool));
			#ifdef FIX_BUGS
			if (!extraObject) {
								// Access raw storage through the C store or pool API
				for (int32 i = 0; i < CPool_GetSize(objectPool); i++) {
					// Access raw storage through the C store or pool API
					CObject *existing = ((CObject*)CPool_GetSlot(objectPool, i));
									if (existing && OBJ(existing)->ObjectCreatedBy == TEMP_OBJECT) {
												// Access raw storage through the C store or pool API
						int32 tempHandle = CPool_GetIndex(objectPool, existing);
												World_Remove((CEntity*)existing);
						Entity_DestructEntity((CEntity*)existing);
												// Access raw storage through the C store or pool API
						CPool_Delete(objectPool, existing);
						extraObject = ((CObject*)CPool_NewAt(objectPool, tempHandle));
												break;
					}
				}
			}
			if (extraObject)
#endif
				Object_ConstructModelInSlot(extraObject, modelId, false);
		}
	}

	if (object == nil) {
		*ppObject = object;
		*ppExtraObject = extraObject;
		return nil;
	}
	OBJ(object)->ObjectCreatedBy = MISSION_OBJECT;
	SetEntityPos(object, PUPOS(self));
	Placeable_SetOrientation(Entity_GetPlaceable((CEntity*)object), 0.0f, 0.0f, -HALFPI);
	Matrix_UpdateRW(MAT(object));
	Entity_UpdateRwFrame((CEntity*)object);

	PHYS(object)->bAffectedByGravity = false;
	ENT(object)->bExplosionProof = true;
	ENT(object)->bUsesCollision = false;
	OBJ(object)->bIsPickup = true;
	OBJ(object)->bAmmoCollected = self->m_bWasAmmoCollected;
	ENT(object)->bHasPreRenderEffects = true;

	if (extraObject) {
		OBJ(extraObject)->ObjectCreatedBy = MISSION_OBJECT;
		SetEntityPos(extraObject, PUPOS(self));
		Placeable_SetOrientation(Entity_GetPlaceable((CEntity*)extraObject), 0.0f, 0.0f, -HALFPI);
		Matrix_UpdateRW(MAT(extraObject));
		Entity_UpdateRwFrame((CEntity*)extraObject);

		PHYS(extraObject)->bAffectedByGravity = false;
		ENT(extraObject)->bExplosionProof = true;
		ENT(extraObject)->bUsesCollision = false;
		OBJ(extraObject)->bIsPickup = true;
		OBJ(extraObject)->bAmmoCollected = true;
		ENT(extraObject)->bHasPreRenderEffects = true;
		OBJ(extraObject)->m_nBonusValue = 0;
		OBJ(extraObject)->bPickupObjWithMessage = false;
		OBJ(extraObject)->bOutOfStock = false;
	}

	OBJ(object)->m_nBonusValue = (self->m_eModelIndex == MI_PICKUP_BONUS || self->m_eModelIndex == MI_PICKUP_CLOTHES) ? self->m_nQuantity : 0;

	switch (self->m_eType)
	{
	case PICKUP_IN_SHOP:
		OBJ(object)->bPickupObjWithMessage = true;
		OBJ(object)->bOutOfStock = false;
		if (self->m_eModelIndex == MI_PICKUP_HEALTH || self->m_eModelIndex == MI_PICKUP_ADRENALINE)
			OBJ(object)->m_nCostValue = 0;
		else
			OBJ(object)->m_nCostValue = CostOfWeapon[Pickups_WeaponForModel(self->m_eModelIndex)];
		break;
	case PICKUP_ON_STREET:
	case PICKUP_ONCE:
	case PICKUP_ONCE_TIMEOUT:
	case PICKUP_COLLECTABLE1:
	case PICKUP_MONEY:
	case PICKUP_MINE_INACTIVE:
	case PICKUP_MINE_ARMED:
	case PICKUP_NAUTICAL_MINE_INACTIVE:
	case PICKUP_NAUTICAL_MINE_ARMED:
	case PICKUP_FLOATINGPACKAGE:
	case PICKUP_ON_STREET_SLOW:
		OBJ(object)->bPickupObjWithMessage = false;
		OBJ(object)->bOutOfStock = false;
		break;
	case PICKUP_IN_SHOP_OUT_OF_STOCK:
		OBJ(object)->bPickupObjWithMessage = false;
		OBJ(object)->bOutOfStock = true;
		ENT(object)->bRenderScorched = true;
		break;
	case PICKUP_FLOATINGPACKAGE_FLOATING:
	default:
		break;
	}
	*ppObject = object;
	*ppExtraObject = extraObject;
	return object;
}

static bool
Pickup_CanBePickedUp(CPickupData *self, CPlayerPed *player, int playerId)
{
	assert(self->m_pObject != nil);
	bool cannotBePickedUp =
		(ENT(self->m_pObject)->m_modelIndex == MI_PICKUP_BODYARMOUR && PED(player)->m_fArmour > World_Players[playerId].m_nMaxArmour - 0.2f)
		|| (ENT(self->m_pObject)->m_modelIndex == MI_PICKUP_HEALTH && PED(player)->m_fHealth > World_Players[playerId].m_nMaxHealth - 0.2f)
		|| (ENT(self->m_pObject)->m_modelIndex == MI_PICKUP_BRIBE && Wanted_GetWantedLevel(PLAYER(player)->m_pWanted) == 0)
		|| (ENT(self->m_pObject)->m_modelIndex == MI_PICKUP_KILLFRENZY && (TheScripts_IsPlayerOnAMission() || Darkel_FrenzyOnGoing() || !Game_nastyGame))
		|| (self->m_eType == PICKUP_ASSET_REVENUE && self->m_fRevenue < 10.0f);
	return !cannotBePickedUp;
}

static bool
Pickup_Update(CPickupData *self, CPlayerPed *player, CVehicle *vehicle, int playerId)
{
	bool result = false;
	float waterLevel;

	if (self->m_pObject) {
		SetEntityPos(self->m_pObject, PUPOS(self));
		if (self->m_pExtraObject)
			SetEntityPos(self->m_pExtraObject, PUPOS(self));
	}
	if (self->m_eType == PICKUP_ASSET_REVENUE) {
		uint32 timePassed = (*Timer_GetTimeInMilliseconds()) - self->m_nTimer;
		self->m_nTimer = (*Timer_GetTimeInMilliseconds());

		if (Dist3(PlayerCoors(), PUPOS(self)) > 10.0f)
			self->m_fRevenue += (float)(timePassed * self->m_nMoneySpeed) / SQR(1200.0f);

		self->m_fRevenue = General_MinFloat(self->m_fRevenue, (float)self->m_nQuantity);

		OBJ(self->m_pObject)->m_nCostValue = self->m_fRevenue < 10 ? 0 : self->m_fRevenue;
	}

	if (self->m_bRemoved) {
		if ((*Timer_GetTimeInMilliseconds()) > self->m_nTimer) {
			// respawn pickup if we're far enough
			float dist = (PlayerCoors().x - self->m_vecPos.x) * (PlayerCoors().x - self->m_vecPos.x) + (PlayerCoors().y - self->m_vecPos.y) * (PlayerCoors().y - self->m_vecPos.y);
			if (dist > 100.0f || self->m_eType == PICKUP_IN_SHOP && dist > 2.4f) {
				self->m_pObject = Pickup_GiveUsAPickUpObject(self, &self->m_pObject, &self->m_pExtraObject, -1, -1);
				if (self->m_pObject) {
					World_Add((CEntity*)self->m_pObject);
					self->m_bRemoved = false;
				}
			}
		}
		return false;
	}

	if (!self->m_pObject) {
		Pickup_GiveUsAPickUpObject(self, &self->m_pObject, &self->m_pExtraObject, -1, -1);
		if (self->m_pObject)
			World_Add((CEntity*)self->m_pObject);
		if (self->m_pExtraObject)
			World_Add((CEntity*)self->m_pExtraObject);
	}

	if (!self->m_pObject) return false;

	if (!(self->m_eType >= PICKUP_MINE_INACTIVE && self->m_eType <= PICKUP_FLOATINGPACKAGE_FLOATING)) {
		// let's check if we touched the pickup
		bool isPickupTouched = false;
		if (ENT(self->m_pObject)->m_modelIndex == MI_PICKUP_BRIBE) {
			if (vehicle != nil) {
				if (Vehicle_IsSphereTouchingVehicle(vehicle, EntityPos(self->m_pObject).x, EntityPos(self->m_pObject).y, EntityPos(self->m_pObject).z, 2.0f))
					isPickupTouched = true;
			}
			else {
				// Delegate the touch test of the player on foot to the C implementation
				if (Pickups_OnFootTouches(EntityPos(player).x, EntityPos(player).y, EntityPos(player).z, EntityPos(self->m_pObject).x, EntityPos(self->m_pObject).y, EntityPos(self->m_pObject).z))
					isPickupTouched = true;
			}
		} else if (ENT(self->m_pObject)->m_modelIndex == MI_PICKUP_CAMERA) {
			if (vehicle != nil && Vehicle_IsSphereTouchingVehicle(vehicle, EntityPos(self->m_pObject).x, EntityPos(self->m_pObject).y, EntityPos(self->m_pObject).z, 2.0f)) {
				isPickupTouched = true;
			}
		} else if (vehicle == nil) {
			// Delegate the touch test of the player on foot to the C implementation
			if (Pickups_OnFootTouches(EntityPos(player).x, EntityPos(player).y, EntityPos(player).z, EntityPos(self->m_pObject).x, EntityPos(self->m_pObject).y, EntityPos(self->m_pObject).z))
				isPickupTouched = true;
		}

		if (isPickupTouched) {
			eWeaponType weaponType = Pickups_WeaponForModel(ENT(self->m_pObject)->m_modelIndex);
			if (weaponType < WEAPONTYPE_TOTALWEAPONS && Darkel_FrenzyOnGoing()) {
				isPickupTouched = false;
				self->m_bWasControlMessageShown = false;
			} else if (weaponType < WEAPONTYPE_TOTALWEAPONS && weaponType != WEAPONTYPE_UNARMED) {
				uint32 slot = WeaponInfo_GetWeaponInfo(weaponType)->m_nWeaponSlot;
				eWeaponType plrWeaponSlot = PED(FindPlayerPed())->m_weapons[slot].m_eWeaponType;
				if (plrWeaponSlot != weaponType) {
					if (Streaming_modelInfo[ENT(self->m_pObject)->m_modelIndex].m_loadState == STREAMSTATE_LOADED) { // rouz edit (ChatGPT)
						if (plrWeaponSlot == WEAPONTYPE_UNARMED || (PED(FindPlayerPed())->m_weapons[slot].m_nAmmoTotal == 0 && !WeaponInfo_IsWeaponSlotAmmoMergeable(slot))) {
							if ((*Timer_GetTimeInMilliseconds()) - PLAYER(FindPlayerPed())->m_nPadDownPressedInMilliseconds < 1500) {
								Pickups_PlayerOnWeaponPickup = 6;
								isPickupTouched = false;
							}
						} else {
							Pickups_PlayerOnWeaponPickup = 6;
							if (WeaponInfo_IsWeaponSlotAmmoMergeable(slot)) {
								if (self->m_eType == PICKUP_ONCE_TIMEOUT || self->m_eType == PICKUP_ONCE || self->m_eType == PICKUP_ON_STREET) {
									Pickup_ExtractAmmoFromPickup(self, player);
									Weapon_Reload(&PED(FindPlayerPed())->m_weapons[slot], WeaponInfo_GetWeaponInfo(PED(FindPlayerPed())->m_weapons[slot].m_eWeaponType)->m_nAmountofAmmunition);
								}
							}
							if (!self->m_bWasControlMessageShown) {
								switch (*Pad_GetModePtr(Pad_GetPad(0)))
								{
								case 0:
								case 1:
									Hud_SetHelpMessageEx(Text_Get(&TheText,"PU_CF1"), false, false);
									break;
								case 2:
									Hud_SetHelpMessageEx(Text_Get(&TheText,"PU_CF3"), false, false);
									break;
								case 3:
									Hud_SetHelpMessageEx(Text_Get(&TheText,"PU_CF4"), false, false);
									break;
								default:
									break;
								}
								self->m_bWasControlMessageShown = true;
							}
							if (CollectPickupBuffer == 0)
								isPickupTouched = false;
							if ((*Timer_GetTimeInMilliseconds()) - PLAYER(FindPlayerPed())->m_nPadDownPressedInMilliseconds < 1500)
								isPickupTouched = false;
						}
					} else
						isPickupTouched = false;
				}
			}
		} else
			self->m_bWasControlMessageShown = false;

		// if we didn't then we've got nothing to do
		if (isPickupTouched && Pickup_CanBePickedUp(self, player, playerId)) {
			if (ENT(self->m_pObject)->m_modelIndex != MI_PICKUP_PROPERTY && ENT(self->m_pObject)->m_modelIndex != MI_PICKUP_PROPERTY_FORSALE)
				Pad_StartShake(Pad_GetPad(0), 120, 100);

			eWeaponType weaponType = Pickups_WeaponForModel(ENT(self->m_pObject)->m_modelIndex);
			switch (self->m_eType)
			{
			case PICKUP_IN_SHOP:
				if (World_Players[playerId].m_nMoney < CostOfWeapon[weaponType])
					Garages_TriggerMessage("PU_MONY", -1, 6000, -1);
				else {
					World_Players[playerId].m_nMoney -= CostOfWeapon[weaponType];
					if (!Pickups_GivePlayerGoodiesWithPickUpMI(ENT(self->m_pObject)->m_modelIndex, playerId)) {
						if (!PlayerPed_DoesPlayerWantNewWeapon(player, weaponType, false))
							break; 
						Ped_GiveWeapon((CPed*)player, weaponType, AmmoForWeapon[weaponType], true);
						*PlayerPed_GetSelectedWepSlotPtr(player) = Ped_GetWeaponSlot((CPed*)player, weaponType);
						DMAudio_PlayFrontEndSound(SOUND_PICKUP_WEAPON_BOUGHT, ENT(self->m_pObject)->m_modelIndex - MI_GRENADE);
					}
					result = true;
					Pickup_Remove(self);
				}
				break;
			case PICKUP_ON_STREET:
			case PICKUP_ON_STREET_SLOW:
				if (!Pickups_GivePlayerGoodiesWithPickUpMI(ENT(self->m_pObject)->m_modelIndex, playerId)) {
					if (!PlayerPed_DoesPlayerWantNewWeapon(player, weaponType, false))
						break;
					if (weaponType != WEAPONTYPE_UNARMED) {
						Ped_GiveWeapon((CPed*)player, weaponType, self->m_nQuantity != 0 ? self->m_nQuantity : (self->m_bWasAmmoCollected ? 0 : AmmoForWeapon_OnStreet[weaponType]), true);

						if (*PlayerPed_GetSelectedWepSlotPtr(player) == Ped_GetWeaponSlot((CPed*)player, WEAPONTYPE_UNARMED)) 
							*PlayerPed_GetSelectedWepSlotPtr(player) = Ped_GetWeaponSlot((CPed*)player, weaponType);

						DMAudio_PlayFrontEndSound(SOUND_PICKUP_WEAPON, ENT(self->m_pObject)->m_modelIndex - MI_GRENADE);
					} else if (ENT(self->m_pObject)->m_modelIndex == MI_PICKUP_CAMERA && vehicle != nil) {
						DMAudio_PlayFrontEndSound(SOUND_PICKUP_BONUS, 0);
						Pickups_bPickUpcamActivated = true;
						Pickups_pPlayerVehicle = FindPlayerVehicle();
						Pickups_StaticCamCoors = EntityPos(self->m_pObject);
						Pickups_StaticCamStartTime = (*Timer_GetTimeInMilliseconds());
					}
				}
				if (self->m_eType == PICKUP_ON_STREET)
					self->m_nTimer = (*Timer_GetTimeInMilliseconds()) + 30000;
				else if (self->m_eType == PICKUP_ON_STREET_SLOW) {
					if (MI_PICKUP_BRIBE == ENT(self->m_pObject)->m_modelIndex)
						self->m_nTimer = (*Timer_GetTimeInMilliseconds()) + 300000;
					else
						self->m_nTimer = (*Timer_GetTimeInMilliseconds()) + 720000;
				}

				result = true;
				Pickup_GetRidOfObjects(self);
				self->m_bRemoved = true;
				break;
			case PICKUP_ONCE:
			case PICKUP_ONCE_TIMEOUT:
			case PICKUP_ONCE_TIMEOUT_SLOW:
				if (!Pickups_GivePlayerGoodiesWithPickUpMI(ENT(self->m_pObject)->m_modelIndex, playerId)) {
					if (!PlayerPed_DoesPlayerWantNewWeapon(player, weaponType, false)) {
						Pickup_ExtractAmmoFromPickup(self, player);
						break;
					}

					if (weaponType != WEAPONTYPE_UNARMED) {
						Ped_GiveWeapon((CPed*)player, weaponType, self->m_nQuantity != 0 ? self->m_nQuantity : (self->m_bWasAmmoCollected ? 0 : AmmoForWeapon[weaponType]), true);
						if (*PlayerPed_GetSelectedWepSlotPtr(player) == Ped_GetWeaponSlot((CPed*)player, WEAPONTYPE_UNARMED))
							*PlayerPed_GetSelectedWepSlotPtr(player) = Ped_GetWeaponSlot((CPed*)player, weaponType);
					}
					if (MI_PICKUP_SAVEGAME != ENT(self->m_pObject)->m_modelIndex)
						DMAudio_PlayFrontEndSound(SOUND_PICKUP_WEAPON, ENT(self->m_pObject)->m_modelIndex - MI_GRENADE);
				}
				result = true;
				Pickup_Remove(self);
				break;
			case PICKUP_COLLECTABLE1:
				World_Players[playerId].m_nCollectedPackages++;
				World_Players[playerId].m_nMoney += 100;

				if (World_Players[playerId].m_nCollectedPackages == World_Players[playerId].m_nTotalPackages) {
					printf("All collectables have been picked up\n");
					Garages_TriggerMessage("CO_ALL", -1, 5000, -1);
					World_Players[World_PlayerInFocus].m_nMoney += 100000;
				} else
					Garages_TriggerMessage("CO_ONE", World_Players[World_PlayerInFocus].m_nCollectedPackages, 5000, World_Players[World_PlayerInFocus].m_nTotalPackages);

				result = true;
				Pickup_Remove(self);
				DMAudio_PlayFrontEndSound(SOUND_PICKUP_HIDDEN_PACKAGE, 0);
				break;
			case PICKUP_MONEY:
				World_Players[playerId].m_nMoney += self->m_nQuantity;
				sprintf(gString, "$%d", self->m_nQuantity);
#ifdef MONEY_MESSAGES
				// Enter the C money-message algorithm with the original arguments
				MoneyMessages_RegisterOneLegacy(Vec3(self->m_vecPos.x, self->m_vecPos.y, self->m_vecPos.z + 1.0f), gString, 0, 255, 0, 0.5f, 0.5f);
#endif
				result = true;
				Pickup_Remove(self);
				DMAudio_PlayFrontEndSound(SOUND_PICKUP_MONEY, 0);
				Ped_Say((CEntity*)player, SOUND_PED_MUGGING);
				break;
			case PICKUP_ASSET_REVENUE:
				World_Players[World_PlayerInFocus].m_nMoney += self->m_fRevenue;
				self->m_fRevenue = 0.0f;
				DMAudio_PlayFrontEndSound(SOUND_PICKUP_MONEY, 0);
				break;
			case PICKUP_PROPERTY_LOCKED:
				if (!self->m_bWasControlMessageShown) {
					self->m_bWasControlMessageShown = true;
					Hud_SetHelpMessageEx(Text_Get(&TheText,self->m_sTextKey), false, false);
				}
				break;
			case PICKUP_PROPERTY_FORSALE:
				ModifyStringLabelForControlSetting(self->m_sTextKey);
				Messages_InsertNumberInString(Text_Get(&TheText,self->m_sTextKey), self->m_nQuantity,
					0, 0, 0, 0, 0, gUString);
				if (!Hud_IsHelpMessageBeingDisplayed())
					Hud_SetHelpMessageEx(gUString, false, false);
				if (CollectPickupBuffer == 0)
					break;
				if (TheScripts_IsPlayerOnAMission())
					Hud_SetHelpMessageEx(Text_Get(&TheText,"PROP_2"), true, false);
				else {
					if (World_Players[World_PlayerInFocus].m_nMoney >= self->m_nQuantity) {
						World_Players[World_PlayerInFocus].m_nMoney -= self->m_nQuantity;
						Hud_SetHelpMessageEx(nil, true, false);
						result = true;
						Pickup_Remove(self);
						break;
					}
					Hud_SetHelpMessageEx(Text_Get(&TheText,"PROP_1"), true, false);
				}
				break;
			default:
				break;
			}
		}
	} else {
		switch (self->m_eType)
		{
		case PICKUP_MINE_INACTIVE:
			if (vehicle != nil && !Vehicle_IsSphereTouchingVehicle(vehicle, EntityPos(self->m_pObject).x, EntityPos(self->m_pObject).y, EntityPos(self->m_pObject).z, 2.0f)) {
				self->m_eType = PICKUP_MINE_ARMED;
				self->m_nTimer = (*Timer_GetTimeInMilliseconds()) + 10000;
			}
			break;
		case PICKUP_NAUTICAL_MINE_INACTIVE:
		{
			if (WaterLevel_GetWaterLevelXYZ(EntityPos(self->m_pObject).x, EntityPos(self->m_pObject).y, EntityPos(self->m_pObject).z + 5.0f, &waterLevel, false))
				MAT(self->m_pObject)->pz = waterLevel + 0.6f;

			Matrix_UpdateRW(MAT(self->m_pObject));
			Entity_UpdateRwFrame((CEntity*)self->m_pObject);

			bool touched = false;
						// Access raw storage through the C store or pool API
			for (int32 i = CPool_GetSize(Pools_GetVehiclePool())-1; i >= 0; i--) {
				// Access raw storage through the C store or pool API
				CVehicle *vehicle = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
							if (vehicle != nil && Vehicle_IsSphereTouchingVehicle(vehicle, EntityPos(self->m_pObject).x, EntityPos(self->m_pObject).y, EntityPos(self->m_pObject).z, 1.5f)) {
					touched = true;
#ifdef FIX_BUGS
					break; // added break here
#endif
				}
			}

			if (!touched) {
				self->m_eType = PICKUP_NAUTICAL_MINE_ARMED;
				self->m_nTimer = (*Timer_GetTimeInMilliseconds()) + 10000;
			}
			break;
		}
		case PICKUP_NAUTICAL_MINE_ARMED:
			if (WaterLevel_GetWaterLevelXYZ(EntityPos(self->m_pObject).x, EntityPos(self->m_pObject).y, EntityPos(self->m_pObject).z + 5.0f, &waterLevel, false))
				MAT(self->m_pObject)->pz = waterLevel + 0.6f;

			Matrix_UpdateRW(MAT(self->m_pObject));
			Entity_UpdateRwFrame((CEntity*)self->m_pObject);
			// no break here
		case PICKUP_MINE_ARMED:
		{
			bool explode = false;
			if ((*Timer_GetTimeInMilliseconds()) > self->m_nTimer)
				explode = true;
#ifdef FIX_BUGS
			else// added else here since vehicle lookup is useless
#endif
			{
								// Access raw storage through the C store or pool API
				for (int32 i = CPool_GetSize(Pools_GetVehiclePool())-1; i >= 0; i--) {
					// Access raw storage through the C store or pool API
					CVehicle *vehicle = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
									if (vehicle != nil && Vehicle_IsSphereTouchingVehicle(vehicle, EntityPos(self->m_pObject).x, EntityPos(self->m_pObject).y, EntityPos(self->m_pObject).z, 1.5f)) {
						explode = true;
#ifdef FIX_BUGS
						break; // added break here
#endif
					}
				}
			}
			if (explode) {
				{ CVector minePos = EntityPos(self->m_pObject); Explosion_AddNative(nil, nil, EXPLOSION_MINE, &minePos, COLLISION_POINT_REF(minePos), 0, true, -1.0f); }
				Pickup_Remove(self);
			}
			break;
		}
		case PICKUP_FLOATINGPACKAGE:
			PHYS(self->m_pObject)->m_vecMoveSpeed.z -= 0.01f * (*Timer_GetTimeStep());
			MAT(self->m_pObject)->px += PHYS(self->m_pObject)->m_vecMoveSpeed.x * (*Timer_GetTimeStep());
			MAT(self->m_pObject)->py += PHYS(self->m_pObject)->m_vecMoveSpeed.y * (*Timer_GetTimeStep());
			MAT(self->m_pObject)->pz += PHYS(self->m_pObject)->m_vecMoveSpeed.z * (*Timer_GetTimeStep());

			Matrix_UpdateRW(MAT(self->m_pObject));
			Entity_UpdateRwFrame((CEntity*)self->m_pObject);
			if (WaterLevel_GetWaterLevelXYZ(EntityPos(self->m_pObject).x, EntityPos(self->m_pObject).y, EntityPos(self->m_pObject).z + 5.0f, &waterLevel, false) && waterLevel >= EntityPos(self->m_pObject).z)
				self->m_eType = PICKUP_FLOATINGPACKAGE_FLOATING;
			break;
		case PICKUP_FLOATINGPACKAGE_FLOATING:
			if (WaterLevel_GetWaterLevelXYZ(EntityPos(self->m_pObject).x, EntityPos(self->m_pObject).y, EntityPos(self->m_pObject).z + 5.0f, &waterLevel, false))
				MAT(self->m_pObject)->pz = waterLevel;

			Matrix_UpdateRW(MAT(self->m_pObject));
			Entity_UpdateRwFrame((CEntity*)self->m_pObject);
			if (vehicle != nil && Vehicle_IsSphereTouchingVehicle(vehicle, EntityPos(self->m_pObject).x, EntityPos(self->m_pObject).y, EntityPos(self->m_pObject).z, 2.0f)) {
				Pickup_Remove(self);
				result = true;
				DMAudio_PlayFrontEndSound(SOUND_PICKUP_FLOAT_PACKAGE, 0);
			}
			break;
		default: break;
		}
	}

	if (!self->m_bRemoved && (self->m_eType == PICKUP_ONCE_TIMEOUT || self->m_eType == PICKUP_ONCE_TIMEOUT_SLOW || self->m_eType == PICKUP_MONEY) && (*Timer_GetTimeInMilliseconds()) > self->m_nTimer)
		Pickup_Remove(self);
	
	return result;
}

static void
Pickup_ProcessGunShot(CPickupData *self, CVector *vec1, CVector *vec2)
{
	// Retain the line record at its original construction boundary
	CColLine line;
	// Initialize the line at the former parameterized constructor boundary
	ColLine_Init(&line,COLLISION_POINT_REF(*vec1),COLLISION_POINT_REF(*vec2));
	if (self->m_pObject) {
		CColSphere sphere;
		sphere.bounds.radius = 4.0f;
		sphere.bounds.center.x = MAT(self->m_pObject)->px;
		sphere.bounds.center.y = MAT(self->m_pObject)->py;
		sphere.bounds.center.z = MAT(self->m_pObject)->pz;
		if (CollisionTests_TestLineSphere(&line, &sphere)) {
			{ CVector minePos = EntityPos(self->m_pObject); Explosion_AddNative(nil, nil, EXPLOSION_MINE, &minePos, COLLISION_POINT_REF(minePos), 0, true, -1.0f); }
			World_Remove((CEntity*)self->m_pObject);
			// Destroy and release the pickup object without invoking C++ delete.
			DeleteObject(self->m_pObject);
						self->m_pObject = nil;
			self->m_bRemoved = true;
			self->m_eType = PICKUP_NONE;
		}
	}
}

static void
Pickup_GetRidOfObjects(CPickupData *self)
{
	if (self->m_pObject) {
		World_Remove((CEntity*)self->m_pObject);
		// Destroy and release the pickup object without invoking C++ delete.
		DeleteObject(self->m_pObject);
				self->m_pObject = nil;
	}
	if (self->m_pExtraObject) {
		World_Remove((CEntity*)self->m_pExtraObject);
		// Destroy and release the extra pickup object without invoking C++ delete.
		DeleteObject(self->m_pExtraObject);
				self->m_pExtraObject = nil;
	}
}

void
Pickups_Init(void)
{
	Pickups_NumMessages = 0;
	for (int i = 0; i < NUMPICKUPS; i++) {
		Pickups_aPickUps[i].d.m_eType = PICKUP_NONE;
		Pickups_aPickUps[i].d.m_nIndex = 1;
		Pickups_aPickUps[i].d.m_pObject = nil;
		Pickups_aPickUps[i].d.m_pExtraObject = nil;
	}

	for (int i = 0; i < NUMCOLLECTEDPICKUPS; i++)
		Pickups_aPickUpsCollected[i] = 0;

	Pickups_CollectedPickUpIndex = 0;
}

bool
Pickups_TestForPickupsInBubble(CVector pos, float range)
{
	// Delegate to the C implementation
	return PickupLogic_TestForPickupsInBubble((CPickupData*)Pickups_aPickUps, NUMPICKUPS, pos.x, pos.y, pos.z, range);
}

bool
Pickups_TryToMerge_WeaponType(CVector pos, eWeaponType weapon, uint8 type, uint32 quantity, bool unused) {
	// Delegate to the C implementation
	return Pickups_TryToMerge((CPickupData*)Pickups_aPickUps, NUMPICKUPS, pos.x, pos.y, pos.z, type, Pickups_ModelForWeapon(weapon), quantity);
}

bool
Pickups_IsPickUpPickedUp(int32 pickupId)
{
	// Delegate to the C implementation
	return PickupLogic_IsPickUpPickedUp((int32_t*)Pickups_aPickUpsCollected, NUMCOLLECTEDPICKUPS, pickupId);
}

void
Pickups_PassTime(uint32 time)
{
	// Delegate to the C implementation
	PickupLogic_PassTime((CPickupData*)Pickups_aPickUps, NUMPICKUPS, time);
}

int32
Pickups_GetActualPickupIndex(int32 index)
{
	// Delegate to the C implementation
	return PickupLogic_GetActualPickupIndex((CPickupData*)Pickups_aPickUps, index);
}

bool
Pickups_GivePlayerGoodiesWithPickUpMI(int16 modelIndex, int playerIndex)
{
	CPlayerPed *player;

	if (playerIndex <= 0) player = (CPlayerPed*)World_Players[World_PlayerInFocus].m_pPed;
	else player = (CPlayerPed*)World_Players[playerIndex].m_pPed;

	if (modelIndex == MI_PICKUP_ADRENALINE) {
		PLAYER(player)->m_bAdrenalineActive = true;
		PLAYER(player)->m_nAdrenalineTime = (*Timer_GetTimeInMilliseconds()) + 20000;
		PLAYER(player)->m_fCurrentStamina = PLAYER(player)->m_fMaxStamina;
		DMAudio_PlayFrontEndSound(SOUND_PICKUP_ADRENALINE, 0);
		return true;
	} else if (modelIndex == MI_PICKUP_BODYARMOUR) {
		PED(player)->m_fArmour = World_Players[playerIndex].m_nMaxArmour;
		DMAudio_PlayFrontEndSound(SOUND_PICKUP_ARMOUR, 0);
		return true;
	} else if (modelIndex == MI_PICKUP_INFO) {
		DMAudio_PlayFrontEndSound(SOUND_PICKUP_BONUS, 0);
		return true;
	} else if (modelIndex == MI_PICKUP_HEALTH) {
		PED(player)->m_fHealth = World_Players[playerIndex].m_nMaxHealth;
		DMAudio_PlayFrontEndSound(SOUND_PICKUP_HEALTH, 0);
		return true;
	} else if (modelIndex == MI_PICKUP_BONUS) {
		DMAudio_PlayFrontEndSound(SOUND_PICKUP_BONUS, 0);
		return true;
	} else if (modelIndex == MI_PICKUP_BRIBE) {
		int32 level = Max(Wanted_GetWantedLevel(PLAYER(FindPlayerPed())->m_pWanted) - 1, 0);
		PlayerPed_SetWantedLevel(player, level);
		DMAudio_PlayFrontEndSound(SOUND_PICKUP_BONUS, 0);
		return true;
	} else if (modelIndex == MI_PICKUP_KILLFRENZY) {
		DMAudio_PlayFrontEndSound(SOUND_PICKUP_BONUS, 0);
		return true;
	}
	return false;
}

void
Pickups_RemovePickUp(int32 pickupIndex)
{
	int32 index = Pickups_GetActualPickupIndex(pickupIndex);
	if (index == -1) return;

	if (Pickups_aPickUps[index].d.m_pObject) {
		World_Remove((CEntity*)Pickups_aPickUps[index].d.m_pObject);
		// Destroy and release the pickup object without invoking C++ delete.
		DeleteObject(Pickups_aPickUps[index].d.m_pObject);
				Pickups_aPickUps[index].d.m_pObject = nil;
	}
	if (Pickups_aPickUps[index].d.m_pExtraObject) {
		World_Remove((CEntity*)Pickups_aPickUps[index].d.m_pExtraObject);
		// Destroy and release the extra pickup object without invoking C++ delete.
		DeleteObject(Pickups_aPickUps[index].d.m_pExtraObject);
				Pickups_aPickUps[index].d.m_pExtraObject = nil;
	}
	Pickups_aPickUps[index].d.m_eType = PICKUP_NONE;
	Pickups_aPickUps[index].d.m_bRemoved = true;
}

int32
Pickups_GenerateNewOneEx(CVector pos, uint32 modelIndex, uint8 type, uint32 quantity, uint32 rate, bool highPriority, char* pText) // rouz edit (Claude)
{
	bool bFreeFound = false;
	int32 slot = 0;

	if (type == PICKUP_FLOATINGPACKAGE || type == PICKUP_NAUTICAL_MINE_INACTIVE || highPriority) {
		for (slot = NUMPICKUPS-1; slot >= 0; slot--) {
			if (Pickups_aPickUps[slot].d.m_eType == PICKUP_NONE) {
				bFreeFound = true;
				break;
			}
		}
	}
	if (!bFreeFound) {
		for (slot = 0; slot < NUMGENERALPICKUPS; slot++) {
			if (Pickups_aPickUps[slot].d.m_eType == PICKUP_NONE) {
				bFreeFound = true;
				break;
			}
		}
	}

	if (!bFreeFound) {
		for (slot = 0; slot < NUMGENERALPICKUPS; slot++) {
			if (Pickups_aPickUps[slot].d.m_eType == PICKUP_MONEY) break;
		}

		if (slot >= NUMGENERALPICKUPS) {
			for (slot = 0; slot < NUMGENERALPICKUPS; slot++) {
				if (Pickups_aPickUps[slot].d.m_eType == PICKUP_ONCE_TIMEOUT || Pickups_aPickUps[slot].d.m_eType == PICKUP_ONCE_TIMEOUT_SLOW) break;
			}

			if (slot >= NUMGENERALPICKUPS) return -1;
			Pickup_GetRidOfObjects(&Pickups_aPickUps[slot].d);
		}
	}

	if (slot >= NUMPICKUPS) return -1;

	Pickups_aPickUps[slot].d.m_eType = type;
	Pickups_aPickUps[slot].d.m_bRemoved = false;
	Pickups_aPickUps[slot].d.m_nQuantity = quantity;
	Pickups_aPickUps[slot].d.m_nMoneySpeed = rate;
	Pickups_aPickUps[slot].d.m_fRevenue = 0.0f;
	Pickups_aPickUps[slot].d.m_nTimer = (*Timer_GetTimeInMilliseconds());
	Pickups_aPickUps[slot].d.m_bWasAmmoCollected = highPriority;
	Pickups_aPickUps[slot].d.m_bWasControlMessageShown = false;
	if (type == PICKUP_ONCE_TIMEOUT)
		Pickups_aPickUps[slot].d.m_nTimer = (*Timer_GetTimeInMilliseconds()) + 20000;
	else if (type == PICKUP_ONCE_TIMEOUT_SLOW)
		Pickups_aPickUps[slot].d.m_nTimer = (*Timer_GetTimeInMilliseconds()) + 120000;
	else if (type == PICKUP_MONEY)
		Pickups_aPickUps[slot].d.m_nTimer = (*Timer_GetTimeInMilliseconds()) + 30000;
	else if (type == PICKUP_MINE_INACTIVE || type == PICKUP_MINE_ARMED) {
		Pickups_aPickUps[slot].d.m_eType = PICKUP_MINE_INACTIVE;
		Pickups_aPickUps[slot].d.m_nTimer = (*Timer_GetTimeInMilliseconds()) + 1500;
	} else if (type == PICKUP_NAUTICAL_MINE_INACTIVE || type == PICKUP_NAUTICAL_MINE_ARMED) {
		Pickups_aPickUps[slot].d.m_eType = PICKUP_NAUTICAL_MINE_INACTIVE;
		Pickups_aPickUps[slot].d.m_nTimer = (*Timer_GetTimeInMilliseconds()) + 1500;
	}
	Pickups_aPickUps[slot].d.m_eModelIndex = modelIndex;
	if (pText)
		strncpy(Pickups_aPickUps[slot].d.m_sTextKey, pText, 8);
	else
		Pickups_aPickUps[slot].d.m_sTextKey[0] = '\0';

	PUPOS(&Pickups_aPickUps[slot].d) = pos;
	Pickups_aPickUps[slot].d.m_pObject = Pickup_GiveUsAPickUpObject(&Pickups_aPickUps[slot].d, &Pickups_aPickUps[slot].d.m_pObject, &Pickups_aPickUps[slot].d.m_pExtraObject, -1, -1);
	if (Pickups_aPickUps[slot].d.m_pObject)
		World_Add((CEntity*)Pickups_aPickUps[slot].d.m_pObject);
	if (Pickups_aPickUps[slot].d.m_pExtraObject)
		World_Add((CEntity*)Pickups_aPickUps[slot].d.m_pExtraObject);
	return Pickups_GetNewUniquePickupIndex(slot);
}

//+ rouz edit (Claude)
// The object of a pickup slot
CObject *
Pickups_GetPickupObject(int32 slot)
{
	return Pickups_aPickUps[slot].d.m_pObject;
}
//- rouz edit (Claude)

int32
Pickups_GenerateNewOne_WeaponType(CVector pos, eWeaponType weaponType, uint8 type, uint32 quantity)
{
	return Pickups_GenerateNewOneEx(pos, Pickups_ModelForWeapon(weaponType), type, quantity, 0, false, nil);
}

int32
Pickups_GetNewUniquePickupIndex(int32 slot)
{
	if (Pickups_aPickUps[slot].d.m_nIndex >= 0xFFFE)
		Pickups_aPickUps[slot].d.m_nIndex = 1;
	else
		Pickups_aPickUps[slot].d.m_nIndex++;
	return slot | (Pickups_aPickUps[slot].d.m_nIndex << 16);
}

int32
Pickups_ModelForWeapon(eWeaponType weaponType)
{
	return WeaponInfo_GetWeaponInfo(weaponType)->m_nModelId;
}

eWeaponType
Pickups_WeaponForModel(int32 model)
{
	if (model == MI_PICKUP_BODYARMOUR) return WEAPONTYPE_ARMOUR;
	if (model == MI_PICKUP_HEALTH) return WEAPONTYPE_HEALTH;
	if (model == MI_PICKUP_ADRENALINE) return WEAPONTYPE_ARMOUR;
	if (model == -1) return WEAPONTYPE_UNARMED;
	return WeaponOfModel(model); // rouz edit (ChatGPT)
}

void
Pickups_AddToCollectedPickupsArray(int32 index)
{
	Pickups_aPickUpsCollected[Pickups_CollectedPickUpIndex++] = index | (Pickups_aPickUps[index].d.m_nIndex << 16);
	if (Pickups_CollectedPickUpIndex >= NUMCOLLECTEDPICKUPS)
		Pickups_CollectedPickUpIndex = 0;
}

void
Pickups_Update()
{
#ifdef FIX_BUGS // RIP speedrunning (solution from SA)
	if (Replay_IsPlayingBack()) // rouz edit (ChatGPT)
		return;
#endif
#ifdef CAMERA_PICKUP
	if ( Pickups_bPickUpcamActivated ) // taken from PS2
	{
		float dist = Dist2(Pickups_StaticCamCoors, PlayerCoors());
		float mult;
		if ( dist < 10.0f )
			mult = 1.0f - (dist / 10.0f );
		else
			mult = 0.0f;

		CVector pos = Pickups_StaticCamCoors;
		pos.z += (Box_GetSize(&EntityColModel(Pickups_pPlayerVehicle)->boundingBox).z + 2.0f) * mult;

		if ( ((*Timer_GetTimeInMilliseconds()) - Pickups_StaticCamStartTime) > 750 )
		{
			{ CVector zero = Vec3(0.0f, 0.0f, 0.0f); Camera_SetCamPositionForFixedMode(&pos, &zero); }
			Camera_TakeControl((CEntity*)FindPlayerVehicle(), CAMERA_MODE_FIXED, JUMP_CUT, CAMCONTROL_SCRIPT);
		}

		if ( FindPlayerVehicle() != Pickups_pPlayerVehicle || Dist3(Pickups_StaticCamCoors, PlayerCoors()) > 40.0f
			|| (((*Timer_GetTimeInMilliseconds()) - Pickups_StaticCamStartTime) > 60000) )
		{
			Camera_RestoreWithJumpCut();
			Pickups_bPickUpcamActivated = false;
		}
	}
#endif
	if (Pad_CollectPickupJustDown(Pad_GetPad(0)))
		CollectPickupBuffer = 6;
	else
		CollectPickupBuffer = General_MaxInt(0, CollectPickupBuffer - 1);

	if (Pickups_PlayerOnWeaponPickup)
		Pickups_PlayerOnWeaponPickup = General_MaxInt(0, Pickups_PlayerOnWeaponPickup - 1);

#define PICKUPS_FRAME_SPAN (6)
#ifdef FIX_BUGS
	for (uint32 i = NUMGENERALPICKUPS * ((*Timer_GetFrameCounter()) % PICKUPS_FRAME_SPAN) / PICKUPS_FRAME_SPAN; i < NUMGENERALPICKUPS * ((*Timer_GetFrameCounter()) % PICKUPS_FRAME_SPAN + 1) / PICKUPS_FRAME_SPAN; i++) {
#else // BUG: this code can only reach 318 out of 320 pickups
	for (uint32 i = NUMGENERALPICKUPS / PICKUPS_FRAME_SPAN * ((*Timer_GetFrameCounter()) % PICKUPS_FRAME_SPAN); i < NUMGENERALPICKUPS / PICKUPS_FRAME_SPAN * ((*Timer_GetFrameCounter()) % PICKUPS_FRAME_SPAN + 1); i++) {
#endif
		if (Pickups_aPickUps[i].d.m_eType != PICKUP_NONE && Pickup_Update(&Pickups_aPickUps[i].d, FindPlayerPed(), FindPlayerVehicle(), World_PlayerInFocus))
			Pickups_AddToCollectedPickupsArray(i);
	}
#undef PICKUPS_FRAME_SPAN
	for (uint32 i = NUMGENERALPICKUPS; i < NUMPICKUPS; i++) {
		if (Pickups_aPickUps[i].d.m_eType != PICKUP_NONE && Pickup_Update(&Pickups_aPickUps[i].d, FindPlayerPed(), FindPlayerVehicle(), World_PlayerInFocus))
			Pickups_AddToCollectedPickupsArray(i);
	}
}

CPickup*
Pickups_FindPickUpForThisObject(CEntity *object)
{
	for (uint32 i = 0; i < NUMPICKUPS; i++) {
		if (Pickups_aPickUps[i].d.m_eType != PICKUP_NONE && ((CEntity*)Pickups_aPickUps[i].d.m_pObject == object || (CEntity*)Pickups_aPickUps[i].d.m_pExtraObject == object)) {
			return &Pickups_aPickUps[i];
		}
	}
	return &Pickups_aPickUps[0];
}

void
Pickups_DoPickUpEffects(CEntity *entity)
{
	CPickup *pickup = Pickups_FindPickUpForThisObject(entity);

	if (ENT(entity)->m_modelIndex == MI_PICKUP_KILLFRENZY)
		ENT(entity)->bDoNotRender = TheScripts_IsPlayerOnAMission() || Darkel_FrenzyOnGoing() || !Game_nastyGame;

	if (!ENT(entity)->bDoNotRender) {
		// Delegate the sine of the pulse to the C implementation
		float modifiedSin = 0.3f * (Pickups_PulseSin((uint32)((*Timer_GetTimeInMilliseconds()) + (uintptr)entity), 0x7FF) + 1.0f);

#ifdef FIX_BUGS
		int16 colorId = 0;
#else
		int16 colorId;
#endif
		bool doInnerGlow = false;
		bool doOuterGlow = true;

		if (ENT(entity)->m_modelIndex == MI_PICKUP_ADRENALINE || ENT(entity)->m_modelIndex == MI_PICKUP_CAMERA) {
			colorId = WEAPONTYPE_TOTALWEAPONS;
			doInnerGlow = true;
			doOuterGlow = false;
		} else if (ENT(entity)->m_modelIndex == MI_PICKUP_BODYARMOUR) {
			colorId = WEAPONTYPE_ARMOUR;
		} else if (ENT(entity)->m_modelIndex == MI_PICKUP_BRIBE) {
			doInnerGlow = true;
			doOuterGlow = false;
		} else if (ENT(entity)->m_modelIndex == MI_PICKUP_INFO || ENT(entity)->m_modelIndex == MI_PICKUP_KILLFRENZY) {
			doInnerGlow = true;
			doOuterGlow = false;
		} else if (ENT(entity)->m_modelIndex == MI_PICKUP_HEALTH || ENT(entity)->m_modelIndex == MI_PICKUP_BONUS) {
			colorId = WEAPONTYPE_HEALTH;
			doInnerGlow = true;
			doOuterGlow = false;
		} else if (ENT(entity)->m_modelIndex == MI_PICKUP_PROPERTY) {
			doInnerGlow = true;
			doOuterGlow = false;
		} else if (ENT(entity)->m_modelIndex == MI_PICKUP_PROPERTY_FORSALE) {
			doInnerGlow = true;
			doOuterGlow = false;
		} else if (ENT(entity)->m_modelIndex == MI_PICKUP_REVENUE) {
			doInnerGlow = true;
			doOuterGlow = false;
		} else if (ENT(entity)->m_modelIndex == MI_PICKUP_SAVEGAME) {
			doInnerGlow = true;
			doOuterGlow = false;
		} else if (ENT(entity)->m_modelIndex == MI_PICKUP_CLOTHES) {
			colorId = WEAPONTYPE_TOTALWEAPONS;
			doOuterGlow = false;
			doInnerGlow = true;
		} else
			colorId = Pickups_WeaponForModel(ENT(entity)->m_modelIndex);

		CVector pos = PUPOS(&pickup->d);
		if (doOuterGlow) {
			bool corona1 = false;
			bool corona2 = false;
			int timerVal = ((*Timer_GetTimeInMilliseconds()) >> 9) & 7;

			// Delegate the state of the flickering to the C implementation
			int phase1 = Pickups_CoronaPhase(timerVal);
			if (phase1 == 1)
				corona1 = (General_GetRandomNumber() & 3) != 0;
			else
				corona1 = phase1 == 2;

			timerVal = (timerVal - 1) & 7;
			int phase2 = Pickups_CoronaPhase(timerVal);
			if (phase2 == 1)
				corona2 = (General_GetRandomNumber() & 3) != 0;
			else
				corona2 = phase2 == 2;

			if (OBJ(entity)->bAmmoCollected) {
				corona2 = false;
				corona1 = false;
			}

			if (corona1) {
				Coronas_RegisterCoronaTypeNear((uintptr)entity,
					aPickupColors[colorId].r * 0.45f, aPickupColors[colorId].g * 0.45f, aPickupColors[colorId].b * 0.45f,
					255, &pos, 0.76f, 65.0f,
					CORONA_TYPE_RING, CORONA_FLARE_NONE, CORONA_REFLECTION_OFF, CORONA_LOSCHECK_OFF, CORONA_STREAK_OFF,
					0.0f, false, -0.4f);
				Shadows_StoreStaticShadow((uintptr)entity,
					SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos, 2.0f, 0.0f, 0.0f, -2.0f, 0,
					aPickupColors[colorId].r * 0.3f, aPickupColors[colorId].g * 0.3f, aPickupColors[colorId].b * 0.3f,
					4.0f, 1.0f, 40.0f, false, 0.0f);
				float radius = Pickups_LightRadius(General_GetRandomNumber());
				// Enter the C point-light algorithm with the original owner expressions
				PointLights_AddLightLegacy(POINTLIGHTS_LIGHT_POINT, pos, Vec3(0.0f, 0.0f, 0.0f), radius, aPickupColors[colorId].r / 256.0f, aPickupColors[colorId].g / 256.0f, aPickupColors[colorId].b / 256.0f, POINTLIGHTS_FOG_NONE, true);
			} else
				Coronas_RegisterCoronaType((uintptr)entity, 0, 0, 0, 255, &pos, 0.57f, 65.0f, CORONA_TYPE_RING, CORONA_FLARE_NONE, CORONA_REFLECTION_OFF, CORONA_LOSCHECK_OFF, CORONA_STREAK_OFF, 0.0f);

			if (corona2) {
				Coronas_RegisterCoronaTypeNear(
					(uintptr)entity + 1,
					aPickupColors[colorId].r * 0.55f, aPickupColors[colorId].g * 0.55f, aPickupColors[colorId].b * 0.55f,
					255,
					&pos,
					0.6f,
					65.0f,
					CORONA_TYPE_RING, CORONA_FLARE_NONE, CORONA_REFLECTION_OFF, CORONA_LOSCHECK_OFF, CORONA_STREAK_OFF,
					0.0f, false, -0.4f);
				if (!corona1)
					Shadows_StoreStaticShadow((uintptr)entity, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos, 2.0f, 0.0f, 0.0f, -2.0f, 0,
						aPickupColors[colorId].r * 0.25f, aPickupColors[colorId].g * 0.25f, aPickupColors[colorId].b * 0.25f,
						4.0f, 1.0f, 40.0f, false, 0.0f);
			} else
				Coronas_RegisterCoronaType((uintptr)entity + 1, 0, 0, 0, 255, &pos, 0.45f, 65.0f, CORONA_TYPE_RING, CORONA_FLARE_NONE, CORONA_REFLECTION_OFF, CORONA_LOSCHECK_OFF, CORONA_STREAK_OFF, 0.0f);
		}

		CObject *object = (CObject*)entity;
		if (OBJ(object)->bPickupObjWithMessage || OBJ(object)->bOutOfStock || OBJ(object)->m_nBonusValue || OBJ(object)->m_nCostValue) {
			
			float dist = Dist2(pos, *Camera_GetPositionPtr());
			const float MAXDIST = 14.0f;

			if (dist < MAXDIST && Pickups_NumMessages < NUMPICKUPMESSAGES) {
				RwV3d vecOut;
				float fDistX, fDistY;
				CVector spriteIn = EntityPos(entity);
				spriteIn.z += 0.7f;
				if (Sprite_CalcScreenCoors(Sprite_VectorRef(&spriteIn.x, &spriteIn.y, &spriteIn.z), Sprite_VectorOut(&vecOut.x, &vecOut.y, &vecOut.z), &fDistX, &fDistY, true)) {
					Pickups_aMessages[Pickups_NumMessages].m_pos.x = vecOut.x;
					Pickups_aMessages[Pickups_NumMessages].m_pos.y = vecOut.y;
					Pickups_aMessages[Pickups_NumMessages].m_dist.x = fDistX;
					Pickups_aMessages[Pickups_NumMessages].m_dist.y = fDistY;
					Pickups_aMessages[Pickups_NumMessages].m_weaponType = Pickups_WeaponForModel(ENT(entity)->m_modelIndex);
					Pickups_aMessages[Pickups_NumMessages].m_color.red = aPickupColors[colorId].r;
					Pickups_aMessages[Pickups_NumMessages].m_color.green = aPickupColors[colorId].g;
					Pickups_aMessages[Pickups_NumMessages].m_color.blue = aPickupColors[colorId].b;
					Pickups_aMessages[Pickups_NumMessages].m_color.alpha = Pickups_MessageAlpha(dist, MAXDIST);
					Pickups_aMessages[Pickups_NumMessages].m_bOutOfStock = OBJ(object)->bOutOfStock;
					Pickups_aMessages[Pickups_NumMessages].m_quantity = OBJ(object)->m_nBonusValue;
					Pickups_aMessages[Pickups_NumMessages].money = OBJ(object)->m_nCostValue;
					Pickups_NumMessages++;
				}
			}
		}

		uint32 model = ENT(entity)->m_modelIndex;
		CColModel *colModel = EntityColModel(entity);
		CVector colLength = Vec3(colModel->boundingBox.max.x - colModel->boundingBox.min.x, colModel->boundingBox.max.y - colModel->boundingBox.min.y, colModel->boundingBox.max.z - colModel->boundingBox.min.z);
		float maxDimension = General_MaxFloat(colLength.x, General_MaxFloat(colLength.y, colLength.z));

		// Delegate the scale and the angle to the C implementation
		float scale = Pickups_ModelScale(maxDimension);
		if (model == MI_MINIGUN || model == MI_MINIGUN2)
			scale = 1.2f;

		float angle = Pickups_SpinAngle((*Timer_GetTimeInMilliseconds()), 0x7FF);
		// Delegate the cosine and sine of the spin to the C implementation
		float c, s;
		Pickups_SpinCosSin(angle, scale, &c, &s);

		// we know from SA they were setting each field manually like this
		MAT(entity)->rx = c;
		MAT(entity)->ry = s;
		MAT(entity)->rz = 0.0f;
		MAT(entity)->fx = -s;
		MAT(entity)->fy = c;
		MAT(entity)->fz = 0.0f;
		MAT(entity)->ux = 0.0f;
		MAT(entity)->uy = 0.0f;
		MAT(entity)->uz = scale;

		if (ENT(entity)->m_modelIndex == MI_MINIGUN2) {
			//+ rouz edit (Claude)
			// The matrices are plain floats here, the entity matrix is multiplied and assigned back as operator*= did
			CMatrix matrix1, product;
			memset(&matrix1, 0, sizeof(matrix1));
			memset(&product, 0, sizeof(product));
			SetEntityPos(entity, PUPOS(&pickup->d));
			MatrixMath_SetRotateXOnly(matrix1.f, 0.0f);
			matrix1.px = 0.0f;
			matrix1.py = 0.0f;
			matrix1.pz = 0.0f;
			MatrixMath_Rotate(matrix1.f, DEGTORAD(4.477f), DEGTORAD(-29.731f), DEGTORAD(-1.064f));
			matrix1.px += 0.829f;
			matrix1.py += -0.001f;
			matrix1.pz += 0.226f;
			MatrixMath_Multiply(product.f, MAT(entity)->f, matrix1.f);
			Matrix_Assign(MAT(entity), &product);
			//- rouz edit (Claude)
		}

		if (doOuterGlow) {
			CVector scale = Vec3(0.0f, 0.0f, 0.0f);
			if (colLength.x == maxDimension)
				scale.x = colLength.x;
			else if (colLength.y == maxDimension)
				scale.y = colLength.y;
			else
				scale.z = colLength.z;

			for (int i = 0; i < 4; i++) {
				CVector pos = MatTimesVec(MAT(entity), Vec3(scale.x * ((float)i / 3.0f), scale.y * ((float)i / 3.0f), scale.z * ((float)i / 3.0f)));
				Coronas_RegisterCoronaTypeNear(
					(uintptr)entity + 8 + i,
					aPickupColors[colorId].r * 0.15f,
					aPickupColors[colorId].g * 0.15f,
					aPickupColors[colorId].b * 0.15f,
					255,
					&pos,
					1.0f,
					65.0f,
					CORONA_TYPE_STAR, CORONA_FLARE_NONE,
					CORONA_REFLECTION_OFF,
					CORONA_LOSCHECK_OFF,
					CORONA_STREAK_OFF,
					0.0f,
					false,
					-0.5f);
			}
		}

		if (doInnerGlow)
			Coronas_RegisterCoronaType(
#ifdef FIX_BUGS
				(uintptr)entity + 8 + 4,
#else
				(uintptr)entity + 9,
#endif
				126, 69, 121, 255, (CVector*)&MAT(entity)->px, 1.2f, 50.0f,
				CORONA_TYPE_STAR, CORONA_FLARE_NONE, CORONA_REFLECTION_ON, CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, 0.0f);
	}
}

void
Pickups_DoMineEffects(CEntity *entity)
{
	CVector pos = EntityPos(entity);
	float dist = Dist3(pos, *Camera_GetPositionPtr());
	const float MAXDIST = 20.0f;

	if (dist < MAXDIST) {
		// Delegate the pulse and the glow to the C implementation
		float s = Pickups_PulseSin((uint32)((*Timer_GetTimeInMilliseconds()) + (uintptr)entity), 0x1FF);

		int32 red = Pickups_GlowChannel(MAXDIST, dist, s, 0.5f, 0.5f, 64.0f);
		Shadows_StoreStaticShadow((uintptr)entity, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos, 2.0f, 0.0f, 0.0f, -2.0f, 0, red, 0, 0, 4.0f, 1.0f, 40.0f,
		                            false, 0.0f);
		Coronas_RegisterCoronaType((uintptr)entity, red, 0, 0, 255, &pos, 0.6f, 60.0f, CORONA_TYPE_RING, CORONA_FLARE_NONE, CORONA_REFLECTION_OFF, CORONA_LOSCHECK_OFF, CORONA_STREAK_OFF, 0.0f);
	}

	// Delegate the angle to the C implementation
	MatrixMath_SetRotateZOnly(MAT(entity)->f, Pickups_SpinAngle((*Timer_GetTimeInMilliseconds()), 0x3FF));
}

void
Pickups_DoMoneyEffects(CEntity *entity)
{
	CVector pos = EntityPos(entity);
	float dist = Dist3(pos, *Camera_GetPositionPtr());
	const float MAXDIST = 20.0f;

	if (dist < MAXDIST) {
		// Delegate the pulse and the glow to the C implementation
		float s = Pickups_PulseSin((uint32)((*Timer_GetTimeInMilliseconds()) + (uintptr)entity), 0x3FF);

		int32 green = Pickups_GlowChannel(MAXDIST, dist, s, 0.2f, 0.3f, 64.0f);
		Shadows_StoreStaticShadow((uintptr)entity, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos, 2.0f, 0.0f, 0.0f, -2.0f, 0, 0, green, 0, 4.0f, 1.0f,
		                            40.0f, false, 0.0f);
		Coronas_RegisterCoronaType((uintptr)entity, 0, green, 0, 255, &pos, 0.4f, 40.0f, CORONA_TYPE_RING, CORONA_FLARE_NONE, CORONA_REFLECTION_OFF, CORONA_LOSCHECK_OFF, CORONA_STREAK_OFF, 0.0f);
	}

	// Delegate the angle to the C implementation
	MatrixMath_SetRotateZOnly(MAT(entity)->f, Pickups_SpinAngle((*Timer_GetTimeInMilliseconds()), 0x7FF));
}

void
Pickups_DoCollectableEffects(CEntity *entity)
{
	CVector pos = EntityPos(entity);
	float dist = Dist3(pos, *Camera_GetPositionPtr());
	const float MAXDIST = 14.0f;

	if (dist < MAXDIST) {
		// Delegate the pulse and the glow to the C implementation
		float s = Pickups_PulseSin((uint32)((*Timer_GetTimeInMilliseconds()) + (uintptr)entity), 0x7FF);

		int32 color = Pickups_GlowChannel(MAXDIST, dist, s, 0.5f, 0.5f, 255.0f);
		Shadows_StoreStaticShadow((uintptr)entity, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos, 2.0f, 0.0f, 0.0f, -2.0f, 0, color, color, color, 4.0f,
		                            1.0f, 40.0f, false, 0.0f);
		Coronas_RegisterCoronaType((uintptr)entity, color, color, color, 255, &pos, 0.6f, 40.0f, CORONA_TYPE_HEX, CORONA_FLARE_NONE, CORONA_REFLECTION_OFF, CORONA_LOSCHECK_OFF, CORONA_STREAK_OFF, 0.0f);
	}

	// Delegate the angle to the C implementation
	MatrixMath_SetRotateZOnly(MAT(entity)->f, Pickups_SpinAngle((*Timer_GetTimeInMilliseconds()), 0xFFF));
}

void
Pickups_RenderPickUpText()
{
	wchar *strToPrint;
	for (int32 i = 0; i < Pickups_NumMessages; i++) {

		if (Pickups_aMessages[i].money != 0) {
			sprintf(gString, "$%d", Pickups_aMessages[i].money);
			AsciiToUnicode(gString, gUString);
			strToPrint = gUString;
		} else {
			switch (Pickups_aMessages[i].m_quantity) // could use some enum maybe
			{
			case 0:
				if (Pickups_aMessages[i].m_weaponType == WEAPONTYPE_HEALTH || Pickups_aMessages[i].m_weaponType == WEAPONTYPE_ARMOUR) {
					strToPrint = nil;
				} else {
					if (Pickups_aMessages[i].m_bOutOfStock)
						strToPrint = Text_Get(&TheText,"STOCK");
					else {
						sprintf(gString, "$%d", CostOfWeapon[Pickups_aMessages[i].m_weaponType]);
						AsciiToUnicode(gString, gUString);
						strToPrint = gUString;
					}
				}
				break;
			case 1:
				strToPrint = Text_Get(&TheText,"OUTFT1");
				break;
			case 2:
				strToPrint = Text_Get(&TheText,"OUTFT2");
				break;
			case 3:
				strToPrint = Text_Get(&TheText,"OUTFT3");
				break;
			case 4:
				strToPrint = Text_Get(&TheText,"OUTFT4");
				break;
			case 5:
				strToPrint = Text_Get(&TheText,"OUTFT5");
				break;
			case 6:
				strToPrint = Text_Get(&TheText,"OUTFT6");
				break;
			case 7:
				strToPrint = Text_Get(&TheText,"OUTFT7");
				break;
			case 8:
				strToPrint = Text_Get(&TheText,"OUTFT8");
				break;
			case 9:
				strToPrint = Text_Get(&TheText,"OUTFT9");
				break;
			case 10:
				strToPrint = Text_Get(&TheText,"OUTFT10");
				break;
			case 11:
				strToPrint = Text_Get(&TheText,"OUTFT11");
				break;
			case 12:
				strToPrint = Text_Get(&TheText,"OUTFT12");
				break;
			case 13:
				strToPrint = Text_Get(&TheText,"OUTFT13");
				break;
			default:
				break;
			}
		}
		if (strToPrint == nil)
			continue;
		Font_SetPropOn();
		Font_SetBackgroundOff();

#ifdef FIX_BUGS
		const float MAX_SCALE = SCREEN_WIDTH / DEFAULT_SCREEN_WIDTH;
#else
		float MAX_SCALE = RsGlobal.width / DEFAULT_SCREEN_WIDTH;
#endif

		// Delegate the scale of the text to the C implementation
		float fScaleY = Pickups_MessageScale(Pickups_aMessages[i].m_dist.y, MAX_SCALE);

		float fScaleX = Pickups_MessageScale(Pickups_aMessages[i].m_dist.x, MAX_SCALE);

		Font_SetScale(fScaleX, fScaleY); // this shouldn't be scaled
		Font_SetCentreOn();
		Font_SetCentreSize(SCREEN_WIDTH);
		Font_SetJustifyOff();

		Font_SetColor(RGBA_Make(Pickups_aMessages[i].m_color.red, Pickups_aMessages[i].m_color.green, Pickups_aMessages[i].m_color.blue, Pickups_aMessages[i].m_color.alpha));
		Font_SetBackGroundOnlyTextOff();
		Font_SetFontStyle(FONT_STANDARD);
		Font_PrintString(Pickups_aMessages[i].m_pos.x, Pickups_aMessages[i].m_pos.y, strToPrint);
	}
	Pickups_NumMessages = 0;
}

void
Pickups_CreateSomeMoney(CVector pos, int money)
{
	bool found;

	// Delegate the number of pickups to the C implementation
	int pickupCount = Pickups_MoneyPickupCount(money);
	int moneyPerPickup = money / pickupCount;

	for (int i = 0; i < pickupCount; i++) {
		// (CGeneral::GetRandomNumber() % 256) * PI / 128 gives a float up to something TWOPI-ish.
		// Delegate the offsets on the ring to the C implementation
		pos.x += Pickups_MoneyRingOffset(General_GetRandomNumber(), false);
		pos.y += Pickups_MoneyRingOffset(General_GetRandomNumber(), true);
		pos.z = World_FindGroundZFor3DCoord(pos.x, pos.y, pos.z, &found) + 0.5f;
		if (found) {
			Pickups_GenerateNewOneEx(Vec3(pos.x, pos.y, pos.z), MI_MONEY, PICKUP_MONEY, moneyPerPickup + (General_GetRandomNumber() & 3), 0, false, nil);
		}
	}
}

void
Pickups_RemoveAllPickupsOfACertainWeaponGroupWithNoAmmo(eWeaponType weaponType)
{
	uint32 weaponSlot = WeaponInfo_GetWeaponInfo(weaponType)->m_nWeaponSlot;
	if (WeaponInfo_IsWeaponSlotAmmoMergeable(weaponSlot)) {
		for (int slot = 0; slot < NUMPICKUPS; slot++) {
			if (Pickups_aPickUps[slot].d.m_eType == PICKUP_ONCE || Pickups_aPickUps[slot].d.m_eType == PICKUP_ONCE_TIMEOUT || Pickups_aPickUps[slot].d.m_eType == PICKUP_ONCE_TIMEOUT_SLOW) {
				if (Pickups_aPickUps[slot].d.m_pObject) {
					if (WeaponInfo_GetWeaponInfo(Pickups_WeaponForModel(ENT(Pickups_aPickUps[slot].d.m_pObject)->m_modelIndex))->m_nWeaponSlot == weaponSlot &&
						Pickups_aPickUps[slot].d.m_nQuantity == 0) {
						World_Remove((CEntity*)Pickups_aPickUps[slot].d.m_pObject);
						// Destroy and release the empty weapon pickup without invoking C++ delete.
						DeleteObject(Pickups_aPickUps[slot].d.m_pObject);
												Pickups_aPickUps[slot].d.m_bRemoved = true;
						Pickups_aPickUps[slot].d.m_pObject = nil;
						Pickups_aPickUps[slot].d.m_eType = PICKUP_NONE;
					}
				}
			}
		}
	}
}

void
Pickups_DetonateMinesHitByGunShot(CVector *vec1, CVector *vec2)
{
	for (int i = 0; i < NUMGENERALPICKUPS; i++) {
		if (Pickups_aPickUps[i].d.m_eType == PICKUP_NAUTICAL_MINE_ARMED)
			Pickup_ProcessGunShot(&Pickups_aPickUps[i].d, vec1, vec2);
	}
}

void
Pickups_RemoveUnnecessaryPickupsP(const CVector *center, float radius) // rouz edit (Claude)
{
	// The C implementation picks the pickups, getting rid of them stays here
	int selected[NUMPICKUPS];
	int numSelected = Pickups_SelectUnnecessary((CPickupData*)Pickups_aPickUps, NUMPICKUPS, center->x, center->y, center->z, radius, selected, NUMPICKUPS);
	for (int s = 0; s < numSelected; s++) {
		int i = selected[s];
		Pickup_GetRidOfObjects(&Pickups_aPickUps[i].d);
		Pickups_aPickUps[i].d.m_bRemoved = true;
		Pickups_aPickUps[i].d.m_eType = PICKUP_NONE;
	}
}

void
Pickups_Load(uint8 *buf, uint32 size)
{
INITSAVEBUF

	for (int32 i = 0; i < NUMPICKUPS; i++) {
#ifdef COMPATIBLE_SAVES
				// Transfer save data through the C buffer API with explicit sizes
		ReadSaveBuf(&Pickups_aPickUps[i].d.m_vecPos, &buf, sizeof(Pickups_aPickUps[i].d.m_vecPos));
		ReadSaveBuf(&Pickups_aPickUps[i].d.m_fRevenue, &buf, sizeof(Pickups_aPickUps[i].d.m_fRevenue));
				int32 tmp_pObject;
				// Transfer save data through the C buffer API with explicit sizes
		ReadSaveBuf(&tmp_pObject, &buf, sizeof(tmp_pObject));
				int32 tmp_pExtraObject;
				// Transfer save data through the C buffer API with explicit sizes
		ReadSaveBuf(&tmp_pExtraObject, &buf, sizeof(tmp_pExtraObject));
		ReadSaveBuf(&Pickups_aPickUps[i].d.m_nQuantity, &buf, sizeof(Pickups_aPickUps[i].d.m_nQuantity));
		ReadSaveBuf(&Pickups_aPickUps[i].d.m_nTimer, &buf, sizeof(Pickups_aPickUps[i].d.m_nTimer));
		ReadSaveBuf(&Pickups_aPickUps[i].d.m_nMoneySpeed, &buf, sizeof(Pickups_aPickUps[i].d.m_nMoneySpeed));
		ReadSaveBuf(&Pickups_aPickUps[i].d.m_eModelIndex, &buf, sizeof(Pickups_aPickUps[i].d.m_eModelIndex));
		ReadSaveBuf(&Pickups_aPickUps[i].d.m_nIndex, &buf, sizeof(Pickups_aPickUps[i].d.m_nIndex));
				memcpy(Pickups_aPickUps[i].d.m_sTextKey, buf, sizeof(Pickups_aPickUps[i].d.m_sTextKey));
				// Transfer save data through the C buffer API with explicit sizes
		SkipSaveBuf(&buf, sizeof(Pickups_aPickUps[i].d.m_sTextKey));
		ReadSaveBuf(&Pickups_aPickUps[i].d.m_eType, &buf, sizeof(Pickups_aPickUps[i].d.m_eType));
		ReadSaveBuf(&Pickups_aPickUps[i].d.m_bRemoved, &buf, sizeof(Pickups_aPickUps[i].d.m_bRemoved));
				uint8 flags;
				// Transfer save data through the C buffer API with explicit sizes
		ReadSaveBuf(&flags, &buf, sizeof(flags));
				Pickups_aPickUps[i].d.m_bWasAmmoCollected = !!(flags & BIT(0));
		Pickups_aPickUps[i].d.m_bWasControlMessageShown = !!(flags & BIT(1));
				// Transfer save data through the C buffer API with explicit sizes
		SkipSaveBuf(&buf, 3);
		
				// Access raw storage through the C store or pool API
		Pickups_aPickUps[i].d.m_pObject = Pickups_aPickUps[i].d.m_eType != PICKUP_NONE && tmp_pObject != 0 ? ((CObject*)CPool_GetSlot(Pools_GetObjectPool(), tmp_pObject - 1)) : nil;
		Pickups_aPickUps[i].d.m_pExtraObject = Pickups_aPickUps[i].d.m_eType != PICKUP_NONE && tmp_pExtraObject != 0 ? ((CObject*)CPool_GetSlot(Pools_GetObjectPool(), tmp_pExtraObject - 1)) : nil;
		#else
				// Transfer save data through the C buffer API with explicit sizes
		// Preserve record assignment semantics and compiler padding behavior
		Pickups_aPickUps[i] = *(CPickup*)buf;
		SkipSaveBuf(&buf, sizeof(Pickups_aPickUps[i]));
		
		if (Pickups_aPickUps[i].d.m_eType != PICKUP_NONE) {
			if (Pickups_aPickUps[i].d.m_pObject != nil)
								// Access raw storage through the C store or pool API
				Pickups_aPickUps[i].d.m_pObject = ((CObject*)CPool_GetSlot(Pools_GetObjectPool(), (uintptr)Pickups_aPickUps[i].d.m_pObject - 1));
							if (Pickups_aPickUps[i].d.m_pExtraObject != nil)
								// Access raw storage through the C store or pool API
				Pickups_aPickUps[i].d.m_pExtraObject = ((CObject*)CPool_GetSlot(Pools_GetObjectPool(), (uintptr)Pickups_aPickUps[i].d.m_pExtraObject - 1));
						}
#endif
	}

		// Transfer save data through the C buffer API with explicit sizes
	ReadSaveBuf(&Pickups_CollectedPickUpIndex, &buf, sizeof(Pickups_CollectedPickUpIndex));
	SkipSaveBuf(&buf, 2);
		Pickups_NumMessages = 0;

	for (uint16 i = 0; i < NUMCOLLECTEDPICKUPS; i++)
				// Transfer save data through the C buffer API with explicit sizes
		ReadSaveBuf(&Pickups_aPickUpsCollected[i], &buf, sizeof(Pickups_aPickUpsCollected[i]));
		
VALIDATESAVEBUF(size)
}

void
Pickups_Save(uint8 *buf, uint32 *size)
{
	*size = PICKUPS_SAVE_SIZE;
	*size += sizeof(uint16) + sizeof(uint16) + sizeof(Pickups_aPickUpsCollected);

INITSAVEBUF

	for (int32 i = 0; i < NUMPICKUPS; i++) {
#ifdef COMPATIBLE_SAVES
				// Transfer save data through the C buffer API with explicit sizes
		WriteSaveBuf(&buf, &Pickups_aPickUps[i].d.m_vecPos, sizeof(Pickups_aPickUps[i].d.m_vecPos));
		WriteSaveBuf(&buf, &Pickups_aPickUps[i].d.m_fRevenue, sizeof(Pickups_aPickUps[i].d.m_fRevenue));
						// Access raw storage through the C store or pool API
		int32 tmp = Pickups_aPickUps[i].d.m_eType != PICKUP_NONE && Pickups_aPickUps[i].d.m_pObject != nil ? CPool_GetJustIndex_NoFreeAssert(Pools_GetObjectPool(), Pickups_aPickUps[i].d.m_pObject) + 1 : 0;
						// Transfer save data through the C buffer API with explicit sizes
		WriteSaveBuf(&buf, &tmp, sizeof(tmp));
						// Access raw storage through the C store or pool API
		tmp = Pickups_aPickUps[i].d.m_eType != PICKUP_NONE && Pickups_aPickUps[i].d.m_pExtraObject != nil ? CPool_GetJustIndex_NoFreeAssert(Pools_GetObjectPool(), Pickups_aPickUps[i].d.m_pExtraObject) + 1 : 0;
						// Transfer save data through the C buffer API with explicit sizes
		WriteSaveBuf(&buf, &tmp, sizeof(tmp));
		WriteSaveBuf(&buf, &Pickups_aPickUps[i].d.m_nQuantity, sizeof(Pickups_aPickUps[i].d.m_nQuantity));
		WriteSaveBuf(&buf, &Pickups_aPickUps[i].d.m_nTimer, sizeof(Pickups_aPickUps[i].d.m_nTimer));
		WriteSaveBuf(&buf, &Pickups_aPickUps[i].d.m_nMoneySpeed, sizeof(Pickups_aPickUps[i].d.m_nMoneySpeed));
		WriteSaveBuf(&buf, &Pickups_aPickUps[i].d.m_eModelIndex, sizeof(Pickups_aPickUps[i].d.m_eModelIndex));
		WriteSaveBuf(&buf, &Pickups_aPickUps[i].d.m_nIndex, sizeof(Pickups_aPickUps[i].d.m_nIndex));
				memcpy(buf, Pickups_aPickUps[i].d.m_sTextKey, sizeof(Pickups_aPickUps[i].d.m_sTextKey));
				// Transfer save data through the C buffer API with explicit sizes
		SkipSaveBuf(&buf, sizeof(Pickups_aPickUps[i].d.m_sTextKey));
		WriteSaveBuf(&buf, &Pickups_aPickUps[i].d.m_eType, sizeof(Pickups_aPickUps[i].d.m_eType));
		WriteSaveBuf(&buf, &Pickups_aPickUps[i].d.m_bRemoved, sizeof(Pickups_aPickUps[i].d.m_bRemoved));
				uint8 flags = 0;
		if (Pickups_aPickUps[i].d.m_bWasAmmoCollected) flags |= BIT(0);
		if (Pickups_aPickUps[i].d.m_bWasControlMessageShown) flags |= BIT(1);
				// Transfer save data through the C buffer API with explicit sizes
		WriteSaveBuf(&buf, &flags, sizeof(flags));
		ZeroSaveBuf(&buf, 3);
		#else
				// Transfer save data through the C buffer API with explicit sizes
		// Preserve record assignment semantics and compiler padding behavior
		CPickup *buf_pickup = (CPickup*)buf;
		*buf_pickup = Pickups_aPickUps[i];
		SkipSaveBuf(&buf, sizeof(Pickups_aPickUps[i]));
				if (buf_pickup->m_eType != PICKUP_NONE) {
			if (buf_pickup->m_pObject != nil)
								// Access raw storage through the C store or pool API
				buf_pickup->m_pObject = (CObject*)(CPool_GetJustIndex_NoFreeAssert(Pools_GetObjectPool(), buf_pickup->m_pObject) + 1);
							if (buf_pickup->m_pExtraObject != nil)
								// Access raw storage through the C store or pool API
				buf_pickup->m_pExtraObject = (CObject*)(CPool_GetJustIndex_NoFreeAssert(Pools_GetObjectPool(), buf_pickup->m_pExtraObject) + 1);
						}
#endif
	}

		// Transfer save data through the C buffer API with explicit sizes
	WriteSaveBuf(&buf, &Pickups_CollectedPickUpIndex, sizeof(Pickups_CollectedPickUpIndex));
	{
		// Materialize the saved value with its original serialized type
		uint16 saveValue = (uint16)0;
		WriteSaveBuf(&buf, &saveValue, sizeof(saveValue)); // possibly was NumMessages
	}
	
	for (uint16 i = 0; i < NUMCOLLECTEDPICKUPS; i++)
				// Transfer save data through the C buffer API with explicit sizes
		WriteSaveBuf(&buf, &Pickups_aPickUpsCollected[i], sizeof(Pickups_aPickUpsCollected[i]));
		
VALIDATESAVEBUF(*size)
}

int32 CollectGameState;
int16 ThingsToCollect;

CPacManPickup PacManPickups_aPMPickUps[NUMPACMANPICKUPS];
CVector PacManPickups_LastPickUpCoors;
int32 PacManPickups_PillsEatenInRace;
bool PacManPickups_bPMActive;

void
PacManPickups_Init()
{
}

void
PacManPickups_Update()
{
}

void
PacManPickups_GeneratePMPickUps(CVector pos, float scrambleMult, int16 count, uint8 type)
{
}

// diablo porn mission pickups
static const CVector aRacePoints1[] = {
	{ 913.62219f, -155.13692f, 4.9699469f },
	{ 913.92401f, -124.12943f, 4.9692569f },
	{ 913.27899f, -93.524231f, 7.4325991f },
	{ 912.60852f, -63.15905f, 7.4533591f },
	{ 934.22144f, -42.049122f, 7.4511471f },
	{ 0.0f, 0.0f, 0.0f },
};

void
PacManPickups_GeneratePMPickUpsForRace(int32 race)
{
}

void
PacManPickups_GenerateOnePMPickUp(CVector pos)
{
}

void
PacManPickups_Render()
{
}

void
PacManPickups_ClearPMPickUps()
{
}

void
PacManPickups_StartPacManRace(int32 race)
{
}

void
PacManPickups_StartPacManRecord()
{
}

uint32
PacManPickups_QueryPowerPillsEatenInRace()
{
	return 0;
}

void
PacManPickups_ResetPowerPillsEatenInRace()
{
}

void
PacManPickups_CleanUpPacManStuff()
{
}

void
PacManPickups_StartPacManScramble(CVector pos, float scrambleMult, int16 count)
{
}

uint32
PacManPickups_QueryPowerPillsCarriedByPlayer()
{
	return 0;
}

void
PacManPickups_ResetPowerPillsCarriedByPlayer()
{
}

void
Ped_CreateDeadPedMoney(CPed *ped) // rouz edit (Claude)
{
	if (!Game_nastyGame)
		return;

	int mi = ENT(ped)->m_modelIndex;

	if ((mi >= MI_COP && mi <= MI_FIREMAN) || (PED(ped)->CharCreatedBy == MISSION_CHAR && !PED(ped)->bMoneyHasBeenGivenByScript) || PED(ped)->bInVehicle)
		return;

	int money = PED(ped)->m_nPedMoney;
	if (money < 10)
		return;

	CVector pickupPos = EntityPos(ped);
	Pickups_CreateSomeMoney(pickupPos, money);
	PED(ped)->m_nPedMoney = 0;
}

void
Ped_CreateDeadPedWeaponPickups(CPed *ped) // rouz edit (Claude)
{
	CVector pickupPos;

	if (PED(ped)->bInVehicle)
		return;

	for(int i = 0; i < TOTAL_WEAPON_SLOTS; i++) {

		eWeaponType weapon = PED(ped)->m_weapons[i].m_eWeaponType;
		int weaponAmmo = PED(ped)->m_weapons[i].m_nAmmoTotal;
		if (weapon == WEAPONTYPE_UNARMED || weapon == WEAPONTYPE_DETONATOR || (weaponAmmo == 0 && !Weapon_IsTypeMelee(&PED(ped)->m_weapons[i])))
			continue;

		int quantity = General_MinInt(weaponAmmo, AmmoForWeapon_OnStreet[weapon] / 2);
		Ped_CreateDeadPedPickupCoors(ped, &pickupPos.x, &pickupPos.y, &pickupPos.z);
		pickupPos.z += 0.3f;
		if (!Pickups_TryToMerge_WeaponType(pickupPos, weapon, PICKUP_ONCE_TIMEOUT, quantity, false)) {
			Pickups_GenerateNewOne_WeaponType(pickupPos, weapon, PICKUP_ONCE_TIMEOUT, General_MinInt(weaponAmmo, quantity));
		}
	}
	Ped_ClearWeapons(ped);
}

void
Ped_CreateDeadPedPickupCoors(CPed *ped, float *x, float *y, float *z) // rouz edit (Claude)
{
	bool found = false;
	CVector pickupPos;

#define NUMBER_OF_ATTEMPTS 32
	for (int i = 0; i < NUMBER_OF_ATTEMPTS; i++) {

		pickupPos = EntityPos(ped);
		// Delegate the offsets on the ring to the C implementation
		pickupPos.x = Pickups_DeadPedRingOffset(General_GetRandomNumber(), false) + EntityPos(ped).x;
		pickupPos.y = Pickups_DeadPedRingOffset(General_GetRandomNumber(), true) + EntityPos(ped).y;
		pickupPos.z = World_FindGroundZFor3DCoord(pickupPos.x, pickupPos.y, pickupPos.z, &found) + 0.5f;

		if (!found)
			continue;

		CVector pedPos = EntityPos(ped);
		pedPos.z += 0.3f;

		CVector pedToPickup = Vec3(pickupPos.x - pedPos.x, pickupPos.y - pedPos.y, pickupPos.z - pedPos.z);
		float distance = Dist3(pickupPos, pedPos);

		// outer edge of pickup
		distance = (distance + 0.4f) / distance;
		CVector pickupPos2 = pedPos;
		pickupPos2.x += distance * pedToPickup.x;
		pickupPos2.y += distance * pedToPickup.y;
		pickupPos2.z += distance * pedToPickup.z;

		if (Dist2(pickupPos, PlayerCoors()) > 2.0f || i > NUMBER_OF_ATTEMPTS / 2) {

			if (i > NUMBER_OF_ATTEMPTS / 2 || !Pickups_TestForPickupsInBubble(pickupPos, 1.3f)) {

				if (World_GetIsLineOfSightClearP(&pickupPos2, &pedPos,
					true, i < NUMBER_OF_ATTEMPTS / 2, false, i < NUMBER_OF_ATTEMPTS / 2, false, false, false)) {

					if (i > NUMBER_OF_ATTEMPTS / 2 || !World_TestSphereAgainstWorld(pickupPos, 1.2f, nil, false, true, false, false, false, false)) {
						*x = pickupPos.x;
						*y = pickupPos.y;
						*z = pickupPos.z;
						return;
					}
				}
			}
		}
	}
	*x = EntityPos(ped).x;
	*y = EntityPos(ped).y;
	*z = EntityPos(ped).z + 0.4f;
#undef NUMBER_OF_ATTEMPTS
}

//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
