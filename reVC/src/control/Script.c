//+ rouz edit (Claude)
// The script engine core and its first commands, in C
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

#include "ScriptBytecode.h"
#include "DoubleList.h"
#include "AudioManager.h"
#include "Boat.h"
#include "CopPed.h"
#include "Debug.h"
#include "EmergencyPed.h"
#include "FileMgr.h"
#ifdef MISSION_REPLAY
#include "GenericGameStorage.h"
#endif
#include "HandlingMgr.h"
#include "Remote.h"
#include "Replay.h"
#include "Ropes.h"
#include "ColStore.h"
#include "Fluff.h"
#include "MBlur.h"
#include "RoadBlocks.h"
#include "Timecycle.h"
#ifdef USE_ADVANCED_SCRIPT_DEBUG_OUTPUT
#include <stdarg.h>
#endif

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

// The C view of the running script's fields
#define SCR ((CRunningScriptData*)self)
#define ENTSTATUS(e, s) (ENT(e)->m_status = (s))

#define CollectParameters(ip, n) RunningScript_CollectParameters(self, ip, n)
#define StoreParameters(ip, n) RunningScript_StoreParameters(self, ip, n)
#define UpdateCompareFlag(f) RunningScript_UpdateCompareFlag(self, f)
#define CollectNextParameterWithoutIncreasingPC(ip) RunningScript_CollectNextParameterWithoutIncreasingPC(self, ip)
#define GetPointerToScriptVariable(ip, type) RunningScript_GetPointerToScriptVariable(self, ip, type)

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

// Makes a vector
static CVector
Vec3(float x, float y, float z)
{
	CVector r = { x, y, z };
	return r;
}

// Whether an entity lies within a 2D area, as CPlaceable::IsWithinArea
static bool
IsWithinArea2D(void *e, float x1, float y1, float x2, float y2)
{
	return Placeable_IsWithinArea2D(Entity_GetPlaceable((CEntity*)e), x1, y1, x2, y2);
}

// Whether an entity lies within a 3D area, as CPlaceable::IsWithinArea
static bool
IsWithinArea3D(void *e, float x1, float y1, float z1, float x2, float y2, float z2)
{
	return Placeable_IsWithinArea3D(Entity_GetPlaceable((CEntity*)e), x1, y1, z1, x2, y2, z2);
}

// Whether the collision around a position has loaded, as CColStore::HasCollisionLoaded
static bool
ColLoadedAt(CVector pos)
{
	return ColStore_HasCollisionLoadedP((CVector2D*)&pos);
}

// The position a ped takes in its formation, as CPed::GetFormationPosition
static CVector
FormationPos(void *ped)
{
	CVector pos;
	Ped_GetFormationPosition((CPed*)ped, &pos);
	return pos;
}

// Whether the line between two points is clear, as CWorld::GetIsLineOfSightClear
static bool
LosClear(CVector a, CVector b, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough)
{
	return World_GetIsLineOfSightClearP(&a, &b, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, false);
}

// The position of the player, as FindPlayerCoors
static CVector
PlayerCoors(void)
{
	CVector v;
	PlayerInfo_GetPlayerCoors(&v);
	return v;
}

// Sets the world position of an entity
static void
SetEntityPos(void *e, CVector pos)
{
	CMatrix *m = MAT(e);
	m->px = pos.x;
	m->py = pos.y;
	m->pz = pos.z;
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

// Functions of the cleanup and car check lists, defined below
static void MissionCleanup_Init(CMissionCleanup *self);
static cleanup_entity_struct *MissionCleanup_FindFree(CMissionCleanup *self);
static void MissionCleanup_AddEntityToList(CMissionCleanup *self, int32 id, uint8 type);
static void MissionCleanup_RemoveEntityFromList(CMissionCleanup *self, int32 id, uint8 type);
static void MissionCleanup_Process(CMissionCleanup *self);
static void MissionCleanup_CheckIfCollisionHasLoadedForMissionObjects(CMissionCleanup *self);
static void UpsideDownCarCheck_Init(CUpsideDownCarCheck *self);
static bool UpsideDownCarCheck_IsCarUpsideDown(CUpsideDownCarCheck *self, CVehicle *pVehicle);
static bool UpsideDownCarCheck_IsCarUpsideDownId(CUpsideDownCarCheck *self, int32 id);
static void UpsideDownCarCheck_UpdateTimers(CUpsideDownCarCheck *self);
static bool UpsideDownCarCheck_AreAnyCarsUpsideDown(CUpsideDownCarCheck *self);
static void UpsideDownCarCheck_AddCarToCheck(CUpsideDownCarCheck *self, int32 id);
static void UpsideDownCarCheck_RemoveCarFromCheck(CUpsideDownCarCheck *self, int32 id);
static bool UpsideDownCarCheck_HasCarBeenUpsideDownForAWhile(CUpsideDownCarCheck *self, int32 id);
static void StuckCarData_Reset(stuck_car_data *self);
static void StuckCarCheck_Init(CStuckCarCheck *self);
static void StuckCarCheck_Process(CStuckCarCheck *self);
static void StuckCarCheck_AddCarToCheck(CStuckCarCheck *self, int32 id, float radius, uint32 time);
static void StuckCarCheck_RemoveCarFromCheck(CStuckCarCheck *self, int32 id);
static bool StuckCarCheck_HasCarBeenStuckForAWhile(CStuckCarCheck *self, int32 id);

// Functions of the running script, defined below
void RunningScript_Init(CRunningScript *self);
void RunningScript_Process(CRunningScript *self);
int8 RunningScript_ProcessCommands0To99(CRunningScript *self, int32 command);
int8 RunningScript_ProcessCommands100To199(CRunningScript *self, int32 command);
int8 RunningScript_ProcessCommands200To299(CRunningScript *self, int32 command);

// Advances the two timer variables of a script, as CRunningScript::UpdateTimers
static void
RunningScript_UpdateTimers(CRunningScript *self, float timeStep)
{
	SCR->m_anLocalVariables[NUM_LOCAL_VARS] += timeStep;
	SCR->m_anLocalVariables[NUM_LOCAL_VARS + 1] += timeStep;
}

// Sets an intro text line back to its default style, as intro_text_line::Reset
static void
IntroTextLine_Reset(intro_text_line *l)
{
	l->m_fScaleX = 0.48f;
	l->m_fScaleY = 1.12f;
	l->m_sColor = RGBA_Make(225, 225, 225, 255);
	l->m_bJustify = false;
	l->m_bRightJustify = false;
	l->m_bCentered = false;
	l->m_bBackground = false;
	l->m_bBackgroundOnly = false;
	l->m_fWrapX = 182.0f;
	l->m_fCenterSize = DEFAULT_SCREEN_WIDTH;
	l->m_sBackgroundColor = RGBA_Make(128, 128, 128, 128);
	l->m_bTextProportional = true;
	l->m_bTextBeforeFade = false;
	l->m_nFont = FONT_STANDARD;
	l->m_fAtX = 0.0f;
	l->m_fAtY = 0.0f;
	memset(&l->m_Text, 0, sizeof(l->m_Text));
}
//- rouz edit (Claude)

uint8 TheScripts_ScriptSpace[SIZE_SCRIPT_SPACE];
CRunningScript TheScripts_ScriptsArray[MAX_NUM_SCRIPTS];
intro_text_line TheScripts_IntroTextLines[MAX_NUM_INTRO_TEXT_LINES];
intro_script_rectangle TheScripts_IntroRectangles[MAX_NUM_INTRO_RECTANGLES];
Sprite2d TheScripts_ScriptSprites[MAX_NUM_SCRIPT_SRPITES];
static void Sprite2d_Exit_CTheScripts_ScriptSprites(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(TheScripts_ScriptSprites,(size_t)(MAX_NUM_SCRIPT_SRPITES));
}
static int Sprite2d_Start_CTheScripts_ScriptSprites(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(TheScripts_ScriptSprites,(size_t)(MAX_NUM_SCRIPT_SRPITES));atexit(Sprite2d_Exit_CTheScripts_ScriptSprites);return 0;
}
//+ rouz edit (Claude)
// Run the sprite array start at load, as the former static initialiser
#ifdef _MSC_VER
static void __cdecl Script_StartAtLoad(void) { Sprite2d_Start_CTheScripts_ScriptSprites(); }
#pragma section(".CRT$XCU", read)
__declspec(allocate(".CRT$XCU")) static void (__cdecl *Script_StartAtLoadPtr)(void) = Script_StartAtLoad;
#else
__attribute__((constructor)) static void Script_StartAtLoad(void) { Sprite2d_Start_CTheScripts_ScriptSprites(); }
#endif
//- rouz edit (Claude)
script_sphere_struct TheScripts_ScriptSphereArray[MAX_NUM_SCRIPT_SPHERES];
tUsedObject TheScripts_UsedObjectArray[MAX_NUM_USED_OBJECTS];
int32 TheScripts_MultiScriptArray[MAX_NUM_MISSION_SCRIPTS];
tBuildingSwap TheScripts_BuildingSwapArray[MAX_NUM_BUILDING_SWAPS];
CEntity* TheScripts_InvisibilitySettingArray[MAX_NUM_INVISIBILITY_SETTINGS];
CStoredLine TheScripts_aStoredLines[MAX_NUM_STORED_LINES];
bool TheScripts_DbgFlag;
uint32 TheScripts_OnAMissionFlag;
int32 TheScripts_StoreVehicleIndex;
bool TheScripts_StoreVehicleWasRandom;
CRunningScript *TheScripts_pIdleScripts;
CRunningScript *TheScripts_pActiveScripts;
int32 TheScripts_NextFreeCollectiveIndex;
int32 TheScripts_LastRandomPedId;
uint16 TheScripts_NumberOfUsedObjects;
bool TheScripts_bAlreadyRunningAMissionScript;
bool TheScripts_bUsingAMultiScriptFile;
uint16 TheScripts_NumberOfMissionScripts;
uint32 TheScripts_LargestMissionScriptSize;
uint32 TheScripts_MainScriptSize;
uint8 TheScripts_FailCurrentMission;
uint16 TheScripts_NumScriptDebugLines;
uint16 TheScripts_NumberOfIntroRectanglesThisFrame;
uint16 TheScripts_NumberOfIntroTextLinesThisFrame;
uint8 TheScripts_UseTextCommands;
CMissionCleanup TheScripts_MissionCleanUp;

//+ rouz edit (Claude)
struct cleanup_entity_struct *
TheScripts_GetMissionCleanupEntity(int32 i)
{
	return &TheScripts_MissionCleanUp.m_sEntities[i];
}
//- rouz edit (Claude)
CUpsideDownCarCheck TheScripts_UpsideDownCars;
CStuckCarCheck TheScripts_StuckCars;
uint16 TheScripts_CommandsExecuted;
uint16 TheScripts_ScriptsUpdated;
int32 ScriptParams[32];
uint8 TheScripts_RiotIntensity;
uint32 TheScripts_LastMissionPassedTime;
uint16 TheScripts_NumberOfExclusiveMissionScripts;
bool TheScripts_bPlayerHasMetDebbieHarry;
bool TheScripts_bPlayerIsInTheStatium;
#if (defined GTA_PC && !defined GTAVC_JP_PATCH || defined GTA_XBOX || defined SUPPORT_XBOX_SCRIPT || defined GTA_MOBILE || defined SUPPORT_MOBILE_SCRIPT)
int16 TheScripts_CardStack[CARDS_IN_DECK * MAX_DECKS];
int16 TheScripts_CardStackPosition;
#endif

#ifdef MISSION_REPLAY

static const char* nonMissionScripts[] = {
	"copcar",
	"ambulan",
	"taxi",
	"firetru",
	"rampage",
	"t4x4_1",
	"t4x4_2",
	"t4x4_3",
	"rc1",
	"rc2",
	"rc3",
	"rc4",
	"hj",
	"usj",
	"mayhem",
	"range",
	"race",
	"pizza",
	"rcheli",
	"rcplne1",
	"rcrace1",
	"cokerun",
	"buypro1",
	"carbuy1",
	"buypro2",
	"icecut",
	"icecre1",
	"buypro3",
	"buypro4",
	"buypro5",
	"buypro6",
	"buypro7",
	"buypro8",
	"buypro9",
	"buypro10",
	"buypro11",
	"ovalrng",
	"mm",
	"kickst",
	"heli1sc",
	"heli2sc",
	"heli3sc",
	"heli4sc",
	"carpark_1",
	"bmx_1",
	"bmx_2"
};

static const char* MissionScripts[] = {
	"LAWYER1",
	"LAWYER2",
	"LAWYER3",
	"LAWYER4",
	"GENERL1",
	"COL2",
	"GENERL3",
	"COL_4",
	"COL_5",
	"baron1",
	"baron2",
	"baron3",
	"baron4",
	"kent1",
	"baron5",
	"serg1",
	"serg2",
	"serg3",
	"bankjo1",
	"bankjo2",
	"bankjo3",
	"bankjo4",
	"phil1",
	"phil2",
	"porno1",
	"porno2",
	"porno3",
	"porno4",
	"protec1",
	"protec2",
	"protec3",
	"count1",
	"count2",
	"CAP_1",
	"FIN_1",
	"bike1",
	"bike2",
	"bike3",
	"rockb1",
	"rockb2",
	"rockb3",
	"cuban1",
	"cuban2",
	"cuban3",
	"cuban4",
	"hait1",
	"hait2",
	"hait3",
	"assin1",
	"assin2",
	"assin3",
	"assin4",
	"assin5",
	"taxwar1",
	"taxwar2",
	"taxwar3"
};

int AllowMissionReplay;
uint32 NextMissionDelay;
uint32 MissionStartTime;
uint32 WaitForMissionActivate;
uint32 WaitForSave;
float oldTargetX;
float oldTargetY;
int missionRetryScriptIndex;
bool doingMissionRetry;
bool gbTryingPorn4Again;
int IsInAmmunation;
int MissionSkipLevel;

#ifdef USE_MISSION_REPLAY_OVERRIDE_FOR_NON_MOBILE_SCRIPT
bool UsingMobileScript;
bool AlreadySavedGame;
#endif

#endif

void MissionCleanup_Init(CMissionCleanup *self)
{
	self->m_nCount = 0;
	for (int i = 0; i < MAX_CLEANUP; i++){
		self->m_sEntities[i].type = CLEANUP_UNUSED;
		self->m_sEntities[i].id = 0;
	}
}

cleanup_entity_struct* MissionCleanup_FindFree(CMissionCleanup *self)
{
	for (int i = 0; i < MAX_CLEANUP; i++){
		if (self->m_sEntities[i].type == CLEANUP_UNUSED)
			return &self->m_sEntities[i];
	}
	script_assert(0);
	return nil;
}

void MissionCleanup_AddEntityToList(CMissionCleanup *self, int32 id, uint8 type)
{
	cleanup_entity_struct* pNew = MissionCleanup_FindFree(self);
	if (!pNew)
		return;
	pNew->id = id;
	pNew->type = type;
	self->m_nCount++;
}

void MissionCleanup_RemoveEntityFromList(CMissionCleanup *self, int32 id, uint8 type)
{
	for (int i = 0; i < MAX_CLEANUP; i++){
		if (self->m_sEntities[i].type == type && self->m_sEntities[i].id == id){
			switch (self->m_sEntities[i].type) {
			case CLEANUP_CAR:
			{
								// Access raw storage through the C store or pool API
				CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), self->m_sEntities[i].id));
								if (pVehicle) {
					if (ENT(pVehicle)->bIsStaticWaitingForCollision) {
						ENT(pVehicle)->bIsStaticWaitingForCollision = false;
						if (!Entity_GetIsStatic(ENT(pVehicle)))
							Physical_AddToMovingListImpl((CEntity*)pVehicle);
					}
				}
				break;
			}
			case CLEANUP_CHAR:
			{
								// Access raw storage through the C store or pool API
				CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), self->m_sEntities[i].id));
								if (pPed) {
					if (ENT(pPed)->bIsStaticWaitingForCollision) {
						ENT(pPed)->bIsStaticWaitingForCollision = false;
						if (!Entity_GetIsStatic(ENT(pPed)))
							Physical_AddToMovingListImpl((CEntity*)pPed);
					}
				}
				break;
			}
			case CLEANUP_OBJECT:
			{
								// Access raw storage through the C store or pool API
				CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), self->m_sEntities[i].id));
								if (pObject) {
					if (ENT(pObject)->bIsStaticWaitingForCollision) {
						ENT(pObject)->bIsStaticWaitingForCollision = false;
						if (!Entity_GetIsStatic(ENT(pObject)))
							Physical_AddToMovingListImpl((CEntity*)pObject);
					}
				}
				break;
			}
			default:
				break;
			}
			self->m_sEntities[i].id = 0;
			self->m_sEntities[i].type = CLEANUP_UNUSED;
			self->m_nCount--;
		}
	}
}

