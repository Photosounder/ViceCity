//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#include "common.h"
#include "ColSphere_native.h"

#include "Garages.h"
#include "GarageLogic.h"
#include "StoredCar_backend.h"
#include "main.h"

//+ rouz edit (Claude)
#include "Bike.h"
#include "BikeLayout.h"
#include "Boat.h"
#include "AutomobileLayout.h"
#include "DMAudio.h"
#include "General.h"
#include "Font.h"
#include "HandlingMgr.h"
#include "Hud.h"
#include "Messages.h"
#include "ModelIndices.h"
#include "Pad.h"
#include "Particle.h"
#include "Camera.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "PlayerInfo.h"
#include "Replay.h"
#include "Stats.h"
#include "Streaming.h"
#include "Text.h"
#include "Timer.h"
#include "Vehicle.h"
#include "Wanted.h"
#include "Weapon.h"
#include "World.h"
#include "VarConsole.h"
#include "SaveBuf.h"
#include "Pools.h"
#include "VehicleLogic.h"
#include "WorldLogic.h"
#include "Object.h"
#include "ObjectLayout.h"
#include "DamageManager.h"
#include "VehicleModelInfo.h"
#include "BaseModelInfo.h"
#include "ModelRegistry.h"
#include "ColModel.h"
#include "CollisionVector.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "Physical.h"
#include "Placeable.h"
#include "VectorMath.h"
#include "MatrixMath.h"
#include "RGBA.h"
#include <string.h>

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define PLAYER(e) ((CPlayerPedData*)((CPedStruct*)ENTCHK(e, ENTCHK_PLAYER) + 1)) // rouz edit (Claude)
#define OBJ(e) (&((CObjectStruct*)ENTCHK(e, ENTCHK_OBJ))->object) // rouz edit (Claude)
#define AUTO(e) (&((CAutomobileStruct*)ENTCHK(e, ENTCHK_AUTO))->automobile) // rouz edit (Claude)
#define BIKE(e) (&((CBikeStruct*)ENTCHK(e, ENTCHK_BIKE))->bike) // rouz edit (Claude)
#define MOVESPEED(e) (*(CVector*)&PHYS(e)->m_vecMoveSpeed)

// Small vector helpers standing in for the CVector operators
static CVector V3(float x, float y, float z) { CVector v = { x, y, z }; return v; }
static CVector VAdd(CVector a, CVector b) { return V3(a.x+b.x, a.y+b.y, a.z+b.z); }
static CVector VScale(CVector a, float s) { return V3(a.x*s, a.y*s, a.z*s); }
static CVector VNeg(CVector a) { return V3(-a.x, -a.y, -a.z); }
static float VMagSqr(CVector a) { return a.x*a.x + a.y*a.y + a.z*a.z; }
static float VMag(CVector a) { return Sqrt(VMagSqr(a)); }
static CVector VCross(CVector a, CVector b) { return VectorMath_Cross(a, b); }
static CVector CV(CollisionVector3 v) { return V3(v.x, v.y, v.z); }
static CVector PlayerCoors(void) { CVector v; PlayerInfo_GetPlayerCoors(&v); return v; }
static float Dist2DSqr(CVector a, float x, float y) { return SQR(a.x - x) + SQR(a.y - y); }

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
static CVector Right(void *e) { CMatrix *m = MAT(e); return V3(m->rx, m->ry, m->rz); }
static CVector Forward(void *e) { CMatrix *m = MAT(e); return V3(m->fx, m->fy, m->fz); }
static CVector Up(void *e) { CMatrix *m = MAT(e); return V3(m->ux, m->uy, m->uz); }
static CVector EntityPos(void *e) { CMatrix *m = MAT(e); return V3(m->px, m->py, m->pz); }
static void SetRight(void *e, CVector v) { CMatrix *m = MAT(e); m->rx = v.x; m->ry = v.y; m->rz = v.z; }
static void SetForward(void *e, CVector v) { CMatrix *m = MAT(e); m->fx = v.x; m->fy = v.y; m->fz = v.z; }
static void SetUp(void *e, CVector v) { CMatrix *m = MAT(e); m->ux = v.x; m->uy = v.y; m->uz = v.z; }
static void SetPos(void *e, CVector v) { CMatrix *m = MAT(e); m->px = v.x; m->py = v.y; m->pz = v.z; }

// GetMatrix() * v
static CVector MatTimes(void *e, CVector v) { return VectorMath_MatrixTimesVector((const float (*)[4])MAT(e)->f, v); }

// The collision model of an entity, as CEntity::GetColModel
static CColModel *
EntityColModel(void *e)
{
	return (CColModel*)((CBaseModelInfoData*)ModelRegistry_Get(ENT(e)->m_modelIndex))->m_colModel;
}

// Whether an entity lies within a 2D area, as CPlaceable::IsWithinArea
static bool
IsWithinArea(void *e, float x1, float y1, float x2, float y2)
{
	return Placeable_IsWithinArea2D(Entity_GetPlaceable((CEntity*)e), x1, y1, x2, y2);
}

// The small inline members of the former CGarage class
static bool Garage_IsOpen(CGarageData *g) { return g->m_eGarageState == GS_OPENED || g->m_eGarageState == GS_OPENEDCONTAINSCAR; }
static bool Garage_IsClosed(CGarageData *g) { return g->m_eGarageState == GS_FULLYCLOSED; }
static bool Garage_IsUsed(CGarageData *g) { return g->m_eGarageType != GARAGE_NONE; }
static float Garage_GetGarageCenterX(CGarageData *g) { return (g->m_fInfX + g->m_fSupX) / 2; }
static float Garage_GetGarageCenterY(CGarageData *g) { return (g->m_fInfY + g->m_fSupY) / 2; }
static int32 Garage_FindMaxNumStoredCarsForGarage(CGarageData *g) { return Min(NUM_GARAGE_STORED_CARS, g->m_nMaxStoredCars); }
static bool
Garage_IsFar(CGarageData *g)
{
	const CVector *cam = Camera_GetPositionPtr();
#ifdef FIX_BUGS
	return Abs(cam->x - Garage_GetGarageCenterX(g)) > SWITCH_GARAGE_DISTANCE_CLOSE ||
		Abs(cam->y - Garage_GetGarageCenterY(g)) > SWITCH_GARAGE_DISTANCE_CLOSE;
#else
	return Abs(cam->x - g->m_fInfX) > SWITCH_GARAGE_DISTANCE_CLOSE ||
		Abs(cam->y - g->m_fInfY) > SWITCH_GARAGE_DISTANCE_CLOSE;
#endif
}
//- rouz edit (Claude)

#define ROTATED_DOOR_OPEN_SPEED (0.015f)
#define ROTATED_DOOR_CLOSE_SPEED (0.02f)
#define DEFAULT_DOOR_OPEN_SPEED (0.035f)
#define DEFAULT_DOOR_CLOSE_SPEED (0.04f)
#define CRUSHER_CRANE_SPEED (0.005f)

// Prices
#define BOMB_PRICE (500)
#define RESPRAY_PRICE (100)

// Distances
#define DISTANCE_TO_CALL_OFF_CHASE (10.0f)
#define DISTANCE_FOR_MRWHOOP_HACK (0.5f)
#define DISTANCE_TO_ACTIVATE_GARAGE (8.0f)
#define DISTANCE_TO_ACTIVATE_KEEPCAR_GARAGE (17.0f)
#define DISTANCE_TO_CLOSE_MISSION_GARAGE (30.0f)
#define DISTANCE_TO_CLOSE_COLLECTSPECIFICCARS_GARAGE (25.0f)
#define DISTANCE_TO_CLOSE_COLLECTCARS_GARAGE (40.0f)
#define DISTANCE_TO_CLOSE_HIDEOUT_GARAGE_ON_FOOT (3.2f)
#define DISTANCE_TO_CLOSE_HIDEOUT_GARAGE_IN_CAR (15.0f)
#define DISTANCE_TO_FORCE_CLOSE_HIDEOUT_GARAGE (70.0f)
#define DISTANCE_TO_OPEN_HIDEOUT_GARAGE_ON_FOOT (2.8f)
#define DISTANCE_TO_OPEN_HIDEOUT_GARAGE_IN_CAR (10.0f)
#define DISTANCE_TO_SHOW_HIDEOUT_MESSAGE (5.0f)

#define DISTANCE_TO_CONSIDER_DOOR_FOR_GARAGE (20.0f)

// Time
#define TIME_TO_RESPRAY (2000)
#define TIME_TO_SETUP_BOMB (2000)
#define TIME_TO_CRUSH_CAR (3000)
#define TIME_TO_PROCESS_KEEPCAR_GARAGE (2000)

// Respray stuff
#define FREE_RESPRAY_HEALTH_THRESHOLD (970.0f)
#define NUM_PARTICLES_IN_RESPRAY (200)
#define RESPRAY_CENTERING_COEFFICIENT (0.4f)

// Bomb stuff
#define KGS_OF_EXPLOSIVES_IN_BOMB (10)

// Collect specific cars stuff
#define REWARD_FOR_FIRST_POLICE_CAR (5000)
#define REWARD_FOR_FIRST_BANK_VAN (5000)
#define MAX_POLICE_CARS_TO_COLLECT (10)
#define MAX_BANK_VANS_TO_COLLECT (10)

// Collect cars stuff
#define MAX_SPEED_TO_SHOW_COLLECTED_MESSAGE (0.03f)
#define IMPORT_REWARD (500)
#define IMPORT_ALLCARS_REWARD (20500)

// Crusher stuff
#define CRUSHER_VEHICLE_TEST_SPAN (8)
#define CRUSHER_MIN_REWARD (25)
#define CRUSHER_MAX_REWARD (125)
#define CRUSHER_REWARD_COEFFICIENT (1.0f/500000)

// Hideout stuff
#define HIDEOUT_DOOR_SPEED_COEFFICIENT (1.7f)
#define TIME_BETWEEN_HIDEOUT_MESSAGES (18000)

// Camera stuff
#define MARGIN_FOR_CAMERA_COLLECTCARS (0.5f)
#define MARGIN_FOR_CAMERA_DEFAULT (0.5f)

const int32 gaCarsToCollectInCraigsGarages[TOTAL_COLLECTCARS_GARAGES][TOTAL_COLLECTCARS_CARS] =
{
	{ MI_LANDSTAL, MI_IDAHO,    MI_ESPERANT, MI_STALLION, MI_RANCHER, MI_BLISTAC  },
	{ MI_SABRE,    MI_VIRGO,    MI_SENTINEL, MI_STRETCH,  MI_WASHING, MI_ADMIRAL  },
	{ MI_CHEETAH,  MI_INFERNUS, MI_BANSHEE,  MI_PHEONIX,  MI_COMET,   MI_STINGER  },
	{ MI_VOODOO,   MI_CUBAN,    MI_CADDY,    MI_BAGGAGE,  MI_MRWHOOP, MI_PIZZABOY }
};

const int32 gaCarsToCollectIn60Seconds[] = { MI_CHEETAH, MI_TAXI, MI_ESPERANT, MI_SENTINEL, MI_IDAHO };

int32 Garages_BankVansCollected;
bool Garages_BombsAreFree;
bool Garages_RespraysAreFree;
int32 Garages_CarsCollected;
int32 Garages_CarTypesCollected[TOTAL_COLLECTCARS_GARAGES];
int32 Garages_CrushedCarId;
uint32 Garages_LastTimeHelpMessage;
int32 Garages_MessageNumberInString;
char Garages_MessageIDString[MESSAGE_LENGTH];
int32 Garages_MessageNumberInString2;
uint32 Garages_MessageStartTime;
uint32 Garages_MessageEndTime;
uint32 Garages_NumGarages;
bool Garages_PlayerInGarage;
int32 Garages_PoliceCarsCollected;
CStoredCar Garages_aCarsInSafeHouses[TOTAL_HIDEOUT_GARAGES][NUM_GARAGE_STORED_CARS];
int32 hGarages = AEHANDLE_NONE;
CGarageData Garages_aGarages[NUM_GARAGES]; // rouz edit (Claude)
bool Garages_bCamShouldBeOutisde;

#ifndef MASTER
bool bPrintNearestObject;
#endif

void Garages_Init(void)
{
#ifndef MASTER
	VarConsole_AddBool(&VarConsole,"Print nearest object", &bPrintNearestObject, true); // rouz edit (ChatGPT)
#endif
	Garages_CrushedCarId = -1;
	Garages_NumGarages = 0;
	Garages_MessageEndTime = 0;
	Garages_MessageStartTime = 0;
	Garages_PlayerInGarage = false;
	Garages_BombsAreFree = false;
#ifdef FIX_BUGS
	Garages_RespraysAreFree = false;
#endif
	Garages_CarsCollected = 0;
	Garages_BankVansCollected = 0;
	Garages_PoliceCarsCollected = 0;
	for (int i = 0; i < TOTAL_COLLECTCARS_GARAGES; i++)
		Garages_CarTypesCollected[i] = 0;
	Garages_LastTimeHelpMessage = 0;
	for (int i = 0; i < NUM_GARAGE_STORED_CARS; i++) {
		for (int j = 0; j < TOTAL_HIDEOUT_GARAGES; j++)
			StoredCar_Init(&Garages_aCarsInSafeHouses[j][i]);
	}
	hGarages = DMAudio_CreateEntity(AUDIOTYPE_GARAGE, (void*)1);
	if (hGarages >= 0)
		DMAudio_SetEntityStatus(hGarages, TRUE);
}

void Garages_Shutdown(void)
{
	Garages_NumGarages = 0;
	if (hGarages < 0)
		return;
	DMAudio_DestroyEntity(hGarages);
	hGarages = AEHANDLE_NONE;
}

