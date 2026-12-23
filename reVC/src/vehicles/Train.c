//+ rouz edit (Claude)
// The El-Train and subway wagons, in C (the trains are only built with GTA_TRAIN)
#include "common.h"
#include "ModelRegistry.h" // rouz edit (ChatGPT)
#include "main.h"

#include "Timer.h"
#include "ModelIndices.h"
#include "FileMgr.h"
#include "Streaming.h"
#include "Pad.h"
#include "Camera.h"
#include "Coronas.h"
#include "World.h"
#include "Ped.h"
#include "DMAudio.h"
#include "HandlingMgr.h"
#include "Train.h"
#include "AudioScriptObject.h"
#include "Pools.h" // rouz edit (ChatGPT)
#include "VehicleLogic.h"
#include "VehicleModelInfo.h"
#include "ClumpModelInfo.h"
#include "BaseModelInfo.h"
#include "PlayerInfo.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "Physical.h"
#include "VectorMath.h"
#include "MatrixMath.h"
#include "WorkBuffer.h"
#include "SharedText.h"
#include "ColPoint.h"
#include "ColModel.h"
#include "audio_enums.h"
#include "soundlist.h"
#include <stdio.h>
#include <stdlib.h>

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define TRAIN(e) ((CTrainData*)((CVehicleStruct*)ENTCHK(e, ENTCHK_TRAIN) + 1)) // rouz edit (Claude)

static CTrainNode* pTrackNodes;
static int16 NumTrackNodes;
static float StationDist[3] = { 873.0f, 1522.0f, 2481.0f };
static float TotalLengthOfTrack;
static float TotalDurationOfTrack;
static CTrainInterpolationLine aLineBits[17];
static float EngineTrackPosition[2];
static float EngineTrackSpeed[2];

static CTrainNode* pTrackNodes_S;
static int16 NumTrackNodes_S;
static float StationDist_S[4] = { 55.0f, 1388.0f, 2337.0f, 3989.0f };
static float TotalLengthOfTrack_S;
static float TotalDurationOfTrack_S;
static CTrainInterpolationLine aLineBits_S[18];
static float EngineTrackPosition_S[4];
static float EngineTrackSpeed_S[4];

CVector Train_aStationCoors[3];
CVector Train_aStationCoors_S[4];

static bool bTrainArrivalAnnounced[3] = {false, false, false};

#ifdef GTA_TRAIN
// The entity's matrix times a vector, as CMatrix * CVector
static CVector
MatTimes(void *e, CVector v)
{
	return VectorMath_MatrixTimesVector((const float (*)[4])MAT(e)->f, v);
}

// A point between two track nodes, (1-f)*a + f*b
static CVector
Lerp(const CVector *a, const CVector *b, float f)
{
	CVector r;
	r.x = (1.0f - f)*a->x + f*b->x;
	r.y = (1.0f - f)*a->y + f*b->y;
	r.z = (1.0f - f)*a->z + f*b->z;
	return r;
}

// The position of the left light, mirrored from the right one
static CVector
MirrorLight(void *e, CVector lightR, float lightPosX)
{
	CMatrix *m = MAT(e);
	const float lr[3] = { lightR.x, lightR.y, lightR.z };
	const float rt[3] = { m->rx, m->ry, m->rz };
	float ll[3];
	VehicleLogic_MirrorLight(lr, rt, lightPosX, ll);
	CVector r = { ll[0], ll[1], ll[2] };
	return r;
}

// Spawns a wagon on the given track, added to the world
static void
CreateWagon(float position, int8 first, int8 last, int16 group, int16 id, uint8 track)
{
	// Allocate the train wagon from the vehicle pool without invoking C++ new.
	CTrain *train = Train_New(MI_TRAIN, PERMANENT_VEHICLE);
	CTrainData *t = TRAIN(train);
	MatrixMath_SetTranslate(MAT(train)->f, 0.0f, 0.0f, 0.0f);
	ENT(train)->m_status = STATUS_ABANDONED;
	VEH(train)->bIsLocked = true;
	t->m_fWagonPosition = position;
	t->m_bIsFirstWagon = first;
	t->m_bIsLastWagon = last;
	t->m_nWagonGroup = group;
	t->m_nWagonId = id;
	t->m_nCurTrackNode = 0;
	if(track == TRACK_SUBWAY)
		t->m_nTrackId = TRACK_SUBWAY;
	World_Add((CEntity*)train);
}
#endif

