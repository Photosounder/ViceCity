//+ rouz edit (Claude)
#pragma once

enum eFormation
{
	FORMATION_UNDEFINED,
	FORMATION_REAR,
	FORMATION_REAR_LEFT,
	FORMATION_REAR_RIGHT,
	FORMATION_FRONT_LEFT,
	FORMATION_FRONT_RIGHT,
	FORMATION_LEFT,
	FORMATION_RIGHT,
	FORMATION_FRONT
};
#ifndef __cplusplus // rouz edit (Claude)
typedef enum eFormation eFormation;
#endif // rouz edit (Claude)

enum PedRouteType
{
	PEDROUTE_STOP_WHEN_DONE = 1,
	PEDROUTE_GO_BACKWARD_WHEN_DONE,
	PEDROUTE_GO_TO_START_WHEN_DONE
};
#ifndef __cplusplus // rouz edit (Claude)
typedef enum PedRouteType PedRouteType;
#endif // rouz edit (Claude)

//- rouz edit (Claude)
