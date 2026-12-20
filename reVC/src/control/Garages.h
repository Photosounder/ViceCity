#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CAutomobile CAutomobile;
typedef struct CEntity CEntity;
typedef struct CStoredCar CStoredCar;
typedef struct CVehicle CVehicle;
#endif // rouz edit (Claude)
#include "audio_enums.h"
#include "Camera.h"
#include "config.h"
#include "Lists.h"

#ifdef __cplusplus // rouz edit (Claude)
class CVehicle;
#endif // rouz edit (Claude)

//+ rouz edit (ChatGPT)
#include "GarageTypes.h"
//- rouz edit (ChatGPT)


enum
{
	TOTAL_COLLECTCARS_GARAGES = 4,
	TOTAL_HIDEOUT_GARAGES = 12,
	TOTAL_COLLECTCARS_CARS = 6
};

//+ rouz edit (ChatGPT)
#include "StoredCar.h"
//- rouz edit (ChatGPT)
#include "GarageData.h"
VALIDATE_SIZE(CStoredCar, 0x28);

#define SWITCH_GARAGE_DISTANCE_CLOSE 40.0f

//+ rouz edit (Claude)
// Formerly the static class CGarages, now C globals and functions shared with C
enum {
		MESSAGE_LENGTH = 8,
	};
