//+ rouz edit (Claude)
// The parts of the fake RenderWare API that need no librw internals, moved from fake.cpp
#include "common.h"
#include <rpskin.h> // RpSkin, RwMatrixWeights and, through rphanim.h, RpHAnimHierarchyFlag
#include "rtcharse.h"
#include <ctype.h>

rwFrameList *rwFrameListDeinitialize(rwFrameList *frameList) {
	RwFree(frameList->frames);
	frameList->frames = nil;
	return frameList;
}

// TODO
void _rwD3D8TexDictionaryEnableRasterFormatConversion(bool enable) { }

void RwIm2DVertexSetCameraX(RwIm2DVertex *vert, RwReal camx) { }
void RwIm2DVertexSetCameraY(RwIm2DVertex *vert, RwReal camy) { }

// TODO
void RwD3D8EngineSetRefreshRate(RwUInt32 refreshRate) {}
RwBool RwD3D8DeviceSupportsDXTTexture(void) { return true; }

RwInt32 RpGeometryAddMorphTarget(RpGeometry *geometry) { return RpGeometryAddMorphTargets(geometry, 1); }

// RwMatrix's axis and position accessors, on the librw layout that common.h mirrors
RwV3d *RwMatrixGetRight(RwMatrix *matrix) { return &matrix->right; }
RwV3d *RwMatrixGetUp(RwMatrix *matrix) { return &matrix->up; }
RwV3d *RwMatrixGetAt(RwMatrix *matrix) { return &matrix->at; }
RwV3d *RwMatrixGetPos(RwMatrix *matrix) { return &matrix->pos; }

// The RwImage and RwRaster fields, through the librw layouts in common.h
RwImage *RwImageSetStride(RwImage *image, RwInt32 stride) { image->stride = stride; return image; }
RwImage *RwImageSetPixels(RwImage *image, RwUInt8 *pixels) { image->pixels = pixels; return image; }
RwImage *RwImageSetPalette(RwImage *image, RwRGBA *palette) { image->palette = (RwUInt8*)palette; return image; }
RwInt32 RwImageGetWidth(const RwImage *image) { return image->width; }
RwInt32 RwImageGetHeight(const RwImage *image) { return image->height; }
RwInt32 RwImageGetDepth(const RwImage *image) { return image->depth; }
RwInt32 RwImageGetStride(const RwImage *image) { return image->stride; }
RwUInt8 *RwImageGetPixels(const RwImage *image) { return image->pixels; }
RwRGBA *RwImageGetPalette(const RwImage *image) { return (RwRGBA*)image->palette; }
RwInt32 RwRasterGetWidth(const RwRaster *raster) { return raster->width; }
RwInt32 RwRasterGetHeight(const RwRaster *raster) { return raster->height; }
RwInt32 RwRasterGetStride(const RwRaster *raster) { return raster->stride; }
RwInt32 RwRasterGetDepth(const RwRaster *raster) { return raster->depth; }
RwRaster *RwRasterGetParent(const RwRaster *raster) { return raster->parent; }

// The RwObject and RwCamera fields, through the librw layouts in rwlayouts.h
RwUInt8 RwObjectGetType(const RwObject *obj) { return obj->type; }
RwFrame *rwObjectGetParent(const RwObject *obj) { return (RwFrame*)obj->parent; }
RwCamera *RwCameraSetProjection(RwCamera *camera, RwCameraProjection projection) { camera->projection = projection; return camera; }
RwCameraProjection RwCameraGetProjection(const RwCamera *camera) { return (RwCameraProjection)camera->projection; }
const RwV2d *RwCameraGetViewOffset(const RwCamera *camera) { return &camera->viewOffset; }
const RwV2d *RwCameraGetViewWindow(const RwCamera *camera) { return &camera->viewWindow; }
RwCamera *RwCameraSetRaster(RwCamera *camera, RwRaster *raster) { camera->frameBuffer = raster; return camera; }
RwRaster *RwCameraGetRaster(const RwCamera *camera) { return camera->frameBuffer; }
RwCamera *RwCameraSetZRaster(RwCamera *camera, RwRaster *zRaster) { camera->zBuffer = zRaster; return camera; }
RwRaster *RwCameraGetZRaster(const RwCamera *camera) { return camera->zBuffer; }
RwReal RwCameraGetNearClipPlane(const RwCamera *camera) { return camera->nearPlane; }
RwReal RwCameraGetFarClipPlane(const RwCamera *camera) { return camera->farPlane; }
RwCamera *RwCameraSetFogDistance(RwCamera *camera, RwReal fogDistance) { camera->fogPlane = fogDistance; return camera; }
RwReal RwCameraGetFogDistance(const RwCamera *camera) { return camera->fogPlane; }
RwMatrix *RwCameraGetViewMatrix(RwCamera *camera) { return &camera->viewMatrix; }
RwFrame *RwCameraGetFrame(const RwCamera *camera) { return (RwFrame*)camera->object.parent; }
RpWorld *RwCameraGetWorld(const RwCamera *camera) { return (RpWorld*)camera->world; }
RwCamera *RwCameraBeginUpdate(RwCamera *camera) { camera->beginUpdateCB(camera); return camera; }

