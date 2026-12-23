//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#pragma once
typedef struct CCFODynamic CCFODynamic;
typedef struct CCFOSelect CCFOSelect;
typedef struct CCFOSlider CCFOSlider;
typedef struct CMenuManager CMenuManager;
#include "TextLanguages.h"
#ifdef PS2_MENU
#include "Frontend_PS2.h"
#else

#include "Sprite2d.h"
#include "Timer.h"

#define MENUHEADER_POS_X 10.0f
#define MENUHEADER_POS_Y 10.0f
#define MENUHEADER_HEIGHT 2.0f
#define MENUHEADER_WIDTH 1.0f

#define MENU_X_MARGIN 10.0f

#define MENUACTION_SCALE_MULT 0.9f

#define MENUSLIDER_BARS 16
#define MENUSLIDER_LOGICAL_BARS MENUSLIDER_BARS

#define MENULABEL_X_MARGIN 80.0f
#define MENULABEL_POS_X 100.0f
#define MENULABEL_POS_Y 97.0f

#define MENU_DEFAULT_CONTENT_X 320
#define MENU_DEFAULT_CONTENT_Y 100
#define MENU_DEFAULT_LINE_HEIGHT 29

#define RIGHT_ALIGNED_TEXT_RIGHT_MARGIN(xMargin) (xMargin + 30.0f)

#define MENURADIO_ICON_FIRST_X 238.f
#ifdef EXTERNAL_3D_SOUND
#define MENURADIO_ICON_Y 288.0f
#else
#define MENURADIO_ICON_Y 248.0f
#endif
#define MENURADIO_ICON_SIZE 60.0f
#ifdef EXTERNAL_3D_SOUND
#define MENURADIO_SELECTOR_START_Y 285.f // other options should leave room on the screen
#else
#define MENURADIO_SELECTOR_START_Y 245.0f
#endif
#define MENURADIO_SELECTOR_HEIGHT 65.f

#define MENUSLIDER_X 500.0f
#define MENUSLIDER_UNK 100.0f
#define MENUSLIDER_SMALLEST_BAR 8.0f
#define MENUSLIDER_BIGGEST_BAR 25.0f

#define BIGTEXT2_X_SCALE 0.6f // For FONT_STANDARD
#define BIGTEXT2_Y_SCALE 1.2f
#define BIGTEXT_X_SCALE 0.6f // For FONT_HEADING
#define BIGTEXT_Y_SCALE 1.0f
#define MEDIUMTEXT_X_SCALE 0.48f // For FONT_STANDARD
#define MEDIUMTEXT_Y_SCALE 1.0f
#define SMALLTEXT_X_SCALE 0.42f // For FONT_STANDARD
#define SMALLTEXT_Y_SCALE 0.9f
#define SMALLESTTEXT_X_SCALE 0.3f // For FONT_STANDARD
#define SMALLESTTEXT_Y_SCALE 0.7f

#define LISTITEM_X_SCALE 0.4f // Only unproportional and commonly used scale for FONT_STANDARD
#define LISTITEM_Y_SCALE 0.6f

#define HELPER_TEXT_RIGHT_MARGIN MENU_X_MARGIN
#define HELPER_TEXT_BOTTOM_MARGIN 18.f

#define PLAYERSETUP_LIST_TOP 58.0f
#define PLAYERSETUP_LIST_BOTTOM 95.0f
#define PLAYERSETUP_LIST_LEFT 200.0f
#define PLAYERSETUP_LIST_RIGHT 36.0f
#ifdef FIX_BUGS // See the scrollbar button drawing code
#define PLAYERSETUP_SCROLLBAR_WIDTH 19.0f
#else
#define PLAYERSETUP_SCROLLBAR_WIDTH 16.0f
#endif
#define PLAYERSETUP_SCROLLBUTTON_HEIGHT 17.0f
#define PLAYERSETUP_SCROLLBUTTON_TXD_DIMENSION 64
#define PLAYERSETUP_SKIN_COLUMN_LEFT 220.0f
#define PLAYERSETUP_DATE_COLUMN_RIGHT 56.0f
#define PLAYERSETUP_LIST_BODY_TOP 77
#define PLAYERSETUP_ROW_HEIGHT 9

#define STATS_ROW_HEIGHT 17.0f
#define STATS_ROW_LEFT_MARGIN 110.0f
#define STATS_ROW_RIGHT_MARGIN 113.0f
#define STATS_TOP_Y 135.0f // Just faded in
#define STATS_BOTTOM_Y 300.0f // Starts to fade out after that
#define STATS_FADING_AREA_LENGTH 50.0f
#define STATS_VISIBLE_START_Y (STATS_TOP_Y - 10.f)
#define STATS_VISIBLE_END_Y (STATS_BOTTOM_Y + 21.f)
#define STATS_RATING_X 320.0f
#define STATS_RATING_Y_1 85.0f
#define STATS_RATING_Y_2 110.0f

