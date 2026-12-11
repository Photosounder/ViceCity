//+ rouz edit (Claude)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CEntityData CEntityData;
typedef struct CPhysicalData CPhysicalData;
typedef struct CPlaceableData CPlaceableData;
#endif // rouz edit (Claude)
#include "PlaceableData.h"
#include "EntityData.h"
#include "PhysicalData.h"

// Complete views of the entity and physical objects for C code, the layout is checked against the C++ classes in EntityLayoutChecks.cpp
// Entities have no vtable, they start with their CPlaceable part
typedef struct CEntityStruct {
	CPlaceableData placeable;
	CEntityData entity;
} CEntityStruct;

typedef struct CPhysicalStruct {
	CEntityStruct base;
	CPhysicalData physical;
} CPhysicalStruct;
//- rouz edit (Claude)
