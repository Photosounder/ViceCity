#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CEntity CEntity;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CBuilding CBuilding;
#endif // rouz edit (Claude)

#include "Entity.h"

//+ rouz edit (Claude)
#ifdef __cplusplus
class CBuilding;
extern "C" {
#endif
void Building_ReplaceWithNewModel(CBuilding *building, int32 id);
bool IsBuildingPointerValid(CBuilding*);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude)
class CBuilding : public CEntity
{
public:
	//+ rouz edit (Claude)
	// No vtable: these dispatch on m_entClass in EntityDispatch.cpp
	bool GetIsATreadable(void);
	//- rouz edit (Claude)
	CBuilding(void) { m_entClass = ENTCLASS_BUILDING; /* rouz edit (Claude) */
		m_type = ENTITY_TYPE_BUILDING;
		bUsesCollision = true;
	}
	void ReplaceWithNewModel(int32 id) { Building_ReplaceWithNewModel(this, id); } // rouz edit (Claude)

	bool GetIsATreadable_Impl(void) { return false; }
};
#endif // rouz edit (Claude)


//+ rouz edit (Claude)
// C entry points: building and treadable pool slots as entity pointers
#ifdef __cplusplus
extern "C" {
#endif
CEntity *Building_SlotAsEntity(void *slot);
CEntity *Treadable_SlotAsEntity(void *slot);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
