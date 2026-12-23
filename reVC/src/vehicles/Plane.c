//+ rouz edit (Claude)
// The planes and choppers flying on their paths, in C
#include "common.h"
#include "main.h"

#include "General.h"
#include "CutsceneMgr.h"
#include "CutsceneState.h"
#include "ModelIndices.h"
#include "FileMgr.h"
#include "Streaming.h"
#include "Replay.h"
#include "Camera.h"
#include "DMAudio.h"
#include "Wanted.h"
#include "Coronas.h"
#include "Particle.h"
#include "Explosion.h"
#include "World.h"
#include "HandlingMgr.h"
#include "Heli.h"
#include "Plane.h"
#include "PlaneMath.h"
#include "PlaneTrails.h"
#include "PlaneBanners.h"
#include "MemoryHeap.h"
#include "Pools.h" // rouz edit (ChatGPT)
#include "VehicleLogic.h"
#include "VehicleModelInfo.h"
#include "ClumpModelInfo.h"
#include "BaseModelInfo.h"
#include "ModelRegistry.h"
#include "PlayerPed.h"
#include "PlayerInfo.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "Physical.h"
#include "Timer.h"
#include "VectorMath.h"
#include "MatrixMath.h"
#include "WorkBuffer.h"
#include "SharedText.h"
#include <stdio.h>

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PLANE(e) ((CPlaneData*)((CVehicleStruct*)ENTCHK(e, ENTCHK_PLANE) + 1)) // rouz edit (Claude)

CPlaneNode *pPathNodes;
CPlaneNode *pPath2Nodes;
CPlaneNode *pPath3Nodes;
CPlaneNode *pPath4Nodes;
int32 NumPathNodes;
int32 NumPath2Nodes;
int32 NumPath3Nodes;
int32 NumPath4Nodes;
float TotalLengthOfFlightPath;
float TotalLengthOfFlightPath2;
float TotalLengthOfFlightPath3;
float TotalLengthOfFlightPath4;
float TotalDurationOfFlightPath;
float TotalDurationOfFlightPath2;
float TotalDurationOfFlightPath3;
float TotalDurationOfFlightPath4;
float LandingPoint;
float TakeOffPoint;
CPlaneInterpolationLine aPlaneLineBits[6];

float PlanePathPosition[3];
float OldPlanePathPosition[3];
float PlanePathSpeed[3];
float PlanePath2Position[5];
float PlanePath3Position[4];
float PlanePath2Speed[5];
float PlanePath3Speed[4];


enum
{
	CESNA_STATUS_NONE,	// doesn't even exist
	CESNA_STATUS_FLYING,
	CESNA_STATUS_DESTROYED,
	CESNA_STATUS_LANDED,
};

static CVector
InterpolatePlanePathPosition(CPlaneNode *nodes, int32 numNodes, float totalLength, bool loop, int32 node, int32 next, float f)
{
	// Delegate to the C implementation
	float out[3];
	PlaneMath_InterpolatePathPosition(nodes, numNodes, totalLength, loop, node, next, f, out);
	CVector v = { out[0], out[1], out[2] };
	return v;
}

// The entity's matrix times a vector, as CMatrix * CVector
static CVector
MatTimes(void *e, float x, float y, float z)
{
	VectorMath3 v = { x, y, z };
	VectorMath3 r = VectorMath_MatrixTimesVector((const float (*)[4])MAT(e)->f, v);
	CVector out = { r.x, r.y, r.z };
	return out;
}

static CVector
Cross(const float *a, const float *b)
{
	VectorMath3 va = { a[0], a[1], a[2] }, vb = { b[0], b[1], b[2] };
	VectorMath3 r = VectorMath_Cross(va, vb);
	CVector out = { r.x, r.y, r.z };
	return out;
}

static void
AddExplosionAt(const CVector *pos)
{
	Explosion_AddNative(nil, (CEntity*)FindPlayerPed(), EXPLOSION_HELI, pos, COLLISION_POINT_REF(*pos), 0, true, -1.0f);
}

int32 CesnaMissionStatus;
int32 CesnaMissionStartTime;
CPlane *pDrugRunCesna;
int32 DropOffCesnaMissionStatus;
int32 DropOffCesnaMissionStartTime;
CPlane *pDropOffCesna;

void
Plane_Init(CVehicle *veh, int32 id)
{
	VehicleModelInfoC *mi = (VehicleModelInfoC*)ModelRegistry_Get(id); // rouz edit (ChatGPT)
	CPhysicalData *ph = PHYS(veh);
	CPlaneData *pl = PLANE(veh);
	VEH(veh)->m_vehType = VEHICLE_TYPE_PLANE;
	VEH(veh)->pHandling = &mod_HandlingManager.HandlingData[(tVehicleType)mi->m_handlingId];
	Entity_SetModelIndex((CEntity*)veh, id);

	ph->m_fMass = 100000000.0f;
	ph->m_fTurnMass = 100000000.0f;
	ph->m_fAirResistance = 0.9994f;
	ph->m_fElasticity = 0.05f;

	ENT(veh)->bUsesCollision = true;
	ph->bInfiniteMass = true;
	ENT(veh)->bDrawFarAway = true;
	pl->m_bHasBeenHit = false;
	pl->m_bIsDrugRunCesna = false;
	pl->m_bIsDropOffCesna = false;
	pl->m_bTempPlane = false;
	pl->m_bHasCollisionVelocity = false; // rouz edit (ChatGPT)

	ENT(veh)->m_status = STATUS_PLANE;
	ENT(veh)->m_level = LEVEL_GENERIC;

	pl->m_isFarAway = false;
#ifdef CPLANE_ROTORS
	pl->m_fRotorRotation = 0.0f;
#endif
}

