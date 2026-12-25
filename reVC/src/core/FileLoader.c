//+ rouz edit (Claude): converted from FileLoader.cpp to C
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#include "common.h"
#include "CollisionVector_native.h" // rouz edit (ChatGPT)
#include "ModelRegistry.h" // rouz edit (ChatGPT)
#include "ColSphere_native.h"
#include "main.h"

#include "General.h"
#include "Quaternion.h"
#include "ModelInfo.h"
#include "SimpleModelPolicy.h" // rouz edit (ChatGPT)
#include "Camera.h" // rouz edit (ChatGPT)
#include "Renderer.h" // rouz edit (ChatGPT)
#include "TimeModel_backend.h" // rouz edit (ChatGPT)
#include "ModelIndices.h"
#include "TempColModels.h"
#include "VisibilityPlugins.h"
#include "FileMgr.h"
#include "HandlingMgr.h"
#include "CarCtrl.h"
#include "PedType.h"
#include "AnimManager.h"
#include "Game.h"
#include "RwHelper.h"
#include "NodeName.h"
#include "TxdStore.h"
#include "PathFind.h"
#include "ObjectData.h"
#include "DummyObject.h"
#include "World.h"
#include "Zones.h"
#include "ZoneCull.h"
#include "CdStream.h"
#include "FileLoader.h"
#include "MemoryHeap.h"
#include "Streaming.h"
#include "ColStore.h"
#include "ColOverride.h" // rouz edit (Claude)
#include "Occlusion.h"
#include "Pools.h" // rouz edit (ChatGPT)
//+ rouz edit (Claude)
#include "SimpleModelInfo.h"
#include "TimeModelInfo.h"
#include "WeaponModelInfo.h"
#include "ClumpModelInfo.h"
#include "PedModelInfo.h"
#include "VehicleModelInfo.h"
#include "ModelIndexData.h"
#include "Entity.h"
#include "EntityLayout.h"
#include "Matrix.h"
#include "Rect.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#define MIDATA(mi) ((CBaseModelInfoData*)(mi))
#define SIMPLE(mi) (&((SimpleModelInfoC*)(mi))->simple)

// Sets a model's collision model and whether it owns it, as CBaseModelInfo::SetColModel
static void
SetColModel(void *mi, CColModel *col, bool owns)
{
	MIDATA(mi)->m_colModel = col;
	MIDATA(mi)->m_bOwnsColModel = owns;
}

// Sets a model's name, as CBaseModelInfo::SetModelName
static void
SetModelName(void *mi, const char *name)
{
	strncpy(MIDATA(mi)->m_name, name, MAX_MODEL_NAME);
}

// Whether the model is a simple model, as CBaseModelInfo::IsSimple
static bool
IsSimpleModel(void *mi)
{
	int type = MIDATA(mi)->m_type;
	return type == MITYPE_SIMPLE || type == MITYPE_TIME || type == MITYPE_WEAPON;
}

// Whether the model is a building, as CBaseModelInfo::IsBuilding
static bool
IsBuildingModel(void *mi)
{
	int type = MIDATA(mi)->m_type;
	return type == MITYPE_SIMPLE || type == MITYPE_TIME;
}

// Whether the model is a clump, as CBaseModelInfo::IsClump
static bool
IsClumpModel(void *mi)
{
	int type = MIDATA(mi)->m_type;
	return type == MITYPE_CLUMP || type == MITYPE_PED || type == MITYPE_VEHICLE;
}

// Places an entity with the transform of a RenderWare matrix, as GetMatrix() = CMatrix(xform)
static void
SetEntityMatrixFromRw(CEntity *entity, RwMatrix *xform)
{
	CMatrix tmp;
	tmp.m_attachment = nil;
	tmp.m_hasRwMatrix = false;
	Matrix_Attach(&tmp, xform, false);
	Matrix_Assign(MAT(entity), &tmp);
	Matrix_Destruct(&tmp);
}
//- rouz edit (Claude)

char FileLoader_ms_line[256];

const char*
GetFilename(const char *filename)
{
	char *s = strrchr((char*)filename, '\\');
	return s ? s+1 : filename;
}

void
LoadingScreenLoadingFile(const char *filename)
{
	sprintf(gString, "Loading %s", GetFilename(filename));
	LoadingScreen("Loading the Game", gString, nil);
}

void
FileLoader_LoadLevel(const char *filename)
{
	int fd;
	RwTexDictionary *savedTxd;
	bool objectsLoaded;
	char *line;
	char txdname[64];

	savedTxd = RwTexDictionaryGetCurrent();
	objectsLoaded = false;
	if(savedTxd == nil){
		savedTxd = RwTexDictionaryCreate();
		RwTexDictionarySetCurrent(savedTxd);
	}
	fd = FileMgr_OpenFile(filename, "r");
	assert(fd > 0);

	for(line = FileLoader_LoadLine(fd); line; line = FileLoader_LoadLine(fd)){
		if(*line == '#')
			continue;

		if(strncmp(line, "EXIT", 4) == 0)
			break;

		if(strncmp(line, "IMAGEPATH", 9) == 0){
			RwImageSetPath(line + 10);
		}else if(strncmp(line, "TEXDICTION", 10) == 0){
			PUSH_MEMID(MEMID_TEXTURES);
			strcpy(txdname, line+11);
			LoadingScreenLoadingFile(txdname);
			RwTexDictionary *txd = FileLoader_LoadTexDictionary(txdname);
			FileLoader_AddTexDictionaries(savedTxd, txd);
			RwTexDictionaryDestroy(txd);
			POP_MEMID();
		}else if(strncmp(line, "COLFILE", 7) == 0){
			LoadingScreenLoadingFile(line+10);
			FileLoader_LoadCollisionFileName(line+10, 0); // rouz edit (Claude)
		}else if(strncmp(line, "MODELFILE", 9) == 0){
			LoadingScreenLoadingFile(line + 10);
			FileLoader_LoadModelFile(line + 10);
		}else if(strncmp(line, "HIERFILE", 8) == 0){
			LoadingScreenLoadingFile(line + 9);
			FileLoader_LoadClumpFileName(line + 9); // rouz edit (Claude)
		}else if(strncmp(line, "IDE", 3) == 0){
			LoadingScreenLoadingFile(line + 4);
			FileLoader_LoadObjectTypes(line + 4);
		}else if(strncmp(line, "IPL", 3) == 0){
			if(!objectsLoaded){
				LoadingScreenLoadingFile("Collision");
				PUSH_MEMID(MEMID_WORLD);
				ObjectData_Initialise("DATA\\OBJECT.DAT"); // rouz edit (Claude)
				Streaming_Init();
				POP_MEMID();
				PUSH_MEMID(MEMID_COLLISION);
				ColStore_LoadAllCollision();
				POP_MEMID();
				for(int i = 0; i < MODELINFOSIZE; i++)
					if(ModelRegistry_Get(i)) // rouz edit (Claude)
						ModelInfo_ConvertAnimFileIndex(ModelRegistry_Get(i)); // rouz edit (Claude)
				objectsLoaded = true;
			}
			PUSH_MEMID(MEMID_WORLD);
			LoadingScreenLoadingFile(line + 4);
			FileLoader_LoadScene(line + 4);
			POP_MEMID();
		}else if(strncmp(line, "SPLASH", 6) == 0){
#ifndef DISABLE_LOADING_SCREEN
			LoadSplash(GetRandomSplashScreen());
#endif
#ifndef GTA_PS2
		}else if(strncmp(line, "CDIMAGE", 7) == 0){
			CdStreamAddImage(line + 8);
#endif
		}
	}

	FileMgr_CloseFile(fd);
	RwTexDictionarySetCurrent(savedTxd);

	int i;
	for(i = 1; i < COLSTORESIZE; i++)
		if(ColStore_GetSlot(i))
			Rect_Grow(ColStore_GetBoundingBoxP(i), 120.0f); // rouz edit (Claude)
	World_RepositionCertainDynamicObjects();
	ColStore_RemoveAllCollision();
}

