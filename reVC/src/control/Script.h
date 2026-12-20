//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CBuilding CBuilding;
typedef struct CEntity CEntity;
typedef struct CObject CObject;
typedef struct CPed CPed;
typedef struct CPlayerInfo CPlayerInfo;
typedef struct CStoredLine CStoredLine;
typedef struct CVehicle CVehicle;
typedef struct CRunningScript CRunningScript;
#endif // rouz edit (Claude)
#include "Font.h"
#include "PedType.h"
#include "Text.h"
#include "Sprite2d.h"
#include "ScriptBytecode.h"

#ifdef __cplusplus // rouz edit (Claude)
class CEntity;
class CBuilding;
class CPhysical;
class CVehicle;
class CPed;
class CObject;
class CPlayerInfo;

struct CRunningScript; // rouz edit (Claude)
#endif // rouz edit (Claude)

//+ rouz edit (Claude)
#ifdef __cplusplus
extern "C" {
#endif
extern int32 ScriptParams[32];

void FlushLog();
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
#define script_assert(_Expression) FlushLog(); assert(_Expression);

#define PICKUP_PLACEMENT_OFFSET (0.5f)
#define PED_FIND_Z_OFFSET (5.0f)
#define COP_PED_FIND_Z_OFFSET (10.0f)

#define UPSIDEDOWN_UP_THRESHOLD (-0.97f)
#define UPSIDEDOWN_MOVE_SPEED_THRESHOLD (0.01f)
#define UPSIDEDOWN_TURN_SPEED_THRESHOLD (0.02f)
#define UPSIDEDOWN_TIMER_THRESHOLD (1000)

#define SPHERE_MARKER_R (252)
#define SPHERE_MARKER_G (138)
#define SPHERE_MARKER_B (242)
#define SPHERE_MARKER_A (228)
#define SPHERE_MARKER_PULSE_PERIOD 2048
#define SPHERE_MARKER_PULSE_FRACTION 0.1f

#ifdef USE_PRECISE_MEASUREMENT_CONVERTION
#define MILES_IN_METER (0.000621371192f)
#define METERS_IN_FOOT (0.3048f)
#define FEET_IN_METER (3.28084f)
#else
#define MILES_IN_METER (1 / 1670.f)
#define METERS_IN_FOOT (0.3f)
#define FEET_IN_METER (3.33f)
#endif

#define KEY_LENGTH_IN_SCRIPT (8)

//#define GTA_SCRIPT_COLLECTIVE

//+ rouz edit (Claude): the same data for C
typedef struct intro_script_rectangle
{
	bool m_bIsUsed;
	bool m_bBeforeFade;
	int16 m_nTextureId;
	CRect m_sRect;
	CRGBA m_sColor;
} intro_script_rectangle;
//- rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct cleanup_entity_struct cleanup_entity_struct;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct upsidedown_car_data upsidedown_car_data;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct tCollectiveData tCollectiveData;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct tUsedObject tUsedObject;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct tBuildingSwap tBuildingSwap;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct cleanup_entity_struct cleanup_entity_struct;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct upsidedown_car_data upsidedown_car_data;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct tUsedObject tUsedObject;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct tBuildingSwap tBuildingSwap;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct cleanup_entity_struct cleanup_entity_struct;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct upsidedown_car_data upsidedown_car_data;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct tUsedObject tUsedObject;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct tBuildingSwap tBuildingSwap;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CStoredLine CStoredLine;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct cleanup_entity_struct cleanup_entity_struct;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct upsidedown_car_data upsidedown_car_data;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct tUsedObject tUsedObject;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct tBuildingSwap tBuildingSwap;
#endif // rouz edit (Claude)

VALIDATE_SIZE(intro_script_rectangle, 0x18);

enum {
	SCRIPT_TEXT_MAX_LENGTH = 100
};

//+ rouz edit (Claude): the same data for C
typedef struct intro_text_line
{
	float m_fScaleX;
	float m_fScaleY;
	CRGBA m_sColor;
	bool m_bJustify;
	bool m_bCentered;
	bool m_bBackground;
	bool m_bBackgroundOnly;
	float m_fWrapX;
	float m_fCenterSize;
	CRGBA m_sBackgroundColor;
	bool m_bTextProportional;
	bool m_bTextBeforeFade;
	bool m_bRightJustify;
	int32 m_nFont;
	float m_fAtX;
	float m_fAtY;
	wchar m_Text[SCRIPT_TEXT_MAX_LENGTH];
} intro_text_line;
//- rouz edit (Claude)

VALIDATE_SIZE(intro_text_line, 0x414);

//+ rouz edit (Claude): the same data for C
typedef struct script_sphere_struct
{
	bool m_bInUse;
	uint16 m_Index;
	uint32 m_Id;
	CVector m_vecCenter;
	float m_fRadius;
} script_sphere_struct;
//- rouz edit (Claude)

struct CStoredLine
{
	CVector vecInf;
	CVector vecSup;
	uint32 color1;
	uint32 color2;
};

enum {
	CLEANUP_UNUSED = 0,
	CLEANUP_CAR,
	CLEANUP_CHAR,
	CLEANUP_OBJECT
};

typedef struct cleanup_entity_struct // rouz edit (Claude)
{
	uint8 type;
	int32 id;
} cleanup_entity_struct; // rouz edit (Claude)

enum {
	MAX_CLEANUP = 50,
	MAX_UPSIDEDOWN_CAR_CHECKS = 6,
	MAX_STUCK_CAR_CHECKS = 16
};

//+ rouz edit (Claude): plain data, the functions are in Script.c
typedef struct CMissionCleanup
{
	cleanup_entity_struct m_sEntities[MAX_CLEANUP];
	uint8 m_nCount;
} CMissionCleanup;
//- rouz edit (Claude)

typedef struct upsidedown_car_data // rouz edit (Claude)
{
	int32 m_nVehicleIndex;
	uint32 m_nUpsideDownTimer;
} upsidedown_car_data; // rouz edit (Claude)

//+ rouz edit (Claude): plain data, the functions are in Script.c
typedef struct CUpsideDownCarCheck
{
	upsidedown_car_data m_sCars[MAX_UPSIDEDOWN_CAR_CHECKS];
} CUpsideDownCarCheck;

typedef struct stuck_car_data
{
	int32 m_nVehicleIndex;
	CVector m_vecPos;
	int32 m_nLastCheck;
	float m_fRadius;
	uint32 m_nStuckTime;
	bool m_bStuck;
} stuck_car_data;

typedef struct CStuckCarCheck
{
	stuck_car_data m_sCars[MAX_STUCK_CAR_CHECKS];
} CStuckCarCheck;
//- rouz edit (Claude)

enum {
	ARGUMENT_END = 0,
	ARGUMENT_INT32,
	ARGUMENT_GLOBALVAR,
	ARGUMENT_LOCALVAR,
	ARGUMENT_INT8,
	ARGUMENT_INT16,
	ARGUMENT_FLOAT
};

struct tCollectiveData
{
	int32 colIndex;
	int32 pedIndex;
};

enum {
	USED_OBJECT_NAME_LENGTH = 24
};

struct tUsedObject
{
	char name[USED_OBJECT_NAME_LENGTH];
	int32 index;
};

struct tBuildingSwap
{
	CBuilding* m_pBuilding;
	int32 m_nNewModel;
	int32 m_nOldModel;
};


enum {
	MAX_STACK_DEPTH = 6,
	NUM_LOCAL_VARS = 16,
	NUM_TIMERS = 2
};

//+ rouz edit (Claude)
// The fields of a running script, a plain struct for C and C++
struct CRunningScript {
	CRunningScript* next;
	CRunningScript* prev;
	char m_abScriptName[8];
	uint32 m_nIp;
	uint32 m_anStack[MAX_STACK_DEPTH];
	uint16 m_nStackPointer;
	int32 m_anLocalVariables[NUM_LOCAL_VARS + NUM_TIMERS];
	bool m_bIsActive;
	bool m_bCondResult;
	bool m_bIsMissionScript;
	bool m_bSkipWakeTime;
	uint32 m_nWakeTime;
	uint16 m_nAndOrState;
	bool m_bNotFlag;
	bool m_bDeatharrestEnabled;
	bool m_bDeatharrestExecuted;
	bool m_bMissionFlag;
};
typedef struct CRunningScript CRunningScriptData;

// Running script members that C files call, defined in Script.cpp and the ScriptN files
#ifdef __cplusplus
extern "C" {
#endif
void RunningScript_CollectParameters(CRunningScript *self, uint32 *pIp, int16 total);
void RunningScript_StoreParameters(CRunningScript *self, uint32 *pIp, int16 number);
void RunningScript_UpdateCompareFlag(CRunningScript *self, bool flag);
bool RunningScript_ThisIsAValidRandomPed(CRunningScript *self, uint32 pedtype, int civ, int gang, int criminal);
//+ rouz edit (Claude)
bool RunningScript_ThisIsAValidRandomCop(CRunningScript *self, uint32 mi, int cop, int swat, int fbi, int army, int miami);
int8 RunningScript_ProcessCommands800To899(CRunningScript *self, int32 command); // rouz edit (Claude)
int8 RunningScript_ProcessCommands900To999(CRunningScript *self, int32 command); // rouz edit (Claude)
int8 RunningScript_ProcessCommands1000To1099(CRunningScript *self, int32 command);
int8 RunningScript_ProcessCommands1100To1199(CRunningScript *self, int32 command);
void RunningScript_RemoveScriptFromList(CRunningScript *self, CRunningScript **list);
void RunningScript_AddScriptToList(CRunningScript *self, CRunningScript **list);
void RunningScript_LocateCharObjectCommand(CRunningScript *self, int32 command, uint32 *pIp);
//- rouz edit (Claude)
int8 RunningScript_ProcessCommands1400To1499(CRunningScript *self, int32 command);
int8 RunningScript_ProcessCommands1200To1299(CRunningScript *self, int32 command); // rouz edit (Claude)
int8 RunningScript_ProcessCommands1300To1399(CRunningScript *self, int32 command); // rouz edit (Claude)
int32 RunningScript_CollectNextParameterWithoutIncreasingPC(CRunningScript *self, uint32 ip); // rouz edit (Claude)
int32 *RunningScript_GetPointerToScriptVariable(CRunningScript *self, uint32 *pIp, int16 type); // rouz edit (Claude)
void RunningScript_LocateObjectCommand(CRunningScript *self, int32 command, uint32 *pIp); // rouz edit (Claude)
void RunningScript_ObjectInAreaCheckCommand(CRunningScript *self, int32 command, uint32 *pIp); // rouz edit (Claude)
void TheScripts_MissionCleanUpAddEntityToList(int32 id, uint8 type);
//+ rouz edit (Claude)
void TheScripts_MissionCleanUpRemoveEntityFromList(int32 id, uint8 type);
void TheScripts_UpsideDownCarsAddCarToCheck(int32 id);
void TheScripts_UpsideDownCarsRemoveCarFromCheck(int32 id);
bool TheScripts_UpsideDownCarsHasCarBeenUpsideDownForAWhile(int32 id);
void TheScripts_StuckCarsAddCarToCheck(int32 id, float radius, uint32 time); // rouz edit (Claude)
void TheScripts_StuckCarsRemoveCarFromCheck(int32 id); // rouz edit (Claude)
bool TheScripts_StuckCarsHasCarBeenStuckForAWhile(int32 id); // rouz edit (Claude)
int8 RunningScript_ProcessCommands300To399(CRunningScript *self, int32 command);
int8 RunningScript_ProcessCommands400To499(CRunningScript *self, int32 command);
void RunningScript_PlayerInAreaCheckCommand(CRunningScript *self, int32 command, uint32 *pIp);
//+ rouz edit (Claude)
void RunningScript_LocatePlayerCarCommand(CRunningScript *self, int32 command, uint32 *pIp);
void RunningScript_LocateCharCarCommand(CRunningScript *self, int32 command, uint32 *pIp);
void RunningScript_PlayerInAngledAreaCheckCommand(CRunningScript *self, int32 command, uint32 *pIp);
bool RunningScript_CheckDamagedWeaponType(CRunningScript *self, int32 actual, int32 type);
int8 RunningScript_ProcessCommands500To599(CRunningScript *self, int32 command);
int8 RunningScript_ProcessCommands600To699(CRunningScript *self, int32 command);
int8 RunningScript_ProcessCommands700To799(CRunningScript *self, int32 command);
//- rouz edit (Claude)
void RunningScript_CharInAreaCheckCommand(CRunningScript *self, int32 command, uint32 *pIp);
void RunningScript_CarInAreaCheckCommand(CRunningScript *self, int32 command, uint32 *pIp);
void RunningScript_LocateCarCommand(CRunningScript *self, int32 command, uint32 *pIp);
//+ rouz edit (Claude)
void RunningScript_LocatePlayerCommand(CRunningScript *self, int32 command, uint32 *pIp);
void RunningScript_LocatePlayerCharCommand(CRunningScript *self, int32 command, uint32 *pIp);
void RunningScript_LocateCharCommand(CRunningScript *self, int32 command, uint32 *pIp);
void RunningScript_LocateCharCharCommand(CRunningScript *self, int32 command, uint32 *pIp);
void RunningScript_LocateSniperBulletCommand(CRunningScript *self, int32 command, uint32 *pIp);
#ifdef GTA_SCRIPT_COLLECTIVE
void RunningScript_LocateCollectiveCommand(CRunningScript *self, int32 command, uint32 *pIp);
void RunningScript_LocateCollectiveCharCommand(CRunningScript *self, int32 command, uint32 *pIp);
void RunningScript_LocateCollectiveCarCommand(CRunningScript *self, int32 command, uint32 *pIp);
void RunningScript_LocateCollectivePlayerCommand(CRunningScript *self, int32 command, uint32 *pIp);
void RunningScript_CollectiveInAreaCheckCommand(CRunningScript *self, int32 command, uint32 *pIp);
#endif
void RunningScript_DoDeatharrestCheck(CRunningScript *self);
int16 RunningScript_GetPadState(CRunningScript *self, uint16 pad, uint16 button);
void RunningScript_Save(CRunningScript *self, uint8 **pbuf);
void RunningScript_Load(CRunningScript *self, uint8 **pbuf);
#ifdef MISSION_REPLAY
bool RunningScript_CanAllowMissionReplay(CRunningScript *self);
#endif
int8 RunningScript_ProcessOneCommand(CRunningScript *self);
int32 TheScripts_GetScriptIndex(CRunningScript *script);
#ifdef USE_ADVANCED_SCRIPT_DEBUG_OUTPUT
void RunningScript_LogOnStartProcessing(CRunningScript *self);
void RunningScript_LogBeforeProcessingCommand(CRunningScript *self, int32 command);
void RunningScript_LogAfterProcessingCommand(CRunningScript *self, int32 command);
#endif
//- rouz edit (Claude)
//- rouz edit (Claude)
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)



enum {
	VAR_LOCAL = 1,
	VAR_GLOBAL = 2,
};

enum {
#ifdef PS2
	SIZE_MAIN_SCRIPT = 205512,
#else
	SIZE_MAIN_SCRIPT = 225512,
#endif
	SIZE_MISSION_SCRIPT = 35000,
	SIZE_SCRIPT_SPACE = SIZE_MAIN_SCRIPT + SIZE_MISSION_SCRIPT
};

enum {
	MAX_NUM_SCRIPTS = 128,
	MAX_NUM_INTRO_TEXT_LINES = 48,
	MAX_NUM_INTRO_RECTANGLES = 16,
	MAX_NUM_SCRIPT_SRPITES = 16,
	MAX_NUM_SCRIPT_SPHERES = 16,
	MAX_NUM_USED_OBJECTS = 220,
	MAX_NUM_MISSION_SCRIPTS = 120,
	MAX_NUM_BUILDING_SWAPS = 25,
	MAX_NUM_INVISIBILITY_SETTINGS = 20,
	MAX_NUM_STORED_LINES = 1024
};

//+ rouz edit (Claude)
// Formerly the static class CTheScripts, now C globals and functions shared with C
#ifndef __cplusplus
typedef struct CRunningScript CRunningScript;
#endif
#ifdef __cplusplus
extern "C" {
#endif
extern uint8 TheScripts_ScriptSpace[SIZE_SCRIPT_SPACE];
#ifdef __cplusplus // rouz edit (Claude)
}
#endif // rouz edit (Claude)
//+ rouz edit (Claude)
// Script space readers, plain C so C files can use them
static inline int32 TheScripts_Read4BytesFromScript(uint32* pIp) { return ScriptBC_Read4(TheScripts_ScriptSpace, pIp); }
static inline int16 TheScripts_Read2BytesFromScript(uint32* pIp) { return ScriptBC_Read2(TheScripts_ScriptSpace, pIp); }
static inline int8 TheScripts_Read1ByteFromScript(uint32* pIp) { return ScriptBC_Read1(TheScripts_ScriptSpace, pIp); }
static inline int32 TheScripts_GetSizeOfVariableSpace(void)
{
	uint32 tmp = 3;
	return TheScripts_Read4BytesFromScript(&tmp);
}
static inline int32* TheScripts_GetPointerToScriptVariable(int32 offset) { assert(offset >= 8 && offset < TheScripts_GetSizeOfVariableSpace()); return (int32*)&TheScripts_ScriptSpace[offset]; }
//- rouz edit (Claude)
#ifdef __cplusplus // rouz edit (Claude)
extern "C" {
#endif // rouz edit (Claude)
extern intro_text_line TheScripts_IntroTextLines[MAX_NUM_INTRO_TEXT_LINES];
extern intro_script_rectangle TheScripts_IntroRectangles[MAX_NUM_INTRO_RECTANGLES];
extern Sprite2d TheScripts_ScriptSprites[MAX_NUM_SCRIPT_SRPITES];
extern script_sphere_struct TheScripts_ScriptSphereArray[MAX_NUM_SCRIPT_SPHERES];
extern tUsedObject TheScripts_UsedObjectArray[MAX_NUM_USED_OBJECTS];
extern int32 TheScripts_MultiScriptArray[MAX_NUM_MISSION_SCRIPTS];
extern tBuildingSwap TheScripts_BuildingSwapArray[MAX_NUM_BUILDING_SWAPS];
extern CEntity* TheScripts_InvisibilitySettingArray[MAX_NUM_INVISIBILITY_SETTINGS];
extern bool TheScripts_DbgFlag;
extern uint32 TheScripts_OnAMissionFlag;
extern int32 TheScripts_StoreVehicleIndex;
extern bool TheScripts_StoreVehicleWasRandom;
extern CRunningScript * TheScripts_pIdleScripts;
extern CRunningScript * TheScripts_pActiveScripts;
extern int32 TheScripts_NextFreeCollectiveIndex;
extern int32 TheScripts_LastRandomPedId;
extern uint16 TheScripts_NumberOfUsedObjects;
extern bool TheScripts_bAlreadyRunningAMissionScript;
extern bool TheScripts_bUsingAMultiScriptFile;
extern uint16 TheScripts_NumberOfMissionScripts;
extern uint32 TheScripts_LargestMissionScriptSize;
extern uint32 TheScripts_MainScriptSize;
extern uint8 TheScripts_FailCurrentMission;
extern uint16 TheScripts_NumScriptDebugLines;
extern CStoredLine TheScripts_aStoredLines[MAX_NUM_STORED_LINES]; // rouz edit (Claude)
extern uint16 TheScripts_NumberOfIntroRectanglesThisFrame;
extern uint16 TheScripts_NumberOfIntroTextLinesThisFrame;
extern uint8 TheScripts_UseTextCommands;
extern uint16 TheScripts_CommandsExecuted;
extern uint16 TheScripts_ScriptsUpdated;
extern uint32 TheScripts_LastMissionPassedTime;
extern uint16 TheScripts_NumberOfExclusiveMissionScripts;
#if (defined GTA_PC && !defined GTAVC_JP_PATCH || defined GTA_XBOX || defined SUPPORT_XBOX_SCRIPT || defined GTA_MOBILE || defined SUPPORT_MOBILE_SCRIPT)
#define CARDS_IN_SUIT (13)
#define NUM_SUITS (4)
#define MAX_DECKS (6)
#define CARDS_IN_DECK (CARDS_IN_SUIT * NUM_SUITS)
#define CARDS_IN_STACK (CARDS_IN_DECK * MAX_DECKS)
extern int16 TheScripts_CardStack[CARDS_IN_STACK];
extern int16 TheScripts_CardStackPosition;
#endif
extern bool TheScripts_bPlayerIsInTheStatium;
extern uint8 TheScripts_RiotIntensity;
extern bool TheScripts_bPlayerHasMetDebbieHarry;
void TheScripts_Init();
void TheScripts_Process();
CRunningScript* TheScripts_StartTestScript();
bool TheScripts_IsPlayerOnAMission();
void TheScripts_UndoBuildingSwaps();
void TheScripts_UndoEntityInvisibilitySettings();
void TheScripts_ScriptDebugLine3D(float x1, float y1, float z1, float x2, float y2, float z2, uint32 col, uint32 col2);
void TheScripts_RenderTheScriptDebugLines();
void TheScripts_SaveAllScripts(uint8*, uint32*);
void TheScripts_LoadAllScripts(uint8*, uint32);
CRunningScript* TheScripts_StartNewScript(uint32);
void TheScripts_CleanUpThisVehicle(CVehicle*);
void TheScripts_CleanUpThisPed(CPed*);
void TheScripts_CleanUpThisObject(CObject*);
bool TheScripts_IsPedStopped(CPed*);
bool TheScripts_IsPlayerStopped(CPlayerInfo*);
bool TheScripts_IsVehicleStopped(CVehicle*);
void TheScripts_PrintListSizes();
void TheScripts_ReadObjectNamesFromScript();
void TheScripts_UpdateObjectIndices();
void TheScripts_ReadMultiScriptFileOffsetsFromScript();
void TheScripts_DrawScriptSpheres();
void TheScripts_HighlightImportantArea(uint32, float, float, float, float, float);
void TheScripts_HighlightImportantAngledArea(uint32, float, float, float, float, float, float, float, float, float);
void TheScripts_DrawDebugSquare(float, float, float, float);
void TheScripts_DrawDebugAngledSquare(float, float, float, float, float, float, float, float);
void TheScripts_DrawDebugCube(float, float, float, float, float, float);
void TheScripts_DrawDebugAngledCube(float, float, float, float, float, float, float, float, float, float);
void TheScripts_AddToInvisibilitySwapArray(CEntity*, bool);
void TheScripts_AddToBuildingSwapArray(CBuilding*, int32, int32);
int32 TheScripts_GetActualScriptSphereIndex(int32 index);
int32 TheScripts_AddScriptSphere(int32 id, CVector pos, float radius);
int32 TheScripts_GetNewUniqueScriptSphereIndex(int32 index);
void TheScripts_RemoveScriptSphere(int32 index);
void TheScripts_RemoveScriptTextureDictionary();
void TheScripts_RemoveThisPed(CPed* pPed);
#ifdef MISSION_SWITCHER
void TheScripts_SwitchToMission(int32 mission);
#endif
#ifdef GTA_SCRIPT_COLLECTIVE
int TheScripts_AddPedsInVehicleToCollective(int);
int TheScripts_AddPedsInAreaToCollective(float, float, float, float);
int TheScripts_FindFreeSlotInCollectiveArray();
#endif
#ifdef USE_MISSION_REPLAY_OVERRIDE_FOR_NON_MOBILE_SCRIPT
#endif
#ifdef USE_DEBUG_SCRIPT_LOADER
extern int TheScripts_ScriptToLoad;
int TheScripts_OpenScript();
#endif
#ifdef USE_ADVANCED_SCRIPT_DEBUG_OUTPUT
void TheScripts_LogAfterScriptInitializing();
void TheScripts_LogBeforeScriptProcessing();
void TheScripts_LogAfterScriptProcessing();
#endif
struct cleanup_entity_struct *TheScripts_GetMissionCleanupEntity(int32 i); // rouz edit (Claude)
//+ rouz edit (Claude)
extern CRunningScript TheScripts_ScriptsArray[MAX_NUM_SCRIPTS];
extern CMissionCleanup TheScripts_MissionCleanUp;
extern CStuckCarCheck TheScripts_StuckCars;
extern CUpsideDownCarCheck TheScripts_UpsideDownCars;
//- rouz edit (Claude)
//+ rouz edit (Claude)
void TheScripts_ClearSpaceForMissionEntityP(const CVector *pos, CEntity *entity);
const char *TheScripts_GetActiveScriptName(void);
//- rouz edit (Claude)
#ifdef __cplusplus
}
// Members that C cannot declare (references, overloads), with C++ linkage
#if (defined GTA_PC && !defined GTAVC_JP_PATCH || defined GTA_XBOX || defined SUPPORT_XBOX_SCRIPT || defined GTA_MOBILE || defined SUPPORT_MOBILE_SCRIPT)
#define CARDS_IN_SUIT (13)
#define NUM_SUITS (4)
#define MAX_DECKS (6)
#define CARDS_IN_DECK (CARDS_IN_SUIT * NUM_SUITS)
#define CARDS_IN_STACK (CARDS_IN_DECK * MAX_DECKS)
#endif
static inline void TheScripts_ClearSpaceForMissionEntity(const CVector &pos, CEntity *pEntity) { TheScripts_ClearSpaceForMissionEntityP(&pos, pEntity); } // rouz edit (Claude)
static inline bool TheScripts_IsDebugOn();
static inline void TheScripts_InvertDebugFlag();
static inline float TheScripts_ReadFloatFromScript(uint32* pIp);
static inline void TheScripts_ReadTextLabelFromScript(uint32* pIp, char* buf);
static inline wchar* TheScripts_GetTextByKeyFromScript(uint32* pIp);
static inline uint32& TheScripts_GetLastMissionPassedTime();
#ifdef MISSION_SWITCHER
#endif
#ifdef GTA_SCRIPT_COLLECTIVE
static inline void TheScripts_AdvanceCollectiveIndex();
void TheScripts_SetObjectiveForAllPedsInCollective(int, eObjective, int16, int16);
void TheScripts_SetObjectiveForAllPedsInCollective(int, eObjective, CVector, float);
void TheScripts_SetObjectiveForAllPedsInCollective(int, eObjective, CVector);
void TheScripts_SetObjectiveForAllPedsInCollective(int, eObjective, void*);
void TheScripts_SetObjectiveForAllPedsInCollective(int, eObjective);
#endif
#ifdef USE_DEBUG_SCRIPT_LOADER
#endif
#ifdef USE_ADVANCED_SCRIPT_DEBUG_OUTPUT
#endif
static inline bool TheScripts_IsDebugOn() { return TheScripts_DbgFlag; };
static inline void TheScripts_InvertDebugFlag() { TheScripts_DbgFlag = !TheScripts_DbgFlag; }
static inline float TheScripts_ReadFloatFromScript(uint32* pIp) {
		return TheScripts_Read2BytesFromScript(pIp) / 16.0f;
	}
static inline void TheScripts_ReadTextLabelFromScript(uint32* pIp, char* buf) {
		strncpy(buf, (const char*)&TheScripts_ScriptSpace[*pIp], KEY_LENGTH_IN_SCRIPT);
	}
static inline wchar* TheScripts_GetTextByKeyFromScript(uint32* pIp) {
		wchar* text = Text_Get(&TheText,(const char*)&TheScripts_ScriptSpace[*pIp]);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		return text;
	}
static inline uint32& TheScripts_GetLastMissionPassedTime() { return TheScripts_LastMissionPassedTime; }
#ifdef GTA_SCRIPT_COLLECTIVE
static inline void TheScripts_AdvanceCollectiveIndex()
	{
		if (TheScripts_NextFreeCollectiveIndex == INT32_MAX)
			TheScripts_NextFreeCollectiveIndex = 0;
		else
			TheScripts_NextFreeCollectiveIndex++;
	}
#endif
#endif
//- rouz edit (Claude)

//+ rouz edit (Claude)
// Whether a mission supports replays, visible to C as well
#ifdef USE_MISSION_REPLAY_OVERRIDE_FOR_NON_MOBILE_SCRIPT
static inline bool TheScripts_MissionSupportsMissionReplay(int index)
	{
		return index >= 3 && index <= 35 || index >= 51 && index <= 65 || index >= 67 && index <= 74 || index >= 83 && index <= 87;
	}
#endif
//- rouz edit (Claude)

#ifdef MISSION_REPLAY
//+ rouz edit (Claude): C linkage for all of these
#ifdef __cplusplus
extern "C" {
#endif
extern int AllowMissionReplay;
extern uint32 WaitForMissionActivate;
extern uint32 WaitForSave;
extern uint32 MissionStartTime;
extern int missionRetryScriptIndex;
extern bool doingMissionRetry;
extern bool gbTryingPorn4Again;
extern int IsInAmmunation;
extern int MissionSkipLevel;

#ifdef USE_MISSION_REPLAY_OVERRIDE_FOR_NON_MOBILE_SCRIPT
extern bool UsingMobileScript;
extern bool AlreadySavedGame;
#endif
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#ifdef __cplusplus
extern "C" {
#endif
uint32 AddExtraDeathDelay(void); // rouz edit (Claude): C linkage
#ifdef __cplusplus
}
#endif
#ifdef __cplusplus
extern "C" {
#endif
void RetryMission(int type, int unk); // rouz edit (Claude): C linkage, unk passed explicitly
#ifdef __cplusplus
}
#endif

enum {
	MISSION_RETRY_TYPE_SUGGEST_TO_PLAYER = 0,
	MISSION_RETRY_TYPE_1,
	MISSION_RETRY_TYPE_BEGIN_RESTARTING
};

enum {
	MISSION_RETRY_STAGE_NORMAL = 0,
	MISSION_RETRY_STAGE_WAIT_FOR_SCRIPT_TO_TERMINATE,
	MISSION_RETRY_STAGE_START_PROCESSING,
	MISSION_RETRY_STAGE_WAIT_FOR_DELAY,
	MISSION_RETRY_STAGE_WAIT_FOR_MENU,
	MISSION_RETRY_STAGE_WAIT_FOR_USER,
	MISSION_RETRY_STAGE_START_RESTARTING,
	MISSION_RETRY_STAGE_WAIT_FOR_TIMER_AFTER_RESTART,
};
#endif
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
