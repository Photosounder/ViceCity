//+ rouz edit (Claude)
// The world: sectors, entity lists, line of sight queries and the per-frame processing, in C
#include "common.h"
#include "main.h"

#include "General.h"
#include "Timer.h"
#include "Camera.h"
#include "CarCtrl.h"
#include "CopPed.h"
#include "CutsceneMgr.h"
#include "DMAudio.h"
#include "EventList.h"
#include "Explosion.h"
#include "Fire.h"
#include "Garages.h"
#include "Glass.h"
#include "Messages.h"
#include "ModelIndices.h"
#include "ModelIndexData.h"
#include "ParticleObject.h"
#include "Pickups.h"
#include "Population.h"
#include "ProjectileInfo.h"
#include "Record.h"
#include "References.h"
#include "Replay.h"
#include "Pools.h"
#include "PathFind.h"
#include "RpAnimBlend.h"
#include "Shadows.h"
#include "WaterLevel.h"
#include "World.h"
#include "WorldLogic.h"
#include "Object.h"
#include "Weapon.h"
#include "Ped.h"
#include "PedLogic.h"
#include "PedConstants.h"
#include "PlayerPed.h"
#include "PlayerInfo.h"
#include "Vehicle.h"
#include "Collision.h"
#include "CollisionModel.h"
#include "CollisionTests.h"
#include "ColModel.h"
#include "PedModelInfo.h"
#include "BaseModelInfo.h"
#include "ModelRegistry.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "ObjectLayout.h"
#include "Physical.h"
#include "PhysicalForces.h"
#include "PhysicalRecords.h"
#include "VectorMath.h"
#include "MatrixMath.h"
#include "Matrix.h"

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define OBJ(e) (&((CObjectStruct*)ENTCHK(e, ENTCHK_OBJ))->object) // rouz edit (Claude)

#define OBJECT_REPOSITION_OFFSET_Z 2.0f

// Small vector helpers standing in for the CVector operators
static CVector V3(float x, float y, float z) { CVector v = { x, y, z }; return v; }
static CVector VAdd(CVector a, CVector b) { return V3(a.x+b.x, a.y+b.y, a.z+b.z); }
static CVector VSub(CVector a, CVector b) { return V3(a.x-b.x, a.y-b.y, a.z-b.z); }
static CVector VScale(CVector a, float s) { return V3(a.x*s, a.y*s, a.z*s); }
static float VDot(CVector a, CVector b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
static float VMag(CVector a) { return Sqrt(VDot(a, a)); }
static CVector CV(CollisionVector3 v) { return V3(v.x, v.y, v.z); }

// CVector::Normalise
static void
Normalise3(CVector *v)
{
	float sq = VDot(*v, *v);
	if(sq > 0.0f){
		float invsqrt = RecipSqrt(sq);
		v->x *= invsqrt;
		v->y *= invsqrt;
		v->z *= invsqrt;
	}else
		v->x = 1.0f;
}

// The rows of an entity's matrix and GetMatrix() * v
static CVector Right(void *e) { CMatrix *m = MAT(e); return V3(m->rx, m->ry, m->rz); }
static CVector Position(void *e) { CMatrix *m = MAT(e); return V3(m->px, m->py, m->pz); }
static CVector MatTimes(void *e, CVector v) { return VectorMath_MatrixTimesVector((const float (*)[4])MAT(e)->f, v); }

// The model of an entity, its collision and its clump
static int16 ModelIndex(void *e) { return ENT(e)->m_modelIndex; }
static CColModel *EntityColModel(void *e) { return (CColModel*)ModelRegistry_Collision(ModelRegistry_Get(ModelIndex(e))); }
static RpClump *Clump(void *e) { return (RpClump*)ENT(e)->m_rwObject; }

// The line between two points as a collision line
static CColLine
MakeLine(const CVector *p1, const CVector *p2)
{
	return ColLine_Make(COLLISION_POINT_REF(*p1), COLLISION_POINT_REF(*p2));
}

// Updating the matrix and frame of an entity after it moved
static void
UpdateRWAndFrame(void *e)
{
	Matrix_UpdateRW(MAT(e));
	Entity_UpdateRwFrame((CEntity*)e);
}

CColPoint gaTempSphereColPoints[MAX_COLLISION_POINTS];

CPtrList World_ms_bigBuildingsList[NUM_LEVELS];
CPtrList World_ms_listMovingEntityPtrs;
CSector World_ms_aSectors[NUMSECTORS_Y][NUMSECTORS_X];
uint16 World_ms_nCurrentScanCode;

uint8 World_PlayerInFocus;
CPlayerInfo World_Players[NUMPLAYERS];
bool World_bNoMoreCollisionTorque;
CEntity *World_pIgnoreEntity;
bool World_bIncludeDeadPeds;
bool World_bSecondShift;
bool World_bForceProcessControl;
bool World_bProcessCutsceneOnly;

bool World_bDoingCarCollisions;
bool World_bIncludeCarTyres;
bool World_bIncludeBikers;

CColPoint World_m_aTempColPts[MAX_COLLISION_POINTS];

// The world lists used to be registered for cleanup by static initialisers, C does it once on the first initialisation
static void
RegisterStaticLists(void)
{
	static bool registered = false;
	if(registered)
		return;
	registered = true;
	PtrList_InitStaticBlock(&World_ms_bigBuildingsList, NUM_LEVELS, sizeof(CPtrList), 0, 1);
	PtrList_InitStaticBlock(&World_ms_listMovingEntityPtrs, 1, sizeof(CPtrList), 0, 1);
	PtrList_InitStaticBlock(&World_ms_aSectors, NUMSECTORS_Y*NUMSECTORS_X, sizeof(CSector), offsetof(CSector, m_lists), NUMSECTORENTITYLISTS);
}

void
World_Initialise(void)
{
	RegisterStaticLists();
	World_pIgnoreEntity = nil;
	World_bDoingCarCollisions = false;
	World_bSecondShift = false;
	World_bNoMoreCollisionTorque = false;
	World_bProcessCutsceneOnly = false;
	World_bIncludeDeadPeds = false;
	World_bForceProcessControl = false;
	World_bIncludeCarTyres = false;
	World_bIncludeBikers = false;
}

void
World_Add(CEntity *ent)
{
	if(Entity_IsVehicle(ENT(ent)) || Entity_IsPed(ENT(ent))) DMAudio_SetEntityStatus(PHYS(ent)->m_audioEntityId, TRUE);

	if(ENT(ent)->bIsBIGBuilding)
		PtrList_InsertItem(&World_ms_bigBuildingsList[ENT(ent)->m_level], ent);
	else
		Entity_Add(ent);

	if(Entity_IsBuilding(ENT(ent)) || Entity_IsDummy(ENT(ent))) return;

	if(!Entity_GetIsStatic(ENT(ent))) Physical_AddToMovingListImpl(ent);
}

void
World_Remove(CEntity *ent)
{
	if(Entity_IsVehicle(ENT(ent)) || Entity_IsPed(ENT(ent))) DMAudio_SetEntityStatus(PHYS(ent)->m_audioEntityId, FALSE);

	if(ENT(ent)->bIsBIGBuilding)
		PtrList_RemoveItem(&World_ms_bigBuildingsList[ENT(ent)->m_level], ent);
	else
		Entity_Remove(ent);

	if(Entity_IsBuilding(ENT(ent)) || Entity_IsDummy(ENT(ent))) return;

	if(!Entity_GetIsStatic(ENT(ent))) Physical_RemoveFromMovingListImpl(ent);
}

void
World_ClearScanCodes(void)
{
	for(int i = 0; i < NUMSECTORS_Y; i++)
		for(int j = 0; j < NUMSECTORS_X; j++) {
			CSector *s = &World_ms_aSectors[i][j];
			World_ClearScanCodesInList(&s->m_lists[ENTITYLIST_BUILDINGS]);
			World_ClearScanCodesInList(&s->m_lists[ENTITYLIST_VEHICLES]);
			World_ClearScanCodesInList(&s->m_lists[ENTITYLIST_PEDS]);
			World_ClearScanCodesInList(&s->m_lists[ENTITYLIST_OBJECTS]);
			World_ClearScanCodesInList(&s->m_lists[ENTITYLIST_DUMMIES]);
		}
}

// Removing a vehicle with its driver and passengers from the world and its pool
static void
RemoveVehicleAndOccupants(CVehicle *pVehicle, CPool *vehiclePool)
{
	CVehicleData *veh = VEH(pVehicle);
	if(veh->pDriver) {
		Population_RemovePed(veh->pDriver);
		veh->pDriver = nil;
	}
	for(int32 j = 0; j < veh->m_nNumMaxPassengers; ++j) {
		if(veh->pPassengers[j]) {
			Population_RemovePed(veh->pPassengers[j]);
			veh->pPassengers[j] = nil;
			--veh->m_nNumPassengers;
		}
	}
	CarCtrl_RemoveFromInterestingVehicleList(pVehicle);
	World_Remove((CEntity*)pVehicle);
	Entity_DestructEntity((CEntity*)pVehicle);
	CPool_Delete(vehiclePool, pVehicle);
}

void
World_ClearExcitingStuffFromAreaP(const CVector *pos, float radius, bool bRemoveProjectilesAndTidyUpShadows)
{
	// The C selectors pick the peds and vehicles to remove
	{
		void *selected[NUMPEDS * 2];
		int numSelected = World_SelectPedsInCircleToClear((CPool*)Pools_GetPedPool(), pos->x, pos->y, radius, selected, ARRAY_SIZE(selected));
		for(int s = 0; s < numSelected; s++)
			Population_RemovePed((CPed*)selected[s]);
	}
	CPool *VehiclePool = (CPool*)Pools_GetVehiclePool();
	{
		void *selected[NUMVEHICLES * 2];
		int numSelected = World_SelectCarsInCircleToClear(VehiclePool, pos->x, pos->y, radius, selected, ARRAY_SIZE(selected));
		for(int s = 0; s < numSelected; s++)
			RemoveVehicleAndOccupants((CVehicle*)selected[s], VehiclePool);
	}
	Object_DeleteAllTempObjectsInArea(pos, radius);
	{
		// Extinguish the fires around the point
		FireVector firePos = { pos->x, pos->y, pos->z };
		FireManager_ExtinguishPoint(&gFireManager, firePos, radius);
	}
	World_ExtinguishAllCarFiresInArea(*pos, radius);
	{
		// Remove the explosions around the point
		ExplosionPosition explosionPosition = { pos->x, pos->y, pos->z };
		Explosion_RemoveAllExplosionsInArea(explosionPosition, radius);
	}
	if(bRemoveProjectilesAndTidyUpShadows) {
		ProjectileInfo_RemoveAllProjectiles();
		Shadows_TidyUpShadows();
	}
	Pickups_RemoveUnnecessaryPickupsP(pos, radius);
}

bool
World_CameraToIgnoreThisObject(CEntity *ent)
{
	if(Garages_IsModelIndexADoor(ModelIndex(ent))) return false;
	return OBJ(ent)->m_bCameraToAvoidThisObject != 1;
}

static bool
ProcessLineOfSightSectorList(CPtrList *list, const CColLine *line, CColPoint *point, float *dist,
                             CEntity **entity, bool ignoreSeeThrough, bool ignoreSomeObjects, bool ignoreShootThrough)
{
	bool deadPeds = false;
	bool bikers = false;
	bool carTyres = false;
	float mindist = *dist;
	CPtrNode *node;
	CEntity *e;
	CColModel *colmodel;
	CColModel tyreCol;
	ColModel_Init(&tyreCol);
	CColSphere tyreSpheres[6];
	CColPoint tyreColPoint;
	float tyreDist;

	// Vehicle lists also test the tyres when asked to
	if(World_bIncludeCarTyres && list->first && Entity_IsVehicle(ENT(list->first->item))){
		carTyres = true;
		tyreCol.numTriangles = 0;
		tyreCol.numBoxes = 0;
		tyreCol.numLines = 0;
		tyreCol.spheres = tyreSpheres;
		tyreCol.numSpheres = ARRAY_SIZE(tyreSpheres);
	}
	if(list->first && World_bIncludeDeadPeds && Entity_IsPed(ENT(list->first->item))) deadPeds = true;
	if(list->first && World_bIncludeBikers && Entity_IsPed(ENT(list->first->item))) bikers = true;

	for(node = list->first; node; node = node->next) {
		e = (CEntity *)node->item;
		if(ENT(e)->m_scanCode != World_GetCurrentScanCode() && e != World_pIgnoreEntity && (ENT(e)->bUsesCollision || deadPeds || bikers) &&
		   !(ignoreSomeObjects && World_CameraToIgnoreThisObject(e))) {
			colmodel = nil;
			tyreDist = mindist;
			ENT(e)->m_scanCode = World_GetCurrentScanCode();

			if(Entity_IsPed(ENT(e))) {
				CPedData *ped = PED(e);
				bool inBikeOrBoat = ped->bInVehicle && ped->m_pMyVehicle &&
					(VEH(ped->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BIKE || VEH(ped->m_pMyVehicle)->m_vehType == VEHICLE_TYPE_BOAT);
				if(ENT(e)->bUsesCollision || deadPeds && ped->m_nPedState == PED_DEAD || bikers && inBikeOrBoat) {
					colmodel = PedModelInfo_AnimatePedColModelSkinned((PedModelInfoC*)ModelRegistry_Get(ModelIndex(e)), Clump(e));
				} else
					colmodel = nil;

			} else if(ENT(e)->bUsesCollision)
				colmodel = EntityColModel(e);

			if(colmodel && CollisionModel_ProcessLineOfSight(line, (const float (*)[4])MAT(e)->f, colmodel, point, &mindist,
			                                              ignoreSeeThrough, ignoreShootThrough, &Collision_ms_colModelCache))
				*entity = e;
			if(carTyres && Vehicle_SetUpWheelColModel((CVehicle*)e, &tyreCol) &&
			   CollisionModel_ProcessLineOfSight(line, (const float (*)[4])MAT(e)->f, &tyreCol, &tyreColPoint, &tyreDist, false, ignoreShootThrough, &Collision_ms_colModelCache)){
				float dp1 = VDot(VSub(CV(line->p1), CV(line->p0)), Right(e));
				float dp2 = VDot(VSub(CV(point->point), Position(e)), Right(e));
				if(tyreDist < mindist || dp1 < -0.85f && dp2 > 0.0f || dp1 > 0.85f && dp2 < 0.0f){
					mindist = tyreDist;
					ColPoint_Assign(point, &tyreColPoint);
					*entity = e;
				}
			}
		}
	}
	tyreCol.spheres = nil;

	ColModel_Destroy(&tyreCol);
	if(mindist < *dist) {
		*dist = mindist;
		return true;
	} else
		return false;
}

static bool
ProcessLineOfSightSector(CSector *sector, const CColLine *line, CColPoint *point, float *dist, CEntity **entity,
                         bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects,
                         bool checkDummies, bool ignoreSeeThrough, bool ignoreSomeObjects, bool ignoreShootThrough)
{
	float mindist = *dist;
	bool deadPeds = !!World_bIncludeDeadPeds;
	bool bikers = !!World_bIncludeBikers;
	World_bIncludeDeadPeds = false;
	World_bIncludeBikers = false;

	if(checkBuildings) {
		ProcessLineOfSightSectorList(&sector->m_lists[ENTITYLIST_BUILDINGS], line, point, &mindist, entity,
		                             ignoreSeeThrough, false, ignoreShootThrough);
		ProcessLineOfSightSectorList(&sector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], line, point, &mindist, entity,
		                             ignoreSeeThrough, false, ignoreShootThrough);
	}

	if(checkVehicles) {
		ProcessLineOfSightSectorList(&sector->m_lists[ENTITYLIST_VEHICLES], line, point, &mindist, entity,
		                             ignoreSeeThrough, false, ignoreShootThrough);
		ProcessLineOfSightSectorList(&sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], line, point, &mindist, entity,
		                             ignoreSeeThrough, false, ignoreShootThrough);
	}

	if(checkPeds) {
		if(deadPeds) World_bIncludeDeadPeds = true;
		if(bikers) World_bIncludeBikers = true;
		ProcessLineOfSightSectorList(&sector->m_lists[ENTITYLIST_PEDS], line, point, &mindist, entity,
		                             ignoreSeeThrough, false, ignoreShootThrough);
		ProcessLineOfSightSectorList(&sector->m_lists[ENTITYLIST_PEDS_OVERLAP], line, point, &mindist, entity,
		                             ignoreSeeThrough, false, ignoreShootThrough);
		World_bIncludeDeadPeds = false;
		World_bIncludeBikers = false;
	}

	if(checkObjects) {
		ProcessLineOfSightSectorList(&sector->m_lists[ENTITYLIST_OBJECTS], line, point, &mindist, entity,
		                             ignoreSeeThrough, ignoreSomeObjects, ignoreShootThrough);
		ProcessLineOfSightSectorList(&sector->m_lists[ENTITYLIST_OBJECTS_OVERLAP], line, point, &mindist, entity,
		                             ignoreSeeThrough, ignoreSomeObjects, ignoreShootThrough);
	}

	if(checkDummies) {
		ProcessLineOfSightSectorList(&sector->m_lists[ENTITYLIST_DUMMIES], line, point, &mindist, entity,
		                             ignoreSeeThrough, false, ignoreShootThrough);
		ProcessLineOfSightSectorList(&sector->m_lists[ENTITYLIST_DUMMIES_OVERLAP], line, point, &mindist, entity,
		                             ignoreSeeThrough, false, ignoreShootThrough);
	}

	World_bIncludeDeadPeds = deadPeds;
	World_bIncludeBikers = bikers;

	if(mindist < *dist) {
		*dist = mindist;
		return true;
	} else
		return false;
}

