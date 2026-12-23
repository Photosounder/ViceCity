//+ rouz edit (Claude)
// The global music manager and the game callbacks of the music C code
#include "common.h"
#include "MusicManager.h"
#include "AudioSoundGame.h"
#include "ControllerConfig.h"
#include "InputState.h"
#include "Camera.h"
#include "Font.h"
#include "FontStyles.h"
#include "Pad.h"
#include "Text.h"
#include "Script.h"
#include "ZoneCull.h"
#include "Weather.h"
#include "Game.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "Vehicle.h"

#if !defined FIX_BUGS && (defined RADIO_SCROLL_TO_PREV_STATION || defined RADIO_OFF_TEXT)
_Static_assert(0, "R*'s radio implementation is quite buggy, RADIO_SCROLL_TO_PREV_STATION and RADIO_OFF_TEXT won't work without FIX_BUGS");
#endif

#define MAT(e) ((CMatrix*)&Entity_GetPlaceable(e)->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)

cMusicManager MusicManager;

#if !defined(_MSC_VER) && (defined(__GNUC__) || defined(__clang__))
static void MusicManager_InitialiseGlobal(void) __attribute__((constructor));
#endif
static void MusicManager_InitialiseGlobal(void)
{
	// Initialise music state before main as the C++ constructor did
	MusicState_InitState(&MusicManager);
}
#if defined(_MSC_VER)
#pragma section(".CRT$XCU",read)
__declspec(allocate(".CRT$XCU")) void (__cdecl *const MusicManager_globalInitializer)(void)=MusicManager_InitialiseGlobal;
#if defined(_M_IX86)
#pragma comment(linker,"/include:_MusicManager_globalInitializer")
#else
#pragma comment(linker,"/include:MusicManager_globalInitializer")
#endif
#elif !defined(__GNUC__) && !defined(__clang__)
#error "Register MusicManager_InitialiseGlobal with the platform C runtime startup"
#endif
//- rouz edit (Claude)

//+ rouz edit (ChatGPT)
int32_t
MusicAmbienceHost_Area(void)
{
    // Read the current area at the original ambience selection point
    return Game_currArea;
}
uint8_t
MusicAmbienceHost_RiotIntensity(void)
{
    // Read the live riot intensity without caching across branches
    return TheScripts_RiotIntensity;
}
uint8_t
MusicAmbienceHost_AtBeach(void)
{
    // Read the existing beach flag through its boolean representation
    return CullZones_atBeachForAudio;
}
int16_t
MusicAmbienceHost_OldWeather(void)
{
    // Read the old weather type at the original condition
    return Weather_OldWeatherType;
}
int16_t
MusicAmbienceHost_NewWeather(void)
{
    // Read the new weather type only when the original condition needs it
    return Weather_NewWeatherType;
}
float
MusicAmbienceHost_DistanceToWater(void)
{
    // Read the live camera distance at each original threshold or calculation
    return Camera_GetDistanceToWater(); // rouz edit (Claude)
}
//- rouz edit (ChatGPT)

//+ rouz edit (ChatGPT)
uint8_t *
MusicRadioHost_Station(CVehicle *vehicle)
{
    // Expose the original byte station for live reads and narrowed compound assignments
    return &VEH(vehicle)->m_nRadioStation; // rouz edit (Claude)
}
uint8_t
MusicRadioHost_UsesSiren(CVehicle *vehicle)
{
    // Query the existing vehicle siren rule after the explicit model exceptions
    return Vehicle_UsesSiren(vehicle); // rouz edit (Claude)
}
uint8_t
MusicRadioHost_HasMetDebbie(void)
{
    // Read the existing script flag only for the Kaufman taxi model
    return TheScripts_bPlayerHasMetDebbieHarry;
}
//- rouz edit (ChatGPT)

//+ rouz edit (ChatGPT)
CEntity *
MusicStreamHost_Target(void)
{
    // Read the live camera target at each original target access
    return Camera_GetTargetEntity(); // rouz edit (Claude)
}
void
MusicStreamHost_TargetPosition(CEntity *target, AudioSoundPosition *position)
{
    // Copy the original target coordinates for C distance and panning calculations
    //+ rouz edit (Claude)
    position->x = MAT(target)->px;
    position->y = MAT(target)->py;
    position->z = MAT(target)->pz;
    //- rouz edit (Claude)
}
//- rouz edit (ChatGPT)

