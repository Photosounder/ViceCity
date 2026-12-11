//+ rouz edit (Claude)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CObjectState CObjectState;
typedef struct CPhysicalStruct CPhysicalStruct;
#endif // rouz edit (Claude)
#include "PhysicalLayout.h"
#include "ObjectState.h"

// Complete view of the object for C code, the layout is checked against the C++ class in EntityLayoutChecks.cpp
typedef struct CObjectStruct {
	CPhysicalStruct base;
	CObjectState object;
} CObjectStruct;
//- rouz edit (Claude)
