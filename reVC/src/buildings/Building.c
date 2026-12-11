//+ rouz edit (Claude)
// CBuilding, formerly Building.cpp
#include "common.h"
#include "Building.h"
#include "StreamingData.h"
#include "Game.h"
#include "Pools.h"

void
Building_ReplaceWithNewModel(CBuilding *building, int32 id)
{
	CEntityData *e = Entity_GetData((CEntity*)building);

	Entity_DeleteRwObject((CEntity*)building);

	if(ModelInfo_GetData(ModelRegistry_Get(e->m_modelIndex))->m_refCount == 0)
		Streaming_RemoveModel(e->m_modelIndex);
	e->m_modelIndex = id;

	if(e->bIsBIGBuilding)
		if(e->m_level == LEVEL_GENERIC || e->m_level == Game_currLevel)
			Streaming_RequestModel(id, STREAMFLAGS_DONT_REMOVE);
}

bool
IsBuildingPointerValid(CBuilding* pBuilding)
{
	int index;

	if (!pBuilding)
		return false;
	if (Entity_GetData((CEntity*)pBuilding)->m_entClass == ENTCLASS_TREADABLE) {
		index = CPool_GetJustIndex_NoFreeAssert(Pools_GetTreadablePool(), pBuilding);
#ifdef FIX_BUGS
		return index >= 0 && index < CPool_GetSize(Pools_GetTreadablePool());
#else
		return index >= 0 && index <= CPool_GetSize(Pools_GetTreadablePool());
#endif
	} else {
		index = CPool_GetJustIndex_NoFreeAssert(Pools_GetBuildingPool(), pBuilding);
#ifdef FIX_BUGS
		return index >= 0 && index < CPool_GetSize(Pools_GetBuildingPool());
#else
		return index >= 0 && index <= CPool_GetSize(Pools_GetBuildingPool());
#endif
	}
}

// Buildings and treadables start with their entity, there is no vtable
CEntity *
Building_SlotAsEntity(void *slot)
{
	return (CEntity *)slot;
}

CEntity *
Treadable_SlotAsEntity(void *slot)
{
	return (CEntity *)slot;
}
//- rouz edit (Claude)
