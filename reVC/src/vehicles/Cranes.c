//+ rouz edit (Claude)
// The cranes, the crusher and the military crane, in C
#include "common.h"

#include "Cranes.h"
#include "CraneLogic.h"

#include "Camera.h"
#include "DMAudio.h"
#include "Garages.h"
#include "General.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "ModelIndices.h"
#include "ModelRegistry.h"
#include "BaseModelInfo.h"
#include "Replay.h"
#include "Object.h"
#include "WorldLogic.h"
#include "World.h"
#include "SaveBuf.h"
#include "Pools.h" // rouz edit (ChatGPT)
#include "VehicleLogic.h"
#include "PlayerInfo.h"
#include "PlayerPed.h"
#include "Timer.h"
#include "MatrixMath.h"
#include "VectorMath.h"
#include "ColModel.h"

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)

#define MAX_DISTANCE_TO_FIND_CRANE (10.0f)
#define CRANE_UPDATE_RADIUS (300.0f)
#define CRANE_MOVEMENT_PROCESSING_RADIUS (150.0f)
#define CRUSHER_Z (-0.951f)
#define MILITARY_Z (10.7862f)
#define DISTANCE_FROM_PLAYER_TO_REMOVE_VEHICLE (5.0f)
#define DISTANCE_FROM_HOOK_TO_VEHICLE_TO_COLLECT (0.5f)
#define CAR_REWARD_MILITARY_CRANE (1500)
#define CAR_MOVING_SPEED_THRESHOLD (0.01f)
#define CRANE_SLOWDOWN_MULTIPLIER (0.3f)

#define OSCILLATION_SPEED (0.002f)
#define CAR_ROTATION_SPEED (0.0035f)
#define CRANE_MOVEMENT_SPEED (0.001f)
#define HOOK_ANGLE_MOVEMENT_SPEED (0.004f)
#define HOOK_OFFSET_MOVEMENT_SPEED (0.1f)
#define HOOK_HEIGHT_MOVEMENT_SPEED (0.06f)

#define MESSAGE_SHOW_DURATION (4000)

#define MAX_DISTANCE (99999.9f)
#define MIN_VALID_POSITION (-10000.0f)
#define DEFAULT_OFFSET (20.0f)

#ifdef COMPATIBLE_SAVES
#define CRANES_SAVE_SIZE 0x3E0
#else
#define CRANES_SAVE_SIZE sizeof(Cranes_aCranes)
#endif

uint32 TimerForCamInterpolation;

uint32 Cranes_CarsCollectedMilitaryCrane;
int32 Cranes_NumCranes;
CCraneData Cranes_aCranes[NUM_CRANES];

// The collision model of an entity's model
static CColModel *
GetColModel(void *e)
{
	return (CColModel*)((CBaseModelInfoData*)ModelRegistry_Get(ENT(e)->m_modelIndex))->m_colModel;
}

static bool
IsCraneModel(int mi)
{
	return MODELID_CRANE_1 == mi ||
		MODELID_CRANE_2 == mi ||
		MODELID_CRANE_3 == mi ||
		MODELID_CRANE_4 == mi ||
		MODELID_CRANE_5 == mi ||
		MODELID_CRANE_6 == mi;
}

// The 2D distance from a point to a crane, as (CVector2D(X, Y) - position).Magnitude()
static float
DistanceToCrane(float X, float Y, CCraneData *crane)
{
	float dx = X - MAT(crane->m_pCraneEntity)->px;
	float dy = Y - MAT(crane->m_pCraneEntity)->py;
	return Sqrt(dx*dx + dy*dy);
}

static CVector
Cross(CVector a, CVector b)
{
	VectorMath3 va = { a.x, a.y, a.z }, vb = { b.x, b.y, b.z };
	VectorMath3 r = VectorMath_Cross(va, vb);
	CVector out = { r.x, r.y, r.z };
	return out;
}

static CVector
Normalised(float x, float y, float z)
{
	VectorMath3 v = { x, y, z };
	VectorMath_Normalise(&v);
	CVector out = { v.x, v.y, v.z };
	return out;
}

void Cranes_InitCranes(void)
{
	Cranes_CarsCollectedMilitaryCrane = 0;
	Cranes_NumCranes = 0;
	for (int i = 0; i < NUMSECTORS_X; i++) {
		for (int j = 0; j < NUMSECTORS_Y; j++) {
			for (CPtrNode* pNode = World_GetSector(i, j)->m_lists[ENTITYLIST_BUILDINGS].first; pNode; pNode = pNode->next) {
				CEntity* pEntity = (CEntity*)pNode->item;
				if (IsCraneModel(ENT(pEntity)->m_modelIndex))
					Cranes_AddThisOneCrane(pEntity);
			}
		}
	}
	for (CPtrNode* pNode = World_ms_bigBuildingsList[LEVEL_MAINLAND].first; pNode; pNode = pNode->next) {
		CEntity* pEntity = (CEntity*)pNode->item;
		if (IsCraneModel(ENT(pEntity)->m_modelIndex))
			Cranes_AddThisOneCrane(pEntity);
	}
}

void Cranes_AddThisOneCrane(CEntity* pEntity)
{
	MatrixMath_ResetOrientation(MAT(pEntity)->f);
	if (Cranes_NumCranes >= NUM_CRANES)
		return;
	CCraneData* pCrane = &Cranes_aCranes[Cranes_NumCranes];
	memset(pCrane, 0, sizeof(*pCrane));
	pCrane->m_pCraneEntity = (CBuilding*)pEntity;
	pCrane->m_nCraneStatus = CRANE_STATUS_NONE;
	pCrane->m_fHookAngle = Cranes_NumCranes; // lol wtf
	// Delegate the angle wrapping to the C implementation
	pCrane->m_fHookAngle = General_ReduceAbove(pCrane->m_fHookAngle, TWOPI, TWOPI);
	pCrane->m_fHookOffset = DEFAULT_OFFSET;
	pCrane->m_fHookHeight = DEFAULT_OFFSET;
	pCrane->m_nTimeForNextCheck = 0;
	pCrane->m_nCraneState = CRANE_IDLE;
	pCrane->m_bWasMilitaryCrane = false;
	pCrane->m_bIsTop = (MODELID_CRANE_1 != ENT(pEntity)->m_modelIndex);
	pCrane->m_pHook = nil;
	Cranes_NumCranes++;
}

