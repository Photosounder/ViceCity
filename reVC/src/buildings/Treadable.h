#pragma once

#include "Building.h"

#ifdef __cplusplus // rouz edit (Claude)
class CTreadable : public CBuilding
{
public:
	CTreadable(void) { m_entClass = ENTCLASS_TREADABLE; /* rouz edit (Claude) */ }
	bool GetIsATreadable_Impl(void) { return true; }
};
#endif // rouz edit (Claude)