char*
FileLoader_LoadLine(int fd)
{
	int i;
	char *line;

	if(FileMgr_ReadLine(fd, FileLoader_ms_line, 256) == false)
		return nil;
	for(i = 0; FileLoader_ms_line[i] != '\0'; i++)
		if(FileLoader_ms_line[i] < ' ' || FileLoader_ms_line[i] == ',')
			FileLoader_ms_line[i] = ' ';
	for(line = FileLoader_ms_line; *line <= ' ' && *line != '\0'; line++);
	return line;
}

RwTexDictionary*
FileLoader_LoadTexDictionary(const char *filename)
{
	RwTexDictionary *txd;
	RwStream *stream;

	txd = nil;
	stream = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, filename);
	debug("Loading texture dictionary file %s\n", filename);
	if(stream){
		if(RwStreamFindChunk(stream, rwID_TEXDICTIONARY, nil, nil))
			// Use the complete C texture reader with the original live SDK arguments
			txd = ((RwTexDictionary*)TexRead_ReadDictionary(stream));
		RwStreamClose(stream, nil);
	}
	if(txd == nil)
		txd = RwTexDictionaryCreate();
	return txd;
}

typedef struct ColHeader
{
	uint32 ident;
	uint32 size;
} ColHeader; // rouz edit (Claude)

void
FileLoader_LoadCollisionFileName(const char *filename, uint8 colSlot) // rouz edit (Claude)
{
	int fd;
	char modelname[24];
	void *mi; // rouz edit (Claude)
	ColHeader header;

	PUSH_MEMID(MEMID_COLLISION);

	debug("Loading collision file %s\n", filename);
	fd = FileMgr_OpenFile(filename, "rb");
	assert(fd > 0);

	while(FileMgr_Read(fd, (char*)&header, sizeof(header))){
		assert(header.ident == 'LLOC');
		FileMgr_Read(fd, (char*)work_buff, header.size);
		memcpy(modelname, work_buff, 24);

		mi = ModelRegistry_Find(modelname, 0, MODELINFOSIZE-1, nil); // rouz edit (ChatGPT)
		if(mi){
			if(MIDATA(mi)->m_colModel && MIDATA(mi)->m_bOwnsColModel){ // rouz edit (Claude)
				FileLoader_LoadCollisionModelP(work_buff+24, MIDATA(mi)->m_colModel, modelname); // rouz edit (Claude)
			}else{
//+ rouz edit (ChatGPT)
				// Construct the collision model in pool storage without invoking C++ new.
				//+ rouz edit (ChatGPT)
				// Access raw storage through the C store or pool API
				CColModel *model = ((CColModel*)CPool_New(Pools_GetColModelPool()));
				//- rouz edit (ChatGPT)
				assert(model);
				// Invoke the complete C collision owner at the original native lifetime or operation boundary
				ColModel_Init(model);
//- rouz edit (ChatGPT)
				model->level = colSlot;
				FileLoader_LoadCollisionModelP(work_buff+24, model, modelname); // rouz edit (Claude)
				SetColModel(mi, model, true); // rouz edit (Claude)
			}
		}else{
			debug("colmodel %s can't find a modelinfo\n", modelname);
		}
	}

	FileMgr_CloseFile(fd);

	POP_MEMID();
}


bool
FileLoader_LoadCollisionFileFirstTime(uint8 *buffer, uint32 size, uint8 colSlot)
{
	uint32 modelsize;
	char modelname[24];
	void *mi; // rouz edit (Claude)
	ColHeader *header;
	int modelIndex;

	while(size > 8){
		header = (ColHeader*)buffer;
		modelsize = header->size;
		if(header->ident != 'LLOC')
			return size-8 < CDSTREAM_SECTOR_SIZE;
		memcpy(modelname, buffer+8, 24);
		memcpy(work_buff, buffer+32, modelsize-24);
		size -= 32 + (modelsize-24);
		buffer += 32 + (modelsize-24);
		if(modelsize > 15*1024)
			debug("colmodel %s is huge, size %d\n", modelname, modelsize);

		mi = ModelRegistry_Find(modelname, 0, MODELINFOSIZE-1, &modelIndex); // rouz edit (ChatGPT)
		if(mi){
			ColStore_IncludeModelIndex(colSlot, modelIndex);
//+ rouz edit (ChatGPT)
			// Construct the collision model in pool storage without invoking C++ new.
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			CColModel *model = ((CColModel*)CPool_New(Pools_GetColModelPool()));
			//- rouz edit (ChatGPT)
			assert(model);
			// Invoke the complete C collision owner at the original native lifetime or operation boundary
			ColModel_Init(model);
//- rouz edit (ChatGPT)
			model->level = colSlot;
			FileLoader_LoadCollisionModelP(work_buff, model, modelname); // rouz edit (Claude)
			SetColModel(mi, model, true); // rouz edit (Claude)
		}else{
			debug("colmodel %s can't find a modelinfo\n", modelname);
		}
	}
	return true;
}

bool
FileLoader_LoadCollisionFileBuf(uint8 *buffer, uint32 size, uint8 colSlot) // rouz edit (Claude)
{
	uint32 modelsize;
	char modelname[24];
	void *mi; // rouz edit (Claude)
	ColHeader *header;

	while(size > 8){
		header = (ColHeader*)buffer;
		modelsize = header->size;
		if(header->ident != 'LLOC')
			return size-8 < CDSTREAM_SECTOR_SIZE;
		memcpy(modelname, buffer+8, 24);
		memcpy(work_buff, buffer+32, modelsize-24);
		size -= 32 + (modelsize-24);
		buffer += 32 + (modelsize-24);
		if(modelsize > 15*1024)
			debug("colmodel %s is huge, size %d\n", modelname, modelsize);

		mi = ModelRegistry_Find(modelname, ColStore_GetSlot(colSlot)->minIndex, ColStore_GetSlot(colSlot)->maxIndex, nil); // rouz edit (ChatGPT)
		if(mi){
			if(MIDATA(mi)->m_colModel){ // rouz edit (Claude)
				FileLoader_LoadCollisionModelP(work_buff, MIDATA(mi)->m_colModel, modelname); // rouz edit (Claude)
			}else{
//+ rouz edit (ChatGPT)
				// Construct the collision model in pool storage without invoking C++ new.
				//+ rouz edit (ChatGPT)
				// Access raw storage through the C store or pool API
				CColModel *model = ((CColModel*)CPool_New(Pools_GetColModelPool()));
				//- rouz edit (ChatGPT)
				assert(model);
				// Invoke the complete C collision owner at the original native lifetime or operation boundary
				ColModel_Init(model);
//- rouz edit (ChatGPT)
				model->level = colSlot;
				FileLoader_LoadCollisionModelP(work_buff, model, modelname); // rouz edit (Claude)
				SetColModel(mi, model, true); // rouz edit (Claude)
			}
		}else{
			debug("colmodel %s can't find a modelinfo\n", modelname);
		}
	}
	return true;
}

