//+ rouz edit (Claude)
// C version of PedAttractor.cpp, std::vector is replaced by growable arrays and the virtual functions by switches on the attractor type
#include "common.h"
#include "PedAttractor.h"
#include "PedAttractorMath.h"

#include "General.h"
#include "Vehicle.h"
#include "World.h"
#include "MemoryHeap.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "Placeable.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define ROW(m,r) (*(CVector*)&(m)->r##x)

static const int gcMaxSizeOfAtmQueue = 1;
static const int gcMaxSizeOfSeatQueue = 1;
static const int gcMaxSizeOfStopQueue = 5;
static const int gcMaxSizeOfPizzaQueue = 5;
#define gcMaxSizeOfShelterQueue 5
static const int gcMaxSizeOfIceCreamQueue = 1;

// CPedShelterAttractor::ms_displacements
static CVector ms_displacements[gcMaxSizeOfShelterQueue];
static int32 ms_numDisplacements;

static CVector
VecSub(CVector a, CVector b)
{
	CVector r = { a.x - b.x, a.y - b.y, a.z - b.z };
	return r;
}

static float
VecDot(CVector a, CVector b)
{
	return a.x*b.x + a.y*b.y + a.z*b.z;
}

static void
PtrVec_Push(PedAttractorPtrVec *v, void *p)
{
	// Grow the array when it is full
	if(v->size >= v->cap){
		v->cap = v->cap ? v->cap*2 : 4;
		v->data = (void**)realloc(v->data, v->cap*sizeof(void*));
		assert(v->data);
	}
	v->data[v->size++] = p;
}

static void
PtrVec_Erase(PedAttractorPtrVec *v, int32 i)
{
	memmove(&v->data[i], &v->data[i+1], (v->size - i - 1)*sizeof(void*));
	v->size--;
}

static int32
PtrVec_Find(const PedAttractorPtrVec *v, const void *p)
{
	int32 i;
	for(i = 0; i < v->size; i++)
		if(v->data[i] == p)
			return i;
	return -1;
}

CPedAttractorManager*
GetPedAttractorManager(void)
{
// mobile just has a static here:
/*
	static CPedAttractorManager pedAttrMgr;
	return &pedAttrMgr;
*/
	static CPedAttractorManager *pedAttrMgr;
	if(pedAttrMgr == nil){
		PUSH_MEMID(MEMID_PED_ATTR);
		// Allocate the zeroed manager, its arrays start empty
		pedAttrMgr = (CPedAttractorManager*)calloc(1, sizeof(CPedAttractorManager));
		assert(pedAttrMgr);
		POP_MEMID();
	}
	return pedAttrMgr;
}

static void
SetIceCreamEffect(C2dEffect *e, float px, float py, float dirx)
{
	CollisionVector3 pos = { px, py, 0.0f };
	CollisionVector3 dir = { dirx, 0.0f, 0.0f };
	Effect2dColor col = { 0, 0, 0, 0 };
	e->col = col;
	e->type = EFFECT_PED_ATTRACTOR;
	e->pos = pos;
	e->pedattr.useDir = dir;
	e->pedattr.queueDir = dir;
	e->pedattr.type = ATTRACTOR_ICECREAM;
}

static void
VehicleToEffect_Init(CVehicleToEffect *self, CVehicle *pVehicle)
{
	memset(self, 0, sizeof(*self));
	self->m_pVehicle = pVehicle;
	SetIceCreamEffect(&self->m_effects[1], 2.0f, 1.0f, -1.0f);
	SetIceCreamEffect(&self->m_effects[3], 2.0f, -0.5f, -1.0f);
	SetIceCreamEffect(&self->m_effects[0], -2.0f, 1.0f, 1.0f);
	SetIceCreamEffect(&self->m_effects[2], -2.0f, -0.5f, 1.0f);
}

static const C2dEffect*
VehicleToEffect_ChooseEffect(const CVehicleToEffect *self, const CVector *pos)
{
	CMatrix *m;
	CVector d;
	if (!self->m_pVehicle)
		return nil;
	m = MAT(self->m_pVehicle);
	d = VecSub(*pos, ROW(m, p));
	if (VecDot(d, ROW(m, r)) > 0.0f) {
		if (VecDot(d, ROW(m, f)) > 0.0f)
			return &self->m_effects[1];
		else
			return &self->m_effects[3];
	}
	else {
		if (VecDot(d, ROW(m, f)) > 0.0f)
			return &self->m_effects[0];
		else
			return &self->m_effects[2];
	}
}