void Garages_Update(void)
{
	static uint32 GarageToBeTidied = 0;
	if (Replay_IsPlayingBack()) // rouz edit (ChatGPT)
		return;
#ifdef SECUROM
	extern uint8 gameProcessPirateCheck;
	if (gameProcessPirateCheck == 2) return;
#endif
	Garages_bCamShouldBeOutisde = false;
	Camera_SetGarageWeAreIn(nil);
	Camera_SetGarageWeAreInForHackAvoidFirstPerson(nil);
#ifdef FIX_BUGS
	for (uint32 i = 0; i < Garages_NumGarages; i++) {
#else
	for (int i = 0; i < NUM_GARAGES; i++) {
#endif
		if (Garage_IsUsed(&Garages_aGarages[i]))
			Garage_Update(&Garages_aGarages[i]);
	}
	if (((*Timer_GetFrameCounter()) & 0xF) != 0xC)
		return;
#ifdef FIX_BUGS
	if (++GarageToBeTidied >= Garages_NumGarages)
#else
	if (++GarageToBeTidied >= NUM_GARAGES)
#endif
		GarageToBeTidied = 0;
	if (!Garage_IsUsed(&Garages_aGarages[GarageToBeTidied]))
		return;
	if (!Garage_IsFar(&Garages_aGarages[GarageToBeTidied]))
		Garage_TidyUpGarageClose(&Garages_aGarages[GarageToBeTidied]);
	else
		Garage_TidyUpGarage(&Garages_aGarages[GarageToBeTidied]);
}

int16 Garages_AddOne(float X1, float Y1, float Z1, float X2, float Y2, float X3, float Y3, float Z2, uint8 type, int32 targetId)
{
	if (Garages_NumGarages >= NUM_GARAGES) {
		assert(0);
		return Garages_NumGarages++;
	}
	CGarageData* pGarage = &Garages_aGarages[Garages_NumGarages];
	// Delegate the bounds of the garage to the C implementation
	Garage_AxisBounds(X1, X2, X3, &pGarage->m_fInfX, &pGarage->m_fSupX);
	Garage_AxisBounds(Y1, Y2, Y3, &pGarage->m_fInfY, &pGarage->m_fSupY);
	pGarage->m_vecCorner1.x = X1;
	pGarage->m_vecCorner1.y = Y1;
	pGarage->m_fInfZ = Z1;
	pGarage->m_vDir1.x = X2 - X1;
	pGarage->m_vDir1.y = Y2 - Y1;
	pGarage->m_vDir2.x = X3 - X1;
	pGarage->m_vDir2.y = Y3 - Y1;
	pGarage->m_fSupZ = Z2;
	pGarage->m_nMaxStoredCars = NUM_GARAGE_STORED_CARS;
	pGarage->m_fDir1Len = Sqrt(SQR(pGarage->m_vDir1.x) + SQR(pGarage->m_vDir1.y));
	pGarage->m_fDir2Len = Sqrt(SQR(pGarage->m_vDir2.x) + SQR(pGarage->m_vDir2.y));
	pGarage->m_vDir1.x /= pGarage->m_fDir1Len;
	pGarage->m_vDir1.y /= pGarage->m_fDir1Len;
	pGarage->m_vDir2.x /= pGarage->m_fDir2Len;
	pGarage->m_vDir2.y /= pGarage->m_fDir2Len;
	pGarage->m_pDoor1 = nil;
	pGarage->m_pDoor2 = nil;
	pGarage->m_fDoor1Z = Z1;
	pGarage->m_fDoor2Z = Z1;
	pGarage->m_eGarageType = type;
	pGarage->m_bRecreateDoorOnNextRefresh = false;
	pGarage->m_bRotatedDoor = false;
	pGarage->m_bCameraFollowsPlayer = false;
	Garage_RefreshDoorPointers(pGarage, true);
	if (pGarage->m_pDoor1) {
		pGarage->m_fDoor1Z = EntityPos(pGarage->m_pDoor1).z;
		pGarage->m_fDoor1X = EntityPos(pGarage->m_pDoor1).x;
		pGarage->m_fDoor1Y = EntityPos(pGarage->m_pDoor1).y;
	}
	if (pGarage->m_pDoor2) {
		pGarage->m_fDoor2Z = EntityPos(pGarage->m_pDoor2).z;
		pGarage->m_fDoor2X = EntityPos(pGarage->m_pDoor2).x;
		pGarage->m_fDoor2Y = EntityPos(pGarage->m_pDoor2).y;
	}
	pGarage->m_fDoorHeight = pGarage->m_pDoor1 ? Garages_FindDoorHeightForMI(ENT(pGarage->m_pDoor1)->m_modelIndex) : 4.0f;
	pGarage->m_fDoorPos = 0.0f;
	pGarage->m_eGarageState = GS_FULLYCLOSED;
	pGarage->m_nTimeToStartAction = 0;
	pGarage->field_2 = false;
	pGarage->m_nTargetModelIndex = targetId;
	pGarage->m_bCollectedCarsState = 0;
	pGarage->m_bDeactivated = false;
	pGarage->m_bResprayHappened = false;
	switch (type) {
	case GARAGE_MISSION:
	case GARAGE_COLLECTORSITEMS:
	case GARAGE_COLLECTSPECIFICCARS:
	case GARAGE_COLLECTCARS_1:
	case GARAGE_COLLECTCARS_2:
	case GARAGE_COLLECTCARS_3:
	case GARAGE_FORCARTOCOMEOUTOF:
	case GARAGE_60SECONDS:
	case GARAGE_MISSION_KEEPCAR:
	case GARAGE_FOR_SCRIPT_TO_OPEN:
	case GARAGE_HIDEOUT_ONE:
	case GARAGE_HIDEOUT_TWO:
	case GARAGE_HIDEOUT_THREE:
	case GARAGE_FOR_SCRIPT_TO_OPEN_AND_CLOSE:
	case GARAGE_KEEPS_OPENING_FOR_SPECIFIC_CAR:
	case GARAGE_MISSION_KEEPCAR_REMAINCLOSED:
	case GARAGE_COLLECTCARS_4:
	case GARAGE_FOR_SCRIPT_TO_OPEN_FOR_CAR:
	case GARAGE_HIDEOUT_FOUR:
	case GARAGE_HIDEOUT_FIVE:
	case GARAGE_HIDEOUT_SIX:
	case GARAGE_HIDEOUT_SEVEN:
	case GARAGE_HIDEOUT_EIGHT:
	case GARAGE_HIDEOUT_NINE:
	case GARAGE_HIDEOUT_TEN:
	case GARAGE_HIDEOUT_ELEVEN:
	case GARAGE_HIDEOUT_TWELVE:
		pGarage->m_eGarageState = GS_FULLYCLOSED;
		pGarage->m_fDoorPos = 0.0f;
		break;
	case GARAGE_BOMBSHOP1:
	case GARAGE_BOMBSHOP2:
	case GARAGE_BOMBSHOP3:
	case GARAGE_RESPRAY:
		pGarage->m_eGarageState = GS_OPENED;
		pGarage->m_fDoorPos = pGarage->m_fDoorHeight;
		break;
	case GARAGE_CRUSHER:
		pGarage->m_eGarageState = GS_OPENED;
		pGarage->m_fDoorPos = HALFPI;
		break;
	default:
		assert(false);
	}
	if (type == GARAGE_CRUSHER)
		Garage_UpdateCrusherAngle(pGarage);
	else
		Garage_UpdateDoorsHeight(pGarage);
	return Garages_NumGarages++;
}

void Garages_ChangeGarageType(int16 garage, uint8 type, int32 mi)
{
	CGarageData* pGarage = &Garages_aGarages[garage];
	pGarage->m_eGarageType = type;
	pGarage->m_nTargetModelIndex = mi;
	pGarage->m_eGarageState = GS_FULLYCLOSED;
}

void Garage_Update(CGarageData *g)
{
	if (g->m_eGarageType != GARAGE_CRUSHER) {
		switch (g->m_eGarageState) {
		case GS_FULLYCLOSED:
		case GS_OPENED:
		case GS_CLOSING:
		case GS_OPENING:
		case GS_OPENEDCONTAINSCAR:
		case GS_CLOSEDCONTAINSCAR:
			if (FindPlayerPed() && !g->m_bCameraFollowsPlayer) {
				CVehicle* pVehicle = FindPlayerVehicle();
				if (Garage_IsEntityEntirelyInside3D(g, FindPlayerPed(), 0.25f)) {
					Camera_SetGarageWeAreIn(g);
					Garages_bCamShouldBeOutisde = true;
				}
				if (pVehicle) {
					if (!Garage_IsEntityEntirelyOutside(g, pVehicle, 0.0f))
						Camera_SetGarageWeAreInForHackAvoidFirstPerson(g);
					if (ENT(pVehicle)->m_modelIndex == MI_MRWHOOP) {
						if (IsWithinArea(pVehicle, 
							g->m_fInfX - DISTANCE_FOR_MRWHOOP_HACK,
							g->m_fInfY - DISTANCE_FOR_MRWHOOP_HACK,
							g->m_fSupX + DISTANCE_FOR_MRWHOOP_HACK,
							g->m_fSupY + DISTANCE_FOR_MRWHOOP_HACK)) {
							Camera_SetGarageWeAreIn(g);
							Garages_bCamShouldBeOutisde = true;
						}
					}
				}
			}
			break;
		default:
			break;
		}
	}
	if (g->m_bDeactivated && g->m_eGarageState == GS_FULLYCLOSED)
		return;
	if (g->m_bRotatedDoor) {
#ifdef GTA_PS2
		if (g->m_eGarageState == GS_OPENING) {
			if (g->m_pDoor1) {
				if ((void*)PED(FindPlayerPed())->m_pCurrentPhysSurface == (void*)g->m_pDoor1)
					ENT(g->m_pDoor1)->bUsesCollision = false;
			}
			if (g->m_pDoor2) {
				if ((void*)PED(FindPlayerPed())->m_pCurrentPhysSurface == (void*)g->m_pDoor2)
					ENT(g->m_pDoor2)->bUsesCollision = false;
			}
		}
		else if (g->m_eGarageState == GS_OPENED) {
			if (g->m_pDoor1)
				ENT(g->m_pDoor1)->bUsesCollision = true;
			if (g->m_pDoor2)
				ENT(g->m_pDoor2)->bUsesCollision = true;
		}
#else
		if (g->m_eGarageState == GS_OPENING || g->m_eGarageState == GS_OPENED) {
			if (g->m_pDoor1) {
				if ((void*)PED(FindPlayerPed())->m_pCurrentPhysSurface == (void*)g->m_pDoor1 || PED(FindPlayerPed())->m_nPedState == PED_JUMP || PED(FindPlayerPed())->m_nPedState == PED_FALL || !PED(FindPlayerPed())->bIsStanding)
					ENT(g->m_pDoor1)->bUsesCollision = false;
			}
			if (g->m_pDoor2) {
				if ((void*)PED(FindPlayerPed())->m_pCurrentPhysSurface == (void*)g->m_pDoor2 || PED(FindPlayerPed())->m_nPedState == PED_JUMP || PED(FindPlayerPed())->m_nPedState == PED_FALL || !PED(FindPlayerPed())->bIsStanding)
					ENT(g->m_pDoor2)->bUsesCollision = false;
			}
		}
		else {
			if (g->m_pDoor1)
				ENT(g->m_pDoor1)->bUsesCollision = true;
			if (g->m_pDoor2)
				ENT(g->m_pDoor2)->bUsesCollision = true;
		}
#endif
	}
	switch (g->m_eGarageType) {
	case GARAGE_RESPRAY:
		switch (g->m_eGarageState) {
		case GS_OPENED:
			if (Garage_IsStaticPlayerCarEntirelyInside(g)) {
				if (Garages_IsCarSprayable(FindPlayerVehicle())) {
					if (World_Players[World_PlayerInFocus].m_nMoney >= RESPRAY_PRICE || Garages_RespraysAreFree) {
						g->m_eGarageState = GS_CLOSING;
						Pad_SetDisablePlayerControls(Pad_GetPad(0), PLAYERCONTROL_GARAGE);
						PLAYER(FindPlayerPed())->m_pWanted->m_bIgnoredByCops = true;
					}
					else {
						Garages_TriggerMessage("GA_3", -1, 4000, -1); // No more freebies. $100 to respray!
						g->m_eGarageState = GS_OPENEDCONTAINSCAR;
						DMAudio_PlayFrontEndSound(SOUND_GARAGE_NO_MONEY, 1);
					}
				}
				else {
					Garages_TriggerMessage("GA_1", -1, 4000, -1); // Whoa! I don't touch nothing THAT hot!
					g->m_eGarageState = GS_OPENEDCONTAINSCAR;
					DMAudio_PlayFrontEndSound(SOUND_GARAGE_BAD_VEHICLE, 1);
				}
			}
			if (FindPlayerVehicle()) {
				if (Garage_CalcDistToGarageRectangleSquared(g, EntityPos(FindPlayerVehicle()).x, EntityPos(FindPlayerVehicle()).y) < SQR(DISTANCE_TO_ACTIVATE_GARAGE))
					World_CallOffChaseForArea(
						g->m_fInfX - DISTANCE_TO_CALL_OFF_CHASE,
						g->m_fInfY - DISTANCE_TO_CALL_OFF_CHASE,
						g->m_fSupX + DISTANCE_TO_CALL_OFF_CHASE,
						g->m_fSupY + DISTANCE_TO_CALL_OFF_CHASE);
			}
			break;
		case GS_CLOSING:
			if (FindPlayerVehicle())
				Garage_ThrowCarsNearDoorOutOfGarage(g, FindPlayerVehicle());
			// Delegate the closing of the door to the C implementation
			g->m_fDoorPos = Garage_DoorClosedPos(g->m_fDoorPos, (g->m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED), (*Timer_GetTimeStep()));
			if (g->m_fDoorPos == 0.0f) {
				g->m_eGarageState = GS_FULLYCLOSED;
				g->m_nTimeToStartAction = (*Timer_GetTimeInMilliseconds()) + TIME_TO_RESPRAY;
				DMAudio_PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
				Stats_CheckPointReachedSuccessfully();
			}
			Garage_UpdateDoorsHeight(g);
#ifdef FIX_BUGS
			if (FindPlayerVehicle() && (VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_CAR))
#else
			if (FindPlayerVehicle())
#endif
				AUTO(FindPlayerVehicle())->m_fFireBlowUpTimer = 0.0f;
			World_CallOffChaseForArea(
				g->m_fInfX - DISTANCE_TO_CALL_OFF_CHASE,
				g->m_fInfY - DISTANCE_TO_CALL_OFF_CHASE,
				g->m_fSupX + DISTANCE_TO_CALL_OFF_CHASE,
				g->m_fSupY + DISTANCE_TO_CALL_OFF_CHASE);
			break;
		case GS_FULLYCLOSED:
			if ((*Timer_GetTimeInMilliseconds()) > g->m_nTimeToStartAction) {
				g->m_eGarageState = GS_OPENING;
				DMAudio_PlayFrontEndSound(SOUND_GARAGE_OPENING, 1);
				bool bTakeMoney = false;
				if (Wanted_GetWantedLevel(PLAYER(FindPlayerPed())->m_pWanted) != 0) {
					bTakeMoney = true;
					Wanted_Suspend(PLAYER(FindPlayerPed())->m_pWanted);
				}
				Pad_SetEnablePlayerControls(Pad_GetPad(0), PLAYERCONTROL_GARAGE);
				PLAYER(FindPlayerPed())->m_pWanted->m_bIgnoredByCops = false;
#ifdef FIX_BUGS
				bool bChangedColour = false;
#else
				bool bChangedColour;
#endif
				if (FindPlayerVehicle() && ((VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_CAR) || (VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_BIKE))) {
					if (VEH(FindPlayerVehicle())->m_fHealth < FREE_RESPRAY_HEALTH_THRESHOLD)
						bTakeMoney = true;
					VEH(FindPlayerVehicle())->m_fHealth = 1000.0f;
					if ((VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_CAR)) {
						AUTO(FindPlayerVehicle())->m_fFireBlowUpTimer = 0.0f;
						Automobile_Fix(FindPlayerVehicle());
					}
					else {
						BIKE(FindPlayerVehicle())->m_fFireBlowUpTimer = 0.0f;
						Bike_Fix(FindPlayerVehicle());
					}
					VEH(FindPlayerVehicle())->m_nDoorLock = CARLOCK_UNLOCKED;
					++Stats_Sprayings;
					if (Up(FindPlayerVehicle()).z < 0.0f) {
						SetUp(FindPlayerVehicle(), VNeg(Up(FindPlayerVehicle())));
						SetRight(FindPlayerVehicle(), VNeg(Right(FindPlayerVehicle())));
					}
					bChangedColour = false;
#ifdef FIX_BUGS
					if (!(VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_CAR) || !AUTO(FindPlayerVehicle())->bFixedColour) {
#else
					if (!AUTO(FindPlayerVehicle())->bFixedColour) {
#endif
						uint8 colour1, colour2;
						uint16 attempt;
						VehicleModelInfo_ChooseVehicleColour((VehicleModelInfoC*)ModelRegistry_Get(ENT(FindPlayerVehicle())->m_modelIndex), &colour1, &colour2);
						for (attempt = 0; attempt < 10; attempt++) {
							if (colour1 != VEH(FindPlayerVehicle())->m_currentColour1 || colour2 != VEH(FindPlayerVehicle())->m_currentColour2)
								break;
							VehicleModelInfo_ChooseVehicleColour((VehicleModelInfoC*)ModelRegistry_Get(ENT(FindPlayerVehicle())->m_modelIndex), &colour1, &colour2);
						}
						bChangedColour = (attempt < 10);
						VEH(FindPlayerVehicle())->m_currentColour1 = colour1;
						VEH(FindPlayerVehicle())->m_currentColour2 = colour2;
						if (bChangedColour) {
							for (int i = 0; i < NUM_PARTICLES_IN_RESPRAY; i++) {
								CVector pos, zero = V3(0.0f, 0.0f, 0.0f); // rouz edit (Claude)
								pos.x = General_GetRandomNumberInRangeFloat(g->m_fInfX + 0.5f, g->m_fSupX - 0.5f);
								pos.y = General_GetRandomNumberInRangeFloat(g->m_fInfY + 0.5f, g->m_fSupY - 0.5f);
								pos.z = General_GetRandomNumberInRangeFloat(g->m_fDoor1Z - 3.0f, g->m_fDoor1Z + 1.0f);
								Particle_AddParticleColour(PARTICLE_GARAGEPAINT_SPRAY, &pos, &zero, nil, 0.0f, (const CRGBA*)&VehicleModelInfo_ms_vehicleColourTable[colour1], 0, 0, 0, 0); // rouz edit (Claude)
							}
						}
					}
					Garage_CenterCarInGarage(g, FindPlayerVehicle());
				}
				if (bTakeMoney) {
					if (!Garages_RespraysAreFree) {
						// Delegate the payment to the C implementation
						World_Players[World_PlayerInFocus].m_nMoney = Garage_MoneyAfterPayment(World_Players[World_PlayerInFocus].m_nMoney, RESPRAY_PRICE);
						Stats_AutoPaintingBudget += RESPRAY_PRICE;
					}
					Garages_TriggerMessage("GA_2", -1, 4000, -1); // New engine and paint job. The cops won't recognize you!
				}
				else if (bChangedColour) {
					if (General_GetRandomTrueFalse())
						Garages_TriggerMessage("GA_15", -1, 4000, -1); // Hope you like the new color.
					else
						Garages_TriggerMessage("GA_16", -1, 4000, -1); // Respray is complementary.
				}
				g->m_bResprayHappened = true;
			}
			World_CallOffChaseForArea(
				g->m_fInfX - DISTANCE_TO_CALL_OFF_CHASE,
				g->m_fInfY - DISTANCE_TO_CALL_OFF_CHASE,
				g->m_fSupX + DISTANCE_TO_CALL_OFF_CHASE,
				g->m_fSupY + DISTANCE_TO_CALL_OFF_CHASE);
			break;
		case GS_OPENING:
			// Delegate the opening of the door to the C implementation
			g->m_fDoorPos = Garage_DoorOpenedPos(g->m_fDoorPos, g->m_fDoorHeight, (g->m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED), (*Timer_GetTimeStep()));
			if (g->m_fDoorPos == g->m_fDoorHeight) {
				g->m_eGarageState = GS_OPENEDCONTAINSCAR;
				DMAudio_PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
			}
			Garage_UpdateDoorsHeight(g);
			break;
		case GS_OPENEDCONTAINSCAR:
			if (Garage_IsPlayerOutsideGarage(g))
				g->m_eGarageState = GS_OPENED;
			break;
		//case GS_CLOSEDCONTAINSCAR:
		//case GS_AFTERDROPOFF:
		default:
			break;
		}
		break;
	case GARAGE_BOMBSHOP1:
	case GARAGE_BOMBSHOP2:
	case GARAGE_BOMBSHOP3:
		switch (g->m_eGarageState) {
		case GS_OPENED:
			if (Garage_IsStaticPlayerCarEntirelyInside(g)) {
				if (!FindPlayerVehicle() || VEH(FindPlayerVehicle())->m_bombType) {
					Garages_TriggerMessage("GA_5", -1, 4000, -1); //"Your car is already fitted with a bomb"
					g->m_eGarageState = GS_OPENEDCONTAINSCAR;
					DMAudio_PlayFrontEndSound(SOUND_GARAGE_BOMB_ALREADY_SET, 1);
					break;
				}
				if (!Garages_BombsAreFree && World_Players[World_PlayerInFocus].m_nMoney < BOMB_PRICE) {
					Garages_TriggerMessage("GA_4", -1, 4000, -1); // "Car bombs are $1000 each" - weird that the price is hardcoded in message
					g->m_eGarageState = GS_OPENEDCONTAINSCAR;
					DMAudio_PlayFrontEndSound(SOUND_GARAGE_NO_MONEY, 1);
					break;
				}
				g->m_eGarageState = GS_CLOSING;
				Pad_SetDisablePlayerControls(Pad_GetPad(0), PLAYERCONTROL_GARAGE);
				PLAYER(FindPlayerPed())->m_pWanted->m_bIgnoredByCops = true;
				}
			break;
		case GS_CLOSING:
			if (FindPlayerVehicle())
				Garage_ThrowCarsNearDoorOutOfGarage(g, FindPlayerVehicle());
			// Delegate the closing of the door to the C implementation
			g->m_fDoorPos = Garage_DoorClosedPos(g->m_fDoorPos, (g->m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED), (*Timer_GetTimeStep()));
			if (g->m_fDoorPos == 0.0f) {
				g->m_eGarageState = GS_FULLYCLOSED;
				g->m_nTimeToStartAction = (*Timer_GetTimeInMilliseconds()) + TIME_TO_SETUP_BOMB;
				DMAudio_PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
			}
			Garage_UpdateDoorsHeight(g);
			if (g->m_eGarageType == GARAGE_BOMBSHOP3)
				Streaming_RequestModel(MI_BOMB, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
			break;
		case GS_FULLYCLOSED:
			if ((*Timer_GetTimeInMilliseconds()) > g->m_nTimeToStartAction) {
				if (g->m_eGarageType != GARAGE_BOMBSHOP3 || Streaming_HasModelLoaded(MI_BOMB)) { // rouz edit (ChatGPT)
					switch (g->m_eGarageType) {
					case GARAGE_BOMBSHOP1: DMAudio_PlayFrontEndSound(SOUND_GARAGE_BOMB1_SET, 1); break;
					case GARAGE_BOMBSHOP2: DMAudio_PlayFrontEndSound(SOUND_GARAGE_BOMB2_SET, 1); break;
					case GARAGE_BOMBSHOP3: DMAudio_PlayFrontEndSound(SOUND_GARAGE_BOMB3_SET, 1); break;
					}
					g->m_eGarageState = GS_OPENING;
					if (!Garages_BombsAreFree)
						// Delegate the payment to the C implementation
						World_Players[World_PlayerInFocus].m_nMoney = Garage_MoneyAfterPayment(World_Players[World_PlayerInFocus].m_nMoney, BOMB_PRICE);
					if (FindPlayerVehicle() && ((VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_CAR) || (VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_BIKE))) {
#if (!defined GTA_PS2 || defined FIX_BUGS)
						VEH(FindPlayerVehicle())->m_bombType = Garages_GetBombTypeForGarageType(g->m_eGarageType);
						VEH(FindPlayerVehicle())->m_pBombRigger = (CEntity*)FindPlayerPed();
#else // PS2 version contained a bug: CBike was casted to CAutomobile, but due to coincidence it didn't corrupt memory
						VEH(FindPlayerVehicle())->m_bombType = Garages_GetBombTypeForGarageType(g->m_eGarageType);
						VEH(FindPlayerVehicle())->m_pBombRigger = (CEntity*)FindPlayerPed();
#endif
						if (g->m_eGarageType == GARAGE_BOMBSHOP3)
							Garages_GivePlayerDetonator();
						Stats_KgsOfExplosivesUsed += KGS_OF_EXPLOSIVES_IN_BOMB;
					}
#ifdef DETECT_PAD_INPUT_SWITCH
					int16 Mode = Input_affectedByController ? *Pad_GetModePtr(Pad_GetPad(0)) : 0; // rouz edit (ChatGPT)
#else
					int16 Mode = *Pad_GetModePtr(Pad_GetPad(0));
#endif
					switch (g->m_eGarageType) {
					case GARAGE_BOMBSHOP1:
						switch (Mode) {
						case 0:
						case 1:
						case 2:
							Hud_SetHelpMessage(Text_Get(&TheText,"GA_6"), false, false); // Arm with ~h~~k~~PED_FIREWEAPON~ button~w~. Bomb will go off when engine is started.
							break;
						case 3:
							Hud_SetHelpMessage(Text_Get(&TheText,"GA_6B"), false, false); // Arm with ~h~~k~~PED_FIREWEAPON~ button~w~. Bomb will go off when engine is started.
							break;
						}
						break;
					case GARAGE_BOMBSHOP2:
						switch (Mode) {
						case 0:
						case 1:
						case 2:
							Hud_SetHelpMessage(Text_Get(&TheText,"GA_7"), false, false); // Park it, prime it by pressing the ~h~~k~~PED_FIREWEAPON~ button~w~ and LEG IT!
							break;
						case 3:
							Hud_SetHelpMessage(Text_Get(&TheText,"GA_7B"), false, false); // Park it, prime it by pressing the ~h~~k~~PED_FIREWEAPON~ button~w~ and LEG IT!
							break;
						}
						break;
					case GARAGE_BOMBSHOP3:
						Hud_SetHelpMessage(Text_Get(&TheText,"GA_8"), false, false); // Use the detonator to activate the bomb.
						break;
					}
					Pad_SetEnablePlayerControls(Pad_GetPad(0), PLAYERCONTROL_GARAGE);
					PLAYER(FindPlayerPed())->m_pWanted->m_bIgnoredByCops = false;
				}
				else {
					Streaming_RequestModel(MI_BOMB, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
				}
			}
			break;
		case GS_OPENING:
			// Delegate the opening of the door to the C implementation
			g->m_fDoorPos = Garage_DoorOpenedPos(g->m_fDoorPos, g->m_fDoorHeight, (g->m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED), (*Timer_GetTimeStep()));
			if (g->m_fDoorPos == g->m_fDoorHeight) {
				g->m_eGarageState = GS_OPENEDCONTAINSCAR;
				DMAudio_PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
			}
			Garage_UpdateDoorsHeight(g);
			break;
		case GS_OPENEDCONTAINSCAR:
			if (Garage_IsPlayerOutsideGarage(g))
				g->m_eGarageState = GS_OPENED;
			break;
		//case GS_CLOSEDCONTAINSCAR:
		//case GS_AFTERDROPOFF:
		default:
			break;
			}
		break;
	case GARAGE_MISSION:
		switch (g->m_eGarageState) {
		case GS_OPENED:
			if (Dist2DSqr(PlayerCoors(), Garage_GetGarageCenterX(g), Garage_GetGarageCenterY(g)) > SQR(DISTANCE_TO_CLOSE_MISSION_GARAGE)) {
				if (((*Timer_GetFrameCounter()) & 0x1F) == 0 
#ifndef GTA_PS2
					&& (!g->m_pTarget || Garage_IsEntityTouching3D(g, g->m_pTarget))
#endif
					) {
					g->m_eGarageState = GS_CLOSING;
					g->m_bClosingWithoutTargetCar = true;
				}
			}
			else if (!FindPlayerVehicle() && g->m_pTarget && Garage_IsEntityEntirelyInside3D(g, g->m_pTarget, 0.0f) &&
				Garage_IsEntityEntirelyOutside(g, FindPlayerVehicle() ? (CEntity*)FindPlayerVehicle() : (CEntity*)FindPlayerPed(), 2.0f)) {
				Pad_SetDisablePlayerControls(Pad_GetPad(0), PLAYERCONTROL_GARAGE);
				PLAYER(FindPlayerPed())->m_pWanted->m_bIgnoredByCops = true;
				g->m_eGarageState = GS_CLOSING;
				g->m_bClosingWithoutTargetCar = false;
			}
			break;
		case GS_CLOSING:
			if (g->m_pTarget)
				Garage_ThrowCarsNearDoorOutOfGarage(g, g->m_pTarget);
			// Delegate the closing of the door to the C implementation
			g->m_fDoorPos = Garage_DoorClosedPos(g->m_fDoorPos, (g->m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED), (*Timer_GetTimeStep()));
			if (g->m_fDoorPos == 0.0f) {
				DMAudio_PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
				if (g->m_bClosingWithoutTargetCar)
					g->m_eGarageState = GS_FULLYCLOSED;
				else {
					if (g->m_pTarget) {
						g->m_eGarageState = GS_CLOSEDCONTAINSCAR;
						DestroyVehicleAndDriverAndPassengers(g->m_pTarget);
						g->m_pTarget = nil;
					}
					else {
						g->m_eGarageState = GS_FULLYCLOSED;
					}
					Pad_SetEnablePlayerControls(Pad_GetPad(0), PLAYERCONTROL_GARAGE);
					PLAYER(FindPlayerPed())->m_pWanted->m_bIgnoredByCops = false;
				}
			}
			Garage_UpdateDoorsHeight(g);
			break;
		case GS_FULLYCLOSED:
			if (FindPlayerVehicle() == g->m_pTarget && g->m_pTarget) {
				if (Garage_CalcDistToGarageRectangleSquared(g, 
					EntityPos(FindPlayerVehicle()).x,
					EntityPos(FindPlayerVehicle()).y) < SQR(DISTANCE_TO_ACTIVATE_GARAGE))
					g->m_eGarageState = GS_OPENING;
			}
			break;
		case GS_OPENING:
			// Delegate the opening of the door to the C implementation
			g->m_fDoorPos = Garage_DoorOpenedPos(g->m_fDoorPos, g->m_fDoorHeight, (g->m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED), (*Timer_GetTimeStep()));
			if (g->m_fDoorPos == g->m_fDoorHeight) {
				g->m_eGarageState = GS_OPENED;
				DMAudio_PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
			}
			Garage_UpdateDoorsHeight(g);
			break;
		//case GS_OPENEDCONTAINSCAR:
		//case GS_CLOSEDCONTAINSCAR:
		//case GS_AFTERDROPOFF:
		default:
			break;
		}
		break;
	case GARAGE_COLLECTSPECIFICCARS:
	case GARAGE_COLLECTCARS_1:
	case GARAGE_COLLECTCARS_2:
	case GARAGE_COLLECTCARS_3:
	case GARAGE_COLLECTCARS_4:
		switch (g->m_eGarageState) {
		case GS_OPENED:
			if (FindPlayerVehicle() && Garage_DoesCraigNeedThisCar(g, ENT(FindPlayerVehicle())->m_modelIndex)) {
				g->m_pTarget = FindPlayerVehicle();
				Entity_RegisterReference((CEntity*)g->m_pTarget, (CEntity**)&g->m_pTarget);
			}
			// Delegate the check that the player is far to the C implementation
			if (Garage_PlayerIsFar(PlayerCoors().x, PlayerCoors().y, Garage_GetGarageCenterX(g), Garage_GetGarageCenterY(g), DISTANCE_TO_CLOSE_COLLECTCARS_GARAGE)) {
				g->m_eGarageState = GS_CLOSING;
				g->m_pTarget = nil;
				break;
			}
			if (g->m_pTarget && !FindPlayerVehicle() && Garage_IsEntityEntirelyInside3D(g, g->m_pTarget, 0.0f) &&
				!Garage_IsAnyOtherCarTouchingGarage(g, g->m_pTarget) && Garage_IsEntityEntirelyOutside(g, FindPlayerPed(), 2.0f)) {
#ifdef FIX_BUGS
				if (!(VEH(g->m_pTarget)->m_vehType == VEHICLE_TYPE_CAR) ||
					Damage_GetEngineStatus(&AUTO(g->m_pTarget)->Damage) <= ENGINE_STATUS_ON_FIRE &&
					AUTO(g->m_pTarget)->m_fFireBlowUpTimer == 0.0f) {
#else
				if (Damage_GetEngineStatus(&AUTO(g->m_pTarget)->Damage) <= ENGINE_STATUS_ON_FIRE &&
					AUTO(g->m_pTarget)->m_fFireBlowUpTimer == 0.0f) {
#endif
					if (ENT(g->m_pTarget)->m_status != STATUS_WRECKED) {
						Pad_SetDisablePlayerControls(Pad_GetPad(0), PLAYERCONTROL_GARAGE);
						PLAYER(FindPlayerPed())->m_pWanted->m_bIgnoredByCops = true;
						g->m_eGarageState = GS_CLOSING;
						Camera_SetCameraDirectlyBehindForFollowPed_CamOnAString();
					}
				}
			}
			break;
		case GS_CLOSING:
			if (g->m_pTarget)
				Garage_ThrowCarsNearDoorOutOfGarage(g, g->m_pTarget);
			// Delegate the closing of the door to the C implementation
			g->m_fDoorPos = Garage_DoorClosedPos(g->m_fDoorPos, (g->m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED), (*Timer_GetTimeStep()));
			if (g->m_fDoorPos == 0.0f) {
				g->m_eGarageState = GS_FULLYCLOSED;
				DMAudio_PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
				if (g->m_pTarget) {
					Garage_MarkThisCarAsCollectedForCraig(g, ENT(g->m_pTarget)->m_modelIndex);
					DestroyVehicleAndDriverAndPassengers(g->m_pTarget);
					g->m_pTarget = nil;
					Pad_SetEnablePlayerControls(Pad_GetPad(0), PLAYERCONTROL_GARAGE);
					PLAYER(FindPlayerPed())->m_pWanted->m_bIgnoredByCops = false;
				}
			}
			Garage_UpdateDoorsHeight(g);
			break;
		case GS_FULLYCLOSED:
			if (FindPlayerVehicle() &&
				Garage_CalcSmallestDistToGarageDoorSquared(g, 
					EntityPos(FindPlayerVehicle()).x,
					EntityPos(FindPlayerVehicle()).y
					) < SQR(DISTANCE_TO_ACTIVATE_GARAGE)) {
				if (Garage_DoesCraigNeedThisCar(g, ENT(FindPlayerVehicle())->m_modelIndex)) {
					if (VEH(FindPlayerVehicle())->VehicleCreatedBy == MISSION_VEHICLE)
						Garages_TriggerMessage("GA_1A", -1, 5000, -1); // Come back when you're not so busy...
					else
						g->m_eGarageState = GS_OPENING;
				}
				else {
					if (Garage_HasCraigCollectedThisCar(g, ENT(FindPlayerVehicle())->m_modelIndex))
						Garages_TriggerMessage("GA_20", -1, 5000, -1); // We got more of these than we can shift. Sorry man, no deal.
					else if (VMag(*PlayerInfo_FindPlayerSpeedP()) < MAX_SPEED_TO_SHOW_COLLECTED_MESSAGE)
						Garages_TriggerMessage("GA_19", -1, 5000, -1); // We're not interested in that model.
				}
			}
			g->m_pTarget = nil;
			break;
		case GS_OPENING:
			if (FindPlayerVehicle() && Garage_DoesCraigNeedThisCar(g, ENT(FindPlayerVehicle())->m_modelIndex)) {
				g->m_pTarget = FindPlayerVehicle();
				Entity_RegisterReference((CEntity*)g->m_pTarget, (CEntity**)&g->m_pTarget);
			}
			// Delegate the opening of the door to the C implementation
			g->m_fDoorPos = Garage_DoorOpenedPos(g->m_fDoorPos, g->m_fDoorHeight, (g->m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED), (*Timer_GetTimeStep()));
			if (g->m_fDoorPos == g->m_fDoorHeight) {
				g->m_eGarageState = GS_OPENED;
				DMAudio_PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
			}
			Garage_UpdateDoorsHeight(g);
			break;
		//case GS_OPENEDCONTAINSCAR:
		//case GS_CLOSEDCONTAINSCAR:
		//case GS_AFTERDROPOFF:
		default:
			break;
		}
		break;
	case GARAGE_FORCARTOCOMEOUTOF:
		switch (g->m_eGarageState) {
		case GS_OPENED:
			if (Garage_IsGarageEmpty(g))
				g->m_eGarageState = GS_CLOSING;
			break;
		case GS_CLOSING:
			// Delegate the closing of the door to the C implementation
			g->m_fDoorPos = Garage_DoorClosedPos(g->m_fDoorPos, (g->m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED), (*Timer_GetTimeStep()));
			if (g->m_fDoorPos == 0.0f) {
				g->m_eGarageState = GS_FULLYCLOSED;
				DMAudio_PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
			}
			if (!Garage_IsGarageEmpty(g))
				g->m_eGarageState = GS_OPENING;
			break;
		case GS_FULLYCLOSED:
			break;
		case GS_OPENING:
			// Delegate the opening of the door to the C implementation
			g->m_fDoorPos = Garage_DoorOpenedPos(g->m_fDoorPos, g->m_fDoorHeight, (g->m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED), (*Timer_GetTimeStep()));
			if (g->m_fDoorPos == g->m_fDoorHeight) {
				g->m_eGarageState = GS_OPENED;
				DMAudio_PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
			}
			Garage_UpdateDoorsHeight(g);
			break;
		//case GS_OPENEDCONTAINSCAR:
		//case GS_CLOSEDCONTAINSCAR:
		//case GS_AFTERDROPOFF:
		default:
			break;
		}
		break;
	case GARAGE_CRUSHER:
		break;
	case GARAGE_MISSION_KEEPCAR:
	case GARAGE_MISSION_KEEPCAR_REMAINCLOSED:
		switch (g->m_eGarageState) {
		case GS_OPENED:
			if (Dist2DSqr(PlayerCoors(), Garage_GetGarageCenterX(g), Garage_GetGarageCenterY(g)) > SQR(DISTANCE_TO_CLOSE_MISSION_GARAGE) &&
				!Garage_IsAnyOtherCarTouchingGarage(g, nil)) {
				g->m_eGarageState = GS_CLOSING;
				g->m_bClosingWithoutTargetCar = true;
			}
			else if (g->m_pTarget && g->m_pTarget == FindPlayerVehicle() && Garage_IsStaticPlayerCarEntirelyInside(g) && !Garage_IsAnyCarBlockingDoor(g)) {
				Pad_SetDisablePlayerControls(Pad_GetPad(0), PLAYERCONTROL_GARAGE);
				PLAYER(FindPlayerPed())->m_pWanted->m_bIgnoredByCops = true;
				g->m_eGarageState = GS_CLOSING;
				g->m_bClosingWithoutTargetCar = false;
			}
			break;
		case GS_CLOSING:
			if (g->m_pTarget)
				Garage_ThrowCarsNearDoorOutOfGarage(g, g->m_pTarget);
			// Delegate the closing of the door to the C implementation
			g->m_fDoorPos = Garage_DoorClosedPos(g->m_fDoorPos, (g->m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED), (*Timer_GetTimeStep()));
			if (g->m_fDoorPos == 0.0f) {
				DMAudio_PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
				if (g->m_bClosingWithoutTargetCar)
					g->m_eGarageState = GS_FULLYCLOSED;
				else {
					if (g->m_pTarget) {
						g->m_eGarageState = GS_CLOSEDCONTAINSCAR;
						g->m_nTimeToStartAction = (*Timer_GetTimeInMilliseconds()) + TIME_TO_PROCESS_KEEPCAR_GARAGE;
						g->m_pTarget = nil;
					}
					else
						g->m_eGarageState = GS_FULLYCLOSED;
					Pad_SetEnablePlayerControls(Pad_GetPad(0), PLAYERCONTROL_GARAGE);
					PLAYER(FindPlayerPed())->m_pWanted->m_bIgnoredByCops = false;
				}
			}
			Garage_UpdateDoorsHeight(g);
			break;
		case GS_FULLYCLOSED:
			if (FindPlayerVehicle() == g->m_pTarget && g->m_pTarget &&
				Garage_CalcDistToGarageRectangleSquared(g, 
					EntityPos(FindPlayerVehicle()).x,
					EntityPos(FindPlayerVehicle()).y
					) < SQR(DISTANCE_TO_ACTIVATE_KEEPCAR_GARAGE))
				g->m_eGarageState = GS_OPENING;
			break;
		case GS_OPENING:
			// Delegate the opening of the door to the C implementation
			g->m_fDoorPos = Garage_DoorOpenedPos(g->m_fDoorPos, g->m_fDoorHeight, (g->m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED), (*Timer_GetTimeStep()));
			if (g->m_fDoorPos == g->m_fDoorHeight) {
				g->m_eGarageState = GS_OPENED;
				DMAudio_PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
			}
			Garage_UpdateDoorsHeight(g);
			break;
		case GS_CLOSEDCONTAINSCAR:
			if (g->m_eGarageType == GARAGE_MISSION_KEEPCAR && (*Timer_GetTimeInMilliseconds()) > g->m_nTimeToStartAction)
				g->m_eGarageState = GS_OPENING;
			break;
		//case GS_OPENEDCONTAINSCAR:
		//case GS_AFTERDROPOFF:
		default:
			break;
		}
		break;
	case GARAGE_FOR_SCRIPT_TO_OPEN:
		switch (g->m_eGarageState) {
		case GS_OPENING:
			// Delegate the opening of the door to the C implementation
			g->m_fDoorPos = Garage_DoorOpenedPos(g->m_fDoorPos, g->m_fDoorHeight, (g->m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED), (*Timer_GetTimeStep()));
			if (g->m_fDoorPos == g->m_fDoorHeight) {
				g->m_eGarageState = GS_OPENED;
				DMAudio_PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
			}
			Garage_UpdateDoorsHeight(g);
			break;
		//case GS_OPENED:
		//case GS_CLOSING:
		//case GS_FULLYCLOSED:
		//case GS_OPENEDCONTAINSCAR:
		//case GS_CLOSEDCONTAINSCAR:
		//case GS_AFTERDROPOFF:
		default:
			break;
		}
		break;
	case GARAGE_FOR_SCRIPT_TO_OPEN_AND_CLOSE:
		switch (g->m_eGarageState) {
		case GS_CLOSING:
			// Delegate the closing of the door to the C implementation
			g->m_fDoorPos = Garage_DoorClosedPos(g->m_fDoorPos, (g->m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED), (*Timer_GetTimeStep()));
			if (g->m_fDoorPos == 0.0f) {
				g->m_eGarageState = GS_FULLYCLOSED;
				DMAudio_PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
			}
			Garage_UpdateDoorsHeight(g);
			break;
		case GS_OPENING:
			// Delegate the opening of the door to the C implementation
			g->m_fDoorPos = Garage_DoorOpenedPos(g->m_fDoorPos, g->m_fDoorHeight, (g->m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED), (*Timer_GetTimeStep()));
			if (g->m_fDoorPos == g->m_fDoorHeight) {
				g->m_eGarageState = GS_OPENED;
				DMAudio_PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
			}
			Garage_UpdateDoorsHeight(g);
			break;
		//case GS_OPENED:
		//case GS_FULLYCLOSED:
		//case GS_OPENEDCONTAINSCAR:
		//case GS_CLOSEDCONTAINSCAR:
		//case GS_AFTERDROPOFF:
		default:
			break;
		}
		break;
	case GARAGE_HIDEOUT_ONE:
	case GARAGE_HIDEOUT_TWO:
	case GARAGE_HIDEOUT_THREE:
	case GARAGE_HIDEOUT_FOUR:
	case GARAGE_HIDEOUT_FIVE:
	case GARAGE_HIDEOUT_SIX:
	case GARAGE_HIDEOUT_SEVEN:
	case GARAGE_HIDEOUT_EIGHT:
	case GARAGE_HIDEOUT_NINE:
	case GARAGE_HIDEOUT_TEN:
	case GARAGE_HIDEOUT_ELEVEN:
	case GARAGE_HIDEOUT_TWELVE:
		switch (g->m_eGarageState) {
		case GS_OPENED:
		{
			float distance = Garage_CalcDistToGarageRectangleSquared(g, PlayerCoors().x, PlayerCoors().y);
			// Close car doors either if player is far, or if he is in vehicle and garage is full,
			// or if player is very very far so that we can remove whatever is blocking garage door without him noticing
			if ((distance > SQR(DISTANCE_TO_CLOSE_HIDEOUT_GARAGE_IN_CAR) ||
				!FindPlayerVehicle() && distance > SQR(DISTANCE_TO_CLOSE_HIDEOUT_GARAGE_ON_FOOT)) &&
				!Garage_IsAnyCarBlockingDoor(g))
				g->m_eGarageState = GS_CLOSING;
			else if (FindPlayerVehicle() &&
				Garage_CountCarsWithCenterPointWithinGarage(g, FindPlayerVehicle()) >=
				Garage_FindMaxNumStoredCarsForGarage(g)) {
				g->m_eGarageState = GS_CLOSING;
			}
			else if (distance > SQR(DISTANCE_TO_FORCE_CLOSE_HIDEOUT_GARAGE)) {
				g->m_eGarageState = GS_CLOSING;
				Garage_RemoveCarsBlockingDoorNotInside(g);
			}
			break;
		}
		case GS_CLOSING:
			// Delegate the closing of the door to the C implementation
			g->m_fDoorPos = Garage_DoorClosedPos(g->m_fDoorPos, HIDEOUT_DOOR_SPEED_COEFFICIENT * (g->m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED), (*Timer_GetTimeStep()));
			if (!Garage_IsPlayerOutsideGarage(g))
				g->m_eGarageState = GS_OPENING;
			else if (g->m_fDoorPos == 0.0f) {
				DMAudio_PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
				g->m_eGarageState = GS_FULLYCLOSED;
				Garage_StoreAndRemoveCarsForThisHideout(g, Garages_aCarsInSafeHouses[Garages_FindSafeHouseIndexForGarageType(g->m_eGarageType)], NUM_GARAGE_STORED_CARS);
			}
			Garage_UpdateDoorsHeight(g);
			break;
		case GS_FULLYCLOSED:
		{
			float distance = Garage_CalcDistToGarageRectangleSquared(g, PlayerCoors().x, PlayerCoors().y);
			if (distance < SQR(DISTANCE_TO_OPEN_HIDEOUT_GARAGE_ON_FOOT) ||
				distance < SQR(DISTANCE_TO_OPEN_HIDEOUT_GARAGE_IN_CAR) && FindPlayerVehicle()) {
				if (FindPlayerVehicle() && Garages_CountCarsInHideoutGarage(g->m_eGarageType) >= Garage_FindMaxNumStoredCarsForGarage(g)) {
					if (g->m_pDoor1) {
						if (Dist2DSqr(EntityPos(FindPlayerVehicle()), EntityPos(g->m_pDoor1).x, EntityPos(g->m_pDoor1).y) < SQR(DISTANCE_TO_SHOW_HIDEOUT_MESSAGE) &&
							(*Timer_GetTimeInMilliseconds()) - Garages_LastTimeHelpMessage > TIME_BETWEEN_HIDEOUT_MESSAGES) {
							if (Vehicle_GetAppearance(FindPlayerVehicle()) != VEHICLE_APPEARANCE_HELI && Vehicle_GetAppearance(FindPlayerVehicle()) != VEHICLE_APPEARANCE_PLANE) {
								Hud_SetHelpMessage(Text_Get(&TheText,"GA_21"), false, false); // You cannot store any more cars in this garage.
								Garages_LastTimeHelpMessage = (*Timer_GetTimeInMilliseconds());
							}
						}
					}
				}
				else if (Garage_RestoreCarsForThisHideout(g, Garages_aCarsInSafeHouses[Garages_FindSafeHouseIndexForGarageType(g->m_eGarageType)]))
					g->m_eGarageState = GS_OPENING;
			}
			break;
		}
		case GS_OPENING:
			// Delegate the opening of the door to the C implementation
			g->m_fDoorPos = Garage_DoorOpenedPos(g->m_fDoorPos, g->m_fDoorHeight, HIDEOUT_DOOR_SPEED_COEFFICIENT * (g->m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED), (*Timer_GetTimeStep()));
			if (g->m_fDoorPos == g->m_fDoorHeight) {
				g->m_eGarageState = GS_OPENED;
				DMAudio_PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
			}
			Garage_UpdateDoorsHeight(g);
			break;
		//case GS_OPENEDCONTAINSCAR:
		//case GS_CLOSEDCONTAINSCAR:
		//case GS_AFTERDROPOFF:
		default:
			break;
		}
		break;
	case GARAGE_KEEPS_OPENING_FOR_SPECIFIC_CAR:
		switch (g->m_eGarageState) {
		case GS_OPENED:
			if (Dist2DSqr(PlayerCoors(), Garage_GetGarageCenterX(g), Garage_GetGarageCenterY(g)) > SQR(DISTANCE_TO_CLOSE_MISSION_GARAGE)) {
				if (g->m_pTarget && Garage_IsEntityEntirelyOutside(g, g->m_pTarget, 0.0f) && !Garage_IsAnyOtherCarTouchingGarage(g, nil)) {
					g->m_eGarageState = GS_CLOSING;
					g->m_bClosingWithoutTargetCar = true;
				}
			}
			break;
		case GS_CLOSING:
			if (g->m_pTarget)
				Garage_ThrowCarsNearDoorOutOfGarage(g, g->m_pTarget);
			// Delegate the closing of the door to the C implementation
			g->m_fDoorPos = Garage_DoorClosedPos(g->m_fDoorPos, (g->m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED), (*Timer_GetTimeStep()));
			if (g->m_fDoorPos == 0.0f) {
				g->m_eGarageState = GS_FULLYCLOSED;
				DMAudio_PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
			}
			Garage_UpdateDoorsHeight(g);
			break;
		case GS_FULLYCLOSED:
			if (FindPlayerVehicle() == g->m_pTarget && g->m_pTarget &&
				Garage_CalcDistToGarageRectangleSquared(g, 
					EntityPos(FindPlayerVehicle()).x,
					EntityPos(FindPlayerVehicle()).y
					) < SQR(DISTANCE_TO_ACTIVATE_GARAGE))
				g->m_eGarageState = GS_OPENING;
			break;
		case GS_OPENING:
			// Delegate the opening of the door to the C implementation
			g->m_fDoorPos = Garage_DoorOpenedPos(g->m_fDoorPos, g->m_fDoorHeight, (g->m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED), (*Timer_GetTimeStep()));
			if (g->m_fDoorPos == g->m_fDoorHeight) {
				g->m_eGarageState = GS_OPENED;
				DMAudio_PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
			}
			Garage_UpdateDoorsHeight(g);
			break;
		//case GS_OPENEDCONTAINSCAR:
		//case GS_CLOSEDCONTAINSCAR:
		//case GS_AFTERDROPOFF:
		default:
			break;
		}
		break;
	//case GARAGE_COLLECTORSITEMS:
	//case GARAGE_60SECONDS:
	case GARAGE_FOR_SCRIPT_TO_OPEN_FOR_CAR:
		switch (g->m_eGarageState) {
		case GS_OPENED:
			if (g->m_pTarget && Garage_IsEntityEntirelyInside3D(g, g->m_pTarget, 0.0f) && !Garage_IsAnyCarBlockingDoor(g) && Garage_IsPlayerOutsideGarage(g)) {
				Pad_SetDisablePlayerControls(Pad_GetPad(0), PLAYERCONTROL_GARAGE);
				g->m_eGarageState = GS_CLOSING;
				g->m_bClosingWithoutTargetCar = false;
			}
			break;
		case GS_CLOSING:
			// Delegate the closing of the door to the C implementation
			g->m_fDoorPos = Garage_DoorClosedPos(g->m_fDoorPos, (g->m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED), (*Timer_GetTimeStep()));
			if (g->m_fDoorPos == 0.0f) {
				g->m_eGarageState = GS_FULLYCLOSED;
				DMAudio_PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
				Pad_SetEnablePlayerControls(Pad_GetPad(0), PLAYERCONTROL_GARAGE);
			}
			Garage_UpdateDoorsHeight(g);
			break;
		case GS_FULLYCLOSED:
			break;
		case GS_OPENING:
			// Delegate the opening of the door to the C implementation
			g->m_fDoorPos = Garage_DoorOpenedPos(g->m_fDoorPos, g->m_fDoorHeight, (g->m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED), (*Timer_GetTimeStep()));
			if (g->m_fDoorPos == g->m_fDoorHeight) {
				g->m_eGarageState = GS_OPENED;
				DMAudio_PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
			}
			Garage_UpdateDoorsHeight(g);
			break;
			//case GS_OPENEDCONTAINSCAR:
			//case GS_CLOSEDCONTAINSCAR:
			//case GS_AFTERDROPOFF:
		default:
			break;
		}
	default:
		break;
	}
}

bool Garage_IsStaticPlayerCarEntirelyInside(CGarageData *g)
{
	if (!FindPlayerVehicle())
		return false;
	if (!(VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_CAR) && !(VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_BIKE))
		return false;
	if (PED(FindPlayerPed())->m_nPedState != PED_DRIVING)
		return false;
	if (PED(FindPlayerPed())->m_objective == OBJECTIVE_LEAVE_CAR)
		return false;
	CVehicle* pVehicle = FindPlayerVehicle();
	if (EntityPos(pVehicle).x < g->m_fInfX || EntityPos(pVehicle).x > g->m_fSupX ||
		EntityPos(pVehicle).y < g->m_fInfY || EntityPos(pVehicle).y > g->m_fSupY)
		return false;
	// Delegate the check that the vehicle moves to the C implementation
	if (VehicleLogic_AnySpeedAbove(MOVESPEED(pVehicle).x, MOVESPEED(pVehicle).y, MOVESPEED(pVehicle).z, 0.01f))
		return false;
	if (VMagSqr(MOVESPEED(pVehicle)) > SQR(0.01f))
		return false;
	return Garage_IsEntityEntirelyInside3D(g, pVehicle, 0.0f);
}

bool Garage_IsPointInsideGarage(CGarageData *g, CVector pos)
{
	// Delegate to the C implementation
	return Garage_IsPointInside(g, pos.x, pos.y, pos.z);
}

bool Garage_IsPointInsideGarageMargin(CGarageData *g, CVector pos, float fMargin)
{
	// Delegate to the C implementation
	return Garage_IsPointInsideWithMargin(g, pos.x, pos.y, pos.z, fMargin);
}

bool Garage_IsEntityEntirelyInside3D(CGarageData *g, void *pEntity, float fMargin)
{
	if (EntityPos(pEntity).x < g->m_fInfX - fMargin || EntityPos(pEntity).x > g->m_fSupX + fMargin ||
		EntityPos(pEntity).y < g->m_fInfY - fMargin || EntityPos(pEntity).y > g->m_fSupY + fMargin ||
		EntityPos(pEntity).z < g->m_fInfZ - fMargin || EntityPos(pEntity).z > g->m_fSupZ + fMargin)
		return false;
	CColModel* pColModel = EntityColModel(pEntity);
	for (int i = 0; i < pColModel->numSpheres; i++) {
		CVector pos = MatTimes(pEntity, CV(pColModel->spheres[i].bounds.center));
		float radius = pColModel->spheres[i].bounds.radius;
		if (!Garage_IsPointInsideGarageMargin(g, pos, fMargin - radius))
			return false;
	}
	return true;
}

bool Garage_IsEntityEntirelyOutside(CGarageData *g, void *pEntity, float fMargin)
{
	if (EntityPos(pEntity).x > g->m_fInfX - fMargin && EntityPos(pEntity).x < g->m_fSupX + fMargin &&
		EntityPos(pEntity).y > g->m_fInfY - fMargin && EntityPos(pEntity).y < g->m_fSupY + fMargin)
		return false;
	CColModel* pColModel = EntityColModel(pEntity);
	for (int i = 0; i < pColModel->numSpheres; i++) {
		CVector pos = MatTimes(pEntity, CV(pColModel->spheres[i].bounds.center));
		float radius = pColModel->spheres[i].bounds.radius;
		if (Garage_IsPointInsideGarageMargin(g, pos, fMargin + radius))
			return false;
	}
	return true;
}

bool Garage_IsGarageEmpty(CGarageData *g)
{
	int16 num;
	CEntity* pEntities[16];
	CVector vecInf = V3(g->m_fInfX, g->m_fInfY, g->m_fInfZ); // rouz edit (Claude)
	CVector vecSup = V3(g->m_fSupX, g->m_fSupY, g->m_fSupZ); // rouz edit (Claude)
	World_FindObjectsIntersectingCubeP(&vecInf, &vecSup, &num, 16, pEntities, false, true, true, false, false); // rouz edit (Claude)
	if (num <= 0)
		return true;
	for (int i = 0; i < 16; i++) {
		if (Garage_IsEntityTouching3D(g, pEntities[i]))
			return false;
	}
	return true;
}

bool Garage_IsPlayerOutsideGarage(CGarageData *g)
{
	if (FindPlayerVehicle())
		return Garage_IsEntityEntirelyOutside(g, FindPlayerVehicle(), 0.0f);
	return Garage_IsEntityEntirelyOutside(g, FindPlayerPed(), 0.0f);
}

bool Garage_IsEntityTouching3D(CGarageData *g, void *pEntity)
{
	float radius = Entity_GetBoundRadius(ENT(pEntity));
	if (g->m_fInfX - radius > EntityPos(pEntity).x || g->m_fSupX + radius < EntityPos(pEntity).x ||
		g->m_fInfY - radius > EntityPos(pEntity).y || g->m_fSupY + radius < EntityPos(pEntity).y ||
		g->m_fInfZ - radius > EntityPos(pEntity).z || g->m_fSupZ + radius < EntityPos(pEntity).z)
		return false;
	CColModel* pColModel = EntityColModel(pEntity);
	for (int i = 0; i < pColModel->numSpheres; i++) {
		CVector pos = MatTimes(pEntity, CV(pColModel->spheres[i].bounds.center));
		radius = pColModel->spheres[i].bounds.radius;
		if (Garage_IsPointInsideGarageMargin(g, pos, radius))
			return true;
	}
	return false;
}

bool Garage_EntityHasASphereWayOutsideGarage(CGarageData *g, void *pEntity, float fMargin)
{
	CColModel* pColModel = EntityColModel(pEntity);
	for (int i = 0; i < pColModel->numSpheres; i++) {
		CVector pos = MatTimes(pEntity, CV(pColModel->spheres[i].bounds.center));
		float radius = pColModel->spheres[i].bounds.radius;
		if (!Garage_IsPointInsideGarageMargin(g, pos, fMargin + radius))
			return true;
	}
	return false;
}

bool Garage_IsAnyOtherCarTouchingGarage(CGarageData *g, void *pException)
{
		// Access raw storage through the C store or pool API
	uint32 i = CPool_GetSize(Pools_GetVehiclePool());
		while (i--) {
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
				if (!pVehicle || pVehicle == pException || ENT(pVehicle)->m_status == STATUS_WRECKED)
			continue;
		if (!Garage_IsEntityTouching3D(g, pVehicle))
			continue;
		CColModel* pColModel = EntityColModel(pVehicle);
		for (int i = 0; i < pColModel->numSpheres; i++) {
			CVector pos = MatTimes(pVehicle, CV(pColModel->spheres[i].bounds.center));
			float radius = pColModel->spheres[i].bounds.radius;
			if (Garage_IsPointInsideGarageMargin(g, pos, radius))
				return true;
		}
	}
	return false;
}

void Garage_ThrowCarsNearDoorOutOfGarage(CGarageData *g, void *pException)
{
		// Access raw storage through the C store or pool API
	uint32 i = CPool_GetSize(Pools_GetVehiclePool());
		while (i--) {
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
				if (!pVehicle || pVehicle == pException)
			continue;
		if (!Garage_IsEntityTouching3D(g, pVehicle))
			continue;
		CColModel* pColModel = EntityColModel(pVehicle);
		for (int i = 0; i < pColModel->numSpheres; i++) {
			CVector pos = MatTimes(pVehicle, CV(pColModel->spheres[i].bounds.center));
			float radius = pColModel->spheres[i].bounds.radius;
			if (!Garage_IsPointInsideGarageMargin(g, pos, 0.0f)) {
				CVector vecDirectionAway = V3(EntityPos(pVehicle).x - Garage_GetGarageCenterX(g), EntityPos(pVehicle).y - Garage_GetGarageCenterY(g), 0.0f); // rouz edit (Claude)
				vecDirectionAway = VNormalise(vecDirectionAway); // rouz edit (Claude)
				MOVESPEED(pVehicle) = VAdd(MOVESPEED(pVehicle), VScale(vecDirectionAway, Timer_GetTimeStepInSeconds())); // rouz edit (Claude)
			}
		}
	}
}

bool Garage_IsAnyOtherPedTouchingGarage(CGarageData *g, void *pException)
{
		// Access raw storage through the C store or pool API
	uint32 i = CPool_GetSize(Pools_GetPedPool());
		while (i--) {
				// Access raw storage through the C store or pool API
		CPed* pPed = ((CPed*)CPool_GetSlot(Pools_GetPedPool(), i));
				if (!pPed || pPed == pException)
			continue;
		if (!Garage_IsEntityTouching3D(g, pPed))
			continue;
		CColModel* pColModel = EntityColModel(pException);
		for (int i = 0; i < pColModel->numSpheres; i++) {
			CVector pos = MatTimes(pPed, CV(pColModel->spheres[i].bounds.center));
			float radius = pColModel->spheres[i].bounds.radius;
			if (Garage_IsPointInsideGarageMargin(g, pos, radius))
				return true;
		}
	}
	return false;
}

bool Garage_IsAnyCarBlockingDoor(CGarageData *g)
{
		// Access raw storage through the C store or pool API
	uint32 i = CPool_GetSize(Pools_GetVehiclePool());
		while (i--) {
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
				if (!pVehicle)
			continue;
		if (!Garage_IsEntityTouching3D(g, pVehicle))
			continue;
		CColModel* pColModel = EntityColModel(pVehicle);
		for (int i = 0; i < pColModel->numSpheres; i++) {
			CVector pos = MatTimes(pVehicle, CV(pColModel->spheres[i].bounds.center));
			float radius = pColModel->spheres[i].bounds.radius;
			if (!Garage_IsPointInsideGarageMargin(g, pos, radius))
				return true;
		}
	}
	return false;
}

int32 Garage_CountCarsWithCenterPointWithinGarage(CGarageData *g, void *pException)
{
	int32 total = 0;
		// Access raw storage through the C store or pool API
	uint32 i = CPool_GetSize(Pools_GetVehiclePool());
		while (i--) {
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
				if (!pVehicle || pVehicle == pException)
			continue;
		if (Garage_IsPointInsideGarage(g, EntityPos(pVehicle)))
			total++;
	}
	return total;
}

void Garage_RemoveCarsBlockingDoorNotInside(CGarageData *g)
{
		// Access raw storage through the C store or pool API
	uint32 i = CPool_GetSize(Pools_GetVehiclePool());
		while (i--) {
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
				if (!pVehicle)
			continue;
		if (!Garage_IsEntityTouching3D(g, pVehicle))
			continue;
		if (!Garage_IsPointInsideGarage(g, EntityPos(pVehicle))) {
			if (!VEH(pVehicle)->bIsLocked && VehicleLogic_CanBeDeleted(VEH(pVehicle))) {
				World_Remove((CEntity*)pVehicle);
				// Destroy and release the vehicle without invoking C++ delete.
				Entity_DestructEntity((CEntity*)pVehicle);
								// Access raw storage through the C store or pool API
				CPool_Delete(Pools_GetVehiclePool(), pVehicle);
				#ifndef FIX_BUGS
				return;
#endif
			}
		}
	}
}

void Garages_PrintMessages()
{
	if ((*Timer_GetTimeInMilliseconds()) > Garages_MessageStartTime && (*Timer_GetTimeInMilliseconds()) < Garages_MessageEndTime) {
		Font_DrawFonts();
		Font_SetScale(SCREEN_SCALE_X(1.2f), SCREEN_SCALE_Y(1.5f));
		Font_SetPropOn();
		Font_SetJustifyOff();
		Font_SetBackgroundOff();
#ifdef FIX_BUGS
		Font_SetCentreSize(SCREEN_SCALE_X(DEFAULT_SCREEN_WIDTH - 50));
#else
		Font_SetCentreSize(SCREEN_WIDTH - 50);
#endif
		Font_SetCentreOn();
		Font_SetFontStyle(FONT_LOCALE(FONT_STANDARD));
		Font_SetColor(RGBA_Make(27, 89, 130, 255));
		Font_SetDropShadowPosition(2);
		Font_SetDropColor(RGBA_Make(0, 0, 0, 255));

		float y_offset = SCREEN_SCALE_Y(140.0f);

		if (Garages_MessageNumberInString2 >= 0) {
			Messages_InsertNumberInString(Text_Get(&TheText,Garages_MessageIDString), Garages_MessageNumberInString, Garages_MessageNumberInString2, -1, -1, -1, -1, gUString);
			Font_PrintString(SCREEN_WIDTH / 2, y_offset - SCREEN_SCALE_Y(30.0f), gUString);
		}
		else if (Garages_MessageNumberInString >= 0) {
			Messages_InsertNumberInString(Text_Get(&TheText,Garages_MessageIDString), Garages_MessageNumberInString, -1, -1, -1, -1, -1, gUString);
			Font_PrintString(SCREEN_WIDTH / 2, y_offset - SCREEN_SCALE_Y(30.0f), gUString);
		}
		else {
			Font_PrintString(SCREEN_WIDTH / 2, y_offset, Text_Get(&TheText,Garages_MessageIDString));
		}
	}
}

bool Garages_IsCarSprayable(CVehicle * pVehicle)
{
	switch (ENT(pVehicle)->m_modelIndex) {
	case MI_FIRETRUCK:
	case MI_AMBULAN:
	case MI_POLICE:
	case MI_ENFORCER:
	case MI_BUS:
	case MI_RHINO:
	case MI_BARRACKS:
	case MI_DODO:
	case MI_COACH:
#ifndef GTA_PS2
	case MI_FBIRANCH:
#endif
		return false;
	default:
		break;
	}
	return true;
}

void Garage_UpdateDoorsHeight(CGarageData *g)
{
	Garage_RefreshDoorPointers(g, false);
	if (g->m_pDoor1) {
		(*(CVector*)&MAT(g->m_pDoor1)->px).z = g->m_fDoorPos + g->m_fDoor1Z;
		if (g->m_bRotatedDoor) {
			CVector pos;
			pos.x = g->m_fDoor1X + g->m_fDoorPos * Forward(g->m_pDoor1).y * 5.0f / 6.0f;
			pos.y = g->m_fDoor1Y - g->m_fDoorPos * Forward(g->m_pDoor1).x * 5.0f / 6.0f;
			pos.z = EntityPos(g->m_pDoor1).z;
			SetPos(g->m_pDoor1, pos);
			Garage_BuildRotatedDoorMatrix(g, g->m_pDoor1, g->m_fDoorPos / g->m_fDoorHeight);
		}
		Matrix_UpdateRW(MAT(g->m_pDoor1));
		Entity_UpdateRwFrame((CEntity*)g->m_pDoor1);
	}
	if (g->m_pDoor2) {
		(*(CVector*)&MAT(g->m_pDoor2)->px).z = g->m_fDoorPos + g->m_fDoor2Z;
		if (g->m_bRotatedDoor) {
			CVector pos;
			pos.x = g->m_fDoor2X + g->m_fDoorPos * Forward(g->m_pDoor2).y * 5.0f / 6.0f;
			pos.y = g->m_fDoor2Y - g->m_fDoorPos * Forward(g->m_pDoor2).x * 5.0f / 6.0f;
			pos.z = EntityPos(g->m_pDoor2).z;
			SetPos(g->m_pDoor2, pos);
			Garage_BuildRotatedDoorMatrix(g, g->m_pDoor2, g->m_fDoorPos / g->m_fDoorHeight);
		}
		Matrix_UpdateRW(MAT(g->m_pDoor2));
		Entity_UpdateRwFrame((CEntity*)g->m_pDoor2);
	}
}

void Garage_BuildRotatedDoorMatrix(CGarageData *g, void *pDoor, float fPosition)
{
	// Delegate the up vector to the C implementation
	float doorUp[3];
	Garage_RotatedDoorUp(fPosition, Forward(pDoor).x, Forward(pDoor).y, doorUp);
	CVector up = V3(doorUp[0], doorUp[1], doorUp[2]); // rouz edit (Claude)
	SetRight(pDoor, VCross(up, Forward(pDoor))); // rouz edit (Claude)
	SetUp(pDoor, up); // rouz edit (Claude)
}

void Garage_UpdateCrusherAngle(CGarageData *g)
{
	Garage_RefreshDoorPointers(g, false);
	MatrixMath_SetRotateXOnly(MAT(g->m_pDoor2)->f, TWOPI - g->m_fDoorPos);
	Matrix_UpdateRW(MAT(g->m_pDoor2));
	Entity_UpdateRwFrame((CEntity*)g->m_pDoor2);
}

void Garage_UpdateCrusherShake(CGarageData *g, float X, float Y)
{
	Garage_RefreshDoorPointers(g, false);
	(*(CVector*)&MAT(g->m_pDoor1)->px).x += X;
	(*(CVector*)&MAT(g->m_pDoor1)->px).y += Y;
	Matrix_UpdateRW(MAT(g->m_pDoor1));
	Entity_UpdateRwFrame((CEntity*)g->m_pDoor1);
	(*(CVector*)&MAT(g->m_pDoor1)->px).x -= X;
	(*(CVector*)&MAT(g->m_pDoor1)->px).y -= Y;
	(*(CVector*)&MAT(g->m_pDoor2)->px).x += X;
	(*(CVector*)&MAT(g->m_pDoor2)->px).y += Y;
	Matrix_UpdateRW(MAT(g->m_pDoor2));
	Entity_UpdateRwFrame((CEntity*)g->m_pDoor2);
	(*(CVector*)&MAT(g->m_pDoor2)->px).x -= X;
	(*(CVector*)&MAT(g->m_pDoor2)->px).y -= Y;
}

void Garage_RefreshDoorPointers(CGarageData *g, bool bCreate)
{
	bool bNeedToFindDoorEntities = bCreate || g->m_bRecreateDoorOnNextRefresh;
	g->m_bRecreateDoorOnNextRefresh = false;
	if (g->m_pDoor1) {
		if (g->m_bDoor1IsDummy) {
						// Access raw storage through the C store or pool API
			if (CPool_GetIsFree(Pools_GetDummyPool(), CPool_GetJustIndex_NoFreeAssert(Pools_GetDummyPool(), (void*)g->m_pDoor1)))
							bNeedToFindDoorEntities = true;
			else {
								// Access raw storage through the C store or pool API
				if (g->m_bDoor1PoolIndex != (CPool_GetIndex(Pools_GetDummyPool(), (void*)g->m_pDoor1) & 0x7F))
									bNeedToFindDoorEntities = true;
				if (!Garages_IsModelIndexADoor(ENT(g->m_pDoor1)->m_modelIndex))
					bNeedToFindDoorEntities = true;
			}
		}
		else {
						// Access raw storage through the C store or pool API
			if (CPool_GetIsFree(Pools_GetObjectPool(), CPool_GetJustIndex_NoFreeAssert(Pools_GetObjectPool(), (CObject*)g->m_pDoor1)))
							bNeedToFindDoorEntities = true;
			else {
								// Access raw storage through the C store or pool API
				if (g->m_bDoor1PoolIndex != (CPool_GetIndex(Pools_GetObjectPool(), (CObject*)g->m_pDoor1) & 0x7F))
									bNeedToFindDoorEntities = true;
				if (!Garages_IsModelIndexADoor(ENT(g->m_pDoor1)->m_modelIndex))
					bNeedToFindDoorEntities = true;
			}
		}
	}
	if (g->m_pDoor2) {
		if (g->m_bDoor2IsDummy) {
						// Access raw storage through the C store or pool API
			if (CPool_GetIsFree(Pools_GetDummyPool(), CPool_GetJustIndex_NoFreeAssert(Pools_GetDummyPool(), (void*)g->m_pDoor2)))
							bNeedToFindDoorEntities = true;
			else {
								// Access raw storage through the C store or pool API
				if (g->m_bDoor2PoolIndex != (CPool_GetIndex(Pools_GetDummyPool(), (void*)g->m_pDoor2) & 0x7F))
									bNeedToFindDoorEntities = true;
				if (!Garages_IsModelIndexADoor(ENT(g->m_pDoor2)->m_modelIndex))
					bNeedToFindDoorEntities = true;
			}
		}
		else {
						// Access raw storage through the C store or pool API
			if (CPool_GetIsFree(Pools_GetObjectPool(), CPool_GetJustIndex_NoFreeAssert(Pools_GetObjectPool(), (CObject*)g->m_pDoor2)))
							bNeedToFindDoorEntities = true;
			else {
								// Access raw storage through the C store or pool API
				if (g->m_bDoor2PoolIndex != (CPool_GetIndex(Pools_GetObjectPool(), (CObject*)g->m_pDoor2) & 0x7F))
									bNeedToFindDoorEntities = true;
				if (!Garages_IsModelIndexADoor(ENT(g->m_pDoor2)->m_modelIndex))
					bNeedToFindDoorEntities = true;
			}
		}
	}
	if (bNeedToFindDoorEntities)
		Garage_FindDoorsEntities(g);
}

void Garages_TriggerMessage(const char* text, int16 num1, uint16 time, int16 num2)
{
	if (strcmp(text, Garages_MessageIDString) == 0 &&
		(*Timer_GetTimeInMilliseconds()) >= Garages_MessageStartTime &&
		(*Timer_GetTimeInMilliseconds()) <= Garages_MessageEndTime) {
		if ((*Timer_GetTimeInMilliseconds()) - Garages_MessageStartTime <= 500)
			return;
		Garages_MessageStartTime = (*Timer_GetTimeInMilliseconds()) - 500;
		Garages_MessageEndTime = (*Timer_GetTimeInMilliseconds()) - 500 + time;
	}
	else {
		strcpy(Garages_MessageIDString, text);
		Garages_MessageStartTime = (*Timer_GetTimeInMilliseconds());
		Garages_MessageEndTime = (*Timer_GetTimeInMilliseconds()) + time;
	}
	Garages_MessageNumberInString = num1;
	Garages_MessageNumberInString2 = num2;
}

void Garages_SetTargetCarForMissonGarage(int16 garage, CVehicle* pVehicle)
{
	assert(garage >= 0 && garage < NUM_GARAGES);
	if (pVehicle) {
		Garages_aGarages[garage].m_pTarget = pVehicle;
		Entity_RegisterReference((CEntity*)Garages_aGarages[garage].m_pTarget, (CEntity**)&Garages_aGarages[garage].m_pTarget);
		if (Garages_aGarages[garage].m_eGarageState == GS_CLOSEDCONTAINSCAR)
			Garages_aGarages[garage].m_eGarageState = GS_FULLYCLOSED;
	}
	else
		Garages_aGarages[garage].m_pTarget = nil;
}

bool Garages_HasCarBeenDroppedOffYet(int16 garage)
{
	return Garages_aGarages[garage].m_eGarageState == GS_CLOSEDCONTAINSCAR;
}

void Garages_DeActivateGarage(int16 garage)
{
	Garages_aGarages[garage].m_bDeactivated = true;
}

void Garages_ActivateGarage(int16 garage)
{
	Garages_aGarages[garage].m_bDeactivated = false;
	if (Garages_aGarages[garage].m_eGarageType == GARAGE_FORCARTOCOMEOUTOF && Garages_aGarages[garage].m_eGarageState == GS_FULLYCLOSED)
		Garages_aGarages[garage].m_eGarageState = GS_OPENING;
}

int32 Garages_QueryCarsCollected(int16 garage)
{
	return 0;
}

bool Garages_HasImportExportGarageCollectedThisCar(int16 garage, int8 car)
{
	return Garages_CarTypesCollected[Garages_GetCarsCollectedIndexForGarageType(Garages_aGarages[garage].m_eGarageType)] & (BIT(car));
}

bool Garages_IsGarageOpen(int16 garage)
{
	return Garage_IsOpen(&Garages_aGarages[garage]);
}

bool Garages_IsGarageClosed(int16 garage)
{
	return Garage_IsClosed(&Garages_aGarages[garage]);
}

bool Garages_HasThisCarBeenCollected(int16 garage, uint8 id)
{
	return Garages_aGarages[garage].m_bCollectedCarsState & BIT(id);
}

bool Garage_DoesCraigNeedThisCar(CGarageData *g, int32 mi)
{
	int ct = Garages_GetCarsCollectedIndexForGarageType(g->m_eGarageType);
	for (int i = 0; i < TOTAL_COLLECTCARS_CARS; i++) {
		if (mi == gaCarsToCollectInCraigsGarages[ct][i] || (gaCarsToCollectInCraigsGarages[ct][i] == MI_CHEETAH && mi == MI_VICECHEE))
			return (Garages_CarTypesCollected[ct] & BIT(i)) == 0;
	}
	return false;
}

bool Garage_HasCraigCollectedThisCar(CGarageData *g, int32 mi)
{
	int ct = Garages_GetCarsCollectedIndexForGarageType(g->m_eGarageType);
	for (int i = 0; i < TOTAL_COLLECTCARS_CARS; i++) {
		if (mi == gaCarsToCollectInCraigsGarages[ct][i] || (gaCarsToCollectInCraigsGarages[ct][i] == MI_CHEETAH && mi == MI_VICECHEE))
			return Garages_CarTypesCollected[ct] & BIT(i);
	}
	return false;
}

bool Garage_MarkThisCarAsCollectedForCraig(CGarageData *g, int32 mi)
{
	int ct = Garages_GetCarsCollectedIndexForGarageType(g->m_eGarageType);
	int index;
	for (index = 0; index < TOTAL_COLLECTCARS_CARS; index++) {
		if (mi == gaCarsToCollectInCraigsGarages[ct][index] || (gaCarsToCollectInCraigsGarages[ct][index] == MI_CHEETAH && mi == MI_VICECHEE))
			break;
	}
	if (index >= TOTAL_COLLECTCARS_CARS)
		return false;
	Garages_CarTypesCollected[ct] |= BIT(index);
	World_Players[World_PlayerInFocus].m_nMoney += IMPORT_REWARD;
	for (int i = 0; i < TOTAL_COLLECTCARS_CARS; i++) {
		if ((Garages_CarTypesCollected[ct] & BIT(i)) == 0) {
			Garages_TriggerMessage("GA_13", -1, 5000, -1); // Delivered like a pro. Complete the list and there'll be a bonus for you.
			return false;
		}
	}
	World_Players[World_PlayerInFocus].m_nMoney += IMPORT_ALLCARS_REWARD;
	Garages_TriggerMessage("GA_14", -1, 5000, -1); // All the cars. NICE! Here's a little something.
	return true;
}

void Garage_OpenThisGarage(CGarageData *g)
{
	// Delegate to the C implementation
	Garage_OpenThis(g);
}

void Garage_CloseThisGarage(CGarageData *g)
{
	// Delegate to the C implementation
	Garage_CloseThis(g);
}

float Garage_CalcDistToGarageRectangleSquared(CGarageData *g, float X, float Y)
{
	// Delegate to the C implementation
	return Garage_CalcDistToRectangleSquared(g, X, Y);
}

float Garage_CalcSmallestDistToGarageDoorSquared(CGarageData *g, float X, float Y)
{
	// Delegate to the C implementation
	return Garage_CalcSmallestDistToDoorSquared(g, X, Y);
}

void Garage_FindDoorsEntities(CGarageData *g)
{
	g->m_pDoor1 = nil;
	g->m_pDoor2 = nil;
	// Delegate the range of sectors to the C implementation
	int xstart, xend, ystart, yend;
	World_ClampSectorRange(World_GetSectorIndexX(Garage_GetGarageCenterX(g) - 100.0f), World_GetSectorIndexX(Garage_GetGarageCenterX(g) + 100.0f), NUMSECTORS_X, &xstart, &xend);
	World_ClampSectorRange(World_GetSectorIndexY(Garage_GetGarageCenterY(g) - 100.0f), World_GetSectorIndexY(Garage_GetGarageCenterY(g) + 100.0f), NUMSECTORS_Y, &ystart, &yend);
	assert(xstart <= xend);
	assert(ystart <= yend);

	World_AdvanceCurrentScanCode();

	for (int y = ystart; y <= yend; y++) {
		for (int x = xstart; x <= xend; x++) {
			CSector* s = World_GetSector(x, y);
			Garage_FindDoorsEntitiesSectorList(g, &s->m_lists[ENTITYLIST_OBJECTS], false);
			Garage_FindDoorsEntitiesSectorList(g, &s->m_lists[ENTITYLIST_OBJECTS_OVERLAP], false);
			Garage_FindDoorsEntitiesSectorList(g, &s->m_lists[ENTITYLIST_DUMMIES], true);
			Garage_FindDoorsEntitiesSectorList(g, &s->m_lists[ENTITYLIST_DUMMIES_OVERLAP], true);
		}
	}
	if (g->m_pDoor1 && g->m_pDoor2) {
		//+ rouz edit (Claude)
		float d1x = EntityPos(g->m_pDoor1).x - Garage_GetGarageCenterX(g), d1y = EntityPos(g->m_pDoor1).y - Garage_GetGarageCenterY(g);
		float d2x = EntityPos(g->m_pDoor2).x - Garage_GetGarageCenterX(g), d2y = EntityPos(g->m_pDoor2).y - Garage_GetGarageCenterY(g);
		if (d1x*d2x + d1y*d2y > 0.0f) {
			if (d1x*d1x + d1y*d1y >= d2x*d2x + d2y*d2y) {
		//- rouz edit (Claude)
				g->m_pDoor1 = g->m_pDoor2;
				g->m_bDoor1IsDummy = g->m_bDoor2IsDummy;
			}
			g->m_pDoor2 = nil;
			g->m_bDoor2IsDummy = false;
		}
	}
	if (g->m_pDoor1)
		ENT(g->m_pDoor1)->bUsesCollision = true;
	if (g->m_pDoor2)
		ENT(g->m_pDoor2)->bUsesCollision = true;
}

void Garage_FindDoorsEntitiesSectorList(CGarageData *g, CPtrList *list, bool dummy)
{
	CPtrNode* node;
	for (node = list->first; node; node = node->next) {
		CEntity* pEntity = (CEntity*)node->item;
		if (ENT(pEntity)->m_scanCode == World_GetCurrentScanCode())
			continue;
		ENT(pEntity)->m_scanCode = World_GetCurrentScanCode();
		if (!pEntity || !Garages_IsModelIndexADoor(ENT(pEntity)->m_modelIndex))
			continue;
		if (!Garage_IsPointInsideGarageMargin(g, EntityPos(pEntity), 2.0f))
			continue;
		if (!g->m_pDoor1) {
			g->m_pDoor1 = pEntity;
			g->m_bDoor1IsDummy = dummy;
			if (dummy)
								// Access raw storage through the C store or pool API
				g->m_bDoor1PoolIndex = (CPool_GetIndex(Pools_GetDummyPool(), (void*)pEntity)) & 0x7F;
							else
								// Access raw storage through the C store or pool API
				g->m_bDoor1PoolIndex = (CPool_GetIndex(Pools_GetObjectPool(), (CObject*)pEntity)) & 0x7F;
							continue;
		}
		else {
			g->m_pDoor2 = pEntity;
			g->m_bDoor2IsDummy = dummy;
			if (dummy)
								// Access raw storage through the C store or pool API
				g->m_bDoor2PoolIndex = (CPool_GetIndex(Pools_GetDummyPool(), (void*)pEntity)) & 0x7F;
							else
								// Access raw storage through the C store or pool API
				g->m_bDoor2PoolIndex = (CPool_GetIndex(Pools_GetObjectPool(), (CObject*)pEntity)) & 0x7F;
						}
	}
}

bool Garages_HasResprayHappened(int16 garage)
{
	bool result = Garages_aGarages[garage].m_bResprayHappened;
	Garages_aGarages[garage].m_bResprayHappened = false;
	return result;
}

void Garages_SetGarageDoorToRotate(int16 garage)
{
	if (Garages_aGarages[garage].m_bRotatedDoor)
		return;
	Garages_aGarages[garage].m_bRotatedDoor = true;
	Garages_aGarages[garage].m_fDoorHeight /= 2.0f;
	Garages_aGarages[garage].m_fDoorHeight -= 0.1f;
	Garages_aGarages[garage].m_fDoorPos = Min(Garages_aGarages[garage].m_fDoorHeight, Garages_aGarages[garage].m_fDoorPos);
	Garage_UpdateDoorsHeight(&Garages_aGarages[garage]);
}

void Garages_SetLeaveCameraForThisGarage(int16 garage)
{
	Garages_aGarages[garage].m_bCameraFollowsPlayer = true;
}

bool Garages_IsThisCarWithinGarageArea(int16 garage, CEntity * pCar)
{
	return Garage_IsEntityEntirelyInside3D(&Garages_aGarages[garage], pCar, 0.0f);
}

bool Garages_HasCarBeenCrushed(int32 handle)
{
	return Garages_CrushedCarId == handle;
}



void Garage_StoreAndRemoveCarsForThisHideout(CGarageData *g, CStoredCar* aCars, int32 nMax)
{
	for (int i = 0; i < NUM_GARAGE_STORED_CARS; i++)
		StoredCar_Clear(&aCars[i]);
		// Access raw storage through the C store or pool API
	int i = CPool_GetSize(Pools_GetVehiclePool());
		int index = 0;
	while (i--) {
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
				if (!pVehicle)
			continue;
		if (Garage_IsPointInsideGarage(g, EntityPos(pVehicle))) {
			if (VEH(pVehicle)->VehicleCreatedBy != MISSION_VEHICLE) {
				if (index < Max(NUM_GARAGE_STORED_CARS, nMax) && !Garage_EntityHasASphereWayOutsideGarage(g, pVehicle, 1.0f))
					StoredCar_StoreCar(&aCars[index++], pVehicle);
				PlayerInfo_CancelPlayerEnteringCars(&World_Players[World_PlayerInFocus], pVehicle); // rouz edit (Claude)
				World_Remove((CEntity*)pVehicle);
				// Destroy and release the stored vehicle without invoking C++ delete.
				Entity_DestructEntity((CEntity*)pVehicle);
								// Access raw storage through the C store or pool API
				CPool_Delete(Pools_GetVehiclePool(), pVehicle);
							}
		}
	}
	// why?
	for (i = index; i < NUM_GARAGE_STORED_CARS; i++)
		StoredCar_Clear(&aCars[i]);
}

bool Garage_RestoreCarsForThisHideout(CGarageData *g, CStoredCar* aCars)
{
	for (int i = 0; i < NUM_GARAGE_STORED_CARS; i++) {
		if (StoredCar_HasCar(&aCars[i])) {
			CVehicle* pVehicle = StoredCar_RestoreCar(&aCars[i]);
			if (pVehicle) {
				World_Add((CEntity*)pVehicle);
				StoredCar_Clear(&aCars[i]);
			}
		}
	}
	for (int i = 0; i < NUM_GARAGE_STORED_CARS; i++) {
		if (StoredCar_HasCar(&aCars[i]))
			return false;
	}
	return true;
}

bool Garages_IsPointInAGarageCameraZone(CVector point)
{
#ifdef FIX_BUGS
	for (uint32 i = 0; i < Garages_NumGarages; i++) {
#else
	for (int i = 0; i < NUM_GARAGES; i++) {
#endif
		switch (Garages_aGarages[i].m_eGarageType) {
		case GARAGE_NONE:
			break;
		case GARAGE_COLLECTCARS_1:
		case GARAGE_COLLECTCARS_2:
		case GARAGE_COLLECTCARS_3:
		case GARAGE_COLLECTCARS_4:
			if (Garage_IsPointInsideGarageMargin(&Garages_aGarages[i], point, MARGIN_FOR_CAMERA_COLLECTCARS))
				return true;
			break;
		default:
			if (Garage_IsPointInsideGarageMargin(&Garages_aGarages[i], point, MARGIN_FOR_CAMERA_DEFAULT))
				return true;
			break;
		}
	}
	return false;
}

bool Garages_CameraShouldBeOutside()
{
	return Garages_bCamShouldBeOutisde;
}

void Garages_GivePlayerDetonator()
{
	CPlayerPed* pPed = FindPlayerPed();
	int slot = WeaponInfo_GetWeaponInfo(WEAPONTYPE_DETONATOR)->m_nWeaponSlot;
	//+ rouz edit (Claude)
	Ped_GiveWeapon((CPed*)pPed, WEAPONTYPE_DETONATOR, 1, true);
	PED(pPed)->m_weapons[Ped_GetWeaponSlot((CPed*)pPed, WEAPONTYPE_DETONATOR)].m_eWeaponState = WEAPONSTATE_READY;
	PLAYER(pPed)->m_nSelectedWepSlot = slot;
	if (PED(pPed)->m_storedWeapon != WEAPONTYPE_UNIDENTIFIED)
		PED(pPed)->m_storedWeapon = WEAPONTYPE_DETONATOR;
	//- rouz edit (Claude)
}

float Garages_FindDoorHeightForMI(int32 mi)
{
	return ((CColModel*)ModelRegistry_Collision(ModelRegistry_Get(mi)))->boundingBox.max.z - ((CColModel*)ModelRegistry_Collision(ModelRegistry_Get(mi)))->boundingBox.min.z - 0.1f; // rouz edit (ChatGPT)
}

void Garage_TidyUpGarage(CGarageData *g)
{
		// Access raw storage through the C store or pool API
	uint32 i = CPool_GetSize(Pools_GetVehiclePool());
	#ifdef FIX_BUGS
	while (i--) {
#else
	while (--i) {
#endif
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
				if (pVehicle && ((VEH(pVehicle)->m_vehType == VEHICLE_TYPE_CAR) || (VEH(pVehicle)->m_vehType == VEHICLE_TYPE_BIKE))) {
			if (Garage_IsPointInsideGarage(g, EntityPos(pVehicle))) {
				if (ENT(pVehicle)->m_status == STATUS_WRECKED || Up(pVehicle).z < 0.5f) { // rouz edit (ChatGPT)
					World_Remove((CEntity*)pVehicle);
					// Destroy and release the garage vehicle without invoking C++ delete.
					Entity_DestructEntity((CEntity*)pVehicle);
										// Access raw storage through the C store or pool API
					CPool_Delete(Pools_GetVehiclePool(), pVehicle);
									}
			}
		}
	}
}

void Garage_TidyUpGarageClose(CGarageData *g)
{
		// Access raw storage through the C store or pool API
	uint32 i = CPool_GetSize(Pools_GetVehiclePool());
	#ifdef FIX_BUGS
	while (i--) {
#else
	while (--i) {
#endif
				// Access raw storage through the C store or pool API
		CVehicle* pVehicle = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
				if (!pVehicle)
			continue;
		if ((!(VEH(pVehicle)->m_vehType == VEHICLE_TYPE_CAR) && !(VEH(pVehicle)->m_vehType == VEHICLE_TYPE_BIKE)) || ENT(pVehicle)->m_status != STATUS_WRECKED || !Garage_IsEntityTouching3D(g, pVehicle))
			continue;
		bool bRemove = false;
		if (g->m_eGarageState != GS_FULLYCLOSED) {
			CColModel* pColModel = EntityColModel(pVehicle);
			for (int i = 0; i < pColModel->numSpheres; i++) {
				CVector pos = MatTimes(pVehicle, CV(pColModel->spheres[i].bounds.center));
				float radius = pColModel->spheres[i].bounds.radius;
				if (!Garage_IsPointInsideGarageMargin(g, pos, radius))
					bRemove = true;
			}
		}
		else
			bRemove = true;
		if (bRemove) {
			// no MISSION_VEHICLE check???
			World_Remove((CEntity*)pVehicle);
			// Destroy and release the garage vehicle without invoking C++ delete.
			Entity_DestructEntity((CEntity*)pVehicle);
						// Access raw storage through the C store or pool API
			CPool_Delete(Pools_GetVehiclePool(), pVehicle);
					}
	}
}

void Garages_PlayerArrestedOrDied()
{
	static int GarageToBeTidied = 0; // lol
#ifdef FIX_BUGS
	for (uint32 i = 0; i < Garages_NumGarages; i++) {
#else
	for (int i = 0; i < NUM_GARAGES; i++) {
#endif
		if (Garages_aGarages[i].m_eGarageType != GARAGE_NONE)
			Garage_PlayerArrestedOrDied(&Garages_aGarages[i]);
	}
	Garages_MessageEndTime = 0;
	Garages_MessageStartTime = 0;
}

void Garage_PlayerArrestedOrDied(CGarageData *g)
{
	switch (g->m_eGarageType) {
	case GARAGE_MISSION:
	case GARAGE_COLLECTORSITEMS:
	case GARAGE_COLLECTSPECIFICCARS:
	case GARAGE_COLLECTCARS_1:
	case GARAGE_COLLECTCARS_2:
	case GARAGE_COLLECTCARS_3:
	case GARAGE_FORCARTOCOMEOUTOF:
	case GARAGE_60SECONDS:
	case GARAGE_MISSION_KEEPCAR:
	case GARAGE_FOR_SCRIPT_TO_OPEN:
	case GARAGE_HIDEOUT_ONE:
	case GARAGE_HIDEOUT_TWO:
	case GARAGE_HIDEOUT_THREE:
	case GARAGE_FOR_SCRIPT_TO_OPEN_AND_CLOSE:
	case GARAGE_KEEPS_OPENING_FOR_SPECIFIC_CAR:
	case GARAGE_MISSION_KEEPCAR_REMAINCLOSED:
	case GARAGE_COLLECTCARS_4:
	case GARAGE_FOR_SCRIPT_TO_OPEN_FOR_CAR:
	case GARAGE_HIDEOUT_FOUR:
	case GARAGE_HIDEOUT_FIVE:
	case GARAGE_HIDEOUT_SIX:
	case GARAGE_HIDEOUT_SEVEN:
	case GARAGE_HIDEOUT_EIGHT:
	case GARAGE_HIDEOUT_NINE:
	case GARAGE_HIDEOUT_TEN:
	case GARAGE_HIDEOUT_ELEVEN:
	case GARAGE_HIDEOUT_TWELVE:
		switch (g->m_eGarageState) {
		case GS_OPENED:
		case GS_CLOSING:
		case GS_OPENING:
			g->m_eGarageState = GS_CLOSING;
			break;
		default:
			break;
		}
		break;
	case GARAGE_BOMBSHOP1:
	case GARAGE_BOMBSHOP2:
	case GARAGE_BOMBSHOP3:
	case GARAGE_RESPRAY:
	case GARAGE_CRUSHER:
		switch (g->m_eGarageState) {
		case GS_FULLYCLOSED:
		case GS_CLOSING:
		case GS_OPENING:
			g->m_eGarageState = GS_OPENING;
			break;
		default:
			break;
		}
		break;
	default:
		break;
	}
}

void Garage_CenterCarInGarage(CGarageData *g, void *pVehicle)
{
	if (Garage_IsAnyOtherCarTouchingGarage(g, FindPlayerVehicle()))
		return;
	if (Garage_IsAnyOtherPedTouchingGarage(g, FindPlayerPed()))
		return;
	CVector pos = EntityPos(pVehicle); // rouz edit (Claude)
	float garageX = Garage_GetGarageCenterX(g);
	float garageY = Garage_GetGarageCenterY(g);
	float offsetX = garageX - pos.x;
	float offsetY = garageY - pos.y;
	float offsetZ = pos.z - pos.z;
	float distance = VMag(V3(offsetX, offsetY, offsetZ)); // rouz edit (Claude)
	if (distance < RESPRAY_CENTERING_COEFFICIENT) {
		(*(CVector*)&MAT(pVehicle)->px).x = Garage_GetGarageCenterX(g);
		(*(CVector*)&MAT(pVehicle)->px).y = Garage_GetGarageCenterY(g);
	}
	else {
		(*(CVector*)&MAT(pVehicle)->px).x += offsetX * RESPRAY_CENTERING_COEFFICIENT / distance;
		(*(CVector*)&MAT(pVehicle)->px).y += offsetY * RESPRAY_CENTERING_COEFFICIENT / distance;
	}
	if (!Garage_IsEntityEntirelyInside3D(g, pVehicle, 0.3f))
		SetPos(pVehicle, pos);
}

void Garages_CloseHideOutGaragesBeforeSave()
{
#ifdef FIX_BUGS
	for (uint32 i = 0; i < Garages_NumGarages; i++) {
#else
	for (int i = 0; i < NUM_GARAGES; i++) {
#endif
		if (!Garages_IsThisGarageTypeSafehouse(Garages_aGarages[i].m_eGarageType))
			continue;
		if (Garages_aGarages[i].m_eGarageState != GS_FULLYCLOSED) {
			Garages_aGarages[i].m_eGarageState = GS_FULLYCLOSED;
			Garage_StoreAndRemoveCarsForThisHideout(&Garages_aGarages[i], Garages_aCarsInSafeHouses[Garages_FindSafeHouseIndexForGarageType(Garages_aGarages[i].m_eGarageType)], NUM_GARAGE_STORED_CARS);
			Garage_RemoveCarsBlockingDoorNotInside(&Garages_aGarages[i]);
			Garages_aGarages[i].m_fDoorPos = 0.0f;
			Garage_UpdateDoorsHeight(&Garages_aGarages[i]);
		}
	}
}

int32 Garages_CountCarsInHideoutGarage(uint8 type)
{
	int32 total = 0;
	for (int i = 0; i < NUM_GARAGE_STORED_CARS; i++) {
		total += StoredCar_HasCar(&Garages_aCarsInSafeHouses[Garages_FindSafeHouseIndexForGarageType(type)][i]);
	}
	return total;
}

bool Garages_IsPointWithinHideOutGarage(CVector point)
{
#ifdef FIX_BUGS
	for (uint32 i = 0; i < Garages_NumGarages; i++) {
#else
	for (int i = 0; i < NUM_GARAGES; i++) {
#endif
		switch (Garages_aGarages[i].m_eGarageType) {
		case GARAGE_HIDEOUT_ONE:
		case GARAGE_HIDEOUT_TWO:
		case GARAGE_HIDEOUT_THREE:
		case GARAGE_HIDEOUT_FOUR:
		case GARAGE_HIDEOUT_FIVE:
		case GARAGE_HIDEOUT_SIX:
		case GARAGE_HIDEOUT_SEVEN:
		case GARAGE_HIDEOUT_EIGHT:
		case GARAGE_HIDEOUT_NINE:
		case GARAGE_HIDEOUT_TEN:
		case GARAGE_HIDEOUT_ELEVEN:
		case GARAGE_HIDEOUT_TWELVE:
			if (Garage_IsPointInsideGarage(&Garages_aGarages[i], point))
				return true;
		default: break;
		}
	}
	return false;
}

bool Garages_IsPointWithinAnyGarage(CVector point)
{
#ifdef FIX_BUGS
	for (uint32 i = 0; i < Garages_NumGarages; i++) {
#else
	for (int i = 0; i < NUM_GARAGES; i++) {
#endif
		switch (Garages_aGarages[i].m_eGarageType) {
		case GARAGE_NONE:
			continue;
		default:
			if (Garage_IsPointInsideGarage(&Garages_aGarages[i], point))
				return true;
		}
	}
	return false;
}

void Garages_SetAllDoorsBackToOriginalHeight()
{
#ifdef FIX_BUGS
	for (uint32 i = 0; i < Garages_NumGarages; i++) {
#else
	for (int i = 0; i < NUM_GARAGES; i++) {
#endif
		switch (Garages_aGarages[i].m_eGarageType) {
		case GARAGE_NONE:
			continue;
		default:
			Garage_RefreshDoorPointers(&Garages_aGarages[i], true);
			if (Garages_aGarages[i].m_pDoor1) {
				(*(CVector*)&MAT(Garages_aGarages[i].m_pDoor1)->px).x = Garages_aGarages[i].m_fDoor1X;
				(*(CVector*)&MAT(Garages_aGarages[i].m_pDoor1)->px).y = Garages_aGarages[i].m_fDoor1Y;
				(*(CVector*)&MAT(Garages_aGarages[i].m_pDoor1)->px).z = Garages_aGarages[i].m_fDoor1Z;
				if (Entity_IsObject(ENT(Garages_aGarages[i].m_pDoor1)))
					((CMatrix*)&OBJ(Garages_aGarages[i].m_pDoor1)->m_objectMatrix)->pz = Garages_aGarages[i].m_fDoor1Z;
				if (Garages_aGarages[i].m_bRotatedDoor)
					Garage_BuildRotatedDoorMatrix(&Garages_aGarages[i], Garages_aGarages[i].m_pDoor1, 0.0f);
				Matrix_UpdateRW(MAT(Garages_aGarages[i].m_pDoor1));
				Entity_UpdateRwFrame((CEntity*)Garages_aGarages[i].m_pDoor1);
			}
			if (Garages_aGarages[i].m_pDoor2) {
				(*(CVector*)&MAT(Garages_aGarages[i].m_pDoor2)->px).x = Garages_aGarages[i].m_fDoor2X;
				(*(CVector*)&MAT(Garages_aGarages[i].m_pDoor2)->px).y = Garages_aGarages[i].m_fDoor2Y;
				(*(CVector*)&MAT(Garages_aGarages[i].m_pDoor2)->px).z = Garages_aGarages[i].m_fDoor2Z;
				if (Entity_IsObject(ENT(Garages_aGarages[i].m_pDoor2)))
					((CMatrix*)&OBJ(Garages_aGarages[i].m_pDoor2)->m_objectMatrix)->pz = Garages_aGarages[i].m_fDoor2Z;
				if (Garages_aGarages[i].m_bRotatedDoor)
					Garage_BuildRotatedDoorMatrix(&Garages_aGarages[i], Garages_aGarages[i].m_pDoor2, 0.0f);
				Matrix_UpdateRW(MAT(Garages_aGarages[i].m_pDoor2));
				Entity_UpdateRwFrame((CEntity*)Garages_aGarages[i].m_pDoor2);
			}
		}
	}
}

static void Garage_AssignForSave(CGarageData *self, const CGarageData *other)
{
    // Preserve enclosing member assignment and the stored record padding contract
    self->m_eGarageType = other->m_eGarageType;
    self->m_eGarageState = other->m_eGarageState;
    self->m_nMaxStoredCars = other->m_nMaxStoredCars;
    self->field_2 = other->field_2;
    self->m_bClosingWithoutTargetCar = other->m_bClosingWithoutTargetCar;
    self->m_bDeactivated = other->m_bDeactivated;
    self->m_bResprayHappened = other->m_bResprayHappened;
    self->m_nTargetModelIndex = other->m_nTargetModelIndex;
    self->m_pDoor1 = other->m_pDoor1;
    self->m_pDoor2 = other->m_pDoor2;
    self->m_bDoor1PoolIndex = other->m_bDoor1PoolIndex;
    self->m_bDoor2PoolIndex = other->m_bDoor2PoolIndex;
    self->m_bDoor1IsDummy = other->m_bDoor1IsDummy;
    self->m_bDoor2IsDummy = other->m_bDoor2IsDummy;
    self->m_bRecreateDoorOnNextRefresh = other->m_bRecreateDoorOnNextRefresh;
    self->m_bRotatedDoor = other->m_bRotatedDoor;
    self->m_bCameraFollowsPlayer = other->m_bCameraFollowsPlayer;
    self->m_vecCorner1 = other->m_vecCorner1;
    self->m_fInfZ = other->m_fInfZ;
    self->m_vDir1 = other->m_vDir1;
    self->m_vDir2 = other->m_vDir2;
    self->m_fSupZ = other->m_fSupZ;
    self->m_fDir1Len = other->m_fDir1Len;
    self->m_fDir2Len = other->m_fDir2Len;
    self->m_fInfX = other->m_fInfX;
    self->m_fSupX = other->m_fSupX;
    self->m_fInfY = other->m_fInfY;
    self->m_fSupY = other->m_fSupY;
    self->m_fDoorPos = other->m_fDoorPos;
    self->m_fDoorHeight = other->m_fDoorHeight;
    self->m_fDoor1X = other->m_fDoor1X;
    self->m_fDoor1Y = other->m_fDoor1Y;
    self->m_fDoor2X = other->m_fDoor2X;
    self->m_fDoor2Y = other->m_fDoor2Y;
    self->m_fDoor1Z = other->m_fDoor1Z;
    self->m_fDoor2Z = other->m_fDoor2Z;
    self->m_nTimeToStartAction = other->m_nTimeToStartAction;
    self->m_bCollectedCarsState = other->m_bCollectedCarsState;
    self->m_pTarget = other->m_pTarget;
    StoredCar_Assign(&self->m_sStoredCar, &other->m_sStoredCar);
}

void Garages_Save(uint8 * buf, uint32 * size)
{
//INITSAVEBUF
	*size = 7876; // for some reason it's not actual size again
	//*size = (6 * sizeof(uint32) + TOTAL_COLLECTCARS_GARAGES * sizeof(*CarTypesCollected) + sizeof(uint32) + TOTAL_HIDEOUT_GARAGES * NUM_GARAGE_STORED_CARS * sizeof(CStoredCar) + NUM_GARAGES * sizeof(CGarage));
#if !defined THIS_IS_STUPID && defined COMPATIBLE_SAVES
	memset(buf + 7340, 0, *size - 7340); // garbage data is written otherwise
#endif
	Garages_CloseHideOutGaragesBeforeSave();
		// Transfer save data through the C buffer API with explicit sizes
	WriteSaveBuf(&buf, &Garages_NumGarages, sizeof(Garages_NumGarages));
	{
		// Materialize the saved value with its original serialized type
		uint32 saveValue = (uint32)Garages_BombsAreFree;
		WriteSaveBuf(&buf, &saveValue, sizeof(saveValue));
	}
	{
		// Materialize the saved value with its original serialized type
		uint32 saveValue = (uint32)Garages_RespraysAreFree;
		WriteSaveBuf(&buf, &saveValue, sizeof(saveValue));
	}
	WriteSaveBuf(&buf, &Garages_CarsCollected, sizeof(Garages_CarsCollected));
	WriteSaveBuf(&buf, &Garages_BankVansCollected, sizeof(Garages_BankVansCollected));
	WriteSaveBuf(&buf, &Garages_PoliceCarsCollected, sizeof(Garages_PoliceCarsCollected));
		for (int i = 0; i < TOTAL_COLLECTCARS_GARAGES; i++)
				// Transfer save data through the C buffer API with explicit sizes
		WriteSaveBuf(&buf, &Garages_CarTypesCollected[i], sizeof(Garages_CarTypesCollected[i]));
				// Transfer save data through the C buffer API with explicit sizes
	WriteSaveBuf(&buf, &Garages_LastTimeHelpMessage, sizeof(Garages_LastTimeHelpMessage));
		for (int i = 0; i < NUM_GARAGE_STORED_CARS; i++) {
		for (int j = 0; j < TOTAL_HIDEOUT_GARAGES; j++) {
						// Transfer save data through the C buffer API with explicit sizes
			// Preserve record assignment semantics and compiler padding behavior
			StoredCar_Assign((CStoredCar*)buf, &Garages_aCarsInSafeHouses[j][i]);
			SkipSaveBuf(&buf, sizeof(Garages_aCarsInSafeHouses[j][i]));
					}
	}
	for (int i = 0; i < NUM_GARAGES; i++) {
#ifdef COMPATIBLE_SAVES
				// Transfer save data through the C buffer API with explicit sizes
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_eGarageType, sizeof(Garages_aGarages[i].m_eGarageType));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_eGarageState, sizeof(Garages_aGarages[i].m_eGarageState));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_nMaxStoredCars, sizeof(Garages_aGarages[i].m_nMaxStoredCars));
		WriteSaveBuf(&buf, &Garages_aGarages[i].field_2, sizeof(Garages_aGarages[i].field_2));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_bClosingWithoutTargetCar, sizeof(Garages_aGarages[i].m_bClosingWithoutTargetCar));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_bDeactivated, sizeof(Garages_aGarages[i].m_bDeactivated));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_bResprayHappened, sizeof(Garages_aGarages[i].m_bResprayHappened));
		ZeroSaveBuf(&buf, 1);
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_nTargetModelIndex, sizeof(Garages_aGarages[i].m_nTargetModelIndex));
		ZeroSaveBuf(&buf, 4 + 4);
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_bDoor1PoolIndex, sizeof(Garages_aGarages[i].m_bDoor1PoolIndex));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_bDoor2PoolIndex, sizeof(Garages_aGarages[i].m_bDoor2PoolIndex));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_bDoor1IsDummy, sizeof(Garages_aGarages[i].m_bDoor1IsDummy));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_bDoor2IsDummy, sizeof(Garages_aGarages[i].m_bDoor2IsDummy));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_bRecreateDoorOnNextRefresh, sizeof(Garages_aGarages[i].m_bRecreateDoorOnNextRefresh));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_bRotatedDoor, sizeof(Garages_aGarages[i].m_bRotatedDoor));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_bCameraFollowsPlayer, sizeof(Garages_aGarages[i].m_bCameraFollowsPlayer));
		ZeroSaveBuf(&buf, 1);
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_vecCorner1, sizeof(Garages_aGarages[i].m_vecCorner1));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_fInfZ, sizeof(Garages_aGarages[i].m_fInfZ));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_vDir1, sizeof(Garages_aGarages[i].m_vDir1));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_vDir2, sizeof(Garages_aGarages[i].m_vDir2));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_fSupZ, sizeof(Garages_aGarages[i].m_fSupZ));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_fDir1Len, sizeof(Garages_aGarages[i].m_fDir1Len));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_fDir2Len, sizeof(Garages_aGarages[i].m_fDir2Len));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_fInfX, sizeof(Garages_aGarages[i].m_fInfX));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_fSupX, sizeof(Garages_aGarages[i].m_fSupX));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_fInfY, sizeof(Garages_aGarages[i].m_fInfY));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_fSupY, sizeof(Garages_aGarages[i].m_fSupY));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_fDoorPos, sizeof(Garages_aGarages[i].m_fDoorPos));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_fDoorHeight, sizeof(Garages_aGarages[i].m_fDoorHeight));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_fDoor1X, sizeof(Garages_aGarages[i].m_fDoor1X));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_fDoor1Y, sizeof(Garages_aGarages[i].m_fDoor1Y));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_fDoor2X, sizeof(Garages_aGarages[i].m_fDoor2X));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_fDoor2Y, sizeof(Garages_aGarages[i].m_fDoor2Y));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_fDoor1Z, sizeof(Garages_aGarages[i].m_fDoor1Z));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_fDoor2Z, sizeof(Garages_aGarages[i].m_fDoor2Z));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_nTimeToStartAction, sizeof(Garages_aGarages[i].m_nTimeToStartAction));
		WriteSaveBuf(&buf, &Garages_aGarages[i].m_bCollectedCarsState, sizeof(Garages_aGarages[i].m_bCollectedCarsState));
		ZeroSaveBuf(&buf, 3 + 4);
		ZeroSaveBuf(&buf, sizeof(Garages_aGarages[i].m_sStoredCar));
		#else
				// Transfer save data through the C buffer API with explicit sizes
		// Preserve record assignment semantics and compiler padding behavior
		Garage_AssignForSave((CGarageData*)buf, &Garages_aGarages[i]);
		SkipSaveBuf(&buf, sizeof(Garages_aGarages[i]));
		#endif
	}