RwFrustumTestResult RwCameraFrustumTestSphere(const RwCamera *camera, const RwSphere *sphere)
{
	RwFrustumTestResult res = rwSPHEREINSIDE;
	int i;

	// Test the sphere against the six frustum planes, as rw::Camera::frustumTestSphere does
	for(i = 0; i < 6; i++){
		const RwReal *n = camera->frustumPlanes[i].normal;
		RwReal dist = n[0]*sphere->center.x + n[1]*sphere->center.y + n[2]*sphere->center.z - camera->frustumPlanes[i].distance;
		if(sphere->radius < dist)
			return rwSPHEREOUTSIDE;
		if(sphere->radius > -dist)
			res = rwSPHEREBOUNDARY;
	}
	return res;
}

RwCamera *RwCameraSetViewOffset(RwCamera *camera, const RwV2d *offset)
{
	// Set the offset and update the frame's objects, as rw::Camera::setViewOffset does
	camera->viewOffset = *offset;
	if(camera->object.parent)
		RwFrameUpdateObjects((RwFrame*)camera->object.parent);
	return camera;
}

RwCamera *RwCameraSetViewWindow(RwCamera *camera, const RwV2d *viewWindow)
{
	// Set the window and update the frame's objects, as rw::Camera::setViewWindow does
	camera->viewWindow = *viewWindow;
	if(camera->object.parent)
		RwFrameUpdateObjects((RwFrame*)camera->object.parent);
	return camera;
}
RwCamera *RwCameraEndUpdate(RwCamera *camera) { camera->endUpdateCB(camera); return camera; }
RwFrame *RwFrameGetParent(const RwFrame *frame) { return (RwFrame*)frame->object.parent; }
RwMatrix *RwFrameGetMatrix(RwFrame *frame) { return &frame->matrix; }
// The frame transforms change the local matrix then mark the frame dirty, as rw::Frame does
RwFrame *RwFrameTranslate(RwFrame *frame, const RwV3d *v, RwOpCombineType combine) { RwMatrixTranslate(&frame->matrix, v, combine); return RwFrameUpdateObjects(frame); }
RwFrame *RwFrameRotate(RwFrame *frame, const RwV3d *axis, RwReal angle, RwOpCombineType combine) { RwMatrixRotate(&frame->matrix, axis, angle, combine); return RwFrameUpdateObjects(frame); }
RwFrame *RwFrameScale(RwFrame *frame, const RwV3d *v, RwOpCombineType combine) { RwMatrixScale(&frame->matrix, v, combine); return RwFrameUpdateObjects(frame); }
RwFrame *RwFrameTransform(RwFrame *frame, const RwMatrix *m, RwOpCombineType combine) { RwMatrixTransform(&frame->matrix, m, combine); return RwFrameUpdateObjects(frame); }
RwFrame *RwFrameSetIdentity(RwFrame *frame) { RwMatrixSetIdentity(&frame->matrix); return RwFrameUpdateObjects(frame); }

RwFrame *RwFrameOrthoNormalize(RwFrame *frame)
{
	// Normalize this local basis before updating attached objects
	if(!frame)
		return frame;
	RwMatrixOrthoNormalize(&frame->matrix, &frame->matrix);
	return RwFrameUpdateObjects(frame);
}

RwFrame *RwFrameForAllObjects(RwFrame *frame, RwObjectCallBack callBack, void *data)
{
	struct RwLLLinkFields *lnk, *next;

	// Visit the objects attached to the frame, each linked by its rw::ObjectWithFrame inFrame, until a callback returns NULL
	for(lnk = frame->objectList.next; next = lnk->next, lnk != &frame->objectList; lnk = next)
		if(callBack(&RWLLLINK_DATA(lnk, struct RpAtomicFields, inFrame)->object, data) == NULL)
			break;
	return frame;
}

const RwTexDictionary *RwTexDictionaryForAllTextures(const RwTexDictionary *dict, RwTextureCallBack fpCallBack, void *pData)
{
	struct RwLLLinkFields *lnk, *next;

	// Visit the dictionary's textures until a callback returns NULL
	for(lnk = dict->textures.next; next = lnk->next, lnk != &dict->textures; lnk = next)
		if(fpCallBack(RWLLLINK_DATA(lnk, RwTexture, inDict), pData) == NULL)
			break;
	return dict;
}

RpGeometry *RpGeometryForAllMaterials(RpGeometry *geometry, RpMaterialCallBack fpCallBack, void *pData)
{
	int i;

	// Visit the geometry's materials until a callback returns NULL
	for(i = 0; i < geometry->matList.numMaterials; i++)
		if(fpCallBack(geometry->matList.materials[i], pData) == NULL)
			break;
	return geometry;
}