static bool
VehicleToEffect_HasThisEffect(const CVehicleToEffect *self, const C2dEffect *pEffect)
{
	int i;
	for (i = 0; i < NUM_ATTRACTORS_FOR_ICECREAM_VAN; i++) {
		if (pEffect == &self->m_effects[i])
			return true;
	}
	return false;
}

const C2dEffect*
PedAttractorManager_GetEffectForIceCreamVan(CVehicle *pVehicle, const CVector *pos)
{
	CPedAttractorManager *self = GetPedAttractorManager();
	int32 i;
	for (i = 0; i < self->numVehicleToEffect; i++) {
		if (self->vVehicleToEffect[i].m_pVehicle == pVehicle)
			return VehicleToEffect_ChooseEffect(&self->vVehicleToEffect[i], pos);
	}
	PUSH_MEMID(MEMID_PED_ATTR);
	// Append a new vehicle entry, growing the array when it is full
	if (self->numVehicleToEffect >= self->capVehicleToEffect) {
		self->capVehicleToEffect = self->capVehicleToEffect ? self->capVehicleToEffect*2 : 4;
		self->vVehicleToEffect = (CVehicleToEffect*)realloc(self->vVehicleToEffect, self->capVehicleToEffect*sizeof(CVehicleToEffect));
		assert(self->vVehicleToEffect);
	}
	VehicleToEffect_Init(&self->vVehicleToEffect[self->numVehicleToEffect++], pVehicle);
	POP_MEMID();
	// Always the stored copy, the original without FIX_BUGS returned an effect of a destroyed local
	return VehicleToEffect_ChooseEffect(&self->vVehicleToEffect[self->numVehicleToEffect-1], pos);
}

CVehicle*
PedAttractorManager_GetIceCreamVanForEffect(C2dEffect *pEffect)
{
	CPedAttractorManager *self = GetPedAttractorManager();
	int32 i;
	for (i = 0; i < self->numVehicleToEffect; i++) {
		if (VehicleToEffect_HasThisEffect(&self->vVehicleToEffect[i], pEffect))
			return self->vVehicleToEffect[i].m_pVehicle;
	}
	return nil;
}

static CPedAttractor*
FindAssociatedAttractor(const C2dEffect *pEffect, PedAttractorPtrVec *vecAttractors)
{
	int32 i;
	for (i = 0; i < vecAttractors->size; i++) {
		CPedAttractor *a = (CPedAttractor*)vecAttractors->data[i];
		if (a->p2dEffect == pEffect)
			return a;
	}
	return nil;
}

void
PedAttractorManager_RemoveIceCreamVanEffects(C2dEffect *pEffect)
{
	CPedAttractorManager *self = GetPedAttractorManager();
	CVehicle *pVehicle = PedAttractorManager_GetIceCreamVanForEffect(pEffect);
	int32 i;
	if (!pVehicle)
		return;
	for (i = 0; i < self->numVehicleToEffect;) {
		CVehicleToEffect *assoc = &self->vVehicleToEffect[i];
		uint32 j, total = 0;
		if (assoc->m_pVehicle != pVehicle) {
			i++;
			continue;
		}
		for (j = 0; j < NUM_ATTRACTORS_FOR_ICECREAM_VAN; j++) {
			if (FindAssociatedAttractor(&assoc->m_effects[j], &self->vIceCreamAttractors))
				total++;
		}
		if (total > 0)
			i++;
		else {
			// Erase the entry
			memmove(assoc, assoc+1, (self->numVehicleToEffect - i - 1)*sizeof(CVehicleToEffect));
			self->numVehicleToEffect--;
		}
	}
}

static void
ComputeEffectPos(const C2dEffect *pEffect, const CMatrix *matrix, CVector *pos)
{
	PedAttractor_ComputeEffectPos(matrix->f, &pEffect->pos.x, &pos->x);
}