void
FileLoader_LoadCollisionModelP(uint8 *buf, CColModel *pModel, char *modelname) // rouz edit (Claude)
{
	int i;
	CColModel *const model_ = pModel; // rouz edit (Claude)

	//+ rouz edit (Claude)
	// Read the replacement from the model_override folder instead when there is one
	const uint8 *overrideBuf = ColOverride_Find(modelname);
	if(overrideBuf)
		buf = (uint8*)overrideBuf;
	//- rouz edit (Claude)

	model_->boundingSphere.radius = *(float*)(buf);
	model_->boundingSphere.center.x = *(float*)(buf+4);
	model_->boundingSphere.center.y = *(float*)(buf+8);
	model_->boundingSphere.center.z = *(float*)(buf+12);
	model_->boundingBox.min.x = *(float*)(buf+16);
	model_->boundingBox.min.y = *(float*)(buf+20);
	model_->boundingBox.min.z = *(float*)(buf+24);
	model_->boundingBox.max.x = *(float*)(buf+28);
	model_->boundingBox.max.y = *(float*)(buf+32);
	model_->boundingBox.max.z = *(float*)(buf+36);
	model_->numSpheres = *(int16*)(buf+40);
	buf += 44;
	if(model_->numSpheres > 0){
		model_->spheres = (CColSphere*)RwMalloc(model_->numSpheres*sizeof(CColSphere));
		REGISTER_MEMPTR(&model_->spheres);
		for(i = 0; i < model_->numSpheres; i++){
			{
			    // Keep the native center expression alive at the former member-call boundary
			    const CVector *sphereCenter0=(CVector*)(buf+4); // rouz edit (Claude)
			    ColSphere_Set(&model_->spheres[i],*(float*)buf,COLLISION_POINT_REF(*sphereCenter0),buf[16],buf[17]);
			}
			buf += 20;
		}
	}else
		model_->spheres = nil;

	model_->numLines = *(int16*)buf;
	buf += 4;
	if(model_->numLines > 0){
		//model_->lines = (CColLine*)RwMalloc(model_->numLines*sizeof(CColLine));
		REGISTER_MEMPTR(&model_->lines);
		for(i = 0; i < model_->numLines; i++){
			//model_->lines[i].Set(*(CVector*)buf, *(CVector*)(buf+12));
			buf += 24;
		}
	}else
		model_->lines = nil;
	model_->numLines = 0;
	model_->lines = nil;

	model_->numBoxes = *(int16*)buf;
	buf += 4;
	if(model_->numBoxes > 0){
		model_->boxes = (CColBox*)RwMalloc(model_->numBoxes*sizeof(CColBox));
		REGISTER_MEMPTR(&model_->boxes);
		for(i = 0; i < model_->numBoxes; i++){
			{
			    // Keep native bound expressions alive through the ordered C update
			    const CVector *boxMinimum0=(CVector*)buf; // rouz edit (Claude)
			    const CVector *boxMaximum0=(CVector*)(buf+12); // rouz edit (Claude)
			    ColBox_Set(&model_->boxes[i],COLLISION_POINT_REF(*boxMinimum0),COLLISION_POINT_REF(*boxMaximum0),buf[24],buf[25]);
			}
			buf += 28;
		}
	}else
		model_->boxes = nil;

	int32 numVertices = *(int16*)buf;
	buf += 4;
	if(numVertices > 0){
		model_->vertices = (CompressedVector*)RwMalloc(numVertices*sizeof(CompressedVector));
		REGISTER_MEMPTR(&model_->vertices);
		for(i = 0; i < numVertices; i++){
			CompressedVector_Set(&model_->vertices[i],*(float*)buf, *(float*)(buf+4), *(float*)(buf+8));
#if 0
			if(General_AnyAbsAtLeast3(*(float*)buf, *(float*)(buf+4), *(float*)(buf+8), 256.0f))
				printf("%s:Collision volume too big\n", modelname);
#endif
			buf += 12;
		}
	}else
		model_->vertices = nil;

	model_->numTriangles = *(int16*)buf;
	buf += 4;
	if(model_->numTriangles > 0){
		model_->triangles = (CColTriangle*)RwMalloc(model_->numTriangles*sizeof(CColTriangle));
		REGISTER_MEMPTR(&model_->triangles);
		for(i = 0; i < model_->numTriangles; i++){
			ColTriangle_Set(&model_->triangles[i],*(int32*)buf, *(int32*)(buf+4), *(int32*)(buf+8), buf[12]);
			buf += 16;
		}
	}else
		model_->triangles = nil;
}

static void
GetNameAndLOD(char *nodename, char *name, int *n)
{
	char *underscore = nil;
	for(char *s = nodename; *s != '\0'; s++){
		if(s[0] == '_' && (s[1] == 'l' || s[1] == 'L') && isdigit(s[2]))
			underscore = s;
	}
	if(underscore){
		strncpy(name, nodename, underscore - nodename);
		name[underscore - nodename] = '\0';
		*n = atoi(underscore + 2);
	}else{
		strncpy(name, nodename, 24);
		*n = 0;
	}
}

RpAtomic*
FileLoader_FindRelatedModelInfoCB(RpAtomic *atomic, void *data)
{
	void *mi; // rouz edit (Claude)
	char *nodename, name[24];
	int n;
	RpClump *clump = (RpClump*)data;

	nodename = GetFrameNodeName(RpAtomicGetFrame(atomic));
	GetNameAndLOD(nodename, name, &n);
	mi = ModelRegistry_Find(name, 0, MODELINFOSIZE-1, nil); // rouz edit (Claude)
	if(mi){
		assert(IsSimpleModel(mi)); // rouz edit (Claude)
		VisibilityPlugins_SetAtomicRenderCallback(atomic, nil);
		ModelInfo_SetAtomic(mi, n, atomic); // rouz edit (Claude)
		RpClumpRemoveAtomic(clump, atomic);
		RpAtomicSetFrame(atomic, RwFrameCreate());
		VisibilityPlugins_SetAtomicModelInfo(atomic, mi);
	}else{
		debug("Can't find Atomic %s\n", name);
	}

	return atomic;
}

#ifdef LIBRW
void
InitClump(RpClump *clump)
{
	RpClumpForAllAtomics(clump, ConvertPlatformAtomic, nil);
}
#else
#define InitClump(clump)
#endif

void
FileLoader_LoadModelFile(const char *filename)
{
	RwStream *stream;
	RpClump *clump;

	debug("Loading model file %s\n", filename);
	stream = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, filename);
	if(RwStreamFindChunk(stream, rwID_CLUMP, nil, nil)){
		clump = RpClumpStreamRead(stream);
		if(clump){
			InitClump(clump);
			RpClumpForAllAtomics(clump, FileLoader_FindRelatedModelInfoCB, clump);
			RpClumpDestroy(clump);
		}
	}
	RwStreamClose(stream, nil);
}

void
FileLoader_LoadClumpFileName(const char *filename) // rouz edit (Claude)
{
	RwStream *stream;
	RpClump *clump;
	char *nodename, name[24];
	int n;
	void *mi; // rouz edit (Claude)

	debug("Loading model file %s\n", filename);
	stream = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, filename);
	while(RwStreamFindChunk(stream, rwID_CLUMP, nil, nil)){
		clump = RpClumpStreamRead(stream);
		if(clump){
			nodename = GetFrameNodeName(RpClumpGetFrame(clump));
			GetNameAndLOD(nodename, name, &n);
			mi = ModelRegistry_Find(name, 0, MODELINFOSIZE-1, nil); // rouz edit (Claude)
			if(mi){
				InitClump(clump);
				assert(IsClumpModel(mi)); // rouz edit (Claude)
				ModelInfo_SetClump(mi, clump); // rouz edit (Claude)
			}else
				RpClumpDestroy(clump);
		}
	}
	RwStreamClose(stream, nil);
}

