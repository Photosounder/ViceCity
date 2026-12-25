//+ rouz edit (Claude)
// CStingerSegment and CStinger, formerly Stinger.cpp
#include "common.h"
#include "Stinger.h"
#include "ObjectLayout.h"
#include "EntityLayout.h"
#include "AutomobileLayout.h"
#include "BikeLayout.h"
#include "Physical.h"
#include "Ped.h"
#include "CopPed.h"
#include "Vehicle.h"
#include "VehicleModelInfo.h"
#include "ModelIndices.h"
#include "RpAnimBlend.h"
#include "AnimBlendAssociation.h"
#include "AnimManager.h"
#include "World.h"
#include "Particle.h"
#include "General.h"
#include "ObjectLogic.h"
#include "Timer.h"
#include "Pools.h"

uint32 NumOfStingerSegments;

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) (&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)

/* --  CStingerSegment  -- */

void
StingerSegment_Init(CEntity *self)
{
	CObjectStruct *o = (CObjectStruct*)self;
	CPhysicalData *ph = &o->base.physical;

	ph->m_fMass = 1.0f;
	ph->m_fTurnMass = 1.0f;
	ph->m_fAirResistance = 0.99999f;
	ph->m_fElasticity = 0.75f;
	ph->m_fBuoyancy = GTA_GRAVITY * ph->m_fMass * 0.1f; // rouz edit (Claude)
	ENT(self)->bExplosionProof = true;
	Entity_SetModelIndex(self, MI_PLC_STINGER);
	o->object.ObjectCreatedBy = CONTROLLED_SUB_OBJECT;
	NumOfStingerSegments++;
}

void
StingerSegment_Destruct(CEntity *self)
{
	NumOfStingerSegments--;
}

/* --  CStinger  -- */

void
Stinger_Construct(CStinger *s)
{
	s->bIsDeployed = false;
}

// Set an entity's position, as CPlaceable::SetPosition
static void
SetPosition(CEntity *e, const CVector *pos)
{
	PlaceableMatrix *m = MAT(e);
	m->px = pos->x;
	m->py = pos->y;
	m->pz = pos->z;
}

void
Stinger_Init(CStinger *s, CEntity *pPed)
{
	int32 i;
	PlaceableMatrix *pm = MAT(pPed);
	float heading;
	CObjectPool *objectPool = Pools_GetObjectPool();

	s->pOwner = pPed;
	for (i = 0; i < NUM_STINGER_SEGMENTS; i++) {
		// Allocate a stinger segment from the object pool
		s->pSpikes[i] = (CEntity*)CPool_New(objectPool);
#ifdef FIX_BUGS
		if (!s->pSpikes[i]) {
			int32 j;
			// Free a temporary object to make room
			for (j = 0; j < CPool_GetSize(objectPool); j++) {
				CEntity *existing = (CEntity*)CPool_GetSlot(objectPool, j);
				if (existing && ((CObjectStruct*)existing)->object.ObjectCreatedBy == TEMP_OBJECT) {
					int32 handle = CPool_GetIndex(objectPool, existing);
					World_Remove(existing);
					Entity_DestructEntity(existing);
					CPool_Delete(objectPool, existing);
					s->pSpikes[i] = (CEntity*)CPool_NewAt(objectPool, handle);
					break;
				}
			}
		}
		if (s->pSpikes[i])
#endif
			StingerSegment_Construct(s->pSpikes[i]);
#ifdef FIX_BUGS
		if (!s->pSpikes[i]) {
			// Abort!! Pool is full
			Stinger_Remove(s);
			return;
		}
#endif
		ENT(s->pSpikes[i])->bUsesCollision = false;
	}
	s->bIsDeployed = true;
	s->m_vPos.x = pm->px;
	s->m_vPos.y = pm->py;
	s->m_vPos.z = pm->pz - 1.0f;
	heading = Atan2(-pm->fx, pm->fy);
	s->m_fMax_Z = heading + HALFPI;

	for (i = 0; i < NUM_STINGER_SEGMENTS; i++) {
		Placeable_SetOrientation(Entity_GetPlaceable(s->pSpikes[i]), 0.0f, 0.0f, heading);
		SetPosition(s->pSpikes[i], &s->m_vPos);
	}

	for (i = 0; i < (int32)ARRAY_SIZE(s->m_vPositions); i++) {
		float k = 1.8f * Sin(DEGTORAD(i));
		s->m_vPositions[i].x = pm->fx * k;
		s->m_vPositions[i].y = pm->fy * k;
	}

	s->m_nSpikeState = STINGERSTATE_NONE;
	s->m_nTimeOfDeploy = (*Timer_GetTimeInMilliseconds());
}

