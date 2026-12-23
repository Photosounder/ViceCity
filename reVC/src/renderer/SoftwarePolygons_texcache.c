//+ rouz edit (Claude)
// Decoded material and effect texture caches of the software polygon renderer, moved out of SoftwarePolygons.cpp
#include "common.h"

#if defined(REVC_SOFTWARE_POLYGONS) && defined(RW_GL3)

#include <string.h>
#include "SoftwarePolygons_internal.h"
#include "SoftwarePolygons.h"

void *cita_win_malloc(size_t, const char *, const char *, int);
void cita_win_free(void *, const char *, const char *, int);
#define SP_CIT_MALLOC(size) cita_win_malloc((size), __FILE__, __func__, __LINE__)
#define SP_CIT_FREE(ptr) cita_win_free((ptr), __FILE__, __func__, __LINE__)

// Pointer keyed open addressing map with linear probing, the capacity is zero or a power of two
typedef struct SpPtrMapSlot { const void *key; void *value; } SpPtrMapSlot;
typedef struct SpPtrMap { SpPtrMapSlot *slots; size_t capacity, count; } SpPtrMap;

static size_t sp_hashPointer(const void *key, size_t mask)
{
	uint64_t h = (uint64_t)(uintptr_t)key;
	h ^= h >> 33;
	h *= 0xFF51AFD7ED558CCDull;
	h ^= h >> 33;
	return (size_t)h & mask;
}

// Finds the slot holding the key or the empty slot where it would go
static size_t sp_findPointerSlot(const SpPtrMap *map, const void *key)
{
	const size_t mask = map->capacity - 1;
	size_t i = sp_hashPointer(key, mask);
	while(map->slots[i].key && map->slots[i].key != key)
		i = (i + 1) & mask;
	return i;
}

// Doubles the table and reinserts every entry, returns 0 when allocation fails
static int sp_growPointerMap(SpPtrMap *map)
{
	const size_t capacity = map->capacity ? map->capacity*2 : 256;
	SpPtrMapSlot *slots = (SpPtrMapSlot*)SP_CIT_MALLOC(capacity*sizeof(SpPtrMapSlot));
	if(slots == NULL)
		return 0;
	memset(slots, 0, capacity*sizeof(SpPtrMapSlot));

	SpPtrMapSlot *old = map->slots;
	const size_t oldCapacity = map->capacity;
	map->slots = slots;
	map->capacity = capacity;
	for(size_t i = 0; i < oldCapacity; i++)
		if(old[i].key)
			map->slots[sp_findPointerSlot(map, old[i].key)] = old[i];
	SP_CIT_FREE(old);
	return 1;
}

static void *SpPtrMap_get(const SpPtrMap *map, const void *key)
{
	// Empty slots carry a NULL value so a miss returns NULL
	if(key == NULL || map->capacity == 0)
		return NULL;
	return map->slots[sp_findPointerSlot(map, key)].value;
}

static int SpPtrMap_set(SpPtrMap *map, const void *key, void *value)
{
	if(key == NULL || value == NULL)
		return 0;

	// Update an existing entry in place
	size_t i = map->capacity ? sp_findPointerSlot(map, key) : 0;
	if(map->capacity && map->slots[i].key){
		map->slots[i].value = value;
		return 1;
	}

	// Insert a new entry, keeping the load factor at or below one half
	if((map->count + 1)*2 > map->capacity){
		if(!sp_growPointerMap(map))
			return 0;
		i = sp_findPointerSlot(map, key);
	}
	map->slots[i].key = key;
	map->slots[i].value = value;
	map->count++;
	return 1;
}

static void SpPtrMap_remove(SpPtrMap *map, const void *key)
{
	if(key == NULL || map->capacity == 0)
		return;
	size_t i = sp_findPointerSlot(map, key);
	if(map->slots[i].key == NULL)
		return;

	// Erase with backward shift so every remaining probe chain stays unbroken
	const size_t mask = map->capacity - 1;
	for(size_t j = (i + 1) & mask; map->slots[j].key; j = (j + 1) & mask){
		const size_t home = sp_hashPointer(map->slots[j].key, mask);
		if(((j - home) & mask) >= ((j - i) & mask)){
			map->slots[i] = map->slots[j];
			i = j;
		}
	}
	map->slots[i].key = NULL;
	map->slots[i].value = NULL;
	map->count--;
}

