//+ rouz edit (Claude)
// Camera, shadow and cutscene operations for the time cycle, formerly Timecycle.cpp
#include "common.h"
#include "main.h"
#include "Camera.h"
#include "Camera_effects.h"
#include "ShadowMath.h"
#include "CutsceneState.h"
#include "Timecycle_backend.h"

_Static_assert((int)TIMECYCLE_MOTION_BLUR_NONE == (int)MOTION_BLUR_NONE && (int)TIMECYCLE_MOTION_BLUR_LIGHT_SCENE == (int)MOTION_BLUR_LIGHT_SCENE, "Original native blur constants");

void TimeCycle_BackendDebug(const char *message)
{
	debug("%s", message);
}
uint8_t (*TimeCycle_BackendWorkBuffer(void))[55000]
{
	// Borrow the complete original shared file buffer with its actual compile-time extent
	return &work_buff;
}
int32_t TimeCycle_BackendBlurType(void)
{
	// Read the live camera blur type separately at each original short-circuit access
	return Camera_GetBlurType();
}
void TimeCycle_BackendSetMotionBlur(int32_t red, int32_t green, int32_t blue, int32_t alpha, int32_t type)
{
	Camera_SetMotionBlur(red, green, blue, alpha, type);
}
void TimeCycle_BackendShadowValues(TimeCycleVector direction, float *frontX, float *frontY, float *sideX, float *sideY, float *displacementX, float *displacementY)
{
	// The checks and calculation of CShadows::CalcPedShadowValues
	assert(frontX != nil);
	assert(frontY != nil);
	assert(sideX != nil);
	assert(sideY != nil);
	assert(displacementX != nil);
	assert(displacementY != nil);
	ShadowMath_CalcPedShadowValues(direction.x, direction.y, frontX, frontY, sideX, sideY, displacementX, displacementY);
}
float TimeCycle_BackendCameraForwardZ(void)
{
	// Read the live camera forward vector only after the original shadow calculation
	return Camera_GetForwardZ();
}
bool TimeCycle_BackendCutscene(void)
{
	return Cutscene_IsRunning();
}
//- rouz edit (Claude)