void Cranes_ActivateCrane(float fInfX, float fSupX, float fInfY, float fSupY, float fDropOffX, float fDropOffY, float fDropOffZ, float fHeading, bool bIsCrusher, bool bIsMilitary, float fPosX, float fPosY)
{
	float fMinDistance = MAX_DISTANCE;
	float X = fPosX, Y = fPosY;
	if (X <= MIN_VALID_POSITION || Y <= MIN_VALID_POSITION) {
		X = fDropOffX;
		Y = fDropOffY;
	}
	int index = 0;
	for (int i = 0; i < Cranes_NumCranes; i++) {
		float distance = DistanceToCrane(X, Y, &Cranes_aCranes[i]);
		if (distance < fMinDistance && distance < MAX_DISTANCE_TO_FIND_CRANE) {
			fMinDistance = distance;
			index = i;
		}
	}
#ifdef FIX_BUGS // classic
	if (fMinDistance == MAX_DISTANCE)
		return;
#endif
	CCraneData* pCrane = &Cranes_aCranes[index];
	pCrane->m_fPickupX1 = fInfX;
	pCrane->m_fPickupX2 = fSupX;
	pCrane->m_fPickupY1 = fInfY;
	pCrane->m_fPickupY2 = fSupY;
	pCrane->m_vecDropoffTarget.x = fDropOffX;
	pCrane->m_vecDropoffTarget.y = fDropOffY;
	pCrane->m_vecDropoffTarget.z = fDropOffZ;
	pCrane->m_nCraneStatus = CRANE_STATUS_ACTIVATED;
	pCrane->m_pVehiclePickedUp = nil;
	pCrane->m_nVehiclesCollected = 0;
	pCrane->m_fDropoffHeading = fHeading;
	pCrane->m_bIsCrusher = bIsCrusher;
	pCrane->m_bIsMilitaryCrane = bIsMilitary;
	bool military = true;
	if (!bIsMilitary && !pCrane->m_bWasMilitaryCrane)
		military = false;
	pCrane->m_bWasMilitaryCrane = military;
	pCrane->m_nTimeForNextCheck = 0;
	pCrane->m_nCraneState = CRANE_IDLE;
	float Z;
	if (bIsCrusher)
		Z = CRUSHER_Z;
	else if (bIsMilitary)
		Z = MILITARY_Z;
	else
		Z = World_FindGroundZForCoord((fInfX + fSupX) / 2, (fInfY + fSupY) / 2);
	Crane_FindParametersForTarget(pCrane, (fInfX + fSupX) / 2, (fInfY + fSupY) / 2, Z, &pCrane->m_fPickupAngle, &pCrane->m_fPickupDistance, &pCrane->m_fPickupHeight);
	Crane_FindParametersForTarget(pCrane, fDropOffX, fDropOffY, fDropOffZ, &pCrane->m_fDropoffAngle, &pCrane->m_fDropoffDistance, &pCrane->m_fDropoffHeight);
}

void Cranes_DeActivateCrane(float X, float Y)
{
	float fMinDistance = MAX_DISTANCE;
	int index = 0;
	for (int i = 0; i < Cranes_NumCranes; i++) {
		float distance = DistanceToCrane(X, Y, &Cranes_aCranes[i]);
		if (distance < fMinDistance && distance < MAX_DISTANCE_TO_FIND_CRANE) {
			fMinDistance = distance;
			index = i;
		}
	}
#ifdef FIX_BUGS // classic
	if (fMinDistance == MAX_DISTANCE)
		return;
#endif
	Cranes_aCranes[index].m_nCraneStatus = CRANE_STATUS_DEACTIVATED;
	Cranes_aCranes[index].m_nCraneState = CRANE_IDLE;
}

bool Cranes_IsThisCarPickedUp(float X, float Y, CVehicle* pVehicle)
{
	bool result = false;
	for (int i = 0; i < Cranes_NumCranes; i++) {
		float distance = DistanceToCrane(X, Y, &Cranes_aCranes[i]);
		if (distance < MAX_DISTANCE_TO_FIND_CRANE && Cranes_aCranes[i].m_pVehiclePickedUp == pVehicle) {
			if (Cranes_aCranes[i].m_nCraneState == CRANE_LIFTING_TARGET || Cranes_aCranes[i].m_nCraneState == CRANE_ROTATING_TARGET)
				result = true;
		}
	}
	return result;
}

void Cranes_UpdateCranes(void)
{
	for (int i = 0; i < Cranes_NumCranes; i++) {
		CVector cam;
		Camera_GetPosition(&cam);
		CMatrix *m = MAT(Cranes_aCranes[i].m_pCraneEntity);
		if (Cranes_aCranes[i].m_bIsTop || Cranes_aCranes[i].m_bIsCrusher ||
			(cam.x + CRANE_UPDATE_RADIUS > m->px &&
				cam.x - CRANE_UPDATE_RADIUS < m->px &&
				cam.y + CRANE_UPDATE_RADIUS > m->py &&
				cam.y + CRANE_UPDATE_RADIUS < m->py))
			Crane_Update(&Cranes_aCranes[i]);
	}
}

