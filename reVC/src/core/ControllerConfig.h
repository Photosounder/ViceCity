//+ rouz edit (ChatGPT)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CControllerConfigManager CControllerConfigManager;
#endif // rouz edit (Claude)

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
#ifndef __cplusplus // rouz edit (Claude)
typedef struct GlfwJoyState GlfwJoyState;
#endif // rouz edit (Claude)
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

#ifdef __cplusplus
	inline void  MakeControllerActionsBlank();
	inline int32 GetJoyButtonJustDown();
	inline void  LoadSettings(int32 file);
	inline void  InitDefaultControlConfiguration();
	inline void  InitDefaultControlConfigMouse(CMouseControllerState const &availableButtons);
	inline void  InitDefaultControlConfigJoyPad(uint32 buttons);
	inline void  InitialiseControllerActionNameArray();
	inline void  UpdateJoyInConfigMenus_ButtonDown(int32 button, int32 padnumber);
	inline void  AffectControllerStateOn_ButtonDown(int32 button, eControllerType type);
	inline void  UpdateJoyInConfigMenus_ButtonUp(int32 button, int32 padnumber);
	inline void  AffectControllerStateOn_ButtonUp(int32 button, eControllerType type);
	inline void  DeleteMatchingActionInitiators(e_ControllerAction action, int32 key, eControllerType type);
#ifdef RADIO_SCROLL_TO_PREV_STATION
	inline bool  IsAnyVehicleActionAssignedToMouseKey(int32 key);
#endif
	inline e_ControllerActionType GetActionType(e_ControllerAction action);
	inline wchar *GetControllerSettingTextWithOrderNumber(e_ControllerAction action, eContSetOrder setorder);
	inline wchar *GetControllerSettingTextKeyBoard(e_ControllerAction action, eControllerType type);
	inline wchar *GetControllerSettingTextMouse(e_ControllerAction action);
	inline wchar *GetControllerSettingTextJoystick(e_ControllerAction action);
	inline void  GetWideStringOfCommandKeys(uint16 action, wchar *text, uint16 leight);
	inline void  UpdateJoyButtonState(int32 padnumber);
	inline bool  GetIsActionAButtonCombo(e_ControllerAction action);
	inline wchar *GetButtonComboText(e_ControllerAction action);
#endif
};
//- rouz edit (Claude)

#ifndef RW_GL3
VALIDATE_SIZE(CControllerConfigManager, 0x143C);
#endif

//+ rouz edit (Claude)
// C entry points into ControlsManager
#ifdef __cplusplus
extern "C" {
#endif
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
#ifdef __cplusplus
}

//+ rouz edit (Claude)
// The former member functions, forwarding to ControllerConfig.c
inline void CControllerConfigManager::MakeControllerActionsBlank() { ControllerConfig_MakeControllerActionsBlank(this); }
inline int32 CControllerConfigManager::GetJoyButtonJustDown() { return ControllerConfig_GetJoyButtonJustDown(this); }
inline void CControllerConfigManager::LoadSettings(int32 file) { ControllerConfig_LoadSettings(this, file); }
inline void CControllerConfigManager::InitDefaultControlConfiguration() { ControllerConfig_InitDefaultControlConfiguration(this); }
inline void CControllerConfigManager::InitDefaultControlConfigMouse(CMouseControllerState const &availableButtons) { ControllerConfig_InitDefaultControlConfigMouse(this, &availableButtons); }
inline void CControllerConfigManager::InitDefaultControlConfigJoyPad(uint32 buttons) { ControllerConfig_InitDefaultControlConfigJoyPad(this, buttons); }
inline void CControllerConfigManager::InitialiseControllerActionNameArray() { ControllerConfig_InitialiseControllerActionNameArray(this); }
inline void CControllerConfigManager::UpdateJoyInConfigMenus_ButtonDown(int32 button, int32 padnumber) { ControllerConfig_UpdateJoyInConfigMenus_ButtonDown(this, button, padnumber); }
inline void CControllerConfigManager::AffectControllerStateOn_ButtonDown(int32 button, eControllerType type) { ControllerConfig_AffectControllerStateOn_ButtonDown(this, button, type); }
inline void CControllerConfigManager::UpdateJoyInConfigMenus_ButtonUp(int32 button, int32 padnumber) { ControllerConfig_UpdateJoyInConfigMenus_ButtonUp(this, button, padnumber); }
inline void CControllerConfigManager::AffectControllerStateOn_ButtonUp(int32 button, eControllerType type) { ControllerConfig_AffectControllerStateOn_ButtonUp(this, button, type); }
inline void CControllerConfigManager::DeleteMatchingActionInitiators(e_ControllerAction action, int32 key, eControllerType type) { ControllerConfig_DeleteMatchingActionInitiators(this, action, key, type); }
#ifdef RADIO_SCROLL_TO_PREV_STATION
inline bool CControllerConfigManager::IsAnyVehicleActionAssignedToMouseKey(int32 key) { return ControllerConfig_IsAnyVehicleActionAssignedToMouseKeyOf(this, key); }
#endif
inline e_ControllerActionType CControllerConfigManager::GetActionType(e_ControllerAction action) { return (e_ControllerActionType)ControllerConfig_GetActionType(this, action); }
inline wchar *CControllerConfigManager::GetControllerSettingTextWithOrderNumber(e_ControllerAction action, eContSetOrder setorder) { return ControllerConfig_GetControllerSettingTextWithOrderNumber(this, action, setorder); }
inline wchar *CControllerConfigManager::GetControllerSettingTextKeyBoard(e_ControllerAction action, eControllerType type) { return ControllerConfig_GetControllerSettingTextKeyBoard(this, action, type); }
inline wchar *CControllerConfigManager::GetControllerSettingTextMouse(e_ControllerAction action) { return ControllerConfig_GetControllerSettingTextMouse(this, action); }
inline wchar *CControllerConfigManager::GetControllerSettingTextJoystick(e_ControllerAction action) { return ControllerConfig_GetControllerSettingTextJoystick(this, action); }
inline void CControllerConfigManager::GetWideStringOfCommandKeys(uint16 action, wchar *text, uint16 leight) { ControllerConfig_GetWideStringOfCommandKeysOf(this, action, text, leight); }
inline void CControllerConfigManager::UpdateJoyButtonState(int32 padnumber) { ControllerConfig_UpdateJoyButtonState(this, padnumber); }
inline bool CControllerConfigManager::GetIsActionAButtonCombo(e_ControllerAction action) { return ControllerConfig_GetIsActionAButtonCombo(this, action); }
inline wchar *CControllerConfigManager::GetButtonComboText(e_ControllerAction action) { return ControllerConfig_GetButtonComboText(this, action); }
//- rouz edit (Claude)
#endif
//- rouz edit (Claude)
//- rouz edit (ChatGPT)
