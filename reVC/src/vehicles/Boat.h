#pragma once

#include "Vehicle.h"
#include "Door.h"

#include "BoatNodes.h"
#include "BoatData.h"

#ifdef __cplusplus // rouz edit (Claude)
class CBoat : public CVehicle, public CBoatData
{
public:

	static float MAX_WAKE_LENGTH;
	static float MIN_WAKE_INTERVAL;
	static float WAKE_LIFETIME;

	CBoat(int, uint8);

	void SetModelIndex_Impl(uint32 id);
	void ProcessControl_Impl();
	void Teleport_Impl(CVector v);
	void PreRender_Impl(void);
	void Render_Impl(void);
	void ProcessControlInputs_Impl(uint8);
	void GetComponentWorldPosition_Impl(int32 component, CVector &pos);
	bool IsComponentPresent_Impl(int32 component) { return true; }
	void BlowUpCar_Impl(CEntity *ent);

	void RenderWaterOutPolys(void);
	void ApplyWaterResistance(void);
	void SetupModelNodes();
	void PruneWakeTrail(void);
	void AddWakePoint(CVector point);
	void DoDriveByShootings(void);

	static CBoat *apFrameWakeGeneratingBoats[4];
	
	static bool IsSectorAffectedByWake(CVector2D sector, float fSize, CBoat **apBoats);
	static float IsVertexAffectedByWake(CVector vecVertex, CBoat *pBoat);
	static void FillBoatList(void);

#ifdef COMPATIBLE_SAVES
	void Save_Impl(uint8*& buf);
	void Load_Impl(uint8*& buf);
#endif
	static const uint32 nSaveStructSize;

};
#endif // rouz edit (Claude)