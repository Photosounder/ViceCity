//+ rouz edit (Claude)
// San Andreas style swimming and free fall for the player, in C
#include "common.h"

#include <math.h>
#include "PlayerSwim.h"
#include "General.h"
#include "Pad.h"
#include "DMAudio.h"
#include "Camera.h"
#include "CameraMath.h"
#include "Timecycle.h"
#include "Particle.h"
#include "ParticleObject.h"
#include "WaterLevel.h"
#include "Coronas.h"
#include "World.h"
#include "ColPoint.h"
#include "AnimManager.h"
#include "RpAnimBlend.h"
#include "AnimBlendAssociation.h"
#include "AnimBlendAssocGroup.h"
#include "AnimBlendClumpData.h"
#include "AnimBlendFrameData_native.h"
#include "AnimBlendHierarchy.h"
#include "AnimBlendSequence.h"
#include "Ped.h"
#include "PedConstants.h"
#include "PedLogic.h"
#include "PlayerPed.h"
#include "PlayerInfo.h"
#include "Weapon.h"
#include "WeaponInfo.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "Physical.h"
#include "PhysicalLayout.h"
#include "PlaceableData.h"
#include "Timer.h"
#include "VectorMath.h"
#include "main.h"

#define ENT(e) Entity_GetData((CEntity*)(e))
#define PLACE(e) Entity_GetPlaceable((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h"
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped)
#define PLAYER(e) ((CPlayerPedData*)((CPedStruct*)ENTCHK(e, ENTCHK_PLAYER) + 1))
#define PVEC(x) (*(CVector*)&(x))
#define POS(e) (*(CVector*)&MAT(e)->px)

// Swimming tuning, speeds are in units per 1/50 s step
#define SWIM_TURN_RATE 0.06f			// surface and underwater turn rate in radians per step
#define SWIM_DEPTH_TREAD 0.55f			// how deep the ped centre floats below the surface when treading water
#define SWIM_DEPTH_BREAST 0.4f			// same while doing the breaststroke
#define SWIM_DEPTH_CRAWL 0.2f			// same while doing the front crawl
#define SWIM_STAND_DEPTH 1.3f			// water shallower than this makes the ped stand up
#define SWIM_AIR_MAX 20000.0f			// breath in milliseconds
#define SWIM_DIVE_PITCH -0.7f			// pitch held right after diving under
#define SWIM_DIVE_HOLD 0.8f				// seconds the dive pitch is held
#define SWIM_RISE_PITCH 1.4f			// pitch held by a stroke straight up to the surface
#define SWIM_FLOAT_UP_SPEED 0.02f		// rising speed when gliding underwater
#define SWIM_CLIMB_MAX_HEIGHT 1.5f		// highest ledge above the water that can be climbed onto

// Water entry, the drag is the usual F = 1/2 rho Cd A v^2 of a body going in lengthwise, which works out to
// an exponential speed loss over depth with k = rho Cd A / 2m, about 0.43 per metre for a 70 kg ped
#define SWIM_WATER_DENSITY 1000.0f		// kg/m^3
#define SWIM_DRAG_CD 0.75f				// drag coefficient of a submerged body moving lengthwise with the arms along it
#define SWIM_DRAG_AREA 0.08f			// m^2, cross-section of a body seen from above
#define SWIM_DRAG_FULL_DEPTH 1.0f		// depth the feet reach when the whole cross-section is in the water
#define SWIM_BODY_HEIGHT 1.8f			// height used for the submerged fraction that the buoyancy acts on
#define SWIM_BODY_DENSITY 0.985f		// body density relative to water with the lungs full of air
#define SWIM_PLUNGE_MIN_SPEED -0.05f	// falling faster than this into the water carries the ped on under it
#define SWIM_PLUNGE_END_SPEED 0.03f		// speed at which the plunge is over and the swimming takes over
#define SWIM_PLUNGE_HURT_SPEED -0.25f	// hitting the bottom faster than this hurts like a fall
#define SWIM_PIKE_DRAG_CD 0.9f			// drag coefficient of a body going in folded at the waist
#define SWIM_PIKE_DRAG_AREA 0.18f		// m^2, cross-section of a body going in folded at the waist, k about 1.16 per metre
#define SWIM_ENTRY_FADE_RATE 0.9f		// how slowly the water entry pose gives way to the swimming anims, closer to 1 is slower

// Free fall tuning
#define SKYDIVE_START_HEIGHT 20.0f		// clear drop needed below the ped to start the free fall
#define SKYDIVE_START_SPEED -0.25f		// falling speed needed to start the free fall
#define SKYDIVE_TURN_RATE 0.035f		// turn rate in radians per step
#define SKYDIVE_TRACK_AOA 0.56f			// angle of attack in radians the tracking body holds to the airflow, ends up 10 degrees head down in the steady track
#define SKYDIVE_TRACK_MAX_DIVE -1.2f		// steepest head down pitch while tracking, when the fall is still straight down or backwards
#define SKYDIVE_BACK_PITCH 0.3f			// backward tilt in radians when pulling back
#define SKYDIVE_PITCH_RATE 0.92f		// how slowly the pitch follows the stick, closer to 1 is slower
#define SKYDIVE_ENTRY_TIME 0.6f			// seconds before reaching the water that the body gets ready to go in
#define SKYDIVE_ENTRY_RATE 0.88f		// how slowly the body takes the entry pose, closer to 1 is slower
#define SKYDIVE_PIKE_PITCH 0.0f		// tilt of the pike pose, the fingers and the toes already reach the water together
#define SKYDIVE_PIKE_WAIST 1.0f			// radians the back bends forward at the waist for the pike, sloping down at about 50 degrees
#define SKYDIVE_PIKE_HIPS 1.55f			// radians the legs swing down at the hips for the pike, ending up straight down
#define SKYDIVE_PIKE_ARMS 1.0f			// radians the stretched out arms come down for the pike, hanging straight down in front of the feet
#define SKYDIVE_PIKE_HEAD 0.8f			// radians the head tucks in towards the chest for the pike, from looking ahead to well past the line of the back
#define SKYDIVE_ENTRY_UPRIGHT 1.5f		// pitch of the head first and feet first entries, just short of vertical so that the heading stays defined
#define SKYDIVE_DIVE_ARMS_TIME 0.75f	// time in the underwater stroke when the arms are stretched out together past the head

// Air drag areas, drag coefficient times cross section in m^2, of the planes the free fall body is made of,
// facing sideways, lengthwise and belly down, for a 70 kg body at sea level
#define SKYDIVE_BOX_DRAG { 0.30f, 0.22f, 0.37f }	// spread out belly down, falls at 200 km/h
#define SKYDIVE_ACCEL_DRAG { 0.28f, 0.16f, 0.30f }	// arms at the sides and legs together, 300 km/h straight down
#define SKYDIVE_DIVE_DRAG { 0.28f, 0.18f, 0.30f }	// arms stretched out past the head, 285 km/h head first
#define SKYDIVE_PIKE_DRAG { 0.30f, 0.35f, 0.20f }	// folded at the waist, 270 km/h
// Lift area of the belly of the tracking shape with the arms at the sides, it flies like a weak wing, at the tracking angle of attack it glides 1.1:1
// at 164 km/h forward and 148 km/h down like an efficient real track, the spread out and the entry shapes don't fly
#define SKYDIVE_TRACK_LIFT 0.35f

// Low dives, from a jump or a fall off a ledge into water that's not far enough below for a free fall
#define DIVE_MIN_TIME 0.3f				// seconds of flight left before reaching the water needed to start a low dive
#define DIVE_MIN_DEPTH 2.0f				// water needed under the surface to dive into it
#define DIVE_PREDICT_TIME 2.5f			// seconds of flight followed ahead to find where it ends
#define DIVE_PREDICT_STEP 5.0f			// steps between the points of the predicted flight that get checked for obstacles
#define DIVE_POSE_LEAD 3.0f				// steps before reaching the water that the low dive's pose is complete

// Ways of going into the water at the end of a free fall
enum {
	ENTRY_DIVE,		// head and hands first, arms stretched past the head
	ENTRY_PENCIL,	// feet first, upright with the arms along the body
	ENTRY_PIKE,		// Classic Dods (Norwegian death diving), folded at the waist so that the hands and the feet break the surface together
	NUM_ENTRIES
};
#define ENTRY_MAX_BONES 64

enum {
	SWIM_NONE,
	SWIM_SURFACE,
	SWIM_DIVE,
	SWIM_UNDER,
	SWIM_CLIMB,
	SWIM_PLUNGE
};

static int gSwimState = SWIM_NONE;
static CPed *gSwimPed;
static CVector gSwimVel;
static float gSwimPitch;
static float gSwimAirLeft = SWIM_AIR_MAX;
static float gDiveHold;
static int gStrokeDir;				// stroke from a button press under water, -1 down, 1 up
static int32 gSwimAnim = -1;
static uint32 gRippleTime;
static CVector gClimbFrom, gClimbTo;
static float gClimbTime, gClimbDuration;

static bool gSkydiving;
static CPed *gSkydivePed;
static CVector gSkyVel;
static float gSkyPitch;

static bool gSkyEntry;							// the free fall is getting ready to go into the water
static bool gSwimEntry;							// the swimming still holds the pose the ped went into the water with
static int gEntryType = ENTRY_PIKE;
static float gEntryWeight[NUM_ENTRIES];			// how much of each entry pose the body has taken
static float gEntryPitch;						// body pitch that goes with the entry poses
static bool gSkyLowDive;						// the free fall is a low dive, flying freely from a jump into water not far below
static bool gNoLowDive;							// a low dive that was called off doesn't start again before landing somewhere
static float gDiveStepsLeft;					// steps of flight left before reaching the water in a low dive
static CQuaternion gDiveRot[ENTRY_MAX_BONES], gPikeRot[ENTRY_MAX_BONES];
static bool gHasDiveRot[ENTRY_MAX_BONES], gHasPikeRot[ENTRY_MAX_BONES];

