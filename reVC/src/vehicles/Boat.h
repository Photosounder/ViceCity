#pragma once

#include "Vehicle.h"
#include "Door.h"

#include "BoatNodes.h"
#include "BoatData.h"

//+ rouz edit (Claude): CBoat logic lives in Boat.c, the class only forwards to it
typedef struct CBoat CBoat;

extern float Boat_MAX_WAKE_LENGTH;
extern float Boat_MIN_WAKE_INTERVAL;
extern float Boat_WAKE_LIFETIME;
extern CBoat *Boat_apFrameWakeGeneratingBoats[4];
extern const uint32 Boat_nSaveStructSize;

void Boat_Init(CVehicle *veh, int mi);
void Boat_SetModelIndex(CVehicle *veh, uint32 id);
void Boat_ProcessControl(CVehicle *veh);
void Boat_Teleport(CVehicle *veh, const CVector *v);
void Boat_PreRender(CVehicle *veh);
void Boat_Render(CVehicle *veh);
void Boat_ProcessControlInputs(CVehicle *veh, uint8 pad);
void Boat_GetComponentWorldPosition(CVehicle *veh, int32 component, CVector *pos);
void Boat_BlowUpCar(CVehicle *veh, CEntity *culprit);
void Boat_RenderWaterOutPolys(CVehicle *veh);
void Boat_ApplyWaterResistance(CVehicle *veh);
void Boat_SetupModelNodes(CVehicle *veh);
void Boat_DoDriveByShootings(CVehicle *veh);
bool Boat_IsSectorAffectedByWake(float sectorX, float sectorY, float fSize, CBoat **apBoats);
float Boat_IsVertexAffectedByWake(const CVector *vecVertex, CBoat *pBoat);
void Boat_FillBoatList(void);
#ifdef COMPATIBLE_SAVES
void Boat_Save(CVehicle *veh, uint8 **buf);
void Boat_Load(CVehicle *veh, uint8 **buf);
#endif
//- rouz edit (Claude)