void
Train_Init(CVehicle *veh, int32 id)
{
	CTrainData *t = TRAIN(veh);
	// Initialize both doors even when the optional train body is disabled
	for(int doorIndex=0;doorIndex<2;++doorIndex)
		TrainDoor_Init(&t->Doors[doorIndex]);
#ifdef GTA_TRAIN
	VehicleModelInfoC *mi = (VehicleModelInfoC*)ModelRegistry_Get(id); // rouz edit (ChatGPT)
	CPhysicalData *ph = PHYS(veh);
	VEH(veh)->m_vehType = VEHICLE_TYPE_TRAIN;
	VEH(veh)->pHandling = &mod_HandlingManager.HandlingData[(tVehicleType)mi->m_handlingId];
	Entity_SetModelIndex((CEntity*)veh, id);

	TrainDoor_SetLimits(&t->Doors[0], 0.8f, 0.0f, 1, 0);
	TrainDoor_SetLimits(&t->Doors[1], -0.8f, 0.0f, 0, 0);

	ph->m_fMass = 100000000.0f;
	ph->m_fTurnMass = 100000000.0f;
	ph->m_fAirResistance = 0.9994f;
	ph->m_fElasticity = 0.05f;

	t->m_bProcessDoor = true;
	t->m_bTrainStopping = false;
	t->m_nTrackId = TRACK_ELTRAIN;
	VEH(veh)->m_nNumMaxPassengers = 5;
	t->m_nDoorTimer = (*Timer_GetTimeInMilliseconds());
	t->m_nDoorState = TRAIN_DOOR_CLOSED;

	ENT(veh)->bUsesCollision = true;
	ENT(veh)->m_status = STATUS_TRAIN_MOVING;

#ifdef FIX_BUGS
	t->m_isFarAway = true;
#endif
#else
	assert(0 && "No trains in this game");
#endif
}

void
Train_SetModelIndex(CVehicle *veh, uint32 id)
{
#ifdef GTA_TRAIN
	CTrainData *t = TRAIN(veh);
	int i;

	Vehicle_SetModelIndexImpl(veh, id);
	for(i = 0; i < NUM_TRAIN_NODES; i++)
		t->m_aTrainNodes[i] = nil;
	ClumpModelInfo_FillFrameArray((RpClump*)ENT(veh)->m_rwObject, t->m_aTrainNodes);
#endif
}

