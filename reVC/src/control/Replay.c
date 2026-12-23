//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#include "common.h"
#include "CollisionVector_native.h"
#ifdef GTA_REPLAY
#include "AnimBlendAssocGroup.h"
#include "AnimBlendAssociation.h"
#include "Bike.h"
#include "Boat.h"
#include "SpecialFX.h"
#include "CarCtrl.h"
#include "CivilianPed.h"
#include "CopPed.h"
#include "Wanted.h"
#include "Clock.h"
#include "DMAudio.h"
#include "Draw.h"
#include "Explosion.h"
#include "FileMgr.h"
#include "Fire.h"
#include "Frontend.h"
#include "Garages.h"
#include "Heli.h"
#include "main.h"
#include "Matrix.h"
#include "ModelIndices.h"
#include "ModelInfo.h"
#include "Object.h"
#include "Pad.h"
#include "Particle.h"
#include "PedAttractor.h"
#include "Phones.h"
#include "Pickups.h"
#include "Plane.h"
#include "Pools.h"
#include "Population.h"
#include "Projectile.h"
#include "ProjectileInfo.h"
#include "Replay.h"
#include "References.h"
#include "Pools.h"
#include "RpAnimBlend.h"
#include "RwHelper.h"
#include "CutsceneMgr.h"
#include "Skidmarks.h"
#include "Stinger.h"
#include "Streaming.h"
#include "Timer.h"
#include "Train.h"
#include "Weather.h"
#include "Zones.h"
#include "Font.h"
#include "Text.h"
#include "Camera.h"
#include "Radar.h"
#include "Fluff.h"
#include "WaterCreatures.h"
//+ rouz edit (Claude)
#include "Game.h"
#include "Weapon.h"
#include "WeaponInfo.h"
#include "WeaponEffects.h"
#include "PlayerPed.h"
#include "PlayerInfo.h"
#include "Ped.h"
#include "Automobile.h"
#include "Collision.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "AutomobileLayout.h"
#include "BikeLayout.h"
#include "BoatLayout.h"
#include "PhysicalLayout.h"
#include "VectorMath.h"
#include "MatrixMath.h"
#include "HandlingFlags.h"

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define AUTO(e) (&((CAutomobileStruct*)ENTCHK(e, ENTCHK_AUTO))->automobile) // rouz edit (Claude)
#define BIKE(e) (&((CBikeStruct*)ENTCHK(e, ENTCHK_BIKE))->bike) // rouz edit (Claude)
#define BOAT(e) (&((CBoatStruct*)ENTCHK(e, ENTCHK_BOAT))->boat) // rouz edit (Claude)
#define COP(e) ((CCopPedData*)((CPedStruct*)ENTCHK(e, ENTCHK_COP) + 1)) // rouz edit (Claude)
#define PLAYER(e) ((CPlayerPedData*)((CPedStruct*)ENTCHK(e, ENTCHK_PLAYER) + 1)) // rouz edit (Claude)

// The replay modes, camera modes, packet types and buffer states
enum {
	MODE_RECORD = 0,
	MODE_PLAYBACK = 1
};

enum {
	REPLAYCAMMODE_ASSTORED = 0,
	REPLAYCAMMODE_TOPDOWN,
	REPLAYCAMMODE_FIXED
};

enum {
	REPLAYPACKET_END = 0,
	REPLAYPACKET_VEHICLE,
	REPLAYPACKET_BIKE,
	REPLAYPACKET_PED_HEADER,
	REPLAYPACKET_PED_UPDATE,
	REPLAYPACKET_GENERAL,
	REPLAYPACKET_CLOCK,
	REPLAYPACKET_WEATHER,
	REPLAYPACKET_ENDOFFRAME,
	REPLAYPACKET_TIMER,
	REPLAYPACKET_BULLET_TRACES,
	REPLAYPACKET_PARTICLE,
	REPLAYPACKET_MISC
};

enum {
	REPLAYBUFFER_UNUSED = 0,
	REPLAYBUFFER_PLAYBACK = 1,
	REPLAYBUFFER_RECORD = 2
};

enum {
	NUM_REPLAYBUFFERS = 8,
	REPLAYBUFFERSIZE = 100000
};

// The packets stored in the replay buffers
typedef struct tGeneralPacket
{
	uint8 type;
	bool in_rcvehicle;
	CMatrix camera_pos;
	CVector player_pos;
} tGeneralPacket;
VALIDATE_SIZE(tGeneralPacket, 88);

typedef struct tClockPacket
{
	uint8 type;
	uint8 hours;
	uint8 minutes;
	uint8 __align;
} tClockPacket;
VALIDATE_SIZE(tClockPacket, 4);

typedef struct tWeatherPacket
{
	uint8 type;
	uint8 old_weather;
	uint8 new_weather;
	float interpolation;
} tWeatherPacket;
VALIDATE_SIZE(tWeatherPacket, 8);

typedef struct tTimerPacket
{
	uint8 type;
	uint32 timer;
} tTimerPacket;
VALIDATE_SIZE(tTimerPacket, 8);

typedef struct tPedHeaderPacket
{
	uint8 type;
	uint8 index;
	uint16 mi;
	uint8 pedtype;
	uint8 __align[3];
} tPedHeaderPacket;
VALIDATE_SIZE(tPedHeaderPacket, 8);

typedef struct tBulletTracePacket
{
	uint8 type;
	uint8 frames;
	uint8 lifetime;
	uint8 index;
	CVector inf;
	CVector sup;
} tBulletTracePacket;
VALIDATE_SIZE(tBulletTracePacket, 28);

typedef struct tEndOfFramePacket
{
	uint8 type;
	uint8 __align[3];
} tEndOfFramePacket;
VALIDATE_SIZE(tEndOfFramePacket, 4);

typedef struct tPedUpdatePacket
{
	uint8 type;
	uint8 index;
	int8 heading;
	int8 vehicle_index;
	CStoredAnimationState anim_state;
	CCompressedMatrixData matrix;
	uint16 weapon_model;
	int8 assoc_group_id;
	bool is_visible;
} tPedUpdatePacket;
VALIDATE_SIZE(tPedUpdatePacket, 40);

typedef struct tVehicleUpdatePacket
{
	uint8 type;
	uint8 index;
	uint8 health;
	uint8 acceleration;
	CCompressedMatrixData matrix;
	int8 door_angles[2];
	uint16 mi;
	uint32 panels;
	int8 velocityX;
	int8 velocityY;
	int8 velocityZ;
	union {
		int8 car_gun;
		int8 wheel_state;
	};
	uint8 wheel_susp_dist[4];
	uint8 wheel_rotation[4];
	uint8 door_status;
	uint8 primary_color;
	uint8 secondary_color;
	bool render_scorched;
	int8 skimmer_speed;
	int8 vehicle_type;
} tVehicleUpdatePacket;
VALIDATE_SIZE(tVehicleUpdatePacket, 52);

typedef struct tBikeUpdatePacket
{
	uint8 type;
	uint8 index;
	uint8 health;
	uint8 acceleration;
	CCompressedMatrixData matrix;
	int8 door_angles[2];
	uint16 mi;
	int8 velocityX;
	int8 velocityY;
	int8 velocityZ;
	int8 wheel_state;
	uint8 wheel_susp_dist[4];
	uint8 wheel_rotation[4];
	uint8 primary_color;
	uint8 secondary_color;
	int8 lean_angle;
	int8 wheel_angle;
} tBikeUpdatePacket;
VALIDATE_SIZE(tBikeUpdatePacket, 44);

typedef struct tParticlePacket
{
	uint8 type;
	uint8 particle_type;
	int8 dir_x;
	int8 dir_y;
	int8 dir_z;
	uint8 r;
	uint8 g;
	uint8 b;
	uint8 a;
	int16 pos_x;
	int16 pos_y;
	int16 pos_z;
	float size;
} tParticlePacket;
VALIDATE_SIZE(tParticlePacket, 20);

typedef struct tMiscPacket
{
	uint8 type;
	uint32 cam_shake_start;
	float cam_shake_strength;
	uint8 cur_area;
	uint8 video_cam : 1;
	uint8 lift_cam : 1;
} tMiscPacket;
VALIDATE_SIZE(tMiscPacket, 16);
//- rouz edit (Claude)
static CAddressInReplayBuffer Record;
static CAddressInReplayBuffer Playback;
static CPoolSnapshot VehiclePoolSnapshot;
static CPoolSnapshot PedPoolSnapshot;
static CPoolSnapshot ObjectPoolSnapshot;
static CPoolSnapshot PtrNodePoolSnapshot;
static CPoolSnapshot EntryInfoNodePoolSnapshot;
static CPoolSnapshot DummyPoolSnapshot;
static uint8 *pRadarBlips;
static uint8 *pStoredCam;
static uint8 *pWorld1;
static CReference *pEmptyReferences;
static CStoredDetailedAnimationState *pPedAnims;
static uint8 *pPickups;
static uint8 *pReferences;
static uint8 BufferStatus[NUM_REPLAYBUFFERS];
static uint8 Buffers[NUM_REPLAYBUFFERS][REPLAYBUFFERSIZE];
static bool bReplayEnabled = true;
static uint32 SlowMotion;
static bool bDoLoadSceneWhenDone;
static CPtrNode* WorldPtrList;
static CPtrNode* BigBuildingPtrList;
static CWanted PlayerWanted;
static CPlayerInfo PlayerInfo;
static uint32 Time1;
static uint32 Time2;
static uint32 Time3;
static uint32 Time4;
static uint32 Frame;
static uint8 ClockHours;
static uint8 ClockMinutes;
static uint16 OldWeatherType;
static uint16 NewWeatherType;
static float WeatherInterpolationValue;
static float TimeStepNonClipped;
static float TimeStep;
static float TimeScale;
static float CameraFixedX;
static float CameraFixedY;
static float CameraFixedZ;
static int32 OldRadioStation;
static int8 ReplayCameraMode;
static float LoadSceneX;
static float LoadSceneY;
static float LoadSceneZ;
static float CameraFocusX;
static float CameraFocusY;
static float CameraFocusZ;
static int ms_nNumCivMale_Stored;
static int ms_nNumCivFemale_Stored;
static int ms_nNumCop_Stored;
static int ms_nNumEmergency_Stored;
static int ms_nNumGang1_Stored;
static int ms_nNumGang2_Stored;
static int ms_nNumGang3_Stored;
static int ms_nNumGang4_Stored;
static int ms_nNumGang5_Stored;
static int ms_nNumGang6_Stored;
static int ms_nNumGang7_Stored;
static int ms_nNumGang8_Stored;
static int ms_nNumGang9_Stored;
static int ms_nNumDummy_Stored;
static int ms_nTotalCarPassengerPeds_Stored;
static int ms_nTotalCivPeds_Stored;
static int ms_nTotalGangPeds_Stored;
static int ms_nTotalPeds_Stored;
static int ms_nTotalMissionPeds_Stored;
static uint8* pGarages;
static CFire* FireArray;
static uint32 NumOfFires;
static uint8* paProjectileInfo;
static uint8* paProjectiles;
static uint8 CurrArea;
#ifdef FIX_BUGS
static int nHandleOfPlayerPed[NUMPLAYERS];
#endif

//+ rouz edit (Claude)
// The replay's own functions
//+ rouz edit (Claude)
// C version of M = M * CMatrix(1 - i); M.pos *= 1 - i; M += CMatrix(i) * target
static void
InterpolateMatrix(CMatrix *m, float interpolation, const CMatrix *target)
{
	CMatrix tmp;
	float scale[4][4];

	// Scale the current matrix with the RW update the C++ assignment did
	tmp.m_attachment = nil;
	tmp.m_hasRwMatrix = false;
	MatrixMath_SetScale(scale, 1.0f - interpolation);
	MatrixMath_Multiply(tmp.f, (const float (*)[4])m->f, (const float (*)[4])scale);
	Matrix_Assign(m, &tmp);
	m->px *= 1.0f - interpolation;
	m->py *= 1.0f - interpolation;
	m->pz *= 1.0f - interpolation;

	// Add the scaled target matrix
	MatrixMath_SetScale(scale, interpolation);
	MatrixMath_Multiply(tmp.f, (const float (*)[4])scale, (const float (*)[4])target->f);
	m->rx += tmp.rx; m->ry += tmp.ry; m->rz += tmp.rz;
	m->fx += tmp.fx; m->fy += tmp.fy; m->fz += tmp.fz;
	m->ux += tmp.ux; m->uy += tmp.uy; m->uz += tmp.uz;
	m->px += tmp.px; m->py += tmp.py; m->pz += tmp.pz;
}
//- rouz edit (Claude)

static void ApplyPanelDamageToCar(uint32 panels, CAutomobile* vehicle, bool flying);
static void RecordThisFrame(void);
static void GoToNextBlock(void);
static void StorePedUpdate(CPed *ped, int id);
static void StorePedAnimation(CPed *ped, CStoredAnimationState *state);
static void StoreDetailedPedAnimation(CPed *ped, CStoredDetailedAnimationState *state);
static void ProcessPedUpdate(CPed *ped, float interpolation, CAddressInReplayBuffer *buffer);
static void RetrievePedAnimation(CPed *ped, CStoredAnimationState *state);
static void RetrieveDetailedPedAnimation(CPed *ped, CStoredDetailedAnimationState *state);
static void PlaybackThisFrame(void);
static void TriggerPlaybackLastCoupleOfSeconds(uint32 start, uint8 cam_mode, float cam_x, float cam_y, float cam_z, uint32 slomo);
static bool FastForwardToTime(uint32 start);
static void StoreCarUpdate(CVehicle *vehicle, int id);
static void StoreBikeUpdate(CVehicle* vehicle, int id);
static void ProcessCarUpdate(CVehicle *vehicle, float interpolation, CAddressInReplayBuffer *buffer);
static void ProcessBikeUpdate(CVehicle* vehicle, float interpolation, CAddressInReplayBuffer* buffer);
static bool PlayBackThisFrameInterpolation(CAddressInReplayBuffer *buffer, float interpolation, uint32 *pTimer);
static void ProcessReplayCamera(void);
static void StoreStuffInMem(void);
static void RestoreStuffFromMem(void);
static void EmptyPedsAndVehiclePools(void);
static void EmptyAllPools(void);
static void MarkEverythingAsNew(void);
static void SaveReplayToHD(void);
static void PlayReplayFromHD(void);
static void FindFirstFocusCoordinate(CVector *coord);
static void ApplyLookAroundCam(void);
static size_t FindSizeOfPacket(uint8 type);
//- rouz edit (Claude)