void
Plane_SetModelIndex(CVehicle *veh, uint32 id)
{
	Vehicle_SetModelIndexImpl(veh, id);
#ifdef CPLANE_ROTORS
	CPlaneData *pl = PLANE(veh);
	int i;
	for(i = 0; i < NUM_PLANE_NODES; i++)
		pl->m_aPlaneNodes[i] = nil;
	if(ENT(veh)->m_modelIndex == MI_CHOPPER){
		// This is surprisingly annoying...
		RwFrame *heliNodes[NUM_HELI_NODES];
		for(i = 0; i < NUM_HELI_NODES; i++)
			heliNodes[i] = nil;
		ClumpModelInfo_FillFrameArray((RpClump*)ENT(veh)->m_rwObject, heliNodes);
		pl->m_aPlaneNodes[PLANE_TOPROTOR] = heliNodes[HELI_TOPROTOR];
		pl->m_aPlaneNodes[PLANE_BACKROTOR] = heliNodes[HELI_BACKROTOR];
	}else
		ClumpModelInfo_FillFrameArray((RpClump*)ENT(veh)->m_rwObject, pl->m_aPlaneNodes);
#endif
}

// Destroys the LOD atomic and its frame
static void
DestroyAtomic(CVehicle *veh)
{
	RwObject *obj = (RwObject*)ENT(veh)->m_rwObject;
	if(RwObjectGetType(obj) == rpATOMIC){
		RwFrame *f = RpAtomicGetFrame((RpAtomic*)obj);
		RpAtomicDestroy((RpAtomic*)obj);
		RwFrameDestroy(f);
	}
}

void
Plane_DeleteRwObject(CVehicle *veh)
{
	CEntityData *e = ENT(veh);
	if(e->m_rwObject && RwObjectGetType((RwObject*)e->m_rwObject) == rpATOMIC){
		Matrix_Detach(MAT(veh));
		DestroyAtomic(veh);	// useless check
		e->m_rwObject = nil;
	}
	Entity_DeleteRwObjectImpl((CEntity*)veh);
}

// The explosion of a plane that was hit
static void
ProcessHitPlane(CVehicle *veh)
{
	CPlaneData *pl = PLANE(veh);
	CVector pos;
	int i;

	// BUG: since this is all based on frames, you can skip the explosion processing when you go into the menu
	if(ENT(veh)->m_modelIndex == MI_AIRTRAIN){
		int frm = (*Timer_GetFrameCounter()) - pl->m_nFrameWhenHit;
		if(frm == 20){
			static int nFrameGen;
			CRGBA colors[8];

			pos = MatTimes(veh, 0.0f, 0.0f, 0.0f);
			AddExplosionAt(&pos);

			colors[0] = (CRGBA){ .r = 0, .g = 0, .b = 0, .a = 255 };
			colors[1] = (CRGBA){ .r = 224, .g = 230, .b = 238, .a = 255 };
			colors[2] = (CRGBA){ .r = 224, .g = 230, .b = 238, .a = 255 };
			colors[3] = (CRGBA){ .r = 0, .g = 0, .b = 0, .a = 255 };
			colors[4] = (CRGBA){ .r = 224, .g = 230, .b = 238, .a = 255 };
			colors[5] = (CRGBA){ .r = 0, .g = 0, .b = 0, .a = 255 };
			colors[6] = (CRGBA){ .r = 0, .g = 0, .b = 0, .a = 255 };
			colors[7] = (CRGBA){ .r = 224, .g = 230, .b = 238, .a = 255 };

			CVector dir;
			for(i = 0; i < 40; i++){
				dir.x = General_GetRandomNumberInRangeFloat(-2.0f, 2.0f);
				dir.y = General_GetRandomNumberInRangeFloat(-2.0f, 2.0f);
				dir.z = General_GetRandomNumberInRangeFloat(0.0f, 2.0f);
				int rotSpeed = General_GetRandomNumberInRangeInt(10, 30);
				if(General_GetRandomNumber() & 1)
					rotSpeed = -rotSpeed;
				int f = ++nFrameGen & 3;
				CVector at = MatTimes(veh, 0.0f, 0.0f, 0.0f);
				float size = General_GetRandomNumberInRangeFloat(0.1f, 1.0f);
				Particle_AddParticleColour(PARTICLE_HELI_DEBRIS, &at, &dir,
					nil, size,
					&colors[nFrameGen&7], rotSpeed, 0, f, 0);
			}
		}
		if(frm >= 40 && frm <= 80 && frm & 1){
			if(frm & 1){
				pos.x = ((General_GetRandomNumber() & 0x3F) - 32) * 0.2f;
				pos.z = ((General_GetRandomNumber() & 0x3F) - 32) * 0.2f;
				pos.y = frm - 40;
				pos = MatTimes(veh, pos.x, pos.y, pos.z);
			}else{
				pos.x = ((General_GetRandomNumber() & 0x3F) - 32) * 0.2f;
				pos.z = ((General_GetRandomNumber() & 0x3F) - 32) * 0.2f;
				pos.y = 40 - frm;
				pos = MatTimes(veh, pos.x, pos.y, pos.z);
			}
			AddExplosionAt(&pos);
		}
		if(frm == 60)
			ENT(veh)->bRenderScorched = true;
		if(frm == 82){
			Camera_SetFadeColour(255, 255, 255);
			Camera_Fade(0.0f, FADE_OUT);
			Camera_ProcessFade();
			Camera_Fade(1.0f, FADE_IN);
			Entity_FlagToDestroyWhenNextProcessed((CEntity*)veh);
		}
	}else{
		int frm = (*Timer_GetFrameCounter()) - pl->m_nFrameWhenHit;
		if(frm == 20){
			static int nFrameGen;
			CRGBA colors[8];

			pos = MatTimes(veh, 0.0f, 0.0f, 0.0f);
			AddExplosionAt(&pos);

			colors[0] = (CRGBA){ .r = 0, .g = 0, .b = 0, .a = 255 };
			colors[1] = (CRGBA){ .r = 224, .g = 230, .b = 238, .a = 255 };
			colors[2] = (CRGBA){ .r = 224, .g = 230, .b = 238, .a = 255 };
			colors[3] = (CRGBA){ .r = 0, .g = 0, .b = 0, .a = 255 };
			colors[4] = (CRGBA){ .r = 252, .g = 66, .b = 66, .a = 255 };
			colors[5] = (CRGBA){ .r = 0, .g = 0, .b = 0, .a = 255 };
			colors[6] = (CRGBA){ .r = 0, .g = 0, .b = 0, .a = 255 };
			colors[7] = (CRGBA){ .r = 252, .g = 66, .b = 66, .a = 255 };

			CVector dir;
			for(i = 0; i < 40; i++){
				dir.x = General_GetRandomNumberInRangeFloat(-2.0f, 2.0f);
				dir.y = General_GetRandomNumberInRangeFloat(-2.0f, 2.0f);
				dir.z = General_GetRandomNumberInRangeFloat(0.0f, 2.0f);
				int rotSpeed = General_GetRandomNumberInRangeFloat(30.0f, 20.0f);
				if(General_GetRandomNumber() & 1)
					rotSpeed = -rotSpeed;
				int f = ++nFrameGen & 3;
				CVector at = MatTimes(veh, 0.0f, 0.0f, 0.0f);
				float size = General_GetRandomNumberInRangeFloat(0.1f, 1.0f);
				Particle_AddParticleColour(PARTICLE_HELI_DEBRIS, &at, &dir,
					nil, size,
					&colors[nFrameGen&7], rotSpeed, 0, f, 0);
			}
		}
		if(frm >= 40 && frm <= 60 && frm & 1){
			if(frm & 1){
				pos.x = ((General_GetRandomNumber() & 0x3F) - 32) * 0.1f;
				pos.z = ((General_GetRandomNumber() & 0x3F) - 32) * 0.1f;
				pos.y = (frm - 40)*0.3f;
				pos = MatTimes(veh, pos.x, pos.y, pos.z);
			}else{
				pos.x = ((General_GetRandomNumber() & 0x3F) - 32) * 0.1f;
				pos.z = ((General_GetRandomNumber() & 0x3F) - 32) * 0.1f;
				pos.y = (40 - frm)*0.3f;
				pos = MatTimes(veh, pos.x, pos.y, pos.z);
			}
			AddExplosionAt(&pos);
		}
		if(frm == 30)
			ENT(veh)->bRenderScorched = true;
		if(frm == 62){
			Camera_SetFadeColour(200, 200, 200);
			Camera_Fade(0.0f, FADE_OUT);
			Camera_ProcessFade();
			Camera_Fade(1.0f, FADE_IN);
			if(pl->m_bIsDrugRunCesna){
				CesnaMissionStatus = CESNA_STATUS_DESTROYED;
				pDrugRunCesna = nil;
			}
			if(pl->m_bIsDropOffCesna){
				DropOffCesnaMissionStatus = CESNA_STATUS_DESTROYED;
				pDropOffCesna = nil;
			}
			Entity_FlagToDestroyWhenNextProcessed((CEntity*)veh);
		}
	}
}