#define BRIEFS_TOP_MARGIN 140.0f
#define BRIEFS_BOTTOM_MARGIN 280.0f
#define BRIEFS_LINE_X 100.0f
#define BRIEFS_LINE_HEIGHT 20.0f
#define BRIEFS_LINE_SPACING 10.0f

#define CONTSETUP_STANDARD_ROW_HEIGHT 10.7f
#define CONTSETUP_CLASSIC_ROW_HEIGHT 9.0f
#define CONTSETUP_BOUND_HIGHLIGHT_HEIGHT 10
#define CONTSETUP_BOUND_COLUMN_WIDTH 190.0f
#define CONTSETUP_LIST_TOP 58.0f
#define CONTSETUP_LIST_RIGHT 18.0f
#define CONTSETUP_LIST_BOTTOM 78.0f
#define CONTSETUP_LIST_LEFT 30.0f
#define CONTSETUP_COLUMN_1_X 40.0f
#define CONTSETUP_COLUMN_2_X 210.0f
#define CONTSETUP_COLUMN_3_X (CONTSETUP_COLUMN_2_X + CONTSETUP_BOUND_COLUMN_WIDTH + 10.0f)
#define CONTSETUP_BACK_RIGHT 35.0f
#define CONTSETUP_BACK_BOTTOM 82.0f
#define CONTSETUP_BACK_HEIGHT 25.0f

enum
{
	MENUALIGN_LEFT = 1,
	MENUALIGN_RIGHT,
	MENUALIGN_CENTER,
};
typedef enum eMenuSprites eMenuSprites;
typedef enum eSaveSlot eSaveSlot;
typedef enum eMenuScreen eMenuScreen;
typedef enum eMenuAction eMenuAction;

enum eMenuSprites
{
	MENUSPRITE_BACKGROUND,
	MENUSPRITE_VCLOGO,
	MENUSPRITE_MOUSE,
	MENUSPRITE_MAPTOP01,
	MENUSPRITE_MAPTOP02,
	MENUSPRITE_MAPTOP03,
	MENUSPRITE_MAPMID01,
	MENUSPRITE_MAPMID02,
	MENUSPRITE_MAPMID03,
	MENUSPRITE_MAPBOT01,
	MENUSPRITE_MAPBOT02,
	MENUSPRITE_MAPBOT03,
	MENUSPRITE_WILDSTYLE,
	MENUSPRITE_FLASH,
	MENUSPRITE_KCHAT,
	MENUSPRITE_FEVER,
	MENUSPRITE_VROCK,
	MENUSPRITE_VCPR,
	MENUSPRITE_ESPANTOSO,
	MENUSPRITE_EMOTION,
	MENUSPRITE_WAVE,
	MENUSPRITE_MP3,
	MENUSPRITE_DOWNOFF,
	MENUSPRITE_DOWNON,
	MENUSPRITE_UPOFF,
	MENUSPRITE_UPON,
#ifdef GAMEPAD_MENU
	MENUSPRITE_CONTROLLER,
	MENUSPRITE_ARROWS1,
	MENUSPRITE_ARROWS2,
	MENUSPRITE_ARROWS3,
	MENUSPRITE_ARROWS4,
#endif
	NUM_MENU_SPRITES
};

enum eSaveSlot
{
	SAVESLOT_NONE,
	SAVESLOT_0,
	SAVESLOT_1,
	SAVESLOT_2,
	SAVESLOT_3,
	SAVESLOT_4,
	SAVESLOT_5,
	SAVESLOT_6,
	SAVESLOT_7,
	SAVESLOT_8,
	SAVESLOT_LABEL = 36
};
typedef enum eCheckHover eCheckHover;

