//+ rouz edit (Claude)
// The CPU object pipeline's per-atomic stage of the software polygon renderer: lights, render states, the optional Neo
// material inputs, skinning matrices and per-material state, moved out of renderAtomic in SoftwarePolygons.cpp
#include "common.h"

#if defined(REVC_SOFTWARE_POLYGONS) && defined(RW_GL3)

#include <string.h>
#include "SoftwarePolygons_internal.h"
#include "Lights.h"
#if defined(EXTENDED_PIPELINES) && defined(LIBRW)
#include "Weather.h"
#include "custompipes.h"
#endif

void *cita_win_malloc(size_t, const char *, const char *, int);
void cita_win_free(void *, const char *, const char *, int);
#define SP_CIT_MALLOC(size) cita_win_malloc((size), __FILE__, __func__, __LINE__)
#define SP_CIT_FREE(ptr) cita_win_free((ptr), __FILE__, __func__, __LINE__)

static void *sp_zalloc(size_t size)
{
	void *p = SP_CIT_MALLOC(size ? size : 1);
	if(p)
		memset(p, 0, size);
	return p;
}

static uint32_t sp_atomicState(RwRenderState state)
{
	RwUInt32 value = 0;
	RwRenderStateGet(state, &value);
	return value;
}

#if defined(EXTENDED_PIPELINES) && defined(LIBRW)
// The Neo tweak values are C globals of custompipes_neo.c
void SoftwarePolygons_getRimTweaks(float start[4], float end[4], float *offset, float *scale, float *scaling)
{
	const CustomPipesColor rampStart = CustomPipes_GetInterpolatedColor(&CustomPipes_RampStart);
	const CustomPipesColor rampEnd = CustomPipes_GetInterpolatedColor(&CustomPipes_RampEnd);
	start[0] = rampStart.r; start[1] = rampStart.g; start[2] = rampStart.b; start[3] = rampStart.a;
	end[0] = rampEnd.r; end[1] = rampEnd.g; end[2] = rampEnd.b; end[3] = rampEnd.a;
	*offset = CustomPipes_GetInterpolatedFloat(&CustomPipes_Offset);
	*scale = CustomPipes_GetInterpolatedFloat(&CustomPipes_Scale);
	*scaling = CustomPipes_GetInterpolatedFloat(&CustomPipes_Scaling);
}

void SoftwarePolygons_getVehicleTweaks(float *power, float *fresnel, float specular[4])
{
	*power = CustomPipes_GetInterpolatedFloat(&CustomPipes_Power);
	*fresnel = CustomPipes_GetInterpolatedFloat(&CustomPipes_Fresnel);
	const CustomPipesColor color = CustomPipes_GetInterpolatedColor(&CustomPipes_SpecColor);
	specular[0] = color.r; specular[1] = color.g; specular[2] = color.b; specular[3] = color.a;
}

float SoftwarePolygons_getWorldLightmapBlend(void) { return CustomPipes_GetInterpolatedFloat(&CustomPipes_WorldLightmapBlend); }
#endif

