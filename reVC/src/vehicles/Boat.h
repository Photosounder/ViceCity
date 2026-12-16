#pragma once

#include "Vehicle.h"
#include "Door.h"

#include "BoatNodes.h"
#include "BoatData.h"

//+ rouz edit (Claude): CBoat logic lives in Boat.c, the class only forwards to it
#ifdef __cplusplus
class CBoat;
#else
typedef struct CBoat CBoat;
#endif

#ifdef __cplusplus
extern "C" {
#endif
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
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude)
class CBoat : public CVehicle, public CBoatData
{
public:
	//+ rouz edit (Claude): forwarders to Boat.c
	CBoat(int mi, uint8 owner) : CVehicle(owner) { m_entClass = ENTCLASS_BOAT; Boat_Init(this, mi); }

	void SetModelIndex_Impl(uint32 id) { Boat_SetModelIndex(this, id); }
	void ProcessControl_Impl() { Boat_ProcessControl(this); }
	void Teleport_Impl(CVector v) { Boat_Teleport(this, &v); }
	void PreRender_Impl(void) { Boat_PreRender(this); }
	void Render_Impl(void) { Boat_Render(this); }
	void ProcessControlInputs_Impl(uint8 pad) { Boat_ProcessControlInputs(this, pad); }
	void GetComponentWorldPosition_Impl(int32 component, CVector &pos) { Boat_GetComponentWorldPosition(this, component, &pos); }
	bool IsComponentPresent_Impl(int32 component) { return true; }
	void BlowUpCar_Impl(CEntity *ent) { Boat_BlowUpCar(this, ent); }

	void RenderWaterOutPolys(void) { Boat_RenderWaterOutPolys(this); }
	void ApplyWaterResistance(void) { Boat_ApplyWaterResistance(this); }
	void SetupModelNodes() { Boat_SetupModelNodes(this); }
	void DoDriveByShootings(void) { Boat_DoDriveByShootings(this); }

	static bool IsSectorAffectedByWake(CVector2D sector, float fSize, CBoat **apBoats) { return Boat_IsSectorAffectedByWake(sector.x, sector.y, fSize, apBoats); }
	static float IsVertexAffectedByWake(CVector vecVertex, CBoat *pBoat) { return Boat_IsVertexAffectedByWake(&vecVertex, pBoat); }
	static void FillBoatList(void) { Boat_FillBoatList(); }

#ifdef COMPATIBLE_SAVES
	void Save_Impl(uint8*& buf) { Boat_Save(this, &buf); }
	void Load_Impl(uint8*& buf) { Boat_Load(this, &buf); }
#endif
	//- rouz edit (Claude)
};
#endif // rouz edit (Claude)
