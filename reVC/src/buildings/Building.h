#pragma once
typedef struct CEntity CEntity;
typedef struct CBuilding CBuilding;

#include "Entity.h"

//+ rouz edit (Claude)
void Building_ReplaceWithNewModel(CBuilding *building, int32 id);
bool IsBuildingPointerValid(CBuilding*);
//- rouz edit (Claude)

//+ rouz edit (Claude)
// C entry points: building and treadable pool slots as entity pointers
CEntity *Building_SlotAsEntity(void *slot);
CEntity *Treadable_SlotAsEntity(void *slot);
//- rouz edit (Claude)
