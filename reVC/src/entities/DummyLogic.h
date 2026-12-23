//+ rouz edit (Claude)
#pragma once
typedef struct CEntityData CEntityData;
typedef struct CEntryInfoList CEntryInfoList;
typedef struct CPlaceableData CPlaceableData;
typedef struct CSector CSector;
#include "EntityLogic.h"
#include "Lists.h"

// Register a dummy in the sectors its bounding rectangle covers and remember each list node in its entry info list
void Dummy_Add(void *item, const CPlaceableData *placeable, const CEntityData *self, CSector *sectors, CEntryInfoList *entryInfoList);
// Take a dummy out of all the sector lists it is in
void Dummy_Remove(CEntryInfoList *entryInfoList);
//- rouz edit (Claude)
