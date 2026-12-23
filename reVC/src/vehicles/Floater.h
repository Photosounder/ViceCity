//+ rouz edit (Claude)
#pragma once
#include "FloaterMath.h"
typedef struct CEntity CEntity;

enum tWaterLevel
{
	FLOATER_ABOVE_WATER,
	FLOATER_IN_WATER,
	FLOATER_UNDER_WATER,
};
typedef enum tWaterLevel tWaterLevel;

//+ rouz edit (Claude)
// cBuoyancy's implementation, in Floater.c
bool Buoyancy_ProcessBuoyancy(CEntity *phys, float buoyancy, CVector *point, CVector *impulse);
bool Buoyancy_ProcessBuoyancyBoat(CEntity *veh, float buoyancy, CVector *point, CVector *impulse, bool bNoTurnForce);

extern FloaterState mod_Buoyancy;
//- rouz edit (Claude)
//- rouz edit (Claude)
