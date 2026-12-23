//+ rouz edit (ChatGPT)
#pragma once
#include "AutoPilot.h"
typedef struct CCarPathLink CCarPathLink;
CCarPathLink * AutoPilot_BackendLink(uint32_t index);
float AutoPilot_BackendX(CCarPathLink *link);
float AutoPilot_BackendY(CCarPathLink *link);
float AutoPilot_BackendDirX(CCarPathLink *link);
float AutoPilot_BackendDirY(CCarPathLink *link);
//- rouz edit (ChatGPT)
