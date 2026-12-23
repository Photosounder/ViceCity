#pragma once

#include "Dummy.h"

//+ rouz edit (Claude)
// A whole CDummyPed as C sees it, checked in EntityLayoutChecks.cpp
typedef struct CDummyPedStruct {
	CDummyStruct base;
	int32 pedType;
	int32 unknown;
} CDummyPedStruct;
//- rouz edit (Claude)

// actually unused
