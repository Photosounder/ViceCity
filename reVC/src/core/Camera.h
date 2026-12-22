//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CEntity CEntity;
typedef struct CPed CPed;
typedef struct CAutomobile CAutomobile;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CCamera CCamera;
#endif // rouz edit (Claude)
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CQueuedMode CQueuedMode;
typedef struct CTrainCamNode CTrainCamNode;
#endif // rouz edit (Claude)
#include "CameraModes.h"
#include "Placeable.h"

#ifdef __cplusplus // rouz edit (Claude)
class CEntity;
class CPed;
class CAutomobile;
struct CGarageData; // rouz edit (Claude)
#endif // rouz edit (Claude)

//+ rouz edit (Claude)
// Camera globals shared by Cam.cpp and Camera.c, with C linkage
#ifdef __cplusplus
extern "C" {
#endif
extern int16 DebugCamMode;
extern bool PrintDebugCode; // rouz edit (Claude)
extern float fRangePlayerRadius;
extern float fCloseNearClipLimit;
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

enum
{
	NUMBER_OF_VECTORS_FOR_AVERAGE = 2,
	MAX_NUM_OF_SPLINETYPES = 4,
	MAX_NUM_OF_NODES = 800	// for trains
};

#define DEFAULT_NEAR (0.9f)
enum
{
	CAM_ZOOM_1STPRS,
	CAM_ZOOM_1,
	CAM_ZOOM_2,
	CAM_ZOOM_3,
	CAM_ZOOM_TOPDOWN,
	CAM_ZOOM_CINEMATIC,
};

static const float DefaultFOV = 70.0f; // rouz edit (Claude): static so C files do not each define it // beta: 80.0f

//+ rouz edit (Claude)
// The fields of CCam, shared by the C struct and the C++ class
#define CCAM_FIELDS \
	bool    bBelowMinDist; \
	bool    bBehindPlayerDesired; \
	bool    m_bCamLookingAtVector; \
	bool    m_bCollisionChecksOn; \
	bool    m_bFixingBeta; \
	bool    m_bTheHeightFixerVehicleIsATrain; \
	bool    LookBehindCamWasInFront; \
	bool    LookingBehind; \
	bool    LookingLeft; \
	bool    LookingRight; \
	bool    ResetStatics; \
	bool    Rotating; \
	int16   Mode; \
	uint32  m_uiFinishTime; \
	int     m_iDoCollisionChecksOnFrameNum; \
	int     m_iDoCollisionCheckEveryNumOfFrames; \
	int     m_iFrameNumWereAt; \
	int     m_iRunningVectorArrayPos; \
	int     m_iRunningVectorCounter; \
	int     DirectionWasLooking; \
	float   f_max_role_angle; \
	float   f_Roll; \
	float	f_rollSpeed; \
	float   m_fSyphonModeTargetZOffSet; \
	float   m_fAmountFractionObscured; \
	float   m_fAlphaSpeedOverOneFrame; \
	float   m_fBetaSpeedOverOneFrame; \
	float   m_fBufferedTargetBeta; \
	float   m_fBufferedTargetOrientation; \
	float   m_fBufferedTargetOrientationSpeed; \
	float   m_fCamBufferedHeight; \
	float   m_fCamBufferedHeightSpeed; \
	float   m_fCloseInPedHeightOffset; \
	float   m_fCloseInPedHeightOffsetSpeed; \
	float   m_fCloseInCarHeightOffset; \
	float   m_fCloseInCarHeightOffsetSpeed; \
	float   m_fDimensionOfHighestNearCar; \
	float   m_fDistanceBeforeChanges; \
	float   m_fFovSpeedOverOneFrame; \
	float   m_fMinDistAwayFromCamWhenInterPolating; \
	float   m_fPedBetweenCameraHeightOffset; \
	float   m_fPlayerInFrontSyphonAngleOffSet; \
	float   m_fRadiusForDead; \
	float   m_fRealGroundDist; \
	float   m_fTargetBeta; \
	float   m_fTimeElapsedFloat; \
	float   m_fTilt; \
	float   m_fTiltSpeed; \
	float   m_fTransitionBeta; \
	float   m_fTrueBeta; \
	float   m_fTrueAlpha; \
	float   m_fInitialPlayerOrientation; \
	float   Alpha; \
	float   AlphaSpeed; \
	float   FOV; \
	float   FOVSpeed; \
	float   Beta; \
	float   BetaSpeed; \
	float   Distance; \
	float   DistanceSpeed; \
	float   CA_MIN_DISTANCE; \
	float   CA_MAX_DISTANCE; \
	float   SpeedVar; \
	float m_fTargetZoomGroundOne; \
	float m_fTargetZoomGroundTwo; \
	float m_fTargetZoomGroundThree; \
	float m_fTargetZoomOneZExtra; \
	float m_fTargetZoomTwoZExtra; \
	float m_fTargetZoomThreeZExtra; \
	float m_fTargetZoomZCloseIn; \
	float m_fMinRealGroundDist; \
	float m_fTargetCloseInDist; \
	CVector m_cvecSourceSpeedOverOneFrame; \
	CVector m_cvecTargetSpeedOverOneFrame; \
	CVector m_cvecUpOverOneFrame; \
	CVector m_cvecTargetCoorsForFudgeInter; \
	CVector m_cvecCamFixedModeVector; \
	CVector m_cvecCamFixedModeSource; \
	CVector m_cvecCamFixedModeUpOffSet; \
	CVector m_vecLastAboveWaterCamPosition; \
	CVector m_vecBufferedPlayerBodyOffset; \
	CVector Front; \
	CVector Source; \
	CVector SourceBeforeLookBehind; \
	CVector Up; \
	CVector m_arrPreviousVectors[NUMBER_OF_VECTORS_FOR_AVERAGE]; \
	CEntity *CamTargetEntity; \
	float       m_fCameraDistance; \
	float       m_fIdealAlpha; \
	float       m_fPlayerVelocity; \
	CAutomobile  *m_pLastCarEntered; \
	CPed         *m_pLastPedLookedAt; \
	bool        m_bFirstPersonRunAboutActive;
//- rouz edit (Claude)

//+ rouz edit (Claude)
// The CCam members, as C functions in Cam.c
#ifdef __cplusplus
class CCam;
extern "C" {
#else
typedef struct CCam CCam;
#endif
void Cam_Init(CCam *cam);
void Cam_Process(CCam *cam);
void Cam_ProcessSpecialHeightRoutines(CCam *cam);
void Cam_PrintMode(CCam *cam);
void Cam_KeepTrackOfTheSpeed(CCam *cam, const CVector *source, const CVector *target, const CVector *up, float alpha, float beta, float fov);
bool Cam_Using3rdPersonMouseCam(CCam *cam);
bool Cam_GetWeaponFirstPersonOn(CCam *cam);
bool Cam_IsTargetInWater(CCam *cam, const CVector *CamCoors);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#ifdef __cplusplus // rouz edit (Claude)
class CCam
{
public:
	enum
	{
		MODE_NONE = CAMERA_MODE_NONE,
		MODE_TOPDOWN = CAMERA_MODE_TOPDOWN,
		MODE_GTACLASSIC = CAMERA_MODE_GTACLASSIC,
		MODE_BEHINDCAR = CAMERA_MODE_BEHINDCAR,
		MODE_FOLLOWPED = CAMERA_MODE_FOLLOWPED,
		MODE_AIMING = CAMERA_MODE_AIMING,
		MODE_DEBUG = CAMERA_MODE_DEBUG,
		MODE_SNIPER = CAMERA_MODE_SNIPER,
		MODE_ROCKETLAUNCHER = CAMERA_MODE_ROCKETLAUNCHER,
		MODE_MODELVIEW = CAMERA_MODE_MODELVIEW,
		MODE_BILL = CAMERA_MODE_BILL,
		MODE_SYPHON = CAMERA_MODE_SYPHON,
		MODE_CIRCLE = CAMERA_MODE_CIRCLE,
		MODE_CHEESYZOOM = CAMERA_MODE_CHEESYZOOM,
		MODE_WHEELCAM = CAMERA_MODE_WHEELCAM,
		MODE_FIXED = CAMERA_MODE_FIXED,
		MODE_1STPERSON = CAMERA_MODE_1STPERSON,
		MODE_FLYBY = CAMERA_MODE_FLYBY,
		MODE_CAM_ON_A_STRING = CAMERA_MODE_CAM_ON_A_STRING,
		MODE_REACTION = CAMERA_MODE_REACTION,
		MODE_FOLLOW_PED_WITH_BIND = CAMERA_MODE_FOLLOW_PED_WITH_BIND,
		MODE_CHRIS = CAMERA_MODE_CHRIS,
		MODE_BEHINDBOAT = CAMERA_MODE_BEHINDBOAT,
		MODE_PLAYER_FALLEN_WATER = CAMERA_MODE_PLAYER_FALLEN_WATER,
		MODE_CAM_ON_TRAIN_ROOF = CAMERA_MODE_CAM_ON_TRAIN_ROOF,
		MODE_CAM_RUNNING_SIDE_TRAIN = CAMERA_MODE_CAM_RUNNING_SIDE_TRAIN,
		MODE_BLOOD_ON_THE_TRACKS = CAMERA_MODE_BLOOD_ON_THE_TRACKS,
		MODE_IM_THE_PASSENGER_WOOWOO = CAMERA_MODE_IM_THE_PASSENGER_WOOWOO,
		MODE_SYPHON_CRIM_IN_FRONT = CAMERA_MODE_SYPHON_CRIM_IN_FRONT,
		MODE_PED_DEAD_BABY = CAMERA_MODE_PED_DEAD_BABY,
		MODE_PILLOWS_PAPS = CAMERA_MODE_PILLOWS_PAPS,
		MODE_LOOK_AT_CARS = CAMERA_MODE_LOOK_AT_CARS,
		MODE_ARRESTCAM_ONE = CAMERA_MODE_ARRESTCAM_ONE,
		MODE_ARRESTCAM_TWO = CAMERA_MODE_ARRESTCAM_TWO,
		MODE_M16_1STPERSON = CAMERA_MODE_M16_1STPERSON,
		MODE_SPECIAL_FIXED_FOR_SYPHON = CAMERA_MODE_SPECIAL_FIXED_FOR_SYPHON,
		MODE_FIGHT_CAM = CAMERA_MODE_FIGHT_CAM,
		MODE_TOP_DOWN_PED = CAMERA_MODE_TOP_DOWN_PED,
		MODE_LIGHTHOUSE = CAMERA_MODE_LIGHTHOUSE,
		MODE_SNIPER_RUNABOUT = CAMERA_MODE_SNIPER_RUNABOUT,
		MODE_ROCKETLAUNCHER_RUNABOUT = CAMERA_MODE_ROCKETLAUNCHER_RUNABOUT,
		MODE_1STPERSON_RUNABOUT = CAMERA_MODE_1STPERSON_RUNABOUT,
		MODE_M16_1STPERSON_RUNABOUT = CAMERA_MODE_M16_1STPERSON_RUNABOUT,
		MODE_FIGHT_CAM_RUNABOUT = CAMERA_MODE_FIGHT_CAM_RUNABOUT,
		MODE_EDITOR = CAMERA_MODE_EDITOR,
		MODE_HELICANNON_1STPERSON = CAMERA_MODE_HELICANNON_1STPERSON,
		MODE_CAMERA = CAMERA_MODE_CAMERA,
	};

	CCAM_FIELDS; // rouz edit (Claude)

	//+ rouz edit (Claude)
	// The members live in Cam.c, these forward to them
	CCam(void) { Cam_Init(this); }
	void Init(void) { Cam_Init(this); }
	void Process(void) { Cam_Process(this); }
	void ProcessSpecialHeightRoutines(void) { Cam_ProcessSpecialHeightRoutines(this); }
	void KeepTrackOfTheSpeed(const CVector &source, const CVector &target, const CVector &up, const float &alpha, const float &beta, const float &fov) { Cam_KeepTrackOfTheSpeed(this, &source, &target, &up, alpha, beta, fov); }
	bool Using3rdPersonMouseCam(void) { return Cam_Using3rdPersonMouseCam(this); }
	bool GetWeaponFirstPersonOn(void) { return Cam_GetWeaponFirstPersonOn(this); }
	bool IsTargetInWater(const CVector &CamCoors) { return Cam_IsTargetInWater(this, &CamCoors); }
	void PrintMode(void) { Cam_PrintMode(this); }
	//- rouz edit (Claude)
};

class CCamPathSplines
{
public:
	enum {MAXPATHLENGTH=800};
//	float m_arr_PathData[MAXPATHLENGTH];
	float *m_arr_PathData;
	CCamPathSplines(void) { m_arr_PathData = nil; } // rouz edit (Claude)
};
//+ rouz edit (Claude)
#else
// The C views of CCam and CCamPathSplines
struct CCam { CCAM_FIELDS };
enum { CAMPATHSPLINES_MAXPATHLENGTH = 800 };
typedef struct CCamPathSplines { float *m_arr_PathData; } CCamPathSplines;
//- rouz edit (Claude)
#endif // rouz edit (Claude)

struct CTrainCamNode
{
	CVector m_cvecCamPosition;
	CVector m_cvecPointToLookAt;
	CVector m_cvecMinPointInRange;
	CVector m_cvecMaxPointInRange;
	float m_fDesiredFOV;
	float m_fNearClip;
};

struct CQueuedMode
{
	int16 Mode;
	float Duration;
	int16 MinZoom;
	int16 MaxZoom;
};

enum
{
	LOOKING_BEHIND,
	LOOKING_LEFT,
	LOOKING_RIGHT,
	LOOKING_FORWARD,
};

#include "Camera_effects.h"



enum
{
	NONE = 0,
	INTERPOLATION,
	JUMP_CUT
};

enum
{
	CAMCONTROL_GAME,
	CAMCONTROL_SCRIPT,
	CAMCONTROL_OBBE
};

//+ rouz edit (Claude)
// The zoom indicators are int32 with FIX_BUGS, float without
#ifdef FIX_BUGS
typedef int32 CameraZoomIndicator;
#else
typedef float CameraZoomIndicator;
#endif
#ifdef GTA_TRAIN
#define CCAMERA_TRAIN_FIELDS CTrainCamNode m_arrTrainCamNode[MAX_NUM_OF_NODES];
#else
#define CCAMERA_TRAIN_FIELDS
#endif

// The fields of CCamera after its CPlaceable base, shared by the C struct and the C++ class
#define CCAMERA_FIELDS \
	bool m_bAboveGroundTrainNodesLoaded; \
	bool m_bBelowGroundTrainNodesLoaded; \
	bool m_bCamDirectlyBehind; \
	bool m_bCamDirectlyInFront; \
	bool m_bCameraJustRestored; \
	bool m_bcutsceneFinished; \
	bool m_bCullZoneChecksOn; \
	bool m_bFirstPersonBeingUsed; \
	bool m_bJustJumpedOutOf1stPersonBecauseOfTarget; \
	bool m_bIdleOn; \
	bool m_bInATunnelAndABigVehicle; \
	bool m_bInitialNodeFound; \
	bool m_bInitialNoNodeStaticsSet; \
	bool m_bIgnoreFadingStuffForMusic; \
	bool m_bPlayerIsInGarage; \
	bool m_bPlayerWasOnBike; \
	bool m_bJustCameOutOfGarage; \
	bool m_bJustInitalised; \
	bool m_bJust_Switched; \
	bool m_bLookingAtPlayer; \
	bool m_bLookingAtVector; \
	bool m_bMoveCamToAvoidGeom; \
	bool m_bObbeCinematicPedCamOn; \
	bool m_bObbeCinematicCarCamOn; \
	bool m_bRestoreByJumpCut; \
	bool m_bUseNearClipScript; \
	bool m_bStartInterScript; \
	bool m_bStartingSpline; \
	bool m_bTargetJustBeenOnTrain; \
	bool m_bTargetJustCameOffTrain; \
	bool m_bUseSpecialFovTrain; \
	bool m_bUseTransitionBeta; \
	bool m_bUseScriptZoomValuePed; \
	bool m_bUseScriptZoomValueCar; \
	bool m_bWaitForInterpolToFinish; \
	bool m_bItsOkToLookJustAtThePlayer; \
	bool m_bWantsToSwitchWidescreenOff; \
	bool m_WideScreenOn; \
	bool m_1rstPersonRunCloseToAWall; \
	bool m_bHeadBob; \
	bool m_bVehicleSuspenHigh; \
	bool m_bEnable1rstPersonCamCntrlsScript; \
	bool m_bAllow1rstPersonWeaponsCamera; \
	bool m_bFailedCullZoneTestPreviously; \
	bool m_FadeTargetIsSplashScreen; \
	bool WorldViewerBeingUsed; \
	uint8 ActiveCam; \
	uint32 m_uiCamShakeStart; \
	uint32 m_uiFirstPersonCamLastInputTime; \
	uint32 m_uiLongestTimeInMill; \
	uint32 m_uiNumberOfTrainCamNodes; \
	uint8   m_uiTransitionJUSTStarted; \
	uint8   m_uiTransitionState; \
	uint32 m_uiTimeLastChange; \
	uint32 m_uiTimeWeLeftIdle_StillNoInput; \
	uint32 m_uiTimeWeEnteredIdle; \
	uint32 m_uiTimeTransitionStart; \
	uint32 m_uiTransitionDuration; \
	uint32 m_uiTransitionDurationTargetCoors; \
	int m_BlurBlue; \
	int m_BlurGreen; \
	int m_BlurRed; \
	int m_BlurType; \
	int m_iWorkOutSpeedThisNumFrames; \
	int m_iNumFramesSoFar; \
	int m_iCurrentTrainCamNode; \
	int m_motionBlur; \
	int m_imotionBlurAddAlpha; \
	int m_iCheckCullZoneThisNumFrames; \
	int m_iZoneCullFrameNumWereAt; \
	int WhoIsInControlOfTheCamera; \
	float CamFrontXNorm; \
	float CamFrontYNorm; \
	CameraZoomIndicator CarZoomIndicator; \
	float CarZoomValue; \
	float CarZoomValueSmooth; \
	float DistanceToWater; \
	float FOVDuringInter; \
	float LODDistMultiplier; \
	float GenerationDistMultiplier; \
	float m_fAlphaSpeedAtStartInter; \
	float m_fAlphaWhenInterPol; \
	float m_fAlphaDuringInterPol; \
	float m_fBetaDuringInterPol; \
	float m_fBetaSpeedAtStartInter; \
	float m_fBetaWhenInterPol; \
	float m_fFOVWhenInterPol; \
	float m_fFOVSpeedAtStartInter; \
	float m_fStartingBetaForInterPol; \
	float m_fStartingAlphaForInterPol; \
	float m_PedOrientForBehindOrInFront; \
	float m_CameraAverageSpeed; \
	float m_CameraSpeedSoFar; \
	float m_fCamShakeForce; \
	float m_fCarZoomValueScript; \
	float m_fFovForTrain; \
	float m_fFOV_Wide_Screen; \
	float m_fNearClipScript; \
	float m_fOldBetaDiff; \
	float m_fPedZoomValue; \
	float m_fPedZoomValueScript; \
	float m_fPedZoomValueSmooth; \
	float m_fPositionAlongSpline; \
	float m_ScreenReductionPercentage; \
	float m_ScreenReductionSpeed; \
	float m_AlphaForPlayerAnim1rstPerson; \
	float Orientation; \
	CameraZoomIndicator PedZoomIndicator; \
	float PlayerExhaustion; \
	float SoundDistUp; \
	float SoundDistUpAsRead; \
	float SoundDistUpAsReadOld; \
	float m_fAvoidTheGeometryProbsTimer; \
	int16 m_nAvoidTheGeometryProbsDirn; \
	float m_fWideScreenReductionAmount; \
	float m_fStartingFOVForInterPol; \
	CCam Cams[3]; \
	struct CGarageData *pToGarageWeAreIn; \
	struct CGarageData *pToGarageWeAreInForHackAvoidFirstPerson; \
	CQueuedMode m_PlayerMode; \
	CQueuedMode PlayerWeaponMode; \
	CVector m_PreviousCameraPosition; \
	CVector m_RealPreviousCameraPosition; \
	CVector m_cvecAimingTargetCoors; \
	CVector m_vecFixedModeVector; \
	CVector m_vecFixedModeSource; \
	CVector m_vecFixedModeUpOffSet; \
	CVector m_vecCutSceneOffset; \
	CVector m_cvecStartingSourceForInterPol; \
	CVector m_cvecStartingTargetForInterPol; \
	CVector m_cvecStartingUpForInterPol; \
	CVector m_cvecSourceSpeedAtStartInter; \
	CVector m_cvecTargetSpeedAtStartInter; \
	CVector m_cvecUpSpeedAtStartInter; \
	CVector m_vecSourceWhenInterPol; \
	CVector m_vecTargetWhenInterPol; \
	CVector m_vecUpWhenInterPol; \
	CVector m_vecClearGeometryVec; \
	CVector m_vecGameCamPos; \
	CVector SourceDuringInter; \
	CVector TargetDuringInter; \
	CVector UpDuringInter; \
	RwCamera *m_pRwCamera; \
	CEntity *pTargetEntity; \
	CCamPathSplines m_arrPathArray[MAX_NUM_OF_SPLINETYPES]; \
	CCAMERA_TRAIN_FIELDS \
	CMatrix m_cameraMatrix; \
	bool m_bGarageFixedCamPositionSet; \
	bool m_vecDoingSpecialInterPolation; \
	bool m_bScriptParametersSetForInterPol; \
	bool m_bFading; \
	bool m_bMusicFading; \
	CMatrix m_viewMatrix; \
	CVector m_vecFrustumNormals[4]; \
	CVector m_vecOldSourceForInter; \
	CVector m_vecOldFrontForInter; \
	CVector m_vecOldUpForInter; \
	float m_vecOldFOVForInter; \
	float m_fFLOATingFade; \
	float m_fFLOATingFadeMusic; \
	float m_fTimeToFadeOut; \
	float m_fTimeToFadeMusic; \
	float m_fFractionInterToStopMoving; \
	float m_fFractionInterToStopCatchUp; \
	float m_fFractionInterToStopMovingTarget; \
	float m_fFractionInterToStopCatchUpTarget; \
	float m_fGaitSwayBuffer; \
	float m_fScriptPercentageInterToStopMoving; \
	float m_fScriptPercentageInterToCatchUp; \
	uint32  m_fScriptTimeForInterPolation; \
	int16   m_iFadingDirection; \
	int     m_iModeObbeCamIsInForCar; \
	int16   m_iModeToGoTo; \
	int16   m_iMusicFadingDirection; \
	int16   m_iTypeOfSwitch; \
	uint32 m_uiFadeTimeStarted; \
	uint32 m_uiFadeTimeStartedMusic;

// The static members of CCamera, as C globals
#ifdef __cplusplus
extern "C" {
#endif
extern float Camera_m_fMouseAccelHorzntl; // acceleration multiplier for 1st person controls
extern float Camera_m_fMouseAccelVertical; // acceleration multiplier for 1st person controls
extern float Camera_m_f3rdPersonCHairMultX;
extern float Camera_m_f3rdPersonCHairMultY;
extern bool Camera_m_bUseMouse3rdPerson;
#ifdef FREE_CAM
extern bool Camera_bFreeCam;
#endif

// The members of CCamera as C functions on TheCamera, in Camera.c
void Camera_Init(void);
void Camera_Process(void);
void Camera_CamControl(void);
void Camera_UpdateTargetEntity(void);
void Camera_UpdateSoundDistances(void);
void Camera_InitialiseCameraForDebugMode(void);
void Camera_CamShake(float strength, float x, float y, float z);
void Camera_AvoidTheGeometry(const CVector *Source, const CVector *TargetPos, CVector *NewSource, float FOV);
void Camera_GetArrPosForVehicleType(int apperance, int *index);
void Camera_GetScreenRect(CRect *rect);
void Camera_TakeControl(CEntity *target, int16 mode, int16 typeOfSwitch, int32 controller);
void Camera_TakeControlNoEntity(const CVector *position, int16 typeOfSwitch, int32 controller);
void Camera_TakeControlWithSpline(int16 typeOfSwitch);
void Camera_Restore(void);
void Camera_RestoreWithJumpCut(void);
void Camera_SetCamPositionForFixedMode(const CVector *Source, const CVector *UppOffSet);
void Camera_StartTransition(int16 mode);
void Camera_StartTransitionWhenNotFinishedInter(int16 mode);
void Camera_StoreValuesDuringInterPol(CVector *source, CVector *target, CVector *up, float *FOV);
void Camera_SetWideScreenOn(void);
void Camera_SetWideScreenOff(void);
void Camera_ProcessWideScreenOn(void);
void Camera_DrawBordersForWideScreen(void);
bool Camera_IsItTimeForNewcam(int32 obbeMode, int32 time);
bool Camera_TryToStartNewCamMode(int32 obbeMode);
void Camera_DontProcessObbeCinemaCamera(void);
void Camera_ProcessObbeCinemaCameraCar(void);
void Camera_ProcessObbeCinemaCameraHeli(void);
void Camera_ProcessObbeCinemaCameraPed(void);
void Camera_LoadTrainCamNodes(char const *name);
void Camera_Process_Train_Camera_Control(void);
void Camera_LoadPathSplines(int file);
void Camera_DeleteCutSceneCamDataMemory(void);
void Camera_FinishCutscene(void);
uint32 Camera_GetCutSceneFinishTime(void);
void Camera_SetCamCutSceneOffSet(const CVector *pos);
void Camera_SetPercentAlongCutScene(float percent);
void Camera_SetParametersForScriptInterpolation(float stopMoving, float catchUp, int32 time);
void Camera_SetZoomValueFollowPedScript(int16 dist);
void Camera_SetZoomValueCamStringScript(int16 dist);
void Camera_SetNearClipScript(float clip);
void Camera_ProcessFade(void);
void Camera_ProcessMusicFade(void);
void Camera_Fade(float timeout, int16 direction);
void Camera_SetFadeColour(uint8 r, uint8 g, uint8 b);
bool Camera_GetFading(void);
int Camera_GetFadingDirection(void);
int Camera_GetScreenFadeStatus(void);
void Camera_RenderMotionBlur(void);
void Camera_SetMotionBlur(int r, int g, int b, int a, int type);
void Camera_SetMotionBlurAlpha(int a);
int Camera_GetLookDirection(void);
bool Camera_GetLookingForwardFirstPerson(void);
bool Camera_GetLookingLRBFirstPerson(void);
void Camera_SetCameraDirectlyInFrontForFollowPed_CamOnAString(void);
void Camera_SetCameraDirectlyBehindForFollowPed_CamOnAString(void);
void Camera_SetNewPlayerWeaponMode(int16 mode, int16 minZoom, int16 maxZoom);
void Camera_ClearPlayerWeaponMode(void);
void Camera_UpdateAimingCoors(const CVector *coors);
bool Camera_Find3rdPersonCamTargetVector(float dist, CVector pos, CVector *source, CVector *target);
float Camera_Find3rdPersonQuickAimPitch(void);
bool Camera_Using1stPersonWeaponMode(void);
void Camera_SetRwCamera(RwCamera *cam);
void Camera_CalculateDerivedValues(void);
bool Camera_IsPointVisible(const CVector *center, const CMatrix *mat);
bool Camera_IsSphereVisibleMat(const CVector *center, float radius, const CMatrix *mat);
bool Camera_IsSphereVisible(const CVector *center, float radius);
bool Camera_IsBoxVisible(CVUVECTOR *box, const CMatrix *mat);
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
class CCamera : public CPlaceable
{
public:
	CCAMERA_FIELDS;

	// The members forward to the C functions, which work on TheCamera, the only camera
	void Init(void) { Camera_Init(); }
	void Process(void) { Camera_Process(); }
	void CamControl(void) { Camera_CamControl(); }
	void UpdateTargetEntity(void) { Camera_UpdateTargetEntity(); }
	void UpdateSoundDistances(void) { Camera_UpdateSoundDistances(); }
	void InitialiseCameraForDebugMode(void) { Camera_InitialiseCameraForDebugMode(); }
	void CamShake(float strength, float x, float y, float z) { Camera_CamShake(strength, x, y, z); }
	bool Get_Just_Switched_Status() { return m_bJust_Switched; }
	void AvoidTheGeometry(const CVector &Source, const CVector &TargetPos, CVector &NewSource, float FOV) { Camera_AvoidTheGeometry(&Source, &TargetPos, &NewSource, FOV); }
	void GetArrPosForVehicleType(int apperance, int &index) { Camera_GetArrPosForVehicleType(apperance, &index); }
	void GetScreenRect(CRect &rect) { Camera_GetScreenRect(&rect); }

	// Who's in control
	void TakeControl(CEntity *target, int16 mode, int16 typeOfSwitch, int32 controller) { Camera_TakeControl(target, mode, typeOfSwitch, controller); }
	void TakeControlNoEntity(const CVector &position, int16 typeOfSwitch, int32 controller) { Camera_TakeControlNoEntity(&position, typeOfSwitch, controller); }
	void TakeControlWithSpline(int16 typeOfSwitch) { Camera_TakeControlWithSpline(typeOfSwitch); }
	void Restore(void) { Camera_Restore(); }
	void RestoreWithJumpCut(void) { Camera_RestoreWithJumpCut(); }
	void SetCamPositionForFixedMode(const CVector &Source, const CVector &UppOffSet) { Camera_SetCamPositionForFixedMode(&Source, &UppOffSet); }

	// Transition
	void StartTransition(int16 mode) { Camera_StartTransition(mode); }
	void StartTransitionWhenNotFinishedInter(int16 mode) { Camera_StartTransitionWhenNotFinishedInter(mode); }
	void StoreValuesDuringInterPol(CVector &source, CVector &target, CVector &up, float &FOV) { Camera_StoreValuesDuringInterPol(&source, &target, &up, &FOV); }

	// Widescreen borders
	void SetWideScreenOn(void) { Camera_SetWideScreenOn(); }
	void SetWideScreenOff(void) { Camera_SetWideScreenOff(); }
	void ProcessWideScreenOn(void) { Camera_ProcessWideScreenOn(); }
	void DrawBordersForWideScreen(void) { Camera_DrawBordersForWideScreen(); }

	// Obbe's cam
	bool IsItTimeForNewcam(int32 obbeMode, int32 time) { return Camera_IsItTimeForNewcam(obbeMode, time); }
	bool TryToStartNewCamMode(int32 obbeMode) { return Camera_TryToStartNewCamMode(obbeMode); }
	void DontProcessObbeCinemaCamera(void) { Camera_DontProcessObbeCinemaCamera(); }
	void ProcessObbeCinemaCameraCar(void) { Camera_ProcessObbeCinemaCameraCar(); }
	void ProcessObbeCinemaCameraHeli(void) { Camera_ProcessObbeCinemaCameraHeli(); }
	void ProcessObbeCinemaCameraPed(void) { Camera_ProcessObbeCinemaCameraPed(); }

	// Train
	void LoadTrainCamNodes(char const *name) { Camera_LoadTrainCamNodes(name); }
	void Process_Train_Camera_Control(void) { Camera_Process_Train_Camera_Control(); }

	// Script
	void LoadPathSplines(int file) { Camera_LoadPathSplines(file); }
	void DeleteCutSceneCamDataMemory(void) { Camera_DeleteCutSceneCamDataMemory(); }
	void FinishCutscene(void) { Camera_FinishCutscene(); }
	float GetPositionAlongSpline(void) { return m_fPositionAlongSpline; }
	uint32 GetCutSceneFinishTime(void) { return Camera_GetCutSceneFinishTime(); }
	void SetCamCutSceneOffSet(const CVector &pos) { Camera_SetCamCutSceneOffSet(&pos); }
	void SetPercentAlongCutScene(float percent) { Camera_SetPercentAlongCutScene(percent); }
	void SetParametersForScriptInterpolation(float stopMoving, float catchUp, int32 time) { Camera_SetParametersForScriptInterpolation(stopMoving, catchUp, time); }
	void SetZoomValueFollowPedScript(int16 dist) { Camera_SetZoomValueFollowPedScript(dist); }
	void SetZoomValueCamStringScript(int16 dist) { Camera_SetZoomValueCamStringScript(dist); }
	void SetNearClipScript(float clip) { Camera_SetNearClipScript(clip); }

	// Fading
	void ProcessFade(void) { Camera_ProcessFade(); }
	void ProcessMusicFade(void) { Camera_ProcessMusicFade(); }
	void Fade(float timeout, int16 direction) { Camera_Fade(timeout, direction); }
	void SetFadeColour(uint8 r, uint8 g, uint8 b) { Camera_SetFadeColour(r, g, b); }
	bool GetFading(void) { return Camera_GetFading(); }
	int GetFadingDirection(void) { return Camera_GetFadingDirection(); }
	int GetScreenFadeStatus(void) { return Camera_GetScreenFadeStatus(); }

	// Motion blur
	void RenderMotionBlur(void) { Camera_RenderMotionBlur(); }
	void SetMotionBlur(int r, int g, int b, int a, int type) { Camera_SetMotionBlur(r, g, b, a, type); }
	void SetMotionBlurAlpha(int a) { Camera_SetMotionBlurAlpha(a); }

	// Player looking and aiming
	int GetLookDirection(void) { return Camera_GetLookDirection(); }
	bool GetLookingForwardFirstPerson(void) { return Camera_GetLookingForwardFirstPerson(); }
	bool GetLookingLRBFirstPerson(void) { return Camera_GetLookingLRBFirstPerson(); }
	void SetCameraDirectlyInFrontForFollowPed_CamOnAString(void) { Camera_SetCameraDirectlyInFrontForFollowPed_CamOnAString(); }
	void SetCameraDirectlyBehindForFollowPed_CamOnAString(void) { Camera_SetCameraDirectlyBehindForFollowPed_CamOnAString(); }
	void SetNewPlayerWeaponMode(int16 mode, int16 minZoom, int16 maxZoom) { Camera_SetNewPlayerWeaponMode(mode, minZoom, maxZoom); }
	void ClearPlayerWeaponMode(void) { Camera_ClearPlayerWeaponMode(); }
	void UpdateAimingCoors(CVector const &coors) { Camera_UpdateAimingCoors(&coors); }
	bool Find3rdPersonCamTargetVector(float dist, CVector pos, CVector &source, CVector &target) { return Camera_Find3rdPersonCamTargetVector(dist, pos, &source, &target); }
	float Find3rdPersonQuickAimPitch(void) { return Camera_Find3rdPersonQuickAimPitch(); }
	bool Using1stPersonWeaponMode(void) { return Camera_Using1stPersonWeaponMode(); }

	// Physical camera
	void SetRwCamera(RwCamera *cam) { Camera_SetRwCamera(cam); }
	const CMatrix& GetCameraMatrix(void) { return m_cameraMatrix; }
	CVector &GetGameCamPosition(void) { return m_vecGameCamPos; }
	void CalculateDerivedValues(void) { Camera_CalculateDerivedValues(); }
	bool IsPointVisible(const CVector &center, const CMatrix *mat) { return Camera_IsPointVisible(&center, mat); }
	bool IsSphereVisible(const CVector &center, float radius, const CMatrix *mat) { return Camera_IsSphereVisibleMat(&center, radius, mat); }
	bool IsSphereVisible(const CVector &center, float radius) { return Camera_IsSphereVisible(&center, radius); }
	bool IsBoxVisible(CVUVECTOR *box, const CMatrix *mat) { return Camera_IsBoxVisible(box, mat); }
};
#else
// The C view of CCamera
struct CCamera {
	CPlaceableData placeable;
	CCAMERA_FIELDS
};
#endif
//- rouz edit (Claude)

VALIDATE_SIZE(CCamera, 0xE9D8);

//+ rouz edit (Claude)
// The camera is defined in Camera.c
#ifdef __cplusplus
extern "C" CCamera TheCamera;
#else
extern CCamera TheCamera;
#endif
//- rouz edit (Claude)

//+ rouz edit (Claude)
// C entry points into TheCamera
#ifdef __cplusplus
extern "C" {
#endif
bool Camera_GetWideScreenOn(void);
int32 Camera_GetBlurType(void);
void Camera_SetMotionBlur(int32 r, int32 g, int32 b, int32 a, int32 type);
float Camera_GetForwardZ(void);
void Camera_GetForward(CVector *out);
void Camera_GetGameCamPosition(CVector *out);
void Camera_TakeControl(CEntity *target, int16 mode, int16 typeOfSwitch, int32 controller);
void Camera_SetZoomValueCamStringScript(int16 dist);
void Camera_GetPosition(CVector *out);
void Camera_DrawBordersForWideScreen(void);
void Camera_SetWideScreenOn(void); // rouz edit (Claude)
void Camera_SetWideScreenOff(void); // rouz edit (Claude)
//+ rouz edit (Claude)
// The cutscene camera, for C
void Camera_LoadPathSplines(int file);
uint32 Camera_GetCutSceneFinishTime(void);
void Camera_FinishCutscene(void);
void Camera_SetCamCutSceneOffSet(const CVector *pos);
void Camera_TakeControlWithSpline(int16 typeOfSwitch);
void Camera_RestoreWithJumpCut(void);
void Camera_DeleteCutSceneCamDataMemory(void);
float Camera_GetPositionAlongSpline(void);
const CVector *Camera_GetPositionPtr(void); // rouz edit (Claude): the camera position itself, for C code returning a reference to it
bool Camera_IsWorldViewerBeingUsed(void); // rouz edit (Claude)
//- rouz edit (Claude)
bool Camera_IsSphereVisible(const CVector *center, float radius);
bool Camera_IsSphereVisibleMat(const CVector *center, float radius, const CMatrix *mat); // rouz edit (Claude)
bool Camera_Using1stPersonWeaponMode(void); // rouz edit (Claude)
void Camera_CamShake(float strength, float x, float y, float z);
void Camera_CamShakeNoPos(float strength); // rouz edit (Claude)
void Camera_GetActiveCamFrontUp(CVector *front, CVector *up);
float Camera_GetLODDistMultiplier(void);
const CMatrix *Camera_GetMatrixPtr(void);
float Camera_GetSoundDistUp(void); // rouz edit (Claude)
float Camera_GetOrientation(void);
int16 Camera_GetActiveCamMode(void);
int Camera_GetActiveCamDirectionWasLooking(void); // rouz edit (Claude)
void Camera_GetCamFrontNorm(float *x, float *y);
const CMatrix *Camera_GetViewMatrixPtr(void);
int32 Camera_GetScreenFadeStatus(void);
bool Camera_GetLookingForwardFirstPerson(void);
bool Camera_GetLookingLRBFirstPerson(void);
float Camera_GetCameraAverageSpeed(void);
bool Camera_GetJustSwitchedStatus(void); // rouz edit (Claude)
float Camera_GetGenerationDistMultiplier(void); // rouz edit (Claude)
CEntity *Camera_GetTargetEntity(void);
float Camera_GetDistanceToWater(void); // rouz edit (Claude)
//+ rouz edit (Claude)
void Camera_SetFadeColour(uint8 r, uint8 g, uint8 b);
void Camera_Fade(float timeout, int16 direction);
void Camera_ProcessFade(void); // rouz edit (Claude)
void Camera_Init(void); // rouz edit (Claude)
void Camera_Process(void); // rouz edit (Claude)
void Camera_SetRwCamera(RwCamera *camera); // rouz edit (Claude)
void Camera_SetActiveCamDistance(float distance); // rouz edit (Claude)
void Camera_SetCamShakeForce(float force);
void Camera_SetCameraDirectlyInFrontForFollowPed_CamOnAString(void);
void Camera_SetCameraDirectlyBehindForFollowPed_CamOnAString(void); // rouz edit (Claude)
void Camera_SetZoomValueFollowPedScript(int16 dist); // rouz edit (Claude)
bool Camera_GetUseMouse3rdPerson(void); // rouz edit (Claude)
void Camera_Restore(void);
//+ rouz edit (Claude)
void Camera_TakeControlNoEntity(const CVector *position, int16 typeOfSwitch, int32 controller);
void Camera_SetCamPositionForFixedMode(const CVector *source, const CVector *upOffset);
bool Camera_GetFading(void);
void Camera_SetNearClipScript(float clip);
void Camera_SetIgnoreFadingStuffForMusic(bool ignore);
void Camera_SetParametersForScriptInterpolation(float stopMoving, float catchUp, int32 time);
void Camera_GetDebugCamSourceFront(CVector *source, CVector *front);
//- rouz edit (Claude)
//- rouz edit (Claude)
void Camera_GetRealPreviousCameraPosition(CVector *out);
const void *Camera_GetFrustumNormals(void); // rouz edit (Claude): the four CVector frustum normals
const void *Camera_GetCameraMatrixF(void); // rouz edit (Claude): the camera matrix as float[4][4]
//+ rouz edit (Claude)
// The active cam's fields and the target, for SceneEdit.c
CVector *Camera_GetActiveCamFrontPtr(void);
CVector *Camera_GetActiveCamSourcePtr(void);
void Camera_SetActiveCamResetStatics(bool reset);
void Camera_SetActiveCamMode(int16 mode);
CEntity *Camera_GetActiveCamTargetEntity(void);
const CVector *Camera_GetActiveCamSourceBeforeLookBehindPtr(void); // rouz edit (Claude)
void Camera_SetActiveCamTargetEntity(CEntity *entity);
void Camera_SetTargetEntityNotPlayer(CEntity *entity);
// The zoom indicators converted to and from float, as the saves store them
float Camera_GetCarZoomIndicator(void);
bool Camera_GetActiveCamLookingLRB(void); // rouz edit (Claude): LookingLeft, LookingRight or LookingBehind of the active cam
int Camera_GetActiveCamLookBits(void); // rouz edit (Claude): 1 for LookingLeft, 2 for LookingRight and 4 for LookingBehind of the active cam
int Camera_GetLookDirection(void); // rouz edit (Claude)
bool Camera_GetObbeCinematicCarCamOn(void); // rouz edit (Claude)
#ifdef FREE_CAM
bool Camera_GetFreeCam(void); // rouz edit (Claude): CCamera::bFreeCam
#endif
void Camera_SetVehicleSuspenHigh(bool high); // rouz edit (Claude): TheCamera.m_bVehicleSuspenHigh
struct CGarageData; // rouz edit (Claude)
void Camera_SetGarageWeAreIn(struct CGarageData *garage); // rouz edit (Claude): TheCamera.pToGarageWeAreIn
void Camera_SetGarageWeAreInForHackAvoidFirstPerson(struct CGarageData *garage); // rouz edit (Claude)
RwCamera *Camera_GetRwCamera(void); // rouz edit (Claude)
bool Camera_GetInATunnelAndABigVehicle(void); // rouz edit (Claude)
//+ rouz edit (Claude)
bool Camera_ActiveCamUsing3rdPersonMouseCam(void);
bool Camera_GetPlayerIsInGarage(void);
float Camera_Get3rdPersonCHairMultX(void);
float Camera_Get3rdPersonCHairMultY(void);
float Camera_GetScreenReductionPercentage(void);
//+ rouz edit (Claude)
// The fades, motion blur and view matrix, for main.c
void Camera_UpdateViewMatrix(void);
void Camera_ProcessMusicFade(void);
bool Camera_GetFadeTargetIsSplashScreen(void);
void Camera_GetScreenRect(CRect *rect);
void Camera_SetMotionBlurAlpha(int a);
void Camera_RenderMotionBlur(void);
void Camera_GetBlurColour(int *r, int *g, int *b);
int Camera_GetMotionBlur(void);
//- rouz edit (Claude)
//- rouz edit (Claude)
float Camera_GetPedZoomIndicator(void);
void Camera_SetCarZoomIndicator(float f);
void Camera_SetPedZoomIndicator(float f);
//- rouz edit (Claude)
//+ rouz edit (Claude)
// The camera state that the replay records, restores and drives, for Replay.c
CMatrix *Camera_GetMatrixMutable(void);
void Camera_CopyMatrixToRwFrame(void);
void Camera_CalculateDerivedValuesAndUpdateRwFrame(void);
void Camera_SetGameCamPos(const CVector *pos);
uint32 Camera_GetCamShakeStart(void);
void Camera_SetCamShakeStart(uint32 start);
float Camera_GetCamShakeForce(void);
void Camera_SetCarZoomIndicatorCinematic(void);
void *Camera_GetInstance(void);
size_t Camera_GetInstanceSize(void);
//- rouz edit (Claude)
//+ rouz edit (Claude)
// The weapon camera state that PlayerPed.c drives
float Camera_GetPlayerExhaustion(void);
void Camera_SetPlayerExhaustion(float f);
void Camera_ClearPlayerWeaponMode(void);
void Camera_SetNewPlayerWeaponMode(int16 mode, int16 minZoom, int16 maxZoom);
int16 Camera_GetPlayerWeaponModeMode(void);
void Camera_UpdateAimingCoors(const CVector *coors);
float Camera_Find3rdPersonQuickAimPitch(void);
bool Camera_GetJustJumpedOutOf1stPersonBecauseOfTarget(void);
bool Camera_Cam0Using3rdPersonMouseCam(void);
CVector *Camera_GetActiveCamUpPtr(void);
float Camera_GetActiveCamFOV(void); // rouz edit (Claude)
void Camera_AddActiveCamBetaAlpha(float beta, float alpha); // rouz edit (Claude)

//- rouz edit (Claude)
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

//+ rouz edit (Claude)
// The C functions of Camera.c and Cam.cpp shared by both
#ifdef __cplusplus
extern "C" {
#endif
void CamShakeNoPos(CCamera*, float);
void WellBufferMe(float Target, float *CurrentValue, float *CurrentSpeed, float MaxSpeed, float Acceleration, bool IsAngle);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