static void ApplyPanelDamageToCar(uint32 panels, CAutomobile* vehicle, bool flying)
{
	if(Damage_GetPanelStatus(&AUTO(vehicle)->Damage, VEHPANEL_FRONT_LEFT) != Damage_GetPanelStatusFromWord(panels, VEHPANEL_FRONT_LEFT)){
		Damage_SetPanelStatus(&AUTO(vehicle)->Damage, VEHPANEL_FRONT_LEFT, Damage_GetPanelStatusFromWord(panels, VEHPANEL_FRONT_LEFT));
		Automobile_SetPanelDamage((CEntity*)vehicle, CAR_WING_LF, VEHPANEL_FRONT_LEFT, flying);
	}
	if(Damage_GetPanelStatus(&AUTO(vehicle)->Damage, VEHPANEL_FRONT_RIGHT) != Damage_GetPanelStatusFromWord(panels, VEHPANEL_FRONT_RIGHT)){
		Damage_SetPanelStatus(&AUTO(vehicle)->Damage, VEHPANEL_FRONT_RIGHT, Damage_GetPanelStatusFromWord(panels, VEHPANEL_FRONT_RIGHT));
		Automobile_SetPanelDamage((CEntity*)vehicle, CAR_WING_RF, VEHPANEL_FRONT_RIGHT, flying);
	}
	if(Damage_GetPanelStatus(&AUTO(vehicle)->Damage, VEHPANEL_REAR_LEFT) != Damage_GetPanelStatusFromWord(panels, VEHPANEL_REAR_LEFT)){
		Damage_SetPanelStatus(&AUTO(vehicle)->Damage, VEHPANEL_REAR_LEFT, Damage_GetPanelStatusFromWord(panels, VEHPANEL_REAR_LEFT));
		Automobile_SetPanelDamage((CEntity*)vehicle, CAR_WING_LR, VEHPANEL_REAR_LEFT, flying);
	}
	if(Damage_GetPanelStatus(&AUTO(vehicle)->Damage, VEHPANEL_REAR_RIGHT) != Damage_GetPanelStatusFromWord(panels, VEHPANEL_REAR_RIGHT)){
		Damage_SetPanelStatus(&AUTO(vehicle)->Damage, VEHPANEL_REAR_RIGHT, Damage_GetPanelStatusFromWord(panels, VEHPANEL_REAR_RIGHT));
		Automobile_SetPanelDamage((CEntity*)vehicle, CAR_WING_RR, VEHPANEL_REAR_RIGHT, flying);
	}
	if(Damage_GetPanelStatus(&AUTO(vehicle)->Damage, VEHPANEL_WINDSCREEN) != Damage_GetPanelStatusFromWord(panels, VEHPANEL_WINDSCREEN)){
		Damage_SetPanelStatus(&AUTO(vehicle)->Damage, VEHPANEL_WINDSCREEN, Damage_GetPanelStatusFromWord(panels, VEHPANEL_WINDSCREEN));
		Automobile_SetPanelDamage((CEntity*)vehicle, CAR_WINDSCREEN, VEHPANEL_WINDSCREEN, flying);
	}
	if(Damage_GetPanelStatus(&AUTO(vehicle)->Damage, VEHBUMPER_FRONT) != Damage_GetPanelStatusFromWord(panels, VEHBUMPER_FRONT)){
		Damage_SetPanelStatus(&AUTO(vehicle)->Damage, VEHBUMPER_FRONT, Damage_GetPanelStatusFromWord(panels, VEHBUMPER_FRONT));
		Automobile_SetPanelDamage((CEntity*)vehicle, CAR_BUMP_FRONT, VEHBUMPER_FRONT, flying);
	}
	if(Damage_GetPanelStatus(&AUTO(vehicle)->Damage, VEHBUMPER_REAR) != Damage_GetPanelStatusFromWord(panels, VEHBUMPER_REAR)){
		Damage_SetPanelStatus(&AUTO(vehicle)->Damage, VEHBUMPER_REAR, Damage_GetPanelStatusFromWord(panels, VEHBUMPER_REAR));
		Automobile_SetPanelDamage((CEntity*)vehicle, CAR_BUMP_REAR, VEHBUMPER_REAR, flying);
	}
}

void PrintElementsInPtrList(void) 
{
	for (CPtrNode* node = World_ms_bigBuildingsList[LEVEL_GENERIC].first; node; node = node->next) {
		/* Most likely debug print was present here */
	}
}

void Replay_Init(void)
{
		// Access raw storage through the C store or pool API
	CPool_InitSnapshot(&VehiclePoolSnapshot);
	CPool_InitSnapshot(&PedPoolSnapshot);
	CPool_InitSnapshot(&ObjectPoolSnapshot);
	CPool_InitSnapshot(&PtrNodePoolSnapshot);
	CPool_InitSnapshot(&EntryInfoNodePoolSnapshot);
	CPool_InitSnapshot(&DummyPoolSnapshot);
		pRadarBlips = nil;
	pStoredCam = nil;
	pWorld1 = nil;
	pEmptyReferences = nil;
	pPedAnims = nil;
	pPickups = nil;
	pReferences = nil;
	Replay_mode = MODE_RECORD; // rouz edit (ChatGPT)
	Playback.m_nOffset = 0;
	Playback.m_pBase = nil;
	Playback.m_bSlot = 0;
	Record.m_nOffset = 0;
	Record.m_pBase = nil;
	Record.m_bSlot = 0;
	for (int i = 0; i < NUM_REPLAYBUFFERS; i++)
		BufferStatus[i] = REPLAYBUFFER_UNUSED;
	Record.m_bSlot = 0;
	Record.m_pBase = Buffers[0];
	BufferStatus[0] = REPLAYBUFFER_RECORD;
	Buffers[0][Record.m_nOffset] = REPLAYPACKET_END;
	Replay_playingBackFromFile = false; // rouz edit (ChatGPT)
	bReplayEnabled = true;
	SlowMotion = 1;
	Replay_framesActiveLookAroundCam = 0; // rouz edit (ChatGPT)
	bDoLoadSceneWhenDone = false;
	MarkEverythingAsNew();
}

void Replay_DisableReplays(void)
{
	bReplayEnabled = false;
}

void Replay_EnableReplays(void)
{
	bReplayEnabled = true;
}

void PlayReplayFromHD(void);
void Replay_Update(void)
{
	// Enter the C scripted-path operation at the original call point
	if (Cutscene_IsProcessing() || Pad_ArePlayerControlsDisabled(Pad_GetPad(0)) || ScriptPaths_IsOneActive() || Frontend_GetMenuActive()) { // rouz edit (ChatGPT)
		Replay_Init();
		return;
	}
	switch (Replay_mode){ // rouz edit (ChatGPT)
	case MODE_RECORD:
		RecordThisFrame();
		break;
	case MODE_PLAYBACK:
		PlaybackThisFrame();
		break;
	}
	if (Draw_FadeValue || !bReplayEnabled)
		return;
	if (Replay_mode == MODE_PLAYBACK){ // rouz edit (ChatGPT)
		if (Input_GetFJustDown(0)) // rouz edit (ChatGPT)
			Replay_FinishPlayback();
	}
	else if (Replay_mode == MODE_RECORD){ // rouz edit (ChatGPT)
		if (Input_GetFJustDown(0)) // rouz edit (ChatGPT)
			Replay_TriggerPlayback(REPLAYCAMMODE_ASSTORED, 0.0f, 0.0f, 0.0f, false);
		if (Input_GetFJustDown(1)) // rouz edit (ChatGPT)
			SaveReplayToHD();
		if (Input_GetFJustDown(2)) // rouz edit (ChatGPT)
			PlayReplayFromHD();
#ifdef USE_BETA_REPLAY_MODE
		if (Input_GetFJustDown(3)) // rouz edit (ChatGPT)
			TriggerPlaybackLastCoupleOfSeconds(5000, REPLAYCAMMODE_TOPDOWN, 0.0f, 0.0f, 0.0f, 4);
#endif
	}
}

static void RecordThisFrame(void)
{
	uint32 memory_required = sizeof(tGeneralPacket) + sizeof(tClockPacket) + sizeof(tWeatherPacket) + sizeof(tTimerPacket) + sizeof(tMiscPacket);
	CVehiclePool* vehiclesT = Pools_GetVehiclePool();
		// Access raw storage through the C store or pool API
	for (int i = 0; i < CPool_GetSize(vehiclesT); i++) {
		// Access raw storage through the C store or pool API
		CVehicle* v = ((CVehicle*)CPool_GetSlot(vehiclesT, i));
			if (v && ENT(v)->m_rwObject && ENT(v)->m_modelIndex != MI_AIRTRAIN && ENT(v)->m_modelIndex != MI_TRAIN) {
			if ((VEH(v)->m_vehType == VEHICLE_TYPE_BIKE))
				memory_required += sizeof(tBikeUpdatePacket);
			else
				memory_required += sizeof(tVehicleUpdatePacket);
		}
	}
	CPedPool* pedsT = Pools_GetPedPool();
		// Access raw storage through the C store or pool API
	for (int i = 0; i < CPool_GetSize(pedsT); i++) {
		// Access raw storage through the C store or pool API
		CPed* p = ((CPed*)CPool_GetSlot(pedsT, i));
			if (!p || !ENT(p)->m_rwObject)
			continue;
		if (!PED(p)->bHasAlreadyBeenRecorded) {
			memory_required += sizeof(tPedHeaderPacket);
		}
		memory_required += sizeof(tPedUpdatePacket);
	}
	for (uint8 i = 0; i < NUMBULLETTRACES; i++) {
		if (!BulletTraces_aTraces[i].m_bInUse)
			continue;
		memory_required += sizeof(tBulletTracePacket);
	}
	memory_required += sizeof(tEndOfFramePacket) + 1; // 1 for Record.m_pBase[Record.m_nOffset] = REPLAYPACKET_END;
	if (Record.m_nOffset + memory_required > REPLAYBUFFERSIZE - 16)
		GoToNextBlock();
	tGeneralPacket* general = (tGeneralPacket*)&Record.m_pBase[Record.m_nOffset];
	general->type = REPLAYPACKET_GENERAL;
	memcpy(&general->camera_pos, Camera_GetMatrixMutable(), sizeof(general->camera_pos.f)); // rouz edit (Claude)
	PlayerInfo_GetPlayerCoors(&general->player_pos); // rouz edit (Claude)
	general->in_rcvehicle = World_Players[World_PlayerInFocus].m_pRemoteVehicle ? true : false;
	Record.m_nOffset += sizeof(*general);
	tClockPacket* clock = (tClockPacket*)&Record.m_pBase[Record.m_nOffset];
	clock->type = REPLAYPACKET_CLOCK;
	clock->hours = Clock_GetHours();
	clock->minutes = Clock_GetMinutes();
	Record.m_nOffset += sizeof(*clock);
	tWeatherPacket* weather = (tWeatherPacket*)&Record.m_pBase[Record.m_nOffset];
	weather->type = REPLAYPACKET_WEATHER;
	weather->old_weather = Weather_OldWeatherType;
	weather->new_weather = Weather_NewWeatherType;
	weather->interpolation = Weather_InterpolationValue;
	Record.m_nOffset += sizeof(*weather);
	tTimerPacket* timer = (tTimerPacket*)&Record.m_pBase[Record.m_nOffset];
	timer->type = REPLAYPACKET_TIMER;
	timer->timer = (*Timer_GetTimeInMilliseconds());
	Record.m_nOffset += sizeof(*timer);
	CVehiclePool* vehicles = Pools_GetVehiclePool();
		// Access raw storage through the C store or pool API
	for (int i = 0; i < CPool_GetSize(vehicles); i++){
		// Access raw storage through the C store or pool API
		CVehicle* v = ((CVehicle*)CPool_GetSlot(vehicles, i));
			if (v && ENT(v)->m_rwObject && ENT(v)->m_modelIndex != MI_AIRTRAIN && ENT(v)->m_modelIndex != MI_TRAIN) {
			if ((VEH(v)->m_vehType == VEHICLE_TYPE_BIKE))
				StoreBikeUpdate(v, i);
			else
				StoreCarUpdate(v, i);
		}
	}
	CPedPool* peds = Pools_GetPedPool();
		// Access raw storage through the C store or pool API
	for (int i = 0; i < CPool_GetSize(peds); i++) {
		// Access raw storage through the C store or pool API
		CPed* p = ((CPed*)CPool_GetSlot(peds, i));
			if (!p || !ENT(p)->m_rwObject)
			continue;
		if (!PED(p)->bHasAlreadyBeenRecorded){
			tPedHeaderPacket* ph = (tPedHeaderPacket*)&Record.m_pBase[Record.m_nOffset];
			ph->type = REPLAYPACKET_PED_HEADER;
			ph->index = i;
			ph->mi = ENT(p)->m_modelIndex;
			ph->pedtype = PED(p)->m_nPedType;
			Record.m_nOffset += sizeof(*ph);
			PED(p)->bHasAlreadyBeenRecorded = true;
		}
		StorePedUpdate(p, i);
	}
	for (uint8 i = 0; i < NUMBULLETTRACES; i++){
		if (!BulletTraces_aTraces[i].m_bInUse)
			continue;
		tBulletTracePacket* bt = (tBulletTracePacket*)&Record.m_pBase[Record.m_nOffset];
		bt->type = REPLAYPACKET_BULLET_TRACES;
		bt->index = i;
		// Copy replay coordinates through the explicit typed vector boundary
		bt->inf = BulletTraces_ToVector(BulletTraces_aTraces[i].m_vecStartPos);
		// Copy replay coordinates through the explicit typed vector boundary
		bt->sup = BulletTraces_ToVector(BulletTraces_aTraces[i].m_vecEndPos);
		Record.m_nOffset += sizeof(*bt);
	}
	tMiscPacket* misc = (tMiscPacket*)&Record.m_pBase[Record.m_nOffset];
	misc->type = REPLAYPACKET_MISC;
	misc->cam_shake_start = Camera_GetCamShakeStart(); // rouz edit (Claude)
	misc->cam_shake_strength = Camera_GetCamShakeForce(); // rouz edit (Claude)
	misc->cur_area = Game_currArea;
	misc->video_cam = SpecialFX_bVideoCam;
	misc->lift_cam = SpecialFX_bLiftCam;
	Record.m_nOffset += sizeof(*misc);
	tEndOfFramePacket* eof = (tEndOfFramePacket*)&Record.m_pBase[Record.m_nOffset];
	eof->type = REPLAYPACKET_ENDOFFRAME;
	Record.m_nOffset += sizeof(*eof);
	Record.m_pBase[Record.m_nOffset] = REPLAYPACKET_END;
}

static void GoToNextBlock(void)
{
	Record.m_pBase[Record.m_nOffset] = REPLAYPACKET_END;
	BufferStatus[Record.m_bSlot] = REPLAYBUFFER_PLAYBACK;
	Record.m_bSlot = (Record.m_bSlot + 1) % NUM_REPLAYBUFFERS;
	BufferStatus[Record.m_bSlot] = REPLAYBUFFER_RECORD;
	Record.m_pBase = Buffers[Record.m_bSlot];
	Record.m_nOffset = 0;
	*Record.m_pBase = REPLAYPACKET_END;
	MarkEverythingAsNew();
}

void Replay_RecordParticle(int32 type, const CVector *pVecPos, const CVector *pVecDir, float fSize, const RwRGBA *pColor) // rouz edit (Claude)
{
	if (Record.m_nOffset > REPLAYBUFFERSIZE - 16 - sizeof(tParticlePacket))
		GoToNextBlock();
	tParticlePacket* pp = (tParticlePacket*)&Record.m_pBase[Record.m_nOffset];
	pp->type = REPLAYPACKET_PARTICLE;
	pp->particle_type = type;
	pp->pos_x = 4.0f * pVecPos->x;
	pp->pos_y = 4.0f * pVecPos->y;
	pp->pos_z = 4.0f * pVecPos->z;
	pp->dir_x = Replay_ScaledClamp(120.0f, pVecDir->x, -1.0f, 1.0f);
	pp->dir_y = Replay_ScaledClamp(120.0f, pVecDir->y, -1.0f, 1.0f);
	pp->dir_z = Replay_ScaledClamp(120.0f, pVecDir->z, -1.0f, 1.0f);
	pp->size = fSize;
	pp->r = pColor->red;
	pp->g = pColor->green;
	pp->b = pColor->blue;
	pp->a = pColor->alpha;
	Record.m_nOffset += sizeof(tParticlePacket);
	Record.m_pBase[Record.m_nOffset] = REPLAYPACKET_END;
}

