//+ rouz edit (Claude)
// Script commands 800 to 999, in C
#include "common.h"

#include "Script.h"
#include "ScriptArea.h"
#include "ScriptCommands.h"

#include "ModelRegistry.h"
#include "ObjectData.h"
#include "ObjectLayout.h"
#include "AutomobileLayout.h"
#include "AutomobileLogic.h"
#include "Automobile.h"
#include "BikeLayout.h"
#include "BoatLayout.h"
#include "ColModel.h"
#include "VectorMath.h"
#include "DamageManager.h"
#include "Weapon.h"
#include "BaseModelInfo.h"
#include "PedModelInfo.h"
#include "VehicleModelInfo.h"
#include "skeleton.h"
#include <ctype.h>
#include "CollisionVector_native.h"
#include "AnimBlendAssociation.h"
#include "BulletInfo.h"
#include "CarAI.h"
#include "CarCtrl.h"
#include "CivilianPed.h"
#include "Cranes.h"
#include "DMAudio.h"
#include "Darkel.h"
#include "Explosion.h"
#include "Fire.h"
#include "Frontend.h"
#include "Garages.h"
#include "General.h"
#include "Heli.h"
#include "Hud.h"
#include "Messages.h"
#include "ParticleObject.h"
#include "PedRoutes.h"
#include "Phones.h"
#include "Pickups.h"
#include "Plane.h"
#include "Pools.h"
#include "Population.h"
#include "Radar.h"
#include "Record.h"
#include "RpAnimBlend.h"
#include "Rubbish.h"
#include "SpecialFX.h"
#include "Stats.h"
#include "Streaming.h"
#include "TxdStore.h"
#include "User.h"
#include "WaterLevel.h"
#include "World.h"
#include "Zones.h"
#include "Bike.h"
#include "Wanted.h"
#include "Camera.h"
#include "Pad.h"
#include "Weather.h"
#include "Gangs.h"
#include "CarGen.h"
#include "Particle.h"
#include "Text.h"
#include "Timer.h"
#include "OnscreenTimer.h"
#include "ModelIndices.h"
#include "WeaponInfo.h"
#include "AudioScriptObject.h"
#include "PlayerInfo.h"
#include "PlayerPed.h"
#include "Ped.h"
#include "Vehicle.h"
#include "Object.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "Physical.h"
#include "Placeable.h"
#include <string.h>

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define PLAYER(e) ((CPlayerPedData*)((CPedStruct*)ENTCHK(e, ENTCHK_PLAYER) + 1)) // rouz edit (Claude)
#define OBJ(e) (&((CObjectStruct*)ENTCHK(e, ENTCHK_OBJ))->object) // rouz edit (Claude)
#define AUTO(e) (&((CAutomobileStruct*)ENTCHK(e, ENTCHK_AUTO))->automobile) // rouz edit (Claude)
#define BIKE(e) (&((CBikeStruct*)ENTCHK(e, ENTCHK_BIKE))->bike) // rouz edit (Claude)
#define BOAT(e) (&((CBoatStruct*)ENTCHK(e, ENTCHK_BOAT))->boat) // rouz edit (Claude)
#define MOVESPEED(e) (*(CVector*)&PHYS(e)->m_vecMoveSpeed)
#define TURNSPEED(e) (*(CVector*)&PHYS(e)->m_vecTurnSpeed)
#define GetPointerToScriptVariable(ip, type) RunningScript_GetPointerToScriptVariable(self, ip, type)

// The C view of the running script's fields
#define SCR ((CRunningScriptData*)self)
#define CollectParameters(ip, n) RunningScript_CollectParameters(self, ip, n)
#define StoreParameters(ip, n) RunningScript_StoreParameters(self, ip, n)
#define UpdateCompareFlag(f) RunningScript_UpdateCompareFlag(self, f)
#define CollectNextParameterWithoutIncreasingPC(ip) RunningScript_CollectNextParameterWithoutIncreasingPC(self, ip)

// Script parameters seen as floats or vectors
#define PARAMF(i) (*(float*)&ScriptParams[i])
#define PARAMV(i) (*(CVector*)&ScriptParams[i])

// The world position of an entity
static CVector
EntityPos(void *e)
{
	CMatrix *m = MAT(e);
	CVector r = { m->px, m->py, m->pz };
	return r;
}

// Rotates a vector by an entity's matrix without translating it, as Multiply3x3
static CVector
EntityRotate(void *e, CVector v)
{
	CMatrix *m = MAT(e);
	CVector r = {
		m->rx*v.x + m->fx*v.y + m->ux*v.z,
		m->ry*v.x + m->fy*v.y + m->uy*v.z,
		m->rz*v.x + m->fz*v.y + m->uz*v.z };
	return r;
}

// Whether an entity lies within a 2D area, as CPlaceable::IsWithinArea
static bool
IsWithinArea(void *e, float x1, float y1, float x2, float y2)
{
	return Placeable_IsWithinArea2D(Entity_GetPlaceable((CEntity*)e), x1, y1, x2, y2);
}

// The heading of an entity's forward axis, as CVector::Heading
static float
FwdHeading(void *e)
{
	CMatrix *m = MAT(e);
	return Atan2(-m->fx, m->fy);
}

// Sets the heading of an entity, as CPlaceable::SetHeading
static void
SetEntityHeading(void *e, float angle)
{
	Placeable_SetHeading(Entity_GetPlaceable((CEntity*)e), angle);
}

// Reads a text label from the script, as CTheScripts::ReadTextLabelFromScript
static void
ReadTextLabelFromScript(uint32 *pIp, char *buf)
{
	strncpy(buf, (const char*)&TheScripts_ScriptSpace[*pIp], KEY_LENGTH_IN_SCRIPT);
}

// Reads a text key from the script and looks it up, as CTheScripts::GetTextByKeyFromScript
static wchar *
GetTextByKeyFromScript(uint32 *pIp)
{
	wchar *text = Text_Get(&TheText, (const char*)&TheScripts_ScriptSpace[*pIp]);
	*pIp += KEY_LENGTH_IN_SCRIPT;
	return text;
}

// Whether two vectors are exactly equal
static bool
VecEq(CVector a, float x, float y, float z)
{
	return a.x == x && a.y == y && a.z == z;
}

// Whether two vectors are exactly equal, as CVector::operator==
static bool
VecEqV(CVector a, CVector b)
{
	return a.x == b.x && a.y == b.y && a.z == b.z;
}

// Makes a vector
static CVector
Vec3(float x, float y, float z)
{
	CVector r = { x, y, z };
	return r;
}

// Scales a vector
static CVector
VecScale(CVector v, float f)
{
	CVector r = { v.x * f, v.y * f, v.z * f };
	return r;
}

// Transforms a point by a matrix, as CMatrix * CVector
static CVector
MatTimesVec(const CMatrix *m, CVector v)
{
	VectorMath3 in = { v.x, v.y, v.z };
	VectorMath3 r = VectorMath_MatrixTimesVector(m->f, in);
	return Vec3(r.x, r.y, r.z);
}

// Brings an angle in degrees into the positive range, as CRunningScript::LimitAngleOnCircle
static float
LimitAngleOnCircle(float angle)
{
	return angle < 0.0f ? angle + 360.0f : angle;
}

// The collision model of an entity, as CEntity::GetColModel
static CColModel *
EntityColModel(void *e)
{
	return (CColModel*)((CBaseModelInfoData*)ModelRegistry_Get(ENT(e)->m_modelIndex))->m_colModel;
}

// Whether an object placed with a matrix would collide with vehicles or peds, the check of ROTATE_OBJECT and SLIDE_OBJECT
static bool
ObjectBoxObstructed(void *pObject, const CMatrix *m, CVector pos)
{
	CColModel *pColModel = EntityColModel(pObject);
	CBox *bb = &pColModel->boundingBox;
	CVector cp1 = MatTimesVec(m, Vec3(bb->min.x, bb->min.y, bb->min.z));
	CVector cp2 = MatTimesVec(m, Vec3(bb->max.x, bb->min.y, bb->min.z));
	CVector cp3 = MatTimesVec(m, Vec3(bb->min.x, bb->max.y, bb->min.z));
	CVector cp4 = MatTimesVec(m, Vec3(bb->min.x, bb->min.y, bb->max.z));
	int16 collisions;
	World_FindObjectsIntersectingAngledCollisionBoxP(bb, m, &pos,
		ScriptArea_Min4(cp1.x, cp2.x, cp3.x, cp4.x),
		ScriptArea_Min4(cp1.y, cp2.y, cp3.y, cp4.y),
		ScriptArea_Max4(cp1.x, cp2.x, cp3.x, cp4.x),
		ScriptArea_Max4(cp1.y, cp2.y, cp3.y, cp4.y),
		&collisions, 2, nil, false, true, true, false, false);
	return collisions > 0;
}

// Finds the entity of a model closest to a point, looking in the world then in the big building lists
static CEntity *
FindClosestEntityOfType(int mi, CVector pos, float range, bool bObjects, bool bDummies)
{
	int16 total;
	CEntity* apEntities[16];
	World_FindObjectsOfTypeInRangeP(mi, &pos, range, true, &total, 16, apEntities, true, false, false, bObjects, bDummies);
	if (total == 0)
		World_FindObjectsOfTypeInBigBuildingListP(mi, LEVEL_GENERIC, &pos, range, true, &total, 16, apEntities);
	if (total == 0)
		World_FindObjectsOfTypeInBigBuildingListP(mi, Zones_GetLevelFromPosition(*(ZonesPosition*)&pos), &pos, range, true, &total, 16, apEntities);
	CEntity* pClosestEntity = nil;
	float min_dist = 2.0f * range;
	for (int i = 0; i < total; i++) {
		CVector epos = EntityPos(apEntities[i]);
		float dist = ScriptMath_Distance3D(epos.x, epos.y, epos.z, pos.x, pos.y, pos.z);
		if (dist < min_dist) {
			min_dist = dist;
			pClosestEntity = apEntities[i];
		}
	}
	return pClosestEntity;
}

#ifdef FIX_BUGS

static bool IsSlideObjectUsedWrongByScript(CVector posTarget, CVector slideBy)
{
	if (VecEq(posTarget, -559.476f, 784.807f, 23.279f) && VecEq(slideBy, 0.0f, 10.0f, 0.0f))
		return true; // G-Spotlight bottom elevator, east side
	if (VecEq(posTarget, -559.476f, 779.64f, 23.279f) && VecEq(slideBy, 0.0f, 10.0f, 0.0f))
		return true; // G-Spotlight bottom elevator, west side
	if (VecEq(posTarget, -553.563f, 790.595f, 97.917f) && VecEq(slideBy, 0.0f, 10.0f, 0.0f))
		return true; // G-Spotlight top elevator, east side
	if (VecEq(posTarget, -553.563f, 785.427f, 97.917f) && VecEq(slideBy, 0.0f, 10.0f, 0.0f))
		return true; // G-Spotlight top elevator, west side
	if (VecEq(posTarget, -866.689f, -572.095f, 15.573f) && VecEq(slideBy, 0.0f, 0.0f, 4.5f))
		return true; // Cherry Popper garage door
	return false;
}
#endif

