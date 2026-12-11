//+ rouz edit (Claude)
#pragma once

enum eCarLock {
	CARLOCK_NOT_USED,
	CARLOCK_UNLOCKED,
	CARLOCK_LOCKED,
	CARLOCK_LOCKOUT_PLAYER_ONLY,
	CARLOCK_LOCKED_PLAYER_INSIDE,
	CARLOCK_LOCKED_INITIALLY,
	CARLOCK_FORCE_SHUT_DOORS,
	CARLOCK_LOCKED_BUT_CAN_BE_DAMAGED
};
#ifndef __cplusplus // rouz edit (Claude)
typedef enum eCarLock eCarLock;
#endif // rouz edit (Claude)
//- rouz edit (Claude)
