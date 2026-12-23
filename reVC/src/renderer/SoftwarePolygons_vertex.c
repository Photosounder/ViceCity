//+ rouz edit (Claude)
// Per-vertex skinning, lighting and projection, the per-triangle clip and submit stages, and the immediate 3D and 2D batch
// paths of the software polygon renderer, moved out of SoftwarePolygons.cpp
#include "common.h"

#if defined(REVC_SOFTWARE_POLYGONS) && defined(RW_GL3)

#include <string.h>
#include "SoftwarePolygons_internal.h"

void *cita_win_malloc(size_t, const char *, const char *, int);
void cita_win_free(void *, const char *, const char *, int);

void SoftwarePolygons_transformVertices(const SpVertexJob *job, SpScreenVertex *transformed)
{
	SoftwarePolygonsFramebuffer *framebuffer = &SoftwarePolygons_framebuffer;
	const RwMatrix *model = job->model;
	const bool skinned = job->boneMatrices && job->weights && job->indices;
	for(int i = 0; i < job->numVertices; i++){
		RwV3d projected;
		// Blend each bind pose vertex by its animated bone matrices
		const RwV3d *bindVertex = &job->vertices[i];
		RwV3d local = *bindVertex;
		if(skinned){
			RwV3d blended = { 0.0f, 0.0f, 0.0f };
			float totalWeight = 0.0f;
			for(int influence = 0; influence < 4; influence++){
				const float weight = job->weights[(size_t)i*4+influence];
				const uint8_t bone = job->indices[(size_t)i*4+influence];
				if(weight <= 0.0f || bone >= job->boneCount)
					continue;
				RwV3d posed;
				sp_transformPoint(&posed, bindVertex, &job->boneMatrices[bone]);
				blended.x += posed.x*weight;
				blended.y += posed.y*weight;
				blended.z += posed.z*weight;
				totalWeight += weight;
			}
			if(totalWeight > 0.0f)
				local = blended;
		}
		// Project each posed vertex with the combined matrix
		sp_transformPoint(&projected, &local, job->modelView);
		// Capture the first vertex and projection inputs for debugger inspection
		if(framebuffer->submittedAtomics == 1 && i == 0){
			RwV3d world;
			sp_transformPoint(&world, &local, model);
			const RwV3d *bind = &job->vertices[i];
			const RwMatrix *view = job->viewMatrix;
			framebuffer->firstLocal[0] = bind->x; framebuffer->firstLocal[1] = bind->y; framebuffer->firstLocal[2] = bind->z;
			framebuffer->firstWorld[0] = world.x; framebuffer->firstWorld[1] = world.y; framebuffer->firstWorld[2] = world.z;
			framebuffer->firstProjected[0] = projected.x; framebuffer->firstProjected[1] = projected.y; framebuffer->firstProjected[2] = projected.z;
			framebuffer->cameraViewWindow[0] = job->viewWindowX; framebuffer->cameraViewWindow[1] = job->viewWindowY;
			framebuffer->cameraViewOffset[0] = job->viewOffsetX; framebuffer->cameraViewOffset[1] = job->viewOffsetY;
			framebuffer->viewMatrixX[0] = view->right.x; framebuffer->viewMatrixX[1] = view->up.x;
			framebuffer->viewMatrixX[2] = view->at.x; framebuffer->viewMatrixX[3] = view->pos.x;
			framebuffer->viewMatrixY[0] = view->right.y; framebuffer->viewMatrixY[1] = view->up.y;
			framebuffer->viewMatrixY[2] = view->at.y; framebuffer->viewMatrixY[3] = view->pos.y;
		}
		SpScreenVertex *out = &transformed[i];
		out->z = projected.z;
		// Preserve projected camera coordinates for near and far plane clipping
		out->cameraX = projected.x;
		out->cameraY = projected.y;
		// Preserve the first UV set for perspective corrected material sampling
		if(job->texCoords0){
			out->u = job->texCoords0[i].u;
			out->v = job->texCoords0[i].v;
		}else
			out->u = out->v = 0.0f;
		// Preserve the second UV set used by the custom world lightmap pass
		if(job->texCoords1){
			out->dualU = job->texCoords1[i].u;
			out->dualV = job->texCoords1[i].v;
		}else
			out->dualU = out->dualV = 0.0f;
		// Preserve each vertex's prelight color for smooth face shading
		if(job->colors)
			out->color = job->colors[i];
		else{
			out->color.red = 255; out->color.green = 255; out->color.blue = 255; out->color.alpha = 255;
		}
		// Start the wet-road highlight, ped rim lighting and Neo vehicle inputs at zero
		out->glossLightZ = 0.0f;
		out->rimRed = out->rimGreen = out->rimBlue = 0.0f;
		out->vehicleEnvU = out->vehicleEnvV = 0.0f;
		out->vehicleReflectBase = 0.0f;
		out->vehicleSpecRed = out->vehicleSpecGreen = out->vehicleSpecBlue = 0.0f;
		// Transform normals for environment maps and evaluate active world lights
		if(job->needsVertexNormals){
			const RwV3d *bindNormal = &job->normals[i];
			RwV3d localNormal = *bindNormal;
			if(skinned){
				RwV3d blendedNormal = { 0.0f, 0.0f, 0.0f };
				float totalWeight = 0.0f;
				for(int influence = 0; influence < 4; influence++){
					const float weight = job->weights[(size_t)i*4+influence];
					const uint8_t bone = job->indices[(size_t)i*4+influence];
					if(weight <= 0.0f || bone >= job->boneCount)
						continue;
					RwV3d posedNormal;
					sp_transformNormal(&posedNormal, bindNormal, &job->boneNormalTransforms[bone], &job->boneMatrices[bone]);
					blendedNormal.x += posedNormal.x*weight;
					blendedNormal.y += posedNormal.y*weight;
					blendedNormal.z += posedNormal.z*weight;
					totalWeight += weight;
				}
				if(totalWeight > 0.0f)
					localNormal = blendedNormal;
			}
			RwV3d worldNormal;
			// Transform and normalize normals correctly for scaled atomics
			sp_transformNormal(&worldNormal, &localNormal, &job->modelNormalTransform, model);
			const float worldNormalLengthSquared = worldNormal.x*worldNormal.x+
				worldNormal.y*worldNormal.y+worldNormal.z*worldNormal.z;
			if(isfinite(worldNormalLengthSquared) && worldNormalLengthSquared > 0.00000001f){
				const float inverseWorldNormalLength = 1.0f/sqrtf(worldNormalLengthSquared);
				worldNormal.x *= inverseWorldNormalLength;
				worldNormal.y *= inverseWorldNormalLength;
				worldNormal.z *= inverseWorldNormalLength;
			}
			// Retain the world normal until the triangle's environment frame is known
			out->normalX = worldNormal.x;
			out->normalY = worldNormal.y;
			out->normalZ = worldNormal.z;
			// Reproduce the Neo vehicle environment coordinates and directional specular lights
			if(job->vehicleAtomic){
				RwV3d worldPosition;
				sp_transformPoint(&worldPosition, &local, model);
				const float viewX = job->vehicleEyePosition.x-worldPosition.x;
				const float viewY = job->vehicleEyePosition.y-worldPosition.y;
				const float viewZ = job->vehicleEyePosition.z-worldPosition.z;
				const float viewLength = sqrtf(viewX*viewX+viewY*viewY+viewZ*viewZ);
				if(viewLength > 0.0f){
					const float viewDirX = viewX/viewLength;
					const float viewDirY = viewY/viewLength;
					const float viewDirZ = viewZ/viewLength;
					const float normalView = worldNormal.x*viewDirX+
						worldNormal.y*viewDirY+worldNormal.z*viewDirZ;
					const float reflectedX = worldNormal.x*normalView*2.0f-viewDirX;
					const float reflectedY = worldNormal.y*normalView*2.0f-viewDirY;
					const float edge = 1.0f-sp_maxf(0.0f, sp_minf(1.0f, normalView));
					const float edge2 = edge*edge;
					out->vehicleEnvU = reflectedX*0.5f+0.5f;
					out->vehicleEnvV = reflectedY*0.5f+0.5f;
					out->vehicleReflectBase = edge2*edge2*edge;
					for(int light = 0; light < 5; light++){
						const float halfX = viewDirX-job->vehicleSpecDirections[light].x;
						const float halfY = viewDirY-job->vehicleSpecDirections[light].y;
						const float halfZ = viewDirZ-job->vehicleSpecDirections[light].z;
						const float halfLength = sqrtf(halfX*halfX+halfY*halfY+halfZ*halfZ);
						if(halfLength <= 0.0f)
							continue;
						const float specDot = sp_maxf(0.0f, sp_minf(1.0f,
							(worldNormal.x*halfX+worldNormal.y*halfY+worldNormal.z*halfZ)/halfLength));
						const float specFactor = powf(specDot, job->vehicleSpecPowers[light]);
						out->vehicleSpecRed += specFactor*job->vehicleSpecColors[light].red;
						out->vehicleSpecGreen += specFactor*job->vehicleSpecColors[light].green;
						out->vehicleSpecBlue += specFactor*job->vehicleSpecColors[light].blue;
					}
				}
			}
			// Reproduce the animated Neo rim ramp on ped vertices
			if(job->rimlightAtomic){
				const float rimEnable = job->geometryLit ? job->rimIntensity : 0.0f;
				const float normalView = worldNormal.x*job->rimViewDirection.x+
					worldNormal.y*job->rimViewDirection.y+worldNormal.z*job->rimViewDirection.z;
				const float factor = job->rimOffset-job->rimScale*normalView;
				const float ramps[3] = {
					job->rimRampEnd[0]+(job->rimRampStart[0]-job->rimRampEnd[0])*factor,
					job->rimRampEnd[1]+(job->rimRampStart[1]-job->rimRampEnd[1])*factor,
					job->rimRampEnd[2]+(job->rimRampStart[2]-job->rimRampEnd[2])*factor
				};
				out->rimRed = sp_maxf(0.0f, sp_minf(1.0f, ramps[0]*rimEnable));
				out->rimGreen = sp_maxf(0.0f, sp_minf(1.0f, ramps[1]*rimEnable));
				out->rimBlue = sp_maxf(0.0f, sp_minf(1.0f, ramps[2]*rimEnable));
			}
			// Accumulate every active world light into the zero-initialised vertex light sums
			if(job->dynamicLighting){
				RwV3d worldPosition;
				sp_transformPoint(&worldPosition, &local, model);
				for(int lightIndex = 0; lightIndex < job->lightCount; lightIndex++){
					const SpCpuLight *light = &job->lights[lightIndex];
					float lambert = 0.0f, attenuation = 1.0f;
					if(light->type == SP_LIGHT_DIRECTIONAL){
						lambert = sp_maxf(0.0f, -(worldNormal.x*light->direction.x+
							worldNormal.y*light->direction.y+worldNormal.z*light->direction.z));
					}else if((light->type == SP_LIGHT_POINT || light->type == SP_LIGHT_SPOT ||
						light->type == SP_LIGHT_SOFTSPOT) && light->radius > 0.0f){
						const float dirX = worldPosition.x-light->position.x;
						const float dirY = worldPosition.y-light->position.y;
						const float dirZ = worldPosition.z-light->position.z;
						const float distanceSquared = dirX*dirX+dirY*dirY+dirZ*dirZ;
						const float distance = sqrtf(distanceSquared);
						if(distance > 0.0f){
							const float inverseDistance = 1.0f/distance;
							const float nx = dirX*inverseDistance;
							const float ny = dirY*inverseDistance;
							const float nz = dirZ*inverseDistance;
							lambert = sp_maxf(0.0f, -(worldNormal.x*nx+worldNormal.y*ny+worldNormal.z*nz));
							attenuation = sp_maxf(0.0f, 1.0f-distance/light->radius);
							if(light->type == SP_LIGHT_SPOT || light->type == SP_LIGHT_SOFTSPOT){
								const float pcos = nx*light->direction.x+ny*light->direction.y+nz*light->direction.z;
								const float ccos = -light->minusCosAngle;
								const float falloffRange = 1.0f-ccos;
								const float falloff = fabsf(falloffRange) > 0.000001f
									? (pcos-ccos)/falloffRange : (pcos >= ccos ? 1.0f : -1.0f);
								if(falloff < 0.0f)
									lambert = 0.0f;
								lambert *= sp_maxf(falloff, light->type == SP_LIGHT_SPOT ? 1.0f : 0.0f);
							}
						}
					}
					out->lightRed += lambert*attenuation*light->color.red;
					out->lightGreen += lambert*attenuation*light->color.green;
					out->lightBlue += lambert*attenuation*light->color.blue;
				}
			}
		}
		// Match the Neo gloss shader's view and direct-light direction per road vertex
		if(job->glossAtomic){
			RwV3d worldPosition;
			sp_transformPoint(&worldPosition, &local, model);
			const float viewX = job->glossEyePosition.x-worldPosition.x;
			const float viewY = job->glossEyePosition.y-worldPosition.y;
			const float viewZ = job->glossEyePosition.z-worldPosition.z;
			const float viewLength = sqrtf(viewX*viewX+viewY*viewY+viewZ*viewZ);
			if(viewLength > 0.0f){
				const float lightX = viewX/viewLength-job->glossLightDirection.x;
				const float lightY = viewY/viewLength-job->glossLightDirection.y;
				const float lightZ = viewZ/viewLength-job->glossLightDirection.z;
				const float lightLength = sqrtf(lightX*lightX+lightY*lightY+lightZ*lightZ);
				out->glossLightZ = lightLength > 0.0f ? lightZ/lightLength : 0.0f;
			}
		}
		if(projected.z > job->nearPlane){
			// Convert normalized camera coordinates to CPU framebuffer pixels
			const float divisor = job->perspective ? projected.z : 1.0f;
			out->x = SoftwarePolygons_width*projected.x/divisor;
			out->y = SoftwarePolygons_height-SoftwarePolygons_height*projected.y/divisor;
			// Capture the first framebuffer coordinate after perspective division
			if(framebuffer->submittedAtomics == 1 && i == 0){
				framebuffer->firstScreen[0] = out->x;
				framebuffer->firstScreen[1] = out->y;
			}
			// Record the projected extent of vertices in front of the camera
			if(isfinite(out->x) && isfinite(out->y)){
				framebuffer->minScreenX = sp_minf(framebuffer->minScreenX, out->x);
				framebuffer->maxScreenX = sp_maxf(framebuffer->maxScreenX, out->x);
				framebuffer->minScreenY = sp_minf(framebuffer->minScreenY, out->y);
				framebuffer->maxScreenY = sp_maxf(framebuffer->maxScreenY, out->y);
			}
		}
	}
}