bool
World_ProcessLineOfSightP(const CVector *point1, const CVector *point2, CColPoint *point, CEntity **entity,
                          bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects,
                          bool checkDummies, bool ignoreSeeThrough, bool ignoreSomeObjects, bool ignoreShootThrough)
{
	int x, xstart, xend;
	int y, ystart, yend;
	int y1, y2;
	float dist;
	CColLine line;

	World_AdvanceCurrentScanCode();

	*entity = nil;
	dist = 1.0f;

	xstart = World_GetSectorIndexX(point1->x);
	ystart = World_GetSectorIndexY(point1->y);
	xend = World_GetSectorIndexX(point2->x);
	yend = World_GetSectorIndexY(point2->y);

	line = MakeLine(point1, point2);
#define LOS(sx, sy)                                                                                                    \
	ProcessLineOfSightSector(World_GetSector(sx, sy), &line, point, &dist, entity, checkBuildings, checkVehicles,  \
	                         checkPeds, checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects,            \
	                         ignoreShootThrough)

	if(xstart == xend && ystart == yend) {
		// Only one sector
		return LOS(xstart, ystart);
	} else if(xstart == xend) {
		// Only step in y
		if(ystart < yend)
			for(y = ystart; y <= yend; y++) LOS(xstart, y);
		else
			for(y = ystart; y >= yend; y--) LOS(xstart, y);
		return dist < 1.0f;
	} else if(ystart == yend) {
		// Only step in x
		if(xstart < xend)
			for(x = xstart; x <= xend; x++) LOS(x, ystart);
		else
			for(x = xstart; x >= xend; x--) LOS(x, ystart);
		return dist < 1.0f;
	} else {
		if(point1->x < point2->x) {
			// Step from left to right
			float m = (point2->y - point1->y) / (point2->x - point1->x);

			y1 = ystart;
			y2 = World_GetSectorIndexY((World_GetWorldX(xstart + 1) - point1->x) * m + point1->y);
			if(y1 < y2)
				for(y = y1; y <= y2; y++) LOS(xstart, y);
			else
				for(y = y1; y >= y2; y--) LOS(xstart, y);

			for(x = xstart + 1; x < xend; x++) {
				y1 = y2;
				y2 = World_GetSectorIndexY((World_GetWorldX(x + 1) - point1->x) * m + point1->y);
				if(y1 < y2)
					for(y = y1; y <= y2; y++) LOS(x, y);
				else
					for(y = y1; y >= y2; y--) LOS(x, y);
			}

			y1 = y2;
			y2 = yend;
			if(y1 < y2)
				for(y = y1; y <= y2; y++) LOS(xend, y);
			else
				for(y = y1; y >= y2; y--) LOS(xend, y);
		} else {
			// Step from right to left
			float m = (point2->y - point1->y) / (point2->x - point1->x);

			y1 = ystart;
			y2 = World_GetSectorIndexY((World_GetWorldX(xstart) - point1->x) * m + point1->y);
			if(y1 < y2)
				for(y = y1; y <= y2; y++) LOS(xstart, y);
			else
				for(y = y1; y >= y2; y--) LOS(xstart, y);

			for(x = xstart - 1; x > xend; x--) {
				y1 = y2;
				y2 = World_GetSectorIndexY((World_GetWorldX(x) - point1->x) * m + point1->y);
				if(y1 < y2)
					for(y = y1; y <= y2; y++) LOS(x, y);
				else
					for(y = y1; y >= y2; y--) LOS(x, y);
			}

			y1 = y2;
			y2 = yend;
			if(y1 < y2)
				for(y = y1; y <= y2; y++) LOS(xend, y);
			else
				for(y = y1; y >= y2; y--) LOS(xend, y);
		}
		return dist < 1.0f;
	}

#undef LOS
}

static bool
ProcessVerticalLineSectorList(CPtrList *list, const CColLine *line, CColPoint *point, float *dist,
                              CEntity **entity, bool ignoreSeeThrough, CStoredCollPoly *poly)
{
	float mindist = *dist;
	CPtrNode *node;
	CEntity *e;
	CColModel *colmodel;

	for(node = list->first; node; node = node->next) {
		e = (CEntity *)node->item;
		if(ENT(e)->m_scanCode != World_GetCurrentScanCode() && ENT(e)->bUsesCollision) {
			ENT(e)->m_scanCode = World_GetCurrentScanCode();

			colmodel = EntityColModel(e);
			if(CollisionModel_ProcessVerticalLine(line, (const float (*)[4])MAT(e)->f, colmodel, point, &mindist,
			                                      ignoreSeeThrough, poly, &Collision_ms_colModelCache))
				*entity = e;
		}
	}

	if(mindist < *dist) {
		*dist = mindist;
		return true;
	} else
		return false;
}

static bool
ProcessVerticalLineSector(CSector *sector, const CColLine *line, CColPoint *point, CEntity **entity,
                          bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects,
                          bool checkDummies, bool ignoreSeeThrough, CStoredCollPoly *poly)
{
	float mindist = 1.0f;

	if(checkBuildings) {
		ProcessVerticalLineSectorList(&sector->m_lists[ENTITYLIST_BUILDINGS], line, point, &mindist, entity,
		                              ignoreSeeThrough, poly);
		ProcessVerticalLineSectorList(&sector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], line, point, &mindist,
		                              entity, ignoreSeeThrough, poly);
	}

	if(checkVehicles) {
		ProcessVerticalLineSectorList(&sector->m_lists[ENTITYLIST_VEHICLES], line, point, &mindist, entity,
		                              ignoreSeeThrough, poly);
		ProcessVerticalLineSectorList(&sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], line, point, &mindist, entity,
		                              ignoreSeeThrough, poly);
	}

	if(checkPeds) {
		ProcessVerticalLineSectorList(&sector->m_lists[ENTITYLIST_PEDS], line, point, &mindist, entity,
		                              ignoreSeeThrough, poly);
		ProcessVerticalLineSectorList(&sector->m_lists[ENTITYLIST_PEDS_OVERLAP], line, point, &mindist, entity,
		                              ignoreSeeThrough, poly);
	}

	if(checkObjects) {
		ProcessVerticalLineSectorList(&sector->m_lists[ENTITYLIST_OBJECTS], line, point, &mindist, entity,
		                              ignoreSeeThrough, poly);
		ProcessVerticalLineSectorList(&sector->m_lists[ENTITYLIST_OBJECTS_OVERLAP], line, point, &mindist, entity,
		                              ignoreSeeThrough, poly);
	}

	if(checkDummies) {
		ProcessVerticalLineSectorList(&sector->m_lists[ENTITYLIST_DUMMIES], line, point, &mindist, entity,
		                              ignoreSeeThrough, poly);
		ProcessVerticalLineSectorList(&sector->m_lists[ENTITYLIST_DUMMIES_OVERLAP], line, point, &mindist, entity,
		                              ignoreSeeThrough, poly);
	}

	return mindist < 1.0f;
}

bool
World_ProcessVerticalLineP(const CVector *point1, float z2, CColPoint *point, CEntity **entity, bool checkBuildings,
                           bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies,
                           bool ignoreSeeThrough, CStoredCollPoly *poly)
{
	World_AdvanceCurrentScanCode();
	CVector point2 = V3(point1->x, point1->y, z2);
	int secX = World_GetSectorIndexX(point1->x);
	int secY = World_GetSectorIndexY(point1->y);
	secX = Clamp(secX, 0, NUMSECTORS_X-1);
	secY = Clamp(secY, 0, NUMSECTORS_Y-1);
	CColLine line = MakeLine(point1, &point2);
	return ProcessVerticalLineSector(World_GetSector(secX, secY), &line, point, entity, checkBuildings, checkVehicles,
	                                 checkPeds, checkObjects, checkDummies, ignoreSeeThrough, poly);
}

static bool
GetIsLineOfSightSectorListClear(CPtrList *list, const CColLine *line, bool ignoreSeeThrough, bool ignoreSomeObjects)
{
	CPtrNode *node;
	CEntity *e;
	CColModel *colmodel;

	for(node = list->first; node; node = node->next) {
		e = (CEntity *)node->item;
		if(ENT(e)->m_scanCode != World_GetCurrentScanCode() && ENT(e)->bUsesCollision) {

			ENT(e)->m_scanCode = World_GetCurrentScanCode();

			if(e != World_pIgnoreEntity && !(ignoreSomeObjects && World_CameraToIgnoreThisObject(e))) {

				colmodel = EntityColModel(e);

				if(CollisionModel_TestLineOfSight(line, (const float (*)[4])MAT(e)->f, colmodel, ignoreSeeThrough, false, &Collision_ms_colModelCache))
					return false;
			}
		}
	}

	return true;
}

