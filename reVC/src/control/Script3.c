//+ rouz edit (Claude)
// Script commands 500 to 799, in C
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
#include "Clock.h"
#include "Coronas.h"
#include "CutsceneMgr.h"
#include "PointLights.h"
#include "ProjectileInfo.h"
#include "Restart.h"
#include "GameLogic.h"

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
#define ENTSTATUS(e, s) (ENT(e)->m_status = (s))
#define CURWEAPON(e) (&PED(e)->m_weapons[PED(e)->m_currentWeapon])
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

// Whether a model is a taxi, as CVehicle::IsTaxi
static bool
IsTaxiModel(int mi)
{
	return mi == MI_TAXI || mi == MI_CABBIE || mi == MI_ZEBRA || mi == MI_KAUFMAN;
}

// The position of an entity as a zone position
static ZonesPosition
EntityZonePos(void *e)
{
	CVector v = EntityPos(e);
	return *(ZonesPosition*)&v;
}

// Whether the camera can see an entity's bounding sphere
static bool
EntitySphereVisible(void *e)
{
	float c[3];
	Entity_GetBoundCentre(Entity_GetPlaceable((CEntity*)e), ENT(e), c);
	CVector centre = Vec3(c[0], c[1], c[2]);
	return Camera_IsSphereVisible(&centre, Entity_GetBoundRadius(ENT(e)));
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

int8
RunningScript_ProcessCommands500To599(CRunningScript *self, int32 command)
{
	uint32 *pIp = &SCR->m_nIp;
	switch (command) {
	case COMMAND_IS_CAR_UPSIDEDOWN:
	{
		CollectParameters(pIp, 1);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pVehicle);
		UpdateCompareFlag(MAT(pVehicle)->uz <= -0.97f);
		return 0;
	}
	case COMMAND_GET_PLAYER_CHAR:
	{
		CollectParameters(pIp, 1);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		ScriptParams[0] = CPool_GetIndex(Pools_GetPedPool(), pPed);
		//- rouz edit (ChatGPT)
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_CANCEL_OVERRIDE_RESTART:
		Restart_CancelOverrideRestart(); // rouz edit (ChatGPT)
		return 0;
	case COMMAND_SET_POLICE_IGNORE_PLAYER:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		if (ScriptParams[1]) {
			PLAYER(pPed)->m_pWanted->m_bIgnoredByCops = true;
			World_StopAllLawEnforcersInTheirTracks();
		}
		else {
			PLAYER(pPed)->m_pWanted->m_bIgnoredByCops = false;
		}
		return 0;
	}
	/*
	case COMMAND_ADD_PAGER_MESSAGE_WITH_NUMBER:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 4);
		Pager_AddMessageWithNumber(&Pager_state,text, ScriptParams[0], -1, -1, -1, -1, -1,
			ScriptParams[1], ScriptParams[2], ScriptParams[3]);
		return 0;
	}
	*/
	case COMMAND_START_KILL_FRENZY:
	{
		wchar* text = GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 8);
		Darkel_StartFrenzy((eWeaponType)ScriptParams[0], ScriptParams[1], ScriptParams[2],
			ScriptParams[3], text, ScriptParams[4], ScriptParams[5],
			ScriptParams[6], ScriptParams[7] != 0, false);
		return 0;
	}
	case COMMAND_READ_KILL_FRENZY_STATUS:
	{
		ScriptParams[0] = Darkel_ReadStatus();
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_SQRT:
	{
		CollectParameters(pIp, 1);
		// Delegate the square root to the C implementation
		PARAMF(0) = ScriptMath_Sqrt(PARAMF(0));
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_LOCATE_PLAYER_ANY_MEANS_CAR_2D:
	case COMMAND_LOCATE_PLAYER_ON_FOOT_CAR_2D:
	case COMMAND_LOCATE_PLAYER_IN_CAR_CAR_2D:
	case COMMAND_LOCATE_PLAYER_ANY_MEANS_CAR_3D:
	case COMMAND_LOCATE_PLAYER_ON_FOOT_CAR_3D:
	case COMMAND_LOCATE_PLAYER_IN_CAR_CAR_3D:
		RunningScript_LocatePlayerCarCommand(self, command, pIp);
		return 0;
	case COMMAND_LOCATE_CHAR_ANY_MEANS_CAR_2D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_CAR_2D:
	case COMMAND_LOCATE_CHAR_IN_CAR_CAR_2D:
	case COMMAND_LOCATE_CHAR_ANY_MEANS_CAR_3D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_CAR_3D:
	case COMMAND_LOCATE_CHAR_IN_CAR_CAR_3D:
		RunningScript_LocateCharCarCommand(self, command, pIp);
		return 0;
	case COMMAND_GENERATE_RANDOM_FLOAT_IN_RANGE:
		CollectParameters(pIp, 2);
		PARAMF(0) = General_GetRandomNumberInRangeFloat(PARAMF(0), PARAMF(1));
		StoreParameters(pIp, 1);
		return 0;
	case COMMAND_GENERATE_RANDOM_INT_IN_RANGE:
		CollectParameters(pIp, 2);
		ScriptParams[0] = General_GetRandomNumberInRangeInt(ScriptParams[0], ScriptParams[1]);
		StoreParameters(pIp, 1);
		return 0;
	case COMMAND_LOCK_CAR_DOORS:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pVehicle);
		VEH(pVehicle)->m_nDoorLock = (eCarLock)ScriptParams[1];
		return 0;
	}
	case COMMAND_EXPLODE_CAR:
	{
		CollectParameters(pIp, 1);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pVehicle);
		Vehicle_BlowUpCar(pVehicle, nil);
		return 0;
	}
	case COMMAND_ADD_EXPLOSION:
		CollectParameters(pIp, 4);
#ifdef SIMPLER_MISSIONS
		if (!General_faststricmp(SCR->m_abScriptName, "hait2"))
			Explosion_AddNative(nil, nil, (eExplosionType)ScriptParams[3], &PARAMV(0), COLLISION_POINT_REF(PARAMV(0)), 0, true, 11.25f);
		else
#endif
			Explosion_AddNative(nil, nil, (eExplosionType)ScriptParams[3], &PARAMV(0), COLLISION_POINT_REF(PARAMV(0)), 0, true, -1.0f);
		return 0;

	case COMMAND_IS_CAR_UPRIGHT:
	{
		CollectParameters(pIp, 1);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pVehicle);
		UpdateCompareFlag(MAT(pVehicle)->uz >= 0.0f);
		return 0;
	}
	case COMMAND_TURN_CHAR_TO_FACE_CHAR:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pSourcePed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		CPed* pTargetPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[1]));
		//- rouz edit (ChatGPT)
		CVehicle* pVehicle = PED(pSourcePed)->bInVehicle ? PED(pSourcePed)->m_pMyVehicle : nil;
		CVector sourcePos = PED(pSourcePed)->bInVehicle ? EntityPos(pVehicle) : EntityPos(pSourcePed);
		CVector targetPos = PED(pTargetPed)->bInVehicle ? EntityPos(PED(pTargetPed)->m_pMyVehicle) : EntityPos(pTargetPed);
		float angle = General_GetATanOfXY(sourcePos.x - targetPos.x, sourcePos.y - targetPos.y) + HALFPI;
		if (angle > TWOPI)
			angle -= TWOPI;
		if (!pVehicle) {
			PED(pSourcePed)->m_fRotationCur = angle;
			PED(pSourcePed)->m_fRotationDest = angle;
			SetEntityHeading(pSourcePed, angle);
		}
		return 0;
	}
	case COMMAND_TURN_CHAR_TO_FACE_PLAYER:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pSourcePed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		CPed* pTargetPed = (CPed*)World_Players[ScriptParams[1]].m_pPed;
		CVehicle* pVehicle = PED(pSourcePed)->bInVehicle ? PED(pSourcePed)->m_pMyVehicle : nil;
		CVector sourcePos = PED(pSourcePed)->bInVehicle ? EntityPos(pVehicle) : EntityPos(pSourcePed);
		CVector targetPos = PED(pTargetPed)->bInVehicle ? EntityPos(PED(pTargetPed)->m_pMyVehicle) : EntityPos(pTargetPed);
		float angle = General_GetATanOfXY(sourcePos.x - targetPos.x, sourcePos.y - targetPos.y) + HALFPI;
		if (angle > TWOPI)
			angle -= TWOPI;
		if (!pVehicle) {
			PED(pSourcePed)->m_fRotationCur = angle;
			PED(pSourcePed)->m_fRotationDest = angle;
			SetEntityHeading(pSourcePed, angle);
		}
		return 0;
	}
	case COMMAND_TURN_PLAYER_TO_FACE_CHAR:
	{
		CollectParameters(pIp, 2);
		CPed* pSourcePed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pTargetPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[1]));
		//- rouz edit (ChatGPT)
		CVehicle* pVehicle = PED(pSourcePed)->bInVehicle ? PED(pSourcePed)->m_pMyVehicle : nil;
		CVector sourcePos = PED(pSourcePed)->bInVehicle ? EntityPos(pVehicle) : EntityPos(pSourcePed);
		CVector targetPos = PED(pTargetPed)->bInVehicle ? EntityPos(PED(pTargetPed)->m_pMyVehicle) : EntityPos(pTargetPed);
		float angle = General_GetATanOfXY(sourcePos.x - targetPos.x, sourcePos.y - targetPos.y) + HALFPI;
		if (angle > TWOPI)
			angle -= TWOPI;
		if (!pVehicle) {
			PED(pSourcePed)->m_fRotationCur = angle;
			PED(pSourcePed)->m_fRotationDest = angle;
			SetEntityHeading(pSourcePed, angle);
		}
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_GOTO_COORD_ON_FOOT:
	{
		CollectParameters(pIp, 3);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pPed);
		CVector target;
		target.x = PARAMF(1);
		target.y = PARAMF(2);
		target.z = World_FindGroundZForCoord(target.x, target.y);
		PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjectiveToPos(pPed, OBJECTIVE_GOTO_AREA_ON_FOOT, &target);
		return 0;
	}
	//case COMMAND_SET_CHAR_OBJ_GOTO_COORD_IN_CAR:
	case COMMAND_CREATE_PICKUP:
	{
		CollectParameters(pIp, 5);
		int16 model = ScriptParams[0];
		if (model < 0)
			model = TheScripts_UsedObjectArray[-model].index;
		CVector pos = PARAMV(2);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y) + PICKUP_PLACEMENT_OFFSET;
		Pickups_GetActualPickupIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
		ScriptParams[0] = Pickups_GenerateNewOneEx(pos, model, ScriptParams[1], 0, 0, false, nil);
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_HAS_PICKUP_BEEN_COLLECTED:
		CollectParameters(pIp, 1);
		UpdateCompareFlag(Pickups_IsPickUpPickedUp(ScriptParams[0]) != 0);
		return 0;
	case COMMAND_REMOVE_PICKUP:
		CollectParameters(pIp, 1);
		Pickups_RemovePickUp(ScriptParams[0]);
		return 0;
	case COMMAND_SET_TAXI_LIGHTS:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pVehicle);
		script_assert(VEH(pVehicle)->m_vehType == VEHICLE_TYPE_CAR);
		Automobile_SetTaxiLight(pVehicle, ScriptParams[1] != 0);
		return 0;
	}
	case COMMAND_PRINT_BIG_Q:
	{
		wchar* text = GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 2);
		Messages_AddBigMessageQ(text, ScriptParams[0], ScriptParams[1] - 1);
		return 0;
	}
	/*
	case COMMAND_PRINT_WITH_NUMBER_BIG_Q:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 3);
		Messages_AddBigMessageWithNumberQ(text, ScriptParams[1], ScriptParams[2] - 1,
			ScriptParams[0], -1, -1, -1, -1, -1);
		return 0;
	}
	*/
	case COMMAND_SET_GARAGE:
	{
		CollectParameters(pIp, 9);
		float infX = PARAMF(0);
		float infY = PARAMF(1);
		float infZ = PARAMF(2);
		float X2 = PARAMF(3);
		float Y2 = PARAMF(4);
		float supX = PARAMF(5);
		float supY = PARAMF(6);
		float supZ = PARAMF(7);
		ScriptParams[0] = Garages_AddOne(infX, infY, infZ, X2, Y2, supX, supY, supZ, ScriptParams[8], 0);
		StoreParameters(pIp, 1);
		return 0;
	}
	/*
	case COMMAND_SET_GARAGE_WITH_CAR_MODEL:
	{
		CollectParameters(pIp, 10);
		float infX = PARAMF(0);
		float infY = PARAMF(1);
		float infZ = PARAMF(2);
		float X2 = PARAMF(3);
		float Y2 = PARAMF(4);
		float supX = PARAMF(5);
		float supY = PARAMF(6);
		float supZ = PARAMF(7);
		ScriptParams[0] = CGarages::AddOne(infX, infY, infZ, X2, Y2, supX, supY, supZ, ScriptParams[8], ScriptParams[9]);
		StoreParameters(pIp, 1);
		return 0;
	}
	*/
	case COMMAND_SET_TARGET_CAR_FOR_MISSION_GARAGE:
	{
		CollectParameters(pIp, 2);
		CVehicle* pTarget;
		if (ScriptParams[1] >= 0) {
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			pTarget = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[1]));
			//- rouz edit (ChatGPT)
			script_assert(pTarget);
		}
		else {
			pTarget = nil;
		}
		Garages_SetTargetCarForMissonGarage(ScriptParams[0], pTarget);
		return 0;
	}
	case COMMAND_IS_CAR_IN_MISSION_GARAGE:
		CollectParameters(pIp, 1);
		UpdateCompareFlag(Garages_HasCarBeenDroppedOffYet(ScriptParams[0]));
		return 0;
