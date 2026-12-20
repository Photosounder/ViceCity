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
bool CCamera::m_bUseMouse3rdPerson = true;
#else
bool CCamera::m_bUseMouse3rdPerson = false;
#endif
bool bDidWeProcessAnyCinemaCam;
static bool bSwitchedToObbeCam;
float CCamera::m_fMouseAccelHorzntl;
float CCamera::m_fMouseAccelVertical;
float CCamera::m_f3rdPersonCHairMultX;
float CCamera::m_f3rdPersonCHairMultY;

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

CCamera::CCamera(void)
{
	Init();
}

static CVector
NormalisedHorizontal(const CVector &v)
{
	CVector out;

	General_NormalisedHorizontal(&v, &out);
	return CVector(out.x, out.y, out.z);
}

void
CCamera::Init(void)
{
	memset(this, 0, sizeof(CCamera));	// this is fine, no vtable
	m_pRwCamera = nil;
	m_bPlayerWasOnBike = false;
	m_1rstPersonRunCloseToAWall = false;
	m_fPositionAlongSpline = 0.0f;
	m_bCameraJustRestored = false;
	Cams[0].Init();
	Cams[1].Init();
	Cams[2].Init();
	Cams[0].Mode = CCam::MODE_FOLLOWPED;
	Cams[1].Mode = CCam::MODE_FOLLOWPED;
	m_bEnable1rstPersonCamCntrlsScript = false;
	m_bAllow1rstPersonWeaponsCamera = false;
	m_bVehicleSuspenHigh = false;
	Cams[0].m_fMinRealGroundDist = 1.85f;
	// TODO: what weird value is this?
	Cams[0].m_fTargetCloseInDist = 2.0837801f - Cams[0].m_fMinRealGroundDist;
	Cams[0].m_fTargetZoomGroundOne = 0.25f;
	Cams[0].m_fTargetZoomGroundTwo = 1.5f;
	Cams[0].m_fTargetZoomGroundThree = 4.0f;
	Cams[0].m_fTargetZoomOneZExtra = -0.14f;
	Cams[0].m_fTargetZoomTwoZExtra = 0.16f;
	Cams[0].m_fTargetZoomThreeZExtra = 0.25f;
	// TODO: another weird value
	Cams[0].m_fTargetZoomZCloseIn = 0.90040702f;
	m_bMoveCamToAvoidGeom = false;
	ClearPlayerWeaponMode();
	m_bInATunnelAndABigVehicle = false;
	m_iModeObbeCamIsInForCar = OBBE_INVALID;
	Cams[0].CamTargetEntity = nil;
	Cams[1].CamTargetEntity = nil;
	Cams[2].CamTargetEntity = nil;
	Cams[0].m_fCamBufferedHeight = 0.0f;
	Cams[0].m_fCamBufferedHeightSpeed = 0.0f;
	Cams[1].m_fCamBufferedHeight = 0.0f;
	Cams[1].m_fCamBufferedHeightSpeed = 0.0f;
	Cams[0].m_bCamLookingAtVector = false;
	Cams[1].m_bCamLookingAtVector = false;
	Cams[2].m_bCamLookingAtVector = false;
	Cams[0].m_fPlayerVelocity = 0.0f;
	Cams[1].m_fPlayerVelocity = 0.0f;
	Cams[2].m_fPlayerVelocity = 0.0f;
	m_bHeadBob = false;
	m_fFractionInterToStopMoving = 0.25f;
	m_fFractionInterToStopCatchUp = 0.75f;
	m_fGaitSwayBuffer = 0.85f;
	m_bScriptParametersSetForInterPol = false;
	m_uiCamShakeStart = 0;
	m_fCamShakeForce = 0.0f;
	m_iModeObbeCamIsInForCar = OBBE_INVALID;
	m_bIgnoreFadingStuffForMusic = false;
	m_bWaitForInterpolToFinish = false;
	pToGarageWeAreIn = nil;
	pToGarageWeAreInForHackAvoidFirstPerson = nil;
	m_bPlayerIsInGarage = false;
	m_bJustCameOutOfGarage = false;
	m_fNearClipScript = DEFAULT_NEAR;
	m_bUseNearClipScript = false;
	m_vecDoingSpecialInterPolation = false;
	m_bAboveGroundTrainNodesLoaded = false;
	m_bBelowGroundTrainNodesLoaded = false;
	m_WideScreenOn = false;
	m_fFOV_Wide_Screen = 0.0f;
	m_bRestoreByJumpCut = false;
	CarZoomIndicator = CAM_ZOOM_2;
	PedZoomIndicator = CAM_ZOOM_2;
	CarZoomValueSmooth = 0.0f;
	m_fPedZoomValueSmooth = 0.0f;
	pTargetEntity = nil;
	if(FindPlayerVehicle())
		pTargetEntity = FindPlayerVehicle();
	else
		pTargetEntity = World_Players[World_PlayerInFocus].m_pPed;
	m_bInitialNodeFound = false;
	m_ScreenReductionPercentage = 0.0f;
	m_ScreenReductionSpeed = 0.0f;
	m_WideScreenOn = false;
	m_bWantsToSwitchWidescreenOff = false;
	WorldViewerBeingUsed = false;
	PlayerExhaustion = 1.0f;
	DebugCamMode = CCam::MODE_NONE;
	m_PedOrientForBehindOrInFront = 0.0f;
	if(!FrontEndMenuManager.m_bWantToRestart){
		m_bFading = false;
		Draw_FadeValue = 0;
		m_fFLOATingFade = 0.0f;
		m_bMusicFading = false;
		m_fTimeToFadeMusic = 0.0f;
		m_fFLOATingFadeMusic = 0.0f;
		m_fMouseAccelVertical = 0.003f;
		m_fMouseAccelHorzntl = 0.0025f;
	}
	if(FrontEndMenuManager.m_bWantToRestart)
		m_fTimeToFadeMusic = 0.0f;
	m_bStartingSpline = false;
	m_iTypeOfSwitch = INTERPOLATION;
	m_bUseScriptZoomValuePed = false;
	m_bUseScriptZoomValueCar = false;
	m_fPedZoomValueScript = 0.0f;
	m_fCarZoomValueScript = 0.0f;
	m_bUseSpecialFovTrain = false;
	m_fFovForTrain = 70.0f;	// or DefaultFOV from Cam.cpp
	m_iModeToGoTo = CCam::MODE_FOLLOWPED;
	m_bJust_Switched = false;
	m_bUseTransitionBeta = false;
	GetMatrix().SetScale(1.0f);
	m_bTargetJustBeenOnTrain = false;
	m_bInitialNoNodeStaticsSet = false;
	m_uiLongestTimeInMill = 5000;
	m_uiTimeLastChange = 0;
	m_uiTimeWeEnteredIdle = 0;
	m_bIdleOn = false;
	m_uiTimeWeLeftIdle_StillNoInput = 0;
	m_uiTimeWeEnteredIdle = 0;
	LODDistMultiplier = 1.0f;
	m_bCamDirectlyBehind = false;
	m_bCamDirectlyInFront = false;
	m_motionBlur = 0;
	m_bGarageFixedCamPositionSet = false;
	SetMotionBlur(255, 255, 255, 0, 0);
	m_bCullZoneChecksOn = false;
	m_bFailedCullZoneTestPreviously = false;
	m_iCheckCullZoneThisNumFrames = 6;
	m_iZoneCullFrameNumWereAt = 0;
	m_CameraAverageSpeed = 0.0f;
	m_CameraSpeedSoFar = 0.0f;
	m_PreviousCameraPosition = CVector(0.0f, 0.0f, 0.0f);
	m_iWorkOutSpeedThisNumFrames = 4;
	m_iNumFramesSoFar = 0;
	m_bJustInitalised = true;
	m_uiTransitionState = 0;
	m_uiTimeTransitionStart = 0;
	m_bLookingAtPlayer = true;
	m_f3rdPersonCHairMultX = 0.53f;
	m_f3rdPersonCHairMultY = 0.4f;
	m_fAvoidTheGeometryProbsTimer = 0.0f;
	m_nAvoidTheGeometryProbsDirn = 0;
}