static bool
GetIsLineOfSightSectorClear(CSector *sector, const CColLine *line, bool checkBuildings, bool checkVehicles,
                            bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough,
                            bool ignoreSomeObjects)
{
	if(checkBuildings) {
		if(!GetIsLineOfSightSectorListClear(&sector->m_lists[ENTITYLIST_BUILDINGS], line, ignoreSeeThrough, false))
			return false;
		if(!GetIsLineOfSightSectorListClear(&sector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], line,
		                                    ignoreSeeThrough, false))
			return false;
	}

	if(checkVehicles) {
		if(!GetIsLineOfSightSectorListClear(&sector->m_lists[ENTITYLIST_VEHICLES], line, ignoreSeeThrough, false))
			return false;
		if(!GetIsLineOfSightSectorListClear(&sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], line,
		                                    ignoreSeeThrough, false))
			return false;
	}

	if(checkPeds) {
		if(!GetIsLineOfSightSectorListClear(&sector->m_lists[ENTITYLIST_PEDS], line, ignoreSeeThrough, false))
			return false;
		if(!GetIsLineOfSightSectorListClear(&sector->m_lists[ENTITYLIST_PEDS_OVERLAP], line, ignoreSeeThrough, false))
			return false;
	}

	if(checkObjects) {
		if(!GetIsLineOfSightSectorListClear(&sector->m_lists[ENTITYLIST_OBJECTS], line, ignoreSeeThrough,
		                                    ignoreSomeObjects))
			return false;
		if(!GetIsLineOfSightSectorListClear(&sector->m_lists[ENTITYLIST_OBJECTS_OVERLAP], line, ignoreSeeThrough,
		                                    ignoreSomeObjects))
			return false;
	}

	if(checkDummies) {
		if(!GetIsLineOfSightSectorListClear(&sector->m_lists[ENTITYLIST_DUMMIES], line, ignoreSeeThrough, false))
			return false;
		if(!GetIsLineOfSightSectorListClear(&sector->m_lists[ENTITYLIST_DUMMIES_OVERLAP], line, ignoreSeeThrough, false))
			return false;
	}

	return true;
}

bool
World_GetIsLineOfSightClearP(const CVector *point1, const CVector *point2, bool checkBuildings, bool checkVehicles,
                             bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough,
                             bool ignoreSomeObjects)
{
	int x, xstart, xend;
	int y, ystart, yend;
	int y1, y2;
	CColLine line;

	World_AdvanceCurrentScanCode();

	xstart = World_GetSectorIndexX(point1->x);
	ystart = World_GetSectorIndexY(point1->y);
	xend = World_GetSectorIndexX(point2->x);
	yend = World_GetSectorIndexY(point2->y);

	line = MakeLine(point1, point2);
#define CLEAR(sx, sy)                                                                                                  \
	GetIsLineOfSightSectorClear(World_GetSector(sx, sy), &line, checkBuildings, checkVehicles, checkPeds,         \
	                            checkObjects, checkDummies, ignoreSeeThrough, ignoreSomeObjects)

	if(xstart == xend && ystart == yend) {
		// Only one sector
		return CLEAR(xstart, ystart);
	} else if(xstart == xend) {
		// Only step in y
		if(ystart < yend) {
			for(y = ystart; y <= yend; y++)
				if(!CLEAR(xstart, y)) return false;
		} else {
			for(y = ystart; y >= yend; y--)
				if(!CLEAR(xstart, y)) return false;
		}
	} else if(ystart == yend) {
		// Only step in x
		if(xstart < xend) {
			for(x = xstart; x <= xend; x++)
				if(!CLEAR(x, ystart)) return false;
		} else {
			for(x = xstart; x >= xend; x--)
				if(!CLEAR(x, ystart)) return false;
		}
	} else {
		if(point1->x < point2->x) {
			// Step from left to right
			float m = (point2->y - point1->y) / (point2->x - point1->x);

			y1 = ystart;
			y2 = World_GetSectorIndexY((World_GetWorldX(xstart + 1) - point1->x) * m + point1->y);
			if(y1 < y2) {
				for(y = y1; y <= y2; y++)
					if(!CLEAR(xstart, y)) return false;
			} else {
				for(y = y1; y >= y2; y--)
					if(!CLEAR(xstart, y)) return false;
			}

			for(x = xstart + 1; x < xend; x++) {
				y1 = y2;
				y2 = World_GetSectorIndexY((World_GetWorldX(x + 1) - point1->x) * m + point1->y);
				if(y1 < y2) {
					for(y = y1; y <= y2; y++)
						if(!CLEAR(x, y)) return false;
				} else {
					for(y = y1; y >= y2; y--)
						if(!CLEAR(x, y)) return false;
				}
			}

			y1 = y2;
			y2 = yend;
			if(y1 < y2) {
				for(y = y1; y <= y2; y++)
					if(!CLEAR(xend, y)) return false;
			} else {
				for(y = y1; y >= y2; y--)
					if(!CLEAR(xend, y)) return false;
			}
		} else {
			// Step from right to left
			float m = (point2->y - point1->y) / (point2->x - point1->x);

			y1 = ystart;
			y2 = World_GetSectorIndexY((World_GetWorldX(xstart) - point1->x) * m + point1->y);
			if(y1 < y2) {
				for(y = y1; y <= y2; y++)
					if(!CLEAR(xstart, y)) return false;
			} else {
				for(y = y1; y >= y2; y--)
					if(!CLEAR(xstart, y)) return false;
			}

			for(x = xstart - 1; x > xend; x--) {
				y1 = y2;
				y2 = World_GetSectorIndexY((World_GetWorldX(x) - point1->x) * m + point1->y);
				if(y1 < y2) {
					for(y = y1; y <= y2; y++)
						if(!CLEAR(x, y)) return false;
				} else {
					for(y = y1; y >= y2; y--)
						if(!CLEAR(x, y)) return false;
				}
			}

			y1 = y2;
			y2 = yend;
			if(y1 < y2) {
				for(y = y1; y <= y2; y++)
					if(!CLEAR(xend, y)) return false;
			} else {
				for(y = y1; y >= y2; y--)
					if(!CLEAR(xend, y)) return false;
			}
		}
	}

	return true;

#undef CLEAR
}

static void
FindObjectsInRangeSectorList(CPtrList *list, const CVector *centre, float radius, bool ignoreZ, int16 *numObjects,
                             int16 lastObject, CEntity **objects)
{
	World_FindObjectsInRangeInList(list, World_GetCurrentScanCode(), centre->x, centre->y, centre->z, radius, ignoreZ, numObjects, lastObject, (void**)objects);
}

void
World_FindObjectsInRangeP(const CVector *centre, float radius, bool ignoreZ, int16 *numObjects, int16 lastObject,
                          CEntity **objects, bool checkBuildings, bool checkVehicles, bool checkPeds,
                          bool checkObjects, bool checkDummies)
{
	int minX = World_GetSectorIndexX(centre->x - radius);
	if(minX <= 0) minX = 0;

	int minY = World_GetSectorIndexY(centre->y - radius);
	if(minY <= 0) minY = 0;

	int maxX = World_GetSectorIndexX(centre->x + radius);
	if(maxX >= NUMSECTORS_X) maxX = NUMSECTORS_X - 1;

	int maxY = World_GetSectorIndexY(centre->y + radius);
	if(maxY >= NUMSECTORS_Y) maxY = NUMSECTORS_Y - 1;

	World_AdvanceCurrentScanCode();

	*numObjects = 0;
	for(int curY = minY; curY <= maxY; curY++) {
		for(int curX = minX; curX <= maxX; curX++) {
			CSector *sector = World_GetSector(curX, curY);
			if(checkBuildings) {
				FindObjectsInRangeSectorList(&sector->m_lists[ENTITYLIST_BUILDINGS], centre, radius, ignoreZ, numObjects, lastObject, objects);
				FindObjectsInRangeSectorList(&sector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], centre, radius, ignoreZ, numObjects, lastObject, objects);
			}
			if(checkVehicles) {
				FindObjectsInRangeSectorList(&sector->m_lists[ENTITYLIST_VEHICLES], centre, radius, ignoreZ, numObjects, lastObject, objects);
				FindObjectsInRangeSectorList(&sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], centre, radius, ignoreZ, numObjects, lastObject, objects);
			}
			if(checkPeds) {
				FindObjectsInRangeSectorList(&sector->m_lists[ENTITYLIST_PEDS], centre, radius, ignoreZ, numObjects, lastObject, objects);
				FindObjectsInRangeSectorList(&sector->m_lists[ENTITYLIST_PEDS_OVERLAP], centre, radius, ignoreZ, numObjects, lastObject, objects);
			}
			if(checkObjects) {
				FindObjectsInRangeSectorList(&sector->m_lists[ENTITYLIST_OBJECTS], centre, radius, ignoreZ, numObjects, lastObject, objects);
				FindObjectsInRangeSectorList(&sector->m_lists[ENTITYLIST_OBJECTS_OVERLAP], centre, radius, ignoreZ, numObjects, lastObject, objects);
			}
			if(checkDummies) {
				FindObjectsInRangeSectorList(&sector->m_lists[ENTITYLIST_DUMMIES], centre, radius, ignoreZ, numObjects, lastObject, objects);
				FindObjectsInRangeSectorList(&sector->m_lists[ENTITYLIST_DUMMIES_OVERLAP], centre, radius, ignoreZ, numObjects, lastObject, objects);
			}
		}
	}
}

static void
FindObjectsOfTypeInRangeSectorList(uint32 modelId, CPtrList *list, const CVector *position, float radius,
                                   bool bCheck2DOnly, int16 *nEntitiesFound, int16 maxEntitiesToFind,
                                   CEntity **aEntities)
{
	World_FindObjectsOfTypeInRangeInList(modelId, list, World_GetCurrentScanCode(), position->x, position->y, position->z, radius, bCheck2DOnly, nEntitiesFound, maxEntitiesToFind, (void**)aEntities);
}

void
World_FindObjectsOfTypeInRangeP(uint32 modelId, const CVector *position, float radius, bool bCheck2DOnly,
                                int16 *nEntitiesFound, int16 maxEntitiesToFind, CEntity **aEntities, bool bBuildings,
                                bool bVehicles, bool bPeds, bool bObjects, bool bDummies)
{
	World_AdvanceCurrentScanCode();
	*nEntitiesFound = 0;
	int32 nStartX, nStartY, nEndX, nEndY;
	World_SectorRange(position->x - radius, position->y - radius, position->x + radius, position->y + radius, &nStartX, &nStartY, &nEndX, &nEndY);
	for(int32 y = nStartY; y <= nEndY; y++) {
		for(int32 x = nStartX; x <= nEndX; x++) {
			CSector *pSector = World_GetSector(x, y);
			if(bBuildings) {
				FindObjectsOfTypeInRangeSectorList(modelId, &pSector->m_lists[ENTITYLIST_BUILDINGS], position, radius, bCheck2DOnly, nEntitiesFound, maxEntitiesToFind, aEntities);
				FindObjectsOfTypeInRangeSectorList(modelId, &pSector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], position, radius, bCheck2DOnly, nEntitiesFound, maxEntitiesToFind, aEntities);
			}
			if(bVehicles) {
				FindObjectsOfTypeInRangeSectorList(modelId, &pSector->m_lists[ENTITYLIST_VEHICLES], position, radius, bCheck2DOnly, nEntitiesFound, maxEntitiesToFind, aEntities);
				FindObjectsOfTypeInRangeSectorList(modelId, &pSector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], position, radius, bCheck2DOnly, nEntitiesFound, maxEntitiesToFind, aEntities);
			}
			if(bPeds) {
				FindObjectsOfTypeInRangeSectorList(modelId, &pSector->m_lists[ENTITYLIST_PEDS], position, radius, bCheck2DOnly, nEntitiesFound, maxEntitiesToFind, aEntities);
				FindObjectsOfTypeInRangeSectorList(modelId, &pSector->m_lists[ENTITYLIST_PEDS_OVERLAP], position, radius, bCheck2DOnly, nEntitiesFound, maxEntitiesToFind, aEntities);
			}
			if(bObjects) {
				FindObjectsOfTypeInRangeSectorList(modelId, &pSector->m_lists[ENTITYLIST_OBJECTS], position, radius, bCheck2DOnly, nEntitiesFound, maxEntitiesToFind, aEntities);
				FindObjectsOfTypeInRangeSectorList(modelId, &pSector->m_lists[ENTITYLIST_OBJECTS_OVERLAP], position, radius, bCheck2DOnly, nEntitiesFound, maxEntitiesToFind, aEntities);
			}
			if(bDummies) {
				FindObjectsOfTypeInRangeSectorList(modelId, &pSector->m_lists[ENTITYLIST_DUMMIES], position, radius, bCheck2DOnly, nEntitiesFound, maxEntitiesToFind, aEntities);
				FindObjectsOfTypeInRangeSectorList(modelId, &pSector->m_lists[ENTITYLIST_DUMMIES_OVERLAP], position, radius, bCheck2DOnly, nEntitiesFound, maxEntitiesToFind, aEntities);
			}
		}
	}
}

void
World_FindObjectsOfTypeInBigBuildingListP(uint32 modelId, int32 level, const CVector *position, float radius, bool bCheck2DOnly, int16 *nEntitiesFound, int16 maxEntitiesToFind, CEntity **aEntities)
{
	FindObjectsOfTypeInRangeSectorList(modelId, &World_ms_bigBuildingsList[level], position, radius, bCheck2DOnly, nEntitiesFound, maxEntitiesToFind, aEntities);
}

static CColModel worldSphereColModel;
static void
DestroyStaticWorldSphereModel(void)
{
	// Release the lazily initialised world sphere model at process exit
	ColModel_Destroy(&worldSphereColModel);
}

