//+ rouz edit (Claude)
// Script area, locate, save and cleanup helpers, in C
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
#include "Lines.h"
#include "SaveBuf.h"
#include "Shadows.h"
#include "PedLogic.h"
#include "VehicleLogic.h"
#include "VehicleRules.h"
#include "ObjectState.h"
#include "CollisionModel.h"
#include "main.h"
#include "Collision.h"
#include "Treadable.h"
#include "Building.h"
#include "Dummy.h"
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
#define GetPointerToScriptVariable(ip, type) RunningScript_GetPointerToScriptVariable(self, ip, type)

// The C view of the running script's fields
#define SCR ((CRunningScriptData*)self)
#define ENTSTATUS(e, s) (ENT(e)->m_status = (s))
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

void
RunningScript_UpdateCompareFlag(CRunningScript *self, bool flag)
{
	// Delegate to the C implementation
	int condResult = SCR->m_bCondResult;
	ScriptBC_UpdateCompareFlag(flag, SCR->m_bNotFlag, &SCR->m_nAndOrState, &condResult);
	SCR->m_bCondResult = condResult != 0;
}

void
RunningScript_LocatePlayerCommand(CRunningScript *self, int32 command, uint32 *pIp)
{
	bool b3D, result, debug, decided = false;
	float X, Y, Z, dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_PLAYER_ANY_MEANS_3D:
	case COMMAND_LOCATE_PLAYER_ON_FOOT_3D:
	case COMMAND_LOCATE_PLAYER_IN_CAR_3D:
	case COMMAND_LOCATE_STOPPED_PLAYER_ANY_MEANS_3D:
	case COMMAND_LOCATE_STOPPED_PLAYER_ON_FOOT_3D:
	case COMMAND_LOCATE_STOPPED_PLAYER_IN_CAR_3D:
		b3D = true;
		break;
	default:
		b3D = false;
		break;
	}
	CollectParameters(pIp, b3D ? 8 : 6);
	CPlayerInfo* pPlayerInfo = &World_Players[ScriptParams[0]];
	switch (command) {
	case COMMAND_LOCATE_STOPPED_PLAYER_ANY_MEANS_2D:
	case COMMAND_LOCATE_STOPPED_PLAYER_ANY_MEANS_3D:
	case COMMAND_LOCATE_STOPPED_PLAYER_IN_CAR_2D:
	case COMMAND_LOCATE_STOPPED_PLAYER_IN_CAR_3D:
	case COMMAND_LOCATE_STOPPED_PLAYER_ON_FOOT_2D:
	case COMMAND_LOCATE_STOPPED_PLAYER_ON_FOOT_3D:
		if (!TheScripts_IsPlayerStopped(pPlayerInfo)) {
			result = false;
			decided = true;
		}
		break;
	default:
		break;
	}
	X = PARAMF(1);
	Y = PARAMF(2);
	if (b3D) {
		Z = PARAMF(3);
		dX = PARAMF(4);
		dY = PARAMF(5);
		dZ = PARAMF(6);
		debug = ScriptParams[7];
	} else {
		dX = PARAMF(3);
		dY = PARAMF(4);
		debug = ScriptParams[5];
	}
	if (!decided) {
		CVector pos = *PlayerInfo_GetPosP(pPlayerInfo);
		result = false;
		bool in_area;
		if (b3D) {
			// Delegate the test of the box to the C implementation
			in_area = ScriptArea_InCenteredBox3D(X, Y, Z, dX, dY, dZ, pos.x, pos.y, pos.z);
		} else {
			// Delegate the test of the box to the C implementation
			in_area = ScriptArea_InCenteredBox2D(X, Y, dX, dY, pos.x, pos.y);
		}
		if (in_area) {
			switch (command) {
			case COMMAND_LOCATE_PLAYER_ANY_MEANS_2D:
			case COMMAND_LOCATE_PLAYER_ANY_MEANS_3D:
			case COMMAND_LOCATE_STOPPED_PLAYER_ANY_MEANS_2D:
			case COMMAND_LOCATE_STOPPED_PLAYER_ANY_MEANS_3D:
				result = true;
				break;
			case COMMAND_LOCATE_PLAYER_ON_FOOT_2D:
			case COMMAND_LOCATE_PLAYER_ON_FOOT_3D:
			case COMMAND_LOCATE_STOPPED_PLAYER_ON_FOOT_2D:
			case COMMAND_LOCATE_STOPPED_PLAYER_ON_FOOT_3D:
				result = !PED(pPlayerInfo->m_pPed)->bInVehicle;
				break;
			case COMMAND_LOCATE_PLAYER_IN_CAR_2D:
			case COMMAND_LOCATE_PLAYER_IN_CAR_3D:
			case COMMAND_LOCATE_STOPPED_PLAYER_IN_CAR_2D:
			case COMMAND_LOCATE_STOPPED_PLAYER_IN_CAR_3D:
				result = PED(pPlayerInfo->m_pPed)->bInVehicle;
				break;
			default:
				script_assert(false);
				break;
			}
		}
	}
	UpdateCompareFlag(result);
	if (debug)
		TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, X - dX, Y - dY, X + dX, Y + dY, b3D ? Z : MAP_Z_LOW_LIMIT);
	if (TheScripts_DbgFlag) {
		if (b3D)
			TheScripts_DrawDebugCube(X - dX, Y - dY, Z - dZ, X + dX, Y + dY, Z + dZ);
		else
			TheScripts_DrawDebugSquare(X - dX, Y - dY, X + dX, Y + dY);
	}
}

void
RunningScript_LocatePlayerCharCommand(CRunningScript *self, int32 command, uint32 *pIp)
{
	bool b3D, result, debug;
	float X, Y, Z, dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_PLAYER_ANY_MEANS_CHAR_3D:
	case COMMAND_LOCATE_PLAYER_ON_FOOT_CHAR_3D:
	case COMMAND_LOCATE_PLAYER_IN_CAR_CHAR_3D:
		b3D = true;
		break;
	default:
		b3D = false;
		break;
	}
	CollectParameters(pIp, b3D ? 6 : 5);
	CPlayerInfo* pPlayerInfo = &World_Players[ScriptParams[0]];
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	CPed* pTarget = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[1]));
	//- rouz edit (ChatGPT)
	script_assert(pTarget);
	CVector pos = *PlayerInfo_GetPosP(pPlayerInfo);
	if (PED(pTarget)->bInVehicle) {
		X = EntityPos(PED(pTarget)->m_pMyVehicle).x;
		Y = EntityPos(PED(pTarget)->m_pMyVehicle).y;
		Z = EntityPos(PED(pTarget)->m_pMyVehicle).z;
	} else {
		X = EntityPos(pTarget).x;
		Y = EntityPos(pTarget).y;
		Z = EntityPos(pTarget).z;
	}
	dX = PARAMF(2);
	dY = PARAMF(3);
	if (b3D) {
		dZ = PARAMF(4);
		debug = ScriptParams[5];
	}
	else {
		debug = ScriptParams[4];
	}
	result = false;
	bool in_area;
	if (b3D) {
		// Delegate the test of the box to the C implementation
		in_area = ScriptArea_InCenteredBox3D(X, Y, Z, dX, dY, dZ, pos.x, pos.y, pos.z);
	}
	else {
		// Delegate the test of the box to the C implementation
		in_area = ScriptArea_InCenteredBox2D(X, Y, dX, dY, pos.x, pos.y);
	}
	if (in_area) {
		switch (command) {
		case COMMAND_LOCATE_PLAYER_ANY_MEANS_CHAR_2D:
		case COMMAND_LOCATE_PLAYER_ANY_MEANS_CHAR_3D:
			result = true;
			break;
		case COMMAND_LOCATE_PLAYER_ON_FOOT_CHAR_2D:
		case COMMAND_LOCATE_PLAYER_ON_FOOT_CHAR_3D:
			result = !PED(pPlayerInfo->m_pPed)->bInVehicle;
			break;
		case COMMAND_LOCATE_PLAYER_IN_CAR_CHAR_2D:
		case COMMAND_LOCATE_PLAYER_IN_CAR_CHAR_3D:
			result = PED(pPlayerInfo->m_pPed)->bInVehicle;
			break;
		default:
			script_assert(false);
			break;
		}
	}
	UpdateCompareFlag(result);
	if (debug)
#ifdef FIX_BUGS
		TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, X - dX, Y - dY, X + dX, Y + dY, b3D ? Z : MAP_Z_LOW_LIMIT);
#else
		TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, X - dX, Y - dY, X + dX, Y + dX, b3D ? Z : MAP_Z_LOW_LIMIT);
#endif
	if (TheScripts_DbgFlag) {
		if (b3D)
			TheScripts_DrawDebugCube(X - dX, Y - dY, Z - dZ, X + dX, Y + dY, Z + dZ);
		else
			TheScripts_DrawDebugSquare(X - dX, Y - dY, X + dX, Y + dY);
	}
}

void
RunningScript_LocatePlayerCarCommand(CRunningScript *self, int32 command, uint32 *pIp)
{
	bool b3D, result, debug;
	float X, Y, Z, dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_PLAYER_ANY_MEANS_CAR_3D:
	case COMMAND_LOCATE_PLAYER_ON_FOOT_CAR_3D:
	case COMMAND_LOCATE_PLAYER_IN_CAR_CAR_3D:
		b3D = true;
		break;
	default:
		b3D = false;
		break;
	}
	CollectParameters(pIp, b3D ? 6 : 5);
	CPlayerInfo* pPlayerInfo = &World_Players[ScriptParams[0]];
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	CVehicle* pTarget = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[1]));
	//- rouz edit (ChatGPT)
	script_assert(pTarget);
	CVector pos = *PlayerInfo_GetPosP(pPlayerInfo);
	X = EntityPos(pTarget).x;
	Y = EntityPos(pTarget).y;
	Z = EntityPos(pTarget).z;
	dX = PARAMF(2);
	dY = PARAMF(3);
	if (b3D) {
		dZ = PARAMF(4);
		debug = ScriptParams[5];
	}
	else {
		debug = ScriptParams[4];
	}
	result = false;
	bool in_area;
	if (b3D) {
		// Delegate the test of the box to the C implementation
		in_area = ScriptArea_InCenteredBox3D(X, Y, Z, dX, dY, dZ, pos.x, pos.y, pos.z);
	}
	else {
		// Delegate the test of the box to the C implementation
		in_area = ScriptArea_InCenteredBox2D(X, Y, dX, dY, pos.x, pos.y);
	}
	if (in_area) {
		switch (command) {
		case COMMAND_LOCATE_PLAYER_ANY_MEANS_CAR_2D:
		case COMMAND_LOCATE_PLAYER_ANY_MEANS_CAR_3D:
			result = true;
			break;
		case COMMAND_LOCATE_PLAYER_ON_FOOT_CAR_2D:
		case COMMAND_LOCATE_PLAYER_ON_FOOT_CAR_3D:
			result = !PED(pPlayerInfo->m_pPed)->bInVehicle;
			break;
		case COMMAND_LOCATE_PLAYER_IN_CAR_CAR_2D:
		case COMMAND_LOCATE_PLAYER_IN_CAR_CAR_3D:
			result = PED(pPlayerInfo->m_pPed)->bInVehicle;
			break;
		default:
			script_assert(false);
			break;
		}
	}
	UpdateCompareFlag(result);
	if (debug)
		TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, X - dX, Y - dY, X + dX, Y + dY, b3D ? Z : MAP_Z_LOW_LIMIT);
	if (TheScripts_DbgFlag) {
		if (b3D)
			TheScripts_DrawDebugCube(X - dX, Y - dY, Z - dZ, X + dX, Y + dY, Z + dZ);
		else
			TheScripts_DrawDebugSquare(X - dX, Y - dY, X + dX, Y + dY);
	}
}

void
RunningScript_LocateCharCommand(CRunningScript *self, int32 command, uint32 *pIp)
{
	bool b3D, result, debug, decided = false;
	float X, Y, Z, dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_CHAR_ANY_MEANS_3D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_3D:
	case COMMAND_LOCATE_CHAR_IN_CAR_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_3D:
		b3D = true;
		break;
	default:
		b3D = false;
		break;
	}
	CollectParameters(pIp, b3D ? 8 : 6);
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
	//- rouz edit (ChatGPT)
	script_assert(pPed);
	CVector pos = (PED(pPed)->bInVehicle && PED(pPed)->m_pMyVehicle) ? EntityPos(PED(pPed)->m_pMyVehicle) : EntityPos(pPed);
	switch (command) {
	case COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_2D:
	case COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_2D:
	case COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_2D:
	case COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_3D:
		if (!TheScripts_IsPedStopped(pPed)) {
			result = false;
			decided = true;
		}
		break;
	default:
		break;
	}
	X = PARAMF(1);
	Y = PARAMF(2);
	if (b3D) {
		Z = PARAMF(3);
		dX = PARAMF(4);
		dY = PARAMF(5);
		dZ = PARAMF(6);
		debug = ScriptParams[7];
	}
	else {
		dX = PARAMF(3);
		dY = PARAMF(4);
		debug = ScriptParams[5];
	}
	if (!decided) {
		result = false;
		bool in_area;
		if (b3D) {
			// Delegate the test of the box to the C implementation
			in_area = ScriptArea_InCenteredBox3D(X, Y, Z, dX, dY, dZ, pos.x, pos.y, pos.z);
		}
		else {
			// Delegate the test of the box to the C implementation
			in_area = ScriptArea_InCenteredBox2D(X, Y, dX, dY, pos.x, pos.y);
		}
		if (in_area) {
			switch (command) {
			case COMMAND_LOCATE_CHAR_ANY_MEANS_2D:
			case COMMAND_LOCATE_CHAR_ANY_MEANS_3D:
			case COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_2D:
			case COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_3D:
				result = true;
				break;
			case COMMAND_LOCATE_CHAR_ON_FOOT_2D:
			case COMMAND_LOCATE_CHAR_ON_FOOT_3D:
			case COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_2D:
			case COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_3D:
				result = !PED(pPed)->bInVehicle;
				break;
			case COMMAND_LOCATE_CHAR_IN_CAR_2D:
			case COMMAND_LOCATE_CHAR_IN_CAR_3D:
			case COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_2D:
			case COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_3D:
				result = PED(pPed)->bInVehicle;
				break;
			default:
				script_assert(false);
				break;
			}
		}
	}
	UpdateCompareFlag(result);
	if (debug)
		TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, X - dX, Y - dY, X + dX, Y + dY, b3D ? Z : MAP_Z_LOW_LIMIT);
	if (TheScripts_DbgFlag) {
		if (b3D)
			TheScripts_DrawDebugCube(X - dX, Y - dY, Z - dZ, X + dX, Y + dY, Z + dZ);
		else
			TheScripts_DrawDebugSquare(X - dX, Y - dY, X + dX, Y + dY);
	}
}