int8
RunningScript_ProcessCommands800To899(CRunningScript *self, int32 command)
{
	uint32 *pIp = &SCR->m_nIp;
	CMatrix tmp_matrix;
	// A detached matrix, as the CMatrix constructor
	memset(&tmp_matrix, 0, sizeof(tmp_matrix));
	switch (command) {
	case COMMAND_IS_CHAR_IN_PLAYERS_GROUP:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				CPed* pLeader = (CPed*)World_Players[ScriptParams[1]].m_pPed;
		script_assert(pPed);
		script_assert(pLeader);
		UpdateCompareFlag(PED(pPed)->m_leader == pLeader && !PED(pPed)->bWaitForLeaderToComeCloser);
		return 0;
	}
	case COMMAND_EXPLODE_CHAR_HEAD:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		Ped_InflictDamage((CEntity*)pPed, nil, WEAPONTYPE_SNIPERRIFLE, 1000.0f, PEDPIECE_HEAD, 0);
		return 0;
	}
	case COMMAND_EXPLODE_PLAYER_HEAD:
	{
		CollectParameters(pIp, 1);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		Ped_InflictDamage((CEntity*)pPed, nil, WEAPONTYPE_SNIPERRIFLE, 1000.0f, PEDPIECE_HEAD, 0);
		return 0;
	}
	case COMMAND_ANCHOR_BOAT:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pBoat = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pBoat && VEH(pBoat)->m_vehType == VEHICLE_TYPE_BOAT);
		BOAT(pBoat)->m_bIsAnchored = (ScriptParams[1] != 0);
		return 0;
	}
	case COMMAND_SET_ZONE_GROUP:
	{
		char zone[KEY_LENGTH_IN_SCRIPT];
		ReadTextLabelFromScript(pIp, zone);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		CollectParameters(pIp, 2);
		int zone_id = Zones_FindZoneByLabelAndReturnIndex(zone, ZONE_INFO);
		if (zone_id < 0) {
			printf("Couldn't find zone - %s\n", zone);
			return 0;
		}
		while (zone_id >= 0) {
			Zones_SetPedGroup(zone_id, ScriptParams[0], ScriptParams[1]);
			zone_id = Zones_FindNextZoneByLabelAndReturnIndex(zone, ZONE_INFO);
		}
		return 0;
	}
	case COMMAND_START_CAR_FIRE:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		CVector firePos = EntityPos(pVehicle);
		ScriptParams[0] = FireManager_StartScriptFire(&gFireManager, &firePos, (CEntity*)pVehicle, 0.8f, 1);
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_START_CHAR_FIRE:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		CVector firePos = EntityPos(pPed);
		ScriptParams[0] = FireManager_StartScriptFire(&gFireManager, &firePos, (CEntity*)pPed, 0.8f, 1);
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_GET_RANDOM_CAR_OF_TYPE_IN_AREA:
	{
		CollectParameters(pIp, 5);
		int handle = -1;
				// Access raw storage through the C store or pool API
		uint32 i = CPool_GetSize(Pools_GetVehiclePool());
				float infX = PARAMF(0);
		float infY = PARAMF(1);
		float supX = PARAMF(2);
		float supY = PARAMF(3);
		while (i--) {
						// Access raw storage through the C store or pool API
			CVehicle* pVehicle = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
						if (!pVehicle)
				continue;
			if (Vehicle_GetAppearanceOf(pVehicle) != VEHICLE_APPEARANCE_CAR && Vehicle_GetAppearanceOf(pVehicle) != VEHICLE_APPEARANCE_BIKE)
				continue;
			if (!ENT(pVehicle)->bUsesCollision)
				continue;
			if (ScriptParams[4] != ENT(pVehicle)->m_modelIndex && ScriptParams[4] >= 0)
				continue;
			if (VEH(pVehicle)->VehicleCreatedBy != RANDOM_VEHICLE)
				continue;
			if (!IsWithinArea(pVehicle, infX, infY, supX, supY))
				continue;
						// Access raw storage through the C store or pool API
			handle = CPool_GetIndex(Pools_GetVehiclePool(), pVehicle);
						VEH(pVehicle)->VehicleCreatedBy = MISSION_VEHICLE;
			++CarCtrl_NumMissionCars;
			--CarCtrl_NumRandomCars;
			if (SCR->m_bIsMissionScript)
				TheScripts_MissionCleanUpAddEntityToList(handle, CLEANUP_CAR);
		}
		ScriptParams[0] = handle;
		StoreParameters(pIp, 1);
		return 0;
	}
	/*
	case COMMAND_GET_RANDOM_CAR_OF_TYPE_IN_ZONE:
	{
		char zone[KEY_LENGTH_IN_SCRIPT];
		CTheScripts::ReadTextLabelFromScript(pIp, zone);
		int zone_id = Zones_FindZoneByLabelAndReturnIndex(zone, ZONE_DEFAULT);
		if (zone_id != -1)
			*pIp += KEY_LENGTH_IN_SCRIPT;
		CZone* pZone = Zones_GetNavigationZone(zone_id);
		CollectParameters(pIp, 1);
		int handle = -1;
				// Access raw storage through the C store or pool API
		uint32 i = CPool_GetSize(CPools::GetVehiclePool());
				while (i--) {
						// Access raw storage through the C store or pool API
			CVehicle* pVehicle = ((CVehicle*)CPool_GetSlot(CPools::GetVehiclePool(), i));
						if (!pVehicle)
				continue;
			if (ScriptParams[0] != ENT(pVehicle)->m_modelIndex && ScriptParams[0] >= 0)
				continue;
			if (VEH(pVehicle)->VehicleCreatedBy != RANDOM_VEHICLE)
				continue;
			if (!Zones_PointLiesWithinZone(ZonesPosition_FromVector(*(&EntityPos(pVehicle))), pZone))
				continue;
						// Access raw storage through the C store or pool API
			handle = CPool_GetIndex(CPools::GetVehiclePool(), pVehicle);
						VEH(pVehicle)->VehicleCreatedBy = MISSION_VEHICLE;
			++CCarCtrl::NumMissionCars;
			--CCarCtrl::NumRandomCars;
			if (SCR->m_bIsMissionScript)
				CTheScripts::MissionCleanUp.AddEntityToList(handle, CLEANUP_CAR);
		}
		ScriptParams[0] = handle;
		StoreParameters(pIp, 1);
		return 0;
	}
	*/
	case COMMAND_HAS_RESPRAY_HAPPENED:
	{
		CollectParameters(pIp, 1);
		UpdateCompareFlag(Garages_HasResprayHappened(ScriptParams[0]));
		return 0;
	}
	case COMMAND_SET_CAMERA_ZOOM:
	{
		CollectParameters(pIp, 1);
		if (Camera_GetActiveCamMode() == CAMERA_MODE_FOLLOWPED)
			Camera_SetZoomValueFollowPedScript(ScriptParams[0]);
		else if (Camera_GetActiveCamMode() == CAMERA_MODE_CAM_ON_A_STRING)
			Camera_SetZoomValueCamStringScript(ScriptParams[0]);
		return 0;
	}
	case COMMAND_CREATE_PICKUP_WITH_AMMO:
	{
		CollectParameters(pIp, 6);
		int16 model = ScriptParams[0];
		if (model < 0)
			model = TheScripts_UsedObjectArray[-model].index;
		CVector pos = PARAMV(3);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y) + PICKUP_PLACEMENT_OFFSET;
		Pickups_GetActualPickupIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
		ScriptParams[0] = Pickups_GenerateNewOneEx(pos, model, ScriptParams[1], ScriptParams[2], 0, false, nil);
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_SET_CAR_RAM_CAR:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
				// Access raw storage through the C store or pool API
		CVehicle* pTarget = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[1]));
				script_assert(pTarget);
		CarAI_TellCarToRamOtherCar(pVehicle, pTarget);
		return 0;
	}
	/*
	case COMMAND_SET_CAR_BLOCK_CAR:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
				// Access raw storage through the C store or pool API
		CVehicle* pTarget = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[1]));
				script_assert(pTarget);
		CCarAI::TellCarToBlockOtherCar(pVehicle, pTarget);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_CATCH_TRAIN:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjective(pPed, OBJECTIVE_CATCH_TRAIN);
		return 0;
	}
	*/
#ifdef GTA_SCRIPT_COLLECTIVE
	case COMMAND_SET_COLL_OBJ_CATCH_TRAIN:
		CollectParameters(pIp, 1);
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_CATCH_TRAIN);
		return 0;