int SoftwarePolygons_clipTriangle(const SpScreenVertex *a, const SpScreenVertex *b, const SpScreenVertex *c,
	const SpAtomicDrawState *draw, SpScreenVertex *polygon)
{
	// Skip clipping when all vertices are already inside both depth planes
	const float nearPlane = draw->nearPlane, farPlane = draw->farPlane;
	if(a->z > nearPlane && b->z > nearPlane && c->z > nearPlane &&
	   a->z < farPlane && b->z < farPlane && c->z < farPlane){
		SoftwarePolygons_framebuffer.triviallyUnclippedTriangles++;
		polygon[0] = *a;
		polygon[1] = *b;
		polygon[2] = *c;
		return 3;
	}
	// Clip against the near then the far plane and reject what is left of fewer than three vertices
	const SpScreenVertex sourceVertices[3] = { *a, *b, *c };
	SpScreenVertex nearVertices[6];
	const int nearCount = SoftwarePolygons_clipDepthPlane(sourceVertices, 3, nearVertices, nearPlane, true);
	const int polygonCount = nearCount >= 3
		? SoftwarePolygons_clipDepthPlane(nearVertices, nearCount, polygon, farPlane, false) : 0;
	if(polygonCount < 3){
		SoftwarePolygons_framebuffer.depthRejectedTriangles++;
		return 0;
	}
	// Reproject the clipped vertices to framebuffer pixels
	for(int vertex = 0; vertex < polygonCount; vertex++){
		const float divisor = draw->perspective ? polygon[vertex].z : 1.0f;
		polygon[vertex].x = SoftwarePolygons_width*polygon[vertex].cameraX/divisor;
		polygon[vertex].y = SoftwarePolygons_height-SoftwarePolygons_height*polygon[vertex].cameraY/divisor;
	}
	return polygonCount;
}

