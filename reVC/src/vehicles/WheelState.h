//+ rouz edit (ChatGPT)
#pragma once

enum tWheelState
{
	WHEEL_STATE_NORMAL,	// standing still or rolling normally
	WHEEL_STATE_SPINNING,	// rotating but not moving
	WHEEL_STATE_SKIDDING,
	WHEEL_STATE_FIXED,	// not rotating
};
#ifndef __cplusplus // rouz edit (Claude)
typedef enum tWheelState tWheelState;
#endif // rouz edit (Claude)
//- rouz edit (ChatGPT)