void MissionCleanup_CheckIfCollisionHasLoadedForMissionObjects(CMissionCleanup *self)
{
	for (int i = 0; i < MAX_CLEANUP; i++) {
		switch (self->m_sEntities[i].type) {
		case CLEANUP_CAR:
		{
						// Access raw storage through the C store or pool API
			CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), self->m_sEntities[i].id));
						if (pVehicle) {
				if (ENT(pVehicle)->bIsStaticWaitingForCollision) {
					if (ColLoadedAt(EntityPos(pVehicle))) {
						ENT(pVehicle)->bIsStaticWaitingForCollision = false;
							if (!Entity_GetIsStatic(ENT(pVehicle)))
								Physical_AddToMovingListImpl((CEntity*)pVehicle);
					}
				}
			}
			break;
		}
		case CLEANUP_CHAR:
		{
						// Access raw storage through the C store or pool API
			CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), self->m_sEntities[i].id));
						if (pPed) {
				if (ENT(pPed)->bIsStaticWaitingForCollision) {
					if (ColLoadedAt(EntityPos(pPed))) {
						ENT(pPed)->bIsStaticWaitingForCollision = false;
						if (!Entity_GetIsStatic(ENT(pPed)))
							Physical_AddToMovingListImpl((CEntity*)pPed);
					}
				}
			}
			break;
		}
		case CLEANUP_OBJECT:
		{
						// Access raw storage through the C store or pool API
			CObject* pObject = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), self->m_sEntities[i].id));
						if (pObject) {
				if (ENT(pObject)->bIsStaticWaitingForCollision) {
					if (ColLoadedAt(EntityPos(pObject))) {
						ENT(pObject)->bIsStaticWaitingForCollision = false;
						if (!Entity_GetIsStatic(ENT(pObject)))
							Physical_AddToMovingListImpl((CEntity*)pObject);
					}
				}
			}
			break;
		}
		default:
			break;
		}
	}
}

void MissionCleanup_Process(CMissionCleanup *self)
{
	Population_allRandomPedsType = -1; // rouz edit (ChatGPT)
	Population_pedDensityMultiplier = 1.0f; // rouz edit (ChatGPT)
	CarCtrl_CarDensityMultiplier = 1.0f;
	*Ped_GetThreatReactionRangeMultiplierPtr() = 1;
	*Ped_GetEnterCarRangeMultiplierPtr() = 1;
	PLAYER(FindPlayerPed())->m_pWanted->m_fCrimeSensitivity = 1.0f;
	RoadBlocks_ClearScriptRoadBlocks();
	PedRoutes_Initialise();
	if (!World_Players[World_PlayerInFocus].m_pRemoteVehicle)
		Camera_Restore();
	Camera_SetWideScreenOff();
	SpecialFX_bLiftCam = false;
	SpecialFX_bVideoCam = false;
	TimeCycle_StopExtraColour(0);
	for (int i = 0; i < MISSION_AUDIO_SLOTS; i++)
		DMAudio_ClearMissionAudio(i);
	Weather_ReleaseWeather();
	for (int i = 0; i < NUM_OF_SPECIAL_CHARS; i++)
		Streaming_SetMissionDoesntRequireSpecialChar(i); // rouz edit (ChatGPT)
	for (int i = 0; i < NUM_OF_CUTSCENE_OBJECTS; i++)
		Streaming_SetMissionDoesntRequireModel(MI_CUTOBJ01 + i); // rouz edit (ChatGPT)
	Streaming_ms_disableStreaming = false;
	Hud_m_ItemToFlash = -1;
	Hud_SetHelpMessageEx(nil, false, false); // rouz edit (Claude)
	OnscreenTimer_state.m_bDisabled = false;
	TheScripts_RemoveScriptTextureDictionary();
	PLAYER(World_Players[0].m_pPed)->m_pWanted->m_bIgnoredByCops = false;
	PLAYER(World_Players[0].m_pPed)->m_pWanted->m_bIgnoredByEveryone = false;
	PlayerInfo_MakePlayerSafe(&World_Players[0], false);
	PLAYER(World_Players[0].m_pPed)->m_nFadeDrunkenness = 1;
	PLAYER(World_Players[0].m_pPed)->m_nDrunkCountdown = 0;
	Pad_SetDrunkInputDelay(Pad_GetPad(0), 0);
	World_Players[0].m_bDriveByAllowed = true;
	DMAudio_ShutUpPlayerTalking(FALSE);
	Vehicle_bDisableRemoteDetonation = false;
	Vehicle_bDisableRemoteDetonationOnContact = false;
	GameLogic_ClearShortCut();
	TheScripts_RiotIntensity = 0;
	TheScripts_StoreVehicleIndex = -1;
	TheScripts_StoreVehicleWasRandom = true;
	UpsideDownCarCheck_Init(&TheScripts_UpsideDownCars);
	StuckCarCheck_Init(&TheScripts_StuckCars);
	for (int i = 0; i < MAX_CLEANUP; i++){
		if (self->m_sEntities[i].type == CLEANUP_UNUSED)
			continue;
		switch (self->m_sEntities[i].type) {
		case CLEANUP_CAR:
		{
						// Access raw storage through the C store or pool API
			CVehicle* v = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), self->m_sEntities[i].id));
						if (v)
				TheScripts_CleanUpThisVehicle(v);
			break;
		}
		case CLEANUP_CHAR:
		{
						// Access raw storage through the C store or pool API
			CPed* p = ((CPed*)CPool_GetAt(Pools_GetPedPool(), self->m_sEntities[i].id));
						if (p)
				TheScripts_CleanUpThisPed(p);
			break;
		}
		case CLEANUP_OBJECT:
		{
						// Access raw storage through the C store or pool API
			CObject* o = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), self->m_sEntities[i].id));
						if (o)
				TheScripts_CleanUpThisObject(o);
			break;
		}
		default:
			break;
		}
		MissionCleanup_RemoveEntityFromList(self, self->m_sEntities[i].id, self->m_sEntities[i].type);
	}
#ifdef SECUROM
	if ((myrand() & 3) == 2){
		// if pirated game
		Weather_ForceHurricaneWeather();
	}
#endif
}

/* NB: CUpsideDownCarCheck is not used by actual script at all
 * It has a weird usage: AreAnyCarsUpsideDown would fail any mission
 * just like death or arrest. */

void UpsideDownCarCheck_Init(CUpsideDownCarCheck *self)
{
	for (int i = 0; i < MAX_UPSIDEDOWN_CAR_CHECKS; i++){
		self->m_sCars[i].m_nVehicleIndex = -1;
		self->m_sCars[i].m_nUpsideDownTimer = 0;
	}
}

static bool UpsideDownCarCheck_IsCarUpsideDownId(CUpsideDownCarCheck *self, int32 id)
{
		// Access raw storage through the C store or pool API
	CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), id));
		return UpsideDownCarCheck_IsCarUpsideDown(self, pVehicle);
}

static bool UpsideDownCarCheck_IsCarUpsideDown(CUpsideDownCarCheck *self, CVehicle* pVehicle)
{
	assert(pVehicle);
	// Delegate the check that the car is upside down to the C implementation
	return ScriptMath_IsUpsideDown(MAT(pVehicle)->uz,
		MOVESPEED(pVehicle).x, MOVESPEED(pVehicle).y, MOVESPEED(pVehicle).z,
		TURNSPEED(pVehicle).x, TURNSPEED(pVehicle).y, TURNSPEED(pVehicle).z,
		UPSIDEDOWN_UP_THRESHOLD, UPSIDEDOWN_MOVE_SPEED_THRESHOLD, UPSIDEDOWN_TURN_SPEED_THRESHOLD);
}

void UpsideDownCarCheck_UpdateTimers(CUpsideDownCarCheck *self)
{
	uint32 timeStep = Timer_GetTimeStepInMilliseconds();
	for (int i = 0; i < MAX_UPSIDEDOWN_CAR_CHECKS; i++){
				// Access raw storage through the C store or pool API
		CVehicle* v = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), self->m_sCars[i].m_nVehicleIndex));
				if (v){
			if (UpsideDownCarCheck_IsCarUpsideDownId(self, self->m_sCars[i].m_nVehicleIndex))
				self->m_sCars[i].m_nUpsideDownTimer += timeStep;
			else
				self->m_sCars[i].m_nUpsideDownTimer = 0;
		}else{
			self->m_sCars[i].m_nVehicleIndex = -1;
			self->m_sCars[i].m_nUpsideDownTimer = 0;
		}
	}
}

bool UpsideDownCarCheck_AreAnyCarsUpsideDown(CUpsideDownCarCheck *self)
{
	for (int i = 0; i < MAX_UPSIDEDOWN_CAR_CHECKS; i++){
		if (self->m_sCars[i].m_nVehicleIndex >= 0 && self->m_sCars[i].m_nUpsideDownTimer > UPSIDEDOWN_TIMER_THRESHOLD)
			return true;
	}
	return false;
}

void UpsideDownCarCheck_AddCarToCheck(CUpsideDownCarCheck *self, int32 id)
{
	uint16 index = 0;
	while (index < MAX_UPSIDEDOWN_CAR_CHECKS && self->m_sCars[index].m_nVehicleIndex >= 0)
		index++;
#ifdef FIX_BUGS
	if (index >= MAX_UPSIDEDOWN_CAR_CHECKS)
		return;
#endif
	self->m_sCars[index].m_nVehicleIndex = id;
	self->m_sCars[index].m_nUpsideDownTimer = 0;
}

void UpsideDownCarCheck_RemoveCarFromCheck(CUpsideDownCarCheck *self, int32 id)
{
	for (int i = 0; i < MAX_UPSIDEDOWN_CAR_CHECKS; i++){
		if (self->m_sCars[i].m_nVehicleIndex == id){
			self->m_sCars[i].m_nVehicleIndex = -1;
			self->m_sCars[i].m_nUpsideDownTimer = 0;
		}
	}
}

bool UpsideDownCarCheck_HasCarBeenUpsideDownForAWhile(CUpsideDownCarCheck *self, int32 id)
{
	for (int i = 0; i < MAX_UPSIDEDOWN_CAR_CHECKS; i++){
		if (self->m_sCars[i].m_nVehicleIndex == id)
			return self->m_sCars[i].m_nUpsideDownTimer > UPSIDEDOWN_TIMER_THRESHOLD;
	}
	return false;
}

static void StuckCarData_Reset(stuck_car_data *self)
{
	self->m_nVehicleIndex = -1;
	self->m_vecPos = Vec3(-5000.0f, -5000.0f, -5000.0f);
	self->m_nLastCheck = -1;
	self->m_fRadius = 0.0f;
	self->m_nStuckTime = 0;
	self->m_bStuck = false;
}

void StuckCarCheck_Init(CStuckCarCheck *self)
{
	for (int i = 0; i < MAX_STUCK_CAR_CHECKS; i++) {
		StuckCarData_Reset(&self->m_sCars[i]);
	}
}

void StuckCarCheck_Process(CStuckCarCheck *self)
{
	uint32 timer = (*Timer_GetTimeInMilliseconds());
	for (int i = 0; i < MAX_STUCK_CAR_CHECKS; i++){
		if (self->m_sCars[i].m_nVehicleIndex < 0)
			continue;
		if (timer <= self->m_sCars[i].m_nStuckTime + self->m_sCars[i].m_nLastCheck)
			continue;
				// Access raw storage through the C store or pool API
		CVehicle* pv = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), self->m_sCars[i].m_nVehicleIndex));
				if (!pv){
			StuckCarData_Reset(&self->m_sCars[i]);
			continue;
		}
		// Delegate the distance to the C implementation
		float distance = ScriptMath_Distance3D(EntityPos(pv).x, EntityPos(pv).y, EntityPos(pv).z, self->m_sCars[i].m_vecPos.x, self->m_sCars[i].m_vecPos.y, self->m_sCars[i].m_vecPos.z);
		self->m_sCars[i].m_bStuck = distance < self->m_sCars[i].m_fRadius;
		self->m_sCars[i].m_vecPos = EntityPos(pv);
		self->m_sCars[i].m_nLastCheck = timer;
	}
}

void StuckCarCheck_AddCarToCheck(CStuckCarCheck *self, int32 id, float radius, uint32 time)
{
		// Access raw storage through the C store or pool API
	CVehicle* pv = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), id));
		if (!pv)
		return;
	int index = 0;
	while (index < MAX_STUCK_CAR_CHECKS && self->m_sCars[index].m_nVehicleIndex >= 0)
		index++;
#ifdef FIX_BUGS
	if (index >= MAX_STUCK_CAR_CHECKS)
		return;
#endif
	self->m_sCars[index].m_nVehicleIndex = id;
	self->m_sCars[index].m_vecPos = EntityPos(pv);
	self->m_sCars[index].m_nLastCheck = (*Timer_GetTimeInMilliseconds());
	self->m_sCars[index].m_fRadius = radius;
	self->m_sCars[index].m_nStuckTime = time;
	self->m_sCars[index].m_bStuck = false;
}

void StuckCarCheck_RemoveCarFromCheck(CStuckCarCheck *self, int32 id)
{
	for (int i = 0; i < MAX_STUCK_CAR_CHECKS; i++){
		if (self->m_sCars[i].m_nVehicleIndex == id){
			StuckCarData_Reset(&self->m_sCars[i]);
		}
	}
}

bool StuckCarCheck_HasCarBeenStuckForAWhile(CStuckCarCheck *self, int32 id)
{
	for (int i = 0; i < MAX_STUCK_CAR_CHECKS; i++){
		if (self->m_sCars[i].m_nVehicleIndex == id)
			return self->m_sCars[i].m_bStuck;
	}
	return false;
}

_Static_assert(SCRIPTBC_ARG_INT32 == ARGUMENT_INT32 && SCRIPTBC_ARG_GLOBALVAR == ARGUMENT_GLOBALVAR && SCRIPTBC_ARG_LOCALVAR == ARGUMENT_LOCALVAR &&
	SCRIPTBC_ARG_INT8 == ARGUMENT_INT8 && SCRIPTBC_ARG_INT16 == ARGUMENT_INT16 && SCRIPTBC_ARG_FLOAT == ARGUMENT_FLOAT && SCRIPTBC_ARG_END == ARGUMENT_END &&
	SCRIPTBC_VAR_LOCAL == VAR_LOCAL && SCRIPTBC_VAR_GLOBAL == VAR_GLOBAL, "Script byte code constants differ from the C decoder");