static CVector V3(float x, float y, float z) { CVector v = { x, y, z }; return v; }
static float Clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static float SmoothStep(float t) { t = Clampf(t, 0.0f, 1.0f); return t * t * (3.0f - 2.0f * t); }
static float Lerpf(float a, float b, float t) { return a + (b - a) * t; }
static float VLen(CVector v) { return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }
static CVector VAdd(CVector a, CVector b) { return V3(a.x + b.x, a.y + b.y, a.z + b.z); }
static CVector VScale(CVector a, float s) { return V3(a.x * s, a.y * s, a.z * s); }
static float VDot(CVector a, CVector b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

static RpClump *
GetClump(CPed *ped)
{
	return (RpClump*)ENT(ped)->m_rwObject;
}

static CWeaponData *
GetWeapon(CPed *ped)
{
	return &PED(ped)->m_weapons[PED(ped)->m_currentWeapon];
}

static bool
GroupLoaded(int32 group)
{
	return AnimManager_GetAnimAssocGroups()[group].assocList != nil;
}

static bool
WaterAt(CVector pos, float *level)
{
	// Don't check the height so that deep water is found too
	return WaterLevel_GetWaterLevelXYZ(pos.x, pos.y, pos.z, level, true);
}

static bool
GroundBelow(CVector from, float toZ, bool vehicles, float *groundZ)
{
	CColPoint point;
	CEntity *entity = nil;
	if (!World_ProcessVerticalLineP(&from, toZ, &point, &entity, true, vehicles, false, true, false, false, nil))
		return false;
	*groundZ = point.point.z;
	return true;
}

// Acceleration per step squared that gravity gives the ped at a position, the gravity cheats included
static CVector
GravityAt(CPed *ped, CVector pos)
{
	CVector acc;
	rouz_gravity_at(ped, &pos, &acc);
	return acc;
}

static float
AnimBlendOf(CPed *ped, int32 animId)
{
	CAnimBlendAssociation *assoc = RpAnimBlendClumpGetAssociation(GetClump(ped), animId);
	return assoc ? assoc->blendAmount : 0.0f;
}

// Air drag areas of the body's side, lengthwise and belly planes for the pose it's in, and the lift area of its belly
static CVector
BodyDragAreas(CPed *ped, float *liftArea)
{
	static const CVector box = SKYDIVE_BOX_DRAG, accel = SKYDIVE_ACCEL_DRAG, dive = SKYDIVE_DIVE_DRAG, pike = SKYDIVE_PIKE_DRAG;

	// The spread out and the arms along body free fall anims, going by how far each has blended in
	float wBox = AnimBlendOf(ped, ANIM_SKYDIVE) + AnimBlendOf(ped, ANIM_SKYDIVE_L) + AnimBlendOf(ped, ANIM_SKYDIVE_R);
	float wAccel = AnimBlendOf(ped, ANIM_SKYDIVE_ACCEL);
	float t = wBox + wAccel > 0.001f ? wAccel / (wBox + wAccel) : 0.0f;
	CVector areas = VAdd(VScale(box, 1.0f - t), VScale(accel, t));

	// The head first and folded entry poses replace that shape as they come in, the feet first one keeps the arms along the body
	float wDive = Clampf(gEntryWeight[ENTRY_DIVE], 0.0f, 1.0f);
	float wPike = Clampf(gEntryWeight[ENTRY_PIKE], 0.0f, 1.0f - wDive);

	// Only the tracking shape lifts, as far as it's blended in and not replaced by an entry pose
	*liftArea = SKYDIVE_TRACK_LIFT * t * (1.0f - wDive - wPike);
	return VAdd(VAdd(VScale(areas, 1.0f - wDive - wPike), VScale(dive, wDive)), VScale(pike, wPike));
}

// Acceleration per step squared from the air on the body, each of its planes turns with it and pushes back along its normal
// with the airspeed times the part of the airflow going through it, like the vehicle flight planes, so a tilted body glides,
// and the belly of the tracking shape lifts across the airflow as well
static CVector
BodyDrag(CPed *ped, CVector vel)
{
	const CMatrix *m = MAT(ped);
	CVector normals[3] = { V3(m->rx, m->ry, m->rz), V3(m->fx, m->fy, m->fz), V3(m->ux, m->uy, m->uz) };
	float liftArea;
	CVector areas = BodyDragAreas(ped, &liftArea);
	float cda[3] = { areas.x, areas.y, areas.z };
	float density = Physical_AirDensity(POS(ped).z);
	float speed = VLen(vel);
	CVector acc = V3(0.0f, 0.0f, 0.0f);
	int i;

	// a = rho Cd A v^2 / 2m per plane, the metre and the step make the units work out as they are, scaled up as much as the gravity
	// is stronger than the real one so that the speeds are real ones, which leaves it as it is in the realistic physics mode
	float k = density / (2.0f * Max(PHYS(ped)->m_fMass, 30.0f)) * (GRAVITY / REAL_GRAVITY);
	for (i = 0; i < 3; i++)
		acc = VAdd(acc, VScale(normals[i], -k * cda[i] * speed * VDot(vel, normals[i])));

	// Lift of the belly at right angles to the airflow, k L v^2 sin a cos a with a the angle between the airflow and the belly,
	// written as k L v^2 s (n + s v/|v|) with s = sin a, which is zero falling flat and edge on
	if (liftArea > 0.0f && speed > 0.0f) {
		CVector n = normals[2];
		float s = -VDot(vel, n) / speed;
		acc = VAdd(acc, VScale(VAdd(n, VScale(vel, s / speed)), k * liftArea * speed * speed * s));
	}
	return acc;
}

// Fades out what the ped was doing so that the swim or free fall anims take over
static void
FadeOutPedAnims(CPed *ped)
{
	CAnimBlendAssociation *assoc;
	for (assoc = RpAnimBlendClumpGetFirstAssociation(GetClump(ped)); assoc; assoc = RpAnimBlendGetNextAssociation(assoc)) {
		// Keep the finish callbacks of the old states (jump, fall, get up) from running later
		if (assoc->callbackType == ANIM_ASSOC_CB_FINISH) {
			assoc->callbackType = ANIM_ASSOC_CB_NONE;
			assoc->callback = nil;
			assoc->callbackArg = nil;
		}

		// Fade the partial anims, the non-partial ones get faded by the next blend
		if (assoc->flags & ASSOC_PARTIAL) {
			assoc->flags |= ASSOC_DELETEFADEDOUT;
			if (assoc->blendDelta > -4.0f)
				assoc->blendDelta = -4.0f;
		}
	}
}

// Blends in a swim or free fall anim unless it's already the current one
static CAnimBlendAssociation *
SetModeAnim(CPed *ped, int32 group, int32 animId, float delta)
{
	CAnimBlendAssociation *assoc = RpAnimBlendClumpGetAssociation(GetClump(ped), animId);
	if (assoc && animId == gSwimAnim && assoc->blendDelta >= 0.0f)
		return assoc;
	gSwimAnim = animId;
	return AnimManager_BlendAnimation(GetClump(ped), group, animId, delta);
}

// Stops whatever the player was doing with weapons, fighting, ducking or looking
static void
ClearPlayerActions(CPed *ped)
{
	CPedData *pd = PED(ped);
	if (pd->m_nPedState == PED_FIGHT)
		Ped_EndFight(ped, ENDFIGHT_FAST);
	Ped_ClearAttack(ped);
	PlayerPed_ClearWeaponTargetImpl(ped);
	if (pd->bIsDucking)
		Ped_ClearDuck(ped);
	Ped_ClearLookFlag(ped);
	PLAYER(ped)->m_fMoveSpeed = 0.0f;
	pd->m_nMoveState = PEDMOVE_STILL;
	pd->bIsInTheAir = false;
	pd->bIsLanding = false;
	pd->bKnockedUpIntoAir = false;

	// Jumping out of a moving car or falling stops the turning until an anim callback gives it back,
	// and FadeOutPedAnims drops those callbacks, so give it back now or the ped could never turn again
	Ped_RestoreHeadingRate(ped);
}

static void
RestoreWeaponModel(CPed *ped)
{
	CPedData *pd = PED(ped);
	int32 state = pd->m_nPedState;

	// Only give the weapon back to a ped on foot that isn't getting into a vehicle
	if (PedLogic_DyingOrDead(pd) || pd->bInVehicle || pd->m_pWeaponModel)
		return;
	if (state > PED_STATES_NO_AI && state != PED_JUMP && state != PED_FALL && state != PED_GETUP)
		return;

	int32 modelId = WeaponInfo_GetWeaponInfo(GetWeapon(ped)->m_eWeaponType)->m_nModelId;
	if (modelId != -1)
		Ped_AddWeaponModel(ped, modelId);
}

static bool
PedCanUseModes(CPed *ped)
{
	CPedData *pd = PED(ped);
	return !PedLogic_DyingOrDead(pd) && !pd->bInVehicle && !pd->m_attachedTo && ENT(ped)->bUsesCollision;
}

bool
PlayerSwim_IsSwimming(CPed *ped)
{
	return gSwimState != SWIM_NONE && gSwimPed == ped;
}

bool
PlayerSwim_IsSkydiving(CPed *ped)
{
	return gSkydiving && gSkydivePed == ped;
}

bool
PlayerSwim_IsActive(CPed *ped)
{
	return PlayerSwim_IsSwimming(ped) || PlayerSwim_IsSkydiving(ped);
}

bool
PlayerSwim_CanSwim(CPed *ped)
{
	return rouz.sa_swimming && (void*)ped == (void*)FindPlayerPed() && GroupLoaded(ASSOCGRP_SWIM);
}

// ---- Water entry poses ----

static CQuaternion
QuatNormalise(CQuaternion q)
{
	float len = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
	if (len < 0.0001f) {
		CQuaternion none = { 0.0f, 0.0f, 0.0f, 1.0f };
		return none;
	}
	q.x /= len;
	q.y /= len;
	q.z /= len;
	q.w /= len;
	return q;
}

// Normalised blend of two rotations that goes the short way round
static CQuaternion
QuatBlend(CQuaternion a, CQuaternion b, float t)
{
	float dot = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
	float tb = dot < 0.0f ? -t : t;
	CQuaternion q = { a.x * (1.0f - t) + b.x * tb, a.y * (1.0f - t) + b.y * tb, a.z * (1.0f - t) + b.z * tb, a.w * (1.0f - t) + b.w * tb };
	if (q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w < 1e-8f)
		return QuatNormalise(b);
	return QuatNormalise(q);
}

// Rotation b followed by rotation a, as a bone's rotation followed by its parent's
static CQuaternion
QuatMul(CQuaternion a, CQuaternion b)
{
	CQuaternion q = {
		a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
		a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
		a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
		a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z };
	return q;
}

static CQuaternion
QuatConj(CQuaternion q)
{
	CQuaternion c = { -q.x, -q.y, -q.z, q.w };
	return c;
}

// Clavicles down to the fingers of both arms
static bool
IsArmBone(int32 tag)
{
	return (tag >= 21 && tag <= 25) || (tag >= 31 && tag <= 35);
}

// Rotations of the ped's bones at one time of an anim, indexed like the clump's frames
static void
SampleAnimPose(CPed *ped, int32 group, int32 animId, float time, bool armsOnly, CQuaternion *rots, bool *has)
{
	RpClump *clump = GetClump(ped);
	CAnimBlendClumpData *data = clump ? *RPANIMBLENDCLUMPDATA(clump) : nil;
	int i, k;

	for (i = 0; i < ENTRY_MAX_BONES; i++)
		has[i] = false;
	if (data == nil || !GroupLoaded(group))
		return;
	CAnimBlendAssociation *base = AnimManager_GetAnimAssociationById(group, animId);
	if (base == nil || base->hierarchy == nil)
		return;

	CAnimBlendHierarchy *hier = base->hierarchy;
	for (i = 0; i < hier->numSequences; i++) {
		CAnimBlendSequence *seq = &hier->sequences[i];
		if (seq->numFrames <= 0 || seq->keyFrames == nil)
			continue;

		// Find the bone the same way as when the anim plays
		AnimBlendFrameData *frame = seq->boneTag == -1 ? RpAnimBlendClumpFindFrame(clump, seq->name) : RpAnimBlendClumpFindBone(clump, seq->boneTag);
		if (frame == nil)
			continue;
		int index = (int)(frame - data->frames);
		if (index < 0 || index >= ENTRY_MAX_BONES || (armsOnly && !IsArmBone(frame->nodeID)))
			continue;

		// The key frames hold the time since the previous one, blend the two around the time
		KeyFrame *prev = AnimSequence_GetKeyFrame(seq, 0);
		float t = prev->deltaTime;
		CQuaternion rot = prev->rotation;
		for (k = 1; k < seq->numFrames; k++) {
			KeyFrame *next = AnimSequence_GetKeyFrame(seq, k);
			if (t + next->deltaTime >= time) {
				float f = next->deltaTime > 0.0f ? Clampf((time - t) / next->deltaTime, 0.0f, 1.0f) : 1.0f;
				rot = QuatBlend(prev->rotation, next->rotation, f);
				break;
			}
			t += next->deltaTime;
			prev = next;
			rot = next->rotation;
		}
		rots[index] = QuatNormalise(rot);
		has[index] = true;
	}
}

// Clump frame index of a bone, -1 when it's missing or out of the poses' reach
static int
BoneIndex(CPed *ped, int32 tag)
{
	RpClump *clump = GetClump(ped);
	CAnimBlendClumpData *data = clump ? *RPANIMBLENDCLUMPDATA(clump) : nil;
	AnimBlendFrameData *frame = data ? RpAnimBlendClumpFindBone(clump, tag) : nil;
	int index = frame ? (int)(frame - data->frames) : -1;
	return index >= 0 && index < ENTRY_MAX_BONES ? index : -1;
}

// Ped space rotation of a bone of the spine, the root, pelvis, spine, upper spine and neck each hang off the one before
static CQuaternion
SpineRotation(const int *spine, int upTo, const CQuaternion *rots, const bool *has)
{
	CQuaternion q = { 0.0f, 0.0f, 0.0f, 1.0f };
	int i;
	for (i = 0; i <= upTo; i++)
		if (spine[i] >= 0 && has[spine[i]])
			q = QuatMul(q, rots[spine[i]]);
	return q;
}

// Turns a bone and all that hangs off it about the ped's sideways axis, given the ped space rotation of its parent
static void
FoldBone(int index, CQuaternion parent, float angle, CQuaternion *rots, const bool *has)
{
	if (index < 0 || !has[index])
		return;
	CQuaternion turn = { sinf(angle * 0.5f), 0.0f, 0.0f, cosf(angle * 0.5f) };
	rots[index] = QuatNormalise(QuatMul(QuatMul(QuatMul(QuatConj(parent), turn), parent), rots[index]));
}

// The arms of the underwater stroke stretched out past the head for the dive, and for the pike the same on the
// straight free fall body, bent at the waist and the hips so that it goes in head and feet down with the hips on top
static void
PrepareEntryPoses(CPed *ped)
{
	int spine[5], i;

	SampleAnimPose(ped, ASSOCGRP_SWIM, ANIM_SWIM_UNDER, SKYDIVE_DIVE_ARMS_TIME, true, gDiveRot, gHasDiveRot);
	SampleAnimPose(ped, ASSOCGRP_SKYDIVE, ANIM_SKYDIVE_ACCEL, 0.0f, false, gPikeRot, gHasPikeRot);

	// The pike's arms are the dive's
	for (i = 0; i < ENTRY_MAX_BONES; i++) {
		if (gHasDiveRot[i] && gHasPikeRot[i])
			gPikeRot[i] = gDiveRot[i];
	}

	// Rotations of the spine bones in ped space from before the folding, the free fall body lies flat with the head forward
	for (i = 0; i < 5; i++)
		spine[i] = BoneIndex(ped, i);
	CQuaternion pelvis = SpineRotation(spine, 1, gPikeRot, gHasPikeRot);
	CQuaternion back = SpineRotation(spine, 2, gPikeRot, gHasPikeRot);
	CQuaternion neck = SpineRotation(spine, 4, gPikeRot, gHasPikeRot);

	// Bend the back down at the waist, the thighs hang off the spine so they get swung back down past where they were
	FoldBone(spine[2], pelvis, -SKYDIVE_PIKE_WAIST, gPikeRot, gHasPikeRot);
	FoldBone(BoneIndex(ped, 41), back, SKYDIVE_PIKE_WAIST + SKYDIVE_PIKE_HIPS, gPikeRot, gHasPikeRot);
	FoldBone(BoneIndex(ped, 51), back, SKYDIVE_PIKE_WAIST + SKYDIVE_PIKE_HIPS, gPikeRot, gHasPikeRot);

	// Bring the arms down from the shoulders towards the water
	FoldBone(BoneIndex(ped, 21), neck, -SKYDIVE_PIKE_ARMS, gPikeRot, gHasPikeRot);
	FoldBone(BoneIndex(ped, 31), neck, -SKYDIVE_PIKE_ARMS, gPikeRot, gHasPikeRot);

	// Tuck the head in towards the chest
	FoldBone(BoneIndex(ped, 5), neck, -SKYDIVE_PIKE_HEAD, gPikeRot, gHasPikeRot);
}

static void
ClearEntry(void)
{
	int i;
	gSkyEntry = false;
	gSwimEntry = false;
	for (i = 0; i < NUM_ENTRIES; i++)
		gEntryWeight[i] = 0.0f;
}

// Lays the entry poses over the anims that played this frame, the feet first entry is only a pitch
static void
ApplyEntryPoses(CPed *ped)
{
	RpClump *clump = GetClump(ped);
	CAnimBlendClumpData *data = clump ? *RPANIMBLENDCLUMPDATA(clump) : nil;
	float wDive = gEntryWeight[ENTRY_DIVE], wPike = gEntryWeight[ENTRY_PIKE];
	int i;

	if (data == nil || data->frames == nil || (wDive < 0.001f && wPike < 0.001f))
		return;

	int n = Min(data->numFrames, ENTRY_MAX_BONES);
	for (i = 0; i < n; i++) {
		RpHAnimStdInterpFrame *hanim = AnimBlendFrame_GetHAnim(&data->frames[i]);
		if (hanim == nil)
			continue;
		CQuaternion rot = { hanim->q.imag.x, hanim->q.imag.y, hanim->q.imag.z, hanim->q.real };
		float wD = gHasDiveRot[i] ? wDive : 0.0f;

		// Blend in the pike first, scaled so that the dive blended after it ends up with its own share
		if (gHasPikeRot[i] && wPike > 0.001f)
			rot = QuatBlend(rot, gPikeRot[i], Min(1.0f, wPike / Max(1.0f - wD, 0.001f)));
		if (wD > 0.001f)
			rot = QuatBlend(rot, gDiveRot[i], wD);

		hanim->q.imag.x = rot.x;
		hanim->q.imag.y = rot.y;
		hanim->q.imag.z = rot.z;
		hanim->q.real = rot.w;
	}
}

// Open water within a drop below the ped, with nothing solid on the way down or just under its surface
static bool
WaterBelowWithin(CPed *ped, float height, float *waterZ)
{
	CVector pos = POS(ped);
	float groundZ;
	if (!WaterAt(pos, waterZ) || *waterZ > pos.z || *waterZ < pos.z - height)
		return false;
	return !GroundBelow(pos, *waterZ - 0.5f, true, &groundZ);
}

// Follows a free flight to where it reaches the water, false when it hits something solid on the way,
// ends in water too shallow to dive into or goes on for too long, the velocity already has this step's gravity in it
static bool
PredictWaterLanding(CPed *ped, CVector pos, CVector vel, float *steps, float *drop)
{
	CVector from = pos, to = pos;
	float t = 0.0f, s, waterZ, groundZ;

	while (t < DIVE_PREDICT_TIME * 50.0f) {
		float t1 = t + DIVE_PREDICT_STEP;

		// Fly along this stretch a step at a time like the physics does, pulled by whatever gravity there is along the way
		for (s = t; s < t1; s += 1.0f) {
			to = VAdd(to, vel);
			vel = VAdd(vel, GravityAt(ped, to));
		}

		// Reaching the water along this stretch, with nothing in the way down to it and deep water under it
		if (WaterAt(to, &waterZ) && to.z <= waterZ) {
			float f = from.z > waterZ ? Clampf((from.z - waterZ) / (from.z - to.z), 0.0f, 1.0f) : 0.0f;
			CVector hit = V3(Lerpf(from.x, to.x, f), Lerpf(from.y, to.y, f), waterZ);
			if (f > 0.0f && !World_GetIsLineOfSightClearP(&from, &hit, true, true, false, true, false, false, false))
				return false;
			if (GroundBelow(V3(hit.x, hit.y, waterZ + 0.1f), waterZ - DIVE_MIN_DEPTH, true, &groundZ))
				return false;
			*steps = t + DIVE_PREDICT_STEP * f;
			*drop = pos.z - waterZ;
			return true;
		}

		// Landing on something else
		if (!World_GetIsLineOfSightClearP(&from, &to, true, true, false, true, false, false, false))
			return false;
		from = to;
		t = t1;
	}
	return false;
}

// ---- Free fall ----

static void
LeaveSkydive(CPed *ped, bool fall)
{
	CPedData *pd = PED(ped);
	bool lowDive = gSkyLowDive;
	gSkydiving = false;
	gSkydivePed = nil;
	gSkyLowDive = false;
	gSwimAnim = -1;
	ClearEntry();

	// Take the pitch off the ped
	gSkyPitch = 0.0f;
	Placeable_SetHeading(PLACE(ped), pd->m_fRotationCur);

	// Go back to the on foot anims under whatever comes next, at once for a low dive
	// since its flat free fall body was only upright through the pitch that just went
	if (PedCanUseModes(ped) && pd->m_nPedState <= PED_STATES_NO_AI)
		AnimManager_BlendAnimation(GetClump(ped), pd->m_animGroup, ANIM_STD_IDLE, lowDive ? 1000.0f : 4.0f);

	// Carry on with the normal fall, the landing does the usual fall damage
	if (fall && PedCanUseModes(ped) && Ped_IsPedInControl((CEntity*)ped) && !pd->bIsStanding) {
		PVEC(PHYS(ped)->m_vecMoveSpeed) = gSkyVel;
		Ped_SetInTheAir(ped);
	}
	RestoreWeaponModel(ped);
}

static bool
DropIsClear(CPed *ped, float height)
{
	CVector pos = POS(ped);
	float groundZ, waterZ;
	if (GroundBelow(pos, pos.z - height, true, &groundZ))
		return false;
	if (WaterAt(pos, &waterZ) && waterZ > pos.z - height)
		return false;
	return true;
}

static bool
CanStartSkydive(CPed *ped)
{
	CPedData *pd = PED(ped);
	CPhysicalData *ph = PHYS(ped);
	int32 state = pd->m_nPedState;

	if (!rouz.sa_skydiving || !GroupLoaded(ASSOCGRP_SKYDIVE) || !PedCanUseModes(ped))
		return false;
	if (pd->bIsStanding || ph->bIsInWater || PVEC(ph->m_vecMoveSpeed).z > SKYDIVE_START_SPEED)
		return false;
	if (!pd->bIsInTheAir && state != PED_JUMP && state != PED_FALL)
		return false;
	if (state > PED_STATES_NO_AI && state != PED_JUMP && state != PED_FALL)
		return false;
	return DropIsClear(ped, SKYDIVE_START_HEIGHT);
}

// A jump or a fall off a ledge that ends in deep water not far below, higher up the free fall takes over
static bool
CanStartLowDive(CPed *ped)
{
	CPedData *pd = PED(ped);
	CPhysicalData *ph = PHYS(ped);
	int32 state = pd->m_nPedState;
	float steps, drop;

	if (gNoLowDive || !PlayerSwim_CanSwim(ped) || !GroupLoaded(ASSOCGRP_SKYDIVE) || !PedCanUseModes(ped))
		return false;
	if (pd->bIsStanding || ph->bIsInWater)
		return false;

	// Only flying from a jump or after walking off a ledge, not from being knocked over
	if (!pd->bIsInTheAir || (state > PED_STATES_NO_AI && state != PED_JUMP))
		return false;
	if (!PredictWaterLanding(ped, POS(ped), PVEC(ph->m_vecMoveSpeed), &steps, &drop))
		return false;
	return drop < SKYDIVE_START_HEIGHT && steps >= DIVE_MIN_TIME * 50.0f;
}

static void
StartSkydive(CPed *ped, bool lowDive)
{
	CPedData *pd = PED(ped);
	gSkydiving = true;
	gSkydivePed = ped;
	gSkyVel = PVEC(PHYS(ped)->m_vecMoveSpeed);
	ClearEntry();

	// A low dive starts out upright from the jump and turns into the entry pose on the way down
	gSkyLowDive = lowDive;
	gSkyPitch = 0.0f;
	gEntryPitch = 0.0f;

	ClearPlayerActions(ped);
	Ped_SetPedState((CEntity*)ped, PED_IDLE);
	pd->m_fRotationDest = pd->m_fRotationCur;
	FadeOutPedAnims(ped);
	gSwimAnim = -1;
	SetModeAnim(ped, ASSOCGRP_SKYDIVE, lowDive ? ANIM_SKYDIVE_ACCEL : ANIM_SKYDIVE, lowDive ? 8.0f : 4.0f);
	Ped_RemoveWeaponModel(ped, -1);
}

static bool
ProcessSkydive(CPed *ped, CPad *pad)
{
	CPedData *pd = PED(ped);
	CPhysicalData *ph = PHYS(ped);
	float ts = *Timer_GetTimeStep();
	float leftRight = 0.0f, upDown = 0.0f, waterZ, drop;
	int i;

	// Something else took the ped over (damage, a script, a vehicle)
	if (!PedCanUseModes(ped) || pd->m_nPedState > PED_STATES_NO_AI || pd->bIsInTheAir) {
		LeaveSkydive(ped, false);
		return false;
	}

	// Landed on something or reached the water
	if (pd->bIsStanding || ph->bIsInWater) {
		LeaveSkydive(ped, !pd->bIsStanding);
		return false;
	}

	// A low dive goes on as long as its flight still ends in the water, a free fall gets ready to go into open water a little before reaching it
	bool wasEntry = gSkyEntry;
	if (gSkyLowDive) {
		// A low dive flies freely under whatever gravity pulls on it, too slow for the air to matter
		gSkyVel = VAdd(gSkyVel, VScale(GravityAt(ped, POS(ped)), ts));

		if (!PredictWaterLanding(ped, POS(ped), gSkyVel, &gDiveStepsLeft, &drop)) {
			gNoLowDive = true;
			LeaveSkydive(ped, true);
			return false;
		}
		gSkyEntry = true;
	} else {
		gSkyEntry = PlayerSwim_CanSwim(ped) && WaterBelowWithin(ped, Max(4.0f, -gSkyVel.z * SKYDIVE_ENTRY_TIME * 50.0f), &waterZ);
	}
	if (gSkyEntry && !wasEntry)
		PrepareEntryPoses(ped);

	// Hand over to the normal fall a bit before hitting the ground or water that can't be swum in
	if (!gSkyEntry && !DropIsClear(ped, 4.0f + Max(-gSkyVel.z, 0.0f) * 8.0f)) {
		LeaveSkydive(ped, true);
		return false;
	}

	if (pad && !Pad_ArePlayerControlsDisabled(pad)) {
		leftRight = Pad_GetPedWalkLeftRight(pad) / 128.0f;
		upDown = Pad_GetPedWalkUpDown(pad) / 128.0f;
	}

	// Turn with the stick, right turns clockwise, a low dive is too short for it and would only spin
	float heading = pd->m_fRotationCur;
	if (!gSkyLowDive)
		heading = General_LimitRadianAngle(heading - leftRight * SKYDIVE_TURN_RATE * ts);
	pd->m_fRotationCur = heading;
	pd->m_fRotationDest = heading;

	// Pick the anim from the stick
	float dive = Clampf(-upDown, 0.0f, 1.0f);
	float flat = Clampf(upDown, 0.0f, 1.0f);
	if (gSkyEntry)
		SetModeAnim(ped, ASSOCGRP_SKYDIVE, ANIM_SKYDIVE_ACCEL, 4.0f);
	else if (leftRight < -0.3f)
		SetModeAnim(ped, ASSOCGRP_SKYDIVE, ANIM_SKYDIVE_L, 4.0f);
	else if (leftRight > 0.3f)
		SetModeAnim(ped, ASSOCGRP_SKYDIVE, ANIM_SKYDIVE_R, 4.0f);
	else if (dive > 0.3f)
		SetModeAnim(ped, ASSOCGRP_SKYDIVE, ANIM_SKYDIVE_ACCEL, 4.0f);
	else
		SetModeAnim(ped, ASSOCGRP_SKYDIVE, ANIM_SKYDIVE, 4.0f);

	// Going into the water head first when diving, feet first when pulling back and folded at the waist otherwise
	if (gSkyEntry)
		gEntryType = dive > 0.3f ? ENTRY_DIVE : (flat > 0.3f ? ENTRY_PENCIL : ENTRY_PIKE);

	// Take the chosen entry pose, or give the poses back up when the water is no longer below,
	// a low dive spreads it over the flight so that it's complete just before reaching the water
	float entryRate = 1.0f - powf(SKYDIVE_ENTRY_RATE, ts);
	if (gSkyLowDive)
		entryRate = Min(1.0f, ts / Max(gDiveStepsLeft - DIVE_POSE_LEAD, ts));
	float entryTotal = 0.0f;
	for (i = 0; i < NUM_ENTRIES; i++) {
		float target = gSkyEntry && i == gEntryType ? 1.0f : 0.0f;
		gEntryWeight[i] += (target - gEntryWeight[i]) * entryRate;
		entryTotal += gEntryWeight[i];
	}

	// Tilt the body head down while tracking forward, back while pulling back, flat otherwise, a low dive stays upright outside of its entry pose
	if (gSkyLowDive) {
		// The flat free fall body only needs standing up as far as it has replaced the upright jump or fall anim,
		// or the jump would be tipped onto its back while it blends out
		gSkyPitch = SKYDIVE_ENTRY_UPRIGHT * Clampf(AnimBlendOf(ped, ANIM_SKYDIVE_ACCEL), 0.0f, 1.0f);
	} else {
		// Tracking holds an angle of attack to the airflow like a real tracker, so it dives while the fall is still steep and
		// flattens out as the forward speed builds, which turns the fall into forward speed much sooner than a fixed tilt
		float fwdSpeed = -sinf(heading) * gSkyVel.x + cosf(heading) * gSkyVel.y;
		float trackPitch = Clampf(atan2f(gSkyVel.z, fwdSpeed) + SKYDIVE_TRACK_AOA, SKYDIVE_TRACK_MAX_DIVE, 0.0f);
		float targetPitch = trackPitch * dive + SKYDIVE_BACK_PITCH * flat;
		gSkyPitch += (targetPitch - gSkyPitch) * (1.0f - powf(SKYDIVE_PITCH_RATE, ts));
	}

	// The entry poses turn the body head down, upright or slightly head down for the pike
	gEntryPitch = Clampf(1.0f - entryTotal, 0.0f, 1.0f) * gSkyPitch
		- gEntryWeight[ENTRY_DIVE] * SKYDIVE_ENTRY_UPRIGHT
		+ gEntryWeight[ENTRY_PENCIL] * SKYDIVE_ENTRY_UPRIGHT
		+ gEntryWeight[ENTRY_PIKE] * SKYDIVE_PIKE_PITCH;

	Placeable_SetOrientation(PLACE(ped), gEntryPitch, 0.0f, heading);

	// A free fall is pulled by whatever gravity there is and held back by the air on the body as it's now turned,
	// the stick only changes the body's shape and tilt
	if (!gSkyLowDive) {
		CVector acc = VAdd(GravityAt(ped, POS(ped)), BodyDrag(ped, gSkyVel));
		gSkyVel = VAdd(gSkyVel, VScale(acc, ts));
	}

	PVEC(ph->m_vecMoveSpeed) = gSkyVel;
	ApplyEntryPoses(ped);

	// The rushing air, the event's volume carries the airspeed so the sound can set its loudness and pitch
	DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_SHIRT_WIND_FLAP, VLen(gSkyVel));
	return true;
}