enum eMenuScreen
{
	MENUPAGE_DISABLED = -1,
	MENUPAGE_STATS = 0,
	MENUPAGE_NEW_GAME = 1,
	MENUPAGE_BRIEFS = 2,
	MENUPAGE_SOUND_SETTINGS = 3,
	MENUPAGE_DISPLAY_SETTINGS = 4,
	MENUPAGE_LANGUAGE_SETTINGS = 5,
	MENUPAGE_MAP = 6,
	MENUPAGE_NEW_GAME_RELOAD = 7,
	MENUPAGE_CHOOSE_LOAD_SLOT = 8,
	MENUPAGE_CHOOSE_DELETE_SLOT = 9,
	MENUPAGE_LOAD_SLOT_CONFIRM = 10,
	MENUPAGE_DELETE_SLOT_CONFIRM = 11,
	MENUPAGE_LOADING_IN_PROGRESS = 12,
	MENUPAGE_DELETING_IN_PROGRESS = 13,
	MENUPAGE_DELETE_SUCCESSFUL = 14,
	MENUPAGE_CHOOSE_SAVE_SLOT = 15,
	MENUPAGE_SAVE_OVERWRITE_CONFIRM = 16,
	MENUPAGE_SAVING_IN_PROGRESS = 17,
	MENUPAGE_SAVE_SUCCESSFUL = 18,
	MENUPAGE_SAVE_CUSTOM_WARNING = 19,
	MENUPAGE_SAVE_CHEAT_WARNING = 20,
	MENUPAGE_SKIN_SELECT = 21,
	MENUPAGE_SAVE_UNUSED = 22,
	MENUPAGE_SAVE_FAILED = 23,
	MENUPAGE_SAVE_FAILED_2 = 24,
	MENUPAGE_LOAD_FAILED = 25,
	MENUPAGE_CONTROLLER_PC = 26,
	MENUPAGE_OPTIONS = 27,
	MENUPAGE_EXIT = 28,
	MENUPAGE_START_MENU = 29,
	MENUPAGE_KEYBOARD_CONTROLS = 30,
	MENUPAGE_MOUSE_CONTROLS = 31,
	MENUPAGE_PAUSE_MENU = 32,
	MENUPAGE_NONE = 33, // Then chooses main menu or pause menu 
#ifdef GAMEPAD_MENU
	MENUPAGE_CONTROLLER_SETTINGS,
#endif
#ifdef LEGACY_MENU_OPTIONS
	MENUPAGE_DEBUG_MENU,
	MENUPAGE_CONTROLLER_PC_OLD1,
	MENUPAGE_CONTROLLER_PC_OLD2,
	MENUPAGE_CONTROLLER_PC_OLD3,
	MENUPAGE_CONTROLLER_PC_OLD4,
	MENUPAGE_CONTROLLER_DEBUG,
#endif
#ifdef CUSTOM_FRONTEND_OPTIONS

#ifdef GRAPHICS_MENU_OPTIONS
	MENUPAGE_GRAPHICS_SETTINGS,
#endif
#ifdef DETECT_JOYSTICK_MENU
	MENUPAGE_DETECT_JOYSTICK,
#endif
#endif
#ifdef START_FROM_LAST_SAVE
	MENUPAGE_START_MENU_RESUME,
#endif
#ifdef MISSION_REPLAY
	MENUPAGE_MISSION_RETRY,
#endif

	MENUPAGE_OUTRO, // Originally 34, but CFO needs last screen to be empty to count number of menu pages
	MENUPAGES
};

enum eMenuAction
{
#ifdef CUSTOM_FRONTEND_OPTIONS
	MENUACTION_CFO_SLIDER = -3,
	MENUACTION_CFO_SELECT = -2,
	MENUACTION_CFO_DYNAMIC = -1,
#endif
	MENUACTION_NOTHING,
	MENUACTION_LABEL,
	MENUACTION_YES,
	MENUACTION_NO,
	MENUACTION_CHANGEMENU,
	MENUACTION_INVERTPADY,
	MENUACTION_CTRLDISPLAY,
	MENUACTION_FRAMESYNC,
	MENUACTION_FRAMELIMIT,
	MENUACTION_TRAILS,
	MENUACTION_SUBTITLES,
	MENUACTION_WIDESCREEN,
	MENUACTION_BRIGHTNESS,
	MENUACTION_MUSICVOLUME,
	MENUACTION_SFXVOLUME,
	MENUACTION_RADIO,
	MENUACTION_LANG_ENG,
	MENUACTION_LANG_FRE,
	MENUACTION_LANG_GER,
	MENUACTION_LANG_ITA,
	MENUACTION_LANG_SPA,
	MENUACTION_POPULATESLOTS_CHANGEMENU,
	MENUACTION_CHECKSAVE,
	MENUACTION_NEWGAME,
	MENUACTION_RESUME_FROM_SAVEZONE,
	MENUACTION_RELOADIDE,
	MENUACTION_SETDBGFLAG,
	MENUACTION_LOADRADIO,
	MENUACTION_SAVEGAME,
	MENUACTION_SWITCHBIGWHITEDEBUGLIGHT,
	MENUACTION_COLLISIONPOLYS,
	MENUACTION_LEGENDS,
	MENUACTION_RADARMODE,
	MENUACTION_HUD,
	MENUACTION_GOBACK,
	MENUACTION_KEYBOARDCTRLS,
	MENUACTION_GETKEY,
	MENUACTION_SHOWHEADBOB,
	MENUACTION_UNK38, // MENUACTION_PARSEHEAP? MENUACTION_DEBUGSTREAM? MENUACTION_MEMCARDSAVECONFIRM?
	MENUACTION_INVVERT,
	MENUACTION_CANCELGAME,
	MENUACTION_RESUME,
	MENUACTION_DONTCANCEL,
	MENUACTION_SCREENRES,
	MENUACTION_AUDIOHW,
	MENUACTION_SPEAKERCONF,
	MENUACTION_PLAYERSETUP,
	MENUACTION_RESTOREDEF,
	MENUACTION_CTRLMETHOD,
	MENUACTION_DYNAMICACOUSTIC,
	MENUACTION_MOUSESTEER,
	MENUACTION_DRAWDIST,
	MENUACTION_MOUSESENS,
	MENUACTION_MP3VOLUMEBOOST,
#ifdef GAMEPAD_MENU
	MENUACTION_CTRLVIBRATION,
	MENUACTION_CTRLCONFIG,
#endif
#ifdef START_FROM_LAST_SAVE
	MENUACTION_RESUME_LAST_SAVE,
#endif
#ifdef MISSION_REPLAY
	MENUACTION_REJECT_RETRY,
	MENUACTION_UNK114
#endif
};
typedef struct BottomBarOption BottomBarOption;
typedef enum eControlMethod eControlMethod;
typedef enum ControllerSetupColumn ControllerSetupColumn;
typedef struct tSkinInfo tSkinInfo;
typedef struct CMenuScreen CMenuScreen;
typedef struct CCustomScreenLayout CCustomScreenLayout;

