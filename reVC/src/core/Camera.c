//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#include "common.h"
#include "CollisionVector_native.h"

#include "main.h"
#include "Draw.h"
#include "World.h"
#include "Vehicle.h"
#include "Train.h"
#include "Automobile.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "PlayerSwim.h" // rouz edit (Claude)
#include "Wanted.h"
#include "Pad.h"
#include "ControllerConfig.h"
#include "General.h"
#include "ZoneCull.h"
#include "SurfaceTable.h"
#include "Particle.h"
#include "WaterLevel.h"
#include "World.h"
#include "Garages.h"
#include "Replay.h"
#include "CutsceneMgr.h"
#include "Renderer.h"
#include "Timecycle.h"
#include "MBlur.h"
#include "Text.h"
#include "Hud.h"
#include "DMAudio.h"
#include "FileMgr.h"
#include "Frontend.h"
#include "SceneEdit.h"
#include "Pools.h"
#include "Debug.h"
#include "GenericGameStorage.h"
#include "Camera.h"
#include "CameraMath.h"
//+ rouz edit (Claude)
#include "Entity.h"
#include "EntityLayout.h"
#include "Physical.h"
#include "AutomobileLayout.h"
#include "VehicleModelInfo.h"
#include "BaseModelInfo.h"
#include "ColModel.h"
#include "Weapon.h"
#include "WeaponInfo.h"
#include "VectorMath.h"
#include "MatrixMath.h"
#include "Matrix.h"
#include "References.h"
#include "InputState.h"
#include <string.h>

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define AUTO(e) (&((CAutomobileStruct*)ENTCHK(e, ENTCHK_AUTO))->automobile) // rouz edit (Claude)
#define TRAIN(e) ((CTrainData*)((CVehicleStruct*)ENTCHK(e, ENTCHK_TRAIN) + 1)) // rouz edit (Claude)
#define MOVESPEED(e) (*(CVector*)&PHYS(e)->m_vecMoveSpeed)
#define TURNSPEED(e) (*(CVector*)&PHYS(e)->m_vecTurnSpeed)

// The matrix of the camera and its rows, as CPlaceable::GetMatrix and friends
#define CAMMAT ((CMatrix*)&TheCamera.placeable.m_matrix)
#define CAMPOS (*(CVector*)&CAMMAT->px)
#define CAMRIGHT (*(CVector*)&CAMMAT->rx)
#define CAMFWD (*(CVector*)&CAMMAT->fx)
#define CAMUP (*(CVector*)&CAMMAT->ux)

// Small vector helpers standing in for the CVector operators
static CVector V3(float x, float y, float z) { CVector v = { x, y, z }; return v; }
static CVector VAdd(CVector a, CVector b) { return V3(a.x+b.x, a.y+b.y, a.z+b.z); }
static CVector VSub(CVector a, CVector b) { return V3(a.x-b.x, a.y-b.y, a.z-b.z); }
static CVector VScale(CVector a, float s) { return V3(a.x*s, a.y*s, a.z*s); }
static CVector VDiv(CVector a, float s) { return V3(a.x/s, a.y/s, a.z/s); }
static CVector VNeg(CVector a) { return V3(-a.x, -a.y, -a.z); }
static bool VEq(CVector a, CVector b) { return a.x == b.x && a.y == b.y && a.z == b.z; }
static float VDot(CVector a, CVector b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
static float VMagSqr(CVector a) { return VDot(a, a); }
static float VMag(CVector a) { return Sqrt(VMagSqr(a)); }
static float VMag2D(CVector a) { return Sqrt(a.x*a.x + a.y*a.y); }
static float VMagSqr2D(CVector a) { return a.x*a.x + a.y*a.y; }
static CVector VCross(CVector a, CVector b) { return V3(a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x); }

// CVector::Normalise
static CVector
VNormalise(CVector a)
{
	float sq = VMagSqr(a);
	if(sq > 0.0f)
		return VScale(a, RecipSqrt(sq));
	return V3(1.0f, a.y, a.z);
}

// The rows of an entity's matrix
static CVector Forward(void *e) { CMatrix *m = MAT(e); return V3(m->fx, m->fy, m->fz); }
static CVector Up(void *e) { CMatrix *m = MAT(e); return V3(m->ux, m->uy, m->uz); }
static CVector EntityPos(void *e) { CMatrix *m = MAT(e); return V3(m->px, m->py, m->pz); }

// The collision model of an entity, as CEntity::GetColModel
static CColModel *
EntityColModel(void *e)
{
	return (CColModel*)((CBaseModelInfoData*)ModelRegistry_Get(ENT(e)->m_modelIndex))->m_colModel;
}

// The current weapon of a ped, as CPed::GetWeapon
static CWeaponData *PedWeapon(void *p) { return (CWeaponData*)&PED(p)->m_weapons[PED(p)->m_currentWeapon]; }

// The world line tests with the vectors passed by value
static bool
LineOfSightClear(CVector p1, CVector p2, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough, bool ignoreSomeObjects)
{
	return World_GetIsLineOfSightClearP(&p1, &p2, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects);
}
static bool
ProcessLineOfSight(CVector p1, CVector p2, CColPoint *point, CEntity **entity, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough, bool ignoreSomeObjects, bool ignoreShootThrough)
{
	return World_ProcessLineOfSightP(&p1, &p2, point, entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects, ignoreShootThrough);
}
static bool
ProcessVerticalLine(CVector p1, float z2, CColPoint *point, CEntity **entity, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough, CStoredCollPoly *poly)
{
	return World_ProcessVerticalLineP(&p1, z2, point, entity, checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, poly);
}

// The player's own data after that of CPed
#define PLAYERDATA(e) ((CPlayerPedData*)((CPedStruct*)ENTCHK(e, ENTCHK_PLAYER) + 1)) // rouz edit (Claude)

// The player's position, as FindPlayerCoors
static CVector PlayerCoors(void) { CVector v; PlayerInfo_GetPlayerCoors(&v); return v; }

// The rotation of a vector by an entity's matrix, as Multiply3x3
static CVector MatTimes3x3(void *e, CVector v) { return VectorMath_MatrixTimesVector3x3((const float (*)[4])MAT(e)->f, v); }

// A solid screen rectangle, as CSprite2d::DrawRect
static void DrawSolidRect(CRect r, CRGBA col) { Sprite2d_DrawSolidRect(&r, Sprite_ColourRef(&col.r, &col.g, &col.b, &col.a)); }

// The collision vectors as CVector
static CVector CVOf(CollisionVector3 v) { return V3(v.x, v.y, v.z); }
//- rouz edit (Claude)


enum
{
	// car
	OBBE_WHEEL,
	OBBE_1,
	OBBE_2,
	OBBE_3,
	OBBE_1STPERSON,	// unused
	OBBE_5,
	OBBE_ONSTRING,
	OBBE_COPCAR,
	OBBE_COPCAR_WHEEL,
	// ped
	OBBE_9,
	OBBE_10,
	OBBE_11,
	OBBE_12,
	OBBE_13,
	// heli
	OBBE_14,
	OBBE_15,
	OBBE_16,
	OBBE_17,
	OBBE_18,
	OBBE_19,
	OBBE_ONSTRING_HELI,

	OBBE_INVALID
};

// abbreviate a few things
#define PLAYER (World_Players[World_PlayerInFocus].m_pPed)
// NB: removed explicit TheCamera from all functions

CCamera TheCamera;
#ifdef PC_PLAYER_CONTROLS
bool Camera_m_bUseMouse3rdPerson = true;
#else
bool Camera_m_bUseMouse3rdPerson = false;
#endif
bool bDidWeProcessAnyCinemaCam;
static bool bSwitchedToObbeCam;
float Camera_m_fMouseAccelHorzntl;
float Camera_m_fMouseAccelVertical;
float Camera_m_f3rdPersonCHairMultX;
float Camera_m_f3rdPersonCHairMultY;

#ifdef IMPROVED_CAMERA
#define KEYJUSTDOWN(k) Input_GetIsKeyboardKeyJustDown((RsKeyCodes)k) // rouz edit (ChatGPT)
#define KEYDOWN(k) Input_GetIsKeyboardKeyDown((RsKeyCodes)k) // rouz edit (ChatGPT)
#define CTRLJUSTDOWN(key) \
	       ((KEYDOWN(rsLCTRL) || KEYDOWN(rsRCTRL)) && KEYJUSTDOWN((RsKeyCodes)key) || \
	        (KEYJUSTDOWN(rsLCTRL) || KEYJUSTDOWN(rsRCTRL)) && KEYDOWN((RsKeyCodes)key))
#define CTRLDOWN(key) ((KEYDOWN(rsLCTRL) || KEYDOWN(rsRCTRL)) && KEYDOWN((RsKeyCodes)key))
#endif

const float ZOOM_ONE_DISTANCE[] = { -0.6f, 0.05f, -3.2f, 0.05f, -2.41f };
const float ZOOM_TWO_DISTANCE[] = { 1.9f, 1.4f, 0.65f, 1.9f, 6.49f };
const float ZOOM_THREE_DISTANCE[] = { 15.9f, 15.9f, 15.9f, 15.9f, 25.25f };

#ifdef FREE_CAM
const float LCS_ZOOM_ONE_DISTANCE[] = { -1.0f, -0.2f, -3.2f, 0.05f, -2.41f };
const float LCS_ZOOM_TWO_DISTANCE[] = { 2.0f, 2.2f, 1.65f, 2.9f, 6.49f };
const float LCS_ZOOM_THREE_DISTANCE[] = { 6.0f, 6.0f, 15.9f, 15.9f, 15.0f };
#endif

static CVector
NormalisedHorizontal(CVector v)
{
	CVector out;

	General_NormalisedHorizontal(&v, &out);
	return V3(out.x, out.y, out.z);
}

void
Camera_Init(void)
{
	memset((&TheCamera), 0, sizeof(CCamera));	// this is fine, no vtable
	TheCamera.m_pRwCamera = nil;
	TheCamera.m_bPlayerWasOnBike = false;
	TheCamera.m_1rstPersonRunCloseToAWall = false;
	TheCamera.m_fPositionAlongSpline = 0.0f;
	TheCamera.m_bCameraJustRestored = false;
	Cam_Init(&TheCamera.Cams[0]);
	Cam_Init(&TheCamera.Cams[1]);
	Cam_Init(&TheCamera.Cams[2]);
	TheCamera.Cams[0].Mode = CAMERA_MODE_FOLLOWPED;
	TheCamera.Cams[1].Mode = CAMERA_MODE_FOLLOWPED;
	TheCamera.m_bEnable1rstPersonCamCntrlsScript = false;
	TheCamera.m_bAllow1rstPersonWeaponsCamera = false;
	TheCamera.m_bVehicleSuspenHigh = false;
	TheCamera.Cams[0].m_fMinRealGroundDist = 1.85f;
	// TODO: what weird value is this?
	TheCamera.Cams[0].m_fTargetCloseInDist = 2.0837801f - TheCamera.Cams[0].m_fMinRealGroundDist;
	TheCamera.Cams[0].m_fTargetZoomGroundOne = 0.25f;
	TheCamera.Cams[0].m_fTargetZoomGroundTwo = 1.5f;
	TheCamera.Cams[0].m_fTargetZoomGroundThree = 4.0f;
	TheCamera.Cams[0].m_fTargetZoomOneZExtra = -0.14f;
	TheCamera.Cams[0].m_fTargetZoomTwoZExtra = 0.16f;
	TheCamera.Cams[0].m_fTargetZoomThreeZExtra = 0.25f;
	// TODO: another weird value
	TheCamera.Cams[0].m_fTargetZoomZCloseIn = 0.90040702f;
	TheCamera.m_bMoveCamToAvoidGeom = false;
	Camera_ClearPlayerWeaponMode();
	TheCamera.m_bInATunnelAndABigVehicle = false;
	TheCamera.m_iModeObbeCamIsInForCar = OBBE_INVALID;
	TheCamera.Cams[0].CamTargetEntity = nil;
	TheCamera.Cams[1].CamTargetEntity = nil;
	TheCamera.Cams[2].CamTargetEntity = nil;
	TheCamera.Cams[0].m_fCamBufferedHeight = 0.0f;
	TheCamera.Cams[0].m_fCamBufferedHeightSpeed = 0.0f;
	TheCamera.Cams[1].m_fCamBufferedHeight = 0.0f;
	TheCamera.Cams[1].m_fCamBufferedHeightSpeed = 0.0f;
	TheCamera.Cams[0].m_bCamLookingAtVector = false;
	TheCamera.Cams[1].m_bCamLookingAtVector = false;
	TheCamera.Cams[2].m_bCamLookingAtVector = false;
	TheCamera.Cams[0].m_fPlayerVelocity = 0.0f;
	TheCamera.Cams[1].m_fPlayerVelocity = 0.0f;
	TheCamera.Cams[2].m_fPlayerVelocity = 0.0f;
	TheCamera.m_bHeadBob = false;
	TheCamera.m_fFractionInterToStopMoving = 0.25f;
	TheCamera.m_fFractionInterToStopCatchUp = 0.75f;
	TheCamera.m_fGaitSwayBuffer = 0.85f;
	TheCamera.m_bScriptParametersSetForInterPol = false;
	TheCamera.m_uiCamShakeStart = 0;
	TheCamera.m_fCamShakeForce = 0.0f;
	TheCamera.m_iModeObbeCamIsInForCar = OBBE_INVALID;
	TheCamera.m_bIgnoreFadingStuffForMusic = false;
	TheCamera.m_bWaitForInterpolToFinish = false;
	TheCamera.pToGarageWeAreIn = nil;
	TheCamera.pToGarageWeAreInForHackAvoidFirstPerson = nil;
	TheCamera.m_bPlayerIsInGarage = false;
	TheCamera.m_bJustCameOutOfGarage = false;
	TheCamera.m_fNearClipScript = DEFAULT_NEAR;
	TheCamera.m_bUseNearClipScript = false;
	TheCamera.m_vecDoingSpecialInterPolation = false;
	TheCamera.m_bAboveGroundTrainNodesLoaded = false;
	TheCamera.m_bBelowGroundTrainNodesLoaded = false;
	TheCamera.m_WideScreenOn = false;
	TheCamera.m_fFOV_Wide_Screen = 0.0f;
	TheCamera.m_bRestoreByJumpCut = false;
	TheCamera.CarZoomIndicator = CAM_ZOOM_2;
	TheCamera.PedZoomIndicator = CAM_ZOOM_2;
	TheCamera.CarZoomValueSmooth = 0.0f;
	TheCamera.m_fPedZoomValueSmooth = 0.0f;
	TheCamera.pTargetEntity = nil;
	if(FindPlayerVehicle())
		TheCamera.pTargetEntity = (CEntity*)FindPlayerVehicle();
	else
		TheCamera.pTargetEntity = (CEntity*)World_Players[World_PlayerInFocus].m_pPed;
	TheCamera.m_bInitialNodeFound = false;
	TheCamera.m_ScreenReductionPercentage = 0.0f;
	TheCamera.m_ScreenReductionSpeed = 0.0f;
	TheCamera.m_WideScreenOn = false;
	TheCamera.m_bWantsToSwitchWidescreenOff = false;
	TheCamera.WorldViewerBeingUsed = false;
	TheCamera.PlayerExhaustion = 1.0f;
	DebugCamMode = CAMERA_MODE_NONE;
	TheCamera.m_PedOrientForBehindOrInFront = 0.0f;
	if(!(*Frontend_GetWantToRestartPtr())){
		TheCamera.m_bFading = false;
		Draw_FadeValue = 0;
		TheCamera.m_fFLOATingFade = 0.0f;
		TheCamera.m_bMusicFading = false;
		TheCamera.m_fTimeToFadeMusic = 0.0f;
		TheCamera.m_fFLOATingFadeMusic = 0.0f;
		Camera_m_fMouseAccelVertical = 0.003f;
		Camera_m_fMouseAccelHorzntl = 0.0025f;
	}
	if((*Frontend_GetWantToRestartPtr()))
		TheCamera.m_fTimeToFadeMusic = 0.0f;
	TheCamera.m_bStartingSpline = false;
	TheCamera.m_iTypeOfSwitch = INTERPOLATION;
	TheCamera.m_bUseScriptZoomValuePed = false;
	TheCamera.m_bUseScriptZoomValueCar = false;
	TheCamera.m_fPedZoomValueScript = 0.0f;
	TheCamera.m_fCarZoomValueScript = 0.0f;
	TheCamera.m_bUseSpecialFovTrain = false;
	TheCamera.m_fFovForTrain = 70.0f;	// or DefaultFOV from Cam.cpp
	TheCamera.m_iModeToGoTo = CAMERA_MODE_FOLLOWPED;
	TheCamera.m_bJust_Switched = false;
	TheCamera.m_bUseTransitionBeta = false;
	MatrixMath_SetScale(CAMMAT->f, 1.0f);
	TheCamera.m_bTargetJustBeenOnTrain = false;
	TheCamera.m_bInitialNoNodeStaticsSet = false;
	TheCamera.m_uiLongestTimeInMill = 5000;
	TheCamera.m_uiTimeLastChange = 0;
	TheCamera.m_uiTimeWeEnteredIdle = 0;
	TheCamera.m_bIdleOn = false;
	TheCamera.m_uiTimeWeLeftIdle_StillNoInput = 0;
	TheCamera.m_uiTimeWeEnteredIdle = 0;
	TheCamera.LODDistMultiplier = 1.0f;
	TheCamera.m_bCamDirectlyBehind = false;
	TheCamera.m_bCamDirectlyInFront = false;
	TheCamera.m_motionBlur = 0;
	TheCamera.m_bGarageFixedCamPositionSet = false;
	Camera_SetMotionBlur(255, 255, 255, 0, 0);
	TheCamera.m_bCullZoneChecksOn = false;
	TheCamera.m_bFailedCullZoneTestPreviously = false;
	TheCamera.m_iCheckCullZoneThisNumFrames = 6;
	TheCamera.m_iZoneCullFrameNumWereAt = 0;
	TheCamera.m_CameraAverageSpeed = 0.0f;
	TheCamera.m_CameraSpeedSoFar = 0.0f;
	TheCamera.m_PreviousCameraPosition = V3(0.0f, 0.0f, 0.0f);
	TheCamera.m_iWorkOutSpeedThisNumFrames = 4;
	TheCamera.m_iNumFramesSoFar = 0;
	TheCamera.m_bJustInitalised = true;
	TheCamera.m_uiTransitionState = 0;
	TheCamera.m_uiTimeTransitionStart = 0;
	TheCamera.m_bLookingAtPlayer = true;
	Camera_m_f3rdPersonCHairMultX = 0.53f;
	Camera_m_f3rdPersonCHairMultY = 0.4f;
	TheCamera.m_fAvoidTheGeometryProbsTimer = 0.0f;
	TheCamera.m_nAvoidTheGeometryProbsDirn = 0;
}

//+ rouz edit (Claude)
// The entity the camera followed last frame and where it was, so a switch between camera modes can move along with it
static CEntity *gTransitionTarget;
static CVector gTransitionTargetPos;

// Moves the start of a switch between camera modes by an offset
static void
ShiftTransitionStart(CVector d)
{
	TheCamera.m_cvecStartingSourceForInterPol = VAdd(TheCamera.m_cvecStartingSourceForInterPol, d);
	TheCamera.m_cvecStartingTargetForInterPol = VAdd(TheCamera.m_cvecStartingTargetForInterPol, d);
	TheCamera.m_vecSourceWhenInterPol = VAdd(TheCamera.m_vecSourceWhenInterPol, d);
	TheCamera.m_vecTargetWhenInterPol = VAdd(TheCamera.m_vecTargetWhenInterPol, d);
}
//- rouz edit (Claude)

void
Camera_Process(void)
{
	// static bool InterpolatorNotInitialised = true;	// unused
	static float PlayerMinDist = 1.3f;
	static bool WasPreviouslyInterSyhonFollowPed = false;	// only written
	float FOV = 0.0f;
	float oldBeta, newBeta;
	float deltaBeta = 0.0f;
	bool lookLRBVehicle = false;
	CVector CamFront, CamUp, CamRight, CamSource, Target;

	TheCamera.m_bJust_Switched = false;
	TheCamera.m_RealPreviousCameraPosition = CAMPOS;

	// Update target entity
	if(TheCamera.m_bLookingAtPlayer || TheCamera.m_bTargetJustBeenOnTrain || TheCamera.WhoIsInControlOfTheCamera == CAMCONTROL_OBBE)
		Camera_UpdateTargetEntity();
	if(TheCamera.pTargetEntity == nil)
		TheCamera.pTargetEntity = (CEntity*)FindPlayerPed();
	if(TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity == nil)
		TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity = TheCamera.pTargetEntity;
	if(TheCamera.Cams[(TheCamera.ActiveCam+1)%2].CamTargetEntity == nil)
		TheCamera.Cams[(TheCamera.ActiveCam+1)%2].CamTargetEntity = TheCamera.pTargetEntity;

	Camera_CamControl();
	if(TheCamera.m_bFading)
		Camera_ProcessFade();
	if(TheCamera.m_bMusicFading)
		Camera_ProcessMusicFade();
	if(TheCamera.m_WideScreenOn)
		Camera_ProcessWideScreenOn();

#ifndef MASTER
#ifdef IMPROVED_CAMERA
	if(Pad_GetCircleJustDown(Pad_GetPad(1)) || CTRLJUSTDOWN('B')){
#else
	if(Pad_GetCircleJustDown(Pad_GetPad(1))){
#endif
		TheCamera.WorldViewerBeingUsed = !TheCamera.WorldViewerBeingUsed;
		if(TheCamera.WorldViewerBeingUsed)
			Camera_InitialiseCameraForDebugMode();
		else
			Input_mapPadOneToPadTwo = false; // rouz edit (ChatGPT)
	}
#endif

	RwCameraSetNearClipPlane(Scene.camera, DEFAULT_NEAR);

	// Delegate the angle of the vector to the C implementation
	oldBeta = Camera_BetaOfVector(TheCamera.Cams[TheCamera.ActiveCam].Front.x, TheCamera.Cams[TheCamera.ActiveCam].Front.y);

	Cam_Process(&TheCamera.Cams[TheCamera.ActiveCam]);
	Cam_ProcessSpecialHeightRoutines(&TheCamera.Cams[TheCamera.ActiveCam]);

	// Delegate the angle of the vector to the C implementation
	newBeta = Camera_BetaOfVector(TheCamera.Cams[TheCamera.ActiveCam].Front.x, TheCamera.Cams[TheCamera.ActiveCam].Front.y);


	// Stop transition when it's done
	if(TheCamera.m_uiTransitionState != 0){
		if((*Timer_GetTimeInMilliseconds()) > TheCamera.m_uiTransitionDuration + TheCamera.m_uiTimeTransitionStart || 0 /*rouz edit*/) {
			TheCamera.m_uiTransitionState = 0;
			TheCamera.m_vecDoingSpecialInterPolation = false;
			TheCamera.m_bWaitForInterpolToFinish = false;
		}
	}

	if(TheCamera.m_bUseNearClipScript)
		RwCameraSetNearClipPlane(Scene.camera, TheCamera.m_fNearClipScript);

	deltaBeta = newBeta - oldBeta;
	// Delegate the wrap of the angle to the C implementation
	CameraMath_MakeAngleLessThan180(&deltaBeta);
	if(General_AbsAbove(deltaBeta, 0.3f))
		TheCamera.m_bJust_Switched = true;

#ifndef MASTER
	// Debug stuff
	if(!gbModelViewer)
		Cam_PrintMode(&TheCamera.Cams[TheCamera.ActiveCam]);	// actually missing in VC
	if(TheCamera.WorldViewerBeingUsed)
		Cam_Process(&TheCamera.Cams[2]);
#endif

	if(TheCamera.Cams[TheCamera.ActiveCam].DirectionWasLooking != LOOKING_FORWARD && (ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_VEHICLE))
		lookLRBVehicle = true;

	//+ rouz edit (Claude)
	// A switch between camera modes that follows the player starts from where the old camera was next to the player rather than
	// from a spot in the world, so the camera doesn't fall far behind to catch up again when leaving a fast vehicle
	if(TheCamera.pTargetEntity && TheCamera.pTargetEntity == gTransitionTarget && TheCamera.m_uiTransitionState != 0 && TheCamera.m_bLookingAtPlayer)
		ShiftTransitionStart(VSub(EntityPos(TheCamera.pTargetEntity), gTransitionTargetPos));
	gTransitionTarget = TheCamera.pTargetEntity;
	if(gTransitionTarget)
		gTransitionTargetPos = EntityPos(gTransitionTarget);
	//- rouz edit (Claude)

	if(TheCamera.m_uiTransitionState != 0 && !lookLRBVehicle){
		// Process transition

		uint32 currentTime = (*Timer_GetTimeInMilliseconds()) - TheCamera.m_uiTimeTransitionStart;
		if(currentTime >= TheCamera.m_uiTransitionDuration)
			currentTime = TheCamera.m_uiTransitionDuration;
		float fractionInter = (float) currentTime / TheCamera.m_uiTransitionDuration;
		float fractionInterTarget = (float) currentTime / TheCamera.m_uiTransitionDurationTargetCoors;
		// Delegate the limit to the C implementation
		fractionInterTarget = General_ClampFloat(fractionInterTarget, 0.0f, 1.0f);

		// Interpolate target separately
		if(fractionInterTarget <= TheCamera.m_fFractionInterToStopMovingTarget){
			// Delegate the smoothed fraction of the transition to the C implementation
			float inter = Camera_SmoothInterpolation(TheCamera.m_fFractionInterToStopMovingTarget - fractionInterTarget, TheCamera.m_fFractionInterToStopMovingTarget);

			TheCamera.m_vecTargetWhenInterPol = VAdd(TheCamera.m_cvecStartingTargetForInterPol, VScale(TheCamera.m_cvecTargetSpeedAtStartInter, inter)); // rouz edit (Claude)
			Target = TheCamera.m_vecTargetWhenInterPol;
		}else if(fractionInterTarget > TheCamera.m_fFractionInterToStopMovingTarget){
			// Delegate the smoothed fraction of the transition to the C implementation
			float inter = Camera_SmoothInterpolation(fractionInterTarget - TheCamera.m_fFractionInterToStopMovingTarget, TheCamera.m_fFractionInterToStopCatchUpTarget);

			if(TheCamera.m_fFractionInterToStopMovingTarget == 0.0f)
				TheCamera.m_vecTargetWhenInterPol = TheCamera.m_cvecStartingTargetForInterPol;
			Target = VAdd(TheCamera.m_vecTargetWhenInterPol, VScale(VSub(TheCamera.Cams[TheCamera.ActiveCam].m_cvecTargetCoorsForFudgeInter, TheCamera.m_vecTargetWhenInterPol), inter)); // rouz edit (Claude)
		}

		if(fractionInter <= TheCamera.m_fFractionInterToStopMoving){
			// Delegate the smoothed fraction of the transition to the C implementation
			float inter = Camera_SmoothInterpolation(TheCamera.m_fFractionInterToStopMoving - fractionInter, TheCamera.m_fFractionInterToStopMoving);

			TheCamera.m_vecSourceWhenInterPol = VAdd(TheCamera.m_cvecStartingSourceForInterPol, VScale(TheCamera.m_cvecSourceSpeedAtStartInter, inter)); // rouz edit (Claude)

			if(TheCamera.m_bLookingAtPlayer){
				CVector ToCam = VSub(TheCamera.m_vecSourceWhenInterPol, Target); // rouz edit (Claude)
				if(VMag2D(ToCam) < PlayerMinDist){
					float beta = General_GetATanOfXY(ToCam.x, ToCam.y);
					// Delegate the offset of the camera to the C implementation
					float orbitX, orbitY;
					Camera_OrbitOffset(PlayerMinDist, beta, &orbitX, &orbitY);
					CamSource.x = Target.x + orbitX;
					CamSource.y = Target.y + orbitY;
				}
			}

			TheCamera.m_vecUpWhenInterPol = VAdd(TheCamera.m_cvecStartingUpForInterPol, VScale(TheCamera.m_cvecUpSpeedAtStartInter, inter)); // rouz edit (Claude)
			TheCamera.m_fFOVWhenInterPol = TheCamera.m_fStartingFOVForInterPol + inter*TheCamera.m_fFOVSpeedAtStartInter;

			CamSource = TheCamera.m_vecSourceWhenInterPol;
			CamFront = VSub(Target, CamSource); // rouz edit (Claude)
			Camera_StoreValuesDuringInterPol(&CamSource, &TheCamera.m_vecTargetWhenInterPol, &TheCamera.m_vecUpWhenInterPol, &TheCamera.m_fFOVWhenInterPol);
			CamFront = VNormalise(CamFront);
			if(TheCamera.m_bLookingAtPlayer)
				CamUp = V3(0.0f, 0.0f, 1.0f);
			else
				CamUp = TheCamera.m_vecUpWhenInterPol;
			CamUp = VNormalise(CamUp);

			if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_TOPDOWN || TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_TOP_DOWN_PED){
				// Delegate the top-down camera basis to the C implementation
				{
					CVector fOut;

					Camera_TopDownBasis(&CamFront, &fOut, &CamRight, &CamUp);
					CamFront = V3(fOut.x, fOut.y, fOut.z);
				}
			}else{
				// Delegate the camera basis to the C implementation
				{
					CVector fOut;
					CVector uOut;

					Camera_OrthonormalBasis(&CamFront, &CamUp, &fOut, &CamRight, &uOut);
					CamFront = V3(fOut.x, fOut.y, fOut.z);
					CamUp = V3(uOut.x, uOut.y, uOut.z);
				}
			}
			FOV = TheCamera.m_fFOVWhenInterPol;
		}else if(fractionInter > TheCamera.m_fFractionInterToStopMoving && fractionInter <= 1.0f){
			// Delegate the smoothed fraction of the transition to the C implementation
			float inter = Camera_SmoothInterpolation(fractionInter - TheCamera.m_fFractionInterToStopMoving, TheCamera.m_fFractionInterToStopCatchUp);

			CamSource = VAdd(TheCamera.m_vecSourceWhenInterPol, VScale(VSub(TheCamera.Cams[TheCamera.ActiveCam].Source, TheCamera.m_vecSourceWhenInterPol), inter)); // rouz edit (Claude)

			if(TheCamera.m_bLookingAtPlayer){
				CVector ToCam = VSub(TheCamera.m_vecSourceWhenInterPol, Target); // rouz edit (Claude)
				if(VMag2D(ToCam) < PlayerMinDist){
					float beta = General_GetATanOfXY(ToCam.x, ToCam.y);
					// Delegate the offset of the camera to the C implementation
					float orbitX, orbitY;
					Camera_OrbitOffset(PlayerMinDist, beta, &orbitX, &orbitY);
					CamSource.x = Target.x + orbitX;
					CamSource.y = Target.y + orbitY;
				}
			}

			FOV = TheCamera.m_fFOVWhenInterPol + inter*(TheCamera.Cams[TheCamera.ActiveCam].FOV - TheCamera.m_fFOVWhenInterPol);
			CamUp = VAdd(TheCamera.m_vecUpWhenInterPol, VScale(VSub(TheCamera.Cams[TheCamera.ActiveCam].Up, TheCamera.m_vecUpWhenInterPol), inter)); // rouz edit (Claude)
			deltaBeta = TheCamera.Cams[TheCamera.ActiveCam].m_fTrueBeta - TheCamera.m_fBetaWhenInterPol;
			CameraMath_MakeAngleLessThan180(&deltaBeta);

			CamFront = VSub(Target, CamSource); // rouz edit (Claude)
			Camera_StoreValuesDuringInterPol(&CamSource, &Target, &CamUp, &FOV);
			CamFront = VNormalise(CamFront);
			if(TheCamera.m_bLookingAtPlayer)
				CamUp = V3(0.0f, 0.0f, 1.0f);

			if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_TOPDOWN || TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_TOP_DOWN_PED){
				// Delegate the top-down camera basis to the C implementation
				{
					CVector fOut;

					Camera_TopDownBasis(&CamFront, &fOut, &CamRight, &CamUp);
					CamFront = V3(fOut.x, fOut.y, fOut.z);
				}
			}else{
				// Delegate the camera basis to the C implementation
				{
					CVector fOut;
					CVector uOut;

					Camera_OrthonormalBasis(&CamFront, &CamUp, &fOut, &CamRight, &uOut);
					CamFront = V3(fOut.x, fOut.y, fOut.z);
					CamUp = V3(uOut.x, uOut.y, uOut.z);
				}
			}
#ifndef FIX_BUGS
			// BUG: FOV was already interpolated but m_fFOVWhenInterPol was not
			FOV = TheCamera.m_fFOVWhenInterPol;
#endif
		}

		CVector Dist = VSub(CamSource, Target); // rouz edit (Claude)
		float DistOnGround = VMag2D(Dist);
		float Alpha = General_GetATanOfXY(DistOnGround, Dist.z);
		float Beta = General_GetATanOfXY(Dist.x, Dist.y);
		Cam_KeepTrackOfTheSpeed(&TheCamera.Cams[TheCamera.ActiveCam], &CamSource, &Target, &CamUp, Alpha, Beta, FOV);
	}else{
		// No transition, take Cam values directly
#ifndef MASTER
		if(TheCamera.WorldViewerBeingUsed){
			CamSource = TheCamera.Cams[2].Source;
			CamFront = TheCamera.Cams[2].Front;
			CamUp = TheCamera.Cams[2].Up;
			FOV = TheCamera.Cams[2].FOV;
		}else
#endif
		{
			CamSource = TheCamera.Cams[TheCamera.ActiveCam].Source;
			CamUp = TheCamera.Cams[TheCamera.ActiveCam].Up;
			if(TheCamera.m_bMoveCamToAvoidGeom){
				CamSource = VAdd(CamSource, TheCamera.m_vecClearGeometryVec); // rouz edit (Claude)
				CamFront = VSub(TheCamera.Cams[TheCamera.ActiveCam].m_cvecTargetCoorsForFudgeInter, CamSource); // rouz edit (Claude)
				CamFront = VNormalise(CamFront);
				CVector Right = VCross(CamFront, CamUp);
				Right = VNormalise(Right);
				CamUp = VCross(Right, CamFront);
				CamUp = VNormalise(CamUp);
			}else{
				CamFront = TheCamera.Cams[TheCamera.ActiveCam].Front;
				CamUp = TheCamera.Cams[TheCamera.ActiveCam].Up;
			}
			FOV = TheCamera.Cams[TheCamera.ActiveCam].FOV;
		}
		WasPreviouslyInterSyhonFollowPed = false;	// unused
	}

	if(TheCamera.m_uiTransitionState != 0)
		if(!TheCamera.m_bLookingAtVector && TheCamera.m_bLookingAtPlayer && !CullZones_CamStairsForPlayer() && !TheCamera.m_bPlayerIsInGarage){
			CEntity *entity = nil;
			CColPoint colPoint;
			if(ProcessLineOfSight(EntityPos(TheCamera.pTargetEntity), CamSource, &colPoint, &entity, true, false, false, true, false, true, true, false)){
				CamSource = CVOf(colPoint.point);
				RwCameraSetNearClipPlane(Scene.camera, 0.05f);
			}
		}

	// Use the complete C motion-blur owner and its live shared state
	if(MBlur_Drunkness > 0.0f){
		static float DrunkAngle;

		int tableIndex = (int)(DEGTORAD(DrunkAngle)/TWOPI * PARTICLE_SIN_COS_TABLE_SIZE) & PARTICLE_SIN_COS_TABLE_SIZE-1;
		DrunkAngle += 5.0f;
#ifndef FIX_BUGS
		// This just messes up interpolation, probably not what they intended
		// and multiplying the interpolated FOV is also a bit extreme
		// so let's not do any of this nonsense
		// Use the complete C motion-blur owner and its live shared state
		TheCamera.Cams[TheCamera.ActiveCam].FOV *= (1.0f + MBlur_Drunkness);
#endif

		// Use the complete C motion-blur owner and its live shared state
		CamSource.x += -0.02f*MBlur_Drunkness * Particle_m_CosTable[tableIndex];
		// Use the complete C motion-blur owner and its live shared state
		CamSource.y += -0.02f*MBlur_Drunkness * Particle_m_SinTable[tableIndex];

		CamUp = VNormalise(CamUp);
		// Use the complete C motion-blur owner and its live shared state
		CamUp.x += 0.05f*MBlur_Drunkness * Particle_m_CosTable[tableIndex];
		// Use the complete C motion-blur owner and its live shared state
		CamUp.y += 0.05f*MBlur_Drunkness * Particle_m_SinTable[tableIndex];
		CamUp = VNormalise(CamUp);

		CamFront = VNormalise(CamFront);
		// Use the complete C motion-blur owner and its live shared state
		CamFront.x += -0.1f*MBlur_Drunkness * Particle_m_CosTable[tableIndex];
		// Use the complete C motion-blur owner and its live shared state
		CamFront.y += -0.1f*MBlur_Drunkness * Particle_m_SinTable[tableIndex];
		CamFront = VNormalise(CamFront);

		CamRight = VCross(CamFront, CamUp);
		CamRight = VNormalise(CamRight);
		CamUp = VCross(CamRight, CamFront);
		CamUp = VNormalise(CamUp);
	}

	CAMRIGHT = VCross(CamUp, CamFront);	// actually Left
	CAMFWD = CamFront;
	CAMUP = CamUp;
	CAMPOS = CamSource;

	// Process Shake
	// Delegate the strength of the shake to the C implementation
	float shakeStrength = Camera_ShakeStrength(TheCamera.m_fCamShakeForce, TheCamera.m_uiCamShakeStart, (*Timer_GetTimeInMilliseconds()));
	int shakeRand = General_GetRandomNumber();
	// Delegate the offsets of the shake to the C implementation
	CVector shakeOffsets;
	Camera_ShakeOffsets(shakeStrength, shakeRand, &shakeOffsets);
	CAMPOS.x += shakeOffsets.x;
	CAMPOS.y += shakeOffsets.y;
	CAMPOS.z += shakeOffsets.z;

	float shakeOffset = shakeStrength*0.1f;
	if(shakeOffset > 0.0f && TheCamera.m_BlurType != MOTION_BLUR_SNIPER)
		Camera_SetMotionBlurAlpha(Min((int)(shakeStrength*255.0f) + 25, 150));

	// rouz edit (ChatGPT removed upside down overexposure)
	Camera_CalculateDerivedValues();
	Draw_SetFOV(FOV);

	// Set RW camera
#ifndef MASTER
	if(TheCamera.WorldViewerBeingUsed){
		RwFrame *frame = RwCameraGetFrame(TheCamera.m_pRwCamera);
		CVector Source = TheCamera.Cams[2].Source;
		CVector Front = TheCamera.Cams[2].Front;
		CVector Up = TheCamera.Cams[2].Up;

		CAMRIGHT = VCross(Up, Front);
		CAMFWD = Front;
		CAMUP = Up;
		CAMPOS = Source;

		Draw_SetFOV(TheCamera.Cams[2].FOV);
		TheCamera.m_vecGameCamPos = TheCamera.Cams[TheCamera.ActiveCam].Source;

		*RwMatrixGetPos(RwFrameGetMatrix(frame)) = *(RwV3d*)&CAMPOS;
		*RwMatrixGetAt(RwFrameGetMatrix(frame)) = *(RwV3d*)&CAMFWD;
		*RwMatrixGetUp(RwFrameGetMatrix(frame)) = *(RwV3d*)&CAMUP;
		*RwMatrixGetRight(RwFrameGetMatrix(frame)) = *(RwV3d*)&CAMRIGHT;
		RwMatrixUpdate(RwFrameGetMatrix(frame));
		RwFrameUpdateObjects(frame);
	}else
#endif
	{
		RwFrame *frame = RwCameraGetFrame(TheCamera.m_pRwCamera);
		TheCamera.m_vecGameCamPos = CAMPOS;
		PlayerSwim_ProcessCameraFilter(CAMPOS.x, CAMPOS.y, CAMPOS.z); // rouz edit (Claude): underwater tint while swimming
		*RwMatrixGetPos(RwFrameGetMatrix(frame)) = *(RwV3d*)&CAMPOS;
		*RwMatrixGetAt(RwFrameGetMatrix(frame)) = *(RwV3d*)&CAMFWD;
		*RwMatrixGetUp(RwFrameGetMatrix(frame)) = *(RwV3d*)&CAMUP;
		*RwMatrixGetRight(RwFrameGetMatrix(frame)) = *(RwV3d*)&CAMRIGHT;
		RwMatrixUpdate(RwFrameGetMatrix(frame));
		RwFrameUpdateObjects(frame);
		RwFrameOrthoNormalize(frame);
	}

	Camera_UpdateSoundDistances();

	if(((*Timer_GetFrameCounter())&0xF) == 3)
		TheCamera.DistanceToWater = WaterLevel_CalcDistanceToWater(CAMPOS.x, CAMPOS.y);

	// LOD dist
	if(!Cutscene_IsRunning() || CutsceneMgr_UseLodMultiplier()){ // rouz edit (ChatGPT)
		bool highAltitude = false;

		if(CAMPOS.z > 55.0f && FindPlayerVehicle() && VEH(FindPlayerVehicle())->pHandling->Flags & (HANDLING_IS_HELI|HANDLING_IS_PLANE) ||
		   PED(FindPlayerPed())->m_attachedTo){
			highAltitude = true;
			// Delegate the scale for the altitude to the C implementation
			float NewNear = DEFAULT_NEAR * Camera_HighAltitudeScale(CAMPOS.z);
			if(RwCameraGetNearClipPlane(Scene.camera) >= DEFAULT_NEAR)
				RwCameraSetNearClipPlane(Scene.camera, NewNear);
		}
		// Delegate the multiplier of the draw distances to the C implementation
		TheCamera.LODDistMultiplier = Camera_LODDistMultiplier(Draw_GetFOV(), highAltitude, CAMPOS.z);
	}else
		TheCamera.LODDistMultiplier = 1.0f;
	TheCamera.GenerationDistMultiplier = TheCamera.LODDistMultiplier;
	TheCamera.LODDistMultiplier *= Renderer_ms_lodDistScale;

	Draw_SetNearClipZ(RwCameraGetNearClipPlane(TheCamera.m_pRwCamera));
	Draw_SetFarClipZ(RwCameraGetFarClipPlane(TheCamera.m_pRwCamera));

	// Keep track of speed
	if(TheCamera.m_bJustInitalised || TheCamera.m_bJust_Switched){
		TheCamera.m_PreviousCameraPosition = CAMPOS;
		TheCamera.m_bJustInitalised = false;
	}
	TheCamera.m_CameraSpeedSoFar += VMag(VSub(CAMPOS, TheCamera.m_PreviousCameraPosition)); // rouz edit (Claude)
	TheCamera.m_iNumFramesSoFar++;
	if(TheCamera.m_iNumFramesSoFar == TheCamera.m_iWorkOutSpeedThisNumFrames){
		TheCamera.m_CameraAverageSpeed = TheCamera.m_CameraSpeedSoFar / TheCamera.m_iWorkOutSpeedThisNumFrames;
		TheCamera.m_CameraSpeedSoFar = 0.0f;
		TheCamera.m_iNumFramesSoFar = 0;
	}
	TheCamera.m_PreviousCameraPosition = CAMPOS;

	if(TheCamera.Cams[TheCamera.ActiveCam].DirectionWasLooking != LOOKING_FORWARD && TheCamera.Cams[TheCamera.ActiveCam].Mode != CAMERA_MODE_TOP_DOWN_PED){
		TheCamera.Cams[TheCamera.ActiveCam].Source = TheCamera.Cams[TheCamera.ActiveCam].SourceBeforeLookBehind;
		TheCamera.Orientation += PI;
	}

	if(TheCamera.m_uiTransitionState != 0){
		int OtherCam = (TheCamera.ActiveCam+1)%2;
		if(TheCamera.Cams[OtherCam].CamTargetEntity &&
		   TheCamera.pTargetEntity && (ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_PED) &&
		   !(ENT(TheCamera.Cams[OtherCam].CamTargetEntity)->m_type == ENTITY_TYPE_VEHICLE) &&
		   TheCamera.Cams[TheCamera.ActiveCam].Mode != CAMERA_MODE_TOP_DOWN_PED && TheCamera.Cams[TheCamera.ActiveCam].DirectionWasLooking != LOOKING_FORWARD){
			TheCamera.Cams[OtherCam].Source = TheCamera.Cams[TheCamera.ActiveCam%2].SourceBeforeLookBehind;
			TheCamera.Orientation += PI;
		}
	}

	TheCamera.m_bCameraJustRestored = false;
	TheCamera.m_bMoveCamToAvoidGeom = false;
}