static float GetHeightToPickup(CCraneData *c) { return 4.0f + c->m_fPickupHeight + (c->m_bIsCrusher ? 4.5f : 0.0f); }
static float GetHeightToDropoff(CCraneData *c) { return c->m_bIsCrusher ? (2.0f + c->m_fDropoffHeight + 3.0f) : (2.0f + c->m_fDropoffHeight); }
static float GetHeightToPickupHeight(CCraneData *c) { return c->m_fPickupHeight + (c->m_bIsCrusher ? 7.0f : 4.0f); }
static float GetHeightToDropoffHeight(CCraneData *c) { return c->m_fDropoffHeight + (c->m_bIsCrusher ? 7.0f : 2.0f); }

static bool
GoTowardsTarget(CCraneData *c, float fAngleToTarget, float fDistanceToTarget, float fTargetHeight, float fSpeedMultiplier)
{
	// Delegate to the C implementation
	return Crane_GoTowardsTarget(c, fAngleToTarget, fDistanceToTarget, fTargetHeight, fSpeedMultiplier, (*Timer_GetTimeStep()));
}

static bool
GoTowardsHeightTarget(CCraneData *c, float fTargetHeight, float fSpeedMultiplier)
{
	// Delegate to the C implementation
	return Crane_GoTowardsHeightTarget(c, fTargetHeight, fSpeedMultiplier, (*Timer_GetTimeStep()));
}

// The car that went too far, moved, was taken or is being entered by the player is let go
static bool
LostTarget(CCraneData *c)
{
	CVehicle *v = c->m_pVehiclePickedUp;
	CMatrix *m = MAT(v);
	CPhysicalData *ph = PHYS(v);
	CPlayerPed *player = FindPlayerPed();
	return m->px < c->m_fPickupX1 ||
		m->px > c->m_fPickupX2 ||
		m->py < c->m_fPickupY1 ||
		m->py > c->m_fPickupY2 ||
		VEH(v)->pDriver ||
		VehicleLogic_AnySpeedAbove(ph->m_vecMoveSpeed.x, ph->m_vecMoveSpeed.y, ph->m_vecMoveSpeed.z, CAR_MOVING_SPEED_THRESHOLD) ||
		(PED(player)->m_nPedState == PED_ENTER_CAR
#ifdef FIX_BUGS
		|| PED(FindPlayerPed())->m_nPedState == PED_CARJACK
#endif
		) && PED(FindPlayerPed())->m_pSeekTarget == (CEntity*)v;
}