void RunningScript_CollectParameters(CRunningScript *self, uint32* pIp, int16 total)
{
	// Delegate to the C implementation
	int result = ScriptBC_CollectParameters(TheScripts_ScriptSpace, TheScripts_GetSizeOfVariableSpace(), SCR->m_anLocalVariables, ARRAY_SIZE(SCR->m_anLocalVariables), pIp, total, ScriptParams);
	script_assert(result == SCRIPTBC_OK);
}

int32 RunningScript_CollectNextParameterWithoutIncreasingPC(CRunningScript *self, uint32 ip)
{
	// Delegate to the C implementation
	int result;
	int32 value = ScriptBC_CollectNextParameterWithoutIncreasingPC(TheScripts_ScriptSpace, SCR->m_anLocalVariables, ip, &result);
	script_assert(result == SCRIPTBC_OK);
	return value;
}

void RunningScript_StoreParameters(CRunningScript *self, uint32* pIp, int16 number)
{
	// Delegate to the C implementation
	int result = ScriptBC_StoreParameters(TheScripts_ScriptSpace, SCR->m_anLocalVariables, pIp, number, ScriptParams);
	script_assert(result == SCRIPTBC_OK);
}

int32 *RunningScript_GetPointerToScriptVariable(CRunningScript *self, uint32* pIp, int16 type)
{
	// Delegate to the C implementation
	int result;
	int32 *ptr = ScriptBC_GetPointerToVariable(TheScripts_ScriptSpace, SCR->m_anLocalVariables, pIp, type, &result);
	script_assert(result == SCRIPTBC_OK);
	return ptr;
}

void RunningScript_Init(CRunningScript *self)
{
	strcpy(SCR->m_abScriptName, "noname");
	SCR->next = SCR->prev = nil;
	SCR->m_nIp = 0;
	for (int i = 0; i < MAX_STACK_DEPTH; i++)
		SCR->m_anStack[i] = 0;
	SCR->m_nStackPointer = 0;
	SCR->m_nWakeTime = 0;
	SCR->m_bIsActive = false;
	SCR->m_bCondResult = false;
	SCR->m_bIsMissionScript = false;
	SCR->m_bSkipWakeTime = false;
	for (int i = 0; i < NUM_LOCAL_VARS + NUM_TIMERS; i++)
		SCR->m_anLocalVariables[i] = 0;
	SCR->m_nAndOrState = 0;
	SCR->m_bNotFlag = false;
	SCR->m_bDeatharrestEnabled = true;
	SCR->m_bDeatharrestExecuted = false;
	SCR->m_bMissionFlag = false;
}

#ifdef USE_DEBUG_SCRIPT_LOADER
int TheScripts_ScriptToLoad = 0;

int TheScripts_OpenScript()
{
	FileMgr_ChangeDir("\\");
	switch (TheScripts_ScriptToLoad) {
	case 0: return FileMgr_OpenFile("data\\main.scm", "rb");
	case 1: return FileMgr_OpenFile("data\\freeroam_miami.scm", "rb");
	case 2: return FileMgr_OpenFile("data\\main_d.scm", "rb");
	}
	return FileMgr_OpenFile("data\\main.scm", "rb");
}
#endif

void TheScripts_Init()
{
	for (int i = 0; i < SIZE_SCRIPT_SPACE; i++)
		TheScripts_ScriptSpace[i] = 0;
	TheScripts_pActiveScripts = TheScripts_pIdleScripts = nil;
	for (int i = 0; i < MAX_NUM_SCRIPTS; i++){
		RunningScript_Init(&TheScripts_ScriptsArray[i]);
		RunningScript_AddScriptToList(&TheScripts_ScriptsArray[i], &TheScripts_pIdleScripts);
	}
	MissionCleanup_Init(&TheScripts_MissionCleanUp);
	UpsideDownCarCheck_Init(&TheScripts_UpsideDownCars);
	StuckCarCheck_Init(&TheScripts_StuckCars);
#ifdef USE_DEBUG_SCRIPT_LOADER
	// glfwGetKey doesn't work because of Game_Initialise is blocking
	Pad_UpdatePads();
	if(Input_GetChar('G')) TheScripts_ScriptToLoad = 0; // rouz edit (ChatGPT)
	if(Input_GetChar('R')) TheScripts_ScriptToLoad = 1; // rouz edit (ChatGPT)
	if(Input_GetChar('D')) TheScripts_ScriptToLoad = 2; // rouz edit (ChatGPT)

	int mainf = TheScripts_OpenScript();
#else
	FileMgr_SetDir("data");
	int mainf = FileMgr_OpenFile("main.scm", "rb");
#endif
	FileMgr_Read(mainf, (char*)TheScripts_ScriptSpace, SIZE_MAIN_SCRIPT);
	FileMgr_CloseFile(mainf);
	FileMgr_SetDir("");
	TheScripts_StoreVehicleIndex = -1;
	TheScripts_StoreVehicleWasRandom = true;
	TheScripts_OnAMissionFlag = 0;
	TheScripts_LastMissionPassedTime = (uint32)-1;
	TheScripts_LastRandomPedId = -1;
	for (int i = 0; i < MAX_NUM_USED_OBJECTS; i++){
		memset(&TheScripts_UsedObjectArray[i].name, 0, sizeof(TheScripts_UsedObjectArray[i].name));
		TheScripts_UsedObjectArray[i].index = 0;
	}
	TheScripts_NumberOfUsedObjects = 0;
	TheScripts_ReadObjectNamesFromScript();
	TheScripts_UpdateObjectIndices();
	TheScripts_bAlreadyRunningAMissionScript = false;
	TheScripts_bUsingAMultiScriptFile = true;
	for (int i = 0; i < MAX_NUM_MISSION_SCRIPTS; i++)
		TheScripts_MultiScriptArray[i] = 0;
	TheScripts_NumberOfExclusiveMissionScripts = 0;
	TheScripts_NumberOfMissionScripts = 0;
	TheScripts_LargestMissionScriptSize = 0;
	TheScripts_MainScriptSize = 0;
	TheScripts_ReadMultiScriptFileOffsetsFromScript();
	TheScripts_FailCurrentMission = 0;
	TheScripts_DbgFlag = false;
	TheScripts_NumScriptDebugLines = 0;
	TheScripts_RiotIntensity = 0;
	TheScripts_bPlayerHasMetDebbieHarry = false;
	TheScripts_bPlayerIsInTheStatium = false;
	for (int i = 0; i < MAX_NUM_SCRIPT_SPHERES; i++){
		TheScripts_ScriptSphereArray[i].m_bInUse = false;
		TheScripts_ScriptSphereArray[i].m_Index = 1;
		TheScripts_ScriptSphereArray[i].m_Id = 0;
		TheScripts_ScriptSphereArray[i].m_vecCenter = Vec3(0.0f, 0.0f, 0.0f);
		TheScripts_ScriptSphereArray[i].m_fRadius = 0.0f;
	}
	for (int i = 0; i < MAX_NUM_INTRO_TEXT_LINES; i++){
		IntroTextLine_Reset(&TheScripts_IntroTextLines[i]);
	}
	TheScripts_NumberOfIntroTextLinesThisFrame = 0;
	TheScripts_UseTextCommands = 0;
	for (int i = 0; i < MAX_NUM_INTRO_RECTANGLES; i++){
		TheScripts_IntroRectangles[i].m_bIsUsed = false;
		TheScripts_IntroRectangles[i].m_bBeforeFade = false;
		TheScripts_IntroRectangles[i].m_nTextureId = -1;
		TheScripts_IntroRectangles[i].m_sRect = Rect_Make(0.0f, 0.0f, 0.0f, 0.0f);
		TheScripts_IntroRectangles[i].m_sColor = RGBA_Make(255, 255, 255, 255);
	}
	TheScripts_NumberOfIntroRectanglesThisFrame = 0;
	TheScripts_RemoveScriptTextureDictionary();
	for (int i = 0; i < MAX_NUM_BUILDING_SWAPS; i++){
		TheScripts_BuildingSwapArray[i].m_pBuilding = nil;
		TheScripts_BuildingSwapArray[i].m_nNewModel = -1;
		TheScripts_BuildingSwapArray[i].m_nOldModel = -1;
	}
	for (int i = 0; i < MAX_NUM_INVISIBILITY_SETTINGS; i++)
		TheScripts_InvisibilitySettingArray[i] = nil;

#ifdef USE_ADVANCED_SCRIPT_DEBUG_OUTPUT
	TheScripts_LogAfterScriptInitializing();
#endif
#ifdef USE_MISSION_REPLAY_OVERRIDE_FOR_NON_MOBILE_SCRIPT
	UsingMobileScript = false;
	AlreadySavedGame = false;
#endif
}

void TheScripts_RemoveScriptTextureDictionary()
{
	for (int i = 0; i < ARRAY_SIZE(TheScripts_ScriptSprites); i++)
		Sprite2d_Delete(&TheScripts_ScriptSprites[i]);
	// Use the complete C texture dictionary owner with the original live arguments
	int slot = TxdStore_FindTxdSlot("script");
	if (slot != -1)
		// Use the complete C texture dictionary owner with the original live arguments
		TxdStore_RemoveTxd(slot);
}

void RunningScript_RemoveScriptFromList(CRunningScript *self, CRunningScript** ppScript)
{
	// Delegate to the C implementation
	DList_Remove((void**)ppScript, self, offsetof(CRunningScript, prev), offsetof(CRunningScript, next));
}

void RunningScript_AddScriptToList(CRunningScript *self, CRunningScript** ppScript)
{
	// Delegate to the C implementation
	DList_PushFront((void**)ppScript, self, offsetof(CRunningScript, prev), offsetof(CRunningScript, next));
}

CRunningScript* TheScripts_StartNewScript(uint32 ip)
{
	CRunningScript* pNew = TheScripts_pIdleScripts;
	script_assert(pNew);
	RunningScript_RemoveScriptFromList(pNew, &TheScripts_pIdleScripts);
	RunningScript_Init(pNew);
	pNew->m_nIp = ip;
	RunningScript_AddScriptToList(pNew, &TheScripts_pActiveScripts);
	pNew->m_bIsActive = true;
	return pNew;
}

void TheScripts_Process()
{
	if (Replay_IsPlayingBack()) // rouz edit (ChatGPT)
		return;
	TheScripts_CommandsExecuted = 0;
	TheScripts_ScriptsUpdated = 0;
	float timeStep = Timer_GetTimeStepInMilliseconds();
	UpsideDownCarCheck_UpdateTimers(&TheScripts_UpsideDownCars);
	StuckCarCheck_Process(&TheScripts_StuckCars);
	MissionCleanup_CheckIfCollisionHasLoadedForMissionObjects(&TheScripts_MissionCleanUp);
	TheScripts_DrawScriptSpheres();
	if (TheScripts_FailCurrentMission)
		--TheScripts_FailCurrentMission;
	if (TheScripts_UseTextCommands){
		for (int i = 0; i < MAX_NUM_INTRO_TEXT_LINES; i++)
			IntroTextLine_Reset(&TheScripts_IntroTextLines[i]);
		TheScripts_NumberOfIntroTextLinesThisFrame = 0;
		for (int i = 0; i < MAX_NUM_INTRO_RECTANGLES; i++){
			TheScripts_IntroRectangles[i].m_bIsUsed = false;
			TheScripts_IntroRectangles[i].m_bBeforeFade = false;
		}
		TheScripts_NumberOfIntroRectanglesThisFrame = 0;
		if (TheScripts_UseTextCommands == 1)
			TheScripts_UseTextCommands = 0;
	}

#ifdef MISSION_REPLAY
	static uint32 TimeToWaitTill;
	static bool AlreadyResetHealth;
	switch (AllowMissionReplay) {
	case MISSION_RETRY_STAGE_START_PROCESSING:
		AllowMissionReplay = MISSION_RETRY_STAGE_WAIT_FOR_DELAY;
		TimeToWaitTill = (*Timer_GetTimeInMilliseconds()) + (AddExtraDeathDelay() > 1000 ? 4000 : 2500);
		break;
	case MISSION_RETRY_STAGE_WAIT_FOR_DELAY:
		if (TimeToWaitTill < (*Timer_GetTimeInMilliseconds()))
			AllowMissionReplay = MISSION_RETRY_STAGE_WAIT_FOR_MENU;
		break;
	case MISSION_RETRY_STAGE_WAIT_FOR_MENU:
		AllowMissionReplay = MISSION_RETRY_STAGE_WAIT_FOR_USER;
		RetryMission(MISSION_RETRY_TYPE_SUGGEST_TO_PLAYER, 0);
		break;
	case MISSION_RETRY_STAGE_START_RESTARTING:
		AllowMissionReplay = MISSION_RETRY_STAGE_WAIT_FOR_TIMER_AFTER_RESTART;
		AlreadyResetHealth = false;
		TimeToWaitTill = (*Timer_GetTimeInMilliseconds()) + 500;
		break;
	case MISSION_RETRY_STAGE_WAIT_FOR_TIMER_AFTER_RESTART:
		if (!AlreadyResetHealth) {
			AlreadyResetHealth = true;
			CPlayerPed* pPlayerPed = FindPlayerPed();
			if (pPlayerPed) {
				CPlayerInfo* pPlayerInfo = PlayerPed_GetPlayerInfoForThisPlayerPed(pPlayerPed);
				if (pPlayerInfo)
					PED(pPlayerPed)->m_fHealth = pPlayerInfo->m_nMaxHealth;
			}
		}
		if (TimeToWaitTill < (*Timer_GetTimeInMilliseconds())) {
			AllowMissionReplay = MISSION_RETRY_STAGE_NORMAL;
			return;
		}
		break;
	}
	if (WaitForMissionActivate) {
		if (WaitForMissionActivate > (*Timer_GetTimeInMilliseconds()))
			return;
		WaitForMissionActivate = 0;
		WaitForSave = (*Timer_GetTimeInMilliseconds()) + 3000;
	}
	if (WaitForSave && WaitForSave > (*Timer_GetTimeInMilliseconds()))
		WaitForSave = 0;
#endif

#ifdef USE_ADVANCED_SCRIPT_DEBUG_OUTPUT
	TheScripts_LogBeforeScriptProcessing();
#endif

	CRunningScript* script = TheScripts_pActiveScripts;
	while (script != nil){
		CRunningScript* next = script->next;
		++TheScripts_ScriptsUpdated;
		RunningScript_UpdateTimers(script, timeStep);
		RunningScript_Process(script);
		script = next;
		if (script && !script->m_bIsActive)
			script = nil;
	}
	TheScripts_DbgFlag = false;

#ifdef USE_ADVANCED_SCRIPT_DEBUG_OUTPUT
	TheScripts_LogAfterScriptProcessing();
#endif
}

CRunningScript* TheScripts_StartTestScript()
{
	return TheScripts_StartNewScript(0);
}

bool TheScripts_IsPlayerOnAMission()
{
	return TheScripts_OnAMissionFlag && *(int32*)&TheScripts_ScriptSpace[TheScripts_OnAMissionFlag] == 1;
}

