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

typedef struct CPlane CPlane;

// CPlane's implementation, in Plane.c
CPlane *Plane_New(int32 id, uint8 createdBy); // in EntityDispatch.c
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

//- rouz edit (Claude)