enum eCheckHover
{
	HOVEROPTION_0,
	HOVEROPTION_1,
	HOVEROPTION_RANDOM_ITEM,
	HOVEROPTION_3,
	HOVEROPTION_4,
	HOVEROPTION_5,
	HOVEROPTION_6,
	HOVEROPTION_7,
	HOVEROPTION_8,
	HOVEROPTION_BACK,	// also layer in controller setup and skin menu
	HOVEROPTION_10,
	HOVEROPTION_11,
	HOVEROPTION_OVER_SCROLL_UP,
	HOVEROPTION_OVER_SCROLL_DOWN,
	HOVEROPTION_CLICKED_SCROLL_UP,
	HOVEROPTION_CLICKED_SCROLL_DOWN,
	HOVEROPTION_HOLDING_SCROLLBAR,
	HOVEROPTION_PAGEUP,
	HOVEROPTION_PAGEDOWN,
	HOVEROPTION_LIST, // also layer in controller setup and skin menu
	HOVEROPTION_SKIN,
	HOVEROPTION_USESKIN, // also layer in controller setup and skin menu
	HOVEROPTION_NEXT_RADIO,
	HOVEROPTION_PREV_RADIO,
	HOVEROPTION_INCREASE_BRIGHTNESS,
	HOVEROPTION_DECREASE_BRIGHTNESS,
	HOVEROPTION_INCREASE_DRAWDIST,
	HOVEROPTION_DECREASE_DRAWDIST,
	HOVEROPTION_INCREASE_MUSICVOLUME,
	HOVEROPTION_DECREASE_MUSICVOLUME,
	HOVEROPTION_INCREASE_SFXVOLUME,
	HOVEROPTION_DECREASE_SFXVOLUME,
	HOVEROPTION_INCREASE_MOUSESENS,
	HOVEROPTION_DECREASE_MOUSESENS,
	HOVEROPTION_INCREASE_MP3BOOST,
	HOVEROPTION_DECREASE_MP3BOOST,
#ifdef CUSTOM_FRONTEND_OPTIONS
	HOVEROPTION_INCREASE_CFO_SLIDER,
	HOVEROPTION_DECREASE_CFO_SLIDER,
#endif
	HOVEROPTION_NOT_HOVERING,
};
typedef struct CCFO CCFO;
typedef struct CMenuScreenCustom CMenuScreenCustom;

enum
{
#if defined LEGACY_MENU_OPTIONS || defined CUSTOM_FRONTEND_OPTIONS
	NUM_MENUROWS = 18,
#else
	NUM_MENUROWS = 12,
#endif
};

enum eControlMethod
{
	CONTROL_STANDARD = 0,
	CONTROL_CLASSIC,
};

// Why??
enum ControllerSetupColumn
{
	CONTSETUP_PED_COLUMN = 0,
	CONTSETUP_VEHICLE_COLUMN = 16,
};

struct tSkinInfo
{
	int32 skinId;
	char skinNameDisplayed[256];
	char skinNameOriginal[256];
	char date[256];
	tSkinInfo *nextSkin;
};

struct BottomBarOption
{
	char name[8];
	int32 screenId;
};

#ifndef CUSTOM_FRONTEND_OPTIONS
struct CMenuScreen
{
	char m_ScreenName[8];
	int32 m_PreviousPage; // eMenuScreen
	int32 m_ParentEntry; // row

