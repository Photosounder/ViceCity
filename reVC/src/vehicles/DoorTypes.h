//+ rouz edit (ChatGPT)
#pragma once

enum eDoorState
{
	DOORST_SWINGING,
	// actually wrong though,
	// OPEN is really MAX_ANGLE and CLOSED is MIN_ANGLE
	DOORST_OPEN,
	DOORST_CLOSED
};
#ifndef __cplusplus // rouz edit (Claude)
typedef enum eDoorState eDoorState;
#endif // rouz edit (Claude)

enum eDoorStatus
{
	DOOR_STATUS_OK,
	DOOR_STATUS_SMASHED,
	DOOR_STATUS_SWINGING,
	DOOR_STATUS_MISSING
};
#ifndef __cplusplus // rouz edit (Claude)
typedef enum eDoorStatus eDoorStatus;
#endif // rouz edit (Claude)

enum { VEHICLE_DOOR_COUNT = 6 };
//- rouz edit (ChatGPT)