static CEntity *
TestSphereAgainstSectorList(CPtrList *list, CVector spherePos, float radius, CEntity *entityToIgnore,
                            bool ignoreSomeObjects)
{
	static bool modelInitialised = false;
	CColSphere sphere;

	// Initialise the sphere model on first use
	if(!modelInitialised) {
		ColModel_InitStatic(&worldSphereColModel, DestroyStaticWorldSphereModel);
		modelInitialised = true;
	}

	worldSphereColModel.boundingSphere.center.x = 0.0f;
	worldSphereColModel.boundingSphere.center.y = 0.0f;
	worldSphereColModel.boundingSphere.center.z = 0.0f;
	worldSphereColModel.boundingSphere.radius = radius;
	worldSphereColModel.boundingBox.min.x = -radius;
	worldSphereColModel.boundingBox.min.y = -radius;
	worldSphereColModel.boundingBox.min.z = -radius;
	worldSphereColModel.boundingBox.max.x = radius;
	worldSphereColModel.boundingBox.max.y = radius;
	worldSphereColModel.boundingBox.max.z = radius;
	worldSphereColModel.numSpheres = 1;
	{
		// The sphere is centred on the model
		CVector sphereCenter0 = V3(0.0f, 0.0f, 0.0f);
		ColSphere_SetBounds(&sphere, radius, COLLISION_POINT_REF(sphereCenter0));
	}
	worldSphereColModel.spheres = &sphere;
	worldSphereColModel.numLines = 0;
	worldSphereColModel.numBoxes = 0;
	worldSphereColModel.numTriangles = 0;
	worldSphereColModel.ownsCollisionVolumes = false;

	CMatrix sphereMat;
	sphereMat.m_attachment = nil;
	sphereMat.m_hasRwMatrix = false;
	MatrixMath_SetTranslate(sphereMat.f, spherePos.x, spherePos.y, spherePos.z);

	for(CPtrNode *node = list->first; node; node = node->next) {
		CEntity *e = (CEntity *)node->item;

		if(ENT(e)->m_scanCode != World_GetCurrentScanCode()) {
			ENT(e)->m_scanCode = World_GetCurrentScanCode();

			if(e != entityToIgnore && ENT(e)->bUsesCollision &&
			   !(ignoreSomeObjects && World_CameraToIgnoreThisObject(e))) {
				float centre[3];
				Entity_GetBoundCentre(Entity_GetPlaceable(e), ENT(e), centre);
				CVector diff = VSub(spherePos, V3(centre[0], centre[1], centre[2]));
				float distance = VMag(diff);

				if(Entity_GetBoundRadius(ENT(e)) + radius > distance) {
					CColModel *eCol = EntityColModel(e);
					int collidedSpheres =
					    CollisionModel_ProcessColModels((const float (*)[4])sphereMat.f, &worldSphereColModel, (const float (*)[4])MAT(e)->f, eCol,
					                                    gaTempSphereColPoints, nil, nil, &Collision_ms_colModelCache);

					if(collidedSpheres != 0 ||
					   (Entity_IsVehicle(ENT(e)) && VEH(e)->m_vehType == VEHICLE_TYPE_CAR && ModelIndex(e) != MI_DODO &&
					    radius + eCol->boundingBox.max.x > distance)) {
						return e;
					}
				}
			}
		}
	}

	return nil;
}

CEntity *
World_TestSphereAgainstWorld(CVector centre, float radius, CEntity *entityToIgnore, bool checkBuildings,
                             bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies,
                             bool ignoreSomeObjects)
{
	CEntity *foundE = nil;

	int minX = World_GetSectorIndexX(centre.x - radius);
	if(minX <= 0) minX = 0;

	int minY = World_GetSectorIndexY(centre.y - radius);
	if(minY <= 0) minY = 0;

	int maxX = World_GetSectorIndexX(centre.x + radius);
#ifdef FIX_BUGS
	if(maxX >= NUMSECTORS_X) maxX = NUMSECTORS_X - 1;
#else
	if(maxX >= NUMSECTORS_X) maxX = NUMSECTORS_X;
#endif

	int maxY = World_GetSectorIndexY(centre.y + radius);
#ifdef FIX_BUGS
	if(maxY >= NUMSECTORS_Y) maxY = NUMSECTORS_Y - 1;
#else
	if(maxY >= NUMSECTORS_Y) maxY = NUMSECTORS_Y;
#endif

	World_AdvanceCurrentScanCode();

	for(int curY = minY; curY <= maxY; curY++) {
		for(int curX = minX; curX <= maxX; curX++) {
			CSector *sector = World_GetSector(curX, curY);
			if(checkBuildings) {
				foundE = TestSphereAgainstSectorList(&sector->m_lists[ENTITYLIST_BUILDINGS], centre, radius, entityToIgnore, false);
				if(foundE) return foundE;

				foundE = TestSphereAgainstSectorList(&sector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], centre, radius, entityToIgnore, false);
				if(foundE) return foundE;
			}
			if(checkVehicles) {
				foundE = TestSphereAgainstSectorList(&sector->m_lists[ENTITYLIST_VEHICLES], centre, radius, entityToIgnore, false);
				if(foundE) return foundE;

				foundE = TestSphereAgainstSectorList(&sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], centre, radius, entityToIgnore, false);
				if(foundE) return foundE;
			}
			if(checkPeds) {
				foundE = TestSphereAgainstSectorList(&sector->m_lists[ENTITYLIST_PEDS], centre, radius, entityToIgnore, false);
				if(foundE) return foundE;

				foundE = TestSphereAgainstSectorList(&sector->m_lists[ENTITYLIST_PEDS_OVERLAP], centre, radius, entityToIgnore, false);
				if(foundE) return foundE;
			}
			if(checkObjects) {
				foundE = TestSphereAgainstSectorList(&sector->m_lists[ENTITYLIST_OBJECTS], centre, radius, entityToIgnore, ignoreSomeObjects);
				if(foundE) return foundE;

				foundE = TestSphereAgainstSectorList(&sector->m_lists[ENTITYLIST_OBJECTS_OVERLAP], centre, radius, entityToIgnore, ignoreSomeObjects);
				if(foundE) return foundE;
			}
			if(checkDummies) {
				foundE = TestSphereAgainstSectorList(&sector->m_lists[ENTITYLIST_DUMMIES], centre, radius, entityToIgnore, false);
				if(foundE) return foundE;

				foundE = TestSphereAgainstSectorList(&sector->m_lists[ENTITYLIST_DUMMIES_OVERLAP], centre, radius, entityToIgnore, false);
				if(foundE) return foundE;
			}
		}
	}
	return foundE;
}

float
World_FindGroundZForCoord(float x, float y)
{
	CColPoint point;
	CEntity *ent;
	CVector p = V3(x, y, 1000.0f);
	if(World_ProcessVerticalLineP(&p, -1000.0f, &point, &ent, true, false, false, false, true, false, nil))
		return point.point.z;
	else
		return 20.0f;
}

float
World_FindGroundZFor3DCoord(float x, float y, float z, bool *found)
{
	CColPoint point;
	CEntity *ent;
	CVector p = V3(x, y, z);
	if(World_ProcessVerticalLineP(&p, -1000.0f, &point, &ent, true, false, false, false, false, false, nil)) {
		if(found) *found = true;
		return point.point.z;
	} else {
		if(found) *found = false;
		return 0.0f;
	}
}

float
World_FindRoofZFor3DCoord(float x, float y, float z, bool *found)
{
	CColPoint point;
	CEntity *ent;
	CVector p = V3(x, y, z);
	if(World_ProcessVerticalLineP(&p, 1000.0f, &point, &ent, true, false, false, false, true, false, nil)) {
		if(found) *found = true;
		return point.point.z;
	} else {
		if(found == nil)
			printf("THERE IS NO MAP BELOW THE FOLLOWING COORS:%f %f %f. (FindGroundZFor3DCoord)\n", x, y,
			       z);
		if(found) *found = false;
		return 20.0f;
	}
}

void
World_RemoveReferencesToDeletedObject(CEntity *pDeletedObject)
{
	// The ped and object pools are handled by the C helpers
	World_RemoveRefsToDeletedFromPeds((CPool*)Pools_GetPedPool(), pDeletedObject);
	int32 i = CPool_GetSize((CPool*)Pools_GetVehiclePool());
	while(--i >= 0) {
		CVehicle *pVehicle = ((CVehicle*)CPool_GetSlot((CPool*)Pools_GetVehiclePool(), i));
		if(pVehicle && (CEntity*)pVehicle != pDeletedObject) {
			Physical_RemoveRefsToEntity(PHYS(pVehicle), pDeletedObject);
			Vehicle_RemoveRefsToVehicle(pVehicle, pDeletedObject);
		}
	}
	World_RemoveRefsToDeletedFromObjects((CPool*)Pools_GetObjectPool(), pDeletedObject);
}

static void
FindObjectsKindaCollidingSectorList(CPtrList *list, const CVector *position, float radius, bool bCheck2DOnly,
                                    int16 *nCollidingEntities, int16 maxEntitiesToFind, CEntity **aEntities)
{
	World_FindObjectsKindaCollidingInList(list, World_GetCurrentScanCode(), position->x, position->y, position->z, radius, bCheck2DOnly, nCollidingEntities, maxEntitiesToFind, (void**)aEntities);
}

void
World_FindObjectsKindaCollidingP(const CVector *position, float radius, bool bCheck2DOnly, int16 *nCollidingEntities,
                                 int16 maxEntitiesToFind, CEntity **aEntities, bool bBuildings, bool bVehicles,
                                 bool bPeds, bool bObjects, bool bDummies)
{
	World_AdvanceCurrentScanCode();
	*nCollidingEntities = 0;
	int32 nStartX, nStartY, nEndX, nEndY;
	World_SectorRange(position->x - radius, position->y - radius, position->x + radius, position->y + radius, &nStartX, &nStartY, &nEndX, &nEndY);
	for(int32 y = nStartY; y <= nEndY; y++) {
		for(int32 x = nStartX; x <= nEndX; x++) {
			CSector *pSector = World_GetSector(x, y);
			if(bBuildings) {
				FindObjectsKindaCollidingSectorList(&pSector->m_lists[ENTITYLIST_BUILDINGS], position, radius, bCheck2DOnly, nCollidingEntities, maxEntitiesToFind, aEntities);
				FindObjectsKindaCollidingSectorList(&pSector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], position, radius, bCheck2DOnly, nCollidingEntities, maxEntitiesToFind, aEntities);
			}
			if(bVehicles) {
				FindObjectsKindaCollidingSectorList(&pSector->m_lists[ENTITYLIST_VEHICLES], position, radius, bCheck2DOnly, nCollidingEntities, maxEntitiesToFind, aEntities);
				FindObjectsKindaCollidingSectorList(&pSector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], position, radius, bCheck2DOnly, nCollidingEntities, maxEntitiesToFind, aEntities);
			}
			if(bPeds) {
				FindObjectsKindaCollidingSectorList(&pSector->m_lists[ENTITYLIST_PEDS], position, radius, bCheck2DOnly, nCollidingEntities, maxEntitiesToFind, aEntities);
				FindObjectsKindaCollidingSectorList(&pSector->m_lists[ENTITYLIST_PEDS_OVERLAP], position, radius, bCheck2DOnly, nCollidingEntities, maxEntitiesToFind, aEntities);
			}
			if(bObjects) {
				FindObjectsKindaCollidingSectorList(&pSector->m_lists[ENTITYLIST_OBJECTS], position, radius, bCheck2DOnly, nCollidingEntities, maxEntitiesToFind, aEntities);
				FindObjectsKindaCollidingSectorList(&pSector->m_lists[ENTITYLIST_OBJECTS_OVERLAP], position, radius, bCheck2DOnly, nCollidingEntities, maxEntitiesToFind, aEntities);
			}
			if(bDummies) {
				FindObjectsKindaCollidingSectorList(&pSector->m_lists[ENTITYLIST_DUMMIES], position, radius, bCheck2DOnly, nCollidingEntities, maxEntitiesToFind, aEntities);
				FindObjectsKindaCollidingSectorList(&pSector->m_lists[ENTITYLIST_DUMMIES_OVERLAP], position, radius, bCheck2DOnly, nCollidingEntities, maxEntitiesToFind, aEntities);
			}
		}
	}
}

static void
FindObjectsIntersectingCubeSectorList(CPtrList *list, const CVector *vecStartPos, const CVector *vecEndPos,
                                      int16 *nIntersecting, int16 maxEntitiesToFind, CEntity **aEntities)
{
	World_FindObjectsIntersectingCubeInList(list, World_GetCurrentScanCode(), vecStartPos, vecEndPos, nIntersecting, maxEntitiesToFind, (void**)aEntities);
}

