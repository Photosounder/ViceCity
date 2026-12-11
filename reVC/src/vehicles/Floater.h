//+ rouz edit (Claude)
#pragma once
#include "FloaterMath.h"
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CEntity CEntity;
#endif // rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude)
class CPhysical;
#endif // rouz edit (Claude)

enum tWaterLevel
{
	FLOATER_ABOVE_WATER,
	FLOATER_IN_WATER,
	FLOATER_UNDER_WATER,
};
#ifndef __cplusplus // rouz edit (Claude)
typedef enum tWaterLevel tWaterLevel;
#endif // rouz edit (Claude)

//+ rouz edit (Claude)
// cBuoyancy's implementation, in Floater.c
#ifdef __cplusplus
extern "C" {
#endif
bool Buoyancy_ProcessBuoyancy(CEntity *phys, float buoyancy, CVector *point, CVector *impulse);
bool Buoyancy_ProcessBuoyancyBoat(CEntity *veh, float buoyancy, CVector *point, CVector *impulse, bool bNoTurnForce);
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
class CEntity;
class CVehicle;
class cBuoyancy : public FloaterState
{
public:
	bool ProcessBuoyancy(CPhysical *phys, float buoyancy, CVector *point, CVector *impulse) {
		return Buoyancy_ProcessBuoyancy((CEntity*)phys, buoyancy, point, impulse);
	}
	bool ProcessBuoyancyBoat(CVehicle *veh, float buoyancy, CVector *point, CVector *impulse, bool bNoTurnForce) {
		return Buoyancy_ProcessBuoyancyBoat((CEntity*)veh, buoyancy, point, impulse, bNoTurnForce);
	}
};
static_assert(sizeof(cBuoyancy) == sizeof(FloaterState), "cBuoyancy C layout");
extern "C" cBuoyancy mod_Buoyancy;
#else
extern FloaterState mod_Buoyancy;
#endif
//- rouz edit (Claude)
//- rouz edit (Claude)
