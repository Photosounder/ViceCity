//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#define WITHDINPUT
#include "common.h"
#include "main.h" // rouz edit (Claude)
#include "ModelRegistry.h" // rouz edit (ChatGPT)
#include "crossplatform.h"
#include "platform.h"
#ifdef XINPUT
#include <xinput.h>
#if !defined(PSAPI_VERSION) || (PSAPI_VERSION > 1)
#pragma comment( lib, "Xinput9_1_0.lib" )
#else
#pragma comment( lib, "Xinput.lib" )
#endif
#endif

#include "Pad.h"
#include "PadLogic.h"
#include "InputState_backend.h"
#include "ControllerConfig.h"
#include "Timer.h"
#include "Clock.h"
#include "Frontend.h"
#include "Camera.h"
#include "Game.h"
#include "CutsceneMgr.h"
#include "Font.h"
#include "Hud.h"
#include "Text.h"
#include "Timer.h"
#include "Record.h"
#include "World.h"
#include "Vehicle.h"
#include "Ped.h"
#include "Population.h"
#include "Record.h"
#include "Replay.h"
#include "Weather.h"
#include "Streaming.h"
#include "PathFind.h"
#include "Wanted.h"
#include "WaterLevel.h"
#include "General.h"
#include "Fluff.h"
#include "Gangs.h"
#include "platform.h"
#include "Stats.h"
#include "CarCtrl.h"
#include "TrafficLights.h"
#include "Bike.h"	// rouz edit, added for fixing bikes
#include "PhysicalGravity.h" // rouz edit (Claude)
#include "GameLogic.h"	// rouz edit
#include "Pools.h" // rouz edit (ChatGPT)
#include "Messages.h"	// rouz edit

//+ rouz edit (Claude)
#include "PlayerInfo.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "EntityLogic.h"
#include "PhysicalLayout.h"
#include "Physical.h"
#include "AutomobileLayout.h"
#include "Automobile.h"
#include "VehicleModelInfo.h"
#include "BaseModelInfo.h"
#include "HandlingMgr.h"
#include "VectorMath.h"
#include "MatrixMath.h"
#include "PedLogic.h"
#include "PlayerPed.h"
#include "Sprite2d.h"
#include "Rect.h"
#include "SmokeTrails.h"
#include "ReplayState.h"

// The C views of the entities the cheats change
#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define AUTO(e) (&((CAutomobileStruct*)ENTCHK(e, ENTCHK_AUTO))->automobile) // rouz edit (Claude)
#define MOVESPEED(e) (*(CVector*)&PHYS(e)->m_vecMoveSpeed)
#define TURNSPEED(e) (*(CVector*)&PHYS(e)->m_vecTurnSpeed)
#define PLAYER(e) ((CPlayerPedData*)((CPedStruct*)ENTCHK(e, ENTCHK_PLAYER) + 1)) // rouz edit (Claude)

// Vector helpers in place of the CVector operators
static CVector V3(float x, float y, float z) { CVector v = { x, y, z }; return v; }
static CVector VAdd(CVector a, CVector b) { return V3(a.x+b.x, a.y+b.y, a.z+b.z); }
static CVector VScale(CVector a, float f) { return V3(a.x*f, a.y*f, a.z*f); }
static CVector VSub(CVector a, CVector b) { return V3(a.x-b.x, a.y-b.y, a.z-b.z); }
static float VMag(CVector a) { return Sqrt(a.x*a.x + a.y*a.y + a.z*a.z); }
static float VMag2D(CVector a) { return Sqrt(a.x*a.x + a.y*a.y); }
static float VHeading(CVector a) { return Atan2(-a.x, a.y); }

// The matrix rows of an entity
static CVector EntityPos(void *e) { CMatrix *m = MAT(e); return V3(m->px, m->py, m->pz); }
static CVector Forward(void *e) { CMatrix *m = MAT(e); return V3(m->fx, m->fy, m->fz); }
static void SetPos(void *e, CVector v) { CMatrix *m = MAT(e); m->px = v.x; m->py = v.y; m->pz = v.z; }

// A solid rectangle from a rectangle and a colour taken by value
static void PadDrawSolidRect(CRect r, CRGBA col) { Sprite2d_DrawSolidRect(&r, Sprite_ColourRef(&col.r, &col.g, &col.b, &col.a)); }

// Defined in main.cpp
void command_warp_player_from_car_to_coord(CPlayerPed *ped, CVector pos, CVector speed);
//- rouz edit (Claude)

#ifdef GTA_PS2
#include "eetypes.h"
#include "libpad.h"
#endif

CPad Pads[MAX_PADS];
#ifdef GTA_PS2
u_long128 pad_dma_buf[scePadDmaBufferMax] __attribute__((aligned(64)));
u_long128 pad2_dma_buf[scePadDmaBufferMax] __attribute__((aligned(64)));
#endif



#ifdef GTA_PS2
unsigned char act_direct[6];
unsigned char act_align[6];
#endif



//+ rouz edit (Claude)
// The static initialisation that Pad.cpp did with C++ initialisers
#if !defined(_MSC_VER) && (defined(__GNUC__) || defined(__clang__))
static void Pad_InitialiseGlobal(void) __attribute__((constructor));
#endif
static void Pad_InitialiseGlobal(void)
{
	// Clear the mouse states
	MouseControllerState_Init(&Input_oldMouseState);
	MouseControllerState_Init(&Input_newMouseState);
	MouseControllerState_Init(&Input_tempMouseState);

	// Construct ControlsManager, now a C struct
	ControllerConfig_Construct(&ControlsManager);
}
#if defined(_MSC_VER)
#pragma section(".CRT$XCU",read)
__declspec(allocate(".CRT$XCU")) void (__cdecl *const Pad_globalInitializer)(void)=Pad_InitialiseGlobal;
#if defined(_M_IX86)
#pragma comment(linker,"/include:_Pad_globalInitializer")
#else
#pragma comment(linker,"/include:Pad_globalInitializer")
#endif
#elif !defined(__GNUC__) && !defined(__clang__)
#error "Register Pad_InitialiseGlobal with the platform C runtime startup"
#endif
//- rouz edit (Claude)

#ifdef DETECT_PAD_INPUT_SWITCH
#endif

_TODO("gbFastTime");


#ifdef WALLCLIMB_CHEAT
extern bool gGravityCheat; // rouz edit (Claude): defined in Physical.c
#endif

void SpecialCarCheats()
{
	if ( !Vehicle_bCheat9 )
	{
		((VehicleModelInfoC*)ModelRegistry_Get(MI_INFERNUS))->m_wheelScale *= 1.3f; // rouz edit (ChatGPT)
		((VehicleModelInfoC*)ModelRegistry_Get(MI_CHEETAH))->m_wheelScale *= 1.3f; // rouz edit (ChatGPT)
		((VehicleModelInfoC*)ModelRegistry_Get(MI_PHEONIX))->m_wheelScale *= 1.3f; // rouz edit (ChatGPT)
		((VehicleModelInfoC*)ModelRegistry_Get(MI_DELUXO))->m_wheelScale *= 1.3f; // rouz edit (ChatGPT)
		(&mod_HandlingManager.HandlingData[HANDLING_LANDSTAL])->Transmission.fEngineAcceleration *= 2.0f;
		(&mod_HandlingManager.HandlingData[HANDLING_PATRIOT])->Transmission.fEngineAcceleration *= 2.0f;
		(&mod_HandlingManager.HandlingData[HANDLING_BOBCAT])->Transmission.fEngineAcceleration *= 2.0f;
		(&mod_HandlingManager.HandlingData[HANDLING_BFINJECT])->Transmission.fEngineAcceleration *= 2.0f;
		(&mod_HandlingManager.HandlingData[HANDLING_RANCHER])->Transmission.fEngineAcceleration *= 2.0f;
		(&mod_HandlingManager.HandlingData[HANDLING_DESPERAD])->Transmission.fEngineAcceleration *= 2.0f;
		(&mod_HandlingManager.HandlingData[HANDLING_DELUXO])->Transmission.fEngineAcceleration *= 2.0f;

		(&mod_HandlingManager.HandlingData[HANDLING_BAGGAGE])->Transmission.fEngineAcceleration *= 2.0f;
		(&mod_HandlingManager.HandlingData[HANDLING_BAGGAGE])->Transmission.fMaxVelocity *= 2.0f;
		Transmission_InitGearRatios(&(&mod_HandlingManager.HandlingData[HANDLING_BAGGAGE])->Transmission);

		(&mod_HandlingManager.HandlingData[HANDLING_GOLFCART])->Transmission.fEngineAcceleration *= 2.0f;
		(&mod_HandlingManager.HandlingData[HANDLING_GOLFCART])->Transmission.fMaxVelocity *= 2.0f;
		Transmission_InitGearRatios(&(&mod_HandlingManager.HandlingData[HANDLING_GOLFCART])->Transmission);

		(&mod_HandlingManager.HandlingData[HANDLING_STINGER])->fCollisionDamageMultiplier *= 0.25f;
		(&mod_HandlingManager.HandlingData[HANDLING_STINGER])->fMass *= 2.5f;
		(&mod_HandlingManager.HandlingData[HANDLING_STINGER])->fTurnMass *= 4.0f;

		(&mod_HandlingManager.HandlingData[HANDLING_BANSHEE])->fCollisionDamageMultiplier *= 0.25f;
		(&mod_HandlingManager.HandlingData[HANDLING_BANSHEE])->fMass *= 2.5f;
		(&mod_HandlingManager.HandlingData[HANDLING_BANSHEE])->fTurnMass *= 4.0f;

		(&mod_HandlingManager.HandlingData[HANDLING_SABRETUR])->fCollisionDamageMultiplier *= 0.25f;
		(&mod_HandlingManager.HandlingData[HANDLING_SABRETUR])->fMass *= 2.5f;
		(&mod_HandlingManager.HandlingData[HANDLING_SABRETUR])->fTurnMass *= 4.0f;

		(&mod_HandlingManager.HandlingData[HANDLING_COMET])->fCollisionDamageMultiplier *= 0.25f;
		(&mod_HandlingManager.HandlingData[HANDLING_COMET])->fMass *= 2.5f;
		(&mod_HandlingManager.HandlingData[HANDLING_COMET])->fTurnMass *= 4.0f;

		(&mod_HandlingManager.HandlingData[HANDLING_DELUXO])->fCollisionDamageMultiplier *= 0.25f;
		(&mod_HandlingManager.HandlingData[HANDLING_DELUXO])->fMass *= 2.5f;
		(&mod_HandlingManager.HandlingData[HANDLING_DELUXO])->fTurnMass *= 4.0f;
		Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);
		Vehicle_bCheat9 = true;
		Input_playerHasCheated = true; // rouz edit (ChatGPT)
	}
}

void PickUpChicksCheat()
{
	if ( FindPlayerVehicle() && ((VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_CAR) || (VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_BIKE)) )
	{
		CVehicle *vehicle = FindPlayerVehicle();
		if ( (VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_BIKE) )
		{
			if ( VEH(vehicle)->pPassengers[0] )
				Ped_SetObjectiveEntity((CPed*)VEH(vehicle)->pPassengers[0], OBJECTIVE_LEAVE_CAR, vehicle);
		}
		CPed* someoneElse = (CPed*)World_TestSphereAgainstWorld(EntityPos(vehicle), 6.0f, (CEntity*)FindPlayerPed(), false, false, true, false, false, false);
		if ( someoneElse && PED(someoneElse)->m_nPedState != PED_DRIVING )
		{
			Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);
			Ped_SetObjectiveEntity((CPed*)someoneElse, OBJECTIVE_ENTER_CAR_AS_PASSENGER, vehicle);
		}
	}
}

void WeaponCheat1()
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT2"), true, false);

	Streaming_RequestModel(MI_BRASS_KNUCKLES, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_RequestModel(MI_BASEBALL_BAT, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_RequestModel(MI_MOLOTOV, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_RequestModel(MI_COLT45, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_RequestModel(MI_SHOTGUN, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_RequestModel(MI_TEC9, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_RequestModel(MI_RUGER, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_RequestModel(MI_SNIPERRIFLE, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_RequestModel(MI_FLAMETHROWER, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_LoadAllRequestedModels(false);

	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_BRASSKNUCKLE, 1, true);
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_BASEBALLBAT, 1, true);
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_MOLOTOV, 10, true);
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_COLT45, 100, true);
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_SHOTGUN, 50, true);
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_TEC9, 150, true);
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_RUGER, 120, true);
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_SNIPERRIFLE, 25, true);
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_FLAMETHROWER, 200, true);

	Streaming_SetModelIsDeletable(MI_BRASS_KNUCKLES); // rouz edit (ChatGPT)
	Streaming_SetModelIsDeletable(MI_BASEBALL_BAT); // rouz edit (ChatGPT)
	Streaming_SetModelIsDeletable(MI_MOLOTOV); // rouz edit (ChatGPT)
	Streaming_SetModelIsDeletable(MI_COLT45); // rouz edit (ChatGPT)
	Streaming_SetModelIsDeletable(MI_SHOTGUN); // rouz edit (ChatGPT)
	Streaming_SetModelIsDeletable(MI_TEC9); // rouz edit (ChatGPT)
	Streaming_SetModelIsDeletable(MI_RUGER); // rouz edit (ChatGPT)
	Streaming_SetModelIsDeletable(MI_SNIPERRIFLE); // rouz edit (ChatGPT)
	Streaming_SetModelIsDeletable(MI_FLAMETHROWER); // rouz edit (ChatGPT)
#ifdef MOBILE_IMPROVEMENTS
	if (FindPlayerVehicle()) {
		FindPlayerPed()->RemoveWeaponWhenEnteringVehicle();
	}
#endif
}

void WeaponCheat2()
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT2"), true, false);

	Streaming_RequestModel(MI_KATANA, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_RequestModel(MI_GRENADE, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_RequestModel(MI_BOMB, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_RequestModel(MI_PYTHON, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_RequestModel(MI_STUBBY_SHOTGUN, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_RequestModel(MI_SILENCEDINGRAM, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_RequestModel(MI_M4, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_RequestModel(MI_LASERSCOPE, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_RequestModel(MI_ROCKETLAUNCHER, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_LoadAllRequestedModels(false);

#ifdef FIX_BUGS
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_KATANA, 1, true);
#else
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_KATANA, 0, true);
#endif
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_DETONATOR_GRENADE, 10, true);
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_PYTHON, 40, true);
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_STUBBY_SHOTGUN, 25, true);
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_SILENCED_INGRAM, 100, true);
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_M4, 150, true);
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_LASERSCOPE, 21, true);
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_ROCKETLAUNCHER, 5, true);

	Streaming_SetModelIsDeletable(MI_KATANA); // rouz edit (ChatGPT)
	Streaming_SetModelIsDeletable(MI_GRENADE); // rouz edit (ChatGPT)
	Streaming_SetModelIsDeletable(MI_BOMB); // rouz edit (ChatGPT)
	Streaming_SetModelIsDeletable(MI_PYTHON); // rouz edit (ChatGPT)
	Streaming_SetModelIsDeletable(MI_STUBBY_SHOTGUN); // rouz edit (ChatGPT)
	Streaming_SetModelIsDeletable(MI_SILENCEDINGRAM); // rouz edit (ChatGPT)
	Streaming_SetModelIsDeletable(MI_M4); // rouz edit (ChatGPT)
	Streaming_SetModelIsDeletable(MI_LASERSCOPE); // rouz edit (ChatGPT)
	Streaming_SetModelIsDeletable(MI_ROCKETLAUNCHER); // rouz edit (ChatGPT)
#ifdef MOBILE_IMPROVEMENTS
	if (FindPlayerVehicle()) {
		FindPlayerPed()->RemoveWeaponWhenEnteringVehicle();
	}
#endif
}