void
RunningScript_LocateCharCharCommand(CRunningScript *self, int32 command, uint32 *pIp)
{
	bool b3D, result, debug;
	float X, Y, Z, dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_CHAR_ANY_MEANS_CHAR_3D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_CHAR_3D:
	case COMMAND_LOCATE_CHAR_IN_CAR_CHAR_3D:
		b3D = true;
		break;
	default:
		b3D = false;
		break;
	}
	CollectParameters(pIp, b3D ? 6 : 5);
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
	//- rouz edit (ChatGPT)
	script_assert(pPed);
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	CPed* pTarget = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[1]));
	//- rouz edit (ChatGPT)
	script_assert(pTarget);
	CVector pos = PED(pPed)->bInVehicle ? EntityPos(PED(pPed)->m_pMyVehicle) : EntityPos(pPed);
	if (PED(pTarget)->bInVehicle) {
		X = EntityPos(PED(pTarget)->m_pMyVehicle).x;
		Y = EntityPos(PED(pTarget)->m_pMyVehicle).y;
		Z = EntityPos(PED(pTarget)->m_pMyVehicle).z;
	}
	else {
		X = EntityPos(pTarget).x;
		Y = EntityPos(pTarget).y;
		Z = EntityPos(pTarget).z;
	}
	dX = PARAMF(2);
	dY = PARAMF(3);
	if (b3D) {
		dZ = PARAMF(4);
		debug = ScriptParams[5];
	}
	else {
		debug = ScriptParams[4];
	}
	result = false;
	bool in_area;
	if (b3D) {
		// Delegate the test of the box to the C implementation
		in_area = ScriptArea_InCenteredBox3D(X, Y, Z, dX, dY, dZ, pos.x, pos.y, pos.z);
	}
	else {
		// Delegate the test of the box to the C implementation
		in_area = ScriptArea_InCenteredBox2D(X, Y, dX, dY, pos.x, pos.y);
	}
	if (in_area) {
		switch (command) {
		case COMMAND_LOCATE_CHAR_ANY_MEANS_CHAR_2D:
		case COMMAND_LOCATE_CHAR_ANY_MEANS_CHAR_3D:
			result = true;
			break;
		case COMMAND_LOCATE_CHAR_ON_FOOT_CHAR_2D:
		case COMMAND_LOCATE_CHAR_ON_FOOT_CHAR_3D:
			result = !PED(pPed)->bInVehicle;
			break;
		case COMMAND_LOCATE_CHAR_IN_CAR_CHAR_2D:
		case COMMAND_LOCATE_CHAR_IN_CAR_CHAR_3D:
			result = PED(pPed)->bInVehicle;
			break;
		default:
			script_assert(false);
			break;
		}
	}
	UpdateCompareFlag(result);
	if (debug)
#ifdef FIX_BUGS
		TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, X - dX, Y - dY, X + dX, Y + dY, b3D ? Z : MAP_Z_LOW_LIMIT);
#else
		TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, X - dX, Y - dY, X + dX, Y + dX, b3D ? Z : MAP_Z_LOW_LIMIT);
#endif
	if (TheScripts_DbgFlag) {
		if (b3D)
			TheScripts_DrawDebugCube(X - dX, Y - dY, Z - dZ, X + dX, Y + dY, Z + dZ);
		else
			TheScripts_DrawDebugSquare(X - dX, Y - dY, X + dX, Y + dY);
	}
}

void
RunningScript_LocateCharCarCommand(CRunningScript *self, int32 command, uint32 *pIp)
{
	bool b3D, result, debug;
	float X, Y, Z, dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_CHAR_ANY_MEANS_CAR_3D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_CAR_3D:
	case COMMAND_LOCATE_CHAR_IN_CAR_CAR_3D:
		b3D = true;
		break;
	default:
		b3D = false;
		break;
	}
	CollectParameters(pIp, b3D ? 6 : 5);
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
	//- rouz edit (ChatGPT)
	script_assert(pPed);
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	CVehicle* pTarget = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[1]));
	//- rouz edit (ChatGPT)
	script_assert(pTarget);
	CVector pos = PED(pPed)->bInVehicle ? EntityPos(PED(pPed)->m_pMyVehicle) : EntityPos(pPed);
	X = EntityPos(pTarget).x;
	Y = EntityPos(pTarget).y;
	Z = EntityPos(pTarget).z;
	dX = PARAMF(2);
	dY = PARAMF(3);
	if (b3D) {
		dZ = PARAMF(4);
		debug = ScriptParams[5];
	}
	else {
		debug = ScriptParams[4];
	}
	result = false;
	bool in_area;
	if (b3D) {
		// Delegate the test of the box to the C implementation
		in_area = ScriptArea_InCenteredBox3D(X, Y, Z, dX, dY, dZ, pos.x, pos.y, pos.z);
	}
	else {
		// Delegate the test of the box to the C implementation
		in_area = ScriptArea_InCenteredBox2D(X, Y, dX, dY, pos.x, pos.y);
	}
	if (in_area) {
		switch (command) {
		case COMMAND_LOCATE_CHAR_ANY_MEANS_CAR_2D:
		case COMMAND_LOCATE_CHAR_ANY_MEANS_CAR_3D:
			result = true;
			break;
		case COMMAND_LOCATE_CHAR_ON_FOOT_CAR_2D:
		case COMMAND_LOCATE_CHAR_ON_FOOT_CAR_3D:
			result = !PED(pPed)->bInVehicle;
			break;
		case COMMAND_LOCATE_CHAR_IN_CAR_CAR_2D:
		case COMMAND_LOCATE_CHAR_IN_CAR_CAR_3D:
			result = PED(pPed)->bInVehicle;
			break;
		default:
			script_assert(false);
			break;
		}
	}
	UpdateCompareFlag(result);
	if (debug)
		TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, X - dX, Y - dY, X + dX, Y + dY, b3D ? Z : MAP_Z_LOW_LIMIT);
	if (TheScripts_DbgFlag) {
		if (b3D)
			TheScripts_DrawDebugCube(X - dX, Y - dY, Z - dZ, X + dX, Y + dY, Z + dZ);
		else
			TheScripts_DrawDebugSquare(X - dX, Y - dY, X + dX, Y + dY);
	}
}

void
RunningScript_LocateCharObjectCommand(CRunningScript *self, int32 command, uint32 *pIp)
{
	bool b3D, result, debug;
	float X, Y, Z, dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_CHAR_ANY_MEANS_OBJECT_3D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_OBJECT_3D:
	case COMMAND_LOCATE_CHAR_IN_CAR_OBJECT_3D:
		b3D = true;
		break;
	default:
		b3D = false;
		break;
	}
	CollectParameters(pIp, b3D ? 6 : 5);
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
	//- rouz edit (ChatGPT)
	script_assert(pPed);
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	CObject* pTarget = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[1]));
	//- rouz edit (ChatGPT)
	script_assert(pTarget);
	CVector pos = PED(pPed)->bInVehicle ? EntityPos(PED(pPed)->m_pMyVehicle) : EntityPos(pPed);
	X = EntityPos(pTarget).x;
	Y = EntityPos(pTarget).y;
	Z = EntityPos(pTarget).z;
	dX = PARAMF(2);
	dY = PARAMF(3);
	if (b3D) {
		dZ = PARAMF(4);
		debug = ScriptParams[5];
	}
	else {
		debug = ScriptParams[4];
	}
	result = false;
	bool in_area;
	if (b3D) {
		// Delegate the test of the box to the C implementation
		in_area = ScriptArea_InCenteredBox3D(X, Y, Z, dX, dY, dZ, pos.x, pos.y, pos.z);
	}
	else {
		// Delegate the test of the box to the C implementation
		in_area = ScriptArea_InCenteredBox2D(X, Y, dX, dY, pos.x, pos.y);
	}
	if (in_area) {
		switch (command) {
		case COMMAND_LOCATE_CHAR_ANY_MEANS_OBJECT_2D:
		case COMMAND_LOCATE_CHAR_ANY_MEANS_OBJECT_3D:
			result = true;
			break;
		case COMMAND_LOCATE_CHAR_ON_FOOT_OBJECT_2D:
		case COMMAND_LOCATE_CHAR_ON_FOOT_OBJECT_3D:
			result = !PED(pPed)->bInVehicle;
			break;
		case COMMAND_LOCATE_CHAR_IN_CAR_OBJECT_2D:
		case COMMAND_LOCATE_CHAR_IN_CAR_OBJECT_3D:
			result = PED(pPed)->bInVehicle;
			break;
		default:
			script_assert(false);
			break;
		}
	}
	UpdateCompareFlag(result);
	if (debug)
		TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, X - dX, Y - dY, X + dX, Y + dY, b3D ? Z : MAP_Z_LOW_LIMIT);
	if (TheScripts_DbgFlag) {
		if (b3D)
			TheScripts_DrawDebugCube(X - dX, Y - dY, Z - dZ, X + dX, Y + dY, Z + dZ);
		else
			TheScripts_DrawDebugSquare(X - dX, Y - dY, X + dX, Y + dY);
	}
}

void
RunningScript_LocateCarCommand(CRunningScript *self, int32 command, uint32 *pIp)
{
	bool b3D, result, debug, decided = false;
	float X, Y, Z, dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_CAR_3D:
	case COMMAND_LOCATE_STOPPED_CAR_3D:
		b3D = true;
		break;
	default:
		b3D = false;
		break;
	}
	CollectParameters(pIp, b3D ? 8 : 6);
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
	//- rouz edit (ChatGPT)
	script_assert(pVehicle);
	CVector pos = EntityPos(pVehicle);
	switch (command) {
	case COMMAND_LOCATE_STOPPED_CAR_2D:
	case COMMAND_LOCATE_STOPPED_CAR_3D:
		if (!TheScripts_IsVehicleStopped(pVehicle)) {
			result = false;
			decided = true;
		}
		break;
	default:
		break;
	}
	X = PARAMF(1);
	Y = PARAMF(2);
	if (b3D) {
		Z = PARAMF(3);
		dX = PARAMF(4);
		dY = PARAMF(5);
		dZ = PARAMF(6);
		debug = ScriptParams[7];
	}
	else {
		dX = PARAMF(3);
		dY = PARAMF(4);
		debug = ScriptParams[5];
	}
	if (!decided) {
		result = false;
		bool in_area;
		if (b3D) {
			// Delegate the test of the box to the C implementation
			in_area = ScriptArea_InCenteredBox3D(X, Y, Z, dX, dY, dZ, pos.x, pos.y, pos.z);
		}
		else {
			// Delegate the test of the box to the C implementation
			in_area = ScriptArea_InCenteredBox2D(X, Y, dX, dY, pos.x, pos.y);
		}
		result = in_area;
	}
	UpdateCompareFlag(result);
	if (debug)
		TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, X - dX, Y - dY, X + dX, Y + dY, b3D ? Z : MAP_Z_LOW_LIMIT);
	if (TheScripts_DbgFlag) {
		if (b3D)
			TheScripts_DrawDebugCube(X - dX, Y - dY, Z - dZ, X + dX, Y + dY, Z + dZ);
		else
			TheScripts_DrawDebugSquare(X - dX, Y - dY, X + dX, Y + dY);
	}
}

void
RunningScript_LocateObjectCommand(CRunningScript *self, int32 command, uint32 *pIp)
{
	bool b3D, result, debug;
	float X, Y, Z, dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_OBJECT_3D:
		b3D = true;
		break;
	default:
		b3D = false;
		break;
	}
	CollectParameters(pIp, b3D ? 8 : 6);
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
	//- rouz edit (ChatGPT)
	script_assert(pObject);
	CVector pos = EntityPos(pObject);
	X = PARAMF(1);
	Y = PARAMF(2);
	if (b3D) {
		Z = PARAMF(3);
		dX = PARAMF(4);
		dY = PARAMF(5);
		dZ = PARAMF(6);
		debug = ScriptParams[7];
	}
	else {
		dX = PARAMF(3);
		dY = PARAMF(4);
		debug = ScriptParams[5];
	}
	result = false;
	bool in_area;
	if (b3D) {
		// Delegate the test of the box to the C implementation
		in_area = ScriptArea_InCenteredBox3D(X, Y, Z, dX, dY, dZ, pos.x, pos.y, pos.z);
	}
	else {
		// Delegate the test of the box to the C implementation
		in_area = ScriptArea_InCenteredBox2D(X, Y, dX, dY, pos.x, pos.y);
	}
	result = in_area;
	UpdateCompareFlag(result);
	if (debug)
		TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, X - dX, Y - dY, X + dX, Y + dY, b3D ? Z : MAP_Z_LOW_LIMIT);
	if (TheScripts_DbgFlag) {
		if (b3D)
			TheScripts_DrawDebugCube(X - dX, Y - dY, Z - dZ, X + dX, Y + dY, Z + dZ);
		else
			TheScripts_DrawDebugSquare(X - dX, Y - dY, X + dX, Y + dY);
	}
}

void
RunningScript_LocateSniperBulletCommand(CRunningScript *self, int32 command, uint32 *pIp)
{
	bool b3D, result, debug;
	float X, Y, Z, dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_SNIPER_BULLET_3D:
		b3D = true;
		break;
	default:
		b3D = false;
		break;
	}
	CollectParameters(pIp, b3D ? 7 : 5);
	X = PARAMF(0);
	Y = PARAMF(1);
	if (b3D) {
		Z = PARAMF(2);
		dX = PARAMF(3);
		dY = PARAMF(4);
		dZ = PARAMF(5);
		debug = ScriptParams[6];
	}
	else {
		dX = PARAMF(2);
		dY = PARAMF(3);
		debug = ScriptParams[4];
	}
	// Call the standalone bullet operation
	result = BulletInfo_TestForSniperBullet(X - dX, X + dX, Y - dY, Y + dY, b3D ? Z - dZ : -1000.0f, b3D ? Z + dZ : 1000.0f);
	UpdateCompareFlag(result);
	if (debug)
		TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, X - dX, Y - dY, X + dX, Y + dY, b3D ? Z : MAP_Z_LOW_LIMIT);
	if (TheScripts_DbgFlag) {
		if (b3D)
			TheScripts_DrawDebugCube(X - dX, Y - dY, Z - dZ, X + dX, Y + dY, Z + dZ);
		else
			TheScripts_DrawDebugSquare(X - dX, Y - dY, X + dX, Y + dY);
	}
}

