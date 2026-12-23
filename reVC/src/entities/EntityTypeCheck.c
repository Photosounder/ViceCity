//+ rouz edit (Claude)
// Debug-build checks that entity accessor macros are used on entities of the matching former C++ class, see EntityTypeCheck.h
#include "common.h"
#include "EntityLayout.h"
#include "Timer.h"
#include "EntityTypeCheck.h"
#include <stdio.h>
#include <string.h>

#ifdef DEBUG

#define ENTCHK_NUM_CLASSES (ENTCLASS_TRAIN + 1)
#define ENTCHK_SITE_TABLE_SIZE 4096
#define ENTCHK_LOG_FILE "entity_type_check.log"

// The base class of each former C++ entity class, the root ENTCLASS_ENTITY maps to itself
static const unsigned char gEntClassParent[ENTCHK_NUM_CLASSES] = {
	[ENTCLASS_ENTITY] = ENTCLASS_ENTITY,
	[ENTCLASS_BUILDING] = ENTCLASS_ENTITY,
	[ENTCLASS_TREADABLE] = ENTCLASS_BUILDING,
	[ENTCLASS_SOLID] = ENTCLASS_BUILDING,
	[ENTCLASS_DUMMY] = ENTCLASS_ENTITY,
	[ENTCLASS_DUMMYOBJECT] = ENTCLASS_DUMMY,
	[ENTCLASS_PHYSICAL] = ENTCLASS_ENTITY,
	[ENTCLASS_OBJECT] = ENTCLASS_PHYSICAL,
	[ENTCLASS_CUTSCENEOBJECT] = ENTCLASS_OBJECT,
	[ENTCLASS_PROJECTILE] = ENTCLASS_OBJECT,
	[ENTCLASS_STINGERSEGMENT] = ENTCLASS_OBJECT,
	[ENTCLASS_PED] = ENTCLASS_PHYSICAL,
	[ENTCLASS_PLAYERPED] = ENTCLASS_PED,
	[ENTCLASS_CIVILIANPED] = ENTCLASS_PED,
	[ENTCLASS_COPPED] = ENTCLASS_PED,
	[ENTCLASS_EMERGENCYPED] = ENTCLASS_PED,
	[ENTCLASS_VEHICLE] = ENTCLASS_PHYSICAL,
	[ENTCLASS_AUTOMOBILE] = ENTCLASS_VEHICLE,
	[ENTCLASS_BIKE] = ENTCLASS_VEHICLE,
	[ENTCLASS_BOAT] = ENTCLASS_VEHICLE,
	[ENTCLASS_HELI] = ENTCLASS_VEHICLE,
	[ENTCLASS_PLANE] = ENTCLASS_VEHICLE,
	[ENTCLASS_TRAIN] = ENTCLASS_VEHICLE,
};

static const char *const gEntClassName[ENTCHK_NUM_CLASSES] = {
	[ENTCLASS_ENTITY] = "CEntity",
	[ENTCLASS_BUILDING] = "CBuilding",
	[ENTCLASS_TREADABLE] = "CTreadable",
	[ENTCLASS_SOLID] = "CSolid",
	[ENTCLASS_DUMMY] = "CDummy",
	[ENTCLASS_DUMMYOBJECT] = "CDummyObject",
	[ENTCLASS_PHYSICAL] = "CPhysical",
	[ENTCLASS_OBJECT] = "CObject",
	[ENTCLASS_CUTSCENEOBJECT] = "CCutsceneObject",
	[ENTCLASS_PROJECTILE] = "CProjectile",
	[ENTCLASS_STINGERSEGMENT] = "CStingerSegment",
	[ENTCLASS_PED] = "CPed",
	[ENTCLASS_PLAYERPED] = "CPlayerPed",
	[ENTCLASS_CIVILIANPED] = "CCivilianPed",
	[ENTCLASS_COPPED] = "CCopPed",
	[ENTCLASS_EMERGENCYPED] = "CEmergencyPed",
	[ENTCLASS_VEHICLE] = "CVehicle",
	[ENTCLASS_AUTOMOBILE] = "CAutomobile",
	[ENTCLASS_BIKE] = "CBike",
	[ENTCLASS_BOAT] = "CBoat",
	[ENTCLASS_HELI] = "CHeli",
	[ENTCLASS_PLANE] = "CPlane",
	[ENTCLASS_TRAIN] = "CTrain",
};