void SoftwarePolygons_drawMaterialPolygon(const SpScreenVertex *polygon, int polygonCount,
	const SpMaterialState *state, const SpAtomicDrawState *draw)
{
	// Count triangles that pass the camera depth checks and those whose material has a CPU texture
	SoftwarePolygons_framebuffer.submittedTriangles++;
	if(state->cached || (state->dualTexture.cached && state->dualTexture.coefficient != 0.0f) || state->gloss.cached)
		SoftwarePolygons_framebuffer.texturedTriangles++;
	// Transform both animated material UV channels after depth clipping
	SpScreenVertex renderPolygon[6];
	for(int vertex = 0; vertex < polygonCount; vertex++){
		renderPolygon[vertex] = polygon[vertex];
		sp_transformTextureCoordinate(state->baseUVTransform, &renderPolygon[vertex].u, &renderPolygon[vertex].v);
		float dualU = state->dualTexture.usesSecondaryUV ? polygon[vertex].dualU : polygon[vertex].u;
		float dualV = state->dualTexture.usesSecondaryUV ? polygon[vertex].dualV : polygon[vertex].v;
		sp_transformTextureCoordinate(state->dualUVTransform, &dualU, &dualV);
		renderPolygon[vertex].dualU = dualU;
		renderPolygon[vertex].dualV = dualV;
	}
	// Map clipped world normals through the active material environment frame
	if(state->environment.cached && state->environment.coefficient != 0.0f){
		const float envUScale = draw->envMapFlipU ? -0.5f : 0.5f;
		for(int vertex = 0; vertex < polygonCount; vertex++){
			const RwV3d worldNormal = { polygon[vertex].normalX, polygon[vertex].normalY, polygon[vertex].normalZ };
			RwV3d environmentNormal;
			sp_transformVector(&environmentNormal, &worldNormal, &state->environment.normalMatrix);
			renderPolygon[vertex].u2 = 0.5f+environmentNormal.x*envUScale;
			renderPolygon[vertex].v2 = 0.5f-environmentNormal.y*0.5f;
		}
	}
	// Submit opaque pieces now and retain blended pieces until opaque world rendering finishes
	for(int vertex = 1; vertex+1 < polygonCount; vertex++){
		const SpScreenVertex *triangleB = &renderPolygon[vertex];
		const SpScreenVertex *triangleC = &renderPolygon[vertex+1];
		// Use the material color for surfaces that enter a transparent blend pass
		const bool useBlendColor = state->blendColor.alpha < 255 || draw->alphaMultiplier < 1.0f ||
			draw->vertexAlphaEnabled || (state->cached && !state->cached->opaque) ||
			(state->dualTexture.coefficient != 0.0f && state->dualTexture.cached &&
			 !state->dualTexture.cached->opaque) ||
			(draw->hasVertexColors && (renderPolygon[0].color.alpha < 255 || triangleB->color.alpha < 255 ||
			triangleC->color.alpha < 255));
		const RwRGBA triangleColor = useBlendColor ? state->blendColor : state->color;
		// Classify only when the sorted transparent pass is enabled
		const bool transparent = draw->deferTransparent &&
			SoftwarePolygons_triangleUsesAlpha(&renderPolygon[0], triangleB, triangleC,
				&triangleColor, draw->hasVertexColors, state->cached,
				state->dualTexture.coefficient != 0.0f ? state->dualTexture.cached : NULL,
				draw->vertexAlphaEnabled, draw->alphaMultiplier);
		if(transparent){
			SpDeferredTriangle deferred;
			memset(&deferred, 0, sizeof deferred);
			deferred.vertices[0] = renderPolygon[0];
			deferred.vertices[1] = *triangleB;
			deferred.vertices[2] = *triangleC;
			deferred.color = triangleColor;
			deferred.hasVertexColors = draw->hasVertexColors;
			deferred.ambient = draw->ambient;
			deferred.surfaceAmbient = state->surfaceAmbient;
			deferred.surfaceDiffuse = state->surfaceDiffuse;
			deferred.dynamicLighting = draw->dynamicLighting;
			deferred.rimlight = draw->rimlight;
			deferred.vehicle = draw->vehicle;
			deferred.source = state->source;
			deferred.cached = state->cached;
			deferred.environment = state->environment;
			deferred.dualTexture = state->dualTexture;
			deferred.gloss = state->gloss;
			deferred.vehicleState = state->vehicleState;
			deferred.cullMode = draw->cullMode;
			deferred.fog = draw->fog;
			deferred.stencil = draw->stencil;
			deferred.alphaTest = draw->alphaTest;
			deferred.vertexAlphaEnabled = draw->vertexAlphaEnabled;
			deferred.depthWrite = draw->depthWrite;
			deferred.sourceBlend = draw->sourceBlend;
			deferred.destinationBlend = draw->destinationBlend;
			deferred.alphaMultiplier = draw->alphaMultiplier;
			const float meanDepth = (renderPolygon[0].z+triangleB->z+triangleC->z)/3.0f;
			deferred.sortDepth = isfinite(meanDepth) ? meanDepth : 0.0f;
			draw->defer(&deferred);
		}else
			SoftwarePolygons_drawTriangle(&renderPolygon[0], triangleB, triangleC, &triangleColor,
				draw->hasVertexColors, &draw->ambient, state->surfaceAmbient, state->surfaceDiffuse,
				draw->dynamicLighting, draw->rimlight, draw->vehicle,
				state->source, state->cached, &state->environment, &state->dualTexture, &state->gloss,
				&state->vehicleState, draw->cullMode, &draw->fog, &draw->stencil, &draw->alphaTest,
				draw->vertexAlphaEnabled, draw->depthWrite, draw->sourceBlend, draw->destinationBlend,
				draw->alphaMultiplier);
	}
}