/*
	case COMMAND_SET_FREE_BOMBS:
		CollectParameters(pIp, 1);
		CGarages::SetFreeBombs(ScriptParams[0] != 0);
		return 0;
	case COMMAND_SET_POWERPOINT:
	{
		CollectParameters(pIp, 7);
		float f1 = PARAMF(0);
		float f2 = PARAMF(1);
		float f3 = PARAMF(2);
		float f4 = PARAMF(3);
		float f5 = PARAMF(4);
		float f6 = PARAMF(5);
		float temp;

		if (f1 > f4) {
			temp = f1;
			f1 = f4;
			f4 = temp;
		}

		if (f2 > f5) {
			temp = f2;
			f2 = f5;
			f5 = temp;
		}

		if (f3 > f6) {
			temp = f3;
			f3 = f6;
			f6 = temp;
		}

		PowerPoints_GenerateNewOne(f1, f2, f3, f4, f5, f6, *(uint8*)&ScriptParams[6]);

		return 0;
	}
	case COMMAND_SET_ALL_TAXI_LIGHTS:
		CollectParameters(pIp, 1);
		CAutomobile::SetAllTaxiLights(ScriptParams[0] != 0);
		return 0;
	case COMMAND_IS_CAR_ARMED_WITH_ANY_BOMB:
	{
		CollectParameters(pIp, 1);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CAutomobile* pCar = (CAutomobile*)((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pCar);
		script_assert(VEH(pCar)->m_vehType == VEHICLE_TYPE_CAR);
		UpdateCompareFlag(VEH(pCar)->m_bombType != 0); //TODO: enum
		return 0;
	}
	*/
	case COMMAND_APPLY_BRAKES_TO_PLAYERS_CAR:
		CollectParameters(pIp, 2);
		Pad_SetApplyBrakes(ScriptParams[0], ScriptParams[1] != 0);
		return 0;
	case COMMAND_SET_PLAYER_HEALTH:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		PED(pPed)->m_fHealth = Min(ScriptParams[1], World_Players[ScriptParams[0]].m_nMaxHealth);
		return 0;
	}
	case COMMAND_SET_CHAR_HEALTH:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pPed);
		if (ScriptParams[1]) {
			PED(pPed)->m_fHealth = ScriptParams[1];
		}
		else if (PED(pPed)->bInVehicle) {
			Ped_SetDead(pPed);
			if (!Ped_IsPlayer((CEntity*)pPed))
				Entity_FlagToDestroyWhenNextProcessed((CEntity*)pPed);
		}
		else {
			Ped_SetDieDefault(pPed);
		}
		return 0;
	}
	case COMMAND_SET_CAR_HEALTH:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pVehicle);
		VEH(pVehicle)->m_fHealth = ScriptParams[1];
		return 0;
	}
	case COMMAND_GET_PLAYER_HEALTH:
	{
		CollectParameters(pIp, 1);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		ScriptParams[0] = PED(pPed)->m_fHealth;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_GET_CHAR_HEALTH:
	{
		CollectParameters(pIp, 1);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pPed);
		ScriptParams[0] = PED(pPed)->m_fHealth;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_GET_CAR_HEALTH:
	{
		CollectParameters(pIp, 1);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pVehicle);
		ScriptParams[0] = VEH(pVehicle)->m_fHealth;
		StoreParameters(pIp, 1);
		return 0;
	}
	/*
	case COMMAND_IS_CAR_ARMED_WITH_BOMB:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CAutomobile* pCar = (CAutomobile*)((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pCar);
		script_assert(VEH(pCar)->m_vehType == VEHICLE_TYPE_CAR);
		UpdateCompareFlag(VEH(pCar)->m_bombType == ScriptParams[1]);
		return 0;
	}
	*/
	case COMMAND_CHANGE_CAR_COLOUR:
	{
		CollectParameters(pIp, 3);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		if (ScriptParams[1] >= 256 || ScriptParams[2] >= 256)
			debug("CHANGE_CAR_COLOUR - Colours must be less than %d", 256);
		VEH(pVehicle)->m_currentColour1 = ScriptParams[1];
		VEH(pVehicle)->m_currentColour2 = ScriptParams[2];
		return 0;
	}
	case COMMAND_SWITCH_PED_ROADS_ON:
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
		PathFind_SwitchPedRoadsOffInArea(infX, supX, infY, supY, infZ, supZ, false);
		return 0;
	}
	case COMMAND_SWITCH_PED_ROADS_OFF:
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
		PathFind_SwitchPedRoadsOffInArea(infX, supX, infY, supY, infZ, supZ, true);
		return 0;
	}
	case COMMAND_CHAR_LOOK_AT_CHAR_ALWAYS:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pSourcePed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pSourcePed);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pTargetPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[1]));
		//- rouz edit (ChatGPT)
		script_assert(pTargetPed);
		Ped_SetLookFlagEntity(pSourcePed, (CEntity*)pTargetPed, true, false);
		Ped_SetLookTimer(pSourcePed, 60000);
		return 0;
	}
	case COMMAND_CHAR_LOOK_AT_PLAYER_ALWAYS:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pSourcePed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pSourcePed);
		CPed* pTargetPed = (CPed*)World_Players[ScriptParams[1]].m_pPed;
		script_assert(pTargetPed);
		Ped_SetLookFlagEntity(pSourcePed, (CEntity*)pTargetPed, true, false);
		Ped_SetLookTimer(pSourcePed, 60000);
		return 0;
	}
	case COMMAND_PLAYER_LOOK_AT_CHAR_ALWAYS:
	{
		CollectParameters(pIp, 2);
		CPed* pSourcePed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pSourcePed);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pTargetPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[1]));
		//- rouz edit (ChatGPT)
		script_assert(pTargetPed);
		Ped_SetLookFlagEntity(pSourcePed, (CEntity*)pTargetPed, true, false);
		Ped_SetLookTimer(pSourcePed, 60000);
		return 0;
	}
	case COMMAND_STOP_CHAR_LOOKING:
	{
		CollectParameters(pIp, 1);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pSourcePed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pSourcePed);
		Ped_ClearLookFlag(pSourcePed);
		PED(pSourcePed)->bKeepTryingToLook = false;
		if (PED(pSourcePed)->m_nPedState == PED_LOOK_HEADING || PED(pSourcePed)->m_nPedState == PED_LOOK_ENTITY)
			Ped_RestorePreviousState(pSourcePed);
		return 0;
	}
	case COMMAND_STOP_PLAYER_LOOKING:
	{
		CollectParameters(pIp, 1);
		CPed* pSourcePed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pSourcePed);
		Ped_ClearLookFlag(pSourcePed);
		PED(pSourcePed)->bKeepTryingToLook = false;
		if (PED(pSourcePed)->m_nPedState == PED_LOOK_HEADING || PED(pSourcePed)->m_nPedState == PED_LOOK_ENTITY)
			Ped_RestorePreviousState(pSourcePed);
		return 0;
	}
	/*
	case COMMAND_SWITCH_HELICOPTER:
		CollectParameters(pIp, 1);
		CHeli::ActivateHeli(ScriptParams[0] != 0);
		return 0;
	*/
	//case COMMAND_SET_GANG_ATTITUDE:
	//case COMMAND_SET_GANG_GANG_ATTITUDE:
	//case COMMAND_SET_GANG_PLAYER_ATTITUDE:
	case COMMAND_SET_GANG_PED_MODELS:
		CollectParameters(pIp, 3);
		Gangs_SetGangPedModels(ScriptParams[0], ScriptParams[1], ScriptParams[2]);
		return 0;
	case COMMAND_SET_GANG_CAR_MODEL:
		CollectParameters(pIp, 2);
		Gangs_SetGangVehicleModel(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_SET_GANG_WEAPONS:
		CollectParameters(pIp, 3);
		Gangs_SetGangWeapons(ScriptParams[0], (eWeaponType)ScriptParams[1], (eWeaponType)ScriptParams[2]);
		return 0;
	/*
	case COMMAND_SET_CHAR_OBJ_RUN_TO_AREA:
	{
		CollectParameters(pIp, 5);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pPed);
		float infX = PARAMF(1);
		float infY = PARAMF(2);
		float supX = PARAMF(3);
		float supY = PARAMF(4);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infX, &supX);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infY, &supY);
		CVector pos;
		pos.x = (infX + supX) / 2;
		pos.y = (infY + supY) / 2;
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
		// Delegate the radius of the area to the C implementation
		float radius = ScriptArea_Radius(pos.x, pos.y, infX, infY);
		PED(pPed)->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_RUN_TO_AREA, pos, radius);
		return 0;
	}
	*/
	case COMMAND_SET_CHAR_OBJ_RUN_TO_COORD:
	{
		CollectParameters(pIp, 3);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pPed);
		CVector pos;
		pos.x = PARAMF(1);
		pos.y = PARAMF(2);
		pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjectiveToPos(pPed, OBJECTIVE_RUN_TO_AREA, &pos);
		return 0;
	}
	/*
	case COMMAND_IS_PLAYER_TOUCHING_OBJECT_ON_FOOT:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(CPools::GetObjectPool(), ScriptParams[1]));
		//- rouz edit (ChatGPT)
		bool isTouching = false;
		if (PED(pPed)->bInVehicle)
			isTouching = false;
		else if (pPed->GetHasCollidedWith(pObject))
			isTouching = true;
		UpdateCompareFlag(isTouching);
		return 0;
	}
	case COMMAND_IS_CHAR_TOUCHING_OBJECT_ON_FOOT:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pPed);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(CPools::GetObjectPool(), ScriptParams[1]));
		//- rouz edit (ChatGPT)
		bool isTouching = false;
		if (pPed->InVehicle())
			isTouching = false;
		else if (pPed->GetHasCollidedWith(pObject))
			isTouching = true;
		UpdateCompareFlag(isTouching);
		return 0;
	}
	*/
	case COMMAND_LOAD_SPECIAL_CHARACTER:
	{
		CollectParameters(pIp, 1);
		char name[16];
		strncpy(name, (char*)&TheScripts_ScriptSpace[*pIp], KEY_LENGTH_IN_SCRIPT);
		for (int i = 0; i < KEY_LENGTH_IN_SCRIPT; i++)
			name[i] = tolower(name[i]);
		Streaming_RequestSpecialChar(ScriptParams[0] - 1, name, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_SCRIPTOWNED);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		return 0;
	}
	case COMMAND_HAS_SPECIAL_CHARACTER_LOADED:
	{
		CollectParameters(pIp, 1);
		UpdateCompareFlag(Streaming_HasSpecialCharLoaded(ScriptParams[0] - 1)); // rouz edit (ChatGPT)
		return 0;
	}
	/*
	case COMMAND_FLASH_CAR:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pVehicle);
		ENT(pVehicle)->bHasBlip = (ScriptParams[1] != 0);
		return 0;
	}
	case COMMAND_FLASH_CHAR:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pPed);
		ENT(pPed)->bHasBlip = (ScriptParams[1] != 0);
		return 0;
	}
	case COMMAND_FLASH_OBJECT:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(CPools::GetObjectPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pObject);
		ENT(pObject)->bHasBlip = (ScriptParams[1] != 0);
		return 0;
	}
	*/
	case COMMAND_IS_PLAYER_IN_REMOTE_MODE:
		CollectParameters(pIp, 1);
		UpdateCompareFlag(PlayerInfo_IsPlayerInRemoteMode(&World_Players[ScriptParams[0]]));
		return 0;
	/*
	case COMMAND_ARM_CAR_WITH_BOMB:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pVehicle);
		script_assert(VEH(pVehicle)->m_vehType == VEHICLE_TYPE_CAR);
		((CAutomobile*)pVehicle)->m_bombType = ScriptParams[1];
		((CAutomobile*)pVehicle)->m_pBombRigger = FindPlayerPed();
		return 0;
	}
	*/
	case COMMAND_SET_CHAR_PERSONALITY:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pPed);
		Ped_SetPedStats(pPed, ScriptParams[1]);
		return 0;
	}
	case COMMAND_SET_CUTSCENE_OFFSET:
		CollectParameters(pIp, 3);
		CutsceneMgr_ms_cutsceneOffset = PARAMV(0);
		return 0;
	case COMMAND_SET_ANIM_GROUP_FOR_CHAR:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pPed);
		PED(pPed)->m_animGroup = (AssocGroupId)ScriptParams[1];
		return 0;
	}
	/*
	case COMMAND_SET_ANIM_GROUP_FOR_PLAYER:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = CWorld::Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		PED(pPed)->m_animGroup = (AssocGroupId)ScriptParams[1];
		return 0;
	}
	*/
	case COMMAND_REQUEST_MODEL:
	{
		CollectParameters(pIp, 1);
		int model = ScriptParams[0];
		if (model < 0)
			model = TheScripts_UsedObjectArray[-model].index;
		Streaming_RequestModel(model, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_NOFADE | STREAMFLAGS_SCRIPTOWNED); // rouz edit (ChatGPT)
		return 0;
	}
	case COMMAND_HAS_MODEL_LOADED:
	{
		CollectParameters(pIp, 1);
		int model = ScriptParams[0];
		if (model < 0)
			model = TheScripts_UsedObjectArray[-model].index;
		UpdateCompareFlag(Streaming_HasModelLoaded(model)); // rouz edit (ChatGPT)
		return 0;
	}
	case COMMAND_MARK_MODEL_AS_NO_LONGER_NEEDED:
	{
		CollectParameters(pIp, 1);
		int model = ScriptParams[0];
		if (model < 0)
			model = TheScripts_UsedObjectArray[-model].index;
		Streaming_SetMissionDoesntRequireModel(model); // rouz edit (ChatGPT)
		return 0;
	}
	case COMMAND_GRAB_PHONE:
	{
		CollectParameters(pIp, 2);
		ScriptParams[0] = PhoneInfo_GrabPhone(&gPhoneInfo, PARAMF(0), PARAMF(1));
		StoreParameters(pIp, 1);
		return 0;
	}
	/*
	case COMMAND_SET_REPEATED_PHONE_MESSAGE:
	{
		CollectParameters(pIp, 1);
		wchar* text = CTheScripts::GetTextByKeyFromScript(pIp);
		gPhoneInfo.SetPhoneMessage_Repeatedly(ScriptParams[0], text, nil, nil, nil, nil, nil);
		return 0;
	}
	case COMMAND_SET_PHONE_MESSAGE:
	{
		CollectParameters(pIp, 1);
		wchar* text = CTheScripts::GetTextByKeyFromScript(pIp);
		gPhoneInfo.SetPhoneMessage_JustOnce(ScriptParams[0], text, nil, nil, nil, nil, nil);
		return 0;
	}
	case COMMAND_HAS_PHONE_DISPLAYED_MESSAGE:
	{
		CollectParameters(pIp, 1);
		UpdateCompareFlag(gPhoneInfo.HasMessageBeenDisplayed(ScriptParams[0]));
		return 0;
	}
	*/
	case COMMAND_TURN_PHONE_OFF:
	{
		CollectParameters(pIp, 1);
		PhoneInfo_SetPhoneMessage(&gPhoneInfo, ScriptParams[0], nil, nil, nil, nil, nil, nil, false);
		return 0;
	}
	case COMMAND_DRAW_CORONA:
	{
		CollectParameters(pIp, 9);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		Coronas_RegisterCoronaType((uintptr)self + *pIp, ScriptParams[6], ScriptParams[7], ScriptParams[8],
			255, &pos, PARAMF(3), 450.0f, ScriptParams[4], ScriptParams[5], 1, 0, 0, 0.0f);
		return 0;
	}
	case COMMAND_DRAW_LIGHT:
	{
		CollectParameters(pIp, 6);
		CVector pos = PARAMV(0);
		CVector unused = Vec3(0.0f, 0.0f, 0.0f);
		// Enter the C point-light algorithm with the original owner expressions
		PointLights_AddLightLegacy(0, PARAMV(0), Vec3(0.0f, 0.0f, 0.0f), 12.0f,
			ScriptParams[3] / 255.0f, ScriptParams[4] / 255.0f, ScriptParams[5] / 255.0f, 0, true);
		return 0;
	}
	//case COMMAND_STORE_WEATHER:
	//case COMMAND_RESTORE_WEATHER:
	case COMMAND_STORE_CLOCK:
		Clock_StoreClock();
		return 0;
	case COMMAND_RESTORE_CLOCK:
		Clock_RestoreClock();
		return 0;
	/*
	case COMMAND_RESTART_CRITICAL_MISSION:
	{
		CollectParameters(pIp, 4);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
		Restart_OverrideNextRestart(&pos, PARAMF(3)); // rouz edit (ChatGPT)
		if (CWorld::Players[CWorld::PlayerInFocus].m_WBState != WBSTATE_PLAYING)
			printf("RESTART_CRITICAL_MISSION - Player state is not PLAYING\n");
		CWorld::Players[CWorld::PlayerInFocus].PlayerFailedCriticalMission();
		return 0;
	}
	*/
	case COMMAND_IS_PLAYER_PLAYING:
	{
		CollectParameters(pIp, 1);
		UpdateCompareFlag(World_Players[ScriptParams[0]].m_WBState == WBSTATE_PLAYING);
		return 0;
	}
