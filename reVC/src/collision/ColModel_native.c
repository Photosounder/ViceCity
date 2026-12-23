//+ rouz edit (Claude)
// Memory and collision-cache operations for collision models, formerly ColModel_native.cpp
#include "common.h"
#include "ColModel_backend.h"
#include "Collision.h"
#include "MemoryHeap.h"
#include "RwHelper.h"

_Static_assert(MEMID_COLLISION == 13, "Original collision allocation category");

void *ColModel_BackendAllocate(size_t size)
{
	// Forward the original byte allocation through the existing SDK memory functions
	return RwMalloc(size); // rouz edit (Claude)
}
void ColModel_BackendFree(void *memory)
{
	// Release the exact original pointer through the existing SDK memory functions
	RwFree(memory); // rouz edit (Claude)
}
void ColModel_BackendRemoveCachedPlanes(CColModel *model)
{
	// Enter the separate collision-cache owner at the original removal boundary
	Collision_RemoveTrianglePlanes(model);
}
//- rouz edit (Claude)
