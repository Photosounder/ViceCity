//+ rouz edit (Claude)
// Payphones, in C
#include "common.h"
#include <math.h>

#include "Phones.h"
#include "PhoneLogic.h"
#include "Pool.h"
#include "Pools.h"
#include "ModelIndices.h"
#include "Ped.h"
#include "PedStates.h"
#include "Pad.h"
#include "Messages.h"
#include "Camera.h"
#include "World.h"
#include "PlayerInfo.h"
#include "General.h"
#include "Timer.h"
#include "AudioScriptObject.h"
#include "RpAnimBlend.h"
#include "AnimManager.h"
#include "AnimBlendAssociation.h"
#include "soundlist.h"
#include "SaveBuf.h"
#include "EntityLayout.h"
#ifdef FIX_BUGS
#include "ReplayState.h"
#endif

#ifdef COMPATIBLE_SAVES
#define PHONEINFO_SAVE_SIZE 0xA30
#else
#define PHONEINFO_SAVE_SIZE sizeof(CPhoneInfoData)
#endif

#define ENT(e) Entity_GetData(e)
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable(e)->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)

CPhoneInfoData gPhoneInfo;

static bool bDisplayingPhoneMessage;  // is phone picked up
static uint32 PhoneEnableControlsTimer;
static CPhoneData *pPhoneDisplayingMessages;
static bool bPickingUpPhone;
static CEntity *pCallBackPed; // ped who picking up the phone (reset after pickup cb)

/*
	Entering phonebooth cutscene, showing messages and triggering these things
	by checking coordinates happens in here - blue mission marker is cosmetic.

	Repeated message means after the script set the messages for a particular phone,
	player can pick the phone again with the same messages appearing,
	after 60 seconds of last phone pick-up.
*/

// Shake the cabinet and ring every other 1880 ms, then push the matrix to RenderWare
static void
ShakeCabinet(CPhoneData *phone, bool scratchTheCabinet, bool phoneRings)
{
	CEntity *e = phone->m_pEntity;
	if (scratchTheCabinet) {
		MAT(e)->uz = (General_GetRandomNumber() % 1024) / 16000.0f + 1.0f;
		if (!phoneRings)
			PlayOneShotScriptObject(SCRIPT_SOUND_PAYPHONE_RINGING, MAT(e)->px, MAT(e)->py, MAT(e)->pz);
	} else {
		MAT(e)->uz = 1.0f;
	}
	Matrix_UpdateRW(MAT(e));
	Entity_UpdateRwFrame(e);
}

static float
CameraDistSqr2D(const CPhoneData *phone)
{
	CVector cam;
	float dx, dy;
	Camera_GetPosition(&cam);
	dx = cam.x - phone->m_vecPos.x;
	dy = cam.y - phone->m_vecPos.y;
	return dx*dx + dy*dy;
}