void
Stinger_Remove(CStinger *s)
{
	int32 i;

	if (!s->bIsDeployed) return;

	for (i = 0; i < NUM_STINGER_SEGMENTS; i++) {
		CEntity *spikeSegment = s->pSpikes[i];

#ifdef FIX_BUGS
		if (spikeSegment) {
			World_Remove(spikeSegment);
			// Destroy and release the stinger segment
			Entity_DestructEntity(spikeSegment);
			CPool_Delete(Pools_GetObjectPool(), spikeSegment);
			s->pSpikes[i] = NULL;
		}
#else
		if (((CObjectStruct*)spikeSegment)->base.physical.m_entryInfoList.first != NULL)
			ENT(spikeSegment)->bRemoveFromWorld = true;
		else {
			// Destroy and release the stinger segment
			Entity_DestructEntity(spikeSegment);
			CPool_Delete(Pools_GetObjectPool(), spikeSegment);
		}
#endif
	}
	s->bIsDeployed = false;
}

void
Stinger_Deploy(CStinger *s, CEntity *pPed)
{
	// So total number of stingers allowed at the same time is 2, each by different CCopPed.
	if (NumOfStingerSegments < NUM_STINGER_SEGMENTS*2 && !PED(pPed)->bInVehicle && Ped_IsPedInControl(pPed)) {
		if (!s->bIsDeployed && RpAnimBlendClumpGetAssociation(ENT(pPed)->m_rwObject, ANIM_STD_THROW_UNDER) == NULL) {
			Stinger_Init(s, pPed);
#ifdef FIX_BUGS
			// Above call won't set it to true no more when object pool is full
			if (!s->bIsDeployed)
				return;
#endif
			Ped_SetPedState(pPed, PED_DEPLOY_STINGER);
			AnimManager_AddAnimation(ENT(pPed)->m_rwObject, ASSOCGRP_STD, ANIM_STD_THROW_UNDER);
		}
	}
}

static float
Dist(const CVector *a, float bx, float by, float bz)
{
	float dx = a->x - bx, dy = a->y - by, dz = a->z - bz;
	return Sqrt(dx*dx + dy*dy + dz*dz);
}

void
Stinger_CheckForBurstTyres(CStinger *s)
{
	PlaceableMatrix *fm = MAT(s->pSpikes[0]);
	PlaceableMatrix *lm = MAT(s->pSpikes[NUM_STINGER_SEGMENTS - 1]);
	CVector firstPos = { fm->px, fm->py, fm->pz + 0.2f };
	CVector lastPos = { lm->px, lm->py, lm->pz + 0.2f };
	CVector centre;
	float dist = Dist(&lastPos, firstPos.x, firstPos.y, firstPos.z);
	CEntity *vehsInRange[16];
	int16 numObjects;
	int32 i;

	if (dist < 0.1f) return;

	centre.x = (lastPos.x + firstPos.x) / 2.0f;
	centre.y = (lastPos.y + firstPos.y) / 2.0f;
	centre.z = (lastPos.z + firstPos.z) / 2.0f;
	World_FindObjectsInRangeP(&centre, dist, true, &numObjects, 15, vehsInRange,
		false, true, false, false, false);

	for (i = 0; i < numObjects; i++) {
		CVehicle *veh = (CVehicle*)vehsInRange[i];
		CAutomobileStruct *pAutomobile = NULL;
		CBikeStruct *pBike = NULL;
		float maxWheelDistToSpike;
		int wheelId;

		if (Vehicle_GetData(veh)->m_vehType == VEHICLE_TYPE_CAR)
			pAutomobile = (CAutomobileStruct*)veh;
		else if (Vehicle_GetData(veh)->m_vehType == VEHICLE_TYPE_BIKE)
			pBike = (CBikeStruct*)veh;

		if (pAutomobile == NULL && pBike == NULL) continue;

		maxWheelDistToSpike = sq(((VehicleModelInfoC*)ModelRegistry_Get(ENT(veh)->m_modelIndex))->m_wheelScale + 0.1f);

		for (wheelId = 0; wheelId < 4; wheelId++) {
			if ((pAutomobile != NULL && pAutomobile->automobile.m_aSuspensionSpringRatioPrev[wheelId] < 1.0f) ||
				(pBike != NULL && pBike->bike.m_aSuspensionSpringRatioPrev[wheelId] < 1.0f)) {
				CVector vecWheelPos = { 0.0f, 0.0f, 0.0f };
				int32 spike;
				if (pAutomobile != NULL){
					vecWheelPos.x = pAutomobile->automobile.m_aWheelColPoints[wheelId].point.x;
					vecWheelPos.y = pAutomobile->automobile.m_aWheelColPoints[wheelId].point.y;
					vecWheelPos.z = pAutomobile->automobile.m_aWheelColPoints[wheelId].point.z;
				}else if (pBike != NULL){
					vecWheelPos.x = pBike->bike.m_aWheelColPoints[wheelId].point.x;
					vecWheelPos.y = pBike->bike.m_aWheelColPoints[wheelId].point.y;
					vecWheelPos.z = pBike->bike.m_aWheelColPoints[wheelId].point.z;
				}

				for (spike = 0; spike < NUM_STINGER_SEGMENTS; spike++) {
					PlaceableMatrix *sm = MAT(s->pSpikes[spike]);
					if (Dist(&vecWheelPos, sm->px, sm->py, sm->pz) < maxWheelDistToSpike) {
						PlaceableMatrix *vm = MAT(veh);
						CVector dir = { vm->rx * 0.1f, vm->ry * 0.1f, vm->rz * 0.1f };
						int j;
						if (pBike) {
							if (wheelId < 2)
								Vehicle_BurstTyre(veh, CAR_PIECE_WHEEL_LF, true);
							else
								Vehicle_BurstTyre(veh, CAR_PIECE_WHEEL_LR, true);
						}
						else {
							switch (wheelId) {
							case 0: Vehicle_BurstTyre(veh, CAR_PIECE_WHEEL_LF, true); break;
							case 1: Vehicle_BurstTyre(veh, CAR_PIECE_WHEEL_LR, true); break;
							case 2: Vehicle_BurstTyre(veh, CAR_PIECE_WHEEL_RF, true); break;
							case 3: Vehicle_BurstTyre(veh, CAR_PIECE_WHEEL_RR, true); break;
							}
						}
						vecWheelPos.z += 0.15f;
						for (j = 0; j < 4; j++)
							Particle_AddParticle(PARTICLE_BULLETHIT_SMOKE, &vecWheelPos, &dir, NULL, 0.0f, 0, 0, 0, 0);
					}
				}
			}
		}
	}
}