void WeaponCheat3()
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT2"), true, false);

	Streaming_RequestModel(MI_CHAINSAW, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_RequestModel(MI_GRENADE, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_RequestModel(MI_PYTHON, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_RequestModel(MI_SPAS12_SHOTGUN, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_RequestModel(MI_MP5, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_RequestModel(MI_M4, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_RequestModel(MI_LASERSCOPE, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_RequestModel(MI_MINIGUN, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_RequestModel(MI_MINIGUN2, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_LoadAllRequestedModels(false);

#ifdef FIX_BUGS
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_CHAINSAW, 1, true);
#else
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_CHAINSAW, 0, true);
#endif
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_GRENADE, 10, true);
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_PYTHON, 40, true);
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_SPAS12_SHOTGUN, 30, true);
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_MP5, 100, true);
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_M4, 150, true);
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_LASERSCOPE, 21, true);
	Ped_GiveWeapon((CPed*)FindPlayerPed(), WEAPONTYPE_MINIGUN, 500, true);

	Streaming_SetModelIsDeletable(MI_CHAINSAW); // rouz edit (ChatGPT)
	Streaming_SetModelIsDeletable(MI_GRENADE); // rouz edit (ChatGPT)
	Streaming_SetModelIsDeletable(MI_PYTHON); // rouz edit (ChatGPT)
	Streaming_SetModelIsDeletable(MI_SPAS12_SHOTGUN); // rouz edit (ChatGPT)
	Streaming_SetModelIsDeletable(MI_MP5); // rouz edit (ChatGPT)
	Streaming_SetModelIsDeletable(MI_M4); // rouz edit (ChatGPT)
	Streaming_SetModelIsDeletable(MI_LASERSCOPE); // rouz edit (ChatGPT)
	Streaming_SetModelIsDeletable(MI_MINIGUN); // rouz edit (ChatGPT)
	Streaming_SetModelIsDeletable(MI_MINIGUN2); // rouz edit (ChatGPT)

#ifdef MOBILE_IMPROVEMENTS
	if (FindPlayerVehicle()) {
		FindPlayerPed()->RemoveWeaponWhenEnteringVehicle();
	}
#endif
}

void HealthCheat()
{
	// rouz edit
	if (FindPlayerPed()==NULL)
		return;

	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT3"), true, false);
	PED(FindPlayerPed())->m_fHealth = World_Players[0].m_nMaxHealth;
	if (FindPlayerVehicle()) {
		VEH(FindPlayerVehicle())->m_fHealth = 1000.0f;
		if (VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_CAR) {
			Damage_SetEngineStatus(&AUTO(FindPlayerVehicle())->Damage, 0);
			for (int32 i = 0; i < 4; i++)
				Damage_SetWheelStatus(&AUTO(FindPlayerVehicle())->Damage, i, WHEEL_STATUS_OK);
		}
	}
}

// TODO(Miami): this is HELLA different on mobile, although it mostly has debug oriented things like player exiting it's current car and enters spawned one etc.
void VehicleCheat(int model)
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);
	Streaming_RequestModel(model, STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
	Streaming_LoadAllRequestedModels(false);
	if (Streaming_modelInfo[model].m_loadState == STREAMSTATE_LOADED) { // rouz edit (ChatGPT)
		Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);

		if (!(Streaming_modelInfo[model].m_loadState & STREAMFLAGS_DONT_REMOVE)) { // rouz edit (ChatGPT)
			Streaming_SetModelIsDeletable(model); // rouz edit (ChatGPT)
			Streaming_SetModelTxdIsDeletable(model); // rouz edit (ChatGPT)
		}

		CVector playerCoors;
		PlayerInfo_GetPlayerCoors(&playerCoors); // rouz edit (Claude)
		int32 node = PathFind_FindNodeClosestToCoors(&playerCoors, PATH_CAR, 100.0f); // rouz edit (Claude)
		if (node < 0) return;

#ifdef FIX_BUGS
//+ rouz edit (ChatGPT)
		// Allocate the cheat vehicle without invoking C++ new.
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CAutomobile* vehicle = (CAutomobile*)((CVehicle*)CPool_New(Pools_GetVehiclePool()));
		//- rouz edit (ChatGPT)
		if (vehicle)
			Automobile_Construct(vehicle, model, RANDOM_VEHICLE); // rouz edit (Claude)
//- rouz edit (ChatGPT)
#else
//+ rouz edit (ChatGPT)
		// Allocate the cheat vehicle without invoking C++ new.
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CAutomobile* vehicle = (CAutomobile*)((CVehicle*)CPool_New(Pools_GetVehiclePool()));
		//- rouz edit (ChatGPT)
		if (vehicle)
			Automobile_Construct(vehicle, model, MISSION_VEHICLE); // rouz edit (Claude)
//- rouz edit (ChatGPT)
#endif
		if (vehicle != nil) {
			CVector pos;
			PathFind_GetNodePosition(node, &pos); // rouz edit (Claude)
			pos.z += 4.0f;
			SetPos(vehicle, pos);
			Placeable_SetOrientation(Entity_GetPlaceable((CEntity*)vehicle), 0.0f, 0.0f, DEGTORAD(200.0f));

			ENT(vehicle)->m_status = STATUS_ABANDONED;
			VEH(vehicle)->m_nDoorLock = CARLOCK_UNLOCKED;
			World_Add((CEntity*)vehicle); // rouz edit (Claude)
		}
	}
	Stats_CheatedCount += 1000;
	Input_playerHasCheated = true; // rouz edit (ChatGPT)
}


void BlowUpCarsCheat()
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);

	//+ rouz edit (ChatGPT)
	// Access raw storage through the C store or pool API
	int i = CPool_GetSize(Pools_GetVehiclePool());
	//- rouz edit (ChatGPT)
	while (i-- > 0) {
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		CVehicle *veh = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i)); // rouz edit (Claude)
		if (veh) // rouz edit (Claude)
		//- rouz edit (ChatGPT)
			Vehicle_BlowUpCar((CVehicle*)veh, nil);
	}
}

void ChangePlayerCheat()
{
	// I don't know wtf is going on in here...
	int modelId, anotherModelId;

	if (Ped_IsPedInControl((CEntity*)FindPlayerPed()) && ModelRegistry_Find("player", 0, MODELINFOSIZE-1, nil)) { // rouz edit (ChatGPT)
		Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);
		CPlayerPed *ped = FindPlayerPed();
		AssocGroupId AnimGrp = PED(ped)->m_animGroup;
		do
		{
			do {
				modelId = General_GetRandomNumberInRangeInt(0, MI_PGA);
				anotherModelId = modelId+1;
			} while (!(ModelRegistry_Get(anotherModelId))); // rouz edit (ChatGPT)
		} while (anotherModelId >= MI_SPECIAL01 && anotherModelId <= MI_SPECIAL04 || modelId == MI_TAXI_D);

		uint8 flags = Streaming_modelInfo[anotherModelId].m_flags; // rouz edit (ChatGPT)
		Entity_DeleteRwObject((CEntity*)ped);
		Streaming_RequestModel(anotherModelId, STREAMFLAGS_DEPENDENCY| STREAMFLAGS_DONT_REMOVE); // rouz edit (ChatGPT)
		Streaming_LoadAllRequestedModels(false);
		ENT(ped)->m_modelIndex = -1;
		Entity_SetModelIndex((CEntity*)ped, anotherModelId);
		PED(ped)->m_animGroup = AnimGrp;
		if (modelId != -1) {
			if (!(flags & STREAMFLAGS_DONT_REMOVE))
				Streaming_SetModelIsDeletable(anotherModelId); // rouz edit (ChatGPT)
		}
	}
}

void ChangePlayerModel(const char* name) {
	if (!FindPlayerVehicle()) {
		PlayerPed_Undress(FindPlayerPed(), name);
		Streaming_LoadAllRequestedModels(0);
		PlayerPed_Dress(FindPlayerPed());
	}
}

void MayhemCheat()
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);
	for (int i = PEDTYPE_CIVMALE; i < PEDTYPE_SPECIAL; i++)
		PedType_SetThreats(i, PED_FLAG_PLAYER1 | PED_FLAG_PLAYER2 | PED_FLAG_PLAYER3 | PED_FLAG_PLAYER4 |
			PED_FLAG_CIVMALE | PED_FLAG_CIVFEMALE | PED_FLAG_COP | PED_FLAG_GANG1 |
			PED_FLAG_GANG2 | PED_FLAG_GANG3 | PED_FLAG_GANG4 | PED_FLAG_GANG5 |
			PED_FLAG_GANG6 | PED_FLAG_GANG7 | PED_FLAG_GANG8 | PED_FLAG_GANG9 |
			PED_FLAG_EMERGENCY | PED_FLAG_PROSTITUTE | PED_FLAG_CRIMINAL | PED_FLAG_SPECIAL );
	Stats_CheatedCount += 1000;
	Input_playerHasCheated = true; // rouz edit (ChatGPT)
}

void EverybodyAttacksPlayerCheat()
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);
	for (int i = PEDTYPE_CIVMALE; i < PEDTYPE_SPECIAL; i++)
		PedType_AddThreat(i, PED_FLAG_PLAYER1);

	Stats_CheatedCount += 1000;
	Input_playerHasCheated = true; // rouz edit (ChatGPT)
}

void WeaponsForAllCheat()
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);
	Population_givePedsWeapons = !Population_givePedsWeapons; // rouz edit (ChatGPT)
	Stats_CheatedCount += 1000;
	Input_playerHasCheated = true; // rouz edit (ChatGPT)
}

void FastTimeCheat()
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);
	if ((*Timer_GetTimeScale()) < 4.0f)
		Timer_SetTimeScale((*Timer_GetTimeScale()) * 2.0f);
}

void SlowTimeCheat()
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);
	if ((*Timer_GetTimeScale()) > 0.25f)
		Timer_SetTimeScale((*Timer_GetTimeScale()) * 0.5f);
}

void MoneyCheat()
{
	World_Players[World_PlayerInFocus].m_nMoney += 250000;
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT6"), true, false);
}

void ArmourCheat()
{
	// rouz edit
	if (FindPlayerPed()==NULL)
		return;

	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT4"), true, false);
	PED(FindPlayerPed())->m_fArmour = World_Players[0].m_nMaxArmour;
}

void WantedLevelUpCheat()
{
	// rouz edit
	if (FindPlayerPed()==NULL)
		return;

	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT5"), true, false);
	// Delegate the cheat wanted level to the C implementation
	Wanted_CheatWantedLevel(PLAYER(FindPlayerPed())->m_pWanted,Pad_CheatWantedLevel(Wanted_GetWantedLevel(PLAYER(FindPlayerPed())->m_pWanted)));
}

void WantedLevelDownCheat()
{
	// rouz edit
	if (FindPlayerPed()==NULL)
		return;

	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT5"), true, false);
	Wanted_CheatWantedLevel(PLAYER(FindPlayerPed())->m_pWanted,0);
}

void SunnyWeatherCheat()
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT7"), true, false);
	Weather_ForceWeatherNow(WEATHER_SUNNY);
}

void ExtraSunnyWeatherCheat()
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT7"), true, false);
	Weather_ForceWeatherNow(WEATHER_EXTRA_SUNNY);
}

void CloudyWeatherCheat()
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT7"), true, false);
	Weather_ForceWeatherNow(WEATHER_CLOUDY);
}

void RainyWeatherCheat()
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT7"), true, false);
	Weather_ForceWeatherNow(WEATHER_RAINY);
}

void FoggyWeatherCheat()
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT7"), true, false);
	Weather_ForceWeatherNow(WEATHER_FOGGY);
}

void FastWeatherCheat()
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);
	gbFastTime = !gbFastTime;
}

void OnlyRenderWheelsCheat()
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);
	Vehicle_bWheelsOnlyCheat = !Vehicle_bWheelsOnlyCheat;
	Stats_CheatedCount += 1000;
	Input_playerHasCheated = true; // rouz edit (ChatGPT)
}

void ChittyChittyBangBangCheat()
{
#ifdef BETTER_ALLCARSAREDODO_CHEAT
	Hud_SetHelpMessageEx(Text_Get(&TheText,!Vehicle_bAllDodosCheat ? "CHEAT1" : "CHEATOF"), true, false);
#else
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);
#endif
	Vehicle_bAllDodosCheat = !Vehicle_bAllDodosCheat;
	Stats_CheatedCount += 1000;
	Input_playerHasCheated = true; // rouz edit (ChatGPT)
}

void StrongGripCheat()
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);
	Vehicle_bCheat3 = !Vehicle_bCheat3;
	Stats_CheatedCount += 1000;
	Input_playerHasCheated = true; // rouz edit (ChatGPT)
}

void FannyMagnetCheat()
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);
	Ped_bFannyMagnetCheat = !Ped_bFannyMagnetCheat;
	Input_playerHasCheated = true; // rouz edit (ChatGPT)
}

void BlackCarsCheat()
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);
	gbBlackCars = true;
	gbPinkCars = false;
}

void PinkCarsCheat()
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);
	gbBlackCars = false;
	gbPinkCars = true;
}

void TrafficLightsCheat()
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);
	TrafficLights_bGreenLightsCheat = true;
}

void MadCarsCheat()
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);
	CarCtrl_bMadDriversCheat = true;
}

void NoSeaBedCheat(void)
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);
	WaterLevel_m_bRenderSeaBed = !WaterLevel_m_bRenderSeaBed;
}

void RenderWaterLayersCheat(void)
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);
	if ( ++WaterLevel_m_nRenderWaterLayers > 5 )
			WaterLevel_m_nRenderWaterLayers = 0;
}

void BackToTheFuture(void)
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);
	Vehicle_bHoverCheat = !Vehicle_bHoverCheat;
	Input_playerHasCheated = true; // rouz edit (ChatGPT)
}

void SuicideCheat(void) {
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);
	Ped_InflictDamage((CEntity*)FindPlayerPed(), nil, WEAPONTYPE_UNARMED, 1000.0f, PEDPIECE_TORSO, 0);
}

void DoChicksWithGunsCheat(void) {
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);
	Streaming_SetModelIsDeletable(Gangs_GetGangPedModel1(GANG_PLAYER)); // rouz edit (ChatGPT)
	Streaming_SetModelIsDeletable(Gangs_GetGangPedModel2(GANG_PLAYER)); // rouz edit (ChatGPT)
	Streaming_SetModelTxdIsDeletable(Gangs_GetGangPedModel1(GANG_PLAYER)); // rouz edit (ChatGPT)
	Streaming_SetModelTxdIsDeletable(Gangs_GetGangPedModel2(GANG_PLAYER)); // rouz edit (ChatGPT)
	Streaming_RemoveCurrentZonesModels(); // rouz edit (ChatGPT)
	Gangs_SetGangPedModels(GANG_PLAYER, MI_HFYBE, MI_WFYBE);
	Gangs_SetGangWeapons(GANG_PLAYER, WEAPONTYPE_M4, WEAPONTYPE_M4);
	Stats_CheatedCount += 1000;
	Input_playerHasCheated = true; // rouz edit (ChatGPT)
}

//////////////////////////////////////////////////////////////////////////

#ifdef KANGAROO_CHEAT
void KangarooCheat()
{
	wchar *string;
	CPed *playerPed = (CPed*)FindPlayerPed(); // rouz edit (Claude)
	int m_fMass;

	if (PED(playerPed)->m_ped_flagI80) {
		string = Text_Get(&TheText,"CHEATOF");
		m_fMass = 70.0f;
	} else {
		string = Text_Get(&TheText,"CHEAT1");
		m_fMass = 15.0f;
	}
	Hud_SetHelpMessageEx(string, true, false);
	PED(playerPed)->m_ped_flagI80 = !PED(playerPed)->m_ped_flagI80;

	PHYS(playerPed)->m_fMass = m_fMass;
	PHYS(playerPed)->m_fAirResistance = 0.4f / m_fMass;
}
#endif

#ifdef RESTORE_ALLCARSHELI_CHEAT
void AllCarsHeliCheat(void)
{
	wchar* string;
	if (bAllCarCheat) {
		string = Text_Get(&TheText,"CHEATOF");
		bAllCarCheat = false;
	}
	else {
		string = Text_Get(&TheText,"CHEAT1");
		bAllCarCheat = true;
	}
	Hud_SetHelpMessageEx(string, true, false);
}
#endif

#ifdef WALLCLIMB_CHEAT
void WallClimbingCheat(void)
{
	wchar* string;
	if (gGravityCheat) {
		string = Text_Get(&TheText,"CHEATOF");
		gGravityCheat = false;
	}
	else {
		string = Text_Get(&TheText,"CHEAT1");
		gGravityCheat = true;
	}
	Hud_SetHelpMessageEx(string, true, false);
}
#endif

void FlyingFishCheat(void)
{
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);
	Vehicle_bCheat8 = !Vehicle_bCheat8;
	Input_playerHasCheated = true; // rouz edit (ChatGPT)
}

void DoShowChaseStatCheat(void) {
	Hud_SetHelpMessageEx(Text_Get(&TheText,"CHEAT1"), true, false);
	Stats_ShowChaseStatOnScreen = 1;
}




