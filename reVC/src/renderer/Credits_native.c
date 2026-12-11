//+ rouz edit (Claude)
// Menu, pad, text, font and camera operations for the credits, formerly Credits.cpp
#include "common.h"
#include "Credits_backend.h"
#include "TextLanguages.h"
#include "Font.h"
#include "Frontend.h"
#include "RwHelper.h"
#include "Camera.h"
#include "Text.h"
#include "Pad.h"

bool Credits_BackendMenuActive(void)
{
	return Frontend_GetMenuActive();
}
bool Credits_BackendFrench(void)
{
	return Frontend_GetPrefsLanguage() == TEXT_LANGUAGE_FRENCH;
}
bool Credits_BackendItalian(void)
{
	return Frontend_GetPrefsLanguage() == TEXT_LANGUAGE_ITALIAN;
}
bool Credits_BackendSpanish(void)
{
	return Frontend_GetPrefsLanguage() == TEXT_LANGUAGE_SPANISH;
}
void Credits_BackendUpdatePads(void)
{
	Pad_UpdatePads();
}
bool Credits_BackendCrossJustDown(void)
{
	return Pad_GetCrossJustDown(Pad_GetPad(0));
}
void Credits_BackendDefinedState(void)
{
	DefinedState();
}
uint16_t *Credits_BackendText(const char *key)
{
	return Text_Get(&TheText, key);
}
float Credits_BackendScreenWidth(void)
{
	return SCREEN_WIDTH;
}
float Credits_BackendScreenHeight(void)
{
	return SCREEN_HEIGHT;
}
void Credits_BackendFontScale(float x, float y)
{
	Font_SetScale(x, y);
}
void Credits_BackendFontColor(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
	Font_SetColor(RGBA_Make(r, g, b, a));
}
void Credits_BackendPrintString(float x, float y, uint16_t *text)
{
	Font_PrintString(x, y, text);
}
void Credits_BackendFontCentreSize(float value)
{
	Font_SetCentreSize(value);
}
void Credits_BackendFontStyle(int16_t style)
{
	Font_SetFontStyle(style);
}
void Credits_BackendDrawFonts(void)
{
	Font_DrawFonts();
}
bool Credits_BackendCutsceneBorders(void)
{
#ifdef CUTSCENE_BORDERS_SWITCH
	return Frontend_GetPrefsCutsceneBorders();
#else
	return true;
#endif
}
bool Credits_BackendWidescreen(void)
{
	return Camera_GetWideScreenOn();
}
void Credits_BackendDrawBorders(void)
{
	Camera_DrawBordersForWideScreen();
}
void Credits_BackendFontJustifyOff(void)
{
	Font_SetJustifyOff();
}
void Credits_BackendFontBackgroundOff(void)
{
	Font_SetBackgroundOff();
}
void Credits_BackendFontCentreOn(void)
{
	Font_SetCentreOn();
}
void Credits_BackendFontPropOn(void)
{
	Font_SetPropOn();
}
//- rouz edit (Claude)
