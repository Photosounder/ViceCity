#pragma once

#include "ClumpModelInfo.h"

#ifdef __cplusplus // rouz edit (Claude)
class CMloModelInfo : public CClumpModelInfo
{
public:
	float drawDist;
	int firstInstance;
	int lastInstance;
public:
	CMloModelInfo(void) : CClumpModelInfo(MITYPE_MLO) {}
	void ConstructClump();
};
#endif // rouz edit (Claude)