#ifdef GTA_PS2_STUFF
void
Pad_Initialise(void)
{
#ifdef GTA_PS2
	scePadInit(0);

	scePadPortOpen(0, 0, pad_dma_buf );
	scePadPortOpen(1, 0, pad2_dma_buf );
#endif
	for (int i = 0; i < MAX_PADS; i++)
	{
		Pad_Clear(Pad_GetPad(i), true);
		Pad_GetPad(i)->Mode = 0;
	}

	Input_obsoleteControllerMessage	   = false; // rouz edit (ChatGPT)
	Input_oldDisplayNoControllerMessage = false; // rouz edit (ChatGPT)
	Input_displayNoControllerMessage	   = false; // rouz edit (ChatGPT)
	Input_mapPadOneToPadTwo = false; // rouz edit (ChatGPT)
	Input_debugCameraOn = false; // rouz edit (ChatGPT)
}
#endif

void
Pad_Clear(CPad *pad, bool bResetPlayerControls)
{
	ControllerState_Clear(&pad->NewState);
	ControllerState_Clear(&pad->OldState);

	ControllerState_Clear(&pad->PCTempKeyState);
	ControllerState_Clear(&pad->PCTempJoyState);
	ControllerState_Clear(&pad->PCTempMouseState);

	Input_ClearKeyboardHistory(); // rouz edit (ChatGPT)

	MouseControllerState_Clear(&Input_newMouseState); // rouz edit (ChatGPT)
	MouseControllerState_Clear(&Input_oldMouseState); // rouz edit (ChatGPT)
	MouseControllerState_Clear(&Input_tempMouseState); // rouz edit (ChatGPT)

	pad->Phase = 0;
	pad->ShakeFreq = 0;
	pad->ShakeDur = 0;

	for (int32 i = 0; i < PAD_DRUNK_STEERING_BUFFER_SIZE; i++)
		pad->SteeringLeftRightBuffer[i] = 0;

	pad->DrunkDrivingBufferUsed = 0;

	if ( bResetPlayerControls )
		pad->DisablePlayerControls = PLAYERCONTROL_ENABLED;

	pad->JustOutOfFrontend = 0;
	pad->bApplyBrakes = false;

	for ( int32 i = 0; i < PAD_HORNHISTORY_SIZE; i++ )
		pad->bHornHistory[i] = false;

	pad->iCurrHornHistory = 0;

	for ( int32 i = 0; i < ARRAY_SIZE(pad->CheatString); i++ )
		pad->CheatString[i] = ' ';

	pad->LastTimeTouched = (*Timer_GetTimeInMilliseconds());
	pad->AverageWeapon = 0;
	pad->AverageEntries = 0;
}

void
Pad_UpdateMouse(CPad *pad)
{
#if defined RW_D3D9 || defined RWLIBS
	if ( IsForegroundApp() )
	{
		if ( PSGLOBAL(mouse) == nil )
			_InputInitialiseMouse(!Frontend_GetMenuActive() && _InputMouseNeedsExclusive());

		DIMOUSESTATE2 state;

		if ( PSGLOBAL(mouse) != nil && SUCCEEDED(_InputGetMouseState(&state)) )
		{
			Input_ApplyDirectMouseSample(state.lX, state.lY, state.lZ, state.rgbButtons,
				Frontend_GetMenuActive()); // rouz edit (ChatGPT)
		}
	}
#else
	if ( IsForegroundApp() && PSGLOBAL(cursorIsInWindow) )
	{
		double xpos = 1.0f, ypos;
		glfwGetCursorPos(PSGLOBAL(window), &xpos, &ypos);
		if (xpos == 0.f)
			return;

		Input_BeginGlfwMouseSample(xpos, ypos, PSGLOBAL(lastMousePos.x), PSGLOBAL(lastMousePos.y),
			Frontend_GetMenuActive()); // rouz edit (ChatGPT)
		Input_tempMouseState.LMB = glfwGetMouseButton(PSGLOBAL(window), GLFW_MOUSE_BUTTON_LEFT); // rouz edit (ChatGPT)
		Input_tempMouseState.RMB = glfwGetMouseButton(PSGLOBAL(window), GLFW_MOUSE_BUTTON_RIGHT); // rouz edit (ChatGPT)
		Input_tempMouseState.MMB = glfwGetMouseButton(PSGLOBAL(window), GLFW_MOUSE_BUTTON_MIDDLE); // rouz edit (ChatGPT)
		Input_tempMouseState.MXB1 = glfwGetMouseButton(PSGLOBAL(window), GLFW_MOUSE_BUTTON_4); // rouz edit (ChatGPT)
		Input_tempMouseState.MXB2 = glfwGetMouseButton(PSGLOBAL(window), GLFW_MOUSE_BUTTON_5); // rouz edit (ChatGPT)

		Input_SetMouseWheel(PSGLOBAL(mouseWheel)); // rouz edit (ChatGPT)

		PSGLOBAL(lastMousePos.x) = xpos;
		PSGLOBAL(lastMousePos.y) = ypos;
		PSGLOBAL(mouseWheel) = 0.0f;

		Input_AdvanceMouseHistory(); // rouz edit (ChatGPT)
	}
#endif
}

void
Pad_StartShake(CPad *pad, int16 nDur, uint8 nFreq)
{
	if ( !Frontend_GetPrefsUseVibration() )
		return;

	if ( Cutscene_IsRunning() || Game_playingIntro ) // rouz edit (ChatGPT)
		return;

	Input_StartShake(&pad->ShakeDur, &pad->ShakeFreq, nDur, nFreq); // rouz edit (ChatGPT)
}

void
Pad_StartShakeDistance(CPad *pad, int16 nDur, uint8 nFreq, float fX, float fY, float fZ)
{
	if ( !Frontend_GetPrefsUseVibration() )
		return;

	if ( Cutscene_IsRunning() || Game_playingIntro ) // rouz edit (ChatGPT)
		return;

	float fDist = VMag(VSub(*Camera_GetPositionPtr(), V3(fX, fY, fZ)));

	if ( fDist < 70.0f )
		Input_StartShake(&pad->ShakeDur, &pad->ShakeFreq, nDur, nFreq); // rouz edit (ChatGPT)
}

void
Pad_StartShakeTrain(CPad *pad, float fX, float fY)
{
	if ( !Frontend_GetPrefsUseVibration() )
		return;

	if ( Cutscene_IsRunning() || Game_playingIntro ) // rouz edit (ChatGPT)
		return;

	if (FindPlayerVehicle() != nil && (VEH(FindPlayerVehicle())->m_vehType == VEHICLE_TYPE_TRAIN) )
		return;

	float fDist = VMag2D(VSub(*Camera_GetPositionPtr(), V3(fX, fY, 0.0f)));

	Input_StartTrainShake(&pad->ShakeDur, &pad->ShakeFreq, fDist); // rouz edit (ChatGPT)
}

#ifdef GTA_PS2_STUFF
void
Pad_AddToCheatString(CPad *pad, char c)
{
	for ( int32 i = ARRAY_SIZE(pad->CheatString) - 2; i >= 0; i-- )
		pad->CheatString[i + 1] = pad->CheatString[i];

	pad->CheatString[0] = c;

#define _CHEATCMP(str)	strncmp(str, pad->CheatString, sizeof(str)-1)
	// "4414LDRULDRU"	-	R2 R2 L1 R2 LEFT DOWN RIGHT UP LEFT DOWN RIGHT UP
	if ( !_CHEATCMP("URDLURDL4144") )
		WeaponCheat1();

	// "4411LDRULDRU"	-	R2 R2 L1 L1 LEFT DOWN RIGHT UP LEFT DOWN RIGHT UP
	else if ( !_CHEATCMP("URDLURDL1144") )
		MoneyCheat();

	// "4412LDRULDRU"	-	R2 R2 L1 L2 LEFT DOWN RIGHT UP LEFT DOWN RIGHT UP
	else if ( !_CHEATCMP("URDLURDL2144") )
		ArmourCheat();

	// "4413LDRULDRU"	-	R2 R2 L1 R1 LEFT DOWN RIGHT UP LEFT DOWN RIGHT UP
	else if ( !_CHEATCMP("URDLURDL3144") )
		HealthCheat();

	// "4414LRLRLR"		-	R2 R2 L1 R2 LEFT RIGHT LEFT RIGHT LEFT RIGHT
	else if ( !_CHEATCMP("RLRLRL4144") )
		WantedLevelUpCheat();

	// "4414UDUDUD"		-	R2 R2 L1 R2 UP DOWN UP DOWN UP DOWN
	else if ( !_CHEATCMP("DUDUDU4144") )
		WantedLevelDownCheat();

	// "1234432T"		-	L1 L2 R1 R2 R2 R1 L2 TRIANGLE
	else if ( !_CHEATCMP("T2344321") )
		SunnyWeatherCheat();

	// "1234432S"		-	L1 L2 R1 R2 R2 R1 L2 SQUARE
	else if ( !_CHEATCMP("S2344321") )
		CloudyWeatherCheat();

	// "1234432C"		-	L1 L2 R1 R2 R2 R1 L2 CIRCLE
	else if ( !_CHEATCMP("C2344321") )
		RainyWeatherCheat();

	// "1234432X"		-	L1 L2 R1 R2 R2 R1 L2 CROSS
	else if ( !_CHEATCMP("X2344321") )
		FoggyWeatherCheat();

	// "CCCCCC321TCT"	-	CIRCLE CIRCLE CIRCLE CIRCLE CIRCLE CIRCLE R1 L2 L1 TRIANGLE CIRCLE TRIANGLE
	else if ( !_CHEATCMP("TCT123CCCCCC") )
		VehicleCheat(MI_RHINO);

	// "CCCSSSSS1TCT"	-	CIRCLE CIRCLE CIRCLE SQUARE SQUARE SQUARE SQUARE SQUARE L1 TRIANGLE CIRCLE TRIANGLE
	else if ( !_CHEATCMP("TCT1SSSSSCCC") )
		FastWeatherCheat();

	// "241324TSCT21"	-	L2 R2 L1 R1 L2 R2 TRIANGLE SQUARE CIRCLE TRIANGLE L2 L1
	else if ( !_CHEATCMP("12TCST423142") )
		BlowUpCarsCheat();

	// "RDLU12ULDR"		-	RIGHT DOWN LEFT UP L1 L2 UP LEFT DOWN RIGHT
	else if ( !_CHEATCMP("RDLU21ULDR") )
		ChangePlayerCheat();

	// "DULUX3421"		-	DOWN UP LEFT UP CROSS R1 R2 L2 L1
	else if ( !_CHEATCMP("1243XULUD") )
		MayhemCheat();

	// "DULUX3412"		-	DOWN UP LEFT UP CROSS R1 R2 L1 L2
	else if ( !_CHEATCMP("2143XULUD") )
		EverybodyAttacksPlayerCheat();

	// "43TX21UD"		-	R2 R1 TRIANGLE CROSS L2 L1 UP DOWN
	else if ( !_CHEATCMP("DU12XT34") )
		WeaponsForAllCheat();

	// "TURDS12"		-	TRIANGLE UP RIGHT DOWN SQUARE L1 L2
	else if ( !_CHEATCMP("21SDRUT") )
		FastTimeCheat();

	// "TURDS34"		-	TRIANGLE UP RIGHT DOWN SQUARE R1 R2
	else if ( !_CHEATCMP("43SDRUT") )
		SlowTimeCheat();

	// "11S4T1T"		-	L1 L1 SQUARE R2 TRIANGLE L1 TRIANGLE
	else if ( !_CHEATCMP("T1T4S11") )
		OnlyRenderWheelsCheat();

	// "R4C32D13"		-	RIGHT R2 CIRCLE R1 L2 DOWN L1 R1
	else if ( !_CHEATCMP("31D23C4R") )
		ChittyChittyBangBangCheat();

	// "3141L33T"		-	R1 L1 R2 L1 LEFT R1 R1 TRIANGLE
	else if ( !_CHEATCMP("T33L1413") )
		StrongGripCheat();

#undef _CHEATCMP
}
#endif

int Cheat_strncmp(char* sourceStr, char* origCheatStr)
{
#define ccmp(n) if((uint8)sourceStr[i] != (uint8)origCheatStr[i] - n) return 1;
	int i = 0;
	while(origCheatStr[i])
	{
		switch(i)
		{
		case 0: ccmp(3); break;
		case 1: ccmp(5); break;
		case 2: ccmp(7); break;
		case 3: ccmp(1); break;
		case 4: ccmp(13); break;
		case 5: ccmp(27); break;
		case 6: ccmp(3); break;
		case 7: ccmp(7); break;
		case 8: ccmp(1); break;
		case 9: ccmp(11); break;
		case 10: ccmp(13); break;
		case 11: ccmp(8); break;
		case 12: ccmp(7); break;
		case 13: ccmp(32); break;
		case 14: ccmp(13); break;
		case 15: ccmp(6); break;
		case 16: ccmp(28); break;
		case 17: ccmp(19); break;
		case 18: ccmp(10); break;
		case 19: ccmp(3); break;
		case 20: ccmp(3); break;
		case 21: ccmp(5); break;
		case 22: ccmp(7); break;
		case 23: ccmp(1); break;
		case 24: ccmp(13); break;
		case 25: ccmp(27); break;
		case 26: ccmp(3); break;
		case 27: ccmp(7); break;
		default: return 1;
		}
		i++;
	}
	return 0;
#undef ccmp
}

