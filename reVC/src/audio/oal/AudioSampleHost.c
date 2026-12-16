//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#ifdef _WIN32
#include <windows.h>
#endif
#include "common.h"
#if defined(AUDIO_OAL) || defined(AUDIO_MSS)
#include "AudioManager.h"
#include "AudioProvider.h"
#include "MusicManager.h"
#include "Timer.h"
#ifdef AUDIO_MSS
#include "Frontend.h"
#include "DMAudio.h"
#endif
#include "crossplatform.h"
#include "AudioSampleHost.h"
#include "AudioStreamHost.h"

#ifdef AUDIO_MSS
bool AudioSample_WaitForUserCD(void) // rouz edit (Claude)
{
    // Run the existing CD prompt and report the resulting quit decision
    return Frontend_WaitForUserCD(); // rouz edit (Claude)
}
void AudioSample_ApplyCDVolume(bool available) // rouz edit (Claude)
{
    // Restore menu volume preferences or silence audio before the next service pass
    DMAudio_SetMusicMasterVolume(available ? Frontend_GetPrefsMusicVolume() : 0); // rouz edit (Claude)
    DMAudio_SetEffectsMasterVolume(available ? Frontend_GetPrefsSfxVolume() : 0); // rouz edit (Claude)
    DMAudio_Service();
}
#endif

#ifndef _WIN32
#endif
#endif

//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)
