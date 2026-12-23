#pragma once
#include "common.h"
#include "config.h"
#include "CarGenData.h"

enum {
	CARGEN_MAXACTUALLIMIT = 100
};

//+ rouz edit (Claude)
// The kinds of parked vehicle Vehicle_NewParked constructs, in EntityDispatch.c
enum {
	VEHICLE_PARKED_BOAT,
	VEHICLE_PARKED_BIKE,
	VEHICLE_PARKED_AUTOMOBILE,
};

typedef struct CEntity CEntity;
CEntity *Vehicle_NewParked(int32 mi, int32 kind);
void CarGenerator_SwitchOff(CCarGeneratorData *gen);
void CarGenerator_SwitchOn(CCarGeneratorData *gen);

typedef CCarGeneratorData CCarGenerator;
//- rouz edit (Claude)

//+ rouz edit (Claude)
// Formerly the static class CTheCarGenerators, now C globals and functions shared with C
extern uint8 TheCarGenerators_ProcessCounter;
extern uint32 TheCarGenerators_NumOfCarGenerators;
extern uint8 TheCarGenerators_GenerateEvenIfPlayerIsCloseCounter;
extern uint32 TheCarGenerators_CurrentActiveCount;
void TheCarGenerators_Process();
int32 TheCarGenerators_CreateCarGenerator(float x, float y, float z, float angle, int32 mi, int16 color1, int16 color2, uint8 force, uint8 alarm, uint8 lock, uint16 min_delay, uint16 max_delay);
void TheCarGenerators_Init();
void TheCarGenerators_SaveAllCarGenerators(uint8 *, uint32 *);
void TheCarGenerators_LoadAllCarGenerators(uint8 *, uint32);
extern CCarGenerator TheCarGenerators_CarGeneratorArray[NUM_CARGENS]; // rouz edit (Claude)
//- rouz edit (Claude)
