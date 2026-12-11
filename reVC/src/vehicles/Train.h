#pragma once

#include "Vehicle.h"
#include "Door.h"

enum
{
	TRACK_ELTRAIN,
	TRACK_SUBWAY
};

enum
{
	TRAIN_DOOR_CLOSED,
	TRAIN_DOOR_OPENING,
	TRAIN_DOOR_OPEN,
	TRAIN_DOOR_CLOSING
};

enum eTrainNodes
{
	TRAIN_DOOR_LHS = 1,
	TRAIN_DOOR_RHS,
	NUM_TRAIN_NODES
};
#ifndef __cplusplus // rouz edit (Claude)
typedef enum eTrainNodes eTrainNodes;
#endif // rouz edit (Claude)

struct CTrainNode
{
	CVector p;	// position
	float t;	// xy-distance from start on track
};
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CTrainNode CTrainNode;
#endif // rouz edit (Claude)

struct CTrainInterpolationLine
{
	uint8 type;
	float time;	// when does this keyframe start
	// initial values at start of frame
	float position;
	float speed;
	float acceleration;
};
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CTrainInterpolationLine CTrainInterpolationLine;
#endif // rouz edit (Claude)

//+ rouz edit (Claude)
// The train's own members, after those of CVehicle
typedef struct CTrainData {
	// 0x288
	float m_fWagonPosition;
	int16 m_nWagonId;
	int16 m_isFarAway;	// don't update so often?
	int16 m_nCurTrackNode;
	int16 m_nWagonGroup;
	float m_fSpeed;
	bool m_bProcessDoor;
	bool m_bTrainStopping;
	bool m_bIsFirstWagon;
	bool m_bIsLastWagon;
	uint8 m_nTrackId;	// or m_bUsesSubwayTracks?
	uint32 m_nDoorTimer;
	int16 m_nDoorState;
	CTrainDoor Doors[2];
	RwFrame *m_aTrainNodes[NUM_TRAIN_NODES];
} CTrainData;

#ifndef __cplusplus
typedef struct CTrain CTrain;
#endif

// CTrain's implementation, in Train.c
#ifdef __cplusplus
class CTrain;
extern "C" {
#endif
CTrain *Train_New(int32 id, uint8 createdBy); // in EntityDispatch.cpp
void Train_Init(CVehicle *veh, int32 id);
void Train_SetModelIndex(CVehicle *veh, uint32 id);
void Train_ProcessControl(CVehicle *veh);
void Train_PreRender(CVehicle *veh);
void Train_Render(CVehicle *veh);
void Train_AddPassenger(CVehicle *veh, CPed *ped);
void Train_OpenTrainDoor(CVehicle *veh, float ratio);
void Train_TrainHitStuff(CVehicle *veh, CPtrList *list);
void Train_InitTrains(void);
void Train_Shutdown(void);
void Train_ReadAndInterpretTrackFile(const char *filename, CTrainNode **nodes, int16 *numNodes, int32 numStations, float *stationDists,
	float *totalLength, float *totalDuration, CTrainInterpolationLine *interpLines, bool rightRail);
void Train_UpdateTrains(void);
// unused
extern CVector Train_aStationCoors[3];
extern CVector Train_aStationCoors_S[4];
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
class CTrain : public CVehicle, public CTrainData
{
public:
	CTrain(int32 id, uint8 CreatedBy) : CVehicle(CreatedBy) { m_entClass = ENTCLASS_TRAIN; Train_Init(this, id); }

	// from CEntity
	void SetModelIndex_Impl(uint32 id) { Train_SetModelIndex(this, id); }
	void ProcessControl_Impl(void) { Train_ProcessControl(this); }
	void PreRender_Impl(void) { Train_PreRender(this); }
	void Render_Impl(void) { Train_Render(this); }

	void AddPassenger(CPed *ped) { Train_AddPassenger(this, ped); }
	void OpenTrainDoor(float ratio) { Train_OpenTrainDoor(this, ratio); }
	void TrainHitStuff(CPtrList &list) { Train_TrainHitStuff(this, &list); }

	static void InitTrains(void) { Train_InitTrains(); }
	static void Shutdown(void) { Train_Shutdown(); }
	static void ReadAndInterpretTrackFile(Const char *filename, CTrainNode **nodes, int16 *numNodes, int32 numStations, float *stationDists,
		float *totalLength, float *totalDuration, CTrainInterpolationLine *interpLines, bool rightRail)
		{ Train_ReadAndInterpretTrackFile(filename, nodes, numNodes, numStations, stationDists, totalLength, totalDuration, interpLines, rightRail); }
	static void UpdateTrains(void) { Train_UpdateTrains(); }
};
#endif
//- rouz edit (Claude)