void SoftwarePolygons_drawDeferredTriangle(const SpDeferredTriangle *triangle)
{
	// Draw one retained transparent triangle with its captured state
	SoftwarePolygons_drawTriangle(&triangle->vertices[0], &triangle->vertices[1], &triangle->vertices[2],
		&triangle->color, triangle->hasVertexColors, &triangle->ambient, triangle->surfaceAmbient,
		triangle->surfaceDiffuse, triangle->dynamicLighting, triangle->rimlight, triangle->vehicle,
		triangle->source, triangle->cached, &triangle->environment, &triangle->dualTexture, &triangle->gloss,
		&triangle->vehicleState, triangle->cullMode, &triangle->fog, &triangle->stencil,
		&triangle->alphaTest, triangle->vertexAlphaEnabled, triangle->depthWrite, triangle->sourceBlend,
		triangle->destinationBlend, triangle->alphaMultiplier);
}

// Clips one immediate triangle against both depth planes, then draws its fan
static void sp_drawImmediate3DTriangle(const SpImmediate3DJob *job, const SpScreenVertex *projected, int ia, int ib, int ic)
{
	if(ia < 0 || ib < 0 || ic < 0 || ia >= job->vertexCount ||
	   ib >= job->vertexCount || ic >= job->vertexCount)
		return;
	const SpScreenVertex source[3] = { projected[ia], projected[ib], projected[ic] };
	SpScreenVertex nearVertices[6], farVertices[6];
	int nearCount = SoftwarePolygons_clipDepthPlane(source, 3, nearVertices, job->nearPlane, true);
	if(nearCount < 3)
		return;
	int polygonCount = SoftwarePolygons_clipDepthPlane(nearVertices, nearCount, farVertices, job->farPlane, false);
	const int width = SoftwarePolygons_width, height = SoftwarePolygons_height;
	for(int vertex = 0; vertex < polygonCount; vertex++){
		const float divisor = job->perspective ? farVertices[vertex].z : 1.0f;
		farVertices[vertex].x = width*farVertices[vertex].cameraX/divisor;
		farVertices[vertex].y = height-height*farVertices[vertex].cameraY/divisor;
	}
	for(int vertex = 1; vertex+1 < polygonCount; vertex++)
		SoftwarePolygons_drawImmediateTriangle(&farVertices[0], &farVertices[vertex], &farVertices[vertex+1],
			job->sampler, job->sourceBlend, job->destinationBlend, job->depthTest, job->depthWrite, job->cullMode,
			&job->fog, &job->stencil, &job->alphaTest, NULL);
}