#endif
	case COMMAND_SET_PLAYER_NEVER_GETS_TIRED:
	{
		CollectParameters(pIp, 2);
		CPlayerInfo* pPlayer = &World_Players[ScriptParams[0]];
		pPlayer->m_bInfiniteSprint = (ScriptParams[1] != 0);
		return 0;
	}
	case COMMAND_SET_PLAYER_FAST_RELOAD:
	{
		CollectParameters(pIp, 2);
		CPlayerInfo* pPlayer = &World_Players[ScriptParams[0]];
		pPlayer->m_bFastReload = (ScriptParams[1] != 0);
		return 0;
	}
	case COMMAND_SET_CHAR_BLEEDING:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		PED(pPed)->bPedIsBleeding = (ScriptParams[1] != 0);
		return 0;
	}
	/*
	case COMMAND_SET_CAR_FUNNY_SUSPENSION:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		// no action
		return 0;
	}
	case COMMAND_SET_CAR_BIG_WHEELS:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		script_assert(VEH(pVehicle)->m_vehType == VEHICLE_TYPE_CAR);
		CAutomobile* pCar = (CAutomobile*)pVehicle;
		pCar->bBigWheels = (ScriptParams[1] != 0);
		return 0;
	}
	*/
	case COMMAND_SET_FREE_RESPRAYS:
		CollectParameters(pIp, 1);
		Garages_SetFreeRespraysC(ScriptParams[0] != 0);
		return 0;
	case COMMAND_SET_PLAYER_VISIBLE:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		ENT(pPed)->bIsVisible = (ScriptParams[1] != 0);
		return 0;
	}
	case COMMAND_SET_CHAR_VISIBLE:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		ENT(pPed)->bIsVisible = (ScriptParams[1] != 0);
		return 0;
	}
	/*
	case COMMAND_SET_CAR_VISIBLE:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		ENT(pVehicle)->bIsVisible = (ScriptParams[1] != 0);
		return 0;
	}
	*/
	case COMMAND_IS_AREA_OCCUPIED:
	{
		CollectParameters(pIp, 11);
		float infX = PARAMF(0);
		float infY = PARAMF(1);
		float infZ = PARAMF(2);
		float supX = PARAMF(3);
		float supY = PARAMF(4);
		float supZ = PARAMF(5);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infX, &supX);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infY, &supY);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infZ, &supZ);
		int16 total;
		CVector vecInf = Vec3(infX, infY, infZ);
		CVector vecSup = Vec3(supX, supY, supZ);
		World_FindObjectsIntersectingCubeP(&vecInf, &vecSup, &total, 2, nil,
			!!ScriptParams[6], !!ScriptParams[7], !!ScriptParams[8], !!ScriptParams[9], !!ScriptParams[10]);
		UpdateCompareFlag(total > 0);
		return 0;
	}
	/*
	case COMMAND_START_DRUG_RUN:
		CPlane::CreateIncomingCesna();
		return 0;
	case COMMAND_HAS_DRUG_RUN_BEEN_COMPLETED:
		UpdateCompareFlag(CPlane::HasCesnaLanded());
		return 0;
	case COMMAND_HAS_DRUG_PLANE_BEEN_SHOT_DOWN:
		UpdateCompareFlag(CPlane::HasCesnaBeenDestroyed());
		return 0;
	case COMMAND_SAVE_PLAYER_FROM_FIRES:
		CollectParameters(pIp, 1);
		FireManager_ExtinguishPoint(&gFireManager,Fire_VectorFromNative(CWorld::Players[ScriptParams[0]].GetPos()), 3.0f);
		return 0;
	*/
	case COMMAND_DISPLAY_TEXT:
	{
		CollectParameters(pIp, 2);
		wchar* text = GetTextByKeyFromScript(pIp);
		TheScripts_IntroTextLines[TheScripts_NumberOfIntroTextLinesThisFrame].m_fAtX = PARAMF(0);
		TheScripts_IntroTextLines[TheScripts_NumberOfIntroTextLinesThisFrame].m_fAtY = PARAMF(1);
		uint16 len = Messages_GetWideStringLength(text);
		for (uint16 i = 0; i < len; i++)
			TheScripts_IntroTextLines[TheScripts_NumberOfIntroTextLinesThisFrame].m_Text[i] = text[i];
		for (uint16 i = len; i < SCRIPT_TEXT_MAX_LENGTH; i++)
			TheScripts_IntroTextLines[TheScripts_NumberOfIntroTextLinesThisFrame].m_Text[i] = 0;
		++TheScripts_NumberOfIntroTextLinesThisFrame;
		return 0;
	}
	case COMMAND_SET_TEXT_SCALE:
	{
		CollectParameters(pIp, 2);
		TheScripts_IntroTextLines[TheScripts_NumberOfIntroTextLinesThisFrame].m_fScaleX = PARAMF(0);
		TheScripts_IntroTextLines[TheScripts_NumberOfIntroTextLinesThisFrame].m_fScaleY = PARAMF(1);
		return 0;
	}
	case COMMAND_SET_TEXT_COLOUR:
	{
		CollectParameters(pIp, 4);
		TheScripts_IntroTextLines[TheScripts_NumberOfIntroTextLinesThisFrame].m_sColor =
			RGBA_Make(ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3]);
		return 0;
	}
	case COMMAND_SET_TEXT_JUSTIFY:
	{
		CollectParameters(pIp, 1);
		TheScripts_IntroTextLines[TheScripts_NumberOfIntroTextLinesThisFrame].m_bJustify = (ScriptParams[0] != 0);
		return 0;
	}
	case COMMAND_SET_TEXT_CENTRE:
	{
		CollectParameters(pIp, 1);
		TheScripts_IntroTextLines[TheScripts_NumberOfIntroTextLinesThisFrame].m_bCentered = (ScriptParams[0] != 0);
		return 0;
	}
	case COMMAND_SET_TEXT_WRAPX:
	{
		CollectParameters(pIp, 1);
		TheScripts_IntroTextLines[TheScripts_NumberOfIntroTextLinesThisFrame].m_fWrapX = PARAMF(0);
		return 0;
	}
	/*
	case COMMAND_SET_TEXT_CENTRE_SIZE:
	{
		CollectParameters(pIp, 1);
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fCenterSize = PARAMF(0);
		return 0;
	}
	*/
	case COMMAND_SET_TEXT_BACKGROUND:
	{
		CollectParameters(pIp, 1);
		TheScripts_IntroTextLines[TheScripts_NumberOfIntroTextLinesThisFrame].m_bBackground = (ScriptParams[0] != 0);
		return 0;
	}
	/*
	case COMMAND_SET_TEXT_BACKGROUND_COLOUR:
	{
		CollectParameters(pIp, 4);
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_sBackgroundColor =
			RGBA_Make(ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3]);
		return 0;
	}
	case COMMAND_SET_TEXT_BACKGROUND_ONLY_TEXT:
	{
		CollectParameters(pIp, 1);
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bBackgroundOnly = (ScriptParams[0] != 0);
		return 0;
	}
	*/
	case COMMAND_SET_TEXT_PROPORTIONAL:
	{
		CollectParameters(pIp, 1);
		TheScripts_IntroTextLines[TheScripts_NumberOfIntroTextLinesThisFrame].m_bTextProportional = (ScriptParams[0] != 0);
		return 0;
	}
	/*
	case COMMAND_SET_TEXT_FONT:
	{
		CollectParameters(pIp, 1);
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_nFont = ScriptParams[0];
		return 0;
	}
	case COMMAND_INDUSTRIAL_PASSED:
		Stats_IndustrialPassed = true;
		DMAudio_PlayRadioAnnouncement(STREAMED_SOUND_ANNOUNCE_COMMERCIAL_OPEN);
		return 0;
	case COMMAND_COMMERCIAL_PASSED:
		Stats_CommercialPassed = true;
		DMAudio_PlayRadioAnnouncement(STREAMED_SOUND_ANNOUNCE_SUBURBAN_OPEN);
		return 0;
	case COMMAND_SUBURBAN_PASSED:
		Stats_SuburbanPassed = true;
		return 0;
	*/
	case COMMAND_ROTATE_OBJECT:
	{
		CollectParameters(pIp, 4);
				// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
				script_assert(pObject);
		float heading = LimitAngleOnCircle(
			RADTODEG(Atan2(-MAT(pObject)->fx, MAT(pObject)->fy)));
		float headingTarget = PARAMF(1);
#ifdef FIX_BUGS
		float rotateBy = PARAMF(2) * Timer_GetTimeStepFix();
#else
		float rotateBy = PARAMF(2);
#endif
		if (headingTarget == heading) { // using direct comparasion here is fine
			UpdateCompareFlag(true);
			return 0;
		}
		// Delegate the new heading to the C implementation
		float newHeading = ScriptArea_RotateObjectHeading(heading, headingTarget, rotateBy);
		bool obstacleInPath = false;
		if (ScriptParams[3]) {
			CVector pos = EntityPos(pObject);
			// Rotate around Z at the object's position, as CMatrix::SetRotateZ then adding the position
			MatrixMath_SetRotateZOnly(tmp_matrix.f, DEGTORAD(newHeading));
			tmp_matrix.px = pos.x;
			tmp_matrix.py = pos.y;
			tmp_matrix.pz = pos.z;
			if (ObjectBoxObstructed(pObject, &tmp_matrix, pos))
				obstacleInPath = true;
		}
		if (obstacleInPath) {
			UpdateCompareFlag(true);
			return 0;
		}
		SetEntityHeading(pObject, DEGTORAD(newHeading));
		Matrix_UpdateRW(MAT(pObject));
		Entity_UpdateRwFrame((CEntity*)pObject);
		UpdateCompareFlag(newHeading == headingTarget); // using direct comparasion here is fine
		return 0;
	}
	case COMMAND_SLIDE_OBJECT:
	{
		CollectParameters(pIp, 8);
				// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
				script_assert(pObject);
		CVector pos = EntityPos(pObject);
		CVector posTarget = PARAMV(1);
		CVector slideBy = PARAMV(4);
#ifdef FIX_BUGS
		// the check is a hack for original script, where some objects are moved
		// via SLIDE_OBJECT instead of SET_OBJECT_POSITION
		// assuming the slide will take exactly one frame, which is true
		// only without accounting time step (which is a bug)
		if (!IsSlideObjectUsedWrongByScript(posTarget, slideBy))
			slideBy = VecScale(slideBy, Timer_GetTimeStepFix());
#endif
		if (VecEqV(posTarget, pos)) { // using direct comparasion here is fine
			UpdateCompareFlag(true);
			return 0;
		}
		// Delegate the new position to the C implementation
		CVector newPosition;
		newPosition.x = ScriptArea_SlideAxis(pos.x, posTarget.x, slideBy.x);
		newPosition.y = ScriptArea_SlideAxis(pos.y, posTarget.y, slideBy.y);
		newPosition.z = ScriptArea_SlideAxis(pos.z, posTarget.z, slideBy.z);
		bool obstacleInPath = false;
		if (ScriptParams[7]) {
			// Copy the object's orientation and move it to the new position
			memcpy(tmp_matrix.f, MAT(pObject)->f, sizeof(tmp_matrix.f));
			tmp_matrix.px = newPosition.x;
			tmp_matrix.py = newPosition.y;
			tmp_matrix.pz = newPosition.z;
			if (ObjectBoxObstructed(pObject, &tmp_matrix, newPosition))
				obstacleInPath = true;
		}
		if (obstacleInPath) {
			UpdateCompareFlag(true);
			return 0;
		}
		Entity_Teleport((CEntity*)pObject, &newPosition);
		UpdateCompareFlag(VecEqV(newPosition, posTarget)); // using direct comparasion here is fine
		return 0;
	}
	case COMMAND_REMOVE_CHAR_ELEGANTLY:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				if (pPed && PED(pPed)->CharCreatedBy == MISSION_CHAR){
			World_RemoveReferencesToDeletedObject((CEntity*)pPed);
			if (PED(pPed)->bInVehicle && PED(pPed)->m_pMyVehicle)
				TheScripts_RemoveThisPed(pPed);
			else{
				PED(pPed)->CharCreatedBy = RANDOM_CHAR;
				PED(pPed)->bRespondsToThreats = true;
				PED(pPed)->bScriptObjectiveCompleted = false;
				Ped_ClearLeader(pPed);
				--Population_nTotalMissionPeds; // rouz edit (ChatGPT)
				PED(pPed)->bFadeOut = true;
				World_RemoveReferencesToDeletedObject((CEntity*)pPed);
			}
		}
		if (SCR->m_bIsMissionScript)
			TheScripts_MissionCleanUpRemoveEntityFromList(ScriptParams[0], CLEANUP_CHAR);
		return 0;
	}
	case COMMAND_SET_CHAR_STAY_IN_SAME_PLACE:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		PED(pPed)->bKindaStayInSamePlace = (ScriptParams[1] != 0);
		return 0;
	}
	/*
	case COMMAND_IS_NASTY_GAME:
		UpdateCompareFlag(Game_nastyGame);
		return 0;
	*/
	case COMMAND_UNDRESS_CHAR:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		char name[KEY_LENGTH_IN_SCRIPT];
		ReadTextLabelFromScript(pIp, name);
		for (int i = 0; i < KEY_LENGTH_IN_SCRIPT; i++)
			name[i] = tolower(name[i]);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		Ped_Undress(pPed, name);
		return 0;
	}
	case COMMAND_DRESS_CHAR:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		Ped_Dress(pPed);
		return 0;
	}
	/*
	case COMMAND_START_CHASE_SCENE:
		CollectParameters(pIp, 1);
		Timer_Suspend();
		CStreaming::DeleteAllRwObjects();
		RecordChase_StartChaseScene(PARAMF(0)); // rouz edit (ChatGPT)
		Timer_Resume();
		return 0;
	case COMMAND_STOP_CHASE_SCENE:
		RecordChase_CleanUpChaseScene(); // rouz edit (ChatGPT)
		return 0;
	case COMMAND_IS_EXPLOSION_IN_AREA:
	{
		CollectParameters(pIp, 7);
		float infX = PARAMF(1);
		float infY = PARAMF(2);
		float infZ = PARAMF(3);
		float supX = PARAMF(4);
		float supY = PARAMF(5);
		float supZ = PARAMF(6);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infX, &supX);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infY, &supY);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infZ, &supZ);
		// Call the standalone explosion area check
		UpdateCompareFlag(Explosion_TestForExplosionInArea((eExplosionType)ScriptParams[0],
			infX, supX, infY, supY, infZ, supZ));
		return 0;
	}
	case COMMAND_IS_EXPLOSION_IN_ZONE:
	{
		CollectParameters(pIp, 1);
		char zone[KEY_LENGTH_IN_SCRIPT];
		CTheScripts::ReadTextLabelFromScript(pIp, zone);
		int zone_id = Zones_FindZoneByLabelAndReturnIndex(zone, ZONE_DEFAULT);
		if (zone_id != -1)
			*pIp += KEY_LENGTH_IN_SCRIPT;
		CZone* pZone = Zones_GetNavigationZone(zone_id);
		// Call the standalone explosion area check
		UpdateCompareFlag(Explosion_TestForExplosionInArea((eExplosionType)ScriptParams[0],
			pZone->minx, pZone->maxx, pZone->miny, pZone->maxy, pZone->minz, pZone->maxz));
		return 0;
	}
	case COMMAND_START_DRUG_DROP_OFF:
		CPlane::CreateDropOffCesna();
		return 0;
	case COMMAND_HAS_DROP_OFF_PLANE_BEEN_SHOT_DOWN:
		UpdateCompareFlag(CPlane::HasDropOffCesnaBeenShotDown());
		return 0;
	case COMMAND_FIND_DROP_OFF_PLANE_COORDINATES:
	{
		CVector pos = CPlane::FindDropOffCesnaCoordinates();
		PARAMV(0) = pos;
		StoreParameters(pIp, 3);
		return 0;
	}
	case COMMAND_CREATE_FLOATING_PACKAGE:
	{
		CollectParameters(pIp, 3);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y) + PICKUP_PLACEMENT_OFFSET;
		ScriptParams[0] = CPickups::GenerateNewOne(pos, MI_FLOATPACKAGE1, PICKUP_FLOATINGPACKAGE, 0);
		StoreParameters(pIp, 1);
		return 0;
	}
	*/
	case COMMAND_PLACE_OBJECT_RELATIVE_TO_CAR:
	{
		CollectParameters(pIp, 5);
				// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
				script_assert(pObject);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[1]));
				script_assert(pVehicle);
		CVector offset = PARAMV(2);
		Physical_PlacePhysicalRelativeToOtherPhysical((CEntity*)pVehicle, (CEntity*)pObject, &offset);
		return 0;
	}
	case COMMAND_MAKE_OBJECT_TARGETTABLE:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
				script_assert(pObject);
		CPlayerPed* pPlayerPed = World_Players[World_PlayerInFocus].m_pPed;
		script_assert(pPlayerPed);
		PlayerPed_MakeObjectTargettable(pPlayerPed, ScriptParams[0]);
		return 0;
	}
	case COMMAND_ADD_ARMOUR_TO_PLAYER:
	{
		CollectParameters(pIp, 2);
		CPlayerPed* pPlayerPed = World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPlayerPed);
		// Delegate the armour to the C implementation
		PED(pPlayerPed)->m_fArmour = ScriptMath_ArmourAfterAdd(PED(pPlayerPed)->m_fArmour, ScriptParams[1], World_Players[ScriptParams[0]].m_nMaxArmour);
		return 0;
	}
	case COMMAND_ADD_ARMOUR_TO_CHAR:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		// Delegate the armour to the C implementation
		PED(pPed)->m_fArmour = ScriptMath_ArmourAfterAdd(PED(pPed)->m_fArmour, ScriptParams[1], 100.0f);
		return 0;
	}
	case COMMAND_OPEN_GARAGE:
	{
		CollectParameters(pIp, 1);
		Garages_OpenGarageC(ScriptParams[0]);
		return 0;
	}
	case COMMAND_CLOSE_GARAGE:
	{
		CollectParameters(pIp, 1);
		Garages_CloseGarageC(ScriptParams[0]);
		return 0;
	}
	case COMMAND_WARP_CHAR_FROM_CAR_TO_COORD:
	{
		CollectParameters(pIp, 4);
				// Access raw storage through the C store or pool API
		CPed *pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		CVector pos = PARAMV(1);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		if (PED(pPed)->bInVehicle){
			CVehicle* pMyVehicle = PED(pPed)->m_pMyVehicle;
			if (VEH(pMyVehicle)->bIsBus)
				PED(pPed)->bRenderPedInCar = true;
			if (VEH(pMyVehicle)->pDriver == pPed){
				Vehicle_RemoveDriver(pMyVehicle);
				ENT(pMyVehicle)->m_status = STATUS_ABANDONED;
				VEH(pMyVehicle)->bEngineOn = false;
				VEH(pMyVehicle)->AutoPilot.m_nCruiseSpeed = 0;
				MOVESPEED(pMyVehicle) = Vec3(0.0f, 0.0f, -0.00001f);
				TURNSPEED(pMyVehicle) = Vec3(0.0f, 0.0f, 0.0f);
			}else{
				Vehicle_RemovePassenger(pMyVehicle, pPed);
			}
			if (PED(pPed)->m_vehDoor) {
				if (PED(pPed)->m_nPedState == PED_EXIT_CAR || PED(pPed)->m_nPedState == PED_DRAG_FROM_CAR) {
					uint8 flags = 0;
					if (VEH(pMyVehicle)->m_vehType == VEHICLE_TYPE_BIKE) {
						if (PED(pPed)->m_vehDoor == CAR_DOOR_LF ||
							PED(pPed)->m_vehDoor == CAR_DOOR_RF ||
							PED(pPed)->m_vehDoor == CAR_WINDSCREEN)
							flags = CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_RF;
						else if (PED(pPed)->m_vehDoor == CAR_DOOR_LR ||
							PED(pPed)->m_vehDoor == CAR_DOOR_RR)
							flags = CAR_DOOR_FLAG_LR | CAR_DOOR_FLAG_RR;
					}
					else {
						switch (PED(pPed)->m_vehDoor) {
						case CAR_DOOR_LF:
							flags = VEH(pMyVehicle)->m_nNumMaxPassengers != 0 ? CAR_DOOR_FLAG_LF : CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_LR;
							break;
						case CAR_DOOR_LR:
							flags = VEH(pMyVehicle)->m_nNumMaxPassengers != 0 ? CAR_DOOR_FLAG_LR : CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_LR;
							break;
						case CAR_DOOR_RF:
							flags = CAR_DOOR_FLAG_RF;
							break;
						case CAR_DOOR_RR:
							flags = CAR_DOOR_FLAG_RR;
							break;
						}
					}
					VEH(pMyVehicle)->m_nGettingOutFlags &= ~flags;
					Vehicle_ProcessOpenDoor(pMyVehicle, PED(pPed)->m_vehDoor, ANIM_STD_NUM, 0.0f);
				}
			}
		}
		Ped_RemoveInCarAnims(pPed);
		PED(pPed)->bInVehicle = false;
		PED(pPed)->m_pMyVehicle = nil;
		Ped_SetPedState((CEntity*)pPed, PED_IDLE);
		PED(pPed)->m_nLastPedState = PED_NONE;
		ENT(pPed)->bUsesCollision = true;
		MOVESPEED(pPed) = Vec3(0.0f, 0.0f, 0.0f);
		Ped_ReplaceWeaponWhenExitingVehicle(pPed);
		if (PED(pPed)->m_pVehicleAnim)
			PED(pPed)->m_pVehicleAnim->blendDelta = -1000.0f;
		PED(pPed)->m_pVehicleAnim = nil;
		Ped_RestartNonPartialAnims(pPed);
		Ped_SetMoveState((CEntity*)pPed, PEDMOVE_NONE);
		// Use the complete C animation manager at the original call boundary
		AnimManager_BlendAnimation((RpClump*)ENT(pPed)->m_rwObject, PED(pPed)->m_animGroup, ANIM_STD_IDLE, 1000.0f);
		pos.z += Entity_GetDistanceFromCentreOfMassToBaseOfModel(ENT(pPed));
		Entity_Teleport((CEntity*)pPed, &pos);
		TheScripts_ClearSpaceForMissionEntityP(&pos, (CEntity*)pPed);
		return 0;
	}
	case COMMAND_SET_VISIBILITY_OF_CLOSEST_OBJECT_OF_TYPE:
	{
		CollectParameters(pIp, 6);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		float range = PARAMF(3);
		int mi = ScriptParams[4] < 0 ? TheScripts_UsedObjectArray[-ScriptParams[4]].index : ScriptParams[4];
		CEntity* pClosestEntity = FindClosestEntityOfType(mi, pos, range, true, true);
		if (pClosestEntity) {
			ENT(pClosestEntity)->bIsVisible = (ScriptParams[5] != 0);
			TheScripts_AddToInvisibilitySwapArray(pClosestEntity, ScriptParams[5] != 0);
		}
		return 0;
	}
	/*
	case COMMAND_HAS_CHAR_SPOTTED_CHAR:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
				// Access raw storage through the C store or pool API
		CPed* pTarget = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[1]));
				script_assert(pTarget);
		UpdateCompareFlag(pPed->OurPedCanSeeThisOne(pTarget));
		return 0;
	}
	*/
	case COMMAND_SET_CHAR_OBJ_HAIL_TAXI:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjective(pPed, OBJECTIVE_HAIL_TAXI);
		return 0;
	}
	case COMMAND_HAS_OBJECT_BEEN_DAMAGED:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
				script_assert(pObject);
		UpdateCompareFlag(ENT(pObject)->bRenderDamaged || !ENT(pObject)->bIsVisible);
		return 0;
	}
	/*
	case COMMAND_START_KILL_FRENZY_HEADSHOT:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 8);
		Darkel_StartFrenzy((eWeaponType)ScriptParams[0], ScriptParams[1], ScriptParams[2],
			ScriptParams[3], text, ScriptParams[4], ScriptParams[5],
			ScriptParams[6], ScriptParams[7] != 0, true);
		return 0;
	}
	case COMMAND_ACTIVATE_MILITARY_CRANE:
	{
		CollectParameters(pIp, 10);
		float infX = PARAMF(2);
		float infY = PARAMF(3);
		float supX = PARAMF(4);
		float supY = PARAMF(5);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infX, &supX);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infY, &supY);
		CCranes::ActivateCrane(infX, supX, infY, supY,
			PARAMF(6), PARAMF(7), PARAMF(8),
			DEGTORAD(PARAMF(9)), false, true,
			PARAMF(0), PARAMF(1));
		return 0;
	}
	*/
	case COMMAND_WARP_PLAYER_INTO_CAR:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[1]));
				script_assert(pVehicle);
		Ped_SetObjectiveEntity(pPed, OBJECTIVE_ENTER_CAR_AS_DRIVER, pVehicle);
		Ped_WarpPedIntoCar(pPed, pVehicle);
		return 0;
	}
	case COMMAND_WARP_CHAR_INTO_CAR:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[1]));
				script_assert(pVehicle);
		Ped_SetObjectiveEntity(pPed, OBJECTIVE_ENTER_CAR_AS_DRIVER, pVehicle);
		Ped_WarpPedIntoCar(pPed, pVehicle);
		return 0;
	}
	//case COMMAND_SWITCH_CAR_RADIO:
	//case COMMAND_SET_AUDIO_STREAM:
	case COMMAND_PRINT_WITH_2_NUMBERS_BIG:
	{
		wchar* text = GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 4);
		Messages_AddBigMessageWithNumber(text, ScriptParams[2], ScriptParams[3] - 1, ScriptParams[0], ScriptParams[1], -1, -1, -1, -1);
		return 0;
	}
	/*
	case COMMAND_PRINT_WITH_3_NUMBERS_BIG:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 5);
		Messages_AddBigMessageWithNumber(text, ScriptParams[3], ScriptParams[4] - 1, ScriptParams[0], ScriptParams[1], ScriptParams[2], -1, -1, -1);
		return 0;
	}
	case COMMAND_PRINT_WITH_4_NUMBERS_BIG:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 6);
		Messages_AddBigMessageWithNumber(text, ScriptParams[4], ScriptParams[5] - 1, ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], -1, -1);
		return 0;
	}
	case COMMAND_PRINT_WITH_5_NUMBERS_BIG:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 7);
		Messages_AddBigMessageWithNumber(text, ScriptParams[5], ScriptParams[6] - 1, ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4], -1);
		return 0;
	}
	case COMMAND_PRINT_WITH_6_NUMBERS_BIG:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 8);
		Messages_AddBigMessageWithNumber(text, ScriptParams[6], ScriptParams[7] - 1, ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4], ScriptParams[5]);
		return 0;
	}
	*/
	case COMMAND_SET_CHAR_WAIT_STATE:
	{
		CollectParameters(pIp, 3);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		Ped_SetWaitState((CEntity*)pPed, ScriptParams[1], ScriptParams[2] >= 0 ? &ScriptParams[2] : nil);
		return 0;
	}
	case COMMAND_SET_CAMERA_BEHIND_PLAYER:
		Camera_SetCameraDirectlyBehindForFollowPed_CamOnAString();
		return 0;
	/*
	case COMMAND_SET_MOTION_BLUR:
		CollectParameters(pIp, 1);
		TheCamera.SetMotionBlur(0, 0, 0, 0, ScriptParams[0]);
		return 0;
	case COMMAND_PRINT_STRING_IN_STRING:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* string = CTheScripts::GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 2);
		Messages_AddMessageWithString(text, ScriptParams[0], ScriptParams[1], string);
		return 0;
	}
	*/
	case COMMAND_CREATE_RANDOM_CHAR:
	{
		CollectParameters(pIp, 3);
		CZoneInfo zoneinfo;
		Zones_GetZoneInfoForTimeOfDay(*(ZonesPosition*)PlayerInfo_GetPosP(&World_Players[World_PlayerInFocus]), &zoneinfo);
		int mi;
		ePedType pedtype = PEDTYPE_COP;
		int attempt = 0;
		while (pedtype != PEDTYPE_CIVMALE && pedtype != PEDTYPE_CIVFEMALE && attempt < 5) {
			mi = Population_ChooseCivilianOccupation(zoneinfo.pedGroup); // rouz edit (ChatGPT)
			if (ModelInfo_GetRwObject(ModelRegistry_Get(mi))) // rouz edit (ChatGPT)
				pedtype = ((PedModelInfoC*)ModelRegistry_Get(mi))->m_pedType; // rouz edit (ChatGPT)
			attempt++;
		}
		if (!ModelInfo_GetRwObject(ModelRegistry_Get(mi))) { // rouz edit (ChatGPT)
			mi = MI_MALE01;
			pedtype = ((PedModelInfoC*)ModelRegistry_Get(mi))->m_pedType; // rouz edit (ChatGPT)
		}
		// Allocate the scripted ambient ped without invoking C++ new.
				// Access raw storage through the C store or pool API
		CPed* ped = ((CPed*)CPool_New(Pools_GetPedPool()));
				assert(ped);
		CivilianPed_ConstructInSlot(ped, pedtype, mi);
		PED(ped)->CharCreatedBy = MISSION_CHAR;
		PED(ped)->bRespondsToThreats = false;
		PED(ped)->bAllowMedicsToReviveMe = false;
		PED(ped)->bIsPlayerFriend = false;
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		pos.z += 1.0f;
		// Place the new ped
		MAT(ped)->px = pos.x;
		MAT(ped)->py = pos.y;
		MAT(ped)->pz = pos.z;
		Placeable_SetOrientation(Entity_GetPlaceable((CEntity*)ped), 0.0f, 0.0f, 0.0f);
		TheScripts_ClearSpaceForMissionEntityP(&pos, (CEntity*)ped);
		if (SCR->m_bIsMissionScript)
			ENT(ped)->bIsStaticWaitingForCollision = true;
		World_Add((CEntity*)ped);
		PHYS(ped)->m_nZoneLevel = Zones_GetLevelFromPosition(*(ZonesPosition*)&pos);
		Population_nTotalMissionPeds++; // rouz edit (ChatGPT)
				// Access raw storage through the C store or pool API
		ScriptParams[0] = CPool_GetIndex(Pools_GetPedPool(), ped);
				StoreParameters(pIp, 1);
		if (SCR->m_bIsMissionScript)
			TheScripts_MissionCleanUpAddEntityToList(ScriptParams[0], CLEANUP_CHAR);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_STEAL_ANY_CAR:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjective(pPed, OBJECTIVE_STEAL_ANY_CAR);
		return 0;
	}
	/*
	case COMMAND_SET_2_REPEATED_PHONE_MESSAGES:
	{
		CollectParameters(pIp, 1);
		wchar* text1 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text2 = CTheScripts::GetTextByKeyFromScript(pIp);
		gPhoneInfo.SetPhoneMessage_Repeatedly(ScriptParams[0], text1, text2, nil, nil, nil, nil);
		return 0;
	}
	case COMMAND_SET_2_PHONE_MESSAGES:
	{
		CollectParameters(pIp, 1);
		wchar* text1 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text2 = CTheScripts::GetTextByKeyFromScript(pIp);
		gPhoneInfo.SetPhoneMessage_JustOnce(ScriptParams[0], text1, text2, nil, nil, nil, nil);
		return 0;
	}
	case COMMAND_SET_3_REPEATED_PHONE_MESSAGES:
	{
		CollectParameters(pIp, 1);
		wchar* text1 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text2 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text3 = CTheScripts::GetTextByKeyFromScript(pIp);
		gPhoneInfo.SetPhoneMessage_Repeatedly(ScriptParams[0], text1, text2, text3, nil, nil, nil);
		return 0;
	}
	case COMMAND_SET_3_PHONE_MESSAGES:
	{
		CollectParameters(pIp, 1);
		wchar* text1 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text2 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text3 = CTheScripts::GetTextByKeyFromScript(pIp);
		gPhoneInfo.SetPhoneMessage_JustOnce(ScriptParams[0], text1, text2, text3, nil, nil, nil);
		return 0;
	}
	case COMMAND_SET_4_REPEATED_PHONE_MESSAGES:
	{
		CollectParameters(pIp, 1);
		wchar* text1 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text2 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text3 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text4 = CTheScripts::GetTextByKeyFromScript(pIp);
		gPhoneInfo.SetPhoneMessage_Repeatedly(ScriptParams[0], text1, text2, text3, text4, nil, nil);
		return 0;
	}
	case COMMAND_SET_4_PHONE_MESSAGES:
	{
		CollectParameters(pIp, 1);
		wchar* text1 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text2 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text3 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text4 = CTheScripts::GetTextByKeyFromScript(pIp);
		gPhoneInfo.SetPhoneMessage_JustOnce(ScriptParams[0], text1, text2, text3, text4, nil, nil);
		return 0;
	}
	*/
	case COMMAND_IS_SNIPER_BULLET_IN_AREA:
	{
		CollectParameters(pIp, 6);
		float infX = PARAMF(0);
		float infY = PARAMF(1);
		float infZ = PARAMF(2);
		float supX = PARAMF(3);
		float supY = PARAMF(4);
		float supZ = PARAMF(5);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infX, &supX);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infY, &supY);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infZ, &supZ);
		// Call the standalone bullet operation
		UpdateCompareFlag(BulletInfo_TestForSniperBullet(infX, supX, infY, supY, infZ, supZ));
		return 0;
	}
	/*
	case COMMAND_GIVE_PLAYER_DETONATOR:
		CGarages::GivePlayerDetonator();
		return 0;
	*/
