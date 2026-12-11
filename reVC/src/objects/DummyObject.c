//+ rouz edit (Claude)
// CDummyObject, formerly DummyObject.cpp
#include "common.h"
#include "DummyObject.h"

// The body of CDummyObject(CObject *obj): take over the object's model and RW object
void
DummyObject_InitFromObject(CEntity *self, CEntity *obj)
{
	CEntityData *s = Entity_GetData(self);
	CEntityData *o = Entity_GetData(obj);

	Entity_SetModelIndexNoCreate(self, o->m_modelIndex);
	if(o->m_rwObject)
		Entity_AttachToRwObject(self, o->m_rwObject);
	Entity_DetachFromRwObject(obj);
	s->m_level = o->m_level;
	s->m_area = o->m_area;
}
//- rouz edit (Claude)