// Only called when bIsDeployed
void
Stinger_Process(CStinger *s)
{
	switch (s->m_nSpikeState)
	{
	case STINGERSTATE_NONE:
		if (s->pOwner != NULL
			&& !PED(s->pOwner)->bInVehicle
			&& PED(s->pOwner)->m_nPedState == PED_DEPLOY_STINGER
			&& RpAnimBlendClumpGetAssociation(ENT(s->pOwner)->m_rwObject, ANIM_STD_THROW_UNDER)->currentTime > 0.39f)
		{
			int i;
			s->m_nSpikeState = STINGERSTATE_DEPLOYING;
			for (i = 0; i < NUM_STINGER_SEGMENTS; i++)
				World_Add(s->pSpikes[i]);
			Ped_SetIdle(s->pOwner);
		}
		break;
	case STINGERSTATE_DEPLOYED:
		if (s->pOwner != NULL && PED(s->pOwner)->m_nPedType == PEDTYPE_COP)
			CopPed_SetThrowsSpikeTrap((CCopPed*)s->pOwner, false);
		break;
	case STINGERSTATE_UNDEPLOYING:
		if ((*Timer_GetTimeInMilliseconds()) > s->m_nTimeOfDeploy + 2500)
			s->m_nSpikeState = STINGERSTATE_REMOVE;
		// no break
	case STINGERSTATE_DEPLOYING:
		if (s->m_nSpikeState == STINGERSTATE_DEPLOYING && (*Timer_GetTimeInMilliseconds()) > s->m_nTimeOfDeploy + 2500)
			s->m_nSpikeState = STINGERSTATE_DEPLOYED;
		else {
			// Delegate the angles of the segments to the C implementation
			float spikeAngles[2];
			int pos, spike;
			float angle1, angle2;
			CVector2D pos2d;
			CVector pos3d, lineStart;
			CColPoint colPoint;
			CEntity *pEntity;

			Stinger_SpikeAngles(s->m_fMax_Z, (*Timer_GetTimeInMilliseconds()) - s->m_nTimeOfDeploy, s->m_nSpikeState == STINGERSTATE_DEPLOYING, ARRAY_SIZE(s->m_vPositions), spikeAngles, &pos);
			angle1 = spikeAngles[0];
			angle2 = spikeAngles[1];

			pos2d = s->m_vPositions[pos];
			pos3d = s->m_vPos;
			lineStart.x = pos3d.x;
			lineStart.y = pos3d.y;
			lineStart.z = pos3d.z - 10.0f;
			if (World_ProcessVerticalLineP(&lineStart, pos3d.z, &colPoint, &pEntity, true, false, false, false, true, false, NULL))
				pos3d.z = colPoint.point.z + 0.15f;

			for (spike = 0; spike < NUM_STINGER_SEGMENTS; spike++) {
				CVector test = { pos3d.x + pos2d.x, pos3d.y + pos2d.y, pos3d.z + 0.6f };
				if (World_TestSphereAgainstWorld(test, 0.3f, NULL, true, false, false, true, false, false)){
					pos2d.x = 0.0f;
					pos2d.y = 0.0f;
				}

				if (spike % 2 == 0) {
					Placeable_SetOrientation(Entity_GetPlaceable(s->pSpikes[spike]), 0.0f, 0.0f, angle1);
					pos3d.x += pos2d.x;
					pos3d.y += pos2d.y;
				} else {
					Placeable_SetOrientation(Entity_GetPlaceable(s->pSpikes[spike]), 0.0f, 0.0f, angle2);
				}
				SetPosition(s->pSpikes[spike], &pos3d);
			}
		}
		break;
	case STINGERSTATE_REMOVE:
		Stinger_Remove(s);
#ifdef FIX_BUGS
		return;
#else
		break;
#endif
	}
	Stinger_CheckForBurstTyres(s);
}
//- rouz edit (Claude)