// ---- Swimming ----

// Water rings drawn flat on the surface, unlike the particles that always face the camera
#define SWIM_MAX_RIPPLES 24
#define RIPPLE_MAX_CELLS 12

typedef struct {
	float x, y;
	uint32 start, life;
	float size0, size1;
	uint8 r, g, b, a;
} SwimRipple;

static SwimRipple gRipples[SWIM_MAX_RIPPLES];
static int gNextRipple;

extern RwRaster *gpRainSplashRaster[];

static void
AddRipple(float x, float y, float size0, float size1, uint32 life, uint8 alpha)
{
	SwimRipple *ripple = &gRipples[gNextRipple];
	gNextRipple = (gNextRipple + 1) % SWIM_MAX_RIPPLES;

	ripple->x = x;
	ripple->y = y;
	ripple->start = *Timer_GetTimeInMilliseconds();
	ripple->life = life;
	ripple->size0 = size0;
	ripple->size1 = size1;

	// Same tint as the water circles of the game
	ripple->r = Clampf((0.5f * TimeCycle_GetDirectionalRed() + TimeCycle_GetAmbientRed()) * 255.0f, 0.0f, 255.0f);
	ripple->g = Clampf((0.5f * TimeCycle_GetDirectionalGreen() + TimeCycle_GetAmbientGreen()) * 255.0f, 0.0f, 255.0f);
	ripple->b = Clampf((0.5f * TimeCycle_GetDirectionalBlue() + TimeCycle_GetAmbientBlue()) * 255.0f, 0.0f, 255.0f);
	ripple->a = alpha;
}