// Places the plane between its rear and front path points, oriented along the path, and sets its speed
static void
PlaceOnPath(CVehicle *veh, const CVector *posRear, const CVector *posFront, const CVector *posFront2, float pitch, bool roll, float height, float pathSpeed)
{
	CMatrix *m = MAT(veh);
	CPhysicalData *ph = PHYS(veh);

	// Now set matrix
	m->px = (posRear->x + posFront->x) / 2.0f;
	m->py = (posRear->y + posFront->y) / 2.0f;
	m->pz = (posRear->z + posFront->z) / 2.0f;
	m->pz += height;

	// Delegate the orientation along the path to the C implementation
	CVector fwd, right, up;
	PlaneMath_PathOrientation(posFront, posRear, posFront2, pitch, roll, &fwd, &right, &up);
	m->rx = right.x; m->ry = right.y; m->rz = right.z;
	m->ux = up.x; m->uy = up.y; m->uz = up.z;
	m->fx = fwd.x; m->fy = fwd.y; m->fz = fwd.z;

	// Set speed
	ph->m_vecMoveSpeed.x = fwd.x*pathSpeed/60.0f;
	ph->m_vecMoveSpeed.y = fwd.y*pathSpeed/60.0f;
	ph->m_vecMoveSpeed.z = fwd.z*pathSpeed/60.0f;
	PLANE(veh)->m_fSpeed = pathSpeed/60.0f;
	ph->m_vecTurnSpeed.x = 0.0f;
	ph->m_vecTurnSpeed.y = 0.0f;
	ph->m_vecTurnSpeed.z = 0.0f;

	CVector camPos;
	Camera_GetPosition(&camPos);
	float dx = posFront->x - camPos.x;
	float dy = posFront->y - camPos.y;
	PLANE(veh)->m_isFarAway = !(dx*dx + dy*dy < 300.0f*300.0f);
}

