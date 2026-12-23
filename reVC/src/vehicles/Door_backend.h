//+ rouz edit (ChatGPT)
#pragma once
typedef struct CVehicle CVehicle;
#include "Door.h"
DoorVector Door_BackendSpeed(CVehicle *vehicle,const DoorVector *offset);
DoorVector Door_BackendToLocal(CVehicle *vehicle,const DoorVector *difference);
//- rouz edit (ChatGPT)
