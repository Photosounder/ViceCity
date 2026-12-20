//+ rouz edit (ChatGPT)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CPad CPad;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CControllerState CControllerState;
#endif // rouz edit (Claude)
#include "InputState.h"

enum {
	PLAYERCONTROL_ENABLED = 0,
	PLAYERCONTROL_CAMERA = 1,
	PLAYERCONTROL_UNK2 = 2,
	PLAYERCONTROL_GARAGE = 4,
	PLAYERCONTROL_UNK8 = 8,
	PLAYERCONTROL_UNK10 = 16,
	PLAYERCONTROL_PLAYERINFO = 32,
	PLAYERCONTROL_PHONE = 64,
	PLAYERCONTROL_CUTSCENE = 128,
	PLAYERCONTROL_SHORTCUT_TAXI = 256,
};


VALIDATE_SIZE(CControllerState, 0x2A);



VALIDATE_SIZE(CMouseControllerState, 0x10);



VALIDATE_SIZE(CMousePointerStateHelper, 0x2);






VALIDATE_SIZE(CKeyboardState, 0x270);

enum
{
	// taken from miss2
	PAD1 = 0,
	PAD2,
	
	MAX_PADS
};

//+ rouz edit (Claude)
// The sizes of the pad histories
enum { PAD_HORNHISTORY_SIZE = 5, PAD_DRUNK_STEERING_BUFFER_SIZE = 10 };

// The pad data, shared by the C struct and the C++ class (the fields straight out of my IDB)
#define CPAD_FIELDS \
	CControllerState NewState; \
	CControllerState OldState; \
	int16 SteeringLeftRightBuffer[PAD_DRUNK_STEERING_BUFFER_SIZE]; \
	int32 DrunkDrivingBufferUsed; \
	CControllerState PCTempKeyState; \
	CControllerState PCTempJoyState; \
	CControllerState PCTempMouseState; \
	int16 Phase; \
	int16 Mode; \
	int16 ShakeDur; \
	uint16 DisablePlayerControls; \
	uint8 ShakeFreq; \
	bool bHornHistory[PAD_HORNHISTORY_SIZE]; \
	uint8 iCurrHornHistory; \
	int8 JustOutOfFrontend; \
	int8 bApplyBrakes; \
	char CheatString[12]; \
	int32 LastTimeTouched; \
	int32 AverageWeapon; \
	int32 AverageEntries;

#ifdef __cplusplus
class CPad;
#endif