void
Train_ProcessControl(CVehicle *veh)
{
#ifdef GTA_TRAIN
	CTrainData *t = TRAIN(veh);
	CPhysicalData *ph = PHYS(veh);
	CEntityData *e = ENT(veh);
	CMatrix *m = MAT(veh);

	if(gbModelViewer || t->m_isFarAway && ((*Timer_GetFrameCounter()) + t->m_nWagonId) & 0xF)
		return;

	CTrainNode *trackNodes;
	int16 numTrackNodes;
	float totalLengthOfTrack;
	float *engineTrackPosition;
	float *engineTrackSpeed;

	if(t->m_nTrackId == TRACK_SUBWAY){
		trackNodes = pTrackNodes_S;
		numTrackNodes = NumTrackNodes_S;
		totalLengthOfTrack = TotalLengthOfTrack_S;
		engineTrackPosition = EngineTrackPosition_S;
		engineTrackSpeed = EngineTrackSpeed_S;
	}else{
		trackNodes = pTrackNodes;
		numTrackNodes = NumTrackNodes;
		totalLengthOfTrack = TotalLengthOfTrack;
		engineTrackPosition = EngineTrackPosition;
		engineTrackSpeed = EngineTrackSpeed;
	}

	float trackPositionRear = engineTrackPosition[t->m_nWagonGroup] - t->m_fWagonPosition;
	if(trackPositionRear < 0.0f)
		trackPositionRear += totalLengthOfTrack;

	// Advance current node to appropriate position
	float pos1, pos2;
	int nextTrackNode = t->m_nCurTrackNode + 1;
	pos1 = trackNodes[t->m_nCurTrackNode].t;
	if(nextTrackNode < numTrackNodes)
		pos2 = trackNodes[nextTrackNode].t;
	else{
		nextTrackNode = 0;
		pos2 = totalLengthOfTrack;
	}
	while(trackPositionRear < pos1 || trackPositionRear > pos2){
		t->m_nCurTrackNode = (t->m_nCurTrackNode+1) % numTrackNodes;
		nextTrackNode = t->m_nCurTrackNode + 1;
		pos1 = trackNodes[t->m_nCurTrackNode].t;
		if(nextTrackNode < numTrackNodes)
			pos2 = trackNodes[nextTrackNode].t;
		else{
			nextTrackNode = 0;
			pos2 = totalLengthOfTrack;
		}
	}
	float dist = trackNodes[nextTrackNode].t - trackNodes[t->m_nCurTrackNode].t;
	if(dist < 0.0f)
		dist += totalLengthOfTrack;
	float f = (trackPositionRear - trackNodes[t->m_nCurTrackNode].t)/dist;
	CVector posRear = Lerp(&trackNodes[t->m_nCurTrackNode].p, &trackNodes[nextTrackNode].p, f);

	// Now same again for the front
	float trackPositionFront = trackPositionRear + 20.0f;
	if(trackPositionFront > totalLengthOfTrack)
		trackPositionFront -= totalLengthOfTrack;
	int curTrackNodeFront = t->m_nCurTrackNode;
	int nextTrackNodeFront = curTrackNodeFront + 1;
	pos1 = trackNodes[curTrackNodeFront].t;
	if(nextTrackNodeFront < numTrackNodes)
		pos2 = trackNodes[nextTrackNodeFront].t;
	else{
		nextTrackNodeFront = 0;
		pos2 = totalLengthOfTrack;
	}
	while(trackPositionFront < pos1 || trackPositionFront > pos2){
		curTrackNodeFront = (curTrackNodeFront+1) % numTrackNodes;
		nextTrackNodeFront = curTrackNodeFront + 1;
		pos1 = trackNodes[curTrackNodeFront].t;
		if(nextTrackNodeFront < numTrackNodes)
			pos2 = trackNodes[nextTrackNodeFront].t;
		else{
			nextTrackNodeFront = 0;
			pos2 = totalLengthOfTrack;
		}
	}
	dist = trackNodes[nextTrackNodeFront].t - trackNodes[curTrackNodeFront].t;
	if(dist < 0.0f)
		dist += totalLengthOfTrack;
	f = (trackPositionFront - trackNodes[curTrackNodeFront].t)/dist;
	CVector posFront = Lerp(&trackNodes[curTrackNodeFront].p, &trackNodes[nextTrackNodeFront].p, f);

	// Now set matrix
	m->px = (posRear.x + posFront.x)/2.0f;
	m->py = (posRear.y + posFront.y)/2.0f;
	m->pz = (posRear.z + posFront.z)/2.0f;
	CVector fwd = { posFront.x - posRear.x, posFront.y - posRear.y, posFront.z - posRear.z };
	VectorMath_Normalise(&fwd);
	CVector zAxis = { 0.0f, 0.0f, 1.0f };
	CVector right = VectorMath_Cross(fwd, zAxis);
	VectorMath_Normalise(&right);
	CVector up = VectorMath_Cross(right, fwd);
	m->rx = right.x; m->ry = right.y; m->rz = right.z;
	m->ux = up.x; m->uy = up.y; m->uz = up.z;
	m->fx = fwd.x; m->fy = fwd.y; m->fz = fwd.z;

	// Set speed
	ph->m_vecMoveSpeed.x = fwd.x*engineTrackSpeed[t->m_nWagonGroup]/60.0f;
	ph->m_vecMoveSpeed.y = fwd.y*engineTrackSpeed[t->m_nWagonGroup]/60.0f;
	ph->m_vecMoveSpeed.z = fwd.z*engineTrackSpeed[t->m_nWagonGroup]/60.0f;
	t->m_fSpeed = engineTrackSpeed[t->m_nWagonGroup]/60.0f;
	ph->m_vecTurnSpeed.x = 0.0f;
	ph->m_vecTurnSpeed.y = 0.0f;
	ph->m_vecTurnSpeed.z = 0.0f;

	if(engineTrackSpeed[t->m_nWagonGroup] > 0.001f){
		e->m_status = STATUS_TRAIN_MOVING;
		t->m_bTrainStopping = false;
		t->m_bProcessDoor = true;
	}else{
		e->m_status = STATUS_TRAIN_NOT_MOVING;
		t->m_bTrainStopping = true;
	}

	// Delegate the distance check to the C implementation
	CVector camPos;
	Camera_GetPosition(&camPos);
	float cdx = posFront.x - camPos.x, cdy = posFront.y - camPos.y;
	t->m_isFarAway = VehicleLogic_IsBeyond(Sqrt(cdx*cdx + cdy*cdy), sq(250.0f));

	if(t->m_fWagonPosition == 20.0f && t->m_fSpeed > 0.0001f)
		// Delegate the height check to the C implementation
		if(VehicleLogic_HeightDifferenceBelow(camPos.z, m->pz, 15.0f))
			Pad_StartShakeTrain(Pad_GetPad(0), m->px, m->py);

	if(t->m_bProcessDoor)
		switch(t->m_nDoorState){
		case TRAIN_DOOR_CLOSED:
			if(t->m_bTrainStopping){
				t->m_nDoorTimer = (*Timer_GetTimeInMilliseconds()) + 1000;
				t->m_nDoorState = TRAIN_DOOR_OPENING;
				DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_TRAIN_DOOR_CLOSE, 0.0f);
			}
			break;

		case TRAIN_DOOR_OPENING:
			if((*Timer_GetTimeInMilliseconds()) < t->m_nDoorTimer){
				Train_OpenTrainDoor(veh, 1.0f - (t->m_nDoorTimer - (*Timer_GetTimeInMilliseconds()))/1000.0f);
			}else{
				Train_OpenTrainDoor(veh, 1.0f);
				t->m_nDoorState = TRAIN_DOOR_OPEN;
			}
			break;

		case TRAIN_DOOR_OPEN:
			if(!t->m_bTrainStopping){
				t->m_nDoorTimer = (*Timer_GetTimeInMilliseconds()) + 1000;
				t->m_nDoorState = TRAIN_DOOR_CLOSING;
				DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_TRAIN_DOOR_OPEN, 0.0f);
			}
			break;

		case TRAIN_DOOR_CLOSING:
			if((*Timer_GetTimeInMilliseconds()) < t->m_nDoorTimer){
				Train_OpenTrainDoor(veh, (t->m_nDoorTimer - (*Timer_GetTimeInMilliseconds()))/1000.0f);
			}else{
				Train_OpenTrainDoor(veh, 0.0f);
				t->m_nDoorState = TRAIN_DOOR_CLOSED;
				t->m_bProcessDoor = false;
			}
			break;
		}

	Matrix_UpdateRW(m);
	Entity_UpdateRwFrame((CEntity*)veh);
	Physical_RemoveAndAddImpl((CEntity*)veh);

	e->bIsStuck = false;
	e->bIsInSafePosition = true;
	e->bWasPostponed = false;

	// request/remove model
	if(t->m_isFarAway){
		if(e->m_rwObject)
			Entity_DeleteRwObject((CEntity*)veh);
	}else if(Streaming_HasModelLoaded(MI_TRAIN)){ // rouz edit (ChatGPT)
		if(e->m_rwObject == nil){
			e->m_modelIndex = -1;
			Entity_SetModelIndex((CEntity*)veh, MI_TRAIN);
		}
	}else{
		CVector player;
		PlayerInfo_GetPlayerCoors(&player);
		if(player.z * m->pz >= 0.0f)
			Streaming_RequestModel(MI_TRAIN, STREAMFLAGS_DEPENDENCY); // rouz edit (ChatGPT)
	}

	// Hit stuff
	if(t->m_bIsFirstWagon && e->m_status == STATUS_TRAIN_MOVING){
		CColModel *col = ModelInfo_GetData(ModelRegistry_Get(e->m_modelIndex))->m_colModel;
		float maxY = col->boundingBox.max.y;
		CVector front;
		front.x = m->px + m->fx*maxY + ph->m_vecMoveSpeed.x*(*Timer_GetTimeStep());
		front.y = m->py + m->fy*maxY + ph->m_vecMoveSpeed.y*(*Timer_GetTimeStep());
		front.z = m->pz + m->fz*maxY + ph->m_vecMoveSpeed.z*(*Timer_GetTimeStep());

		int x, xmin, xmax;
		int y, ymin, ymax;

		xmin = World_GetSectorIndexX(front.x - 3.0f);
		if(xmin < 0) xmin = 0;
		xmax = World_GetSectorIndexX(front.x + 3.0f);
		if(xmax > NUMSECTORS_X-1) xmax = NUMSECTORS_X-1;
		ymin = World_GetSectorIndexY(front.y - 3.0f);
		if(ymin < 0) ymin = 0;
		ymax = World_GetSectorIndexY(front.y + 3.0f);
		if(ymax > NUMSECTORS_Y-1) ymax = NUMSECTORS_X-1;

		World_AdvanceCurrentScanCode();

		for(y = ymin; y <= ymax; y++)
			for(x = xmin; x <= xmax; x++){
				CSector *s = World_GetSector(x, y);
				Train_TrainHitStuff(veh, &s->m_lists[ENTITYLIST_VEHICLES]);
				Train_TrainHitStuff(veh, &s->m_lists[ENTITYLIST_VEHICLES_OVERLAP]);
				Train_TrainHitStuff(veh, &s->m_lists[ENTITYLIST_PEDS]);
				Train_TrainHitStuff(veh, &s->m_lists[ENTITYLIST_PEDS_OVERLAP]);
			}
	}