static void
ComputeEffectQueueDir(const C2dEffect *pEffect, const CMatrix *matrix, CVector *pos)
{
	PedAttractor_ComputeEffectDir(matrix->f, &pEffect->pedattr.queueDir.x, &pos->x);
}

static void
ComputeEffectUseDir(const C2dEffect *pEffect, const CMatrix *matrix, CVector *pos)
{
	PedAttractor_ComputeEffectDir(matrix->f, &pEffect->pedattr.useDir.x, &pos->x);
}

static CPedAttractor*
Attractor_Create(ePedAttractorType type, C2dEffect *pEffect, const CMatrix *matrix, int32 maxpeds, float qdist, float waitTime, float approachTime, float distance, float headingdiff, float posdisp, float headdisp)
{
	CPedAttractor *self = (CPedAttractor*)calloc(1, sizeof(CPedAttractor));
	assert(self);
	self->type = type;
	self->p2dEffect = pEffect;
	self->m_nMaxPedsInAttractor = maxpeds;
	self->m_fQueueDistance = qdist;
	self->m_fTimeInWaitQueue = waitTime;
	self->m_fTimeInApproachingQueue = approachTime;
	self->m_fDistanceToUseAttractor = distance;
	self->m_fAcceptableHeading = headingdiff;
	self->m_fMaxPositionDisplacement = posdisp;
	self->m_fMaxHeadingDisplacement = headdisp;
	ComputeEffectPos(pEffect, matrix, &self->vecEffectPos);
	ComputeEffectQueueDir(pEffect, matrix, &self->vecQueueDir);
	ComputeEffectUseDir(pEffect, matrix, &self->vecUseDir);
	return self;
}

static void
Attractor_Destroy(CPedAttractor *self)
{
	// The ice cream attractor's destructor removed its van's effects
	if (self->type == ATTRACTOR_ICECREAM)
		PedAttractorManager_RemoveIceCreamVanEffects(self->p2dEffect);
	free(self->vApproachingQueue.data);
	free(self->vWaitingQueue.data);
	free(self);
}

float
PedAttractor_GetHeadOfQueueWaitTime(CPedAttractor *self)
{
	return self->type == ATTRACTOR_PIZZA ? 2000.0f : 0.0f;
}

static void
Attractor_UpdatePedStateOnDeparture(const CPedAttractor *self, CPed *pPed)
{
	CPedData *ped = PED(pPed);
	switch (self->type) {
	case ATTRACTOR_PIZZA:
		if (ped->m_nPedMoney > 10)
			ped->m_nPedMoney -= 10;
		else
			ped->m_nPedMoney = 0;
		break;
	case ATTRACTOR_ATM:
		ped->m_nPedMoney += 20 * General_GetRandomNumberInRangeInt(1, 51);
		break;
	default:
		break;
	}
}

static bool
Attractor_IsAtHeadOfQueue(const CPedAttractor *self, CPed *pPed)
{
	if (self->type == ATTRACTOR_SHELTER)
		return true;
	// front() of an empty queue was undefined, an empty queue has no head
	return self->vWaitingQueue.size > 0 && self->vWaitingQueue.data[0] == pPed;
}

static float
Attractor_ComputeDeltaHeading(const CPedAttractor *self)
{
	return General_GetRandomNumberInRangeFloat(-self->m_fMaxHeadingDisplacement, self->m_fMaxHeadingDisplacement);
}

static float
Attractor_ComputeDeltaPos(const CPedAttractor *self)
{
	return General_GetRandomNumberInRangeFloat(-self->m_fMaxPositionDisplacement, self->m_fMaxPositionDisplacement);
}

static void
Attractor_ComputeAttractTime(const CPedAttractor *self, int32 id, bool approacher, float *time)
{
	if (approacher)
		*time = self->m_fTimeInApproachingQueue;
	else
		*time = self->m_fTimeInWaitQueue;
}