void RunningScript_Process(CRunningScript *self)
{
#ifdef USE_ADVANCED_SCRIPT_DEBUG_OUTPUT
	RunningScript_LogOnStartProcessing(self);
#endif
	if (SCR->m_bIsMissionScript)
		RunningScript_DoDeatharrestCheck(self);
	if (SCR->m_bMissionFlag && TheScripts_FailCurrentMission == 1 && SCR->m_nStackPointer == 1)
		SCR->m_nIp = SCR->m_anStack[--SCR->m_nStackPointer];
	if ((*Timer_GetTimeInMilliseconds()) >= SCR->m_nWakeTime){
		while (!RunningScript_ProcessOneCommand(self))
			;
		return;
	}
	if (!SCR->m_bSkipWakeTime)
		return;
	if (!Pad_GetCrossJustDown(Pad_GetPad(0)))
		return;
	SCR->m_nWakeTime = 0;
	for (int i = 0; i < NUMBIGMESSAGES; i++){
		if (Messages_BIGMessages[i].m_Stack[0].m_pText != nil)
			Messages_BIGMessages[i].m_Stack[0].m_nStartTime = 0;
	}
	if (Messages_BriefMessages[0].m_pText != nil)
		Messages_BriefMessages[0].m_nStartTime = 0;
}

int8 RunningScript_ProcessOneCommand(CRunningScript *self)
{
	uint32 *pIp = &SCR->m_nIp; // rouz edit (Claude)
	int8 retval = -1;
	++TheScripts_CommandsExecuted;
	// Delegate the reading and grouping of the command to the C implementation
	int notFlag;
	int32 command = ScriptBC_ReadCommand(TheScripts_ScriptSpace, pIp, &notFlag);
	SCR->m_bNotFlag = notFlag;
#ifdef USE_ADVANCED_SCRIPT_DEBUG_OUTPUT
	RunningScript_LogBeforeProcessingCommand(self, command);
#endif
	// Delegate the timed additions and the absolute values to the C implementation
	if (ScriptBC_IsTimedOpCommand(command)) {
		int result = ScriptBC_TimedOp(command, TheScripts_ScriptSpace, TheScripts_GetSizeOfVariableSpace(), SCR->m_anLocalVariables, ARRAY_SIZE(SCR->m_anLocalVariables), pIp, ScriptParams, (*Timer_GetTimeStep()));
		script_assert(result == SCRIPTBC_OK);
		retval = 0;
	} else
	// Delegate the operations between two script variables to the C implementation
	if (ScriptBC_IsVariableOpCommand(command)) {
		int result = ScriptBC_VariableOp(command, TheScripts_ScriptSpace, SCR->m_anLocalVariables, pIp);
		script_assert(result == SCRIPTBC_OK);
		retval = 0;
	} else
	switch (ScriptBC_CommandGroup(command)) {
	case 0:
		retval = RunningScript_ProcessCommands0To99(self, command);
		break;
	case 1:
		retval = RunningScript_ProcessCommands100To199(self, command);
		break;
	case 2:
		retval = RunningScript_ProcessCommands200To299(self, command);
		break;
	case 3:
		retval = RunningScript_ProcessCommands300To399(self, command);
		break;
	case 4:
		retval = RunningScript_ProcessCommands400To499(self, command);
		break;
	case 5:
		retval = RunningScript_ProcessCommands500To599(self, command);
		break;
	case 6:
		retval = RunningScript_ProcessCommands600To699(self, command);
		break;
	case 7:
		retval = RunningScript_ProcessCommands700To799(self, command);
		break;
	case 8:
		retval = RunningScript_ProcessCommands800To899(self, command);
		break;
	case 9:
		retval = RunningScript_ProcessCommands900To999(self, command);
		break;
	case 10:
		retval = RunningScript_ProcessCommands1000To1099(self, command);
		break;
	case 11:
		retval = RunningScript_ProcessCommands1100To1199(self, command);
		break;
	case 12:
		retval = RunningScript_ProcessCommands1200To1299(self, command);
		break;
	case 13:
		retval = RunningScript_ProcessCommands1300To1399(self, command);
		break;
	case 14:
		retval = RunningScript_ProcessCommands1400To1499(self, command);
		break;
	default:
		break;
	}
#ifdef USE_MISSION_REPLAY_OVERRIDE_FOR_NON_MOBILE_SCRIPT
	if (!AlreadySavedGame) // we need to ignore first "fake" command which actually just saves the game
#endif
	{
#ifdef USE_ADVANCED_SCRIPT_DEBUG_OUTPUT
		RunningScript_LogAfterProcessingCommand(self, command);
#elif defined USE_BASIC_SCRIPT_DEBUG_OUTPUT
		if (SCR->m_bMissionFlag) {
			char tmp[128];
			sprintf(tmp, "Comm %d Cmp %d", command, SCR->m_bCondResult);
			Debug_DebugAddText(tmp);
		}
#endif
	}
	return retval;
}

int8 RunningScript_ProcessCommands0To99(CRunningScript *self, int32 command)
{
	uint32 *pIp = &SCR->m_nIp; // rouz edit (Claude)

	// Delegate the comparisons of variables and numbers to the C implementation
	if (ScriptBC_IsCompareCommand(command)) {
		int flag;
		int result = ScriptBC_Compare(command, TheScripts_ScriptSpace, TheScripts_GetSizeOfVariableSpace(), SCR->m_anLocalVariables, ARRAY_SIZE(SCR->m_anLocalVariables), pIp, ScriptParams, &flag);
		script_assert(result == SCRIPTBC_OK);
		UpdateCompareFlag(flag != 0);
		return 0;
	}

	// Delegate the arithmetic on script variables to the C implementation
	if (command >= COMMAND_SET_VAR_INT && command <= COMMAND_DIV_FLOAT_LVAR_BY_VAL) {
		int result = ScriptBC_Arithmetic(command, TheScripts_ScriptSpace, TheScripts_GetSizeOfVariableSpace(), SCR->m_anLocalVariables, ARRAY_SIZE(SCR->m_anLocalVariables), pIp, ScriptParams);
		script_assert(result == SCRIPTBC_OK);
		return 0;
	}

	switch (command) {
	case COMMAND_NOP:
		return 0;
	case COMMAND_WAIT:
		CollectParameters(pIp, 1);
		SCR->m_nWakeTime = (*Timer_GetTimeInMilliseconds()) + ScriptParams[0];
		SCR->m_bSkipWakeTime = false;
		return 1;
	case COMMAND_GOTO:
		CollectParameters(pIp, 1);
		// Delegate to the C implementation
		ScriptBC_Jump(pIp, ScriptParams[0], SIZE_MAIN_SCRIPT);
		/* Known issue: GOTO to 0. It might have been "better" to use > instead of >= */
		/* simply because it never makes sense to jump to start of the script */
		/* but jumping to start of a custom mission is an issue for simple mission-like scripts */
		/* However, it's not an issue for actual mission scripts, because they follow a structure */
		/* and never start with a loop. */
		return 0;
	case COMMAND_SHAKE_CAM:
		CollectParameters(pIp, 1);
		Camera_CamShakeNoPos(ScriptParams[0] / 1000.0f); // rouz edit (Claude)
		return 0;
	//case COMMAND_IS_INT_VAR_NOT_EQUAL_TO_NUMBER:
	//case COMMAND_IS_INT_LVAR_NOT_EQUAL_TO_NUMBER:
	//case COMMAND_IS_INT_VAR_NOT_EQUAL_TO_INT_VAR:
	//case COMMAND_IS_INT_LVAR_NOT_EQUAL_TO_INT_LVAR:
	//case COMMAND_IS_INT_VAR_NOT_EQUAL_TO_INT_LVAR:
	//case COMMAND_IS_FLOAT_VAR_NOT_EQUAL_TO_NUMBER:
	//case COMMAND_IS_FLOAT_LVAR_NOT_EQUAL_TO_NUMBER:
	//case COMMAND_IS_FLOAT_VAR_NOT_EQUAL_TO_FLOAT_VAR:
	//case COMMAND_IS_FLOAT_LVAR_NOT_EQUAL_TO_FLOAT_LVAR:
	//case COMMAND_IS_FLOAT_VAR_NOT_EQUAL_TO_FLOAT_LVAR:
	/*
	case COMMAND_GOTO_IF_TRUE:
		CollectParameters(pIp, 1);
		if (SCR->m_bCondResult)
			SCR->m_nIp = ScriptParams[0] >= 0 ? ScriptParams[0] : SIZE_MAIN_SCRIPT - ScriptParams[0];
		return 0;
	*/
	case COMMAND_GOTO_IF_FALSE:
		CollectParameters(pIp, 1);
		if (!SCR->m_bCondResult)
			ScriptBC_Jump(pIp, ScriptParams[0], SIZE_MAIN_SCRIPT);
		/* Check COMMAND_GOTO note. */
		return 0;
	case COMMAND_TERMINATE_THIS_SCRIPT:
		if (SCR->m_bMissionFlag)
			TheScripts_bAlreadyRunningAMissionScript = false;
		RunningScript_RemoveScriptFromList(self, &TheScripts_pActiveScripts);
		RunningScript_AddScriptToList(self, &TheScripts_pIdleScripts);
		SCR->m_bIsActive = false;
#ifdef MISSION_REPLAY
		if (SCR->m_bMissionFlag) {
#if 0 // makeing autosave is pointless and is a bit buggy
			CPlayerInfo* pPlayerInfo = &World_Players[World_PlayerInFocus]; // rouz edit (Claude): only used here
			if (PED(pPlayerInfo->m_pPed)->m_nPedState != PED_DEAD && pPlayerInfo->m_WBState == WBSTATE_PLAYING && !SCR->m_bDeatharrestExecuted)
				SaveGameForPause(SAVE_TYPE_QUICKSAVE);
#endif
			oldTargetX = oldTargetY = 0.0f;
			if (AllowMissionReplay == MISSION_RETRY_STAGE_WAIT_FOR_SCRIPT_TO_TERMINATE)
				AllowMissionReplay = MISSION_RETRY_STAGE_START_PROCESSING;
			// I am fairly sure they forgot to set return value here
		}
#endif
		return 1;
	case COMMAND_START_NEW_SCRIPT:
	{
		CollectParameters(pIp, 1);
		script_assert(ScriptParams[0] >= 0);
		CRunningScript* pNew = TheScripts_StartNewScript(ScriptParams[0]);
		pNew->m_bIsActive = true;
		// Delegate the copying of the arguments to the C implementation
		ScriptBC_CopyArgumentsToLocals(TheScripts_ScriptSpace, SCR->m_anLocalVariables, pNew->m_anLocalVariables, pIp);
		return 0;
	}
	case COMMAND_GOSUB:
		CollectParameters(pIp, 1);
		{
			// Delegate to the C implementation
			int result = ScriptBC_Gosub(SCR->m_anStack, &SCR->m_nStackPointer, MAX_STACK_DEPTH, pIp, ScriptParams[0], SIZE_MAIN_SCRIPT);
			script_assert(result == SCRIPTBC_OK);
		}
		return 0;
	case COMMAND_RETURN:
	{
		// No more SSU
		int result = ScriptBC_Return(SCR->m_anStack, &SCR->m_nStackPointer, pIp);
		script_assert(result == SCRIPTBC_OK);
		return 0;
	}
	case COMMAND_LINE:
		CollectParameters(pIp, 6);
		/* Something must have been here */
		return 0;
	case COMMAND_CREATE_PLAYER:
	{
		CollectParameters(pIp, 4);
		int32 index = ScriptParams[0];
		script_assert(index < NUMPLAYERS);
		printf("&&&&&&&&&&&&&Creating player: %d\n", index);
		if (!Streaming_HasModelLoaded(MI_PLAYER)) { // rouz edit (ChatGPT)
			Streaming_RequestSpecialModel(MI_PLAYER, "player", STREAMFLAGS_DONT_REMOVE | STREAMFLAGS_DEPENDENCY);
			Streaming_LoadAllRequestedModels(false);
		}
		PlayerPed_SetupPlayerPed(index);
		PED(World_Players[index].m_pPed)->CharCreatedBy = MISSION_CHAR;
		PlayerPed_DeactivatePlayerPed(index);
		CVector pos = *(CVector*)&ScriptParams[1];
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		pos.z += Entity_GetDistanceFromCentreOfMassToBaseOfModel(ENT(World_Players[index].m_pPed));
		SetEntityPos(World_Players[index].m_pPed, pos);
		TheScripts_ClearSpaceForMissionEntityP(&pos, (CEntity*)World_Players[index].m_pPed);
		PlayerPed_ReactivatePlayerPed(index);
		ScriptParams[0] = index;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_GET_PLAYER_COORDINATES:
	{
		CVector pos;
		CollectParameters(pIp, 1);
		if (PED(World_Players[ScriptParams[0]].m_pPed)->bInVehicle)
			pos = EntityPos(PED(World_Players[ScriptParams[0]].m_pPed)->m_pMyVehicle);
		else
			pos = EntityPos(World_Players[ScriptParams[0]].m_pPed);
		*(CVector*)&ScriptParams[0] = pos;
		StoreParameters(pIp, 3);
		return 0;
	}
	case COMMAND_SET_PLAYER_COORDINATES:
	{
		CollectParameters(pIp, 4);
		CVector pos = *(CVector*)&ScriptParams[1];
		int index = ScriptParams[0];
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		CPlayerPed* ped = World_Players[index].m_pPed;
		if (PED(ped)->bInVehicle) {
			pos.z += Entity_GetDistanceFromCentreOfMassToBaseOfModel(ENT(PED(ped)->m_pMyVehicle));
			Entity_Teleport((CEntity*)PED(ped)->m_pMyVehicle, &pos); // removed dumb stuff that was present here
			TheScripts_ClearSpaceForMissionEntityP(&pos, (CEntity*)PED(ped)->m_pMyVehicle);
			return 0;
		}
		pos.z += Entity_GetDistanceFromCentreOfMassToBaseOfModel(ENT(ped));
		CVector vOldPos = EntityPos(ped);
		Entity_Teleport((CEntity*)ped, &pos);
		TheScripts_ClearSpaceForMissionEntityP(&pos, (CEntity*)ped);
		if (ped) { // great time to check
			for (int i = 0; i < PED(ped)->m_numNearPeds; i++) {
				CPed* pTestedPed = PED(ped)->m_nearPeds[i];
				if (!pTestedPed || !Ped_IsPedPointerValid(pTestedPed))
					continue;
				if (PED(pTestedPed)->m_pedInObjective == (CPed*)ped && PED(pTestedPed)->m_objective == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION) {
					CVector vFollowerPos = FormationPos(pTestedPed);
					TheScripts_ClearSpaceForMissionEntityP(&vFollowerPos, (CEntity*)ped);
					bool bFound = false;
					vFollowerPos.z = World_FindGroundZFor3DCoord(vFollowerPos.x, vFollowerPos.y, vFollowerPos.z + 1.0f, &bFound) + 1.0f;
					if (bFound) {
						if (LosClear(vFollowerPos, EntityPos(ped), true, false, false, true, false, false)) {
							Entity_Teleport((CEntity*)pTestedPed, &vFollowerPos);
						}
					}
				}
				else if (PED(pTestedPed)->m_leader == (CPed*)ped) {
					CVector vFollowerPos;
					if (PED(pTestedPed)->m_pedFormation)
						vFollowerPos = FormationPos(pTestedPed);
					else
						{
						// The follower keeps its offset from the player
						CVector a = EntityPos(ped), b = EntityPos(pTestedPed);
						vFollowerPos = Vec3(a.x + b.x - vOldPos.x, a.y + b.y - vOldPos.y, a.z + b.z - vOldPos.z);
					}
					TheScripts_ClearSpaceForMissionEntityP(&vFollowerPos, (CEntity*)ped);
					bool bFound = false;
					vFollowerPos.z = World_FindGroundZFor3DCoord(vFollowerPos.x, vFollowerPos.y, vFollowerPos.z + 1.0f, &bFound) + 1.0f;
					if (bFound) {
						if (LosClear(vFollowerPos, EntityPos(ped), true, false, false, true, false, false)) {
							Entity_Teleport((CEntity*)pTestedPed, &vFollowerPos);
						}
					}
				}
			}
		}
		return 0;
	}
	case COMMAND_IS_PLAYER_IN_AREA_2D:
	{
		CollectParameters(pIp, 6);
		CPlayerPed* ped = World_Players[ScriptParams[0]].m_pPed;
		float x1 = *(float*)&ScriptParams[1];
		float y1 = *(float*)&ScriptParams[2];
		float x2 = *(float*)&ScriptParams[3];
		float y2 = *(float*)&ScriptParams[4];
		if (!PED(ped)->bInVehicle)
			UpdateCompareFlag(IsWithinArea2D(ped, x1, y1, x2, y2));
		else
			UpdateCompareFlag(IsWithinArea2D(PED(ped)->m_pMyVehicle, x1, y1, x2, y2));
		if (ScriptParams[5])
			TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, x1, y1, x2, y2, MAP_Z_LOW_LIMIT);
		if (TheScripts_DbgFlag)
			TheScripts_DrawDebugSquare(x1, y1, x2, y2);
		return 0;
	}
	case COMMAND_IS_PLAYER_IN_AREA_3D:
	{
		CollectParameters(pIp, 8);
		CPlayerPed* ped = World_Players[ScriptParams[0]].m_pPed;
		float x1 = *(float*)&ScriptParams[1];
		float y1 = *(float*)&ScriptParams[2];
		float z1 = *(float*)&ScriptParams[3];
		float x2 = *(float*)&ScriptParams[4];
		float y2 = *(float*)&ScriptParams[5];
		float z2 = *(float*)&ScriptParams[6];
		if (PED(ped)->bInVehicle)
			UpdateCompareFlag(IsWithinArea3D(PED(ped)->m_pMyVehicle, x1, y1, z1, x2, y2, z2));
		else
			UpdateCompareFlag(IsWithinArea3D(ped, x1, y1, z1, x2, y2, z2));
		if (ScriptParams[7])
			TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, x1, y1, x2, y2, (z1 + z2) / 2);
		if (TheScripts_DbgFlag)
			TheScripts_DrawDebugCube(x1, y1, z1, x2, y2, z2);
		return 0;
	}
	default:
		script_assert(0);
		break;
	}
	return -1;
}