static void
LeaveSwim(CPed *ped, bool stand, float groundZ)
{
	CPedData *pd = PED(ped);
	CPhysicalData *ph = PHYS(ped);
	gSwimState = SWIM_NONE;
	gSwimPed = nil;
	gSwimAnim = -1;
	gSwimPitch = 0.0f;
	ClearEntry();
	ENT(ped)->bUsesCollision = true;

	// Take the pitch off the ped
	Placeable_SetHeading(PLACE(ped), pd->m_fRotationCur);

	// Stand up on the ground and go back to the normal on foot anims
	if (stand && PedCanUseModes(ped) && Ped_IsPedInControl((CEntity*)ped)) {
		POS(ped).z = groundZ + FEET_OFFSET;
		PVEC(ph->m_vecMoveSpeed) = V3(gSwimVel.x, gSwimVel.y, 0.0f);
		pd->bIsStanding = true;
		pd->m_nMoveState = PEDMOVE_STILL;
		AnimManager_BlendAnimation(GetClump(ped), pd->m_animGroup, ANIM_STD_IDLE, 4.0f);
	}
	RestoreWeaponModel(ped);
}

// Splash and rings where a falling ped goes into the water
static void
AddEntrySplash(CPed *ped, float waterZ, float speedZ)
{
	CVector pos = V3(POS(ped).x, POS(ped).y, waterZ);
	CVector up = V3(0.0f, 0.0f, 0.1f);
	CRGBA color;
	color.r = (0.5f * TimeCycle_GetDirectionalRed() + TimeCycle_GetAmbientRed()) * 127.5f;
	color.g = (0.5f * TimeCycle_GetDirectionalBlue() + TimeCycle_GetAmbientBlue()) * 127.5f;
	color.b = (0.5f * TimeCycle_GetDirectionalGreen() + TimeCycle_GetAmbientGreen()) * 127.5f;
	color.a = General_GetRandomNumberInRangeFloat(48.0f, 96.0f);

	DMAudio_PlayOneShot(PHYS(ped)->m_audioEntityId, SOUND_SPLASH, 0.0f);
	ParticleObject_AddObjectFull(POBJECT_PED_WATER_SPLASH, &pos, &up, 0.0f, 200, &color, true);

	// Spray all around and bigger rings for a fall from high up
	if (speedZ < -0.2f) {
		CRGBA none = { .r = 0, .g = 0, .b = 0, .a = 0 };
		CVector zero = V3(0.0f, 0.0f, 0.0f);
		CVector sprayPos = V3(pos.x, pos.y, pos.z + 0.25f);
		ParticleObject_AddObjectFull(POBJECT_SPLASHES_AROUND, &sprayPos, &zero, 4.5f, 1500, &none, true);
	}
	float big = Clampf(-speedZ * 4.0f, 1.0f, 3.0f);
	AddRipple(pos.x, pos.y, 0.5f, 2.0f * big, 2000, 80);
	AddRipple(pos.x, pos.y, 0.3f, 3.2f * big, 2800, 50);
}

