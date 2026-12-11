//+ rouz edit (ChatGPT)
#pragma once
enum bridgeStates {
    STATE_BRIDGE_LOCKED,
    STATE_LIFT_PART_IS_UP,
    STATE_LIFT_PART_MOVING_DOWN,
    STATE_LIFT_PART_IS_DOWN,
    STATE_LIFT_PART_ABOUT_TO_MOVE_UP,
    STATE_LIFT_PART_MOVING_UP
};
#ifndef __cplusplus // rouz edit (Claude)
typedef enum bridgeStates bridgeStates;
#endif // rouz edit (Claude)
//- rouz edit (ChatGPT)
