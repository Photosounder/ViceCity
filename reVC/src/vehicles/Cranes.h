#pragma once
typedef struct CCrane CCrane;
typedef struct CEntity CEntity;
typedef struct CVehicle CVehicle;
#include "common.h"

#include "World.h"
#include "CraneData.h"

//+ rouz edit (Claude)
// Crane states and statuses
enum {
	CRANE_IDLE = 0,
	CRANE_GOING_TOWARDS_TARGET = 1,
	CRANE_LIFTING_TARGET = 2,
	CRANE_GOING_TOWARDS_TARGET_ONLY_HEIGHT = 3,
	CRANE_ROTATING_TARGET = 4,
	CRANE_DROPPING_TARGET = 5
};
enum {
	CRANE_STATUS_NONE = 0,
	CRANE_STATUS_ACTIVATED = 1,
	CRANE_STATUS_DEACTIVATED = 2
};

// CCrane's implementation, in Cranes.c
void Crane_Update(CCraneData *crane);
bool Crane_RotateCarriedCarProperly(CCraneData *crane);
void Crane_FindCarInSectorList(CCraneData *crane, CPtrList *pList);
void Crane_FindParametersForTarget(CCraneData *crane, float X, float Y, float Z, float *pAngle, float *pDistance, float *pHeight);
void Crane_CalcHookCoordinates(CCraneData *crane, float *pX, float *pY, float *pZ);
void Crane_SetHookMatrix(CCraneData *crane);

//- rouz edit (Claude)

VALIDATE_SIZE(CCraneData, 128); // rouz edit (Claude)

//+ rouz edit (Claude)
// Formerly the static class CCranes, now C globals and functions shared with C
void Cranes_InitCranes(void);
void Cranes_AddThisOneCrane(CEntity* pCraneEntity);
void Cranes_ActivateCrane(float fInfX, float fSupX, float fInfY, float fSupY, float fDropOffX, float fDropOffY, float fDropOffZ, float fHeading, bool bIsCrusher, bool bIsMilitary, float fPosX, float fPosY);
void Cranes_DeActivateCrane(float fX, float fY);
bool Cranes_IsThisCarPickedUp(float fX, float fY, CVehicle* pVehicle);
void Cranes_UpdateCranes(void);
bool Cranes_DoesMilitaryCraneHaveThisOneAlready(uint32 mi);
void Cranes_RegisterCarForMilitaryCrane(uint32 mi);
bool Cranes_HaveAllCarsBeenCollectedByMilitaryCrane(void);
bool Cranes_IsThisCarBeingCarriedByAnyCrane(CVehicle* pVehicle);
bool Cranes_IsThisCarBeingTargettedByAnyCrane(CVehicle* pVehicle);
void Cranes_Save(uint8* buf, uint32* size);
void Cranes_Load(uint8* buf, uint32 size); // out of class in III PC and later because of SecuROM
extern uint32 Cranes_CarsCollectedMilitaryCrane;
extern int32 Cranes_NumCranes;
extern CCraneData Cranes_aCranes[NUM_CRANES]; // rouz edit (Claude)
//- rouz edit (Claude)