	struct CMenuEntry
	{
		int32 m_Action; // eMenuAction
		char m_EntryName[8];
		int32 m_SaveSlot; // eSaveSlot
		int32 m_TargetMenu; // eMenuScreen
		uint16 m_X;
		uint16 m_Y;
		uint8 m_Align;
	} m_aEntries[NUM_MENUROWS];
};
extern CMenuScreen aScreens[MENUPAGES];
#else
#include "frontendoption.h"
struct CCustomScreenLayout {
	int startX; // not used at all if first entry has X and Y values
	int startY; // not used at all if first entry has X and Y values
	int lineHeight; // used to determine next entry's Y coordinate, if it has 0-0 as coordinates
	bool showLeftRightHelper;
	bool noInvasiveBorders; // not needed on pages already handled by game
	int xMargin; // useful for two part texts - 0/empty = MENU_X_MARGIN
};

struct CCFO
{
	void *value;
	const char *saveCat;
	const char *save;
};

//+ rouz edit (Claude)
// C views of the option payloads, with the base CCFO members first as in the C++ structs
struct CCFOSelect
{
	void *value;
	const char *saveCat;
	const char *save;
	char** rightTexts;
	int8 numRightTexts;
	bool onlyApplyOnEnter;
	int8 displayedValue;
	int8 lastSavedValue;
	ChangeFunc changeFunc;
	bool disableIfGameLoaded;
};
struct CCFOSlider
{
	void *value;
	const char *saveCat;
	const char *save;
	ChangeFuncFloat changeFunc;
	float min;
	float max;
};
struct CCFODynamic
{
	void *value;
	const char *saveCat;
	const char *save;
	DrawFunc drawFunc;
	ButtonPressFunc buttonPressFunc;
};
_Static_assert(sizeof(CCFOSelect) == 56 && sizeof(CCFODynamic) == 40 && sizeof(CCFOSlider) == 40, "CFO C layouts");
//- rouz edit (Claude)

struct CMenuScreenCustom
{
	char m_ScreenName[8];
	int32 m_PreviousPage; // eMenuScreen
	CCustomScreenLayout *layout;
	ReturnPrevPageFunc returnPrevPageFunc;
	
	struct CMenuEntry
	{
		int32 m_Action; // eMenuAction - below zero is CFO
		char m_EntryName[8];
		struct {
			union {
				CCFO *m_CFO; // for initializing
				CCFOSelect *m_CFOSelect;
				CCFODynamic *m_CFODynamic;
				CCFOSlider *m_CFOSlider;
			};
			int32 m_SaveSlot; // eSaveSlot
			int32 m_TargetMenu; // eMenuScreen
		};
		uint16 m_X;
		uint16 m_Y;
		uint8 m_Align;
	} m_aEntries[NUM_MENUROWS];
};
COMMON_EXTERN_C CMenuScreenCustom aScreens[MENUPAGES]; // rouz edit (Claude): C linkage, frontendoption.c fills it
#endif

//+ rouz edit (Claude)
// The CMenuManager fields, shared by the C struct and the C++ class
#ifdef IMPROVED_VIDEOMODE
#define CMENUMANAGER_FIELDS_VIDEOMODE \
	int32 m_nPrefsWidth; \
	int32 m_nPrefsHeight; \
	int32 m_nPrefsDepth; \
	int32 m_nPrefsWindowed; \
	int32 m_nPrefsSubsystem; \
	int32 m_nSelectedScreenMode;
#else
#define CMENUMANAGER_FIELDS_VIDEOMODE
#endif
#ifdef MULTISAMPLING
#define CMENUMANAGER_FIELDS_MSAA \
	int8 m_nPrefsMSAALevel; \
	int8 m_nDisplayMSAALevel;
#else
#define CMENUMANAGER_FIELDS_MSAA
#endif
#ifdef MISSION_REPLAY
#define CMENUMANAGER_FIELDS_REPLAY \
	bool m_bAttemptingMissionRetry;
#else
#define CMENUMANAGER_FIELDS_REPLAY
#endif
#ifdef GAMEPAD_MENU
#define CMENUMANAGER_FIELDS_PADMENU \
	int8 m_PrefsControllerType;
#else
#define CMENUMANAGER_FIELDS_PADMENU
#endif
#ifdef NO_ISLAND_LOADING
#define CMENUMANAGER_FIELDS_ISLAND \
	int8 m_PrefsIslandLoading;
