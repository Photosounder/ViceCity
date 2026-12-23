//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#include <signal.h>
#define WITHWINDOWS
#include "common.h"
#include "ModelRegistry.h" // rouz edit (ChatGPT)
#if defined DETECT_JOYSTICK_MENU && defined XINPUT
#include <xinput.h>
#if !defined(PSAPI_VERSION) || (PSAPI_VERSION > 1)
#pragma comment( lib, "Xinput9_1_0.lib" )
#else
#pragma comment( lib, "Xinput.lib" )
#endif
#endif
#include "Renderer.h"
#include "Occlusion.h"
#include "Credits.h"
#include "Camera.h"
#include "Weather.h"
#include "Timecycle.h"
#include "Clock.h"
#include "World.h"
#include "Vehicle.h"
#include "ModelIndices.h"
#include "Streaming.h"
#include "Boat.h"
#include "Heli.h"
#include "Automobile.h"
#include "Bike.h"
#include "Console.h"
#include "Debug.h"
#include "Hud.h"
#include "SceneEdit.h"
#include "Pad.h"
#include "PlayerPed.h"
#include "Radar.h"
#include "debugmenu.h"
#include "Frontend.h"
#include "WaterLevel.h"
#include "main.h"
#include "Script.h"
#include "MBlur.h"
#include "postfx.h"
#include "Pools.h" // rouz edit (ChatGPT)
#include "custompipes.h"
#include "MemoryHeap.h"
#include "FileMgr.h"
#include "Camera.h"
#include "MBlur.h"
#include "ControllerConfig.h"
#include "CarCtrl.h"
#include "Population.h"
#include "IniFile.h"
#include "Zones.h"
#include "Particle.h" // rouz edit (Claude)
//+ rouz edit (Claude)
#include "EntityLayout.h"
#include "EntityLogic.h"
#include "PhysicalLayout.h"
#include "AutomobileLayout.h"
#include "PlayerInfo.h"
#include "PathFind.h"
#include "DamageManager.h"
#include "Sprite2d.h"
#include "AudioSamples.h"

// Entity data access, as in Pad.c
#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define AUTO(e) (&((CAutomobileStruct*)ENTCHK(e, ENTCHK_AUTO))->automobile) // rouz edit (Claude)
static void SetPos(void *e, CVector v) { CMatrix *m = MAT(e); m->px = v.x; m->py = v.y; m->pz = v.z; }
//- rouz edit (Claude)

#include "crossplatform.h"

#ifndef _WIN32
#include "assert.h"
#include <stdarg.h>
#endif


//+ rouz edit (Claude)
// FrontEndMenuManager is defined in Frontend.c, its former C++ constructor runs here before main and its destructor at exit
static void MenuManager_ShutdownGlobal(void)
{
	MenuManager_UnloadTextures();
	Sprite2d_DeinitArray(FrontEndMenuManager.m_aFrontEndSprites, NUM_MENU_SPRITES);
}
#if !defined(_MSC_VER) && (defined(__GNUC__) || defined(__clang__))
static void MenuManager_InitialiseGlobal(void) __attribute__((constructor));
#endif
static void MenuManager_InitialiseGlobal(void)
{
	MenuManager_Construct();
	atexit(MenuManager_ShutdownGlobal);
}
#if defined(_MSC_VER)
#pragma section(".CRT$XCU",read)
__declspec(allocate(".CRT$XCU")) void (__cdecl *const MenuManager_globalInitializer)(void)=MenuManager_InitialiseGlobal;
#if defined(_M_IX86)
#pragma comment(linker,"/include:_MenuManager_globalInitializer")
#else
#pragma comment(linker,"/include:MenuManager_globalInitializer")
#endif
#elif !defined(__GNUC__) && !defined(__clang__)
#error "Register MenuManager_InitialiseGlobal with the platform C runtime startup"
#endif
//- rouz edit (Claude)

#ifdef RWLIBS
int vsprintf(char* const _Buffer, char const* const _Format, va_list  _ArgList); // rouz edit (Claude)
#endif


#ifdef USE_PS2_RAND
unsigned long long myrand_seed = 1;
#else
unsigned long int myrand_seed = 1;
#endif

int
myrand(void)
{
#ifdef USE_PS2_RAND
	// Use our own implementation of rand, stolen from PS2
	myrand_seed = 0x5851F42D4C957F2D * myrand_seed + 1;
	return ((myrand_seed >> 32) & 0x7FFFFFFF);
#else
	// or original codewarrior rand
	myrand_seed = myrand_seed * 1103515245 + 12345;
	return((myrand_seed >> 16) & 0x7FFF);
#endif
}

void
mysrand(unsigned int seed)
{
	myrand_seed = seed;
}

#ifdef CUSTOM_FRONTEND_OPTIONS
#include "frontendoption.h"



#ifdef MORE_LANGUAGES
static void LangPolSelect(int8 action) // rouz edit (Claude)
{
	if (action == FEOPTION_ACTION_SELECT) {
		FrontEndMenuManager.m_PrefsLanguage = TEXT_LANGUAGE_POLISH; // rouz edit (Claude)
		FrontEndMenuManager.m_bFrontEnd_ReloadObrTxtGxt = true;
		MenuManager_InitialiseChangedLanguageSettings(); // rouz edit (Claude)
		MenuManager_SaveSettings(); // rouz edit (Claude)
	}
}

static void LangRusSelect(int8 action) // rouz edit (Claude)
{
	if (action == FEOPTION_ACTION_SELECT) {
		FrontEndMenuManager.m_PrefsLanguage = TEXT_LANGUAGE_RUSSIAN; // rouz edit (Claude)
		FrontEndMenuManager.m_bFrontEnd_ReloadObrTxtGxt = true;
		MenuManager_InitialiseChangedLanguageSettings(); // rouz edit (Claude)
		MenuManager_SaveSettings(); // rouz edit (Claude)
	}
}

static void LangJapSelect(int8 action) // rouz edit (Claude)
{
	if (action == FEOPTION_ACTION_SELECT) {
		FrontEndMenuManager.m_PrefsLanguage = TEXT_LANGUAGE_JAPANESE; // rouz edit (Claude)
		FrontEndMenuManager.m_bFrontEnd_ReloadObrTxtGxt = true;
		MenuManager_InitialiseChangedLanguageSettings(); // rouz edit (Claude)
		MenuManager_SaveSettings(); // rouz edit (Claude)
	}
}
#endif

void
CustomFrontendOptionsPopulate(void)
{
	// Most of custom options are done statically in MenuScreensCustom.cpp, we add them here only if they're dependent to extra files

	int fd;
	// These work only if we have neo folder, so they're dynamically added
#ifdef EXTENDED_PIPELINES
	const char *vehPipelineNames[] = { "FED_MFX", "FED_NEO" };
	const char *off_on[] = { "FEM_OFF", "FEM_ON" };
	fd = FileMgr_OpenFile("neo/neo.txd","r");
	if (fd) {
#ifdef GRAPHICS_MENU_OPTIONS
		FrontendOptionSetCursor(MENUPAGE_GRAPHICS_SETTINGS, -3, false);
		FrontendOptionAddSelect("FED_VPL", 0, 0, MENUALIGN_LEFT, vehPipelineNames, ARRAY_SIZE(vehPipelineNames), (int8*)&CustomPipes_VehiclePipeSwitch, false, nil, "Graphics", "VehiclePipeline", false); // rouz edit (Claude)
		FrontendOptionAddSelect("FED_PRM", 0, 0, MENUALIGN_LEFT, off_on, 2, (int8*)&CustomPipes_RimlightEnable, false, nil, "Graphics", "NeoRimLight", false); // rouz edit (Claude)
		FrontendOptionAddSelect("FED_WLM", 0, 0, MENUALIGN_LEFT, off_on, 2, (int8*)&CustomPipes_LightmapEnable, false, nil, "Graphics", "NeoLightMaps", false); // rouz edit (Claude)
		FrontendOptionAddSelect("FED_RGL", 0, 0, MENUALIGN_LEFT, off_on, 2, (int8*)&CustomPipes_GlossEnable, false, nil, "Graphics", "NeoRoadGloss", false); // rouz edit (Claude)
#else
		FrontendOptionSetCursor(MENUPAGE_DISPLAY_SETTINGS, -3, false);
		FrontendOptionAddSelect("FED_VPL", 0, 0, MENUALIGN_LEFT, vehPipelineNames, ARRAY_SIZE(vehPipelineNames), (int8*)&CustomPipes_VehiclePipeSwitch, false, nil, "Graphics", "VehiclePipeline", false); // rouz edit (Claude)
		FrontendOptionAddSelect("FED_PRM", 0, 0, MENUALIGN_LEFT, off_on, 2, (int8*)&CustomPipes_RimlightEnable, false, nil, "Graphics", "NeoRimLight", false); // rouz edit (Claude)
		FrontendOptionAddSelect("FED_WLM", 0, 0, MENUALIGN_LEFT, off_on, 2, (int8*)&CustomPipes_LightmapEnable, false, nil, "Graphics", "NeoLightMaps", false); // rouz edit (Claude)
		FrontendOptionAddSelect("FED_RGL", 0, 0, MENUALIGN_LEFT, off_on, 2, (int8*)&CustomPipes_GlossEnable, false, nil, "Graphics", "NeoRoadGloss", false); // rouz edit (Claude)
#endif
		FileMgr_CloseFile(fd);
	}
#endif
	// Add outsourced language translations, if files are found
#ifdef MORE_LANGUAGES
	int fd2;
	FrontendOptionSetCursor(MENUPAGE_LANGUAGE_SETTINGS, 5, false);
#if 0
	if (fd = FileMgr_OpenFileDefault("text/polish.gxt")) {
		if (fd2 = FileMgr_OpenFileDefault("models/fonts_p.txd")) {
			FrontendOptionAddDynamic("FEL_POL", 0, 0, MENUALIGN_CENTER, nil, nil, LangPolSelect, nil, nil);
			FileMgr_CloseFile(fd2);
		}
		FileMgr_CloseFile(fd);
	}
#endif

	if (fd = FileMgr_OpenFileDefault("text/russian.gxt")) {
		if (fd2 = FileMgr_OpenFileDefault("models/fonts_r.txd")) {
			FrontendOptionAddDynamic("FEL_RUS", 0, 0, MENUALIGN_CENTER, nil, nil, LangRusSelect, nil, nil);
			FileMgr_CloseFile(fd2);
		}
		FileMgr_CloseFile(fd);
	}

#if 0
	if (fd = FileMgr_OpenFileDefault("text/japanese.gxt")) {
		if (fd2 = FileMgr_OpenFileDefault("models/fonts_j.txd")) {
			FrontendOptionAddDynamic("FEL_JAP", 0, 0, MENUALIGN_CENTER, nil, nil, LangJapSelect, nil, nil);
			FileMgr_CloseFile(fd2);
		}
		FileMgr_CloseFile(fd);
	}
#endif
#endif

}
#endif