static void StorePedUpdate(CPed *ped, int id)
{
	tPedUpdatePacket* pp = (tPedUpdatePacket*)&Record.m_pBase[Record.m_nOffset];
	pp->type = REPLAYPACKET_PED_UPDATE;
	pp->index = id;
	pp->heading = 128.0f / PI * PED(ped)->m_fRotationCur;
	CompressedMatrix_CompressFromFullMatrix(&pp->matrix, MAT(ped));
	pp->assoc_group_id = PED(ped)->m_animGroup;
	pp->is_visible = ENT(ped)->bIsVisible;
	/* 	Would be more sane to use GetJustIndex(PED(ped)->m_pMyVehicle) in following assignment */
	if ((PED(ped)->bInVehicle && PED(ped)->m_pMyVehicle))
				// Access raw storage through the C store or pool API
		pp->vehicle_index = (CPool_GetIndex(Pools_GetVehiclePool(), PED(ped)->m_pMyVehicle) >> 8) + 1;
			else
		pp->vehicle_index = 0;
	pp->weapon_model = PED(ped)->m_wepModelID;
	StorePedAnimation(ped, &pp->anim_state);
	Record.m_nOffset += sizeof(tPedUpdatePacket);
}

static void StorePedAnimation(CPed *ped, CStoredAnimationState *state)
{
	CAnimBlendAssociation* second;
	float blend_amount;
	CAnimBlendAssociation* main = RpAnimBlendClumpGetMainAssociation((RpClump*)ENT(ped)->m_rwObject, &second, &blend_amount);
	if (main){
		state->animId = main->animId;
		state->time = Replay_ScaledClamp(255.0f / 4.0f, main->currentTime, 0.0f, 4.0f);
		state->speed = Replay_ScaledClamp(255.0f / 3.0f, main->speed, 0.0f, 3.0f);
		state->groupId = main->groupId;
	}else{
		state->animId = 3;
		state->time = 0;
		state->speed = 85;
		state->groupId = 0;
	}
	if (second) {
		state->secAnimId = second->animId;
		state->secTime = Replay_ScaledClamp(255.0f / 4.0f, second->currentTime, 0.0f, 4.0f);
		state->secSpeed = Replay_ScaledClamp(255.0f / 3.0f, second->speed, 0.0f, 3.0f);
		state->blendAmount = Replay_ScaledClamp(255.0f / 2.0f, blend_amount, 0.0f, 2.0f);
		state->secGroupId = second->groupId;
	}else{
		state->secAnimId = 0;
		state->secTime = 0;
		state->secSpeed = 0;
		state->blendAmount = 0;
		state->secGroupId = 0;
	}
	CAnimBlendAssociation* partial = RpAnimBlendClumpGetMainPartialAssociation((RpClump*)ENT(ped)->m_rwObject);
	if (partial) {
		state->partAnimId = partial->animId;
		state->partAnimTime = Replay_ScaledClamp(255.0f / 4.0f, partial->currentTime, 0.0f, 4.0f);
		state->partAnimSpeed = Replay_ScaledClamp(255.0f / 3.0f, partial->speed, 0.0f, 3.0f);
		state->partBlendAmount = Replay_ScaledClamp(255.0f / 2.0f, partial->blendAmount, 0.0f, 2.0f);
		state->partGroupId = partial->groupId;
	}else{
		state->partAnimId = 0;
		state->partAnimTime = 0;
		state->partAnimSpeed = 0;
		state->partBlendAmount = 0;
		state->partGroupId = 0;
	}
}

static void StoreDetailedPedAnimation(CPed *ped, CStoredDetailedAnimationState *state)
{
	for (int i = 0; i < NUM_MAIN_ANIMS_IN_REPLAY; i++){
		CAnimBlendAssociation* assoc = RpAnimBlendClumpGetMainAssociation_N((RpClump*)ENT(ped)->m_rwObject, i);
		if (assoc){
			state->aAnimId[i] = assoc->animId;
			state->aCurTime[i] = Replay_ScaledClamp(255.0f / 4.0f, assoc->currentTime, 0.0f, 4.0f);
			state->aSpeed[i] = Replay_ScaledClamp(255.0f / 3.0f, assoc->speed, 0.0f, 3.0f);
			state->aBlendAmount[i] = Replay_ScaledClamp(255.0f / 2.0f, assoc->blendAmount, 0.0f, 2.0f);
			state->aBlendDelta[i] = Replay_ScaledClamp(127.0f / 32.0f, assoc->blendDelta, -16.0f, 16.0f);
			state->aFlags[i] = assoc->flags;
			state->aGroupId[i] = assoc->groupId;
			// Use the complete C association at the original native operation boundary
			if (assoc->callbackType == ANIM_ASSOC_CB_FINISH || assoc->callbackType == ANIM_ASSOC_CB_DELETE) {
				state->aFunctionCallbackID[i] = Ped_FindReplayAnimCallbackID(assoc->callback);
				// Use the complete C association at the original native operation boundary
				if (assoc->callbackType == ANIM_ASSOC_CB_FINISH)
					state->aFunctionCallbackID[i] |= 0x80;
			}else{
				state->aFunctionCallbackID[i] = 0;
			}
		}else{
			state->aAnimId[i] = ANIM_STD_NUM;
			state->aCurTime[i] = 0;
			state->aSpeed[i] = 85;
			state->aFunctionCallbackID[i] = 0;
			state->aFlags[i] = 0;
			state->aGroupId[i] = 0;
		}
	}
	for (int i = 0; i < NUM_PARTIAL_ANIMS_IN_REPLAY; i++) {
		CAnimBlendAssociation* assoc = RpAnimBlendClumpGetMainPartialAssociation_N((RpClump*)ENT(ped)->m_rwObject, i);
		if (assoc) {
			state->aAnimId2[i] = assoc->animId;
			state->aCurTime2[i] = Replay_ScaledClamp(255.0f / 4.0f, assoc->currentTime, 0.0f, 4.0f);
			state->aSpeed2[i] = Replay_ScaledClamp(255.0f / 3.0f, assoc->speed, 0.0f, 3.0f);
			state->aBlendAmount2[i] = Replay_ScaledClamp(255.0f / 2.0f, assoc->blendAmount, 0.0f, 2.0f);
			state->aBlendDelta2[i] = Replay_ScaledClamp(127.0f / 16.0f, assoc->blendDelta, -16.0f, 16.0f);
			state->aFlags2[i] = assoc->flags;
			state->aGroupId2[i] = assoc->groupId;
			// Use the complete C association at the original native operation boundary
			if (assoc->callbackType == ANIM_ASSOC_CB_FINISH || assoc->callbackType == ANIM_ASSOC_CB_DELETE) {
				state->aFunctionCallbackID2[i] = Ped_FindReplayAnimCallbackID(assoc->callback);
				// Use the complete C association at the original native operation boundary
				if (assoc->callbackType == ANIM_ASSOC_CB_FINISH)
					state->aFunctionCallbackID2[i] |= 0x80;
			}else{
				state->aFunctionCallbackID2[i] = 0;
			}
		}
		else {
			state->aAnimId2[i] = ANIM_STD_NUM;
			state->aCurTime2[i] = 0;
			state->aSpeed2[i] = 85;
			state->aFunctionCallbackID2[i] = 0;
			state->aFlags2[i] = 0;
			state->aGroupId2[i] = 0;
		}
	}
}

static void ProcessPedUpdate(CPed *ped, float interpolation, CAddressInReplayBuffer *buffer)
{
	tPedUpdatePacket *pp = (tPedUpdatePacket*)&buffer->m_pBase[buffer->m_nOffset];
	if (!ped){
		printf("Replay:Ped wasn't there\n");
		buffer->m_nOffset += sizeof(tPedUpdatePacket);
		return;
	}
	PED(ped)->m_fRotationCur = pp->heading * PI / 128.0f;
	PED(ped)->m_fRotationDest = pp->heading * PI / 128.0f;
	CMatrix ped_matrix;
	CompressedMatrix_DecompressIntoFullMatrix(&pp->matrix, &ped_matrix);
	InterpolateMatrix(MAT(ped), interpolation, &ped_matrix); // rouz edit (Claude)
	if (pp->vehicle_index) {
				// Access raw storage through the C store or pool API
		PED(ped)->m_pMyVehicle = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), pp->vehicle_index - 1));
				PED(ped)->bInVehicle = true;
	}
	else {
		PED(ped)->m_pMyVehicle = nil;
		PED(ped)->bInVehicle = false;
	}
	if (pp->assoc_group_id != PED(ped)->m_animGroup) {
		PED(ped)->m_animGroup = (AssocGroupId)pp->assoc_group_id;
		if ((CEntity*)ped == (CEntity*)FindPlayerPed())
			PlayerPed_ReApplyMoveAnims((CEntity*)ped); // rouz edit (Claude)
	}
	ENT(ped)->bIsVisible = pp->is_visible;
	if (Replay_framesActiveLookAroundCam && PED(ped)->m_nPedType == PEDTYPE_PLAYER1) // rouz edit (ChatGPT)
		ENT(ped)->bIsVisible = true;
	RetrievePedAnimation(ped, &pp->anim_state);
	Ped_RemoveWeaponModel((CPed*)ped, -1);
	if (pp->weapon_model != (uint16)-1) {
		if (Streaming_HasModelLoaded(pp->weapon_model)) // rouz edit (ChatGPT)
			Ped_AddWeaponModel((CPed*)ped, pp->weapon_model);
		else
			Streaming_RequestModel(pp->weapon_model, 0); // rouz edit (ChatGPT)
	}
	World_Remove((CEntity*)ped);
	World_Add((CEntity*)ped);
	buffer->m_nOffset += sizeof(tPedUpdatePacket);
}

bool HasAnimGroupLoaded(uint8 group)
{
	// Use the complete C animation manager at the original call boundary
	CAnimBlendAssocGroup* pGroup = &AnimManager_GetAnimAssocGroups()[group];
	return pGroup->animBlock && pGroup->animBlock->isLoaded;
}

static void RetrievePedAnimation(CPed *ped, CStoredAnimationState *state)
{
	CAnimBlendAssociation* anim1;
	if (state->animId <= ANIM_STD_IDLE)
		// Use the complete C animation manager at the original call boundary
		anim1 = AnimManager_BlendAnimation(
			(RpClump*)ENT(ped)->m_rwObject, PED(ped)->m_animGroup, (AnimationId)state->animId, 100.0f);
	else if (HasAnimGroupLoaded(state->groupId))
		// Use the complete C animation manager at the original call boundary
		anim1 = AnimManager_BlendAnimation((RpClump*)ENT(ped)->m_rwObject, (AssocGroupId)state->groupId, (AnimationId)state->animId, 100.0f);
	else
		// Use the complete C animation manager at the original call boundary
		anim1 = AnimManager_BlendAnimation((RpClump*)ENT(ped)->m_rwObject, ASSOCGRP_STD, ANIM_STD_WALK, 100.0f);

	// Use the complete C association at the original native operation boundary
	AnimAssociation_SetCurrentTime(anim1,state->time * 4.0f / 255.0f);
	anim1->speed = state->speed * 3.0f / 255.0f;
	// Use the complete C association at the original native operation boundary
	AnimAssociation_SetBlend(anim1,1.0f, 1.0f);
	// Use the complete C association at the original native operation boundary
	anim1->callbackType = ANIM_ASSOC_CB_NONE;
	if (state->blendAmount && state->secAnimId){
		float time = state->secTime * 4.0f / 255.0f;
		float speed = state->secSpeed * 3.0f / 255.0f;
		float blend = state->blendAmount * 2.0f / 255.0f;
		// Use the complete C animation manager at the original call boundary
		CAnimBlendAssociation* anim2 = AnimManager_BlendAnimation(
			(RpClump*)ENT(ped)->m_rwObject,
			(state->secAnimId > ANIM_STD_IDLE) ? (AssocGroupId)state->secGroupId : PED(ped)->m_animGroup,
			(AnimationId)state->secAnimId, 100.0f);
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetCurrentTime(anim2,time);
		anim2->speed = speed;
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetBlend(anim2,blend, 1.0f);
		// Use the complete C association at the original native operation boundary
		anim2->callbackType = ANIM_ASSOC_CB_NONE;
	}
	RpAnimBlendClumpRemoveAssociations((RpClump*)ENT(ped)->m_rwObject, 0x10);
	if (state->partAnimId){
		float time = state->partAnimTime * 4.0f / 255.0f;
		float speed = state->partAnimSpeed * 3.0f / 255.0f;
		float blend = state->partBlendAmount * 2.0f / 255.0f;
		if (blend > 0.0f && state->partAnimId != ANIM_STD_IDLE && HasAnimGroupLoaded(state->partGroupId)){
			// Use the complete C animation manager at the original call boundary
			CAnimBlendAssociation* anim3 = AnimManager_BlendAnimation(
				(RpClump*)ENT(ped)->m_rwObject, (AssocGroupId)state->partGroupId, (AnimationId)state->partAnimId, 1000.0f);
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetCurrentTime(anim3,time);
			anim3->speed = speed;
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetBlend(anim3,blend, 0.0f);
		}
	}
}

static void RetrieveDetailedPedAnimation(CPed *ped, CStoredDetailedAnimationState *state)
{
	CAnimBlendAssociation* assoc;
	for (int i = 0; ((assoc = RpAnimBlendClumpGetMainAssociation_N(((RpClump*)ENT(ped)->m_rwObject), i))); i++)
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetBlend(assoc,0.0f, -1.0f);
	for (int i = 0; ((assoc = RpAnimBlendClumpGetMainPartialAssociation_N(((RpClump*)ENT(ped)->m_rwObject), i))); i++)
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetBlend(assoc,0.0f, -1.0f);
	for (int i = 0; i < NUM_MAIN_ANIMS_IN_REPLAY; i++) {
		if (state->aAnimId[i] == ANIM_STD_NUM)
			continue;
		// Use the complete C animation manager at the original call boundary
		CAnimBlendAssociation* anim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject),
			state->aAnimId[i] > ANIM_STD_IDLE ? (AssocGroupId)state->aGroupId[i] : PED(ped)->m_animGroup,
			(AnimationId)state->aAnimId[i]);
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetCurrentTime(anim,state->aCurTime[i] * 4.0f / 255.0f);
		anim->speed = state->aSpeed[i] * 3.0f / 255.0f;
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetBlend(anim,state->aBlendAmount[i] * 2.0f / 255.0f, state->aBlendDelta[i] * 16.0f / 127.0f);
		anim->flags = state->aFlags[i];
		uint8 callback = state->aFunctionCallbackID[i];
		if (!callback)
			// Use the complete C association at the original native operation boundary
			anim->callbackType = ANIM_ASSOC_CB_NONE;
		else if (callback & 0x80)
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetFinishCallback(anim,Ped_GetReplayAnimCallback(callback & 0x7F), ped);
		else
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetDeleteCallback(anim,Ped_GetReplayAnimCallback(callback & 0x7F), ped);
	}
	for (int i = 0; i < NUM_PARTIAL_ANIMS_IN_REPLAY; i++) {
		if (state->aAnimId2[i] == ANIM_STD_NUM)
			continue;
		// Use the complete C animation manager at the original call boundary
		CAnimBlendAssociation* anim = AnimManager_AddAnimation(((RpClump*)ENT(ped)->m_rwObject),
			state->aAnimId2[i] > ANIM_STD_IDLE ? (AssocGroupId)state->aGroupId2[i] : PED(ped)->m_animGroup,
			(AnimationId)state->aAnimId2[i]);
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetCurrentTime(anim,state->aCurTime2[i] * 4.0f / 255.0f);
		anim->speed = state->aSpeed2[i] * 3.0f / 255.0f;
		// Use the complete C association at the original native operation boundary
		AnimAssociation_SetBlend(anim,state->aBlendAmount2[i] * 2.0f / 255.0f, state->aBlendDelta2[i] * 16.0f / 127.0f);
		anim->flags = state->aFlags2[i];
		uint8 callback = state->aFunctionCallbackID2[i];
		if (!callback)
			// Use the complete C association at the original native operation boundary
			anim->callbackType = ANIM_ASSOC_CB_NONE;
		else if (callback & 0x80)
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetFinishCallback(anim,Ped_GetReplayAnimCallback(callback & 0x7F), ped);
		else
			// Use the complete C association at the original native operation boundary
			AnimAssociation_SetDeleteCallback(anim,Ped_GetReplayAnimCallback(callback & 0x7F), ped);
	}
}