void
World_FindObjectsIntersectingCubeP(const CVector *vecStartPos, const CVector *vecEndPos, int16 *nIntersecting,
                                   int16 maxEntitiesToFind, CEntity **aEntities, bool bBuildings, bool bVehicles,
                                   bool bPeds, bool bObjects, bool bDummies)
{
	World_AdvanceCurrentScanCode();
	*nIntersecting = 0;
	// The original uses the start position for both corners of the sector range
	int32 nStartX, nStartY, nEndX, nEndY;
	World_SectorRange(vecStartPos->x, vecStartPos->y, vecStartPos->x, vecStartPos->y, &nStartX, &nStartY, &nEndX, &nEndY);
	for(int32 y = nStartY; y <= nEndY; y++) {
		for(int32 x = nStartX; x <= nEndX; x++) {
			CSector *pSector = World_GetSector(x, y);
			if(bBuildings) {
				FindObjectsIntersectingCubeSectorList(&pSector->m_lists[ENTITYLIST_BUILDINGS], vecStartPos, vecEndPos, nIntersecting, maxEntitiesToFind, aEntities);
				FindObjectsIntersectingCubeSectorList(&pSector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], vecStartPos, vecEndPos, nIntersecting, maxEntitiesToFind, aEntities);
			}
			if(bVehicles) {
				FindObjectsIntersectingCubeSectorList(&pSector->m_lists[ENTITYLIST_VEHICLES], vecStartPos, vecEndPos, nIntersecting, maxEntitiesToFind, aEntities);
				FindObjectsIntersectingCubeSectorList(&pSector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], vecStartPos, vecEndPos, nIntersecting, maxEntitiesToFind, aEntities);
			}
			if(bPeds) {
				FindObjectsIntersectingCubeSectorList(&pSector->m_lists[ENTITYLIST_PEDS], vecStartPos, vecEndPos, nIntersecting, maxEntitiesToFind, aEntities);
				FindObjectsIntersectingCubeSectorList(&pSector->m_lists[ENTITYLIST_PEDS_OVERLAP], vecStartPos, vecEndPos, nIntersecting, maxEntitiesToFind, aEntities);
			}
			if(bObjects) {
				FindObjectsIntersectingCubeSectorList(&pSector->m_lists[ENTITYLIST_OBJECTS], vecStartPos, vecEndPos, nIntersecting, maxEntitiesToFind, aEntities);
				FindObjectsIntersectingCubeSectorList(&pSector->m_lists[ENTITYLIST_OBJECTS_OVERLAP], vecStartPos, vecEndPos, nIntersecting, maxEntitiesToFind, aEntities);
			}
			if(bDummies) {
				FindObjectsIntersectingCubeSectorList(&pSector->m_lists[ENTITYLIST_DUMMIES], vecStartPos, vecEndPos, nIntersecting, maxEntitiesToFind, aEntities);
				FindObjectsIntersectingCubeSectorList(&pSector->m_lists[ENTITYLIST_DUMMIES_OVERLAP], vecStartPos, vecEndPos, nIntersecting, maxEntitiesToFind, aEntities);
			}
		}
	}
}

static void
FindObjectsIntersectingAngledCollisionBoxSectorList(CPtrList *list, const CBox *boundingBox,
                                                    const CMatrix *matrix, const CVector *position,
                                                    int16 *nEntitiesFound, int16 maxEntitiesToFind,
                                                    CEntity **aEntities)
{
	for(CPtrNode *pNode = list->first; pNode; pNode = pNode->next) {
		CEntity *pEntity = (CEntity *)pNode->item;
		if(ENT(pEntity)->m_scanCode != World_GetCurrentScanCode()) {
			ENT(pEntity)->m_scanCode = World_GetCurrentScanCode();
			CColSphere sphere;
			CVector vecDistance = VSub(Position(pEntity), *position);
			sphere.bounds.radius = Entity_GetBoundRadius(ENT(pEntity));
			// Multiply3x3(vecDistance, matrix)
			CVector local = VectorMath_VectorTimesMatrix3x3(vecDistance, (const float (*)[4])matrix->f);
			sphere.bounds.center.x = local.x;
			sphere.bounds.center.y = local.y;
			sphere.bounds.center.z = local.z;
			if(CollisionTests_TestSphereBox(&sphere.bounds, boundingBox) && *nEntitiesFound < maxEntitiesToFind) {
				if(aEntities) aEntities[*nEntitiesFound] = pEntity;
				++*nEntitiesFound;
			}
		}
	}
}

void
World_FindObjectsIntersectingAngledCollisionBoxP(const CBox *boundingBox, const CMatrix *matrix,
                                                 const CVector *position, float fStartX, float fStartY, float fEndX,
                                                 float fEndY, int16 *nEntitiesFound, int16 maxEntitiesToFind,
                                                 CEntity **aEntities, bool bBuildings, bool bVehicles, bool bPeds,
                                                 bool bObjects, bool bDummies)
{
	World_AdvanceCurrentScanCode();
	*nEntitiesFound = 0;
	int32 nStartX, nStartY, nEndX, nEndY;
	World_SectorRange(fStartX, fStartY, fEndX, fEndY, &nStartX, &nStartY, &nEndX, &nEndY);
	for(int32 y = nStartY; y <= nEndY; y++) {
		for(int32 x = nStartX; x <= nEndX; x++) {
			CSector *pSector = World_GetSector(x, y);
			if(bBuildings) {
				FindObjectsIntersectingAngledCollisionBoxSectorList(&pSector->m_lists[ENTITYLIST_BUILDINGS], boundingBox, matrix, position, nEntitiesFound, maxEntitiesToFind, aEntities);
				FindObjectsIntersectingAngledCollisionBoxSectorList(&pSector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], boundingBox, matrix, position, nEntitiesFound, maxEntitiesToFind, aEntities);
			}
			if(bVehicles) {
				FindObjectsIntersectingAngledCollisionBoxSectorList(&pSector->m_lists[ENTITYLIST_VEHICLES], boundingBox, matrix, position, nEntitiesFound, maxEntitiesToFind, aEntities);
				FindObjectsIntersectingAngledCollisionBoxSectorList(&pSector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], boundingBox, matrix, position, nEntitiesFound, maxEntitiesToFind, aEntities);
			}
			if(bPeds) {
				FindObjectsIntersectingAngledCollisionBoxSectorList(&pSector->m_lists[ENTITYLIST_PEDS], boundingBox, matrix, position, nEntitiesFound, maxEntitiesToFind, aEntities);
				FindObjectsIntersectingAngledCollisionBoxSectorList(&pSector->m_lists[ENTITYLIST_PEDS_OVERLAP], boundingBox, matrix, position, nEntitiesFound, maxEntitiesToFind, aEntities);
			}
			if(bObjects) {
				FindObjectsIntersectingAngledCollisionBoxSectorList(&pSector->m_lists[ENTITYLIST_OBJECTS], boundingBox, matrix, position, nEntitiesFound, maxEntitiesToFind, aEntities);
				FindObjectsIntersectingAngledCollisionBoxSectorList(&pSector->m_lists[ENTITYLIST_OBJECTS_OVERLAP], boundingBox, matrix, position, nEntitiesFound, maxEntitiesToFind, aEntities);
			}
			if(bDummies) {
				FindObjectsIntersectingAngledCollisionBoxSectorList(&pSector->m_lists[ENTITYLIST_DUMMIES], boundingBox, matrix, position, nEntitiesFound, maxEntitiesToFind, aEntities);
				FindObjectsIntersectingAngledCollisionBoxSectorList(&pSector->m_lists[ENTITYLIST_DUMMIES_OVERLAP], boundingBox, matrix, position, nEntitiesFound, maxEntitiesToFind, aEntities);
			}
		}
	}
}

static void
FindMissionEntitiesIntersectingCubeSectorList(CPtrList *list, const CVector *vecStartPos,
                                              const CVector *vecEndPos, int16 *nIntersecting,
                                              int16 maxEntitiesToFind, CEntity **aEntities, bool bIsVehicleList,
                                              bool bIsPedList)
{
	World_FindMissionEntitiesIntersectingCubeInList(list, World_GetCurrentScanCode(), vecStartPos, vecEndPos, nIntersecting, maxEntitiesToFind, (void**)aEntities, bIsVehicleList, bIsPedList);
}

void
World_FindMissionEntitiesIntersectingCubeP(const CVector *vecStartPos, const CVector *vecEndPos, int16 *nIntersecting,
                                           int16 maxEntitiesToFind, CEntity **aEntities, bool bVehicles, bool bPeds,
                                           bool bObjects)
{
	World_AdvanceCurrentScanCode();
	*nIntersecting = 0;
	int32 nStartX, nStartY, nEndX, nEndY;
	World_SectorRange(vecStartPos->x, vecStartPos->y, vecEndPos->x, vecEndPos->y, &nStartX, &nStartY, &nEndX, &nEndY);
	for(int32 y = nStartY; y <= nEndY; y++) {
		for(int32 x = nStartX; x <= nEndX; x++) {
			CSector *pSector = World_GetSector(x, y);
			if(bVehicles) {
				FindMissionEntitiesIntersectingCubeSectorList(&pSector->m_lists[ENTITYLIST_VEHICLES], vecStartPos, vecEndPos, nIntersecting, maxEntitiesToFind, aEntities, true, false);
				FindMissionEntitiesIntersectingCubeSectorList(&pSector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], vecStartPos, vecEndPos, nIntersecting, maxEntitiesToFind, aEntities, true, false);
			}
			if(bPeds) {
				FindMissionEntitiesIntersectingCubeSectorList(&pSector->m_lists[ENTITYLIST_PEDS], vecStartPos, vecEndPos, nIntersecting, maxEntitiesToFind, aEntities, false, true);
				FindMissionEntitiesIntersectingCubeSectorList(&pSector->m_lists[ENTITYLIST_PEDS_OVERLAP], vecStartPos, vecEndPos, nIntersecting, maxEntitiesToFind, aEntities, false, true);
			}
			if(bObjects) {
				FindMissionEntitiesIntersectingCubeSectorList(&pSector->m_lists[ENTITYLIST_OBJECTS], vecStartPos, vecEndPos, nIntersecting, maxEntitiesToFind, aEntities, false, false);
				FindMissionEntitiesIntersectingCubeSectorList(&pSector->m_lists[ENTITYLIST_OBJECTS_OVERLAP], vecStartPos, vecEndPos, nIntersecting, maxEntitiesToFind, aEntities, false, false);
			}
		}
	}
}

void
World_ClearCarsFromArea(float x1, float y1, float z1, float x2, float y2, float z2)
{
	CPool *pVehiclePool = (CPool*)Pools_GetVehiclePool();
	// The C selector picks the vehicles, their removal stays here
	void *selected[NUMVEHICLES * 2];
	int numSelected = World_SelectCarsToClearFromArea(pVehiclePool, x1, y1, z1, x2, y2, z2, selected, ARRAY_SIZE(selected));
	for(int32 s = 0; s < numSelected; s++)
		RemoveVehicleAndOccupants((CVehicle*)selected[s], pVehiclePool);
}

void
World_ClearPedsFromArea(float x1, float y1, float z1, float x2, float y2, float z2)
{
	CPool *pPedPool = (CPool*)Pools_GetPedPool();
	// The C selector picks the peds, their removal stays here
	void *selected[NUMPEDS * 2];
	int numSelected = World_SelectPedsToClearFromArea(pPedPool, x1, y1, z1, x2, y2, z2, selected, ARRAY_SIZE(selected));
	for(int32 s = 0; s < numSelected; s++)
		Population_RemovePed((CPed*)selected[s]);
}

static void
CallOffChaseForAreaSectorListVehicles(CPtrList *list, float x1, float y1, float x2, float y2, float fStartX,
                                      float fStartY, float fEndX, float fEndY)
{
	World_CallOffChaseForVehiclesInList(list, World_GetCurrentScanCode(), x1, y1, x2, y2, fStartX, fStartY, fEndX, fEndY, FindPlayerVehicle(), (*Timer_GetTimeInMilliseconds()));
}

static void
CallOffChaseForAreaSectorListPeds(CPtrList *list, float x1, float y1, float x2, float y2)
{
	// The C selector picks the peds, calling off their pursuit stays here
	void *selected[NUMPEDS * 2];
	int numSelected = World_SelectPedsToCallOffChase(list, World_GetCurrentScanCode(), x1, y1, x2, y2, FindPlayerPed(), FindPlayerVehicle(), selected, ARRAY_SIZE(selected));
	for(int s = 0; s < numSelected; s++) {
		CPed *pPed = (CPed*)selected[s];
		if(Ped_IsPedInControl((CEntity*)pPed)) {
			if(PED(pPed)->m_nPedType == PEDTYPE_COP)
				CopPed_ClearPursuit(pPed);
			else
				Ped_SetIdle((CEntity*)pPed);
			Ped_SetObjective(pPed, OBJECTIVE_NONE);
		} else {
			PED(pPed)->m_prevObjective = OBJECTIVE_NONE;
			PED(pPed)->m_nLastPedState = PED_IDLE;
		}
	}
}

void
World_CallOffChaseForArea(float x1, float y1, float x2, float y2)
{
	World_AdvanceCurrentScanCode();
	float fStartX = x1 - 10.0f;
	float fStartY = y1 - 10.0f;
	float fEndX = x2 + 10.0f;
	float fEndY = y2 + 10.0f;
	int32 nStartX, nStartY, nEndX, nEndY;
	World_SectorRange(fStartX, fStartY, fEndX, fEndY, &nStartX, &nStartY, &nEndX, &nEndY);
	for(int32 y = nStartY; y <= nEndY; y++) {
		for(int32 x = nStartX; x <= nEndX; x++) {
			CSector *pSector = World_GetSector(x, y);
			CallOffChaseForAreaSectorListVehicles(&pSector->m_lists[ENTITYLIST_VEHICLES], x1, y1, x2, y2, fStartX, fStartY, fEndX, fEndY);
			CallOffChaseForAreaSectorListVehicles(&pSector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], x1, y1, x2, y2, fStartX, fStartY, fEndX, fEndY);
			CallOffChaseForAreaSectorListPeds(&pSector->m_lists[ENTITYLIST_PEDS], x1, y1, x2, y2);
			CallOffChaseForAreaSectorListPeds(&pSector->m_lists[ENTITYLIST_PEDS_OVERLAP], x1, y1, x2, y2);
		}
	}
}

