//+ rouz edit (Claude)
// Buoyancy of physical entities and boats, in C
#include "common.h"
#include <string.h>

#include "Timer.h"
#include "WaterLevel.h"
#include "ModelIndices.h"
#include "ModelRegistry.h"
#include "ColModel.h"
#include "Physical.h"
#include "PhysicalForces.h"
#include "EntityLayout.h"
#include "HandlingMgr.h"
#include "VectorMath.h"
#include "Floater.h"

#define ENT(e) Entity_GetData(e)
#define PHYS(e) Physical_GetData(e)
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable(e)->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)

FloaterState mod_Buoyancy;

float fVolMultiplier = 1.0f;
// amount of boat volume in bounding box
// 1.0-volume is the empty space in the bbox
float fBoatVolumeDistribution[9] = {
	// rear
	0.75f, 0.9f, 0.75f,
	0.95f, 1.0f, 0.95f,
	0.4f, 0.7f, 0.4f
	// bow
};
float fBoatVolumeDistributionCat[9] = {
	0.9f, 0.3f, 0.9f,
	1.0f, 0.5f, 1.0f,
	0.95f, 0.4f, 0.95f
};
float fBoatVolumeDistributionSail[9] = {
	0.55f, 0.95f, 0.55f,
	0.75f, 1.1f, 0.75f,
	0.3f, 0.8f, 0.3f
};
float fBoatVolumeDistributionDinghy[9] = {
	0.65f, 0.85f, 0.65f,
	0.85f, 1.1f, 0.85f,
	0.65f, 0.95f, 0.65f
};
float fBoatVolumeDistributionSpeed[9] = {
	0.7f, 0.9f, 0.7f,
	0.95f, 1.0f, 0.95f,
	0.6f, 0.7f, 0.6f
};

static VectorMath3
ToC(CVector v)
{
	VectorMath3 r = { v.x, v.y, v.z };
	return r;
}

static CVector
FromC(VectorMath3 v)
{
	CVector r;
	r.x = v.x; r.y = v.y; r.z = v.z;
	return r;
}

static VectorMath3
FromCol(CollisionVector3 v)
{
	VectorMath3 r;
	memcpy(&r.x, &v.x, sizeof(float));
	memcpy(&r.y, &v.y, sizeof(float));
	memcpy(&r.z, &v.z, sizeof(float));
	return r;
}

static VectorMath3
EntityPosition(CEntity *e)
{
	const CMatrix *m = MAT(e);
	VectorMath3 r = { m->px, m->py, m->pz };
	return r;
}

static FloaterBoatKind
BoatKindFromModel(int model)
{
	// Map the boat model to the C boat kind used for box tuning
	switch(model){
	case MI_SPEEDER: return FLOATER_BOAT_SPEEDER;
	case MI_REEFER: return FLOATER_BOAT_REEFER;
	case MI_RIO: return FLOATER_BOAT_RIO;
	case MI_SQUALO: return FLOATER_BOAT_SQUALO;
	case MI_TROPIC: return FLOATER_BOAT_TROPIC;
	case MI_SKIMMER: return FLOATER_BOAT_SKIMMER;
	case MI_COASTG: return FLOATER_BOAT_COASTG;
	case MI_DINGHY: return FLOATER_BOAT_DINGHY;
	case MI_MARQUIS: return FLOATER_BOAT_MARQUIS;
	case MI_JETMAX: return FLOATER_BOAT_JETMAX;
	case MI_PREDATOR:
	default: return FLOATER_BOAT_PREDATOR;
	}
}

// Read the water level under the entity and copy its matrix, false when there is no water
static bool
StartProcess(FloaterState *s, CEntity *e)
{
	const CMatrix *m = MAT(e);
	s->m_numSteps = 2.0f;

	if(!WaterLevel_GetWaterLevelXYZ(m->px, m->py, m->pz, &s->m_waterlevel, ENT(e)->bTouchingWater))
		return false;
	memcpy(s->m_matrix, m->f, sizeof(s->m_matrix));
	return true;
}

static void
PreCalcSetup(FloaterState *s, CEntity *e, float buoyancy)
{
	// Delegate the box tuning and accumulator reset to the C implementation
	int32 model = ENT(e)->m_modelIndex;
	bool isBoat = Entity_IsVehicle(ENT(e)) && VEH(e)->m_vehType == VEHICLE_TYPE_BOAT;
	CColModel *colModel = (CColModel*)ModelRegistry_Collision(ModelRegistry_Get(model));
	Floater_PreCalcSetup(s, FromCol(colModel->boundingBox.min), FromCol(colModel->boundingBox.max), isBoat, BoatKindFromModel(model), EntityPosition(e), buoyancy);
}

static float
SimpleSumBuoyancyData(FloaterState *s, CVector *waterLevel)
{
	// Delegate to the C implementation
	return Floater_SumBuoyancyData(s, ToC(*waterLevel), fVolMultiplier);
}

// waterLevel is a local x,y point, m_position is the global position of the floater and zpos the global z coordinate of the floater
static void
FindWaterLevel(FloaterState *s, VectorMath3 zpos, CVector *waterLevel, tWaterLevel *waterPosition, CVector *normal)
{
	CVector xWaterLevel = FromC(Floater_RotateOffset(s, ToC(*waterLevel)));
	WaterLevel_GetWaterLevelXYZ(xWaterLevel.x + s->m_position.x, xWaterLevel.y + s->m_position.y, s->m_position.z,
		&waterLevel->z, true);
	waterLevel->z -= xWaterLevel.z + zpos.z;	// make local

	// Also get the normal when asked
	if(normal && waterLevel->z >= s->m_dimMin.z)
		*normal = WaterLevel_GetWaterNormal(xWaterLevel.x + s->m_position.x, xWaterLevel.y + s->m_position.y);
	*waterPosition = (tWaterLevel)Floater_ClampWaterLevel(s, &waterLevel->z);
}

