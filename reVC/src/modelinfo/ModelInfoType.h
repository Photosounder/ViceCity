//+ rouz edit (ChatGPT)
#pragma once
enum ModelInfoType
{
	MITYPE_NA,
	MITYPE_SIMPLE,
	MITYPE_MLO,	// unused but still in enum
	MITYPE_TIME,
	MITYPE_WEAPON,
	MITYPE_CLUMP,
	MITYPE_VEHICLE,
	MITYPE_PED,
	MITYPE_XTRACOMPS,	// unused but still in enum
	MITYPE_HAND	// xbox and mobile
};
#ifndef __cplusplus // rouz edit (Claude)
typedef enum ModelInfoType ModelInfoType;
#endif // rouz edit (Claude)
//- rouz edit (ChatGPT)