//VALIDATESAVEBUF(*size);
}


void Garages_Load(uint8* buf, uint32 size)
{
//INITSAVEBUF
	assert(size == 7876);
	//assert(size == (6 * sizeof(uint32) + TOTAL_COLLECTCARS_GARAGES * sizeof(*CarTypesCollected) + sizeof(uint32) + TOTAL_HIDEOUT_GARAGES * NUM_GARAGE_STORED_CARS * sizeof(CStoredCar) + NUM_GARAGES * sizeof(CGarage)));
	Garages_CloseHideOutGaragesBeforeSave();
		// Transfer save data through the C buffer API with explicit sizes
	ReadSaveBuf(&Garages_NumGarages, &buf, sizeof(Garages_NumGarages));
		int32 tempInt;
		// Transfer save data through the C buffer API with explicit sizes
	ReadSaveBuf(&tempInt, &buf, sizeof(tempInt));
		Garages_BombsAreFree = tempInt ? true : false;
		// Transfer save data through the C buffer API with explicit sizes
	ReadSaveBuf(&tempInt, &buf, sizeof(tempInt));
		Garages_RespraysAreFree = tempInt ? true : false;
		// Transfer save data through the C buffer API with explicit sizes
	ReadSaveBuf(&Garages_CarsCollected, &buf, sizeof(Garages_CarsCollected));
	ReadSaveBuf(&Garages_BankVansCollected, &buf, sizeof(Garages_BankVansCollected));
	ReadSaveBuf(&Garages_PoliceCarsCollected, &buf, sizeof(Garages_PoliceCarsCollected));
		for (int i = 0; i < TOTAL_COLLECTCARS_GARAGES; i++)
				// Transfer save data through the C buffer API with explicit sizes
		ReadSaveBuf(&Garages_CarTypesCollected[i], &buf, sizeof(Garages_CarTypesCollected[i]));
				// Transfer save data through the C buffer API with explicit sizes
	ReadSaveBuf(&Garages_LastTimeHelpMessage, &buf, sizeof(Garages_LastTimeHelpMessage));
		for (int i = 0; i < NUM_GARAGE_STORED_CARS; i++) {
		for (int j = 0; j < TOTAL_HIDEOUT_GARAGES; j++) {
						// Transfer save data through the C buffer API with explicit sizes
			// Preserve record assignment semantics and compiler padding behavior
			StoredCar_Assign(&Garages_aCarsInSafeHouses[j][i], (const CStoredCar*)buf);
			SkipSaveBuf(&buf, sizeof(Garages_aCarsInSafeHouses[j][i]));
					}
	}
	for (int i = 0; i < NUM_GARAGES; i++) {
#ifdef COMPATIBLE_SAVES
				// Transfer save data through the C buffer API with explicit sizes
		ReadSaveBuf(&Garages_aGarages[i].m_eGarageType, &buf, sizeof(Garages_aGarages[i].m_eGarageType));
		ReadSaveBuf(&Garages_aGarages[i].m_eGarageState, &buf, sizeof(Garages_aGarages[i].m_eGarageState));
		ReadSaveBuf(&Garages_aGarages[i].m_nMaxStoredCars, &buf, sizeof(Garages_aGarages[i].m_nMaxStoredCars));
		ReadSaveBuf(&Garages_aGarages[i].field_2, &buf, sizeof(Garages_aGarages[i].field_2));
		ReadSaveBuf(&Garages_aGarages[i].m_bClosingWithoutTargetCar, &buf, sizeof(Garages_aGarages[i].m_bClosingWithoutTargetCar));
		ReadSaveBuf(&Garages_aGarages[i].m_bDeactivated, &buf, sizeof(Garages_aGarages[i].m_bDeactivated));
		ReadSaveBuf(&Garages_aGarages[i].m_bResprayHappened, &buf, sizeof(Garages_aGarages[i].m_bResprayHappened));
		SkipSaveBuf(&buf, 1);
		ReadSaveBuf(&Garages_aGarages[i].m_nTargetModelIndex, &buf, sizeof(Garages_aGarages[i].m_nTargetModelIndex));
		SkipSaveBuf(&buf, 4 + 4);
		ReadSaveBuf(&Garages_aGarages[i].m_bDoor1PoolIndex, &buf, sizeof(Garages_aGarages[i].m_bDoor1PoolIndex));
		ReadSaveBuf(&Garages_aGarages[i].m_bDoor2PoolIndex, &buf, sizeof(Garages_aGarages[i].m_bDoor2PoolIndex));
		ReadSaveBuf(&Garages_aGarages[i].m_bDoor1IsDummy, &buf, sizeof(Garages_aGarages[i].m_bDoor1IsDummy));
		ReadSaveBuf(&Garages_aGarages[i].m_bDoor2IsDummy, &buf, sizeof(Garages_aGarages[i].m_bDoor2IsDummy));
		ReadSaveBuf(&Garages_aGarages[i].m_bRecreateDoorOnNextRefresh, &buf, sizeof(Garages_aGarages[i].m_bRecreateDoorOnNextRefresh));
		ReadSaveBuf(&Garages_aGarages[i].m_bRotatedDoor, &buf, sizeof(Garages_aGarages[i].m_bRotatedDoor));
		ReadSaveBuf(&Garages_aGarages[i].m_bCameraFollowsPlayer, &buf, sizeof(Garages_aGarages[i].m_bCameraFollowsPlayer));
		SkipSaveBuf(&buf, 1);
		ReadSaveBuf(&Garages_aGarages[i].m_vecCorner1, &buf, sizeof(Garages_aGarages[i].m_vecCorner1));
		ReadSaveBuf(&Garages_aGarages[i].m_fInfZ, &buf, sizeof(Garages_aGarages[i].m_fInfZ));
		ReadSaveBuf(&Garages_aGarages[i].m_vDir1, &buf, sizeof(Garages_aGarages[i].m_vDir1));
		ReadSaveBuf(&Garages_aGarages[i].m_vDir2, &buf, sizeof(Garages_aGarages[i].m_vDir2));
		ReadSaveBuf(&Garages_aGarages[i].m_fSupZ, &buf, sizeof(Garages_aGarages[i].m_fSupZ));
		ReadSaveBuf(&Garages_aGarages[i].m_fDir1Len, &buf, sizeof(Garages_aGarages[i].m_fDir1Len));
		ReadSaveBuf(&Garages_aGarages[i].m_fDir2Len, &buf, sizeof(Garages_aGarages[i].m_fDir2Len));
		ReadSaveBuf(&Garages_aGarages[i].m_fInfX, &buf, sizeof(Garages_aGarages[i].m_fInfX));
		ReadSaveBuf(&Garages_aGarages[i].m_fSupX, &buf, sizeof(Garages_aGarages[i].m_fSupX));
		ReadSaveBuf(&Garages_aGarages[i].m_fInfY, &buf, sizeof(Garages_aGarages[i].m_fInfY));
		ReadSaveBuf(&Garages_aGarages[i].m_fSupY, &buf, sizeof(Garages_aGarages[i].m_fSupY));
		ReadSaveBuf(&Garages_aGarages[i].m_fDoorPos, &buf, sizeof(Garages_aGarages[i].m_fDoorPos));
		ReadSaveBuf(&Garages_aGarages[i].m_fDoorHeight, &buf, sizeof(Garages_aGarages[i].m_fDoorHeight));
		ReadSaveBuf(&Garages_aGarages[i].m_fDoor1X, &buf, sizeof(Garages_aGarages[i].m_fDoor1X));
		ReadSaveBuf(&Garages_aGarages[i].m_fDoor1Y, &buf, sizeof(Garages_aGarages[i].m_fDoor1Y));
		ReadSaveBuf(&Garages_aGarages[i].m_fDoor2X, &buf, sizeof(Garages_aGarages[i].m_fDoor2X));
		ReadSaveBuf(&Garages_aGarages[i].m_fDoor2Y, &buf, sizeof(Garages_aGarages[i].m_fDoor2Y));
		ReadSaveBuf(&Garages_aGarages[i].m_fDoor1Z, &buf, sizeof(Garages_aGarages[i].m_fDoor1Z));
		ReadSaveBuf(&Garages_aGarages[i].m_fDoor2Z, &buf, sizeof(Garages_aGarages[i].m_fDoor2Z));
		ReadSaveBuf(&Garages_aGarages[i].m_nTimeToStartAction, &buf, sizeof(Garages_aGarages[i].m_nTimeToStartAction));
		ReadSaveBuf(&Garages_aGarages[i].m_bCollectedCarsState, &buf, sizeof(Garages_aGarages[i].m_bCollectedCarsState));
		SkipSaveBuf(&buf, 3 + 4);
		SkipSaveBuf(&buf, sizeof(Garages_aGarages[i].m_sStoredCar));
		#else
				// Transfer save data through the C buffer API with explicit sizes
		// Preserve record assignment semantics and compiler padding behavior
		Garage_AssignForSave(&Garages_aGarages[i], (const CGarageData*)buf);
		SkipSaveBuf(&buf, sizeof(Garages_aGarages[i]));
		#endif
		Garages_aGarages[i].m_pDoor1 = nil;
		Garages_aGarages[i].m_pDoor2 = nil;
		Garages_aGarages[i].m_pTarget = nil;
		Garages_aGarages[i].m_bRecreateDoorOnNextRefresh = true;
		Garage_RefreshDoorPointers(&Garages_aGarages[i], true);
		if (Garages_aGarages[i].m_eGarageType == GARAGE_CRUSHER)
			Garage_UpdateCrusherAngle(&Garages_aGarages[i]);
		else
			Garage_UpdateDoorsHeight(&Garages_aGarages[i]);
	}
//VALIDATESAVEBUF(size);

	Garages_MessageEndTime = 0;
	Garages_bCamShouldBeOutisde = false;
	Garages_MessageStartTime = 0;
}

