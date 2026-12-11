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

#ifdef __cplusplus // rouz edit (Claude)
class CTimeModelInfo : public CSimpleModelInfo
{
public:
	TimeModelData m_timeData;
public:
	CTimeModelInfo(void) : CSimpleModelInfo(MITYPE_TIME) {
		// Initialize time-specific state once when the native object is constructed
		TimeModelData_Init(&m_timeData);
	}

};
static_assert(sizeof(CTimeModelInfo) == sizeof(TimeModelInfoC) && offsetof(TimeModelInfoC, m_timeData) == offsetof(CTimeModelInfo, m_timeData), "TimeModelInfoC differs from CTimeModelInfo"); // rouz edit (Claude)
#endif // rouz edit (Claude)
//static_assert(sizeof(CTimeModelInfo) == 0x58, "CTimeModelInfo: error");
//- rouz edit (ChatGPT)