static void
StartSwim(CPed *ped, bool plunge)
{
	CPedData *pd = PED(ped);
	int32 state = pd->m_nPedState;

	// A free fall that got ready for the water goes in with its pose, its pitch and its anim
	bool entry = plunge && PlayerSwim_IsSkydiving(ped) && gSkyEntry;
	if (entry) {
		gSkydiving = false;
		gSkydivePed = nil;
		gSkyLowDive = false;
		gSkyEntry = false;
		gSkyPitch = 0.0f;
	} else {
		if (PlayerSwim_IsSkydiving(ped))
			LeaveSkydive(ped, false);
		ClearEntry();
	}
	gSwimEntry = entry;

	gSwimState = SWIM_SURFACE;
	gSwimPed = ped;
	gSwimPitch = entry ? gEntryPitch : 0.0f;
	gSwimAirLeft = SWIM_AIR_MAX;
	gDiveHold = 0.0f;
	gStrokeDir = 0;
	gSwimVel = PVEC(PHYS(ped)->m_vecMoveSpeed);

	// A fast fall keeps its speed and gets slowed down by the water, a slow one just stops at the surface
	if (plunge) {
		float waterZ = POS(ped).z;
		WaterAt(POS(ped), &waterZ);
		gSwimState = SWIM_PLUNGE;
		AddEntrySplash(ped, waterZ, gSwimVel.z);
	} else {
		gSwimVel.z = Clampf(gSwimVel.z, -0.1f, 0.05f);
	}

	ClearPlayerActions(ped);
	pd->bTryingToReachDryLand = false;
	pd->bIsStanding = false;

	// Keep getting to a boat, everything else becomes idle
	state = pd->m_nPedState;
	if (state != PED_SEEK_CAR && state != PED_SEEK_IN_BOAT && state != PED_ANSWER_MOBILE)
		Ped_SetPedState((CEntity*)ped, PED_IDLE);
	pd->m_fRotationDest = pd->m_fRotationCur;

	FadeOutPedAnims(ped);
	gSwimAnim = -1;
	if (!entry)
		SetModeAnim(ped, ASSOCGRP_SWIM, ANIM_SWIM_TREAD, 4.0f);
	Ped_RemoveWeaponModel(ped, -1);
}

static bool
CanStartSwim(CPed *ped)
{
	int32 state = PED(ped)->m_nPedState;
	if (!PlayerSwim_CanSwim(ped) || !PedCanUseModes(ped))
		return false;
	return state <= PED_STATES_NO_AI || state == PED_JUMP || state == PED_FALL || state == PED_GETUP;
}

bool
PlayerSwim_HandleSubmerged(CPed *ped)
{
	if (PlayerSwim_IsSwimming(ped))
		return true;
	if (!CanStartSwim(ped))
		return false;

	StartSwim(ped, false);
	return true;
}

bool
PlayerSwim_HandleWaterContact(CPed *ped)
{
	// The swimming moves the ped itself, the buoyancy and the damping of the game would only get in the way
	if (PlayerSwim_IsSwimming(ped))
		return true;

	// Falling in fast goes on under the water instead of stopping dead at the surface
	if (PVEC(PHYS(ped)->m_vecMoveSpeed).z < SWIM_PLUNGE_MIN_SPEED && !PED(ped)->bIsStanding && CanStartSwim(ped)) {
		StartSwim(ped, true);
		return true;
	}
	return false;
}