// Destroying a building and releasing it to the pool it came from
static void
DeleteBuilding(CEntity *pEntity)
{
	bool isTreadable = Building_GetIsATreadable(pEntity);
	Entity_DestructEntity(pEntity);
	if(isTreadable)
		CPool_Delete((CPool*)Pools_GetTreadablePool(), pEntity);
	else
		CPool_Delete((CPool*)Pools_GetBuildingPool(), pEntity);
}

void
World_RemoveEntityInsteadOfProcessingIt(CEntity *ent)
{
	if(Entity_IsPed(ENT(ent))) {
		if((CEntity*)FindPlayerPed() == ent)
			World_Remove(ent);
		else
			Population_RemovePed((CPed *)ent);
	} else {
		World_Remove(ent);
		// Destroy and release the entity to its pool
		if(Entity_IsVehicle(ENT(ent))) {
			Entity_DestructEntity(ent);
			CPool_Delete((CPool*)Pools_GetVehiclePool(), ent);
		} else if(Entity_IsObject(ENT(ent))) {
			Entity_DestructEntity(ent);
			CPool_Delete((CPool*)Pools_GetObjectPool(), ent);
		} else if(Entity_IsBuilding(ENT(ent))) {
			DeleteBuilding(ent);
		} else if(Entity_IsDummy(ENT(ent))) {
			Entity_DestructEntity(ent);
			CPool_Delete((CPool*)Pools_GetDummyPool(), ent);
		}
	}
}

void
World_RemoveFallenPeds(void)
{
	// The C selector picks the peds and what to do with them, the effects stay here
	void *selected[NUMPEDS * 2];
	int action[NUMPEDS * 2];
	int numSelected = World_SelectFallenPeds((CPool*)Pools_GetPedPool(), MAP_Z_LOW_LIMIT, selected, action, ARRAY_SIZE(selected));
	for(int s = 0; s < numSelected; s++) {
		CPed *ped = (CPed*)selected[s];
		if(action[s] == 1) {
			CVector pos = Position(ped);
			int closestNode = PathFind_FindNodeClosestToCoorsEx(&pos, PATH_PED, 999999.9f, false, false, false, false);
			CVector newPos;
			PathFind_GetNodePosition(closestNode, &newPos);
			newPos.z += 2.0f;
			Entity_Teleport((CEntity*)ped, &newPos);
			PHYS(ped)->m_vecMoveSpeed.x = 0.0f;
			PHYS(ped)->m_vecMoveSpeed.y = 0.0f;
			PHYS(ped)->m_vecMoveSpeed.z = 0.0f;
		} else {
			Population_RemovePed(ped);
		}
	}
}

void
World_RemoveFallenCars(void)
{
	// The C selector picks the vehicles and what to do with them, the effects stay here
	void *selected[NUMVEHICLES * 2];
	int action[NUMVEHICLES * 2];
	int numSelected = World_SelectFallenCars((CPool*)Pools_GetVehiclePool(), MAP_Z_LOW_LIMIT, FindPlayerVehicle(), selected, action, ARRAY_SIZE(selected));
	for(int s = 0; s < numSelected; s++) {
		CVehicle *veh = (CVehicle*)selected[s];
		if(action[s] == 1) {
			CVector pos = Position(veh);
			int closestNode = PathFind_FindNodeClosestToCoorsEx(&pos, PATH_CAR, 999999.9f, false, false, false, false);
			CVector newPos;
			PathFind_GetNodePosition(closestNode, &newPos);
			newPos.z += 3.0f;
			Entity_Teleport((CEntity*)veh, &newPos);
			PHYS(veh)->m_vecMoveSpeed.x = 0.0f;
			PHYS(veh)->m_vecMoveSpeed.y = 0.0f;
			PHYS(veh)->m_vecMoveSpeed.z = 0.0f;
		} else {
			World_Remove((CEntity*)veh);
			Entity_DestructEntity((CEntity*)veh);
			CPool_Delete((CPool*)Pools_GetVehiclePool(), veh);
		}
	}
}

void
World_StopAllLawEnforcersInTheirTracks(void)
{
	WorldLogic_StopAllLawEnforcersInTheirTracks((CPool*)Pools_GetVehiclePool());
}

void
World_SetAllCarsCanBeDamaged(bool toggle)
{
	WorldLogic_SetAllCarsCanBeDamaged((CPool*)Pools_GetVehiclePool(), toggle);
}

void
World_ExtinguishAllCarFiresInArea(CVector point, float range)
{
	// The C selector picks the vehicles, extinguishing stays here
	void *selected[NUMVEHICLES * 2];
	int numSelected = World_SelectCarsInRangeOfPoint((CPool*)Pools_GetVehiclePool(), point.x, point.y, point.z, range, selected, ARRAY_SIZE(selected));
	for(int s = 0; s < numSelected; s++)
		Vehicle_ExtinguishCarFire((CVehicle*)selected[s]);
}

static void
AddSteamsFromGround(CPtrList *list)
{
	CPtrNode *pNode = list->first;
	while (pNode) {
		Entity_AddSteamsFromGround((CEntity*)pNode->item, nil);
		pNode = pNode->next;
	}
}

void
World_AddParticles(void)
{
	for(int32 y = 0; y < NUMSECTORS_Y; y++) {
		for(int32 x = 0; x < NUMSECTORS_X; x++) {
			CSector *pSector = World_GetSector(x, y);
			AddSteamsFromGround(&pSector->m_lists[ENTITYLIST_BUILDINGS]);
			AddSteamsFromGround(&pSector->m_lists[ENTITYLIST_DUMMIES]);
		}
	}
}

// Removing every entity of a list from the world and releasing it to a pool
static void
RemoveAndDeleteList(CPtrList *list, CPool *pool)
{
	for(CPtrNode *pNode = list->first; pNode; pNode = pNode->next) {
		CEntity *pEntity = (CEntity *)pNode->item;
		World_Remove(pEntity);
		Entity_DestructEntity(pEntity);
		CPool_Delete(pool, pEntity);
	}
}

// Same for the buildings, which come from either the building or the treadable pool
static void
RemoveAndDeleteBuildingList(CPtrList *list)
{
	for(CPtrNode *pNode = list->first; pNode; pNode = pNode->next) {
		CEntity *pEntity = (CEntity *)pNode->item;
		World_Remove(pEntity);
		DeleteBuilding(pEntity);
	}
}

void
World_ShutDown(void)
{
	for(int i = 0; i < NUMSECTORS_X * NUMSECTORS_Y; i++) {
		CSector *pSector = World_GetSector(i % NUMSECTORS_X, i / NUMSECTORS_Y);
		RemoveAndDeleteBuildingList(&pSector->m_lists[ENTITYLIST_BUILDINGS]);
		RemoveAndDeleteList(&pSector->m_lists[ENTITYLIST_VEHICLES], (CPool*)Pools_GetVehiclePool());
		RemoveAndDeleteList(&pSector->m_lists[ENTITYLIST_PEDS], (CPool*)Pools_GetPedPool());
		RemoveAndDeleteList(&pSector->m_lists[ENTITYLIST_OBJECTS], (CPool*)Pools_GetObjectPool());
		RemoveAndDeleteList(&pSector->m_lists[ENTITYLIST_DUMMIES], (CPool*)Pools_GetDummyPool());
#ifndef FIX_BUGS
		PtrList_Flush(&pSector->m_lists[ENTITYLIST_BUILDINGS]);
		PtrList_Flush(&pSector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP]);
		PtrList_Flush(&pSector->m_lists[ENTITYLIST_DUMMIES]);
		PtrList_Flush(&pSector->m_lists[ENTITYLIST_DUMMIES_OVERLAP]);
#endif
	}
	for(int32 i = 0; i < NUM_LEVELS; i++) {
		for(CPtrNode *pNode = World_ms_bigBuildingsList[i].first; pNode; pNode = pNode->next) {
			CEntity *pEntity = (CEntity *)pNode->item;
			// Maybe remove from world here?
			DeleteBuilding(pEntity);
		}
		PtrList_Flush(&World_ms_bigBuildingsList[i]);
	}
	for(int i = 0; i < NUMSECTORS_X * NUMSECTORS_Y; i++) {
		CSector *pSector = World_GetSector(i % NUMSECTORS_X, i / NUMSECTORS_Y);
#ifdef FIX_BUGS
		PtrList_Flush(&pSector->m_lists[ENTITYLIST_BUILDINGS]);
		PtrList_Flush(&pSector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP]);
		PtrList_Flush(&pSector->m_lists[ENTITYLIST_DUMMIES]);
		PtrList_Flush(&pSector->m_lists[ENTITYLIST_DUMMIES_OVERLAP]);
#endif
		if(pSector->m_lists[ENTITYLIST_BUILDINGS].first) {
			sprintf(gString, "Building list %d,%d not empty\n", i % NUMSECTORS_X, i / NUMSECTORS_Y);
			PtrList_Flush(&pSector->m_lists[ENTITYLIST_BUILDINGS]);
		}
		if(pSector->m_lists[ENTITYLIST_DUMMIES].first) {
			sprintf(gString, "Dummy list %d,%d not empty\n", i % NUMSECTORS_X, i / NUMSECTORS_Y);
			PtrList_Flush(&pSector->m_lists[ENTITYLIST_DUMMIES]);
		}
		if(pSector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP].first) {
			sprintf(gString, "Building overlap list %d,%d not empty\n", i % NUMSECTORS_X, i / NUMSECTORS_Y);
			PtrList_Flush(&pSector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP]);
		}
		if(pSector->m_lists[ENTITYLIST_VEHICLES_OVERLAP].first) {
			sprintf(gString, "Vehicle overlap list %d,%d not empty\n", i % NUMSECTORS_X, i / NUMSECTORS_Y);
			PtrList_Flush(&pSector->m_lists[ENTITYLIST_VEHICLES_OVERLAP]);
		}
		if(pSector->m_lists[ENTITYLIST_PEDS_OVERLAP].first) {
			sprintf(gString, "Ped overlap list %d,%d not empty\n", i % NUMSECTORS_X, i / NUMSECTORS_Y);
			PtrList_Flush(&pSector->m_lists[ENTITYLIST_PEDS_OVERLAP]);
		}
		if(pSector->m_lists[ENTITYLIST_OBJECTS_OVERLAP].first) {
			sprintf(gString, "Object overlap list %d,%d not empty\n", i % NUMSECTORS_X, i / NUMSECTORS_Y);
			PtrList_Flush(&pSector->m_lists[ENTITYLIST_OBJECTS_OVERLAP]);
		}
		if(pSector->m_lists[ENTITYLIST_DUMMIES_OVERLAP].first) {
			sprintf(gString, "Dummy overlap list %d,%d not empty\n", i % NUMSECTORS_X, i / NUMSECTORS_Y);
			PtrList_Flush(&pSector->m_lists[ENTITYLIST_DUMMIES_OVERLAP]);
		}
	}
	PtrList_Flush(&World_ms_listMovingEntityPtrs);
}

void
World_ClearForRestart(void)
{
	if(CutsceneMgr_HasLoaded()) CutsceneMgr_DeleteCutsceneData();
	ProjectileInfo_RemoveAllProjectiles();
	Object_DeleteAllTempObjects();
	Object_DeleteAllMissionObjects();
	Population_ConvertAllObjectsToDummyObjects();
	for(int i = 0; i < NUMSECTORS_X * NUMSECTORS_Y; i++) {
		CSector *pSector = World_GetSector(i % NUMSECTORS_X, i / NUMSECTORS_Y);
		RemoveAndDeleteList(&pSector->m_lists[ENTITYLIST_PEDS], (CPool*)Pools_GetPedPool());
		for(CPtrNode *pNode = World_ms_bigBuildingsList[LEVEL_GENERIC].first; pNode; pNode = pNode->next) {
			CVehicle *pVehicle = (CVehicle *)pNode->item;
			if(pVehicle && Entity_IsVehicle(ENT(pVehicle)) && VEH(pVehicle)->m_vehType == VEHICLE_TYPE_PLANE) {
				World_Remove((CEntity*)pVehicle);
				Entity_DestructEntity((CEntity*)pVehicle);
				CPool_Delete((CPool*)Pools_GetVehiclePool(), pVehicle);
			}
		}
		RemoveAndDeleteList(&pSector->m_lists[ENTITYLIST_VEHICLES], (CPool*)Pools_GetVehiclePool());
	}
	Pools_CheckPoolsEmpty();
}

void
World_RepositionCertainDynamicObjects(void)
{
	int32 i = CPool_GetSize((CPool*)Pools_GetDummyPool());
	while(--i >= 0) {
		CEntity *dummy = ((CEntity*)CPool_GetSlot((CPool*)Pools_GetDummyPool(), i));
		if(dummy) { World_RepositionOneObject(dummy); }
	}
}