bool
FileLoader_LoadClumpFileStream(RwStream *stream, uint32 id) // rouz edit (Claude)
{
	RpClump *clump;
	void *mi; // rouz edit (Claude)

	if(!RwStreamFindChunk(stream, rwID_CLUMP, nil, nil))
		return false;
	clump = RpClumpStreamRead(stream);
	if(clump == nil)
		return false;
	InitClump(clump);
	mi = ModelRegistry_Get(id); // rouz edit (Claude)
	ModelInfo_SetClump(mi, clump); // rouz edit (Claude)
	return true;
}

bool
FileLoader_StartLoadClumpFile(RwStream *stream, uint32 id)
{
	if(RwStreamFindChunk(stream, rwID_CLUMP, nil, nil)){
		printf("Start loading %s\n", MIDATA(ModelRegistry_Get(id))->m_name); // rouz edit (ChatGPT)
		// Use the complete C clump reader with the original live stream state
		return ClumpRead_Start(stream);
	}else{
		printf("FAILED\n");
		return false;
	}
}

bool
FileLoader_FinishLoadClumpFile(RwStream *stream, uint32 id)
{
	RpClump *clump;
	void *mi; // rouz edit (Claude)

	printf("Finish loading %s\n", MIDATA(ModelRegistry_Get(id))->m_name); // rouz edit (ChatGPT)
	// Use the complete C clump reader with the original live stream state
	clump = ((RpClump*)ClumpRead_Finish(stream));

	if(clump){
		InitClump(clump);
		mi = ModelRegistry_Get(id); // rouz edit (Claude)
		ModelInfo_SetClump(mi, clump); // rouz edit (Claude)
		return true;
	}else{
		printf("FAILED\n");
		return false;
	}
}

void *gpRelatedModelInfo; // rouz edit (Claude)

bool
FileLoader_LoadAtomicFile(RwStream *stream, uint32 id)
{
	RpClump *clump;

	if(RwStreamFindChunk(stream, rwID_CLUMP, nil, nil)){
		clump = RpClumpStreamRead(stream);
		if(clump == nil)
			return false;
		InitClump(clump);
		gpRelatedModelInfo = ModelRegistry_Get(id); // rouz edit (Claude)
		RpClumpForAllAtomics(clump, FileLoader_SetRelatedModelInfoCB, clump);
		RpClumpDestroy(clump);
	}
	return true;
}

RpAtomic*
FileLoader_SetRelatedModelInfoCB(RpAtomic *atomic, void *data)
{
	char *nodename, name[24];
	int n;
	RpClump *clump = (RpClump*)data;

	nodename = GetFrameNodeName(RpAtomicGetFrame(atomic));
	GetNameAndLOD(nodename, name, &n);
	VisibilityPlugins_SetAtomicRenderCallback(atomic, nil);
	ModelInfo_SetAtomic(gpRelatedModelInfo, n, atomic); // rouz edit (Claude)
	RpClumpRemoveAtomic(clump, atomic);
	RpAtomicSetFrame(atomic, RwFrameCreate());
	VisibilityPlugins_SetAtomicModelInfo(atomic, gpRelatedModelInfo);
	return atomic;
}

RpClump*
FileLoader_LoadAtomicFile2Return(const char *filename)
{
	RwStream *stream;
	RpClump *clump;

	clump = nil;
	debug("Loading model file %s\n", filename);
	stream = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, filename);
	if(RwStreamFindChunk(stream, rwID_CLUMP, nil, nil))
		clump = RpClumpStreamRead(stream);
	if(clump)
		InitClump(clump);
	RwStreamClose(stream, nil);
	return clump;
}

static RwTexture*
MoveTexturesCB(RwTexture *texture, void *pData)
{
	RwTexDictionaryAddTexture((RwTexDictionary*)pData, texture);
	return texture;
}

void
FileLoader_AddTexDictionaries(RwTexDictionary *dst, RwTexDictionary *src)
{
	RwTexDictionaryForAllTextures(src, MoveTexturesCB, dst);
}

#define isLine3(l, a, b, c) ((l[0] == a) && (l[1] == b) && (l[2] == c))
#define isLine4(l, a, b, c, d) ((l[0] == a) && (l[1] == b) && (l[2] == c) && (l[3] == d))

void
FileLoader_LoadObjectTypes(const char *filename)
{
	enum {
		NONE,
		OBJS,
		MLO,	// unused but enum still has it
		TOBJ,
		WEAP,
		HIER,
		CARS,
		PEDS,
		PATH,
		TWODFX
	};
	char *line;
	int fd;
	int section;
	int pathIndex;
	int id, pathType;
	int minID, maxID;

	section = NONE;
	minID = INT32_MAX;
	maxID = -1;
	pathIndex = -1;
	debug("Loading object types from %s...\n", filename);

	fd = FileMgr_OpenFile(filename, "rb");
	assert(fd > 0);
	for(line = FileLoader_LoadLine(fd); line; line = FileLoader_LoadLine(fd)){
		if(*line == '\0' || *line == '#')
			continue;

		if(section == NONE){
			if(isLine4(line, 'o','b','j','s')) section = OBJS;
			else if(isLine4(line, 't','o','b','j')) section = TOBJ;
			else if(isLine4(line, 'w','e','a','p')) section = WEAP;
			else if(isLine4(line, 'h','i','e','r')) section = HIER;
			else if(isLine4(line, 'c','a','r','s')) section = CARS;
			else if(isLine4(line, 'p','e','d','s')) section = PEDS;
			else if(isLine4(line, 'p','a','t','h')) section = PATH;
			else if(isLine4(line, '2','d','f','x')) section = TWODFX;
		}else if(isLine3(line, 'e','n','d')){
			section = NONE;
		}else switch(section){
		case OBJS:
			id = FileLoader_LoadObject(line);
			if(id > maxID) maxID = id;
			if(id < minID) minID = id;
			break;
		case TOBJ:
			id = FileLoader_LoadTimeObject(line);
			if(id > maxID) maxID = id;
			if(id < minID) minID = id;
			break;
		case WEAP:
			FileLoader_LoadWeaponObject(line);
			break;
		case HIER:
			FileLoader_LoadClumpObject(line);
			break;
		case CARS:
			FileLoader_LoadVehicleObject(line);
			break;
		case PEDS:
			FileLoader_LoadPedObject(line);
			break;
		case PATH:
			if(pathIndex == -1){
				id = FileLoader_LoadPathHeaderP(line, &pathType);
				pathIndex = 0;
			}else{
				if(pathType == 0)
					FileLoader_LoadPedPathNode(line, id, pathIndex);
				else if (pathType == 1)
					FileLoader_LoadCarPathNode(line, id, pathIndex, false);
				else if (pathType == 2)
					FileLoader_LoadCarPathNode(line, id, pathIndex, true);
				pathIndex++;
				if(pathIndex == 12)
					pathIndex = -1;
			}
			break;
		case TWODFX:
			Effect2d_Load(line); // rouz edit (ChatGPT)
			break;
		}
	}
	FileMgr_CloseFile(fd);

	for(id = minID; id <= maxID; id++){
		void *mi = ModelRegistry_Get(id); // rouz edit (Claude)
		if(mi && IsBuildingModel(mi)) // rouz edit (Claude)
			SimpleModel_SetupBigBuilding(mi, SIMPLE(mi)->m_lodDistances[0], LOD_DISTANCE, minID, maxID); // rouz edit (Claude)
	}
}