RpGeometry *RpGeometryTriangleSetMaterial(RpGeometry *geometry, RpTriangle *triangle, RpMaterial *material)
{
	RpMaterial **ml;
	RwInt32 id, space;

	// Find the material in the geometry's list, as librw's MaterialList::findIndex does
	for(id = 0; id < geometry->matList.numMaterials; id++)
		if(geometry->matList.materials[id] == material)
			break;

	// Otherwise append it, growing the list by 20 and taking a reference, as librw's MaterialList::appendMaterial does
	if(id >= geometry->matList.numMaterials){
		if(geometry->matList.numMaterials >= geometry->matList.space){
			space = geometry->matList.space + 20;
			if(geometry->matList.materials)
				ml = (RpMaterial**)RwRealloc(geometry->matList.materials, space*sizeof(RpMaterial*));
			else
				ml = (RpMaterial**)RwMalloc(space*sizeof(RpMaterial*));
			if(ml == NULL)
				return NULL;
			geometry->matList.space = space;
			geometry->matList.materials = ml;
		}
		id = geometry->matList.numMaterials++;
		geometry->matList.materials[id] = material;
		material->refCount++;
	}

	triangle->matId = id;
	return geometry;
}

RpClump *RpClumpForAllAtomics(RpClump *clump, RpAtomicCallBack callback, void *pData)
{
	struct RwLLLinkFields *lnk, *next;

	// Visit the clump's atomics until a callback returns NULL
	for(lnk = clump->atomics.next; next = lnk->next, lnk != &clump->atomics; lnk = next)
		if(callback(RWLLLINK_DATA(lnk, RpAtomic, inClump), pData) == NULL)
			break;
	return clump;
}

RwInt32 RpClumpGetNumAtomics(RpClump *clump)
{
	struct RwLLLinkFields *lnk;
	RwInt32 n = 0;

	// Count the clump's atomics
	for(lnk = clump->atomics.next; lnk != &clump->atomics; lnk = lnk->next)
		n++;
	return n;
}

// librw's LLLink::remove, LinkList::add and LinkList::append
static void LLLinkRemove(struct RwLLLinkFields *link)
{
	link->prev->next = link->next;
	link->next->prev = link->prev;
}

static void LinkListAdd(struct RwLLLinkFields *list, struct RwLLLinkFields *link)
{
	link->next = list->next;
	link->prev = list;
	list->next->prev = link;
	list->next = link;
}

static void LinkListAppend(struct RwLLLinkFields *list, struct RwLLLinkFields *link)
{
	link->next = list;
	link->prev = list->prev;
	list->prev->next = link;
	list->prev = link;
}

// librw's ObjectWithFrame::setFrame, on the flattened object and inFrame of a camera, light or atomic
static void SetObjectFrame(struct RwObjectFields *object, struct RwLLLinkFields *inFrame, RwFrame *frame)
{
	// Leave the old frame's object list
	if(object->parent)
		LLLinkRemove(inFrame);
	object->parent = frame;

	// Join the front of the new frame's object list and update its objects
	if(frame){
		LinkListAdd(&frame->objectList, inFrame);
		RwFrameUpdateObjects(frame);
	}
}

// librw's syncLTMRecurse, the flags gathered along the siblings as librw does
static void SyncLTMRecurse(RwFrame *frame, RwUInt8 hierarchyFlags)
{
	for(; frame; frame = frame->next){
		hierarchyFlags |= frame->object.privateFlags;
		if(hierarchyFlags & 0x04){	// rw::Frame::SUBTREESYNCLTM
			RwMatrixMultiply(&frame->ltm, &frame->matrix, &((RwFrame*)frame->object.parent)->ltm);
			frame->object.privateFlags &= ~0x04;
		}
		SyncLTMRecurse(frame->child, hierarchyFlags);
	}
}

RwMatrix *RwFrameGetLTM(RwFrame *frame)
{
	RwFrame *root = frame->root;

	// Sync the hierarchy's LTMs when the root says they're stale, as rw::Frame::getLTM and syncHierarchyLTM do
	if(root->object.privateFlags & 0x01){	// rw::Frame::HIERARCHYSYNCLTM
		if(root->object.privateFlags & 0x04)	// rw::Frame::SUBTREESYNCLTM
			root->ltm = root->matrix;
		SyncLTMRecurse(root->child, root->object.privateFlags);
		root->object.privateFlags &= ~0x05;	// rw::Frame::SYNCLTM
	}
	return &frame->ltm;
}

// librw's Frame::setHierarchyRoot
static void SetHierarchyRoot(RwFrame *frame, RwFrame *root)
{
	RwFrame *child;
	frame->root = root;
	for(child = frame->child; child; child = child->next)
		SetHierarchyRoot(child, root);
}

RwFrame *RwFrameRemoveChild(RwFrame *child)
{
	RwFrame *parent = (RwFrame*)child->object.parent;
	RwFrame *c = parent->child;

	// Unlink the frame from its parent's child list, as rw::Frame::removeChild does
	if(c == child)
		parent->child = child->next;
	else{
		while(c->next != child)
			c = c->next;
		c->next = child->next;
	}
	child->object.parent = NULL;
	child->next = NULL;

	// Make the frame the root of its own hierarchy
	SetHierarchyRoot(child, child);
	RwFrameUpdateObjects(child);
	return child;
}

RwFrame *RwFrameAddChild(RwFrame *parent, RwFrame *child)
{
	RwFrame *c;

	// Put the frame at the front of the parent's child list, as rw::Frame::addChild does without append
	if(child->object.parent)
		RwFrameRemoveChild(child);
	child->next = parent->child;
	parent->child = child;
	child->object.parent = parent;
	child->root = parent->root;
	for(c = child->child; c; c = c->next)
		SetHierarchyRoot(c, parent);	// librw roots the grandchildren at the parent, not at parent->root

	// A frame that was a root leaves the dirty list
	if(child->object.privateFlags & 0x03){	// rw::Frame::HIERARCHYSYNC
		LLLinkRemove(&child->inDirtyList);
		child->object.privateFlags &= ~0x03;
	}
	RwFrameUpdateObjects(parent);
	return parent;
}