void SoftwarePolygons_renderImmediate3D(const SpImmediate3DJob *job)
{
	const int vertexCount = job->vertexCount;
	const unsigned short *indices = job->indices;
	const int count = job->count;
	const int width = SoftwarePolygons_width, height = SoftwarePolygons_height;
	// Allocate zeroed screen vertices for the batch
	SpScreenVertex *projected = (SpScreenVertex*)cita_win_malloc((size_t)vertexCount*sizeof(SpScreenVertex), __FILE__, __func__, __LINE__);
	if(!projected)
		return;
	memset(projected, 0, (size_t)vertexCount*sizeof(SpScreenVertex));
	// Transform effect vertices with the same camera projection as world atomics
	for(int i = 0; i < vertexCount; i++){
		const RwIm3DVertex *source = &job->vertices[i];
		RwV3d cameraPoint;
		sp_transformPoint(&cameraPoint, &source->position, &job->modelView);
		SpScreenVertex *vertex = &projected[i];
		vertex->cameraX = cameraPoint.x;
		vertex->cameraY = cameraPoint.y;
		vertex->z = cameraPoint.z;
		vertex->u = source->u;
		vertex->v = source->v;
		// Ignore immediate vertex opacity when the active RenderWare state disables it
		vertex->color.red = source->r;
		vertex->color.green = source->g;
		vertex->color.blue = source->b;
		vertex->color.alpha = job->vertexAlphaEnabled ? source->a : 255;
		if(vertex->z >= job->nearPlane){
			const float divisor = job->perspective ? vertex->z : 1.0f;
			vertex->x = width*vertex->cameraX/divisor;
			vertex->y = height-height*vertex->cameraY/divisor;
		}
	}
	// Rasterize antenna and rope line batches with the same scene depth buffer
	if(job->primitiveType == SP_PRIMTYPE_LINELIST || job->primitiveType == SP_PRIMTYPE_POLYLINE){
		const int stride = job->primitiveType == SP_PRIMTYPE_POLYLINE ? 1 : 2;
		for(int i = 0; i+1 < count; i += stride){
			if(indices[i] >= vertexCount || indices[i+1] >= vertexCount)
				continue;
			SoftwarePolygons_drawImmediateLine(projected[indices[i]], projected[indices[i+1]], job->sampler,
				job->sourceBlend, job->destinationBlend, job->depthTest, job->depthWrite, &job->fog, &job->stencil,
				&job->alphaTest, job->nearPlane, job->farPlane, job->perspective);
		}
	}
	// Rasterize immediate point lists as single pixels in the framebuffer
	else if(job->primitiveType == SP_PRIMTYPE_POINTLIST){
		for(int i = 0; i < count; i++){
			if(indices[i] < vertexCount &&
			   projected[indices[i]].z >= job->nearPlane && projected[indices[i]].z <= job->farPlane)
				SoftwarePolygons_drawImmediate2DPoint(&projected[indices[i]], job->sampler,
					job->sourceBlend, job->destinationBlend, job->depthTest, job->depthWrite,
					&job->fog, &job->stencil, &job->alphaTest);
		}
	}
	// Preserve list, strip, and fan topology when submitting immediate triangles
	else if(job->primitiveType == SP_PRIMTYPE_TRILIST){
		for(int i = 0; i+2 < count; i += 3)
			sp_drawImmediate3DTriangle(job, projected, indices[i], indices[i+1], indices[i+2]);
	}else if(job->primitiveType == SP_PRIMTYPE_TRISTRIP){
		// Preserve alternating face winding for immediate world-effect strips
		for(int i = 0; i+2 < count; i++){
			if(i & 1)
				sp_drawImmediate3DTriangle(job, projected, indices[i+1], indices[i], indices[i+2]);
			else
				sp_drawImmediate3DTriangle(job, projected, indices[i], indices[i+1], indices[i+2]);
		}
	}else if(job->primitiveType == SP_PRIMTYPE_TRIFAN){
		for(int i = 1; i+1 < count; i++)
			sp_drawImmediate3DTriangle(job, projected, indices[0], indices[i], indices[i+1]);
	}
	cita_win_free(projected, __FILE__, __func__, __LINE__);
}