// The macro name and the class each check kind requires
static const struct { const char *macro; unsigned char entClass; } gKind[ENTCHK_COUNT] = {
	[ENTCHK_PHYS] = { "PHYS", ENTCLASS_PHYSICAL },
	[ENTCHK_OBJ] = { "OBJ", ENTCLASS_OBJECT },
	[ENTCHK_PED] = { "PED", ENTCLASS_PED },
	[ENTCHK_PLAYER] = { "PLAYER", ENTCLASS_PLAYERPED },
	[ENTCHK_CIV] = { "CIV", ENTCLASS_CIVILIANPED },
	[ENTCHK_COP] = { "COP", ENTCLASS_COPPED },
	[ENTCHK_EMERG] = { "EMERG", ENTCLASS_EMERGENCYPED },
	[ENTCHK_VEH] = { "VEH", ENTCLASS_VEHICLE },
	[ENTCHK_AUTO] = { "AUTO", ENTCLASS_AUTOMOBILE },
	[ENTCHK_BIKE] = { "BIKE", ENTCLASS_BIKE },
	[ENTCHK_BOAT] = { "BOAT", ENTCLASS_BOAT },
	[ENTCHK_HELI] = { "HELI", ENTCLASS_HELI },
	[ENTCHK_PLANE] = { "PLANE", ENTCLASS_PLANE },
	[ENTCHK_TRAIN] = { "TRAIN", ENTCLASS_TRAIN },
};

typedef struct EntityTypeCheckSite {
	const char *file;
	int line;
	unsigned char kind;
	unsigned char entClass;
} EntityTypeCheckSite;

static EntityTypeCheckSite gSites[ENTCHK_SITE_TABLE_SIZE];
static int gNumSites;
static FILE *gLog;
static bool gLogOpened;

// Whether class cls is base or a class derived from base
static bool
EntClassIsA(unsigned cls, unsigned base)
{
	for(;;){
		if(cls == base)
			return true;
		if(cls == ENTCLASS_ENTITY)
			return false;
		cls = gEntClassParent[cls];
	}
}

// Record a call site and mismatching class, returning false if it was already recorded
static bool
RecordSite(const char *file, int line, int kind, unsigned entClass)
{
	uintptr_t h = (uintptr_t)file ^ ((uintptr_t)line * 2654435761u) ^ ((uintptr_t)kind << 20) ^ ((uintptr_t)entClass << 26);
	h ^= h >> 13;
	for(int probe = 0; probe < ENTCHK_SITE_TABLE_SIZE; probe++){
		EntityTypeCheckSite *s = &gSites[(h + probe) % ENTCHK_SITE_TABLE_SIZE];
		if(s->file == NULL){
			// Keep a quarter of the table free so probing stays short, and stop logging beyond that
			if(gNumSites >= ENTCHK_SITE_TABLE_SIZE * 3 / 4)
				return false;
			s->file = file;
			s->line = line;
			s->kind = (unsigned char)kind;
			s->entClass = (unsigned char)entClass;
			gNumSites++;
			return true;
		}
		if(s->file == file && s->line == line && s->kind == kind && s->entClass == entClass)
			return false;
	}
	return false;
}

// The source path from the src directory on, or the whole path
static const char *
ShortPath(const char *file)
{
	const char *best = file;
	for(const char *p = file; *p; p++)
		if((p[0] == '\\' || p[0] == '/') && strncmp(p + 1, "src", 3) == 0 && (p[4] == '\\' || p[4] == '/'))
			best = p + 1;
	return best;
}

void *
EntityTypeCheck(const void *e, int kind, const char *file, int line)
{
	// Start a fresh log on the first check of each run
	if(!gLogOpened){
		gLogOpened = true;
		gLog = fopen(ENTCHK_LOG_FILE, "w");
		if(gLog){
			fprintf(gLog, "Entity accessor type mismatches, each call site and class logged once\n");
			fflush(gLog);
		}
	}

	// Null pointers and unknown kinds pass through unchecked
	if(e == NULL || kind < 0 || kind >= ENTCHK_COUNT)
		return (void*)e;

	const CEntityData *ed = &((const CEntityStruct*)e)->entity;
	unsigned cls = ed->m_entClass;
	unsigned want = gKind[kind].entClass;
	if(cls < ENTCHK_NUM_CLASSES){
		// The required class or a class derived from it is fine
		if(EntClassIsA(cls, want))
			return (void*)e;
		// A base class of the required one is only seen during construction or destruction
		if(EntClassIsA(want, cls))
			return (void*)e;
	}

	// Log each new mismatching call site
	if(RecordSite(file, line, kind, cls) && gLog){
		fprintf(gLog, "frame %u  %s:%d  %s() used on %s (entClass %u, m_type %u, model %d)\n",
			(unsigned)Timer_frameCounter, ShortPath(file), line, gKind[kind].macro,
			cls < ENTCHK_NUM_CLASSES ? gEntClassName[cls] : "invalid class",
			cls, (unsigned)ed->m_type, (int)ed->m_modelIndex);
		fflush(gLog);
	}
	return (void*)e;
}

#endif
//- rouz edit (Claude)