#ifdef LOAD_INI_SETTINGS
#include "ini.h"

//+ rouz edit (Claude)
// TheCamera is defined in Camera.c, its former C++ constructor's Init runs here before main
#if !defined(_MSC_VER) && (defined(__GNUC__) || defined(__clang__))
static void Camera_InitialiseGlobal(void) __attribute__((constructor));
#endif
static void Camera_InitialiseGlobal(void)
{
	Camera_Init();
}
#if defined(_MSC_VER)
#pragma section(".CRT$XCU",read)
__declspec(allocate(".CRT$XCU")) void (__cdecl *const Camera_globalInitializer)(void)=Camera_InitialiseGlobal;
#if defined(_M_IX86)
#pragma comment(linker,"/include:_Camera_globalInitializer")
#else
#pragma comment(linker,"/include:Camera_globalInitializer")
#endif
#elif !defined(__GNUC__) && !defined(__clang__)
#error "Register Camera_InitialiseGlobal with the platform C runtime startup"
#endif

// The INI file and its contents, formerly the mINI file and structure objects
#define INI_FILENAME "reVC.ini"
static IniStructure cfg;
//- rouz edit (Claude)

static bool ReadIniU32(const char *cat, const char *key, uint32 *out) // rouz edit (Claude)
{
	const char *value = Ini_Get(&cfg, cat, key); // rouz edit (Claude)
	if (value) { // rouz edit (Claude)
		char *endPtr;
		*out = strtoul(value, &endPtr, 0); // rouz edit (Claude)
		return true;
	}
	return false;
}

static bool ReadIniU8(const char *cat, const char *key, uint8 *out) // rouz edit (Claude)
{
	const char *value = Ini_Get(&cfg, cat, key); // rouz edit (Claude)
	if (value) { // rouz edit (Claude)
		char *endPtr;
		*out = strtoul(value, &endPtr, 0); // rouz edit (Claude)
		return true;
	}
	return false;
}

static bool ReadIniBool(const char *cat, const char *key, bool *out) // rouz edit (Claude)
{
	const char *value = Ini_Get(&cfg, cat, key); // rouz edit (Claude)
	if (value) { // rouz edit (Claude)
		char *endPtr;
		*out = strtoul(value, &endPtr, 0); // rouz edit (Claude)
		return true;
	}
	return false;
}

static bool ReadIniI32(const char *cat, const char *key, int32 *out) // rouz edit (Claude)
{
	const char *value = Ini_Get(&cfg, cat, key); // rouz edit (Claude)
	if (value) { // rouz edit (Claude)
		char *endPtr;
		*out = strtol(value, &endPtr, 0); // rouz edit (Claude)
		return true;
	}
	return false;
}

static bool ReadIniI8(const char *cat, const char *key, int8 *out) // rouz edit (Claude)
{
	const char *value = Ini_Get(&cfg, cat, key); // rouz edit (Claude)
	if (value) { // rouz edit (Claude)
		char *endPtr;
		*out = strtol(value, &endPtr, 0); // rouz edit (Claude)
		return true;
	}
	return false;
}

static bool ReadIniFloat(const char *cat, const char *key, float *out) // rouz edit (Claude)
{
	const char *value = Ini_Get(&cfg, cat, key); // rouz edit (Claude)
	if (value) { // rouz edit (Claude)
		char *endPtr;
		*out = strtof(value, &endPtr); // rouz edit (Claude)
		return true;
	}
	return false;
}

static bool ReadIniStr(const char *cat, const char *key, char *out, int size) // rouz edit (Claude)
{
	const char *value = Ini_Get(&cfg, cat, key); // rouz edit (Claude)
	if (value) { // rouz edit (Claude)
		strncpy(out, value, size - 1); // rouz edit (Claude)
		out[size - 1] = '\0';
		return true;
	}
	return false;
}

static void StoreIniU32(const char *cat, const char *key, uint32 val) // rouz edit (Claude)
{
	char temp[11];
	sprintf(temp, "%u", val);
	Ini_Set(&cfg, cat, key, temp); // rouz edit (Claude)
}

static void StoreIniU8(const char *cat, const char *key, uint8 val) // rouz edit (Claude)
{
	char temp[11];
	sprintf(temp, "%u", val);
	Ini_Set(&cfg, cat, key, temp); // rouz edit (Claude)
}

static void StoreIniI32(const char *cat, const char *key, int32 val) // rouz edit (Claude)
{
	char temp[11];
	sprintf(temp, "%d", val);
	Ini_Set(&cfg, cat, key, temp); // rouz edit (Claude)
}

static void StoreIniI8(const char *cat, const char *key, int8 val) // rouz edit (Claude)
{
	char temp[11];
	sprintf(temp, "%d", val);
	Ini_Set(&cfg, cat, key, temp); // rouz edit (Claude)
}

static void StoreIniFloat(const char *cat, const char *key, float val) // rouz edit (Claude)
{
	char temp[50];
	sprintf(temp, "%f", val);
	Ini_Set(&cfg, cat, key, temp); // rouz edit (Claude)
}

static void StoreIniStr(const char *cat, const char *key, char *val, int size) // rouz edit (Claude)
{
	Ini_Set(&cfg, cat, key, val); // rouz edit (Claude)
}

//+ rouz edit (Claude)
// The overloads picked by the type of the variable, as the C++ overload resolution did, a bool or a promoted integer is stored as int32
#define ReadIniIfExists(cat, key, out) _Generic((out), \
	uint32*: ReadIniU32, uint8*: ReadIniU8, bool*: ReadIniBool, int32*: ReadIniI32, int8*: ReadIniI8, float*: ReadIniFloat)(cat, key, out)
#define StoreIni(cat, key, val) _Generic((val), \
	uint32: StoreIniU32, uint8: StoreIniU8, int8: StoreIniI8, float: StoreIniFloat, default: StoreIniI32)(cat, key, val)
//- rouz edit (Claude)

const char *iniControllerActions[] = { "PED_FIREWEAPON", "PED_CYCLE_WEAPON_RIGHT", "PED_CYCLE_WEAPON_LEFT", "GO_FORWARD", "GO_BACK", "GO_LEFT", "GO_RIGHT", "PED_SNIPER_ZOOM_IN",
	"PED_SNIPER_ZOOM_OUT", "VEHICLE_ENTER_EXIT", "CAMERA_CHANGE_VIEW_ALL_SITUATIONS", "PED_JUMPING", "PED_SPRINT", "PED_LOOKBEHIND", "PED_DUCK", "PED_ANSWER_PHONE", 
#ifdef BIND_VEHICLE_FIREWEAPON
	"VEHICLE_FIREWEAPON",
#endif
	"VEHICLE_ACCELERATE", "VEHICLE_BRAKE", "VEHICLE_CHANGE_RADIO_STATION", "VEHICLE_HORN", "TOGGLE_SUBMISSIONS", "VEHICLE_HANDBRAKE", "PED_1RST_PERSON_LOOK_LEFT",
	"PED_1RST_PERSON_LOOK_RIGHT", "VEHICLE_LOOKLEFT", "VEHICLE_LOOKRIGHT", "VEHICLE_LOOKBEHIND", "VEHICLE_TURRETLEFT", "VEHICLE_TURRETRIGHT", "VEHICLE_TURRETUP", "VEHICLE_TURRETDOWN",
	"PED_CYCLE_TARGET_LEFT", "PED_CYCLE_TARGET_RIGHT", "PED_CENTER_CAMERA_BEHIND_PLAYER", "PED_LOCK_TARGET", "NETWORK_TALK", "PED_1RST_PERSON_LOOK_UP", "PED_1RST_PERSON_LOOK_DOWN",
	"_CONTROLLERACTION_36", "TOGGLE_DPAD", "SWITCH_DEBUG_CAM_ON", "TAKE_SCREEN_SHOT", "SHOW_MOUSE_POINTER_TOGGLE", "UNKNOWN_ACTION" };

const char *iniControllerTypes[] = { "kbd:", "2ndKbd:", "mouse:", "joy:" };

const char *iniMouseButtons[] = {"LEFT","MIDDLE","RIGHT","WHLUP","WHLDOWN","X1","X2"};

const char *iniKeyboardButtons[] = {"ESC","F1","F2","F3","F4","F5","F6","F7","F8","F9","F10","F11","F12",
	"INS","DEL","HOME","END","PGUP","PGDN","UP","DOWN","LEFT","RIGHT","DIVIDE","TIMES","PLUS","MINUS","PADDEL",
	"PADEND","PADDOWN","PADPGDN","PADLEFT","PAD5","NUMLOCK","PADRIGHT","PADHOME","PADUP","PADPGUP","PADINS",
	"PADENTER", "SCROLL","PAUSE","BACKSP","TAB","CAPSLK","ENTER","LSHIFT","RSHIFT","SHIFT","LCTRL","RCTRL","LALT",
	"RALT", "LWIN", "RWIN", "APPS", "NULL"};

