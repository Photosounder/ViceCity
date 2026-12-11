//+ rouz edit (Claude)
// Keyboard and pad events of the skeleton, in C
#include "common.h"
#include "Pad.h"
#include "ControllerConfig.h"
#include "InputState.h"
#include "Camera.h"
#include "CameraModes.h"

#include "rwcore.h"
#include "skeleton.h"
#include "events.h"

static void InputEvents_AddCheat(void *context, int32_t character)
{
	// Preserve the original pad cheat input call
	Pad_AddToPCCheatString((CPad *)context, (char)character);
}

static RsEventStatus
HandleKeyDown(RsKeyStatus *keyStatus)
{
	CPad *pad0 = Pad_GetPad(0);
	CPad *pad1 = Pad_GetPad(1);

	RwInt32 c = keyStatus->keyCharCode;

	if ( c != rsNULL )
	{
		Input_HandleKeyDown(c, InputEvents_AddCheat, pad0);

		if ( Input_mapPadOneToPadTwo )
			Input_MapPadKeyDown(Pad_GetPCTempKeyState(pad1), c);
	}

	return rsEVENTPROCESSED;
}

static RsEventStatus
HandleKeyUp(RsKeyStatus *keyStatus)
{
	CPad *pad1 = Pad_GetPad(1);

	RwInt32 c = keyStatus->keyCharCode;

	if ( c != rsNULL )
	{
		Input_HandleKeyUp(c);

		if ( Input_mapPadOneToPadTwo )
			Input_MapPadKeyUp(Pad_GetPCTempKeyState(pad1), c);
	}

	return rsEVENTPROCESSED;
}

static RsEventStatus
KeyboardHandler(RsEvent event, void *param)
{
	switch( event )
	{
		case rsKEYDOWN:
			return HandleKeyDown((RsKeyStatus *)param);

		case rsKEYUP:
			return HandleKeyUp((RsKeyStatus *)param);

		default:
			return rsEVENTNOTPROCESSED;
	}
}

static RsEventStatus
HandlePadButtonDown(RsPadButtonStatus *padButtonStatus)
{
	bool bPadTwo = false;
	int32 padNumber = padButtonStatus->padID;

	if ( Input_mapPadOneToPadTwo )
		padNumber = 1;

	if ( padNumber == 1 )
		bPadTwo = true;

	Input_DispatchPadButtons(padNumber, bPadTwo, false, false, ControllerConfig_GetButtonStates());

	return rsEVENTPROCESSED;
}

static RsEventStatus
HandlePadButtonUp(RsPadButtonStatus *padButtonStatus)
{
	bool bPadTwo = false;
	bool bCam = false;
	int16 mode;
	int32 padNumber = padButtonStatus->padID;

	if ( Input_mapPadOneToPadTwo )
		padNumber = 1;

	if ( padNumber == 1 )
		bPadTwo = true;

	// Fly-by and fixed cameras take pad releases as camera input
	mode = Camera_GetActiveCamMode();
	if ( mode == CAMERA_MODE_FLYBY || mode == CAMERA_MODE_FIXED )
		bCam = true;

	Input_DispatchPadButtons(padNumber, bPadTwo, bCam, true, ControllerConfig_GetButtonStates());

	return rsEVENTPROCESSED;
}

static RsEventStatus
PadHandler(RsEvent event, void *param)
{
	switch( event )
	{
		case rsPADBUTTONDOWN:
			return HandlePadButtonDown((RsPadButtonStatus *)param);

		case rsPADBUTTONUP:
			return HandlePadButtonUp((RsPadButtonStatus *)param);

		default:
			return rsEVENTNOTPROCESSED;
	}
}

RwBool
AttachInputDevices(void)
{
#ifndef IGNORE_MOUSE_KEYBOARD
	RsInputDeviceAttach(rsKEYBOARD, KeyboardHandler);
#endif

	RsInputDeviceAttach(rsPAD, PadHandler);

	return TRUE;
}
//- rouz edit (Claude)
