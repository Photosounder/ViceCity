//+ rouz edit (Claude)
#pragma once

// Gravity per step squared (a step is 1/50 s and a unit is a metre), the game's own is 20 m/s^2,
// the realistic physics mode (G39 cheat) uses the real 9.81 m/s^2
#define GTA_GRAVITY (0.008f)
#define REAL_GRAVITY (9.81f / 2500.0f)

#ifdef __cplusplus
extern "C" {
#endif
extern float Physical_fGravity;
#ifdef __cplusplus
}
#endif

// Everything that the game tuned against its gravity follows the current one, values worked out once when loading
// (like the buoyancy) use GTA_GRAVITY and get scaled by GRAVITY_RATIO where they're applied
#define GRAVITY (Physical_fGravity)
#define GRAVITY_RATIO (Physical_fGravity / GTA_GRAVITY)
//- rouz edit (Claude)