void LoadINIControllerSettings(void) // rouz edit (Claude)
{
#ifdef DETECT_JOYSTICK_MENU
#ifdef XINPUT
	int storedJoy1 = -1;
	if (ReadIniIfExists("Controller", "JoystickName", &storedJoy1)) {
		Pad_XInputJoy1 = -1;
		Pad_XInputJoy2 = -1;
		XINPUT_STATE xstate;
		memset(&xstate, 0, sizeof(XINPUT_STATE));

		// Firstly confirm & set joy 1
		if (XInputGetState(storedJoy1, &xstate) == ERROR_SUCCESS) {
			Pad_XInputJoy1 = storedJoy1;
		}

		for (int i = 0; i <= 3; i++) {
			if (XInputGetState(i, &xstate) == ERROR_SUCCESS) {
				if (Pad_XInputJoy1 == -1)
					Pad_XInputJoy1 = i;
				else if (Pad_XInputJoy2 == -1 && i != Pad_XInputJoy1)
					Pad_XInputJoy2 = i;
			}
		}

		// There is no plug event on XInput, so let's leave XInputJoy1/2 as 0/1 respectively, and hotplug will be possible.
		if (Pad_XInputJoy1 == -1) {
			Pad_XInputJoy1 = 0;
			Pad_XInputJoy2 = 1;
		} else if (Pad_XInputJoy2 == -1) {
			Pad_XInputJoy2 = (Pad_XInputJoy1 + 1) % 4;
		}
	}
#else
	ReadIniStr("Controller", "JoystickName", gSelectedJoystickName, 128); // rouz edit (Claude)
#endif
#endif
	// force to default GTA behaviour (never overwrite bindings on joy change/initialization) if user init'ed/set bindings before we introduced that
	if (!ReadIniIfExists("Controller", "PadButtonsInited", &ControllerConfig_ms_padButtonsInited)) {
		ControllerConfig_ms_padButtonsInited = Ini_SectionSize(&cfg, "Bindings") != 0 /* rouz edit (Claude) */ ? 16 : 0;
	}

	for (int32 i = 0; i < MAX_CONTROLLERACTIONS; i++) {
		char value[128];
		if (ReadIniStr("Bindings", iniControllerActions[i], value, 128) /* rouz edit (Claude) */) {
			for (int32 j = 0; j < MAX_CONTROLLERTYPES; j++){
				Input_ClearSettingsAssociatedWithAction(ControlsManager.m_aSettings, (e_ControllerAction)i, (eControllerType)j); // rouz edit (ChatGPT)
			}

			for (char *binding = strtok(value,", "); binding != nil; binding = strtok(nil, ", ")) {
				int contType = -1;
				for (int32 k = 0; k < ARRAY_SIZE(iniControllerTypes); k++) {
					int len = strlen(iniControllerTypes[k]);
					if (strncmp(binding, iniControllerTypes[k], len) == 0) {
						contType = k;
						binding += len;
						break;
					}
				}
				if (contType == -1)
					continue;

				int contKey;
				if (contType == JOYSTICK) {
					char *temp;
					contKey = strtol(binding, &temp, 0);

				} else if (contType == KEYBOARD || contType == OPTIONAL_EXTRA) {
					if (strlen(binding) == 1) {
						contKey = binding[0];
					} else if(strcmp(binding, "SPC") == 0) {
						contKey = ' ';
					} else {
						for (int32 k = 0; k < ARRAY_SIZE(iniKeyboardButtons); k++) {
							if(strcmp(binding, iniKeyboardButtons[k]) == 0) {
								contKey = 1000 + k;
								break;
							}
						}
					}
				} else if (contType == MOUSE) {
					for (int32 k = 0; k < ARRAY_SIZE(iniMouseButtons); k++) {
						if(strcmp(binding, iniMouseButtons[k]) == 0) {
							contKey = 1 + k;
							break;
						}
					}
				}

				Input_SetControllerKeyAssociatedWithAction(ControlsManager.m_aSettings, (e_ControllerAction)i, contKey, (eControllerType)contType); // rouz edit (ChatGPT)
			}
		}
	}
}

void SaveINIControllerSettings(void) // rouz edit (Claude)
{
	for (int32 i = 0; i < MAX_CONTROLLERACTIONS; i++) {
		char value[128] = { '\0' };

		// upper limit should've been GetNumOfSettingsForAction(i), but sadly even R* doesn't use it's own system correctly, and there are gaps between orders.
		for (int32 j = SETORDER_1; j < MAX_SETORDERS; j++){

			// We respect the m_ContSetOrder, and join/implode/order the bindings according to that; using comma as seperator.
			for (int32 k = 0; k < MAX_CONTROLLERTYPES; k++){
				if (ControlsManager.m_aSettings[i][k].m_ContSetOrder == j) {
					char next[32];
					if (k == JOYSTICK) {
						snprintf(next, 32, "%s%d,", iniControllerTypes[k], ControlsManager.m_aSettings[i][k].m_Key);

					} else if (k == KEYBOARD || k == OPTIONAL_EXTRA) {
						if (ControlsManager.m_aSettings[i][k].m_Key == ' ')
							snprintf(next, 32, "%sSPC,", iniControllerTypes[k]);
						else if (ControlsManager.m_aSettings[i][k].m_Key < 256)
							snprintf(next, 32, "%s%c,", iniControllerTypes[k], ControlsManager.m_aSettings[i][k].m_Key);
						else
							snprintf(next, 32, "%s%s,", iniControllerTypes[k], iniKeyboardButtons[ControlsManager.m_aSettings[i][k].m_Key - 1000]);

					} else if (k == MOUSE) {
						snprintf(next, 32, "%s%s,", iniControllerTypes[k], iniMouseButtons[ControlsManager.m_aSettings[i][k].m_Key - 1]);
					}
					strcat(value, next);
					break;
				}
			}
		}
		int len = strlen(value);
		if (len > 0)
			value[len - 1] = '\0'; // to remove comma

		StoreIniStr("Bindings", iniControllerActions[i], value, 128); // rouz edit (Claude)
	}

#ifdef DETECT_JOYSTICK_MENU
#ifdef XINPUT
	StoreIni("Controller", "JoystickName", Pad_XInputJoy1);
#else
	StoreIniStr("Controller", "JoystickName", gSelectedJoystickName, 128); // rouz edit (Claude)
#endif
#endif
	StoreIni("Controller", "PadButtonsInited", ControllerConfig_ms_padButtonsInited);

	Ini_Write(&cfg, INI_FILENAME); // rouz edit (Claude)
}