// TODO(Miami): Mobile has changed some of the cheats to include debugging things
void
Pad_AddToPCCheatString(CPad *pad, char c)
{
	// rouz edit to only have G + numbers
	if (c != '+' && c != 'G' && !(c >= '0' && c <= '9'))
		return;

	if (c != '+')	// rouz edit so that + can repeat the previous cheat
	{
		for (int32 i = ARRAY_SIZE(Input_keyboardCheatString) - 2; i >= 0; i--) // rouz edit (ChatGPT)
			Input_keyboardCheatString[i + 1] = Input_keyboardCheatString[i]; // rouz edit (ChatGPT)

		Input_keyboardCheatString[0] = c; // rouz edit (ChatGPT)
	}

#define _CHEATCMP(str) strncmp(str, Input_keyboardCheatString, sizeof(str)-1) // rouz edit (ChatGPT)

	// "THUGSTOOLS"
	if (!Cheat_strncmp(Input_keyboardCheatString, "VQVPanJ\\I_")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		WeaponCheat1();
	}
	// "PROFESSIONALTOOLS"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "VQVPagDUPT`[Lf\\Xl")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		WeaponCheat2();
	}
	// "NUTTERTOOLS"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "VQVPamH[U`[")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		WeaponCheat3();
	}
	// "PRECIOUSPROTECTION"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "QTPUP`WVS[`]ViPKnc")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		ArmourCheat();
	}
	// "ASPIRINE"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "HSPSVkVH")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		HealthCheat();
	}
	// "YOUWONTTAKEMEALIVE"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "H[PMN`PLLLa\\Uod[kl")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		WantedLevelUpCheat();
	}
	// "LEAVEMEALONE"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "HSVMN`PLWLRT")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		WantedLevelDownCheat();
	}
	// "APLEASANTDAY"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "\\FKU[\\VHFW]I")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		SunnyWeatherCheat();
	}
	// "ALOVELYDAY"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "\\FKZY`YVML")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		ExtraSunnyWeatherCheat();
	}
	// "ABITDRIEG"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "JJPSQoLIB")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		CloudyWeatherCheat();
	}
	// "CATSANDDOGS"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "VLVEQiDZULP")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		RainyWeatherCheat();
	}
	// "CANTSEEATHING"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "JSPIa\\HLT_[IJ")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		FoggyWeatherCheat();
	}
	// "PANZER"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "UJaONk")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		VehicleCheat(MI_RHINO);
	}
	// "LIFEISPASSINGMEBY"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "\\GLNTiLZTL][PeSOh")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		FastWeatherCheat();
	}
	// "BIGBANG"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "JSHCTdE")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		BlowUpCarsCheat();
	}
	// "STILLLIKEDRESSINGUP"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "SZNOVnVLSORSPlYReg]")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		ChangePlayerCheat();
	}
	// "FIGHTFIGHTFIGHT"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "WMNJSoKNJQaPNiS")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		MayhemCheat();
	}
	// "NOBODYLIKESME"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "HRZFXdO`EZOWU")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		EverybodyAttacksPlayerCheat();
	}
	// "OURGODGIVENRIGHTTOBEARARMS"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "VRYB_\\HIP_aPNi_TaiSJGTNSbj")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		WeaponsForAllCheat();
	}
	// "ONSPEED"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "GJLQ`iR")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		FastTimeCheat();
	}
	// "BOOOOOORING"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "JSPS\\jRVPZO")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		SlowTimeCheat();
	}
	// "WHEELSAREALLINEED"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "GJLOVgOHF]N[SeRNs")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		OnlyRenderWheelsCheat();
	}
	//COMEFLYWITHME
	else if (!Cheat_strncmp(Input_keyboardCheatString, "HROUVr\\SGPZWJ")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		ChittyChittyBangBangCheat();
	}
	// "GRIPISEVERYTHING"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "JSPIatULWP`QWi_M")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		StrongGripCheat();
	}
	// "CHASESTAT"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "WF[TRnDOD")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		DoShowChaseStatCheat();
	}
	// "CHICKSWITHGUNS"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "VS\\HUoL^TVPQOc")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		DoChicksWithGunsCheat();
	}
	// "ICANTTAKEITANYMORE"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "HWVNfiD[JPXI[t[G_\\")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		SuicideCheat();
	}
	// "GREENLIGHT"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "WMNJYiHLSR")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		TrafficLightsCheat();
	}
	// "MIAMITRAFFIC"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "FNMGNmWPNLVU")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		MadCarsCheat();
	}
	// "AHAIRDRESSERSCAR"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "UFJT_`VZF]QZPaUG")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		PinkCarsCheat();
	}
	// "IWANTITPAINTEDBLACK"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "NHHMO_H[OTNX[iaT]jS")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		BlackCarsCheat();
	}
	// "TRAVELINSTYLE"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "HQ`U`iLSFaNZ[")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		VehicleCheat(MI_BLOODRA);
	}
	// "THELASTRIDE"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "HIPSanDSFSa")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		VehicleCheat(MI_ROMERO);
	}
	// "ROCKANDROLLCAR"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "UFJMYjUKOLXKVr")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		VehicleCheat(MI_LOVEFIST);
	}
	// "RUBBISHCAR"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "UFJI`dEIV]")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		VehicleCheat(MI_TRASH);
	}
	// "GETTHEREQUICKLY"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "\\QRDVpTLSPU\\[eT")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		VehicleCheat(MI_BLOODRB);
	}
	// "GETTHEREFAST"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "WXHGRmHOU_RO")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		VehicleCheat(MI_SABRETUR);
	}
	// "BETTERTHANWALKING"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "JSPLY\\ZUBSaZLtaK^")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		VehicleCheat(MI_CADDY);
	}
	// "GETTHEREFASTINDEED"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "GJLE[dWZBQfZLvRXa[^WHL")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		VehicleCheat(MI_HOTRINA);
	}
	// "GETTHEREAMAZINGLYFAST"
	else if (!Cheat_strncmp(Input_keyboardCheatString, "WXHGfgJUJeNUHe_Kdg^HJ")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		VehicleCheat(MI_HOTRINB);
	}
	// LOOKLIKELANCE
	else if (!Cheat_strncmp(Input_keyboardCheatString, "HHUBY`NPMV\\WS")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		ChangePlayerModel("igbuddy");
	}
	// IWANTBIGTITS
	else if (!Cheat_strncmp(Input_keyboardCheatString, "VYPUTdE[OLdQ")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		ChangePlayerModel("igcandy");
	}
	// MYSONISALAWYER
	else if (!Cheat_strncmp(Input_keyboardCheatString, "UJ`XNgDZJY\\[`m")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		ChangePlayerModel("igken");
	}
	// ILOOKLIKEHILARY
	else if (!Cheat_strncmp(Input_keyboardCheatString, "\\WHMVcHRJWXWVlV")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		ChangePlayerModel("ighlary");
	}
	// ROCKANDROLLMAN
	else if (!Cheat_strncmp(Input_keyboardCheatString, "QFTMYjUKOLXKVr")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		ChangePlayerModel("igjezz");
	}
	// ONEARMEDBANDIT
	else if (!Cheat_strncmp(Input_keyboardCheatString, "WNKON]GLN]NMUo")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		ChangePlayerModel("igphil");
	}
	// IDONTHAVETHEMONEYSONNY
	else if (!Cheat_strncmp(Input_keyboardCheatString, "\\SUP`tHUPXRP[ecGdgXRGN")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		ChangePlayerModel("igsonny");
	}
	// FOXYLITTLETHING
	else if (!Cheat_strncmp(Input_keyboardCheatString, "JSPIa`O[UTYa_oS")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		ChangePlayerModel("igmerc");
	}
	// WELOVEOURDICK
	else if (!Cheat_strncmp(Input_keyboardCheatString, "NHPE_pRLWZYM^")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		ChangePlayerModel("igdick");
	}
	// CHEATSHAVEBEENCRACKED
	else if (!Cheat_strncmp(Input_keyboardCheatString, "GJRDNmFUFPOM]aUYpTOKF")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		ChangePlayerModel("igdiaz");
	}
	// DEEPFRIEDMARSBARS
	else if (!Cheat_strncmp(Input_keyboardCheatString, "VWHC`mDTEPVZMpRK")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		gfTommyFatness = 0.26f;
	}
	// PROGRAMMER
	else if (!Cheat_strncmp(Input_keyboardCheatString, "UJTNNmJVS[")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		gfTommyFatness = -0.3f;
	}
	// SEAWAYS
	else if (!Cheat_strncmp(Input_keyboardCheatString, "V^HXN`V")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		BackToTheFuture();
	}
	// LOADSOFLITTLETHINGS
	else if (!Cheat_strncmp(Input_keyboardCheatString, "VLUJUoHSU_VTMo`J]bV")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		SpecialCarCheats();
	}
	// HOPINGIRL
	else if (!Cheat_strncmp(Input_keyboardCheatString, "OWPH[dSVI")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		PickUpChicksCheat();
	}
	//CERTAINDEATH
	else if (!Cheat_strncmp(Input_keyboardCheatString, "KYHFQiLHU]RK")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		// Use the C smoke-trail state or algorithm at the original call point
		SmokeTrails_CigOn = !SmokeTrails_CigOn;
	}
	//AIRSHIP
	else if (!Cheat_strncmp(Input_keyboardCheatString, "SNOT_dD")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		FlyingFishCheat();
	}
	//FANNYMAGNET
	else if (!Cheat_strncmp(Input_keyboardCheatString, "WJUHNh\\UOLS")) { // rouz edit (ChatGPT)
		Input_keyboardCheatString[0] = ' '; // rouz edit (ChatGPT)
		FannyMagnetCheat();
	}

#ifdef KANGAROO_CHEAT
	// "KANGAROO"
	if (!_CHEATCMP("OORAGNAK"))
		KangarooCheat();
#endif

#ifndef MASTER
	// "PEDDEBUG"
	if (!_CHEATCMP("GUBEDDEP"))
		Ped_SwitchDebugDisplay();
#endif

#ifdef RESTORE_ALLCARSHELI_CHEAT
	// "CARSAREHELI"
	if (!_CHEATCMP("ILEHERASRAC"))
		AllCarsHeliCheat();
#endif

#ifdef WALLCLIMB_CHEAT
	// "SPIDERCAR"
	if (!_CHEATCMP("RACREDIPS"))
		WallClimbingCheat();
#endif

#if !defined(PC_WATER) && defined(WATER_CHEATS)
	// SEABEDCHEAT
	if (!_CHEATCMP("TAEHCDEBAESON"))
		NoSeaBedCheat();

	// WATERLAYERSCHEAT
	if (!_CHEATCMP("TAEHCSREYALRETAW"))
		RenderWaterLayersCheat();
#endif

	wchar_t msg[64];

	// rouz SEAWAYS
	// "G11"
	if (!_CHEATCMP("11G"))
	{
		Vehicle_bHoverCheat = !Vehicle_bHoverCheat;
		swprintf(msg, 64, L"Seaways %ls", Vehicle_bHoverCheat ? L"on" : L"off");
		Hud_SetHelpMessageEx((wchar *) msg, true, false);
	}

	// rouz KANGAROO
	// "G12"
//+ rouz edit (ChatGPT)
#ifdef KANGAROO_CHEAT
	// Keep the optional custom cheat consistent with its guarded implementation
	if (!_CHEATCMP("21G"))
	{
		KangarooCheat();
		swprintf(msg, 64, L"Kangaroo");
		Hud_SetHelpMessageEx((wchar *) msg, true, false);
	}