bool
Garages_IsModelIndexADoor(uint32 id)
{
	return id == MI_GARAGEDOOR2 ||
		id == MI_GARAGEDOOR3 ||
		id == MI_GARAGEDOOR4 ||
		id == MI_GARAGEDOOR5 ||
		id == MI_GARAGEDOOR6 ||
		id == MI_GARAGEDOOR7 ||
		id == MI_GARAGEDOOR9 ||
		id == MI_GARAGEDOOR10 ||
		id == MI_GARAGEDOOR11 ||
		id == MI_GARAGEDOOR12 ||
		id == MI_GARAGEDOOR13 ||
		id == MI_GARAGEDOOR14 ||
		id == MI_GARAGEDOOR15 ||
		id == MI_GARAGEDOOR16 ||
		id == MI_GARAGEDOOR18 ||
		id == MI_GARAGEDOOR19 ||
		id == MI_GARAGEDOOR20 ||
		id == MI_GARAGEDOOR21 ||
		id == MI_GARAGEDOOR22 ||
		id == MI_GARAGEDOOR23 ||
		id == MI_GARAGEDOOR24 ||
		id == MI_GARAGEDOOR25 ||
		id == MI_GARAGEDOOR26;
}

void Garages_StopCarFromBlowingUp(CAutomobile* pCar)
{
	AUTO(pCar)->m_fFireBlowUpTimer = 0.0f;
	// Delegate the health and the engine of the saved car to the C implementation
	VEH(pCar)->m_fHealth = Garage_SavedHealth(VEH(pCar)->m_fHealth);
	Damage_SetEngineStatus(&AUTO(pCar)->Damage, Garage_SavedEngineStatus(Damage_GetEngineStatus(&AUTO(pCar)->Damage)));
}