#ifdef GTA_SCRIPT_COLLECTIVE
	case COMMAND_SET_COLL_OBJ_STEAL_ANY_CAR:
		CollectParameters(pIp, 1);
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_STEAL_ANY_CAR);
		return 0;
#endif
	case COMMAND_SET_OBJECT_VELOCITY:
	{
		CollectParameters(pIp, 4);
				// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
				script_assert(pObject);
		MOVESPEED(pObject) = VecScale(PARAMV(1), METERS_PER_SECOND_TO_GAME_SPEED);
		return 0;
	}
	case COMMAND_SET_OBJECT_COLLISION:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
				script_assert(pObject);
		ENT(pObject)->bUsesCollision = (ScriptParams[1] != 0);
		return 0;
	}
	case COMMAND_IS_ICECREAM_JINGLE_ON:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		// Adding this check to correspond to command name.
		// All original game scripts always assume that the vehicle is actually Mr. Whoopee,
		// but maybe there are mods that use it as "is alarm activated"?
		script_assert(ENT(pVehicle)->m_modelIndex == MI_MRWHOOP);
		UpdateCompareFlag(VEH(pVehicle)->m_bSirenOrAlarm);
		return 0;
	}
	default:
		script_assert(0);
	}
	return -1;
}

int8
RunningScript_ProcessCommands900To999(CRunningScript *self, int32 command)
{
	uint32 *pIp = &SCR->m_nIp;
	char str[52];
	char onscreen_str[KEY_LENGTH_IN_SCRIPT];
	switch (command) {
	case COMMAND_PRINT_STRING_IN_STRING_NOW:
	{
		wchar* source = GetTextByKeyFromScript(pIp);
		wchar* pstr = GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 2);
		Messages_AddMessageJumpQWithString(source, ScriptParams[0], ScriptParams[1], pstr);
		return 0;
	}
	//case COMMAND_PRINT_STRING_IN_STRING_SOON:
	/*
	case COMMAND_SET_5_REPEATED_PHONE_MESSAGES:
	{
		CollectParameters(pIp, 1);
		wchar* text1 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text2 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text3 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text4 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text5 = CTheScripts::GetTextByKeyFromScript(pIp);
		gPhoneInfo.SetPhoneMessage_Repeatedly(ScriptParams[0], text1, text2, text3, text4, text5, nil);
		return 0;
	}
	case COMMAND_SET_5_PHONE_MESSAGES:
	{
		CollectParameters(pIp, 1);
		wchar* text1 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text2 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text3 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text4 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text5 = CTheScripts::GetTextByKeyFromScript(pIp);
		gPhoneInfo.SetPhoneMessage_JustOnce(ScriptParams[0], text1, text2, text3, text4, text5, nil);
		return 0;
	}
	case COMMAND_SET_6_REPEATED_PHONE_MESSAGES:
	{
		CollectParameters(pIp, 1);
		wchar* text1 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text2 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text3 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text4 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text5 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text6 = CTheScripts::GetTextByKeyFromScript(pIp);
		gPhoneInfo.SetPhoneMessage_Repeatedly(ScriptParams[0], text1, text2, text3, text4, text5, text6);
		return 0;
	}
	case COMMAND_SET_6_PHONE_MESSAGES:
	{
		CollectParameters(pIp, 1);
		wchar* text1 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text2 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text3 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text4 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text5 = CTheScripts::GetTextByKeyFromScript(pIp);
		wchar* text6 = CTheScripts::GetTextByKeyFromScript(pIp);
		gPhoneInfo.SetPhoneMessage_JustOnce(ScriptParams[0], text1, text2, text3, text4, text5, text6);
		return 0;
	}
	*/
	case COMMAND_IS_POINT_OBSCURED_BY_A_MISSION_ENTITY:
	{
		CollectParameters(pIp, 6);
		float infX = PARAMF(0) - PARAMF(3);
		float supX = PARAMF(0) + PARAMF(3);
		float infY = PARAMF(1) - PARAMF(4);
		float supY = PARAMF(1) + PARAMF(4);
		float infZ = PARAMF(2) - PARAMF(5);
		float supZ = PARAMF(2) + PARAMF(5);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infX, &supX);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infY, &supY);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infZ, &supZ);
		int16 total;
		CVector vecInf = Vec3(infX, infY, infZ);
		CVector vecSup = Vec3(supX, supY, supZ);
		World_FindMissionEntitiesIntersectingCubeP(&vecInf, &vecSup, &total, 2, nil, true, true, true);
		UpdateCompareFlag(total > 0);
		return 0;
	}
	case COMMAND_LOAD_ALL_MODELS_NOW:
