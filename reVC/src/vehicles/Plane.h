#pragma once

#include "Vehicle.h"

#include "PlaneNodes.h"

//+ rouz edit (Claude)
// The plane's own members, after those of CVehicle
typedef struct CPlaneData {
#ifdef CPLANE_ROTORS
	RwFrame *m_aPlaneNodes[NUM_PLANE_NODES];
	float m_fRotorRotation;
#endif
	int16 m_nPlaneId;
	int16 m_isFarAway;
	int16 m_nCurPathNode;
	float m_fSpeed;
	uint32 m_nFrameWhenHit;
	bool m_bHasBeenHit;
	bool m_bIsDrugRunCesna;
	bool m_bIsDropOffCesna;
	bool m_bTempPlane;
	bool m_bHasCollisionVelocity; // rouz edit (ChatGPT)
} CPlaneData;

#ifndef __cplusplus
typedef struct CPlane CPlane;
#endif

// CPlane's implementation, in Plane.c
#ifdef __cplusplus
class CPlane;
extern "C" {
#endif
CPlane *Plane_New(int32 id, uint8 createdBy); // in EntityDispatch.cpp
void Plane_Init(CVehicle *veh, int32 id);
void Plane_SetModelIndex(CVehicle *veh, uint32 id);
void Plane_DeleteRwObject(CVehicle *veh);
void Plane_ProcessControl(CVehicle *veh);
void Plane_ProcessCollision(CVehicle *veh);
void Plane_PreRender(CVehicle *veh);
void Plane_Render(CVehicle *veh);
void Plane_InitPlanes(void);
void Plane_Shutdown(void);
CPlaneNode *Plane_LoadPath(char const *filename, int32 *numNodes, float *totalLength, bool loop);
void Plane_RemoveTemporaryPlanes(void);
void Plane_UpdatePlanes(void);
bool Plane_TestRocketCollision(CVector *coors);
void Plane_CreateIncomingCesna(void);
void Plane_CreateDropOffCesna(void);
void Plane_FindDrugPlaneCoordinates(CVector *out);
void Plane_FindDropOffCesnaCoordinates(CVector *out);
bool Plane_HasCesnaLanded(void);
bool Plane_HasCesnaBeenDestroyed(void);
bool Plane_HasDropOffCesnaBeenShotDown(void);
void Plane_Load(void);
void Plane_Save(void);
extern float LandingPoint;
extern float TakeOffPoint;
extern float PlanePathPosition[3];
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
class CPlane : public CVehicle, public CPlaneData
{
public:
	CPlane(int32 id, uint8 CreatedBy) : CVehicle(CreatedBy) { m_entClass = ENTCLASS_PLANE; Plane_Init(this, id); }
	~CPlane(void) { m_entClass = ENTCLASS_PLANE; DeleteRwObject(); }

	// from CEntity
	void SetModelIndex_Impl(uint32 id) { Plane_SetModelIndex(this, id); }
	void DeleteRwObject_Impl(void) { Plane_DeleteRwObject(this); }
	void ProcessControl_Impl(void) { Plane_ProcessControl(this); }
	void ProcessCollision_Impl(void) { Plane_ProcessCollision(this); } // rouz edit (ChatGPT)
	void PreRender_Impl(void) { Plane_PreRender(this); }
	void Render_Impl(void) { Plane_Render(this); }
	void FlagToDestroyWhenNextProcessed_Impl() { bRemoveFromWorld = true; }

	static void InitPlanes(void) { Plane_InitPlanes(); }
	static void Shutdown(void) { Plane_Shutdown(); }
	static CPlaneNode *LoadPath(char const *filename, int32 &numNodes, float &totalLength, bool loop) { return Plane_LoadPath(filename, &numNodes, &totalLength, loop); }
	static void RemoveTemporaryPlanes(void) { Plane_RemoveTemporaryPlanes(); }
	static void UpdatePlanes(void) { Plane_UpdatePlanes(); }
	static bool TestRocketCollision(CVector *rocketPos) { return Plane_TestRocketCollision(rocketPos); }
	static void CreateIncomingCesna(void) { Plane_CreateIncomingCesna(); }
	static void CreateDropOffCesna(void) { Plane_CreateDropOffCesna(); }
	static const CVector FindDrugPlaneCoordinates(void) { CVector v; Plane_FindDrugPlaneCoordinates(&v); return v; }
	static const CVector FindDropOffCesnaCoordinates(void) { CVector v; Plane_FindDropOffCesnaCoordinates(&v); return v; }
	static bool HasCesnaLanded(void) { return Plane_HasCesnaLanded(); }
	static bool HasCesnaBeenDestroyed(void) { return Plane_HasCesnaBeenDestroyed(); }
	static bool HasDropOffCesnaBeenShotDown(void) { return Plane_HasDropOffCesnaBeenShotDown(); }
	static void Load(void) { Plane_Load(); }
	static void Save(void) { Plane_Save(); }
};
#endif
//- rouz edit (Claude)