#endif
//- rouz edit (ChatGPT)

	// rouz ?
	// "G13"
	if (!_CHEATCMP("31G"))
	{
		//VehicleCheat(MI_SABRETUR);
		//ChangePlayerCheat();
		//MayhemCheat();
		WeaponsForAllCheat();
		EverybodyAttacksPlayerCheat();
		MadCarsCheat();
		TrafficLightsCheat();
		swprintf(msg, 64, L"???");
		Hud_SetHelpMessageEx((wchar *) msg, true, false);
	}

	// rouz GREENLIGHT
	// "G14"
	if (!_CHEATCMP("41G"))
	{
		TrafficLights_bGreenLightsCheat ^= 1;
		if (TrafficLights_bGreenLightsCheat)
			swprintf(msg, 64, L"Traffic lights are always green");
		else
			swprintf(msg, 64, L"Traffic lights back to normal");
		Hud_SetHelpMessageEx((wchar *) msg, true, false);
	}

	// rouz 
	// "G15"
	if (!_CHEATCMP("51G"))
	{
		rouz.peds_attack_cops ^= 1;
		if (rouz.peds_attack_cops)
			swprintf(msg, 64, L"Peds attack cops and paramedics");
		else
			swprintf(msg, 64, L"Peds don't attack cops anymore");
		Hud_SetHelpMessageEx((wchar *) msg, true, false);

		for (int i = PEDTYPE_CIVMALE; i < PEDTYPE_SPECIAL; i++)
			if (rouz.peds_attack_cops)
				PedType_AddThreat(i, PED_FLAG_COP | PED_FLAG_EMERGENCY);
			else
				PedType_RemoveThreat(i, PED_FLAG_COP | PED_FLAG_EMERGENCY);

		for (int i = PEDSTAT_GANG1; i <= PEDSTAT_COWARD; i++)
			if (rouz.peds_attack_cops)
			{
				PedStats_records[i]->m_temper = 100;
				PedStats_records[i]->m_fear = 0;
				PedStats_records[i]->m_lawfulness = 0;
				PedStats_records[i]->m_flags &= ~STAT_GUN_PANIC;
			}

		Population_givePedsWeapons = rouz.peds_attack_cops; // rouz edit (ChatGPT)
	}


	// rouz remote bomb cheat
	// "G21"
	if (!_CHEATCMP("12G"))
	{
		rouz.bomb_veh = FindPlayerVehicle();
		if (rouz.bomb_veh)
		{
			rouz.remote_bomb = 2;
			Hud_SetHelpMessageEx((wchar *) L"Remote bomb armed", true, false);
		}
	}

	// rouz remote control cheat
	// "G22"
	if (!_CHEATCMP("22G"))
	{
		rouz.rc_veh = FindPlayerVehicle();

		if (rouz.rc_veh == NULL && PED(FindPlayerPed())->m_pCurrentPhysSurface)
			if ((ENT(PED(FindPlayerPed())->m_pCurrentPhysSurface)->m_type == ENTITY_TYPE_VEHICLE))
				rouz.rc_veh = (CVehicle *) PED(FindPlayerPed())->m_pCurrentPhysSurface;

		if (rouz.rc_veh)
		{
			rouz.remote_control = 2;
			Hud_SetHelpMessageEx((wchar *) L"Remote control enabled", true, false);
		}
	}

	// rouz set car on fire cheat
	// "G23"
	if (!_CHEATCMP("32G"))
	{
		// Based on the G44 code for fixing a vehicle
		// Fix veh we're in or the remote controlled veh
		CVehicle *veh = FindPlayerVehicle();
		if(veh==NULL && rouz.rc_veh)
			veh = (CVehicle *) rouz.rc_veh;

		if (veh)
		{
			if (VEH(veh)->m_fHealth > 250.f)
				Hud_SetHelpMessageEx((wchar *) L"Vehicle set on fire", true, false);

			// Restore health and fix
			float prev_health = VEH(veh)->m_fHealth;
			VEH(veh)->m_fHealth = 249.0f;
			if ((VEH(veh)->m_vehType == VEHICLE_TYPE_CAR))
			{
				Damage_SetEngineStatus(&AUTO(veh)->Damage, 0);
				if (prev_health <= 0.f && ENT(veh)->m_rwObject)
					Automobile_Fix(veh);
			}
			else if ((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE) && prev_health <= 0.f)
			{
				Bike_Fix(veh);
			}

			// Resurrect rc vehicle
			if (veh != FindPlayerVehicle())
				ENT(veh)->m_status = STATUS_ABANDONED;
			ENT(veh)->bRenderScorched = false;
		}
	}

	// rouz set status physics
	// "G30"
	if (!_CHEATCMP("03G"))
	{
		rouz.status_physics ^= 1;
		swprintf(msg, 64, L"Physics for all %ls", rouz.status_physics & 1 ? L"on" : L"off");
		Hud_SetHelpMessageEx((wchar *) msg, true, false);
	}

	// rouz screwy gravity cheat
	// "G31"
	if (!_CHEATCMP("13G"))
	{
		rouz.screwy_gravity ^= 1;
		swprintf(msg, 64, L"Screwy gravity %ls", rouz.screwy_gravity & 1 ? L"on" : L"off");
		Hud_SetHelpMessageEx((wchar *) msg, true, false);
	}

	// rouz antigravity repelling
	// "G32"
	if (!_CHEATCMP("23G"))
	{
		rouz.screwy_gravity ^= 2;
		swprintf(msg, 64, L"%ls", rouz.screwy_gravity & 2 ? L"OUTTA MY WAY VICE FUCKING SHITS" : L"Antigravity repelling off");
		Hud_SetHelpMessageEx((wchar *) msg, true, false);
	}

	// rouz flight
	// "G33"
	if (!_CHEATCMP("33G"))
	{
		rouz.flight ^= 1;
		swprintf(msg, 64, L"Flight %ls", rouz.flight ? L"on" : L"off");
		Hud_SetHelpMessageEx((wchar *) msg, true, false);
	}

	// rouz Earth antigravity
	// "G34"
	if (!_CHEATCMP("43G"))
	{
		rouz.screwy_gravity ^= 4;
		swprintf(msg, 64, L"%ls", rouz.screwy_gravity & 4 ? L"Falling upwards" : L"Earth antigravity off");
		Hud_SetHelpMessageEx((wchar *) msg, true, false);
	}

	// rouz Tony Hawk mode
	// "G35"
	if (!_CHEATCMP("53G"))
	{
		rouz.tonyhawk ^= 1;
		swprintf(msg, 64, L"Tony Hawk mode %ls", rouz.tonyhawk ? L"on" : L"off");
		Hud_SetHelpMessageEx((wchar *) msg, true, false);
	}

	// rouz slippery mode
	// "G36"
	if (!_CHEATCMP("63G"))
	{
		rouz.slippery ^= 1;
		swprintf(msg, 64, L"Slippery tires %ls", rouz.slippery ? L"on" : L"off");
		Hud_SetHelpMessageEx((wchar *) msg, true, false);
	}

	//+ rouz edit (Claude)
	// rouz realistic physics, real gravity with the tyre grip and the air drag that go with it
	// "G39"
	if (!_CHEATCMP("93G"))
	{
		rouz.realistic_physics ^= 1;
		Physical_fGravity = rouz.realistic_physics ? REAL_GRAVITY : GTA_GRAVITY;
		swprintf(msg, 64, L"Realistic physics %ls", rouz.realistic_physics ? L"on" : L"off");
		Hud_SetHelpMessageEx((wchar *) msg, true, false);
	}
	//- rouz edit (Claude)

	// rouz flip car
	// "G41"
	if (!_CHEATCMP("14G"))
	{
		CVehicle *veh = FindPlayerVehicle();
		if (veh==NULL && rouz.rc_veh)
			veh = (CVehicle *) rouz.rc_veh;

		if (veh)
		{
			Placeable_SetHeading(Entity_GetPlaceable((CEntity*)veh), VHeading(Forward(veh)));
			TURNSPEED(veh) = VScale(TURNSPEED(veh), 0.f); // rouz edit (Claude)
			Hud_SetHelpMessageEx((wchar *) L"Flip vehicle", true, false);
		}
	}

	// rouz become passenger
	// "G42"
	if (!_CHEATCMP("24G"))
	{
		CVehicle *veh = FindPlayerVehicle();
		if (veh==NULL && rouz.rc_veh)
			veh = (CVehicle *) rouz.rc_veh;

		if (veh==NULL && PED(FindPlayerPed())->m_pCurrentPhysSurface)
			if ((ENT(PED(FindPlayerPed())->m_pCurrentPhysSurface)->m_type == ENTITY_TYPE_VEHICLE))
				veh = (CVehicle *) PED(FindPlayerPed())->m_pCurrentPhysSurface;

		if (veh)
		{
			//veh->AddPassenger(FindPlayerPed(), 0);
			Ped_SetObjectiveEntity((CPed*)FindPlayerPed(), OBJECTIVE_ENTER_CAR_AS_PASSENGER, veh);
			Hud_SetHelpMessageEx((wchar *) L"Become passenger", true, false);
		}
	}

	// rouz glue to veg
	// "G43"
	if (!_CHEATCMP("34G"))
	{
		//FindPlayerPed()->SetObjective(OBJECTIVE_SUN_BATHE);
		//FindPlayerPed()->SetWaitState(WAITSTATE_SUN_BATHE_IDLE, nil);

		if (PED(FindPlayerPed())->m_pCurrentPhysSurface)
		{
			if (rouz.glue_veh == PED(FindPlayerPed())->m_pCurrentPhysSurface)
			{
				rouz.glue_veh = NULL;
				Hud_SetHelpMessageEx((wchar *) L"Unglued to veh", true, false);
			}
			else if ((ENT(PED(FindPlayerPed())->m_pCurrentPhysSurface)->m_type == ENTITY_TYPE_VEHICLE))
			{
				rouz.glue_veh = (CVehicle *) PED(FindPlayerPed())->m_pCurrentPhysSurface;
				Hud_SetHelpMessageEx((wchar *) L"Glued to veh", true, false);
			}
		}
		else
		{
			rouz.glue_veh = NULL;
			Hud_SetHelpMessageEx((wchar *) L"Unglued to veh", true, false);
		}
	}

	// rouz fix/resurrection
	// "G44"
	if (!_CHEATCMP("44G"))
	{
		rouz.health_regen = 0;	// health_regen defeats resurrection
		rouz.prev_player_health = World_Players[0].m_nMaxHealth;
		rouz.base_player_health = World_Players[0].m_nMaxHealth;

		// Resurrect player (doesn't work if we die while driving)
		CPlayerPed *pPlayerPed = FindPlayerPed();

		if (PED(pPlayerPed)->m_fHealth == 0.f)
		{
			HealthCheat();
			PED(pPlayerPed)->m_fHealth = 300.f;
			ENT(pPlayerPed)->bIsVisible = true;
			PED(pPlayerPed)->m_bloodyFootprintCountOrDeathTime = 0;
			PED(pPlayerPed)->bDoBloodyFootprints = false;
			PLAYER(pPlayerPed)->m_nDrunkenness = 0;
			PLAYER(pPlayerPed)->m_nFadeDrunkenness = 0;
			//CMBlur::ClearDrunkBlur();
			PLAYER(pPlayerPed)->m_nDrunkCountdown = 0;
			PlayerPed_ClearAdrenaline(pPlayerPed);
			PLAYER(pPlayerPed)->m_fCurrentStamina = PLAYER(pPlayerPed)->m_fMaxStamina;
			//if (pPlayerPed->m_pFire)
			//	Fire_Extinguish(pPlayerPed->m_pFire);
			PED(pPlayerPed)->bInVehicle = false;
			PED(pPlayerPed)->m_pMyVehicle = nil;
			PED(pPlayerPed)->m_pVehicleAnim = nil;
			//pPlayerPed->m_pWanted->Reset();
			PED(pPlayerPed)->bCancelEnteringCar = false;
			Ped_RestartNonPartialAnims((CPed*)pPlayerPed);
			PlayerInfo_MakePlayerSafe(PlayerPed_GetPlayerInfoForThisPlayerPed(pPlayerPed), false);
			ENT(pPlayerPed)->bRemoveFromWorld = false;
			PlayerPed_ClearWeaponTarget(pPlayerPed);
			PlayerPed_SetInitialState(pPlayerPed);
			CarCtrl_ClearInterestingVehicleList();
			//pPlayerPed->Teleport(pos + CVector(0.0f, 0.0f, 1.0f));
			MOVESPEED(pPlayerPed) = V3(0.0f, 0.0f, 0.0f);
			//pPlayerPed->m_fRotationCur = DEGTORAD(angle);
			PED(pPlayerPed)->m_fRotationDest = PED(pPlayerPed)->m_fRotationCur;
			Placeable_SetHeading(Entity_GetPlaceable((CEntity*)pPlayerPed), PED(pPlayerPed)->m_fRotationCur);
			//CTheScripts::ClearSpaceForMissionEntity(pos, pPlayerPed);
			//CWorld::ClearExcitingStuffFromArea(pos, 4000.0f, true);
			Ped_RestoreHeadingRate((CPed*)pPlayerPed);
			Game_currArea = AREA_MAIN_MAP;
			Streaming_RemoveBuildingsNotInArea(AREA_MAIN_MAP);
			Camera_SetCameraDirectlyInFrontForFollowPed_CamOnAString();
			Camera_Restore();
			//References_RemoveReferencesToPlayer();
			//CGarages::PlayerArrestedOrDied();
			Stats_CheckPointReachedUnsuccessfully();
			World_Remove((CEntity*)pPlayerPed); // rouz edit (Claude)
			World_Add((CEntity*)pPlayerPed); // rouz edit (Claude)
			//CHud::ResetWastedText();
			//CStreaming::StreamZoneModels(pos);

			References_ResolveReferences((CEntity*)pPlayerPed);	// seems necessary to stop getting busted
			Messages_ClearMessages();
			Hud_GetRidOfAllHudMessages();

			//CGameLogic::RestorePlayerStuffDuringResurrection(FindPlayerPed(), FindPlayerPed()->GetPosition(), 0.f);
			if (PlayerPed_GetPlayerInfoForThisPlayerPed(pPlayerPed))
			{
				PlayerPed_GetPlayerInfoForThisPlayerPed(pPlayerPed)->m_WBState = WBSTATE_PLAYING;
				PlayerPed_GetPlayerInfoForThisPlayerPed(pPlayerPed)->m_nWBTime = 0;
			}
		}
		
		// Health and armour
		HealthCheat();
		//ArmourCheat();

		// Fix veh we're in or the remote controlled veh
		CVehicle *veh = FindPlayerVehicle();
		if(veh==NULL && rouz.rc_veh)
			veh = (CVehicle *) rouz.rc_veh;

		if (veh)
		{
			// Restore health and fix
			VEH(veh)->m_fHealth = 1000.0f;
			if((VEH(veh)->m_vehType == VEHICLE_TYPE_CAR))
			{
				Damage_SetEngineStatus(&AUTO(veh)->Damage, 0);
				if (ENT(veh)->m_rwObject)
					Automobile_Fix(veh);
			}
			else if((VEH(veh)->m_vehType == VEHICLE_TYPE_BIKE))
			{
				Bike_Fix(veh);
			}

			// Resurrect rc vehicle
			if (veh != FindPlayerVehicle())
				ENT(veh)->m_status = STATUS_ABANDONED;
			ENT(veh)->bRenderScorched = false;
		}

		Hud_SetHelpMessageEx((wchar *) L"Fix everything", true, false);
	}

	// rouz teleport player on rc veh
	// "G45"
	if (!_CHEATCMP("54G"))
	{
		CVehicle *veh = FindPlayerVehicle();
		if(veh==NULL && rouz.rc_veh)
			veh = (CVehicle *) rouz.rc_veh;

		if (veh && FindPlayerPed())
		{
			VEH(veh)->m_nDoorLock = CARLOCK_UNLOCKED;
			command_warp_player_from_car_to_coord(FindPlayerPed(), VAdd(EntityPos(veh), V3(0.0f, 0.0f, 2.0f)), VAdd(MOVESPEED(veh), V3(0.0f, 0.0f, -0.1f))); // rouz edit (Claude)
			Hud_SetHelpMessageEx((wchar *) L"Teleport on vehicle", true, false);
		}
	}

	// rouz teleport
	float teleport_height = 0.f;
	// "G46" up 40 metres
	if (!_CHEATCMP("64G"))
		teleport_height = 40.f;

	// "G47" down 5 metres
	if(!_CHEATCMP("74G"))
		teleport_height = -6.f;
	
	if (teleport_height)
	{
		CPed *ped = (CPed*)FindPlayerPed(); // rouz edit (Claude)
		CVehicle *veh = FindPlayerVehicle();
		if(veh == NULL && rouz.rc_veh) veh = (CVehicle *)rouz.rc_veh;

		if(veh && ped)
			SetPos(veh, VAdd(EntityPos(veh), V3(0.0f, 0.0f, teleport_height))); // rouz edit (Claude)

		if(ped)
			{ CVector tp = VAdd(EntityPos(ped), V3(0.0f, 0.0f, teleport_height)); Entity_Teleport((CEntity*)ped, &tp); };

		if(veh || ped) {
			swprintf(msg, 64, L"Teleport %ls %g metres", teleport_height > 0.f ? L"up" : L"down", fabs(teleport_height));
			Hud_SetHelpMessageEx((wchar *) msg, true, false);
		}
	}

	// Regenerative health
	// "G48"
	if (!_CHEATCMP("84G"))
	{
		rouz.health_regen ^= 1;
		swprintf(msg, 64, L"Health regen %ls", rouz.health_regen ? L"on" : L"off");
		Hud_SetHelpMessageEx((wchar *) msg, true, false);
	}

	// rouz set wanted level
	// "G51_"
	if (strncmp("15G", &Input_keyboardCheatString[1], 3)==0 && Input_keyboardCheatString[0] >= '0' && Input_keyboardCheatString[0] <= '6') // rouz edit (ChatGPT)
		Wanted_CheatWantedLevel(PLAYER(FindPlayerPed())->m_pWanted,Input_keyboardCheatString[0]-'0'); // rouz edit (ChatGPT)

	// rouz set max wanted level
	// "G52_"
	if (strncmp("25G", &Input_keyboardCheatString[1], 3)==0 && Input_keyboardCheatString[0] >= '0' && Input_keyboardCheatString[0] <= '6') // rouz edit (ChatGPT)
	{
		((void)(PLAYER(FindPlayerPed())->m_pWanted),Wanted_SetMaximumWantedLevel(Input_keyboardCheatString[0]-'0')); // rouz edit (ChatGPT)
		Wanted_UpdateWantedLevel(PLAYER(FindPlayerPed())->m_pWanted);
		swprintf(msg, 64, L"Max wanted level %d", Input_keyboardCheatString[0]-'0'); // rouz edit (ChatGPT)
		Hud_SetHelpMessageEx((wchar *) msg, true, false);
	}

	// rouz no ambulance
	// "G53"
	if (!_CHEATCMP("35G"))
	{
		rouz.no_ambulance ^= 1;
		swprintf(msg, 64, L"Ambulances %ls spawn", rouz.no_ambulance ? L"cannot" : L"may");
		Hud_SetHelpMessageEx((wchar *) msg, true, false);
	}

	// rouz remove weapons
	// "G611"
	if (!_CHEATCMP("116G"))
	{
		Ped_ClearWeapons((CPed*)FindPlayerPed());
		Hud_SetHelpMessageEx((wchar *) L"Weapons removed", true, false);
	}

	// rouz remove armour
	// "G612"
	if (!_CHEATCMP("216G"))
	{
		PED(FindPlayerPed())->m_fArmour = 0.f;
		Hud_SetHelpMessageEx((wchar *) L"Armour removed", true, false);
	}

	// rouz traffic volume toggle
	// "G01"
	if (!_CHEATCMP("10G"))
	{
		rouz.unlock_traffic_gen ^= 1;
		swprintf(msg, 64, L"Traffic generation is now %ls", rouz.unlock_traffic_gen & 1 ? L"unlimited" : L"limited");
		Hud_SetHelpMessageEx((wchar *) msg, true, false);
	}

	// rouz clean bike backflips
	// "G02"
	if (!_CHEATCMP("20G"))
	{
		rouz.clean_bike_backflips ^= 1;
		swprintf(msg, 64, L"Clean bike backflips %ls", rouz.clean_bike_backflips & 1 ? L"on" : L"off");
		Hud_SetHelpMessageEx((wchar *) msg, true, false);
	}

	// rouz can't fall of bike
	// "G03"
	if (!_CHEATCMP("30G"))
	{
		rouz.cant_fall_off_bike ^= 1;
		swprintf(msg, 64, L"Can't fall off bike %ls", rouz.cant_fall_off_bike & 1 ? L"on" : L"off");
		Hud_SetHelpMessageEx((wchar *) msg, true, false);
	}

	// rouz lock doors
	// "G04"
	if (!_CHEATCMP("40G"))
	{
		CPed *ped = (CPed*)FindPlayerPed(); // rouz edit (Claude)
		CVehicle *veh = FindPlayerVehicle();
		if (veh==NULL && rouz.rc_veh)
			veh = (CVehicle *) rouz.rc_veh;

		if (veh)
		{
			if (VEH(veh)->m_nDoorLock == CARLOCK_UNLOCKED)
			{
				VEH(veh)->m_nDoorLock = (ped && (PED(ped)->bInVehicle && PED(ped)->m_pMyVehicle)) ? CARLOCK_LOCKED_PLAYER_INSIDE : CARLOCK_LOCKED;
				swprintf(msg, 64, L"Doors locked");
			}
			else
			{
				VEH(veh)->m_nDoorLock = CARLOCK_UNLOCKED;
				swprintf(msg, 64, L"Doors unlocked");
			}
			Hud_SetHelpMessageEx((wchar *) msg, true, false);
		}
	}

	// rouz won't despawn
	// "G05"
	if (!_CHEATCMP("50G"))
	{
		CVehicle *veh = FindPlayerVehicle();
		if(veh==NULL && rouz.rc_veh)
			veh = (CVehicle *) rouz.rc_veh;

		if (veh)
		{
			VEH(veh)->bIsLocked ^= 1;
			rouz.veh_locked_count += (int) VEH(veh)->bIsLocked * 2 - 1;
			swprintf(msg, 64, VEH(veh)->bIsLocked ? L"Veh won't despawn" : L"Veh can despawn");
			Hud_SetHelpMessageEx((wchar *) msg, true, false);
		}
	}

	// rouz traffic volume toggle
	// "G06"
	if (!_CHEATCMP("60G"))
	{
		rouz.ghost_town ^= 1;
		swprintf(msg, 64, L"Ghost town mode is now %ls", rouz.ghost_town & 1 ? L"on" : L"off");
		Hud_SetHelpMessageEx((wchar *) msg, true, false);
	}

	// Set weather
	// "G07X"
	if (!_CHEATCMP("070G")) { Weather_ReleaseWeather();				Hud_SetHelpMessageEx((wchar *)L"Normal weather", true, false); }
	if (!_CHEATCMP("170G")) { Weather_ForceWeatherNow(WEATHER_SUNNY);		Hud_SetHelpMessageEx((wchar *)L"Sunny weather", true, false); }
	if (!_CHEATCMP("270G")) { Weather_ForceWeatherNow(WEATHER_EXTRA_SUNNY);	Hud_SetHelpMessageEx((wchar *)L"Extra sunny weather", true, false); }
	if (!_CHEATCMP("370G")) { Weather_ForceWeatherNow(WEATHER_HURRICANE);		Hud_SetHelpMessageEx((wchar *)L"Hurricane weather", true, false); }

#undef _CHEATCMP
}