void
PhoneInfo_Update(CPhoneInfoData *info)
{
	CEntity *player;
	CPlayerInfo *playerInfo;
	bool notInCar;
	CVector playerPos;
	bool phoneRings = false;
	bool scratchTheCabinet;
	int phoneId;

#ifdef FIX_BUGS
	if (Replay_IsPlayingBack())
		return;
#endif
	player = (CEntity*)FindPlayerPed();
	playerInfo = &World_Players[World_PlayerInFocus];

	// Hang up once the messages have been shown
	if (bDisplayingPhoneMessage && (*Timer_GetTimeInMilliseconds()) > PhoneEnableControlsTimer) {
		CAnimBlendAssociation *talkAssoc;
		PlayerInfo_MakePlayerSafe(playerInfo, false);
		Camera_SetWideScreenOff();
		pPhoneDisplayingMessages = NULL;
		bDisplayingPhoneMessage = false;
		talkAssoc = RpAnimBlendClumpGetAssociation(ENT(player)->m_rwObject, ANIM_STD_PHONE_TALK);
		if (talkAssoc && talkAssoc->blendAmount > 0.5f) {
			CAnimBlendAssociation *endAssoc = AnimManager_BlendAnimation(ENT(player)->m_rwObject, ASSOCGRP_STD, ANIM_STD_PHONE_OUT, 8.0f);
			endAssoc->flags &= ~ASSOC_DELETEFADEDOUT;
			AnimAssociation_SetFinishCallback(endAssoc, PhonePutDownCB, player);
		} else {
			Pad_SetEnablePlayerControls(Pad_GetPad(0), PLAYERCONTROL_PHONE);
			if (PED(player)->m_nPedState == PED_MAKE_CALL)
				Ped_SetPedState(player, PED_IDLE);
		}
	}

	if (FindPlayerVehicle()) {
		const CMatrix *m = MAT((CEntity*)FindPlayerVehicle());
		notInCar = false;
		playerPos.x = m->px; playerPos.y = m->py; playerPos.z = m->pz;
	} else {
		notInCar = true;
		playerPos.x = MAT(player)->px; playerPos.y = MAT(player)->py; playerPos.z = MAT(player)->pz;
	}

	for(phoneId = 0; phoneId < info->m_nScriptPhonesMax; phoneId++) {
		CPhoneData *phone = (CPhoneData*)&info->m_aPhones[phoneId];
		if (phone->m_visibleToCam) {
			switch (phone->m_nState) {
				case PHONE_STATE_ONETIME_MESSAGE_SET:
				case PHONE_STATE_REPEATED_MESSAGE_SET:
				case PHONE_STATE_REPEATED_MESSAGE_SHOWN_ONCE:
					if (bPickingUpPhone) {
						scratchTheCabinet = false;
						phoneRings = false;
					} else {
						scratchTheCabinet = ((*Timer_GetTimeInMilliseconds()) / 1880) % 2 == 1;
						phoneRings = (Timer_GetPreviousTimeInMilliseconds() / 1880) % 2 == 1;
					}
					ShakeCabinet(phone, scratchTheCabinet, phoneRings);

					// Pick up when the player walks up to the phone facing it
					if (notInCar && !bPickingUpPhone && Ped_IsPedInControl(player)) {
						float dx = playerPos.x - phone->m_vecPos.x;
						float dy = playerPos.y - phone->m_vecPos.y;
						// Delegate the checks that the player is close to the C implementation
						if (Phone_PlayerIsClose(dx, dy)) {
							const CMatrix *pm = MAT(phone->m_pEntity);
							if (Phone_PlayerFacesPhone(dx, dy, pm->fx, pm->fy, sqrtf(dx*dx + dy*dy))) {
								float ox = playerPos.x - pm->px;
								float oy = playerPos.y - pm->py;
								float angleToFace = General_GetATanOfXY(ox, oy) + HALFPI;
								CAnimBlendAssociation *phonePickAssoc;
								if (angleToFace > TWOPI)
									angleToFace = angleToFace - TWOPI;
								PED(player)->m_fRotationCur = angleToFace;
								PED(player)->m_fRotationDest = angleToFace;
								Placeable_SetHeading(Entity_GetPlaceable(player), angleToFace);
								Ped_SetPedState(player, PED_MAKE_CALL);
								Pad_SetDisablePlayerControls(Pad_GetPad(0), PLAYERCONTROL_PHONE);
								Camera_SetWideScreenOn();
								PlayerInfo_MakePlayerSafe(playerInfo, true);
								phonePickAssoc = AnimManager_BlendAnimation(ENT(player)->m_rwObject, ASSOCGRP_STD, ANIM_STD_PHONE_IN, 4.0f);
								AnimAssociation_SetFinishCallback(phonePickAssoc, PhonePickUpCB, phone);
								bPickingUpPhone = true;
								pCallBackPed = player;
							}
						}
					}
					break;
				case PHONE_STATE_REPEATED_MESSAGE_STARTED:
					if ((*Timer_GetTimeInMilliseconds()) - phone->m_repeatedMessagePickupStart > 60000)
						phone->m_nState = PHONE_STATE_REPEATED_MESSAGE_SHOWN_ONCE;
					break;
				case PHONE_STATE_9:
					scratchTheCabinet = ((*Timer_GetTimeInMilliseconds()) / 1880) % 2 == 1;
					phoneRings = (Timer_GetPreviousTimeInMilliseconds() / 1880) % 2 == 1;
					ShakeCabinet(phone, scratchTheCabinet, phoneRings);
					break;
				default:
					break;
			}
			if (CameraDistSqr2D(phone) > sq(100.0f))
				phone->m_visibleToCam = false;
		} else if (!(((*Timer_GetFrameCounter()) + ENT(phone->m_pEntity)->m_randomSeed) % 16)) {
			if (CameraDistSqr2D(phone) < sq(60.0f))
				phone->m_visibleToCam = true;
		}
	}
}

int
PhoneInfo_FindNearestFreePhone(CPhoneInfoData *info, CVector *pos)
{
	// Delegate to the C implementation
	return Phone_FindNearestFreePhone(info, pos->x, pos->y);
}

