//+ rouz edit (ChatGPT)
#include <time.h>
#include <limits.h>

// This is the common include for platform/renderer specific skeletons(glfw.c, win.c etc.) and using cross platform things (like Windows directories wrapper, platform specific global arrays etc.) // rouz edit (Claude)
// Functions that's different on glfw and win but have same signature, should be located on platform.h.

#include "crossplatform_constants.h"
#include "PlatformTime.h" // rouz edit (ChatGPT)

#ifdef _WIN32

// As long as WITHWINDOWS isn't defined / <Windows.h> isn't included, we only need type definitions so let's include <IntSafe.h>.
// NOTE: It's perfectly fine to include <Windows.h> here, but it can increase build size and time in *some* conditions, and maybe substantially in future if we'll use crossplatform.h more.
#ifndef _INC_WINDOWS
	#ifndef __MWERKS__
		#include <IntSafe.h>
	#else
		#include <Windows.h>
	#endif
#endif
#if defined RW_D3D9 || defined RWLIBS
#include "win.h"
#endif
//+ rouz edit (Claude): C linkage, TexRead_native.c reads it
#ifdef __cplusplus
extern "C" {
#endif
extern DWORD _dwOperatingSystemVersion;
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
#define fcaseopen fopen
#define caserename rename
#else

enum {
	LANG_OTHER,
	LANG_GERMAN,
	LANG_FRENCH,
	LANG_ENGLISH,
	LANG_ITALIAN,
	LANG_SPANISH,
};

enum {
	SUBLANG_OTHER,
	SUBLANG_ENGLISH_AUS
};

//+ rouz edit (Claude): C linkage, TexRead_native.c reads it
#ifdef __cplusplus
extern "C" {
#endif
extern long _dwOperatingSystemVersion;
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
#include "CasePath.h" // rouz edit (ChatGPT)
#define fcaseopen _fcaseopen
#define caserename _caserename
#endif

#ifdef RW_GL3
//+ rouz edit (Claude)
// C code doesn't get GLFW through librw's rwgl3.h like C++ did
#ifndef LIBRW_SDL2
#ifndef GLFW_INCLUDE_NONE
#define GLFW_INCLUDE_NONE
#endif
#include <GLFW/glfw3.h>
#endif
//- rouz edit (Claude)
typedef struct
{
    GLFWwindow* window;
    RwBool		fullScreen;
    RwV2d		lastMousePos;
    double      mouseWheel; // glfw doesn't cache it
    bool        cursorIsInWindow;
    RwInt8        joy1id;
    RwInt8        joy2id;
}
psGlobalType;

#define PSGLOBAL(var) (((psGlobalType *)(RsGlobal.ps))->var)

void CapturePad(RwInt32 padID);
void joysChangeCB(int jid, int event);
#endif

#ifdef DETECT_JOYSTICK_MENU
//+ rouz edit (Claude): C linkage, MenuScreensCustom.c uses it
//- rouz edit (Claude)
extern char gSelectedJoystickName[128];
#endif

enum eGameState
{
    GS_START_UP = 0,
    GS_INIT_LOGO_MPEG,
    GS_LOGO_MPEG,
    GS_INIT_INTRO_MPEG,
    GS_INTRO_MPEG,
    GS_INIT_ONCE,
    GS_INIT_FRONTEND,
    GS_FRONTEND,
    GS_INIT_PLAYING_GAME,
    GS_PLAYING_GAME,
};
//+ rouz edit (Claude): C linkage, TexRead_native.c reads it
#ifdef __cplusplus
extern "C" {
#endif
extern RwUInt32 gGameState;
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

//+ rouz edit (Claude): C linkage, Pad.c calls it
#ifdef __cplusplus
extern "C" {
#endif
RwBool IsForegroundApp(void);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#ifndef MAX_PATH
    #if !defined _WIN32 || defined __MINGW32__
    #define MAX_PATH PATH_MAX
    #else
    #define MAX_PATH 260
    #endif
#endif

// Codes compatible with Windows and Linux
#ifndef _WIN32
#define DeleteFile unlink

#define GetLocalTime GetLocalTime_CP
#define OutputDebugString(s) re3_debug("[DBG-2]: %s\n",s)
#endif

// Compatible with Linux/POSIX and MinGW on Windows
#ifndef _WIN32
#include <dirent.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <langinfo.h>
#include <unistd.h>

#include "PlatformFind.h" // rouz edit (ChatGPT)
#define LOCALE_USER_DEFAULT 0
#define DATE_SHORTDATE 0

#endif

#ifdef __SWITCH__

// tweak glfw values for switch to match expected pc bindings
#ifdef GLFW_GAMEPAD_BUTTON_A
    #undef GLFW_GAMEPAD_BUTTON_A
#endif
#define GLFW_GAMEPAD_BUTTON_A 1

#ifdef GLFW_GAMEPAD_BUTTON_B
    #undef GLFW_GAMEPAD_BUTTON_B
#endif
#define GLFW_GAMEPAD_BUTTON_B 0

#ifdef GLFW_GAMEPAD_BUTTON_X
    #undef GLFW_GAMEPAD_BUTTON_X
#endif
#define GLFW_GAMEPAD_BUTTON_X 3

#ifdef GLFW_GAMEPAD_BUTTON_Y
    #undef GLFW_GAMEPAD_BUTTON_Y
#endif
#define GLFW_GAMEPAD_BUTTON_Y 2

#endif
//- rouz edit (ChatGPT)
