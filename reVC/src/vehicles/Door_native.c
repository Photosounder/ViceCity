//+ rouz edit (Claude)
// Vehicle speed and matrix operations for the doors, formerly Door.cpp
#include "common.h"
#include "Entity.h"
#include "Physical.h"
#include "Vehicle.h"
#include "Door.h"
#include "Door_backend.h"
#include "VectorMath.h"

DoorVector Door_BackendSpeed(CVehicle *vehicle, const DoorVector *offset)
{
	// Read the original physical-point velocity through the existing vehicle operation
	CVector point = { offset->x, offset->y, offset->z };
	CVector speed;
	DoorVector result;

	Physical_GetSpeedAt(Vehicle_AsEntity(vehicle), &point, &speed);
	result.x = speed.x;
	result.y = speed.y;
	result.z = speed.z;
	return result;
}
DoorVector Door_BackendToLocal(CVehicle *vehicle, const DoorVector *difference)
{
	// Retain the original vector-first matrix multiply (Multiply3x3 of a vector and a matrix) and its coordinate convention
	const CPlaceableData *placeable = Entity_GetPlaceable(Vehicle_AsEntity(vehicle));
	VectorMath3 in = { difference->x, difference->y, difference->z };
	VectorMath3 local = VectorMath_VectorTimesMatrix3x3(in, placeable->m_matrix.f);
	DoorVector result = { local.x, local.y, local.z };
	return result;
}
//- rouz edit (Claude)
