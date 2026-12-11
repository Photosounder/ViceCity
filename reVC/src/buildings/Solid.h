#pragma once

#include "Entity.h"

#ifdef __cplusplus // rouz edit (Claude)
class CSolid : public CEntity
{
public:
	CSolid(void) { m_entClass = ENTCLASS_SOLID; /* rouz edit (Claude) */
		m_type = ENTITY_TYPE_BUILDING;
		bUsesCollision = true;
	}
};
#endif // rouz edit (Claude)