RwCamera *RwCameraSetFrame(RwCamera *camera, RwFrame *frame) { SetObjectFrame(&camera->object, &camera->inFrame, frame); return camera; }
RpLight *RpLightSetFrame(RpLight *light, RwFrame *frame) { SetObjectFrame(&light->object, &light->inFrame, frame); return light; }

RpAtomic *RpAtomicSetFrame(RpAtomic *atomic, RwFrame *frame)
{
	// Set the frame and mark the world bounding sphere dirty, as rw::Atomic::setFrame does
	SetObjectFrame(&atomic->object, &atomic->inFrame, frame);
	atomic->object.privateFlags |= 0x01;	// rw::Atomic::WORLDBOUNDDIRTY
	return atomic;
}

RpClump *RpClumpAddAtomic(RpClump *clump, RpAtomic *atomic)
{
	// Put the atomic at the end of the clump's atomic list, as rw::Clump::addAtomic does
	assert(atomic->clump == NULL);
	atomic->clump = clump;
	LinkListAppend(&clump->atomics, &atomic->inClump);
	return clump;
}

RpClump *RpClumpRemoveAtomic(RpClump *clump, RpAtomic *atomic)
{
	// Take the atomic out of the clump's atomic list, as rw::Clump::removeAtomic does
	assert(atomic->clump == clump);
	LLLinkRemove(&atomic->inClump);
	atomic->clump = NULL;
	return clump;
}

const RpMorphTarget *RpMorphTargetCalcBoundingSphere(const RpMorphTarget *morphTarget, RwSphere *boundingSphere)
{
	RwV3d min = {  1000000.0f,  1000000.0f,  1000000.0f };
	RwV3d max = { -1000000.0f, -1000000.0f, -1000000.0f };
	const RwV3d *v = morphTarget->vertices;
	RwInt32 j, numVertices = ((const struct RpGeometryFields*)morphTarget->parent)->numVertices;

	// Find the vertices' bounding box, as rw::MorphTarget::calculateBoundingSphere does
	for(j = 0; j < numVertices; j++){
		if(v->x > max.x) max.x = v->x;
		if(v->x < min.x) min.x = v->x;
		if(v->y > max.y) max.y = v->y;
		if(v->y < min.y) min.y = v->y;
		if(v->z > max.z) max.z = v->z;
		if(v->z < min.z) min.z = v->z;
		v++;
	}

	// Centre the sphere on the box and reach its corner
	boundingSphere->center.x = (min.x+max.x)*(1/2.0f);
	boundingSphere->center.y = (min.y+max.y)*(1/2.0f);
	boundingSphere->center.z = (min.z+max.z)*(1/2.0f);
	max.x -= boundingSphere->center.x;
	max.y -= boundingSphere->center.y;
	max.z -= boundingSphere->center.z;
	boundingSphere->radius = sqrtf(max.x*max.x + max.y*max.y + max.z*max.z);
	return morphTarget;
}

RpGeometry *RpGeometryLock(RpGeometry *geometry, RwInt32 lockMode)
{
	// Note the locked parts and drop the meshes when the polygons are locked, as rw::Geometry::lock does
	geometry->lockedSinceInst |= lockMode;
	if(lockMode & rpGEOMETRYLOCKPOLYGONS){
		RwFree(geometry->meshHeader);
		geometry->meshHeader = NULL;
	}
	return geometry;
}

RpClump *RpClumpSetFrame(RpClump *clump, RwFrame *frame) { clump->object.parent = frame; return clump; }

RpWorld *RpWorldAddCamera(RpWorld *world, RwCamera *camera)
{
	// Attach the camera and update its frame's objects, as rw::World::addCamera does
	assert(camera->world == NULL);
	camera->world = world;
	if(camera->object.parent)
		RwFrameUpdateObjects((RwFrame*)camera->object.parent);
	return world;
}

RpWorld *RpWorldRemoveCamera(RpWorld *world, RwCamera *camera)
{
	// Detach the camera, as rw::World::removeCamera does
	assert(camera->world == world);
	camera->world = NULL;
	return world;
}

RpWorld *RpWorldAddLight(RpWorld *world, RpLight *light)
{
	struct RpWorldFields *w = (struct RpWorldFields*)world;

	// Put the light in the global or local list, as rw::World::addLight does
	assert(light->world == NULL);
	light->world = world;
	if(light->object.subType < rpLIGHTPOINT)
		LinkListAppend(&w->globalLights, &light->inWorld);
	else{
		LinkListAppend(&w->localLights, &light->inWorld);
		if(light->object.parent)
			RwFrameUpdateObjects((RwFrame*)light->object.parent);
	}
	return world;
}

RpWorld *RpWorldRemoveLight(RpWorld *world, RpLight *light)
{
	// Take the light out of its world list, as rw::World::removeLight does
	assert(light->world == world);
	LLLinkRemove(&light->inWorld);
	light->world = NULL;
	return world;
}

