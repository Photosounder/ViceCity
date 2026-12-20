//+ rouz edit (ChatGPT)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CMemoryCard CMemoryCard;
typedef struct CMemoryCardInfo CMemoryCardInfo; // rouz edit (Claude)
#endif // rouz edit (Claude)
#include "common.h"
#ifdef PS2_MENU
#include "Date.h"

#if defined(PS2)
#include <libcdvd.h>
#include <sifdev.h>
#include <libvu0.h>
#endif

enum
{
	CARD_ONE = 0,
	CARD_TWO,
	MAX_CARDS,
};

//+ rouz edit (Claude): plain structs shared by C and C++, the former member functions are MemoryCard_* in MemoryCard.c
#if !defined(PS2)
typedef struct {unsigned char Sec,Min,Hour; unsigned char Day,Month; unsigned short Year;} MemoryCardTime;
#endif

struct CMemoryCardInfo
{
	int port;
	int slot;
	int type;
	int free;
	int format;
	char dir[40];
#if defined(PS2)
	sceMcTblGetDir table[15];
#else
	struct
	{
		MemoryCardTime _Create;
		MemoryCardTime _Modify;
		unsigned int FileSizeByte;
		unsigned short AttrFile;
		unsigned char EntryName[32];
	}table[15];
#endif
};
//- rouz edit (Claude)


#define GUFF_FILE_SIZE 147096
#define SAVE_FILE_SIZE 201729

//+ rouz edit (Claude): the former CMemoryCard enums at file scope
enum
{
	MAX_SLOTS = 8,
};

enum MCSTATE
{
	MCSTATE_OK = 0,
	MCSTATE_NEED_500KB,
	MCSTATE_NEED_200KB,
	MCSTATE_NOCARD,
};

enum SLOTINFO
{
	MCSLOT_PRESENT = 0,
	MCSLOT_NOTPRESENT,
	MCSLOT_CORRUPTED,
};

enum
{
	ERR_NONE = 0,
	ERR_NOFORMAT = 1,
	ERR_DIRNOENTRY = 2,
	ERR_OPENNOENTRY = 3,
	ERR_DELETENOENTRY = 4,
	ERR_DELETEDENIED = 5,
	ERR_DELETEFAILED = 6,
	ERR_WRITEFULLDEVICE = 7,
	ERR_WRITENOENTRY = 8,
	ERR_WRITEDENIED = 9,
	ERR_FLUSHNOENTRY,
	ERR_WRITEFAILED,
	ERR_FORMATFAILED = 12,
	ERR_FILETABLENOENTRY = 13,
	ERR_DIRFULLDEVICE = 14,
	ERR_DIRBADENTRY = 15,
	ERR_FILEFULLDEVICE = 16,
	ERR_FILENOPATHENTRY = 17,
	ERR_FILEDENIED = 18,
	ERR_FILEUPLIMIT = 19,
	ERR_READNOENTRY = 20,
	ERR_READDENIED = 21,
	ERR_LOADFAILED = 22, // unused
	ERR_SAVEFAILED = 23,
	ERR_DATACORRUPTED = 24,
	ERR_NOROOTDIR = 25,
	NO_ERR_SUCCESS = 26,
};

enum
{
	RES_SUCCESS = 1,
	RES_FAILED  = -1,
};

struct CMemoryCard
{
	int             _unk0;
	int             _unk1;
	bool            m_bWantToLoad;
	bool            JustLoadedDontFadeInYet;
	bool            StillToFadeOut;
	bool            b_FoundRecentSavedGameWantToLoad;
	uint32          TimeStartedCountingForFade;
	uint32          TimeToStayFadedBeforeFadeOut;
	uint32          LastBlockSize;
	bool            _bunk2;
	char            ValidSaveName        [30];
	char            MostRecentFile       [30];
	char            _unkName3            [30];
	char            SaveFileNameJustSaved[30];
	char _pad0[3];
	wchar          *pErrorMsg;
	char            _unk4[32];
	bool            _bunk5;
	bool            _bunk6;
	bool            _bunk7;
	bool            _bunk8;
	int             nError;
	wchar           _unk9[30];
	char            LoadFileName[30];
	char _pad1[2];
	CDate           CompileDateAndTime;
	int             m_LanguageToLoad;
	int             m_LevelToLoad;
	int             CurrentCard;
	CMemoryCardInfo Cards       [MAX_CARDS];
	int             Slots       [MAX_SLOTS];
	wchar           SlotFileName[MAX_SLOTS][30];
	wchar           SlotSaveDate[MAX_SLOTS][30];
	char            _unk10[32];
};