int8 RunningScript_ProcessCommands100To199(CRunningScript *self, int32 command)
{
	uint32 *pIp = &SCR->m_nIp; // rouz edit (Claude)
	switch (command) {
	case COMMAND_GENERATE_RANDOM_FLOAT:
	{
		float* ptr = (float*)GetPointerToScriptVariable(pIp, VAR_GLOBAL);
		General_GetRandomNumber();
		General_GetRandomNumber();
		General_GetRandomNumber(); /* To make it EXTRA random! */
#ifdef FIX_BUGS
		*ptr = General_GetRandomNumberInRangeFloat(0.0f, 1.0f);
#else
		*ptr = General_GetRandomNumber() / 65536.0f;
		/* Between 0 and 0.5 on PC (oh well...), never used in original script. */
#endif

		return 0;
	}
	case COMMAND_GENERATE_RANDOM_INT:
		*GetPointerToScriptVariable(pIp, VAR_GLOBAL) = General_GetRandomNumber();
		return 0;
	case COMMAND_CREATE_CHAR:
	{
		CollectParameters(pIp, 5);
		switch (ScriptParams[1]) {
		case MI_COP:
			if (ScriptParams[0] == PEDTYPE_COP)
				ScriptParams[1] = COP_STREET;
			break;
		case MI_SWAT:
			if (ScriptParams[0] == PEDTYPE_COP)
				ScriptParams[1] = COP_SWAT;
			break;
		case MI_FBI:
			if (ScriptParams[0] == PEDTYPE_COP)
				ScriptParams[1] = COP_FBI;
			break;
		case MI_ARMY:
			if (ScriptParams[0] == PEDTYPE_COP)
				ScriptParams[1] = COP_ARMY;
			break;
		case MI_MEDIC:
			if (ScriptParams[0] == PEDTYPE_EMERGENCY)
				ScriptParams[1] = PEDTYPE_EMERGENCY;
			break;
		case MI_FIREMAN:
			if (ScriptParams[0] == PEDTYPE_FIREMAN)
				ScriptParams[1] = PEDTYPE_FIREMAN;
			break;
		default:
			break;
		}
		CPed* ped;
		if (ScriptParams[0] == PEDTYPE_COP) {
			// Allocate the scripted cop without invoking C++ new.
						// Access raw storage through the C store or pool API
			ped = ((CPed*)CPool_New(Pools_GetPedPool()));
						assert(ped);
			CopPed_ConstructInSlot(ped, ScriptParams[1], 0);
		} else if (ScriptParams[0] == PEDTYPE_EMERGENCY || ScriptParams[0] == PEDTYPE_FIREMAN) {
			// Allocate the scripted emergency ped without invoking C++ new.
						// Access raw storage through the C store or pool API
			ped = ((CPed*)CPool_New(Pools_GetPedPool()));
						assert(ped);
			EmergencyPed_ConstructInSlot(ped, ScriptParams[1]);
		} else {
			// Allocate the scripted civilian ped without invoking C++ new.
						// Access raw storage through the C store or pool API
			ped = ((CPed*)CPool_New(Pools_GetPedPool()));
						assert(ped);
			CivilianPed_ConstructInSlot(ped, ScriptParams[0], ScriptParams[1]);
		}
		PED(ped)->CharCreatedBy = MISSION_CHAR;
		PED(ped)->bRespondsToThreats = false;
		PED(ped)->bAllowMedicsToReviveMe = false;
		PED(ped)->bIsPlayerFriend = false;
		CVector pos = *(CVector*)&ScriptParams[2];
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		pos.z += 1.0f;
		SetEntityPos(ped, pos);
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
			MissionCleanup_AddEntityToList(&TheScripts_MissionCleanUp, ScriptParams[0], CLEANUP_CHAR);
		return 0;
	}
	case COMMAND_DELETE_CHAR:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* ped = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				TheScripts_RemoveThisPed(ped);
		if (SCR->m_bIsMissionScript)
			MissionCleanup_RemoveEntityFromList(&TheScripts_MissionCleanUp, ScriptParams[0], CLEANUP_CHAR);
		return 0;
	}
	case COMMAND_CHAR_WANDER_DIR:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* ped = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(ped);
		Ped_ClearAll(ped);
		int8 path = ScriptParams[1];
		if (ScriptParams[1] < 0 || ScriptParams[1] > 7)
			// Max number GetRandomNumberInRange returns is max-1
#ifdef FIX_BUGS
			path = General_GetRandomNumberInRangeInt(0, 8);
#else
			path = General_GetRandomNumberInRangeInt(0, 7);
#endif

		Ped_SetWanderPath(ped, path);
		return 0;
	}
	//case COMMAND_CHAR_WANDER_RANGE:
	case COMMAND_CHAR_FOLLOW_PATH:
	{
		CollectParameters(pIp, 6);
				// Access raw storage through the C store or pool API
		CPed* ped = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(ped);
		if (PED(ped)->m_nPedState == PED_ATTACK || PED(ped)->m_nPedState == PED_FIGHT || !Ped_IsPedInControl((CEntity*)ped))
			return 0;
		CVector pos = *(CVector*)&ScriptParams[1];
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		float radius = *(float*)&ScriptParams[4];
		eMoveState state;
		switch (ScriptParams[5]) {
		case 0: state = PEDMOVE_WALK; break;
		case 1: state = PEDMOVE_RUN; break;
		default: assert(0);
		}
		Ped_ClearAll(ped);
		PED(ped)->m_pathNodeTimer = 0;
		Ped_SetFollowPath(ped, pos, radius, state, nil, nil, 999999);
		return 0;
	}
	case COMMAND_CHAR_SET_IDLE:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* ped = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(ped);
		PED(ped)->bScriptObjectiveCompleted = false;
		Ped_SetObjective(ped, OBJECTIVE_WAIT_ON_FOOT);
		return 0;
	}
	case COMMAND_GET_CHAR_COORDINATES:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* ped = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(ped);
		CVehicle* vehicle;
		CVector pos;
		/* Seems a bit clumsy but I'll leave original flow */
		if (PED(ped)->bInVehicle)
			vehicle = PED(ped)->m_pMyVehicle;
		else
			vehicle = nil;
		if (vehicle)
			pos = EntityPos(vehicle);
		else
			pos = EntityPos(ped);
		*(CVector*)&ScriptParams[0] = pos;
		StoreParameters(pIp, 3);
		return 0;
	}
	case COMMAND_SET_CHAR_COORDINATES:
	{
		CollectParameters(pIp, 4);
				// Access raw storage through the C store or pool API
		CPed* ped = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(ped);
		CVehicle* vehicle;
		if (PED(ped)->bInVehicle)
			vehicle = PED(ped)->m_pMyVehicle;
		else
			vehicle = nil;
		CVector pos = *(CVector*)&ScriptParams[1];
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		// removed dumb stuff again
		if (!vehicle) {
			pos.z += Entity_GetDistanceFromCentreOfMassToBaseOfModel(ENT(ped));
			Entity_Teleport((CEntity*)ped, &pos);
			TheScripts_ClearSpaceForMissionEntityP(&pos, (CEntity*)ped);
			for (int i = 0; i < PED(ped)->m_numNearPeds; i++) {
				CPed* pNearPed = PED(ped)->m_nearPeds[i];
				if (PED(pNearPed)->m_leader == ped) {
					Entity_Teleport((CEntity*)pNearPed, &pos);
					Ped_PositionAnyPedOutOfCollision(pNearPed);
				}
			}
		}
		else {
			pos.z += Entity_GetDistanceFromCentreOfMassToBaseOfModel(ENT(vehicle));
			Entity_Teleport((CEntity*)vehicle, &pos);
			TheScripts_ClearSpaceForMissionEntityP(&pos, (CEntity*)vehicle);
		}
		return 0;
	}
	/*
	case COMMAND_IS_CHAR_STILL_ALIVE:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* ped = ((CPed*)CPool_GetAt(CPools::GetPedPool(), ScriptParams[0]));
				UpdateCompareFlag(ped && PED(ped)->m_nPedState != PED_DEAD && PED(ped)->m_nPedState != PED_DIE);
		return 0;
	}
	*/
	case COMMAND_IS_CHAR_IN_AREA_2D:
	{
		CollectParameters(pIp, 6);
				// Access raw storage through the C store or pool API
		CPed* ped = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(ped);
		CVehicle* vehicle;
		if (PED(ped)->bInVehicle)
			vehicle = PED(ped)->m_pMyVehicle;
		else
			vehicle = nil;
		float x1 = *(float*)&ScriptParams[1];
		float y1 = *(float*)&ScriptParams[2];
		float x2 = *(float*)&ScriptParams[3];
		float y2 = *(float*)&ScriptParams[4];
		if (vehicle)
			UpdateCompareFlag(IsWithinArea2D(PED(ped)->m_pMyVehicle, x1, y1, x2, y2));
		else
			UpdateCompareFlag(IsWithinArea2D(ped, x1, y1, x2, y2));
		if (ScriptParams[5])
			TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, x1, y1, x2, y2, MAP_Z_LOW_LIMIT);
		if (TheScripts_DbgFlag)
			TheScripts_DrawDebugSquare(x1, y1, x2, y2);
		return 0;
	}
	case COMMAND_IS_CHAR_IN_AREA_3D:
	{
		CollectParameters(pIp, 8);
				// Access raw storage through the C store or pool API
		CPed* ped = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(ped);
		CVehicle* vehicle;
		if (PED(ped)->bInVehicle)
			vehicle = PED(ped)->m_pMyVehicle;
		else
			vehicle = nil;
		float x1 = *(float*)&ScriptParams[1];
		float y1 = *(float*)&ScriptParams[2];
		float z1 = *(float*)&ScriptParams[3];
		float x2 = *(float*)&ScriptParams[4];
		float y2 = *(float*)&ScriptParams[5];
		float z2 = *(float*)&ScriptParams[6];
		if (vehicle)
			UpdateCompareFlag(IsWithinArea3D(PED(ped)->m_pMyVehicle, x1, y1, z1, x2, y2, z2));
		else
			UpdateCompareFlag(IsWithinArea3D(ped, x1, y1, z1, x2, y2, z2));
		if (ScriptParams[7])
			TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, x1, y1, x2, y2, (z1 + z2) / 2);
		if (TheScripts_DbgFlag)
			TheScripts_DrawDebugCube(x1, y1, z1, x2, y2, z2);
		return 0;
	}
	case COMMAND_CREATE_CAR:
	{
		CollectParameters(pIp, 4);
		int32 handle;
		if (ModelRegistry_IsBoatModel(ScriptParams[0])) { // rouz edit (ChatGPT)
			// Allocate the scripted boat without invoking C++ new.
						// Access raw storage through the C store or pool API
			CBoat* boat = (CBoat*)((CVehicle*)CPool_New(Pools_GetVehiclePool()));
						assert(boat);
			Boat_ConstructInSlot(boat, ScriptParams[0], MISSION_VEHICLE);
			CVector pos = *(CVector*)&ScriptParams[1];
			if (pos.z <= MAP_Z_LOW_LIMIT)
				pos.z = World_FindGroundZForCoord(pos.x, pos.y);
			pos.z += Entity_GetDistanceFromCentreOfMassToBaseOfModel(ENT(boat));
			SetEntityPos(boat, pos);
			TheScripts_ClearSpaceForMissionEntityP(&pos, (CEntity*)boat);
			ENTSTATUS(boat, STATUS_ABANDONED);
			VEH(boat)->bIsLocked = true;
			VEH(boat)->AutoPilot.m_nCarMission = MISSION_NONE;
			VEH(boat)->AutoPilot.m_nTempAction = TEMPACT_NONE;
			VEH(boat)->AutoPilot.m_nCruiseSpeed = VEH(boat)->AutoPilot.m_fMaxTrafficSpeed = 20.0f;
			if (SCR->m_bIsMissionScript)
				ENT(boat)->bIsStaticWaitingForCollision = true;
			World_Add((CEntity*)boat);
						// Access raw storage through the C store or pool API
			handle = CPool_GetIndex(Pools_GetVehiclePool(), boat);
					}
		else {
			CVehicle* car;

			if (!ModelRegistry_IsBikeModel(ScriptParams[0])) { // rouz edit (ChatGPT)
				// Allocate the scripted car without invoking C++ new.
								// Access raw storage through the C store or pool API
				car = ((CVehicle*)CPool_New(Pools_GetVehiclePool()));
								assert(car);
				Automobile_Construct((CAutomobile*)car, ScriptParams[0], MISSION_VEHICLE);
			} else {
				// Allocate the scripted bike without invoking C++ new.
								// Access raw storage through the C store or pool API
				car = ((CVehicle*)CPool_New(Pools_GetVehiclePool()));
								assert(car);
				Bike_ConstructInSlot(car, ScriptParams[0], MISSION_VEHICLE);
				BIKE(car)->bIsStanding = true;
			}
			CVector pos = *(CVector*)&ScriptParams[1];
			if (pos.z <= MAP_Z_LOW_LIMIT)
				pos.z = World_FindGroundZForCoord(pos.x, pos.y);
			pos.z += Entity_GetDistanceFromCentreOfMassToBaseOfModel(ENT(car));
			SetEntityPos(car, pos);
			TheScripts_ClearSpaceForMissionEntityP(&pos, (CEntity*)car);
			ENTSTATUS(car, STATUS_ABANDONED);
			VEH(car)->bIsLocked = true;
			CarCtrl_JoinCarWithRoadSystem(car);
			VEH(car)->AutoPilot.m_nCarMission = MISSION_NONE;
			VEH(car)->AutoPilot.m_nTempAction = TEMPACT_NONE;
			VEH(car)->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
			VEH(car)->AutoPilot.m_nCruiseSpeed = VEH(car)->AutoPilot.m_fMaxTrafficSpeed = 9.0f;
			VEH(car)->AutoPilot.m_nCurrentLane = VEH(car)->AutoPilot.m_nNextLane = 0;
			VEH(car)->bEngineOn = false;
			PHYS(car)->m_nZoneLevel = Zones_GetLevelFromPosition(*(ZonesPosition*)&pos);
			VEH(car)->bHasBeenOwnedByPlayer = true;
			if (SCR->m_bIsMissionScript)
				ENT(car)->bIsStaticWaitingForCollision = true;
			World_Add((CEntity*)car);
						// Access raw storage through the C store or pool API
			handle = CPool_GetIndex(Pools_GetVehiclePool(), car);
					}
		ScriptParams[0] = handle;
		StoreParameters(pIp, 1);
		if (SCR->m_bIsMissionScript)
			MissionCleanup_AddEntityToList(&TheScripts_MissionCleanUp, handle, CLEANUP_CAR);
		return 0;
	}
	case COMMAND_DELETE_CAR:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* car = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				if (car) {
			World_Remove((CEntity*)car);
			World_RemoveReferencesToDeletedObject((CEntity*)car);
			// Destroy and release the scripted vehicle without invoking C++ delete.
			Entity_DestructEntity((CEntity*)car);
						// Access raw storage through the C store or pool API
			CPool_Delete(Pools_GetVehiclePool(), car);
					}
		if (SCR->m_bIsMissionScript)
			MissionCleanup_RemoveEntityFromList(&TheScripts_MissionCleanUp, ScriptParams[0], CLEANUP_CAR);
		return 0;
	}
	case COMMAND_CAR_GOTO_COORDINATES:
	{
		CollectParameters(pIp, 4);
				// Access raw storage through the C store or pool API
		CVehicle* car = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(car);
		CVector pos = *(CVector*)&ScriptParams[1];
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		pos.z += Entity_GetDistanceFromCentreOfMassToBaseOfModel(ENT(car));
		if (CarCtrl_JoinCarWithRoadSystemGotoCoors(car, pos, false))
			VEH(car)->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_STRAIGHT;
		else
			VEH(car)->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS;
		ENTSTATUS(car, STATUS_PHYSICS);
		VEH(car)->bEngineOn = true;
		VEH(car)->AutoPilot.m_nCruiseSpeed = General_MaxInt(1, VEH(car)->AutoPilot.m_nCruiseSpeed);
		VEH(car)->AutoPilot.m_nAntiReverseTimer = (*Timer_GetTimeInMilliseconds());
		return 0;
	}
	case COMMAND_CAR_WANDER_RANDOMLY:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* car = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(car);
		CarCtrl_JoinCarWithRoadSystem(car);
		VEH(car)->AutoPilot.m_nCarMission = MISSION_CRUISE;
		VEH(car)->bEngineOn = true;
		VEH(car)->AutoPilot.m_nCruiseSpeed = General_MaxInt(1, VEH(car)->AutoPilot.m_nCruiseSpeed);
		VEH(car)->AutoPilot.m_nAntiReverseTimer = (*Timer_GetTimeInMilliseconds());
		return 0;
	}
	case COMMAND_CAR_SET_IDLE:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* car = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(car);
		VEH(car)->AutoPilot.m_nCarMission = MISSION_NONE;
		return 0;
	}
	case COMMAND_GET_CAR_COORDINATES:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* car = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(car);
		*(CVector*)&ScriptParams[0] = EntityPos(car);
		StoreParameters(pIp, 3);
		return 0;
	}
	case COMMAND_SET_CAR_COORDINATES:
	{
		CollectParameters(pIp, 4);
				// Access raw storage through the C store or pool API
		CVehicle* car = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(car);
		CVector pos = *(CVector*)&ScriptParams[1];
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		pos.z += Entity_GetDistanceFromCentreOfMassToBaseOfModel(ENT(car));
		ENT(car)->bIsStatic = false;
		/* Again weird usage of virtual functions. */
		if ((VEH(car)->m_vehType == VEHICLE_TYPE_BOAT)) {
			Entity_Teleport((CEntity*)car, &pos);
			TheScripts_ClearSpaceForMissionEntityP(&pos, (CEntity*)car);
		}
		else {
			Entity_Teleport((CEntity*)car, &pos);
			TheScripts_ClearSpaceForMissionEntityP(&pos, (CEntity*)car);
			/* May the following be inlined CCarCtrl function? */
			switch (VEH(car)->AutoPilot.m_nCarMission) {
			case MISSION_CRUISE:
				CarCtrl_JoinCarWithRoadSystem(car);
				break;
			case MISSION_RAMPLAYER_FARAWAY:
			case MISSION_RAMPLAYER_CLOSE:
			case MISSION_BLOCKPLAYER_FARAWAY:
			case MISSION_BLOCKPLAYER_CLOSE:
			case MISSION_BLOCKPLAYER_HANDBRAKESTOP:
				CarCtrl_JoinCarWithRoadSystemGotoCoors(car, PlayerCoors(), false);
				break;
			case MISSION_GOTOCOORDS:
			case MISSION_GOTOCOORDS_STRAIGHT:
				CarCtrl_JoinCarWithRoadSystemGotoCoors(car, *(CVector*)&VEH(car)->AutoPilot.m_vecDestinationCoors, false);
				break;
			case MISSION_GOTOCOORDS_ACCURATE:
			case MISSION_GOTO_COORDS_STRAIGHT_ACCURATE:
				CarCtrl_JoinCarWithRoadSystemGotoCoors(car, *(CVector*)&VEH(car)->AutoPilot.m_vecDestinationCoors, false);
				break;
			case MISSION_RAMCAR_FARAWAY:
			case MISSION_RAMCAR_CLOSE:
			case MISSION_BLOCKCAR_FARAWAY:
			case MISSION_BLOCKCAR_CLOSE:
			case MISSION_BLOCKCAR_HANDBRAKESTOP:
				CarCtrl_JoinCarWithRoadSystemGotoCoors(car, EntityPos(VEH(car)->AutoPilot.m_pTargetCar), false);
				break;
			default:
				break;
			}
		}
		return 0;
	}
	/*
	case COMMAND_IS_CAR_STILL_ALIVE:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* car = ((CVehicle*)CPool_GetAt(CPools::GetVehiclePool(), ScriptParams[0]));
				UpdateCompareFlag(car && car->GetStatus() != STATUS_WRECKED && ((VEH(car)->m_vehType == VEHICLE_TYPE_BOAT) || !PHYS(car)->bIsInWater));
		return 0;
	}
	*/
	case COMMAND_SET_CAR_CRUISE_SPEED:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* car = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(car);
		VEH(car)->AutoPilot.m_nCruiseSpeed = Min(*(float*)&ScriptParams[1], 60.0f * VEH(car)->pHandling->Transmission.fMaxCruiseVelocity);
		return 0;
	}
	case COMMAND_SET_CAR_DRIVING_STYLE:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* car = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(car);
		VEH(car)->AutoPilot.m_nDrivingStyle = (uint8)ScriptParams[1];
		return 0;
	}
	case COMMAND_SET_CAR_MISSION:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* car = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(car);
		VEH(car)->AutoPilot.m_nCarMission = (uint8)ScriptParams[1];
		VEH(car)->AutoPilot.m_nAntiReverseTimer = (*Timer_GetTimeInMilliseconds());
		VEH(car)->bEngineOn = true;
		return 0;
	}
	case COMMAND_IS_CAR_IN_AREA_2D:
	{
		CollectParameters(pIp, 6);
				// Access raw storage through the C store or pool API
		CVehicle* vehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(vehicle);
		float x1 = *(float*)&ScriptParams[1];
		float y1 = *(float*)&ScriptParams[2];
		float x2 = *(float*)&ScriptParams[3];
		float y2 = *(float*)&ScriptParams[4];
		UpdateCompareFlag(IsWithinArea2D(vehicle, x1, y1, x2, y2));
		if (ScriptParams[5])
			TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, x1, y1, x2, y2, MAP_Z_LOW_LIMIT);
		if (TheScripts_DbgFlag)
			TheScripts_DrawDebugSquare(x1, y1, x2, y2);
		return 0;
	}
	case COMMAND_IS_CAR_IN_AREA_3D:
	{
		CollectParameters(pIp, 8);
				// Access raw storage through the C store or pool API
		CVehicle* vehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(vehicle);
		float x1 = *(float*)&ScriptParams[1];
		float y1 = *(float*)&ScriptParams[2];
		float z1 = *(float*)&ScriptParams[3];
		float x2 = *(float*)&ScriptParams[4];
		float y2 = *(float*)&ScriptParams[5];
		float z2 = *(float*)&ScriptParams[6];
		UpdateCompareFlag(IsWithinArea3D(vehicle, x1, y1, z1, x2, y2, z2));
		if (ScriptParams[7])
			TheScripts_HighlightImportantArea((uintptr)self + SCR->m_nIp, x1, y1, x2, y2, (z1 + z2) / 2);
		if (TheScripts_DbgFlag)
			TheScripts_DrawDebugCube(x1, y1, z1, x2, y2, z2);
		return 0;
	}
	case COMMAND_SPECIAL_0:
	case COMMAND_SPECIAL_1:
	case COMMAND_SPECIAL_2:
	case COMMAND_SPECIAL_3:
	case COMMAND_SPECIAL_4:
	case COMMAND_SPECIAL_5:
	case COMMAND_SPECIAL_6:
	case COMMAND_SPECIAL_7:
		script_assert(0);
		return 0;
	case COMMAND_PRINT_BIG:
	{
		wchar* key = GetTextByKeyFromScript(pIp);
#ifdef MISSION_REPLAY
		if (strcmp((char*)&TheScripts_ScriptSpace[SCR->m_nIp - KEY_LENGTH_IN_SCRIPT], "M_FAIL") == 0) {
			if (AllowMissionReplay == MISSION_RETRY_STAGE_WAIT_FOR_TIMER_AFTER_RESTART)
				AllowMissionReplay = MISSION_RETRY_STAGE_NORMAL;
			if (RunningScript_CanAllowMissionReplay(self))
				AllowMissionReplay = MISSION_RETRY_STAGE_WAIT_FOR_SCRIPT_TO_TERMINATE;
		}
#endif
		CollectParameters(pIp, 2);
		Messages_AddBigMessage(key, ScriptParams[0], ScriptParams[1] - 1);
		return 0;
	}
	case COMMAND_PRINT:
	{
		wchar* key = GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 2);
		Messages_AddMessage(key, ScriptParams[0], ScriptParams[1]);
		return 0;
	}
	case COMMAND_PRINT_NOW:
	{
		wchar* key = GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 2);
		Messages_AddMessageJumpQ(key, ScriptParams[0], ScriptParams[1]);
		return 0;
	}
	/*
	case COMMAND_PRINT_SOON:
	{
		wchar* key = CTheScripts::GetTextByKeyFromScript(pIp);
		CollectParameters(pIp, 2);
		Messages_AddMessageSoon(key, ScriptParams[0], ScriptParams[1]);
		return 0;
	}
	*/
	case COMMAND_CLEAR_PRINTS:
		Messages_ClearMessages();
		return 0;
	case COMMAND_GET_TIME_OF_DAY:
		ScriptParams[0] = Clock_GetHours();
		ScriptParams[1] = Clock_GetMinutes();
		StoreParameters(pIp, 2);
		return 0;
	case COMMAND_SET_TIME_OF_DAY:
		CollectParameters(pIp, 2);
		Clock_SetGameClock(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_GET_MINUTES_TO_TIME_OF_DAY:
		CollectParameters(pIp, 2);
		ScriptParams[0] = Clock_GetGameClockMinutesUntil(ScriptParams[0], ScriptParams[1]);
		StoreParameters(pIp, 1);
		return 0;
	case COMMAND_IS_POINT_ON_SCREEN:
	{
		CollectParameters(pIp, 4);
		CVector pos = *(CVector*)&ScriptParams[0];
		if (pos.z <= -100)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		UpdateCompareFlag(Camera_IsSphereVisible(&pos, *(float*)&ScriptParams[3]));
		return 0;
	}
	case COMMAND_DEBUG_ON:
		TheScripts_DbgFlag = true;
		return 0;
	case COMMAND_DEBUG_OFF:
		TheScripts_DbgFlag = false;
		return 0;
	/*
	case COMMAND_RETURN_TRUE:
		UpdateCompareFlag(true);
		return 0;
	case COMMAND_RETURN_FALSE:
		UpdateCompareFlag(false);
		return 0;
	*/
	//case COMMAND_VAR_INT:
	default:
		script_assert(0);
		break;
	}
	return -1;
}