static void SpPtrMap_free(SpPtrMap *map)
{
	// Free the whole table
	SP_CIT_FREE(map->slots);
	memset(map, 0, sizeof *map);
}

// The two caches, each value is a separately allocated SpCachedTexture so returned pointers stay valid until removal

static SpPtrMap sp_textureCache;		// Keyed by RwTexture
static SpPtrMap sp_effectTextureCache;	// Keyed by RwRaster
static unsigned long long sp_cacheFrame;
static size_t sp_textureCacheBytes;
static const size_t sp_textureCacheLimit = 128u*1024u*1024u;

static bool sp_materialNearestMip(void) { return SoftwarePolygons_Get(SOFTPOLY_materialTextureSamplingMode) == SOFTPOLY_TEXTURE_SAMPLING_NEAREST_MIP; }
static bool sp_effectNearestMip(void) { return SoftwarePolygons_Get(SOFTPOLY_worldEffectTextureSamplingMode) == SOFTPOLY_TEXTURE_SAMPLING_NEAREST_MIP; }

// Builds a compact alpha-aware mip chain for one decoded texture
static void sp_buildCachedMipmaps(SpCachedTexture *entry, bool force)
{
	if(!entry || !entry->image || (entry->width <= 1 && entry->height <= 1) ||
	   (!force && !sp_filterUsesMipmaps(entry->filter)))
		return;

	// Count the levels down to a one-pixel image
	int levelCount = 0;
	int levelWidth = entry->width, levelHeight = entry->height;
	while(levelWidth > 1 || levelHeight > 1){
		levelWidth = sp_maxi(1, levelWidth/2);
		levelHeight = sp_maxi(1, levelHeight/2);
		levelCount++;
	}

	// Allocate a level table that remains stable for the lifetime of the cache entry
	SpCachedMipLevel *levels = (SpCachedMipLevel*)SP_CIT_MALLOC((size_t)levelCount*sizeof(SpCachedMipLevel));
	if(!levels)
		return;
	memset(levels, 0, (size_t)levelCount*sizeof(SpCachedMipLevel));
	const uint8_t *sourcePixels = RwImageGetPixels(entry->image);
	int sourceWidth = RwImageGetWidth(entry->image), sourceHeight = RwImageGetHeight(entry->image);
	int sourceStride = RwImageGetStride(entry->image);
	int builtLevels = 0;

	// Downsample every source footprint with premultiplied-alpha color averaging
	for(int level = 0; level < levelCount; level++){
		const int width = sp_maxi(1, sourceWidth/2);
		const int height = sp_maxi(1, sourceHeight/2);
		const int stride = width*4;
		uint8_t *pixels = (uint8_t*)SP_CIT_MALLOC((size_t)stride*height);
		if(!pixels)
			break;

		// Average all source texels covered by each destination texel
		for(int y = 0; y < height; y++){
			const int sourceY0 = y*sourceHeight/height;
			const int sourceY1 = sp_maxi(sourceY0+1, (y+1)*sourceHeight/height);
			for(int x = 0; x < width; x++){
				const int sourceX0 = x*sourceWidth/width;
				const int sourceX1 = sp_maxi(sourceX0+1, (x+1)*sourceWidth/width);
				unsigned int alphaSum = 0, redSum = 0, greenSum = 0, blueSum = 0, sampleCount = 0;
				for(int sourceY = sourceY0; sourceY < sourceY1; sourceY++)
					for(int sourceX = sourceX0; sourceX < sourceX1; sourceX++){
						const uint8_t *sample = sourcePixels+(size_t)sourceY*sourceStride+(size_t)sourceX*4;
						alphaSum += sample[3];
						redSum += sample[0]*sample[3];
						greenSum += sample[1]*sample[3];
						blueSum += sample[2]*sample[3];
						sampleCount++;
					}
				uint8_t *destination = pixels+(size_t)y*stride+(size_t)x*4;
				destination[3] = (uint8_t)((alphaSum+sampleCount/2)/sampleCount);
				destination[0] = alphaSum ? (uint8_t)((redSum+alphaSum/2)/alphaSum) : 0;
				destination[1] = alphaSum ? (uint8_t)((greenSum+alphaSum/2)/alphaSum) : 0;
				destination[2] = alphaSum ? (uint8_t)((blueSum+alphaSum/2)/alphaSum) : 0;
			}
		}
		levels[builtLevels].pixels = pixels;
		levels[builtLevels].width = width;
		levels[builtLevels].height = height;
		levels[builtLevels].stride = stride;
		builtLevels++;
		entry->cpuBytes += (size_t)stride*height;
		sourcePixels = pixels;
		sourceWidth = width;
		sourceHeight = height;
		sourceStride = stride;
	}

	// Retain completed levels and discard an unused table after an allocation failure
	if(builtLevels == 0)
		SP_CIT_FREE(levels);
	else{
		entry->mipLevels = levels;
		entry->mipLevelCount = builtLevels;
		entry->cpuBytes += (size_t)levelCount*sizeof(SpCachedMipLevel);
	}
}