#else
#define CMENUMANAGER_FIELDS_ISLAND
#endif
#define CMENUMANAGER_FIELDS \
	int8 m_StatsScrollDirection; \
	float m_StatsScrollSpeed; \
	uint8 field_8; \
	bool m_PrefsUseVibration; \
	bool m_PrefsShowHud; \
	int32 m_PrefsRadarMode; \
	bool m_DisplayControllerOnFoot; \
	bool m_bShutDownFrontEndRequested; \
	bool m_bStartUpFrontEndRequested; \
	int32 m_KeyPressedCode; \
	int32 m_PrefsBrightness; \
	float m_PrefsLOD; \
	int8 m_PrefsShowSubtitles; \
	int8 m_PrefsShowLegends; \
	int8 m_PrefsUseWideScreen; \
	int8 m_PrefsVsync; \
	int8 m_PrefsVsyncDisp; \
	int8 m_PrefsFrameLimiter; \
	int8 m_nPrefsAudio3DProviderIndex; \
	int8 m_PrefsSpeakers; \
	int8 m_PrefsDMA; \
	int8 m_PrefsSfxVolume; \
	int8 m_PrefsMusicVolume; \
	int8 m_PrefsRadioStation; \
	uint8 m_PrefsStereoMono; \
	int32 m_nCurrOption; \
	bool m_bQuitGameNoCD; \
	bool m_bMenuMapActive; \
	bool m_AllowNavigation; \
	uint8 field_37; \
	bool m_bMenuActive; \
	bool m_bWantToRestart; \
	bool m_bFirstTime; \
	bool m_bActivateSaveMenu; \
	bool m_bWantToLoad; \
	float m_fMapSize; \
	float m_fMapCenterX; \
	float m_fMapCenterY; \
	uint32 OS_Language; \
	int32 m_PrefsLanguage; \
	int32 field_54; \
	int8 m_bLanguageLoaded; \
	uint8 m_PrefsAllowNastyGame; \
	int8 m_PrefsMP3BoostVolume; \
	int8 m_ControlMethod; \
	int32 m_nPrefsVideoMode; \
	int32 m_nDisplayVideoMode; \
	int32 m_nMouseTempPosX; \
	int32 m_nMouseTempPosY; \
	bool m_bGameNotLoaded; \
	int8 m_lastWorking3DAudioProvider; \
	bool m_bFrontEnd_ReloadObrTxtGxt; \
	int32 *pEditString; \
	uint8 field_74[4]; \
	int32 *pControlEdit; \
	bool m_OnlySaveMenu; \
	int32 m_firstStartCounter; \
	Sprite2d m_aFrontEndSprites[NUM_MENU_SPRITES]; \
	bool m_bSpritesLoaded; \
	int32 m_LeftMostRadioX; \
	int32 m_ScrollRadioBy; \
	int32 m_nCurrScreen; \
	int32 m_nPrevScreen; \
	int32 m_nCurrSaveSlot; \
	uint32 m_LastScreenSwitch; \
	int32 m_nMenuFadeAlpha; \
	int32 m_nOptionHighlightTransitionBlend; \
	bool bMenuChangeOngoing; \
	int32 MouseButtonJustClicked; \
	int32 JoyButtonJustClicked; \
	bool DisplayComboButtonErrMsg; \
	bool m_NoEmptyBinding; \
	bool m_ShowEmptyBindingError; \
	int32 m_nHelperTextAlpha; \
	bool m_bPressedPgUpOnList; \
	bool m_bPressedPgDnOnList; \
	bool m_bPressedUpOnList; \
	bool m_bPressedDownOnList; \
	bool m_bPressedScrollButton; \
	uint8 field_129; \
	uint8 field_12A; \
	uint8 field_12B; \
	int32 m_nMousePosX; \
	int32 m_nMousePosY; \
	int32 m_nMouseOldPosX; \
	int32 m_nMouseOldPosY; \
	int32 m_nHoverOption; \
	bool m_bShowMouse; \
	int32 m_nOptionMouseHovering; \
	bool m_bStartWaitingForKeyBind; \
	bool m_bWaitingForNewKeyBind; \
	bool m_bKeyChangeNotProcessed; \
	int32 m_CurrCntrlAction; \
	uint8 field_150; \
	uint8 field_151; \
	uint8 field_152; \
	uint8 field_153; \
	int32 m_nSelectedContSetupColumn; \
	bool m_bKeyIsOK; \
	bool field_159; \
	uint8 m_nCurrExLayer; \
	char m_PrefsSkinFile[256]; \
	char m_aSkinName[256]; \
	uint8 field_35B; \
	int32 m_nHelperTextMsgId; \
	tSkinInfo m_pSkinListHead; \
	tSkinInfo *m_pSelectedSkin; \
	int32 m_nFirstVisibleRowOnList; \
	float m_nScrollbarTopMargin; \
	int32 m_nTotalListRow; \
	int32 m_nSkinsTotal; \
	uint8 field_67C[4]; \
	int32 m_nSelectedListRow; \
	bool m_bSkinsEnumerated; \
	CMENUMANAGER_FIELDS_VIDEOMODE CMENUMANAGER_FIELDS_MSAA CMENUMANAGER_FIELDS_REPLAY CMENUMANAGER_FIELDS_PADMENU CMENUMANAGER_FIELDS_ISLAND

