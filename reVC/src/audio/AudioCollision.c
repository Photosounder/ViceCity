//+ rouz edit (Claude)
// Entity reads for the collision audio reports, formerly AudioCollision.cpp
#include "common.h"
#include "DMAudio.h"
#include "Entity.h"
#include "EntityLogic.h"
#include "AudioCollision.h"
#include "AudioManager.h"
#include "AudioSoundGame.h"
#include "AudioSamples.h"
#include "SurfaceTable.h"
#include "sampman.h"

uint8_t
AudioCollisionReportHost_IsBuilding(CEntity *entity)
{
	// Query each original building test at its short-circuit point
	return Entity_IsBuilding(Entity_GetData(entity));
}
void
AudioCollisionReportHost_Position(CEntity *entity, AudioSoundPosition *position)
{
	// Copy the current game position (the matrix position row) into plain C coordinates
	const CPlaceableData *placeable = Entity_GetPlaceable(entity);

	position->x = placeable->m_matrix.px;
	position->y = placeable->m_matrix.py;
	position->z = placeable->m_matrix.pz;
}
//- rouz edit (Claude)