#ifdef XINPUT
int Pad_XInputJoy1 = 0;
int Pad_XInputJoy2 = 1;
void
Pad_AffectFromXinput(CPad *pad, uint32 padNum)
{
	padNum = padNum == 0 ? Pad_XInputJoy1 : Pad_XInputJoy2;
	if (padNum == -1) // LoadINIControllerSettings can set it to -1
		return;

	XINPUT_STATE xstate;
	memset(&xstate, 0, sizeof(XINPUT_STATE));
	if (XInputGetState(padNum, &xstate) == ERROR_SUCCESS)
	{
		pad->PCTempJoyState.Circle = (xstate.Gamepad.wButtons & XINPUT_GAMEPAD_B) ? 255 : 0;
		pad->PCTempJoyState.Cross = (xstate.Gamepad.wButtons & XINPUT_GAMEPAD_A) ? 255 : 0;
		pad->PCTempJoyState.Square = (xstate.Gamepad.wButtons & XINPUT_GAMEPAD_X) ? 255 : 0;
		pad->PCTempJoyState.Triangle = (xstate.Gamepad.wButtons & XINPUT_GAMEPAD_Y) ? 255 : 0;
		pad->PCTempJoyState.DPadDown = (xstate.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_DOWN) ? 255 : 0;
		pad->PCTempJoyState.DPadLeft = (xstate.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_LEFT) ? 255 : 0;
		pad->PCTempJoyState.DPadRight = (xstate.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_RIGHT) ? 255 : 0;
		pad->PCTempJoyState.DPadUp = (xstate.Gamepad.wButtons & XINPUT_GAMEPAD_DPAD_UP) ? 255 : 0;
		pad->PCTempJoyState.LeftShock = (xstate.Gamepad.wButtons & XINPUT_GAMEPAD_LEFT_THUMB) ? 255 : 0;
		pad->PCTempJoyState.LeftShoulder1 = (xstate.Gamepad.wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER) ? 255 : 0;
		pad->PCTempJoyState.LeftShoulder2 = xstate.Gamepad.bLeftTrigger;
		pad->PCTempJoyState.RightShock = (xstate.Gamepad.wButtons & XINPUT_GAMEPAD_RIGHT_THUMB) ? 255 : 0;
		pad->PCTempJoyState.RightShoulder1 = (xstate.Gamepad.wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER) ? 255 : 0;
		pad->PCTempJoyState.RightShoulder2 = xstate.Gamepad.bRightTrigger;

		pad->PCTempJoyState.Select = (xstate.Gamepad.wButtons & XINPUT_GAMEPAD_BACK) ? 255 : 0;
#ifdef REGISTER_START_BUTTON
		pad->PCTempJoyState.Start = (xstate.Gamepad.wButtons & XINPUT_GAMEPAD_START) ? 255 : 0;
#endif
		float lx = (float)xstate.Gamepad.sThumbLX / (float)0x7FFF;
		float ly = (float)xstate.Gamepad.sThumbLY / (float)0x7FFF;
		float rx = (float)xstate.Gamepad.sThumbRX / (float)0x7FFF;
		float ry = (float)xstate.Gamepad.sThumbRY / (float)0x7FFF;

		// Delegate the reading of the stick to the C implementation
		{
			int32_t stickX, stickY;
			if (Pad_XInputStick(lx, ly, &stickX, &stickY)) {
				pad->PCTempJoyState.LeftStickX = stickX;
				pad->PCTempJoyState.LeftStickY = stickY;
			}
		}

		// Delegate the reading of the stick to the C implementation
		{
			int32_t stickX, stickY;
			if (Pad_XInputStick(rx, ry, &stickX, &stickY)) {
				pad->PCTempJoyState.RightStickX = stickX;
				pad->PCTempJoyState.RightStickY = stickY;
			}
		}

		XINPUT_VIBRATION VibrationState;

		memset(&VibrationState, 0, sizeof(XINPUT_VIBRATION));

		uint16 iLeftMotor = (uint16)((float)pad->ShakeFreq / 255.0f * (float)0xffff);
		uint16 iRightMotor = (uint16)((float)pad->ShakeFreq / 255.0f * (float)0xffff);

		if (pad->ShakeDur < Timer_GetTimeStepInMilliseconds())
			pad->ShakeDur = 0;
		else
			pad->ShakeDur -= Timer_GetTimeStepInMilliseconds();
		if (pad->ShakeDur == 0) pad->ShakeFreq = 0;

		VibrationState.wLeftMotorSpeed = iLeftMotor;
		VibrationState.wRightMotorSpeed = iRightMotor;

		XInputSetState(padNum, &VibrationState);
	}
}
#endif

void
Pad_UpdatePads(void)
{
	bool bUpdate = true;

	Pad_UpdateMouse(Pad_GetPad(0));
#ifdef XINPUT
	Pad_AffectFromXinput(Pad_GetPad(0), Input_mapPadOneToPadTwo ? 1 : 0); // rouz edit (ChatGPT)
	Pad_AffectFromXinput(Pad_GetPad(1), Input_mapPadOneToPadTwo ? 0 : 1); // rouz edit (ChatGPT)
#else
	CapturePad(0);
#endif

	// Improve keyboard input latency part 1
#ifdef FIX_BUGS
	Input_AdvanceKeyboardHistory(); // rouz edit (ChatGPT)
#endif

#ifdef DETECT_PAD_INPUT_SWITCH
	if (ControllerState_CheckForInput(&Pad_GetPad(0)->PCTempJoyState))
		Input_affectedByController = true; // rouz edit (ChatGPT)
	else {
#endif
		Input_ClearSimButtonPressCheckers(ControlsManager.m_aSimCheckers); // rouz edit (ChatGPT)
		Input_AffectPadFromKeyboard(ControlsManager.m_aSettings); // rouz edit (ChatGPT)
		Input_AffectPadFromMouse(ControlsManager.m_aSettings); // rouz edit (ChatGPT)

#ifdef DETECT_PAD_INPUT_SWITCH
	}
	if (Input_affectedByController && (ControllerState_CheckForInput(&Pad_GetPad(0)->PCTempKeyState) || ControllerState_CheckForInput(&Pad_GetPad(0)->PCTempMouseState))) // rouz edit (ChatGPT)
		Input_affectedByController = false; // rouz edit (ChatGPT)
#endif

	if ( Replay_IsPlayingBackFromFile() && !Frontend_GetMenuActive() ) // rouz edit (ChatGPT)
		bUpdate = false;

	if ( bUpdate )
		Pad_Update(Pad_GetPad(0), 0);

#ifndef MASTER
	Pad_Update(Pad_GetPad(1), 1);
#else
	ControllerState_Clear(&Pad_GetPad(1)->NewState);
	ControllerState_Clear(&Pad_GetPad(1)->OldState);
#endif

	// Improve keyboard input latency part 2
#ifndef FIX_BUGS
	Input_AdvanceKeyboardHistory(); // rouz edit (ChatGPT)
#endif
}

void
Pad_ProcessPCSpecificStuff(CPad *pad)
{
	;
}

void
Pad_Update(CPad *pad, int16 padNum)
{
	pad->OldState = pad->NewState;

#ifdef GTA_PS2
	Input_obsoleteControllerMessage = false; // rouz edit (ChatGPT)

	//int iPressureBtn;
	int id;
	int ext_id=0;
	int state;
	int rterm_id = 0;
	unsigned short paddata, tpad;
	unsigned char rdata[32];

	state = scePadGetState(padNum, 0);

	switch(pad->Phase)
	{
	case 0:
		if (state != scePadStateStable && state != scePadStateFindCTP1)
			break;
		id = scePadInfoMode(padNum, 0, InfoModeCurID, 0);
		if (id==0) break;

		ext_id = scePadInfoMode(padNum, 0, InfoModeCurExID, 0);
		if (ext_id>0) id = ext_id;

		switch(id)
		{
		case 4: // Digital controller
			pad->Phase = 40; // Try for analog(dualshock)
			break;
		case 7: // Dualshock2 controller
			pad->Phase = 50;
			break;
		default:
			pad->Phase = 99;
			break;
		}
		break;

		// Analog Controller (old dualshock)
	case 40: // Analog Contoller check valid (otherwise fail phase)
		if (scePadInfoMode(padNum, 0, InfoModeIdTable, -1)==0)
		{
			pad->Phase = 99;
			break;
		}
		pad->Phase++;

	case 41: // Analog controller: Request Lock analog mode (asynchronous)
		if (scePadSetMainMode(padNum, 0, 1, 3)==1) pad->Phase++;
		break;

	case 42: // Analog controller: Check state of previous request
		if (scePadGetReqState(padNum, 0)==scePadReqStateFaild)
		{
			pad->Phase--;
		}

		if (scePadGetReqState(padNum, 0)==scePadReqStateComplete)
		{
			// Lock mode complete
			pad->Phase=0; // Accept normal dualshock
		}
		break;

		// DualShock 2 Controller
	case 50: // Analog Contoller check valid (otherwise fail phase)
		if (scePadInfoMode(padNum, 0, InfoModeIdTable, -1)==0)
		{
			pad->Phase = 99;
			break;
		}
		pad->Phase++;

	case 51: // Analog controller: Request Lock analog mode (asynchronous)
		if (scePadSetMainMode(padNum, 0, 1, 3)==1) pad->Phase++;
		break;

	case 52: // Analog controller: Check state of previous request
		if (scePadGetReqState(padNum, 0)==scePadReqStateFaild)
		{
			pad->Phase--;
		}

		if (scePadGetReqState(padNum, 0)==scePadReqStateComplete)
		{
			// Lock mode complete
			pad->Phase=0; // Accept normal dualshock
		}
		break;

	case 70: // DualShock 2 check pressure sensitive possible
		if (scePadInfoPressMode(padNum, 0)==1)
		{
			pad->Phase = 76;
			break;
		}
		pad->Phase = 99;
		break;

	case 76: // DualShock2 enable pressure sensitive mode (asynchronous function)
		if (scePadEnterPressMode(padNum, 0)==1) pad->Phase++;
		break;

	case 77: // Dualshock2 check status of request pressure sensitive mode
		if (scePadGetReqState(padNum, 0)==scePadReqStateFaild) pad->Phase--;
		if (scePadGetReqState(padNum, 0)==scePadReqStateComplete)
		{
			pad->Phase=80;
		}
		break;

		// DualShock 2 Controller
	case 80: // Set motors
		if (scePadInfoAct(padNum, 0, -1, 0)==0)
		{
			pad->Phase = 99;
		}

		act_align[0] = 0; // Offset 0 for motor0
		act_align[1] = 1; // Offset 1 for motor1

		act_align[2] = 0xff;
		act_align[3] = 0xff;
		act_align[4] = 0xff;
		act_align[5] = 0xff;

		// Asynchronous function
		if (scePadSetActAlign(padNum, 0, act_align)==0) break;
		pad->Phase++;
		break;


	case 81:
		if ( scePadGetState(padNum, 0) != scePadStateExecCmd )
		{
			pad->Phase = 99;
		}

		break;

	default:
		if ( state == scePadStateError ) break;

		if ( state == scePadStateStable || state == scePadStateFindCTP1 )
		{
			if ( pad->ShakeDur )
			{
				// Delegate the time left to the C implementation
				pad->ShakeDur = Pad_ShakeDurationLeft(pad->ShakeDur, (int32)Timer_GetTimeStepInMilliseconds());

				if ( pad->ShakeDur == 0 )
				{
					act_direct[0] = 0;
					act_direct[1] = 0;
					scePadSetActDirect(padNum, 0, act_direct);
				}
				else
				{
					act_direct[0] = 0;
					act_direct[1] = (unsigned char) pad->ShakeFreq;
					scePadSetActDirect(padNum, 0, act_direct);
				}
			}

			if (scePadRead( padNum, 0, rdata )==0)
			{
				ControllerState_Clear(&pad->NewState);
				break;
			}

			if ((rdata[0] == 0))
			{
				paddata = (unsigned short) ( 0xffff ^ ((rdata[2]<<8)|rdata[3]) );
				rterm_id = (rdata[1]);

				if ( (rterm_id>>4) == 7 ) // DUALSHOCK
				{
					if (!RecordGame_IsPlayingBack() && !RecordChase_ShouldThisPadBeLeftAlone(padNum)) // rouz edit (ChatGPT)
					{
						tpad = paddata;

						pad->NewState.DPadUp			= ( tpad & SCE_PADLup )	   ? 255 : 0;
						pad->NewState.DPadDown		= ( tpad & SCE_PADLdown )  ? 255 : 0;
						pad->NewState.DPadLeft		= ( tpad & SCE_PADLleft )  ? 255 : 0;
						pad->NewState.DPadRight		= ( tpad & SCE_PADLright ) ? 255 : 0;
						pad->NewState.Triangle		= ( tpad & SCE_PADRup )	   ? 255 : 0;
						pad->NewState.Cross			= ( tpad & SCE_PADRdown )  ? 255 : 0;
						pad->NewState.Square			= ( tpad & SCE_PADRleft )  ? 255 : 0;
						pad->NewState.Circle			= ( tpad & SCE_PADRright ) ? 255 : 0;
						pad->NewState.Start			= ( tpad & SCE_PADstart )  ? 255 : 0;
						pad->NewState.Select			= ( tpad & SCE_PADselect ) ? 255 : 0;
						pad->NewState.LeftShoulder1	= ( tpad & SCE_PADL1 )	   ? 255 : 0;
						pad->NewState.LeftShoulder2	= ( tpad & SCE_PADL2 )	   ? 255 : 0;
						pad->NewState.RightShoulder1 = ( tpad & SCE_PADR1 )	   ? 255 : 0;
						pad->NewState.RightShoulder2 = ( tpad & SCE_PADR2 )	   ? 255 : 0;
						pad->NewState.LeftShock		= ( tpad & SCE_PADi )	   ? 255 : 0;
						pad->NewState.RightShock		= ( tpad & SCE_PADj )	   ? 255 : 0;
						pad->NewState.RightStickX	= (short)rdata[4];
						pad->NewState.RightStickY	= (short)rdata[5];
						pad->NewState.LeftStickX		= (short)rdata[6];
						pad->NewState.LeftStickY		= (short)rdata[7];

						#define CLAMP_AXIS(x) (((x) < 43 && (x) >= -42) ? 0 : (((x) > 0) ? (Max((x)-42, 0)*127/85) : Min((x)+42, 0)*127/85))
						#define FIX_AXIS(x) CLAMP_AXIS((x)-128)

						pad->NewState.RightStickX = FIX_AXIS(pad->NewState.RightStickX);
						pad->NewState.RightStickY = FIX_AXIS(pad->NewState.RightStickY);
						pad->NewState.LeftStickX	 = FIX_AXIS(pad->NewState.LeftStickX);
						pad->NewState.LeftStickY	 = FIX_AXIS(pad->NewState.LeftStickY);

						#undef FIX_AXIS
						#undef CLAMP_AXIS
					}
				}
				else if ( (rterm_id>>4) == 4 ) // Controller (digital)
				{
					if ( padNum == 0 )
						Input_obsoleteControllerMessage = true; // rouz edit (ChatGPT)
					ControllerState_Clear(&pad->NewState);
				}

				if ( pad->NewState.IsAnyButtonPressed() )
					pad->LastTimeTouched = (*Timer_GetTimeInMilliseconds());

				break;
			}

			if ( ++pad->iCurrHornHistory >= PAD_HORNHISTORY_SIZE )
				pad->iCurrHornHistory = 0;

			pad->bHornHistory[pad->iCurrHornHistory] = Pad_GetHorn(pad);
			ControllerState_Clear(&pad->NewState);
			return;
		}
		break;
	}

	if ( padNum == 0 )
	{
		Input_oldDisplayNoControllerMessage = Input_displayNoControllerMessage; // rouz edit (ChatGPT)
		if ( state == scePadStateDiscon )
		{
			Input_displayNoControllerMessage = true; // rouz edit (ChatGPT)
			pad->Phase = 0;
		}
		else
			Input_displayNoControllerMessage = false; // rouz edit (ChatGPT)
	}

	if ( ++pad->iCurrHornHistory >= PAD_HORNHISTORY_SIZE )
		pad->iCurrHornHistory = 0;

	pad->bHornHistory[pad->iCurrHornHistory] = Pad_GetHorn(pad);

	if ( !Input_displayNoControllerMessage ) // rouz edit (ChatGPT)
		Game_bDemoMode = false;
#endif

#if (defined GTA_PS2 || defined FIX_BUGS)
	if (!RecordGame_IsPlayingBack() && !RecordChase_ShouldThisPadBeLeftAlone(padNum)) // rouz edit (ChatGPT)
#endif
	{
		pad->NewState = Input_ReconcileControllers(&pad->PCTempKeyState, &pad->PCTempJoyState); // rouz edit (ChatGPT)
		pad->NewState = Input_ReconcileControllers(&pad->PCTempMouseState, &pad->NewState); // rouz edit (ChatGPT)
	}

	ControllerState_Clear(&pad->PCTempJoyState);
	ControllerState_Clear(&pad->PCTempKeyState);
	ControllerState_Clear(&pad->PCTempMouseState);

	Pad_ProcessPCSpecificStuff(pad);

	if (ControllerState_CheckForInput(&pad->NewState))
		pad->LastTimeTouched = (*Timer_GetTimeInMilliseconds());
	
	if ( ++pad->iCurrHornHistory >= PAD_HORNHISTORY_SIZE )
		pad->iCurrHornHistory = 0;

	pad->bHornHistory[pad->iCurrHornHistory] = Pad_GetHorn(pad);

	for (int32 i = PAD_DRUNK_STEERING_BUFFER_SIZE - 2; i >= 0; i--) {
		pad->SteeringLeftRightBuffer[i + 1] = pad->SteeringLeftRightBuffer[i];
	}

	if ( !Input_displayNoControllerMessage ) // rouz edit (ChatGPT)
		Game_bDemoMode = false;

	if ( pad->JustOutOfFrontend != 0 )
		--pad->JustOutOfFrontend;
}