int8 RunningScript_ProcessCommands200To299(CRunningScript *self, int32 command)
{
	uint32 *pIp = &SCR->m_nIp; // rouz edit (Claude)
	switch (command) {
	/* Special commands.
	case COMMAND_VAR_FLOAT:
	case COMMAND_LVAR_INT:
	case COMMAND_LVAR_FLOAT:
	case COMMAND_LBRACKET:
	case COMMAND_RBRACKET:
	case COMMAND_REPEAT:
	case COMMAND_ENDREPEAT:
	case COMMAND_IF:
	case COMMAND_IFNOT:
	case COMMAND_ELSE:
	case COMMAND_ENDIF:
	case COMMAND_WHILE:
	case COMMAND_WHILENOT:
	case COMMAND_ENDWHILE:
	*/
	case COMMAND_ANDOR:
	{
		CollectParameters(pIp, 1);
		// Delegate to the C implementation
		int condResult = SCR->m_bCondResult;
		int result = ScriptBC_AndOr(ScriptParams[0], &SCR->m_nAndOrState, &condResult);
		SCR->m_bCondResult = condResult != 0;
		script_assert(result == SCRIPTBC_OK && "COMMAND_ANDOR: invalid ANDOR state");
		return 0;
	}
	case COMMAND_LAUNCH_MISSION:
	{
		CollectParameters(pIp, 1);
		CRunningScript* pNew = TheScripts_StartNewScript(ScriptParams[0]);
		pNew->m_bIsMissionScript = true;
		return 0;
	}
	case COMMAND_MISSION_HAS_FINISHED:
	{
		if (!SCR->m_bIsMissionScript)
			return 0;
		MissionCleanup_Process(&TheScripts_MissionCleanUp);
		return 0;
	}
	case COMMAND_STORE_CAR_CHAR_IS_IN:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* ped = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(ped);
		CVehicle* pCurrent = nil;
		if (PED(ped)->bInVehicle) {
			pCurrent = PED(ped)->m_pMyVehicle;
		}
		script_assert(pCurrent); // GetIndex(0) doesn't look good
				// Access raw storage through the C store or pool API
		int handle = CPool_GetIndex(Pools_GetVehiclePool(), pCurrent);
				if (handle != TheScripts_StoreVehicleIndex && SCR->m_bIsMissionScript){
						// Access raw storage through the C store or pool API
			CVehicle* pOld = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), TheScripts_StoreVehicleIndex));
						if (pOld){
				CarCtrl_RemoveFromInterestingVehicleList(pOld);
				if (VEH(pOld)->VehicleCreatedBy == MISSION_VEHICLE && TheScripts_StoreVehicleWasRandom){
					VEH(pOld)->VehicleCreatedBy = RANDOM_VEHICLE;
					VEH(pOld)->bIsLocked = false;
					CarCtrl_NumRandomCars++;
					CarCtrl_NumMissionCars--;
					MissionCleanup_RemoveEntityFromList(&TheScripts_MissionCleanUp, TheScripts_StoreVehicleIndex, CLEANUP_CAR);
				}
			}

			TheScripts_StoreVehicleIndex = handle;
			switch (VEH(pCurrent)->VehicleCreatedBy){
			case RANDOM_VEHICLE:
				VEH(pCurrent)->VehicleCreatedBy = MISSION_VEHICLE;
				CarCtrl_NumMissionCars++;
				CarCtrl_NumRandomCars--;
				TheScripts_StoreVehicleWasRandom = true;
				MissionCleanup_AddEntityToList(&TheScripts_MissionCleanUp, TheScripts_StoreVehicleIndex, CLEANUP_CAR);
				break;
			case PARKED_VEHICLE:
				VEH(pCurrent)->VehicleCreatedBy = MISSION_VEHICLE;
				CarCtrl_NumMissionCars++;
				CarCtrl_NumParkedCars--;
				TheScripts_StoreVehicleWasRandom = true;
				MissionCleanup_AddEntityToList(&TheScripts_MissionCleanUp, TheScripts_StoreVehicleIndex, CLEANUP_CAR);
				break;
			case MISSION_VEHICLE:
			case PERMANENT_VEHICLE:
				TheScripts_StoreVehicleWasRandom = false;
				break;
			default:
				break;
			}
		}
		ScriptParams[0] = TheScripts_StoreVehicleIndex;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_STORE_CAR_PLAYER_IS_IN:
	{
		CollectParameters(pIp, 1);
		CPed* ped = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		script_assert(ped);
		if (!PED(ped)->bInVehicle)
			return 0; // No value written to output variable
		CVehicle* pCurrent = PED(ped)->m_pMyVehicle;
		script_assert(pCurrent); // Here pCurrent shouldn't be NULL anyway
				// Access raw storage through the C store or pool API
		int handle = CPool_GetIndex(Pools_GetVehiclePool(), pCurrent);
				if (handle != TheScripts_StoreVehicleIndex && SCR->m_bIsMissionScript) {
						// Access raw storage through the C store or pool API
			CVehicle* pOld = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), TheScripts_StoreVehicleIndex));
						if (pOld){
				CarCtrl_RemoveFromInterestingVehicleList(pOld);
				if (VEH(pOld)->VehicleCreatedBy == MISSION_VEHICLE && TheScripts_StoreVehicleWasRandom){
					VEH(pOld)->VehicleCreatedBy = RANDOM_VEHICLE;
					VEH(pOld)->bIsLocked = false;
					CarCtrl_NumRandomCars++;
					CarCtrl_NumMissionCars--;
					MissionCleanup_RemoveEntityFromList(&TheScripts_MissionCleanUp, TheScripts_StoreVehicleIndex, CLEANUP_CAR);
				}
			}

			TheScripts_StoreVehicleIndex = handle;
			switch (VEH(pCurrent)->VehicleCreatedBy) {
			case RANDOM_VEHICLE:
				VEH(pCurrent)->VehicleCreatedBy = MISSION_VEHICLE;
				CarCtrl_NumMissionCars++;
				CarCtrl_NumRandomCars--;
				TheScripts_StoreVehicleWasRandom = true;
				MissionCleanup_AddEntityToList(&TheScripts_MissionCleanUp, TheScripts_StoreVehicleIndex, CLEANUP_CAR);
				break;
			case PARKED_VEHICLE:
				VEH(pCurrent)->VehicleCreatedBy = MISSION_VEHICLE;
				CarCtrl_NumMissionCars++;
				CarCtrl_NumParkedCars--;
				TheScripts_StoreVehicleWasRandom = true;
				MissionCleanup_AddEntityToList(&TheScripts_MissionCleanUp, TheScripts_StoreVehicleIndex, CLEANUP_CAR);
				break;
			case MISSION_VEHICLE:
			case PERMANENT_VEHICLE:
				TheScripts_StoreVehicleWasRandom = false;
				break;
			default:
				break;
			}
		}
		ScriptParams[0] = TheScripts_StoreVehicleIndex;
		StoreParameters(pIp, 1);
		return 0;
	}
	case COMMAND_IS_CHAR_IN_CAR:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
		CVehicle* pCheckedVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[1]));
				CVehicle* pActualVehicle = PED(pPed)->bInVehicle ? PED(pPed)->m_pMyVehicle : nil;
		UpdateCompareFlag(pActualVehicle && pActualVehicle == pCheckedVehicle);
		return 0;
	}
	case COMMAND_IS_PLAYER_IN_CAR:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CVehicle* pCheckedVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[1]));
				CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		UpdateCompareFlag(PED(pPed)->bInVehicle && PED(pPed)->m_pMyVehicle == pCheckedVehicle);
		return 0;
	}
	case COMMAND_IS_CHAR_IN_MODEL:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				CVehicle* pActualVehicle = PED(pPed)->bInVehicle ? PED(pPed)->m_pMyVehicle : nil;
		UpdateCompareFlag(pActualVehicle && ENT(pActualVehicle)->m_modelIndex == ScriptParams[1]);
		return 0;
	}
	case COMMAND_IS_PLAYER_IN_MODEL:
	{
		CollectParameters(pIp, 2);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		UpdateCompareFlag(PED(pPed)->bInVehicle && ENT(PED(pPed)->m_pMyVehicle)->m_modelIndex == ScriptParams[1]);
		return 0;
	}
	case COMMAND_IS_CHAR_IN_ANY_CAR:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				UpdateCompareFlag(PED(pPed)->bInVehicle && PED(pPed)->m_pMyVehicle);
		return 0;
	}
	case COMMAND_IS_PLAYER_IN_ANY_CAR:
	{
		CollectParameters(pIp, 1);
		CPed* pPed = (CPed*)World_Players[ScriptParams[0]].m_pPed;
		UpdateCompareFlag(PED(pPed)->bInVehicle && PED(pPed)->m_pMyVehicle);
		return 0;
	}
	case COMMAND_IS_BUTTON_PRESSED:
	{
		CollectParameters(pIp, 2);
		UpdateCompareFlag(RunningScript_GetPadState(self, ScriptParams[0], ScriptParams[1]) != 0);
		return 0;
	}
	/*
	case COMMAND_GET_PAD_STATE:
	{
		CollectParameters(pIp, 1);
		ScriptParams[0] = RunningScript_GetPadState(self, ScriptParams[0], ScriptParams[1]);
		StoreParameters(pIp, 1);
		return 0;
	}
	*/
	case COMMAND_LOCATE_PLAYER_ANY_MEANS_2D:
	case COMMAND_LOCATE_PLAYER_ON_FOOT_2D:
	case COMMAND_LOCATE_PLAYER_IN_CAR_2D:
	case COMMAND_LOCATE_STOPPED_PLAYER_ANY_MEANS_2D:
	case COMMAND_LOCATE_STOPPED_PLAYER_ON_FOOT_2D:
	case COMMAND_LOCATE_STOPPED_PLAYER_IN_CAR_2D:
		RunningScript_LocatePlayerCommand(self, command, pIp);
		return 0;
	case COMMAND_LOCATE_PLAYER_ANY_MEANS_CHAR_2D:
	case COMMAND_LOCATE_PLAYER_ON_FOOT_CHAR_2D:
	case COMMAND_LOCATE_PLAYER_IN_CAR_CHAR_2D:
		RunningScript_LocatePlayerCharCommand(self, command, pIp);
		return 0;
	case COMMAND_LOCATE_CHAR_ANY_MEANS_2D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_2D:
	case COMMAND_LOCATE_CHAR_IN_CAR_2D:
	case COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_2D:
	case COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_2D:
	case COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_2D:
		RunningScript_LocateCharCommand(self, command, pIp);
		return 0;
	case COMMAND_LOCATE_CHAR_ANY_MEANS_CHAR_2D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_CHAR_2D:
	case COMMAND_LOCATE_CHAR_IN_CAR_CHAR_2D:
		RunningScript_LocateCharCharCommand(self, command, pIp);
		return 0;
	case COMMAND_LOCATE_PLAYER_ANY_MEANS_3D:
	case COMMAND_LOCATE_PLAYER_ON_FOOT_3D:
	case COMMAND_LOCATE_PLAYER_IN_CAR_3D:
	case COMMAND_LOCATE_STOPPED_PLAYER_ANY_MEANS_3D:
	case COMMAND_LOCATE_STOPPED_PLAYER_ON_FOOT_3D:
	case COMMAND_LOCATE_STOPPED_PLAYER_IN_CAR_3D:
		RunningScript_LocatePlayerCommand(self, command, pIp);
		return 0;
	case COMMAND_LOCATE_PLAYER_ANY_MEANS_CHAR_3D:
	case COMMAND_LOCATE_PLAYER_ON_FOOT_CHAR_3D:
	case COMMAND_LOCATE_PLAYER_IN_CAR_CHAR_3D:
		RunningScript_LocatePlayerCharCommand(self, command, pIp);
		return 0;
	case COMMAND_LOCATE_CHAR_ANY_MEANS_3D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_3D:
	case COMMAND_LOCATE_CHAR_IN_CAR_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_3D:
		RunningScript_LocateCharCommand(self, command, pIp);
		return 0;
	case COMMAND_LOCATE_CHAR_ANY_MEANS_CHAR_3D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_CHAR_3D:
	case COMMAND_LOCATE_CHAR_IN_CAR_CHAR_3D:
		RunningScript_LocateCharCharCommand(self, command, pIp);
		return 0;
	case COMMAND_CREATE_OBJECT:
	{
		CollectParameters(pIp, 4);
		int mi = ScriptParams[0] >= 0 ? ScriptParams[0] : TheScripts_UsedObjectArray[-ScriptParams[0]].index;
		// Allocate the scripted object without invoking C++ new.
		CObjectPool *objectPool = Pools_GetObjectPool();
				// Access raw storage through the C store or pool API
		CObject* pObj = ((CObject*)CPool_New(objectPool));
		#ifdef FIX_BUGS
		if (!pObj) {
						// Access raw storage through the C store or pool API
			for (int32 i = 0; i < CPool_GetSize(objectPool); i++) {
				// Access raw storage through the C store or pool API
				CObject *existing = ((CObject*)CPool_GetSlot(objectPool, i));
							if (existing && OBJ(existing)->ObjectCreatedBy == TEMP_OBJECT) {
										// Access raw storage through the C store or pool API
					int32 handle = CPool_GetIndex(objectPool, existing);
										World_Remove((CEntity*)existing);
					Entity_DestructEntity((CEntity*)existing);
										// Access raw storage through the C store or pool API
					CPool_Delete(objectPool, existing);
					pObj = ((CObject*)CPool_NewAt(objectPool, handle));
										break;
				}
			}
		}
		if (pObj)
#endif
			Object_Construct(pObj, mi, false);
		assert(pObj);
		OBJ(pObj)->ObjectCreatedBy = MISSION_OBJECT;
		CVector pos = *(CVector*)&ScriptParams[1];
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		pos.z += Entity_GetDistanceFromCentreOfMassToBaseOfModel(ENT(pObj));
		SetEntityPos(pObj, pos);
		Placeable_SetOrientation(Entity_GetPlaceable((CEntity*)pObj), 0.0f, 0.0f, 0.0f);
		Matrix_UpdateRW(MAT(pObj));
		Entity_UpdateRwFrame((CEntity*)pObj);
		SimpleModelInfoC* pModelInfo = (SimpleModelInfoC*)ModelRegistry_Get(mi); // rouz edit (Claude)
		if ((pModelInfo->base.m_type == MITYPE_SIMPLE || pModelInfo->base.m_type == MITYPE_TIME) && pModelInfo->simple.m_isBigBuilding) // rouz edit (Claude)
			Entity_SetupBigBuilding((CEntity*)pObj);
		TheScripts_ClearSpaceForMissionEntityP(&pos, (CEntity*)pObj);
		World_Add((CEntity*)pObj);
				// Access raw storage through the C store or pool API
		ScriptParams[0] = CPool_GetIndex(Pools_GetObjectPool(), pObj);
				StoreParameters(pIp, 1);
		if (SCR->m_bIsMissionScript)
			MissionCleanup_AddEntityToList(&TheScripts_MissionCleanUp, ScriptParams[0], CLEANUP_OBJECT);
		return 0;
	}
	case COMMAND_DELETE_OBJECT:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CObject* pObj = ((CObject*)CPool_GetAt(Pools_GetObjectPool(), ScriptParams[0]));
				if (pObj){
			World_Remove((CEntity*)pObj);
			World_RemoveReferencesToDeletedObject((CEntity*)pObj);
			// Destroy and release the scripted object without invoking C++ delete.
			Entity_DestructEntity((CEntity*)pObj);
						// Access raw storage through the C store or pool API
			CPool_Delete(Pools_GetObjectPool(), pObj);
					}
		if (SCR->m_bIsMissionScript)
			MissionCleanup_RemoveEntityFromList(&TheScripts_MissionCleanUp, ScriptParams[0], CLEANUP_OBJECT);
		return 0;
	}
	case COMMAND_ADD_SCORE:
		CollectParameters(pIp, 2);
		World_Players[ScriptParams[0]].m_nMoney += ScriptParams[1];
		if (World_Players[ScriptParams[0]].m_nMoney < 0)
			World_Players[ScriptParams[0]].m_nMoney = 0;
		return 0;
	case COMMAND_IS_SCORE_GREATER:
		CollectParameters(pIp, 2);
		UpdateCompareFlag(World_Players[ScriptParams[0]].m_nMoney > ScriptParams[1]);
		return 0;
	case COMMAND_STORE_SCORE:
		CollectParameters(pIp, 1);
		ScriptParams[0] = World_Players[ScriptParams[0]].m_nMoney;
		StoreParameters(pIp, 1);
		return 0;
	case COMMAND_GIVE_REMOTE_CONTROLLED_CAR_TO_PLAYER:
	{
		CollectParameters(pIp, 5);
		CVector pos = *(CVector*)&ScriptParams[1];
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		Remote_GivePlayerRemoteControlledCar(pos.x, pos.y, pos.z, DEGTORAD(*(float*)&ScriptParams[4]), MI_RCBANDIT); // rouz edit (ChatGPT)
		return 0;
	}
	case COMMAND_ALTER_WANTED_LEVEL:
		CollectParameters(pIp, 2);
		PlayerPed_SetWantedLevel(World_Players[ScriptParams[0]].m_pPed, ScriptParams[1]);
		return 0;
	case COMMAND_ALTER_WANTED_LEVEL_NO_DROP:
		CollectParameters(pIp, 2);
		PlayerPed_SetWantedLevelNoDrop(World_Players[ScriptParams[0]].m_pPed, ScriptParams[1]);
		return 0;
	case COMMAND_IS_WANTED_LEVEL_GREATER:
		CollectParameters(pIp, 2);
		UpdateCompareFlag(Wanted_GetWantedLevel(PLAYER(World_Players[ScriptParams[0]].m_pPed)->m_pWanted) > ScriptParams[1]);
		return 0;
	case COMMAND_CLEAR_WANTED_LEVEL:
		CollectParameters(pIp, 1);
		PlayerPed_SetWantedLevel(World_Players[ScriptParams[0]].m_pPed, 0);
		return 0;
	case COMMAND_SET_DEATHARREST_STATE:
		CollectParameters(pIp, 1);
		SCR->m_bDeatharrestEnabled = (ScriptParams[0] == 1);
		return 0;
	case COMMAND_HAS_DEATHARREST_BEEN_EXECUTED:
		UpdateCompareFlag(SCR->m_bDeatharrestExecuted);
		return 0;
	/*
	case COMMAND_ADD_AMMO_TO_PLAYER:
	{
		CollectParameters(pIp, 3);
		CWorld::Ped_GrantAmmo(Players[ScriptParams[0]].m_pPed, (eWeaponType)ScriptParams[1], ScriptParams[2]);
		return 0;
	}
	*/
	case COMMAND_ADD_AMMO_TO_CHAR:
	{
		CollectParameters(pIp, 3);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		Ped_GrantAmmo(pPed, (eWeaponType)ScriptParams[1], ScriptParams[2]);
		return 0;
	}
	//case COMMAND_ADD_AMMO_TO_CAR:
	//case COMMAND_IS_PLAYER_STILL_ALIVE:
	case COMMAND_IS_PLAYER_DEAD:
		CollectParameters(pIp, 1);
		UpdateCompareFlag(World_Players[ScriptParams[0]].m_WBState == WBSTATE_WASTED);
		return 0;
	case COMMAND_IS_CHAR_DEAD:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				UpdateCompareFlag(!pPed || Ped_DyingOrDead(pPed));
		return 0;
	}
	case COMMAND_IS_CAR_DEAD:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				UpdateCompareFlag(!pVehicle || ENT(pVehicle)->m_status == STATUS_WRECKED || VEH(pVehicle)->bIsDrowning);
		return 0;
	}
	case COMMAND_SET_CHAR_THREAT_SEARCH:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		PED(pPed)->m_fearFlags |= ScriptParams[1];
		return 0;
	}
	//case COMMAND_SET_CHAR_THREAT_REACTION:
	case COMMAND_SET_CHAR_OBJ_NO_OBJ:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		PED(pPed)->bScriptObjectiveCompleted = false;
		Ped_ClearObjective(pPed);
		return 0;
	}
	//case COMMAND_ORDER_DRIVER_OUT_OF_CAR:
	//case COMMAND_ORDER_CHAR_TO_DRIVE_CAR:
	//case COMMAND_ADD_PATROL_POINT:
	//case COMMAND_IS_PLAYER_IN_GANGZONE:
	case COMMAND_IS_PLAYER_IN_ZONE:
	{
		CollectParameters(pIp, 1);
		CPlayerInfo* pPlayer = &World_Players[ScriptParams[0]];
		char label[12];
		ReadTextLabelFromScript(pIp, label);
		int zoneToCheck = Zones_FindZoneByLabelAndReturnIndex(label, ZONE_DEFAULT);
		if (zoneToCheck != -1)
			SCR->m_nIp += KEY_LENGTH_IN_SCRIPT; /* why only if zone != -1? */
		CVector pos = *PlayerInfo_GetPosP(pPlayer);
		CZone* pZone = Zones_GetNavigationZone(zoneToCheck);
		UpdateCompareFlag(Zones_PointLiesWithinZone(*(ZonesPosition*)&pos, pZone));
		return 0;
	}
	case COMMAND_IS_PLAYER_PRESSING_HORN:
		CollectParameters(pIp, 1);
		UpdateCompareFlag(PED(World_Players[ScriptParams[0]].m_pPed)->m_nPedState == PED_DRIVING &&
			Pad_GetHorn(Pad_GetPad(ScriptParams[0])));
		return 0;
	case COMMAND_HAS_CHAR_SPOTTED_PLAYER:
	{
		CollectParameters(pIp, 2);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		UpdateCompareFlag(Ped_OurPedCanSeeThisOne(pPed, (CEntity*)World_Players[ScriptParams[1]].m_pPed, false));
		return 0;
	}