void Crane_Update(CCraneData *c)
{
	if (Replay_IsPlayingBack()) // rouz edit (ChatGPT)
		return;
	CVector gameCam;
	Camera_GetGameCamPosition(&gameCam);
	if (((c->m_nCraneStatus == CRANE_STATUS_ACTIVATED || c->m_nCraneStatus == CRANE_STATUS_DEACTIVATED) &&
		VehicleLogic_WithinSquare(gameCam.x, gameCam.y, MAT(c->m_pCraneEntity)->px, MAT(c->m_pCraneEntity)->py, CRANE_MOVEMENT_PROCESSING_RADIUS)) ||
		c->m_nCraneState != CRANE_IDLE) {
		switch (c->m_nCraneState) {
		case CRANE_IDLE:
			if (GoTowardsTarget(c, c->m_fPickupAngle, c->m_fPickupDistance, GetHeightToPickup(c), 1.0f) &&
				(*Timer_GetTimeInMilliseconds()) > c->m_nTimeForNextCheck) {
				World_AdvanceCurrentScanCode();
#ifdef FIX_BUGS
				// Delegate the range of sectors to the C implementation
				int32_t xstart, ystart, xend, yend;
				World_SectorRange(c->m_fPickupX1, c->m_fPickupY1, c->m_fPickupX2, c->m_fPickupY2, &xstart, &ystart, &xend, &yend);
#else
				int xstart = World_GetSectorIndexX(c->m_fPickupX1);
				int xend = World_GetSectorIndexX(c->m_fPickupX2);
				int ystart = World_GetSectorIndexY(c->m_fPickupY1);
				int yend = World_GetSectorIndexY(c->m_fPickupY1);
#endif
				assert(xstart <= xend);
				assert(ystart <= yend);
				for (int i = xstart; i <= xend; i++) {
					for (int j = ystart; j <= yend; j++) {
						Crane_FindCarInSectorList(c, &World_GetSector(i, j)->m_lists[ENTITYLIST_VEHICLES]);
						Crane_FindCarInSectorList(c, &World_GetSector(i, j)->m_lists[ENTITYLIST_VEHICLES_OVERLAP]);
					}
				}
			}
			break;
		case CRANE_GOING_TOWARDS_TARGET:
			if (c->m_pVehiclePickedUp){
				if (LostTarget(c)) {
					c->m_pVehiclePickedUp = nil;
					c->m_nCraneState = CRANE_IDLE;
				}
				else {
					CVehicle *v = c->m_pVehiclePickedUp;
					float fAngle, fOffset, fHeight;
					Crane_FindParametersForTarget(c,
						MAT(v)->px,
						MAT(v)->py,
						MAT(v)->pz + GetColModel(v)->boundingBox.max.z,
						&fAngle, &fOffset, &fHeight);
					if (GoTowardsTarget(c, fAngle, fOffset, fHeight, 1.0f)) {
						CVector distance = { MAT(v)->px - c->m_vecHookCurPos.x, MAT(v)->py - c->m_vecHookCurPos.y, MAT(v)->pz - c->m_vecHookCurPos.z };
						distance.z += GetColModel(v)->boundingBox.max.z;
						if (distance.x*distance.x + distance.y*distance.y + distance.z*distance.z < SQR(DISTANCE_FROM_HOOK_TO_VEHICLE_TO_COLLECT)) {
							c->m_nCraneState = CRANE_GOING_TOWARDS_TARGET_ONLY_HEIGHT;
							c->m_vecHookVelocity.x *= 0.4f;
							c->m_vecHookVelocity.y *= 0.4f;
							VEH(v)->bLightsOn = false;
							ENT(v)->bUsesCollision = false;
							if (c->m_bIsCrusher)
								ENT(v)->bCollisionProof = true;
						}
					}
				}
			}
			else
				c->m_nCraneState = CRANE_IDLE;
			break;
		case CRANE_LIFTING_TARGET:
			Crane_RotateCarriedCarProperly(c);
			if (GoTowardsTarget(c, c->m_fDropoffAngle, c->m_fDropoffDistance, GetHeightToDropoff(c), CRANE_SLOWDOWN_MULTIPLIER))
				c->m_nCraneState = CRANE_ROTATING_TARGET;
			if (!c->m_pVehiclePickedUp || VEH(c->m_pVehiclePickedUp)->pDriver) {
				c->m_pVehiclePickedUp = nil;
				c->m_nCraneState = CRANE_IDLE;
			}
			break;
		case CRANE_GOING_TOWARDS_TARGET_ONLY_HEIGHT:
			Crane_RotateCarriedCarProperly(c);
			if (GoTowardsHeightTarget(c, GetHeightToPickupHeight(c), CRANE_SLOWDOWN_MULTIPLIER))
				c->m_nCraneState = CRANE_LIFTING_TARGET;
			TimerForCamInterpolation = (*Timer_GetTimeInMilliseconds());
			if (!c->m_pVehiclePickedUp || VEH(c->m_pVehiclePickedUp)->pDriver) {
				c->m_pVehiclePickedUp = nil;
				c->m_nCraneState = CRANE_IDLE;
			}
			break;
		case CRANE_ROTATING_TARGET:
		{
			bool bRotateFinished = Crane_RotateCarriedCarProperly(c);
			bool bMovementFinished = GoTowardsTarget(c, c->m_fDropoffAngle, c->m_fDropoffDistance, c->m_fDropoffHeight, 0.3f);
			if (bMovementFinished && bRotateFinished) {
				float fDistanceFromPlayer = 0.0f;
				if (c->m_pVehiclePickedUp) {
					CVector player;
					PlayerInfo_GetPlayerCoors(&player);
					float dx = player.x - MAT(c->m_pVehiclePickedUp)->px;
					float dy = player.y - MAT(c->m_pVehiclePickedUp)->py;
					fDistanceFromPlayer = Sqrt(dx*dx + dy*dy);
				}
				if (fDistanceFromPlayer > DISTANCE_FROM_PLAYER_TO_REMOVE_VEHICLE || !c->m_bWasMilitaryCrane) {
					c->m_nCraneState = CRANE_DROPPING_TARGET;
					if (c->m_pVehiclePickedUp) {
						CVehicle *v = c->m_pVehiclePickedUp;
						ENT(v)->bUsesCollision = true;
						PHYS(v)->m_nStaticFrames = 0;
						++c->m_nVehiclesCollected;
						if (c->m_bIsMilitaryCrane) {
							Cranes_RegisterCarForMilitaryCrane(ENT(v)->m_modelIndex);
							if (!Cranes_HaveAllCarsBeenCollectedByMilitaryCrane()) {
								World_Players[World_PlayerInFocus].m_nMoney += CAR_REWARD_MILITARY_CRANE;
								Garages_TriggerMessage("GA_10", CAR_REWARD_MILITARY_CRANE, MESSAGE_SHOW_DURATION, -1);
							}
							World_Remove((CEntity*)v);

							// Destroy the crane vehicle and release its pool slot
							Entity_DestructEntity((CEntity*)v);
							CPool_Delete(Pools_GetVehiclePool(), v);
						}
					}
					c->m_pVehiclePickedUp = nil;
				}
			}
			break;
		}
		case CRANE_DROPPING_TARGET:
			if (GoTowardsTarget(c, c->m_fDropoffAngle, c->m_fDropoffDistance, GetHeightToDropoffHeight(c), CRANE_SLOWDOWN_MULTIPLIER)) {
				c->m_nCraneState = CRANE_IDLE;
				c->m_nTimeForNextCheck = (*Timer_GetTimeInMilliseconds()) + 10000;
			}
			break;
		default:
			break;
		}
		CVector vecHook;
		Crane_CalcHookCoordinates(c, &vecHook.x, &vecHook.y, &vecHook.z);
		c->m_vecHookVelocity.x += (vecHook.x - c->m_vecHookCurPos.x) * (*Timer_GetTimeStep()) * CRANE_MOVEMENT_SPEED;
		c->m_vecHookVelocity.y += (vecHook.y - c->m_vecHookCurPos.y) * (*Timer_GetTimeStep()) * CRANE_MOVEMENT_SPEED;
		float damping = Pow(0.98f, (*Timer_GetTimeStep()));
		c->m_vecHookVelocity.x *= damping;
		c->m_vecHookVelocity.y *= damping;
		c->m_vecHookCurPos.x += c->m_vecHookVelocity.x * (*Timer_GetTimeStep());
		c->m_vecHookCurPos.y += c->m_vecHookVelocity.y * (*Timer_GetTimeStep());
		c->m_vecHookCurPos.z = vecHook.z;
		switch (c->m_nCraneState) {
		case CRANE_LIFTING_TARGET:
		case CRANE_GOING_TOWARDS_TARGET_ONLY_HEIGHT:
		case CRANE_ROTATING_TARGET:
			if (c->m_pVehiclePickedUp) {
				CVehicle *v = c->m_pVehiclePickedUp;
				CMatrix *m = MAT(v);
				m->px = c->m_vecHookCurPos.x;
				m->py = c->m_vecHookCurPos.y;
				m->pz = c->m_vecHookCurPos.z - GetColModel(v)->boundingBox.max.z;
				PHYS(v)->m_vecMoveSpeed.x = 0.0f;
				PHYS(v)->m_vecMoveSpeed.y = 0.0f;
				PHYS(v)->m_vecMoveSpeed.z = 0.0f;
				CVector up = Normalised(vecHook.x - c->m_vecHookCurPos.x, vecHook.y - c->m_vecHookCurPos.y, 20.0f);
				CVector fwd = { m->fx, m->fy, m->fz };
				CVector right = Cross(fwd, up);
				m->rx = right.x; m->ry = right.y; m->rz = right.z;
				fwd = Cross(up, right);
				m->fx = fwd.x; m->fy = fwd.y; m->fz = fwd.z;
				m->ux = up.x; m->uy = up.y; m->uz = up.z;
			}
			break;
		default:
			break;
		}
	}
	else {
		int16 rnd = (ENT(c->m_pCraneEntity)->m_randomSeed + ((*Timer_GetTimeInMilliseconds()) >> 11)) & 0xF;
		// 16 options, lasting 2048 ms each
		// a bit awkward: why there are 4 periods for -= and 6 for +=? is it a bug?
		if (rnd < 4) {
			c->m_fHookAngle -= OSCILLATION_SPEED * (*Timer_GetTimeStep());
			if (c->m_fHookAngle < 0.0f)
				c->m_fHookAngle += TWOPI;
		}
		else if (rnd > 5 && rnd < 12) {
			c->m_fHookAngle += OSCILLATION_SPEED * (*Timer_GetTimeStep());
			if (c->m_fHookAngle > TWOPI)
				c->m_fHookAngle -= TWOPI;
		}
		Crane_CalcHookCoordinates(c, &c->m_vecHookCurPos.x, &c->m_vecHookCurPos.y, &c->m_vecHookCurPos.z);
		c->m_vecHookVelocity.x = c->m_vecHookVelocity.y = 0.0f;
	}
	float fCos = Cos(c->m_fHookAngle);
	float fSin = Sin(c->m_fHookAngle);
	CMatrix *cm = MAT(c->m_pCraneEntity);
	cm->rx = fCos;
	cm->fy = fCos;
	cm->ry = fSin;
	cm->fx = -fSin;
	Matrix_UpdateRW(cm);
	Entity_UpdateRwFrame((CEntity*)c->m_pCraneEntity);
	Crane_SetHookMatrix(c);
}