#endif // GTA_TRAIN
}

void
Train_PreRender(CVehicle *veh)
{
#ifdef GTA_TRAIN
	VehicleModelInfoC *mi = (VehicleModelInfoC*)ModelRegistry_Get(ENT(veh)->m_modelIndex); // rouz edit (ChatGPT)
	CTrainData *t = TRAIN(veh);
	CMatrix *m = MAT(veh);
	uintptr id = (uintptr)veh;

	if(t->m_bIsFirstWagon){
		CVector camPos;
		Camera_GetPosition(&camPos);
		CVector lookVector = { m->px - camPos.x, m->py - camPos.y, m->pz - camPos.z };
		float camDist = Sqrt(lookVector.x*lookVector.x + lookVector.y*lookVector.y + lookVector.z*lookVector.z);
		if(camDist != 0.0f){
			float inv = 1.0f/camDist;
			lookVector.x *= inv;
			lookVector.y *= inv;
			lookVector.z *= inv;
		}else{
			lookVector.x = 1.0f;
			lookVector.y = 0.0f;
			lookVector.z = 0.0f;
		}
		float behindness = lookVector.x*m->fx + lookVector.y*m->fy + lookVector.z*m->fz;

		if(behindness < 0.0f){
			// In front of train
			CVector lightPos = mi->m_positions[TRAIN_POS_LIGHT_FRONT];
			CVector lightR = MatTimes(veh, lightPos);
			// Delegate the position of the left light to the C implementation
			CVector lightL = MirrorLight(veh, lightR, lightPos.x);

			float intensity = -0.4f*behindness + 0.2f;
			float size = 1.0f - behindness;

			if(behindness < -0.9f && camDist < 35.0f){
				// directly in front
				Coronas_RegisterCoronaType(id + 10, 255*intensity, 255*intensity, 255*intensity, 255,
					&lightL, size, 80.0f,
					CORONA_TYPE_NORMAL, CORONA_FLARE_HEADLIGHTS, CORONA_REFLECTION_ON,
					CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, 0.0f);
				Coronas_RegisterCoronaType(id + 11, 255*intensity, 255*intensity, 255*intensity, 255,
					&lightR, size, 80.0f,
					CORONA_TYPE_NORMAL, CORONA_FLARE_HEADLIGHTS, CORONA_REFLECTION_ON,
					CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, 0.0f);
			}else{
				Coronas_RegisterCoronaType(id + 10, 255*intensity, 255*intensity, 255*intensity, 255,
					&lightL, size, 80.0f,
					CORONA_TYPE_NORMAL, CORONA_FLARE_NONE, CORONA_REFLECTION_ON,
					CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, 0.0f);
				Coronas_RegisterCoronaType(id + 11, 255*intensity, 255*intensity, 255*intensity, 255,
					&lightR, size, 80.0f,
					CORONA_TYPE_NORMAL, CORONA_FLARE_NONE, CORONA_REFLECTION_ON,
					CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, 0.0f);
			}
		}
	}

	if(t->m_bIsLastWagon){
		CVector lightPos = mi->m_positions[TRAIN_POS_LIGHT_REAR];
		CVector lightR = MatTimes(veh, lightPos);
		// Delegate the position of the left light to the C implementation
		CVector lightL = MirrorLight(veh, lightR, lightPos.x);

		Coronas_RegisterCoronaType(id + 12, 255, 0, 0, 255,
			&lightL, 1.0f, 80.0f,
			CORONA_TYPE_NORMAL, CORONA_FLARE_NONE, CORONA_REFLECTION_ON,
			CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, 0.0f);
		Coronas_RegisterCoronaType(id + 13, 255, 0, 0, 255,
			&lightR, 1.0f, 80.0f,
			CORONA_TYPE_NORMAL, CORONA_FLARE_NONE, CORONA_REFLECTION_ON,
			CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, 0.0f);
	}
#endif
}