bool LoadINISettings(void) // rouz edit (Claude)
{
	if (!Ini_Read(&cfg, INI_FILENAME)) // rouz edit (Claude)
		return false;

#ifdef IMPROVED_VIDEOMODE
	ReadIniIfExists("VideoMode", "Width", &FrontEndMenuManager.m_nPrefsWidth);
	ReadIniIfExists("VideoMode", "Height", &FrontEndMenuManager.m_nPrefsHeight);
	ReadIniIfExists("VideoMode", "Depth", &FrontEndMenuManager.m_nPrefsDepth);
	ReadIniIfExists("VideoMode", "Subsystem", &FrontEndMenuManager.m_nPrefsSubsystem);
	// Windowed mode is loaded below in CUSTOM_FRONTEND_OPTIONS section
#else
	ReadIniIfExists("Graphics", "VideoMode", &FrontEndMenuManager.m_nDisplayVideoMode);
#endif
	ReadIniIfExists("Controller", "HeadBob1stPerson", &TheCamera.m_bHeadBob);
	ReadIniIfExists("Controller", "HorizantalMouseSens", &Camera_m_fMouseAccelHorzntl);
	ReadIniIfExists("Controller", "InvertMouseVertically", &MousePointerStateHelper.bInvertVertically);
	ReadIniIfExists("Controller", "DisableMouseSteering", &Vehicle_m_bDisableMouseSteering);
	ReadIniIfExists("Controller", "Vibration", &FrontEndMenuManager.m_PrefsUseVibration);
	ReadIniIfExists("Audio", "SfxVolume", &FrontEndMenuManager.m_PrefsSfxVolume);
	ReadIniIfExists("Audio", "MusicVolume", &FrontEndMenuManager.m_PrefsMusicVolume);
	ReadIniIfExists("Audio", "MP3BoostVolume", &FrontEndMenuManager.m_PrefsMP3BoostVolume);
	ReadIniIfExists("Audio", "Radio", &FrontEndMenuManager.m_PrefsRadioStation);
#ifdef EXTERNAL_3D_SOUND
	ReadIniIfExists("Audio", "SpeakerType", &FrontEndMenuManager.m_PrefsSpeakers);
	ReadIniIfExists("Audio", "Provider", &FrontEndMenuManager.m_nPrefsAudio3DProviderIndex);
#endif
	ReadIniIfExists("Audio", "DynamicAcoustics", &FrontEndMenuManager.m_PrefsDMA);
	ReadIniIfExists("Display", "Brightness", &FrontEndMenuManager.m_PrefsBrightness);
	ReadIniIfExists("Display", "DrawDistance", &FrontEndMenuManager.m_PrefsLOD);
	ReadIniIfExists("Display", "Subtitles", &FrontEndMenuManager.m_PrefsShowSubtitles);
	ReadIniIfExists("Graphics", "AspectRatio", &FrontEndMenuManager.m_PrefsUseWideScreen);
	ReadIniIfExists("Graphics", "FrameLimiter", &FrontEndMenuManager.m_PrefsFrameLimiter);
#ifdef LEGACY_MENU_OPTIONS
	ReadIniIfExists("Graphics", "VSync", &FrontEndMenuManager.m_PrefsVsyncDisp);
	// Use the complete C motion-blur owner and its live shared state
	ReadIniIfExists("Graphics", "Trails", &MBlur_BlurOn);
#endif
	ReadIniStr("General", "SkinFile", FrontEndMenuManager.m_PrefsSkinFile, 256); // rouz edit (Claude)
	ReadIniIfExists("Controller", "Method", &FrontEndMenuManager.m_ControlMethod);
	ReadIniIfExists("General", "Language", &FrontEndMenuManager.m_PrefsLanguage);
	ReadIniIfExists("Display", "ShowHud", &FrontEndMenuManager.m_PrefsShowHud);
	ReadIniIfExists("Display", "RadarMode", &FrontEndMenuManager.m_PrefsRadarMode);
	ReadIniIfExists("Display", "ShowLegends", &FrontEndMenuManager.m_PrefsShowLegends);

#ifdef EXTENDED_COLOURFILTER
	// Use the complete C post-processing owner and its live shared state
	ReadIniIfExists("CustomPipesValues", "PostFXIntensity", &PostFX_Intensity);
#endif
#ifdef EXTENDED_PIPELINES
	ReadIniIfExists("CustomPipesValues", "NeoVehicleShininess", &CustomPipes_VehicleShininess);
	ReadIniIfExists("CustomPipesValues", "NeoVehicleSpecularity", &CustomPipes_VehicleSpecularity);
	ReadIniIfExists("CustomPipesValues", "RimlightMult", &CustomPipes_RimlightMult);
	ReadIniIfExists("CustomPipesValues", "LightmapMult", &CustomPipes_LightmapMult);
	ReadIniIfExists("CustomPipesValues", "GlossMult", &CustomPipes_GlossMult);
#endif
	ReadIniIfExists("Rendering", "BackfaceCulling", &gBackfaceCulling);
#ifdef NEW_RENDERER
	ReadIniIfExists("Rendering", "NewRenderer", &gbNewRenderer);
#endif

#ifdef PROPER_SCALING
	ReadIniIfExists("Draw", "ProperScaling", &Draw_ms_bProperScaling);	
#endif
#ifdef FIX_RADAR
	ReadIniIfExists("Draw", "FixRadar", &Draw_ms_bFixRadar);	
#endif
#ifdef FIX_SPRITES
	ReadIniIfExists("Draw", "FixSprites", &Draw_ms_bFixSprites);	
#endif
#ifdef DRAW_GAME_VERSION_TEXT
	ReadIniIfExists("General", "DrawVersionText", &gbDrawVersionText);
#endif
#ifdef NO_MOVIES
	ReadIniIfExists("General", "NoMovies", &gbNoMovies);
#endif

#ifdef CUSTOM_FRONTEND_OPTIONS
	bool migrate = Ini_SectionSize(&cfg, "FrontendOptions") != 0; // rouz edit (Claude)
	for (int i = 0; i < MENUPAGES; i++) {
		for (int j = 0; j < NUM_MENUROWS; j++) {
			struct CMenuEntry *option = &aScreens[i].m_aEntries[j]; // rouz edit (Claude)
			if (option->m_Action == MENUACTION_NOTHING)
				break;
				
			// CFO check
			if (option->m_Action < MENUACTION_NOTHING && option->m_CFO->save) {
				// Migrate from old .ini to new .ini
				// Old values can only be int8, new ones can contain float if it is slider
				if (migrate && ReadIniIfExists("FrontendOptions", option->m_CFO->save, (int8*)option->m_CFO->value))
					Ini_Remove(&cfg, "FrontendOptions", option->m_CFO->save); // rouz edit (Claude)
				else if (option->m_Action == MENUACTION_CFO_SLIDER)
					ReadIniIfExists(option->m_CFO->saveCat, option->m_CFO->save, (float*)option->m_CFO->value);
				else
					ReadIniIfExists(option->m_CFO->saveCat, option->m_CFO->save, (int8*)option->m_CFO->value);

				if (option->m_Action == MENUACTION_CFO_SELECT) {
					option->m_CFOSelect->lastSavedValue = option->m_CFOSelect->displayedValue = *(int8*)option->m_CFO->value;
				}
			}
		}
	}
#endif

	// Fetched in above block, but needs evaluation
#ifdef PED_CAR_DENSITY_SLIDERS
	PopulationLimits_MaxPeds = DEFAULT_MAX_NUMBER_OF_PEDS * IniFile_PedNumberMultiplier; // rouz edit (ChatGPT)
	PopulationLimits_MaxInteriorPeds = DEFAULT_MAX_NUMBER_OF_PEDS_INTERIOR * IniFile_PedNumberMultiplier; // rouz edit (ChatGPT)
	PopulationLimits_MaxCars = DEFAULT_MAX_NUMBER_OF_CARS * IniFile_CarNumberMultiplier; // rouz edit (ChatGPT)
#endif

	return true;
}

void SaveINISettings(void) // rouz edit (Claude)
{
#ifdef IMPROVED_VIDEOMODE
	StoreIni("VideoMode", "Width", FrontEndMenuManager.m_nPrefsWidth);
	StoreIni("VideoMode", "Height", FrontEndMenuManager.m_nPrefsHeight);
	StoreIni("VideoMode", "Depth", FrontEndMenuManager.m_nPrefsDepth);
	StoreIni("VideoMode", "Subsystem", FrontEndMenuManager.m_nPrefsSubsystem);
	// Windowed mode is loaded below in CUSTOM_FRONTEND_OPTIONS section
#else
	StoreIni("Graphics", "VideoMode", FrontEndMenuManager.m_nDisplayVideoMode);
#endif
	StoreIni("Controller", "HeadBob1stPerson", TheCamera.m_bHeadBob);
	StoreIni("Controller", "HorizantalMouseSens", Camera_m_fMouseAccelHorzntl);
	StoreIni("Controller", "InvertMouseVertically", MousePointerStateHelper.bInvertVertically);
	StoreIni("Controller", "DisableMouseSteering", Vehicle_m_bDisableMouseSteering);
	StoreIni("Controller", "Vibration", FrontEndMenuManager.m_PrefsUseVibration);
	StoreIni("Audio", "SfxVolume", FrontEndMenuManager.m_PrefsSfxVolume);
	StoreIni("Audio", "MusicVolume", FrontEndMenuManager.m_PrefsMusicVolume);
	StoreIni("Audio", "MP3BoostVolume", FrontEndMenuManager.m_PrefsMP3BoostVolume);
	StoreIni("Audio", "Radio", FrontEndMenuManager.m_PrefsRadioStation);
#ifdef EXTERNAL_3D_SOUND
	StoreIni("Audio", "SpeakerType", FrontEndMenuManager.m_PrefsSpeakers);
	StoreIni("Audio", "Provider", FrontEndMenuManager.m_nPrefsAudio3DProviderIndex);
#endif
	StoreIni("Audio", "DynamicAcoustics", FrontEndMenuManager.m_PrefsDMA);
	StoreIni("Display", "Brightness", FrontEndMenuManager.m_PrefsBrightness);
	StoreIni("Display", "DrawDistance", FrontEndMenuManager.m_PrefsLOD);
	StoreIni("Display", "Subtitles", FrontEndMenuManager.m_PrefsShowSubtitles);
	StoreIni("Graphics", "AspectRatio", FrontEndMenuManager.m_PrefsUseWideScreen);
#ifdef LEGACY_MENU_OPTIONS
	StoreIni("Graphics", "VSync", FrontEndMenuManager.m_PrefsVsyncDisp);
	// Use the complete C motion-blur owner and its live shared state
	StoreIni("Graphics", "Trails", MBlur_BlurOn);
#endif
	StoreIni("Graphics", "FrameLimiter", FrontEndMenuManager.m_PrefsFrameLimiter);
	StoreIniStr("General", "SkinFile", FrontEndMenuManager.m_PrefsSkinFile, 256); // rouz edit (Claude)
	StoreIni("Controller", "Method", FrontEndMenuManager.m_ControlMethod);
	StoreIni("General", "Language", FrontEndMenuManager.m_PrefsLanguage);
	StoreIni("Display", "ShowHud", FrontEndMenuManager.m_PrefsShowHud);
	StoreIni("Display", "RadarMode", FrontEndMenuManager.m_PrefsRadarMode);
	StoreIni("Display", "ShowLegends", FrontEndMenuManager.m_PrefsShowLegends);

#ifdef EXTENDED_COLOURFILTER
	// Use the complete C post-processing owner and its live shared state
	StoreIni("CustomPipesValues", "PostFXIntensity", PostFX_Intensity);
#endif
#ifdef EXTENDED_PIPELINES
	StoreIni("CustomPipesValues", "NeoVehicleShininess", CustomPipes_VehicleShininess);
	StoreIni("CustomPipesValues", "NeoVehicleSpecularity", CustomPipes_VehicleSpecularity);
	StoreIni("CustomPipesValues", "RimlightMult", CustomPipes_RimlightMult);
	StoreIni("CustomPipesValues", "LightmapMult", CustomPipes_LightmapMult);
	StoreIni("CustomPipesValues", "GlossMult", CustomPipes_GlossMult);
#endif
	StoreIni("Rendering", "BackfaceCulling", gBackfaceCulling);
#ifdef NEW_RENDERER
	StoreIni("Rendering", "NewRenderer", gbNewRenderer);
#endif

#ifdef PROPER_SCALING	
	StoreIni("Draw", "ProperScaling", Draw_ms_bProperScaling);	
#endif
#ifdef FIX_RADAR
	StoreIni("Draw", "FixRadar", Draw_ms_bFixRadar);
#endif
#ifdef FIX_SPRITES
	StoreIni("Draw", "FixSprites", Draw_ms_bFixSprites);	
#endif
#ifdef DRAW_GAME_VERSION_TEXT
	StoreIni("General", "DrawVersionText", gbDrawVersionText);
#endif
#ifdef NO_MOVIES
	StoreIni("General", "NoMovies", gbNoMovies);
#endif
#ifdef CUSTOM_FRONTEND_OPTIONS
	for (int i = 0; i < MENUPAGES; i++) {
		for (int j = 0; j < NUM_MENUROWS; j++) {
			struct CMenuEntry *option = &aScreens[i].m_aEntries[j]; // rouz edit (Claude)
			if (option->m_Action == MENUACTION_NOTHING)
				break;
				
			if (option->m_Action < MENUACTION_NOTHING && option->m_CFO->save) {
				if (option->m_Action == MENUACTION_CFO_SLIDER)
					StoreIni(option->m_CFO->saveCat, option->m_CFO->save, *(float*)option->m_CFO->value);
				else
					StoreIni(option->m_CFO->saveCat, option->m_CFO->save, *(int8*)option->m_CFO->value);
			}
		}
	}
#endif

	Ini_Write(&cfg, INI_FILENAME); // rouz edit (Claude)
}

#endif