static void PlaybackThisFrame(void)
{
	static int FrameSloMo = 0;
	CAddressInReplayBuffer buf = Playback;
	if (PlayBackThisFrameInterpolation(&buf, 1.0f, nil)){
		DMAudio_SetEffectsFadeVol(127);
		DMAudio_SetMusicFadeVol(127);
		return;
	}
	if (FrameSloMo){
		CAddressInReplayBuffer buf_sm = buf;
		if (PlayBackThisFrameInterpolation(&buf_sm, FrameSloMo * 1.0f / SlowMotion, nil)){
			DMAudio_SetEffectsFadeVol(127);
			DMAudio_SetMusicFadeVol(127);
			return;
		}
	}
	FrameSloMo = (FrameSloMo + 1) % SlowMotion;
	if (FrameSloMo == 0)
		Playback = buf;
	Replay_ProcessLookAroundCam(); // rouz edit (ChatGPT)
	DMAudio_SetEffectsFadeVol(0);
	DMAudio_SetMusicFadeVol(0);
}

// next two functions are only found in mobile version
// most likely they were optimized out for being unused
static void TriggerPlaybackLastCoupleOfSeconds(uint32 start, uint8 cam_mode, float cam_x, float cam_y, float cam_z, uint32 slomo)
{
	if (Replay_mode != MODE_RECORD) // rouz edit (ChatGPT)
		return;
	Replay_TriggerPlayback(cam_mode, cam_x, cam_y, cam_z, true);
	SlowMotion = slomo;
	Replay_allowLookAroundCam = false; // rouz edit (ChatGPT)
	if (!FastForwardToTime((*Timer_GetTimeInMilliseconds()) - start))
		Replay_mode = MODE_RECORD; // rouz edit (ChatGPT)
}

static bool FastForwardToTime(uint32 start)
{
	uint32 timer = 0;
	while (start > timer)
		if (PlayBackThisFrameInterpolation(&Playback, 1.0f, &timer))
			return false;
	return true;
}

static void StoreCarUpdate(CVehicle *vehicle, int id)
{
	tVehicleUpdatePacket* vp = (tVehicleUpdatePacket*)&Record.m_pBase[Record.m_nOffset];
	vp->type = REPLAYPACKET_VEHICLE;
	vp->index = id;
	CompressedMatrix_CompressFromFullMatrix(&vp->matrix, MAT(vehicle));
	vp->health = VEH(vehicle)->m_fHealth / 4.0f; /* Not anticipated that health can be > 1000. */
	vp->acceleration = VEH(vehicle)->m_fGasPedal * 100.0f;
	vp->panels = (VEH(vehicle)->m_vehType == VEHICLE_TYPE_CAR) ? AUTO(vehicle)->Damage.m_panelStatus : 0;
	vp->velocityX = Replay_VehicleVelocity(PHYS(vehicle)->m_vecMoveSpeed.x); /* 8000!? */
	vp->velocityY = Replay_VehicleVelocity(PHYS(vehicle)->m_vecMoveSpeed.y);
	vp->velocityZ = Replay_VehicleVelocity(PHYS(vehicle)->m_vecMoveSpeed.z);
	vp->mi = ENT(vehicle)->m_modelIndex;
	vp->primary_color = VEH(vehicle)->m_currentColour1;
	vp->secondary_color = VEH(vehicle)->m_currentColour2;
	if (ENT(vehicle)->m_modelIndex == MI_RHINO)
		vp->car_gun = 128.0f / PI * AUTO(vehicle)->m_fCarGunLR;
	else
		vp->wheel_state = 50.0f * VEH(vehicle)->m_fSteerAngle;
	if ((VEH(vehicle)->m_vehType == VEHICLE_TYPE_CAR)){
		CAutomobile* car = (CAutomobile*)vehicle;
		for (int i = 0; i < 4; i++){
			vp->wheel_susp_dist[i] = 50.0f * AUTO(car)->m_aSuspensionSpringRatio[i];
			vp->wheel_rotation[i] = 128.0f / PI * AUTO(car)->m_aWheelRotation[i];
		}
		vp->door_angles[0] = 127.0f / PI * AUTO(car)->Doors[2].m_fAngle;
		vp->door_angles[1] = 127.0f / PI * AUTO(car)->Doors[3].m_fAngle;
		vp->door_status = 0;
		for (int i = 0; i < 6; i++){
			if (Damage_GetDoorStatus(&AUTO(car)->Damage, i) == DOOR_STATUS_MISSING)
				vp->door_status |= BIT(i);
		}
	}
	if (ENT(vehicle)->m_modelIndex == MI_SKIMMER)
		vp->skimmer_speed = 50.0f * BOAT(vehicle)->m_fMovingSpeed;
	vp->render_scorched = ENT(vehicle)->bRenderScorched;
	vp->vehicle_type = VEH(vehicle)->m_vehType;
	Record.m_nOffset += sizeof(tVehicleUpdatePacket);
}

static void StoreBikeUpdate(CVehicle* vehicle, int id)
{
	CVehicle* bike = vehicle; // rouz edit (Claude)
	tBikeUpdatePacket* vp = (tBikeUpdatePacket*)&Record.m_pBase[Record.m_nOffset];
	vp->type = REPLAYPACKET_BIKE;
	vp->index = id;
	CompressedMatrix_CompressFromFullMatrix(&vp->matrix, MAT(vehicle));
	vp->health = VEH(vehicle)->m_fHealth / 4.0f; /* Not anticipated that health can be > 1000. */
	vp->acceleration = VEH(vehicle)->m_fGasPedal * 100.0f;
#ifdef FIX_BUGS // originally it's undefined behaviour - different fields are copied on PC and mobile
	for (int i = 0; i < 2; i++)
		vp->wheel_rotation[i] = 128.0f / PI * BIKE(bike)->m_aWheelRotation[i];
	for (int i = 0; i < 2; i++)
		vp->wheel_rotation[i + 2] = 128.0f / PI * BIKE(bike)->m_aWheelSpeed[i];
	for (int i = 0; i < 4; i++)
		vp->wheel_susp_dist[i] = 50.0f * BIKE(bike)->m_aSuspensionSpringRatio[i];
#else
	for (int i = 0; i < 4; i++) {
		vp->wheel_susp_dist[i] = 50.0f * BIKE(bike)->m_aSuspensionSpringRatio[i];
		vp->wheel_rotation[i] = 128.0f / PI * BIKE(bike)->m_aWheelRotation[i];
	}
#endif
	vp->velocityX = Replay_VehicleVelocity(PHYS(vehicle)->m_vecMoveSpeed.x); /* 8000!? */
	vp->velocityY = Replay_VehicleVelocity(PHYS(vehicle)->m_vecMoveSpeed.y);
	vp->velocityZ = Replay_VehicleVelocity(PHYS(vehicle)->m_vecMoveSpeed.z);
	vp->mi = ENT(vehicle)->m_modelIndex;
	vp->primary_color = VEH(vehicle)->m_currentColour1;
	vp->secondary_color = VEH(vehicle)->m_currentColour2;
	vp->wheel_state = 50.0f * VEH(vehicle)->m_fSteerAngle;
	vp->lean_angle = 50.0f * BIKE(bike)->m_fLeanLRAngle;
	vp->wheel_angle = 50.0f * BIKE(bike)->m_fWheelAngle;
	Record.m_nOffset += sizeof(tBikeUpdatePacket);
}

static void ProcessCarUpdate(CVehicle *vehicle, float interpolation, CAddressInReplayBuffer *buffer)
{
	tVehicleUpdatePacket* vp = (tVehicleUpdatePacket*)&buffer->m_pBase[buffer->m_nOffset];
	if (!vehicle){
		printf("Replay:Car wasn't there");
		return;
	}
	CMatrix vehicle_matrix;
	CompressedMatrix_DecompressIntoFullMatrix(&vp->matrix, &vehicle_matrix);
	InterpolateMatrix(MAT(vehicle), interpolation, &vehicle_matrix); // rouz edit (Claude)
	PHYS(vehicle)->m_vecTurnSpeed = (PhysicalVec){0.0f, 0.0f, 0.0f};
	VEH(vehicle)->m_fHealth = 4 * vp->health;
	VEH(vehicle)->m_fGasPedal = vp->acceleration / 100.0f;
	if ((VEH(vehicle)->m_vehType == VEHICLE_TYPE_CAR))
		ApplyPanelDamageToCar(vp->panels, (CAutomobile*)vehicle, true);
	PHYS(vehicle)->m_vecMoveSpeed = (PhysicalVec){vp->velocityX / 8000.0f, vp->velocityY / 8000.0f, vp->velocityZ / 8000.0f};
	if (ENT(vehicle)->m_modelIndex == MI_RHINO) {
		AUTO(vehicle)->m_fCarGunLR = vp->car_gun * PI / 128.0f;
		VEH(vehicle)->m_fSteerAngle = 0.0f;
	}else{
		VEH(vehicle)->m_fSteerAngle = vp->wheel_state / 50.0f;
	}
	if ((VEH(vehicle)->m_vehType == VEHICLE_TYPE_CAR)) {
		CAutomobile* car = (CAutomobile*)vehicle;
		for (int i = 0; i < 4; i++) {
			AUTO(car)->m_aSuspensionSpringRatio[i] = vp->wheel_susp_dist[i] / 50.0f;
			AUTO(car)->m_aWheelRotation[i] = vp->wheel_rotation[i] * PI / 128.0f;
		}
		AUTO(car)->Doors[DOOR_FRONT_LEFT].m_fAngle = AUTO(car)->Doors[DOOR_FRONT_LEFT].m_fPrevAngle = vp->door_angles[0] * PI / 127.0f;
		AUTO(car)->Doors[DOOR_FRONT_RIGHT].m_fAngle = AUTO(car)->Doors[DOOR_FRONT_RIGHT].m_fPrevAngle = vp->door_angles[1] * PI / 127.0f;
		if (vp->door_angles[0])
			Damage_SetDoorStatus(&AUTO(car)->Damage, DOOR_FRONT_LEFT, DOOR_STATUS_SWINGING);
		if (vp->door_angles[1])
			Damage_SetDoorStatus(&AUTO(car)->Damage, DOOR_FRONT_RIGHT, DOOR_STATUS_SWINGING);
		if (vp->door_status & 1 && Damage_GetDoorStatus(&AUTO(car)->Damage, DOOR_BONNET) != DOOR_STATUS_MISSING) {
			Damage_SetDoorStatus(&AUTO(car)->Damage, DOOR_BONNET, DOOR_STATUS_MISSING);
			Automobile_SetDoorDamage((CEntity*)car, CAR_BONNET, DOOR_BONNET, true);
		}
		if (vp->door_status & 2 && Damage_GetDoorStatus(&AUTO(car)->Damage, DOOR_BOOT) != DOOR_STATUS_MISSING) {
			Damage_SetDoorStatus(&AUTO(car)->Damage, DOOR_BOOT, DOOR_STATUS_MISSING);
			Automobile_SetDoorDamage((CEntity*)car, CAR_BOOT, DOOR_BOOT, true);
		}
		if (vp->door_status & 4 && Damage_GetDoorStatus(&AUTO(car)->Damage, DOOR_FRONT_LEFT) != DOOR_STATUS_MISSING) {
			Damage_SetDoorStatus(&AUTO(car)->Damage, DOOR_FRONT_LEFT, DOOR_STATUS_MISSING);
			Automobile_SetDoorDamage((CEntity*)car, CAR_DOOR_LF, DOOR_FRONT_LEFT, true);
		}
		if (vp->door_status & 8 && Damage_GetDoorStatus(&AUTO(car)->Damage, DOOR_FRONT_RIGHT) != DOOR_STATUS_MISSING) {
			Damage_SetDoorStatus(&AUTO(car)->Damage, DOOR_FRONT_RIGHT, DOOR_STATUS_MISSING);
			Automobile_SetDoorDamage((CEntity*)car, CAR_DOOR_RF, DOOR_FRONT_RIGHT, true);
		}
		if (vp->door_status & 0x10 && Damage_GetDoorStatus(&AUTO(car)->Damage, DOOR_REAR_LEFT) != DOOR_STATUS_MISSING) {
			Damage_SetDoorStatus(&AUTO(car)->Damage, DOOR_REAR_LEFT, DOOR_STATUS_MISSING);
			Automobile_SetDoorDamage((CEntity*)car, CAR_DOOR_LR, DOOR_REAR_LEFT, true);
		}
		if (vp->door_status & 0x20 && Damage_GetDoorStatus(&AUTO(car)->Damage, DOOR_REAR_RIGHT) != DOOR_STATUS_MISSING) {
			Damage_SetDoorStatus(&AUTO(car)->Damage, DOOR_REAR_RIGHT, DOOR_STATUS_MISSING);
			Automobile_SetDoorDamage((CEntity*)car, CAR_DOOR_RR, DOOR_REAR_RIGHT, true);
		}
	}
	VEH(vehicle)->bEngineOn = true;
	if ((VEH(vehicle)->m_vehType == VEHICLE_TYPE_CAR))
		AUTO(vehicle)->m_nDriveWheelsOnGround = 4;
	World_Remove((CEntity*)vehicle);
	World_Add((CEntity*)vehicle);
	if ((VEH(vehicle)->m_vehType == VEHICLE_TYPE_BOAT))
		BOAT(vehicle)->m_bIsAnchored = false;
	ENT(vehicle)->bRenderScorched = vp->render_scorched;
	if (ENT(vehicle)->m_modelIndex == MI_SKIMMER)
		BOAT(vehicle)->m_fMovingSpeed = vp->skimmer_speed / 50.0f;
}