bool Garage_Does60SecondsNeedThisCarAtAll(CGarageData *g, int mi)
{
	for (int i = 0; i < ARRAY_SIZE(gaCarsToCollectIn60Seconds); i++) {
		if (gaCarsToCollectIn60Seconds[i] == mi)
			return true;
	}
	return false;
}

bool Garage_Does60SecondsNeedThisCar(CGarageData *g, int mi)
{
	for (int i = 0; i < ARRAY_SIZE(gaCarsToCollectIn60Seconds); i++) {
		if (gaCarsToCollectIn60Seconds[i] == mi)
			return g->m_bCollectedCarsState & BIT(i);
	}
	return false;
}

void Garage_MarkThisCarAsCollectedFor60Seconds(CGarageData *g, int mi)
{
	for (int i = 0; i < ARRAY_SIZE(gaCarsToCollectIn60Seconds); i++) {
		if (gaCarsToCollectIn60Seconds[i] == mi)
			g->m_bCollectedCarsState |= BIT(i);
	}
}

bool Garage_IsPlayerEntirelyInsideGarage(CGarageData *g)
{
	return Garage_IsEntityEntirelyInside3D(g, FindPlayerVehicle() ? (CEntity*)FindPlayerVehicle() : (CEntity*)FindPlayerPed(), 0.0f);
}