RpClump *RpClumpRender(RpClump *clump)
{
	struct RwLLLinkFields *lnk, *next;

	// Render the clump's atomics that have the render flag, like rw::Clump::render
	for(lnk = clump->atomics.next; lnk != &clump->atomics; lnk = next){
		RpAtomic *atomic = RWLLLINK_DATA(lnk, struct RpAtomicFields, inClump);
		next = lnk->next;
		if(atomic->object.flags & rpATOMICRENDER)
			atomic->renderCB(atomic);
	}
	return clump;
}

RpAtomic *RpAtomicSetGeometry(RpAtomic *atomic, RpGeometry *geometry, RwUInt32 flags)
{
	// Release the old geometry and keep a reference to the new one, as rw::Atomic::setGeometry does
	if(atomic->geometry)
		RpGeometryDestroy(atomic->geometry);
	if(geometry)
		geometry->refCount++;
	atomic->geometry = geometry;
	if(flags & 0x01)	// rw::Atomic::SAMEBOUNDINGSPHERE
		return atomic;

	// Take the bounding sphere of the first morph target and update the frame's objects
	if(geometry){
		atomic->boundingSphere = geometry->morphTargets[0].boundingSphere;
		if(atomic->object.parent)
			RwFrameUpdateObjects((RwFrame*)atomic->object.parent);
	}
	return atomic;
}

RwTexture *RwTextureAddRef(RwTexture *texture) { texture->refCount++; return texture; }

RpMaterial *RpMaterialSetTexture(RpMaterial *material, RwTexture *texture)
{
	// Release the old texture and keep a reference to the new one, as rw::Material::setTexture does
	if(material->texture)
		RwTextureDestroy((RwTexture*)material->texture);
	if(texture)
		texture->refCount++;
	material->texture = texture;
	return material;
}

RwTexture *RwTexDictionaryAddTexture(RwTexDictionary *dict, RwTexture *texture)
{
	// Move the texture to the front of the dictionary's list, as rw::TexDictionary::addFront does
	if(texture->dict)
		LLLinkRemove(&texture->inDict);
	texture->dict = dict;
	LinkListAdd(&dict->textures, &texture->inDict);
	return texture;
}

// librw's strncmp_ci
static int StrncmpCI(const char *s1, const char *s2, int n)
{
	char c1, c2;
	while(n--){
		c1 = tolower(*s1);
		c2 = tolower(*s2);
		if(c1 != c2)
			return c1 - c2;
		if(c1 == '\0')
			return 0;
		s1++;
		s2++;
	}
	return 0;
}

RwTexture *RwTexDictionaryFindNamedTexture(RwTexDictionary *dict, const RwChar *name)
{
	struct RwLLLinkFields *lnk, *next;

	// Find the first texture whose name matches case-insensitively, like rw::TexDictionary::find
	for(lnk = dict->textures.next; lnk != &dict->textures; lnk = next){
		RwTexture *texture = RWLLLINK_DATA(lnk, struct RwTextureFields, inDict);
		next = lnk->next;
		if(StrncmpCI(texture->name, name, 32) == 0)
			return texture;
	}
	return NULL;
}

RwFrame *RwFrameForAllChildren(RwFrame *frame, RwFrameCallBack callBack, void *data)
{
	RwFrame *f, *next;

	// Visit the frame's children until a callback returns NULL, like librw's Frame::forAllChildren
	for(f = frame->child; f; f = next){
		next = f->next;
		if(callBack(f, data) == NULL)
			return frame;
	}
	return frame;
}

void RpHAnimHierarchyDestroyCurrentAnim(RpHAnimHierarchy *hierarchy)
{
	// Destroy and clear the interpolator's current animation
	if(hierarchy->interpolator->currentAnim){
		RpHAnimAnimationDestroy(hierarchy->interpolator->currentAnim);
		hierarchy->interpolator->currentAnim = NULL;
	}
}

void *RpHAnimHierarchyGetInterpFrame(RpHAnimHierarchy *hierarchy, RwInt32 index) { return (RwUInt8*)&hierarchy->interpolator[1] + index * hierarchy->interpolator->currentInterpKeyFrameSize; }

RpHAnimHierarchy *RpHAnimHierarchySetFlags(RpHAnimHierarchy *hierarchy, RpHAnimHierarchyFlag flags) { hierarchy->flags = flags; return hierarchy; }
RwMatrix *RpHAnimHierarchyGetMatrixArray(RpHAnimHierarchy *hierarchy) { return hierarchy->matrices; }
RwInt32 RpHAnimHierarchyGetNodeID(RpHAnimHierarchy *hierarchy, RwInt32 index) { return hierarchy->nodeInfo[index].id; }

RwInt32 RpHAnimIDGetIndex(RpHAnimHierarchy *hierarchy, RwInt32 ID)
{
	RwInt32 i;

	// Find the node with this ID, like librw's HAnimHierarchy::getIndex
	for(i = 0; i < hierarchy->numNodes; i++)
		if(hierarchy->nodeInfo[i].id == ID)
			return i;
	return -1;
}

