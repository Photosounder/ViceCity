//+ rouz edit (Claude)
// The animation viewer's calls into the game, in C (formerly AnimViewer.cpp)
#include "common.h"
#include "ModelRegistry.h"

#include "main.h"
#include "Pad.h"
#include "FontText.h"
#include "SharedText.h"
#include "Streaming.h"
#include "Camera.h"
#include "Vehicle.h"
#include "PlayerInfo.h"
#include "World.h"
#include "Renderer.h"
#include "AnimViewer.h"
#include "PlayerPed.h"
#include "Pools.h"
#include "PathFind.h"
#include "HandlingMgr.h"
#include "TempColModels.h"
#include "Particle.h"
#include "CdStream.h"
#include "Messages.h"
#include "CarCtrl.h"
#include "FileLoader.h"
#include "ModelIndices.h"
#include "Hud.h"
#include "Draw.h"
#include "Collision.h"
#include "Weapon.h"
#include "Automobile.h"
#include "Object.h"
#include "ObjectLogic.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "EntityLogic.h"
#include "BaseModelInfo.h"
#include "PedModelInfo.h"
#include "VehicleModelInfo.h"
#include "debugmenu.h"

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)

void AnimViewer_HostFlushRequests(void)
{
	// Flush the native streaming request list
	Streaming_FlushRequestList();
}
void AnimViewer_HostRequestAnimation(int block,int flags)
{
	// Submit the selected native animation block request
	Streaming_RequestAnim(block,flags);
}
void AnimViewer_HostLoadRequests(bool priority)
{
	// Load the selected native streaming requests
	Streaming_LoadAllRequestedModels(priority);
}
void AnimViewer_HostSetSpecialGroup(int modelId,int groupId)
{
	// Assign the selected group to the original native pedestrian model
	((PedModelInfoC*)ModelRegistry_Get(modelId))->m_animGroup=groupId;
}
void AnimViewer_HostRequestSpecial(int lineId,const char *name,int flags)
{
	// Forward the selected special-character streaming request
	Streaming_RequestSpecialChar(lineId,name,flags);
}
void AnimViewer_HostRemoveTarget(CEntity *entity)
{
	// Remove the selected native entity from the world
	World_Remove(entity);
}
bool AnimViewer_HostTargetMatches(CEntity *entity,int kind)
{
	// Query the selected native entity category
	if (kind==0) return Entity_IsVehicle(ENT(entity));
	if (kind==1) return Entity_IsPed(ENT(entity));
	return Entity_IsObject(ENT(entity));
}
void AnimViewer_HostDestroyTarget(CEntity *entity)
{
	// Invoke the destructor of the actual entity class
	Entity_DestructEntity(entity);
}
void *AnimViewer_HostTargetSlot(CEntity *entity,int kind)
{
	// Vehicles, peds and objects start with their entity, the pool slot is the same address
	(void)kind;
	return entity;
}
bool AnimViewer_HostButton(void *input,int button)
{
	// Query the selected native pad button without changing its priority
	CPad *pad=(CPad*)input;
	switch (button) {
	case ANIMVIEWER_SQUARE: return Pad_GetSquareJustDown(pad);
	case ANIMVIEWER_CROSS: return Pad_GetCrossJustDown(pad);
	case ANIMVIEWER_CIRCLE: return Pad_GetCircleJustDown(pad);
	case ANIMVIEWER_UP: return Pad_GetDPadUpJustDown(pad);
	case ANIMVIEWER_DOWN: return Pad_GetDPadDownJustDown(pad);
	case ANIMVIEWER_START: return Pad_GetStartJustDown(pad);
	case ANIMVIEWER_SHOULDER: return Pad_GetLeftShoulder1JustDown(pad);
	case ANIMVIEWER_LEFT: return Pad_GetDPadLeftJustDown(pad);
	case ANIMVIEWER_RIGHT: return Pad_GetDPadRightJustDown(pad);
	default: return Pad_GetTriangle(pad);
	}
}
void *AnimViewer_HostTargetClump(CEntity *target)
{
	// Borrow the selected native target clump
	return ENT(target)->m_rwObject;
}
void AnimViewer_HostMessage(const char *message,int duration)
{
	// Preserve the original shared Unicode buffer and message call
	AsciiToUnicode(message,gUString);
	Messages_AddMessage(gUString,duration,0);
}
void AnimViewer_HostReloadVehicleColours(void)
{
	// Reload the original native vehicle colour table
	VehicleModelInfo_LoadVehicleColours();
}
void AnimViewer_HostAnimateCollision(void)
{
	// Animate the original live target collision model
	PedModelInfo_AnimatePedColModelSkinned((PedModelInfoC*)ModelRegistry_Get(ENT(AnimViewer_target)->m_modelIndex), (RpClump*)ENT(AnimViewer_target)->m_rwObject);
}
void AnimViewer_HostProcessWorld(void)
{
	// Process the native game world
	World_Process();
}
void AnimViewer_HostProcessCamera(void)
{
	// Process the native viewer camera
	Camera_Process();
}
void AnimViewer_HostHideHud(void)
{
	// Preserve the original HUD visibility assignment
	Hud_m_Wants_To_Draw_Hud=false;
}
bool AnimViewer_HostIsPed(CEntity *entity)
{
	// Query the selected native entity type
	return Entity_IsPed(ENT(entity));
}
void AnimViewer_HostUpdateAnimation(CEntity *entity)
{
	// Update the selected native pedestrian animation
	Entity_UpdateRpHAnimImpl(entity);
}
void AnimViewer_HostRender(CEntity *entity)
{
	// Render the selected native entity
	Entity_Render(entity);
}
void AnimViewer_HostRenderNonRoad(CEntity *entity)
{
	// Pass the selected native entity to the renderer
	Renderer_RenderOneNonRoad(entity);
}