void
Camera_CamControl(void)
{
	static bool PlaceForFixedWhenSniperFound = false;
	static int16 ReqMode;
	bool switchByJumpCut = false;
	bool stairs = false;
	bool boatTarget = false;
	int PrevMode = TheCamera.Cams[TheCamera.ActiveCam].Mode;
	CVector targetPos;
	CVector garageCenter, garageDoorPos1, garageDoorPos2;
	CVector garageCenterToDoor, garageCamPos;
	int whichDoor;

	TheCamera.m_bObbeCinematicPedCamOn = false;
	TheCamera.m_bObbeCinematicCarCamOn = false;
	TheCamera.m_bUseTransitionBeta = false;
	TheCamera.m_bUseSpecialFovTrain = false;
	TheCamera.m_bJustCameOutOfGarage = false;
	TheCamera.m_bTargetJustCameOffTrain = false;
	TheCamera.m_bInATunnelAndABigVehicle = false;
	TheCamera.m_bJustJumpedOutOf1stPersonBecauseOfTarget = false;
	bSwitchedToObbeCam = false;

	if(TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity == nil && TheCamera.pTargetEntity == nil)
		TheCamera.pTargetEntity = (CEntity*)PLAYER;

	TheCamera.m_iZoneCullFrameNumWereAt++;
	if(TheCamera.m_iZoneCullFrameNumWereAt > TheCamera.m_iCheckCullZoneThisNumFrames)
		TheCamera.m_iZoneCullFrameNumWereAt = 1;
	TheCamera.m_bCullZoneChecksOn = TheCamera.m_iZoneCullFrameNumWereAt == TheCamera.m_iCheckCullZoneThisNumFrames;
	if(TheCamera.m_bCullZoneChecksOn)
		TheCamera.m_bFailedCullZoneTestPreviously = CullZones_CamCloseInForPlayer();

	if(TheCamera.m_bLookingAtPlayer){
		Pad_GetPad(0)->DisablePlayerControls &= ~PLAYERCONTROL_CAMERA;
		ENT(FindPlayerPed())->bIsVisible = true;
	}

	if(!Timer_GetIsPaused() && !TheCamera.m_bIdleOn){
		float CloseInCarHeightTarget = 0.0f;
		float CloseInPedHeightTarget = 0.0f;

		if(TheCamera.m_bTargetJustBeenOnTrain){
			// Getting off train
			if(!(ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_VEHICLE) || !(VEH(TheCamera.pTargetEntity)->m_vehType == VEHICLE_TYPE_TRAIN)){
				Camera_Restore();
				TheCamera.m_bTargetJustCameOffTrain = true;
				TheCamera.m_bTargetJustBeenOnTrain = false;
				Camera_SetWideScreenOff();
			}
		}

		// Vehicle target
		if((ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_VEHICLE)){
#ifdef GTA_TRAIN
			if((VEH(TheCamera.pTargetEntity)->m_vehType == VEHICLE_TYPE_TRAIN)){
				if(!TheCamera.m_bTargetJustBeenOnTrain){
					TheCamera.m_bInitialNodeFound = false;
					TheCamera.m_bInitialNoNodeStaticsSet = false;
				}
				Camera_Process_Train_Camera_Control();
			}else
#endif
			{
				if((VEH(TheCamera.pTargetEntity)->m_vehType == VEHICLE_TYPE_BOAT) && ENT(TheCamera.pTargetEntity)->m_modelIndex != MI_SKIMMER)
					boatTarget = true;

				// Change user selected mode
				if(Pad_CycleCameraModeUpJustDown(Pad_GetPad(0)) && !Replay_IsPlayingBack() && // rouz edit (ChatGPT)
				   (TheCamera.m_bLookingAtPlayer || TheCamera.WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) &&
				   !TheCamera.m_WideScreenOn){
					TheCamera.CarZoomIndicator--;
					// disable topdown here
					if(TheCamera.CarZoomIndicator == CAM_ZOOM_TOPDOWN)
						TheCamera.CarZoomIndicator--;
				}
				if(Pad_CycleCameraModeDownJustDown(Pad_GetPad(0)) && !Replay_IsPlayingBack() && // rouz edit (ChatGPT)
				   (TheCamera.m_bLookingAtPlayer || TheCamera.WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) &&
				   !TheCamera.m_WideScreenOn){
					TheCamera.CarZoomIndicator++;
					if(TheCamera.CarZoomIndicator == CAM_ZOOM_TOPDOWN)
						TheCamera.CarZoomIndicator++;
				}
				if(!TheCamera.m_bFailedCullZoneTestPreviously){
					if(TheCamera.CarZoomIndicator < CAM_ZOOM_1STPRS) TheCamera.CarZoomIndicator = CAM_ZOOM_CINEMATIC;
					else if(TheCamera.CarZoomIndicator > CAM_ZOOM_CINEMATIC) TheCamera.CarZoomIndicator = CAM_ZOOM_1STPRS;
				}

				if(TheCamera.m_bFailedCullZoneTestPreviously)
					if(TheCamera.CarZoomIndicator != CAM_ZOOM_1STPRS && TheCamera.CarZoomIndicator != CAM_ZOOM_TOPDOWN)
						ReqMode = CAMERA_MODE_CAM_ON_A_STRING;

				int vehType = VEH(TheCamera.pTargetEntity)->m_vehType;
				if((VEH(TheCamera.pTargetEntity)->m_vehType == VEHICLE_TYPE_BOAT) && ENT(TheCamera.pTargetEntity)->m_modelIndex == MI_SKIMMER)
					vehType = VEHICLE_TYPE_CAR;

				switch(vehType){
				case VEHICLE_TYPE_CAR:
				case VEHICLE_TYPE_BIKE:{
					CAttributeZone *stairsZone = nil;
					if(vehType == VEHICLE_TYPE_BIKE && CullZones_CamStairsForPlayer()){
						stairsZone = CullZones_FindZoneWithStairsAttributeForPlayer();
						if(stairsZone)
							stairs = true;
					}
					if(Garages_IsPointInAGarageCameraZone(EntityPos(TheCamera.pTargetEntity)) || stairs){
						if(!TheCamera.m_bGarageFixedCamPositionSet && TheCamera.m_bLookingAtPlayer ||
						   TheCamera.WhoIsInControlOfTheCamera == CAMCONTROL_OBBE){
							if(TheCamera.pToGarageWeAreIn || stairsZone){
								float ground;
								bool foundGround;

								if(TheCamera.pToGarageWeAreIn){
									// This is all very strange....
									// targetPos = pTargetEntity->GetPosition();	// unused
									if(TheCamera.pToGarageWeAreIn->m_pDoor1){
										whichDoor = 1;
										garageDoorPos1.x = TheCamera.pToGarageWeAreIn->m_fDoor1X;
										garageDoorPos1.y = TheCamera.pToGarageWeAreIn->m_fDoor1Y;
										garageDoorPos1.z = 0.0f;
										// targetPos.z = 0.0f;	// unused
										// (targetPos - doorPos1).Magnitude();	// unused
									}else if(TheCamera.pToGarageWeAreIn->m_pDoor2){
										whichDoor = 2;
#ifdef FIX_BUGS
										garageDoorPos2.x = TheCamera.pToGarageWeAreIn->m_fDoor2X;
										garageDoorPos2.y = TheCamera.pToGarageWeAreIn->m_fDoor2Y;
										garageDoorPos2.z = 0.0f;
#endif
									}else{
										whichDoor = 1;
										garageDoorPos1.x = EntityPos(TheCamera.pTargetEntity).x;
										garageDoorPos1.y = EntityPos(TheCamera.pTargetEntity).y;
#ifdef FIX_BUGS
										garageDoorPos1.z = 0.0f;
#else
										garageDoorPos2.z = 0.0f;
#endif
									}
								}else{
									assert(stairsZone);
									whichDoor = 1;
									garageDoorPos1 = TheCamera.Cams[TheCamera.ActiveCam].Source;
									garageCenter = V3((stairsZone->minx+stairsZone->maxx)/2.0f, (stairsZone->miny+stairsZone->maxy)/2.0f, 0.0f);
									if(VMag(VSub(garageCenter, garageDoorPos1)) > 15.0f){ // rouz edit (Claude)
										bool bClearViewOutside = true;
										// Delegate the horizontal direction to the C implementation
										CVector dirOutside = NormalisedHorizontal(VSub(EntityPos(TheCamera.pTargetEntity), garageCenter)); // rouz edit (Claude)
										float zoneDim = stairsZone->maxx - stairsZone->minx;
										if(zoneDim < stairsZone->maxy - stairsZone->miny)
											zoneDim = stairsZone->maxy - stairsZone->miny;
										zoneDim *= 2.0f;
										CVector posOutside = VAdd(EntityPos(TheCamera.pTargetEntity), VScale(dirOutside, zoneDim)); // rouz edit (Claude)
										if(!LineOfSightClear(EntityPos(TheCamera.pTargetEntity), posOutside, true, false, false, false, false, false, true)){
											posOutside = VSub(EntityPos(TheCamera.pTargetEntity), VScale(dirOutside, zoneDim)); // rouz edit (Claude)
											if(!LineOfSightClear(EntityPos(TheCamera.pTargetEntity), posOutside, true, false, false, false, false, false, true))
												bClearViewOutside = false;
										}
										if(bClearViewOutside)
											garageDoorPos1 = posOutside;
									}
								}

								if(TheCamera.pToGarageWeAreIn){
									garageCenter.x = (TheCamera.pToGarageWeAreIn->m_fInfX + TheCamera.pToGarageWeAreIn->m_fSupX) / 2; // rouz edit (Claude)
									garageCenter.y = (TheCamera.pToGarageWeAreIn->m_fInfY + TheCamera.pToGarageWeAreIn->m_fSupY) / 2; // rouz edit (Claude)
									garageCenter.z = 0.0f;
								}else{
									garageDoorPos1.z = 0.0f;
									if(stairsZone == nil)	// how can this be true?
										garageCenter = V3(EntityPos(TheCamera.pTargetEntity).x, EntityPos(TheCamera.pTargetEntity).y, 0.0f);
								}

								if(whichDoor == 1)
									garageCenterToDoor = VSub(garageDoorPos1, garageCenter); // rouz edit (Claude)
								else
									garageCenterToDoor = VSub(garageDoorPos2, garageCenter); // rouz edit (Claude)
								targetPos = EntityPos(TheCamera.pTargetEntity);
								ground = World_FindGroundZFor3DCoord(targetPos.x, targetPos.y, targetPos.z, &foundGround);
								if(!foundGround)
									ground = targetPos.z - 0.2f;
								garageCenterToDoor.z = 0.0f;
								garageCenterToDoor = VNormalise(garageCenterToDoor);
								if(whichDoor == 1){
									if(TheCamera.pToGarageWeAreIn == nil && stairsZone){
										float zoneDim = stairsZone->maxx - stairsZone->minx;
										if(zoneDim < stairsZone->maxy - stairsZone->miny)
											zoneDim = stairsZone->maxy - stairsZone->miny;
										garageCamPos = VAdd(garageCenter, VScale(garageCenterToDoor, (0.7f * zoneDim + 3.75f))); // rouz edit (Claude)
									}else
										garageCamPos = VAdd(garageDoorPos1, VScale(garageCenterToDoor, 13.0f)); // rouz edit (Claude)
								}else
									garageCamPos = VAdd(garageDoorPos2, VScale(garageCenterToDoor, 13.0f)); // rouz edit (Claude)
								garageCamPos.z = ground + 3.1f;
								Camera_SetCamPositionForFixedMode(&garageCamPos, (CVector[1]){V3(0.0f, 0.0f, 0.0f)});
								TheCamera.m_bGarageFixedCamPositionSet = true;
							}
						}

						if(Garages_CameraShouldBeOutside() && TheCamera.m_bGarageFixedCamPositionSet &&
						   (TheCamera.m_bLookingAtPlayer || TheCamera.WhoIsInControlOfTheCamera == CAMCONTROL_OBBE)){
							if(TheCamera.pToGarageWeAreIn){
								ReqMode = CAMERA_MODE_FIXED;
								TheCamera.m_bPlayerIsInGarage = true;
							}
						}else{
							if(TheCamera.m_bPlayerIsInGarage){
								TheCamera.m_bJustCameOutOfGarage = true;
								TheCamera.m_bPlayerIsInGarage = false;
							}
							ReqMode = CAMERA_MODE_CAM_ON_A_STRING;
						}
					}else{
						if(TheCamera.m_bPlayerIsInGarage){
							TheCamera.m_bJustCameOutOfGarage = true;
							TheCamera.m_bPlayerIsInGarage = false;
						}
						TheCamera.m_bGarageFixedCamPositionSet = false;
						ReqMode = CAMERA_MODE_CAM_ON_A_STRING;
					}
					break;
				}
				case VEHICLE_TYPE_BOAT:
					ReqMode = CAMERA_MODE_BEHINDBOAT;
					break;
				default: break;
				}

				int vehApp = Vehicle_GetAppearance((CVehicle*)TheCamera.pTargetEntity);
				int vehArrPos = 0;
				Camera_GetArrPosForVehicleType(vehApp, &vehArrPos);

				// Car zoom value
				if (TheCamera.CarZoomIndicator == CAM_ZOOM_1STPRS && !TheCamera.m_bPlayerIsInGarage) {
					TheCamera.CarZoomValue = 0.0f;
					ReqMode = CAMERA_MODE_1STPERSON;
				}
#ifdef FREE_CAM
				else if (Camera_bFreeCam) {
					if (TheCamera.CarZoomIndicator == CAM_ZOOM_1)
						TheCamera.CarZoomValue = LCS_ZOOM_ONE_DISTANCE[vehArrPos];
					else if (TheCamera.CarZoomIndicator == CAM_ZOOM_2)
						TheCamera.CarZoomValue = LCS_ZOOM_TWO_DISTANCE[vehArrPos];
					else if (TheCamera.CarZoomIndicator == CAM_ZOOM_3)
						TheCamera.CarZoomValue = LCS_ZOOM_THREE_DISTANCE[vehArrPos];
				}
#endif
				else if (TheCamera.CarZoomIndicator == CAM_ZOOM_1)
					TheCamera.CarZoomValue = ZOOM_ONE_DISTANCE[vehArrPos];
				else if(TheCamera.CarZoomIndicator == CAM_ZOOM_2)
					TheCamera.CarZoomValue = ZOOM_TWO_DISTANCE[vehArrPos];
				else if(TheCamera.CarZoomIndicator == CAM_ZOOM_3)
					TheCamera.CarZoomValue = ZOOM_THREE_DISTANCE[vehArrPos];

				if(TheCamera.CarZoomIndicator == CAM_ZOOM_TOPDOWN && !TheCamera.m_bPlayerIsInGarage){
					TheCamera.CarZoomValue = 1.0f;
					ReqMode = CAMERA_MODE_TOPDOWN;
				}

				// Check if we have to go into first person
				if(vehType == VEHICLE_TYPE_CAR && !TheCamera.m_bPlayerIsInGarage){
					if(CullZones_Cam1stPersonForPlayer() && 
					   CVOf(Box_GetSize(&EntityColModel(TheCamera.pTargetEntity)->boundingBox)).z >= 3.026f &&
					   TheCamera.pToGarageWeAreInForHackAvoidFirstPerson == nil){
						ReqMode = CAMERA_MODE_1STPERSON;
						TheCamera.m_bInATunnelAndABigVehicle = true;
					}
				}
				if(ReqMode == CAMERA_MODE_TOPDOWN &&
				   (CullZones_Cam1stPersonForPlayer() || CullZones_CamNoRain() || CullZones_PlayerNoRain()))
					ReqMode = CAMERA_MODE_1STPERSON;

				// Smooth zoom value - ugly code
				if(TheCamera.m_bUseScriptZoomValueCar){
					// Delegate the smoothing of the zoom to the C implementation
					TheCamera.CarZoomValueSmooth = Camera_ZoomStep(TheCamera.CarZoomValueSmooth, TheCamera.m_fCarZoomValueScript, (*Timer_GetTimeStep()));
				}else if(TheCamera.m_bFailedCullZoneTestPreviously){
					CloseInCarHeightTarget = 0.65f;
					// Delegate the smoothing of the zoom to the C implementation
					TheCamera.CarZoomValueSmooth = Camera_ZoomStep(TheCamera.CarZoomValueSmooth, -0.65f, (*Timer_GetTimeStep()));
				}else{
					// Delegate the smoothing of the zoom to the C implementation
					TheCamera.CarZoomValueSmooth = Camera_ZoomStep(TheCamera.CarZoomValueSmooth, TheCamera.CarZoomValue, (*Timer_GetTimeStep()));
				}

				WellBufferMe(CloseInCarHeightTarget, &TheCamera.Cams[TheCamera.ActiveCam].m_fCloseInCarHeightOffset, &TheCamera.Cams[TheCamera.ActiveCam].m_fCloseInCarHeightOffsetSpeed, 0.1f, 0.25f, false);

				// Fallen into water
				if(Cam_IsTargetInWater(&TheCamera.Cams[TheCamera.ActiveCam], &TheCamera.Cams[TheCamera.ActiveCam].Source) && !boatTarget &&
				   !(ENT(TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity)->m_type == ENTITY_TYPE_PED) &&
				   ENT(TheCamera.pTargetEntity)->m_modelIndex != MI_SKIMMER && ENT(TheCamera.pTargetEntity)->m_modelIndex != MI_SEASPAR)
					ReqMode = CAMERA_MODE_PLAYER_FALLEN_WATER;
			}
		}

		// Ped target
		else if((ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_PED)){
			// Change user selected mode
			if(Pad_CycleCameraModeUpJustDown(Pad_GetPad(0)) && !Replay_IsPlayingBack() && // rouz edit (ChatGPT)
			   (TheCamera.m_bLookingAtPlayer || TheCamera.WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) &&
			   !TheCamera.m_WideScreenOn && !TheCamera.m_bFailedCullZoneTestPreviously && !TheCamera.m_bFirstPersonBeingUsed){
				if(Frontend_GetControlMethod() == CONTROL_STANDARD){
					if(TheCamera.PedZoomIndicator == CAM_ZOOM_3)
						TheCamera.PedZoomIndicator = CAM_ZOOM_1;
					else
						TheCamera.PedZoomIndicator = CAM_ZOOM_3;
				}else
					TheCamera.PedZoomIndicator--;
			}
			if(Pad_CycleCameraModeDownJustDown(Pad_GetPad(0)) && !Replay_IsPlayingBack() && // rouz edit (ChatGPT)
			   (TheCamera.m_bLookingAtPlayer || TheCamera.WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) &&
			   !TheCamera.m_WideScreenOn && !TheCamera.m_bFailedCullZoneTestPreviously && !TheCamera.m_bFirstPersonBeingUsed){
				if(Frontend_GetControlMethod() == CONTROL_STANDARD){
					if(TheCamera.PedZoomIndicator == CAM_ZOOM_3)
						TheCamera.PedZoomIndicator = CAM_ZOOM_1;
					else
						TheCamera.PedZoomIndicator = CAM_ZOOM_3;
				}else
					TheCamera.PedZoomIndicator++;
			}
			// disabled top down and obbe's cam here
			if(TheCamera.PedZoomIndicator < CAM_ZOOM_1) TheCamera.PedZoomIndicator = CAM_ZOOM_3;
			else if(TheCamera.PedZoomIndicator > CAM_ZOOM_3) TheCamera.PedZoomIndicator = CAM_ZOOM_1;

			ReqMode = CAMERA_MODE_FOLLOWPED;

			// Check 1st person mode
			if((TheCamera.m_bLookingAtPlayer || TheCamera.m_bEnable1rstPersonCamCntrlsScript) && (ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_PED) &&
			   (!TheCamera.m_WideScreenOn || TheCamera.m_bEnable1rstPersonCamCntrlsScript) && !Cam_Using3rdPersonMouseCam(&TheCamera.Cams[0])
#ifdef FREE_CAM
			   && (!Camera_bFreeCam || TheCamera.m_bEnable1rstPersonCamCntrlsScript)
#endif
			   ){
				// See if we want to enter first person mode
				if(Pad_LookAroundLeftRight(Pad_GetPad(0)) || Pad_LookAroundUpDown(Pad_GetPad(0))){
					TheCamera.m_uiFirstPersonCamLastInputTime = (*Timer_GetTimeInMilliseconds());
					TheCamera.m_bFirstPersonBeingUsed = true;
				}
				if(TheCamera.m_bFirstPersonBeingUsed){
					// Or if we want to go back to 3rd person
					if(Pad_GetPedWalkLeftRight(Pad_GetPad(0)) || Pad_GetPedWalkUpDown(Pad_GetPad(0)) ||
					   Pad_GetSquare(Pad_GetPad(0)) || Pad_GetTriangle(Pad_GetPad(0)) ||
					   Pad_GetCross(Pad_GetPad(0)) || Pad_GetCircle(Pad_GetPad(0)) ||
					   (*Timer_GetTimeInMilliseconds()) - TheCamera.m_uiFirstPersonCamLastInputTime > 2850.0f){
						TheCamera.m_bFirstPersonBeingUsed = false;
					}else if(Pad_TargetJustDown(Pad_GetPad(0))){
						TheCamera.m_bFirstPersonBeingUsed = false;
						TheCamera.m_bJustJumpedOutOf1stPersonBecauseOfTarget = true;
					}
				}
			}else
				TheCamera.m_bFirstPersonBeingUsed = false;

			if(!Ped_IsPedInControl((CEntity*)FindPlayerPed()) || PLAYERDATA(FindPlayerPed())->m_fMoveSpeed > 0.0f)
				TheCamera.m_bFirstPersonBeingUsed = false;
			if(TheCamera.m_bFirstPersonBeingUsed){
				ReqMode = CAMERA_MODE_1STPERSON;
				Pad_GetPad(0)->DisablePlayerControls |= PLAYERCONTROL_CAMERA;
			}

			// Zoom value
			if(TheCamera.PedZoomIndicator == CAM_ZOOM_1)
				TheCamera.m_fPedZoomValue = 0.25f;
			else if(TheCamera.PedZoomIndicator == CAM_ZOOM_2)
				TheCamera.m_fPedZoomValue = 1.5f;
			else if(TheCamera.PedZoomIndicator == CAM_ZOOM_3)
				TheCamera.m_fPedZoomValue = 2.9f;

			// Smooth zoom value - ugly code
			if(TheCamera.m_bUseScriptZoomValuePed){
				// Delegate the smoothing of the zoom to the C implementation
				TheCamera.m_fPedZoomValueSmooth = Camera_ZoomStep(TheCamera.m_fPedZoomValueSmooth, TheCamera.m_fPedZoomValueScript, (*Timer_GetTimeStep()));
			}else if(TheCamera.m_bFailedCullZoneTestPreviously){
				static float PedZoomedInVal = 0.5f;
				CloseInPedHeightTarget = 0.7f;
				// Delegate the smoothing of the zoom to the C implementation
				TheCamera.m_fPedZoomValueSmooth = Camera_ZoomStep(TheCamera.m_fPedZoomValueSmooth, PedZoomedInVal, (*Timer_GetTimeStep()));
			}else{
				// Delegate the smoothing of the zoom to the C implementation
				TheCamera.m_fPedZoomValueSmooth = Camera_ZoomStep(TheCamera.m_fPedZoomValueSmooth, TheCamera.m_fPedZoomValue, (*Timer_GetTimeStep()));
				if(TheCamera.PedZoomIndicator == CAM_ZOOM_3 && TheCamera.m_fPedZoomValue == 0.0f)
					TheCamera.m_fPedZoomValueSmooth = TheCamera.m_fPedZoomValue;
			}

			WellBufferMe(CloseInPedHeightTarget, &TheCamera.Cams[TheCamera.ActiveCam].m_fCloseInPedHeightOffset, &TheCamera.Cams[TheCamera.ActiveCam].m_fCloseInPedHeightOffsetSpeed, 0.1f, 0.025f, false);

			// Check if entering fight cam
			if(!TheCamera.m_bFirstPersonBeingUsed){
				if(PED(FindPlayerPed())->m_nPedState == PED_FIGHT && !Camera_m_bUseMouse3rdPerson)
					ReqMode = CAMERA_MODE_FIGHT_CAM;
				if(PedWeapon(TheCamera.pTargetEntity)->m_eWeaponType == WEAPONTYPE_BASEBALLBAT &&
				   PED(FindPlayerPed())->m_nPedState == PED_ATTACK && !Camera_m_bUseMouse3rdPerson)
					ReqMode = CAMERA_MODE_FIGHT_CAM;
			}

			// Garage cam
			CAttributeZone *stairsZone = nil;
			if(CullZones_CamStairsForPlayer()){
				stairsZone = CullZones_FindZoneWithStairsAttributeForPlayer();
				if(stairsZone)
					stairs = true;
			}
			if(Garages_IsPointInAGarageCameraZone(EntityPos(TheCamera.pTargetEntity)) && !Camera_m_bUseMouse3rdPerson || stairs){
				if(!TheCamera.m_bGarageFixedCamPositionSet && TheCamera.m_bLookingAtPlayer){
					if(TheCamera.pToGarageWeAreIn || stairs){
						float ground;
						bool foundGround;

						if(TheCamera.pToGarageWeAreIn){
							// targetPos = pTargetEntity->GetPosition();	// unused
							if(TheCamera.pToGarageWeAreIn->m_pDoor1){
								whichDoor = 1;
								garageDoorPos1.x = TheCamera.pToGarageWeAreIn->m_fDoor1X;
								garageDoorPos1.y = TheCamera.pToGarageWeAreIn->m_fDoor1Y;
								garageDoorPos1.z = 0.0f;
								// targetPos.z = 0.0f;	// unused
								// (targetPos - doorPos1).Magnitude();	// unused
							}else if(TheCamera.pToGarageWeAreIn->m_pDoor2){
								whichDoor = 2;
#ifdef FIX_BUGS
								garageDoorPos2.x = TheCamera.pToGarageWeAreIn->m_fDoor2X;
								garageDoorPos2.y = TheCamera.pToGarageWeAreIn->m_fDoor2Y;
								garageDoorPos2.z = 0.0f;
#endif
							}else{
								whichDoor = 1;
								garageDoorPos1.x = EntityPos(TheCamera.pTargetEntity).x;
								garageDoorPos1.y = EntityPos(TheCamera.pTargetEntity).y;
#ifdef FIX_BUGS
								garageDoorPos1.z = 0.0f;
#else
								garageDoorPos2.z = 0.0f;
#endif
							}
						}else{
							whichDoor = 1;
							garageDoorPos1 = TheCamera.Cams[TheCamera.ActiveCam].Source;

							if(stairsZone){	// always true
								garageCenter = V3((stairsZone->minx+stairsZone->maxx)/2, (stairsZone->miny+stairsZone->maxy)/2, 0.0f);
								if(EntityPos(TheCamera.pTargetEntity).x > 376.0f && EntityPos(TheCamera.pTargetEntity).x < 383.0f &&
								   EntityPos(TheCamera.pTargetEntity).y > -496.0f && EntityPos(TheCamera.pTargetEntity).y < -489.0f &&
								   EntityPos(TheCamera.pTargetEntity).z > 11.6f && EntityPos(TheCamera.pTargetEntity).z < 13.6f){
									garageDoorPos1 = V3(382.6f, -489.6f, 13.1f);
								}else{
									bool bClearViewOutside = true;
									// Delegate the horizontal direction to the C implementation
									CVector dirOutside = NormalisedHorizontal(VSub(EntityPos(TheCamera.pTargetEntity), garageCenter)); // rouz edit (Claude)
									float zoneDim = stairsZone->maxx - stairsZone->minx;
									if(zoneDim < stairsZone->maxy - stairsZone->miny)
										zoneDim = stairsZone->maxy - stairsZone->miny;
									zoneDim *= 2.0f;
									CVector posOutside = VAdd(EntityPos(TheCamera.pTargetEntity), VScale(dirOutside, zoneDim)); // rouz edit (Claude)
									if(!LineOfSightClear(EntityPos(TheCamera.pTargetEntity), posOutside, true, false, false, false, false, false, true)){
										posOutside = VSub(EntityPos(TheCamera.pTargetEntity), VScale(dirOutside, zoneDim)); // rouz edit (Claude)
										if(!LineOfSightClear(EntityPos(TheCamera.pTargetEntity), posOutside, true, false, false, false, false, false, true))
											bClearViewOutside = false;
									}
									if(bClearViewOutside)
										garageDoorPos1 = posOutside;
								}
							}
						}

						if(TheCamera.pToGarageWeAreIn){
							garageCenter.x = (TheCamera.pToGarageWeAreIn->m_fInfX + TheCamera.pToGarageWeAreIn->m_fSupX) / 2; // rouz edit (Claude)
							garageCenter.y = (TheCamera.pToGarageWeAreIn->m_fInfY + TheCamera.pToGarageWeAreIn->m_fSupY) / 2; // rouz edit (Claude)
							garageCenter.z = 0.0f;
						}else{
							garageDoorPos1.z = 0.0f;
							if(!stairs)	// how can this be true?
								garageCenter = V3(EntityPos(TheCamera.pTargetEntity).x, EntityPos(TheCamera.pTargetEntity).y, 0.0f);
						}
						if(whichDoor == 1)
							garageCenterToDoor = VSub(garageDoorPos1, garageCenter); // rouz edit (Claude)
						else
							garageCenterToDoor = VSub(garageDoorPos2, garageCenter); // rouz edit (Claude)
						targetPos = EntityPos(TheCamera.pTargetEntity);
						ground = World_FindGroundZFor3DCoord(targetPos.x, targetPos.y, targetPos.z, &foundGround);
						if(!foundGround)
							ground = targetPos.z - 0.2f;
						garageCenterToDoor.z = 0.0f;
						garageCenterToDoor = VNormalise(garageCenterToDoor);
						if(whichDoor == 1){
							if(TheCamera.pToGarageWeAreIn == nil && stairs){
								if(stairsZone){
									float zoneDim = stairsZone->maxx - stairsZone->minx;
									if(zoneDim < stairsZone->maxy - stairsZone->miny)
										zoneDim = stairsZone->maxy - stairsZone->miny;
									garageCamPos = VAdd(garageCenter, VScale(garageCenterToDoor, (0.7f * zoneDim + 3.75f))); // rouz edit (Claude)
								}else	// how can this be true?
									garageCamPos = VAdd(garageDoorPos1, VScale(garageCenterToDoor, 3.75f)); // rouz edit (Claude)
							}else
								garageCamPos = VAdd(garageDoorPos1, VScale(garageCenterToDoor, 13.0f)); // rouz edit (Claude)
						}else{
							garageCamPos = VAdd(garageDoorPos2, VScale(garageCenterToDoor, 13.0f)); // rouz edit (Claude)
						}
						if(TheCamera.PedZoomIndicator == CAM_ZOOM_TOPDOWN && !stairs){
							garageCamPos = garageCenter;
							garageCamPos.z += EntityPos(FindPlayerPed()).z + 2.1f;
							if(TheCamera.pToGarageWeAreIn && garageCamPos.z > TheCamera.pToGarageWeAreIn->m_fSupX)	// What?
								garageCamPos.z = TheCamera.pToGarageWeAreIn->m_fSupX;
						}else
							garageCamPos.z = ground + 3.1f;
						Camera_SetCamPositionForFixedMode(&garageCamPos, (CVector[1]){V3(0.0f, 0.0f, 0.0f)});
						TheCamera.m_bGarageFixedCamPositionSet = true;
					}
				}

				if((Garages_CameraShouldBeOutside() || stairs) && TheCamera.m_bLookingAtPlayer && TheCamera.m_bGarageFixedCamPositionSet){
					if(TheCamera.pToGarageWeAreIn || stairs){
						ReqMode = CAMERA_MODE_FIXED;
						TheCamera.m_bPlayerIsInGarage = true;
					}
				}else{
					if(TheCamera.m_bPlayerIsInGarage){
						TheCamera.m_bJustCameOutOfGarage = true;
						TheCamera.m_bPlayerIsInGarage = false;
					}
					ReqMode = CAMERA_MODE_FOLLOWPED;
				}
			}else{
				if(TheCamera.m_bPlayerIsInGarage){
					TheCamera.m_bJustCameOutOfGarage = true;
					TheCamera.m_bPlayerIsInGarage = false;
				}
				TheCamera.m_bGarageFixedCamPositionSet = false;
			}

			// Lighthouse
			if(!TheCamera.m_bFirstPersonBeingUsed && VMag2D(VSub(EntityPos(TheCamera.pTargetEntity), V3(474.3f, -1717.6f, 0.0f))) < 6.0f)
				if(VMag2D(VSub(EntityPos(TheCamera.pTargetEntity), V3(474.3f, -1717.6f, 0.0f))) < 3.8f ||
				   EntityPos(TheCamera.pTargetEntity).z > 50.0f)
					if(!Cam_Using3rdPersonMouseCam(&TheCamera.Cams[TheCamera.ActiveCam]))
						ReqMode = CAMERA_MODE_LIGHTHOUSE;

			// Fallen into water
			if(Cam_IsTargetInWater(&TheCamera.Cams[TheCamera.ActiveCam], &TheCamera.Cams[TheCamera.ActiveCam].Source) &&
			   (ENT(TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity)->m_type == ENTITY_TYPE_PED))
				ReqMode = CAMERA_MODE_PLAYER_FALLEN_WATER;

			// Set top down
			if(TheCamera.PedZoomIndicator == CAM_ZOOM_TOPDOWN &&
			   !CullZones_Cam1stPersonForPlayer() &&
			   !CullZones_CamNoRain() &&
			   !CullZones_PlayerNoRain() &&
			   !TheCamera.m_bFirstPersonBeingUsed &&
			   !TheCamera.m_bPlayerIsInGarage)
				ReqMode = CAMERA_MODE_TOP_DOWN_PED;

			// Weapon mode
			if(!Pad_GetTarget(Pad_GetPad(0)) && TheCamera.PlayerWeaponMode.Mode != CAMERA_MODE_HELICANNON_1STPERSON)
				Camera_ClearPlayerWeaponMode();
			if(TheCamera.m_PlayerMode.Mode != CAMERA_MODE_NONE)
				ReqMode = TheCamera.m_PlayerMode.Mode;
			if(TheCamera.PlayerWeaponMode.Mode != CAMERA_MODE_NONE && !stairs){
				if(TheCamera.PlayerWeaponMode.Mode == CAMERA_MODE_SNIPER ||
				   TheCamera.PlayerWeaponMode.Mode == CAMERA_MODE_ROCKETLAUNCHER ||
					// game also checks MODE_MODELVIEW here but that does make any sense...
				   TheCamera.PlayerWeaponMode.Mode == CAMERA_MODE_M16_1STPERSON ||
				   TheCamera.PlayerWeaponMode.Mode == CAMERA_MODE_HELICANNON_1STPERSON ||
				   TheCamera.PlayerWeaponMode.Mode == CAMERA_MODE_CAMERA ||
				   Cam_GetWeaponFirstPersonOn(&TheCamera.Cams[TheCamera.ActiveCam])){
					// First person weapon mode
					if(PED(PLAYER)->m_nPedState == PED_SEEK_CAR){
						if(ReqMode == CAMERA_MODE_TOP_DOWN_PED || Cam_GetWeaponFirstPersonOn(&TheCamera.Cams[TheCamera.ActiveCam]))
							ReqMode = TheCamera.PlayerWeaponMode.Mode;
						else
							ReqMode = CAMERA_MODE_FOLLOWPED;
					}else
						ReqMode = TheCamera.PlayerWeaponMode.Mode;
				}else if(ReqMode != CAMERA_MODE_TOP_DOWN_PED && TheCamera.PedZoomIndicator != CAM_ZOOM_3){
					// Syphon mode
					float playerTargetDist;
					float deadPedDist = 4.0f;
					static float alivePedDist = 2.0f;	// original name lost
					float pedDist;		// actually only used on dead target
					bool targetDead = false;
					float camAngle, targetAngle;
					CVector playerToTarget = VSub(TheCamera.m_cvecAimingTargetCoors, EntityPos(TheCamera.pTargetEntity)); // rouz edit (Claude)
					CVector playerToCam = VSub(TheCamera.Cams[TheCamera.ActiveCam].Source, EntityPos(TheCamera.pTargetEntity)); // rouz edit (Claude)

					if(TheCamera.PedZoomIndicator == CAM_ZOOM_1)
						deadPedDist = 2.25f;
					if(PED(FindPlayerPed())->m_pPointGunAt){
						// BUG: this need not be a ped!
						if(Ped_DyingOrDead((CPed*)PED(FindPlayerPed())->m_pPointGunAt)){
							targetDead = true;
							pedDist = deadPedDist;
						}else
							pedDist = alivePedDist;
						playerTargetDist = VMag2D(playerToTarget);
						camAngle = General_GetATanOfXY(playerToCam.x, playerToCam.y);
						targetAngle = General_GetATanOfXY(playerToTarget.x, playerToTarget.y);
						ReqMode = TheCamera.PlayerWeaponMode.Mode;

						// Check whether to start aiming in crim-in-front mode
						if(TheCamera.Cams[TheCamera.ActiveCam].Mode != CAMERA_MODE_SYPHON){
							float angleDiff = camAngle - targetAngle;
							// Delegate the wrap of the angle to the C implementation
							CameraMath_MakeAngleLessThan180(&angleDiff);
							if(Abs(angleDiff) < HALFPI && playerTargetDist < 3.5f && playerToTarget.z > -1.0f)
								ReqMode = CAMERA_MODE_SYPHON_CRIM_IN_FRONT;
						}

						// Check whether to go to special fixed mode
						float fixedModeDist = 0.0f;
						if((ReqMode == CAMERA_MODE_SYPHON_CRIM_IN_FRONT || ReqMode == CAMERA_MODE_SYPHON) &&
						   (TheCamera.m_uiTransitionState == 0 || TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_SPECIAL_FIXED_FOR_SYPHON) &&
						   playerTargetDist < pedDist && targetDead){
							if(ReqMode == CAMERA_MODE_SYPHON_CRIM_IN_FRONT)
								fixedModeDist = 5.0f;
							else
								fixedModeDist = 5.6f;
							ReqMode = CAMERA_MODE_SPECIAL_FIXED_FOR_SYPHON;
						}
						if(ReqMode == CAMERA_MODE_SPECIAL_FIXED_FOR_SYPHON){
							if(!PlaceForFixedWhenSniperFound){
								// Find position
								CEntity *entity;
								CColPoint colPoint;
								CVector fixedPos = EntityPos(TheCamera.pTargetEntity);
								// Delegate the offset of the camera to the C implementation
								float orbitX, orbitY;
								Camera_OrbitOffset(fixedModeDist, camAngle, &orbitX, &orbitY);
								fixedPos.x += orbitX;
								fixedPos.y += orbitY;
								fixedPos.z += 1.15f;
								if(ProcessLineOfSight(EntityPos(TheCamera.pTargetEntity), fixedPos, &colPoint, &entity, true, false, false, true, false, true, true, false))
									Camera_SetCamPositionForFixedMode((CVector[1]){CVOf(colPoint.point)}, (CVector[1]){V3(0.0f, 0.0f, 0.0f)});
								else
									Camera_SetCamPositionForFixedMode(&fixedPos, (CVector[1]){V3(0.0f, 0.0f, 0.0f)});
								PlaceForFixedWhenSniperFound = true;
							}
						}else
							PlaceForFixedWhenSniperFound = false;
					}
				}
			}
		}
	}

	if(DebugCamMode)
		ReqMode = DebugCamMode;


	// Process arrested player
	static int ThePickedArrestMode;
	static int LastPedState;
	bool startArrestCam = false;
	static bool beingArrested = false;
	bool stopArrestCam = false;

	if(PED(PLAYER)->m_nPedState == PED_ARRESTED)
		beingArrested = true;
	else if(beingArrested){
		stopArrestCam = true;
		beingArrested = false;
	}
	if(LastPedState != PED_ARRESTED && PED(PLAYER)->m_nPedState == PED_ARRESTED){
		if(TheCamera.CarZoomIndicator != CAM_ZOOM_1STPRS || !(ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_VEHICLE))
			startArrestCam = true;
	}else
		startArrestCam = false;
	LastPedState = PED(PLAYER)->m_nPedState;

	if(startArrestCam){
		ThePickedArrestMode = CAMERA_MODE_ARRESTCAM_ONE;
		ReqMode = CAMERA_MODE_ARRESTCAM_ONE;
		TheCamera.Cams[TheCamera.ActiveCam].ResetStatics = true;
	}else if(PED(PLAYER)->m_nPedState == PED_ARRESTED)
		ReqMode = ThePickedArrestMode;

	// Process dead player
	if(PED(PLAYER)->m_nPedState == PED_DEAD){
		if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_PED_DEAD_BABY)
			ReqMode = CAMERA_MODE_PED_DEAD_BABY;
		else{
			bool useArrestCam = false;
			if((ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_PED)){
				for(int i = 0; i < PED(TheCamera.pTargetEntity)->m_numNearPeds; i++){
					CPed *ped = PED(TheCamera.pTargetEntity)->m_nearPeds[i];
					if(ped && PED(ped)->m_nPedState == PED_ARREST_PLAYER)
						if(VMag(VSub(EntityPos(ped), EntityPos(TheCamera.pTargetEntity))) < 4.0f){ // rouz edit (Claude)
							ReqMode = CAMERA_MODE_ARRESTCAM_ONE;
							TheCamera.Cams[TheCamera.ActiveCam].ResetStatics = true;
							useArrestCam = true;
							break;
						}
				}
			}
			if(!useArrestCam){
				ReqMode = CAMERA_MODE_PED_DEAD_BABY;
				TheCamera.Cams[TheCamera.ActiveCam].ResetStatics = true;
			}
		}
	}

	// Restore with a jump cut
	if(TheCamera.m_bRestoreByJumpCut){
		if(ReqMode != CAMERA_MODE_FOLLOWPED &&
		   ReqMode != CAMERA_MODE_BEHINDCAR &&
		   ReqMode != CAMERA_MODE_CAM_ON_A_STRING &&
		   ReqMode != CAMERA_MODE_M16_1STPERSON &&
		   ReqMode != CAMERA_MODE_SYPHON &&
		   ReqMode != CAMERA_MODE_SYPHON_CRIM_IN_FRONT &&
		   ReqMode != CAMERA_MODE_SPECIAL_FIXED_FOR_SYPHON &&
		   ReqMode != CAMERA_MODE_SNIPER &&
		   ReqMode != CAMERA_MODE_ROCKETLAUNCHER &&
		   ReqMode != CAMERA_MODE_CAMERA &&
		   !Camera_m_bUseMouse3rdPerson)
			Camera_SetCameraDirectlyBehindForFollowPed_CamOnAString();

		ReqMode = TheCamera.m_iModeToGoTo;
		TheCamera.Cams[TheCamera.ActiveCam].Mode = ReqMode;
		TheCamera.m_bJust_Switched = true;
		TheCamera.Cams[TheCamera.ActiveCam].ResetStatics = true;
		TheCamera.Cams[TheCamera.ActiveCam].m_cvecCamFixedModeVector = TheCamera.m_vecFixedModeVector;
		TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity = TheCamera.pTargetEntity;
		TheCamera.Cams[TheCamera.ActiveCam].m_cvecCamFixedModeSource = TheCamera.m_vecFixedModeSource;
		TheCamera.Cams[TheCamera.ActiveCam].m_cvecCamFixedModeUpOffSet = TheCamera.m_vecFixedModeUpOffSet;
		TheCamera.Cams[TheCamera.ActiveCam].m_bCamLookingAtVector = false;
		TheCamera.Cams[TheCamera.ActiveCam].m_vecLastAboveWaterCamPosition = TheCamera.Cams[(TheCamera.ActiveCam+1)%2].m_vecLastAboveWaterCamPosition;
		TheCamera.m_bRestoreByJumpCut = false;
		TheCamera.Cams[TheCamera.ActiveCam].ResetStatics = true;
		References_RegisterReference((CEntity*)TheCamera.pTargetEntity, &TheCamera.pTargetEntity);
		References_RegisterReference((CEntity*)TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity, &TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity);
		TheCamera.CarZoomValueSmooth = TheCamera.CarZoomValue;
		TheCamera.m_fPedZoomValueSmooth = TheCamera.m_fPedZoomValue;
		TheCamera.m_uiTransitionState = 0;
		TheCamera.m_vecDoingSpecialInterPolation = false;
	}

	if(gbModelViewer)
		ReqMode = CAMERA_MODE_MODELVIEW;

	// Turn on Obbe's cam
	bool canUseObbeCam = true;
	if(TheCamera.pTargetEntity){
		if((ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_VEHICLE)){
			if(TheCamera.CarZoomIndicator == CAM_ZOOM_CINEMATIC)
				TheCamera.m_bObbeCinematicCarCamOn = true;
		}else{
			if(TheCamera.PedZoomIndicator == CAM_ZOOM_CINEMATIC)
				TheCamera.m_bObbeCinematicPedCamOn = true;
		}
	}
	if(TheCamera.m_bTargetJustBeenOnTrain ||
	   ReqMode == CAMERA_MODE_SYPHON || ReqMode == CAMERA_MODE_SYPHON_CRIM_IN_FRONT || ReqMode == CAMERA_MODE_SPECIAL_FIXED_FOR_SYPHON ||
	   ReqMode == CAMERA_MODE_PED_DEAD_BABY || ReqMode == CAMERA_MODE_ARRESTCAM_ONE || ReqMode == CAMERA_MODE_ARRESTCAM_TWO ||
	   ReqMode == CAMERA_MODE_FIGHT_CAM || ReqMode == CAMERA_MODE_PLAYER_FALLEN_WATER ||
	   ReqMode == CAMERA_MODE_SNIPER || ReqMode == CAMERA_MODE_ROCKETLAUNCHER || ReqMode == CAMERA_MODE_M16_1STPERSON ||
	   ReqMode == CAMERA_MODE_SNIPER_RUNABOUT || ReqMode == CAMERA_MODE_ROCKETLAUNCHER_RUNABOUT ||
	   ReqMode == CAMERA_MODE_1STPERSON_RUNABOUT || ReqMode == CAMERA_MODE_M16_1STPERSON_RUNABOUT ||
	   ReqMode == CAMERA_MODE_FIGHT_CAM_RUNABOUT || ReqMode == CAMERA_MODE_HELICANNON_1STPERSON || ReqMode == CAMERA_MODE_CAMERA ||
	   TheCamera.WhoIsInControlOfTheCamera == CAMCONTROL_SCRIPT ||
	   TheCamera.m_bJustCameOutOfGarage || TheCamera.m_bPlayerIsInGarage)
		canUseObbeCam = false;

	if(TheCamera.m_bObbeCinematicPedCamOn && canUseObbeCam)
		Camera_ProcessObbeCinemaCameraPed();
	else if(TheCamera.m_bObbeCinematicCarCamOn && canUseObbeCam){
		if((ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_VEHICLE) && Vehicle_GetAppearance((CVehicle*)TheCamera.pTargetEntity) == VEHICLE_APPEARANCE_HELI ||
		   (VEH(TheCamera.pTargetEntity)->m_vehType == VEHICLE_TYPE_BOAT))
			Camera_ProcessObbeCinemaCameraHeli();
		else
			Camera_ProcessObbeCinemaCameraCar();
	}else{
		if(TheCamera.m_bPlayerIsInGarage && TheCamera.m_bObbeCinematicCarCamOn)
			switchByJumpCut = true;
		canUseObbeCam = false;
		Camera_DontProcessObbeCinemaCamera();
	}

	// Start the transition or do a jump cut
	if(TheCamera.m_bLookingAtPlayer){
		// Going into top down modes normally needs a jump cut (but see below)
		if(ReqMode == CAMERA_MODE_TOPDOWN || ReqMode == CAMERA_MODE_1STPERSON || ReqMode == CAMERA_MODE_TOP_DOWN_PED){
			switchByJumpCut = true;
		}
		// Going from top down to vehicle
		else if(ReqMode == CAMERA_MODE_CAM_ON_A_STRING || ReqMode == CAMERA_MODE_BEHINDBOAT){
			if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_TOPDOWN ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_1STPERSON ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_TOP_DOWN_PED)
				switchByJumpCut = true;
		}else if(ReqMode == CAMERA_MODE_FIXED){
			if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_TOPDOWN)
				switchByJumpCut = true;
		}

		// Going into Syphon mode
		if(ReqMode == CAMERA_MODE_SYPHON || ReqMode == CAMERA_MODE_SYPHON_CRIM_IN_FRONT)
			switchByJumpCut = true;

		// Top down modes can interpolate between each other
		if(ReqMode == CAMERA_MODE_TOPDOWN){
			if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_TOP_DOWN_PED || TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_PED_DEAD_BABY)
				switchByJumpCut = false;
		}else if(ReqMode == CAMERA_MODE_TOP_DOWN_PED){
			if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_TOPDOWN || TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_PED_DEAD_BABY)
				switchByJumpCut = false;
		}

		if(ReqMode == CAMERA_MODE_1STPERSON || ReqMode == CAMERA_MODE_M16_1STPERSON ||
		   ReqMode == CAMERA_MODE_SNIPER || ReqMode == CAMERA_MODE_ROCKETLAUNCHER ||
		   ReqMode == CAMERA_MODE_SNIPER_RUNABOUT || ReqMode == CAMERA_MODE_ROCKETLAUNCHER_RUNABOUT ||
		   ReqMode == CAMERA_MODE_1STPERSON_RUNABOUT || ReqMode == CAMERA_MODE_M16_1STPERSON_RUNABOUT ||
		   ReqMode == CAMERA_MODE_FIGHT_CAM_RUNABOUT ||
		   ReqMode == CAMERA_MODE_HELICANNON_1STPERSON || ReqMode == CAMERA_MODE_CAMERA ||
		   ReqMode == CAMERA_MODE_ARRESTCAM_ONE || ReqMode == CAMERA_MODE_ARRESTCAM_TWO){
			// Going into any 1st person mode is a jump cut
			if((ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_PED))
				switchByJumpCut = true;
		}else if(ReqMode == CAMERA_MODE_FIXED && TheCamera.m_bPlayerIsInGarage){
			// Going from 1st peron mode into garage
			if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_SNIPER ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_HELICANNON_1STPERSON ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_ROCKETLAUNCHER ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_M16_1STPERSON ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_TOP_DOWN_PED ||
			   stairs ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_1STPERSON ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_SNIPER_RUNABOUT ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_ROCKETLAUNCHER_RUNABOUT ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_M16_1STPERSON_RUNABOUT ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_FIGHT_CAM_RUNABOUT ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_1STPERSON_RUNABOUT ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_CAMERA){
				if(TheCamera.pTargetEntity && (ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_VEHICLE))
					switchByJumpCut = true;
			}
		}else if(ReqMode == CAMERA_MODE_FOLLOWPED){
			bool syphonJumpCut = false;
			if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_SYPHON || TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_SYPHON_CRIM_IN_FRONT)
				if(!WeaponInfo_IsFlagSet(WeaponInfo_GetWeaponInfo(PedWeapon(TheCamera.pTargetEntity)->m_eWeaponType), WEAPONFLAG_CANAIM_WITHARM))
					syphonJumpCut = true;
			if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_1STPERSON ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_SNIPER ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_ROCKETLAUNCHER ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_ARRESTCAM_ONE ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_ARRESTCAM_TWO ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_M16_1STPERSON ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_PED_DEAD_BABY ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_PILLOWS_PAPS ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_SNIPER_RUNABOUT ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_ROCKETLAUNCHER_RUNABOUT ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_1STPERSON_RUNABOUT ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_M16_1STPERSON_RUNABOUT ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_FIGHT_CAM_RUNABOUT ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_HELICANNON_1STPERSON ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_CAMERA ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_TOPDOWN ||
			   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_TOP_DOWN_PED ||
			   syphonJumpCut || stopArrestCam){
				if(!TheCamera.m_bJustCameOutOfGarage){
					if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_1STPERSON ||
					   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_SNIPER ||
					   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_ROCKETLAUNCHER ||
					   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_M16_1STPERSON ||
					   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_SNIPER_RUNABOUT ||
					   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_ROCKETLAUNCHER_RUNABOUT ||
					   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_1STPERSON_RUNABOUT ||
					   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_M16_1STPERSON_RUNABOUT ||
					   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_FIGHT_CAM_RUNABOUT ||
					   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_HELICANNON_1STPERSON ||
					   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_CAMERA){
						float angle = General_GetATanOfXY(TheCamera.Cams[TheCamera.ActiveCam].Front.x, TheCamera.Cams[TheCamera.ActiveCam].Front.y) - HALFPI;
						PED(TheCamera.pTargetEntity)->m_fRotationCur = angle;
						PED(TheCamera.pTargetEntity)->m_fRotationDest = angle;
					}
					TheCamera.m_bUseTransitionBeta = true;
					switchByJumpCut = true;
					if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_TOP_DOWN_PED){
						// Delegate the horizontal direction to the C implementation
						CVector front = NormalisedHorizontal(VSub(TheCamera.Cams[TheCamera.ActiveCam].Source, EntityPos(FindPlayerPed()))); // rouz edit (Claude)
#ifdef FIX_BUGS
						// this is almost as bad as the bugged code
						if(front.x == 0.001f && front.y == 0.001f)
							front.y = 1.0f;
#else
						// someone used = instead of == in the above check by accident
						front.x = 0.001f;
						front.y = 1.0f;
#endif
						TheCamera.Cams[TheCamera.ActiveCam].m_fTransitionBeta = General_GetATanOfXY(front.x, front.y);
					}else
						TheCamera.Cams[TheCamera.ActiveCam].m_fTransitionBeta = General_GetATanOfXY(TheCamera.Cams[TheCamera.ActiveCam].Front.x, TheCamera.Cams[TheCamera.ActiveCam].Front.y) + PI;
				}
			}
		}else if(ReqMode == CAMERA_MODE_FIGHT_CAM){
			if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_1STPERSON)
				switchByJumpCut = true;
		}else if(ReqMode == CAMERA_MODE_LIGHTHOUSE ||
		         ReqMode == CAMERA_MODE_ARRESTCAM_ONE || ReqMode == CAMERA_MODE_ARRESTCAM_TWO ||
		         ReqMode == CAMERA_MODE_PED_DEAD_BABY)
			switchByJumpCut = true;
		else if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_PED_DEAD_BABY && ReqMode != CAMERA_MODE_PED_DEAD_BABY)
			switchByJumpCut = true;

		if(ReqMode != TheCamera.Cams[TheCamera.ActiveCam].Mode && TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity == nil)
			switchByJumpCut = true;
		if(TheCamera.m_bPlayerIsInGarage && TheCamera.pToGarageWeAreIn){
			if(TheCamera.pToGarageWeAreIn->m_eGarageType == GARAGE_BOMBSHOP1 ||
			   TheCamera.pToGarageWeAreIn->m_eGarageType == GARAGE_BOMBSHOP2 ||
			   TheCamera.pToGarageWeAreIn->m_eGarageType == GARAGE_BOMBSHOP3){
				if((ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_VEHICLE) && ENT(TheCamera.pTargetEntity)->m_modelIndex == MI_MRWHOOP &&
				   ReqMode != TheCamera.Cams[TheCamera.ActiveCam].Mode)
					switchByJumpCut = true;
			}
		}