//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)

int32_t StoredCar_BackendModelIndex(CVehicle *vehicle)
{
    // Access the remaining native owner through its original operation
    return ENT(vehicle)->m_modelIndex;
}

StoredCarVector StoredCar_BackendPosition(CVehicle *vehicle)
{
    // Access the remaining native owner through its original operation
    const CVector value = EntityPos(vehicle); // rouz edit (Claude)
    const StoredCarVector result = { value.x, value.y, value.z };
    return result;
}

StoredCarVector StoredCar_BackendForward(CVehicle *vehicle)
{
    // Access the remaining native owner through its original operation
    const CVector value = Forward(vehicle); // rouz edit (Claude)
    const StoredCarVector result = { value.x, value.y, value.z };
    return result;
}

uint8_t StoredCar_BackendPrimaryColor(CVehicle *vehicle)
{
    // Access the remaining native owner through its original operation
    return VEH(vehicle)->m_currentColour1;
}

uint8_t StoredCar_BackendSecondaryColor(CVehicle *vehicle)
{
    // Access the remaining native owner through its original operation
    return VEH(vehicle)->m_currentColour2;
}

uint8_t StoredCar_BackendRadioStation(CVehicle *vehicle)
{
    // Access the remaining native owner through its original operation
    return VEH(vehicle)->m_nRadioStation;
}

