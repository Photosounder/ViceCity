//+ rouz edit (Claude)
// Debug-build runtime checks that the entity accessor macros (PED, VEH, AUTO, ...) are only used on entities of the matching former C++ class
// Mismatches are logged once per call site to entity_type_check.log in the working directory, the game keeps running
#pragma once

enum {
	ENTCHK_PHYS,
	ENTCHK_OBJ,
	ENTCHK_PED,
	ENTCHK_PLAYER,
	ENTCHK_CIV,
	ENTCHK_COP,
	ENTCHK_EMERG,
	ENTCHK_VEH,
	ENTCHK_AUTO,
	ENTCHK_BIKE,
	ENTCHK_BOAT,
	ENTCHK_HELI,
	ENTCHK_PLANE,
	ENTCHK_TRAIN,
	ENTCHK_COUNT
};

#ifdef DEBUG
#ifdef __cplusplus
extern "C" {
#endif
void *EntityTypeCheck(const void *e, int kind, const char *file, int line);
#ifdef __cplusplus
}
#endif
#define ENTCHK(e, kind) EntityTypeCheck((e), (kind), __FILE__, __LINE__)
#else
#define ENTCHK(e, kind) ((void*)(e))
#endif
//- rouz edit (Claude)