// librw's AnimInterpolator::addTime, restarting through RpHAnimHierarchySetCurrentAnim where librw calls setCurrentAnim
RwBool RpHAnimHierarchyAddAnimTime(RpHAnimHierarchy *hierarchy, RwReal time)
{
	struct RpHAnimInterpolatorFields *interp = hierarchy->interpolator;
	struct RpHAnimAnimationFields *anim;
	struct RpHAnimKeyFrameHeaderFields *last, *next;
	struct RpHAnimInterpFrameHeaderFields *ifrm = NULL;
	RwInt32 i;

	// Advance the time, restarting the animation once it runs past its end
	if(time <= 0.0f)
		return true;
	interp->currentTime += time;
	anim = (struct RpHAnimAnimationFields*)interp->currentAnim;
	if(interp->currentTime > anim->duration){
		RpHAnimHierarchySetCurrentAnim(hierarchy, (RpHAnimAnimation*)anim);
		return true;
	}

	// Move each expiring interpolated frame on to the next keyframe
	last = (struct RpHAnimKeyFrameHeaderFields*)((RwUInt8*)anim->keyframes + anim->numFrames*interp->currentAnimKeyFrameSize);
	next = (struct RpHAnimKeyFrameHeaderFields*)interp->nextFrame;
	while(next < last && next->prev->time <= interp->currentTime){
		for(i = 0; i < interp->numNodes; i++){
			ifrm = (struct RpHAnimInterpFrameHeaderFields*)RpHAnimHierarchyGetInterpFrame(hierarchy, i);
			if(ifrm->keyFrame2 == next->prev)
				break;
		}
		ifrm->keyFrame1 = ifrm->keyFrame2;
		ifrm->keyFrame2 = next;
		next = (struct RpHAnimKeyFrameHeaderFields*)((RwUInt8*)interp->nextFrame + interp->currentAnimKeyFrameSize);
		interp->nextFrame = next;
	}

	// Interpolate every node between its two keyframes
	for(i = 0; i < interp->numNodes; i++){
		ifrm = (struct RpHAnimInterpFrameHeaderFields*)RpHAnimHierarchyGetInterpFrame(hierarchy, i);
		((void (*)(void*, void*, void*, RwReal, void*))interp->interpCB)(ifrm, ifrm->keyFrame1, ifrm->keyFrame2, interp->currentTime, ((struct RpHAnimAnimationFields*)interp->currentAnim)->customData);
	}
	return true;
}

// librw's HAnimHierarchy::updateMatrices
RwBool RpHAnimHierarchyUpdateMatrices(RpHAnimHierarchy *hierarchy)
{
	RwMatrix rootMat, animMat;
	RwMatrix *curMat, *parentMat;
	RwMatrix **sp, *stack[64];
	RwFrame *frm, *parfrm;
	struct RpHAnimNodeInfoFields *node;
	struct RpHAnimInterpolatorFields *anim = hierarchy->interpolator;
	RwInt32 i;

	// Start from the parent frame's LTM, or from identity for local space matrices
	sp = stack;
	curMat = hierarchy->matrices;
	frm = hierarchy->parentFrame;
	if(frm && (parfrm = (RwFrame*)frm->object.parent) && !(hierarchy->flags & rpHANIMHIERARCHYLOCALSPACEMATRICES))
		rootMat = *RwFrameGetLTM(parfrm);
	else
		RwMatrixSetIdentity(&rootMat);
	parentMat = &rootMat;
	*sp++ = parentMat;

	// Put each node's animated matrix onto its parent's, pushing and popping parents as the nodes say
	node = hierarchy->nodeInfo;
	for(i = 0; i < hierarchy->numNodes; i++){
		((void (*)(void*, void*))anim->applyCB)(&animMat, RpHAnimHierarchyGetInterpFrame(hierarchy, i));
		RwMatrixMultiply(curMat, &animMat, parentMat);
		if(node->flags & rpHANIMPUSHPARENTMATRIX)
			*sp++ = parentMat;
		parentMat = curMat;
		if(node->flags & rpHANIMPOPPARENTMATRIX)
			parentMat = *--sp;
		assert(sp >= stack);
		assert(sp <= &stack[64]);

		node++;
		curMat++;
	}
	return true;
}

// The RtCharset description, through the librw layout in rwlayouts.h
RtCharset *RtCharsetGetDesc(RtCharset *charset, RtCharsetDesc *desc) { *desc = charset->desc; return charset; }
RwUInt32 RpSkinGetNumBones(RpSkin *skin) { return skin->numBones; }
const RwMatrixWeights *RpSkinGetVertexBoneWeights(RpSkin *skin) { return (const RwMatrixWeights*)skin->weights; }
const RwUInt32 *RpSkinGetVertexBoneIndices(RpSkin *skin) { return (const RwUInt32*)skin->indices; }
const RwMatrix *RpSkinGetSkinToBoneMatrices(RpSkin *skin) { return (const RwMatrix*)skin->inverseMatrices; }