// Looks for a ledge in front of the ped that can be climbed onto, straight ahead first then a bit to the sides
static bool
FindClimbTarget(CPed *ped, float waterZ, CVector *target)
{
	static const float dists[] = { 0.7f, 1.0f, 1.3f };
	static const float angles[] = { 0.0f, 0.45f, -0.45f };
	CVector pos = POS(ped);
	int i;

	for (i = 0; i < ARRAY_SIZE(dists) * ARRAY_SIZE(angles); i++) {
		float heading = PED(ped)->m_fRotationCur + angles[i / ARRAY_SIZE(dists)];
		float dist = dists[i % ARRAY_SIZE(dists)];
		CVector probe = V3(pos.x - sinf(heading) * dist, pos.y + cosf(heading) * dist, waterZ + SWIM_CLIMB_MAX_HEIGHT + 0.5f);
		float groundZ;

		// The top of the ledge must be around the water level
		if (!GroundBelow(probe, waterZ - 0.5f, true, &groundZ))
			continue;
		if (groundZ < waterZ - 0.3f || groundZ > waterZ + SWIM_CLIMB_MAX_HEIGHT)
			continue;

		// There must be room to stand on it
		if (World_TestSphereAgainstWorld(V3(probe.x, probe.y, groundZ + 0.7f), 0.3f, (CEntity*)ped, true, true, false, true, false, false))
			continue;
		if (World_TestSphereAgainstWorld(V3(probe.x, probe.y, groundZ + 1.4f), 0.3f, (CEntity*)ped, true, true, false, true, false, false))
			continue;

		// And nothing in the way of getting over the edge
		CVector from = V3(pos.x, pos.y, groundZ + 1.2f);
		CVector to = V3(probe.x, probe.y, groundZ + 1.2f);
		if (!World_GetIsLineOfSightClearP(&from, &to, true, true, false, true, false, false, false))
			continue;

		*target = V3(probe.x, probe.y, groundZ + FEET_OFFSET);
		return true;
	}
	return false;
}

static void
StartClimb(CPed *ped, CVector target)
{
	CPedData *pd = PED(ped);
	gSwimState = SWIM_CLIMB;
	gClimbFrom = POS(ped);
	gClimbTo = target;
	gClimbTime = 0.0f;
	gClimbDuration = 0.6f + 0.25f * Max(0.0f, target.z - gClimbFrom.z);
	gSwimVel = V3(0.0f, 0.0f, 0.0f);
	ENT(ped)->bUsesCollision = false;

	// Face the ledge, it may be a bit to the side
	pd->m_fRotationCur = atan2f(-(target.x - gClimbFrom.x), target.y - gClimbFrom.y);
	pd->m_fRotationDest = pd->m_fRotationCur;

	CAnimBlendAssociation *assoc = SetModeAnim(ped, ASSOCGRP_SWIM, ANIM_SWIM_JUMPOUT, 8.0f);
	if (assoc) {
		AnimAssociation_Start(assoc, 0.0f);
		// Stretch the jump out over the lifting part of the climb
		assoc->speed = Clampf(assoc->hierarchy->totalLength / (gClimbDuration * 0.6f), 0.2f, 1.0f);
	}
}

static bool
ProcessClimb(CPed *ped)
{
	CPedData *pd = PED(ped);
	gClimbTime += Timer_GetTimeStepInSeconds();
	float t = gClimbTime / gClimbDuration;

	// Lift the ped up a bit above the ledge first, then over the edge and down onto it
	CVector pos;
	float lift = SmoothStep(t / 0.6f) * (gClimbTo.z + 0.15f - gClimbFrom.z) - SmoothStep((t - 0.6f) / 0.4f) * 0.15f;
	float across = SmoothStep((t - 0.35f) / 0.65f);
	pos.x = Lerpf(gClimbFrom.x, gClimbTo.x, across);
	pos.y = Lerpf(gClimbFrom.y, gClimbTo.y, across);
	pos.z = gClimbFrom.z + lift;
	POS(ped) = pos;
	PVEC(PHYS(ped)->m_vecMoveSpeed) = V3(0.0f, 0.0f, 0.0f);
	pd->bIsStanding = false;
	Placeable_SetHeading(PLACE(ped), pd->m_fRotationCur);

	if (t >= 1.0f) {
		POS(ped) = gClimbTo;
		LeaveSwim(ped, true, gClimbTo.z - FEET_OFFSET);
		return false;
	}
	return true;
}

// Small water rings around the ped while it swims at the surface
static void
AddSwimRipples(CPed *ped, float waterZ, bool moving)
{
	uint32 now = *Timer_GetTimeInMilliseconds();
	if (now < gRippleTime)
		return;
	gRippleTime = now + (moving ? 250 : 700);

	float x = POS(ped).x + General_GetRandomNumberInRangeFloat(-0.3f, 0.3f);
	float y = POS(ped).y + General_GetRandomNumberInRangeFloat(-0.3f, 0.3f);
	AddRipple(x, y, 0.4f, General_GetRandomNumberInRangeFloat(1.6f, 2.1f), moving ? 1500 : 2400, General_GetRandomNumberInRangeFloat(40.0f, 55.0f));
}