#ifdef __cplusplus
extern "C" {
#endif
extern int32 Garages_BankVansCollected;
extern bool Garages_BombsAreFree;
extern bool Garages_RespraysAreFree;
extern int32 Garages_CarsCollected;
extern int32 Garages_CarTypesCollected[TOTAL_COLLECTCARS_GARAGES];
extern int32 Garages_CrushedCarId;
extern uint32 Garages_LastTimeHelpMessage;
extern int32 Garages_MessageNumberInString;
extern char Garages_MessageIDString[MESSAGE_LENGTH];
extern int32 Garages_MessageNumberInString2;
extern uint32 Garages_MessageStartTime;
extern uint32 Garages_MessageEndTime;
extern uint32 Garages_NumGarages;
extern bool Garages_PlayerInGarage;
extern int32 Garages_PoliceCarsCollected;
extern bool Garages_bCamShouldBeOutisde;
void Garages_Init(void);
#ifndef PS2
void Garages_Shutdown(void);
#endif
void Garages_Update(void);
int16 Garages_AddOne(float X1, float Y1, float Z1, float X2, float Y2, float X3, float Y3, float Z2, uint8 type, int32 targetId);
void Garages_ChangeGarageType(int16, uint8, int32);
void Garages_PrintMessages(void);
void Garages_TriggerMessage(const char* text, int16, uint16 time, int16);
void Garages_SetTargetCarForMissonGarage(int16, CVehicle*);
bool Garages_HasCarBeenDroppedOffYet(int16);
void Garages_DeActivateGarage(int16);
void Garages_ActivateGarage(int16);
int32 Garages_QueryCarsCollected(int16);
bool Garages_HasImportExportGarageCollectedThisCar(int16, int8);
bool Garages_IsGarageOpen(int16);
bool Garages_IsGarageClosed(int16);
bool Garages_HasThisCarBeenCollected(int16, uint8);
bool Garages_HasResprayHappened(int16);
void Garages_SetGarageDoorToRotate(int16);
void Garages_SetLeaveCameraForThisGarage(int16);
bool Garages_IsThisCarWithinGarageArea(int16, CEntity*);
bool Garages_HasCarBeenCrushed(int32);
bool Garages_IsPointInAGarageCameraZone(CVector);
bool Garages_CameraShouldBeOutside(void);
void Garages_GivePlayerDetonator(void);
void Garages_PlayerArrestedOrDied(void);
void Garages_SetAllDoorsBackToOriginalHeight(void);
void Garages_Save(uint8* buf, uint32* size);
void Garages_Load(uint8* buf, uint32 size);
bool Garages_IsModelIndexADoor(uint32 id);
void Garages_StopCarFromBlowingUp(CAutomobile*);
bool Garages_IsCarSprayable(CVehicle*);
float Garages_FindDoorHeightForMI(int32);
void Garages_CloseHideOutGaragesBeforeSave(void);
int32 Garages_CountCarsInHideoutGarage(uint8);
void Garages_SetMaxNumStoredCars(int16 garage, uint8 num); // rouz edit (Claude): C version of SetMaxNumStoredCarsForGarage
//+ rouz edit (Claude): C versions of the inline garage helpers
void Garages_OpenGarageC(int16 garage);
void Garages_CloseGarageC(int16 garage);
void Garages_SetFreeRespraysC(bool bValue);
CGarageData *Garages_GetGarageData(int32 index);
size_t Garages_GetGarageArraySize(void); // rouz edit (Claude)
//- rouz edit (Claude)
extern CGarageData Garages_aGarages[NUM_GARAGES];
extern CStoredCar Garages_aCarsInSafeHouses[TOTAL_HIDEOUT_GARAGES][NUM_GARAGE_STORED_CARS];
bool Garages_IsPointWithinHideOutGarage(CVector);
bool Garages_IsPointWithinAnyGarage(CVector);
// The members of the former CGarage class
void Garage_Update(CGarageData *g);
bool Garage_IsStaticPlayerCarEntirelyInside(CGarageData *g);
bool Garage_IsPointInsideGarage(CGarageData *g, CVector pos);
bool Garage_IsPointInsideGarageMargin(CGarageData *g, CVector pos, float fMargin);
bool Garage_IsEntityEntirelyInside3D(CGarageData *g, void *pEntity, float fMargin);
bool Garage_IsEntityEntirelyOutside(CGarageData *g, void *pEntity, float fMargin);
bool Garage_IsGarageEmpty(CGarageData *g);
bool Garage_IsPlayerOutsideGarage(CGarageData *g);
bool Garage_IsEntityTouching3D(CGarageData *g, void *pEntity);
bool Garage_EntityHasASphereWayOutsideGarage(CGarageData *g, void *pEntity, float fMargin);
bool Garage_IsAnyOtherCarTouchingGarage(CGarageData *g, void *pException);
void Garage_ThrowCarsNearDoorOutOfGarage(CGarageData *g, void *pException);
bool Garage_IsAnyOtherPedTouchingGarage(CGarageData *g, void *pException);
bool Garage_IsAnyCarBlockingDoor(CGarageData *g);
int32 Garage_CountCarsWithCenterPointWithinGarage(CGarageData *g, void *pException);
void Garage_RemoveCarsBlockingDoorNotInside(CGarageData *g);
void Garage_UpdateDoorsHeight(CGarageData *g);
void Garage_BuildRotatedDoorMatrix(CGarageData *g, void *pDoor, float fPosition);
void Garage_UpdateCrusherAngle(CGarageData *g);
void Garage_UpdateCrusherShake(CGarageData *g, float X, float Y);
void Garage_RefreshDoorPointers(CGarageData *g, bool bCreate);
bool Garage_DoesCraigNeedThisCar(CGarageData *g, int32 mi);
bool Garage_HasCraigCollectedThisCar(CGarageData *g, int32 mi);
bool Garage_MarkThisCarAsCollectedForCraig(CGarageData *g, int32 mi);
void Garage_OpenThisGarage(CGarageData *g);
void Garage_CloseThisGarage(CGarageData *g);
float Garage_CalcDistToGarageRectangleSquared(CGarageData *g, float X, float Y);
float Garage_CalcSmallestDistToGarageDoorSquared(CGarageData *g, float X, float Y);
void Garage_FindDoorsEntities(CGarageData *g);
void Garage_FindDoorsEntitiesSectorList(CGarageData *g, CPtrList *list, bool dummy);
void Garage_StoreAndRemoveCarsForThisHideout(CGarageData *g, CStoredCar* aCars, int32 nMax);
bool Garage_RestoreCarsForThisHideout(CGarageData *g, CStoredCar* aCars);
void Garage_TidyUpGarage(CGarageData *g);
void Garage_TidyUpGarageClose(CGarageData *g);
void Garage_PlayerArrestedOrDied(CGarageData *g);
void Garage_CenterCarInGarage(CGarageData *g, void *pVehicle);
bool Garage_Does60SecondsNeedThisCarAtAll(CGarageData *g, int mi);
bool Garage_Does60SecondsNeedThisCar(CGarageData *g, int mi);
void Garage_MarkThisCarAsCollectedFor60Seconds(CGarageData *g, int mi);
bool Garage_IsPlayerEntirelyInsideGarage(CGarageData *g);
#ifdef __cplusplus
}
#endif
static inline void Garages_OpenGarage(int16 garage);
static inline void Garages_CloseGarage(int16 garage);
static inline void Garages_SetFreeBombs(bool bValue);
static inline void Garages_SetFreeResprays(bool bValue);
static inline void Garages_SetMaxNumStoredCarsForGarage(int16 garage, uint8 num);
static inline int32 Garages_GetBombTypeForGarageType(uint8 type);
static inline int32 Garages_GetCarsCollectedIndexForGarageType(uint8 type);
static inline int32 Garages_FindSafeHouseIndexForGarageType(uint8 type);
static inline bool Garages_IsThisGarageTypeSafehouse(uint8 type);
static inline void Garages_OpenGarage(int16 garage) { Garage_OpenThisGarage(&Garages_aGarages[garage]); }
static inline void Garages_CloseGarage(int16 garage) { Garage_CloseThisGarage(&Garages_aGarages[garage]); }
static inline void Garages_SetFreeBombs(bool bValue) { Garages_BombsAreFree = bValue; }
static inline void Garages_SetFreeResprays(bool bValue) { Garages_RespraysAreFree = bValue; }
static inline void Garages_SetMaxNumStoredCarsForGarage(int16 garage, uint8 num) { Garages_aGarages[garage].m_nMaxStoredCars = num; }
static inline int32 Garages_GetBombTypeForGarageType(uint8 type) { return type - GARAGE_BOMBSHOP1 + 1; }
static inline int32 Garages_GetCarsCollectedIndexForGarageType(uint8 type)
	{
		switch (type) {
		case GARAGE_COLLECTCARS_1: return 0;
		case GARAGE_COLLECTCARS_2: return 1;
		case GARAGE_COLLECTCARS_3: return 2;
		case GARAGE_COLLECTCARS_4: return 3;
		default: assert(0);
		}
		return 0;
	}
static inline int32 Garages_FindSafeHouseIndexForGarageType(uint8 type)
	{
		switch (type) {
		case GARAGE_HIDEOUT_ONE: return 0;
		case GARAGE_HIDEOUT_TWO: return 1;
		case GARAGE_HIDEOUT_THREE: return 2;
		case GARAGE_HIDEOUT_FOUR: return 3;
		case GARAGE_HIDEOUT_FIVE: return 4;
		case GARAGE_HIDEOUT_SIX: return 5;
		case GARAGE_HIDEOUT_SEVEN: return 6;
		case GARAGE_HIDEOUT_EIGHT: return 7;
		case GARAGE_HIDEOUT_NINE: return 8;
		case GARAGE_HIDEOUT_TEN: return 9;
		case GARAGE_HIDEOUT_ELEVEN: return 10;
		case GARAGE_HIDEOUT_TWELVE: return 11;
		}
		return -1;
	}
static inline bool Garages_IsThisGarageTypeSafehouse(uint8 type) { return Garages_FindSafeHouseIndexForGarageType(type) >= 0; }
//- rouz edit (Claude)
