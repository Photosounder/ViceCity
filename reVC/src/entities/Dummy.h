//+ rouz edit (ChatGPT)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CDummy CDummy;
#endif // rouz edit (Claude)

#include "Lists.h"
#include "Entity.h"

//+ rouz edit (Claude)
#include "PhysicalLayout.h"
// A whole CDummy as C sees it
typedef struct CDummyStruct {
	CEntityStruct base;
	CEntryInfoList m_entryInfoList;
} CDummyStruct;

// The class's functions, in Dummy.c
#ifdef __cplusplus
class CDummy;
extern "C" {
#endif
void DummyEntity_Add(CDummy *dummy);
void DummyEntity_Remove(CDummy *dummy);
bool IsDummyPointerValid(CDummy* pDummy);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude)
class CDummy : public CEntity
{
public:
	CEntryInfoList m_entryInfoList;

	CDummy(void) { m_entClass = ENTCLASS_DUMMY; /* rouz edit (Claude) */
        // Initialize sector membership before assigning the dummy type
        EntryInfoList_Init(&m_entryInfoList);
        m_type = ENTITY_TYPE_DUMMY;
    }
    ~CDummy(void) { m_entClass = ENTCLASS_DUMMY; /* rouz edit (Claude) */
        // Release membership nodes before the entity base destructor
        EntryInfoList_Destroy(&m_entryInfoList);
    }
	void Add_Impl(void) { DummyEntity_Add(this); } // rouz edit (Claude)
	void Remove_Impl(void) { DummyEntity_Remove(this); } // rouz edit (Claude)
};
static_assert(sizeof(CDummy) == sizeof(CDummyStruct) && offsetof(CDummy, m_entryInfoList) == offsetof(CDummyStruct, m_entryInfoList), "CDummyStruct differs from CDummy"); // rouz edit (Claude)
#endif // rouz edit (Claude)
//- rouz edit (ChatGPT)