// Validates one referenced screen-space triangle before handing it to the rasterizer
static void sp_drawImmediate2DTriangle(const SpImmediate2DJob *job, const SpScreenVertex *projected, int ia, int ib, int ic)
{
	if(ia < 0 || ib < 0 || ic < 0 || ia >= job->vertexCount || ib >= job->vertexCount || ic >= job->vertexCount)
		return;
	SoftwarePolygons_drawImmediateTriangle(&projected[ia], &projected[ib], &projected[ic], job->sampler,
		job->sourceBlend, job->destinationBlend, job->depthTest, job->depthWrite, job->cullMode,
		&job->fog, &job->stencil, &job->alphaTest, job->secondarySampler);
}

void SoftwarePolygons_renderImmediate2D(const SpImmediate2DJob *job)
{
	const int vertexCount = job->vertexCount;
	const unsigned short *indices = job->indices;
	const RwIm2DVertex *source = job->vertices;
	const float *secondaryUVs = job->secondaryUVs;
	// Allocate zeroed screen vertices for the batch
	SpScreenVertex *projected = (SpScreenVertex*)cita_win_malloc((size_t)vertexCount*sizeof(SpScreenVertex), __FILE__, __func__, __LINE__);
	if(!projected)
		return;
	memset(projected, 0, (size_t)vertexCount*sizeof(SpScreenVertex));
	// Convert each Im2D vertex into a CPU pixel coordinate and depth value
	for(int i = 0; i < vertexCount; i++){
		SpScreenVertex *vertex = &projected[i];
		const float cameraZ = source[i].w;
		vertex->x = source[i].x*job->scaleX;
		vertex->y = source[i].y*job->scaleY;
		// Convert OpenGL Im2D screen depth into the CPU buffer's reciprocal camera depth
		const float screenZ = source[i].z;
		const float depthFraction = (screenZ+1.0f)*0.5f;
		const float inverseScreenDepth = (1.0f-depthFraction)/job->nearPlane+
			depthFraction/job->farPlane;
		vertex->z = isfinite(screenZ) && screenZ >= -1.0f && screenZ <= 1.0f &&
			inverseScreenDepth > 0.0f ? 1.0f/inverseScreenDepth :
			(isfinite(cameraZ) && cameraZ >= job->nearPlane && cameraZ <= job->farPlane
				? cameraZ : job->nearPlane);
		vertex->cameraX = vertex->x;
		vertex->cameraY = vertex->y;
		vertex->u = source[i].u;
		vertex->v = source[i].v;
		// Keep optional screen-sample coordinates in the CPU framebuffer's normalized space
		vertex->u2 = secondaryUVs ? secondaryUVs[i*2]*job->secondaryScaleX : 0.0f;
		vertex->v2 = secondaryUVs ? secondaryUVs[i*2+1]*job->secondaryScaleY : 0.0f;
		// Ignore screen-space vertex opacity when the active RenderWare state disables it
		vertex->color.red = source[i].r;
		vertex->color.green = source[i].g;
		vertex->color.blue = source[i].b;
		vertex->color.alpha = job->vertexAlphaEnabled ? source[i].a : 255;
	}
	// Use a row-span gradient path for the untextured horizon quads
	if(SoftwarePolygons_drawImmediateGradientQuad(projected, job->primitiveType, vertexCount, indices,
		job->secondarySampler, job->cached, job->sourceBlend, job->destinationBlend, job->depthTest, job->depthWrite,
		job->cullMode, &job->fog, &job->stencil, &job->alphaTest)){
		cita_win_free(projected, __FILE__, __func__, __LINE__);
		return;
	}
	const int count = indices ? job->indexCount : vertexCount;
#define SP_INDEX(index) (indices ? (int)indices[index] : (index))
	// Preserve the primitive topology while rasterizing indexed and nonindexed draws
	if(job->primitiveType == SP_PRIMTYPE_LINELIST || job->primitiveType == SP_PRIMTYPE_POLYLINE){
		const int stride = job->primitiveType == SP_PRIMTYPE_POLYLINE ? 1 : 2;
		for(int i = 0; i+1 < count; i += stride){
			const int a = SP_INDEX(i), b = SP_INDEX(i+1);
			// Apply the captured tests and texture state to each screen-space line
			if(a >= 0 && b >= 0 && a < vertexCount && b < vertexCount)
				SoftwarePolygons_drawImmediate2DLine(&projected[a], &projected[b], job->sampler,
					job->sourceBlend, job->destinationBlend, job->depthTest, job->depthWrite,
					&job->fog, &job->stencil, &job->alphaTest);
		}
	}else if(job->primitiveType == SP_PRIMTYPE_TRILIST){
		for(int i = 0; i+2 < count; i += 3)
			sp_drawImmediate2DTriangle(job, projected, SP_INDEX(i), SP_INDEX(i+1), SP_INDEX(i+2));
	}else if(job->primitiveType == SP_PRIMTYPE_TRISTRIP){
		// Preserve alternating face winding for immediate screen-effect strips
		for(int i = 0; i+2 < count; i++){
			if(i & 1)
				sp_drawImmediate2DTriangle(job, projected, SP_INDEX(i+1), SP_INDEX(i), SP_INDEX(i+2));
			else
				sp_drawImmediate2DTriangle(job, projected, SP_INDEX(i), SP_INDEX(i+1), SP_INDEX(i+2));
		}
	}else if(job->primitiveType == SP_PRIMTYPE_TRIFAN){
		for(int i = 1; i+1 < count; i++)
			sp_drawImmediate2DTriangle(job, projected, SP_INDEX(0), SP_INDEX(i), SP_INDEX(i+1));
	}else if(job->primitiveType == SP_PRIMTYPE_POINTLIST){
		for(int i = 0; i < count; i++){
			const int index = SP_INDEX(i);
			// Apply the captured tests and texture state to each screen-space point
			if(index >= 0 && index < vertexCount)
				SoftwarePolygons_drawImmediate2DPoint(&projected[index], job->sampler,
					job->sourceBlend, job->destinationBlend, job->depthTest, job->depthWrite,
					&job->fog, &job->stencil, &job->alphaTest);
		}
	}
#undef SP_INDEX
	cita_win_free(projected, __FILE__, __func__, __LINE__);
}

#endif
//- rouz edit (Claude)