// C entry points into CPad, in Pad.c
#ifdef __cplusplus
extern "C" {
#endif
#ifdef GTA_PS2_STUFF
void Pad_Initialise(void);
#endif
void Pad_Clear(CPad *pad, bool bResetPlayerControls);
void Pad_UpdateMouse(CPad *pad);
void Pad_StartShake(CPad *pad, int16 nDur, uint8 nFreq);
void Pad_StartShakeDistance(CPad *pad, int16 nDur, uint8 nFreq, float fX, float fY, float fz);
void Pad_StartShakeTrain(CPad *pad, float fX, float fY);
#ifdef GTA_PS2_STUFF
void Pad_AddToCheatString(CPad *pad, char c);
#endif
void Pad_AddToPCCheatString(CPad *pad, char c);
void Pad_UpdatePads(void);
void Pad_ProcessPCSpecificStuff(CPad *pad);
void Pad_Update(CPad *pad, int16 padNum);
void Pad_DoCheats(void);
void Pad_DoCheatsPad(CPad *pad, int16 unk);
void Pad_StopPadsShaking(void);
void Pad_StopShaking(CPad *pad, int16 padNum);
CPad *Pad_GetPad(int32 padNum);
int16 Pad_GetSteeringLeftRight(CPad *pad);
int16 Pad_GetSteeringUpDown(CPad *pad);
int16 Pad_GetCarGunUpDown(CPad *pad);
int16 Pad_GetCarGunLeftRight(CPad *pad);
int16 Pad_GetPedWalkLeftRight(CPad *pad);
int16 Pad_GetPedWalkUpDown(CPad *pad);
int16 Pad_GetAnalogueUpDown(CPad *pad);
int16 Pad_GetAnalogueLeftRight(CPad *pad);
bool Pad_GetLookLeft(CPad *pad);
bool Pad_GetLookRight(CPad *pad);
bool Pad_GetLookBehindForCar(CPad *pad);
bool Pad_GetLookBehindForPed(CPad *pad);
bool Pad_GetHorn(CPad *pad);
bool Pad_HornJustDown(CPad *pad);
bool Pad_GetCarGunFired(CPad *pad);
bool Pad_CarGunJustDown(CPad *pad);
int16 Pad_GetHandBrake(CPad *pad);
int16 Pad_GetBrake(CPad *pad);
bool Pad_GetExitVehicle(CPad *pad);
bool Pad_ExitVehicleJustDown(CPad *pad);
int32 Pad_GetWeapon(CPad *pad);
bool Pad_WeaponJustDown(CPad *pad);
int16 Pad_GetAccelerate(CPad *pad);
bool Pad_CycleCameraModeJustDown(CPad *pad);
bool Pad_CycleCameraModeUpJustDown(CPad *pad);
bool Pad_CycleCameraModeDownJustDown(CPad *pad);
bool Pad_ChangeStationJustDown(CPad *pad);
bool Pad_CycleWeaponLeftJustDown(CPad *pad);
bool Pad_CycleWeaponRightJustDown(CPad *pad);
bool Pad_GetTarget(CPad *pad);
bool Pad_TargetJustDown(CPad *pad);
bool Pad_DuckJustDown(CPad *pad);
bool Pad_CollectPickupJustDown(CPad *pad);
bool Pad_JumpJustDown(CPad *pad);
bool Pad_GetSprint(CPad *pad);
bool Pad_ShiftTargetLeftJustDown(CPad *pad);
bool Pad_ShiftTargetRightJustDown(CPad *pad);
bool Pad_GetAnaloguePadUp(CPad *pad);
bool Pad_GetAnaloguePadDown(CPad *pad);
bool Pad_GetAnaloguePadLeft(CPad *pad);
bool Pad_GetAnaloguePadRight(CPad *pad);
bool Pad_GetAnaloguePadLeftJustUp(CPad *pad);
bool Pad_GetAnaloguePadRightJustUp(CPad *pad);
bool Pad_ForceCameraBehindPlayer(CPad *pad);
bool Pad_SniperZoomIn(CPad *pad);
bool Pad_SniperZoomOut(CPad *pad);
int16 Pad_SniperModeLookLeftRight(CPad *pad);
int16 Pad_SniperModeLookUpDown(CPad *pad);
int16 Pad_LookAroundLeftRight(CPad *pad);
int16 Pad_LookAroundUpDown(CPad *pad);
void Pad_ResetAverageWeapon(CPad *pad);
void Pad_FixPadsAfterSave(void);
void Pad_PrintErrorMessage(void);
void Pad_ResetCheats(void);
char *Pad_EditString(char *pStr, int32 nSize);
int32 *Pad_EditCodesForControls(int32 *pRsKeys, int32 nSize);
#ifdef XINPUT
void Pad_AffectFromXinput(CPad *pad, uint32 padNum);
#endif
#ifdef XINPUT
extern int Pad_XInputJoy1, Pad_XInputJoy2;
#endif
#ifdef __cplusplus
}
#endif

