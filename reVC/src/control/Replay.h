#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CReference CReference;
#endif // rouz edit (Claude)
//+ rouz edit (ChatGPT)

#include "Pool.h"
#include "ReplayState.h" // rouz edit (ChatGPT)
//- rouz edit (ChatGPT)

#include "Pools.h"
#include "World.h"
#include "WeaponEffects.h"
#include "ParticleType.h"

#ifdef FIX_BUGS
#ifndef DONT_FIX_REPLAY_BUGS
#define FIX_REPLAY_BUGS
#endif
#endif

#ifdef __cplusplus // rouz edit (Claude)
class CVehicle;
#endif // rouz edit (Claude)
struct CReference;

struct CAddressInReplayBuffer
{
	uint32 m_nOffset;
	uint8 *m_pBase;
	uint8 m_bSlot;
};
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CAddressInReplayBuffer CAddressInReplayBuffer;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CStoredAnimationState CStoredAnimationState;
#endif // rouz edit (Claude)

struct CStoredAnimationState
{
	uint8 animId;
	uint8 time;
	uint8 speed;
	uint8 groupId;
	uint8 secAnimId;
	uint8 secTime;
	uint8 secSpeed;
	uint8 secGroupId;
	uint8 blendAmount;
	uint8 partAnimId;
	uint8 partAnimTime;
	uint8 partAnimSpeed;
	uint8 partBlendAmount;
	uint8 partGroupId;
};

enum {
	NUM_MAIN_ANIMS_IN_REPLAY = 3,
	NUM_PARTIAL_ANIMS_IN_REPLAY = 6
};
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CStoredDetailedAnimationState CStoredDetailedAnimationState;
#endif // rouz edit (Claude)

struct CStoredDetailedAnimationState
{
	uint8 aAnimId[NUM_MAIN_ANIMS_IN_REPLAY];
	uint8 aCurTime[NUM_MAIN_ANIMS_IN_REPLAY];
	uint8 aSpeed[NUM_MAIN_ANIMS_IN_REPLAY];
	uint8 aBlendAmount[NUM_MAIN_ANIMS_IN_REPLAY];
	int8 aBlendDelta[NUM_MAIN_ANIMS_IN_REPLAY];
	uint8 aFunctionCallbackID[NUM_MAIN_ANIMS_IN_REPLAY];
	uint16 aFlags[NUM_MAIN_ANIMS_IN_REPLAY];
	uint8 aGroupId[NUM_MAIN_ANIMS_IN_REPLAY];
	uint8 aAnimId2[NUM_PARTIAL_ANIMS_IN_REPLAY];
	uint8 aCurTime2[NUM_PARTIAL_ANIMS_IN_REPLAY];
	uint8 aSpeed2[NUM_PARTIAL_ANIMS_IN_REPLAY];
	uint8 aBlendAmount2[NUM_PARTIAL_ANIMS_IN_REPLAY];
	int8 aBlendDelta2[NUM_PARTIAL_ANIMS_IN_REPLAY];
	uint8 aFunctionCallbackID2[NUM_PARTIAL_ANIMS_IN_REPLAY];
	uint16 aFlags2[NUM_PARTIAL_ANIMS_IN_REPLAY];
	uint8 aGroupId2[NUM_PARTIAL_ANIMS_IN_REPLAY];
};

//+ rouz edit (Claude)
// C entry points into the replay system
#ifdef __cplusplus
extern "C" {
#endif
#ifdef GTA_REPLAY
void Replay_Init(void);
void Replay_DisableReplays(void);
void Replay_EnableReplays(void);
void Replay_Update(void);
void Replay_FinishPlayback(void);
void Replay_EmptyReplayBuffer(void);
void Replay_Display(void);
void Replay_TriggerPlayback(uint8 cam_mode, float cam_x, float cam_y, float cam_z, bool load_scene);
void Replay_StreamAllNecessaryCarsAndPeds(void);
void Replay_RecordParticle(int32 type, const CVector *pos, const CVector *dir, float size, const RwRGBA *color);
#else
static inline void Replay_Init(void) {}
static inline void Replay_DisableReplays(void) {}
static inline void Replay_EnableReplays(void) {}
static inline void Replay_Update(void) {}
static inline void Replay_FinishPlayback(void) {}
static inline void Replay_EmptyReplayBuffer(void) {}
static inline void Replay_Display(void) {}
static inline void Replay_TriggerPlayback(uint8 cam_mode, float cam_x, float cam_y, float cam_z, bool load_scene) {}
static inline void Replay_StreamAllNecessaryCarsAndPeds(void) {}
static inline void Replay_RecordParticle(int32 type, const CVector *pos, const CVector *dir, float size, const RwRGBA *color) {}
#endif
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
