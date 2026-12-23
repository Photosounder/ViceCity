//+ rouz edit (ChatGPT)
#pragma once
#include <stdint.h>
typedef struct TimeModelData {
    int32_t timeOn;
    int32_t timeOff;
    int32_t otherTimeModelID;
} TimeModelData;
void TimeModelData_Init(TimeModelData *data);
//- rouz edit (ChatGPT)