int8_t StoredCar_BackendVariationA(CVehicle *vehicle)
{
    // Access the remaining native owner through its original operation
    return VEH(vehicle)->m_aExtras[0];
}

int8_t StoredCar_BackendVariationB(CVehicle *vehicle)
{
    // Access the remaining native owner through its original operation
    return VEH(vehicle)->m_aExtras[1];
}

bool StoredCar_BackendBulletProof(CVehicle *vehicle)
{
    // Access the remaining native owner through its original operation
    return ENT(vehicle)->bBulletProof;
}

void StoredCar_BackendSetBulletProof(CVehicle *vehicle, bool value)
{
    // Access the remaining native owner through its original operation
    ENT(vehicle)->bBulletProof = value;
}

bool StoredCar_BackendFireProof(CVehicle *vehicle)
{
    // Access the remaining native owner through its original operation
    return ENT(vehicle)->bFireProof;
}

void StoredCar_BackendSetFireProof(CVehicle *vehicle, bool value)
{
    // Access the remaining native owner through its original operation
    ENT(vehicle)->bFireProof = value;
}

bool StoredCar_BackendExplosionProof(CVehicle *vehicle)
{
    // Access the remaining native owner through its original operation
    return ENT(vehicle)->bExplosionProof;
}

void StoredCar_BackendSetExplosionProof(CVehicle *vehicle, bool value)
{
    // Access the remaining native owner through its original operation
    ENT(vehicle)->bExplosionProof = value;
}