void
Train_Render(CVehicle *veh)
{
#ifdef GTA_TRAIN
	Entity_RenderImpl((CEntity*)veh);
#endif
}

void
Train_TrainHitStuff(CVehicle *veh, CPtrList *list)
{
#ifdef GTA_TRAIN
	CPtrNode *node;
	CPhysical *phys;

	for(node = list->first; node; node = node->next){
		phys = (CPhysical*)node->item;
		if((void*)phys != (void*)veh && VehicleLogic_HeightDifferenceBelow(MAT(veh)->pz, MAT(phys)->pz, 1.5f))
			PHYS(phys)->bHitByTrain = true;
	}
#endif
}

void
Train_AddPassenger(CVehicle *veh, CPed *ped)
{
#ifdef GTA_TRAIN
	CVehicleData *v = VEH(veh);
	int i = ((CPedStruct*)ped)->ped.m_vehDoor;
	if((i == TRAIN_POS_LEFT_ENTRY || i == TRAIN_POS_MID_ENTRY || i == TRAIN_POS_RIGHT_ENTRY) && v->pPassengers[i] == nil){
		v->pPassengers[i] = ped;
		v->m_nNumPassengers++;
	}else{
		for(i = 0; i < 6; i++)
			if(v->pPassengers[i] == nil){
				v->pPassengers[i] = ped;
				v->m_nNumPassengers++;
				return;
			}
	}
#endif
}

