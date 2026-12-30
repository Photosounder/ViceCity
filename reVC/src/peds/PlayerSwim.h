//+ rouz edit (Claude)
// San Andreas style swimming and free fall for the player
#pragma once
#include <stdbool.h>

typedef struct CPed CPed;
typedef struct CPad CPad;

// True when the player is swimming (at the surface, diving, underwater or climbing out)
bool PlayerSwim_IsSwimming(CPed *ped);
// True when the player is free falling
bool PlayerSwim_IsSkydiving(CPed *ped);
// True when either mode drives the player
bool PlayerSwim_IsActive(CPed *ped);
// True when the player is moving fast enough through the air above a clear enough drop for the free fall to take over
bool PlayerSwim_CanFreeFall(CPed *ped);
// True when this ped can swim instead of drowning or being taken to dry land
bool PlayerSwim_CanSwim(CPed *ped);
// Called when the buoyancy finds the ped submerged, true means the ped swims and doesn't drown
bool PlayerSwim_HandleSubmerged(CPed *ped);
// Called when the ped touches water, true means the swimming moves the ped so the buoyancy and water damping are skipped
bool PlayerSwim_HandleWaterContact(CPed *ped);
// Draws the water rings flat on the water surface
void PlayerSwim_RenderRipples(void);
// Called at the start of the player control, so the free fall keeps what collisions did to the ped's speed since it last moved it
void PlayerSwim_BeforeControl(CPed *ped);
// Called from the player control, true means the rest of the player control is skipped
bool PlayerSwim_ProcessPlayer(CPed *ped, CPad *pad);
// Applies the underwater colour filter when the camera following the swimming player is under water
void PlayerSwim_ProcessCameraFilter(float camX, float camY, float camZ);
//- rouz edit (Claude)
