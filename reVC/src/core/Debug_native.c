//+ rouz edit (Claude)
// Font, debug-print and render-state operations for the debug display, formerly Debug.cpp
#include "common.h"
#include "Debug_backend.h"
#include "Font.h"
#include "RwHelper.h"
#include "RwHelper_backend.h"

void Debug_BackendSetPropOn(void)
{
	Font_SetPropOn();
}
void Debug_BackendSetPropOff(void)
{
	Font_SetPropOff();
}
void Debug_BackendSetBackgroundOff(void)
{
	Font_SetBackgroundOff();
}
void Debug_BackendSetCentreOff(void)
{
	Font_SetCentreOff();
}
void Debug_BackendSetRightJustifyOn(void)
{
	Font_SetRightJustifyOn();
}
void Debug_BackendSetRightJustifyOff(void)
{
	Font_SetRightJustifyOff();
}
void Debug_BackendSetJustifyOn(void)
{
	Font_SetJustifyOn();
}
void Debug_BackendSetJustifyOff(void)
{
	Font_SetJustifyOff();
}
void Debug_BackendSetBackGroundOnlyTextOff(void)
{
	Font_SetBackGroundOnlyTextOff();
}
void Debug_BackendDrawFonts(void)
{
	Font_DrawFonts();
}
void Debug_BackendSetScale(float x, float y)
{
	Font_SetScale(x, y);
}
void Debug_BackendSetRightJustifyWrap(float wrap)
{
	Font_SetRightJustifyWrap(wrap);
}
void Debug_BackendSetWrapx(float wrap)
{
	Font_SetWrapx(wrap);
}
void Debug_BackendSetFontStyle(int16_t style)
{
	Font_SetFontStyle(style);
}
void Debug_BackendColor(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
	Font_SetColor(RGBA_Make(r, g, b, a));
}
void Debug_BackendPrintString(float x, float y, uint16_t *text)
{
	Font_PrintString(x, y, text);
}
void Debug_BackendObrsPrintfString(const char *str, int16_t x, int16_t y)
{
	ObrsPrintfString(str, x, y);
}
void Debug_BackendTextureNone(void)
{
	RwHelper_HostRenderState(rwRENDERSTATETEXTURERASTER, NULL);
}
void Debug_BackendDepthTestOff(void)
{
	RwHelper_HostRenderState(rwRENDERSTATEZTESTENABLE, (void *)FALSE);
}
//- rouz edit (Claude)
