//+ rouz edit (ChatGPT)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CVehicle CVehicle;
#endif // rouz edit (Claude)
#include "Door.h"
#ifdef __cplusplus
extern "C" {
#endif
DoorVector Door_BackendSpeed(CVehicle *vehicle,const DoorVector *offset);
DoorVector Door_BackendToLocal(CVehicle *vehicle,const DoorVector *difference);
#ifdef __cplusplus
}
#endif
//- rouz edit (ChatGPT)
