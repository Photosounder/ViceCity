//+ rouz edit (Claude)
// Font and second-pad operations for the variable console, formerly VarConsole.cpp
#include "common.h"
#include "VarConsole_backend.h"
#include "Font.h"
#include "FontText.h"
#include "Pad.h"
void VarConsole_BackendColor(uint8_t r,uint8_t g,uint8_t b,uint8_t a)
{
	Font_SetColor(RGBA_Make(r,g,b,a));
}
void VarConsole_BackendStyle(void)
{
	Font_SetFontStyle(FONT_STANDARD);
}
void VarConsole_BackendScale(float x,float y)
{
	Font_SetScale(x,y);
}
float VarConsole_BackendScaleX(float value)
{
	return SCREEN_SCALE_X(value);
}
float VarConsole_BackendScaleY(float value)
{
	return SCREEN_SCALE_Y(value);
}
void VarConsole_BackendShadowPosition(int16_t position)
{
	Font_SetDropShadowPosition(position);
}
void VarConsole_BackendShadowColor(uint8_t r,uint8_t g,uint8_t b,uint8_t a)
{
	Font_SetDropColor(RGBA_Make(r,g,b,a));
}
void VarConsole_BackendProp(void)
{
	Font_SetPropOn();
}
void VarConsole_BackendWrap(float x)
{
	Font_SetWrapx(x);
}
void VarConsole_BackendRightWrap(float x)
{
	Font_SetRightJustifyWrap(x);
}
void VarConsole_BackendUnicode(const char *source,uint16_t *target)
{
	AsciiToUnicode(source,target);
}
void VarConsole_BackendRightOn(void)
{
	Font_SetRightJustifyOn();
}
void VarConsole_BackendRightOff(void)
{
	Font_SetRightJustifyOff();
}
void VarConsole_BackendPrint(float x,float y,uint16_t *text)
{
	Font_PrintString(x,y,text);
}
void VarConsole_BackendBackgroundOn(void)
{
	Font_SetBackgroundOn();
}
void VarConsole_BackendBackgroundOff(void)
{
	Font_SetBackgroundOff();
}
void VarConsole_BackendBackgroundColor(uint8_t r,uint8_t g,uint8_t b,uint8_t a)
{
	Font_SetBackgroundColor(RGBA_Make(r,g,b,a));
}
bool VarConsole_BackendDPadDownJustDown(void)
{
	return Pad_GetDPadDownJustDown(Pad_GetPad(1));
}
bool VarConsole_BackendAnaloguePadDown(void)
{
	return Pad_GetAnaloguePadDown(Pad_GetPad(1));
}
bool VarConsole_BackendDPadUpJustDown(void)
{
	return Pad_GetDPadUpJustDown(Pad_GetPad(1));
}
bool VarConsole_BackendAnaloguePadUp(void)
{
	return Pad_GetAnaloguePadUp(Pad_GetPad(1));
}
bool VarConsole_BackendSquare(void)
{
	return Pad_GetSquare(Pad_GetPad(1));
}
bool VarConsole_BackendTriangle(void)
{
	return Pad_GetTriangle(Pad_GetPad(1));
}
bool VarConsole_BackendDPadLeftJustDown(void)
{
	return Pad_GetDPadLeftJustDown(Pad_GetPad(1));
}
bool VarConsole_BackendAnaloguePadLeft(void)
{
	return Pad_GetAnaloguePadLeft(Pad_GetPad(1));
}
bool VarConsole_BackendDPadRightJustDown(void)
{
	return Pad_GetDPadRightJustDown(Pad_GetPad(1));
}
bool VarConsole_BackendAnaloguePadRight(void)
{
	return Pad_GetAnaloguePadRight(Pad_GetPad(1));
}
bool VarConsole_BackendLeftShoulder2JustDown(void)
{
	return Pad_GetLeftShoulder2JustDown(Pad_GetPad(1));
}
bool VarConsole_BackendRightShoulder2JustDown(void)
{
	return Pad_GetRightShoulder2JustDown(Pad_GetPad(1));
}
bool VarConsole_BackendRightShoulder1JustDown(void)
{
	return Pad_GetRightShoulder1JustDown(Pad_GetPad(1));
}
bool VarConsole_BackendLeftShoulder1JustDown(void)
{
	return Pad_GetLeftShoulder1JustDown(Pad_GetPad(1));
}
//- rouz edit (Claude)
