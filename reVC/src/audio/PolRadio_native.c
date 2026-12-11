//+ rouz edit (Claude)
// Music, player, zone and vehicle reads for the police radio, formerly PolRadio.cpp
#include "common.h"
#include "AudioPoliceGame.h"
#include "MusicManager.h"
#include "Entity.h"
#include "EntityLogic.h"
#include "PedData.h"
#include "Ped.h"
#include "PlayerPed.h"
#include "VehicleData.h"
#include "Vehicle.h"
#include "Zones.h"
#include "Wanted.h"
#include "Timer.h"
#include "PlayerInfo.h"

#ifdef USE_TIME_SCALE_FOR_AUDIO
float
AudioPoliceHost_TimeScale(void)
{
	return (*Timer_GetTimeScale());
}
#endif
uint8_t
AudioPoliceHost_MusicMode(void)
{
	return MusicManager.m_nMusicMode;
}
CPlayerPed *
AudioPoliceHost_FindPlayer(void)
{
	return FindPlayerPed();
}
uint8_t
AudioPoliceHost_HasWanted(const CPlayerPed *player)
{
	return PlayerPed_GetWanted((CPlayerPed *)player) != NULL;
}
int32_t
AudioPoliceHost_WantedLevel(const CPlayerPed *player)
{
	return Wanted_GetWantedLevel(PlayerPed_GetWanted((CPlayerPed *)player));
}
int16_t
AudioPoliceHost_FindZone(const AudioCrimePosition *position)
{
	ZonesPosition zonePosition = { position->x, position->y, position->z };

	return Zones_FindAudioZone(zonePosition);
}
void
AudioPoliceHost_GetZone(int16_t id, AudioPoliceZoneView *view)
{
	const CZone *zone = Zones_GetAudioZone(id);

	view->name = zone->name;
	view->minx = &zone->minx;
	view->miny = &zone->miny;
	view->maxx = &zone->maxx;
	view->maxy = &zone->maxy;
}
uint8_t
AudioPoliceHost_VehicleColor(const CVehicle *vehicle)
{
	return Vehicle_GetData((CVehicle *)vehicle)->m_currentColour1;
}
int16_t
AudioPoliceHost_VehicleModel(const CVehicle *vehicle)
{
	return Entity_GetData(Vehicle_AsEntity((CVehicle *)vehicle))->m_modelIndex;
}
CVehicle *
AudioPoliceHost_PlayerVehicle(void)
{
	return FindPlayerVehicle();
}
CEntity *
AudioPoliceHost_AttachedTo(const CPlayerPed *player)
{
	return Ped_GetData(PlayerPed_AsPed((CPlayerPed *)player))->m_attachedTo;
}
uint8_t
AudioPoliceHost_IsVehicle(CEntity *entity)
{
	return Entity_IsVehicle(Entity_GetData(entity));
}
CVehicle *
AudioPoliceHost_AsVehicle(CEntity *entity)
{
	return Vehicle_FromEntity(entity);
}
void
AudioPoliceHost_CrimePosition(const CVector *position, AudioCrimePosition *plain)
{
	plain->x = position->x;
	plain->y = position->y;
	plain->z = position->z;
}
//- rouz edit (Claude)