void
SetModelInfoFlags(void *model, uint32 flags) // rouz edit (Claude)
{
	CSimpleModelInfoData *mi = SIMPLE(model); // rouz edit (Claude)
	mi->m_wetRoadReflection =	!!(flags & 1);
	mi->m_noFade =	!!(flags & 2);
	mi->m_drawLast =	!!(flags & (4|8));
	mi->m_additive =	!!(flags & 8);
	mi->m_isSubway =	!!(flags & 0x10);
	mi->m_ignoreLight =	!!(flags & 0x20);
	mi->m_noZwrite =	!!(flags & 0x40);
	mi->m_noShadows =	!!(flags & 0x80);
	mi->m_ignoreDrawDist =	!!(flags & 0x100);
	mi->m_isCodeGlass =	!!(flags & 0x200);
	mi->m_isArtistGlass =	!!(flags & 0x400);
}

int
FileLoader_LoadObject(const char *line)
{
	int id, numObjs;
	char model[24], txd[24];
	float dist[3];
	uint32 flags;
	int damaged;
	void *mi; // rouz edit (Claude)

	if(sscanf(line, "%d %s %s %d", &id, model, txd, &numObjs) != 4)
		return 0;	// game returns return value

	switch(numObjs){
	case 1:
		sscanf(line, "%d %s %s %d %f %d",
			&id, model, txd, &numObjs, &dist[0], &flags);
		damaged = 0;
		break;
	case 2:
		sscanf(line, "%d %s %s %d %f %f %d",
			&id, model, txd, &numObjs, &dist[0], &dist[1], &flags);
		damaged = dist[0] < dist[1] ?	// Are distances increasing?
			0 :	// Yes, no damage model
			1;	// No, 1 is damaged
		break;
	case 3:
		sscanf(line, "%d %s %s %d %f %f %f %d",
			&id, model, txd, &numObjs, &dist[0], &dist[1], &dist[2], &flags);
		damaged = dist[0] < dist[1] ?	// Are distances increasing?
				(dist[1] < dist[2] ? 0 : 2) :	// Yes, only 2 can still be a damage model
			1;	// No, 1 and 2 are damaged
		break;
	}

	mi = ModelRegistry_AddSimple(id); // rouz edit (Claude)
	SetModelName(mi, model); // rouz edit (Claude)
	SIMPLE(mi)->m_numAtomics = numObjs; // rouz edit (Claude)
	SimpleModel_SetDistances(SIMPLE(mi)->m_lodDistances, dist, rouz.lod_dist_scale); // rouz edit (Claude)
	SetModelInfoFlags(mi, flags);
	SIMPLE(mi)->m_firstDamaged = damaged; // rouz edit (Claude)
	BaseModelInfo_SetTexDictionary(MIDATA(mi), txd); // rouz edit (Claude)
	MatchModelString(model, id);

	return id;
}

int
FileLoader_LoadTimeObject(const char *line)
{
	int id, numObjs;
	char model[24], txd[24];
	float dist[3];
	uint32 flags;
	int timeOn, timeOff;
	int damaged;
	TimeModelInfoC *mi, *other; // rouz edit (Claude)

	if(sscanf(line, "%d %s %s %d", &id, model, txd, &numObjs) != 4)
		return 0;	// game returns return value

	switch(numObjs){
	case 1:
		sscanf(line, "%d %s %s %d %f %d %d %d",
			&id, model, txd, &numObjs, &dist[0], &flags, &timeOn, &timeOff);
		damaged = 0;
		break;
	case 2:
		sscanf(line, "%d %s %s %d %f %f %d %d %d",
			&id, model, txd, &numObjs, &dist[0], &dist[1], &flags, &timeOn, &timeOff);
		damaged = dist[0] < dist[1] ?	// Are distances increasing?
			0 :	// Yes, no damage model
			1;	// No, 1 is damaged
		break;
	case 3:
		sscanf(line, "%d %s %s %d %f %f %f %d %d %d",
			&id, model, txd, &numObjs, &dist[0], &dist[1], &dist[2], &flags, &timeOn, &timeOff);
		damaged = dist[0] < dist[1] ?	// Are distances increasing?
				(dist[1] < dist[2] ? 0 : 2) :	// Yes, only 2 can still be a damage model
			1;	// No, 1 and 2 are damaged
		break;
	}

	mi = (TimeModelInfoC*)ModelRegistry_AddTime(id); // rouz edit (Claude)
	SetModelName(mi, model); // rouz edit (Claude)
	SIMPLE(mi)->m_numAtomics = numObjs; // rouz edit (Claude)
	SimpleModel_SetDistances(SIMPLE(mi)->m_lodDistances, dist, rouz.lod_dist_scale); // rouz edit (Claude)
	SetModelInfoFlags(mi, flags);
	SIMPLE(mi)->m_firstDamaged = damaged; // rouz edit (Claude)
	// Set the original time interval on the model
	mi->m_timeData.timeOn = timeOn; // rouz edit (ChatGPT)
	mi->m_timeData.timeOff = timeOff; // rouz edit (ChatGPT)
	BaseModelInfo_SetTexDictionary(MIDATA(mi), txd); // rouz edit (Claude)
	other = (TimeModelInfoC*)TimeModel_LinkOther(mi, MAX_MODEL_NAME); // rouz edit (Claude)
	if(other)
		other->m_timeData.otherTimeModelID = id; // rouz edit (ChatGPT)
	MatchModelString(model, id);

	return id;
}

int
FileLoader_LoadWeaponObject(const char *line)
{
	int id, numObjs;
	char model[24], txd[24], animFile[16];
	float dist;
	WeaponModelInfoC *mi; // rouz edit (Claude)

	sscanf(line, "%d %s %s %s %d %f", &id, model, txd, animFile, &numObjs, &dist);

	mi = (WeaponModelInfoC*)ModelRegistry_AddWeapon(id); // rouz edit (Claude)
	SetModelName(mi, model); // rouz edit (Claude)
	SIMPLE(mi)->m_numAtomics = 1; // rouz edit (Claude)
	SIMPLE(mi)->m_lodDistances[0] = dist; // rouz edit (Claude)
	BaseModelInfo_SetTexDictionary(MIDATA(mi), txd); // rouz edit (Claude)
	ModelInfo_SetAnimFile(mi, animFile); // rouz edit (Claude)
	SetColModel(mi, &TempColModels_ms_colModelWeapon, false); // rouz edit (Claude)
	MatchModelString(model, id);
	return id;
}

void
FileLoader_LoadClumpObject(const char *line)
{
	int id;
	char model[24], txd[24];
	void *mi; // rouz edit (Claude)

	if(sscanf(line, "%d %s %s", &id, model, txd) == 3){
		mi = ModelRegistry_AddClump(id); // rouz edit (Claude)
		SetModelName(mi, model); // rouz edit (Claude)
		BaseModelInfo_SetTexDictionary(MIDATA(mi), txd); // rouz edit (Claude)
		SetColModel(mi, &TempColModels_ms_colModelBBox, false); // rouz edit (Claude)
	}
}