bool
PhoneInfo_PhoneAtThisPosition(CPhoneInfoData *info, float x, float y)
{
	// Delegate to the C implementation
	return Phone_PhoneAtThisPosition(info, x, y);
}

bool
PhoneInfo_HasMessageBeenDisplayed(CPhoneInfoData *info, int phoneId)
{
	// Delegate to the C implementation
	return Phone_HasMessageBeenDisplayed(info, phoneId, bDisplayingPhoneMessage);
}

bool
PhoneInfo_IsMessageBeingDisplayed(CPhoneInfoData *info, int phoneId)
{
	return pPhoneDisplayingMessages == (CPhoneData*)&info->m_aPhones[phoneId];
}

void
PhoneInfo_Load(CPhoneInfoData *info, uint8 *buf, uint32 size)
{
	int i;
INITSAVEBUF
	ReadSaveBuf(&info->m_nMax, &buf, sizeof(info->m_nMax));
	ReadSaveBuf(&info->m_nScriptPhonesMax, &buf, sizeof(info->m_nScriptPhonesMax));
	for (i = 0; i < NUMPHONES; i++) {
		CPhoneData *phone = (CPhoneData*)&info->m_aPhones[i];
#ifdef COMPATIBLE_SAVES
		int32 tmp;
		ReadSaveBuf(&phone->m_vecPos, &buf, sizeof(phone->m_vecPos));
		SkipSaveBuf(&buf, 6 * 4);
		ReadSaveBuf(&phone->m_repeatedMessagePickupStart, &buf, sizeof(phone->m_repeatedMessagePickupStart));
		ReadSaveBuf(&tmp, &buf, sizeof(tmp));
		// It's saved as building pool index in save file, convert it to true entity
		phone->m_pEntity = tmp != 0 ? (CEntity*)CPool_GetSlot(Pools_GetBuildingPool(), tmp - 1) : NULL;
		ReadSaveBuf(&phone->m_nState, &buf, sizeof(phone->m_nState));
		ReadSaveBuf(&phone->m_visibleToCam, &buf, sizeof(phone->m_visibleToCam));
		SkipSaveBuf(&buf, 3);
#else
		// Record assignment, as the C++ code did
		*phone = *(CPhoneData*)buf;
		SkipSaveBuf(&buf, sizeof(*phone));
		// It's saved as building pool index in save file, convert it to true entity
		if (phone->m_pEntity)
			phone->m_pEntity = (CEntity*)CPool_GetSlot(Pools_GetBuildingPool(), (uintptr)phone->m_pEntity - 1);
#endif
	}
VALIDATESAVEBUF(size)
}

void
PhoneInfo_SetPhoneMessage(CPhoneInfoData *info, int phoneId, wchar *msg1, wchar *msg2, wchar *msg3, wchar *msg4, wchar *msg5, wchar *msg6, bool repeatedly)
{
	// Delegate to the C implementation
	uint16_t *msgs[6] = {msg1, msg2, msg3, msg4, msg5, msg6};
	Phone_SetMessage(info, phoneId, msgs, repeatedly ? PHONE_STATE_REPEATED_MESSAGE_SET : PHONE_STATE_ONETIME_MESSAGE_SET);
}

int
PhoneInfo_GrabPhone(CPhoneInfoData *info, float xPos, float yPos)
{
	// Delegate to the C implementation
	return Phone_GrabPhone(info, xPos, yPos);
}

void
PhoneInfo_Initialise(CPhoneInfoData *info)
{
	CBuildingPool *pool = Pools_GetBuildingPool();
	int i;
	pCallBackPed = NULL;
	bDisplayingPhoneMessage = false;
	bPickingUpPhone = false;
	pPhoneDisplayingMessages = NULL;
	info->m_nMax = 0;
	info->m_nScriptPhonesMax = 0;
	// Register every phone booth building
	for (i = CPool_GetSize(pool) - 1; i >= 0; i--) {
		CEntity *building = (CEntity*)CPool_GetSlot(pool, i);
		if (building) {
			if (ENT(building)->m_modelIndex == MI_PHONEBOOTH1) {
				CPhoneData *maxPhone;
				assert(info->m_nMax < NUMPHONES && "NUMPHONES should be increased");
				maxPhone = (CPhoneData*)&info->m_aPhones[info->m_nMax];
				maxPhone->m_nState = PHONE_STATE_FREE;
				maxPhone->m_vecPos.x = MAT(building)->px;
				maxPhone->m_vecPos.y = MAT(building)->py;
				maxPhone->m_vecPos.z = MAT(building)->pz;
				maxPhone->m_pEntity = building;
				info->m_nMax++;
			}
		}
	}
}