// Releases the decoded base image and every generated mip allocation
static void sp_destroyCachedTexture(SpCachedTexture *entry)
{
	if(!entry)
		return;

	// Destroy the RenderWare-owned decoded image
	if(entry->image){
		RwImageDestroy(entry->image);
		entry->image = NULL;
	}

	// Free each raw CPU mip allocation, then the level table
	for(int level = 0; level < entry->mipLevelCount; level++)
		if(entry->mipLevels[level].pixels)
			SP_CIT_FREE(entry->mipLevels[level].pixels);
	if(entry->mipLevels)
		SP_CIT_FREE(entry->mipLevels);
	entry->mipLevels = NULL;
	entry->mipLevelCount = 0;
	entry->cpuBytes = 0;
}

// Tells whether every texel of a decoded image is fully opaque
static bool sp_imageIsOpaque(RwImage *image)
{
	const uint8_t *pixels = RwImageGetPixels(image);
	const int width = RwImageGetWidth(image), height = RwImageGetHeight(image), stride = RwImageGetStride(image);
	for(int y = 0; y < height; y++)
		for(int x = 0; x < width; x++)
			if(pixels[(size_t)y*stride+(size_t)x*4+3] != 255)
				return false;
	return true;
}

// Reads the latest GPU contents for a RenderWare camera texture
static bool sp_refreshCachedTexturePixels(SpCachedTexture *entry, bool accountForTextureCache)
{
	if(!entry || !entry->raster)
		return false;
	bool topDown = true;
	RwImage *image = SoftwarePolygons_readTextureImage(entry->raster, &topDown);
	if(!image)
		return false;
	SpCachedTexture decoded;
	memset(&decoded, 0, sizeof decoded);
	decoded.width = entry->width;
	decoded.height = entry->height;
	decoded.filter = entry->filter;
	decoded.image = image;
	decoded.topDown = topDown;

	// Record alpha coverage before replacing the previous frame's texture copy
	decoded.opaque = sp_imageIsOpaque(image);
	decoded.cpuBytes = (size_t)RwImageGetStride(image)*RwImageGetHeight(image);
	sp_buildCachedMipmaps(&decoded, sp_materialNearestMip() || sp_effectNearestMip());

	// Swap the new copy into the entry
	if(accountForTextureCache)
		sp_textureCacheBytes -= entry->cpuBytes;
	sp_destroyCachedTexture(entry);
	entry->image = decoded.image;
	entry->mipLevels = decoded.mipLevels;
	entry->mipLevelCount = decoded.mipLevelCount;
	entry->cpuBytes = decoded.cpuBytes;
	entry->topDown = decoded.topDown;
	entry->opaque = decoded.opaque;
	if(accountForTextureCache)
		sp_textureCacheBytes += entry->cpuBytes;
	return true;
}

// Destroys an entry's pixels, removes it from its map and frees it
static void sp_eraseCachedTexture(SpPtrMap *map, const void *key, SpCachedTexture *entry)
{
	sp_destroyCachedTexture(entry);
	SpPtrMap_remove(map, key);
	SP_CIT_FREE(entry);
}

