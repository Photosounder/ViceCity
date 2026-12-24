//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#include "common.h"
#include "CollisionVector_native.h"

#include "main.h"
#include "Draw.h"
#include "World.h"
#include "Vehicle.h"
#include "Automobile.h"
#include "Boat.h"
#include "Bones.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "PlayerSwim.h" // rouz edit (Claude)
#include "CopPed.h"
#include "RpAnimBlend.h"
#include "ControllerConfig.h"
#include "Pad.h"
#include "Frontend.h"
#include "General.h"
#include "Timecycle.h"
#include "Renderer.h"
#include "Shadows.h"
#include "Hud.h"
#include "ZoneCull.h"
#include "SurfaceTable.h"
#include "WaterLevel.h"
#include "MBlur.h"
#include "SceneEdit.h"
#include "Debug.h"
#include "Camera.h"
#include "CameraMath.h"
#include "DMAudio.h"
#include "Bike.h"
#include "Pickups.h"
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

//+ rouz edit (Claude)
#include "HandlingMgr.h"
#include "PedIK.h"

// Moves an entity, as CPlaceable::SetPosition
static void SetEntityPos(void *e, CVector v) { CMatrix *m = MAT(e); m->px = v.x; m->py = v.y; m->pz = v.z; }

// The speed of a point of a physical, as CPhysical::GetSpeed
static CVector PhysSpeed(void *e, CVector r) { CVector o; Physical_GetSpeedAt((CEntity*)e, &r, &o); return o; }

// CVector::Heading
static float VHeading(CVector v) { return Atan2(-v.x, v.y); }
//- rouz edit (Claude)
//+ rouz edit (Claude)
#include <rphanim.h>
#include "BikeLayout.h"
#define BIKE(e) (&((CBikeStruct*)ENTCHK(e, ENTCHK_BIKE))->bike) // rouz edit (Claude)

// The rows of an entity's matrix, under names that locals don't hide
static CVector EntForward(void *e) { CMatrix *m = MAT(e); return V3(m->fx, m->fy, m->fz); }
static CVector EntUp(void *e) { CMatrix *m = MAT(e); return V3(m->ux, m->uy, m->uz); }
static CVector EntRight(void *e) { CMatrix *m = MAT(e); return V3(m->rx, m->ry, m->rz); }
#define EntForwardP(e) ((CVector*)&MAT(e)->fx)
#define EntUpP(e) ((CVector*)&MAT(e)->ux)
#define EntRightP(e) ((CVector*)&MAT(e)->rx)
#define EntityPosP(e) ((CVector*)&MAT(e)->px)

// A temporary vector to point at, for a reference parameter
#define VTMP(v) ((CVector[1]){ v })

// The entity's matrix times a vector
static CVector MatTimes(void *e, CVector v) { return VectorMath_MatrixTimesVector((const float (*)[4])MAT(e)->f, v); }

// The water level at a point, as CWaterLevel::GetWaterLevel
static bool WaterLevelAt(CVector v, float *level, bool dontCheckZ) { return WaterLevel_GetWaterLevelXYZ(v.x, v.y, v.z, level, dontCheckZ); }

// CVehicleModelInfo::GetFrontSeatPosn
static CVector FrontSeatPosn(VehicleModelInfoC *mi) { return mi->m_vehicleType == VEHICLE_TYPE_BOAT ? mi->m_positions[BOAT_POS_FRONTSEAT] : mi->m_positions[CAR_POS_FRONTSEAT]; }
//- rouz edit (Claude)

//+ rouz edit (Claude)
// The CCam members, as C functions on a cam
void Cam_Init(CCam *cam);
void Cam_Process(CCam *cam);
void Cam_ProcessSpecialHeightRoutines(CCam *cam);
void Cam_GetVectorsReadyForRW(CCam *cam);
bool Cam_GetBoatLook_L_R_HeightOffset(CCam *cam, float *Offset);
void Cam_LookBehind(CCam *cam);
void Cam_LookLeft(CCam *cam);
void Cam_LookRight(CCam *cam);
void Cam_ClipIfPedInFrontOfPlayer(CCam *cam);
void Cam_KeepTrackOfTheSpeed(CCam *cam, const CVector *source, const CVector *target, const CVector *up, float alpha, float beta, float fov);
bool Cam_Using3rdPersonMouseCam(CCam *cam);
bool Cam_GetWeaponFirstPersonOn(CCam *cam);
bool Cam_IsTargetInWater(CCam *cam, const CVector *CamCoors);
void Cam_PrintMode(CCam *cam);
CVector Cam_DoAverageOnVector(CCam *cam, const CVector *vec);
void Cam_Process_FollowPed(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float unused1, float unused2);
void Cam_Process_FollowPedWithMouse(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float unused3, float unused4);
void Cam_Process_BehindCar(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float unused5, float unused6);
void Cam_WorkOutCamHeight(CCam *cam, const CVector *TargetCoors, float TargetOrientation, float TargetHeight);
bool Cam_RotCamIfInFrontCar(CCam *cam, CVector *TargetCoors, float TargetOrientation);
void Cam_Process_Cam_On_A_String(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float unused7, float unused8);
void Cam_Cam_On_A_String_Unobscured(CCam *cam, const CVector *TargetCoors, float BaseDist);
void Cam_FixCamWhenObscuredByVehicle(CCam *cam, const CVector *TargetCoors);
void Cam_Process_TopDown(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float SpeedVar, float TargetSpeedVar);
void Cam_AvoidWallsTopDownPed(CCam *cam, const CVector *TargetCoors, const CVector *Offset, float *Adjuster, float *AdjusterSpeed, float yDistLimit);
void Cam_Process_TopDownPed(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float unused9, float unused10);
void Cam_Process_Rocket(CCam *cam, const CVector *CameraTarget, float unused11, float unused12, float unused13);
void Cam_Process_M16_1stPerson(CCam *cam, const CVector *CameraTarget, float unused14, float unused15, float unused16);
void Cam_Process_1stPerson(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float SpeedVar, float TargetSpeedVar);
void Cam_Process_1rstPersonPedOnPC(CCam *cam, const CVector *unused17, float TargetOrientation, float unused18, float unused19);
void Cam_Process_Sniper(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float unused20, float unused21);
void Cam_Process_Syphon(CCam *cam, const CVector *CameraTarget, float unused22, float unused23, float unused24);
void Cam_Process_Syphon_Crim_In_Front(CCam *cam, const CVector *CameraTarget, float unused25, float unused26, float unused27);
void Cam_Process_BehindBoat(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float unused28, float unused29);
void Cam_Process_Fight_Cam(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float unused30, float unused31);
void Cam_Process_FlyBy(CCam *cam, const CVector *unused32, float unused33, float unused34, float unused35);
bool Cam_Process_WheelCam(CCam *cam, const CVector *unused36, float unused37, float unused38, float unused39);
void Cam_Process_Fixed(CCam *cam, const CVector *CameraTarget, float unused40, float unused41, float unused42);
void Cam_Process_LightHouse(CCam *cam, const CVector *CameraTarget, float unused43, float unused44, float unused45);
void Cam_Process_Player_Fallen_Water(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float unused46, float unused47);
void Cam_Process_SpecialFixedForSyphon(CCam *cam, const CVector *CameraTarget, float unused48, float unused49, float unused50);
void Cam_Process_Debug(CCam *cam, const CVector *unused51, float unused52, float unused53, float unused54);
void Cam_Process_Debug(CCam *cam, const CVector *unused55, float unused56, float unused57, float unused58);
void Cam_Process_Editor(CCam *cam, const CVector *unused59, float unused60, float unused61, float unused62);
void Cam_Process_ModelView(CCam *cam, const CVector *CameraTarget, float unused63, float unused64, float unused65);
void Cam_ProcessPedsDeadBaby(CCam *cam);
bool Cam_GetLookAlongGroundPos(CCam *cam, CEntity *Target, CPed *Cop, CVector *TargetCoors, CVector *SourceOut);
bool Cam_GetLookFromLampPostPos(CCam *cam, CEntity *Target, CPed *Cop, CVector *TargetCoors, CVector *SourceOut);
bool Cam_GetLookOverShoulderPos(CCam *cam, CEntity *Target, CPed *Cop, CVector *TargetCoors, CVector *SourceOut);
bool Cam_ProcessArrestCamOne(CCam *cam);
bool Cam_ProcessArrestCamTwo(CCam *cam);
void Cam_Process_FollowPed_Rotation(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float unused66, float unused67);
void Cam_Process_FollowCar_SA(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float unused68, float unused69);
//- rouz edit (Claude)

bool PrintDebugCode = false;
int16 DebugCamMode;


#ifdef FREE_CAM
bool Camera_bFreeCam = false;
int nPreviousMode = -1;
#endif

static CVector
NormalisedDifference(CVector a, CVector b)
{
	CVector out;

	Camera_NormalisedDifference(&a, &b, &out);
	return V3(out.x, out.y, out.z);
}

static CVector
NormalisedHorizontal(CVector v)
{
	CVector out;

	General_NormalisedHorizontal(&v, &out);
	return V3(out.x, out.y, out.z);
}

void
Cam_Init(CCam *cam)
{
	cam->Mode = CAMERA_MODE_FOLLOWPED;
	cam->Front = V3(0.0f, 0.0f, -1.0f);
	cam->Up = V3(0.0f, 0.0f, 1.0f);
	cam->Rotating = false;
	cam->m_iDoCollisionChecksOnFrameNum = 1;
	cam->m_iDoCollisionCheckEveryNumOfFrames = 9;
	cam->m_iFrameNumWereAt = 0;
	cam->m_bCollisionChecksOn = false;
	cam->m_fRealGroundDist = 0.0f;
	cam->BetaSpeed = 0.0f;
	cam->AlphaSpeed = 0.0f;
	cam->DistanceSpeed = 0.0f;
	cam->f_max_role_angle = DEGTORAD(5.0f);
	cam->Distance = 30.0f;
	cam->DistanceSpeed = 0.0f;
	cam->m_pLastCarEntered = nil;
	cam->m_pLastPedLookedAt = nil;
	cam->ResetStatics = true;
	cam->Beta = 0.0f;
	cam->m_fTilt = 0.0f;
	cam->m_fTiltSpeed = 0.0f;
	cam->m_bFixingBeta = false;
	cam->CA_MIN_DISTANCE = 0.0f;
	cam->CA_MAX_DISTANCE = 0.0f;
	cam->LookingBehind = false;
	cam->LookingLeft = false;
	cam->LookingRight = false;
	cam->m_fPlayerInFrontSyphonAngleOffSet = DEGTORAD(20.0f);
	cam->m_fSyphonModeTargetZOffSet = 0.5f;
	cam->m_fRadiusForDead = 1.5f;
	cam->DirectionWasLooking = LOOKING_FORWARD;
	cam->LookBehindCamWasInFront = false;
	cam->f_Roll = 0.0f;
	cam->f_rollSpeed = 0.0f;
	cam->m_fCloseInPedHeightOffset = 0.0f;
	cam->m_fCloseInPedHeightOffsetSpeed = 0.0f;
	cam->m_fCloseInCarHeightOffset = 0.0f;
	cam->m_fCloseInCarHeightOffsetSpeed = 0.0f;
	cam->m_fPedBetweenCameraHeightOffset = 0.0f;
	cam->m_fTargetBeta = 0.0f;
	cam->m_fBufferedTargetBeta = 0.0f;
	cam->m_fBufferedTargetOrientation = 0.0f;
	cam->m_fBufferedTargetOrientationSpeed = 0.0f;
	cam->m_fDimensionOfHighestNearCar = 0.0f;
}

float PLAYERPED_LEVEL_SMOOTHING_CONST_INV = 0.6f;
float PLAYERPED_TREND_SMOOTHING_CONST_INV = 0.8f;

