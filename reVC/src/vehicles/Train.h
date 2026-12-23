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
typedef enum eTrainNodes eTrainNodes;

struct CTrainNode
{
	CVector p;	// position
	float t;	// xy-distance from start on track
};
typedef struct CTrainNode CTrainNode;

struct CTrainInterpolationLine
{
	uint8 type;
	float time;	// when does this keyframe start
	// initial values at start of frame
	float position;
	float speed;
	float acceleration;
};
typedef struct CTrainInterpolationLine CTrainInterpolationLine;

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

typedef struct CTrain CTrain;

// CTrain's implementation, in Train.c
CTrain *Train_New(int32 id, uint8 createdBy); // in EntityDispatch.c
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

//- rouz edit (Claude)
