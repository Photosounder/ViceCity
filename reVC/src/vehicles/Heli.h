#pragma once

#include "Vehicle.h"

typedef struct CObject CObject; // rouz edit (Claude)

#include "HeliNodes.h"
#include "HeliData.h"

enum
{
	HELI_TYPE_RANDOM,
	HELI_TYPE_SCRIPT,
	HELI_TYPE_CATALINA,
};

//+ rouz edit (Claude)
typedef struct CHeli CHeli;

// CHeli's implementation, in Heli.c
CHeli *Heli_New(int32 id, uint8 createdBy); // in EntityDispatch.c
void Heli_Init(CVehicle *veh, int32 id);
void Heli_SetModelIndex(CVehicle *veh, uint32 id);
void Heli_ProcessControl(CVehicle *veh);
void Heli_PreRender(CVehicle *veh);
void Heli_Render(CVehicle *veh);
void Heli_PreRenderAlways(CVehicle *veh);
CObject *Heli_SpawnFlyingComponent(CVehicle *veh, int32 component);
bool Heli_SendDownSwat(CVehicle *veh);
void Heli_InitHelis(void);
CHeli *Heli_GenerateHeli(bool catalina);
void Heli_UpdateHelis(void);
void Heli_SpecialHeliPreRender(void);
bool Heli_TestRocketCollision(CVector *coors);
bool Heli_TestBulletCollision(CVector *line0, CVector *line1, CVector *bulletPos, int32 damage);
bool Heli_TestSniperCollision(CVector *line0, CVector *line1);
void Heli_StartCatalinaFlyBy(void);
void Heli_RemoveCatalinaHeli(void);
CHeli *Heli_FindPointerToCatalinasHeli(void);
void Heli_CatalinaTakeOff(void);
void Heli_MakeCatalinaHeliFlyAway(void);
bool Heli_HasCatalinaBeenShotDown(void);
void Heli_ActivateHeli(bool activate);
void Heli_FindSwatPositionRelativeToHeli(int n, float *x, float *y, float *z); // in HeliLogic.c
extern CHeli *Heli_pHelis[NUM_HELIS];
extern int16 Heli_NumRandomHelis;
extern uint32 Heli_TestForNewRandomHelisTimer;
extern bool Heli_CatalinaHeliOn;
extern bool Heli_CatalinaHasBeenShotDown;
extern bool Heli_ScriptHeliOn;

//- rouz edit (Claude)