void AnimViewer_HostInitPools(void)
{
	// Initialize the native game pools
	Pools_Initialise();
}
void AnimViewer_HostInitWorld(void)
{
	// Initialize the native camera, paths, collision, world, and handling systems
	Camera_Init();
	Camera_SetRwCamera(Scene.camera);
	Camera_SetActiveCamDistance(5.0f);
	PathFind_Init();
	PathFind_AllocatePathFindInfoMem(4500);
	Collision_Init();
	World_Initialise();
	HandlingMgr_Initialise(&mod_HandlingManager);
	TempColModels_Initialise();
}
void AnimViewer_HostInitModelSystems(void)
{
	// Initialize native model, particle, and vehicle-control systems
	ModelRegistry_Initialise();
	Particle_Initialise();
	CarCtrl_Init();
}
void AnimViewer_HostLoadLevels(void)
{
	// Load the original image and viewer levels before streaming initialization
	CdStreamAddImage("MODELS\\GTA3.IMG");
	FileLoader_LoadLevel("DATA\\DEFAULT.DAT");
	FileLoader_LoadLevel("DATA\\ANIMVIEWER.DAT");
	Streaming_Init();
}
void AnimViewer_HostInitRenderer(void)
{
	// Load the original player models and initialize the native renderer
	Streaming_LoadInitialPeds();
	Streaming_RequestSpecialModel(MI_PLAYER,"player",STREAMFLAGS_DONT_REMOVE);
	Streaming_LoadAllRequestedModels(false);
	Renderer_Init();
	VehicleModelInfo_LoadVehicleColours();
#ifdef FIX_BUGS
	VehicleModelInfo_LoadEnvironmentMaps();
#endif
}
void AnimViewer_HostInitPlayerSystems(void)
{
	// Set the player focus and initialize native weapon and pedestrian systems
	World_PlayerInFocus=0;
	Weapon_InitialiseWeapons();
	Ped_Initialise();
}
void AnimViewer_HostInitCarControl(void)
{
	// Preserve the original native vehicle-control initialization
	CarCtrl_Init();
}
void AnimViewer_HostConstructPlayer(void *player)
{
	// Construct the native player in the selected pedestrian pool slot
	PlayerPed_ConstructInSlot(player);
}
void AnimViewer_HostPositionPlayer(void *player,float x,float y,float z)
{
	// Position the constructed native player
	MAT(player)->px=x;
	MAT(player)->py=y;
	MAT(player)->pz=z;
}
void AnimViewer_HostAssignPlayer(void *player)
{
	// Assign the same native player to player zero
	World_Players[0].m_pPed=(CPlayerPed*)player;
}
void AnimViewer_HostSetLodDistance(void)
{
	// Preserve the viewer draw-distance assignment
	Draw_ms_fLODDistance=500.0f;
}

void AnimViewer_HostConvertModelAnimation(int modelId)
{
	// Requery the selected native model before converting its animation index
	ModelInfo_ConvertAnimFileIndex(ModelRegistry_Get(modelId));
}