// There's a LOT of copy and paste in here. Maybe this could be refactored somehow
void
Plane_ProcessControl(CVehicle *veh)
{
	CEntityData *e = ENT(veh);
	CPhysicalData *ph = PHYS(veh);
	CPlaneData *pl = PLANE(veh);
	CMatrix *m = MAT(veh);

	if(Replay_IsPlayingBack()) // rouz edit (ChatGPT)
		return;

	e->bHasContacted = false;
	e->bIsInSafePosition = false;
	e->bWasPostponed = false;
	e->bHasHitWall = false;
	ph->m_nCollisionRecords = 0;
	e->bHasCollided = false;
	ph->m_nDamagePieceType = 0;
	ph->m_fDamageImpulse = 0.0f;
	ph->m_pDamageEntity = nil;

	// A detached copy of the matrix, as the CMatrix copy constructor makes
	CMatrix previousCollisionMatrix;
	previousCollisionMatrix.m_attachment = nil;
	previousCollisionMatrix.m_hasRwMatrix = false;
	Matrix_Assign(&previousCollisionMatrix, m);
	bool hadCollisionVelocity = pl->m_bHasCollisionVelocity;
	bool updatedCollisionMatrix = false;

	if(e->m_modelIndex == MI_AIRTRAIN){
		if(m->pz > 100.0f)
			// Enter the C plane-trail algorithm with the original input capture
			PlaneTrails_RegisterPointVector(&m->px, pl->m_nPlaneId);
	}else if(e->m_modelIndex == MI_DEADDODO)
		// Enter the C plane-banner algorithm with the original input capture
		PlaneBanners_RegisterPointVector(&m->px, pl->m_nPlaneId);

	// Explosion
	if(pl->m_bHasBeenHit)
		ProcessHitPlane(veh);

	// Update plane position and speed
	if(e->m_modelIndex == MI_AIRTRAIN || !pl->m_isFarAway || (((*Timer_GetFrameCounter()) + e->m_randomSeed) & 7) == 0){
		updatedCollisionMatrix = true; // rouz edit (ChatGPT)
		if(e->m_modelIndex == MI_AIRTRAIN){
			float pathPositionRear = PlanePathPosition[pl->m_nPlaneId] - 30.0f;
			if(pathPositionRear < 0.0f)
				pathPositionRear += TotalLengthOfFlightPath;
			float pathPosition = pathPositionRear + 30.0f;

			// Delegate the pitch of the airtrain to the C implementation
			float pitch = PlaneMath_AirtrainPitch(pathPosition, TakeOffPoint, LandingPoint);

			// Advance current node to appropriate position
			// Delegate the search of the segment of the path to the C implementation
			int nextTrackNode;
			float f;
			int curNode = pl->m_nCurPathNode;
			PlaneMath_LocatePathNode(pPathNodes, NumPathNodes, TotalLengthOfFlightPath, &curNode, pathPositionRear, &nextTrackNode, &f);
			pl->m_nCurPathNode = curNode;
			bool bothOnGround = pPathNodes[pl->m_nCurPathNode].bOnGround && pPathNodes[nextTrackNode].bOnGround;
			if(PlanePathPosition[pl->m_nPlaneId] >= LandingPoint && OldPlanePathPosition[pl->m_nPlaneId] < LandingPoint)
				DMAudio_PlayOneShot(ph->m_audioEntityId, SOUND_PLANE_ON_GROUND, 0.0f);
			CVector posRear = InterpolatePlanePathPosition(pPathNodes, NumPathNodes, TotalLengthOfFlightPath, true, pl->m_nCurPathNode, nextTrackNode, f); // rouz edit (ChatGPT)

			// Same for the front
			float pathPositionFront = pathPositionRear + 60.0f;
			if(pathPositionFront > TotalLengthOfFlightPath)
				pathPositionFront -= TotalLengthOfFlightPath;
			int curPathNodeFront = pl->m_nCurPathNode;
			int nextPathNodeFront;
			PlaneMath_LocatePathNode(pPathNodes, NumPathNodes, TotalLengthOfFlightPath, &curPathNodeFront, pathPositionFront, &nextPathNodeFront, &f);
			CVector posFront = InterpolatePlanePathPosition(pPathNodes, NumPathNodes, TotalLengthOfFlightPath, true, curPathNodeFront, nextPathNodeFront, f); // rouz edit (ChatGPT)

			// And for another point 60 units in front of the plane, used to calculate roll
			float pathPositionFront2 = pathPositionFront + 60.0f;
			if(pathPositionFront2 > TotalLengthOfFlightPath)
				pathPositionFront2 -= TotalLengthOfFlightPath;
			int curPathNodeFront2 = pl->m_nCurPathNode;
			int nextPathNodeFront2;
			PlaneMath_LocatePathNode(pPathNodes, NumPathNodes, TotalLengthOfFlightPath, &curPathNodeFront2, pathPositionFront2, &nextPathNodeFront2, &f);
			CVector posFront2 = InterpolatePlanePathPosition(pPathNodes, NumPathNodes, TotalLengthOfFlightPath, true, curPathNodeFront2, nextPathNodeFront2, f); // rouz edit (ChatGPT)

			PlaceOnPath(veh, &posRear, &posFront, &posFront2, pitch, !bothOnGround, 4.3f, PlanePathSpeed[pl->m_nPlaneId]);
		}else{
			float planePathPosition;
			float totalLengthOfFlightPath;
			CPlaneNode *pathNodes;
			float planePathSpeed;
			int numPathNodes;
			bool planePathLoops; // rouz edit (ChatGPT)

			if(e->m_modelIndex == MI_CHOPPER){
				planePathPosition = PlanePath3Position[pl->m_nPlaneId];
				totalLengthOfFlightPath = TotalLengthOfFlightPath3;
				pathNodes = pPath3Nodes;
				planePathSpeed = PlanePath3Speed[pl->m_nPlaneId];
				numPathNodes = NumPath3Nodes;
				planePathLoops = false; // rouz edit (ChatGPT)
			}else{
				planePathPosition = PlanePath2Position[pl->m_nPlaneId];
				totalLengthOfFlightPath = TotalLengthOfFlightPath2;
				pathNodes = pPath2Nodes;
				planePathSpeed = PlanePath2Speed[pl->m_nPlaneId];
				numPathNodes = NumPath2Nodes;
				planePathLoops = true; // rouz edit (ChatGPT)
			}

			// Advance current node to appropriate position
			float pathPositionRear = planePathPosition - 10.0f;
			if(pathPositionRear < 0.0f)
				pathPositionRear += totalLengthOfFlightPath;
			// Delegate the search of the segment of the path to the C implementation
			int nextTrackNode;
			float f;
			int curNode = pl->m_nCurPathNode;
			PlaneMath_LocatePathNode(pathNodes, numPathNodes, totalLengthOfFlightPath, &curNode, pathPositionRear, &nextTrackNode, &f);
			pl->m_nCurPathNode = curNode;
			CVector posRear = InterpolatePlanePathPosition(pathNodes, numPathNodes, totalLengthOfFlightPath, planePathLoops, pl->m_nCurPathNode, nextTrackNode, f); // rouz edit (ChatGPT)

			// Same for the front
			float pathPositionFront = pathPositionRear + 20.0f;
			if(pathPositionFront > totalLengthOfFlightPath)
				pathPositionFront -= totalLengthOfFlightPath;
			int curPathNodeFront = pl->m_nCurPathNode;
			int nextPathNodeFront;
			PlaneMath_LocatePathNode(pathNodes, numPathNodes, totalLengthOfFlightPath, &curPathNodeFront, pathPositionFront, &nextPathNodeFront, &f);
			CVector posFront = InterpolatePlanePathPosition(pathNodes, numPathNodes, totalLengthOfFlightPath, planePathLoops, curPathNodeFront, nextPathNodeFront, f); // rouz edit (ChatGPT)

			// And for another point 30 units in front of the plane, used to calculate roll
			float pathPositionFront2 = pathPositionFront + 30.0f;
			if(pathPositionFront2 > totalLengthOfFlightPath)
				pathPositionFront2 -= totalLengthOfFlightPath;
			int curPathNodeFront2 = pl->m_nCurPathNode;
			int nextPathNodeFront2;
			PlaneMath_LocatePathNode(pathNodes, numPathNodes, totalLengthOfFlightPath, &curPathNodeFront2, pathPositionFront2, &nextPathNodeFront2, &f);
			CVector posFront2 = InterpolatePlanePathPosition(pathNodes, numPathNodes, totalLengthOfFlightPath, planePathLoops, curPathNodeFront2, nextPathNodeFront2, f); // rouz edit (ChatGPT)

			PlaceOnPath(veh, &posRear, &posFront, &posFront2, 0.0f, true, 1.0f, planePathSpeed);
		}
	}

	if(updatedCollisionMatrix){
		if(hadCollisionVelocity && (*Timer_GetTimeStep()) > 0.0f){
			float invTimeStep = 1.0f/(*Timer_GetTimeStep());
			ph->m_vecMoveSpeed.x = (m->px - previousCollisionMatrix.px) * invTimeStep;
			ph->m_vecMoveSpeed.y = (m->py - previousCollisionMatrix.py) * invTimeStep;
			ph->m_vecMoveSpeed.z = (m->pz - previousCollisionMatrix.pz) * invTimeStep;
			CVector cr = Cross(&previousCollisionMatrix.rx, &m->rx);
			CVector cf = Cross(&previousCollisionMatrix.fx, &m->fx);
			CVector cu = Cross(&previousCollisionMatrix.ux, &m->ux);
			float s = 0.5f * invTimeStep;
			ph->m_vecTurnSpeed.x = (cr.x + cf.x + cu.x) * s;
			ph->m_vecTurnSpeed.y = (cr.y + cf.y + cu.y) * s;
			ph->m_vecTurnSpeed.z = (cr.z + cf.z + cu.z) * s;
		}
		pl->m_bHasCollisionVelocity = true;
	}
	Matrix_Destruct(&previousCollisionMatrix);

	Matrix_UpdateRW(m);
	Entity_UpdateRwFrame((CEntity*)veh);
	Physical_RemoveAndAddImpl((CEntity*)veh); // rouz edit (ChatGPT)

	// Handle streaming and such
	VehicleModelInfoC *mi = (VehicleModelInfoC*)ModelRegistry_Get(e->m_modelIndex); // rouz edit (ChatGPT)
	if(pl->m_isFarAway){
		// Switch to LOD model
		if(e->m_rwObject && RwObjectGetType((RwObject*)e->m_rwObject) == rpCLUMP){
			Plane_DeleteRwObject(veh);
			if(mi->m_planeLodId != -1){
				PUSH_MEMID(MEMID_WORLD);
				e->m_rwObject = ModelInfo_CreateInstance(ModelRegistry_Get(mi->m_planeLodId)); // rouz edit (ChatGPT)
				POP_MEMID();
				if(e->m_rwObject)
					Matrix_AttachRW(m, RwFrameGetMatrix(RpAtomicGetFrame((RpAtomic*)e->m_rwObject)), false);
			}
		}
	}else if(Streaming_HasModelLoaded(e->m_modelIndex)){ // rouz edit (ChatGPT)
		if(e->m_rwObject && RwObjectGetType((RwObject*)e->m_rwObject) == rpATOMIC){
			// Get rid of LOD model
			Matrix_Detach(m);
			if(e->m_rwObject){	// useless check
				DestroyAtomic(veh);	// useless check
				e->m_rwObject = nil;
			}
		}
		// Set high detail model
		if(e->m_rwObject == nil){
			int id = e->m_modelIndex;
			e->m_modelIndex = -1;
			Entity_SetModelIndex((CEntity*)veh, id);
		}
	}else{
		Streaming_RequestModel(e->m_modelIndex, STREAMFLAGS_DEPENDENCY); // rouz edit (ChatGPT)
	}
}

