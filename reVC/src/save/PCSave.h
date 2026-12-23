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
typedef enum eSaveStatus eSaveStatus;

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

void PcSave_SetSaveDirectory(const char *path);
bool PcSave_DeleteSlot(C_PcSaveData *self, int32 slot);
int8 PcSave_SaveSlot(C_PcSaveData *self, int32 slot);
bool PcSave_PcClassSaveRoutine(C_PcSaveData *self, int32 file, uint8 *data, uint32 size);
void PcSave_PopulateSlotInfo(C_PcSaveData *self);
extern C_PcSaveData PcSaveHelper;
//- rouz edit (Claude)