#ifdef GTA_SCRIPT_COLLECTIVE
	case COMMAND_SET_COLL_OBJ_NO_OBJ:
		CollectParameters(pIp, 1);
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_NONE);
		return 0;
#endif
	default:
		script_assert(0);
	}
	return -1;
}

int8
RunningScript_ProcessCommands600To699(CRunningScript *self, int32 command)
{
	uint32 *pIp = &SCR->m_nIp;
	switch (command){
#ifdef GTA_SCRIPT_COLLECTIVE
	case COMMAND_SET_COLL_OBJ_WAIT_ON_FOOT:
		CollectParameters(pIp, 1);
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_WAIT_ON_FOOT);
		return 0;
	case COMMAND_SET_COLL_OBJ_FLEE_ON_FOOT_TILL_SAFE:
		CollectParameters(pIp, 1);
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
		return 0;
	case COMMAND_SET_COLL_OBJ_GUARD_SPOT:
	{
		CollectParameters(pIp, 4);
		CVector pos = PARAMV(1);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_GUARD_AREA, pos);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_GUARD_AREA:
	{
		CollectParameters(pIp, 5);
		float infX = PARAMF(1);
		float supX = PARAMF(3);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infX, &supX);
		float infY = PARAMF(2);
		float supY = PARAMF(4);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infY, &supY);
		CVector pos;
		pos.x = (infX + supX) / 2;
		pos.y = (infY + supY) / 2;
		pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		// Delegate the radius of the area to the C implementation
		float radius = ScriptArea_Radius(pos.x, pos.y, infX, infY);
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_GUARD_AREA, pos, radius);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_WAIT_IN_CAR:
		CollectParameters(pIp, 1);
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_WAIT_IN_CAR);
		return 0;
	case COMMAND_SET_COLL_OBJ_KILL_CHAR_ON_FOOT:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[1]));
		//- rouz edit (ChatGPT)
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_KILL_CHAR_ON_FOOT, pPed);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_KILL_PLAYER_ON_FOOT:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = (CPed*)World_Players[ScriptParams[1]].m_pPed;
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_KILL_CHAR_ON_FOOT, pPed);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_KILL_CHAR_ANY_MEANS:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[1]));
		//- rouz edit (ChatGPT)
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_KILL_CHAR_ANY_MEANS, pPed);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_KILL_PLAYER_ANY_MEANS:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = (CPed*)World_Players[ScriptParams[1]].m_pPed;
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_KILL_CHAR_ANY_MEANS, pPed);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_FLEE_CHAR_ON_FOOT_TILL_SAFE:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[1]));
		//- rouz edit (ChatGPT)
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, pPed);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_FLEE_PLAYER_ON_FOOT_TILL_SAFE:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = (CPed*)World_Players[ScriptParams[1]].m_pPed;
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, pPed);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_FLEE_CHAR_ON_FOOT_ALWAYS:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[1]));
		//- rouz edit (ChatGPT)
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS, pPed);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_FLEE_PLAYER_ON_FOOT_ALWAYS:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = (CPed*)World_Players[ScriptParams[1]].m_pPed;
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS, pPed);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_GOTO_CHAR_ON_FOOT:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[1]));
		//- rouz edit (ChatGPT)
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_GOTO_CHAR_ON_FOOT, pPed);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_GOTO_PLAYER_ON_FOOT:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = (CPed*)World_Players[ScriptParams[1]].m_pPed;
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_GOTO_CHAR_ON_FOOT, pPed);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_LEAVE_CAR:
		CollectParameters(pIp, 1);
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_LEAVE_CAR);
		return 0;
	case COMMAND_SET_COLL_OBJ_ENTER_CAR_AS_PASSENGER:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[1]));
		//- rouz edit (ChatGPT)
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_ENTER_CAR_AS_PASSENGER, pVehicle);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_ENTER_CAR_AS_DRIVER:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[1]));
		//- rouz edit (ChatGPT)
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_ENTER_CAR_AS_DRIVER, pVehicle);
		return 0;
	}
	/*
	case COMMAND_SET_COLL_OBJ_FOLLOW_CAR_IN_CAR:
	case COMMAND_SET_COLL_OBJ_FIRE_AT_OBJECT_FROM_VEHICLE:
	case COMMAND_SET_COLL_OBJ_DESTROY_OBJECT:
	*/
	case COMMAND_SET_COLL_OBJ_DESTROY_CAR:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[1]));
		//- rouz edit (ChatGPT)
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_DESTROY_CAR, pVehicle);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_GOTO_AREA_ON_FOOT:
	{
		CollectParameters(pIp, 5);
		float infX = PARAMF(1);
		float supX = PARAMF(3);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infX, &supX);
		float infY = PARAMF(2);
		float supY = PARAMF(4);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infY, &supY);
		CVector pos;
		pos.x = (infX + supX) / 2;
		pos.y = (infY + supY) / 2;
		pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		// Delegate the radius of the area to the C implementation
		float radius = ScriptArea_Radius(pos.x, pos.y, infX, infY);
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_GOTO_AREA_ON_FOOT, pos, radius);
		return 0;
	}
	/*
	case COMMAND_SET_COLL_OBJ_GOTO_AREA_IN_CAR:
	case COMMAND_SET_COLL_OBJ_FOLLOW_CAR_ON_FOOT_WITH_OFFSET:
	case COMMAND_SET_COLL_OBJ_GUARD_ATTACK:
	*/
	case COMMAND_SET_COLL_OBJ_FOLLOW_ROUTE:
		CollectParameters(pIp, 3);
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_FOLLOW_ROUTE, ScriptParams[1], ScriptParams[2]);
		return 0;
	case COMMAND_SET_COLL_OBJ_GOTO_COORD_ON_FOOT:
	{
		CollectParameters(pIp, 3);
		CVector pos(PARAMF(1), PARAMF(2), World_FindGroundZForCoord(PARAMF(1), PARAMF(2)));
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_GOTO_AREA_ON_FOOT, pos);
		return 0;
	}
	//case COMMAND_SET_COLL_OBJ_GOTO_COORD_IN_CAR:
	case COMMAND_SET_COLL_OBJ_RUN_TO_AREA:
	{
		CollectParameters(pIp, 5);
		float infX = PARAMF(1);
		float supX = PARAMF(3);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infX, &supX);
		float infY = PARAMF(2);
		float supY = PARAMF(4);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infY, &supY);
		CVector pos;
		pos.x = (infX + supX) / 2;
		pos.y = (infY + supY) / 2;
		pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		// Delegate the radius of the area to the C implementation
		float radius = ScriptArea_Radius(pos.x, pos.y, infX, infY);
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_RUN_TO_AREA, pos, radius);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_RUN_TO_COORD:
	{
		CollectParameters(pIp, 3);
		CVector pos(PARAMF(1), PARAMF(2), World_FindGroundZForCoord(PARAMF(1), PARAMF(2)));
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_RUN_TO_AREA, pos);
		return 0;
	}
	case COMMAND_ADD_PEDS_IN_AREA_TO_COLL:
	{
		CollectParameters(pIp, 3);
		float X = PARAMF(0);
		float Y = PARAMF(1);
		float Z = World_FindGroundZForCoord(X, Y);
		float radius = PARAMF(2);
		ScriptParams[0] = TheScripts_AddPedsInAreaToCollective(X, Y, Z, radius);
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_ADD_PEDS_IN_VEHICLE_TO_COLL:
		CollectParameters(pIp, 1);
		ScriptParams[0] = TheScripts_AddPedsInVehicleToCollective(ScriptParams[0]);
		StoreParameters(pIp, 1);
		return 0;
	case COMMAND_CLEAR_COLL:
		CollectParameters(pIp, 1);
		for (int i = 0; i < MAX_NUM_COLLECTIVES; i++) {
			if (CTheScripts::CollectiveArray[i].colIndex == ScriptParams[0]) {
				CTheScripts::CollectiveArray[i].colIndex = -1;
				CTheScripts::CollectiveArray[i].pedIndex = 0;
			}
		}
		return 0;
	case COMMAND_IS_COLL_IN_CARS:
	{
		CollectParameters(pIp, 1);
		bool result = true;
		for (int i = 0; i < MAX_NUM_COLLECTIVES; i++) {
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), CTheScripts::CollectiveArray[i].pedIndex));
			//- rouz edit (ChatGPT)
			if (!pPed) {
				CTheScripts::CollectiveArray[i].colIndex = -1;
				CTheScripts::CollectiveArray[i].pedIndex = 0;
			}
			else {
				result = false;
				break;
			}
		}
		UpdateCompareFlag(result);
		return 0;
	}
	case COMMAND_LOCATE_COLL_ANY_MEANS_2D:
	case COMMAND_LOCATE_COLL_ON_FOOT_2D:
	case COMMAND_LOCATE_COLL_IN_CAR_2D:
	case COMMAND_LOCATE_STOPPED_COLL_ANY_MEANS_2D:
	case COMMAND_LOCATE_STOPPED_COLL_ON_FOOT_2D:
	case COMMAND_LOCATE_STOPPED_COLL_IN_CAR_2D:
		LocateCollectiveCommand(command, pIp);
		return 0;
	case COMMAND_LOCATE_COLL_ANY_MEANS_CHAR_2D:
	case COMMAND_LOCATE_COLL_ON_FOOT_CHAR_2D:
	case COMMAND_LOCATE_COLL_IN_CAR_CHAR_2D:
		LocateCollectiveCharCommand(command, pIp);
		return 0;
	case COMMAND_LOCATE_COLL_ANY_MEANS_CAR_2D:
	case COMMAND_LOCATE_COLL_ON_FOOT_CAR_2D:
	case COMMAND_LOCATE_COLL_IN_CAR_CAR_2D:
		LocateCollectiveCarCommand(command, pIp);
		return 0;
	case COMMAND_LOCATE_COLL_ANY_MEANS_PLAYER_2D:
	case COMMAND_LOCATE_COLL_ON_FOOT_PLAYER_2D:
	case COMMAND_LOCATE_COLL_IN_CAR_PLAYER_2D:
		LocateCollectivePlayerCommand(command, pIp);
		return 0;
	case COMMAND_IS_COLL_IN_AREA_2D:
	case COMMAND_IS_COLL_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_COLL_IN_AREA_IN_CAR_2D:
	case COMMAND_IS_COLL_STOPPED_IN_AREA_2D:
	case COMMAND_IS_COLL_STOPPED_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_COLL_STOPPED_IN_AREA_IN_CAR_2D:
		CollectiveInAreaCheckCommand(command, pIp);
		return 0;
	case COMMAND_GET_NUMBER_OF_PEDS_IN_COLL:
	{
		CollectParameters(pIp, 1);
		int total = 0;
		for (int i = 0; i < MAX_NUM_COLLECTIVES; i++) {
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), CTheScripts::CollectiveArray[i].pedIndex));
			//- rouz edit (ChatGPT)
			if (!pPed) {
				CTheScripts::CollectiveArray[i].colIndex = -1;
				CTheScripts::CollectiveArray[i].pedIndex = 0;
			}
			else {
				total++;
			}
		}
		ScriptParams[0] = total;
		StoreParameters(pIp, 1);
		return 0;
	}
