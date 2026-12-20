#pragma once

#ifdef LIBRW
#ifdef EXTENDED_PIPELINES

#ifdef __cplusplus // rouz edit (Claude)
class CVehicle; // rouz edit (ChatGPT)
class CEntity; // rouz edit (ChatGPT)
class CHeli; // rouz edit (ChatGPT)

namespace CustomPipes {


extern rw::TexDictionary *neoTxd;

struct CustomMatExt
{
	rw::Texture *glossTex;
	bool haveGloss;
};
extern rw::int32 CustomMatOffset;
inline CustomMatExt *GetCustomMatExt(rw::Material *mat) {
	return PLUGINOFFSET(CustomMatExt, mat, CustomMatOffset);
}


struct Color
{
	float r, g, b, a;
	Color(void) {}
	Color(float r, float g, float b, float a) : r(r), g(g), b(b), a(a) {}
};

class InterpolatedValue
{
public:
	virtual void Read(char *s, int line, int field) = 0;
};

class InterpolatedFloat : public InterpolatedValue
{
public:
	float data[24][NUMWEATHERS];
	float curInterpolator;
	float curVal;

	InterpolatedFloat(float init);
	void Read(char *s, int line, int field);
	float Get(void);
};

class InterpolatedColor : public InterpolatedValue
{
public:
	Color data[24][NUMWEATHERS];
	float curInterpolator;
	Color curVal;

	InterpolatedColor(const Color &init);
	void Read(char *s, int line, int field);
	Color Get(void);
};

class InterpolatedLight : public InterpolatedColor
{
public:
	InterpolatedLight(const Color &init) : InterpolatedColor(init) {}
	void Read(char *s, int line, int field);
};

char *ReadTweakValueTable(char *fp, InterpolatedValue &interp);





void CustomPipeRegister(void);
void CustomPipeRegisterGL(void);
void CustomPipeInit(void);
void CustomPipeShutdown(void);
void SetTxdFindCallback(void);

extern bool bRenderingEnvMap;
extern int32 EnvMapSize;
extern rw::Camera *EnvMapCam;
extern rw::Texture *EnvMapTex;
extern rw::Texture *EnvMaskTex;
void EnvMapRender(void);
#ifdef REVC_SOFTWARE_POLYGONS
//+ rouz edit (ChatGPT)
void CaptureStoredShadowsForEnvMap(void);
void StoreVehicleShadowForEnvMap(::CVehicle *vehicle, int32 shadowType);
void StoreHeliSearchLightShadowForEnvMap(::CHeli *heli); // rouz edit (ChatGPT)
void StorePedShadowForEnvMap(::CEntity *ped);
void StoreBeachBallShadowForEnvMap(::CEntity *beachBall);
//- rouz edit (ChatGPT)
#endif

enum {
	VEHICLEPIPE_MATFX,
	VEHICLEPIPE_NEO
};
extern int32 VehiclePipeSwitch;
extern float VehicleShininess;
extern float VehicleSpecularity;
extern InterpolatedFloat Fresnel;
extern InterpolatedFloat Power;
extern InterpolatedLight DiffColor;
extern InterpolatedLight SpecColor;
extern rw::ObjPipeline *vehiclePipe;
void CreateVehiclePipe(void);
void DestroyVehiclePipe(void);
void AttachVehiclePipe(rw::Atomic *atomic);
void AttachVehiclePipe(rw::Clump *clump);

extern bool LightmapEnable;
extern float LightmapMult;
extern InterpolatedFloat WorldLightmapBlend;
extern rw::ObjPipeline *worldPipe;
void CreateWorldPipe(void);
void DestroyWorldPipe(void);
void AttachWorldPipe(rw::Atomic *atomic);
void AttachWorldPipe(rw::Clump *clump);

extern bool GlossEnable;
extern float GlossMult;
extern rw::ObjPipeline *glossPipe;
void CreateGlossPipe(void);
void DestroyGlossPipe(void);
void AttachGlossPipe(rw::Atomic *atomic);
void AttachGlossPipe(rw::Clump *clump);
rw::Texture *GetGlossTex(rw::Material *mat);

extern bool RimlightEnable;
extern float RimlightMult;
extern InterpolatedColor RampStart;
extern InterpolatedColor RampEnd;
extern InterpolatedFloat Offset;
extern InterpolatedFloat Scale;
extern InterpolatedFloat Scaling;
extern rw::ObjPipeline *rimPipe;
extern rw::ObjPipeline *rimSkinPipe;
void CreateRimLightPipes(void);
void DestroyRimLightPipes(void);
void AttachRimPipe(rw::Atomic *atomic);
void AttachRimPipe(rw::Clump *clump);

}
#endif // rouz edit (Claude)

//+ rouz edit (Claude)
// C entry points into the environment map state
#ifdef __cplusplus
extern "C" {
#endif
bool CustomPipes_IsRenderingEnvMap(void);
RwCamera *CustomPipes_GetEnvMapCam(void);
bool CustomPipes_GetEnvMapCamPos(CVector *pos);
bool CustomPipes_GetEnvMapCamAt(CVector *at);
int CustomPipes_EnvMapSphereVisible(const CVector *centre, float radius);
void CustomPipes_AttachWorldPipe(RpAtomic *atomic);
void CustomPipes_AttachGlossPipe(RpAtomic *atomic);
void CustomPipes_AttachRimPipeClump(RpClump *clump);
void CustomPipes_AttachVehiclePipeClump(RpClump *clump);
void CustomPipes_CustomPipeInit(void);
void CustomPipes_CustomPipeShutdown(void);
void CustomPipes_SetTxdFindCallback(void);
//+ rouz edit (Claude)
void CustomPipes_CustomPipeRegister(void);
void CustomPipes_EnvMapRender(void);
#ifdef REVC_SOFTWARE_POLYGONS
void CustomPipes_CaptureStoredShadowsForEnvMap(void);
#endif
//- rouz edit (Claude)
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#endif

#ifdef __cplusplus // rouz edit (Claude)
namespace WorldRender{
extern int numBlendInsts[3];
void AtomicFirstPass(RpAtomic *atomic, int pass);
void AtomicFullyTransparent(RpAtomic *atomic, int pass, int fadeAlpha);
void RenderBlendPass(int pass);
}
#endif // rouz edit (Claude)

//+ rouz edit (Claude)
// C entry points into the world renderer, in custompipes.cpp
#ifdef __cplusplus
extern "C" {
#endif
void WorldRender_AtomicFirstPass(RpAtomic *atomic, int pass);
void WorldRender_AtomicFullyTransparent(RpAtomic *atomic, int pass, int fadeAlpha);
void WorldRender_RenderBlendPass(int pass);
void WorldRender_ClearBlendInsts(int pass);
void WorldRender_SetStencilState(int state);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

#endif