void
Train_OpenTrainDoor(CVehicle *veh, float ratio)
{
#ifdef GTA_TRAIN
	CTrainData *t = TRAIN(veh);
	if(ENT(veh)->m_rwObject == nil)
		return;

	CMatrix doorL, doorR;
	doorL.m_attachment = nil;
	doorL.m_hasRwMatrix = false;
	doorR.m_attachment = nil;
	doorR.m_hasRwMatrix = false;
	Matrix_Attach(&doorL, RwFrameGetMatrix(t->m_aTrainNodes[TRAIN_DOOR_LHS]), false);
	Matrix_Attach(&doorR, RwFrameGetMatrix(t->m_aTrainNodes[TRAIN_DOOR_RHS]), false);
	CVector posL = { doorL.px, doorL.py, doorL.pz };
	CVector posR = { doorR.px, doorR.py, doorR.pz };

	bool isClosed = TrainDoor_IsClosed(&t->Doors[0]);	// useless

	TrainDoor_Open(&t->Doors[0], ratio);
	TrainDoor_Open(&t->Doors[1], ratio);

	if(isClosed)
		TrainDoor_RetTranslationWhenClosed(&t->Doors[0]);	// useless

	posL.y = t->Doors[0].m_fPosn;
	posR.y = t->Doors[1].m_fPosn;

	MatrixMath_SetTranslate(doorL.f, posL.x, posL.y, posL.z);
	MatrixMath_SetTranslate(doorR.f, posR.x, posR.y, posR.z);

	Matrix_UpdateRW(&doorL);
	Matrix_UpdateRW(&doorR);
	Matrix_Destruct(&doorL);
	Matrix_Destruct(&doorR);
#endif
}



void
Train_InitTrains(void)
{
#ifdef GTA_TRAIN
	int i, j;

	// El train
	if(pTrackNodes == nil)
		Train_ReadAndInterpretTrackFile("data\\paths\\tracks.dat", &pTrackNodes, &NumTrackNodes, 3, StationDist,
			&TotalLengthOfTrack, &TotalDurationOfTrack, aLineBits, false);
	// Subway
	if(pTrackNodes_S == nil)
		Train_ReadAndInterpretTrackFile("data\\paths\\tracks2.dat", &pTrackNodes_S, &NumTrackNodes_S, 4, StationDist_S,
			&TotalLengthOfTrack_S, &TotalDurationOfTrack_S, aLineBits_S, true);

	int trainId;
	Streaming_LoadAllRequestedModels(false);
	if(ModelRegistry_Find("train", 0, MODELINFOSIZE-1, &trainId)) // rouz edit (ChatGPT)
		Streaming_RequestModel(trainId, 0); // rouz edit (ChatGPT)
	Streaming_LoadAllRequestedModels(false);

	// El-Train wagons
	float wagonPositions[] = { 0.0f, 20.0f, 40.0f,  0.0f, 20.0f };
	int8 firstWagon[]  = { 1, 0, 0,  1, 0 };
	int8 lastWagon[]   = { 0, 0, 1,  0, 1 };
	int16 wagonGroup[] = { 0, 0, 0,  1, 1 };
	for(i = 0; i < 5; i++)
		CreateWagon(wagonPositions[i], firstWagon[i], lastWagon[i], wagonGroup[i], i, TRACK_ELTRAIN);

	// Subway wagons
	float wagonPositions_S[] = { 0.0f, 20.0f,  0.0f, 20.0f,  0.0f, 20.0f,  0.0f, 20.0f };
	int8 firstWagon_S[]  = { 1, 0,  1, 0,  1, 0,  1, 0 };
	int8 lastWagon_S[]   = { 0, 1,  0, 1,  0, 1,  0, 1 };
	int16 wagonGroup_S[] = { 0, 0,  1, 1,  2, 2,  3, 3 };
	for(i = 0; i < 8; i++)
		CreateWagon(wagonPositions_S[i], firstWagon_S[i], lastWagon_S[i], wagonGroup_S[i], i, TRACK_SUBWAY);

	// This code is actually useless, it seems it was used for announcements once
	for(i = 0; i < 3; i++){
		for(j = 0; pTrackNodes[j].t < StationDist[i]; j++);
		Train_aStationCoors[i] = pTrackNodes[j].p;
	}
	for(i = 0; i < 4; i++){
		for(j = 0; pTrackNodes_S[j].t < StationDist_S[i]; j++);
		Train_aStationCoors_S[i] = pTrackNodes_S[j].p;
	}
#endif
}

void
Train_Shutdown(void)
{
#ifdef GTA_TRAIN
	free(pTrackNodes); // rouz edit (ChatGPT)
	free(pTrackNodes_S); // rouz edit (ChatGPT)
	pTrackNodes = nil;
	pTrackNodes_S = nil;
#endif
}