void
Cam_Process(CCam *cam)
{
	CVector CameraTarget;
	float TargetSpeedVar = 0.0f;
	float TargetOrientation = 0.0f;

	static CVector SmoothedPos = { 0.0f, 0.0f, 10000.0f };
	static CVector SmoothedSpeed = { 0.0f, 0.0f, 0.0f };

	if(cam->CamTargetEntity == nil)
		cam->CamTargetEntity = (CEntity*)TheCamera.pTargetEntity;

	cam->m_iFrameNumWereAt++;
	if(cam->m_iFrameNumWereAt > cam->m_iDoCollisionCheckEveryNumOfFrames)
		cam->m_iFrameNumWereAt = 1;
	cam->m_bCollisionChecksOn = cam->m_iFrameNumWereAt == cam->m_iDoCollisionChecksOnFrameNum;

	if(cam->m_bCamLookingAtVector){
		CameraTarget = cam->m_cvecCamFixedModeVector;
	}else if((ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_VEHICLE)){
		CameraTarget = EntityPos(cam->CamTargetEntity);

		// Delegate the angle of the vector to the C implementation
		TargetOrientation = Camera_BetaOfVector(EntForward(cam->CamTargetEntity).x, EntForward(cam->CamTargetEntity).y);

		// Delegate the speed variables to the C implementation
		cam->SpeedVar = Camera_VehicleSpeedVar(EntForward(cam->CamTargetEntity).x, EntForward(cam->CamTargetEntity).y,
			MOVESPEED(cam->CamTargetEntity).x, MOVESPEED(cam->CamTargetEntity).y, cam->SpeedVar, &TargetSpeedVar);
	}else{
		if(cam->CamTargetEntity == (CEntity*)FindPlayerPed()){ // rouz edit (Claude)
			// Some fancy smoothing of player position and speed
			// Delegate the smoothing factors to the C implementation
			float LevelSmoothing = Camera_SmoothingFactor(PLAYERPED_LEVEL_SMOOTHING_CONST_INV, (*Timer_GetTimeStep()));
			float TrendSmoothing = Camera_SmoothingFactor(PLAYERPED_TREND_SMOOTHING_CONST_INV, (*Timer_GetTimeStep()));

			CVector NewSmoothedPos, NewSmoothedSpeed;
			if(VMagSqr(VSub(SmoothedPos, EntityPos(cam->CamTargetEntity))) > SQR(3.0f) || (*Timer_GetTimeStep()) < 0.2f || Cam_Using3rdPersonMouseCam(cam)){ // rouz edit (Claude)
				// Reset values
				NewSmoothedPos = EntityPos(cam->CamTargetEntity);
				NewSmoothedSpeed = V3(0.0f, 0.0f, 0.0f);
			}else{
				NewSmoothedPos = VAdd(VScale(EntityPos(cam->CamTargetEntity), LevelSmoothing), VScale(VAdd(SmoothedPos, VScale(SmoothedSpeed, (*Timer_GetTimeStep()))), (1.0f - LevelSmoothing))); // rouz edit (Claude)
				NewSmoothedSpeed = VAdd(VDiv(VScale(VSub(NewSmoothedPos, SmoothedPos), TrendSmoothing), (*Timer_GetTimeStep())), VScale(SmoothedSpeed, (1.0f - TrendSmoothing))); // rouz edit (Claude)
			}
			   
			CameraTarget = NewSmoothedPos;
			SmoothedPos = NewSmoothedPos;
			SmoothedSpeed = NewSmoothedSpeed;
		}else
			CameraTarget = EntityPos(cam->CamTargetEntity);

		// Delegate the angle of the vector to the C implementation
		TargetOrientation = Camera_BetaOfVector(EntForward(cam->CamTargetEntity).x, EntForward(cam->CamTargetEntity).y);
		TargetSpeedVar = 0.0f;
		cam->SpeedVar = 0.0f;
	}

	switch(cam->Mode){
	case CAMERA_MODE_TOPDOWN:
	case CAMERA_MODE_GTACLASSIC:
	//	Process_TopDown(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case CAMERA_MODE_BEHINDCAR:
		Cam_Process_BehindCar(cam, &CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CAMERA_MODE_FOLLOWPED:
#ifdef PC_PLAYER_CONTROLS
		if(Camera_m_bUseMouse3rdPerson)
			Cam_Process_FollowPedWithMouse(cam, &CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		else
#endif
#ifdef FREE_CAM
			if(Camera_bFreeCam)
				Cam_Process_FollowPed_Rotation(cam, &CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
			else
#endif
			Cam_Process_FollowPed(cam, &CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
//	case MODE_AIMING:
	case CAMERA_MODE_DEBUG:
		Cam_Process_Debug(cam, &CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CAMERA_MODE_SNIPER:
	case CAMERA_MODE_CAMERA:
		Cam_Process_Sniper(cam, &CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CAMERA_MODE_ROCKETLAUNCHER:
		Cam_Process_Rocket(cam, &CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CAMERA_MODE_MODELVIEW:
		Cam_Process_ModelView(cam, &CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
//	case MODE_BILL:
	case CAMERA_MODE_SYPHON:
		Cam_Process_Syphon(cam, &CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CAMERA_MODE_CIRCLE:
//		Process_Circle(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
//	case MODE_CHEESYZOOM:
	case CAMERA_MODE_WHEELCAM:
		Cam_Process_WheelCam(cam, &CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CAMERA_MODE_FIXED:
		Cam_Process_Fixed(cam, &CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CAMERA_MODE_1STPERSON:
		Cam_Process_1stPerson(cam, &CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CAMERA_MODE_FLYBY:
		Cam_Process_FlyBy(cam, &CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CAMERA_MODE_CAM_ON_A_STRING:
#ifdef FREE_CAM
		if(Camera_bFreeCam && !Vehicle_bCheat5)
			Cam_Process_FollowCar_SA(cam, &CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		else
#endif
			Cam_Process_Cam_On_A_String(cam, &CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
//	case MODE_REACTION:
//	case MODE_FOLLOW_PED_WITH_BIND:
//	case MODE_CHRIS:
	case CAMERA_MODE_BEHINDBOAT:
#ifdef FREE_CAM
		if (Camera_bFreeCam)
			Cam_Process_FollowCar_SA(cam, &CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		else
#endif
			Cam_Process_BehindBoat(cam, &CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CAMERA_MODE_PLAYER_FALLEN_WATER:
		Cam_Process_Player_Fallen_Water(cam, &CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
//	case MODE_CAM_ON_TRAIN_ROOF:
//	case MODE_CAM_RUNNING_SIDE_TRAIN:
//	case MODE_BLOOD_ON_THE_TRACKS:
//	case MODE_IM_THE_PASSENGER_WOOWOO:
	case CAMERA_MODE_SYPHON_CRIM_IN_FRONT:
		Cam_Process_Syphon_Crim_In_Front(cam, &CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CAMERA_MODE_PED_DEAD_BABY:
		Cam_ProcessPedsDeadBaby(cam);
		break;
//	case MODE_PILLOWS_PAPS:
//	case MODE_LOOK_AT_CARS:
	case CAMERA_MODE_ARRESTCAM_ONE:
		Cam_ProcessArrestCamOne(cam);
		break;
	case CAMERA_MODE_ARRESTCAM_TWO:
		Cam_ProcessArrestCamTwo(cam);
		break;
	case CAMERA_MODE_M16_1STPERSON:
	case CAMERA_MODE_HELICANNON_1STPERSON:
		Cam_Process_M16_1stPerson(cam, &CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CAMERA_MODE_SPECIAL_FIXED_FOR_SYPHON:
		Cam_Process_SpecialFixedForSyphon(cam, &CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CAMERA_MODE_FIGHT_CAM:
		Cam_Process_Fight_Cam(cam, &CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CAMERA_MODE_LIGHTHOUSE:
		Cam_Process_LightHouse(cam, &CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
	case CAMERA_MODE_TOP_DOWN_PED:
	//	Process_TopDownPed(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case CAMERA_MODE_SNIPER_RUNABOUT:
	case CAMERA_MODE_ROCKETLAUNCHER_RUNABOUT:
	case CAMERA_MODE_1STPERSON_RUNABOUT:
	case CAMERA_MODE_M16_1STPERSON_RUNABOUT:
	case CAMERA_MODE_FIGHT_CAM_RUNABOUT:
		Cam_Process_1rstPersonPedOnPC(cam, &CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
#ifdef GTA_SCENE_EDIT
	case CAMERA_MODE_EDITOR:
		Cam_Process_Editor(cam, &CameraTarget, TargetOrientation, cam->SpeedVar, TargetSpeedVar);
		break;
#endif
	default:
		cam->Source = V3(0.0f, 0.0f, 0.0f);
		cam->Front = V3(0.0f, 1.0f, 0.0f);
		cam->Up = V3(0.0f, 0.0f, 1.0f);
	}

#ifdef FREE_CAM
	nPreviousMode = cam->Mode;
#endif
	CVector TargetToCam = VSub(cam->Source, cam->m_cvecTargetCoorsForFudgeInter); // rouz edit (Claude)
	float DistOnGround = VMag2D(TargetToCam);
	cam->m_fTrueBeta = General_GetATanOfXY(TargetToCam.x, TargetToCam.y);
	cam->m_fTrueAlpha = General_GetATanOfXY(DistOnGround, TargetToCam.z);
	if(TheCamera.m_uiTransitionState == 0)
		Cam_KeepTrackOfTheSpeed(cam, &cam->Source, &cam->m_cvecTargetCoorsForFudgeInter, &cam->Up, cam->m_fTrueAlpha, cam->m_fTrueBeta, cam->FOV);

	// Look Behind, Left, Right
	cam->LookingBehind = false;
	cam->LookingLeft = false;
	cam->LookingRight = false;
	cam->SourceBeforeLookBehind = cam->Source;
	if(&TheCamera.Cams[TheCamera.ActiveCam] == cam){
		if((cam->Mode == CAMERA_MODE_CAM_ON_A_STRING || cam->Mode == CAMERA_MODE_1STPERSON || cam->Mode == CAMERA_MODE_BEHINDBOAT || cam->Mode == CAMERA_MODE_BEHINDCAR) &&
		   (ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_VEHICLE)){
			bool bDisableLR = cam->CamTargetEntity &&
				(Vehicle_GetAppearance((CVehicle*)cam->CamTargetEntity) == VEHICLE_APPEARANCE_HELI || ENT(cam->CamTargetEntity)->m_modelIndex == MI_RCBARON);
			if(Pad_GetLookBehindForCar(Pad_GetPad(0))){
				Cam_LookBehind(cam);
				if(cam->DirectionWasLooking != LOOKING_BEHIND)
					TheCamera.m_bJust_Switched = true;
				cam->DirectionWasLooking = LOOKING_BEHIND;
			}else if(bDisableLR){
				if(cam->DirectionWasLooking != LOOKING_FORWARD)
					TheCamera.m_bJust_Switched = true;
				cam->DirectionWasLooking = LOOKING_FORWARD;
			}else if(Pad_GetLookLeft(Pad_GetPad(0))){
				Cam_LookLeft(cam);
				if(cam->DirectionWasLooking != LOOKING_LEFT)
					TheCamera.m_bJust_Switched = true;
				cam->DirectionWasLooking = LOOKING_LEFT;
			}else if(Pad_GetLookRight(Pad_GetPad(0))){
				Cam_LookRight(cam);
				if(cam->DirectionWasLooking != LOOKING_RIGHT)
					TheCamera.m_bJust_Switched = true;
				cam->DirectionWasLooking = LOOKING_RIGHT;
			}else{
				if(cam->DirectionWasLooking != LOOKING_FORWARD)
					TheCamera.m_bJust_Switched = true;
				cam->DirectionWasLooking = LOOKING_FORWARD;
			}
		}
		if(cam->Mode == CAMERA_MODE_FOLLOWPED && (ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_PED)){
			if(Pad_GetLookBehindForPed(Pad_GetPad(0))){
				Cam_LookBehind(cam);
				if(cam->DirectionWasLooking != LOOKING_BEHIND)
					TheCamera.m_bJust_Switched = true;
				cam->DirectionWasLooking = LOOKING_BEHIND;
			}else
				cam->DirectionWasLooking = LOOKING_FORWARD;
		}
	}

	if(cam->Mode == CAMERA_MODE_SNIPER || cam->Mode == CAMERA_MODE_ROCKETLAUNCHER || cam->Mode == CAMERA_MODE_M16_1STPERSON ||
	   cam->Mode == CAMERA_MODE_1STPERSON || cam->Mode == CAMERA_MODE_HELICANNON_1STPERSON || cam->Mode == CAMERA_MODE_CAMERA || Cam_GetWeaponFirstPersonOn(cam))
		Cam_ClipIfPedInFrontOfPlayer(cam);
}

// MaxSpeed is a limit of how fast the value is allowed to change. 1.0 = to Target in up to 1ms
// Acceleration is how fast the speed will change to MaxSpeed. 1.0 = to MaxSpeed in 1ms
void
WellBufferMe(float Target, float *CurrentValue, float *CurrentSpeed, float MaxSpeed, float Acceleration, bool IsAngle)
{
	float Delta = Target - *CurrentValue;

	if(IsAngle){
		// Delegate the wrap of the angle to the C implementation
		CameraMath_MakeAngleLessThan180(&Delta);
	}

	float TargetSpeed = Delta * MaxSpeed;
	// Add or subtract absolute depending on sign, genius!
//	if(TargetSpeed - *CurrentSpeed > 0.0f)
//		*CurrentSpeed += Acceleration * Abs(TargetSpeed - *CurrentSpeed) * (*Timer_GetTimeStep());
//	else
//		*CurrentSpeed -= Acceleration * Abs(TargetSpeed - *CurrentSpeed) * (*Timer_GetTimeStep());
	// Delegate the step of the buffered value to the C implementation
	Camera_BufferStep(CurrentValue, CurrentSpeed, TargetSpeed, Acceleration, (*Timer_GetTimeStep()));
}


void
Cam_ProcessSpecialHeightRoutines(CCam *cam)
{
	int i;
	bool StandingOnBoat = false;
	static bool PreviouslyFailedRoadHeightCheck = false;
	CVector CamToTarget, CamToPed;
	float DistOnGround, BetaAngle;
	CPed *Player;
	float PedZDist;
	CColPoint colPoint;

	CamToTarget = VSub(EntityPos(TheCamera.pTargetEntity), TheCamera.m_vecGameCamPos); // rouz edit (Claude)
	DistOnGround = VMag2D(CamToTarget);
	BetaAngle = General_GetATanOfXY(CamToTarget.x, CamToTarget.y);
	cam->m_bTheHeightFixerVehicleIsATrain = false;
	// CGeneral::GetATanOfXY(TheCamera.GetForward().x, TheCamera.GetForward().y);
	Player = (CPed*)World_Players[World_PlayerInFocus].m_pPed;

	if(DistOnGround > 10.0f)
		DistOnGround = 10.0f;

	if(cam->CamTargetEntity && (ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_PED)){
		if(PED(FindPlayerPed())->m_pCurSurface && (ENT(PED(FindPlayerPed())->m_pCurSurface)->m_type == ENTITY_TYPE_VEHICLE) &&
		   (VEH(PED(FindPlayerPed())->m_pCurSurface)->m_vehType == VEHICLE_TYPE_BOAT))
			StandingOnBoat = true;

		float FoundPedZ = -100.0f;

		// Move up the camera if there is a ped close to it
		if(cam->Mode == CAMERA_MODE_FOLLOWPED || cam->Mode == CAMERA_MODE_FIGHT_CAM || cam->Mode == CAMERA_MODE_PILLOWS_PAPS){
			// Find highest ped close to camera
			for(i = 0; i < PED(Player)->m_numNearPeds; i++){
				CPed *nearPed = PED(Player)->m_nearPeds[i];
				if(nearPed && PED(nearPed)->m_nPedState != PED_DEAD){
					CamToPed = VSub(EntityPos(nearPed), TheCamera.m_vecGameCamPos); // rouz edit (Claude)
					if(General_AbsBelow(CamToPed.z, 1.0f)){
						float DistSq = VMagSqr(CamToPed);
						if(DistSq < SQR(2.1f)){
							if(EntityPos(nearPed).z > FoundPedZ)
								FoundPedZ = EntityPos(nearPed).z;
						}else{
							float Dist = Sqrt(DistSq);
							CamToPed = VDiv(CamToPed, Dist); // rouz edit (Claude)
							// strange calculation
							CVector PlayerCamSpeed = VScale(cam->Front, VDot(cam->Front, MOVESPEED(Player))); // rouz edit (Claude)
							float SpeedDiff = VDot(VSub(PlayerCamSpeed, MOVESPEED(nearPed)), CamToPed); // rouz edit (Claude)
							// Delegate the check that the ped will block the view to the C implementation
							if(Camera_PedWillBlockView(Dist, SpeedDiff, cam->m_fPedBetweenCameraHeightOffset))
								if(EntityPos(nearPed).z > FoundPedZ)
									FoundPedZ = EntityPos(nearPed).z;
						}
					}
				}
			}

			if(FoundPedZ > -99.0f){
				float Offset = 0.0f;
				PedZDist = 0.0f;
				if(FoundPedZ > EntityPos(Player).z)
					PedZDist = FoundPedZ - EntityPos(Player).z;

				if(cam->Mode == CAMERA_MODE_FOLLOWPED){
					if(TheCamera.PedZoomIndicator == CAM_ZOOM_1 &&
					   PED(cam->CamTargetEntity)->m_nPedState != PED_ENTER_CAR &&
					   PED(cam->CamTargetEntity)->m_nPedState != PED_CARJACK)
						Offset = 0.45f + PedZDist;
					// BUG: overrides this ^ case
					if(TheCamera.PedZoomIndicator == CAM_ZOOM_2 || TheCamera.PedZoomIndicator == CAM_ZOOM_1)
						Offset = 0.35f + PedZDist;
					if(TheCamera.PedZoomIndicator == CAM_ZOOM_3)
						Offset = 0.25f + PedZDist;
					cam->m_fPedBetweenCameraHeightOffset = Offset + 1.3f;
				}else if(cam->Mode == CAMERA_MODE_FIGHT_CAM)
					cam->m_fPedBetweenCameraHeightOffset = PedZDist + 1.3f + 0.5f;
				else if(cam->Mode == CAMERA_MODE_PILLOWS_PAPS)
					cam->m_fPedBetweenCameraHeightOffset = PedZDist + 1.3f + 0.45f;
			}else{
				cam->m_fPedBetweenCameraHeightOffset = 0.0f;
			}
		}


		// Move camera up for vehicles in the way
		if(cam->m_bCollisionChecksOn && (cam->Mode == CAMERA_MODE_FOLLOWPED || cam->Mode == CAMERA_MODE_FIGHT_CAM)){
			bool FoundCar = false;
			CEntity *vehicle = nil;
			float TestDist = DistOnGround + 1.25f;
			float HighestCar = 0.0f;
			if(cam->m_fDimensionOfHighestNearCar > 0.0f)
				TestDist += 0.3f;
			CVector TestBase = EntityPos(cam->CamTargetEntity);
			CVector TestPoint;
			TestBase.z -= 0.15f;

			// Delegate the offset of the test point to the C implementation
			{
				float probeX, probeY;
				Camera_OrbitOffset(TestDist, BetaAngle, &probeX, &probeY);
				TestPoint = VSub(TestBase, V3(probeX, probeY, TestDist * 0.0f)); // rouz edit (Claude)
			}
			if(ProcessLineOfSight(EntityPos(cam->CamTargetEntity), TestPoint, &colPoint, &vehicle, false, true, false, false, false, false, false, false) &&
			   (ENT(vehicle)->m_type == ENTITY_TYPE_VEHICLE)){
				float height = CVOf(Box_GetSize(&EntityColModel(vehicle)->boundingBox)).z;
				FoundCar = true;
				HighestCar = height;
				if((VEH(vehicle)->m_vehType == VEHICLE_TYPE_TRAIN))
					cam->m_bTheHeightFixerVehicleIsATrain = true;
			}

			// Delegate the offset of the test point to the C implementation
			{
				float probeX, probeY;
				Camera_OrbitOffset(TestDist, BetaAngle+DEGTORAD(28.0f), &probeX, &probeY);
				TestPoint = VSub(TestBase, V3(probeX, probeY, TestDist * 0.0f)); // rouz edit (Claude)
			}
			if(ProcessLineOfSight(EntityPos(cam->CamTargetEntity), TestPoint, &colPoint, &vehicle, false, true, false, false, false, false, false, false) &&
			   (ENT(vehicle)->m_type == ENTITY_TYPE_VEHICLE)){
				float height = CVOf(Box_GetSize(&EntityColModel(vehicle)->boundingBox)).z;
				if(FoundCar){
					HighestCar = Max(HighestCar, height);
				}else{
					FoundCar = true;
					HighestCar = height;
				}
				if((VEH(vehicle)->m_vehType == VEHICLE_TYPE_TRAIN))
					cam->m_bTheHeightFixerVehicleIsATrain = true;
			}

			// Delegate the offset of the test point to the C implementation
			{
				float probeX, probeY;
				Camera_OrbitOffset(TestDist, BetaAngle-DEGTORAD(28.0f), &probeX, &probeY);
				TestPoint = VSub(TestBase, V3(probeX, probeY, TestDist * 0.0f)); // rouz edit (Claude)
			}
			if(ProcessLineOfSight(EntityPos(cam->CamTargetEntity), TestPoint, &colPoint, &vehicle, false, true, false, false, false, false, false, false) &&
			   (ENT(vehicle)->m_type == ENTITY_TYPE_VEHICLE)){
				float height = CVOf(Box_GetSize(&EntityColModel(vehicle)->boundingBox)).z;
				if(FoundCar){
					HighestCar = Max(HighestCar, height);
				}else{
					FoundCar = true;
					HighestCar = height;
				}
				if((VEH(vehicle)->m_vehType == VEHICLE_TYPE_TRAIN))
					cam->m_bTheHeightFixerVehicleIsATrain = true;
			}

			if(FoundCar){
				cam->m_fDimensionOfHighestNearCar = HighestCar + 0.1f;
				if(cam->Mode == CAMERA_MODE_FIGHT_CAM)
					cam->m_fDimensionOfHighestNearCar += 0.75f;
			}else
				cam->m_fDimensionOfHighestNearCar = 0.0f;
		}
	}

	if(StandingOnBoat){
		cam->m_fDimensionOfHighestNearCar = 1.0f;
		cam->m_fPedBetweenCameraHeightOffset = 0.0f;
	}
}

void
Cam_GetVectorsReadyForRW(CCam *cam)
{
	// Delegate to the C implementation
	CameraMath_GetVectorsReadyForRW((VectorMath3*)&cam->Front, (VectorMath3*)&cam->Up);
}

bool
Cam_GetBoatLook_L_R_HeightOffset(CCam *cam, float *Offset)
{
	if(cam->CamTargetEntity == nil)
		return false;
	VehicleModelInfoC *mi = (VehicleModelInfoC *)((CBaseModelInfoData*)ModelRegistry_Get(ENT(cam->CamTargetEntity)->m_modelIndex)); // rouz edit (ChatGPT)
	tBoatHandlingData *handling = HandlingMgr_GetBoatPointer(&mod_HandlingManager, mi->m_handlingId);
	if(handling){
		(*Offset) = handling->fLook_L_R_BehindCamHeight;
		return true;
	}
	return false;	// can't happen, we always get a boat pointer back
}

void
Cam_LookBehind(CCam *cam)
{
	float Dist, DeltaBeta, TargetOrientation, Angle;
	CVector TargetCoors, TargetFwd, TestCoors;

	TargetCoors = EntityPos(cam->CamTargetEntity);
	cam->Front = VSub(EntityPos(cam->CamTargetEntity), cam->Source); // rouz edit (Claude)

	if((cam->Mode == CAMERA_MODE_CAM_ON_A_STRING || cam->Mode == CAMERA_MODE_BEHINDBOAT || cam->Mode == CAMERA_MODE_BEHINDCAR) && (ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_VEHICLE)){
		cam->LookingBehind = true;
		Dist = cam->Mode == CAMERA_MODE_CAM_ON_A_STRING ? cam->CA_MAX_DISTANCE : 15.5f;
		// Delegate the orientation of the target to the C implementation
		{
			CVector tf = EntForward(cam->CamTargetEntity);

			TargetOrientation = Camera_TargetForwardOrientation(&tf);
		}
		DeltaBeta = TargetOrientation - cam->Beta;
		// Delegate the wrap of the angle to the C implementation
		CameraMath_MakeAngleLessThan180(&DeltaBeta);
		if(cam->DirectionWasLooking != LOOKING_BEHIND)
			cam->LookBehindCamWasInFront = DeltaBeta <= -HALFPI || DeltaBeta >= HALFPI;
		if(cam->LookBehindCamWasInFront)
			TargetOrientation += PI;
		// Delegate the offset on the orbit to the C implementation
		{
			float orbitX, orbitY;
			Camera_OrbitOffset(Dist, TargetOrientation, &orbitX, &orbitY);
			cam->Source.x = orbitX + TargetCoors.x;
			cam->Source.y = orbitY + TargetCoors.y;
		}
		CVector OrigSource = cam->Source;
		(Camera_AvoidTheGeometry(&OrigSource, &TargetCoors, &cam->Source, cam->FOV));
		cam->Front = VSub(EntityPos(cam->CamTargetEntity), cam->Source); // rouz edit (Claude)
		Cam_GetVectorsReadyForRW(cam);
	}
	if(cam->Mode == CAMERA_MODE_1STPERSON && (ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_VEHICLE)){
		cam->LookingBehind = true;
		RwCameraSetNearClipPlane(Scene.camera, 0.25f);
		cam->Front = EntForward(cam->CamTargetEntity);
		cam->Front = VNormalise(cam->Front);
		if((VEH(cam->CamTargetEntity)->m_vehType == VEHICLE_TYPE_BOAT))
			cam->Source.z -= 0.5f;
		if(Vehicle_GetAppearance((CVehicle*)cam->CamTargetEntity) == VEHICLE_APPEARANCE_BIKE){
			float FrontDist = 1.1f;
			if(VEH(cam->CamTargetEntity)->pDriver){
				CVector ExtraFwd = V3(0.0f, 0.0f, 0.0f);
				PedIK_GetComponentPosition(&PED(VEH(cam->CamTargetEntity)->pDriver)->m_pedIK, (RwV3d*)&ExtraFwd, PED_HEAD);
				ExtraFwd = VAdd(ExtraFwd, VSub(VScale(MOVESPEED(cam->CamTargetEntity), (*Timer_GetTimeStep())), EntityPos(cam->CamTargetEntity))); // rouz edit (Claude)
				FrontDist += 0.2f + Max(VDot(ExtraFwd, EntForward(cam->CamTargetEntity)), 0.0f);
			}
			cam->Source = VAdd(cam->Source, VScale(cam->Front, FrontDist)); // rouz edit (Claude)
			cam->Front = VNeg(cam->Front); // rouz edit (Claude)
		}else if(Vehicle_GetAppearance((CVehicle*)cam->CamTargetEntity) == VEHICLE_APPEARANCE_HELI){
			cam->Front = VScale(EntUp(cam->CamTargetEntity), -1.0f); // rouz edit (Claude)
			cam->Up = EntForward(cam->CamTargetEntity);
			cam->Source = VAdd(cam->Source, VScale(cam->Front, 0.25f)); // rouz edit (Claude)
		}else{
			cam->Source = VAdd(cam->Source, VScale(cam->Front, 0.25f)); // rouz edit (Claude)
			cam->Front = VNeg(cam->Front); // rouz edit (Claude)
		}
	}
	if((ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_PED)){
		Angle = General_GetATanOfXY(cam->Source.x - TargetCoors.x, cam->Source.y - TargetCoors.y) + PI;
		// Delegate the offset on the orbit to the C implementation
		{
			float orbitX, orbitY;
			Camera_OrbitOffset(4.5f, Angle, &orbitX, &orbitY);
			cam->Source.x = orbitX + TargetCoors.x;
			cam->Source.y = orbitY + TargetCoors.y;
		}
		cam->Source.z = 1.15f + TargetCoors.z;
		CVector OrigSource = cam->Source;
		(Camera_AvoidTheGeometry(&OrigSource, &TargetCoors, &cam->Source, cam->FOV));
		cam->Front = VSub(TargetCoors, cam->Source); // rouz edit (Claude)
		Cam_GetVectorsReadyForRW(cam);
	}
}

float BOAT_1STPERSON_L_OFFSETX = 0.7f;
float BOAT_1STPERSON_R_OFFSETX = 0.3f;
float BOAT_1STPERSON_LR_OFFSETZ = 0.2f;

void
Cam_LookLeft(CCam *cam)
{
	float Dist, TargetOrientation;
	CVector TargetCoors, TargetFwd;

	if((cam->Mode == CAMERA_MODE_CAM_ON_A_STRING || cam->Mode == CAMERA_MODE_BEHINDBOAT || cam->Mode == CAMERA_MODE_BEHINDCAR) && (ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_VEHICLE)){
		cam->LookingLeft = true;
		TargetCoors = EntityPos(cam->CamTargetEntity);
		cam->Front = VSub(EntityPos(cam->CamTargetEntity), cam->Source); // rouz edit (Claude)
		if(cam->Mode == CAMERA_MODE_CAM_ON_A_STRING)
			Dist = cam->CA_MAX_DISTANCE;
		else if(cam->Mode == CAMERA_MODE_BEHINDBOAT){
			Dist = 9.0f;
			float Offset = 0.0f;
			if(Cam_GetBoatLook_L_R_HeightOffset(cam, &Offset) && !CullZones_Cam1stPersonForPlayer())
				cam->Source.z = TargetCoors.z + Offset;
		}else
			Dist = 9.0f;
		// Delegate the orientation of the target to the C implementation
		{
			CVector tf = EntForward(cam->CamTargetEntity);

			TargetOrientation = Camera_TargetForwardOrientation(&tf);
		}
		// Delegate the offset on the orbit to the C implementation
		{
			float orbitX, orbitY;
			Camera_OrbitOffset(Dist, TargetOrientation - HALFPI, &orbitX, &orbitY);
			cam->Source.x = orbitX + TargetCoors.x;
			cam->Source.y = orbitY + TargetCoors.y;
		}

		CColModel *colModel = EntityColModel(cam->CamTargetEntity);
		CVector OrigSource = cam->Source;
		(Camera_AvoidTheGeometry(&OrigSource, &TargetCoors, &cam->Source, cam->FOV));

		CVector TopRight = VAdd(VAdd(EntityPos(cam->CamTargetEntity), VScale(EntRight(cam->CamTargetEntity), colModel->boundingBox.max.x)), VScale(EntUp(cam->CamTargetEntity), colModel->boundingBox.max.z)); // rouz edit (Claude)
		// Delegate the cleared height to the C implementation
		cam->Source.z = Camera_ClearedHeight(cam->m_cvecTargetCoorsForFudgeInter.z, TopRight.z, OrigSource.z, cam->Source.z);

		cam->Front = VSub(EntityPos(cam->CamTargetEntity), cam->Source); // rouz edit (Claude)
		cam->Front.z += 1.1f;
		if(cam->Mode == CAMERA_MODE_BEHINDBOAT)
			cam->Front.z += 1.2f;
		Cam_GetVectorsReadyForRW(cam);
	}
	if(cam->Mode == CAMERA_MODE_1STPERSON && (ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_VEHICLE)){
		cam->LookingLeft = true;
		RwCameraSetNearClipPlane(Scene.camera, 0.25f);
		if((VEH(cam->CamTargetEntity)->m_vehType == VEHICLE_TYPE_BOAT)){
			if(VEH(cam->CamTargetEntity)->pDriver){
				CVector neck = V3(0.0f, 0.0f, 0.0f);
				CPed *driver = VEH(cam->CamTargetEntity)->pDriver;
				Ped_SetPedPositionInCar((CPed*)driver);
				Matrix_UpdateRW(MAT(driver));
				Entity_UpdateRwFrame((CEntity*)driver);
				Entity_UpdateRpHAnim((CEntity*)driver);
				PedIK_GetComponentPosition(&PED(driver)->m_pedIK, (RwV3d*)&neck, PED_NECK);
				cam->Source = VAdd(VAdd(neck, VScale(EntRight(cam->CamTargetEntity), BOAT_1STPERSON_L_OFFSETX)), VScale(EntUp(cam->CamTargetEntity), BOAT_1STPERSON_LR_OFFSETZ)); // rouz edit (Claude)
			}else
				cam->Source.z -= 0.5f;
		}

		// Delegate the side direction of the camera to the C implementation
		{
			CVector u = EntUp(cam->CamTargetEntity);
			CVector f = EntForward(cam->CamTargetEntity);

			Camera_SideFront(&u, &f, true, &cam->Up, &cam->Front);
		}
		if(Vehicle_GetAppearance((CVehicle*)cam->CamTargetEntity) == VEHICLE_APPEARANCE_BIKE)
			cam->Source = VSub(cam->Source, VScale(cam->Front, 1.45f)); // rouz edit (Claude)
	}
}

void
Cam_LookRight(CCam *cam)
{
	float Dist, TargetOrientation;
	CVector TargetCoors, TargetFwd;
	CColPoint colPoint;

	if((cam->Mode == CAMERA_MODE_CAM_ON_A_STRING || cam->Mode == CAMERA_MODE_BEHINDBOAT || cam->Mode == CAMERA_MODE_BEHINDCAR) && (ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_VEHICLE)){
		cam->LookingRight = true;
		TargetCoors = EntityPos(cam->CamTargetEntity);
		cam->Front = VSub(EntityPos(cam->CamTargetEntity), cam->Source); // rouz edit (Claude)
		if(cam->Mode == CAMERA_MODE_CAM_ON_A_STRING)
			Dist = cam->CA_MAX_DISTANCE;
		else if(cam->Mode == CAMERA_MODE_BEHINDBOAT){
			Dist = 9.0f;
			float Offset = 0.0f;
			if(Cam_GetBoatLook_L_R_HeightOffset(cam, &Offset) && !CullZones_Cam1stPersonForPlayer())
				cam->Source.z = TargetCoors.z + Offset;
		}else
			Dist = 9.0f;
		// Delegate the orientation of the target to the C implementation
		{
			CVector tf = EntForward(cam->CamTargetEntity);

			TargetOrientation = Camera_TargetForwardOrientation(&tf);
		}
		// Delegate the offset on the orbit to the C implementation
		{
			float orbitX, orbitY;
			Camera_OrbitOffset(Dist, TargetOrientation + HALFPI, &orbitX, &orbitY);
			cam->Source.x = orbitX + TargetCoors.x;
			cam->Source.y = orbitY + TargetCoors.y;
		}

		CColModel *colModel = EntityColModel(cam->CamTargetEntity);
		CVector OrigSource = cam->Source;
		(Camera_AvoidTheGeometry(&OrigSource, &TargetCoors, &cam->Source, cam->FOV));

		CVector TopLeft = VAdd(VAdd(EntityPos(cam->CamTargetEntity), VScale(EntRight(cam->CamTargetEntity), colModel->boundingBox.min.x)), VScale(EntUp(cam->CamTargetEntity), colModel->boundingBox.max.z)); // rouz edit (Claude)
		// Delegate the cleared height to the C implementation
		cam->Source.z = Camera_ClearedHeight(cam->m_cvecTargetCoorsForFudgeInter.z, TopLeft.z, OrigSource.z, cam->Source.z);

		cam->Front = VSub(EntityPos(cam->CamTargetEntity), cam->Source); // rouz edit (Claude)
		cam->Front.z += 1.1f;
		if(cam->Mode == CAMERA_MODE_BEHINDBOAT)
			cam->Front.z += 1.2f;
		Cam_GetVectorsReadyForRW(cam);
	}
	if(cam->Mode == CAMERA_MODE_1STPERSON && (ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_VEHICLE)){
		cam->LookingRight = true;
		RwCameraSetNearClipPlane(Scene.camera, 0.25f);
		if((VEH(cam->CamTargetEntity)->m_vehType == VEHICLE_TYPE_BOAT)){
			if(VEH(cam->CamTargetEntity)->pDriver){
				CVector neck = V3(0.0f, 0.0f, 0.0f);
				CPed *driver = VEH(cam->CamTargetEntity)->pDriver;
				Ped_SetPedPositionInCar((CPed*)driver);
				Matrix_UpdateRW(MAT(driver));
				Entity_UpdateRwFrame((CEntity*)driver);
				Entity_UpdateRpHAnim((CEntity*)driver);
				PedIK_GetComponentPosition(&PED(driver)->m_pedIK, (RwV3d*)&neck, PED_NECK);
				cam->Source = VAdd(VAdd(neck, VScale(EntRight(cam->CamTargetEntity), BOAT_1STPERSON_R_OFFSETX)), VScale(EntUp(cam->CamTargetEntity), BOAT_1STPERSON_LR_OFFSETZ)); // rouz edit (Claude)
			}else
				cam->Source.z -= 0.5f;
		}

		// Delegate the side direction of the camera to the C implementation
		{
			CVector u = EntUp(cam->CamTargetEntity);
			CVector f = EntForward(cam->CamTargetEntity);

			Camera_SideFront(&u, &f, false, &cam->Up, &cam->Front);
		}
		if(Vehicle_GetAppearance((CVehicle*)cam->CamTargetEntity) == VEHICLE_APPEARANCE_BIKE)
			cam->Source = VSub(cam->Source, VScale(cam->Front, 1.45f)); // rouz edit (Claude)
	}
}

void
Cam_ClipIfPedInFrontOfPlayer(CCam *cam)
{
	float FwdAngle, PedAngle, Near;
	CVector vDist;
	CPed *Player;
	bool found = false;
	int ped = 0;

	// unused: TheCamera.pTargetEntity->GetPosition() - TheCamera.GetGameCamPosition();

	FwdAngle = General_GetATanOfXY(CAMFWD.x, CAMFWD.y);
	Player = (CPed*)World_Players[World_PlayerInFocus].m_pPed;
	while(ped < PED(Player)->m_numNearPeds && !found)
		if(PED(Player)->m_nearPeds[ped] && PED(PED(Player)->m_nearPeds[ped])->m_nPedState != PED_DEAD)
			found = true;
		else
			ped++;
	if(found){
		vDist = VSub(EntityPos(PED(Player)->m_nearPeds[ped]), TheCamera.m_vecGameCamPos); // rouz edit (Claude)
		PedAngle = General_GetATanOfXY(vDist.x, vDist.y);
		// Delegate to the C implementation
		if(CameraMath_NearClipForPedInFront(FwdAngle, PedAngle, vDist.x, vDist.y, DEFAULT_NEAR, &Near))
			RwCameraSetNearClipPlane(Scene.camera, Near);
	}
}

void
Cam_KeepTrackOfTheSpeed(CCam *cam, const CVector *source, const CVector *target, const CVector *up, float alpha, float beta, float fov)
{
	static CamSpeedState state;
	static bool stateInitialised = false;

	// The previous values start as the first ones given
	if(!stateInitialised){
		state.source = *(const VectorMath3*)&(*source);
		state.target = *(const VectorMath3*)&(*target);
		state.up = *(const VectorMath3*)&(*up);
		state.beta = beta;
		state.alpha = alpha;
		state.fov = fov;
		stateInitialised = true;
	}

	// Delegate to the C implementation
	CameraMath_KeepTrackOfTheSpeed(&state, TheCamera.m_bJust_Switched, *(const VectorMath3*)&(*source), *(const VectorMath3*)&(*target), *(const VectorMath3*)&(*up), alpha, beta, fov,
		(VectorMath3*)&cam->m_cvecSourceSpeedOverOneFrame, (VectorMath3*)&cam->m_cvecTargetSpeedOverOneFrame, (VectorMath3*)&cam->m_cvecUpOverOneFrame,
		&cam->m_fFovSpeedOverOneFrame, &cam->m_fBetaSpeedOverOneFrame, &cam->m_fAlphaSpeedOverOneFrame);
}

bool
Cam_Using3rdPersonMouseCam(CCam *cam)
{
	return Camera_m_bUseMouse3rdPerson && cam->Mode == CAMERA_MODE_FOLLOWPED;
}

bool
Cam_GetWeaponFirstPersonOn(CCam *cam)
{
	return cam->CamTargetEntity && (ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_PED) && PedWeapon(cam->CamTargetEntity)->m_bAddRotOffset;
}

bool
Cam_IsTargetInWater(CCam *cam, const CVector *CamCoors)
{
	if(cam->CamTargetEntity){
		float WaterZ = -6000.0f;
		WaterLevelAt(EntityPos(cam->CamTargetEntity), &WaterZ, false);
		// Delegate the test to the C implementation
		if((ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_PED)){
			if(!PlayerSwim_IsSwimming((CPed*)cam->CamTargetEntity) && CameraMath_IsTargetUnderWater(PED(cam->CamTargetEntity)->bIsDrowning, PHYS(cam->CamTargetEntity)->bIsInWater, EntityPos(cam->CamTargetEntity).z, WaterZ)) // rouz edit (Claude): the swimming player keeps the normal camera
				return true;
		}else{
			assert((ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_VEHICLE));
			if(CameraMath_IsTargetUnderWater(VEH(cam->CamTargetEntity)->bIsDrowning, PHYS(cam->CamTargetEntity)->bIsInWater, EntityPos(cam->CamTargetEntity).z, WaterZ)) // rouz edit (Claude)
				return true;
		}
	}
	cam->m_vecLastAboveWaterCamPosition = cam->Source;
	return false;
}

void
Cam_PrintMode(CCam *cam)
{
	// Doesn't do anything
	char buf[256];

	if(PrintDebugCode){
		sprintf(buf, "                                                   ");
		sprintf(buf, "                                                   ");
		sprintf(buf, "                                                   ");

		static Const char *modes[] = { "None",
			"Top Down", "GTA Classic", "Behind Car", "Follow Ped",
			"Aiming", "Debug", "Sniper", "Rocket", "Model Viewer", "Bill",
			"Syphon", "Circle", "Cheesy Zoom", "Wheel", "Fixed",
			"1st Person", "Fly by", "on a String", "Reaction",
			"Follow Ped with Bind", "Chris", "Behind Boat",
			"Player fallen in Water", "Train Roof", "Train Side",
			"Blood on the tracks", "Passenger", "Syphon Crim in Front",
			"Dead Baby", "Pillow Paps", "Look at Cars", "Arrest One",
			"Arrest Two", "M16", "Special fixed for Syphon", "Fight",
			"Top Down Ped", "Lighthouse",
			"Sniper run about", "Rocket run about",
			"1st Person run about", "M16 run about", "Fight run about",
			"Editor", "Helicannon", "Camera"
		};
		sprintf(buf, "Cam: %s", modes[TheCamera.Cams[TheCamera.ActiveCam].Mode]);
		Debug_PrintAt(buf, 2, 5);
	}

	if(DebugCamMode != CAMERA_MODE_NONE){
		switch(cam->Mode){
		case CAMERA_MODE_FOLLOWPED:
			sprintf(buf, "Debug:- Cam Choice1. No Locking, used as game default");
			break;
		case CAMERA_MODE_REACTION:
			sprintf(buf, "Debug:- Cam Choice2. Reaction Cam On A String ");
			sprintf(buf, "        Uses Locking Button LeftShoulder 1. ");	// lie
			break;
		case CAMERA_MODE_FOLLOW_PED_WITH_BIND:
			sprintf(buf, "Debug:- Cam Choice3. Game ReactionCam with Locking ");
			sprintf(buf, "        Uses Locking Button LeftShoulder 1. ");
			break;
		case CAMERA_MODE_CHRIS:
			sprintf(buf, "Debug:- Cam Choice4. Chris's idea.  ");
			sprintf(buf, "        Uses Locking Button LeftShoulder 1. ");
			sprintf(buf, "        Also control the camera using the right analogue stick.");
			break;
		}
	}
}

// This code is really bad. wtf R*?
CVector
Cam_DoAverageOnVector(CCam *cam, const CVector *vec)
{
	// Delegate to the C implementation
	VectorMath3 average = CameraMath_DoAverageOnVector((VectorMath3*)cam->m_arrPreviousVectors, &cam->m_iRunningVectorArrayPos, &cam->m_iRunningVectorCounter, cam->ResetStatics, *(const VectorMath3*)&(*vec));
	return V3(average.x, average.y, average.z);
}

float DefaultAcceleration = 0.045f;
float DefaultMaxStep = 0.15f;
float fDefaultSpeedStep = 0.025f;
float fDefaultSpeedMultiplier = 0.09f;
float fDefaultSpeedLimit = 0.15f;
float fDefaultSpeedStep4Avoid = 0.02f;
float fDefaultSpeedMultiplier4Avoid = 0.05f;
float fDefaultSpeedLimit4Avoid = 0.25f;
float fAvoidGeomThreshhold = 1.5f;
float fMiniGunBetaOffset = 0.3f;

void
Cam_Process_FollowPed(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float unused1, float unused2)
{
	if(!(ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_PED))
		return;

	CVector TargetCoors, Dist, IdealSource;
	float Length = 0.0f;
	static bool PickedASide;
	static float FixedTargetOrientation = 0.0f;
	float AngleToGoTo = 0.0f;
	bool StandingInTrain = false;
	float ZoomGroundTarget = 0.0f;
	float ZoomZTarget = 0.0f;
	static int TimeIndicatedWantedToGoDown = 0;
	static bool StartedCountingForGoDown = false;
	static float ZoomGround = 0.0f;
	static float ZoomGroundSpeed = 0.0f;
	static float ZoomZ = 0.0f;
	static float ZoomZSpeed = 0.0f;
	float DeltaBeta;

	cam->m_bFixingBeta = false;
	cam->bBelowMinDist = false;
	cam->bBehindPlayerDesired = false;

	cam->FOV = DefaultFOV;

	if(cam->ResetStatics){
		cam->Rotating = false;
		cam->m_bCollisionChecksOn = true;
		FixedTargetOrientation = 0.0f;
		PickedASide = false;
		StartedCountingForGoDown = false;
		AngleToGoTo = 0.0f;
		ZoomGround = 0.0f;
		ZoomGroundSpeed = 0.0f;
		ZoomZ = 0.0f;
		ZoomZSpeed = 0.0f;
		cam->Distance = 500.0f;
	}


	TargetCoors = (*CameraTarget);

	// Take speed of thing we're standing on into account
	CVector GroundMovement = V3(0.0f, 0.0f, 0.0f);
	CPhysical *ground = (CPhysical*)PED(cam->CamTargetEntity)->m_pCurSurface;
	if(ground && ((ENT(ground)->m_type == ENTITY_TYPE_VEHICLE) || (ENT(ground)->m_type == ENTITY_TYPE_OBJECT)))
		GroundMovement = VAdd(GroundMovement, VScale(PhysSpeed(ground, VSub(EntityPos(cam->CamTargetEntity), EntityPos(ground))), (*Timer_GetTimeStep()))); // rouz edit (Claude)

	cam->Source = VAdd(cam->Source, GroundMovement); // rouz edit (Claude)
	IdealSource = cam->Source;
	TargetCoors.z += cam->m_fSyphonModeTargetZOffSet;

	TargetCoors.z = Cam_DoAverageOnVector(cam, &TargetCoors).z;

	Dist.x = IdealSource.x - TargetCoors.x;
	Dist.y = IdealSource.y - TargetCoors.y;
	Length = VMag2D(Dist);

	// Cam on a string. With a fixed distance. Zoom in/out is done later.
	if(Length != 0.0f){
		IdealSource = VAdd(TargetCoors, VScale(VDiv(V3(Dist.x, Dist.y, 0.0f), Length), cam->m_fMinRealGroundDist)); // rouz edit (Claude)
		IdealSource.z += GroundMovement.z;
	}else
		IdealSource = VAdd(TargetCoors, V3(1.0f, 1.0f, 0.0f)); // rouz edit (Claude)

	if(TheCamera.m_bUseTransitionBeta && cam->ResetStatics){
		CVector VecDistance;
		// Delegate the offset on the orbit to the C implementation
		{
			float orbitX, orbitY;
			Camera_OrbitOffset(cam->m_fMinRealGroundDist, cam->m_fTransitionBeta, &orbitX, &orbitY);
			IdealSource.x = TargetCoors.x + orbitX;
			IdealSource.y = TargetCoors.y + orbitY;
		}
		cam->Beta = General_GetATanOfXY(IdealSource.x - TargetCoors.x, IdealSource.y - TargetCoors.y);
	}else
		cam->Beta = General_GetATanOfXY(cam->Source.x - TargetCoors.x, cam->Source.y - TargetCoors.y);

	if(TheCamera.m_bCamDirectlyBehind){
		 cam->m_bCollisionChecksOn = true;
		 cam->Beta = TargetOrientation + PI;
	}

	if(FindPlayerVehicle())
		if(VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_TRAIN)
			StandingInTrain = true;

	if(TheCamera.m_bCamDirectlyInFront){
		 cam->m_bCollisionChecksOn = true;
		 cam->Beta = TargetOrientation;
	}

	// Delegate the wrap of the angle to the C implementation
	CameraMath_MakeAngleLessThan180(&cam->Beta);

	if(TheCamera.PedZoomIndicator == CAM_ZOOM_1 &&
	   PED(cam->CamTargetEntity)->m_nPedState != PED_ENTER_CAR &&
	   PED(cam->CamTargetEntity)->m_nPedState != PED_CARJACK){
		ZoomGroundTarget = cam->m_fTargetZoomGroundOne;
		ZoomZTarget = cam->m_fTargetZoomOneZExtra;
	}else if(TheCamera.PedZoomIndicator == CAM_ZOOM_2 || TheCamera.PedZoomIndicator == CAM_ZOOM_1){
		ZoomGroundTarget = cam->m_fTargetZoomGroundTwo;
		ZoomZTarget = cam->m_fTargetZoomTwoZExtra;
	}else if(TheCamera.PedZoomIndicator == CAM_ZOOM_3){
		ZoomGroundTarget = cam->m_fTargetZoomGroundThree;
		ZoomZTarget = cam->m_fTargetZoomThreeZExtra;
	}
	if(cam->m_fCloseInPedHeightOffset >  0.00001f){
		ZoomGroundTarget = cam->m_fTargetCloseInDist;
		ZoomZTarget = cam->m_fTargetZoomZCloseIn;
	}
	if(cam->ResetStatics){
		ZoomGround = ZoomGroundTarget;
		ZoomZ = ZoomZTarget;
	}

	float SpeedStep = fDefaultSpeedStep;
	float SpeedMultiplier = fDefaultSpeedMultiplier;
	float SpeedLimit = fDefaultSpeedLimit;
	bool Shooting = false;
	CPed *ped = (CPed*)cam->CamTargetEntity;
	if(PedWeapon(ped)->m_eWeaponType != WEAPONTYPE_UNARMED)
		if(Pad_GetWeapon(Pad_GetPad(0)))
			Shooting = true;
	if(PedWeapon(ped)->m_eWeaponType == WEAPONTYPE_DETONATOR ||
	   PedWeapon(ped)->m_eWeaponType == WEAPONTYPE_BASEBALLBAT)
		Shooting = false;


	// Figure out if and where we want to rotate

	if(Pad_ForceCameraBehindPlayer(Pad_GetPad(0)) && !Pickups_PlayerOnWeaponPickup || Shooting){

		// Center cam behind player

		if(PickedASide){
			if(AngleToGoTo == 0.0f){
				FixedTargetOrientation = TargetOrientation + PI;
				if(Shooting && PedWeapon(ped)->m_eWeaponType == WEAPONTYPE_MINIGUN)
					FixedTargetOrientation -= fMiniGunBetaOffset;
			}
			cam->Rotating = true;
		}else{
			FixedTargetOrientation = TargetOrientation + PI;
			cam->Rotating = true;
			PickedASide = true;
			if(Shooting && PedWeapon(ped)->m_eWeaponType == WEAPONTYPE_MINIGUN)
				FixedTargetOrientation -= fMiniGunBetaOffset;
		}
	}else if(Abs(TheCamera.m_fAvoidTheGeometryProbsTimer) > fAvoidGeomThreshhold && !cam->Rotating ){

		if(TheCamera.m_fAvoidTheGeometryProbsTimer < 0.0f)
			FixedTargetOrientation = TargetOrientation;
		else
			FixedTargetOrientation = TargetOrientation + PI;
		float dist = VMag(VSub(cam->Source, TargetCoors)); // rouz edit (Claude)
		float mult = dist > 0.1f ? 1.0f/dist : 10.0f;
		SpeedStep = mult * fDefaultSpeedStep4Avoid;
		SpeedMultiplier = mult * fDefaultSpeedMultiplier4Avoid;
		SpeedLimit = mult * fDefaultSpeedLimit4Avoid;
	}

	int MoveState = PED(cam->CamTargetEntity)->m_nMoveState;
	if(MoveState != PEDMOVE_NONE && MoveState != PEDMOVE_STILL &&
	   !(Pad_ForceCameraBehindPlayer(Pad_GetPad(0)) && !Pickups_PlayerOnWeaponPickup) && !Shooting){
		cam->Rotating = false;
		if(TheCamera.m_fAvoidTheGeometryProbsTimer <= fAvoidGeomThreshhold)
			cam->BetaSpeed = 0.0f;
	}

	// Now do the Beta rotation

	float RotDistance = cam->m_fMinRealGroundDist;

	if(cam->Rotating || TheCamera.m_fAvoidTheGeometryProbsTimer > fAvoidGeomThreshhold){
		cam->m_bFixingBeta = true;

		// Delegate the wrap of the angle to the C implementation
		CameraMath_MakeAngleLessThan180(&FixedTargetOrientation);

		// Delegate the wrap of the angle to the C implementation
		CameraMath_MakeAngleLessThan180(&cam->Beta);


		// This is inlined WellBufferMe - unfortunately modified so we can't just call it
		{
		DeltaBeta = FixedTargetOrientation - cam->Beta;
		// Delegate the wrap of the angle to the C implementation
		CameraMath_MakeAngleLessThan180(&DeltaBeta);

		// this is the added bit
		if(!cam->Rotating){
			if(TheCamera.m_nAvoidTheGeometryProbsDirn == -1 && DeltaBeta > 0.0f ||
			   TheCamera.m_nAvoidTheGeometryProbsDirn == 1 && DeltaBeta < 0.0f)
				DeltaBeta *= -1.0f;
		}

		float ReqSpeed = DeltaBeta * SpeedMultiplier;
		// this is also added
		ReqSpeed = Clamp(ReqSpeed, -SpeedLimit, SpeedLimit);

		// Delegate the step of the angle of the camera to the C implementation
		Camera_FollowBetaStep(&cam->Beta, &cam->BetaSpeed, ReqSpeed, SpeedStep, (*Timer_GetTimeStep()));
		}

		if(cam->ResetStatics){
			cam->Beta = FixedTargetOrientation;
			cam->BetaSpeed = 0.0f;
		}

		// Delegate the offset on the orbit to the C implementation
		{
			float orbitX, orbitY;
			Camera_OrbitOffset(RotDistance, cam->Beta, &orbitX, &orbitY);
			cam->Source.x = TargetCoors.x + orbitX;
			cam->Source.y = TargetCoors.y + orbitY;
		}

		// Check if we can stop rotating
		DeltaBeta = FixedTargetOrientation - cam->Beta;
		// Delegate the wrap of the angle to the C implementation
		CameraMath_MakeAngleLessThan180(&DeltaBeta);
		if(General_AbsBelow(DeltaBeta, DEGTORAD(1.0f)) && !cam->bBehindPlayerDesired){
			// Stop rotation
			PickedASide = false;
			cam->Rotating = false;
			cam->BetaSpeed = 0.0f;
		}
	}


	if(TheCamera.m_bCamDirectlyBehind || TheCamera.m_bCamDirectlyInFront ||
	   StandingInTrain || cam->Rotating ||
	   TheCamera.m_bUseTransitionBeta && cam->ResetStatics ||
	   Abs(TheCamera.m_fAvoidTheGeometryProbsTimer) > fAvoidGeomThreshhold){
		if(TheCamera.m_bUseTransitionBeta){
			cam->Beta = cam->m_fTransitionBeta;
			// Delegate the offset on the orbit to the C implementation
			{
				float orbitX, orbitY;
				Camera_OrbitOffset(RotDistance, cam->m_fTransitionBeta, &orbitX, &orbitY);
				cam->Source.x = TargetCoors.x + orbitX;
				cam->Source.y = TargetCoors.y + orbitY;
			}
		}
		if(TheCamera.m_bCamDirectlyBehind){
			cam->Beta = TargetOrientation + PI;
			// Delegate the offset on the orbit to the C implementation
			{
				float orbitX, orbitY;
				Camera_OrbitOffset(RotDistance, cam->Beta, &orbitX, &orbitY);
				cam->Source.x = TargetCoors.x + orbitX;
				cam->Source.y = TargetCoors.y + orbitY;
			}
		}
		if(TheCamera.m_bCamDirectlyInFront){
			cam->Beta = TargetOrientation;
			// Delegate the offset on the orbit to the C implementation
			{
				float orbitX, orbitY;
				Camera_OrbitOffset(RotDistance, cam->Beta, &orbitX, &orbitY);
				cam->Source.x = TargetCoors.x + orbitX;
				cam->Source.y = TargetCoors.y + orbitY;
			}
		}
		if(StandingInTrain){
			cam->Beta = TargetOrientation + PI;
			// Delegate the offset on the orbit to the C implementation
			{
				float orbitX, orbitY;
				Camera_OrbitOffset(RotDistance, cam->Beta, &orbitX, &orbitY);
				cam->Source.x = TargetCoors.x + orbitX;
				cam->Source.y = TargetCoors.y + orbitY;
			}
			cam->m_fDimensionOfHighestNearCar = 0.0f;
			cam->m_fCamBufferedHeight = 0.0f;
			cam->m_fCamBufferedHeightSpeed = 0.0f;
		}
		if(StandingInTrain){
			cam->Beta = TargetOrientation + PI;
			// Delegate the offset on the orbit to the C implementation
			{
				float orbitX, orbitY;
				Camera_OrbitOffset(RotDistance, cam->Beta, &orbitX, &orbitY);
				cam->Source.x = TargetCoors.x + orbitX;
				cam->Source.y = TargetCoors.y + orbitY;
			}
			cam->m_fDimensionOfHighestNearCar = 0.0f;
			cam->m_fCamBufferedHeight = 0.0f;
			cam->m_fCamBufferedHeightSpeed = 0.0f;
		}

		// Beta and Source already set in the rotation code
	}else{
		cam->Source = IdealSource;
		cam->BetaSpeed = 0.0f;
	}
	cam->Source.z = IdealSource.z;

	// Zoom out camera
	// Delegate the direction to the C implementation
	cam->Front = NormalisedDifference(TargetCoors, cam->Source);
	WellBufferMe(ZoomGroundTarget, &ZoomGround, &ZoomGroundSpeed, 0.2f, 0.07f, false);
	WellBufferMe(ZoomZTarget, &ZoomZ, &ZoomZSpeed, 0.2f, 0.07f, false);
	cam->Source.x -= cam->Front.x*ZoomGround;
	cam->Source.y -= cam->Front.y*ZoomGround;
	cam->Source.z += ZoomZ;


	// Process height offset to avoid peds and cars

	float TargetZOffSet = Max(cam->m_fDimensionOfHighestNearCar, cam->m_fPedBetweenCameraHeightOffset);
	float TargetHeight = (*CameraTarget).z + TargetZOffSet - cam->Source.z;

	if(TargetHeight > cam->m_fCamBufferedHeight){
		// Have to go up
		if(TargetZOffSet == cam->m_fPedBetweenCameraHeightOffset && TargetZOffSet > cam->m_fCamBufferedHeight)
			WellBufferMe(TargetHeight, &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed, 0.2f, 0.04f, false);
		else
			WellBufferMe(TargetHeight, &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed, 0.2f, 0.025f, false);
		StartedCountingForGoDown = false;
	}else{
		// Have to go down
		if(StartedCountingForGoDown){
			if((*Timer_GetTimeInMilliseconds()) != TimeIndicatedWantedToGoDown){
				if(TargetHeight > 0.0f)
					WellBufferMe(TargetHeight, &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed, 0.2f, 0.01f, false);
				else
					WellBufferMe(0.0f, &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed, 0.2f, 0.01f, false);
			}
		}else{
			StartedCountingForGoDown = true;
			TimeIndicatedWantedToGoDown = (*Timer_GetTimeInMilliseconds());
		}
	}

	cam->Source.z += cam->m_fCamBufferedHeight;
	// Delegate the raise of the target to the C implementation
	TargetCoors.z += Camera_BufferedHeightOffset(cam->m_fCamBufferedHeight);
	cam->m_cvecTargetCoorsForFudgeInter = TargetCoors;

	CVector OrigSource = cam->Source;
	(Camera_AvoidTheGeometry(&OrigSource, &TargetCoors, &cam->Source, cam->FOV));
	float TargetDist = VMag(VSub(TargetCoors, cam->Source)); // rouz edit (Claude)
	if(TargetDist < cam->Distance)
		cam->Distance = TargetDist;
	else{
		float f = Pow(0.97f, (*Timer_GetTimeStep()));
		cam->Distance = (1.0f - f)*TargetDist + f*cam->Distance;
		if(TargetDist > 0.05f)
			cam->Source = VAdd(TargetCoors, VDiv(VScale(VSub(cam->Source, TargetCoors), cam->Distance), TargetDist)); // rouz edit (Claude)
		float clip = cam->Distance-fRangePlayerRadius;
		if(clip < RwCameraGetNearClipPlane(Scene.camera))
			RwCameraSetNearClipPlane(Scene.camera, Max(clip, fCloseNearClipLimit));
	}

	cam->Front = VSub(TargetCoors, cam->Source); // rouz edit (Claude)
	cam->m_fRealGroundDist = VMag2D(cam->Front);
	cam->m_fMinDistAwayFromCamWhenInterPolating = cam->m_fRealGroundDist;	
	cam->Front = VNormalise(cam->Front);
	Cam_GetVectorsReadyForRW(cam);
	TheCamera.m_bCamDirectlyBehind = false;
	TheCamera.m_bCamDirectlyInFront = false;

	cam->ResetStatics = false;
}

float fBaseDist = 1.7f;
float fAngleDist = 2.0f;
float fFalloff = 3.0f;
float fStickSens = 0.01f;
float fTweakFOV = 1.1f;
float fTranslateCamUp = 0.8f;
int16 nFadeControlThreshhold = 45;
float fDefaultAlphaOrient = -0.22f;
float fMouseAvoidGeomReturnRate = 0.92f;

void
Cam_Process_FollowPedWithMouse(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float unused3, float unused4)
{
	cam->FOV = DefaultFOV;

	if(!(ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_PED))
		return;

	CVector TargetCoors;
	float CamDist;
	CColPoint colPoint;
	CEntity *entity;

	if(cam->ResetStatics){
		cam->Rotating = false;
		cam->m_bCollisionChecksOn = true;
		Input_ClearMouseHistory(); // rouz edit (ChatGPT)
		cam->ResetStatics = false;
	}

	bool OnTrain = FindPlayerVehicle() && (VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_TRAIN);

	TargetCoors = (*CameraTarget);
	if (rouz.ped_cam_change)
		TargetCoors.z += 0.2f;			// rouz edit, focus more on the ped instead of above his head
	else
		TargetCoors.z += fTranslateCamUp;

	float AlphaOffset, BetaOffset;
	if(Pad_IsPlayerControlsDisabledBy(Pad_GetPad(0), PLAYERCONTROL_PLAYERINFO)){
		CVector ToCam = VSub(cam->Source, TargetCoors); // rouz edit (Claude)
		ToCam = VNormalise(ToCam);
		if(ToCam.z < -0.9f)
			BetaOffset = TargetOrientation + PI;
		else
			BetaOffset = Atan2(ToCam.y, ToCam.x);
		BetaOffset -= cam->Beta;
		AlphaOffset = 0.0f;
	}else{
		// Look around
		bool UseMouse = false;
		float MouseX = Input_GetMouseX(); // rouz edit (ChatGPT)
		float MouseY = Input_GetMouseY(); // rouz edit (ChatGPT)
		float LookLeftRight, LookUpDown;
		if((MouseX != 0.0f || MouseY != 0.0f) && !Pad_ArePlayerControlsDisabled(Pad_GetPad(0))){
			UseMouse = true;
			LookLeftRight = -2.5f*MouseX;
			LookUpDown = 4.0f*MouseY;
		}else{
			LookLeftRight = -Pad_LookAroundLeftRight(Pad_GetPad(0));
			LookUpDown = Pad_LookAroundUpDown(Pad_GetPad(0));
		}
		if(UseMouse){
			BetaOffset = LookLeftRight * Camera_m_fMouseAccelHorzntl * cam->FOV/80.0f;
			AlphaOffset = LookUpDown * Camera_m_fMouseAccelVertical * cam->FOV/80.0f;
		}else{
			// Delegate the offsets of the stick to the C implementation
			Camera_StickLookOffsets(LookLeftRight, LookUpDown, fStickSens, cam->FOV, (*Timer_GetTimeStep()), &BetaOffset, &AlphaOffset);
		}
	}

	if((Camera_GetFading()) && (Camera_GetFadingDirection()) == FADE_IN && nFadeControlThreshhold < Draw_FadeValue ||
	   Draw_FadeValue > 200 ||
	   Pad_IsPlayerControlsDisabledBy(Pad_GetPad(0), PLAYERCONTROL_PLAYERINFO)){
		// Delegate the change of the angle to the C implementation
		AlphaOffset = Camera_AlphaRecentre(cam->Alpha, fDefaultAlphaOrient);
	}

	cam->Alpha += AlphaOffset;
	cam->Beta += BetaOffset;
	// Delegate the wrap of the angle to the C implementation
	CameraMath_MakeAngleLessThan180(&cam->Beta);
	// Delegate the limits of the angle to the C implementation
	cam->Alpha = Camera_ClampAlpha(cam->Alpha, 45.0f);

	// SA code
	// Delegate the distance of the camera to the C implementation
#ifdef FREE_CAM
	bool useFalloff = (Camera_bFreeCam && cam->Alpha > 0.0f) || (!Camera_bFreeCam && cam->Alpha > fBaseDist);
#else
	bool useFalloff = cam->Alpha > fBaseDist;	// comparing an angle against a distance?
#endif
	CamDist = Camera_PedCamDistance(fBaseDist, cam->Alpha, fFalloff, fAngleDist, useFalloff);

	if (rouz.ped_cam_change)
		CamDist += TheCamera.m_fPedZoomValueSmooth;

	if(TheCamera.m_bUseTransitionBeta)
		cam->Beta = cam->m_fTransitionBeta;

	if(TheCamera.m_bCamDirectlyBehind)
		cam->Beta = TheCamera.m_PedOrientForBehindOrInFront + PI;
	if(TheCamera.m_bCamDirectlyInFront)
		cam->Beta = TheCamera.m_PedOrientForBehindOrInFront;
	if(OnTrain)
		cam->Beta = TargetOrientation;

	// Delegate the direction to the C implementation
	{
		CVector frontXYZ;
		Camera_FrontFromAngles(cam->Alpha, cam->Beta, &frontXYZ);
		cam->Front.x = frontXYZ.x;
		cam->Front.y = frontXYZ.y;
		cam->Front.z = frontXYZ.z;
	}
	cam->Source = VSub(TargetCoors, VScale(cam->Front, CamDist)); // rouz edit (Claude)
	cam->m_cvecTargetCoorsForFudgeInter = TargetCoors;

	// Clip Source and fix near clip
	World_pIgnoreEntity = cam->CamTargetEntity;
	entity = nil;
	if(ProcessLineOfSight(TargetCoors, cam->Source, &colPoint, &entity, true, true, true, true, false, false, true, false)){
		float PedColDist = VMag(VSub(TargetCoors, CVOf(colPoint.point))); // rouz edit (Claude)
		float ColCamDist = CamDist - PedColDist;
		if((ENT(entity)->m_type == ENTITY_TYPE_PED) && ColCamDist > DEFAULT_NEAR + 0.1f){
			// Ped in the way but not clipping through
			if(ProcessLineOfSight(CVOf(colPoint.point), cam->Source, &colPoint, &entity, true, true, true, true, false, false, true, false)){
				PedColDist = VMag(VSub(TargetCoors, CVOf(colPoint.point))); // rouz edit (Claude)
				cam->Source = CVOf(colPoint.point);
				if(PedColDist < DEFAULT_NEAR + 0.3f)
					RwCameraSetNearClipPlane(Scene.camera, Camera_NearClipNearPed(PedColDist));
			}else{
				RwCameraSetNearClipPlane(Scene.camera, Camera_NearClipPedInWay(ColCamDist, DEFAULT_NEAR));
			}
		}else{
			cam->Source = CVOf(colPoint.point);
			if(PedColDist < DEFAULT_NEAR + 0.3f)
				RwCameraSetNearClipPlane(Scene.camera, Camera_NearClipNearPed(PedColDist));
		}
	}
	World_pIgnoreEntity = nil;

	// Delegate the width of the view plane to the C implementation shared with the avoidance of the geometry
	float ViewPlaneWidth = Camera_AvoidViewPlaneWidth(cam->FOV, Draw_CalculateAspectRatio(), fTweakFOV);
	float Near = RwCameraGetNearClipPlane(Scene.camera);
	float radius = ViewPlaneWidth*Near;
	entity = World_TestSphereAgainstWorld(VAdd(cam->Source, VScale(cam->Front, Near)), radius, nil, true, true, false, true, false, false); // rouz edit (Claude)
	int i = 0;
	while(entity){
		CVector CamToCol = VSub(CVOf(gaTempSphereColPoints[0].point), cam->Source); // rouz edit (Claude)
		float frontDist = VDot(CamToCol, cam->Front);
		float dist = VMag(VSub(CamToCol, VScale(cam->Front, frontDist))) / ViewPlaneWidth; // rouz edit (Claude)

		// Try to decrease near clip
		dist = Camera_NearClipFromCollision(Near, dist);
		if(dist < Near)
			RwCameraSetNearClipPlane(Scene.camera, dist);

		// Move forward a bit
		if(dist == 0.1f)
			cam->Source = VAdd(cam->Source, VScale(VSub(TargetCoors, cam->Source), 0.3f)); // rouz edit (Claude)

		Near = RwCameraGetNearClipPlane(Scene.camera);
#ifndef FIX_BUGS
		// this is wrong...DEGTORAD missing
		radius = Tan(cam->FOV / 2.0f) * Draw_CalculateAspectRatio() * fTweakFOV * Near;
#else
		radius = ViewPlaneWidth*Near;
#endif
		// Keep testing
		entity = World_TestSphereAgainstWorld(VAdd(cam->Source, VScale(cam->Front, Near)), radius, nil, true, true, false, true, false, false); // rouz edit (Claude)

		i++;
		if(i > 5)
			entity = nil;
	}

	float TargetDist = VMag(VSub(TargetCoors, cam->Source)); // rouz edit (Claude)
	// Delegate the distance to the C implementation
	if(Camera_MouseAvoidDistance(TargetDist, fMouseAvoidGeomReturnRate, (*Timer_GetTimeStep()), &cam->Distance)){
		if(TargetDist > 0.05f)
			cam->Source = VAdd(TargetCoors, VDiv(VScale(VSub(cam->Source, TargetCoors), cam->Distance), TargetDist)); // rouz edit (Claude)
		float clip = cam->Distance-fRangePlayerRadius;
		if(clip < RwCameraGetNearClipPlane(Scene.camera))
			RwCameraSetNearClipPlane(Scene.camera, Max(clip, fCloseNearClipLimit));
	}

	TheCamera.m_bCamDirectlyInFront = false;
	TheCamera.m_bCamDirectlyBehind = false;

	Cam_GetVectorsReadyForRW(cam);

	if(PedLogic_CanStrafeOrMouseControl((const CPedData*)PED(cam->CamTargetEntity), Camera_bFreeCam) && Draw_FadeValue < 250 &&
	   ((Camera_GetFadingDirection()) != FADE_OUT || Draw_FadeValue <= 100) &&
	   !Pad_IsPlayerControlsDisabledBy(Pad_GetPad(0), PLAYERCONTROL_PLAYERINFO)){
		float Heading = VHeading(cam->Front);
		PED(TheCamera.pTargetEntity)->m_fRotationCur = Heading;
		PED(TheCamera.pTargetEntity)->m_fRotationDest = Heading;
		Placeable_SetHeading(Entity_GetPlaceable((CEntity*)TheCamera.pTargetEntity), Heading);
		Matrix_UpdateRW(MAT(TheCamera.pTargetEntity));
	}
}

float fBillsBetaOffset;	// made up name, actually in CCam

void
Cam_Process_BehindCar(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float unused5, float unused6)
{
	cam->FOV = DefaultFOV;

	if(!(ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_VEHICLE))
		return;

	CVector TargetCoors = (*CameraTarget);
	TargetCoors.z -= 0.2f;
	cam->CA_MAX_DISTANCE = 9.95f;
	cam->CA_MIN_DISTANCE = 8.5f;

	CVector Dist = VSub(cam->Source, TargetCoors); // rouz edit (Claude)
	float Length = VMag2D(Dist);
	cam->m_fDistanceBeforeChanges = Length;
	if(Length < 0.002f)
		Length = 0.002f;
	cam->Beta = General_GetATanOfXY(TargetCoors.x - cam->Source.x, TargetCoors.y - cam->Source.y);
#ifdef TOGGLEABLE_BETA_FEATURES
	// This is completely made up but Bill's cam manipulates an angle before calling this
	// and otherwise calculating Beta doesn't make much sense.
	cam->Beta += fBillsBetaOffset;
	fBillsBetaOffset = 0.0f;
	// Delegate the offset of the camera from its target to the C implementation
	{
		float orbitX, orbitY;
		Camera_OrbitOffset(Length, cam->Beta, &orbitX, &orbitY);
		Dist.x = -orbitX;
		Dist.y = -orbitY;
	}
	cam->Source = TargetCoors + Dist;
#endif
	if(Length > cam->CA_MAX_DISTANCE){
		cam->Source.x = TargetCoors.x + Dist.x/Length * cam->CA_MAX_DISTANCE;
		cam->Source.y = TargetCoors.y + Dist.y/Length * cam->CA_MAX_DISTANCE;
	}else if(Length < cam->CA_MIN_DISTANCE){
		cam->Source.x = TargetCoors.x + Dist.x/Length * cam->CA_MIN_DISTANCE;
		cam->Source.y = TargetCoors.y + Dist.y/Length * cam->CA_MIN_DISTANCE;
	}
	TargetCoors.z += 0.8f;

	cam->Alpha = DEGTORAD(25.0f);
	cam->Source.z = TargetCoors.z + cam->CA_MAX_DISTANCE*Sin(cam->Alpha);

	Cam_RotCamIfInFrontCar(cam, &TargetCoors, TargetOrientation);
	cam->m_cvecTargetCoorsForFudgeInter = TargetCoors;
	CVector OrigSource = cam->Source;
	(Camera_AvoidTheGeometry(&OrigSource, &cam->m_cvecTargetCoorsForFudgeInter, &cam->Source, cam->FOV));

	cam->Front = VSub(TargetCoors, cam->Source); // rouz edit (Claude)
	cam->ResetStatics = false;
	Cam_GetVectorsReadyForRW(cam);
}

float ZmOneAlphaOffset[] = { -0.01f, 0.1f, 0.125f, -0.1f, -0.06f };
float ZmTwoAlphaOffset[] = { 0.045f, 0.12f, 0.045f, 0.045f, -0.035f };
float ZmThreeAlphaOffset[] = { 0.005f, 0.005f, 0.15f, 0.005f, 0.12f };
float INIT_RC_HELI_HORI_EXTRA = 6.0f;
float INIT_RC_PLANE_HORI_EXTRA = 9.5f;
float INIT_RC_HELI_ALPHA_EXTRA = 0.2f;
float INIT_RC_PLANE_ALPHA_EXTRA = 0.295f;

void
Cam_WorkOutCamHeight(CCam *cam, const CVector *TargetCoors, float TargetOrientation, float TargetHeight)
{
	if(!(ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_VEHICLE))
		return;

	static float AlphaOffset = 0.0;
	static float AlphaOffsetSpeed = 0.0;
	static float AlphaDec = 0.0f;

	bool isHeli = false;
	bool isBike = false;
	int appearance = Vehicle_GetAppearance((CVehicle*)cam->CamTargetEntity);
	if(appearance == VEHICLE_APPEARANCE_BIKE)
		isBike = true;
	if(appearance == VEHICLE_APPEARANCE_HELI)
		isHeli = true;
	int index = 0;
	(Camera_GetArrPosForVehicleType(appearance, &index));

	float ExtraOffset = 0.0f;
	int id = ENT(cam->CamTargetEntity)->m_modelIndex;
	if(id == MI_RCRAIDER || id == MI_RCGOBLIN)
		ExtraOffset = INIT_RC_HELI_ALPHA_EXTRA;
	else if(id == MI_RCBARON)
		ExtraOffset = INIT_RC_PLANE_ALPHA_EXTRA;

	if(cam->ResetStatics){
		AlphaOffset = 0.0f;
		AlphaOffsetSpeed = 0.0f;
		AlphaDec = 0.0f;

		if(TheCamera.CarZoomIndicator == CAM_ZOOM_1)
			AlphaOffset = ZmOneAlphaOffset[index] + ExtraOffset;
		else if(TheCamera.CarZoomIndicator == CAM_ZOOM_2)
			AlphaOffset = ZmTwoAlphaOffset[index] + ExtraOffset;
		else if(TheCamera.CarZoomIndicator == CAM_ZOOM_3)
			AlphaOffset = ZmThreeAlphaOffset[index] + ExtraOffset;
	}

	if(TheCamera.CarZoomIndicator == CAM_ZOOM_1)
		WellBufferMe(ZmOneAlphaOffset[index] + ExtraOffset, &AlphaOffset, &AlphaOffsetSpeed, 0.17f, 0.08f, false);
	else if(TheCamera.CarZoomIndicator == CAM_ZOOM_2)
		WellBufferMe(ZmTwoAlphaOffset[index] + ExtraOffset, &AlphaOffset, &AlphaOffsetSpeed, 0.17f, 0.08f, false);
	else if(TheCamera.CarZoomIndicator == CAM_ZOOM_3)
		WellBufferMe(ZmThreeAlphaOffset[index] + ExtraOffset, &AlphaOffset, &AlphaOffsetSpeed, 0.17f, 0.08f, false);

	float Length = VMag2D(VSub(cam->Source, (*TargetCoors))); // rouz edit (Claude)

	CVector Forward = EntForward(cam->CamTargetEntity);
	float CarAlpha = General_GetATanOfXY(VMag2D(Forward), Forward.z);
	// this shouldn't be necessary....
	// Delegate the wrap of the angle to the C implementation
	CameraMath_MakeAngleLessThan180(&CarAlpha);

	// Delegate the wrap of the angle to the C implementation
	CameraMath_MakeAngleLessThan180(&cam->Beta);

	float DeltaBeta = cam->Beta - TargetOrientation;
	// Delegate the wrap of the angle to the C implementation
	CameraMath_MakeAngleLessThan180(&DeltaBeta);

	float BehindCarNess = Cos(DeltaBeta);	// 1 if behind car, 0 if side, -1 if in front
	CarAlpha = -CarAlpha * BehindCarNess;

	float fwdSpeed = VDot(MOVESPEED(cam->CamTargetEntity), EntForward(cam->CamTargetEntity))*180.0f;
	if(ENT(cam->CamTargetEntity)->m_modelIndex == MI_FIRETRUCK && Pad_GetCarGunFired(Pad_GetPad(0))){
		CarAlpha = DEGTORAD(10.0f);
	}else if(isHeli){
		// Delegate the angle behind the helicopter to the C implementation
		CarAlpha = Camera_HeliAlpha(VMag2D(EntForward(cam->CamTargetEntity)), EntForward(cam->CamTargetEntity).z, fwdSpeed);

		CColPoint point;
		CEntity *entity = nil;
		CVector Test = cam->Source;
		// Delegate the height of the test point to the C implementation
		Test.z = Camera_HeliTestHeight((*TargetCoors).z, Length, CarAlpha, AlphaOffset, cam->m_fCloseInCarHeightOffset);
		if(ProcessVerticalLine(Test, EntityPos(cam->CamTargetEntity).z, &point, &entity, true, false, false, false, false, false, nil)){
			// Delegate the angle above the ground to the C implementation
			CarAlpha = Camera_AngleAboveGround(point.point.z, (*TargetCoors).z, cam->m_fCloseInCarHeightOffset, Length, AlphaOffset);
			if(CarAlpha < 0.0f)
				AlphaOffset += CarAlpha;
		} 
	}

	// Delegate the limits of the angle to the C implementation
	CarAlpha = Camera_ClampCarAlpha(CarAlpha);

	if(cam->ResetStatics)
		cam->Alpha = CarAlpha;

	float TargetAlpha = cam->Alpha;
	float DeltaAlpha = CarAlpha - TargetAlpha;
	// Delegate the wrap of the angle to the C implementation
	CameraMath_MakeAngleLessThan180(&DeltaAlpha);
	if(Abs(DeltaAlpha) > 0.0f && !TheCamera.m_bVehicleSuspenHigh)
		TargetAlpha = CarAlpha;

	if(isBike)
		WellBufferMe(TargetAlpha, &cam->Alpha, &cam->AlphaSpeed, 0.09f, 0.04f, true);
	else if(isHeli)
		WellBufferMe(TargetAlpha, &cam->Alpha, &cam->AlphaSpeed, 0.09f, 0.04f, true);
	else
		WellBufferMe(TargetAlpha, &cam->Alpha, &cam->AlphaSpeed, 0.15f, 0.07f, true);

	// Delegate the height of the source to the C implementation
	cam->Source.z = Camera_CarSourceHeight((*TargetCoors).z, Length, cam->Alpha, AlphaOffset, cam->m_fCloseInCarHeightOffset);
	AlphaOffset -= AlphaDec;
}

// Rotate cam behind the car when the car is moving forward
bool
Cam_RotCamIfInFrontCar(CCam *cam, CVector *TargetCoors, float TargetOrientation)
{
	float BetaMaxSpeed = 0.15f;
	float BetaAcceleration = 0.007f;
	bool MovingForward = false;
	float MaxDiffBeta = DEGTORAD(160.0f);
	CPhysical *phys = (CPhysical*)cam->CamTargetEntity;

	float ForwardSpeed = VDot(EntForward(phys), PhysSpeed(phys, V3(0.0f, 0.0f, 0.0f)));
	if(ForwardSpeed > 0.02f)
		MovingForward = true;

	if((ENT(phys)->m_type == ENTITY_TYPE_VEHICLE) && (ENT(phys)->m_modelIndex == MI_SPARROW || ENT(phys)->m_modelIndex == MI_HUNTER)){
		MaxDiffBeta = DEGTORAD(160.0f);
		BetaMaxSpeed = 0.1f;
		BetaAcceleration = 0.003f;
		CVector speed = PhysSpeed(phys, V3(0.0f, 0.0f, 0.0f));
		speed.z = 0.0f;
		if(50.0f*VMag(speed) > 3.13f)
			TargetOrientation = General_GetATanOfXY(speed.x, speed.y);
	}

	float Dist = VMag2D(VSub(cam->Source, (*TargetCoors))); // rouz edit (Claude)

	float DeltaBeta = TargetOrientation - cam->Beta;
	// Delegate the wrap of the angle to the C implementation
	CameraMath_MakeAngleLessThan180(&DeltaBeta);

	// Delegate the check that the angle needs fixing to the C implementation
	if(Camera_NeedsBetaFix(DeltaBeta, MaxDiffBeta) && MovingForward && TheCamera.m_uiTransitionState == 0)
		cam->m_bFixingBeta = true;

	CPad *pad = Pad_GetPad(0);
	if(!(Pad_GetLookBehindForCar(pad) || Pad_GetLookBehindForPed(pad) || Pad_GetLookLeft(pad) || Pad_GetLookRight(pad)))
		if(cam->DirectionWasLooking != LOOKING_FORWARD)
			TheCamera.m_bCamDirectlyBehind = true;

	if(!cam->m_bFixingBeta && !TheCamera.m_bUseTransitionBeta && !TheCamera.m_bCamDirectlyBehind && !TheCamera.m_bCamDirectlyInFront)
		return false;

	bool SetBeta = false;
	if(TheCamera.m_bCamDirectlyBehind || TheCamera.m_bCamDirectlyInFront || TheCamera.m_bUseTransitionBeta)
		if(&TheCamera.Cams[TheCamera.ActiveCam] == cam)
			SetBeta = true;

	if(cam->m_bFixingBeta || SetBeta){
		WellBufferMe(TargetOrientation, &cam->Beta, &cam->BetaSpeed, BetaMaxSpeed, BetaAcceleration, true);

		if(TheCamera.m_bCamDirectlyBehind && &TheCamera.Cams[TheCamera.ActiveCam] == cam)
			cam->Beta = TargetOrientation;
		if(TheCamera.m_bCamDirectlyInFront && &TheCamera.Cams[TheCamera.ActiveCam] == cam)
			cam->Beta = TargetOrientation + PI;
		if(TheCamera.m_bUseTransitionBeta && &TheCamera.Cams[TheCamera.ActiveCam] == cam)
			cam->Beta = cam->m_fTransitionBeta;

		// Delegate the offset of the camera from its target to the C implementation
		{
			float orbitX, orbitY;
			Camera_OrbitOffset(Dist, cam->Beta, &orbitX, &orbitY);
			cam->Source.x = (*TargetCoors).x - orbitX;
			cam->Source.y = (*TargetCoors).y - orbitY;
		}

		// Check if we're done
		DeltaBeta = TargetOrientation - cam->Beta;
		// Delegate the wrap of the angle to the C implementation
		CameraMath_MakeAngleLessThan180(&DeltaBeta);
		// Delegate the check that the angle is fixed to the C implementation
		if(Camera_BetaFixDone(DeltaBeta))
			cam->m_bFixingBeta = false;
	}
	TheCamera.m_bCamDirectlyBehind = false;
	TheCamera.m_bCamDirectlyInFront = false;
	return true;
}

float FIRETRUCK_TRACKING_MULT = 0.1f;
float fTestShiftHeliCamTarget = 0.6f;
float TiltTopSpeed[] = { 0.035f, 0.035f, 0.001f, 0.005f, 0.035f };
float TiltSpeedStep[] = { 0.016f, 0.016f, 0.0002f, 0.0014f, 0.016f };
float TiltOverShoot[] = { 1.05f, 1.05f, 0.0f, 0.0f, 1.0f };

void
Cam_Process_Cam_On_A_String(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float unused7, float unused8)
{
	if(!(ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_VEHICLE))
		return;

	// unused
	// ((CVehicle*)CamTargetEntity)->GetVehicleAppearance();

	cam->FOV = DefaultFOV;

	if(cam->ResetStatics){
		cam->AlphaSpeed = 0.0f;
		cam->m_fTilt = 0.0f;
		cam->m_fTiltSpeed = 0.0;
	}

	CBaseModelInfoData *mi = ((CBaseModelInfoData*)ModelRegistry_Get(ENT(cam->CamTargetEntity)->m_modelIndex)); // rouz edit (ChatGPT)
	CVector Dimensions = VSub(CVOf(EntityColModel(mi)->boundingBox.max), CVOf(EntityColModel(mi)->boundingBox.min)); // rouz edit (Claude)
	CVector TargetCoors = (*CameraTarget);
	float BaseDist = VMag(Dimensions);

	if((VEH(cam->CamTargetEntity)->m_vehType == VEHICLE_TYPE_BIKE))
		BaseDist *= 1.45f;
	if(Vehicle_GetAppearance((CVehicle*)cam->CamTargetEntity) == VEHICLE_APPEARANCE_HELI &&
	   ENT(cam->CamTargetEntity)->m_status != STATUS_PLAYER_REMOTE)
		TargetCoors = VAdd(TargetCoors, VScale(VScale(EntUp(cam->CamTargetEntity), fTestShiftHeliCamTarget), Dimensions.z)); // rouz edit (Claude)
	else
		TargetCoors.z += 0.8f*Dimensions.z;

	cam->Beta = General_GetATanOfXY(TargetCoors.x - cam->Source.x, TargetCoors.y - cam->Source.y);
	cam->Alpha = General_LimitRadianAngle(cam->Alpha);
	cam->Beta = General_LimitRadianAngle(cam->Beta);

	if(ENT(cam->CamTargetEntity)->m_modelIndex == MI_FIRETRUCK && Pad_GetCarGunFired(Pad_GetPad(0)) &&
	   VMag2D(MOVESPEED(cam->CamTargetEntity)) < 0.01f){
		float TargetBeta = VHeading(EntForward(cam->CamTargetEntity)) - AUTO(cam->CamTargetEntity)->m_fCarGunLR + HALFPI;
		TargetBeta = General_LimitRadianAngle(TargetBeta);
		// Delegate the sideways movement to the C implementation
		float dist = Camera_FiretruckTracking(TargetBeta, cam->Beta, VMag(VSub(TargetCoors, cam->Source)), FIRETRUCK_TRACKING_MULT); // rouz edit (Claude)
		cam->Source = VAdd(cam->Source, VScale(VCross(cam->Front, V3(0.0f, 0.0f, 1.0f)), dist)); // rouz edit (Claude)
	}

	cam->m_fDistanceBeforeChanges = VMag2D(VSub(cam->Source, TargetCoors)); // rouz edit (Claude)

	Cam_Cam_On_A_String_Unobscured(cam, &TargetCoors, BaseDist);
	Cam_WorkOutCamHeight(cam, &TargetCoors, TargetOrientation, Dimensions.z);
	Cam_RotCamIfInFrontCar(cam, &TargetCoors, TargetOrientation);
	Cam_FixCamWhenObscuredByVehicle(cam, &TargetCoors);

	cam->m_cvecTargetCoorsForFudgeInter = TargetCoors;
	CVector OrigSource = cam->Source;
	if(LineOfSightClear(EntityPos(cam->CamTargetEntity), cam->m_cvecTargetCoorsForFudgeInter, true, false, false, true, false, false, true))
		(Camera_AvoidTheGeometry(&OrigSource, &cam->m_cvecTargetCoorsForFudgeInter, &cam->Source, cam->FOV));
	else
		(Camera_AvoidTheGeometry(&OrigSource, VTMP(EntityPos(cam->CamTargetEntity)), &cam->Source, cam->FOV));

	// Delegate the direction to the C implementation
	cam->Front = NormalisedDifference(TargetCoors, cam->Source);

	int appearance = Vehicle_GetAppearance((CVehicle*)cam->CamTargetEntity);
	int index = 0;
	(Camera_GetArrPosForVehicleType(appearance, &index));

	if(appearance == VEHICLE_APPEARANCE_HELI){
		float TargetTilt = VDot(cam->Front, PhysSpeed(cam->CamTargetEntity, V3(0.0f, 0.0f, 0.0f)));
		CVector UpTarget = EntUp(cam->CamTargetEntity);
		UpTarget = VNormalise(UpTarget);
		int dir = TargetTilt < 0.0f ? -1 : 1;
		if(cam->m_fTilt != 0.0f)
			TargetTilt += TiltOverShoot[index]*TargetTilt/cam->m_fTilt * dir;
		WellBufferMe(TargetTilt, &cam->m_fTilt, &cam->m_fTiltSpeed, TiltTopSpeed[index], TiltSpeedStep[index], false);

		cam->Up = VSub(V3(0.0f, 0.0f, 1.0f), VScale(VSub(V3(0.0f, 0.0f, 1.0f), UpTarget), cam->m_fTilt)); // rouz edit (Claude)
		cam->Up = VNormalise(cam->Up);
		cam->Front = VNormalise(cam->Front);
		// Delegate the up vector of the camera to the C implementation
		{
			CVector newUpC;
			Camera_PerpendicularUp(&cam->Front, &cam->Up, false, &newUpC);
			cam->Up = V3(newUpC.x, newUpC.y, newUpC.z);
		}
	}else{
		// Delegate the roll to the C implementation
		float TargetRoll;
		{
			CVector FwdTarget = EntForward(cam->CamTargetEntity);
			FwdTarget = VNormalise(FwdTarget);
			TargetRoll = Camera_CarTargetRoll(Pad_GetDPadLeft(Pad_GetPad(0)) || Pad_GetDPadRight(Pad_GetPad(0)), Pad_GetDPadLeft(Pad_GetPad(0)),
				VDot(MOVESPEED(cam->CamTargetEntity), EntForward(cam->CamTargetEntity)), Pad_GetLeftStickX(Pad_GetPad(0)),
				TiltOverShoot[index], cam->f_max_role_angle, VDot(FwdTarget, cam->Front));
		}

		WellBufferMe(TargetRoll, &cam->f_Roll, &cam->f_rollSpeed, 0.15f, 0.07f, false);
		// Delegate the up vector to the C implementation
		{
			Camera_UpFromRoll(cam->f_Roll, &cam->Up);
		}
		cam->Up = VNormalise(cam->Up);
		cam->Front = VNormalise(cam->Front);
		// Delegate the up vector of the camera to the C implementation
		{
			CVector newUpC;
			Camera_PerpendicularUp(&cam->Front, &cam->Up, true, &newUpC);
			cam->Up = V3(newUpC.x, newUpC.y, newUpC.z);
		}
	}

	cam->ResetStatics = false;
}

// Basic Cam on a string algorithm
void
Cam_Cam_On_A_String_Unobscured(CCam *cam, const CVector *TargetCoors, float BaseDist)
{
	int id = ENT(cam->CamTargetEntity)->m_modelIndex;
	float ExtraDist = 0.0f;
	if(id == MI_RCRAIDER || id == MI_RCGOBLIN)
		ExtraDist = INIT_RC_HELI_HORI_EXTRA;
	else if(id == MI_RCBARON)
		ExtraDist = INIT_RC_PLANE_HORI_EXTRA;

	cam->CA_MAX_DISTANCE = BaseDist + 0.1f + TheCamera.CarZoomValueSmooth + ExtraDist;
	// Delegate the minimum distance to the C implementation
	cam->CA_MIN_DISTANCE = Camera_MinCarDistance(BaseDist);
	if(cam->CA_MIN_DISTANCE > cam->CA_MAX_DISTANCE)
		cam->CA_MIN_DISTANCE = cam->CA_MAX_DISTANCE - 0.05f;

	CVector Dist = VSub(cam->Source, (*TargetCoors)); // rouz edit (Claude)

	if(cam->ResetStatics)
		cam->Source = VAdd((*TargetCoors), VScale(Dist, (cam->CA_MAX_DISTANCE + 1.0f))); // rouz edit (Claude)

	Dist = VSub(cam->Source, (*TargetCoors)); // rouz edit (Claude)

	float Length = VMag2D(Dist);
	if(Length < 0.001f){
		// This probably shouldn't happen. reset view
		// Delegate the horizontal direction to the C implementation
		CVector Forward = NormalisedHorizontal(EntForward(cam->CamTargetEntity));
		cam->Source = VSub((*TargetCoors), VScale(Forward, cam->CA_MAX_DISTANCE)); // rouz edit (Claude)
		Dist = VSub(cam->Source, (*TargetCoors)); // rouz edit (Claude)
		Length = VMag2D(Dist);
	}

	if(Length > cam->CA_MAX_DISTANCE){
		cam->Source.x = (*TargetCoors).x + Dist.x/Length * cam->CA_MAX_DISTANCE;
		cam->Source.y = (*TargetCoors).y + Dist.y/Length * cam->CA_MAX_DISTANCE;
	}else if(Length < cam->CA_MIN_DISTANCE){
		cam->Source.x = (*TargetCoors).x + Dist.x/Length * cam->CA_MIN_DISTANCE;
		cam->Source.y = (*TargetCoors).y + Dist.y/Length * cam->CA_MIN_DISTANCE;
	}
}

void
Cam_FixCamWhenObscuredByVehicle(CCam *cam, const CVector *TargetCoors)
{
	// BUG? is this never reset
	static float HeightFixerCarsObscuring = 0.0f;
	static float HeightFixerCarsObscuringSpeed = 0.0f;
	CColPoint colPoint;
	CEntity *entity = nil;

	float HeightTarget = 0.0f;
	if(ProcessLineOfSight((*TargetCoors), cam->Source, &colPoint, &entity, false, true, false, false, false, false, false, false)){
		CBaseModelInfoData *mi = ((CBaseModelInfoData*)ModelRegistry_Get(ENT(entity)->m_modelIndex)); // rouz edit (ChatGPT)
		HeightTarget = EntityColModel(mi)->boundingBox.max.z + 1.0f + (*TargetCoors).z - cam->Source.z;
		if(HeightTarget < 0.0f)
			HeightTarget = 0.0f;
	}
	WellBufferMe(HeightTarget, &HeightFixerCarsObscuring, &HeightFixerCarsObscuringSpeed, 0.2f, 0.025f, false);
	cam->Source.z += HeightFixerCarsObscuring;
}

void
Cam_Process_TopDown(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float SpeedVar, float TargetSpeedVar)
{
	cam->FOV = DefaultFOV;

	if(!(ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_VEHICLE))
		return;

	float Dist;
	float HeightTarget = 0.0f;
	static float AdjustHeightTargetMoveBuffer = 0.0f;
	static float AdjustHeightTargetMoveSpeed = 0.0f;
	static float NearClipDistance = 1.5f;
	const float FarClipDistance = 200.0f;
	CVector TargetFront, Target;
	CVector TestSource, TestTarget;
	CColPoint colPoint;
	CEntity *entity;

	TargetFront = (*CameraTarget);
	TargetFront.x += 18.0f*EntForward(cam->CamTargetEntity).x*SpeedVar;
	TargetFront.y += 18.0f*EntForward(cam->CamTargetEntity).y*SpeedVar;

	if(cam->ResetStatics){
		AdjustHeightTargetMoveBuffer = 0.0f;
		AdjustHeightTargetMoveSpeed = 0.0f;
	}

	float f = Pow(0.8f, 4.0f);
	Target = VAdd(VScale((*CameraTarget), f), VScale(TargetFront, (1.0f - f))); // rouz edit (Claude)
	if(cam->Mode == CAMERA_MODE_GTACLASSIC)
		SpeedVar = TargetSpeedVar;
	cam->Source = VAdd(Target, V3(0.0f, 0.0f, (40.0f * SpeedVar + 30.0f) * 0.8f)); // rouz edit (Claude)
	// What is this? looks horrible
	if(cam->Mode == CAMERA_MODE_GTACLASSIC)
		cam->Source.x += (uint8)(100.0f*(*CameraTarget).x)/500.0f;

	TestSource = cam->Source;
	TestTarget = TestSource;
	TestTarget.z = Target.z;
	if(ProcessLineOfSight(TestTarget, TestSource, &colPoint, &entity, true, false, false, false, false, false, false, false)){
		if(cam->Source.z < colPoint.point.z+3.0f)
			HeightTarget = colPoint.point.z+3.0f - cam->Source.z;
	}else{
		TestSource = cam->Source;
		TestTarget = TestSource;
		TestTarget.z += 10.0f;
		if(ProcessLineOfSight(TestTarget, TestSource, &colPoint, &entity, true, false, false, false, false, false, false, false))
			if(cam->Source.z < colPoint.point.z+3.0f)
				HeightTarget = colPoint.point.z+3.0f - cam->Source.z;
	}
	WellBufferMe(HeightTarget, &AdjustHeightTargetMoveBuffer, &AdjustHeightTargetMoveSpeed, 0.2f, 0.02f, false);
	cam->Source.z += AdjustHeightTargetMoveBuffer;

	if(RwCameraGetFarClipPlane(Scene.camera) > FarClipDistance)
		RwCameraSetFarClipPlane(Scene.camera, FarClipDistance);
	RwCameraSetNearClipPlane(Scene.camera, NearClipDistance);

	cam->Front = V3(-0.01f, -0.01f, -1.0f);	// look down
	cam->Front = VNormalise(cam->Front);
	Dist = VMag(VSub(cam->Source, (*CameraTarget))); // rouz edit (Claude)
	cam->m_cvecTargetCoorsForFudgeInter = VAdd(VScale(cam->Front, Dist), cam->Source); // rouz edit (Claude)
	cam->Up = V3(0.0f, 1.0f, 0.0f);

	cam->ResetStatics = false;
}

void
Cam_AvoidWallsTopDownPed(CCam *cam, const CVector *TargetCoors, const CVector *Offset, float *Adjuster, float *AdjusterSpeed, float yDistLimit)
{
	float Target = 0.0f;
	float MaxSpeed = 0.13f;
	float Acceleration = 0.015f;
	float dy;
	CVector TestPoint2;
	CVector TestPoint1;
	CColPoint colPoint;
	CEntity *entity;

	TestPoint2 = VAdd((*TargetCoors), (*Offset)); // rouz edit (Claude)
	TestPoint1 = (*TargetCoors);
	TestPoint1.z = TestPoint2.z;
	if(ProcessLineOfSight(TestPoint1, TestPoint2, &colPoint, &entity, true, false, false, false, false, false, false, false)){
		// What is this even?
		dy = TestPoint1.y - colPoint.point.y;
		// Delegate to the C implementation
		CameraMath_AvoidWallsHit(dy, yDistLimit, &Target, &MaxSpeed, &Acceleration);
	}
	WellBufferMe(Target, Adjuster, AdjusterSpeed, MaxSpeed, Acceleration, false);
}

void
Cam_Process_TopDownPed(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float unused9, float unused10)
{
	if(!(ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_PED))
		return;

	float Dist;
	float HeightTarget;
	static int NumPedPosCountsSoFar = 0;
	static float PedAverageSpeed = 0.0f;
	static float AdjustHeightTargetMoveBuffer = 0.0f;
	static float AdjustHeightTargetMoveSpeed = 0.0f;
	static float PedSpeedSoFar = 0.0f;
	static float FarClipDistance = 200.0f;
	static float NearClipDistance = 1.5f;
	static float TargetAdjusterForSouth = 0.0f;
	static float TargetAdjusterSpeedForSouth = 0.0f;
	static float TargetAdjusterForNorth = 0.0f;
	static float TargetAdjusterSpeedForNorth = 0.0f;
	static float TargetAdjusterForEast = 0.0f;
	static float TargetAdjusterSpeedForEast = 0.0f;
	static float TargetAdjusterForWest = 0.0f;
	static float TargetAdjusterSpeedForWest = 0.0f;
	static CVector PreviousPlayerMoveSpeedVec;
	CVector TargetCoors, PlayerMoveSpeed;
	CVector TestSource, TestTarget;
	CColPoint colPoint;
	CEntity *entity;

	cam->FOV = DefaultFOV;
	TargetCoors = (*CameraTarget);
	PlayerMoveSpeed = MOVESPEED(cam->CamTargetEntity);

	if(cam->ResetStatics){
		PreviousPlayerMoveSpeedVec = PlayerMoveSpeed;
		AdjustHeightTargetMoveBuffer = 0.0f;
		AdjustHeightTargetMoveSpeed = 0.0f;
		NumPedPosCountsSoFar = 0;
		PedSpeedSoFar = 0.0f;
		PedAverageSpeed = 0.0f;
		TargetAdjusterForWest = 0.0f;
		TargetAdjusterSpeedForWest = 0.0f;
		TargetAdjusterForEast = 0.0f;
		TargetAdjusterSpeedForEast = 0.0f;
		TargetAdjusterForNorth = 0.0f;
		TargetAdjusterSpeedForNorth = 0.0f;
		TargetAdjusterForSouth = 0.0f;
		TargetAdjusterSpeedForSouth = 0.0f;
	}

	if(RwCameraGetFarClipPlane(Scene.camera) > FarClipDistance)
		RwCameraSetFarClipPlane(Scene.camera, FarClipDistance);
	RwCameraSetNearClipPlane(Scene.camera, NearClipDistance);

	// Average ped speed
	NumPedPosCountsSoFar++;
	PedSpeedSoFar += VMag(PlayerMoveSpeed);
	if(NumPedPosCountsSoFar == 5){
		// Delegate the average speed to the C implementation
		PedAverageSpeed = Camera_PedAverageSpeed(PedAverageSpeed, PedSpeedSoFar);
		NumPedPosCountsSoFar = 0;
		PedSpeedSoFar = 0.0f;
	}
	PreviousPlayerMoveSpeedVec = PlayerMoveSpeed;

	// Zoom out depending on speed
	// Delegate the height to the C implementation
	HeightTarget = Camera_TopDownHeightTarget(PedAverageSpeed);

	// Zoom out if locked on target is far away
	if(PED(FindPlayerPed())->m_pPointGunAt){
		Dist = VMag2D(VSub(EntityPos(PED(FindPlayerPed())->m_pPointGunAt), (*CameraTarget))); // rouz edit (Claude)
		if(Dist > 6.0f)
			HeightTarget = Max(HeightTarget, Dist/22.0f*37.0f);
	}

	cam->Source = VAdd(TargetCoors, V3(0.0f, -1.0f, 9.0f)); // rouz edit (Claude)

	// Collision checks
	entity = nil;
	TestSource = VAdd(TargetCoors, V3(0.0f, -1.0f, 9.0f)); // rouz edit (Claude)
	TestTarget = TestSource;
	TestTarget.z = TargetCoors.z;
	if(ProcessLineOfSight(TestTarget, TestSource, &colPoint, &entity, true, false, false, false, false, false, false, false)){
		if(TargetCoors.z+9.0f+HeightTarget < colPoint.point.z+3.0f)
			HeightTarget = colPoint.point.z+3.0f - (TargetCoors.z+9.0f);
	}else{
		TestSource = VAdd(TargetCoors, V3(0.0f, -1.0f, 9.0f)); // rouz edit (Claude)
		TestTarget = TestSource;
		TestSource.z += HeightTarget;
		TestTarget.z = TestSource.z + 10.0f;
		if(ProcessLineOfSight(TestTarget, TestSource, &colPoint, &entity, true, false, false, false, false, false, false, false)){
			if(TargetCoors.z+9.0f+HeightTarget < colPoint.point.z+3.0f)
				HeightTarget = colPoint.point.z+3.0f - (TargetCoors.z+9.0f);
		}
	}

	WellBufferMe(HeightTarget, &AdjustHeightTargetMoveBuffer, &AdjustHeightTargetMoveSpeed, 0.3f, 0.03f, false);
	cam->Source.z += AdjustHeightTargetMoveBuffer;

	// Wall checks
	Cam_AvoidWallsTopDownPed(cam, &TargetCoors, VTMP(V3(0.0f, -3.0f, 3.0f)), &TargetAdjusterForSouth, &TargetAdjusterSpeedForSouth, 1.0f);
	cam->Source.y += TargetAdjusterForSouth;
	Cam_AvoidWallsTopDownPed(cam, &TargetCoors, VTMP(V3(0.0f, 3.0f, 3.0f)), &TargetAdjusterForNorth, &TargetAdjusterSpeedForNorth, 1.0f);
	cam->Source.y -= TargetAdjusterForNorth;
	// BUG: east and west flipped
	Cam_AvoidWallsTopDownPed(cam, &TargetCoors, VTMP(V3(3.0f, 0.0f, 3.0f)), &TargetAdjusterForWest, &TargetAdjusterSpeedForWest, 1.0f);
	cam->Source.x -= TargetAdjusterForWest;
	Cam_AvoidWallsTopDownPed(cam, &TargetCoors, VTMP(V3(-3.0f, 0.0f, 3.0f)), &TargetAdjusterForEast, &TargetAdjusterSpeedForEast, 1.0f);
	cam->Source.x += TargetAdjusterForEast;

	TargetCoors.y = cam->Source.y + 1.0f;
	TargetCoors.y += TargetAdjusterForSouth;
	TargetCoors.x += TargetAdjusterForEast;
	TargetCoors.x -= TargetAdjusterForWest;

	// Delegate the direction to the C implementation
	cam->Front = NormalisedDifference(TargetCoors, cam->Source);
#ifdef FIX_BUGS
	if(cam->Front.x == 0.0f && cam->Front.y == 0.0f)
		cam->Front.y = 0.0001f;
#else
	// someone used = instead of == in the above check by accident
	cam->Front.x = 0.0f;
#endif
	cam->m_cvecTargetCoorsForFudgeInter = TargetCoors;
	cam->Up = VCross(cam->Front, V3(-1.0f, 0.0f, 0.0f));
	cam->Up = VNormalise(cam->Up);

	cam->ResetStatics = false;
}

void
Cam_Process_Rocket(CCam *cam, const CVector *CameraTarget, float unused11, float unused12, float unused13)
{
	if(!(ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_PED))
		return;

	float BackOffset = 0.19f;
	static bool FailedTestTwelveFramesAgo = false;
	CVector HeadPos;
	CVector TargetCoors;

	cam->FOV = DefaultFOV;
	TargetCoors = (*CameraTarget);

	if(cam->ResetStatics){
		cam->Beta = PED(cam->CamTargetEntity)->m_fRotationCur + HALFPI;
		cam->Alpha = 0.0f;
		cam->m_fInitialPlayerOrientation = PED(cam->CamTargetEntity)->m_fRotationCur + HALFPI;
		FailedTestTwelveFramesAgo = false;
		// static DPadVertical unused
		// static DPadHorizontal unused
		cam->m_bCollisionChecksOn = true;
		cam->ResetStatics = false;
	}

	if(PED(cam->CamTargetEntity)->bIsDucking)
		BackOffset = 0.8f;
	Matrix_UpdateRW(MAT(cam->CamTargetEntity));
	Entity_UpdateRwFrame((CEntity*)cam->CamTargetEntity);
	Entity_UpdateRpHAnim((CEntity*)cam->CamTargetEntity);
	PedIK_GetComponentPosition(&PED(cam->CamTargetEntity)->m_pedIK, (RwV3d*)&HeadPos, PED_HEAD);
	cam->Source = HeadPos;
	cam->Source.z += 0.1f;
	// Delegate the offset on the orbit to the C implementation
	{
		float orbitX, orbitY;
		Camera_OrbitOffset(BackOffset, cam->m_fInitialPlayerOrientation, &orbitX, &orbitY);
		cam->Source.x -= orbitX;
		cam->Source.y -= orbitY;
	}

	// Look around
	bool UseMouse = false;
	float MouseX = Input_GetMouseX(); // rouz edit (ChatGPT)
	float MouseY = Input_GetMouseY(); // rouz edit (ChatGPT)
	float LookLeftRight, LookUpDown;
	if(MouseX != 0.0f || MouseY != 0.0f){
		UseMouse = true;
		LookLeftRight = -3.0f*MouseX;
		LookUpDown = 4.0f*MouseY;
	}else{
		LookLeftRight = -Pad_SniperModeLookLeftRight(Pad_GetPad(0));
		LookUpDown = Pad_SniperModeLookUpDown(Pad_GetPad(0));
	}
	if(UseMouse){
		// Delegate the change of the angles to the C implementation
		cam->Beta += Camera_MouseLookDelta(Camera_m_fMouseAccelHorzntl, LookLeftRight, cam->FOV);
		cam->Alpha += Camera_MouseLookDelta(Camera_m_fMouseAccelVertical, LookUpDown, cam->FOV);
	}else{
		float xdir = LookLeftRight < 0.0f ? -1.0f : 1.0f;
		float ydir = LookUpDown < 0.0f ? -1.0f : 1.0f;
		// Delegate the change of the angles to the C implementation
		cam->Beta += Camera_PadLookDelta(LookLeftRight, 100.0f, xdir, 0.8f, cam->FOV, (*Timer_GetTimeStep()));
		cam->Alpha += Camera_PadLookDelta(LookUpDown, 150.0f, ydir, 1.0f, cam->FOV, (*Timer_GetTimeStep()));
	}
	// Delegate the wrap of the angle to the C implementation
	CameraMath_MakeAngleLessThan180(&cam->Beta);
	// Delegate the limits of the angle to the C implementation
	cam->Alpha = Camera_ClampAlpha(cam->Alpha, 60.0f);

	// Delegate the point in the direction of the look to the C implementation
	{
		CVector lookPoint;
		Camera_LookPoint(cam->Alpha, cam->Beta, cam->Source.x, cam->Source.y, cam->Source.z, &lookPoint);
		TargetCoors.x = lookPoint.x;
		TargetCoors.y = lookPoint.y;
		TargetCoors.z = lookPoint.z;
	}
	// Delegate the direction to the C implementation
	cam->Front = NormalisedDifference(TargetCoors, cam->Source);
	cam->Source = VAdd(cam->Source, VScale(cam->Front, 0.4f)); // rouz edit (Claude)

	if(cam->m_bCollisionChecksOn){
		if(!LineOfSightClear(TargetCoors, cam->Source, true, true, false, true, false, true, true)){
			RwCameraSetNearClipPlane(Scene.camera, 0.4f);
			FailedTestTwelveFramesAgo = true;
		}else{
			CVector TestPoint;
			// Delegate the point in the direction of the look to the C implementation
			{
				CVector lookPoint;
				Camera_LookPoint(cam->Alpha - DEGTORAD(20.0f), cam->Beta + DEGTORAD(35.0f), cam->Source.x, cam->Source.y, cam->Source.z, &lookPoint);
				TestPoint.x = lookPoint.x;
				TestPoint.y = lookPoint.y;
				TestPoint.z = lookPoint.z;
			}
			if(!LineOfSightClear(TestPoint, cam->Source, true, true, false, true, false, true, true)){
				RwCameraSetNearClipPlane(Scene.camera, 0.4f);
				FailedTestTwelveFramesAgo = true;
			}else{
				// Delegate the point in the direction of the look to the C implementation
				{
					CVector lookPoint;
					Camera_LookPoint(cam->Alpha - DEGTORAD(20.0f), cam->Beta - DEGTORAD(35.0f), cam->Source.x, cam->Source.y, cam->Source.z, &lookPoint);
					TestPoint.x = lookPoint.x;
					TestPoint.y = lookPoint.y;
					TestPoint.z = lookPoint.z;
				}
				if(!LineOfSightClear(TestPoint, cam->Source, true, true, false, true, false, true, true)){
					RwCameraSetNearClipPlane(Scene.camera, 0.4f);
					FailedTestTwelveFramesAgo = true;
				}else
					FailedTestTwelveFramesAgo = false;
			}
		}
	}

	if(FailedTestTwelveFramesAgo)
		RwCameraSetNearClipPlane(Scene.camera, 0.4f);
	cam->Source = VSub(cam->Source, VScale(cam->Front, 0.4f)); // rouz edit (Claude)

	Cam_GetVectorsReadyForRW(cam);
	float Rotation = General_GetATanOfXY(cam->Front.x, cam->Front.y) - HALFPI;
	PED(TheCamera.pTargetEntity)->m_fRotationCur = Rotation;
	PED(TheCamera.pTargetEntity)->m_fRotationDest = Rotation;
}

float fDuckingBackOffset = 0.5f;
float fDuckingRightOffset = 0.18f;

void
Cam_Process_M16_1stPerson(CCam *cam, const CVector *CameraTarget, float unused14, float unused15, float unused16)
{
	if(!(ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_PED))
		return;

	float BackOffset = 0.3f;
	static bool FailedTestTwelveFramesAgo = false;
	CVector HeadPos;
	CVector TargetCoors;

	bool isAttached = Ped_IsPlayer((CEntity*)cam->CamTargetEntity) && PED(cam->CamTargetEntity)->m_attachedTo;

	cam->FOV = DefaultFOV;
	TargetCoors = (*CameraTarget);

	if(cam->ResetStatics){
		if(isAttached)
			cam->Beta = 0.0f;
		else
			cam->Beta = PED(cam->CamTargetEntity)->m_fRotationCur + HALFPI;
		cam->Alpha = 0.0f;
		cam->m_fInitialPlayerOrientation = PED(cam->CamTargetEntity)->m_fRotationCur + HALFPI;
		FailedTestTwelveFramesAgo = false;
		// static DPadVertical unused
		// static DPadHorizontal unused
		cam->m_bCollisionChecksOn = true;
		cam->ResetStatics = false;
	}

	// Look around
	bool UseMouse = false;
	float MouseX = Input_GetMouseX(); // rouz edit (ChatGPT)
	float MouseY = Input_GetMouseY(); // rouz edit (ChatGPT)
	float LookLeftRight, LookUpDown;
	if(MouseX != 0.0f || MouseY != 0.0f){
		UseMouse = true;
		LookLeftRight = -3.0f*MouseX;
		LookUpDown = 4.0f*MouseY;
	}else{
		LookLeftRight = -Pad_SniperModeLookLeftRight(Pad_GetPad(0));
		LookUpDown = Pad_SniperModeLookUpDown(Pad_GetPad(0));
	}
	if(UseMouse){
		// Delegate the change of the angles to the C implementation
		cam->Beta += Camera_MouseLookDelta(Camera_m_fMouseAccelHorzntl, LookLeftRight, cam->FOV);
		cam->Alpha += Camera_MouseLookDelta(Camera_m_fMouseAccelVertical, LookUpDown, cam->FOV);
	}else if(cam->Mode == CAMERA_MODE_HELICANNON_1STPERSON){
		LookLeftRight /= 128.0f;
		LookUpDown /= 128.0f;
		// Delegate the change of the angles to the C implementation
		cam->Beta += Camera_HeliCannonLookDelta(LookLeftRight, 0.56f, cam->FOV, (*Timer_GetTimeStep()));
		cam->Alpha += Camera_HeliCannonLookDelta(LookUpDown, 0.48f, cam->FOV, (*Timer_GetTimeStep()));
	}else{
		float xdir = LookLeftRight < 0.0f ? -1.0f : 1.0f;
		float ydir = LookUpDown < 0.0f ? -1.0f : 1.0f;
		// Delegate the change of the angles to the C implementation
		cam->Beta += Camera_PadLookDelta(LookLeftRight, 100.0f, xdir, 0.8f, cam->FOV, (*Timer_GetTimeStep()));
		cam->Alpha += Camera_PadLookDelta(LookUpDown, 150.0f, ydir, 1.0f, cam->FOV, (*Timer_GetTimeStep()));
	}
	if (!isAttached) {
		// Delegate the angle wrapping to the C implementation
		cam->Beta = General_ReduceAtLeast(cam->Beta, TWOPI, TWOPI);
		cam->Beta = General_RaiseBelow(cam->Beta, 0.0f, TWOPI);
	}
	// Delegate the limits of the angle to the C implementation
	cam->Alpha = Camera_ClampAlpha(cam->Alpha, 60.0f);

	if(PED(cam->CamTargetEntity)->bIsDucking)
		BackOffset = 0.8f;
	if(isAttached){
		CMatrix mat = { 0 }, rot = { 0 }; // rouz edit (Claude)
		CPed *TargetPed = (CPed*)cam->CamTargetEntity;
		Ped_PositionAttachedPed((CPed*)TargetPed);
		Matrix_UpdateRW(MAT(cam->CamTargetEntity));
		Entity_UpdateRwFrame((CEntity*)cam->CamTargetEntity);
		Entity_UpdateRpHAnim((CEntity*)cam->CamTargetEntity);

		HeadPos.x = 0.0f;
		HeadPos.y = 0.0f;
		HeadPos.z = 0.0f;
		PedIK_GetComponentPosition(&PED(TargetPed)->m_pedIK, (RwV3d*)&HeadPos, PED_HEAD);
		cam->Source = HeadPos;
		cam->Source = VAdd(cam->Source, VScale(EntUp(cam->CamTargetEntity), 0.1f)); // rouz edit (Claude)
		cam->Source = VSub(cam->Source, VScale(EntForward(cam->CamTargetEntity), BackOffset)); // rouz edit (Claude)

		if(PED(TargetPed)->m_attachRotStep < PI){
			if(cam->Beta > PED(TargetPed)->m_attachRotStep){
				cam->Beta = PED(TargetPed)->m_attachRotStep;
				CAutomobile *heli = (CAutomobile*)PED(TargetPed)->m_attachedTo;
				if((ENT(heli)->m_type == ENTITY_TYPE_VEHICLE) && (VEH(heli)->m_vehType == VEHICLE_TYPE_CAR) && (!!(VEH(heli)->pHandling->Flags & HANDLING_IS_HELI)) && AUTO(heli)->m_fHeliOrientation > 0.0f){
					float heliOrient = AUTO(heli)->m_fHeliOrientation + (*Timer_GetTimeStep())*0.01f;
					if(heliOrient < 0.0f) heliOrient += TWOPI;
					else if(heliOrient > TWOPI) heliOrient -= TWOPI;
					(AUTO(heli)->m_fHeliOrientation = heliOrient);
				}
			}else if(cam->Beta < -PED(TargetPed)->m_attachRotStep){
				cam->Beta = -PED(TargetPed)->m_attachRotStep;
				CAutomobile *heli = (CAutomobile*)PED(TargetPed)->m_attachedTo;
				if((ENT(heli)->m_type == ENTITY_TYPE_VEHICLE) && (VEH(heli)->m_vehType == VEHICLE_TYPE_CAR) && (!!(VEH(heli)->pHandling->Flags & HANDLING_IS_HELI)) && AUTO(heli)->m_fHeliOrientation > 0.0f){
					float heliOrient = AUTO(heli)->m_fHeliOrientation - (*Timer_GetTimeStep())*0.01f;
					if(heliOrient < 0.0f) heliOrient += TWOPI;
					else if(heliOrient > TWOPI) heliOrient -= TWOPI;
					(AUTO(heli)->m_fHeliOrientation = heliOrient);
				}
			}
		}else{
			// Delegate the angle wrapping to the C implementation
			cam->Beta = General_RaiseBelow(cam->Beta, -PI, TWOPI);
			cam->Beta = General_ReduceAtLeast(cam->Beta, PI, TWOPI);
		}

		// Copy the matrix of what the ped is attached to and turn it by the camera angles
		CMatrix rotated = { 0 };
		Matrix_Assign(&mat, MAT(PED(TargetPed)->m_attachedTo));
		MatrixMath_SetRotateXOnly(rot.f, cam->Alpha);
		rot.px = rot.py = rot.pz = 0.0f;
		switch(PED(TargetPed)->m_attachType){
		case 0: MatrixMath_RotateZ(rot.f, cam->Beta); break;
		case 1: MatrixMath_RotateZ(rot.f, cam->Beta + HALFPI); break;
		case 2: MatrixMath_RotateZ(rot.f, cam->Beta + PI); break;
		case 3: MatrixMath_RotateZ(rot.f, cam->Beta - HALFPI); break;
		}
		MatrixMath_Multiply(rotated.f, mat.f, rot.f);
		Matrix_Assign(&mat, &rotated);
		cam->Front = V3(mat.fx, mat.fy, mat.fz);
		cam->Up = V3(mat.ux, mat.uy, mat.uz);
		TargetCoors = VAdd(cam->Source, VScale(cam->Front, 3.0f)); // rouz edit (Claude)
		RwCameraSetNearClipPlane(Scene.camera, 0.4f);

		float Rotation = General_GetATanOfXY(cam->Front.x, cam->Front.y) - HALFPI;
		PED(TheCamera.pTargetEntity)->m_fRotationCur = Rotation;
		PED(TheCamera.pTargetEntity)->m_fRotationDest = Rotation;
	}else{
		Matrix_UpdateRW(MAT(cam->CamTargetEntity));
		Entity_UpdateRwFrame((CEntity*)cam->CamTargetEntity);
		Entity_UpdateRpHAnim((CEntity*)cam->CamTargetEntity);
		HeadPos.x = 0.0f;
		HeadPos.y = 0.0f;
		HeadPos.z = 0.0f;
		PedIK_GetComponentPosition(&PED(cam->CamTargetEntity)->m_pedIK, (RwV3d*)&HeadPos, PED_HEAD);
		cam->Source = HeadPos;
		cam->Source.z += 0.1f;
		if(PED(cam->CamTargetEntity)->bIsDucking){
			cam->Source.x -= fDuckingBackOffset*EntForward(cam->CamTargetEntity).x;
			cam->Source.y -= fDuckingBackOffset*EntForward(cam->CamTargetEntity).y;
			cam->Source.x -= fDuckingRightOffset*EntRight(cam->CamTargetEntity).x;
			cam->Source.y -= fDuckingRightOffset*EntRight(cam->CamTargetEntity).y;
		}else{
			cam->Source.x -= BackOffset*EntForward(cam->CamTargetEntity).x;
			cam->Source.y -= BackOffset*EntForward(cam->CamTargetEntity).y;
		}

		// Delegate the point in the direction of the look to the C implementation
		{
			CVector lookPoint;
			Camera_LookPoint(cam->Alpha, cam->Beta, cam->Source.x, cam->Source.y, cam->Source.z, &lookPoint);
			TargetCoors.x = lookPoint.x;
			TargetCoors.y = lookPoint.y;
			TargetCoors.z = lookPoint.z;
		}
		// Delegate the direction to the C implementation
		cam->Front = NormalisedDifference(TargetCoors, cam->Source);
		cam->Source = VAdd(cam->Source, VScale(cam->Front, 0.4f)); // rouz edit (Claude)

		if(cam->m_bCollisionChecksOn){
			if(!LineOfSightClear(TargetCoors, cam->Source, true, true, false, true, false, true, true)){
				RwCameraSetNearClipPlane(Scene.camera, 0.4f);
				FailedTestTwelveFramesAgo = true;
			}else{
				CVector TestPoint;
				// Delegate the point in the direction of the look to the C implementation
				{
					CVector lookPoint;
					Camera_LookPoint(cam->Alpha - DEGTORAD(20.0f), cam->Beta + DEGTORAD(35.0f), cam->Source.x, cam->Source.y, cam->Source.z, &lookPoint);
					TestPoint.x = lookPoint.x;
					TestPoint.y = lookPoint.y;
					TestPoint.z = lookPoint.z;
				}
				if(!LineOfSightClear(TestPoint, cam->Source, true, true, false, true, false, true, true)){
					RwCameraSetNearClipPlane(Scene.camera, 0.4f);
					FailedTestTwelveFramesAgo = true;
				}else{
					// Delegate the point in the direction of the look to the C implementation
					{
						CVector lookPoint;
						Camera_LookPoint(cam->Alpha - DEGTORAD(20.0f), cam->Beta - DEGTORAD(35.0f), cam->Source.x, cam->Source.y, cam->Source.z, &lookPoint);
						TestPoint.x = lookPoint.x;
						TestPoint.y = lookPoint.y;
						TestPoint.z = lookPoint.z;
					}
					if(!LineOfSightClear(TestPoint, cam->Source, true, true, false, true, false, true, true)){
						RwCameraSetNearClipPlane(Scene.camera, 0.4f);
						FailedTestTwelveFramesAgo = true;
					}else
						FailedTestTwelveFramesAgo = false;
				}
			}
		}

		if(FailedTestTwelveFramesAgo)
			RwCameraSetNearClipPlane(Scene.camera, 0.4f);
		cam->Source = VSub(cam->Source, VScale(cam->Front, 0.4f)); // rouz edit (Claude)

		Cam_GetVectorsReadyForRW(cam);
		float Rotation = General_GetATanOfXY(cam->Front.x, cam->Front.y) - HALFPI;
		PED(TheCamera.pTargetEntity)->m_fRotationCur = Rotation;
		PED(TheCamera.pTargetEntity)->m_fRotationDest = Rotation;
	}
}

float fBike1stPersonOffsetZ = 0.15f;

void
Cam_Process_1stPerson(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float SpeedVar, float TargetSpeedVar)
{
	float BackOffset = 0.3f;
	static float DontLookThroughWorldFixer = 0.0f;
	CVector TargetCoors;

	cam->FOV = DefaultFOV;
	TargetCoors = (*CameraTarget);
	if(ENT(cam->CamTargetEntity)->m_rwObject == nil)
		return;

	if(cam->ResetStatics){
		cam->Beta = TargetOrientation;
		cam->Alpha = 0.0f;
		cam->m_fInitialPlayerOrientation = TargetOrientation;
		if((ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_PED)){
			cam->Beta = PED(cam->CamTargetEntity)->m_fRotationCur + HALFPI;
			cam->Alpha = 0.0f;
			cam->m_fInitialPlayerOrientation = PED(cam->CamTargetEntity)->m_fRotationCur + HALFPI;
		}
		TheCamera.m_fAvoidTheGeometryProbsTimer = 0.0f;
		DontLookThroughWorldFixer = 0.0f;
	}

	if((ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_PED)){
		static bool FailedTestTwelveFramesAgo = false;
		CVector HeadPos;

		TargetCoors = (*CameraTarget);

		if(cam->ResetStatics){
			cam->Beta = PED(cam->CamTargetEntity)->m_fRotationCur + HALFPI;
			cam->Alpha = 0.0f;
			cam->m_fInitialPlayerOrientation = PED(cam->CamTargetEntity)->m_fRotationCur + HALFPI;
			FailedTestTwelveFramesAgo = false;
			// static DPadVertical unused
			// static DPadHorizontal unused
			cam->m_bCollisionChecksOn = true;
			cam->ResetStatics = false;
		}

		Matrix_UpdateRW(MAT(cam->CamTargetEntity));
		Entity_UpdateRwFrame((CEntity*)cam->CamTargetEntity);
		Entity_UpdateRpHAnim((CEntity*)cam->CamTargetEntity);

		PedIK_GetComponentPosition(&PED(cam->CamTargetEntity)->m_pedIK, (RwV3d*)&HeadPos, PED_HEAD);
		cam->Source = HeadPos;
		cam->Source.z += 0.1f;
		if(PED(cam->CamTargetEntity)->bIsDucking){
			cam->Source.x -= fDuckingBackOffset*EntForward(cam->CamTargetEntity).x;
			cam->Source.y -= fDuckingBackOffset*EntForward(cam->CamTargetEntity).y;
			cam->Source.x -= fDuckingRightOffset*EntRight(cam->CamTargetEntity).x;
			cam->Source.y -= fDuckingRightOffset*EntRight(cam->CamTargetEntity).y;
		}else{
			cam->Source.x -= BackOffset*EntForward(cam->CamTargetEntity).x;
			cam->Source.y -= BackOffset*EntForward(cam->CamTargetEntity).y;
		}

		float LookLeftRight, LookUpDown;
		LookLeftRight = -Pad_LookAroundLeftRight(Pad_GetPad(0));
		LookUpDown = Pad_LookAroundUpDown(Pad_GetPad(0));
		float xdir = LookLeftRight < 0.0f ? -1.0f : 1.0f;
		float ydir = LookUpDown < 0.0f ? -1.0f : 1.0f;
		// Delegate the change of the angles to the C implementation
		cam->Beta += Camera_PadLookDelta(LookLeftRight, 100.0f, xdir, 0.8f, cam->FOV, (*Timer_GetTimeStep()));
		cam->Alpha += Camera_PadLookDelta(LookUpDown, 150.0f, ydir, 1.0f, cam->FOV, (*Timer_GetTimeStep()));
		// Delegate the wrap of the angle to the C implementation
		CameraMath_MakeAngleLessThan180(&cam->Beta);
		// Delegate the limits of the angle to the C implementation
		cam->Alpha = Camera_ClampAlpha(cam->Alpha, 60.0f);

		// Delegate the point in the direction of the look to the C implementation
		{
			CVector lookPoint;
			Camera_LookPoint(cam->Alpha, cam->Beta, cam->Source.x, cam->Source.y, cam->Source.z, &lookPoint);
			TargetCoors.x = lookPoint.x;
			TargetCoors.y = lookPoint.y;
			TargetCoors.z = lookPoint.z;
		}
		// Delegate the direction to the C implementation
		cam->Front = NormalisedDifference(TargetCoors, cam->Source);
		cam->Source = VAdd(cam->Source, VScale(cam->Front, 0.4f)); // rouz edit (Claude)

		if(cam->m_bCollisionChecksOn){
			if(!LineOfSightClear(TargetCoors, cam->Source, true, true, false, true, false, true, true)){
				RwCameraSetNearClipPlane(Scene.camera, 0.4f);
				FailedTestTwelveFramesAgo = true;
			}else{
				CVector TestPoint;
				// Delegate the point in the direction of the look to the C implementation
				{
					CVector lookPoint;
					Camera_LookPoint(cam->Alpha - DEGTORAD(20.0f), cam->Beta + DEGTORAD(35.0f), cam->Source.x, cam->Source.y, cam->Source.z, &lookPoint);
					TestPoint.x = lookPoint.x;
					TestPoint.y = lookPoint.y;
					TestPoint.z = lookPoint.z;
				}
				if(!LineOfSightClear(TestPoint, cam->Source, true, true, false, true, false, true, true)){
					RwCameraSetNearClipPlane(Scene.camera, 0.4f);
					FailedTestTwelveFramesAgo = true;
				}else{
					// Delegate the point in the direction of the look to the C implementation
					{
						CVector lookPoint;
						Camera_LookPoint(cam->Alpha - DEGTORAD(20.0f), cam->Beta - DEGTORAD(35.0f), cam->Source.x, cam->Source.y, cam->Source.z, &lookPoint);
						TestPoint.x = lookPoint.x;
						TestPoint.y = lookPoint.y;
						TestPoint.z = lookPoint.z;
					}
					if(!LineOfSightClear(TestPoint, cam->Source, true, true, false, true, false, true, true)){
						RwCameraSetNearClipPlane(Scene.camera, 0.4f);
						FailedTestTwelveFramesAgo = true;
					}else
						FailedTestTwelveFramesAgo = false;
				}
			}
		}

		if(FailedTestTwelveFramesAgo)
			RwCameraSetNearClipPlane(Scene.camera, 0.4f);
		cam->Source = VSub(cam->Source, VScale(cam->Front, 0.4f)); // rouz edit (Claude)

		Cam_GetVectorsReadyForRW(cam);
		float Rotation = General_GetATanOfXY(cam->Front.x, cam->Front.y) - HALFPI;
		PED(TheCamera.pTargetEntity)->m_fRotationCur = Rotation;
		PED(TheCamera.pTargetEntity)->m_fRotationDest = Rotation;
	}else{
		assert((ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_VEHICLE));

		if((VEH(cam->CamTargetEntity)->m_vehType == VEHICLE_TYPE_BIKE) &&
		   (BIKE(cam->CamTargetEntity)->bWheelieCam || TheCamera.m_fAvoidTheGeometryProbsTimer > 0.0f)){
			if(Pad_GetLeftShoulder2(Pad_GetPad(0)) || Pad_GetRightShoulder2(Pad_GetPad(0))){
				TheCamera.m_fAvoidTheGeometryProbsTimer = 0.0f;
				BIKE(cam->CamTargetEntity)->bWheelieCam = false;
			}else if(Cam_Process_WheelCam(cam, CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar)){
				if(BIKE(cam->CamTargetEntity)->bWheelieCam)
					TheCamera.m_fAvoidTheGeometryProbsTimer = 50.0f;
				else{
					TheCamera.m_fAvoidTheGeometryProbsTimer -= (*Timer_GetTimeStep());
					BIKE(cam->CamTargetEntity)->bWheelieCam = true;
				}
				return;
			}else{
				TheCamera.m_fAvoidTheGeometryProbsTimer = 0.0f;
				BIKE(cam->CamTargetEntity)->bWheelieCam = false;
			}
		}

		CMatrix *matrix = &(*MAT(cam->CamTargetEntity));
		if((VEH(cam->CamTargetEntity)->m_vehType == VEHICLE_TYPE_BIKE)){
			Bike_CalculateLeanMatrixOf((CVehicle*)cam->CamTargetEntity);
			matrix = (CMatrix*)&BIKE(cam->CamTargetEntity)->m_leanMatrix;
		}

		VehicleModelInfoC *mi = (VehicleModelInfoC *)((CBaseModelInfoData*)ModelRegistry_Get(ENT(cam->CamTargetEntity)->m_modelIndex)); // rouz edit (ChatGPT)
		CVector CamPos = FrontSeatPosn(mi);

		// rouz edit
		if (rouz.car_first_person)
		{
			// POV is driver
			/*CamPos.x = -CamPos.x;
			CamPos.y -= 0.3f;
			CamPos.z += 0.7f;*/

			// POV is middle back
			CamPos.x = 0.f;
			CamPos.y -= 1.f;
			CamPos.z += 0.75f;

			if (mi->m_positions[CAR_POS_BACKSEAT].y < mi->m_positions[CAR_POS_FRONTSEAT].y)
			{
				CamPos = mi->m_positions[CAR_POS_BACKSEAT];
				CamPos.x = 0.f;
				CamPos.z += 0.75f;
			}

			CamPos.x += rouz.cam_offset_x;
			CamPos.y += rouz.cam_offset_y;
			CamPos.z += rouz.cam_offset_z;

			cam->FOV = rouz.cam_fov;
			RwCameraSetNearClipPlane(Scene.camera, rouz.cam_near_z);
		}
		else
		{
			CamPos.x = 0.0f;
			CamPos.y += 0.08f;
			CamPos.z += 0.62f;
			cam->FOV = 60.0f;
		}

		cam->Source = VectorMath_MatrixTimesVector3x3((const float (*)[4])matrix->f, CamPos);
		cam->Source = VAdd(cam->Source, EntityPos(cam->CamTargetEntity)); // rouz edit (Claude)

		// rouz edit
		/*if (rouz.car_first_person && FindPlayerPed())
		{
			CamTargetEntity->GetMatrix().UpdateRW();
			CamTargetEntity->UpdateRwFrame();
			CamTargetEntity->UpdateRpHAnim();
			FindPlayerPed()->GetMatrix().UpdateRW();
			FindPlayerPed()->UpdateRwFrame();
			FindPlayerPed()->UpdateRpHAnim();
			RwV3d HeadPos;
			FindPlayerPed()->m_pedIK.GetComponentPosition(HeadPos, PED_HEAD);
			Source = HeadPos + 0.1f * FindPlayerPed()->GetUp();

			// Look around
			bool UseMouse = false;
			float MouseX = Input_GetMouseX(); // rouz edit (ChatGPT)
			float MouseY = Input_GetMouseY(); // rouz edit (ChatGPT)
			float LookLeftRight, LookUpDown;
			if(MouseX != 0.0f || MouseY != 0.0f){
				UseMouse = true;
				LookLeftRight = -3.0f*MouseX;
				LookUpDown = 4.0f*MouseY;
			}else{
				LookLeftRight = -CPad::GetPad(0)->SniperModeLookLeftRight();
				LookUpDown = CPad::GetPad(0)->SniperModeLookUpDown();
			}
			if(UseMouse){
				// Delegate the change of the angles to the C implementation
				Beta += Camera_MouseLookDelta(Camera_m_fMouseAccelHorzntl, LookLeftRight, FOV);
				Alpha += Camera_MouseLookDelta(Camera_m_fMouseAccelVertical, LookUpDown, FOV);
			}else{
				float xdir = LookLeftRight < 0.0f ? -1.0f : 1.0f;
				float ydir = LookUpDown < 0.0f ? -1.0f : 1.0f;
				// Delegate the change of the angles to the C implementation
				Beta += Camera_PadLookDelta(LookLeftRight, 100.0f, xdir, 0.8f, FOV, (*Timer_GetTimeStep()));
				Alpha += Camera_PadLookDelta(LookUpDown, 150.0f, ydir, 1.0f, FOV, (*Timer_GetTimeStep()));
			}
			// Delegate the wrap of the angle to the C implementation
			CameraMath_MakeAngleLessThan180(&Beta);
			// Delegate the limits of the angle to the C implementation
			Alpha = Camera_ClampAlpha(Alpha, 60.0f);

			// Delegate the point in the direction of the look to the C implementation
			{
				CVector lookPoint;
				Camera_LookPoint(Alpha, Beta, Source.x, Source.y, Source.z, &lookPoint);
				TargetCoors.x = lookPoint.x;
				TargetCoors.y = lookPoint.y;
				TargetCoors.z = lookPoint.z;
			}
			// Delegate the direction to the C implementation
			Front = NormalisedDifference(TargetCoors, Source);
			Source += Front*0.4f;

			GetVectorsReadyForRW();
			float Rotation = CGeneral::GetATanOfXY(Front.x, Front.y) - HALFPI;
			FindPlayerPed()->m_fRotationCur = Rotation;
			FindPlayerPed()->m_fRotationDest = Rotation;
		}*/

		if((VEH(cam->CamTargetEntity)->m_vehType == VEHICLE_TYPE_BOAT))
			cam->Source.z += 0.5f;
		else if((VEH(cam->CamTargetEntity)->m_vehType == VEHICLE_TYPE_BIKE) && VEH(cam->CamTargetEntity)->pDriver){
			CVector Neck = V3(0.0f, 0.0f, 0.0f);
			PedIK_GetComponentPosition(&PED(VEH(cam->CamTargetEntity)->pDriver)->m_pedIK, (RwV3d*)&Neck, PED_NECK);
			Neck = VAdd(Neck, VScale(MOVESPEED(cam->CamTargetEntity), (*Timer_GetTimeStep()))); // rouz edit (Claude)
			cam->Source.z = Neck.z + fBike1stPersonOffsetZ;
		}

		// rouz edit (ChatGPT removed moving the camera down when upside down)
		DontLookThroughWorldFixer = 0.0f;
		cam->Source.z += DontLookThroughWorldFixer;
		cam->Front = EntForward(matrix);
		cam->Front = VNormalise(cam->Front);
		cam->Up = EntUp(matrix);
		cam->Up = VNormalise(cam->Up);
		// Delegate the right and up vectors of the camera to the C implementation
		CVector rightC;
		CVector UpC;
		{
			Camera_RightAndUp(&cam->Front, &cam->Up, true, &rightC, &UpC);
		}
		CVector Right = V3(rightC.x, rightC.y, rightC.z);
		cam->Up = V3(UpC.x, UpC.y, UpC.z);
	}

	cam->ResetStatics = false;
}

static CVector vecHeadCamOffset = { 0.06f, 0.05f, 0.0f };

void
Cam_Process_1rstPersonPedOnPC(CCam *cam, const CVector *unused17, float TargetOrientation, float unused18, float unused19)
{
	// static int DontLookThroughWorldFixer = 0;	// unused
	static CVector InitialHeadPos;

	if(cam->Mode != CAMERA_MODE_SNIPER_RUNABOUT)
		cam->FOV = DefaultFOV;
	TheCamera.m_1rstPersonRunCloseToAWall = false;
	if(ENT(cam->CamTargetEntity)->m_rwObject == nil)
		return;

	if((ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_PED)){
		// static bool FailedTestTwelveFramesAgo = false;	// unused
		CVector HeadPos = vecHeadCamOffset;
		CVector TargetCoors;

		Ped_TransformToNode((CPed*)cam->CamTargetEntity, &HeadPos, PED_HEAD);
		// Use the C helper and retain the original typed SDK result
		RpHAnimHierarchy *hier = ((RpHAnimHierarchy*)GetAnimHierarchyFromSkinClump(((RpClump*)ENT(cam->CamTargetEntity)->m_rwObject)));
		int32 idx = RpHAnimIDGetIndex(hier, ConvertPedNode2BoneTag(PED_HEAD));
		RwMatrix *mats = RpHAnimHierarchyGetMatrixArray(hier);
		RwV3dTransformPoints((RwV3d*)&HeadPos, (RwV3d*)&HeadPos, 1, &mats[idx]);
		RwV3d scl = { 0.0f, 0.0f, 0.0f };
		RwMatrixScale(&mats[idx], &scl, rwCOMBINEPRECONCAT);

		if(cam->ResetStatics){
			cam->Beta = TargetOrientation;
			cam->Alpha = 0.0f;
			cam->m_fInitialPlayerOrientation = TargetOrientation;
			if((ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_PED)){	// useless check
				cam->Beta = PED(cam->CamTargetEntity)->m_fRotationCur + HALFPI;
				cam->Alpha = 0.0f;
				cam->m_fInitialPlayerOrientation = PED(cam->CamTargetEntity)->m_fRotationCur + HALFPI;
				// FailedTestTwelveFramesAgo = false;
				cam->m_bCollisionChecksOn = true;
			}
			// DontLookThroughWorldFixer = false;
			cam->m_vecBufferedPlayerBodyOffset = HeadPos;
			InitialHeadPos = HeadPos;
		}

		cam->m_vecBufferedPlayerBodyOffset.y = HeadPos.y;

		if(TheCamera.m_bHeadBob){
			cam->m_vecBufferedPlayerBodyOffset.x =
				TheCamera.m_fGaitSwayBuffer * cam->m_vecBufferedPlayerBodyOffset.x +
				(1.0f-TheCamera.m_fGaitSwayBuffer) * HeadPos.x;
			cam->m_vecBufferedPlayerBodyOffset.z =
				TheCamera.m_fGaitSwayBuffer * cam->m_vecBufferedPlayerBodyOffset.z +
				(1.0f-TheCamera.m_fGaitSwayBuffer) * HeadPos.z;
			HeadPos = MatTimes(cam->CamTargetEntity, cam->m_vecBufferedPlayerBodyOffset);
		}else{
			float HeadDelta = VMag2D(VSub(HeadPos, InitialHeadPos)); // rouz edit (Claude)
			// Delegate the horizontal direction to the C implementation
			CVector Fwd = NormalisedHorizontal(EntForward(cam->CamTargetEntity));
			HeadPos = VAdd(VScale(Fwd, HeadDelta * 1.23f), EntityPos(cam->CamTargetEntity)); // rouz edit (Claude)
			HeadPos.z += 0.59f;
		}
		cam->Source = HeadPos;

		// unused:
		// ((CPed*)CamTargetEntity)->m_pedIK.GetComponentPosition(MidPos, PED_MID);
		// Source - MidPos;

		// Look around
		bool UseMouse = false;
		float MouseX = Input_GetMouseX(); // rouz edit (ChatGPT)
		float MouseY = Input_GetMouseY(); // rouz edit (ChatGPT)
		float LookLeftRight, LookUpDown;
		if(MouseX != 0.0f || MouseY != 0.0f){
			UseMouse = true;
			LookLeftRight = -3.0f*MouseX;
			LookUpDown = 4.0f*MouseY;
		}else{
			LookLeftRight = -Pad_LookAroundLeftRight(Pad_GetPad(0));
			LookUpDown = Pad_LookAroundUpDown(Pad_GetPad(0));
		}
		if(UseMouse){
			// Delegate the change of the angles to the C implementation
			cam->Beta += Camera_MouseLookDelta(Camera_m_fMouseAccelHorzntl, LookLeftRight, cam->FOV);
			cam->Alpha += Camera_MouseLookDelta(Camera_m_fMouseAccelVertical, LookUpDown, cam->FOV);
		}else{
			float xdir = LookLeftRight < 0.0f ? -1.0f : 1.0f;
			float ydir = LookUpDown < 0.0f ? -1.0f : 1.0f;
			// Delegate the change of the angles to the C implementation
			cam->Beta += Camera_PadLookDelta(LookLeftRight, 100.0f, xdir, 0.8f, cam->FOV, (*Timer_GetTimeStep()));
			cam->Alpha += Camera_PadLookDelta(LookUpDown, 150.0f, ydir, 1.0f, cam->FOV, (*Timer_GetTimeStep()));
		}
		// Delegate the wrap of the angle to the C implementation
		CameraMath_MakeAngleLessThan180(&cam->Beta);
		// Delegate the limits of the angle to the C implementation
		cam->Alpha = Camera_ClampAlpha(cam->Alpha, 60.0f);

		if(Ped_IsPlayer((CEntity*)cam->CamTargetEntity) && PED(cam->CamTargetEntity)->m_attachedTo){
			CPed *pedTarget = ((CPed*)cam->CamTargetEntity);
			float NewBeta;
			switch(PED(pedTarget)->m_attachType){
			case 0:
				NewBeta = VHeading(EntForward(pedTarget)) + HALFPI;
				break;
			case 1:
				NewBeta = VHeading(EntForward(pedTarget)) + PI;
				break;
			case 2:
				NewBeta = VHeading(EntForward(pedTarget)) - HALFPI;
				break;
			case 3:
				NewBeta = VHeading(EntForward(pedTarget));
				break;
			}

			float BetaOffset = cam->Beta - NewBeta;
			if(BetaOffset > PI) BetaOffset -= TWOPI;
			else if(BetaOffset < PI) BetaOffset += TWOPI;

			BetaOffset = Clamp(BetaOffset, -PED(pedTarget)->m_attachRotStep, PED(pedTarget)->m_attachRotStep);
			cam->Beta = NewBeta + BetaOffset;
		}

		// Delegate the point in the direction of the look to the C implementation
		{
			CVector lookPoint;
			Camera_LookPoint(cam->Alpha, cam->Beta, cam->Source.x, cam->Source.y, cam->Source.z, &lookPoint);
			TargetCoors.x = lookPoint.x;
			TargetCoors.y = lookPoint.y;
			TargetCoors.z = lookPoint.z;
		}
		// Delegate the direction to the C implementation
		cam->Front = NormalisedDifference(TargetCoors, cam->Source);
		cam->Source = VAdd(cam->Source, VScale(cam->Front, 0.4f)); // rouz edit (Claude)

		TheCamera.m_AlphaForPlayerAnim1rstPerson = cam->Alpha;

		Cam_GetVectorsReadyForRW(cam);

		float Heading = VHeading(cam->Front);
		PED(TheCamera.pTargetEntity)->m_fRotationCur = Heading;
		PED(TheCamera.pTargetEntity)->m_fRotationDest = Heading;
		Placeable_SetHeading(Entity_GetPlaceable((CEntity*)TheCamera.pTargetEntity), Heading);
		Matrix_UpdateRW(MAT(TheCamera.pTargetEntity));

		if(cam->Mode == CAMERA_MODE_SNIPER_RUNABOUT){
			// no mouse wheel FOV buffering here like in normal sniper mode
			if(Pad_SniperZoomIn(Pad_GetPad(0)) || Pad_SniperZoomOut(Pad_GetPad(0))){
				if(Pad_SniperZoomOut(Pad_GetPad(0)))
					cam->FOV *= (255.0f*(*Timer_GetTimeStep()) + 10000.0f) / 10000.0f;
				else
					cam->FOV /= (255.0f*(*Timer_GetTimeStep()) + 10000.0f) / 10000.0f;
			}

			(Camera_SetMotionBlur(180, 255, 180, 120, MOTION_BLUR_SNIPER));

			if(cam->FOV > DefaultFOV)
				cam->FOV = DefaultFOV;
			if(cam->FOV < 15.0f)
				cam->FOV = 15.0f;
		}
	}

	cam->ResetStatics = false;
	RwCameraSetNearClipPlane(Scene.camera, 0.05f);
}

float fCameraNearClipMult = 0.15f;

void
Cam_Process_Sniper(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float unused20, float unused21)
{
	if(!(ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_PED))
		return;

	float BackOffset = 0.19f;
	static bool FailedTestTwelveFramesAgo = false;
	CVector HeadPos;
	CVector TargetCoors;
	TargetCoors = (*CameraTarget);

	static float TargetFOV = 0.0f;

	if(cam->ResetStatics){
		cam->Beta = PED(cam->CamTargetEntity)->m_fRotationCur + HALFPI;
		cam->Alpha = 0.0f;
		cam->m_fInitialPlayerOrientation = PED(cam->CamTargetEntity)->m_fRotationCur + HALFPI;
		FailedTestTwelveFramesAgo = false;
		// static DPadVertical unused
		// static DPadHorizontal unused
		cam->m_bCollisionChecksOn = true;
		cam->FOVSpeed = 0.0f;
		TargetFOV = cam->FOV;
		cam->ResetStatics = false;
	}

	if(PED(cam->CamTargetEntity)->bIsDucking)
		BackOffset = 0.8f;
	Matrix_UpdateRW(MAT(cam->CamTargetEntity));
	Entity_UpdateRwFrame((CEntity*)cam->CamTargetEntity);
	Entity_UpdateRpHAnim((CEntity*)cam->CamTargetEntity);
	PedIK_GetComponentPosition(&PED(cam->CamTargetEntity)->m_pedIK, (RwV3d*)&HeadPos, PED_HEAD);
	cam->Source = HeadPos;
	cam->Source.z += 0.1f;
	if(PED(cam->CamTargetEntity)->bIsDucking){
		cam->Source.x -= fDuckingBackOffset*EntForward(cam->CamTargetEntity).x;
		cam->Source.y -= fDuckingBackOffset*EntForward(cam->CamTargetEntity).y;
		cam->Source.x -= fDuckingRightOffset*EntRight(cam->CamTargetEntity).x;
		cam->Source.y -= fDuckingRightOffset*EntRight(cam->CamTargetEntity).y;
	}else{
		cam->Source.x -= BackOffset*EntForward(cam->CamTargetEntity).x;
		cam->Source.y -= BackOffset*EntForward(cam->CamTargetEntity).y;
	}

	// Look around
	bool UseMouse = false;
	float MouseX = Input_GetMouseX(); // rouz edit (ChatGPT)
	float MouseY = Input_GetMouseY(); // rouz edit (ChatGPT)
	float LookLeftRight, LookUpDown;
	if(MouseX != 0.0f || MouseY != 0.0f){
		UseMouse = true;
		LookLeftRight = -3.0f*MouseX;
		LookUpDown = 4.0f*MouseY;
	}else{
		LookLeftRight = -Pad_SniperModeLookLeftRight(Pad_GetPad(0));
		LookUpDown = Pad_SniperModeLookUpDown(Pad_GetPad(0));
	}
	if(UseMouse){
		// Delegate the change of the angles to the C implementation
		cam->Beta += Camera_MouseLookDelta(Camera_m_fMouseAccelHorzntl, LookLeftRight, cam->FOV);
		cam->Alpha += Camera_MouseLookDelta(Camera_m_fMouseAccelVertical, LookUpDown, cam->FOV);
	}else{
		float xdir = LookLeftRight < 0.0f ? -1.0f : 1.0f;
		float ydir = LookUpDown < 0.0f ? -1.0f : 1.0f;
		// Delegate the change of the angles to the C implementation
		cam->Beta += Camera_PadLookDelta(LookLeftRight, 100.0f, xdir, 0.8f, cam->FOV, (*Timer_GetTimeStep()));
		cam->Alpha += Camera_PadLookDelta(LookUpDown, 150.0f, ydir, 1.0f, cam->FOV, (*Timer_GetTimeStep()));
	}
	// Delegate the wrap of the angle to the C implementation
	CameraMath_MakeAngleLessThan180(&cam->Beta);
	// Delegate the limits of the angle to the C implementation
	cam->Alpha = Camera_ClampAlpha(cam->Alpha, 60.0f);

	// Delegate the point in the direction of the look to the C implementation
	{
		CVector lookPoint;
		Camera_LookPoint(cam->Alpha, cam->Beta, cam->Source.x, cam->Source.y, cam->Source.z, &lookPoint);
		TargetCoors.x = lookPoint.x;
		TargetCoors.y = lookPoint.y;
		TargetCoors.z = lookPoint.z;
	}

	UseMouse = false;
	int ZoomInButton = Input_GetMouseButtonAssociatedWithAction(ControlsManager.m_aSettings, PED_SNIPER_ZOOM_IN); // rouz edit (ChatGPT)
	int ZoomOutButton = Input_GetMouseButtonAssociatedWithAction(ControlsManager.m_aSettings, PED_SNIPER_ZOOM_OUT); // rouz edit (ChatGPT)
	if(ZoomInButton == rsMOUSEWHEELUPBUTTON || ZoomInButton == rsMOUSEWHEELDOWNBUTTON || ZoomOutButton == rsMOUSEWHEELUPBUTTON || ZoomOutButton == rsMOUSEWHEELDOWNBUTTON){
		if(Input_GetMouseWheelUp() || Input_GetMouseWheelDown()){ // rouz edit (ChatGPT)
			if(Pad_SniperZoomIn(Pad_GetPad(0))){
				TargetFOV = cam->FOV - 10.0f;
				UseMouse = true;
			}
			if(Pad_SniperZoomOut(Pad_GetPad(0))){
				TargetFOV = cam->FOV + 10.0f;
				UseMouse = true;
			}
		}
	}
	if((Pad_SniperZoomIn(Pad_GetPad(0)) || Pad_SniperZoomOut(Pad_GetPad(0))) && !UseMouse){
		if(Pad_SniperZoomOut(Pad_GetPad(0))){
			cam->FOV *= (255.0f*(*Timer_GetTimeStep()) + 10000.0f) / 10000.0f;
			TargetFOV = cam->FOV;
			cam->FOVSpeed = 0.0f;
		}else{
			cam->FOV /= (255.0f*(*Timer_GetTimeStep()) + 10000.0f) / 10000.0f;
			TargetFOV = cam->FOV;
			cam->FOVSpeed = 0.0f;
		}
	}else{
		if(General_AbsDiffAbove(TargetFOV, cam->FOV, 0.5f))
			WellBufferMe(TargetFOV, &cam->FOV, &cam->FOVSpeed, 0.5f, 0.25f, false);
		else
			cam->FOVSpeed = 0.0f;
	}

	(Camera_SetMotionBlur(180, 255, 180, 120, MOTION_BLUR_SNIPER));

	// Delegate the limits of the field of view to the C implementation
	cam->FOV = Camera_LimitSniperFOV(cam->FOV, DefaultFOV, cam->Mode == CAMERA_MODE_CAMERA);

	// Delegate the direction to the C implementation
	cam->Front = NormalisedDifference(TargetCoors, cam->Source);
	cam->Source = VAdd(cam->Source, VScale(cam->Front, 0.4f)); // rouz edit (Claude)

	if(cam->m_bCollisionChecksOn){
		if(!LineOfSightClear(TargetCoors, cam->Source, true, true, false, true, false, true, true)){
			RwCameraSetNearClipPlane(Scene.camera, 0.4f);
			FailedTestTwelveFramesAgo = true;
		}else{
			CVector TestPoint;
			// Delegate the point in the direction of the look to the C implementation
			{
				CVector lookPoint;
				Camera_LookPoint(cam->Alpha - DEGTORAD(20.0f), cam->Beta + DEGTORAD(35.0f), cam->Source.x, cam->Source.y, cam->Source.z, &lookPoint);
				TestPoint.x = lookPoint.x;
				TestPoint.y = lookPoint.y;
				TestPoint.z = lookPoint.z;
			}
			if(!LineOfSightClear(TestPoint, cam->Source, true, true, false, true, false, true, true)){
				RwCameraSetNearClipPlane(Scene.camera, 0.4f);
				FailedTestTwelveFramesAgo = true;
			}else{
				// Delegate the point in the direction of the look to the C implementation
				{
					CVector lookPoint;
					Camera_LookPoint(cam->Alpha - DEGTORAD(20.0f), cam->Beta - DEGTORAD(35.0f), cam->Source.x, cam->Source.y, cam->Source.z, &lookPoint);
					TestPoint.x = lookPoint.x;
					TestPoint.y = lookPoint.y;
					TestPoint.z = lookPoint.z;
				}
				if(!LineOfSightClear(TestPoint, cam->Source, true, true, false, true, false, true, true)){
					RwCameraSetNearClipPlane(Scene.camera, 0.4f);
					FailedTestTwelveFramesAgo = true;
				}else
					FailedTestTwelveFramesAgo = false;
			}
		}
	}

	if(FailedTestTwelveFramesAgo)
		RwCameraSetNearClipPlane(Scene.camera, 0.4f);
	else if(cam->Mode == CAMERA_MODE_CAMERA)
		// Delegate the near clip plane to the C implementation
		RwCameraSetNearClipPlane(Scene.camera, Camera_SniperNearClip(cam->FOV, fCameraNearClipMult, DEFAULT_NEAR));
	cam->Source = VSub(cam->Source, VScale(cam->Front, 0.4f)); // rouz edit (Claude)

	Cam_GetVectorsReadyForRW(cam);
	float Rotation = General_GetATanOfXY(cam->Front.x, cam->Front.y) - HALFPI;
	PED(TheCamera.pTargetEntity)->m_fRotationCur = Rotation;
	PED(TheCamera.pTargetEntity)->m_fRotationDest = Rotation;
}

float INIT_SYPHON_GROUND_DIST = 2.419f;
float INIT_SYPHON_ALPHA_OFFSET = -DEGTORAD(3.0f);
float INIT_SYPHON_DEGREE_OFFSET = -DEGTORAD(30.0f);
float FrontOffsetSyphon = -DEGTORAD(25.5f);	// unused
float INIT_SYPHON_Z_OFFSET = -0.5f;

void
Cam_Process_Syphon(CCam *cam, const CVector *CameraTarget, float unused22, float unused23, float unused24)
{
	cam->FOV = DefaultFOV;

	if(!(ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_PED))
		return;

	static bool CameraObscured = false;
	// unused FailedClippingTestPrevously
	static float BetaOffset;
	// unused AngleToGoTo
	// unused AngleToGoToSpeed
	// unused DistBetweenPedAndPlayerPreviouslyOn
	static float HeightDown;
	static float AlphaOffset;
	static bool NegateBetaOffset = true;
	static bool SyphonStaticsSet = false; // rouz edit (Claude)
	//+ rouz edit (Claude)
	// Set the statics from the tuning globals once, as C++ did on the first pass
	if(!SyphonStaticsSet){
		SyphonStaticsSet = true;
		BetaOffset = INIT_SYPHON_DEGREE_OFFSET;
		HeightDown = INIT_SYPHON_Z_OFFSET;
		AlphaOffset = INIT_SYPHON_ALPHA_OFFSET;
	}
	//- rouz edit (Claude)
	CVector TargetCoors;
	float fAimingDist;
	float TargetAlpha;

	bool StandingOnMovingThing = false;
	TargetCoors = (*CameraTarget);
	AlphaOffset = INIT_SYPHON_ALPHA_OFFSET;
	float GroundDist = INIT_SYPHON_GROUND_DIST;

	// Delegate the wrap of the angle to the C implementation
	CameraMath_MakeAngleLessThan180(&cam->Beta);

	float NewBeta = General_GetATanOfXY(TheCamera.m_cvecAimingTargetCoors.x - TargetCoors.x, TheCamera.m_cvecAimingTargetCoors.y - TargetCoors.y) + PI;
	if(cam->ResetStatics){
		BetaOffset = INIT_SYPHON_DEGREE_OFFSET;
		cam->Beta = General_GetATanOfXY(cam->Source.x - TargetCoors.x, cam->Source.y - TargetCoors.y);
		// some unuseds
		cam->ResetStatics = false;
	}
	if(NegateBetaOffset)
		BetaOffset = -INIT_SYPHON_DEGREE_OFFSET;
	cam->Beta = NewBeta + BetaOffset;
	cam->Source = TargetCoors;
	// Delegate the offset on the orbit to the C implementation
	{
		float orbitX, orbitY;
		Camera_OrbitOffset(GroundDist, cam->Beta, &orbitX, &orbitY);
		cam->Source.x += orbitX;
		cam->Source.y += orbitY;
	}
	CPhysical *ground = (CPhysical*)PED(cam->CamTargetEntity)->m_pCurSurface;
	if(ground && ((ENT(ground)->m_type == ENTITY_TYPE_VEHICLE) || (ENT(ground)->m_type == ENTITY_TYPE_OBJECT)))
		StandingOnMovingThing = true;
	TargetCoors.z += cam->m_fSyphonModeTargetZOffSet;

	bool PlayerTooClose = false;
	fAimingDist = VMag2D(VSub(TheCamera.m_cvecAimingTargetCoors, TargetCoors)); // rouz edit (Claude)
	if(fAimingDist < 6.5f){
		fAimingDist = 6.5f;
		PlayerTooClose = true;
	}
	TargetAlpha = General_GetATanOfXY(fAimingDist, TheCamera.m_cvecAimingTargetCoors.z - TargetCoors.z);
	if(cam->ResetStatics)	// BUG: can never happen
		cam->Alpha = -TargetAlpha;
	// Delegate the wrap of the angle to the C implementation
	CameraMath_MakeAngleLessThan180(&TargetAlpha);
	// Delegate the wrap of the angle to the C implementation
	CameraMath_MakeAngleLessThan180(&cam->Alpha);

	// inlined
	if(StandingOnMovingThing)
		WellBufferMe(-TargetAlpha, &cam->Alpha, &cam->AlphaSpeed, 0.07f/2.0f, 0.015f/2.0f, true);
	else
		WellBufferMe(-TargetAlpha, &cam->Alpha, &cam->AlphaSpeed, 0.07f, 0.015f, true);

	// Delegate the rise of the camera to the C implementation
	cam->Source.z += Camera_GroundHeightGain(GroundDist, cam->Alpha, AlphaOffset);
	if(cam->Source.z < TargetCoors.z + HeightDown)
		cam->Source.z = TargetCoors.z + HeightDown;

	if(!PlayerTooClose){
		CColPoint point;
		CEntity *entity = nil;
		World_pIgnoreEntity = cam->CamTargetEntity;
		if(ProcessLineOfSight(TheCamera.m_cvecAimingTargetCoors, cam->Source, &point, &entity, true, false, false, true, false, false, true, false)){
			CVector TestFront = VSub(TheCamera.m_cvecAimingTargetCoors, cam->Source); // rouz edit (Claude)
			TestFront = VNormalise(TestFront);
			CVector CamToPlayer = VSub((*CameraTarget), cam->Source); // rouz edit (Claude)
			CVector CamToCol = VSub(CVOf(point.point), cam->Source); // rouz edit (Claude)
			if(VDot(TestFront, CamToCol) > VDot(TestFront, CamToPlayer)){
				// collision is beyond player
				float ColDist = VMag(VSub(TheCamera.m_cvecAimingTargetCoors, CVOf(point.point))); // rouz edit (Claude)
				CVector PlayerToTarget = VSub(TheCamera.m_cvecAimingTargetCoors, (*CameraTarget)); // rouz edit (Claude)
				float PlayerToTargetDist = VMag(PlayerToTarget);
				PlayerToTarget = VNormalise(PlayerToTarget);
				CVector Center = VSub(TheCamera.m_cvecAimingTargetCoors, VScale(PlayerToTarget, ColDist)); // rouz edit (Claude)
				float Radius = VMag(VSub(CVOf(point.point), Center)); // rouz edit (Claude)
				if(World_TestSphereAgainstWorld(Center, Radius, nil, true, false, false, true, false, true)){
					CVector LineToCol = VSub(CVOf(gaTempSphereColPoints[0].point), Center); // rouz edit (Claude)
					LineToCol = VSub(LineToCol, VScale(PlayerToTarget, VDot(LineToCol, PlayerToTarget))); // rouz edit (Claude)
					// unused
					CVector LineToPrevCol = VSub(CVOf(point.point), Center); // rouz edit (Claude)
					LineToPrevCol = VSub(LineToPrevCol, VScale(PlayerToTarget, VDot(LineToPrevCol, PlayerToTarget))); // rouz edit (Claude)
					float LineDist = VMag(LineToCol);
					// Delegate the angle to turn by to the C implementation
					float NewBetaOffset = Camera_SyphonBetaOffset(LineDist, ColDist, PlayerToTargetDist, GroundDist);
					if(NewBetaOffset < BetaOffset){
						float Ratio = NewBetaOffset / BetaOffset;
						BetaOffset = NewBetaOffset;
						cam->Beta = NewBeta + NewBetaOffset;
						// Delegate the ratio limit to the C implementation
						GroundDist *= Camera_ClampedGroundRatio(Ratio);
						// Delegate the offset of the camera from its target to the C implementation
						float orbitX, orbitY;
						Camera_OrbitOffset(GroundDist, cam->Beta, &orbitX, &orbitY);
						cam->Source.x = TargetCoors.x + orbitX;
						cam->Source.y = TargetCoors.y + orbitY;
						cam->Source.z += (1.0f-Ratio)*0.5f;
					}
				}
			}
		}
		World_pIgnoreEntity = nil;
	}

	cam->Front = VSub(TheCamera.m_cvecAimingTargetCoors, cam->Source); // rouz edit (Claude)
	float TargetDistGround = VMag2D(cam->Front);
	cam->Front = VNormalise(cam->Front);
	cam->m_cvecTargetCoorsForFudgeInter = VAdd(cam->Source, VScale(cam->Front, TargetDistGround)); // rouz edit (Claude)
	cam->m_cvecTargetCoorsForFudgeInter.z = TargetCoors.z;

	CVector OrigSource = cam->Source;
	(Camera_AvoidTheGeometry(&OrigSource, VTMP(VAdd((*CameraTarget), V3(0.0f, 0.0f, 0.75f))), &cam->Source, cam->FOV)); // rouz edit (Claude)
	cam->Source.z = OrigSource.z;

	Cam_GetVectorsReadyForRW(cam);
}

void
Cam_Process_Syphon_Crim_In_Front(CCam *cam, const CVector *CameraTarget, float unused25, float unused26, float unused27)
{
	cam->FOV = DefaultFOV;

	if(!(ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_PED))
		return;

	CVector TargetCoors = (*CameraTarget);
	CVector vDist;
	float fDist, TargetDist;
	float zOffset;
	float AimingAngle;

	TargetDist = TheCamera.m_fPedZoomValueSmooth * 0.5f + 4.0f;
	vDist = VSub(cam->Source, TargetCoors); // rouz edit (Claude)
	fDist = VMag2D(vDist);
	zOffset = TargetDist - 2.65f;
	if(zOffset < 0.0f)
		zOffset = 0.0f;
	if(zOffset == 0.0f)
		cam->Source = VAdd(TargetCoors, V3(1.0f, 1.0f, zOffset)); // rouz edit (Claude)
	else
		cam->Source = VAdd(TargetCoors, V3(vDist.x / fDist * TargetDist, vDist.y / fDist * TargetDist, zOffset)); // rouz edit (Claude)

	AimingAngle = General_GetATanOfXY(TheCamera.m_cvecAimingTargetCoors.x - TargetCoors.x, TheCamera.m_cvecAimingTargetCoors.y - TargetCoors.y);
	// Delegate the wrap of the angle to the C implementation
	CameraMath_MakeAngleLessThan180(&AimingAngle);

	if(cam->ResetStatics){
		if(AimingAngle > 0.0f)
			cam->m_fPlayerInFrontSyphonAngleOffSet = -cam->m_fPlayerInFrontSyphonAngleOffSet;
		cam->ResetStatics = false;
	}

	if(TheCamera.PlayerWeaponMode.Mode == CAMERA_MODE_SYPHON)
		cam->Beta = AimingAngle + cam->m_fPlayerInFrontSyphonAngleOffSet;

	cam->Source.x = TargetCoors.x;
	cam->Source.y = TargetCoors.y;
	// Delegate the offset on the orbit to the C implementation
	{
		float orbitX, orbitY;
		Camera_OrbitOffset(TargetDist, cam->Beta, &orbitX, &orbitY);
		cam->Source.x += orbitX;
		cam->Source.y += orbitY;
	}

	TargetCoors = (*CameraTarget);
	TargetCoors.z += cam->m_fSyphonModeTargetZOffSet;
	cam->m_cvecTargetCoorsForFudgeInter = TargetCoors;

	CVector OrigSource = cam->Source;
	(Camera_AvoidTheGeometry(&OrigSource, &TargetCoors, &cam->Source, cam->FOV));

	cam->Front = VSub(TargetCoors, cam->Source); // rouz edit (Claude)
	Cam_GetVectorsReadyForRW(cam);
}

float MAX_HEIGHT_UP = 15.0f;
float WATER_Z_ADDITION = 2.75f;
float WATER_Z_ADDITION_MIN = 1.5f;
float SMALLBOAT_CLOSE_ALPHA_MINUS = 0.2f;
float afBoatBetaDiffMult[3] = { 0.15f, 0.07f, 0.01f };
float afBoatBetaSpeedDiffMult[3] = { 0.02f, 0.015f, 0.005f };

void
Cam_Process_BehindBoat(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float unused28, float unused29)
{
	if(!(ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_VEHICLE)){
		cam->ResetStatics = false;
		return;
	}

	CVector TargetCoors = (*CameraTarget);
	float DeltaBeta = 0.0f;
	static float TargetWhenChecksWereOn = 0.0f;
	static float CenterObscuredWhenChecksWereOn = 0.0f;
	static float WaterZAddition = 2.75f;
	float WaterLevel = 0.0f;
	float MaxHeightUp = MAX_HEIGHT_UP;
	static float WaterLevelBuffered = 0.0f;
	static float WaterLevelSpeed = 0.0f;
	float BetaDiffMult = 0.0f;
	float BetaSpeedDiffMult = 0.0f;

	cam->Beta = General_GetATanOfXY(TargetCoors.x - cam->Source.x, TargetCoors.y - cam->Source.y);
	cam->FOV = DefaultFOV;
	float TargetAlpha = 0.0f;

	if(cam->ResetStatics){
		CenterObscuredWhenChecksWereOn = 0.0f;
		TargetWhenChecksWereOn = 0.0f;
	}else if(cam->DirectionWasLooking != LOOKING_FORWARD)
		cam->Beta = TargetOrientation;

	if(!WaterLevel_GetWaterLevelNoWaves(TargetCoors.x, TargetCoors.y, TargetCoors.z, &WaterLevel))
		WaterLevel = TargetCoors.z - 0.5f;
	if(cam->ResetStatics){
		WaterLevelBuffered = WaterLevel;
		WaterLevelSpeed = 0.0f;
	}
	WellBufferMe(WaterLevel, &WaterLevelBuffered, &WaterLevelSpeed, 0.2f, 0.07f, false);

	static float FixerForGoingBelowGround = 0.4f;
	if(-FixerForGoingBelowGround < TargetCoors.z-WaterLevelBuffered+WATER_Z_ADDITION)
		WaterLevelBuffered += TargetCoors.z-WaterLevelBuffered+WATER_Z_ADDITION - FixerForGoingBelowGround;

	CVector BoatDimensions = CVOf(Box_GetSize(&EntityColModel(cam->CamTargetEntity)->boundingBox));
	float BoatSize = VMag2D(BoatDimensions);
	int index = 0;
	(Camera_GetArrPosForVehicleType(Vehicle_GetAppearance((CVehicle*)cam->CamTargetEntity), &index));
	if(TheCamera.CarZoomIndicator == CAM_ZOOM_1){
		TargetAlpha = ZmOneAlphaOffset[index];
		BetaDiffMult = afBoatBetaDiffMult[0];
		BetaSpeedDiffMult = afBoatBetaSpeedDiffMult[0];
	}else if(TheCamera.CarZoomIndicator == CAM_ZOOM_2){
		TargetAlpha = ZmTwoAlphaOffset[index];
		BetaDiffMult = afBoatBetaDiffMult[1];
		BetaSpeedDiffMult = afBoatBetaSpeedDiffMult[1];
	}else if(TheCamera.CarZoomIndicator == CAM_ZOOM_3){
		TargetAlpha = ZmThreeAlphaOffset[index];
		BetaDiffMult = afBoatBetaDiffMult[2];
		BetaSpeedDiffMult = afBoatBetaSpeedDiffMult[2];
	}
	if(TheCamera.CarZoomIndicator == CAM_ZOOM_1 && BoatSize < 10.0f){
		TargetAlpha -= SMALLBOAT_CLOSE_ALPHA_MINUS;
		BoatSize = 10.0f;
	}else if(CullZones_Cam1stPersonForPlayer()){
		float Water = 0.0f;
		// useless call
		//CWaterLevel::GetWaterLevelNoWaves(TargetCoors.x, TargetCoors.y, TargetCoors.z, &Water);
		Water = (WaterLevel + WATER_Z_ADDITION_MIN - WaterLevelBuffered - WATER_Z_ADDITION)/(BoatDimensions.z/2.0f + MaxHeightUp);
		TargetAlpha = General_AsinClamped(Water);
	}

	if(cam->ResetStatics){
		cam->Alpha = TargetAlpha;
		cam->AlphaSpeed = 0.0f;
	}
	WellBufferMe(TargetAlpha, &cam->Alpha, &cam->AlphaSpeed, 0.15f, 0.07f, true);

	if(cam->ResetStatics){
		cam->Beta = TargetOrientation;
		DeltaBeta = 0.0f;
	}
	// inlined
	WellBufferMe(TargetOrientation, &cam->Beta, &cam->BetaSpeed, BetaDiffMult * VMag(MOVESPEED(cam->CamTargetEntity)), BetaSpeedDiffMult, true);

	// Delegate the offset behind the boat to the C implementation
	{
		float boatDistance = TheCamera.CarZoomValueSmooth+BoatSize;
		float orbitX, orbitY;
		Camera_OrbitOffset(boatDistance, cam->Beta, &orbitX, &orbitY);
		cam->Source = VAdd(V3(-orbitX, -orbitY, boatDistance * 0.0f), TargetCoors); // rouz edit (Claude)
	}
	cam->Source.z = WaterLevelBuffered + WATER_Z_ADDITION + (BoatDimensions.z/2.0f + MaxHeightUp) * Sin(cam->Alpha);

	cam->m_cvecTargetCoorsForFudgeInter = TargetCoors;
	CVector OrigSource = cam->Source;
	(Camera_AvoidTheGeometry(&OrigSource, &TargetCoors, &cam->Source, cam->FOV));
	// Delegate the direction to the C implementation
	cam->Front = NormalisedDifference(TargetCoors, cam->Source);


	float TargetRoll;
	if(Pad_GetDPadLeft(Pad_GetPad(0)) || Pad_GetDPadRight(Pad_GetPad(0))){
#ifdef FIX_BUGS
		float fwdSpeed = 180.0f*VDot(MOVESPEED(cam->CamTargetEntity), EntForward(cam->CamTargetEntity));
		if(fwdSpeed > 210.0f) fwdSpeed = 210.0f;
#endif
		if(Pad_GetDPadLeft(Pad_GetPad(0)))
			TargetRoll = DEGTORAD(10.0f)*TiltOverShoot[index] + cam->f_max_role_angle;
		else
			TargetRoll = -(DEGTORAD(10.0f)*TiltOverShoot[index] + cam->f_max_role_angle);
		CVector FwdTarget = EntForward(cam->CamTargetEntity);
		FwdTarget = VNormalise(FwdTarget);
		float AngleDiff = VDot(FwdTarget, cam->Front);
		AngleDiff = Camera_DirectionAngle(AngleDiff);
#ifdef FIX_BUGS
		TargetRoll *= fwdSpeed/210.0f * Sin(AngleDiff);
#else
		TargetRoll *= Sin(AngleDiff);
#endif
	}else{
		float fwdSpeed = 180.0f*VDot(MOVESPEED(cam->CamTargetEntity), EntForward(cam->CamTargetEntity));
		if(fwdSpeed > 210.0f) fwdSpeed = 210.0f;
		TargetRoll = Pad_GetLeftStickX(Pad_GetPad(0))/128.0f * fwdSpeed/210.0f;
		CVector FwdTarget = EntForward(cam->CamTargetEntity);
		FwdTarget = VNormalise(FwdTarget);
		float AngleDiff = VDot(FwdTarget, cam->Front);
		AngleDiff = Camera_DirectionAngle(AngleDiff);
		TargetRoll *= (DEGTORAD(10.0f)*TiltOverShoot[index] + cam->f_max_role_angle) * Sin(AngleDiff);
	}

	WellBufferMe(TargetRoll, &cam->f_Roll, &cam->f_rollSpeed, 0.15f, 0.07f, false);
	// Delegate the up vector to the C implementation
	{
		Camera_UpFromRoll(cam->f_Roll, &cam->Up);
	}
	cam->Up = VNormalise(cam->Up);
	cam->Front = VNormalise(cam->Front);
	// Delegate the up vector of the camera to the C implementation
	{
		CVector newUpC;
		Camera_PerpendicularUp(&cam->Front, &cam->Up, true, &newUpC);
		cam->Up = V3(newUpC.x, newUpC.y, newUpC.z);
	}

	cam->ResetStatics = false;
}

float FIGHT_HORIZ_DIST = 3.0f;
float FIGHT_VERT_DIST = 1.0f;
float FIGHT_BETA_ANGLE = 125.0f;

void
Cam_Process_Fight_Cam(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float unused30, float unused31)
{
	if(!(ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_PED))
		return;

	cam->FOV = DefaultFOV;
	float HorizDist = FIGHT_HORIZ_DIST;
	float VertDist = FIGHT_VERT_DIST;
	float BetaLeft, BetaRight, DeltaBetaLeft, DeltaBetaRight;
	static bool PreviouslyFailedBuildingChecks = false;
	float TargetCamHeight;
	CVector TargetCoors;

	cam->m_fMinDistAwayFromCamWhenInterPolating = FIGHT_HORIZ_DIST;
	cam->Front = VSub(cam->Source, (*CameraTarget)); // rouz edit (Claude)
	if(cam->ResetStatics)
		cam->Beta = General_GetATanOfXY(cam->Front.x, cam->Front.y);
	// Delegate the wrap of the angle to the C implementation
	CameraMath_MakeAngleLessThan180(&TargetOrientation);
	// Delegate the wrap of the angle to the C implementation
	CameraMath_MakeAngleLessThan180(&cam->Beta);

	// Figure out Beta
	BetaLeft = TargetOrientation - DEGTORAD(FIGHT_BETA_ANGLE);
	BetaRight = TargetOrientation + DEGTORAD(FIGHT_BETA_ANGLE);
	DeltaBetaLeft = cam->Beta - BetaLeft;
	DeltaBetaRight = cam->Beta - BetaRight;
	// Delegate the wrap of the angle to the C implementation
	CameraMath_MakeAngleLessThan180(&DeltaBetaLeft);
	// Delegate the wrap of the angle to the C implementation
	CameraMath_MakeAngleLessThan180(&DeltaBetaRight);

	if(cam->ResetStatics){
		// Delegate the choice of the smaller angle to the C implementation
		cam->m_fTargetBeta = Camera_SmallerDelta(DeltaBetaLeft, DeltaBetaRight);
		cam->m_fBufferedTargetOrientation = TargetOrientation;
		cam->m_fBufferedTargetOrientationSpeed = 0.0f;
		cam->m_bCollisionChecksOn = true;
		cam->BetaSpeed = 0.0f;
	}else if(Pad_WeaponJustDown(Pad_GetPad(0))){
		// Delegate the choice of the smaller angle to the C implementation
		cam->m_fTargetBeta = Camera_SmallerDelta(DeltaBetaLeft, DeltaBetaRight);
	}

	WellBufferMe(cam->m_fTargetBeta, &cam->Beta, &cam->BetaSpeed, 0.015f, 0.007f, true);

	cam->Source = VAdd((*CameraTarget), VScale(V3(Cos(cam->Beta), Sin(cam->Beta), 0.0f), HorizDist)); // rouz edit (Claude)
	cam->Source.z += VertDist;

	WellBufferMe(TargetOrientation, &cam->m_fBufferedTargetOrientation, &cam->m_fBufferedTargetOrientationSpeed, 0.07f, 0.004f, true);
	TargetCoors = VAdd((*CameraTarget), VScale(V3(Cos(cam->m_fBufferedTargetOrientation), Sin(cam->m_fBufferedTargetOrientation), 0.0f), 0.1f)); // rouz edit (Claude)

	TargetCamHeight = (*CameraTarget).z - cam->Source.z + Max(cam->m_fPedBetweenCameraHeightOffset, cam->m_fDimensionOfHighestNearCar) + VertDist;
	if(TargetCamHeight > cam->m_fCamBufferedHeight)
		WellBufferMe(TargetCamHeight, &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed, 0.15f, 0.04f, false);
	else
		WellBufferMe(0.0f, &cam->m_fCamBufferedHeight, &cam->m_fCamBufferedHeightSpeed, 0.08f, 0.0175f, false);
	cam->Source.z += cam->m_fCamBufferedHeight;

	cam->m_cvecTargetCoorsForFudgeInter = TargetCoors;
	CVector OrigSource = cam->Source;
	(Camera_AvoidTheGeometry(&OrigSource, &TargetCoors, &cam->Source, cam->FOV));
	// Delegate the direction to the C implementation
	cam->Front = NormalisedDifference(TargetCoors, cam->Source);
	Cam_GetVectorsReadyForRW(cam);

	cam->ResetStatics = false;
}

/*
// Spline format is this, but game doesn't seem to use any kind of struct:
struct Spline
{
	float numFrames;
	struct {
		float time;
		float f[3];	// CVector for Vector spline
	} frames[1];	// numFrames
};
*/

// These two functions are pretty ugly

#define MS(t) (uint32)((t)*1000.0f)

void
FindSplinePathPositionFloat(float *out, float *spline, uint32 time, uint32 *marker)
{
	// Delegate the position in the spline to the C implementation
	bool outOfRange;
	float a = Camera_SplineFraction(spline, time, &(*marker), 4, &outOfRange);
	*out = Camera_BezierBlend(a, spline[(*marker)-3], spline[(*marker)-1], spline[(*marker)+2], spline[(*marker)+1]);
}

void
FindSplinePathPositionVector(CVector *out, float *spline, uint32 time, uint32 *marker)
{
	// Delegate the position in the spline to the C implementation
	uint32 numFrames = spline[0];
	bool outOfRange;
	float a = Camera_SplineFraction(spline, time, &(*marker), 10, &outOfRange);
	if(outOfRange){
		printf("Arraymarker %i \n", (*marker));
		printf("Path zero %i \n", numFrames);
	}

	out->x = Camera_BezierBlend(a, spline[(*marker)-9], spline[(*marker)-3], spline[(*marker)+4], spline[(*marker)+1]);
	out->y = Camera_BezierBlend(a, spline[(*marker)-8], spline[(*marker)-2], spline[(*marker)+5], spline[(*marker)+2]);
	out->z = Camera_BezierBlend(a, spline[(*marker)-7], spline[(*marker)-1], spline[(*marker)+6], spline[(*marker)+3]);
	*out = VAdd(*out, TheCamera.m_vecCutSceneOffset); // rouz edit (Claude)
}

void
Cam_Process_FlyBy(CCam *cam, const CVector *unused32, float unused33, float unused34, float unused35)
{
	float UpAngle = 0.0f;
	static float FirstFOVValue = 0.0f;
	static float PsuedoFOV;
	static uint32 ArrayMarkerFOV;
	static uint32 ArrayMarkerUp;
	static uint32 ArrayMarkerSource;
	static uint32 ArrayMarkerFront;

	if(TheCamera.m_bcutsceneFinished)
		return;
#ifdef FIX_BUGS
	// this would crash, not nice when cycling debug mode
	if(TheCamera.m_arrPathArray[0].m_arr_PathData == nil)
		return;
#endif

	cam->Up = V3(0.0f, 0.0f, 1.0f);
	if(TheCamera.m_bStartingSpline)
		cam->m_fTimeElapsedFloat += Timer_GetTimeStepNonClippedInMilliseconds();
	else{
		cam->m_fTimeElapsedFloat = 0.0f;
		cam->m_uiFinishTime = MS(TheCamera.m_arrPathArray[2].m_arr_PathData[10*((int)TheCamera.m_arrPathArray[2].m_arr_PathData[0]-1) + 1]);
		TheCamera.m_bStartingSpline = true;
		FirstFOVValue = TheCamera.m_arrPathArray[0].m_arr_PathData[2];
		PsuedoFOV = TheCamera.m_arrPathArray[0].m_arr_PathData[2];
		ArrayMarkerFOV = 5;
		ArrayMarkerUp = 5;
		ArrayMarkerSource = 11;
		ArrayMarkerFront = 11;
	}

	float fTime = cam->m_fTimeElapsedFloat;
	uint32 uiFinishTime = cam->m_uiFinishTime;
	uint32 uiTime = fTime;
	if(uiTime < uiFinishTime){
		TheCamera.m_fPositionAlongSpline = (float) uiTime / uiFinishTime;

		// Advance to the spline segment of the time
		ArrayMarkerSource = CameraMath_AdvanceSplineMarker(TheCamera.m_arrPathArray[2].m_arr_PathData, ArrayMarkerSource, uiTime, 10);
		FindSplinePathPositionVector(&cam->Source, TheCamera.m_arrPathArray[2].m_arr_PathData, uiTime, &ArrayMarkerSource);

		// Advance to the spline segment of the time
		ArrayMarkerFront = CameraMath_AdvanceSplineMarker(TheCamera.m_arrPathArray[3].m_arr_PathData, ArrayMarkerFront, uiTime, 10);
		FindSplinePathPositionVector(&cam->Front, TheCamera.m_arrPathArray[3].m_arr_PathData, uiTime, &ArrayMarkerFront);

		// Advance to the spline segment of the time
		ArrayMarkerUp = CameraMath_AdvanceSplineMarker(TheCamera.m_arrPathArray[1].m_arr_PathData, ArrayMarkerUp, uiTime, 4);
		FindSplinePathPositionFloat(&UpAngle, TheCamera.m_arrPathArray[1].m_arr_PathData, uiTime, &ArrayMarkerUp);
		// Delegate the up vector of the fly-by camera to the C implementation
		UpAngle = Camera_FlyByUp(UpAngle, &cam->Up.x, &cam->Up.z);

		// Advance to the spline segment of the time
		ArrayMarkerFOV = CameraMath_AdvanceSplineMarker(TheCamera.m_arrPathArray[0].m_arr_PathData, ArrayMarkerFOV, uiTime, 4);
		FindSplinePathPositionFloat(&PsuedoFOV, TheCamera.m_arrPathArray[0].m_arr_PathData, uiTime, &ArrayMarkerFOV);

		cam->m_cvecTargetCoorsForFudgeInter = cam->Front;
		// Delegate the direction to the C implementation
		cam->Front = NormalisedDifference(cam->Front, cam->Source);
		// Delegate the up vector of the camera to the C implementation
		{
			CVector newUpC;
			Camera_PerpendicularUp(&cam->Front, &cam->Up, false, &newUpC);
			cam->Up = V3(newUpC.x, newUpC.y, newUpC.z);
		}
	}else if(uiTime >= uiFinishTime){
		// end
		ArrayMarkerSource = (TheCamera.m_arrPathArray[2].m_arr_PathData[0] - 1)*10 + 1;
		ArrayMarkerFront = (TheCamera.m_arrPathArray[3].m_arr_PathData[0] - 1)*10 + 1;
		ArrayMarkerUp = (TheCamera.m_arrPathArray[1].m_arr_PathData[0] - 1)*4 + 1;
		ArrayMarkerFOV = (TheCamera.m_arrPathArray[0].m_arr_PathData[0] - 1)*4 + 1;

		FindSplinePathPositionVector(&cam->Source, TheCamera.m_arrPathArray[2].m_arr_PathData, uiTime, &ArrayMarkerSource);
		FindSplinePathPositionVector(&cam->Front, TheCamera.m_arrPathArray[3].m_arr_PathData, uiTime, &ArrayMarkerFront);
		FindSplinePathPositionFloat(&UpAngle, TheCamera.m_arrPathArray[1].m_arr_PathData, uiTime, &ArrayMarkerUp);
		// Delegate the up vector of the fly-by camera to the C implementation
		UpAngle = Camera_FlyByUp(UpAngle, &cam->Up.x, &cam->Up.z);
		FindSplinePathPositionFloat(&PsuedoFOV, TheCamera.m_arrPathArray[0].m_arr_PathData, uiTime, &ArrayMarkerFOV);

		TheCamera.m_fPositionAlongSpline = 1.0f;
		ArrayMarkerFOV = 0;
		ArrayMarkerUp = 0;
		ArrayMarkerSource = 0;
		ArrayMarkerFront = 0;

		cam->m_cvecTargetCoorsForFudgeInter = cam->Front;
		// Delegate the direction to the C implementation
		cam->Front = NormalisedDifference(cam->Front, cam->Source);
		// Delegate the up vector of the camera to the C implementation
		{
			CVector newUpC;
			Camera_PerpendicularUp(&cam->Front, &cam->Up, false, &newUpC);
			cam->Up = V3(newUpC.x, newUpC.y, newUpC.z);
		}
	}
	cam->FOV = PsuedoFOV;
}

CVector vecWheelCamBoatOffset = { -0.5f, -0.8f, 0.3f };
CVector vecWheelCamBoatOffsetAlt = { 0.2f, -0.2f, -0.3f };
float fWheelCamCarXOffset = 0.33f;
float fWheelCamBikeXOffset = 0.2f;

bool
Cam_Process_WheelCam(CCam *cam, const CVector *unused36, float unused37, float unused38, float unused39)
{
	cam->FOV = DefaultFOV;

	CVector WheelPos;
	if((ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_PED)){
		// what? ped with wheels or what?
		cam->Source = MatTimes3x3(cam->CamTargetEntity, V3(-0.3f, -0.5f, 0.1f));
		cam->Source = VAdd(cam->Source, EntityPos(cam->CamTargetEntity)); // rouz edit (Claude)
		cam->Front = V3(1.0f, 0.0f, 0.0f);
	}else{
		WheelPos = CVOf(EntityColModel(cam->CamTargetEntity)->boundingBox.min);
		WheelPos.x -= 0.33f;
		WheelPos.y = -2.3f;
		WheelPos.z = 0.3f;
		cam->Source = MatTimes(cam->CamTargetEntity, WheelPos);
		cam->Front = EntForward(cam->CamTargetEntity);
	}

	CVector NewUp, Right;
	if((ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_VEHICLE) &&
	   (Vehicle_GetAppearance((CVehicle*)cam->CamTargetEntity) == VEHICLE_APPEARANCE_HELI ||
	    Vehicle_GetAppearance((CVehicle*)cam->CamTargetEntity) == VEHICLE_APPEARANCE_PLANE)){
		WheelPos.x = -1.55f;
		Right = EntRight(cam->CamTargetEntity);
		NewUp = EntUp(cam->CamTargetEntity);
		cam->Source = MatTimes(cam->CamTargetEntity, WheelPos);
	}else if((ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_VEHICLE) && (VEH(cam->CamTargetEntity)->m_vehType == VEHICLE_TYPE_BOAT)){
		NewUp = V3(0.0f, 0.0f, 1.0f);
		// Delegate the right and up vectors of the camera to the C implementation
		CVector rightC;
		CVector NewUpC;
		{
			Camera_RightAndUp(&cam->Front, &NewUp, true, &rightC, &NewUpC);
		}
		Right = V3(rightC.x, rightC.y, rightC.z);
		NewUp = V3(NewUpC.x, NewUpC.y, NewUpC.z);

		CVector BoatCamPos = V3(0.0f, 0.0f, 0.0f);
		if(VEH(cam->CamTargetEntity)->pDriver){
			PedIK_GetComponentPosition(&PED(VEH(cam->CamTargetEntity)->pDriver)->m_pedIK, (RwV3d*)&BoatCamPos, PED_HEAD);
			BoatCamPos = VAdd(BoatCamPos, VScale(MOVESPEED(cam->CamTargetEntity), (*Timer_GetTimeStep()))); // rouz edit (Claude)
			BoatCamPos = VAdd(BoatCamPos, VScale(Right, vecWheelCamBoatOffset.x)); // rouz edit (Claude)
			BoatCamPos = VAdd(BoatCamPos, VScale(EntForward(cam->CamTargetEntity), vecWheelCamBoatOffset.y)); // rouz edit (Claude)
			BoatCamPos.z += vecWheelCamBoatOffset.z;
			if(ENT(cam->CamTargetEntity)->m_modelIndex == MI_PREDATOR){
				BoatCamPos = VAdd(BoatCamPos, VScale(Right, vecWheelCamBoatOffsetAlt.x)); // rouz edit (Claude)
				BoatCamPos = VAdd(BoatCamPos, VScale(EntForward(cam->CamTargetEntity), vecWheelCamBoatOffsetAlt.y)); // rouz edit (Claude)
				BoatCamPos.z += vecWheelCamBoatOffsetAlt.z;
			}
			cam->Source = BoatCamPos;
		}else
			cam->Source.z += 2.0f*vecWheelCamBoatOffset.z;
	}else if((ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_VEHICLE) && (VEH(cam->CamTargetEntity)->m_vehType == VEHICLE_TYPE_BIKE)){
		NewUp = V3(0.0f, 0.0f, 1.0f);
		// Delegate the right and up vectors of the camera to the C implementation
		CVector rightC;
		CVector NewUpC;
		{
			Camera_RightAndUp(&cam->Front, &NewUp, true, &rightC, &NewUpC);
		}
		Right = V3(rightC.x, rightC.y, rightC.z);
		NewUp = V3(NewUpC.x, NewUpC.y, NewUpC.z);

		WheelPos.z += fWheelCamCarXOffset - fWheelCamBikeXOffset;
		cam->Source = EntityPos(cam->CamTargetEntity);
		cam->Source = VAdd(cam->Source, VScale(EntRight(cam->CamTargetEntity), WheelPos.x)); // rouz edit (Claude)
		cam->Source = VAdd(cam->Source, VScale(cam->Front, WheelPos.y)); // rouz edit (Claude)
		cam->Source = VAdd(cam->Source, VScale(cam->Up, WheelPos.z)); // rouz edit (Claude)
	}else{
		NewUp = V3(0.0f, 0.0f, 1.0f);
		// Delegate the right and up vectors of the camera to the C implementation
		CVector NewUpC;
		{
			Camera_RightAndUp(&cam->Front, &NewUp, true, &Right, &NewUpC);
		}
		NewUp = V3(NewUpC.x, NewUpC.y, NewUpC.z);
	}

	// Delegate the roll of the wheel camera to the C implementation
	float RollCos, RollSin;
	Camera_WheelCamRoll((*Timer_GetTimeInMilliseconds()), &RollCos, &RollSin);
	cam->Up = VAdd(VScale(NewUp, RollCos), VScale(Right, RollSin)); // rouz edit (Claude)

	CEntity *entity = nil;
	CColPoint point;
	World_pIgnoreEntity = cam->CamTargetEntity;
	bool blocked = ProcessLineOfSight(cam->Source, EntityPos(cam->CamTargetEntity), &point, &entity, true, false, false, true, false, false, true, false);
	World_pIgnoreEntity = nil;
	return !blocked;
}

int BOAT_UNDERWATER_CAM_BLUR = 20;
float BOAT_UNDERWATER_CAM_COLORMAG_LIMIT = 10.0f;

//--MIAIM: done
void
Cam_Process_Fixed(CCam *cam, const CVector *CameraTarget, float unused40, float unused41, float unused42)
{
	if(cam->DirectionWasLooking != LOOKING_FORWARD)
		cam->DirectionWasLooking = LOOKING_FORWARD;

	cam->Source = cam->m_cvecCamFixedModeSource;
	// Delegate the direction to the C implementation
	cam->Front = NormalisedDifference((*CameraTarget), cam->Source);
	cam->m_cvecTargetCoorsForFudgeInter = (*CameraTarget);
	Cam_GetVectorsReadyForRW(cam);

	// Delegate the up vector of the fixed camera to the C implementation
	{
		Camera_FixedModeUp(&cam->Front, &cam->m_cvecCamFixedModeUpOffSet, &cam->Up);
	}

	cam->FOV = DefaultFOV;
	if(TheCamera.m_bUseSpecialFovTrain)
		cam->FOV = TheCamera.m_fFovForTrain;

	float WaterZ = 0.0f;
	if(WaterLevelAt(cam->Source, &WaterZ, true) && cam->Source.z < WaterZ){
		// Delegate the luminance of the water to the C implementation
		float WaterLum = Camera_WaterLuminance(TimeCycle_GetWaterRed(), TimeCycle_GetWaterGreen(), TimeCycle_GetWaterBlue());
		if(WaterLum > BOAT_UNDERWATER_CAM_COLORMAG_LIMIT){
			float f = BOAT_UNDERWATER_CAM_COLORMAG_LIMIT/WaterLum;
			(Camera_SetMotionBlur(TimeCycle_GetWaterRed()*f, TimeCycle_GetWaterGreen()*f, TimeCycle_GetWaterBlue()*f, BOAT_UNDERWATER_CAM_BLUR, MOTION_BLUR_LIGHT_SCENE));
		}else{
			(Camera_SetMotionBlur(TimeCycle_GetWaterRed(), TimeCycle_GetWaterGreen(), TimeCycle_GetWaterBlue(), BOAT_UNDERWATER_CAM_BLUR, MOTION_BLUR_LIGHT_SCENE));
		}
	}

#ifdef PC_PLAYER_CONTROLS
	if(Frontend_GetControlMethod() == CONTROL_STANDARD && Cam_Using3rdPersonMouseCam(cam)){
		CPed *player = (CPed*)FindPlayerPed();
		if(player && PedLogic_CanStrafeOrMouseControl((const CPedData*)PED(player), Camera_bFreeCam)){
			float Heading = VHeading(cam->Front);
			PED(TheCamera.pTargetEntity)->m_fRotationCur = Heading;
			PED(TheCamera.pTargetEntity)->m_fRotationDest = Heading;
			Placeable_SetHeading(Entity_GetPlaceable((CEntity*)TheCamera.pTargetEntity), Heading);
			Matrix_UpdateRW(MAT(TheCamera.pTargetEntity));
		}
	}
#endif
}

void
Cam_Process_LightHouse(CCam *cam, const CVector *CameraTarget, float unused43, float unused44, float unused45)
{
	static float Timer;

	cam->Source = (*CameraTarget);
	cam->Source.x = 474.3f;
	cam->Source.y = -1717.6f;

	// Delegate to the C implementation
	int CamMode = CameraMath_LightHouseMode(&Timer, (*CameraTarget).z, VMag2D(VSub((*CameraTarget), cam->Source)), (*Timer_GetTimeStep())); // rouz edit (Claude)

	if(CamMode == 2){
		cam->Source.z = 57.5f;
		// Delegate the direction to the C implementation
		cam->Front = NormalisedDifference(cam->Source, (*CameraTarget));
		cam->Source.x = (*CameraTarget).x - 5.0f*cam->Front.x;
		cam->Source.y = (*CameraTarget).y - 5.0f*cam->Front.y;
	}else if(CamMode == 1){
		// Delegate the direction to the C implementation
		cam->Front = NormalisedDifference((*CameraTarget), cam->Source);
		cam->Source.x = (*CameraTarget).x - 2.0f*cam->Front.x;
		cam->Source.y = (*CameraTarget).y - 2.0f*cam->Front.y;
	}else{
		cam->Source.z += 4.0f;
		// Delegate the direction to the C implementation
		cam->Front = NormalisedDifference((*CameraTarget), cam->Source);
		cam->Source = VSub(cam->Source, VScale(cam->Front, 4.0f)); // rouz edit (Claude)
		// Delegate the limit to the C implementation
		cam->Source.z = General_MinFloat(cam->Source.z, 55.0f);
		cam->Front = VSub((*CameraTarget), cam->Source); // rouz edit (Claude)
	}

	cam->m_cvecTargetCoorsForFudgeInter = (*CameraTarget);
	Cam_GetVectorsReadyForRW(cam);

	// Delegate the up vector of the fixed camera to the C implementation
	{
		Camera_FixedModeUp(&cam->Front, &cam->m_cvecCamFixedModeUpOffSet, &cam->Up);
	}

	cam->FOV = DefaultFOV;
	if(TheCamera.m_bUseSpecialFovTrain)	// uh, sure...
		cam->FOV = TheCamera.m_fFovForTrain;
}

void
Cam_Process_Player_Fallen_Water(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float unused46, float unused47)
{
	CColPoint colPoint;
	CEntity *entity = nil;

	cam->FOV = DefaultFOV;
	cam->Source = cam->m_vecLastAboveWaterCamPosition;
	cam->Source.z += 4.0f;

	cam->m_cvecTargetCoorsForFudgeInter = (*CameraTarget);
	// Delegate the direction to the C implementation
	cam->Front = NormalisedDifference((*CameraTarget), cam->Source);
	if(ProcessLineOfSight((*CameraTarget), cam->Source, &colPoint, &entity, true, false, false, true, false, true, true, false))
		cam->Source = CVOf(colPoint.point);
	Cam_GetVectorsReadyForRW(cam);
	// Delegate the direction to the C implementation
	cam->Front = NormalisedDifference((*CameraTarget), cam->Source);
}

void
Cam_Process_SpecialFixedForSyphon(CCam *cam, const CVector *CameraTarget, float unused48, float unused49, float unused50)
{
	cam->Source = cam->m_cvecCamFixedModeSource;
	cam->m_cvecTargetCoorsForFudgeInter = (*CameraTarget);
	cam->m_cvecTargetCoorsForFudgeInter.z += cam->m_fSyphonModeTargetZOffSet;
	cam->Front = VSub((*CameraTarget), cam->Source); // rouz edit (Claude)
	CVector OrigSource = cam->Source;
	(Camera_AvoidTheGeometry(&OrigSource, &cam->m_cvecTargetCoorsForFudgeInter, &cam->Source, cam->FOV));
	cam->Front.z += cam->m_fSyphonModeTargetZOffSet;

	Cam_GetVectorsReadyForRW(cam);

	// Delegate the up and front vectors of the syphon camera to the C implementation
	{
		CVector upC = V3(cam->Up.x, cam->Up.y, cam->Up.z);
		CVector frontC = V3(cam->Front.x, cam->Front.y, cam->Front.z);
		Camera_SyphonBasis(&upC, &cam->m_cvecCamFixedModeUpOffSet, &frontC);
		cam->Up = V3(upC.x, upC.y, upC.z);
		cam->Front = V3(frontC.x, frontC.y, frontC.z);
	}
	cam->FOV = DefaultFOV;
}

#ifdef IMPROVED_CAMERA

#define KEYJUSTDOWN(k) Input_GetIsKeyboardKeyJustDown((RsKeyCodes)k) // rouz edit (ChatGPT)
#define KEYDOWN(k) Input_GetIsKeyboardKeyDown((RsKeyCodes)k) // rouz edit (ChatGPT)
#define CTRLJUSTDOWN(key) \
	       ((KEYDOWN(rsLCTRL) || KEYDOWN(rsRCTRL)) && KEYJUSTDOWN((RsKeyCodes)key) || \
	        (KEYJUSTDOWN(rsLCTRL) || KEYJUSTDOWN(rsRCTRL)) && KEYDOWN((RsKeyCodes)key))
#define CTRLDOWN(key) ((KEYDOWN(rsLCTRL) || KEYDOWN(rsRCTRL)) && KEYDOWN((RsKeyCodes)key))


void
Cam_Process_Debug(CCam *cam, const CVector *unused51, float unused52, float unused53, float unused54)
{
	static float Speed = 0.0f;
	static float PanSpeedX = 0.0f;
	static float PanSpeedY = 0.0f;
	CVector TargetCoors;

	RwCameraSetNearClipPlane(Scene.camera, DEFAULT_NEAR);
	cam->FOV = DefaultFOV;
	cam->Alpha += DEGTORAD(Pad_GetLeftStickY(Pad_GetPad(1))) / 50.0f;
	cam->Beta  += DEGTORAD(Pad_GetLeftStickX(Pad_GetPad(1))*1.5f) / 19.0f;
	if(Input_GetLeftMouse()){ // rouz edit (ChatGPT)
		cam->Alpha += DEGTORAD(Input_GetMouseY()/2.0f); // rouz edit (ChatGPT)
		cam->Beta += DEGTORAD(Input_GetMouseX()/2.0f); // rouz edit (ChatGPT)
	}

	// Delegate the point to look at to the C implementation
	{
		CVector debugTarget;
		Camera_DebugTarget(cam->Alpha, cam->Beta, cam->Source.x, cam->Source.y, cam->Source.z, 3.0f, &debugTarget);
		TargetCoors.x = debugTarget.x;
		TargetCoors.y = debugTarget.y;
		TargetCoors.z = debugTarget.z;
	}

	// Delegate the limits of the angle to the C implementation
	cam->Alpha = Camera_ClampAlpha(cam->Alpha, 89.5f);

	// Delegate the speed to the C implementation
	Speed = Camera_DebugSpeed(Speed, Pad_GetSquare(Pad_GetPad(1)) || KEYDOWN('W'), Pad_GetCross(Pad_GetPad(1)) || KEYDOWN('S'));


	// Delegate the speed to the C implementation
	PanSpeedX = Camera_DebugSpeed(PanSpeedX, KEYDOWN(rsRIGHT) || KEYDOWN('D'), KEYDOWN(rsLEFT) || KEYDOWN('A'));


	// Delegate the speed to the C implementation
	PanSpeedY = Camera_DebugSpeed(PanSpeedY, KEYDOWN(rsUP), KEYDOWN(rsDOWN));


	// Delegate the direction to the C implementation
	cam->Front = NormalisedDifference(TargetCoors, cam->Source);
	cam->Source = VAdd(cam->Source, VScale(cam->Front, Speed)); // rouz edit (Claude)

	cam->Up = V3( 0.0f, 0.0f, 1.0f );
	CVector Right = VCross(cam->Front, cam->Up);
	cam->Up = VCross(Right, cam->Front);
	cam->Source = VAdd(VAdd(cam->Source, VScale(cam->Up, PanSpeedY)), VScale(Right, PanSpeedX)); // rouz edit (Claude)

	if(cam->Source.z < -450.0f)
		cam->Source.z = -450.0f;

	if(Pad_GetRightShoulder2JustDown(Pad_GetPad(1)) || KEYJUSTDOWN(rsENTER)){
		if(FindPlayerVehicle())
			Entity_Teleport((CEntity*)FindPlayerVehicle(), &cam->Source);
		else
			SetEntityPos(World_Players[World_PlayerInFocus].m_pPed, cam->Source);
	}

	// stay inside sectors
	while(World_GetSectorX(cam->Source.x) > NUMSECTORS_X-5.0f)
		cam->Source.x -= 1.0f;
	while(World_GetSectorX(cam->Source.x) < 5.0f)
		cam->Source.x += 1.0f;
	while(World_GetSectorY(cam->Source.y) > NUMSECTORS_X-5.0f)
		cam->Source.y -= 1.0f;
	while(World_GetSectorY(cam->Source.y) < 5.0f)
		cam->Source.y += 1.0f;
	Cam_GetVectorsReadyForRW(cam);

#ifdef FIX_BUGS
	Pad_SetDisablePlayerControls(Pad_GetPad(0), PLAYERCONTROL_CAMERA);
#else
	Pad_GetPad(0)->DisablePlayerControls = PLAYERCONTROL_CAMERA;
#endif

	if(Pad_GetLeftShockJustDown(Pad_GetPad(1)) && gbBigWhiteDebugLightSwitchedOn)
		Shadows_StoreShadowToBeRenderedTex(SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &cam->Source, 12.0f, 0.0f, 0.0f, -12.0f, 128, 128, 128, 128, 1000.0f, false, 1.0f, nil, false);

	if(Hud_m_Wants_To_Draw_Hud){
		char str[256];
		sprintf(str, "CamX: %f CamY: %f  CamZ:  %f", cam->Source.x, cam->Source.y, cam->Source.z);
		sprintf(str, "Frontx: %f, Fronty: %f, Frontz: %f ", cam->Front.x, cam->Front.y, cam->Front.z);
		sprintf(str, "Look@: %f, Look@: %f, Look@: %f ", cam->Front.x + cam->Source.x, cam->Front.y + cam->Source.y, cam->Front.z + cam->Source.z);
	}
}
#else
void
Cam_Process_Debug(CCam *cam, const CVector *unused55, float unused56, float unused57, float unused58)
{
	static float Speed = 0.0f;
	CVector TargetCoors;

	RwCameraSetNearClipPlane(Scene.camera, DEFAULT_NEAR);
	cam->FOV = DefaultFOV;
	cam->Alpha += DEGTORAD(Pad_GetLeftStickY(Pad_GetPad(1))) / 50.0f;
	cam->Beta  += DEGTORAD(Pad_GetLeftStickX(Pad_GetPad(1))*1.5f) / 19.0f;

	// Delegate the point to look at to the C implementation
	{
		CVector debugTarget;
		Camera_DebugTarget(cam->Alpha, cam->Beta, cam->Source.x, cam->Source.y, cam->Source.z, 3.0f, &debugTarget);
		TargetCoors.x = debugTarget.x;
		TargetCoors.y = debugTarget.y;
		TargetCoors.z = debugTarget.z;
	}

	// Delegate the limits of the angle to the C implementation
	cam->Alpha = Camera_ClampAlpha(cam->Alpha, 89.5f);

	// Delegate the speed to the C implementation
	Speed = Camera_DebugSpeed(Speed, Pad_GetSquare(Pad_GetPad(1)) || Input_GetLeftMouse(), Pad_GetCross(Pad_GetPad(1)) || Input_GetRightMouse()); // rouz edit (ChatGPT)

	// Delegate the direction to the C implementation
	cam->Front = NormalisedDifference(TargetCoors, cam->Source);
	cam->Source = cam->Source + cam->Front*Speed;

	if(cam->Source.z < -450.0f)
		cam->Source.z = -450.0f;

	if(Pad_GetRightShoulder2JustDown(Pad_GetPad(1))){
		if(FindPlayerVehicle())
			Entity_Teleport((CEntity*)FindPlayerVehicle(), &cam->Source);
		else
			SetEntityPos(World_Players[World_PlayerInFocus].m_pPed, cam->Source);
	}

	// stay inside sectors
	while(World_GetSectorX(cam->Source.x) > NUMSECTORS_X-5.0f)
		cam->Source.x -= 1.0f;
	while(World_GetSectorX(cam->Source.x) < 5.0f)
		cam->Source.x += 1.0f;
	while(World_GetSectorY(cam->Source.y) > NUMSECTORS_X-5.0f)
		cam->Source.y -= 1.0f;
	while(World_GetSectorY(cam->Source.y) < 5.0f)
		cam->Source.y += 1.0f;
	Cam_GetVectorsReadyForRW(cam);

	if(Pad_GetLeftShockJustDown(Pad_GetPad(1)) && gbBigWhiteDebugLightSwitchedOn)
		Shadows_StoreShadowToBeRenderedTex(SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &cam->Source, 12.0f, 0.0f, 0.0f, -12.0f, 128, 128, 128, 128, 1000.0f, false, 1.0f, nil, 1.0f);

	if(Hud_m_Wants_To_Draw_Hud){
		char str[256];
		sprintf(str, "CamX: %f CamY: %f  CamZ:  %f", cam->Source.x, cam->Source.y, cam->Source.z);
		sprintf(str, "Frontx: %f, Fronty: %f, Frontz: %f ", cam->Front.x, cam->Front.y, cam->Front.z);
		sprintf(str, "Look@: %f, Look@: %f, Look@: %f ", cam->Front.x + cam->Source.x, cam->Front.y + cam->Source.y, cam->Front.z + cam->Source.z);
	}
}
#endif

#ifdef GTA_SCENE_EDIT
void
Cam_Process_Editor(CCam *cam, const CVector *unused59, float unused60, float unused61, float unused62)
{
	static float Speed = 0.0f;
	CVector TargetCoors;

	if(cam->ResetStatics){
		cam->Source = V3(796.0f, -937.0, 40.0f);
		cam->CamTargetEntity = nil;
	}
	cam->ResetStatics = false;

	RwCameraSetNearClipPlane(Scene.camera, DEFAULT_NEAR);
	cam->FOV = DefaultFOV;
	cam->Alpha += DEGTORAD(Pad_GetLeftStickY(Pad_GetPad(1))) / 50.0f;
	cam->Beta  += DEGTORAD(Pad_GetLeftStickX(Pad_GetPad(1))*1.5f) / 19.0f;

	if(cam->CamTargetEntity && SceneEdit_m_bCameraFollowActor){
		TargetCoors = EntityPos(cam->CamTargetEntity);
	}else if(SceneEdit_m_bRecording){
		// Delegate the point to look at to the C implementation
		{
			CVector debugTarget;
			Camera_DebugTarget(cam->Alpha, cam->Beta, cam->Source.x, cam->Source.y, cam->Source.z, 7.0f, &debugTarget);
			TargetCoors.x = debugTarget.x;
			TargetCoors.y = debugTarget.y;
			TargetCoors.z = debugTarget.z;
		}
	}else
		TargetCoors = VAdd(SceneEdit_m_vecCamHeading, cam->Source); // rouz edit (Claude)
	SceneEdit_m_vecCurrentPosition = TargetCoors;
	SceneEdit_m_vecCamHeading = VSub(TargetCoors, cam->Source); // rouz edit (Claude)

	// Delegate the limits of the angle to the C implementation
	cam->Alpha = Camera_ClampAlpha(cam->Alpha, 89.5f);

	// Delegate the speed to the C implementation
	Speed = Camera_DebugSpeed(Speed, Pad_GetSquare(Pad_GetPad(1)) || Input_GetLeftMouse(), Pad_GetCross(Pad_GetPad(1)) || Input_GetRightMouse()); // rouz edit (ChatGPT)

	// Delegate the direction to the C implementation
	cam->Front = NormalisedDifference(TargetCoors, cam->Source);
	cam->Source = VAdd(cam->Source, VScale(cam->Front, Speed)); // rouz edit (Claude)

	if(cam->Source.z < -450.0f)
		cam->Source.z = -450.0f;

	if(Pad_GetRightShoulder2JustDown(Pad_GetPad(1))){
		if(FindPlayerVehicle())
			Entity_Teleport((CEntity*)FindPlayerVehicle(), &cam->Source);
		else
			SetEntityPos(World_Players[World_PlayerInFocus].m_pPed, cam->Source);
			
	}

	// stay inside sectors
	while(World_GetSectorX(cam->Source.x) > NUMSECTORS_X-5.0f)
		cam->Source.x -= 1.0f;
	while(World_GetSectorX(cam->Source.x) < 5.0f)
		cam->Source.x += 1.0f;
	while(World_GetSectorY(cam->Source.y) > NUMSECTORS_X-5.0f)
		cam->Source.y -= 1.0f;
	while(World_GetSectorY(cam->Source.y) < 5.0f)
		cam->Source.y += 1.0f;
	Cam_GetVectorsReadyForRW(cam);

	if(Pad_GetLeftShockJustDown(Pad_GetPad(1)) && gbBigWhiteDebugLightSwitchedOn)
		Shadows_StoreShadowToBeRenderedTex(SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &cam->Source, 12.0f, 0.0f, 0.0f, -12.0f, 128, 128, 128, 128, 1000.0f, false, 1.0f, nil, false);

	if(Hud_m_Wants_To_Draw_Hud){
		char str[256];
		sprintf(str, "CamX: %f CamY: %f  CamZ:  %f", cam->Source.x, cam->Source.y, cam->Source.z);
		sprintf(str, "Frontx: %f, Fronty: %f, Frontz: %f ", cam->Front.x, cam->Front.y, cam->Front.z);
		sprintf(str, "Look@: %f, Look@: %f, Look@: %f ", cam->Front.x + cam->Source.x, cam->Front.y + cam->Source.y, cam->Front.z + cam->Source.z);
	}
}
#endif

void
Cam_Process_ModelView(CCam *cam, const CVector *CameraTarget, float unused63, float unused64, float unused65)
{
	CVector TargetCoors = (*CameraTarget);
	float Angle = Atan2(cam->Front.x, cam->Front.y);
	cam->FOV = DefaultFOV;

	Angle += Pad_GetLeftStickX(Pad_GetPad(0))/1280.0f;
	if(cam->Distance < 10.0f)
		cam->Distance += Pad_GetLeftStickY(Pad_GetPad(0))/1000.0f;
	else
		cam->Distance += Pad_GetLeftStickY(Pad_GetPad(0)) * ((cam->Distance - 10.0f)/20.0f + 1.0f) / 1000.0f;
#ifdef IMPROVED_CAMERA
	if(Input_GetLeftMouse()){ // rouz edit (ChatGPT)
		cam->Distance += DEGTORAD(Input_GetMouseY()/2.0f); // rouz edit (ChatGPT)
		Angle += DEGTORAD(Input_GetMouseX()/2.0f); // rouz edit (ChatGPT)
	}
#endif
	if(cam->Distance < 1.5f)
		cam->Distance = 1.5f;

	// Delegate the direction of the camera to the C implementation
	CVector frontXYZ;
	Camera_FixedPitchFront(Angle, &frontXYZ);
	cam->Front.x = frontXYZ.x;
	cam->Front.y = frontXYZ.y;
	cam->Front.z = frontXYZ.z;
	cam->Source = VSub((*CameraTarget), VScale(cam->Front, cam->Distance)); // rouz edit (Claude)

	Cam_GetVectorsReadyForRW(cam);
}

float DEADCAM_HEIGHT_START = 2.0f;
float DEADCAM_HEIGHT_RATE = 0.04f;
float DEADCAM_WAFT_AMPLITUDE = 2.0f;
float DEADCAM_WAFT_RATE = 600.0f;
float DEADCAM_WAFT_TILT_AMP = -0.35f;

void
Cam_ProcessPedsDeadBaby(CCam *cam)
{
	CVector TargetCoors;
	CVector CamPos;

	if((ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_PED))
		PedIK_GetComponentPosition(&PED(TheCamera.pTargetEntity)->m_pedIK, (RwV3d*)&TargetCoors, PED_MID);
	else if((ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_VEHICLE)){
		TargetCoors = EntityPos(TheCamera.pTargetEntity);
		TargetCoors.z += EntityColModel(TheCamera.pTargetEntity)->boundingBox.max.z;
	}else
		return;

	if(cam->ResetStatics){
		TheCamera.m_uiTimeLastChange = (*Timer_GetTimeInMilliseconds());
		CamPos = TargetCoors;
		CamPos.z += DEADCAM_HEIGHT_START;
		float WaterZ = 0.0f;
		if(WaterLevel_GetWaterLevelNoWaves(TargetCoors.x, TargetCoors.y, TargetCoors.z, &WaterZ)){
			if(WaterZ + 1.5f > CamPos.z)
				CamPos.z = WaterZ + 1.5f;
		}
		// Delegate the right vector of the dead camera to the C implementation
		CVector Right;
		{
			Camera_DeadCamRight(EntForwardP(TheCamera.pTargetEntity), &Right);
		}
		// Delegate the direction to the C implementation
		cam->Front = NormalisedDifference(TargetCoors, CamPos);
		cam->Up = VCross(Right, cam->Front);
		cam->Up = VNormalise(cam->Up);
		cam->ResetStatics = false;
	}else{
		CamPos = cam->Source;
		if(World_TestSphereAgainstWorld(VAdd(CamPos, V3(0.0f, 0.0f, 0.2f)), 0.3f, TheCamera.pTargetEntity, true, true, false, true, false, true) == nil) // rouz edit (Claude)
			CamPos.z += DEADCAM_HEIGHT_RATE*(*Timer_GetTimeStep());
		// Delegate the right vector of the dead camera to the C implementation
		CVector Right;
		{
			Camera_DeadCamRight(EntForwardP(TheCamera.pTargetEntity), &Right);
		}

		float Time = (*Timer_GetTimeInMilliseconds()) - TheCamera.m_uiTimeLastChange;
		// Delegate the offset of the wafting target to the C implementation
		CVector WaftOffset;
		{
			Camera_DeadCamWaftOffset(Time, DEADCAM_WAFT_AMPLITUDE, DEADCAM_WAFT_RATE, &Right, &WaftOffset);
		}
		CVector WaftPos = VAdd(TargetCoors, WaftOffset); // rouz edit (Claude)
		WaftPos.z = CamPos.z;
		CVector WaftFront = VSub(WaftPos, CamPos); // rouz edit (Claude)
		WaftFront = VNormalise(WaftFront);
		if(World_TestSphereAgainstWorld(VAdd(CamPos, VScale(WaftFront, 0.2f)), 0.3f, TheCamera.pTargetEntity, true, true, false, true, false, true) == nil) // rouz edit (Claude)
			CamPos = WaftPos;

		// Delegate the front vector of the wafting camera to the C implementation
		{
			Camera_DeadCamFront(Time, DEADCAM_WAFT_RATE, DEADCAM_WAFT_TILT_AMP, &Right, &cam->Front);
		}
		cam->Up = VCross(Right, cam->Front);
		cam->Up = VNormalise(cam->Up);
	}

	cam->Source = CamPos;
	CVector OrigSource = cam->Source;
	(Camera_AvoidTheGeometry(&OrigSource, &TargetCoors, &cam->Source, cam->FOV));
	TheCamera.m_bMoveCamToAvoidGeom = false;
}

float ARRESTDIST_BEHIND_COP = 5.0f;
float ARRESTDIST_RIGHTOF_COP = 3.0f;
float ARRESTDIST_ABOVE_COP = 1.4f;	// unused
float ARRESTDIST_MINFROM_PLAYER = 8.0f;
float ARRESTCAM_LAMP_BEST_DIST = 17.0f;
float ARRESTCAM_ROTATION_SPEED = 0.1f;
float ARRESTCAM_ROTATION_UP = 0.05f;
float ARRESTCAM_S_ROTATION_UP = 0.1f;
float ARRESTDIST_ALONG_GROUND = 5.0f;
float ARRESTDIST_SIDE_GROUND = 10.0f;
float ARRESTDIST_ABOVE_GROUND = 0.7f;
float ARRESTCAM_LAMPPOST_ROTATEDIST = 10.0f;
float ARRESTCAM_LAMPPOST_TRANSLATE = 0.1f;

bool
Cam_GetLookAlongGroundPos(CCam *cam, CEntity *Target, CPed *Cop, CVector *TargetCoors, CVector *SourceOut)
{
	if(Target == nil || Cop == nil)
		return false;
	// Delegate the position along the ground to the C implementation
	{
		Camera_AlongGroundPos(&(*TargetCoors), EntityPosP(Cop), ARRESTDIST_ALONG_GROUND, ARRESTDIST_SIDE_GROUND, &(*SourceOut));
	}
	bool found = false;
	float ground = World_FindGroundZFor3DCoord((*SourceOut).x, (*SourceOut).y, (*SourceOut).z, &found);
	if(found)
		(*SourceOut).z = ground + ARRESTDIST_ABOVE_GROUND;
	return true;
}

bool
Cam_GetLookFromLampPostPos(CCam *cam, CEntity *Target, CPed *Cop, CVector *TargetCoors, CVector *SourceOut)
{
	int i;
	int16 NumObjects;
	CEntity *Objects[16];
	CEntity *NearestLampPost = nil;
	World_FindObjectsInRangeP(TargetCoors, 30.0f, true, &NumObjects, 15, Objects, false, false, false, true, true);
	float NearestDist = 10000.0f;
	for(i = 0; i < NumObjects; i++){
		if(Entity_GetIsStatic((CEntityData*)ENT(Objects[i])) && EntUp(Objects[i]).z > 0.9f && IsLampPost(ENT(Objects[i])->m_modelIndex)){
			float Dist = VMag2D(VSub(EntityPos(Objects[i]), (*TargetCoors))); // rouz edit (Claude)
			if(Abs(ARRESTCAM_LAMP_BEST_DIST - Dist) < NearestDist){
				CVector TestStart = CVOf(EntityColModel(Objects[i])->boundingBox.max);
				TestStart = MatTimes(Objects[i], TestStart);
				CVector TestEnd = VSub(TestStart, (*TargetCoors)); // rouz edit (Claude)
				TestEnd = VNormalise(TestEnd);
				TestEnd = VAdd(TestEnd, (*TargetCoors)); // rouz edit (Claude)
				if(LineOfSightClear(TestStart, TestEnd, true, false, false, false, false, true, true)){
					NearestDist = Abs(ARRESTCAM_LAMP_BEST_DIST - Dist);
					NearestLampPost = Objects[i];
					(*SourceOut) = TestStart;
				}
			}
		}
	}
	return NearestLampPost != nil;
}

bool
Cam_GetLookOverShoulderPos(CCam *cam, CEntity *Target, CPed *Cop, CVector *TargetCoors, CVector *SourceOut)
{
	if(Target == nil || Cop == nil)
		return false;
	// Delegate the position over the shoulder of the cop to the C implementation
	Camera_OverShoulderPos(EntityPosP(Cop), &(*TargetCoors), ARRESTDIST_RIGHTOF_COP, ARRESTDIST_BEHIND_COP, ARRESTDIST_MINFROM_PLAYER, &(*SourceOut));
	return true;
}

enum {
	ARRESTCAM_OVERSHOULDER = 1,
	ARRESTCAM_ALONGGROUND,
	ARRESTCAM_ALONGGROUND_RIGHT,
	ARRESTCAM_ALONGGROUND_RIGHT_UP,
	ARRESTCAM_ALONGGROUND_LEFT,
	ARRESTCAM_ALONGGROUND_LEFT_UP,
	ARRESTCAM_LAMPPOST,
};

int nUsingWhichCamera;
CPed *pStoredCopPed;

bool
Cam_ProcessArrestCamOne(CCam *cam)
{
	CVector TargetPos;
	CVector CamSource;
	CPed *cop = nil;
	cam->FOV = 45.0f;
	bool foundPos = false;
	int ArrestModes[5] = { -1, -1, -1, -1, -1 };

	if(cam->ResetStatics){
		CPed *targetPed = (CPed*)TheCamera.pTargetEntity;
		nUsingWhichCamera = 0;
		if((ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_PED)){
			PedIK_GetComponentPosition(&PED(TheCamera.pTargetEntity)->m_pedIK, (RwV3d*)&TargetPos, PED_MID);
			if(FindPlayerPed() && PLAYERDATA(FindPlayerPed())->m_pArrestingCop)
				cop = (CPed*)PLAYERDATA(FindPlayerPed())->m_pArrestingCop;
			if(cop && General_GetRandomNumberInRangeFloat(0.0f, 1.0f) > 0.5f){
				ArrestModes[0] = ARRESTCAM_OVERSHOULDER;
				ArrestModes[1] = ARRESTCAM_ALONGGROUND;
				ArrestModes[2] = ARRESTCAM_OVERSHOULDER;
				ArrestModes[3] = ARRESTCAM_LAMPPOST;
			}else{
				ArrestModes[0] = ARRESTCAM_ALONGGROUND;
				ArrestModes[1] = ARRESTCAM_OVERSHOULDER;
				ArrestModes[2] = ARRESTCAM_LAMPPOST;
			}
		}else if((ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_VEHICLE)){
			CVehicle *targetVehicle = (CVehicle*)TheCamera.pTargetEntity;
			if(VEH(targetVehicle)->pDriver && Ped_IsPlayer((CEntity*)VEH(targetVehicle)->pDriver)){
				targetPed = VEH(targetVehicle)->pDriver;
				PedIK_GetComponentPosition(&PED(targetPed)->m_pedIK, (RwV3d*)&TargetPos, PED_MID);
			}else{
				targetPed = nil;
				TargetPos = EntityPos(targetVehicle);
			}

			if(FindPlayerPed() && PLAYERDATA(FindPlayerPed())->m_pArrestingCop)
				cop = (CPed*)PLAYERDATA(FindPlayerPed())->m_pArrestingCop;
			if(cop && General_GetRandomNumberInRangeFloat(0.0f, 1.0f) > 0.65f){
				ArrestModes[0] = ARRESTCAM_OVERSHOULDER;
				ArrestModes[1] = ARRESTCAM_LAMPPOST;
				ArrestModes[2] = ARRESTCAM_ALONGGROUND;
				ArrestModes[3] = ARRESTCAM_OVERSHOULDER;
			}else{
				ArrestModes[0] = ARRESTCAM_LAMPPOST;
				ArrestModes[1] = ARRESTCAM_ALONGGROUND;
				ArrestModes[2] = ARRESTCAM_OVERSHOULDER;
			}
		}else
			return false;

		for(int i = 0; nUsingWhichCamera == 0 && i < ARRAY_SIZE(ArrestModes) && ArrestModes[i] > 0; i++){
			switch(ArrestModes[i]){
			case ARRESTCAM_OVERSHOULDER:
				if(cop){
					foundPos = Cam_GetLookOverShoulderPos(cam, (CEntity*)TheCamera.pTargetEntity, (CPed*)cop, &TargetPos, &CamSource);
					pStoredCopPed = cop;
					cop = nil;
				}else if(targetPed){
					for(int j = 0; j < PED(targetPed)->m_numNearPeds; j++){
						CPed *nearPed = PED(targetPed)->m_nearPeds[j];
						if(PED(nearPed)->m_nPedState == PED_ARREST_PLAYER)
							foundPos = Cam_GetLookOverShoulderPos(cam, (CEntity*)TheCamera.pTargetEntity, (CPed*)nearPed, &TargetPos, &CamSource);
						if(foundPos){
							pStoredCopPed = nearPed;
							break;
						}
					}
				}
				break;
			case ARRESTCAM_ALONGGROUND:
				if(cop){
					foundPos = Cam_GetLookAlongGroundPos(cam, (CEntity*)TheCamera.pTargetEntity, (CPed*)cop, &TargetPos, &CamSource);
					pStoredCopPed = cop;
					cop = nil;
				}else if(targetPed){
					for(int j = 0; j < PED(targetPed)->m_numNearPeds; j++){
						CPed *nearPed = PED(targetPed)->m_nearPeds[j];
						if(PED(nearPed)->m_nPedState == PED_ARREST_PLAYER)
							foundPos = Cam_GetLookAlongGroundPos(cam, (CEntity*)TheCamera.pTargetEntity, (CPed*)nearPed, &TargetPos, &CamSource);
						if(foundPos){
							pStoredCopPed = nearPed;
							break;
						}
					}
				}
				break;
			case ARRESTCAM_LAMPPOST:
				foundPos = Cam_GetLookFromLampPostPos(cam, (CEntity*)TheCamera.pTargetEntity, (CPed*)cop, &TargetPos, &CamSource);
				break;
			}

			if(foundPos){
				if(pStoredCopPed)
					References_RegisterReference((CEntity*)pStoredCopPed, (CEntity**)&pStoredCopPed);
				nUsingWhichCamera = ArrestModes[i];
				if(ArrestModes[i] == ARRESTCAM_ALONGGROUND){
					float rnd = General_GetRandomNumberInRangeFloat(0.0f, 5.0f);
					// Delegate the choice of the variant to the C implementation
					static const int variants[5] = { ARRESTCAM_ALONGGROUND, ARRESTCAM_ALONGGROUND_RIGHT, ARRESTCAM_ALONGGROUND_RIGHT_UP, ARRESTCAM_ALONGGROUND_LEFT, ARRESTCAM_ALONGGROUND_LEFT_UP };
					nUsingWhichCamera = variants[Camera_ArrestVariantIndex(rnd)];
				}
			}else
				pStoredCopPed = nil;
		}

		cam->Source = CamSource;
		CVector OrigSource = cam->Source;
		(Camera_AvoidTheGeometry(&OrigSource, &TargetPos, &cam->Source, cam->FOV));
		// Delegate the direction to the C implementation
		cam->Front = NormalisedDifference(TargetPos, cam->Source);
		cam->Up = V3(0.0f, 0.0f, 1.0f);
		// Delegate the right and up vectors of the camera to the C implementation
		CVector rightC;
		CVector UpC;
		{
			Camera_RightAndUp(&cam->Front, &cam->Up, false, &rightC, &UpC);
		}
		CVector Right = V3(rightC.x, rightC.y, rightC.z);
		cam->Up = V3(UpC.x, UpC.y, UpC.z);
		if(nUsingWhichCamera != 0)
			cam->ResetStatics = false;
		return true;
	}

	if((ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_PED)){
		PedIK_GetComponentPosition(&PED(TheCamera.pTargetEntity)->m_pedIK, (RwV3d*)&TargetPos, PED_MID);
	}else if((ENT(TheCamera.pTargetEntity)->m_type == ENTITY_TYPE_VEHICLE)){
		CPed *driver = VEH(TheCamera.pTargetEntity)->pDriver;
		if(driver && Ped_IsPlayer((CEntity*)driver))
			PedIK_GetComponentPosition(&PED(driver)->m_pedIK, (RwV3d*)&TargetPos, PED_MID);
		else
			TargetPos = EntityPos(TheCamera.pTargetEntity);
	}else
		return false;

	if(nUsingWhichCamera == ARRESTCAM_OVERSHOULDER && pStoredCopPed){
		foundPos = Cam_GetLookOverShoulderPos(cam, (CEntity*)TheCamera.pTargetEntity, (CPed*)pStoredCopPed, &TargetPos, &CamSource);
		float newZ = cam->Source.z + ARRESTCAM_S_ROTATION_UP*(*Timer_GetTimeStep());
		if(CamSource.z > newZ)
			CamSource.z = newZ;
	}else if(nUsingWhichCamera >= ARRESTCAM_ALONGGROUND_RIGHT && nUsingWhichCamera <= ARRESTCAM_ALONGGROUND_LEFT_UP){
		CamSource = cam->Source;
		// Delegate the direction to the C implementation
		cam->Front = NormalisedDifference(TargetPos, CamSource);
		cam->Up = V3(0.0f, 0.0f, 1.0f);
		CVector Right = VCross(cam->Front, cam->Up);
		if(nUsingWhichCamera == ARRESTCAM_ALONGGROUND_LEFT || nUsingWhichCamera == ARRESTCAM_ALONGGROUND_LEFT_UP)
			Right = VScale(Right, -1.0f); // rouz edit (Claude)
		if(World_TestSphereAgainstWorld(VAdd(CamSource, VScale(Right, 0.5f)), 0.4f, TheCamera.pTargetEntity, true, true, false, true, false, true) == nil){ // rouz edit (Claude)
			foundPos = true;
			CamSource = VAdd(CamSource, VScale(VScale(Right, ARRESTCAM_ROTATION_SPEED), (*Timer_GetTimeStep()))); // rouz edit (Claude)
			if(nUsingWhichCamera == ARRESTCAM_ALONGGROUND_RIGHT_UP || nUsingWhichCamera == ARRESTCAM_ALONGGROUND_LEFT_UP){
				CamSource.z += ARRESTCAM_ROTATION_UP*(*Timer_GetTimeStep());
			}else{
				bool found = false;
				float ground = World_FindGroundZFor3DCoord(CamSource.x, CamSource.y, CamSource.z, &found);
				if(found)
					CamSource.z = ground + ARRESTDIST_ABOVE_GROUND;
			}
		}
	}else if(nUsingWhichCamera == ARRESTCAM_LAMPPOST){
		CamSource = cam->Source;
		// Delegate the direction of the camera around the lamp post to the C implementation
		{
			Camera_LampPostFront(&TargetPos, &CamSource, ARRESTCAM_LAMPPOST_ROTATEDIST, &cam->Front, &cam->Up);
		}
		if(World_TestSphereAgainstWorld(VAdd(CamSource, VScale(cam->Front, 0.5f)), 0.4f, TheCamera.pTargetEntity, true, true, false, true, false, true) == nil){ // rouz edit (Claude)
			foundPos = true;
			CamSource = VAdd(CamSource, VScale(VScale(cam->Front, ARRESTCAM_LAMPPOST_TRANSLATE), (*Timer_GetTimeStep()))); // rouz edit (Claude)
		}
	}

	if(foundPos){
		cam->Source = CamSource;
		CVector OrigSource = cam->Source;
		(Camera_AvoidTheGeometry(&OrigSource, &TargetPos, &cam->Source, cam->FOV));
		// Delegate the direction to the C implementation
		cam->Front = NormalisedDifference(TargetPos, cam->Source);
		cam->Up = V3(0.0f, 0.0f, 1.0f);
		// Delegate the right and up vectors of the camera to the C implementation
		CVector rightC;
		CVector UpC;
		{
			Camera_RightAndUp(&cam->Front, &cam->Up, false, &rightC, &UpC);
		}
		CVector Right = V3(rightC.x, rightC.y, rightC.z);
		cam->Up = V3(UpC.x, UpC.y, UpC.z);
	}else{
		CVector OrigSource = cam->Source;
		(Camera_AvoidTheGeometry(&OrigSource, &TargetPos, &cam->Source, cam->FOV));
	}

	return true;
}

bool
Cam_ProcessArrestCamTwo(CCam *cam)
{
	CPed *player = (CPed*)World_Players[World_PlayerInFocus].m_pPed;
	if(!cam->ResetStatics)
		return true;
	cam->ResetStatics = false;

	CVector TargetCoors, ToCamera;
	float BetaOffset;
	float SourceX, SourceY;
	if(&TheCamera.Cams[TheCamera.ActiveCam] == cam){
		SourceX = TheCamera.Cams[(TheCamera.ActiveCam + 1) % 2].Source.x;
		SourceY = TheCamera.Cams[(TheCamera.ActiveCam + 1) % 2].Source.y;
	}else{
		SourceX = TheCamera.Cams[TheCamera.ActiveCam].Source.x;
		SourceY = TheCamera.Cams[TheCamera.ActiveCam].Source.y;
	}

	for(int i = 0; i <= 1; i++){
		int Dir = i == 0 ? 1 : -1;

		cam->FOV = 60.0f;
		TargetCoors = EntityPos(player);
		cam->Beta = General_GetATanOfXY(TargetCoors.x-SourceX, TargetCoors.y-SourceY);
		BetaOffset = DEGTORAD(Dir*80);
		// Delegate the offset on the orbit to the C implementation
		{
			float orbitX, orbitY;
			Camera_OrbitOffset(11.5f, cam->Beta+BetaOffset, &orbitX, &orbitY);
			cam->Source = VAdd(TargetCoors, V3(orbitX, orbitY, 11.5f * 0.0f)); // rouz edit (Claude)
		}

		// Delegate the direction to the C implementation
		ToCamera = NormalisedDifference(cam->Source, TargetCoors);
		TargetCoors.x += 0.4f*ToCamera.x;
		TargetCoors.y += 0.4f*ToCamera.y;
		if(LineOfSightClear(cam->Source, TargetCoors, true, true, false, true, false, true, true)){
			cam->Source.z += 5.5f;
			TargetCoors = VAdd(TargetCoors, V3(-0.8f * ToCamera.x, -0.8f * ToCamera.y, 2.2f)); // rouz edit (Claude)
			cam->m_cvecTargetCoorsForFudgeInter = TargetCoors;
			cam->Front = VSub(TargetCoors, cam->Source); // rouz edit (Claude)
			cam->ResetStatics = false;
			Cam_GetVectorsReadyForRW(cam);
			return true;
		}
	}
	return false;
}


#ifdef FREE_CAM
void
Cam_Process_FollowPed_Rotation(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float unused66, float unused67)
{
	cam->FOV = DefaultFOV;

	const float MinDist = 2.0f;
	const float MaxDist = 2.0f + TheCamera.m_fPedZoomValueSmooth;
	const float BaseOffset = 0.75f;	// base height of camera above target

	CVector TargetCoors = (*CameraTarget);

	TargetCoors.z += cam->m_fSyphonModeTargetZOffSet;
	TargetCoors = Cam_DoAverageOnVector(cam, &TargetCoors);
	TargetCoors.z += BaseOffset;	// add offset so alpha evens out to 0
//	TargetCoors.z += m_fRoadOffSet;

	CVector Dist = VSub(cam->Source, TargetCoors); // rouz edit (Claude)
	CVector ToCam;

	bool Shooting = false;
	if(PedWeapon(cam->CamTargetEntity)->m_eWeaponType != WEAPONTYPE_UNARMED)
		if(Pad_GetWeapon(Pad_GetPad(0)))
			Shooting = true;
	if(PedWeapon(cam->CamTargetEntity)->m_eWeaponType == WEAPONTYPE_DETONATOR ||
	   PedWeapon(cam->CamTargetEntity)->m_eWeaponType == WEAPONTYPE_BASEBALLBAT)
		Shooting = false;


	if(cam->ResetStatics){
		// Coming out of top down here probably
		// so keep Beta, reset alpha and calculate vectors
		cam->Beta = General_GetATanOfXY(Dist.x, Dist.y);
		cam->Alpha = 0.0f;

		// Delegate the direction to the C implementation
		{
			CVector sphericalDir;
			Camera_SphericalDirection(cam->Alpha, cam->Beta, &sphericalDir);
			Dist = VScale(V3(sphericalDir.x, sphericalDir.y, sphericalDir.z), MaxDist); // rouz edit (Claude)
		}
		cam->Source = VAdd(TargetCoors, Dist); // rouz edit (Claude)

		cam->ResetStatics = false;
	}

	// Drag the camera along at the look-down offset
	// Delegate the distance of the camera to the C implementation
	CVector distC = V3(Dist.x, Dist.y, Dist.z);
	float CamDist = Camera_DragDistance(&distC, MinDist, MaxDist);
	Dist = V3(distC.x, distC.y, distC.z);

	// Beta = 0 is looking east, HALFPI is north, &c.
	// Alpha positive is looking up
	float GroundDist = VMag2D(Dist);
	cam->Beta = General_GetATanOfXY(-Dist.x, -Dist.y);
	cam->Alpha = General_GetATanOfXY(GroundDist, -Dist.z);
	// Delegate the angle wrapping to the C implementation
	CameraMath_MakeAngleLessThan180(&cam->Beta);
	CameraMath_MakeAngleLessThan180(&cam->Alpha);

	// Look around
	bool UseMouse = false;
	float MouseX = Input_GetMouseX(); // rouz edit (ChatGPT)
	float MouseY = Input_GetMouseY(); // rouz edit (ChatGPT)
	float LookLeftRight, LookUpDown;
/*
	if((MouseX != 0.0f || MouseY != 0.0f) && !CPad::GetPad(0)->ArePlayerControlsDisabled()){
		UseMouse = true;
		LookLeftRight = -2.5f*MouseX;
		LookUpDown = 4.0f*MouseY;
	}else
*/
	{
		LookLeftRight = -Pad_LookAroundLeftRight(Pad_GetPad(0));
		LookUpDown = Pad_LookAroundUpDown(Pad_GetPad(0));
	}
	float AlphaOffset, BetaOffset;
	if(UseMouse){
		BetaOffset = LookLeftRight * Camera_m_fMouseAccelHorzntl * cam->FOV/80.0f;
		AlphaOffset = LookUpDown * Camera_m_fMouseAccelVertical * cam->FOV/80.0f;
	}else{
		BetaOffset = LookLeftRight * fStickSens * (1.0f/20.0f) * cam->FOV/80.0f * (*Timer_GetTimeStep());
		AlphaOffset = LookUpDown * fStickSens * (0.6f/20.0f) * cam->FOV/80.0f * (*Timer_GetTimeStep());
	}

	// Stop centering once stick has been touched
	if(BetaOffset)
		cam->Rotating = false;

	cam->Beta += BetaOffset;
	cam->Alpha += AlphaOffset;
	// Delegate the angle wrapping to the C implementation
	CameraMath_MakeAngleLessThan180(&cam->Beta);
	// Delegate the limits of the angle to the C implementation
	cam->Alpha = Camera_ClampAlpha(cam->Alpha, 45.0f);


	float BetaDiff = TargetOrientation+PI - cam->Beta;
	// Delegate the angle wrapping to the C implementation
	CameraMath_MakeAngleLessThan180(&BetaDiff);
	float TargetAlpha = cam->Alpha;
	// 12deg to account for our little height offset. we're not working on the true alpha here
	const float AlphaLimitUp = DEGTORAD(15.0f) + DEGTORAD(12.0f);
	const float AlphaLimitDown = -DEGTORAD(15.0f) + DEGTORAD(12.0f);
	if(General_AbsBelow(BetaDiff, DEGTORAD(25.0f)) && VMag2D(MOVESPEED(cam->CamTargetEntity)) > 0.01f){
		// Limit alpha when player is walking towards camera
		if(TargetAlpha > AlphaLimitUp) TargetAlpha = AlphaLimitUp;
		if(TargetAlpha < AlphaLimitDown) TargetAlpha = AlphaLimitDown;
	}

	WellBufferMe(TargetAlpha, &cam->Alpha, &cam->AlphaSpeed, 0.2f, 0.1f, true);

	if(Pad_ForceCameraBehindPlayer(Pad_GetPad(0)) || Shooting){
		cam->m_fTargetBeta = TargetOrientation;
		cam->Rotating = true;
	}

	if(cam->Rotating){
		WellBufferMe(cam->m_fTargetBeta, &cam->Beta, &cam->BetaSpeed, 0.1f, 0.06f, true);
		float DeltaBeta = cam->m_fTargetBeta - cam->Beta;
		// Delegate the wrap of the angle to the C implementation
		CameraMath_MakeAngleLessThan180(&DeltaBeta);
		if(General_AbsBelow(DeltaBeta, 0.06f))
			cam->Rotating = false;
	}

	if(TheCamera.m_bUseTransitionBeta)
		cam->Beta = Camera_TransitionBetaAngle(cam->m_fTransitionBeta);

	if(TheCamera.m_bUseTransitionBeta)
		cam->Beta = Camera_TransitionBetaAngle(cam->m_fTransitionBeta);

	// Delegate the direction to the C implementation
	{
		Camera_SphericalDirection(cam->Alpha, cam->Beta, &cam->Front);
	}
	cam->Source = VSub(TargetCoors, VScale(cam->Front, CamDist)); // rouz edit (Claude)
	TargetCoors.z -= BaseOffset;	// now get back to the real target coors again

	cam->m_cvecTargetCoorsForFudgeInter = TargetCoors;


	// Delegate the direction to the C implementation
	cam->Front = NormalisedDifference(TargetCoors, cam->Source);



	/*
	 * Handle collisions - taken from FollowPedWithMouse
	 */

	CEntity *entity;
	CColPoint colPoint;
	// Clip Source and fix near clip
	World_pIgnoreEntity = cam->CamTargetEntity;
	entity = nil;
	if(ProcessLineOfSight(TargetCoors, cam->Source, &colPoint, &entity, true, true, true, true, false, false, true, false)){
		float PedColDist = VMag(VSub(TargetCoors, CVOf(colPoint.point))); // rouz edit (Claude)
		float ColCamDist = CamDist - PedColDist;
		if((ENT(entity)->m_type == ENTITY_TYPE_PED) && ColCamDist > DEFAULT_NEAR + 0.1f){
			// Ped in the way but not clipping through
			if(ProcessLineOfSight(CVOf(colPoint.point), cam->Source, &colPoint, &entity, true, true, true, true, false, false, true, false)){
				PedColDist = VMag(VSub(TargetCoors, CVOf(colPoint.point))); // rouz edit (Claude)
				cam->Source = CVOf(colPoint.point);
				if(PedColDist < DEFAULT_NEAR + 0.3f)
					RwCameraSetNearClipPlane(Scene.camera, Camera_NearClipNearPed(PedColDist));
			}else{
				RwCameraSetNearClipPlane(Scene.camera, Camera_NearClipPedInWay(ColCamDist, DEFAULT_NEAR));
			}
		}else{
			cam->Source = CVOf(colPoint.point);
			if(PedColDist < DEFAULT_NEAR + 0.3f)
				RwCameraSetNearClipPlane(Scene.camera, Camera_NearClipNearPed(PedColDist));
		}
	}
	World_pIgnoreEntity = nil;

	// Delegate the width of the view plane to the C implementation shared with the avoidance of the geometry
	float ViewPlaneWidth = Camera_AvoidViewPlaneWidth(cam->FOV, Draw_CalculateAspectRatio(), fTweakFOV);
	float Near = RwCameraGetNearClipPlane(Scene.camera);
	float radius = ViewPlaneWidth*Near;
	entity = World_TestSphereAgainstWorld(VAdd(cam->Source, VScale(cam->Front, Near)), radius, nil, true, true, false, true, false, false); // rouz edit (Claude)
	int i = 0;
	while(entity){
		CVector CamToCol = VSub(CVOf(gaTempSphereColPoints[0].point), cam->Source); // rouz edit (Claude)
		float frontDist = VDot(CamToCol, cam->Front);
		float dist = VMag(VSub(CamToCol, VScale(cam->Front, frontDist))) / ViewPlaneWidth; // rouz edit (Claude)

		// Try to decrease near clip
		dist = Camera_NearClipFromCollision(Near, dist);
		if(dist < Near)
			RwCameraSetNearClipPlane(Scene.camera, dist);

		// Move forward a bit
		if(dist == 0.1f)
			cam->Source = VAdd(cam->Source, VScale(VSub(TargetCoors, cam->Source), 0.3f)); // rouz edit (Claude)

		// Keep testing
		Near = RwCameraGetNearClipPlane(Scene.camera);
		radius = ViewPlaneWidth*Near;
		entity = World_TestSphereAgainstWorld(VAdd(cam->Source, VScale(cam->Front, Near)), radius, nil, true, true, false, true, false, false); // rouz edit (Claude)

		i++;
		if(i > 5)
			entity = nil;
	}

	Cam_GetVectorsReadyForRW(cam);
}

// LCS cam hehe
void
Cam_Process_FollowCar_SA(CCam *cam, const CVector *CameraTarget, float TargetOrientation, float unused68, float unused69)
{
	// Missing things on III CCam
	static CVector m_aTargetHistoryPosOne;
	static CVector m_aTargetHistoryPosTwo;
	static CVector m_aTargetHistoryPosThree;
	static int m_nCurrentHistoryPoints = 0;
	static float lastBeta = -9999.0f;
	static float lastAlpha = -9999.0f;
	static float stepsLeftToChangeBetaByMouse;
	static float dontCollideWithCars;
	static bool alphaCorrected;
	static float heightIncreaseMult;

	if (!(ENT(cam->CamTargetEntity)->m_type == ENTITY_TYPE_VEHICLE))
		return;

	CVehicle* car = (CVehicle*)cam->CamTargetEntity;
	CVector TargetCoors = (*CameraTarget);
	uint8 camSetArrPos = 0;

	// We may need those later
	bool isPlane = Vehicle_GetAppearance((CVehicle*)car) == VEHICLE_APPEARANCE_PLANE;
	bool isHeli = Vehicle_GetAppearance((CVehicle*)car) == VEHICLE_APPEARANCE_HELI;
	bool isBike = Vehicle_GetAppearance((CVehicle*)car) == VEHICLE_APPEARANCE_BIKE;
	bool isCar = (VEH(car)->m_vehType == VEHICLE_TYPE_CAR) && !isPlane && !isHeli && !isBike;

	CPad* pad = Pad_GetPad(0);

	// Next direction is non-existent in III
	uint8 nextDirectionIsForward = !(Pad_GetLookBehindForCar(pad) || Pad_GetLookBehindForPed(pad) || Pad_GetLookLeft(pad) || Pad_GetLookRight(pad)) &&
		cam->DirectionWasLooking == LOOKING_FORWARD;

	if (ENT(car)->m_modelIndex == MI_FIRETRUCK) {
		camSetArrPos = 7;
	} else if (ENT(car)->m_modelIndex == MI_RCBANDIT || ENT(car)->m_modelIndex == MI_RCBARON) {
		camSetArrPos = 5;
	} else if (ENT(car)->m_modelIndex == MI_RCGOBLIN || ENT(car)->m_modelIndex == MI_RCRAIDER) {
		camSetArrPos = 6;
	} else if ((VEH(car)->m_vehType == VEHICLE_TYPE_BOAT)) {
		camSetArrPos = 4;
	} else if (isBike) {
		camSetArrPos = 1;
	} else if (isPlane) {
		camSetArrPos = 3;
	} else if (isHeli) {
		camSetArrPos = 2;
	}

	// LCS one but index 1(firetruck) moved to last
	float CARCAM_SET[][15] = {
		{1.3f, 1.0f, 0.4f, 10.0f, 15.0f, 0.5f, 1.0f, 1.0f, 0.85f, 0.2f, 0.075f, 0.05f, 0.8f, DEGTORAD(45.0f), DEGTORAD(89.0f)}, // cars
		{1.1f, 1.0f, 0.1f, 10.0f, 11.0f, 0.5f, 1.0f, 1.0f, 0.85f, 0.2f, 0.075f, 0.05f, 0.75f, DEGTORAD(45.0f), DEGTORAD(89.0f)}, // bike
		{1.1f, 1.0f, 0.2f, 10.0f, 15.0f, 0.05f, 0.05f, 0.0f, 0.9f, 0.05f, 0.01f, 0.05f, 1.0f, DEGTORAD(10.0f), DEGTORAD(70.0f)}, // heli (SA values)
		{1.1f, 3.5f, 0.2f, 10.0f, 25.0f, 0.5f, 1.0f, 1.0f, 0.75f, 0.1f, 0.005f, 0.2f, 1.0f, DEGTORAD(89.0f), DEGTORAD(89.0f)}, // plane (SA values)
		{0.9f, 1.0f, 0.1f, 10.0f, 15.0f, 0.5f, 1.0f, 0.0f, 0.9f, 0.05f, 0.005f, 0.05f, 1.0f, -0.2f, DEGTORAD(70.0f)}, // boat
		{1.1f, 1.0f, 0.2f, 10.0f, 5.0f, 0.5f, 1.0f, 1.0f, 0.75f, 0.1f, 0.005f, 0.2f, 1.0f, DEGTORAD(45.0f), DEGTORAD(89.0f)}, // rc cars
		{1.1f, 1.0f, 0.2f, 10.0f, 5.0f, 0.5f, 1.0f, 1.0f, 0.75f, 0.1f, 0.005f, 0.2f, 1.0f, DEGTORAD(20.0f), DEGTORAD(70.0f)}, // rc heli/planes
		{1.3f, 1.0f, 0.4f, 10.0f, 15.0f, 0.5f, 1.0f, 1.0f, 0.85f, 0.2f, 0.075f, 0.05f, 0.8f, -0.18f, DEGTORAD(40.0f)}, // firetruck...
	};

	// RC Heli/planes use same alpha values with heli/planes (LCS firetruck will fallback to 0)
	uint8 alphaArrPos = (camSetArrPos > 4 ? (isPlane ? 3 : (isHeli ? 2 : 0)) : camSetArrPos);
	float zoomModeAlphaOffset = 0.0f;
	static float ZmOneAlphaOffsetLCS[] = { 0.12f, 0.08f, 0.15f, 0.08f, 0.08f };
	static float ZmTwoAlphaOffsetLCS[] = { 0.1f, 0.08f, 0.3f, 0.08f, 0.08f };
	static float ZmThreeAlphaOffsetLCS[] = { 0.065f, 0.05f, 0.15f, 0.06f, 0.08f };

	if (isHeli && ENT(car)->m_status == STATUS_PLAYER_REMOTE)
		zoomModeAlphaOffset = ZmTwoAlphaOffsetLCS[alphaArrPos];
	else {
		switch ((int)TheCamera.CarZoomIndicator) {
			// near
		case CAM_ZOOM_1:
			zoomModeAlphaOffset = ZmOneAlphaOffsetLCS[alphaArrPos];
			break;
			// mid
		case CAM_ZOOM_2:
			zoomModeAlphaOffset = ZmTwoAlphaOffsetLCS[alphaArrPos];
			break;
			// far
		case CAM_ZOOM_3:
			zoomModeAlphaOffset = ZmThreeAlphaOffsetLCS[alphaArrPos];
			break;
		default:
			break;
		}
	}

	CColModel* carCol = (CColModel*)EntityColModel(car);
	float colMaxZ = carCol->boundingBox.max.z;  // As opposed to LCS and SA, VC does this: carCol->boundingBox.max.z - carCol->boundingBox.min.z;
	float approxCarLength = 2.0f * Abs(carCol->boundingBox.min.y); // SA taxi min.y = -2.95, max.z = 0.883502f

	// Delegate the distances of the car camera to the C implementation
	// (RC heli and plane: taken from VC CCam::Cam_On_A_String_Unobscured, otherwise we would see the world from the inside of the RC Goblin/Raider)
	float newDistance, minDistForThisCar, nextDistance, targetZAdd;
	{
		const float row[5] = { CARCAM_SET[camSetArrPos][0], CARCAM_SET[camSetArrPos][1], CARCAM_SET[camSetArrPos][2], CARCAM_SET[camSetArrPos][3], CARCAM_SET[camSetArrPos][4] };
		int rcKind = 0;
		if (ENT(car)->m_modelIndex == MI_RCRAIDER || ENT(car)->m_modelIndex == MI_RCGOBLIN)
			rcKind = 1;
		else if (ENT(car)->m_modelIndex == MI_RCBARON)
			rcKind = 2;
		bool staysOutside = !isHeli || ENT(car)->m_status == STATUS_PLAYER_REMOTE;
		Camera_CarCamDistances(row, TheCamera.CarZoomValueSmooth, approxCarLength, colMaxZ, rcKind, INIT_RC_HELI_HORI_EXTRA, INIT_RC_PLANE_HORI_EXTRA,
			staysOutside, ENT(car)->m_modelIndex == MI_RCGOBLIN, TheCamera.CarZoomIndicator == CAM_ZOOM_1 && (camSetArrPos < 2 || camSetArrPos == 7),
			&zoomModeAlphaOffset, &targetZAdd, &newDistance, &minDistForThisCar, &nextDistance);
		if (staysOutside) {
			if (targetZAdd > 0.0f)
				TargetCoors.z += targetZAdd;
		} else
			// 0.6f = fTestShiftHeliCamTarget
			TargetCoors = VAdd(TargetCoors, VScale(VScale(EntUp(car), 0.6f), colMaxZ)); // rouz edit (Claude)
	}

	cam->CA_MAX_DISTANCE = newDistance;
	cam->CA_MIN_DISTANCE = 3.5f;

	if (cam->ResetStatics) {
		cam->FOV = DefaultFOV;
	} else {
		// Delegate the field of view to the C implementation (0.4f: CAR_FOV_START_SPEED, 0.98f: CAR_FOV_FADE_MULT)
		cam->FOV = Camera_CarFOV(cam->FOV, DefaultFOV, isCar || isBike, VDot(EntForward(car), MOVESPEED(car)), (*Timer_GetTimeStep()));
	}

	// WORKAROUND: I still don't know how looking behind works (m_bCamDirectlyInFront is unused in III, they seem to use m_bUseTransitionBeta)
	if (Pad_GetLookBehindForCar(pad))
		if (cam->DirectionWasLooking == LOOKING_FORWARD || !cam->LookingBehind)
			TheCamera.m_bCamDirectlyInFront = true;

	// Taken from RotCamIfInFrontCar, because we don't call it anymore
	if (!(Pad_GetLookBehindForCar(pad) || Pad_GetLookBehindForPed(pad) || Pad_GetLookLeft(pad) || Pad_GetLookRight(pad)))
		if (cam->DirectionWasLooking != LOOKING_FORWARD)
			TheCamera.m_bCamDirectlyBehind = true;

	// Called when we just entered the car, just started to look behind or returned back from looking left, right or behind
	if (cam->ResetStatics || TheCamera.m_bCamDirectlyBehind || TheCamera.m_bCamDirectlyInFront) {
		cam->ResetStatics = false;
		cam->Rotating = false;
		cam->m_bCollisionChecksOn = true;

		if (!TheCamera.m_bJustCameOutOfGarage) {
			cam->Alpha = 0.0f;
			cam->Beta = VHeading(EntForward(car)) - HALFPI;
			if (TheCamera.m_bCamDirectlyInFront) {
				cam->Beta += PI;
			}
		}

		cam->BetaSpeed = 0.0;
		cam->AlphaSpeed = 0.0;
		cam->Distance = 1000.0;

		// Delegate the direction to the C implementation
		{
			CVector frontXYZ;
			Camera_FrontFromAngles(cam->Alpha, cam->Beta, &frontXYZ);
			cam->Front.x = frontXYZ.x;
			cam->Front.y = frontXYZ.y;
			cam->Front.z = frontXYZ.z;
		}

		m_aTargetHistoryPosOne = VSub(TargetCoors, VScale(cam->Front, nextDistance)); // rouz edit (Claude)

		m_aTargetHistoryPosTwo = VSub(TargetCoors, VScale(cam->Front, newDistance)); // rouz edit (Claude)

		m_nCurrentHistoryPoints = 0;
		if (!TheCamera.m_bJustCameOutOfGarage)
			cam->Alpha = -zoomModeAlphaOffset;
	}

	// Delegate the direction to the C implementation
	cam->Front = NormalisedDifference(TargetCoors, m_aTargetHistoryPosOne);

	// Code that makes cam rotate around the car
	// Delegate the target angle of the camera to the C implementation
	float betaChangeSideSpeed = VMag(VSub(MOVESPEED(car), VScale(cam->Front, VDot(MOVESPEED(car), cam->Front)))); // rouz edit (Claude)
	float targetBeta = Camera_FollowCarTargetBeta(VHeading(cam->Front), VMag2D(MOVESPEED(car)), VHeading(MOVESPEED(car)), cam->Beta,
		(*Timer_GetTimeStep()), CARCAM_SET[camSetArrPos][10], CARCAM_SET[camSetArrPos][11], betaChangeSideSpeed);

	float carPosChange = VMag(VSub(TargetCoors, m_aTargetHistoryPosTwo)); // rouz edit (Claude)
	if (carPosChange < newDistance && newDistance > minDistForThisCar) {
		newDistance = Max(minDistForThisCar, carPosChange);
	}
	float maxAlphaAllowed = CARCAM_SET[camSetArrPos][13];
	// rouz edit (removal of a block of code)

	// Delegate the target angle and the blend of the vertical angle to the C implementation
	float targetAlpha = Camera_FollowCarTargetAlpha(cam->Front.z, zoomModeAlphaOffset, CARCAM_SET[camSetArrPos][14], maxAlphaAllowed);
	float targetAlphaBlendAmount = Camera_FollowCarAlphaBlend(targetAlpha, cam->Alpha, CARCAM_SET[camSetArrPos][5], CARCAM_SET[camSetArrPos][6], (*Timer_GetTimeStep()));

	// Using GetCarGun(LR/UD) will give us same unprocessed RightStick value as SA
	float stickX = -(Pad_GetCarGunLeftRight(pad));
	float stickY = -Pad_GetCarGunUpDown(pad);

	// rouz edit, I always hated this feature
	if (rouz.car_no_cam_move_by_keyboard)
		stickX = stickY = 0.f;

	// In SA this checks for m_bUseMouse3rdPerson so num2 / num8 do not move camera
	// when Keyboard & Mouse controls are used. To make it work better with III/VC, check for actual pad state instead
	if (!Input_affectedByController && !isCar) // rouz edit (ChatGPT)
		stickY = 0.0f;
	else if (Input_invertPadLook) // rouz edit (ChatGPT)
		stickY = -stickY;

	// Delegate the movement from the stick to the C implementation
	float xMovement = Camera_StickMovement(stickX, cam->FOV, 5.f);
	float yMovement = Camera_StickMovement(stickY, cam->FOV, 3.f);

	bool correctAlpha = true;
	//	if (SA checks if we aren't in work car, why?) {
	if (!isCar || ENT(car)->m_modelIndex != MI_VOODOO) {
		correctAlpha = false;
	}
	else {
		xMovement = 0.0f;
		yMovement = 0.0f;
	}
	//	} else
	//		yMovement = 0.0;

	if (!nextDirectionIsForward) {
		yMovement = 0.0f;
		xMovement = 0.0f;
	}

	if (camSetArrPos == 0 || camSetArrPos == 7) {
		// This is not working on cars as SA
		// Because III/VC doesn't have any buttons tied to LeftStick if you're not in Classic Configuration, using Dodo or using GInput/Pad, so :shrug:
		if (General_AbsAbove(Pad_GetSteeringUpDown(pad), 120.0f)) {
			if (VEH(car)->pDriver && PED(VEH(car)->pDriver)->m_objective != OBJECTIVE_LEAVE_CAR) {
				yMovement += Camera_StickMovement(Pad_GetSteeringUpDown(pad), cam->FOV, 3.f) * 0.5;
			}
		}
	}

	if (yMovement > 0.0)
		yMovement = yMovement * 0.5;

	bool mouseChangesBeta = false;

	// FIX: Disable mouse movement in drive-by, it's buggy. Original SA bug.
	if (/*bFreeMouseCam &&*/ Camera_m_bUseMouse3rdPerson && !Pad_ArePlayerControlsDisabled(pad) && nextDirectionIsForward) {
		float mouseY = Input_GetMouseY() * 2.0f; // rouz edit (ChatGPT)
		float mouseX = Input_GetMouseX() * -2.0f; // rouz edit (ChatGPT)

		// If you want an ability to toggle free cam while steering with mouse, you can add an OR after DisableMouseSteering.
		// There was a pad->NewState.m_bVehicleMouseLook in SA, which doesn't exists in III.

		if ((mouseX != 0.0 || mouseY != 0.0) && (Vehicle_m_bDisableMouseSteering)) {
			yMovement = mouseY * cam->FOV / 80.0f * Camera_m_fMouseAccelHorzntl; // Same as SA, horizontal sensitivity.
			cam->BetaSpeed = 0.0;
			cam->AlphaSpeed = 0.0;
			xMovement = mouseX * cam->FOV / 80.0f * Camera_m_fMouseAccelHorzntl;
			targetAlpha = cam->Alpha;
			stepsLeftToChangeBetaByMouse = 1.0f * 50.0f;
			mouseChangesBeta = true;
		} else if (stepsLeftToChangeBetaByMouse > 0.0f) {
			// Finish rotation by decreasing speed when we stopped moving mouse
			cam->BetaSpeed = 0.0;
			cam->AlphaSpeed = 0.0;
			yMovement = 0.0;
			xMovement = 0.0;
			targetAlpha = cam->Alpha;
			// Delegate the steps left to the C implementation
			stepsLeftToChangeBetaByMouse = Camera_StepsLeftAfterTimeStep(stepsLeftToChangeBetaByMouse, (*Timer_GetTimeStep()));
			mouseChangesBeta = true;
		}
	}

	if (correctAlpha) {
		if (nPreviousMode != CAMERA_MODE_CAM_ON_A_STRING)
			alphaCorrected = false;

		if (!alphaCorrected && General_AbsAbove(zoomModeAlphaOffset + cam->Alpha, 0.05f)) {
			yMovement = (-zoomModeAlphaOffset - cam->Alpha) * 0.05f;
		} else
			alphaCorrected = true;
	}
	float alphaSpeedFromStickY = yMovement * CARCAM_SET[camSetArrPos][12];
	float betaSpeedFromStickX = xMovement * CARCAM_SET[camSetArrPos][12];

	float newAngleSpeedMaxBlendAmount = CARCAM_SET[camSetArrPos][9];
	float angleChangeStep = Pow(CARCAM_SET[camSetArrPos][8], (*Timer_GetTimeStep()));
	float targetBetaWithStickBlendAmount = betaSpeedFromStickX + (targetBeta - cam->Beta) / Camera_BetaStickBlendDivisor((*Timer_GetTimeStep()));

	// Delegate the limits of the blend amount to the C implementation, the limit is never negative
	targetBetaWithStickBlendAmount = Camera_ClampBetween(targetBetaWithStickBlendAmount, -newAngleSpeedMaxBlendAmount, newAngleSpeedMaxBlendAmount);

	float angleChangeStepLeft = 1.0f - angleChangeStep;
	// Delegate the blend of the speed to the C implementation
	cam->BetaSpeed = Camera_BlendBetaSpeed(targetBetaWithStickBlendAmount, angleChangeStep, cam->BetaSpeed);

	float betaChangePerFrame;
	if (mouseChangesBeta)
		betaChangePerFrame = betaSpeedFromStickX;
	else
		betaChangePerFrame = (*Timer_GetTimeStep()) * cam->BetaSpeed;
	cam->Beta = betaChangePerFrame + cam->Beta;

	if (TheCamera.m_bJustCameOutOfGarage) {
		float invHeading = Atan2(cam->Front.y, cam->Front.x);
		if (invHeading < 0.0f)
			invHeading += TWOPI;

		cam->Beta = invHeading + PI;
	}

	cam->Beta = General_LimitRadianAngle(cam->Beta);
	if (cam->Beta < 0.0f)
		cam->Beta += TWOPI;

	if ((camSetArrPos <= 1 || camSetArrPos == 7) && targetAlpha < cam->Alpha && carPosChange >= newDistance) {
		if (isCar && AUTO(car)->m_nWheelsOnGround > 1 ||
			isBike && BIKE(car)->m_nWheelsOnGround > 1) // rouz edit (Claude)
			alphaSpeedFromStickY += (targetAlpha - cam->Alpha) * 0.075f;
	}

	cam->AlphaSpeed = angleChangeStepLeft * alphaSpeedFromStickY + angleChangeStep * cam->AlphaSpeed;
	float maxAlphaSpeed = newAngleSpeedMaxBlendAmount;
	if (alphaSpeedFromStickY > 0.0f)
		maxAlphaSpeed = maxAlphaSpeed * 0.5;

	// Delegate the limits of the speed to the C implementation
	cam->AlphaSpeed = Camera_ClampBetween(cam->AlphaSpeed, -maxAlphaSpeed, maxAlphaSpeed);

	if (General_AbsBelow(cam->AlphaSpeed, 0.0001f))
		cam->AlphaSpeed = 0.0f;

		float alphaWithSpeedAccounted;
		if (mouseChangesBeta) {
			alphaWithSpeedAccounted = alphaSpeedFromStickY + targetAlpha;
				cam->Alpha += alphaSpeedFromStickY;
		} else {
			alphaWithSpeedAccounted = (*Timer_GetTimeStep()) * cam->AlphaSpeed + targetAlpha;
			cam->Alpha += targetAlphaBlendAmount;
		}

	// Delegate the limits of the angle to the C implementation
	cam->Alpha = Camera_ClampAlphaStop(cam->Alpha, -CARCAM_SET[camSetArrPos][14], maxAlphaAllowed, &cam->AlphaSpeed);

	// Prevent unsignificant angle changes
	if (General_AbsDiffBelow(lastAlpha, cam->Alpha, 0.0001f))
		cam->Alpha = lastAlpha;

	lastAlpha = cam->Alpha;

	if (General_AbsDiffBelow(lastBeta, cam->Beta, 0.0001f))
		cam->Beta = lastBeta;

	lastBeta = cam->Beta;

	// Delegate the direction to the C implementation
	{
		CVector frontXYZ;
		Camera_FrontFromAngles(cam->Alpha, cam->Beta, &frontXYZ);
		cam->Front.x = frontXYZ.x;
		cam->Front.y = frontXYZ.y;
		cam->Front.z = frontXYZ.z;
	}
	Cam_GetVectorsReadyForRW(cam);
	TheCamera.m_bCamDirectlyBehind = false;
	TheCamera.m_bCamDirectlyInFront = false;

	cam->Source = VSub(TargetCoors, VScale(cam->Front, newDistance)); // rouz edit (Claude)

	cam->m_cvecTargetCoorsForFudgeInter = TargetCoors;
	m_aTargetHistoryPosThree = m_aTargetHistoryPosOne;
	float nextAlpha = alphaWithSpeedAccounted + zoomModeAlphaOffset;
	// Delegate the positions behind the target to the C implementation
	{
		CVector historyTarget = V3(TargetCoors.x, TargetCoors.y, TargetCoors.z);
		CVector historyPos;
		Camera_TargetHistoryPos(&historyTarget, cam->Beta, nextAlpha, nextDistance, &historyPos);
		m_aTargetHistoryPosOne.x = historyPos.x;
		m_aTargetHistoryPosOne.y = historyPos.y;
		m_aTargetHistoryPosOne.z = historyPos.z;
		Camera_TargetHistoryPos(&historyTarget, cam->Beta, nextAlpha, newDistance, &historyPos);
		m_aTargetHistoryPosTwo.x = historyPos.x;
		m_aTargetHistoryPosTwo.y = historyPos.y;
		m_aTargetHistoryPosTwo.z = historyPos.z;
	}

	// SA calls SetColVarsVehicle in here
	if (nextDirectionIsForward) {

		// LCS uses exactly the same collision code as FollowPedWithMouse, so we will do so.

		// This is only in LCS!
		float timestepFactor = Pow(0.99f, (*Timer_GetTimeStep()));
		dontCollideWithCars = (timestepFactor * dontCollideWithCars) + ((1.0f - timestepFactor) * VMag(MOVESPEED(car)));

		// Our addition
#define IS_TRAFFIC_LIGHT(ent) ((ENT(ent)->m_type == ENTITY_TYPE_OBJECT) && IsLightObject(ENT(ent)->m_modelIndex))

		// Clip Source and fix near clip
		CColPoint colPoint;
		CEntity* entity;
		World_pIgnoreEntity = cam->CamTargetEntity;
		if(ProcessLineOfSight(TargetCoors, cam->Source, &colPoint, &entity, true, dontCollideWithCars < 0.1f, false, true, false, true, true, false) && !IS_TRAFFIC_LIGHT(entity)){
			float PedColDist = VMag(VSub(TargetCoors, CVOf(colPoint.point))); // rouz edit (Claude)
			float ColCamDist = newDistance - PedColDist;
			if((ENT(entity)->m_type == ENTITY_TYPE_PED) && ColCamDist > DEFAULT_NEAR + 0.1f){
				// Ped in the way but not clipping through
				if(ProcessLineOfSight(CVOf(colPoint.point), cam->Source, &colPoint, &entity, true, dontCollideWithCars < 0.1f, false, true, false, true, true, false) || IS_TRAFFIC_LIGHT(entity)){
					PedColDist = VMag(VSub(TargetCoors, CVOf(colPoint.point))); // rouz edit (Claude)
					cam->Source = CVOf(colPoint.point);
					if(PedColDist < DEFAULT_NEAR + 0.3f)
						RwCameraSetNearClipPlane(Scene.camera, Camera_NearClipNearPed(PedColDist));
				}else{
					RwCameraSetNearClipPlane(Scene.camera, Camera_NearClipPedInWay(ColCamDist, DEFAULT_NEAR));
				}
			}else{
				cam->Source = CVOf(colPoint.point);
				if(PedColDist < DEFAULT_NEAR + 0.3f)
					RwCameraSetNearClipPlane(Scene.camera, Camera_NearClipNearPed(PedColDist));
			}
		}
		
		World_pIgnoreEntity = nil;

		// If we're seeing blue hell due to camera intersects some surface, fix it.
		// SA and LCS have this unrolled.

		// Delegate the width of the view plane to the C implementation shared with the avoidance of the geometry
		float ViewPlaneWidth = Camera_AvoidViewPlaneWidth(cam->FOV, Draw_CalculateAspectRatio(), fTweakFOV);
		float Near = RwCameraGetNearClipPlane(Scene.camera);
		float radius = ViewPlaneWidth*Near;
		entity = World_TestSphereAgainstWorld(VAdd(cam->Source, VScale(cam->Front, Near)), radius, nil, true, true, false, true, false, true); // rouz edit (Claude)
		int i = 0;
		while(entity){

			if (IS_TRAFFIC_LIGHT(entity))
				break;

			CVector CamToCol = VSub(CVOf(gaTempSphereColPoints[0].point), cam->Source); // rouz edit (Claude)
			float frontDist = VDot(CamToCol, cam->Front);
			float dist = VMag(VSub(CamToCol, VScale(cam->Front, frontDist))) / ViewPlaneWidth; // rouz edit (Claude)

			// Try to decrease near clip
			dist = Camera_NearClipFromCollision(Near, dist);
			if(dist < Near)
				RwCameraSetNearClipPlane(Scene.camera, dist);

			// Move forward a bit
			if(dist == 0.1f)
				cam->Source = VAdd(cam->Source, VScale(VSub(TargetCoors, cam->Source), 0.3f)); // rouz edit (Claude)

			// Keep testing
			Near = RwCameraGetNearClipPlane(Scene.camera);
			radius = ViewPlaneWidth*Near;
			entity = World_TestSphereAgainstWorld(VAdd(cam->Source, VScale(cam->Front, Near)), radius, nil, true, true, false, true, false, true); // rouz edit (Claude)

			i++;
			if(i > 5)
				entity = nil;
		}
#undef IS_TRAFFIC_LIGHT
	}
	TheCamera.m_bCamDirectlyBehind = false;
	TheCamera.m_bCamDirectlyInFront = false;

	// ------- LCS specific part starts

	if (camSetArrPos == 5 && cam->Source.z < 1.0f) // RC Bandit and Baron
		cam->Source.z = 1.0f;

	// CCam::FixSourceAboveWaterLevel
	if ((*CameraTarget).z >= -2.0f) {
		float level = -6000.0;

		if (WaterLevel_GetWaterLevelNoWaves(cam->Source.x, cam->Source.y, cam->Source.z, &level)) {
			if (cam->Source.z < level)
				cam->Source.z = level;
		}
	}
	cam->Front = VSub(TargetCoors, cam->Source); // rouz edit (Claude)

	// -------- LCS specific part ends

	Cam_GetVectorsReadyForRW(cam);
	// SA
	// gTargetCoordsForLookingBehind = TargetCoors;

	// SA code from CAutomobile::TankControl/FireTruckControl.
	if (ENT(car)->m_modelIndex == MI_RHINO || ENT(car)->m_modelIndex == MI_FIRETRUCK) {

		float *pcarGunLR = &AUTO(car)->m_fCarGunLR;
		CVector hi = VectorMath_VectorTimesMatrix3x3(cam->Front, (const float (*)[4])MAT(car)->f);

		// III/VC's firetruck turret angle is reversed
		float angleToFace = (ENT(car)->m_modelIndex == MI_FIRETRUCK ? -VHeading(hi) : VHeading(hi));

		// Delegate the turn of the turret to the C implementation
		float turnPerFrame = (*Timer_GetTimeStep()) * (ENT(car)->m_modelIndex == MI_FIRETRUCK ? 0.05f : 0.015f);
		angleToFace = Camera_TurretFace(angleToFace, (*pcarGunLR), turnPerFrame);

		if (ENT(car)->m_modelIndex == MI_RHINO && (*pcarGunLR) != angleToFace) {
			DMAudio_PlayOneShot(PHYS(car)->m_audioEntityId, SOUND_CAR_TANK_TURRET_ROTATE, Abs(angleToFace - (*pcarGunLR)));
		}
		(*pcarGunLR) = angleToFace;

		if ((*pcarGunLR) < -PI) {
			(*pcarGunLR) += TWOPI;
		} else if ((*pcarGunLR) > PI) {
			(*pcarGunLR) -= TWOPI;
		}

		// Because firetruk turret also has Y movement
		if (ENT(car)->m_modelIndex == MI_FIRETRUCK) {
			float *pcarGunUD = &AUTO(car)->m_fCarGunUD;

			float alphaToFace = Atan2(hi.z, VMag2D(hi)) + DEGTORAD(15.0f);
			// Delegate the vertical angle of the turret to the C implementation
			(*pcarGunUD) = Camera_TurretAlpha(alphaToFace, (*pcarGunUD), Timer_GetTimeStepInSeconds());
		}
	}
}
#endif

//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)