// The trivial pad getters, defined after the struct
static inline void Pad_SetDrunkInputDelay(CPad *pad, int32 delay);
static inline bool Pad_GetTriangleJustDown(CPad *pad);
static inline bool Pad_GetCircleJustDown(CPad *pad);
static inline bool Pad_GetCrossJustDown(CPad *pad);
static inline bool Pad_GetSquareJustDown(CPad *pad);
static inline bool Pad_GetDPadUpJustDown(CPad *pad);
static inline bool Pad_GetDPadDownJustDown(CPad *pad);
static inline bool Pad_GetDPadLeftJustDown(CPad *pad);
static inline bool Pad_GetDPadRightJustDown(CPad *pad);
static inline bool Pad_GetLeftShoulder1JustDown(CPad *pad);
static inline bool Pad_GetLeftShoulder2JustDown(CPad *pad);
static inline bool Pad_GetRightShoulder1JustDown(CPad *pad);
static inline bool Pad_GetRightShoulder2JustDown(CPad *pad);
static inline bool Pad_GetLeftShockJustDown(CPad *pad);
static inline bool Pad_GetRightShockJustDown(CPad *pad);
static inline bool Pad_GetStartJustDown(CPad *pad);
static inline bool Pad_GetSelectJustDown(CPad *pad);
static inline bool Pad_GetLeftStickXJustDown(CPad *pad);
static inline bool Pad_GetLeftStickYJustDown(CPad *pad);
static inline bool Pad_GetTriangleJustUp(CPad *pad);
static inline bool Pad_GetCircleJustUp(CPad *pad);
static inline bool Pad_GetCrossJustUp(CPad *pad);
static inline bool Pad_GetSquareJustUp(CPad *pad);
static inline bool Pad_GetDPadUpJustUp(CPad *pad);
static inline bool Pad_GetDPadDownJustUp(CPad *pad);
static inline bool Pad_GetDPadLeftJustUp(CPad *pad);
static inline bool Pad_GetDPadRightJustUp(CPad *pad);
static inline bool Pad_GetTriangle(CPad *pad);
static inline bool Pad_GetCircle(CPad *pad);
static inline bool Pad_GetCross(CPad *pad);
static inline bool Pad_GetSquare(CPad *pad);
static inline bool Pad_GetDPadUp(CPad *pad);
static inline bool Pad_GetDPadDown(CPad *pad);
static inline bool Pad_GetDPadLeft(CPad *pad);
static inline bool Pad_GetDPadRight(CPad *pad);
static inline bool Pad_GetLeftShoulder1(CPad *pad);
static inline bool Pad_GetLeftShoulder2(CPad *pad);
static inline bool Pad_GetRightShoulder1(CPad *pad);
static inline bool Pad_GetRightShoulder2(CPad *pad);
static inline bool Pad_GetStart(CPad *pad);
static inline bool Pad_GetSelect(CPad *pad);
static inline int16 Pad_GetLeftStickX(CPad *pad);
static inline int16 Pad_GetLeftStickY(CPad *pad);
static inline int16 Pad_GetRightStickX(CPad *pad);
static inline int16 Pad_GetRightStickY(CPad *pad);
static inline bool Pad_ArePlayerControlsDisabled(CPad *pad);
static inline void Pad_SetDisablePlayerControls(CPad *pad, uint16 who);
static inline void Pad_SetEnablePlayerControls(CPad *pad, uint16 who);
static inline bool Pad_IsPlayerControlsDisabledBy(CPad *pad, uint16 who);
static inline int16 Pad_GetMode(CPad *pad);
static inline void Pad_SetMode(CPad *pad, int16 mode);
static inline bool Pad_IsNoOrObsolete(void);
static inline void Pad_SetDisablePlayerControlsRaw(CPad *pad, uint16 value);
static inline CControllerState *Pad_GetPCTempKeyState(CPad *pad);
static inline CControllerState *Pad_GetPCTempJoyState(CPad *pad);
static inline CControllerState *Pad_GetPCTempMouseState(CPad *pad);
static inline CControllerState *Pad_GetNewState(CPad *pad);
static inline int16 *Pad_GetModePtr(CPad *pad);
static inline void Pad_GetNewStickStates(CPad *pad, int32 *leftX, int32 *leftY, int32 *rightX, int32 *rightY);
static inline int32 Pad_GetDrunkSteeringBufferSize(void);
static inline int32 Pad_GetLastTimeTouched(CPad *pad);
static inline void Pad_SetApplyBrakes(int32 pad, bool brakes);
//- rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude)
class CPad
{
public:
	enum
	{
		HORNHISTORY_SIZE = PAD_HORNHISTORY_SIZE, // rouz edit (Claude)
		DRUNK_STEERING_BUFFER_SIZE = PAD_DRUNK_STEERING_BUFFER_SIZE, // rouz edit (Claude)
	};
	CPAD_FIELDS // rouz edit (Claude)

	CPad() { }
	~CPad() { }
#ifdef XINPUT
	static int &XInputJoy1; // rouz edit (Claude): refers to Pad_XInputJoy1, defined in re3.cpp
	static int &XInputJoy2; // rouz edit (Claude): refers to Pad_XInputJoy2, defined in re3.cpp
#endif