#ifdef FIX_BUGS
		Timer_Suspend();
#else
		Timer_Stop();
#endif
		Streaming_LoadAllRequestedModels(false);
#ifdef FIX_BUGS
		Timer_Resume();
#else
		Timer_Update();
#endif
		return 0;
	case COMMAND_ADD_TO_OBJECT_VELOCITY:
	{
		CollectParameters(pIp, 4);
				// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
				script_assert(pObject);
		// Add to the object's speed, as CPhysical::AddToMoveSpeed
		CVector addSpeed = VecScale(PARAMV(1), METERS_PER_SECOND_TO_GAME_SPEED);
		MOVESPEED(pObject).x += addSpeed.x;
		MOVESPEED(pObject).y += addSpeed.y;
		MOVESPEED(pObject).z += addSpeed.z;
		return 0;
	}
	case COMMAND_DRAW_SPRITE:
	{
		CollectParameters(pIp, 9);
		TheScripts_IntroRectangles[TheScripts_NumberOfIntroRectanglesThisFrame].m_bIsUsed = true;
		TheScripts_IntroRectangles[TheScripts_NumberOfIntroRectanglesThisFrame].m_nTextureId = ScriptParams[0] - 1;
		TheScripts_IntroRectangles[TheScripts_NumberOfIntroRectanglesThisFrame].m_sRect = Rect_Make(
			PARAMF(1), PARAMF(2), PARAMF(1) + PARAMF(3), PARAMF(2) + PARAMF(4));
		TheScripts_IntroRectangles[TheScripts_NumberOfIntroRectanglesThisFrame].m_sColor = RGBA_Make(ScriptParams[5], ScriptParams[6], ScriptParams[7], ScriptParams[8]);
		TheScripts_NumberOfIntroRectanglesThisFrame++;
		return 0;
	}
	case COMMAND_DRAW_RECT:
	{
		CollectParameters(pIp, 8);
		TheScripts_IntroRectangles[TheScripts_NumberOfIntroRectanglesThisFrame].m_bIsUsed = true;
		TheScripts_IntroRectangles[TheScripts_NumberOfIntroRectanglesThisFrame].m_nTextureId = -1;
		TheScripts_IntroRectangles[TheScripts_NumberOfIntroRectanglesThisFrame].m_sRect = Rect_Make(
			PARAMF(0), PARAMF(1), PARAMF(0) + PARAMF(2), PARAMF(1) + PARAMF(3));
		TheScripts_IntroRectangles[TheScripts_NumberOfIntroRectanglesThisFrame].m_sColor = RGBA_Make(ScriptParams[4], ScriptParams[5], ScriptParams[6], ScriptParams[7]);
		TheScripts_NumberOfIntroRectanglesThisFrame++;
		return 0;
	}
	case COMMAND_LOAD_SPRITE:
	{
		CollectParameters(pIp, 1);
		strncpy(str, (char*)&TheScripts_ScriptSpace[*pIp], KEY_LENGTH_IN_SCRIPT);
		for (int i = 0; i < KEY_LENGTH_IN_SCRIPT; i++)
			str[i] = tolower(str[i]);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		// Use the complete C texture dictionary owner with the original live arguments
		int slot = TxdStore_FindTxdSlot("script");
		// Use the complete C texture dictionary owner with the original live arguments
		TxdStore_PushCurrentTxd();
		// Use the complete C texture dictionary owner with the original live arguments
		TxdStore_SetCurrentTxd(slot);
		Sprite2d_SetTexture(&TheScripts_ScriptSprites[ScriptParams[0] - 1], str);
		// Use the complete C texture dictionary owner with the original live arguments
		TxdStore_PopCurrentTxd();
		return 0;
	}
	case COMMAND_LOAD_TEXTURE_DICTIONARY:
	{
		strcpy(str, "models\\");
		strncpy(str + sizeof("models\\"), (char*)&TheScripts_ScriptSpace[*pIp], KEY_LENGTH_IN_SCRIPT);
		strcat(str, ".txd");
		*pIp += KEY_LENGTH_IN_SCRIPT;
		// Use the complete C texture dictionary owner with the original live arguments
		int slot = TxdStore_FindTxdSlot("script");
		if (slot == -1)
			// Use the complete C texture dictionary owner with the original live arguments
			slot = TxdStore_AddTxdSlot("script");
		// Use the complete C texture dictionary owner with the original live arguments
		TxdStore_LoadFile(slot, str);
		// Use the complete C texture dictionary owner with the original live arguments
		TxdStore_AddRef(slot);
		return 0;
	}
	case COMMAND_REMOVE_TEXTURE_DICTIONARY:
	{
		TheScripts_RemoveScriptTextureDictionary();
		return 0;
	}
	case COMMAND_SET_OBJECT_DYNAMIC:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
				script_assert(pObject);
		if (ScriptParams[1]) {
			if (ENT(pObject)->bIsStatic) {
				ENT(pObject)->bIsStatic = false;
				Physical_AddToMovingListImpl((CEntity*)pObject);
			}
		}
		else {
			if (!ENT(pObject)->bIsStatic) {
				ENT(pObject)->bIsStatic = true;
				Physical_RemoveFromMovingListImpl((CEntity*)pObject);
			}
		}
		return 0;
	}
	/*
	case COMMAND_SET_CHAR_ANIM_SPEED:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		CAnimBlendAssociation* pAssoc = RpAnimBlendClumpGetFirstAssociation(pPed->GetClump());
		if (pAssoc)
			pAssoc->speed = PARAMF(1);
		return 0;
	}
	*/
	case COMMAND_PLAY_MISSION_PASSED_TUNE:
	{
		CollectParameters(pIp, 1);
		DMAudio_ChangeMusicMode(MUSICMODE_FRONTEND);
		DMAudio_PlayFrontEndTrack(ScriptParams[0] + STREAMED_SOUND_MISSION_COMPLETED - 1, FALSE);
		return 0;
	}
	case COMMAND_CLEAR_AREA:
	{
		CollectParameters(pIp, 5);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		World_ClearExcitingStuffFromAreaP(&pos, PARAMF(3), ScriptParams[4]);
		return 0;
	}
	case COMMAND_FREEZE_ONSCREEN_TIMER:
		CollectParameters(pIp, 1);
		OnscreenTimer_state.m_bDisabled = ScriptParams[0] != 0;
		return 0;
	case COMMAND_SWITCH_CAR_SIREN:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		VEH(pVehicle)->m_bSirenOrAlarm = ScriptParams[1] != 0;
		return 0;
	}
	/*
	case COMMAND_SWITCH_PED_ROADS_ON_ANGLED:
	{
		CollectParameters(pIp, 7);
		ThePaths.SwitchRoadsInAngledArea(PARAMF(0), PARAMF(1), PARAMF(2),
			PARAMF(3), PARAMF(4), PARAMF(5), PARAMF(6), 0, 1);
		return 0;
	}
	case COMMAND_SWITCH_PED_ROADS_OFF_ANGLED:
		CollectParameters(pIp, 7);
		ThePaths.SwitchRoadsInAngledArea(PARAMF(0), PARAMF(1), PARAMF(2),
			PARAMF(3), PARAMF(4), PARAMF(5), PARAMF(6), 0, 0);
		return 0;
	case COMMAND_SWITCH_ROADS_ON_ANGLED:
		CollectParameters(pIp, 7);
		ThePaths.SwitchRoadsInAngledArea(PARAMF(0), PARAMF(1), PARAMF(2),
			PARAMF(3), PARAMF(4), PARAMF(5), PARAMF(6), 1, 1);
		return 0;
	case COMMAND_SWITCH_ROADS_OFF_ANGLED:
		CollectParameters(pIp, 7);
		ThePaths.SwitchRoadsInAngledArea(PARAMF(0), PARAMF(1), PARAMF(2),
			PARAMF(3), PARAMF(4), PARAMF(5), PARAMF(6), 1, 0);
		return 0;
	*/
	case COMMAND_SET_CAR_WATERTIGHT:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		if (VEH(pVehicle)->m_vehType == VEHICLE_TYPE_BIKE) {
			BIKE(pVehicle)->bWaterTight = ScriptParams[1] != 0;
		}
		else if (VEH(pVehicle)->m_vehType == VEHICLE_TYPE_CAR) {
			AUTO(pVehicle)->bWaterTight = ScriptParams[1] != 0;
		}
		return 0;
	}
	case COMMAND_ADD_MOVING_PARTICLE_EFFECT:
	{
		CollectParameters(pIp, 12);
		CVector pos = PARAMV(1);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		float size = General_MaxFloat(0.0f, PARAMF(7));
		eParticleObjectType type = (eParticleObjectType)ScriptParams[0];
		RwRGBA color;
		if (type == POBJECT_SMOKE_TRAIL){
			color.alpha = -1;
			color.red = ScriptParams[8];
			color.green = ScriptParams[9];
			color.blue = ScriptParams[10];
		}else{
			color.alpha = color.red = color.blue = color.green = 0;
		}
		CVector target = PARAMV(4);
		ParticleObject_AddObjectFull(type, &pos, &target, size, ScriptParams[11], (const CRGBA*)&color, 1);
		return 0;
	}
	case COMMAND_SET_CHAR_CANT_BE_DRAGGED_OUT:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		PED(pPed)->bDontDragMeOutCar = ScriptParams[1] != 0;
		return 0;
	}
	case COMMAND_TURN_CAR_TO_FACE_COORD:
	{
		CollectParameters(pIp, 3);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		CVector pos = EntityPos(pVehicle);
		float heading = General_GetATanOfXY(pos.x - PARAMF(1), pos.y - PARAMF(2)) + HALFPI;
		if (heading > TWOPI)
			heading -= TWOPI;
		SetEntityHeading(pVehicle, heading);
		return 0;
	}
	/*
	case COMMAND_IS_CRANE_LIFTING_CAR:
	{
		CollectParameters(pIp, 3);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[2]));
				UpdateCompareFlag(CCranes::IsThisCarPickedUp(PARAMF(0), PARAMF(1), pVehicle));
		return 0;
	}
	*/
	case COMMAND_DRAW_SPHERE:
	{
		CollectParameters(pIp, 4);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		// Enter the C 3D-marker controller with the original arguments
		Markers3D_PlaceMarkerSetLegacyInput((uintptr)self + *pIp, MARKERTYPE_CYLINDER, &pos, PARAMF(3),
			SPHERE_MARKER_R, SPHERE_MARKER_G, SPHERE_MARKER_B, SPHERE_MARKER_A,
			SPHERE_MARKER_PULSE_PERIOD, SPHERE_MARKER_PULSE_FRACTION, 0);
		return 0;
	}
	case COMMAND_SET_CAR_STATUS:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		ENT(pVehicle)->m_status = ScriptParams[1];
		return 0;
	}
	case COMMAND_IS_CHAR_MALE:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		UpdateCompareFlag(PED(pPed)->m_nPedType != PEDTYPE_CIVFEMALE && PED(pPed)->m_nPedType != PEDTYPE_PROSTITUTE);
		return 0;
	}
	case COMMAND_SCRIPT_NAME:
	{
		strncpy(str, (char*)&TheScripts_ScriptSpace[*pIp], KEY_LENGTH_IN_SCRIPT);
		for (int i = 0; i < KEY_LENGTH_IN_SCRIPT; i++)
			str[i] = tolower(str[i]);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		strncpy(SCR->m_abScriptName, str, KEY_LENGTH_IN_SCRIPT);
		return 0;
	}
	/*
	case COMMAND_CHANGE_GARAGE_TYPE_WITH_CAR_MODEL:
	{
		CollectParameters(pIp, 3);
		CGarages::ChangeGarageType(ScriptParams[0], ScriptParams[1], ScriptParams[2]);
		return 0;
	}
	case COMMAND_FIND_DRUG_PLANE_COORDINATES:
		PARAMV(0) = CPlane::FindDrugPlaneCoordinates();
		StoreParameters(pIp, 3);
		return 0;
	*/
	case COMMAND_SAVE_INT_TO_DEBUG_FILE:
		// TODO: implement something here
		CollectParameters(pIp, 1);
		return 0;
	case COMMAND_SAVE_FLOAT_TO_DEBUG_FILE:
		CollectParameters(pIp, 1);
		return 0;
	case COMMAND_SAVE_NEWLINE_TO_DEBUG_FILE:
		return 0;
	case COMMAND_POLICE_RADIO_MESSAGE:
		CollectParameters(pIp, 3);
		DMAudio_PlaySuspectLastSeen(PARAMF(0), PARAMF(1), PARAMF(2));
		return 0;
	case COMMAND_SET_CAR_STRONG:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		VEH(pVehicle)->bTakeLessDamage = ScriptParams[1] != 0;
		return 0;
	}
	case COMMAND_REMOVE_ROUTE:
		CollectParameters(pIp, 1);
		PedRoutes_RemoveRoute(ScriptParams[0]);
		return 0;
	case COMMAND_SWITCH_RUBBISH:
		CollectParameters(pIp, 1);
		// Enter the C rubbish algorithm with the original owner expressions
		Rubbish_SetVisibility(ScriptParams[0] != 0);
		return 0;
	case COMMAND_REMOVE_PARTICLE_EFFECTS_IN_AREA:
	{
		CollectParameters(pIp, 6);
		float x1 = PARAMF(0);
		float y1 = PARAMF(1);
		float z1 = PARAMF(2);
		float x2 = PARAMF(3);
		float y2 = PARAMF(4);
		float z2 = PARAMF(5);
		CParticleObject* tmp = ParticleObject_pCloseListHead;
		while (tmp) {
			CParticleObject* next = tmp->pobj.m_pNext;
			if (Placeable_IsWithinArea3D(&tmp->placeable, x1, y1, z1, x2, y2, z2))
				ParticleObject_RemoveObject(tmp);
			tmp = next;
		}
		tmp = ParticleObject_pFarListHead;
		while (tmp) {
			CParticleObject* next = tmp->pobj.m_pNext;
			if (Placeable_IsWithinArea3D(&tmp->placeable, x1, y1, z1, x2, y2, z2))
				ParticleObject_RemoveObject(tmp);
			tmp = next;
		}
		return 0;
	}
	case COMMAND_SWITCH_STREAMING:
		CollectParameters(pIp, 1);
		Streaming_ms_disableStreaming = ScriptParams[0] == 0;
		return 0;
	case COMMAND_IS_GARAGE_OPEN:
		CollectParameters(pIp, 1);
		UpdateCompareFlag(Garages_IsGarageOpen(ScriptParams[0]));
		return 0;
	case COMMAND_IS_GARAGE_CLOSED:
		CollectParameters(pIp, 1);
		UpdateCompareFlag(Garages_IsGarageClosed(ScriptParams[0]));
		return 0;
	/*
	case COMMAND_START_CATALINA_HELI:
		CHeli::StartCatalinaFlyBy();
		return 0;
	case COMMAND_CATALINA_HELI_TAKE_OFF:
		CHeli::CatalinaTakeOff();
		return 0;
	case COMMAND_REMOVE_CATALINA_HELI:
		CHeli::RemoveCatalinaHeli();
		return 0;
	case COMMAND_HAS_CATALINA_HELI_BEEN_SHOT_DOWN:
		UpdateCompareFlag(CHeli::HasCatalinaBeenShotDown());
		return 0;
	*/
	case COMMAND_SWAP_NEAREST_BUILDING_MODEL:
	{
		CollectParameters(pIp, 6);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		float radius = PARAMF(3);
		int mi1 = ScriptParams[4] >= 0 ? ScriptParams[4] : TheScripts_UsedObjectArray[-ScriptParams[4]].index;
		int mi2 = ScriptParams[5] >= 0 ? ScriptParams[5] : TheScripts_UsedObjectArray[-ScriptParams[5]].index;
		CEntity* pClosestEntity = FindClosestEntityOfType(mi1, pos, radius, false, false);
		if (!pClosestEntity) {
			printf("Failed to find building\n");
			return 0;
		}
		CBuilding* pReplacedBuilding = ((CBuilding*)pClosestEntity);
		Building_ReplaceWithNewModel(pReplacedBuilding, mi2);
		TheScripts_AddToBuildingSwapArray(pReplacedBuilding, mi1, mi2);
		return 0;
	}
	case COMMAND_SWITCH_WORLD_PROCESSING:
		CollectParameters(pIp, 1);
		World_bProcessCutsceneOnly = ScriptParams[0] == 0;
		return 0;
	case COMMAND_REMOVE_ALL_PLAYER_WEAPONS:
	{
		CollectParameters(pIp, 1);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		Ped_ClearWeapons(pPed);
		return 0;
	}
	/*
	case COMMAND_GRAB_CATALINA_HELI:
	{
		CHeli* pHeli = CHeli::FindPointerToCatalinasHeli();
				// Access raw storage through the C store or pool API
		ScriptParams[0] = pHeli ? CPool_GetIndex(CPools::GetVehiclePool(), pHeli) : -1;
				StoreParameters(pIp, 1);
		return 0;
	}
	*/
	case COMMAND_CLEAR_AREA_OF_CARS:
	{
		CollectParameters(pIp, 6);
		float infX = PARAMF(0);
		float infY = PARAMF(1);
		float infZ = PARAMF(2);
		float supX = PARAMF(3);
		float supY = PARAMF(4);
		float supZ = PARAMF(5);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infX, &supX);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infY, &supY);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infZ, &supZ);
		World_ClearCarsFromArea(infX, infY, infZ, supX, supY, supZ);
		return 0;
	}
	case COMMAND_SET_ROTATING_GARAGE_DOOR:
		CollectParameters(pIp, 1);
		Garages_SetGarageDoorToRotate(ScriptParams[0]);
		return 0;
	case COMMAND_ADD_SPHERE:
	{
		CollectParameters(pIp, 4);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		float radius = PARAMF(3);
		TheScripts_GetActualScriptSphereIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
		ScriptParams[0] = TheScripts_AddScriptSphere((uintptr)self + *pIp, pos, radius);
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_REMOVE_SPHERE:
		CollectParameters(pIp, 1);
		TheScripts_RemoveScriptSphere(ScriptParams[0]);
		return 0;
	/*
	case COMMAND_CATALINA_HELI_FLY_AWAY:
		CHeli::MakeCatalinaHeliFlyAway();
		return 0;
	*/
	case COMMAND_SET_EVERYONE_IGNORE_PLAYER:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		if (ScriptParams[1]) {
			PLAYER(pPed)->m_pWanted->m_bIgnoredByEveryone = true;
			World_StopAllLawEnforcersInTheirTracks();
		}
		else {
			PLAYER(pPed)->m_pWanted->m_bIgnoredByEveryone = false;
		}
		return 0;
	}
	case COMMAND_STORE_CAR_CHAR_IS_IN_NO_SAVE:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		CVehicle* pVehicle = PED(pPed)->bInVehicle ? PED(pPed)->m_pMyVehicle : nil;
				// Access raw storage through the C store or pool API
		ScriptParams[0] = CPool_GetIndex(Pools_GetVehiclePool(), pVehicle);
				StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_STORE_CAR_PLAYER_IS_IN_NO_SAVE:
	{
		CollectParameters(pIp, 1);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		CVehicle* pVehicle = PED(pPed)->bInVehicle ? PED(pPed)->m_pMyVehicle : nil;
				// Access raw storage through the C store or pool API
		ScriptParams[0] = CPool_GetIndex(Pools_GetVehiclePool(), pVehicle);
				StoreParameters(pIp, 1);
		return 0;
	}
	/*
	case COMMAND_IS_PHONE_DISPLAYING_MESSAGE:
		CollectParameters(pIp, 1);
		UpdateCompareFlag(gPhoneInfo.IsMessageBeingDisplayed(ScriptParams[0]));
		return 0;
	*/
	case COMMAND_DISPLAY_ONSCREEN_TIMER_WITH_STRING:
	{
		script_assert(TheScripts_ScriptSpace[(*pIp)++] == ARGUMENT_GLOBALVAR);
		uint16 var = TheScripts_Read2BytesFromScript(pIp);
		CollectParameters(pIp, 1);
		wchar* text = Text_Get(&TheText,(char*)&TheScripts_ScriptSpace[*pIp]); // ???
		strncpy(onscreen_str, (char*)&TheScripts_ScriptSpace[*pIp], KEY_LENGTH_IN_SCRIPT);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		OnscreenTimer_AddClock(&OnscreenTimer_state,var, onscreen_str, ScriptParams[0] != 0);
		return 0;
	}
	case COMMAND_DISPLAY_ONSCREEN_COUNTER_WITH_STRING:
	{
		script_assert(TheScripts_ScriptSpace[(*pIp)++] == ARGUMENT_GLOBALVAR);
		uint16 var = TheScripts_Read2BytesFromScript(pIp);
		CollectParameters(pIp, 1);
		wchar* text = Text_Get(&TheText,(char*)&TheScripts_ScriptSpace[*pIp]); // ???
		strncpy(onscreen_str, (char*)&TheScripts_ScriptSpace[*pIp], KEY_LENGTH_IN_SCRIPT);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		OnscreenTimer_AddCounter(&OnscreenTimer_state,var, ScriptParams[0], onscreen_str, 0);
		return 0;
	}
	case COMMAND_CREATE_RANDOM_CAR_FOR_CAR_PARK:
	{
		CollectParameters(pIp, 4);
		if (CarCtrl_NumRandomCars >= 30)
			return 0;
		int attempts;
		int model = -1;
		int index = General_GetRandomNumberInRangeInt(0, MAXVEHICLESLOADED);
		for (attempts = 0; attempts < MAXVEHICLESLOADED; attempts++) {
			if (model != -1)
				break;
			model = Streaming_vehiclesLoaded[index]; // rouz edit (ChatGPT)
			if (model == -1)
				continue;
			if (ModelRegistry_IsCarModel(model) || ModelRegistry_IsBikeModel(model)) { // rouz edit (ChatGPT)
				switch (model) {
				case MI_LANDSTAL:
				case MI_LINERUN:
				case MI_RIO:
				case MI_FIRETRUCK:
				case MI_TRASH:
				case MI_STRETCH:
				case MI_VOODOO:
				case MI_MULE:
				case MI_AMBULAN:
				case MI_FBICAR:
				case MI_MRWHOOP:
				case MI_BFINJECT:
				case MI_HUNTER:
				case MI_POLICE:
				case MI_ENFORCER:
				case MI_SECURICA:
				case MI_PREDATOR:
				case MI_BUS:
				case MI_RHINO:
				case MI_BARRACKS:
				case MI_CUBAN:
				case MI_CHOPPER:
				case MI_ANGEL:
				case MI_COACH:
				case MI_RCBANDIT:
				case MI_ROMERO:
				case MI_PACKER:
				case MI_SENTXS:
				case MI_SQUALO:
				case MI_SEASPAR:
				case MI_PIZZABOY:
				case MI_GANGBUR:
				case MI_AIRTRAIN:
				case MI_DEADDODO:
				case MI_SPEEDER:
				case MI_REEFER:
				case MI_TROPIC:
				case MI_FLATBED:
				case MI_YANKEE:
				case MI_CADDY:
				case MI_ZEBRA:
				case MI_TOPFUN:
				case MI_SKIMMER:
				case MI_RCBARON:
				case MI_RCRAIDER:
				case MI_SPARROW:
				case MI_PATRIOT:
				case MI_LOVEFIST:
				case MI_COASTG:
				case MI_DINGHY:
				case MI_HERMES:
				case MI_SABRETUR:
				case MI_PHEONIX:
				case MI_WALTON:
				case MI_COMET:
				case MI_DELUXO:
				case MI_BURRITO:
				case MI_SPAND:
				case MI_MARQUIS:
				case MI_BAGGAGE:
				case MI_KAUFMAN:
				case MI_MAVERICK:
				case MI_VCNMAV:
				case MI_RANCHER:
				case MI_FBIRANCH:
				case MI_JETMAX:
				case MI_HOTRING:
				case MI_SANDKING:
				case MI_BLISTAC:
				case MI_POLMAV:
				case MI_BOXVILLE:
				case MI_BENSON:
				case MI_MESA:
				case MI_RCGOBLIN:
				case MI_HOTRINA:
				case MI_HOTRINB:
				case MI_BLOODRA:
				case MI_BLOODRB:
				case MI_VICECHEE:
					model = -1;
					break;
				case MI_IDAHO:
				case MI_STINGER:
				case MI_PEREN:
				case MI_SENTINEL:
				case MI_MANANA:
				case MI_INFERNUS:
				case MI_PONY:
				case MI_CHEETAH:
				case MI_MOONBEAM:
				case MI_ESPERANT:
				case MI_TAXI:
				case MI_WASHING:
				case MI_BOBCAT:
				case MI_BANSHEE:
				case MI_CABBIE:
				case MI_STALLION:
				case MI_RUMPO:
				case MI_ADMIRAL:
				case MI_PCJ600:
				case MI_FAGGIO:
				case MI_FREEWAY:
				case MI_GLENDALE:
				case MI_OCEANIC:
				case MI_SANCHEZ:
				case MI_SABRE:
				case MI_REGINA:
				case MI_VIRGO:
				case MI_GREENWOO:
					break;
				default:
					printf("CREATE_RANDOM_CAR_FOR_CAR_PARK - Unknown car model %d\n", Streaming_vehiclesLoaded[index]); // rouz edit (ChatGPT)
					model = -1;
					break;
				}
			}
			else
				model = -1;
			if (++index >= 50)
				index = 0;
		}
		if (model == -1)
			return 0;
		CVehicle* car;
		if (ModelRegistry_IsBikeModel(model)) { // rouz edit (ChatGPT)
			// Allocate the car-park bike without invoking C++ new.
						// Access raw storage through the C store or pool API
			car = ((CVehicle*)CPool_New(Pools_GetVehiclePool()));
						assert(car);
			Bike_ConstructInSlot(car, model, RANDOM_VEHICLE);
			BIKE(car)->bIsStanding = true;
		}
		else {
			// Allocate the car-park vehicle without invoking C++ new.
						// Access raw storage through the C store or pool API
			car = ((CVehicle*)CPool_New(Pools_GetVehiclePool()));
						assert(car);
			Automobile_Construct((CAutomobile*)car, model, RANDOM_VEHICLE);
		}
		CVector pos = PARAMV(0);
		pos.z += Entity_GetDistanceFromCentreOfMassToBaseOfModel(ENT(car));
		// Place the new car
		MAT(car)->px = pos.x;
		MAT(car)->py = pos.y;
		MAT(car)->pz = pos.z;
		SetEntityHeading(car, DEGTORAD(PARAMF(3)));
		TheScripts_ClearSpaceForMissionEntityP(&pos, (CEntity*)car);
		ENT(car)->m_status = STATUS_ABANDONED;
		VEH(car)->bIsLocked = false;
		VEH(car)->bIsCarParkVehicle = true;
		CarCtrl_JoinCarWithRoadSystem(car);
		VEH(car)->AutoPilot.m_nCarMission = MISSION_NONE;
		VEH(car)->AutoPilot.m_nTempAction = TEMPACT_NONE;
		VEH(car)->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
		VEH(car)->AutoPilot.m_nCruiseSpeed = VEH(car)->AutoPilot.m_fMaxTrafficSpeed = 9.0f;
		VEH(car)->AutoPilot.m_nCurrentLane = VEH(car)->AutoPilot.m_nNextLane = 0;
		VEH(car)->bEngineOn = false;
		PHYS(car)->m_nZoneLevel = Zones_GetLevelFromPosition(*(ZonesPosition*)&pos);
		World_Add((CEntity*)car);
		return 0;
	}
	/*
	case COMMAND_IS_COLLISION_IN_MEMORY:
		CollectParameters(pIp, 1);
		UpdateCompareFlag(CCollision::ms_collisionInMemory == ScriptParams[0]);
		return 0;
	*/
	case COMMAND_SET_WANTED_MULTIPLIER:
		CollectParameters(pIp, 1);
		PLAYER(FindPlayerPed())->m_pWanted->m_fCrimeSensitivity = PARAMF(0);
		return 0;
	case COMMAND_SET_CAMERA_IN_FRONT_OF_PLAYER:
		Camera_SetCameraDirectlyInFrontForFollowPed_CamOnAString();
		return 0;
	/*
	case COMMAND_IS_CAR_VISIBLY_DAMAGED:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		UpdateCompareFlag(VEH(pVehicle)->bIsDamaged);
		return 0;
	}
	*/
	case COMMAND_DOES_OBJECT_EXIST:
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		UpdateCompareFlag(((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0])));
				return 0;
	case COMMAND_LOAD_SCENE:
	{
		CollectParameters(pIp, 3);
		CVector pos = PARAMV(0);
#ifdef FIX_BUGS
		Timer_Suspend();
#else
		Timer_Stop();
#endif
		Streaming_LoadSceneP(&pos);
#ifdef FIX_BUGS
		Timer_Suspend();
#else
		Timer_Update();
#endif
		return 0;
	}
	case COMMAND_ADD_STUCK_CAR_CHECK:
	{
		CollectParameters(pIp, 3);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		TheScripts_StuckCarsAddCarToCheck(ScriptParams[0], PARAMF(1), ScriptParams[2]);
		return 0;
	}
	case COMMAND_REMOVE_STUCK_CAR_CHECK:
	{
		CollectParameters(pIp, 1);
		TheScripts_StuckCarsRemoveCarFromCheck(ScriptParams[0]);
		return 0;
	}
	case COMMAND_IS_CAR_STUCK:
		CollectParameters(pIp, 1);
		UpdateCompareFlag(TheScripts_StuckCarsHasCarBeenStuckForAWhile(ScriptParams[0]));
		return 0;
	case COMMAND_LOAD_MISSION_AUDIO:
	{
		CollectParameters(pIp, 1);
		strncpy(str, (char*)&TheScripts_ScriptSpace[*pIp], KEY_LENGTH_IN_SCRIPT);
		for (int i = 0; i < KEY_LENGTH_IN_SCRIPT; i++)
			str[i] = tolower(str[i]);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		DMAudio_PreloadMissionAudio(ScriptParams[0] - 1, str);
		return 0;
	}
	case COMMAND_HAS_MISSION_AUDIO_LOADED:
	{
		CollectParameters(pIp, 1);
		UpdateCompareFlag(DMAudio_GetMissionAudioLoadingStatus(ScriptParams[0] - 1) == 1);
		return 0;
	}
	case COMMAND_PLAY_MISSION_AUDIO:
		CollectParameters(pIp, 1);
		DMAudio_PlayLoadedMissionAudio(ScriptParams[0] - 1);
		return 0;
	case COMMAND_HAS_MISSION_AUDIO_FINISHED:
	{
		CollectParameters(pIp, 1);
		UpdateCompareFlag(DMAudio_IsMissionAudioSampleFinished(ScriptParams[0] - 1));
		return 0;
	}
	case COMMAND_GET_CLOSEST_CAR_NODE_WITH_HEADING:
	{
		CollectParameters(pIp, 3);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		int node = PathFind_FindNodeClosestToCoorsEx(&pos, 0, 999999.9f, true, true, false, false);
		PathFind_FindNodeCoorsForScript(node, &PARAMV(0));
		PARAMF(3) = PathFind_FindNodeOrientationForCarPlacement(node);
		StoreParameters(pIp, 4);
		return 0;
	}
	case COMMAND_HAS_IMPORT_GARAGE_SLOT_BEEN_FILLED:
	{
		CollectParameters(pIp, 2);
		UpdateCompareFlag(Garages_HasImportExportGarageCollectedThisCar(ScriptParams[0], ScriptParams[1] - 1));
		return 0;
	}
	case COMMAND_CLEAR_THIS_PRINT:
	{
		wchar* text = GetTextByKeyFromScript(pIp);
		Messages_ClearThisPrint(text);
		return 0;
	}
	case COMMAND_CLEAR_THIS_BIG_PRINT:
	{
		wchar* text = GetTextByKeyFromScript(pIp);
		Messages_ClearThisBigPrint(text);
		return 0;
	}
	case COMMAND_SET_MISSION_AUDIO_POSITION:
	{
		CollectParameters(pIp, 4);
		CVector pos = PARAMV(1);
		DMAudio_SetMissionAudioLocation(ScriptParams[0] - 1, pos.x, pos.y, pos.z);
		return 0;
	}
	case COMMAND_ACTIVATE_SAVE_MENU:
	{
		Stats_SafeHouseVisits++;
		Frontend_SetActivateSaveMenu(true);
		MOVESPEED(FindPlayerPed()) = Vec3(0.0f, 0.0f, 0.0f);
		TURNSPEED(FindPlayerPed()) = Vec3(0.0f, 0.0f, 0.0f);
		return 0;
	}
	case COMMAND_HAS_SAVE_GAME_FINISHED:
		UpdateCompareFlag(!Frontend_GetMenuActive() && !Frontend_GetActivateSaveMenu());
		return 0;
	case COMMAND_NO_SPECIAL_CAMERA_FOR_THIS_GARAGE:
		CollectParameters(pIp, 1);
		Garages_SetLeaveCameraForThisGarage(ScriptParams[0]);
		return 0;
	/*
	case COMMAND_ADD_BLIP_FOR_PICKUP_OLD:
	{
		CollectParameters(pIp, 3);
		CObject* pObject = CPickups::aPickUps[CPickups::GetActualPickupIndex(ScriptParams[0])].m_pObject;
		CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
				// Access raw storage through the C store or pool API
		ScriptParams[0] = CRadar::SetEntityBlip(BLIP_OBJECT, CPool_GetIndex(CPools::GetObjectPool(), pObject), ScriptParams[1], (eBlipDisplay)ScriptParams[2]);
				StoreParameters(pIp, 1);
		return 0;
	}
	*/
	case COMMAND_ADD_BLIP_FOR_PICKUP:
	{
		CollectParameters(pIp, 1);
		CObject* pObject = Pickups_GetPickupObject(Pickups_GetActualPickupIndex(ScriptParams[0]));
		Radar_GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
				// Access raw storage through the C store or pool API
		int handle = Radar_SetEntityBlip(BLIP_OBJECT, CPool_GetIndex(Pools_GetObjectPool(), pObject), 6, BLIP_DISPLAY_BOTH);
				Radar_ChangeBlipScale(handle, 3);
		ScriptParams[0] = handle;
		StoreParameters(pIp, 1);
		return 0;
	}
	/*
	case COMMAND_ADD_SPRITE_BLIP_FOR_PICKUP:
	{
		CollectParameters(pIp, 2);
		CObject* pObject = CPickups::aPickUps[CPickups::GetActualPickupIndex(ScriptParams[0])].m_pObject;
		CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
				// Access raw storage through the C store or pool API
		int handle = CRadar::SetEntityBlip(BLIP_OBJECT, CPool_GetIndex(CPools::GetObjectPool(), pObject), 6, BLIP_DISPLAY_BOTH);
				CRadar::SetBlipSprite(handle, ScriptParams[1]);
		ScriptParams[0] = handle;
		StoreParameters(pIp, 1);
		return 0;
	}
	*/
	case COMMAND_SET_PED_DENSITY_MULTIPLIER:
		CollectParameters(pIp, 1);
		Population_pedDensityMultiplier = PARAMF(0); // rouz edit (ChatGPT)
		return 0;
	case COMMAND_FORCE_RANDOM_PED_TYPE:
		CollectParameters(pIp, 1);
		Population_allRandomPedsType = ScriptParams[0]; // rouz edit (ChatGPT)
		return 0;
	/*
	case COMMAND_SET_TEXT_DRAW_BEFORE_FADE:
		CollectParameters(pIp, 1);
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bTextBeforeFade = ScriptParams[0] != 0;
		return 0;
	*/
	case COMMAND_GET_COLLECTABLE1S_COLLECTED:
		ScriptParams[0] = World_Players[World_PlayerInFocus].m_nCollectedPackages;
		StoreParameters(pIp, 1);
		return 0;
	case COMMAND_SET_CHAR_OBJ_LEAVE_ANY_CAR:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjectiveEntity(pPed, OBJECTIVE_LEAVE_CAR, PED(pPed)->m_pMyVehicle);
		return 0;
	}
	case COMMAND_SET_SPRITES_DRAW_BEFORE_FADE:
		CollectParameters(pIp, 1);
		TheScripts_IntroRectangles[TheScripts_NumberOfIntroRectanglesThisFrame].m_bBeforeFade = ScriptParams[0] != 0;
		return 0;
	case COMMAND_SET_TEXT_RIGHT_JUSTIFY:
		CollectParameters(pIp, 1);
		TheScripts_IntroTextLines[TheScripts_NumberOfIntroTextLinesThisFrame].m_bRightJustify = ScriptParams[0] != 0;
		return 0;
	case COMMAND_PRINT_HELP:
	{
		if (Camera_GetUseMouse3rdPerson() && (
			strcmp((char*)&TheScripts_ScriptSpace[*pIp], "HELP15") == 0 ||
			strcmp((char*)&TheScripts_ScriptSpace[*pIp], "GUN_2A") == 0 ||
			strcmp((char*)&TheScripts_ScriptSpace[*pIp], "GUN_2C") == 0 ||
			strcmp((char*)&TheScripts_ScriptSpace[*pIp], "GUN_2D") == 0)) {
			*pIp += KEY_LENGTH_IN_SCRIPT;
			return 0;
		}
		wchar* text = GetTextByKeyFromScript(pIp);
		Hud_SetHelpMessageEx(text, false, false);
		return 0;
	}
	case COMMAND_CLEAR_HELP:
		Hud_SetHelpMessageEx(nil, false, false);
		return 0;
	case COMMAND_FLASH_HUD_OBJECT:
		CollectParameters(pIp, 1);
		Hud_m_ItemToFlash = ScriptParams[0];
		return 0;
	default:
		script_assert(0);
	}
	return -1;
}