void
Plane_ProcessCollision(CVehicle *veh)
{
	CPhysicalData *ph = PHYS(veh);
	CMatrix savedMatrix;
	savedMatrix.m_attachment = nil;
	savedMatrix.m_hasRwMatrix = false;
	Matrix_Assign(&savedMatrix, MAT(veh));
	PhysicalVec savedMoveSpeed = ph->m_vecMoveSpeed;
	PhysicalVec savedTurnSpeed = ph->m_vecTurnSpeed;
	PhysicalVec savedMoveFriction = ph->m_vecMoveFriction;
	PhysicalVec savedTurnFriction = ph->m_vecTurnFriction;

	Physical_CheckCollisionImpl((CEntity*)veh);

	Matrix_Assign(MAT(veh), &savedMatrix);
	ph->m_vecMoveSpeed = savedMoveSpeed;
	ph->m_vecTurnSpeed = savedTurnSpeed;
	ph->m_vecMoveFriction = savedMoveFriction;
	ph->m_vecTurnFriction = savedTurnFriction;
	ENT(veh)->bIsStuck = false;
	ENT(veh)->bIsInSafePosition = true;
	Physical_RemoveAndAddImpl((CEntity*)veh);
	Matrix_Destruct(&savedMatrix);
}

#ifdef CPLANE_ROTORS
// Spins a rotor frame around one of its axes, keeping its position
static void
SpinRotor(RwFrame *frame, float angle, bool aroundZ)
{
	CMatrix mat;
	mat.m_attachment = nil;
	mat.m_hasRwMatrix = false;
	Matrix_Attach(&mat, RwFrameGetMatrix(frame), false);
	float px = mat.px, py = mat.py, pz = mat.pz;
	if(aroundZ)
		MatrixMath_SetRotateZOnly(mat.f, angle);
	else
		MatrixMath_SetRotateXOnly(mat.f, angle);
	mat.px = 0.0f;
	mat.py = 0.0f;
	mat.pz = 0.0f;
	mat.px += px;
	mat.py += py;
	mat.pz += pz;
	Matrix_UpdateRW(&mat);
	Matrix_Destruct(&mat);
}
#endif