static CVector
ShelterAttractor_GetDisplacement(int32 qid)
{
	// Make the random displacements once, none closer than 1 to another
	if (ms_numDisplacements == 0) {
		int i = 0;
		while (i < gcMaxSizeOfShelterQueue) {
			float fRandomAngle = General_GetRandomNumberInRangeFloat(0.0f, TWOPI);
			float fRandomOffset = General_GetRandomNumberInRangeFloat(0.0f, 2.0f);
			CVector vecDisplacement = { fRandomOffset * sinf(fRandomAngle), fRandomOffset * cosf(fRandomAngle), 0.0f };
			bool close = false;
			int32 j;
			for (j = 0; j < ms_numDisplacements; j++) {
				CVector d = VecSub(ms_displacements[j], vecDisplacement);
				if (sqrtf(VecDot(d, d)) < 1.0f) {
					close = true;
					break;
				}
			}
			if (!close) {
				ms_displacements[ms_numDisplacements++] = vecDisplacement;
				i++;
			}
		}
	}
	return ms_displacements[qid];
}

static void
Attractor_ComputeAttractPos(const CPedAttractor *self, int32 qid, CVector *pos)
{
	if (!self->p2dEffect)
		return;
	// Shelters place peds at random displacements around the effect
	if (self->type == ATTRACTOR_SHELTER) {
		CVector d = ShelterAttractor_GetDisplacement(qid);
		pos->x = self->vecEffectPos.x + d.x;
		pos->y = self->vecEffectPos.y + d.y;
		pos->z = self->vecEffectPos.z + d.z;
		return;
	}
	pos->x = self->vecEffectPos.x - qid * self->vecQueueDir.x * self->m_fQueueDistance;
	pos->y = self->vecEffectPos.y - qid * self->vecQueueDir.y * self->m_fQueueDistance;
	pos->z = self->vecEffectPos.z - qid * self->vecQueueDir.z * self->m_fQueueDistance;
	if (qid != 0) {
		pos->x += Attractor_ComputeDeltaPos(self);
		pos->y += Attractor_ComputeDeltaPos(self);
	}
}

static void
Attractor_ComputeAttractHeading(const CPedAttractor *self, int32 qid, float *heading)
{
	if (self->type == ATTRACTOR_SHELTER) {
		*heading = General_GetRandomNumberInRangeFloat(0.0f, TWOPI);
		return;
	}
	*heading = General_GetRadianAngleBetweenPoints(qid != 0 ? self->vecQueueDir.x : self->vecUseDir.x, qid != 0 ? self->vecQueueDir.y : self->vecUseDir.y, 0.0f, 0.0f);
	if (qid != 0)
		*heading += Attractor_ComputeDeltaHeading(self);
}

// Sends a ped to the given queue slot
static void
Attractor_SetPedAttraction(CPedAttractor *self, CPed *pPed, int32 slot, bool approacher)
{
	CVector pos;
	float heading;
	float time;
	Attractor_ComputeAttractPos(self, slot, &pos);
	Attractor_ComputeAttractHeading(self, slot, &heading);
	Attractor_ComputeAttractTime(self, slot, approacher, &time);
	Ped_SetNewAttraction(pPed, self, &pos, heading, time, slot);
}

static bool
Attractor_RegisterPed(CPedAttractor *self, CPed *pPed)
{
	int32 i = PtrVec_Find(&self->vApproachingQueue, pPed);
	if (i >= 0) {
		PtrVec_Erase(&self->vApproachingQueue, i);
		return false;
	}
	if (self->vWaitingQueue.size + self->vApproachingQueue.size >= self->m_nMaxPedsInAttractor)
		return false;
	PtrVec_Push(&self->vApproachingQueue, pPed);
	Attractor_SetPedAttraction(self, pPed, self->vWaitingQueue.size, false);
	return true;
}

static bool
IsPedUsingAttractorOfThisType(int8 type, CPed *pPed)
{
	int32 objective = PED(pPed)->m_objective;
	switch (type) {
	case ATTRACTOR_ATM:
		if (objective == OBJECTIVE_GOTO_ATM_ON_FOOT)
			return true;
		break;
	case ATTRACTOR_SEAT:
		if (objective == OBJECTIVE_GOTO_SEAT_ON_FOOT)
			return true;
		break;
	case ATTRACTOR_STOP:
		if (objective == OBJECTIVE_GOTO_BUS_STOP_ON_FOOT || objective == OBJECTIVE_WAIT_ON_FOOT_AT_BUS_STOP || objective == OBJECTIVE_WAIT_ON_FOOT)
			return true;
		break;
	case ATTRACTOR_PIZZA:
		if (objective == OBJECTIVE_GOTO_PIZZA_ON_FOOT || objective == OBJECTIVE_WAIT_ON_FOOT)
			return true;
		break;
	case ATTRACTOR_SHELTER:
		if (objective == OBJECTIVE_GOTO_SHELTER_ON_FOOT || objective == OBJECTIVE_WAIT_ON_FOOT_AT_SHELTER)
			return true;
		break;
	case ATTRACTOR_ICECREAM:
		if (objective == OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT || objective == OBJECTIVE_WAIT_ON_FOOT_AT_ICE_CREAM_VAN)
			return true;
		break;
	}
	return false;
}