#endif
	case COMMAND_SET_CHAR_HEED_THREATS:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pPed);
		PED(pPed)->bRespondsToThreats = (ScriptParams[1] != 0);
		return 0;
	}
	case COMMAND_SET_PLAYER_HEED_THREATS:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		PED(pPed)->bRespondsToThreats = (ScriptParams[1] != 0);
		return 0;
	}
	case COMMAND_GET_CONTROLLER_MODE:
#if defined(GTA_PC) && !defined(DETECT_PAD_INPUT_SWITCH)
		ScriptParams[0] = 0;
#else
		ScriptParams[0] = Input_affectedByController ? *Pad_GetModePtr(Pad_GetPad(0)) : 0; // rouz edit (ChatGPT)
#endif
		StoreParameters(pIp, 1);
		return 0;
	case COMMAND_SET_CAN_RESPRAY_CAR:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pVehicle);
		//assert(VEH(pVehicle)->m_vehType == VEHICLE_TYPE_CAR);
		// they DO call this for bikes, we don't really want to destroy the structure...
#ifdef FIX_BUGS
		if (VEH(pVehicle)->m_vehType == VEHICLE_TYPE_CAR)
#endif
			AUTO(pVehicle)->bFixedColour = (ScriptParams[1] == 0);
		
		return 0;
	}
	/*
	case COMMAND_IS_TAXI:
	{
		CollectParameters(pIp, 1);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pVehicle);
		UpdateCompareFlag(pVehicle->IsTaxi());
		return 0;
	}
	*/
	case COMMAND_UNLOAD_SPECIAL_CHARACTER:
		CollectParameters(pIp, 1);
		Streaming_SetMissionDoesntRequireSpecialChar(ScriptParams[0] - 1); // rouz edit (ChatGPT)
		return 0;
	case COMMAND_RESET_NUM_OF_MODELS_KILLED_BY_PLAYER:
		Darkel_ResetModelsKilledByPlayer();
		return 0;
	case COMMAND_GET_NUM_OF_MODELS_KILLED_BY_PLAYER:
		CollectParameters(pIp, 1);
		ScriptParams[0] = Darkel_QueryModelsKilledByPlayer(ScriptParams[0]);
		StoreParameters(pIp, 1);
		return 0;
	/*
	case COMMAND_ACTIVATE_GARAGE:
		CollectParameters(pIp, 1);
		CGarages::ActivateGarage(ScriptParams[0]);
		return 0;
	case COMMAND_SWITCH_TAXI_TIMER:
	{
		CollectParameters(pIp, 1);
		if (ScriptParams[0] != 0){
			CWorld::Players[CWorld::PlayerInFocus].m_nUnusedTaxiTimer = (*Timer_GetTimeInMilliseconds());
			CWorld::Players[CWorld::PlayerInFocus].m_bUnusedTaxiThing = true;
		}else{
			CWorld::Players[CWorld::PlayerInFocus].m_bUnusedTaxiThing = false;
		}
		return 0;
	}
	*/
	case COMMAND_CREATE_OBJECT_NO_OFFSET:
	{
		CollectParameters(pIp, 4);
		int mi = ScriptParams[0] >= 0 ? ScriptParams[0] : TheScripts_UsedObjectArray[-ScriptParams[0]].index;
//+ rouz edit (ChatGPT)
		// Allocate the scripted object without invoking C++ new.
		CObjectPool *objectPool = Pools_GetObjectPool();
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CObject* pObj = ((CObject*)CPool_New(objectPool));
		//- rouz edit (ChatGPT)
#ifdef FIX_BUGS
		if (!pObj) {
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			for (int32 i = 0; i < CPool_GetSize(objectPool); i++) {
				// Access raw storage through the C store or pool API
				CObject *existing = ((CObject*)CPool_GetSlot(objectPool, i));
			//- rouz edit (ChatGPT)
				if (existing && OBJ(existing)->ObjectCreatedBy == TEMP_OBJECT) {
					//+ rouz edit (ChatGPT)
					// Access raw storage through the C store or pool API
					int32 handle = CPool_GetIndex(objectPool, existing);
					//- rouz edit (ChatGPT)
					World_Remove((CEntity*)existing);
					Entity_DestructEntity((CEntity*)existing);
					//+ rouz edit (ChatGPT)
					// Access raw storage through the C store or pool API
					CPool_Delete(objectPool, existing);
					pObj = ((CObject*)CPool_NewAt(objectPool, handle));
					//- rouz edit (ChatGPT)
					break;
				}
			}
		}
		if (pObj)
#endif
			Object_Construct(pObj, mi, false);
		assert(pObj);
		OBJ(pObj)->ObjectCreatedBy = MISSION_OBJECT;
//- rouz edit (ChatGPT)
		CVector pos = PARAMV(1);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		// Place the new object
		MAT(pObj)->px = pos.x;
		MAT(pObj)->py = pos.y;
		MAT(pObj)->pz = pos.z;
		Placeable_SetOrientation(Entity_GetPlaceable((CEntity*)pObj), 0.0f, 0.0f, 0.0f);
		Matrix_UpdateRW(MAT(pObj));
		Entity_UpdateRwFrame((CEntity*)pObj);
		SimpleModelInfoC* pModelInfo = (SimpleModelInfoC*)ModelRegistry_Get(mi); // rouz edit (ChatGPT)
		if ((pModelInfo->base.m_type == MITYPE_SIMPLE || pModelInfo->base.m_type == MITYPE_TIME) && pModelInfo->simple.m_isBigBuilding)
			Entity_SetupBigBuilding((CEntity*)pObj);
		TheScripts_ClearSpaceForMissionEntityP(&pos, (CEntity*)pObj);
		World_Add((CEntity*)pObj);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		ScriptParams[0] = CPool_GetIndex(Pools_GetObjectPool(), pObj);
		//- rouz edit (ChatGPT)
		StoreParameters(pIp, 1);
		if (SCR->m_bIsMissionScript)
			TheScripts_MissionCleanUpAddEntityToList(ScriptParams[0], CLEANUP_OBJECT);
		return 0;
	}
	/*
	case COMMAND_IS_BOAT:
	{
		CollectParameters(pIp, 1);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pVehicle);
		UpdateCompareFlag(VEH(pVehicle)->m_vehType == VEHICLE_TYPE_BOAT);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_GOTO_AREA_ANY_MEANS:
	{
		CollectParameters(pIp, 5);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pPed);
		float infX = PARAMF(1);
		float infY = PARAMF(2);
		float supX = PARAMF(3);
		float supY = PARAMF(4);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infX, &supX);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infY, &supY);
		CVector pos;
		pos.x = (infX + supX) / 2;
		pos.y = (infY + supY) / 2;
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
		// Delegate the radius of the area to the C implementation
		float radius = ScriptArea_Radius(pos.x, pos.y, infX, infY);
		PED(pPed)->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_GOTO_AREA_ANY_MEANS, pos, radius);
		return 0;
	}
	*/