void
RunningScript_PlayerInAreaCheckCommand(CRunningScript *self, int32 command, uint32 *pIp)
{
	bool b3D, result, debug, decided = false;
	float infX, infY, infZ, supX, supY, supZ;
	switch (command) {
	case COMMAND_IS_PLAYER_IN_AREA_3D:
	case COMMAND_IS_PLAYER_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_IN_AREA_IN_CAR_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_IN_CAR_3D:
		b3D = true;
		break;
	default:
		b3D = false;
		break;
	}
	CollectParameters(pIp, b3D ? 8 : 6);
	CPlayerInfo* pPlayerInfo = &World_Players[ScriptParams[0]];
	switch (command) {
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_IN_CAR_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_IN_CAR_2D:
		if (!TheScripts_IsPlayerStopped(pPlayerInfo)) {
			result = false;
			decided = true;
		}
		break;
	default:
		break;
	}
	infX = PARAMF(1);
	infY = PARAMF(2);
	if (b3D) {
		infZ = PARAMF(3);
		supX = PARAMF(4);
		supY = PARAMF(5);
		supZ = PARAMF(6);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infZ, &supZ);
		debug = ScriptParams[7];
	}
	else {
		supX = PARAMF(3);
		supY = PARAMF(4);
		debug = ScriptParams[5];
	}
	// Delegate the sorting of the corners to the C implementation
	ScriptArea_SortPair(&infX, &supX);
	// Delegate the sorting of the corners to the C implementation
	ScriptArea_SortPair(&infY, &supY);
	if (!decided) {
		CVector pos = *PlayerInfo_GetPosP(pPlayerInfo);
		result = false;
		bool in_area;
		if (b3D) {
			// Delegate the test of the box to the C implementation
			in_area = ScriptArea_InMinMaxBox3D(infX, infY, infZ, supX, supY, supZ, pos.x, pos.y, pos.z);
		}
		else {
			// Delegate the test of the box to the C implementation
			in_area = ScriptArea_InMinMaxBox2D(infX, infY, supX, supY, pos.x, pos.y);
		}
		if (in_area) {
			switch (command) {
			case COMMAND_IS_PLAYER_IN_AREA_2D:
			case COMMAND_IS_PLAYER_IN_AREA_3D:
			case COMMAND_IS_PLAYER_STOPPED_IN_AREA_2D:
			case COMMAND_IS_PLAYER_STOPPED_IN_AREA_3D:
				result = true;
				break;
			case COMMAND_IS_PLAYER_IN_AREA_ON_FOOT_2D:
			case COMMAND_IS_PLAYER_IN_AREA_ON_FOOT_3D:
			case COMMAND_IS_PLAYER_STOPPED_IN_AREA_ON_FOOT_2D:
			case COMMAND_IS_PLAYER_STOPPED_IN_AREA_ON_FOOT_3D:
				result = !PED(pPlayerInfo->m_pPed)->bInVehicle;
				break;
			case COMMAND_IS_PLAYER_IN_AREA_IN_CAR_2D:
			case COMMAND_IS_PLAYER_IN_AREA_IN_CAR_3D:
			case COMMAND_IS_PLAYER_STOPPED_IN_AREA_IN_CAR_2D:
			case COMMAND_IS_PLAYER_STOPPED_IN_AREA_IN_CAR_3D:
				result = PED(pPlayerInfo->m_pPed)->bInVehicle;
				break;
			default:
				script_assert(false);
				break;
			}
		}
	}
	UpdateCompareFlag(result);
	if (debug)
		TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, infX, infY, supX, supY, b3D ? (infZ + supZ) / 2 : MAP_Z_LOW_LIMIT);
	if (TheScripts_DbgFlag) {
		if (b3D)
			TheScripts_DrawDebugCube(infX, infY, infZ, supX, supY, supZ);
		else
			TheScripts_DrawDebugSquare(infX, infY, supX, supY);
	}
}

void
RunningScript_PlayerInAngledAreaCheckCommand(CRunningScript *self, int32 command, uint32 *pIp)
{
	bool b3D, result, debug, decided = false;
	float infX, infY, infZ, supX, supY, supZ, side2length;
	switch (command) {
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_3D:
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_IN_CAR_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_IN_CAR_3D:
		b3D = true;
		break;
	default:
		b3D = false;
		break;
	}
	CollectParameters(pIp, b3D ? 9 : 7);
	CPlayerInfo* pPlayerInfo = &World_Players[ScriptParams[0]];
	switch (command) {
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_IN_CAR_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_ON_FOOT_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_IN_CAR_2D:
		if (!TheScripts_IsPlayerStopped(pPlayerInfo)) {
			result = false;
			decided = true;
		}
		break;
	default:
		break;
	}
	infX = PARAMF(1);
	infY = PARAMF(2);
	if (b3D) {
		infZ = PARAMF(3);
		supX = PARAMF(4);
		supY = PARAMF(5);
		supZ = PARAMF(6);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infZ, &supZ);
		side2length = PARAMF(7);
		debug = ScriptParams[8];
	}
	else {
		supX = PARAMF(3);
		supY = PARAMF(4);
		side2length = PARAMF(5);
		debug = ScriptParams[6];
	}
	// Delegate the geometry of the angled area to the C implementation
	ScriptAngledArea angled;
	ScriptArea_AngledGeometry(infX, infY, supX, supY, side2length, &angled);
	float rotatedSupX = angled.rotatedSupX, rotatedSupY = angled.rotatedSupY, rotatedInfX = angled.rotatedInfX, rotatedInfY = angled.rotatedInfY;
	if (!decided) {
		CVector pos = *PlayerInfo_GetPosP(pPlayerInfo);
		result = false;
		// Delegate the test of the point to the C implementation
		bool in_area = ScriptArea_InAngledArea(&angled, pos.x, pos.y, pos.z, infZ, supZ, b3D);

		if (in_area) {
			switch (command) {
			case COMMAND_IS_PLAYER_IN_ANGLED_AREA_2D:
			case COMMAND_IS_PLAYER_IN_ANGLED_AREA_3D:
			case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_2D:
			case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_3D:
				result = true;
				break;
			case COMMAND_IS_PLAYER_IN_ANGLED_AREA_ON_FOOT_2D:
			case COMMAND_IS_PLAYER_IN_ANGLED_AREA_ON_FOOT_3D:
			case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_ON_FOOT_2D:
			case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_ON_FOOT_3D:
				result = !PED(pPlayerInfo->m_pPed)->bInVehicle;
				break;
			case COMMAND_IS_PLAYER_IN_ANGLED_AREA_IN_CAR_2D:
			case COMMAND_IS_PLAYER_IN_ANGLED_AREA_IN_CAR_3D:
			case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_IN_CAR_2D:
			case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_IN_CAR_3D:
				result = PED(pPlayerInfo->m_pPed)->bInVehicle;
				break;
			default:
				script_assert(false);
				break;
			}
		}
	}
	UpdateCompareFlag(result);
	if (debug)
		TheScripts_HighlightImportantAngledArea((uintptr)self + SCR->m_nIp, infX, infY, supX, supY,
			rotatedSupX, rotatedSupY, rotatedInfX, rotatedInfY, b3D ? (infZ + supZ) / 2 : MAP_Z_LOW_LIMIT);
	if (TheScripts_DbgFlag) {
		if (b3D)
			TheScripts_DrawDebugAngledCube(infX, infY, infZ, supX, supY, supZ,
				rotatedSupX, rotatedSupY, rotatedInfX, rotatedInfY);
		else
			TheScripts_DrawDebugAngledSquare(infX, infY, supX, supY,
				rotatedSupX, rotatedSupY, rotatedInfX, rotatedInfY);
	}
}

void
RunningScript_CharInAreaCheckCommand(CRunningScript *self, int32 command, uint32 *pIp)
{
	bool b3D, result, debug, decided = false;
	float infX, infY, infZ, supX, supY, supZ;
	switch (command) {
	case COMMAND_IS_CHAR_IN_AREA_3D:
	case COMMAND_IS_CHAR_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_CHAR_IN_AREA_IN_CAR_3D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_3D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_IN_CAR_3D:
		b3D = true;
		break;
	default:
		b3D = false;
		break;
	}
	CollectParameters(pIp, b3D ? 8 : 6);
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
	//- rouz edit (ChatGPT)
	script_assert(pPed);
	CVector pos = (PED(pPed)->bInVehicle && PED(pPed)->m_pMyVehicle) ? EntityPos(PED(pPed)->m_pMyVehicle) : EntityPos(pPed);
	switch (command) {
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_3D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_IN_CAR_3D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_2D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_IN_CAR_2D:
		if (!TheScripts_IsPedStopped(pPed)) {
			result = false;
			decided = true;
		}
		break;
	default:
		break;
	}
	infX = PARAMF(1);
	infY = PARAMF(2);
	if (b3D) {
		infZ = PARAMF(3);
		supX = PARAMF(4);
		supY = PARAMF(5);
		supZ = PARAMF(6);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infZ, &supZ);
		debug = ScriptParams[7];
	}
	else {
		supX = PARAMF(3);
		supY = PARAMF(4);
		debug = ScriptParams[5];
	}
	// Delegate the sorting of the corners to the C implementation
	ScriptArea_SortPair(&infX, &supX);
	// Delegate the sorting of the corners to the C implementation
	ScriptArea_SortPair(&infY, &supY);
	if (!decided) {
		result = false;
		bool in_area;
		if (b3D) {
			// Delegate the test of the box to the C implementation
			in_area = ScriptArea_InMinMaxBox3D(infX, infY, infZ, supX, supY, supZ, pos.x, pos.y, pos.z);
		}
		else {
			// Delegate the test of the box to the C implementation
			in_area = ScriptArea_InMinMaxBox2D(infX, infY, supX, supY, pos.x, pos.y);
		}
		if (in_area) {
			switch (command) {
			case COMMAND_IS_CHAR_IN_AREA_2D:
			case COMMAND_IS_CHAR_IN_AREA_3D:
			case COMMAND_IS_CHAR_STOPPED_IN_AREA_2D:
			case COMMAND_IS_CHAR_STOPPED_IN_AREA_3D:
				result = true;
				break;
			case COMMAND_IS_CHAR_IN_AREA_ON_FOOT_2D:
			case COMMAND_IS_CHAR_IN_AREA_ON_FOOT_3D:
			case COMMAND_IS_CHAR_STOPPED_IN_AREA_ON_FOOT_2D:
			case COMMAND_IS_CHAR_STOPPED_IN_AREA_ON_FOOT_3D:
				result = !PED(pPed)->bInVehicle;
				break;
			case COMMAND_IS_CHAR_IN_AREA_IN_CAR_2D:
			case COMMAND_IS_CHAR_IN_AREA_IN_CAR_3D:
			case COMMAND_IS_CHAR_STOPPED_IN_AREA_IN_CAR_2D:
			case COMMAND_IS_CHAR_STOPPED_IN_AREA_IN_CAR_3D:
				result = PED(pPed)->bInVehicle;
				break;
			default:
				script_assert(false);
				break;
			}
		}
	}
	UpdateCompareFlag(result);
	if (debug)
		TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, infX, infY, supX, supY, b3D ? (infZ + supZ) / 2 : MAP_Z_LOW_LIMIT);
	if (TheScripts_DbgFlag) {
		if (b3D)
			TheScripts_DrawDebugCube(infX, infY, infZ, supX, supY, supZ);
		else
			TheScripts_DrawDebugSquare(infX, infY, supX, supY);
	}
}

void
RunningScript_CarInAreaCheckCommand(CRunningScript *self, int32 command, uint32 *pIp)
{
	bool b3D, result, debug, decided = false;
	float infX, infY, infZ, supX, supY, supZ;
	switch (command) {
	case COMMAND_IS_CAR_IN_AREA_3D:
	case COMMAND_IS_CAR_STOPPED_IN_AREA_3D:
		b3D = true;
		break;
	default:
		b3D = false;
		break;
	}
	CollectParameters(pIp, b3D ? 8 : 6);
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
	//- rouz edit (ChatGPT)
	script_assert(pVehicle);
	CVector pos = EntityPos(pVehicle);
	switch (command) {
	case COMMAND_IS_CAR_STOPPED_IN_AREA_3D:
	case COMMAND_IS_CAR_STOPPED_IN_AREA_2D:
		if (!TheScripts_IsVehicleStopped(pVehicle)) {
			result = false;
			decided = true;
		}
		break;
	default:
		break;
	}
	infX = PARAMF(1);
	infY = PARAMF(2);
	if (b3D) {
		infZ = PARAMF(3);
		supX = PARAMF(4);
		supY = PARAMF(5);
		supZ = PARAMF(6);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infZ, &supZ);
		debug = ScriptParams[7];
	}
	else {
		supX = PARAMF(3);
		supY = PARAMF(4);
		debug = ScriptParams[5];
	}
	// Delegate the sorting of the corners to the C implementation
	ScriptArea_SortPair(&infX, &supX);
	// Delegate the sorting of the corners to the C implementation
	ScriptArea_SortPair(&infY, &supY);
	if (!decided) {
		result = false;
		bool in_area;
		if (b3D) {
			// Delegate the test of the box to the C implementation
			in_area = ScriptArea_InMinMaxBox3D(infX, infY, infZ, supX, supY, supZ, pos.x, pos.y, pos.z);
		}
		else {
			// Delegate the test of the box to the C implementation
			in_area = ScriptArea_InMinMaxBox2D(infX, infY, supX, supY, pos.x, pos.y);
		}
		if (in_area) {
			switch (command) {
			case COMMAND_IS_CAR_IN_AREA_2D:
			case COMMAND_IS_CAR_IN_AREA_3D:
			case COMMAND_IS_CAR_STOPPED_IN_AREA_2D:
			case COMMAND_IS_CAR_STOPPED_IN_AREA_3D:
				result = true;
				break;
			default:
				script_assert(false);
				break;
			}
		}
	}
	UpdateCompareFlag(result);
	if (debug)
		TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, infX, infY, supX, supY, b3D ? (infZ + supZ) / 2 : MAP_Z_LOW_LIMIT);
	if (TheScripts_DbgFlag) {
		if (b3D)
			TheScripts_DrawDebugCube(infX, infY, infZ, supX, supY, supZ);
		else
			TheScripts_DrawDebugSquare(infX, infY, supX, supY);
	}
}

void
RunningScript_ObjectInAreaCheckCommand(CRunningScript *self, int32 command, uint32 *pIp)
{
	bool b3D, result, debug;
	float infX, infY, infZ, supX, supY, supZ;
	switch (command) {
	case COMMAND_IS_OBJECT_IN_AREA_3D:
		b3D = true;
		break;
	default:
		b3D = false;
		break;
	}
	CollectParameters(pIp, b3D ? 8 : 6);
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
	//- rouz edit (ChatGPT)
	script_assert(pObject);
	CVector pos = EntityPos(pObject);
	infX = PARAMF(1);
	infY = PARAMF(2);
	if (b3D) {
		infZ = PARAMF(3);
		supX = PARAMF(4);
		supY = PARAMF(5);
		supZ = PARAMF(6);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infZ, &supZ);
		debug = ScriptParams[7];
	}
	else {
		supX = PARAMF(3);
		supY = PARAMF(4);
		debug = ScriptParams[5];
	}
	// Delegate the sorting of the corners to the C implementation
	ScriptArea_SortPair(&infX, &supX);
	// Delegate the sorting of the corners to the C implementation
	ScriptArea_SortPair(&infY, &supY);
	result = false;
	bool in_area;
	if (b3D) {
		// Delegate the test of the box to the C implementation
		in_area = ScriptArea_InMinMaxBox3D(infX, infY, infZ, supX, supY, supZ, pos.x, pos.y, pos.z);
	}
	else {
		// Delegate the test of the box to the C implementation
		in_area = ScriptArea_InMinMaxBox2D(infX, infY, supX, supY, pos.x, pos.y);
	}
	if (in_area) {
		switch (command) {
		case COMMAND_IS_OBJECT_IN_AREA_2D:
		case COMMAND_IS_OBJECT_IN_AREA_3D:
			result = true;
			break;
		default:
			script_assert(false);
			break;
		}
	}
	UpdateCompareFlag(result);
	if (debug)
		TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, infX, infY, supX, supY, b3D ? (infZ + supZ) / 2 : MAP_Z_LOW_LIMIT);
	if (TheScripts_DbgFlag) {
		if (b3D)
			TheScripts_DrawDebugCube(infX, infY, infZ, supX, supY, supZ);
		else
			TheScripts_DrawDebugSquare(infX, infY, supX, supY);
	}
}