static void ProcessBikeUpdate(CVehicle* vehicle, float interpolation, CAddressInReplayBuffer* buffer)
{
	CVehicle* bike = vehicle; // rouz edit (Claude)
	tBikeUpdatePacket* vp = (tBikeUpdatePacket*)&buffer->m_pBase[buffer->m_nOffset];
	if (!vehicle) {
		printf("Replay:Car wasn't there");
		return;
	}
	CMatrix vehicle_matrix;
	CompressedMatrix_DecompressIntoFullMatrix(&vp->matrix, &vehicle_matrix);
	InterpolateMatrix(MAT(vehicle), interpolation, &vehicle_matrix); // rouz edit (Claude)
	PHYS(vehicle)->m_vecTurnSpeed = (PhysicalVec){0.0f, 0.0f, 0.0f};
	VEH(vehicle)->m_fHealth = 4 * vp->health;
	VEH(vehicle)->m_fGasPedal = vp->acceleration / 100.0f;
	PHYS(vehicle)->m_vecMoveSpeed = (PhysicalVec){vp->velocityX / 8000.0f, vp->velocityY / 8000.0f, vp->velocityZ / 8000.0f};
	VEH(vehicle)->m_fSteerAngle = vp->wheel_state / 50.0f;
	VEH(vehicle)->bEngineOn = true;
#ifdef FIX_BUGS
	for (int i = 0; i < 2; i++)
		BIKE(bike)->m_aWheelRotation[i] = vp->wheel_rotation[i] / (128.0f / PI);
	for (int i = 0; i < 2; i++)
		BIKE(bike)->m_aWheelSpeed[i] = vp->wheel_rotation[i + 2] / (128.0f / PI);
	for (int i = 0; i < 4; i++)
		BIKE(bike)->m_aSuspensionSpringRatio[i] = vp->wheel_susp_dist[i] / 50.0f;
#else
	for (int i = 0; i < 4; i++) {
		BIKE(bike)->m_aSuspensionSpringRatio[i] = vp->wheel_susp_dist[i] / 50.0f;
		BIKE(bike)->m_aWheelRotation[i] = vp->wheel_rotation[i] / (128.0f / PI);
	}
#endif
	BIKE(bike)->m_fLeanLRAngle = vp->lean_angle / 50.0f;
	BIKE(bike)->m_fWheelAngle = vp->wheel_angle / 50.0f;
	BIKE(bike)->bLeanMatrixClean = false;
	Bike_UpdateLeanMatrix((CEntity*)bike); // rouz edit (Claude)
	World_Remove((CEntity*)vehicle);
	World_Add((CEntity*)vehicle);
}

static bool PlayBackThisFrameInterpolation(CAddressInReplayBuffer *buffer, float interpolation, uint32 *pTimer)
{
	// Enter the C bullet-trace algorithm with the original owner expressions
	BulletTraces_Init();
	float split = 1.0f - interpolation;
	int ped_min_index = 0; /* Optimization due to peds and vehicles placed in buffer sequentially. */
	int vehicle_min_index = 0; /* So next ped can't have pool index less than current. */
	for(;;){
		uint8* ptr = buffer->m_pBase;
		uint32 offset = buffer->m_nOffset;
		uint8 type = ptr[offset];
		if (type == REPLAYPACKET_ENDOFFRAME)
			break;
		switch (type) {
		case REPLAYPACKET_END:
		{
			int slot = buffer->m_bSlot;
			if (BufferStatus[slot] == REPLAYBUFFER_RECORD) {
				Replay_FinishPlayback();
				return true;
			}
			buffer->m_bSlot = (slot + 1) % NUM_REPLAYBUFFERS;
			buffer->m_nOffset = 0;
			buffer->m_pBase = Buffers[buffer->m_bSlot];
			ped_min_index = 0;
			vehicle_min_index = 0;
			break;
		}
		case REPLAYPACKET_VEHICLE:
		{
			tVehicleUpdatePacket* vp = (tVehicleUpdatePacket*)&ptr[offset];
			for (int i = vehicle_min_index; i < vp->index; i++) {
								// Access raw storage through the C store or pool API
				CVehicle* v = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
								if (!v)
					continue;
				/* Removing vehicles not present in this frame. */
				World_Remove((CEntity*)v);
				// Destroy and release the missing replay vehicle without invoking C++ delete.
				Entity_DestructEntity((CEntity*)v);
								// Access raw storage through the C store or pool API
				CPool_Delete(Pools_GetVehiclePool(), v);
							}
			vehicle_min_index = vp->index + 1;
						// Access raw storage through the C store or pool API
			CVehicle* v = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), vp->index));
						CVehicle* new_v;
			if (!v) {
				int mi = vp->mi;
				if (Streaming_modelInfo[mi].m_loadState != 1) { // rouz edit (ChatGPT)
					Streaming_RequestModel(mi, 0); // rouz edit (ChatGPT)
				}
				else {
					switch (vp->vehicle_type) {
					case VEHICLE_TYPE_CAR:
						// Allocate the replay car in its saved slot without invoking C++ new.
												// Access raw storage through the C store or pool API
						new_v = ((CVehicle*)CPool_NewAt(Pools_GetVehiclePool(), vp->index << 8));
												assert(new_v);
						Automobile_ConstructInSlot(new_v, mi, 2); // rouz edit (Claude)
						break;
					case VEHICLE_TYPE_BOAT:
						// Allocate the replay boat in its saved slot without invoking C++ new.
												// Access raw storage through the C store or pool API
						new_v = ((CVehicle*)CPool_NewAt(Pools_GetVehiclePool(), vp->index << 8));
												assert(new_v);
						Boat_ConstructInSlot(new_v, mi, 2); // rouz edit (Claude)
						break;
					case VEHICLE_TYPE_TRAIN:
						// Allocate the replay train in its saved slot without invoking C++ new.
												// Access raw storage through the C store or pool API
						new_v = ((CVehicle*)CPool_NewAt(Pools_GetVehiclePool(), vp->index << 8));
												assert(new_v);
						Train_ConstructInSlot(new_v, mi, 2); // rouz edit (Claude)
						break;
					case VEHICLE_TYPE_HELI:
						// Allocate the replay heli in its saved slot without invoking C++ new.
												// Access raw storage through the C store or pool API
						new_v = ((CVehicle*)CPool_NewAt(Pools_GetVehiclePool(), vp->index << 8));
												assert(new_v);
						Heli_ConstructInSlot(new_v, mi, 2); // rouz edit (Claude)
						break;
					case VEHICLE_TYPE_PLANE:
						// Allocate the replay plane in its saved slot without invoking C++ new.
												// Access raw storage through the C store or pool API
						new_v = ((CVehicle*)CPool_NewAt(Pools_GetVehiclePool(), vp->index << 8));
												assert(new_v);
						Plane_ConstructInSlot(new_v, mi, 2); // rouz edit (Claude)
						break;
					case VEHICLE_TYPE_BIKE: // not possible
						// Allocate the replay bike in its saved slot without invoking C++ new.
												// Access raw storage through the C store or pool API
						new_v = ((CVehicle*)CPool_NewAt(Pools_GetVehiclePool(), vp->index << 8));
												assert(new_v);
						Bike_ConstructInSlot(new_v, mi, 2); // rouz edit (Claude)
						break;
					}
					ENT(new_v)->m_status = STATUS_PLAYER_PLAYBACKFROMBUFFER;
					CompressedMatrix_DecompressIntoFullMatrix(&vp->matrix, MAT(new_v));
					VEH(new_v)->m_currentColour1 = vp->primary_color;
					VEH(new_v)->m_currentColour2 = vp->secondary_color;
					World_Add((CEntity*)new_v);
				}
			}
						// Access raw storage through the C store or pool API
			ProcessCarUpdate(((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), vp->index)), interpolation, buffer);
						buffer->m_nOffset += sizeof(tVehicleUpdatePacket);
			break;
		}
		case REPLAYPACKET_BIKE:
		{
			tBikeUpdatePacket* vp = (tBikeUpdatePacket*)&ptr[offset];
			for (int i = vehicle_min_index; i < vp->index; i++) {
								// Access raw storage through the C store or pool API
				CVehicle* v = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
								if (!v)
					continue;
				/* Removing vehicles not present in this frame. */
				World_Remove((CEntity*)v);
				// Destroy and release the missing replay bike without invoking C++ delete.
				Entity_DestructEntity((CEntity*)v);
								// Access raw storage through the C store or pool API
				CPool_Delete(Pools_GetVehiclePool(), v);
							}
			vehicle_min_index = vp->index + 1;
						// Access raw storage through the C store or pool API
			CVehicle* v = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), vp->index));
						CVehicle* new_v;
			if (!v) {
				int mi = vp->mi;
				if (Streaming_modelInfo[mi].m_loadState != 1) { // rouz edit (ChatGPT)
					Streaming_RequestModel(mi, 0); // rouz edit (ChatGPT)
				}
				else {
					// Allocate the replay bike in its saved slot without invoking C++ new.
										// Access raw storage through the C store or pool API
					new_v = ((CVehicle*)CPool_NewAt(Pools_GetVehiclePool(), vp->index << 8));
										assert(new_v);
					Bike_ConstructInSlot(new_v, mi, 2); // rouz edit (Claude)
					ENT(new_v)->m_status = STATUS_PLAYER_PLAYBACKFROMBUFFER;
					CompressedMatrix_DecompressIntoFullMatrix(&vp->matrix, MAT(new_v));
					VEH(new_v)->m_currentColour1 = vp->primary_color;
					VEH(new_v)->m_currentColour2 = vp->secondary_color;
					World_Add((CEntity*)new_v);
				}
			}
						// Access raw storage through the C store or pool API
			ProcessBikeUpdate(((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), vp->index)), interpolation, buffer);
						buffer->m_nOffset += sizeof(tBikeUpdatePacket);
			break;
		}
		case REPLAYPACKET_PED_HEADER:
		{
			tPedHeaderPacket* ph = (tPedHeaderPacket*)&ptr[offset];
						// Access raw storage through the C store or pool API
			if (!((CPed*)CPool_GetSlot(Pools_GetPedPool(), ph->index))) {
							if (!Streaming_HasModelLoaded(ph->mi) || (ph->mi >= MI_SPECIAL01 && ph->mi < MI_LAST_PED)) { // rouz edit (ChatGPT)
					Streaming_RequestModel(ph->mi, 0); // rouz edit (ChatGPT)
				}
				else {
					CPed* new_p;
					if (ph->pedtype != PEDTYPE_PLAYER1) {
						// Allocate the replay ped in its saved slot without invoking C++ new.
												// Access raw storage through the C store or pool API
						new_p = ((CPed*)CPool_NewAt(Pools_GetPedPool(), ph->index << 8));
												assert(new_p);
						CivilianPed_ConstructInSlot(new_p, (ePedType)ph->pedtype, ph->mi); // rouz edit (Claude)
					} else {
						// Allocate the replay player ped in its saved slot without invoking C++ new.
												// Access raw storage through the C store or pool API
						new_p = ((CPed*)CPool_NewAt(Pools_GetPedPool(), ph->index << 8));
												assert(new_p);
						PlayerPed_ConstructInSlot(new_p); // rouz edit (Claude)
					}
					ENT(new_p)->m_status = STATUS_PLAYER_PLAYBACKFROMBUFFER;
					MatrixMath_SetUnity(MAT(new_p)->f); // rouz edit (Claude)
					World_Add((CEntity*)new_p);
				}
			}
			buffer->m_nOffset += sizeof(tPedHeaderPacket);
			break;
		}
		case REPLAYPACKET_PED_UPDATE:
		{
			tPedUpdatePacket* pu = (tPedUpdatePacket*)&ptr[offset];
			for (int i = ped_min_index; i < pu->index; i++) {
								// Access raw storage through the C store or pool API
				CPed* p = ((CPed*)CPool_GetSlot(Pools_GetPedPool(), i));
								if (!p)
					continue;
				/* Removing peds not present in this frame. */
				World_Remove((CEntity*)p);
				// Destroy and release the missing replay ped without invoking C++ delete.
				Entity_DestructEntity((CEntity*)p);
								// Access raw storage through the C store or pool API
				CPool_Delete(Pools_GetPedPool(), p);
							}
			ped_min_index = pu->index + 1;
						// Access raw storage through the C store or pool API
			ProcessPedUpdate(((CPed*)CPool_GetSlot(Pools_GetPedPool(), pu->index)), interpolation, buffer);
						break;
		}
		case REPLAYPACKET_GENERAL:
		{
			tGeneralPacket* pg = (tGeneralPacket*)&ptr[offset];
			InterpolateMatrix(Camera_GetMatrixMutable(), interpolation, &pg->camera_pos); // rouz edit (Claude)
			Camera_CopyMatrixToRwFrame(); // rouz edit (Claude)
			CameraFocusX = split * CameraFocusX + interpolation * pg->player_pos.x;
			CameraFocusY = split * CameraFocusY + interpolation * pg->player_pos.y;
			CameraFocusZ = split * CameraFocusZ + interpolation * pg->player_pos.z;
			Replay_playerInRCBuggy = pg->in_rcvehicle; // rouz edit (ChatGPT)
			buffer->m_nOffset += sizeof(tGeneralPacket);
			break;
		}
		case REPLAYPACKET_CLOCK:
		{
			tClockPacket* pc = (tClockPacket*)&ptr[offset];
			Clock_SetGameClock(pc->hours, pc->minutes);
			buffer->m_nOffset += sizeof(tClockPacket);
			break;
		}
		case REPLAYPACKET_WEATHER:
		{
			tWeatherPacket* pw = (tWeatherPacket*)&ptr[offset];
			Weather_OldWeatherType = pw->old_weather;
			Weather_NewWeatherType = pw->new_weather;
			Weather_InterpolationValue = pw->interpolation;
			buffer->m_nOffset += sizeof(tWeatherPacket);
			break;
		}
		case REPLAYPACKET_ENDOFFRAME:
		{
			/* Not supposed to be here. */
			assert(false);
			buffer->m_nOffset++;
			break;
		}
		case REPLAYPACKET_TIMER:
		{
			tTimerPacket* pt = (tTimerPacket*)&ptr[offset];
			if (pTimer)
				*pTimer = pt->timer;
			Timer_SetTimeInMilliseconds(pt->timer);
			buffer->m_nOffset += sizeof(tTimerPacket);
			break;
		}
		case REPLAYPACKET_BULLET_TRACES:
		{
			tBulletTracePacket* pb = (tBulletTracePacket*)&ptr[offset];
			BulletTraces_aTraces[pb->index].m_bInUse = true;
			// Copy replay coordinates through the explicit typed vector boundary
			BulletTraces_aTraces[pb->index].m_vecStartPos = BulletTraces_FromVector(pb->inf);
			// Copy replay coordinates through the explicit typed vector boundary
			BulletTraces_aTraces[pb->index].m_vecEndPos = BulletTraces_FromVector(pb->sup);
			buffer->m_nOffset += sizeof(tBulletTracePacket);
			break;
		}
		case REPLAYPACKET_PARTICLE:
		{
			tParticlePacket* pp = (tParticlePacket*)&ptr[offset];
			CVector pos = {pp->pos_x / 4.0f, pp->pos_y / 4.0f, pp->pos_z / 4.0f};
			CVector dir = {pp->dir_x / 120.0f, pp->dir_y / 120.0f, pp->dir_z / 120.0f};
			CRGBA color = RGBA_Make(pp->r, pp->g, pp->b, pp->a); // rouz edit (Claude)
			Particle_AddParticleColour(pp->particle_type, &pos, &dir, nil, pp->size, &color, 0, 0, 0, 0); // rouz edit (Claude)
			buffer->m_nOffset += sizeof(tParticlePacket);
			break;
		}
		case REPLAYPACKET_MISC:
		{
			tMiscPacket* pm = (tMiscPacket*)&ptr[offset];
			Camera_SetCamShakeStart(pm->cam_shake_start); // rouz edit (Claude)
			Camera_SetCamShakeForce(pm->cam_shake_strength); // rouz edit (Claude)
			SpecialFX_bVideoCam = pm->video_cam;
			SpecialFX_bLiftCam = pm->lift_cam;
			Game_currArea = pm->cur_area;
			buffer->m_nOffset += sizeof(tMiscPacket);
			break;
		}
		default:
			break;
		}
	}
	buffer->m_nOffset += 4;
		// Access raw storage through the C store or pool API
	for (int i = vehicle_min_index; i < CPool_GetSize(Pools_GetVehiclePool()); i++) {
		// Access raw storage through the C store or pool API
		CVehicle* v = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
			if (!v)
			continue;
		/* Removing vehicles not present in this frame. */
		World_Remove((CEntity*)v);
		// Destroy and release the trailing replay vehicle without invoking C++ delete.
		Entity_DestructEntity((CEntity*)v);
				// Access raw storage through the C store or pool API
		CPool_Delete(Pools_GetVehiclePool(), v);
			}
		// Access raw storage through the C store or pool API
	for (int i = ped_min_index; i < CPool_GetSize(Pools_GetPedPool()); i++) {
		// Access raw storage through the C store or pool API
		CPed* p = ((CPed*)CPool_GetSlot(Pools_GetPedPool(), i));
			if (!p)
			continue;
		/* Removing peds not present in this frame. */
		World_Remove((CEntity*)p);
		// Destroy and release the trailing replay ped without invoking C++ delete.
		Entity_DestructEntity((CEntity*)p);
				// Access raw storage through the C store or pool API
		CPool_Delete(Pools_GetPedPool(), p);
			}
	ProcessReplayCamera();
	return false;
}