// The members, run on FrontEndMenuManager, and the class statics, defined in Frontend.c
void MenuManager_ScrollUpListByOne(void);
void MenuManager_ScrollDownListByOne(void);
void MenuManager_PageUpList(bool playSoundOnSuccess);
void MenuManager_PageDownList(bool playSoundOnSuccess);
void MenuManager_ThingsToDoBeforeLeavingPage(void);
int8 MenuManager_GetPreviousPageOption(void);
void MenuManager_SwitchToNewScreen(int8 screen);
void MenuManager_Construct(void);
void MenuManager_SetFrontEndRenderStates(void);
void MenuManager_Initialise(void);
void MenuManager_CentreMousePointer(void);
void MenuManager_CheckCodesForControls(int typeOfControl);
bool MenuManager_CheckHover(int x1, int x2, int y1, int y2);
void MenuManager_CheckSliderMovement(int value);
void MenuManager_DisplayHelperText(char *text);
int MenuManager_DisplaySlider(float x, float y, float mostLeftBarSize, float mostRightBarSize, float rectSize, float progress, float spacing);
void MenuManager_DoSettingsBeforeStartingAGame(void);
void MenuManager_DrawStandardMenus(bool activeScreen);
int MenuManager_GetNumOptionsCntrlConfigScreens(void);
void MenuManager_DrawControllerBound(int32 yStart, int32 xStart, int32 unused, int8 column);
void MenuManager_DrawControllerScreenExtraText(int yStart, int xStart, int lineHeight);
void MenuManager_DrawControllerSetupScreen(void);
void MenuManager_DrawFrontEnd(void);
void MenuManager_DrawBackground(bool transitionCall);
void MenuManager_DrawPlayerSetupScreen(bool activeScreen);
int MenuManager_FadeIn(int alpha);
int MenuManager_GetStartOptionsCntrlConfigScreens(void);
void MenuManager_InitialiseChangedLanguageSettings(void);
void MenuManager_LoadAllTextures(void);
void MenuManager_LoadSettings(void);
void MenuManager_SaveSettings(void);
void MenuManager_MessageScreen(const char *text, bool blackBg);
void MenuManager_SmallMessageScreen(const char* text);
void MenuManager_PrintBriefs(void);
void MenuManager_PrintStats(void);
void MenuManager_Process(void);
void MenuManager_AdditionalOptionInput(bool *goBack);
void MenuManager_ExportStats(void);
void MenuManager_PrintRadioSelector(void);
void MenuManager_ProcessList(bool *optionSelected, bool *goBack);
void MenuManager_UserInput(void);
void MenuManager_ProcessUserInput(uint8 goDown, uint8 goUp, uint8 optionSelected, uint8 goBack, int8 changeAmount);
void MenuManager_ProcessOnOffMenuOptions(void);
void MenuManager_RequestFrontEndShutDown(void);
void MenuManager_RequestFrontEndStartUp(void);
void MenuManager_ResetHelperText(void);
void MenuManager_SetHelperText(int text);
float MenuManager_StretchX(float x);
float MenuManager_StretchY(float y);
#ifdef XBOX_MESSAGE_SCREEN
void MenuManager_CloseDialog(void);
#endif
#ifdef XBOX_MESSAGE_SCREEN
void MenuManager_ProcessDialogTimer(void);
#endif
#ifdef XBOX_MESSAGE_SCREEN
void MenuManager_SetDialogTimer(uint32 timer);
#endif
#ifdef XBOX_MESSAGE_SCREEN
void MenuManager_SetDialogText(const char* key);
#endif
#ifdef XBOX_MESSAGE_SCREEN
bool MenuManager_DialogTextCmp(const char* key);
#endif
#ifdef XBOX_MESSAGE_SCREEN
void MenuManager_ToggleDialog(bool toggle);
#endif
#ifdef XBOX_MESSAGE_SCREEN
void MenuManager_DrawOverlays(void);
#endif
void MenuManager_ProcessFileActions(void);
void MenuManager_SwitchMenuOnAndOff(void);
void MenuManager_UnloadTextures(void);
void MenuManager_WaitForUserCD(void);
void MenuManager_DrawQuitGameScreen(void);
void MenuManager_PrintMap(void);
void MenuManager_ChangeRadioStation(int8 increaseBy);
#ifdef GAMEPAD_MENU
void MenuManager_PrintController(void);
#endif
#ifdef GAMEPAD_MENU
void MenuManager_LoadController(int8 type);
#endif
#ifdef CUTSCENE_BORDERS_SWITCH
extern bool MenuManager_m_PrefsCutsceneBorders;
#endif
#ifndef MASTER
extern bool MenuManager_m_PrefsMarketing;
extern bool MenuManager_m_PrefsDisableTutorials;
#endif
#ifdef XBOX_MESSAGE_SCREEN
extern uint32 MenuManager_m_nDialogHideTimer;
extern uint32 MenuManager_m_nDialogHideTimerPauseMode;
extern bool MenuManager_m_bDialogOpen;
extern wchar *MenuManager_m_pDialogText;
extern bool MenuManager_m_bSaveWasSuccessful;
#endif
//- rouz edit (Claude)