static void
Attractor_ClearPed(CPed *pPed)
{
	CPedData *ped = PED(pPed);
	ped->m_attractor = nil;
	ped->m_positionInQueue = -1;
	ped->bHasAlreadyUsedAttractor = true;
}

static bool
Attractor_IsIdle(CPed *pPed)
{
	return PED(pPed)->m_nPedState == PED_IDLE || PED(pPed)->m_nPedState == PED_NONE;
}

static bool Attractor_BroadcastDeparture(CPedAttractor *self, CPed *pPed);

static bool
Attractor_DeRegisterPed(CPedAttractor *self, CPed *pPed)
{
	int32 i = PtrVec_Find(&self->vApproachingQueue, pPed);
	if (i < 0)
		return Attractor_BroadcastDeparture(self, pPed);
	Attractor_ClearPed(pPed);
	if (IsPedUsingAttractorOfThisType(self->p2dEffect->pedattr.type, pPed))
		Ped_SetObjective(pPed, OBJECTIVE_NONE);
	else if (!Attractor_IsIdle(pPed)) {
		PtrVec_Erase(&self->vApproachingQueue, i);
		return true;
	}
	Ped_SetWanderPath(pPed, General_GetNodeHeadingFromVector(-self->vecQueueDir.x, -self->vecQueueDir.y));
	PtrVec_Erase(&self->vApproachingQueue, i);
	return true;
}

static bool
Attractor_BroadcastArrival(CPedAttractor *self, CPed *pPed)
{
	int32 i;
	if (PtrVec_Find(&self->vWaitingQueue, pPed) >= 0)
		return false;
	PtrVec_Push(&self->vWaitingQueue, pPed);
	i = PtrVec_Find(&self->vApproachingQueue, pPed);
	if (i >= 0)
		PtrVec_Erase(&self->vApproachingQueue, i);
	// Every approaching ped is sent to the free slot
	for (i = 0; i < self->vApproachingQueue.size; i++)
		Attractor_SetPedAttraction(self, (CPed*)self->vApproachingQueue.data[i], self->vWaitingQueue.size, false);
	return true;
}

static bool
Attractor_BroadcastDeparture(CPedAttractor *self, CPed *pPed)
{
	int qid = -1;
	int32 i;
	for (i = 0; i < self->vWaitingQueue.size; i++) {
		if (self->vWaitingQueue.data[i] == pPed)
			qid = i;
	}
	if (qid < 0)
		return false;
	// Move the ones behind forward, the original passes the departing ped every time, shelters skip this
	if (self->type != ATTRACTOR_SHELTER) {
		for (i = qid + 1; i < self->vWaitingQueue.size; i++)
			Attractor_SetPedAttraction(self, pPed, i - 1, true);
	}
	Attractor_ClearPed(pPed);
	if (!IsPedUsingAttractorOfThisType(self->p2dEffect->pedattr.type, pPed)) {
		if (Attractor_IsIdle(pPed))
			Ped_SetWanderPath(pPed, General_GetNodeHeadingFromVector(-self->vecQueueDir.x, -self->vecQueueDir.y));
	}
	else {
		Ped_SetObjective(pPed, OBJECTIVE_NONE);
		if (qid == 0)
			Ped_SetWanderPath(pPed, General_GetNodeHeadingFromVector(self->vecQueueDir.x, self->vecQueueDir.y));
		else if (qid == self->vWaitingQueue.size - 1)
			Ped_SetWanderPath(pPed, General_GetNodeHeadingFromVector(-self->vecQueueDir.x, -self->vecQueueDir.y));
		else
			Ped_SetWanderPath(pPed, General_GetNodeHeadingFromVector(-self->vecQueueDir.y, -self->vecQueueDir.x));
		Attractor_UpdatePedStateOnDeparture(self, pPed);
	}
	PtrVec_Erase(&self->vWaitingQueue, qid);
	// Every approaching ped is sent to the free slot
	for (i = 0; i < self->vApproachingQueue.size; i++)
		Attractor_SetPedAttraction(self, (CPed*)self->vApproachingQueue.data[i], self->vWaitingQueue.size, false);
	return true;
}