#ifdef SUPPORT_GINPUT_SCRIPT
	case COMMAND_HAS_PAD_IN_HANDS:
		UpdateCompareFlag(Input_affectedByController); // rouz edit (ChatGPT)
		return 0;
#else
	//case COMMAND_ORDER_CHAR_TO_BACKDOOR:
#endif
	//case COMMAND_ADD_CHAR_TO_GANG:
	case COMMAND_IS_CHAR_OBJECTIVE_PASSED:
	{
		CollectParameters(pIp, 1);
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetAt(Pools_GetPedPool(), ScriptParams[0]));
				script_assert(pPed);
		UpdateCompareFlag(PED(pPed)->bScriptObjectiveCompleted);
		return 0;
	}
	/* Not implemented.
	case COMMAND_SET_CHAR_DRIVE_AGGRESSION:
	case COMMAND_SET_CHAR_MAX_DRIVESPEED:
	*/
	case COMMAND_CREATE_CHAR_INSIDE_CAR:
	{
		CollectParameters(pIp, 3);
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetAt(Pools_GetVehiclePool(), ScriptParams[0]));
				script_assert(pVehicle);
		switch (ScriptParams[2]) {
		case MI_COP:
			if (ScriptParams[1] == PEDTYPE_COP)
				ScriptParams[2] = COP_STREET;
			break;
		case MI_SWAT:
			if (ScriptParams[1] == PEDTYPE_COP)
				ScriptParams[2] = COP_SWAT;
			break;
		case MI_FBI:
			if (ScriptParams[1] == PEDTYPE_COP)
				ScriptParams[2] = COP_FBI;
			break;
		case MI_ARMY:
			if (ScriptParams[1] == PEDTYPE_COP)
				ScriptParams[2] = COP_ARMY;
			break;
		case MI_MEDIC:
			if (ScriptParams[1] == PEDTYPE_EMERGENCY)
				ScriptParams[2] = PEDTYPE_EMERGENCY;
			break;
		case MI_FIREMAN:
			if (ScriptParams[1] == PEDTYPE_FIREMAN)
				ScriptParams[2] = PEDTYPE_FIREMAN;
			break;
		default:
			break;
		}
		CPed* pPed;
		if (ScriptParams[1] == PEDTYPE_COP) {
			// Allocate the scripted driver cop without invoking C++ new.
						// Access raw storage through the C store or pool API
			pPed = ((CPed*)CPool_New(Pools_GetPedPool()));
						assert(pPed);
			CopPed_ConstructInSlot(pPed, ScriptParams[2], 0);
		} else if (ScriptParams[1] == PEDTYPE_EMERGENCY || ScriptParams[1] == PEDTYPE_FIREMAN) {
			// Allocate the scripted driver emergency ped without invoking C++ new.
						// Access raw storage through the C store or pool API
			pPed = ((CPed*)CPool_New(Pools_GetPedPool()));
						assert(pPed);
			EmergencyPed_ConstructInSlot(pPed, ScriptParams[2]);
		} else {
			// Allocate the scripted driver civilian ped without invoking C++ new.
						// Access raw storage through the C store or pool API
			pPed = ((CPed*)CPool_New(Pools_GetPedPool()));
						assert(pPed);
			CivilianPed_ConstructInSlot(pPed, ScriptParams[1], ScriptParams[2]);
		}
		PED(pPed)->CharCreatedBy = MISSION_CHAR;
		PED(pPed)->bRespondsToThreats = false;
		PED(pPed)->bAllowMedicsToReviveMe = false;
		PED(pPed)->bIsPlayerFriend = false;
		if (VEH(pVehicle)->bIsBus)
			PED(pPed)->bRenderPedInCar = false;
		SetEntityPos(pPed, EntityPos(pVehicle));
		Placeable_SetOrientation(Entity_GetPlaceable((CEntity*)pPed), 0.0f, 0.0f, 0.0f);
		Ped_SetPedState((CEntity*)pPed, PED_DRIVING);
		Population_nTotalMissionPeds++; // rouz edit (ChatGPT)
		script_assert(!VEH(pVehicle)->pDriver);
		VEH(pVehicle)->pDriver = pPed;
		Entity_RegisterReference((CEntity*)VEH(pVehicle)->pDriver, (CEntity**)&VEH(pVehicle)->pDriver);
		PED(pPed)->m_pMyVehicle = pVehicle;
		Entity_RegisterReference((CEntity*)PED(pPed)->m_pMyVehicle, (CEntity**)&PED(pPed)->m_pMyVehicle);
		PED(pPed)->bInVehicle = true;
		ENTSTATUS(pVehicle, STATUS_PHYSICS);
		if (!(VEH(pVehicle)->m_vehType == VEHICLE_TYPE_BOAT))
			VEH(pVehicle)->AutoPilot.m_nCarMission = MISSION_CRUISE;
		VEH(pVehicle)->bEngineOn = true;
		ENT(pPed)->bUsesCollision = false;
		Ped_AddInCarAnims(pPed, pVehicle, true);
		PHYS(pPed)->m_nZoneLevel = Zones_GetLevelFromPosition(*(ZonesPosition*)&MAT(pPed)->px);
		World_Add((CEntity*)pPed);
				// Access raw storage through the C store or pool API
		ScriptParams[0] = CPool_GetIndex(Pools_GetPedPool(), pPed);
				StoreParameters(pIp, 1);
		if (SCR->m_bIsMissionScript)
			MissionCleanup_AddEntityToList(&TheScripts_MissionCleanUp, ScriptParams[0], CLEANUP_CHAR);
		return 0;
	}
	case COMMAND_WARP_PLAYER_FROM_CAR_TO_COORD:
	{
		CollectParameters(pIp, 4);
		CVector pos = *(CVector*)&ScriptParams[1];
		CPlayerInfo* pPlayer = &World_Players[ScriptParams[0]];
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = World_FindGroundZForCoord(pos.x, pos.y);
		if (PED(pPlayer->m_pPed)->bInVehicle){
			script_assert(PED(pPlayer->m_pPed)->m_pMyVehicle);
			if (VEH(PED(pPlayer->m_pPed)->m_pMyVehicle)->bIsBus)
				PED(pPlayer->m_pPed)->bRenderPedInCar = true;
			if (VEH(PED(pPlayer->m_pPed)->m_pMyVehicle)->pDriver == (CPed*)pPlayer->m_pPed){
				Vehicle_RemoveDriver(PED(pPlayer->m_pPed)->m_pMyVehicle);
				ENTSTATUS(PED(pPlayer->m_pPed)->m_pMyVehicle, STATUS_ABANDONED);
				VEH(PED(pPlayer->m_pPed)->m_pMyVehicle)->bEngineOn = false;
				VEH(PED(pPlayer->m_pPed)->m_pMyVehicle)->AutoPilot.m_nCruiseSpeed = 0;
			}else{
				Vehicle_RemovePassenger(PED(pPlayer->m_pPed)->m_pMyVehicle, (CPed*)pPlayer->m_pPed);
			}
		}
		Ped_RemoveInCarAnims((CPed*)pPlayer->m_pPed);
		PED(pPlayer->m_pPed)->bInVehicle = false;
		PED(pPlayer->m_pPed)->m_pMyVehicle = nil;
		Ped_SetPedState((CEntity*)pPlayer->m_pPed, PED_IDLE);
		ENT(pPlayer->m_pPed)->bUsesCollision = true;
		MOVESPEED(pPlayer->m_pPed) = Vec3(0.0f, 0.0f, 0.0f);
		Ped_ReplaceWeaponWhenExitingVehicle((CPed*)pPlayer->m_pPed);
		if (PED(pPlayer->m_pPed)->m_pVehicleAnim)
			PED(pPlayer->m_pPed)->m_pVehicleAnim->blendDelta = -1000.0f;
		PED(pPlayer->m_pPed)->m_pVehicleAnim = nil;
		Ped_SetMoveState((CEntity*)pPlayer->m_pPed, PEDMOVE_NONE);
		// Use the complete C animation manager at the original call boundary
		AnimManager_BlendAnimation((RpClump*)ENT(pPlayer->m_pPed)->m_rwObject, PED(pPlayer->m_pPed)->m_animGroup, ANIM_STD_IDLE, 1000.0f);
		Ped_RestartNonPartialAnims((CPed*)pPlayer->m_pPed);
		AudioPlayerEngine_Left(&AudioManager);
		pos.z += Entity_GetDistanceFromCentreOfMassToBaseOfModel(ENT(pPlayer->m_pPed));
		Entity_Teleport((CEntity*)pPlayer->m_pPed, &pos);
		TheScripts_ClearSpaceForMissionEntityP(&pos, (CEntity*)pPlayer->m_pPed);
		return 0;
	}
	//case COMMAND_MAKE_CHAR_DO_NOTHING:
	default:
		script_assert(0);
		break;
	}
	return -1;
}