void SoftwarePolygons_renderAtomicGeometry(RpAtomic *atomic)
{
	SoftwarePolygonsFramebuffer *framebuffer = &SoftwarePolygons_framebuffer;
	// Count every pipeline entry before checking whether CPU geometry is available
	framebuffer->pipelineCalls++;
	framebuffer->totalPipelineCalls++;
	// Skip the geometry stage when its runtime option is disabled
	if(!SoftwarePolygons_Get(SOFTPOLY_renderGeometryStage))
		return;
	// Read optional material and transparency settings once per atomic
	const bool deferTransparency = SoftwarePolygons_Get(SOFTPOLY_deferTransparentStage) != 0;
	const bool advancedMaterials = SoftwarePolygons_Get(SOFTPOLY_renderAdvancedMaterialsStage) != 0;
	const bool dynamicLights = SoftwarePolygons_Get(SOFTPOLY_renderDynamicLightsStage) != 0;
	// Skip geometry without CPU vertices and cameras outside the scene pass
	SpAtomicInfo info;
	memset(&info, 0, sizeof(info));
	if(!SoftwarePolygons_describeAtomic(atomic, &info) || SoftwarePolygons_width == 0 || SoftwarePolygons_height == 0){
		framebuffer->missingCpuGeometry++;
		return;
	}
	RwCamera *camera = info.camera;
	// Count atomics that reach the CPU rasterizer
	framebuffer->submittedAtomics++;
	// Collect the same world lights that librw sends to its OpenGL vertex shader
	RwRGBAReal ambient = { 0.0f, 0.0f, 0.0f, 0.0f };
	// Keep separate directional and local light capacity from the RenderWare light lists
	enum { maxCpuLights = 16 };
	SpCpuLight cpuLights[maxCpuLights];
	memset(cpuLights, 0, sizeof(cpuLights));
	int cpuLightCount = 0;
	if(dynamicLights && (info.geometryFlags & SP_GEOMETRY_LIGHT) && info.haveWorld){
		RpLight *directionalLights[8] = { 0 };
		RpLight *localLights[8] = { 0 };
		int numDirectionals = 8, numLocals = 8;
		SoftwarePolygons_enumerateLights(atomic, directionalLights, &numDirectionals, localLights, &numLocals, &ambient);
		for(int i = 0; i < numDirectionals && cpuLightCount < maxCpuLights; i++){
			SpLightInfo light;
			if(!directionalLights[i])
				continue;
			SoftwarePolygons_describeLight(directionalLights[i], &light);
			if(!light.frame)
				continue;
			const RwMatrix *lightMatrix = RwFrameGetLTM(light.frame);
			SpCpuLight *state = &cpuLights[cpuLightCount++];
			state->type = light.type;
			state->direction = lightMatrix->at;
			state->color = light.color;
		}
		for(int i = 0; i < numLocals && cpuLightCount < maxCpuLights; i++){
			SpLightInfo light;
			if(!localLights[i])
				continue;
			SoftwarePolygons_describeLight(localLights[i], &light);
			if(!light.frame)
				continue;
			const RwMatrix *lightMatrix = RwFrameGetLTM(light.frame);
			SpCpuLight *state = &cpuLights[cpuLightCount++];
			state->type = light.type;
			state->position = lightMatrix->pos;
			state->direction = lightMatrix->at;
			state->color = light.color;
			state->radius = light.radius;
			state->minusCosAngle = light.minusCosAngle;
		}
	// Use the ambient light of the C lighting owner when it lights atomics
	}else if((info.geometryFlags & SP_GEOMETRY_LIGHT) && (RpLight*)Lights_Ambient){
		SpLightInfo light;
		SoftwarePolygons_describeLight((RpLight*)Lights_Ambient, &light);
		if(light.flags & SP_LIGHTFLAG_ATOMICS)
			ambient = light.color;
	}
	const bool hasVertexNormals = (info.geometryFlags & SP_GEOMETRY_NORMALS) && info.normals != NULL;
	// Skip world normal transforms when neither lighting nor advanced materials use them
	const bool needsVertexNormals = hasVertexNormals && (dynamicLights || advancedMaterials);
	const bool dynamicLighting = hasVertexNormals && cpuLightCount > 0;
	// Capture the caller's cull mode once for every triangle in this atomic
	const uint32_t cullMode = sp_atomicState(rwRENDERSTATECULLMODE);
	// Capture the GL alpha-test function and reference, the fog and the stencil state for this atomic
	const SpAlphaTestState alphaTest = SoftwarePolygons_getAlphaTestState();
	const SpFogState fog = SoftwarePolygons_getFogState(camera);
	const SpStencilState stencil = SoftwarePolygons_getStencilState();
	// Capture alpha blending and depth writing once for all triangles in this atomic
	const bool vertexAlphaEnabled = sp_atomicState(rwRENDERSTATEVERTEXALPHAENABLE) != 0;
	const bool depthWrite = sp_atomicState(rwRENDERSTATEZWRITEENABLE) != 0;
	uint32_t sourceBlend = sp_atomicState(rwRENDERSTATESRCBLEND);
	const uint32_t destinationBlend = sp_atomicState(rwRENDERSTATEDESTBLEND);
	const float alphaMultiplier = SoftwarePolygons_atomicAlphaMultiplier;
	// Activate registered road gloss and ped rim lighting when their custom pipes are enabled,
	// skipping expensive optional material setup while retaining base textures and UV transforms
	const unsigned atomicFlags = advancedMaterials ? SoftwarePolygons_getAtomicFlags(atomic) : 0;
	bool glossAtomic = (atomicFlags & SP_ATOMIC_GLOSS) != 0;
	bool rimlightAtomic = (atomicFlags & SP_ATOMIC_RIMLIGHT) != 0;
	bool vehicleAtomic = (atomicFlags & SP_ATOMIC_VEHICLE) != 0;
	// Track vehicle materials that need recursion protection in environment maps
	bool reflectedVehicleAtomic = false;
#if defined(EXTENDED_PIPELINES) && defined(LIBRW)
	// Avoid sampling the environment texture while rendering that texture
	reflectedVehicleAtomic = vehicleAtomic && CustomPipes_VehiclePipeSwitch == CUSTOMPIPES_VEHICLEPIPE_NEO &&
		CustomPipes_bRenderingEnvMap;
	if(reflectedVehicleAtomic)
		vehicleAtomic = false;
	RwV3d glossLightDirection = { 0.0f, 0.0f, 0.0f };
	RwV3d glossEyePosition = { 0.0f, 0.0f, 0.0f };
	RwV3d rimViewDirection = { 0.0f, 0.0f, 0.0f };
	float rimOffset = 0.0f, rimScale = 0.0f, rimIntensity = 0.0f;
	float rimRampStart[3] = { 0.0f }, rimRampEnd[3] = { 0.0f };
	RwV3d vehicleEyePosition = { 0.0f, 0.0f, 0.0f };
	float vehiclePower = 0.0f, vehicleFresnel = 0.0f, vehicleSpecularity = 0.0f;
	float vehicleLightStrength = 0.0f;
	RwV3d vehicleSpecDirections[5];
	RwRGBAReal vehicleSpecColors[5];
	float vehicleSpecPowers[5] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
	memset(vehicleSpecDirections, 0, sizeof(vehicleSpecDirections));
	memset(vehicleSpecColors, 0, sizeof(vehicleSpecColors));
	RpLight *directLight = (RpLight*)Lights_Direct;
	// Read the gloss light direction and eye position from the main directional light and the camera
	if(glossAtomic && CustomPipes_GlossEnable && directLight && RpLightGetFrame(directLight) && RwCameraGetFrame(camera)){
		glossLightDirection = RwFrameGetLTM(RpLightGetFrame(directLight))->at;
		glossEyePosition = RwFrameGetLTM(RwCameraGetFrame(camera))->pos;
	}else
		glossAtomic = false;
	// Read the rim light ramp and the view direction
	if(rimlightAtomic && CustomPipes_RimlightEnable && RwCameraGetFrame(camera)){
		float start[4], end[4], scaling;
		SoftwarePolygons_getRimTweaks(start, end, &rimOffset, &rimScale, &scaling);
		rimViewDirection = RwFrameGetLTM(RwCameraGetFrame(camera))->at;
		rimIntensity = scaling*CustomPipes_RimlightMult;
		rimRampStart[0] = start[0]; rimRampStart[1] = start[1]; rimRampStart[2] = start[2];
		rimRampEnd[0] = end[0]; rimRampEnd[1] = end[1]; rimRampEnd[2] = end[2];
	}else
		rimlightAtomic = false;
	// Read the Neo vehicle specular lights, the main directional one first
	if(vehicleAtomic && CustomPipes_VehiclePipeSwitch == CUSTOMPIPES_VEHICLEPIPE_NEO &&
	   RwCameraGetFrame(camera)){
		float specular[4];
		vehicleEyePosition = RwFrameGetLTM(RwCameraGetFrame(camera))->pos;
		SoftwarePolygons_getVehicleTweaks(&vehiclePower, &vehicleFresnel, specular);
		vehicleSpecularity = CustomPipes_VehicleSpecularity;
		vehicleLightStrength = specular[3];
		if(directLight && RpLightGetFrame(directLight)){
			vehicleSpecDirections[0] = RwFrameGetLTM(RpLightGetFrame(directLight))->at;
			vehicleSpecColors[0].red = specular[0];
			vehicleSpecColors[0].green = specular[1];
			vehicleSpecColors[0].blue = specular[2];
			vehicleSpecPowers[0] = vehiclePower;
		}else
			vehicleAtomic = false;
		for(int light = 0; vehicleAtomic && light < 4; light++){
			SpLightInfo extra;
			if(!Lights_ExtraDirectionals[light])
				continue;
			SoftwarePolygons_describeLight((RpLight*)Lights_ExtraDirectionals[light], &extra);
			if(!(extra.flags & SP_LIGHTFLAG_ATOMICS) || !extra.frame)
				continue;
			vehicleSpecDirections[light+1] = RwFrameGetLTM(extra.frame)->at;
			vehicleSpecColors[light+1] = extra.color;
			vehicleSpecPowers[light+1] = vehiclePower*2.0f;
		}
	}else
		vehicleAtomic = false;
	if(vehicleAtomic)
		sourceBlend = SP_BLEND_ONE;
#else
	glossAtomic = false;
	rimlightAtomic = false;
	vehicleAtomic = false;
#endif

	// Project vertices with RenderWare's world to screen matrix used by camera culling
	SpScreenVertex *transformed = (SpScreenVertex*)sp_zalloc((size_t)info.numVertices*sizeof(SpScreenVertex));
	const RwMatrix *model = RwFrameGetLTM(RpAtomicGetFrame(atomic));
	// Combine the model and camera transforms once for this atomic
	RwMatrix modelView;
	RwMatrixMultiply(&modelView, model, info.viewMatrix);
	// Cache the object normal transform only when this geometry has normals
	SpNormalTransform modelNormalTransform;
	memset(&modelNormalTransform, 0, sizeof(modelNormalTransform));
	if(needsVertexNormals)
		modelNormalTransform = sp_makeNormalTransform(model);
	// Build the same skin matrices as the GL pipeline for animated clump atomics, with a matching cached normal
	// transform for every skin matrix when animated normals need them
	SpSkinInfo skin;
	RwMatrix *boneMatrices = NULL;
	SpNormalTransform *boneNormalTransforms = NULL;
	int boneCount = 0;
	if(SoftwarePolygons_describeSkin(atomic, &skin)){
		boneCount = skin.numBones;
		boneMatrices = (RwMatrix*)sp_zalloc((size_t)boneCount*sizeof(RwMatrix));
		if(needsVertexNormals)
			boneNormalTransforms = (SpNormalTransform*)sp_zalloc((size_t)boneCount*sizeof(SpNormalTransform));
		RwMatrix inverseModel;
		if(!skin.localSpace)
			RwMatrixInvert(&inverseModel, model);
		for(int bone = 0; bone < boneCount; bone++){
			RwMatrix inverseBone = skin.inverseMatrices[bone];
			inverseBone.flags = 0;
			if(skin.localSpace)
				RwMatrixMultiply(&boneMatrices[bone], &inverseBone, &skin.hierarchyMatrices[bone]);
			else{
				RwMatrix animatedBone;
				RwMatrixMultiply(&animatedBone, &skin.hierarchyMatrices[bone], &inverseModel);
				RwMatrixMultiply(&boneMatrices[bone], &inverseBone, &animatedBone);
			}
			// Precompute this bone's inverse transpose only when normals need it
			if(needsVertexNormals)
				boneNormalTransforms[bone] = sp_makeNormalTransform(&boneMatrices[bone]);
		}
	}
	// Skin, light and project every vertex in SoftwarePolygons_vertex.c
	SpVertexJob vertexJob;
	memset(&vertexJob, 0, sizeof(vertexJob));
	vertexJob.numVertices = info.numVertices;
	vertexJob.vertices = info.vertices;
	vertexJob.normals = info.normals;
	vertexJob.texCoords0 = info.numTexCoordSets > 0 && info.texCoords[0] ? info.texCoords[0] : NULL;
	vertexJob.texCoords1 = info.numTexCoordSets > 1 && info.texCoords[1] ? info.texCoords[1] : NULL;
	vertexJob.colors = info.colors;
	if(boneCount > 0){
		vertexJob.weights = skin.weights;
		vertexJob.indices = skin.indices;
		vertexJob.boneMatrices = boneMatrices;
		vertexJob.boneNormalTransforms = boneNormalTransforms;
		vertexJob.boneCount = boneCount;
	}
	vertexJob.model = model;
	vertexJob.modelView = &modelView;
	vertexJob.viewMatrix = info.viewMatrix;
	vertexJob.modelNormalTransform = modelNormalTransform;
	vertexJob.nearPlane = info.nearPlane;
	vertexJob.perspective = info.perspective;
	vertexJob.viewWindowX = info.viewWindowX;
	vertexJob.viewWindowY = info.viewWindowY;
	vertexJob.viewOffsetX = info.viewOffsetX;
	vertexJob.viewOffsetY = info.viewOffsetY;
	vertexJob.needsVertexNormals = needsVertexNormals;
	vertexJob.dynamicLighting = dynamicLighting;
	vertexJob.geometryLit = (info.geometryFlags & SP_GEOMETRY_LIGHT) != 0;
	vertexJob.lights = cpuLights;
	vertexJob.lightCount = cpuLightCount;
#if defined(EXTENDED_PIPELINES) && defined(LIBRW)
	// Pass the optional Neo vehicle, rim and gloss inputs
	vertexJob.vehicleAtomic = vehicleAtomic;
	vertexJob.rimlightAtomic = rimlightAtomic;
	vertexJob.glossAtomic = glossAtomic;
	vertexJob.vehicleEyePosition = vehicleEyePosition;
	for(int light = 0; light < 5; light++){
		vertexJob.vehicleSpecDirections[light] = vehicleSpecDirections[light];
		vertexJob.vehicleSpecColors[light] = vehicleSpecColors[light];
		vertexJob.vehicleSpecPowers[light] = vehicleSpecPowers[light];
	}
	vertexJob.rimViewDirection = rimViewDirection;
	vertexJob.rimOffset = rimOffset;
	vertexJob.rimScale = rimScale;
	vertexJob.rimIntensity = rimIntensity;
	for(int channel = 0; channel < 3; channel++){
		vertexJob.rimRampStart[channel] = rimRampStart[channel];
		vertexJob.rimRampEnd[channel] = rimRampEnd[channel];
	}
	vertexJob.glossEyePosition = glossEyePosition;
	vertexJob.glossLightDirection = glossLightDirection;
#endif
	SoftwarePolygons_transformVertices(&vertexJob, transformed);

	// Resolve each material's color and decoded texture once per atomic
	SpMaterialState *materialStates = (SpMaterialState*)sp_zalloc((size_t)info.numMaterials*sizeof(SpMaterialState));
	SpMaterialState fallback;
	memset(&fallback, 0, sizeof(fallback));
	fallback.color = (RwRGBA){ 190, 190, 190, 255 };
	fallback.blendColor = fallback.color;
	fallback.surfaceAmbient = 1.0f;
	fallback.surfaceDiffuse = 1.0f;
	fallback.resolved = true;
	const bool hasTexCoords = info.numTexCoordSets > 0 && info.texCoords[0];
	// Capture the per-atomic draw state used by the C triangle stages
	SpAtomicDrawState drawState;
	memset(&drawState, 0, sizeof(drawState));
	drawState.nearPlane = info.nearPlane;
	drawState.farPlane = info.farPlane;
	drawState.perspective = info.perspective;
	drawState.hasVertexColors = info.colors != NULL;
	drawState.ambient = ambient;
	drawState.dynamicLighting = dynamicLighting;
	drawState.rimlight = rimlightAtomic;
	drawState.vehicle = vehicleAtomic;
	drawState.cullMode = cullMode;
	drawState.fog = fog;
	drawState.stencil = stencil;
	drawState.alphaTest = alphaTest;
	drawState.vertexAlphaEnabled = vertexAlphaEnabled;
	drawState.depthWrite = depthWrite;
	drawState.sourceBlend = sourceBlend;
	drawState.destinationBlend = destinationBlend;
	drawState.alphaMultiplier = alphaMultiplier;
	drawState.deferTransparent = SoftwarePolygons_deferTransparentTriangles && deferTransparency;
	drawState.defer = SoftwarePolygons_deferTriangle;
	drawState.envMapFlipU = info.envMapFlipU;
	// Rasterize each source triangle with its material color and texture
	for(int i = 0; i < info.numTriangles; i++){
		const SpTriangle *tri = &info.triangles[i];
		if(tri->v[0] >= info.numVertices || tri->v[1] >= info.numVertices || tri->v[2] >= info.numVertices)
			continue;
		// Clip against both depth planes in SoftwarePolygons_vertex.c
		SpScreenVertex polygon[6];
		const int polygonCount = SoftwarePolygons_clipTriangle(&transformed[tri->v[0]], &transformed[tri->v[1]],
			&transformed[tri->v[2]], &drawState, polygon);
		if(polygonCount == 0)
			continue;
		// Reuse the material state across triangles sharing the same material ID
		SpMaterialState *state = &fallback;
		if(tri->matId < info.numMaterials && info.materials[tri->matId]){
			state = &materialStates[tri->matId];
			if(!state->resolved){
				RpMaterial *material = info.materials[tri->matId];
				SpMaterialInfo mat;
				memset(&mat, 0, sizeof(mat));
				SoftwarePolygons_describeMaterial(material, !(vehicleAtomic || reflectedVehicleAtomic), &mat);
				state->color = info.geometryFlags & SP_GEOMETRY_MODULATE ? mat.color : (RwRGBA){ 255, 255, 255, 255 };
				state->blendColor = mat.color;
				state->surfaceAmbient = mat.ambient;
				state->surfaceDiffuse = mat.diffuse;
				state->source = mat.texture;
				state->cached = hasTexCoords ? SoftwarePolygons_getCachedTexture(state->source) : NULL;
#if defined(EXTENDED_PIPELINES) && defined(LIBRW)
				// Resolve the active Neo vehicle environment and specular settings
				if(vehicleAtomic){
					state->vehicleState.enabled = true;
					state->vehicleState.environmentSource = CustomPipes_EnvMapTex;
					state->vehicleState.environmentCached = SoftwarePolygons_getCachedTexture(state->vehicleState.environmentSource);
					state->vehicleState.fresnel = vehicleFresnel;
					state->vehicleState.shininess = mat.specular*CustomPipes_VehicleShininess;
					state->vehicleState.specularity = mat.specular == 0.0f
						? 0.0f : vehicleSpecularity;
					state->vehicleState.lightStrength = vehicleLightStrength;
				}
				// Resolve the gloss dictionary texture only for enabled wet-road atomics
				if(glossAtomic && mat.texture && hasTexCoords){
					state->gloss.source = CustomPipes_GetGlossTex(material);
					state->gloss.cached = state->gloss.source ? SoftwarePolygons_getCachedTexture(state->gloss.source) : NULL;
					state->gloss.multiplier = CustomPipes_GlossMult;
				}
#endif
				const bool isDual = mat.hasMatFX &&
					(mat.matfxType == SP_MATFX_DUAL || mat.matfxType == SP_MATFX_DUALUVTRANSFORM);
				// Retain the current UV animation matrices for this material submission
				if(mat.hasMatFX && (mat.matfxType == SP_MATFX_UVTRANSFORM ||
					mat.matfxType == SP_MATFX_DUALUVTRANSFORM)){
					state->baseUVTransform = mat.baseUVTransform;
					state->dualUVTransform = mat.dualUVTransform;
				}
				// Resolve reflection data from both supported environment map material types
				const int environmentIndex = advancedMaterials && mat.hasMatFX ? mat.envIndex : -1;
				if(environmentIndex >= 0){
					state->environment.source = mat.envTexture;
					state->environment.cached = SoftwarePolygons_getCachedTexture(mat.envTexture);
					// Select the camera or material frame used to orient the reflection map
					state->environment.normalMatrix = *info.viewMatrix;
					state->environment.normalMatrix.pos.x = 0.0f;
					state->environment.normalMatrix.pos.y = 0.0f;
					state->environment.normalMatrix.pos.z = 0.0f;
					if(mat.envFrame){
						// Keep camera-space mapping if a malformed environment frame cannot be inverted
						RwMatrix inverseFrame = state->environment.normalMatrix;
						RwMatrix *environmentFrameMatrix = RwFrameGetLTM(mat.envFrame);
						if(environmentFrameMatrix && SoftwarePolygons_invertMatrix(&inverseFrame, environmentFrameMatrix)){
							inverseFrame.pos.x = 0.0f;
							inverseFrame.pos.y = 0.0f;
							inverseFrame.pos.z = 0.0f;
							state->environment.normalMatrix = inverseFrame;
						}
					}
					state->environment.coefficient = mat.envCoefficient;
					state->environment.framebufferAlpha = mat.envFramebufferAlpha;
					state->environment.applyLight = mat.envMapApplyLight;
					state->environment.color = mat.envMapUseMatColor
						? mat.color : mat.envMapColor;
				}
				// Resolve a bump texture for standalone and environment-mapped bump effects
				const int bumpIndex = advancedMaterials && mat.hasMatFX ? mat.bumpIndex : -1;
				if(bumpIndex >= 0 && hasTexCoords){
					state->environment.bumpSource = mat.bumpTexture;
					state->environment.bumpCached = state->environment.bumpSource
						? SoftwarePolygons_getCachedTexture(state->environment.bumpSource) : NULL;
					state->environment.bumpCoefficient = mat.bumpCoefficient;
				}
				// Resolve the enabled dual-texture world lightmap state
				bool useWorldLightmap = false;
#if defined(EXTENDED_PIPELINES) && defined(LIBRW)
				if(advancedMaterials && CustomPipes_LightmapEnable && info.numTexCoordSets > 1 &&
				   info.texCoords[1] && isDual){
					state->dualTexture.source = mat.dualTexture;
					state->dualTexture.cached = state->dualTexture.source
						? SoftwarePolygons_getCachedTexture(state->dualTexture.source) : NULL;
					if(state->dualTexture.cached){
						state->dualTexture.coefficient = SoftwarePolygons_getWorldLightmapBlend()*CustomPipes_LightmapMult;
						state->dualTexture.lightmap = true;
						state->dualTexture.usesSecondaryUV = true;
						useWorldLightmap = true;
					}
				}
#endif
				// Resolve the regular MatFX blend when no world lightmap pass applies
				if(advancedMaterials && !useWorldLightmap && hasTexCoords && isDual){
					state->dualTexture.source = mat.dualTexture;
					state->dualTexture.cached = state->dualTexture.source
						? SoftwarePolygons_getCachedTexture(state->dualTexture.source) : NULL;
					if(state->dualTexture.cached){
						state->dualTexture.coefficient = 1.0f;
						state->dualTexture.sourceBlend = mat.dualSourceBlend;
						state->dualTexture.destinationBlend = mat.dualDestinationBlend;
						state->dualTexture.lightmap = false;
						state->dualTexture.usesSecondaryUV = false;
					}
				}
				state->resolved = true;
			}
		}
		// Transform the material UVs and submit or defer the fan in SoftwarePolygons_vertex.c
		SoftwarePolygons_drawMaterialPolygon(polygon, polygonCount, state, &drawState);
	}

	SP_CIT_FREE(materialStates);
	if(boneNormalTransforms)
		SP_CIT_FREE(boneNormalTransforms);
	if(boneMatrices)
		SP_CIT_FREE(boneMatrices);
	SP_CIT_FREE(transformed);
}

#endif
//- rouz edit (Claude)