void
Train_ReadAndInterpretTrackFile(const char *filename, CTrainNode **nodes, int16 *numNodes, int32 numStations, float *stationDists,
		float *totalLength, float *totalDuration, CTrainInterpolationLine *interpLines, bool rightRail)
{
#ifdef GTA_TRAIN
	bool readingFile = false;
	int bp, lp;
	int i, tmp;

	if(*nodes == nil){
		readingFile = true;

		FileMgr_LoadFile(filename, work_buff, sizeof(work_buff), "r");
		*gString = '\0';
		for(bp = 0, lp = 0; work_buff[bp] != '\n'; bp++, lp++)
			gString[lp] = work_buff[bp];
		bp++;
		// BUG: game doesn't terminate string and uses numNodes in sscanf directly
		gString[lp] = '\0';
		sscanf(gString, "%d", &tmp);
		*numNodes = tmp;
		*nodes = (CTrainNode*)malloc(sizeof(CTrainNode)*(*numNodes)); // rouz edit (ChatGPT)

		for(i = 0; i < *numNodes; i++){
			*gString = '\0';
			for(lp = 0; work_buff[bp] != '\n'; bp++, lp++)
				gString[lp] = work_buff[bp];
			bp++;
			// BUG: game doesn't terminate string
			gString[lp] = '\0';
			sscanf(gString, "%f %f %f", &(*nodes)[i].p.x, &(*nodes)[i].p.y, &(*nodes)[i].p.z);
		}

		// Coordinates are of one of the rails, but we want the center
		float toCenter = rightRail ? 0.9f : -0.9f;
		CVector fwd;
		CVector zAxis = { 0.0f, 0.0f, 1.0f };
		for(i = 0; i < *numNodes; i++){
			const CVector *next = i == *numNodes-1 ? &(*nodes)[0].p : &(*nodes)[i+1].p;
			fwd.x = next->x - (*nodes)[i].p.x;
			fwd.y = next->y - (*nodes)[i].p.y;
			fwd.z = next->z - (*nodes)[i].p.z;
			CVector right = VectorMath_Cross(fwd, zAxis);
			VectorMath_Normalise(&right);
			(*nodes)[i].p.x -= right.x*toCenter;
			(*nodes)[i].p.y -= right.y*toCenter;
			(*nodes)[i].p.z -= right.z*toCenter;
		}
	}

	// Calculate length of segments and track
	float t = 0.0f;
	for(i = 0; i < *numNodes; i++){
		(*nodes)[i].t = t;
		const CVector *next = &(*nodes)[(i+1) % (*numNodes)].p;
		float dx = next->x - (*nodes)[i].p.x, dy = next->y - (*nodes)[i].p.y;
		t += Sqrt(dx*dx + dy*dy);
	}
	*totalLength = t;

	// Find correct z values
	if(readingFile){
		CColPoint colpoint;
		CEntity *entity;
		for(i = 0; i < *numNodes; i++){
			CVector p = (*nodes)[i].p;
			p.z += 1.0f;
			if(World_ProcessVerticalLineP(&p, p.z-0.5f, &colpoint, &entity, true, false, false, false, true, false, nil))
				(*nodes)[i].p.z = colpoint.point.z;
			(*nodes)[i].p.z += 0.2f;
		}
	}

	// Create animation for stopping at stations
	// TODO: figure out magic numbers?
	float position = 0.0f;
	float time = 0.0f;
	int j = 0;
	for(i = 0; i < numStations; i++){
		// Start at full speed
		interpLines[j].type = 1;
		interpLines[j].time = time;
		interpLines[j].position = position;
		interpLines[j].speed = 15.0f;
		interpLines[j].acceleration = 0.0f;
		j++;
		// distance to next keyframe
		float dist = (stationDists[i]-40.0f) - position;
		time += dist/15.0f;
		position += dist;

		// Now slow down 40 units before stop
		interpLines[j].type = 2;
		interpLines[j].time = time;
		interpLines[j].position = position;
		interpLines[j].speed = 15.0f;
		interpLines[j].acceleration = -45.0f/32.0f;
		j++;
		time += 80.0f/15.0f;
		position += 40.0f;	// at station

		// stopping
		interpLines[j].type = 0;
		interpLines[j].time = time;
		interpLines[j].position = position;
		interpLines[j].speed = 0.0f;
		interpLines[j].acceleration = 0.0f;
		j++;
		time += 25.0f;

		// accelerate again
		interpLines[j].type = 2;
		interpLines[j].time = time;
		interpLines[j].position = position;
		interpLines[j].speed = 0.0f;
		interpLines[j].acceleration = 45.0f/32.0f;
		j++;
		time += 80.0f/15.0f;
		position += 40.0f;	// after station
	}
	// last keyframe
	interpLines[j].type = 1;
	interpLines[j].time = time;
	interpLines[j].position = position;
	interpLines[j].speed = 15.0f;
	interpLines[j].acceleration = 0.0f;
	j++;
	*totalDuration = time + (*totalLength - position)/15.0f;

	// end
	interpLines[j].time = *totalDuration;
#endif
}

void
PlayAnnouncement(uint8 sound, uint8 station)
{
	// this was gone in a PC version but inlined on PS2
	// Allocate a pooled audio script object without invoking C++ new.
	// Access raw storage through the C store or pool API
	cAudioScriptObject *obj = ((cAudioScriptObject*)CPool_New(Pools_GetAudioScriptObjectPool()));
	assert(obj);
	AudioScriptObject_Reset(obj);
	obj->AudioId = sound;
	// Copy the position components into the C audio script record
	const CVector scriptPosition = Train_aStationCoors[station];
	obj->Posn.x = scriptPosition.x;
	obj->Posn.y = scriptPosition.y;
	obj->Posn.z = scriptPosition.z;
	obj->AudioEntity = AEHANDLE_NONE;
	DMAudio_CreateOneShotScriptObject(obj);
}

