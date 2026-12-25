//+ rouz edit (Claude)
// Collision model overrides read from the model_override folder of the game directory.
// Each model_override\<model name>.col is a COL1 ('COLL') file like the game's .col archives. Its
// record named like the file (or else its first record) replaces the collision model of that name
// every time a .col archive is parsed: at the first load of each col store slot, at every later
// stream-in of the slot (FileLoader_LoadCollisionFileBuf) and for COLFILE archives. The folder is
// scanned and the files read once, on first use, and kept in memory. Only models that have a
// collision model in one of the archives are affected.
#define WITHWINDOWS
#include "common.h"
#include "crossplatform.h"
#include "FileMgr.h"
#include "ColOverride.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct ColOverrideEntry
{
	char name[24];		// model name, the file name without .col
	uint8 *record;		// record without its 8-byte header: 24-byte name then the model body
	uint32 size;		// size of record
	bool used;		// already reported as applied
} ColOverrideEntry;

static ColOverrideEntry *ColOverride_entries;
static int ColOverride_numEntries;
static bool ColOverride_scanned;

// Checks that a COL1 model body, read the way FileLoader_LoadCollisionModelP reads it, fits in size bytes
static bool
ColOverride_ValidBody(const uint8 *buf, uint32 size)
{
	static const uint32 elemSize[3] = { 20, 24, 28 };	// spheres, lines, boxes
	uint32 o = 40;
	int16 n;
	int32 numVertices, numTriangles, i, k;

	// Skip the sphere, line and box arrays
	for(i = 0; i < 3; i++){
		if(o + 4 > size)
			return false;
		memcpy(&n, buf + o, 2);
		o += 4;
		if(n > 0)
			o += n * elemSize[i];
	}
	// Skip the vertices, then check that the triangles fit
	if(o + 4 > size)
		return false;
	memcpy(&n, buf + o, 2);
	numVertices = n > 0 ? n : 0;
	o += 4 + numVertices * 12;
	if(o + 4 > size)
		return false;
	memcpy(&n, buf + o, 2);
	numTriangles = n > 0 ? n : 0;
	o += 4;
	if(o + numTriangles * 16 > size)
		return false;
	// Every triangle must use existing vertices
	for(i = 0; i < numTriangles; i++){
		int32 idx[3];
		memcpy(idx, buf + o + i * 16, sizeof(idx));
		for(k = 0; k < 3; k++)
			if(idx[k] < 0 || idx[k] >= numVertices)
				return false;
	}
	return true;
}

// Reads one override file and keeps its record named like the file, or else its first valid record
static void
ColOverride_LoadFile(const char *path, const char *name)
{
	int fd;
	uint32 header[2];
	uint8 *chosen = nil;
	uint32 chosenSize = 0;
	bool chosenByName = false;

	fd = FileMgr_OpenFile(path, "rb");
	if(fd == 0){
		debug("Can't open collision override %s\n", path);
		return;
	}
	// Read the records in turn, keeping the one named like the file or else the first valid one
	while(FileMgr_Read(fd, (char*)header, sizeof(header)) == sizeof(header)){
		uint8 *rec;
		bool byName;

		if(header[0] != 'LLOC'){
			debug("Collision override %s: record type %.4s is not supported, only COL1 (COLL)\n", path, (char*)header);
			break;
		}
		if(header[1] < 24 + 40 + 5*4 || header[1] > (1<<22)){
			debug("Collision override %s: bad record size %u\n", path, header[1]);
			break;
		}
		rec = (uint8*)malloc(header[1]);
		if(rec == nil)
			break;
		if(FileMgr_Read(fd, (char*)rec, header[1]) != header[1]){
			debug("Collision override %s: truncated record\n", path);
			free(rec);
			break;
		}
		if(!ColOverride_ValidBody(rec + 24, header[1] - 24)){
			debug("Collision override %s: record %.24s is malformed, ignored\n", path, (char*)rec);
			free(rec);
			continue;
		}
		byName = strncasecmp((char*)rec, name, 24) == 0;
		if(chosen == nil || byName && !chosenByName){
			free(chosen);
			chosen = rec;
			chosenSize = header[1];
			chosenByName = byName;
		}else
			free(rec);
	}
	FileMgr_CloseFile(fd);

	// Report files that give nothing to use
	if(chosen == nil){
		debug("Collision override %s has no usable COL1 record\n", path);
		return;
	}
	if(!chosenByName)
		debug("Collision override %s: no record named %s, using its first record (%.24s)\n", path, name, (char*)chosen);

	// Append the entry to the override table
	ColOverrideEntry *entries = (ColOverrideEntry*)realloc(ColOverride_entries, (ColOverride_numEntries + 1) * sizeof(ColOverrideEntry));
	if(entries == nil){
		free(chosen);
		return;
	}
	ColOverride_entries = entries;
	ColOverrideEntry *e = &ColOverride_entries[ColOverride_numEntries++];
	memset(e, 0, sizeof(*e));
	strncpy(e->name, name, sizeof(e->name) - 1);
	e->record = chosen;
	e->size = chosenSize;
	debug("Loaded collision override %s (%u bytes)\n", path, chosenSize);
}

// Reads every model_override\*.col file once
static void
ColOverride_Scan(void)
{
	char pattern[MAX_PATH], path[MAX_PATH], name[32];
	WIN32_FIND_DATA findData;
	HANDLE handle;

	ColOverride_scanned = true;
	snprintf(pattern, sizeof(pattern), "%smodel_override\\*.col", FileMgr_GetRootDirName());
	handle = FindFirstFile(pattern, &findData);
	if(handle == INVALID_HANDLE_VALUE)
		return;
	// Load each file of the folder
	do{
		size_t len = strlen(findData.cFileName);
#ifdef _WIN32
		if(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
			continue;
#endif
		// Only exact .col names whose model name fits a collision record name
		if(len < 5 || len - 4 >= 24 || strcasecmp(findData.cFileName + len - 4, ".col") != 0)
			continue;
		memcpy(name, findData.cFileName, len - 4);
		name[len - 4] = '\0';
		snprintf(path, sizeof(path), "%smodel_override\\%s", FileMgr_GetRootDirName(), findData.cFileName);
		ColOverride_LoadFile(path, name);
	}while(FindNextFile(handle, &findData));
	FindClose(handle);
}

// Returns the override body (what follows the 24-byte name) for a collision model name, or nil
const uint8*
ColOverride_Find(const char *modelname)
{
	int i;

	if(!ColOverride_scanned)
		ColOverride_Scan();
	// Look the model up, reporting its first use
	for(i = 0; i < ColOverride_numEntries; i++){
		ColOverrideEntry *e = &ColOverride_entries[i];
		if(strncasecmp(e->name, modelname, 24) == 0){
			if(!e->used){
				e->used = true;
				debug("Using collision override for %s\n", e->name);
			}
			return e->record + 24;
		}
	}
	return nil;
}
//- rouz edit (Claude)