void
Pad_DoCheats(void)
{
#ifdef DETECT_PAD_INPUT_SWITCH
	if (Input_affectedByController) // rouz edit (ChatGPT)
#endif
		Pad_DoCheatsPad(Pad_GetPad(0), 0);
}

void
Pad_DoCheatsPad(CPad *pad, int16 unk)
{
#ifdef GTA_PS2_STUFF
	if ( Pad_GetTriangleJustDown(pad) )
		Pad_AddToCheatString(pad, 'T');

	if ( Pad_GetCircleJustDown(pad) )
		Pad_AddToCheatString(pad, 'C');

	if ( Pad_GetCrossJustDown(pad) )
		Pad_AddToCheatString(pad, 'X');

	if ( Pad_GetSquareJustDown(pad) )
		Pad_AddToCheatString(pad, 'S');

	if ( Pad_GetDPadUpJustDown(pad) )
		Pad_AddToCheatString(pad, 'U');

	if ( Pad_GetDPadDownJustDown(pad) )
		Pad_AddToCheatString(pad, 'D');

	if ( Pad_GetDPadLeftJustDown(pad) )
		Pad_AddToCheatString(pad, 'L');

	if ( Pad_GetDPadRightJustDown(pad) )
		Pad_AddToCheatString(pad, 'R');

	if ( Pad_GetLeftShoulder1JustDown(pad) )
		Pad_AddToCheatString(pad, '1');

	if ( Pad_GetLeftShoulder2JustDown(pad) )
		Pad_AddToCheatString(pad, '2');

	if ( Pad_GetRightShoulder1JustDown(pad) )
		Pad_AddToCheatString(pad, '3');

	if ( Pad_GetRightShoulder2JustDown(pad) )
		Pad_AddToCheatString(pad, '4');
#endif
}

void
Pad_StopPadsShaking(void)
{
	Pad_StopShaking(Pad_GetPad(0), 0);
}

void
Pad_StopShaking(CPad *pad, int16 padNum)
{
#ifdef GTA_PS2_STUFF
	pad->ShakeFreq = 0;
	pad->ShakeDur = 0;

#ifdef GTA_PS2
	if ( pad->Phase == 99 )
	{
		act_direct[0] = 0;
		act_direct[1] = 0;
		scePadSetActDirect(padNum, 0, act_direct);
	}
#endif

#endif
}

CPad *
Pad_GetPad(int32 pad)
{
	return &Pads[pad];
}
#ifdef DETECT_PAD_INPUT_SWITCH
#define CURMODE (Input_affectedByController ? pad->Mode : 0) // rouz edit (ChatGPT)
#else
#define CURMODE (pad->Mode)
#endif

int16
Pad_GetSteeringLeftRight(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return 0;

	int16 value;
	switch (CURMODE)
	{
		case 0:
		case 2:
		{
			int16 axis = pad->NewState.LeftStickX;
			int16 dpad = (pad->NewState.DPadRight - pad->NewState.DPadLeft) / 2;

			// Delegate the choice between the axis and the pad to the C implementation
			value = Pad_AxisOrDPad(axis, dpad);

			pad->SteeringLeftRightBuffer[0] = value;
			value = pad->SteeringLeftRightBuffer[pad->DrunkDrivingBufferUsed];

			break;
		}

		case 1:
		case 3:
		{
			pad->SteeringLeftRightBuffer[0] = pad->NewState.LeftStickX;
			value = pad->SteeringLeftRightBuffer[pad->DrunkDrivingBufferUsed];
			break;
		}
		default:
		{
			value = 0;
			break;
		}
	}

	return value;
}

int16
Pad_GetSteeringUpDown(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return 0;

	switch (CURMODE)
	{
		case 0:
		case 2:
		{
			int16 axis = pad->NewState.LeftStickY;
			int16 dpad = (pad->NewState.DPadDown - pad->NewState.DPadUp) / 2;

			// Delegate the choice between the axis and the pad to the C implementation
			return Pad_AxisOrDPad(axis, dpad);

			break;
		}

		case 1:
		case 3:
		{
			return pad->NewState.LeftStickY;

			break;
		}
	}

	return 0;
}

int16
Pad_GetCarGunUpDown(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return 0;

	switch (CURMODE)
	{
		case 0:
		case 1:
		case 2:
		{
			return pad->NewState.RightStickY;

			break;
		}

		case 3:
		{
			return (pad->NewState.DPadUp - pad->NewState.DPadDown) / 2;

			break;
		}
	}

	return 0;
}

int16
Pad_GetCarGunLeftRight(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return 0;

	switch (CURMODE)
	{
		case 0:
		case 1:
		case 2:
		{
			return pad->NewState.RightStickX;

			break;
		}

		case 3:
		{
			return (pad->NewState.DPadRight - pad->NewState.DPadLeft) / 2;

			break;
		}
	}

	return 0;
}

int16
Pad_GetPedWalkLeftRight(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return 0;

	switch (CURMODE)
	{
		case 0:
		case 2:
		{
			int16 axis = pad->NewState.LeftStickX;
			int16 dpad = (pad->NewState.DPadRight - pad->NewState.DPadLeft) / 2;

			// Delegate the choice between the axis and the pad to the C implementation
			return Pad_AxisOrDPad(axis, dpad);

			break;
		}

		case 1:
		case 3:
		{
			return pad->NewState.LeftStickX;

			break;
		}
	}

	return 0;
}

int16
Pad_GetPedWalkUpDown(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return 0;

	switch (CURMODE)
	{
		case 0:
		case 2:
		{
			int16 axis = pad->NewState.LeftStickY;
			int16 dpad = (pad->NewState.DPadDown - pad->NewState.DPadUp) / 2;

			// Delegate the choice between the axis and the pad to the C implementation
			return Pad_AxisOrDPad(axis, dpad);

			break;
		}

		case 1:
		case 3:
		{
			return pad->NewState.LeftStickY;

			break;
		}
	}

	return 0;
}

int16
Pad_GetAnalogueUpDown(CPad *pad)
{
	switch (CURMODE)
	{
		case 0:
		case 2:
		{
			int16 axis = pad->NewState.LeftStickY;
			int16 dpad = (pad->NewState.DPadDown - pad->NewState.DPadUp) / 2;

			// Delegate the choice between the axis and the pad to the C implementation
			return Pad_AxisOrDPad(axis, dpad);

			break;
		}

		case 1:
		case 3:
		{
			return pad->NewState.LeftStickY;

			break;
		}
	}

	return 0;
}

int16
Pad_GetAnalogueLeftRight(CPad *pad)
{
	switch (CURMODE)
	{
		case 0:
		case 2:
		{
			int16 axis = pad->NewState.LeftStickX;
			int16 dpad = (pad->NewState.DPadRight - pad->NewState.DPadLeft) / 2;

			// Delegate the choice between the axis and the pad to the C implementation
			return Pad_AxisOrDPad(axis, dpad);

			break;
		}

		case 1:
		case 3:
		{
			return pad->NewState.LeftStickX;

			break;
		}
	}

	return 0;
}

bool
Pad_GetLookLeft(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return false;

	return !!(pad->NewState.LeftShoulder2 && !pad->NewState.RightShoulder2);
}

bool
Pad_GetLookRight(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return false;

	return !!(pad->NewState.RightShoulder2 && !pad->NewState.LeftShoulder2);
}


bool
Pad_GetLookBehindForCar(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return false;

	return !!(pad->NewState.RightShoulder2 && pad->NewState.LeftShoulder2);
}

bool
Pad_GetLookBehindForPed(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return false;

	return !!pad->NewState.RightShock;
}

bool
Pad_GetHorn(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return false;

	switch (CURMODE)
	{
		case 0:
		{
			return !!pad->NewState.LeftShock;

			break;
		}

		case 1:
		{
			return !!pad->NewState.LeftShoulder1;

			break;
		}

		case 2:
		{
			return !!pad->NewState.RightShoulder1;

			break;
		}

		case 3:
		{
			return !!pad->NewState.LeftShock;

			break;
		}
	}

	return false;
}

bool
Pad_HornJustDown(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return false;

	switch (CURMODE)
	{
		case 0:
		{
			return !!(pad->NewState.LeftShock && !pad->OldState.LeftShock);

			break;
		}

		case 1:
		{
			return !!(pad->NewState.LeftShoulder1 && !pad->OldState.LeftShoulder1);

			break;
		}

		case 2:
		{
			return !!(pad->NewState.RightShoulder1 && !pad->OldState.RightShoulder1);

			break;
		}

		case 3:
		{
			return !!(pad->NewState.LeftShock && !pad->OldState.LeftShock);

			break;
		}
	}

	return false;
}

bool
Pad_GetCarGunFired(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return false;

	switch (CURMODE)
	{
		case 0:
		case 1:
		case 2:
		{
			return !!pad->NewState.Circle;

			break;
		}

		case 3:
		{
			return !!pad->NewState.RightShoulder1;

			break;
		}
	}

	return false;
}

bool
Pad_CarGunJustDown(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return false;

	switch (CURMODE)
	{
		case 0:
		case 1:
		case 2:
		{
			return !!(pad->NewState.Circle && !pad->OldState.Circle);

			break;
		}

		case 3:
		{
			return !!(pad->NewState.RightShoulder1 && !pad->OldState.RightShoulder1);

			break;
		}
	}

	return false;
}

int16
Pad_GetHandBrake(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return 0;

	switch (CURMODE)
	{
		case 0:
		case 1:
		{
			return pad->NewState.RightShoulder1;

			break;
		}

		case 2:
		{
			return pad->NewState.Triangle;

			break;
		}

		case 3:
		{
			return pad->NewState.LeftShoulder1;

			break;
		}
	}

	return 0;
}

int16
Pad_GetBrake(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return 0;

	switch (CURMODE)
	{
		case 0:
		case 2:
		{
			return pad->NewState.Square;

			break;
		}

		case 1:
		{
			return pad->NewState.Square;

			break;
		}

		case 3:
		{
			int16 axis = 2 * pad->NewState.RightStickY;

			if ( axis < 0 )
				return 0;
			else
				return axis;

			break;
		}
	}

	return 0;
}

bool
Pad_GetExitVehicle(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return false;


	if ( pad->JustOutOfFrontend != 0 )
		return false;

	switch (CURMODE)
	{
		case 0:
		case 1:
		case 3:
		{
			return !!pad->NewState.Triangle;

			break;
		}

		case 2:
		{
			return !!pad->NewState.LeftShoulder1;

			break;
		}
	}

	return false;
}

bool
Pad_ExitVehicleJustDown(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return false;

	if ( pad->JustOutOfFrontend != 0 )
		return false;

	switch (CURMODE)
	{
		case 0:
		case 1:
		case 3:
		{
			return !!(pad->NewState.Triangle && !pad->OldState.Triangle);

			break;
		}

		case 2:
		{
			return !!(pad->NewState.LeftShoulder1 && !pad->OldState.LeftShoulder1);

			break;
		}
	}

	return false;
}

int32
Pad_GetWeapon(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return false;

	switch (CURMODE)
	{
		case 0:
		case 1:
		{
			return pad->NewState.Circle;

			break;
		}

		case 2:
		{
			return pad->NewState.Cross;

			break;
		}

		case 3:
		{
			return pad->NewState.RightShoulder1;

			break;
		}
	}

	return false;
}

bool
Pad_WeaponJustDown(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return false;

	switch (CURMODE)
	{
		case 0:
		case 1:
		{
			return !!(pad->NewState.Circle && !pad->OldState.Circle);

			break;
		}

		case 2:
		{
			return !!(pad->NewState.Cross && !pad->OldState.Cross);

			break;
		}

		case 3:
		{
			return !!(pad->NewState.RightShoulder1 && !pad->OldState.RightShoulder1);

			break;
		}
	}

	return false;
}

int16
Pad_GetAccelerate(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return 0;

	switch (CURMODE)
	{
		case 0:
		case 2:
		{
			return pad->NewState.Cross;

			break;
		}

		case 1:
		{
			return pad->NewState.Cross;

			break;
		}

		case 3:
		{
			int16 axis = -2 * pad->NewState.RightStickY;

			if ( axis < 0 )
				return 0;
			else
				return axis;

			break;
		}
	}

	return 0;
}

bool
Pad_CycleCameraModeJustDown(CPad *pad)
{
	bool result;
	switch (CURMODE)
	{
		case 0:
		case 2:
		case 3:
		{
			result = !!(pad->NewState.Select && !pad->OldState.Select);

			break;
		}

		case 1:
		{
			result = !!(pad->NewState.DPadUp && !pad->OldState.DPadUp);

			break;
		}
		default:
		{
			result = false;
			break;
		}
	}

	if (!result)
	{
		switch (CURMODE)
		{
			case 1:
			{
				result = !!(pad->NewState.DPadDown && !pad->OldState.DPadDown);
				break;
			}
			default:
			{
				result = false;
				break;
			}
		}
	}

	return result;
}

bool
Pad_CycleCameraModeUpJustDown(CPad *pad)
{
	switch (CURMODE)
	{
		case 0:
		case 2:
		case 3:
		{
			return !!(pad->NewState.Select && !pad->OldState.Select);

			break;
		}

		case 1:
		{
			return !!(pad->NewState.DPadUp && !pad->OldState.DPadUp);

			break;
		}
	}

	return false;
}

bool
Pad_CycleCameraModeDownJustDown(CPad *pad)
{
	switch (CURMODE)
	{
		case 0:
		case 2:
		case 3:
		{
			return false;

			break;
		}

		case 1:
		{
			return !!(pad->NewState.DPadDown && !pad->OldState.DPadDown);

			break;
		}
	}

	return false;
}

bool
Pad_ChangeStationJustDown(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return false;

	switch (CURMODE)
	{
		case 0:
		{
			return !!(pad->NewState.LeftShoulder1 && !pad->OldState.LeftShoulder1);

			break;
		}

		case 1:
		{
			return !!(pad->NewState.Select && !pad->OldState.Select);

			break;
		}

		case 2:
		{
			return !!(pad->NewState.LeftShock && !pad->OldState.LeftShock);

			break;
		}

		case 3:
		{
			return !!(pad->NewState.Circle && !pad->OldState.Circle);

			break;
		}
	}

	return false;
}

bool
Pad_CycleWeaponLeftJustDown(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return false;

	return !!(pad->NewState.LeftShoulder2 && !pad->OldState.LeftShoulder2);
}

bool
Pad_CycleWeaponRightJustDown(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return false;

	return !!(pad->NewState.RightShoulder2 && !pad->OldState.RightShoulder2);
}

bool
Pad_GetTarget(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return false;

	switch (CURMODE)
	{
		case 0:
		case 1:
		case 2:
		{
			return !!pad->NewState.RightShoulder1;

			break;
		}

		case 3:
		{
			return !!pad->NewState.LeftShoulder1;

			break;
		}
	}

	return false;
}

bool
Pad_TargetJustDown(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return false;

	switch (CURMODE)
	{
		case 0:
		case 1:
		case 2:
		{
			return !!(pad->NewState.RightShoulder1 && !pad->OldState.RightShoulder1);

			break;
		}

		case 3:
		{
			return !!(pad->NewState.LeftShoulder1 && !pad->OldState.LeftShoulder1);

			break;
		}
	}

	return false;
}

bool
Pad_CollectPickupJustDown(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return false;

	switch (CURMODE)
	{
		case 0:
		case 1:
		{
			return !!(pad->NewState.LeftShoulder1 && !pad->OldState.LeftShoulder1);

			break;
		}
		case 2:
		{
			return !!(pad->NewState.Triangle && !pad->OldState.Triangle);

			break;
		}

		case 3:
		{
			return !!(pad->NewState.Circle && !pad->OldState.Circle);

			break;
		}
	}

	return false;
}

bool
Pad_DuckJustDown(CPad *pad)
{
	if (Pad_ArePlayerControlsDisabled(pad))
		return false;

	return !!(pad->NewState.LeftShock && !pad->OldState.LeftShock);
}

bool
Pad_JumpJustDown(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return false;

	return !!(pad->NewState.Square && !pad->OldState.Square);
}