static void
SimpleCalcBuoyancy(FloaterState *s)
{
	float x, y;
	tWaterLevel waterPosition;

	// Floater is divided into 3x3 parts. Process and sum each of them
	for(x = s->m_dimMin.x; x <= s->m_dimMax.x; x += s->m_step.x){
		for(y = s->m_dimMin.y; y <= s->m_dimMax.y; y += s->m_step.y){
			CVector waterLevel;
			waterLevel.x = x; waterLevel.y = y; waterLevel.z = 0.0f;
			FindWaterLevel(s, s->m_positionZ, &waterLevel, &waterPosition, NULL);
			fVolMultiplier = 1.0f;
			if(waterPosition != FLOATER_ABOVE_WATER)
				SimpleSumBuoyancyData(s, &waterLevel);
		}
	}

	// Delegate the normalisation to the C implementation
	Floater_NormaliseVolume(s);
}

static bool
CalcBuoyancyForce(FloaterState *s, CVector *point, CVector *impulse)
{
	// Delegate to the C implementation
	VectorMath3 p, i;
	if(!Floater_CalcForce(s, *Timer_GetTimeStep(), &p, &i))
		return false;
	*point = FromC(p);
	*impulse = FromC(i);
	return true;
}

bool
Buoyancy_ProcessBuoyancy(CEntity *phys, float buoyancy, CVector *point, CVector *impulse)
{
	FloaterState *s = &mod_Buoyancy;
	bool f;

	if(!StartProcess(s, phys))
		return false;

	// The buoyancy was worked out for the game's gravity, it goes with the current one like the weight it holds up
	buoyancy *= GRAVITY_RATIO;

	PreCalcSetup(s, phys, buoyancy);
	SimpleCalcBuoyancy(s);
	f = CalcBuoyancyForce(s, point, impulse);
	if(s->m_isBoat)
		return true;
	return f;
}

static const float *
BoatVolumeDistribution(int32 model)
{
	switch(model){
	case MI_RIO:
		return fBoatVolumeDistributionCat;
	case MI_SQUALO:
	case MI_SPEEDER:
	case MI_JETMAX:
		return fBoatVolumeDistributionSpeed;
	case MI_COASTG:
	case MI_DINGHY:
		return fBoatVolumeDistributionDinghy;
	case MI_MARQUIS:
		return fBoatVolumeDistributionSail;
	case MI_PREDATOR:
	case MI_SKIMMER:
	case MI_REEFER:
	case MI_TROPIC:
	default:
		return fBoatVolumeDistribution;
	}
}

bool
Buoyancy_ProcessBuoyancyBoat(CEntity *veh, float buoyancy, CVector *point, CVector *impulse, bool bNoTurnForce)
{
	FloaterState *s = &mod_Buoyancy;
	const float *distribution;
	float x, y, volDiv;
	int ix, i;
	tWaterLevel waterPosition;
	CVector waterNormal;

	if(!StartProcess(s, veh))
		return false;

	// The buoyancy was worked out for the game's gravity, it goes with the current one like the weight it holds up
	buoyancy *= GRAVITY_RATIO;

	PreCalcSetup(s, veh, buoyancy);

	distribution = BoatVolumeDistribution(ENT(veh)->m_modelIndex);

	// Floater is divided into 3x3 parts. Process and sum each of them
	volDiv = 1.0f/((s->m_dimMax.z - s->m_dimMin.z)*sq(s->m_numSteps+1.0f));
	ix = 0;
	for(x = s->m_dimMin.x; x <= s->m_dimMax.x; x += s->m_step.x){
		i = ix;
		for(y = s->m_dimMin.y; y <= s->m_dimMax.y; y += s->m_step.y){
			CVector waterLevel;
			waterLevel.x = x; waterLevel.y = y; waterLevel.z = 0.0f;
			FindWaterLevel(s, s->m_positionZ, &waterLevel, &waterPosition, &waterNormal);
			fVolMultiplier = distribution[i];
			if(waterPosition != FLOATER_ABOVE_WATER){
				float volume = SimpleSumBuoyancyData(s, &waterLevel);
				float upImpulse = volume * volDiv * buoyancy * (*Timer_GetTimeStep());
				VectorMath3 local = { x, y, 0.0f };
				VectorMath3 speed = Physical_GetSpeed(PHYS(veh), VectorMath_MatrixTimesVector3x3(MAT(veh)->f, local));
				float speedAlongNormal = speed.x*waterNormal.x + speed.y*waterNormal.y + speed.z*waterNormal.z;
				// Delegate the damping of the impulse to the C implementation
				float finalImpulse = Floater_DampedImpulse(upImpulse, speedAlongNormal, VEH(veh)->pHandling->fSuspensionDampingLevel);
				impulse->z += finalImpulse;
				if(!bNoTurnForce){
					VectorMath3 p = Floater_RotateOffset(s, ToC(waterLevel));
					Physical_ApplyTurnForce(Entity_GetPlaceable(veh), PHYS(veh),
						finalImpulse*waterNormal.x, finalImpulse*waterNormal.y, finalImpulse*waterNormal.z, p.x, p.y, p.z);
				}
			}
			i += 3;
		}
		ix++;
	}

	s->m_volumeUnderWater *= volDiv;

	*point = FromC(Floater_RotateOffset(s, s->m_impulsePoint));
	return s->m_isBoat || s->m_haveVolume;
}
//- rouz edit (Claude)