void
Plane_PreRender(CVehicle *veh)
{
	VehicleModelInfoC *mi = (VehicleModelInfoC*)ModelRegistry_Get(ENT(veh)->m_modelIndex); // rouz edit (ChatGPT)
	CMatrix *m = MAT(veh);
	uintptr id = (uintptr)veh;

	CVector camPos;
	Camera_GetPosition(&camPos);
	CVector lookVector = { m->px - camPos.x, m->py - camPos.y, m->pz - camPos.z };
	float camDist = Sqrt(lookVector.x*lookVector.x + lookVector.y*lookVector.y + lookVector.z*lookVector.z);
	if(camDist != 0.0f){
		float inv = 1.0f/camDist;
		lookVector.x *= inv;
		lookVector.y *= inv;
		lookVector.z *= inv;
	}else{
		lookVector.x = 1.0f;
		lookVector.y = 0.0f;
		lookVector.z = 0.0f;
	}
	float behindness = lookVector.x*m->fx + lookVector.y*m->fy + lookVector.z*m->fz;

	// Wing lights
	if(behindness < 0.0f){
		// in front of plane
		CVector lightPos = mi->m_positions[PLANE_POS_LIGHT_RIGHT];
		CVector lightR = MatTimes(veh, lightPos.x, lightPos.y, lightPos.z);
		CVector lightL = lightR;
		// Delegate the position of the left light to the C implementation
		{
			const float lr[3] = { lightL.x, lightL.y, lightL.z };
			const float rt[3] = { m->rx, m->ry, m->rz };
			float ll[3];
			VehicleLogic_MirrorLight(lr, rt, lightPos.x, ll);
			lightL.x = ll[0];
			lightL.y = ll[1];
			lightL.z = ll[2];
		}

		float intensity = -0.6f*behindness + 0.4f;
		float size = 1.0f - behindness;

		if(behindness < -0.9f && camDist < 50.0f){
			// directly in front
			Coronas_RegisterCoronaType(id + 10, 255*intensity, 255*intensity, 255*intensity, 255,
				&lightL, size, 240.0f,
				CORONA_TYPE_NORMAL, CORONA_FLARE_HEADLIGHTS, CORONA_REFLECTION_ON,
				CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, 0.0f);
			Coronas_RegisterCoronaType(id + 11, 255*intensity, 255*intensity, 255*intensity, 255,
				&lightR, size, 240.0f,
				CORONA_TYPE_NORMAL, CORONA_FLARE_HEADLIGHTS, CORONA_REFLECTION_ON,
				CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, 0.0f);
		}else{
			Coronas_RegisterCoronaType(id + 10, 255*intensity, 255*intensity, 255*intensity, 255,
				&lightL, size, 240.0f,
				CORONA_TYPE_NORMAL, CORONA_FLARE_NONE, CORONA_REFLECTION_ON,
				CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, 0.0f);
			Coronas_RegisterCoronaType(id + 11, 255*intensity, 255*intensity, 255*intensity, 255,
				&lightR, size, 240.0f,
				CORONA_TYPE_NORMAL, CORONA_FLARE_NONE, CORONA_REFLECTION_ON,
				CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, 0.0f);
		}
	}

	// Tail light
	if((*Timer_GetTimeInMilliseconds()) & 0x200){
		CVector tail = mi->m_positions[PLANE_POS_LIGHT_TAIL];
		CVector pos = MatTimes(veh, tail.x, tail.y, tail.z);

		Coronas_RegisterCoronaType(id + 12, 255, 0, 0, 255,
			&pos, 1.0f, 120.0f,
			CORONA_TYPE_NORMAL, CORONA_FLARE_NONE, CORONA_REFLECTION_ON,
			CORONA_LOSCHECK_OFF, CORONA_STREAK_ON, 0.0f);
	}

#ifdef CPLANE_ROTORS
	CPlaneData *pl = PLANE(veh);
	pl->m_fRotorRotation += 3.14f/6.5f;
	if(pl->m_fRotorRotation > 6.28f)
		pl->m_fRotorRotation -= 6.28f;

	if(pl->m_aPlaneNodes[PLANE_TOPROTOR])
		SpinRotor(pl->m_aPlaneNodes[PLANE_TOPROTOR], pl->m_fRotorRotation, true);
	if(pl->m_aPlaneNodes[PLANE_BACKROTOR])
		SpinRotor(pl->m_aPlaneNodes[PLANE_BACKROTOR], pl->m_fRotorRotation, false);
#endif
}

void
Plane_Render(CVehicle *veh)
{
	if(!Cutscene_IsRunning()) // rouz edit (ChatGPT)
		Entity_RenderImpl((CEntity*)veh);
}

#define CRUISE_SPEED (50.0f)
#define TAXI_SPEED (5.0f)

// A plane flying on a path, added to the world
static CPlane *
CreatePlane(int32 mi, int16 planeId)
{
	CPlane *plane = Plane_New(mi, PERMANENT_VEHICLE);
	MatrixMath_SetTranslate(MAT(plane)->f, 0.0f, 0.0f, 0.0f);
	ENT(plane)->m_status = STATUS_ABANDONED;
	VEH(plane)->bIsLocked = true;
	PLANE(plane)->m_nPlaneId = planeId;
	PLANE(plane)->m_nCurPathNode = 0;
	return plane;
}

