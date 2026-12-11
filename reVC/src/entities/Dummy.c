//+ rouz edit (Claude)
// CDummy, formerly Dummy.cpp
#include "common.h"
#include "Pools.h"
#include "World.h"
#include "Dummy.h"
#include "DummyLogic.h"

void
DummyEntity_Add(CDummy *dummy)
{
	CEntity *e = (CEntity*)dummy;
	Dummy_Add(e, Entity_GetPlaceable(e), Entity_GetData(e), World_GetSector(0, 0), &((CDummyStruct*)dummy)->m_entryInfoList);
}

void
DummyEntity_Remove(CDummy *dummy)
{
	Dummy_Remove(&((CDummyStruct*)dummy)->m_entryInfoList);
}

bool
IsDummyPointerValid(CDummy* pDummy)
{
	int index;

	if (!pDummy)
		return false;
	index = CPool_GetJustIndex_NoFreeAssert(Pools_GetDummyPool(), pDummy);
#ifdef FIX_BUGS
	if (index < 0 || index >= CPool_GetSize(Pools_GetDummyPool()))
#else
	if (index < 0 || index > CPool_GetSize(Pools_GetDummyPool()))
#endif
		return false;
	return ((CDummyStruct*)pDummy)->m_entryInfoList.first != NULL;
}
//- rouz edit (Claude)
