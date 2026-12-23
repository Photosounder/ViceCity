#pragma once

//+ rouz edit (Claude)
// C++ views of the custom pipeline state, used only by the GL and D3D9 backends
#include "custompipes.h"

#if defined(LIBRW) && defined(EXTENDED_PIPELINES)

namespace CustomPipes {

// The Neo texture dictionary and material extension are CustomPipes_neoTxd and CustomPipesMatExt // rouz edit (Claude)

//+ rouz edit (Claude)
// Thin C++ views of the C interpolated values
class InterpolatedFloat : public CustomPipesInterpolatedFloat
{
public:
	float Get(void) { return CustomPipes_GetInterpolatedFloat(this); }
};

class InterpolatedColor : public CustomPipesInterpolatedColor
{
public:
	CustomPipesColor Get(void) { return CustomPipes_GetInterpolatedColor(this); }
};

class InterpolatedLight : public InterpolatedColor {};

inline char *ReadTweakValueTable(char *fp, InterpolatedFloat &interp) { return CustomPipes_ReadTweakValueTable(fp, &interp, CUSTOMPIPES_TWEAK_FLOAT); }
inline char *ReadTweakValueTable(char *fp, InterpolatedColor &interp) { return CustomPipes_ReadTweakValueTable(fp, &interp, CUSTOMPIPES_TWEAK_COLOR); }
inline char *ReadTweakValueTable(char *fp, InterpolatedLight &interp) { return CustomPipes_ReadTweakValueTable(fp, &interp, CUSTOMPIPES_TWEAK_LIGHT); }
//- rouz edit (Claude)

void CustomPipeRegisterGL(void);

static rw::Texture *&EnvMapTex = ::CustomPipes_EnvMapTex; // rouz edit (Claude)

enum {
	VEHICLEPIPE_MATFX,
	VEHICLEPIPE_NEO
};
static int32 &VehiclePipeSwitch = ::CustomPipes_VehiclePipeSwitch; // rouz edit (Claude)
static float &VehicleShininess = ::CustomPipes_VehicleShininess; // rouz edit (Claude)
static float &VehicleSpecularity = ::CustomPipes_VehicleSpecularity; // rouz edit (Claude)
static InterpolatedFloat &Fresnel = static_cast<InterpolatedFloat&>(::CustomPipes_Fresnel); // rouz edit (Claude)
static InterpolatedFloat &Power = static_cast<InterpolatedFloat&>(::CustomPipes_Power); // rouz edit (Claude)
static InterpolatedLight &DiffColor = static_cast<InterpolatedLight&>(::CustomPipes_DiffColor); // rouz edit (Claude)
static InterpolatedLight &SpecColor = static_cast<InterpolatedLight&>(::CustomPipes_SpecColor); // rouz edit (Claude)
static rw::ObjPipeline *&vehiclePipe = ::CustomPipes_VehiclePipe; // rouz edit (Claude)
void CreateVehiclePipe(void);
void DestroyVehiclePipe(void);

static bool &LightmapEnable = ::CustomPipes_LightmapEnable; // rouz edit (Claude)
static float &LightmapMult = ::CustomPipes_LightmapMult; // rouz edit (Claude)
static InterpolatedFloat &WorldLightmapBlend = static_cast<InterpolatedFloat&>(::CustomPipes_WorldLightmapBlend); // rouz edit (Claude)
static rw::ObjPipeline *&worldPipe = ::CustomPipes_WorldPipe; // rouz edit (Claude)
void CreateWorldPipe(void);
void DestroyWorldPipe(void);

static bool &GlossEnable = ::CustomPipes_GlossEnable; // rouz edit (Claude)
static float &GlossMult = ::CustomPipes_GlossMult; // rouz edit (Claude)
static rw::ObjPipeline *&glossPipe = ::CustomPipes_GlossPipe; // rouz edit (Claude)
void CreateGlossPipe(void);
void DestroyGlossPipe(void);
inline rw::Texture *GetGlossTex(rw::Material *mat) { return CustomPipes_GetGlossTex(mat); } // rouz edit (Claude)

static bool &RimlightEnable = ::CustomPipes_RimlightEnable; // rouz edit (Claude)
static InterpolatedColor &RampStart = static_cast<InterpolatedColor&>(::CustomPipes_RampStart); // rouz edit (Claude)
static InterpolatedColor &RampEnd = static_cast<InterpolatedColor&>(::CustomPipes_RampEnd); // rouz edit (Claude)
static InterpolatedFloat &Offset = static_cast<InterpolatedFloat&>(::CustomPipes_Offset); // rouz edit (Claude)
static InterpolatedFloat &Scale = static_cast<InterpolatedFloat&>(::CustomPipes_Scale); // rouz edit (Claude)
static InterpolatedFloat &Scaling = static_cast<InterpolatedFloat&>(::CustomPipes_Scaling); // rouz edit (Claude)
static rw::ObjPipeline *&rimPipe = ::CustomPipes_RimPipe; // rouz edit (Claude)
static rw::ObjPipeline *&rimSkinPipe = ::CustomPipes_RimSkinPipe; // rouz edit (Claude)
void CreateRimLightPipes(void);
void DestroyRimLightPipes(void);

}

#endif
//- rouz edit (Claude)
