//+ rouz edit (ChatGPT)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CDate CDate;
#endif // rouz edit (Claude)
#include "../audio/MusicSavedData.h"

#include "Game.h"
#include "PCSave.h"
#ifdef START_FROM_LAST_SAVE
#include "Date.h"
#endif

#define SLOT_COUNT (8)

//+ rouz edit (Claude): C linkage, PCSave.c calls these
#ifdef __cplusplus
extern "C" {
#endif
//- rouz edit (Claude)

bool GenericSave(int file);
bool GenericLoad();
#ifdef __cplusplus // rouz edit (Claude)
bool ReadInSizeofSaveFileBuffer(int32 &file, uint32 &size);
#endif // rouz edit (Claude)
bool ReadDataFromFile(int32 file, uint8 *buf, uint32 size);
bool CloseFile(int32 file);
void DoGameSpecificStuffAfterSucessLoad();
bool CheckSlotDataValid(int32 slot);
#ifdef __cplusplus // rouz edit (Claude)
void MakeSpaceForSizeInBufferPointer(uint8 *&presize, uint8 *&buf, uint8 *&postsize);
void CopySizeAndPreparePointer(uint8 *&buf, uint8 *&postbuf, uint8 *&postbuf2, uint32 &unused, uint32 &size);
#endif // rouz edit (Claude)
void DoGameSpecificStuffBeforeSave();
void MakeValidSaveName(int32 slot);
wchar *GetSavedGameDateAndTime(int32 slot);
wchar *GetNameOfSavedGame(int32 slot);
bool CheckDataNotCorrupt(int32 slot, char *name);
bool RestoreForStartLoad();
int align4bytes(int32 size);

#ifdef FIX_INCOMPATIBLE_SAVES
uint8 GetSaveType(char *savename);
bool FixSave(int32 slot, uint8 save_type);
#endif

extern char DefaultPCSaveFileName[260];
extern char ValidSaveName[260];
extern char LoadFileName[256];
extern wchar SlotFileName[SLOT_COUNT][260];
extern wchar SlotSaveDate[SLOT_COUNT][70];
#ifdef START_FROM_LAST_SAVE
extern bool b_SavesExist;
extern CDate SlotDate[SLOT_COUNT];
#endif
extern int CheckSum;
extern enum eLevelName m_LevelToLoad;
extern int Slots[SLOT_COUNT];

extern bool b_FoundRecentSavedGameWantToLoad;
extern bool JustLoadedDontFadeInYet;
extern bool StillToFadeOut;
extern uint32 TimeStartedCountingForFade;
extern uint32 TimeToStayFadedBeforeFadeOut;

extern char SaveFileNameJustSaved[260]; // 8F2570

static const char TopLineEmptyFile[] = "THIS FILE IS NOT VALID YET"; // rouz edit (Claude): static so C files including this don't each define it

#ifdef MISSION_REPLAY
extern int8 IsQuickSave; // originally int

COMMON_EXTERN_C bool SaveGameForPause(int); // rouz edit (Claude)

enum {
	SAVE_TYPE_NORMAL,
	SAVE_TYPE_QUICKSAVE,
	SAVE_TYPE_2,
	SAVE_TYPE_QUICKSAVE_FOR_MISSION_REPLAY,
	SAVE_TYPE_QUICKSAVE_FOR_SCRIPT,
	SAVE_TYPE_QUICKSAVE_FOR_SCRIPT_ON_A_MISSION
};

#endif

//+ rouz edit (Claude)
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)

//- rouz edit (ChatGPT)