RwFrame *RpClumpGetFrame(const RpClump *clump) { return (RwFrame*)clump->object.parent; }
RwFrame *RpAtomicGetFrame(const RpAtomic *atomic) { return (RwFrame*)atomic->object.parent; }
RpAtomic *RpAtomicSetFlags(RpAtomic *atomic, RwUInt32 flags) { atomic->object.flags = flags; return atomic; }
RwUInt32 RpAtomicGetFlags(const RpAtomic *atomic) { return atomic->object.flags; }
RwSphere *RpAtomicGetBoundingSphere(RpAtomic *atomic) { return &atomic->boundingSphere; }
RpAtomic *RpAtomicRender(RpAtomic *atomic) { atomic->renderCB(atomic); return atomic; }
RpClump *RpAtomicGetClump(const RpAtomic *atomic) { return atomic->clump; }
RpGeometry *RpAtomicGetGeometry(const RpAtomic *atomic) { return atomic->geometry; }
RpAtomicCallBackRender RpAtomicGetRenderCallBack(const RpAtomic *atomic) { return (RpAtomicCallBackRender)atomic->renderCB; }

RpMorphTarget *RpMorphTargetSetBoundingSphere(RpMorphTarget *morphTarget, const RwSphere *boundingSphere) { morphTarget->boundingSphere = *boundingSphere; return morphTarget; }
RwSphere *RpMorphTargetGetBoundingSphere(RpMorphTarget *morphTarget) { return &morphTarget->boundingSphere; }
RwV3d *RpMorphTargetGetVertices(const RpMorphTarget *morphTarget) { return morphTarget->vertices; }
RwV3d *RpMorphTargetGetVertexNormals(const RpMorphTarget *morphTarget) { return morphTarget->normals; }
RpMorphTarget *RpGeometryGetMorphTarget(const RpGeometry *geometry, RwInt32 morphTarget) { return &geometry->morphTargets[morphTarget]; }
RwRGBA *RpGeometryGetPreLightColors(const RpGeometry *geometry) { return geometry->colors; }
RwInt32 RpGeometryGetNumTexCoordSets(const RpGeometry *geometry) { return geometry->numTexCoordSets; }
RwInt32 RpGeometryGetNumVertices(const RpGeometry *geometry) { return geometry->numVertices; }
RpTriangle *RpGeometryGetTriangles(const RpGeometry *geometry) { return geometry->triangles; }
RwInt32 RpGeometryGetNumTriangles(const RpGeometry *geometry) { return geometry->numTriangles; }
RpMaterial *RpGeometryGetMaterial(const RpGeometry *geometry, RwInt32 matNum) { return geometry->matList.materials[matNum]; }
RwUInt32 RpGeometryGetFlags(const RpGeometry *geometry) { return geometry->flags; }
RpGeometry *RpGeometrySetFlags(RpGeometry *geometry, RwUInt32 flags) { geometry->flags = flags; return geometry; }
const RpGeometry *RpGeometryTriangleSetVertexIndices(const RpGeometry *geometry, RpTriangle *triangle, RwUInt16 vert1, RwUInt16 vert2, RwUInt16 vert3) { triangle->v[0] = vert1; triangle->v[1] = vert2; triangle->v[2] = vert3; return geometry; }

RwTexCoords *RpGeometryGetVertexTexCoords(const RpGeometry *geometry, RwTextureCoordinateIndex uvIndex)
{
	// No set is asked for, otherwise the sets are numbered from rwTEXTURECOORDINATEINDEX0
	if(uvIndex == rwNARWTEXTURECOORDINATEINDEX)
		return NULL;
	return (RwTexCoords*)geometry->texCoords[uvIndex-rwTEXTURECOORDINATEINDEX0];
}

RwTexture *RpMaterialGetTexture(const RpMaterial *material) { return (RwTexture*)material->texture; }
RpMaterial *RpMaterialSetColor(RpMaterial *material, const RwRGBA *color) { material->color = *color; return material; }
const RwRGBA *RpMaterialGetColor(const RpMaterial *material) { return &material->color; }
const RwSurfaceProperties *RpMaterialGetSurfaceProperties(const RpMaterial *material) { return &material->surfaceProps; }
RwReal RpLightGetRadius(const RpLight *light) { return light->radius; }
RpLight *RpLightSetRadius(RpLight *light, RwReal radius) { light->radius = radius; return light; }
const RwRGBAReal *RpLightGetColor(const RpLight *light) { return &light->color; }
RwFrame *RpLightGetFrame(const RpLight *light) { return (RwFrame*)light->object.parent; }
RpLight *RpLightSetFlags(RpLight *light, RwUInt32 flags) { light->object.flags = flags; return light; }
RwUInt32 RpLightGetFlags(const RpLight *light) { return light->object.flags; }

RpLight *RpLightSetColor(RpLight *light, const RwRGBAReal *color)
{
	// Set the colour and flag a grey light in privateFlags, as rw::Light::setColor does
	light->color.red = color->red;
	light->color.green = color->green;
	light->color.blue = color->blue;
	light->object.privateFlags = color->red == color->green && color->red == color->blue;
	return light;
}