//+ rouz edit (ChatGPT)
#ifdef GTA_PC
uint8_t
MusicServiceHost_F9(void)
{
    // Query the original keyboard key after the MP3 and station gates
    return Input_GetIsKeyboardKeyJustDown(rsF9); // rouz edit (ChatGPT)
}
#endif
uint8_t
MusicServiceHost_ChangeStation(void)
{
    // Retain the original pad lookup before its station-change query
    return Pad_ChangeStationJustDown(Pad_GetPad(0)); // rouz edit (Claude)
}
#ifdef RADIO_SCROLL_TO_PREV_STATION
uint8_t
MusicServiceHost_ControlsDisabled(void)
{
    // Retain the original pad lookup before checking disabled controls
    return Pad_ArePlayerControlsDisabled(Pad_GetPad(0)); // rouz edit (Claude)
}
uint8_t
MusicServiceHost_WheelDown(void)
{
    // Retain the original repeated pad lookup before the downward wheel query
    return Input_GetMouseWheelDownJustDown(); // rouz edit (ChatGPT)
}
uint8_t
MusicServiceHost_WheelUp(void)
{
    // Retain the original repeated pad lookup before the upward wheel query
    return Input_GetMouseWheelUpJustDown(); // rouz edit (ChatGPT)
}
int32_t
MusicServiceHost_NextMouseKey(void)
{
    // Read the original radio-station mouse binding without normalizing its key code
    return ControllerConfig_GetControllerKeyAssociatedWithAction(VEHICLE_CHANGE_RADIO_STATION, MOUSE); // rouz edit (Claude)
}
uint8_t
MusicServiceHost_MouseAssigned(int32_t key)
{
    // Check the captured opposite wheel key at the original vehicle-action gate
    return ControllerConfig_IsAnyVehicleActionAssignedToMouseKey(key); // rouz edit (Claude)
}
#endif
//- rouz edit (ChatGPT)

//+ rouz edit (ChatGPT)
uint8_t
MusicDisplayHost_Widescreen(void)
{
    // Read the original display input at its existing access point
    return Camera_GetWideScreenOn(); // rouz edit (Claude)
}
uint16_t *
MusicDisplayHost_Text(const char *key)
{
    // Read the original display input at its existing access point
    return Text_Get(&TheText,key);
}
uint16_t *
MusicDisplayHost_ErrorText(void)
{
    // Read the original display input at its existing access point
    return WideErrorString;
}
float
MusicDisplayHost_ScaleX(float value)
{
    // Read the original display input at its existing access point
    return SCREEN_SCALE_X(value);
}
float
MusicDisplayHost_ScaleY(float value)
{
    // Read the original display input at its existing access point
    return SCREEN_SCALE_Y(value);
}
float
MusicDisplayHost_Width(void)
{
    // Read the original display input at its existing access point
    return SCREEN_WIDTH;
}
float
MusicDisplayHost_CentreSize(void)
{
    // Read the original display input at its existing access point
    return SCREEN_STRETCH_X(DEFAULT_SCREEN_WIDTH);
}
void
MusicDisplayFont_JustifyOff(void)
{
    // Submit the original font operation with the captured C display arguments
    Font_SetJustifyOff();
}
void
MusicDisplayFont_BackgroundOff(void)
{
    // Submit the original font operation with the captured C display arguments
    Font_SetBackgroundOff();
}
void
MusicDisplayFont_Scale(float x, float y)
{
    // Submit the original font operation with the captured C display arguments
    Font_SetScale(x, y);
}
void
MusicDisplayFont_PropOn(void)
{
    // Submit the original font operation with the captured C display arguments
    Font_SetPropOn();
}
void
MusicDisplayFont_Standard(void)
{
    // Submit the original font operation with the captured C display arguments
    Font_SetFontStyle(FONT_STANDARD);
}
void
MusicDisplayFont_CentreOn(void)
{
    // Submit the original font operation with the captured C display arguments
    Font_SetCentreOn();
}
void
MusicDisplayFont_CentreSize(float size)
{
    // Submit the original font operation with the captured C display arguments
    Font_SetCentreSize(size);
}
void
MusicDisplayFont_Color(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    // Submit the original font operation with the captured C display arguments
    Font_SetColor((CRGBA){ .r = r, .g = g, .b = b, .a = a }); // rouz edit (Claude)
}
void
MusicDisplayFont_Print(float x, float y, uint16_t *text)
{
    // Submit the original font operation with the captured C display arguments
    Font_PrintString(x, y, text);
}
void
MusicDisplayFont_Draw(void)
{
    // Submit the original font operation with the captured C display arguments
    Font_DrawFonts();
}
//- rouz edit (ChatGPT)