void
RunningScript_DoDeatharrestCheck(CRunningScript *self)
{
	if (!SCR->m_bDeatharrestEnabled)
		return;
	if (!TheScripts_IsPlayerOnAMission())
		return;
	CPlayerInfo* pPlayer = &World_Players[World_PlayerInFocus];
	if (!PlayerInfo_IsRestartingAfterDeath(pPlayer) && !PlayerInfo_IsRestartingAfterArrest(pPlayer))
		return;
#ifdef MISSION_REPLAY
	if (AllowMissionReplay != MISSION_RETRY_STAGE_WAIT_FOR_TIMER_AFTER_RESTART && AllowMissionReplay != MISSION_RETRY_STAGE_NORMAL)
		return;
	if (AllowMissionReplay == MISSION_RETRY_STAGE_WAIT_FOR_TIMER_AFTER_RESTART)
		AllowMissionReplay = MISSION_RETRY_STAGE_NORMAL;
	if (RunningScript_CanAllowMissionReplay(self))
		AllowMissionReplay = MISSION_RETRY_STAGE_WAIT_FOR_SCRIPT_TO_TERMINATE;
#endif
	script_assert(SCR->m_nStackPointer > 0);
	while (SCR->m_nStackPointer > 1)
		--SCR->m_nStackPointer;
	SCR->m_nIp = SCR->m_anStack[--SCR->m_nStackPointer];
	Messages_ClearSmallMessagesOnly();
	*(int32*)&TheScripts_ScriptSpace[TheScripts_OnAMissionFlag] = 0;
	SCR->m_bDeatharrestExecuted = true;
	SCR->m_nWakeTime = 0;
}

int16
RunningScript_GetPadState(CRunningScript *self, uint16 pad, uint16 button)
{
	CControllerState *pState = Pad_GetNewState(Pad_GetPad(pad));
	switch (button) {
	case 0: return pState->LeftStickX;
	case 1: return pState->LeftStickY;
	case 2: return pState->RightStickX;
	case 3: return pState->RightStickY;
	case 4: return pState->LeftShoulder1;
	case 5: return pState->LeftShoulder2;
	case 6: return pState->RightShoulder1;
	case 7: return pState->RightShoulder2;
	case 8: return pState->DPadUp;
	case 9: return pState->DPadDown;
	case 10: return pState->DPadLeft;
	case 11: return pState->DPadRight;
	case 12: return pState->Start;
	case 13: return pState->Select;
	case 14: return pState->Square;
	case 15: return pState->Triangle;
	case 16: return pState->Cross;
	case 17: return pState->Circle;
	case 18: return pState->LeftShock;
	case 19: return pState->RightShock;
	default: break;
	}
	return 0;
}

#ifdef GTA_SCRIPT_COLLECTIVE
void
RunningScript_LocateCollectiveCommand(CRunningScript *self, int32 command, uint32 *pIp)
{
	bool b3D, result, debug, decided = false;
	float X, Y, Z, dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_COLL_ANY_MEANS_2D:
	case COMMAND_LOCATE_COLL_ON_FOOT_2D:
	case COMMAND_LOCATE_COLL_IN_CAR_2D:
	case COMMAND_LOCATE_STOPPED_COLL_ANY_MEANS_2D:
	case COMMAND_LOCATE_STOPPED_COLL_ON_FOOT_2D:
	case COMMAND_LOCATE_STOPPED_COLL_IN_CAR_2D:
		b3D = false;
		break;
	default:
		b3D = true;
		break;
	}
	CollectParameters(pIp, b3D ? 8 : 6);
	X = PARAMF(1);
	Y = PARAMF(2);
	if (b3D) {
		Z = PARAMF(3);
		dX = PARAMF(4);
		dY = PARAMF(5);
		dZ = PARAMF(6);
		debug = ScriptParams[7];
	}
	else {
		dX = PARAMF(3);
		dY = PARAMF(4);
		debug = ScriptParams[5];
	}
	result = true;
	for (int i = 0; i < MAX_NUM_COLLECTIVES && result; i++) {
		if (ScriptParams[0] != TheScripts_CollectiveArray[i].colIndex)
			continue;
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), TheScripts_CollectiveArray[i].pedIndex));
		//- rouz edit (ChatGPT)
		if (!pPed) {
			TheScripts_CollectiveArray[i].colIndex = -1;
			TheScripts_CollectiveArray[i].pedIndex = 0;
			continue;
		}
		CVector pos = PED(pPed)->bInVehicle ? EntityPos(PED(pPed)->m_pMyVehicle) : EntityPos(pPed);
		switch (command) {
		case COMMAND_LOCATE_STOPPED_COLL_ANY_MEANS_2D:
		case COMMAND_LOCATE_STOPPED_COLL_ON_FOOT_2D:
		case COMMAND_LOCATE_STOPPED_COLL_IN_CAR_2D:
			if (!TheScripts_IsPedStopped(pPed)) {
				result = false;
				decided = true;
			}
			break;
		default:
			break;
		}
		if (!decided) {
			bool in_area;
			if (b3D) {
				// Delegate the test of the box to the C implementation
				in_area = ScriptArea_InCenteredBox3D(X, Y, Z, dX, dY, dZ, pos.x, pos.y, pos.z);
			}
			else {
				// Delegate the test of the box to the C implementation
				in_area = ScriptArea_InCenteredBox2D(X, Y, dX, dY, pos.x, pos.y);
			}
			result = false;
			if (in_area) {
				switch (command) {
				case COMMAND_LOCATE_COLL_ANY_MEANS_2D:
				case COMMAND_LOCATE_STOPPED_COLL_ANY_MEANS_2D:
					result = true;
					break;
				case COMMAND_LOCATE_COLL_ON_FOOT_2D:
				case COMMAND_LOCATE_STOPPED_COLL_ON_FOOT_2D:
					result = !PED(pPed)->bInVehicle;
					break;
				case COMMAND_LOCATE_COLL_IN_CAR_2D:
				case COMMAND_LOCATE_STOPPED_COLL_IN_CAR_2D:
					result = PED(pPed)->bInVehicle;
					break;
				default:
					script_assert(false);
					break;
				}
			}
		}
	}
	UpdateCompareFlag(result);
	if (debug)
		TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, X - dX, Y - dY, X + dX, Y + dY, b3D ? Z : MAP_Z_LOW_LIMIT);
	if (TheScripts_DbgFlag) {
		if (b3D)
			TheScripts_DrawDebugCube(X - dX, Y - dY, Z - dZ, X + dX, Y + dY, Z + dZ);
		else
			TheScripts_DrawDebugSquare(X - dX, Y - dY, X + dX, Y + dY);
	}
}

void
RunningScript_LocateCollectiveCharCommand(CRunningScript *self, int32 command, uint32 *pIp)
{
	bool b3D, result, debug;
	float X, Y, Z, dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_COLL_ANY_MEANS_CHAR_2D:
	case COMMAND_LOCATE_COLL_ON_FOOT_CHAR_2D:
	case COMMAND_LOCATE_COLL_IN_CAR_CHAR_2D:
		b3D = false;
		break;
	default:
		b3D = true;
		break;
	}
	CollectParameters(pIp, b3D ? 6 : 5);
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	CPed* pTarget = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[1]));
	//- rouz edit (ChatGPT)
	script_assert(pTarget);
	if (PED(pTarget)->bInVehicle) {
		X = EntityPos(PED(pTarget)->m_pMyVehicle).x;
		Y = EntityPos(PED(pTarget)->m_pMyVehicle).y;
		Z = EntityPos(PED(pTarget)->m_pMyVehicle).z;
	}
	else {
		X = EntityPos(pTarget).x;
		Y = EntityPos(pTarget).y;
		Z = EntityPos(pTarget).z;
	}
	dX = PARAMF(2);
	dY = PARAMF(3);
	if (b3D) {
		dZ = PARAMF(4);
		debug = ScriptParams[5];
	}
	else {
		debug = ScriptParams[4];
	}
	result = true;
	for (int i = 0; i < MAX_NUM_COLLECTIVES && result; i++) {
		if (ScriptParams[0] != TheScripts_CollectiveArray[i].colIndex)
			continue;
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), TheScripts_CollectiveArray[i].pedIndex));
		//- rouz edit (ChatGPT)
		if (!pPed) {
			TheScripts_CollectiveArray[i].colIndex = -1;
			TheScripts_CollectiveArray[i].pedIndex = 0;
			continue;
		}
		CVector pos = PED(pPed)->bInVehicle ? EntityPos(PED(pPed)->m_pMyVehicle) : EntityPos(pPed);
		bool in_area;
		if (b3D) {
			// Delegate the test of the box to the C implementation
			in_area = ScriptArea_InCenteredBox3D(X, Y, Z, dX, dY, dZ, pos.x, pos.y, pos.z);
		}
		else {
			// Delegate the test of the box to the C implementation
			in_area = ScriptArea_InCenteredBox2D(X, Y, dX, dY, pos.x, pos.y);
		}
		result = false;
		if (in_area) {
			switch (command) {
			case COMMAND_LOCATE_COLL_ANY_MEANS_CHAR_2D:
				result = true;
				break;
			case COMMAND_LOCATE_COLL_ON_FOOT_CHAR_2D:
				result = !PED(pPed)->bInVehicle;
				break;
			case COMMAND_LOCATE_COLL_IN_CAR_CHAR_2D:
				result = PED(pPed)->bInVehicle;
				break;
			default:
				script_assert(false);
				break;
			}
		}
	}
	UpdateCompareFlag(result);
	if (debug)
		TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, X - dX, Y - dY, X + dX, Y + dY, b3D ? Z : MAP_Z_LOW_LIMIT);
	if (TheScripts_DbgFlag) {
		if (b3D)
			TheScripts_DrawDebugCube(X - dX, Y - dY, Z - dZ, X + dX, Y + dY, Z + dZ);
		else
			TheScripts_DrawDebugSquare(X - dX, Y - dY, X + dX, Y + dY);
	}
}

void
RunningScript_LocateCollectiveCarCommand(CRunningScript *self, int32 command, uint32 *pIp)
{
	bool b3D, result, debug;
	float X, Y, Z, dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_COLL_ANY_MEANS_CAR_2D:
	case COMMAND_LOCATE_COLL_ON_FOOT_CAR_2D:
	case COMMAND_LOCATE_COLL_IN_CAR_CAR_2D:
		b3D = false;
		break;
	default:
		b3D = true;
		break;
	}
	CollectParameters(pIp, b3D ? 6 : 5);
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	CVehicle* pTarget = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[1]));
	//- rouz edit (ChatGPT)
	script_assert(pTarget);
	X = EntityPos(pTarget).x;
	Y = EntityPos(pTarget).y;
	Z = EntityPos(pTarget).z;
	dX = PARAMF(2);
	dY = PARAMF(3);
	if (b3D) {
		dZ = PARAMF(4);
		debug = ScriptParams[5];
	}
	else {
		debug = ScriptParams[4];
	}
	result = true;
	for (int i = 0; i < MAX_NUM_COLLECTIVES && result; i++) {
		if (ScriptParams[0] != TheScripts_CollectiveArray[i].colIndex)
			continue;
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), TheScripts_CollectiveArray[i].pedIndex));
		//- rouz edit (ChatGPT)
		if (!pPed) {
			TheScripts_CollectiveArray[i].colIndex = -1;
			TheScripts_CollectiveArray[i].pedIndex = 0;
			continue;
		}
		CVector pos = PED(pPed)->bInVehicle ? EntityPos(PED(pPed)->m_pMyVehicle) : EntityPos(pPed);
		bool in_area;
		if (b3D) {
			// Delegate the test of the box to the C implementation
			in_area = ScriptArea_InCenteredBox3D(X, Y, Z, dX, dY, dZ, pos.x, pos.y, pos.z);
		}
		else {
			// Delegate the test of the box to the C implementation
			in_area = ScriptArea_InCenteredBox2D(X, Y, dX, dY, pos.x, pos.y);
		}
		result = false;
		if (in_area) {
			switch (command) {
			case COMMAND_LOCATE_COLL_ANY_MEANS_CAR_2D:
				result = true;
				break;
			case COMMAND_LOCATE_COLL_ON_FOOT_CAR_2D:
				result = !PED(pPed)->bInVehicle;
				break;
			case COMMAND_LOCATE_COLL_IN_CAR_CAR_2D:
				result = PED(pPed)->bInVehicle;
				break;
			default:
				script_assert(false);
				break;
			}
		}
	}
	UpdateCompareFlag(result);
	if (debug)
		TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, X - dX, Y - dY, X + dX, Y + dY, b3D ? Z : MAP_Z_LOW_LIMIT);
	if (TheScripts_DbgFlag) {
		if (b3D)
			TheScripts_DrawDebugCube(X - dX, Y - dY, Z - dZ, X + dX, Y + dY, Z + dZ);
		else
			TheScripts_DrawDebugSquare(X - dX, Y - dY, X + dX, Y + dY);
	}
}

void
RunningScript_LocateCollectivePlayerCommand(CRunningScript *self, int32 command, uint32 *pIp)
{
	bool b3D, result, debug;
	float X, Y, Z, dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_COLL_ANY_MEANS_PLAYER_2D:
	case COMMAND_LOCATE_COLL_ON_FOOT_PLAYER_2D:
	case COMMAND_LOCATE_COLL_IN_CAR_PLAYER_2D:
		b3D = false;
		break;
	default:
		b3D = true;
		break;
	}
	CollectParameters(pIp, b3D ? 6 : 5);
	CVector pos = World_Players[ScriptParams[1]].GetPos();
	X = pos.x;
	Y = pos.y;
	Z = pos.z;
	dX = PARAMF(2);
	dY = PARAMF(3);
	if (b3D) {
		dZ = PARAMF(4);
		debug = ScriptParams[5];
	}
	else {
		debug = ScriptParams[4];
	}
	result = true;
	for (int i = 0; i < MAX_NUM_COLLECTIVES && result; i++) {
		if (ScriptParams[0] != TheScripts_CollectiveArray[i].colIndex)
			continue;
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), TheScripts_CollectiveArray[i].pedIndex));
		//- rouz edit (ChatGPT)
		if (!pPed) {
			TheScripts_CollectiveArray[i].colIndex = -1;
			TheScripts_CollectiveArray[i].pedIndex = 0;
			continue;
		}
		CVector pos = PED(pPed)->bInVehicle ? EntityPos(PED(pPed)->m_pMyVehicle) : EntityPos(pPed);
		bool in_area;
		if (b3D) {
			// Delegate the test of the box to the C implementation
			in_area = ScriptArea_InCenteredBox3D(X, Y, Z, dX, dY, dZ, pos.x, pos.y, pos.z);
		}
		else {
			// Delegate the test of the box to the C implementation
			in_area = ScriptArea_InCenteredBox2D(X, Y, dX, dY, pos.x, pos.y);
		}
		result = false;
		if (in_area) {
			switch (command) {
			case COMMAND_LOCATE_COLL_ANY_MEANS_PLAYER_2D:
				result = true;
				break;
			case COMMAND_LOCATE_COLL_ON_FOOT_PLAYER_2D:
				result = !PED(pPed)->bInVehicle;
				break;
			case COMMAND_LOCATE_COLL_IN_CAR_PLAYER_2D:
				result = PED(pPed)->bInVehicle;
				break;
			default:
				script_assert(false);
				break;
			}
		}
	}
	UpdateCompareFlag(result);
	if (debug)
		TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, X - dX, Y - dY, X + dX, Y + dY, b3D ? Z : MAP_Z_LOW_LIMIT);
	if (TheScripts_DbgFlag) {
		if (b3D)
			TheScripts_DrawDebugCube(X - dX, Y - dY, Z - dZ, X + dX, Y + dY, Z + dZ);
		else
			TheScripts_DrawDebugSquare(X - dX, Y - dY, X + dX, Y + dY);
	}
}