RwTexture *RwTextureSetName(RwTexture *texture, const RwChar *name) { strncpy(texture->name, name, 32); return texture; }
RwChar *RwTextureGetName(RwTexture *texture) { return texture->name; }
RwTexture *RwTextureSetRaster(RwTexture *texture, RwRaster *raster) { texture->raster = raster; return texture; }
RwRaster *RwTextureGetRaster(const RwTexture *texture) { return texture->raster; }
// The filter mode is the low byte of filterAddressing, the U and V address modes the next two nibbles, as in rw::Texture
RwTexture *RwTextureSetFilterMode(RwTexture *texture, RwTextureFilterMode filtering) { texture->filterAddressing = (texture->filterAddressing & ~0xFF) | filtering; return texture; }
RwTextureFilterMode RwTextureGetFilterMode(const RwTexture *texture) { return (RwTextureFilterMode)(texture->filterAddressing & 0xFF); }
RwTexture *RwTextureSetAddressingU(RwTexture *texture, RwTextureAddressMode addressing) { texture->filterAddressing = (texture->filterAddressing & ~0xF00) | addressing<<8; return texture; }
RwTexture *RwTextureSetAddressingV(RwTexture *texture, RwTextureAddressMode addressing) { texture->filterAddressing = (texture->filterAddressing & ~0xF000) | addressing<<12; return texture; }
RwTexture *RwTextureSetAddressing(RwTexture *texture, RwTextureAddressMode addressing) { RwTextureSetAddressingU(texture, addressing); return RwTextureSetAddressingV(texture, addressing); }
RwTextureAddressMode RwTextureGetAddressingU(const RwTexture *texture) { return (RwTextureAddressMode)((texture->filterAddressing >> 8) & 0xF); }
RwTextureAddressMode RwTextureGetAddressingV(const RwTexture *texture) { return (RwTextureAddressMode)((texture->filterAddressing >> 12) & 0xF); }

#if defined(RW_GL3) || defined(RW_D3D9)
// The immediate mode vertex setters of librw's GL3 and D3D9 devices, on the vertex layouts that common.h mirrors
void RwIm2DVertexSetCameraZ(RwIm2DVertex *vert, RwReal camz) { vert->w = camz; }
void RwIm2DVertexSetRecipCameraZ(RwIm2DVertex *vert, RwReal recipz) { vert->w = 1.0f/recipz; }
void RwIm2DVertexSetScreenX(RwIm2DVertex *vert, RwReal scrnx) { vert->x = scrnx; }
void RwIm2DVertexSetScreenY(RwIm2DVertex *vert, RwReal scrny) { vert->y = scrny; }
void RwIm2DVertexSetScreenZ(RwIm2DVertex *vert, RwReal scrnz) { vert->z = scrnz; }
void RwIm2DVertexSetU(RwIm2DVertex *vert, RwReal texU, RwReal recipz) { vert->u = texU; }
void RwIm2DVertexSetV(RwIm2DVertex *vert, RwReal texV, RwReal recipz) { vert->v = texV; }
void RwIm3DVertexSetPos(RwIm3DVertex *vert, RwReal x, RwReal y, RwReal z) { vert->position.x = x; vert->position.y = y; vert->position.z = z; }
void RwIm3DVertexSetU(RwIm3DVertex *vert, RwReal u) { vert->u = u; }
void RwIm3DVertexSetV(RwIm3DVertex *vert, RwReal v) { vert->v = v; }
#ifdef RW_GL3
void RwIm2DVertexSetIntRGBA(RwIm2DVertex *vert, RwUInt8 red, RwUInt8 green, RwUInt8 blue, RwUInt8 alpha) { vert->r = red; vert->g = green; vert->b = blue; vert->a = alpha; }
void RwIm3DVertexSetRGBA(RwIm3DVertex *vert, RwUInt8 r, RwUInt8 g, RwUInt8 b, RwUInt8 a) { vert->r = r; vert->g = g; vert->b = b; vert->a = a; }
#else
// D3D9 packs the colour as librw's COLOR_ARGB
void RwIm2DVertexSetIntRGBA(RwIm2DVertex *vert, RwUInt8 red, RwUInt8 green, RwUInt8 blue, RwUInt8 alpha) { vert->color = (RwUInt32)alpha<<24 | (RwUInt32)red<<16 | (RwUInt32)green<<8 | blue; }
void RwIm3DVertexSetRGBA(RwIm3DVertex *vert, RwUInt8 r, RwUInt8 g, RwUInt8 b, RwUInt8 a) { vert->color = (RwUInt32)a<<24 | (RwUInt32)r<<16 | (RwUInt32)g<<8 | b; }
#endif
#endif

#ifdef RW_GL3
// glad's uniform function pointers (librw's GL loader), declared here because rl.h can include rouziclib's GLEW instead of glad.h
#ifndef APIENTRY
#define APIENTRY
#endif
extern void (APIENTRY *glad_glUniform3fv)(int location, int count, const float *value);
extern void (APIENTRY *glad_glUniform4fv)(int location, int count, const float *value);

void RwGL3Uniform3fv(RwInt32 location, RwInt32 count, const float *values) { glad_glUniform3fv(location, count, values); }
void RwGL3Uniform4fv(RwInt32 location, RwInt32 count, const float *values) { glad_glUniform4fv(location, count, values); }

// A shader's uniform location, through the librw layout in rwlayouts.h
RwInt32 RwGL3ShaderUniformLocation(void *shader, RwInt32 uniform) { return ((struct RwGL3ShaderFields *)shader)->uniformLocations[uniform]; }
#endif
//- rouz edit (Claude)