bool Crane_RotateCarriedCarProperly(CCraneData *c)
{
	if (c->m_fDropoffHeading <= 0.0f)
		return true;
	if (!c->m_pVehiclePickedUp)
		return true;
	float fAngleDelta = c->m_fDropoffHeading - General_GetATanOfXY(MAT(c->m_pVehiclePickedUp)->fx, MAT(c->m_pVehiclePickedUp)->fy);
	// Delegate the angle wrapping to the C implementation
	fAngleDelta = General_RaiseBelow(fAngleDelta, -HALFPI, PI);
	fAngleDelta = General_ReduceAbove(fAngleDelta, HALFPI, PI);
	// Delegate the step of the rotation to the C implementation
	float fRotation;
	if (Crane_RotationStep(fAngleDelta, CAR_ROTATION_SPEED, (*Timer_GetTimeStep()), &fRotation)) // no rotation is actually applied?
		return true;
	MatrixMath_RotateZ(MAT(c->m_pVehiclePickedUp)->f, fRotation);
	return false;
}

void Crane_FindCarInSectorList(CCraneData *c, CPtrList* pList)
{
	CPtrNode* node;
	for (node = pList->first; node; node = node->next) {
		CVehicle* pVehicle = (CVehicle*)node->item;
		CEntityData *e = ENT(pVehicle);
		CVehicleData *v = VEH(pVehicle);
		CPhysicalData *ph = PHYS(pVehicle);
		if (e->m_scanCode == World_GetCurrentScanCode())
			continue;
		e->m_scanCode = World_GetCurrentScanCode();
		if (MAT(pVehicle)->px < c->m_fPickupX1 || MAT(pVehicle)->px > c->m_fPickupX2 ||
			MAT(pVehicle)->py < c->m_fPickupY1 || MAT(pVehicle)->py > c->m_fPickupY2)
			continue;
		if (v->pDriver)
			continue;
		// Delegate the moving check to the C implementation
		if (VehicleLogic_AnySpeedAtLeast(ph->m_vecMoveSpeed.x, ph->m_vecMoveSpeed.y, ph->m_vecMoveSpeed.z, CAR_MOVING_SPEED_THRESHOLD))
			continue;
		if (v->m_vehType != VEHICLE_TYPE_CAR || e->m_status == STATUS_WRECKED || v->m_fHealth < 250.0f)
			continue;
		if (!Crane_DoesPickUpThisCarType(c, e->m_modelIndex) ||
			c->m_bIsMilitaryCrane && Cranes_DoesMilitaryCraneHaveThisOneAlready(e->m_modelIndex)) {
			if (!v->bCraneMessageDone) {
				v->bCraneMessageDone = true;
				if (!c->m_bIsMilitaryCrane)
					Garages_TriggerMessage("CR_1", -1, MESSAGE_SHOW_DURATION, -1); // Crane cannot lift this vehicle.
				else if (Crane_DoesPickUpThisCarType(c, e->m_modelIndex))
					Garages_TriggerMessage("GA_20", -1, MESSAGE_SHOW_DURATION, -1); // We got more of these than we can shift. Sorry man, no deal.
				else
					Garages_TriggerMessage("GA_19", -1, MESSAGE_SHOW_DURATION, -1); // We're not interested in that model.
			}
		}
		else {
			c->m_pVehiclePickedUp = pVehicle;
			Entity_RegisterReference((CEntity*)pVehicle, (CEntity**)&c->m_pVehiclePickedUp);
			c->m_nCraneState = CRANE_GOING_TOWARDS_TARGET;
		}
	}
}

