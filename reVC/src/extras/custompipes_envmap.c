//+ rouz edit (Claude)
// The game-side scene order of the vehicle environment map, moved out of custompipes.cpp
#include "common.h"

#if defined(LIBRW) && defined(EXTENDED_PIPELINES)

#include "main.h"
#include "RwHelper.h"
#include "Weather.h"
#include "Renderer.h"
#include "custompipes.h"

#ifdef REVC_SOFTWARE_POLYGONS
#include "Clouds.h"
#include "Coronas.h"
#include "Glass.h"
#include "Shadows.h"
#include "Skidmarks.h"
#include "Rubbish.h"
#include "Antennas.h"
#include "Ropes.h"
#include "SpecialFX.h"
#include "Fluff.h"
#include "WaterCannon.h"
#include "WaterLevel.h"
#include "PointLights.h"
#include "Particle.h"
#endif

void
CustomPipes_RenderEnvMapScene(void)
{
#ifdef REVC_SOFTWARE_POLYGONS
	RwCamera *envMapCam = CustomPipes_GetEnvMapCam();

	// Register reflection-only entity lights before drawing the reflected scene
	Coronas_ResetEnvMapCoronas();
	Renderer_RegisterSoftwareReflectionLights();
	// Fill the reflection target with distant water before world geometry
	WaterLevel_RenderWater();
	// Render the reflection camera's sky layers before opaque world geometry
	Clouds_RenderForEnvMap(envMapCam);
	DefinedState();
#endif
	// Include the opaque and transparent building passes in vehicle reflections
	Renderer_RenderWorld(0);
	Renderer_RenderWorld(1);
	Renderer_RenderRoads();
#ifdef REVC_SOFTWARE_POLYGONS
	// Render boats before cutting their hull silhouettes into the transparent water pass
	Renderer_RenderBoats();
	// Keep fading submerged entities beneath the transparent reflection-water pass
	Renderer_RenderFadingInUnderwaterEntities();
	Renderer_RenderTransparentWater();
#endif
	Renderer_RenderEverythingBarRoads();
#ifdef REVC_SOFTWARE_POLYGONS
	// Sort reflection-camera actors and props together for alpha blending
	Renderer_RenderSoftwareReflectionEntities();
	DefinedState();
#endif
	// Render transparent buildings after the opaque environment and dynamic props
	Renderer_RenderWorld(2);
	Renderer_RenderFadingInEntities();
#ifdef REVC_SOFTWARE_POLYGONS
	// Render reflection-safe world effects without advancing their shared simulations
	Shadows_RenderStaticShadows();
	// Add this frame's temporary shadows to the vehicle reflection
	CustomPipes_RenderStoredShadowsForEnvMap();
	Skidmarks_Render();
	Rubbish_Render();
	// Draw persistent shattered glass panes into vehicle reflections
	Glass_Render();
	DefinedState();
	// Draw sun glints, rain streaks, and fire-fighting spray in reflections
	Coronas_RenderSunReflection();
	// Draw nearby corona lights using the auxiliary camera's world orientation
	Coronas_RenderForEnvMap(envMapCam);
	// Reflect wet-road light streaks into the software environment image
	Coronas_RenderReflectionsForEnvMap(envMapCam);
	DefinedState();
	Weather_RenderRainStreaks();
	WaterCannons_Render();
	DefinedState();
	// Reflect traffic signals and vehicle lamps using the main pass's flicker values
	BrightLights_Render(true);
	DefinedState();
	// Replay registered shiny text geometry in the vehicle reflection
	ShinyTexts_RenderForEnvMap();
	DefinedState();
	// Replay active world markers without mutating their registration state
	Markers3D_RenderForEnvMap(envMapCam);
	DefinedState();
	Antennas_Render();
	// Add antennas from RC Bandits that were visible only to the reflection camera
	Antennas_RenderForEnvMap();
	Ropes_Render();
	MotionBlurStreaks_Render();
	BulletTraces_Render();
	PlaneTrails_Render();
	SmokeTrails_Render();
	PlaneBanners_Render();
	// Reflect the animated stadium message board from its current pixel state
	MovingThings_RenderForEnvMap(envMapCam);
	DefinedState();
	// Add camera-corrected point-light fog to the software reflection
	PointLights_RenderFogEffectForEnvMap(envMapCam);
	DefinedState();
	// Draw world-space smoke, sparks, and debris particles in the software reflection
	Particle_RenderForEnvMap(envMapCam);
	DefinedState();
#endif
}

#endif
//- rouz edit (Claude)
