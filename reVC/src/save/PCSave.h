#pragma once

enum eSaveStatus
{
	SAVESTATUS_SUCCESSFUL = 0,
	SAVESTATUS_ERR_SAVE_CREATE,
	SAVESTATUS_ERR_SAVE_WRITE,
	SAVESTATUS_ERR_SAVE_CLOSE,
	SAVESTATUS_ERR_LOAD_OPEN,
	SAVESTATUS_ERR_LOAD_READ,
	SAVESTATUS_ERR_LOAD_CLOSE,
	SAVESTATUS_ERR_DATA_INVALID,

	// unused
	SAVESTATUS_DELETEFAILED8,
	SAVESTATUS_DELETEFAILED9,
	SAVESTATUS_DELETEFAILED10,
};
#ifndef __cplusplus // rouz edit (Claude)
typedef enum eSaveStatus eSaveStatus;
#endif // rouz edit (Claude)

enum
{
	SLOT_OK = 0,
	SLOT_EMPTY,
	SLOT_CORRUPTED
};

//+ rouz edit (Claude)
// The save helper's data, shared with C; PcSaveHelper is defined in PCSave.c
typedef struct C_PcSaveData
{
	eSaveStatus nErrorCode;
} C_PcSaveData;

#ifdef __cplusplus
extern "C" {
#endif
void PcSave_SetSaveDirectory(const char *path);
bool PcSave_DeleteSlot(C_PcSaveData *self, int32 slot);
int8 PcSave_SaveSlot(C_PcSaveData *self, int32 slot);
bool PcSave_PcClassSaveRoutine(C_PcSaveData *self, int32 file, uint8 *data, uint32 size);
void PcSave_PopulateSlotInfo(C_PcSaveData *self);
#ifdef __cplusplus
}

class C_PcSave : public C_PcSaveData
{
public:
	C_PcSave() { nErrorCode = SAVESTATUS_SUCCESSFUL; }
	void PopulateSlotInfo() { PcSave_PopulateSlotInfo(this); }
	bool DeleteSlot(int32 slot) { return PcSave_DeleteSlot(this, slot); }
	int8 SaveSlot(int32 slot) { return PcSave_SaveSlot(this, slot); }
	bool PcClassSaveRoutine(int32 file, uint8 *data, uint32 size) { return PcSave_PcClassSaveRoutine(this, file, data, size); }
	static void SetSaveDirectory(const char *path) { PcSave_SetSaveDirectory(path); }
};
static_assert(sizeof(C_PcSave) == sizeof(C_PcSaveData), "C_PcSave must add no data to C_PcSaveData");
extern "C" C_PcSave PcSaveHelper;
#else
extern C_PcSaveData PcSaveHelper;
#endif
//- rouz edit (Claude)