void
FileLoader_LoadVehicleObject(const char *line)
{
	int id;
	char model[24], txd[24];
	char type[8], handlingId[16], gamename[32], animFile[16], vehclass[12];
	uint32 frequency, comprules;
	int32 level, misc;
	float wheelScale;
	VehicleModelInfoC *mi; // rouz edit (Claude)
	char *p;

	sscanf(line, "%d %s %s %s %s %s %s %s %d %d %x %d %f",
		&id, model, txd,
		type, handlingId, gamename, animFile, vehclass,
		&frequency, &level, &comprules, &misc, &wheelScale);

	mi = (VehicleModelInfoC*)ModelRegistry_AddVehicle(id); // rouz edit (Claude)
	SetModelName(mi, model); // rouz edit (Claude)
	BaseModelInfo_SetTexDictionary(MIDATA(mi), txd); // rouz edit (Claude)
	ModelInfo_SetAnimFile(mi, animFile); // rouz edit (Claude)
	for(p = gamename; *p; p++)
		if(*p == '_') *p = ' ';
	strcpy(mi->m_gameName, gamename);
	mi->m_level = level;
	mi->m_compRules = comprules;

	if(strcmp(type, "car") == 0){
		mi->m_wheelId = misc;
		mi->m_wheelScale = wheelScale;
		mi->m_vehicleType = VEHICLE_TYPE_CAR;
	}else if(strcmp(type, "boat") == 0){
		mi->m_vehicleType = VEHICLE_TYPE_BOAT;
	}else if(strcmp(type, "train") == 0){
		mi->m_vehicleType = VEHICLE_TYPE_TRAIN;
	}else if(strcmp(type, "heli") == 0){
		mi->m_vehicleType = VEHICLE_TYPE_HELI;
	}else if(strcmp(type, "plane") == 0){
		mi->m_planeLodId = misc;
		mi->m_wheelScale = 1.0f;
		mi->m_vehicleType = VEHICLE_TYPE_PLANE;
	}else if(strcmp(type, "bike") == 0){
		mi->m_bikeSteerAngle = misc;
		mi->m_wheelScale = wheelScale;
		mi->m_vehicleType = VEHICLE_TYPE_BIKE;
	}else
		assert(0);

	mi->m_handlingId = HandlingMgr_GetHandlingId(handlingId);

	if(strcmp(vehclass, "normal") == 0)
		mi->m_vehicleClass = CARCLASS_NORMAL;
	else if(strcmp(vehclass, "poorfamily") == 0)
		mi->m_vehicleClass = CARCLASS_POOR;
	else if(strcmp(vehclass, "richfamily") == 0)
		mi->m_vehicleClass = CARCLASS_RICH;
	else if(strcmp(vehclass, "executive") == 0)
		mi->m_vehicleClass = CARCLASS_EXEC;
	else if(strcmp(vehclass, "worker") == 0)
		mi->m_vehicleClass = CARCLASS_WORKER;
	else if(strcmp(vehclass, "big") == 0)
		mi->m_vehicleClass = CARCLASS_BIG;
	else if(strcmp(vehclass, "taxi") == 0)
		mi->m_vehicleClass = CARCLASS_TAXI;
	else if(strcmp(vehclass, "moped") == 0)
		mi->m_vehicleClass = CARCLASS_MOPED;
	else if(strcmp(vehclass, "motorbike") == 0)
		mi->m_vehicleClass = CARCLASS_MOTORBIKE;
	else if(strcmp(vehclass, "leisureboat") == 0)
		mi->m_vehicleClass = CARCLASS_LEISUREBOAT;
	else if(strcmp(vehclass, "workerboat") == 0)
		mi->m_vehicleClass = CARCLASS_WORKERBOAT;
	else if(strcmp(vehclass, "ignore") == 0) {
		mi->m_vehicleClass = -1;
		return;
	}
	CarCtrl_AddToCarArray(id, mi->m_vehicleClass);
	mi->m_frequency = frequency;
}

void
FileLoader_LoadPedObject(const char *line)
{
	int id;
	char model[24], txd[24];
	char pedType[24], pedStats[24], animGroup[24], animFile[16];
	int carsCanDrive;
	PedModelInfoC *mi; // rouz edit (Claude)
	int animGroupId;
	int radio1, radio2;

	sscanf(line, "%d %s %s %s %s %s %x %s %d %d",
	          &id, model, txd,
	          pedType, pedStats, animGroup, &carsCanDrive,
		  animFile, &radio1, &radio2);

	mi = (PedModelInfoC*)ModelRegistry_AddPed(id); // rouz edit (Claude)
	SetModelName(mi, model); // rouz edit (Claude)
	BaseModelInfo_SetTexDictionary(MIDATA(mi), txd); // rouz edit (Claude)
	ModelInfo_SetAnimFile(mi, animFile); // rouz edit (Claude)
	SetColModel(mi, &TempColModels_ms_colModelPed1, false); // rouz edit (Claude)
	mi->m_pedType = PedType_FindPedType(pedType);
	mi->m_pedStatType = PedStats_GetPedStatType(pedStats);
	for(animGroupId = 0; animGroupId < NUM_ANIM_ASSOC_GROUPS; animGroupId++)
		// Use the complete C animation manager at the original call boundary
		if(strcmp(animGroup, AnimManager_GetAnimGroupName((AssocGroupId)animGroupId)) == 0)
			break;
	assert(animGroupId < NUM_ANIM_ASSOC_GROUPS);
	mi->m_animGroup = animGroupId;
	mi->m_carsCanDrive = carsCanDrive;
	mi->radio1 = radio1;
	mi->radio2 = radio2;
}

int
FileLoader_LoadPathHeaderP(const char *line, int *type) // rouz edit (Claude)
{
	int id;
	char modelname[32];

	sscanf(line, "%d %d %s", type, &id, modelname); // rouz edit (Claude)
	return id;
}

void
FileLoader_LoadPedPathNode(const char *line, int id, int node)
{
	int type, next, cross, numLeft, numRight, speed, flags;
	float x, y, z, width, spawnRate;

	if(sscanf(line, "%d %d %d %f %f %f %f %d %d %d %d %f",
			&type, &next, &cross, &x, &y, &z, &width, &numLeft, &numRight,
			&speed, &flags, &spawnRate) != 12)
		spawnRate = 1.0f;

	if(id == -1)
		PathFind_StoreDetachedNodeInfoPed(node, type, next, x, y, z,
			width, !!cross, !!(flags&1), !!(flags&4), spawnRate*15.0f);
	else
		PathFind_StoreNodeInfoPed(id, node, type, next, x, y, z,
			width, !!cross, spawnRate*15.0f);
}

void
FileLoader_LoadCarPathNode(const char *line, int id, int node, bool waterPath)
{
	int type, next, cross, numLeft, numRight, speed, flags;
	float x, y, z, width, spawnRate;

	if(sscanf(line, "%d %d %d %f %f %f %f %d %d %d %d %f",
			&type, &next, &cross, &x, &y, &z, &width, &numLeft, &numRight,
			&speed, &flags, &spawnRate) != 12)
		spawnRate = 1.0f;

	if(id == -1)
		PathFind_StoreDetachedNodeInfoCar(node, type, next, x, y, z, width, numLeft, numRight,
			!!(flags&1), !!(flags&4), speed, !!(flags&2), waterPath, spawnRate * 15, false);
	else
		PathFind_StoreNodeInfoCar(id, node, type, next, x, y, z, 0, numLeft, numRight,
			!!(flags&1), !!(flags&4), speed, !!(flags&2), waterPath, spawnRate * 15);
}