#ifdef GTA_SCRIPT_COLLECTIVE
	case COMMAND_SET_COLL_OBJ_GOTO_AREA_ANY_MEANS:
	{
		CollectParameters(pIp, 5);
		float infX = PARAMF(1);
		float supX = PARAMF(3);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infX, &supX);
		float infY = PARAMF(2);
		float supY = PARAMF(4);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infY, &supY);
		CVector pos;
		pos.x = (infX + supX) / 2;
		pos.y = (infY + supY) / 2;
		pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		// Delegate the radius of the area to the C implementation
		float radius = ScriptArea_Radius(pos.x, pos.y, infX, infY);
		TheScripts_SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_GOTO_AREA_ANY_MEANS, pos, radius);
		return 0;
	}
#endif
	case COMMAND_IS_PLAYER_STOPPED:
	{
		CollectParameters(pIp, 1);
		CPlayerInfo* pPlayer = &World_Players[ScriptParams[0]];
		UpdateCompareFlag(TheScripts_IsPlayerStopped(pPlayer));
		return 0;
	
	}
	/*
	case COMMAND_IS_CHAR_STOPPED:
	{
		CollectParameters(pIp, 1);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		UpdateCompareFlag(CTheScripts::IsPedStopped(pPed));
		return 0;
	}
	case COMMAND_MESSAGE_WAIT:
		CollectParameters(pIp, 2);
		m_nWakeTime = (*Timer_GetTimeInMilliseconds()) + ScriptParams[0];
		if (ScriptParams[1] != 0)
			m_bSkipWakeTime = true;
		return 1;
	case COMMAND_ADD_PARTICLE_EFFECT:
	{
		CollectParameters(pIp, 5);
		CVector pos = PARAMV(1);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
		CParticleObject::AddObject(ScriptParams[0], pos, ScriptParams[4] != 0);
		return 0;
	}
	*/
	case COMMAND_SWITCH_WIDESCREEN:
		CollectParameters(pIp, 1);
		if (ScriptParams[0] != 0)
			Camera_SetWideScreenOn();
		else
			Camera_SetWideScreenOff();
		return 0;
	/*
	case COMMAND_ADD_SPRITE_BLIP_FOR_CAR:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pVehicle);
		CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
		int id = CRadar::SetEntityBlip(BLIP_CAR, ScriptParams[0], 0, BLIP_DISPLAY_BOTH);
		CRadar::SetBlipSprite(id, ScriptParams[1]);
		ScriptParams[0] = id;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_ADD_SPRITE_BLIP_FOR_CHAR:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pPed);
		CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
		int id = CRadar::SetEntityBlip(BLIP_CHAR, ScriptParams[0], 1, BLIP_DISPLAY_BOTH);
		CRadar::SetBlipSprite(id, ScriptParams[1]);
		ScriptParams[0] = id;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_ADD_SPRITE_BLIP_FOR_OBJECT:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(CPools::GetObjectPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pObject);
		CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
		int id = CRadar::SetEntityBlip(BLIP_OBJECT, ScriptParams[0], 6, BLIP_DISPLAY_BOTH);
		CRadar::SetBlipSprite(id, ScriptParams[1]);
		ScriptParams[0] = id;
		StoreParameters(pIp, 1);
		return 0;
	}
	*/
	case COMMAND_ADD_SPRITE_BLIP_FOR_CONTACT_POINT:
	{
		CollectParameters(pIp, 4);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		Radar_GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
		int id = Radar_SetCoordBlip(BLIP_CONTACT_POINT, pos, 2, BLIP_DISPLAY_BOTH);
		Radar_SetBlipSprite(id, ScriptParams[3]);
		ScriptParams[0] = id;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_ADD_SPRITE_BLIP_FOR_COORD:
	{
		CollectParameters(pIp, 4);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		Radar_GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
		int id = Radar_SetCoordBlip(BLIP_COORD, pos, 5, BLIP_DISPLAY_BOTH);
		Radar_SetBlipSprite(id, ScriptParams[3]);
		ScriptParams[0] = id;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_SET_CHAR_ONLY_DAMAGED_BY_PLAYER:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pPed);
		ENT(pPed)->bOnlyDamagedByPlayer = (ScriptParams[1] != 0);
		return 0;
	}
	case COMMAND_SET_CAR_ONLY_DAMAGED_BY_PLAYER:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pVehicle);
		ENT(pVehicle)->bOnlyDamagedByPlayer = (ScriptParams[1] != 0);
		return 0;
	}
	case COMMAND_SET_CHAR_PROOFS:
	{
		CollectParameters(pIp, 6);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pPed);
		ENT(pPed)->bBulletProof = (ScriptParams[1] != 0);
		ENT(pPed)->bFireProof = (ScriptParams[2] != 0);
		ENT(pPed)->bExplosionProof = (ScriptParams[3] != 0);
		ENT(pPed)->bCollisionProof = (ScriptParams[4] != 0);
		ENT(pPed)->bMeleeProof = (ScriptParams[5] != 0);
		return 0;
	}
	case COMMAND_SET_CAR_PROOFS:
	{
		CollectParameters(pIp, 6);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pVehicle);
		ENT(pVehicle)->bBulletProof = (ScriptParams[1] != 0);
		ENT(pVehicle)->bFireProof = (ScriptParams[2] != 0);
		ENT(pVehicle)->bExplosionProof = (ScriptParams[3] != 0);
		ENT(pVehicle)->bCollisionProof = (ScriptParams[4] != 0);
		ENT(pVehicle)->bMeleeProof = (ScriptParams[5] != 0);
		return 0;
	}
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_2D:
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_ON_FOOT_2D:
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_IN_CAR_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_ON_FOOT_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_IN_CAR_2D:
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_3D:
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_IN_CAR_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_IN_CAR_3D:
		RunningScript_PlayerInAngledAreaCheckCommand(self, command, pIp);
		return 0;
	/*
	case COMMAND_DEACTIVATE_GARAGE:
		CollectParameters(pIp, 1);
		CGarages::DeActivateGarage(ScriptParams[0]);
		return 0;
	case COMMAND_GET_NUMBER_OF_CARS_COLLECTED_BY_GARAGE:
		CollectParameters(pIp, 1);
		ScriptParams[0] = CGarages::QueryCarsCollected(ScriptParams[0]);
		StoreParameters(pIp, 1);
		return 0;
	case COMMAND_HAS_CAR_BEEN_TAKEN_TO_GARAGE:
		CollectParameters(pIp, 2);
		UpdateCompareFlag(CGarages::HasThisCarBeenCollected(ScriptParams[0], ScriptParams[1] - 1));
		return 0;
	*/
	default:
		script_assert(0);
	}
	return -1;
}