int32 TheScripts_GetNewUniqueScriptSphereIndex(int32 index)
{
	if (TheScripts_ScriptSphereArray[index].m_Index >= UINT16_MAX - 1)
		TheScripts_ScriptSphereArray[index].m_Index = 1;
	else
		TheScripts_ScriptSphereArray[index].m_Index++;
	return (uint16)index | TheScripts_ScriptSphereArray[index].m_Index << 16;
}

int32 TheScripts_GetActualScriptSphereIndex(int32 index)
{
	if (index == -1)
		return -1;
	uint16 check = (uint32)index >> 16;
	uint16 array_idx = index & (0xFFFF);
	script_assert(array_idx < ARRAY_SIZE(TheScripts_ScriptSphereArray));
	if (check != TheScripts_ScriptSphereArray[array_idx].m_Index)
		return -1;
	return array_idx;
}

void TheScripts_DrawScriptSpheres()
{
	for (int i = 0; i < MAX_NUM_SCRIPT_SPHERES; i++) {
		if (TheScripts_ScriptSphereArray[i].m_bInUse)
			// Enter the C 3D-marker controller with the original arguments
			Markers3D_PlaceMarkerSetLegacyInput(TheScripts_ScriptSphereArray[i].m_Id, MARKERTYPE_CYLINDER, &TheScripts_ScriptSphereArray[i].m_vecCenter, TheScripts_ScriptSphereArray[i].m_fRadius,
				SPHERE_MARKER_R, SPHERE_MARKER_G, SPHERE_MARKER_B, SPHERE_MARKER_A, SPHERE_MARKER_PULSE_PERIOD, SPHERE_MARKER_PULSE_FRACTION, 0);
	}
}