bool Cranes_DoesMilitaryCraneHaveThisOneAlready(uint32 mi)
{
	// Delegate to the C implementation
	return CraneLogic_DoesMilitaryCraneHaveThisOneAlready(Cranes_CarsCollectedMilitaryCrane, mi);
}

void Cranes_RegisterCarForMilitaryCrane(uint32 mi)
{
	// Delegate to the C implementation
	CraneLogic_RegisterCarForMilitaryCrane(&Cranes_CarsCollectedMilitaryCrane, mi);
}

bool Cranes_HaveAllCarsBeenCollectedByMilitaryCrane(void)
{
	// Delegate to the C implementation
	return CraneLogic_HaveAllCarsBeenCollectedByMilitaryCrane(Cranes_CarsCollectedMilitaryCrane);
}

void Crane_FindParametersForTarget(CCraneData *c, float X, float Y, float Z, float* pAngle, float* pDistance, float* pHeight)
{
	*pAngle = General_GetATanOfXY(X - MAT(c->m_pCraneEntity)->px, Y - MAT(c->m_pCraneEntity)->py);
	*pDistance = DistanceToCrane(X, Y, c);
	*pHeight = Z;
}

void Crane_CalcHookCoordinates(CCraneData *c, float* pX, float* pY, float* pZ)
{
	// Delegate the offset of the hook to the C implementation
	float hookDX, hookDY;
	Crane_HookOffset(c->m_fHookAngle, c->m_fHookOffset, &hookDX, &hookDY);
	*pX = hookDX + MAT(c->m_pCraneEntity)->px;
	*pY = hookDY + MAT(c->m_pCraneEntity)->py;
	*pZ = c->m_fHookHeight;
}

void Crane_SetHookMatrix(CCraneData *c)
{
	if (c->m_pHook == nil)
		return;
	CMatrix *m = MAT(c->m_pHook);
	m->px = c->m_vecHookCurPos.x;
	m->py = c->m_vecHookCurPos.y;
	m->pz = c->m_vecHookCurPos.z;
	CVector up = Normalised(c->m_vecHookInitPos.x - c->m_vecHookCurPos.x, c->m_vecHookInitPos.y - c->m_vecHookCurPos.y, 20.0f);
	CVector yAxis = { 0.0f, 1.0f, 0.0f };
	CVector right = Cross(yAxis, up);
	m->rx = right.x; m->ry = right.y; m->rz = right.z;
	CVector fwd = Cross(up, right);
	m->fx = fwd.x; m->fy = fwd.y; m->fz = fwd.z;
	m->ux = up.x; m->uy = up.y; m->uz = up.z;
	Placeable_SetOrientation(Entity_GetPlaceable((CEntity*)c->m_pHook), 0.0f, 0.0f, -HALFPI);
	Matrix_UpdateRW(m);
	Entity_UpdateRwFrame((CEntity*)c->m_pHook);
	World_Remove((CEntity*)c->m_pHook);
	World_Add((CEntity*)c->m_pHook);
}

bool Cranes_IsThisCarBeingCarriedByAnyCrane(CVehicle* pVehicle)
{
	for (int i = 0; i < Cranes_NumCranes; i++) {
		if (pVehicle == Cranes_aCranes[i].m_pVehiclePickedUp) {
			switch (Cranes_aCranes[i].m_nCraneState) {
			case CRANE_GOING_TOWARDS_TARGET_ONLY_HEIGHT:
			case CRANE_LIFTING_TARGET:
			case CRANE_ROTATING_TARGET:
				return true;
			default:
				break;
			}
		}
	}
	return false;
}

bool Cranes_IsThisCarBeingTargettedByAnyCrane(CVehicle* pVehicle)
{
	for (int i = 0; i < Cranes_NumCranes; i++) {
		if (pVehicle == Cranes_aCranes[i].m_pVehiclePickedUp)
			return true;
	}
	return false;
}