static bool
Attractor_IsRegisteredWithPed(const CPedAttractor *self, CPed *pPed)
{
	return PtrVec_Find(&self->vWaitingQueue, pPed) >= 0 || PtrVec_Find(&self->vApproachingQueue, pPed) >= 0;
}

static bool
Attractor_IsInQueue(const CPedAttractor *self, CPed *pPed)
{
	return PtrVec_Find(&self->vWaitingQueue, pPed) >= 0;
}

// The manager's list for an attractor type
static PedAttractorPtrVec*
Manager_GetList(CPedAttractorManager *self, int type)
{
	switch (type) {
	case ATTRACTOR_ATM: return &self->vAtmAttractors;
	case ATTRACTOR_SEAT: return &self->vSeatAttractors;
	case ATTRACTOR_STOP: return &self->vStopAttractors;
	case ATTRACTOR_PIZZA: return &self->vPizzaAttractors;
	case ATTRACTOR_SHELTER: return &self->vShelterAttractors;
	case ATTRACTOR_ICECREAM: return &self->vIceCreamAttractors;
	}
	return nil;
}

static bool
Manager_IsPedRegistered(CPed *pPed, PedAttractorPtrVec *vecAttractors)
{
	int32 i;
	for (i = 0; i < vecAttractors->size; i++) {
		if (Attractor_IsRegisteredWithPed((CPedAttractor*)vecAttractors->data[i], pPed))
			return true;
	}
	return false;
}

static bool
Manager_IsPedRegisteredWithEffect(CPedAttractorManager *self, CPed *pPed)
{
	return Manager_IsPedRegistered(pPed, &self->vAtmAttractors) ||
		Manager_IsPedRegistered(pPed, &self->vSeatAttractors) ||
		Manager_IsPedRegistered(pPed, &self->vStopAttractors) ||
		Manager_IsPedRegistered(pPed, &self->vPizzaAttractors) ||
		Manager_IsPedRegistered(pPed, &self->vShelterAttractors) ||
		Manager_IsPedRegistered(pPed, &self->vIceCreamAttractors);
}

// The checks all the manager's ped functions start with, gives the attractor's list or nil
static PedAttractorPtrVec*
Manager_CheckPedAndAttractor(CPedAttractorManager *self, CPed *pPed, CPedAttractor *pAttractor)
{
	if (!pAttractor)
		return nil;
	if (pAttractor->p2dEffect->type != EFFECT_PED_ATTRACTOR)
		return nil;
	if (!Manager_IsPedRegisteredWithEffect(self, pPed))
		return nil;
	return Manager_GetList(self, pAttractor->p2dEffect->pedattr.type);
}

// Removes a ped from an attractor of the list, freeing the attractor when nobody is left
static bool
Manager_DeRegisterPedFromList(CPed *pPed, CPedAttractor *pAttractor, PedAttractorPtrVec *vecAttractors)
{
	int32 i;
	if (!pAttractor)
		return false;
	i = PtrVec_Find(vecAttractors, pAttractor);
	if (i < 0)
		return false;
	Attractor_DeRegisterPed(pAttractor, pPed);
	if (pAttractor->vWaitingQueue.size + pAttractor->vApproachingQueue.size != 0)
		return true;
	PtrVec_Erase(vecAttractors, PtrVec_Find(vecAttractors, pAttractor));
	Attractor_Destroy(pAttractor);
	return true;
}

bool
PedAttractorManager_DeRegisterPed(CPed *pPed, CPedAttractor *pAttractor)
{
	CPedAttractorManager *self = GetPedAttractorManager();
	PedAttractorPtrVec *list = Manager_CheckPedAndAttractor(self, pPed, pAttractor);
	if (!list)
		return false;
	return Manager_DeRegisterPedFromList(pPed, pAttractor, list);
}