// Allocates a zeroed entry for a new cache key
static SpCachedTexture *sp_newCachedTexture(void)
{
	SpCachedTexture *entry = (SpCachedTexture*)SP_CIT_MALLOC(sizeof(SpCachedTexture));
	if(entry)
		memset(entry, 0, sizeof *entry);
	return entry;
}

const SpCachedTexture *SoftwarePolygons_getCachedTexture(RwTexture *source)
{
	// Accept ordinary textures and dynamically rendered camera textures with a valid size
	SpTextureInfo texture;
	SpRasterInfo info;
	if(!SoftwarePolygons_describeTexture(source, &texture) || !SoftwarePolygons_describeRaster(texture.raster, &info) ||
	   info.width <= 0 || info.height <= 0)
		return NULL;
	RwRaster *raster = texture.raster;

	SpCachedTexture *entry = (SpCachedTexture*)SpPtrMap_get(&sp_textureCache, source);
	if(entry){
		// Reuse the decoded image only while the material still refers to the same raster, filter and source data
		if(entry->raster == raster && entry->width == info.width && entry->height == info.height &&
		   entry->format == info.format && entry->filter == texture.filter &&
		   memcmp(entry->name, texture.name, 32) == 0 && memcmp(entry->mask, texture.mask, 32) == 0){
			// Generate missing levels when nearest mip sampling is selected after the texture was cached
			if(sp_materialNearestMip() && entry->image && !entry->mipLevelCount){
				const size_t oldBytes = entry->cpuBytes;
				sp_buildCachedMipmaps(entry, true);
				sp_textureCacheBytes += entry->cpuBytes-oldBytes;
			}

			// Refresh live camera textures after a frame or auxiliary camera pass
			if(info.cameraTexture && !info.renderTarget &&
			   (entry->lastUsed != sp_cacheFrame || SoftwarePolygons_offscreenFrameActive))
				sp_refreshCachedTexturePixels(entry, true);
			entry->lastUsed = sp_cacheFrame;
			return entry->image ? entry : NULL;
		}

		// Remove stale decoded pixels before rebuilding the cache entry
		sp_textureCacheBytes -= entry->cpuBytes;
		sp_eraseCachedTexture(&sp_textureCache, source, entry);
	}

	// Read and cache the first CPU copy of this material texture
	entry = sp_newCachedTexture();
	if(!entry)
		return NULL;
	entry->raster = raster;
	entry->width = info.width;
	entry->height = info.height;
	entry->format = info.format;
	entry->filter = texture.filter;
	memcpy(entry->name, texture.name, 32);
	memcpy(entry->mask, texture.mask, 32);
	entry->lastUsed = sp_cacheFrame;
	entry->image = SoftwarePolygons_readTextureImage(raster, &entry->topDown);

	// Record whether sampling this texture can ever discard a pixel
	entry->opaque = entry->image != NULL;
	if(entry->image){
		entry->opaque = sp_imageIsOpaque(entry->image);
		entry->cpuBytes = (size_t)RwImageGetStride(entry->image)*RwImageGetHeight(entry->image);
		sp_buildCachedMipmaps(entry, sp_materialNearestMip());
	}

	// Keep the entry, even without an image, until the next frame's trim
	if(!SpPtrMap_set(&sp_textureCache, source, entry)){
		sp_destroyCachedTexture(entry);
		SP_CIT_FREE(entry);
		return NULL;
	}
	sp_textureCacheBytes += entry->cpuBytes;
	return entry->image ? entry : NULL;
}