static bool
ProcessSwim(CPed *ped, CPad *pad)
{
	CPedData *pd = PED(ped);
	CPhysicalData *ph = PHYS(ped);
	float ts = Max(*Timer_GetTimeStep(), 0.01f);
	float waterZ = 0.0f, groundZ = 0.0f;
	int32 state = pd->m_nPedState;
	CVector pos = POS(ped);

	// Something else took the ped over (death, a vehicle, being knocked over), the climb turns the collision off itself
	if (PedLogic_DyingOrDead(pd) || pd->bInVehicle || pd->m_attachedTo || state > PED_STATES_NO_AI
		|| (!ENT(ped)->bUsesCollision && gSwimState != SWIM_CLIMB)) {
		LeaveSwim(ped, false, 0.0f);
		return false;
	}
	pd->bIsInTheAir = false;
	pd->bIsLanding = false;

	if (gSwimState == SWIM_CLIMB)
		return ProcessClimb(ped);

	// Out of the water, for instance moved by a script or a teleport, a plunge starts with only the feet in so it gets more room
	if (!WaterAt(pos, &waterZ) || pos.z > waterZ + (gSwimState == SWIM_PLUNGE ? FEET_OFFSET + 1.0f : 1.0f)) {
		LeaveSwim(ped, false, 0.0f);
		if (Ped_IsPedInControl((CEntity*)ped))
			AnimManager_BlendAnimation(GetClump(ped), pd->m_animGroup, ANIM_STD_IDLE, 4.0f);
		return false;
	}

	// Stand up once the water gets shallow, a plunge goes down to the bottom first
	if (gSwimState != SWIM_PLUNGE && GroundBelow(V3(pos.x, pos.y, Min(pos.z, waterZ) + 0.5f), pos.z - 3.0f, false, &groundZ) && waterZ - groundZ < SWIM_STAND_DEPTH) {
		LeaveSwim(ped, true, groundZ);
		return false;
	}

	// Keep heading to a boat the player wants to get into, the stick cancels it like on foot
	bool seekingCar = state == PED_SEEK_CAR || state == PED_SEEK_IN_BOAT;
	if (seekingCar && pad && !Pad_ArePlayerControlsDisabled(pad)) {
		if (Pad_GetTarget(pad) || Pad_GetLeftStickXJustDown(pad) || Pad_GetLeftStickYJustDown(pad) ||
			Pad_GetDPadUpJustDown(pad) || Pad_GetDPadDownJustDown(pad) || Pad_GetDPadLeftJustDown(pad) || Pad_GetDPadRightJustDown(pad)) {
			Ped_RestorePreviousState(ped);
			if (pd->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER || pd->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER)
				Ped_RestorePreviousObjective(ped);
			state = pd->m_nPedState;
			seekingCar = state == PED_SEEK_CAR || state == PED_SEEK_IN_BOAT;
		}
	}

	// States the swimming doesn't support become idle
	if (!seekingCar && state != PED_NONE && state != PED_IDLE && state != PED_ANSWER_MOBILE)
		Ped_SetPedState((CEntity*)ped, PED_IDLE);

	// Read the controls
	float leftRight = 0.0f, upDown = 0.0f;
	bool sprint = false, jump = false, duck = false;
	if (pad && !Pad_ArePlayerControlsDisabled(pad)) {
		leftRight = Pad_GetPedWalkLeftRight(pad);
		upDown = Pad_GetPedWalkUpDown(pad);
		sprint = Pad_GetSprint(pad);
		jump = Pad_JumpJustDown(pad);
		duck = Pad_DuckJustDown(pad);
	}

	// Work out where to swim, relative to the camera like on foot
	bool moving;
	float destHeading = pd->m_fRotationCur;
	if (seekingCar) {
		CVector seekPos = PVEC(pd->m_vecSeekPos);
		float dx = seekPos.x - pos.x, dy = seekPos.y - pos.y;
		moving = dx * dx + dy * dy > 0.3f * 0.3f;
		destHeading = pd->m_fRotationDest;
	} else if (gSwimState == SWIM_PLUNGE && gSwimEntry) {
		// Keep the heading of the dive, the stick held back for the feet first entry would turn the ped around
		moving = false;
	} else {
		moving = leftRight != 0.0f || upDown != 0.0f;
		if (moving)
			destHeading = General_LimitRadianAngle(General_GetRadianAngleBetweenPoints(0.0f, 0.0f, -leftRight, upDown) - Camera_GetOrientation());
	}
	float heading = PedLogic_TurnTowardsDest(pd->m_fRotationCur, destHeading, SWIM_TURN_RATE * ts);
	heading = General_LimitRadianAngle(heading);
	pd->m_fRotationCur = heading;
	pd->m_fRotationDest = heading;
	PLAYER(ped)->m_fMoveSpeed = 0.0f;
	pd->bIsStanding = false;
	if (pd->m_pWeaponModel)
		Ped_RemoveWeaponModel(ped, -1);

	float fwdX = -sinf(heading), fwdY = cosf(heading);
	float animSpeed = pd->m_vecAnimMoveDelta.y / ts;
	float k = powf(0.9f, ts);
	uint32 stepMs = Timer_GetTimeStepInMilliseconds();

	switch (gSwimState) {
		case SWIM_PLUNGE: {
			// Gravity and buoyancy on the part of the body that is under, with a body slightly lighter than water
			float feetDepth = waterZ - (pos.z - FEET_OFFSET);
			float submerged = Clampf(feetDepth / SWIM_BODY_HEIGHT, 0.0f, 1.0f);
			gSwimVel.z += GRAVITY * (submerged / SWIM_BODY_DENSITY - 1.0f) * ts;

			// Quadratic drag dv/dt = -k v^2, integrated exactly over the step as v / (1 + k v t), growing as the body goes in,
			// a body folded at the waist pushes more water than a straight one
			float mass = Max(ph->m_fMass, 30.0f);
			float pike = gSwimEntry ? gEntryWeight[ENTRY_PIKE] : 0.0f;
			float dragCdA = Lerpf(SWIM_DRAG_CD * SWIM_DRAG_AREA, SWIM_PIKE_DRAG_CD * SWIM_PIKE_DRAG_AREA, pike);
			float dragK = SWIM_WATER_DENSITY * dragCdA / (2.0f * mass) * Clampf(feetDepth / SWIM_DRAG_FULL_DEPTH, 0.0f, 1.0f);
			float speed = VLen(gSwimVel);
			if (speed > 0.0f) {
				float scale = 1.0f / (1.0f + dragK * speed * ts);
				gSwimVel.x *= scale;
				gSwimVel.y *= scale;
				gSwimVel.z *= scale;
			}

			// Stop on the bottom of shallow water, hitting it hard hurts like a fall
			bool onBottom = false;
			float bottomZ;
			if (gSwimVel.z < 0.0f && GroundBelow(pos, pos.z - FEET_OFFSET + gSwimVel.z * ts - 0.05f, true, &bottomZ)) {
				if (gSwimVel.z < SWIM_PLUNGE_HURT_SPEED) {
					float damage2;
					float damage = PedLogic_LandingDamage(0.0f, gSwimVel.z, &damage2);
					Ped_InflictDamage((CEntity*)ped, nil, WEAPONTYPE_FALL, damage, PEDPIECE_TORSO, 0);
				}
				gSwimVel.z = Min(0.0f, (bottomZ + FEET_OFFSET - pos.z) / ts);
				onBottom = true;
			}

			// A dive from a free fall holds its pose and pitch on the way down, a plain fall treads water
			if (gSwimEntry) {
				Placeable_SetOrientation(PLACE(ped), gSwimPitch, 0.0f, heading);
			} else {
				SetModeAnim(ped, ASSOCGRP_SWIM, ANIM_SWIM_TREAD, 2.0f);
				Placeable_SetHeading(PLACE(ped), heading);
			}
			gSwimAirLeft -= stepMs;

			// Swim again once the fall into the water is over, under the water if it went deep or the body is still tilted from the dive
			float topZ = waterZ - SWIM_DEPTH_TREAD;
			if (onBottom || VLen(gSwimVel) < SWIM_PLUNGE_END_SPEED || (gSwimVel.z > 0.0f && pos.z > topZ)) {
				if (pos.z < topZ - 0.3f || gSwimEntry) {
					gSwimState = SWIM_UNDER;
					if (!gSwimEntry)
						gSwimPitch = 0.0f;
					gDiveHold = 0.0f;
					gStrokeDir = 0;
					SetModeAnim(ped, ASSOCGRP_SWIM, ANIM_SWIM_GLIDE, 2.0f);
				} else {
					gSwimState = SWIM_SURFACE;
				}
			}
			break;
		}
		case SWIM_SURFACE: {
			// Tread water, breaststroke or front crawl with sprint
			if (moving)
				SetModeAnim(ped, ASSOCGRP_SWIM, sprint ? ANIM_SWIM_CRAWL : ANIM_SWIM_BREAST, 4.0f);
			else
				SetModeAnim(ped, ASSOCGRP_SWIM, ANIM_SWIM_TREAD, 4.0f);

			// Float lower while treading and higher while swimming fast
			float breast = AnimBlendOf(ped, ANIM_SWIM_BREAST), crawl = AnimBlendOf(ped, ANIM_SWIM_CRAWL);
			float tread = Clampf(1.0f - breast - crawl, 0.0f, 1.0f);
			float targetZ = waterZ - (SWIM_DEPTH_TREAD * tread + SWIM_DEPTH_BREAST * breast + SWIM_DEPTH_CRAWL * crawl);

			// The strokes push the ped along its heading
			gSwimVel.x = gSwimVel.x * k + fwdX * animSpeed * (1.0f - k);
			gSwimVel.y = gSwimVel.y * k + fwdY * animSpeed * (1.0f - k);
			float desiredVz = Clampf((targetZ - pos.z) * 0.1f, -0.03f, 0.03f);
			gSwimVel.z = desiredVz + (gSwimVel.z - desiredVz) * powf(0.85f, ts);

			Placeable_SetHeading(PLACE(ped), heading);
			gSwimAirLeft = Min(SWIM_AIR_MAX, gSwimAirLeft + 3.0f * stepMs);
			AddSwimRipples(ped, waterZ, moving);

			// Jump climbs out onto a ledge within reach and does nothing when there's none
			CVector climbTarget;
			if (jump && !seekingCar && FindClimbTarget(ped, waterZ, &climbTarget)) {
				StartClimb(ped, climbTarget);
			}
			// Crouch dives under
			else if (duck && !seekingCar) {
				gSwimState = SWIM_DIVE;
				CAnimBlendAssociation *assoc = SetModeAnim(ped, ASSOCGRP_SWIM, ANIM_SWIM_DIVE_UNDER, 8.0f);
				if (assoc)
					AnimAssociation_Start(assoc, 0.0f);
				DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_SPLASH, 0.0f);
			}
			break;
		}
		case SWIM_DIVE: {
			// Head down under the water as the dive anim plays
			CAnimBlendAssociation *assoc = RpAnimBlendClumpGetAssociation(GetClump(ped), ANIM_SWIM_DIVE_UNDER);
			float progress = assoc ? AnimAssociation_GetProgress(assoc) : 1.0f;
			gSwimVel.x = gSwimVel.x * powf(0.95f, ts) + fwdX * 0.02f * (1.0f - k);
			gSwimVel.y = gSwimVel.y * powf(0.95f, ts) + fwdY * 0.02f * (1.0f - k);
			gSwimVel.z = -0.09f * progress;
			Placeable_SetHeading(PLACE(ped), heading);
			gSwimAirLeft -= stepMs;

			if (progress >= 0.99f) {
				gSwimState = SWIM_UNDER;
				gSwimPitch = 0.0f;
				gDiveHold = SWIM_DIVE_HOLD;
				gStrokeDir = 0;
				SetModeAnim(ped, ASSOCGRP_SWIM, ANIM_SWIM_GLIDE, 4.0f);
			}
			break;
		}
		case SWIM_UNDER: {
			// Crouch strokes on down head first and jump straight up, again with each press
			if (duck && !seekingCar) {
				gDiveHold = SWIM_DIVE_HOLD;
				gStrokeDir = -1;
			} else if (jump && !seekingCar) {
				gDiveHold = SWIM_DIVE_HOLD;
				gStrokeDir = 1;
			}
			if (gDiveHold <= 0.0f)
				gStrokeDir = 0;
			bool stroking = moving || gStrokeDir != 0;

			// Swim strokes when the stick is held, faster with sprint, glide otherwise
			if (stroking) {
				CAnimBlendAssociation *assoc = SetModeAnim(ped, ASSOCGRP_SWIM, ANIM_SWIM_UNDER, 4.0f);
				if (assoc)
					assoc->speed = sprint ? 1.5f : 1.0f;
			} else {
				SetModeAnim(ped, ASSOCGRP_SWIM, ANIM_SWIM_GLIDE, 4.0f);
			}

			// Pitch follows the camera when swimming away from it, right after the dive or a stroke it keeps going down or up
			float targetPitch = 0.0f;
			gDiveHold -= Timer_GetTimeStepInSeconds();
			if (gDiveHold > 0.0f) {
				targetPitch = gStrokeDir > 0 ? SWIM_RISE_PITCH : SWIM_DIVE_PITCH;
			} else if (moving) {
				CVector camFront = *Camera_GetActiveCamFrontPtr();
				float camPitch = asinf(Clampf(camFront.z, -1.0f, 1.0f));
				float camHeading = atan2f(-camFront.x, camFront.y);
				float facing = Max(0.0f, cosf(General_LimitRadianAngle(heading - camHeading)));
				targetPitch = Clampf((camPitch + 0.1f) * facing, -1.2f, 1.2f);
			}
			gSwimPitch += (targetPitch - gSwimPitch) * (1.0f - powf(0.93f, ts));

			// Move along the pitched heading, drift up when gliding
			float cp = cosf(gSwimPitch), sp = sinf(gSwimPitch);
			CVector target = V3(fwdX * cp * animSpeed, fwdY * cp * animSpeed, sp * animSpeed);
			if (!stroking)
				target.z += SWIM_FLOAT_UP_SPEED;
			gSwimVel.x = gSwimVel.x * k + target.x * (1.0f - k);
			gSwimVel.y = gSwimVel.y * k + target.y * (1.0f - k);
			gSwimVel.z = gSwimVel.z * k + target.z * (1.0f - k);

			// Don't break through the surface from below
			float topZ = waterZ - SWIM_DEPTH_TREAD;
			if (pos.z + gSwimVel.z * ts > topZ)
				gSwimVel.z = (topZ - pos.z) / ts;

			Placeable_SetOrientation(PLACE(ped), gSwimPitch, 0.0f, heading);

			// Back to the surface once there and not heading down, a stroke up gets there before it's over,
			// the body tilted from a dive levels out first so that it doesn't snap flat
			if (pos.z > topZ - 0.15f && (gDiveHold <= 0.0f || gStrokeDir > 0) && (gSwimPitch > -0.1f || !stroking)
				&& (!gSwimEntry || fabsf(gSwimPitch) < 0.5f)) {
				gSwimState = SWIM_SURFACE;
				gSwimPitch = 0.0f;
				gDiveHold = 0.0f;
				gStrokeDir = 0;
				Placeable_SetHeading(PLACE(ped), heading);
				SetModeAnim(ped, ASSOCGRP_SWIM, moving ? ANIM_SWIM_BREAST : ANIM_SWIM_TREAD, 4.0f);
			}

			// Running out of breath hurts
			gSwimAirLeft -= stepMs;
			if (gSwimAirLeft <= 0.0f) {
				gSwimAirLeft = 0.0f;
				Ped_InflictDamage((CEntity*)ped, nil, WEAPONTYPE_DROWNING, rouz.drown_mul * 1.0f * ts, PEDPIECE_TORSO, 0);
			}
			break;
		}
	}

	// The pose the ped went into the water with gives way to the swimming anims once the plunge is over
	if (gSwimEntry) {
		if (gSwimState != SWIM_PLUNGE) {
			float fade = powf(SWIM_ENTRY_FADE_RATE, ts), total = 0.0f;
			int i;
			for (i = 0; i < NUM_ENTRIES; i++) {
				gEntryWeight[i] *= fade;
				total += gEntryWeight[i];
			}
			if (total < 0.01f)
				ClearEntry();
		}
		ApplyEntryPoses(ped);
	}

	if (gSwimState != SWIM_CLIMB)
		PVEC(ph->m_vecMoveSpeed) = gSwimVel;
	return true;
}