	//+ rouz edit (Claude)
	// The members forward to the Pad_ C functions
#ifdef GTA_PS2_STUFF
	static void Initialise(void) { Pad_Initialise(); }
#endif
	void Clear(bool bResetPlayerControls) { Pad_Clear(this, bResetPlayerControls); }
	void UpdateMouse(void) { Pad_UpdateMouse(this); }
	void StartShake(int16 nDur, uint8 nFreq) { Pad_StartShake(this, nDur, nFreq); }
	void StartShake_Distance(int16 nDur, uint8 nFreq, float fX, float fY, float fz) { Pad_StartShakeDistance(this, nDur, nFreq, fX, fY, fz); }
	void StartShake_Train(float fX, float fY) { Pad_StartShakeTrain(this, fX, fY); }
#ifdef GTA_PS2_STUFF
	void AddToCheatString(char c) { Pad_AddToCheatString(this, c); }
#endif
	void AddToPCCheatString(char c) { Pad_AddToPCCheatString(this, c); }
	static void UpdatePads(void) { Pad_UpdatePads(); }
	void ProcessPCSpecificStuff(void) { Pad_ProcessPCSpecificStuff(this); }
	void Update(int16 pad) { Pad_Update(this, pad); }
	static void DoCheats(void) { Pad_DoCheats(); }
	void DoCheats(int16 unk) { Pad_DoCheatsPad(this, unk); }
	static void StopPadsShaking(void) { Pad_StopPadsShaking(); }
	void StopShaking(int16 pad) { Pad_StopShaking(this, pad); }
	static CPad * GetPad(int32 pad) { return Pad_GetPad(pad); }
	int16 GetSteeringLeftRight(void) { return Pad_GetSteeringLeftRight(this); }
	int16 GetSteeringUpDown(void) { return Pad_GetSteeringUpDown(this); }
	int16 GetCarGunUpDown(void) { return Pad_GetCarGunUpDown(this); }
	int16 GetCarGunLeftRight(void) { return Pad_GetCarGunLeftRight(this); }
	int16 GetPedWalkLeftRight(void) { return Pad_GetPedWalkLeftRight(this); }
	int16 GetPedWalkUpDown(void) { return Pad_GetPedWalkUpDown(this); }
	int16 GetAnalogueUpDown(void) { return Pad_GetAnalogueUpDown(this); }
	int16 GetAnalogueLeftRight(void) { return Pad_GetAnalogueLeftRight(this); }
	bool GetLookLeft(void) { return Pad_GetLookLeft(this); }
	bool GetLookRight(void) { return Pad_GetLookRight(this); }
	bool GetLookBehindForCar(void) { return Pad_GetLookBehindForCar(this); }
	bool GetLookBehindForPed(void) { return Pad_GetLookBehindForPed(this); }
	bool GetHorn(void) { return Pad_GetHorn(this); }
	bool HornJustDown(void) { return Pad_HornJustDown(this); }
	bool GetCarGunFired(void) { return Pad_GetCarGunFired(this); }
	bool CarGunJustDown(void) { return Pad_CarGunJustDown(this); }
	int16 GetHandBrake(void) { return Pad_GetHandBrake(this); }
	int16 GetBrake(void) { return Pad_GetBrake(this); }
	bool GetExitVehicle(void) { return Pad_GetExitVehicle(this); }
	bool ExitVehicleJustDown(void) { return Pad_ExitVehicleJustDown(this); }
	int32 GetWeapon(void) { return Pad_GetWeapon(this); }
	bool WeaponJustDown(void) { return Pad_WeaponJustDown(this); }
	int16 GetAccelerate(void) { return Pad_GetAccelerate(this); }
	bool CycleCameraModeJustDown(void) { return Pad_CycleCameraModeJustDown(this); }
	bool CycleCameraModeUpJustDown(void) { return Pad_CycleCameraModeUpJustDown(this); }
	bool CycleCameraModeDownJustDown(void) { return Pad_CycleCameraModeDownJustDown(this); }
	bool ChangeStationJustDown(void) { return Pad_ChangeStationJustDown(this); }
	bool CycleWeaponLeftJustDown(void) { return Pad_CycleWeaponLeftJustDown(this); }
	bool CycleWeaponRightJustDown(void) { return Pad_CycleWeaponRightJustDown(this); }
	bool GetTarget(void) { return Pad_GetTarget(this); }
	bool TargetJustDown(void) { return Pad_TargetJustDown(this); }
	bool DuckJustDown(void) { return Pad_DuckJustDown(this); }
	bool CollectPickupJustDown(void) { return Pad_CollectPickupJustDown(this); }
	bool JumpJustDown(void) { return Pad_JumpJustDown(this); }
	bool GetSprint(void) { return Pad_GetSprint(this); }
	bool ShiftTargetLeftJustDown(void) { return Pad_ShiftTargetLeftJustDown(this); }
	bool ShiftTargetRightJustDown(void) { return Pad_ShiftTargetRightJustDown(this); }
	bool GetAnaloguePadUp(void) { return Pad_GetAnaloguePadUp(this); }
	bool GetAnaloguePadDown(void) { return Pad_GetAnaloguePadDown(this); }
	bool GetAnaloguePadLeft(void) { return Pad_GetAnaloguePadLeft(this); }
	bool GetAnaloguePadRight(void) { return Pad_GetAnaloguePadRight(this); }
	bool GetAnaloguePadLeftJustUp(void) { return Pad_GetAnaloguePadLeftJustUp(this); }
	bool GetAnaloguePadRightJustUp(void) { return Pad_GetAnaloguePadRightJustUp(this); }
	bool ForceCameraBehindPlayer(void) { return Pad_ForceCameraBehindPlayer(this); }
	bool SniperZoomIn(void) { return Pad_SniperZoomIn(this); }
	bool SniperZoomOut(void) { return Pad_SniperZoomOut(this); }
	int16 SniperModeLookLeftRight(void) { return Pad_SniperModeLookLeftRight(this); }
	int16 SniperModeLookUpDown(void) { return Pad_SniperModeLookUpDown(this); }
	int16 LookAroundLeftRight(void) { return Pad_LookAroundLeftRight(this); }
	int16 LookAroundUpDown(void) { return Pad_LookAroundUpDown(this); }
	void ResetAverageWeapon(void) { Pad_ResetAverageWeapon(this); }
	static void FixPadsAfterSave(void) { Pad_FixPadsAfterSave(); }
	static void PrintErrorMessage(void) { Pad_PrintErrorMessage(); }
	static void ResetCheats(void) { Pad_ResetCheats(); }
	static char * EditString(char *pStr, int32 nSize) { return Pad_EditString(pStr, nSize); }
	static int32 * EditCodesForControls(int32 *pRsKeys, int32 nSize) { return Pad_EditCodesForControls(pRsKeys, nSize); }
	void SetDrunkInputDelay(int32 delay) { Pad_SetDrunkInputDelay(this, delay); }
#ifdef XINPUT
	void AffectFromXinput(uint32 pad) { Pad_AffectFromXinput(this, pad); }
#endif
	bool GetTriangleJustDown(void) { return Pad_GetTriangleJustDown(this); }
	bool GetCircleJustDown(void) { return Pad_GetCircleJustDown(this); }
	bool GetCrossJustDown(void) { return Pad_GetCrossJustDown(this); }
	bool GetSquareJustDown(void) { return Pad_GetSquareJustDown(this); }
	bool GetDPadUpJustDown(void) { return Pad_GetDPadUpJustDown(this); }
	bool GetDPadDownJustDown(void) { return Pad_GetDPadDownJustDown(this); }
	bool GetDPadLeftJustDown(void) { return Pad_GetDPadLeftJustDown(this); }
	bool GetDPadRightJustDown(void) { return Pad_GetDPadRightJustDown(this); }
	bool GetLeftShoulder1JustDown(void) { return Pad_GetLeftShoulder1JustDown(this); }
	bool GetLeftShoulder2JustDown(void) { return Pad_GetLeftShoulder2JustDown(this); }
	bool GetRightShoulder1JustDown(void) { return Pad_GetRightShoulder1JustDown(this); }
	bool GetRightShoulder2JustDown(void) { return Pad_GetRightShoulder2JustDown(this); }
	bool GetLeftShockJustDown(void) { return Pad_GetLeftShockJustDown(this); }
	bool GetRightShockJustDown(void) { return Pad_GetRightShockJustDown(this); }
	bool GetStartJustDown(void) { return Pad_GetStartJustDown(this); }
	bool GetSelectJustDown(void) { return Pad_GetSelectJustDown(this); }
	bool GetLeftStickXJustDown(void) { return Pad_GetLeftStickXJustDown(this); }
	bool GetLeftStickYJustDown(void) { return Pad_GetLeftStickYJustDown(this); }
	bool GetTriangleJustUp(void) { return Pad_GetTriangleJustUp(this); }
	bool GetCircleJustUp(void) { return Pad_GetCircleJustUp(this); }
	bool GetCrossJustUp(void) { return Pad_GetCrossJustUp(this); }
	bool GetSquareJustUp(void) { return Pad_GetSquareJustUp(this); }
	bool GetDPadUpJustUp(void) { return Pad_GetDPadUpJustUp(this); }
	bool GetDPadDownJustUp(void) { return Pad_GetDPadDownJustUp(this); }
	bool GetDPadLeftJustUp(void) { return Pad_GetDPadLeftJustUp(this); }
	bool GetDPadRightJustUp(void) { return Pad_GetDPadRightJustUp(this); }
	bool GetTriangle(void) { return Pad_GetTriangle(this); }
	bool GetCircle(void) { return Pad_GetCircle(this); }
	bool GetCross(void) { return Pad_GetCross(this); }
	bool GetSquare(void) { return Pad_GetSquare(this); }
	bool GetDPadUp(void) { return Pad_GetDPadUp(this); }
	bool GetDPadDown(void) { return Pad_GetDPadDown(this); }
	bool GetDPadLeft(void) { return Pad_GetDPadLeft(this); }
	bool GetDPadRight(void) { return Pad_GetDPadRight(this); }
	bool GetLeftShoulder1(void) { return Pad_GetLeftShoulder1(this); }
	bool GetLeftShoulder2(void) { return Pad_GetLeftShoulder2(this); }
	bool GetRightShoulder1(void) { return Pad_GetRightShoulder1(this); }
	bool GetRightShoulder2(void) { return Pad_GetRightShoulder2(this); }
	bool GetStart(void) { return Pad_GetStart(this); }
	bool GetSelect(void) { return Pad_GetSelect(this); }
	int16 GetLeftStickX(void) { return Pad_GetLeftStickX(this); }
	int16 GetLeftStickY(void) { return Pad_GetLeftStickY(this); }
	int16 GetRightStickX(void) { return Pad_GetRightStickX(this); }
	int16 GetRightStickY(void) { return Pad_GetRightStickY(this); }
	bool ArePlayerControlsDisabled(void) { return Pad_ArePlayerControlsDisabled(this); }
	void SetDisablePlayerControls(uint16 who) { Pad_SetDisablePlayerControls(this, who); }
	void SetEnablePlayerControls(uint16 who) { Pad_SetEnablePlayerControls(this, who); }
	bool IsPlayerControlsDisabledBy(uint16 who) { return Pad_IsPlayerControlsDisabledBy(this, who); }
	int16 GetMode(void) { return Pad_GetMode(this); }
	void SetMode(int16 mode) { Pad_SetMode(this, mode); }
	static bool IsNoOrObsolete(void) { return Pad_IsNoOrObsolete(); }
	//- rouz edit (Claude)
};
//+ rouz edit (Claude)
#else
struct CPad { CPAD_FIELDS };
#endif
//- rouz edit (Claude)