int8
RunningScript_ProcessCommands700To799(CRunningScript *self, int32 command)
{
	uint32 *pIp = &SCR->m_nIp;
	switch (command){
	/*
	case COMMAND_SET_SWAT_REQUIRED:
		CollectParameters(pIp, 1);
		FindPlayerPed()->m_pWanted->m_bSwatRequired = (ScriptParams[0] != 0);
		return 0;
	case COMMAND_SET_FBI_REQUIRED:
		CollectParameters(pIp, 1);
		FindPlayerPed()->m_pWanted->m_bFbiRequired = (ScriptParams[0] != 0);
		return 0;
	case COMMAND_SET_ARMY_REQUIRED:
		CollectParameters(pIp, 1);
		FindPlayerPed()->m_pWanted->m_bArmyRequired = (ScriptParams[0] != 0);
		return 0;
	*/
	case COMMAND_IS_CAR_IN_WATER:
	{
		CollectParameters(pIp, 1);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		UpdateCompareFlag(pVehicle && PHYS(pVehicle)->bIsInWater);
		return 0;
	}
	case COMMAND_GET_CLOSEST_CHAR_NODE:
	{
		CollectParameters(pIp, 3);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		PathFind_GetNodePosition(PathFind_FindNodeClosestToCoorsEx(&pos, 1, 999999.9f, true, false, false, false), &PARAMV(0));
		StoreParameters(pIp, 3);
		return 0;
	}
	case COMMAND_GET_CLOSEST_CAR_NODE:
	{
		CollectParameters(pIp, 3);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		PathFind_FindNodeCoorsForScript(PathFind_FindNodeClosestToCoorsEx(&pos, 0, 999999.9f, true, true, false, false), &PARAMV(0));
		StoreParameters(pIp, 3);
		return 0;
	}
	case COMMAND_CAR_GOTO_COORDINATES_ACCURATE:
	{
		CollectParameters(pIp, 4);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pVehicle);
		CVector pos = PARAMV(1);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		pos.z += Entity_GetDistanceFromCentreOfMassToBaseOfModel(ENT(pVehicle));
		if (CarCtrl_JoinCarWithRoadSystemGotoCoors(pVehicle, pos, false))
			VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_GOTO_COORDS_STRAIGHT_ACCURATE;
		else
			VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_ACCURATE;
		ENTSTATUS(pVehicle, STATUS_PHYSICS);
		VEH(pVehicle)->bEngineOn = true;
		VEH(pVehicle)->AutoPilot.m_nCruiseSpeed = General_MaxInt(1, VEH(pVehicle)->AutoPilot.m_nCruiseSpeed);
		VEH(pVehicle)->AutoPilot.m_nAntiReverseTimer = (*Timer_GetTimeInMilliseconds());
		return 0;
	}
	/*
	case COMMAND_START_PACMAN_RACE:
		CollectParameters(pIp, 1);
		CPacManPickups::StartPacManRace(ScriptParams[0]);
		return 0;
	case COMMAND_START_PACMAN_RECORD:
		CPacManPickups::StartPacManRecord();
		return 0;
	case COMMAND_GET_NUMBER_OF_POWER_PILLS_EATEN:
		ScriptParams[0] = CPacManPickups::QueryPowerPillsEatenInRace();
		StoreParameters(pIp, 1);
		return 0;
	case COMMAND_CLEAR_PACMAN:
		CPacManPickups::CleanUpPacManStuff();
		return 0;
	case COMMAND_START_PACMAN_SCRAMBLE:
	{
		CollectParameters(pIp, 5);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
		CPacManPickups::StartPacManScramble(pos, PARAMF(3), ScriptParams[4]);
		return 0;
	}
	case COMMAND_GET_NUMBER_OF_POWER_PILLS_CARRIED:
		ScriptParams[0] = CPacManPickups::QueryPowerPillsCarriedByPlayer();
		StoreParameters(pIp, 1);
		return 0;
	case COMMAND_CLEAR_NUMBER_OF_POWER_PILLS_CARRIED:
		CPacManPickups::ResetPowerPillsCarriedByPlayer();
		return 0;
	*/
	case COMMAND_IS_CAR_ON_SCREEN:
	{
		CollectParameters(pIp, 1);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pVehicle);
		UpdateCompareFlag(EntitySphereVisible(pVehicle));
		return 0;
	}
	case COMMAND_IS_CHAR_ON_SCREEN:
	{
		CollectParameters(pIp, 1);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pPed);
		UpdateCompareFlag(EntitySphereVisible(pPed));
		return 0;
	}
	case COMMAND_IS_OBJECT_ON_SCREEN:
	{
		CollectParameters(pIp, 1);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pObject);
		UpdateCompareFlag(EntitySphereVisible(pObject));
		return 0;
	}
	/*
	case COMMAND_GOSUB_FILE:
	{
		CollectParameters(pIp, 2);
		script_assert(m_nStackPointer < MAX_STACK_DEPTH);
		m_anStack[m_nStackPointer++] = *pIp;
		SetIP(ScriptParams[0]);
		// ScriptParams[1] == filename
		return 0;
	}
	*/
	case COMMAND_GET_GROUND_Z_FOR_3D_COORD:
	{
		CollectParameters(pIp, 3);
		CVector pos = PARAMV(0);
		bool success;
		PARAMF(0) = World_FindGroundZFor3DCoord(pos.x, pos.y, pos.z, &success);
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_START_SCRIPT_FIRE:
	{
		CollectParameters(pIp, 3);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		ScriptParams[0] = FireManager_StartScriptFire(&gFireManager,&(pos), nil, 0.8f, 1);
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_IS_SCRIPT_FIRE_EXTINGUISHED:
		CollectParameters(pIp, 1);
		UpdateCompareFlag(FireManager_IsScriptFireExtinguish(&gFireManager,ScriptParams[0]));
		return 0;
	case COMMAND_REMOVE_SCRIPT_FIRE:
		CollectParameters(pIp, 1);
		FireManager_RemoveScriptFire(&gFireManager,ScriptParams[0]);
		return 0;
	/*
	case COMMAND_SET_COMEDY_CONTROLS:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pVehicle);
		VEH(pVehicle)->bComedyControls = (ScriptParams[1] != 0);
		return 0;
	}
	*/
	case COMMAND_BOAT_GOTO_COORDS:
	{
		CollectParameters(pIp, 4);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pVehicle);
		script_assert(VEH(pVehicle)->m_vehType == VEHICLE_TYPE_BOAT);
		CVehicle* pBoat = pVehicle;
		CVector pos = PARAMV(1);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			WaterLevel_GetWaterLevelXYZ(pos.x, pos.y, pos.z, &pos.z, false);
		VEH(pBoat)->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_ASTHECROWSWIMS;
		VEH(pBoat)->AutoPilot.m_vecDestinationCoors = *(AutoPilotVector*)&pos;
		ENTSTATUS(pBoat, STATUS_PHYSICS);
		VEH(pBoat)->bEngineOn = true;
		VEH(pBoat)->AutoPilot.m_nCruiseSpeed = General_MaxInt(1, VEH(pBoat)->AutoPilot.m_nCruiseSpeed);
		VEH(pBoat)->AutoPilot.m_nAntiReverseTimer = (*Timer_GetTimeInMilliseconds());
		return 0;
	}
	case COMMAND_BOAT_STOP:
	{
		CollectParameters(pIp, 1);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pVehicle);
		script_assert(VEH(pVehicle)->m_vehType == VEHICLE_TYPE_BOAT);
		CVehicle* pBoat = pVehicle;
		VEH(pBoat)->AutoPilot.m_nCarMission = MISSION_NONE;
		ENTSTATUS(pBoat, STATUS_PHYSICS);
		VEH(pBoat)->bEngineOn = false;
		VEH(pBoat)->AutoPilot.m_nCruiseSpeed = 0;
		return 0;
	}
	case COMMAND_IS_PLAYER_SHOOTING_IN_AREA:
	{
		CollectParameters(pIp, 6);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		float x1 = PARAMF(1);
		float y1 = PARAMF(2);
		float x2 = PARAMF(3);
		float y2 = PARAMF(4);
		UpdateCompareFlag(PED(pPed)->bIsShooting && IsWithinArea(pPed, x1, y1, x2, y2));
		if (ScriptParams[5])
			TheScripts_HighlightImportantArea((uintptr)self + *pIp, x1, y1, x2, y2, MAP_Z_LOW_LIMIT);
		if (TheScripts_DbgFlag)
			TheScripts_DrawDebugSquare(x1, y1, x2, y2);
		return 0;
	}
	case COMMAND_IS_CHAR_SHOOTING_IN_AREA:
	{
		CollectParameters(pIp, 6);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pPed);
		float x1 = PARAMF(1);
		float y1 = PARAMF(2);
		float x2 = PARAMF(3);
		float y2 = PARAMF(4);
		UpdateCompareFlag(PED(pPed)->bIsShooting && IsWithinArea(pPed, x1, y1, x2, y2));
		if (ScriptParams[5])
			TheScripts_HighlightImportantArea((uintptr)self + *pIp, x1, y1, x2, y2, MAP_Z_LOW_LIMIT);
		if (TheScripts_DbgFlag)
			TheScripts_DrawDebugSquare(x1, y1, x2, y2);
		return 0;
	}
	case COMMAND_IS_CURRENT_PLAYER_WEAPON:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		UpdateCompareFlag(ScriptParams[1] == CURWEAPON(pPed)->m_eWeaponType);
		return 0;
	}
	case COMMAND_IS_CURRENT_CHAR_WEAPON:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pPed);
		UpdateCompareFlag(ScriptParams[1] == CURWEAPON(pPed)->m_eWeaponType);
		return 0;
	}
	/*
	case COMMAND_CLEAR_NUMBER_OF_POWER_PILLS_EATEN:
		CPacManPickups::ResetPowerPillsEatenInRace();
		return 0;
	case COMMAND_ADD_POWER_PILL:
	{
		CollectParameters(pIp, 3);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
		CPacManPickups::GenerateOnePMPickUp(pos);
		return 0;
	}
	*/
	case COMMAND_SET_BOAT_CRUISE_SPEED:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pVehicle);
		script_assert(VEH(pVehicle)->m_vehType == VEHICLE_TYPE_BOAT);
		CVehicle* pBoat = pVehicle;
		VEH(pBoat)->AutoPilot.m_nCruiseSpeed = PARAMF(1);
		return 0;
	}
	/*
	case COMMAND_GET_RANDOM_CHAR_IN_AREA:
	{
		CollectParameters(pIp, 4);
		int ped_handle = -1;
		CVector pos;
		PlayerInfo_GetPlayerCoors(&pos);
		float x1 = PARAMF(0);
		float y1 = PARAMF(1);
		float x2 = PARAMF(2);
		float y2 = PARAMF(3);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		int i = CPool_GetSize(CPools::GetPedPool());
		//- rouz edit (ChatGPT)
		while (--i && ped_handle == -1){
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CPed* pPed = ((CPed*)CPool_GetSlot(CPools::GetPedPool(), i));
			//- rouz edit (ChatGPT)
			if (!pPed)
				continue;
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			if (CTheScripts::LastRandomPedId == CPool_GetIndex(CPools::GetPedPool(), pPed))
			//- rouz edit (ChatGPT)
				continue;
			if (PED(pPed)->CharCreatedBy != RANDOM_CHAR)
				continue;
			if (!Ped_IsPedInControl((CEntity*)pPed))
				continue;
			if (ENT(pPed)->bRemoveFromWorld)
				continue;
			if (PED(pPed)->bFadeOut)
				continue;
//			if (ENT(pPed)->m_modelIndex == MI_SCUM_WOM || ENT(pPed)->m_modelIndex == MI_SCUM_MAN)
//				continue;
			if (!RunningScript_ThisIsAValidRandomPed(self, PED(pPed)->m_nPedType))
				continue;
			if (PED(pPed)->bIsLeader || PED(pPed)->m_leader)
				continue;
			if (!IsWithinArea(pPed, x1, y1, x2, y2))
				continue;
			if (pos.z - PED_FIND_Z_OFFSET > EntityPos(pPed).z)
				continue;
			if (pos.z + PED_FIND_Z_OFFSET < EntityPos(pPed).z)
				continue;
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			ped_handle = CPool_GetIndex(CPools::GetPedPool(), pPed);
			//- rouz edit (ChatGPT)
			CTheScripts::LastRandomPedId = ped_handle;
			PED(pPed)->CharCreatedBy = MISSION_CHAR;
			PED(pPed)->bRespondsToThreats = false;
			++Population_nTotalMissionPeds; // rouz edit (ChatGPT)
			if (SCR->m_bIsMissionScript)
				CTheScripts::MissionCleanUp.AddEntityToList(ped_handle, CLEANUP_CHAR);
		}
		ScriptParams[0] = ped_handle;
		StoreParameters(pIp, 1);
		return 0;
	}
	*/
	case COMMAND_GET_RANDOM_CHAR_IN_ZONE:
	{
		char zone[KEY_LENGTH_IN_SCRIPT];
		strncpy(zone, (const char*)&TheScripts_ScriptSpace[*pIp], KEY_LENGTH_IN_SCRIPT);
		int nZone = Zones_FindZoneByLabelAndReturnIndex(zone, ZONE_DEFAULT);
		if (nZone != -1)
			*pIp += KEY_LENGTH_IN_SCRIPT;
		CZone* pZone = Zones_GetNavigationZone(nZone);
		CollectParameters(pIp, 3);
		int ped_handle = -1;
		CVector pos;
		PlayerInfo_GetPlayerCoors(&pos);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		int i = CPool_GetSize(Pools_GetPedPool());
		//- rouz edit (ChatGPT)
		while (--i && ped_handle == -1) {
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CPed* pPed = ((CPed*)CPool_GetSlot(Pools_GetPedPool(), i));
			//- rouz edit (ChatGPT)
			if (!pPed)
				continue;
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			if (TheScripts_LastRandomPedId == CPool_GetIndex(Pools_GetPedPool(), pPed))
			//- rouz edit (ChatGPT)
				continue;
			if (PED(pPed)->CharCreatedBy != RANDOM_CHAR)
				continue;
			if (!Ped_IsPedInControl((CEntity*)pPed))
				continue;
			if (ENT(pPed)->bRemoveFromWorld)
				continue;
			if (PED(pPed)->bFadeOut)
				continue;
			if (PED(pPed)->m_nWaitState != WAITSTATE_FALSE)
				continue;
			if (!RunningScript_ThisIsAValidRandomPed(self, PED(pPed)->m_nPedType, ScriptParams[0], ScriptParams[1], ScriptParams[2]))
				continue;
			if (PED(pPed)->bIsLeader || PED(pPed)->m_leader)
				continue;
			if (!Zones_PointLiesWithinZone(EntityZonePos(pPed), pZone))
				continue;
			if (pos.z - PED_FIND_Z_OFFSET > EntityPos(pPed).z)
				continue;
			if (pos.z + PED_FIND_Z_OFFSET < EntityPos(pPed).z)
				continue;
			bool found;
			World_FindRoofZFor3DCoord(pos.x, pos.y, pos.z, &found);
			if (found)
				continue;
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			ped_handle = CPool_GetIndex(Pools_GetPedPool(), pPed);
			//- rouz edit (ChatGPT)
			TheScripts_LastRandomPedId = ped_handle;
			PED(pPed)->CharCreatedBy = MISSION_CHAR;
			PED(pPed)->bRespondsToThreats = false;
			++Population_nTotalMissionPeds; // rouz edit (ChatGPT)
			if (SCR->m_bIsMissionScript)
				TheScripts_MissionCleanUpAddEntityToList(ped_handle, CLEANUP_CHAR);
		}
		ScriptParams[0] = ped_handle;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_IS_PLAYER_IN_TAXI:
	{
		CollectParameters(pIp, 1);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		UpdateCompareFlag(PED(pPed)->bInVehicle && IsTaxiModel(ENT(PED(pPed)->m_pMyVehicle)->m_modelIndex));
		return 0;
	}
	case COMMAND_IS_PLAYER_SHOOTING:
	{
		CollectParameters(pIp, 1);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(pPed);
		UpdateCompareFlag(PED(pPed)->bIsShooting);
		return 0;
	}
	case COMMAND_IS_CHAR_SHOOTING:
	{
		CollectParameters(pIp, 1);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pPed);
		UpdateCompareFlag(PED(pPed)->bIsShooting);
		return 0;
	}
	case COMMAND_CREATE_MONEY_PICKUP:
	{
		CollectParameters(pIp, 4);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y) + PICKUP_PLACEMENT_OFFSET;
		Pickups_GetActualPickupIndex(CollectNextParameterWithoutIncreasingPC(*pIp));
		ScriptParams[0] = Pickups_GenerateNewOneEx(pos, MI_MONEY, PICKUP_MONEY, ScriptParams[3], 0, false, nil);
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_SET_CHAR_ACCURACY:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pPed);
		PED(pPed)->m_wepAccuracy = ScriptParams[1];
		return 0;
	}
	case COMMAND_GET_CAR_SPEED:
	{
		CollectParameters(pIp, 1);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pVehicle);
		VectorMath3 zero = { 0.0f, 0.0f, 0.0f };
		VectorMath3 speed = Physical_GetSpeed(PHYS(pVehicle), zero);
		PARAMF(0) = Sqrt(speed.x * speed.x + speed.y * speed.y + speed.z * speed.z) * GAME_SPEED_TO_METERS_PER_SECOND;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_LOAD_CUTSCENE:
	{
		char name[KEY_LENGTH_IN_SCRIPT];
		strncpy(name, (const char*)&TheScripts_ScriptSpace[*pIp], KEY_LENGTH_IN_SCRIPT);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		CutsceneMgr_LoadCutsceneData(name);
		return 0;
	}
	case COMMAND_CREATE_CUTSCENE_OBJECT:
	{
		CollectParameters(pIp, 1);
		CCutsceneObject* pCutObj = CutsceneMgr_CreateCutsceneObject(ScriptParams[0]);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		ScriptParams[0] = CPool_GetIndex(Pools_GetObjectPool(), pCutObj);
		//- rouz edit (ChatGPT)
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_SET_CUTSCENE_ANIM:
	{
		CollectParameters(pIp, 1);
		char name[KEY_LENGTH_IN_SCRIPT];
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pObject);
		strncpy(name, (const char*)&TheScripts_ScriptSpace[*pIp], KEY_LENGTH_IN_SCRIPT);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		CutsceneMgr_SetCutsceneAnim(name, pObject);
		return 0;
	}
	case COMMAND_START_CUTSCENE:
		CutsceneMgr_ms_cutsceneLoadStatus = 1;
		return 0;
	case COMMAND_GET_CUTSCENE_TIME:
		ScriptParams[0] = 1000.0f * CutsceneMgr_ms_cutsceneTimer;
		StoreParameters(pIp, 1);
		return 0;
	case COMMAND_HAS_CUTSCENE_FINISHED:
		UpdateCompareFlag(CutsceneMgr_HasCutsceneFinished());
		return 0;
	case COMMAND_CLEAR_CUTSCENE:
		CutsceneMgr_DeleteCutsceneData();
		return 0;
	case COMMAND_RESTORE_CAMERA_JUMPCUT:
		Camera_RestoreWithJumpCut();
		return 0;
	case COMMAND_CREATE_COLLECTABLE1:
	{
		CollectParameters(pIp, 3);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y) + PICKUP_PLACEMENT_OFFSET;
		Pickups_GenerateNewOneEx(pos, MI_COLLECTABLE1, PICKUP_COLLECTABLE1, 0, 0, false, nil);
		return 0;
	}
	case COMMAND_SET_COLLECTABLE1_TOTAL:
		CollectParameters(pIp, 1);
		World_Players[World_PlayerInFocus].m_nTotalPackages = ScriptParams[0];
		return 0;
	/*
	case COMMAND_IS_PROJECTILE_IN_AREA:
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
		UpdateCompareFlag(ProjectileInfo_IsProjectileInRange(infX, supX, infY, supY, infZ, supZ, false));
		if (CTheScripts::DbgFlag)
			CTheScripts::DrawDebugCube(infX, infY, infZ, supX, supY, supZ);
		return 0;
	}
	case COMMAND_DESTROY_PROJECTILES_IN_AREA:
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
		UpdateCompareFlag(ProjectileInfo_IsProjectileInRange(infX, supX, infY, supY, infZ, supZ, true));
		if (CTheScripts::DbgFlag)
			CTheScripts::DrawDebugCube(infX, infY, infZ, supX, supY, supZ);
		return 0;
	}
	case COMMAND_DROP_MINE:
	{
		CollectParameters(pIp, 3);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y) + PICKUP_PLACEMENT_OFFSET;
		CPickups::GenerateNewOne(pos, MI_CARMINE, PICKUP_MINE_INACTIVE, 0);
		return 0;
	}
	case COMMAND_DROP_NAUTICAL_MINE:
	{
		CollectParameters(pIp, 3);
		CVector pos = PARAMV(0);
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y) + PICKUP_PLACEMENT_OFFSET;
		CPickups::GenerateNewOne(pos, MI_NAUTICALMINE, PICKUP_MINE_INACTIVE, 0);
		return 0;
	}
	*/
	case COMMAND_IS_CHAR_MODEL:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pPed);
		UpdateCompareFlag(ScriptParams[1] == ENT(pPed)->m_modelIndex);
		return 0;
	}
	case COMMAND_LOAD_SPECIAL_MODEL:
	{
		CollectParameters(pIp, 1);
		char name[KEY_LENGTH_IN_SCRIPT];
		strncpy(name, (const char*)&TheScripts_ScriptSpace[*pIp], KEY_LENGTH_IN_SCRIPT);
		for (int i = 0; i < KEY_LENGTH_IN_SCRIPT; i++)
			name[i] = tolower(name[i]);
		Streaming_RequestSpecialModel(ScriptParams[0], name, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_SCRIPTOWNED);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		return 0;
	}
	//case COMMAND_CREATE_CUTSCENE_HEAD:
	//case COMMAND_SET_CUTSCENE_HEAD_ANIM:
	case COMMAND_SIN:
		CollectParameters(pIp, 1);
		// Delegate the sine to the C implementation
		PARAMF(0) = ScriptMath_SinDegrees(PARAMF(0));
		StoreParameters(pIp, 1);
		return 0;
	case COMMAND_COS:
		CollectParameters(pIp, 1);
		// Delegate the cosine to the C implementation
		PARAMF(0) = ScriptMath_CosDegrees(PARAMF(0));
		StoreParameters(pIp, 1);
		return 0;
	case COMMAND_GET_CAR_FORWARD_X:
	{
		CollectParameters(pIp, 1);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		// Delegate the direction to the C implementation
		float forwardX = ScriptMath_GroundDirection(MAT(pVehicle)->fx, MAT(pVehicle)->fx, MAT(pVehicle)->fy);
		PARAMF(0) = forwardX;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_GET_CAR_FORWARD_Y:
	{
		CollectParameters(pIp, 1);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		// Delegate the direction to the C implementation
		float forwardY = ScriptMath_GroundDirection(MAT(pVehicle)->fy, MAT(pVehicle)->fx, MAT(pVehicle)->fy);
		PARAMF(0) = forwardY;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_CHANGE_GARAGE_TYPE:
		CollectParameters(pIp, 2);
		Garages_ChangeGarageType(ScriptParams[0], ScriptParams[1], 0);
		return 0;
	/*
	case COMMAND_ACTIVATE_CRUSHER_CRANE:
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
			DEGTORAD(PARAMF(9)), true, false,
			PARAMF(0), PARAMF(1));
		return 0;
	}
	case COMMAND_PRINT_WITH_2_NUMBERS:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 4);
		Messages_AddMessageWithNumber(text, ScriptParams[2], ScriptParams[3], ScriptParams[0], ScriptParams[1], -1, -1, -1, -1);
		return 0;
	}
	*/
	case COMMAND_PRINT_WITH_2_NUMBERS_NOW:
	{
		wchar* text = GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 4);
		Messages_AddMessageJumpQWithNumber(text, ScriptParams[2], ScriptParams[3], ScriptParams[0], ScriptParams[1], -1, -1, -1, -1);
		return 0;
	}
	/*
	case COMMAND_PRINT_WITH_2_NUMBERS_SOON:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 4);
		Messages_AddMessageSoonWithNumber(text, ScriptParams[2], ScriptParams[3], ScriptParams[0], ScriptParams[1], -1, -1, -1, -1);
		return 0;
	}
	*/
	case COMMAND_PRINT_WITH_3_NUMBERS:
	{
		wchar* text = GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 5);
		Messages_AddMessageWithNumber(text, ScriptParams[3], ScriptParams[4], ScriptParams[0], ScriptParams[1], ScriptParams[2], -1, -1, -1);
		return 0;
	}
	/*
	case COMMAND_PRINT_WITH_3_NUMBERS_NOW:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 5);
		Messages_AddMessageJumpQWithNumber(text, ScriptParams[3], ScriptParams[4], ScriptParams[0], ScriptParams[1], ScriptParams[2], -1, -1, -1);
		return 0;
	}
	case COMMAND_PRINT_WITH_3_NUMBERS_SOON:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 5);
		Messages_AddMessageSoonWithNumber(text, ScriptParams[3], ScriptParams[4], ScriptParams[0], ScriptParams[1], ScriptParams[2], -1, -1, -1);
		return 0;
	}
	*/
	case COMMAND_PRINT_WITH_4_NUMBERS:
	{
		wchar* text = GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 6);
		Messages_AddMessageWithNumber(text, ScriptParams[4], ScriptParams[5], ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], -1, -1);
		return 0;
	}
	/*
	case COMMAND_PRINT_WITH_4_NUMBERS_NOW:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 6);
		Messages_AddMessageJumpQWithNumber(text, ScriptParams[4], ScriptParams[5], ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], -1, -1);
		return 0;
	}
	case COMMAND_PRINT_WITH_4_NUMBERS_SOON:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 6);
		Messages_AddMessageSoonWithNumber(text, ScriptParams[4], ScriptParams[5], ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], -1, -1);
		return 0;
	}
	case COMMAND_PRINT_WITH_5_NUMBERS:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 7);
		Messages_AddMessageWithNumber(text, ScriptParams[5], ScriptParams[6], ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4], -1);
		return 0;
	}
	case COMMAND_PRINT_WITH_5_NUMBERS_NOW:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 7);
		Messages_AddMessageJumpQWithNumber(text, ScriptParams[5], ScriptParams[6], ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4], -1);
		return 0;
	}
	case COMMAND_PRINT_WITH_5_NUMBERS_SOON:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 7);
		Messages_AddMessageSoonWithNumber(text, ScriptParams[5], ScriptParams[6], ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4], -1);
		return 0;
	}
	*/
	case COMMAND_PRINT_WITH_6_NUMBERS:
	{
		wchar* text = GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 8);
		Messages_AddMessageWithNumber(text, ScriptParams[6], ScriptParams[7], ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4], ScriptParams[5]);
		return 0;
	}
	/*
	case COMMAND_PRINT_WITH_6_NUMBERS_NOW:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 8);
		Messages_AddMessageJumpQWithNumber(text, ScriptParams[6], ScriptParams[7], ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4], ScriptParams[5]);
		return 0;
	}
	case COMMAND_PRINT_WITH_6_NUMBERS_SOON:
	{
		wchar* text = CTheScripts::GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 8);
		Messages_AddMessageSoonWithNumber(text, ScriptParams[6], ScriptParams[7], ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4], ScriptParams[5]);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_FOLLOW_CHAR_IN_FORMATION:
	{
		CollectParameters(pIp, 3);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pPed);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pTargetPed = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[1]));
		//- rouz edit (ChatGPT)
		PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_SetObjectiveEntity(pPed, OBJECTIVE_FOLLOW_CHAR_IN_FORMATION, pTargetPed);
		pPed->SetFormation((eFormation)ScriptParams[2]);
		return 0;
	}
	*/
	case COMMAND_PLAYER_MADE_PROGRESS:
		CollectParameters(pIp, 1);
		Stats_ProgressMade += ScriptParams[0];
		return 0;
	case COMMAND_SET_PROGRESS_TOTAL:
		CollectParameters(pIp, 1);
		Stats_TotalProgressInGame = ScriptParams[0];
		if (Game_germanGame)
			Stats_TotalProgressInGame -= 2;
		return 0;
	case COMMAND_REGISTER_JUMP_DISTANCE:
		CollectParameters(pIp, 1);
		Stats_MaximumJumpDistance = General_MaxFloat(Stats_MaximumJumpDistance, PARAMF(0));
		return 0;
	case COMMAND_REGISTER_JUMP_HEIGHT:
		CollectParameters(pIp, 1);
		Stats_MaximumJumpHeight = General_MaxFloat(Stats_MaximumJumpHeight, PARAMF(0));
		return 0;
	case COMMAND_REGISTER_JUMP_FLIPS:
		CollectParameters(pIp, 1);
		Stats_MaximumJumpFlips = General_MaxInt(Stats_MaximumJumpFlips, ScriptParams[0]);
		return 0;
	case COMMAND_REGISTER_JUMP_SPINS:
		CollectParameters(pIp, 1);
		Stats_MaximumJumpSpins = General_MaxInt(Stats_MaximumJumpSpins, ScriptParams[0]);
		return 0;
	case COMMAND_REGISTER_JUMP_STUNT:
		CollectParameters(pIp, 1);
		Stats_BestStuntJump = General_MaxInt(Stats_BestStuntJump, ScriptParams[0]);
		return 0;
	case COMMAND_REGISTER_UNIQUE_JUMP_FOUND:
		++Stats_NumberOfUniqueJumpsFound;
		return 0;
	case COMMAND_SET_UNIQUE_JUMPS_TOTAL:
		CollectParameters(pIp, 1);
		Stats_TotalNumberOfUniqueJumps = ScriptParams[0];
		return 0;
	case COMMAND_REGISTER_PASSENGER_DROPPED_OFF_TAXI:
		++Stats_PassengersDroppedOffWithTaxi;
		return 0;
	case COMMAND_REGISTER_MONEY_MADE_TAXI:
		CollectParameters(pIp, 1);
		Stats_MoneyMadeWithTaxi += ScriptParams[0];
		return 0;
	case COMMAND_REGISTER_MISSION_GIVEN:
		++Stats_MissionsGiven;
		return 0;
	case COMMAND_REGISTER_MISSION_PASSED:
	{
		char name[KEY_LENGTH_IN_SCRIPT];
		strncpy(name, (const char*)&TheScripts_ScriptSpace[*pIp], KEY_LENGTH_IN_SCRIPT);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		strncpy(Stats_LastMissionPassedName, name, KEY_LENGTH_IN_SCRIPT);
		++Stats_MissionsPassed;
		Stats_CheckPointReachedSuccessfully();
		TheScripts_LastMissionPassedTime = (*Timer_GetTimeInMilliseconds());
		GameLogic_RemoveShortCutDropOffPointForMission();
		return 0;
	}
	case COMMAND_SET_CHAR_RUNNING:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pPed);
		PED(pPed)->bIsRunning = (ScriptParams[1] != 0);
		return 0;
	}
	case COMMAND_REMOVE_ALL_SCRIPT_FIRES:
		FireManager_RemoveAllScriptFires(&gFireManager);
		return 0;
	/*
	case COMMAND_IS_FIRST_CAR_COLOUR:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pVehicle);
		UpdateCompareFlag(VEH(pVehicle)->m_currentColour1 == ScriptParams[1]);
		return 0;
	}
	case COMMAND_IS_SECOND_CAR_COLOUR:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		script_assert(pVehicle);
		UpdateCompareFlag(VEH(pVehicle)->m_currentColour2 == ScriptParams[1]);
		return 0;
	}
	*/
	case COMMAND_HAS_CHAR_BEEN_DAMAGED_BY_WEAPON:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		bool result = false;
		if (!pPed)
			printf("HAS_CHAR_BEEN_DAMAGED_BY_WEAPON - Character doesn't exist\n");
		else {
			if (ScriptParams[1] == WEAPONTYPE_ANYMELEE || ScriptParams[1] == WEAPONTYPE_ANYWEAPON)
				result = RunningScript_CheckDamagedWeaponType(self, PED(pPed)->m_lastWepDam, ScriptParams[1]);
			else
				result = ScriptParams[1] == PED(pPed)->m_lastWepDam;
		}
		UpdateCompareFlag(result);
		return 0;
	}
	case COMMAND_HAS_CAR_BEEN_DAMAGED_BY_WEAPON:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
		//- rouz edit (ChatGPT)
		bool result = false;
		if (!pVehicle)
			printf("HAS_CAR_BEEN_DAMAGED_BY_WEAPON - Vehicle doesn't exist\n");
		else {
			if (ScriptParams[1] == WEAPONTYPE_ANYMELEE || ScriptParams[1] == WEAPONTYPE_ANYWEAPON)
				result = RunningScript_CheckDamagedWeaponType(self, VEH(pVehicle)->m_nLastWeaponDamage, ScriptParams[1]);
			else
				result = ScriptParams[1] == VEH(pVehicle)->m_nLastWeaponDamage;
		}
		UpdateCompareFlag(result);
		return 0;
	}
	case COMMAND_IS_CHAR_IN_CHARS_GROUP:
	{
		CollectParameters(pIp, 2);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		CPed* pLeader = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[1]));
		//- rouz edit (ChatGPT)
		script_assert(pPed);
		script_assert(pLeader);
		UpdateCompareFlag(PED(pPed)->m_leader == pLeader && !PED(pPed)->bWaitForLeaderToComeCloser);
		return 0;
	}
	default:
		script_assert(0);
	}
	return -1;
}

//- rouz edit (Claude)