int32 TheScripts_AddScriptSphere(int32 id, CVector pos, float radius)
{
	int16 i = 0;
	for (i = 0; i < MAX_NUM_SCRIPT_SPHERES; i++) {
		if (!TheScripts_ScriptSphereArray[i].m_bInUse)
			break;
	}
#ifdef FIX_BUGS
	if (i == MAX_NUM_SCRIPT_SPHERES)
		return -1;
#endif
	TheScripts_ScriptSphereArray[i].m_bInUse = true;
	TheScripts_ScriptSphereArray[i].m_Id = id;
	TheScripts_ScriptSphereArray[i].m_vecCenter = pos;
	TheScripts_ScriptSphereArray[i].m_fRadius = radius;
	return TheScripts_GetNewUniqueScriptSphereIndex(i);
}

void TheScripts_RemoveScriptSphere(int32 index)
{
	index = TheScripts_GetActualScriptSphereIndex(index);
	if (index == -1)
		return;
	TheScripts_ScriptSphereArray[index].m_bInUse = false;
	TheScripts_ScriptSphereArray[index].m_Id = 0;
}

void TheScripts_AddToBuildingSwapArray(CBuilding* pBuilding, int32 old_model, int32 new_model)
{
	int i = 0;
	bool found = false;
	while (i < MAX_NUM_BUILDING_SWAPS && !found) {
		if (TheScripts_BuildingSwapArray[i].m_pBuilding == pBuilding)
			found = true;
		else
			i++;
	}
	if (found) {
		if (TheScripts_BuildingSwapArray[i].m_nOldModel == new_model) {
			TheScripts_BuildingSwapArray[i].m_pBuilding = nil;
			TheScripts_BuildingSwapArray[i].m_nOldModel = TheScripts_BuildingSwapArray[i].m_nNewModel = -1;
		}
		else {
			TheScripts_BuildingSwapArray[i].m_nNewModel = new_model;
		}
	}
	else {
		i = 0;
		while (i < MAX_NUM_BUILDING_SWAPS && !found) {
			if (TheScripts_BuildingSwapArray[i].m_pBuilding == nil)
				found = true;
			else
				i++;
		}
		if (found) {
			TheScripts_BuildingSwapArray[i].m_pBuilding = pBuilding;
			TheScripts_BuildingSwapArray[i].m_nNewModel = new_model;
			TheScripts_BuildingSwapArray[i].m_nOldModel = old_model;
		}
	}
}