VALIDATE_SIZE(CPad, 0xFC);
//+ rouz edit (Claude)
#ifdef __cplusplus
extern "C" {
#endif
extern CPad Pads[MAX_PADS];
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
//- rouz edit (ChatGPT)

//+ rouz edit (Claude)
// The trivial pad getters
static inline void Pad_SetDrunkInputDelay(CPad *pad, int32 delay) { pad->DrunkDrivingBufferUsed = delay; }
static inline bool Pad_GetTriangleJustDown(CPad *pad) { return !!(pad->NewState.Triangle && !pad->OldState.Triangle); }
static inline bool Pad_GetCircleJustDown(CPad *pad) { return !!(pad->NewState.Circle && !pad->OldState.Circle); }
static inline bool Pad_GetCrossJustDown(CPad *pad) { return !!(pad->NewState.Cross && !pad->OldState.Cross); }
static inline bool Pad_GetSquareJustDown(CPad *pad) { return !!(pad->NewState.Square && !pad->OldState.Square); }
static inline bool Pad_GetDPadUpJustDown(CPad *pad) { return !!(pad->NewState.DPadUp && !pad->OldState.DPadUp); }
static inline bool Pad_GetDPadDownJustDown(CPad *pad) { return !!(pad->NewState.DPadDown && !pad->OldState.DPadDown); }
static inline bool Pad_GetDPadLeftJustDown(CPad *pad) { return !!(pad->NewState.DPadLeft && !pad->OldState.DPadLeft); }
static inline bool Pad_GetDPadRightJustDown(CPad *pad) { return !!(pad->NewState.DPadRight && !pad->OldState.DPadRight); }
static inline bool Pad_GetLeftShoulder1JustDown(CPad *pad) { return !!(pad->NewState.LeftShoulder1 && !pad->OldState.LeftShoulder1); }
static inline bool Pad_GetLeftShoulder2JustDown(CPad *pad) { return !!(pad->NewState.LeftShoulder2 && !pad->OldState.LeftShoulder2); }
static inline bool Pad_GetRightShoulder1JustDown(CPad *pad) { return !!(pad->NewState.RightShoulder1 && !pad->OldState.RightShoulder1); }
static inline bool Pad_GetRightShoulder2JustDown(CPad *pad) { return !!(pad->NewState.RightShoulder2 && !pad->OldState.RightShoulder2); }
static inline bool Pad_GetLeftShockJustDown(CPad *pad) { return !!(pad->NewState.LeftShock && !pad->OldState.LeftShock); }
static inline bool Pad_GetRightShockJustDown(CPad *pad) { return !!(pad->NewState.RightShock && !pad->OldState.RightShock); }
static inline bool Pad_GetStartJustDown(CPad *pad) { return !!(pad->NewState.Start && !pad->OldState.Start); }
static inline bool Pad_GetSelectJustDown(CPad *pad) { return !!(pad->NewState.Select && !pad->OldState.Select); }
static inline bool Pad_GetLeftStickXJustDown(CPad *pad) { return !!(pad->NewState.LeftStickX && !pad->OldState.LeftStickX); }
static inline bool Pad_GetLeftStickYJustDown(CPad *pad) { return !!(pad->NewState.LeftStickY && !pad->OldState.LeftStickY); }
static inline bool Pad_GetTriangleJustUp(CPad *pad) { return !!(!pad->NewState.Triangle && pad->OldState.Triangle); }
static inline bool Pad_GetCircleJustUp(CPad *pad) { return !!(!pad->NewState.Circle && pad->OldState.Circle); }
static inline bool Pad_GetCrossJustUp(CPad *pad) { return !!(!pad->NewState.Cross && pad->OldState.Cross); }
static inline bool Pad_GetSquareJustUp(CPad *pad) { return !!(!pad->NewState.Square && pad->OldState.Square); }
static inline bool Pad_GetDPadUpJustUp(CPad *pad) { return !!(!pad->NewState.DPadUp && pad->OldState.DPadUp); }
static inline bool Pad_GetDPadDownJustUp(CPad *pad) { return !!(!pad->NewState.DPadDown && pad->OldState.DPadDown); }
static inline bool Pad_GetDPadLeftJustUp(CPad *pad) { return !!(!pad->NewState.DPadLeft && pad->OldState.DPadLeft); }
static inline bool Pad_GetDPadRightJustUp(CPad *pad) { return !!(!pad->NewState.DPadRight && pad->OldState.DPadRight); }
static inline bool Pad_GetTriangle(CPad *pad) { return !!pad->NewState.Triangle; }
static inline bool Pad_GetCircle(CPad *pad) { return !!pad->NewState.Circle; }
static inline bool Pad_GetCross(CPad *pad) { return !!pad->NewState.Cross; }
static inline bool Pad_GetSquare(CPad *pad) { return !!pad->NewState.Square; }
static inline bool Pad_GetDPadUp(CPad *pad) { return !!pad->NewState.DPadUp; }
static inline bool Pad_GetDPadDown(CPad *pad) { return !!pad->NewState.DPadDown; }
static inline bool Pad_GetDPadLeft(CPad *pad) { return !!pad->NewState.DPadLeft; }
static inline bool Pad_GetDPadRight(CPad *pad) { return !!pad->NewState.DPadRight; }
static inline bool Pad_GetLeftShoulder1(CPad *pad) { return !!pad->NewState.LeftShoulder1; }
static inline bool Pad_GetLeftShoulder2(CPad *pad) { return !!pad->NewState.LeftShoulder2; }
static inline bool Pad_GetRightShoulder1(CPad *pad) { return !!pad->NewState.RightShoulder1; }
static inline bool Pad_GetRightShoulder2(CPad *pad) { return !!pad->NewState.RightShoulder2; }
static inline bool Pad_GetStart(CPad *pad) { return !!pad->NewState.Start; }
static inline bool Pad_GetSelect(CPad *pad) { return !!pad->NewState.Select; }
static inline int16 Pad_GetLeftStickX(CPad *pad) { return pad->NewState.LeftStickX; }
static inline int16 Pad_GetLeftStickY(CPad *pad) { return pad->NewState.LeftStickY; }
static inline int16 Pad_GetRightStickX(CPad *pad) { return pad->NewState.RightStickX; }
static inline int16 Pad_GetRightStickY(CPad *pad) { return pad->NewState.RightStickY; }
static inline bool Pad_ArePlayerControlsDisabled(CPad *pad) { return pad->DisablePlayerControls != PLAYERCONTROL_ENABLED; }
static inline void Pad_SetDisablePlayerControls(CPad *pad, uint16 who) { pad->DisablePlayerControls |= who; }
static inline void Pad_SetEnablePlayerControls(CPad *pad, uint16 who) { pad->DisablePlayerControls &= ~who; }
static inline bool Pad_IsPlayerControlsDisabledBy(CPad *pad, uint16 who) { return pad->DisablePlayerControls & who; }
static inline int16 Pad_GetMode(CPad *pad) { return pad->Mode; }
static inline void Pad_SetMode(CPad *pad, int16 mode) { pad->Mode = mode; }
static inline bool Pad_IsNoOrObsolete(void) { return Input_displayNoControllerMessage || Input_obsoleteControllerMessage; }
static inline void Pad_SetDisablePlayerControlsRaw(CPad *pad, uint16 value) { pad->DisablePlayerControls = value; }
static inline CControllerState *Pad_GetPCTempKeyState(CPad *pad) { return &pad->PCTempKeyState; }
static inline CControllerState *Pad_GetPCTempJoyState(CPad *pad) { return &pad->PCTempJoyState; }
static inline CControllerState *Pad_GetPCTempMouseState(CPad *pad) { return &pad->PCTempMouseState; }
static inline CControllerState *Pad_GetNewState(CPad *pad) { return &pad->NewState; }
static inline int16 *Pad_GetModePtr(CPad *pad) { return &pad->Mode; }
static inline void Pad_GetNewStickStates(CPad *pad, int32 *leftX, int32 *leftY, int32 *rightX, int32 *rightY)
{
	// The four stick axes of the current state
	*leftX = pad->NewState.LeftStickX;
	*leftY = pad->NewState.LeftStickY;
	*rightX = pad->NewState.RightStickX;
	*rightY = pad->NewState.RightStickY;
}
static inline int32 Pad_GetDrunkSteeringBufferSize(void) { return PAD_DRUNK_STEERING_BUFFER_SIZE; }
static inline int32 Pad_GetLastTimeTouched(CPad *pad) { return pad->LastTimeTouched; }
static inline void Pad_SetApplyBrakes(int32 pad, bool brakes) { Pads[pad].bApplyBrakes = brakes; }
//- rouz edit (Claude)