#ifdef GTA_SCENE_EDIT
		if(SceneEdit_m_bEditOn)
			ReqMode = CAMERA_MODE_EDITOR;
#endif

		if((TheCamera.m_uiTransitionState == 0 || switchByJumpCut) && ReqMode != TheCamera.Cams[TheCamera.ActiveCam].Mode){
			if(switchByJumpCut){
				if(!TheCamera.m_bPlayerIsInGarage || TheCamera.m_bJustCameOutOfGarage){
					if(ReqMode != CAMERA_MODE_FOLLOWPED &&
					   ReqMode != CAMERA_MODE_M16_1STPERSON &&
					   ReqMode != CAMERA_MODE_SNIPER &&
					   ReqMode != CAMERA_MODE_ROCKETLAUNCHER &&
					   !Camera_m_bUseMouse3rdPerson)
						Camera_SetCameraDirectlyBehindForFollowPed_CamOnAString();
				}
				TheCamera.Cams[TheCamera.ActiveCam].Mode = ReqMode;
				TheCamera.m_bJust_Switched = true;
				TheCamera.Cams[TheCamera.ActiveCam].m_cvecCamFixedModeVector = TheCamera.m_vecFixedModeVector;
				TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity = TheCamera.pTargetEntity;
				TheCamera.Cams[TheCamera.ActiveCam].m_cvecCamFixedModeSource = TheCamera.m_vecFixedModeSource;
				TheCamera.Cams[TheCamera.ActiveCam].m_cvecCamFixedModeUpOffSet = TheCamera.m_vecFixedModeUpOffSet;
				TheCamera.Cams[TheCamera.ActiveCam].m_bCamLookingAtVector = TheCamera.m_bLookingAtVector;
				TheCamera.Cams[TheCamera.ActiveCam].m_vecLastAboveWaterCamPosition = TheCamera.Cams[(TheCamera.ActiveCam+1)%2].m_vecLastAboveWaterCamPosition;
				TheCamera.CarZoomValueSmooth = TheCamera.CarZoomValue;
				TheCamera.m_fPedZoomValueSmooth = TheCamera.m_fPedZoomValue;
				TheCamera.m_uiTransitionState = 0;
				TheCamera.m_vecDoingSpecialInterPolation = false;
				TheCamera.m_bStartInterScript = false;
				TheCamera.Cams[TheCamera.ActiveCam].ResetStatics = true;

				References_RegisterReference((CEntity*)TheCamera.pTargetEntity, &TheCamera.pTargetEntity);
				References_RegisterReference((CEntity*)TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity, &TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity);
			}else if(!TheCamera.m_bWaitForInterpolToFinish){
				Camera_StartTransition(ReqMode);
				References_RegisterReference((CEntity*)TheCamera.pTargetEntity, &TheCamera.pTargetEntity);
				References_RegisterReference((CEntity*)TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity, &TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity);
			}
		}else if(TheCamera.m_uiTransitionState != 0 && ReqMode != TheCamera.Cams[TheCamera.ActiveCam].Mode){
			bool startTransition = true;

			if(ReqMode == CAMERA_MODE_FIGHT_CAM || TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_FIGHT_CAM)
				startTransition = false;
			if(ReqMode == CAMERA_MODE_FOLLOWPED && TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_FIGHT_CAM)
				startTransition = false;

			if(!TheCamera.m_bWaitForInterpolToFinish && TheCamera.m_bLookingAtPlayer && TheCamera.m_uiTransitionState != 0){
				CVector playerDist;
				playerDist.x = EntityPos(FindPlayerPed()).x - CAMPOS.x;
				playerDist.y = EntityPos(FindPlayerPed()).y - CAMPOS.y;
				playerDist.z = EntityPos(FindPlayerPed()).z - CAMPOS.z;
				// if player is too far away, keep interpolating and don't transition
				if(TheCamera.pTargetEntity && (ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_PED)){
					if(VMag(playerDist) > 17.5f &&
					   (ReqMode == CAMERA_MODE_SYPHON || ReqMode == CAMERA_MODE_SYPHON_CRIM_IN_FRONT))
						TheCamera.m_bWaitForInterpolToFinish = true;
				}
			}
			if(TheCamera.m_bWaitForInterpolToFinish)
				startTransition = false;

			if(startTransition){
				Camera_StartTransitionWhenNotFinishedInter(ReqMode);
				References_RegisterReference((CEntity*)TheCamera.pTargetEntity, &TheCamera.pTargetEntity);
				References_RegisterReference((CEntity*)TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity, &TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity);
			}
		}else if(ReqMode == CAMERA_MODE_FIXED && TheCamera.pTargetEntity != TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity && TheCamera.m_bPlayerIsInGarage){
			if(TheCamera.m_uiTransitionState != 0)
				Camera_StartTransitionWhenNotFinishedInter(ReqMode);
			else
				Camera_StartTransition(ReqMode);
			References_RegisterReference((CEntity*)TheCamera.pTargetEntity, &TheCamera.pTargetEntity);
			References_RegisterReference((CEntity*)TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity, &TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity);
		}
	}else{
		// not following player
		bool useWeaponMode = false;
		bool jumpCutTo1stPrs = false;
		if(TheCamera.m_bEnable1rstPersonCamCntrlsScript || TheCamera.m_bAllow1rstPersonWeaponsCamera){
			if(ReqMode == CAMERA_MODE_1STPERSON){
				if(TheCamera.Cams[TheCamera.ActiveCam].Mode != ReqMode)
					jumpCutTo1stPrs = true;
			}else if((TheCamera.PlayerWeaponMode.Mode == CAMERA_MODE_SNIPER || TheCamera.PlayerWeaponMode.Mode == CAMERA_MODE_1STPERSON || TheCamera.PlayerWeaponMode.Mode == CAMERA_MODE_ROCKETLAUNCHER) &&
			         Pad_GetTarget(Pad_GetPad(0)) && TheCamera.m_bAllow1rstPersonWeaponsCamera){
				useWeaponMode = true;
				jumpCutTo1stPrs = true;
			}else if(TheCamera.Cams[TheCamera.ActiveCam].Mode != TheCamera.m_iModeToGoTo){
				TheCamera.m_bStartInterScript = true;
				TheCamera.m_iTypeOfSwitch = JUMP_CUT;
				Pad_GetPad(0)->DisablePlayerControls &= ~PLAYERCONTROL_CAMERA;
			}
		}

		if(TheCamera.m_uiTransitionState == 0 && TheCamera.m_bStartInterScript && TheCamera.m_iTypeOfSwitch == INTERPOLATION){
			ReqMode = TheCamera.m_iModeToGoTo;
			Camera_StartTransition(ReqMode);
			References_RegisterReference((CEntity*)TheCamera.pTargetEntity, &TheCamera.pTargetEntity);
			References_RegisterReference((CEntity*)TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity, &TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity);
		}else if(TheCamera.m_uiTransitionState != 0 && TheCamera.m_bStartInterScript && TheCamera.m_iTypeOfSwitch == INTERPOLATION){
			ReqMode = TheCamera.m_iModeToGoTo;
			Camera_StartTransitionWhenNotFinishedInter(ReqMode);
			References_RegisterReference((CEntity*)TheCamera.pTargetEntity, &TheCamera.pTargetEntity);
			References_RegisterReference((CEntity*)TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity, &TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity);
		}else if(TheCamera.m_bStartInterScript && TheCamera.m_iTypeOfSwitch == JUMP_CUT || jumpCutTo1stPrs){
			TheCamera.m_uiTransitionState = 0;
			TheCamera.m_vecDoingSpecialInterPolation = false;
			if(TheCamera.m_bEnable1rstPersonCamCntrlsScript && ReqMode == CAMERA_MODE_1STPERSON)
				TheCamera.Cams[TheCamera.ActiveCam].Mode = ReqMode;
			else if(useWeaponMode)
				TheCamera.Cams[TheCamera.ActiveCam].Mode = TheCamera.PlayerWeaponMode.Mode;
			else
				TheCamera.Cams[TheCamera.ActiveCam].Mode = TheCamera.m_iModeToGoTo;
			TheCamera.m_bJust_Switched = true;
			TheCamera.Cams[TheCamera.ActiveCam].ResetStatics = true;
			TheCamera.Cams[TheCamera.ActiveCam].m_cvecCamFixedModeVector = TheCamera.m_vecFixedModeVector;
			TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity = TheCamera.pTargetEntity;
			TheCamera.Cams[TheCamera.ActiveCam].m_cvecCamFixedModeSource = TheCamera.m_vecFixedModeSource;
			TheCamera.Cams[TheCamera.ActiveCam].m_cvecCamFixedModeUpOffSet = TheCamera.m_vecFixedModeUpOffSet;
			TheCamera.Cams[TheCamera.ActiveCam].m_bCamLookingAtVector = TheCamera.m_bLookingAtVector;
			TheCamera.Cams[TheCamera.ActiveCam].m_vecLastAboveWaterCamPosition = TheCamera.Cams[(TheCamera.ActiveCam+1)%2].m_vecLastAboveWaterCamPosition;
			TheCamera.m_bJust_Switched = true;
			References_RegisterReference((CEntity*)TheCamera.pTargetEntity, &TheCamera.pTargetEntity);
			References_RegisterReference((CEntity*)TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity, &TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity);
			TheCamera.CarZoomValueSmooth = TheCamera.CarZoomValue;
			TheCamera.m_fPedZoomValueSmooth = TheCamera.m_fPedZoomValue;
		}
	}

	TheCamera.m_bStartInterScript = false;

	if(TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity == nil)
		TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity = TheCamera.pTargetEntity;

	// Ped visibility
	if((TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_1STPERSON ||
	    TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_SNIPER ||
	    TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_M16_1STPERSON ||
	    TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_ROCKETLAUNCHER ||
	    TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_HELICANNON_1STPERSON ||
	    TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_CAMERA) && (ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_PED) ||
	   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_FLYBY)
		ENT(FindPlayerPed())->bIsVisible = false;
	else
		ENT(FindPlayerPed())->bIsVisible = true;

	bool switchedFromObbe = false;
	if(!canUseObbeCam && TheCamera.WhoIsInControlOfTheCamera == CAMCONTROL_OBBE){
		Camera_RestoreWithJumpCut();
		switchedFromObbe = true;
		Camera_SetCameraDirectlyBehindForFollowPed_CamOnAString();
	}

	if(PrevMode != TheCamera.Cams[TheCamera.ActiveCam].Mode || switchedFromObbe ||
	   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_FOLLOWPED || TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_CAM_ON_A_STRING)
		if(Pad_CycleCameraModeJustDown(Pad_GetPad(0)) &&
		   !Replay_IsPlayingBack() && // rouz edit (ChatGPT)
		   (TheCamera.m_bLookingAtPlayer || TheCamera.WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) &&
		   !TheCamera.m_WideScreenOn &&
		   (TheCamera.WhoIsInControlOfTheCamera != CAMCONTROL_OBBE || bSwitchedToObbeCam))
			DMAudio_PlayFrontEndSound(SOUND_HUD, 0);
}

