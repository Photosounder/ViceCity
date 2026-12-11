//+ rouz edit (ChatGPT)
#pragma once

enum eEntityStatus
{
	STATUS_PLAYER,
	STATUS_PLAYER_PLAYBACKFROMBUFFER,
	STATUS_SIMPLE,
	STATUS_PHYSICS,
	STATUS_ABANDONED,
	STATUS_WRECKED,
	STATUS_TRAIN_MOVING,
	STATUS_TRAIN_NOT_MOVING,
	STATUS_HELI,
	STATUS_PLANE,
	STATUS_PLAYER_REMOTE,
	STATUS_PLAYER_DISABLED,
	STATUS_GHOST
};
#ifndef __cplusplus // rouz edit (Claude)
typedef enum eEntityStatus eEntityStatus;
#endif // rouz edit (Claude)
//- rouz edit (ChatGPT)