void Replay_FinishPlayback(void)
{
	if (Replay_mode != MODE_PLAYBACK) // rouz edit (ChatGPT)
		return;
	EmptyAllPools();
	RestoreStuffFromMem();
	Replay_mode = MODE_RECORD; // rouz edit (ChatGPT)
	if (bDoLoadSceneWhenDone){
		CVector v_ls = {LoadSceneX, LoadSceneY, LoadSceneZ};
		Game_currLevel = Zones_GetLevelFromPosition((ZonesPosition){v_ls.x, v_ls.y, v_ls.z});
		Collision_SortOutCollisionAfterLoad();
		Streaming_LoadSceneP(&v_ls); // rouz edit (Claude)
	}
	bDoLoadSceneWhenDone = false;
	if (Replay_playingBackFromFile){ // rouz edit (ChatGPT)
		Replay_Init();
		MarkEverythingAsNew();
	}
	DMAudio_SetEffectsFadeVol(127);
	DMAudio_SetMusicFadeVol(127);
}

void Replay_EmptyReplayBuffer(void)
{
	if (Replay_mode == MODE_PLAYBACK) // rouz edit (ChatGPT)
		return;
	Record.m_nOffset = 0;
	for (int i = 0; i < NUM_REPLAYBUFFERS; i++){
		BufferStatus[i] = REPLAYBUFFER_UNUSED;
	}
	Record.m_bSlot = 0;
	Record.m_pBase = Buffers[0];
	BufferStatus[0] = REPLAYBUFFER_RECORD;
	Record.m_pBase[Record.m_nOffset] = 0;
	MarkEverythingAsNew();
}

static void ProcessReplayCamera(void)
{
	switch (ReplayCameraMode) {
	case REPLAYCAMMODE_TOPDOWN:
	{
		(*(CVector*)&Camera_GetMatrixMutable()->px) = (CVector){CameraFocusX, CameraFocusY, CameraFocusZ + 15.0f}; // rouz edit (Claude)
		(*(CVector*)&(Camera_GetMatrixMutable())->fx) = (CVector){0.0f, 0.0f, -1.0f};
		(*(CVector*)&(Camera_GetMatrixMutable())->ux) = (CVector){0.0f, 1.0f, 0.0f};
		(*(CVector*)&(Camera_GetMatrixMutable())->rx) = (CVector){1.0f, 0.0f, 0.0f};
		Camera_CopyMatrixToRwFrame(); // rouz edit (Claude)
		break;
	}
	case REPLAYCAMMODE_FIXED:
	{
		(*(CVector*)&(Camera_GetMatrixMutable())->px) = (CVector){CameraFixedX, CameraFixedY, CameraFixedZ};
		CVector forward = {CameraFocusX - CameraFixedX, CameraFocusY - CameraFixedY, CameraFocusZ - CameraFixedZ};
		VectorMath_Normalise(&forward); // rouz edit (Claude)
		CVector right = VectorMath_Cross((CVector){0.0f, 0.0f, 1.0f}, forward); // rouz edit (Claude)
		VectorMath_Normalise(&right); // rouz edit (Claude)
		CVector up = VectorMath_Cross(forward, right); // rouz edit (Claude)
		VectorMath_Normalise(&up); // rouz edit (Claude)
		(*(CVector*)&(Camera_GetMatrixMutable())->fx) = forward;
		(*(CVector*)&(Camera_GetMatrixMutable())->ux) = up;
		(*(CVector*)&(Camera_GetMatrixMutable())->rx) = right;
		Camera_CopyMatrixToRwFrame(); // rouz edit (Claude)
		break;
	}
	default:
		break;
	}
	Camera_SetGameCamPos((CVector*)&Camera_GetMatrixMutable()->px); // rouz edit (Claude)
	Camera_CalculateDerivedValuesAndUpdateRwFrame(); // rouz edit (Claude)
}

extern WeaponEffects gCrossHair;

void Replay_TriggerPlayback(uint8 cam_mode, float cam_x, float cam_y, float cam_z, bool load_scene)
{
	if (Replay_mode != MODE_RECORD) // rouz edit (ChatGPT)
		return;
	CameraFixedX = cam_x;
	CameraFixedY = cam_y;
	CameraFixedZ = cam_z;
	Replay_mode = MODE_PLAYBACK; // rouz edit (ChatGPT)
	Replay_framesActiveLookAroundCam = 0; // rouz edit (ChatGPT)
	ReplayCameraMode = cam_mode;
	Replay_allowLookAroundCam = true; // rouz edit (ChatGPT)
	Replay_playingBackFromFile = false; // rouz edit (ChatGPT)
	OldRadioStation = DMAudio_GetRadioInCar();
	DMAudio_ChangeMusicMode(MUSICMODE_FRONTEND);
	DMAudio_SetEffectsFadeVol(0);
	DMAudio_SetMusicFadeVol(0);
	// Enter the C controller or read its canonical count at the original call point
	Escalators_Shutdown();
	WaterCreatures_RemoveAll(); // rouz edit (ChatGPT)
	int current;
	for (current = 0; current < NUM_REPLAYBUFFERS; current++)
		if (BufferStatus[current] == REPLAYBUFFER_RECORD)
			break;
	int first;
	for (first = (current + 1) % NUM_REPLAYBUFFERS; ; first = (first + 1) % NUM_REPLAYBUFFERS)
		if (BufferStatus[first] == REPLAYBUFFER_RECORD || BufferStatus[first] == REPLAYBUFFER_PLAYBACK)
			break;
	Playback.m_bSlot = first;
	Playback.m_nOffset = 0;
	Playback.m_pBase = Buffers[first];
	Object_DeleteAllTempObjectsInArea(&(CVector){0.0f, 0.0f, 0.0f}, 1000000.0f); // rouz edit (Claude)
	StoreStuffInMem();
	EmptyPedsAndVehiclePools();
	SlowMotion = 1;
	// Enter the C skidmark algorithm with the original owner expressions
	Skidmarks_Clear();
	Replay_StreamAllNecessaryCarsAndPeds();
	if (load_scene)
		bDoLoadSceneWhenDone = false;
	else{
		bDoLoadSceneWhenDone = true;
		LoadSceneX = (*(CVector*)&(Camera_GetMatrixMutable())->px).x;
		LoadSceneY = (*(CVector*)&(Camera_GetMatrixMutable())->px).y;
		LoadSceneZ = (*(CVector*)&(Camera_GetMatrixMutable())->px).z;
		CVector ff_coord;
		FindFirstFocusCoordinate(&ff_coord);
		Game_currLevel = Zones_GetLevelFromPosition((ZonesPosition){ff_coord.x, ff_coord.y, ff_coord.z});
		Collision_SortOutCollisionAfterLoad();
		Streaming_LoadSceneP(&ff_coord); // rouz edit (Claude)
	}
	if (cam_mode == REPLAYCAMMODE_ASSTORED)
		Camera_SetCarZoomIndicatorCinematic(); // rouz edit (Claude)
	gCrossHair.m_bActive = false;
	Explosion_ClearAllExplosions();
	// Enter the C plane-banner algorithm with the original input capture
	PlaneBanners_Init();
#ifndef FIX_BUGS // this doesn't do anything useful and accesses destroyed player ped
	TheCamera.Restore();
#endif
	Draw_SetFOV(70.0f);
}

static void StoreStuffInMem(void)
{
#ifdef FIX_BUGS
	for (int i = 0; i < NUMPLAYERS; i++)
				// Access raw storage through the C store or pool API
		nHandleOfPlayerPed[i] = CPool_GetIndex(Pools_GetPedPool(), World_Players[i].m_pPed);
		#endif
		// Access raw storage through the C store or pool API
	int i = CPool_GetSize(Pools_GetPedPool());
		while (--i >= 0) {
				// Access raw storage through the C store or pool API
		CPed* ped = ((CPed*)CPool_GetSlot(Pools_GetPedPool(), i));
				if (!ped)
			continue;
		if (PED(ped)->m_attractor)
			PedAttractorManager_DeRegisterPed((CPed*)ped, PED(ped)->m_attractor); // rouz edit (Claude)
	}
		// Access raw storage through the C store or pool API
	CPool_Store(Pools_GetVehiclePool(), &VehiclePoolSnapshot);
	CPool_Store(Pools_GetPedPool(), &PedPoolSnapshot);
	CPool_Store(Pools_GetObjectPool(), &ObjectPoolSnapshot);
	CPool_Store(Pools_GetPtrNodePool(), &PtrNodePoolSnapshot);
	CPool_Store(Pools_GetEntryInfoNodePool(), &EntryInfoNodePoolSnapshot);
	CPool_Store(Pools_GetDummyPool(), &DummyPoolSnapshot);
		pWorld1 = (uint8*)malloc(sizeof(CSector) * NUMSECTORS_X * NUMSECTORS_Y); // rouz edit (ChatGPT)
	memcpy(pWorld1, World_GetSector(0, 0), NUMSECTORS_X * NUMSECTORS_Y * sizeof(CSector));
	WorldPtrList = World_ms_listMovingEntityPtrs.first; // why
	BigBuildingPtrList = World_ms_bigBuildingsList[LEVEL_GENERIC].first;
	pPickups = (uint8*)malloc(sizeof(CPickup) * NUMPICKUPS); // rouz edit (ChatGPT)
	memcpy(pPickups, Pickups_aPickUps, NUMPICKUPS * sizeof(CPickup));
	pReferences = (uint8*)malloc(sizeof(CReference) * NUMREFERENCES); // rouz edit (ChatGPT)
	memcpy(pReferences, References_aRefs, NUMREFERENCES * sizeof(CReference));
	pEmptyReferences = References_pEmptyList;
	pStoredCam = (uint8*)malloc(Camera_GetInstanceSize()); // rouz edit (ChatGPT)
	memcpy(pStoredCam, Camera_GetInstance(), Camera_GetInstanceSize()); // rouz edit (Claude)
	pRadarBlips = (uint8*)malloc(sizeof(sRadarTraceData) * NUMRADARBLIPS); // rouz edit (ChatGPT)
	memcpy(pRadarBlips, Radar_ms_RadarTrace, NUMRADARBLIPS * sizeof(sRadarTraceData));
	PlayerWanted = *PLAYER(FindPlayerPed())->m_pWanted;
	PlayerInfo_Assign(&PlayerInfo, &World_Players[0]); // rouz edit (Claude): CPlayerInfo operator= deep copies m_ColModel
	Time1 = (*Timer_GetTimeInMilliseconds());
	Time2 = Timer_GetTimeInMillisecondsNonClipped();
	Time3 = Timer_GetPreviousTimeInMilliseconds();
	Time4 = Timer_GetTimeInMillisecondsPauseMode();
	Frame = (*Timer_GetFrameCounter());
	ClockHours = Clock_GetHours();
	ClockMinutes = Clock_GetMinutes();
	OldWeatherType = Weather_OldWeatherType;
	NewWeatherType = Weather_NewWeatherType;
	WeatherInterpolationValue = Weather_InterpolationValue;
	CurrArea = Game_currArea;
	TimeStepNonClipped = (*Timer_GetTimeStepNonClipped());
	TimeStep = (*Timer_GetTimeStep());
	TimeScale = (*Timer_GetTimeScale());
	ms_nNumCivMale_Stored = Population_nNumCivMale; // rouz edit (ChatGPT)
	ms_nNumCivFemale_Stored = Population_nNumCivFemale; // rouz edit (ChatGPT)
	ms_nNumCop_Stored = Population_nNumCop; // rouz edit (ChatGPT)
	ms_nNumEmergency_Stored = Population_nNumEmergency; // rouz edit (ChatGPT)
	ms_nNumGang1_Stored = Population_nNumGang1; // rouz edit (ChatGPT)
	ms_nNumGang2_Stored = Population_nNumGang2; // rouz edit (ChatGPT)
	ms_nNumGang3_Stored = Population_nNumGang3; // rouz edit (ChatGPT)
	ms_nNumGang4_Stored = Population_nNumGang4; // rouz edit (ChatGPT)
	ms_nNumGang5_Stored = Population_nNumGang5; // rouz edit (ChatGPT)
	ms_nNumGang6_Stored = Population_nNumGang6; // rouz edit (ChatGPT)
	ms_nNumGang7_Stored = Population_nNumGang7; // rouz edit (ChatGPT)
	ms_nNumGang8_Stored = Population_nNumGang8; // rouz edit (ChatGPT)
	ms_nNumGang9_Stored = Population_nNumGang9; // rouz edit (ChatGPT)
	ms_nNumDummy_Stored = Population_nNumDummy; // rouz edit (ChatGPT)
	ms_nTotalCivPeds_Stored = Population_nTotalCivPeds; // rouz edit (ChatGPT)
	ms_nTotalGangPeds_Stored = Population_nTotalGangPeds; // rouz edit (ChatGPT)
	ms_nTotalPeds_Stored = Population_nTotalPeds; // rouz edit (ChatGPT)
	ms_nTotalMissionPeds_Stored = Population_nTotalMissionPeds; // rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
	int size = CPool_GetSize(Pools_GetPedPool());
		pPedAnims = (CStoredDetailedAnimationState*)malloc(sizeof(CStoredDetailedAnimationState)*size); // rouz edit (ChatGPT)
	for (int i = 0; i < size; i++) {
				// Access raw storage through the C store or pool API
		CPed* ped = ((CPed*)CPool_GetSlot(Pools_GetPedPool(), i));
				if (ped)
			StoreDetailedPedAnimation(ped, &pPedAnims[i]);
	}
	pGarages = (uint8*)malloc(Garages_GetGarageArraySize()); // rouz edit (ChatGPT)
	memcpy(pGarages, Garages_GetGarageData(0), Garages_GetGarageArraySize()); // rouz edit (Claude)
	FireArray = (CFire*)malloc(sizeof(CFire)*NUM_FIRES); // rouz edit (ChatGPT)
	memcpy(FireArray, gFireManager.m_aFires, sizeof(gFireManager.m_aFires));
	NumOfFires = gFireManager.m_nTotalFires;
	paProjectileInfo = (uint8*)malloc(sizeof(ProjectileInfo_records)); // rouz edit (ChatGPT)
	memcpy(paProjectileInfo, ProjectileInfo_records, sizeof(ProjectileInfo_records));
	paProjectiles = (uint8*)malloc(sizeof(ProjectileInfo_projectiles)); // rouz edit (ChatGPT)
	memcpy(paProjectiles, ProjectileInfo_projectiles, sizeof(ProjectileInfo_projectiles));
	// Enter the C scripted-path operation at the original call point
	ScriptPaths_Save_ForReplay();
}