#ifdef DEBUGMENU
// rouz edit (Claude): the cheats are in Pad.c
void WeaponCheat1(void);
void WeaponCheat2(void);
void WeaponCheat3(void);
void HealthCheat(void);
void VehicleCheat(int model);
void BlowUpCarsCheat(void);
void ChangePlayerCheat(void);
void MayhemCheat(void);
void EverybodyAttacksPlayerCheat(void);
void WeaponsForAllCheat(void);
void FastTimeCheat(void);
void SlowTimeCheat(void);
void MoneyCheat(void);
void ArmourCheat(void);
void WantedLevelUpCheat(void);
void WantedLevelDownCheat(void);
void SunnyWeatherCheat(void);
void CloudyWeatherCheat(void);
void RainyWeatherCheat(void);
void FoggyWeatherCheat(void);
void FastWeatherCheat(void);
void OnlyRenderWheelsCheat(void);
void ChittyChittyBangBangCheat(void);
void StrongGripCheat(void);
void SpecialCarCheats(void);
void PickUpChicksCheat(void);

DebugMenuEntry *carCol1;
DebugMenuEntry *carCol2;

static void // rouz edit (Claude)
SpawnCar(int id)
{
	CVector playerpos;
	Streaming_RequestModel(id, 0); // rouz edit (ChatGPT)
	Streaming_LoadAllRequestedModels(false);
	if(Streaming_HasModelLoaded(id)){ // rouz edit (ChatGPT)
		PlayerInfo_GetPlayerCoors(&playerpos); // rouz edit (Claude)
		int node;
		if(!ModelRegistry_IsBoatModel(id)){ // rouz edit (ChatGPT)
			node = PathFind_FindNodeClosestToCoors(&playerpos, 0, 100.0f); // rouz edit (Claude)
			if(node < 0)
				return;
		}

		CVehicle *v;
//+ rouz edit (ChatGPT)
		if(ModelRegistry_IsBoatModel(id)) { // rouz edit (ChatGPT)
			// Allocate the debug-spawned boat without invoking C++ new.
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			v = ((CVehicle*)CPool_New(Pools_GetVehiclePool()));
			//- rouz edit (ChatGPT)
			assert(v);
			Boat_ConstructInSlot(v, id, RANDOM_VEHICLE); // rouz edit (Claude)
		} else if(ModelRegistry_IsBikeModel(id)) { // rouz edit (ChatGPT)
			// Allocate the debug-spawned bike without invoking C++ new.
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			v = ((CVehicle*)CPool_New(Pools_GetVehiclePool()));
			//- rouz edit (ChatGPT)
			assert(v);
			Bike_ConstructInSlot(v, id, RANDOM_VEHICLE); // rouz edit (Claude)
		} else {
			// Allocate the debug-spawned automobile without invoking C++ new.
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			v = ((CVehicle*)CPool_New(Pools_GetVehiclePool()));
			//- rouz edit (ChatGPT)
			assert(v);
			Automobile_ConstructInSlot(v, id, RANDOM_VEHICLE); // rouz edit (Claude)
		}
//- rouz edit (ChatGPT)

		VEH(v)->bHasBeenOwnedByPlayer = true; // rouz edit (Claude)
		if(carCol1)
			DebugMenuEntrySetAddress(carCol1, &VEH(v)->m_currentColour1); // rouz edit (Claude)
		if(carCol2)
			DebugMenuEntrySetAddress(carCol2, &VEH(v)->m_currentColour2); // rouz edit (Claude)

		//+ rouz edit (Claude)
		// Place a boat in front of the camera and anything else on the path node, 4 units up
		CVector pos;
		if(ModelRegistry_IsBoatModel(id)){ // rouz edit (ChatGPT)
			CVector camPos, camFwd;
			Camera_GetPosition(&camPos);
			Camera_GetForward(&camFwd);
			pos.x = camPos.x + camFwd.x*15.0f;
			pos.y = camPos.y + camFwd.y*15.0f;
			pos.z = camPos.z + camFwd.z*15.0f;
		}else
			PathFind_GetNodePosition(node, &pos);
		pos.z += 4.0f;
		SetPos(v, pos);
		Placeable_SetOrientation(Entity_GetPlaceable((CEntity*)v), 0.0f, 0.0f, 3.49f);
		ENT(v)->m_status = STATUS_ABANDONED;
		VEH(v)->m_nDoorLock = CARLOCK_UNLOCKED;
		World_Add((CEntity*)v);
		//- rouz edit (Claude)
	}
}

static void
FixCar(void)
{
	CVehicle *veh = FindPlayerVehicle();
	if(veh == nil)
		return;
	VEH(veh)->m_fHealth = 1000.0f; // rouz edit (Claude)
	if(VEH(veh)->m_vehType == VEHICLE_TYPE_CAR){ // rouz edit (Claude)
		Damage_SetEngineStatus(&AUTO(veh)->Damage, 0); // rouz edit (Claude)
		Automobile_Fix(veh); // rouz edit (Claude)
	}else if(VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE){ // rouz edit (Claude)
		Bike_Fix(veh); // rouz edit (Claude)
	}
}

#ifdef MAP_ENHANCEMENTS
static void
TeleportToWaypoint(void)
{
	if (Radar_TargetMarkerId == -1)
		return;
	CEntity* pEntityToTeleport = FindPlayerEntity();
	CVector vNewPos = Radar_TargetMarkerPos;
	Streaming_LoadScene(&vNewPos); // rouz edit (Claude)
	Streaming_LoadSceneCollision(&vNewPos); // rouz edit (Claude)
	vNewPos.z = World_FindGroundZForCoord(vNewPos.x, vNewPos.y) + Entity_GetDistanceFromCentreOfMassToBaseOfModel(ENT(pEntityToTeleport)); // rouz edit (Claude)
	Entity_Teleport(pEntityToTeleport, &vNewPos); // rouz edit (Claude)
}
#endif

static void
SwitchCarCollision(void)
{
	if (FindPlayerVehicle() && VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_CAR) // rouz edit (Claude)
		ENT(FindPlayerVehicle())->bUsesCollision = !ENT(FindPlayerVehicle())->bUsesCollision; // rouz edit (Claude)
}

static void
ToggleComedy(void)
{
	CVehicle *veh = FindPlayerVehicle();
	if(veh == nil)
		return;
	VEH(veh)->bComedyControls = !VEH(veh)->bComedyControls; // rouz edit (Claude)
}

static void
PlaceOnRoad(void)
{
	CVehicle *veh = FindPlayerVehicle();
	if(veh == nil)
		return;

	if(VEH(veh)->m_vehType == VEHICLE_TYPE_CAR) // rouz edit (Claude)
		Automobile_PlaceOnRoadProperly(veh); // rouz edit (Claude)
}

static void
ResetCamStatics(void)
{
	TheCamera.Cams[TheCamera.ActiveCam].ResetStatics = true;
}

#ifdef MISSION_SWITCHER
int8 nextMissionToSwitch = 0;
static void
SwitchToMission(void)
{
	TheScripts_SwitchToMission(nextMissionToSwitch);
}
#endif

static const char *carnames[] = {
	"landstal", "idaho", "stinger", "linerun", "peren", "sentinel", "rio", "firetruk", "trash", "stretch", "manana",
	"infernus", "voodoo", "pony", "mule", "cheetah", "ambulan", "fbicar", "moonbeam", "esperant", "taxi", "washing",
	"bobcat", "mrwhoop", "bfinject", "hunter", "police", "enforcer", "securica", "banshee", "predator", "bus",
	"rhino", "barracks", "cuban", "chopper", "angel", "coach", "cabbie", "stallion", "rumpo", "rcbandit", "romero",
	"packer", "sentxs", "admiral", "squalo", "seaspar", "pizzaboy", "gangbur", "airtrain", "deaddodo", "speeder",
	"reefer", "tropic", "flatbed", "yankee", "caddy", "zebra", "topfun", "skimmer", "pcj600", "faggio", "freeway",
	"rcbaron", "rcraider", "glendale", "oceanic", "sanchez", "sparrow", "patriot", "lovefist", "coastg", "dinghy",
	"hermes", "sabre", "sabretur", "pheonix", "walton", "regina", "comet", "deluxo", "burrito", "spand", "marquis",
	"baggage", "kaufman", "maverick", "vcnmav", "rancher", "fbiranch", "virgo", "greenwoo", "jetmax", "hotring",
	"sandking", "blistac", "polmav", "boxville", "benson", "mesa", "rcgoblin", "hotrina", "hotrinb",
	"bloodra", "bloodrb", "vicechee"
};

//+ rouz edit (Claude)
// The particle, ped comment and debug display tweaks are added in TweakVars_AddDBG
extern uint32 nDebugPlayPedComment;
void DebugMenuPlayPedComment(void);
#if !defined(FINAL) && !defined(MASTER)
extern bool bDisplayPosn;
extern bool bDisplayCheatStr;
#endif
#if defined(REVC_SOFTWARE_POLYGONS) && defined(RW_GL3)
extern int SoftwarePolygons_maxFramebufferWidthPixels;
#endif
//- rouz edit (Claude)

static CTweakVar** TweakVarsList;
static int TweakVarsListSize = -1;
static bool bAddTweakVarsNow = false;
static const char *pTweakVarsDefaultPath = NULL;

void TweakVars_Add(CTweakVar *var)
{
	if(TweakVarsListSize == -1) {
		TweakVarsList = (CTweakVar**)malloc(64 * sizeof(CTweakVar*));
		TweakVarsListSize = 0;
	}
	if(TweakVarsListSize > 63)
		TweakVarsList = (CTweakVar**) realloc(TweakVarsList, (TweakVarsListSize + 1) * sizeof(CTweakVar*));

	TweakVarsList[TweakVarsListSize++] = var;
//	TweakVarsList.push_back(var);
	
	if ( bAddTweakVarsNow )
		var->addDBG(var, pTweakVarsDefaultPath); // rouz edit (Claude)
}

