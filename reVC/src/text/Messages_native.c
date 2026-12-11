//+ rouz edit (Claude)
// Font, controller and HUD operations for the message queues, formerly Messages.cpp
#include "common.h"
#include "RwHelper.h"
#include "Font.h"
#include "ControllerConfig.h"
#include "Hud.h"
#include "Messages_backend.h"

void Messages_BackendDefinedState(void)
{
	// Enter the original render-state operation before reading any display queue
	DefinedState();
}
bool Messages_BackendJapanese(void)
{
	// Read the native locale at each original text comparison or substitution
#ifdef MORE_LANGUAGES
	return Font_IsJapanese();
#else
	return false;
#endif
}
MessagesActionNames *Messages_BackendActionNames(void)
{
	// Borrow the full mutable action-name array
	return (MessagesActionNames *)ControllerConfig_GetActionNames();
}
void Messages_BackendCommandKeys(uint16_t action, uint16_t *output, uint16_t length)
{
	// Resolve the original captured action identifier through the native input owner
	ControllerConfig_GetWideStringOfCommandKeys(action, output, length);
}
void Messages_BackendSetBigMessage(uint16_t *message, uint16_t style)
{
	Hud_SetBigMessage(message, style);
}
void Messages_BackendSetMessage(uint16_t *message)
{
	Hud_SetMessage(message);
}
void Messages_BackendClearHud(void)
{
	// Invoke the original full HUD reset between the ordered message and pager clears
	Hud_GetRidOfAllHudMessages();
}
//- rouz edit (Claude)