void
World_RepositionOneObject(CEntity *pEntity)
{
	int16 modelId = ModelIndex(pEntity);
	CMatrix *mat = MAT(pEntity);
	if (modelId == MI_PARKINGMETER || modelId == MI_PHONEBOOTH1 || modelId == MI_WASTEBIN ||
		modelId == MI_BIN || modelId == MI_POSTBOX1 || modelId == MI_NEWSSTAND || modelId == MI_TRAFFICCONE ||
		modelId == MI_DUMP1 || modelId == MI_ROADWORKBARRIER1 || modelId == MI_BUSSIGN1 || modelId == MI_NOPARKINGSIGN1 ||
		modelId == MI_PHONESIGN || modelId == MI_FIRE_HYDRANT || modelId == MI_BOLLARDLIGHT ||
		modelId == MI_PARKTABLE || modelId == MI_PARKINGMETER2 || modelId == MI_TELPOLE02 ||
		modelId == MI_PARKBENCH || modelId == MI_BARRIER1 || IsTreeModel(modelId)
		) {
		CColModel* pColModel = EntityColModel(pEntity);
		float fBoundingBoxMinZ = pColModel->boundingBox.min.z;
		float fHeight = pColModel->boundingBox.max.z - pColModel->boundingBox.min.z;
		if (fHeight < OBJECT_REPOSITION_OFFSET_Z) fHeight = OBJECT_REPOSITION_OFFSET_Z;
		mat->pz = World_FindGroundZFor3DCoord(mat->px, mat->py,
			mat->pz + fHeight, nil) -
			fBoundingBoxMinZ;
		UpdateRWAndFrame(pEntity);
	} else if(IsLightThatNeedsRepositioning(modelId)) {
		CVector position = Position(pEntity);
		CColModel* pColModel = EntityColModel(pEntity);
		float fBoundingBoxMinZ = pColModel->boundingBox.min.z;
		float fHeight = pColModel->boundingBox.max.z - pColModel->boundingBox.min.z;
		if (fHeight < OBJECT_REPOSITION_OFFSET_Z) fHeight = OBJECT_REPOSITION_OFFSET_Z;
		if (pColModel->numBoxes == 1)
			position = MatTimes(pEntity, V3(
				(pColModel->boxes[0].bounds.min.x + pColModel->boxes[0].bounds.max.x) / 2,
				(pColModel->boxes[0].bounds.min.y + pColModel->boxes[0].bounds.max.y) / 2,
				pColModel->boxes[0].bounds.min.z));
		else if (pColModel->numSpheres > 0) {
			position.z = 1000.0f;
			for (int i = 0; i < pColModel->numSpheres; i++) {
				if (pColModel->spheres[i].bounds.center.z < position.z)
					position = CV(pColModel->spheres[i].bounds.center);
			}
			if (position.z < 1000.0f)
				position = MatTimes(pEntity, position);
		}
		mat->pz = World_FindGroundZFor3DCoord(position.x, position.y, mat->pz + fHeight, nil) - fBoundingBoxMinZ;
		UpdateRWAndFrame(pEntity);
	}
	if(modelId == MI_BUOY) {
		bool bFound = true;
		float fGroundZ = World_FindGroundZFor3DCoord(mat->px, mat->py,
		                                             mat->pz + OBJECT_REPOSITION_OFFSET_Z, &bFound);
		(void)fGroundZ;
		CColModel *pColModel = EntityColModel(pEntity);
		float fHeight = pColModel->boundingBox.max.z - pColModel->boundingBox.min.z;
		mat->pz = 0.2f * fHeight + 6.0f - 0.5f * fHeight;
	}
}

void
World_SetCarsOnFire(float x, float y, float z, float radius, CEntity *reason)
{
	// The C selector picks the vehicles, starting the fire stays here
	void *selected[NUMVEHICLES * 2];
	int numSelected = World_SelectCarsToSetOnFire((CPool*)Pools_GetVehiclePool(), x, y, z, radius, selected, ARRAY_SIZE(selected));
	for(int s = 0; s < numSelected; s++)
		FireManager_StartFireOn(&gFireManager, (CEntity*)selected[s], reason, 0.8f, true);
}

void
World_SetPedsChoking(float x, float y, float z, float radius, CEntity* reason)
{
	// The C selector picks the peds, their reaction stays here
	void *selected[NUMPEDS * 2];
	int numSelected = World_SelectPedsToChoke((CPool*)Pools_GetPedPool(), x, y, z, radius, selected, ARRAY_SIZE(selected));
	for(int s = 0; s < numSelected; s++) {
		CEntity *pPed = (CEntity*)selected[s];
		if (!Ped_IsPlayer(pPed))
			Ped_SetFleePosition(pPed, x, y, 10000);
#ifdef FIX_BUGS
		Ped_InflictDamage(pPed, reason, WEAPONTYPE_TEARGAS, 1.0f, PEDPIECE_TORSO, 0);
#else
		Ped_InflictDamage(pPed, nil, WEAPONTYPE_TEARGAS, 1.0f, PEDPIECE_TORSO, 0);
#endif
	}
}

void
World_SetPedsOnFire(float x, float y, float z, float radius, CEntity *reason)
{
	// The C selector picks the peds, starting the fire stays here
	void *selected[NUMPEDS * 2];
	int numSelected = World_SelectPedsToSetOnFire((CPool*)Pools_GetPedPool(), x, y, z, radius, selected, ARRAY_SIZE(selected));
	for(int s = 0; s < numSelected; s++)
		FireManager_StartFireOn(&gFireManager, (CEntity*)selected[s], reason, 0.8f, true);
}

void
World_RemoveStaticObjects(void)
{
	for(int i = 0; i < NUMSECTORS_X * NUMSECTORS_Y; i++) {
		CSector *pSector = World_GetSector(i % NUMSECTORS_X, i / NUMSECTORS_Y);
		RemoveAndDeleteBuildingList(&pSector->m_lists[ENTITYLIST_BUILDINGS]);
		RemoveAndDeleteList(&pSector->m_lists[ENTITYLIST_OBJECTS], (CPool*)Pools_GetObjectPool());
		RemoveAndDeleteList(&pSector->m_lists[ENTITYLIST_DUMMIES], (CPool*)Pools_GetDummyPool());
		PtrList_Flush(&pSector->m_lists[ENTITYLIST_BUILDINGS]);
		PtrList_Flush(&pSector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP]);
		PtrList_Flush(&pSector->m_lists[ENTITYLIST_DUMMIES]);
		PtrList_Flush(&pSector->m_lists[ENTITYLIST_DUMMIES_OVERLAP]);
	}
}

// Advancing the animations of an animated clump entity, off screen peds and vehicles skip the rendering part
static void
UpdateEntityAnimations(CEntity *ent)
{
	if (Entity_IsObject(ENT(ent)))
		RpAnimBlendClumpUpdateAnimations(Clump(ent), Timer_GetTimeStepNonClippedInSeconds(), true);
	else {
		if (!ENT(ent)->bOffscreen)
			ENT(ent)->bOffscreen = !Entity_IsOnScreen(ent);
		RpAnimBlendClumpUpdateAnimations(Clump(ent), Timer_GetTimeStepInSeconds(), !ENT(ent)->bOffscreen);
	}
}

// Processing the control of a moving entity, or removing it when it was flagged for removal
static void
ProcessControlOrRemove(CEntity *movingEnt)
{
	if(ENT(movingEnt)->bRemoveFromWorld) {
		World_RemoveEntityInsteadOfProcessingIt(movingEnt);
	} else {
		Entity_ProcessControl(movingEnt);
		if(Entity_GetIsStatic(ENT(movingEnt))) { Physical_RemoveFromMovingListImpl(movingEnt); }
	}
}

// Keeping a ped standing on a vehicle glued to it after the vehicle collisions moved it
static void
GluePedToVehicle(CEntity *movingPed)
{
	CPedData *ped = PED(movingPed);
	CEntity *surface = (CEntity*)ped->m_pCurrentPhysSurface;
	CVector surfacePoint = MatTimes(surface, V3(ped->surf_rel_origin.x, ped->surf_rel_origin.y, ped->surf_rel_origin.z));
	CVector offset = VSub(surfacePoint, Position(surface));
	ped->m_vecOffsetFromPhysSurface.x = offset.x;
	ped->m_vecOffsetFromPhysSurface.y = offset.y;
	ped->m_vecOffsetFromPhysSurface.z = offset.z;

	CVector carriedPos = surfacePoint;
	carriedPos.z += FEET_OFFSET;
	MAT(movingPed)->px = carriedPos.x;
	MAT(movingPed)->py = carriedPos.y;
	MAT(movingPed)->pz = carriedPos.z;

	CVector surfaceVelocity;
	Physical_GetSpeedAt(surface, &offset, &surfaceVelocity);
	PHYS(movingPed)->m_vecMoveSpeed.x = surfaceVelocity.x + ped->m_moved.x;
	PHYS(movingPed)->m_vecMoveSpeed.y = surfaceVelocity.y + ped->m_moved.y;
	PHYS(movingPed)->m_vecMoveSpeed.z = surfaceVelocity.z;

	UpdateRWAndFrame(movingPed);
	Physical_RemoveAndAddImpl(movingPed);
}

void
World_Process(void)
{
	if(!((*Timer_GetFrameCounter()) & 63)) References_PruneAllReferencesInWorld();

	if(World_bProcessCutsceneOnly) {
		for(int i = 0; i < NUMCUTSCENEOBJECTS; i++) {
			CEntity *csObj = (CEntity*)CutsceneMgr_GetCutsceneObject(i);
			if(csObj && PHYS(csObj)->m_entryInfoList.first) {
				if(ENT(csObj)->m_rwObject && RwObjectGetType(ENT(csObj)->m_rwObject) == rpCLUMP &&
				   RpAnimBlendClumpGetFirstAssociation(Clump(csObj)))
					UpdateEntityAnimations(csObj);
				Entity_ProcessControl(csObj);
				Entity_ProcessCollision(csObj);
				UpdateRWAndFrame(csObj);
			}
		}
		RecordChase_ProcessControlCars();
		RecordChase_SaveOrRetrieveCarPositions();
	} else {
		CPtrNode *node;
		for(node = World_ms_listMovingEntityPtrs.first; node; node = node->next) {
			CEntity *movingEnt = (CEntity *)node->item;
			if(!ENT(movingEnt)->bRemoveFromWorld && ENT(movingEnt)->m_rwObject && RwObjectGetType(ENT(movingEnt)->m_rwObject) == rpCLUMP &&
			   RpAnimBlendClumpGetFirstAssociation(Clump(movingEnt)))
				UpdateEntityAnimations(movingEnt);
		}
		for(node = World_ms_listMovingEntityPtrs.first; node; node = node->next)
			ProcessControlOrRemove((CEntity *)node->item);
		World_bForceProcessControl = true;
		for(node = World_ms_listMovingEntityPtrs.first; node; node = node->next) {
			CEntity *movingEnt = (CEntity *)node->item;
			if(ENT(movingEnt)->bWasPostponed)
				ProcessControlOrRemove(movingEnt);
		}
		World_bForceProcessControl = false;
		if(Replay_IsPlayingBack()) {
			for(node = World_ms_listMovingEntityPtrs.first; node; node = node->next) {
				CEntity *movingEnt = (CEntity *)node->item;
				ENT(movingEnt)->bIsInSafePosition = true;
				UpdateRWAndFrame(movingEnt);
			}
		} else {
			World_bNoMoreCollisionTorque = false;
			for(node = World_ms_listMovingEntityPtrs.first; node; node = node->next) {
				CEntity *movingEnt = (CEntity *)node->item;
				if(!ENT(movingEnt)->bIsInSafePosition) {
					Entity_ProcessCollision(movingEnt);
					UpdateRWAndFrame(movingEnt);
				}
			}
			World_bNoMoreCollisionTorque = true;
			for(int i = 0; i < 4; i++) {
				for(node = World_ms_listMovingEntityPtrs.first; node; node = node->next) {
					CEntity *movingEnt = (CEntity *)node->item;
					if(!ENT(movingEnt)->bIsInSafePosition) {
						Entity_ProcessCollision(movingEnt);
						UpdateRWAndFrame(movingEnt);
					}
				}
			}
			for(node = World_ms_listMovingEntityPtrs.first; node; node = node->next) {
				CEntity *movingEnt = (CEntity *)node->item;
				if(!ENT(movingEnt)->bIsInSafePosition) {
					ENT(movingEnt)->bIsStuck = true;
					Entity_ProcessCollision(movingEnt);
					UpdateRWAndFrame(movingEnt);
					if(!ENT(movingEnt)->bIsInSafePosition) { ENT(movingEnt)->bIsStuck = true; }
				}
			}
			World_bSecondShift = false;
			for(node = World_ms_listMovingEntityPtrs.first; node; node = node->next) {
				CEntity *movingEnt = (CEntity *)node->item;
				if(!ENT(movingEnt)->bIsInSafePosition) {
					Entity_ProcessShift(movingEnt);
					UpdateRWAndFrame(movingEnt);
					if(!ENT(movingEnt)->bIsInSafePosition) { ENT(movingEnt)->bIsStuck = true; }
				}
			}
			World_bSecondShift = true;
			for(node = World_ms_listMovingEntityPtrs.first; node; node = node->next) {
				CEntity *movingEnt = (CEntity *)node->item;
				if(!ENT(movingEnt)->bIsInSafePosition) {
					Entity_ProcessShift(movingEnt);
					UpdateRWAndFrame(movingEnt);
					if(!ENT(movingEnt)->bIsInSafePosition) {
						ENT(movingEnt)->bIsStuck = true;
						if(ENT(movingEnt)->m_status == STATUS_PLAYER) {
							// Slow a stuck player down and move it by its speed
							printf("STUCK: Final Step: Player Entity %d Is Stuck\n", ModelIndex(movingEnt));
							float slow = Pow(0.707f, (*Timer_GetTimeStep()));
							PHYS(movingEnt)->m_vecMoveSpeed.x *= slow;
							PHYS(movingEnt)->m_vecMoveSpeed.y *= slow;
							PHYS(movingEnt)->m_vecMoveSpeed.z *= slow;
							Physical_ApplyMoveSpeed(Entity_GetPlaceable(movingEnt), PHYS(movingEnt), (*Timer_GetTimeStep()));
							Physical_ApplyTurnSpeed(Entity_GetPlaceable(movingEnt), PHYS(movingEnt), (*Timer_GetTimeStep()));
						}
					}
				}
			}
		}
		for(node = World_ms_listMovingEntityPtrs.first; node; node = node->next) {
			CEntity *movingEnt = (CEntity *)node->item;
			if(Entity_IsPed(ENT(movingEnt))) {
				CPed *movingPed = (CPed *)movingEnt;
				CPedData *ped = PED(movingPed);
				// Re-sync vehicle-carried peds after all vehicle collision movement has finished
				if(rouz.glue_on_vehs && !ped->bInVehicle && ped->bIsStanding &&
				   ped->m_pCurrentPhysSurface && Entity_IsVehicle(ENT(ped->m_pCurrentPhysSurface)) &&
				   VEH(ped->m_pCurrentPhysSurface)->m_vehType != VEHICLE_TYPE_BOAT)
					GluePedToVehicle(movingEnt);

				if(ped->bInVehicle && ped->m_nPedState != PED_EXIT_TRAIN ||
				   PedLogic_EnteringCar(ped)) {
					CVehicle *movingCar = ped->m_pMyVehicle;
					if(movingCar) {
						// There are no trains in this game, GTA_TRAIN is never defined
						switch(ped->m_nPedState) {
						case PED_ENTER_CAR:
						case PED_CARJACK: Ped_EnterCar(movingPed); break;
						case PED_DRAG_FROM_CAR: Ped_BeingDraggedFromCar(movingPed); break;
						case PED_EXIT_CAR: Ped_ExitCar(movingPed); break;
						case PED_ARRESTED:
							if(ped->m_nLastPedState == PED_DRAG_FROM_CAR) {
								Ped_BeingDraggedFromCar(movingPed);
								break;
							}
							// fall through
						default: Ped_SetPedPositionInCar(movingPed); break;
						}
						UpdateRWAndFrame(movingEnt);
					} else {
						ped->bInVehicle = false;
						Ped_QuitEnteringCar(movingPed);
					}
				} else if (ped->m_attachedTo) {
					Ped_PositionAttachedPed(movingPed);
					UpdateRWAndFrame(movingEnt);
				}
			}
		}
		Messages_Process();
		PlayerInfo_Process(&World_Players[World_PlayerInFocus]);
		RecordChase_SaveOrRetrieveCarPositions();
		if(((*Timer_GetFrameCounter()) & 7) == 1) {
			World_RemoveFallenPeds();
		} else if(((*Timer_GetFrameCounter()) & 7) == 5) {
			World_RemoveFallenCars();
		}
	}
}