void TweakVars_AddDBG(const char *path)
{
	pTweakVarsDefaultPath = path;

	//+ rouz edit (Claude)
	// The tweaks of this file, formerly static C++ tweak objects registered before any other
	DebugMenuAddInt32("Particle", "nParticleCreationInterval", &nParticleCreationInterval, NULL, 1, 0, 5, NULL);
	DebugMenuAddFloat32("Particle", "fParticleScaleLimit", &fParticleScaleLimit, NULL, 0.1f, 0.0f, 1.0f);
	DebugMenuAddCmd("Particle", "CParticle::ReloadConfig", Particle_ReloadConfig);
	DebugMenuAddUInt32("Audio", "Ped Comment ID", &nDebugPlayPedComment, NULL, 1, SAMPLEBANK_PED_START, SAMPLEBANK_PED_END, NULL);
	DebugMenuAddCmd("Audio", "Play Ped Comment", DebugMenuPlayPedComment);
#if !defined(FINAL) && !defined(MASTER)
	DebugMenuAddVarBool8("Debug", "bDisplayPosn", (int8*)&bDisplayPosn, NULL);
	DebugMenuAddVarBool8("Debug", "bDisplayCheatStr", (int8*)&bDisplayCheatStr, NULL);
#endif
#if defined(REVC_SOFTWARE_POLYGONS) && defined(RW_GL3)
	DebugMenuAddInt32("Software Renderer", "Max framebuffer width (pixels)", &SoftwarePolygons_maxFramebufferWidthPixels, NULL, 40, 320, 1920, NULL);
#endif
	//- rouz edit (Claude)

	for(int i = 0; i < TweakVarsListSize; ++i)
		TweakVarsList[i]->addDBG(TweakVarsList[i], pTweakVarsDefaultPath); // rouz edit (Claude)
	
	bAddTweakVarsNow = true;
}

// rouz edit (Claude): the AddDBG bodies of the C++ tweak classes are inline in debugmenu.h now

/*
static const char *wt[] = {
			"Sunny", "Cloudy", "Rainy", "Foggy"
		};

SETTWEAKPATH("TEST");		
TWEAKSWITCH(Weather_NewWeatherType, 0, 3, wt, NULL);
*/


void
switchWeather(void)
{
	Weather_StreamAfterRainTimer = 0;
}

//+ rouz edit (Claude)
// The render toggles defined in main.c
extern bool gbRenderRoads;
extern bool gbRenderEverythingBarRoads;
extern bool gbRenderFadingInUnderwaterEntities;
extern bool gbRenderFadingInEntities;
extern bool gbRenderWater;
extern bool gbRenderBoats;
extern bool gbRenderVehicles;
extern bool gbRenderWorld0;
extern bool gbRenderWorld1;
extern bool gbRenderWorld2;
// Called from main.c
void DebugMenuPopulate(void);
extern int16 DebugCamMode;

// The commands that were lambdas
static void DebugMenuSetWeatherInterpolation(void) { Weather_InterpolationValue = Clock_GetMinutes()/60.0f; }
static void DebugMenuTankCheat(void) { VehicleCheat(MI_TAXI); }
static int spawnCarId = MI_LANDSTAL;
static void DebugMenuSpawnSelectedCar(void)
{
	if(spawnCarId == MI_CHOPPER ||
	   spawnCarId == MI_AIRTRAIN ||
	   spawnCarId == MI_DEADDODO)
		return;
	SpawnCar(spawnCarId);
}
#define SPAWNCMD(mi) static void DebugMenuSpawn_##mi(void) { SpawnCar(mi); }
SPAWNCMD(MI_STINGER) SPAWNCMD(MI_INFERNUS) SPAWNCMD(MI_CHEETAH) SPAWNCMD(MI_PHEONIX) SPAWNCMD(MI_BANSHEE) SPAWNCMD(MI_ESPERANT)
SPAWNCMD(MI_STALLION) SPAWNCMD(MI_ADMIRAL) SPAWNCMD(MI_WASHING) SPAWNCMD(MI_TAXI) SPAWNCMD(MI_POLICE) SPAWNCMD(MI_ENFORCER)
SPAWNCMD(MI_CUBAN) SPAWNCMD(MI_VOODOO) SPAWNCMD(MI_BFINJECT) SPAWNCMD(MI_MAVERICK) SPAWNCMD(MI_VCNMAV) SPAWNCMD(MI_SPARROW)
SPAWNCMD(MI_SEASPAR) SPAWNCMD(MI_HUNTER) SPAWNCMD(MI_RHINO) SPAWNCMD(MI_FIRETRUCK) SPAWNCMD(MI_PREDATOR) SPAWNCMD(MI_PCJ600)
SPAWNCMD(MI_FAGGIO) SPAWNCMD(MI_FREEWAY) SPAWNCMD(MI_SQUALO) SPAWNCMD(MI_SKIMMER)
#undef SPAWNCMD
static void DebugMenuCamNormal(void) { DebugCamMode = 0; }
//- rouz edit (Claude)

void
DebugMenuPopulate(void)
{
	if(1){
		static const char *weathers[] = {
			"Sunny", "Cloudy", "Rainy", "Foggy", "Extrasunny", "Stormy"
		};
		static const char *extracols[] = {
			"1 - Malibu club",
			"2 - Strib club",
			"3 - Hotel",
			"4 - Bank",
			"5 - Police HQ",
			"6 - Mall",
			"7 - Rifle Range",
			"8 - Mansion",
			"9 - Dirt ring",
			"10 - Blood ring",
			"11 - Hot ring",
			"12 - Concert hall",
			"13 - Auntie Poulets",
			"14 - Intro at docks",
			"15 - Biker bar",
			"16 - Intro cafe",
			"17 - Studio",
			"18", "19", "20", "21", "22", "23", "24"
		};
		DebugMenuEntry *e;
		e = DebugMenuAddUInt8("Time & Weather", "Current Hour", Clock_GetHoursRef(), nil, 1, 0, 23, nil); // rouz edit (Claude)
		DebugMenuEntrySetWrap(e, true);
		e = DebugMenuAddUInt8("Time & Weather", "Current Minute", Clock_GetMinutesRef(),
			DebugMenuSetWeatherInterpolation, 1, 0, 59, nil); // rouz edit (Claude)
			DebugMenuEntrySetWrap(e, true);
		e = DebugMenuAddInt16("Time & Weather", "Old Weather", (int16*)&Weather_OldWeatherType, switchWeather, 1, 0, 5, weathers);
		DebugMenuEntrySetWrap(e, true);
		e = DebugMenuAddInt16("Time & Weather", "New Weather", (int16*)&Weather_NewWeatherType, switchWeather, 1, 0, 5, weathers);
		DebugMenuEntrySetWrap(e, true);
		DebugMenuAddVarBool32("Time & Weather", "Extracolours On", &TimeCycle_m_bExtraColourOn, nil);
		DebugMenuAddInt32("Time & Weather", "Extracolour", &TimeCycle_m_ExtraColour, nil, 1, 0, 23, extracols);
		DebugMenuAddFloat32("Time & Weather", "Time scale", (float*)Timer_GetTimeScale(), nil, 0.1f, 0.0f, 10.0f); // rouz edit (Claude)

		DebugMenuAddCmd("Cheats", "Weapon set 1", WeaponCheat1);
		DebugMenuAddCmd("Cheats", "Weapon set 2", WeaponCheat2);
		DebugMenuAddCmd("Cheats", "Weapon set 3", WeaponCheat3);
		DebugMenuAddCmd("Cheats", "Money", MoneyCheat);
		DebugMenuAddCmd("Cheats", "Health", HealthCheat);
		DebugMenuAddCmd("Cheats", "Wanted level up", WantedLevelUpCheat);
		DebugMenuAddCmd("Cheats", "Wanted level down", WantedLevelDownCheat);
		DebugMenuAddCmd("Cheats", "Tank", DebugMenuTankCheat); // rouz edit (Claude)
		DebugMenuAddCmd("Cheats", "Blow up cars", BlowUpCarsCheat);
		DebugMenuAddCmd("Cheats", "Change player", ChangePlayerCheat);
		DebugMenuAddCmd("Cheats", "Mayhem", MayhemCheat);
		DebugMenuAddCmd("Cheats", "Everybody attacks player", EverybodyAttacksPlayerCheat);
		DebugMenuAddCmd("Cheats", "Weapons for all", WeaponsForAllCheat);
		DebugMenuAddCmd("Cheats", "Fast time", FastTimeCheat);
		DebugMenuAddCmd("Cheats", "Slow time", SlowTimeCheat);
		DebugMenuAddCmd("Cheats", "Armour", ArmourCheat);
		DebugMenuAddCmd("Cheats", "Sunny weather", SunnyWeatherCheat);
		DebugMenuAddCmd("Cheats", "Cloudy weather", CloudyWeatherCheat);
		DebugMenuAddCmd("Cheats", "Rainy weather", RainyWeatherCheat);
		DebugMenuAddCmd("Cheats", "Foggy weather", FoggyWeatherCheat);
		DebugMenuAddCmd("Cheats", "Fast weather", FastWeatherCheat);
		DebugMenuAddCmd("Cheats", "Only render wheels", OnlyRenderWheelsCheat);
		DebugMenuAddCmd("Cheats", "Chitty chitty bang bang", ChittyChittyBangBangCheat);
		DebugMenuAddCmd("Cheats", "Strong grip", StrongGripCheat);
		DebugMenuAddCmd("Cheats", "Special car", SpecialCarCheats);
		DebugMenuAddCmd("Cheats", "Pickup chicks", PickUpChicksCheat);

		e = DebugMenuAddInt32("Spawn", "Spawn Car ID", &spawnCarId, nil, 1, MI_LANDSTAL, MI_VICECHEE, carnames);
		DebugMenuEntrySetWrap(e, true);
		DebugMenuAddCmd("Spawn", "Spawn Car", DebugMenuSpawnSelectedCar); // rouz edit (Claude)
		static uint8 dummy;
		carCol1 = DebugMenuAddUInt8("Spawn", "First colour", &dummy, nil, 1, 0, 255, nil);
		carCol2 = DebugMenuAddUInt8("Spawn", "Second colour", &dummy, nil, 1, 0, 255, nil);
		DebugMenuAddCmd("Spawn", "Spawn Stinger", DebugMenuSpawn_MI_STINGER); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn Infernus", DebugMenuSpawn_MI_INFERNUS); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn Cheetah", DebugMenuSpawn_MI_CHEETAH); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn Phoenix", DebugMenuSpawn_MI_PHEONIX); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn Banshee", DebugMenuSpawn_MI_BANSHEE); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn Esperanto", DebugMenuSpawn_MI_ESPERANT); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn Stallion", DebugMenuSpawn_MI_STALLION); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn Admiral", DebugMenuSpawn_MI_ADMIRAL); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn Washington", DebugMenuSpawn_MI_WASHING); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn Taxi", DebugMenuSpawn_MI_TAXI); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn Police", DebugMenuSpawn_MI_POLICE); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn Enforcer", DebugMenuSpawn_MI_ENFORCER); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn Cuban", DebugMenuSpawn_MI_CUBAN); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn Voodoo", DebugMenuSpawn_MI_VOODOO); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn BF injection", DebugMenuSpawn_MI_BFINJECT); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn Maverick", DebugMenuSpawn_MI_MAVERICK); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn VCN Maverick", DebugMenuSpawn_MI_VCNMAV); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn Sparrow", DebugMenuSpawn_MI_SPARROW); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn Sea Sparrow", DebugMenuSpawn_MI_SEASPAR); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn Hunter", DebugMenuSpawn_MI_HUNTER); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn Rhino", DebugMenuSpawn_MI_RHINO); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn Firetruck", DebugMenuSpawn_MI_FIRETRUCK); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn Predator", DebugMenuSpawn_MI_PREDATOR); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn PCJ 600", DebugMenuSpawn_MI_PCJ600); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn Faggio", DebugMenuSpawn_MI_FAGGIO); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn Freeway", DebugMenuSpawn_MI_FREEWAY); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn Squalo", DebugMenuSpawn_MI_SQUALO); // rouz edit (Claude)
		DebugMenuAddCmd("Spawn", "Spawn Skimmer", DebugMenuSpawn_MI_SKIMMER); // rouz edit (Claude)

		DebugMenuAddVarBool8("Render", "Draw hud", (int8*)&Hud_m_Wants_To_Draw_Hud, nil);
