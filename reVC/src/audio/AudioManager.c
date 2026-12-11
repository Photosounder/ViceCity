//+ rouz edit (Claude)
// The global audio manager and the game callbacks of the audio C code
#include "common.h"
#include <stdlib.h>

#include "AudioManager.h"
#include "audio_enums.h"
#include "MusicManager.h"
#include "Timer.h"
#include "Camera.h"
#include "World.h"
#include "ColPoint.h"
#include "Entity.h"

cAudioManager AudioManager;

static void AudioManager_ShutdownGlobal(void)
{
	// Delegate the complete owner cleanup to its C implementation
	AudioOwner_Destroy(&AudioManager);
}
#if !defined(_MSC_VER) && (defined(__GNUC__) || defined(__clang__))
static void AudioManager_InitialiseGlobal(void) __attribute__((constructor));
#endif
static void AudioManager_InitialiseGlobal(void)
{
	// Initialise the state before main as the C++ constructor did, and register the matching exit cleanup
	AudioManager_InitState(&AudioManager);
	atexit(AudioManager_ShutdownGlobal);
}
#if defined(_MSC_VER)
#pragma section(".CRT$XCU",read)
__declspec(allocate(".CRT$XCU")) void (__cdecl *const AudioManager_globalInitializer)(void)=AudioManager_InitialiseGlobal;
#if defined(_M_IX86)
#pragma comment(linker,"/include:_AudioManager_globalInitializer")
#else
#pragma comment(linker,"/include:AudioManager_globalInitializer")
#endif
#elif !defined(__GNUC__) && !defined(__clang__)
#error "Register AudioManager_InitialiseGlobal with the platform C runtime startup"
#endif

static CVector
ToVector(const AudioSoundPosition *position)
{
	CVector v;
	v.x = position->x;
	v.y = position->y;
	v.z = position->z;
	return v;
}

#ifdef AUDIO_REFLECTIONS
uint8_t
AudioReflectionsHost_Line(const AudioSoundPosition *start, const AudioSoundPosition *end, AudioSoundPosition *hit)
{
	// Preserve the original line query flags and copy only a successful collision position
	CColPoint point;
	CEntity *entity;
	CVector a = ToVector(start), b = ToVector(end);
	if (!World_ProcessLineOfSightP(&a, &b, &point, &entity, true, false, false, true, false, true, true, false))
		return 0;
	hit->x = point.point.x;
	hit->y = point.point.y;
	hit->z = point.point.z;
	return 1;
}

uint8_t
AudioReflectionsHost_Vertical(const AudioSoundPosition *start, float endZ, float *hitZ)
{
	// Preserve the original vertical query flags and read only the successful height
	CColPoint point;
	CEntity *entity;
	CVector a = ToVector(start);
	if (!World_ProcessVerticalLineP(&a, endZ, &point, &entity, true, false, false, false, true, false, NULL))
		return 0;
	*hitZ = point.point.z;
	return 1;
}
#endif

void
AudioServiceHost_ResetMusicTimers(uint32_t time)
{
	// Read the music timer argument at the original deferred reset point
	MusicState_ResetTimers(&MusicManager, time);
}

float
AudioReleaseHost_TimeStep(void)
{
	// Read the original fixed time step at each fading expression
	return Timer_GetTimeStepFix();
}

void
AudioReleaseHost_Position(void *entity, AudioSoundPosition *position)
{
	// Copy the current base entity position into the C sound record
	const CPlaceableData *p = Entity_GetPlaceable((CEntity *)entity);
	position->x = p->m_matrix.px;
	position->y = p->m_matrix.py;
	position->z = p->m_matrix.pz;
}

uint8_t
AudioReleaseHost_LineClear(const AudioSoundPosition *position)
{
	// Retain the original camera ray and world collision category flags
	CVector cam, b = ToVector(position);
	Camera_GetPosition(&cam);
	return World_GetIsLineOfSightClearP(&cam, &b, true, false, false, false, false, false, false);
}

uint8_t
AudioActiveHost_CameraSwitched(void)
{
	// Read the camera switch flag at the original doppler calculation point
	return Camera_GetJustSwitchedStatus();
}
//- rouz edit (Claude)