bool StoredCar_BackendCollisionProof(CVehicle *vehicle)
{
    // Access the remaining native owner through its original operation
    return ENT(vehicle)->bCollisionProof;
}

void StoredCar_BackendSetCollisionProof(CVehicle *vehicle, bool value)
{
    // Access the remaining native owner through its original operation
    ENT(vehicle)->bCollisionProof = value;
}

bool StoredCar_BackendMeleeProof(CVehicle *vehicle)
{
    // Access the remaining native owner through its original operation
    return ENT(vehicle)->bMeleeProof;
}

void StoredCar_BackendSetMeleeProof(CVehicle *vehicle, bool value)
{
    // Access the remaining native owner through its original operation
    ENT(vehicle)->bMeleeProof = value;
}

bool StoredCar_BackendIsCar(CVehicle *vehicle)
{
    // Access the remaining native owner through its original operation
    return (VEH(vehicle)->m_vehType == VEHICLE_TYPE_CAR);
}

bool StoredCar_BackendIsBike(CVehicle *vehicle)
{
    // Access the remaining native owner through its original operation
    return (VEH(vehicle)->m_vehType == VEHICLE_TYPE_BIKE);
}

int8_t StoredCar_BackendBombType(CVehicle *vehicle)
{
    // Access the remaining native owner through its original operation
    return VEH(vehicle)->m_bombType;
}

void StoredCar_BackendRequestModel(int32_t model, int32_t flags)
{
    // Access the remaining native owner through its original operation
    Streaming_RequestModel(model, flags); // rouz edit (ChatGPT)
}

bool StoredCar_BackendHasModelLoaded(int32_t model)
{
    // Access the remaining native owner through its original operation
    return Streaming_HasModelLoaded(model); // rouz edit (ChatGPT)
}

CVehicleModelInfo * StoredCar_BackendModelInfo(int32_t model)
{
    // Access the remaining native owner through its original operation
    return (CVehicleModelInfo*)ModelRegistry_Get(model); // rouz edit (Claude)
}

int8_t StoredCar_BackendNumComponents(CVehicleModelInfo *info)
{
    // Access the remaining native owner through its original operation
    return ((VehicleModelInfoC*)info)->m_numComps; // rouz edit (Claude)
}

void StoredCar_BackendSetComponents(int8_t first, int8_t second)
{
    // Access the remaining native owner through its original operation
    VehicleModelInfo_ms_compsToUse[0] = first; // rouz edit (Claude)
    VehicleModelInfo_ms_compsToUse[1] = second; // rouz edit (Claude)
}

CVehicle * StoredCar_BackendAllocateVehicle(void)
{
    // Access the remaining native owner through its original operation
    return (CVehicle*)CPool_New(Pools_GetVehiclePool());
}

void StoredCar_BackendConstructBoat(CVehicle *vehicle, int32_t model)
{
    // Access the remaining native owner through its original operation
    Boat_ConstructInSlot(vehicle, model, RANDOM_VEHICLE); // rouz edit (Claude)
}

void StoredCar_BackendConstructBike(CVehicle *vehicle, int32_t model)
{
    // Access the remaining native owner through its original operation
    Bike_ConstructInSlot(vehicle, model, RANDOM_VEHICLE); // rouz edit (Claude)
}

void StoredCar_BackendConstructAutomobile(CVehicle *vehicle, int32_t model)
{
    // Access the remaining native owner through its original operation
    Automobile_ConstructInSlot(vehicle, model, RANDOM_VEHICLE); // rouz edit (Claude)
}

void StoredCar_BackendSetStanding(CVehicle *vehicle, bool value)
{
    // Access the remaining native owner through its original operation
    BIKE(vehicle)->bIsStanding = value; // rouz edit (Claude)
}

void StoredCar_BackendSetPosition(CVehicle *vehicle, StoredCarVector value)
{
    // Access the remaining native owner through its original operation
    SetPos(vehicle, V3(value.x, value.y, value.z)); // rouz edit (Claude)
}

void StoredCar_BackendSetForward(CVehicle *vehicle, StoredCarVector value)
{
    // Access the remaining native owner through its original operation
    SetForward(vehicle, V3(value.x, value.y, value.z)); // rouz edit (Claude)
}

void StoredCar_BackendSetRight(CVehicle *vehicle, StoredCarVector value)
{
    // Access the remaining native owner through its original operation
    SetRight(vehicle, V3(value.x, value.y, value.z)); // rouz edit (Claude)
}

void StoredCar_BackendSetUp(CVehicle *vehicle, StoredCarVector value)
{
    // Access the remaining native owner through its original operation
    SetUp(vehicle, V3(value.x, value.y, value.z)); // rouz edit (Claude)
}

void StoredCar_BackendSetStatus(CVehicle *vehicle, int32_t status)
{
    // Access the remaining native owner through its original operation
    ENT(vehicle)->m_status = status; // rouz edit (Claude)
}

void StoredCar_BackendClearDriver(CVehicle *vehicle)
{
    // Access the remaining native owner through its original operation
    VEH(vehicle)->pDriver = nil;
}

void StoredCar_BackendSetPrimaryColor(CVehicle *vehicle, int8_t value)
{
    // Access the remaining native owner through its original operation
    VEH(vehicle)->m_currentColour1 = value;
}

void StoredCar_BackendSetSecondaryColor(CVehicle *vehicle, int8_t value)
{
    // Access the remaining native owner through its original operation
    VEH(vehicle)->m_currentColour2 = value;
}

void StoredCar_BackendSetRadioStation(CVehicle *vehicle, int8_t value)
{
    // Access the remaining native owner through its original operation
    VEH(vehicle)->m_nRadioStation = value;
}

void StoredCar_BackendSetFreebies(CVehicle *vehicle, bool value)
{
    // Access the remaining native owner through its original operation
    VEH(vehicle)->bFreebies = value;
}

void StoredCar_BackendSetBombType(CVehicle *vehicle, int8_t value)
{
    // Access the remaining native owner through its original operation
    VEH(vehicle)->m_bombType = value;
}

void StoredCar_BackendSetOwnedByPlayer(CVehicle *vehicle, bool value)
{
    // Access the remaining native owner through its original operation
    VEH(vehicle)->bHasBeenOwnedByPlayer = value;
}

CPed * StoredCar_BackendPlayerPed(void)
{
    // Access the remaining native owner through its original operation
    return (CPed*)FindPlayerPed();
}

void StoredCar_BackendSetBombRigger(CVehicle *vehicle, CPed *ped)
{
    // Access the remaining native owner through its original operation
    VEH(vehicle)->m_pBombRigger = (CEntity*)ped;
}

void StoredCar_BackendUnlock(CVehicle *vehicle)
{
    // Access the remaining native owner through its original operation
    VEH(vehicle)->m_nDoorLock = CARLOCK_UNLOCKED;
}

void StoredCar_BackendAssertFailed(const char *expression, const char *file, unsigned line, const char *function)
{
    // Access the remaining native owner through its original operation
    re3_assert(expression, file, line, function);
}
//- rouz edit (ChatGPT)

//+ rouz edit (Claude)
// Sets how many cars a garage can store, for the C files
void
Garages_SetMaxNumStoredCars(int16 garage, uint8 num)
{
	Garages_SetMaxNumStoredCarsForGarage(garage, num);
}

//+ rouz edit (Claude)
void Garages_OpenGarageC(int16 garage) { Garages_OpenGarage(garage); }
void Garages_CloseGarageC(int16 garage) { Garages_CloseGarage(garage); }
void Garages_SetFreeRespraysC(bool bValue) { Garages_SetFreeResprays(bValue); }
CGarageData *Garages_GetGarageData(int32 index) { return &Garages_aGarages[index]; }
size_t Garages_GetGarageArraySize(void) { return sizeof(Garages_aGarages); } // rouz edit (Claude)
//- rouz edit (Claude)
//- rouz edit (Claude)