void
CCamera::Process(void)
{
	// static bool InterpolatorNotInitialised = true;	// unused
	static float PlayerMinDist = 1.3f;
	static bool WasPreviouslyInterSyhonFollowPed = false;	// only written
	float FOV = 0.0f;
	float oldBeta, newBeta;
	float deltaBeta = 0.0f;
	bool lookLRBVehicle = false;
	CVector CamFront, CamUp, CamRight, CamSource, Target;

	m_bJust_Switched = false;
	m_RealPreviousCameraPosition = GetPosition();

	// Update target entity
	if(m_bLookingAtPlayer || m_bTargetJustBeenOnTrain || WhoIsInControlOfTheCamera == CAMCONTROL_OBBE)
		UpdateTargetEntity();
	if(pTargetEntity == nil)
		pTargetEntity = FindPlayerPed();
	if(Cams[ActiveCam].CamTargetEntity == nil)
		Cams[ActiveCam].CamTargetEntity = pTargetEntity;
	if(Cams[(ActiveCam+1)%2].CamTargetEntity == nil)
		Cams[(ActiveCam+1)%2].CamTargetEntity = pTargetEntity;

	CamControl();
	if(m_bFading)
		ProcessFade();
	if(m_bMusicFading)
		ProcessMusicFade();
	if(m_WideScreenOn)
		ProcessWideScreenOn();

#ifndef MASTER
#ifdef IMPROVED_CAMERA
	if(CPad::GetPad(1)->GetCircleJustDown() || CTRLJUSTDOWN('B')){
#else
	if(CPad::GetPad(1)->GetCircleJustDown()){
#endif
		WorldViewerBeingUsed = !WorldViewerBeingUsed;
		if(WorldViewerBeingUsed)
			InitialiseCameraForDebugMode();
		else
			Input_mapPadOneToPadTwo = false; // rouz edit (ChatGPT)
	}
#endif

	RwCameraSetNearClipPlane(Scene.camera, DEFAULT_NEAR);

	// Delegate the angle of the vector to the C implementation
	oldBeta = Camera_BetaOfVector(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y);

	Cams[ActiveCam].Process();
	Cams[ActiveCam].ProcessSpecialHeightRoutines();

	// Delegate the angle of the vector to the C implementation
	newBeta = Camera_BetaOfVector(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y);


	// Stop transition when it's done
	if(m_uiTransitionState != 0){
		if((*Timer_GetTimeInMilliseconds()) > m_uiTransitionDuration + m_uiTimeTransitionStart || 0 /*rouz edit*/) {
			m_uiTransitionState = 0;
			m_vecDoingSpecialInterPolation = false;
			m_bWaitForInterpolToFinish = false;
		}
	}

	if(m_bUseNearClipScript)
		RwCameraSetNearClipPlane(Scene.camera, m_fNearClipScript);

	deltaBeta = newBeta - oldBeta;
	// Delegate the wrap of the angle to the C implementation
	CameraMath_MakeAngleLessThan180(&deltaBeta);
	if(General_AbsAbove(deltaBeta, 0.3f))
		m_bJust_Switched = true;

#ifndef MASTER
	// Debug stuff
	if(!gbModelViewer)
		Cams[ActiveCam].PrintMode();	// actually missing in VC
	if(WorldViewerBeingUsed)
		Cams[2].Process();
#endif

	if(Cams[ActiveCam].DirectionWasLooking != LOOKING_FORWARD && pTargetEntity->IsVehicle())
		lookLRBVehicle = true;

	if(m_uiTransitionState != 0 && !lookLRBVehicle){
		// Process transition

		uint32 currentTime = (*Timer_GetTimeInMilliseconds()) - m_uiTimeTransitionStart;
		if(currentTime >= m_uiTransitionDuration)
			currentTime = m_uiTransitionDuration;
		float fractionInter = (float) currentTime / m_uiTransitionDuration;
		float fractionInterTarget = (float) currentTime / m_uiTransitionDurationTargetCoors;
		// Delegate the limit to the C implementation
		fractionInterTarget = General_ClampFloat(fractionInterTarget, 0.0f, 1.0f);

		// Interpolate target separately
		if(fractionInterTarget <= m_fFractionInterToStopMovingTarget){
			// Delegate the smoothed fraction of the transition to the C implementation
			float inter = Camera_SmoothInterpolation(m_fFractionInterToStopMovingTarget - fractionInterTarget, m_fFractionInterToStopMovingTarget);

			m_vecTargetWhenInterPol = m_cvecStartingTargetForInterPol + inter*m_cvecTargetSpeedAtStartInter;
			Target = m_vecTargetWhenInterPol;
		}else if(fractionInterTarget > m_fFractionInterToStopMovingTarget){
			// Delegate the smoothed fraction of the transition to the C implementation
			float inter = Camera_SmoothInterpolation(fractionInterTarget - m_fFractionInterToStopMovingTarget, m_fFractionInterToStopCatchUpTarget);

			if(m_fFractionInterToStopMovingTarget == 0.0f)
				m_vecTargetWhenInterPol = m_cvecStartingTargetForInterPol;
			Target = m_vecTargetWhenInterPol + inter*(Cams[ActiveCam].m_cvecTargetCoorsForFudgeInter - m_vecTargetWhenInterPol);
		}

		if(fractionInter <= m_fFractionInterToStopMoving){
			// Delegate the smoothed fraction of the transition to the C implementation
			float inter = Camera_SmoothInterpolation(m_fFractionInterToStopMoving - fractionInter, m_fFractionInterToStopMoving);

			m_vecSourceWhenInterPol = m_cvecStartingSourceForInterPol + inter*m_cvecSourceSpeedAtStartInter;

			if(m_bLookingAtPlayer){
				CVector ToCam = m_vecSourceWhenInterPol - Target;
				if(ToCam.Magnitude2D() < PlayerMinDist){
					float beta = General_GetATanOfXY(ToCam.x, ToCam.y);
					// Delegate the offset of the camera to the C implementation
					float orbitX, orbitY;
					Camera_OrbitOffset(PlayerMinDist, beta, &orbitX, &orbitY);
					CamSource.x = Target.x + orbitX;
					CamSource.y = Target.y + orbitY;
				}
			}

			m_vecUpWhenInterPol = m_cvecStartingUpForInterPol + inter*m_cvecUpSpeedAtStartInter;
			m_fFOVWhenInterPol = m_fStartingFOVForInterPol + inter*m_fFOVSpeedAtStartInter;

			CamSource = m_vecSourceWhenInterPol;
			CamFront = Target - CamSource;
			StoreValuesDuringInterPol(CamSource, m_vecTargetWhenInterPol, m_vecUpWhenInterPol, m_fFOVWhenInterPol);
			CamFront.Normalise();
			if(m_bLookingAtPlayer)
				CamUp = CVector(0.0f, 0.0f, 1.0f);
			else
				CamUp = m_vecUpWhenInterPol;
			CamUp.Normalise();

			if(Cams[ActiveCam].Mode == CCam::MODE_TOPDOWN || Cams[ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED){
				// Delegate the top-down camera basis to the C implementation
				{
					CVector fOut;

					Camera_TopDownBasis(&CamFront, &fOut, &CamRight, &CamUp);
					CamFront = CVector(fOut.x, fOut.y, fOut.z);
				}
			}else{
				// Delegate the camera basis to the C implementation
				{
					CVector fOut;
					CVector uOut;

					Camera_OrthonormalBasis(&CamFront, &CamUp, &fOut, &CamRight, &uOut);
					CamFront = CVector(fOut.x, fOut.y, fOut.z);
					CamUp = CVector(uOut.x, uOut.y, uOut.z);
				}
			}
			FOV = m_fFOVWhenInterPol;
		}else if(fractionInter > m_fFractionInterToStopMoving && fractionInter <= 1.0f){
			// Delegate the smoothed fraction of the transition to the C implementation
			float inter = Camera_SmoothInterpolation(fractionInter - m_fFractionInterToStopMoving, m_fFractionInterToStopCatchUp);

			CamSource = m_vecSourceWhenInterPol + inter*(Cams[ActiveCam].Source - m_vecSourceWhenInterPol);

			if(m_bLookingAtPlayer){
				CVector ToCam = m_vecSourceWhenInterPol - Target;
				if(ToCam.Magnitude2D() < PlayerMinDist){
					float beta = General_GetATanOfXY(ToCam.x, ToCam.y);
					// Delegate the offset of the camera to the C implementation
					float orbitX, orbitY;
					Camera_OrbitOffset(PlayerMinDist, beta, &orbitX, &orbitY);
					CamSource.x = Target.x + orbitX;
					CamSource.y = Target.y + orbitY;
				}
			}

			FOV = m_fFOVWhenInterPol + inter*(Cams[ActiveCam].FOV - m_fFOVWhenInterPol);
			CamUp = m_vecUpWhenInterPol + inter*(Cams[ActiveCam].Up - m_vecUpWhenInterPol);
			deltaBeta = Cams[ActiveCam].m_fTrueBeta - m_fBetaWhenInterPol;
			MakeAngleLessThan180(deltaBeta);

			CamFront = Target - CamSource;
			StoreValuesDuringInterPol(CamSource, Target, CamUp, FOV);
			CamFront.Normalise();
			if(m_bLookingAtPlayer)
				CamUp = CVector(0.0f, 0.0f, 1.0f);

			if(Cams[ActiveCam].Mode == CCam::MODE_TOPDOWN || Cams[ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED){
				// Delegate the top-down camera basis to the C implementation
				{
					CVector fOut;

					Camera_TopDownBasis(&CamFront, &fOut, &CamRight, &CamUp);
					CamFront = CVector(fOut.x, fOut.y, fOut.z);
				}
			}else{
				// Delegate the camera basis to the C implementation
				{
					CVector fOut;
					CVector uOut;

					Camera_OrthonormalBasis(&CamFront, &CamUp, &fOut, &CamRight, &uOut);
					CamFront = CVector(fOut.x, fOut.y, fOut.z);
					CamUp = CVector(uOut.x, uOut.y, uOut.z);
				}
			}
#ifndef FIX_BUGS
			// BUG: FOV was already interpolated but m_fFOVWhenInterPol was not
			FOV = m_fFOVWhenInterPol;
#endif
		}

		CVector Dist = CamSource - Target;
		float DistOnGround = Dist.Magnitude2D();
		float Alpha = General_GetATanOfXY(DistOnGround, Dist.z);
		float Beta = General_GetATanOfXY(Dist.x, Dist.y);
		Cams[ActiveCam].KeepTrackOfTheSpeed(CamSource, Target, CamUp, Alpha, Beta, FOV);
	}else{
		// No transition, take Cam values directly
#ifndef MASTER
		if(WorldViewerBeingUsed){
			CamSource = Cams[2].Source;
			CamFront = Cams[2].Front;
			CamUp = Cams[2].Up;
			FOV = Cams[2].FOV;
		}else
#endif
		{
			CamSource = Cams[ActiveCam].Source;
			CamUp = Cams[ActiveCam].Up;
			if(m_bMoveCamToAvoidGeom){
				CamSource += m_vecClearGeometryVec;
				CamFront = Cams[ActiveCam].m_cvecTargetCoorsForFudgeInter - CamSource;
				CamFront.Normalise();
				CVector Right = CrossProduct(CamFront, CamUp);
				Right.Normalise();
				CamUp = CrossProduct(Right, CamFront);
				CamUp.Normalise();
			}else{
				CamFront = Cams[ActiveCam].Front;
				CamUp = Cams[ActiveCam].Up;
			}
			FOV = Cams[ActiveCam].FOV;
		}
		WasPreviouslyInterSyhonFollowPed = false;	// unused
	}

	if(m_uiTransitionState != 0)
		if(!m_bLookingAtVector && m_bLookingAtPlayer && !CullZones_CamStairsForPlayer() && !m_bPlayerIsInGarage){
			CEntity *entity = nil;
			CColPoint colPoint;
			if(World_ProcessLineOfSight(pTargetEntity->GetPosition(), CamSource, colPoint, entity, true, false, false, true, false, true, true)){
				CamSource = CollisionVector_ToNative(colPoint.point);
				RwCameraSetNearClipPlane(Scene.camera, 0.05f);
			}
		}

	// Use the complete C motion-blur owner and its live shared state
	if(MBlur_Drunkness > 0.0f){
		static float DrunkAngle;

		int tableIndex = (int)(DEGTORAD(DrunkAngle)/TWOPI * CParticle::SIN_COS_TABLE_SIZE) & CParticle::SIN_COS_TABLE_SIZE-1;
		DrunkAngle += 5.0f;
#ifndef FIX_BUGS
		// This just messes up interpolation, probably not what they intended
		// and multiplying the interpolated FOV is also a bit extreme
		// so let's not do any of this nonsense
		// Use the complete C motion-blur owner and its live shared state
		Cams[ActiveCam].FOV *= (1.0f + MBlur_Drunkness);
#endif

		// Use the complete C motion-blur owner and its live shared state
		CamSource.x += -0.02f*MBlur_Drunkness * Particle_m_CosTable[tableIndex];
		// Use the complete C motion-blur owner and its live shared state
		CamSource.y += -0.02f*MBlur_Drunkness * Particle_m_SinTable[tableIndex];

		CamUp.Normalise();
		// Use the complete C motion-blur owner and its live shared state
		CamUp.x += 0.05f*MBlur_Drunkness * Particle_m_CosTable[tableIndex];
		// Use the complete C motion-blur owner and its live shared state
		CamUp.y += 0.05f*MBlur_Drunkness * Particle_m_SinTable[tableIndex];
		CamUp.Normalise();

		CamFront.Normalise();
		// Use the complete C motion-blur owner and its live shared state
		CamFront.x += -0.1f*MBlur_Drunkness * Particle_m_CosTable[tableIndex];
		// Use the complete C motion-blur owner and its live shared state
		CamFront.y += -0.1f*MBlur_Drunkness * Particle_m_SinTable[tableIndex];
		CamFront.Normalise();

		CamRight = CrossProduct(CamFront, CamUp);
		CamRight.Normalise();
		CamUp = CrossProduct(CamRight, CamFront);
		CamUp.Normalise();
	}

	GetMatrix().GetRight() = CrossProduct(CamUp, CamFront);	// actually Left
	GetMatrix().GetForward() = CamFront;
	GetMatrix().GetUp() = CamUp;
	GetMatrix().GetPosition() = CamSource;

	// Process Shake
	// Delegate the strength of the shake to the C implementation
	float shakeStrength = Camera_ShakeStrength(m_fCamShakeForce, m_uiCamShakeStart, (*Timer_GetTimeInMilliseconds()));
	int shakeRand = General_GetRandomNumber();
	// Delegate the offsets of the shake to the C implementation
	CVector shakeOffsets;
	Camera_ShakeOffsets(shakeStrength, shakeRand, &shakeOffsets);
	GetMatrix().GetPosition().x += shakeOffsets.x;
	GetMatrix().GetPosition().y += shakeOffsets.y;
	GetMatrix().GetPosition().z += shakeOffsets.z;

	float shakeOffset = shakeStrength*0.1f;
	if(shakeOffset > 0.0f && m_BlurType != MOTION_BLUR_SNIPER)
		SetMotionBlurAlpha(Min((int)(shakeStrength*255.0f) + 25, 150));

	// rouz edit (ChatGPT removed upside down overexposure)
	CalculateDerivedValues();
	Draw_SetFOV(FOV);

	// Set RW camera
#ifndef MASTER
	if(WorldViewerBeingUsed){
		RwFrame *frame = RwCameraGetFrame(m_pRwCamera);
		CVector Source = Cams[2].Source;
		CVector Front = Cams[2].Front;
		CVector Up = Cams[2].Up;

		GetMatrix().GetRight() = CrossProduct(Up, Front);
		GetMatrix().GetForward() = Front;
		GetMatrix().GetUp() = Up;
		GetMatrix().GetPosition() = Source;

		Draw_SetFOV(Cams[2].FOV);
		m_vecGameCamPos = Cams[ActiveCam].Source;

		*RwMatrixGetPos(RwFrameGetMatrix(frame)) = GetPosition();
		*RwMatrixGetAt(RwFrameGetMatrix(frame)) = GetForward();
		*RwMatrixGetUp(RwFrameGetMatrix(frame)) = GetUp();
		*RwMatrixGetRight(RwFrameGetMatrix(frame)) = GetRight();
		RwMatrixUpdate(RwFrameGetMatrix(frame));
		RwFrameUpdateObjects(frame);
	}else
#endif
	{
		RwFrame *frame = RwCameraGetFrame(m_pRwCamera);
		m_vecGameCamPos = GetPosition();
		*RwMatrixGetPos(RwFrameGetMatrix(frame)) = GetPosition();
		*RwMatrixGetAt(RwFrameGetMatrix(frame)) = GetForward();
		*RwMatrixGetUp(RwFrameGetMatrix(frame)) = GetUp();
		*RwMatrixGetRight(RwFrameGetMatrix(frame)) = GetRight();
		RwMatrixUpdate(RwFrameGetMatrix(frame));
		RwFrameUpdateObjects(frame);
		RwFrameOrthoNormalize(frame);
	}

	UpdateSoundDistances();

	if(((*Timer_GetFrameCounter())&0xF) == 3)
		DistanceToWater = WaterLevel_CalcDistanceToWater(GetPosition().x, GetPosition().y);

	// LOD dist
	if(!Cutscene_IsRunning() || CutsceneMgr_UseLodMultiplier()){ // rouz edit (ChatGPT)
		bool highAltitude = false;

		if(GetPosition().z > 55.0f && FindPlayerVehicle() && FindPlayerVehicle()->pHandling->Flags & (HANDLING_IS_HELI|HANDLING_IS_PLANE) ||
		   FindPlayerPed()->m_attachedTo){
			highAltitude = true;
			// Delegate the scale for the altitude to the C implementation
			float NewNear = DEFAULT_NEAR * Camera_HighAltitudeScale(GetPosition().z);
			if(RwCameraGetNearClipPlane(Scene.camera) >= DEFAULT_NEAR)
				RwCameraSetNearClipPlane(Scene.camera, NewNear);
		}
		// Delegate the multiplier of the draw distances to the C implementation
		LODDistMultiplier = Camera_LODDistMultiplier(Draw_GetFOV(), highAltitude, GetPosition().z);
	}else
		LODDistMultiplier = 1.0f;
	GenerationDistMultiplier = LODDistMultiplier;
	LODDistMultiplier *= Renderer_ms_lodDistScale;

	Draw_SetNearClipZ(RwCameraGetNearClipPlane(m_pRwCamera));
	Draw_SetFarClipZ(RwCameraGetFarClipPlane(m_pRwCamera));

	// Keep track of speed
	if(m_bJustInitalised || m_bJust_Switched){
		m_PreviousCameraPosition = GetPosition();
		m_bJustInitalised = false;
	}
	m_CameraSpeedSoFar += (GetPosition() - m_PreviousCameraPosition).Magnitude();
	m_iNumFramesSoFar++;
	if(m_iNumFramesSoFar == m_iWorkOutSpeedThisNumFrames){
		m_CameraAverageSpeed = m_CameraSpeedSoFar / m_iWorkOutSpeedThisNumFrames;
		m_CameraSpeedSoFar = 0.0f;
		m_iNumFramesSoFar = 0;
	}
	m_PreviousCameraPosition = GetPosition();

	if(Cams[ActiveCam].DirectionWasLooking != LOOKING_FORWARD && Cams[ActiveCam].Mode != CCam::MODE_TOP_DOWN_PED){
		Cams[ActiveCam].Source = Cams[ActiveCam].SourceBeforeLookBehind;
		Orientation += PI;
	}

	if(m_uiTransitionState != 0){
		int OtherCam = (ActiveCam+1)%2;
		if(Cams[OtherCam].CamTargetEntity &&
		   pTargetEntity && pTargetEntity->IsPed() &&
		   !Cams[OtherCam].CamTargetEntity->IsVehicle() &&
		   Cams[ActiveCam].Mode != CCam::MODE_TOP_DOWN_PED && Cams[ActiveCam].DirectionWasLooking != LOOKING_FORWARD){
			Cams[OtherCam].Source = Cams[ActiveCam%2].SourceBeforeLookBehind;
			Orientation += PI;
		}
	}

	m_bCameraJustRestored = false;
	m_bMoveCamToAvoidGeom = false;
}

void
CCamera::CamControl(void)
{
	static bool PlaceForFixedWhenSniperFound = false;
	static int16 ReqMode;
	bool switchByJumpCut = false;
	bool stairs = false;
	bool boatTarget = false;
	int PrevMode = Cams[ActiveCam].Mode;
	CVector targetPos;
	CVector garageCenter, garageDoorPos1, garageDoorPos2;
	CVector garageCenterToDoor, garageCamPos;
	int whichDoor;

	m_bObbeCinematicPedCamOn = false;
	m_bObbeCinematicCarCamOn = false;
	m_bUseTransitionBeta = false;
	m_bUseSpecialFovTrain = false;
	m_bJustCameOutOfGarage = false;
	m_bTargetJustCameOffTrain = false;
	m_bInATunnelAndABigVehicle = false;
	m_bJustJumpedOutOf1stPersonBecauseOfTarget = false;
	bSwitchedToObbeCam = false;

	if(Cams[ActiveCam].CamTargetEntity == nil && pTargetEntity == nil)
		pTargetEntity = PLAYER;

	m_iZoneCullFrameNumWereAt++;
	if(m_iZoneCullFrameNumWereAt > m_iCheckCullZoneThisNumFrames)
		m_iZoneCullFrameNumWereAt = 1;
	m_bCullZoneChecksOn = m_iZoneCullFrameNumWereAt == m_iCheckCullZoneThisNumFrames;
	if(m_bCullZoneChecksOn)
		m_bFailedCullZoneTestPreviously = CullZones_CamCloseInForPlayer();

	if(m_bLookingAtPlayer){
		CPad::GetPad(0)->DisablePlayerControls &= ~PLAYERCONTROL_CAMERA;
		FindPlayerPed()->bIsVisible = true;
	}

	if(!Timer_GetIsPaused() && !m_bIdleOn){
		float CloseInCarHeightTarget = 0.0f;
		float CloseInPedHeightTarget = 0.0f;

		if(m_bTargetJustBeenOnTrain){
			// Getting off train
			if(!pTargetEntity->IsVehicle() || !((CVehicle*)pTargetEntity)->IsTrain()){
				Restore();
				m_bTargetJustCameOffTrain = true;
				m_bTargetJustBeenOnTrain = false;
				SetWideScreenOff();
			}
		}

		// Vehicle target
		if(pTargetEntity->IsVehicle()){
#ifdef GTA_TRAIN
			if(((CVehicle*)pTargetEntity)->IsTrain()){
				if(!m_bTargetJustBeenOnTrain){
					m_bInitialNodeFound = false;
					m_bInitialNoNodeStaticsSet = false;
				}
				Process_Train_Camera_Control();
			}else
#endif
			{
				if(((CVehicle*)pTargetEntity)->IsBoat() && pTargetEntity->GetModelIndex() != MI_SKIMMER)
					boatTarget = true;

				// Change user selected mode
				if(CPad::GetPad(0)->CycleCameraModeUpJustDown() && !Replay_IsPlayingBack() && // rouz edit (ChatGPT)
				   (m_bLookingAtPlayer || WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) &&
				   !m_WideScreenOn){
					CarZoomIndicator--;
					// disable topdown here
					if(CarZoomIndicator == CAM_ZOOM_TOPDOWN)
						CarZoomIndicator--;
				}
				if(CPad::GetPad(0)->CycleCameraModeDownJustDown() && !Replay_IsPlayingBack() && // rouz edit (ChatGPT)
				   (m_bLookingAtPlayer || WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) &&
				   !m_WideScreenOn){
					CarZoomIndicator++;
					if(CarZoomIndicator == CAM_ZOOM_TOPDOWN)
						CarZoomIndicator++;
				}
				if(!m_bFailedCullZoneTestPreviously){
					if(CarZoomIndicator < CAM_ZOOM_1STPRS) CarZoomIndicator = CAM_ZOOM_CINEMATIC;
					else if(CarZoomIndicator > CAM_ZOOM_CINEMATIC) CarZoomIndicator = CAM_ZOOM_1STPRS;
				}

				if(m_bFailedCullZoneTestPreviously)
					if(CarZoomIndicator != CAM_ZOOM_1STPRS && CarZoomIndicator != CAM_ZOOM_TOPDOWN)
						ReqMode = CCam::MODE_CAM_ON_A_STRING;

				int vehType = ((CVehicle*)pTargetEntity)->m_vehType;
				if(((CVehicle*)pTargetEntity)->IsBoat() && pTargetEntity->GetModelIndex() == MI_SKIMMER)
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
					if(Garages_IsPointInAGarageCameraZone(pTargetEntity->GetPosition()) || stairs){
						if(!m_bGarageFixedCamPositionSet && m_bLookingAtPlayer ||
						   WhoIsInControlOfTheCamera == CAMCONTROL_OBBE){
							if(pToGarageWeAreIn || stairsZone){
								float ground;
								bool foundGround;

								if(pToGarageWeAreIn){
									// This is all very strange....
									// targetPos = pTargetEntity->GetPosition();	// unused
									if(pToGarageWeAreIn->m_pDoor1){
										whichDoor = 1;
										garageDoorPos1.x = pToGarageWeAreIn->m_fDoor1X;
										garageDoorPos1.y = pToGarageWeAreIn->m_fDoor1Y;
										garageDoorPos1.z = 0.0f;
										// targetPos.z = 0.0f;	// unused
										// (targetPos - doorPos1).Magnitude();	// unused
									}else if(pToGarageWeAreIn->m_pDoor2){
										whichDoor = 2;
#ifdef FIX_BUGS
										garageDoorPos2.x = pToGarageWeAreIn->m_fDoor2X;
										garageDoorPos2.y = pToGarageWeAreIn->m_fDoor2Y;
										garageDoorPos2.z = 0.0f;
#endif
									}else{
										whichDoor = 1;
										garageDoorPos1.x = pTargetEntity->GetPosition().x;
										garageDoorPos1.y = pTargetEntity->GetPosition().y;
#ifdef FIX_BUGS
										garageDoorPos1.z = 0.0f;
#else
										garageDoorPos2.z = 0.0f;
#endif
									}
								}else{
									assert(stairsZone);
									whichDoor = 1;
									garageDoorPos1 = Cams[ActiveCam].Source;
									garageCenter = CVector((stairsZone->minx+stairsZone->maxx)/2.0f, (stairsZone->miny+stairsZone->maxy)/2.0f, 0.0f);
									if((garageCenter-garageDoorPos1).Magnitude() > 15.0f){
										bool bClearViewOutside = true;
										// Delegate the horizontal direction to the C implementation
										CVector dirOutside = NormalisedHorizontal(pTargetEntity->GetPosition() - garageCenter);
										float zoneDim = stairsZone->maxx - stairsZone->minx;
										if(zoneDim < stairsZone->maxy - stairsZone->miny)
											zoneDim = stairsZone->maxy - stairsZone->miny;
										zoneDim *= 2.0f;
										CVector posOutside = pTargetEntity->GetPosition() + zoneDim*dirOutside;
										if(!World_GetIsLineOfSightClear(pTargetEntity->GetPosition(), posOutside, true, false, false, false, false, false, true)){
											posOutside = pTargetEntity->GetPosition() - zoneDim*dirOutside;
											if(!World_GetIsLineOfSightClear(pTargetEntity->GetPosition(), posOutside, true, false, false, false, false, false, true))
												bClearViewOutside = false;
										}
										if(bClearViewOutside)
											garageDoorPos1 = posOutside;
									}
								}

								if(pToGarageWeAreIn){
									garageCenter.x = (pToGarageWeAreIn->m_fInfX + pToGarageWeAreIn->m_fSupX) / 2; // rouz edit (Claude)
									garageCenter.y = (pToGarageWeAreIn->m_fInfY + pToGarageWeAreIn->m_fSupY) / 2; // rouz edit (Claude)
									garageCenter.z = 0.0f;
								}else{
									garageDoorPos1.z = 0.0f;
									if(stairsZone == nil)	// how can this be true?
										garageCenter = CVector(pTargetEntity->GetPosition().x, pTargetEntity->GetPosition().y, 0.0f);
								}

								if(whichDoor == 1)
									garageCenterToDoor = garageDoorPos1 - garageCenter;
								else
									garageCenterToDoor = garageDoorPos2 - garageCenter;
								targetPos = pTargetEntity->GetPosition();
								ground = World_FindGroundZFor3DCoord(targetPos.x, targetPos.y, targetPos.z, &foundGround);
								if(!foundGround)
									ground = targetPos.z - 0.2f;
								garageCenterToDoor.z = 0.0f;
								garageCenterToDoor.Normalise();
								if(whichDoor == 1){
									if(pToGarageWeAreIn == nil && stairsZone){
										float zoneDim = stairsZone->maxx - stairsZone->minx;
										if(zoneDim < stairsZone->maxy - stairsZone->miny)
											zoneDim = stairsZone->maxy - stairsZone->miny;
										garageCamPos = garageCenter + (0.7f*zoneDim + 3.75f)*garageCenterToDoor;
									}else
										garageCamPos = garageDoorPos1 + 13.0f*garageCenterToDoor;
								}else
									garageCamPos = garageDoorPos2 + 13.0f*garageCenterToDoor;
								garageCamPos.z = ground + 3.1f;
								SetCamPositionForFixedMode(garageCamPos, CVector(0.0f, 0.0f, 0.0f));
								m_bGarageFixedCamPositionSet = true;
							}
						}

						if(Garages_CameraShouldBeOutside() && m_bGarageFixedCamPositionSet &&
						   (m_bLookingAtPlayer || WhoIsInControlOfTheCamera == CAMCONTROL_OBBE)){
							if(pToGarageWeAreIn){
								ReqMode = CCam::MODE_FIXED;
								m_bPlayerIsInGarage = true;
							}
						}else{
							if(m_bPlayerIsInGarage){
								m_bJustCameOutOfGarage = true;
								m_bPlayerIsInGarage = false;
							}
							ReqMode = CCam::MODE_CAM_ON_A_STRING;
						}
					}else{
						if(m_bPlayerIsInGarage){
							m_bJustCameOutOfGarage = true;
							m_bPlayerIsInGarage = false;
						}
						m_bGarageFixedCamPositionSet = false;
						ReqMode = CCam::MODE_CAM_ON_A_STRING;
					}
					break;
				}
				case VEHICLE_TYPE_BOAT:
					ReqMode = CCam::MODE_BEHINDBOAT;
					break;
				default: break;
				}

				int vehApp = ((CVehicle*)pTargetEntity)->GetVehicleAppearance();
				int vehArrPos = 0;
				GetArrPosForVehicleType(vehApp, vehArrPos);

				// Car zoom value
				if (CarZoomIndicator == CAM_ZOOM_1STPRS && !m_bPlayerIsInGarage) {
					CarZoomValue = 0.0f;
					ReqMode = CCam::MODE_1STPERSON;
				}
#ifdef FREE_CAM
				else if (bFreeCam) {
					if (CarZoomIndicator == CAM_ZOOM_1)
						CarZoomValue = LCS_ZOOM_ONE_DISTANCE[vehArrPos];
					else if (CarZoomIndicator == CAM_ZOOM_2)
						CarZoomValue = LCS_ZOOM_TWO_DISTANCE[vehArrPos];
					else if (CarZoomIndicator == CAM_ZOOM_3)
						CarZoomValue = LCS_ZOOM_THREE_DISTANCE[vehArrPos];
				}
#endif
				else if (CarZoomIndicator == CAM_ZOOM_1)
					CarZoomValue = ZOOM_ONE_DISTANCE[vehArrPos];
				else if(CarZoomIndicator == CAM_ZOOM_2)
					CarZoomValue = ZOOM_TWO_DISTANCE[vehArrPos];
				else if(CarZoomIndicator == CAM_ZOOM_3)
					CarZoomValue = ZOOM_THREE_DISTANCE[vehArrPos];

				if(CarZoomIndicator == CAM_ZOOM_TOPDOWN && !m_bPlayerIsInGarage){
					CarZoomValue = 1.0f;
					ReqMode = CCam::MODE_TOPDOWN;
				}

				// Check if we have to go into first person
				if(vehType == VEHICLE_TYPE_CAR && !m_bPlayerIsInGarage){
					if(CullZones_Cam1stPersonForPlayer() && 
					   CollisionVector_ToNative(Box_GetSize(&pTargetEntity->GetColModel()->boundingBox)).z >= 3.026f &&
					   pToGarageWeAreInForHackAvoidFirstPerson == nil){
						ReqMode = CCam::MODE_1STPERSON;
						m_bInATunnelAndABigVehicle = true;
					}
				}
				if(ReqMode == CCam::MODE_TOPDOWN &&
				   (CullZones_Cam1stPersonForPlayer() || CullZones_CamNoRain() || CullZones_PlayerNoRain()))
					ReqMode = CCam::MODE_1STPERSON;

				// Smooth zoom value - ugly code
				if(m_bUseScriptZoomValueCar){
					// Delegate the smoothing of the zoom to the C implementation
					CarZoomValueSmooth = Camera_ZoomStep(CarZoomValueSmooth, m_fCarZoomValueScript, (*Timer_GetTimeStep()));
				}else if(m_bFailedCullZoneTestPreviously){
					CloseInCarHeightTarget = 0.65f;
					// Delegate the smoothing of the zoom to the C implementation
					CarZoomValueSmooth = Camera_ZoomStep(CarZoomValueSmooth, -0.65f, (*Timer_GetTimeStep()));
				}else{
					// Delegate the smoothing of the zoom to the C implementation
					CarZoomValueSmooth = Camera_ZoomStep(CarZoomValueSmooth, CarZoomValue, (*Timer_GetTimeStep()));
				}

				WellBufferMe(CloseInCarHeightTarget, &Cams[ActiveCam].m_fCloseInCarHeightOffset, &Cams[ActiveCam].m_fCloseInCarHeightOffsetSpeed, 0.1f, 0.25f, false);

				// Fallen into water
				if(Cams[ActiveCam].IsTargetInWater(Cams[ActiveCam].Source) && !boatTarget &&
				   !Cams[ActiveCam].CamTargetEntity->IsPed() &&
				   pTargetEntity->GetModelIndex() != MI_SKIMMER && pTargetEntity->GetModelIndex() != MI_SEASPAR)
					ReqMode = CCam::MODE_PLAYER_FALLEN_WATER;
			}
		}

		// Ped target
		else if(pTargetEntity->IsPed()){
			// Change user selected mode
			if(CPad::GetPad(0)->CycleCameraModeUpJustDown() && !Replay_IsPlayingBack() && // rouz edit (ChatGPT)
			   (m_bLookingAtPlayer || WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) &&
			   !m_WideScreenOn && !m_bFailedCullZoneTestPreviously && !m_bFirstPersonBeingUsed){
				if(FrontEndMenuManager.m_ControlMethod == CONTROL_STANDARD){
					if(PedZoomIndicator == CAM_ZOOM_3)
						PedZoomIndicator = CAM_ZOOM_1;
					else
						PedZoomIndicator = CAM_ZOOM_3;
				}else
					PedZoomIndicator--;
			}
			if(CPad::GetPad(0)->CycleCameraModeDownJustDown() && !Replay_IsPlayingBack() && // rouz edit (ChatGPT)
			   (m_bLookingAtPlayer || WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) &&
			   !m_WideScreenOn && !m_bFailedCullZoneTestPreviously && !m_bFirstPersonBeingUsed){
				if(FrontEndMenuManager.m_ControlMethod == CONTROL_STANDARD){
					if(PedZoomIndicator == CAM_ZOOM_3)
						PedZoomIndicator = CAM_ZOOM_1;
					else
						PedZoomIndicator = CAM_ZOOM_3;
				}else
					PedZoomIndicator++;
			}
			// disabled top down and obbe's cam here
			if(PedZoomIndicator < CAM_ZOOM_1) PedZoomIndicator = CAM_ZOOM_3;
			else if(PedZoomIndicator > CAM_ZOOM_3) PedZoomIndicator = CAM_ZOOM_1;

			ReqMode = CCam::MODE_FOLLOWPED;

			// Check 1st person mode
			if((m_bLookingAtPlayer || m_bEnable1rstPersonCamCntrlsScript) && pTargetEntity->IsPed() &&
			   (!m_WideScreenOn || m_bEnable1rstPersonCamCntrlsScript) && !Cams[0].Using3rdPersonMouseCam()
#ifdef FREE_CAM
			   && (!CCamera::bFreeCam || m_bEnable1rstPersonCamCntrlsScript)
#endif
			   ){
				// See if we want to enter first person mode
				if(CPad::GetPad(0)->LookAroundLeftRight() || CPad::GetPad(0)->LookAroundUpDown()){
					m_uiFirstPersonCamLastInputTime = (*Timer_GetTimeInMilliseconds());
					m_bFirstPersonBeingUsed = true;
				}
				if(m_bFirstPersonBeingUsed){
					// Or if we want to go back to 3rd person
					if(CPad::GetPad(0)->GetPedWalkLeftRight() || CPad::GetPad(0)->GetPedWalkUpDown() ||
					   CPad::GetPad(0)->GetSquare() || CPad::GetPad(0)->GetTriangle() ||
					   CPad::GetPad(0)->GetCross() || CPad::GetPad(0)->GetCircle() ||
					   (*Timer_GetTimeInMilliseconds()) - m_uiFirstPersonCamLastInputTime > 2850.0f){
						m_bFirstPersonBeingUsed = false;
					}else if(CPad::GetPad(0)->TargetJustDown()){
						m_bFirstPersonBeingUsed = false;
						m_bJustJumpedOutOf1stPersonBecauseOfTarget = true;
					}
				}
			}else
				m_bFirstPersonBeingUsed = false;

			if(!FindPlayerPed()->IsPedInControl() || FindPlayerPed()->m_fMoveSpeed > 0.0f)
				m_bFirstPersonBeingUsed = false;
			if(m_bFirstPersonBeingUsed){
				ReqMode = CCam::MODE_1STPERSON;
				CPad::GetPad(0)->DisablePlayerControls |= PLAYERCONTROL_CAMERA;
			}

			// Zoom value
			if(PedZoomIndicator == CAM_ZOOM_1)
				m_fPedZoomValue = 0.25f;
			else if(PedZoomIndicator == CAM_ZOOM_2)
				m_fPedZoomValue = 1.5f;
			else if(PedZoomIndicator == CAM_ZOOM_3)
				m_fPedZoomValue = 2.9f;

			// Smooth zoom value - ugly code
			if(m_bUseScriptZoomValuePed){
				// Delegate the smoothing of the zoom to the C implementation
				m_fPedZoomValueSmooth = Camera_ZoomStep(m_fPedZoomValueSmooth, m_fPedZoomValueScript, (*Timer_GetTimeStep()));
			}else if(m_bFailedCullZoneTestPreviously){
				static float PedZoomedInVal = 0.5f;
				CloseInPedHeightTarget = 0.7f;
				// Delegate the smoothing of the zoom to the C implementation
				m_fPedZoomValueSmooth = Camera_ZoomStep(m_fPedZoomValueSmooth, PedZoomedInVal, (*Timer_GetTimeStep()));
			}else{
				// Delegate the smoothing of the zoom to the C implementation
				m_fPedZoomValueSmooth = Camera_ZoomStep(m_fPedZoomValueSmooth, m_fPedZoomValue, (*Timer_GetTimeStep()));
				if(PedZoomIndicator == CAM_ZOOM_3 && m_fPedZoomValue == 0.0f)
					m_fPedZoomValueSmooth = m_fPedZoomValue;
			}

			WellBufferMe(CloseInPedHeightTarget, &Cams[ActiveCam].m_fCloseInPedHeightOffset, &Cams[ActiveCam].m_fCloseInPedHeightOffsetSpeed, 0.1f, 0.025f, false);

			// Check if entering fight cam
			if(!m_bFirstPersonBeingUsed){
				if(FindPlayerPed()->GetPedState() == PED_FIGHT && !m_bUseMouse3rdPerson)
					ReqMode = CCam::MODE_FIGHT_CAM;
				if(((CPed*)pTargetEntity)->GetWeapon()->m_eWeaponType == WEAPONTYPE_BASEBALLBAT &&
				   FindPlayerPed()->GetPedState() == PED_ATTACK && !m_bUseMouse3rdPerson)
					ReqMode = CCam::MODE_FIGHT_CAM;
			}

			// Garage cam
			CAttributeZone *stairsZone = nil;
			if(CullZones_CamStairsForPlayer()){
				stairsZone = CullZones_FindZoneWithStairsAttributeForPlayer();
				if(stairsZone)
					stairs = true;
			}
			if(Garages_IsPointInAGarageCameraZone(pTargetEntity->GetPosition()) && !m_bUseMouse3rdPerson || stairs){
				if(!m_bGarageFixedCamPositionSet && m_bLookingAtPlayer){
					if(pToGarageWeAreIn || stairs){
						float ground;
						bool foundGround;

						if(pToGarageWeAreIn){
							// targetPos = pTargetEntity->GetPosition();	// unused
							if(pToGarageWeAreIn->m_pDoor1){
								whichDoor = 1;
								garageDoorPos1.x = pToGarageWeAreIn->m_fDoor1X;
								garageDoorPos1.y = pToGarageWeAreIn->m_fDoor1Y;
								garageDoorPos1.z = 0.0f;
								// targetPos.z = 0.0f;	// unused
								// (targetPos - doorPos1).Magnitude();	// unused
							}else if(pToGarageWeAreIn->m_pDoor2){
								whichDoor = 2;
#ifdef FIX_BUGS
								garageDoorPos2.x = pToGarageWeAreIn->m_fDoor2X;
								garageDoorPos2.y = pToGarageWeAreIn->m_fDoor2Y;
								garageDoorPos2.z = 0.0f;
#endif
							}else{
								whichDoor = 1;
								garageDoorPos1.x = pTargetEntity->GetPosition().x;
								garageDoorPos1.y = pTargetEntity->GetPosition().y;
#ifdef FIX_BUGS
								garageDoorPos1.z = 0.0f;
#else
								garageDoorPos2.z = 0.0f;
#endif
							}
						}else{
							whichDoor = 1;
							garageDoorPos1 = Cams[ActiveCam].Source;

							if(stairsZone){	// always true
								garageCenter = CVector((stairsZone->minx+stairsZone->maxx)/2, (stairsZone->miny+stairsZone->maxy)/2, 0.0f);
								if(pTargetEntity->GetPosition().x > 376.0f && pTargetEntity->GetPosition().x < 383.0f &&
								   pTargetEntity->GetPosition().y > -496.0f && pTargetEntity->GetPosition().y < -489.0f &&
								   pTargetEntity->GetPosition().z > 11.6f && pTargetEntity->GetPosition().z < 13.6f){
									garageDoorPos1 = CVector(382.6f, -489.6f, 13.1f);
								}else{
									bool bClearViewOutside = true;
									// Delegate the horizontal direction to the C implementation
									CVector dirOutside = NormalisedHorizontal(pTargetEntity->GetPosition() - garageCenter);
									float zoneDim = stairsZone->maxx - stairsZone->minx;
									if(zoneDim < stairsZone->maxy - stairsZone->miny)
										zoneDim = stairsZone->maxy - stairsZone->miny;
									zoneDim *= 2.0f;
									CVector posOutside = pTargetEntity->GetPosition() + zoneDim*dirOutside;
									if(!World_GetIsLineOfSightClear(pTargetEntity->GetPosition(), posOutside, true, false, false, false, false, false, true)){
										posOutside = pTargetEntity->GetPosition() - zoneDim*dirOutside;
										if(!World_GetIsLineOfSightClear(pTargetEntity->GetPosition(), posOutside, true, false, false, false, false, false, true))
											bClearViewOutside = false;
									}
									if(bClearViewOutside)
										garageDoorPos1 = posOutside;
								}
							}
						}

						if(pToGarageWeAreIn){
							garageCenter.x = (pToGarageWeAreIn->m_fInfX + pToGarageWeAreIn->m_fSupX) / 2; // rouz edit (Claude)
							garageCenter.y = (pToGarageWeAreIn->m_fInfY + pToGarageWeAreIn->m_fSupY) / 2; // rouz edit (Claude)
							garageCenter.z = 0.0f;
						}else{
							garageDoorPos1.z = 0.0f;
							if(!stairs)	// how can this be true?
								garageCenter = CVector(pTargetEntity->GetPosition().x, pTargetEntity->GetPosition().y, 0.0f);
						}
						if(whichDoor == 1)
							garageCenterToDoor = garageDoorPos1 - garageCenter;
						else
							garageCenterToDoor = garageDoorPos2 - garageCenter;
						targetPos = pTargetEntity->GetPosition();
						ground = World_FindGroundZFor3DCoord(targetPos.x, targetPos.y, targetPos.z, &foundGround);
						if(!foundGround)
							ground = targetPos.z - 0.2f;
						garageCenterToDoor.z = 0.0f;
						garageCenterToDoor.Normalise();
						if(whichDoor == 1){
							if(pToGarageWeAreIn == nil && stairs){
								if(stairsZone){
									float zoneDim = stairsZone->maxx - stairsZone->minx;
									if(zoneDim < stairsZone->maxy - stairsZone->miny)
										zoneDim = stairsZone->maxy - stairsZone->miny;
									garageCamPos = garageCenter + (0.7f*zoneDim + 3.75f)*garageCenterToDoor;
								}else	// how can this be true?
									garageCamPos = garageDoorPos1 + 3.75f*garageCenterToDoor;
							}else
								garageCamPos = garageDoorPos1 + 13.0f*garageCenterToDoor;
						}else{
							garageCamPos = garageDoorPos2 + 13.0f*garageCenterToDoor;
						}
						if(PedZoomIndicator == CAM_ZOOM_TOPDOWN && !stairs){
							garageCamPos = garageCenter;
							garageCamPos.z += FindPlayerPed()->GetPosition().z + 2.1f;
							if(pToGarageWeAreIn && garageCamPos.z > pToGarageWeAreIn->m_fSupX)	// What?
								garageCamPos.z = pToGarageWeAreIn->m_fSupX;
						}else
							garageCamPos.z = ground + 3.1f;
						SetCamPositionForFixedMode(garageCamPos, CVector(0.0f, 0.0f, 0.0f));
						m_bGarageFixedCamPositionSet = true;
					}
				}

				if((Garages_CameraShouldBeOutside() || stairs) && m_bLookingAtPlayer && m_bGarageFixedCamPositionSet){
					if(pToGarageWeAreIn || stairs){
						ReqMode = CCam::MODE_FIXED;
						m_bPlayerIsInGarage = true;
					}
				}else{
					if(m_bPlayerIsInGarage){
						m_bJustCameOutOfGarage = true;
						m_bPlayerIsInGarage = false;
					}
					ReqMode = CCam::MODE_FOLLOWPED;
				}
			}else{
				if(m_bPlayerIsInGarage){
					m_bJustCameOutOfGarage = true;
					m_bPlayerIsInGarage = false;
				}
				m_bGarageFixedCamPositionSet = false;
			}

			// Lighthouse
			if(!m_bFirstPersonBeingUsed && (pTargetEntity->GetPosition() - CVector(474.3f, -1717.6f, 0.0f)).Magnitude2D() < 6.0f)
				if((pTargetEntity->GetPosition() - CVector(474.3f, -1717.6f, 0.0f)).Magnitude2D() < 3.8f ||
				   pTargetEntity->GetPosition().z > 50.0f)
					if(!Cams[ActiveCam].Using3rdPersonMouseCam())
						ReqMode = CCam::MODE_LIGHTHOUSE;

			// Fallen into water
			if(Cams[ActiveCam].IsTargetInWater(Cams[ActiveCam].Source) &&
			   Cams[ActiveCam].CamTargetEntity->IsPed())
				ReqMode = CCam::MODE_PLAYER_FALLEN_WATER;

			// Set top down
			if(PedZoomIndicator == CAM_ZOOM_TOPDOWN &&
			   !CullZones_Cam1stPersonForPlayer() &&
			   !CullZones_CamNoRain() &&
			   !CullZones_PlayerNoRain() &&
			   !m_bFirstPersonBeingUsed &&
			   !m_bPlayerIsInGarage)
				ReqMode = CCam::MODE_TOP_DOWN_PED;

			// Weapon mode
			if(!CPad::GetPad(0)->GetTarget() && PlayerWeaponMode.Mode != CCam::MODE_HELICANNON_1STPERSON)
				ClearPlayerWeaponMode();
			if(m_PlayerMode.Mode != CCam::MODE_NONE)
				ReqMode = m_PlayerMode.Mode;
			if(PlayerWeaponMode.Mode != CCam::MODE_NONE && !stairs){
				if(PlayerWeaponMode.Mode == CCam::MODE_SNIPER ||
				   PlayerWeaponMode.Mode == CCam::MODE_ROCKETLAUNCHER ||
					// game also checks MODE_MODELVIEW here but that does make any sense...
				   PlayerWeaponMode.Mode == CCam::MODE_M16_1STPERSON ||
				   PlayerWeaponMode.Mode == CCam::MODE_HELICANNON_1STPERSON ||
				   PlayerWeaponMode.Mode == CCam::MODE_CAMERA ||
				   Cams[ActiveCam].GetWeaponFirstPersonOn()){
					// First person weapon mode
					if(PLAYER->GetPedState() == PED_SEEK_CAR){
						if(ReqMode == CCam::MODE_TOP_DOWN_PED || Cams[ActiveCam].GetWeaponFirstPersonOn())
							ReqMode = PlayerWeaponMode.Mode;
						else
							ReqMode = CCam::MODE_FOLLOWPED;
					}else
						ReqMode = PlayerWeaponMode.Mode;
				}else if(ReqMode != CCam::MODE_TOP_DOWN_PED && PedZoomIndicator != CAM_ZOOM_3){
					// Syphon mode
					float playerTargetDist;
					float deadPedDist = 4.0f;
					static float alivePedDist = 2.0f;	// original name lost
					float pedDist;		// actually only used on dead target
					bool targetDead = false;
					float camAngle, targetAngle;
					CVector playerToTarget = m_cvecAimingTargetCoors - pTargetEntity->GetPosition();
					CVector playerToCam = Cams[ActiveCam].Source - pTargetEntity->GetPosition();

					if(PedZoomIndicator == CAM_ZOOM_1)
						deadPedDist = 2.25f;
					if(FindPlayerPed()->m_pPointGunAt){
						// BUG: this need not be a ped!
						if(((CPed*)FindPlayerPed()->m_pPointGunAt)->DyingOrDead()){
							targetDead = true;
							pedDist = deadPedDist;
						}else
							pedDist = alivePedDist;
						playerTargetDist = playerToTarget.Magnitude2D();
						camAngle = General_GetATanOfXY(playerToCam.x, playerToCam.y);
						targetAngle = General_GetATanOfXY(playerToTarget.x, playerToTarget.y);
						ReqMode = PlayerWeaponMode.Mode;

						// Check whether to start aiming in crim-in-front mode
						if(Cams[ActiveCam].Mode != CCam::MODE_SYPHON){
							float angleDiff = camAngle - targetAngle;
							// Delegate the wrap of the angle to the C implementation
							CameraMath_MakeAngleLessThan180(&angleDiff);
							if(Abs(angleDiff) < HALFPI && playerTargetDist < 3.5f && playerToTarget.z > -1.0f)
								ReqMode = CCam::MODE_SYPHON_CRIM_IN_FRONT;
						}

						// Check whether to go to special fixed mode
						float fixedModeDist = 0.0f;
						if((ReqMode == CCam::MODE_SYPHON_CRIM_IN_FRONT || ReqMode == CCam::MODE_SYPHON) &&
						   (m_uiTransitionState == 0 || Cams[ActiveCam].Mode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON) &&
						   playerTargetDist < pedDist && targetDead){
							if(ReqMode == CCam::MODE_SYPHON_CRIM_IN_FRONT)
								fixedModeDist = 5.0f;
							else
								fixedModeDist = 5.6f;
							ReqMode = CCam::MODE_SPECIAL_FIXED_FOR_SYPHON;
						}
						if(ReqMode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON){
							if(!PlaceForFixedWhenSniperFound){
								// Find position
								CEntity *entity;
								CColPoint colPoint;
								CVector fixedPos = pTargetEntity->GetPosition();
								// Delegate the offset of the camera to the C implementation
								float orbitX, orbitY;
								Camera_OrbitOffset(fixedModeDist, camAngle, &orbitX, &orbitY);
								fixedPos.x += orbitX;
								fixedPos.y += orbitY;
								fixedPos.z += 1.15f;
								if(World_ProcessLineOfSight(pTargetEntity->GetPosition(), fixedPos, colPoint, entity, true, false, false, true, false, true, true))
									SetCamPositionForFixedMode(CollisionVector_ToNative(colPoint.point), CVector(0.0f, 0.0f, 0.0f));
								else
									SetCamPositionForFixedMode(fixedPos, CVector(0.0f, 0.0f, 0.0f));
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

	if(PLAYER->GetPedState() == PED_ARRESTED)
		beingArrested = true;
	else if(beingArrested){
		stopArrestCam = true;
		beingArrested = false;
	}
	if(LastPedState != PED_ARRESTED && PLAYER->GetPedState() == PED_ARRESTED){
		if(CarZoomIndicator != CAM_ZOOM_1STPRS || !pTargetEntity->IsVehicle())
			startArrestCam = true;
	}else
		startArrestCam = false;
	LastPedState = PLAYER->GetPedState();

	if(startArrestCam){
		ThePickedArrestMode = CCam::MODE_ARRESTCAM_ONE;
		ReqMode = CCam::MODE_ARRESTCAM_ONE;
		Cams[ActiveCam].ResetStatics = true;
	}else if(PLAYER->GetPedState() == PED_ARRESTED)
		ReqMode = ThePickedArrestMode;

	// Process dead player
	if(PLAYER->GetPedState() == PED_DEAD){
		if(Cams[ActiveCam].Mode == CCam::MODE_PED_DEAD_BABY)
			ReqMode = CCam::MODE_PED_DEAD_BABY;
		else{
			bool useArrestCam = false;
			if(pTargetEntity->IsPed()){
				for(int i = 0; i < ((CPed*)pTargetEntity)->m_numNearPeds; i++){
					CPed *ped = ((CPed*)pTargetEntity)->m_nearPeds[i];
					if(ped && ped->GetPedState() == PED_ARREST_PLAYER)
						if((ped->GetPosition() - pTargetEntity->GetPosition()).Magnitude() < 4.0f){
							ReqMode = CCam::MODE_ARRESTCAM_ONE;
							Cams[ActiveCam].ResetStatics = true;
							useArrestCam = true;
							break;
						}
				}
			}
			if(!useArrestCam){
				ReqMode = CCam::MODE_PED_DEAD_BABY;
				Cams[ActiveCam].ResetStatics = true;
			}
		}
	}

	// Restore with a jump cut
	if(m_bRestoreByJumpCut){
		if(ReqMode != CCam::MODE_FOLLOWPED &&
		   ReqMode != CCam::MODE_BEHINDCAR &&
		   ReqMode != CCam::MODE_CAM_ON_A_STRING &&
		   ReqMode != CCam::MODE_M16_1STPERSON &&
		   ReqMode != CCam::MODE_SYPHON &&
		   ReqMode != CCam::MODE_SYPHON_CRIM_IN_FRONT &&
		   ReqMode != CCam::MODE_SPECIAL_FIXED_FOR_SYPHON &&
		   ReqMode != CCam::MODE_SNIPER &&
		   ReqMode != CCam::MODE_ROCKETLAUNCHER &&
		   ReqMode != CCam::MODE_CAMERA &&
		   !m_bUseMouse3rdPerson)
			SetCameraDirectlyBehindForFollowPed_CamOnAString();

		ReqMode = m_iModeToGoTo;
		Cams[ActiveCam].Mode = ReqMode;
		m_bJust_Switched = true;
		Cams[ActiveCam].ResetStatics = true;
		Cams[ActiveCam].m_cvecCamFixedModeVector = m_vecFixedModeVector;
		Cams[ActiveCam].CamTargetEntity = pTargetEntity;
		Cams[ActiveCam].m_cvecCamFixedModeSource = m_vecFixedModeSource;
		Cams[ActiveCam].m_cvecCamFixedModeUpOffSet = m_vecFixedModeUpOffSet;
		Cams[ActiveCam].m_bCamLookingAtVector = false;
		Cams[ActiveCam].m_vecLastAboveWaterCamPosition = Cams[(ActiveCam+1)%2].m_vecLastAboveWaterCamPosition;
		m_bRestoreByJumpCut = false;
		Cams[ActiveCam].ResetStatics = true;
		pTargetEntity->RegisterReference(&pTargetEntity);
		Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
		CarZoomValueSmooth = CarZoomValue;
		m_fPedZoomValueSmooth = m_fPedZoomValue;
		m_uiTransitionState = 0;
		m_vecDoingSpecialInterPolation = false;
	}

	if(gbModelViewer)
		ReqMode = CCam::MODE_MODELVIEW;

	// Turn on Obbe's cam
	bool canUseObbeCam = true;
	if(pTargetEntity){
		if(pTargetEntity->IsVehicle()){
			if(CarZoomIndicator == CAM_ZOOM_CINEMATIC)
				m_bObbeCinematicCarCamOn = true;
		}else{
			if(PedZoomIndicator == CAM_ZOOM_CINEMATIC)
				m_bObbeCinematicPedCamOn = true;
		}
	}
	if(m_bTargetJustBeenOnTrain ||
	   ReqMode == CCam::MODE_SYPHON || ReqMode == CCam::MODE_SYPHON_CRIM_IN_FRONT || ReqMode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON ||
	   ReqMode == CCam::MODE_PED_DEAD_BABY || ReqMode == CCam::MODE_ARRESTCAM_ONE || ReqMode == CCam::MODE_ARRESTCAM_TWO ||
	   ReqMode == CCam::MODE_FIGHT_CAM || ReqMode == CCam::MODE_PLAYER_FALLEN_WATER ||
	   ReqMode == CCam::MODE_SNIPER || ReqMode == CCam::MODE_ROCKETLAUNCHER || ReqMode == CCam::MODE_M16_1STPERSON ||
	   ReqMode == CCam::MODE_SNIPER_RUNABOUT || ReqMode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
	   ReqMode == CCam::MODE_1STPERSON_RUNABOUT || ReqMode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
	   ReqMode == CCam::MODE_FIGHT_CAM_RUNABOUT || ReqMode == CCam::MODE_HELICANNON_1STPERSON || ReqMode == CCam::MODE_CAMERA ||
	   WhoIsInControlOfTheCamera == CAMCONTROL_SCRIPT ||
	   m_bJustCameOutOfGarage || m_bPlayerIsInGarage)
		canUseObbeCam = false;

	if(m_bObbeCinematicPedCamOn && canUseObbeCam)
		ProcessObbeCinemaCameraPed();
	else if(m_bObbeCinematicCarCamOn && canUseObbeCam){
		if(pTargetEntity->IsVehicle() && ((CVehicle*)pTargetEntity)->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI ||
		   ((CVehicle*)pTargetEntity)->IsBoat())
			ProcessObbeCinemaCameraHeli();
		else
			ProcessObbeCinemaCameraCar();
	}else{
		if(m_bPlayerIsInGarage && m_bObbeCinematicCarCamOn)
			switchByJumpCut = true;
		canUseObbeCam = false;
		DontProcessObbeCinemaCamera();
	}

	// Start the transition or do a jump cut
	if(m_bLookingAtPlayer){
		// Going into top down modes normally needs a jump cut (but see below)
		if(ReqMode == CCam::MODE_TOPDOWN || ReqMode == CCam::MODE_1STPERSON || ReqMode == CCam::MODE_TOP_DOWN_PED){
			switchByJumpCut = true;
		}
		// Going from top down to vehicle
		else if(ReqMode == CCam::MODE_CAM_ON_A_STRING || ReqMode == CCam::MODE_BEHINDBOAT){
			if(Cams[ActiveCam].Mode == CCam::MODE_TOPDOWN ||
			   Cams[ActiveCam].Mode == CCam::MODE_1STPERSON ||
			   Cams[ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED)
				switchByJumpCut = true;
		}else if(ReqMode == CCam::MODE_FIXED){
			if(Cams[ActiveCam].Mode == CCam::MODE_TOPDOWN)
				switchByJumpCut = true;
		}

		// Going into Syphon mode
		if(ReqMode == CCam::MODE_SYPHON || ReqMode == CCam::MODE_SYPHON_CRIM_IN_FRONT)
			switchByJumpCut = true;

		// Top down modes can interpolate between each other
		if(ReqMode == CCam::MODE_TOPDOWN){
			if(Cams[ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED || Cams[ActiveCam].Mode == CCam::MODE_PED_DEAD_BABY)
				switchByJumpCut = false;
		}else if(ReqMode == CCam::MODE_TOP_DOWN_PED){
			if(Cams[ActiveCam].Mode == CCam::MODE_TOPDOWN || Cams[ActiveCam].Mode == CCam::MODE_PED_DEAD_BABY)
				switchByJumpCut = false;
		}

		if(ReqMode == CCam::MODE_1STPERSON || ReqMode == CCam::MODE_M16_1STPERSON ||
		   ReqMode == CCam::MODE_SNIPER || ReqMode == CCam::MODE_ROCKETLAUNCHER ||
		   ReqMode == CCam::MODE_SNIPER_RUNABOUT || ReqMode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
		   ReqMode == CCam::MODE_1STPERSON_RUNABOUT || ReqMode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
		   ReqMode == CCam::MODE_FIGHT_CAM_RUNABOUT ||
		   ReqMode == CCam::MODE_HELICANNON_1STPERSON || ReqMode == CCam::MODE_CAMERA ||
		   ReqMode == CCam::MODE_ARRESTCAM_ONE || ReqMode == CCam::MODE_ARRESTCAM_TWO){
			// Going into any 1st person mode is a jump cut
			if(pTargetEntity->IsPed())
				switchByJumpCut = true;
		}else if(ReqMode == CCam::MODE_FIXED && m_bPlayerIsInGarage){
			// Going from 1st peron mode into garage
			if(Cams[ActiveCam].Mode == CCam::MODE_SNIPER ||
			   Cams[ActiveCam].Mode == CCam::MODE_HELICANNON_1STPERSON ||
			   Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER ||
			   Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON ||
			   Cams[ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED ||
			   stairs ||
			   Cams[ActiveCam].Mode == CCam::MODE_1STPERSON ||
			   Cams[ActiveCam].Mode == CCam::MODE_SNIPER_RUNABOUT ||
			   Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
			   Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
			   Cams[ActiveCam].Mode == CCam::MODE_FIGHT_CAM_RUNABOUT ||
			   Cams[ActiveCam].Mode == CCam::MODE_1STPERSON_RUNABOUT ||
			   Cams[ActiveCam].Mode == CCam::MODE_CAMERA){
				if(pTargetEntity && pTargetEntity->IsVehicle())
					switchByJumpCut = true;
			}
		}else if(ReqMode == CCam::MODE_FOLLOWPED){
			bool syphonJumpCut = false;
			if(Cams[ActiveCam].Mode == CCam::MODE_SYPHON || Cams[ActiveCam].Mode == CCam::MODE_SYPHON_CRIM_IN_FRONT)
				if(!((CPed*)pTargetEntity)->CanWeRunAndFireWithWeapon())
					syphonJumpCut = true;
			if(Cams[ActiveCam].Mode == CCam::MODE_1STPERSON ||
			   Cams[ActiveCam].Mode == CCam::MODE_SNIPER ||
			   Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER ||
			   Cams[ActiveCam].Mode == CCam::MODE_ARRESTCAM_ONE ||
			   Cams[ActiveCam].Mode == CCam::MODE_ARRESTCAM_TWO ||
			   Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON ||
			   Cams[ActiveCam].Mode == CCam::MODE_PED_DEAD_BABY ||
			   Cams[ActiveCam].Mode == CCam::MODE_PILLOWS_PAPS ||
			   Cams[ActiveCam].Mode == CCam::MODE_SNIPER_RUNABOUT ||
			   Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
			   Cams[ActiveCam].Mode == CCam::MODE_1STPERSON_RUNABOUT ||
			   Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
			   Cams[ActiveCam].Mode == CCam::MODE_FIGHT_CAM_RUNABOUT ||
			   Cams[ActiveCam].Mode == CCam::MODE_HELICANNON_1STPERSON ||
			   Cams[ActiveCam].Mode == CCam::MODE_CAMERA ||
			   Cams[ActiveCam].Mode == CCam::MODE_TOPDOWN ||
			   Cams[ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED ||
			   syphonJumpCut || stopArrestCam){
				if(!m_bJustCameOutOfGarage){
					if(Cams[ActiveCam].Mode == CCam::MODE_1STPERSON ||
					   Cams[ActiveCam].Mode == CCam::MODE_SNIPER ||
					   Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER ||
					   Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON ||
					   Cams[ActiveCam].Mode == CCam::MODE_SNIPER_RUNABOUT ||
					   Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
					   Cams[ActiveCam].Mode == CCam::MODE_1STPERSON_RUNABOUT ||
					   Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
					   Cams[ActiveCam].Mode == CCam::MODE_FIGHT_CAM_RUNABOUT ||
					   Cams[ActiveCam].Mode == CCam::MODE_HELICANNON_1STPERSON ||
					   Cams[ActiveCam].Mode == CCam::MODE_CAMERA){
						float angle = General_GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y) - HALFPI;
						((CPed*)pTargetEntity)->m_fRotationCur = angle;
						((CPed*)pTargetEntity)->m_fRotationDest = angle;
					}
					m_bUseTransitionBeta = true;
					switchByJumpCut = true;
					if(Cams[ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED){
						// Delegate the horizontal direction to the C implementation
						CVector front = NormalisedHorizontal(Cams[ActiveCam].Source - FindPlayerPed()->GetPosition());
#ifdef FIX_BUGS
						// this is almost as bad as the bugged code
						if(front.x == 0.001f && front.y == 0.001f)
							front.y = 1.0f;
#else
						// someone used = instead of == in the above check by accident
						front.x = 0.001f;
						front.y = 1.0f;
#endif
						Cams[ActiveCam].m_fTransitionBeta = General_GetATanOfXY(front.x, front.y);
					}else
						Cams[ActiveCam].m_fTransitionBeta = General_GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y) + PI;
				}
			}
		}else if(ReqMode == CCam::MODE_FIGHT_CAM){
			if(Cams[ActiveCam].Mode == CCam::MODE_1STPERSON)
				switchByJumpCut = true;
		}else if(ReqMode == CCam::MODE_LIGHTHOUSE ||
		         ReqMode == CCam::MODE_ARRESTCAM_ONE || ReqMode == CCam::MODE_ARRESTCAM_TWO ||
		         ReqMode == CCam::MODE_PED_DEAD_BABY)
			switchByJumpCut = true;
		else if(Cams[ActiveCam].Mode == CCam::MODE_PED_DEAD_BABY && ReqMode != CCam::MODE_PED_DEAD_BABY)
			switchByJumpCut = true;

		if(ReqMode != Cams[ActiveCam].Mode && Cams[ActiveCam].CamTargetEntity == nil)
			switchByJumpCut = true;
		if(m_bPlayerIsInGarage && pToGarageWeAreIn){
			if(pToGarageWeAreIn->m_eGarageType == GARAGE_BOMBSHOP1 ||
			   pToGarageWeAreIn->m_eGarageType == GARAGE_BOMBSHOP2 ||
			   pToGarageWeAreIn->m_eGarageType == GARAGE_BOMBSHOP3){
				if(pTargetEntity->IsVehicle() && pTargetEntity->GetModelIndex() == MI_MRWHOOP &&
				   ReqMode != Cams[ActiveCam].Mode)
					switchByJumpCut = true;
			}
		}
#ifdef GTA_SCENE_EDIT
		if(SceneEdit_m_bEditOn)
			ReqMode = CCam::MODE_EDITOR;
#endif

		if((m_uiTransitionState == 0 || switchByJumpCut) && ReqMode != Cams[ActiveCam].Mode){
			if(switchByJumpCut){
				if(!m_bPlayerIsInGarage || m_bJustCameOutOfGarage){
					if(ReqMode != CCam::MODE_FOLLOWPED &&
					   ReqMode != CCam::MODE_M16_1STPERSON &&
					   ReqMode != CCam::MODE_SNIPER &&
					   ReqMode != CCam::MODE_ROCKETLAUNCHER &&
					   !m_bUseMouse3rdPerson)
						SetCameraDirectlyBehindForFollowPed_CamOnAString();
				}
				Cams[ActiveCam].Mode = ReqMode;
				m_bJust_Switched = true;
				Cams[ActiveCam].m_cvecCamFixedModeVector = m_vecFixedModeVector;
				Cams[ActiveCam].CamTargetEntity = pTargetEntity;
				Cams[ActiveCam].m_cvecCamFixedModeSource = m_vecFixedModeSource;
				Cams[ActiveCam].m_cvecCamFixedModeUpOffSet = m_vecFixedModeUpOffSet;
				Cams[ActiveCam].m_bCamLookingAtVector = m_bLookingAtVector;
				Cams[ActiveCam].m_vecLastAboveWaterCamPosition = Cams[(ActiveCam+1)%2].m_vecLastAboveWaterCamPosition;
				CarZoomValueSmooth = CarZoomValue;
				m_fPedZoomValueSmooth = m_fPedZoomValue;
				m_uiTransitionState = 0;
				m_vecDoingSpecialInterPolation = false;
				m_bStartInterScript = false;
				Cams[ActiveCam].ResetStatics = true;

				pTargetEntity->RegisterReference(&pTargetEntity);
				Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
			}else if(!m_bWaitForInterpolToFinish){
				StartTransition(ReqMode);
				pTargetEntity->RegisterReference(&pTargetEntity);
				Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
			}
		}else if(m_uiTransitionState != 0 && ReqMode != Cams[ActiveCam].Mode){
			bool startTransition = true;

			if(ReqMode == CCam::MODE_FIGHT_CAM || Cams[ActiveCam].Mode == CCam::MODE_FIGHT_CAM)
				startTransition = false;
			if(ReqMode == CCam::MODE_FOLLOWPED && Cams[ActiveCam].Mode == CCam::MODE_FIGHT_CAM)
				startTransition = false;

			if(!m_bWaitForInterpolToFinish && m_bLookingAtPlayer && m_uiTransitionState != 0){
				CVector playerDist;
				playerDist.x = FindPlayerPed()->GetPosition().x - GetPosition().x;
				playerDist.y = FindPlayerPed()->GetPosition().y - GetPosition().y;
				playerDist.z = FindPlayerPed()->GetPosition().z - GetPosition().z;
				// if player is too far away, keep interpolating and don't transition
				if(pTargetEntity && pTargetEntity->IsPed()){
					if(playerDist.Magnitude() > 17.5f &&
					   (ReqMode == CCam::MODE_SYPHON || ReqMode == CCam::MODE_SYPHON_CRIM_IN_FRONT))
						m_bWaitForInterpolToFinish = true;
				}
			}
			if(m_bWaitForInterpolToFinish)
				startTransition = false;

			if(startTransition){
				StartTransitionWhenNotFinishedInter(ReqMode);
				pTargetEntity->RegisterReference(&pTargetEntity);
				Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
			}
		}else if(ReqMode == CCam::MODE_FIXED && pTargetEntity != Cams[ActiveCam].CamTargetEntity && m_bPlayerIsInGarage){
			if(m_uiTransitionState != 0)
				StartTransitionWhenNotFinishedInter(ReqMode);
			else
				StartTransition(ReqMode);
			pTargetEntity->RegisterReference(&pTargetEntity);
			Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
		}
	}else{
		// not following player
		bool useWeaponMode = false;
		bool jumpCutTo1stPrs = false;
		if(m_bEnable1rstPersonCamCntrlsScript || m_bAllow1rstPersonWeaponsCamera){
			if(ReqMode == CCam::MODE_1STPERSON){
				if(Cams[ActiveCam].Mode != ReqMode)
					jumpCutTo1stPrs = true;
			}else if((PlayerWeaponMode.Mode == CCam::MODE_SNIPER || PlayerWeaponMode.Mode == CCam::MODE_1STPERSON || PlayerWeaponMode.Mode == CCam::MODE_ROCKETLAUNCHER) &&
			         CPad::GetPad(0)->GetTarget() && m_bAllow1rstPersonWeaponsCamera){
				useWeaponMode = true;
				jumpCutTo1stPrs = true;
			}else if(Cams[ActiveCam].Mode != m_iModeToGoTo){
				m_bStartInterScript = true;
				m_iTypeOfSwitch = JUMP_CUT;
				CPad::GetPad(0)->DisablePlayerControls &= ~PLAYERCONTROL_CAMERA;
			}
		}

		if(m_uiTransitionState == 0 && m_bStartInterScript && m_iTypeOfSwitch == INTERPOLATION){
			ReqMode = m_iModeToGoTo;
			StartTransition(ReqMode);
			pTargetEntity->RegisterReference(&pTargetEntity);
			Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
		}else if(m_uiTransitionState != 0 && m_bStartInterScript && m_iTypeOfSwitch == INTERPOLATION){
			ReqMode = m_iModeToGoTo;
			StartTransitionWhenNotFinishedInter(ReqMode);
			pTargetEntity->RegisterReference(&pTargetEntity);
			Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
		}else if(m_bStartInterScript && m_iTypeOfSwitch == JUMP_CUT || jumpCutTo1stPrs){
			m_uiTransitionState = 0;
			m_vecDoingSpecialInterPolation = false;
			if(m_bEnable1rstPersonCamCntrlsScript && ReqMode == CCam::MODE_1STPERSON)
				Cams[ActiveCam].Mode = ReqMode;
			else if(useWeaponMode)
				Cams[ActiveCam].Mode = PlayerWeaponMode.Mode;
			else
				Cams[ActiveCam].Mode = m_iModeToGoTo;
			m_bJust_Switched = true;
			Cams[ActiveCam].ResetStatics = true;
			Cams[ActiveCam].m_cvecCamFixedModeVector = m_vecFixedModeVector;
			Cams[ActiveCam].CamTargetEntity = pTargetEntity;
			Cams[ActiveCam].m_cvecCamFixedModeSource = m_vecFixedModeSource;
			Cams[ActiveCam].m_cvecCamFixedModeUpOffSet = m_vecFixedModeUpOffSet;
			Cams[ActiveCam].m_bCamLookingAtVector = m_bLookingAtVector;
			Cams[ActiveCam].m_vecLastAboveWaterCamPosition = Cams[(ActiveCam+1)%2].m_vecLastAboveWaterCamPosition;
			m_bJust_Switched = true;
			pTargetEntity->RegisterReference(&pTargetEntity);
			Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
			CarZoomValueSmooth = CarZoomValue;
			m_fPedZoomValueSmooth = m_fPedZoomValue;
		}
	}

	m_bStartInterScript = false;

	if(Cams[ActiveCam].CamTargetEntity == nil)
		Cams[ActiveCam].CamTargetEntity = pTargetEntity;

	// Ped visibility
	if((Cams[ActiveCam].Mode == CCam::MODE_1STPERSON ||
	    Cams[ActiveCam].Mode == CCam::MODE_SNIPER ||
	    Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON ||
	    Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER ||
	    Cams[ActiveCam].Mode == CCam::MODE_HELICANNON_1STPERSON ||
	    Cams[ActiveCam].Mode == CCam::MODE_CAMERA) && pTargetEntity->IsPed() ||
	   Cams[ActiveCam].Mode == CCam::MODE_FLYBY)
		FindPlayerPed()->bIsVisible = false;
	else
		FindPlayerPed()->bIsVisible = true;

	bool switchedFromObbe = false;
	if(!canUseObbeCam && WhoIsInControlOfTheCamera == CAMCONTROL_OBBE){
		RestoreWithJumpCut();
		switchedFromObbe = true;
		SetCameraDirectlyBehindForFollowPed_CamOnAString();
	}

	if(PrevMode != Cams[ActiveCam].Mode || switchedFromObbe ||
	   Cams[ActiveCam].Mode == CCam::MODE_FOLLOWPED || Cams[ActiveCam].Mode == CCam::MODE_CAM_ON_A_STRING)
		if(CPad::GetPad(0)->CycleCameraModeJustDown() &&
		   !Replay_IsPlayingBack() && // rouz edit (ChatGPT)
		   (m_bLookingAtPlayer || WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) &&
		   !m_WideScreenOn &&
		   (WhoIsInControlOfTheCamera != CAMCONTROL_OBBE || bSwitchedToObbeCam))
			DMAudio_PlayFrontEndSound(SOUND_HUD, 0);
}

// What a mess!
void
CCamera::UpdateTargetEntity(void)
{
	bool enteringCar = false;
	bool obbeCam = false;

	m_bPlayerWasOnBike = false;
	if(pTargetEntity && pTargetEntity->IsVehicle() && ((CVehicle*)pTargetEntity)->IsBike())
		m_bPlayerWasOnBike = true;

	if(WhoIsInControlOfTheCamera == CAMCONTROL_OBBE){
		obbeCam = true;
		if(m_iModeObbeCamIsInForCar == OBBE_COPCAR_WHEEL || m_iModeObbeCamIsInForCar == OBBE_COPCAR){
			if(FindPlayerPed()->GetPedState() != PED_ARRESTED)
				obbeCam = false;
			if(FindPlayerVehicle() == nil)
				pTargetEntity = FindPlayerPed();
		}
	}

	if((m_bLookingAtPlayer || obbeCam) && m_uiTransitionState == 0 ||
	   pTargetEntity == nil ||
	   m_bTargetJustBeenOnTrain){
		if(FindPlayerVehicle())
			pTargetEntity = FindPlayerVehicle();
		else{
			pTargetEntity = FindPlayerPed();
			// this keeps the camera on the player while entering cars
			if(PLAYER->GetPedState() == PED_ENTER_CAR ||
			   PLAYER->GetPedState() == PED_CARJACK ||
			   PLAYER->GetPedState() == PED_OPEN_DOOR)
				enteringCar = true;

			if(!enteringCar)
				if(Cams[ActiveCam].CamTargetEntity != pTargetEntity)
					Cams[ActiveCam].CamTargetEntity = pTargetEntity;
		}

		bool cantOpen = true;
		if(PLAYER){
			if(PLAYER->m_pMyVehicle){
				if(FindPlayerPed()->m_pMyVehicle->CanPedOpenLocks(PLAYER))
					cantOpen = false;
			}else if(FindPlayerPed()->m_carInObjective &&
			         (FindPlayerPed()->GetPedState() == PED_ENTER_CAR ||
			          FindPlayerPed()->GetPedState() == PED_CARJACK ||
			          FindPlayerPed()->GetPedState() == PED_OPEN_DOOR)){
				if(FindPlayerPed()->m_carInObjective->CanPedOpenLocks(FindPlayerPed()))
					cantOpen = false;
			}
		}

		if(PLAYER->GetPedState() == PED_ENTER_CAR && !cantOpen){
			if(!enteringCar && CarZoomIndicator != CAM_ZOOM_1STPRS){
				pTargetEntity = PLAYER->m_pMyVehicle;
				if(PLAYER->m_pMyVehicle == nil)
					pTargetEntity = PLAYER;
			}
		}

		if((PLAYER->GetPedState() == PED_CARJACK || PLAYER->GetPedState() == PED_OPEN_DOOR) && !cantOpen){
			if(!enteringCar && CarZoomIndicator != CAM_ZOOM_1STPRS)
				pTargetEntity = PLAYER->m_pMyVehicle;
			if(PLAYER->m_pMyVehicle == nil)
				pTargetEntity = PLAYER;
		}

		if(PLAYER->GetPedState() == PED_EXIT_CAR)
			pTargetEntity = FindPlayerPed();
		if(PLAYER->GetPedState() == PED_DRAG_FROM_CAR)
			pTargetEntity = FindPlayerPed();
		if(pTargetEntity->IsVehicle() && CarZoomIndicator == CAM_ZOOM_1STPRS && FindPlayerPed()->GetPedState() == PED_ARRESTED)
			pTargetEntity = FindPlayerPed();
	}
}

const float SOUND_DIST = 20.0f;

void
CCamera::UpdateSoundDistances(void)
{
	CVector center, end;
	CEntity *entity;
	CColPoint colPoint;
	float f;
	int n;

	if((Cams[ActiveCam].Mode == CCam::MODE_1STPERSON ||
	    Cams[ActiveCam].Mode == CCam::MODE_SNIPER ||
	    Cams[ActiveCam].Mode == CCam::MODE_SNIPER_RUNABOUT ||
	    Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
	    Cams[ActiveCam].Mode == CCam::MODE_1STPERSON_RUNABOUT ||
	    Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
	    Cams[ActiveCam].Mode == CCam::MODE_FIGHT_CAM_RUNABOUT ||
	    Cams[ActiveCam].Mode == CCam::MODE_HELICANNON_1STPERSON ||
	    Cams[ActiveCam].Mode == CCam::MODE_CAMERA ||
	    Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON ||
	    Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER) &&
	   pTargetEntity->IsPed())
		center = GetPosition() + 0.5f*GetForward();
	else
		center = GetPosition() + 5.0f*GetForward();

	// check up
	n = (*Timer_GetFrameCounter()) % 12;
	if(n == 0){
		SoundDistUpAsReadOld = SoundDistUpAsRead;
		if(World_ProcessVerticalLine(center, center.z+SOUND_DIST, colPoint, entity, true, false, false, false, true, false, nil))
			SoundDistUpAsRead = colPoint.point.z - center.z;
		else
			SoundDistUpAsRead = SOUND_DIST;
	}
	f = (n + 1) / 6.0f;
	SoundDistUp = (1.0f-f)*SoundDistUpAsReadOld + f*SoundDistUpAsRead;
}

void
CCamera::InitialiseCameraForDebugMode(void)
{
	if(FindPlayerVehicle())
		Cams[2].Source = FindPlayerVehicle()->GetPosition();
	else if(FindPlayerPed())
		Cams[2].Source = FindPlayerPed()->GetPosition();
	Cams[2].Alpha = 0.0f;
	Cams[2].Beta = 0.0f;
	Cams[2].Mode = CCam::MODE_DEBUG;
}

void
CCamera::CamShake(float strength, float x, float y, float z)
{
	CVector Dist = Cams[ActiveCam].Source - CVector(x, y, z);
	// a bit complicated...
	// Delegate the multiplier of the distance and the test for the shake to the C implementation
	float mult = Camera_ShakeDistanceMultiplier(Dist.x, Dist.y, Dist.z);

	strength = mult*strength;
	if(Camera_ShakeReplaces(mult, m_fCamShakeForce, (*Timer_GetTimeInMilliseconds()) - m_uiCamShakeStart, strength)){
		m_fCamShakeForce = strength;
		m_uiCamShakeStart = (*Timer_GetTimeInMilliseconds());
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
CCamera::AvoidTheGeometry(const CVector &Source, const CVector &TargetPos, CVector &NewSource, float FOV)
{
	CVector vDist = TargetPos - Source;
	m_vecClearGeometryVec = CVector(0.0f, 0.0f, 0.0f);
	// Delegate the direction to the target to the C implementation
	float fDist;
	CVector frontXYZ;
	Camera_AvoidFront(vDist.x, vDist.y, vDist.z, GetForward().x, GetForward().y, &frontXYZ, &fDist);
	CVector Front(frontXYZ.x, frontXYZ.y, frontXYZ.z);
	NewSource = TargetPos - Front*fDist;
	Front.Normalise();

	// Clip camera source
	CColPoint point;
	CEntity *entity = nil;
	World_pIgnoreEntity = pTargetEntity;
	if(World_ProcessLineOfSight(TargetPos, NewSource, point, entity, true, false, false, true, false, false, true)){
		CVector ClipPoint1 = CollisionVector_ToNative(point.point);
		NewSource = CollisionVector_ToNative(point.point);
		if(!bAvoidTest1){
			if(World_ProcessLineOfSight(NewSource, TargetPos, point, entity, false, true, true, true, false, false, true)){
				if((NewSource - CollisionVector_ToNative(point.point)).Magnitude() < RwCameraGetNearClipPlane(Scene.camera))
					NewSource = CollisionVector_ToNative(point.point);
				else if((NewSource - ClipPoint1).Magnitude() < RwCameraGetNearClipPlane(Scene.camera))
					NewSource = ClipPoint1;
			}
		}
	}
	World_pIgnoreEntity = nil;


	vDist = TargetPos - NewSource;
	fDist = vDist.Magnitude();
	if(FindPlayerPed())
		if(fDist - fRangePlayerRadius < RwCameraGetNearClipPlane(Scene.camera))
			RwCameraSetNearClipPlane(Scene.camera, Max(fDist - fRangePlayerRadius, fCloseNearClipLimit));


	static float fClearGeomAmount;
	static float fClearGeomAmountSpeed;
	float Near = RwCameraGetNearClipPlane(Scene.camera);
	// Delegate the width of the view plane to the C implementation
	float ViewPlaneWidth = Camera_AvoidViewPlaneWidth(FOV, Draw_CalculateAspectRatio(), fAvoidTweakFOV);
	CVector Center = NewSource + Front*Near;
	float fClearGeomTarget = 0.0f;
	if(World_TestSphereAgainstWorld(Center, ViewPlaneWidth, nil, true, false, false, true, false, true)){
		CVector CamToCol = CollisionVector_ToNative(gaTempSphereColPoints[0].point) - NewSource;
		float FrontDist = DotProduct(CamToCol, Front);
		CVector CenterToCol = CollisionVector_ToNative(gaTempSphereColPoints[0].point) - Center;
		// Delegate the choice of the near clip plane to the C implementation
		{
			float currentNear = RwCameraGetNearClipPlane(Scene.camera);
			float newNear = Camera_AvoidNearClip(FrontDist, fCloseNearClipLimit, DEFAULT_NEAR, currentNear);
			if(newNear != currentNear || FrontDist < fCloseNearClipLimit)
				RwCameraSetNearClipPlane(Scene.camera, newNear);
		}

		float ColDepth = ViewPlaneWidth - CenterToCol.Magnitude();	// amount of radius in collision
		CenterToCol.Normalise();
		CVector Normal = CollisionVector_ToNative(gaTempSphereColPoints[0].normal);
		Normal.Normalise();
		if(-DotProduct(CenterToCol, Normal) < 0.0f)
			Normal = -Normal;	// always push away from col surface
		float DistToMove = DotProduct(-ColDepth*CenterToCol, Normal);
		m_vecClearGeometryVec = DistToMove*Normal;	// move source so this point is out of collision

		if(pTargetEntity && pTargetEntity->IsPed() && RwCameraGetNearClipPlane(Scene.camera) < 2.0f*fCloseNearClipLimit){
			float TargetNormalDir = DotProduct(Normal, pTargetEntity->GetForward());
			// Delegate the timer to the C implementation: it counts up when the target looks towards the collision and down when it looks away
			m_fAvoidTheGeometryProbsTimer = Camera_GeomProbsTimer(m_fAvoidTheGeometryProbsTimer, TargetNormalDir, (*Timer_GetTimeStep()));

			if(m_nAvoidTheGeometryProbsDirn == 0){
				if(CrossProduct(pTargetEntity->GetPosition() - NewSource, Normal).z > 0.0f)
					m_nAvoidTheGeometryProbsDirn = -1;
				else
					m_nAvoidTheGeometryProbsDirn = 1;
			}
		}

		fClearGeomTarget = 1.0f;
	}

	m_fAvoidTheGeometryProbsTimer *= Pow(fAvoidProbTimerDamp, (*Timer_GetTimeStep()));
	WellBufferMe(fClearGeomTarget, &fClearGeomAmount, &fClearGeomAmountSpeed, 0.2f, 0.05f, false);
	m_vecClearGeometryVec *= fClearGeomAmount;
	m_bMoveCamToAvoidGeom = true;
}

void
CCamera::GetArrPosForVehicleType(int apperance, int &index)
{
	// Delegate to the C implementation
	CameraMath_GetArrPosForVehicleType(apperance, &index);
}

void
CCamera::GetScreenRect(CRect &rect)
{
	rect.left = 0.0f;
	rect.right = SCREEN_WIDTH;
	if(m_WideScreenOn
#ifdef CUTSCENE_BORDERS_SWITCH
		&& CMenuManager::m_PrefsCutsceneBorders
#endif
		){
		float borderSize = (SCREEN_HEIGHT / 2) * (m_ScreenReductionPercentage / 100.f);
		rect.top = borderSize - SCREEN_SCALE_Y(22.f);
		rect.bottom = SCREEN_HEIGHT - borderSize - SCREEN_SCALE_Y(14.f);
	}else{
		rect.top = 0.0f;
		rect.bottom = SCREEN_HEIGHT;
	}
}


void
CCamera::TakeControl(CEntity *target, int16 mode, int16 typeOfSwitch, int32 controller)
{
	bool doSwitch = true;
	if(controller == CAMCONTROL_OBBE && WhoIsInControlOfTheCamera == CAMCONTROL_SCRIPT)
		doSwitch = false;
	if(doSwitch){
		WhoIsInControlOfTheCamera = controller;
		if(target){
			if(mode == CCam::MODE_NONE){
				// Why are we checking the old entity?
				if(pTargetEntity->IsPed())
					mode = CCam::MODE_FOLLOWPED;
				else if(pTargetEntity->IsVehicle())
					mode = CCam::MODE_CAM_ON_A_STRING;
			}
		}else if(FindPlayerVehicle())
			target = FindPlayerVehicle();
		else
			target = PLAYER;

		m_bLookingAtVector = false;
		pTargetEntity = target;
		m_iModeToGoTo = mode;
		m_iTypeOfSwitch = typeOfSwitch;
		m_bLookingAtPlayer = false;
		m_bStartInterScript = true;
	}
}

void
CCamera::TakeControlNoEntity(const CVector &position, int16 typeOfSwitch, int32 controller)
{
	bool doSwitch = true;
	if(controller == CAMCONTROL_OBBE && WhoIsInControlOfTheCamera == CAMCONTROL_SCRIPT)
		doSwitch = false;
	if(doSwitch){
		WhoIsInControlOfTheCamera = controller;
		m_bLookingAtVector = true;
		m_bLookingAtPlayer = false;
		m_iModeToGoTo = CCam::MODE_FIXED;
		m_vecFixedModeVector = position;
		m_iTypeOfSwitch = typeOfSwitch;
		m_bStartInterScript = true;
	}
}

void
CCamera::TakeControlWithSpline(int16 typeOfSwitch)
{
	m_iModeToGoTo = CCam::MODE_FLYBY;
	m_bLookingAtPlayer = false;
	m_bLookingAtVector = false;
	m_bcutsceneFinished = false;
	m_iTypeOfSwitch = typeOfSwitch;
	m_bStartInterScript = true;
};

void
CCamera::Restore(void)
{
	m_bLookingAtPlayer = true;
	m_bLookingAtVector = false;
	m_iTypeOfSwitch = INTERPOLATION;
	m_bUseNearClipScript = false;
	m_iModeObbeCamIsInForCar = OBBE_INVALID;
	m_fPositionAlongSpline = 0.0;
	m_bStartingSpline = false;
	m_bScriptParametersSetForInterPol = false;
	WhoIsInControlOfTheCamera = CAMCONTROL_GAME;

	if(FindPlayerVehicle()){
		m_iModeToGoTo = CCam::MODE_CAM_ON_A_STRING;
		pTargetEntity = FindPlayerVehicle();
	}else{
		m_iModeToGoTo = CCam::MODE_FOLLOWPED;
		pTargetEntity = PLAYER;
	}

	if(PLAYER->GetPedState() == PED_ENTER_CAR ||
	   PLAYER->GetPedState() == PED_CARJACK ||
	   PLAYER->GetPedState() == PED_OPEN_DOOR){
		m_iModeToGoTo = CCam::MODE_CAM_ON_A_STRING;
		pTargetEntity = PLAYER->m_pSeekTarget;
	}
	if(PLAYER->GetPedState() == PED_EXIT_CAR){
		m_iModeToGoTo = CCam::MODE_FOLLOWPED;
		pTargetEntity = PLAYER;
	}

	m_bEnable1rstPersonCamCntrlsScript = false;
	m_bAllow1rstPersonWeaponsCamera = false;
	m_bUseScriptZoomValuePed = false;
	m_bUseScriptZoomValueCar = false;
	m_bStartInterScript = true;
	m_bCameraJustRestored = true;
	m_fAvoidTheGeometryProbsTimer = 0.0f;
}

void
CCamera::RestoreWithJumpCut(void)
{
	m_bRestoreByJumpCut = true;
	m_bLookingAtPlayer = true;
	m_bLookingAtVector = false;
	m_iTypeOfSwitch = JUMP_CUT;
	m_bUseNearClipScript = false;
	m_iModeObbeCamIsInForCar = OBBE_INVALID;
	m_fPositionAlongSpline = 0.0;
	m_bStartingSpline = false;
	m_bScriptParametersSetForInterPol = false;
	WhoIsInControlOfTheCamera = CAMCONTROL_GAME;
	m_bCameraJustRestored = true;
	m_bEnable1rstPersonCamCntrlsScript = false;
	m_bAllow1rstPersonWeaponsCamera = false;

	if(FindPlayerVehicle()){
		m_iModeToGoTo = CCam::MODE_CAM_ON_A_STRING;
		pTargetEntity = FindPlayerVehicle();
	}else{
		m_iModeToGoTo = CCam::MODE_FOLLOWPED;
		pTargetEntity = PLAYER;
	}

	if(PLAYER->GetPedState() == PED_ENTER_CAR ||
	   PLAYER->GetPedState() == PED_CARJACK ||
	   PLAYER->GetPedState() == PED_OPEN_DOOR){
		m_iModeToGoTo = CCam::MODE_CAM_ON_A_STRING;
		pTargetEntity = PLAYER->m_pSeekTarget;
	}
	if(PLAYER->GetPedState() == PED_EXIT_CAR){
		m_iModeToGoTo = CCam::MODE_FOLLOWPED;
		pTargetEntity = PLAYER;
	}

	m_bUseScriptZoomValuePed = false;
	m_bUseScriptZoomValueCar = false;
}

void
CCamera::SetCamPositionForFixedMode(const CVector &Source, const CVector &UpOffSet)
{
	m_vecFixedModeSource = Source;
	m_vecFixedModeUpOffSet = UpOffSet;
	m_bGarageFixedCamPositionSet = false;
}


void
CCamera::StartTransition(int16 newMode)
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

	m_bItsOkToLookJustAtThePlayer = false;
	m_fFractionInterToStopMoving = 0.25f;
	m_fFractionInterToStopCatchUp = 0.75f;

	if(Cams[ActiveCam].Mode == CCam::MODE_SYPHON_CRIM_IN_FRONT ||
	   Cams[ActiveCam].Mode == CCam::MODE_FOLLOWPED ||
	   Cams[ActiveCam].Mode == CCam::MODE_SYPHON ||
	   Cams[ActiveCam].Mode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON){
		if(newMode == CCam::MODE_SYPHON_CRIM_IN_FRONT ||
		   newMode == CCam::MODE_FOLLOWPED ||
		   newMode == CCam::MODE_SYPHON ||
		   newMode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON)
			switchPedMode = true;
		if(newMode == CCam::MODE_CAM_ON_A_STRING)
			switchPedToCar = true;
	}

	if(Cams[ActiveCam].Mode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON)
		switchFromFixedSyphon = true;
	if(Cams[ActiveCam].Mode == CCam::MODE_CAM_ON_A_STRING && newMode == CCam::MODE_FOLLOWPED && m_bPlayerWasOnBike)
		switchBikeToPed = true;
	if(Cams[ActiveCam].Mode == CCam::MODE_SYPHON_CRIM_IN_FRONT && newMode == CCam::MODE_SYPHON)
		switchSyphonMode = true;
	if(Cams[ActiveCam].Mode == CCam::MODE_FIGHT_CAM && newMode == CCam::MODE_FOLLOWPED)
		switchFromFight = true;
	if(Cams[ActiveCam].Mode == CCam::MODE_FIXED)
		switchFromFixed = true;

	m_bUseTransitionBeta = false;

	if((Cams[ActiveCam].Mode == CCam::MODE_SNIPER ||
	    Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER ||
	    Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON ||
	    Cams[ActiveCam].Mode == CCam::MODE_SNIPER_RUNABOUT ||
	    Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
	    Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
	    Cams[ActiveCam].Mode == CCam::MODE_FIGHT_CAM_RUNABOUT ||
	    Cams[ActiveCam].Mode == CCam::MODE_HELICANNON_1STPERSON ||
	    Cams[ActiveCam].Mode == CCam::MODE_CAMERA ||
	    Cams[ActiveCam].Mode == CCam::MODE_1STPERSON_RUNABOUT) &&
	   pTargetEntity->IsPed()){
		float angle = General_GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y) - HALFPI;
		((CPed*)pTargetEntity)->m_fRotationCur = angle;
		((CPed*)pTargetEntity)->m_fRotationDest = angle;
	}

	Cams[ActiveCam].m_cvecCamFixedModeVector = m_vecFixedModeVector;
	Cams[ActiveCam].CamTargetEntity = pTargetEntity;
	Cams[ActiveCam].m_cvecCamFixedModeSource = m_vecFixedModeSource;
	Cams[ActiveCam].m_cvecCamFixedModeUpOffSet = m_vecFixedModeUpOffSet;
	Cams[ActiveCam].m_bCamLookingAtVector = m_bLookingAtVector;

	if(newMode == CCam::MODE_SNIPER ||
	   newMode == CCam::MODE_ROCKETLAUNCHER ||
	   newMode == CCam::MODE_M16_1STPERSON ||
	   newMode == CCam::MODE_SNIPER_RUNABOUT ||
	   newMode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
	   newMode == CCam::MODE_1STPERSON_RUNABOUT ||
	   newMode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
	   newMode == CCam::MODE_FIGHT_CAM_RUNABOUT ||
	   newMode == CCam::MODE_HELICANNON_1STPERSON ||
	   newMode == CCam::MODE_CAMERA)
		Cams[ActiveCam].Alpha = 0.0f;

	switch(Cams[ActiveCam].Mode)
	case CCam::MODE_SNIPER_RUNABOUT:
	case CCam::MODE_ROCKETLAUNCHER_RUNABOUT:
	case CCam::MODE_1STPERSON_RUNABOUT:
	case CCam::MODE_M16_1STPERSON_RUNABOUT:
	case CCam::MODE_FIGHT_CAM_RUNABOUT:
	case CCam::MODE_CAMERA:
		if(newMode == CCam::MODE_CAM_ON_A_STRING || newMode == CCam::MODE_BEHINDBOAT)
			switch1stPersonToVehicle = true;

	switch(newMode){
	case CCam::MODE_BEHINDCAR:
		Cams[ActiveCam].BetaSpeed = 0.0f;
		break;

	case CCam::MODE_BEHINDBOAT:
		Cams[ActiveCam].BetaSpeed = 0.0f;
		break;

	case CCam::MODE_FOLLOWPED:
		// Getting out of vehicle normally
		betaOffset = DEGTORAD(55.0f);
		if(m_bJustCameOutOfGarage){
			m_bUseTransitionBeta = true;
			if(Cams[ActiveCam].Front.x != 0.0f || Cams[ActiveCam].Front.y != 0.0f)
				Cams[ActiveCam].m_fTransitionBeta = General_GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y) + PI;
			else
				Cams[ActiveCam].m_fTransitionBeta = 0.0f;
		}
		if(m_bTargetJustCameOffTrain)
			m_bCamDirectlyInFront = true;
		if(Cams[ActiveCam].Mode != CCam::MODE_CAM_ON_A_STRING)
			break;
		m_bUseTransitionBeta = true;
		vehicleVertical = false;
		if(((CPed*)pTargetEntity)->m_carInObjective &&
		   ((CPed*)pTargetEntity)->m_carInObjective->GetForward().x == 0.0f &&
		   ((CPed*)pTargetEntity)->m_carInObjective->GetForward().y == 0.0f)
			vehicleVertical = true;
		if(vehicleVertical){
			Cams[ActiveCam].m_fTransitionBeta = 0.0f;
			break;
		}
		camBeta = General_GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y);
		if(((CPed*)pTargetEntity)->m_carInObjective)
			targetBeta = General_GetATanOfXY(((CPed*)pTargetEntity)->m_carInObjective->GetForward().x, ((CPed*)pTargetEntity)->m_carInObjective->GetForward().y);
		else
			targetBeta = camBeta;
		deltaBeta = targetBeta - camBeta;
		// Delegate the wrap of the angle to the C implementation
		CameraMath_MakeAngleLessThan180(&deltaBeta);
		deltaBeta = Abs(deltaBeta);

		door = FindPlayerPed()->m_vehDoor;
		if(deltaBeta > HALFPI){
			if(((CPed*)pTargetEntity)->m_carInObjective){
				if(((CPed*)pTargetEntity)->m_carInObjective->IsUpsideDown()){
					if(door == CAR_DOOR_LF || door == CAR_DOOR_LR)
						betaOffset = -DEGTORAD(95.0f);
				}else{
					if(door == CAR_DOOR_RF || door == CAR_DOOR_RR)
						betaOffset = -DEGTORAD(95.0f);
				}
			}
			Cams[ActiveCam].m_fTransitionBeta = targetBeta + betaOffset;
		}else{
			if(((CPed*)pTargetEntity)->m_carInObjective){
				if(((CPed*)pTargetEntity)->m_carInObjective->IsUpsideDown()){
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
			Cams[ActiveCam].m_fTransitionBeta = camBeta + PI;//targetBeta + betaOffset + PI;	// rouz edit
		}
		break;

	case CCam::MODE_SNIPER:
	case CCam::MODE_ROCKETLAUNCHER:
	case CCam::MODE_M16_1STPERSON:
	case CCam::MODE_SNIPER_RUNABOUT:
	case CCam::MODE_ROCKETLAUNCHER_RUNABOUT:
	case CCam::MODE_1STPERSON_RUNABOUT:
	case CCam::MODE_M16_1STPERSON_RUNABOUT:
	case CCam::MODE_FIGHT_CAM_RUNABOUT:
	case CCam::MODE_HELICANNON_1STPERSON:
	case CCam::MODE_CAMERA:
		if(FindPlayerVehicle())
			Cams[ActiveCam].Beta = Atan2(FindPlayerVehicle()->GetForward().x, FindPlayerVehicle()->GetForward().y);
		else
			Cams[ActiveCam].Beta = Atan2(PLAYER->GetForward().x, PLAYER->GetForward().y);
		break;

	case CCam::MODE_SYPHON:
		Cams[ActiveCam].Alpha = 0.0f;
		Cams[ActiveCam].AlphaSpeed = 0.0f;
		break;

	case CCam::MODE_CAM_ON_A_STRING:
		// Get into vehicle
		betaOffset = DEGTORAD(57.0f);
		if(!m_bLookingAtPlayer || m_bJustCameOutOfGarage)
			break;
		m_bUseTransitionBeta = true;
		Cams[ActiveCam].m_fTransitionBeta = General_GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y);
		break;

	case CCam::MODE_PED_DEAD_BABY:
		Cams[ActiveCam].Alpha = DEGTORAD(15.0f);
		break;

	case CCam::MODE_FIGHT_CAM:
		Cams[ActiveCam].Beta = 0.0f;
		Cams[ActiveCam].BetaSpeed = 0.0f;
		Cams[ActiveCam].Alpha = 0.0f;
		Cams[ActiveCam].AlphaSpeed = 0.0f;
		break;
	}

	Cams[ActiveCam].Init();
	Cams[ActiveCam].Mode = newMode;

	m_uiTransitionDuration = 1350;
	if(switchSyphonMode)
		m_uiTransitionDuration = 1800;
	else if(switchFromFight)
		m_uiTransitionDuration = 750;
	else if(switchPedToCar){
		m_fFractionInterToStopMoving = 0.1f;
		m_fFractionInterToStopCatchUp = 0.9f;
		m_uiTransitionDuration = 750;
	}else if(switchFromFixedSyphon){
		m_fFractionInterToStopMoving = 0.0f;
		m_fFractionInterToStopCatchUp = 1.0f;
		m_uiTransitionDuration = 600;
	}else if(switchFromFixed){
		m_fFractionInterToStopMoving = 0.05f;
		m_fFractionInterToStopCatchUp = 0.95f;
	}else if(switchBikeToPed){
		m_uiTransitionDuration = 800;
	}else if(switch1stPersonToVehicle){
		m_fFractionInterToStopMoving = 0.0f;
		m_fFractionInterToStopCatchUp = 1.0f;
		m_uiTransitionDuration = 1;
	}else if(switchPedMode){
		m_fFractionInterToStopMoving = 0.5f;
		m_fFractionInterToStopCatchUp = 0.5f;
		m_uiTransitionDuration = 350;
	}else
		m_uiTransitionDuration = 1350;	// already set above
	m_uiTransitionState = 1;
	m_uiTimeTransitionStart = (*Timer_GetTimeInMilliseconds());
	m_uiTransitionJUSTStarted = 1;
	if(m_vecDoingSpecialInterPolation){
		m_cvecStartingSourceForInterPol = SourceDuringInter;
		m_cvecStartingTargetForInterPol = TargetDuringInter;
		m_cvecStartingUpForInterPol = UpDuringInter;
		m_fStartingAlphaForInterPol = m_fAlphaDuringInterPol;
		m_fStartingBetaForInterPol = m_fBetaDuringInterPol;
	}else{
		m_cvecStartingSourceForInterPol = Cams[ActiveCam].Source;
		m_cvecStartingTargetForInterPol = Cams[ActiveCam].m_cvecTargetCoorsForFudgeInter;
		m_cvecStartingUpForInterPol = Cams[ActiveCam].Up;
		m_fStartingAlphaForInterPol = Cams[ActiveCam].m_fTrueAlpha;
		m_fStartingBetaForInterPol = Cams[ActiveCam].m_fTrueBeta;
	}
	Cams[ActiveCam].m_bCamLookingAtVector = m_bLookingAtVector;
	Cams[ActiveCam].m_cvecCamFixedModeVector = m_vecFixedModeVector;
	Cams[ActiveCam].m_cvecCamFixedModeSource = m_vecFixedModeSource;
	Cams[ActiveCam].m_cvecCamFixedModeUpOffSet = m_vecFixedModeUpOffSet;
	Cams[ActiveCam].Mode = newMode;	// already done above
	Cams[ActiveCam].CamTargetEntity = pTargetEntity;
	m_uiTransitionState = 1;	// these three already done above
	m_uiTimeTransitionStart = (*Timer_GetTimeInMilliseconds());
	m_uiTransitionJUSTStarted = 1;
	m_fStartingFOVForInterPol = Cams[ActiveCam].FOV;
	m_cvecSourceSpeedAtStartInter = Cams[ActiveCam].m_cvecSourceSpeedOverOneFrame;
	m_cvecTargetSpeedAtStartInter = Cams[ActiveCam].m_cvecTargetSpeedOverOneFrame;
	m_cvecUpSpeedAtStartInter = Cams[ActiveCam].m_cvecUpOverOneFrame;
	m_fAlphaSpeedAtStartInter = Cams[ActiveCam].m_fAlphaSpeedOverOneFrame;
	m_fBetaSpeedAtStartInter = Cams[ActiveCam].m_fBetaSpeedOverOneFrame;
	m_fFOVSpeedAtStartInter = Cams[ActiveCam].m_fFovSpeedOverOneFrame;
	Cams[ActiveCam].ResetStatics = true;
	if(m_bLookingAtPlayer){
		if(switchPedMode)
			m_uiTransitionDurationTargetCoors = 350;
		else
			m_uiTransitionDurationTargetCoors = 600;
		m_fFractionInterToStopMovingTarget = 0.0f;
		m_fFractionInterToStopCatchUpTarget = 1.0f;
	}else{
		if(m_bScriptParametersSetForInterPol){
			m_fFractionInterToStopMoving = m_fScriptPercentageInterToStopMoving;
			m_fFractionInterToStopCatchUp = m_fScriptPercentageInterToCatchUp;
			m_uiTransitionDuration = m_fScriptTimeForInterPolation;
		}
		m_uiTransitionDurationTargetCoors = m_uiTransitionDuration;
		m_fFractionInterToStopMovingTarget = m_fFractionInterToStopMoving;
		m_fFractionInterToStopCatchUpTarget = m_fFractionInterToStopCatchUp;
	}
}

void
CCamera::StartTransitionWhenNotFinishedInter(int16 mode)
{
	m_vecDoingSpecialInterPolation = true;
	StartTransition(mode);
}

void
CCamera::StoreValuesDuringInterPol(CVector &source, CVector &target, CVector &up, float &FOV)
{
	SourceDuringInter = source;
	TargetDuringInter = target;
	UpDuringInter = up;
	FOVDuringInter = FOV;
	CVector Dist = source - TargetDuringInter;
	float DistOnGround = Dist.Magnitude2D();
	m_fBetaDuringInterPol = General_GetATanOfXY(Dist.x, Dist.y);
	m_fAlphaDuringInterPol = General_GetATanOfXY(DistOnGround, Dist.z);
}



void
CCamera::SetWideScreenOn(void)
{
	m_WideScreenOn = true;
}

void
CCamera::SetWideScreenOff(void)
{
	m_bWantsToSwitchWidescreenOff = m_WideScreenOn;
}

void
CCamera::ProcessWideScreenOn(void)
{
	if(m_bWantsToSwitchWidescreenOff){
		m_bWantsToSwitchWidescreenOff = false;
		m_WideScreenOn = false;
		m_ScreenReductionPercentage = 0.0f;
		m_fFOV_Wide_Screen = 0.0f;
		m_fWideScreenReductionAmount = 0.0f;
	}else{
		m_fFOV_Wide_Screen = 0.3f*Cams[ActiveCam].FOV;
		m_fWideScreenReductionAmount = 1.0f;
		m_ScreenReductionPercentage = 30.0f;
	}
}

void
CCamera::DrawBordersForWideScreen(void)
{
	float bottom, top;
	if (m_WideScreenOn) {
		float borderSize = (SCREEN_HEIGHT / 2) * (m_ScreenReductionPercentage / 100.f);
		top = borderSize - SCREEN_SCALE_Y(22.f);
		bottom = SCREEN_HEIGHT - borderSize - SCREEN_SCALE_Y(14.f);
	} else {
		top = 0.f;
		bottom = SCREEN_HEIGHT;
	}

	if(m_BlurType == MOTION_BLUR_NONE || m_BlurType == MOTION_BLUR_LIGHT_SCENE)
		SetMotionBlurAlpha(80);

	// top border
	([](const CRect &r,const CRGBA &col){
    // Retain actual native reference objects through the complete synchronous C operation
    Sprite2d_DrawSolidRect(&r,Sprite_ColourRef(&col.r,&col.g,&col.b,&col.a));
})(Rect_Make(0.0f, 0.0f, SCREEN_WIDTH, top), CRGBA(0, 0, 0, 255));

	// bottom border
	([](const CRect &r,const CRGBA &col){
    // Retain actual native reference objects through the complete synchronous C operation
    Sprite2d_DrawSolidRect(&r,Sprite_ColourRef(&col.r,&col.g,&col.b,&col.a));
})(Rect_Make(0.0f, bottom, SCREEN_WIDTH, SCREEN_HEIGHT), CRGBA(0, 0, 0, 255));
}



bool
CCamera::IsItTimeForNewcam(int32 obbeMode, int32 time)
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
			if(veh->IsBoat() && pTargetEntity->GetModelIndex() != MI_SKIMMER)
				return true;
			if(veh->GetModelIndex() == MI_RHINO)
				return true;
			if(!World_GetIsLineOfSightClear(pTargetEntity->GetPosition(), Cams[ActiveCam].Source, true, false, false, false, false, false, false))
				return true;
		}
		if((*Timer_GetTimeInMilliseconds()) > t+5000)
			return true;
		SetNearClipScript(0.6f);
		return false;
	case OBBE_1:
		if(FindPlayerVehicle() && FindPlayerVehicle()->IsBoat() && pTargetEntity->GetModelIndex() != MI_SKIMMER)
			return true;
		if(!World_GetIsLineOfSightClear(FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false))
			return true;

		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;

		// Delegate the distance checks to the C implementation
		return Camera_ScriptDistanceEnds(fwd.Magnitude(), DotProduct(FindPlayerSpeed(), fwd), 40.0f, 1.6f);
	case OBBE_2:
		if(FindPlayerVehicle() && FindPlayerVehicle()->IsBoat() && pTargetEntity->GetModelIndex() != MI_SKIMMER)
			return true;
		if(!World_GetIsLineOfSightClear(FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false))
			return true;

		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;

		if(fwd.Magnitude() < 2.0f)
			// very close, fix near clip
			SetNearClipScript(Camera_ScriptNearClip(fwd.Magnitude()));
		// too far and driving away from cam
		if(Camera_ScriptTargetPullingAway(fwd.Magnitude(), DotProduct(FindPlayerSpeed(), fwd), 29.0f))
			return true;
		// too close
		if(fwd.Magnitude() < 2.0f)
			return true;
		return false;
	case OBBE_3:
		if(!World_GetIsLineOfSightClear(FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false))
			return true;

		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;

		// too far and driving away from cam
		if(Camera_ScriptTargetPullingAway(fwd.Magnitude(), DotProduct(FindPlayerSpeed(), fwd), 48.0f))
			return true;
		return false;
	case OBBE_1STPERSON:
		return (*Timer_GetTimeInMilliseconds()) > t+3000;
	case OBBE_5:
		if(FindPlayerVehicle() && FindPlayerVehicle()->IsBoat() && pTargetEntity->GetModelIndex() != MI_SKIMMER)
			return true;
		if(!World_GetIsLineOfSightClear(FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false))
			return true;

		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;

		// too far and driving away from cam
		if(Camera_ScriptTargetPullingAway(fwd.Magnitude(), DotProduct(FindPlayerSpeed(), fwd), 38.0f))
			return true;
		return false;
	case OBBE_ONSTRING:
		return (*Timer_GetTimeInMilliseconds()) > t+3000;
	case OBBE_COPCAR:
		return (*Timer_GetTimeInMilliseconds()) > t+2000 && !FindPlayerVehicle()->GetIsOnScreen();
	case OBBE_COPCAR_WHEEL:
		if(FindPlayerVehicle() && FindPlayerVehicle()->IsBoat())
			return true;
		if(!World_GetIsLineOfSightClear(pTargetEntity->GetPosition(), Cams[ActiveCam].Source, true, false, false, false, false, false, false))
			return true;
		if((*Timer_GetTimeInMilliseconds()) > t+1000)
			return true;
		SetNearClipScript(0.6f);
		return false;

	// Ped modes
	case OBBE_9:
		if(!World_GetIsLineOfSightClear(FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false))
			return true;

		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;

		// too far and driving away from cam
		if(Camera_ScriptTargetPullingAway(fwd.Magnitude(), DotProduct(FindPlayerSpeed(), fwd), 20.0f))
			return true;
		return false;
	case OBBE_10:
		if(!World_GetIsLineOfSightClear(FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false))
			return true;

		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;

		// too far and driving away from cam
		if(Camera_ScriptTargetPullingAway(fwd.Magnitude(), DotProduct(FindPlayerSpeed(), fwd), 8.0f))
			return true;
		return false;
	case OBBE_11:
		if(!World_GetIsLineOfSightClear(FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false))
			return true;

		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;

		// too far and driving away from cam
		if(Camera_ScriptTargetPullingAway(fwd.Magnitude(), DotProduct(FindPlayerSpeed(), fwd), 25.0f))
			return true;
		return false;
	case OBBE_12:
		if(!World_GetIsLineOfSightClear(FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false))
			return true;

		fwd = FindPlayerCoors() - m_vecFixedModeSource;
		fwd.z = 0.0f;

		// too far and driving away from cam
		if(Camera_ScriptTargetPullingAway(fwd.Magnitude(), DotProduct(FindPlayerSpeed(), fwd), 8.0f))
			return true;
		return false;
	case OBBE_13:
		return (*Timer_GetTimeInMilliseconds()) > t+5000;

	// Heli modes
	case OBBE_14:
		if(FindPlayerVehicle())
			if(!World_GetIsLineOfSightClear(pTargetEntity->GetPosition(), Cams[ActiveCam].Source, true, false, false, false, false, false, false))
				return true;
		return (*Timer_GetTimeInMilliseconds()) > t+8000;
	case OBBE_15:
		if(FindPlayerVehicle()){
			if(!World_GetIsLineOfSightClear(FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false))
				return true;
			fwd = FindPlayerCoors() - m_vecFixedModeSource;
			fwd.z = 0.0f;

			// Delegate the distance checks to the C implementation
			if(Camera_ScriptDistanceEnds(fwd.Magnitude(), DotProduct(FindPlayerSpeed(), fwd), 44.0f, 2.0f))
				return true;
		}
		return false;
	case OBBE_16:
		if(FindPlayerVehicle()){
			if(!World_GetIsLineOfSightClear(FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false))
				return true;
			fwd = FindPlayerCoors() - m_vecFixedModeSource;
			fwd.z = 0.0f;

			// Delegate the distance checks to the C implementation
			if(Camera_ScriptDistanceEnds(fwd.Magnitude(), DotProduct(FindPlayerSpeed(), fwd), 50.0f, 3.0f))
				return true;
		}
		return false;
	case OBBE_17:
		if(FindPlayerVehicle()){
			if(!World_GetIsLineOfSightClear(FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false))
				return true;
			fwd = FindPlayerCoors() - m_vecFixedModeSource;
			fwd.z = 0.0f;

			// Delegate the distance checks to the C implementation
			if(Camera_ScriptDistanceOutOfRange(fwd.Magnitude(), 50.0f, 2.0f))
				return true;
		}
		return false;
	case OBBE_18:
		if(FindPlayerVehicle()){
			if(!World_GetIsLineOfSightClear(FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false))
				return true;
			fwd = FindPlayerCoors() - m_vecFixedModeSource;

			// Delegate the distance checks to the C implementation
			if(Camera_ScriptDistanceOutOfRange(fwd.Magnitude(), 57.0f, 1.0f))
				return true;
		}
		return false;
	case OBBE_19:
		if(FindPlayerVehicle()){
			if(!World_GetIsLineOfSightClear(FindPlayerCoors(), m_vecFixedModeSource, true, false, false, false, false, false, false))
				return true;
			fwd = FindPlayerCoors() - m_vecFixedModeSource;
			fwd.z = 0.0f;

			// Delegate the distance checks to the C implementation
			if(Camera_ScriptDistanceOutOfRange(fwd.Magnitude(), 36.0f, 2.0f))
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
ScriptCamAheadPosition(const CVector &coors, const CVector &speed, float ahead)
{
	CVector out;

	Camera_AheadPosition(&coors, &speed, ahead, &out);
	return CVector(out.x, out.y, out.z);
}

static CVector
ScriptCamAheadAndSidePosition(const CVector &coors, const CVector &speed, float ahead, float side)
{
	CVector out;

	Camera_AheadAndSidePosition(&coors, &speed, ahead, side, &out);
	return CVector(out.x, out.y, out.z);
}

bool
CCamera::TryToStartNewCamMode(int obbeMode)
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
		if(veh == nil || (veh->IsBoat() && pTargetEntity->GetModelIndex() != MI_SKIMMER) || veh->GetModelIndex() == MI_RHINO)
			return false;
		target = Multiply3x3(FindPlayerVehicle()->GetMatrix(), CVector(-1.4f, -2.3f, 0.3f));
		target += FindPlayerVehicle()->GetPosition();
		if(!World_GetIsLineOfSightClear(veh->GetPosition(), target, true, false, false, false, false, false, false))
			return false;
		TakeControl(veh, CCam::MODE_WHEELCAM, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_1:
		camPos = FindPlayerCoors();
		// Delegate the position ahead of and beside the player to the C implementation
		camPos = ScriptCamAheadAndSidePosition(camPos, FindPlayerSpeed(), 20.0f, 3.0f);
		if(FindPlayerVehicle() && FindPlayerVehicle()->IsBoat() && pTargetEntity->GetModelIndex() != MI_SKIMMER)
			return false;

		ground = World_FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z+5.0f, &foundGround);
		if(foundGround)
			camPos.z = ground + 1.5f;
		else{
			ground = World_FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z-5.0f, &foundGround);
			if(foundGround)
				camPos.z = ground + 1.5f;
		}
		if(!World_GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		fwd = FindPlayerCoors() - camPos;
		fwd.z = 0.0f;
		// Delegate the distance checks to the C implementation
		switch(Camera_ScriptStartVerdict(fwd.Magnitude(), DotProduct(FindPlayerSpeed(), fwd), 40.0f, 2.5f)){
		case 0: return false;
		case 1: return true;
		}

		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_2:
		if(FindPlayerVehicle() && FindPlayerVehicle()->IsBoat() && pTargetEntity->GetModelIndex() != MI_SKIMMER)
			return false;
		camPos = FindPlayerCoors();
		// Delegate the position ahead of and beside the player to the C implementation
		camPos = ScriptCamAheadAndSidePosition(camPos, FindPlayerSpeed(), 16.0f, 2.5f);

		ground = World_FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z+5.0f, &foundGround);
		if(foundGround)
			camPos.z = ground + 0.5f;
		else{
			ground = World_FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z-5.0f, &foundGround);
			if(foundGround)
				camPos.z = ground + 0.5f;
		}
		if(!World_GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		fwd = FindPlayerCoors() - camPos;
		fwd.z = 0.0f;
		// Delegate the distance checks to the C implementation
		switch(Camera_ScriptStartVerdict(fwd.Magnitude(), DotProduct(FindPlayerSpeed(), fwd), 29.0f, 2.0f)){
		case 0: return false;
		case 1: return true;
		}

		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_3:
		camPos = FindPlayerCoors();
		// Delegate the position ahead of and beside the player to the C implementation
		camPos = ScriptCamAheadAndSidePosition(camPos, FindPlayerSpeed(), 30.0f, 8.0f);

		if(!World_GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_1STPERSON:
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_5:
		camPos = FindPlayerCoors();
		// Delegate the position ahead of and beside the player to the C implementation
		camPos = ScriptCamAheadAndSidePosition(camPos, FindPlayerSpeed(), 30.0f, 6.0f);

		ground = World_FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z+5.0f, &foundGround);
		if(foundGround)
			camPos.z = ground + 3.5f;
		else{
			ground = World_FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z-5.0f, &foundGround);
			if(foundGround)
				camPos.z = ground + 3.5f;
		}
		if(!World_GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_ONSTRING:
		TakeControl(FindPlayerEntity(), CCam::MODE_CAM_ON_A_STRING, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_COPCAR:
#ifdef FIX_BUGS
		if (Replay_IsPlayingBack()) // rouz edit (ChatGPT)
			return false;
#endif
		if(Wanted_GetWantedLevel(FindPlayerPed()->m_pWanted) < 1)
			return false;
		if(FindPlayerVehicle() == nil)
			return false;
		if(FindPlayerVehicle() && FindPlayerVehicle()->IsBoat() && pTargetEntity->GetModelIndex() != MI_SKIMMER)
			return false;
				// Access raw storage through the C store or pool API
		i = CPool_GetSize(Pools_GetVehiclePool());
				while(--i >= 0){
						// Access raw storage through the C store or pool API
			veh = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
						if(veh && veh->IsCar() && veh != FindPlayerVehicle() && veh->bIsLawEnforcer){
				float dx = veh->GetPosition().x - FindPlayerCoors().x;
				float dy = veh->GetPosition().y - FindPlayerCoors().y;
				float dist = (veh->GetPosition() - FindPlayerCoors()).Magnitude();
				if(dist < 30.0f){
					if(Camera_CopCarFollowsPlayer(dx, dy, FindPlayerVehicle()->GetForward().x, FindPlayerVehicle()->GetForward().y, veh->GetForward().x, veh->GetForward().y)){
						TakeControl(veh, CCam::MODE_CAM_ON_A_STRING, JUMP_CUT, CAMCONTROL_OBBE);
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
		if(Wanted_GetWantedLevel(FindPlayerPed()->m_pWanted) < 1)
			return false;
		if(FindPlayerVehicle() == nil)
			return false;
		if(FindPlayerVehicle() && FindPlayerVehicle()->IsBoat() && pTargetEntity->GetModelIndex() != MI_SKIMMER)
			return false;
				// Access raw storage through the C store or pool API
		i = CPool_GetSize(Pools_GetVehiclePool());
				while(--i >= 0){
						// Access raw storage through the C store or pool API
			veh = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
						if(veh && veh->IsCar() && veh != FindPlayerVehicle() && veh->bIsLawEnforcer){
				float dx = veh->GetPosition().x - FindPlayerCoors().x;
				float dy = veh->GetPosition().y - FindPlayerCoors().y;
				float dist = (veh->GetPosition() - FindPlayerCoors()).Magnitude();
				if(dist < 30.0f){
					if(Camera_CopCarFollowsPlayer(dx, dy, FindPlayerVehicle()->GetForward().x, FindPlayerVehicle()->GetForward().y, veh->GetForward().x, veh->GetForward().y)){
						target = Multiply3x3(veh->GetMatrix(), CVector(-1.4f, -2.3f, 0.3f));
						target += veh->GetPosition();
						if(!World_GetIsLineOfSightClear(veh->GetPosition(), target, true, false, false, false, false, false, false))
							return false;
						TakeControl(veh, CCam::MODE_WHEELCAM, JUMP_CUT, CAMCONTROL_OBBE);
						return true;
					}
				}
			}
		}
		return false;

	case OBBE_9:
		camPos = FindPlayerCoors();
		// Delegate the position ahead of the player to the C implementation
		camPos = ScriptCamAheadPosition(camPos, FindPlayerSpeed(), 15.0f);
		camPos += CVector(2.0f, 1.0f, 0.0f);

		ground = World_FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z+5.0f, &foundGround);
		if(foundGround)
			camPos.z = ground + 0.5f;
		else{
			ground = World_FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z-5.0f, &foundGround);
			if(foundGround)
				camPos.z = ground + 0.5f;
		}
		if(!World_GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_10:
		camPos = FindPlayerCoors();
		// Delegate the position ahead of the player to the C implementation
		camPos = ScriptCamAheadPosition(camPos, FindPlayerSpeed(), 5.0f);
		camPos += CVector(2.0f, 1.0f, 0.5f);

		if(!World_GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_11:
		camPos = FindPlayerCoors();
		// Delegate the position ahead of the player to the C implementation
		camPos = ScriptCamAheadPosition(camPos, FindPlayerSpeed(), 20.0f);
		camPos += CVector(2.0f, 1.0f, 20.0f);

		if(!World_GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_12:
		camPos = FindPlayerCoors();
		// Delegate the position ahead of the player to the C implementation
		camPos = ScriptCamAheadPosition(camPos, FindPlayerSpeed(), 5.0f);
		camPos += CVector(2.0f, 1.0f, 10.5f);

		if(!World_GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_13:
#ifdef FIX_BUGS
		TakeControl(FindPlayerEntity(), CCam::MODE_TOP_DOWN_PED, JUMP_CUT, CAMCONTROL_OBBE);
#else
		TakeControl(FindPlayerEntity(), CCam::MODE_TOPDOWN, JUMP_CUT, CAMCONTROL_OBBE);
#endif
		return true;

	// Heli modes
	case OBBE_14:
		veh = FindPlayerVehicle();
		if(veh == nil)
			return false;
		target = Multiply3x3(FindPlayerVehicle()->GetMatrix(), CVector(-1.4f, -2.3f, 0.3f));
		target += FindPlayerVehicle()->GetPosition();
		if(!veh->IsBoat() && !World_GetIsLineOfSightClear(veh->GetPosition(), target, true, false, false, false, false, false, false))
			return false;
		TakeControl(veh, CCam::MODE_WHEELCAM, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_15:
		if(FindPlayerVehicle() == nil)
			return false;
		camPos = FindPlayerCoors();
		// Delegate the position ahead of the player to the C implementation
		camPos = ScriptCamAheadPosition(camPos, FindPlayerSpeed(), 34.0f);
		camPos.z = FindPlayerCoors().z + 0.5f;
		if(FindPlayerVehicle()->IsBoat())
			camPos.z += 1.0f;

		if(!World_GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		fwd = FindPlayerCoors() - camPos;
		fwd2 = FindPlayerCoors() - camPos;
		fwd2.z = 0.0f;
		// Delegate the distance checks to the C implementation
		switch(Camera_ScriptStartVerdict(fwd.Magnitude(), DotProduct(FindPlayerSpeed(), fwd2), 44.0f, 3.0f)){
		case 0: return false;
		case 1: return true;
		}

		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_16:
		if(FindPlayerVehicle() == nil)
			return false;
		camPos = FindPlayerCoors();
		// Delegate the direction to the C implementation
		playerSpeed = FindPlayerSpeed();
		{
			CVector obbeDir;
			Camera_ObbeOffsetDirection(playerSpeed.x, playerSpeed.y, playerSpeed.z, DEGTORAD(60.0f), true, &obbeDir);
			playerSpeed = CVector(obbeDir.x, obbeDir.y, obbeDir.z);
		}
		camPos += 30.0f*playerSpeed;
		camPos.z = FindPlayerCoors().z - 5.5f;

		foundGround = false;
		ground = World_FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z+5.0f, &foundGround);
		if(foundGround)
			camPos.z = ground + 0.5f;
		else if(WaterLevel_GetWaterLevelNoWaves(camPos.x, camPos.y, camPos.z, &ground))
			// Delegate the raising above the water to the C implementation
			camPos.z = Camera_RaisedAboveWater(camPos.z, ground, FindPlayerVehicle() && FindPlayerVehicle()->IsBoat());
		if(!World_GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		fwd = FindPlayerCoors() - camPos;
		// Delegate the distance checks to the C implementation
		switch(Camera_ScriptStartRangeVerdict(fwd.Magnitude(), 50.0f, 3.0f)){
		case 0: return false;
		case 1: return true;
		}

		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_17:
		if(FindPlayerVehicle() == nil)
			return false;
		camPos = FindPlayerCoors();
		// Delegate the direction to the C implementation
		playerSpeed = FindPlayerSpeed();
		{
			CVector obbeDir;
			Camera_ObbeOffsetDirection(playerSpeed.x, playerSpeed.y, playerSpeed.z, DEGTORAD(190.0f), true, &obbeDir);
			playerSpeed = CVector(obbeDir.x, obbeDir.y, obbeDir.z);
		}
		camPos += 25.0f*playerSpeed;
		camPos.z = FindPlayerCoors().z - 1.0f;

		foundGround = false;
		ground = World_FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z+5.0f, &foundGround);
		if(foundGround)
			camPos.z = ground + 0.5f;
		else if(WaterLevel_GetWaterLevelNoWaves(camPos.x, camPos.y, camPos.z, &ground))
			// Delegate the raising above the water to the C implementation
			camPos.z = Camera_RaisedAboveWater(camPos.z, ground, FindPlayerVehicle() && FindPlayerVehicle()->IsBoat());
		if(!World_GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		fwd = FindPlayerCoors() - camPos;
		fwd2 = FindPlayerCoors() - camPos;
		fwd2.z = 0.0f;
		// Delegate the distance checks to the C implementation
		switch(Camera_ScriptStartVerdict(fwd.Magnitude(), DotProduct(FindPlayerSpeed(), fwd2), 50.0f, 2.0f)){
		case 0: return false;
		case 1: return true;
		}

		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_18:
		camPos = FindPlayerCoors();
		if(FindPlayerVehicle() && FindPlayerVehicle()->IsBoat())
			camPos.z += 23.0f;
		else
			camPos.z -= 23.0f;
		// Delegate the direction to the C implementation
		playerSpeed = FindPlayerSpeed();
		{
			CVector obbeDir;
			Camera_ObbeOffsetDirection(playerSpeed.x, playerSpeed.y, playerSpeed.z, DEGTORAD(145.0f), false, &obbeDir);
			playerSpeed = CVector(obbeDir.x, obbeDir.y, obbeDir.z);
		}
		camPos += 15.0f*playerSpeed;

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
			camPos.z = Camera_RaisedAboveWater(camPos.z, ground, FindPlayerVehicle() && FindPlayerVehicle()->IsBoat());
		}
		if(!World_GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		fwd = FindPlayerCoors() - camPos;
		// Delegate the distance checks to the C implementation
		switch(Camera_ScriptStartRangeVerdict(fwd.Magnitude(), 57.0f, 1.0f)){
		case 0: return false;
		case 1: return true;
		}

		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_19:
		camPos = FindPlayerCoors();
		if(FindPlayerVehicle() && FindPlayerVehicle()->IsBoat())
			camPos.z += 4.0f;
		else
			camPos.z -= 1.0f;
		// Delegate the direction to the C implementation
		playerSpeed = FindPlayerSpeed();
		{
			CVector obbeDir;
			Camera_ObbeOffsetDirection(playerSpeed.x, playerSpeed.y, playerSpeed.z, DEGTORAD(28.0f), false, &obbeDir);
			playerSpeed = CVector(obbeDir.x, obbeDir.y, obbeDir.z);
		}
		camPos += 12.5f*playerSpeed;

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
			camPos.z = Camera_RaisedAboveWater(camPos.z, ground, FindPlayerVehicle() && FindPlayerVehicle()->IsBoat());
		}
		if(!World_GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false, false))
			return false;

		fwd = FindPlayerCoors() - camPos;
		// Delegate the distance checks to the C implementation
		switch(Camera_ScriptStartRangeVerdict(fwd.Magnitude(), 36.0f, 2.0f)){
		case 0: return false;
		case 1: return true;
		}

		SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_ONSTRING_HELI:
		TakeControl(FindPlayerEntity(), CCam::MODE_CAM_ON_A_STRING, JUMP_CUT, CAMCONTROL_OBBE);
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
CCamera::ProcessObbeCinemaCameraCar(void)
{
	static int OldMode = -1;
	static int32 TimeForNext = 0;
	int i = 0;

	if(!bDidWeProcessAnyCinemaCam){
		OldMode = -1;
		bSwitchedToObbeCam = true;
	}

	if(!bDidWeProcessAnyCinemaCam || IsItTimeForNewcam(SequenceOfCarCams[OldMode], TimeForNext)){
		// This is very strange code...
		for(OldMode = (OldMode+1) % 14;
		    !TryToStartNewCamMode(SequenceOfCarCams[OldMode]) && i <= 14;
		    OldMode = (OldMode+1) % 14)
			i++;
		TimeForNext = (*Timer_GetTimeInMilliseconds());
		if(i >= 14){
			OldMode = 14;
			TryToStartNewCamMode(SequenceOfCarCams[14]);
		}
	}

	m_iModeObbeCamIsInForCar = OldMode;
	bDidWeProcessAnyCinemaCam = true;
}

int32 SequenceOfHeliCams[6] = { OBBE_14, OBBE_15, OBBE_16, OBBE_17, OBBE_18, OBBE_19 };

void
CCamera::ProcessObbeCinemaCameraHeli(void)
{
	static int OldMode = -1;
	static int32 TimeForNext = 0;
	int i = 0;

	if(!bDidWeProcessAnyCinemaCam){
		OldMode = -1;
		bSwitchedToObbeCam = true;
	}

	if(!bDidWeProcessAnyCinemaCam || IsItTimeForNewcam(SequenceOfHeliCams[OldMode], TimeForNext)){
		// This is very strange code...
		for(OldMode = (OldMode+1) % 6;
		    !TryToStartNewCamMode(SequenceOfCarCams[OldMode]) && i <= 6;
		    OldMode = (OldMode+1) % 6)
			i++;
		if(i >= 6){
			OldMode = 6;
			if(Cams[ActiveCam].Mode != CCam::MODE_CAM_ON_A_STRING){
				TryToStartNewCamMode(OBBE_ONSTRING_HELI);
				TimeForNext = (*Timer_GetTimeInMilliseconds());
			}
		}else
			TimeForNext = (*Timer_GetTimeInMilliseconds());
	}

	m_iModeObbeCamIsInForCar = OldMode;
	bDidWeProcessAnyCinemaCam = true;
}

int32 SequenceOfPedCams[5] = { OBBE_9, OBBE_10, OBBE_11, OBBE_12, OBBE_13 };

void
CCamera::ProcessObbeCinemaCameraPed(void)
{
	// static bool bObbePedProcessed = false;	// unused
	static int PedOldMode = -1;
	static int32 PedTimeForNext = 0;

	if(!bDidWeProcessAnyCinemaCam)
		PedOldMode = -1;

	if(!bDidWeProcessAnyCinemaCam || IsItTimeForNewcam(SequenceOfPedCams[PedOldMode], PedTimeForNext)){
		for(PedOldMode = (PedOldMode+1) % 5;
		    !TryToStartNewCamMode(SequenceOfPedCams[PedOldMode]);
		    PedOldMode = (PedOldMode+1) % 5);
		PedTimeForNext = (*Timer_GetTimeInMilliseconds());
	}
	bDidWeProcessAnyCinemaCam = true;
}

void
CCamera::DontProcessObbeCinemaCamera(void)
{
	bDidWeProcessAnyCinemaCam = false;
}

#ifdef GTA_TRAIN
void
CCamera::LoadTrainCamNodes(char const *name)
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

	m_uiNumberOfTrainCamNodes = 0;

	buf = (uint8*)malloc(20000); // rouz edit (ChatGPT)
	len = FileMgr_LoadFile(filename, buf, 20000, "r");

	for(i = 0; i < MAX_NUM_OF_NODES; i++){
		m_arrTrainCamNode[i].m_cvecPointToLookAt = CVector(0.0f, 0.0f, 0.0f);
		m_arrTrainCamNode[i].m_cvecMinPointInRange = CVector(0.0f, 0.0f, 0.0f);
		m_arrTrainCamNode[i].m_cvecMaxPointInRange = CVector(0.0f, 0.0f, 0.0f);
		m_arrTrainCamNode[i].m_fDesiredFOV = 0.0f;
		m_arrTrainCamNode[i].m_fNearClip = 0.0f;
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
				m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecCamPosition.x = atof(token);
				break;
			case 1:
				m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecCamPosition.y = atof(token);
				break;
			case 2:
				m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecCamPosition.z = atof(token);
				break;
			case 3:
				m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecPointToLookAt.x = atof(token);
				break;
			case 4:
				m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecPointToLookAt.y = atof(token);
				break;
			case 5:
				m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecPointToLookAt.z = atof(token);
				break;
			case 6:
				m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecMinPointInRange.x = atof(token);
				break;
			case 7:
				m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecMinPointInRange.y = atof(token);
				break;
			case 8:
				m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecMinPointInRange.z = atof(token);
				break;
			case 9:
				m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecMaxPointInRange.x = atof(token);
				break;
			case 10:
				m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecMaxPointInRange.y = atof(token);
				break;
			case 11:
				m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecMaxPointInRange.z = atof(token);
				break;
			case 12:
				m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_fDesiredFOV = atof(token);
				break;
			case 13:
				m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_fNearClip = atof(token);
				m_uiNumberOfTrainCamNodes++;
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
CCamera::Process_Train_Camera_Control(void)
{
	bool found = false;
	CTrain *target = (CTrain*)pTargetEntity;
	m_bUseSpecialFovTrain = true;
	static bool OKtoGoBackToNodeCam = true;	// only ever set to true
	uint32 i;

	if(target->m_nTrackId == TRACK_ELTRAIN && !m_bAboveGroundTrainNodesLoaded){
		m_bAboveGroundTrainNodesLoaded = true;
		m_bBelowGroundTrainNodesLoaded = false;
		LoadTrainCamNodes("Train");
		m_uiTimeLastChange = (*Timer_GetTimeInMilliseconds());
		OKtoGoBackToNodeCam = true;
		m_iCurrentTrainCamNode = 0;
	}
	if(target->m_nTrackId == TRACK_SUBWAY && !m_bBelowGroundTrainNodesLoaded){
		m_bBelowGroundTrainNodesLoaded = true;
		m_bAboveGroundTrainNodesLoaded = false;
		LoadTrainCamNodes("Train2");
		m_uiTimeLastChange = (*Timer_GetTimeInMilliseconds());
		OKtoGoBackToNodeCam = true;
		m_iCurrentTrainCamNode = 0;
	}

	m_bTargetJustBeenOnTrain = true;
	uint32 node = m_iCurrentTrainCamNode;
	for(i = 0; i < m_uiNumberOfTrainCamNodes && !found; i++){
		if(target->IsWithinArea(m_arrTrainCamNode[node].m_cvecMinPointInRange.x,
		                        m_arrTrainCamNode[node].m_cvecMinPointInRange.y,
		                        m_arrTrainCamNode[node].m_cvecMinPointInRange.z,
		                        m_arrTrainCamNode[node].m_cvecMaxPointInRange.x,
		                        m_arrTrainCamNode[node].m_cvecMaxPointInRange.y,
		                        m_arrTrainCamNode[node].m_cvecMaxPointInRange.z)){
			m_iCurrentTrainCamNode = node;
			found = true;
		}
		node++;
		if(node >= m_uiNumberOfTrainCamNodes)
			node = 0;
	}
#ifdef FIX_BUGS
	// Not really a bug but be nice and respect the debug mode
	if(DebugCamMode){
		TakeControl(target, DebugCamMode, JUMP_CUT, CAMCONTROL_SCRIPT);
		return;
	}
#endif

	if(found){
		SetWideScreenOn();
		if(DotProduct(((CTrain*)pTargetEntity)->GetMoveSpeed(), pTargetEntity->GetForward()) < 0.001f){
			TakeControl(FindPlayerPed(), CCam::MODE_FOLLOWPED, JUMP_CUT, CAMCONTROL_SCRIPT);
			if(TrainDoor_IsFullyOpen(&target->Doors[0]))
				SetWideScreenOff();
		}else{
			SetCamPositionForFixedMode(m_arrTrainCamNode[m_iCurrentTrainCamNode].m_cvecCamPosition, CVector(0.0f, 0.0f, 0.0f));
			if(m_arrTrainCamNode[m_iCurrentTrainCamNode].m_cvecPointToLookAt.x == 999.0f &&
			   m_arrTrainCamNode[m_iCurrentTrainCamNode].m_cvecPointToLookAt.y == 999.0f &&
			   m_arrTrainCamNode[m_iCurrentTrainCamNode].m_cvecPointToLookAt.z == 999.0f)
				TakeControl(target, CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_SCRIPT);
			else
				TakeControlNoEntity(m_arrTrainCamNode[m_iCurrentTrainCamNode].m_cvecPointToLookAt, JUMP_CUT, CAMCONTROL_SCRIPT);
			RwCameraSetNearClipPlane(Scene.camera, m_arrTrainCamNode[m_iCurrentTrainCamNode].m_fNearClip);
		}
	}else{
		if(DotProduct(((CTrain*)pTargetEntity)->GetMoveSpeed(), pTargetEntity->GetForward()) < 0.001f){
			TakeControl(FindPlayerPed(), CCam::MODE_FOLLOWPED, JUMP_CUT, CAMCONTROL_SCRIPT);
			if(TrainDoor_IsFullyOpen(&target->Doors[0]))
				SetWideScreenOff();
		}
	}
}
#endif


void
CCamera::LoadPathSplines(int file)
{
	bool reading = true;
	char c, token[32] = { 0 };
	int i, j, n;

	n = 0;

	DeleteCutSceneCamDataMemory();
	for(i = 0; i < MAX_NUM_OF_SPLINETYPES; i++)
		m_arrPathArray[i].m_arr_PathData = (float*)malloc(sizeof(float)*CCamPathSplines::MAXPATHLENGTH); // rouz edit (ChatGPT)

//	Why is this gone?
//	for(i = 0; i < MAX_NUM_OF_SPLINETYPES; i++)
//		for(j = 0; j < CCamPathSplines::MAXPATHLENGTH; j++)
//			m_arrPathArray[i].m_arr_PathData[j] = 0.0f;

	m_bStartingSpline = false;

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
			if(i < MAX_NUM_OF_SPLINETYPES && j < CCamPathSplines::MAXPATHLENGTH)
#endif
			m_arrPathArray[i].m_arr_PathData[j] = atof(token);
			j++;
			memset(token, 0, 32);
			n = 0;
			break;

		case ';':
#ifdef FIX_BUGS
			if(i < MAX_NUM_OF_SPLINETYPES && j < CCamPathSplines::MAXPATHLENGTH)
#endif
			m_arrPathArray[i].m_arr_PathData[j] = atof(token);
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
CCamera::DeleteCutSceneCamDataMemory(void)
{
	int i;
	for(i = 0; i < MAX_NUM_OF_SPLINETYPES; i++)
		if(m_arrPathArray[i].m_arr_PathData){
			free(m_arrPathArray[i].m_arr_PathData); // rouz edit (ChatGPT)
			m_arrPathArray[i].m_arr_PathData = nil;
		}
}

void
CCamera::FinishCutscene(void)
{
	SetPercentAlongCutScene(100.0f);
	m_fPositionAlongSpline = 1.0f;
	m_bcutsceneFinished = true;
}

uint32
CCamera::GetCutSceneFinishTime(void)
{
	int cam = ActiveCam;
	if (Cams[cam].Mode == CCam::MODE_FLYBY)
		return Cams[cam].m_uiFinishTime;
	cam = (cam + 1) % 2;
	if (Cams[cam].Mode == CCam::MODE_FLYBY)
		return Cams[cam].m_uiFinishTime;

	return 0;
}

void
CCamera::SetCamCutSceneOffSet(const CVector &pos)
{
	m_vecCutSceneOffset = pos;
};

void
CCamera::SetPercentAlongCutScene(float percent)
{
	if(Cams[ActiveCam].Mode == CCam::MODE_FLYBY)
		Cams[ActiveCam].m_fTimeElapsedFloat = percent/100.0f * Cams[ActiveCam].m_uiFinishTime;
	else if(Cams[(ActiveCam+1)%2].Mode == CCam::MODE_FLYBY)
		Cams[(ActiveCam+1)%2].m_fTimeElapsedFloat = percent/100.0f * Cams[(ActiveCam+1)%2].m_uiFinishTime;
}

void
CCamera::SetParametersForScriptInterpolation(float stopMoving, float catchUp, int32 time)
{
	m_fScriptPercentageInterToStopMoving = stopMoving * 0.01f;
	m_fScriptPercentageInterToCatchUp = catchUp * 0.01f;
	m_fScriptTimeForInterPolation = time;
	m_bScriptParametersSetForInterPol = true;
}

void
CCamera::SetZoomValueFollowPedScript(int16 dist)
{
	switch (dist) {
	case 0: m_fPedZoomValueScript = 0.25f; break;
	case 1: m_fPedZoomValueScript = 1.5f; break;
	case 2: m_fPedZoomValueScript = 2.9f; break;
	default: break;
	}

	m_bUseScriptZoomValuePed = true;
}

void
CCamera::SetZoomValueCamStringScript(int16 dist)
{
	if (Cams[ActiveCam].CamTargetEntity->IsVehicle()) {
		int vehApp = ((CVehicle*)Cams[ActiveCam].CamTargetEntity)->GetVehicleAppearance();
		int vehArrPos = 0;
		GetArrPosForVehicleType(vehApp, vehArrPos);

#ifdef FREE_CAM
		if (bFreeCam) {
			switch (dist) {
			case 0: m_fCarZoomValueScript = LCS_ZOOM_ONE_DISTANCE[vehArrPos]; break;
			case 1: m_fCarZoomValueScript = LCS_ZOOM_TWO_DISTANCE[vehArrPos]; break;
			case 2: m_fCarZoomValueScript = LCS_ZOOM_THREE_DISTANCE[vehArrPos]; break;
			default: break;
			}
		}
		else
#endif
		{
			switch (dist) {
			case 0: m_fCarZoomValueScript = ZOOM_ONE_DISTANCE[vehArrPos]; break;
			case 1: m_fCarZoomValueScript = ZOOM_TWO_DISTANCE[vehArrPos]; break;
			case 2: m_fCarZoomValueScript = ZOOM_THREE_DISTANCE[vehArrPos]; break;
			default: break;
			}
		}

		m_bUseScriptZoomValueCar = true;
	} else {
		switch (dist) {
		case 0: m_fPedZoomValueScript = 0.25f; break;
		case 1: m_fPedZoomValueScript = 1.5f; break;
		case 2: m_fPedZoomValueScript = 2.9f; break;
		default: break;
		}

		m_bUseScriptZoomValuePed = true;
	}
}

void
CCamera::SetNearClipScript(float clip)
{
	m_fNearClipScript = clip;
	m_bUseNearClipScript = true;
}



void
CCamera::ProcessFade(void)
{
	if(m_bFading){
		if(m_iFadingDirection == FADE_IN){
			if(m_fTimeToFadeOut != 0.0f)
				m_fFLOATingFade -= Timer_GetTimeStepInSeconds() * 255.0f / m_fTimeToFadeOut;
			else
				m_fFLOATingFade = 0.0f;
			if (m_fFLOATingFade <= 0.0f) {
				m_bFading = false;
				m_fFLOATingFade = 0.0f;
			}
		}else if(m_iFadingDirection == FADE_OUT){
			if(m_fTimeToFadeOut != 0.0f)
				m_fFLOATingFade += Timer_GetTimeStepInSeconds() * 255.0f / m_fTimeToFadeOut;
			else
				m_fFLOATingFade = 255.0f;
			if (m_fFLOATingFade >= 255.0f) {
				m_bFading = false;
				m_fFLOATingFade = 255.0f;
			}
		}
		Draw_FadeValue = m_fFLOATingFade;
	}
}

void
CCamera::ProcessMusicFade(void)
{
	if(m_bMusicFading){
		if(m_iMusicFadingDirection == FADE_IN){
			if(m_fTimeToFadeMusic == 0.0f)
				m_fFLOATingFadeMusic = 0.0f;
			else
				m_fFLOATingFadeMusic -= 255.0f*Timer_GetTimeStepInSeconds()/m_fTimeToFadeMusic;
			if(m_fFLOATingFadeMusic <= 0.0f){
				m_bMusicFading = false;
				m_fFLOATingFadeMusic = 0.0f;
			}
		}else if(m_iMusicFadingDirection == FADE_OUT){
			if(m_fTimeToFadeMusic == 0.0f)
				m_fFLOATingFadeMusic = 255.0f;
			else
				m_fFLOATingFadeMusic += 255.0f*Timer_GetTimeStepInSeconds()/m_fTimeToFadeMusic;
			if(m_fFLOATingFadeMusic >= 255.0f){
				m_bMusicFading = false;
				m_fFLOATingFadeMusic = 255.0f;
			}
		}
		DMAudio_SetEffectsFadeVol(127 - m_fFLOATingFadeMusic/255.0f * 127);
		DMAudio_SetMusicFadeVol(127 - m_fFLOATingFadeMusic/255.0f * 127);
	}
}

void
CCamera::Fade(float timeout, int16 direction)
{
	m_bFading = true;
	m_iFadingDirection = direction;
	m_fTimeToFadeOut = timeout;
	m_uiFadeTimeStarted = (*Timer_GetTimeInMilliseconds());
	if(!m_bIgnoreFadingStuffForMusic){
		m_bMusicFading = true;
		m_iMusicFadingDirection = direction;
		m_fTimeToFadeMusic = timeout;
		m_uiFadeTimeStartedMusic = (*Timer_GetTimeInMilliseconds());
	}
}

void
CCamera::SetFadeColour(uint8 r, uint8 g, uint8 b)
{
	m_FadeTargetIsSplashScreen = r == 2 && g == 2 && b == 2;
	Draw_FadeRed = r;
	Draw_FadeGreen = g;
	Draw_FadeBlue = b;
}

bool
CCamera::GetFading(void)
{
	return m_bFading;
}

int
CCamera::GetFadingDirection(void)
{
	// Delegate to the C implementation
	return CameraMath_GetFadingDirection(m_bFading, m_iFadingDirection);
}

int
CCamera::GetScreenFadeStatus(void)
{
	// Delegate to the C implementation
	return CameraMath_GetScreenFadeStatus(m_fFLOATingFade);
}



void
CCamera::RenderMotionBlur(void)
{
	if(m_BlurType == 0)
		return;

	// Use the complete C motion-blur owner and its live shared state
	MBlur_MotionBlurRender(m_pRwCamera,
		m_BlurRed, m_BlurGreen, m_BlurBlue,
		m_motionBlur, m_BlurType, m_imotionBlurAddAlpha);
}

void
CCamera::SetMotionBlur(int r, int g, int b, int a, int type)
{
	m_BlurRed = r;
	m_BlurGreen = g;
	m_BlurBlue = b;
	m_motionBlur = a;
	m_BlurType = type;
}

void
CCamera::SetMotionBlurAlpha(int a)
{
	m_imotionBlurAddAlpha = a;
}



int
CCamera::GetLookDirection(void)
{
	if(Cams[ActiveCam].Mode == CCam::MODE_CAM_ON_A_STRING ||
	   Cams[ActiveCam].Mode == CCam::MODE_1STPERSON ||
	   Cams[ActiveCam].Mode == CCam::MODE_BEHINDBOAT ||
	   Cams[ActiveCam].Mode == CCam::MODE_FOLLOWPED)
		return Cams[ActiveCam].DirectionWasLooking;
	return LOOKING_FORWARD;
}

bool
CCamera::GetLookingForwardFirstPerson(void)
{
	return Cams[ActiveCam].Mode == CCam::MODE_1STPERSON &&
		Cams[ActiveCam].DirectionWasLooking == LOOKING_FORWARD;
}

bool
CCamera::GetLookingLRBFirstPerson(void)
{
	return Cams[ActiveCam].Mode == CCam::MODE_1STPERSON && Cams[ActiveCam].DirectionWasLooking != LOOKING_FORWARD;
}

void
CCamera::SetCameraDirectlyBehindForFollowPed_CamOnAString(void)
{
	m_bCamDirectlyBehind = true;
	CPlayerPed *player = FindPlayerPed();
	if (player)
		m_PedOrientForBehindOrInFront = General_GetATanOfXY(player->GetForward().x, player->GetForward().y);
}

void
CCamera::SetCameraDirectlyInFrontForFollowPed_CamOnAString(void)
{
	m_bCamDirectlyInFront = true;
	CPlayerPed *player = FindPlayerPed();
	if (player)
		m_PedOrientForBehindOrInFront = General_GetATanOfXY(player->GetForward().x, player->GetForward().y);
}

void
CCamera::SetNewPlayerWeaponMode(int16 mode, int16 minZoom, int16 maxZoom)
{
	SetMotionBlur(TimeCycle_GetBlurRed(), TimeCycle_GetBlurGreen(), TimeCycle_GetBlurBlue(), m_motionBlur, MOTION_BLUR_LIGHT_SCENE);
	PlayerWeaponMode.Mode = mode;
	PlayerWeaponMode.MaxZoom = maxZoom;
	PlayerWeaponMode.MinZoom = minZoom;
	PlayerWeaponMode.Duration = 0.0f;
}

void
CCamera::ClearPlayerWeaponMode(void)
{
	SetMotionBlur(TimeCycle_GetBlurRed(), TimeCycle_GetBlurGreen(), TimeCycle_GetBlurBlue(), m_motionBlur, MOTION_BLUR_LIGHT_SCENE);
	PlayerWeaponMode.Mode = 0;
	PlayerWeaponMode.MaxZoom = 1;
	PlayerWeaponMode.MinZoom = -1;
	PlayerWeaponMode.Duration = 0.0f;
}

void
CCamera::UpdateAimingCoors(CVector const &coors)
{
	m_cvecAimingTargetCoors = coors;
}

bool
CCamera::Find3rdPersonCamTargetVector(float dist, CVector pos, CVector &source, CVector &target)
{
	if(CPad::GetPad(0)->GetLookBehindForPed()){
		source = pos;
		target = dist*Cams[ActiveCam].CamTargetEntity->GetForward() + source;
		return false;
	}else{
		float angleX = DEGTORAD((m_f3rdPersonCHairMultX-0.5f) * 1.8f * 0.5f * Cams[ActiveCam].FOV * Draw_GetAspectRatio());
		float angleY = DEGTORAD((0.5f-m_f3rdPersonCHairMultY) * 1.8f * 0.5f * Cams[ActiveCam].FOV);
		source = Cams[ActiveCam].Source;
		target = Cams[ActiveCam].Front;
		target += Cams[ActiveCam].Up * Tan(angleY);
		target += CrossProduct(Cams[ActiveCam].Front, Cams[ActiveCam].Up) * Tan(angleX);
		target.Normalise();
		source += DotProduct(pos - source, target)*target;
		target = dist*target + source;
		return true;
	}
}

float
CCamera::Find3rdPersonQuickAimPitch(void)
{
	// Delegate to the C implementation
	return CameraMath_Find3rdPersonQuickAimPitch(Cams[ActiveCam].Front.z, m_f3rdPersonCHairMultY, Cams[ActiveCam].FOV);
}

bool
CCamera::Using1stPersonWeaponMode(void)
{
	// Delegate to the C implementation
	return CameraMath_Using1stPersonWeaponMode(PlayerWeaponMode.Mode);
}


void
CCamera::SetRwCamera(RwCamera *cam)
{
	m_pRwCamera = cam;
	m_viewMatrix.Attach(RwCameraGetViewMatrix(m_pRwCamera), false);
	// Use the complete C motion-blur owner and its live shared state
	MBlur_MotionBlurOpen(m_pRwCamera);
}

void
CCamera::CalculateDerivedValues(void)
{
	m_cameraMatrix = Invert(GetMatrix());

	float hfov = DEGTORAD(Draw_GetScaledFOV()/2.0f);
	Draw_CalculateAspectRatio();
	// Delegate the normals of the planes of the frustum to the C implementation
	float frustumNormals[4][3];
	Camera_FrustumNormals(hfov, SCREEN_ASPECT_RATIO, frustumNormals);
	for(int i = 0; i < 4; i++)
		m_vecFrustumNormals[i] = CVector(frustumNormals[i][0], frustumNormals[i][1], frustumNormals[i][2]);

	if(GetForward().x == 0.0f && GetForward().y == 0.0f)
		GetForward().x = 0.0001f;
	else
		Orientation = Atan2(GetForward().x, GetForward().y);

	// Delegate the normalised direction on the ground to the C implementation
	Camera_FrontNormalised(GetForward().x, GetForward().y, &CamFrontXNorm, &CamFrontYNorm);
}

bool
CCamera::IsPointVisible(const CVector &center, const CMatrix *mat)
{
	// Delegate to the C implementation
	VectorMath3 v = {center.x, center.y, center.z};
	return CameraMath_IsPointVisible((const VectorMath3*)m_vecFrustumNormals, v, mat->f);
}

bool
CCamera::IsSphereVisible(const CVector &center, float radius, const CMatrix *mat)
{
	// Delegate to the C implementation
	VectorMath3 v = {center.x, center.y, center.z};
	return CameraMath_IsSphereVisible((const VectorMath3*)m_vecFrustumNormals, v, radius, mat->f);
}

bool
CCamera::IsSphereVisible(const CVector &center, float radius)
{
	return IsSphereVisible(center, radius, &GetCameraMatrix());
}

bool
CCamera::IsBoxVisible(CVUVECTOR *box, const CMatrix *mat)
{
	// Delegate to the C implementation, the corners are plain xyz triples in the non PS2 vector
	VectorMath3 corners[8];
	for(int i = 0; i < 8; i++){
		corners[i].x = box[i].x;
		corners[i].y = box[i].y;
		corners[i].z = box[i].z;
	}
	bool visible = CameraMath_IsBoxVisible((const VectorMath3*)m_vecFrustumNormals, corners, mat->f);
	// The caller sees the corners transformed in place like before
	for(int i = 0; i < 8; i++){
		box[i].x = corners[i].x;
		box[i].y = corners[i].y;
		box[i].z = corners[i].z;
	}
	return visible;
}



CCamPathSplines::CCamPathSplines(void)
{
	m_arr_PathData = nil;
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
void Camera_ClearPlayerWeaponMode(void) { TheCamera.ClearPlayerWeaponMode(); }
void Camera_SetNewPlayerWeaponMode(int16 mode, int16 minZoom, int16 maxZoom) { TheCamera.SetNewPlayerWeaponMode(mode, minZoom, maxZoom); }
int16 Camera_GetPlayerWeaponModeMode(void) { return TheCamera.PlayerWeaponMode.Mode; }
void Camera_UpdateAimingCoors(const CVector *coors) { TheCamera.UpdateAimingCoors(*coors); }
float Camera_Find3rdPersonQuickAimPitch(void) { return TheCamera.Find3rdPersonQuickAimPitch(); }
bool Camera_GetJustJumpedOutOf1stPersonBecauseOfTarget(void) { return TheCamera.m_bJustJumpedOutOf1stPersonBecauseOfTarget; }
bool Camera_Cam0Using3rdPersonMouseCam(void) { return TheCamera.Cams[0].Using3rdPersonMouseCam(); }
CVector *Camera_GetActiveCamUpPtr(void) { return &TheCamera.Cams[TheCamera.ActiveCam].Up; }
float Camera_GetActiveCamFOV(void) { return TheCamera.Cams[TheCamera.ActiveCam].FOV; }
void Camera_AddActiveCamBetaAlpha(float beta, float alpha) { TheCamera.Cams[TheCamera.ActiveCam].Beta += beta; TheCamera.Cams[TheCamera.ActiveCam].Alpha += alpha; }
void Camera_Find3rdPersonCamTargetVector(float dist, const CVector *pos, CVector *source, CVector *target) { TheCamera.Find3rdPersonCamTargetVector(dist, *pos, *source, *target); }
//- rouz edit (Claude)
void Camera_SetActiveCamResetStatics(bool reset) { TheCamera.Cams[TheCamera.ActiveCam].ResetStatics = reset; }
void Camera_SetActiveCamMode(int16 mode) { TheCamera.Cams[TheCamera.ActiveCam].Mode = mode; }
CEntity *Camera_GetActiveCamTargetEntity(void) { return TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity; }
const CVector *Camera_GetActiveCamSourceBeforeLookBehindPtr(void) { return &TheCamera.Cams[TheCamera.ActiveCam].SourceBeforeLookBehind; } // rouz edit (Claude)
void Camera_SetActiveCamTargetEntity(CEntity *entity) { TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity = entity; }

float Camera_GetCarZoomIndicator(void) { return TheCamera.CarZoomIndicator; }
bool Camera_GetActiveCamLookingLRB(void) { CCam &cam = TheCamera.Cams[TheCamera.ActiveCam]; return cam.LookingLeft || cam.LookingRight || cam.LookingBehind; }
int Camera_GetActiveCamLookBits(void) { CCam &cam = TheCamera.Cams[TheCamera.ActiveCam]; return (cam.LookingLeft ? 1 : 0) | (cam.LookingRight ? 2 : 0) | (cam.LookingBehind ? 4 : 0); } // rouz edit (Claude)
int Camera_GetLookDirection(void) { return TheCamera.GetLookDirection(); } // rouz edit (Claude)
bool Camera_GetObbeCinematicCarCamOn(void) { return TheCamera.m_bObbeCinematicCarCamOn; } // rouz edit (Claude)
#ifdef FREE_CAM
bool Camera_GetFreeCam(void) { return CCamera::bFreeCam; } // rouz edit (Claude)
#endif
void Camera_SetVehicleSuspenHigh(bool high) { TheCamera.m_bVehicleSuspenHigh = high; } // rouz edit (Claude)
//+ rouz edit (Claude): the garage the camera is in, for the C garage code
void Camera_SetGarageWeAreIn(CGarageData *garage) { TheCamera.pToGarageWeAreIn = garage; }
void Camera_SetGarageWeAreInForHackAvoidFirstPerson(CGarageData *garage) { TheCamera.pToGarageWeAreInForHackAvoidFirstPerson = garage; }
RwCamera *Camera_GetRwCamera(void) { return TheCamera.m_pRwCamera; } // rouz edit (Claude)
bool Camera_GetInATunnelAndABigVehicle(void) { return TheCamera.m_bInATunnelAndABigVehicle; } // rouz edit (Claude)
//- rouz edit (Claude)
bool Camera_ActiveCamUsing3rdPersonMouseCam(void) { return TheCamera.Cams[TheCamera.ActiveCam].Using3rdPersonMouseCam(); }
bool Camera_GetPlayerIsInGarage(void) { return TheCamera.m_bPlayerIsInGarage; }
float Camera_Get3rdPersonCHairMultX(void) { return TheCamera.m_f3rdPersonCHairMultX; }
float Camera_Get3rdPersonCHairMultY(void) { return TheCamera.m_f3rdPersonCHairMultY; }
float Camera_GetScreenReductionPercentage(void) { return TheCamera.m_ScreenReductionPercentage; }
//+ rouz edit (Claude)
void Camera_UpdateViewMatrix(void) { TheCamera.m_viewMatrix.Update(); }
void Camera_ProcessMusicFade(void) { TheCamera.ProcessMusicFade(); }
bool Camera_GetFadeTargetIsSplashScreen(void) { return TheCamera.m_FadeTargetIsSplashScreen; }
void Camera_GetScreenRect(CRect *rect) { TheCamera.GetScreenRect(*rect); }
void Camera_SetMotionBlurAlpha(int a) { TheCamera.SetMotionBlurAlpha(a); }
void Camera_RenderMotionBlur(void) { TheCamera.RenderMotionBlur(); }
void Camera_GetBlurColour(int *r, int *g, int *b) { *r = TheCamera.m_BlurRed; *g = TheCamera.m_BlurGreen; *b = TheCamera.m_BlurBlue; }
int Camera_GetMotionBlur(void) { return TheCamera.m_motionBlur; }
//- rouz edit (Claude)
float Camera_GetPedZoomIndicator(void) { return TheCamera.PedZoomIndicator; }
void Camera_SetCarZoomIndicator(float f) { TheCamera.CarZoomIndicator = f; }
void Camera_SetPedZoomIndicator(float f) { TheCamera.PedZoomIndicator = f; }

void
Camera_SetTargetEntityNotPlayer(CEntity *entity)
{
	TheCamera.pTargetEntity = entity;
	TheCamera.m_bLookingAtPlayer = false;
}

void
Camera_GetPosition(CVector *out)
{
	*out = TheCamera.GetPosition();
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
int32
Camera_GetBlurType(void)
{
	return TheCamera.m_BlurType;
}

void
Camera_SetMotionBlur(int32 r, int32 g, int32 b, int32 a, int32 type)
{
	TheCamera.SetMotionBlur(r, g, b, a, type);
}

float
Camera_GetForwardZ(void)
{
	return TheCamera.GetForward().z;
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
void
Camera_GetForward(CVector *out)
{
	*out = TheCamera.GetForward();
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
void
Camera_GetGameCamPosition(CVector *out)
{
	*out = TheCamera.GetGameCamPosition();
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
void
Camera_TakeControl(CEntity *target, int16 mode, int16 typeOfSwitch, int32 controller)
{
	TheCamera.TakeControl(target, mode, typeOfSwitch, controller);
}

void
Camera_SetZoomValueCamStringScript(int16 dist)
{
	TheCamera.SetZoomValueCamStringScript(dist);
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
void
Camera_DrawBordersForWideScreen(void)
{
	TheCamera.DrawBordersForWideScreen();
}

void
Camera_SetWideScreenOn(void)
{
	TheCamera.SetWideScreenOn();
}

void
Camera_SetWideScreenOff(void)
{
	TheCamera.SetWideScreenOff();
}

void Camera_LoadPathSplines(int file) { TheCamera.LoadPathSplines(file); }
uint32 Camera_GetCutSceneFinishTime(void) { return TheCamera.GetCutSceneFinishTime(); }
void Camera_FinishCutscene(void) { TheCamera.FinishCutscene(); }
void Camera_SetCamCutSceneOffSet(const CVector *pos) { TheCamera.SetCamCutSceneOffSet(*pos); }
void Camera_TakeControlWithSpline(int16 typeOfSwitch) { TheCamera.TakeControlWithSpline(typeOfSwitch); }
void Camera_RestoreWithJumpCut(void) { TheCamera.RestoreWithJumpCut(); }
void Camera_DeleteCutSceneCamDataMemory(void) { TheCamera.DeleteCutSceneCamDataMemory(); }
float Camera_GetPositionAlongSpline(void) { return TheCamera.GetPositionAlongSpline(); }
const CVector *Camera_GetPositionPtr(void) { return &TheCamera.GetPosition(); }
bool Camera_IsWorldViewerBeingUsed(void) { return TheCamera.WorldViewerBeingUsed; } // rouz edit (Claude)
//- rouz edit (Claude)

//+ rouz edit (Claude)
bool
Camera_IsSphereVisible(const CVector *center, float radius)
{
	return TheCamera.IsSphereVisible(*center, radius);
}

// Whether a sphere is visible from the given camera matrix, for the C files
bool
Camera_IsSphereVisibleMat(const CVector *center, float radius, const CMatrix *mat)
{
	return TheCamera.IsSphereVisible(*center, radius, mat);
}

// Whether the camera is in a first person weapon mode, for the C files
bool
Camera_Using1stPersonWeaponMode(void)
{
	return TheCamera.Using1stPersonWeaponMode();
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
void
Camera_CamShake(float strength, float x, float y, float z)
{
	TheCamera.CamShake(strength, x, y, z);
}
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
	return &TheCamera.GetMatrix();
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
bool
Camera_GetLookingForwardFirstPerson(void)
{
	return TheCamera.GetLookingForwardFirstPerson();
}

bool
Camera_GetLookingLRBFirstPerson(void)
{
	return TheCamera.GetLookingLRBFirstPerson();
}

float
Camera_GetCameraAverageSpeed(void)
{
	return TheCamera.m_CameraAverageSpeed;
}

//+ rouz edit (Claude)
bool
Camera_GetJustSwitchedStatus(void)
{
	return TheCamera.Get_Just_Switched_Status();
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
void
Camera_SetFadeColour(uint8 r, uint8 g, uint8 b)
{
	TheCamera.SetFadeColour(r, g, b);
}

void
Camera_Fade(float timeout, int16 direction)
{
	TheCamera.Fade(timeout, direction);
}

//+ rouz edit (Claude)
void
Camera_ProcessFade(void)
{
	TheCamera.ProcessFade();
}

void Camera_Init(void) { TheCamera.Init(); }
void Camera_Process(void) { TheCamera.Process(); }
void Camera_SetRwCamera(RwCamera *camera) { TheCamera.SetRwCamera(camera); }
void Camera_SetActiveCamDistance(float distance) { TheCamera.Cams[TheCamera.ActiveCam].Distance = distance; }
//- rouz edit (Claude)

void
Camera_SetCamShakeForce(float force)
{
	TheCamera.m_fCamShakeForce = force;
}

void
Camera_SetCameraDirectlyInFrontForFollowPed_CamOnAString(void)
{
	TheCamera.SetCameraDirectlyInFrontForFollowPed_CamOnAString();
}

//+ rouz edit (Claude)
void
Camera_SetCameraDirectlyBehindForFollowPed_CamOnAString(void)
{
	TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
}

void
Camera_SetZoomValueFollowPedScript(int16 dist)
{
	TheCamera.SetZoomValueFollowPedScript(dist);
}

bool
Camera_GetUseMouse3rdPerson(void)
{
	return CCamera::m_bUseMouse3rdPerson;
}
//- rouz edit (Claude)

void
Camera_Restore(void)
{
	TheCamera.Restore();
}

//+ rouz edit (Claude)
void
Camera_TakeControlNoEntity(const CVector *position, int16 typeOfSwitch, int32 controller)
{
	TheCamera.TakeControlNoEntity(*position, typeOfSwitch, controller);
}

void
Camera_SetCamPositionForFixedMode(const CVector *source, const CVector *upOffset)
{
	TheCamera.SetCamPositionForFixedMode(*source, *upOffset);
}

bool
Camera_GetFading(void)
{
	return TheCamera.GetFading();
}

void
Camera_SetNearClipScript(float clip)
{
	TheCamera.SetNearClipScript(clip);
}

void
Camera_SetIgnoreFadingStuffForMusic(bool ignore)
{
	TheCamera.m_bIgnoreFadingStuffForMusic = ignore;
}

void
Camera_SetParametersForScriptInterpolation(float stopMoving, float catchUp, int32 time)
{
	TheCamera.SetParametersForScriptInterpolation(stopMoving, catchUp, time);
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
int32
Camera_GetScreenFadeStatus(void)
{
	return TheCamera.GetScreenFadeStatus();
}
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
	return TheCamera.GetCameraMatrix().f;
}
//- rouz edit (Claude)

//+ rouz edit (Claude)
// The camera state that the replay records, restores and drives, for Replay.c
CMatrix *
Camera_GetMatrixMutable(void)
{
	return &TheCamera.GetMatrix();
}

void
Camera_CopyMatrixToRwFrame(void)
{
	RwMatrix *pm = RwFrameGetMatrix(RwCameraGetFrame(TheCamera.m_pRwCamera));
	pm->pos = TheCamera.GetPosition();
	pm->at = TheCamera.GetForward();
	pm->up = TheCamera.GetUp();
	pm->right = TheCamera.GetRight();
}

void
Camera_CalculateDerivedValuesAndUpdateRwFrame(void)
{
	TheCamera.CalculateDerivedValues();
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