#ifdef PROPER_SCALING	
		DebugMenuAddVarBool8("Render", "Proper Scaling", (int8*)&Draw_ms_bProperScaling, nil);
#endif
#ifdef FIX_RADAR
		DebugMenuAddVarBool8("Render", "Fix Radar", (int8*)&Draw_ms_bFixRadar, nil);
#endif
#ifdef FIX_SPRITES
		DebugMenuAddVarBool8("Render", "Fix Sprites", (int8*)&Draw_ms_bFixSprites, nil);
#endif
		DebugMenuAddVarBool8("Render", "Backface Culling", (int8*)&gBackfaceCulling, nil);
		DebugMenuAddVarBool8("Render", "PS2 Alpha test Emu", (int8*)&gPS2alphaTest, nil);
		DebugMenuAddVarBool8("Render", "Frame limiter", (int8*)&FrontEndMenuManager.m_PrefsFrameLimiter, nil);
		DebugMenuAddVarBool8("Render", "VSynch", (int8*)&FrontEndMenuManager.m_PrefsVsync, nil);
		DebugMenuAddInt32("Render", "Max FPS", &RsGlobal.maxFPS, nil, 1, 1, 1000, nil);
#ifdef NEW_RENDERER
		DebugMenuAddVarBool8("Render", "New Renderer", (int8*)&gbNewRenderer, nil);
extern bool gbRenderRoads;
extern bool gbRenderEverythingBarRoads;
extern bool gbRenderFadingInUnderwaterEntities;
extern bool gbRenderFadingInEntities;
extern bool gbRenderWater;
extern bool gbRenderBoats;
extern bool gbRenderVehicles;
extern bool gbRenderWorld0;
extern bool gbRenderWorld1;
extern bool gbRenderWorld2;
		DebugMenuAddVarBool8("Debug Render", "gbRenderRoads", (int8*)&gbRenderRoads, nil);
		DebugMenuAddVarBool8("Debug Render", "gbRenderEverythingBarRoads", (int8*)&gbRenderEverythingBarRoads, nil);
		DebugMenuAddVarBool8("Debug Render", "gbRenderFadingInUnderwaterEntities", (int8*)&gbRenderFadingInUnderwaterEntities, nil);
		DebugMenuAddVarBool8("Debug Render", "gbRenderFadingInEntities", (int8*)&gbRenderFadingInEntities, nil);
		DebugMenuAddVarBool8("Debug Render", "gbRenderWater", (int8*)&gbRenderWater, nil);
		DebugMenuAddVarBool8("Debug Render", "gbRenderBoats", (int8*)&gbRenderBoats, nil);
		DebugMenuAddVarBool8("Debug Render", "gbRenderVehicles", (int8*)&gbRenderVehicles, nil);
		DebugMenuAddVarBool8("Debug Render", "gbRenderWorld0", (int8*)&gbRenderWorld0, nil);
		DebugMenuAddVarBool8("Debug Render", "gbRenderWorld1", (int8*)&gbRenderWorld1, nil);
		DebugMenuAddVarBool8("Debug Render", "gbRenderWorld2", (int8*)&gbRenderWorld2, nil);
#endif

#ifdef EXTENDED_COLOURFILTER
		static const char *filternames[] = { "None", "Simple", "Normal", "Mobile" };
		// Use the complete C post-processing owner and its live shared state
		e = DebugMenuAddInt32("Render", "Colourfilter", &PostFX_EffectSwitch, nil, 1, POSTFX_OFF, POSTFX_MOBILE, filternames);
		DebugMenuEntrySetWrap(e, true);
		// Use the complete C post-processing owner and its live shared state
		DebugMenuAddFloat32("Render", "Intensity", &PostFX_Intensity, nil, 0.05f, 0, 10.0f);
		// Use the complete C post-processing owner and its live shared state
		DebugMenuAddVarBool8("Render", "Blur", (int8*)&PostFX_BlurOn, nil);
		// Use the complete C post-processing owner and its live shared state
		DebugMenuAddVarBool8("Render", "Motion Blur", (int8*)&PostFX_MotionBlurOn, nil);
#endif
		// Use the complete C motion-blur owner and its live shared state
		DebugMenuAddFloat32("Render", "Drunkness", &MBlur_Drunkness, nil, 0.05f, 0, 1.0f);
#ifndef MASTER
		DebugMenuAddVarBool8("Render", "Occlusion debug", (int8*)&bDispayOccDebugStuff, nil);
#endif
#ifdef LIBRW
		DebugMenuAddVarBool32("Render", "MatFX env map apply light", RwHelper_MatFXEnvMapFlag(0), nil); // rouz edit (Claude)
		DebugMenuAddVarBool32("Render", "MatFX env map flip U", RwHelper_MatFXEnvMapFlag(1), nil); // rouz edit (Claude)
		DebugMenuAddVarBool32("Render", "MatFX env map use matcolor", RwHelper_MatFXEnvMapFlag(2), nil); // rouz edit (Claude)
#endif
#ifdef EXTENDED_PIPELINES
		static const char *vehpipenames[] = { "MatFX", "Neo" };
		e = DebugMenuAddInt32("Render", "Vehicle Pipeline", &CustomPipes_VehiclePipeSwitch, nil,
			1, CUSTOMPIPES_VEHICLEPIPE_MATFX, CUSTOMPIPES_VEHICLEPIPE_NEO, vehpipenames); // rouz edit (Claude)
		DebugMenuEntrySetWrap(e, true);
		DebugMenuAddFloat32("Render", "Neo Vehicle Shininess", &CustomPipes_VehicleShininess, nil, 0.1f, 0, 1.0f);
		DebugMenuAddFloat32("Render", "Neo Vehicle Specularity", &CustomPipes_VehicleSpecularity, nil, 0.1f, 0, 1.0f);
		DebugMenuAddVarBool8("Render", "Neo Ped Rim light enable", (int8*)&CustomPipes_RimlightEnable, nil);
		DebugMenuAddFloat32("Render", "Mult", &CustomPipes_RimlightMult, nil, 0.1f, 0, 1.0f);
		DebugMenuAddVarBool8("Render", "Neo World Lightmaps enable", (int8*)&CustomPipes_LightmapEnable, nil);
		DebugMenuAddFloat32("Render", "Mult", &CustomPipes_LightmapMult, nil, 0.1f, 0, 1.0f);
		DebugMenuAddVarBool8("Render", "Neo Road Gloss enable", (int8*)&CustomPipes_GlossEnable, nil);
		DebugMenuAddFloat32("Render", "Mult", &CustomPipes_GlossMult, nil, 0.1f, 0, 1.0f);
#endif
		DebugMenuAddVarBool8("Debug Render", "Show Ped Paths", (int8*)&gbShowPedPaths, nil);
		DebugMenuAddVarBool8("Debug Render", "Show Car Paths", (int8*)&gbShowCarPaths, nil);
		DebugMenuAddVarBool8("Debug Render", "Show Car Path Links", (int8*)&gbShowCarPathsLinks, nil);
		DebugMenuAddVarBool8("Debug Render", "Show Collision Lines", (int8*)&gbShowCollisionLines, nil);
		DebugMenuAddVarBool8("Debug Render", "Show Collision Polys", (int8*)&gbShowCollisionPolys, nil);
		DebugMenuAddVarBool8("Debug Render", "Don't render Buildings", (int8*)&gbDontRenderBuildings, nil);
		DebugMenuAddVarBool8("Debug Render", "Don't render Big Buildings", (int8*)&gbDontRenderBigBuildings, nil);
		DebugMenuAddVarBool8("Debug Render", "Don't render Peds", (int8*)&gbDontRenderPeds, nil);
		DebugMenuAddVarBool8("Debug Render", "Don't render Vehicles", (int8*)&gbDontRenderVehicles, nil);
		DebugMenuAddVarBool8("Debug Render", "Don't render Objects", (int8*)&gbDontRenderObjects, nil);
		DebugMenuAddVarBool8("Debug Render", "Don't Render Water", (int8*)&gbDontRenderWater, nil);
		
		