// What a mess!
void
Camera_UpdateTargetEntity(void)
{
	bool enteringCar = false;
	bool obbeCam = false;

	TheCamera.m_bPlayerWasOnBike = false;
	if(TheCamera.pTargetEntity && (ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_VEHICLE) && (VEH(TheCamera.pTargetEntity)->m_vehType == VEHICLE_TYPE_BIKE))
		TheCamera.m_bPlayerWasOnBike = true;

	if(TheCamera.WhoIsInControlOfTheCamera == CAMCONTROL_OBBE){
		obbeCam = true;
		if(TheCamera.m_iModeObbeCamIsInForCar == OBBE_COPCAR_WHEEL || TheCamera.m_iModeObbeCamIsInForCar == OBBE_COPCAR){
			if(PED(FindPlayerPed())->m_nPedState != PED_ARRESTED)
				obbeCam = false;
			if(FindPlayerVehicle() == nil)
				TheCamera.pTargetEntity = (CEntity*)FindPlayerPed();
		}
	}

	if((TheCamera.m_bLookingAtPlayer || obbeCam) && TheCamera.m_uiTransitionState == 0 ||
	   TheCamera.pTargetEntity == nil ||
	   TheCamera.m_bTargetJustBeenOnTrain){
		if(FindPlayerVehicle())
			TheCamera.pTargetEntity = (CEntity*)FindPlayerVehicle();
		else{
			TheCamera.pTargetEntity = (CEntity*)FindPlayerPed();
			// this keeps the camera on the player while entering cars
			if(PED(PLAYER)->m_nPedState == PED_ENTER_CAR ||
			   PED(PLAYER)->m_nPedState == PED_CARJACK ||
			   PED(PLAYER)->m_nPedState == PED_OPEN_DOOR)
				enteringCar = true;

			if(!enteringCar)
				if(TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity != TheCamera.pTargetEntity)
					TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity = TheCamera.pTargetEntity;
		}

		bool cantOpen = true;
		if(PLAYER){
			if(PED(PLAYER)->m_pMyVehicle){
				if(Vehicle_CanPedOpenLocks((CVehicle*)PED(FindPlayerPed())->m_pMyVehicle, (CPed*)PLAYER))
					cantOpen = false;
			}else if(PED(FindPlayerPed())->m_carInObjective &&
			         (PED(FindPlayerPed())->m_nPedState == PED_ENTER_CAR ||
			          PED(FindPlayerPed())->m_nPedState == PED_CARJACK ||
			          PED(FindPlayerPed())->m_nPedState == PED_OPEN_DOOR)){
				if(Vehicle_CanPedOpenLocks((CVehicle*)PED(FindPlayerPed())->m_carInObjective, (CPed*)FindPlayerPed()))
					cantOpen = false;
			}
		}

		if(PED(PLAYER)->m_nPedState == PED_ENTER_CAR && !cantOpen){
			if(!enteringCar && TheCamera.CarZoomIndicator != CAM_ZOOM_1STPRS){
				TheCamera.pTargetEntity = (CEntity*)PED(PLAYER)->m_pMyVehicle;
				if(PED(PLAYER)->m_pMyVehicle == nil)
					TheCamera.pTargetEntity = (CEntity*)PLAYER;
			}
		}

		if((PED(PLAYER)->m_nPedState == PED_CARJACK || PED(PLAYER)->m_nPedState == PED_OPEN_DOOR) && !cantOpen){
			if(!enteringCar && TheCamera.CarZoomIndicator != CAM_ZOOM_1STPRS)
				TheCamera.pTargetEntity = (CEntity*)PED(PLAYER)->m_pMyVehicle;
			if(PED(PLAYER)->m_pMyVehicle == nil)
				TheCamera.pTargetEntity = (CEntity*)PLAYER;
		}

		if(PED(PLAYER)->m_nPedState == PED_EXIT_CAR)
			TheCamera.pTargetEntity = (CEntity*)FindPlayerPed();
		if(PED(PLAYER)->m_nPedState == PED_DRAG_FROM_CAR)
			TheCamera.pTargetEntity = (CEntity*)FindPlayerPed();
		if((ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_VEHICLE) && TheCamera.CarZoomIndicator == CAM_ZOOM_1STPRS && PED(FindPlayerPed())->m_nPedState == PED_ARRESTED)
			TheCamera.pTargetEntity = (CEntity*)FindPlayerPed();
	}
}

const float SOUND_DIST = 20.0f;

void
Camera_UpdateSoundDistances(void)
{
	CVector center, end;
	CEntity *entity;
	CColPoint colPoint;
	float f;
	int n;

	if((TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_1STPERSON ||
	    TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_SNIPER ||
	    TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_SNIPER_RUNABOUT ||
	    TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_ROCKETLAUNCHER_RUNABOUT ||
	    TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_1STPERSON_RUNABOUT ||
	    TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_M16_1STPERSON_RUNABOUT ||
	    TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_FIGHT_CAM_RUNABOUT ||
	    TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_HELICANNON_1STPERSON ||
	    TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_CAMERA ||
	    TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_M16_1STPERSON ||
	    TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_ROCKETLAUNCHER) &&
	   (ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_PED))
		center = VAdd(CAMPOS, VScale(CAMFWD, 0.5f)); // rouz edit (Claude)
	else
		center = VAdd(CAMPOS, VScale(CAMFWD, 5.0f)); // rouz edit (Claude)

	// check up
	n = (*Timer_GetFrameCounter()) % 12;
	if(n == 0){
		TheCamera.SoundDistUpAsReadOld = TheCamera.SoundDistUpAsRead;
		if(ProcessVerticalLine(center, center.z+SOUND_DIST, &colPoint, &entity, true, false, false, false, true, false, nil))
			TheCamera.SoundDistUpAsRead = colPoint.point.z - center.z;
		else
			TheCamera.SoundDistUpAsRead = SOUND_DIST;
	}
	f = (n + 1) / 6.0f;
	TheCamera.SoundDistUp = (1.0f-f)*TheCamera.SoundDistUpAsReadOld + f*TheCamera.SoundDistUpAsRead;
}

