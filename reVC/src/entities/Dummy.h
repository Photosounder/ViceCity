//+ rouz edit (ChatGPT)
#pragma once
typedef struct CDummy CDummy;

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
void DummyEntity_Add(CDummy *dummy);
void DummyEntity_Remove(CDummy *dummy);
bool IsDummyPointerValid(CDummy* pDummy);
//- rouz edit (Claude)

//- rouz edit (ChatGPT)