void TheScripts_AddToInvisibilitySwapArray(CEntity* pEntity, bool remove)
{
	int i = 0;
	bool found = false;
	while (i < MAX_NUM_INVISIBILITY_SETTINGS && !found) {
		if (TheScripts_InvisibilitySettingArray[i] == pEntity)
			found = true;
		else
			i++;
	}
	if (found) {
		if (remove)
			TheScripts_InvisibilitySettingArray[i] = nil;
	}
	else if (!remove) {
		i = 0;
		while (i < MAX_NUM_INVISIBILITY_SETTINGS && !found) {
			if (TheScripts_InvisibilitySettingArray[i] == nil)
				found = true;
			else
				i++;
		}
		if (found)
			TheScripts_InvisibilitySettingArray[i] = pEntity;
	}
}

void TheScripts_UndoBuildingSwaps()
{
	for (int i = 0; i < MAX_NUM_BUILDING_SWAPS; i++) {
		if (TheScripts_BuildingSwapArray[i].m_pBuilding) {
			Building_ReplaceWithNewModel(TheScripts_BuildingSwapArray[i].m_pBuilding, TheScripts_BuildingSwapArray[i].m_nOldModel);
			TheScripts_BuildingSwapArray[i].m_pBuilding = nil;
			TheScripts_BuildingSwapArray[i].m_nOldModel = TheScripts_BuildingSwapArray[i].m_nNewModel = -1;
		}
	}
}

void TheScripts_UndoEntityInvisibilitySettings()
{
	for (int i = 0; i < MAX_NUM_INVISIBILITY_SETTINGS; i++) {
		if (TheScripts_InvisibilitySettingArray[i]) {
			ENT(TheScripts_InvisibilitySettingArray[i])->bIsVisible = true;
			TheScripts_InvisibilitySettingArray[i] = nil;
		}
	}
}

//- rouz edit (Claude)