void
Camera_InitialiseCameraForDebugMode(void)
{
	if(FindPlayerVehicle())
		TheCamera.Cams[2].Source = EntityPos(FindPlayerVehicle());
	else if(FindPlayerPed())
		TheCamera.Cams[2].Source = EntityPos(FindPlayerPed());
	TheCamera.Cams[2].Alpha = 0.0f;
	TheCamera.Cams[2].Beta = 0.0f;
	TheCamera.Cams[2].Mode = CAMERA_MODE_DEBUG;
}

void
Camera_CamShake(float strength, float x, float y, float z)
{
	CVector Dist = VSub(TheCamera.Cams[TheCamera.ActiveCam].Source, V3(x, y, z)); // rouz edit (Claude)
	// a bit complicated...
	// Delegate the multiplier of the distance and the test for the shake to the C implementation
	float mult = Camera_ShakeDistanceMultiplier(Dist.x, Dist.y, Dist.z);

	strength = mult*strength;
	if(Camera_ShakeReplaces(mult, TheCamera.m_fCamShakeForce, (*Timer_GetTimeInMilliseconds()) - TheCamera.m_uiCamShakeStart, strength)){
		TheCamera.m_fCamShakeForce = strength;
		TheCamera.m_uiCamShakeStart = (*Timer_GetTimeInMilliseconds());
	}
}

// This seems to be CCamera::CamShake(float) on PS2
void
CamShakeNoPos(CCamera *cam, float strength)
{
	// Delegate the test for the shake to the C implementation
	if(Camera_ShakeReplaces(1.0f, cam->m_fCamShakeForce, (*Timer_GetTimeInMilliseconds()) - cam->m_uiCamShakeStart, strength)){
		cam->m_fCamShakeForce = strength;
		cam->m_uiCamShakeStart = (*Timer_GetTimeInMilliseconds());
	}
}

bool bAvoidTest1 = false;
bool bAvoidTest2 = false;	// unused
bool bAvoidTest3 = false;	// unused
float fRangePlayerRadius = 0.5f;
float fCloseNearClipLimit = 0.15f;
float fAvoidTweakFOV = 1.15f;
float fAvoidProbTimerDamp = 0.9f;

void
Camera_AvoidTheGeometry(const CVector *Source, const CVector *TargetPos, CVector *NewSource, float FOV)
{
	CVector vDist = VSub((*TargetPos), (*Source)); // rouz edit (Claude)
	TheCamera.m_vecClearGeometryVec = V3(0.0f, 0.0f, 0.0f);
	// Delegate the direction to the target to the C implementation
	float fDist;
	CVector frontXYZ;
	Camera_AvoidFront(vDist.x, vDist.y, vDist.z, CAMFWD.x, CAMFWD.y, &frontXYZ, &fDist);
	CVector Front = V3(frontXYZ.x, frontXYZ.y, frontXYZ.z);
	(*NewSource) = VSub((*TargetPos), VScale(Front, fDist)); // rouz edit (Claude)
	Front = VNormalise(Front);

	// Clip camera source
	CColPoint point;
	CEntity *entity = nil;
	World_pIgnoreEntity = TheCamera.pTargetEntity;
	if(ProcessLineOfSight((*TargetPos), (*NewSource), &point, &entity, true, false, false, true, false, false, true, false)){
		CVector ClipPoint1 = CVOf(point.point);
		(*NewSource) = CVOf(point.point);
		if(!bAvoidTest1){
			if(ProcessLineOfSight((*NewSource), (*TargetPos), &point, &entity, false, true, true, true, false, false, true, false)){
				if(VMag(VSub((*NewSource), CVOf(point.point))) < RwCameraGetNearClipPlane(Scene.camera)) // rouz edit (Claude)
					(*NewSource) = CVOf(point.point);
				else if(VMag(VSub((*NewSource), ClipPoint1)) < RwCameraGetNearClipPlane(Scene.camera)) // rouz edit (Claude)
					(*NewSource) = ClipPoint1;
			}
		}
	}
	World_pIgnoreEntity = nil;


	vDist = VSub((*TargetPos), (*NewSource)); // rouz edit (Claude)
	fDist = VMag(vDist);
	if(FindPlayerPed())
		if(fDist - fRangePlayerRadius < RwCameraGetNearClipPlane(Scene.camera))
			RwCameraSetNearClipPlane(Scene.camera, Max(fDist - fRangePlayerRadius, fCloseNearClipLimit));


	static float fClearGeomAmount;
	static float fClearGeomAmountSpeed;
	float Near = RwCameraGetNearClipPlane(Scene.camera);
	// Delegate the width of the view plane to the C implementation
	float ViewPlaneWidth = Camera_AvoidViewPlaneWidth(FOV, Draw_CalculateAspectRatio(), fAvoidTweakFOV);
	CVector Center = VAdd((*NewSource), VScale(Front, Near)); // rouz edit (Claude)
	float fClearGeomTarget = 0.0f;
	if(World_TestSphereAgainstWorld(Center, ViewPlaneWidth, nil, true, false, false, true, false, true)){
		CVector CamToCol = VSub(CVOf(gaTempSphereColPoints[0].point), (*NewSource)); // rouz edit (Claude)
		float FrontDist = VDot(CamToCol, Front);
		CVector CenterToCol = VSub(CVOf(gaTempSphereColPoints[0].point), Center); // rouz edit (Claude)
		// Delegate the choice of the near clip plane to the C implementation
		{
			float currentNear = RwCameraGetNearClipPlane(Scene.camera);
			float newNear = Camera_AvoidNearClip(FrontDist, fCloseNearClipLimit, DEFAULT_NEAR, currentNear);
			if(newNear != currentNear || FrontDist < fCloseNearClipLimit)
				RwCameraSetNearClipPlane(Scene.camera, newNear);
		}

		float ColDepth = ViewPlaneWidth - VMag(CenterToCol);	// amount of radius in collision
		CenterToCol = VNormalise(CenterToCol);
		CVector Normal = CVOf(gaTempSphereColPoints[0].normal);
		Normal = VNormalise(Normal);
		if(-VDot(CenterToCol, Normal) < 0.0f)
			Normal = VNeg(Normal);	// always push away from col surface // rouz edit (Claude)
		float DistToMove = VDot(VScale(CenterToCol, -ColDepth), Normal); // rouz edit (Claude)
		TheCamera.m_vecClearGeometryVec = VScale(Normal, DistToMove);	// move source so this point is out of collision // rouz edit (Claude)

		if(TheCamera.pTargetEntity && (ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_PED) && RwCameraGetNearClipPlane(Scene.camera) < 2.0f*fCloseNearClipLimit){
			float TargetNormalDir = VDot(Normal, Forward(TheCamera.pTargetEntity));
			// Delegate the timer to the C implementation: it counts up when the target looks towards the collision and down when it looks away
			TheCamera.m_fAvoidTheGeometryProbsTimer = Camera_GeomProbsTimer(TheCamera.m_fAvoidTheGeometryProbsTimer, TargetNormalDir, (*Timer_GetTimeStep()));

			if(TheCamera.m_nAvoidTheGeometryProbsDirn == 0){
				if(VCross(VSub(EntityPos(TheCamera.pTargetEntity), (*NewSource)), Normal).z > 0.0f) // rouz edit (Claude)
					TheCamera.m_nAvoidTheGeometryProbsDirn = -1;
				else
					TheCamera.m_nAvoidTheGeometryProbsDirn = 1;
			}
		}

		fClearGeomTarget = 1.0f;
	}

	TheCamera.m_fAvoidTheGeometryProbsTimer *= Pow(fAvoidProbTimerDamp, (*Timer_GetTimeStep()));
	WellBufferMe(fClearGeomTarget, &fClearGeomAmount, &fClearGeomAmountSpeed, 0.2f, 0.05f, false);
	TheCamera.m_vecClearGeometryVec = VScale(TheCamera.m_vecClearGeometryVec, fClearGeomAmount); // rouz edit (Claude)
	TheCamera.m_bMoveCamToAvoidGeom = true;
}

void
Camera_GetArrPosForVehicleType(int apperance, int *index)
{
	// Delegate to the C implementation
	CameraMath_GetArrPosForVehicleType(apperance, &(*index));
}

void
Camera_GetScreenRect(CRect *rect)
{
	(*rect).left = 0.0f;
	(*rect).right = SCREEN_WIDTH;
	if(TheCamera.m_WideScreenOn
#ifdef CUTSCENE_BORDERS_SWITCH
		&& Frontend_GetPrefsCutsceneBorders()
#endif
		){
		float borderSize = (SCREEN_HEIGHT / 2) * (TheCamera.m_ScreenReductionPercentage / 100.f);
		(*rect).top = borderSize - SCREEN_SCALE_Y(22.f);
		(*rect).bottom = SCREEN_HEIGHT - borderSize - SCREEN_SCALE_Y(14.f);
	}else{
		(*rect).top = 0.0f;
		(*rect).bottom = SCREEN_HEIGHT;
	}
}


void
Camera_TakeControl(CEntity *target, int16 mode, int16 typeOfSwitch, int32 controller)
{
	bool doSwitch = true;
	if(controller == CAMCONTROL_OBBE && TheCamera.WhoIsInControlOfTheCamera == CAMCONTROL_SCRIPT)
		doSwitch = false;
	if(doSwitch){
		TheCamera.WhoIsInControlOfTheCamera = controller;
		if(target){
			if(mode == CAMERA_MODE_NONE){
				// Why are we checking the old entity?
				if((ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_PED))
					mode = CAMERA_MODE_FOLLOWPED;
				else if((ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_VEHICLE))
					mode = CAMERA_MODE_CAM_ON_A_STRING;
			}
		}else if(FindPlayerVehicle())
			target = (CEntity*)FindPlayerVehicle();
		else
			target = (CEntity*)PLAYER;

		TheCamera.m_bLookingAtVector = false;
		TheCamera.pTargetEntity = (CEntity*)target;
		TheCamera.m_iModeToGoTo = mode;
		TheCamera.m_iTypeOfSwitch = typeOfSwitch;
		TheCamera.m_bLookingAtPlayer = false;
		TheCamera.m_bStartInterScript = true;
	}
}

void
Camera_TakeControlNoEntity(const CVector *position, int16 typeOfSwitch, int32 controller)
{
	bool doSwitch = true;
	if(controller == CAMCONTROL_OBBE && TheCamera.WhoIsInControlOfTheCamera == CAMCONTROL_SCRIPT)
		doSwitch = false;
	if(doSwitch){
		TheCamera.WhoIsInControlOfTheCamera = controller;
		TheCamera.m_bLookingAtVector = true;
		TheCamera.m_bLookingAtPlayer = false;
		TheCamera.m_iModeToGoTo = CAMERA_MODE_FIXED;
		TheCamera.m_vecFixedModeVector = (*position);
		TheCamera.m_iTypeOfSwitch = typeOfSwitch;
		TheCamera.m_bStartInterScript = true;
	}
}

void
Camera_TakeControlWithSpline(int16 typeOfSwitch)
{
	TheCamera.m_iModeToGoTo = CAMERA_MODE_FLYBY;
	TheCamera.m_bLookingAtPlayer = false;
	TheCamera.m_bLookingAtVector = false;
	TheCamera.m_bcutsceneFinished = false;
	TheCamera.m_iTypeOfSwitch = typeOfSwitch;
	TheCamera.m_bStartInterScript = true;
};

void
Camera_Restore(void)
{
	TheCamera.m_bLookingAtPlayer = true;
	TheCamera.m_bLookingAtVector = false;
	TheCamera.m_iTypeOfSwitch = INTERPOLATION;
	TheCamera.m_bUseNearClipScript = false;
	TheCamera.m_iModeObbeCamIsInForCar = OBBE_INVALID;
	TheCamera.m_fPositionAlongSpline = 0.0;
	TheCamera.m_bStartingSpline = false;
	TheCamera.m_bScriptParametersSetForInterPol = false;
	TheCamera.WhoIsInControlOfTheCamera = CAMCONTROL_GAME;

	if(FindPlayerVehicle()){
		TheCamera.m_iModeToGoTo = CAMERA_MODE_CAM_ON_A_STRING;
		TheCamera.pTargetEntity = (CEntity*)FindPlayerVehicle();
	}else{
		TheCamera.m_iModeToGoTo = CAMERA_MODE_FOLLOWPED;
		TheCamera.pTargetEntity = (CEntity*)PLAYER;
	}

	if(PED(PLAYER)->m_nPedState == PED_ENTER_CAR ||
	   PED(PLAYER)->m_nPedState == PED_CARJACK ||
	   PED(PLAYER)->m_nPedState == PED_OPEN_DOOR){
		TheCamera.m_iModeToGoTo = CAMERA_MODE_CAM_ON_A_STRING;
		TheCamera.pTargetEntity = (CEntity*)PED(PLAYER)->m_pSeekTarget;
	}
	if(PED(PLAYER)->m_nPedState == PED_EXIT_CAR){
		TheCamera.m_iModeToGoTo = CAMERA_MODE_FOLLOWPED;
		TheCamera.pTargetEntity = (CEntity*)PLAYER;
	}

	TheCamera.m_bEnable1rstPersonCamCntrlsScript = false;
	TheCamera.m_bAllow1rstPersonWeaponsCamera = false;
	TheCamera.m_bUseScriptZoomValuePed = false;
	TheCamera.m_bUseScriptZoomValueCar = false;
	TheCamera.m_bStartInterScript = true;
	TheCamera.m_bCameraJustRestored = true;
	TheCamera.m_fAvoidTheGeometryProbsTimer = 0.0f;
}

void
Camera_RestoreWithJumpCut(void)
{
	TheCamera.m_bRestoreByJumpCut = true;
	TheCamera.m_bLookingAtPlayer = true;
	TheCamera.m_bLookingAtVector = false;
	TheCamera.m_iTypeOfSwitch = JUMP_CUT;
	TheCamera.m_bUseNearClipScript = false;
	TheCamera.m_iModeObbeCamIsInForCar = OBBE_INVALID;
	TheCamera.m_fPositionAlongSpline = 0.0;
	TheCamera.m_bStartingSpline = false;
	TheCamera.m_bScriptParametersSetForInterPol = false;
	TheCamera.WhoIsInControlOfTheCamera = CAMCONTROL_GAME;
	TheCamera.m_bCameraJustRestored = true;
	TheCamera.m_bEnable1rstPersonCamCntrlsScript = false;
	TheCamera.m_bAllow1rstPersonWeaponsCamera = false;

	if(FindPlayerVehicle()){
		TheCamera.m_iModeToGoTo = CAMERA_MODE_CAM_ON_A_STRING;
		TheCamera.pTargetEntity = (CEntity*)FindPlayerVehicle();
	}else{
		TheCamera.m_iModeToGoTo = CAMERA_MODE_FOLLOWPED;
		TheCamera.pTargetEntity = (CEntity*)PLAYER;
	}

	if(PED(PLAYER)->m_nPedState == PED_ENTER_CAR ||
	   PED(PLAYER)->m_nPedState == PED_CARJACK ||
	   PED(PLAYER)->m_nPedState == PED_OPEN_DOOR){
		TheCamera.m_iModeToGoTo = CAMERA_MODE_CAM_ON_A_STRING;
		TheCamera.pTargetEntity = (CEntity*)PED(PLAYER)->m_pSeekTarget;
	}
	if(PED(PLAYER)->m_nPedState == PED_EXIT_CAR){
		TheCamera.m_iModeToGoTo = CAMERA_MODE_FOLLOWPED;
		TheCamera.pTargetEntity = (CEntity*)PLAYER;
	}

	TheCamera.m_bUseScriptZoomValuePed = false;
	TheCamera.m_bUseScriptZoomValueCar = false;
}

void
Camera_SetCamPositionForFixedMode(const CVector *Source, const CVector *UpOffSet)
{
	TheCamera.m_vecFixedModeSource = (*Source);
	TheCamera.m_vecFixedModeUpOffSet = (*UpOffSet);
	TheCamera.m_bGarageFixedCamPositionSet = false;
}


void
Camera_StartTransition(int16 newMode)
{
	bool switchFromFixedSyphon = false;
	bool switchSyphonMode = false;
	bool switchPedMode = false;
	bool switchPedToCar = false;
	bool switchFromFight = false;
	bool switchBikeToPed = false;
	bool switchFromFixed = false;
	bool switch1stPersonToVehicle = false;
	float betaOffset, targetBeta, camBeta, deltaBeta;
	int door;
	bool vehicleVertical;

	TheCamera.m_bItsOkToLookJustAtThePlayer = false;
	TheCamera.m_fFractionInterToStopMoving = 0.25f;
	TheCamera.m_fFractionInterToStopCatchUp = 0.75f;

	if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_SYPHON_CRIM_IN_FRONT ||
	   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_FOLLOWPED ||
	   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_SYPHON ||
	   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_SPECIAL_FIXED_FOR_SYPHON){
		if(newMode == CAMERA_MODE_SYPHON_CRIM_IN_FRONT ||
		   newMode == CAMERA_MODE_FOLLOWPED ||
		   newMode == CAMERA_MODE_SYPHON ||
		   newMode == CAMERA_MODE_SPECIAL_FIXED_FOR_SYPHON)
			switchPedMode = true;
		if(newMode == CAMERA_MODE_CAM_ON_A_STRING)
			switchPedToCar = true;
	}

	if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_SPECIAL_FIXED_FOR_SYPHON)
		switchFromFixedSyphon = true;
	if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_CAM_ON_A_STRING && newMode == CAMERA_MODE_FOLLOWPED && TheCamera.m_bPlayerWasOnBike)
		switchBikeToPed = true;
	if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_SYPHON_CRIM_IN_FRONT && newMode == CAMERA_MODE_SYPHON)
		switchSyphonMode = true;
	if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_FIGHT_CAM && newMode == CAMERA_MODE_FOLLOWPED)
		switchFromFight = true;
	if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_FIXED)
		switchFromFixed = true;

	TheCamera.m_bUseTransitionBeta = false;

	if((TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_SNIPER ||
	    TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_ROCKETLAUNCHER ||
	    TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_M16_1STPERSON ||
	    TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_SNIPER_RUNABOUT ||
	    TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_ROCKETLAUNCHER_RUNABOUT ||
	    TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_M16_1STPERSON_RUNABOUT ||
	    TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_FIGHT_CAM_RUNABOUT ||
	    TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_HELICANNON_1STPERSON ||
	    TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_CAMERA ||
	    TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_1STPERSON_RUNABOUT) &&
	   (ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_PED)){
		float angle = General_GetATanOfXY(TheCamera.Cams[TheCamera.ActiveCam].Front.x, TheCamera.Cams[TheCamera.ActiveCam].Front.y) - HALFPI;
		PED(TheCamera.pTargetEntity)->m_fRotationCur = angle;
		PED(TheCamera.pTargetEntity)->m_fRotationDest = angle;
	}

	TheCamera.Cams[TheCamera.ActiveCam].m_cvecCamFixedModeVector = TheCamera.m_vecFixedModeVector;
	TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity = TheCamera.pTargetEntity;
	TheCamera.Cams[TheCamera.ActiveCam].m_cvecCamFixedModeSource = TheCamera.m_vecFixedModeSource;
	TheCamera.Cams[TheCamera.ActiveCam].m_cvecCamFixedModeUpOffSet = TheCamera.m_vecFixedModeUpOffSet;
	TheCamera.Cams[TheCamera.ActiveCam].m_bCamLookingAtVector = TheCamera.m_bLookingAtVector;

	if(newMode == CAMERA_MODE_SNIPER ||
	   newMode == CAMERA_MODE_ROCKETLAUNCHER ||
	   newMode == CAMERA_MODE_M16_1STPERSON ||
	   newMode == CAMERA_MODE_SNIPER_RUNABOUT ||
	   newMode == CAMERA_MODE_ROCKETLAUNCHER_RUNABOUT ||
	   newMode == CAMERA_MODE_1STPERSON_RUNABOUT ||
	   newMode == CAMERA_MODE_M16_1STPERSON_RUNABOUT ||
	   newMode == CAMERA_MODE_FIGHT_CAM_RUNABOUT ||
	   newMode == CAMERA_MODE_HELICANNON_1STPERSON ||
	   newMode == CAMERA_MODE_CAMERA)
		TheCamera.Cams[TheCamera.ActiveCam].Alpha = 0.0f;

	switch(TheCamera.Cams[TheCamera.ActiveCam].Mode)
	case CAMERA_MODE_SNIPER_RUNABOUT:
	case CAMERA_MODE_ROCKETLAUNCHER_RUNABOUT:
	case CAMERA_MODE_1STPERSON_RUNABOUT:
	case CAMERA_MODE_M16_1STPERSON_RUNABOUT:
	case CAMERA_MODE_FIGHT_CAM_RUNABOUT:
	case CAMERA_MODE_CAMERA:
		if(newMode == CAMERA_MODE_CAM_ON_A_STRING || newMode == CAMERA_MODE_BEHINDBOAT)
			switch1stPersonToVehicle = true;

	switch(newMode){
	case CAMERA_MODE_BEHINDCAR:
		TheCamera.Cams[TheCamera.ActiveCam].BetaSpeed = 0.0f;
		break;

	case CAMERA_MODE_BEHINDBOAT:
		TheCamera.Cams[TheCamera.ActiveCam].BetaSpeed = 0.0f;
		break;

	case CAMERA_MODE_FOLLOWPED:
		// Getting out of vehicle normally
		betaOffset = DEGTORAD(55.0f);
		if(TheCamera.m_bJustCameOutOfGarage){
			TheCamera.m_bUseTransitionBeta = true;
			if(TheCamera.Cams[TheCamera.ActiveCam].Front.x != 0.0f || TheCamera.Cams[TheCamera.ActiveCam].Front.y != 0.0f)
				TheCamera.Cams[TheCamera.ActiveCam].m_fTransitionBeta = General_GetATanOfXY(TheCamera.Cams[TheCamera.ActiveCam].Front.x, TheCamera.Cams[TheCamera.ActiveCam].Front.y) + PI;
			else
				TheCamera.Cams[TheCamera.ActiveCam].m_fTransitionBeta = 0.0f;
		}
		if(TheCamera.m_bTargetJustCameOffTrain)
			TheCamera.m_bCamDirectlyInFront = true;
		if(TheCamera.Cams[TheCamera.ActiveCam].Mode != CAMERA_MODE_CAM_ON_A_STRING)
			break;
		TheCamera.m_bUseTransitionBeta = true;
		vehicleVertical = false;
		if(PED(TheCamera.pTargetEntity)->m_carInObjective &&
		   Forward(PED(TheCamera.pTargetEntity)->m_carInObjective).x == 0.0f &&
		   Forward(PED(TheCamera.pTargetEntity)->m_carInObjective).y == 0.0f)
			vehicleVertical = true;
		if(vehicleVertical){
			TheCamera.Cams[TheCamera.ActiveCam].m_fTransitionBeta = 0.0f;
			break;
		}
		camBeta = General_GetATanOfXY(TheCamera.Cams[TheCamera.ActiveCam].Front.x, TheCamera.Cams[TheCamera.ActiveCam].Front.y);
		if(PED(TheCamera.pTargetEntity)->m_carInObjective)
			targetBeta = General_GetATanOfXY(Forward(PED(TheCamera.pTargetEntity)->m_carInObjective).x, Forward(PED(TheCamera.pTargetEntity)->m_carInObjective).y);
		else
			targetBeta = camBeta;
		deltaBeta = targetBeta - camBeta;
		// Delegate the wrap of the angle to the C implementation
		CameraMath_MakeAngleLessThan180(&deltaBeta);
		deltaBeta = Abs(deltaBeta);

		door = PED(FindPlayerPed())->m_vehDoor;
		if(deltaBeta > HALFPI){
			if(PED(TheCamera.pTargetEntity)->m_carInObjective){
				if(Vehicle_IsUpsideDown((CVehicle*)PED(TheCamera.pTargetEntity)->m_carInObjective)){
					if(door == CAR_DOOR_LF || door == CAR_DOOR_LR)
						betaOffset = -DEGTORAD(95.0f);
				}else{
					if(door == CAR_DOOR_RF || door == CAR_DOOR_RR)
						betaOffset = -DEGTORAD(95.0f);
				}
			}
			TheCamera.Cams[TheCamera.ActiveCam].m_fTransitionBeta = targetBeta + betaOffset;
		}else{
			if(PED(TheCamera.pTargetEntity)->m_carInObjective){
				if(Vehicle_IsUpsideDown((CVehicle*)PED(TheCamera.pTargetEntity)->m_carInObjective)){
					if(door == CAR_DOOR_RF || door == CAR_DOOR_RR)
						betaOffset = -DEGTORAD(55.0f);
					else if(door == CAR_DOOR_LF || door == CAR_DOOR_LR)
						betaOffset = DEGTORAD(95.0f);
				}else{
					if(door == CAR_DOOR_LF || door == CAR_DOOR_LR)
						betaOffset = -DEGTORAD(55.0f);
					else if(door == CAR_DOOR_RF || door == CAR_DOOR_RR)
						betaOffset = DEGTORAD(95.0f);
				}
			}
			TheCamera.Cams[TheCamera.ActiveCam].m_fTransitionBeta = camBeta + PI;//targetBeta + betaOffset + PI;	// rouz edit
		}
		break;

	case CAMERA_MODE_SNIPER:
	case CAMERA_MODE_ROCKETLAUNCHER:
	case CAMERA_MODE_M16_1STPERSON:
	case CAMERA_MODE_SNIPER_RUNABOUT:
	case CAMERA_MODE_ROCKETLAUNCHER_RUNABOUT:
	case CAMERA_MODE_1STPERSON_RUNABOUT:
	case CAMERA_MODE_M16_1STPERSON_RUNABOUT:
	case CAMERA_MODE_FIGHT_CAM_RUNABOUT:
	case CAMERA_MODE_HELICANNON_1STPERSON:
	case CAMERA_MODE_CAMERA:
		if(FindPlayerVehicle())
			TheCamera.Cams[TheCamera.ActiveCam].Beta = Atan2(Forward(FindPlayerVehicle()).x, Forward(FindPlayerVehicle()).y);
		else
			TheCamera.Cams[TheCamera.ActiveCam].Beta = Atan2(Forward(PLAYER).x, Forward(PLAYER).y);
		break;

	case CAMERA_MODE_SYPHON:
		TheCamera.Cams[TheCamera.ActiveCam].Alpha = 0.0f;
		TheCamera.Cams[TheCamera.ActiveCam].AlphaSpeed = 0.0f;
		break;

	case CAMERA_MODE_CAM_ON_A_STRING:
		// Get into vehicle
		betaOffset = DEGTORAD(57.0f);
		if(!TheCamera.m_bLookingAtPlayer || TheCamera.m_bJustCameOutOfGarage)
			break;
		TheCamera.m_bUseTransitionBeta = true;
		TheCamera.Cams[TheCamera.ActiveCam].m_fTransitionBeta = General_GetATanOfXY(TheCamera.Cams[TheCamera.ActiveCam].Front.x, TheCamera.Cams[TheCamera.ActiveCam].Front.y);
		break;

	case CAMERA_MODE_PED_DEAD_BABY:
		TheCamera.Cams[TheCamera.ActiveCam].Alpha = DEGTORAD(15.0f);
		break;

	case CAMERA_MODE_FIGHT_CAM:
		TheCamera.Cams[TheCamera.ActiveCam].Beta = 0.0f;
		TheCamera.Cams[TheCamera.ActiveCam].BetaSpeed = 0.0f;
		TheCamera.Cams[TheCamera.ActiveCam].Alpha = 0.0f;
		TheCamera.Cams[TheCamera.ActiveCam].AlphaSpeed = 0.0f;
		break;
	}

	Cam_Init(&TheCamera.Cams[TheCamera.ActiveCam]);
	TheCamera.Cams[TheCamera.ActiveCam].Mode = newMode;

	TheCamera.m_uiTransitionDuration = 1350;
	if(switchSyphonMode)
		TheCamera.m_uiTransitionDuration = 1800;
	else if(switchFromFight)
		TheCamera.m_uiTransitionDuration = 750;
	else if(switchPedToCar){
		TheCamera.m_fFractionInterToStopMoving = 0.1f;
		TheCamera.m_fFractionInterToStopCatchUp = 0.9f;
		TheCamera.m_uiTransitionDuration = 750;
	}else if(switchFromFixedSyphon){
		TheCamera.m_fFractionInterToStopMoving = 0.0f;
		TheCamera.m_fFractionInterToStopCatchUp = 1.0f;
		TheCamera.m_uiTransitionDuration = 600;
	}else if(switchFromFixed){
		TheCamera.m_fFractionInterToStopMoving = 0.05f;
		TheCamera.m_fFractionInterToStopCatchUp = 0.95f;
	}else if(switchBikeToPed){
		TheCamera.m_uiTransitionDuration = 800;
	}else if(switch1stPersonToVehicle){
		TheCamera.m_fFractionInterToStopMoving = 0.0f;
		TheCamera.m_fFractionInterToStopCatchUp = 1.0f;
		TheCamera.m_uiTransitionDuration = 1;
	}else if(switchPedMode){
		TheCamera.m_fFractionInterToStopMoving = 0.5f;
		TheCamera.m_fFractionInterToStopCatchUp = 0.5f;
		TheCamera.m_uiTransitionDuration = 350;
	}else
		TheCamera.m_uiTransitionDuration = 1350;	// already set above
	TheCamera.m_uiTransitionState = 1;
	TheCamera.m_uiTimeTransitionStart = (*Timer_GetTimeInMilliseconds());
	TheCamera.m_uiTransitionJUSTStarted = 1;
	if(TheCamera.m_vecDoingSpecialInterPolation){
		TheCamera.m_cvecStartingSourceForInterPol = TheCamera.SourceDuringInter;
		TheCamera.m_cvecStartingTargetForInterPol = TheCamera.TargetDuringInter;
		TheCamera.m_cvecStartingUpForInterPol = TheCamera.UpDuringInter;
		TheCamera.m_fStartingAlphaForInterPol = TheCamera.m_fAlphaDuringInterPol;
		TheCamera.m_fStartingBetaForInterPol = TheCamera.m_fBetaDuringInterPol;
	}else{
		TheCamera.m_cvecStartingSourceForInterPol = TheCamera.Cams[TheCamera.ActiveCam].Source;
		TheCamera.m_cvecStartingTargetForInterPol = TheCamera.Cams[TheCamera.ActiveCam].m_cvecTargetCoorsForFudgeInter;
		TheCamera.m_cvecStartingUpForInterPol = TheCamera.Cams[TheCamera.ActiveCam].Up;
		TheCamera.m_fStartingAlphaForInterPol = TheCamera.Cams[TheCamera.ActiveCam].m_fTrueAlpha;
		TheCamera.m_fStartingBetaForInterPol = TheCamera.Cams[TheCamera.ActiveCam].m_fTrueBeta;
	}
	TheCamera.Cams[TheCamera.ActiveCam].m_bCamLookingAtVector = TheCamera.m_bLookingAtVector;
	TheCamera.Cams[TheCamera.ActiveCam].m_cvecCamFixedModeVector = TheCamera.m_vecFixedModeVector;
	TheCamera.Cams[TheCamera.ActiveCam].m_cvecCamFixedModeSource = TheCamera.m_vecFixedModeSource;
	TheCamera.Cams[TheCamera.ActiveCam].m_cvecCamFixedModeUpOffSet = TheCamera.m_vecFixedModeUpOffSet;
	TheCamera.Cams[TheCamera.ActiveCam].Mode = newMode;	// already done above
	TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity = TheCamera.pTargetEntity;
	TheCamera.m_uiTransitionState = 1;	// these three already done above
	TheCamera.m_uiTimeTransitionStart = (*Timer_GetTimeInMilliseconds());
	TheCamera.m_uiTransitionJUSTStarted = 1;
	TheCamera.m_fStartingFOVForInterPol = TheCamera.Cams[TheCamera.ActiveCam].FOV;
	TheCamera.m_cvecSourceSpeedAtStartInter = TheCamera.Cams[TheCamera.ActiveCam].m_cvecSourceSpeedOverOneFrame;
	TheCamera.m_cvecTargetSpeedAtStartInter = TheCamera.Cams[TheCamera.ActiveCam].m_cvecTargetSpeedOverOneFrame;
	TheCamera.m_cvecUpSpeedAtStartInter = TheCamera.Cams[TheCamera.ActiveCam].m_cvecUpOverOneFrame;
	TheCamera.m_fAlphaSpeedAtStartInter = TheCamera.Cams[TheCamera.ActiveCam].m_fAlphaSpeedOverOneFrame;
	TheCamera.m_fBetaSpeedAtStartInter = TheCamera.Cams[TheCamera.ActiveCam].m_fBetaSpeedOverOneFrame;
	TheCamera.m_fFOVSpeedAtStartInter = TheCamera.Cams[TheCamera.ActiveCam].m_fFovSpeedOverOneFrame;
	TheCamera.Cams[TheCamera.ActiveCam].ResetStatics = true;
	if(TheCamera.m_bLookingAtPlayer){
		if(switchPedMode)
			TheCamera.m_uiTransitionDurationTargetCoors = 350;
		else
			TheCamera.m_uiTransitionDurationTargetCoors = 600;
		TheCamera.m_fFractionInterToStopMovingTarget = 0.0f;
		TheCamera.m_fFractionInterToStopCatchUpTarget = 1.0f;
	}else{
		if(TheCamera.m_bScriptParametersSetForInterPol){
			TheCamera.m_fFractionInterToStopMoving = TheCamera.m_fScriptPercentageInterToStopMoving;
			TheCamera.m_fFractionInterToStopCatchUp = TheCamera.m_fScriptPercentageInterToCatchUp;
			TheCamera.m_uiTransitionDuration = TheCamera.m_fScriptTimeForInterPolation;
		}
		TheCamera.m_uiTransitionDurationTargetCoors = TheCamera.m_uiTransitionDuration;
		TheCamera.m_fFractionInterToStopMovingTarget = TheCamera.m_fFractionInterToStopMoving;
		TheCamera.m_fFractionInterToStopCatchUpTarget = TheCamera.m_fFractionInterToStopCatchUp;
	}
}