struct CMenuManager { CMENUMANAGER_FIELDS }; // rouz edit (Claude)

#ifndef IMPROVED_VIDEOMODE
VALIDATE_SIZE(CMenuManager, 0x688);
#endif

COMMON_EXTERN_C CMenuManager FrontEndMenuManager; // rouz edit (Claude): defined in Frontend.c

//+ rouz edit (Claude)
// C entry points into FrontEndMenuManager
int8 Frontend_GetPrefsUseWideScreen(void);
int32 Frontend_GetPrefsLanguage(void);
bool Frontend_GetPrefsMarketing(void);
bool Frontend_GetPrefsDisableTutorials(void);
bool Frontend_GetMenuActive(void);
bool Frontend_GetPrefsUseVibration(void); // rouz edit (Claude)
#ifdef MISSION_REPLAY
void Frontend_RequestMissionRetry(void); // rouz edit (Claude)
#endif
//+ rouz edit (Claude)
int8 Frontend_GetControlMethod(void);
int8 Frontend_GetPrefsControllerType(void);
enum { FRONTEND_CONTROLLER_DUALSHOCK2 = 0, FRONTEND_CONTROLLER_DUALSHOCK3, FRONTEND_CONTROLLER_DUALSHOCK4, FRONTEND_CONTROLLER_XBOX360, FRONTEND_CONTROLLER_XBOXONE, FRONTEND_CONTROLLER_NINTENDO_SWITCH };
//- rouz edit (Claude)
bool Frontend_GetActivateSaveMenu(void); // rouz edit (Claude)
void Frontend_SetActivateSaveMenu(bool b); // rouz edit (Claude)
void Frontend_SwitchToNewScreen(int32 screen); // rouz edit (Claude)
void Frontend_MessageScreen(const char *str, bool); // rouz edit (Claude)
int32 Frontend_GetPrefsBrightness(void);
int8 *Frontend_GetPrefsVsyncPtr(void);
int8 *Frontend_GetPrefsFrameLimiterPtr(void);
//+ rouz edit (Claude)
int32 Frontend_GetCurrSaveSlot(void);
int8 Frontend_GetPrefsMusicVolume(void);
int8 Frontend_GetPrefsSfxVolume(void);
bool Frontend_WaitForUserCD(void); // rouz edit (Claude): runs the CD prompt, returns m_bQuitGameNoCD
//+ rouz edit (Claude)
void Frontend_Process(void);
void Frontend_UnloadTextures(void);
int8 *Frontend_GetPrefsAudio3DProviderIndexPtr(void);
int8 *Frontend_GetPrefsSpeakersPtr(void);
int8 Frontend_GetPrefsDMA(void);
bool *Frontend_GetWantToLoadPtr(void);
bool Frontend_GetGameNotLoaded(void);
int8 Frontend_GetLastWorking3DAudioProvider(void);
void Frontend_SetStartUpFrontEndRequested(bool b);
//+ rouz edit (Claude)
// The menu drawing and restart flag, for main.c
bool *Frontend_GetWantToRestartPtr(void);
void Frontend_DrawFrontEnd(void);
#ifdef XBOX_MESSAGE_SCREEN
void Frontend_DrawOverlays(void);
#endif
//- rouz edit (Claude)
//- rouz edit (Claude)
bool Frontend_GetPrefsShowHud(void);
int32 Frontend_GetPrefsRadarMode(void);
bool Frontend_GetMenuMapActive(void); // rouz edit (Claude)
void Frontend_GetMapGeometry(float *centerX, float *centerY, float *size); // rouz edit (Claude)
int8 Frontend_GetPrefsShowSubtitles(void);
//- rouz edit (Claude)
#ifdef CUTSCENE_BORDERS_SWITCH
bool Frontend_GetPrefsCutsceneBorders(void);
#endif
//+ rouz edit (Claude)
#ifdef NO_ISLAND_LOADING
int8 Frontend_GetPrefsIslandLoading(void);
#endif
//- rouz edit (Claude)
//+ rouz edit (Claude)
// The island loading preference tests for C, the C++ ones are in CMenuManager
#ifdef NO_ISLAND_LOADING
enum { ISLAND_LOADING_LOW = 0, ISLAND_LOADING_MEDIUM, ISLAND_LOADING_HIGH };
#define ISLAND_LOADING_IS(p) if (Frontend_GetPrefsIslandLoading() == ISLAND_LOADING_##p)
#define ISLAND_LOADING_ISNT(p) if (Frontend_GetPrefsIslandLoading() != ISLAND_LOADING_##p)
#else
#define ISLAND_LOADING_IS(p)
#define ISLAND_LOADING_ISNT(p)
#endif
//- rouz edit (Claude)
//- rouz edit (Claude)

#endif
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