void Cranes_Save(uint8* buf, uint32* size)
{
	INITSAVEBUF

	*size = 2 * sizeof(uint32) + CRANES_SAVE_SIZE;
	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	WriteSaveBuf(&buf, &Cranes_NumCranes, sizeof(Cranes_NumCranes));
	WriteSaveBuf(&buf, &Cranes_CarsCollectedMilitaryCrane, sizeof(Cranes_CarsCollectedMilitaryCrane));
	//- rouz edit (ChatGPT)
	for (int i = 0; i < NUM_CRANES; i++) {
#ifdef COMPATIBLE_SAVES
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		int32 tmp = Cranes_aCranes[i].m_pCraneEntity != nil ? CPool_GetJustIndex_NoFreeAssert(Pools_GetBuildingPool(), Cranes_aCranes[i].m_pCraneEntity) + 1 : 0;
		//- rouz edit (ChatGPT)
		//+ rouz edit (ChatGPT)
		// Transfer save data through the C buffer API with explicit sizes
		WriteSaveBuf(&buf, &tmp, sizeof(tmp));
		//- rouz edit (ChatGPT)
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		tmp = Cranes_aCranes[i].m_pHook != nil ? CPool_GetJustIndex_NoFreeAssert(Pools_GetObjectPool(), Cranes_aCranes[i].m_pHook) + 1 : 0;
		//- rouz edit (ChatGPT)
		//+ rouz edit (ChatGPT)
		// Transfer save data through the C buffer API with explicit sizes
		WriteSaveBuf(&buf, &tmp, sizeof(tmp));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_fPickupX1, sizeof(Cranes_aCranes[i].m_fPickupX1));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_fPickupX2, sizeof(Cranes_aCranes[i].m_fPickupX2));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_fPickupY1, sizeof(Cranes_aCranes[i].m_fPickupY1));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_fPickupY2, sizeof(Cranes_aCranes[i].m_fPickupY2));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_vecDropoffTarget, sizeof(Cranes_aCranes[i].m_vecDropoffTarget));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_fDropoffHeading, sizeof(Cranes_aCranes[i].m_fDropoffHeading));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_fPickupAngle, sizeof(Cranes_aCranes[i].m_fPickupAngle));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_fDropoffAngle, sizeof(Cranes_aCranes[i].m_fDropoffAngle));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_fPickupDistance, sizeof(Cranes_aCranes[i].m_fPickupDistance));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_fDropoffDistance, sizeof(Cranes_aCranes[i].m_fDropoffDistance));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_fPickupHeight, sizeof(Cranes_aCranes[i].m_fPickupHeight));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_fDropoffHeight, sizeof(Cranes_aCranes[i].m_fDropoffHeight));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_fHookAngle, sizeof(Cranes_aCranes[i].m_fHookAngle));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_fHookOffset, sizeof(Cranes_aCranes[i].m_fHookOffset));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_fHookHeight, sizeof(Cranes_aCranes[i].m_fHookHeight));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_vecHookInitPos, sizeof(Cranes_aCranes[i].m_vecHookInitPos));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_vecHookCurPos, sizeof(Cranes_aCranes[i].m_vecHookCurPos));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_vecHookVelocity, sizeof(Cranes_aCranes[i].m_vecHookVelocity));
		//- rouz edit (ChatGPT)
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		tmp = Cranes_aCranes[i].m_pVehiclePickedUp != nil ? CPool_GetJustIndex_NoFreeAssert(Pools_GetVehiclePool(), Cranes_aCranes[i].m_pVehiclePickedUp) + 1 : 0;
		//- rouz edit (ChatGPT)
		//+ rouz edit (ChatGPT)
		// Transfer save data through the C buffer API with explicit sizes
		WriteSaveBuf(&buf, &tmp, sizeof(tmp));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_nTimeForNextCheck, sizeof(Cranes_aCranes[i].m_nTimeForNextCheck));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_nCraneStatus, sizeof(Cranes_aCranes[i].m_nCraneStatus));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_nCraneState, sizeof(Cranes_aCranes[i].m_nCraneState));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_nVehiclesCollected, sizeof(Cranes_aCranes[i].m_nVehiclesCollected));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_bIsCrusher, sizeof(Cranes_aCranes[i].m_bIsCrusher));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_bIsMilitaryCrane, sizeof(Cranes_aCranes[i].m_bIsMilitaryCrane));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_bWasMilitaryCrane, sizeof(Cranes_aCranes[i].m_bWasMilitaryCrane));
		WriteSaveBuf(&buf, &Cranes_aCranes[i].m_bIsTop, sizeof(Cranes_aCranes[i].m_bIsTop));
		ZeroSaveBuf(&buf, 1);
		//- rouz edit (ChatGPT)
#else
		//+ rouz edit (ChatGPT)
		// Transfer save data through the C buffer API with explicit sizes
		// Preserve record assignment semantics and compiler padding behavior
		CCraneData *pCrane = (CCraneData*)buf;
		*pCrane = Cranes_aCranes[i];
		SkipSaveBuf(&buf, sizeof(Cranes_aCranes[i]));
		//- rouz edit (ChatGPT)
		if (pCrane->m_pCraneEntity != nil)
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			pCrane->m_pCraneEntity = (CBuilding*)(CPool_GetJustIndex_NoFreeAssert(Pools_GetBuildingPool(), pCrane->m_pCraneEntity) + 1);
			//- rouz edit (ChatGPT)
		if (pCrane->m_pHook != nil)
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			pCrane->m_pHook = (CObject*)(CPool_GetJustIndex_NoFreeAssert(Pools_GetObjectPool(), pCrane->m_pHook) + 1);
			//- rouz edit (ChatGPT)
		if (pCrane->m_pVehiclePickedUp != nil)
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			pCrane->m_pVehiclePickedUp = (CVehicle*)(CPool_GetJustIndex_NoFreeAssert(Pools_GetVehiclePool(), pCrane->m_pVehiclePickedUp) + 1);
			//- rouz edit (ChatGPT)
#endif
	}

	VALIDATESAVEBUF(*size);
}