static void RestoreStuffFromMem(void)
{
		// Access raw storage through the C store or pool API
	CPool_CopyBack(Pools_GetVehiclePool(), &VehiclePoolSnapshot);
	CPool_CopyBack(Pools_GetPedPool(), &PedPoolSnapshot);
	CPool_CopyBack(Pools_GetObjectPool(), &ObjectPoolSnapshot);
	CPool_CopyBack(Pools_GetPtrNodePool(), &PtrNodePoolSnapshot);
	CPool_CopyBack(Pools_GetEntryInfoNodePool(), &EntryInfoNodePoolSnapshot);
	CPool_CopyBack(Pools_GetDummyPool(), &DummyPoolSnapshot);
		memcpy(World_GetSector(0, 0), pWorld1, sizeof(CSector) * NUMSECTORS_X * NUMSECTORS_Y);
	free(pWorld1); // rouz edit (ChatGPT)
	pWorld1 = nil;
	World_ms_listMovingEntityPtrs.first = WorldPtrList;
	World_ms_bigBuildingsList[LEVEL_GENERIC].first = BigBuildingPtrList;
	memcpy(Pickups_aPickUps, pPickups, sizeof(CPickup) * NUMPICKUPS);
	free(pPickups); // rouz edit (ChatGPT)
	pPickups = nil;
	memcpy(References_aRefs, pReferences, sizeof(CReference) * NUMREFERENCES);
	free(pReferences); // rouz edit (ChatGPT)
	pReferences = nil;
	References_pEmptyList = pEmptyReferences;
	pEmptyReferences = nil;
	memcpy(Camera_GetInstance(), pStoredCam, Camera_GetInstanceSize()); // rouz edit (Claude)
	free(pStoredCam); // rouz edit (ChatGPT)
	pStoredCam = nil;
	memcpy(Radar_ms_RadarTrace, pRadarBlips, sizeof(sRadarTraceData) * NUMRADARBLIPS);
	free(pRadarBlips); // rouz edit (ChatGPT)
	pRadarBlips = nil;
#ifdef FIX_BUGS
	for (int i = 0; i < NUMPLAYERS; i++) {
				// Access raw storage through the C store or pool API
		CPlayerPed* pPlayerPed = (CPlayerPed*)((CPed*)CPool_GetAt(Pools_GetPedPool(), nHandleOfPlayerPed[i]));
				assert(pPlayerPed);
		World_Players[i].m_pPed = pPlayerPed;
		References_RegisterReference((CEntity*)pPlayerPed, (CEntity**)&World_Players[i].m_pPed); // rouz edit (Claude)
	}
#endif
	// Allocate and copy the complete plain wanted record for replay restoration
	PLAYER(FindPlayerPed())->m_pWanted = (CWanted*)malloc(sizeof(CWanted));
	assert(PLAYER(FindPlayerPed())->m_pWanted);
	Wanted_Copy(PLAYER(FindPlayerPed())->m_pWanted,&PlayerWanted);
	PlayerInfo_Assign(&World_Players[0], &PlayerInfo); // rouz edit (Claude): CPlayerInfo operator= deep copies m_ColModel
		// Access raw storage through the C store or pool API
	int i = CPool_GetSize(Pools_GetPedPool());
		while (--i >= 0) {
				// Access raw storage through the C store or pool API
		CPed* ped = ((CPed*)CPool_GetSlot(Pools_GetPedPool(), i));
				if (!ped)
			continue;
		int mi = ENT(ped)->m_modelIndex;
		Streaming_RequestModel(mi, 0); // rouz edit (ChatGPT)
		Streaming_LoadAllRequestedModels(false);
		ENT(ped)->m_rwObject = nil;
		ENT(ped)->m_modelIndex = -1;
		Entity_SetModelIndex((CEntity*)ped, mi);
		PED(ped)->m_pVehicleAnim = nil;
		PHYS(ped)->m_audioEntityId = DMAudio_CreateEntity(AUDIOTYPE_PHYSICAL, ped);
		DMAudio_SetEntityStatus(PHYS(ped)->m_audioEntityId, TRUE);
		Population_UpdatePedCount((ePedType)PED(ped)->m_nPedType, false); // rouz edit (ChatGPT)
		for (int j = 0; j < TOTAL_WEAPON_SLOTS; j++) {
			int mi1 = WeaponInfo_GetWeaponInfo(PED(ped)->m_weapons[j].m_eWeaponType)->m_nModelId;
			if (mi1 != -1)
				Streaming_RequestModel(mi1, STREAMFLAGS_DEPENDENCY); // rouz edit (ChatGPT)
			int mi2 = WeaponInfo_GetWeaponInfo(PED(ped)->m_weapons[j].m_eWeaponType)->m_nModel2Id;
			if (mi2 != -1)
				Streaming_RequestModel(mi2, STREAMFLAGS_DEPENDENCY); // rouz edit (ChatGPT)
			Streaming_LoadAllRequestedModels(false);
			Weapon_Initialise(&PED(ped)->m_weapons[j], PED(ped)->m_weapons[j].m_eWeaponType, PED(ped)->m_weapons[j].m_nAmmoTotal); // rouz edit (Claude)
		}
		if (PED(ped)->m_wepModelID >= 0) {
			PED(ped)->m_pWeaponModel = nil;
			if (Ped_IsPlayer((CEntity*)ped))
				PLAYER(ped)->m_pMinigunTopAtomic = nil;
			Ped_AddWeaponModel((CPed*)ped, PED(ped)->m_wepModelID);
		}
		if (PED(ped)->m_nPedType == PEDTYPE_COP) {
			// Allocate the restored cop stinger without invoking C++ new.
			COP(ped)->m_pStinger = (CStinger*)malloc(sizeof(CStinger));
			assert(COP(ped)->m_pStinger);
			Stinger_ConstructInSlot(COP(ped)->m_pStinger); // rouz edit (Claude)
		}
	}
		// Access raw storage through the C store or pool API
	i = CPool_GetSize(Pools_GetVehiclePool());
		while (--i >= 0) {
				// Access raw storage through the C store or pool API
		CVehicle* vehicle = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
				if (!vehicle)
			continue;
		int mi = ENT(vehicle)->m_modelIndex;
		Streaming_RequestModel(mi, 0); // rouz edit (ChatGPT)
		Streaming_LoadAllRequestedModels(false);
		ENT(vehicle)->m_rwObject = nil;
		ENT(vehicle)->m_modelIndex = -1;
		Entity_SetModelIndex((CEntity*)vehicle, mi);
		if ((VEH(vehicle)->m_vehType == VEHICLE_TYPE_CAR)) {
			CAutomobile* car = (CAutomobile*)vehicle;
			if (mi == MI_DODO) {
				// Use the C helper and retain the original typed SDK result
				RpAtomicSetFlags((RpAtomic*)((RwObject*)GetFirstObject(AUTO(car)->m_aCarNodes[CAR_WHEEL_LF])), 0);
				//+ rouz edit (Claude)
				// Move the right front wheel next to the left one through temporary attached matrices
				CMatrix tmp1, tmp2;
				tmp1.m_attachment = nil;
				tmp1.m_hasRwMatrix = false;
				Matrix_Attach(&tmp1, RwFrameGetMatrix(AUTO(car)->m_aCarNodes[CAR_WHEEL_RF]), false);
				tmp2.m_attachment = nil;
				tmp2.m_hasRwMatrix = false;
				Matrix_Attach(&tmp2, RwFrameGetMatrix(AUTO(car)->m_aCarNodes[CAR_WHEEL_LF]), false);
				tmp1.px += tmp2.px + 0.1f;
				tmp1.pz += tmp2.pz;
				Matrix_UpdateRW(&tmp1);
				Matrix_Destruct(&tmp2);
				Matrix_Destruct(&tmp1);
				//- rouz edit (Claude)
			}
			else if (mi == MI_HUNTER) {
				// Use the C helper and retain the original typed SDK result
				RpAtomicSetFlags((RpAtomic*)((RwObject*)GetFirstObject(AUTO(car)->m_aCarNodes[CAR_WHEEL_LB])), 0);
				// Use the C helper and retain the original typed SDK result
				RpAtomicSetFlags((RpAtomic*)((RwObject*)GetFirstObject(AUTO(car)->m_aCarNodes[CAR_WHEEL_RB])), 0);
			}
			else if ((VEH(vehicle)->pHandling->Flags & HANDLING_IS_HELI)) {
				// Use the C helper and retain the original typed SDK result
				RpAtomicSetFlags((RpAtomic*)((RwObject*)GetFirstObject(AUTO(car)->m_aCarNodes[CAR_WHEEL_LF])), 0);
				// Use the C helper and retain the original typed SDK result
				RpAtomicSetFlags((RpAtomic*)((RwObject*)GetFirstObject(AUTO(car)->m_aCarNodes[CAR_WHEEL_RF])), 0);
				// Use the C helper and retain the original typed SDK result
				RpAtomicSetFlags((RpAtomic*)((RwObject*)GetFirstObject(AUTO(car)->m_aCarNodes[CAR_WHEEL_LB])), 0);
				// Use the C helper and retain the original typed SDK result
				RpAtomicSetFlags((RpAtomic*)((RwObject*)GetFirstObject(AUTO(car)->m_aCarNodes[CAR_WHEEL_RB])), 0);
			}
		}
		if ((VEH(vehicle)->m_vehType == VEHICLE_TYPE_CAR)){
			CAutomobile* car = (CAutomobile*)vehicle;
			int32 panels = AUTO(car)->Damage.m_panelStatus;
			AUTO(car)->Damage.m_panelStatus = 0;
			ApplyPanelDamageToCar(panels, car, true);
			Automobile_SetDoorDamage((CEntity*)car, CAR_BONNET, DOOR_BONNET, true);
			Automobile_SetDoorDamage((CEntity*)car, CAR_BOOT, DOOR_BOOT, true);
			Automobile_SetDoorDamage((CEntity*)car, CAR_DOOR_LF, DOOR_FRONT_LEFT, true);
			Automobile_SetDoorDamage((CEntity*)car, CAR_DOOR_RF, DOOR_FRONT_RIGHT, true);
			Automobile_SetDoorDamage((CEntity*)car, CAR_DOOR_LR, DOOR_REAR_LEFT, true);
			Automobile_SetDoorDamage((CEntity*)car, CAR_DOOR_RR, DOOR_REAR_RIGHT, true);
		}
		PHYS(vehicle)->m_audioEntityId = DMAudio_CreateEntity(AUDIOTYPE_PHYSICAL, vehicle);
		DMAudio_SetEntityStatus(PHYS(vehicle)->m_audioEntityId, TRUE);
		CarCtrl_UpdateCarCount(vehicle, false);
		if ((mi == MI_AIRTRAIN || mi == MI_DEADDODO) && ENT(vehicle)->m_rwObject){
			VehicleModelInfoC* info = (VehicleModelInfoC*)ModelRegistry_Get(mi); // rouz edit (Claude)
			if (RwObjectGetType(ENT(vehicle)->m_rwObject) == rpATOMIC){
				Matrix_Detach(MAT(vehicle)); // rouz edit (Claude)
				if (ENT(vehicle)->m_rwObject){
					if (RwObjectGetType(ENT(vehicle)->m_rwObject) == rpATOMIC){
						RwFrame* frame = RpAtomicGetFrame((RpAtomic*)ENT(vehicle)->m_rwObject);
						RpAtomicDestroy((RpAtomic*)ENT(vehicle)->m_rwObject);
						RwFrameDestroy(frame);
					}
					ENT(vehicle)->m_rwObject = nil;
				}
			}else{
				Entity_DeleteRwObject((CEntity*)vehicle);
				int model_id = info->m_wheelId;
				if (model_id != -1){
					if ((ENT(vehicle)->m_rwObject = (RwObject*)ModelInfo_CreateInstance(ModelRegistry_Get(model_id)))){ // rouz edit (ChatGPT)
						Matrix_AttachRW(MAT(vehicle), RwFrameGetMatrix(RpClumpGetFrame((RpClump*)ENT(vehicle)->m_rwObject)), false);
					}
				}
			}
		}
	}
	PrintElementsInPtrList();
		// Access raw storage through the C store or pool API
	i = CPool_GetSize(Pools_GetObjectPool());
		while (--i >= 0) {
				// Access raw storage through the C store or pool API
		CObject* object = ((CObject*)CPool_GetSlot(Pools_GetObjectPool(), i));
				if (!object)
			continue;
		int mi = ENT(object)->m_modelIndex;
		ENT(object)->m_rwObject = nil;
		ENT(object)->m_modelIndex = -1;
		Entity_SetModelIndexNoCreate((CEntity*)object, mi);
		(*MAT(object)).m_attachment = nil;
	}
		// Access raw storage through the C store or pool API
	i = CPool_GetSize(Pools_GetDummyPool());
		while (--i >= 0) {
				// Access raw storage through the C store or pool API
		CEntity* dummy = ((CEntity*)CPool_GetSlot(Pools_GetDummyPool(), i));
				if (!dummy)
			continue;
		int mi = ENT(dummy)->m_modelIndex;
		ENT(dummy)->m_rwObject = nil;
		ENT(dummy)->m_modelIndex = -1;
		Entity_SetModelIndexNoCreate((CEntity*)dummy, mi);
		(*MAT(dummy)).m_attachment = nil;
	}
	++ClockMinutes;
	Timer_SetTimeInMilliseconds(Time1);
	Timer_SetTimeInMillisecondsNonClipped(Time2);
	Timer_SetPreviousTimeInMilliseconds(Time3);
	Timer_SetTimeInMillisecondsPauseMode(Time4);
	Timer_SetTimeScale(TimeScale);
	Timer_SetFrameCounter(Frame);
	Timer_SetTimeStep(TimeStep);
	Timer_SetTimeStepNonClipped(TimeStepNonClipped);
	Clock_SetGameClock(ClockHours, ClockMinutes);
	Weather_OldWeatherType = OldWeatherType;
	Weather_NewWeatherType = NewWeatherType;
	Weather_InterpolationValue = WeatherInterpolationValue;
	Game_currArea = CurrArea;
	Population_nNumCivMale = ms_nNumCivMale_Stored; // rouz edit (ChatGPT)
	Population_nNumCivFemale = ms_nNumCivFemale_Stored; // rouz edit (ChatGPT)
	Population_nNumCop = ms_nNumCop_Stored; // rouz edit (ChatGPT)
	Population_nNumEmergency = ms_nNumEmergency_Stored; // rouz edit (ChatGPT)
	Population_nNumGang1 = ms_nNumGang1_Stored; // rouz edit (ChatGPT)
	Population_nNumGang2 = ms_nNumGang2_Stored; // rouz edit (ChatGPT)
	Population_nNumGang3 = ms_nNumGang3_Stored; // rouz edit (ChatGPT)
	Population_nNumGang4 = ms_nNumGang4_Stored; // rouz edit (ChatGPT)
	Population_nNumGang5 = ms_nNumGang5_Stored; // rouz edit (ChatGPT)
	Population_nNumGang6 = ms_nNumGang6_Stored; // rouz edit (ChatGPT)
	Population_nNumGang7 = ms_nNumGang7_Stored; // rouz edit (ChatGPT)
	Population_nNumGang8 = ms_nNumGang8_Stored; // rouz edit (ChatGPT)
	Population_nNumGang9 = ms_nNumGang9_Stored; // rouz edit (ChatGPT)
	Population_nNumDummy = ms_nNumDummy_Stored; // rouz edit (ChatGPT)
	Population_nTotalCivPeds = ms_nTotalCivPeds_Stored; // rouz edit (ChatGPT)
	Population_nTotalGangPeds = ms_nTotalGangPeds_Stored; // rouz edit (ChatGPT)
	Population_nTotalPeds = ms_nTotalPeds_Stored; // rouz edit (ChatGPT)
	Population_nTotalMissionPeds = ms_nTotalMissionPeds_Stored; // rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
	for (int i = 0; i < CPool_GetSize(Pools_GetPedPool()); i++) {
		// Access raw storage through the C store or pool API
		CPed* ped = ((CPed*)CPool_GetSlot(Pools_GetPedPool(), i));
			if (!ped)
			continue;
		RetrieveDetailedPedAnimation(ped, &pPedAnims[i]);
	}
	free(pPedAnims); // rouz edit (ChatGPT)
	pPedAnims = nil;
	memcpy(Garages_GetGarageData(0), pGarages, Garages_GetGarageArraySize()); // rouz edit (Claude)
	free(pGarages); // rouz edit (ChatGPT)
	pGarages = nil;
	memcpy(gFireManager.m_aFires, FireArray, sizeof(gFireManager.m_aFires));
	free(FireArray); // rouz edit (ChatGPT)
	FireArray = nil;
	gFireManager.m_nTotalFires = NumOfFires;
	memcpy(ProjectileInfo_records, paProjectileInfo, sizeof(ProjectileInfo_records));
	free(paProjectileInfo); // rouz edit (ChatGPT)
	paProjectileInfo = nil;
	memcpy(ProjectileInfo_projectiles, paProjectiles, sizeof(ProjectileInfo_projectiles));
	free(paProjectiles); // rouz edit (ChatGPT)
	paProjectiles = nil;
	// Enter the C scripted-path operation at the original call point
	ScriptPaths_Load_ForReplay();
	Explosion_ClearAllExplosions();
	DMAudio_ChangeMusicMode(MUSICMODE_FRONTEND);
	DMAudio_SetRadioInCar(OldRadioStation);
	DMAudio_ChangeMusicMode(MUSICMODE_GAME);
}

