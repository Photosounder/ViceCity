//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#define FORCE_PC_SCALING
#define WITHWINDOWS
#define WITHDINPUT
#include "common.h"
#ifndef PS2_MENU
#include "crossplatform.h"
#include "platform.h"
#include "Frontend.h"
#include "MenuListLogic.h"
#include "Font.h"
#include "Pad.h"
#include "Text.h"
#include "main.h"
#include "RwHelper.h"
#include "Timer.h"
#include "Game.h"
#include "DMAudio.h"
#include "FileMgr.h"
#include "Streaming.h"
#include "TxdStore.h"
#include "General.h"
#include "GenericGameStorage.h"
#include "Script.h"
#include "Camera.h"
#include "ControllerConfig.h"
#include "Vehicle.h"
#include "MBlur.h"
#include "PlayerSkin.h"
#include "PlayerInfo.h"
#include "World.h"
#include "Renderer.h"
#include "CdStream.h"
#include "Radar.h"
#include "Stats.h"
#include "Messages.h"
#include "FileLoader.h"
#include "User.h"
#include "sampman.h"

//+ rouz edit (Claude)
// The menu enums that the C++ class scopes
enum
{
	LANGUAGE_AMERICAN = TEXT_LANGUAGE_AMERICAN,
	LANGUAGE_FRENCH = TEXT_LANGUAGE_FRENCH,
	LANGUAGE_GERMAN = TEXT_LANGUAGE_GERMAN,
	LANGUAGE_ITALIAN = TEXT_LANGUAGE_ITALIAN,
	LANGUAGE_SPANISH = TEXT_LANGUAGE_SPANISH,
#ifdef MORE_LANGUAGES
	LANGUAGE_POLISH = TEXT_LANGUAGE_POLISH,
	LANGUAGE_RUSSIAN = TEXT_LANGUAGE_RUSSIAN,
	LANGUAGE_JAPANESE = TEXT_LANGUAGE_JAPANESE,
#endif
};
#ifdef GAMEPAD_MENU
enum
{
	CONTROLLER_DUALSHOCK2 = 0,
	CONTROLLER_DUALSHOCK3,
	CONTROLLER_DUALSHOCK4,
	CONTROLLER_XBOX360,
	CONTROLLER_XBOXONE,
	CONTROLLER_NINTENDO_SWITCH,
};
#endif

// The menu background and highlight shapes
typedef struct MenuTrapezoid
{
	float topLeft_x;
	float topLeft_y;
	float topRight_x;
	float topRight_y;
	float bottomLeft_x;
	float bottomLeft_y;
	float bottomRight_x;
	float bottomRight_y;
	float old_topRight_x;
	float old_topRight_y;
	float old_topLeft_x;
	float old_topLeft_y;
	float old_bottomLeft_x;
	float old_bottomLeft_y;
	float old_bottomRight_x;
	float old_bottomRight_y;
	float mult_topRight_x;
	float mult_topRight_y;
	float mult_topLeft_x;
	float mult_topLeft_y;
	float mult_bottomLeft_x;
	float mult_bottomLeft_y;
	float mult_bottomRight_x;
	float mult_bottomRight_y;
} MenuTrapezoid;

static void
MenuTrapezoid_Init(MenuTrapezoid *t, float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4)
{
	t->topLeft_x = x1;
	t->topLeft_y = y1;
	t->topRight_x = x2;
	t->topRight_y = y2;
	t->bottomLeft_x = x3;
	t->bottomLeft_y = y3;
	t->bottomRight_x = x4;
	t->bottomRight_y = y4;
}

static void
MenuTrapezoid_SaveCurrentCoors(MenuTrapezoid *t)
{
	t->old_topLeft_x = t->topLeft_x;
	t->old_topLeft_y = t->topLeft_y;
	t->old_topRight_x = t->topRight_x;
	t->old_topRight_y = t->topRight_y;
	t->old_bottomLeft_x = t->bottomLeft_x;
	t->old_bottomLeft_y = t->bottomLeft_y;
	t->old_bottomRight_x = t->bottomRight_x;
	t->old_bottomRight_y = t->bottomRight_y;
}

static void
MenuTrapezoid_Translate(MenuTrapezoid *t, int delta)
{
	t->bottomRight_x = delta * t->mult_bottomRight_x + t->old_bottomRight_x;
	t->bottomRight_y = delta * t->mult_bottomRight_y + t->old_bottomRight_y;
	t->bottomLeft_x = delta * t->mult_bottomLeft_x + t->old_bottomLeft_x;
	t->bottomLeft_y = delta * t->mult_bottomLeft_y + t->old_bottomLeft_y;
	t->topRight_x = delta * t->mult_topRight_x + t->old_topRight_x;
	t->topRight_y = delta * t->mult_topRight_y + t->old_topRight_y;
	t->topLeft_x = delta * t->mult_topLeft_x + t->old_topLeft_x;
	t->topLeft_y = delta * t->mult_topLeft_y + t->old_topLeft_y;
}

static void
MenuTrapezoid_UpdateMultipliers(MenuTrapezoid *t)
{
	t->mult_bottomRight_x = (t->bottomRight_x - t->old_bottomRight_x) / 255.0f;
	t->mult_bottomRight_y = (t->bottomRight_y - t->old_bottomRight_y) / 255.0f;
	t->mult_bottomLeft_x = (t->bottomLeft_x - t->old_bottomLeft_x) / 255.0f;
	t->mult_bottomLeft_y = (t->bottomLeft_y - t->old_bottomLeft_y) / 255.0f;
	t->mult_topRight_x = (t->topRight_x - t->old_topRight_x) / 255.0f;
	t->mult_topRight_y = (t->topRight_y - t->old_topRight_y) / 255.0f;
	t->mult_topLeft_x = (t->topLeft_x - t->old_topLeft_x) / 255.0f;
	t->mult_topLeft_y = (t->topLeft_y - t->old_topLeft_y) / 255.0f;
}

// Drawing with rects and colours passed by value
static void
FE_DrawSolidRect(CRect r, CRGBA col)
{
	Sprite2d_DrawSolidRect(&r, Sprite_ColourRef(&col.r, &col.g, &col.b, &col.a));
}

static void
FE_Draw2DPolygon(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, CRGBA color)
{
	Sprite2d_Draw2DPolygon(x1, y1, x2, y2, x3, y3, x4, y4, Sprite_ColourRef(&color.r, &color.g, &color.b, &color.a));
}

static void
FE_SpriteDrawRect(Sprite2d *sprite, CRect rect, CRGBA col)
{
	Sprite2d_DrawRect(sprite, &rect, Sprite_ColourRef(&col.r, &col.g, &col.b, &col.a));
}

static void
FE_SpriteDrawXYWH(Sprite2d *sprite, float x, float y, float w, float h, CRGBA col)
{
	Sprite2d_DrawXYWH(sprite, x, y, w, h, Sprite_ColourRef(&col.r, &col.g, &col.b, &col.a));
}
//- rouz edit (Claude)

// Similar story to Hud.cpp:
// Game has colors inlined in code.
// For easier modification we collect them here:
#define LABEL_COLOR RGBA_Make(255, 150, 225, 255)
#define SELECTIONBORDER_COLOR RGBA_Make(25, 130, 70, 255)
#define MENUOPTION_COLOR LABEL_COLOR
#define SELECTEDMENUOPTION_COLOR LABEL_COLOR
#define HEADER_COLOR LABEL_COLOR
#define DARKMENUOPTION_COLOR RGBA_Make(195, 90, 165, 255)
#define SLIDERON_COLOR RGBA_Make(97, 194, 247, 255)
#define SLIDEROFF_COLOR RGBA_Make(27, 89, 130, 255)
#define LIST_BACKGROUND_COLOR RGBA_Make(49, 101, 148, 130)
#define LIST_OPTION_COLOR RGBA_Make(155, 155, 155, 255)
#define RADIO_SELECTOR_COLOR SLIDEROFF_COLOR
#define INACTIVE_RADIO_COLOR RGBA_Make(100, 100, 255, 100)
#define SCROLLBAR_COLOR LABEL_COLOR

#define MAP_MIN_SIZE 162.f
#define MAP_SIZE_TO_ALLOW_X_MOVE 297.f

#define MAX_VISIBLE_LIST_ROW 30
#define SCROLLBAR_MAX_HEIGHT 263.0f // not in end result
#define SCROLLABLE_PAGES

#define hasNativeList(screen) (screen == MENUPAGE_SKIN_SELECT || screen == MENUPAGE_KEYBOARD_CONTROLS)

#ifdef SCROLLABLE_PAGES
#define MAX_VISIBLE_OPTION 12
#define MAX_VISIBLE_OPTION_ON_SCREEN (hasNativeList(FrontEndMenuManager.m_nCurrScreen) ? MAX_VISIBLE_LIST_ROW : MAX_VISIBLE_OPTION)
#define SCREEN_HAS_AUTO_SCROLLBAR (FrontEndMenuManager.m_nTotalListRow > MAX_VISIBLE_OPTION && !hasNativeList(FrontEndMenuManager.m_nCurrScreen))

int GetOptionCount(int screen)
{
	int i = 0;
	for (; i < NUM_MENUROWS && aScreens[screen].m_aEntries[i].m_Action != MENUACTION_NOTHING; i++);
	return i;
}

#define SETUP_SCROLLING(screen) \
		if (!hasNativeList(screen)) { \
			FrontEndMenuManager.m_nTotalListRow = GetOptionCount(screen); \
			if (FrontEndMenuManager.m_nTotalListRow > MAX_VISIBLE_OPTION) { \
				FrontEndMenuManager.m_nSelectedListRow = 0; \
				FrontEndMenuManager.m_nFirstVisibleRowOnList = 0; \
				FrontEndMenuManager.m_nScrollbarTopMargin = 0; \
			} \
		}

#define MINUS_SCROLL_OFFSET - scrollOffset
#else
#define MAX_VISIBLE_OPTION_ON_SCREEN MAX_VISIBLE_LIST_ROW
#define SETUP_SCROLLING(screen)
#define MINUS_SCROLL_OFFSET
#endif

#ifdef TRIANGLE_BACK_BUTTON
#define Pad_GetBackJustUp Pad_GetTriangleJustUp
#define Pad_GetBackJustDown Pad_GetTriangleJustDown
#elif defined(CIRCLE_BACK_BUTTON)
#define Pad_GetBackJustUp Pad_GetCircleJustUp
#define Pad_GetBackJustDown Pad_GetCircleJustDown
#else
#define Pad_GetBackJustUp Pad_GetSquareJustUp
#define Pad_GetBackJustDown Pad_GetSquareJustDown
#endif

#ifdef MAP_ENHANCEMENTS
CVector2D mapCrosshair;
#endif

#ifdef CUTSCENE_BORDERS_SWITCH
bool MenuManager_m_PrefsCutsceneBorders = true;
#endif

bool holdingScrollBar; // *(bool*)0x7039B9; // not original name

CMenuManager FrontEndMenuManager;
MenuTrapezoid menuBg;

MenuTrapezoid menuOptionHighlight;

#ifndef MASTER
bool MenuManager_m_PrefsMarketing = false;
bool MenuManager_m_PrefsDisableTutorials = false;
#endif // !MASTER

#ifdef GAMEPAD_MENU
uint32 TimeToStopPadShaking;
#endif

const char* FrontendFilenames[][2] = {
	{"background", ""},
	{"vc_logo", "vc_logom"},
	{"mouse", "mousea"},
	{"mapTop01", "mapTop01A"},
	{"mapTop02", "mapTop02A"},
	{"mapTop03", "mapTop03A"},
	{"mapMid01", "mapMid01A"},
	{"mapMid02", "mapMid02A"},
	{"mapMid03", "mapMid03A"},
	{"mapBot01", "mapBot01A"},
	{"mapBot02", "mapBot02A"},
	{"mapBot03", "mapBot03A"},
	{"wildstyle", "wildstyleA"},
	{"flash", "flashA"},
	{"kchat", "kchatA"},
	{"fever", "feverA"},
	{"vrock", "vrockA"},
	{"vcpr", "vcprA"},
	{"espantoso", "espantosoA"},
	{"emotion", "emotionA"},
	{"wave103", "wave103A"},
	{"mp3", "mp3A"},
	{"downOff", "buttonA"},
	{"downOn", "buttonA"},
	{"upOff", "buttonA"},
	{"upOn", "buttonA"},
#ifdef GAMEPAD_MENU
	{"fe_controller", "" },
	{"fe_arrows1", "" },
	{"fe_arrows2", "" },
	{"fe_arrows3", "" },
	{"fe_arrows4", "" },
#endif
};

#define MENU_X_RIGHT_ALIGNED(x) SCALE_AND_CENTER_X(DEFAULT_SCREEN_WIDTH - (x))

#ifdef ASPECT_RATIO_SCALE
// All of the defines below replace the StretchX function. Otherwise use SCREEN_SCALE_X.
#define MENU_X_LEFT_ALIGNED(x) SCALE_AND_CENTER_X(x)
#define MENU_X(x) SCREEN_SCALE_X(x)
#define MENU_Y(y) SCREEN_SCALE_Y(y)
#else
#define MENU_X_LEFT_ALIGNED(x) MenuManager_StretchX(x)
#define MENU_X(x) MenuManager_StretchX(x)
#define MENU_Y(y) MenuManager_StretchY(y)
#endif

#ifdef XBOX_MESSAGE_SCREEN
bool MenuManager_m_bDialogOpen = false;
uint32 MenuManager_m_nDialogHideTimer = 0;
uint32 MenuManager_m_nDialogHideTimerPauseMode = 0;
bool MenuManager_m_bSaveWasSuccessful = false;
wchar* MenuManager_m_pDialogText = nil;
#endif

#define SET_FONT_FOR_MENU_HEADER \
	Font_SetRightJustifyOn(); \
	Font_SetFontStyle(FONT_LOCALE(FONT_HEADING)); \
	Font_SetScale(MENU_X(MENUHEADER_WIDTH), MENU_Y(MENUHEADER_HEIGHT)); \
	Font_SetDropShadowPosition(0);

#define SET_FONT_FOR_LIST_ITEM \
	Font_SetRightJustifyOff(); \
	Font_SetScale(MENU_X(LISTITEM_X_SCALE), MENU_Y(LISTITEM_Y_SCALE)); \
	Font_SetFontStyle(FONT_LOCALE(FONT_STANDARD));

#define RESET_FONT_FOR_NEW_PAGE \
	Font_SetBackgroundOff(); \
	Font_SetScale(MENU_X(MENUACTION_SCALE_MULT), MENU_Y(MENUACTION_SCALE_MULT)); \
	Font_SetPropOn(); \
	Font_SetCentreOff(); \
	Font_SetJustifyOn(); \
	Font_SetRightJustifyOff(); \
	Font_SetBackGroundOnlyTextOn(); \
	Font_SetWrapx(MENU_X_RIGHT_ALIGNED(MENU_X_MARGIN)); \
	Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(MENU_X_MARGIN));

// value must be between 0.0-1.0
#define ProcessSlider(value, origY, increaseAction, decreaseAction, hoverEndX, onlyWhenHoveringRow) \
	do { \
		float y = origY MINUS_SCROLL_OFFSET; \
		lastActiveBarX = MenuManager_DisplaySlider(MENU_X_LEFT_ALIGNED(MENUSLIDER_X), MENU_Y(y), MENU_Y(MENUSLIDER_SMALLEST_BAR), MENU_Y(MENUSLIDER_BIGGEST_BAR), MENU_X(MENUSLIDER_UNK), value, MENU_X(3.0f)); \
		if (i != FrontEndMenuManager.m_nCurrOption || !itemsAreSelectable) \
			break; \
		 \
		if (MenuManager_CheckHover(0, lastActiveBarX - MENU_X(3.0f), MENU_Y(y), MENU_Y(MENUSLIDER_BIGGEST_BAR + y))) { \
			FrontEndMenuManager.m_nHoverOption = decreaseAction; \
			break; \
		} \
		if (!MenuManager_CheckHover(MENU_X(3.0f) + lastActiveBarX, hoverEndX, MENU_Y(y), MENU_Y(MENUSLIDER_BIGGEST_BAR + y))) { \
			FrontEndMenuManager.m_nHoverOption = HOVEROPTION_NOT_HOVERING; \
			break; \
		} \
		FrontEndMenuManager.m_nHoverOption = increaseAction; \
		if (FrontEndMenuManager.m_nMousePosX < MENU_X_LEFT_ALIGNED(MENUSLIDER_X)) \
			FrontEndMenuManager.m_nHoverOption = HOVEROPTION_NOT_HOVERING; \
		\
		if (onlyWhenHoveringRow && (FrontEndMenuManager.m_nMousePosY < MENU_Y(y) || FrontEndMenuManager.m_nMousePosY > MENU_Y(MENUSLIDER_BIGGEST_BAR + y))) \
			FrontEndMenuManager.m_nHoverOption = HOVEROPTION_NOT_HOVERING; \
	} while(0)

// --- Functions not in the game/inlined starts

void
MenuManager_ScrollUpListByOne(void)
{
	// Delegate to the C implementation
	MenuList_ScrollUpByOne(&FrontEndMenuManager.m_nSelectedListRow, &FrontEndMenuManager.m_nFirstVisibleRowOnList, &FrontEndMenuManager.m_nScrollbarTopMargin, FrontEndMenuManager.m_nTotalListRow, SCROLLBAR_MAX_HEIGHT);
}

void
MenuManager_ScrollDownListByOne(void)
{
	// Delegate to the C implementation
	MenuList_ScrollDownByOne(&FrontEndMenuManager.m_nSelectedListRow, &FrontEndMenuManager.m_nFirstVisibleRowOnList, &FrontEndMenuManager.m_nScrollbarTopMargin, FrontEndMenuManager.m_nTotalListRow, MAX_VISIBLE_OPTION_ON_SCREEN, SCROLLBAR_MAX_HEIGHT);
}

void
MenuManager_PageUpList(bool playSoundOnSuccess)
{
	// Page in C and play the sound when it asks for it
	if (MenuList_PageUp(&FrontEndMenuManager.m_nSelectedListRow, &FrontEndMenuManager.m_nFirstVisibleRowOnList, &FrontEndMenuManager.m_nScrollbarTopMargin, FrontEndMenuManager.m_nTotalListRow, MAX_VISIBLE_OPTION_ON_SCREEN, SCROLLBAR_MAX_HEIGHT) && playSoundOnSuccess)
		DMAudio_PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);
}

void
MenuManager_PageDownList(bool playSoundOnSuccess)
{
	// Page in C and play the sound when it asks for it
	if (MenuList_PageDown(&FrontEndMenuManager.m_nSelectedListRow, &FrontEndMenuManager.m_nFirstVisibleRowOnList, &FrontEndMenuManager.m_nScrollbarTopMargin, FrontEndMenuManager.m_nTotalListRow, MAX_VISIBLE_OPTION_ON_SCREEN, SCROLLBAR_MAX_HEIGHT) && playSoundOnSuccess)
		DMAudio_PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);
}

#ifdef CUSTOM_FRONTEND_OPTIONS
#define PLUS_LINE_HEIGHT_ON_SCREEN + (aScreens[FrontEndMenuManager.m_nCurrScreen].layout ? aScreens[FrontEndMenuManager.m_nCurrScreen].layout->lineHeight : MENU_DEFAULT_LINE_HEIGHT)
bool ScreenHasOption(int screen, const char* gxtKey)
{
	for (int i = 0; i < NUM_MENUROWS; i++) {
		if (strcmp(gxtKey, aScreens[screen].m_aEntries[i].m_EntryName) == 0)
			return true;
	}
	return false;
}

void
MenuManager_ThingsToDoBeforeLeavingPage(void)
{
	if ((FrontEndMenuManager.m_nCurrScreen == MENUPAGE_SKIN_SELECT) && strcmp(FrontEndMenuManager.m_aSkinName, FrontEndMenuManager.m_PrefsSkinFile) != 0) {
		PlayerInfo_SetPlayerSkin(&World_Players[0], FrontEndMenuManager.m_PrefsSkinFile);

	} else if (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_SOUND_SETTINGS) {
		if (FrontEndMenuManager.m_nPrefsAudio3DProviderIndex != NO_AUDIO_PROVIDER)
			FrontEndMenuManager.m_nPrefsAudio3DProviderIndex = DMAudio_GetCurrent3DProviderIndex();

		DMAudio_StopFrontEndTrack();
		OutputDebugString("FRONTEND AUDIO TRACK STOPPED");

	} else if (ScreenHasOption(FrontEndMenuManager.m_nCurrScreen, "FED_RES")) {
		FrontEndMenuManager.m_nDisplayVideoMode = FrontEndMenuManager.m_nPrefsVideoMode;
	}

	if (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_SKIN_SELECT) {
		PlayerSkin_EndFrontendSkinEdit(); // rouz edit (ChatGPT)
	}

#ifdef SCROLLABLE_PAGES
	if (SCREEN_HAS_AUTO_SCROLLBAR) {
		FrontEndMenuManager.m_nSelectedListRow = 0;
		FrontEndMenuManager.m_nFirstVisibleRowOnList = 0;
		FrontEndMenuManager.m_nScrollbarTopMargin = 0;
	}
#endif

	struct CMenuEntry *option = &aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption];

	if (option->m_Action == MENUACTION_CFO_DYNAMIC)
		if(option->m_CFODynamic->buttonPressFunc)
			option->m_CFODynamic->buttonPressFunc(FEOPTION_ACTION_FOCUSLOSS);

	if (option->m_Action == MENUACTION_CFO_SELECT && option->m_CFOSelect->onlyApplyOnEnter && option->m_CFOSelect->lastSavedValue != option->m_CFOSelect->displayedValue)
		option->m_CFOSelect->displayedValue = *(int8*)option->m_CFO->value = option->m_CFOSelect->lastSavedValue;

	if (aScreens[FrontEndMenuManager.m_nCurrScreen].returnPrevPageFunc) {
		aScreens[FrontEndMenuManager.m_nCurrScreen].returnPrevPageFunc();
	}
}

int8
MenuManager_GetPreviousPageOption(void)
{
	int8 prevPage = !FrontEndMenuManager.m_bGameNotLoaded ? aScreens[FrontEndMenuManager.m_nCurrScreen].m_PreviousPage :
		(FrontEndMenuManager.m_nCurrScreen == MENUPAGE_NEW_GAME || FrontEndMenuManager.m_nCurrScreen == MENUPAGE_OPTIONS || FrontEndMenuManager.m_nCurrScreen == MENUPAGE_EXIT ? MENUPAGE_START_MENU : aScreens[FrontEndMenuManager.m_nCurrScreen].m_PreviousPage);

	if (prevPage == -1) // Game also does same
		return 0;
#ifdef START_FROM_LAST_SAVE
	prevPage = prevPage == MENUPAGE_NONE ? (!FrontEndMenuManager.m_bGameNotLoaded ? MENUPAGE_PAUSE_MENU : (b_SavesExist ? MENUPAGE_START_MENU_RESUME : MENUPAGE_START_MENU)) : prevPage;
#else
	prevPage = prevPage == MENUPAGE_NONE ? (!FrontEndMenuManager.m_bGameNotLoaded ? MENUPAGE_PAUSE_MENU : MENUPAGE_START_MENU) : prevPage;
#endif
	for (int i = 0; i < NUM_MENUROWS; i++) {
		if (aScreens[prevPage].m_aEntries[i].m_Action >= MENUACTION_NOTHING) { // CFO check
			if (aScreens[prevPage].m_aEntries[i].m_TargetMenu == FrontEndMenuManager.m_nCurrScreen) {
				return i;
			}
		}
	}
	
	// This shouldn't happen
	return 0;
}

#else
#define PLUS_LINE_HEIGHT_ON_SCREEN + MENU_DEFAULT_LINE_HEIGHT
void
MenuManager_ThingsToDoBeforeLeavingPage(void)
{
	switch (FrontEndMenuManager.m_nCurrScreen) {
		case MENUPAGE_SOUND_SETTINGS:
			if (FrontEndMenuManager.m_nPrefsAudio3DProviderIndex != NO_AUDIO_PROVIDER)
				FrontEndMenuManager.m_nPrefsAudio3DProviderIndex = DMAudio_GetCurrent3DProviderIndex();

			DMAudio_StopFrontEndTrack();
			OutputDebugString("FRONTEND AUDIO TRACK STOPPED");
			break;
		case MENUPAGE_DISPLAY_SETTINGS:
			FrontEndMenuManager.m_nDisplayVideoMode = FrontEndMenuManager.m_nPrefsVideoMode;
			break;
		case MENUPAGE_SKIN_SELECT:
			if (strcmp(FrontEndMenuManager.m_aSkinName, FrontEndMenuManager.m_PrefsSkinFile) != 0)
				PlayerInfo_SetPlayerSkin(&World_Players[0], FrontEndMenuManager.m_PrefsSkinFile);

			PlayerSkin_EndFrontendSkinEdit(); // rouz edit (ChatGPT)
			break;
	}

#ifdef SCROLLABLE_PAGES
	if (SCREEN_HAS_AUTO_SCROLLBAR) {
		FrontEndMenuManager.m_nSelectedListRow = 0;
		FrontEndMenuManager.m_nFirstVisibleRowOnList = 0;
		FrontEndMenuManager.m_nScrollbarTopMargin = 0;
	}
#endif
}

int8
MenuManager_GetPreviousPageOption(void)
{
	return (!FrontEndMenuManager.m_bGameNotLoaded ? aScreens[FrontEndMenuManager.m_nCurrScreen].m_ParentEntry :
		(FrontEndMenuManager.m_nCurrScreen == MENUPAGE_NEW_GAME ? 0 : (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_OPTIONS ? 1 : (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_EXIT ? 2 : aScreens[FrontEndMenuManager.m_nCurrScreen].m_ParentEntry))));
}
#endif

// ------ Functions not in the game/inlined ends

bool DoRWStuffStartOfFrame(int16 TopRed, int16 TopGreen, int16 TopBlue, int16 BottomRed, int16 BottomGreen, int16 BottomBlue, int16 Alpha);
void DoRWStuffEndOfFrame(void);

void
MenuManager_SwitchToNewScreen(int8 screen)
{
	FrontEndMenuManager.bMenuChangeOngoing = true;
	DoRWStuffStartOfFrame(0, 0, 0, 0, 0, 0, 255);
	MenuManager_DrawBackground(true);
	DoRWStuffEndOfFrame();
	DoRWStuffStartOfFrame(0, 0, 0, 0, 0, 0, 255);
	MenuManager_DrawBackground(true);
	DoRWStuffEndOfFrame();
	FrontEndMenuManager.m_nPrevScreen = FrontEndMenuManager.m_nCurrScreen;
	FrontEndMenuManager.m_ShowEmptyBindingError = false;
	MenuManager_ResetHelperText();

	MenuManager_ThingsToDoBeforeLeavingPage();

	if (screen == -2) {
		int oldScreen = aScreens[FrontEndMenuManager.m_nCurrScreen].m_PreviousPage;
		int oldOption = MenuManager_GetPreviousPageOption();

		FrontEndMenuManager.m_nCurrOption = oldOption;
		FrontEndMenuManager.m_nCurrScreen = oldScreen;
	} else if (screen == 0) {
		FrontEndMenuManager.m_nCurrScreen = aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_TargetMenu;
		FrontEndMenuManager.m_nCurrOption = 0;
	} else {
		FrontEndMenuManager.m_nCurrOption = 0;
		FrontEndMenuManager.m_nCurrScreen = screen;
	}
	SETUP_SCROLLING(FrontEndMenuManager.m_nCurrScreen)
	
	if (hasNativeList(FrontEndMenuManager.m_nPrevScreen))
		FrontEndMenuManager.m_nTotalListRow = 0;

	if (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_CHOOSE_SAVE_SLOT)
		FrontEndMenuManager.m_nCurrOption = 8;
	FrontEndMenuManager.m_nMenuFadeAlpha = 0;
	FrontEndMenuManager.m_nOptionHighlightTransitionBlend = 0;
	FrontEndMenuManager.m_LastScreenSwitch = Timer_GetTimeInMillisecondsPauseMode();
}
void
MenuManager_Construct(void)
{
    // Initialize embedded C sprites before the original parent constructor body
    Sprite2d_InitArray(FrontEndMenuManager.m_aFrontEndSprites,sizeof(FrontEndMenuManager.m_aFrontEndSprites)/sizeof(FrontEndMenuManager.m_aFrontEndSprites[0]));

	FrontEndMenuManager.m_StatsScrollSpeed = 150.0f;
	FrontEndMenuManager.m_StatsScrollDirection = 1;
	FrontEndMenuManager.m_PrefsSfxVolume = 49;
	FrontEndMenuManager.m_PrefsMusicVolume = 49;
	FrontEndMenuManager.m_PrefsRadioStation = 0;
	FrontEndMenuManager.m_PrefsStereoMono = 1;
	FrontEndMenuManager.m_PrefsBrightness = 256;
	FrontEndMenuManager.m_PrefsLOD = Renderer_ms_lodDistScale;
	FrontEndMenuManager.m_KeyPressedCode = -1;
	FrontEndMenuManager.m_bFrontEnd_ReloadObrTxtGxt = false;
	FrontEndMenuManager.m_PrefsMP3BoostVolume = 0;
	FrontEndMenuManager.m_PrefsShowSubtitles = 0;
	FrontEndMenuManager.m_PrefsShowLegends = 1;
#ifdef ASPECT_RATIO_SCALE
	FrontEndMenuManager.m_PrefsUseWideScreen = AR_AUTO;
#else
	FrontEndMenuManager.m_PrefsUseWideScreen = 0;
#endif
	FrontEndMenuManager.m_PrefsVsync = 0;
	FrontEndMenuManager.m_PrefsVsyncDisp = 1;
	FrontEndMenuManager.m_PrefsFrameLimiter = 1;
	FrontEndMenuManager.m_PrefsLanguage = 0;
	FrontEndMenuManager.field_54 = 0;
	FrontEndMenuManager.m_PrefsAllowNastyGame = 1;
	FrontEndMenuManager.m_PrefsSpeakers = 0;
	FrontEndMenuManager.field_8 = 0;
	FrontEndMenuManager.m_PrefsUseVibration = 0;
	FrontEndMenuManager.m_PrefsShowHud = 1;
	FrontEndMenuManager.m_PrefsRadarMode = 0;
	FrontEndMenuManager.m_DisplayControllerOnFoot = false;
	FrontEndMenuManager.m_bShutDownFrontEndRequested = false;
	FrontEndMenuManager.m_bStartUpFrontEndRequested = false;
	FrontEndMenuManager.pEditString = nil;
	FrontEndMenuManager.pControlEdit = nil;
	FrontEndMenuManager.DisplayComboButtonErrMsg = false;
	FrontEndMenuManager.m_PrefsDMA = 1;
	FrontEndMenuManager.OS_Language = LANG_ENGLISH;
	FrontEndMenuManager.m_ControlMethod = CONTROL_STANDARD;
#ifdef PC_PLAYER_CONTROLS
	Camera_m_bUseMouse3rdPerson = true;
#else
	Camera_m_bUseMouse3rdPerson = false;
#endif
	FrontEndMenuManager.m_lastWorking3DAudioProvider = 0;
	FrontEndMenuManager.m_nFirstVisibleRowOnList = 0;
	FrontEndMenuManager.m_nScrollbarTopMargin = 0.0f;
	FrontEndMenuManager.m_nSelectedListRow = 0;
	FrontEndMenuManager.m_nSkinsTotal = 0;
	FrontEndMenuManager.m_nPrefsAudio3DProviderIndex = AUDIO_PROVIDER_NOT_DETERMINED;
	FrontEndMenuManager.m_bGameNotLoaded = true;
	FrontEndMenuManager.m_nMousePosX = FrontEndMenuManager.m_nMouseTempPosX;
	FrontEndMenuManager.m_nMousePosY = FrontEndMenuManager.m_nMouseTempPosY;
	FrontEndMenuManager.m_nMouseOldPosX = FrontEndMenuManager.m_nMousePosX;
	FrontEndMenuManager.m_nMouseOldPosY = FrontEndMenuManager.m_nMousePosY;
	FrontEndMenuManager.m_bShowMouse = true;
	FrontEndMenuManager.m_nHoverOption = HOVEROPTION_NOT_HOVERING;

	DMAudio_SetMP3BoostVolume(FrontEndMenuManager.m_PrefsMP3BoostVolume);
	FrontEndMenuManager.m_bMenuActive = false;
	FrontEndMenuManager.m_bActivateSaveMenu = false;
	FrontEndMenuManager.m_bWantToLoad = false;
	FrontEndMenuManager.m_nMenuFadeAlpha = 0;
	FrontEndMenuManager.m_OnlySaveMenu = false;
	FrontEndMenuManager.m_fMapSize = MENU_Y(162.0f); // Y because of HOR+
	FrontEndMenuManager.m_fMapCenterX = MENU_X_LEFT_ALIGNED(320.0f);
	FrontEndMenuManager.m_fMapCenterY = MENU_Y(225.0f);
	DMAudio_SetMusicMasterVolume(FrontEndMenuManager.m_PrefsMusicVolume);
	DMAudio_SetEffectsMasterVolume(FrontEndMenuManager.m_PrefsSfxVolume);

#ifdef NO_ISLAND_LOADING
	FrontEndMenuManager.m_PrefsIslandLoading = ISLAND_LOADING_LOW;
#endif

#ifdef GAMEPAD_MENU
#ifdef __SWITCH__
	FrontEndMenuManager.m_PrefsControllerType = CONTROLLER_NINTENDO_SWITCH;
#else
	FrontEndMenuManager.m_PrefsControllerType = CONTROLLER_XBOXONE;
#endif
#endif

#ifdef MISSION_REPLAY
	FrontEndMenuManager.m_bAttemptingMissionRetry = false;
#endif

	// Set the random background trapezoid, done at static init in the C++ version
	MenuTrapezoid_Init(&menuBg, General_GetRandomNumber() % 40 + 65, General_GetRandomNumber() % 40 + 21,
		General_GetRandomNumber() % 40 + 568, General_GetRandomNumber() % 40 + 44,
		General_GetRandomNumber() % 40 + 36, General_GetRandomNumber() % 40 + 352,
		General_GetRandomNumber() % 40 + 593, General_GetRandomNumber() % 40 + 312); // rouz edit (Claude)
}

void
MenuManager_SetFrontEndRenderStates(void)
{
	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);
	RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
}

void
MenuManager_Initialise(void)
{
	DoRWStuffStartOfFrame(0, 0, 0, 0, 0, 0, 255);
	DoRWStuffEndOfFrame();
	FrontEndMenuManager.m_AllowNavigation = false;
	FrontEndMenuManager.m_firstStartCounter = -50; // to start from black
	FrontEndMenuManager.m_nMenuFadeAlpha = 0;
	FrontEndMenuManager.m_nCurrOption = 0;
	FrontEndMenuManager.m_nOptionHighlightTransitionBlend = 0;
	MenuManager_CentreMousePointer();
#ifdef GTA_HANDHELD
	FrontEndMenuManager.m_bShowMouse = false;
#else
	FrontEndMenuManager.m_bShowMouse = true;
#endif
	FrontEndMenuManager.m_fMapSize = MENU_Y(162.0f); // Y because of HOR+
	FrontEndMenuManager.m_fMapCenterX = MENU_X_LEFT_ALIGNED(320.0f);
	FrontEndMenuManager.m_fMapCenterY = MENU_Y(225.0f);
	Pad_StopPadsShaking();
#ifdef MISSION_REPLAY
	if (!FrontEndMenuManager.m_OnlySaveMenu) {
		if (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_MISSION_RETRY && FrontEndMenuManager.m_bAttemptingMissionRetry)
			FrontEndMenuManager.m_bAttemptingMissionRetry = false;
		else
			FrontEndMenuManager.m_nCurrScreen = MENUPAGE_NONE;
	}
#else
	if (!FrontEndMenuManager.m_OnlySaveMenu)
		FrontEndMenuManager.m_nCurrScreen = MENUPAGE_NONE;
#endif

	DMAudio_ChangeMusicMode(MUSICMODE_FRONTEND);
	DMAudio_PlayFrontEndSound(SOUND_FRONTEND_MENU_STARTING, 0);
	DMAudio_Service();
	DMAudio_SetMusicMasterVolume(FrontEndMenuManager.m_PrefsMusicVolume);
	DMAudio_SetEffectsMasterVolume(FrontEndMenuManager.m_PrefsSfxVolume);
#ifdef FIX_BUGS
	static bool firstTime = true;
	if (firstTime) {
		DMAudio_SetRadioInCar(FrontEndMenuManager.m_PrefsRadioStation);
		firstTime = false;
	} else
#endif
	FrontEndMenuManager.m_PrefsRadioStation = DMAudio_GetRadioInCar();

	DMAudio_SetMP3BoostVolume(FrontEndMenuManager.m_PrefsMP3BoostVolume);
	if (DMAudio_IsMP3RadioChannelAvailable()) {
		if (FrontEndMenuManager.m_PrefsRadioStation < WILDSTYLE || FrontEndMenuManager.m_PrefsRadioStation > USERTRACK)
			FrontEndMenuManager.m_PrefsRadioStation = General_GetRandomNumber() % (USERTRACK + 1);
	} else if (FrontEndMenuManager.m_PrefsRadioStation < WILDSTYLE || FrontEndMenuManager.m_PrefsRadioStation > WAVE)
		FrontEndMenuManager.m_PrefsRadioStation = General_GetRandomNumber() % (WAVE + 1);

	FileMgr_SetDir("");
	//CFileMgr::SetDir("");
	PcSave_PopulateSlotInfo(&PcSaveHelper);
	Timer_StartUserPause();
}

void
MenuManager_CentreMousePointer(void)
{
	if (SCREEN_WIDTH * 0.5f != 0.0f && 0.0f != SCREEN_HEIGHT * 0.5f) {
#if defined RW_D3D9 || defined RWLIBS
		POINT Point;
		Point.x = SCREEN_WIDTH / 2;
		Point.y = SCREEN_HEIGHT / 2;
		ClientToScreen(PSGLOBAL(window), &Point);
		SetCursorPos(Point.x, Point.y);
#elif defined RW_GL3
		glfwSetCursorPos(PSGLOBAL(window), SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);
#endif

		PSGLOBAL(lastMousePos.x) = SCREEN_WIDTH / 2;
		PSGLOBAL(lastMousePos.y) = SCREEN_HEIGHT / 2;
	}
}

void
MenuManager_CheckCodesForControls(int typeOfControl)
{
	FrontEndMenuManager.DisplayComboButtonErrMsg = false;
	bool invalidKey = false;
	bool escPressed = false;
	eControllerType typeToSave;
	// GetStartOptionsCntrlConfigScreens();
	e_ControllerAction action = (e_ControllerAction) FrontEndMenuManager.m_CurrCntrlAction;

	if (typeOfControl == KEYBOARD) {
		if (*FrontEndMenuManager.pControlEdit == rsESC) {
			escPressed = true;
		} else if (*FrontEndMenuManager.pControlEdit != rsF1 && *FrontEndMenuManager.pControlEdit != rsF2 && *FrontEndMenuManager.pControlEdit != rsF3 && *FrontEndMenuManager.pControlEdit != rsF9 &&
			*FrontEndMenuManager.pControlEdit != rsLWIN && *FrontEndMenuManager.pControlEdit != rsRWIN && *FrontEndMenuManager.pControlEdit != rsRALT) {
			typeToSave = KEYBOARD;
			if (Input_GetControllerKeyAssociatedWithAction(ControlsManager.m_aSettings, action, KEYBOARD) != rsNULL && // rouz edit (ChatGPT)
				*FrontEndMenuManager.pControlEdit != Input_GetControllerKeyAssociatedWithAction(ControlsManager.m_aSettings, action, KEYBOARD)) { // rouz edit (ChatGPT)
				typeToSave = OPTIONAL_EXTRA;
			}
		} else {
			invalidKey = true;
		}
	} else if (typeOfControl == MOUSE) {
		typeToSave = MOUSE;
	} else if (typeOfControl == JOYSTICK) {
		typeToSave = JOYSTICK;
		if (ControllerConfig_GetIsActionAButtonCombo(&ControlsManager, action))
			FrontEndMenuManager.DisplayComboButtonErrMsg = true;
	}

#ifdef FIX_BUGS
	if(!escPressed && !invalidKey)
#endif
		Input_ClearSettingsAssociatedWithAction(ControlsManager.m_aSettings, action, typeToSave); // rouz edit (ChatGPT)

	if (!FrontEndMenuManager.DisplayComboButtonErrMsg && !escPressed && !invalidKey) {
		if (typeOfControl == KEYBOARD) {
			ControllerConfig_DeleteMatchingActionInitiators(&ControlsManager, action, *FrontEndMenuManager.pControlEdit, KEYBOARD);
			ControllerConfig_DeleteMatchingActionInitiators(&ControlsManager, action, *FrontEndMenuManager.pControlEdit, OPTIONAL_EXTRA);
		} else if (typeOfControl == MOUSE) {
			ControllerConfig_DeleteMatchingActionInitiators(&ControlsManager, action, FrontEndMenuManager.MouseButtonJustClicked, MOUSE);
		} else if (typeOfControl == JOYSTICK) {
			ControllerConfig_DeleteMatchingActionInitiators(&ControlsManager, action, FrontEndMenuManager.JoyButtonJustClicked, JOYSTICK);
		}

		if (typeOfControl == KEYBOARD) {
			Input_SetControllerKeyAssociatedWithAction(ControlsManager.m_aSettings, action, *FrontEndMenuManager.pControlEdit, typeToSave); // rouz edit (ChatGPT)
		} else if (typeOfControl == MOUSE) {
			Input_SetControllerKeyAssociatedWithAction(ControlsManager.m_aSettings, action, FrontEndMenuManager.MouseButtonJustClicked, typeToSave); // rouz edit (ChatGPT)
		} else if (typeOfControl == JOYSTICK) {
			Input_SetControllerKeyAssociatedWithAction(ControlsManager.m_aSettings, action, FrontEndMenuManager.JoyButtonJustClicked, typeToSave); // rouz edit (ChatGPT)
		}
		FrontEndMenuManager.pControlEdit = nil;
		FrontEndMenuManager.m_bWaitingForNewKeyBind = false;
		FrontEndMenuManager.m_KeyPressedCode = -1;
		FrontEndMenuManager.m_bStartWaitingForKeyBind = false;
#ifdef LOAD_INI_SETTINGS
		SaveINIControllerSettings();
#else
		MenuManager_SaveSettings();
#endif
	}
}

bool
MenuManager_CheckHover(int x1, int x2, int y1, int y2)
{
	return FrontEndMenuManager.m_nMousePosX > x1 && FrontEndMenuManager.m_nMousePosX < x2 &&
	       FrontEndMenuManager.m_nMousePosY > y1 && FrontEndMenuManager.m_nMousePosY < y2;
}

void
MenuManager_CheckSliderMovement(int value)
{
	switch (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action) {
	case MENUACTION_BRIGHTNESS:
#ifdef FIX_BUGS
		// Delegate the slider step to the C implementation
		FrontEndMenuManager.m_PrefsBrightness = MenuLogic_SliderBrightness(FrontEndMenuManager.m_PrefsBrightness, value, MENUSLIDER_LOGICAL_BARS);
#else
		FrontEndMenuManager.m_PrefsBrightness += value * 24.19f;
		FrontEndMenuManager.m_PrefsBrightness = Clamp(FrontEndMenuManager.m_PrefsBrightness, 0, 384);
#endif
		break;
	case MENUACTION_DRAWDIST:
		// Delegate the slider step to the C implementation
		FrontEndMenuManager.m_PrefsLOD = MenuLogic_SliderLOD(FrontEndMenuManager.m_PrefsLOD, value, MENUSLIDER_LOGICAL_BARS);
		Renderer_ms_lodDistScale = FrontEndMenuManager.m_PrefsLOD;
		break;

	// I wonder the idea behind clamping those max to 65
	case MENUACTION_MUSICVOLUME:
		if (FrontEndMenuManager.m_nPrefsAudio3DProviderIndex != NO_AUDIO_PROVIDER) {
			// Delegate the slider step to the C implementation
			FrontEndMenuManager.m_PrefsMusicVolume = MenuLogic_SliderVolume(FrontEndMenuManager.m_PrefsMusicVolume, value, MENUSLIDER_LOGICAL_BARS);
			DMAudio_SetMusicMasterVolume(FrontEndMenuManager.m_PrefsMusicVolume);
		}
		break;
	case MENUACTION_SFXVOLUME:
		if (FrontEndMenuManager.m_nPrefsAudio3DProviderIndex != NO_AUDIO_PROVIDER) {
			// Delegate the slider step to the C implementation
			FrontEndMenuManager.m_PrefsSfxVolume = MenuLogic_SliderVolume(FrontEndMenuManager.m_PrefsSfxVolume, value, MENUSLIDER_LOGICAL_BARS);
			DMAudio_SetEffectsMasterVolume(FrontEndMenuManager.m_PrefsSfxVolume);
		}
		break;
	case MENUACTION_MP3VOLUMEBOOST:
		if (FrontEndMenuManager.m_nPrefsAudio3DProviderIndex != NO_AUDIO_PROVIDER) {
			if (DMAudio_IsMP3RadioChannelAvailable()) {
				// Delegate the slider step to the C implementation
				FrontEndMenuManager.m_PrefsMP3BoostVolume = MenuLogic_SliderVolume(FrontEndMenuManager.m_PrefsMP3BoostVolume, value, MENUSLIDER_LOGICAL_BARS);
				DMAudio_SetMP3BoostVolume(FrontEndMenuManager.m_PrefsMP3BoostVolume);
			}
		}
		break;
	case MENUACTION_MOUSESENS:
		// Delegate the slider step to the C implementation
		Camera_m_fMouseAccelHorzntl = MenuLogic_SliderMouseSens(Camera_m_fMouseAccelHorzntl, value);
#ifdef FIX_BUGS
		Camera_m_fMouseAccelVertical = Camera_m_fMouseAccelHorzntl + 0.0005f;
#endif
		break;
#ifdef CUSTOM_FRONTEND_OPTIONS
	case MENUACTION_CFO_SLIDER:
	{
		struct CMenuEntry *option = &aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption];
		float oldValue = *(float*)option->m_CFOSlider->value;
		*(float*)option->m_CFOSlider->value += value * ((option->m_CFOSlider->max - option->m_CFOSlider->min) / MENUSLIDER_LOGICAL_BARS);
		*(float*)option->m_CFOSlider->value = Clamp(*(float*)option->m_CFOSlider->value, option->m_CFOSlider->min, option->m_CFOSlider->max);

		if (*(float*)option->m_CFOSlider->value != oldValue && option->m_CFOSlider->changeFunc)
			option->m_CFOSlider->changeFunc(oldValue, *(float*)option->m_CFOSlider->value);

		break;
	}
#endif
	default:
		return;
	}
	MenuManager_SaveSettings();
}

void
MenuManager_DisplayHelperText(char *text)
{
	if (FrontEndMenuManager.m_nMenuFadeAlpha != 255)
		return;

	// there was a unused static bool
	static uint32 LastFlash = 0;
	int32 alpha = 255;

	Font_SetRightJustifyOn();
	Font_SetScale(SCREEN_SCALE_X(SMALLESTTEXT_X_SCALE), SCREEN_SCALE_Y(SMALLESTTEXT_Y_SCALE));
	Font_SetFontStyle(FONT_LOCALE(FONT_STANDARD));
	Font_SetDropShadowPosition(0);

	// We're using SCREEN_STRETCH_FROM_RIGHT, because we also stretch black borders
	if (text) {
		Font_SetColor(RGBA_Make(255, 255, 255, 255));
		Font_PrintString(SCREEN_STRETCH_FROM_RIGHT(HELPER_TEXT_RIGHT_MARGIN), SCREEN_SCALE_FROM_BOTTOM(HELPER_TEXT_BOTTOM_MARGIN), Text_Get(&TheText,text));
		return;
	}

	if (FrontEndMenuManager.m_nHelperTextMsgId != 0 && FrontEndMenuManager.m_nHelperTextMsgId != 1) {
		if (Timer_GetTimeInMillisecondsPauseMode() - LastFlash > 10) {
			LastFlash = Timer_GetTimeInMillisecondsPauseMode();
			FrontEndMenuManager.m_nHelperTextAlpha -= 2;
		}

		if (FrontEndMenuManager.m_nHelperTextAlpha < 1)
			MenuManager_ResetHelperText();

		alpha = FrontEndMenuManager.m_nHelperTextAlpha > 255 ? 255 : FrontEndMenuManager.m_nHelperTextAlpha;
	}

	Font_SetColor(RGBA_Make(255, 255, 255, alpha));
	// TODO: name this cases?
	switch (FrontEndMenuManager.m_nHelperTextMsgId) {
		case 1:
			Font_PrintString(SCREEN_STRETCH_FROM_RIGHT(HELPER_TEXT_RIGHT_MARGIN), SCREEN_SCALE_FROM_BOTTOM(HELPER_TEXT_BOTTOM_MARGIN), Text_Get(&TheText,"FET_APP"));
			break;
		case 2:
			Font_PrintString(SCREEN_STRETCH_FROM_RIGHT(HELPER_TEXT_RIGHT_MARGIN), SCREEN_SCALE_FROM_BOTTOM(HELPER_TEXT_BOTTOM_MARGIN), Text_Get(&TheText,"FET_HRD"));
			break;
		case 3:
			Font_PrintString(SCREEN_STRETCH_FROM_RIGHT(HELPER_TEXT_RIGHT_MARGIN), SCREEN_SCALE_FROM_BOTTOM(HELPER_TEXT_BOTTOM_MARGIN), Text_Get(&TheText,"FET_RSO"));
			break;
		case 4:
			Font_PrintString(SCREEN_STRETCH_FROM_RIGHT(HELPER_TEXT_RIGHT_MARGIN), SCREEN_SCALE_FROM_BOTTOM(HELPER_TEXT_BOTTOM_MARGIN), Text_Get(&TheText,"FET_STS"));
			break;
		case 5:
			Font_PrintString(SCREEN_STRETCH_FROM_RIGHT(HELPER_TEXT_RIGHT_MARGIN), SCREEN_SCALE_FROM_BOTTOM(HELPER_TEXT_BOTTOM_MARGIN), Text_Get(&TheText,"FET_RSC"));
			break;
		default:
			if (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action == MENUACTION_NO)
				return;

			if (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action == MENUACTION_MUSICVOLUME ||
				aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action == MENUACTION_SFXVOLUME) {

				Font_PrintString(SCREEN_STRETCH_FROM_RIGHT(HELPER_TEXT_RIGHT_MARGIN), SCREEN_SCALE_FROM_BOTTOM(HELPER_TEXT_BOTTOM_MARGIN),
					FrontEndMenuManager.m_nPrefsAudio3DProviderIndex == NO_AUDIO_PROVIDER ? Text_Get(&TheText,"FEH_NA") : Text_Get(&TheText,"FET_MIG"));
				return;
			}

			if (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action == MENUACTION_KEYBOARDCTRLS)
				return;

			if (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action == MENUACTION_SCREENRES) {
				Font_PrintString(SCREEN_STRETCH_FROM_RIGHT(HELPER_TEXT_RIGHT_MARGIN), SCREEN_SCALE_FROM_BOTTOM(HELPER_TEXT_BOTTOM_MARGIN),
					FrontEndMenuManager.m_bGameNotLoaded ? Text_Get(&TheText,"FET_MIG") : Text_Get(&TheText,"FEH_NA"));
				return;
			}

			if (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action == MENUACTION_AUDIOHW ||
				aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action == MENUACTION_SPEAKERCONF) {

				Font_PrintString(SCREEN_STRETCH_FROM_RIGHT(HELPER_TEXT_RIGHT_MARGIN), SCREEN_SCALE_FROM_BOTTOM(HELPER_TEXT_BOTTOM_MARGIN),
					FrontEndMenuManager.m_nPrefsAudio3DProviderIndex == NO_AUDIO_PROVIDER ? Text_Get(&TheText,"FEH_NA") : Text_Get(&TheText,"FET_MIG"));
				return;
			}

			if (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action == MENUACTION_RESTOREDEF)
				return;

			if (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action == MENUACTION_MP3VOLUMEBOOST) {
				Font_PrintString(SCREEN_STRETCH_FROM_RIGHT(HELPER_TEXT_RIGHT_MARGIN), SCREEN_SCALE_FROM_BOTTOM(HELPER_TEXT_BOTTOM_MARGIN),
					FrontEndMenuManager.m_nPrefsAudio3DProviderIndex == NO_AUDIO_PROVIDER ? Text_Get(&TheText,"FEH_NA") : Text_Get(&TheText,"FET_MIG"));
				return;
			}

			Font_PrintString(SCREEN_STRETCH_FROM_RIGHT(HELPER_TEXT_RIGHT_MARGIN), SCREEN_SCALE_FROM_BOTTOM(HELPER_TEXT_BOTTOM_MARGIN),
				FrontEndMenuManager.m_nCurrScreen != MENUPAGE_STATS ? Text_Get(&TheText,"FET_MIG") : Text_Get(&TheText,"FEH_SSA"));

			break;
	}
}

int
MenuManager_DisplaySlider(float x, float y, float mostLeftBarSize, float mostRightBarSize, float rectSize, float progress, float spacing)
{
	CRGBA color;
	float maxBarHeight;

	int lastActiveBarX = 0;
	float curBarX = 0.0f;
	for (int i = 0; i < MENUSLIDER_BARS; i++) {
		curBarX = i * rectSize/MENUSLIDER_BARS + x;

		if (i / (float)MENUSLIDER_BARS + 1 / (MENUSLIDER_BARS * 2.f) < progress) {
			color = RGBA_Make(SLIDERON_COLOR.r, SLIDERON_COLOR.g, SLIDERON_COLOR.b, MenuManager_FadeIn(255));
			lastActiveBarX = curBarX;
		} else
			color = RGBA_Make(SLIDEROFF_COLOR.r, SLIDEROFF_COLOR.g, SLIDEROFF_COLOR.b, MenuManager_FadeIn(255));

		maxBarHeight = Max(mostLeftBarSize, mostRightBarSize);

		float curBarFreeSpace = ((MENUSLIDER_BARS - i) * mostLeftBarSize + i * mostRightBarSize) / (float)MENUSLIDER_BARS;
		float left = curBarX;
		float top = y + maxBarHeight - curBarFreeSpace;
		float right = spacing + curBarX;
		float bottom = y + maxBarHeight;
		float shadowOffset = SCREEN_SCALE_X(2.0f);
		FE_DrawSolidRect(Rect_Make(left + shadowOffset, top + shadowOffset, right + shadowOffset, bottom + shadowOffset), RGBA_Make(0, 0, 0, MenuManager_FadeIn(200))); // Shadow
		FE_DrawSolidRect(Rect_Make(left, top, right, bottom), color);
	}
	return lastActiveBarX;
}

void
MenuManager_DoSettingsBeforeStartingAGame(void)
{
#ifdef LEGACY_MENU_OPTIONS
	if (FrontEndMenuManager.m_PrefsVsyncDisp != FrontEndMenuManager.m_PrefsVsync)
		FrontEndMenuManager.m_PrefsVsync = FrontEndMenuManager.m_PrefsVsyncDisp;
#endif
	DMAudio_DestroyAllGameCreatedEntities();
	DMAudio_Service();
	FrontEndMenuManager.m_bShutDownFrontEndRequested = true;
	FrontEndMenuManager.m_bWantToRestart = true;
	DMAudio_SetEffectsFadeVol(0);
	DMAudio_SetMusicFadeVol(0);
	for (int i = 0; i < NUM_RADIOS; i++)
		MusicSavedData_FavoriteRadioStationList[i] = 0.0f;

	MenuManager_SwitchMenuOnAndOff();
	DMAudio_ResetTimers((*Timer_GetTimeInMilliseconds()));
}

void
MenuManager_DrawStandardMenus(bool activeScreen)
{
	float nextYToUse = 0.0f; // III leftover, set but unused in VC
	bool itemsAreSelectable = true;
	Font_SetBackgroundOff();
	Font_SetPropOn();
	Font_SetCentreOff();
	Font_SetJustifyOn();
	Font_SetBackGroundOnlyTextOff();

#ifdef CUSTOM_FRONTEND_OPTIONS
	const int xMargin = aScreens[FrontEndMenuManager.m_nCurrScreen].layout && aScreens[FrontEndMenuManager.m_nCurrScreen].layout->xMargin != 0 ? aScreens[FrontEndMenuManager.m_nCurrScreen].layout->xMargin : MENU_X_MARGIN;
#else
	const int xMargin = MENU_X_MARGIN;
#endif

	Font_SetWrapx(MENU_X_RIGHT_ALIGNED(xMargin));
	Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(xMargin));
#ifdef ASPECT_RATIO_SCALE
	Font_SetCentreSize(SCREEN_SCALE_X(DEFAULT_SCREEN_WIDTH));
#else
	Font_SetCentreSize(SCREEN_WIDTH);
#endif

	switch (FrontEndMenuManager.m_nCurrScreen) {
		case MENUPAGE_CHOOSE_LOAD_SLOT:
		case MENUPAGE_CHOOSE_DELETE_SLOT:
		case MENUPAGE_CHOOSE_SAVE_SLOT:
			FE_Draw2DPolygon(MENU_X_LEFT_ALIGNED(38.0f), MENU_Y(85.0f),
				MENU_X_LEFT_ALIGNED(615.0f), MENU_Y(75.0f),
				MENU_X_LEFT_ALIGNED(30.0f), MENU_Y(320.0f), 
				MENU_X_LEFT_ALIGNED(605.0f), MENU_Y(330.0f), RGBA_Make(LIST_BACKGROUND_COLOR.r, LIST_BACKGROUND_COLOR.g, LIST_BACKGROUND_COLOR.b, MenuManager_FadeIn(LIST_BACKGROUND_COLOR.a)));
			break;
		case MENUPAGE_SOUND_SETTINGS:
			MenuManager_PrintRadioSelector();
			break;
		case MENUPAGE_STATS:
			MenuManager_PrintStats();
			break;
		case MENUPAGE_BRIEFS:
			MenuManager_PrintBriefs();
			break;
	}

	// Page name
	if (aScreens[FrontEndMenuManager.m_nCurrScreen].m_ScreenName[0] != '\0') {

		SET_FONT_FOR_MENU_HEADER
		Font_SetColor(RGBA_Make(30, 30, 30, MenuManager_FadeIn(255)));
		Font_PrintString(SCREEN_STRETCH_FROM_RIGHT(MENUHEADER_POS_X) - MENU_X(7.f), SCREEN_SCALE_Y(MENUHEADER_POS_Y + 7.f), Text_Get(&TheText,aScreens[FrontEndMenuManager.m_nCurrScreen].m_ScreenName));

		Font_SetColor(RGBA_Make(HEADER_COLOR.r, HEADER_COLOR.g, HEADER_COLOR.b, MenuManager_FadeIn(255)));
		Font_PrintString(SCREEN_STRETCH_FROM_RIGHT(MENUHEADER_POS_X), SCREEN_SCALE_Y(MENUHEADER_POS_Y), Text_Get(&TheText,aScreens[FrontEndMenuManager.m_nCurrScreen].m_ScreenName));
	}

	// Label
	wchar *str;
	if (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[0].m_Action == MENUACTION_LABEL) {
		Font_SetWrapx(MENU_X_RIGHT_ALIGNED(MENULABEL_X_MARGIN));
		Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(MENULABEL_X_MARGIN));
		Font_SetFontStyle(FONT_LOCALE(FONT_STANDARD));
		Font_SetScale(MENU_X(BIGTEXT2_X_SCALE), MENU_Y(BIGTEXT2_Y_SCALE));
		Font_SetRightJustifyOff();
		Font_SetDropShadowPosition(2);
		Font_SetDropColor(RGBA_Make(0, 0, 0, MenuManager_FadeIn(255)));
		Font_SetColor(RGBA_Make(LABEL_COLOR.r, LABEL_COLOR.g, LABEL_COLOR.b, MenuManager_FadeIn(255)));

		switch (FrontEndMenuManager.m_nCurrScreen) {
		case MENUPAGE_LOAD_SLOT_CONFIRM:
			if (FrontEndMenuManager.m_bGameNotLoaded)
				str = Text_Get(&TheText,"FES_LCG");
			else
				str = Text_Get(&TheText,aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[0].m_EntryName);
			break;
		case MENUPAGE_DELETE_SLOT_CONFIRM:
			str = Text_Get(&TheText,aScreens[MENUPAGE_DELETE_SLOT_CONFIRM].m_aEntries[0].m_EntryName);
			break;
		case MENUPAGE_SAVE_OVERWRITE_CONFIRM:
			if (Slots[FrontEndMenuManager.m_nCurrSaveSlot] == SLOT_OK)
				str = Text_Get(&TheText,"FESZ_QO");
			else if (Slots[FrontEndMenuManager.m_nCurrSaveSlot] == SLOT_CORRUPTED)
				str = Text_Get(&TheText,"FESZ_QZ");
			else
				str = Text_Get(&TheText,aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[0].m_EntryName);
			break;
		case MENUPAGE_EXIT:
			if (FrontEndMenuManager.m_bGameNotLoaded)
				str = Text_Get(&TheText,"FEQ_SRW");
			else
				str = Text_Get(&TheText,aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[0].m_EntryName);
			break;
		default:
			str = Text_Get(&TheText,aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[0].m_EntryName);
			break;
		}

		Font_PrintString(MENU_X_LEFT_ALIGNED(100.0f), MENU_Y(97.0f), str);
		Font_SetWrapx(MENU_X_RIGHT_ALIGNED(xMargin));
		Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(xMargin));
	}

	if (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_KEYBOARD_CONTROLS) {
		if (FrontEndMenuManager.m_bWaitingForNewKeyBind)
			itemsAreSelectable = false;

		MenuManager_DrawControllerScreenExtraText(-8.0f, MENU_X_LEFT_ALIGNED(350), MENU_DEFAULT_LINE_HEIGHT);
	}

	wchar unicodeTemp[64];
#ifdef ASPECT_RATIO_SCALE
	char asciiTemp[32];
#endif

	bool weHaveLabel = aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[0].m_Action == MENUACTION_LABEL;
	uint8 section = 0; // 0: highlight trapezoid  1: texts

	while (section < 2) {

#ifdef SCROLLABLE_PAGES
		int firstOption = SCREEN_HAS_AUTO_SCROLLBAR ? FrontEndMenuManager.m_nFirstVisibleRowOnList : 0;
		int scrollOffset = aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[firstOption].m_Y - aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[0].m_Y;
		for (int i = firstOption; i < firstOption + MAX_VISIBLE_OPTION && i < NUM_MENUROWS; ++i) {
#else
		for (int i = 0; i < NUM_MENUROWS; ++i) {
#endif
			wchar* rightText = nil;
			wchar* leftText;
			if (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_SaveSlot >= SAVESLOT_1 && aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_SaveSlot <= SAVESLOT_8) {
				Font_SetColor(RGBA_Make(0, 0, 0, MenuManager_FadeIn(255)));
				Font_SetFontStyle(FONT_LOCALE(FONT_STANDARD));
				Font_SetScale(MENU_X(MEDIUMTEXT_X_SCALE), MENU_Y(MEDIUMTEXT_Y_SCALE));
				Font_SetDropShadowPosition(0);
			} else {
				Font_SetFontStyle(FONT_LOCALE(FONT_HEADING));
				Font_SetScale(MENU_X(BIGTEXT_X_SCALE), MENU_Y(BIGTEXT_Y_SCALE));
				Font_SetDropShadowPosition(2);
				Font_SetDropColor(RGBA_Make(0, 0, 0, MenuManager_FadeIn(255)));
				Font_SetColor(RGBA_Make(MENUOPTION_COLOR.r, MENUOPTION_COLOR.g, MENUOPTION_COLOR.b, MenuManager_FadeIn(255)));
			}
			if (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_Align == MENUALIGN_LEFT) {
				Font_SetCentreOff();
				Font_SetRightJustifyOff();
			} else if (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_Align == MENUALIGN_RIGHT) {
				Font_SetCentreOff();
				Font_SetRightJustifyOn();
			} else {
				Font_SetRightJustifyOff();
				Font_SetCentreOn();
			}
			if (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_X == 0 && aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_Y == 0) {
				if (i == 0 || (i == 1 && weHaveLabel)) {
#ifdef CUSTOM_FRONTEND_OPTIONS
					aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_X = (aScreens[FrontEndMenuManager.m_nCurrScreen].layout ? aScreens[FrontEndMenuManager.m_nCurrScreen].layout->startX : MENU_DEFAULT_CONTENT_X);
					aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_Y = (aScreens[FrontEndMenuManager.m_nCurrScreen].layout ? aScreens[FrontEndMenuManager.m_nCurrScreen].layout->startY : MENU_DEFAULT_CONTENT_Y);
#else
					aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_X = MENU_DEFAULT_CONTENT_X;
					aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_Y = MENU_DEFAULT_CONTENT_Y;
#endif
					
				} else {
					aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_X = aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i-1].m_X;
					aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_Y = aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i-1].m_Y PLUS_LINE_HEIGHT_ON_SCREEN;
				}
			}
#ifdef CUSTOM_FRONTEND_OPTIONS
			else if (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_Y == 0) {
				aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_Y = aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i-1].m_Y PLUS_LINE_HEIGHT_ON_SCREEN;
			}
#endif

			if (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_Action != MENUACTION_LABEL && aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_EntryName[0] != '\0') {

				if (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_SaveSlot >= SAVESLOT_1 && aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_SaveSlot <= SAVESLOT_8) {
					Font_SetRightJustifyOff();

					leftText = nil;
					if (Slots[i] == SLOT_OK) {
						leftText = GetNameOfSavedGame(i);
						rightText = GetSavedGameDateAndTime(i);
					}

					if (!leftText || leftText[0] == '\0') {
						sprintf(gString, "FEM_SL%d", i + 1);
						leftText = Text_Get(&TheText,gString);
					}
				} else {
					leftText = Text_Get(&TheText,aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_EntryName);
				}

				if (FrontEndMenuManager.m_nPrefsAudio3DProviderIndex == NO_AUDIO_PROVIDER) {
					if (strcmp(aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_EntryName, "FEO_AUD") == 0) {
						Font_SetColor(RGBA_Make(DARKMENUOPTION_COLOR.r, DARKMENUOPTION_COLOR.g, DARKMENUOPTION_COLOR.b, MenuManager_FadeIn(255)));
					}
				}

				switch (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_Action) {
#ifdef GAMEPAD_MENU
				case MENUACTION_CTRLVIBRATION:
					if (FrontEndMenuManager.m_PrefsUseVibration)
						rightText = Text_Get(&TheText,"FEM_ON");
					else
						rightText = Text_Get(&TheText,"FEM_OFF");
					break;
				case MENUACTION_CTRLCONFIG:
					switch (Pad_GetPad(0)->Mode) {
					case 0:
						rightText = Text_Get(&TheText,"FEC_CF1");
						break;
					case 1:
						rightText = Text_Get(&TheText,"FEC_CF2");
						break;
					case 2:
						rightText = Text_Get(&TheText,"FEC_CF3");
						break;
					case 3:
						rightText = Text_Get(&TheText,"FEC_CF4");
						break;
					}
					break;
				// This one is still in enum and ProcessOnOffMenuOptions, but removed from other places
				case MENUACTION_CTRLDISPLAY:
					if (FrontEndMenuManager.m_DisplayControllerOnFoot)
						rightText = Text_Get(&TheText,"FEC_ONF");
					else
						rightText = Text_Get(&TheText,"FEC_INC");
					break;
#endif
				case MENUACTION_FRAMESYNC:
					rightText = Text_Get(&TheText,FrontEndMenuManager.m_PrefsVsyncDisp ? "FEM_ON" : "FEM_OFF");
					break;
				case MENUACTION_FRAMELIMIT:
					rightText = Text_Get(&TheText,FrontEndMenuManager.m_PrefsFrameLimiter ? "FEM_ON" : "FEM_OFF");
					break;
				case MENUACTION_TRAILS:
					// Use the complete C motion-blur owner and its live shared state
					rightText = Text_Get(&TheText,MBlur_BlurOn ? "FEM_ON" : "FEM_OFF");
					break;
				case MENUACTION_SUBTITLES:
					rightText = Text_Get(&TheText,FrontEndMenuManager.m_PrefsShowSubtitles ? "FEM_ON" : "FEM_OFF");
					break;
				case MENUACTION_WIDESCREEN:
#ifndef ASPECT_RATIO_SCALE
					rightText = Text_Get(&TheText,FrontEndMenuManager.m_PrefsUseWideScreen ? "FEM_ON" : "FEM_OFF");
#else
					switch (FrontEndMenuManager.m_PrefsUseWideScreen) {
					case AR_AUTO:
						rightText = Text_Get(&TheText,"FEM_AUT");
						break;
					case AR_4_3:
						sprintf(asciiTemp, "4:3");
						AsciiToUnicode(asciiTemp, unicodeTemp);
						rightText = unicodeTemp;
						break;
					case AR_5_4:
						sprintf(asciiTemp, "5:4");
						AsciiToUnicode(asciiTemp, unicodeTemp);
						rightText = unicodeTemp;
						break;
					case AR_16_10:
						sprintf(asciiTemp, "16:10");
						AsciiToUnicode(asciiTemp, unicodeTemp);
						rightText = unicodeTemp;
						break;
					case AR_16_9:
						sprintf(asciiTemp, "16:9");
						AsciiToUnicode(asciiTemp, unicodeTemp);
						rightText = unicodeTemp;
						break;
					case AR_21_9:
						sprintf(asciiTemp, "21:9");
						AsciiToUnicode(asciiTemp, unicodeTemp);
						rightText = unicodeTemp;
						break;
					}
#endif
					break;

				case MENUACTION_MUSICVOLUME:
				case MENUACTION_SFXVOLUME:
					if (FrontEndMenuManager.m_nPrefsAudio3DProviderIndex == NO_AUDIO_PROVIDER)
						rightText = Text_Get(&TheText,"FEA_NAH");

					break;
				case MENUACTION_RADIO:
					switch (FrontEndMenuManager.m_PrefsRadioStation) {
						case WILDSTYLE:
							rightText = Text_Get(&TheText,"FEA_FM0");
							break;
						case FLASH_FM:
							rightText = Text_Get(&TheText,"FEA_FM1");
							break;
						case KCHAT:
							rightText = Text_Get(&TheText,"FEA_FM2");
							break;
						case FEVER:
							rightText = Text_Get(&TheText,"FEA_FM3");
							break;
						case V_ROCK:
							rightText = Text_Get(&TheText,"FEA_FM4");
							break;
						case VCPR:
							rightText = Text_Get(&TheText,"FEA_FM5");
							break;
						case RADIO_ESPANTOSO:
							rightText = Text_Get(&TheText,"FEA_FM6");
							break;
						case EMOTION:
							rightText = Text_Get(&TheText,"FEA_FM7");
							break;
						case WAVE:
							rightText = Text_Get(&TheText,"FEA_FM8");
							break;
						case USERTRACK:
							rightText = Text_Get(&TheText,"FEA_MP3");
							break;
					}
					break;
				case MENUACTION_LEGENDS:
					rightText = Text_Get(&TheText,FrontEndMenuManager.m_PrefsShowLegends ? "FEM_ON" : "FEM_OFF");
					break;
				case MENUACTION_RADARMODE:
					switch (FrontEndMenuManager.m_PrefsRadarMode) {
						case 0:
							rightText = Text_Get(&TheText,"FED_RDM");
							break;
						case 1:
							rightText = Text_Get(&TheText,"FED_RDB");
							break;
						case 2:
							rightText = Text_Get(&TheText,"FEM_OFF");
							break;
					}
					break;
				case MENUACTION_HUD:
					rightText = Text_Get(&TheText,FrontEndMenuManager.m_PrefsShowHud ? "FEM_ON" : "FEM_OFF");
					break;
#ifdef LEGACY_MENU_OPTIONS
				case MENUACTION_SETDBGFLAG:
					rightText = Text_Get(&TheText,TheScripts_DbgFlag ? "FEM_ON" : "FEM_OFF");
					break;
				case MENUACTION_SWITCHBIGWHITEDEBUGLIGHT:
					rightText = Text_Get(&TheText,gbBigWhiteDebugLightSwitchedOn ? "FEM_ON" : "FEM_OFF");
					break;
				case MENUACTION_COLLISIONPOLYS:
					rightText = Text_Get(&TheText,gbShowCollisionPolys ? "FEM_ON" : "FEM_OFF");
					break;
#endif
				case MENUACTION_SHOWHEADBOB:
					rightText = Text_Get(&TheText,TheCamera.m_bHeadBob ? "FEM_ON" : "FEM_OFF");
					break;
				case MENUACTION_INVVERT:
					rightText = Text_Get(&TheText,MousePointerStateHelper.bInvertVertically ? "FEM_OFF" : "FEM_ON");
					break;
				case MENUACTION_SCREENRES:
					AsciiToUnicode(_psGetVideoModeList()[FrontEndMenuManager.m_nDisplayVideoMode], unicodeTemp);
					rightText = unicodeTemp;

					if (!FrontEndMenuManager.m_bGameNotLoaded) {
						Font_SetColor(RGBA_Make(DARKMENUOPTION_COLOR.r, DARKMENUOPTION_COLOR.g, DARKMENUOPTION_COLOR.b, MenuManager_FadeIn(255)));
					}
					break;
				case MENUACTION_AUDIOHW:
					if (FrontEndMenuManager.m_nPrefsAudio3DProviderIndex == NO_AUDIO_PROVIDER)
						rightText = Text_Get(&TheText,"FEA_NAH");
					else if (FrontEndMenuManager.m_nPrefsAudio3DProviderIndex == -1)
						rightText = Text_Get(&TheText,"FEA_ADP");
					else {
						char *rawProvider = DMAudio_Get3DProviderName(FrontEndMenuManager.m_nPrefsAudio3DProviderIndex);
						AsciiToUnicode(rawProvider, unicodeTemp);
						char *provider = UnicodeToAscii(unicodeTemp); // genius
						strupr(provider);
						if (!strcmp(provider, "DIRECTSOUND3D HARDWARE SUPPORT")) {
							strcpy(provider, "DSOUND3D HARDWARE SUPPORT");
						} else if (!strcmp(provider, "DIRECTSOUND3D SOFTWARE EMULATION")) {
							strcpy(provider, "DSOUND3D SOFTWARE EMULATION");
						}
						AsciiToUnicode(provider, unicodeTemp);
						rightText = unicodeTemp;
					}
					break;
				case MENUACTION_SPEAKERCONF: {
					if (FrontEndMenuManager.m_nPrefsAudio3DProviderIndex == NO_AUDIO_PROVIDER)
						rightText = Text_Get(&TheText,"FEA_NAH");
					else {
						switch (FrontEndMenuManager.m_PrefsSpeakers) {
						case 0:
							rightText = Text_Get(&TheText,"FEA_2SP");
							break;
						case 1:
							rightText = Text_Get(&TheText,"FEA_EAR");
							break;
						case 2:
							rightText = Text_Get(&TheText,"FEA_4SP");
							break;
						}
					}
					break;
				}
				case MENUACTION_CTRLMETHOD: {
					switch (FrontEndMenuManager.m_ControlMethod) {
					case CONTROL_STANDARD:
						leftText = Text_Get(&TheText,"FET_STI");
						break;
					case CONTROL_CLASSIC:
						leftText = Text_Get(&TheText,"FET_CTI");
						break;
					}
					break;
				}
				case MENUACTION_DYNAMICACOUSTIC:
					rightText = Text_Get(&TheText,FrontEndMenuManager.m_PrefsDMA ? "FEM_ON" : "FEM_OFF");
					break;
				case MENUACTION_MOUSESTEER:
					rightText = Text_Get(&TheText,Vehicle_m_bDisableMouseSteering ? "FEM_OFF" : "FEM_ON");
					if (FrontEndMenuManager.m_ControlMethod == CONTROL_CLASSIC) {
						Font_SetColor(RGBA_Make(DARKMENUOPTION_COLOR.r, DARKMENUOPTION_COLOR.g, DARKMENUOPTION_COLOR.b, MenuManager_FadeIn(255)));
					}
					break;
				case MENUACTION_MP3VOLUMEBOOST:
					if (!DMAudio_IsMP3RadioChannelAvailable()) {
						rightText = Text_Get(&TheText,"FEA_NM3");
					}
					break;
#ifdef CUSTOM_FRONTEND_OPTIONS
				case MENUACTION_CFO_DYNAMIC:
				case MENUACTION_CFO_SELECT:
					struct CMenuEntry *option = &aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i];
					if (option->m_Action == MENUACTION_CFO_SELECT) {
						if (option->m_CFOSelect->disableIfGameLoaded && !FrontEndMenuManager.m_bGameNotLoaded)
							Font_SetColor(RGBA_Make(DARKMENUOPTION_COLOR.r, DARKMENUOPTION_COLOR.g, DARKMENUOPTION_COLOR.b, MenuManager_FadeIn(255)));

						// To whom manipulate option.m_CFO->value of static options externally (like RestoreDef functions)
						if (*(int8*)option->m_CFO->value != option->m_CFOSelect->lastSavedValue)
							option->m_CFOSelect->displayedValue = option->m_CFOSelect->lastSavedValue = *(int8*)option->m_CFO->value;

						if (option->m_CFOSelect->displayedValue >= option->m_CFOSelect->numRightTexts || option->m_CFOSelect->displayedValue < 0)
							option->m_CFOSelect->displayedValue = 0;

						rightText = Text_Get(&TheText,option->m_CFOSelect->rightTexts[option->m_CFOSelect->displayedValue]);

					} else if (option->m_Action == MENUACTION_CFO_DYNAMIC) {
						if (option->m_CFODynamic->drawFunc) {
							bool isOptionDisabled = false;
							rightText = option->m_CFODynamic->drawFunc(&isOptionDisabled, FrontEndMenuManager.m_nCurrOption == i);
							if (isOptionDisabled)
								Font_SetColor(RGBA_Make(DARKMENUOPTION_COLOR.r, DARKMENUOPTION_COLOR.g, DARKMENUOPTION_COLOR.b, MenuManager_FadeIn(255)));
						}
					}
					break;
#endif
				}

				// Highlight trapezoid
				if (activeScreen && i == FrontEndMenuManager.m_nCurrOption && itemsAreSelectable && section == 0) {

					int leftXMax, rightXMin;

					// FIX: Let's don't scale those so GetStringWidth can give us unscaled width, which will be handy to other calculations below that's done without scaling in mind,
					//		and scaling will be done eventually.
					// CFont::SetScale(MENU_X(BIGTEXT_X_SCALE), MENU_Y(BIGTEXT_Y_SCALE));
					Font_SetScale(BIGTEXT_X_SCALE, BIGTEXT_Y_SCALE);
					
					wchar *curOptionName = Text_Get(&TheText,aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_EntryName);
					float curOptionWidth = Font_GetStringWidth(curOptionName, true);

					if (Font_Details.centre) {
						leftXMax = Max(0, aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_X - curOptionWidth / 2.f);
						rightXMin = Min(DEFAULT_SCREEN_WIDTH, curOptionWidth / 2.f + aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_X);

					} else if (!Font_Details.rightJustify) {
						leftXMax = aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_X;
						rightXMin = Min(DEFAULT_SCREEN_WIDTH, curOptionWidth + aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_X);

					} else {
						leftXMax = Max(0, aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_X - curOptionWidth);
						rightXMin = aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_X;
					}
					Font_SetScale(MENU_X(BIGTEXT_X_SCALE), MENU_Y(BIGTEXT_Y_SCALE));

					int action = aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_Action;
					int saveSlot = aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_SaveSlot;
					if (rightText || action == MENUACTION_DRAWDIST || action == MENUACTION_BRIGHTNESS || action == MENUACTION_MUSICVOLUME ||
						action == MENUACTION_SFXVOLUME || action == MENUACTION_MP3VOLUMEBOOST || action == MENUACTION_MOUSESENS ||
						saveSlot >= SAVESLOT_1 && saveSlot <= SAVESLOT_8
#ifdef CUSTOM_FRONTEND_OPTIONS
						|| action == MENUACTION_CFO_SLIDER
#endif
						) {
						rightXMin = 600;
						leftXMax = 40;
					}

					int y = aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Y MINUS_SCROLL_OFFSET;
					int topYMax = y;
					uint32 bottomYMin = y + MENU_DEFAULT_LINE_HEIGHT - 7; // Decreasing is not recommended. Because this actually is dependent to font scale, not line height.

					// Actually bottomRight and bottomLeft should be exchanged here(although this is original code).
					// So this shows us either R* didn't use same struct for menu BG and highlight, or they just kept fields as x1,y1 etc. Yikes.

					if (FrontEndMenuManager.m_nOptionHighlightTransitionBlend == 0) {
						if (FrontEndMenuManager.m_firstStartCounter == 255 && FrontEndMenuManager.m_nMenuFadeAlpha == 255 && !FrontEndMenuManager.bMenuChangeOngoing) {
							FE_Draw2DPolygon(MENU_X_LEFT_ALIGNED(menuOptionHighlight.topLeft_x), MENU_Y(menuOptionHighlight.topLeft_y),
								MENU_X_LEFT_ALIGNED(menuOptionHighlight.topRight_x), MENU_Y(menuOptionHighlight.topRight_y),
								MENU_X_LEFT_ALIGNED(menuOptionHighlight.bottomRight_x), MENU_Y(menuOptionHighlight.bottomRight_y),
								MENU_X_LEFT_ALIGNED(menuOptionHighlight.bottomLeft_x), MENU_Y(menuOptionHighlight.bottomLeft_y), SELECTIONBORDER_COLOR);
						}
						MenuTrapezoid_SaveCurrentCoors(&menuOptionHighlight);
						menuOptionHighlight.topLeft_x = leftXMax - 5 - General_GetRandomNumber() % 10;
						menuOptionHighlight.topLeft_y = topYMax - General_GetRandomNumber() % 7;
						menuOptionHighlight.topRight_x = rightXMin + 5 + General_GetRandomNumber() % 10;
						menuOptionHighlight.topRight_y = topYMax - General_GetRandomNumber() % 7;
						menuOptionHighlight.bottomLeft_x = rightXMin + 5 + General_GetRandomNumber() % 10;
						menuOptionHighlight.bottomLeft_y = bottomYMin + General_GetRandomNumber() % 7;
						menuOptionHighlight.bottomRight_x = leftXMax - 5 - General_GetRandomNumber() % 10;
						menuOptionHighlight.bottomRight_y = bottomYMin + General_GetRandomNumber() % 7;
						MenuTrapezoid_UpdateMultipliers(&menuOptionHighlight);
						MenuTrapezoid_Translate(&menuOptionHighlight, FrontEndMenuManager.m_nOptionHighlightTransitionBlend);

					} else if (FrontEndMenuManager.m_nOptionHighlightTransitionBlend < 255) {
						MenuTrapezoid_Translate(&menuOptionHighlight, FrontEndMenuManager.m_nOptionHighlightTransitionBlend);
						if (FrontEndMenuManager.m_firstStartCounter == 255 && FrontEndMenuManager.m_nMenuFadeAlpha == 255 && !FrontEndMenuManager.bMenuChangeOngoing) {
							FE_Draw2DPolygon(MENU_X_LEFT_ALIGNED(menuOptionHighlight.topLeft_x), MENU_Y(menuOptionHighlight.topLeft_y),
								MENU_X_LEFT_ALIGNED(menuOptionHighlight.topRight_x), MENU_Y(menuOptionHighlight.topRight_y),
								MENU_X_LEFT_ALIGNED(menuOptionHighlight.bottomRight_x), MENU_Y(menuOptionHighlight.bottomRight_y),
								MENU_X_LEFT_ALIGNED(menuOptionHighlight.bottomLeft_x), MENU_Y(menuOptionHighlight.bottomLeft_y), SELECTIONBORDER_COLOR);
						}
					} else {
						FrontEndMenuManager.m_nOptionHighlightTransitionBlend = 255;
						MenuTrapezoid_Translate(&menuOptionHighlight, FrontEndMenuManager.m_nOptionHighlightTransitionBlend);
						if (FrontEndMenuManager.m_firstStartCounter == 255 && FrontEndMenuManager.m_nMenuFadeAlpha == 255 && !FrontEndMenuManager.bMenuChangeOngoing) {
							FE_Draw2DPolygon(MENU_X_LEFT_ALIGNED(menuOptionHighlight.topLeft_x), MENU_Y(menuOptionHighlight.topLeft_y),
								MENU_X_LEFT_ALIGNED(menuOptionHighlight.topRight_x), MENU_Y(menuOptionHighlight.topRight_y),
								MENU_X_LEFT_ALIGNED(menuOptionHighlight.bottomRight_x), MENU_Y(menuOptionHighlight.bottomRight_y),
								MENU_X_LEFT_ALIGNED(menuOptionHighlight.bottomLeft_x), MENU_Y(menuOptionHighlight.bottomLeft_y), SELECTIONBORDER_COLOR);
						}
					}

					static uint32 lastBlendChange = 0;
					if (FrontEndMenuManager.m_nOptionHighlightTransitionBlend <= 255) {
						static uint32 blendChangeCounter = 0;
						if (Timer_GetTimeInMillisecondsPauseMode() - lastBlendChange > 20
							|| blendChangeCounter > 20
							) {
							FrontEndMenuManager.m_nOptionHighlightTransitionBlend += 50;
							lastBlendChange = Timer_GetTimeInMillisecondsPauseMode();
							blendChangeCounter = 0;
						}
#ifdef FIX_BUGS
						blendChangeCounter += Timer_GetLogicalFramesPassed();
#else
						++blendChangeCounter;
#endif
					}
				}

				if (section == 1) {
					if (leftText) {
						Font_PrintString(MENU_X_LEFT_ALIGNED(aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_X), MENU_Y(aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_Y MINUS_SCROLL_OFFSET), leftText);
					}

					if (rightText) {
						Font_SetCentreOff();
						Font_SetRightJustifyOn();
						if (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_SaveSlot >= SAVESLOT_1 && aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_SaveSlot <= SAVESLOT_8) {
							Font_SetFontStyle(FONT_LOCALE(FONT_STANDARD));
							Font_SetScale(MENU_X(MEDIUMTEXT_X_SCALE), MENU_Y(MEDIUMTEXT_Y_SCALE));
						} else {
							Font_SetFontStyle(FONT_LOCALE(FONT_HEADING));
							Font_SetScale(MENU_X(BIGTEXT_X_SCALE), MENU_Y(BIGTEXT_Y_SCALE));
						}
						Font_PrintString(MENU_X_LEFT_ALIGNED(DEFAULT_SCREEN_WIDTH - RIGHT_ALIGNED_TEXT_RIGHT_MARGIN(xMargin)), MENU_Y(aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_Y MINUS_SCROLL_OFFSET), rightText);
					}

					if (FrontEndMenuManager.m_nPrefsAudio3DProviderIndex == DMAudio_GetCurrent3DProviderIndex()) {
						if (!strcmp(aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_EntryName, "FEA_3DH") && FrontEndMenuManager.m_nHelperTextMsgId == 1)
							MenuManager_ResetHelperText();
					}
					if (FrontEndMenuManager.m_nDisplayVideoMode == FrontEndMenuManager.m_nPrefsVideoMode) {
						if (!strcmp(aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_EntryName, "FED_RES") && FrontEndMenuManager.m_nHelperTextMsgId == 1)
							MenuManager_ResetHelperText();
					}
					if (FrontEndMenuManager.m_nPrefsAudio3DProviderIndex != DMAudio_GetCurrent3DProviderIndex()) {
						if (!strcmp(aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_EntryName, "FEA_3DH"))
							MenuManager_SetHelperText(1);
					}
					if (FrontEndMenuManager.m_nDisplayVideoMode != FrontEndMenuManager.m_nPrefsVideoMode) {
						if (!strcmp(aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_EntryName, "FED_RES"))
							MenuManager_SetHelperText(1);
					}
					if (FrontEndMenuManager.m_nPrefsAudio3DProviderIndex != DMAudio_GetCurrent3DProviderIndex()) {
						if (strcmp(aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_EntryName, "FEA_3DH") != 0
#ifdef CUSTOM_FRONTEND_OPTIONS
							&& ScreenHasOption(FrontEndMenuManager.m_nCurrScreen, "FEA_3DH")
#else
							&& FrontEndMenuManager.m_nCurrScreen == MENUPAGE_SOUND_SETTINGS
#endif
							&& FrontEndMenuManager.m_nPrefsAudio3DProviderIndex != NO_AUDIO_PROVIDER) {

							FrontEndMenuManager.m_nPrefsAudio3DProviderIndex = DMAudio_GetCurrent3DProviderIndex();
							MenuManager_SetHelperText(3);
						}
					}
					if (FrontEndMenuManager.m_nDisplayVideoMode != FrontEndMenuManager.m_nPrefsVideoMode) {
						if (strcmp(aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_EntryName, "FED_RES") != 0
#ifdef CUSTOM_FRONTEND_OPTIONS
							&& ScreenHasOption(FrontEndMenuManager.m_nCurrScreen, "FED_RES")) {
#else
							&& FrontEndMenuManager.m_nCurrScreen == MENUPAGE_DISPLAY_SETTINGS) {
#endif
							FrontEndMenuManager.m_nDisplayVideoMode = FrontEndMenuManager.m_nPrefsVideoMode;
							MenuManager_SetHelperText(3);
						}
					}

#ifdef CUSTOM_FRONTEND_OPTIONS
#define SLIDER_Y(pos) (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_Y - 5.f)
#else
#define SLIDER_Y(pos) pos
#endif
					// Sliders
					int lastActiveBarX;
					switch (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_Action) {
						case MENUACTION_BRIGHTNESS:
							ProcessSlider(FrontEndMenuManager.m_PrefsBrightness / 384.0f, SLIDER_Y(70.0f), HOVEROPTION_INCREASE_BRIGHTNESS, HOVEROPTION_DECREASE_BRIGHTNESS, SCREEN_WIDTH, true);
							break;
						case MENUACTION_DRAWDIST:
							ProcessSlider((FrontEndMenuManager.m_PrefsLOD - 0.925f) / 0.875f, SLIDER_Y(99.0f), HOVEROPTION_INCREASE_DRAWDIST, HOVEROPTION_DECREASE_DRAWDIST, SCREEN_WIDTH, true);
							break;
						case MENUACTION_MUSICVOLUME:
							if(FrontEndMenuManager.m_nPrefsAudio3DProviderIndex != NO_AUDIO_PROVIDER)
								ProcessSlider(FrontEndMenuManager.m_PrefsMusicVolume / 64.0f, SLIDER_Y(70.0f), HOVEROPTION_INCREASE_MUSICVOLUME, HOVEROPTION_DECREASE_MUSICVOLUME, SCREEN_WIDTH, true);
							break;
						case MENUACTION_SFXVOLUME:
							if (FrontEndMenuManager.m_nPrefsAudio3DProviderIndex != NO_AUDIO_PROVIDER)
								ProcessSlider(FrontEndMenuManager.m_PrefsSfxVolume / 64.0f, SLIDER_Y(99.0f), HOVEROPTION_INCREASE_SFXVOLUME, HOVEROPTION_DECREASE_SFXVOLUME, SCREEN_WIDTH, true);
							break;
						case MENUACTION_MOUSESENS:
							ProcessSlider(Camera_m_fMouseAccelHorzntl * 200.0f, SLIDER_Y(170.0f), HOVEROPTION_INCREASE_MOUSESENS, HOVEROPTION_DECREASE_MOUSESENS, SCREEN_WIDTH, false);
							break;
						case MENUACTION_MP3VOLUMEBOOST:
							if(FrontEndMenuManager.m_nPrefsAudio3DProviderIndex != NO_AUDIO_PROVIDER && DMAudio_IsMP3RadioChannelAvailable())
								ProcessSlider(FrontEndMenuManager.m_PrefsMP3BoostVolume / 64.f, SLIDER_Y(128.0f), HOVEROPTION_INCREASE_MP3BOOST, HOVEROPTION_DECREASE_MP3BOOST, SCREEN_WIDTH, true);
							break;
#ifdef CUSTOM_FRONTEND_OPTIONS
						case MENUACTION_CFO_SLIDER:
							struct CMenuEntry *option = &aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i];
							ProcessSlider((*(float*)option->m_CFOSlider->value - option->m_CFOSlider->min) / (option->m_CFOSlider->max - option->m_CFOSlider->min), SLIDER_Y(0), HOVEROPTION_INCREASE_CFO_SLIDER, HOVEROPTION_DECREASE_CFO_SLIDER, SCREEN_WIDTH, true);
							break;
#endif
					}
					
					// Not just unused, but also collides with the bug fix in Font.cpp. Yikes.
#ifndef FIX_BUGS
					nextYToUse += MENU_DEFAULT_LINE_HEIGHT * Font_GetNumberLines(MENU_X_LEFT_ALIGNED(60.0f), MENU_Y(nextYToUse), leftText);
#endif

					if (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_Action == MENUACTION_RADIO) {
						nextYToUse += MENURADIO_SELECTOR_HEIGHT + 5.f; // unused
					}
				}
			}
		}
		section++;
	}

#ifdef SCROLLABLE_PAGES
	#define SCROLLBAR_BOTTOM_Y 105.0f // only for background, scrollbar's itself is calculated
	#define SCROLLBAR_RIGHT_X 26.0f
	#define SCROLLBAR_WIDTH 9.5f
	#define SCROLLBAR_TOP_Y 84

	if (activeScreen && SCREEN_HAS_AUTO_SCROLLBAR) {
		// Scrollbar background
		FE_DrawSolidRect(Rect_Make(MENU_X_RIGHT_ALIGNED(SCROLLBAR_RIGHT_X - 2), MENU_Y(SCROLLBAR_TOP_Y),
			MENU_X_RIGHT_ALIGNED(SCROLLBAR_RIGHT_X - 2 - SCROLLBAR_WIDTH), SCREEN_SCALE_FROM_BOTTOM(SCROLLBAR_BOTTOM_Y)), RGBA_Make(30, 30, 30, MenuManager_FadeIn(150)));
		
		float scrollbarHeight = SCROLLBAR_MAX_HEIGHT / (FrontEndMenuManager.m_nTotalListRow / (float) MAX_VISIBLE_OPTION);
		float scrollbarBottom, scrollbarTop;

		scrollbarBottom = MENU_Y(SCROLLBAR_TOP_Y - 6 + FrontEndMenuManager.m_nScrollbarTopMargin + scrollbarHeight);
		scrollbarTop = MENU_Y(SCROLLBAR_TOP_Y + 2 + FrontEndMenuManager.m_nScrollbarTopMargin);
		// Scrollbar shadow
		FE_DrawSolidRect(Rect_Make(MENU_X_RIGHT_ALIGNED(SCROLLBAR_RIGHT_X - 4), scrollbarTop,
			MENU_X_RIGHT_ALIGNED(SCROLLBAR_RIGHT_X - 1 - SCROLLBAR_WIDTH), scrollbarBottom + MENU_Y(1.0f)),
			RGBA_Make(50, 50, 50, MenuManager_FadeIn(255)));

		// Scrollbar
		FE_DrawSolidRect(Rect_Make(MENU_X_RIGHT_ALIGNED(SCROLLBAR_RIGHT_X - 4), scrollbarTop,
			MENU_X_RIGHT_ALIGNED(SCROLLBAR_RIGHT_X - SCROLLBAR_WIDTH), scrollbarBottom),
			RGBA_Make(SCROLLBAR_COLOR.r, SCROLLBAR_COLOR.g, SCROLLBAR_COLOR.b, MenuManager_FadeIn(255)));
			
	}
#endif

	switch (FrontEndMenuManager.m_nCurrScreen) {
#ifdef GAMEPAD_MENU
		case MENUPAGE_CONTROLLER_SETTINGS:
			MenuManager_PrintController();
			break;
#endif
		case MENUPAGE_STATS:
		case MENUPAGE_CONTROLLER_PC:
		case MENUPAGE_SOUND_SETTINGS:
		case MENUPAGE_DISPLAY_SETTINGS:
		case MENUPAGE_MOUSE_CONTROLS:
			MenuManager_DisplayHelperText(nil);
			break;
		case MENUPAGE_OPTIONS:
			if (FrontEndMenuManager.m_nPrefsAudio3DProviderIndex == NO_AUDIO_PROVIDER && aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action == MENUACTION_LOADRADIO)
				MenuManager_DisplayHelperText("FEA_NAH");
			break;
#ifdef CUSTOM_FRONTEND_OPTIONS
		default:
			if (aScreens[FrontEndMenuManager.m_nCurrScreen].layout) {
				if (aScreens[FrontEndMenuManager.m_nCurrScreen].layout->showLeftRightHelper) {
					MenuManager_DisplayHelperText(nil);
				}
			}
			break;
#endif
	}

	if (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_DELETING_IN_PROGRESS) {
		MenuManager_SmallMessageScreen("FEDL_WR");
	}
#ifndef XBOX_MESSAGE_SCREEN
	else if (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_SAVING_IN_PROGRESS) {
		MenuManager_SmallMessageScreen("FESZ_WR");
	}
#endif
}

int
MenuManager_GetNumOptionsCntrlConfigScreens(void)
{
	int number = 0;
	switch (FrontEndMenuManager.m_nCurrScreen) {
#ifdef LEGACY_MENU_OPTIONS
		case MENUPAGE_CONTROLLER_PC_OLD3:
			number = 2;
			break;
		case MENUPAGE_CONTROLLER_DEBUG:
			number = 4;
			break;
#endif
		case MENUPAGE_KEYBOARD_CONTROLS:
			switch (FrontEndMenuManager.m_ControlMethod) {
				case CONTROL_STANDARD:
					number = 27;
					break;
				case CONTROL_CLASSIC:
					number = 32;
					break;
			}
			break;
	}
	return number;
}

void
MenuManager_DrawControllerBound(int32 yStart, int32 xStart, int32 unused, int8 column)
{
	int controllerAction = PED_FIREWEAPON;
	// GetStartOptionsCntrlConfigScreens();
	int numOptions = MenuManager_GetNumOptionsCntrlConfigScreens();
	int nextY = MENU_Y(yStart);
	int bindingMargin = MENU_X(3.0f);
	float rowHeight;
	switch (FrontEndMenuManager.m_ControlMethod) {
		case CONTROL_STANDARD:
			rowHeight = CONTSETUP_STANDARD_ROW_HEIGHT;
			break;
		case CONTROL_CLASSIC:
			rowHeight = CONTSETUP_CLASSIC_ROW_HEIGHT;
			break;
		default:
			break;
	}

	for (int optionIdx = 0; optionIdx < numOptions; nextY = MENU_Y(++optionIdx * rowHeight + yStart)) {
		int nextX = xStart;
		int bindingsForThisOpt = 0;
		int contSetOrder = SETORDER_1;
		Font_SetColor(RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));

		if (column == CONTSETUP_PED_COLUMN) {
			switch (optionIdx) {
				case 0:
					controllerAction = PED_FIREWEAPON;
					break;
				case 1:
					controllerAction = PED_CYCLE_WEAPON_RIGHT;
					break;
				case 2:
					controllerAction = PED_CYCLE_WEAPON_LEFT;
					break;
				case 3:
					controllerAction = GO_FORWARD;
					break;
				case 4:
					controllerAction = GO_BACK;
					break;
				case 5:
					controllerAction = GO_LEFT;
					break;
				case 6:
					controllerAction = GO_RIGHT;
					break;
				case 7:
					controllerAction = PED_SNIPER_ZOOM_IN;
					break;
				case 8:
					controllerAction = PED_SNIPER_ZOOM_OUT;
					break;
				case 9:
					controllerAction = VEHICLE_ENTER_EXIT;
					break;
				case 10:
				case 11:
				case 12:
				case 16:
				case 20:
				case 21:
				case 22:
				case 23:
					controllerAction = -1;
					break;
				case 13:
					controllerAction = CAMERA_CHANGE_VIEW_ALL_SITUATIONS;
					break;
				case 14:
					controllerAction = PED_JUMPING;
					break;
				case 15:
					controllerAction = PED_SPRINT;
					break;
				case 17:
					controllerAction = PED_LOCK_TARGET;
					break;
				case 18:
					controllerAction = PED_DUCK;
					break;
				case 19:
					controllerAction = PED_ANSWER_PHONE;
					break;
				case 24:
					controllerAction = PED_LOOKBEHIND;
					break;
				case 25:
					if (FrontEndMenuManager.m_ControlMethod == CONTROL_STANDARD)
						controllerAction = -1;
					else
						controllerAction = PED_1RST_PERSON_LOOK_LEFT;
					break;
				case 26:
					if (FrontEndMenuManager.m_ControlMethod == CONTROL_STANDARD)
						controllerAction = -1;
					else
						controllerAction = PED_1RST_PERSON_LOOK_RIGHT;
					break;
				case 27:
					controllerAction = PED_1RST_PERSON_LOOK_UP;
					break;
				case 28:
					controllerAction = PED_1RST_PERSON_LOOK_DOWN;
					break;
				case 29:
					controllerAction = PED_CYCLE_TARGET_LEFT;
					break;
				case 30:
					controllerAction = PED_CYCLE_TARGET_RIGHT;
					break;
				case 31:
					controllerAction = PED_CENTER_CAMERA_BEHIND_PLAYER;
					break;
				default:
					break;
			}
		} else if (column == CONTSETUP_VEHICLE_COLUMN) {
			switch (optionIdx) {
				case 0:
#ifdef BIND_VEHICLE_FIREWEAPON
 					controllerAction = VEHICLE_FIREWEAPON;
#else
 					controllerAction = PED_FIREWEAPON;
#endif
					break;
				case 1:
				case 2:
				case 7:
				case 8:
				case 14:
				case 15:
				case 17:
				case 18:
				case 19:
				case 27:
				case 28:
				case 29:
				case 30:
				case 31:
					controllerAction = -1;
					break;
				case 3:
					controllerAction = VEHICLE_ACCELERATE;
					break;
				case 4:
					controllerAction = VEHICLE_BRAKE;
					break;
				case 5:
					controllerAction = GO_LEFT;
					break;
				case 6:
					controllerAction = GO_RIGHT;
					break;
				case 9:
					controllerAction = VEHICLE_ENTER_EXIT;
					break;
				case 10:
					controllerAction = VEHICLE_CHANGE_RADIO_STATION;
					break;
				case 11:
					controllerAction = VEHICLE_HORN;
					break;
				case 12:
					controllerAction = TOGGLE_SUBMISSIONS;
					break;
				case 13:
					controllerAction = CAMERA_CHANGE_VIEW_ALL_SITUATIONS;
					break;
				case 16:
					controllerAction = VEHICLE_HANDBRAKE;
					break;
				case 20:
					controllerAction = VEHICLE_TURRETLEFT;
					break;
				case 21:
					controllerAction = VEHICLE_TURRETRIGHT;
					break;
				case 22:
					controllerAction = VEHICLE_TURRETUP;
					break;
				case 23:
					controllerAction = VEHICLE_TURRETDOWN;
					break;
				case 24:
					controllerAction = -2;
					break;
				case 25:
					controllerAction = VEHICLE_LOOKLEFT;
					break;
				case 26:
					controllerAction = VEHICLE_LOOKRIGHT;
					break;
				default:
					break;
			}
		}

		// Highlight selected column(and make its text black)
		if (FrontEndMenuManager.m_nSelectedListRow == optionIdx) {
			int bgY = FrontEndMenuManager.m_nSelectedListRow * rowHeight + yStart + 1.0f;
			if (FrontEndMenuManager.m_nCurrExLayer == HOVEROPTION_LIST) {

				if (column == CONTSETUP_PED_COLUMN && FrontEndMenuManager.m_nSelectedContSetupColumn == CONTSETUP_PED_COLUMN) {
#ifdef FIX_BUGS
					FE_DrawSolidRect(Rect_Make(nextX, MENU_Y(bgY), nextX + MENU_X(CONTSETUP_BOUND_COLUMN_WIDTH),
						MENU_Y(bgY + CONTSETUP_BOUND_HIGHLIGHT_HEIGHT)), RGBA_Make(SELECTIONBORDER_COLOR.r, SELECTIONBORDER_COLOR.g, SELECTIONBORDER_COLOR.b, MenuManager_FadeIn(255)));
#else
					FE_DrawSolidRect(Rect_Make(MENU_X_LEFT_ALIGNED(210.0f), MENU_Y(bgY),
						MENU_X_LEFT_ALIGNED(400.0f), MENU_Y(bgY + CONTSETUP_BOUND_HIGHLIGHT_HEIGHT)),
						RGBA_Make(SELECTIONBORDER_COLOR.r, SELECTIONBORDER_COLOR.g, SELECTIONBORDER_COLOR.b, MenuManager_FadeIn(255)));
#endif
					Font_SetColor(RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));

				} else if (column == CONTSETUP_VEHICLE_COLUMN && FrontEndMenuManager.m_nSelectedContSetupColumn == CONTSETUP_VEHICLE_COLUMN) {
#ifdef FIX_BUGS
					FE_DrawSolidRect(Rect_Make(nextX, MENU_Y(bgY), nextX + MENU_X(CONTSETUP_BOUND_COLUMN_WIDTH),
						MENU_Y(bgY + CONTSETUP_BOUND_HIGHLIGHT_HEIGHT)), RGBA_Make(SELECTIONBORDER_COLOR.r, SELECTIONBORDER_COLOR.g, SELECTIONBORDER_COLOR.b, MenuManager_FadeIn(255)));
#else
					FE_DrawSolidRect(Rect_Make(MENU_X_LEFT_ALIGNED(410.0f), MENU_Y(bgY), MENU_X_LEFT_ALIGNED(600.0f), MENU_Y(bgY + CONTSETUP_BOUND_HIGHLIGHT_HEIGHT)),
						RGBA_Make(SELECTIONBORDER_COLOR.r, SELECTIONBORDER_COLOR.g, SELECTIONBORDER_COLOR.b, MenuManager_FadeIn(255)));
#endif
					Font_SetColor(RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
				}
			}
		}

		// Print bindings, including seperator (-) between them

		Font_SetScale(MENU_X(0.25f), MENU_Y(LISTITEM_Y_SCALE));
#ifdef FIX_BUGS
		for (; contSetOrder < MAX_SETORDERS && controllerAction >= 0; contSetOrder++) {
#else
		for (; contSetOrder < MAX_SETORDERS && controllerAction != -1; contSetOrder++) {
#endif
			wchar *settingText = ControllerConfig_GetControllerSettingTextWithOrderNumber(&ControlsManager, (e_ControllerAction)controllerAction, (eContSetOrder)contSetOrder);
			if (settingText) {
				++bindingsForThisOpt;
				if (bindingsForThisOpt > 1) {
					wchar *seperator = Text_Get(&TheText,"FEC_IBT");
					Font_SetColor(RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
					Font_PrintString(nextX, nextY, seperator);
					nextX += Font_GetStringWidth(seperator, true) + bindingMargin;
				}
				Font_PrintString(nextX, nextY, settingText);
#ifdef MORE_LANGUAGES
				if (Font_IsJapanese())
					nextX += Font_GetStringWidth_Jap(settingText) + bindingMargin;
				else
#endif
					nextX += Font_GetStringWidth(settingText, true) + bindingMargin;
			}
		}
		if (controllerAction == -1) {
			Font_SetColor(RGBA_Make(0, 0, 0, MenuManager_FadeIn(255)));
			Font_PrintString(nextX, nextY, Text_Get(&TheText,"FEC_NUS")); // not used

		} else if (controllerAction == -2) {
			Font_SetColor(RGBA_Make(0, 0, 0, MenuManager_FadeIn(255)));
			Font_PrintString(nextX, nextY, Text_Get(&TheText,"FEC_CMP")); // combo: l+r

		} else if (bindingsForThisOpt == 0) {
			FrontEndMenuManager.m_NoEmptyBinding = false;
			if (FrontEndMenuManager.m_nSelectedListRow != optionIdx) {
				Font_SetColor(RGBA_Make(0, 0, 0, MenuManager_FadeIn(255)));
				Font_PrintString(nextX, nextY, Text_Get(&TheText,"FEC_UNB")); // unbound

			} else if (FrontEndMenuManager.m_bWaitingForNewKeyBind) {
				if (column != FrontEndMenuManager.m_nSelectedContSetupColumn) {
					Font_SetColor(RGBA_Make(0, 0, 0, MenuManager_FadeIn(255)));
					Font_PrintString(nextX, nextY, Text_Get(&TheText,"FEC_UNB")); // unbound
				}
			} else {
				if (column != FrontEndMenuManager.m_nSelectedContSetupColumn) {
					Font_SetColor(RGBA_Make(0, 0, 0, MenuManager_FadeIn(255)));
				}
				Font_PrintString(nextX, nextY, Text_Get(&TheText,"FEC_UNB")); // unbound
			}
		}

		if (column == CONTSETUP_PED_COLUMN && FrontEndMenuManager.m_nSelectedContSetupColumn == CONTSETUP_PED_COLUMN ||
			column == CONTSETUP_VEHICLE_COLUMN && FrontEndMenuManager.m_nSelectedContSetupColumn == CONTSETUP_VEHICLE_COLUMN) {

			if (optionIdx == FrontEndMenuManager.m_nSelectedListRow && controllerAction != -1 && controllerAction != -2) {
				FrontEndMenuManager.m_CurrCntrlAction = controllerAction; 
				if (FrontEndMenuManager.m_bWaitingForNewKeyBind) {
					static bool showWaitingText = false;
					if (bindingsForThisOpt > 0) {
						wchar *seperator = Text_Get(&TheText,"FEC_IBT");
						Font_PrintString(nextX, nextY, seperator);
						nextX += Font_GetStringWidth(seperator, true) + bindingMargin;
					}
					static uint32 lastWaitingTextFlash = 0;
					if (Timer_GetTimeInMillisecondsPauseMode() - lastWaitingTextFlash > 150) {
						showWaitingText = !showWaitingText;
						lastWaitingTextFlash = Timer_GetTimeInMillisecondsPauseMode();
					}
					if (showWaitingText) {
						Font_SetColor(RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
						Font_PrintString(nextX, nextY, Text_Get(&TheText,"FEC_QUE")); // "???"
					}
					if (FrontEndMenuManager.m_bKeyChangeNotProcessed)
						MenuManager_DisplayHelperText("FET_CIG");
					else
						MenuManager_DisplayHelperText("FET_RIG");

					SET_FONT_FOR_LIST_ITEM

					FrontEndMenuManager.m_bKeyIsOK = true;
				} else {
					MenuManager_DisplayHelperText("FET_CIG");
					SET_FONT_FOR_LIST_ITEM

					FrontEndMenuManager.m_bKeyIsOK = false;
					FrontEndMenuManager.m_bKeyChangeNotProcessed = false;
				}
			} else if (optionIdx == FrontEndMenuManager.m_nSelectedListRow) {
				MenuManager_DisplayHelperText("FET_EIG");
				SET_FONT_FOR_LIST_ITEM
			}
		}
	}
}

void
MenuManager_DrawControllerScreenExtraText(int yStart, int xStart, int lineHeight)
{
	int extraTextStart = MenuManager_GetStartOptionsCntrlConfigScreens();
	int numOpts = MenuManager_GetNumOptionsCntrlConfigScreens();
	int spacing = MENU_X(10.0f);
	for (int i = extraTextStart; i < extraTextStart + numOpts; i++) {
		int numTextsPrinted = 0;
		int nextX = xStart;
		for (int j = 1; j < 5; j++) {
			wchar *text = ControllerConfig_GetControllerSettingTextWithOrderNumber(&ControlsManager, (e_ControllerAction)i, (eContSetOrder)j);
			if (text)
				++numTextsPrinted;

			if (text) {
				// Seperator
				if (numTextsPrinted > 1) {
					Font_PrintString(nextX, MENU_Y(yStart), Text_Get(&TheText,"FEC_IBT"));
					nextX = Font_GetStringWidth(Text_Get(&TheText,"FEC_IBT"), true) + spacing + nextX;
				}
				Font_PrintString(nextX, MENU_Y(yStart), text);
			}
			if (text)
				nextX = Font_GetStringWidth(text, true) + spacing + nextX;
		}
		if (FrontEndMenuManager.m_nCurrOption == i - extraTextStart && FrontEndMenuManager.m_bWaitingForNewKeyBind) {
			static bool waitingTextVisible = false;

			// Seperator
			if (numTextsPrinted > 0) {
				Font_PrintString(nextX, MENU_Y(yStart), Text_Get(&TheText,"FEC_IBT"));
				nextX = Font_GetStringWidth(Text_Get(&TheText,"FEC_IBT"), true) + spacing + nextX;
			}
			static uint32 lastStateChange = 0;
			if (Timer_GetTimeInMillisecondsPauseMode() - lastStateChange > 150) {
				waitingTextVisible = !waitingTextVisible;
				lastStateChange = Timer_GetTimeInMillisecondsPauseMode();
			}
			if (waitingTextVisible) {
				Font_SetColor(RGBA_Make(255, 255, 0, MenuManager_FadeIn(255)));
				Font_PrintString(nextX, MENU_Y(yStart), Text_Get(&TheText,"FEC_QUE"));
				Font_SetColor(RGBA_Make(LABEL_COLOR.r, LABEL_COLOR.g, LABEL_COLOR.b, MenuManager_FadeIn(255)));
			}
		}
		yStart += lineHeight;
	}
	wchar *error = nil;
	if (FrontEndMenuManager.DisplayComboButtonErrMsg)
		error = ControllerConfig_GetButtonComboText(&ControlsManager, (e_ControllerAction)(FrontEndMenuManager.m_nCurrOption + extraTextStart));

	if (error) {
		Font_SetColor(RGBA_Make(233, 22, 159, 255));
		Font_PrintString(xStart, MENU_Y(yStart + 10), error);
	}
}

void
MenuManager_DrawControllerSetupScreen(void)
{
	float rowHeight;
	switch (FrontEndMenuManager.m_ControlMethod) {
		case CONTROL_STANDARD:
			rowHeight = CONTSETUP_STANDARD_ROW_HEIGHT;
			break;
		case CONTROL_CLASSIC:
			rowHeight = CONTSETUP_CLASSIC_ROW_HEIGHT;
			break;
		default:
			break;
	}
	RESET_FONT_FOR_NEW_PAGE
	SET_FONT_FOR_MENU_HEADER

	// Shadow
	Font_SetColor(RGBA_Make(30, 30, 30, MenuManager_FadeIn(255)));

	if (FrontEndMenuManager.m_ControlMethod == CONTROL_STANDARD)
		Font_PrintString(SCREEN_STRETCH_FROM_RIGHT(MENUHEADER_POS_X) - MENU_X(7.f), SCREEN_SCALE_Y(MENUHEADER_POS_Y + 7.f), Text_Get(&TheText,"FET_STI"));
	else if (FrontEndMenuManager.m_ControlMethod == CONTROL_CLASSIC)
		Font_PrintString(SCREEN_STRETCH_FROM_RIGHT(MENUHEADER_POS_X) - MENU_X(7.f), SCREEN_SCALE_Y(MENUHEADER_POS_Y + 7.f), Text_Get(&TheText,"FET_CTI"));

	// Real header
	Font_SetColor(RGBA_Make(HEADER_COLOR.r, HEADER_COLOR.g, HEADER_COLOR.b, MenuManager_FadeIn(255)));

	if (FrontEndMenuManager.m_ControlMethod == CONTROL_STANDARD)
		Font_PrintString(SCREEN_STRETCH_FROM_RIGHT(MENUHEADER_POS_X), SCREEN_SCALE_Y(MENUHEADER_POS_Y), Text_Get(&TheText,"FET_STI"));
	else if (FrontEndMenuManager.m_ControlMethod == CONTROL_CLASSIC)
		Font_PrintString(SCREEN_STRETCH_FROM_RIGHT(MENUHEADER_POS_X), SCREEN_SCALE_Y(MENUHEADER_POS_Y), Text_Get(&TheText,"FET_CTI"));

	wchar *actionTexts[33];
	actionTexts[0] = Text_Get(&TheText,"FEC_FIR");
	actionTexts[1] = Text_Get(&TheText,"FEC_NWE");
	actionTexts[2] = Text_Get(&TheText,"FEC_PWE");
	actionTexts[3] = Text_Get(&TheText,"FEC_FOR");
	actionTexts[4] = Text_Get(&TheText,"FEC_BAC");
	actionTexts[5] = Text_Get(&TheText,"FEC_LEF");
	actionTexts[6] = Text_Get(&TheText,"FEC_RIG");
	actionTexts[7] = Text_Get(&TheText,"FEC_ZIN");
	actionTexts[8] = Text_Get(&TheText,"FEC_ZOT");
	actionTexts[9] = Text_Get(&TheText,"FEC_EEX");
	actionTexts[10] = Text_Get(&TheText,"FEC_RAD");
	actionTexts[11] = Text_Get(&TheText,"FEC_HRN");
	actionTexts[12] = Text_Get(&TheText,"FEC_SUB");
	actionTexts[13] = Text_Get(&TheText,"FEC_CMR");
	actionTexts[14] = Text_Get(&TheText,"FEC_JMP");
	actionTexts[15] = Text_Get(&TheText,"FEC_SPN");
	actionTexts[16] = Text_Get(&TheText,"FEC_HND");
	actionTexts[17] = Text_Get(&TheText,"FEC_TAR");
	actionTexts[18] = Text_Get(&TheText,"FEC_CRO");
	actionTexts[19] = Text_Get(&TheText,"FEC_ANS");
	if (FrontEndMenuManager.m_ControlMethod == CONTROL_CLASSIC) {
		actionTexts[20] = Text_Get(&TheText,"FEC_TFL");
		actionTexts[21] = Text_Get(&TheText,"FEC_TFR");
		actionTexts[22] = Text_Get(&TheText,"FEC_TFU");
		actionTexts[23] = Text_Get(&TheText,"FEC_TFD");
		actionTexts[24] = Text_Get(&TheText,"FEC_LBA");
		actionTexts[25] = Text_Get(&TheText,"FEC_LOL");
		actionTexts[26] = Text_Get(&TheText,"FEC_LOR");
		actionTexts[27] = Text_Get(&TheText,"FEC_LUD");
		actionTexts[28] = Text_Get(&TheText,"FEC_LDU");
		actionTexts[29] = Text_Get(&TheText,"FEC_NTR");
		actionTexts[30] = Text_Get(&TheText,"FEC_PTT");
		actionTexts[31] = Text_Get(&TheText,"FEC_CEN");
		actionTexts[32] = nil;
	} else {
		actionTexts[20] = Text_Get(&TheText,"FEC_TFL");
		actionTexts[21] = Text_Get(&TheText,"FEC_TFR");
		actionTexts[22] = Text_Get(&TheText,"FEC_TFU");
		actionTexts[23] = Text_Get(&TheText,"FEC_TFD");
		actionTexts[24] = Text_Get(&TheText,"FEC_LBA");
		actionTexts[25] = Text_Get(&TheText,"FEC_LOL");
		actionTexts[26] = Text_Get(&TheText,"FEC_LOR");
		actionTexts[27] = nil;
	}

	// Blue panel background
	FE_DrawSolidRect(Rect_Make(MENU_X_LEFT_ALIGNED(CONTSETUP_LIST_LEFT), MENU_Y(CONTSETUP_LIST_TOP),
		MENU_X_RIGHT_ALIGNED(CONTSETUP_LIST_RIGHT), SCREEN_SCALE_FROM_BOTTOM(CONTSETUP_LIST_BOTTOM)),
		RGBA_Make(LIST_BACKGROUND_COLOR.r, LIST_BACKGROUND_COLOR.g, LIST_BACKGROUND_COLOR.b, MenuManager_FadeIn(LIST_BACKGROUND_COLOR.a)));

	if (FrontEndMenuManager.m_nCurrExLayer == HOVEROPTION_LIST)
		Font_SetColor(RGBA_Make(SELECTEDMENUOPTION_COLOR.r, SELECTEDMENUOPTION_COLOR.g, SELECTEDMENUOPTION_COLOR.b, MenuManager_FadeIn(255)));
	else
		Font_SetColor(RGBA_Make(MENUOPTION_COLOR.r, MENUOPTION_COLOR.g, MENUOPTION_COLOR.b, MenuManager_FadeIn(255)));

	// List header
	Font_SetFontStyle(FONT_LOCALE(FONT_HEADING));
	Font_SetScale(MENU_X(MENUACTION_SCALE_MULT), MENU_Y(MENUACTION_SCALE_MULT));
	Font_SetRightJustifyOff();
	Font_SetDropShadowPosition(2);
	Font_SetDropColor(RGBA_Make(0, 0, 0, MenuManager_FadeIn(255)));
	Font_PrintString(MENU_X_LEFT_ALIGNED(CONTSETUP_COLUMN_2_X), MENU_Y(CONTSETUP_LIST_TOP), Text_Get(&TheText,"FET_CFT"));
	Font_PrintString(MENU_X_LEFT_ALIGNED(CONTSETUP_COLUMN_3_X), MENU_Y(CONTSETUP_LIST_TOP), Text_Get(&TheText,"FET_CCR"));
	Font_SetDropShadowPosition(0);
	SET_FONT_FOR_LIST_ITEM

	int yStart;
	if (FrontEndMenuManager.m_ControlMethod == CONTROL_CLASSIC)
		yStart = CONTSETUP_LIST_TOP + 18;
	else
		yStart = CONTSETUP_LIST_TOP + 21;

	float optionYBottom = yStart + rowHeight;
	for (int i = 0; i < ARRAY_SIZE(actionTexts); ++i) {
		wchar *actionText = actionTexts[i];
		if (!actionText)
			break;

		if (!FrontEndMenuManager.m_bWaitingForNewKeyBind) {
			if (FrontEndMenuManager.m_nMousePosX > MENU_X_LEFT_ALIGNED(CONTSETUP_LIST_LEFT - 10.0f) &&
				FrontEndMenuManager.m_nMousePosX < MENU_X_LEFT_ALIGNED(CONTSETUP_COLUMN_3_X + CONTSETUP_BOUND_COLUMN_WIDTH)) {

				if (FrontEndMenuManager.m_nMousePosY > MENU_Y(i * rowHeight + yStart) && FrontEndMenuManager.m_nMousePosY < MENU_Y(i * rowHeight + optionYBottom)) {
						FrontEndMenuManager.m_nOptionMouseHovering = i;
						if (FrontEndMenuManager.m_nMouseOldPosX != FrontEndMenuManager.m_nMousePosX || FrontEndMenuManager.m_nMouseOldPosY != FrontEndMenuManager.m_nMousePosY) {
							FrontEndMenuManager.m_nCurrExLayer = HOVEROPTION_LIST;
							FrontEndMenuManager.m_nSelectedListRow = i;

							// why different number for 3rd column hovering X?? this function is a mess
#ifdef FIX_BUGS
							if (FrontEndMenuManager.m_nMousePosX > MENU_X_LEFT_ALIGNED(0.0f) && FrontEndMenuManager.m_nMousePosX < MENU_X_LEFT_ALIGNED(CONTSETUP_COLUMN_2_X + CONTSETUP_BOUND_COLUMN_WIDTH)) {
#else
							if (FrontEndMenuManager.m_nMousePosX > MENU_X_LEFT_ALIGNED(0.0f) && FrontEndMenuManager.m_nMousePosX < MENU_X_LEFT_ALIGNED(370.0f)) {
#endif
								FrontEndMenuManager.m_nSelectedContSetupColumn = CONTSETUP_PED_COLUMN;
#ifdef FIX_BUGS
							} else if (FrontEndMenuManager.m_nMousePosX > MENU_X_LEFT_ALIGNED(CONTSETUP_COLUMN_2_X + CONTSETUP_BOUND_COLUMN_WIDTH) && FrontEndMenuManager.m_nMousePosX < SCREEN_WIDTH) {
#else
							} else if (FrontEndMenuManager.m_nMousePosX > MENU_X_LEFT_ALIGNED(370.0f) && FrontEndMenuManager.m_nMousePosX < SCREEN_WIDTH) {
#endif
								FrontEndMenuManager.m_nSelectedContSetupColumn = CONTSETUP_VEHICLE_COLUMN;
							}
						}
						// what??
						if (FrontEndMenuManager.m_nHoverOption == HOVEROPTION_SKIN) {
							if (i == FrontEndMenuManager.m_nSelectedListRow) {
								FrontEndMenuManager.m_nHoverOption = HOVEROPTION_NOT_HOVERING;
								FrontEndMenuManager.m_bWaitingForNewKeyBind = true;
								FrontEndMenuManager.m_bStartWaitingForKeyBind = true;
								FrontEndMenuManager.pControlEdit = &FrontEndMenuManager.m_KeyPressedCode;
							}
						} else
							FrontEndMenuManager.m_nHoverOption = HOVEROPTION_NOT_HOVERING;
				}
			}
		}
		if (FrontEndMenuManager.m_nSelectedListRow != i)
			Font_SetColor(RGBA_Make(MENUOPTION_COLOR.r, MENUOPTION_COLOR.g, MENUOPTION_COLOR.b, MenuManager_FadeIn(255)));
		else if (FrontEndMenuManager.m_nCurrExLayer == HOVEROPTION_LIST)
			Font_SetColor(RGBA_Make(SELECTEDMENUOPTION_COLOR.r, SELECTEDMENUOPTION_COLOR.g, SELECTEDMENUOPTION_COLOR.b, MenuManager_FadeIn(255)));

		Font_SetRightJustifyOff();
		if (FrontEndMenuManager.m_PrefsLanguage == LANGUAGE_GERMAN && (i == 20 || i == 21 || i == 22 || i == 23))
			Font_SetScale(MENU_X(0.32f), MENU_Y(LISTITEM_Y_SCALE));
		else
			Font_SetScale(MENU_X(LISTITEM_X_SCALE), MENU_Y(LISTITEM_Y_SCALE));

		Font_PrintString(MENU_X_LEFT_ALIGNED(CONTSETUP_COLUMN_1_X), MENU_Y(i * rowHeight + yStart), actionText);
	}
	MenuManager_DrawControllerBound(yStart, MENU_X_LEFT_ALIGNED(CONTSETUP_COLUMN_2_X), rowHeight, CONTSETUP_PED_COLUMN);
	MenuManager_DrawControllerBound(yStart, MENU_X_LEFT_ALIGNED(CONTSETUP_COLUMN_3_X), rowHeight, CONTSETUP_VEHICLE_COLUMN);

	if (!FrontEndMenuManager.m_bWaitingForNewKeyBind) {
		Font_SetScale(MENU_X(BIGTEXT_X_SCALE), MENU_Y(BIGTEXT_Y_SCALE));

		if ((FrontEndMenuManager.m_nMousePosX > MENU_X_RIGHT_ALIGNED(CONTSETUP_BACK_RIGHT) - Font_GetStringWidth(Text_Get(&TheText,"FEDS_TB"), true)
			&& FrontEndMenuManager.m_nMousePosX < MENU_X_RIGHT_ALIGNED(CONTSETUP_BACK_RIGHT) && FrontEndMenuManager.m_nMousePosY > SCREEN_SCALE_FROM_BOTTOM(CONTSETUP_BACK_BOTTOM)
			&& FrontEndMenuManager.m_nMousePosY < SCREEN_SCALE_FROM_BOTTOM(CONTSETUP_BACK_BOTTOM - CONTSETUP_BACK_HEIGHT)) || FrontEndMenuManager.m_nCurrExLayer == HOVEROPTION_BACK) {
			FrontEndMenuManager.m_nHoverOption = HOVEROPTION_BACK;

		} else if (FrontEndMenuManager.m_nMousePosX > MENU_X_LEFT_ALIGNED(CONTSETUP_LIST_LEFT - 10.0f) && FrontEndMenuManager.m_nMousePosX < MENU_X_LEFT_ALIGNED(CONTSETUP_COLUMN_3_X + CONTSETUP_BOUND_COLUMN_WIDTH)
			&& FrontEndMenuManager.m_nMousePosY > MENU_Y(CONTSETUP_LIST_TOP - 10.0f) && FrontEndMenuManager.m_nMousePosY < SCREEN_SCALE_FROM_BOTTOM(CONTSETUP_LIST_BOTTOM)) {
			FrontEndMenuManager.m_nHoverOption = HOVEROPTION_LIST;

		} else {
			FrontEndMenuManager.m_nHoverOption = HOVEROPTION_NOT_HOVERING;
		}
	}

	// Back button and it's shadow
	Font_SetFontStyle(FONT_LOCALE(FONT_HEADING));
	Font_SetScale(MENU_X(BIGTEXT_X_SCALE), MENU_Y(BIGTEXT_Y_SCALE));
	Font_SetRightJustifyOn();
	Font_SetDropShadowPosition(2);
	Font_SetDropColor(RGBA_Make(0, 0, 0, MenuManager_FadeIn(255)));
	Font_SetColor(RGBA_Make(MENUOPTION_COLOR.r, MENUOPTION_COLOR.g, MENUOPTION_COLOR.b, MenuManager_FadeIn(255)));
	Font_PrintString(MENU_X_RIGHT_ALIGNED(CONTSETUP_BACK_RIGHT - 2.0f), SCREEN_SCALE_FROM_BOTTOM(CONTSETUP_BACK_BOTTOM - 4.0f), Text_Get(&TheText,"FEDS_TB"));
}

void
MenuManager_DrawFrontEnd(void)
{
	Font_SetAlphaFade(255.0f);
	// Preserve the original operation through the C sprite interface
	Sprite2d_InitPerFrame();
	Font_InitPerFrame();
	MenuManager_SetFrontEndRenderStates();
	FrontEndMenuManager.m_NoEmptyBinding = true;

	if (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_NONE) {
		if (FrontEndMenuManager.m_bGameNotLoaded) {
#ifdef START_FROM_LAST_SAVE
			FrontEndMenuManager.m_nCurrScreen = (b_SavesExist ? MENUPAGE_START_MENU_RESUME : MENUPAGE_START_MENU);
#else
			FrontEndMenuManager.m_nCurrScreen = MENUPAGE_START_MENU;
#endif
		} else {
			FrontEndMenuManager.m_nCurrScreen = MENUPAGE_PAUSE_MENU;
		}
		SETUP_SCROLLING(FrontEndMenuManager.m_nCurrScreen)
	}

	if (FrontEndMenuManager.m_nCurrOption == 0 && aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[0].m_Action == MENUACTION_LABEL)
		FrontEndMenuManager.m_nCurrOption = 1;

	if (FrontEndMenuManager.m_firstStartCounter == 255 && FrontEndMenuManager.m_nMenuFadeAlpha == 255)
		FrontEndMenuManager.bMenuChangeOngoing = false;

	MenuManager_DrawBackground(false);
}

void
MenuManager_DrawBackground(bool transitionCall)
{
	if (!FrontEndMenuManager.m_bSpritesLoaded)
		return;

	MenuManager_SetFrontEndRenderStates();

	if (FrontEndMenuManager.m_firstStartCounter < 255) {
		FE_DrawSolidRect(Rect_Make(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT), RGBA_Make(0, 0, 0, 255));
	}

	if (FrontEndMenuManager.m_nMenuFadeAlpha != 0) {

		if (FrontEndMenuManager.m_nMenuFadeAlpha < 255) {

			MenuTrapezoid_Translate(&menuBg, FrontEndMenuManager.m_nMenuFadeAlpha);
			MenuManager_SetFrontEndRenderStates();
			FE_SpriteDrawRect(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_BACKGROUND]),Rect_Make(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT), RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
			if (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_MAP)
				MenuManager_PrintMap();

			// Left border
			FE_Draw2DPolygon(SCREEN_STRETCH_X(menuBg.bottomLeft_x), SCREEN_STRETCH_Y(menuBg.bottomLeft_y), 0.0f, SCREEN_HEIGHT,
				SCREEN_STRETCH_X(menuBg.topLeft_x), SCREEN_STRETCH_Y(menuBg.topLeft_y), 0.0f, 0.0f, RGBA_Make(0, 0, 0, 255));

			// Top border
			FE_Draw2DPolygon(SCREEN_STRETCH_X(menuBg.topRight_x), SCREEN_STRETCH_Y(menuBg.topRight_y), 
				SCREEN_STRETCH_X(menuBg.topLeft_x), SCREEN_STRETCH_Y(menuBg.topLeft_y), SCREEN_WIDTH, 0.0f, 0.0f, 0.0f, RGBA_Make(0, 0, 0, 255));

			// Bottom border
			FE_Draw2DPolygon(SCREEN_WIDTH, SCREEN_HEIGHT, 0.0f, SCREEN_HEIGHT, SCREEN_STRETCH_X(menuBg.bottomRight_x), SCREEN_STRETCH_Y(menuBg.bottomRight_y),
				SCREEN_STRETCH_X(menuBg.bottomLeft_x), SCREEN_STRETCH_Y(menuBg.bottomLeft_y), RGBA_Make(0, 0, 0, 255));

			// Right border
			FE_Draw2DPolygon(SCREEN_WIDTH, SCREEN_HEIGHT, SCREEN_STRETCH_X(menuBg.bottomRight_x), SCREEN_STRETCH_Y(menuBg.bottomRight_y),
				SCREEN_WIDTH, 0.0f, SCREEN_STRETCH_X(menuBg.topRight_x), SCREEN_STRETCH_Y(menuBg.topRight_y), RGBA_Make(0, 0, 0, 255));
		} else {
			FrontEndMenuManager.m_nMenuFadeAlpha = 255;
			FrontEndMenuManager.m_firstStartCounter = 255;
			FE_SpriteDrawRect(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_BACKGROUND]),Rect_Make(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT), RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
			if (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_MAP)
				MenuManager_PrintMap();

			// Left border
			FE_Draw2DPolygon(SCREEN_STRETCH_X(menuBg.bottomLeft_x), SCREEN_STRETCH_Y(menuBg.bottomLeft_y), 0.0f, SCREEN_HEIGHT,
				SCREEN_STRETCH_X(menuBg.topLeft_x), SCREEN_STRETCH_Y(menuBg.topLeft_y), 0.0f, 0.0f, RGBA_Make(0, 0, 0, 255));

			// Top border
			FE_Draw2DPolygon(SCREEN_STRETCH_X(menuBg.topRight_x), SCREEN_STRETCH_Y(menuBg.topRight_y),
				SCREEN_STRETCH_X(menuBg.topLeft_x), SCREEN_STRETCH_Y(menuBg.topLeft_y), SCREEN_WIDTH, 0.0f, 0.0f, 0.0f, RGBA_Make(0, 0, 0, 255));

			// Bottom border
			FE_Draw2DPolygon(SCREEN_WIDTH, SCREEN_HEIGHT, 0.0f, SCREEN_HEIGHT, SCREEN_STRETCH_X(menuBg.bottomRight_x), SCREEN_STRETCH_Y(menuBg.bottomRight_y),
				SCREEN_STRETCH_X(menuBg.bottomLeft_x), SCREEN_STRETCH_Y(menuBg.bottomLeft_y), RGBA_Make(0, 0, 0, 255));

			// Right border
			FE_Draw2DPolygon(SCREEN_WIDTH, SCREEN_HEIGHT, SCREEN_STRETCH_X(menuBg.bottomRight_x), SCREEN_STRETCH_Y(menuBg.bottomRight_y),
				SCREEN_WIDTH, 0.0f, SCREEN_STRETCH_X(menuBg.topRight_x), SCREEN_STRETCH_Y(menuBg.topRight_y), RGBA_Make(0, 0, 0, 255));
		}
	} else {
		MenuTrapezoid_SaveCurrentCoors(&menuBg);
		switch (FrontEndMenuManager.m_nCurrScreen) {
			case MENUPAGE_STATS:
				menuBg.topLeft_x = 70.0f;
				menuBg.topLeft_y = 75.0f;
				menuBg.topRight_x = 550.0f;
				menuBg.topRight_y = 16.0f;
				menuBg.bottomLeft_x = 74.0f;
				menuBg.bottomLeft_y = 354.0f;
				menuBg.bottomRight_x = 581.0f;
				menuBg.bottomRight_y = 340.0f;
				break;
			case MENUPAGE_SOUND_SETTINGS:
				menuBg.topLeft_x = 26.0f;
				menuBg.topLeft_y = 59.0f;
				menuBg.topRight_x = 629.0f;
				menuBg.topRight_y = 29.0f;
				menuBg.bottomLeft_x = 15.0f;
				menuBg.bottomLeft_y = 438.0f;
				menuBg.bottomRight_x = 610.0f;
				menuBg.bottomRight_y = 410.0f;
				break;
			case MENUPAGE_SKIN_SELECT:
			case MENUPAGE_KEYBOARD_CONTROLS:
				menuBg.topLeft_x = 14.0f;
				menuBg.topLeft_y = 39.0f;
				menuBg.topRight_x = 636.0f;
				menuBg.topRight_y = 29.0f;
				menuBg.bottomLeft_x = 15.0f;
				menuBg.bottomLeft_y = 426.0f;
				menuBg.bottomRight_x = 630.0f;
				menuBg.bottomRight_y = 398.0f;
				break;
			case MENUPAGE_BRIEFS:
			case MENUPAGE_DISPLAY_SETTINGS:
			case MENUPAGE_MAP:
			case MENUPAGE_CHOOSE_LOAD_SLOT:
			case MENUPAGE_CHOOSE_DELETE_SLOT:
			case MENUPAGE_CHOOSE_SAVE_SLOT:
			case MENUPAGE_MOUSE_CONTROLS:
				menuBg.topLeft_x = 26.0f;
				menuBg.topLeft_y = 59.0f;
				menuBg.topRight_x = 629.0f;
				menuBg.topRight_y = 29.0f;
				menuBg.bottomLeft_x = 15.0f;
				menuBg.bottomLeft_y = 426.0f;
				menuBg.bottomRight_x = 610.0f;
				menuBg.bottomRight_y = 398.0f;
				break;
			default:
#ifdef CUSTOM_FRONTEND_OPTIONS
				if (aScreens[FrontEndMenuManager.m_nCurrScreen].layout && aScreens[FrontEndMenuManager.m_nCurrScreen].layout->noInvasiveBorders) {
					// Taken from the case above
					menuBg.topLeft_x = 26.0f;
					menuBg.topLeft_y = 59.0f;
					menuBg.topRight_x = 629.0f;
					menuBg.topRight_y = 29.0f;
					menuBg.bottomLeft_x = 15.0f;
					menuBg.bottomLeft_y = 426.0f;
					menuBg.bottomRight_x = 610.0f;
					menuBg.bottomRight_y = 398.0f;
					break;
				}
#endif
				menuBg.topLeft_x = General_GetRandomNumber() % 40 + 65;
				menuBg.topLeft_y = General_GetRandomNumber() % 40 + 21;
				menuBg.topRight_x = General_GetRandomNumber() % 40 + 568;
				menuBg.topRight_y = General_GetRandomNumber() % 40 + 44;
				menuBg.bottomLeft_x = General_GetRandomNumber() % 40 + 36;
				menuBg.bottomLeft_y = General_GetRandomNumber() % 40 + 382;
				menuBg.bottomRight_x = General_GetRandomNumber() % 40 + 593;
				menuBg.bottomRight_y = General_GetRandomNumber() % 40 + 342;
				break;
		}

		MenuTrapezoid_UpdateMultipliers(&menuBg);
		if (FrontEndMenuManager.m_firstStartCounter == 255)
			FrontEndMenuManager.m_nOptionHighlightTransitionBlend = 0;
	}

	static uint32 LastFade = 0;

	if (FrontEndMenuManager.m_nMenuFadeAlpha < 255) {
		static uint8 forceFadeInCounter = 0;	
		if (Timer_GetTimeInMillisecondsPauseMode() - LastFade > 30
			|| forceFadeInCounter > 30
			) {
			FrontEndMenuManager.m_nMenuFadeAlpha += 20;
			if (FrontEndMenuManager.m_firstStartCounter < 255) {
				// Delegate the next counter value to the C implementation
				FrontEndMenuManager.m_firstStartCounter = Menu_NextFirstStartCounter(FrontEndMenuManager.m_firstStartCounter);
			}
			LastFade = Timer_GetTimeInMillisecondsPauseMode();
#ifdef FIX_BUGS
			forceFadeInCounter = 0;
#endif
		}
#ifdef FIX_BUGS
		forceFadeInCounter += Timer_GetLogicalFramesPassed();
#else
		forceFadeInCounter++;
#endif
	} else if (FrontEndMenuManager.m_nMenuFadeAlpha > 255)
		FrontEndMenuManager.m_nMenuFadeAlpha = 255;

	if (!transitionCall && FrontEndMenuManager.m_firstStartCounter == 255) {
		int actualAlpha = FrontEndMenuManager.m_nMenuFadeAlpha;
		if (actualAlpha < 255) {
			int actualScreen = FrontEndMenuManager.m_nCurrScreen;
			MenuManager_SetFrontEndRenderStates();
			FrontEndMenuManager.m_nCurrScreen = FrontEndMenuManager.m_nPrevScreen;
			FrontEndMenuManager.m_nMenuFadeAlpha = 255 - FrontEndMenuManager.m_nMenuFadeAlpha;
			switch (FrontEndMenuManager.m_nCurrScreen) {
				case MENUPAGE_SKIN_SELECT:
					MenuManager_DrawPlayerSetupScreen(false);
					break;
				case MENUPAGE_KEYBOARD_CONTROLS:
					MenuManager_DrawControllerSetupScreen();
					break;
				case MENUPAGE_OUTRO:
					MenuManager_DrawQuitGameScreen();
					break;
				default:
					MenuManager_DrawStandardMenus(false);
					break;
			}
			FrontEndMenuManager.m_nCurrScreen = actualScreen;
			FrontEndMenuManager.m_nMenuFadeAlpha = actualAlpha;
		}
	}

	switch (FrontEndMenuManager.m_nCurrScreen) {
		case MENUPAGE_SKIN_SELECT:
			MenuManager_DrawPlayerSetupScreen(true);
			break;
		case MENUPAGE_KEYBOARD_CONTROLS:
			MenuManager_DrawControllerSetupScreen();
			break;
		case MENUPAGE_OUTRO:
			MenuManager_DrawQuitGameScreen();
			break;
		default:
			MenuManager_DrawStandardMenus(true);
			break;
	}

	Font_DrawFonts();
	MenuManager_SetFrontEndRenderStates();

	if (FrontEndMenuManager.m_nCurrScreen != MENUPAGE_OUTRO)
		if (FrontEndMenuManager.m_firstStartCounter == 255) {
			FE_SpriteDrawRect(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_VCLOGO]),Rect_Make(SCREEN_STRETCH_X(27.0f), MENU_Y(8.0f), SCREEN_STRETCH_X(27.0f) + MENU_X(130.f), MENU_Y(138.0f)), RGBA_Make(255, 255, 255, 255));
		} else {
			FE_SpriteDrawRect(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_VCLOGO]),Rect_Make(SCREEN_STRETCH_X(27.0f), MENU_Y(8.0f), SCREEN_STRETCH_X(27.0f) + MENU_X(130.f), MENU_Y(138.0f)), RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
		}

	if (FrontEndMenuManager.m_ShowEmptyBindingError) {
		static uint32 lastBindingError;
		static bool lastBindingError_inited = false;
		// Set it on the first call
		if (!lastBindingError_inited) { lastBindingError = Timer_GetTimeInMillisecondsPauseMode(); lastBindingError_inited = true; }
		static bool bindingErrorShown = false;
		if (bindingErrorShown) {
			lastBindingError = Timer_GetTimeInMillisecondsPauseMode();
			bindingErrorShown = false;
		}
		MenuManager_SmallMessageScreen("FEC_ERI");
		Font_DrawFonts();
		if (Timer_GetTimeInMillisecondsPauseMode() - lastBindingError > 4000) {
			FrontEndMenuManager.m_ShowEmptyBindingError = false;
			bindingErrorShown = true;
		}
	}

	if (FrontEndMenuManager.m_bShowMouse) {
		CRect mouse = Rect_Make(0.0f, 0.0f, MENU_X(35.0f), MENU_Y(35.0f));
		CRect shad = Rect_Make(MENU_X(10.0f), MENU_Y(3.0f), MENU_X(45.0f), MENU_Y(38.0f));

		Rect_Translate(&mouse, FrontEndMenuManager.m_nMousePosX, FrontEndMenuManager.m_nMousePosY);
		Rect_Translate(&shad, FrontEndMenuManager.m_nMousePosX, FrontEndMenuManager.m_nMousePosY);
		FE_SpriteDrawRect(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_MOUSE]),shad, RGBA_Make(100, 100, 100, 50));
		FE_SpriteDrawRect(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_MOUSE]),mouse, RGBA_Make(255, 255, 255, 255));
	}
}

void
MenuManager_DrawPlayerSetupScreen(bool activeScreen)
{
	RESET_FONT_FOR_NEW_PAGE

	// lstrcpy's changed with strcpy
	if (!FrontEndMenuManager.m_bSkinsEnumerated) {
		OutputDebugString("Enumerating skin filenames from skins...");
		FrontEndMenuManager.m_pSkinListHead.nextSkin = nil;
		FrontEndMenuManager.m_pSelectedSkin = &FrontEndMenuManager.m_pSkinListHead;
		// Allocate the default skin node without invoking C++ new.
		FrontEndMenuManager.m_pSelectedSkin->nextSkin = (tSkinInfo*)malloc(sizeof(tSkinInfo));
		assert(FrontEndMenuManager.m_pSelectedSkin->nextSkin);
		memset(FrontEndMenuManager.m_pSelectedSkin->nextSkin, 0, sizeof(tSkinInfo));
		FrontEndMenuManager.m_pSelectedSkin = FrontEndMenuManager.m_pSelectedSkin->nextSkin;
		FrontEndMenuManager.m_pSelectedSkin->skinId = 0;
		strcpy(FrontEndMenuManager.m_pSelectedSkin->skinNameOriginal, DEFAULT_SKIN_NAME);
		strcpy(FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed, UnicodeToAscii(Text_Get(&TheText,"FET_DSN")));
		int nextSkinId = 1;
		FrontEndMenuManager.m_pSelectedSkin->nextSkin = nil;

		WIN32_FIND_DATA FindFileData;
		SYSTEMTIME SystemTime;
		HANDLE handle = FindFirstFile("skins\\*.bmp", &FindFileData);
		for (int i = 1; handle != INVALID_HANDLE_VALUE && i; i = FindNextFile(handle, &FindFileData)) {
			if (strcmp(FindFileData.cFileName, DEFAULT_SKIN_NAME) != 0) {
				// Allocate the enumerated skin node without invoking C++ new.
				FrontEndMenuManager.m_pSelectedSkin->nextSkin = (tSkinInfo*)malloc(sizeof(tSkinInfo));
				assert(FrontEndMenuManager.m_pSelectedSkin->nextSkin);
				memset(FrontEndMenuManager.m_pSelectedSkin->nextSkin, 0, sizeof(tSkinInfo));
				FrontEndMenuManager.m_pSelectedSkin = FrontEndMenuManager.m_pSelectedSkin->nextSkin;
				FrontEndMenuManager.m_pSelectedSkin->skinId = nextSkinId;
				strcpy(FrontEndMenuManager.m_pSelectedSkin->skinNameOriginal, FindFileData.cFileName);
				strcpy(FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed, FindFileData.cFileName);
				FileTimeToSystemTime(&FindFileData.ftLastWriteTime, &SystemTime);
				GetDateFormat(LOCALE_USER_DEFAULT, DATE_SHORTDATE, &SystemTime, 0, FrontEndMenuManager.m_pSelectedSkin->date, 255);
				++nextSkinId;
				FrontEndMenuManager.m_pSelectedSkin->nextSkin = nil;
			}
		}
		FindClose(handle);
		FrontEndMenuManager.m_nSkinsTotal = nextSkinId;
		char nameTemp[256];
		for (FrontEndMenuManager.m_pSelectedSkin = FrontEndMenuManager.m_pSkinListHead.nextSkin; FrontEndMenuManager.m_pSelectedSkin; FrontEndMenuManager.m_pSelectedSkin = FrontEndMenuManager.m_pSelectedSkin->nextSkin) {
			// Drop extension
			int oldLength = (int)strlen(FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed);
			FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed[oldLength - 4] = '\0';
			FrontEndMenuManager.m_pSelectedSkin->skinNameOriginal[oldLength - 4] = '\0';

			// Fill to 40 bytes-39 chars, idk why. This is done in sepearate function in game.
			strncpy(nameTemp, FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed, 39); // game doesn't do that, but in our day strncpy to same string is forbidden
			strncpy(FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed, nameTemp, 39);
			if (oldLength - 4 > 39)
				FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed[39] = '\0';

			// Make string lowercase, except first letter
			strlwr(FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed);
			strncpy(nameTemp, FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed, 1);
			strupr(nameTemp);
			strncpy(FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed, nameTemp, 1);

			// Change some chars
#ifdef FIX_BUGS
			for (int k = 0; FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed[k] != '\0'; ++k) {
#else
			for (int k = 0; FrontEndMenuManager.m_pSelectedSkin->skinNameOriginal[k] != '\0'; ++k) {
#endif
				if (!strncmp(&FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed[k], "_", 1))
					strncpy(&FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed[k], " ", 1);
				if (!strncmp(&FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed[k], "@", 1))
					strncpy(&FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed[k], " ", 1);
				if (!strncmp(&FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed[k], "{", 1))
					strncpy(&FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed[k], "(", 1);
				if (!strncmp(&FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed[k], "}", 1))
					strncpy(&FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed[k], ")", 1);
				if (!strncmp(&FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed[k], "£", 1))
					strncpy(&FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed[k], "$", 1);
			}

			// Make letters after whitespace uppercase
			for (int l = 0; FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed[l] != '\0'; ++l) {
				if (!strncmp(&FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed[l], " ", 1)) {
					if (FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed[l + 1]) {
						strncpy(nameTemp, &FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed[l + 1], 1);
						strupr(nameTemp);
						strncpy(&FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed[l + 1], nameTemp, 1);
					}
				}
			}
		}
		OutputDebugString("Finished enumerating skin files.");
		FrontEndMenuManager.m_bSkinsEnumerated = true;
	}
	FE_DrawSolidRect(Rect_Make(MENU_X_LEFT_ALIGNED(PLAYERSETUP_LIST_LEFT), MENU_Y(PLAYERSETUP_LIST_TOP),
		MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT), SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM)), RGBA_Make(LIST_BACKGROUND_COLOR.r, LIST_BACKGROUND_COLOR.g, LIST_BACKGROUND_COLOR.b, MenuManager_FadeIn(LIST_BACKGROUND_COLOR.a)));

	SET_FONT_FOR_MENU_HEADER
	Font_SetColor(RGBA_Make(30, 30, 30, MenuManager_FadeIn(255)));
	Font_PrintString(SCREEN_STRETCH_FROM_RIGHT(MENUHEADER_POS_X) - MENU_X(7.f), SCREEN_SCALE_Y(MENUHEADER_POS_Y + 7.f), Text_Get(&TheText,"FET_PS"));

	Font_SetColor(RGBA_Make(HEADER_COLOR.r, HEADER_COLOR.g, HEADER_COLOR.b, MenuManager_FadeIn(255)));
	Font_PrintString(SCREEN_STRETCH_FROM_RIGHT(MENUHEADER_POS_X), SCREEN_SCALE_Y(MENUHEADER_POS_Y), Text_Get(&TheText,"FET_PS"));

	// Header (Skin - Date)
	if (FrontEndMenuManager.m_nCurrExLayer == HOVEROPTION_LIST) {
		Font_SetColor(RGBA_Make(SELECTEDMENUOPTION_COLOR.r, SELECTEDMENUOPTION_COLOR.g, SELECTEDMENUOPTION_COLOR.b, MenuManager_FadeIn(255)));
	} else {
		Font_SetColor(RGBA_Make(MENUOPTION_COLOR.r, MENUOPTION_COLOR.g, MENUOPTION_COLOR.b, MenuManager_FadeIn(255)));
	}
	Font_SetDropShadowPosition(2);
	Font_SetDropColor(RGBA_Make(0, 0, 0, 255));
	Font_SetScale(MENU_X(MENUACTION_SCALE_MULT), MENU_Y(MENUACTION_SCALE_MULT));
	Font_SetRightJustifyOn();
	Font_PrintString(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_DATE_COLUMN_RIGHT), MENU_Y(PLAYERSETUP_LIST_TOP), Text_Get(&TheText,"FES_DAT"));
	switch (FrontEndMenuManager.m_PrefsLanguage) {
		case LANGUAGE_FRENCH:
		case LANGUAGE_SPANISH:
			Font_SetScale(MENU_X(0.6f), MENU_Y(MENUACTION_SCALE_MULT));
			break;
		default:
			Font_SetScale(MENU_X(MENUACTION_SCALE_MULT), MENU_Y(MENUACTION_SCALE_MULT));
			break;
	}
	Font_SetRightJustifyOff();
	Font_PrintString(MENU_X_LEFT_ALIGNED(PLAYERSETUP_SKIN_COLUMN_LEFT), MENU_Y(PLAYERSETUP_LIST_TOP), Text_Get(&TheText,"FES_SKN"));
	Font_SetDropShadowPosition(0);

	// Skin list
	SET_FONT_FOR_LIST_ITEM
	if (FrontEndMenuManager.m_nSkinsTotal > 0) {
		for (FrontEndMenuManager.m_pSelectedSkin = FrontEndMenuManager.m_pSkinListHead.nextSkin; FrontEndMenuManager.m_pSelectedSkin->skinId != FrontEndMenuManager.m_nFirstVisibleRowOnList;
			FrontEndMenuManager.m_pSelectedSkin = FrontEndMenuManager.m_pSelectedSkin->nextSkin);

		int rowTextY = PLAYERSETUP_LIST_BODY_TOP - 1;
		int orderInVisibles = 0;
		int rowEndY = PLAYERSETUP_LIST_BODY_TOP + PLAYERSETUP_ROW_HEIGHT + 1;
		int rowStartY = PLAYERSETUP_LIST_BODY_TOP;
		for (int rowIdx = FrontEndMenuManager.m_nFirstVisibleRowOnList; 
			rowIdx < FrontEndMenuManager.m_nFirstVisibleRowOnList + MAX_VISIBLE_LIST_ROW && FrontEndMenuManager.m_pSelectedSkin; ) {

			if (FrontEndMenuManager.m_nMousePosX > MENU_X_LEFT_ALIGNED(PLAYERSETUP_LIST_LEFT) && FrontEndMenuManager.m_nMousePosX < MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT)) {
				if (FrontEndMenuManager.m_nMousePosY > MENU_Y(rowStartY) && FrontEndMenuManager.m_nMousePosY < MENU_Y(rowEndY)) {
					FrontEndMenuManager.m_nOptionMouseHovering = rowIdx;
					if (FrontEndMenuManager.m_nMouseOldPosX != FrontEndMenuManager.m_nMousePosX || FrontEndMenuManager.m_nMouseOldPosY != FrontEndMenuManager.m_nMousePosY) {
						FrontEndMenuManager.m_nCurrExLayer = HOVEROPTION_LIST;
					}
					if (FrontEndMenuManager.m_nHoverOption == HOVEROPTION_SKIN) {
						if (rowIdx == FrontEndMenuManager.m_nSelectedListRow) {
							FrontEndMenuManager.m_nHoverOption = HOVEROPTION_NOT_HOVERING;
							if (FrontEndMenuManager.m_nSkinsTotal > 0) {
								strcpy(FrontEndMenuManager.m_PrefsSkinFile, FrontEndMenuManager.m_aSkinName);
								PlayerInfo_SetPlayerSkin(&World_Players[0], FrontEndMenuManager.m_PrefsSkinFile);
								MenuManager_SaveSettings();
							}
						} else {
							FrontEndMenuManager.m_nCurrExLayer = HOVEROPTION_LIST;
							FrontEndMenuManager.m_nSelectedListRow = rowIdx;
							FrontEndMenuManager.m_nHoverOption = HOVEROPTION_NOT_HOVERING;
						}
					}
				}
			}

			// Preview skin/change color of row when we focused on another row.
			if (orderInVisibles == FrontEndMenuManager.m_nSelectedListRow - FrontEndMenuManager.m_nFirstVisibleRowOnList) {
				Font_SetColor(RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
				static int lastSelectedSkin = -1;
				if (FrontEndMenuManager.m_nSelectedListRow != lastSelectedSkin) {
					strcpy(FrontEndMenuManager.m_aSkinName, FrontEndMenuManager.m_pSelectedSkin->skinNameOriginal);
					PlayerInfo_SetPlayerSkin(&World_Players[0], FrontEndMenuManager.m_aSkinName);
				}
				lastSelectedSkin = FrontEndMenuManager.m_nSelectedListRow;
			} else if (!strcmp(FrontEndMenuManager.m_PrefsSkinFile, FrontEndMenuManager.m_pSelectedSkin->skinNameOriginal)) {
				Font_SetColor(RGBA_Make(255, 255, 155, MenuManager_FadeIn(255)));
			} else {
				Font_SetColor(RGBA_Make(LIST_OPTION_COLOR.r, LIST_OPTION_COLOR.g, LIST_OPTION_COLOR.b, MenuManager_FadeIn(LIST_OPTION_COLOR.a)));
			}
			wchar unicodeTemp[80];
			AsciiToUnicode(FrontEndMenuManager.m_pSelectedSkin->skinNameDisplayed, unicodeTemp);
			Font_SetRightJustifyOff();
			Font_PrintString(MENU_X_LEFT_ALIGNED(PLAYERSETUP_SKIN_COLUMN_LEFT), MENU_Y(rowTextY), unicodeTemp);

			// If not "Default skin" option
			if (rowIdx != 0) {
				char dateTemp[32];
				sprintf(dateTemp, "%s", FrontEndMenuManager.m_pSelectedSkin->date);
				AsciiToUnicode(dateTemp, unicodeTemp);
				Font_SetRightJustifyOn();
				Font_PrintString(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_DATE_COLUMN_RIGHT), MENU_Y(rowTextY), unicodeTemp);
			}
			++orderInVisibles;
			rowEndY += PLAYERSETUP_ROW_HEIGHT;
			rowStartY += PLAYERSETUP_ROW_HEIGHT;
			rowTextY += PLAYERSETUP_ROW_HEIGHT;
			++rowIdx;
			FrontEndMenuManager.m_pSelectedSkin = FrontEndMenuManager.m_pSelectedSkin->nextSkin;
		}
		// Scrollbar background - it's unchanged since III and still yellowish...
		FE_DrawSolidRect(Rect_Make(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 2), MENU_Y(PLAYERSETUP_LIST_TOP),
			MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 2 - PLAYERSETUP_SCROLLBAR_WIDTH), SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM)), RGBA_Make(100, 100, 66, MenuManager_FadeIn(205)));
		
		float scrollbarHeight = SCROLLBAR_MAX_HEIGHT / (FrontEndMenuManager.m_nSkinsTotal / (float) MAX_VISIBLE_LIST_ROW);
		float scrollbarBottom, scrollbarTop;
		if (FrontEndMenuManager.m_nSkinsTotal <= MAX_VISIBLE_LIST_ROW) {
			scrollbarBottom = SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM + PLAYERSETUP_SCROLLBUTTON_HEIGHT + 4.0f);
			scrollbarTop = MENU_Y(PLAYERSETUP_LIST_BODY_TOP);

			// Scrollbar shadow
			FE_DrawSolidRect(Rect_Make(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 4), scrollbarTop,
				MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 1 - PLAYERSETUP_SCROLLBAR_WIDTH), scrollbarBottom + MENU_Y(1.0f)), RGBA_Make(50, 50, 50, MenuManager_FadeIn(255)));
		} else {
#ifdef FIX_BUGS
			scrollbarBottom = MENU_Y(PLAYERSETUP_LIST_BODY_TOP - 8 + FrontEndMenuManager.m_nScrollbarTopMargin + scrollbarHeight);
			scrollbarTop = MENU_Y(PLAYERSETUP_LIST_BODY_TOP + FrontEndMenuManager.m_nScrollbarTopMargin);
#else
			scrollbarBottom = MENU_Y(PLAYERSETUP_LIST_BODY_TOP - 4 + FrontEndMenuManager.m_nScrollbarTopMargin + scrollbarHeight - SCROLLBAR_MAX_HEIGHT / FrontEndMenuManager.m_nSkinsTotal);
			scrollbarTop = MENU_Y(SCROLLBAR_MAX_HEIGHT / FrontEndMenuManager.m_nSkinsTotal + PLAYERSETUP_LIST_BODY_TOP - 3 + FrontEndMenuManager.m_nScrollbarTopMargin);
#endif
			// Scrollbar shadow
			FE_DrawSolidRect(Rect_Make(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 4), scrollbarTop,
				MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 1 - PLAYERSETUP_SCROLLBAR_WIDTH), scrollbarBottom + MENU_Y(1.0f)),
				RGBA_Make(50, 50, 50, MenuManager_FadeIn(255)));

		}
		// Scrollbar
		FE_DrawSolidRect(Rect_Make(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 4), scrollbarTop,
			MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - PLAYERSETUP_SCROLLBAR_WIDTH), scrollbarBottom),
			RGBA_Make(SCROLLBAR_COLOR.r, SCROLLBAR_COLOR.g, SCROLLBAR_COLOR.b, MenuManager_FadeIn(255)));

		// FIX: Scroll button dimensions are buggy, because:
		//		1 - stretches the original image
		//		2 - leaves gap between button and scrollbar
		if (FrontEndMenuManager.m_nHoverOption == HOVEROPTION_CLICKED_SCROLL_UP) {
#ifdef FIX_BUGS
			FE_SpriteDrawRect(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_UPON]),Rect_Make(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 2), MENU_Y(PLAYERSETUP_LIST_TOP),
				MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 2 - PLAYERSETUP_SCROLLBUTTON_TXD_DIMENSION), MENU_Y(PLAYERSETUP_LIST_TOP + PLAYERSETUP_SCROLLBUTTON_TXD_DIMENSION)),
				RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
#else
			FE_SpriteDrawRect(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_UPON]),Rect_Make(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 2), MENU_Y(PLAYERSETUP_LIST_TOP),
				MENU_X_RIGHT_ALIGNED(-20.0f), MENU_Y(PLAYERSETUP_LIST_TOP + 58)),
				RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
#endif
		} else {
#ifdef FIX_BUGS
			FE_SpriteDrawRect(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_UPOFF]),Rect_Make(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 3), MENU_Y(PLAYERSETUP_LIST_TOP),
				MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 3 - PLAYERSETUP_SCROLLBUTTON_TXD_DIMENSION), MENU_Y(PLAYERSETUP_LIST_TOP + PLAYERSETUP_SCROLLBUTTON_TXD_DIMENSION)),
				RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
#else
			FE_SpriteDrawRect(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_UPOFF]),Rect_Make(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 3), MENU_Y(PLAYERSETUP_LIST_TOP),
				MENU_X_RIGHT_ALIGNED(-21.0f), MENU_Y(PLAYERSETUP_LIST_TOP + 58)),
				RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
#endif
		}

		if (FrontEndMenuManager.m_nHoverOption == HOVEROPTION_CLICKED_SCROLL_DOWN) {
#ifdef FIX_BUGS
			FE_SpriteDrawRect(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_DOWNON]),Rect_Make(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 2), SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM + PLAYERSETUP_SCROLLBUTTON_HEIGHT + 1),
				MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 2 - PLAYERSETUP_SCROLLBUTTON_TXD_DIMENSION), SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM + PLAYERSETUP_SCROLLBUTTON_HEIGHT + 1 - PLAYERSETUP_SCROLLBUTTON_TXD_DIMENSION)),
				RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
#else
			FE_SpriteDrawRect(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_DOWNON]),Rect_Make(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 2), SCREEN_SCALE_FROM_BOTTOM(141.0f),
					MENU_X_RIGHT_ALIGNED(-20.0f), SCREEN_SCALE_FROM_BOTTOM(83.0f)),
				RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
#endif
		} else {
#ifdef FIX_BUGS
			FE_SpriteDrawRect(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_DOWNOFF]),Rect_Make(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 3), SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM + PLAYERSETUP_SCROLLBUTTON_HEIGHT + 1),
				MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 3 - PLAYERSETUP_SCROLLBUTTON_TXD_DIMENSION), SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM + PLAYERSETUP_SCROLLBUTTON_HEIGHT + 1 - PLAYERSETUP_SCROLLBUTTON_TXD_DIMENSION)),
				RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
#else
			FE_SpriteDrawRect(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_DOWNOFF]),Rect_Make(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 3), SCREEN_SCALE_FROM_BOTTOM(141.0f),
				MENU_X_RIGHT_ALIGNED(-21.0f), SCREEN_SCALE_FROM_BOTTOM(83.0f)),
				RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
#endif

		}
		if (activeScreen)
			PlayerSkin_RenderFrontendSkinEdit(); // rouz edit (ChatGPT)

		// Big apply button
		if (strcmp(FrontEndMenuManager.m_aSkinName, FrontEndMenuManager.m_PrefsSkinFile) != 0) {
			Font_SetFontStyle(FONT_LOCALE(FONT_HEADING));
			switch (FrontEndMenuManager.m_PrefsLanguage) {
				case LANGUAGE_FRENCH:
					Font_SetScale(MENU_X(1.1f), MENU_Y(1.9f));
					break;
				case LANGUAGE_GERMAN:
					Font_SetScale(MENU_X(0.85f), MENU_Y(1.9f));
					break;
				case LANGUAGE_ITALIAN:
				case LANGUAGE_SPANISH:
					Font_SetScale(MENU_X(1.4f), MENU_Y(1.9f));
					break;
				default:
					Font_SetScale(MENU_X(1.9f), MENU_Y(1.9f));
					break;
			}
			Font_SetColor(RGBA_Make(MENUOPTION_COLOR.r, MENUOPTION_COLOR.g, MENUOPTION_COLOR.b, MenuManager_FadeIn(120)));
			Font_SetRightJustifyOff();
			Font_PrintString(MENU_X_LEFT_ALIGNED(24.0f), MENU_Y(220.0f), Text_Get(&TheText,"FET_APP"));
		}
		Font_SetFontStyle(FONT_LOCALE(FONT_HEADING));

		Font_SetScale(MENU_X(BIGTEXT_X_SCALE), MENU_Y(BIGTEXT_Y_SCALE));

		if ((FrontEndMenuManager.m_nMousePosX > MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 1) - Font_GetStringWidth(Text_Get(&TheText,"FEDS_TB"), true)
			&& FrontEndMenuManager.m_nMousePosX < MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 1)
			&& FrontEndMenuManager.m_nMousePosY > SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM - 3)
			&& FrontEndMenuManager.m_nMousePosY < SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM - 26))
			|| FrontEndMenuManager.m_nCurrExLayer == HOVEROPTION_BACK) {

			FrontEndMenuManager.m_nHoverOption = HOVEROPTION_BACK;
		} else if ((strcmp(FrontEndMenuManager.m_aSkinName, FrontEndMenuManager.m_PrefsSkinFile) != 0
			&& FrontEndMenuManager.m_nMousePosX > MENU_X_LEFT_ALIGNED(PLAYERSETUP_LIST_LEFT)
			&& FrontEndMenuManager.m_nMousePosX < MENU_X_LEFT_ALIGNED(PLAYERSETUP_LIST_LEFT) + Font_GetStringWidth(Text_Get(&TheText,"FES_SET"), true)
			&& FrontEndMenuManager.m_nMousePosY > SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM - 3)
			&& FrontEndMenuManager.m_nMousePosY < SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM - 26))
			|| FrontEndMenuManager.m_nCurrExLayer == HOVEROPTION_USESKIN) {

			FrontEndMenuManager.m_nHoverOption = HOVEROPTION_USESKIN;
		} else if (FrontEndMenuManager.m_nMousePosX > MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 2)
			&& FrontEndMenuManager.m_nMousePosX < MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - PLAYERSETUP_SCROLLBAR_WIDTH - 2)
			&& FrontEndMenuManager.m_nMousePosY > MENU_Y(PLAYERSETUP_LIST_TOP)
			&& FrontEndMenuManager.m_nMousePosY < MENU_Y(PLAYERSETUP_LIST_BODY_TOP - 3)) {
			if (FrontEndMenuManager.m_nHoverOption != HOVEROPTION_CLICKED_SCROLL_UP && FrontEndMenuManager.m_nHoverOption != HOVEROPTION_CLICKED_SCROLL_DOWN)
				FrontEndMenuManager.m_nHoverOption = HOVEROPTION_OVER_SCROLL_UP;

		} else if (FrontEndMenuManager.m_nMousePosX > MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 2)
			&& FrontEndMenuManager.m_nMousePosX < MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - PLAYERSETUP_SCROLLBAR_WIDTH - 2)
			&& FrontEndMenuManager.m_nMousePosY > SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM + PLAYERSETUP_SCROLLBUTTON_HEIGHT + 1)
			&& FrontEndMenuManager.m_nMousePosY < SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM)) {
			if (FrontEndMenuManager.m_nHoverOption != HOVEROPTION_CLICKED_SCROLL_UP && FrontEndMenuManager.m_nHoverOption != HOVEROPTION_CLICKED_SCROLL_DOWN)
				FrontEndMenuManager.m_nHoverOption = HOVEROPTION_OVER_SCROLL_DOWN;

		} else if (FrontEndMenuManager.m_nMousePosX > MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 2)
			&& FrontEndMenuManager.m_nMousePosX < MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - PLAYERSETUP_SCROLLBAR_WIDTH - 2)
				&& FrontEndMenuManager.m_nMousePosY > MENU_Y(PLAYERSETUP_LIST_BODY_TOP - 3)
#ifdef FIX_BUGS
				&& FrontEndMenuManager.m_nMousePosY < MENU_Y(PLAYERSETUP_LIST_BODY_TOP + FrontEndMenuManager.m_nScrollbarTopMargin)) {
#else
				&& FrontEndMenuManager.m_nMousePosY < MENU_Y(SCROLLBAR_MAX_HEIGHT / FrontEndMenuManager.m_nTotalListRow + PLAYERSETUP_LIST_BODY_TOP - 3 + FrontEndMenuManager.m_nScrollbarTopMargin)) {
#endif
			FrontEndMenuManager.m_nHoverOption = HOVEROPTION_PAGEUP;

		} else if (FrontEndMenuManager.m_nMousePosX > MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 2)
			&& FrontEndMenuManager.m_nMousePosX < MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - PLAYERSETUP_SCROLLBAR_WIDTH - 2)
#ifdef FIX_BUGS
			&& FrontEndMenuManager.m_nMousePosY > MENU_Y(PLAYERSETUP_LIST_BODY_TOP - 8 + FrontEndMenuManager.m_nScrollbarTopMargin + scrollbarHeight)
#else
			&& FrontEndMenuManager.m_nMousePosY > MENU_Y(PLAYERSETUP_LIST_BODY_TOP - 3 + FrontEndMenuManager.m_nScrollbarTopMargin + scrollbarHeight - SCROLLBAR_MAX_HEIGHT / FrontEndMenuManager.m_nTotalListRow)
#endif
			&& FrontEndMenuManager.m_nMousePosY < SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM + PLAYERSETUP_SCROLLBUTTON_HEIGHT + 1)) {
			FrontEndMenuManager.m_nHoverOption = HOVEROPTION_PAGEDOWN;

		} else if (FrontEndMenuManager.m_nMousePosX > MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 4)
			&& FrontEndMenuManager.m_nMousePosX < MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - PLAYERSETUP_SCROLLBAR_WIDTH)
#ifdef FIX_BUGS
			&& FrontEndMenuManager.m_nMousePosY > MENU_Y(PLAYERSETUP_LIST_BODY_TOP + FrontEndMenuManager.m_nScrollbarTopMargin)
			&& FrontEndMenuManager.m_nMousePosY < MENU_Y(PLAYERSETUP_LIST_BODY_TOP - 8 + FrontEndMenuManager.m_nScrollbarTopMargin + scrollbarHeight)) {
#else
			&& FrontEndMenuManager.m_nMousePosY > MENU_Y(SCROLLBAR_MAX_HEIGHT / FrontEndMenuManager.m_nTotalListRow + PLAYERSETUP_LIST_BODY_TOP - 3 + FrontEndMenuManager.m_nScrollbarTopMargin)
			&& FrontEndMenuManager.m_nMousePosY < MENU_Y(PLAYERSETUP_LIST_BODY_TOP - 3 + FrontEndMenuManager.m_nScrollbarTopMargin + scrollbarHeight - SCROLLBAR_MAX_HEIGHT / FrontEndMenuManager.m_nTotalListRow)) {
#endif
			FrontEndMenuManager.m_nHoverOption = HOVEROPTION_HOLDING_SCROLLBAR;

		} else if (FrontEndMenuManager.m_nMousePosX > MENU_X_LEFT_ALIGNED(PLAYERSETUP_LIST_LEFT) && FrontEndMenuManager.m_nMousePosX < MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT)
			&& FrontEndMenuManager.m_nMousePosY > MENU_Y(PLAYERSETUP_LIST_BODY_TOP + 1) && FrontEndMenuManager.m_nMousePosY < SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM)) {
			FrontEndMenuManager.m_nHoverOption = HOVEROPTION_LIST;

		} else {
			FrontEndMenuManager.m_nHoverOption = HOVEROPTION_NOT_HOVERING;
		}
	}
	Font_SetFontStyle(FONT_LOCALE(FONT_HEADING));
	Font_SetScale(MENU_X(BIGTEXT_X_SCALE), MENU_Y(BIGTEXT_Y_SCALE));
	Font_SetRightJustifyOn();
	Font_SetColor(RGBA_Make(MENUOPTION_COLOR.r, MENUOPTION_COLOR.g, MENUOPTION_COLOR.b, MenuManager_FadeIn(255)));
	Font_SetDropShadowPosition(2);
	Font_SetDropColor(RGBA_Make(0, 0, 0, MenuManager_FadeIn(255)));

	// Back button
	Font_PrintString(MENU_X_RIGHT_ALIGNED(PLAYERSETUP_LIST_RIGHT - 3), SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM - 5), Text_Get(&TheText,"FEDS_TB"));
	Font_SetRightJustifyOff();

	if (!strcmp(FrontEndMenuManager.m_aSkinName, FrontEndMenuManager.m_PrefsSkinFile)) {
		Font_SetColor(RGBA_Make(DARKMENUOPTION_COLOR.r, DARKMENUOPTION_COLOR.g, DARKMENUOPTION_COLOR.b, MenuManager_FadeIn(255)));
	} else {
		Font_SetColor(RGBA_Make(MENUOPTION_COLOR.r, MENUOPTION_COLOR.g, MENUOPTION_COLOR.b, MenuManager_FadeIn(255)));
	}

	// Use skin button
	Font_PrintString(MENU_X_LEFT_ALIGNED(PLAYERSETUP_LIST_LEFT), SCREEN_SCALE_FROM_BOTTOM(PLAYERSETUP_LIST_BOTTOM - 5), Text_Get(&TheText,"FES_SET"));
	Font_SetDropShadowPosition(0);
}

int
MenuManager_FadeIn(int alpha)
{
	// Delegate the limited alpha to the C implementation
	return Menu_FadedAlpha(FrontEndMenuManager.m_nMenuFadeAlpha, alpha);
}

int
MenuManager_GetStartOptionsCntrlConfigScreens(void)
{
	int number = 0;
	switch (FrontEndMenuManager.m_nCurrScreen) {
#ifdef LEGACY_MENU_OPTIONS
		case MENUPAGE_CONTROLLER_PC_OLD3:
			number = 34;
			break;
		case MENUPAGE_CONTROLLER_DEBUG:
			number = 35;
			break;
#endif
		case MENUPAGE_KEYBOARD_CONTROLS:
			number = 0;
			break;
		default:
			break;
	}
	return number;
}

void
MenuManager_InitialiseChangedLanguageSettings(void)
{
	if (FrontEndMenuManager.m_bFrontEnd_ReloadObrTxtGxt) {
		FrontEndMenuManager.m_bFrontEnd_ReloadObrTxtGxt = false;
#ifdef FIX_BUGS
		if (gGameState > GS_INIT_ONCE)
#endif
		Timer_Stop();
		Text_Unload(&TheText);
		Text_Load(&TheText);
#ifdef FIX_BUGS
		if (gGameState > GS_INIT_ONCE)
#endif
		Timer_Update();
		Game_frenchGame = false;
		Game_germanGame = false;
#ifdef MORE_LANGUAGES
		Game_russianGame = false;
		Game_japaneseGame = false;
		switch (FrontEndMenuManager.m_PrefsLanguage) {
		case LANGUAGE_POLISH:
			Font_ReloadFonts(FONT_LANGSET_POLISH);
			break;
		case LANGUAGE_RUSSIAN:
			Font_ReloadFonts(FONT_LANGSET_RUSSIAN);
			break;
		case LANGUAGE_JAPANESE:
			Font_ReloadFonts(FONT_LANGSET_JAPANESE);
			break;
		default:
			Font_ReloadFonts(FONT_LANGSET_EFIGS);
			break;
		}
#endif

		switch (FrontEndMenuManager.m_PrefsLanguage) {
		case LANGUAGE_FRENCH:
			Game_frenchGame = true;
			break;
		case LANGUAGE_GERMAN:
			Game_germanGame = true;
			break;
#ifdef MORE_LANGUAGES
		case LANGUAGE_RUSSIAN:
			Game_russianGame = true;
			break;
		case LANGUAGE_JAPANESE:
			Game_japaneseGame = true;
			break;
#endif
		default:
			break;
		}

	}
}

void
MenuManager_LoadAllTextures(void)
{
	if (FrontEndMenuManager.m_bSpritesLoaded)
		return;

	// First icon is hidden behind arrow
	FrontEndMenuManager.m_LeftMostRadioX = MENU_X_LEFT_ALIGNED(MENURADIO_ICON_FIRST_X - MENURADIO_ICON_SIZE);
	Timer_Stop();

	Streaming_MakeSpaceFor(350 * CDSTREAM_SECTOR_SIZE); // twice of it in mobile
	Streaming_ImGonnaUseStreamingMemory();
	Game_TidyUpMemory(false, true);
	// Use the complete C texture dictionary owner with the original live arguments
	TxdStore_PushCurrentTxd();
	// Use the complete C texture dictionary owner with the original live arguments
	int frontendTxdSlot1 = TxdStore_FindTxdSlot("frontend1");

	if(frontendTxdSlot1 == -1)
		// Use the complete C texture dictionary owner with the original live arguments
		frontendTxdSlot1 = TxdStore_AddTxdSlot("frontend1");

	printf("LOAD frontend1\n");
	// Use the complete C texture dictionary owner with the original live arguments
	TxdStore_LoadFile(frontendTxdSlot1, "MODELS/FRONTEN1.TXD");
	// Use the complete C texture dictionary owner with the original live arguments
	TxdStore_AddRef(frontendTxdSlot1);
	// Use the complete C texture dictionary owner with the original live arguments
	TxdStore_SetCurrentTxd(frontendTxdSlot1);

	for (int i = 0; i < 3; i++) {
		Sprite2d_SetTextureMasked(&(FrontEndMenuManager.m_aFrontEndSprites[i]),FrontendFilenames[i][0], FrontendFilenames[i][1]);
		Sprite2d_SetAddressing(&(FrontEndMenuManager.m_aFrontEndSprites[i]),rwTEXTUREADDRESSBORDER);
	}

	// Use the complete C texture dictionary owner with the original live arguments
	TxdStore_PopCurrentTxd();
	Streaming_IHaveUsedStreamingMemory();

	if (!FrontEndMenuManager.m_OnlySaveMenu) {
		Streaming_MakeSpaceFor(692 * CDSTREAM_SECTOR_SIZE); // twice of it in mobile
		Streaming_ImGonnaUseStreamingMemory();
		// Use the complete C texture dictionary owner with the original live arguments
		TxdStore_PushCurrentTxd();

		// Use the complete C texture dictionary owner with the original live arguments
		int frontendTxdSlot2 = TxdStore_FindTxdSlot("frontend2");

		if (frontendTxdSlot2 == -1)
			// Use the complete C texture dictionary owner with the original live arguments
			frontendTxdSlot2 = TxdStore_AddTxdSlot("frontend2");

		printf("LOAD frontend2\n");
		// Use the complete C texture dictionary owner with the original live arguments
		TxdStore_LoadFile(frontendTxdSlot2, "MODELS/FRONTEN2.TXD");
		// Use the complete C texture dictionary owner with the original live arguments
		TxdStore_AddRef(frontendTxdSlot2);
		// Use the complete C texture dictionary owner with the original live arguments
		TxdStore_SetCurrentTxd(frontendTxdSlot2);

#ifdef GAMEPAD_MENU
		for (int i = 3; i < MENUSPRITE_CONTROLLER; i++) {
#else
		for (int i = 3; i < NUM_MENU_SPRITES; i++) {
#endif
			Sprite2d_SetTextureMasked(&(FrontEndMenuManager.m_aFrontEndSprites[i]),FrontendFilenames[i][0], FrontendFilenames[i][1]);
			Sprite2d_SetAddressing(&(FrontEndMenuManager.m_aFrontEndSprites[i]),rwTEXTUREADDRESSBORDER);
		}

		// Use the complete C texture dictionary owner with the original live arguments
		TxdStore_PopCurrentTxd();
#ifdef GAMEPAD_MENU
		MenuManager_LoadController(FrontEndMenuManager.m_PrefsControllerType);
#endif
		Streaming_IHaveUsedStreamingMemory();
	}

	FrontEndMenuManager.m_bSpritesLoaded = true;
	Timer_Update();
}

void
MenuManager_LoadSettings(void)
{
	FileMgr_SetDirMyDocuments();
	int fileHandle = FileMgr_OpenFile("gta_vc.set", "r");

	int32 prevLang = FrontEndMenuManager.m_PrefsLanguage;
	MousePointerStateHelper.bInvertVertically = true;
	// Use the complete C motion-blur owner and its live shared state
	MBlur_BlurOn = false;

	// 50 is silly
	char headerText[50];
	int someVersion = 0;
	bool fileIsValid = true;

	if (fileHandle) {
		FileMgr_Read(fileHandle, headerText, 29);

		if (strncmp(headerText, TopLineEmptyFile, sizeof(TopLineEmptyFile) - 1) == 0) {
			fileIsValid = false;
		} else {
			FileMgr_Seek(fileHandle, 0, 0);
			FileMgr_Read(fileHandle, (char*)&someVersion, sizeof(someVersion));
		}
		if (fileIsValid && someVersion >= 3) {
			ControllerConfig_LoadSettings(&ControlsManager, fileHandle);
#ifdef IMPROVED_VIDEOMODE
			FileMgr_Read(fileHandle, (char*)&FrontEndMenuManager.m_nPrefsWidth, sizeof(FrontEndMenuManager.m_nPrefsWidth));
			FileMgr_Read(fileHandle, (char*)&FrontEndMenuManager.m_nPrefsHeight, sizeof(FrontEndMenuManager.m_nPrefsHeight));
			FileMgr_Read(fileHandle, (char*)&FrontEndMenuManager.m_nPrefsDepth, sizeof(FrontEndMenuManager.m_nPrefsDepth));
			FileMgr_Read(fileHandle, (char*)&FrontEndMenuManager.m_nPrefsWindowed, sizeof(FrontEndMenuManager.m_nPrefsWindowed));
			FileMgr_Read(fileHandle, (char*)&FrontEndMenuManager.m_nPrefsSubsystem, sizeof(FrontEndMenuManager.m_nPrefsSubsystem));
			if(FrontEndMenuManager.m_nPrefsWindowed != 0 && FrontEndMenuManager.m_nPrefsWindowed != 1){
				// garbage data from vanilla settings file
				// let skeleton find something
				FrontEndMenuManager.m_nPrefsWidth = 0;
				FrontEndMenuManager.m_nPrefsHeight = 0;
				FrontEndMenuManager.m_nPrefsDepth = 0;
				FrontEndMenuManager.m_nPrefsWindowed = 0;
				FrontEndMenuManager.m_nPrefsSubsystem = 0;
			}
			FrontEndMenuManager.m_nSelectedScreenMode = FrontEndMenuManager.m_nPrefsWindowed;
#else
			FileMgr_Read(fileHandle, gString, 20);
#endif
			FileMgr_Read(fileHandle, gString, 20);
			FileMgr_Read(fileHandle, gString, 4);
			FileMgr_Read(fileHandle, gString, 4);
			FileMgr_Read(fileHandle, gString, 1);
#ifdef LEGACY_MENU_OPTIONS
			FileMgr_Read(fileHandle, (char*)&FrontEndMenuManager.m_PrefsVsyncDisp, 1);
			// Use the complete C motion-blur owner and its live shared state
			FileMgr_Read(fileHandle, (char*)&MBlur_BlurOn, 1);
#else
			FileMgr_Read(fileHandle, gString, 1);
			FileMgr_Read(fileHandle, gString, 1);
#endif
			FileMgr_Read(fileHandle, (char*)&TheCamera.m_bHeadBob, 1);
			FileMgr_Read(fileHandle, (char*)&Camera_m_fMouseAccelHorzntl, 4);
			FileMgr_Read(fileHandle, (char*)&MousePointerStateHelper.bInvertVertically, 1);
			FileMgr_Read(fileHandle, (char*)&Vehicle_m_bDisableMouseSteering, 1);
			FileMgr_Read(fileHandle, (char*)&FrontEndMenuManager.m_PrefsSfxVolume, 1);
			FileMgr_Read(fileHandle, (char*)&FrontEndMenuManager.m_PrefsMusicVolume, 1);
			FileMgr_Read(fileHandle, (char*)&FrontEndMenuManager.m_PrefsMP3BoostVolume, 1);
			FileMgr_Read(fileHandle, (char*)&FrontEndMenuManager.m_PrefsRadioStation, 1);
			FileMgr_Read(fileHandle, (char*)&FrontEndMenuManager.m_PrefsSpeakers, 1);
			FileMgr_Read(fileHandle, (char*)&FrontEndMenuManager.m_nPrefsAudio3DProviderIndex, 1);
			FileMgr_Read(fileHandle, (char*)&FrontEndMenuManager.m_PrefsDMA, 1);
			FileMgr_Read(fileHandle, (char*)&FrontEndMenuManager.m_PrefsBrightness, 2);
			FileMgr_Read(fileHandle, (char*)&FrontEndMenuManager.m_PrefsLOD, sizeof(FrontEndMenuManager.m_PrefsLOD));
			FileMgr_Read(fileHandle, (char*)&FrontEndMenuManager.m_PrefsShowSubtitles, 1);
			FileMgr_Read(fileHandle, (char*)&FrontEndMenuManager.m_PrefsUseWideScreen, 1);
			FileMgr_Read(fileHandle, (char*)&FrontEndMenuManager.m_PrefsFrameLimiter, 1);
			FileMgr_Read(fileHandle, (char*)&FrontEndMenuManager.m_nDisplayVideoMode, 1);
			FileMgr_Read(fileHandle, FrontEndMenuManager.m_PrefsSkinFile, 256);
			FileMgr_Read(fileHandle, (char*)&FrontEndMenuManager.m_ControlMethod, 1);
			FileMgr_Read(fileHandle, (char*)&FrontEndMenuManager.m_PrefsLanguage, 1);
			FileMgr_Read(fileHandle, (char*)&FrontEndMenuManager.m_PrefsShowHud, 1);
			FileMgr_Read(fileHandle, (char*)&FrontEndMenuManager.m_PrefsRadarMode, 1);
			FileMgr_Read(fileHandle, (char*)&FrontEndMenuManager.m_PrefsShowLegends, 1);
		}
	}

	FileMgr_CloseFile(fileHandle);
	FileMgr_SetDir("");

#ifdef LOAD_INI_SETTINGS
	if (LoadINISettings()) {
		LoadINIControllerSettings();
	}
#endif

#ifdef FIX_BUGS
	Camera_m_fMouseAccelVertical = Camera_m_fMouseAccelHorzntl + 0.0005f;
#endif
#ifdef PC_PLAYER_CONTROLS
	Camera_m_bUseMouse3rdPerson = FrontEndMenuManager.m_ControlMethod == CONTROL_STANDARD;
#endif
#ifdef LEGACY_MENU_OPTIONS
	FrontEndMenuManager.m_PrefsVsync = FrontEndMenuManager.m_PrefsVsyncDisp;
#endif
	Renderer_ms_lodDistScale = FrontEndMenuManager.m_PrefsLOD;

	if (FrontEndMenuManager.m_nPrefsAudio3DProviderIndex == NO_AUDIO_PROVIDER)
		FrontEndMenuManager.m_nPrefsAudio3DProviderIndex = -2;

	FrontEndMenuManager.m_lastWorking3DAudioProvider = FrontEndMenuManager.m_nPrefsAudio3DProviderIndex;

	if (FrontEndMenuManager.m_PrefsLanguage == prevLang)
		FrontEndMenuManager.m_bLanguageLoaded = false;
	else {
		FrontEndMenuManager.m_bLanguageLoaded = true;
		Text_Unload(&TheText);
		Text_Load(&TheText);
		FrontEndMenuManager.m_bFrontEnd_ReloadObrTxtGxt = true;
		MenuManager_InitialiseChangedLanguageSettings();

		OutputDebugString("The previously saved language is now in use");
	}

	WIN32_FIND_DATA FindFileData;
	char skinfile[256+16];	// Stack analysis shows 16 bits gap, but I don't trust it. It may very well be MAX_PATH(260).
	bool SkinFound = false;
	HANDLE handle = FindFirstFile("skins\\*.bmp", &FindFileData);
	for (int i = 1; handle != INVALID_HANDLE_VALUE && i; i = FindNextFile(handle, &FindFileData)) {
		strcpy(skinfile, FrontEndMenuManager.m_PrefsSkinFile);
		strcat(skinfile, ".bmp");
		if (strcmp(FindFileData.cFileName, skinfile) == 0)
			SkinFound = true;
	}
	FindClose(handle);

	if (!SkinFound) {
		OutputDebugString("Default skin set as no other skins are available OR saved skin not found!");
		strcpy(FrontEndMenuManager.m_PrefsSkinFile, DEFAULT_SKIN_NAME);
		strcpy(FrontEndMenuManager.m_aSkinName, DEFAULT_SKIN_NAME);
	}
}

void
MenuManager_SaveSettings(void)
{
#ifndef LOAD_INI_SETTINGS
	static char RubbishString[48] = "stuffmorestuffevenmorestuff                 etc";
#ifdef BIND_VEHICLE_FIREWEAPON
	static int SomeVersion = 4;
#else
	static int SomeVersion = 3;
#endif

	FileMgr_SetDirMyDocuments();

	int fileHandle = FileMgr_OpenFile("gta_vc.set", "w+");
	if (fileHandle) {
		FileMgr_Write(fileHandle, (char*)&SomeVersion, sizeof(SomeVersion));
		Input_WriteControllerBindings(fileHandle, ControlsManager.m_aSettings); // rouz edit (ChatGPT)
#ifdef IMPROVED_VIDEOMODE
		FileMgr_Write(fileHandle, (char*)&FrontEndMenuManager.m_nPrefsWidth, sizeof(FrontEndMenuManager.m_nPrefsWidth));
		FileMgr_Write(fileHandle, (char*)&FrontEndMenuManager.m_nPrefsHeight, sizeof(FrontEndMenuManager.m_nPrefsHeight));
		FileMgr_Write(fileHandle, (char*)&FrontEndMenuManager.m_nPrefsDepth, sizeof(FrontEndMenuManager.m_nPrefsDepth));
		FileMgr_Write(fileHandle, (char*)&FrontEndMenuManager.m_nPrefsWindowed, sizeof(FrontEndMenuManager.m_nPrefsWindowed));
		FileMgr_Write(fileHandle, (char*)&FrontEndMenuManager.m_nPrefsSubsystem, sizeof(FrontEndMenuManager.m_nPrefsSubsystem));
#else
		FileMgr_Write(fileHandle, RubbishString, 20);
#endif
		FileMgr_Write(fileHandle, RubbishString, 20);
		FileMgr_Write(fileHandle, RubbishString, 4);
		FileMgr_Write(fileHandle, RubbishString, 4);
		FileMgr_Write(fileHandle, RubbishString, 1);
#ifdef LEGACY_MENU_OPTIONS
		FileMgr_Write(fileHandle, (char*)&FrontEndMenuManager.m_PrefsVsyncDisp, 1);
		// Use the complete C motion-blur owner and its live shared state
		FileMgr_Write(fileHandle, (char*)&MBlur_BlurOn, 1);
#else
		FileMgr_Write(fileHandle, RubbishString, 1);
		FileMgr_Write(fileHandle, RubbishString, 1);
#endif
		FileMgr_Write(fileHandle, (char*)&TheCamera.m_bHeadBob, 1);
		FileMgr_Write(fileHandle, (char*)&Camera_m_fMouseAccelHorzntl, 4);
		FileMgr_Write(fileHandle, (char*)&MousePointerStateHelper.bInvertVertically, 1);
		FileMgr_Write(fileHandle, (char*)&Vehicle_m_bDisableMouseSteering, 1);
		FileMgr_Write(fileHandle, (char*)&FrontEndMenuManager.m_PrefsSfxVolume, 1);
		FileMgr_Write(fileHandle, (char*)&FrontEndMenuManager.m_PrefsMusicVolume, 1);
		FileMgr_Write(fileHandle, (char*)&FrontEndMenuManager.m_PrefsMP3BoostVolume, 1);
		FileMgr_Write(fileHandle, (char*)&FrontEndMenuManager.m_PrefsRadioStation, 1);
		FileMgr_Write(fileHandle, (char*)&FrontEndMenuManager.m_PrefsSpeakers, 1);
		FileMgr_Write(fileHandle, (char*)&FrontEndMenuManager.m_nPrefsAudio3DProviderIndex, 1);
		FileMgr_Write(fileHandle, (char*)&FrontEndMenuManager.m_PrefsDMA, 1);
		FileMgr_Write(fileHandle, (char*)&FrontEndMenuManager.m_PrefsBrightness, 2);
		FileMgr_Write(fileHandle, (char*)&FrontEndMenuManager.m_PrefsLOD, sizeof(FrontEndMenuManager.m_PrefsLOD));
		FileMgr_Write(fileHandle, (char*)&FrontEndMenuManager.m_PrefsShowSubtitles, 1);
		FileMgr_Write(fileHandle, (char*)&FrontEndMenuManager.m_PrefsUseWideScreen, 1);
		FileMgr_Write(fileHandle, (char*)&FrontEndMenuManager.m_PrefsFrameLimiter, 1);
		FileMgr_Write(fileHandle, (char*)&FrontEndMenuManager.m_nPrefsVideoMode, 1);
		FileMgr_Write(fileHandle, FrontEndMenuManager.m_PrefsSkinFile, 256);
		FileMgr_Write(fileHandle, (char*)&FrontEndMenuManager.m_ControlMethod, 1);
		FileMgr_Write(fileHandle, (char*)&FrontEndMenuManager.m_PrefsLanguage, 1);
		FileMgr_Write(fileHandle, (char*)&FrontEndMenuManager.m_PrefsShowHud, 1);
		FileMgr_Write(fileHandle, (char*)&FrontEndMenuManager.m_PrefsRadarMode, 1);
		FileMgr_Write(fileHandle, (char*)&FrontEndMenuManager.m_PrefsShowLegends, 1);
	}
	FrontEndMenuManager.m_lastWorking3DAudioProvider = FrontEndMenuManager.m_nPrefsAudio3DProviderIndex;

	FileMgr_CloseFile(fileHandle);
	FileMgr_SetDir("");
	
#else
	FrontEndMenuManager.m_lastWorking3DAudioProvider = FrontEndMenuManager.m_nPrefsAudio3DProviderIndex;
	SaveINISettings();
#endif
}

void
MenuManager_MessageScreen(const char *text, bool blackBg)
{
	Sprite2d *splash = LoadSplash(nil);
	if (!DoRWStuffStartOfFrame(0, 0, 0, 0, 0, 0, 255))
		return;

	// Preserve the original operation through the C sprite interface
	Sprite2d_SetRecipNearClip();
	// Preserve the original operation through the C sprite interface
	Sprite2d_InitPerFrame();
	Font_InitPerFrame();
	DefinedState();
	// CRGBA unused(255, 255, 255, 255);
	if (blackBg) {
		FE_DrawSolidRect(Rect_Make(0, SCREEN_HEIGHT, SCREEN_WIDTH, 0), RGBA_Make(0, 0, 0, 255));
	}

	FrontEndMenuManager.m_nMenuFadeAlpha = 255;
	MenuManager_SmallMessageScreen(text);
	Font_DrawFonts();
	DoRWStuffEndOfFrame();
}

void
MenuManager_SmallMessageScreen(const char* text)
{
	Font_SetBackgroundOff();
	Font_SetPropOn();
	Font_SetJustifyOn();
	Font_SetBackGroundOnlyTextOn();
	FE_DrawSolidRect(Rect_Make(SCREEN_STRETCH_X(95.0f), SCREEN_SCALE_FROM_BOTTOM(165.0f), SCREEN_STRETCH_FROM_RIGHT(95.0f), SCREEN_SCALE_Y(115.0f)), RGBA_Make(50, 50, 50, MenuManager_FadeIn(210)));
	Font_SetFontStyle(FONT_LOCALE(FONT_STANDARD));
	Font_SetCentreSize(SCREEN_SCALE_X(430.0f));
	Font_SetCentreOn();
	Font_SetColor(RGBA_Make(LABEL_COLOR.r, LABEL_COLOR.g, LABEL_COLOR.b, MenuManager_FadeIn(255)));
	Font_SetDropShadowPosition(2);
	Font_SetDropColor(RGBA_Make(0, 0, 0, 255));
	Font_SetScale(SCREEN_SCALE_X(SMALLTEXT_X_SCALE), SCREEN_SCALE_Y(SMALLTEXT_Y_SCALE));
	
	int numOfLines = Font_GetNumberLines(SCREEN_WIDTH / 2.f, SCREEN_SCALE_Y(135.f), Text_Get(&TheText,text));
	float y;
	if (numOfLines > 1)
		y = SCREEN_SCALE_Y(192.f) - numOfLines * SCREEN_SCALE_Y(8.f);
	else
		y = SCREEN_SCALE_Y(182.f);

	Font_PrintString(SCREEN_WIDTH / 2.f, y, Text_Get(&TheText,text));
}

void
MenuManager_PrintBriefs(void)
{
	Font_SetColor(RGBA_Make(0, 0, 0, MenuManager_FadeIn(255)));
	Font_SetRightJustifyOff();
	Font_SetFontStyle(FONT_LOCALE(FONT_STANDARD));
	Font_SetScale(MENU_X(MEDIUMTEXT_X_SCALE), MENU_Y(MEDIUMTEXT_Y_SCALE));
	Font_SetWrapx(MENU_X_RIGHT_ALIGNED(80.0f));
	Font_SetDropShadowPosition(0);

	float nextY = BRIEFS_BOTTOM_MARGIN;
	for (int i = 4; i >= 0; i--) {
		if (nextY < BRIEFS_TOP_MARGIN)
			break;

		tPreviousBrief *brief = &Messages_PreviousBriefs[i];
		if (brief->m_pText) {
			Messages_InsertNumberInString(brief->m_pText,
				brief->m_nNumber[0], brief->m_nNumber[1],
				brief->m_nNumber[2], brief->m_nNumber[3],
				brief->m_nNumber[4], brief->m_nNumber[5], gUString);
			Messages_InsertStringInString(gUString, brief->m_pString);
			Messages_InsertPlayerControlKeysInString(gUString);
			Font_FilterOutTokensFromString(gUString);

			nextY -= Font_GetNumberLines(MENU_X_LEFT_ALIGNED(BRIEFS_LINE_X), nextY, gUString) * BRIEFS_LINE_HEIGHT + BRIEFS_LINE_SPACING;
			Font_PrintString(MENU_X_LEFT_ALIGNED(BRIEFS_LINE_X), MENU_Y(nextY), gUString);
		}
	}
}

void
MenuManager_PrintStats(void)
{
#ifdef SECUROM
	static uint8 statsPirateCheck = 0;
#endif
	static float scrollY = 0;

	int rowNum = Stats_ConstructStatLine(99999);
	FE_Draw2DPolygon(MENU_X_LEFT_ALIGNED(90.0f), MENU_Y(142.0f),
		MENU_X_LEFT_ALIGNED(543.0f), MENU_Y(142.f),
		MENU_X_LEFT_ALIGNED(107.0f), MENU_Y(316.f),
		MENU_X_LEFT_ALIGNED(531.f), MENU_Y(299.f), RGBA_Make(LIST_BACKGROUND_COLOR.r, LIST_BACKGROUND_COLOR.g, LIST_BACKGROUND_COLOR.b, MenuManager_FadeIn(LIST_BACKGROUND_COLOR.a)));

	Font_SetFontStyle(FONT_LOCALE(FONT_STANDARD));
	Font_SetPropOn();
	Font_SetDropShadowPosition(0);

#ifdef SECUROM
	if (statsPirateCheck == 0)
		// if not pirated game
		// statsPirateCheck = 46;
		// else
		statsPirateCheck = 45;
#endif

	if (FrontEndMenuManager.m_PrefsLanguage == LANGUAGE_AMERICAN)
		Font_SetScale(MENU_X(0.43f), MENU_Y(0.75f));
	else
		Font_SetScale(MENU_X(0.37f), MENU_Y(0.75f));

	static uint32 lastCheck = 0;

	if (Timer_GetTimeInMillisecondsPauseMode() - lastCheck > 40) {

		if (FrontEndMenuManager.m_StatsScrollSpeed > 0.f) {
			if (FrontEndMenuManager.m_StatsScrollDirection == 0)
				scrollY -= MENU_Y(100.f) / FrontEndMenuManager.m_StatsScrollSpeed;
			else
				scrollY += MENU_Y(100.f) / FrontEndMenuManager.m_StatsScrollSpeed;
		}
		lastCheck = Timer_GetTimeInMillisecondsPauseMode();
	}

#ifdef SECUROM
	if (statsPirateCheck == 45)
		return;
#endif

	float nextYChange, y, alpha;

	float totalHeight = (rowNum + 7) * STATS_ROW_HEIGHT;
	for (int row = 0; row < rowNum; ++row) {
		// Put faded away text at the top back to the bottom, in circular fashion
		for (y = MENU_Y(STATS_ROW_HEIGHT) * row + MENU_Y(100.f) - scrollY; MENU_Y(STATS_FADING_AREA_LENGTH) > y; y += nextYChange) {
			nextYChange = MENU_Y(totalHeight);
		}

		// Put faded away text at the bottom back to the top
		while (SCREEN_SCALE_FROM_BOTTOM(STATS_FADING_AREA_LENGTH) < y) {
			y -= MENU_Y(totalHeight);
		}
		alpha = 0.f;

		// If it's still on screen
		if (y > MENU_Y(STATS_VISIBLE_START_Y) && y < MENU_Y(STATS_VISIBLE_END_Y)) {
			Stats_ConstructStatLine(row);

			// But about to dim from bottom
			if (y < MENU_Y(STATS_BOTTOM_Y)) {
				if (y > MENU_Y(STATS_BOTTOM_Y - STATS_FADING_AREA_LENGTH))
					alpha = (MENU_Y(STATS_BOTTOM_Y) - y) * 5.f;
			}

			// About to dim from top
			if (y > MENU_Y(STATS_TOP_Y)) {
				if (y < MENU_Y(STATS_TOP_Y + STATS_FADING_AREA_LENGTH))
					alpha = (y - MENU_Y(STATS_TOP_Y)) * 5.f;
			}

			// Content
			if (y >= MENU_Y(STATS_TOP_Y + STATS_FADING_AREA_LENGTH) && y <= MENU_Y(STATS_BOTTOM_Y - STATS_FADING_AREA_LENGTH))
				alpha = 255.0f;

			Font_SetColor(RGBA_Make(0, 0, 0, MenuManager_FadeIn(Min(255.f, alpha))));
			Font_SetRightJustifyOff();
			Font_PrintString(MENU_X_LEFT_ALIGNED(STATS_ROW_LEFT_MARGIN), y, gUString);
			Font_SetRightJustifyOn();
			Font_PrintString(MENU_X_RIGHT_ALIGNED(STATS_ROW_RIGHT_MARGIN), y, gUString2);
		}
	}
	Font_SetColor(RGBA_Make(MENUOPTION_COLOR.r, MENUOPTION_COLOR.g, MENUOPTION_COLOR.b, MenuManager_FadeIn(255)));
	Font_SetDropShadowPosition(2);
	Font_SetDropColor(RGBA_Make(0, 0, 0, MenuManager_FadeIn(255)));
	Font_SetCentreOn();
	Font_SetFontStyle(FONT_LOCALE(FONT_HEADING));
	Font_SetScale(MENU_X(0.65f), MENU_Y(1.05f));
	Font_PrintString(MENU_X_LEFT_ALIGNED(STATS_RATING_X), MENU_Y(STATS_RATING_Y_1), Text_Get(&TheText,"CRIMRA"));

	Font_SetCentreOff();
	Font_SetRightJustifyOff();

	// FIX: Game does that in a weird way, alignment and spacing is now ok

	sprintf(gString, "(%d)", Stats_FindCriminalRatingNumber());
	AsciiToUnicode(gString, gUString);

	UnicodeStrcpy(gUString2, Stats_FindCriminalRatingString());
	UnicodeStrcat(gUString2, gUString);

	Font_SetFontStyle(FONT_LOCALE(FONT_STANDARD));
#ifndef FIX_BUGS
	Font_SetScale(MENU_X(0.5f), MENU_Y(0.9f));
#else
	Font_SetScale(MENU_X(SMALLTEXT_X_SCALE), MENU_Y(SMALLTEXT_Y_SCALE));
#endif
	Font_SetColor(RGBA_Make(0, 0, 0, MenuManager_FadeIn(255)));
	Font_SetDropShadowPosition(0);

	Font_PrintString(MENU_X_LEFT_ALIGNED(STATS_RATING_X) - Font_GetStringWidth(gUString2, true) / 2.f, MENU_Y(STATS_RATING_Y_2), gUString2);
}

void
MenuManager_Process(void)
{
#ifdef XBOX_MESSAGE_SCREEN
	MenuManager_ProcessDialogTimer();
#endif

	if (Camera_GetScreenFadeStatus() != FADE_0)
		return;

	MenuManager_InitialiseChangedLanguageSettings();

	if (FrontEndMenuManager.m_bMenuActive) {
		MenuManager_UserInput();
		MenuManager_ProcessFileActions();
		DMAudio_Service();
#ifdef USE_TEXTURE_POOL
		// TODO
#endif
	}

	MenuManager_SwitchMenuOnAndOff();
}

#ifdef MAP_ENHANCEMENTS
#define ZOOM(x, y, in) \
	do { \
		if(FrontEndMenuManager.m_fMapSize >= MENU_Y(1000.0f) && in) \
			break; \
		float z2 = in? 1.1f : 1.f/1.1f; \
		FrontEndMenuManager.m_fMapCenterX += (x - FrontEndMenuManager.m_fMapCenterX) * (1.0f - z2); \
		FrontEndMenuManager.m_fMapCenterY += (y - FrontEndMenuManager.m_fMapCenterY) * (1.0f - z2); \
		\
		if (FrontEndMenuManager.m_fMapSize <= MENU_Y(MAP_MIN_SIZE) && !in) \
			break; \
		\
		FrontEndMenuManager.m_fMapSize *= z2; \
		FrontEndMenuManager.m_fMapCenterX = Menu_ClampMapCenter(FrontEndMenuManager.m_fMapCenterX, SCREEN_WIDTH/2, FrontEndMenuManager.m_fMapSize, MENU_X(MAP_MIN_SIZE)); \
		FrontEndMenuManager.m_fMapCenterY = Menu_ClampMapCenter(FrontEndMenuManager.m_fMapCenterY, SCREEN_HEIGHT/2, FrontEndMenuManager.m_fMapSize, MENU_Y(MAP_MIN_SIZE)); \
	} while(0)

#endif

// Handles Map, Audio and Stats
void
MenuManager_AdditionalOptionInput(bool *goBack)
{
	switch (FrontEndMenuManager.m_nCurrScreen) {
		case MENUPAGE_MAP:
		{
			static uint32 lastMapTick = 0;

			// FIX: All those macros were hardcoded values originally.

#ifndef MAP_ENHANCEMENTS
			if (Input_GetMouseWheelUpJustDown() || Input_GetMouseWheelUpJustUp() || Input_GetPageUp() || Pad_GetRightShoulder1(Pad_GetPad(0))) { // rouz edit (ChatGPT)
				if (Timer_GetTimeInMillisecondsPauseMode() - lastMapTick > 10) {
					// Delegate the zoomed in size to the C implementation
					FrontEndMenuManager.m_fMapSize = Menu_MapSizeZoomedIn(FrontEndMenuManager.m_fMapSize, MENU_Y(15.f), MENU_Y(1000.0f));
				}
			}
			if (Input_GetMouseWheelDownJustDown() || Input_GetMouseWheelDownJustUp() || Input_GetPageDown() || Pad_GetRightShoulder2(Pad_GetPad(0))) { // rouz edit (ChatGPT)
				if (Timer_GetTimeInMillisecondsPauseMode() - lastMapTick > 10) {
					if (FrontEndMenuManager.m_fMapSize > MENU_Y(MAP_MIN_SIZE)) {
						if (FrontEndMenuManager.m_fMapCenterY > SCREEN_HEIGHT/2)
							FrontEndMenuManager.m_fMapCenterY -= (FrontEndMenuManager.m_fMapCenterY - SCREEN_HEIGHT/2) / ((FrontEndMenuManager.m_fMapSize - MENU_Y(MAP_MIN_SIZE)) * 1/15.f);

						if (FrontEndMenuManager.m_fMapCenterY < SCREEN_HEIGHT/2)
							FrontEndMenuManager.m_fMapCenterY += (SCREEN_HEIGHT/2 - FrontEndMenuManager.m_fMapCenterY) / ((FrontEndMenuManager.m_fMapSize - MENU_Y(MAP_MIN_SIZE)) * 1/15.f);

						if (FrontEndMenuManager.m_fMapCenterX > SCREEN_WIDTH/2)
							FrontEndMenuManager.m_fMapCenterX -= (FrontEndMenuManager.m_fMapCenterX - SCREEN_WIDTH/2) / ((FrontEndMenuManager.m_fMapSize - MENU_X(MAP_MIN_SIZE)) * 1/15.f);

						if (FrontEndMenuManager.m_fMapCenterX < SCREEN_WIDTH/2)
							FrontEndMenuManager.m_fMapCenterX += (SCREEN_WIDTH/2 - FrontEndMenuManager.m_fMapCenterX) / ((FrontEndMenuManager.m_fMapSize - MENU_X(MAP_MIN_SIZE)) * 1/15.f);

						// Delegate the zoomed out size to the C implementation
						FrontEndMenuManager.m_fMapSize = Menu_MapSizeZoomedOut(FrontEndMenuManager.m_fMapSize, MENU_Y(15.f), MENU_Y(MAP_MIN_SIZE));
						FrontEndMenuManager.m_fMapCenterX = Menu_ClampMapCenter(FrontEndMenuManager.m_fMapCenterX, SCREEN_WIDTH/2, FrontEndMenuManager.m_fMapSize, MENU_X(MAP_MIN_SIZE));
						FrontEndMenuManager.m_fMapCenterY = Menu_ClampMapCenter(FrontEndMenuManager.m_fMapCenterY, SCREEN_HEIGHT/2, FrontEndMenuManager.m_fMapSize, MENU_Y(MAP_MIN_SIZE));
					} else {
						FrontEndMenuManager.m_fMapSize = MENU_Y(MAP_MIN_SIZE);
					}
				}
			}
#else
			// Adding marker
			if (FrontEndMenuManager.m_nMenuFadeAlpha == 255) {
				if (Input_GetRightMouseJustDown() || Pad_GetCrossJustDown(Pad_GetPad(0))) { // rouz edit (ChatGPT)
					if (mapCrosshair.y > FrontEndMenuManager.m_fMapCenterY - FrontEndMenuManager.m_fMapSize && mapCrosshair.y < FrontEndMenuManager.m_fMapCenterY + FrontEndMenuManager.m_fMapSize &&
						mapCrosshair.x > FrontEndMenuManager.m_fMapCenterX - FrontEndMenuManager.m_fMapSize && mapCrosshair.x < FrontEndMenuManager.m_fMapCenterX + FrontEndMenuManager.m_fMapSize) {

						// Don't ask me the meanings, I don't know. Found them by trying
						float diffX = FrontEndMenuManager.m_fMapCenterX - FrontEndMenuManager.m_fMapSize, diffY = FrontEndMenuManager.m_fMapCenterY - FrontEndMenuManager.m_fMapSize;
						float x = ((mapCrosshair.x - diffX) / (FrontEndMenuManager.m_fMapSize * 2)) * (WORLD_SIZE_X / MENU_MAP_WIDTH_SCALE) - (WORLD_SIZE_X / 2 + MENU_MAP_LEFT_OFFSET * MENU_MAP_LENGTH_UNIT);
						float y = (WORLD_SIZE_Y / 2 - MENU_MAP_TOP_OFFSET * MENU_MAP_LENGTH_UNIT) - ((mapCrosshair.y - diffY) / (FrontEndMenuManager.m_fMapSize * 2)) * (WORLD_SIZE_Y / MENU_MAP_HEIGHT_SCALE);
						Radar_ToggleTargetMarker(x, y);
						DMAudio_PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
					}
				}
			}

			if (Input_GetMouseWheelDown() || Input_GetPageDown() || Pad_GetRightShoulder2(Pad_GetPad(0))) { // rouz edit (ChatGPT)
				if (Input_GetMouseWheelDown() && FrontEndMenuManager.m_fMapSize > MENU_X(MAP_SIZE_TO_ALLOW_X_MOVE)) // rouz edit (ChatGPT)
					ZOOM(mapCrosshair.x, mapCrosshair.y, false);
				else
					ZOOM(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2, false);

			} else if (Input_GetMouseWheelUp() || Input_GetPageUp() || Pad_GetRightShoulder1(Pad_GetPad(0))) { // rouz edit (ChatGPT)
				if (Input_GetMouseWheelUp()) // rouz edit (ChatGPT)
					ZOOM(mapCrosshair.x, mapCrosshair.y, true);
				else
					ZOOM(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2, true);
			}
			
			static bool justResetPointer = false;
			if (Input_GetLeftMouse()) { // rouz edit (ChatGPT)
				if (!justResetPointer) {
					FrontEndMenuManager.m_fMapCenterX += FrontEndMenuManager.m_nMousePosX - FrontEndMenuManager.m_nMouseOldPosX;
					FrontEndMenuManager.m_fMapCenterY += FrontEndMenuManager.m_nMousePosY - FrontEndMenuManager.m_nMouseOldPosY;
					FrontEndMenuManager.m_fMapCenterX = Menu_ClampMapCenter(FrontEndMenuManager.m_fMapCenterX, SCREEN_WIDTH/2, FrontEndMenuManager.m_fMapSize, MENU_X(MAP_MIN_SIZE));
					FrontEndMenuManager.m_fMapCenterY = Menu_ClampMapCenter(FrontEndMenuManager.m_fMapCenterY, SCREEN_HEIGHT/2, FrontEndMenuManager.m_fMapSize, MENU_Y(MAP_MIN_SIZE));
				}
				justResetPointer = false;

			} else
#undef ZOOM
#endif

			{
				// This is else block of GetLeftMouse() if MAP_ENHANCEMENTS defined, so all of GetLeftMouse() conditions below being rendered useless. 

				if (Input_GetLeftMouse() && FrontEndMenuManager.m_nMousePosY < FrontEndMenuManager.m_nMouseOldPosY || Input_GetUp() || // rouz edit (ChatGPT)
					Pad_GetDPadUp(Pad_GetPad(0)) || Pad_GetAnalogueUpDown(Pad_GetPad(0)) < 0) {
					if (Timer_GetTimeInMillisecondsPauseMode() - lastMapTick > 10) {
						if ((FrontEndMenuManager.m_fMapSize - MENU_Y(MAP_MIN_SIZE)) + SCREEN_HEIGHT/2 > FrontEndMenuManager.m_fMapCenterY)
							FrontEndMenuManager.m_fMapCenterY += MENU_Y(15.f);
						FrontEndMenuManager.m_bShowMouse = false;
					}				
				}

				if (Input_GetLeftMouse() && FrontEndMenuManager.m_nMousePosY > FrontEndMenuManager.m_nMouseOldPosY || Input_GetDown() || // rouz edit (ChatGPT)
					Pad_GetDPadDown(Pad_GetPad(0)) || Pad_GetAnalogueUpDown(Pad_GetPad(0)) > 0) {
					if (Timer_GetTimeInMillisecondsPauseMode() - lastMapTick > 10) {
						if (SCREEN_HEIGHT/2 - (FrontEndMenuManager.m_fMapSize - MENU_Y(MAP_MIN_SIZE)) < FrontEndMenuManager.m_fMapCenterY)
							FrontEndMenuManager.m_fMapCenterY -= MENU_Y(15.f);
						FrontEndMenuManager.m_bShowMouse = false;
					}				
				}

				if (Input_GetLeftMouse() && FrontEndMenuManager.m_nMousePosX < FrontEndMenuManager.m_nMouseOldPosX || Input_GetLeft() || // rouz edit (ChatGPT)
					Pad_GetDPadLeft(Pad_GetPad(0)) || Pad_GetAnalogueLeftRight(Pad_GetPad(0)) < 0) {
					if (Timer_GetTimeInMillisecondsPauseMode() - lastMapTick > 10) {
						if (FrontEndMenuManager.m_fMapSize > MENU_X(MAP_SIZE_TO_ALLOW_X_MOVE) && FrontEndMenuManager.m_fMapSize - MENU_X(MAP_MIN_SIZE) + SCREEN_WIDTH/2 > FrontEndMenuManager.m_fMapCenterX)
							FrontEndMenuManager.m_fMapCenterX += MENU_X(15.f);
						FrontEndMenuManager.m_bShowMouse = false;
					}				
				}

				if (Input_GetLeftMouseJustUp()) { // rouz edit (ChatGPT)
					// The coordinates in aScreens->MENUPAGE_MAP.
					if (FrontEndMenuManager.m_nMousePosX > MENU_X_LEFT_ALIGNED(60.0f) && FrontEndMenuManager.m_nMousePosX < MENU_X_LEFT_ALIGNED(140.0f)) {
						if (FrontEndMenuManager.m_nMousePosY > MENU_Y(375.0f) && FrontEndMenuManager.m_nMousePosY < MENU_Y(400.0f)) {
								FrontEndMenuManager.m_nHoverOption = HOVEROPTION_RANDOM_ITEM;
								(*goBack) = true;
						}
					}
				}

				if (Input_GetLeftMouse() && FrontEndMenuManager.m_nMousePosX > FrontEndMenuManager.m_nMouseOldPosX || Input_GetRight() || // rouz edit (ChatGPT)
					Pad_GetDPadRight(Pad_GetPad(0)) || Pad_GetAnalogueLeftRight(Pad_GetPad(0)) > 0) {
					if (Timer_GetTimeInMillisecondsPauseMode() - lastMapTick > 10) {
						if (FrontEndMenuManager.m_fMapSize > MENU_X(MAP_SIZE_TO_ALLOW_X_MOVE) && SCREEN_WIDTH/2 - (FrontEndMenuManager.m_fMapSize - MENU_X(MAP_MIN_SIZE)) < FrontEndMenuManager.m_fMapCenterX)
							FrontEndMenuManager.m_fMapCenterX -= MENU_X(15.f);
						FrontEndMenuManager.m_bShowMouse = false;
					}				
				}
			}


			if (Timer_GetTimeInMillisecondsPauseMode() - lastMapTick > 10)
				lastMapTick = Timer_GetTimeInMillisecondsPauseMode();

#ifndef MAP_ENHANCEMENTS
			if (Input_GetLeftMouseJustUp()) // rouz edit (ChatGPT)
				MenuManager_CentreMousePointer();
#endif

			if (Input_GetLeftMouse()) { // rouz edit (ChatGPT)
				if (FrontEndMenuManager.m_nMousePosX < SCREEN_STRETCH_X(20.0f) || FrontEndMenuManager.m_nMousePosX > SCREEN_STRETCH_X(620.0f) || FrontEndMenuManager.m_nMousePosY < SCREEN_STRETCH_Y(20.0f) || FrontEndMenuManager.m_nMousePosY > SCREEN_STRETCH_Y(428.0f)) {
#ifdef MAP_ENHANCEMENTS
					justResetPointer = true;
#endif
					MenuManager_CentreMousePointer();
				}
			}
			if (!Input_GetLeftMouse() && !FrontEndMenuManager.m_bShowMouse && (FrontEndMenuManager.m_nMouseOldPosX != FrontEndMenuManager.m_nMousePosX || FrontEndMenuManager.m_nMouseOldPosY != FrontEndMenuManager.m_nMousePosY)) { // rouz edit (ChatGPT)
				FrontEndMenuManager.m_bShowMouse = true;
			}

			static bool pressedL = false;

			if (!Input_GetChar('L') && !Input_GetChar('l')) { // rouz edit (ChatGPT)
				pressedL = false;
			}

			if (!pressedL) {
				if (Input_GetChar('L') || Input_GetChar('l')) { // rouz edit (ChatGPT)
					FrontEndMenuManager.m_PrefsShowLegends = !FrontEndMenuManager.m_PrefsShowLegends;
					pressedL = true;
				}
			}
			break;
		}
		case MENUPAGE_SOUND_SETTINGS:
			if (MenuManager_CheckHover(MENU_X_LEFT_ALIGNED(177.f), MENU_X_LEFT_ALIGNED(238.f), MENU_Y(MENURADIO_SELECTOR_START_Y - 13.f), MENU_Y(MENURADIO_SELECTOR_START_Y + MENURADIO_SELECTOR_HEIGHT - 8.f))) {
					FrontEndMenuManager.m_nHoverOption = HOVEROPTION_PREV_RADIO;
			}

			if (MenuManager_CheckHover(MENU_X_LEFT_ALIGNED(422.f), MENU_X_LEFT_ALIGNED(491.f), MENU_Y(MENURADIO_SELECTOR_START_Y - 13.f), MENU_Y(MENURADIO_SELECTOR_START_Y + MENURADIO_SELECTOR_HEIGHT - 8.f))) {
					FrontEndMenuManager.m_nHoverOption = HOVEROPTION_NEXT_RADIO;
			}
			break;
		case MENUPAGE_STATS:
		{
			if (Input_GetMouseWheelUpJustDown() || Input_GetMouseWheelUpJustUp() || Input_GetUp() || // rouz edit (ChatGPT)
				Pad_GetDPadUp(Pad_GetPad(0)) || Pad_GetAnalogueUpDown(Pad_GetPad(0)) < 0) {

				FrontEndMenuManager.m_StatsScrollSpeed = 20.0f;
				FrontEndMenuManager.m_StatsScrollDirection = 0;

			} else if (Input_GetMouseWheelDownJustDown() || Input_GetMouseWheelDownJustUp() || Input_GetDown() || // rouz edit (ChatGPT)
				Pad_GetDPadDown(Pad_GetPad(0)) || Pad_GetAnalogueUpDown(Pad_GetPad(0)) > 0) {
				
				FrontEndMenuManager.m_StatsScrollSpeed = 20.0f;
				FrontEndMenuManager.m_StatsScrollDirection = 1;

			} else if (Input_GetChar(' ')) { // rouz edit (ChatGPT)
				FrontEndMenuManager.m_StatsScrollSpeed = 0.0f;
			} else
				FrontEndMenuManager.m_StatsScrollSpeed = 150.0f;

			static bool pressedS = false;

			if (!Input_GetChar('S') && !Input_GetChar('s')) { // rouz edit (ChatGPT)
				pressedS = false;
			}

			if (!pressedS) {
				if (Input_GetChar('S') || Input_GetChar('s')) { // rouz edit (ChatGPT)
					MenuManager_ExportStats();
					FrontEndMenuManager.m_nHelperTextMsgId = 4;
					FrontEndMenuManager.m_nHelperTextAlpha = 300;
					pressedS = true;
				}
			}
			break;
		}
	}
}

// Not original name
void
MenuManager_ExportStats(void)
{
	char date[10];
	FileMgr_SetDirMyDocuments();
	//+ rouz edit (ChatGPT)
	// Select the original compiler-specific local date formatter
#if !defined(_MSC_VER) && !defined(__CWCC__)
	Platform_StrDate(date);
#else
	_strdate(date);
#endif
	//- rouz edit (ChatGPT)
	wchar *lastMission = Text_Get(&TheText,Stats_LastMissionPassedName[0] == '\0' ? "ITBEG" : Stats_LastMissionPassedName);
	FILE *txtFile = fopen("stats.txt", "w");

	if (txtFile) {
		int statLines = Stats_ConstructStatLine(99999);
		fprintf(txtFile, "-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-\n");
		fprintf(txtFile, "\t\t\tGTA VICE CITY %s\n", UnicodeToAscii(Text_Get(&TheText,"FEH_STA")));
		fprintf(txtFile, "-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-\n\n\n");
		fprintf(txtFile, "%s: ", UnicodeToAscii(Text_Get(&TheText,"FES_CMI")));
		fprintf(txtFile, "%s\n", UnicodeToAscii(lastMission));
		fprintf(txtFile, "%s: ", UnicodeToAscii(Text_Get(&TheText,"FES_DAT")));
		fprintf(txtFile, "%s\n\n\n", date);
		fprintf(txtFile, "%s  ", UnicodeToAscii(Text_Get(&TheText,"CRIMRA")));
		UnicodeStrcpy(gUString, Stats_FindCriminalRatingString());
		fprintf(txtFile, "%s (%d)\n\n\n", UnicodeToAscii(gUString), Stats_FindCriminalRatingNumber());
		for (int i = 0; i < statLines; ++i) {
			Stats_ConstructStatLine(i);
			char *statKey = UnicodeToAscii(gUString);
			if (statKey[0] != '\0')
				fprintf(txtFile, "- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -\n%s\n", statKey);

			char *statValue = UnicodeToAscii(gUString2);
			for (int j = 0; statValue[j] != '\0'; ++j) {
				if (statValue[j] == '_')
					statValue[j] = '\xBA'; // This is degree symbol, but my editors keeps messing up with it so I wrote hex representation
			}
			if (statValue)
				fprintf(txtFile, "%s\n\n", statValue);
		}
		fprintf(txtFile, "-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-\n\n");
	}
	fclose(txtFile);
	FILE *htmlFile = fopen("stats.html", "w");
	if (htmlFile) {
		int statLines = Stats_ConstructStatLine(99999);
		fprintf(htmlFile, "<title>Grand Theft Auto Vice City Stats</title>\n");
		fprintf(htmlFile, "<body bgcolor=\"#FF00CC\" leftmargin=\"10\" topmargin=\"10\" marginwidth=\"10\" marginheight=\"10\">\n");
		fprintf(htmlFile, "<table width=\"560\" align=\"center\" border=\"0\" cellpadding=\"5\" cellspacing=\"0\">\n");
		fprintf(htmlFile, "<tr align=\"center\" valign=\"top\"> \n");
		fprintf(htmlFile, "<td height=\"59\" colspan=\"2\" bgcolor=\"#FFCCFF\"><div align=\"center\"><font color=\"#FF00CC\" size=\"3\" "
			"face=\"Arial, \n");
		fprintf(htmlFile, "Helvetica, sans-serif\">-------------------------------------------------------------------------</font><font \n");
		fprintf(htmlFile, "size=\"3\" face=\"Arial, Helvetica, sans-serif\"><br>\n");
		fprintf(htmlFile, "<strong><font color=\"#000000\">GRAND THEFT AUTO VICE CITY ");
		fprintf(htmlFile, "%s</font></strong><br><font\n", UnicodeToAscii(Text_Get(&TheText,"FEH_STA")));
		fprintf(htmlFile, "color=\"#FF00CC\">-------------------------------------------------------------------------</font></font></div></td> </tr>\n");
		fprintf(htmlFile, "<tr align=\"left\" valign=\"top\" bgcolor=\"#FFFFFF\">     <td height=\"22\" colspan=\"2\">&nbsp;</td>  </tr>\n");
		fprintf(htmlFile, "<tr align=\"left\" valign=\"top\" bgcolor=\"#FFFFFF\"> \n");
		fprintf(htmlFile,
			"<td height=\"40\" colspan=\"2\"> <p><font color=\"#00CC00\" size=\"2\" face=\"Arial, Helvetica, sans-serif\">"
			"<strong><font color=\"#009900\" size=\"1\">%s: \n", UnicodeToAscii(Text_Get(&TheText,"FES_DAT")));
		fprintf(htmlFile, "%s</font><br>        %s: </strong>", date, UnicodeToAscii(Text_Get(&TheText,"FES_CMI")));
		fprintf(htmlFile, "%s<strong><br></strong> </font></p></td></tr>\n", UnicodeToAscii(lastMission));
		fprintf(htmlFile, "<tr align=\"left\" valign=\"top\" bgcolor=\"#CCCCCC\"> <td height=\"5\" colspan=\"2\"></td> </tr> <tr align=\""
			"left\" valign=\"top\" bgcolor=\"#FFFFFF\"> \n");
		fprintf(htmlFile, "<td height=\"10\" colspan=\"2\"></td> </tr> <tr align=\"left\" valign=\"top\" bgcolor=\"#FFFFFF\"> \n");
		fprintf(htmlFile, "<td height=\"20\" colspan=\"2\"><font color=\"#FF00CC\" size=\"2\" face=\"Arial, Helvetica, sans-serif\"><str"
			"ong>%s</strong>\n", UnicodeToAscii(Text_Get(&TheText,"CRIMRA")));

		UnicodeStrcpy(gUString, Stats_FindCriminalRatingString());
		char *statKey = UnicodeToAscii(gUString);
		int rating = Stats_FindCriminalRatingNumber();
		fprintf(htmlFile, "%s (%d)</font></td>  </tr>  <tr align=\"left\" valign=\"top\" bgcolor=\"#FFFFFF\"><td height=\"10\" colspan=\""
			"2\"></td>  </tr>\n", statKey, rating);

		for (int k = 0; k < statLines; ++k) {
			Stats_ConstructStatLine(k);
			statKey = UnicodeToAscii(gUString);
			if (statKey[0] != '\0')
				fprintf(htmlFile, "</font></strong></div></td> </tr> <tr align=\"left\" valign=\"top\" bgcolor=\"#FFFFFF\">  <td height=\"10"
					"\" colspan=\"2\"></td> </tr>\n");

			fprintf(htmlFile, "<tr align=\"left\" valign=\"top\"><td width=\"500\" height=\"22\" bgcolor=\"#FFCCFF\"><font color=\"#FF00CC"
				"\" size=\"2\" face=\"Arial, Helvetica, sans-serif\"><strong>\n");

			if (statKey[0] != '\0')
				fprintf(htmlFile, "%s", statKey);
			else
				fprintf(htmlFile, " ");

			fprintf(htmlFile, "</strong></font></td> <td width=\"500\" align=\"right\" valign=\"middle\" bgcolor=\"#FFCCFF\"> <div align=\""
				"right\"><strong><font color=\"#FF00CC\">\n");

			char *statValue = UnicodeToAscii(gUString2);
			for (int l = 0; statValue[l] != '\0'; ++l) {
				if (statValue[l] == '_')
					statValue[l] = '\xBA'; // This is degree symbol, but my editors keeps messing up with it so I wrote hex representation
			}
			if (statValue)
				fprintf(htmlFile, "%s", statValue);
			else
				fprintf(htmlFile, " ");
		}
		fprintf(htmlFile, "</font></strong></div></td> </tr> <tr align=\"left\" valign=\"top\" bgcolor=\"#FFFFFF\">  <td height=\"10\" c"
			"olspan=\"2\"></td> </tr>\n");
		fprintf(htmlFile, "</table><br><table width=\"560\" border=\"0\"  align=\"center\" cellspacing=\"0\" cellpadding=\"5\"><tr align"
			"=\"center\" valign=\"middle\" bgcolor=\"#FFCCFF\">");
		fprintf(htmlFile, "<td><font color=\"#000000\" size=\"2\" face=\"Arial, Helvetica, sans-serif\"><a href=\"http://www.rockstargam"
			"es.com/vicecity\">rockstargames.com/vicecity</a></font></td>\n");
		fprintf(htmlFile, "<td><font color=\"#000000\" size=\"2\" face=\"Arial, Helvetica, sans-serif\"><a href=\"http://www.rockstargam"
			"es.com\">rockstargames.com</a></font></td>\n");
		fprintf(htmlFile, "<td><font color=\"#000000\" size=\"2\" face=\"Arial, Helvetica, sans-serif\">&nbsp;<a href=\"http://www.rocks"
			"tarnorth.com\">rockstarnorth.com</a></font></td></tr>\n");
		fprintf(htmlFile, "</table>\n</body>\n");
	}
	fclose(htmlFile);
	FileMgr_SetDir("");
}

// Original name is unknown
void
MenuManager_PrintRadioSelector(void)
{
	static uint32 lastRadioChange = 0;

	FE_Draw2DPolygon(MENU_X_LEFT_ALIGNED(418.f), MENU_Y(MENURADIO_SELECTOR_START_Y + MENURADIO_SELECTOR_HEIGHT),
		MENU_X_LEFT_ALIGNED(228.f), MENU_Y(MENURADIO_SELECTOR_START_Y + MENURADIO_SELECTOR_HEIGHT),
		MENU_X_LEFT_ALIGNED(428.f), MENU_Y(MENURADIO_SELECTOR_START_Y),
		MENU_X_LEFT_ALIGNED(238.f), MENU_Y(MENURADIO_SELECTOR_START_Y), RGBA_Make(RADIO_SELECTOR_COLOR.r, RADIO_SELECTOR_COLOR.g, RADIO_SELECTOR_COLOR.b, MenuManager_FadeIn(180)));

	int rightMostSprite, rightMostStation;
	if (DMAudio_IsMP3RadioChannelAvailable()) {
		rightMostSprite = MENUSPRITE_MP3;
		rightMostStation = USERTRACK;
	} else {
		rightMostSprite = MENUSPRITE_WAVE;
		rightMostStation = WAVE;
	}
 #ifdef THIS_IS_STUPID

	// First radio
	if (FrontEndMenuManager.m_ScrollRadioBy == 1) {
		if (FrontEndMenuManager.m_PrefsRadioStation == 1) {
			FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[rightMostSprite]),FrontEndMenuManager.m_LeftMostRadioX, MENU_Y(MENURADIO_ICON_Y), MENU_X(MENURADIO_ICON_SIZE), MENU_Y(MENURADIO_ICON_SIZE),
				RGBA_Make(INACTIVE_RADIO_COLOR.r, INACTIVE_RADIO_COLOR.g, INACTIVE_RADIO_COLOR.b, MenuManager_FadeIn(INACTIVE_RADIO_COLOR.a)));
		} else if ( FrontEndMenuManager.m_PrefsRadioStation == 0) {
			FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[rightMostSprite - 1]),FrontEndMenuManager.m_LeftMostRadioX, MENU_Y(MENURADIO_ICON_Y), MENU_X(MENURADIO_ICON_SIZE), MENU_Y(MENURADIO_ICON_SIZE),
				RGBA_Make(INACTIVE_RADIO_COLOR.r, INACTIVE_RADIO_COLOR.g, INACTIVE_RADIO_COLOR.b, MenuManager_FadeIn(INACTIVE_RADIO_COLOR.a)));
		} else {
			FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[FrontEndMenuManager.m_PrefsRadioStation + MENUSPRITE_WILDSTYLE - 2]),FrontEndMenuManager.m_LeftMostRadioX, MENU_Y(MENURADIO_ICON_Y), MENU_X(MENURADIO_ICON_SIZE), MENU_Y(MENURADIO_ICON_SIZE),
				RGBA_Make(INACTIVE_RADIO_COLOR.r, INACTIVE_RADIO_COLOR.g, INACTIVE_RADIO_COLOR.b, MenuManager_FadeIn(INACTIVE_RADIO_COLOR.a)));
		}
	}

	// Second
	if (FrontEndMenuManager.m_PrefsRadioStation == 0) {
		FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[rightMostSprite]),FrontEndMenuManager.m_LeftMostRadioX + MENU_X(MENURADIO_ICON_SIZE), MENU_Y(MENURADIO_ICON_Y), MENU_X(MENURADIO_ICON_SIZE), MENU_Y(MENURADIO_ICON_SIZE),
			RGBA_Make(INACTIVE_RADIO_COLOR.r, INACTIVE_RADIO_COLOR.g, INACTIVE_RADIO_COLOR.b, MenuManager_FadeIn(INACTIVE_RADIO_COLOR.a)));
	} else {
		FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[FrontEndMenuManager.m_PrefsRadioStation + MENUSPRITE_WILDSTYLE - 1]),FrontEndMenuManager.m_LeftMostRadioX + MENU_X(MENURADIO_ICON_SIZE), MENU_Y(MENURADIO_ICON_Y), MENU_X(MENURADIO_ICON_SIZE),
			MENU_Y(MENURADIO_ICON_SIZE), RGBA_Make(INACTIVE_RADIO_COLOR.r, INACTIVE_RADIO_COLOR.g, INACTIVE_RADIO_COLOR.b, MenuManager_FadeIn(INACTIVE_RADIO_COLOR.a)));
	}

	// Third (middle)
	int prevStation = FrontEndMenuManager.m_PrefsRadioStation - 1;
	if (prevStation == rightMostStation) {
		FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_WILDSTYLE + 1]),FrontEndMenuManager.m_LeftMostRadioX + MENU_X(MENURADIO_ICON_SIZE * 3), MENU_Y(MENURADIO_ICON_Y), MENU_X(MENURADIO_ICON_SIZE), MENU_Y(MENURADIO_ICON_SIZE),
			RGBA_Make(INACTIVE_RADIO_COLOR.r, INACTIVE_RADIO_COLOR.g, INACTIVE_RADIO_COLOR.b, MenuManager_FadeIn(INACTIVE_RADIO_COLOR.a)));
	} else if ( prevStation == rightMostStation - 1) {
		FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_WILDSTYLE]),FrontEndMenuManager.m_LeftMostRadioX + MENU_X(MENURADIO_ICON_SIZE * 3), MENU_Y(MENURADIO_ICON_Y), MENU_X(MENURADIO_ICON_SIZE), MENU_Y(MENURADIO_ICON_SIZE),
			RGBA_Make(INACTIVE_RADIO_COLOR.r, INACTIVE_RADIO_COLOR.g, INACTIVE_RADIO_COLOR.b, MenuManager_FadeIn(INACTIVE_RADIO_COLOR.a)));
	} else {
		FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[FrontEndMenuManager.m_PrefsRadioStation + MENUSPRITE_WILDSTYLE + 1]),FrontEndMenuManager.m_LeftMostRadioX + MENU_X(MENURADIO_ICON_SIZE * 3), MENU_Y(MENURADIO_ICON_Y), MENU_X(MENURADIO_ICON_SIZE), MENU_Y(MENURADIO_ICON_SIZE),
			RGBA_Make(INACTIVE_RADIO_COLOR.r, INACTIVE_RADIO_COLOR.g, INACTIVE_RADIO_COLOR.b, MenuManager_FadeIn(INACTIVE_RADIO_COLOR.a)));
	}

	// Fifth
	if (FrontEndMenuManager.m_ScrollRadioBy == -1) {
		int prevStation = FrontEndMenuManager.m_PrefsRadioStation - 1;
		if (prevStation == rightMostStation) {
			FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_WILDSTYLE + 4]),FrontEndMenuManager.m_LeftMostRadioX + MENU_X(MENURADIO_ICON_SIZE * 4), MENU_Y(MENURADIO_ICON_Y), MENU_X(MENURADIO_ICON_SIZE), MENU_Y(MENURADIO_ICON_SIZE),
				RGBA_Make(INACTIVE_RADIO_COLOR.r, INACTIVE_RADIO_COLOR.g, INACTIVE_RADIO_COLOR.b, MenuManager_FadeIn(INACTIVE_RADIO_COLOR.a)));
		} else if (prevStation == rightMostStation - 1) {
			FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_WILDSTYLE + 1]),FrontEndMenuManager.m_LeftMostRadioX + MENU_X(MENURADIO_ICON_SIZE * 4), MENU_Y(MENURADIO_ICON_Y), MENU_X(MENURADIO_ICON_SIZE), MENU_Y(MENURADIO_ICON_SIZE),
				RGBA_Make(INACTIVE_RADIO_COLOR.r, INACTIVE_RADIO_COLOR.g, INACTIVE_RADIO_COLOR.b, MenuManager_FadeIn(INACTIVE_RADIO_COLOR.a)));
		} else if ( prevStation == rightMostStation - 2) {
			FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_WILDSTYLE]),FrontEndMenuManager.m_LeftMostRadioX + MENU_X(MENURADIO_ICON_SIZE * 4), MENU_Y(MENURADIO_ICON_Y), MENU_X(MENURADIO_ICON_SIZE), MENU_Y(MENURADIO_ICON_SIZE),
				RGBA_Make(INACTIVE_RADIO_COLOR.r, INACTIVE_RADIO_COLOR.g, INACTIVE_RADIO_COLOR.b, MenuManager_FadeIn(INACTIVE_RADIO_COLOR.a)));
		} else {
			FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[FrontEndMenuManager.m_PrefsRadioStation + MENUSPRITE_WILDSTYLE + 2]),FrontEndMenuManager.m_LeftMostRadioX + MENU_X(MENURADIO_ICON_SIZE * 4), MENU_Y(MENURADIO_ICON_Y), MENU_X(MENURADIO_ICON_SIZE), MENU_Y(MENURADIO_ICON_SIZE),
				RGBA_Make(INACTIVE_RADIO_COLOR.r, INACTIVE_RADIO_COLOR.g, INACTIVE_RADIO_COLOR.b, MenuManager_FadeIn(INACTIVE_RADIO_COLOR.a)));
		}
	}

	// Fourth
	if (FrontEndMenuManager.m_ScrollRadioBy == 0) {
		FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[FrontEndMenuManager.m_PrefsRadioStation + MENUSPRITE_WILDSTYLE]),FrontEndMenuManager.m_LeftMostRadioX + MENU_X(MENURADIO_ICON_SIZE * 2 - 10.f), MENU_Y(MENURADIO_ICON_Y - 10.f), MENU_X(MENURADIO_ICON_SIZE) + MENU_X(20.f), MENU_Y(MENURADIO_ICON_SIZE) + MENU_Y(20.f),
			RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
	} else {	
		if (FrontEndMenuManager.m_PrefsRadioStation - 1 == rightMostStation) {
			FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_WILDSTYLE]),FrontEndMenuManager.m_LeftMostRadioX + MENU_X(MENURADIO_ICON_SIZE * 2), MENU_Y(MENURADIO_ICON_Y), MENU_X(MENURADIO_ICON_SIZE), MENU_Y(MENURADIO_ICON_SIZE),
				RGBA_Make(INACTIVE_RADIO_COLOR.r, INACTIVE_RADIO_COLOR.g, INACTIVE_RADIO_COLOR.b, MenuManager_FadeIn(INACTIVE_RADIO_COLOR.a)));
		} else {
			FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[FrontEndMenuManager.m_PrefsRadioStation + MENUSPRITE_WILDSTYLE]),FrontEndMenuManager.m_LeftMostRadioX + MENU_X(MENURADIO_ICON_SIZE * 2), MENU_Y(MENURADIO_ICON_Y), MENU_X(MENURADIO_ICON_SIZE), MENU_Y(MENURADIO_ICON_SIZE),
				RGBA_Make(INACTIVE_RADIO_COLOR.r, INACTIVE_RADIO_COLOR.g, INACTIVE_RADIO_COLOR.b, MenuManager_FadeIn(INACTIVE_RADIO_COLOR.a)));
		}
	}
#else
	int first = ((FrontEndMenuManager.m_PrefsRadioStation - 2) + rightMostStation + 1) % (rightMostStation + 1);
	int second = ((FrontEndMenuManager.m_PrefsRadioStation - 1) + rightMostStation + 1) % (rightMostStation + 1);
	int third = ((FrontEndMenuManager.m_PrefsRadioStation) + rightMostStation + 1) % (rightMostStation + 1);
	int fourth = ((FrontEndMenuManager.m_PrefsRadioStation + 1) + rightMostStation + 1) % (rightMostStation + 1);
	int fifth = ((FrontEndMenuManager.m_PrefsRadioStation + 2) + rightMostStation + 1) % (rightMostStation + 1);

	// First one is only drawn on transition to next
	if (FrontEndMenuManager.m_ScrollRadioBy == 1) {
		FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[first + MENUSPRITE_WILDSTYLE]),FrontEndMenuManager.m_LeftMostRadioX, MENU_Y(MENURADIO_ICON_Y), MENU_X(MENURADIO_ICON_SIZE), MENU_Y(MENURADIO_ICON_SIZE),
			RGBA_Make(INACTIVE_RADIO_COLOR.r, INACTIVE_RADIO_COLOR.g, INACTIVE_RADIO_COLOR.b, MenuManager_FadeIn(INACTIVE_RADIO_COLOR.a)));
	}

	// Second
	FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[second + MENUSPRITE_WILDSTYLE]),FrontEndMenuManager.m_LeftMostRadioX + MENU_X(MENURADIO_ICON_SIZE), MENU_Y(MENURADIO_ICON_Y), MENU_X(MENURADIO_ICON_SIZE), MENU_Y(MENURADIO_ICON_SIZE),
		RGBA_Make(INACTIVE_RADIO_COLOR.r, INACTIVE_RADIO_COLOR.g, INACTIVE_RADIO_COLOR.b, MenuManager_FadeIn(INACTIVE_RADIO_COLOR.a)));

	// Fourth
	FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[fourth + MENUSPRITE_WILDSTYLE]),FrontEndMenuManager.m_LeftMostRadioX + MENU_X(MENURADIO_ICON_SIZE * 3), MENU_Y(MENURADIO_ICON_Y), MENU_X(MENURADIO_ICON_SIZE), MENU_Y(MENURADIO_ICON_SIZE),
		RGBA_Make(INACTIVE_RADIO_COLOR.r, INACTIVE_RADIO_COLOR.g, INACTIVE_RADIO_COLOR.b, MenuManager_FadeIn(INACTIVE_RADIO_COLOR.a)));

	// Fifth one is only drawn on transition to prev.
	if (FrontEndMenuManager.m_ScrollRadioBy == -1) {
		FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[fifth + MENUSPRITE_WILDSTYLE]),FrontEndMenuManager.m_LeftMostRadioX + MENU_X(MENURADIO_ICON_SIZE * 4), MENU_Y(MENURADIO_ICON_Y), MENU_X(MENURADIO_ICON_SIZE), MENU_Y(MENURADIO_ICON_SIZE),
			RGBA_Make(INACTIVE_RADIO_COLOR.r, INACTIVE_RADIO_COLOR.g, INACTIVE_RADIO_COLOR.b, MenuManager_FadeIn(INACTIVE_RADIO_COLOR.a)));
	}

	// Middle one(third) is colored differently depending on if it's in transition.
	// If not in transition then this icon indicates selected radio, and should be on top of all icons. thus drawn last
	if (FrontEndMenuManager.m_ScrollRadioBy != 0) {
		FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[third + MENUSPRITE_WILDSTYLE]),FrontEndMenuManager.m_LeftMostRadioX + MENU_X(MENURADIO_ICON_SIZE * 2), MENU_Y(MENURADIO_ICON_Y), MENU_X(MENURADIO_ICON_SIZE), MENU_Y(MENURADIO_ICON_SIZE),
			RGBA_Make(INACTIVE_RADIO_COLOR.r, INACTIVE_RADIO_COLOR.g, INACTIVE_RADIO_COLOR.b, MenuManager_FadeIn(INACTIVE_RADIO_COLOR.a)));		
	} else {
		FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[third + MENUSPRITE_WILDSTYLE]),FrontEndMenuManager.m_LeftMostRadioX + MENU_X(MENURADIO_ICON_SIZE * 2 - 10.f), MENU_Y(MENURADIO_ICON_Y - 10.f), MENU_X(MENURADIO_ICON_SIZE) + MENU_X(20.f), MENU_Y(MENURADIO_ICON_SIZE) + MENU_Y(20.f),
			RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
	}
#endif

	static bool radioChangeRequested = false;
	static uint32 lastScrollCheck = 0;
	if (Timer_GetTimeInMillisecondsPauseMode() - lastScrollCheck > 17) {
		if (FrontEndMenuManager.m_ScrollRadioBy == 1) {
			if (FrontEndMenuManager.m_LeftMostRadioX > MENU_X_LEFT_ALIGNED(MENURADIO_ICON_FIRST_X - MENURADIO_ICON_SIZE)) {
				FrontEndMenuManager.m_LeftMostRadioX -= MENU_X(6.f);
			} else {
				FrontEndMenuManager.m_ScrollRadioBy = 0;
				lastRadioChange = Timer_GetTimeInMillisecondsPauseMode();
				radioChangeRequested = true;
			}
		}
		if (FrontEndMenuManager.m_ScrollRadioBy == -1) {
			if (FrontEndMenuManager.m_LeftMostRadioX < MENU_X_LEFT_ALIGNED(MENURADIO_ICON_FIRST_X - MENURADIO_ICON_SIZE)) {
				FrontEndMenuManager.m_LeftMostRadioX += MENU_X(6.f);
			} else {
				FrontEndMenuManager.m_ScrollRadioBy = 0;
				lastRadioChange = Timer_GetTimeInMillisecondsPauseMode();
				radioChangeRequested = true;
			}
		}
		lastScrollCheck = Timer_GetTimeInMillisecondsPauseMode();
	}
	// Background behind arrows
	FE_Draw2DPolygon(MENU_X_LEFT_ALIGNED(228.f), MENU_Y(MENURADIO_SELECTOR_START_Y + MENURADIO_SELECTOR_HEIGHT),
		MENU_X_LEFT_ALIGNED(168.f), MENU_Y(MENURADIO_SELECTOR_START_Y + MENURADIO_SELECTOR_HEIGHT),
		MENU_X_LEFT_ALIGNED(238.f), MENU_Y(MENURADIO_SELECTOR_START_Y),
		MENU_X_LEFT_ALIGNED(178.f), MENU_Y(MENURADIO_SELECTOR_START_Y),
		RGBA_Make(RADIO_SELECTOR_COLOR.r, RADIO_SELECTOR_COLOR.g, RADIO_SELECTOR_COLOR.b, MenuManager_FadeIn(255)));
	
	FE_Draw2DPolygon(MENU_X_LEFT_ALIGNED(478.f), MENU_Y(MENURADIO_SELECTOR_START_Y + MENURADIO_SELECTOR_HEIGHT),
		MENU_X_LEFT_ALIGNED(418.f), MENU_Y(MENURADIO_SELECTOR_START_Y + MENURADIO_SELECTOR_HEIGHT),
		MENU_X_LEFT_ALIGNED(488.f), MENU_Y(MENURADIO_SELECTOR_START_Y),
		MENU_X_LEFT_ALIGNED(428.f), MENU_Y(MENURADIO_SELECTOR_START_Y),
		RGBA_Make(RADIO_SELECTOR_COLOR.r, RADIO_SELECTOR_COLOR.g, RADIO_SELECTOR_COLOR.b, MenuManager_FadeIn(255)));
	
	// Arrows and their shadows
	FE_Draw2DPolygon(MENU_X_LEFT_ALIGNED(216.f), MENU_Y(MENURADIO_SELECTOR_START_Y + 48.f), MENU_X_LEFT_ALIGNED(196.f), MENU_Y(MENURADIO_SELECTOR_START_Y + 36.f), MENU_X_LEFT_ALIGNED(216.f), MENU_Y(MENURADIO_SELECTOR_START_Y + 22.f), MENU_X_LEFT_ALIGNED(196.f), MENU_Y(MENURADIO_SELECTOR_START_Y + 36.f), RGBA_Make(0, 0, 0, MenuManager_FadeIn(255)));
	FE_Draw2DPolygon(MENU_X_LEFT_ALIGNED(213.f), MENU_Y(MENURADIO_SELECTOR_START_Y + 45.f), MENU_X_LEFT_ALIGNED(193.f), MENU_Y(MENURADIO_SELECTOR_START_Y + 33.f), MENU_X_LEFT_ALIGNED(213.f), MENU_Y(MENURADIO_SELECTOR_START_Y + 19.f), MENU_X_LEFT_ALIGNED(193.f), MENU_Y(MENURADIO_SELECTOR_START_Y + 33.f), RGBA_Make(97, 194, 247, MenuManager_FadeIn(255)));
	FE_Draw2DPolygon(MENU_X_LEFT_ALIGNED(440.f), MENU_Y(MENURADIO_SELECTOR_START_Y + 48.f), MENU_X_LEFT_ALIGNED(460.f), MENU_Y(MENURADIO_SELECTOR_START_Y + 36.f), MENU_X_LEFT_ALIGNED(440.f), MENU_Y(MENURADIO_SELECTOR_START_Y + 22.f), MENU_X_LEFT_ALIGNED(460.f), MENU_Y(MENURADIO_SELECTOR_START_Y + 36.f), RGBA_Make(0, 0, 0, MenuManager_FadeIn(255)));
	FE_Draw2DPolygon(MENU_X_LEFT_ALIGNED(443.f), MENU_Y(MENURADIO_SELECTOR_START_Y + 45.f), MENU_X_LEFT_ALIGNED(463.f), MENU_Y(MENURADIO_SELECTOR_START_Y + 33.f), MENU_X_LEFT_ALIGNED(443.f), MENU_Y(MENURADIO_SELECTOR_START_Y + 19.f), MENU_X_LEFT_ALIGNED(463.f), MENU_Y(MENURADIO_SELECTOR_START_Y + 33.f), RGBA_Make(97, 194, 247, MenuManager_FadeIn(255)));
	if (radioChangeRequested) {
		if (Timer_GetTimeInMillisecondsPauseMode() - lastRadioChange > 50) {
			DMAudio_SetRadioInCar(FrontEndMenuManager.m_PrefsRadioStation);
			DMAudio_PlayFrontEndTrack(FrontEndMenuManager.m_PrefsRadioStation, TRUE);
			OutputDebugString("FRONTEND RADIO STATION CHANGED");
			lastRadioChange = Timer_GetTimeInMillisecondsPauseMode();
			radioChangeRequested = false;
		}
	}
}

// Original name is unknown
void
MenuManager_ProcessList(bool *optionSelected, bool *goBack)
{
	if (FrontEndMenuManager.m_bWaitingForNewKeyBind)
		return;

	if (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_SKIN_SELECT) {
		FrontEndMenuManager.m_nTotalListRow = FrontEndMenuManager.m_nSkinsTotal;
	}
	if (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_KEYBOARD_CONTROLS) {
		// GetNumOptionsCntrlConfigScreens would have been a better choice
		FrontEndMenuManager.m_nTotalListRow = FrontEndMenuManager.m_ControlMethod == CONTROL_CLASSIC ? 32 : 27;
		if (FrontEndMenuManager.m_nSelectedListRow > FrontEndMenuManager.m_nTotalListRow)
			FrontEndMenuManager.m_nSelectedListRow = FrontEndMenuManager.m_nTotalListRow - 1;
	}

	if (Input_GetEnterJustDown() || Pad_GetCrossJustDown(Pad_GetPad(0))) { // rouz edit (ChatGPT)
		FrontEndMenuManager.m_bShowMouse = 0;
		(*optionSelected) = true;
	}
	if (Input_GetBackspaceJustDown() && FrontEndMenuManager.m_nCurrScreen == MENUPAGE_KEYBOARD_CONTROLS && !FrontEndMenuManager.field_159) { // rouz edit (ChatGPT)
		if (FrontEndMenuManager.m_nCurrExLayer == HOVEROPTION_LIST) {
			FrontEndMenuManager.m_nHoverOption = HOVEROPTION_NOT_HOVERING;
			FrontEndMenuManager.m_bWaitingForNewKeyBind = true;
			FrontEndMenuManager.m_bStartWaitingForKeyBind = true;
			FrontEndMenuManager.m_bKeyChangeNotProcessed = true;
			FrontEndMenuManager.pControlEdit = &FrontEndMenuManager.m_KeyPressedCode;
		}
	} else {
		FrontEndMenuManager.field_159 = false;
	}

	static uint32 lastTimeClickedScrollButton = 0;

	if (Timer_GetTimeInMillisecondsPauseMode() - lastTimeClickedScrollButton >= 200) {
		FrontEndMenuManager.m_bPressedPgUpOnList = false;
		FrontEndMenuManager.m_bPressedPgDnOnList = false;
		FrontEndMenuManager.m_bPressedUpOnList = false;
		FrontEndMenuManager.m_bPressedDownOnList = false;
		FrontEndMenuManager.m_bPressedScrollButton = false;
		lastTimeClickedScrollButton = Timer_GetTimeInMillisecondsPauseMode();
	}

	if (Input_GetTabJustDown()) { // rouz edit (ChatGPT)
		DMAudio_PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);
		FrontEndMenuManager.m_bShowMouse = false;
		switch (FrontEndMenuManager.m_nCurrExLayer) {
		case HOVEROPTION_BACK:
		default:
			FrontEndMenuManager.m_nCurrExLayer = HOVEROPTION_LIST;
			break;
		case HOVEROPTION_LIST:
			FrontEndMenuManager.m_nCurrExLayer = HOVEROPTION_USESKIN;
			break;
		case HOVEROPTION_USESKIN:
			FrontEndMenuManager.m_nCurrExLayer = HOVEROPTION_BACK;
		}
		if (((FrontEndMenuManager.m_nCurrScreen == MENUPAGE_SKIN_SELECT) && (FrontEndMenuManager.m_nCurrExLayer == HOVEROPTION_USESKIN)) && strcmp(FrontEndMenuManager.m_aSkinName, FrontEndMenuManager.m_PrefsSkinFile) == 0) {
			FrontEndMenuManager.m_nCurrExLayer = HOVEROPTION_BACK;
		}
		if ((FrontEndMenuManager.m_nCurrScreen == MENUPAGE_KEYBOARD_CONTROLS) && (FrontEndMenuManager.m_nCurrExLayer == HOVEROPTION_USESKIN)) {
			FrontEndMenuManager.m_nCurrExLayer = HOVEROPTION_BACK;
		}
	}

	bool pressed = false;
	if (Input_GetUp() || Pad_GetAnaloguePadUp(Pad_GetPad(0)) || Pad_GetDPadUpJustDown(Pad_GetPad(0))) { // rouz edit (ChatGPT)
		FrontEndMenuManager.m_bShowMouse = false;
		pressed = true;
	} else if (Input_GetMouseWheelUpJustUp()) { // rouz edit (ChatGPT)
		FrontEndMenuManager.m_bShowMouse = true;
		pressed = true;
	}

	// Up
	if (pressed) {
		FrontEndMenuManager.m_nCurrExLayer = HOVEROPTION_LIST;
		if (!FrontEndMenuManager.m_bPressedUpOnList) {
			FrontEndMenuManager.m_bPressedUpOnList = true;
			lastTimeClickedScrollButton = Timer_GetTimeInMillisecondsPauseMode();
			DMAudio_PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);
			MenuManager_ScrollUpListByOne();
		}
	} else {
		FrontEndMenuManager.m_bPressedUpOnList = false;
	}

	pressed = false;
	if (Input_GetDown() || Pad_GetAnaloguePadDown(Pad_GetPad(0)) || Pad_GetDPadDownJustDown(Pad_GetPad(0))) { // rouz edit (ChatGPT)
		FrontEndMenuManager.m_bShowMouse = false;
		pressed = true;
	} else if (Input_GetMouseWheelDownJustDown()) { // rouz edit (ChatGPT)
		FrontEndMenuManager.m_bShowMouse = true;
		pressed = true;
	}

	// Down
	if (pressed) {
		FrontEndMenuManager.m_nCurrExLayer = HOVEROPTION_LIST;
		if (!FrontEndMenuManager.m_bPressedDownOnList) {
			FrontEndMenuManager.m_bPressedDownOnList = true;
			lastTimeClickedScrollButton = Timer_GetTimeInMillisecondsPauseMode();
			DMAudio_PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);
			MenuManager_ScrollDownListByOne();
		}
	} else {
		FrontEndMenuManager.m_bPressedDownOnList = false;
	}

	if (FrontEndMenuManager.m_nCurrScreen != MENUPAGE_KEYBOARD_CONTROLS) {
		if (!Input_GetPageUp()) { // rouz edit (ChatGPT)
			FrontEndMenuManager.m_bPressedPgUpOnList = false;
		} else {
			FrontEndMenuManager.m_nCurrExLayer = HOVEROPTION_LIST;
			if (!FrontEndMenuManager.m_bPressedPgUpOnList) {
				FrontEndMenuManager.m_bPressedPgUpOnList = true;
				lastTimeClickedScrollButton = Timer_GetTimeInMillisecondsPauseMode();
				FrontEndMenuManager.m_bShowMouse = false;
				DMAudio_PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);
				MenuManager_PageUpList(false);
			}
		}
		if (!Input_GetPageDown()) { // rouz edit (ChatGPT)
			FrontEndMenuManager.m_bPressedPgDnOnList = false;
		} else {
			FrontEndMenuManager.m_nCurrExLayer = HOVEROPTION_LIST;
			if (!FrontEndMenuManager.m_bPressedPgDnOnList) {
				FrontEndMenuManager.m_bPressedPgDnOnList = true;
				lastTimeClickedScrollButton = Timer_GetTimeInMillisecondsPauseMode();
				FrontEndMenuManager.m_bShowMouse = false;
				DMAudio_PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);
				MenuManager_PageDownList(false);
			}
		}
		if (Input_GetHome()) { // rouz edit (ChatGPT)
			FrontEndMenuManager.m_nCurrExLayer = HOVEROPTION_LIST;
			FrontEndMenuManager.m_bShowMouse = false;
			DMAudio_PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);
			if (FrontEndMenuManager.m_nTotalListRow >= MAX_VISIBLE_OPTION_ON_SCREEN) {
				FrontEndMenuManager.m_nFirstVisibleRowOnList = 0;
			}
			FrontEndMenuManager.m_nSelectedListRow = 0;
			FrontEndMenuManager.m_nScrollbarTopMargin = (SCROLLBAR_MAX_HEIGHT / FrontEndMenuManager.m_nTotalListRow) * FrontEndMenuManager.m_nFirstVisibleRowOnList;
		}
		if (Input_GetEnd()) { // rouz edit (ChatGPT)
			FrontEndMenuManager.m_nCurrExLayer = HOVEROPTION_LIST;
			FrontEndMenuManager.m_bShowMouse = false;
			DMAudio_PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);
			if (FrontEndMenuManager.m_nTotalListRow >= MAX_VISIBLE_OPTION_ON_SCREEN) {
				FrontEndMenuManager.m_nFirstVisibleRowOnList = FrontEndMenuManager.m_nTotalListRow - MAX_VISIBLE_OPTION_ON_SCREEN;
			}
			FrontEndMenuManager.m_nSelectedListRow = FrontEndMenuManager.m_nTotalListRow - 1;
			FrontEndMenuManager.m_nScrollbarTopMargin = (SCROLLBAR_MAX_HEIGHT / FrontEndMenuManager.m_nTotalListRow) * FrontEndMenuManager.m_nFirstVisibleRowOnList;
		}
	}

	if (Input_GetEscapeJustDown() || Pad_GetBackJustDown(Pad_GetPad(0))) { // rouz edit (ChatGPT)
		FrontEndMenuManager.m_bShowMouse = false;
		(*goBack) = true;
	}

	if (Input_GetLeftMouseJustDown()) { // rouz edit (ChatGPT)
		switch (FrontEndMenuManager.m_nHoverOption) {
		case HOVEROPTION_BACK:
			(*goBack) = true;
			break;
		case HOVEROPTION_PAGEUP:
			MenuManager_PageUpList(true);
			break;
		case HOVEROPTION_PAGEDOWN:
			MenuManager_PageDownList(true);
			break;
		case HOVEROPTION_USESKIN:
			if (FrontEndMenuManager.m_nSkinsTotal > 0) {
				FrontEndMenuManager.m_pSelectedSkin = FrontEndMenuManager.m_pSkinListHead.nextSkin;
				strcpy(FrontEndMenuManager.m_PrefsSkinFile, FrontEndMenuManager.m_aSkinName);
				PlayerInfo_SetPlayerSkin(&World_Players[0], FrontEndMenuManager.m_PrefsSkinFile);
				MenuManager_SaveSettings();
			}
		}
	}

	if (Input_GetLeftMouseJustDown()) { // rouz edit (ChatGPT)
		switch (FrontEndMenuManager.m_nHoverOption) {
		case HOVEROPTION_OVER_SCROLL_UP:
			FrontEndMenuManager.m_nHoverOption = HOVEROPTION_CLICKED_SCROLL_UP;
			break;
		case HOVEROPTION_OVER_SCROLL_DOWN:
			FrontEndMenuManager.m_nHoverOption = HOVEROPTION_CLICKED_SCROLL_DOWN;
			break;
		case HOVEROPTION_LIST:
			FrontEndMenuManager.m_nHoverOption = HOVEROPTION_SKIN;
		}
	} else if ((Input_GetLeftMouseJustUp()) // rouz edit (ChatGPT)
		&& ((FrontEndMenuManager.m_nHoverOption == HOVEROPTION_CLICKED_SCROLL_UP || (FrontEndMenuManager.m_nHoverOption == HOVEROPTION_CLICKED_SCROLL_DOWN)))) {
		FrontEndMenuManager.m_nHoverOption = HOVEROPTION_NOT_HOVERING;
	}

	if (!Input_GetLeftMouse()) { // rouz edit (ChatGPT)
		holdingScrollBar = false;
	} else {
		if ((FrontEndMenuManager.m_nHoverOption == HOVEROPTION_HOLDING_SCROLLBAR) || holdingScrollBar) {
			holdingScrollBar = true;
			// TODO: This part is a bit hard to reverse. Not much code tho
			assert(0 && "Holding scrollbar isn't done yet");
		} else {
			switch (FrontEndMenuManager.m_nHoverOption) {
			case HOVEROPTION_OVER_SCROLL_UP:
			case HOVEROPTION_CLICKED_SCROLL_UP:
				if (!FrontEndMenuManager.m_bPressedScrollButton) {
					FrontEndMenuManager.m_bPressedScrollButton = true;
					lastTimeClickedScrollButton = Timer_GetTimeInMillisecondsPauseMode();
					MenuManager_ScrollUpListByOne();
				}
				break;
			case HOVEROPTION_OVER_SCROLL_DOWN:
			case HOVEROPTION_CLICKED_SCROLL_DOWN:
				if (!FrontEndMenuManager.m_bPressedScrollButton) {
					FrontEndMenuManager.m_bPressedScrollButton = true;
					lastTimeClickedScrollButton = Timer_GetTimeInMillisecondsPauseMode();
					MenuManager_ScrollDownListByOne();
				}
				break;
			default:
				FrontEndMenuManager.m_bPressedScrollButton = false;
			}
		}
	}
}

void
MenuManager_UserInput(void)
{
	bool goBack = false;
	bool optionSelected = false;
	bool goUp = false;
	bool goDown = false;
	int8 changeValueBy;

	if (!FrontEndMenuManager.m_AllowNavigation && FrontEndMenuManager.m_firstStartCounter == 255)
		FrontEndMenuManager.m_AllowNavigation = true;
	if (!FrontEndMenuManager.m_bShowMouse && FrontEndMenuManager.m_nCurrScreen != MENUPAGE_MAP && (FrontEndMenuManager.m_nMouseOldPosX != FrontEndMenuManager.m_nMousePosX || FrontEndMenuManager.m_nMouseOldPosY != FrontEndMenuManager.m_nMousePosY)) {
		FrontEndMenuManager.m_bShowMouse = true;
	}

	static int oldOption = -99;
	oldOption = FrontEndMenuManager.m_nCurrOption;
#ifdef SCROLLABLE_PAGES
	int firstOption = SCREEN_HAS_AUTO_SCROLLBAR ? FrontEndMenuManager.m_nFirstVisibleRowOnList : 0;
	int scrollOffset = aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[firstOption].m_Y - aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[0].m_Y;
	for (int rowToCheck = firstOption; rowToCheck < firstOption + MAX_VISIBLE_OPTION && rowToCheck < NUM_MENUROWS; ++rowToCheck) {
#else
	for (int rowToCheck = 0; rowToCheck < NUM_MENUROWS; ++rowToCheck) {
#endif
		if (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[rowToCheck].m_Action == MENUACTION_NOTHING || 
			aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[rowToCheck].m_Action == MENUACTION_LABEL)
			continue;

		// unused: CFont::GetStringWidth(Text_Get(&TheText,aScreens[m_nCurrScreen].m_aEntries[rowToCheck].m_EntryName), true);
		// So they also wanted the compare X, but they abandoned the idea later on

		if (FrontEndMenuManager.m_nMousePosY > MENU_Y(aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[rowToCheck].m_Y MINUS_SCROLL_OFFSET) &&
			FrontEndMenuManager.m_nMousePosY < MENU_Y(aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[rowToCheck].m_Y MINUS_SCROLL_OFFSET PLUS_LINE_HEIGHT_ON_SCREEN)) {
			static int oldScreen;
			static bool oldScreen_inited = false;
			// Set it on the first call
			if (!oldScreen_inited) { oldScreen = FrontEndMenuManager.m_nCurrScreen; oldScreen_inited = true; }

			FrontEndMenuManager.m_nOptionMouseHovering = rowToCheck;
			if (FrontEndMenuManager.m_nMouseOldPosX != FrontEndMenuManager.m_nMousePosX || FrontEndMenuManager.m_nMouseOldPosY != FrontEndMenuManager.m_nMousePosY) {
				FrontEndMenuManager.m_nCurrOption = rowToCheck;
				FrontEndMenuManager.m_bShowMouse = true;
			}

			int action = aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[rowToCheck].m_Action;
			if (action != MENUACTION_BRIGHTNESS && action != MENUACTION_DRAWDIST && action != MENUACTION_MUSICVOLUME
				&& action != MENUACTION_SFXVOLUME && action != MENUACTION_MOUSESENS && action != MENUACTION_MP3VOLUMEBOOST
#ifdef CUSTOM_FRONTEND_OPTIONS
				&& action != MENUACTION_CFO_SLIDER
#endif
				)
				FrontEndMenuManager.m_nHoverOption = HOVEROPTION_RANDOM_ITEM;

			break;
		}
		if (FrontEndMenuManager.m_bShowMouse && FrontEndMenuManager.m_nMenuFadeAlpha == 255) {
			FrontEndMenuManager.m_nOptionMouseHovering = oldOption;
			FrontEndMenuManager.m_nCurrOption = oldOption;
		}
	}

	if (FrontEndMenuManager.m_bShowMouse) {
		if (oldOption != FrontEndMenuManager.m_nCurrOption) {
			if (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action == MENUACTION_LABEL) {
				++FrontEndMenuManager.m_nCurrOption;
				++FrontEndMenuManager.m_nOptionMouseHovering;
			}
			FrontEndMenuManager.m_nOptionHighlightTransitionBlend = 0;
			DMAudio_PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);
		}
	}

	FrontEndMenuManager.m_nMouseOldPosX = FrontEndMenuManager.m_nMousePosX;
	FrontEndMenuManager.m_nMouseOldPosY = FrontEndMenuManager.m_nMousePosY;
	FrontEndMenuManager.m_nMousePosX = FrontEndMenuManager.m_nMouseTempPosX;
	FrontEndMenuManager.m_nMousePosY = FrontEndMenuManager.m_nMouseTempPosY;

	if (FrontEndMenuManager.m_nMousePosX < 0) FrontEndMenuManager.m_nMousePosX = 0;
	if (FrontEndMenuManager.m_nMousePosX > SCREEN_WIDTH) FrontEndMenuManager.m_nMousePosX = SCREEN_WIDTH;
	if (FrontEndMenuManager.m_nMousePosY < 0) FrontEndMenuManager.m_nMousePosY = 0;
	if (FrontEndMenuManager.m_nMousePosY > SCREEN_HEIGHT) FrontEndMenuManager.m_nMousePosY = SCREEN_HEIGHT;

	changeValueBy = 0;
	if (hasNativeList(FrontEndMenuManager.m_nCurrScreen)) {
		MenuManager_ProcessList(&optionSelected, &goBack);
	} else {
		MenuManager_AdditionalOptionInput(&goBack);

		if (FrontEndMenuManager.m_AllowNavigation &&
			(Input_GetDownJustDown() || Pad_GetAnaloguePadDown(Pad_GetPad(0)) || Pad_GetDPadDownJustDown(Pad_GetPad(0)))) { // rouz edit (ChatGPT)
			FrontEndMenuManager.m_bShowMouse = false;
			goDown = true;
			FrontEndMenuManager.m_nOptionHighlightTransitionBlend = 0;

		} else if (FrontEndMenuManager.m_AllowNavigation &&
			(Input_GetUpJustDown() || Pad_GetAnaloguePadUp(Pad_GetPad(0)) || Pad_GetDPadUpJustDown(Pad_GetPad(0)))) { // rouz edit (ChatGPT)
			FrontEndMenuManager.m_bShowMouse = false;
			goUp = true;
			FrontEndMenuManager.m_nOptionHighlightTransitionBlend = 0;
		}

		if ((FrontEndMenuManager.m_nCurrOption == 0) && (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_PAUSE_MENU)) {
			if (Input_GetEnterJustUp() || Pad_GetCrossJustUp(Pad_GetPad(0))) { // rouz edit (ChatGPT)
				FrontEndMenuManager.m_bShowMouse = false;
				optionSelected = true;
			}
		} else {
			if (Input_GetEnterJustDown() || Pad_GetCrossJustDown(Pad_GetPad(0))) { // rouz edit (ChatGPT)
				FrontEndMenuManager.m_bShowMouse = false;
				optionSelected = true;
			}
		}

		if (Input_GetLeftMouseJustUp() && FrontEndMenuManager.m_nCurrScreen != MENUPAGE_MAP) { // rouz edit (ChatGPT)
			if (FrontEndMenuManager.m_nHoverOption == HOVEROPTION_RANDOM_ITEM)
				optionSelected = true;
			else if (FrontEndMenuManager.m_nHoverOption == HOVEROPTION_NEXT_RADIO)
				MenuManager_ChangeRadioStation(1);
			else if (FrontEndMenuManager.m_nHoverOption == HOVEROPTION_PREV_RADIO)
				MenuManager_ChangeRadioStation(-1);
		}

		if (Input_GetLeftMouse()) { // rouz edit (ChatGPT)
			switch (FrontEndMenuManager.m_nHoverOption) {
			case HOVEROPTION_INCREASE_BRIGHTNESS:
			case HOVEROPTION_INCREASE_MP3BOOST:
			case HOVEROPTION_INCREASE_DRAWDIST:
			case HOVEROPTION_INCREASE_MUSICVOLUME:
			case HOVEROPTION_INCREASE_SFXVOLUME:
			case HOVEROPTION_INCREASE_MOUSESENS:
#ifdef CUSTOM_FRONTEND_OPTIONS
			case HOVEROPTION_INCREASE_CFO_SLIDER:
#endif
				MenuManager_CheckSliderMovement(1);
				break;
			case HOVEROPTION_DECREASE_BRIGHTNESS:
			case HOVEROPTION_DECREASE_MP3BOOST:
			case HOVEROPTION_DECREASE_DRAWDIST:
			case HOVEROPTION_DECREASE_MUSICVOLUME:
			case HOVEROPTION_DECREASE_SFXVOLUME:
			case HOVEROPTION_DECREASE_MOUSESENS:
#ifdef CUSTOM_FRONTEND_OPTIONS
			case HOVEROPTION_DECREASE_CFO_SLIDER:
#endif
				MenuManager_CheckSliderMovement(-1);
				break;
			}
		}

#ifdef SCROLLABLE_PAGES
		if (FrontEndMenuManager.m_nTotalListRow > MAX_VISIBLE_OPTION) {
			bool temp = false;
			
			FrontEndMenuManager.m_nSelectedListRow = FrontEndMenuManager.m_nCurrOption;
			
			// ignore detected back/select states, it's our screen's job
			MenuManager_ProcessList(&temp, &temp);
			
			// and ignore our screen's goUp/Down, now it's ProcessList's job
			goUp = false;
			goDown = false;
			FrontEndMenuManager.m_nCurrOption = FrontEndMenuManager.m_nSelectedListRow;
	
			if (oldOption != FrontEndMenuManager.m_nCurrOption)
				FrontEndMenuManager.m_nOptionHighlightTransitionBlend = 0;
		}
		
		// Prevent sound on scroll. Mouse wheel is now belongs to us!
		if (!(FrontEndMenuManager.m_nTotalListRow > MAX_VISIBLE_OPTION && (Input_GetMouseWheelUpJustDown() || Input_GetMouseWheelDownJustDown()))) // rouz edit (ChatGPT)
#endif
		if (Input_GetLeftMouseJustUp() || Input_GetLeftJustUp() || Input_GetRightJustUp() // rouz edit (ChatGPT)
			|| Pad_GetDPadLeftJustUp(Pad_GetPad(0)) || Pad_GetDPadRightJustUp(Pad_GetPad(0))
			|| Pad_GetAnaloguePadLeftJustUp(Pad_GetPad(0)) || Pad_GetAnaloguePadRightJustUp(Pad_GetPad(0))
			|| Input_GetMouseWheelUpJustDown() || Input_GetMouseWheelDownJustDown()) { // rouz edit (ChatGPT)
			int option = aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action;
			if (option == MENUACTION_BRIGHTNESS
#ifdef CUSTOM_FRONTEND_OPTIONS
				|| option == MENUACTION_CFO_SLIDER
#endif
				)
				DMAudio_PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
			else if (option == MENUACTION_SFXVOLUME)
				DMAudio_PlayFrontEndSound(SOUND_FRONTEND_AUDIO_TEST, 0);
			else if (option == MENUACTION_DRAWDIST || option == MENUACTION_MOUSESENS)
				DMAudio_PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);

		}
		if (Pad_GetBackJustDown(Pad_GetPad(0)) || Input_GetEscapeJustDown()) { // rouz edit (ChatGPT)
			if (FrontEndMenuManager.m_nCurrScreen != MENUPAGE_START_MENU && FrontEndMenuManager.m_nCurrScreen != MENUPAGE_PAUSE_MENU && FrontEndMenuManager.m_nCurrScreen != MENUPAGE_CHOOSE_SAVE_SLOT
				&& FrontEndMenuManager.m_nCurrScreen != MENUPAGE_SAVE_CHEAT_WARNING && FrontEndMenuManager.m_nCurrScreen != MENUPAGE_SAVING_IN_PROGRESS
				&& FrontEndMenuManager.m_nCurrScreen != MENUPAGE_DELETING_IN_PROGRESS && FrontEndMenuManager.m_nCurrScreen != MENUPAGE_OUTRO
#ifdef START_FROM_LAST_SAVE
				&& FrontEndMenuManager.m_nCurrScreen != MENUPAGE_START_MENU_RESUME
#endif
#ifdef MISSION_REPLAY
				&& FrontEndMenuManager.m_nCurrScreen != MENUPAGE_MISSION_RETRY
#endif
				)
			{
				FrontEndMenuManager.m_bShowMouse = false;
				goBack = true;
			}
		}

		if (((goDown) || (goUp)) || (optionSelected)) {
			goBack = false;
		}

	}

	int curAction = aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action;
	if (Input_GetLeft() || Pad_GetPedWalkLeftRight(Pad_GetPad(0)) < 0 || Pad_GetDPadLeft(Pad_GetPad(0))) { // rouz edit (ChatGPT)
		static uint32 lastSliderDecrease = 0;
		if (Timer_GetTimeInMillisecondsPauseMode() - lastSliderDecrease > 150) {
			if (curAction == MENUACTION_BRIGHTNESS || curAction == MENUACTION_MUSICVOLUME ||
				curAction == MENUACTION_SFXVOLUME || curAction == MENUACTION_RADIO ||
				curAction == MENUACTION_DRAWDIST || curAction == MENUACTION_MOUSESENS ||
				curAction == MENUACTION_MP3VOLUMEBOOST
#ifdef CUSTOM_FRONTEND_OPTIONS
				|| curAction == MENUACTION_CFO_SLIDER
#endif
				)
				changeValueBy = -1;

			lastSliderDecrease = Timer_GetTimeInMillisecondsPauseMode();
		}
	} else if (Input_GetRight() || Pad_GetPedWalkLeftRight(Pad_GetPad(0)) > 0 || Pad_GetDPadRight(Pad_GetPad(0))) { // rouz edit (ChatGPT)
		static uint32 lastSliderIncrease = 0;
		if (Timer_GetTimeInMillisecondsPauseMode() - lastSliderIncrease > 150) {
			if (curAction == MENUACTION_BRIGHTNESS || curAction == MENUACTION_MUSICVOLUME ||
				curAction == MENUACTION_SFXVOLUME || curAction == MENUACTION_RADIO ||
				curAction == MENUACTION_DRAWDIST || curAction == MENUACTION_MOUSESENS ||
				curAction == MENUACTION_MP3VOLUMEBOOST
#ifdef CUSTOM_FRONTEND_OPTIONS
				|| curAction == MENUACTION_CFO_SLIDER
#endif
				)
				changeValueBy = 1;
			lastSliderIncrease = Timer_GetTimeInMillisecondsPauseMode();
		}
	}

#ifdef SCROLLABLE_PAGES
	if (!SCREEN_HAS_AUTO_SCROLLBAR)
#endif
	{
		if (Input_GetMouseWheelUpJustDown()) { // rouz edit (ChatGPT)
			changeValueBy = 1;
		} else if (Input_GetMouseWheelDownJustDown()) { // rouz edit (ChatGPT)
			changeValueBy = -1;
		}
	}
	
	if (FrontEndMenuManager.m_AllowNavigation) {
		if (Input_GetRightJustDown() || Pad_GetAnaloguePadRight(Pad_GetPad(0)) || Pad_GetDPadRightJustDown(Pad_GetPad(0))) { // rouz edit (ChatGPT)
			FrontEndMenuManager.m_bShowMouse = false;
			changeValueBy = 1;
		}
	}

	if (FrontEndMenuManager.m_AllowNavigation) {
		if (Input_GetLeftJustDown() || Pad_GetAnaloguePadLeft(Pad_GetPad(0)) || Pad_GetDPadLeftJustDown(Pad_GetPad(0))) { // rouz edit (ChatGPT)
			FrontEndMenuManager.m_bShowMouse = false;
			changeValueBy = -1;
		}
	}
	if (changeValueBy != 0) {
		if ((FrontEndMenuManager.m_nCurrScreen == MENUPAGE_SOUND_SETTINGS || FrontEndMenuManager.m_nCurrScreen == MENUPAGE_DISPLAY_SETTINGS || FrontEndMenuManager.m_nCurrScreen == MENUPAGE_CONTROLLER_PC || FrontEndMenuManager.m_nCurrScreen == MENUPAGE_MOUSE_CONTROLS)
			&& aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action != MENUACTION_NOTHING
			&& aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action != MENUACTION_LABEL
			&& aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action != MENUACTION_YES
			&& aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action != MENUACTION_NO
			&& aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action != MENUACTION_CHANGEMENU
			&& aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action != MENUACTION_KEYBOARDCTRLS
			&& aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action != MENUACTION_GOBACK
			&& aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action != MENUACTION_RESTOREDEF
			&& aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action != MENUACTION_DRAWDIST
			&& aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action != MENUACTION_MOUSESENS
			&& aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action != MENUACTION_MP3VOLUMEBOOST) {
			DMAudio_PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
		}
	}
	MenuManager_ProcessUserInput(goDown, goUp, optionSelected, goBack, changeValueBy);
#ifdef CUSTOM_FRONTEND_OPTIONS
	if (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[oldOption].m_Action < MENUACTION_NOTHING) {  // CFO check
		struct CMenuEntry *oldEntry = &aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[oldOption];
		if (FrontEndMenuManager.m_nCurrOption != oldOption) {
			if (oldEntry->m_Action == MENUACTION_CFO_DYNAMIC)
				if(oldEntry->m_CFODynamic->buttonPressFunc)
					oldEntry->m_CFODynamic->buttonPressFunc(FEOPTION_ACTION_FOCUSLOSS);

			if (oldEntry->m_Action == MENUACTION_CFO_SELECT && oldEntry->m_CFOSelect->onlyApplyOnEnter) {
				if (oldEntry->m_CFOSelect->displayedValue != oldEntry->m_CFOSelect->lastSavedValue)
					MenuManager_SetHelperText(3); // Restored original value

				oldEntry->m_CFOSelect->displayedValue = oldEntry->m_CFOSelect->lastSavedValue = *(int8*)oldEntry->m_CFO->value;
			}
		} else if (oldEntry->m_Action == MENUACTION_CFO_SELECT && oldEntry->m_CFOSelect->onlyApplyOnEnter) {
			if (oldEntry->m_CFOSelect->displayedValue != *(int8*)oldEntry->m_CFO->value)
				MenuManager_SetHelperText(1); // Enter to apply
			else if (FrontEndMenuManager.m_nHelperTextMsgId == 1)
				MenuManager_ResetHelperText(); // Applied
		}
	}
#endif
}

void
MenuManager_ProcessUserInput(uint8 goDown, uint8 goUp, uint8 optionSelected, uint8 goBack, int8 changeAmount)
{
	if (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_OUTRO)
		return;

	if (FrontEndMenuManager.m_bWaitingForNewKeyBind) {
		if (FrontEndMenuManager.m_bStartWaitingForKeyBind)
			FrontEndMenuManager.m_bStartWaitingForKeyBind = false;
		else {
			FrontEndMenuManager.pControlEdit = Pad_EditCodesForControls(FrontEndMenuManager.pControlEdit, 1);
			FrontEndMenuManager.JoyButtonJustClicked = false;
			FrontEndMenuManager.MouseButtonJustClicked = false;

			if (Input_GetLeftMouseJustDown()) // rouz edit (ChatGPT)
				FrontEndMenuManager.MouseButtonJustClicked = rsMOUSELEFTBUTTON;
			else if (Input_GetRightMouseJustUp()) // rouz edit (ChatGPT)
				FrontEndMenuManager.MouseButtonJustClicked = rsMOUSERIGHTBUTTON;
			else if (Input_GetMiddleMouseJustUp()) // rouz edit (ChatGPT)
				FrontEndMenuManager.MouseButtonJustClicked = rsMOUSMIDDLEBUTTON;
			else if (Input_GetMouseWheelUpJustUp()) // rouz edit (ChatGPT)
				FrontEndMenuManager.MouseButtonJustClicked = rsMOUSEWHEELUPBUTTON;
			else if (Input_GetMouseWheelDownJustUp()) // rouz edit (ChatGPT)
				FrontEndMenuManager.MouseButtonJustClicked = rsMOUSEWHEELDOWNBUTTON;
			else if (Input_GetMouseX1JustUp()) // rouz edit (ChatGPT)
				FrontEndMenuManager.MouseButtonJustClicked = rsMOUSEX1BUTTON;
			else if (Input_GetMouseX2JustUp()) // rouz edit (ChatGPT)
				FrontEndMenuManager.MouseButtonJustClicked = rsMOUSEX2BUTTON;

			FrontEndMenuManager.JoyButtonJustClicked = ControllerConfig_GetJoyButtonJustDown(&ControlsManager);

			int32 TypeOfControl = KEYBOARD;
			if (FrontEndMenuManager.JoyButtonJustClicked)
				TypeOfControl = JOYSTICK;
			if (FrontEndMenuManager.MouseButtonJustClicked)
				TypeOfControl = MOUSE;
			if (*FrontEndMenuManager.pControlEdit != rsNULL)
				TypeOfControl = KEYBOARD;

			if (!FrontEndMenuManager.m_bKeyIsOK) {
				FrontEndMenuManager.pControlEdit = nil;
				FrontEndMenuManager.m_bWaitingForNewKeyBind = false;
				FrontEndMenuManager.m_KeyPressedCode = -1;
				FrontEndMenuManager.m_bStartWaitingForKeyBind = false;
			} else if (!FrontEndMenuManager.m_bKeyChangeNotProcessed) {
				if (*FrontEndMenuManager.pControlEdit != rsNULL || FrontEndMenuManager.MouseButtonJustClicked || FrontEndMenuManager.JoyButtonJustClicked)
					MenuManager_CheckCodesForControls(TypeOfControl);

				FrontEndMenuManager.field_159 = true;
			} else {
				for (int i = 0; i < 4; i++)
					Input_ClearSettingsAssociatedWithAction(ControlsManager.m_aSettings, (e_ControllerAction)FrontEndMenuManager.m_CurrCntrlAction, (eControllerType)i); // rouz edit (ChatGPT)
				FrontEndMenuManager.m_bKeyIsOK = false;
				FrontEndMenuManager.m_bKeyChangeNotProcessed = false;
			}
		}
	}

	if (FrontEndMenuManager.pEditString || FrontEndMenuManager.pControlEdit)
		return;

#ifdef USE_DEBUG_SCRIPT_LOADER
	if (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_START_MENU || FrontEndMenuManager.m_nCurrScreen == MENUPAGE_NEW_GAME || FrontEndMenuManager.m_nCurrScreen == MENUPAGE_NEW_GAME_RELOAD) {
		if (Input_GetChar('R')) { // rouz edit (ChatGPT)
			TheScripts_ScriptToLoad = 1;
			MenuManager_DoSettingsBeforeStartingAGame();
			return;
		}
	}
#endif

	int oldOption = FrontEndMenuManager.m_nCurrOption;
	if (goDown) {
		if (FrontEndMenuManager.m_nCurrScreen != MENUPAGE_MAP)
			DMAudio_PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);

		FrontEndMenuManager.m_nCurrOption++;
		if (FrontEndMenuManager.m_nCurrOption == NUM_MENUROWS || (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action == MENUACTION_NOTHING)) {
			FrontEndMenuManager.m_nCurrOption = 0;
		}
		if (oldOption != FrontEndMenuManager.m_nCurrOption)
			FrontEndMenuManager.m_nOptionHighlightTransitionBlend = 0;
	}
	if (goUp) {
		if (FrontEndMenuManager.m_nCurrScreen != MENUPAGE_MAP)
			DMAudio_PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);

		if (FrontEndMenuManager.m_nCurrOption == (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[0].m_Action == MENUACTION_LABEL)) {
			while (FrontEndMenuManager.m_nCurrOption != NUM_MENUROWS - 1
				&& aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption + 1].m_Action != MENUACTION_NOTHING) {
				FrontEndMenuManager.m_nCurrOption++;
			}
		} else {
			FrontEndMenuManager.m_nCurrOption--;
		}
		if (oldOption != FrontEndMenuManager.m_nCurrOption)
			FrontEndMenuManager.m_nOptionHighlightTransitionBlend = 0;
	}

	if (optionSelected && FrontEndMenuManager.m_nMenuFadeAlpha == 255) {
		if (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_TargetMenu == MENUPAGE_NEW_GAME_RELOAD && FrontEndMenuManager.m_bGameNotLoaded) {
			MenuManager_DoSettingsBeforeStartingAGame();
		} else if (hasNativeList(FrontEndMenuManager.m_nCurrScreen)) {
			switch (FrontEndMenuManager.m_nCurrExLayer) {
			case HOVEROPTION_LIST:
				if (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_KEYBOARD_CONTROLS) {
					FrontEndMenuManager.m_bWaitingForNewKeyBind = true;
					FrontEndMenuManager.m_bStartWaitingForKeyBind = true;
					FrontEndMenuManager.pControlEdit = &FrontEndMenuManager.m_KeyPressedCode;
				}
				if (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_SKIN_SELECT) {
					strcpy(FrontEndMenuManager.m_PrefsSkinFile, FrontEndMenuManager.m_aSkinName);
					PlayerInfo_SetPlayerSkin(&World_Players[0], FrontEndMenuManager.m_PrefsSkinFile);
					FrontEndMenuManager.m_nCurrExLayer = HOVEROPTION_BACK;
					MenuManager_SaveSettings();
				}
				FrontEndMenuManager.m_nHoverOption = HOVEROPTION_NOT_HOVERING;
				break;
			case HOVEROPTION_USESKIN:
				FrontEndMenuManager.m_nHoverOption = HOVEROPTION_NOT_HOVERING;
				strcpy(FrontEndMenuManager.m_PrefsSkinFile, FrontEndMenuManager.m_aSkinName);
				PlayerInfo_SetPlayerSkin(&World_Players[0], FrontEndMenuManager.m_PrefsSkinFile);
				FrontEndMenuManager.m_nCurrExLayer = HOVEROPTION_BACK;
				MenuManager_SaveSettings();
				break;
			case HOVEROPTION_BACK:
			default:
				goBack = true;
				break;
			}
			if (FrontEndMenuManager.m_nSkinsTotal > 0) {
				FrontEndMenuManager.m_pSelectedSkin = FrontEndMenuManager.m_pSkinListHead.nextSkin;
				strcpy(FrontEndMenuManager.m_PrefsSkinFile, FrontEndMenuManager.m_aSkinName);
				PlayerInfo_SetPlayerSkin(&World_Players[0], FrontEndMenuManager.m_PrefsSkinFile);
				MenuManager_SaveSettings();
			}
		}

		int option = aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action;
#ifdef FIX_BUGS
		int currScreen = FrontEndMenuManager.m_nCurrScreen;
		int currOption = FrontEndMenuManager.m_nCurrOption;
#endif
		switch (option) {
			case MENUACTION_CHANGEMENU:
			case MENUACTION_YES:
			case MENUACTION_NO:
				MenuManager_SwitchToNewScreen(aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_TargetMenu);
				break;
			case MENUACTION_RADIO:
				MenuManager_ChangeRadioStation(1);
				break;
			case MENUACTION_LANG_ENG:
				FrontEndMenuManager.m_PrefsLanguage = LANGUAGE_AMERICAN;
				FrontEndMenuManager.m_bFrontEnd_ReloadObrTxtGxt = true;
				MenuManager_InitialiseChangedLanguageSettings();
				MenuManager_SaveSettings();
				break;
			case MENUACTION_LANG_FRE:
				FrontEndMenuManager.m_PrefsLanguage = LANGUAGE_FRENCH;
				FrontEndMenuManager.m_bFrontEnd_ReloadObrTxtGxt = true;
				MenuManager_InitialiseChangedLanguageSettings();
				MenuManager_SaveSettings();
				break;
			case MENUACTION_LANG_GER:
				FrontEndMenuManager.m_PrefsLanguage = LANGUAGE_GERMAN;
				FrontEndMenuManager.m_bFrontEnd_ReloadObrTxtGxt = true;
				MenuManager_InitialiseChangedLanguageSettings();
				MenuManager_SaveSettings();
				break;
			case MENUACTION_LANG_ITA:
				FrontEndMenuManager.m_PrefsLanguage = LANGUAGE_ITALIAN;
				FrontEndMenuManager.m_bFrontEnd_ReloadObrTxtGxt = true;
				MenuManager_InitialiseChangedLanguageSettings();
				MenuManager_SaveSettings();
				break;
			case MENUACTION_LANG_SPA:
				FrontEndMenuManager.m_PrefsLanguage = LANGUAGE_SPANISH;
				FrontEndMenuManager.m_bFrontEnd_ReloadObrTxtGxt = true;
				MenuManager_InitialiseChangedLanguageSettings();
				MenuManager_SaveSettings();
				break;
			case MENUACTION_CHECKSAVE:
			{
				int saveSlot = aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_SaveSlot;

				if (saveSlot >= SAVESLOT_1 && saveSlot <= SAVESLOT_8) {
					FrontEndMenuManager.m_nCurrSaveSlot = saveSlot - SAVESLOT_1;
					if (Slots[FrontEndMenuManager.m_nCurrSaveSlot] != SLOT_EMPTY && Slots[FrontEndMenuManager.m_nCurrSaveSlot] != SLOT_CORRUPTED) {
						if (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_CHOOSE_LOAD_SLOT) {
							MenuManager_SwitchToNewScreen(MENUPAGE_LOAD_SLOT_CONFIRM);
						} else if (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_CHOOSE_DELETE_SLOT) {
							MenuManager_SwitchToNewScreen(MENUPAGE_DELETE_SLOT_CONFIRM);
						}
					}
				}
				break;
			}
#ifdef START_FROM_LAST_SAVE
			case MENUACTION_RESUME_LAST_SAVE:
			{
				int saveSlot = 0;
				for (int i = 1; i < SLOT_COUNT; i++) {
					if (Slots[i] == SLOT_OK && Date_IsBefore(&SlotDate[saveSlot], &SlotDate[i])) {
						saveSlot = i;
					}
				}
				FrontEndMenuManager.m_nCurrSaveSlot = saveSlot;
				MenuManager_SwitchToNewScreen(MENUPAGE_LOADING_IN_PROGRESS);
				break;
			}
#endif
			case MENUACTION_NEWGAME:
				MenuManager_DoSettingsBeforeStartingAGame();
				break;
#ifdef LEGACY_MENU_OPTIONS
			case MENUACTION_RELOADIDE:
				FileLoader_ReloadObjectTypes("GTA3.IDE");
				break;
#endif
			case MENUACTION_RESUME_FROM_SAVEZONE:
				MenuManager_RequestFrontEndShutDown();
				break;
			case MENUACTION_LOADRADIO:
				if (FrontEndMenuManager.m_nPrefsAudio3DProviderIndex != NO_AUDIO_PROVIDER) {
					MenuManager_SwitchToNewScreen(MENUPAGE_SOUND_SETTINGS);
				        DMAudio_PlayFrontEndTrack(FrontEndMenuManager.m_PrefsRadioStation, TRUE);
					OutputDebugString("STARTED PLAYING FRONTEND AUDIO TRACK");
				}
				break;
#ifdef MISSION_REPLAY
			case MENUACTION_REJECT_RETRY:
				doingMissionRetry = false;
				AllowMissionReplay = MISSION_RETRY_STAGE_NORMAL;
				MenuManager_RequestFrontEndShutDown();
				break;
			case MENUACTION_UNK114:
				doingMissionRetry = false;
				MenuManager_RequestFrontEndShutDown();
				RetryMission(MISSION_RETRY_TYPE_BEGIN_RESTARTING, 0); // rouz edit (Claude)
				return;
#endif
			case MENUACTION_SAVEGAME:
			{
				int saveSlot = aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_SaveSlot;

				if (saveSlot >= 2 && saveSlot <= 9) {
					FrontEndMenuManager.m_nCurrSaveSlot = FrontEndMenuManager.m_nCurrOption;
					MenuManager_SwitchToNewScreen(MENUPAGE_SAVE_OVERWRITE_CONFIRM);
				}
				break;
			}
			case MENUACTION_RADARMODE:
				if (++FrontEndMenuManager.m_PrefsRadarMode > 2)
					FrontEndMenuManager.m_PrefsRadarMode = 0;
				MenuManager_SaveSettings();
				break;
			case MENUACTION_GOBACK:
				goBack = true;
				break;
			case MENUACTION_KEYBOARDCTRLS:
				MenuManager_SwitchToNewScreen(MENUPAGE_KEYBOARD_CONTROLS);
				FrontEndMenuManager.m_nSelectedListRow = 0;
				FrontEndMenuManager.m_nCurrExLayer = HOVEROPTION_LIST;
				break;
			case MENUACTION_GETKEY:
				FrontEndMenuManager.m_CurrCntrlAction = MenuManager_GetStartOptionsCntrlConfigScreens() + FrontEndMenuManager.m_nCurrOption;
				FrontEndMenuManager.m_bKeyIsOK = true;
				FrontEndMenuManager.m_bWaitingForNewKeyBind = true;
				FrontEndMenuManager.m_bStartWaitingForKeyBind = true;
				FrontEndMenuManager.pControlEdit = &FrontEndMenuManager.m_KeyPressedCode;
				break;
			case MENUACTION_CANCELGAME:
				DMAudio_Service();
				MenuManager_SwitchToNewScreen(MENUPAGE_OUTRO);
				break;
			case MENUACTION_RESUME:
#ifdef LEGACY_MENU_OPTIONS
				if (FrontEndMenuManager.m_PrefsVsyncDisp != FrontEndMenuManager.m_PrefsVsync) {
					FrontEndMenuManager.m_PrefsVsync = FrontEndMenuManager.m_PrefsVsyncDisp;
				}
#endif
				MenuManager_RequestFrontEndShutDown();
				break;
			case MENUACTION_DONTCANCEL:
				MenuManager_SwitchToNewScreen(-2);
				break;
			case MENUACTION_SCREENRES:
				if (FrontEndMenuManager.m_nDisplayVideoMode != FrontEndMenuManager.m_nPrefsVideoMode) {
					FrontEndMenuManager.m_nPrefsVideoMode = FrontEndMenuManager.m_nDisplayVideoMode;
					_psSelectScreenVM(FrontEndMenuManager.m_nPrefsVideoMode);
					DMAudio_ChangeMusicMode(MUSICMODE_FRONTEND);
					DMAudio_Service();
					MenuManager_CentreMousePointer();
					FrontEndMenuManager.m_bShowMouse = true;
					FrontEndMenuManager.m_nCurrOption = 5; // TODO(Miami): Because selected option is resetted after res. change. We'll need to revisit that.
					FrontEndMenuManager.m_nOptionHighlightTransitionBlend = 0;
					MenuManager_SaveSettings();
				}
				break;
			case MENUACTION_AUDIOHW:
			{
				int selectedProvider = FrontEndMenuManager.m_nPrefsAudio3DProviderIndex;
				if (selectedProvider != NO_AUDIO_PROVIDER) {
					if (selectedProvider == -1)
						selectedProvider = FrontEndMenuManager.m_nPrefsAudio3DProviderIndex = DMAudio_AutoDetect3DProviders();

					FrontEndMenuManager.m_nPrefsAudio3DProviderIndex = DMAudio_SetCurrent3DProvider(FrontEndMenuManager.m_nPrefsAudio3DProviderIndex);
					if (selectedProvider != FrontEndMenuManager.m_nPrefsAudio3DProviderIndex) {
						MenuManager_SetHelperText(5);
					}
					MenuManager_SaveSettings();
				}
				break;
			}
			case MENUACTION_SPEAKERCONF:
				if (FrontEndMenuManager.m_nPrefsAudio3DProviderIndex != NO_AUDIO_PROVIDER) {
					if (--FrontEndMenuManager.m_PrefsSpeakers < 0)
						FrontEndMenuManager.m_PrefsSpeakers = 2;
					DMAudio_SetSpeakerConfig(FrontEndMenuManager.m_PrefsSpeakers);
					MenuManager_SaveSettings();
				}
				break;
			case MENUACTION_PLAYERSETUP:
				PlayerSkin_BeginFrontendSkinEdit(); // rouz edit (ChatGPT)
				MenuManager_SwitchToNewScreen(MENUPAGE_SKIN_SELECT);
				FrontEndMenuManager.m_bSkinsEnumerated = false;
				FrontEndMenuManager.m_nCurrExLayer = HOVEROPTION_LIST;
				break;
			case MENUACTION_RESTOREDEF:
				if (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_SOUND_SETTINGS) {
					FrontEndMenuManager.m_nPrefsAudio3DProviderIndex = DMAudio_AutoDetect3DProviders();
					DMAudio_SetCurrent3DProvider(FrontEndMenuManager.m_nPrefsAudio3DProviderIndex);
					FrontEndMenuManager.m_PrefsSfxVolume = 49;
					FrontEndMenuManager.m_PrefsMusicVolume = 49;
					FrontEndMenuManager.m_PrefsRadioStation = EMOTION;
					FrontEndMenuManager.m_PrefsMP3BoostVolume = 0;
					FrontEndMenuManager.m_PrefsStereoMono = 1;
					FrontEndMenuManager.m_PrefsSpeakers = 0;
					DMAudio_SetMP3BoostVolume(FrontEndMenuManager.m_PrefsMP3BoostVolume);
					DMAudio_SetMusicMasterVolume(FrontEndMenuManager.m_PrefsMusicVolume);
					DMAudio_SetEffectsMasterVolume(FrontEndMenuManager.m_PrefsSfxVolume);
					DMAudio_SetRadioInCar(FrontEndMenuManager.m_PrefsRadioStation);
				        DMAudio_PlayFrontEndTrack(FrontEndMenuManager.m_PrefsRadioStation, TRUE);
					MenuManager_SaveSettings();
				} else if (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_DISPLAY_SETTINGS) {
					FrontEndMenuManager.m_PrefsBrightness = 256;
					FrontEndMenuManager.m_PrefsLOD = 1.2f;
#ifdef LEGACY_MENU_OPTIONS
					FrontEndMenuManager.m_PrefsVsync = true;
#endif
					Renderer_ms_lodDistScale = FrontEndMenuManager.m_PrefsLOD;
					FrontEndMenuManager.m_PrefsShowSubtitles = false;
#ifdef ASPECT_RATIO_SCALE
					FrontEndMenuManager.m_PrefsUseWideScreen = AR_AUTO;
#else
					FrontEndMenuManager.m_PrefsUseWideScreen = false;
#endif
					FrontEndMenuManager.m_PrefsShowLegends = true;
					FrontEndMenuManager.m_PrefsVsyncDisp = true;
					FrontEndMenuManager.m_PrefsFrameLimiter = true;
					FrontEndMenuManager.m_PrefsRadarMode = 0;
					FrontEndMenuManager.m_PrefsShowHud = true;
					FrontEndMenuManager.m_nDisplayVideoMode = FrontEndMenuManager.m_nPrefsVideoMode;
					// Use the complete C motion-blur owner and its live shared state
					MBlur_BlurOn = false;
#ifdef CUSTOM_FRONTEND_OPTIONS
					extern void RestoreDefGraphics(int8);
					extern void RestoreDefDisplay(int8);

					RestoreDefGraphics(FEOPTION_ACTION_SELECT);
					RestoreDefDisplay(FEOPTION_ACTION_SELECT);
#endif
					MenuManager_SaveSettings();
				} else if (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_CONTROLLER_PC) {
					ControllerConfig_MakeControllerActionsBlank(&ControlsManager);
					ControllerConfig_InitDefaultControlConfiguration(&ControlsManager);
					ControllerConfig_InitDefaultControlConfigMouse(&ControlsManager, (CMouseControllerState[1]){MousePointerState_GetMouseSetUp(&MousePointerStateHelper)});
#if !defined RW_GL3
					if (AllValidWinJoys.m_aJoys[JOYSTICK1].m_bInitialised) {
						DIDEVCAPS devCaps;
						devCaps.dwSize = sizeof(DIDEVCAPS);
						IDirectInputDevice8_GetCapabilities(PSGLOBAL(joy1), &devCaps);
						ControllerConfig_InitDefaultControlConfigJoyPad(&ControlsManager, devCaps.dwButtons);
					}
#else
					if (PSGLOBAL(joy1id) != -1 && glfwJoystickPresent(PSGLOBAL(joy1id))) {
						int count;
						glfwGetJoystickButtons(PSGLOBAL(joy1id), &count);
						ControllerConfig_InitDefaultControlConfigJoyPad(&ControlsManager, count);
					}
#endif
					MousePointerStateHelper.bInvertVertically = true;
					TheCamera.m_bHeadBob = false;
#ifdef FIX_BUGS
					Camera_m_fMouseAccelVertical = 0.003f;
#endif
					Camera_m_fMouseAccelHorzntl = 0.0025f;
					Vehicle_m_bDisableMouseSteering = true;
					FrontEndMenuManager.m_ControlMethod = CONTROL_STANDARD;
#ifdef PC_PLAYER_CONTROLS
					Camera_m_bUseMouse3rdPerson = true;
#else
					Camera_m_bUseMouse3rdPerson = false;
#endif
					MenuManager_SaveSettings();
#ifdef LOAD_INI_SETTINGS
					SaveINIControllerSettings();
#endif
				}
				MenuManager_SetHelperText(2);
				break;
			case MENUACTION_CTRLMETHOD:
				if (FrontEndMenuManager.m_ControlMethod == CONTROL_CLASSIC) {
					Camera_m_bUseMouse3rdPerson = true;
					FrontEndMenuManager.m_ControlMethod = CONTROL_STANDARD;
				} else {
					Camera_m_bUseMouse3rdPerson = false;
					FrontEndMenuManager.m_ControlMethod = CONTROL_CLASSIC;
				}
				MenuManager_SaveSettings();
				break;
#ifdef CUSTOM_FRONTEND_OPTIONS
			case MENUACTION_CFO_SELECT:
			case MENUACTION_CFO_DYNAMIC:
				struct CMenuEntry *option = &aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption];
				if (option->m_Action == MENUACTION_CFO_SELECT) {
					if (option->m_CFOSelect->disableIfGameLoaded && !FrontEndMenuManager.m_bGameNotLoaded)
							break;

					if (!option->m_CFOSelect->onlyApplyOnEnter) {
						option->m_CFOSelect->displayedValue++;
						if (option->m_CFOSelect->displayedValue >= option->m_CFOSelect->numRightTexts || option->m_CFOSelect->displayedValue < 0)
							option->m_CFOSelect->displayedValue = 0;
					}
					int8 oldValue = *(int8*)option->m_CFO->value;

					*(int8*)option->m_CFO->value = option->m_CFOSelect->lastSavedValue = option->m_CFOSelect->displayedValue;

					// Now everything is saved in .ini, and LOAD_INI_SETTINGS is fundamental for CFO
					// if (option.m_CFOSelect->save)
						MenuManager_SaveSettings();

					if (option->m_CFOSelect->displayedValue != oldValue && option->m_CFOSelect->changeFunc)
						option->m_CFOSelect->changeFunc(oldValue, option->m_CFOSelect->displayedValue);

				} else if (option->m_Action == MENUACTION_CFO_DYNAMIC) {
					if (option->m_CFODynamic->buttonPressFunc)
						option->m_CFODynamic->buttonPressFunc(FEOPTION_ACTION_SELECT);
				}

				break;
#endif
		}
		MenuManager_ProcessOnOffMenuOptions();
		if (!goBack) {
#ifdef FIX_BUGS
			int saveSlot = aScreens[currScreen].m_aEntries[currOption].m_SaveSlot;
			if (saveSlot >= SAVESLOT_1 && saveSlot <= SAVESLOT_8 && Slots[currOption] != SLOT_OK)
#else
			int saveSlot = aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_SaveSlot;
			if (saveSlot >= SAVESLOT_1 && saveSlot <= SAVESLOT_8 && Slots[FrontEndMenuManager.m_nCurrOption] != SLOT_OK)
#endif
				DMAudio_PlayFrontEndSound(SOUND_FRONTEND_FAIL, 0);
			else
				DMAudio_PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
		}
	}

	if (goBack) {
		if (FrontEndMenuManager.m_NoEmptyBinding) {
			DMAudio_PlayFrontEndSound(SOUND_FRONTEND_BACK, 0);
			MenuManager_SwitchToNewScreen(-2);
			if (hasNativeList(FrontEndMenuManager.m_nCurrScreen)) {
				FrontEndMenuManager.m_nTotalListRow = 0;
			}
		} else {
			DMAudio_PlayFrontEndSound(SOUND_FRONTEND_FAIL, 0);
			FrontEndMenuManager.m_ShowEmptyBindingError = true;
		}
	}

	if (changeAmount != 0) {
		switch (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action) {
#ifdef GAMEPAD_MENU
			case MENUACTION_CTRLCONFIG:
				Pad_GetPad(0)->Mode += changeAmount;
				if (Pad_GetPad(0)->Mode > 3)
					Pad_GetPad(0)->Mode = 0;
				else if (Pad_GetPad(0)->Mode < 0)
					Pad_GetPad(0)->Mode = 3;
				MenuManager_SaveSettings();
				break;
#endif
			case MENUACTION_RADIO:
				MenuManager_ChangeRadioStation(changeAmount);
				break;
			case MENUACTION_RADARMODE:
				FrontEndMenuManager.m_PrefsRadarMode += changeAmount;
				if (FrontEndMenuManager.m_PrefsRadarMode < 0)
					FrontEndMenuManager.m_PrefsRadarMode = 2;
				if (FrontEndMenuManager.m_PrefsRadarMode > 2)
					FrontEndMenuManager.m_PrefsRadarMode = 0;
				break;
#ifdef ASPECT_RATIO_SCALE
			case MENUACTION_WIDESCREEN:
				if (changeAmount > 0) {
					FrontEndMenuManager.m_PrefsUseWideScreen++;
					if (FrontEndMenuManager.m_PrefsUseWideScreen > AR_MAX - 1)
						FrontEndMenuManager.m_PrefsUseWideScreen = 0;
				} else {
					FrontEndMenuManager.m_PrefsUseWideScreen--;
					if (FrontEndMenuManager.m_PrefsUseWideScreen < 0)
						FrontEndMenuManager.m_PrefsUseWideScreen = AR_MAX - 1;
				}
				MenuManager_SaveSettings();
				break;
#endif
			case MENUACTION_SCREENRES:
				if (FrontEndMenuManager.m_bGameNotLoaded) {
					RwChar** videoMods = _psGetVideoModeList();
					if (changeAmount > 0) {
						do {
							++FrontEndMenuManager.m_nDisplayVideoMode;

							if (FrontEndMenuManager.m_nDisplayVideoMode >= _psGetNumVideModes())
								FrontEndMenuManager.m_nDisplayVideoMode = 0;
						} while (!videoMods[FrontEndMenuManager.m_nDisplayVideoMode]);
					} else {
						do {
							--FrontEndMenuManager.m_nDisplayVideoMode;

							if (FrontEndMenuManager.m_nDisplayVideoMode < 0)
								FrontEndMenuManager.m_nDisplayVideoMode = _psGetNumVideModes() - 1;
						} while (!videoMods[FrontEndMenuManager.m_nDisplayVideoMode]);
					}
				}
				break;
			case MENUACTION_AUDIOHW:
				if (FrontEndMenuManager.m_nPrefsAudio3DProviderIndex != NO_AUDIO_PROVIDER) {
					FrontEndMenuManager.m_nPrefsAudio3DProviderIndex += changeAmount;

					bool checkIfForbidden = true;
					while (checkIfForbidden) {
						checkIfForbidden = false;

						if (FrontEndMenuManager.m_nPrefsAudio3DProviderIndex < -1)
							FrontEndMenuManager.m_nPrefsAudio3DProviderIndex = DMAudio_GetNum3DProvidersAvailable() - 1;
						else if (FrontEndMenuManager.m_nPrefsAudio3DProviderIndex > DMAudio_GetNum3DProvidersAvailable() - 1)
							FrontEndMenuManager.m_nPrefsAudio3DProviderIndex = -1;

						// what a retarded move...
						if (FrontEndMenuManager.m_nPrefsAudio3DProviderIndex != -1) {
							char* provider = DMAudio_Get3DProviderName(FrontEndMenuManager.m_nPrefsAudio3DProviderIndex);
							strupr(provider);
							if (!strcmp(provider, "MILES FAST 2D POSITIONAL AUDIO")) {
								FrontEndMenuManager.m_nPrefsAudio3DProviderIndex += changeAmount;
								checkIfForbidden = true;

							} else if (!strcmp(provider, "AUREAL A3D 2.0 (TM)")) {
								FrontEndMenuManager.m_nPrefsAudio3DProviderIndex += changeAmount;
								checkIfForbidden = true;

							} else if (!strcmp(provider, "AUREAL A3D INTERACTIVE (TM)")) {
								FrontEndMenuManager.m_nPrefsAudio3DProviderIndex += changeAmount;
								checkIfForbidden = true;
							}
						}
					}
				}
				break;
			case MENUACTION_SPEAKERCONF:
				if (FrontEndMenuManager.m_nPrefsAudio3DProviderIndex != NO_AUDIO_PROVIDER) {
					FrontEndMenuManager.m_PrefsSpeakers -= changeAmount;
					FrontEndMenuManager.m_PrefsSpeakers = Clamp(FrontEndMenuManager.m_PrefsSpeakers, 0, 2);
					DMAudio_SetSpeakerConfig(FrontEndMenuManager.m_PrefsSpeakers);
					MenuManager_SaveSettings();
				}
				break;
			case MENUACTION_CTRLMETHOD:
				FrontEndMenuManager.m_ControlMethod = !FrontEndMenuManager.m_ControlMethod;
				Camera_m_bUseMouse3rdPerson = !FrontEndMenuManager.m_ControlMethod;
				MenuManager_SaveSettings();
				break;
#ifdef CUSTOM_FRONTEND_OPTIONS
			case MENUACTION_CFO_SELECT:
			case MENUACTION_CFO_DYNAMIC:
				struct CMenuEntry *option = &aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption];
				if (option->m_Action == MENUACTION_CFO_SELECT) {
					if (option->m_CFOSelect->disableIfGameLoaded && !FrontEndMenuManager.m_bGameNotLoaded)
						break;
					
					if (changeAmount > 0) {
						option->m_CFOSelect->displayedValue++;
						if (option->m_CFOSelect->displayedValue >= option->m_CFOSelect->numRightTexts)
							option->m_CFOSelect->displayedValue = 0;
					} else {
						option->m_CFOSelect->displayedValue--;
						if (option->m_CFOSelect->displayedValue < 0)
							option->m_CFOSelect->displayedValue = option->m_CFOSelect->numRightTexts - 1;
					}
					if (!option->m_CFOSelect->onlyApplyOnEnter) {
						int8 oldValue = *(int8*)option->m_CFO->value;

						*(int8*)option->m_CFO->value = option->m_CFOSelect->lastSavedValue = option->m_CFOSelect->displayedValue;

						// Now everything is saved in .ini, and LOAD_INI_SETTINGS is fundamental for CFO
						// if (option.m_CFOSelect->save)
							MenuManager_SaveSettings();

						if (option->m_CFOSelect->displayedValue != oldValue && option->m_CFOSelect->changeFunc)
							option->m_CFOSelect->changeFunc(oldValue, option->m_CFOSelect->displayedValue);
					}
				} else if (option->m_Action == MENUACTION_CFO_DYNAMIC && option->m_CFODynamic->buttonPressFunc) {
					option->m_CFODynamic->buttonPressFunc(changeAmount > 0 ? FEOPTION_ACTION_RIGHT : FEOPTION_ACTION_LEFT);
				}
				break;
#endif
		}
		MenuManager_CheckSliderMovement(changeAmount);
		MenuManager_ProcessOnOffMenuOptions();
		if (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_KEYBOARD_CONTROLS) {
			if (changeAmount < 1) {
				FrontEndMenuManager.m_nSelectedContSetupColumn = CONTSETUP_PED_COLUMN;
			} else {
				FrontEndMenuManager.m_nSelectedContSetupColumn = CONTSETUP_VEHICLE_COLUMN;
			}
		}
	}
}

void
MenuManager_ProcessOnOffMenuOptions(void)
{
	switch (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[FrontEndMenuManager.m_nCurrOption].m_Action) {
#ifdef GAMEPAD_MENU
	case MENUACTION_CTRLVIBRATION:
		FrontEndMenuManager.m_PrefsUseVibration = !FrontEndMenuManager.m_PrefsUseVibration;
		if (FrontEndMenuManager.m_PrefsUseVibration) {
			Pad_StartShake(Pad_GetPad(0), 350, 150);
			TimeToStopPadShaking = Timer_GetTimeInMillisecondsPauseMode() + 500;
		}
		MenuManager_SaveSettings();
		break;
#endif
	case MENUACTION_INVERTPADY:
		Input_invertPadLook = !Input_invertPadLook; // rouz edit (ChatGPT)
		MenuManager_SaveSettings(); // FIX: Why don't SaveSettings? Because of it's an hidden option? :(
		break;
	case MENUACTION_CTRLDISPLAY:
		FrontEndMenuManager.m_DisplayControllerOnFoot = !FrontEndMenuManager.m_DisplayControllerOnFoot;
		break;
	case MENUACTION_FRAMESYNC:
		FrontEndMenuManager.m_PrefsVsyncDisp = !FrontEndMenuManager.m_PrefsVsyncDisp;
		MenuManager_SaveSettings(); // FIX: Again... This makes me very unhappy
		break;
	case MENUACTION_FRAMELIMIT:
		FrontEndMenuManager.m_PrefsFrameLimiter = !FrontEndMenuManager.m_PrefsFrameLimiter;
		MenuManager_SaveSettings();
		break;
	case MENUACTION_TRAILS:
		// Use the complete C motion-blur owner and its live shared state
		MBlur_BlurOn = !MBlur_BlurOn;
		MenuManager_SaveSettings();
		break;
	case MENUACTION_SUBTITLES:
		FrontEndMenuManager.m_PrefsShowSubtitles = !FrontEndMenuManager.m_PrefsShowSubtitles;
		MenuManager_SaveSettings();
		break;
#ifndef ASPECT_RATIO_SCALE
	case MENUACTION_WIDESCREEN:
		FrontEndMenuManager.m_PrefsUseWideScreen = !FrontEndMenuManager.m_PrefsUseWideScreen;
		MenuManager_SaveSettings();
		break;
#endif
	case MENUACTION_LEGENDS:
		FrontEndMenuManager.m_PrefsShowLegends = !FrontEndMenuManager.m_PrefsShowLegends;
		break;
	case MENUACTION_HUD:
		FrontEndMenuManager.m_PrefsShowHud = !FrontEndMenuManager.m_PrefsShowHud;
		MenuManager_SaveSettings();
		break;
#ifdef LEGACY_MENU_OPTIONS
	case MENUACTION_SETDBGFLAG:
		TheScripts_DbgFlag = !TheScripts_DbgFlag;
		break;
	case MENUACTION_SWITCHBIGWHITEDEBUGLIGHT:
		gbBigWhiteDebugLightSwitchedOn = !gbBigWhiteDebugLightSwitchedOn;
		break;
	case MENUACTION_COLLISIONPOLYS:
		gbShowCollisionPolys = !gbShowCollisionPolys;
		break;
#endif
	case MENUACTION_SHOWHEADBOB:
		TheCamera.m_bHeadBob = !TheCamera.m_bHeadBob;
		MenuManager_SaveSettings();
		break;
	case MENUACTION_INVVERT:
		MousePointerStateHelper.bInvertVertically = !MousePointerStateHelper.bInvertVertically;
		MenuManager_SaveSettings();
		break;
	case MENUACTION_DYNAMICACOUSTIC:
		FrontEndMenuManager.m_PrefsDMA = !FrontEndMenuManager.m_PrefsDMA;
		DMAudio_SetDynamicAcousticModelingStatus(FrontEndMenuManager.m_PrefsDMA);
		MenuManager_SaveSettings();
		break;
	case MENUACTION_MOUSESTEER:
		if (FrontEndMenuManager.m_ControlMethod == CONTROL_STANDARD) {
			Vehicle_m_bDisableMouseSteering = !Vehicle_m_bDisableMouseSteering;
			MenuManager_SaveSettings();
		}
		break;
	}
}

void
MenuManager_RequestFrontEndShutDown(void)
{
	FrontEndMenuManager.m_bShutDownFrontEndRequested = true;
}

void
MenuManager_RequestFrontEndStartUp(void)
{
	FrontEndMenuManager.m_bStartUpFrontEndRequested = true;
}

void
MenuManager_ResetHelperText(void)
{
	FrontEndMenuManager.m_nHelperTextMsgId = 0;
	FrontEndMenuManager.m_nHelperTextAlpha = 300;
}

void
MenuManager_SetHelperText(int text)
{
	FrontEndMenuManager.m_nHelperTextMsgId = text;
	FrontEndMenuManager.m_nHelperTextAlpha = 300;
}

float
MenuManager_StretchX(float x)
{
	if (SCREEN_WIDTH == DEFAULT_SCREEN_WIDTH)
		return x;
	else
		// We won't make this SCREEN_SCALE, because many cases relies on stretching and we want the code to be portable.
		// Instead we will use MENU_X_LEFT_ALIGNED or SCREEN_SCALE_X when needed.
		return SCREEN_STRETCH_X(x);
}

float
MenuManager_StretchY(float y)
{
	if (SCREEN_HEIGHT == DEFAULT_SCREEN_HEIGHT)
		return y;
	else
		return SCREEN_STRETCH_Y(y);
}

#ifdef XBOX_MESSAGE_SCREEN
void
MenuManager_CloseDialog(void)
{
	// We don't have this on PC GXT :shrug:
	static wchar* gameSaved;
	static bool gameSaved_inited = false;
	// Set it on the first call
	if (!gameSaved_inited) { gameSaved = AllocUnicode("Game saved successfully!"); gameSaved_inited = true; }

	if (MenuManager_m_bSaveWasSuccessful && MenuManager_DialogTextCmp("FESZ_WR")) {
		MenuManager_m_bSaveWasSuccessful = false; // i don't know where XBOX resets that
		MenuManager_m_pDialogText = gameSaved;
		MenuManager_SetDialogTimer(1000);
	    MenuManager_ProcessDialogTimer();
	} else {
		MenuManager_ToggleDialog(false);
	}

}

void
MenuManager_ProcessDialogTimer(void)
{
	if (!MenuManager_m_bDialogOpen || MenuManager_m_nDialogHideTimer == 0)
		return;

	// Also XBOX has unified time source for in-game/menu, but we don't have that
	if (FrontEndMenuManager.m_bMenuActive && (*Timer_GetTimeInMilliseconds()) > MenuManager_m_nDialogHideTimer || !FrontEndMenuManager.m_bMenuActive && Timer_GetTimeInMillisecondsPauseMode() > MenuManager_m_nDialogHideTimerPauseMode) {

		// This is originally activePage.funcs->closePage()
		MenuManager_CloseDialog();
	}
}

void
MenuManager_SetDialogTimer(uint32 timer)
{
	// XBOX iterates some page list(actives?) and then sets timer variable of specified page to specified value. We only have dialog right now.
	// Also XBOX has unified time source for in-game/menu, but we don't have that, thus 2 timer variables...

	MenuManager_m_nDialogHideTimer = (*Timer_GetTimeInMilliseconds()) + timer;
	MenuManager_m_nDialogHideTimerPauseMode = Timer_GetTimeInMillisecondsPauseMode() + timer;
}

void
MenuManager_SetDialogText(const char* key)
{
	// There are many things going around here, idk why
	MenuManager_m_pDialogText = Text_Get(&TheText,key);
}

bool
MenuManager_DialogTextCmp(const char* key)
{
	wchar *value = Text_Get(&TheText,key);
	wchar *i = MenuManager_m_pDialogText;
	for (; *i != '\0' && *value != '\0'; i++, value++) {
		if (*i != *value)
			return false;
	}
	return *i == '\0' && *value == '\0';
}

void
MenuManager_ToggleDialog(bool toggle)
{
	// This originally calls some mysterious function on enable and close CB on disable, along with decreasing some counter. Which is no use for dialog

	// XBOX doesn't do that
	if (toggle)
		MenuManager_m_nDialogHideTimer = 0;

	MenuManager_m_bDialogOpen = toggle;
}

void
DrawDialogBg(float offset, uint8 alpha)
{
	FE_Draw2DPolygon(SCALE_AND_CENTER_X(84.f + offset), MENU_Y(126.f + offset),
		SCALE_AND_CENTER_X(512.f + offset), MENU_Y(109.f + offset),
		SCALE_AND_CENTER_X(100.f + offset), MENU_Y(303.f + offset),
		SCALE_AND_CENTER_X(474.f + offset), MENU_Y(311.f + offset), RGBA_Make(107, 193, 236, alpha));
	FE_Draw2DPolygon(SCALE_AND_CENTER_X(523.f + offset), MENU_Y(108.f + offset),
		SCALE_AND_CENTER_X(542.f + offset), MENU_Y(107.f + offset),
		SCALE_AND_CENTER_X(485.f + offset), MENU_Y(310.f + offset),
		SCALE_AND_CENTER_X(516.f + offset), MENU_Y(311.f + offset), RGBA_Make(107, 193, 236, alpha));
}

void
MenuManager_DrawOverlays(void)
{
	// This is stripped to show only Dialog box, XBOX does much more in here.

	if (!MenuManager_m_bDialogOpen)
		return;

	DefinedState();

	FE_DrawSolidRect(Rect_Make(0, SCREEN_HEIGHT, SCREEN_WIDTH, 0), RGBA_Make(0, 0, 0, 160));

	// Ofc this is not hardcoded like that on Xbox, it should be a texture
	DrawDialogBg(20.f, 160); // shadow
	DrawDialogBg(0.f, 255);

	Font_SetBackgroundOff();
	Font_SetPropOn();
	Font_SetJustifyOn();
	Font_SetBackGroundOnlyTextOn();
	Font_SetFontStyle(FONT_LOCALE(FONT_STANDARD));
	Font_SetCentreSize(SCREEN_SCALE_X(380.0f));
	Font_SetCentreOn();
	Font_SetColor(RGBA_Make(LABEL_COLOR.r, LABEL_COLOR.g, LABEL_COLOR.b, 255));
	Font_SetDropShadowPosition(2);
	Font_SetDropColor(RGBA_Make(0, 0, 0, 255));
	// Both of those are 0.9 on Xbox, which is ofcouse wrong...
	Font_SetScale(SCREEN_SCALE_X(BIGTEXT_X_SCALE), SCREEN_SCALE_Y(BIGTEXT_Y_SCALE));
	
	int x = SCREEN_WIDTH / 2.f - SCREEN_SCALE_X(30.0f);
	int y = SCREEN_HEIGHT / 2.f - SCREEN_SCALE_Y(30.0f);
	int numOfLines = Font_GetNumberLines(x, y, MenuManager_m_pDialogText);
	Font_PrintString(x, y - SCREEN_SCALE_Y(numOfLines / 2.f), MenuManager_m_pDialogText);
	Font_DrawFonts();
}
#endif

void
MenuManager_ProcessFileActions(void)
{
	switch (FrontEndMenuManager.m_nCurrScreen) {
		case MENUPAGE_LOADING_IN_PROGRESS:
#ifdef MISSION_REPLAY
			if (MissionSkipLevel) {
				if (gGameState != GS_PLAYING_GAME)
					MenuManager_DoSettingsBeforeStartingAGame();
				MenuManager_RequestFrontEndShutDown();
				break;
			}
			if (doingMissionRetry) {
				RetryMission(MISSION_RETRY_TYPE_BEGIN_RESTARTING, 0); // rouz edit (Claude)
				FrontEndMenuManager.m_nCurrSaveSlot = SLOT_COUNT;
				doingMissionRetry = false;
			}
#endif
			if (CheckSlotDataValid(FrontEndMenuManager.m_nCurrSaveSlot)) {
#ifdef USE_DEBUG_SCRIPT_LOADER
				TheScripts_ScriptToLoad = 0;
#endif

#ifdef XBOX_MESSAGE_SCREEN
				MenuManager_SetDialogText("FELD_WR");
				MenuManager_ToggleDialog(true);
#else
				if (!FrontEndMenuManager.m_bGameNotLoaded)
					MenuManager_MessageScreen("FELD_WR", true);
#endif
				MenuManager_DoSettingsBeforeStartingAGame();
				FrontEndMenuManager.m_bWantToLoad = true;
			} else
				MenuManager_SwitchToNewScreen(MENUPAGE_NEW_GAME);

			break;
		case MENUPAGE_DELETING_IN_PROGRESS:
		{
			static bool waitedForScreen = false;

			if (waitedForScreen) {
				bool SlotPopulated = false;
				if (PcSave_DeleteSlot(&PcSaveHelper, FrontEndMenuManager.m_nCurrSaveSlot)) {
					PcSave_PopulateSlotInfo(&PcSaveHelper);
					SlotPopulated = true;
				}

				if (SlotPopulated) {
					MenuManager_SwitchToNewScreen(MENUPAGE_DELETE_SUCCESSFUL);
				} else {
					MenuManager_SwitchToNewScreen(MENUPAGE_SAVE_CUSTOM_WARNING);
					strncpy(aScreens[FrontEndMenuManager.m_nCurrScreen].m_ScreenName, "FES_DEL", 8);
					strncpy(aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[0].m_EntryName, "FES_DEE", 8);
				}
				waitedForScreen = false;
			} else if (FrontEndMenuManager.m_nMenuFadeAlpha >= 255)
				waitedForScreen = true;

			break;
		}
		case MENUPAGE_SAVING_IN_PROGRESS:
		{
#ifdef XBOX_MESSAGE_SCREEN
			if (MenuManager_m_bDialogOpen && MenuManager_DialogTextCmp("FESZ_WR")) {
				uint32 startTime = Timer_GetTimeInMillisecondsPauseMode();
				int8 SaveSlot = PcSave_SaveSlot(&PcSaveHelper, FrontEndMenuManager.m_nCurrSaveSlot);
				PcSave_PopulateSlotInfo(&PcSaveHelper);

				// Original code, but we don't want redundant saving text if it doesn't
#if 0
				Timer_Update(); // not on Xbox, who updates it?

				// it compensates the lag to show saving text always one second... how cute
				int dialogDur = Max(1, startTime - Timer_GetTimeInMillisecondsPauseMode() + 1000);
#else
				int dialogDur = 1;
#endif

				if (SaveSlot) {
					// error. PC code
					MenuManager_ToggleDialog(false);
					MenuManager_SwitchToNewScreen(MENUPAGE_SAVE_CUSTOM_WARNING);
					strncpy(aScreens[FrontEndMenuManager.m_nCurrScreen].m_ScreenName, "FET_SG", 8);
					strncpy(aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[0].m_EntryName, "FES_CMP", 8);

				} else {
					MenuManager_m_bSaveWasSuccessful = true;
					MenuManager_SetDialogTimer(dialogDur);
					MenuManager_ProcessDialogTimer();
					MenuManager_RequestFrontEndShutDown();
				}

			} else {
				MenuManager_SetDialogText("FESZ_WR");
				MenuManager_ToggleDialog(true);
			}
#else
			static bool waitedForScreen = false;

			if (waitedForScreen) {
				int8 SaveSlot = PcSave_SaveSlot(&PcSaveHelper, FrontEndMenuManager.m_nCurrSaveSlot);
				PcSave_PopulateSlotInfo(&PcSaveHelper);
				if (SaveSlot) {
					MenuManager_SwitchToNewScreen(MENUPAGE_SAVE_CUSTOM_WARNING);
					strncpy(aScreens[FrontEndMenuManager.m_nCurrScreen].m_ScreenName, "FET_SG", 8);
					strncpy(aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[0].m_EntryName, "FES_CMP", 8);
				} else
					MenuManager_SwitchToNewScreen(MENUPAGE_SAVE_SUCCESSFUL);

				waitedForScreen = false;
			} else if (FrontEndMenuManager.m_nMenuFadeAlpha >= 255)
				waitedForScreen = true;
#endif
			break;
		}
	}
}

void
MenuManager_SwitchMenuOnAndOff(void)
{
	if (!TheCamera.m_WideScreenOn) {

		// Reminder: You need REGISTER_START_BUTTON defined to make it work.
		if ((Pad_GetStartJustDown(Pad_GetPad(0)) || Input_GetEscapeJustDown()) // rouz edit (ChatGPT)
			&& (!FrontEndMenuManager.m_bMenuActive || FrontEndMenuManager.m_nCurrScreen == MENUPAGE_PAUSE_MENU || FrontEndMenuManager.m_nCurrScreen == MENUPAGE_CHOOSE_SAVE_SLOT || FrontEndMenuManager.m_nCurrScreen == MENUPAGE_SAVE_CHEAT_WARNING)
			|| FrontEndMenuManager.m_bShutDownFrontEndRequested || FrontEndMenuManager.m_bStartUpFrontEndRequested
#ifdef REGISTER_START_BUTTON
			|| Pad_GetStartJustDown(Pad_GetPad(0)) && !FrontEndMenuManager.m_bGameNotLoaded
#endif
			) {

			if (FrontEndMenuManager.m_nCurrScreen != MENUPAGE_LOADING_IN_PROGRESS
#ifdef XBOX_MESSAGE_SCREEN
				&& FrontEndMenuManager.m_nCurrScreen != MENUPAGE_SAVING_IN_PROGRESS
#endif
				) {
				DoRWStuffStartOfFrame(0, 0, 0, 0, 0, 0, 255);
				DoRWStuffEndOfFrame();
				DoRWStuffStartOfFrame(0, 0, 0, 0, 0, 0, 255);
				DoRWStuffEndOfFrame();
			}

			if (FrontEndMenuManager.m_bShutDownFrontEndRequested)
				FrontEndMenuManager.m_bMenuActive = false;
			else if (FrontEndMenuManager.m_bStartUpFrontEndRequested)
				FrontEndMenuManager.m_bMenuActive = true;
			else
				FrontEndMenuManager.m_bMenuActive = !FrontEndMenuManager.m_bMenuActive;

			if (FrontEndMenuManager.m_bMenuActive) {
				if (_InputMouseNeedsExclusive()) {
					_InputShutdownMouse();
					_InputInitialiseMouse(false);
				}
				MenuManager_Initialise();
				MenuManager_LoadAllTextures();
#ifdef FIX_BUGS
				Pad_StopPadsShaking();
#endif
			} else {
#ifdef EXTENDED_COLOURFILTER
				// we always expect CPostFX to be open
				// Use the complete C motion-blur owner and its live shared state
				MBlur_BlurOn = true;
#endif
				// Use the complete C motion-blur owner and its live shared state
				if (MBlur_BlurOn)
					// Use the complete C motion-blur owner and its live shared state
					MBlur_MotionBlurOpen(Scene.camera);
				else
					// Use the complete C motion-blur owner and its live shared state
					MBlur_MotionBlurClose();
				DoRWStuffStartOfFrame(0, 0, 0, 0, 0, 0, 255);
				DoRWStuffEndOfFrame();
				DoRWStuffStartOfFrame(0, 0, 0, 0, 0, 0, 255);
				DoRWStuffEndOfFrame();
				if (_InputMouseNeedsExclusive()) {
					_InputShutdownMouse();
					_InputInitialiseMouse(true);
				}

				FrontEndMenuManager.m_StatsScrollSpeed = 150.0f;
#ifdef FIX_BUGS
				MenuManager_ThingsToDoBeforeLeavingPage();
#endif
				MenuManager_SaveSettings();
#ifdef LOAD_INI_SETTINGS
				SaveINIControllerSettings();
#endif
				FrontEndMenuManager.pControlEdit = nil;
				FrontEndMenuManager.pEditString = nil;
				FrontEndMenuManager.DisplayComboButtonErrMsg = false;
				FrontEndMenuManager.m_bShutDownFrontEndRequested = false;
				FrontEndMenuManager.m_bStartUpFrontEndRequested = false;
				FrontEndMenuManager.m_bWaitingForNewKeyBind = false;

#ifdef REGISTER_START_BUTTON
				int16 start1 = Pad_GetPad(0)->PCTempJoyState.Start, start2 = Pad_GetPad(0)->PCTempKeyState.Start,
					start3 = Pad_GetPad(0)->OldState.Start, start4 = Pad_GetPad(0)->NewState.Start;
#endif
				Pad_Clear(Pad_GetPad(0), false);
				Pad_Clear(Pad_GetPad(1), false);
#ifdef REGISTER_START_BUTTON
				Pad_GetPad(0)->PCTempJoyState.Start = start1;
				Pad_GetPad(0)->PCTempKeyState.Start = start2;
				Pad_GetPad(0)->OldState.Start = start3;
				Pad_GetPad(0)->NewState.Start = start4;
#endif
				MenuManager_UnloadTextures();
				Timer_EndUserPause();
				Timer_Update();
				FrontEndMenuManager.m_OnlySaveMenu = false;
			}
		}
	}

	// Just entered the save/safe zone
	if (FrontEndMenuManager.m_bActivateSaveMenu) {
		DoRWStuffStartOfFrame(0, 0, 0, 0, 0, 0, 255);
		DoRWStuffEndOfFrame();
		DoRWStuffStartOfFrame(0, 0, 0, 0, 0, 0, 255);
		DoRWStuffEndOfFrame();
		FrontEndMenuManager.m_bActivateSaveMenu = false;
		FrontEndMenuManager.m_bMenuActive = true;
		FrontEndMenuManager.m_OnlySaveMenu = true;

		if (_InputMouseNeedsExclusive()) {
			_InputShutdownMouse();
			_InputInitialiseMouse(false);
		}

		MenuManager_Initialise();
		MenuManager_LoadAllTextures();

		if (Input_playerHasCheated) { // rouz edit (ChatGPT)
			FrontEndMenuManager.m_nCurrScreen = MENUPAGE_SAVE_CHEAT_WARNING;
			FrontEndMenuManager.m_nCurrOption = 0;
		} else {
			FrontEndMenuManager.m_nCurrScreen = MENUPAGE_CHOOSE_SAVE_SLOT;
			FrontEndMenuManager.m_nCurrOption = 8;
		}
	}

	FrontEndMenuManager.m_bStartUpFrontEndRequested = false;
	FrontEndMenuManager.m_bShutDownFrontEndRequested = false;

#ifdef GAMEPAD_MENU
	// Reset pad shaking.
	if (TimeToStopPadShaking && TimeToStopPadShaking < Timer_GetTimeInMillisecondsPauseMode()) {
		Pad_StopPadsShaking();
		TimeToStopPadShaking = 0;
	}
#endif
}

void
MenuManager_UnloadTextures(void)
{
	if (FrontEndMenuManager.m_nCurrScreen == MENUPAGE_SOUND_SETTINGS)
		DMAudio_StopFrontEndTrack();

	DMAudio_PlayFrontEndSound(SOUND_FRONTEND_MENU_STARTING, 0);
	DMAudio_ChangeMusicMode(MUSICMODE_GAME);
	if (FrontEndMenuManager.m_bSpritesLoaded) {
		printf("REMOVE frontend\n");
		// Use the complete C texture dictionary owner with the original live arguments
		int frontend = TxdStore_FindTxdSlot("frontend1");
		for (int i = 0; i < 3; ++i)
			Sprite2d_Delete(&(FrontEndMenuManager.m_aFrontEndSprites[i]));

		// Use the complete C texture dictionary owner with the original live arguments
		TxdStore_RemoveTxd(frontend);

		if (!FrontEndMenuManager.m_OnlySaveMenu) {
			// Use the complete C texture dictionary owner with the original live arguments
			int frontend2 = TxdStore_FindTxdSlot("frontend2");
			for (int i = 3; i < NUM_MENU_SPRITES; ++i)
				Sprite2d_Delete(&(FrontEndMenuManager.m_aFrontEndSprites[i]));

			// Use the complete C texture dictionary owner with the original live arguments
			TxdStore_RemoveTxd(frontend2);

#ifdef GAMEPAD_MENU
			// Unload controller txd
			// Use the complete C texture dictionary owner with the original live arguments
			int frontend_controller = TxdStore_FindTxdSlot("frontend_controller");
			if (frontend_controller != -1)
				// Use the complete C texture dictionary owner with the original live arguments
				TxdStore_RemoveTxd(frontend_controller);
#endif
		}

		FrontEndMenuManager.m_bSpritesLoaded = false;
	}
	FrontEndMenuManager.m_OnlySaveMenu = false;
	PlaceName_ProcessAfterFrontEndShutDown(&PlaceName_state);
}

void
MenuManager_WaitForUserCD(void)
{
	Sprite2d *splash;
	char *splashscreen = nil;

	splash = LoadSplash(splashscreen);

	if (RsGlobal.quit)
		return;

	HandleExit();
	Pad_UpdatePads();
	MenuManager_MessageScreen("NO_PCCD", true);

	if (Input_GetEscapeJustDown()) { // rouz edit (ChatGPT)
		FrontEndMenuManager.m_bQuitGameNoCD = true;
		RsEventHandler(rsQUITAPP, nil);
	}
}

void
MenuManager_DrawQuitGameScreen(void)
{
	static int32 exitSignalTimer = 0;

#ifdef FIX_BUGS
	int alpha = Clamp(FrontEndMenuManager.m_nMenuFadeAlpha, 0, 255);
#else
	int alpha = FrontEndMenuManager.m_nMenuFadeAlpha;
#endif

#ifndef MUCH_SHORTER_OUTRO_SCREEN
	static uint32 lastTickIncrease = 0;
	if (alpha == 255 && Timer_GetTimeInMillisecondsPauseMode() - lastTickIncrease > 10) {
		exitSignalTimer++;
		lastTickIncrease = Timer_GetTimeInMillisecondsPauseMode();
	}
#else
	static uint32 firstTick;
	static bool firstTick_inited = false;
	// Set it on the first call
	if (!firstTick_inited) { firstTick = Timer_GetTimeInMillisecondsPauseMode(); firstTick_inited = true; }
	if (alpha == 255 && Timer_GetTimeInMillisecondsPauseMode() - firstTick > 750) {
		exitSignalTimer = 150;
	}
#endif
	static Sprite2d *splash = nil;

	if (splash == nil)
		splash = LoadSplash("OUTRO");

	FE_SpriteDrawRect(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_VCLOGO]),Rect_Make(SCREEN_STRETCH_X(28.0f), MENU_Y(8.0f), SCREEN_STRETCH_X(27.0f) + MENU_X(130.f), MENU_Y(138.0f)), RGBA_Make(255, 255, 255, 255 - alpha));

	// Or we can see menu background from sides
#ifdef ASPECT_RATIO_SCALE
	FE_DrawSolidRect(Rect_Make(0, 0, MENU_X_LEFT_ALIGNED(0.f), SCREEN_HEIGHT), RGBA_Make(0, 0, 0, alpha));
	FE_DrawSolidRect(Rect_Make(MENU_X_RIGHT_ALIGNED(0.f), 0, SCREEN_WIDTH, SCREEN_HEIGHT), RGBA_Make(0, 0, 0, alpha));
#endif

	FE_SpriteDrawRect(splash,Rect_Make(MENU_X_LEFT_ALIGNED(0.f), 0, MENU_X_RIGHT_ALIGNED(0.f), SCREEN_HEIGHT), RGBA_Make(255, 255, 255, alpha));
	if (alpha == 255 && exitSignalTimer == 150)
		RsEventHandler(rsQUITAPP, nil);

	FrontEndMenuManager.m_bShowMouse = false;
	FrontEndMenuManager.m_AllowNavigation = false;
}

void
MenuManager_PrintMap(void)
{
	FrontEndMenuManager.m_bMenuMapActive = true;
	Radar_InitFrontEndMap();

	// Because m_fMapSize is half of the map length(hence * 2), and map consists of 3x3 tiles(hence / 3).
	float halfTile = FrontEndMenuManager.m_fMapSize * 2.f / 3.f / 2.f;

	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);

	if (SCREEN_WIDTH >= FrontEndMenuManager.m_fMapCenterX - FrontEndMenuManager.m_fMapSize || SCREEN_HEIGHT >= FrontEndMenuManager.m_fMapCenterY - FrontEndMenuManager.m_fMapSize) {
		FE_SpriteDrawRect(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_MAPTOP01]),Rect_Make(FrontEndMenuManager.m_fMapCenterX - FrontEndMenuManager.m_fMapSize, FrontEndMenuManager.m_fMapCenterY - FrontEndMenuManager.m_fMapSize,
			FrontEndMenuManager.m_fMapCenterX - halfTile, FrontEndMenuManager.m_fMapCenterY - halfTile), RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
	}

	if (SCREEN_WIDTH >= FrontEndMenuManager.m_fMapCenterX - halfTile || SCREEN_HEIGHT >= FrontEndMenuManager.m_fMapCenterY - FrontEndMenuManager.m_fMapSize) {
		FE_SpriteDrawRect(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_MAPTOP02]),Rect_Make(FrontEndMenuManager.m_fMapCenterX - halfTile, FrontEndMenuManager.m_fMapCenterY - FrontEndMenuManager.m_fMapSize,
			FrontEndMenuManager.m_fMapCenterX + halfTile, FrontEndMenuManager.m_fMapCenterY - halfTile), RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
	}

	if (SCREEN_WIDTH >= FrontEndMenuManager.m_fMapCenterX + halfTile || SCREEN_HEIGHT >= FrontEndMenuManager.m_fMapCenterY - FrontEndMenuManager.m_fMapSize) {
		FE_SpriteDrawRect(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_MAPTOP03]),Rect_Make(FrontEndMenuManager.m_fMapCenterX + halfTile, FrontEndMenuManager.m_fMapCenterY - FrontEndMenuManager.m_fMapSize,
			FrontEndMenuManager.m_fMapCenterX + FrontEndMenuManager.m_fMapSize, FrontEndMenuManager.m_fMapCenterY - halfTile), RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
	}

	if (SCREEN_WIDTH >= FrontEndMenuManager.m_fMapCenterX - FrontEndMenuManager.m_fMapSize || SCREEN_HEIGHT >= FrontEndMenuManager.m_fMapCenterY - halfTile) {
		FE_SpriteDrawRect(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_MAPMID01]),Rect_Make(FrontEndMenuManager.m_fMapCenterX - FrontEndMenuManager.m_fMapSize, FrontEndMenuManager.m_fMapCenterY - halfTile,
			FrontEndMenuManager.m_fMapCenterX - halfTile, FrontEndMenuManager.m_fMapCenterY + halfTile), RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
	}

	if (SCREEN_WIDTH >= FrontEndMenuManager.m_fMapCenterX - halfTile || SCREEN_HEIGHT >= FrontEndMenuManager.m_fMapCenterY - halfTile) {
		FE_SpriteDrawRect(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_MAPMID02]),Rect_Make(FrontEndMenuManager.m_fMapCenterX - halfTile, FrontEndMenuManager.m_fMapCenterY - halfTile,
			FrontEndMenuManager.m_fMapCenterX + halfTile, FrontEndMenuManager.m_fMapCenterY + halfTile), RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
	}

	if (SCREEN_WIDTH >= FrontEndMenuManager.m_fMapCenterX + halfTile || SCREEN_HEIGHT >= FrontEndMenuManager.m_fMapCenterY - halfTile) {
		FE_SpriteDrawRect(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_MAPMID03]),Rect_Make(FrontEndMenuManager.m_fMapCenterX + halfTile, FrontEndMenuManager.m_fMapCenterY - halfTile,
			FrontEndMenuManager.m_fMapCenterX + FrontEndMenuManager.m_fMapSize, FrontEndMenuManager.m_fMapCenterY + halfTile), RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
	}

	if (SCREEN_WIDTH >= FrontEndMenuManager.m_fMapCenterX - FrontEndMenuManager.m_fMapSize || SCREEN_HEIGHT >= FrontEndMenuManager.m_fMapCenterY + halfTile) {
		FE_SpriteDrawRect(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_MAPBOT01]),Rect_Make(FrontEndMenuManager.m_fMapCenterX - FrontEndMenuManager.m_fMapSize, FrontEndMenuManager.m_fMapCenterY + halfTile,
			FrontEndMenuManager.m_fMapCenterX - halfTile, FrontEndMenuManager.m_fMapCenterY + FrontEndMenuManager.m_fMapSize), RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
	}

	if (SCREEN_WIDTH >= FrontEndMenuManager.m_fMapCenterX - halfTile || SCREEN_HEIGHT >= FrontEndMenuManager.m_fMapCenterY + halfTile) {
		FE_SpriteDrawRect(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_MAPBOT02]),Rect_Make(FrontEndMenuManager.m_fMapCenterX - halfTile, FrontEndMenuManager.m_fMapCenterY + halfTile,
			FrontEndMenuManager.m_fMapCenterX + halfTile, FrontEndMenuManager.m_fMapCenterY + FrontEndMenuManager.m_fMapSize), RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
	}

	if (SCREEN_WIDTH >= FrontEndMenuManager.m_fMapCenterX + halfTile || SCREEN_HEIGHT >= FrontEndMenuManager.m_fMapCenterY + halfTile) {
		FE_SpriteDrawRect(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_MAPBOT03]),Rect_Make(FrontEndMenuManager.m_fMapCenterX + halfTile, FrontEndMenuManager.m_fMapCenterY + halfTile,
			FrontEndMenuManager.m_fMapCenterX + FrontEndMenuManager.m_fMapSize, FrontEndMenuManager.m_fMapCenterY + FrontEndMenuManager.m_fMapSize), RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
	}

	Radar_DrawBlips();
	if (FrontEndMenuManager.m_PrefsShowLegends) {
		Font_SetWrapx(MENU_X_RIGHT_ALIGNED(40.0f));
		Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(84.0f));
		Font_SetBackGroundOnlyTextOff();
		Font_SetColor(RGBA_Make(LABEL_COLOR.r, LABEL_COLOR.g, LABEL_COLOR.b, MenuManager_FadeIn(255)));
		Font_SetDropShadowPosition(2);
		Font_SetDropColor(RGBA_Make(0, 0, 0, MenuManager_FadeIn(255)));
		Font_SetCentreOn();
		Font_SetFontStyle(FONT_LOCALE(FONT_HEADING));
		Font_SetScale(SCREEN_SCALE_X(0.65f), SCREEN_SCALE_Y(0.95f));

		int secondColumnStart = (Radar_MapLegendCounter - 1) / 2;
		int boxBottom = MENU_Y(100.0f);

		// + 3, because we want 19*3 px padding
		for (int i = 0; i < secondColumnStart + 3; i++) {
			boxBottom += MENU_Y(19.f);
		}

		FE_DrawSolidRect(Rect_Make(MENU_X_LEFT_ALIGNED(95.0f), MENU_Y(100.0f), MENU_X_LEFT_ALIGNED(555.f), boxBottom),
			RGBA_Make(0, 0, 0, MenuManager_FadeIn(190)));

		Font_PrintString(MENU_X_LEFT_ALIGNED(320.0f), MENU_Y(102.0f), Text_Get(&TheText,"FE_MLG"));
		Font_SetRightJustifyOff();
		Font_SetFontStyle(FONT_LOCALE(FONT_STANDARD));
		if (FrontEndMenuManager.m_PrefsLanguage == LANGUAGE_AMERICAN)
			Font_SetScale(SCREEN_SCALE_X(0.55f), SCREEN_SCALE_Y(0.55f));
		else
			Font_SetScale(SCREEN_SCALE_X(0.45f), SCREEN_SCALE_Y(0.55f));

		Font_SetColor(RGBA_Make(225, 225, 225, MenuManager_FadeIn(255)));
		Font_SetDropShadowPosition(0);

		int y = MENU_Y(127.0f);
		int x = MENU_X_LEFT_ALIGNED(160.0f);

		for (int16 i = 0; i < Radar_MapLegendCounter; i++) {
			Radar_DrawLegend(x, y, Radar_MapLegendList[i]);

			if (i == secondColumnStart) {
				x = MENU_X_LEFT_ALIGNED(350.0f);
				y = MENU_Y(127.0f);
			} else {
				y += MENU_Y(19.0f);
			}
		}
	}

#ifdef MAP_ENHANCEMENTS
	if (FrontEndMenuManager.m_nMenuFadeAlpha != 255 && !FrontEndMenuManager.m_bShowMouse) {
		mapCrosshair.x = SCREEN_WIDTH / 2;
		mapCrosshair.y = SCREEN_HEIGHT / 2;
	} else if (FrontEndMenuManager.m_bShowMouse) {
		mapCrosshair.x = FrontEndMenuManager.m_nMousePosX;
		mapCrosshair.y = FrontEndMenuManager.m_nMousePosY;
	}

	FE_DrawSolidRect(Rect_Make(mapCrosshair.x - MENU_X(1.0f), 0.0f,
		mapCrosshair.x + MENU_X(1.0f), SCREEN_HEIGHT),
		RGBA_Make(0, 0, 0, 150));
	FE_DrawSolidRect(Rect_Make(0.0f, mapCrosshair.y + MENU_X(1.0f),
		SCREEN_WIDTH, mapCrosshair.y - MENU_X(1.0f)),
		RGBA_Make(0, 0, 0, 150));

#endif
	FrontEndMenuManager.m_bMenuMapActive = false;

	Font_SetWrapx(MENU_X_RIGHT_ALIGNED(MENU_X_MARGIN));
	Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(MENU_X_MARGIN));
	MenuManager_DisplayHelperText("FEH_MPH");
}

void
MenuManager_ChangeRadioStation(int8 increaseBy)
{
	if (FrontEndMenuManager.m_ScrollRadioBy != 0)
		return;

	FrontEndMenuManager.m_PrefsRadioStation += increaseBy;
	FrontEndMenuManager.m_ScrollRadioBy = increaseBy;
	if (FrontEndMenuManager.m_ScrollRadioBy == 1) {
		DMAudio_PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
		FrontEndMenuManager.m_LeftMostRadioX = MENU_X_LEFT_ALIGNED(MENURADIO_ICON_FIRST_X);
	} else {
		DMAudio_PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
		FrontEndMenuManager.m_LeftMostRadioX = MENU_X_LEFT_ALIGNED(MENURADIO_ICON_FIRST_X - (2 * MENURADIO_ICON_SIZE));
	}

	// Delegate to the C implementation
	FrontEndMenuManager.m_PrefsRadioStation = MenuLogic_WrapRadioStation(FrontEndMenuManager.m_PrefsRadioStation, DMAudio_IsMP3RadioChannelAvailable());
	DMAudio_StopFrontEndTrack();
	DMAudio_PlayFrontEndSound(SOUND_RADIO_CHANGE, 0);
}

#if 0
uint8
MenuManager_GetNumberOfMenuOptions(void)
{
	uint8 Rows = -1;
	for (int i = 0; i < NUM_MENUROWS; i++) {
		if (aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries[i].m_Action == MENUACTION_NOTHING)
			break;

		++Rows;
	}
	return Rows;
}
#endif

#ifdef GAMEPAD_MENU
const char* controllerTypesPaths[] = {
	"MODELS/FRONTEND_DS2.TXD",
	"MODELS/FRONTEND_DS3.TXD",
	"MODELS/FRONTEND_DS4.TXD",
	"MODELS/FRONTEND_X360.TXD",
	"MODELS/FRONTEND_XONE.TXD",
	"MODELS/FRONTEND_NSW.TXD",
};

void
MenuManager_PrintController(void)
{
	// Don't print anything if controller texture is missing
	if (!FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_CONTROLLER].m_pTexture) return;

	const float scale = 0.9f;
	const float CONTROLLER_SIZE_X = 235.2f;
	const float CONTROLLER_SIZE_Y = 175.2f;
	const float CONTROLLER_POS_X = (DEFAULT_SCREEN_WIDTH - CONTROLLER_SIZE_X) / 2.0f;
	const float CONTROLLER_POS_Y = 220.0f;

	float centerX = CONTROLLER_POS_X + CONTROLLER_SIZE_X / 2;
	float centerY = CONTROLLER_POS_Y + CONTROLLER_SIZE_Y / 2;

#define X(f) ((f)*scale + centerX)
#define Y(f) ((f)*scale + centerY)

	FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_CONTROLLER]),MENU_X_LEFT_ALIGNED(X(-CONTROLLER_SIZE_X / 2)), MENU_Y(Y(-CONTROLLER_SIZE_Y / 2)), MENU_X(CONTROLLER_SIZE_X * scale), MENU_Y(CONTROLLER_SIZE_Y * scale), RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
	if (FrontEndMenuManager.m_DisplayControllerOnFoot) {
		if ((int)Timer_GetTimeInMillisecondsPauseMode() & 0x400)
			FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_ARROWS1]),MENU_X_LEFT_ALIGNED(X(-CONTROLLER_SIZE_X / 2)), MENU_Y(Y(-CONTROLLER_SIZE_Y / 2)), MENU_X(CONTROLLER_SIZE_X * scale), MENU_Y(CONTROLLER_SIZE_Y * scale), RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
		else
			FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_ARROWS3]),MENU_X_LEFT_ALIGNED(X(-CONTROLLER_SIZE_X / 2)), MENU_Y(Y(-CONTROLLER_SIZE_Y / 2)), MENU_X(CONTROLLER_SIZE_X * scale), MENU_Y(CONTROLLER_SIZE_Y * scale), RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
	}
	else {
		if ((int)Timer_GetTimeInMillisecondsPauseMode() & 0x400)
			FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_ARROWS2]),MENU_X_LEFT_ALIGNED(X(-CONTROLLER_SIZE_X / 2)), MENU_Y(Y(-CONTROLLER_SIZE_Y / 2)), MENU_X(CONTROLLER_SIZE_X * scale), MENU_Y(CONTROLLER_SIZE_Y * scale), RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
		else
			FE_SpriteDrawXYWH(&(FrontEndMenuManager.m_aFrontEndSprites[MENUSPRITE_ARROWS4]),MENU_X_LEFT_ALIGNED(X(-CONTROLLER_SIZE_X / 2)), MENU_Y(Y(-CONTROLLER_SIZE_Y / 2)), MENU_X(CONTROLLER_SIZE_X * scale), MENU_Y(CONTROLLER_SIZE_Y * scale), RGBA_Make(255, 255, 255, MenuManager_FadeIn(255)));
	}

	Font_SetFontStyle(FONT_LOCALE(FONT_STANDARD));

	Font_SetScale(MENU_X(SMALLESTTEXT_X_SCALE * 2 * scale * 0.9f), MENU_Y(SMALLESTTEXT_Y_SCALE * scale * 0.9f)); // X

	Font_SetDropColor(RGBA_Make(0, 0, 0, MenuManager_FadeIn(255)));
	Font_SetDropShadowPosition(0);
	Font_SetColor(RGBA_Make(0, 0, 0, MenuManager_FadeIn(255)));
	Font_SetWrapx(SCREEN_WIDTH);

	float TEXT_L2_X = 85.0f + CONTROLLER_POS_X - centerX, TEXT_L2_Y = -14.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_L1_X = -4.0f + CONTROLLER_POS_X - centerX, TEXT_L1_Y = 27.0f + CONTROLLER_POS_Y - centerY, TEXT_L1_Y_VEH = 3.0f + TEXT_L1_Y;
	float TEXT_DPAD_X = -4.0f + CONTROLLER_POS_X - centerX, TEXT_DPAD_Y = 67.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_LSTICK_X = -4.0f + CONTROLLER_POS_X - centerX, TEXT_LSTICK_Y = 97.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_SELECT_X = 170.0f + CONTROLLER_POS_X - centerX, TEXT_SELECT_Y = 141.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_START_X = 130.0f + CONTROLLER_POS_X - centerX, TEXT_START_Y = 128.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_R2_X = 164.0f + CONTROLLER_POS_X - centerX, TEXT_R2_Y = -14.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_R1_X = 242.0f + CONTROLLER_POS_X - centerX, TEXT_R1_Y = 27.0f + CONTROLLER_POS_Y - centerY;

	float TEXT_SQUARE_X = 147.0f + CONTROLLER_POS_X - centerX, TEXT_SQUARE_Y = 30.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_TRIANGLE_X = 242.0f + CONTROLLER_POS_X - centerX, TEXT_TRIANGLE_Y = 55.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_CIRCLE_X = 242.0f + CONTROLLER_POS_X - centerX, TEXT_CIRCLE_Y = 67.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_CROSS_X = 242.0f + CONTROLLER_POS_X - centerX, TEXT_CROSS_Y = 80.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_RSTICK_X = 242.0f + CONTROLLER_POS_X - centerX, TEXT_RSTICK_Y = 97.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_R3_X = 242.0f + CONTROLLER_POS_X - centerX, TEXT_R3_Y = 110.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_L3_X = 94.0f + CONTROLLER_POS_X - centerX, TEXT_L3_Y = 162.0f + CONTROLLER_POS_Y - centerY;
	float TEXT_L2R2_X = 120.0f + CONTROLLER_POS_X - centerX, TEXT_L2R2_Y = -4.0f + CONTROLLER_POS_Y - centerY;

	switch (FrontEndMenuManager.m_PrefsControllerType)
	{
	case CONTROLLER_DUALSHOCK4:
		TEXT_L1_Y += 7.0f;
		TEXT_L1_Y_VEH = TEXT_L1_Y;
		TEXT_R1_Y += 7.0f;
		TEXT_TRIANGLE_Y -= 1.0f;
		TEXT_CIRCLE_Y -= 1.0f;
		TEXT_CROSS_Y -= 1.0f;
		TEXT_RSTICK_Y -= 4.0f;
		TEXT_R3_Y -= 4.0f;
		TEXT_DPAD_Y -= 2.0f;
		TEXT_LSTICK_Y -= 6.0f;
		TEXT_L3_X -= 2.0f;
		break;
	case CONTROLLER_XBOXONE:
		TEXT_L2_X -= 2.0f;
		TEXT_R2_X += 2.0f;
		TEXT_L1_Y += 15.0f;
		TEXT_L1_Y_VEH = TEXT_L1_Y;
		TEXT_R1_Y += 15.0f;
		TEXT_TRIANGLE_Y += 4.0f;
		TEXT_CIRCLE_Y += 4.0f;
		TEXT_CROSS_Y += 4.0f;
		TEXT_RSTICK_Y += 1.0f;
		TEXT_R3_Y += 1.0f;
		TEXT_DPAD_Y += 29.0f;
		TEXT_LSTICK_Y -= 20.0f;
		TEXT_L3_X -= 36.0f;
		TEXT_L2R2_Y += 5.0f;
		TEXT_SELECT_X += 4.0f;
		break;
	case CONTROLLER_XBOX360:
		TEXT_L2_X += 8.0f;
		TEXT_R2_X -= 8.0f;
		TEXT_L1_Y += 15.0f;
		TEXT_L1_Y_VEH = TEXT_L1_Y;
		TEXT_R1_Y += 15.0f;
		TEXT_TRIANGLE_Y += 4.0f;
		TEXT_CIRCLE_Y += 4.0f;
		TEXT_CROSS_Y += 4.0f;
		TEXT_RSTICK_Y += 4.0f;
		TEXT_R3_Y += 4.0f;
		TEXT_DPAD_Y += 30.0f;
		TEXT_LSTICK_Y -= 19.0f;
		TEXT_L3_X -= 36.0f;
		TEXT_L2R2_Y += 5.0f;
		TEXT_SELECT_X += 3.0f;
		break;
	case CONTROLLER_NINTENDO_SWITCH:
		TEXT_L1_Y += 5.0f;
		TEXT_L1_Y_VEH = TEXT_L1_Y;
		TEXT_R1_Y += 5.0f;
		TEXT_TRIANGLE_Y += 3.0f;
		TEXT_CIRCLE_Y += 3.0f;
		TEXT_CROSS_Y += 3.0f;
		TEXT_LSTICK_Y -= 23.0f;
		TEXT_DPAD_Y += 25.0;
		TEXT_RSTICK_Y += 1.0f;
		TEXT_R3_Y += 1.0f;
		break;
	};

	if (FrontEndMenuManager.m_DisplayControllerOnFoot) {
		switch (Pad_GetPad(0)->Mode) {
		case 0:
			Font_SetRightJustifyOn();
			switch (FrontEndMenuManager.m_PrefsLanguage)
			{
			case LANGUAGE_FRENCH:
			case LANGUAGE_SPANISH:
				TEXT_L2_X -= 45.0f;
				Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_L1_X)) - SCREEN_SCALE_X(85));
				break;
			default:
				Font_SetRightJustifyWrap(0);
				break;
			}
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L2_X)), MENU_Y(Y(TEXT_L2_Y)), Text_Get(&TheText,"FEC_CWL"));
			Font_SetRightJustifyWrap(0);
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L1_X)), MENU_Y(Y(TEXT_L1_Y)), Text_Get(&TheText,"FEC_LOF"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_DPAD_X)), MENU_Y(Y(TEXT_DPAD_Y)), Text_Get(&TheText,"FEC_MOV"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_LSTICK_X)), MENU_Y(Y(TEXT_LSTICK_Y)), Text_Get(&TheText,"FEC_MOV"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_LSTICK_X)), MENU_Y(Y(TEXT_R3_Y)), Text_Get(&TheText,"FEC_CR3"));
			Font_SetRightJustifyOn();
			switch (FrontEndMenuManager.m_PrefsLanguage)
			{
			case LANGUAGE_GERMAN:
				TEXT_SELECT_X += 20.0f;
				break;
			case LANGUAGE_SPANISH:
				TEXT_SELECT_X += 15.0f;
				break;
			default:
				break;
			}
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_SELECT_X)), MENU_Y(Y(TEXT_SELECT_Y)), Text_Get(&TheText,"FEC_CAM"));
			Font_SetJustifyOn();
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_START_X)), MENU_Y(Y(TEXT_START_Y)), Text_Get(&TheText,"FEC_PAU"));
			switch (FrontEndMenuManager.m_PrefsLanguage)
			{
			case LANGUAGE_FRENCH:
			case LANGUAGE_SPANISH:
				TEXT_R2_X += 30.0f;
				Font_SetJustifyOff();
				Font_SetWrapx(MENU_X_LEFT_ALIGNED(X(TEXT_R2_X)) + SCREEN_SCALE_X(120));
				break;
			default:
				break;
			}
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R2_X)), MENU_Y(Y(TEXT_R2_Y)), Text_Get(&TheText,"FEC_CWR"));
			Font_SetJustifyOn();
			Font_SetWrapx(SCREEN_WIDTH);
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R1_X)), MENU_Y(Y(TEXT_R1_Y)), Text_Get(&TheText,"FEC_TAR"));
			Font_SetRightJustifyOn();
			Font_PrintStringFromBottom(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)), MENU_Y(Y(TEXT_SQUARE_Y)), Text_Get(&TheText,"FEC_JUM"));
			Font_SetJustifyOn();
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_TRIANGLE_X)), MENU_Y(Y(TEXT_TRIANGLE_Y)), Text_Get(&TheText,"FEC_ENV"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_CIRCLE_X)), MENU_Y(Y(TEXT_CIRCLE_Y)), Text_Get(&TheText,"FEC_ATT"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_CROSS_X)), MENU_Y(Y(TEXT_CROSS_Y)), Text_Get(&TheText,"FEC_RUN"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_RSTICK_X)), MENU_Y(Y(TEXT_RSTICK_Y)), Text_Get(&TheText,"FEC_FPC"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R3_X)), MENU_Y(Y(TEXT_R3_Y)), Text_Get(&TheText,"FEC_LB3"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R3_X)), MENU_Y(Y(TEXT_R3_Y + 13.0f)), Text_Get(&TheText,"FEC_R3"));
			break;
		case 1:
			Font_SetRightJustifyOn();
			switch (FrontEndMenuManager.m_PrefsLanguage)
			{
			case LANGUAGE_FRENCH:
			case LANGUAGE_SPANISH:
				TEXT_L2_X -= 45.0f;
				Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_L1_X)) - SCREEN_SCALE_X(85));
				break;
			default:
				Font_SetRightJustifyWrap(0);
				break;
			}
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L2_X)), MENU_Y(Y(TEXT_L2_Y)), Text_Get(&TheText,"FEC_CWL"));
			Font_SetRightJustifyWrap(0);
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L1_X)), MENU_Y(Y(TEXT_L1_Y)), Text_Get(&TheText,"FEC_LOF"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_DPAD_X)), MENU_Y(Y(TEXT_DPAD_Y)), Text_Get(&TheText,"FEC_CAM"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_LSTICK_X)), MENU_Y(Y(TEXT_LSTICK_Y)), Text_Get(&TheText,"FEC_MOV"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_LSTICK_X)), MENU_Y(Y(TEXT_R3_Y)), Text_Get(&TheText,"FEC_CR3"));
			switch (FrontEndMenuManager.m_PrefsLanguage)
			{
			case LANGUAGE_GERMAN:
				Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_SELECT_X)), MENU_Y(Y(TEXT_SELECT_Y)), Text_Get(&TheText,"FEC_NA"));
				break;
			default:
				Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_SELECT_X - 50)), MENU_Y(Y(TEXT_SELECT_Y)), Text_Get(&TheText,"FEC_NA"));
				break;
			}
			Font_SetJustifyOn();
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_START_X)), MENU_Y(Y(TEXT_START_Y)), Text_Get(&TheText,"FEC_PAU"));
			switch (FrontEndMenuManager.m_PrefsLanguage)
			{
			case LANGUAGE_FRENCH:
			case LANGUAGE_SPANISH:
				TEXT_R2_X += 30.0f;
				Font_SetJustifyOff();
				Font_SetWrapx(MENU_X_LEFT_ALIGNED(X(TEXT_R2_X)) + SCREEN_SCALE_X(120));
				break;
			default:
				break;
			}
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R2_X)), MENU_Y(Y(TEXT_R2_Y)), Text_Get(&TheText,"FEC_CWR"));
			Font_SetJustifyOn();
			Font_SetWrapx(SCREEN_WIDTH);
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R1_X)), MENU_Y(Y(TEXT_R1_Y)), Text_Get(&TheText,"FEC_TAR"));
			Font_SetRightJustifyOn();
			Font_PrintStringFromBottom(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)), MENU_Y(Y(TEXT_SQUARE_Y)), Text_Get(&TheText,"FEC_JUM"));
			Font_SetJustifyOn();
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_TRIANGLE_X)), MENU_Y(Y(TEXT_TRIANGLE_Y)), Text_Get(&TheText,"FEC_ENV"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_CIRCLE_X)), MENU_Y(Y(TEXT_CIRCLE_Y)), Text_Get(&TheText,"FEC_ATT"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_CROSS_X)), MENU_Y(Y(TEXT_CROSS_Y)), Text_Get(&TheText,"FEC_RUN"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_RSTICK_X)), MENU_Y(Y(TEXT_RSTICK_Y)), Text_Get(&TheText,"FEC_FPC"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R3_X)), MENU_Y(Y(TEXT_R3_Y)), Text_Get(&TheText,"FEC_LB3"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R3_X)), MENU_Y(Y(TEXT_R3_Y + 13.0f)), Text_Get(&TheText,"FEC_R3"));
			break;
		case 2:
			Font_SetRightJustifyOn();
			switch (FrontEndMenuManager.m_PrefsLanguage)
			{
			case LANGUAGE_FRENCH:
			case LANGUAGE_SPANISH:
				TEXT_L2_X -= 45.0f;
				Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_L1_X)) - SCREEN_SCALE_X(85));
				break;
			default:
				Font_SetRightJustifyWrap(0);
				break;
			}
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L2_X)), MENU_Y(Y(TEXT_L2_Y)), Text_Get(&TheText,"FEC_CWL"));
			Font_SetRightJustifyWrap(0);
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L1_X)), MENU_Y(Y(TEXT_L1_Y)), Text_Get(&TheText,"FEC_ENV"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_DPAD_X)), MENU_Y(Y(TEXT_DPAD_Y)), Text_Get(&TheText,"FEC_MOV"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_LSTICK_X)), MENU_Y(Y(TEXT_LSTICK_Y)), Text_Get(&TheText,"FEC_MOV"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_LSTICK_X)), MENU_Y(Y(TEXT_R3_Y)), Text_Get(&TheText,"FEC_CR3"));
			Font_SetRightJustifyOn();
			switch (FrontEndMenuManager.m_PrefsLanguage)
			{
			case LANGUAGE_GERMAN:
				TEXT_SELECT_X += 20.0f;
				break;
			case LANGUAGE_SPANISH:
				TEXT_SELECT_X += 15.0f;
				break;
			default:
				break;
			}
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_SELECT_X)), MENU_Y(Y(TEXT_SELECT_Y)), Text_Get(&TheText,"FEC_CAM"));
			Font_SetJustifyOn();
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_START_X)), MENU_Y(Y(TEXT_START_Y)), Text_Get(&TheText,"FEC_PAU"));
			switch (FrontEndMenuManager.m_PrefsLanguage)
			{
			case LANGUAGE_FRENCH:
			case LANGUAGE_SPANISH:
				TEXT_R2_X += 30.0f;
				Font_SetJustifyOff();
				Font_SetWrapx(MENU_X_LEFT_ALIGNED(X(TEXT_R2_X)) + SCREEN_SCALE_X(120));
				break;
			default:
				break;
			}
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R2_X)), MENU_Y(Y(TEXT_R2_Y)), Text_Get(&TheText,"FEC_CWR"));
			Font_SetJustifyOn();
			Font_SetWrapx(SCREEN_WIDTH);
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R1_X)), MENU_Y(Y(TEXT_R1_Y)), Text_Get(&TheText,"FEC_TAR"));
			Font_SetRightJustifyOn();
			Font_PrintStringFromBottom(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)), MENU_Y(Y(TEXT_SQUARE_Y)), Text_Get(&TheText,"FEC_JUM"));
			Font_SetJustifyOn();
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_TRIANGLE_X)), MENU_Y(Y(TEXT_TRIANGLE_Y)), Text_Get(&TheText,"FEC_LOF"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_CIRCLE_X)), MENU_Y(Y(TEXT_CIRCLE_Y)), Text_Get(&TheText,"FEC_RUN"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_CROSS_X)), MENU_Y(Y(TEXT_CROSS_Y)), Text_Get(&TheText,"FEC_ATT"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_RSTICK_X)), MENU_Y(Y(TEXT_RSTICK_Y)), Text_Get(&TheText,"FEC_FPC"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R3_X)), MENU_Y(Y(TEXT_R3_Y)), Text_Get(&TheText,"FEC_LB3"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R3_X)), MENU_Y(Y(TEXT_R3_Y + 13.0f)), Text_Get(&TheText,"FEC_R3"));
			break;
		case 3:
			Font_SetRightJustifyOn();
			switch (FrontEndMenuManager.m_PrefsLanguage)
			{
			case LANGUAGE_FRENCH:
			case LANGUAGE_SPANISH:
				TEXT_L2_X -= 45.0f;
				Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_L1_X)) - SCREEN_SCALE_X(85));
				break;
			default:
				Font_SetRightJustifyWrap(0);
				break;
			}
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L2_X)), MENU_Y(Y(TEXT_L2_Y)), Text_Get(&TheText,"FEC_CWL"));
			Font_SetRightJustifyWrap(0);
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L1_X)), MENU_Y(Y(TEXT_L1_Y)), Text_Get(&TheText,"FEC_TAR"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_DPAD_X)), MENU_Y(Y(TEXT_DPAD_Y)), Text_Get(&TheText,"FEC_NA"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_LSTICK_X)), MENU_Y(Y(TEXT_LSTICK_Y)), Text_Get(&TheText,"FEC_MOV"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_LSTICK_X)), MENU_Y(Y(TEXT_R3_Y)), Text_Get(&TheText,"FEC_CR3"));
			Font_SetRightJustifyOn();
			switch (FrontEndMenuManager.m_PrefsLanguage)
			{
			case LANGUAGE_GERMAN:
				TEXT_SELECT_X += 20.0f;
				break;
			case LANGUAGE_SPANISH:
				TEXT_SELECT_X += 15.0f;
				break;
			default:
				break;
			}
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_SELECT_X)), MENU_Y(Y(TEXT_SELECT_Y)), Text_Get(&TheText,"FEC_CAM"));
			Font_SetJustifyOn();
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_START_X)), MENU_Y(Y(TEXT_START_Y)), Text_Get(&TheText,"FEC_PAU"));
			switch (FrontEndMenuManager.m_PrefsLanguage)
			{
			case LANGUAGE_FRENCH:
			case LANGUAGE_SPANISH:
				TEXT_R2_X += 30.0f;
				Font_SetJustifyOff();
				Font_SetWrapx(MENU_X_LEFT_ALIGNED(X(TEXT_R2_X)) + SCREEN_SCALE_X(120));
				break;
			default:
				break;
			}
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R2_X)), MENU_Y(Y(TEXT_R2_Y)), Text_Get(&TheText,"FEC_CWR"));
			Font_SetJustifyOn();
			Font_SetWrapx(SCREEN_WIDTH);
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R1_X)), MENU_Y(Y(TEXT_R1_Y)), Text_Get(&TheText,"FEC_ATT"));
			Font_SetRightJustifyOn();
			Font_PrintStringFromBottom(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)), MENU_Y(Y(TEXT_SQUARE_Y)), Text_Get(&TheText,"FEC_JUM"));
			Font_SetJustifyOn();
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_TRIANGLE_X)), MENU_Y(Y(TEXT_TRIANGLE_Y)), Text_Get(&TheText,"FEC_ENV"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_CIRCLE_X)), MENU_Y(Y(TEXT_CIRCLE_Y)), Text_Get(&TheText,"FEC_LOF"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_CROSS_X)), MENU_Y(Y(TEXT_CROSS_Y)), Text_Get(&TheText,"FEC_RUN"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_RSTICK_X)), MENU_Y(Y(TEXT_RSTICK_Y)), Text_Get(&TheText,"FEC_FPC"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R3_X)), MENU_Y(Y(TEXT_R3_Y)), Text_Get(&TheText,"FEC_LB3"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R3_X)), MENU_Y(Y(TEXT_R3_Y + 13.0f)), Text_Get(&TheText,"FEC_R3"));
			break;
		default:
			return;
		}
	}
	else {
		Font_SetCentreOn();
		switch (FrontEndMenuManager.m_PrefsLanguage)
		{
		case LANGUAGE_ITALIAN:
			if (FrontEndMenuManager.m_PrefsControllerType != CONTROLLER_XBOX360)
				break;
		case LANGUAGE_FRENCH:
		case LANGUAGE_GERMAN:
			Font_SetScale(MENU_X(SMALLESTTEXT_X_SCALE * 2 * scale * 0.65f), MENU_Y(SMALLESTTEXT_Y_SCALE * scale * 0.65f));
			break;
		default:
			break;
		}
		Font_PrintString(MENU_X_LEFT_ALIGNED(X(0.0f)), MENU_Y(Y(TEXT_L2R2_Y)), Text_Get(&TheText,"FEC_LB"));
		Font_SetScale(MENU_X(SMALLESTTEXT_X_SCALE * 2 * scale * 0.9f), MENU_Y(SMALLESTTEXT_Y_SCALE* scale * 0.9f));
		switch (Pad_GetPad(0)->Mode) {
		case 0:
			Font_SetRightJustifyOn();
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L2_X)), MENU_Y(Y(TEXT_L2_Y)), Text_Get(&TheText,"FEC_LL"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L1_X)), MENU_Y(Y(TEXT_L1_Y_VEH)), Text_Get(&TheText,"FEC_RSC"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_DPAD_X)), MENU_Y(Y(TEXT_DPAD_Y)), Text_Get(&TheText,"FEC_VES"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_LSTICK_X)), MENU_Y(Y(TEXT_LSTICK_Y)), Text_Get(&TheText,"FEC_VES"));
			Font_SetRightJustifyOn();
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L3_X)), MENU_Y(Y(TEXT_L3_Y)), Text_Get(&TheText,"FEC_HO3"));
			switch (FrontEndMenuManager.m_PrefsLanguage)
			{
			case LANGUAGE_FRENCH:
				TEXT_SELECT_X -= 5.0f;
				break;
			case LANGUAGE_GERMAN:
				TEXT_SELECT_X += 20.0f;
				break;
			case LANGUAGE_SPANISH:
				TEXT_SELECT_X += 15.0f;
				break;
			default:
				break;
			}
			Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_SELECT_X)) - SCREEN_SCALE_X(80));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_SELECT_X)), MENU_Y(Y(TEXT_SELECT_Y)), Text_Get(&TheText,"FEC_CAM"));
			Font_SetJustifyOn();
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_START_X)), MENU_Y(Y(TEXT_START_Y)), Text_Get(&TheText,"FEC_PAU"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R2_X)), MENU_Y(Y(TEXT_R2_Y)), Text_Get(&TheText,"FEC_LR"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R1_X)), MENU_Y(Y(TEXT_R1_Y)), Text_Get(&TheText,"FEC_HAB"));
			Font_SetJustifyOn();
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_TRIANGLE_X)), MENU_Y(Y(TEXT_TRIANGLE_Y)), Text_Get(&TheText,"FEC_EXV"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_CIRCLE_X)), MENU_Y(Y(TEXT_CIRCLE_Y)), Text_Get(&TheText,"FEC_CAW"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_CROSS_X)), MENU_Y(Y(TEXT_CROSS_Y)), Text_Get(&TheText,"FEC_ACC"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_RSTICK_X)), MENU_Y(Y(TEXT_RSTICK_Y)), Text_Get(&TheText,"FEC_TUC"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R3_X)), MENU_Y(Y(TEXT_R3_Y)), Text_Get(&TheText,"FEC_SM3"));
			Font_SetRightJustifyOn();
			switch (FrontEndMenuManager.m_PrefsControllerType)
			{
			case CONTROLLER_XBOXONE:
			case CONTROLLER_XBOX360:
			case CONTROLLER_NINTENDO_SWITCH:
				Font_SetScale(MENU_X(SMALLESTTEXT_X_SCALE * 2 * scale * 0.65f), MENU_Y(SMALLESTTEXT_Y_SCALE * scale * 0.65f));
				switch (FrontEndMenuManager.m_PrefsLanguage)
				{
				case LANGUAGE_FRENCH:
					TEXT_SQUARE_X += 3.0f;
					Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)) - SCREEN_SCALE_X(90));
					break;
				case LANGUAGE_GERMAN:
				case LANGUAGE_SPANISH:
					TEXT_SQUARE_X += 18.0f;
					Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)) - SCREEN_SCALE_X(90));
					break;
				default:
					Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)) - SCREEN_SCALE_X(60));
					break;
				}
				break;
			default:
				switch (FrontEndMenuManager.m_PrefsLanguage)
				{
				case LANGUAGE_FRENCH:
					TEXT_SQUARE_X -= 15.0f;
					TEXT_SQUARE_Y += 5.0f;
					Font_SetScale(MENU_X(SMALLESTTEXT_X_SCALE * 2 * scale * 0.65f), MENU_Y(SMALLESTTEXT_Y_SCALE * scale * 0.65f));
					Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)) - SCREEN_SCALE_X(60));
					break;
				case LANGUAGE_GERMAN:
					TEXT_SQUARE_X -= 15.0f;
					TEXT_SQUARE_Y += 10.0f;
					Font_SetScale(MENU_X(SMALLESTTEXT_X_SCALE * 2 * scale * 0.65f), MENU_Y(SMALLESTTEXT_Y_SCALE* scale * 0.65f));
					Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)) - SCREEN_SCALE_X(60));
					break;
				case LANGUAGE_SPANISH:
					TEXT_SQUARE_X += 15.0f;
				case LANGUAGE_ITALIAN:
					Font_SetScale(MENU_X(SMALLESTTEXT_X_SCALE * 2 * scale * 0.65f), MENU_Y(SMALLESTTEXT_Y_SCALE * scale * 0.65f));
				default:
					Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)) - SCREEN_SCALE_X(100));
					break;
				}
				break;
			}
			Font_PrintStringFromBottom(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)), MENU_Y(Y(TEXT_SQUARE_Y)), Text_Get(&TheText,"FEC_BRA"));
			break;
		case 1:
			Font_SetRightJustifyOn();
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L2_X)), MENU_Y(Y(TEXT_L2_Y)), Text_Get(&TheText,"FEC_LL"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L1_X)), MENU_Y(Y(TEXT_L1_Y_VEH)), Text_Get(&TheText,"FEC_HOR"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_DPAD_X)), MENU_Y(Y(TEXT_DPAD_Y)), Text_Get(&TheText,"FEC_CAM"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_LSTICK_X)), MENU_Y(Y(TEXT_LSTICK_Y)), Text_Get(&TheText,"FEC_VES"));
			Font_SetRightJustifyOn();
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L3_X)), MENU_Y(Y(TEXT_L3_Y)), Text_Get(&TheText,"FEC_NA"));
			switch (FrontEndMenuManager.m_PrefsLanguage)
			{
			case LANGUAGE_GERMAN:
				TEXT_SELECT_X += 20.0f;
				break;
			case LANGUAGE_SPANISH:
				TEXT_SELECT_X += 12.0f;
				break;
			default:
				break;
			}
			Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_SELECT_X)) - SCREEN_SCALE_X(80));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_SELECT_X)), MENU_Y(Y(TEXT_SELECT_Y)), Text_Get(&TheText,"FEC_RSC"));
			Font_SetJustifyOn();
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_START_X)), MENU_Y(Y(TEXT_START_Y)), Text_Get(&TheText,"FEC_PAU"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R2_X)), MENU_Y(Y(TEXT_R2_Y)), Text_Get(&TheText,"FEC_LR"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R1_X)), MENU_Y(Y(TEXT_R1_Y)), Text_Get(&TheText,"FEC_HAB"));
			Font_SetJustifyOn();
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_TRIANGLE_X)), MENU_Y(Y(TEXT_TRIANGLE_Y)), Text_Get(&TheText,"FEC_EXV"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_CIRCLE_X)), MENU_Y(Y(TEXT_CIRCLE_Y)), Text_Get(&TheText,"FEC_CAW"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_CROSS_X)), MENU_Y(Y(TEXT_CROSS_Y)), Text_Get(&TheText,"FEC_ACC"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_RSTICK_X)), MENU_Y(Y(TEXT_RSTICK_Y)), Text_Get(&TheText,"FEC_TUC"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R3_X)), MENU_Y(Y(TEXT_R3_Y)), Text_Get(&TheText,"FEC_SM3"));
			Font_SetRightJustifyOn();
			switch (FrontEndMenuManager.m_PrefsControllerType)
			{
			case CONTROLLER_XBOXONE:
			case CONTROLLER_XBOX360:
			case CONTROLLER_NINTENDO_SWITCH:
				Font_SetScale(MENU_X(SMALLESTTEXT_X_SCALE * 2 * scale * 0.65f), MENU_Y(SMALLESTTEXT_Y_SCALE * scale * 0.65f));
				switch (FrontEndMenuManager.m_PrefsLanguage)
				{
				case LANGUAGE_FRENCH:
					TEXT_SQUARE_X += 3.0f;
					Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)) - SCREEN_SCALE_X(90));
					break;
				case LANGUAGE_GERMAN:
				case LANGUAGE_SPANISH:
					TEXT_SQUARE_X += 18.0f;
					Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)) - SCREEN_SCALE_X(90));
					break;
				default:
					Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)) - SCREEN_SCALE_X(60));
					break;
				}
				break;
			default:
				switch (FrontEndMenuManager.m_PrefsLanguage)
				{
				case LANGUAGE_FRENCH:
					TEXT_SQUARE_X -= 15.0f;
					TEXT_SQUARE_Y += 5.0f;
					Font_SetScale(MENU_X(SMALLESTTEXT_X_SCALE * 2 * scale * 0.65f), MENU_Y(SMALLESTTEXT_Y_SCALE * scale * 0.65f));
					Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)) - SCREEN_SCALE_X(60));
					break;
				case LANGUAGE_GERMAN:
					TEXT_SQUARE_X -= 15.0f;
					TEXT_SQUARE_Y += 10.0f;
					Font_SetScale(MENU_X(SMALLESTTEXT_X_SCALE * 2 * scale * 0.65f), MENU_Y(SMALLESTTEXT_Y_SCALE * scale * 0.65f));
					Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)) - SCREEN_SCALE_X(60));
					break;
				case LANGUAGE_SPANISH:
					TEXT_SQUARE_X += 15.0f;
				case LANGUAGE_ITALIAN:
					Font_SetScale(MENU_X(SMALLESTTEXT_X_SCALE * 2 * scale * 0.65f), MENU_Y(SMALLESTTEXT_Y_SCALE * scale * 0.65f));
				default:
					Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)) - SCREEN_SCALE_X(100));
					break;
				}
				break;
			}
			Font_PrintStringFromBottom(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)), MENU_Y(Y(TEXT_SQUARE_Y)), Text_Get(&TheText,"FEC_BRA"));
			break;
		case 2:
			Font_SetRightJustifyOn();
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L2_X)), MENU_Y(Y(TEXT_L2_Y)), Text_Get(&TheText,"FEC_LL"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L1_X)), MENU_Y(Y(TEXT_L1_Y_VEH)), Text_Get(&TheText,"FEC_EXV"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_DPAD_X)), MENU_Y(Y(TEXT_DPAD_Y)), Text_Get(&TheText,"FEC_VES"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_LSTICK_X)), MENU_Y(Y(TEXT_LSTICK_Y)), Text_Get(&TheText,"FEC_VES"));
			Font_SetRightJustifyOn();
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L3_X)), MENU_Y(Y(TEXT_L3_Y)), Text_Get(&TheText,"FEC_RS3"));
			switch (FrontEndMenuManager.m_PrefsLanguage)
			{
			case LANGUAGE_FRENCH:
				TEXT_SELECT_X -= 5.0f;
				break;
			case LANGUAGE_GERMAN:
				TEXT_SELECT_X += 20.0f;
				break;
			case LANGUAGE_SPANISH:
				TEXT_SELECT_X += 15.0f;
				break;
			default:
				break;
			}
			Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_SELECT_X)) - SCREEN_SCALE_X(80));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_SELECT_X)), MENU_Y(Y(TEXT_SELECT_Y)), Text_Get(&TheText,"FEC_CAM"));
			Font_SetJustifyOn();
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_START_X)), MENU_Y(Y(TEXT_START_Y)), Text_Get(&TheText,"FEC_PAU"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R2_X)), MENU_Y(Y(TEXT_R2_Y)), Text_Get(&TheText,"FEC_LR"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R1_X)), MENU_Y(Y(TEXT_R1_Y)), Text_Get(&TheText,"FEC_HOR"));
			Font_SetJustifyOn();
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_TRIANGLE_X)), MENU_Y(Y(TEXT_TRIANGLE_Y)), Text_Get(&TheText,"FEC_HAB"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_CIRCLE_X)), MENU_Y(Y(TEXT_CIRCLE_Y)), Text_Get(&TheText,"FEC_CAW"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_CROSS_X)), MENU_Y(Y(TEXT_CROSS_Y)), Text_Get(&TheText,"FEC_ACC"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_RSTICK_X)), MENU_Y(Y(TEXT_RSTICK_Y)), Text_Get(&TheText,"FEC_TUC"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R3_X)), MENU_Y(Y(TEXT_R3_Y)), Text_Get(&TheText,"FEC_SM3"));
			Font_SetRightJustifyOn();
			switch (FrontEndMenuManager.m_PrefsControllerType)
			{
			case CONTROLLER_XBOXONE:
			case CONTROLLER_XBOX360:
			case CONTROLLER_NINTENDO_SWITCH:
				Font_SetScale(MENU_X(SMALLESTTEXT_X_SCALE * 2 * scale * 0.65f), MENU_Y(SMALLESTTEXT_Y_SCALE * scale * 0.65f));
				switch (FrontEndMenuManager.m_PrefsLanguage)
				{
				case LANGUAGE_FRENCH:
					TEXT_SQUARE_X += 3.0f;
					Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)) - SCREEN_SCALE_X(90));
					break;
				case LANGUAGE_GERMAN:
				case LANGUAGE_SPANISH:
					TEXT_SQUARE_X += 18.0f;
					Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)) - SCREEN_SCALE_X(90));
					break;
				default:
					Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)) - SCREEN_SCALE_X(60));
					break;
				}
				break;
			default:
				switch (FrontEndMenuManager.m_PrefsLanguage)
				{
				case LANGUAGE_FRENCH:
					TEXT_SQUARE_X -= 15.0f;
					TEXT_SQUARE_Y += 5.0f;
					Font_SetScale(MENU_X(SMALLESTTEXT_X_SCALE * 2 * scale * 0.65f), MENU_Y(SMALLESTTEXT_Y_SCALE * scale * 0.65f));
					Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)) - SCREEN_SCALE_X(60));
					break;
				case LANGUAGE_GERMAN:
					TEXT_SQUARE_X -= 15.0f;
					TEXT_SQUARE_Y += 10.0f;
					Font_SetScale(MENU_X(SMALLESTTEXT_X_SCALE * 2 * scale * 0.65f), MENU_Y(SMALLESTTEXT_Y_SCALE * scale * 0.65f));
					Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)) - SCREEN_SCALE_X(60));
					break;
				case LANGUAGE_SPANISH:
					TEXT_SQUARE_X += 15.0f;
				case LANGUAGE_ITALIAN:
					Font_SetScale(MENU_X(SMALLESTTEXT_X_SCALE * 2 * scale * 0.65f), MENU_Y(SMALLESTTEXT_Y_SCALE * scale * 0.65f));
				default:
					Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)) - SCREEN_SCALE_X(100));
					break;
				}
				break;
			}
			Font_PrintStringFromBottom(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)), MENU_Y(Y(TEXT_SQUARE_Y)), Text_Get(&TheText,"FEC_BRA"));
			break;
		case 3:
			Font_SetRightJustifyOn();
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L2_X)), MENU_Y(Y(TEXT_L2_Y)), Text_Get(&TheText,"FEC_LL"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L1_X)), MENU_Y(Y(TEXT_L1_Y_VEH)), Text_Get(&TheText,"FEC_HAB"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_DPAD_X)), MENU_Y(Y(TEXT_DPAD_Y)), Text_Get(&TheText,"FEC_TUC"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_LSTICK_X)), MENU_Y(Y(TEXT_LSTICK_Y)), Text_Get(&TheText,"FEC_VES"));
			Font_SetRightJustifyOn();
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_L3_X)), MENU_Y(Y(TEXT_L3_Y)), Text_Get(&TheText,"FEC_HO3"));
			switch (FrontEndMenuManager.m_PrefsLanguage)
			{
			case LANGUAGE_FRENCH:
				TEXT_SELECT_X -= 5.0f;
				break;
			case LANGUAGE_GERMAN:
				TEXT_SELECT_X += 20.0f;
				break;
			case LANGUAGE_SPANISH:
				TEXT_SELECT_X += 15.0f;
				break;
			default:
				break;
			}
			Font_SetRightJustifyWrap(MENU_X_LEFT_ALIGNED(X(TEXT_SELECT_X)) - SCREEN_SCALE_X(80));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_SELECT_X)), MENU_Y(Y(TEXT_SELECT_Y)), Text_Get(&TheText,"FEC_CAM"));
			Font_SetJustifyOn();
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_START_X)), MENU_Y(Y(TEXT_START_Y)), Text_Get(&TheText,"FEC_PAU"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R2_X)), MENU_Y(Y(TEXT_R2_Y)), Text_Get(&TheText,"FEC_LR"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R1_X)), MENU_Y(Y(TEXT_R1_Y)), Text_Get(&TheText,"FEC_CAW"));
			Font_SetJustifyOn();
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_TRIANGLE_X)), MENU_Y(Y(TEXT_TRIANGLE_Y)), Text_Get(&TheText,"FEC_EXV"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_CIRCLE_X)), MENU_Y(Y(TEXT_CIRCLE_Y)), Text_Get(&TheText,"FEC_RSC"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_CROSS_X)), MENU_Y(Y(TEXT_CROSS_Y)), Text_Get(&TheText,"FEC_NA"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_RSTICK_X)), MENU_Y(Y(TEXT_RSTICK_Y)), Text_Get(&TheText,"FEC_ACC"));
			Font_PrintString(MENU_X_LEFT_ALIGNED(X(TEXT_R3_X)), MENU_Y(Y(TEXT_R3_Y)), Text_Get(&TheText,"FEC_BRA"));
			Font_SetRightJustifyOn();
			Font_SetRightJustifyWrap(0);
			switch (FrontEndMenuManager.m_PrefsControllerType)
			{
			case CONTROLLER_XBOXONE:
			case CONTROLLER_XBOX360:
			case CONTROLLER_NINTENDO_SWITCH:
				Font_SetScale(MENU_X(SMALLESTTEXT_X_SCALE * 2 * scale * 0.65f), MENU_Y(SMALLESTTEXT_Y_SCALE * scale * 0.65f));
				Font_PrintStringFromBottom(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)), MENU_Y(Y(TEXT_SQUARE_Y)), Text_Get(&TheText,"FEC_SMT"));
				break;
			default:
				switch (FrontEndMenuManager.m_PrefsLanguage)
				{
				case LANGUAGE_GERMAN:
					TEXT_SQUARE_X += 5.0f;
				case LANGUAGE_FRENCH:
				case LANGUAGE_ITALIAN:
					Font_SetScale(MENU_X(SMALLESTTEXT_X_SCALE * 2 * scale * 0.65f), MENU_Y(SMALLESTTEXT_Y_SCALE * scale * 0.65f));
					Font_PrintStringFromBottom(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X)), MENU_Y(Y(TEXT_SQUARE_Y)), Text_Get(&TheText,"FEC_SMT"));
					break;
				default:
					Font_PrintStringFromBottom(MENU_X_LEFT_ALIGNED(X(TEXT_SQUARE_X + 16.0f)), MENU_Y(Y(TEXT_SQUARE_Y)), Text_Get(&TheText,"FEC_SMT"));
					break;
				}
				break;
			}
			break;
		default:
			return;
		}
	}

	Font_SetDropShadowPosition(0); // X

#undef X
#undef Y
}


void
MenuManager_LoadController(int8 type)
{
	switch (type)
	{
	case CONTROLLER_DUALSHOCK2:
	case CONTROLLER_DUALSHOCK3:
	case CONTROLLER_DUALSHOCK4:
		Font_LoadButtons("MODELS/PS3BTNS.TXD");
		break;
	case CONTROLLER_NINTENDO_SWITCH:
		Font_LoadButtons("MODELS/NSWBTNS.TXD");
		break;
	default:
		Font_LoadButtons("MODELS/X360BTNS.TXD");
		break;
	}

	// Unload current textures
	for (int i = MENUSPRITE_CONTROLLER; i <= MENUSPRITE_ARROWS4; i++)
		Sprite2d_Delete(&(FrontEndMenuManager.m_aFrontEndSprites[i]));

	// Unload txd
	// Use the complete C texture dictionary owner with the original live arguments
	int frontend_controller = TxdStore_FindTxdSlot("frontend_controller");
	if (frontend_controller != -1)
		// Use the complete C texture dictionary owner with the original live arguments
		TxdStore_RemoveTxd(frontend_controller);

	// Find the new txd to load
	bool bTxdMissing = true;
	if (controllerTypesPaths[type]) { // rouz edit (Claude)
		int file = FileMgr_OpenFileDefault(controllerTypesPaths[type]); // rouz edit (Claude): C has no declaration in a condition
		if (file) {
			FileMgr_CloseFile(file);
			bTxdMissing = false;
		}
	} // rouz edit (Claude)

	int txdSlot = -1;

	if (bTxdMissing)
		// Not found, fall back to original textures
		// Use the complete C texture dictionary owner with the original live arguments
		txdSlot = TxdStore_FindTxdSlot("frontend2");
	else {
		// Found, load txd
		txdSlot = frontend_controller;
		if (txdSlot == -1)
			// Use the complete C texture dictionary owner with the original live arguments
			txdSlot = TxdStore_AddTxdSlot("frontend_controller");
		// Use the complete C texture dictionary owner with the original live arguments
		TxdStore_LoadFile(txdSlot, controllerTypesPaths[type]);
		// Use the complete C texture dictionary owner with the original live arguments
		TxdStore_AddRef(txdSlot);
	}

	assert(txdSlot != -1);
	// Load new textures
	// Use the complete C texture dictionary owner with the original live arguments
	TxdStore_SetCurrentTxd(txdSlot);
	for (int i = MENUSPRITE_CONTROLLER; i <= MENUSPRITE_ARROWS4; i++) {
		Sprite2d_SetTextureMasked(&(FrontEndMenuManager.m_aFrontEndSprites[i]),FrontendFilenames[i][0], FrontendFilenames[i][1]);
		Sprite2d_SetAddressing(&(FrontEndMenuManager.m_aFrontEndSprites[i]),rwTEXTUREADDRESSBORDER);
	}
}
#endif // GAMEPAD_MENU

#undef Pad_GetBackJustUp
#undef Pad_GetBackJustDown
#endif // !PS2_MENU // rouz edit (Claude): was a stray #endif in DrawStandardMenus

//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)

//+ rouz edit (Claude)
#ifndef PS2_MENU
int8
Frontend_GetPrefsUseWideScreen(void)
{
	return FrontEndMenuManager.m_PrefsUseWideScreen;
}

int32
Frontend_GetPrefsLanguage(void)
{
	return FrontEndMenuManager.m_PrefsLanguage;
}

bool
Frontend_GetPrefsMarketing(void)
{
	return MenuManager_m_PrefsMarketing;
}

bool
Frontend_GetPrefsDisableTutorials(void)
{
	return MenuManager_m_PrefsDisableTutorials;
}

bool
Frontend_GetMenuActive(void)
{
	return FrontEndMenuManager.m_bMenuActive;
}

bool Frontend_GetPrefsUseVibration(void) { return FrontEndMenuManager.m_PrefsUseVibration; } // rouz edit (Claude)

//+ rouz edit (Claude)
int8 Frontend_GetControlMethod(void) { return FrontEndMenuManager.m_ControlMethod; }
#ifdef GAMEPAD_MENU
int8 Frontend_GetPrefsControllerType(void) { return FrontEndMenuManager.m_PrefsControllerType; }
#endif
//- rouz edit (Claude)

//+ rouz edit (Claude)
bool
Frontend_GetActivateSaveMenu(void)
{
	return FrontEndMenuManager.m_bActivateSaveMenu;
}

void
Frontend_SetActivateSaveMenu(bool b)
{
	FrontEndMenuManager.m_bActivateSaveMenu = b;
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
void
Frontend_MessageScreen(const char *str, bool b)
{
	MenuManager_MessageScreen(str, b);
}

void
Frontend_SwitchToNewScreen(int32 screen)
{
	MenuManager_SwitchToNewScreen(screen);
}
//- rouz edit (Claude)

#ifdef CUTSCENE_BORDERS_SWITCH
bool
Frontend_GetPrefsCutsceneBorders(void)
{
	return MenuManager_m_PrefsCutsceneBorders;
}
#endif
//+ rouz edit (Claude)
#ifdef NO_ISLAND_LOADING
int8
Frontend_GetPrefsIslandLoading(void)
{
	return FrontEndMenuManager.m_PrefsIslandLoading;
}
#endif
//- rouz edit (Claude)
#endif
//- rouz edit (Claude)

//+ rouz edit (Claude)
int32
Frontend_GetPrefsBrightness(void)
{
	return FrontEndMenuManager.m_PrefsBrightness;
}

//+ rouz edit (Claude)
int32 Frontend_GetCurrSaveSlot(void) { return FrontEndMenuManager.m_nCurrSaveSlot; }
int8 Frontend_GetPrefsMusicVolume(void) { return FrontEndMenuManager.m_PrefsMusicVolume; }
int8 Frontend_GetPrefsSfxVolume(void) { return FrontEndMenuManager.m_PrefsSfxVolume; }
bool Frontend_WaitForUserCD(void) { MenuManager_WaitForUserCD(); return FrontEndMenuManager.m_bQuitGameNoCD; }
//+ rouz edit (Claude)
void Frontend_Process(void) { MenuManager_Process(); }
void Frontend_UnloadTextures(void) { MenuManager_UnloadTextures(); }
int8 *Frontend_GetPrefsAudio3DProviderIndexPtr(void) { return &FrontEndMenuManager.m_nPrefsAudio3DProviderIndex; }
int8 *Frontend_GetPrefsSpeakersPtr(void) { return &FrontEndMenuManager.m_PrefsSpeakers; }
int8 Frontend_GetPrefsDMA(void) { return FrontEndMenuManager.m_PrefsDMA; }
bool *Frontend_GetWantToLoadPtr(void) { return &FrontEndMenuManager.m_bWantToLoad; }
bool Frontend_GetGameNotLoaded(void) { return FrontEndMenuManager.m_bGameNotLoaded; }
int8 Frontend_GetLastWorking3DAudioProvider(void) { return FrontEndMenuManager.m_lastWorking3DAudioProvider; }
void Frontend_SetStartUpFrontEndRequested(bool b) { FrontEndMenuManager.m_bStartUpFrontEndRequested = b; }
//+ rouz edit (Claude)
bool *Frontend_GetWantToRestartPtr(void) { return &FrontEndMenuManager.m_bWantToRestart; }
void Frontend_DrawFrontEnd(void) { MenuManager_DrawFrontEnd(); }
#ifdef XBOX_MESSAGE_SCREEN
void Frontend_DrawOverlays(void) { MenuManager_DrawOverlays(); }
#endif
//- rouz edit (Claude)
//- rouz edit (Claude)
bool Frontend_GetPrefsShowHud(void) { return FrontEndMenuManager.m_PrefsShowHud; }
int32 Frontend_GetPrefsRadarMode(void) { return FrontEndMenuManager.m_PrefsRadarMode; }
bool Frontend_GetMenuMapActive(void) { return FrontEndMenuManager.m_bMenuMapActive; } // rouz edit (Claude)
//+ rouz edit (Claude)
#ifdef MISSION_REPLAY
void Frontend_RequestMissionRetry(void)
{
	FrontEndMenuManager.m_nCurrScreen = MENUPAGE_MISSION_RETRY;
	FrontEndMenuManager.m_bAttemptingMissionRetry = true;
	MenuManager_RequestFrontEndStartUp();
}
#endif
//- rouz edit (Claude)
void Frontend_GetMapGeometry(float *centerX, float *centerY, float *size) { *centerX = FrontEndMenuManager.m_fMapCenterX; *centerY = FrontEndMenuManager.m_fMapCenterY; *size = FrontEndMenuManager.m_fMapSize; } // rouz edit (Claude)
int8 Frontend_GetPrefsShowSubtitles(void) { return FrontEndMenuManager.m_PrefsShowSubtitles; }
//- rouz edit (Claude)
//- rouz edit (Claude)

//+ rouz edit (Claude)
int8 *
Frontend_GetPrefsVsyncPtr(void)
{
	return &FrontEndMenuManager.m_PrefsVsync;
}

int8 *
Frontend_GetPrefsFrameLimiterPtr(void)
{
	return &FrontEndMenuManager.m_PrefsFrameLimiter;
}
//- rouz edit (Claude)