#ifdef DRAW_GAME_VERSION_TEXT
		DebugMenuAddVarBool8("Debug", "Version Text", (int8*)&gbDrawVersionText, nil);
#endif
		DebugMenuAddVarBool8("Debug", "Show DebugStuffInRelease", (int8*)&gbDebugStuffInRelease, nil);
#ifdef TIMEBARS
		DebugMenuAddVarBool8("Debug", "Show Timebars", (int8*)&gbShowTimebars, nil);
#endif
#ifndef FINAL
		DebugMenuAddVarBool8("Debug", "Use debug render groups", (int8*)&bDebugRenderGroups, nil);
		DebugMenuAddVarBool8("Debug", "Print Memory Usage", (int8*)&gbPrintMemoryUsage, nil);
#ifdef USE_CUSTOM_ALLOCATOR
		DebugMenuAddCmd("Debug", "Parse Heap", ParseHeap);
#endif
#endif

		DebugMenuAddVarBool8("Debug", "pad 1 -> pad 2", (int8*)&Input_mapPadOneToPadTwo, nil); // rouz edit (ChatGPT)
#ifdef GTA_SCENE_EDIT
		DebugMenuAddVarBool8("Debug", "Edit on", (int8*)&SceneEdit_m_bEditOn, nil);
#endif
		//DebugMenuAddCmd("Debug", "Start Credits", Credits_Start);
		//DebugMenuAddCmd("Debug", "Stop Credits", Credits_Stop);

#ifdef RELOADABLES
// maybe put it back if we have more to reload 
//		DebugMenuAddCmd("Reload", "HUD.TXD", CHud::ReloadTXD);
#endif

#ifdef MAP_ENHANCEMENTS
		DebugMenuAddCmd("Game", "Teleport to map waypoint", TeleportToWaypoint);
#endif
		DebugMenuAddCmd("Game", "Fix Car", FixCar);
		DebugMenuAddCmd("Game", "Place Car on Road", PlaceOnRoad);
		DebugMenuAddCmd("Game", "Switch car collision", SwitchCarCollision);
		DebugMenuAddCmd("Game", "Toggle Comedy Controls", ToggleComedy);


#ifdef MISSION_SWITCHER
		DebugMenuEntry *missionEntry;
		static const char* missions[] = {
			"Initial", "Intro", "An Old Friend", "The Party", "Back Alley Brawl", "Jury Fury", "Riot",
			"Treacherous Swine", "Mall Shootout", "Guardian Angels", "Sir, Yes Sir!", "All Hands On Deck!",
			"The Chase", "Phnom Penh '86", "The Fastest Boat", "Supply & Demand", "Rub Out", "Death Row",
			"Four Iron", "Demolition Man", "Two Bit Hit", "No Escape?", "The Shootist", "The Driver",
			"The Job", "Gun Runner", "Boomshine Saigon", "Recruitment Drive", "Dildo Dodo", "Martha's Mug Shot",
			"G-spotlight", "Shakedown", "Bar Brawl", "Cop Land", "Spilling the Beans", "Hit the Courier",
			"Printworks Buy", "Sunshine Autos", "Interglobal Films Buy", "Cherry Popper Icecreams Buy",
			"Kaufman Cabs Buy", "Malibu Club Buy", "The Boatyard Buy", "Pole Position Club Buy", "El Swanko Casa Buy",
			"Links View Apartment Buy", "Hyman Condo Buy", "Ocean Heighs Aprt. Buy", "1102 Washington Street Buy",
			"Vice Point Buy", "Skumole Shack Buy", "Cap the Collector", "Keep your Friends Close...",
			"Alloy Wheels of Steel", "Messing with the Man", "Hog Tied", "Stunt Boat Challenge", "Cannon Fodder",
			"Naval Engagement", "Trojan Voodoo", "Juju Scramble", "Bombs Away!", "Dirty Lickin's", "Love Juice",
			"Psycho Killer", "Publicity Tour", "Weapon Range", "Road Kill", "Waste the Wife", "Autocide",
			"Check Out at the Check In", "Loose Ends", "V.I.P.", "Friendly Rivalry", "Cabmaggedon", "TAXI DRIVER",
			"PARAMEDIC", "FIREFIGHTER", "VIGILANTE", "HOTRING", "BLOODRING", "DIRTRING", "Sunshine Autos Races",
			"Distribution", "Downtown Chopper Checkpoint", "Ocean Beach Chopper Checkpoint", "Vice Point Chopper Checkpoint",
			"Little Haiti Chopper Checkpoint", "Trial by Dirt", "Test Track", "PCJ Playground", "Cone Crazy",
			"PIZZA BOY", "RC Raider Pickup", "RC Bandit Race", "RC Baron Race", "Checkpoint Charlie"
		};

		missionEntry = DebugMenuAddInt8("Game", "Select mission", &nextMissionToSwitch, nil, 1, 0, ARRAY_SIZE(missions) - 1, missions);
		DebugMenuEntrySetWrap(missionEntry, true);
		DebugMenuAddCmd("Game", "Start selected mission ", SwitchToMission);
#endif
		DebugMenuAddVarBool8("Cam", "Use mouse Cam", (int8*)&Camera_m_bUseMouse3rdPerson, nil);
#ifdef FREE_CAM
		DebugMenuAddVarBool8("Cam", "Free Cam", (int8*)&Camera_bFreeCam, nil);
#endif
		DebugMenuAddVarBool8("Cam", "Print Debug Code", (int8*)&PrintDebugCode, nil);
		DebugMenuAddInt16("Cam", "Cam Mode", &DebugCamMode, nil, 1, 0, CAMERA_MODE_EDITOR, nil); // rouz edit (Claude)
		DebugMenuAddCmd("Cam", "Normal", DebugMenuCamNormal); // rouz edit (Claude)
		DebugMenuAddCmd("Cam", "Reset Statics", ResetCamStatics);

		TweakVars_AddDBG("Debug");
	}
}
#endif

#ifndef __MWERKS__
#ifndef MASTER
#define re3_buffsize 1024 // rouz edit (Claude)
static char re3_buff[re3_buffsize];
#endif

#ifndef MASTER
void re3_assert(const char *expr, const char *filename, unsigned int lineno, const char *func)
{
#ifdef _WIN32
	int nCode;

	strcpy_s(re3_buff, re3_buffsize, "Assertion failed!" );
	strcat_s(re3_buff, re3_buffsize, "\n" );	
	
	strcat_s(re3_buff, re3_buffsize, "File: ");
	strcat_s(re3_buff, re3_buffsize, filename );
	strcat_s(re3_buff, re3_buffsize, "\n" );	

	strcat_s(re3_buff, re3_buffsize, "Line: " );
	_itoa_s( lineno, re3_buff + strlen(re3_buff), re3_buffsize - strlen(re3_buff), 10 );
	strcat_s(re3_buff, re3_buffsize, "\n");
	
	strcat_s(re3_buff, re3_buffsize, "Function: ");
	strcat_s(re3_buff, re3_buffsize, func );
	strcat_s(re3_buff, re3_buffsize, "\n" );	
	
	strcat_s(re3_buff, re3_buffsize, "Expression: ");
	strcat_s(re3_buff, re3_buffsize, expr);
	strcat_s(re3_buff, re3_buffsize, "\n");

	strcat_s(re3_buff, re3_buffsize, "\n" );
	strcat_s(re3_buff, re3_buffsize, "(Press Retry to debug the application)");


	nCode = MessageBoxA(nil, re3_buff, "REVC Assertion Failed!",
		MB_ABORTRETRYIGNORE|MB_ICONHAND|MB_SETFOREGROUND|MB_TASKMODAL);

	if (nCode == IDABORT)
	{
		raise(SIGABRT);
		_exit(3);
	}

	if (nCode == IDRETRY)
	{
		__debugbreak();
		return;
	}

	if (nCode == IDIGNORE)
		return;

	abort();
#else
	// TODO
	printf("\nREVC ASSERT FAILED\n\tFile: %s\n\tLine: %d\n\tFunction: %s\n\tExpression: %s\n",filename,lineno,func,expr);
	assert(false);
#endif
}
#endif

void re3_debug(const char *format, ...)
{
#ifndef MASTER
	va_list va;
	va_start(va, format);
#ifdef _WIN32
	vsprintf_s(re3_buff, re3_buffsize, format, va);
#else
	vsprintf(re3_buff, format, va);
#endif
	va_end(va);

	printf("%s", re3_buff);
	Debug_DebugAddText(re3_buff);
#endif
}

#ifndef MASTER
void re3_trace(const char *filename, unsigned int lineno, const char *func, const char *format, ...)
{
	char buff[re3_buffsize *2];
	va_list va;
	va_start(va, format);
#ifdef _WIN32
	vsprintf_s(re3_buff, re3_buffsize, format, va);
	va_end(va);
	
	sprintf_s(buff, re3_buffsize * 2, "[%s.%s:%d]: %s", filename, func, lineno, re3_buff);
#else
	vsprintf(re3_buff, format, va);
	va_end(va);
	
	sprintf(buff, "[%s.%s:%d]: %s", filename, func, lineno, re3_buff);
#endif

	OutputDebugString(buff);
}
#endif

#ifndef MASTER
void re3_usererror(const char *format, ...)
{
	va_list va;
	va_start(va, format);
#ifdef _WIN32
	vsprintf_s(re3_buff, re3_buffsize, format, va);
	va_end(va);
	
	MessageBoxA(nil, re3_buff, "REVC Error!",
		MB_OK|MB_ICONHAND|MB_SETFOREGROUND|MB_TASKMODAL);

	raise(SIGABRT);
	_exit(3);
#else
	vsprintf(re3_buff, format, va);
	printf("\nREVC Error!\n\t%s\n",re3_buff);
	assert(false);
#endif
}
#endif
#endif

#ifdef VALIDATE_SAVE_SIZE
//+ rouz edit (ChatGPT)
int32 _saveBufCount; // rouz edit (Claude)
//- rouz edit (ChatGPT)
#endif

//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