void
PhoneInfo_Save(CPhoneInfoData *info, uint8 *buf, uint32 *size)
{
	int phoneId;
	*size = PHONEINFO_SAVE_SIZE;
INITSAVEBUF
	WriteSaveBuf(&buf, &info->m_nMax, sizeof(info->m_nMax));
	WriteSaveBuf(&buf, &info->m_nScriptPhonesMax, sizeof(info->m_nScriptPhonesMax));
	for(phoneId = 0; phoneId < NUMPHONES; phoneId++) {
		CPhoneData *src = (CPhoneData*)&info->m_aPhones[phoneId];
#ifdef COMPATIBLE_SAVES
		// Convert entity pointer to building pool index while saving
		int32 tmp = src->m_pEntity ? CPool_GetJustIndex_NoFreeAssert(Pools_GetBuildingPool(), src->m_pEntity) + 1 : 0;
		WriteSaveBuf(&buf, &src->m_vecPos, sizeof(src->m_vecPos));
		ZeroSaveBuf(&buf, 6 * 4);
		WriteSaveBuf(&buf, &src->m_repeatedMessagePickupStart, sizeof(src->m_repeatedMessagePickupStart));
		WriteSaveBuf(&buf, &tmp, sizeof(tmp));
		WriteSaveBuf(&buf, &src->m_nState, sizeof(src->m_nState));
		WriteSaveBuf(&buf, &src->m_visibleToCam, sizeof(src->m_visibleToCam));
		ZeroSaveBuf(&buf, 3);
#else
		// Record assignment, as the C++ code did
		CPhoneData *phone = (CPhoneData*)buf;
		*phone = *src;
		SkipSaveBuf(&buf, sizeof(*src));

		// Convert entity pointer to building pool index while saving
		if (phone->m_pEntity)
			phone->m_pEntity = (CEntity*)(uintptr)(CPool_GetJustIndex_NoFreeAssert(Pools_GetBuildingPool(), phone->m_pEntity) + 1);
#endif
	}
VALIDATESAVEBUF(*size)
}

void
PhoneInfo_Shutdown(CPhoneInfoData *info)
{
	info->m_nMax = 0;
	info->m_nScriptPhonesMax = 0;
}

void
PhonePutDownCB(CAnimBlendAssociation *assoc, void *arg)
{
	CEntity *ped = (CEntity*)arg;
	assoc->flags |= ASSOC_DELETEFADEDOUT;
	assoc->blendDelta = -1000.0f;
	Pad_SetEnablePlayerControls(Pad_GetPad(0), PLAYERCONTROL_PHONE);

	if (assoc->blendAmount > 0.5f)
		PED(ped)->bUpdateAnimHeading = true;

	if (PED(ped)->m_nPedState == PED_MAKE_CALL)
		Ped_SetPedState(ped, PED_IDLE);
}

void
PhonePickUpCB(CAnimBlendAssociation *assoc, void *arg)
{
	CPhoneData *phone = (CPhoneData*)arg;
	int messagesDisplayTime = 0;
	int i;
	CEntity *ped;

	// Show the messages one after the other
	for(i = 0; i < 6; i++) {
		wchar *msg = phone->m_apMessages[i];
		if (msg) {
			Messages_AddMessage(msg, 3000, 0);
			messagesDisplayTime += 3000;
		}
	}

	bPickingUpPhone = false;
	bDisplayingPhoneMessage = true;
	pPhoneDisplayingMessages = phone;
	PhoneEnableControlsTimer = (*Timer_GetTimeInMilliseconds()) + messagesDisplayTime;

	if (phone->m_nState == PHONE_STATE_ONETIME_MESSAGE_SET) {
		phone->m_nState = PHONE_STATE_ONETIME_MESSAGE_STARTED;
	} else {
		phone->m_nState = PHONE_STATE_REPEATED_MESSAGE_STARTED;
		phone->m_repeatedMessagePickupStart = (*Timer_GetTimeInMilliseconds());
	}

	ped = pCallBackPed;
	PED(ped)->m_nMoveState = PEDMOVE_STILL;
	AnimManager_BlendAnimation(ENT(ped)->m_rwObject, ASSOCGRP_STD, ANIM_STD_IDLE, 8.0f);

	if (assoc->blendAmount > 0.5f && ped)
		AnimManager_BlendAnimation(ENT(ped)->m_rwObject, ASSOCGRP_STD, ANIM_STD_PHONE_TALK, 8.0f);

	pCallBackPed = NULL;
}
//- rouz edit (Claude)