void
Plane_InitPlanes(void)
{
	int i;

	CesnaMissionStatus = CESNA_STATUS_NONE;

	// Jumbo
	if(pPathNodes == nil){
		pPathNodes = Plane_LoadPath("data\\paths\\flight.dat", &NumPathNodes, &TotalLengthOfFlightPath, true);

		// Delegate the search of the ground points and the timeline of the flight to the C implementation
		PlaneMath_FindGroundPoints(pPathNodes, NumPathNodes, &LandingPoint, &TakeOffPoint);
		PlaneMath_BuildFlightTimeline(aPlaneLineBits, TakeOffPoint, LandingPoint, TotalLengthOfFlightPath, CRUISE_SPEED, TAXI_SPEED, &TotalDurationOfFlightPath);
	}

	// Dodo
	if(pPath2Nodes == nil){
		pPath2Nodes = Plane_LoadPath("data\\paths\\flight2.dat", &NumPath2Nodes, &TotalLengthOfFlightPath2, true);
		TotalDurationOfFlightPath2 = TotalLengthOfFlightPath2/CRUISE_SPEED;
	}

	// Heli
	if(pPath3Nodes == nil){
		pPath3Nodes = Plane_LoadPath("data\\paths\\flight3.dat", &NumPath3Nodes, &TotalLengthOfFlightPath3, false);
		TotalDurationOfFlightPath3 = TotalLengthOfFlightPath3/CRUISE_SPEED;
	}

	Streaming_LoadAllRequestedModels(false);
	Streaming_RequestModel(MI_AIRTRAIN, 0); // rouz edit (ChatGPT)
	Streaming_LoadAllRequestedModels(false);

	// NB: 3 hardcoded also in CPlaneTrails
	for(i = 0; i < 3; i++){
		CPlane *plane = CreatePlane(MI_AIRTRAIN, i);
		World_Add((CEntity*)plane);
	}
}

void
Plane_Shutdown(void)
{
	free(pPathNodes); // rouz edit (ChatGPT)
	free(pPath2Nodes); // rouz edit (ChatGPT)
	free(pPath3Nodes); // rouz edit (ChatGPT)
	free(pPath4Nodes); // rouz edit (ChatGPT)
	pPathNodes = nil;
	pPath2Nodes = nil;
	pPath3Nodes = nil;
	pPath4Nodes = nil;
}

CPlaneNode*
Plane_LoadPath(char const *filename, int32 *numNodes, float *totalLength, bool loop)
{
	int bp, lp;
	int i;

	FileMgr_LoadFile(filename, work_buff, sizeof(work_buff), "r");
	*gString = '\0';
	for(bp = 0, lp = 0; work_buff[bp] != '\n'; bp++, lp++)
		gString[lp] = work_buff[bp];
	bp++;
	gString[lp] = '\0';
	sscanf(gString, "%d", numNodes);
	CPlaneNode *nodes = (CPlaneNode*)malloc(sizeof(CPlaneNode)*(*numNodes)); // rouz edit (ChatGPT)

	for(i = 0; i < *numNodes; i++){
		for(lp = 0; work_buff[bp] != '\n' && work_buff[bp] != '\0'; bp++, lp++)
			gString[lp] = work_buff[bp];
		bp++;
		// BUG: game doesn't terminate string
		gString[lp] = '\0';
		sscanf(gString, "%f %f %f", &nodes[i].p.x, &nodes[i].p.y, &nodes[i].p.z);
	}

	// Delegate the calculation of the length of segments and path to the C implementation
	PlaneMath_ComputePathLengths(nodes, *numNodes, loop, totalLength);

	return nodes;
}

int32 LastTimeInPlane, LastTimeNotInPlane;
bool bCesnasActivated;
bool bHelisActivated;

void
Plane_UpdatePlanes(void)
{
	int i;
	uint32 time;

	if(Replay_IsPlayingBack()) // rouz edit (ChatGPT)
		return;

	// Jumbo jets
	time = (*Timer_GetTimeInMilliseconds());
	// Delegate the position and speed of the jumbo jets to the C implementation
	for(i = 0; i < 3; i++){
		OldPlanePathPosition[i] = PlanePathPosition[i];
		PlaneMath_JumboPath(time, TotalDurationOfFlightPath, aPlaneLineBits, &PlanePathPosition[i], &PlanePathSpeed[i]);

		// time offset for each plane
		time += 0x80000/3;
	}

	time = (*Timer_GetTimeInMilliseconds());

	// Delegate the position and speed of the other planes and of the choppers to the C implementation
	PlaneMath_CruisePath(time, TotalDurationOfFlightPath2, CRUISE_SPEED, 5, PlanePath2Position, PlanePath2Speed);
	PlaneMath_CruisePath(time, TotalDurationOfFlightPath3, CRUISE_SPEED, 4, PlanePath3Position, PlanePath3Speed);

	if(FindPlayerVehicle() && (Vehicle_GetAppearanceOf(FindPlayerVehicle()) == VEHICLE_APPEARANCE_HELI ||
	                           Vehicle_GetAppearanceOf(FindPlayerVehicle()) == VEHICLE_APPEARANCE_PLANE))
		LastTimeInPlane = (*Timer_GetTimeInMilliseconds());
	else
		LastTimeNotInPlane = (*Timer_GetTimeInMilliseconds());

	if((*Timer_GetTimeInMilliseconds()) - LastTimeNotInPlane > 10000){
		if(!bCesnasActivated){
			if(Streaming_HasModelLoaded(MI_DEADDODO)){ // rouz edit (ChatGPT)
				for(i = 0; i < 5; i++){
					CPlane *plane = CreatePlane(MI_DEADDODO, i);
					PLANE(plane)->m_bTempPlane = true;
					World_Add((CEntity*)plane);
				}
				bCesnasActivated = true;
			}else
				Streaming_RequestModel(MI_DEADDODO, 0); // rouz edit (ChatGPT)
		}

		if(!bHelisActivated){
			if(Streaming_HasModelLoaded(MI_CHOPPER)){ // rouz edit (ChatGPT)
				for(i = 0; i < 4; i++){
					CPlane *plane = CreatePlane(MI_CHOPPER, i);
					PLANE(plane)->m_bTempPlane = true;
					World_Add((CEntity*)plane);
				}
				bHelisActivated = true;
			}else
				Streaming_RequestModel(MI_CHOPPER, 0); // rouz edit (ChatGPT)
		}
	}else if((*Timer_GetTimeInMilliseconds()) - LastTimeInPlane > 10000)
		Plane_RemoveTemporaryPlanes();
}