bool
PedAttractorManager_BroadcastArrival(CPed *pPed, CPedAttractor *pAttractor)
{
	CPedAttractorManager *self = GetPedAttractorManager();
	PedAttractorPtrVec *list = Manager_CheckPedAndAttractor(self, pPed, pAttractor);
	if (!list || PtrVec_Find(list, pAttractor) < 0)
		return false;
	Attractor_BroadcastArrival(pAttractor, pPed);
	return true;
}

bool
PedAttractorManager_BroadcastDeparture(CPed *pPed, CPedAttractor *pAttractor)
{
	// The original did the same as DeRegisterPed here
	CPedAttractorManager *self = GetPedAttractorManager();
	PedAttractorPtrVec *list = Manager_CheckPedAndAttractor(self, pPed, pAttractor);
	if (!list)
		return false;
	return Manager_DeRegisterPedFromList(pPed, pAttractor, list);
}

bool
PedAttractorManager_IsAtHeadOfQueue(CPed *pPed, CPedAttractor *pAttractor)
{
	CPedAttractorManager *self = GetPedAttractorManager();
	PedAttractorPtrVec *list = Manager_CheckPedAndAttractor(self, pPed, pAttractor);
	if (!list || PtrVec_Find(list, pAttractor) < 0)
		return false;
	return Attractor_IsAtHeadOfQueue(pAttractor, pPed);
}

bool
PedAttractorManager_IsInQueue(CPed *pPed, CPedAttractor *pAttractor)
{
	CPedAttractorManager *self = GetPedAttractorManager();
	PedAttractorPtrVec *list = Manager_CheckPedAndAttractor(self, pPed, pAttractor);
	if (!list || PtrVec_Find(list, pAttractor) < 0)
		return false;
	return Attractor_IsInQueue(pAttractor, pPed);
}

bool
PedAttractorManager_HasEmptySlot(const C2dEffect *pEffect)
{
	CPedAttractorManager *self = GetPedAttractorManager();
	PedAttractorPtrVec *list;
	const CPedAttractor *pAttractor;
	if (!pEffect)
		return false;
	if (pEffect->type != EFFECT_PED_ATTRACTOR)
		return false;
	list = Manager_GetList(self, pEffect->pedattr.type);
	if (!list)
		return true;
	pAttractor = FindAssociatedAttractor(pEffect, list);
	if (!pAttractor)
		return true;
	return pAttractor->vWaitingQueue.size + pAttractor->vApproachingQueue.size < pAttractor->m_nMaxPedsInAttractor;
}

bool
PedAttractorManager_IsApproachable(C2dEffect *pEffect, const CMatrix *matrix, int32 unused, CPed *pPed)
{
	CVector vecUseDir, vecEffectPos, useDir;
	CVector pedPos = ROW(MAT(pPed), p);
	if (pEffect->pedattr.type == ATTRACTOR_SHELTER) {
		CVector pos;
		ComputeEffectPos(pEffect, matrix, &pos);
		return World_GetIsLineOfSightClearP(&pedPos, &pos, true, false, false, false, false, false, false);
	}
	ComputeEffectUseDir(pEffect, matrix, &vecUseDir);
	ComputeEffectPos(pEffect, matrix, &vecEffectPos);
	// The side and cone test is done in C, then the path has to be clear
	if (PedAttractor_IsPedOnUsableSide(pEffect->pedattr.type, &vecUseDir.x, &vecEffectPos.x, &pedPos.x, &useDir.x) &&
		World_IsWanderPathClearP(&pedPos, &vecEffectPos, 2.0f, 0))
		return true;
	return false;
}