void
FileLoader_LoadScene(const char *filename)
{
	enum {
		NONE,
		INST,
		ZONE,
		CULL,
		OCCL,
		PICK,
		PATH,
	};
	char *line;
	int fd;
	int section;
	int pathType, pathIndex;

	section = NONE;
	pathIndex = -1;
	debug("Creating objects from %s...\n", filename);

	fd = FileMgr_OpenFile(filename, "rb");
	assert(fd > 0);
	for(line = FileLoader_LoadLine(fd); line; line = FileLoader_LoadLine(fd)){
		if(*line == '\0' || *line == '#')
			continue;

		if(section == NONE){
			if(isLine4(line, 'i','n','s','t')) section = INST;
			else if(isLine4(line, 'z','o','n','e')) section = ZONE;
			else if(isLine4(line, 'c','u','l','l')) section = CULL;
			else if(isLine4(line, 'p','i','c','k')) section = PICK;
			else if(isLine4(line, 'p','a','t','h')) section = PATH;
			else if(isLine4(line, 'o','c','c','l')) section = OCCL;
		}else if(isLine3(line, 'e','n','d')){
			section = NONE;
		}else switch(section){
		case INST:
			FileLoader_LoadObjectInstance(line);
			break;
		case ZONE:
			FileLoader_LoadZone(line);
			break;
		case CULL:
			FileLoader_LoadCullZone(line);
			break;
		case OCCL:
			FileLoader_LoadOcclusionVolume(line);
			break;
		case PICK:
			// unused
			FileLoader_LoadPickup(line);
			break;
		case PATH:
			if(pathIndex == -1){
				FileLoader_LoadPathHeaderP(line, &pathType);
				pathIndex = 0;
			}else{
				if(pathType == 0)
					FileLoader_LoadPedPathNode(line, -1, pathIndex);
				else if (pathType == 1)
					FileLoader_LoadCarPathNode(line, -1, pathIndex, false);
				else if (pathType == 2)
					FileLoader_LoadCarPathNode(line, -1, pathIndex, true);
				pathIndex++;
				if(pathIndex == 12)
					pathIndex = -1;
			}
			break;
		}
	}
	FileMgr_CloseFile(fd);

	debug("Finished loading IPL\n");
}

void
FileLoader_LoadObjectInstance(const char *line)
{
	int id;
	char name[24];
	RwV3d trans, scale, axis;
	float angle;
	void *mi; // rouz edit (Claude)
	RwMatrix *xform;
	CEntity *entity;
	float area;

	if(sscanf(line, "%d %s %f %f %f %f %f %f %f %f %f %f %f",
	          &id, name, &area,
	          &trans.x, &trans.y, &trans.z,
	          &scale.x, &scale.y, &scale.z,
	          &axis.x, &axis.y, &axis.z, &angle) != 13){
		if(sscanf(line, "%d %s %f %f %f %f %f %f %f %f %f %f",
		          &id, name,
		          &trans.x, &trans.y, &trans.z,
		          &scale.x, &scale.y, &scale.z,
		          &axis.x, &axis.y, &axis.z, &angle) != 12)
			return;
		area = 0;
	}

	mi = ModelRegistry_Get(id); // rouz edit (Claude)
	if(mi == nil)
		return;
	assert(IsSimpleModel(mi)); // rouz edit (Claude)

	if(!Streaming_IsObjectInCdImage(id)) // rouz edit (ChatGPT)
		debug("Not in cdimage %s\n", MIDATA(mi)->m_name); // rouz edit (Claude)

	// Delegate the rotation angle of the object to the C implementation
	angle = General_ObjectRotationDegrees(angle);
	xform = RwMatrixCreate();
	RwMatrixRotate(xform, &axis, angle, rwCOMBINEREPLACE);
	//RwMatrixScale(xform, &scale, rwCOMBINEPOSTCONCAT);			// rouz edit, take scaling factor into account, astoundingly this isn't supposed to be done, the values are bogus
	RwMatrixTranslate(xform, &trans, rwCOMBINEPOSTCONCAT);

	if(MIDATA(mi)->m_objectId == -1){ // rouz edit (Claude)
		if(PathFind_IsPathObject(id)){
//+ rouz edit (ChatGPT)
			// Allocate a treadable map entity from its pool without invoking C++ new.
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			void *slot = CPool_New(Pools_GetTreadablePool()); // rouz edit (Claude)
			//- rouz edit (ChatGPT)
			assert(slot);
			Treadable_ConstructInSlot(slot); // rouz edit (Claude)
			entity = Treadable_SlotAsEntity(slot); // rouz edit (Claude)
//- rouz edit (ChatGPT)
			PathFind_RegisterMapObject(entity); // rouz edit (Claude)
//+ rouz edit (ChatGPT)
		}else{
			// Allocate a building map entity from its pool without invoking C++ new.
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			void *slot = CPool_New(Pools_GetBuildingPool()); // rouz edit (Claude)
			//- rouz edit (ChatGPT)
			assert(slot);
			Building_ConstructInSlot(slot); // rouz edit (Claude)
			entity = Building_SlotAsEntity(slot); // rouz edit (Claude)
		}
//- rouz edit (ChatGPT)
		Entity_SetModelIndexNoCreate(entity, id); // rouz edit (Claude)
		SetEntityMatrixFromRw(entity, xform); // rouz edit (Claude)
		ENT(entity)->m_level = Zones_GetLevelFromPosition(*(ZonesPosition*)&MAT(entity)->px); // rouz edit (Claude)
		ENT(entity)->m_area = area; // rouz edit (Claude)
		if(IsBuildingModel(mi)){ // rouz edit (Claude)
			if(SIMPLE(mi)->m_isBigBuilding) // rouz edit (Claude)
				Entity_SetupBigBuilding(entity); // rouz edit (Claude)
			if(SIMPLE(mi)->m_isSubway) // rouz edit (Claude)
				ENT(entity)->bIsSubway = true; // rouz edit (Claude)
		}
		if(SimpleModel_LargestDistance(SIMPLE(mi)->m_lodDistances, SIMPLE(mi)->m_numAtomics, SIMPLE(mi)->m_firstDamaged, SIMPLE(mi)->m_isDamaged, Camera_GetLODDistMultiplier()) < 2.0f) // rouz edit (Claude)
			ENT(entity)->bIsVisible = false; // rouz edit (Claude)
		World_Add(entity);

		CColModel *col = (CColModel*)ModelRegistry_Collision(ModelRegistry_Get(ENT(entity)->m_modelIndex)); // rouz edit (Claude)
		if(col->numSpheres || col->numBoxes || col->numTriangles){
			if(col->level != 0) {
                // Keep the returned entity rectangle alive through the C containment call
                CRect entityBounds; // rouz edit (Claude)
                entityBounds = Entity_GetBoundRect(Entity_GetPlaceable(entity), ENT(entity)); // rouz edit (Claude)
                Rect_ContainRect(ColStore_GetBoundingBoxP(col->level), &entityBounds); // rouz edit (Claude)
            }
		}else
			ENT(entity)->bUsesCollision = false; // rouz edit (Claude)

		if(MAT(entity)->pz + col->boundingBox.min.z < 6.0f) // rouz edit (Claude)
			ENT(entity)->bUnderwater = true; // rouz edit (Claude)
	}else{
//+ rouz edit (ChatGPT)
		// Allocate a dummy map object from its pool without invoking C++ new.
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		entity = (CEntity*)CPool_New(Pools_GetDummyPool()); // rouz edit (Claude)
		//- rouz edit (ChatGPT)
		assert(entity);
		DummyObject_ConstructInSlot(entity); // rouz edit (Claude)
//- rouz edit (ChatGPT)
		Entity_SetModelIndexNoCreate(entity, id); // rouz edit (Claude)
		SetEntityMatrixFromRw(entity, xform); // rouz edit (Claude)
		World_Add(entity);
		if(IsGlass(ENT(entity)->m_modelIndex) && !SIMPLE(mi)->m_isArtistGlass) // rouz edit (Claude)
			ENT(entity)->bIsVisible = false; // rouz edit (Claude)
		ENT(entity)->m_level = Zones_GetLevelFromPosition(*(ZonesPosition*)&MAT(entity)->px); // rouz edit (Claude)
		ENT(entity)->m_area = area; // rouz edit (Claude)
	}

	RwMatrixDestroy(xform);
}