static void
TriggerExplosionSectorList(CPtrList *list, const CVector *position, float fRadius, float fPower,
                           CEntity *pCreator, bool bProcessVehicleBombTimer)
{
	for(CPtrNode *pNode = list->first; pNode; pNode = pNode->next) {
		CEntity *pEntity = (CEntity *)pNode->item;
		CVector vecDistance = VSub(Position(pEntity), *position);
		float fMagnitude = VMag(vecDistance);
		if(fRadius > fMagnitude) {
			Weapon_BlowUpExplosiveThings(pEntity);
			CPed *pPed = (CPed *)pEntity;
			CObject *pObject = (CObject *)pEntity;
			CVehicle *pVehicle = (CVehicle *)pEntity;
			if(!ENT(pEntity)->bExplosionProof && (!Entity_IsPed(ENT(pEntity)) || !PED(pPed)->bInVehicle)) {
				if(Entity_GetIsStatic(ENT(pEntity))) {
					if(Entity_IsObject(ENT(pEntity))) {
						if (fPower > OBJ(pObject)->m_fUprootLimit || IsFence(ModelIndex(pObject))) {
							if (IsGlass(ModelIndex(pObject))) {
								Glass_WindowRespondsToExplosion(pEntity, *position);
							} else {
								ENT(pObject)->bIsStatic = false;
								Physical_AddToMovingListImpl(pEntity);
								int16 modelId = ModelIndex(pEntity);
								if(modelId != MI_FIRE_HYDRANT ||
								   OBJ(pObject)->bHasBeenDamaged) {
									if(Entity_IsObject(ENT(pEntity)) &&
									   modelId != MI_EXPLODINGBARREL &&
									   modelId != MI_PETROLPUMP && modelId != MI_PETROLPUMP2)
										OBJ(pObject)->bHasBeenDamaged = true;
								} else {
									// Make the fire hydrant spray water
									CVector pos = Position(pEntity);
									CVector target = V3(0.0f, 0.0f, 0.0f);
									CRGBA color = RGBA_Make(0, 0, 0, 0);
									pos.z -= 0.5f;
									ParticleObject_AddObjectFull(POBJECT_FIRE_HYDRANT, &pos, &target, 0.0f, 0, &color, true);
									OBJ(pObject)->bHasBeenDamaged = true;
								}
							}
						}
						if(Entity_GetIsStatic(ENT(pEntity))) {
							float fDamageMultiplier =
							    (fRadius - fMagnitude) * 2.0f / fRadius;
							float fDamage = World_FireDamage(fDamageMultiplier);
							Object_ObjectDamage(pObject, fDamage);
						}
					} else {
						ENT(pEntity)->bIsStatic = false;
						Physical_AddToMovingListImpl(pEntity);
					}
				}
				if(!Entity_GetIsStatic(ENT(pEntity))) {
					// The C helpers give the damage multiplier and the force of the explosion
					float fDamageMultiplier = World_ExplosionDamageMultiplier(fRadius, fMagnitude);
					CVector vecForceDir;
					World_ExplosionForce(&vecDistance, fPower, PHYS(pEntity)->m_fMass, fDamageMultiplier, fMagnitude, pEntity == (CEntity*)FindPlayerPed(), &vecForceDir);
					Physical_ApplyMoveForce(PHYS(pEntity), vecForceDir.x, vecForceDir.y, vecForceDir.z);
					if(!ENT(pEntity)->bPedPhysics) {
						float fBoundRadius = Entity_GetBoundRadius(ENT(pEntity));
						float fDistanceZ = position->z - Position(pEntity).z;
						float fPointZ = World_ExplosionTurnPointZ(fDistanceZ, fBoundRadius);
						Physical_ApplyTurnForce(Entity_GetPlaceable(pEntity), PHYS(pEntity), vecForceDir.x, vecForceDir.y, vecForceDir.z,
						                        0.0f, 0.0f, fPointZ);
					}
					switch(ENT(pEntity)->m_type) {
					case ENTITY_TYPE_VEHICLE: {
						CVector zero = V3(0.0f, 0.0f, 0.0f);
						if(ENT(pEntity)->m_status == STATUS_SIMPLE) {
							ENT(pEntity)->m_status = STATUS_PHYSICS;
							CarCtrl_SwitchVehicleToRealPhysics(pVehicle);
						}
						Vehicle_InflictDamageAt(pVehicle, pCreator, WEAPONTYPE_EXPLOSION,
						                        1100.0f * fDamageMultiplier, &zero);
						if(bProcessVehicleBombTimer) {
							if(VEH(pVehicle)->m_nBombTimer) VEH(pVehicle)->m_nBombTimer /= 10;
						}
						break;
					}
					case ENTITY_TYPE_PED: {
						int8 direction = Ped_GetLocalDirection(pEntity, -vecForceDir.x, -vecForceDir.y);
						PED(pPed)->bIsStanding = false;
						Physical_ApplyMoveForce(PHYS(pPed), 0.0f, 0.0f, 2.0f);
						float fDamage = 250.0f * fDamageMultiplier;
						Ped_InflictDamage(pEntity, pCreator, WEAPONTYPE_EXPLOSION, fDamage,
						                  PEDPIECE_TORSO, direction);
						if(PED(pPed)->m_nPedState != PED_DIE)
							Ped_SetFall(pPed, 2000, direction + ANIM_STD_HIGHIMPACT_FRONT, 0);
						if(pCreator && Entity_IsPed(ENT(pCreator))) {
							eEventType eventType = EVENT_SHOOT_PED;
							if(PED(pPed)->m_nPedType == PEDTYPE_COP) eventType = EVENT_SHOOT_COP;
							Events_RegisterEntity(eventType, EVENT_ENTITY_PED, pEntity, (CPed *)pCreator, 10000);
							Ped_RegisterThreatWithGangPeds(pPed, pCreator);
						}
						break;
					}
					case ENTITY_TYPE_OBJECT:
						Object_ObjectDamage(pObject, 300.0f * fDamageMultiplier);
						break;
					default: break;
					}
				}
			}
		}
	}
}

void
World_TriggerExplosionP(const CVector *position, float fRadius, float fPower, CEntity *pCreator,
                        bool bProcessVehicleBombTimer)
{
	int32 nStartX, nStartY, nEndX, nEndY;
	World_SectorRangeClamped(position->x - fRadius, position->y - fRadius, position->x + fRadius, position->y + fRadius, &nStartX, &nStartY, &nEndX, &nEndY);
	for(int32 y = nStartY; y <= nEndY; y++) {
		for(int32 x = nStartX; x <= nEndX; x++) {
			CSector *pSector = World_GetSector(x, y);
			TriggerExplosionSectorList(&pSector->m_lists[ENTITYLIST_VEHICLES], position, fRadius, fPower, pCreator, bProcessVehicleBombTimer);
			TriggerExplosionSectorList(&pSector->m_lists[ENTITYLIST_PEDS], position, fRadius, fPower, pCreator, bProcessVehicleBombTimer);
			TriggerExplosionSectorList(&pSector->m_lists[ENTITYLIST_OBJECTS], position, fRadius, fPower, pCreator, bProcessVehicleBombTimer);
		}
	}
}

void
World_UseDetonator(CEntity *pEntity)
{
	WorldLogic_UseDetonator((CPool*)Pools_GetVehiclePool(), pEntity);
	ProjectileInfo_RemoveDetonatorProjectiles();
}

// A vertical line test in the one sector under the start of the line
static bool
VerticalLineInSectorOf(const CVector *start, const CVector *end, CColPoint *colpoint, CEntity **entity)
{
	CColLine line = MakeLine(start, end);
	return ProcessVerticalLineSector(World_GetSector(World_GetSectorIndexX(start->x), World_GetSectorIndexY(start->y)),
		&line, colpoint, entity, true, false, false, false, false, false, nil);
}

bool
World_IsWanderPathClearP(const CVector *point1, const CVector *point2, float distance, int maxSteps)
{
	if (General_AbsDiffAbove(point1->z, point2->z, distance))
		return false;
	if (!World_GetIsLineOfSightClearP(point1, point2, true, false, false, false, false, false, false))
		return false;
	CVector vecBetween = VSub(*point2, *point1);
	uint32 nSteps = World_WanderPathSteps(VMag(vecBetween), maxSteps);
	if (nSteps == 0)
		return true;
	Normalise3(&vecBetween);
	uint32 step = 1;
	for (step = 1; step < nSteps; step++) {
		CVector posThisStep = VAdd(*point1, VScale(vecBetween, (float)step));
		float level;
		if (!WaterLevel_GetWaterLevelXYZ(posThisStep.x, posThisStep.y, posThisStep.z, &level, false))
			continue;
		posThisStep.z = level;
		World_AdvanceCurrentScanCode();

		CVector vecCheckedPos = V3(posThisStep.x, posThisStep.y, World_HigherZ(point1->z, point2->z));
		CColPoint colpoint;
		CEntity* entity;
		if (!VerticalLineInSectorOf(&posThisStep, &vecCheckedPos, &colpoint, &entity))
			return false;
	}

	CVector posThisStep = *point1;
	World_AdvanceCurrentScanCode();
	CVector vecCheckedPos = V3(posThisStep.x, posThisStep.y, point1->z - 5.0f);

	CColPoint colpoint;
	CEntity* entity;
	if (!VerticalLineInSectorOf(&posThisStep, &vecCheckedPos, &colpoint, &entity))
		return false;

	float heightNextStep = colpoint.point.z + 0.5f;
	for (step = 1; step < nSteps; step++) {
		CVector posThisStep = VAdd(*point1, VScale(vecBetween, (float)step));
		posThisStep.z = heightNextStep;
		World_AdvanceCurrentScanCode();
		CVector vecCheckedPos = V3(posThisStep.x, posThisStep.y, heightNextStep - 2.0f);
		if (!VerticalLineInSectorOf(&posThisStep, &vecCheckedPos, &colpoint, &entity))
			return false;
		if (General_AbsDiffAbove(colpoint.point.z, heightNextStep, 1.0f))
			return false;
		heightNextStep = colpoint.point.z + 0.5f;
	}
	return true;
}
//- rouz edit (Claude)
