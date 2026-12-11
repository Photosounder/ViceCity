//+ rouz edit (Claude)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CHeliData CHeliData;
typedef struct CVehicleStruct CVehicleStruct;
#endif // rouz edit (Claude)
#include "EntityLayout.h"
#include "HeliData.h"

// Complete view of the helicopter for C code, the layout is checked against the C++ class in EntityLayoutChecks.cpp
typedef struct CHeliStruct {
	CVehicleStruct base;
	CHeliData heli;
} CHeliStruct;
//- rouz edit (Claude)