#ifdef __cplusplus
extern "C" {
#endif
void MemoryCardInfo_Init(CMemoryCardInfo *info);
void MemoryCard_Construct(CMemoryCard *mc);
int32 MemoryCard_GetError(CMemoryCard *mc);
wchar *MemoryCard_GetErrorMessage(CMemoryCard *mc);
int32 MemoryCard_Init(CMemoryCard *mc);
int32 MemoryCard_RestoreForStartLoad(CMemoryCard *mc);
int32 MemoryCard_LoadSavedGame(CMemoryCard *mc);
int32 MemoryCard_CheckCardInserted(CMemoryCard *mc, int32 cardID);
int32 MemoryCard_PopulateCardFlags(CMemoryCard *mc, int32 cardID, bool bSlotFlag, bool bTypeFlag, bool bFreeFlag, bool bFormatFlag);
int32 MemoryCard_FormatCard(CMemoryCard *mc, int32 cardID);
int32 MemoryCard_PopulateFileTable(CMemoryCard *mc, int32 cardID);
int32 MemoryCard_CreateRootDirectory(CMemoryCard *mc, int32 cardID);
int32 MemoryCard_ChangeDirectory(CMemoryCard *mc, int32 cardID, char *dir);
int32 MemoryCard_CreateIconFiles(CMemoryCard *mc, int32 cardID, char *icon_one, char *icon_two, char *icon_three);
int32 MemoryCard_LoadIconFiles(CMemoryCard *mc, int32 cardID, char *icon_one, char *icon_two, char *icon_three);
int32 MemoryCard_CloseMemCardFile(CMemoryCard *mc, int32 file);
int32 MemoryCard_CreateMemCardFileReadWrite(CMemoryCard *mc, int32 cardID, char *filename);
int32 MemoryCard_OpenMemCardFileForReading(CMemoryCard *mc, int32 cardID, char *filename);
int32 MemoryCard_ReadFromMemCard(CMemoryCard *mc, int32 file, void *buff, int32 size);
int32 MemoryCard_DeleteMemoryCardFile(CMemoryCard *mc, int32 cardID, char *filename);
void MemoryCard_PopulateErrorMessage(CMemoryCard *mc);
int32 MemoryCard_WritetoMemCard(CMemoryCard *mc, int32 file, void *buff, int32 size);
bool MemoryCard_SaveGame(CMemoryCard *mc);
bool MemoryCard_DoHackRoundSTUPIDSonyDateTimeStuff(CMemoryCard *mc, int32 port, char *filename);
int32 MemoryCard_LookForRootDirectory(CMemoryCard *mc, int32 cardID);
int32 MemoryCard_FillFirstFileWithGuff(CMemoryCard *mc, int32 cardID);
bool MemoryCard_FindMostRecentFileName(CMemoryCard *mc, int32 cardID, char *filename);
void MemoryCard_ClearFileTableBuffer(CMemoryCard *mc, int32 cardID);
int32 MemoryCard_GetClusterAmountForFileCreation(CMemoryCard *mc, int32 port);
bool MemoryCard_DeleteEverythingInGameRoot(CMemoryCard *mc, int32 cardID);
int32 MemoryCard_CheckDataNotCorrupt(CMemoryCard *mc, char *filename);
int32 MemoryCard_GetLanguageToLoad(CMemoryCard *mc);
int32 MemoryCard_GetLevelToLoad(CMemoryCard *mc);
bool MemoryCard_CreateGameDirectoryFromScratch(CMemoryCard *mc, int32 cardID);
bool MemoryCard_CheckGameDirectoryThere(CMemoryCard *mc, int32 cardID);
void MemoryCard_PopulateSlotInfo(CMemoryCard *mc, int32 cardID);
int32 MemoryCard_GetInfoOnSpecificSlot(CMemoryCard *mc, int32 slotID);
wchar *MemoryCard_GetDateAndTimeOfSavedGame(CMemoryCard *mc, int32 slotID);
int32 MemoryCard_CheckCardStateAtGameStartUp(CMemoryCard *mc, int32 cardID);
void MemoryCard_SaveSlot(CMemoryCard *mc, int32 slotID);
void MemoryCard_DeleteSlot(CMemoryCard *mc, int32 slotID);
void MemoryCard_LoadSlotToBuffer(CMemoryCard *mc, int32 slotID);
wchar *MemoryCard_GetNameOfSavedGame(CMemoryCard *mc, int32 slotID);
int32 MemoryCard_DoClassSaveRoutine(CMemoryCard *mc, int32 file, uint8 *data, uint32 size);

extern CMemoryCard TheMemoryCard;
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
#endif
//- rouz edit (ChatGPT)