// Removes a plane from the world and destroys it
static void
DestroyPlane(CPlane *plane)
{
	World_Remove((CEntity*)plane);
	Entity_DestructEntity((CEntity*)plane);
	CPool_Delete(Pools_GetVehiclePool(), plane);
}

void
Plane_RemoveTemporaryPlanes(void)
{
	int i;
	if(!bHelisActivated && !bCesnasActivated)
		return;

	i = CPool_GetSize(Pools_GetVehiclePool());
	while(--i >= 0){
		CVehicle *plane = (CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i);
		if(plane && VEH(plane)->m_vehType == VEHICLE_TYPE_PLANE && PLANE(plane)->m_bTempPlane)
			DestroyPlane((CPlane*)plane);
	}
	bCesnasActivated = false;
	bHelisActivated = false;
}

bool
Plane_TestRocketCollision(CVector *rocketPos)
{
	int i;

	i = CPool_GetSize(Pools_GetVehiclePool());
	while(--i >= 0){
		CVehicle *plane = (CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i);
		if(plane &&
#ifdef EXPLODING_AIRTRAIN
		   (ENT(plane)->m_modelIndex == MI_AIRTRAIN || ENT(plane)->m_modelIndex == MI_DEADDODO) &&
#else
		   ENT(plane)->m_modelIndex != MI_AIRTRAIN && ENT(plane)->m_modelIndex == MI_DEADDODO &&	// strange check
#endif
		   !PLANE(plane)->m_bHasBeenHit){
			float dx = rocketPos->x - MAT(plane)->px;
			float dy = rocketPos->y - MAT(plane)->py;
			float dz = rocketPos->z - MAT(plane)->pz;
			if(Sqrt(dx*dx + dy*dy + dz*dz) < 25.0f){
				PLANE(plane)->m_nFrameWhenHit = (*Timer_GetFrameCounter());
				PLANE(plane)->m_bHasBeenHit = true;
				WantedPositionRef ref = { NULL, (const CVector*)&MAT(plane)->px };
				CPlayerPed *ped = World_Players[World_PlayerInFocus].m_pPed;
				Wanted_RegisterCrime_Immediately(PlayerPed_GetWanted(ped), CRIME_DESTROYED_CESSNA, ref, i+1983, false);
				return true;
			}
		}
	}
	return false;
}

// unused
// BUG: not in CPlane in the game
void
Plane_CreateIncomingCesna(void)
{
	if(CesnaMissionStatus == CESNA_STATUS_FLYING){
		World_Remove((CEntity*)pDrugRunCesna);
		Entity_DestructEntity((CEntity*)pDrugRunCesna);
		CPool_Delete(Pools_GetVehiclePool(), pDrugRunCesna);
		pDrugRunCesna = nil;
	}
	pDrugRunCesna = CreatePlane(MI_DEADDODO, 0);
	PLANE(pDrugRunCesna)->m_bIsDrugRunCesna = true;
	World_Add((CEntity*)pDrugRunCesna);

	CesnaMissionStatus = CESNA_STATUS_FLYING;
	CesnaMissionStartTime = (*Timer_GetTimeInMilliseconds());
	printf("CPlane::CreateIncomingCesna(void)\n");
}

// unused
void
Plane_CreateDropOffCesna(void)
{
	if(DropOffCesnaMissionStatus == CESNA_STATUS_FLYING){
		World_Remove((CEntity*)pDropOffCesna);
		Entity_DestructEntity((CEntity*)pDropOffCesna);
		CPool_Delete(Pools_GetVehiclePool(), pDropOffCesna);
		pDropOffCesna = nil;
	}
	pDropOffCesna = CreatePlane(MI_DEADDODO, 0);
	PLANE(pDropOffCesna)->m_bIsDropOffCesna = true;
	World_Add((CEntity*)pDropOffCesna);

	DropOffCesnaMissionStatus = CESNA_STATUS_FLYING;
	DropOffCesnaMissionStartTime = (*Timer_GetTimeInMilliseconds());
	printf("CPlane::CreateDropOffCesna(void)\n");
}

// all unused
void Plane_FindDrugPlaneCoordinates(CVector *out) { out->x = MAT(pDrugRunCesna)->px; out->y = MAT(pDrugRunCesna)->py; out->z = MAT(pDrugRunCesna)->pz; }
void Plane_FindDropOffCesnaCoordinates(CVector *out) { out->x = MAT(pDropOffCesna)->px; out->y = MAT(pDropOffCesna)->py; out->z = MAT(pDropOffCesna)->pz; }
bool Plane_HasCesnaLanded(void) { return CesnaMissionStatus == CESNA_STATUS_LANDED; }
bool Plane_HasCesnaBeenDestroyed(void) { return CesnaMissionStatus == CESNA_STATUS_DESTROYED; }
bool Plane_HasDropOffCesnaBeenShotDown(void) { return DropOffCesnaMissionStatus == CESNA_STATUS_DESTROYED; }

void
Plane_Load(void)
{
	Plane_RemoveTemporaryPlanes();
}

void
Plane_Save(void)
{
	Plane_RemoveTemporaryPlanes();
}
//- rouz edit (Claude)