void
RunningScript_CollectiveInAreaCheckCommand(CRunningScript *self, int32 command, uint32 *pIp)
{
	bool b3D, result, debug, decided = false;
	float infX, infY, infZ, supX, supY, supZ;
	switch (command) {
	case COMMAND_IS_COLL_IN_AREA_2D:
	case COMMAND_IS_COLL_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_COLL_IN_AREA_IN_CAR_2D:
	case COMMAND_IS_COLL_STOPPED_IN_AREA_2D:
	case COMMAND_IS_COLL_STOPPED_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_COLL_STOPPED_IN_AREA_IN_CAR_2D:
		b3D = false;
		break;
	default:
		b3D = true;
		break;
	}
	CollectParameters(pIp, b3D ? 8 : 6);
	infX = PARAMF(1);
	infY = PARAMF(2);
	if (b3D) {
		infZ = PARAMF(3);
		supX = PARAMF(4);
		supY = PARAMF(5);
		supZ = PARAMF(6);
		// Delegate the sorting of the corners to the C implementation
		ScriptArea_SortPair(&infZ, &supZ);
		debug = ScriptParams[7];
	}
	else {
		supX = PARAMF(3);
		supY = PARAMF(4);
		debug = ScriptParams[5];
	}
	// Delegate the sorting of the corners to the C implementation
	ScriptArea_SortPair(&infX, &supX);
	// Delegate the sorting of the corners to the C implementation
	ScriptArea_SortPair(&infY, &supY);
	result = true;
	for (int i = 0; i < MAX_NUM_COLLECTIVES && result; i++) {
		if (ScriptParams[0] != TheScripts_CollectiveArray[i].colIndex)
			continue;
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), TheScripts_CollectiveArray[i].pedIndex));
		//- rouz edit (ChatGPT)
		if (!pPed) {
			TheScripts_CollectiveArray[i].colIndex = -1;
			TheScripts_CollectiveArray[i].pedIndex = 0;
			continue;
		}
		CVector pos = PED(pPed)->bInVehicle ? EntityPos(PED(pPed)->m_pMyVehicle) : EntityPos(pPed);
		switch (command) {
		case COMMAND_IS_COLL_STOPPED_IN_AREA_2D:
		case COMMAND_IS_COLL_STOPPED_IN_AREA_ON_FOOT_2D:
		case COMMAND_IS_COLL_STOPPED_IN_AREA_IN_CAR_2D:
			if (!TheScripts_IsPedStopped(pPed)) {
				result = false;
				decided = true;
			}
			break;
		default:
			break;
		}
		if (!decided) {
			bool in_area;
			if (b3D) {
				// Delegate the test of the box to the C implementation
				in_area = ScriptArea_InMinMaxBox3D(infX, infY, infZ, supX, supY, supZ, pos.x, pos.y, pos.z);
			}
			else {
				// Delegate the test of the box to the C implementation
				in_area = ScriptArea_InMinMaxBox2D(infX, infY, supX, supY, pos.x, pos.y);
			}
			result = false;
			if (in_area) {
				switch (command) {
				case COMMAND_IS_COLL_IN_AREA_2D:
				case COMMAND_IS_COLL_STOPPED_IN_AREA_2D:
					result = true;
					break;
				case COMMAND_IS_COLL_IN_AREA_ON_FOOT_2D:
				case COMMAND_IS_COLL_STOPPED_IN_AREA_ON_FOOT_2D:
					result = !PED(pPed)->bInVehicle;
					break;
				case COMMAND_IS_COLL_IN_AREA_IN_CAR_2D:
				case COMMAND_IS_COLL_STOPPED_IN_AREA_IN_CAR_2D:
					result = PED(pPed)->bInVehicle;
					break;
				default:
					script_assert(false);
					break;
				}
			}
		}
	}
	UpdateCompareFlag(result);
	if (debug)
		TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, infX, infY, supX, supY, b3D ? (infZ + supZ) / 2 : MAP_Z_LOW_LIMIT);
	if (TheScripts_DbgFlag) {
		if (b3D)
			TheScripts_DrawDebugCube(infX, infY, infZ, supX, supY, supZ);
		else
			TheScripts_DrawDebugSquare(infX, infY, supX, supY);
	}
}
#endif

bool
RunningScript_CheckDamagedWeaponType(CRunningScript *self, int32 actual, int32 type)
{
	if (actual == -1)
		return false;

	if (type == WEAPONTYPE_ANYMELEE) {
		if (actual <= WEAPONTYPE_CHAINSAW)
			return true;
		if (actual >= WEAPONTYPE_GRENADE && actual <= WEAPONTYPE_UNIDENTIFIED)
			return false;
		return false;
	}

	if (type != WEAPONTYPE_ANYWEAPON)
		return false;

	switch (actual) {
	case WEAPONTYPE_UNARMED:
	case WEAPONTYPE_BRASSKNUCKLE:
	case WEAPONTYPE_SCREWDRIVER:
	case WEAPONTYPE_GOLFCLUB:
	case WEAPONTYPE_NIGHTSTICK:
	case WEAPONTYPE_KNIFE:
	case WEAPONTYPE_BASEBALLBAT:
	case WEAPONTYPE_HAMMER:
	case WEAPONTYPE_CLEAVER:
	case WEAPONTYPE_MACHETE:
	case WEAPONTYPE_KATANA:
	case WEAPONTYPE_CHAINSAW:
	case WEAPONTYPE_GRENADE:
	case WEAPONTYPE_DETONATOR_GRENADE:
	case WEAPONTYPE_TEARGAS:
	case WEAPONTYPE_MOLOTOV:
	case WEAPONTYPE_ROCKET:
	case WEAPONTYPE_COLT45:
	case WEAPONTYPE_PYTHON:
	case WEAPONTYPE_SHOTGUN:
	case WEAPONTYPE_SPAS12_SHOTGUN:
	case WEAPONTYPE_STUBBY_SHOTGUN:
	case WEAPONTYPE_TEC9:
	case WEAPONTYPE_UZI:
	case WEAPONTYPE_SILENCED_INGRAM:
	case WEAPONTYPE_MP5:
	case WEAPONTYPE_M4:
	case WEAPONTYPE_RUGER:
	case WEAPONTYPE_SNIPERRIFLE:
	case WEAPONTYPE_LASERSCOPE:
	case WEAPONTYPE_ROCKETLAUNCHER:
	case WEAPONTYPE_FLAMETHROWER:
	case WEAPONTYPE_M60:
	case WEAPONTYPE_MINIGUN:
	case WEAPONTYPE_DETONATOR:
	case WEAPONTYPE_HELICANNON:
	case WEAPONTYPE_CAMERA:
	case WEAPONTYPE_EXPLOSION:
	case WEAPONTYPE_UZI_DRIVEBY:
		return true;
	case WEAPONTYPE_HEALTH:
	case WEAPONTYPE_ARMOUR:
	case WEAPONTYPE_RAMMEDBYCAR:
	case WEAPONTYPE_RUNOVERBYCAR:
	case WEAPONTYPE_DROWNING:
	case WEAPONTYPE_FALL:
	case WEAPONTYPE_UNIDENTIFIED:
		return false;
	}

	return false;
}

void TheScripts_PrintListSizes()
{
	int active = 0;
	int idle = 0;

	for (CRunningScript* pScript = TheScripts_pActiveScripts; pScript; pScript = ((CRunningScriptData*)pScript)->next)
		active++;
	for (CRunningScript* pScript = TheScripts_pIdleScripts; pScript; pScript = ((CRunningScriptData*)pScript)->next)
		idle++;

	debug("active: %d, idle: %d", active, idle);
}

uint32 DbgLineColour = 0x0000FFFF; // r = 0, g = 0, b = 255, a = 255