int AnimViewer_HostPedGroup(void *model)
{
	// Read the original pedestrian animation group
	return ((PedModelInfoC*)model)->m_animGroup;
}
void *AnimViewer_HostUpdatePads(void)
{
	// Update native pads and process the optional debug menu in their original order
	Pad_UpdatePads();
	CPad *pad=Pad_GetPad(0);
#ifdef DEBUGMENU
	DebugMenuProcess();
#endif
	return pad;
}
void AnimViewer_HostUpdateStreaming(void)
{
	// Process native streaming for the viewer
	Streaming_UpdateForAnimViewer();
}
void AnimViewer_HostRequestModel(int modelId)
{
	// Request the current native model
	Streaming_RequestModel(modelId,0);
}
bool AnimViewer_HostModelLoaded(int modelId)
{
	// Check the current native model streaming status
	return Streaming_HasModelLoaded(modelId);
}
void AnimViewer_HostConstructObject(CEntity *entity,int modelId)
{
	// Construct the selected native object in its allocated pool slot
	Object_Construct((CObject*)entity,modelId,true);
}
bool AnimViewer_HostIsTemporaryObject(void *object)
{
	// Check the original native object creation category
	return ((CObjectStruct*)object)->object.ObjectCreatedBy==TEMP_OBJECT;
}
void AnimViewer_HostDestroyTemporaryObject(void *object)
{
	// Remove and destroy the selected native temporary object
	World_Remove((CEntity*)object);
	Entity_DestructEntity((CEntity*)object);
}
CEntity *AnimViewer_HostObjectEntity(void *object)
{
	// The object slot starts with its entity
	return (CEntity*)object;
}
int AnimViewer_HostVehicleType(void *model)
{
	// Read the live native vehicle-model subtype
	return ((VehicleModelInfoC*)model)->m_vehicleType;
}
CEntity *AnimViewer_HostVehicleEntity(void *slot)
{
	// The vehicle slot starts with its entity
	return (CEntity*)slot;
}
void AnimViewer_HostConstructCar(CEntity *target,int modelId)
{
	// Construct the native automobile in its allocated slot
	Automobile_Construct((CAutomobile*)target,modelId,RANDOM_VEHICLE);
}
void AnimViewer_HostConstructBoat(CEntity *target,int modelId)
{
	// Construct the native boat in its allocated slot
	Boat_ConstructInSlot(target,modelId,RANDOM_VEHICLE);
}
void AnimViewer_HostConstructBike(CEntity *target,int modelId)
{
	// Construct the native bike in its allocated slot
	Bike_ConstructInSlot(target,modelId,RANDOM_VEHICLE);
}
void AnimViewer_HostSetFallbackCollision(void *model)
{
	// Set the original native fallback collision model, not owned by the model
	CBaseModelInfoData *mi=(CBaseModelInfoData*)model;
	mi->m_colModel=&TempColModels_ms_colModelWheel1;
	mi->m_bOwnsColModel=false;
}
void AnimViewer_HostSetAbandoned(CEntity *target)
{
	// Mark the live native target as abandoned
	ENT(target)->m_status=STATUS_ABANDONED;
}
CEntity *AnimViewer_HostPedEntity(void *slot)
{
	// The ped slot starts with its entity
	return (CEntity*)slot;
}
void AnimViewer_HostConstructPed(CEntity *target)
{
	// Construct the original native pedestrian in the allocated slot
	Ped_ConstructInSlot(target,PEDTYPE_CIVMALE);
}
void AnimViewer_HostSetTargetModel(CEntity *target,int modelId)
{
	// Set the selected native target model after construction
	Entity_SetModelIndex(target,modelId);
}
void AnimViewer_HostSetTargetPosition(CEntity *target,float x,float y,float z)
{
	// Set the selected native target position
	MAT(target)->px=x;
	MAT(target)->py=y;
	MAT(target)->pz=z;
}
void AnimViewer_HostAddTarget(CEntity *target)
{
	// Add the selected native target to the world
	World_Add(target);
}
void AnimViewer_HostCameraTakeTarget(CEntity *target)
{
	// Attach the native camera using the original viewer settings
	Camera_TakeControl(target,CAMERA_MODE_MODELVIEW,JUMP_CUT,CAMCONTROL_SCRIPT);
}
void AnimViewer_HostClearTargetVelocity(CEntity *entity)
{
	// Clear the selected native physical entity velocity
	CPhysicalData *ph=&((CPhysicalStruct*)entity)->physical;
	ph->m_vecMoveSpeed.x=0.0f;
	ph->m_vecMoveSpeed.y=0.0f;
	ph->m_vecMoveSpeed.z=0.0f;
}
void AnimViewer_HostSetTargetHeight(CEntity *entity,float height)
{
	// Set the selected native target height
	MAT(entity)->pz=height;
}
void AnimViewer_HostKeepPedInPlace(void)
{
	// Retain the original native pedestrian flag assignment
	((CPedStruct*)AnimViewer_target)->ped.bKindaStayInSamePlace=true;
}

void *AnimViewer_HostPlayer(void)
{
	// Read the current native player pointer
	return World_Players[0].m_pPed;
}
void AnimViewer_HostDestroyPlayer(void *player)
{
	// Invoke the destructor of the actual player class
	Entity_DestructEntity((CEntity*)player);
}
void AnimViewer_HostShutdownWorld(void)
{
	// Shut down the native world subsystem
	World_ShutDown();
}
void AnimViewer_HostShutdownModels(void)
{
	// Shut down the native model subsystem
	ModelRegistry_Shutdown();
}
void AnimViewer_HostShutdownStreaming(void)
{
	// Shut down the native streaming subsystem
	Streaming_Shutdown();
}
//- rouz edit (Claude)