void
Camera_StartTransitionWhenNotFinishedInter(int16 mode)
{
	TheCamera.m_vecDoingSpecialInterPolation = true;
	Camera_StartTransition(mode);
}

void
Camera_StoreValuesDuringInterPol(CVector *source, CVector *target, CVector *up, float *FOV)
{
	TheCamera.SourceDuringInter = (*source);
	TheCamera.TargetDuringInter = (*target);
	TheCamera.UpDuringInter = (*up);
	TheCamera.FOVDuringInter = (*FOV);
	CVector Dist = VSub((*source), TheCamera.TargetDuringInter); // rouz edit (Claude)
	float DistOnGround = VMag2D(Dist);
	TheCamera.m_fBetaDuringInterPol = General_GetATanOfXY(Dist.x, Dist.y);
	TheCamera.m_fAlphaDuringInterPol = General_GetATanOfXY(DistOnGround, Dist.z);
}



void
Camera_SetWideScreenOn(void)
{
	TheCamera.m_WideScreenOn = true;
}

void
Camera_SetWideScreenOff(void)
{
	TheCamera.m_bWantsToSwitchWidescreenOff = TheCamera.m_WideScreenOn;
}

void
Camera_ProcessWideScreenOn(void)
{
	if(TheCamera.m_bWantsToSwitchWidescreenOff){
		TheCamera.m_bWantsToSwitchWidescreenOff = false;
		TheCamera.m_WideScreenOn = false;
		TheCamera.m_ScreenReductionPercentage = 0.0f;
		TheCamera.m_fFOV_Wide_Screen = 0.0f;
		TheCamera.m_fWideScreenReductionAmount = 0.0f;
	}else{
		TheCamera.m_fFOV_Wide_Screen = 0.3f*TheCamera.Cams[TheCamera.ActiveCam].FOV;
		TheCamera.m_fWideScreenReductionAmount = 1.0f;
		TheCamera.m_ScreenReductionPercentage = 30.0f;
	}
}

void
Camera_DrawBordersForWideScreen(void)
{
	float bottom, top;
	if (TheCamera.m_WideScreenOn) {
		float borderSize = (SCREEN_HEIGHT / 2) * (TheCamera.m_ScreenReductionPercentage / 100.f);
		top = borderSize - SCREEN_SCALE_Y(22.f);
		bottom = SCREEN_HEIGHT - borderSize - SCREEN_SCALE_Y(14.f);
	} else {
		top = 0.f;
		bottom = SCREEN_HEIGHT;
	}

	if(TheCamera.m_BlurType == MOTION_BLUR_NONE || TheCamera.m_BlurType == MOTION_BLUR_LIGHT_SCENE)
		Camera_SetMotionBlurAlpha(80);

	// top border
	DrawSolidRect(Rect_Make(0.0f, 0.0f, SCREEN_WIDTH, top), RGBA_Make(0, 0, 0, 255));

	// bottom border
	DrawSolidRect(Rect_Make(0.0f, bottom, SCREEN_WIDTH, SCREEN_HEIGHT), RGBA_Make(0, 0, 0, 255));
}



bool
Camera_IsItTimeForNewcam(int32 obbeMode, int32 time)
{
	CVehicle *veh;
	uint32 t = time;	// no annoying compiler warnings
	CVector fwd;

	if(obbeMode < 0)
		return true;
	switch(obbeMode){
	case OBBE_WHEEL:
		veh = FindPlayerVehicle();
		if(veh){
			if((VEH(veh)->m_vehType == VEHICLE_TYPE_BOAT) && ENT(TheCamera.pTargetEntity)->m_modelIndex != MI_SKIMMER)
				return true;
			if(ENT(veh)->m_modelIndex == MI_RHINO)
				return true;
			if(!LineOfSightClear(EntityPos(TheCamera.pTargetEntity), TheCamera.Cams[TheCamera.ActiveCam].Source, true, false, false, false, false, false, false))
				return true;
		}
		if((*Timer_GetTimeInMilliseconds()) > t+5000)
			return true;
		Camera_SetNearClipScript(0.6f);
		return false;
	case OBBE_1:
		if(FindPlayerVehicle() && (VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_BOAT) && ENT(TheCamera.pTargetEntity)->m_modelIndex != MI_SKIMMER)
			return true;
		if(!LineOfSightClear(PlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false, false, false, false))
			return true;

		fwd = VSub(PlayerCoors(), TheCamera.m_vecFixedModeSource); // rouz edit (Claude)
		fwd.z = 0.0f;

		// Delegate the distance checks to the C implementation
		return Camera_ScriptDistanceEnds(VMag(fwd), VDot((*PlayerInfo_FindPlayerSpeedP()), fwd), 40.0f, 1.6f);
	case OBBE_2:
		if(FindPlayerVehicle() && (VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_BOAT) && ENT(TheCamera.pTargetEntity)->m_modelIndex != MI_SKIMMER)
			return true;
		if(!LineOfSightClear(PlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false, false, false, false))
			return true;

		fwd = VSub(PlayerCoors(), TheCamera.m_vecFixedModeSource); // rouz edit (Claude)
		fwd.z = 0.0f;

		if(VMag(fwd) < 2.0f)
			// very close, fix near clip
			Camera_SetNearClipScript(Camera_ScriptNearClip(VMag(fwd)));
		// too far and driving away from cam
		if(Camera_ScriptTargetPullingAway(VMag(fwd), VDot((*PlayerInfo_FindPlayerSpeedP()), fwd), 29.0f))
			return true;
		// too close
		if(VMag(fwd) < 2.0f)
			return true;
		return false;
	case OBBE_3:
		if(!LineOfSightClear(PlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false, false, false, false))
			return true;

		fwd = VSub(PlayerCoors(), TheCamera.m_vecFixedModeSource); // rouz edit (Claude)
		fwd.z = 0.0f;

		// too far and driving away from cam
		if(Camera_ScriptTargetPullingAway(VMag(fwd), VDot((*PlayerInfo_FindPlayerSpeedP()), fwd), 48.0f))
			return true;
		return false;
	case OBBE_1STPERSON:
		return (*Timer_GetTimeInMilliseconds()) > t+3000;
	case OBBE_5:
		if(FindPlayerVehicle() && (VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_BOAT) && ENT(TheCamera.pTargetEntity)->m_modelIndex != MI_SKIMMER)
			return true;
		if(!LineOfSightClear(PlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false, false, false, false))
			return true;

		fwd = VSub(PlayerCoors(), TheCamera.m_vecFixedModeSource); // rouz edit (Claude)
		fwd.z = 0.0f;

		// too far and driving away from cam
		if(Camera_ScriptTargetPullingAway(VMag(fwd), VDot((*PlayerInfo_FindPlayerSpeedP()), fwd), 38.0f))
			return true;
		return false;
	case OBBE_ONSTRING:
		return (*Timer_GetTimeInMilliseconds()) > t+3000;
	case OBBE_COPCAR:
		return (*Timer_GetTimeInMilliseconds()) > t+2000 && !Entity_IsOnScreen((CEntity*)FindPlayerVehicle());
	case OBBE_COPCAR_WHEEL:
		if(FindPlayerVehicle() && (VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_BOAT))
			return true;
		if(!LineOfSightClear(EntityPos(TheCamera.pTargetEntity), TheCamera.Cams[TheCamera.ActiveCam].Source, true, false, false, false, false, false, false))
			return true;
		if((*Timer_GetTimeInMilliseconds()) > t+1000)
			return true;
		Camera_SetNearClipScript(0.6f);
		return false;

	// Ped modes
	case OBBE_9:
		if(!LineOfSightClear(PlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false, false, false, false))
			return true;

		fwd = VSub(PlayerCoors(), TheCamera.m_vecFixedModeSource); // rouz edit (Claude)
		fwd.z = 0.0f;

		// too far and driving away from cam
		if(Camera_ScriptTargetPullingAway(VMag(fwd), VDot((*PlayerInfo_FindPlayerSpeedP()), fwd), 20.0f))
			return true;
		return false;
	case OBBE_10:
		if(!LineOfSightClear(PlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false, false, false, false))
			return true;

		fwd = VSub(PlayerCoors(), TheCamera.m_vecFixedModeSource); // rouz edit (Claude)
		fwd.z = 0.0f;

		// too far and driving away from cam
		if(Camera_ScriptTargetPullingAway(VMag(fwd), VDot((*PlayerInfo_FindPlayerSpeedP()), fwd), 8.0f))
			return true;
		return false;
	case OBBE_11:
		if(!LineOfSightClear(PlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false, false, false, false))
			return true;

		fwd = VSub(PlayerCoors(), TheCamera.m_vecFixedModeSource); // rouz edit (Claude)
		fwd.z = 0.0f;

		// too far and driving away from cam
		if(Camera_ScriptTargetPullingAway(VMag(fwd), VDot((*PlayerInfo_FindPlayerSpeedP()), fwd), 25.0f))
			return true;
		return false;
	case OBBE_12:
		if(!LineOfSightClear(PlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false, false, false, false))
			return true;

		fwd = VSub(PlayerCoors(), TheCamera.m_vecFixedModeSource); // rouz edit (Claude)
		fwd.z = 0.0f;

		// too far and driving away from cam
		if(Camera_ScriptTargetPullingAway(VMag(fwd), VDot((*PlayerInfo_FindPlayerSpeedP()), fwd), 8.0f))
			return true;
		return false;
	case OBBE_13:
		return (*Timer_GetTimeInMilliseconds()) > t+5000;

	// Heli modes
	case OBBE_14:
		if(FindPlayerVehicle())
			if(!LineOfSightClear(EntityPos(TheCamera.pTargetEntity), TheCamera.Cams[TheCamera.ActiveCam].Source, true, false, false, false, false, false, false))
				return true;
		return (*Timer_GetTimeInMilliseconds()) > t+8000;
	case OBBE_15:
		if(FindPlayerVehicle()){
			if(!LineOfSightClear(PlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false, false, false, false))
				return true;
			fwd = VSub(PlayerCoors(), TheCamera.m_vecFixedModeSource); // rouz edit (Claude)
			fwd.z = 0.0f;

			// Delegate the distance checks to the C implementation
			if(Camera_ScriptDistanceEnds(VMag(fwd), VDot((*PlayerInfo_FindPlayerSpeedP()), fwd), 44.0f, 2.0f))
				return true;
		}
		return false;
	case OBBE_16:
		if(FindPlayerVehicle()){
			if(!LineOfSightClear(PlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false, false, false, false))
				return true;
			fwd = VSub(PlayerCoors(), TheCamera.m_vecFixedModeSource); // rouz edit (Claude)
			fwd.z = 0.0f;

			// Delegate the distance checks to the C implementation
			if(Camera_ScriptDistanceEnds(VMag(fwd), VDot((*PlayerInfo_FindPlayerSpeedP()), fwd), 50.0f, 3.0f))
				return true;
		}
		return false;
	case OBBE_17:
		if(FindPlayerVehicle()){
			if(!LineOfSightClear(PlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false, false, false, false))
				return true;
			fwd = VSub(PlayerCoors(), TheCamera.m_vecFixedModeSource); // rouz edit (Claude)
			fwd.z = 0.0f;

			// Delegate the distance checks to the C implementation
			if(Camera_ScriptDistanceOutOfRange(VMag(fwd), 50.0f, 2.0f))
				return true;
		}
		return false;
	case OBBE_18:
		if(FindPlayerVehicle()){
			if(!LineOfSightClear(PlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false, false, false, false))
				return true;
			fwd = VSub(PlayerCoors(), TheCamera.m_vecFixedModeSource); // rouz edit (Claude)

			// Delegate the distance checks to the C implementation
			if(Camera_ScriptDistanceOutOfRange(VMag(fwd), 57.0f, 1.0f))
				return true;
		}
		return false;
	case OBBE_19:
		if(FindPlayerVehicle()){
			if(!LineOfSightClear(PlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false, false, false, false))
				return true;
			fwd = VSub(PlayerCoors(), TheCamera.m_vecFixedModeSource); // rouz edit (Claude)
			fwd.z = 0.0f;

			// Delegate the distance checks to the C implementation
			if(Camera_ScriptDistanceOutOfRange(VMag(fwd), 36.0f, 2.0f))
				return true;
		}
		return false;
	case OBBE_ONSTRING_HELI:
		return (*Timer_GetTimeInMilliseconds()) > t+5000;

	default:
		return false;
	}
}

static CVector
ScriptCamAheadPosition(CVector coors, CVector speed, float ahead)
{
	CVector out;

	Camera_AheadPosition(&coors, &speed, ahead, &out);
	return V3(out.x, out.y, out.z);
}

static CVector
ScriptCamAheadAndSidePosition(CVector coors, CVector speed, float ahead, float side)
{
	CVector out;

	Camera_AheadAndSidePosition(&coors, &speed, ahead, side, &out);
	return V3(out.x, out.y, out.z);
}

