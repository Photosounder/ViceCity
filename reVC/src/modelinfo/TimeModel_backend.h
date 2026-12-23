//+ rouz edit (ChatGPT)
#pragma once
#include "TimeModelData.h"
void *TimeModel_LinkOther(void *model,unsigned int maxNameLength);
TimeModelData *TimeModel_BackendData(void *model);
void *TimeModel_FindOther(const char *modelName,int *index,unsigned int maxNameLength);
//- rouz edit (ChatGPT)
