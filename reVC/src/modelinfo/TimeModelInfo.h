//+ rouz edit (ChatGPT)
#pragma once

#include "SimpleModelInfo.h"
#include "TimeModelData.h"

//+ rouz edit (Claude)
// A whole CTimeModelInfo as C sees it
typedef struct TimeModelInfoC {
	SimpleModelInfoC simple;
	TimeModelData m_timeData;
} TimeModelInfoC;
//- rouz edit (Claude)

//static_assert(sizeof(CTimeModelInfo) == 0x58, "CTimeModelInfo: error");
//- rouz edit (ChatGPT)