bool
Camera_TryToStartNewCamMode(int obbeMode)
{
	CVehicle *veh;
	CVector target, camPos, playerSpeed, fwd, fwd2;
	float angle;
	float ground;
	bool foundGround;
	int i;

	if(obbeMode < 0)
		return true;
	switch(obbeMode){
	case OBBE_WHEEL:
		veh = FindPlayerVehicle();
		if(veh == nil || ((VEH(veh)->m_vehType == VEHICLE_TYPE_BOAT) && ENT(TheCamera.pTargetEntity)->m_modelIndex != MI_SKIMMER) || ENT(veh)->m_modelIndex == MI_RHINO)
			return false;
		target = MatTimes3x3(FindPlayerVehicle(), V3(-1.4f, -2.3f, 0.3f));
		target = VAdd(target, EntityPos(FindPlayerVehicle())); // rouz edit (Claude)
		if(!LineOfSightClear(EntityPos(veh), target, true, false, false, false, false, false, false))
			return false;
		Camera_TakeControl((CEntity*)veh, CAMERA_MODE_WHEELCAM, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_1:
		camPos = PlayerCoors();
		// Delegate the position ahead of and beside the player to the C implementation
		camPos = ScriptCamAheadAndSidePosition(camPos, (*PlayerInfo_FindPlayerSpeedP()), 20.0f, 3.0f);
		if(FindPlayerVehicle() && (VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_BOAT) && ENT(TheCamera.pTargetEntity)->m_modelIndex != MI_SKIMMER)
			return false;

		ground = World_FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z+5.0f, &foundGround);
		if(foundGround)
			camPos.z = ground + 1.5f;
		else{
			ground = World_FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z-5.0f, &foundGround);
			if(foundGround)
				camPos.z = ground + 1.5f;
		}
		if(!LineOfSightClear(PlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		fwd = VSub(PlayerCoors(), camPos); // rouz edit (Claude)
		fwd.z = 0.0f;
		// Delegate the distance checks to the C implementation
		switch(Camera_ScriptStartVerdict(VMag(fwd), VDot((*PlayerInfo_FindPlayerSpeedP()), fwd), 40.0f, 2.5f)){
		case 0: return false;
		case 1: return true;
		}

		Camera_SetCamPositionForFixedMode(&camPos, (CVector[1]){V3(0.0f, 0.0f, 0.0f)});
		Camera_TakeControl((CEntity*)FindPlayerEntity(), CAMERA_MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_2:
		if(FindPlayerVehicle() && (VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_BOAT) && ENT(TheCamera.pTargetEntity)->m_modelIndex != MI_SKIMMER)
			return false;
		camPos = PlayerCoors();
		// Delegate the position ahead of and beside the player to the C implementation
		camPos = ScriptCamAheadAndSidePosition(camPos, (*PlayerInfo_FindPlayerSpeedP()), 16.0f, 2.5f);

		ground = World_FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z+5.0f, &foundGround);
		if(foundGround)
			camPos.z = ground + 0.5f;
		else{
			ground = World_FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z-5.0f, &foundGround);
			if(foundGround)
				camPos.z = ground + 0.5f;
		}
		if(!LineOfSightClear(PlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		fwd = VSub(PlayerCoors(), camPos); // rouz edit (Claude)
		fwd.z = 0.0f;
		// Delegate the distance checks to the C implementation
		switch(Camera_ScriptStartVerdict(VMag(fwd), VDot((*PlayerInfo_FindPlayerSpeedP()), fwd), 29.0f, 2.0f)){
		case 0: return false;
		case 1: return true;
		}

		Camera_SetCamPositionForFixedMode(&camPos, (CVector[1]){V3(0.0f, 0.0f, 0.0f)});
		Camera_TakeControl((CEntity*)FindPlayerEntity(), CAMERA_MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_3:
		camPos = PlayerCoors();
		// Delegate the position ahead of and beside the player to the C implementation
		camPos = ScriptCamAheadAndSidePosition(camPos, (*PlayerInfo_FindPlayerSpeedP()), 30.0f, 8.0f);

		if(!LineOfSightClear(PlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		Camera_SetCamPositionForFixedMode(&camPos, (CVector[1]){V3(0.0f, 0.0f, 0.0f)});
		Camera_TakeControl((CEntity*)FindPlayerEntity(), CAMERA_MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_1STPERSON:
		Camera_TakeControl((CEntity*)FindPlayerEntity(), CAMERA_MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_5:
		camPos = PlayerCoors();
		// Delegate the position ahead of and beside the player to the C implementation
		camPos = ScriptCamAheadAndSidePosition(camPos, (*PlayerInfo_FindPlayerSpeedP()), 30.0f, 6.0f);

		ground = World_FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z+5.0f, &foundGround);
		if(foundGround)
			camPos.z = ground + 3.5f;
		else{
			ground = World_FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z-5.0f, &foundGround);
			if(foundGround)
				camPos.z = ground + 3.5f;
		}
		if(!LineOfSightClear(PlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		Camera_SetCamPositionForFixedMode(&camPos, (CVector[1]){V3(0.0f, 0.0f, 0.0f)});
		Camera_TakeControl((CEntity*)FindPlayerEntity(), CAMERA_MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_ONSTRING:
		Camera_TakeControl((CEntity*)FindPlayerEntity(), CAMERA_MODE_CAM_ON_A_STRING, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_COPCAR:
#ifdef FIX_BUGS
		if (Replay_IsPlayingBack()) // rouz edit (ChatGPT)
			return false;
#endif
		if(Wanted_GetWantedLevel(PLAYERDATA(FindPlayerPed())->m_pWanted) < 1)
			return false;
		if(FindPlayerVehicle() == nil)
			return false;
		if(FindPlayerVehicle() && (VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_BOAT) && ENT(TheCamera.pTargetEntity)->m_modelIndex != MI_SKIMMER)
			return false;
				// Access raw storage through the C store or pool API
		i = CPool_GetSize(Pools_GetVehiclePool());
				while(--i >= 0){
						// Access raw storage through the C store or pool API
			veh = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
						if(veh && (VEH(veh)->m_vehType == VEHICLE_TYPE_CAR) && veh != FindPlayerVehicle() && VEH(veh)->bIsLawEnforcer){
				float dx = EntityPos(veh).x - PlayerCoors().x;
				float dy = EntityPos(veh).y - PlayerCoors().y;
				float dist = VMag(VSub(EntityPos(veh), PlayerCoors())); // rouz edit (Claude)
				if(dist < 30.0f){
					if(Camera_CopCarFollowsPlayer(dx, dy, Forward(FindPlayerVehicle()).x, Forward(FindPlayerVehicle()).y, Forward(veh).x, Forward(veh).y)){
						Camera_TakeControl((CEntity*)veh, CAMERA_MODE_CAM_ON_A_STRING, JUMP_CUT, CAMCONTROL_OBBE);
						return true;
					}
				}
			}
		}
		return false;
	case OBBE_COPCAR_WHEEL:
#ifdef FIX_BUGS
		if (Replay_IsPlayingBack()) // rouz edit (ChatGPT)
			return false;
#endif
		if(Wanted_GetWantedLevel(PLAYERDATA(FindPlayerPed())->m_pWanted) < 1)
			return false;
		if(FindPlayerVehicle() == nil)
			return false;
		if(FindPlayerVehicle() && (VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_BOAT) && ENT(TheCamera.pTargetEntity)->m_modelIndex != MI_SKIMMER)
			return false;
				// Access raw storage through the C store or pool API
		i = CPool_GetSize(Pools_GetVehiclePool());
				while(--i >= 0){
						// Access raw storage through the C store or pool API
			veh = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
						if(veh && (VEH(veh)->m_vehType == VEHICLE_TYPE_CAR) && veh != FindPlayerVehicle() && VEH(veh)->bIsLawEnforcer){
				float dx = EntityPos(veh).x - PlayerCoors().x;
				float dy = EntityPos(veh).y - PlayerCoors().y;
				float dist = VMag(VSub(EntityPos(veh), PlayerCoors())); // rouz edit (Claude)
				if(dist < 30.0f){
					if(Camera_CopCarFollowsPlayer(dx, dy, Forward(FindPlayerVehicle()).x, Forward(FindPlayerVehicle()).y, Forward(veh).x, Forward(veh).y)){
						target = MatTimes3x3(veh, V3(-1.4f, -2.3f, 0.3f));
						target = VAdd(target, EntityPos(veh)); // rouz edit (Claude)
						if(!LineOfSightClear(EntityPos(veh), target, true, false, false, false, false, false, false))
							return false;
						Camera_TakeControl((CEntity*)veh, CAMERA_MODE_WHEELCAM, JUMP_CUT, CAMCONTROL_OBBE);
						return true;
					}
				}
			}
		}
		return false;

	case OBBE_9:
		camPos = PlayerCoors();
		// Delegate the position ahead of the player to the C implementation
		camPos = ScriptCamAheadPosition(camPos, (*PlayerInfo_FindPlayerSpeedP()), 15.0f);
		camPos = VAdd(camPos, V3(2.0f, 1.0f, 0.0f)); // rouz edit (Claude)

		ground = World_FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z+5.0f, &foundGround);
		if(foundGround)
			camPos.z = ground + 0.5f;
		else{
			ground = World_FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z-5.0f, &foundGround);
			if(foundGround)
				camPos.z = ground + 0.5f;
		}
		if(!LineOfSightClear(PlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		Camera_SetCamPositionForFixedMode(&camPos, (CVector[1]){V3(0.0f, 0.0f, 0.0f)});
		Camera_TakeControl((CEntity*)FindPlayerEntity(), CAMERA_MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_10:
		camPos = PlayerCoors();
		// Delegate the position ahead of the player to the C implementation
		camPos = ScriptCamAheadPosition(camPos, (*PlayerInfo_FindPlayerSpeedP()), 5.0f);
		camPos = VAdd(camPos, V3(2.0f, 1.0f, 0.5f)); // rouz edit (Claude)

		if(!LineOfSightClear(PlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		Camera_SetCamPositionForFixedMode(&camPos, (CVector[1]){V3(0.0f, 0.0f, 0.0f)});
		Camera_TakeControl((CEntity*)FindPlayerEntity(), CAMERA_MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_11:
		camPos = PlayerCoors();
		// Delegate the position ahead of the player to the C implementation
		camPos = ScriptCamAheadPosition(camPos, (*PlayerInfo_FindPlayerSpeedP()), 20.0f);
		camPos = VAdd(camPos, V3(2.0f, 1.0f, 20.0f)); // rouz edit (Claude)

		if(!LineOfSightClear(PlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		Camera_SetCamPositionForFixedMode(&camPos, (CVector[1]){V3(0.0f, 0.0f, 0.0f)});
		Camera_TakeControl((CEntity*)FindPlayerEntity(), CAMERA_MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_12:
		camPos = PlayerCoors();
		// Delegate the position ahead of the player to the C implementation
		camPos = ScriptCamAheadPosition(camPos, (*PlayerInfo_FindPlayerSpeedP()), 5.0f);
		camPos = VAdd(camPos, V3(2.0f, 1.0f, 10.5f)); // rouz edit (Claude)

		if(!LineOfSightClear(PlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		Camera_SetCamPositionForFixedMode(&camPos, (CVector[1]){V3(0.0f, 0.0f, 0.0f)});
		Camera_TakeControl((CEntity*)FindPlayerEntity(), CAMERA_MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_13:
#ifdef FIX_BUGS
		Camera_TakeControl((CEntity*)FindPlayerEntity(), CAMERA_MODE_TOP_DOWN_PED, JUMP_CUT, CAMCONTROL_OBBE);
#else
		Camera_TakeControl((CEntity*)FindPlayerEntity(), CAMERA_MODE_TOPDOWN, JUMP_CUT, CAMCONTROL_OBBE);
#endif
		return true;

	// Heli modes
	case OBBE_14:
		veh = FindPlayerVehicle();
		if(veh == nil)
			return false;
		target = MatTimes3x3(FindPlayerVehicle(), V3(-1.4f, -2.3f, 0.3f));
		target = VAdd(target, EntityPos(FindPlayerVehicle())); // rouz edit (Claude)
		if(!(VEH(veh)->m_vehType == VEHICLE_TYPE_BOAT) && !LineOfSightClear(EntityPos(veh), target, true, false, false, false, false, false, false))
			return false;
		Camera_TakeControl((CEntity*)veh, CAMERA_MODE_WHEELCAM, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_15:
		if(FindPlayerVehicle() == nil)
			return false;
		camPos = PlayerCoors();
		// Delegate the position ahead of the player to the C implementation
		camPos = ScriptCamAheadPosition(camPos, (*PlayerInfo_FindPlayerSpeedP()), 34.0f);
		camPos.z = PlayerCoors().z + 0.5f;
		if((VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_BOAT))
			camPos.z += 1.0f;

		if(!LineOfSightClear(PlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		fwd = VSub(PlayerCoors(), camPos); // rouz edit (Claude)
		fwd2 = VSub(PlayerCoors(), camPos); // rouz edit (Claude)
		fwd2.z = 0.0f;
		// Delegate the distance checks to the C implementation
		switch(Camera_ScriptStartVerdict(VMag(fwd), VDot((*PlayerInfo_FindPlayerSpeedP()), fwd2), 44.0f, 3.0f)){
		case 0: return false;
		case 1: return true;
		}

		Camera_SetCamPositionForFixedMode(&camPos, (CVector[1]){V3(0.0f, 0.0f, 0.0f)});
		Camera_TakeControl((CEntity*)FindPlayerEntity(), CAMERA_MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_16:
		if(FindPlayerVehicle() == nil)
			return false;
		camPos = PlayerCoors();
		// Delegate the direction to the C implementation
		playerSpeed = (*PlayerInfo_FindPlayerSpeedP());
		{
			CVector obbeDir;
			Camera_ObbeOffsetDirection(playerSpeed.x, playerSpeed.y, playerSpeed.z, DEGTORAD(60.0f), true, &obbeDir);
			playerSpeed = V3(obbeDir.x, obbeDir.y, obbeDir.z);
		}
		camPos = VAdd(camPos, VScale(playerSpeed, 30.0f)); // rouz edit (Claude)
		camPos.z = PlayerCoors().z - 5.5f;

		foundGround = false;
		ground = World_FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z+5.0f, &foundGround);
		if(foundGround)
			camPos.z = ground + 0.5f;
		else if(WaterLevel_GetWaterLevelNoWaves(camPos.x, camPos.y, camPos.z, &ground))
			// Delegate the raising above the water to the C implementation
			camPos.z = Camera_RaisedAboveWater(camPos.z, ground, FindPlayerVehicle() && (VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_BOAT));
		if(!LineOfSightClear(PlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		fwd = VSub(PlayerCoors(), camPos); // rouz edit (Claude)
		// Delegate the distance checks to the C implementation
		switch(Camera_ScriptStartRangeVerdict(VMag(fwd), 50.0f, 3.0f)){
		case 0: return false;
		case 1: return true;
		}

		Camera_SetCamPositionForFixedMode(&camPos, (CVector[1]){V3(0.0f, 0.0f, 0.0f)});
		Camera_TakeControl((CEntity*)FindPlayerEntity(), CAMERA_MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_17:
		if(FindPlayerVehicle() == nil)
			return false;
		camPos = PlayerCoors();
		// Delegate the direction to the C implementation
		playerSpeed = (*PlayerInfo_FindPlayerSpeedP());
		{
			CVector obbeDir;
			Camera_ObbeOffsetDirection(playerSpeed.x, playerSpeed.y, playerSpeed.z, DEGTORAD(190.0f), true, &obbeDir);
			playerSpeed = V3(obbeDir.x, obbeDir.y, obbeDir.z);
		}
		camPos = VAdd(camPos, VScale(playerSpeed, 25.0f)); // rouz edit (Claude)
		camPos.z = PlayerCoors().z - 1.0f;

		foundGround = false;
		ground = World_FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z+5.0f, &foundGround);
		if(foundGround)
			camPos.z = ground + 0.5f;
		else if(WaterLevel_GetWaterLevelNoWaves(camPos.x, camPos.y, camPos.z, &ground))
			// Delegate the raising above the water to the C implementation
			camPos.z = Camera_RaisedAboveWater(camPos.z, ground, FindPlayerVehicle() && (VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_BOAT));
		if(!LineOfSightClear(PlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		fwd = VSub(PlayerCoors(), camPos); // rouz edit (Claude)
		fwd2 = VSub(PlayerCoors(), camPos); // rouz edit (Claude)
		fwd2.z = 0.0f;
		// Delegate the distance checks to the C implementation
		switch(Camera_ScriptStartVerdict(VMag(fwd), VDot((*PlayerInfo_FindPlayerSpeedP()), fwd2), 50.0f, 2.0f)){
		case 0: return false;
		case 1: return true;
		}

		Camera_SetCamPositionForFixedMode(&camPos, (CVector[1]){V3(0.0f, 0.0f, 0.0f)});
		Camera_TakeControl((CEntity*)FindPlayerEntity(), CAMERA_MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_18:
		camPos = PlayerCoors();
		if(FindPlayerVehicle() && (VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_BOAT))
			camPos.z += 23.0f;
		else
			camPos.z -= 23.0f;
		// Delegate the direction to the C implementation
		playerSpeed = (*PlayerInfo_FindPlayerSpeedP());
		{
			CVector obbeDir;
			Camera_ObbeOffsetDirection(playerSpeed.x, playerSpeed.y, playerSpeed.z, DEGTORAD(145.0f), false, &obbeDir);
			playerSpeed = V3(obbeDir.x, obbeDir.y, obbeDir.z);
		}
		camPos = VAdd(camPos, VScale(playerSpeed, 15.0f)); // rouz edit (Claude)

		foundGround = false;
		ground = World_FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z+5.0f, &foundGround);
#ifdef FIX_BUGS
		if(foundGround)
#else
		if(ground == true)
#endif
		{
			// Delegate the raising above the ground to the C implementation
			camPos.z = Camera_RaisedAboveGround(camPos.z, ground);
		}else if(WaterLevel_GetWaterLevelNoWaves(camPos.x, camPos.y, camPos.z, &ground)){
			// Delegate the raising above the water to the C implementation
			camPos.z = Camera_RaisedAboveWater(camPos.z, ground, FindPlayerVehicle() && (VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_BOAT));
		}
		if(!LineOfSightClear(PlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		fwd = VSub(PlayerCoors(), camPos); // rouz edit (Claude)
		// Delegate the distance checks to the C implementation
		switch(Camera_ScriptStartRangeVerdict(VMag(fwd), 57.0f, 1.0f)){
		case 0: return false;
		case 1: return true;
		}

		Camera_SetCamPositionForFixedMode(&camPos, (CVector[1]){V3(0.0f, 0.0f, 0.0f)});
		Camera_TakeControl((CEntity*)FindPlayerEntity(), CAMERA_MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_19:
		camPos = PlayerCoors();
		if(FindPlayerVehicle() && (VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_BOAT))
			camPos.z += 4.0f;
		else
			camPos.z -= 1.0f;
		// Delegate the direction to the C implementation
		playerSpeed = (*PlayerInfo_FindPlayerSpeedP());
		{
			CVector obbeDir;
			Camera_ObbeOffsetDirection(playerSpeed.x, playerSpeed.y, playerSpeed.z, DEGTORAD(28.0f), false, &obbeDir);
			playerSpeed = V3(obbeDir.x, obbeDir.y, obbeDir.z);
		}
		camPos = VAdd(camPos, VScale(playerSpeed, 12.5f)); // rouz edit (Claude)

		foundGround = false;
		ground = World_FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z+5.0f, &foundGround);
#ifdef FIX_BUGS
		if(foundGround)
#else
		if(ground == true)
#endif
		{
			// Delegate the raising above the ground to the C implementation
			camPos.z = Camera_RaisedAboveGround(camPos.z, ground);
		}else if(WaterLevel_GetWaterLevelNoWaves(camPos.x, camPos.y, camPos.z, &ground)){
			// Delegate the raising above the water to the C implementation
			camPos.z = Camera_RaisedAboveWater(camPos.z, ground, FindPlayerVehicle() && (VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_BOAT));
		}
		if(!LineOfSightClear(PlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		fwd = VSub(PlayerCoors(), camPos); // rouz edit (Claude)
		// Delegate the distance checks to the C implementation
		switch(Camera_ScriptStartRangeVerdict(VMag(fwd), 36.0f, 2.0f)){
		case 0: return false;
		case 1: return true;
		}

		Camera_SetCamPositionForFixedMode(&camPos, (CVector[1]){V3(0.0f, 0.0f, 0.0f)});
		Camera_TakeControl((CEntity*)FindPlayerEntity(), CAMERA_MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_ONSTRING_HELI:
		Camera_TakeControl((CEntity*)FindPlayerEntity(), CAMERA_MODE_CAM_ON_A_STRING, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	default:
		return false;
	}
}

int32 SequenceOfCarCams[16] = {
	OBBE_WHEEL, OBBE_COPCAR, OBBE_3, OBBE_1, OBBE_3, OBBE_COPCAR_WHEEL,
	OBBE_2, OBBE_3, OBBE_COPCAR_WHEEL, OBBE_COPCAR, OBBE_2, OBBE_3,
	OBBE_5, OBBE_3,
	OBBE_ONSTRING	// actually unused...
};

void
Camera_ProcessObbeCinemaCameraCar(void)
{
	static int OldMode = -1;
	static int32 TimeForNext = 0;
	int i = 0;

	if(!bDidWeProcessAnyCinemaCam){
		OldMode = -1;
		bSwitchedToObbeCam = true;
	}

	if(!bDidWeProcessAnyCinemaCam || Camera_IsItTimeForNewcam(SequenceOfCarCams[OldMode], TimeForNext)){
		// This is very strange code...
		for(OldMode = (OldMode+1) % 14;
		    !Camera_TryToStartNewCamMode(SequenceOfCarCams[OldMode]) && i <= 14;
		    OldMode = (OldMode+1) % 14)
			i++;
		TimeForNext = (*Timer_GetTimeInMilliseconds());
		if(i >= 14){
			OldMode = 14;
			Camera_TryToStartNewCamMode(SequenceOfCarCams[14]);
		}
	}

	TheCamera.m_iModeObbeCamIsInForCar = OldMode;
	bDidWeProcessAnyCinemaCam = true;
}

int32 SequenceOfHeliCams[6] = { OBBE_14, OBBE_15, OBBE_16, OBBE_17, OBBE_18, OBBE_19 };

void
Camera_ProcessObbeCinemaCameraHeli(void)
{
	static int OldMode = -1;
	static int32 TimeForNext = 0;
	int i = 0;

	if(!bDidWeProcessAnyCinemaCam){
		OldMode = -1;
		bSwitchedToObbeCam = true;
	}

	if(!bDidWeProcessAnyCinemaCam || Camera_IsItTimeForNewcam(SequenceOfHeliCams[OldMode], TimeForNext)){
		// This is very strange code...
		for(OldMode = (OldMode+1) % 6;
		    !Camera_TryToStartNewCamMode(SequenceOfCarCams[OldMode]) && i <= 6;
		    OldMode = (OldMode+1) % 6)
			i++;
		if(i >= 6){
			OldMode = 6;
			if(TheCamera.Cams[TheCamera.ActiveCam].Mode != CAMERA_MODE_CAM_ON_A_STRING){
				Camera_TryToStartNewCamMode(OBBE_ONSTRING_HELI);
				TimeForNext = (*Timer_GetTimeInMilliseconds());
			}
		}else
			TimeForNext = (*Timer_GetTimeInMilliseconds());
	}

	TheCamera.m_iModeObbeCamIsInForCar = OldMode;
	bDidWeProcessAnyCinemaCam = true;
}

int32 SequenceOfPedCams[5] = { OBBE_9, OBBE_10, OBBE_11, OBBE_12, OBBE_13 };

void
Camera_ProcessObbeCinemaCameraPed(void)
{
	// static bool bObbePedProcessed = false;	// unused
	static int PedOldMode = -1;
	static int32 PedTimeForNext = 0;

	if(!bDidWeProcessAnyCinemaCam)
		PedOldMode = -1;

	if(!bDidWeProcessAnyCinemaCam || Camera_IsItTimeForNewcam(SequenceOfPedCams[PedOldMode], PedTimeForNext)){
		for(PedOldMode = (PedOldMode+1) % 5;
		    !Camera_TryToStartNewCamMode(SequenceOfPedCams[PedOldMode]);
		    PedOldMode = (PedOldMode+1) % 5);
		PedTimeForNext = (*Timer_GetTimeInMilliseconds());
	}
	bDidWeProcessAnyCinemaCam = true;
}

void
Camera_DontProcessObbeCinemaCamera(void)
{
	bDidWeProcessAnyCinemaCam = false;
}

#ifdef GTA_TRAIN
void
Camera_LoadTrainCamNodes(char const *name)
{
	FileMgr_SetDir("data");

	char token[16] = { 0 };
	char filename[16] = { 0 };
	uint8 *buf;
	ssize_t bufpos = 0;
	int field = 0;
	int tokpos = 0;
	char c;
	int i;
	ssize_t len;

	strcpy(filename, name);
	len = (int)strlen(filename);
	filename[len] = '.';
	filename[len+1] = 'd';
	filename[len+2] = 'a';
	filename[len+3] = 't';

	TheCamera.m_uiNumberOfTrainCamNodes = 0;

	buf = (uint8*)malloc(20000); // rouz edit (ChatGPT)
	len = FileMgr_LoadFile(filename, buf, 20000, "r");

	for(i = 0; i < MAX_NUM_OF_NODES; i++){
		TheCamera.m_arrTrainCamNode[i].m_cvecPointToLookAt = V3(0.0f, 0.0f, 0.0f);
		TheCamera.m_arrTrainCamNode[i].m_cvecMinPointInRange = V3(0.0f, 0.0f, 0.0f);
		TheCamera.m_arrTrainCamNode[i].m_cvecMaxPointInRange = V3(0.0f, 0.0f, 0.0f);
		TheCamera.m_arrTrainCamNode[i].m_fDesiredFOV = 0.0f;
		TheCamera.m_arrTrainCamNode[i].m_fNearClip = 0.0f;
	}

	while(bufpos <= len){
		c = buf[bufpos];
		switch(c){
		case '-':
		case '.':
		case '0': case '1': case '2': case '3': case '4':
		case '5': case '6': case '7': case '8': case '9':
//		case '10': case '11': case '12': case '13':	// ahem...
			token[tokpos++] = c;
			bufpos++;
			break;

		case ',':
		case ';':	// game has the code for this duplicated but we handle both under the same case
			switch((field+14)%14){
			case 0:
				TheCamera.m_arrTrainCamNode[TheCamera.m_uiNumberOfTrainCamNodes].m_cvecCamPosition.x = atof(token);
				break;
			case 1:
				TheCamera.m_arrTrainCamNode[TheCamera.m_uiNumberOfTrainCamNodes].m_cvecCamPosition.y = atof(token);
				break;
			case 2:
				TheCamera.m_arrTrainCamNode[TheCamera.m_uiNumberOfTrainCamNodes].m_cvecCamPosition.z = atof(token);
				break;
			case 3:
				TheCamera.m_arrTrainCamNode[TheCamera.m_uiNumberOfTrainCamNodes].m_cvecPointToLookAt.x = atof(token);
				break;
			case 4:
				TheCamera.m_arrTrainCamNode[TheCamera.m_uiNumberOfTrainCamNodes].m_cvecPointToLookAt.y = atof(token);
				break;
			case 5:
				TheCamera.m_arrTrainCamNode[TheCamera.m_uiNumberOfTrainCamNodes].m_cvecPointToLookAt.z = atof(token);
				break;
			case 6:
				TheCamera.m_arrTrainCamNode[TheCamera.m_uiNumberOfTrainCamNodes].m_cvecMinPointInRange.x = atof(token);
				break;
			case 7:
				TheCamera.m_arrTrainCamNode[TheCamera.m_uiNumberOfTrainCamNodes].m_cvecMinPointInRange.y = atof(token);
				break;
			case 8:
				TheCamera.m_arrTrainCamNode[TheCamera.m_uiNumberOfTrainCamNodes].m_cvecMinPointInRange.z = atof(token);
				break;
			case 9:
				TheCamera.m_arrTrainCamNode[TheCamera.m_uiNumberOfTrainCamNodes].m_cvecMaxPointInRange.x = atof(token);
				break;
			case 10:
				TheCamera.m_arrTrainCamNode[TheCamera.m_uiNumberOfTrainCamNodes].m_cvecMaxPointInRange.y = atof(token);
				break;
			case 11:
				TheCamera.m_arrTrainCamNode[TheCamera.m_uiNumberOfTrainCamNodes].m_cvecMaxPointInRange.z = atof(token);
				break;
			case 12:
				TheCamera.m_arrTrainCamNode[TheCamera.m_uiNumberOfTrainCamNodes].m_fDesiredFOV = atof(token);
				break;
			case 13:
				TheCamera.m_arrTrainCamNode[TheCamera.m_uiNumberOfTrainCamNodes].m_fNearClip = atof(token);
				TheCamera.m_uiNumberOfTrainCamNodes++;
				break;
			}
			field++;
			bufpos++;
			memset(token, 0, sizeof(token));
			tokpos = 0;
			break;

		default:
			bufpos++;
			break;
		}
	}

	free(buf); // rouz edit (ChatGPT)
	FileMgr_SetDir("");
}

void
Camera_Process_Train_Camera_Control(void)
{
	bool found = false;
	CTrain *target = (CTrain*)TheCamera.pTargetEntity;
	TheCamera.m_bUseSpecialFovTrain = true;
	static bool OKtoGoBackToNodeCam = true;	// only ever set to true
	uint32 i;

	if(target->m_nTrackId == TRACK_ELTRAIN && !TheCamera.m_bAboveGroundTrainNodesLoaded){
		TheCamera.m_bAboveGroundTrainNodesLoaded = true;
		TheCamera.m_bBelowGroundTrainNodesLoaded = false;
		Camera_LoadTrainCamNodes("Train");
		TheCamera.m_uiTimeLastChange = (*Timer_GetTimeInMilliseconds());
		OKtoGoBackToNodeCam = true;
		TheCamera.m_iCurrentTrainCamNode = 0;
	}
	if(target->m_nTrackId == TRACK_SUBWAY && !TheCamera.m_bBelowGroundTrainNodesLoaded){
		TheCamera.m_bBelowGroundTrainNodesLoaded = true;
		TheCamera.m_bAboveGroundTrainNodesLoaded = false;
		Camera_LoadTrainCamNodes("Train2");
		TheCamera.m_uiTimeLastChange = (*Timer_GetTimeInMilliseconds());
		OKtoGoBackToNodeCam = true;
		TheCamera.m_iCurrentTrainCamNode = 0;
	}

	TheCamera.m_bTargetJustBeenOnTrain = true;
	uint32 node = TheCamera.m_iCurrentTrainCamNode;
	for(i = 0; i < TheCamera.m_uiNumberOfTrainCamNodes && !found; i++){
		if(Placeable_IsWithinArea3D(Entity_GetPlaceable((CEntity*)target), TheCamera.m_arrTrainCamNode[node].m_cvecMinPointInRange.x, TheCamera.m_arrTrainCamNode[node].m_cvecMinPointInRange.y, TheCamera.m_arrTrainCamNode[node].m_cvecMinPointInRange.z, TheCamera.m_arrTrainCamNode[node].m_cvecMaxPointInRange.x, TheCamera.m_arrTrainCamNode[node].m_cvecMaxPointInRange.y, TheCamera.m_arrTrainCamNode[node].m_cvecMaxPointInRange.z)){
			TheCamera.m_iCurrentTrainCamNode = node;
			found = true;
		}
		node++;
		if(node >= TheCamera.m_uiNumberOfTrainCamNodes)
			node = 0;
	}
#ifdef FIX_BUGS
	// Not really a bug but be nice and respect the debug mode
	if(DebugCamMode){
		Camera_TakeControl((CEntity*)target, DebugCamMode, JUMP_CUT, CAMCONTROL_SCRIPT);
		return;
	}
#endif

	if(found){
		Camera_SetWideScreenOn();
		if(VDot(MOVESPEED(TheCamera.pTargetEntity), Forward(TheCamera.pTargetEntity)) < 0.001f){
			Camera_TakeControl((CEntity*)FindPlayerPed(), CAMERA_MODE_FOLLOWPED, JUMP_CUT, CAMCONTROL_SCRIPT);
			if(TrainDoor_IsFullyOpen(&TRAIN(target)->Doors[0])) // rouz edit (Claude)
				Camera_SetWideScreenOff();
		}else{
			Camera_SetCamPositionForFixedMode(&TheCamera.m_arrTrainCamNode[TheCamera.m_iCurrentTrainCamNode].m_cvecCamPosition, (CVector[1]){V3(0.0f, 0.0f, 0.0f)});
			if(TheCamera.m_arrTrainCamNode[TheCamera.m_iCurrentTrainCamNode].m_cvecPointToLookAt.x == 999.0f &&
			   TheCamera.m_arrTrainCamNode[TheCamera.m_iCurrentTrainCamNode].m_cvecPointToLookAt.y == 999.0f &&
			   TheCamera.m_arrTrainCamNode[TheCamera.m_iCurrentTrainCamNode].m_cvecPointToLookAt.z == 999.0f)
				Camera_TakeControl((CEntity*)target, CAMERA_MODE_FIXED, JUMP_CUT, CAMCONTROL_SCRIPT);
			else
				Camera_TakeControlNoEntity(&TheCamera.m_arrTrainCamNode[TheCamera.m_iCurrentTrainCamNode].m_cvecPointToLookAt, JUMP_CUT, CAMCONTROL_SCRIPT);
			RwCameraSetNearClipPlane(Scene.camera, TheCamera.m_arrTrainCamNode[TheCamera.m_iCurrentTrainCamNode].m_fNearClip);
		}
	}else{
		if(VDot(MOVESPEED(TheCamera.pTargetEntity), Forward(TheCamera.pTargetEntity)) < 0.001f){
			Camera_TakeControl((CEntity*)FindPlayerPed(), CAMERA_MODE_FOLLOWPED, JUMP_CUT, CAMCONTROL_SCRIPT);
			if(TrainDoor_IsFullyOpen(&TRAIN(target)->Doors[0])) // rouz edit (Claude)
				Camera_SetWideScreenOff();
		}
	}
}
#endif


void
Camera_LoadPathSplines(int file)
{
	bool reading = true;
	char c, token[32] = { 0 };
	int i, j, n;

	n = 0;

	Camera_DeleteCutSceneCamDataMemory();
	for(i = 0; i < MAX_NUM_OF_SPLINETYPES; i++)
		TheCamera.m_arrPathArray[i].m_arr_PathData = (float*)malloc(sizeof(float)*CAMPATHSPLINES_MAXPATHLENGTH); // rouz edit (ChatGPT)

//	Why is this gone?
//	for(i = 0; i < MAX_NUM_OF_SPLINETYPES; i++)
//		for(j = 0; j < CCamPathSplines::MAXPATHLENGTH; j++)
//			m_arrPathArray[i].m_arr_PathData[j] = 0.0f;

	TheCamera.m_bStartingSpline = false;

	i = 0;
	j = 0;
	while(reading){
		FileMgr_Read(file, &c, 1);
		switch(c){
		case '\0':
			reading = false;
			break;

		case '+': case '-': case '.':
		case '0': case '1': case '2': case '3': case '4':
		case '5': case '6': case '7': case '8': case '9':
		case 'e': case 'E':
			token[n++] = c;
			break;

		case ',':
#ifdef FIX_BUGS
			if(i < MAX_NUM_OF_SPLINETYPES && j < CAMPATHSPLINES_MAXPATHLENGTH)
#endif
			TheCamera.m_arrPathArray[i].m_arr_PathData[j] = atof(token);
			j++;
			memset(token, 0, 32);
			n = 0;
			break;

		case ';':
#ifdef FIX_BUGS
			if(i < MAX_NUM_OF_SPLINETYPES && j < CAMPATHSPLINES_MAXPATHLENGTH)
#endif
			TheCamera.m_arrPathArray[i].m_arr_PathData[j] = atof(token);
			i++;
			j = 0;
			if (i == MAX_NUM_OF_SPLINETYPES)
				reading = false;
			memset(token, 0, 32);
			n = 0;
		}
	}
}

void
Camera_DeleteCutSceneCamDataMemory(void)
{
	int i;
	for(i = 0; i < MAX_NUM_OF_SPLINETYPES; i++)
		if(TheCamera.m_arrPathArray[i].m_arr_PathData){
			free(TheCamera.m_arrPathArray[i].m_arr_PathData); // rouz edit (ChatGPT)
			TheCamera.m_arrPathArray[i].m_arr_PathData = nil;
		}
}

void
Camera_FinishCutscene(void)
{
	Camera_SetPercentAlongCutScene(100.0f);
	TheCamera.m_fPositionAlongSpline = 1.0f;
	TheCamera.m_bcutsceneFinished = true;
}

uint32
Camera_GetCutSceneFinishTime(void)
{
	int cam = TheCamera.ActiveCam;
	if (TheCamera.Cams[cam].Mode == CAMERA_MODE_FLYBY)
		return TheCamera.Cams[cam].m_uiFinishTime;
	cam = (cam + 1) % 2;
	if (TheCamera.Cams[cam].Mode == CAMERA_MODE_FLYBY)
		return TheCamera.Cams[cam].m_uiFinishTime;

	return 0;
}

void
Camera_SetCamCutSceneOffSet(const CVector *pos)
{
	TheCamera.m_vecCutSceneOffset = (*pos);
};

void
Camera_SetPercentAlongCutScene(float percent)
{
	if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_FLYBY)
		TheCamera.Cams[TheCamera.ActiveCam].m_fTimeElapsedFloat = percent/100.0f * TheCamera.Cams[TheCamera.ActiveCam].m_uiFinishTime;
	else if(TheCamera.Cams[(TheCamera.ActiveCam+1)%2].Mode == CAMERA_MODE_FLYBY)
		TheCamera.Cams[(TheCamera.ActiveCam+1)%2].m_fTimeElapsedFloat = percent/100.0f * TheCamera.Cams[(TheCamera.ActiveCam+1)%2].m_uiFinishTime;
}

void
Camera_SetParametersForScriptInterpolation(float stopMoving, float catchUp, int32 time)
{
	TheCamera.m_fScriptPercentageInterToStopMoving = stopMoving * 0.01f;
	TheCamera.m_fScriptPercentageInterToCatchUp = catchUp * 0.01f;
	TheCamera.m_fScriptTimeForInterPolation = time;
	TheCamera.m_bScriptParametersSetForInterPol = true;
}

void
Camera_SetZoomValueFollowPedScript(int16 dist)
{
	switch (dist) {
	case 0: TheCamera.m_fPedZoomValueScript = 0.25f; break;
	case 1: TheCamera.m_fPedZoomValueScript = 1.5f; break;
	case 2: TheCamera.m_fPedZoomValueScript = 2.9f; break;
	default: break;
	}

	TheCamera.m_bUseScriptZoomValuePed = true;
}

void
Camera_SetZoomValueCamStringScript(int16 dist)
{
	if ((ENT(TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity)->m_type == ENTITY_TYPE_VEHICLE)) {
		int vehApp = Vehicle_GetAppearance((CVehicle*)TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity);
		int vehArrPos = 0;
		Camera_GetArrPosForVehicleType(vehApp, &vehArrPos);

#ifdef FREE_CAM
		if (Camera_bFreeCam) {
			switch (dist) {
			case 0: TheCamera.m_fCarZoomValueScript = LCS_ZOOM_ONE_DISTANCE[vehArrPos]; break;
			case 1: TheCamera.m_fCarZoomValueScript = LCS_ZOOM_TWO_DISTANCE[vehArrPos]; break;
			case 2: TheCamera.m_fCarZoomValueScript = LCS_ZOOM_THREE_DISTANCE[vehArrPos]; break;
			default: break;
			}
		}
		else
#endif
		{
			switch (dist) {
			case 0: TheCamera.m_fCarZoomValueScript = ZOOM_ONE_DISTANCE[vehArrPos]; break;
			case 1: TheCamera.m_fCarZoomValueScript = ZOOM_TWO_DISTANCE[vehArrPos]; break;
			case 2: TheCamera.m_fCarZoomValueScript = ZOOM_THREE_DISTANCE[vehArrPos]; break;
			default: break;
			}
		}

		TheCamera.m_bUseScriptZoomValueCar = true;
	} else {
		switch (dist) {
		case 0: TheCamera.m_fPedZoomValueScript = 0.25f; break;
		case 1: TheCamera.m_fPedZoomValueScript = 1.5f; break;
		case 2: TheCamera.m_fPedZoomValueScript = 2.9f; break;
		default: break;
		}

		TheCamera.m_bUseScriptZoomValuePed = true;
	}
}

void
Camera_SetNearClipScript(float clip)
{
	TheCamera.m_fNearClipScript = clip;
	TheCamera.m_bUseNearClipScript = true;
}



void
Camera_ProcessFade(void)
{
	if(TheCamera.m_bFading){
		if(TheCamera.m_iFadingDirection == FADE_IN){
			if(TheCamera.m_fTimeToFadeOut != 0.0f)
				TheCamera.m_fFLOATingFade -= Timer_GetTimeStepInSeconds() * 255.0f / TheCamera.m_fTimeToFadeOut;
			else
				TheCamera.m_fFLOATingFade = 0.0f;
			if (TheCamera.m_fFLOATingFade <= 0.0f) {
				TheCamera.m_bFading = false;
				TheCamera.m_fFLOATingFade = 0.0f;
			}
		}else if(TheCamera.m_iFadingDirection == FADE_OUT){
			if(TheCamera.m_fTimeToFadeOut != 0.0f)
				TheCamera.m_fFLOATingFade += Timer_GetTimeStepInSeconds() * 255.0f / TheCamera.m_fTimeToFadeOut;
			else
				TheCamera.m_fFLOATingFade = 255.0f;
			if (TheCamera.m_fFLOATingFade >= 255.0f) {
				TheCamera.m_bFading = false;
				TheCamera.m_fFLOATingFade = 255.0f;
			}
		}
		Draw_FadeValue = TheCamera.m_fFLOATingFade;
	}
}

void
Camera_ProcessMusicFade(void)
{
	if(TheCamera.m_bMusicFading){
		if(TheCamera.m_iMusicFadingDirection == FADE_IN){
			if(TheCamera.m_fTimeToFadeMusic == 0.0f)
				TheCamera.m_fFLOATingFadeMusic = 0.0f;
			else
				TheCamera.m_fFLOATingFadeMusic -= 255.0f*Timer_GetTimeStepInSeconds()/TheCamera.m_fTimeToFadeMusic;
			if(TheCamera.m_fFLOATingFadeMusic <= 0.0f){
				TheCamera.m_bMusicFading = false;
				TheCamera.m_fFLOATingFadeMusic = 0.0f;
			}
		}else if(TheCamera.m_iMusicFadingDirection == FADE_OUT){
			if(TheCamera.m_fTimeToFadeMusic == 0.0f)
				TheCamera.m_fFLOATingFadeMusic = 255.0f;
			else
				TheCamera.m_fFLOATingFadeMusic += 255.0f*Timer_GetTimeStepInSeconds()/TheCamera.m_fTimeToFadeMusic;
			if(TheCamera.m_fFLOATingFadeMusic >= 255.0f){
				TheCamera.m_bMusicFading = false;
				TheCamera.m_fFLOATingFadeMusic = 255.0f;
			}
		}
		DMAudio_SetEffectsFadeVol(127 - TheCamera.m_fFLOATingFadeMusic/255.0f * 127);
		DMAudio_SetMusicFadeVol(127 - TheCamera.m_fFLOATingFadeMusic/255.0f * 127);
	}
}

void
Camera_Fade(float timeout, int16 direction)
{
	TheCamera.m_bFading = true;
	TheCamera.m_iFadingDirection = direction;
	TheCamera.m_fTimeToFadeOut = timeout;
	TheCamera.m_uiFadeTimeStarted = (*Timer_GetTimeInMilliseconds());
	if(!TheCamera.m_bIgnoreFadingStuffForMusic){
		TheCamera.m_bMusicFading = true;
		TheCamera.m_iMusicFadingDirection = direction;
		TheCamera.m_fTimeToFadeMusic = timeout;
		TheCamera.m_uiFadeTimeStartedMusic = (*Timer_GetTimeInMilliseconds());
	}
}

void
Camera_SetFadeColour(uint8 r, uint8 g, uint8 b)
{
	TheCamera.m_FadeTargetIsSplashScreen = r == 2 && g == 2 && b == 2;
	Draw_FadeRed = r;
	Draw_FadeGreen = g;
	Draw_FadeBlue = b;
}

bool
Camera_GetFading(void)
{
	return TheCamera.m_bFading;
}

int
Camera_GetFadingDirection(void)
{
	// Delegate to the C implementation
	return CameraMath_GetFadingDirection(TheCamera.m_bFading, TheCamera.m_iFadingDirection);
}

int
Camera_GetScreenFadeStatus(void)
{
	// Delegate to the C implementation
	return CameraMath_GetScreenFadeStatus(TheCamera.m_fFLOATingFade);
}



void
Camera_RenderMotionBlur(void)
{
	if(TheCamera.m_BlurType == 0)
		return;

	// Use the complete C motion-blur owner and its live shared state
	MBlur_MotionBlurRender(TheCamera.m_pRwCamera,
		TheCamera.m_BlurRed, TheCamera.m_BlurGreen, TheCamera.m_BlurBlue,
		TheCamera.m_motionBlur, TheCamera.m_BlurType, TheCamera.m_imotionBlurAddAlpha);
}

void
Camera_SetMotionBlur(int r, int g, int b, int a, int type)
{
	TheCamera.m_BlurRed = r;
	TheCamera.m_BlurGreen = g;
	TheCamera.m_BlurBlue = b;
	TheCamera.m_motionBlur = a;
	TheCamera.m_BlurType = type;
}

void
Camera_SetMotionBlurAlpha(int a)
{
	TheCamera.m_imotionBlurAddAlpha = a;
}



int
Camera_GetLookDirection(void)
{
	if(TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_CAM_ON_A_STRING ||
	   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_1STPERSON ||
	   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_BEHINDBOAT ||
	   TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_FOLLOWPED)
		return TheCamera.Cams[TheCamera.ActiveCam].DirectionWasLooking;
	return LOOKING_FORWARD;
}

bool
Camera_GetLookingForwardFirstPerson(void)
{
	return TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_1STPERSON &&
		TheCamera.Cams[TheCamera.ActiveCam].DirectionWasLooking == LOOKING_FORWARD;
}

bool
Camera_GetLookingLRBFirstPerson(void)
{
	return TheCamera.Cams[TheCamera.ActiveCam].Mode == CAMERA_MODE_1STPERSON && TheCamera.Cams[TheCamera.ActiveCam].DirectionWasLooking != LOOKING_FORWARD;
}

void
Camera_SetCameraDirectlyBehindForFollowPed_CamOnAString(void)
{
	TheCamera.m_bCamDirectlyBehind = true;
	CPlayerPed *player = FindPlayerPed();
	if (player)
		TheCamera.m_PedOrientForBehindOrInFront = General_GetATanOfXY(Forward(player).x, Forward(player).y);
}

void
Camera_SetCameraDirectlyInFrontForFollowPed_CamOnAString(void)
{
	TheCamera.m_bCamDirectlyInFront = true;
	CPlayerPed *player = FindPlayerPed();
	if (player)
		TheCamera.m_PedOrientForBehindOrInFront = General_GetATanOfXY(Forward(player).x, Forward(player).y);
}

void
Camera_SetNewPlayerWeaponMode(int16 mode, int16 minZoom, int16 maxZoom)
{
	Camera_SetMotionBlur(TimeCycle_GetBlurRed(), TimeCycle_GetBlurGreen(), TimeCycle_GetBlurBlue(), TheCamera.m_motionBlur, MOTION_BLUR_LIGHT_SCENE);
	TheCamera.PlayerWeaponMode.Mode = mode;
	TheCamera.PlayerWeaponMode.MaxZoom = maxZoom;
	TheCamera.PlayerWeaponMode.MinZoom = minZoom;
	TheCamera.PlayerWeaponMode.Duration = 0.0f;
}

void
Camera_ClearPlayerWeaponMode(void)
{
	Camera_SetMotionBlur(TimeCycle_GetBlurRed(), TimeCycle_GetBlurGreen(), TimeCycle_GetBlurBlue(), TheCamera.m_motionBlur, MOTION_BLUR_LIGHT_SCENE);
	TheCamera.PlayerWeaponMode.Mode = 0;
	TheCamera.PlayerWeaponMode.MaxZoom = 1;
	TheCamera.PlayerWeaponMode.MinZoom = -1;
	TheCamera.PlayerWeaponMode.Duration = 0.0f;
}

void
Camera_UpdateAimingCoors(CVector const *coors)
{
	TheCamera.m_cvecAimingTargetCoors = (*coors);
}

bool
Camera_Find3rdPersonCamTargetVector(float dist, CVector pos, CVector *source, CVector *target)
{
	if(Pad_GetLookBehindForPed(Pad_GetPad(0))){
		(*source) = pos;
		(*target) = VAdd(VScale(Forward(TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity), dist), (*source)); // rouz edit (Claude)
		return false;
	}else{
		float angleX = DEGTORAD((Camera_m_f3rdPersonCHairMultX-0.5f) * 1.8f * 0.5f * TheCamera.Cams[TheCamera.ActiveCam].FOV * Draw_GetAspectRatio());
		float angleY = DEGTORAD((0.5f-Camera_m_f3rdPersonCHairMultY) * 1.8f * 0.5f * TheCamera.Cams[TheCamera.ActiveCam].FOV);
		(*source) = TheCamera.Cams[TheCamera.ActiveCam].Source;
		(*target) = TheCamera.Cams[TheCamera.ActiveCam].Front;
		(*target) = VAdd((*target), VScale(TheCamera.Cams[TheCamera.ActiveCam].Up, Tan(angleY))); // rouz edit (Claude)
		(*target) = VAdd((*target), VScale(VCross(TheCamera.Cams[TheCamera.ActiveCam].Front, TheCamera.Cams[TheCamera.ActiveCam].Up), Tan(angleX))); // rouz edit (Claude)
		(*target) = VNormalise((*target));
		(*source) = VAdd((*source), VScale((*target), VDot(VSub(pos, (*source)), (*target)))); // rouz edit (Claude)
		(*target) = VAdd(VScale((*target), dist), (*source)); // rouz edit (Claude)
		return true;
	}
}

float
Camera_Find3rdPersonQuickAimPitch(void)
{
	// Delegate to the C implementation
	return CameraMath_Find3rdPersonQuickAimPitch(TheCamera.Cams[TheCamera.ActiveCam].Front.z, Camera_m_f3rdPersonCHairMultY, TheCamera.Cams[TheCamera.ActiveCam].FOV);
}

bool
Camera_Using1stPersonWeaponMode(void)
{
	// Delegate to the C implementation
	return CameraMath_Using1stPersonWeaponMode(TheCamera.PlayerWeaponMode.Mode);
}


void
Camera_SetRwCamera(RwCamera *cam)
{
	TheCamera.m_pRwCamera = cam;
	Matrix_Attach(&TheCamera.m_viewMatrix, RwCameraGetViewMatrix(TheCamera.m_pRwCamera), false);
	// Use the complete C motion-blur owner and its live shared state
	MBlur_MotionBlurOpen(TheCamera.m_pRwCamera);
}

void
Camera_CalculateDerivedValues(void)
{
	//+ rouz edit (Claude)
	// The inverse of the camera matrix, as Invert(GetMatrix())
	{
		CMatrix inv;
		inv.m_attachment = nil;
		inv.m_hasRwMatrix = false;
		MatrixMath_Invert(inv.f, CAMMAT->f);
		Matrix_Assign(&TheCamera.m_cameraMatrix, &inv);
	}
	//- rouz edit (Claude)

	float hfov = DEGTORAD(Draw_GetScaledFOV()/2.0f);
	Draw_CalculateAspectRatio();
	// Delegate the normals of the planes of the frustum to the C implementation
	float frustumNormals[4][3];
	Camera_FrustumNormals(hfov, SCREEN_ASPECT_RATIO, frustumNormals);
	for(int i = 0; i < 4; i++)
		TheCamera.m_vecFrustumNormals[i] = V3(frustumNormals[i][0], frustumNormals[i][1], frustumNormals[i][2]);

	if(CAMFWD.x == 0.0f && CAMFWD.y == 0.0f)
		CAMFWD.x = 0.0001f;
	else
		TheCamera.Orientation = Atan2(CAMFWD.x, CAMFWD.y);

	// Delegate the normalised direction on the ground to the C implementation
	Camera_FrontNormalised(CAMFWD.x, CAMFWD.y, &TheCamera.CamFrontXNorm, &TheCamera.CamFrontYNorm);
}

bool
Camera_IsPointVisible(const CVector *center, const CMatrix *mat)
{
	// Delegate to the C implementation
	VectorMath3 v = {(*center).x, (*center).y, (*center).z};
	return CameraMath_IsPointVisible((const VectorMath3*)TheCamera.m_vecFrustumNormals, v, mat->f);
}

bool
Camera_IsSphereVisibleMat(const CVector *center, float radius, const CMatrix *mat)
{
	// Delegate to the C implementation
	VectorMath3 v = {(*center).x, (*center).y, (*center).z};
	return CameraMath_IsSphereVisible((const VectorMath3*)TheCamera.m_vecFrustumNormals, v, radius, mat->f);
}

bool
Camera_IsSphereVisible(const CVector *center, float radius)
{
	return Camera_IsSphereVisibleMat(center, radius, &TheCamera.m_cameraMatrix);
}

bool
Camera_IsBoxVisible(CVUVECTOR *box, const CMatrix *mat)
{
	// Delegate to the C implementation, the corners are plain xyz triples in the non PS2 vector
	VectorMath3 corners[8];
	for(int i = 0; i < 8; i++){
		corners[i].x = box[i].x;
		corners[i].y = box[i].y;
		corners[i].z = box[i].z;
	}
	bool visible = CameraMath_IsBoxVisible((const VectorMath3*)TheCamera.m_vecFrustumNormals, corners, mat->f);
	// The caller sees the corners transformed in place like before
	for(int i = 0; i < 8; i++){
		box[i].x = corners[i].x;
		box[i].y = corners[i].y;
		box[i].z = corners[i].z;
	}
	return visible;
}





//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)

//+ rouz edit (Claude)
bool
Camera_GetWideScreenOn(void)
{
	return TheCamera.m_WideScreenOn;
}

CVector *Camera_GetActiveCamFrontPtr(void) { return &TheCamera.Cams[TheCamera.ActiveCam].Front; }
CVector *Camera_GetActiveCamSourcePtr(void) { return &TheCamera.Cams[TheCamera.ActiveCam].Source; }
//+ rouz edit (Claude)
float Camera_GetPlayerExhaustion(void) { return TheCamera.PlayerExhaustion; }
void Camera_SetPlayerExhaustion(float f) { TheCamera.PlayerExhaustion = f; }
int16 Camera_GetPlayerWeaponModeMode(void) { return TheCamera.PlayerWeaponMode.Mode; }
bool Camera_GetJustJumpedOutOf1stPersonBecauseOfTarget(void) { return TheCamera.m_bJustJumpedOutOf1stPersonBecauseOfTarget; }
bool Camera_Cam0Using3rdPersonMouseCam(void) { return Cam_Using3rdPersonMouseCam(&TheCamera.Cams[0]); }
CVector *Camera_GetActiveCamUpPtr(void) { return &TheCamera.Cams[TheCamera.ActiveCam].Up; }
float Camera_GetActiveCamFOV(void) { return TheCamera.Cams[TheCamera.ActiveCam].FOV; }
void Camera_AddActiveCamBetaAlpha(float beta, float alpha) { TheCamera.Cams[TheCamera.ActiveCam].Beta += beta; TheCamera.Cams[TheCamera.ActiveCam].Alpha += alpha; }
//- rouz edit (Claude)
void Camera_SetActiveCamResetStatics(bool reset) { TheCamera.Cams[TheCamera.ActiveCam].ResetStatics = reset; }
void Camera_SetActiveCamMode(int16 mode) { TheCamera.Cams[TheCamera.ActiveCam].Mode = mode; }
CEntity *Camera_GetActiveCamTargetEntity(void) { return TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity; }
const CVector *Camera_GetActiveCamSourceBeforeLookBehindPtr(void) { return &TheCamera.Cams[TheCamera.ActiveCam].SourceBeforeLookBehind; } // rouz edit (Claude)
void Camera_SetActiveCamTargetEntity(CEntity *entity) { TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity = entity; }

float Camera_GetCarZoomIndicator(void) { return TheCamera.CarZoomIndicator; }
bool Camera_GetActiveCamLookingLRB(void) { CCam *pcam = &TheCamera.Cams[TheCamera.ActiveCam]; return pcam->LookingLeft || pcam->LookingRight || pcam->LookingBehind; }
int Camera_GetActiveCamLookBits(void) { CCam *pcam = &TheCamera.Cams[TheCamera.ActiveCam]; return (pcam->LookingLeft ? 1 : 0) | (pcam->LookingRight ? 2 : 0) | (pcam->LookingBehind ? 4 : 0); } // rouz edit (Claude)
bool Camera_GetObbeCinematicCarCamOn(void) { return TheCamera.m_bObbeCinematicCarCamOn; } // rouz edit (Claude)
#ifdef FREE_CAM
bool Camera_GetFreeCam(void) { return Camera_bFreeCam; } // rouz edit (Claude)
#endif
void Camera_SetVehicleSuspenHigh(bool high) { TheCamera.m_bVehicleSuspenHigh = high; } // rouz edit (Claude)
//+ rouz edit (Claude): the garage the camera is in, for the C garage code
void Camera_SetGarageWeAreIn(CGarageData *garage) { TheCamera.pToGarageWeAreIn = garage; }
void Camera_SetGarageWeAreInForHackAvoidFirstPerson(CGarageData *garage) { TheCamera.pToGarageWeAreInForHackAvoidFirstPerson = garage; }
RwCamera *Camera_GetRwCamera(void) { return TheCamera.m_pRwCamera; } // rouz edit (Claude)
bool Camera_GetInATunnelAndABigVehicle(void) { return TheCamera.m_bInATunnelAndABigVehicle; } // rouz edit (Claude)
//- rouz edit (Claude)
bool Camera_ActiveCamUsing3rdPersonMouseCam(void) { return Cam_Using3rdPersonMouseCam(&TheCamera.Cams[TheCamera.ActiveCam]); }
bool Camera_GetPlayerIsInGarage(void) { return TheCamera.m_bPlayerIsInGarage; }
float Camera_Get3rdPersonCHairMultX(void) { return Camera_m_f3rdPersonCHairMultX; }
float Camera_Get3rdPersonCHairMultY(void) { return Camera_m_f3rdPersonCHairMultY; }
float Camera_GetScreenReductionPercentage(void) { return TheCamera.m_ScreenReductionPercentage; }
//+ rouz edit (Claude)
void Camera_UpdateViewMatrix(void) { Matrix_Update(&TheCamera.m_viewMatrix); }
bool Camera_GetFadeTargetIsSplashScreen(void) { return TheCamera.m_FadeTargetIsSplashScreen; }
void Camera_GetBlurColour(int *r, int *g, int *b) { *r = TheCamera.m_BlurRed; *g = TheCamera.m_BlurGreen; *b = TheCamera.m_BlurBlue; }
int Camera_GetMotionBlur(void) { return TheCamera.m_motionBlur; }
//- rouz edit (Claude)
float Camera_GetPedZoomIndicator(void) { return TheCamera.PedZoomIndicator; }
void Camera_SetCarZoomIndicator(float f) { TheCamera.CarZoomIndicator = f; }
void Camera_SetPedZoomIndicator(float f) { TheCamera.PedZoomIndicator = f; }

void
Camera_SetTargetEntityNotPlayer(CEntity *entity)
{
	TheCamera.pTargetEntity = (CEntity*)entity;
	TheCamera.m_bLookingAtPlayer = false;
}

void
Camera_GetPosition(CVector *out)
{
	*out = CAMPOS;
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
int32
Camera_GetBlurType(void)
{
	return TheCamera.m_BlurType;
}


float
Camera_GetForwardZ(void)
{
	return CAMFWD.z;
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
void
Camera_GetForward(CVector *out)
{
	*out = CAMFWD;
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
void
Camera_GetGameCamPosition(CVector *out)
{
	*out = TheCamera.m_vecGameCamPos;
}
//- rouz edit (Claude)

//+ rouz edit (Claude)

//- rouz edit (Claude)

//+ rouz edit (Claude)



float Camera_GetPositionAlongSpline(void) { return TheCamera.m_fPositionAlongSpline; }
const CVector *Camera_GetPositionPtr(void) { return &CAMPOS; }
bool Camera_IsWorldViewerBeingUsed(void) { return TheCamera.WorldViewerBeingUsed; } // rouz edit (Claude)
//- rouz edit (Claude)

//+ rouz edit (Claude)

// Whether a sphere is visible from the given camera matrix, for the C files

// Whether the camera is in a first person weapon mode, for the C files
//- rouz edit (Claude)

//+ rouz edit (Claude)
//- rouz edit (Claude)

//+ rouz edit (Claude)
void
Camera_CamShakeNoPos(float strength)
{
	CamShakeNoPos(&TheCamera, strength);
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
void
Camera_GetActiveCamFrontUp(CVector *front, CVector *up)
{
	*front = TheCamera.Cams[TheCamera.ActiveCam].Front;
	*up = TheCamera.Cams[TheCamera.ActiveCam].Up;
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
float
Camera_GetLODDistMultiplier(void)
{
	return TheCamera.LODDistMultiplier;
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
const CMatrix *
Camera_GetMatrixPtr(void)
{
	return CAMMAT;
}

float
Camera_GetSoundDistUp(void)
{
	return TheCamera.SoundDistUp;
}

float
Camera_GetOrientation(void)
{
	return TheCamera.Orientation;
}

int16
Camera_GetActiveCamMode(void)
{
	return TheCamera.Cams[TheCamera.ActiveCam].Mode;
}

// The direction the active cam was looking in (LOOKING_*)
int
Camera_GetActiveCamDirectionWasLooking(void)
{
	return TheCamera.Cams[TheCamera.ActiveCam].DirectionWasLooking;
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
void
Camera_GetCamFrontNorm(float *x, float *y)
{
	*x = TheCamera.CamFrontXNorm;
	*y = TheCamera.CamFrontYNorm;
}

const CMatrix *
Camera_GetViewMatrixPtr(void)
{
	return &TheCamera.m_viewMatrix;
}
//- rouz edit (Claude)

//+ rouz edit (Claude)


float
Camera_GetCameraAverageSpeed(void)
{
	return TheCamera.m_CameraAverageSpeed;
}

//+ rouz edit (Claude)
bool
Camera_GetJustSwitchedStatus(void)
{
	return TheCamera.m_bJust_Switched;
}

float
Camera_GetGenerationDistMultiplier(void)
{
	return TheCamera.GenerationDistMultiplier;
}
//- rouz edit (Claude)

CEntity *
Camera_GetTargetEntity(void)
{
	return TheCamera.pTargetEntity;
}

//+ rouz edit (Claude)
float
Camera_GetDistanceToWater(void)
{
	return TheCamera.DistanceToWater;
}

//+ rouz edit (Claude)


//+ rouz edit (Claude)

void Camera_SetActiveCamDistance(float distance) { TheCamera.Cams[TheCamera.ActiveCam].Distance = distance; }
//- rouz edit (Claude)

void
Camera_SetCamShakeForce(float force)
{
	TheCamera.m_fCamShakeForce = force;
}


//+ rouz edit (Claude)


bool
Camera_GetUseMouse3rdPerson(void)
{
	return Camera_m_bUseMouse3rdPerson;
}
//- rouz edit (Claude)


//+ rouz edit (Claude)




void
Camera_SetIgnoreFadingStuffForMusic(bool ignore)
{
	TheCamera.m_bIgnoreFadingStuffForMusic = ignore;
}


void
Camera_GetDebugCamSourceFront(CVector *source, CVector *front)
{
	*source = TheCamera.Cams[2].Source;
	*front = TheCamera.Cams[2].Front;
}
//- rouz edit (Claude)
//- rouz edit (Claude)
//- rouz edit (Claude)

void
Camera_GetRealPreviousCameraPosition(CVector *out)
{
	*out = TheCamera.m_RealPreviousCameraPosition;
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
//- rouz edit (Claude)

//+ rouz edit (Claude)
const void *
Camera_GetFrustumNormals(void)
{
	return TheCamera.m_vecFrustumNormals;
}

const void *
Camera_GetCameraMatrixF(void)
{
	return TheCamera.m_cameraMatrix.f;
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
// The camera state that the replay records, restores and drives, for Replay.c
CMatrix *
Camera_GetMatrixMutable(void)
{
	return CAMMAT;
}

void
Camera_CopyMatrixToRwFrame(void)
{
	RwMatrix *pm = RwFrameGetMatrix(RwCameraGetFrame(TheCamera.m_pRwCamera));
	pm->pos = *(RwV3d*)&CAMPOS;
	pm->at = *(RwV3d*)&CAMFWD;
	pm->up = *(RwV3d*)&CAMUP;
	pm->right = *(RwV3d*)&CAMRIGHT;
}

void
Camera_CalculateDerivedValuesAndUpdateRwFrame(void)
{
	Camera_CalculateDerivedValues();
	RwMatrixUpdate(RwFrameGetMatrix(RwCameraGetFrame(TheCamera.m_pRwCamera)));
	RwFrameUpdateObjects(RwCameraGetFrame(TheCamera.m_pRwCamera));
}

void
Camera_SetGameCamPos(const CVector *pos)
{
	TheCamera.m_vecGameCamPos = *pos;
}

uint32
Camera_GetCamShakeStart(void)
{
	return TheCamera.m_uiCamShakeStart;
}

void
Camera_SetCamShakeStart(uint32 start)
{
	TheCamera.m_uiCamShakeStart = start;
}

float
Camera_GetCamShakeForce(void)
{
	return TheCamera.m_fCamShakeForce;
}

void
Camera_SetCarZoomIndicatorCinematic(void)
{
	TheCamera.CarZoomIndicator = CAM_ZOOM_CINEMATIC;
}

void *
Camera_GetInstance(void)
{
	return &TheCamera;
}

size_t
Camera_GetInstanceSize(void)
{
	return sizeof(CCamera);
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
static void
ShiftCamVector(CVector *v, float dx, float dy)
{
	v->x += dx;
	v->y += dy;
}

// When the entity the camera follows wraps around the edges of the world, the positions the camera remembers move with it,
// the fixed camera spots and the cutscene offset stay where they are in the world
void
Camera_WrapWithEntity(CEntity *entity, float dx, float dy)
{
	int i, j;
	if (entity != TheCamera.pTargetEntity && entity != TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity)
		return;

	for (i = 0; i < 3; i++) {
		CCam *cam = &TheCamera.Cams[i];
		ShiftCamVector(&cam->m_cvecTargetCoorsForFudgeInter, dx, dy);
		ShiftCamVector(&cam->m_vecLastAboveWaterCamPosition, dx, dy);
		ShiftCamVector(&cam->Source, dx, dy);
		ShiftCamVector(&cam->SourceBeforeLookBehind, dx, dy);
		for (j = 0; j < NUMBER_OF_VECTORS_FOR_AVERAGE; j++)
			ShiftCamVector(&cam->m_arrPreviousVectors[j], dx, dy);
	}

	// The camera's own position, its history and the ends of the switches between camera modes
	ShiftCamVector(&TheCamera.m_PreviousCameraPosition, dx, dy);
	ShiftCamVector(&TheCamera.m_RealPreviousCameraPosition, dx, dy);
	ShiftCamVector(&TheCamera.m_cvecAimingTargetCoors, dx, dy);
	ShiftCamVector(&TheCamera.m_cvecStartingSourceForInterPol, dx, dy);
	ShiftCamVector(&TheCamera.m_cvecStartingTargetForInterPol, dx, dy);
	ShiftCamVector(&TheCamera.m_vecSourceWhenInterPol, dx, dy);
	ShiftCamVector(&TheCamera.m_vecTargetWhenInterPol, dx, dy);
	ShiftCamVector(&TheCamera.m_vecGameCamPos, dx, dy);
	ShiftCamVector(&TheCamera.SourceDuringInter, dx, dy);
	ShiftCamVector(&TheCamera.TargetDuringInter, dx, dy);
	ShiftCamVector(&TheCamera.m_vecOldSourceForInter, dx, dy);
	TheCamera.m_cameraMatrix.px += dx;
	TheCamera.m_cameraMatrix.py += dy;

	// The spot the followed entity was at last frame, or the switch between camera modes would move by the whole wrap again
	if (entity == gTransitionTarget)
		ShiftCamVector(&gTransitionTargetPos, dx, dy);
}
//- rouz edit (Claude)