// Temporary report of entities leaving the world, for the debugging of the sector range crash
static FILE *gBadEntityFile;

void
PlayerSwim_ReportBadEntity(void *entity, float left, float top, float right, float bottom)
{
	static int reports;
	FILE *file;
	CEntityData *ed = ENT(entity);
	CMatrix *m = MAT(entity);
	CPed *player = (CPed*)FindPlayerPed();

	// Describe the entity, and the player in case it's related to the swimming or the free fall
	if (reports++ > 50)
		return;
	if (!gBadEntityFile)
		gBadEntityFile = fopen("bad_entity.log", "w");
	file = gBadEntityFile;
	if (!file)
		return;
	fprintf(file, "BAD ENTITY %p type=%d model=%d status=%d col=%d bounds=%.2f,%.2f,%.2f,%.2f pos=%.3f,%.3f,%.3f right=%.3f,%.3f,%.3f fwd=%.3f,%.3f,%.3f up=%.3f,%.3f,%.3f speed=%.3f,%.3f,%.3f turn=%.3f,%.3f,%.3f\n",
		entity, ed->m_type, ed->m_modelIndex, ed->m_status, ed->bUsesCollision, left, top, right, bottom, m->px, m->py, m->pz,
		m->rx, m->ry, m->rz, m->fx, m->fy, m->fz, m->ux, m->uy, m->uz,
		PHYS(entity)->m_vecMoveSpeed.x, PHYS(entity)->m_vecMoveSpeed.y, PHYS(entity)->m_vecMoveSpeed.z,
		PHYS(entity)->m_vecTurnSpeed.x, PHYS(entity)->m_vecTurnSpeed.y, PHYS(entity)->m_vecTurnSpeed.z);
	if (player)
		fprintf(file, "    isPlayer=%d isPlayerSurface=%d isPlayerCurSurface=%d swim=%d sky=%d playerPos=%.2f,%.2f,%.2f playerState=%d\n",
			entity == (void*)player, entity == (void*)PED(player)->m_pCurrentPhysSurface, entity == (void*)PED(player)->m_pCurSurface,
			gSwimState, gSkydiving, POS(player).x, POS(player).y, POS(player).z, PED(player)->m_nPedState);
	fflush(file);
}

bool
PlayerSwim_ProcessPlayer(CPed *ped, CPad *pad)
{
	// Forget the modes of a player ped that went away
	if (gSwimState != SWIM_NONE && gSwimPed != ped)
		gSwimState = SWIM_NONE;
	if (gSkydiving && gSkydivePed != ped)
		gSkydiving = false;

	if (gSwimState != SWIM_NONE)
		return ProcessSwim(ped, pad);
	if (gSkydiving)
		return ProcessSkydive(ped, pad);

	// A called off low dive can only start again after landing
	if (PED(ped)->bIsStanding || PHYS(ped)->bIsInWater)
		gNoLowDive = false;

	// Start the free fall when dropping from high up, or a low dive when a jump or a fall ends in water not far below
	if (CanStartSkydive(ped)) {
		StartSkydive(ped, false);
		return ProcessSkydive(ped, pad);
	}
	if (CanStartLowDive(ped)) {
		StartSkydive(ped, true);
		return ProcessSkydive(ped, pad);
	}
	return false;
}

void
PlayerSwim_ProcessCameraFilter(float camX, float camY, float camZ)
{
	CPed *player = (CPed*)FindPlayerPed();
	float waterZ;

	// Tint the view like the underwater boat camera when the camera is under water
	if (!player || !PlayerSwim_IsSwimming(player))
		return;
	if (!WaterAt(V3(camX, camY, camZ), &waterZ) || camZ >= waterZ)
		return;

	float r = TimeCycle_GetWaterRed(), g = TimeCycle_GetWaterGreen(), b = TimeCycle_GetWaterBlue();
	float lum = Camera_WaterLuminance(r, g, b);
	float f = lum > 10.0f ? 10.0f / lum : 1.0f;
	Camera_SetMotionBlur(r * f, g * f, b * f, 48, MOTION_BLUR_LIGHT_SCENE);
}

void
PlayerSwim_RenderRipples(void)
{
	static RwIm3DVertex verts[(RIPPLE_MAX_CELLS + 1) * (RIPPLE_MAX_CELLS + 1)];
	static RwImVertexIndex indices[RIPPLE_MAX_CELLS * RIPPLE_MAX_CELLS * 6];
	uint32 now = *Timer_GetTimeInMilliseconds();
	bool statesSet = false;
	RwUInt32 oldVertexAlpha = 0, oldDepthWrite = 0, oldFogColor = 0, oldSrcBlend = 0, oldDestBlend = 0, oldAddress = 0;
	CVector camPos;
	float camWaterZ;
	int i, gx, gy;

	// Rings seen from under the water would look like decals stuck to the surface
	Camera_GetPosition(&camPos);
	bool camUnder = WaterAt(camPos, &camWaterZ) && camPos.z < camWaterZ;

	// The round corona ring like the San Andreas water rings, the rain splash frames are drawn squashed for camera facing sprites
	RwRaster *ringRaster = gpCoronaTexture[CORONA_TYPE_RING] ? RwTextureGetRaster(gpCoronaTexture[CORONA_TYPE_RING]) : gpRainSplashRaster[4];

	// Near the camera a sparkle layer is drawn 5 cm above the wavy water, stay just above that
	float lift = 0.05f + 0.03f;

	for (i = 0; i < SWIM_MAX_RIPPLES; i++) {
		SwimRipple *ripple = &gRipples[i];
		if (ripple->life == 0)
			continue;
		if (now < ripple->start || now >= ripple->start + ripple->life) {
			ripple->life = 0;
			continue;
		}
		if (camUnder)
			continue;

		// Grow fast at first and fade out while slowing down
		float t = (float)(now - ripple->start) / ripple->life;
		float size = Lerpf(ripple->size0, ripple->size1, 1.0f - (1.0f - t) * (1.0f - t));
		uint8 alpha = ripple->a * (1.0f - t);
		if (alpha == 0)
			continue;

		// Additive like the San Andreas water rings since the texture has a black background,
		// with the fog going to black so that far away rings fade out instead of turning into fog coloured squares
		if (!statesSet) {
			RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &oldVertexAlpha);
			RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &oldDepthWrite);
			RwRenderStateGet(rwRENDERSTATEFOGCOLOR, &oldFogColor);
			RwRenderStateGet(rwRENDERSTATESRCBLEND, &oldSrcBlend);
			RwRenderStateGet(rwRENDERSTATEDESTBLEND, &oldDestBlend);
			RwRenderStateGet(rwRENDERSTATETEXTUREADDRESS, &oldAddress);
			RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
			RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
			RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
			RwRenderStateSet(rwRENDERSTATEFOGCOLOR, (void*)(uintptr)0);
			RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
			RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
			RwRenderStateSet(rwRENDERSTATETEXTURERASTER, ringRaster);
			RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
			statesSet = true;
		}

		// The drawn water's own vertices under the ring so that it lies on both of its waves everywhere,
		// the texture is clamped to its black edge outside of the ring's square
		int32 gx0, gy0, gx1, gy1;
		WaterLevel_GetWavyGridIndex(ripple->x - size, ripple->y - size, &gx0, &gy0);
		WaterLevel_GetWavyGridIndex(ripple->x + size, ripple->y + size, &gx1, &gy1);
		int cellsX = Min(gx1 + 1 - gx0, RIPPLE_MAX_CELLS), cellsY = Min(gy1 + 1 - gy0, RIPPLE_MAX_CELLS);
		int n = 0;
		bool wavy = true;
		for (gy = 0; gy <= cellsY && wavy; gy++) {
			for (gx = 0; gx <= cellsX; gx++) {
				CVector p;
				if (!WaterLevel_GetWavyVertex(gx0 + gx, gy0 + gy, &p)) {
					wavy = false;
					break;
				}
				RwIm3DVertexSetPos(&verts[n], p.x, p.y, p.z + lift);
				RwIm3DVertexSetU(&verts[n], (p.x - (ripple->x - size)) / (2.0f * size));
				RwIm3DVertexSetV(&verts[n], (p.y - (ripple->y - size)) / (2.0f * size));
				RwIm3DVertexSetRGBA(&verts[n], ripple->r, ripple->g, ripple->b, alpha);
				n++;
			}
		}

		// No ring over the flat water drawn far away, it would float above it
		if (!wavy)
			continue;

		// The same two triangles per cell as the water
		int m = 0;
		for (gy = 0; gy < cellsY; gy++) {
			for (gx = 0; gx < cellsX; gx++) {
				RwImVertexIndex a = gy * (cellsX + 1) + gx;
				RwImVertexIndex b = a + 1, c = a + cellsX + 1, d = c + 1;
				indices[m++] = a; indices[m++] = b; indices[m++] = d;
				indices[m++] = a; indices[m++] = d; indices[m++] = c;
			}
		}

		if (RwIm3DTransform(verts, n, nil, rwIM3D_VERTEXUV)) {
			RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, indices, m);
			RwIm3DEnd();
		}
	}

	// Restore the render states as they were
	if (statesSet) {
		RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)(uintptr)oldDepthWrite);
		RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)(uintptr)oldVertexAlpha);
		RwRenderStateSet(rwRENDERSTATEFOGCOLOR, (void*)(uintptr)oldFogColor);
		RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)(uintptr)oldSrcBlend);
		RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)(uintptr)oldDestBlend);
		RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)(uintptr)oldAddress);
	}
}
//- rouz edit (Claude)