void
ProcessTrainAnnouncements(void)
{
#ifdef GTA_TRAIN
	for (int i = 0; i < ARRAY_SIZE(StationDist); i++) {
		for (int j = 0; j < ARRAY_SIZE(EngineTrackPosition); j++) {
			if (!bTrainArrivalAnnounced[i]) {
				float preDist = StationDist[i] - 100.0f;
				if (preDist < 0.0f)
					preDist += TotalLengthOfTrack;
				if (EngineTrackPosition[j] > preDist && EngineTrackPosition[j] < StationDist[i]) {
					bTrainArrivalAnnounced[i] = true;
					PlayAnnouncement(SCRIPT_SOUND_TRAIN_ANNOUNCEMENT_1, i);
					break;
				}
			} else {
				float postDist = StationDist[i] + 10.0f;
#ifdef FIX_BUGS
				if (postDist > TotalLengthOfTrack)
					postDist -= TotalLengthOfTrack;
#else
				if (postDist < 0.0f) // does this even make sense here?
					postDist += TotalLengthOfTrack;
#endif
				if (EngineTrackPosition[j] > StationDist[i] && EngineTrackPosition[j] < postDist) {
					bTrainArrivalAnnounced[i] = false;
					PlayAnnouncement(SCRIPT_SOUND_TRAIN_ANNOUNCEMENT_2, i);
					break;
				}
			}
		}
	}
#endif
}

void
Train_UpdateTrains(void)
{
#ifdef GTA_TRAIN
	int i, j;
	uint32 time;
	float t, deltaT;
	CVector camPos;
	Camera_GetPosition(&camPos);

	if(camPos.x > 200.0f && camPos.x < 1600.0f &&
	   camPos.y > -1000.0f && camPos.y < 500.0f){
		// Update El-Train

		time = (*Timer_GetTimeInMilliseconds());
		for(i = 0; i < 2; i++){
			t = TotalDurationOfTrack * (float)(time & 0x1FFFF)/0x20000;
			// find current frame
			for(j = 0; t > aLineBits[j+1].time; j++);

			deltaT = t - aLineBits[j].time;
			switch(aLineBits[j].type){
			case 0:	// standing still
				EngineTrackPosition[i] = aLineBits[j].position;
				EngineTrackSpeed[i] = 0.0f;
				break;
			case 1:	// moving with constant speed
				EngineTrackPosition[i] = aLineBits[j].position + aLineBits[j].speed*deltaT;
				EngineTrackSpeed[i] = (TotalDurationOfTrack*1000.0f/0x20000) * aLineBits[j].speed;
				break;
			case 2:	// accelerating/braking
				EngineTrackPosition[i] = aLineBits[j].position + (aLineBits[j].speed + aLineBits[j].acceleration*deltaT)*deltaT;
				EngineTrackSpeed[i] = (TotalDurationOfTrack*1000.0f/0x20000)*aLineBits[j].speed + 2.0f*aLineBits[j].acceleration*deltaT;
				break;
			}

			// time offset for each train
			time += 0x20000/2;
		}

		ProcessTrainAnnouncements();
	}

	// Update Subway
	time = (*Timer_GetTimeInMilliseconds());
	for(i = 0; i < 4; i++){
		t = TotalDurationOfTrack_S * (float)(time & 0x3FFFF)/0x40000;
		// find current frame
		for(j = 0; t > aLineBits_S[j+1].time; j++);

		deltaT = t - aLineBits_S[j].time;
		switch(aLineBits_S[j].type){
		case 0:	// standing still
			EngineTrackPosition_S[i] = aLineBits_S[j].position;
			EngineTrackSpeed_S[i] = 0.0f;
			break;
		case 1:	// moving with constant speed
			EngineTrackPosition_S[i] = aLineBits_S[j].position + aLineBits_S[j].speed*deltaT;
			EngineTrackSpeed_S[i] = (TotalDurationOfTrack*1000.0f/0x40000) * aLineBits_S[j].speed;
			break;
		case 2:	// accelerating/braking
			EngineTrackPosition_S[i] = aLineBits_S[j].position + (aLineBits_S[j].speed + aLineBits_S[j].acceleration*deltaT)*deltaT;
			EngineTrackSpeed_S[i] = (TotalDurationOfTrack*1000.0f/0x40000)*aLineBits_S[j].speed + 2.0f*aLineBits_S[j].acceleration*deltaT;
			break;
		}

		// time offset for each train
		time += 0x40000/4;
	}
#endif
}
//- rouz edit (Claude)