bool
Pad_GetSprint(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return false;

	switch (CURMODE)
	{
		case 0:
		case 1:
		case 3:
		{
			return !!pad->NewState.Cross;

			break;
		}

		case 2:
		{
			return !!pad->NewState.Circle;

			break;
		}
	}

	return false;
}

bool
Pad_ShiftTargetLeftJustDown(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return false;

	return !!(pad->NewState.LeftShoulder2 && !pad->OldState.LeftShoulder2);
}

bool
Pad_ShiftTargetRightJustDown(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return false;

	return !!(pad->NewState.LeftShoulder1 && !pad->OldState.LeftShoulder1) || !!(pad->NewState.RightShoulder2 && !pad->OldState.RightShoulder2);
}

bool
Pad_GetAnaloguePadUp(CPad *pad)
{
	static int16 oldfStickY = 0;

	// Delegate to the C implementation
	return PadLogic_AnalogueEdge(Pad_GetLeftStickY(Pad_GetPad(0)), &oldfStickY, true);
}

bool
Pad_GetAnaloguePadDown(CPad *pad)
{
	static int16 oldfStickY = 0;

	// Delegate to the C implementation
	return PadLogic_AnalogueEdge(Pad_GetLeftStickY(Pad_GetPad(0)), &oldfStickY, false);
}

bool
Pad_GetAnaloguePadLeft(CPad *pad)
{
	static int16 oldfStickX = 0;

	// Delegate to the C implementation
	return PadLogic_AnalogueEdge(Pad_GetLeftStickX(Pad_GetPad(0)), &oldfStickX, true);
}

bool
Pad_GetAnaloguePadRight(CPad *pad)
{
	static int16 oldfStickX = 0;

	// Delegate to the C implementation
	return PadLogic_AnalogueEdge(Pad_GetLeftStickX(Pad_GetPad(0)), &oldfStickX, false);
}

bool
Pad_GetAnaloguePadLeftJustUp(CPad *pad)
{
	static int16 oldfStickX = 0;

	int16 X = Pad_GetPedWalkLeftRight(Pad_GetPad(0));

	if ( X == 0 && oldfStickX < 0 )
	{
		oldfStickX = 0;

		return true;
	}
	else
	{
		oldfStickX = X;

		return false;
	}
}

bool
Pad_GetAnaloguePadRightJustUp(CPad *pad)
{
	static int16 oldfStickX = 0;

	int16 X = Pad_GetPedWalkLeftRight(Pad_GetPad(0));

	if ( X == 0 && oldfStickX > 0 )
	{
		oldfStickX = 0;

		return true;
	}
	else
	{
		oldfStickX = X;

		return false;
	}
}

bool
Pad_ForceCameraBehindPlayer(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return false;

	switch (CURMODE)
	{
		case 0:
		case 1:
		{
			return !!pad->NewState.LeftShoulder1;

			break;
		}

		case 2:
		{
			return !!pad->NewState.Triangle;

			break;
		}

		case 3:
		{
			return !!pad->NewState.Circle;

			break;
		}
	}

	return false;
}

bool
Pad_SniperZoomIn(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return false;

	switch (CURMODE)
	{
		case 0:
		case 1:
		case 3:
		{
			return !!pad->NewState.Square;

			break;
		}

		case 2:
		{
			return !!pad->NewState.Triangle;

			break;
		}
	}

	return false;
}

bool
Pad_SniperZoomOut(CPad *pad)
{
	if ( Pad_ArePlayerControlsDisabled(pad) )
		return false;

	switch (CURMODE)
	{
		case 0:
		case 1:
		case 3:
		{
			return !!pad->NewState.Cross;

			break;
		}

		case 2:
		{
			return !!pad->NewState.Square;

			break;
		}
	}

	return false;
}

#undef CURMODE

int16
Pad_SniperModeLookLeftRight(CPad *pad)
{
	int16 axis = pad->NewState.LeftStickX;
	int16 dpad = (pad->NewState.DPadRight - pad->NewState.DPadLeft) / 2;

	// Delegate to the C implementation
	return PadLogic_SniperAxis(axis, dpad);
}

int16
Pad_SniperModeLookUpDown(CPad *pad)
{
	int16 axis = pad->NewState.LeftStickY;
	int16 dpad;

#ifdef FIX_BUGS
	axis = -axis;
#endif
	if (Input_invertPadLook) {
		axis = -axis;
		dpad = (pad->NewState.DPadDown - pad->NewState.DPadUp) / 2;
	} else {
		dpad = (pad->NewState.DPadUp - pad->NewState.DPadDown) / 2;
	}

	// Delegate to the C implementation
	return PadLogic_SniperAxis(axis, dpad);
}

int16
Pad_LookAroundLeftRight(CPad *pad)
{
	float axis = Pad_GetPad(0)->NewState.RightStickX;

	// Delegate to the C implementation
	return PadLogic_LookAroundAxis(axis, Pad_GetLookBehindForPed(pad), Camera_Cam0Using3rdPersonMouseCam(), 10.0f);
}

int16
Pad_LookAroundUpDown(CPad *pad)
{
	int16 axis = Pad_GetPad(0)->NewState.RightStickY;
#ifdef FIX_BUGS
	axis = -axis;
#endif
	if (Input_invertPadLook)
		axis = -axis;

	// Delegate to the C implementation
	return PadLogic_LookAroundAxis(axis, Pad_GetLookBehindForPed(pad), Camera_Cam0Using3rdPersonMouseCam(), 40.0f);
}

void
Pad_ResetAverageWeapon(CPad *pad)
{
	pad->AverageWeapon = Pad_GetWeapon(pad);
	pad->AverageEntries = 1;
}

void
Pad_PrintErrorMessage(void)
{
	if (Camera_GetWideScreenOn())
		return;

	if ( Input_displayNoControllerMessage && !Game_playingIntro && !Frontend_GetMenuActive() ) // rouz edit (ChatGPT)
	{
		PadDrawSolidRect(Rect_Make(SCREEN_STRETCH_X(20.0f), SCREEN_SCALE_FROM_BOTTOM(130.0f), SCREEN_STRETCH_FROM_RIGHT(20.0f), SCREEN_SCALE_Y(140.0f)), RGBA_Make(50, 50, 50, 210)); // rouz edit (Claude)
#ifdef FIX_BUGS
		Font_SetScale(SCREEN_SCALE_X(0.85f), SCREEN_SCALE_Y(1.0f));
#else
		Font_SetScale(0.85f, 1.0f);
#endif
		Font_SetJustifyOff();
		Font_SetBackgroundOff();
#ifdef FIX_BUGS
		Font_SetCentreSize(SCREEN_SCALE_X(DEFAULT_SCREEN_WIDTH - 20));
#else
		Font_SetCentreSize(SCREEN_WIDTH - 20);
#endif
		Font_SetCentreOn();
		Font_SetPropOn();
		Font_SetColor(RGBA_Make(255, 255, 200, 200)); // rouz edit (Claude)
		Font_SetFontStyle(FONT_STANDARD);
		Font_PrintString
		(
			SCREEN_WIDTH  / 2,
			SCREEN_HEIGHT / 2 - SCREEN_SCALE_Y(40.0f),
			Text_Get(&TheText,"NOCONT") // Please reconnect an analog controller (DUALSHOCK@) or analog controller (DUALSHOCK@2). to controller port 1 to continue
		);
	}
	else if ( Input_obsoleteControllerMessage ) // rouz edit (ChatGPT)
	{
		PadDrawSolidRect(Rect_Make(SCREEN_STRETCH_X(20.0f), SCREEN_SCALE_FROM_BOTTOM(130.0f), SCREEN_STRETCH_FROM_RIGHT(20.0f), SCREEN_SCALE_Y(140.0f)), RGBA_Make(50, 50, 50, 210)); // rouz edit (Claude)
#ifdef FIX_BUGS
		Font_SetScale(SCREEN_SCALE_X(0.85f), SCREEN_SCALE_Y(1.0f));
#else
		Font_SetScale(0.85f, 1.0f);
#endif
		Font_SetJustifyOff();
		Font_SetBackgroundOff();
#ifdef FIX_BUGS
		Font_SetCentreSize(SCREEN_SCALE_X(DEFAULT_SCREEN_WIDTH - 20));
#else
		Font_SetCentreSize(SCREEN_WIDTH - 20);
#endif
		Font_SetCentreOn();
		Font_SetPropOn();
		Font_SetColor(RGBA_Make(255, 255, 200, 200)); // rouz edit (Claude)
		Font_SetFontStyle(FONT_STANDARD);
		Font_PrintString
		(
			SCREEN_WIDTH  / 2,
			SCREEN_HEIGHT / 2 - SCREEN_SCALE_Y(40.0f),
			Text_Get(&TheText,"WRCONT") // The controller connected to controller port 1 is an unsupported controller. Grand Theft Auto III requires an analog controller (DUALSHOCK@) or analog controller (DUALSHOCK@2).
		);
	}

}

void LittleTest(void)
{
	static int32 Cunt = 0;

	Cunt++; // ???
}

void
Pad_ResetCheats(void)
{
	Weather_ReleaseWeather();

	gbFastTime = false;
	Population_givePedsWeapons = false; // rouz edit (ChatGPT)
	Timer_SetTimeScale(1.0f);

	Vehicle_bWheelsOnlyCheat = false;
	Vehicle_bAllDodosCheat = false;
	Vehicle_bCheat3 = false;
	Vehicle_bCheat4 = false;
	Vehicle_bCheat5 = false;
	Vehicle_bAllTaxisHaveNitro = false;
	Vehicle_bHoverCheat = false;
	Vehicle_bCheat8 = false;
	Vehicle_bCheat9 = false;
	Vehicle_bCheat10 = false;
#ifdef RESTORE_ALLCARSHELI_CHEAT
	bAllCarCheat = false;
#endif
	gbBlackCars = false;
	gbPinkCars = false;

	CarCtrl_bMadDriversCheat = false;
	TrafficLights_bGreenLightsCheat = false;
	Stats_ShowChaseStatOnScreen = 0;
	Ped_bNastyLimbsCheat = false;
	Ped_bFannyMagnetCheat = false;
	Ped_bPedCheat3 = false;

}

char *
Pad_EditString(char *pStr, int32 nSize)
{
	int32 pos = (int32)strlen(pStr);

	// letters
	for ( int32 i = 0; i < ('Z' - 'A' + 1); i++ )
	{
		if ( Input_GetCharJustDown(i + 'A') && pos < nSize - 1 ) // rouz edit (ChatGPT)
		{
			pStr[pos++] = i + 'A';
			pStr[pos] = '\0';
		}

		if ( Input_GetCharJustDown(i + 'a') && pos < nSize - 1 ) // rouz edit (ChatGPT)
		{
			pStr[pos++] = i + 'a';
			pStr[pos] = '\0';
		}
	}

	// numbers
	for ( int32 i = 0; i < ('9' - '0' + 1); i++ )
	{
		if ( Input_GetCharJustDown(i + '0') && pos < nSize - 1 ) // rouz edit (ChatGPT)
		{
			pStr[pos++] = i + '0';
			pStr[pos] = '\0';
		}
	}

	// space
	if ( Input_GetCharJustDown(' ') && pos < nSize - 1 ) // rouz edit (ChatGPT)
	{
		pStr[pos++] = ' ';
		pStr[pos] = '\0';
	}


	// del
	if ( Input_GetDeleteJustDown() || Input_GetBackspaceJustDown() ) // rouz edit (ChatGPT)
	{
		if ( pos > 0 )
			pStr[pos - 1] = '\0';
	}

	// extenter/up/down
	if ( Input_GetReturnJustDown() || Input_GetUpJustDown() || Input_GetDownJustDown() ) // rouz edit (ChatGPT)
		return nil;

	return pStr;
}

int32 *
Pad_EditCodesForControls(int32 *pRsKeys, int32 nSize)
{
	*pRsKeys = rsNULL;

	for ( int32 i = 0; i < 255; i++ )
	{
		if ( Input_GetCharJustDown(i) ) // rouz edit (ChatGPT)
			*pRsKeys = i;
	}

	for ( int32 i = 0; i < 12; i++ )
	{
		if ( Input_GetFJustDown(i) ) // rouz edit (ChatGPT)
			*pRsKeys = i + rsF1;
	}

	if ( Input_GetEscapeJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsESC;

	if ( Input_GetInsertJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsINS;

	if ( Input_GetDeleteJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsDEL;

	if ( Input_GetHomeJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsHOME;

	if ( Input_GetEndJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsEND;

	if ( Input_GetPageUpJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsPGUP;

	if ( Input_GetPageDownJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsPGDN;

	if ( Input_GetUpJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsUP;

	if ( Input_GetDownJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsDOWN;

	if ( Input_GetLeftJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsLEFT;

	if ( Input_GetRightJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsRIGHT;

	if ( Input_GetScrollLockJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsSCROLL;

	if ( Input_GetPauseJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsPAUSE;

	if ( Input_GetNumLockJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsNUMLOCK;

	if ( Input_GetDivideJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsDIVIDE;

	if ( Input_GetTimesJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsTIMES;

	if ( Input_GetMinusJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsMINUS;

	if ( Input_GetPlusJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsPLUS;

	if ( Input_GetPadEnterJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsPADENTER;

	if ( Input_GetPadDelJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsPADDEL;

	if ( Input_GetPad1JustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsPADEND;

	if ( Input_GetPad2JustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsPADDOWN;

	if ( Input_GetPad3JustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsPADPGDN;

	if ( Input_GetPad4JustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsPADLEFT;

	if ( Input_GetPad5JustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsPAD5;

	if ( Input_GetPad6JustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsPADRIGHT;

	if ( Input_GetPad7JustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsPADHOME;

	if ( Input_GetPad8JustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsPADUP;

	if ( Input_GetPad9JustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsPADPGUP;

	if ( Input_GetPad0JustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsPADINS;

	if ( Input_GetBackspaceJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsBACKSP;

	if ( Input_GetTabJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsTAB;

	if ( Input_GetCapsLockJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsCAPSLK;

	if ( Input_GetReturnJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsENTER;

	if ( Input_GetLeftShiftJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsLSHIFT;

	if ( Input_GetShiftJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsSHIFT;

	if ( Input_GetRightShiftJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsRSHIFT;

	if ( Input_GetLeftCtrlJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsLCTRL;

	if ( Input_GetRightCtrlJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsRCTRL;

	if ( Input_GetLeftAltJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsLALT;

	if ( Input_GetRightAltJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsRALT;

	if ( Input_GetLeftWinJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsLWIN;

	if ( Input_GetRightWinJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsRWIN;

	if ( Input_GetAppsJustDown() ) // rouz edit (ChatGPT)
		*pRsKeys = rsAPPS;

	return pRsKeys;
}

void
Pad_FixPadsAfterSave(void)
{
	Pad_UpdatePads();
	if ( Input_obsoleteControllerMessage ) // rouz edit (ChatGPT)
	{
		Input_obsoleteControllerMessage = false; // rouz edit (ChatGPT)
		Pad_GetPad(0)->Phase = 0;
	}
}

//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)

//+ rouz edit (ChatGPT)
#if defined RW_D3D9 || defined RWLIBS
bool InputState_BackendHasMouse(void)
{
    // Borrow the current platform mouse availability
    return PSGLOBAL(mouse) != nil;
}
bool InputState_BackendMenuActive(void)
{
    // Borrow the current frontend flag without changing it
    return Frontend_GetMenuActive();
}
bool InputState_BackendNeedsExclusive(void)
{
    // Retain the platform's original exclusivity query
    return _InputMouseNeedsExclusive();
}
void InputState_BackendInitialiseMouse(bool exclusive)
{
    // Pass the selected exclusivity directly to the existing device initializer
    _InputInitialiseMouse(exclusive);
}
void InputState_BackendCapabilities(uint32_t *buttons,uint32_t *axes)
{
    // Query the original device-capability structure without changing failure handling
    DIDEVCAPS devCaps;
    devCaps.dwSize=sizeof(DIDEVCAPS);
    IDirectInputDevice8_GetCapabilities(PSGLOBAL(mouse), &devCaps); // rouz edit (Claude)
    *buttons=devCaps.dwButtons;
    *axes=devCaps.dwAxes;
}
#else
double InputState_BackendCursorX(void)
{
    // Retain the original cursor default if the platform query leaves it untouched
    double xpos=1.0f,ypos;
    glfwGetCursorPos(PSGLOBAL(window),&xpos,&ypos);
    return xpos;
}
#endif
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)