void TheScripts_DrawDebugSquare(float infX, float infY, float supX, float supY)
{
	CColPoint tmpCP;
	CEntity* tmpEP;
	CVector p1, p2, p3, p4;
	p1 = Vec3(infX, infY, -1000.0f);
	World_ProcessVerticalLineP(&p1, 1000.0f, &tmpCP, &tmpEP, true, false, false, false, true, false, nil);
	p1.z = 2.0f + tmpCP.point.z;
	p2 = Vec3(supX, supY, -1000.0f);
	World_ProcessVerticalLineP(&p2, 1000.0f, &tmpCP, &tmpEP, true, false, false, false, true, false, nil);
	p2.z = 2.0f + tmpCP.point.z;
	p3 = Vec3(infX, supY, -1000.0f);
	World_ProcessVerticalLineP(&p3, 1000.0f, &tmpCP, &tmpEP, true, false, false, false, true, false, nil);
	p3.z = 2.0f + tmpCP.point.z;
	p4 = Vec3(supX, infY, -1000.0f);
	World_ProcessVerticalLineP(&p4, 1000.0f, &tmpCP, &tmpEP, true, false, false, false, true, false, nil);
	p4.z = 2.0f + tmpCP.point.z;
	TheScripts_ScriptDebugLine3D(p1.x, p1.y, p1.z, p2.x, p2.y, p2.z, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(p2.x, p2.y, p2.z, p3.x, p3.y, p3.z, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(p3.x, p3.y, p3.z, p4.x, p4.y, p4.z, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(p4.x, p4.y, p4.z, p1.x, p1.y, p1.z, DbgLineColour, DbgLineColour);
}

void TheScripts_DrawDebugAngledSquare(float infX, float infY, float supX, float supY, float rotSupX, float rotSupY, float rotInfX, float rotInfY)
{
	CColPoint tmpCP;
	CEntity* tmpEP;
	CVector p1, p2, p3, p4;
	p1 = Vec3(infX, infY, -1000.0f);
	World_ProcessVerticalLineP(&p1, 1000.0f, &tmpCP, &tmpEP, true, false, false, false, true, false, nil);
	p1.z = 2.0f + tmpCP.point.z;
	p2 = Vec3(supX, supY, -1000.0f);
	World_ProcessVerticalLineP(&p2, 1000.0f, &tmpCP, &tmpEP, true, false, false, false, true, false, nil);
	p2.z = 2.0f + tmpCP.point.z;
	p3 = Vec3(rotSupX, rotSupY, -1000.0f);
	World_ProcessVerticalLineP(&p3, 1000.0f, &tmpCP, &tmpEP, true, false, false, false, true, false, nil);
	p3.z = 2.0f + tmpCP.point.z;
	p4 = Vec3(rotInfX, rotInfY, -1000.0f);
	World_ProcessVerticalLineP(&p4, 1000.0f, &tmpCP, &tmpEP, true, false, false, false, true, false, nil);
	p4.z = 2.0f + tmpCP.point.z;
	TheScripts_ScriptDebugLine3D(p1.x, p1.y, p1.z, p2.x, p2.y, p2.z, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(p2.x, p2.y, p2.z, p3.x, p3.y, p3.z, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(p3.x, p3.y, p3.z, p4.x, p4.y, p4.z, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(p4.x, p4.y, p4.z, p1.x, p1.y, p1.z, DbgLineColour, DbgLineColour);
}

void TheScripts_DrawDebugCube(float infX, float infY, float infZ, float supX, float supY, float supZ)
{
	TheScripts_ScriptDebugLine3D(infX, infY, infZ, supX, infY, infZ, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(supX, infY, infZ, supX, supY, infZ, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(supX, supY, infZ, infX, supY, infZ, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(infX, supY, infZ, infX, infY, infZ, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(infX, infY, supZ, supX, infY, supZ, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(supX, infY, supZ, supX, supY, supZ, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(supX, supY, supZ, infX, supY, supZ, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(infX, supY, supZ, infX, infY, supZ, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(infX, infY, supZ, infX, infY, infZ, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(supX, infY, supZ, supX, infY, infZ, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(supX, supY, supZ, supX, supY, infZ, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(infX, supY, supZ, infX, supY, infZ, DbgLineColour, DbgLineColour);
}

void TheScripts_DrawDebugAngledCube(float infX, float infY, float infZ, float supX, float supY, float supZ, float rotSupX, float rotSupY, float rotInfX, float rotInfY)
{
	TheScripts_ScriptDebugLine3D(infX, infY, infZ, supX, infY, infZ, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(supX, infY, infZ, rotSupX, rotSupY, infZ, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(rotSupX, rotSupY, infZ, rotInfX, rotInfY, infZ, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(rotInfX, rotInfY, infZ, infX, infY, infZ, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(infX, infY, supZ, supX, infY, supZ, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(supX, infY, supZ, rotSupX, rotSupY, supZ, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(rotSupX, rotSupY, rotInfX, rotInfY, supY, supZ, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(rotInfX, rotInfY, supZ, infX, infY, supZ, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(infX, infY, supZ, infX, infY, infZ, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(supX, infY, supZ, supX, infY, infZ, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(rotSupX, rotSupY, supZ, rotSupX, rotSupY, infZ, DbgLineColour, DbgLineColour);
	TheScripts_ScriptDebugLine3D(rotInfX, rotInfY, supZ, rotInfX, rotInfY, infZ, DbgLineColour, DbgLineColour);
}

void TheScripts_ScriptDebugLine3D(float x1, float y1, float z1, float x2, float y2, float z2, uint32 col, uint32 col2)
{
	if (TheScripts_NumScriptDebugLines >= MAX_NUM_STORED_LINES)
		return;
	TheScripts_aStoredLines[TheScripts_NumScriptDebugLines].vecInf = Vec3(x1, y1, z1);
	TheScripts_aStoredLines[TheScripts_NumScriptDebugLines].vecSup = Vec3(x2, y2, z2);
	TheScripts_aStoredLines[TheScripts_NumScriptDebugLines].color1 = col;
	TheScripts_aStoredLines[TheScripts_NumScriptDebugLines++].color2 = col2;
}

void TheScripts_RenderTheScriptDebugLines()
{
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)1);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)1);
	for (int i = 0; i < TheScripts_NumScriptDebugLines; i++) {
		// Draw the original endpoints and colors through the C line API
		Lines_RenderLineWithClipping(
			TheScripts_aStoredLines[i].vecInf.x,
			TheScripts_aStoredLines[i].vecInf.y,
			TheScripts_aStoredLines[i].vecInf.z,
			TheScripts_aStoredLines[i].vecSup.x,
			TheScripts_aStoredLines[i].vecSup.y,
			TheScripts_aStoredLines[i].vecSup.z,
			TheScripts_aStoredLines[i].color1,
			TheScripts_aStoredLines[i].color2);
	}
	TheScripts_NumScriptDebugLines = 0;
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)0);
}

//+ rouz edit (Claude)
// The save size of one running script
#ifdef COMPATIBLE_SAVES
#define RUNNING_SCRIPT_SAVE_SIZE 136
#else
#define RUNNING_SCRIPT_SAVE_SIZE sizeof(CRunningScriptData)
#endif
//- rouz edit (Claude)

#define SCRIPT_DATA_SIZE sizeof(TheScripts_OnAMissionFlag) +\
	4 * sizeof(uint32) * MAX_NUM_BUILDING_SWAPS + 2 * sizeof(uint32) * MAX_NUM_INVISIBILITY_SETTINGS + 5 * sizeof(uint32)

void TheScripts_SaveAllScripts(uint8* buf, uint32* size)
{
INITSAVEBUF
	uint32 varSpace = TheScripts_GetSizeOfVariableSpace();
	uint32 runningScripts = 0;
	for (CRunningScript* pScript = TheScripts_pActiveScripts; pScript; pScript = ((CRunningScriptData*)pScript)->next)
		runningScripts++;
	*size = RUNNING_SCRIPT_SAVE_SIZE * runningScripts + varSpace + SCRIPT_DATA_SIZE + SAVE_HEADER_SIZE + 3 * sizeof(uint32);
	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	WriteSaveHeader(&buf, 'S', 'C', 'R', '\0', *size - SAVE_HEADER_SIZE);
	WriteSaveBuf(&buf, &varSpace, sizeof(varSpace));
	//- rouz edit (ChatGPT)
	for (uint32 i = 0; i < varSpace; i++)
		//+ rouz edit (ChatGPT)
		// Transfer save data through the C buffer API with explicit sizes
		WriteSaveBuf(&buf, &TheScripts_ScriptSpace[i], sizeof(TheScripts_ScriptSpace[i]));
		//- rouz edit (ChatGPT)
#ifdef CHECK_STRUCT_SIZES
	static_assert(SCRIPT_DATA_SIZE == 968, "CTheScripts::SaveAllScripts");
#endif
	uint32 script_data_size = SCRIPT_DATA_SIZE;
	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	WriteSaveBuf(&buf, &script_data_size, sizeof(script_data_size));
	WriteSaveBuf(&buf, &TheScripts_OnAMissionFlag, sizeof(TheScripts_OnAMissionFlag));
	WriteSaveBuf(&buf, &TheScripts_LastMissionPassedTime, sizeof(TheScripts_LastMissionPassedTime));
	//- rouz edit (ChatGPT)
	for (uint32 i = 0; i < MAX_NUM_BUILDING_SWAPS; i++) {
		CBuilding* pBuilding = TheScripts_BuildingSwapArray[i].m_pBuilding;
		uint32 type, handle;
		if (!pBuilding) {
			type = 0;
			handle = 0;
		} else if ((ENT(pBuilding)->m_entClass == ENTCLASS_TREADABLE)) {
			type = 1;
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			handle = CPool_GetJustIndex_NoFreeAssert(Pools_GetTreadablePool(), (CTreadable*)pBuilding) + 1;
			//- rouz edit (ChatGPT)
		} else {
			type = 2;
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			handle = CPool_GetJustIndex_NoFreeAssert(Pools_GetBuildingPool(), pBuilding) + 1;
			//- rouz edit (ChatGPT)
		}
		//+ rouz edit (ChatGPT)
		// Transfer save data through the C buffer API with explicit sizes
		WriteSaveBuf(&buf, &type, sizeof(type));
		WriteSaveBuf(&buf, &handle, sizeof(handle));
		WriteSaveBuf(&buf, &TheScripts_BuildingSwapArray[i].m_nNewModel, sizeof(TheScripts_BuildingSwapArray[i].m_nNewModel));
		WriteSaveBuf(&buf, &TheScripts_BuildingSwapArray[i].m_nOldModel, sizeof(TheScripts_BuildingSwapArray[i].m_nOldModel));
		//- rouz edit (ChatGPT)
	}
	for (uint32 i = 0; i < MAX_NUM_INVISIBILITY_SETTINGS; i++) {
		CEntity* pEntity = TheScripts_InvisibilitySettingArray[i];
		uint32 type, handle;
		if (!pEntity) {
			type = 0;
			handle = 0;
		} else {
			switch (ENT(pEntity)->m_type) {
			case ENTITY_TYPE_BUILDING:
				if ((ENT(pEntity)->m_entClass == ENTCLASS_TREADABLE)) {
					type = 1;
					//+ rouz edit (ChatGPT)
					// Access raw storage through the C store or pool API
					handle = CPool_GetJustIndex_NoFreeAssert(Pools_GetTreadablePool(), (CTreadable*)pEntity) + 1;
					//- rouz edit (ChatGPT)
				} else {
					type = 2;
					//+ rouz edit (ChatGPT)
					// Access raw storage through the C store or pool API
					handle = CPool_GetJustIndex_NoFreeAssert(Pools_GetBuildingPool(), (CBuilding*)pEntity) + 1;
					//- rouz edit (ChatGPT)
				}
				break;
			case ENTITY_TYPE_OBJECT:
				type = 3;
				//+ rouz edit (ChatGPT)
				// Access raw storage through the C store or pool API
				handle = CPool_GetJustIndex_NoFreeAssert(Pools_GetObjectPool(), (CObject*)pEntity) + 1;
				//- rouz edit (ChatGPT)
				break;
			case ENTITY_TYPE_DUMMY:
				type = 4;
				//+ rouz edit (ChatGPT)
				// Access raw storage through the C store or pool API
				handle = CPool_GetJustIndex_NoFreeAssert(Pools_GetDummyPool(), (CDummy*)pEntity) + 1;
				//- rouz edit (ChatGPT)
			default: break;
			}
		}
		//+ rouz edit (ChatGPT)
		// Transfer save data through the C buffer API with explicit sizes
		WriteSaveBuf(&buf, &type, sizeof(type));
		WriteSaveBuf(&buf, &handle, sizeof(handle));
		//- rouz edit (ChatGPT)
	}
	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	WriteSaveBuf(&buf, &TheScripts_bUsingAMultiScriptFile, sizeof(TheScripts_bUsingAMultiScriptFile));
	WriteSaveBuf(&buf, &TheScripts_bPlayerHasMetDebbieHarry, sizeof(TheScripts_bPlayerHasMetDebbieHarry));
	{
		// Materialize the saved value with its original serialized type
		uint16 saveValue = (uint16)0;
		WriteSaveBuf(&buf, &saveValue, sizeof(saveValue));
	}
	WriteSaveBuf(&buf, &TheScripts_MainScriptSize, sizeof(TheScripts_MainScriptSize));
	WriteSaveBuf(&buf, &TheScripts_LargestMissionScriptSize, sizeof(TheScripts_LargestMissionScriptSize));
	WriteSaveBuf(&buf, &TheScripts_NumberOfMissionScripts, sizeof(TheScripts_NumberOfMissionScripts));
	WriteSaveBuf(&buf, &TheScripts_NumberOfExclusiveMissionScripts, sizeof(TheScripts_NumberOfExclusiveMissionScripts));
	WriteSaveBuf(&buf, &runningScripts, sizeof(runningScripts));
	//- rouz edit (ChatGPT)
	for (CRunningScript* pScript = TheScripts_pActiveScripts; pScript; pScript = ((CRunningScriptData*)pScript)->next)
		RunningScript_Save(pScript, &buf);
VALIDATESAVEBUF(*size)
}

void TheScripts_LoadAllScripts(uint8* buf, uint32 size)
{
	TheScripts_Init();
INITSAVEBUF
	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	CheckSaveHeader(&buf, 'S', 'C', 'R', '\0', size - SAVE_HEADER_SIZE);
	//- rouz edit (ChatGPT)
	uint32 varSpace, type, handle;
	uint32 tmp;

	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	ReadSaveBuf(&varSpace, &buf, sizeof(varSpace));
	//- rouz edit (ChatGPT)
	for (uint32 i = 0; i < varSpace; i++)
		//+ rouz edit (ChatGPT)
		// Transfer save data through the C buffer API with explicit sizes
		ReadSaveBuf(&TheScripts_ScriptSpace[i], &buf, sizeof(TheScripts_ScriptSpace[i]));
		//- rouz edit (ChatGPT)
	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	ReadSaveBuf(&tmp, &buf, sizeof(tmp));
	//- rouz edit (ChatGPT)
	script_assert(tmp == SCRIPT_DATA_SIZE);
	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	ReadSaveBuf(&TheScripts_OnAMissionFlag, &buf, sizeof(TheScripts_OnAMissionFlag));
	ReadSaveBuf(&TheScripts_LastMissionPassedTime, &buf, sizeof(TheScripts_LastMissionPassedTime));
	//- rouz edit (ChatGPT)
	for (uint32 i = 0; i < MAX_NUM_BUILDING_SWAPS; i++) {
		//+ rouz edit (ChatGPT)
		// Transfer save data through the C buffer API with explicit sizes
		ReadSaveBuf(&type, &buf, sizeof(type));
		ReadSaveBuf(&handle, &buf, sizeof(handle));
		//- rouz edit (ChatGPT)
		switch (type) {
		case 0:
			TheScripts_BuildingSwapArray[i].m_pBuilding = nil;
			break;
		case 1:
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			TheScripts_BuildingSwapArray[i].m_pBuilding = ((CBuilding*)CPool_GetSlot(Pools_GetTreadablePool(), handle - 1));
			//- rouz edit (ChatGPT)
			break;
		case 2:
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			TheScripts_BuildingSwapArray[i].m_pBuilding = ((CBuilding*)CPool_GetSlot(Pools_GetBuildingPool(), handle - 1));
			//- rouz edit (ChatGPT)
			break;
		default:
			script_assert(false);
		}
		//+ rouz edit (ChatGPT)
		// Transfer save data through the C buffer API with explicit sizes
		ReadSaveBuf(&TheScripts_BuildingSwapArray[i].m_nNewModel, &buf, sizeof(TheScripts_BuildingSwapArray[i].m_nNewModel));
		ReadSaveBuf(&TheScripts_BuildingSwapArray[i].m_nOldModel, &buf, sizeof(TheScripts_BuildingSwapArray[i].m_nOldModel));
		//- rouz edit (ChatGPT)
		if (TheScripts_BuildingSwapArray[i].m_pBuilding)
			Building_ReplaceWithNewModel(TheScripts_BuildingSwapArray[i].m_pBuilding, TheScripts_BuildingSwapArray[i].m_nNewModel);
	}
	for (uint32 i = 0; i < MAX_NUM_INVISIBILITY_SETTINGS; i++) {
		//+ rouz edit (ChatGPT)
		// Transfer save data through the C buffer API with explicit sizes
		ReadSaveBuf(&type, &buf, sizeof(type));
		ReadSaveBuf(&handle, &buf, sizeof(handle));
		//- rouz edit (ChatGPT)
		switch (type) {
		case 0:
			TheScripts_InvisibilitySettingArray[i] = nil;
			break;
		case 1:
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			TheScripts_InvisibilitySettingArray[i] = ((CEntity*)CPool_GetSlot(Pools_GetTreadablePool(), handle - 1));
			//- rouz edit (ChatGPT)
			break;
		case 2:
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			TheScripts_InvisibilitySettingArray[i] = ((CEntity*)CPool_GetSlot(Pools_GetBuildingPool(), handle - 1));
			//- rouz edit (ChatGPT)
			break;
		case 3:
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			TheScripts_InvisibilitySettingArray[i] = ((CEntity*)CPool_GetSlot(Pools_GetObjectPool(), handle - 1));
			//- rouz edit (ChatGPT)
			break;
		case 4:
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			TheScripts_InvisibilitySettingArray[i] = ((CEntity*)CPool_GetSlot(Pools_GetDummyPool(), handle - 1));
			//- rouz edit (ChatGPT)
			break;
		default:
			script_assert(false);
		}
		if (TheScripts_InvisibilitySettingArray[i])
			ENT(TheScripts_InvisibilitySettingArray[i])->bIsVisible = false;
	}
	bool tmpBool;
	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	ReadSaveBuf(&tmpBool, &buf, sizeof(tmpBool));
	//- rouz edit (ChatGPT)
	script_assert(tmpBool == TheScripts_bUsingAMultiScriptFile);
	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	ReadSaveBuf(&TheScripts_bPlayerHasMetDebbieHarry, &buf, sizeof(TheScripts_bPlayerHasMetDebbieHarry));
	SkipSaveBuf(&buf, 2);
	ReadSaveBuf(&tmp, &buf, sizeof(tmp));
	//- rouz edit (ChatGPT)
	script_assert(tmp == TheScripts_MainScriptSize);
	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	ReadSaveBuf(&tmp, &buf, sizeof(tmp));
	//- rouz edit (ChatGPT)
	script_assert(tmp == TheScripts_LargestMissionScriptSize);
	uint16 tmp16;
	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	ReadSaveBuf(&tmp16, &buf, sizeof(tmp16));
	//- rouz edit (ChatGPT)
	script_assert(tmp16 == TheScripts_NumberOfMissionScripts);
	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	ReadSaveBuf(&tmp16, &buf, sizeof(tmp16));
	//- rouz edit (ChatGPT)
	script_assert(tmp16 == TheScripts_NumberOfExclusiveMissionScripts);
	uint32 runningScripts;
	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	ReadSaveBuf(&runningScripts, &buf, sizeof(runningScripts));
	//- rouz edit (ChatGPT)
	for (uint32 i = 0; i < runningScripts; i++)
		RunningScript_Load(TheScripts_StartNewScript(0), &buf);
VALIDATESAVEBUF(size)
}

#undef SCRIPT_DATA_SIZE

void
RunningScript_Save(CRunningScript *self, uint8 **pbuf)
{
#ifdef COMPATIBLE_SAVES
	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	ZeroSaveBuf(pbuf, 8);
	//- rouz edit (ChatGPT)
	for (int i = 0; i < 8; i++)
		//+ rouz edit (ChatGPT)
		// Transfer save data through the C buffer API with explicit sizes
		WriteSaveBuf(pbuf, &SCR->m_abScriptName[i], sizeof(SCR->m_abScriptName[i]));
		//- rouz edit (ChatGPT)
	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	WriteSaveBuf(pbuf, &SCR->m_nIp, sizeof(SCR->m_nIp));
	//- rouz edit (ChatGPT)
#ifdef CHECK_STRUCT_SIZES
	static_assert(MAX_STACK_DEPTH == 6, "Compatibility loss: MAX_STACK_DEPTH != 6");
#endif
	for (int i = 0; i < MAX_STACK_DEPTH; i++)
		//+ rouz edit (ChatGPT)
		// Transfer save data through the C buffer API with explicit sizes
		WriteSaveBuf(pbuf, &SCR->m_anStack[i], sizeof(SCR->m_anStack[i]));
		//- rouz edit (ChatGPT)
	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	WriteSaveBuf(pbuf, &SCR->m_nStackPointer, sizeof(SCR->m_nStackPointer));
	ZeroSaveBuf(pbuf, 2);
	//- rouz edit (ChatGPT)
#ifdef CHECK_STRUCT_SIZES
	static_assert(NUM_LOCAL_VARS + NUM_TIMERS == 18, "Compatibility loss: NUM_LOCAL_VARS + NUM_TIMERS != 18");
#endif
	for (int i = 0; i < NUM_LOCAL_VARS + NUM_TIMERS; i++)
		//+ rouz edit (ChatGPT)
		// Transfer save data through the C buffer API with explicit sizes
		WriteSaveBuf(pbuf, &SCR->m_anLocalVariables[i], sizeof(SCR->m_anLocalVariables[i]));
		//- rouz edit (ChatGPT)
	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	WriteSaveBuf(pbuf, &SCR->m_bIsActive, sizeof(SCR->m_bIsActive));
	WriteSaveBuf(pbuf, &SCR->m_bCondResult, sizeof(SCR->m_bCondResult));
	WriteSaveBuf(pbuf, &SCR->m_bIsMissionScript, sizeof(SCR->m_bIsMissionScript));
	WriteSaveBuf(pbuf, &SCR->m_bSkipWakeTime, sizeof(SCR->m_bSkipWakeTime));
	WriteSaveBuf(pbuf, &SCR->m_nWakeTime, sizeof(SCR->m_nWakeTime));
	WriteSaveBuf(pbuf, &SCR->m_nAndOrState, sizeof(SCR->m_nAndOrState));
	WriteSaveBuf(pbuf, &SCR->m_bNotFlag, sizeof(SCR->m_bNotFlag));
	WriteSaveBuf(pbuf, &SCR->m_bDeatharrestEnabled, sizeof(SCR->m_bDeatharrestEnabled));
	WriteSaveBuf(pbuf, &SCR->m_bDeatharrestExecuted, sizeof(SCR->m_bDeatharrestExecuted));
	WriteSaveBuf(pbuf, &SCR->m_bMissionFlag, sizeof(SCR->m_bMissionFlag));
	ZeroSaveBuf(pbuf, 2);
	//- rouz edit (ChatGPT)
#else
	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	// Preserve record assignment semantics and compiler padding behavior
	memcpy(*pbuf, self, sizeof(CRunningScriptData));
	SkipSaveBuf(pbuf, sizeof(CRunningScriptData));
	//- rouz edit (ChatGPT)
#endif
}

void
RunningScript_Load(CRunningScript *self, uint8 **pbuf)
{
#ifdef COMPATIBLE_SAVES
	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	SkipSaveBuf(pbuf, 8);
	//- rouz edit (ChatGPT)
	for (int i = 0; i < 8; i++)
		//+ rouz edit (ChatGPT)
		// Transfer save data through the C buffer API with explicit sizes
		ReadSaveBuf(&SCR->m_abScriptName[i], pbuf, sizeof(SCR->m_abScriptName[i]));
		//- rouz edit (ChatGPT)
	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	ReadSaveBuf(&SCR->m_nIp, pbuf, sizeof(SCR->m_nIp));
	//- rouz edit (ChatGPT)
#ifdef CHECK_STRUCT_SIZES
	static_assert(MAX_STACK_DEPTH == 6, "Compatibility loss: MAX_STACK_DEPTH != 6");
#endif
	for (int i = 0; i < MAX_STACK_DEPTH; i++)
		//+ rouz edit (ChatGPT)
		// Transfer save data through the C buffer API with explicit sizes
		ReadSaveBuf(&SCR->m_anStack[i], pbuf, sizeof(SCR->m_anStack[i]));
		//- rouz edit (ChatGPT)
	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	ReadSaveBuf(&SCR->m_nStackPointer, pbuf, sizeof(SCR->m_nStackPointer));
	SkipSaveBuf(pbuf, 2);
	//- rouz edit (ChatGPT)
#ifdef CHECK_STRUCT_SIZES
	static_assert(NUM_LOCAL_VARS + NUM_TIMERS == 18, "Compatibility loss: NUM_LOCAL_VARS + NUM_TIMERS != 18");
#endif
	for (int i = 0; i < NUM_LOCAL_VARS + NUM_TIMERS; i++)
		//+ rouz edit (ChatGPT)
		// Transfer save data through the C buffer API with explicit sizes
		ReadSaveBuf(&SCR->m_anLocalVariables[i], pbuf, sizeof(SCR->m_anLocalVariables[i]));
		//- rouz edit (ChatGPT)
	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	ReadSaveBuf(&SCR->m_bIsActive, pbuf, sizeof(SCR->m_bIsActive));
	ReadSaveBuf(&SCR->m_bCondResult, pbuf, sizeof(SCR->m_bCondResult));
	ReadSaveBuf(&SCR->m_bIsMissionScript, pbuf, sizeof(SCR->m_bIsMissionScript));
	ReadSaveBuf(&SCR->m_bSkipWakeTime, pbuf, sizeof(SCR->m_bSkipWakeTime));
	ReadSaveBuf(&SCR->m_nWakeTime, pbuf, sizeof(SCR->m_nWakeTime));
	ReadSaveBuf(&SCR->m_nAndOrState, pbuf, sizeof(SCR->m_nAndOrState));
	ReadSaveBuf(&SCR->m_bNotFlag, pbuf, sizeof(SCR->m_bNotFlag));
	ReadSaveBuf(&SCR->m_bDeatharrestEnabled, pbuf, sizeof(SCR->m_bDeatharrestEnabled));
	ReadSaveBuf(&SCR->m_bDeatharrestExecuted, pbuf, sizeof(SCR->m_bDeatharrestExecuted));
	ReadSaveBuf(&SCR->m_bMissionFlag, pbuf, sizeof(SCR->m_bMissionFlag));
	SkipSaveBuf(pbuf, 2);
	//- rouz edit (ChatGPT)
#else
	CRunningScript* n = SCR->next;
	CRunningScript* p = SCR->prev;
	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	// Preserve record assignment semantics and compiler padding behavior
	memcpy(self, *pbuf, sizeof(CRunningScriptData));
	SkipSaveBuf(pbuf, sizeof(CRunningScriptData));
	//- rouz edit (ChatGPT)
	SCR->next = n;
	SCR->prev = p;
#endif
}

void TheScripts_ClearSpaceForMissionEntityP(const CVector *pos, CEntity* pEntity)
{
	static CColPoint aTempColPoints[MAX_COLLISION_POINTS];
	int16 entities = 0;
	CEntity* aEntities[16];
	World_FindObjectsKindaCollidingP(pos, Entity_GetBoundRadius(ENT(pEntity)), false, &entities, 16, aEntities, false, true, true, false, false);
	if (entities <= 0)
		return;
	for (uint16 i = 0; i < entities; i++) {
		if (aEntities[i] != pEntity && ENT(aEntities[i])->m_type == ENTITY_TYPE_PED && PED(aEntities[i])->bInVehicle)
			aEntities[i] = nil;
	}
	for (uint16 i = 0; i < entities; i++) {
		if (aEntities[i] == pEntity || !aEntities[i])
			continue;
		CEntity* pFound = aEntities[i];
		int cols;
		if (EntityColModel(pEntity)->numLines <= 0)
			cols = CollisionModel_ProcessColModels(MAT(pEntity)->f, EntityColModel(pEntity),
				MAT(pFound)->f, EntityColModel(pFound), aTempColPoints, nil, nil, &Collision_ms_colModelCache);
		else {
			float lines[4];
			lines[0] = lines[1] = lines[2] = lines[3] = 1.0f;
			CColPoint tmp[4];
			cols = CollisionModel_ProcessColModels(MAT(pEntity)->f, EntityColModel(pEntity),
				MAT(pFound)->f, EntityColModel(pFound), aTempColPoints, tmp, lines, &Collision_ms_colModelCache);
		}
		if (cols <= 0)
			continue;
		switch (ENT(pFound)->m_type) {
		case ENTITY_TYPE_VEHICLE:
		{
			printf("Will try to delete a vehicle where a mission entity should be\n");
			CVehicle* pVehicle = (CVehicle*)pFound;
			if (VEH(pVehicle)->bIsLocked || !VehicleLogic_CanBeDeleted(VEH(pVehicle)))
				break;
			if (VEH(pVehicle)->pDriver) {
				Population_RemovePed(VEH(pVehicle)->pDriver);
				VEH(pVehicle)->pDriver = nil;
			}
			for (int i = 0; i < VEH(pVehicle)->m_nNumMaxPassengers; i++) {
				if (VEH(pVehicle)->pPassengers[i]) {
					Population_RemovePed(VEH(pVehicle)->pPassengers[i]);
					VEH(pVehicle)->pPassengers[i] = 0;
					VEH(pVehicle)->m_nNumPassengers--;
				}
			}
			CarCtrl_RemoveFromInterestingVehicleList(pVehicle);
			World_Remove((CEntity*)pVehicle);
//+ rouz edit (ChatGPT)
			// Destroy and release the displaced vehicle without invoking C++ delete.
			Entity_DestructEntity((CEntity*)pVehicle);
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CPool_Delete(Pools_GetVehiclePool(), pVehicle);
			//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
			break;
		}
		case ENTITY_TYPE_PED:
		{
			CPed* pPed = (CPed*)pFound;
			if (Ped_IsPlayer((CEntity*)pPed) || !PedLogic_CanBeDeleted(PED(pPed)))
				break;
			Population_RemovePed(pPed);
			printf("Deleted a ped where a mission entity should be\n");
			break;
		}
		default: break;
		}
	}
}

void TheScripts_HighlightImportantArea(uint32 id, float x1, float y1, float x2, float y2, float z)
{
	float infX, infY, supX, supY;
	// Delegate the bounds of the area to the C implementation
	ScriptArea_OrderedBounds(x1, y1, x2, y2, &infX, &supX, &infY, &supY);
	CVector center;
	center.x = (infX + supX) / 2;
	center.y = (infY + supY) / 2;
	center.z = (z <= MAP_Z_LOW_LIMIT) ? World_FindGroundZForCoord(center.x, center.y) : z;
	Shadows_RenderIndicatorShadow(id, 2, gpGoalTex, &center, supX - center.x, 0.0f, 0.0f, center.y - supY, 0);
}

void TheScripts_HighlightImportantAngledArea(uint32 id, float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, float z)
{
	float infX, infY, supX, supY, X, Y;
	// Delegate the bounds of the angled area to the C implementation
	ScriptArea_AngledBounds(x1, y1, x2, y2, x3, y3, x4, y4, &infX, &supX, &infY, &supY);
	CVector center;
	center.x = (infX + supX) / 2;
	center.y = (infY + supY) / 2;
	center.z = (z <= MAP_Z_LOW_LIMIT) ? World_FindGroundZForCoord(center.x, center.y) : z;
	Shadows_RenderIndicatorShadow(id, 2, gpGoalTex, &center, supX - center.x, 0.0f, 0.0f, center.y - supY, 0);
}

#ifdef GTA_SCRIPT_COLLECTIVE
int TheScripts_AddPedsInVehicleToCollective(int index)
{
	int colIndex = TheScripts_NextFreeCollectiveIndex;
	TheScripts_AdvanceCollectiveIndex();
	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), index));
	//- rouz edit (ChatGPT)
	script_assert(pVehicle);
	CPed* pDriver = VEH(pVehicle)->pDriver;
	if (pDriver && !Ped_IsPlayer((CEntity*)pDriver) && pDriver->CharCreatedBy != MISSION_CHAR && pDriver->m_nPedType != PEDTYPE_COP) {
		int index = TheScripts_FindFreeSlotInCollectiveArray();
		if (index > -1) {
			CollectiveArray[index].colIndex = colIndex;
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CollectiveArray[index].pedIndex = CPool_GetIndex(Pools_GetPedPool(), pDriver);
			//- rouz edit (ChatGPT)
		}
	}
	for (int i = 0; i < VEH(pVehicle)->m_nNumMaxPassengers; i++) {
		CPed* pPassenger = VEH(pVehicle)->pPassengers[i];
		if (pPassenger && !Ped_IsPlayer((CEntity*)pPassenger) && pPassenger->CharCreatedBy != MISSION_CHAR && pPassenger->m_nPedType != PEDTYPE_COP) {
			int index = TheScripts_FindFreeSlotInCollectiveArray();
			if (index > -1) {
				CollectiveArray[index].colIndex = colIndex;
				//+ rouz edit (ChatGPT)
				// Access raw storage through the C store or pool API
				CollectiveArray[index].pedIndex = CPool_GetIndex(Pools_GetPedPool(), pPassenger);
				//- rouz edit (ChatGPT)
			}
		}
	}
	return colIndex;
}

int TheScripts_AddPedsInAreaToCollective(float x, float y, float z, float radius)
{
	int16 numFound;
	CEntity* pEntities[64];
	int colIndex = TheScripts_NextFreeCollectiveIndex;
	TheScripts_AdvanceCollectiveIndex();
	World_FindObjectsInRange(CVector(x, y, z), radius, true, &numFound, 64, pEntities, false, true, true, false, false);
	for (int16 i = 0; i < numFound; i++) {
		if (ENT(pEntities[i])->m_type == ENTITY_TYPE_PED) {
			CPed* pPed = (CPed*)pEntities[i];
			if (pPed && !Ped_IsPlayer((CEntity*)pPed) && PED(pPed)->CharCreatedBy != MISSION_CHAR && PED(pPed)->m_nPedType != PEDTYPE_COP) {
				int index = TheScripts_FindFreeSlotInCollectiveArray();
				if (index > -1) {
					CollectiveArray[index].colIndex = colIndex;
					//+ rouz edit (ChatGPT)
					// Access raw storage through the C store or pool API
					CollectiveArray[index].pedIndex = CPool_GetIndex(Pools_GetPedPool(), pPed);
					//- rouz edit (ChatGPT)
				}
			}
		}
		else if (ENT(pEntities[i])->m_type == ENTITY_TYPE_VEHICLE) {
			CVehicle* pVehicle = (CVehicle*)pEntities[i];
			CPed* pDriver = VEH(pVehicle)->pDriver;
			if (pDriver && !Ped_IsPlayer((CEntity*)pDriver) && pDriver->CharCreatedBy != MISSION_CHAR && pDriver->m_nPedType != PEDTYPE_COP) {
				int index = TheScripts_FindFreeSlotInCollectiveArray();
				if (index > -1) {
					CollectiveArray[index].colIndex = colIndex;
					//+ rouz edit (ChatGPT)
					// Access raw storage through the C store or pool API
					CollectiveArray[index].pedIndex = CPool_GetIndex(Pools_GetPedPool(), pDriver);
					//- rouz edit (ChatGPT)
				}
			}
			for (int i = 0; i < VEH(pVehicle)->m_nNumMaxPassengers; i++) {
				CPed* pPassenger = VEH(pVehicle)->pPassengers[i];
				if (pPassenger && !Ped_IsPlayer((CEntity*)pPassenger) && pPassenger->CharCreatedBy != MISSION_CHAR && pPassenger->m_nPedType != PEDTYPE_COP) {
					int index = TheScripts_FindFreeSlotInCollectiveArray();
					if (index > -1) {
						CollectiveArray[index].colIndex = colIndex;
						//+ rouz edit (ChatGPT)
						// Access raw storage through the C store or pool API
						CollectiveArray[index].pedIndex = CPool_GetIndex(Pools_GetPedPool(), pPassenger);
						//- rouz edit (ChatGPT)
					}
				}
			}
		}
	}
	return colIndex;
}

int TheScripts_FindFreeSlotInCollectiveArray()
{
	for (int i = 0; i < MAX_NUM_COLLECTIVES; i++) {
		if (CollectiveArray[i].colIndex == -1)
			return i;
	}
	return -1;
}

void TheScripts_SetObjectiveForAllPedsInCollective(int colIndex, eObjective objective, int16 p1, int16 p2)
{
	for (int i = 0; i < MAX_NUM_COLLECTIVES; i++) {
		if (CollectiveArray[i].colIndex == colIndex) {
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), CollectiveArray[i].pedIndex));
			//- rouz edit (ChatGPT)
			if (pPed == nil) {
				CollectiveArray[i].colIndex = -1;
				CollectiveArray[i].pedIndex = 0;
			}
			else {
				PED(pPed)->bScriptObjectiveCompleted = false;
				pPed->SetObjective(objective, p1, p2);
			}
		}
	}
}

void TheScripts_SetObjectiveForAllPedsInCollective(int colIndex, eObjective objective, CVector p1, float p2)
{
	for (int i = 0; i < MAX_NUM_COLLECTIVES; i++) {
		if (CollectiveArray[i].colIndex == colIndex) {
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), CollectiveArray[i].pedIndex));
			//- rouz edit (ChatGPT)
			if (pPed == nil) {
				CollectiveArray[i].colIndex = -1;
				CollectiveArray[i].pedIndex = 0;
			}
			else {
				PED(pPed)->bScriptObjectiveCompleted = false;
				pPed->SetObjective(objective, p1, p2);
			}
		}
	}
}

void TheScripts_SetObjectiveForAllPedsInCollective(int colIndex, eObjective objective, CVector p1)
{
	for (int i = 0; i < MAX_NUM_COLLECTIVES; i++) {
		if (CollectiveArray[i].colIndex == colIndex) {
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), CollectiveArray[i].pedIndex));
			//- rouz edit (ChatGPT)
			if (pPed == nil) {
				CollectiveArray[i].colIndex = -1;
				CollectiveArray[i].pedIndex = 0;
			}
			else {
				PED(pPed)->bScriptObjectiveCompleted = false;
				Ped_SetObjectiveEntity(pPed, objective, p1);
			}
		}
	}
}

void TheScripts_SetObjectiveForAllPedsInCollective(int colIndex, eObjective objective, void* p1)
{
	for (int i = 0; i < MAX_NUM_COLLECTIVES; i++) {
		if (CollectiveArray[i].colIndex == colIndex) {
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), CollectiveArray[i].pedIndex));
			//- rouz edit (ChatGPT)
			if (pPed == nil) {
				CollectiveArray[i].colIndex = -1;
				CollectiveArray[i].pedIndex = 0;
			}
			else {
				PED(pPed)->bScriptObjectiveCompleted = false;
				Ped_SetObjectiveEntity(pPed, objective, p1);
			}
		}
	}
}

void TheScripts_SetObjectiveForAllPedsInCollective(int colIndex, eObjective objective)
{
	for (int i = 0; i < MAX_NUM_COLLECTIVES; i++) {
		if (CollectiveArray[i].colIndex == colIndex) {
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), CollectiveArray[i].pedIndex));
			//- rouz edit (ChatGPT)
			if (pPed == nil) {
				CollectiveArray[i].colIndex = -1;
				CollectiveArray[i].pedIndex = 0;
			}
			else {
				PED(pPed)->bScriptObjectiveCompleted = false;
				Ped_SetObjective(pPed, objective);
			}
		}
	}
}
#endif //GTA_SCRIPT_COLLECTIVE

bool TheScripts_IsPedStopped(CPed* pPed)
{
	if ((PED(pPed)->bInVehicle && PED(pPed)->m_pMyVehicle))
		return TheScripts_IsVehicleStopped(PED(pPed)->m_pMyVehicle);
	return (PED(pPed)->m_nMoveState == PEDMOVE_NONE || PED(pPed)->m_nMoveState == PEDMOVE_STILL) &&
		!PED(pPed)->bIsInTheAir && !PED(pPed)->bIsLanding && PED(pPed)->bIsStanding && PED(pPed)->m_vecAnimMoveDelta.x == 0.0f && PED(pPed)->m_vecAnimMoveDelta.y == 0.0f;
}

bool TheScripts_IsPlayerStopped(CPlayerInfo* pPlayer)
{
	CPed* pPed = (CPed*)pPlayer->m_pPed;
	if ((PED(pPed)->bInVehicle && PED(pPed)->m_pMyVehicle))
		return TheScripts_IsVehicleStopped(PED(pPed)->m_pMyVehicle);
	if (RpAnimBlendClumpGetAssociation((RpClump*)ENT(pPed)->m_rwObject, ANIM_STD_RUNSTOP1) ||
		RpAnimBlendClumpGetAssociation((RpClump*)ENT(pPed)->m_rwObject, ANIM_STD_RUNSTOP2) ||
		RpAnimBlendClumpGetAssociation((RpClump*)ENT(pPed)->m_rwObject, ANIM_STD_JUMP_LAUNCH) ||
		RpAnimBlendClumpGetAssociation((RpClump*)ENT(pPed)->m_rwObject, ANIM_STD_JUMP_GLIDE))
		return false;
	return (PED(pPed)->m_nMoveState == PEDMOVE_NONE || PED(pPed)->m_nMoveState == PEDMOVE_STILL) &&
		!PED(pPed)->bIsInTheAir && !PED(pPed)->bIsLanding && PED(pPed)->bIsStanding && PED(pPed)->m_vecAnimMoveDelta.x == 0.0f && PED(pPed)->m_vecAnimMoveDelta.y == 0.0f;
}

bool TheScripts_IsVehicleStopped(CVehicle* pVehicle)
{
	return 0.01f * (*Timer_GetTimeStep()) >= PHYS(pVehicle)->m_fDistanceTravelled;
}

void TheScripts_RemoveThisPed(CPed* pPed)
{
	if (pPed) {
		bool bWasMissionPed = PED(pPed)->CharCreatedBy == MISSION_CHAR;
		if ((PED(pPed)->bInVehicle && PED(pPed)->m_pMyVehicle) && PED(pPed)->m_pMyVehicle) {
			if (VEH(PED(pPed)->m_pMyVehicle)->pDriver == pPed) {
				Vehicle_RemoveDriver(PED(pPed)->m_pMyVehicle);
				ENTSTATUS(PED(pPed)->m_pMyVehicle, STATUS_ABANDONED);
				if (VEH(PED(pPed)->m_pMyVehicle)->m_nDoorLock == CARLOCK_LOCKED_INITIALLY)
					VEH(PED(pPed)->m_pMyVehicle)->m_nDoorLock = CARLOCK_UNLOCKED;
				if (PED(pPed)->m_nPedType == PEDTYPE_COP && Vehicle_IsLawEnforcementVehicle(PED(pPed)->m_pMyVehicle)) {
					// The law enforcer flag is a bit field so it goes through a temporary
					bool isLawEnforcer = VEH(PED(pPed)->m_pMyVehicle)->bIsLawEnforcer;
					Vehicle_ChangeLawEnforcerState(&isLawEnforcer, &CarCtrl_NumLawEnforcerCars, false);
					VEH(PED(pPed)->m_pMyVehicle)->bIsLawEnforcer = isLawEnforcer;
				}
			}
			else {
				Vehicle_RemovePassenger(PED(pPed)->m_pMyVehicle, pPed);
			}
		}
		World_RemoveReferencesToDeletedObject((CEntity*)pPed);
//+ rouz edit (ChatGPT)
		// Destroy and release the scripted ped without invoking C++ delete.
		Entity_DestructEntity((CEntity*)pPed);
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CPool_Delete(Pools_GetPedPool(), pPed);
		//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
		if (bWasMissionPed)
			--Population_nTotalMissionPeds; // rouz edit (ChatGPT)
	}
}

void TheScripts_CleanUpThisPed(CPed* pPed)
{
	if (!pPed)
		return;
	if (PED(pPed)->CharCreatedBy != MISSION_CHAR)
		return;
	PED(pPed)->CharCreatedBy = RANDOM_CHAR;
	if (PED(pPed)->m_nPedType == PEDTYPE_PROSTITUTE)
		PED(pPed)->m_objectiveTimer = (*Timer_GetTimeInMilliseconds()) + 30000;
	if ((PED(pPed)->bInVehicle && PED(pPed)->m_pMyVehicle)) {
		if (VEH(PED(pPed)->m_pMyVehicle)->pDriver == pPed) {
			if (VEH(PED(pPed)->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_CAR) {
				CarCtrl_JoinCarWithRoadSystem(PED(pPed)->m_pMyVehicle);
				VEH(PED(pPed)->m_pMyVehicle)->AutoPilot.m_nCarMission = MISSION_CRUISE;
			}
		}
		else {
			if (VEH(PED(pPed)->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_CAR) {
				Ped_SetObjectiveEntity(pPed, OBJECTIVE_LEAVE_CAR, PED(pPed)->m_pMyVehicle);
				PED(pPed)->bWanderPathAfterExitingCar = true;
			}
		}
	}
	bool flees = false;
	PedState state;
	eMoveState ms;
	if (PED(pPed)->m_nPedState == PED_FLEE_ENTITY || PED(pPed)->m_nPedState == PED_FLEE_POS) {
		ms = PED(pPed)->m_nMoveState;
		state = PED(pPed)->m_nPedState;
		flees = true;
	}
	Ped_ClearObjective(pPed);
	PED(pPed)->bRespondsToThreats = true;
	PED(pPed)->bScriptObjectiveCompleted = false;
	PED(pPed)->bKindaStayInSamePlace = false;
	Ped_ClearLeader(pPed);
	if (Ped_IsPedInControl((CEntity*)pPed))
		Ped_SetWanderPath(pPed, General_GetRandomNumber() & 7);
	if (flees) {
		Ped_SetPedState((CEntity*)pPed, state);
		Ped_SetMoveState((CEntity*)pPed, ms);
	}
	--Population_nTotalMissionPeds; // rouz edit (ChatGPT)
}

void TheScripts_CleanUpThisVehicle(CVehicle* pVehicle)
{
	if (!pVehicle)
		return;
	if (VEH(pVehicle)->VehicleCreatedBy != MISSION_VEHICLE)
		return;
	VEH(pVehicle)->bIsLocked = false;
	CarCtrl_RemoveFromInterestingVehicleList(pVehicle);
	VEH(pVehicle)->VehicleCreatedBy = RANDOM_VEHICLE;
	++CarCtrl_NumRandomCars;
	--CarCtrl_NumMissionCars;
}

void TheScripts_CleanUpThisObject(CObject* pObject)
{
	if (!pObject)
		return;
	if (Object_GetState(pObject)->ObjectCreatedBy != MISSION_OBJECT)
		return;
	Object_GetState(pObject)->ObjectCreatedBy = TEMP_OBJECT;
	Object_GetState(pObject)->m_nEndOfLifeTime = (*Timer_GetTimeInMilliseconds()) + 20000000;
	Object_GetState(pObject)->m_nRefModelIndex = -1;
	Object_GetState(pObject)->bUseVehicleColours = false;
	++Object_nNoTempObjects;
}

void TheScripts_ReadObjectNamesFromScript()
{
	int32 varSpace = TheScripts_GetSizeOfVariableSpace();
	uint32 ip = varSpace + 8;
	TheScripts_NumberOfUsedObjects = TheScripts_Read2BytesFromScript(&ip);
	ip += 2;
	for (uint16 i = 0; i < TheScripts_NumberOfUsedObjects; i++) {
		for (int j = 0; j < USED_OBJECT_NAME_LENGTH; j++)
			TheScripts_UsedObjectArray[i].name[j] = TheScripts_ScriptSpace[ip++];
		TheScripts_UsedObjectArray[i].index = 0;
	}
}

void TheScripts_UpdateObjectIndices()
{
	char name[USED_OBJECT_NAME_LENGTH];
	char error[112];
	for (int i = 1; i < TheScripts_NumberOfUsedObjects; i++) {
		bool found = false;
		for (int j = 0; j < MODELINFOSIZE && !found; j++) {
			CBaseModelInfoData* pModel = ((CBaseModelInfoData*)ModelRegistry_Get(j)); // rouz edit (ChatGPT)
			if (!pModel)
				continue;
			strcpy(name, pModel->m_name);
#ifdef FIX_BUGS
			for (int k = 0; k < USED_OBJECT_NAME_LENGTH && name[k]; k++)
#else
			for (int k = 0; k < USED_OBJECT_NAME_LENGTH; k++)
#endif
				name[k] = toupper(name[k]);
			if (strcmp(name, TheScripts_UsedObjectArray[i].name) == 0) {
				found = true;
				TheScripts_UsedObjectArray[i].index = j;
			}
		}
		if (!found) {
			sprintf(error, "CTheScripts::UpdateObjectIndices - Couldn't find %s", TheScripts_UsedObjectArray[i].name);
			debug("%s\n", error);
		}
	}
}

void TheScripts_ReadMultiScriptFileOffsetsFromScript()
{
	int32 varSpace = TheScripts_GetSizeOfVariableSpace();
	uint32 ip = varSpace + 3;
	int32 objectSize = TheScripts_Read4BytesFromScript(&ip);
	ip = objectSize + 8;
	TheScripts_MainScriptSize = TheScripts_Read4BytesFromScript(&ip);
	TheScripts_LargestMissionScriptSize = TheScripts_Read4BytesFromScript(&ip);
	TheScripts_NumberOfMissionScripts = TheScripts_Read2BytesFromScript(&ip);
	TheScripts_NumberOfExclusiveMissionScripts = TheScripts_Read2BytesFromScript(&ip);
	for (int i = 0; i < TheScripts_NumberOfMissionScripts; i++) {
		TheScripts_MultiScriptArray[i] = TheScripts_Read4BytesFromScript(&ip);
	}
}

//- rouz edit (Claude)