void
FileLoader_LoadZone(const char *line)
{
	char name[24];
	int type, level;
	float minx, miny, minz;
	float maxx, maxy, maxz;

	if(sscanf(line, "%s %d %f %f %f %f %f %f %d", name, &type, &minx, &miny, &minz, &maxx, &maxy, &maxz, &level) == 9)
		Zones_CreateZone(name, (eZoneType)type, minx, miny, minz, maxx, maxy, maxz, (eLevelName)level);
}

void
FileLoader_LoadCullZone(const char *line)
{
	CVector pos;
	float minx, miny, minz;
	float maxx, maxy, maxz;
	int flags;
	int wantedLevelDrop = 0;

	sscanf(line, "%f %f %f %f %f %f %f %f %f %d %d",
		&pos.x, &pos.y, &pos.z,
		&minx, &miny, &minz,
		&maxx, &maxy, &maxz,
		&flags, &wantedLevelDrop);
	CullZones_AddCullZone(&pos, minx, maxx, miny, maxy, minz, maxz, flags, wantedLevelDrop);
}

// unused
void
FileLoader_LoadPickup(const char *line)
{
	int id;
	float x, y, z;

	sscanf(line, "%d %f %f %f", &id, &x, &y, &z);
}

void
FileLoader_LoadOcclusionVolume(const char *line)
{
	float x, y, z;
	float width, length, height;
	float angle;

	sscanf(line, "%f %f %f %f %f %f %f",
		&x, &y, &z,
		&width, &length, &height,
		&angle);
	Occlusion_AddOne(x, y, z + height/2.0f, width, length, height, angle);
}


// unused
void
FileLoader_ReloadPaths(const char *filename)
{
	enum {
		NONE,
		PATH,
	};
	char *line;
	int section = NONE;
	int id, pathType, pathIndex = -1;
	debug("Reloading paths from %s...\n", filename);

	int fd = FileMgr_OpenFile(filename, "r");
	assert(fd > 0);
	for (line = FileLoader_LoadLine(fd); line; line = FileLoader_LoadLine(fd)) {
		if (*line == '\0' || *line == '#')
			continue;

		if (section == NONE) {
			if (isLine4(line, 'p','a','t','h')) {
				section = PATH;
				PathFind_AllocatePathFindInfoMem(4500);
			}
		} else if (isLine3(line, 'e','n','d')) {
			section = NONE;
		} else {
			switch (section) {
				case PATH:
					if (pathIndex == -1) {
						id = FileLoader_LoadPathHeaderP(line, &pathType);
						pathIndex = 0;
					} else {
						if(pathType == 0)
							FileLoader_LoadPedPathNode(line, id, pathIndex);
						else if (pathType == 1)
							FileLoader_LoadCarPathNode(line, id, pathIndex, false);
						else if (pathType == 2)
							FileLoader_LoadCarPathNode(line, id, pathIndex, true);
						pathIndex++;
						if (pathIndex == 12)
							pathIndex = -1;
					}
					break;
				default:
					break;
			}
		}
	}
	FileMgr_CloseFile(fd);
}

void
FileLoader_ReloadObjectTypes(const char *filename)
{
	enum {
		NONE,
		OBJS,
		TOBJ,
		TWODFX
	};
	char *line;
	int section = NONE;
	ModelRegistry_ReInit2dEffects(); // rouz edit (ChatGPT)
	debug("Reloading object types from %s...\n", filename);

	FileMgr_ChangeDir("\\DATA\\MAPS\\");
	int fd = FileMgr_OpenFile(filename, "r");
	assert(fd > 0);
	FileMgr_ChangeDir("\\");
	for (line = FileLoader_LoadLine(fd); line; line = FileLoader_LoadLine(fd)) {
		if (*line == '\0' || *line == '#')
			continue;

		if (section == NONE) {
			if (isLine4(line, 'o','b','j','s')) section = OBJS;
			else if (isLine4(line, 't','o','b','j')) section = TOBJ;
			else if (isLine4(line, '2','d','f','x')) section = TWODFX;
		} else if (isLine3(line, 'e','n','d')) {
			section = NONE;
		} else {
			switch (section) {
				case OBJS:
				case TOBJ:
					FileLoader_ReloadObject(line);
					break;
				case TWODFX:
					Effect2d_Load(line); // rouz edit (ChatGPT)
					break;
				default:
					break;
			}
		}
	}
	FileMgr_CloseFile(fd);
}

void
FileLoader_ReloadObject(const char *line)
{
	int id, numObjs;
	char model[24], txd[24];
	float dist[3];
	uint32 flags;
	void *mi; // rouz edit (Claude)

	if(sscanf(line, "%d %s %s %d", &id, model, txd, &numObjs) != 4)
		return;

	switch(numObjs){
	case 1:
		sscanf(line, "%d %s %s %d %f %d",
			&id, model, txd, &numObjs, &dist[0], &flags);
		break;
	case 2:
		sscanf(line, "%d %s %s %d %f %f %d",
			&id, model, txd, &numObjs, &dist[0], &dist[1], &flags);
		break;
	case 3:
		sscanf(line, "%d %s %s %d %f %f %f %d",
			&id, model, txd, &numObjs, &dist[0], &dist[1], &dist[2], &flags);
		break;
	}

	mi = ModelRegistry_Get(id); // rouz edit (Claude)
	if (
#ifdef FIX_BUGS
		mi &&
#endif
	    MIDATA(mi)->m_type == MITYPE_SIMPLE && !strcmp(MIDATA(mi)->m_name, model) && SIMPLE(mi)->m_numAtomics == numObjs) { // rouz edit (Claude)
		SimpleModel_SetDistances(SIMPLE(mi)->m_lodDistances, dist, rouz.lod_dist_scale); // rouz edit (Claude)
		SetModelInfoFlags(mi, flags);
	} else {
		printf("Can't reload %s\n", model);
	}
}

// unused mobile function - crashes
void
FileLoader_ReLoadScene(const char *filename)
{
	char *line;
	FileMgr_ChangeDir("\\DATA\\");
	int fd = FileMgr_OpenFile(filename, "r");
	assert(fd > 0);
	FileMgr_ChangeDir("\\");

	for (line = FileLoader_LoadLine(fd); line; line = FileLoader_LoadLine(fd)) {
		if (*line == '#')
			continue;

		if (strncmp(line, "EXIT", 4) == 0)
			break;

		if (strncmp(line, "IDE", 3) == 0) {
			FileLoader_LoadObjectTypes(line + 4);
		}
	}
	FileMgr_CloseFile(fd);
}

//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