void Cranes_Load(uint8* buf, uint32 size)
{
	INITSAVEBUF

	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	ReadSaveBuf(&Cranes_NumCranes, &buf, sizeof(Cranes_NumCranes));
	ReadSaveBuf(&Cranes_CarsCollectedMilitaryCrane, &buf, sizeof(Cranes_CarsCollectedMilitaryCrane));
	//- rouz edit (ChatGPT)
	for (int i = 0; i < NUM_CRANES; i++) {
#ifdef COMPATIBLE_SAVES
		int32 tmp;
		//+ rouz edit (ChatGPT)
		// Transfer save data through the C buffer API with explicit sizes
		ReadSaveBuf(&tmp, &buf, sizeof(tmp));
		//- rouz edit (ChatGPT)
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		Cranes_aCranes[i].m_pCraneEntity = tmp != 0 ? ((CBuilding*)CPool_GetSlot(Pools_GetBuildingPool(), tmp - 1)) : nil;
		//- rouz edit (ChatGPT)
		//+ rouz edit (ChatGPT)
		// Transfer save data through the C buffer API with explicit sizes
		ReadSaveBuf(&tmp, &buf, sizeof(tmp));
		//- rouz edit (ChatGPT)
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		Cranes_aCranes[i].m_pHook = tmp != 0 ? ((CObject*)CPool_GetSlot(Pools_GetObjectPool(), tmp - 1)) : nil;
		//- rouz edit (ChatGPT)
		//+ rouz edit (ChatGPT)
		// Transfer save data through the C buffer API with explicit sizes
		ReadSaveBuf(&Cranes_aCranes[i].m_fPickupX1, &buf, sizeof(Cranes_aCranes[i].m_fPickupX1));
		ReadSaveBuf(&Cranes_aCranes[i].m_fPickupX2, &buf, sizeof(Cranes_aCranes[i].m_fPickupX2));
		ReadSaveBuf(&Cranes_aCranes[i].m_fPickupY1, &buf, sizeof(Cranes_aCranes[i].m_fPickupY1));
		ReadSaveBuf(&Cranes_aCranes[i].m_fPickupY2, &buf, sizeof(Cranes_aCranes[i].m_fPickupY2));
		ReadSaveBuf(&Cranes_aCranes[i].m_vecDropoffTarget, &buf, sizeof(Cranes_aCranes[i].m_vecDropoffTarget));
		ReadSaveBuf(&Cranes_aCranes[i].m_fDropoffHeading, &buf, sizeof(Cranes_aCranes[i].m_fDropoffHeading));
		ReadSaveBuf(&Cranes_aCranes[i].m_fPickupAngle, &buf, sizeof(Cranes_aCranes[i].m_fPickupAngle));
		ReadSaveBuf(&Cranes_aCranes[i].m_fDropoffAngle, &buf, sizeof(Cranes_aCranes[i].m_fDropoffAngle));
		ReadSaveBuf(&Cranes_aCranes[i].m_fPickupDistance, &buf, sizeof(Cranes_aCranes[i].m_fPickupDistance));
		ReadSaveBuf(&Cranes_aCranes[i].m_fDropoffDistance, &buf, sizeof(Cranes_aCranes[i].m_fDropoffDistance));
		ReadSaveBuf(&Cranes_aCranes[i].m_fPickupHeight, &buf, sizeof(Cranes_aCranes[i].m_fPickupHeight));
		ReadSaveBuf(&Cranes_aCranes[i].m_fDropoffHeight, &buf, sizeof(Cranes_aCranes[i].m_fDropoffHeight));
		ReadSaveBuf(&Cranes_aCranes[i].m_fHookAngle, &buf, sizeof(Cranes_aCranes[i].m_fHookAngle));
		ReadSaveBuf(&Cranes_aCranes[i].m_fHookOffset, &buf, sizeof(Cranes_aCranes[i].m_fHookOffset));
		ReadSaveBuf(&Cranes_aCranes[i].m_fHookHeight, &buf, sizeof(Cranes_aCranes[i].m_fHookHeight));
		ReadSaveBuf(&Cranes_aCranes[i].m_vecHookInitPos, &buf, sizeof(Cranes_aCranes[i].m_vecHookInitPos));
		ReadSaveBuf(&Cranes_aCranes[i].m_vecHookCurPos, &buf, sizeof(Cranes_aCranes[i].m_vecHookCurPos));
		ReadSaveBuf(&Cranes_aCranes[i].m_vecHookVelocity, &buf, sizeof(Cranes_aCranes[i].m_vecHookVelocity));
		ReadSaveBuf(&tmp, &buf, sizeof(tmp));
		//- rouz edit (ChatGPT)
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		Cranes_aCranes[i].m_pVehiclePickedUp = tmp != 0 ? ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), tmp - 1)) : nil;
		//- rouz edit (ChatGPT)
		//+ rouz edit (ChatGPT)
		// Transfer save data through the C buffer API with explicit sizes
		ReadSaveBuf(&Cranes_aCranes[i].m_nTimeForNextCheck, &buf, sizeof(Cranes_aCranes[i].m_nTimeForNextCheck));
		ReadSaveBuf(&Cranes_aCranes[i].m_nCraneStatus, &buf, sizeof(Cranes_aCranes[i].m_nCraneStatus));
		ReadSaveBuf(&Cranes_aCranes[i].m_nCraneState, &buf, sizeof(Cranes_aCranes[i].m_nCraneState));
		ReadSaveBuf(&Cranes_aCranes[i].m_nVehiclesCollected, &buf, sizeof(Cranes_aCranes[i].m_nVehiclesCollected));
		ReadSaveBuf(&Cranes_aCranes[i].m_bIsCrusher, &buf, sizeof(Cranes_aCranes[i].m_bIsCrusher));
		ReadSaveBuf(&Cranes_aCranes[i].m_bIsMilitaryCrane, &buf, sizeof(Cranes_aCranes[i].m_bIsMilitaryCrane));
		ReadSaveBuf(&Cranes_aCranes[i].m_bWasMilitaryCrane, &buf, sizeof(Cranes_aCranes[i].m_bWasMilitaryCrane));
		ReadSaveBuf(&Cranes_aCranes[i].m_bIsTop, &buf, sizeof(Cranes_aCranes[i].m_bIsTop));
		SkipSaveBuf(&buf, 1);
		//- rouz edit (ChatGPT)
#else
		//+ rouz edit (ChatGPT)
		// Transfer save data through the C buffer API with explicit sizes
		// Preserve record assignment semantics and compiler padding behavior
		Cranes_aCranes[i] = *(CCraneData*)buf;
		SkipSaveBuf(&buf, sizeof(Cranes_aCranes[i]));
		//- rouz edit (ChatGPT)
	}
	for (int i = 0; i < NUM_CRANES; i++) {
		CCraneData *pCrane = &Cranes_aCranes[i];
		if (pCrane->m_pCraneEntity != nil)
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			pCrane->m_pCraneEntity = ((CBuilding*)CPool_GetSlot(Pools_GetBuildingPool(), (uintptr)pCrane->m_pCraneEntity - 1));
			//- rouz edit (ChatGPT)
		if (pCrane->m_pHook != nil)
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			pCrane->m_pHook = ((CObject*)CPool_GetSlot(Pools_GetObjectPool(), (uintptr)pCrane->m_pHook - 1));
			//- rouz edit (ChatGPT)
		if (pCrane->m_pVehiclePickedUp != nil)
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			pCrane->m_pVehiclePickedUp = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), (uintptr)pCrane->m_pVehiclePickedUp - 1));
			//- rouz edit (ChatGPT)
#endif
	}

	VALIDATESAVEBUF(size);
}
//- rouz edit (Claude)
