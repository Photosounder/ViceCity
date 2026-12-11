#pragma once

#include "Dummy.h"

//+ rouz edit (Claude)
#ifdef __cplusplus
extern "C" {
#endif
void DummyObject_InitFromObject(CEntity *self, CEntity *obj);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude)
class CObject;

class CDummyObject : public CDummy
{
public:
	CDummyObject(void) { m_entClass = ENTCLASS_DUMMYOBJECT; /* rouz edit (Claude) */ }
	CDummyObject(CObject *obj) { m_entClass = ENTCLASS_DUMMYOBJECT; DummyObject_InitFromObject((CEntity*)this, (CEntity*)obj); } // rouz edit (Claude)
};
#endif // rouz edit (Claude)