static void EmptyPedsAndVehiclePools(void)
{
		// Access raw storage through the C store or pool API
	int i = CPool_GetSize(Pools_GetVehiclePool());
		while (--i >= 0) {
				// Access raw storage through the C store or pool API
		CVehicle* v = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
				if (!v)
			continue;
		World_Remove((CEntity*)v);
		// Destroy and release the replay vehicle without invoking C++ delete.
		Entity_DestructEntity((CEntity*)v);
				// Access raw storage through the C store or pool API
		CPool_Delete(Pools_GetVehiclePool(), v);
			}
		// Access raw storage through the C store or pool API
	i = CPool_GetSize(Pools_GetPedPool());
		while (--i >= 0) {
				// Access raw storage through the C store or pool API
		CPed* p = ((CPed*)CPool_GetSlot(Pools_GetPedPool(), i));
				if (!p)
			continue;
		World_Remove((CEntity*)p);
		// Destroy and release the replay ped without invoking C++ delete.
		Entity_DestructEntity((CEntity*)p);
				// Access raw storage through the C store or pool API
		CPool_Delete(Pools_GetPedPool(), p);
			}
}

static void EmptyAllPools(void)
{
	EmptyPedsAndVehiclePools();
		// Access raw storage through the C store or pool API
	int i = CPool_GetSize(Pools_GetObjectPool());
		while (--i >= 0) {
				// Access raw storage through the C store or pool API
		CObject* o = ((CObject*)CPool_GetSlot(Pools_GetObjectPool(), i));
				if (!o)
			continue;
		World_Remove((CEntity*)o);
		// Destroy and release the replay object without invoking C++ delete.
		Entity_DestructEntity((CEntity*)o);
				// Access raw storage through the C store or pool API
		CPool_Delete(Pools_GetObjectPool(), o);
			}
		// Access raw storage through the C store or pool API
	i = CPool_GetSize(Pools_GetDummyPool());
		while (--i >= 0) {
				// Access raw storage through the C store or pool API
		CEntity* d = ((CEntity*)CPool_GetSlot(Pools_GetDummyPool(), i));
				if (!d)
			continue;
		World_Remove((CEntity*)d);
		// Destroy and release the replay dummy without invoking C++ delete.
		Entity_DestructEntity((CEntity*)d);
				// Access raw storage through the C store or pool API
		CPool_Delete(Pools_GetDummyPool(), d);
			}
}

static void MarkEverythingAsNew(void)
{
		// Access raw storage through the C store or pool API
	int i = CPool_GetSize(Pools_GetVehiclePool());
		while (--i >= 0) {
				// Access raw storage through the C store or pool API
		CVehicle* v = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
				if (!v)
			continue;
		VEH(v)->bHasAlreadyBeenRecorded = false;
	}
		// Access raw storage through the C store or pool API
	i = CPool_GetSize(Pools_GetPedPool());
		while (--i >= 0) {
				// Access raw storage through the C store or pool API
		CPed* p = ((CPed*)CPool_GetSlot(Pools_GetPedPool(), i));
				if (!p)
			continue;
		PED(p)->bHasAlreadyBeenRecorded = false;
	}
}

static void SaveReplayToHD(void)
{
	FileMgr_SetDirMyDocuments();
	int fw = FileMgr_OpenFileForWriting("replay.rep");
#ifdef FIX_REPLAY_BUGS
	if (fw == 0) {
#else
	if (fw < 0){ // BUG?
#endif
		printf("Couldn't open replay.rep for writing");
		FileMgr_SetDir("");
		return;
	}
	FileMgr_Write(fw, "gta3_7f", sizeof("gta3_7f"));
	int current;
	for (current = 0; current < NUM_REPLAYBUFFERS; current++)
		if (BufferStatus[current] == REPLAYBUFFER_RECORD)
			break;
	int first;
	for (first = (current + 1) % NUM_REPLAYBUFFERS; ; first = (first + 1) % NUM_REPLAYBUFFERS)
		if (BufferStatus[first] == REPLAYBUFFER_RECORD || BufferStatus[first] == REPLAYBUFFER_PLAYBACK)
			break;
	for(int i = first; ; i = (i + 1) % NUM_REPLAYBUFFERS){
		FileMgr_Write(fw, (char*)Buffers[i], sizeof(Buffers[i]));
		if (BufferStatus[i] == REPLAYBUFFER_RECORD)
			break;
	}
	FileMgr_CloseFile(fw);
	FileMgr_SetDir("");
}

static void PlayReplayFromHD(void)
{
	FileMgr_SetDirMyDocuments();
	int fr = FileMgr_OpenFile("replay.rep", "rb");
	if (fr == 0) {
		printf("Couldn't open replay.rep for reading");
#ifdef FIX_REPLAY_BUGS
	FileMgr_SetDir("");
#endif
		return;
	}
	FileMgr_Read(fr, gString, 8);
	if (strncmp(gString, "gta3_7f", sizeof("gta3_7f"))){
		FileMgr_CloseFile(fr);
		printf("Wrong file type for replay");
		FileMgr_SetDir("");
		return;
	}
	int slot;
	for (slot = 0; FileMgr_Read(fr, (char*)Buffers[slot], sizeof(Buffers[slot])); slot++)
		BufferStatus[slot] = REPLAYBUFFER_PLAYBACK;
	BufferStatus[slot - 1] = REPLAYBUFFER_RECORD;
	while (slot < NUM_REPLAYBUFFERS)
		BufferStatus[slot++] = REPLAYBUFFER_UNUSED;
	FileMgr_CloseFile(fr);
	FileMgr_SetDir("");
	Replay_TriggerPlayback(REPLAYCAMMODE_ASSTORED, 0.0f, 0.0f, 0.0f, false);
	Replay_playingBackFromFile = true; // rouz edit (ChatGPT)
	Replay_allowLookAroundCam = true; // rouz edit (ChatGPT)
	Replay_StreamAllNecessaryCarsAndPeds();
}

void Replay_StreamAllNecessaryCarsAndPeds(void)
{
	for (int slot = 0; slot < NUM_REPLAYBUFFERS; slot++) {
		if (BufferStatus[slot] == REPLAYBUFFER_UNUSED)
			continue;
		for (size_t offset = 0; Buffers[slot][offset] != REPLAYPACKET_END; offset += FindSizeOfPacket(Buffers[slot][offset])) {
			switch (Buffers[slot][offset]) {
			case REPLAYPACKET_VEHICLE:
				Streaming_RequestModel(((tVehicleUpdatePacket*)&Buffers[slot][offset])->mi, 0); // rouz edit (ChatGPT)
				break;
			case REPLAYPACKET_BIKE:
				Streaming_RequestModel(((tBikeUpdatePacket*)&Buffers[slot][offset])->mi, 0); // rouz edit (ChatGPT)
				break;
			case REPLAYPACKET_PED_HEADER:
				Streaming_RequestModel(((tPedHeaderPacket*)&Buffers[slot][offset])->mi, 0); // rouz edit (ChatGPT)
				break;
			default:
				break;
			}
		}
	}
	Streaming_LoadAllRequestedModels(false);
}

static void FindFirstFocusCoordinate(CVector *coord)
{
	*coord = (CVector){0.0f, 0.0f, 0.0f};
	for (int slot = 0; slot < NUM_REPLAYBUFFERS; slot++) {
		if (BufferStatus[slot] == REPLAYBUFFER_UNUSED)
			continue;
		for (size_t offset = 0; Buffers[slot][offset] != REPLAYPACKET_END; offset += FindSizeOfPacket(Buffers[slot][offset])) {
			if (Buffers[slot][offset] == REPLAYPACKET_GENERAL) {
				*coord = ((tGeneralPacket*)&Buffers[slot][offset])->player_pos;
				return;
			}
		}
	}
}

//+ rouz edit (ChatGPT)
bool ReplayHost_HasPlayerVehicle(void)
{
    // Query the original player vehicle at the camera decision point
    return FindPlayerVehicle() != nil;
}
//- rouz edit (ChatGPT)

//+ rouz edit (ChatGPT)
void ReplayHost_ApplyLookAround(void)
{
    // Apply the camera geometry using the native collision and render types
    ApplyLookAroundCam(); // rouz edit (Claude)
}
//- rouz edit (ChatGPT)

static void ApplyLookAroundCam(void)
{
    // Apply the original camera geometry after C updates its scalar state
	// Delegate the offset of the camera from its focus to the C implementation
	CVector offsetC;
	Replay_LookAroundOffset(Replay_distanceLookAroundCam, Replay_alphaAngleLookAroundCam, Replay_betaAngleLookAroundCam, &offsetC);
	CVector camera_pt = {offsetC.x, offsetC.y, offsetC.z};
	CVector focus = (CVector){CameraFocusX, CameraFocusY, CameraFocusZ};
	//+ rouz edit (Claude)
	// Offset the camera from its focus
	camera_pt.x += focus.x;
	camera_pt.y += focus.y;
	camera_pt.z += focus.z;
	CColPoint cp;
	CEntity* pe = nil;
	// Pull the camera in front of any building in the way
	if (World_ProcessLineOfSightP(&focus, &camera_pt, &cp, &pe, true, false, false, false, false, true, true, false)){
		camera_pt = (CVector){cp.point.x, cp.point.y, cp.point.z};
		CVector direction = {focus.x - cp.point.x, focus.y - cp.point.y, focus.z - cp.point.z};
		VectorMath_Normalise(&direction);
		camera_pt.x += direction.x / 4.0f;
		camera_pt.y += direction.y / 4.0f;
		camera_pt.z += direction.z / 4.0f;
	}
	//- rouz edit (Claude)
	// Delegate the orientation of the camera to the C implementation
	CVector forwardC;
	CVector rightC;
	CVector upC;
	Replay_LookAroundBasis(&focus, &camera_pt, &forwardC, &rightC, &upC);
	CVector forward = {forwardC.x, forwardC.y, forwardC.z};
	CVector right = {rightC.x, rightC.y, rightC.z};
	CVector up = {upC.x, upC.y, upC.z};
	(*(CVector*)&(Camera_GetMatrixMutable())->fx) = forward;
	(*(CVector*)&(Camera_GetMatrixMutable())->ux) = up;
	(*(CVector*)&(Camera_GetMatrixMutable())->rx) = right;
	(*(CVector*)&Camera_GetMatrixMutable()->px) = camera_pt; // rouz edit (Claude)
	Camera_CopyMatrixToRwFrame(); // rouz edit (Claude)
	Camera_CalculateDerivedValuesAndUpdateRwFrame(); // rouz edit (Claude)
}

static size_t FindSizeOfPacket(uint8 type)
{
	switch (type) {
	case REPLAYPACKET_END:			return 4;
	case REPLAYPACKET_VEHICLE:		return sizeof(tVehicleUpdatePacket);
	case REPLAYPACKET_BIKE:			return sizeof(tBikeUpdatePacket);
	case REPLAYPACKET_PED_HEADER:	return sizeof(tPedHeaderPacket);
	case REPLAYPACKET_PED_UPDATE:	return sizeof(tPedUpdatePacket);
	case REPLAYPACKET_GENERAL:		return sizeof(tGeneralPacket);
	case REPLAYPACKET_CLOCK:		return sizeof(tClockPacket);
	case REPLAYPACKET_WEATHER:		return sizeof(tWeatherPacket);
	case REPLAYPACKET_ENDOFFRAME:	return 4;
	case REPLAYPACKET_TIMER:		return sizeof(tTimerPacket);
	case REPLAYPACKET_BULLET_TRACES:return sizeof(tBulletTracePacket);
	case REPLAYPACKET_PARTICLE:		return sizeof(tParticlePacket);
	case REPLAYPACKET_MISC:			return sizeof(tMiscPacket);
	default: assert(false); break;
	}
	return 0;
}

void Replay_Display()
{
	static int TimeCount = 0;
	if (Replay_mode == MODE_RECORD) // rouz edit (ChatGPT)
		return;
	TimeCount = (TimeCount + 1) % UINT16_MAX;
	if ((TimeCount & 0x20) == 0)
		return;
	
	Font_SetScale(SCREEN_SCALE_X(1.5f), SCREEN_SCALE_Y(1.5f));
	Font_SetJustifyOff();
	Font_SetBackgroundOff();
#ifdef FIX_BUGS
	Font_SetCentreSize(SCREEN_SCALE_X(DEFAULT_SCREEN_WIDTH-20));
#else
	Font_SetCentreSize(SCREEN_WIDTH-20);
#endif
	Font_SetCentreOff();
	Font_SetPropOn();
	Font_SetColor(RGBA_Make(255, 255, 200, 200)); // rouz edit (Claude)
	Font_SetFontStyle(FONT_STANDARD);
	if (Replay_mode == MODE_PLAYBACK) // rouz edit (ChatGPT)
		Font_PrintString(SCREEN_WIDTH/15, SCREEN_HEIGHT/10, Text_Get(&TheText,"REPLAY"));
}
#endif