const SpCachedTexture *SoftwarePolygons_getCachedEffectTexture(RwRaster *raster)
{
	// Accept ordinary effect rasters and dynamically rendered camera textures
	SpRasterInfo info;
	if(!SoftwarePolygons_describeRaster(raster, &info))
		return NULL;

	// Read the active sampler filter before lazily building effect mip levels
	const uint32_t filter = SoftwarePolygons_textureFilterState();
	SpCachedTexture *entry = (SpCachedTexture*)SpPtrMap_get(&sp_effectTextureCache, raster);
	if(entry){
		if(entry->width == info.width && entry->height == info.height && entry->format == info.format){
			// Refresh effect camera textures after a frame or auxiliary camera pass
			if(info.cameraTexture && !info.renderTarget &&
			   (entry->lastUsed != sp_cacheFrame || SoftwarePolygons_offscreenFrameActive))
				sp_refreshCachedTexturePixels(entry, false);

			// Build mip levels once when an effect first requests a mipmapped filter
			if(entry->image && entry->mipLevelCount == 0 && (sp_effectNearestMip() || sp_filterUsesMipmaps(filter))){
				entry->filter = filter;
				sp_buildCachedMipmaps(entry, sp_effectNearestMip());
			}
			entry->lastUsed = sp_cacheFrame;
			return entry->image ? entry : NULL;
		}
		sp_eraseCachedTexture(&sp_effectTextureCache, raster, entry);
	}

	// Decode the effect raster with the mip levels its filter requests
	entry = sp_newCachedTexture();
	if(!entry)
		return NULL;
	entry->raster = raster;
	entry->width = info.width;
	entry->height = info.height;
	entry->format = info.format;
	entry->filter = filter;
	entry->lastUsed = sp_cacheFrame;
	entry->image = SoftwarePolygons_readTextureImage(raster, &entry->topDown);
	if(entry->image){
		entry->cpuBytes = (size_t)RwImageGetStride(entry->image)*RwImageGetHeight(entry->image);
		sp_buildCachedMipmaps(entry, sp_effectNearestMip());
	}
	if(!SpPtrMap_set(&sp_effectTextureCache, raster, entry)){
		sp_destroyCachedTexture(entry);
		SP_CIT_FREE(entry);
		return NULL;
	}
	return entry->image ? entry : NULL;
}

// Removes every entry unused for more than 120 frames
static void sp_expireCachedTextures(SpPtrMap *map, bool accountForTextureCache)
{
	// A removal can shift a later entry into slot i, so i is examined again after each removal
	for(size_t i = 0; i < map->capacity; ){
		SpCachedTexture *entry = (SpCachedTexture*)map->slots[i].value;
		if(entry && sp_cacheFrame - entry->lastUsed > 120){
			if(accountForTextureCache)
				sp_textureCacheBytes -= entry->cpuBytes;
			sp_eraseCachedTexture(map, map->slots[i].key, entry);
		}else
			i++;
	}
}

void SoftwarePolygons_advanceTextureCaches(void)
{
	// Retire decoded textures after streaming stops using them
	sp_cacheFrame++;
	sp_expireCachedTextures(&sp_textureCache, true);

	// Bound retained texture copies while preserving the most recently used images
	while(sp_textureCacheBytes > sp_textureCacheLimit && sp_textureCache.count > 1){
		size_t oldest = 0;
		const SpCachedTexture *oldestEntry = NULL;
		for(size_t i = 0; i < sp_textureCache.capacity; i++){
			const SpCachedTexture *entry = (const SpCachedTexture*)sp_textureCache.slots[i].value;
			if(entry && (!oldestEntry || entry->lastUsed < oldestEntry->lastUsed)){
				oldest = i;
				oldestEntry = entry;
			}
		}
		sp_textureCacheBytes -= oldestEntry->cpuBytes;
		sp_eraseCachedTexture(&sp_textureCache, sp_textureCache.slots[oldest].key, (SpCachedTexture*)oldestEntry);
	}

	// Retire decoded effect rasters after they stop appearing in the scene
	sp_expireCachedTextures(&sp_effectTextureCache, false);
}

// Frees every entry of one cache and its table
static void sp_releaseCache(SpPtrMap *map)
{
	for(size_t i = 0; i < map->capacity; i++)
		if(map->slots[i].value){
			sp_destroyCachedTexture((SpCachedTexture*)map->slots[i].value);
			SP_CIT_FREE(map->slots[i].value);
		}
	SpPtrMap_free(map);
}

void SoftwarePolygons_releaseTextureCaches(void)
{
	// Release decoded material and effect textures while the RenderWare allocator is active
	sp_releaseCache(&sp_textureCache);
	sp_releaseCache(&sp_effectTextureCache);
	sp_textureCacheBytes = 0;
	sp_cacheFrame = 0;
}

unsigned int SoftwarePolygons_textureCacheCount(void)
{
	return (unsigned int)sp_textureCache.count;
}

#endif
//- rouz edit (Claude)
