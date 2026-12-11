#pragma once

#include "Vehicle.h"

#ifdef __cplusplus // rouz edit (Claude)
class CObject;
#else // rouz edit (Claude)
typedef struct CObject CObject; // rouz edit (Claude)
#endif // rouz edit (Claude)

#include "HeliNodes.h"
#include "HeliData.h"


enum
{
	HELI_TYPE_RANDOM,
	HELI_TYPE_SCRIPT,
	HELI_TYPE_CATALINA,
};


//+ rouz edit (Claude)
#ifndef __cplusplus
typedef struct CHeli CHeli;
#endif

// CHeli's implementation, in Heli.c
#ifdef __cplusplus
class CHeli;
extern "C" {
#endif
CHeli *Heli_New(int32 id, uint8 createdBy); // in EntityDispatch.cpp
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
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
class CHeli : public CVehicle, public CHeliData
{
public:
	CHeli(int32 id, uint8 CreatedBy) : CVehicle(CreatedBy) { m_entClass = ENTCLASS_HELI; Heli_Init(this, id); }

	// from CEntity
	void SetModelIndex_Impl(uint32 id) { Heli_SetModelIndex(this, id); }
	void ProcessControl_Impl(void) { Heli_ProcessControl(this); }
	void PreRender_Impl(void) { Heli_PreRender(this); }
	void Render_Impl(void) { Heli_Render(this); }

	void PreRenderAlways(void) { Heli_PreRenderAlways(this); }
	CObject *SpawnFlyingComponent(int32 component) { return Heli_SpawnFlyingComponent(this, component); }
	CVector FindSwatPositionRelativeToHeli(int n) { CVector v; Heli_FindSwatPositionRelativeToHeli(n, &v.x, &v.y, &v.z); return v; }
	bool SendDownSwat(void) { return Heli_SendDownSwat(this); }

	static void InitHelis(void) { Heli_InitHelis(); }
	static CHeli *GenerateHeli(bool catalina) { return Heli_GenerateHeli(catalina); }
	static void UpdateHelis(void) { Heli_UpdateHelis(); }
	static void SpecialHeliPreRender(void) { Heli_SpecialHeliPreRender(); }
	static bool TestRocketCollision(CVector *coors) { return Heli_TestRocketCollision(coors); }
	static bool TestBulletCollision(CVector *line0, CVector *line1, CVector *bulletPos, int32 damage) { return Heli_TestBulletCollision(line0, line1, bulletPos, damage); }
	static bool TestSniperCollision(CVector *line0, CVector *line1) { return Heli_TestSniperCollision(line0, line1); }

	static void StartCatalinaFlyBy(void) { Heli_StartCatalinaFlyBy(); }
	static void RemoveCatalinaHeli(void) { Heli_RemoveCatalinaHeli(); }
	static CHeli *FindPointerToCatalinasHeli(void) { return Heli_FindPointerToCatalinasHeli(); }
	static void CatalinaTakeOff(void) { Heli_CatalinaTakeOff(); }
	static void MakeCatalinaHeliFlyAway(void) { Heli_MakeCatalinaHeliFlyAway(); }
	static bool HasCatalinaBeenShotDown(void) { return Heli_HasCatalinaBeenShotDown(); }

	static void ActivateHeli(bool activate) { Heli_ActivateHeli(activate); }
};
#endif
//- rouz edit (Claude)