static CPedAttractor*
Manager_RegisterPed(CPedAttractorManager *self, CPed *pPed, C2dEffect *pEffect, const CMatrix *matrix, PedAttractorPtrVec *vecAttractors)
{
	CPedAttractor *pRegisteredAttractor = nil;
	int32 i;
	// Look for an existing attractor of this effect at the same place
	for (i = 0; i < vecAttractors->size; i++) {
		CPedAttractor *pAttractor = (CPedAttractor*)vecAttractors->data[i];
		CVector vEffectPos;
		ComputeEffectPos(pAttractor->p2dEffect, matrix, &vEffectPos);
		if (pAttractor->p2dEffect == pEffect && vEffectPos.x == pAttractor->vecEffectPos.x && vEffectPos.y == pAttractor->vecEffectPos.y && vEffectPos.z == pAttractor->vecEffectPos.z) {
			if (!PedAttractorManager_IsApproachable(pEffect, matrix, pAttractor->vWaitingQueue.size, pPed))
				return nil;
			pRegisteredAttractor = pAttractor;
			break;
		}
	}
	if (pRegisteredAttractor || !PedAttractorManager_IsApproachable(pEffect, matrix, 0, pPed)) {
		if (pRegisteredAttractor)
			Attractor_RegisterPed(pRegisteredAttractor, pPed);
		return pRegisteredAttractor;
	}
	PUSH_MEMID(MEMID_PED_ATTR);
	// Make a new attractor of the effect's type
	switch (pEffect->pedattr.type) {
	case ATTRACTOR_ATM:
		pRegisteredAttractor = Attractor_Create(ATTRACTOR_ATM, pEffect, matrix, gcMaxSizeOfAtmQueue, 1.0f, 30000.0f, 3000.0f, 0.2f, 0.15f, 0.1f, 0.1f);
		break;
	case ATTRACTOR_SEAT:
		pRegisteredAttractor = Attractor_Create(ATTRACTOR_SEAT, pEffect, matrix, gcMaxSizeOfSeatQueue, 1.0f, 30000.0f, 3000.0f, 0.125f, 0.1f, 0.1f, 0.1f);
		break;
	case ATTRACTOR_STOP:
		pRegisteredAttractor = Attractor_Create(ATTRACTOR_STOP, pEffect, matrix, gcMaxSizeOfStopQueue, 1.0f, 30000.0f, 3000.0f, 0.2f, 0.1f, 0.1f, 0.1f);
		break;
	case ATTRACTOR_PIZZA:
		pRegisteredAttractor = Attractor_Create(ATTRACTOR_PIZZA, pEffect, matrix, gcMaxSizeOfPizzaQueue, 1.0f, 30000.0f, 3000.0f, 0.2f, 0.1f, 0.1f, 0.1f);
		break;
	case ATTRACTOR_SHELTER:
		pRegisteredAttractor = Attractor_Create(ATTRACTOR_SHELTER, pEffect, matrix, gcMaxSizeOfShelterQueue, 1.0f, 30000.0f, 3000.0f, 0.5f, 6.28f, 0.1f, 0.1f);
		break;
	case ATTRACTOR_ICECREAM:
		pRegisteredAttractor = Attractor_Create(ATTRACTOR_ICECREAM, pEffect, matrix, gcMaxSizeOfIceCreamQueue, 1.0f, 30000.0f, 3000.0f, 0.2f, 0.3f, 0.1f, 0.1f);
		break;
	}
	if (pRegisteredAttractor)
		PtrVec_Push(vecAttractors, pRegisteredAttractor);
	POP_MEMID();
	if (pRegisteredAttractor)
		Attractor_RegisterPed(pRegisteredAttractor, pPed);
	return pRegisteredAttractor;
}

CPedAttractor*
PedAttractorManager_RegisterPedWithAttractorP(CPed *pPed, C2dEffect *pEffect, const CMatrix *matrix)
{
	CPedAttractorManager *self = GetPedAttractorManager();
	PedAttractorPtrVec *list;
	if (pEffect->type != EFFECT_PED_ATTRACTOR)
		return nil;
	if (Manager_IsPedRegisteredWithEffect(self, pPed))
		return nil;
	list = Manager_GetList(self, pEffect->pedattr.type);
	if (!list)
		return nil;
	return Manager_RegisterPed(self, pPed, pEffect, matrix, list);
}

bool
PedAttractorManager_RegisterPedWithAttractor(CPed *pPed, C2dEffect *pEffect, const CMatrix *matrix)
{
	return PedAttractorManager_RegisterPedWithAttractorP(pPed, pEffect, matrix) != nil;
}
//- rouz edit (Claude)
