//+ rouz edit (ChatGPT)
#pragma once
typedef struct CControllerConfigManager CControllerConfigManager;

#if defined RW_D3D9 || defined RWLIBS
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#endif

// based on x-gtasa

#include "ControllerActions.h"

#include "ControllerActionType.h"

struct CMouseControllerState;
struct CControllerState;

#define JOY_BUTTONS 16
#define MAX_BUTTONS (JOY_BUTTONS+1)

#ifdef RW_GL3
struct GlfwJoyState {
	int8 id;
	bool isGamepad;
	uint8 numButtons;
	uint8* buttons;
	bool mappedButtons[17];
};
typedef struct GlfwJoyState GlfwJoyState;
#endif

//+ rouz edit (Claude)
// The controls manager's data, shared by C and C++; its code is in ControllerConfig.c
struct CControllerConfigManager
{
	bool                  m_bFirstCapture;
#if defined RW_GL3
	GlfwJoyState           m_OldState;
	GlfwJoyState           m_NewState;
#else
	DIJOYSTATE2           m_OldState;
	DIJOYSTATE2           m_NewState;
#endif
	wchar                 m_aActionNames[MAX_CONTROLLERACTIONS][ACTIONNAME_LENGTH];
	bool                  m_aButtonStates[MAX_BUTTONS];
	InputControllerBinding m_aSettings[MAX_CONTROLLERACTIONS][MAX_CONTROLLERTYPES];
	bool                  m_aSimCheckers[MAX_SIMS][MAX_CONTROLLERTYPES];
	bool                  m_bMouseAssociated;

};
//- rouz edit (Claude)

#ifndef RW_GL3
VALIDATE_SIZE(CControllerConfigManager, 0x143C);
#endif

//+ rouz edit (Claude)
// C entry points into ControlsManager
extern CControllerConfigManager ControlsManager; // rouz edit (Claude): defined in ControllerConfig.c
void *ControllerConfig_GetActionNames(void);
void ControllerConfig_GetWideStringOfCommandKeys(uint16 action, wchar *text, uint16 length);
const bool *ControllerConfig_GetButtonStates(void); // rouz edit (Claude)
int32 ControllerConfig_GetControllerKeyAssociatedWithAction(int32 action, int32 type); // rouz edit (Claude)
bool ControllerConfig_IsAnyVehicleActionAssignedToMouseKey(int32 key); // rouz edit (Claude)
//+ rouz edit (Claude)
#ifdef LOAD_INI_SETTINGS
extern uint32 ControllerConfig_ms_padButtonsInited;
#endif
typedef struct CControllerConfigManager CControllerConfigManager_t;
void ControllerConfig_Construct(CControllerConfigManager_t *self);
void ControllerConfig_MakeControllerActionsBlank(CControllerConfigManager_t *self);
int32 ControllerConfig_GetJoyButtonJustDown(CControllerConfigManager_t *self);
void ControllerConfig_LoadSettings(CControllerConfigManager_t *self, int32 file);
void ControllerConfig_InitDefaultControlConfiguration(CControllerConfigManager_t *self);
void ControllerConfig_InitDefaultControlConfigMouse(CControllerConfigManager_t *self, const struct CMouseControllerState *availableButtons);
void ControllerConfig_InitDefaultControlConfigJoyPad(CControllerConfigManager_t *self, uint32 buttons);
void ControllerConfig_InitialiseControllerActionNameArray(CControllerConfigManager_t *self);
void ControllerConfig_UpdateJoyInConfigMenus_ButtonDown(CControllerConfigManager_t *self, int32 button, int32 padnumber);
void ControllerConfig_AffectControllerStateOn_ButtonDown(CControllerConfigManager_t *self, int32 button, int32 type);
void ControllerConfig_UpdateJoyInConfigMenus_ButtonUp(CControllerConfigManager_t *self, int32 button, int32 padnumber);
void ControllerConfig_AffectControllerStateOn_ButtonUp(CControllerConfigManager_t *self, int32 button, int32 type);
void ControllerConfig_DeleteMatchingActionInitiators(CControllerConfigManager_t *self, int32 action, int32 key, int32 type);
bool ControllerConfig_IsAnyVehicleActionAssignedToMouseKeyOf(CControllerConfigManager_t *self, int32 key);
int32 ControllerConfig_GetActionType(CControllerConfigManager_t *self, int32 action);
wchar *ControllerConfig_GetControllerSettingTextWithOrderNumber(CControllerConfigManager_t *self, int32 action, int32 setorder);
wchar *ControllerConfig_GetControllerSettingTextKeyBoard(CControllerConfigManager_t *self, int32 action, int32 type);
wchar *ControllerConfig_GetControllerSettingTextMouse(CControllerConfigManager_t *self, int32 action);
wchar *ControllerConfig_GetControllerSettingTextJoystick(CControllerConfigManager_t *self, int32 action);
void ControllerConfig_GetWideStringOfCommandKeysOf(CControllerConfigManager_t *self, uint16 action, wchar *text, uint16 leight);
void ControllerConfig_UpdateJoyButtonState(CControllerConfigManager_t *self, int32 padnumber);
bool ControllerConfig_GetIsActionAButtonCombo(CControllerConfigManager_t *self, int32 action);
wchar *ControllerConfig_GetButtonComboText(CControllerConfigManager_t *self, int32 action);
//- rouz edit (Claude)
//- rouz edit (Claude)
//- rouz edit (ChatGPT)