#ifdef MISSION_REPLAY

bool RunningScript_CanAllowMissionReplay(CRunningScript *self)
{
	if (AllowMissionReplay != MISSION_RETRY_STAGE_NORMAL)
		return false;
	for (int i = 0; i < ARRAY_SIZE(MissionScripts); i++) {
		if (!General_faststricmp(SCR->m_abScriptName, MissionScripts[i]))
			return true;
	}
	return false;
}

uint32 AddExtraDeathDelay()
{
	return 1000;
}

void RetryMission(int type, int unk)
{
	if (type == MISSION_RETRY_TYPE_SUGGEST_TO_PLAYER) {
		doingMissionRetry = true;
		Frontend_RequestMissionRetry(); // rouz edit (Claude)
	}
	else if (type == MISSION_RETRY_TYPE_BEGIN_RESTARTING) {
		doingMissionRetry = false;
		AllowMissionReplay = MISSION_RETRY_STAGE_START_RESTARTING;
		MissionCleanup_Process(&TheScripts_MissionCleanUp);
	}
}

#endif

//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)

//+ rouz edit (Claude)
// The name of the first active script, nil without one
const char *
TheScripts_GetActiveScriptName(void)
{
	return TheScripts_pActiveScripts ? TheScripts_pActiveScripts->m_abScriptName : nil;
}

// The index of a script in the array of all scripts
int32 TheScripts_GetScriptIndex(CRunningScript *script)
{
	return (int32)(script - TheScripts_ScriptsArray);
}

// Mission cleanup and car checks for the other C files
void
TheScripts_MissionCleanUpAddEntityToList(int32 id, uint8 type)
{
	MissionCleanup_AddEntityToList(&TheScripts_MissionCleanUp, id, type);
}

void
TheScripts_MissionCleanUpRemoveEntityFromList(int32 id, uint8 type)
{
	MissionCleanup_RemoveEntityFromList(&TheScripts_MissionCleanUp, id, type);
}

void
TheScripts_UpsideDownCarsAddCarToCheck(int32 id)
{
	UpsideDownCarCheck_AddCarToCheck(&TheScripts_UpsideDownCars, id);
}

void
TheScripts_UpsideDownCarsRemoveCarFromCheck(int32 id)
{
	UpsideDownCarCheck_RemoveCarFromCheck(&TheScripts_UpsideDownCars, id);
}

bool
TheScripts_UpsideDownCarsHasCarBeenUpsideDownForAWhile(int32 id)
{
	return UpsideDownCarCheck_HasCarBeenUpsideDownForAWhile(&TheScripts_UpsideDownCars, id);
}

void
TheScripts_StuckCarsAddCarToCheck(int32 id, float radius, uint32 time)
{
	StuckCarCheck_AddCarToCheck(&TheScripts_StuckCars, id, radius, time);
}

void
TheScripts_StuckCarsRemoveCarFromCheck(int32 id)
{
	StuckCarCheck_RemoveCarFromCheck(&TheScripts_StuckCars, id);
}

bool
TheScripts_StuckCarsHasCarBeenStuckForAWhile(int32 id)
{
	return StuckCarCheck_HasCarBeenStuckForAWhile(&TheScripts_StuckCars, id);
}
//- rouz edit (Claude)
