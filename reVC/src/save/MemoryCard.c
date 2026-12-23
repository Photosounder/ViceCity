//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#define WITHWINDOWS
#include "common.h"
#include "PlatformFiles.h" // rouz edit (ChatGPT)
#ifdef PS2_MENU
#include "crossplatform.h"
#include "MemoryCard.h"
#include "main.h"
#include "DMAudio.h"
#include "AudioScriptObject.h"
#include "Camera.h"
#include "CarGen.h"
#include "Cranes.h"
#include "Clock.h"
#include "MBlur.h"
#include "Date.h"
#include "Font.h"
#include "FileMgr.h"
#include "Game.h"
#include "GameLogic.h"
#include "Gangs.h"
#include "Garages.h"
#include "GenericGameStorage.h"
#include "Pad.h"
#include "Particle.h"
#include "ParticleObject.h"
#include "PathFind.h"
#include "PCSave.h"
#include "Phones.h"
#include "Pickups.h"
#include "PlayerPed.h"
#include "ProjectileInfo.h"
#include "Pools.h"
#include "Radar.h"
#include "Restart.h"
#include "Script.h"
#include "Stats.h"
#include "Streaming.h"
#include "Sprite2d.h"
#include "Timer.h"
#include "TimeStep.h"
#include "Weather.h"
#include "World.h"
#include "Zones.h"
#include "Frontend_PS2.h"
#include "Frontend.h" // rouz edit (Claude)
#include "Object.h" // rouz edit (Claude)
#include "ParticleObject.h" // rouz edit (Claude)
#include "PlayerInfo.h" // rouz edit (Claude)
#include "PedType.h" // rouz edit (Claude)
#include "Collision.h" // rouz edit (Claude)
#include "Text.h" // rouz edit (Claude)
#include "Entity.h" // rouz edit (Claude)
#include "EntityLayout.h" // rouz edit (Claude)
#include "Placeable.h" // rouz edit (Claude)
#include <stdio.h> // rouz edit (Claude)
#include <stdlib.h> // rouz edit (Claude)
#include <string.h> // rouz edit (Claude)
#include <math.h> // rouz edit (Claude)

#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix) // rouz edit (Claude)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PLAYER(e) ((CPlayerPedData*)((CPedStruct*)ENTCHK(e, ENTCHK_PLAYER) + 1)) // rouz edit (Claude)

CMemoryCard TheMemoryCard;

char icon_one[16] = "slime1.ico";
char icon_two[16] = "slime2.ico";
char icon_three[16] = "slime3.ico";
char HostFileLocationOfIcons[64] = "icons\\";
char TheGameRootDirectory[64] = "/BESLES-50330GTA30000";

#define ReadDataFromBufferPointer(buf, to) memcpy(&to, buf, sizeof(to)); buf += align4bytes(sizeof(to));
#define WriteDataToBufferPointer(buf, from) memcpy(buf, &from, sizeof(from)); buf += align4bytes(sizeof(from));
	
// rouz edit (Claude): align4bytes comes from GenericGameStorage, which declares it non-static

//+ rouz edit (Claude)
static void
MemoryCard_LoadPlayerInfo(uint8 *buf, uint32 size)
{
	PlayerInfo_LoadPlayerInfo(&World_Players[World_PlayerInFocus], buf, size);
}

static void
MemoryCard_SavePlayerInfo(uint8 *buf, uint32 *size)
{
	PlayerInfo_SavePlayerInfo(&World_Players[World_PlayerInFocus], buf, size);
}

static void
Phones_LoadInfo(uint8 *buf, uint32 size)
{
	PhoneInfo_Load(&gPhoneInfo, buf, size);
}

static void
Phones_SaveInfo(uint8 *buf, uint32 *size)
{
	PhoneInfo_Save(&gPhoneInfo, buf, size);
}
//- rouz edit (Claude)

unsigned short ascii_table[3][2] =
{
	{ 0x824F, 0x30 }, /* 0-9  */
	{ 0x8260, 0x41 }, /* A-Z  */
	{ 0x8281, 0x61 }, /* a-z  */
};

unsigned short ascii_special[33][2] =
{
	{0x8140, 0x20}, /* " " */
	{0x8149, 0x21}, /* "!" */
	{0x8168, 0x22}, /* """ */
	{0x8194, 0x23}, /* "#" */
	{0x8190, 0x24}, /* "$" */
	{0x8193, 0x25}, /* "%" */
	{0x8195, 0x26}, /* "&" */
	{0x8166, 0x27}, /* "'" */
	{0x8169, 0x28}, /* "(" */
	{0x816A, 0x29}, /* ")" */
	{0x8196, 0x2A}, /* "*" */
	{0x817B, 0x2B}, /* "+" */
	{0x8143, 0x2C}, /* "," */
	{0x817C, 0x2D}, /* "-" */
	{0x8144, 0x2E}, /* "." */
	{0x815E, 0x2F}, /* "/" */
	{0x8146, 0x3A}, /* ":" */
	{0x8147, 0x3B}, /* ";" */
	{0x8171, 0x3C}, /* "<" */
	{0x8181, 0x3D}, /* "=" */
	{0x8172, 0x3E}, /* ">" */
	{0x8148, 0x3F}, /* "?" */
	{0x8197, 0x40}, /* "@" */
	{0x816D, 0x5B}, /* "[" */
	{0x818F, 0x5C}, /* "\" */
	{0x816E, 0x5D}, /* "]" */
	{0x814F, 0x5E}, /* "^" */
	{0x8151, 0x5F}, /* "_" */
	{0x8165, 0x60}, /* "`" */
	{0x816F, 0x7B}, /* "{" */
	{0x8162, 0x7C}, /* "|" */
	{0x8170, 0x7D}, /* "}" */
	{0x8150, 0x7E}, /* "~" */
};

unsigned short
Ascii2Sjis(unsigned char ascii_code)
{
	unsigned short sjis_code = 0; 
	unsigned char stmp; 
	unsigned char stmp2 = 0; 

	if ((ascii_code >= 0x20) && (ascii_code <= 0x2f)) 
		stmp2 = 1; 
	else 
	if ((ascii_code >= 0x30) && (ascii_code <= 0x39)) 
		stmp = 0; 
	else 
	if ((ascii_code >= 0x3a) && (ascii_code <= 0x40)) 
		stmp2 = 11; 
	else 
	if ((ascii_code >= 0x41) && (ascii_code <= 0x5a)) 
		stmp = 1; 
	else 
	if ((ascii_code >= 0x5b) && (ascii_code <= 0x60)) 
		stmp2 = 37; 
	else 
	if ((ascii_code >= 0x61) && (ascii_code <= 0x7a)) 
		stmp = 2; 
	else 
	if ((ascii_code >= 0x7b) && (ascii_code <= 0x7e)) 
		stmp2 = 63; 
	else { 
		printf("bad ASCII code 0x%x\n", ascii_code); 
		return(0); 
	} 
 
	if (stmp2) 
		sjis_code = ascii_special[ascii_code - 0x20 - (stmp2 - 1)][0]; 
	else 
		sjis_code = ascii_table[stmp][0] + ascii_code - ascii_table[stmp][1]; 
 
	return(sjis_code);
}

#if defined(GTA_PC)

extern void HandleExit(void); // rouz edit (Claude)
			
char CardCurDir[MAX_CARDS][260] = { "", "" };
char PCCardsPath[260];
char PCCardDir[MAX_CARDS][12] = { "memcard1", "memcard2" };

void _psCreateFolder(LPCSTR path);

void
PCMCInit(void)
{
	sprintf(PCCardsPath, "%s", _psGetUserFilesFolder());
	
	char path[512];
	
	sprintf(path, "%s\\%s", PCCardsPath, PCCardDir[CARD_ONE]);
	_psCreateFolder(path);
	
	sprintf(path, "%s\\%s", PCCardsPath, PCCardDir[CARD_TWO]);
	_psCreateFolder(path);
}
#endif

void
MemoryCardInfo_Init(CMemoryCardInfo *info) // rouz edit (Claude)
{
	info->type = 0;
	info->free = 0;
	info->format = 0;

	for ( int32 i = 0; i < sizeof(info->dir); i++ )
		info->dir[i] = '\0';

	strncpy(info->dir, TheGameRootDirectory, sizeof(info->dir) - 1);
}

//+ rouz edit (Claude)
int32
MemoryCard_GetError(CMemoryCard *mc)
{
	return mc->nError;
}

wchar *
MemoryCard_GetErrorMessage(CMemoryCard *mc)
{
	return mc->pErrorMsg;
}
//- rouz edit (Claude)

int32
MemoryCard_Init(CMemoryCard *mc)
{
#if defined(PS2)
	if ( sceMcInit() == sceMcIniSucceed )
	{
		printf("Memory card initialsed\n");
		return RES_SUCCESS;
	}
	
	printf("Memory Card not being initialised\n");
	return RES_FAILED;
#else
	PCMCInit();
	printf("Memory card initialsed\n");
	return RES_SUCCESS;
#endif
}

void
MemoryCard_Construct(CMemoryCard *mc) // rouz edit (Claude)
{
	// Construct the card infos the C++ member constructors used to set up
	for ( int32 i = 0; i < MAX_CARDS; i++ )
		MemoryCardInfo_Init(&mc->Cards[i]);
	// Initialize the compile date before the memory-card constructor body uses it
	Date_Initialize(&mc->CompileDateAndTime);
	mc->_unk0 = 0;
	mc->CurrentCard = CARD_ONE;
	mc->Cards[CARD_ONE].port = 0;
	mc->Cards[CARD_TWO].port = 1;
	
	for ( int32 i = 0; i < sizeof(mc->_unkName3); i++ )
		mc->_unkName3[i] = '\0';
	
	mc->m_bWantToLoad = false;
	mc->_bunk2 = false;
	mc->_bunk7 = false;
	mc->JustLoadedDontFadeInYet = false;
	mc->StillToFadeOut = false;
	mc->TimeStartedCountingForFade = 0;
	mc->TimeToStayFadedBeforeFadeOut = 1750;
	mc->b_FoundRecentSavedGameWantToLoad = false;
	
	char date[64];
	char time[64];
	char day[8];
	char month[8];
	char year[8];
	char hour[8];
	char minute[8];
	char second[8];
	
	strncpy(date, "Oct  7 2001", 62);
	strncpy(time, "15:48:32",    62);
	
	strncpy(month, date, 3);
	month[3] = '\0';
	
	strncpy(day, &date[4], 2);
	day[2] = '\0';
	
	strncpy(year, &date[7], 4);
	year[4] = '\0';
	
	strncpy(hour, time, 2);
	hour[2] = '\0';
	
	strncpy(minute, &time[3], 2);
	minute[2] = '\0';
	
	strncpy(second, &time[6], 2);
	second[2] = '\0';
	
	
	#define _CMP(m) strncmp(month, m, sizeof(m)-1)
	
	if ( !_CMP("Jan") ) mc->CompileDateAndTime.m_nMonth = 1;
	else
	if ( !_CMP("Feb") ) mc->CompileDateAndTime.m_nMonth = 2;
	else
	if ( !_CMP("Mar") ) mc->CompileDateAndTime.m_nMonth = 3;
	else
	if ( !_CMP("Apr") ) mc->CompileDateAndTime.m_nMonth = 4;
	else
	if ( !_CMP("May") ) mc->CompileDateAndTime.m_nMonth = 5;
	else
	if ( !_CMP("Jun") ) mc->CompileDateAndTime.m_nMonth = 6;
	else
	if ( !_CMP("Jul") ) mc->CompileDateAndTime.m_nMonth = 7;
	else
	if ( !_CMP("Aug") ) mc->CompileDateAndTime.m_nMonth = 8;
	else
	if ( !_CMP("Oct") ) mc->CompileDateAndTime.m_nMonth = 9;  // BUG: oct and sep is swapped here
	else
	if ( !_CMP("Sep") ) mc->CompileDateAndTime.m_nMonth = 10;
	else
	if ( !_CMP("Nov") ) mc->CompileDateAndTime.m_nMonth = 11;
	else
	if ( !_CMP("Dec") ) mc->CompileDateAndTime.m_nMonth = 12;
	
	#undef _CMP
	
	mc->CompileDateAndTime.m_nDay    = atoi(day);
	mc->CompileDateAndTime.m_nYear   = atoi(year);
	mc->CompileDateAndTime.m_nHour   = atoi(hour);
	mc->CompileDateAndTime.m_nMinute = atoi(minute);
	mc->CompileDateAndTime.m_nSecond = atoi(second);
}

int32
MemoryCard_RestoreForStartLoad(CMemoryCard *mc)
{
	uint8 buf[30];
	
	int32 file = MemoryCard_OpenMemCardFileForReading(mc, mc->CurrentCard, mc->LoadFileName);
	if ( mc->nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	MemoryCard_ReadFromMemCard(mc, file, buf, sizeof(buf) - 1);
	if ( mc->nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	uint8 *pBuf = buf + sizeof(uint32) + sizeof(uint32);
	ReadDataFromBufferPointer(pBuf, Game_currLevel);
	ReadDataFromBufferPointer(pBuf, Camera_GetMatrixMutable()->px);
	ReadDataFromBufferPointer(pBuf, Camera_GetMatrixMutable()->py);
	ReadDataFromBufferPointer(pBuf, Camera_GetMatrixMutable()->pz);
	
	if ( Game_currLevel != LEVEL_INDUSTRIAL )
		Streaming_RemoveBigBuildings(LEVEL_INDUSTRIAL);
	
	if ( Game_currLevel != LEVEL_COMMERCIAL )
		Streaming_RemoveBigBuildings(LEVEL_COMMERCIAL);
	
	if ( Game_currLevel != LEVEL_SUBURBAN )
		Streaming_RemoveBigBuildings(LEVEL_SUBURBAN);
	
	Streaming_RemoveIslandsNotUsed(Game_currLevel);
	Collision_SortOutCollisionAfterLoad();
	Streaming_RequestBigBuildings(Game_currLevel);
	Streaming_LoadAllRequestedModels(false);
	Streaming_HaveAllBigBuildingsLoaded(Game_currLevel);
	Game_TidyUpMemory(true, false);
	
	MemoryCard_CloseMemCardFile(mc, file);
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	return RES_SUCCESS;
}

int32
MemoryCard_LoadSavedGame(CMemoryCard *mc)
{
	CheckSum = 0;
	CDate date;
	// Initialize the former date object before any subsequent load work
	Date_Initialize(&date);
	
	int32 saveSize = 0;
	uint32 size = 0;
	
	int32 oldLang = FrontendPS2_GetPrefsLanguage();
	
	Pad_ResetCheats();
	
	MemoryCard_ChangeDirectory(mc, mc->CurrentCard, mc->Cards[mc->CurrentCard].dir);
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	int32 file = MemoryCard_OpenMemCardFileForReading(mc, mc->CurrentCard, mc->LoadFileName);
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	
	#define LoadSaveDataBlock()\
		do {\
			MemoryCard_ReadFromMemCard(mc, file, &size, sizeof(size)); \
			if ( mc->nError != NO_ERR_SUCCESS ) return RES_FAILED; \
			size = align4bytes(size); \
			MemoryCard_ReadFromMemCard(mc, file, work_buff, size); \
			if ( mc->nError != NO_ERR_SUCCESS ) return RES_FAILED; \
			buf = work_buff; \
		} while (0)
	
	uint8 *buf;
	
	LoadSaveDataBlock();
	
	ReadDataFromBufferPointer(buf, saveSize);
	ReadDataFromBufferPointer(buf, Game_currLevel);
	ReadDataFromBufferPointer(buf, Camera_GetMatrixMutable()->px);
	ReadDataFromBufferPointer(buf, Camera_GetMatrixMutable()->py);
	ReadDataFromBufferPointer(buf, Camera_GetMatrixMutable()->pz);
	ReadDataFromBufferPointer(buf, Clock_millisecondsPerMinute);
	ReadDataFromBufferPointer(buf, Clock_lastTick);
	ReadDataFromBufferPointer(buf, Clock_hours);
	ReadDataFromBufferPointer(buf, Clock_minutes);
	ReadDataFromBufferPointer(buf, *Pad_GetModePtr(Pad_GetPad(0)));
	ReadDataFromBufferPointer(buf, Timer_timeMs);
	ReadDataFromBufferPointer(buf, Timer_timeScale);
	ReadDataFromBufferPointer(buf, Timer_timeStep);
	ReadDataFromBufferPointer(buf, Timer_nonClippedTimeStep);
	ReadDataFromBufferPointer(buf, Timer_frameCounter);
	ReadDataFromBufferPointer(buf, TimeStep_timeStep);
	ReadDataFromBufferPointer(buf, TimeStep_framesPerUpdate);
	ReadDataFromBufferPointer(buf, TimeStep_timeScale);
	ReadDataFromBufferPointer(buf, Weather_OldWeatherType);
	ReadDataFromBufferPointer(buf, Weather_NewWeatherType);
	ReadDataFromBufferPointer(buf, Weather_ForcedWeatherType);
	ReadDataFromBufferPointer(buf, Weather_InterpolationValue);
	FrontendPS2_ReadSavedPrefs(&buf); // rouz edit (Claude)
	ReadDataFromBufferPointer(buf, *Pad_GetModePtr(Pad_GetPad(0)));
#ifdef PS2
	ReadDataFromBufferPointer(buf, BlurOn);
#else
	// Use the complete C motion-blur owner and its live shared state
	ReadDataFromBufferPointer(buf, MBlur_BlurOn);
#endif
	ReadDataFromBufferPointer(buf, date.m_nSecond);
	ReadDataFromBufferPointer(buf, date.m_nMinute);
	ReadDataFromBufferPointer(buf, date.m_nHour);
	ReadDataFromBufferPointer(buf, date.m_nDay);
	ReadDataFromBufferPointer(buf, date.m_nMonth);
	ReadDataFromBufferPointer(buf, date.m_nYear);
	ReadDataFromBufferPointer(buf, Weather_WeatherTypeInList);
	//+ rouz edit (Claude)
	// Read the zoom indicators into locals and hand them to the camera
	float carZoom, pedZoom;
	ReadDataFromBufferPointer(buf, carZoom);
	ReadDataFromBufferPointer(buf, pedZoom);
	Camera_SetCarZoomIndicator(carZoom);
	Camera_SetPedZoomIndicator(pedZoom);
	//- rouz edit (Claude)
	
	if ( Date_IsAfter(&date, &mc->CompileDateAndTime) )
		;
	else
	if ( Date_IsBefore(&date, &mc->CompileDateAndTime) )
		;
	
	#define ReadDataFromBlock(load_func)\
		do {\
			ReadDataFromBufferPointer(buf, size);\
			load_func(buf, size);\
			size = align4bytes(size);\
			buf += size;\
		} while (0)
	
	

	printf("Loading Scripts \n");
	ReadDataFromBlock(TheScripts_LoadAllScripts);
	
	printf("Loading PedPool \n");
	ReadDataFromBlock(Pools_LoadPedPool);
	
	printf("Loading Garages \n");
	ReadDataFromBlock(Garages_Load);
	
	printf("Loading Vehicles \n");
	ReadDataFromBlock(Pools_LoadVehiclePool);
	
	LoadSaveDataBlock();
	
	ProjectileInfo_RemoveAllProjectiles();
	Object_DeleteAllTempObjects();
	
	printf("Loading Objects \n");
	ReadDataFromBlock(Pools_LoadObjectPool);
	
	printf("Loading Paths \n");
	ReadDataFromBlock(PathFind_Load);
	
	printf("Loading Cranes \n");
	ReadDataFromBlock(Cranes_Load);
	
	LoadSaveDataBlock();
	
	printf("Loading Pickups \n");
	ReadDataFromBlock(Pickups_Load);
	
	printf("Loading Phoneinfo \n");
	ReadDataFromBlock(Phones_LoadInfo); // rouz edit (Claude)
	
	printf("Loading Restart \n");
	ReadDataFromBlock(Restart_LoadAllRestartPoints); // rouz edit (ChatGPT)
	
	printf("Loading Radar Blips \n");
	ReadDataFromBlock(Radar_LoadAllRadarBlips);
	
	printf("Loading Zones \n");
	ReadDataFromBlock(Zones_LoadAllZones);
	
	printf("Loading Gang Data \n");
	ReadDataFromBlock(Gangs_LoadAllGangData);
	
	printf("Loading Car Generators \n");
	ReadDataFromBlock(TheCarGenerators_LoadAllCarGenerators);
	
	printf("Loading Particles \n");
	ReadDataFromBlock(ParticleObject_LoadParticle);
	
	printf("Loading AudioScript Objects \n");
	ReadDataFromBlock(AudioScriptObject_LoadAll);
	
	printf("Loading Player Info \n");
	ReadDataFromBlock(MemoryCard_LoadPlayerInfo); // rouz edit (Claude)
	
	printf("Loading Stats \n");
	ReadDataFromBlock(Stats_LoadStats);
	
	printf("Loading Streaming Stuff \n");
	ReadDataFromBlock(Streaming_MemoryCardLoad);
	
	printf("Loading PedType Stuff \n");
	ReadDataFromBlock(PedType_Load);
	
	#undef LoadSaveDataBlock
	#undef ReadDataFromBlock
	
	FrontendPS2_AfterLoadingGame(); // rouz edit (Claude)
	
	MemoryCard_CloseMemCardFile(mc, file);
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	if ( oldLang != FrontendPS2_GetPrefsLanguage() )
	{
		Text_Unload(&TheText);
		Text_Load(&TheText);
	}
	
	mc->JustLoadedDontFadeInYet = true;
	mc->StillToFadeOut = true;
	
	TheScripts_Process();
	
	printf("Game sucessfully loaded \n");
	
	return RES_SUCCESS;
}

int32
MemoryCard_CheckCardInserted(CMemoryCard *mc, int32 cardID)
{
#if defined(PS2)
	int cmd  = sceMcFuncNoCardInfo;
	int type = sceMcTypeNoCard;
	
	Timer_Stop();
	
	while ( sceMcGetInfo(mc->Cards[cardID].port, 0, &type, 0, 0) != sceMcResSucceed )
		;
	
	int result;
	sceMcSync(0, &cmd, &result);
	
	if ( type == sceMcTypePS2 )
	{
		if ( result == sceMcResChangedCard || result == sceMcResSucceed )
		{
			mc->nError = NO_ERR_SUCCESS;
			return mc->nError;
		}
		else if ( result == sceMcResNoFormat )
		{
			mc->nError = ERR_NOFORMAT;
			return mc->nError;
		}
	}
	
	printf("Memory card %i not present\n", cardID);
	
	mc->nError = ERR_NONE;
	return mc->nError;
#else
	mc->nError = NO_ERR_SUCCESS;
	return mc->nError;
#endif
}

int32
MemoryCard_PopulateCardFlags(CMemoryCard *mc, int32 cardID, bool bSlotFlag, bool bTypeFlag, bool bFreeFlag, bool bFormatFlag)
{
#if defined(PS2)
	int cmd = sceMcFuncNoCardInfo;
	int type = sceMcTypeNoCard;
	int free = 0;
	int format = 0;
	
	Timer_Stop();
	
	mc->Cards[cardID].type = 0;
	mc->Cards[cardID].free = 0;
	mc->Cards[cardID].format = 0;
	
	while ( sceMcGetInfo(mc->Cards[cardID].port, 0, &type, &free, &format) != sceMcResSucceed )
		;
	
	int result;
	sceMcSync(0, &cmd, &result);
	
	if ( type == sceMcTypePS2 )
	{
		if ( result == sceMcResChangedCard || result == sceMcResSucceed )
		{
			if ( bSlotFlag )
				mc->Cards[cardID].slot = 0;
			
			//if ( bTypeFlag )
				mc->Cards[cardID].type = type;
			
			if ( bFreeFlag )
				mc->Cards[cardID].free = free;
			
			if ( bFormatFlag )
				mc->Cards[cardID].format = format;
			
			printf("Memory card %i present\n", cardID);
			
			mc->nError = NO_ERR_SUCCESS;
			return mc->nError;
		}
		else if ( result == sceMcResNoFormat )
		{
			mc->nError = ERR_NOFORMAT;
			return mc->nError;
		}
	}
	
	printf("Memory card %i not present\n", cardID);
	
	mc->nError = ERR_NONE;
	return mc->nError;
#else
	Timer_Stop();
	
	mc->Cards[cardID].type = 0;
	mc->Cards[cardID].free = 0;
	mc->Cards[cardID].format = 0;
	
	if ( bSlotFlag )
		mc->Cards[cardID].slot = 0;
			
	//if ( bTypeFlag )
		mc->Cards[cardID].type = 0;
			
	if ( bFreeFlag )
		mc->Cards[cardID].free = 1024 * 1024 * 4;
			
	if ( bFormatFlag )
		mc->Cards[cardID].format = 0;
	
	printf("Memory card %i present\n", cardID);
	
	mc->nError = NO_ERR_SUCCESS;
	return mc->nError;
#endif
}

int32
MemoryCard_FormatCard(CMemoryCard *mc, int32 cardID)
{
	Timer_Stop();
	
#if defined(PS2)
	int cmd = sceMcFuncNoFormat;
	
	int32 r = MemoryCard_CheckCardInserted(mc, cardID);
	if ( r == NO_ERR_SUCCESS )
	{
		while ( sceMcFormat(mc->Cards[cardID].port, 0) != sceMcResSucceed )
			;
		
		int result;
		sceMcSync(0, &cmd, &result);
		
		if ( result < sceMcResSucceed )
		{
			printf("Memory card %i could not be formatted\n", cardID);
			
			mc->nError = ERR_FORMATFAILED;
			return mc->nError;
		}
		
		printf("Memory card %i present and formatted\n", cardID);
			
		mc->nError = NO_ERR_SUCCESS;
		return mc->nError;
	}

	return r;
#else
	printf("Memory card %i present and formatted\n", cardID);

	mc->nError = NO_ERR_SUCCESS;
	return mc->nError;
#endif
}

int32
MemoryCard_PopulateFileTable(CMemoryCard *mc, int32 cardID)
{
	Timer_Stop();
	
#if defined (PS2)
	int cmd = sceMcFuncNoGetDir;
	
	MemoryCard_ClearFileTableBuffer(mc, cardID);
	
	while ( sceMcGetDir(mc->Cards[cardID].port, 0, "*", 0, ARRAY_SIZE(mc->Cards[cardID].table), mc->Cards[cardID].table) != sceMcResSucceed )
		;
		
	int result;
	sceMcSync(0, &cmd, &result);
	
	if ( result >= sceMcResSucceed )
	{
		printf("Memory card %i present PopulateFileTables function successfull \n", cardID);
		
		mc->nError = NO_ERR_SUCCESS;
		return mc->nError;
	}
	
	if ( result == sceMcResNoFormat )
	{
		printf("Memory card %i PopulateFileTables function successfull. MemoryCard not Formatted  \n", cardID);
		
		mc->nError = ERR_NOFORMAT;
		return mc->nError;
	}
	
	if ( result == sceMcResNoEntry )
	{
		printf("Memory card %i  PopulateFileTables function unsuccessfull. Path does not exist  \n", cardID);
		
		mc->nError = ERR_FILETABLENOENTRY;
		return mc->nError;
	}
	
	printf("Memory card %i not Present\n", cardID);
		
	mc->nError = ERR_NONE;
	return mc->nError;
#else
	MemoryCard_ClearFileTableBuffer(mc, cardID);

	char path[512];
	sprintf(path, "%s\\%s\\%s\\*", PCCardsPath, PCCardDir[cardID], CardCurDir[cardID]);
	
	memset(mc->Cards[cardID].table, 0, sizeof(mc->Cards[cardID].table));
	WIN32_FIND_DATA fd; HANDLE hFind; int32 num = 0;
	if ( (hFind = FindFirstFile(path, &fd)) == INVALID_HANDLE_VALUE )
	{
		printf("Memory card %i not Present\n", cardID);
		mc->nError = ERR_NONE;
		return mc->nError;
	}
	do
	{
		SYSTEMTIME st;
		FileTimeToSystemTime(&fd.ftCreationTime, &st);
		mc->Cards[cardID].table[num]._Create.Sec = st.wSecond;mc->Cards[cardID].table[num]._Create.Min = st.wMinute;mc->Cards[cardID].table[num]._Create.Hour = st.wHour;mc->Cards[cardID].table[num]._Create.Day = st.wDay;mc->Cards[cardID].table[num]._Create.Month = st.wMonth;mc->Cards[cardID].table[num]._Create.Year = st.wYear;
		FileTimeToSystemTime(&fd.ftLastWriteTime, &st);
		mc->Cards[cardID].table[num]._Modify.Sec = st.wSecond;mc->Cards[cardID].table[num]._Modify.Min = st.wMinute;mc->Cards[cardID].table[num]._Modify.Hour = st.wHour;mc->Cards[cardID].table[num]._Modify.Day = st.wDay;mc->Cards[cardID].table[num]._Modify.Month = st.wMonth;mc->Cards[cardID].table[num]._Modify.Year = st.wYear;
		mc->Cards[cardID].table[num].FileSizeByte = fd.nFileSizeLow;
		strncpy((char *)mc->Cards[cardID].table[num].EntryName, fd.cFileName, sizeof(mc->Cards[cardID].table[num].EntryName) - 1);
		num++;
	} while( FindNextFile(hFind, &fd) && num < ARRAY_SIZE(mc->Cards[cardID].table) );
	FindClose(hFind);
	
	//todo errors
	
	printf("Memory card %i present PopulateFileTables function successfull \n", cardID);

	mc->nError = NO_ERR_SUCCESS;
	return mc->nError;
#endif
}

int32
MemoryCard_CreateRootDirectory(CMemoryCard *mc, int32 cardID)
{
	Timer_Stop();
#if defined(PS2)
	int cmd = sceMcFuncNoMkdir;
	
	while ( sceMcMkdir(mc->Cards[cardID].port, 0, mc->Cards[cardID].dir) != sceMcResSucceed )
		;
	
	int result;
	sceMcSync(0, &cmd, &result);
	
	if ( result == sceMcResSucceed )
	{
		printf("Memory card %i present. RootDirectory Created\n", cardID);
		
		mc->nError = NO_ERR_SUCCESS;
		return mc->nError;
	}
	
	if ( result == sceMcResNoFormat )
	{
		printf("Memory card %i RootDirectory not created card unformatted\n", cardID);
		
		mc->nError = ERR_NOFORMAT;
		return mc->nError;
	}
	
	if ( result == sceMcResFullDevice )
	{
		printf("Memory card %i RootDirectory not created due to insufficient memory card capacity\n", cardID);
		
		mc->nError = ERR_DIRFULLDEVICE;
		return mc->nError;
	}
	
	if ( result == sceMcResNoEntry )
	{
		printf("Memory card %i RootDirectory not created due to problem with pathname\n", cardID);
		
		mc->nError = ERR_DIRBADENTRY;
		return mc->nError;
	}
	
	printf("Memory card %i not present so RootDirectory not created \n", cardID);
		
	mc->nError = ERR_NONE;
	return mc->nError;
#else
	char path[512];
	sprintf(path, "%s\\%s\\%s", PCCardsPath, PCCardDir[cardID], mc->Cards[cardID].dir);
	_psCreateFolder(path);
	
	printf("Memory card %i present. RootDirectory Created\n", cardID);

	mc->nError = NO_ERR_SUCCESS;
	return mc->nError;	
#endif
}

int32
MemoryCard_ChangeDirectory(CMemoryCard *mc, int32 cardID, char *dir)
{
	Timer_Stop();
	
#if defined(PS2)
	int cmd = sceMcFuncNoChDir;
	
	while ( sceMcChdir(mc->Cards[cardID].port, 0, dir, 0) != sceMcResSucceed )
		;
	
	int result;
	sceMcSync(0, &cmd, &result);
	
	if ( result == sceMcResSucceed )
	{
		printf("Memory Card %i. Changed to the directory %s \n", cardID, dir);
		
		mc->nError = NO_ERR_SUCCESS;
		return mc->nError;
	}
	
	if ( result == sceMcResNoFormat )
	{
		printf("Memory card %i. Couldn't change to the directory %s. MemoryCard not Formatted  \n", cardID, dir);
		
		mc->nError = ERR_NOFORMAT;
		return mc->nError;
	}
	
	if ( result == sceMcResNoEntry )
	{
		printf("Memory card %i  Couldn't change to the directory %s. Path does not exist  \n", cardID, dir);
		
		mc->nError = ERR_DIRNOENTRY;
		return mc->nError;
	}
	
	printf("Memory card %i not Present. So could not change to directory %s.\n", cardID, dir);
	
	mc->nError = ERR_NONE;
	return mc->nError;
#else
	
	if ( !strcmp(dir, "/" ) )
	{
		strncpy(CardCurDir[cardID], dir, sizeof(CardCurDir[cardID]) - 1);
		printf("Memory Card %i. Changed to the directory %s \n", cardID, dir);
		mc->nError = NO_ERR_SUCCESS;
		return mc->nError;
	}

	char path[512];
	sprintf(path, "%s\\%s\\%s", PCCardsPath, PCCardDir[cardID], dir);
	
	WIN32_FIND_DATA fd; HANDLE hFind;
	if ( (hFind = FindFirstFile(path, &fd)) == INVALID_HANDLE_VALUE )
	{
		printf("Memory card %i  Couldn't change to the directory %s. Path does not exist  \n", cardID, dir);
		
		mc->nError = ERR_DIRNOENTRY;
		return mc->nError;
	}

	FindClose(hFind);

	strncpy(CardCurDir[cardID], dir, sizeof(CardCurDir[cardID]) - 1);
	printf("Memory Card %i. Changed to the directory %s \n", cardID, dir);
	mc->nError = NO_ERR_SUCCESS;
	return mc->nError;
#endif
}

int32
MemoryCard_CreateIconFiles(CMemoryCard *mc, int32 cardID, char *icon_one, char *icon_two, char *icon_three)
{
#if defined(PS2)
	sceMcIconSys icon;
	static sceVu0IVECTOR bgcolor[4] = {
		{ 0x80,    0,    0, 0 },
		{    0, 0x80,    0, 0 },
		{    0,    0, 0x80, 0 },
		{ 0x80, 0x80, 0x80, 0 },
	};
	static sceVu0FVECTOR lightdir[3] = {
		{ 0.5, 0.5, 0.5, 0.0 },
		{ 0.0,-0.4,-0.1, 0.0 },
		{-0.5,-0.5, 0.5, 0.0 },
	};
	static sceVu0FVECTOR lightcol[3] = {
		{ 0.48, 0.48, 0.03, 0.00 },
		{ 0.50, 0.33, 0.20, 0.00 },
		{ 0.14, 0.14, 0.38, 0.00 },
	};
	static sceVu0FVECTOR ambient = { 0.50, 0.50, 0.50, 0.00 };
	char head[8]  = "PS2D";
	char title[8] = "GTA3";
	
	memset(&icon, 0, sizeof(icon));
	
	memcpy(icon.BgColor,    bgcolor,  sizeof(bgcolor));
	memcpy(icon.LightDir,   lightdir, sizeof(lightdir));
	memcpy(icon.LightColor, lightcol, sizeof(lightcol));
	memcpy(icon.Ambient,    ambient,  sizeof(ambient));
	
	icon.OffsLF = 24;
	icon.TransRate = 0x60;
	
	unsigned short *titleName = (unsigned short *)icon.TitleName;
	
	uint32 titlec = 0;
	while ( titlec < strlen(title) )
	{
		unsigned short sjis = Ascii2Sjis(title[titlec]);
		titleName[titlec] = (sjis << 8) | (sjis >> 8);
		titlec++;
	}
	
	titleName[titlec] = L'\0';

	char icon1[80];
	char icon2[80];
	char icon3[80];
	
	strncpy(icon1, icon_one,   sizeof(icon1) - 1);
	strncpy(icon2, icon_two,   sizeof(icon2) - 1);
	strncpy(icon3, icon_three, sizeof(icon3) - 1);
	
	strncpy((char *)icon.FnameView, icon1, sizeof(icon.FnameView) - 1);
	strncpy((char *)icon.FnameCopy, icon2, sizeof(icon.FnameCopy) - 1);
	strncpy((char *)icon.FnameDel,  icon3, sizeof(icon.FnameDel) - 1);
	strncpy((char *)icon.Head, head, sizeof(icon.Head));
	
	int32 iconFile = MemoryCard_CreateMemCardFileReadWrite(mc, mc->Cards[cardID].port, "icon.sys");
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	MemoryCard_WritetoMemCard(mc, iconFile, &icon, sizeof(icon));
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	MemoryCard_CloseMemCardFile(mc, iconFile);
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	if ( MemoryCard_LoadIconFiles(mc, mc->Cards[cardID].port, icon_one, icon_two, icon_three) == RES_SUCCESS )
	{
		printf("All Icon files Created and loaded. \n");
		return RES_SUCCESS;
	}
	
	printf("Could not load all the icon files \n");
	
	return RES_FAILED;
#else
	return RES_SUCCESS;
#endif
}

int32
MemoryCard_LoadIconFiles(CMemoryCard *mc, int32 cardID, char *icon_one, char *icon_two, char *icon_three)
{
#if defined(PS2)
	const uint32 size = 50968;
	uint8 *data = (uint8*)malloc(size); // rouz edit (ChatGPT)
	
	char icon1_path[80];
	char icon2_path[80];
	char icon3_path[80];
	char icon1[32];
	char icon2[32];
	char icon3[32];
	
	strncpy(icon1, icon_one, sizeof(icon1) - 1);
	strncpy(icon2, icon_two, sizeof(icon2) - 1);
	strncpy(icon3, icon_three, sizeof(icon3) - 1);
	
	int hostlen = strlen(HostFileLocationOfIcons);

	strncpy(icon1_path, HostFileLocationOfIcons, sizeof(icon1_path) - 1);
	strncpy(icon2_path, HostFileLocationOfIcons, sizeof(icon2_path) - 1);
	strncpy(icon3_path, HostFileLocationOfIcons, sizeof(icon3_path) - 1);
	
	strncpy(icon1_path+hostlen, icon_one,   sizeof(icon1_path) - 1 - hostlen);
	strncpy(icon2_path+hostlen, icon_two,   sizeof(icon2_path) - 1 - hostlen);
	strncpy(icon3_path+hostlen, icon_three, sizeof(icon3_path) - 1 - hostlen);
	
	// ico1 copy
	int32 ico1file = FileMgr_OpenFileDefault(icon1_path);
	FileMgr_Read(ico1file, (char *)data, size);
	FileMgr_CloseFile(ico1file);
	
	int32 ico1mc = MemoryCard_CreateMemCardFileReadWrite(mc, mc->Cards[cardID].port, icon1);
	
	if ( mc->nError != NO_ERR_SUCCESS )
	{
		free(data); // rouz edit (ChatGPT)
		return RES_FAILED;
	}
	
	MemoryCard_WritetoMemCard(mc, ico1mc, data, size);
	
	if ( mc->nError != NO_ERR_SUCCESS )
	{
		free(data); // rouz edit (ChatGPT)
		return RES_FAILED;
	}
	
	MemoryCard_CloseMemCardFile(mc, ico1mc);
	
	if ( mc->nError != NO_ERR_SUCCESS )
	{
		free(data); // rouz edit (ChatGPT)
		return RES_FAILED;
	}
	
	// ico2 copy
	int32 ico2file = FileMgr_OpenFileDefault(icon2_path);
	FileMgr_Read(ico2file, (char *)data, size);
	FileMgr_CloseFile(ico2file);
	
	int32 ico2mc = MemoryCard_CreateMemCardFileReadWrite(mc, mc->Cards[cardID].port, icon2);
	
	if ( mc->nError != NO_ERR_SUCCESS )
	{
		free(data); // rouz edit (ChatGPT)
		return RES_FAILED;
	}
	
	MemoryCard_WritetoMemCard(mc, ico2mc, data, size);
	
	if ( mc->nError != NO_ERR_SUCCESS )
	{
		free(data); // rouz edit (ChatGPT)
		return RES_FAILED;
	}
	
	MemoryCard_CloseMemCardFile(mc, ico2mc);
	
	if ( mc->nError != NO_ERR_SUCCESS )
	{
		free(data); // rouz edit (ChatGPT)
		return RES_FAILED;
	}
	
	// ico3 copy
	int32 ico3file = FileMgr_OpenFileDefault(icon3_path);
	FileMgr_Read(ico3file, (char *)data, size);
	FileMgr_CloseFile(ico3file);
	
	int32 ico3mc = MemoryCard_CreateMemCardFileReadWrite(mc, mc->Cards[cardID].port, icon3);
	
	if ( mc->nError != NO_ERR_SUCCESS )
	{
		free(data); // rouz edit (ChatGPT)
		return RES_FAILED;
	}
	
	MemoryCard_WritetoMemCard(mc, ico3mc, data, size);
	
	if ( mc->nError != NO_ERR_SUCCESS )
	{
		free(data); // rouz edit (ChatGPT)
		return RES_FAILED;
	}
	
	MemoryCard_CloseMemCardFile(mc, ico3mc);
	
	if ( mc->nError != NO_ERR_SUCCESS )
	{
		free(data); // rouz edit (ChatGPT)
		return RES_FAILED;
	}
	
	free(data); // rouz edit (ChatGPT)
	
	return RES_SUCCESS;
#else
	return RES_SUCCESS;
#endif
}

int32
MemoryCard_CloseMemCardFile(CMemoryCard *mc, int32 file)
{
	Timer_Stop();
	
#if defined(PS2)
	int cmd = sceMcFuncNoClose;
	
	while ( sceMcClose(file) != sceMcResSucceed )
		;
	
	int result;
	sceMcSync(0, &cmd, &result);
	
	if ( result == sceMcResSucceed )
	{
		printf("File %i closed\n", file);
	
		mc->nError = NO_ERR_SUCCESS;
		return mc->nError;
	}
	
	if ( result == sceMcResNoFormat )
	{
		printf("Memory Card is Unformatted");
	
		mc->nError = ERR_NOFORMAT;
		return mc->nError;
	}
	
	if ( result == sceMcResNoEntry )
	{
		printf("Memory Card File Handle %i has not been opened", file);
	
		mc->nError = ERR_OPENNOENTRY;
		return mc->nError;
	}
	
	mc->nError = ERR_NONE;
	return mc->nError;
#else
	FileMgr_CloseFile(file);
	printf("File %i closed\n", file);
	
	mc->nError = NO_ERR_SUCCESS;
	return mc->nError;	
#endif
}

int32
MemoryCard_CreateMemCardFileReadWrite(CMemoryCard *mc, int32 cardID, char *filename)
{
	Timer_Stop();
	
#if defined(PS2)
	int cmd = sceMcFuncNoOpen;
	
	char buff[255];
	
	strncpy(buff, filename, sizeof(buff));
	
	while ( sceMcOpen(mc->Cards[cardID].port, 0, buff, SCE_RDWR|SCE_CREAT) != sceMcResSucceed )
		;
	
	int result;
	sceMcSync(0, &cmd, &result);
	
	if ( result >= sceMcResSucceed )
	{
		printf("%s File Created for MemoryCard. Its File handle is %i. \n", buff, result);
	
		mc->nError = NO_ERR_SUCCESS;
		return result;
	}
	
	if ( result == sceMcResNoFormat )
	{
		mc->nError = ERR_NOFORMAT;
		return mc->nError;
	}
	
	if ( result == sceMcResFullDevice )
	{
		mc->nError = ERR_FILEFULLDEVICE;
		return mc->nError;
	}
	
	if ( result == sceMcResNoEntry )
	{
		mc->nError = ERR_FILENOPATHENTRY;
		return mc->nError;
	}
	
	if ( result == sceMcResDeniedPermit )
	{
		mc->nError = ERR_FILEDENIED;
		return mc->nError;
	}
	
	if ( result == sceMcResUpLimitHandle )
	{
		mc->nError = ERR_FILEUPLIMIT;
		return mc->nError;
	}
	
	printf("File %s not created on memory card.\n", buff);
	
	return ERR_NONE;
#else
	char path[512];
	sprintf(path, "%s\\%s\\%s\\%s", PCCardsPath, PCCardDir[cardID], CardCurDir[cardID], filename);
	int32 file = FileMgr_OpenFile(path, "wb+");
	if (file == 0)
	{
		sprintf(path, "%s\\%s\\%s", PCCardsPath, PCCardDir[cardID], filename);
		file = FileMgr_OpenFile(path, "wb+");
	}

	if ( file )
	{
		printf("%s File Created for MemoryCard. Its File handle is %i. \n", filename, file);
		mc->nError = NO_ERR_SUCCESS;
		return file;
	}
	
	printf("File %s not created on memory card.\n", path);
	
	mc->nError = ERR_NONE;
	return 0;
#endif
}

int32
MemoryCard_OpenMemCardFileForReading(CMemoryCard *mc, int32 cardID, char *filename)
{
	Timer_Stop();
	
#if defined(PS2)
	int cmd = sceMcFuncNoOpen;
	
	char buff[255];
	
	strncpy(buff, filename, sizeof(buff));
	
	while ( sceMcOpen(mc->Cards[cardID].port, 0, buff, SCE_RDONLY) != sceMcResSucceed )
		;
	
	int result;
	sceMcSync(0, &cmd, &result);
	
	if ( result >= sceMcResSucceed )
	{
		printf("%s File Created for MemoryCard. Its File handle is %i. \n", buff, result);
	
		mc->nError = NO_ERR_SUCCESS;
		return result;
	}
	
	if ( result == sceMcResNoFormat )
	{
		mc->nError = ERR_NOFORMAT;
		return mc->nError;
	}
	
	if ( result == sceMcResFullDevice )
	{
		mc->nError = ERR_FILEFULLDEVICE;
		return mc->nError;
	}
	
	if ( result == sceMcResNoEntry )
	{
		mc->nError = ERR_FILENOPATHENTRY;
		return mc->nError;
	}
	
	if ( result == sceMcResDeniedPermit )
	{
		mc->nError = ERR_FILEDENIED;
		return mc->nError;
	}
	
	if ( result == sceMcResUpLimitHandle )
	{
		mc->nError = ERR_FILEUPLIMIT;
		return mc->nError;
	}
	
	printf("File %s not created on memory card.\n", buff);
	mc->nError = ERR_NONE;
	return mc->nError;
#else	
	char path[512];
	sprintf(path, "%s\\%s\\%s\\%s", PCCardsPath, PCCardDir[cardID], CardCurDir[cardID], filename);
	int32 file = FileMgr_OpenFile(path, "rb");
	if (file == 0)
	{
		sprintf(path, "%s\\%s\\%s", PCCardsPath, PCCardDir[cardID], filename);
		file = FileMgr_OpenFile(path, "rb");
	}

	if ( file )
	{
		printf("%s File Created for MemoryCard. Its File handle is %i. \n", filename, file);
		mc->nError = NO_ERR_SUCCESS;
		return file;
	}
	
	printf("File %s not created on memory card.\n", path);
	mc->nError = ERR_NONE;
	return 0;
#endif
}

int32
MemoryCard_ReadFromMemCard(CMemoryCard *mc, int32 file, void *buff, int32 size)
{
	Timer_Stop();
	
#if defined(PS2)
	int cmd = sceMcFuncNoRead;
	
	while ( sceMcRead(file, buff, size) != sceMcResSucceed )
		;
	
	int result;
	sceMcSync(0, &cmd, &result);
	
	if ( result >= sceMcResSucceed )
	{
		if ( size >= result )
		{
			printf("%i Bytes Read for Filehandle %i \n", result, file);
			
			mc->nError = NO_ERR_SUCCESS;
			return result;
		}
	}
	
	if ( result == sceMcResNoFormat )
	{
		mc->nError = ERR_NOFORMAT;
		return mc->nError;
	}
	
	if ( result == sceMcResNoEntry )
	{
		mc->nError = ERR_READNOENTRY;
		return mc->nError;
	}
	
	if ( result == sceMcResDeniedPermit )
	{
		mc->nError = ERR_READDENIED;
		return mc->nError;
	}
	
	printf("No Bytes Read for Filehandle %i \n", file);
			
	mc->nError = ERR_NONE;
	return result;
#else		
	int32 s = FileMgr_Read(file, (const char *)buff, size);
	if ( s == size )
	{
		printf("%i Bytes Read for Filehandle %i \n", s, file);
		
		mc->nError = NO_ERR_SUCCESS;
		return s;
	}
	
	printf("No Bytes Read for Filehandle %i \n", file);
	
	mc->nError = ERR_NONE;
	return s;
#endif
}

int32
MemoryCard_DeleteMemoryCardFile(CMemoryCard *mc, int32 cardID, char *filename)
{
	Timer_Stop();
	
#if defined(PS2)
	int cmd = sceMcFuncNoDelete;
	
	while ( sceMcDelete(mc->Cards[cardID].port, 0, filename) != sceMcResSucceed )
		;
	
	int result;
	sceMcSync(0, &cmd, &result);
	
	if ( result == sceMcResSucceed )
	{
		printf("Memory Card %i, %s NO_ERR_SUCCESSfully deleted", cardID, filename);
			
		mc->nError = NO_ERR_SUCCESS;
		return mc->nError;
	}
	
	if ( result == sceMcResNoFormat )
	{
		printf("Memory Card %i, %s not deleted as memory Card is unformatted", cardID, filename);
			
		mc->nError = ERR_NOFORMAT;
		return mc->nError;
	}
	
	if ( result == sceMcResNoEntry )
	{
		printf("Memory Card %i, %s attempt made to delete non existing file", cardID, filename);
			
		mc->nError = ERR_DELETENOENTRY;
		return mc->nError;
	}
	
	if ( result == sceMcResDeniedPermit )
	{
		printf("Memory Card %i, %s not deleted as file is in use or write protected", cardID, filename);
		
		mc->nError = ERR_DELETEDENIED;
		return mc->nError;
	}
	
	if ( result == sceMcResNotEmpty )
	{
		printf("Memory Card %i, %s not deleted. Entries remain in subdirectory", cardID, filename);
		
		mc->nError = ERR_DELETEFAILED;
		return mc->nError;
	}
	
	mc->nError = ERR_NONE;
	return mc->nError;
#else
	char path[512];
	sprintf(path, "%s\\%s\\%s\\%s", PCCardsPath, PCCardDir[cardID], CardCurDir[cardID], filename);
	int32 file = FileMgr_OpenFile(path, "rb");
	if (file == 0)
	{
		sprintf(path, "%s\\%s\\%s", PCCardsPath, PCCardDir[cardID], filename);
		file = FileMgr_OpenFile(path, "rb");
	}

	if ( file )
	{
		FileMgr_CloseFile(file);
		
		DeleteFile(path);
		
		printf("Memory Card %i, %s NO_ERR_SUCCESSfully deleted", cardID, filename);
		
		mc->nError = NO_ERR_SUCCESS;
		return mc->nError;
	}
	
	printf("Memory Card %i, %s attempt made to delete non existing file", cardID, filename);
	mc->nError = ERR_DELETENOENTRY;
		
	//mc->nError = ERR_NONE;
	return mc->nError;
		
#endif
}

void
MemoryCard_PopulateErrorMessage(CMemoryCard *mc)
{
	switch ( mc->nError )
	{
		case ERR_WRITEFULLDEVICE:
		case ERR_DIRFULLDEVICE:
			mc->pErrorMsg = Text_Get(&TheText,"SLONDR"); break; // Insufficient space to save. Please insert a Memory Card (PS2) with at least 500KB of free space available into MEMORY CARD slot 1.
		case ERR_FORMATFAILED:
			mc->pErrorMsg = Text_Get(&TheText,"SLONFM"); break; // Error formatting Memory Card (PS2) in MEMORY CARD slot 1.
		case ERR_SAVEFAILED:
			mc->pErrorMsg = Text_Get(&TheText,"SLNSP");  break; // Insufficient space to save. Please insert a Memory Card (PS2) with at least 200KB of free space available into MEMORY CARD slot 1.
		case ERR_DELETEDENIED:
		case ERR_NOFORMAT:
			mc->pErrorMsg = Text_Get(&TheText,"SLONNF"); break; // Memory Card (PS2) in MEMORY CARD slot 1 is unformatted.
		case ERR_NONE:
			mc->pErrorMsg = Text_Get(&TheText,"SLONNO"); break; // No Memory Card (PS2) in MEMORY CARD slot 1.
	}
}

int32
MemoryCard_WritetoMemCard(CMemoryCard *mc, int32 file, void *buff, int32 size)
{
#if defined(PS2)
	int cmd = sceMcFuncNoWrite;
	int result = sceMcResSucceed;
	int result1 = sceMcResSucceed;
	
	Timer_Stop();
	
	while ( sceMcWrite(file, buff, size) != sceMcResSucceed )
		;
	
	sceMcSync(0, &cmd, &result);
	
	if ( result == sceMcResNoFormat )
	{
		printf("No Bytes written for Filehandle %i \n", file);
		
		mc->nError = ERR_NOFORMAT;
		return mc->nError;
	}
	
	if ( result == sceMcResFullDevice )
	{
		printf("No Bytes written for Filehandle %i \n", file);
		
		mc->nError = ERR_WRITEFULLDEVICE;
		return mc->nError;
	}
	
	if ( result == sceMcResNoEntry )
	{
		printf("No Bytes written for Filehandle %i \n", file);
		
		mc->nError = ERR_WRITENOENTRY;
		return mc->nError;
	}
	
	if ( result == sceMcResDeniedPermit )
	{
		printf("No Bytes written for Filehandle %i \n", file);
		
		mc->nError = ERR_WRITEDENIED;
		return mc->nError;
	}
	
	if ( result == sceMcResFailReplace )
	{
		printf("No Bytes written for Filehandle %i \n", file);
		
		mc->nError = ERR_WRITEFAILED;
		return mc->nError;
	}
	
	if ( result <= -10 )
	{
		printf("No Bytes written for Filehandle %i \n", file);
		
		mc->nError = ERR_NONE;
		return mc->nError;
	}
	
	cmd = sceMcFuncNoFlush;
	
	while ( sceMcFlush(file) != sceMcResSucceed )
		;
	
	sceMcSync(0, &cmd, &result1);
	
	if ( result1 == sceMcResNoFormat )
	{
		printf("No Bytes written for Filehandle %i \n", file);
		
		mc->nError = ERR_NOFORMAT;
		return mc->nError;
	}
	
	if ( result1 == sceMcResNoEntry )
	{
		printf("No Bytes written for Filehandle %i \n", file);
		
		mc->nError = ERR_FLUSHNOENTRY;
		return mc->nError;
	}
	
	if ( result1 <= -10 )
	{
		printf("No Bytes written for Filehandle %i \n", file);
		
		mc->nError = ERR_NONE;
		return mc->nError;
	}
	
	if ( result > 0 && result1 == sceMcResSucceed )
	{
		printf("%i Bytes written for Filehandle %i \n", result, file);
	}
	else if ( result == sceMcResSucceed && result1 == sceMcResSucceed )
	{
		printf("Filehandle %i was flushed\n", file);
	}
	
	mc->nError = NO_ERR_SUCCESS;
	return mc->nError;
#else
	Timer_Stop();

	int32 s = FileMgr_Write(file, (const char *)buff, size);
	if ( s == size )
	{
		printf("%i Bytes written for Filehandle %i \n", s, file);
		mc->nError = NO_ERR_SUCCESS;
		return s;
	}
	
	mc->nError = ERR_NONE;
	return s;
#endif
}

static inline void
MakeSpaceForSizeInBufferPointer(uint8 **presize, uint8 **buf, uint8 **postsize) // rouz edit (Claude)
{
	*presize = *buf;
	*buf += sizeof(uint32);
	*postsize = *buf;
}

static inline void
CopySizeAndPreparePointer(uint8 **buf, uint8 **postbuf, uint8 **postbuf2, uint32 *unused, uint32 *size) // rouz edit (Claude)
{
	memcpy(*buf, size, sizeof(*size));
	*size = align4bytes(*size);
	*postbuf2 += *size;
	*postbuf = *postbuf2;
}

bool
MemoryCard_SaveGame(CMemoryCard *mc)
{
	uint32 saveSize = 0;
	uint32 totalSize = 0;
	
	mc->CurrentCard = CARD_ONE;
	
	CheckSum = 0;
	
	GameLogic_PassTime(360);
	CPlayerPed *ped = FindPlayerPed();
	PLAYER(ped)->m_fCurrentStamina = PLAYER(ped)->m_fMaxStamina; // rouz edit (Claude)
	Game_TidyUpMemory(true, false);
	
	saveSize = SAVE_FILE_SIZE;
	int32 minfree = 198;
	
	MemoryCard_PopulateCardFlags(mc, mc->CurrentCard, false, false, true, false);
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return false;
	
	minfree += MemoryCard_GetClusterAmountForFileCreation(mc, mc->CurrentCard);
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return false;
	
	if ( mc->Cards[mc->CurrentCard].free < 200 )
	{
		Timer_Update();
		uint32 startTime = Timer_GetTimeInMillisecondsPauseMode();
		
		while ( Timer_GetTimeInMillisecondsPauseMode()-startTime < 1250 )
		{
			for ( int32 i = 0; i < 1000; i++ )
				powf(3.33f, 3.444f);
			
			Timer_Update();
		}
			
		mc->nError = ERR_SAVEFAILED;
		return false;
	}
	
	if ( mc->Cards[mc->CurrentCard].free < minfree )
	{
		Timer_Update();
		uint32 startTime = Timer_GetTimeInMillisecondsPauseMode();
		
		while ( Timer_GetTimeInMillisecondsPauseMode()-startTime < 1250 )
		{
			for ( int32 i = 0; i < 1000; i++ )
				powf(3.33f, 3.444f);
			
			Timer_Update();
		}
			
		mc->nError = ERR_SAVEFAILED;
		return false;
	}
	
	uint32 size;
	uint8 *buf = work_buff;
	uint32 reserved = 0;
	
	int32 file = MemoryCard_CreateMemCardFileReadWrite(mc, mc->CurrentCard, mc->ValidSaveName);
	
	if ( mc->nError != NO_ERR_SUCCESS )
	{
		strncpy(mc->SaveFileNameJustSaved, mc->ValidSaveName, sizeof(mc->SaveFileNameJustSaved) - 1);
		return false;
	}
	
	WriteDataToBufferPointer(buf, saveSize);
	WriteDataToBufferPointer(buf, Game_currLevel);
	WriteDataToBufferPointer(buf, Camera_GetPositionPtr()->x);
	WriteDataToBufferPointer(buf, Camera_GetPositionPtr()->y);
	WriteDataToBufferPointer(buf, Camera_GetPositionPtr()->z);
	WriteDataToBufferPointer(buf, Clock_millisecondsPerMinute);
	WriteDataToBufferPointer(buf, Clock_lastTick);
	WriteDataToBufferPointer(buf, Clock_hours);
	WriteDataToBufferPointer(buf, Clock_minutes);
	WriteDataToBufferPointer(buf, *Pad_GetModePtr(Pad_GetPad(0)));
	WriteDataToBufferPointer(buf, Timer_timeMs);
	WriteDataToBufferPointer(buf, Timer_timeScale);
	WriteDataToBufferPointer(buf, Timer_timeStep);
	WriteDataToBufferPointer(buf, Timer_nonClippedTimeStep);
	WriteDataToBufferPointer(buf, Timer_frameCounter);
	WriteDataToBufferPointer(buf, TimeStep_timeStep);
	WriteDataToBufferPointer(buf, TimeStep_framesPerUpdate);
	WriteDataToBufferPointer(buf, TimeStep_timeScale);
	WriteDataToBufferPointer(buf, Weather_OldWeatherType);
	WriteDataToBufferPointer(buf, Weather_NewWeatherType);
	WriteDataToBufferPointer(buf, Weather_ForcedWeatherType);
	WriteDataToBufferPointer(buf, Weather_InterpolationValue);
	FrontendPS2_WriteSavedPrefs(&buf); // rouz edit (Claude)
	WriteDataToBufferPointer(buf, *Pad_GetModePtr(Pad_GetPad(0)));
#ifdef PS2
	WriteDataToBufferPointer(buf, BlurOn);
#else
	// Use the complete C motion-blur owner and its live shared state
	WriteDataToBufferPointer(buf, MBlur_BlurOn);
#endif
	WriteDataToBufferPointer(buf, mc->CompileDateAndTime.m_nSecond);
	WriteDataToBufferPointer(buf, mc->CompileDateAndTime.m_nMinute);
	WriteDataToBufferPointer(buf, mc->CompileDateAndTime.m_nHour);
	WriteDataToBufferPointer(buf, mc->CompileDateAndTime.m_nDay);
	WriteDataToBufferPointer(buf, mc->CompileDateAndTime.m_nMonth);
	WriteDataToBufferPointer(buf, mc->CompileDateAndTime.m_nYear);
	WriteDataToBufferPointer(buf, Weather_WeatherTypeInList);
	//+ rouz edit (Claude)
	// Write the camera's zoom indicators through locals
	float carZoom = Camera_GetCarZoomIndicator();
	float pedZoom = Camera_GetPedZoomIndicator();
	WriteDataToBufferPointer(buf, carZoom);
	WriteDataToBufferPointer(buf, pedZoom);
	//- rouz edit (Claude)
	
	if ( mc->nError != NO_ERR_SUCCESS )
	{
		strncpy(mc->SaveFileNameJustSaved, mc->ValidSaveName, sizeof(mc->SaveFileNameJustSaved) - 1);
		return false;
	}
	
	uint8 *presize;
	uint8 *postsize;
	
	#define WriteSaveDataBlock(save_func)\
		do {\
			MakeSpaceForSizeInBufferPointer(&presize, &buf, &postsize);\
			save_func(buf, &size);\
			CopySizeAndPreparePointer(&presize, &buf, &postsize, &reserved, &size);\
		} while (0)
	
	WriteSaveDataBlock(TheScripts_SaveAllScripts);
	printf("Script Save Size %d, \n", size);
	
	WriteSaveDataBlock(Pools_SavePedPool);
	printf("PedPool Save Size %d, \n", size);
	
	WriteSaveDataBlock(Garages_Save);
	printf("Garage Save Size %d, \n", size);
	
	WriteSaveDataBlock(Pools_SaveVehiclePool);
	printf("Vehicle Save Size %d, \n", size);
	
	MemoryCard_DoClassSaveRoutine(mc, file, work_buff, buf - work_buff);
	totalSize += buf - work_buff;
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return false;
	
	buf = work_buff;
	reserved = 0;
	
	WriteSaveDataBlock(Pools_SaveObjectPool);
	printf("Object Save Size %d, \n", size);
	
	WriteSaveDataBlock(PathFind_Save);
	printf("The Paths Save Size %d, \n", size);
	
	WriteSaveDataBlock(Cranes_Save);
	printf("Cranes Save Size %d, \n", size);
	
	MemoryCard_DoClassSaveRoutine(mc, file, work_buff, buf - work_buff);
	totalSize += buf - work_buff;
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return false;
	
	buf = work_buff;
	reserved = 0;
	
	WriteSaveDataBlock(Pickups_Save);
	printf("Pick Ups Save Size %d, \n", size);
	
	WriteSaveDataBlock(Phones_SaveInfo); // rouz edit (Claude)
	printf("Phones Save Size %d, \n", size);
	
	WriteSaveDataBlock(Restart_SaveAllRestartPoints); // rouz edit (ChatGPT)
	printf("RestartPoints Save Size %d, \n", size);
	
	WriteSaveDataBlock(Radar_SaveAllRadarBlips);
	printf("Radar Save Size %d, \n", size);
	
	WriteSaveDataBlock(Zones_SaveAllZones);
	printf("Save Size %d, \n", size);
	
	WriteSaveDataBlock(Gangs_SaveAllGangData);
	printf("Gangs Save Size %d, \n", size);
	
	WriteSaveDataBlock(TheCarGenerators_SaveAllCarGenerators);
	printf("Car Gens Save Size %d, \n", size);
	
	WriteSaveDataBlock(ParticleObject_SaveParticle);
	printf("Particles Save Size %d, \n", size);
	
	WriteSaveDataBlock(AudioScriptObject_SaveAll);
	printf("Audio Script Save Size %d, \n", size);
	
	WriteSaveDataBlock(MemoryCard_SavePlayerInfo); // rouz edit (Claude)
	printf("Player Info Save Size %d, \n", size);
	
	WriteSaveDataBlock(Stats_SaveStats);
	printf("Stats Save Size %d, \n", size);
	
	WriteSaveDataBlock(Streaming_MemoryCardSave);
	printf("Streaming Save Size %d, \n", size);
	
	WriteSaveDataBlock(PedType_Save);
	printf("PedType Save Size %d, \n", size);
	
	MemoryCard_DoClassSaveRoutine(mc, file, work_buff, buf - work_buff);
	totalSize += buf - work_buff;
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return false;
	
	buf = work_buff;
	reserved = 0;
	
	for (int32 i = 0; i < 3; i++)
	{
		size = align4bytes(saveSize - totalSize - 4);
		if (size > sizeof(work_buff))
			size = sizeof(work_buff);
		if (size > 4) {
			MemoryCard_DoClassSaveRoutine(mc, file, work_buff, size);
			totalSize += size;
		}
	}

	MemoryCard_WritetoMemCard(mc, file, &CheckSum, sizeof(CheckSum));
	
	MemoryCard_CloseMemCardFile(mc, file);
	
	#undef WriteSaveDataBlock
	
	if ( mc->nError != NO_ERR_SUCCESS )
	{
		strncpy(mc->SaveFileNameJustSaved, mc->ValidSaveName, sizeof(mc->SaveFileNameJustSaved) - 1);
		MemoryCard_DoHackRoundSTUPIDSonyDateTimeStuff(mc, CARD_ONE, mc->ValidSaveName);
		return false;
	}
	
	MemoryCard_DoHackRoundSTUPIDSonyDateTimeStuff(mc, CARD_ONE, mc->ValidSaveName);
	strncpy(mc->SaveFileNameJustSaved, mc->ValidSaveName, sizeof(mc->SaveFileNameJustSaved) - 1);
	return true;
}

bool
MemoryCard_DoHackRoundSTUPIDSonyDateTimeStuff(CMemoryCard *mc, int32 port, char *filename)
{
#if defined(PS2)
	int cmd = sceMcFuncNoFileInfo;
	int result = sceMcResSucceed;
	
	sceCdCLOCK rtc;
	sceCdReadClock(&rtc);
	
	sceScfGetLocalTimefromRTC(&rtc);
	
	#define ROUNDHACK(a) ( ((a) & 15) + ( ( ( ((a) >> 4) << 2 ) + ((a) >> 4) ) << 1 ) )
	
	sceMcTblGetDir info;
	
	info._Create.Sec   = ROUNDHACK(rtc.second);
	info._Create.Min   = ROUNDHACK(rtc.minute);
	info._Create.Hour  = ROUNDHACK(rtc.hour);
	info._Create.Day   = ROUNDHACK(rtc.day);
	info._Create.Month = ROUNDHACK(rtc.month);
	info._Create.Year  = ROUNDHACK(rtc.year) + 2000;
	
	#undef ROUNDHACK
	
	while ( sceMcSetFileInfo(port, 0, filename, (char *)&info, sceMcFileInfoCreate) != sceMcResSucceed )
		;
	
	sceMcSync(0, &cmd, &result);
	
	return sceMcResSucceed >= result;
#else
	return true;
#endif
}

int32
MemoryCard_LookForRootDirectory(CMemoryCard *mc, int32 cardID)
{
	Timer_Stop();
	
#if defined(PS2)	
	int cmd = sceMcFuncNoGetDir;
	
	while ( sceMcGetDir(mc->Cards[cardID].port, 0, mc->Cards[cardID].dir, 0, ARRAY_SIZE(mc->Cards[cardID].table), mc->Cards[cardID].table) != sceMcResSucceed )
		;
	
	int result;
	sceMcSync(0, &cmd, &result);
	
	if ( result == 0 )
	{
		mc->nError = NO_ERR_SUCCESS;
		return ERR_NOROOTDIR;
	}
	
	if ( result > sceMcResSucceed )
	{
		printf("Memory card %i present PopulateFileTables function NO_ERR_SUCCESSfull \n", cardID);
		
		mc->nError = NO_ERR_SUCCESS;
		return mc->nError;
	}
	
	if ( result == sceMcResNoFormat )
	{
		printf("Memory card %i PopulateFileTables function unNO_ERR_SUCCESSfull. MemoryCard not Formatted  \n", cardID);
		
		mc->nError = ERR_NOFORMAT;
		return mc->nError;
	}
	
	if ( result == sceMcResNoEntry )
	{
		printf("Memory card %i  PopulateFileTables function unNO_ERR_SUCCESSfull. Path does not exist  \n", cardID);
		
		mc->nError = ERR_FILETABLENOENTRY;
		return mc->nError;
	}
	
	printf("Memory card %i not Present\n", cardID);
		
	mc->nError = ERR_NONE;
	return mc->nError;
#else
	char path[512];
	sprintf(path, "%s\\%s\\%s", PCCardsPath, PCCardDir[cardID], mc->Cards[cardID].dir);
	
	memset(mc->Cards[cardID].table, 0, sizeof(mc->Cards[cardID].table));
	WIN32_FIND_DATA fd; HANDLE hFind; int32 num = 0;
	if ( (hFind = FindFirstFile(path, &fd)) == INVALID_HANDLE_VALUE )
	{
		mc->nError = NO_ERR_SUCCESS;
		return ERR_NOROOTDIR;
	}
	do
	{
		SYSTEMTIME st;
		FileTimeToSystemTime(&fd.ftCreationTime, &st);
		mc->Cards[cardID].table[num]._Create.Sec = st.wSecond;mc->Cards[cardID].table[num]._Create.Min = st.wMinute;mc->Cards[cardID].table[num]._Create.Hour = st.wHour;mc->Cards[cardID].table[num]._Create.Day = st.wDay;mc->Cards[cardID].table[num]._Create.Month = st.wMonth;mc->Cards[cardID].table[num]._Create.Year = st.wYear;
		FileTimeToSystemTime(&fd.ftLastWriteTime, &st);
		mc->Cards[cardID].table[num]._Modify.Sec = st.wSecond;mc->Cards[cardID].table[num]._Modify.Min = st.wMinute;mc->Cards[cardID].table[num]._Modify.Hour = st.wHour;mc->Cards[cardID].table[num]._Modify.Day = st.wDay;mc->Cards[cardID].table[num]._Modify.Month = st.wMonth;mc->Cards[cardID].table[num]._Modify.Year = st.wYear;
		mc->Cards[cardID].table[num].FileSizeByte = fd.nFileSizeLow;
		strncpy((char *)mc->Cards[cardID].table[num].EntryName, fd.cFileName, sizeof(mc->Cards[cardID].table[num].EntryName) - 1);
		num++;
	} while( FindNextFile(hFind, &fd) && num < ARRAY_SIZE(mc->Cards[cardID].table) );
	FindClose(hFind);
	
	if ( num == 0 )
	{
		mc->nError = NO_ERR_SUCCESS;
		return ERR_NOROOTDIR;
	}
	
	//todo errors
	
	printf("Memory card %i present PopulateFileTables function NO_ERR_SUCCESSfull \n", cardID);
	
	mc->nError = NO_ERR_SUCCESS;
	return mc->nError;
#endif
}

int32
MemoryCard_FillFirstFileWithGuff(CMemoryCard *mc, int32 cardID)
{
	Timer_Stop();
	
	char buff[80];
	strncpy(buff, mc->Cards[cardID].dir+1, sizeof(buff) - 1);
	
	int32 file = MemoryCard_CreateMemCardFileReadWrite(mc, mc->Cards[cardID].port, buff);
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	const int32 kBlockSize = GUFF_FILE_SIZE / 3;
	
	work_buff[kBlockSize-1] = 5;
	MemoryCard_WritetoMemCard(mc, file, work_buff, kBlockSize);
	MemoryCard_WritetoMemCard(mc, file, work_buff, kBlockSize);
	MemoryCard_WritetoMemCard(mc, file, work_buff, kBlockSize);
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	MemoryCard_CloseMemCardFile(mc, file);
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	return RES_SUCCESS;
}

bool
MemoryCard_FindMostRecentFileName(CMemoryCard *mc, int32 cardID, char *filename)
{
	CDate date1, date2;
	// Initialize both former date objects in their original construction order
	Date_Initialize(&date1);
	Date_Initialize(&date2);
	
	Timer_Stop();
	
#if defined(PS2)
	int cmd = sceMcFuncNoGetDir;
	
	MemoryCard_ClearFileTableBuffer(mc, cardID);
	
	while ( sceMcGetDir(mc->Cards[cardID].port, 0, "*", 0, ARRAY_SIZE(mc->Cards[cardID].table), mc->Cards[cardID].table) != sceMcResSucceed )
		;
	
	int result;
	sceMcSync(0, &cmd, &result);
	
	if ( result >= sceMcResSucceed )
	{
		printf("Memory card %i present PopulateFileTables function NO_ERR_SUCCESSfull \n", cardID);
		mc->nError = NO_ERR_SUCCESS;
		
		for ( int32 entry = 7; entry < ARRAY_SIZE(mc->Cards[CARD_ONE].table); entry++ )
		{
			bool found = false;
							
			if (   mc->Cards[CARD_ONE].table[entry]._Modify.Sec   != 0
				|| mc->Cards[CARD_ONE].table[entry]._Modify.Min   != 0
				|| mc->Cards[CARD_ONE].table[entry]._Modify.Hour  != 0
				|| mc->Cards[CARD_ONE].table[entry]._Modify.Day   != 0
				|| mc->Cards[CARD_ONE].table[entry]._Modify.Month != 0
				|| mc->Cards[CARD_ONE].table[entry]._Modify.Year  != 0 )
			{
				date1.m_nSecond = mc->Cards[CARD_ONE].table[entry]._Modify.Sec;
				date1.m_nMinute = mc->Cards[CARD_ONE].table[entry]._Modify.Min;
				date1.m_nHour   = mc->Cards[CARD_ONE].table[entry]._Modify.Hour; 
				date1.m_nDay    = mc->Cards[CARD_ONE].table[entry]._Modify.Day;
				date1.m_nMonth  = mc->Cards[CARD_ONE].table[entry]._Modify.Month;
				date1.m_nYear   = mc->Cards[CARD_ONE].table[entry]._Modify.Year;
				
				if ( mc->Cards[CARD_ONE].table[entry].FileSizeByte != 0
					&& mc->Cards[CARD_ONE].table[entry].AttrFile & sceMcFileAttrClosed
					&& mc->Cards[CARD_ONE].table[entry].FileSizeByte >= SAVE_FILE_SIZE )
				{
					found = true;
				}
			}
			else
			if (   mc->Cards[CARD_ONE].table[entry]._Create.Sec   != 0
				|| mc->Cards[CARD_ONE].table[entry]._Create.Min   != 0
				|| mc->Cards[CARD_ONE].table[entry]._Create.Hour  != 0
				|| mc->Cards[CARD_ONE].table[entry]._Create.Day   != 0
				|| mc->Cards[CARD_ONE].table[entry]._Create.Month != 0
				|| mc->Cards[CARD_ONE].table[entry]._Create.Year  != 0 )
			{
				date1.m_nSecond = mc->Cards[CARD_ONE].table[entry]._Create.Sec;
				date1.m_nMinute = mc->Cards[CARD_ONE].table[entry]._Create.Min;
				date1.m_nHour   = mc->Cards[CARD_ONE].table[entry]._Create.Hour; 
				date1.m_nDay    = mc->Cards[CARD_ONE].table[entry]._Create.Day;
				date1.m_nMonth  = mc->Cards[CARD_ONE].table[entry]._Create.Month;
				date1.m_nYear   = mc->Cards[CARD_ONE].table[entry]._Create.Year;
				
				if ( mc->Cards[CARD_ONE].table[entry].FileSizeByte != 0
					&& mc->Cards[CARD_ONE].table[entry].AttrFile & sceMcFileAttrClosed
					&& mc->Cards[CARD_ONE].table[entry].FileSizeByte >= SAVE_FILE_SIZE )
				{
					found = true;
				}
			}
			
			if ( found )
			{
				int32 d;
				if ( Date_IsAfter(&date1, &date2) )      d = 1;
				else if ( Date_IsBefore(&date1, &date2) ) d = 2;
				else                      d = 0;
				
				if ( d == 1 )
				{
					char *entryname = (char *)mc->Cards[CARD_ONE].table[entry].EntryName;
					
					date2 = date1;
					strncpy(filename, entryname, 28);
				}
				else
				{
					int32 d;
					if ( Date_IsAfter(&date1, &date2) )      d = 1;
					else if ( Date_IsBefore(&date1, &date2) ) d = 2;
					else                      d = 0;
					
					if ( d == 0 )
					{
						char *entryname = (char *)mc->Cards[CARD_ONE].table[entry].EntryName;
						date2 = date1;
						strncpy(filename, entryname, 28);
					}
				}
			}
		}
		
		if (   date2.m_nSecond != 0
			|| date2.m_nMinute != 0
			|| date2.m_nHour   != 0
			|| date2.m_nDay    != 0
			|| date2.m_nMonth  != 0
			|| date2.m_nYear   != 0 )
		{
			return true;
		}
		
		return false;
	}
	
	if ( result == sceMcResNoFormat )
	{
		printf("Memory card %i PopulateFileTables function unNO_ERR_SUCCESSfull. MemoryCard not Formatted  \n", cardID);
		mc->nError = ERR_NOFORMAT;
		return false;
	}
	
	if ( result == sceMcResNoEntry )
	{
		printf("Memory card %i  PopulateFileTables function unNO_ERR_SUCCESSfull. Path does not exist  \n", cardID);
		mc->nError = ERR_FILETABLENOENTRY;
		return false;
	}
	
	printf("Memory card %i not Present\n", cardID);
	mc->nError = ERR_NONE;
	return false;
#else
	MemoryCard_ClearFileTableBuffer(mc, cardID);
	
	char path[512];
	sprintf(path, "%s\\%s\\%s\\*", PCCardsPath, PCCardDir[cardID], CardCurDir[cardID]);
	
	memset(mc->Cards[cardID].table, 0, sizeof(mc->Cards[cardID].table));
	WIN32_FIND_DATA fd; HANDLE hFind; int32 num = 0;
	if ( (hFind = FindFirstFile(path, &fd)) == INVALID_HANDLE_VALUE )
	{
		printf("Memory card %i not Present\n", cardID);
		mc->nError = ERR_NONE;
		return mc->nError;
	}
	do
	{
		SYSTEMTIME st;
		FileTimeToSystemTime(&fd.ftCreationTime, &st);
		mc->Cards[cardID].table[num]._Create.Sec = st.wSecond;mc->Cards[cardID].table[num]._Create.Min = st.wMinute;mc->Cards[cardID].table[num]._Create.Hour = st.wHour;mc->Cards[cardID].table[num]._Create.Day = st.wDay;mc->Cards[cardID].table[num]._Create.Month = st.wMonth;mc->Cards[cardID].table[num]._Create.Year = st.wYear;
		FileTimeToSystemTime(&fd.ftLastWriteTime, &st);
		mc->Cards[cardID].table[num]._Modify.Sec = st.wSecond;mc->Cards[cardID].table[num]._Modify.Min = st.wMinute;mc->Cards[cardID].table[num]._Modify.Hour = st.wHour;mc->Cards[cardID].table[num]._Modify.Day = st.wDay;mc->Cards[cardID].table[num]._Modify.Month = st.wMonth;mc->Cards[cardID].table[num]._Modify.Year = st.wYear;
		mc->Cards[cardID].table[num].FileSizeByte = fd.nFileSizeLow;
		strncpy((char *)mc->Cards[cardID].table[num].EntryName, fd.cFileName, sizeof(mc->Cards[cardID].table[num].EntryName) - 1);
		num++;
	} while( FindNextFile(hFind, &fd) && num < ARRAY_SIZE(mc->Cards[cardID].table) );
	FindClose(hFind);
	
	if ( num > 0 )
	{
		printf("Memory card %i present PopulateFileTables function NO_ERR_SUCCESSfull \n", cardID);
		mc->nError = NO_ERR_SUCCESS;
		
		for ( int32 entry = 0; entry < ARRAY_SIZE(mc->Cards[CARD_ONE].table); entry++ )
		{
			bool found = false;
							
			if (   mc->Cards[CARD_ONE].table[entry]._Modify.Sec   != 0
				|| mc->Cards[CARD_ONE].table[entry]._Modify.Min   != 0
				|| mc->Cards[CARD_ONE].table[entry]._Modify.Hour  != 0
				|| mc->Cards[CARD_ONE].table[entry]._Modify.Day   != 0
				|| mc->Cards[CARD_ONE].table[entry]._Modify.Month != 0
				|| mc->Cards[CARD_ONE].table[entry]._Modify.Year  != 0 )
			{
				date1.m_nSecond = mc->Cards[CARD_ONE].table[entry]._Modify.Sec;
				date1.m_nMinute = mc->Cards[CARD_ONE].table[entry]._Modify.Min;
				date1.m_nHour   = mc->Cards[CARD_ONE].table[entry]._Modify.Hour; 
				date1.m_nDay    = mc->Cards[CARD_ONE].table[entry]._Modify.Day;
				date1.m_nMonth  = mc->Cards[CARD_ONE].table[entry]._Modify.Month;
				date1.m_nYear   = mc->Cards[CARD_ONE].table[entry]._Modify.Year;
				
				if ( mc->Cards[CARD_ONE].table[entry].FileSizeByte != 0
					&& mc->Cards[CARD_ONE].table[entry].FileSizeByte >= SAVE_FILE_SIZE )
				{
					found = true;
				}
			}
			else
			if (   mc->Cards[CARD_ONE].table[entry]._Create.Sec   != 0
				|| mc->Cards[CARD_ONE].table[entry]._Create.Min   != 0
				|| mc->Cards[CARD_ONE].table[entry]._Create.Hour  != 0
				|| mc->Cards[CARD_ONE].table[entry]._Create.Day   != 0
				|| mc->Cards[CARD_ONE].table[entry]._Create.Month != 0
				|| mc->Cards[CARD_ONE].table[entry]._Create.Year  != 0 )
			{
				date1.m_nSecond = mc->Cards[CARD_ONE].table[entry]._Create.Sec;
				date1.m_nMinute = mc->Cards[CARD_ONE].table[entry]._Create.Min;
				date1.m_nHour   = mc->Cards[CARD_ONE].table[entry]._Create.Hour; 
				date1.m_nDay    = mc->Cards[CARD_ONE].table[entry]._Create.Day;
				date1.m_nMonth  = mc->Cards[CARD_ONE].table[entry]._Create.Month;
				date1.m_nYear   = mc->Cards[CARD_ONE].table[entry]._Create.Year;
				
				if ( mc->Cards[CARD_ONE].table[entry].FileSizeByte != 0
					&& mc->Cards[CARD_ONE].table[entry].FileSizeByte >= SAVE_FILE_SIZE )
				{
					found = true;
				}
			}
			
			if ( found )
			{
				int32 d;
				if ( Date_IsAfter(&date1, &date2) )      d = 1;
				else if ( Date_IsBefore(&date1, &date2) ) d = 2;
				else                      d = 0;
				
				if ( d == 1 )
				{
					char *entryname = (char *)mc->Cards[CARD_ONE].table[entry].EntryName;
					
					date2 = date1;
					strncpy(filename, entryname, 28);
				}
				else
				{
					int32 d;
					if ( Date_IsAfter(&date1, &date2) )      d = 1;
					else if ( Date_IsBefore(&date1, &date2) ) d = 2;
					else                      d = 0;
					
					if ( d == 0 )
					{
						char *entryname = (char *)mc->Cards[CARD_ONE].table[entry].EntryName;
						date2 = date1;
						strncpy(filename, entryname, 28);
					}
				}
			}
		}
		
		if (   date2.m_nSecond != 0
			|| date2.m_nMinute != 0
			|| date2.m_nHour   != 0
			|| date2.m_nDay    != 0
			|| date2.m_nMonth  != 0
			|| date2.m_nYear   != 0 )
		{
			return true;
		}
		
		return false;
	}
	
	//todo errors
	
	mc->nError = ERR_NONE;
	return false;
#endif
}

void
MemoryCard_ClearFileTableBuffer(CMemoryCard *mc, int32 cardID)
{
	for ( int32 i = 0; i < ARRAY_SIZE(mc->Cards[cardID].table); i++ )
	{
		mc->Cards[cardID].table[i].FileSizeByte = 0;
		strncpy((char *)mc->Cards[cardID].table[i].EntryName, " ", sizeof(mc->Cards[cardID].table[i].EntryName) - 1);
	}
}

int32
MemoryCard_GetClusterAmountForFileCreation(CMemoryCard *mc, int32 port)
{
#if defined(PS2)
	int cmd = sceMcFuncNoEntSpace;
	int result = 0;
	
	Timer_Stop();
	
	while ( sceMcGetEntSpace(port, 0, TheGameRootDirectory) != sceMcResSucceed )
		;
	
	sceMcSync(0, &cmd, &result);
	
	if ( result >= sceMcResSucceed )
	{
		mc->nError = NO_ERR_SUCCESS;
		return result;
	}
	
	if ( result == sceMcResNoFormat )
	{
		mc->nError = ERR_NOFORMAT;
		return mc->nError;
	}
	
	mc->nError = ERR_NONE;
	return mc->nError;
#else
	Timer_Stop();
	mc->nError = NO_ERR_SUCCESS;
	return 0;
#endif
}

bool
MemoryCard_DeleteEverythingInGameRoot(CMemoryCard *mc, int32 cardID)
{
	Timer_Stop();
	
	MemoryCard_ChangeDirectory(mc, mc->CurrentCard, mc->Cards[mc->CurrentCard].dir);
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return false;
	
	MemoryCard_PopulateFileTable(mc, cardID);
	
	for ( int32 i = ARRAY_SIZE(mc->Cards[cardID].table) - 1; i >= 0; i--)
		MemoryCard_DeleteMemoryCardFile(mc, cardID, (char *)mc->Cards[cardID].table[i].EntryName);
	
	MemoryCard_ChangeDirectory(mc, mc->CurrentCard, "/");
	
	MemoryCard_DeleteMemoryCardFile(mc, cardID, mc->Cards[mc->CurrentCard].dir);
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return false;
	
	return true;
}

int32
MemoryCard_CheckDataNotCorrupt(CMemoryCard *mc, char *filename)
{
	CheckSum = 0;
	
	int32 lang = 0;
	int32 level = 0;
	
	mc->LastBlockSize = 0;
	
	char buf[100*4];
	
	for ( int32 i = 0; i < sizeof(buf); i++ )
		buf[i] = '\0';
	
	strncpy(buf, mc->Cards[mc->CurrentCard].dir, sizeof(buf) - 1);
	strncat(buf, "/", sizeof(buf) - 1);
	strcat (buf, filename);
	
	MemoryCard_ChangeDirectory(mc, mc->CurrentCard, mc->Cards[mc->CurrentCard].dir);
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	int32 file = MemoryCard_OpenMemCardFileForReading(mc, mc->CurrentCard, buf);
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	int32 bytes_processed = 0;
	int32 blocknum = 0; 	
	int32 lastblocksize;
	
	while ( SAVE_FILE_SIZE - sizeof(int32) > bytes_processed && blocknum < 8 )
	{
		int32 size;
		
		MemoryCard_ReadFromMemCard(mc, file, &size, sizeof(size));
		
		if ( mc->nError != NO_ERR_SUCCESS )
			return RES_FAILED;
		
		lastblocksize = MemoryCard_ReadFromMemCard(mc, file, work_buff, align4bytes(size));
		
		if ( mc->nError != NO_ERR_SUCCESS )
			return RES_FAILED;
		
		uint8 sizebuff[4];
		memcpy(sizebuff, &size, sizeof(size));
		
		for ( int32 i = 0; i < ARRAY_SIZE(sizebuff); i++ )
			CheckSum += sizebuff[i];
		
		uint8 *pWork_buf = work_buff;
		for ( int32 i = 0; i < lastblocksize; i++ )
		{
			CheckSum += *pWork_buf++;
			bytes_processed++;
		}
		
		if ( blocknum == 0 )
		{
			uint8 *pBuf = work_buff + sizeof(uint32);
			ReadDataFromBufferPointer(pBuf, level);
			pBuf += sizeof(uint32) * 29;
			ReadDataFromBufferPointer(pBuf, lang);
		}
		
		blocknum++;
	}
	
	int32 checkSum;
	MemoryCard_ReadFromMemCard(mc, file, &checkSum, sizeof(checkSum));
	MemoryCard_CloseMemCardFile(mc, file);
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return RES_FAILED;
	
	if ( CheckSum == checkSum )
	{
		mc->m_LevelToLoad    = level;
		mc->m_LanguageToLoad = lang;
		mc->LastBlockSize    = lastblocksize;
		
		return RES_SUCCESS;
	}
	
	mc->nError = ERR_DATACORRUPTED;
	return RES_FAILED;
}

int32
MemoryCard_GetLanguageToLoad(CMemoryCard *mc)
{
	return mc->m_LanguageToLoad;
}

int32
MemoryCard_GetLevelToLoad(CMemoryCard *mc)
{
	return mc->m_LevelToLoad;
}

bool
MemoryCard_CreateGameDirectoryFromScratch(CMemoryCard *mc, int32 cardID)
{
	MemoryCard_PopulateCardFlags(&TheMemoryCard, cardID, false, false, true, true);
	
	int32 err = RES_SUCCESS;
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return false;
	
	if ( mc->Cards[mc->CurrentCard].free < 500 )
	{
		Timer_Update();
		uint32 startTime = Timer_GetTimeInMillisecondsPauseMode();
		
		while ( Timer_GetTimeInMillisecondsPauseMode()-startTime < 1250 )
		{
			for ( int32 i = 0; i < 1000; i++ )
				powf(3.33f, 3.444f);
			
			Timer_Update();
		}
			
		mc->nError = ERR_DIRFULLDEVICE;
		return false;
	}
	
	MemoryCard_ChangeDirectory(&TheMemoryCard, CARD_ONE, "/");
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return false;

	int32 r = MemoryCard_LookForRootDirectory(mc, CARD_ONE);
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return false;
	
	if ( r == ERR_NOROOTDIR )
	{
		MemoryCard_CreateRootDirectory(mc, CARD_ONE);
		
		if ( mc->nError != NO_ERR_SUCCESS )
			MemoryCard_DeleteEverythingInGameRoot(mc, CARD_ONE);
	}
	
	MemoryCard_ChangeDirectory(mc, CARD_ONE, mc->Cards[CARD_ONE].dir);
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return false;
	
	MemoryCard_PopulateFileTable(mc, CARD_ONE);
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return false;
	
#if defined(PS2)
	bool entryExist;
	
	entryExist = false;
	if ( MemoryCard_PopulateFileTable(&TheMemoryCard, CARD_ONE) == NO_ERR_SUCCESS )
	{
		for ( int32 i = 0; i < ARRAY_SIZE(TheMemoryCard.Cards[CARD_ONE].table); i++ )
		{
			if ( !strcmp("icon.sys", (char *)TheMemoryCard.Cards[CARD_ONE].table[i].EntryName) )
			{
				entryExist = true;
				break;
			}
		}
	}
	
	if ( !entryExist )
		err = RES_FAILED;
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return false;
	
	entryExist = false;
	if ( MemoryCard_PopulateFileTable(&TheMemoryCard, CARD_ONE) == NO_ERR_SUCCESS )
	{
		for ( int32 i = 0; i < ARRAY_SIZE(TheMemoryCard.Cards[CARD_ONE].table); i++ )
		{
			if ( !strcmp(icon_one, (char *)TheMemoryCard.Cards[CARD_ONE].table[i].EntryName) )
			{
				entryExist = true;
				break;
			}
		}
	}
	
	if ( !entryExist )
		err = RES_FAILED;
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return false;
	
	entryExist = false;
	if ( MemoryCard_PopulateFileTable(&TheMemoryCard, CARD_ONE) == NO_ERR_SUCCESS )
	{
		for ( int32 i = 0; i < ARRAY_SIZE(TheMemoryCard.Cards[CARD_ONE].table); i++ )
		{
			if ( !strcmp(icon_two, (char *)TheMemoryCard.Cards[CARD_ONE].table[i].EntryName) )
			{
				entryExist = true;
				break;
			}
		}
	}
	
	if ( !entryExist )
		err = RES_FAILED;
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return false;
	
	entryExist = false;
	if ( MemoryCard_PopulateFileTable(&TheMemoryCard, CARD_ONE) == NO_ERR_SUCCESS )
	{
		for ( int32 i = 0; i < ARRAY_SIZE(TheMemoryCard.Cards[CARD_ONE].table); i++ )
		{
			if ( !strcmp(icon_three, (char *)TheMemoryCard.Cards[CARD_ONE].table[i].EntryName) )
			{
				entryExist = true;
				break;
			}
		}
	}
	
	if ( !entryExist )
		err = RES_FAILED;
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return false;
	
	if ( err != RES_SUCCESS )
	{
		int32 icon = MemoryCard_CreateIconFiles(mc, CARD_ONE, icon_one, icon_two, icon_three);
		
		if ( mc->nError != NO_ERR_SUCCESS )
			return false;
		
		if ( icon != RES_SUCCESS )
			MemoryCard_DeleteEverythingInGameRoot(mc, CARD_ONE);
	}
#endif
	
	int32 guff = MemoryCard_FillFirstFileWithGuff(mc, CARD_ONE);
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return false;
	
	if ( guff == RES_SUCCESS )
	{
		printf("Game Default directory present");
		return true;
	}
	
	MemoryCard_DeleteEverythingInGameRoot(mc, CARD_ONE);
	
	return false;
}

bool
MemoryCard_CheckGameDirectoryThere(CMemoryCard *mc, int32 cardID)
{
	MemoryCard_PopulateCardFlags(&TheMemoryCard, cardID, false, false, true, true);
	
	if ( TheMemoryCard.nError != NO_ERR_SUCCESS )
		return false;
	
	MemoryCard_ChangeDirectory(&TheMemoryCard, cardID, mc->Cards[CARD_ONE].dir);
	
	if ( TheMemoryCard.nError != NO_ERR_SUCCESS )
		return false;
	
	MemoryCard_PopulateFileTable(mc, cardID);
	
	if ( TheMemoryCard.nError != NO_ERR_SUCCESS )
		return false;
	

	bool entryExist;
	
#if defined(PS2)
	entryExist = false;
	if ( MemoryCard_PopulateFileTable(&TheMemoryCard, cardID) == NO_ERR_SUCCESS )
	{
		for ( int32 i = 0; i < ARRAY_SIZE(TheMemoryCard.Cards[cardID].table); i++ )
		{
			if ( !strcmp("icon.sys", (char *)TheMemoryCard.Cards[cardID].table[i].EntryName) )
			{
				entryExist = true;
				break;
			}
		}
	}
	
	if ( !entryExist )
		return false;
	
	entryExist = false;
	if ( MemoryCard_PopulateFileTable(&TheMemoryCard, cardID) == NO_ERR_SUCCESS )
	{
		for ( int32 i = 0; i < ARRAY_SIZE(TheMemoryCard.Cards[cardID].table); i++ )
		{
			if ( !strcmp(icon_one, (char *)TheMemoryCard.Cards[cardID].table[i].EntryName) )
			{
				entryExist = true;
				break;
			}
		}
	}
	
	if ( !entryExist )
		return false;
	
	entryExist = false;
	if ( MemoryCard_PopulateFileTable(&TheMemoryCard, cardID) == NO_ERR_SUCCESS )
	{
		for ( int32 i = 0; i < ARRAY_SIZE(TheMemoryCard.Cards[cardID].table); i++ )
		{
			if ( !strcmp(icon_two, (char *)TheMemoryCard.Cards[cardID].table[i].EntryName) )
			{
				entryExist = true;
				break;
			}
		}
	}
	
	if ( !entryExist )
		return false;
	
	entryExist = false;
	if ( MemoryCard_PopulateFileTable(&TheMemoryCard, cardID) == NO_ERR_SUCCESS )
	{
		for ( int32 i = 0; i < ARRAY_SIZE(TheMemoryCard.Cards[cardID].table); i++ )
		{
			if ( !strcmp(icon_three, (char *)TheMemoryCard.Cards[cardID].table[i].EntryName) )
			{
				entryExist = true;
				break;
			}
		}
	}
	
	if ( !entryExist )
		return false;
#endif
	
	char buff[80];
	
	strncpy(buff, mc->Cards[cardID].dir+1, sizeof(buff) - 1);


	entryExist = false;
	if ( MemoryCard_PopulateFileTable(&TheMemoryCard, cardID) == NO_ERR_SUCCESS )
	{
		for ( int32 i = 0; i < ARRAY_SIZE(TheMemoryCard.Cards[cardID].table); i++ )
		{
			if ( !strcmp(buff, (char *)TheMemoryCard.Cards[cardID].table[i].EntryName) )
			{
				entryExist = true;
				break;
			}
		}
	}
	
	if ( !entryExist )
		return false;
	
	printf("Game directory present");
	
	return true;
}

void
MemoryCard_PopulateSlotInfo(CMemoryCard *mc, int32 cardID)
{
	Timer_Stop();
	
	for ( int32 i = 0; i < MAX_SLOTS; i++ )
	{
		mc->Slots[i] = MCSLOT_NOTPRESENT;
		
		for ( int32 j = 0; j < ARRAY_SIZE(mc->SlotFileName[i]); j++ )
			mc->SlotFileName[i][j] = L'\0';
		
		for ( int32 j = 0; j < ARRAY_SIZE(mc->SlotSaveDate[i]); j++ )
			mc->SlotSaveDate[i][j] = L'\0';
		
		UnicodeStrcpy(mc->SlotSaveDate[i], Text_Get(&TheText,"DEFDT"));
	}
	
	MemoryCard_PopulateCardFlags(&TheMemoryCard, cardID, false, false, true, true);
	
	if ( mc->nError != NO_ERR_SUCCESS )
		return;
	
	MemoryCard_ChangeDirectory(&TheMemoryCard, cardID, TheMemoryCard.Cards[CARD_ONE].dir);
	
	if ( mc->nError != NO_ERR_SUCCESS && mc->nError != ERR_DIRNOENTRY )
		return;
	
	MemoryCard_PopulateFileTable(mc, cardID);
	
	if ( mc->nError != NO_ERR_SUCCESS && mc->nError != ERR_FILETABLENOENTRY )
		return;
	
	for ( int32 slot = 0; slot < MAX_SLOTS; slot++ )
	{
#if defined(PS2)
		for ( int32 entry = 7; entry < ARRAY_SIZE(mc->Cards[cardID].table); entry++ )
#else
		for ( int32 entry = 0; entry < ARRAY_SIZE(mc->Cards[cardID].table); entry++ )
#endif
		{
			if ( TheMemoryCard.Cards[CARD_ONE].table[entry].FileSizeByte != 0 )
			{
				char slotnum[30];
				char slotname[30];
				char slotdate[30];
						
				if (
#if defined(PS2)
					TheMemoryCard.Cards[CARD_ONE].table[entry].AttrFile & sceMcFileAttrClosed &&
#endif
					TheMemoryCard.Cards[CARD_ONE].table[entry].FileSizeByte >= SAVE_FILE_SIZE )
				{
					char *entryname = (char *)mc->Cards[cardID].table[entry].EntryName;
					
					bool bFound = false;
#if defined(PS2)
					for ( int32 i = 7; i < ARRAY_SIZE(mc->Cards[cardID].table) && !bFound; i++ )
#else
					for ( int32 i = 0; i < ARRAY_SIZE(mc->Cards[cardID].table) && !bFound; i++ )
#endif
					{
						sprintf(slotnum, "%i ", slot+1);

						for ( int32 j = 0; j < sizeof(slotname); j++ )
							slotname[j] = '\0';
							
						strncat(slotname, slotnum, sizeof(slotnum)-1);
						
						if ( !strncmp(slotname, entryname, 1) )
						{
							bFound = true;

							mc->Slots[slot] = MCSLOT_PRESENT;							
							AsciiToUnicode(entryname, mc->SlotFileName[slot]);
							
							int32 sec   = mc->Cards[CARD_ONE].table[entry]._Create.Sec;
							int32 month = mc->Cards[CARD_ONE].table[entry]._Create.Month;
							int32 year  = mc->Cards[CARD_ONE].table[entry]._Create.Year;
							int32 min   = mc->Cards[CARD_ONE].table[entry]._Create.Min;
							int32 hour  = mc->Cards[CARD_ONE].table[entry]._Create.Hour;
							int32 day   = mc->Cards[CARD_ONE].table[entry]._Create.Day;
							
							for ( int32 j = 0; j < ARRAY_SIZE(mc->SlotSaveDate[slot]); j++ )
								mc->SlotSaveDate[slot][j] = L'\0';
							
							for ( int32 j = 0; j < ARRAY_SIZE(slotdate); j++ )
								slotdate[j] = '\0';
							
							char *monthstr;
							switch ( month )
							{
								case  1: monthstr = UnicodeToAsciiForMemoryCard(Text_Get(&TheText,"JAN")); break;
								case  2: monthstr = UnicodeToAsciiForMemoryCard(Text_Get(&TheText,"FEB")); break;
								case  3: monthstr = UnicodeToAsciiForMemoryCard(Text_Get(&TheText,"MAR")); break;
								case  4: monthstr = UnicodeToAsciiForMemoryCard(Text_Get(&TheText,"APR")); break;
								case  5: monthstr = UnicodeToAsciiForMemoryCard(Text_Get(&TheText,"MAY")); break;
								case  6: monthstr = UnicodeToAsciiForMemoryCard(Text_Get(&TheText,"JUN")); break;
								case  7: monthstr = UnicodeToAsciiForMemoryCard(Text_Get(&TheText,"JUL")); break;
								case  8: monthstr = UnicodeToAsciiForMemoryCard(Text_Get(&TheText,"AUG")); break;
								case  9: monthstr = UnicodeToAsciiForMemoryCard(Text_Get(&TheText,"SEP")); break;
								case 10: monthstr = UnicodeToAsciiForMemoryCard(Text_Get(&TheText,"OCT")); break;
								case 11: monthstr = UnicodeToAsciiForMemoryCard(Text_Get(&TheText,"NOV")); break;
								case 12: monthstr = UnicodeToAsciiForMemoryCard(Text_Get(&TheText,"DEC")); break;
							}
							
							sprintf(slotdate, "%02d %s %04d %02d:%02d:%02d", day, monthstr, year, hour, min, sec);
							AsciiToUnicode(slotdate, mc->SlotSaveDate[slot]);
						}
					}
				}
				else
				{
					char *entryname = (char *)mc->Cards[cardID].table[entry].EntryName;
					
					bool bFound = false;
#if defined(PS2)
					for ( int32 i = 7; i < ARRAY_SIZE(mc->Cards[cardID].table) && !bFound; i++ ) // again ...
#else
					for ( int32 i = 0; i < ARRAY_SIZE(mc->Cards[cardID].table) && !bFound; i++ ) // again ...
#endif
					{
						sprintf(slotnum, "%i ", slot+1);
						
						for ( int32 j = 0; j < sizeof(slotname); j++ )
							slotname[j] = '\0';
						
						strncat(slotname, slotnum, sizeof(slotnum)-1);
						
						if ( !strncmp(slotname, entryname, 1) )
						{							
							bFound = true;

							mc->Slots[slot] = MCSLOT_CORRUPTED;							
							AsciiToUnicode(entryname, mc->SlotFileName[slot]);
						}
					}
				}
			}
		}
	}
	
	mc->nError = NO_ERR_SUCCESS;
	return;
}

int32
MemoryCard_GetInfoOnSpecificSlot(CMemoryCard *mc, int32 slotID)
{
	return mc->Slots[slotID];
}

wchar *
MemoryCard_GetDateAndTimeOfSavedGame(CMemoryCard *mc, int32 slotID)
{
	return mc->SlotSaveDate[slotID];
}

int32
MemoryCard_CheckCardStateAtGameStartUp(CMemoryCard *mc, int32 cardID)
{
	MemoryCard_CheckCardInserted(mc, cardID);
	if ( mc->nError == ERR_NOFORMAT )
		return MCSTATE_OK;
	if ( mc->nError == ERR_NONE )
		return MCSTATE_NOCARD;
	
	if ( !MemoryCard_CheckGameDirectoryThere(mc, cardID) )
	{
		if ( mc->nError == ERR_NONE )
			return MCSTATE_NOCARD;
		
		MemoryCard_DeleteEverythingInGameRoot(mc, cardID);
		if ( mc->nError == ERR_NONE )
			return MCSTATE_NOCARD;
		
		MemoryCard_PopulateCardFlags(&TheMemoryCard, cardID, false, false, true, true);
		if ( mc->nError == ERR_NONE )
			return MCSTATE_NOCARD;
		
		if ( mc->Cards[mc->CurrentCard].free < 500 )
			return MCSTATE_NEED_500KB;
		
		return MCSTATE_OK;
	}
	
	MemoryCard_CheckCardInserted(&TheMemoryCard, CARD_ONE);
	
	if ( mc->nError == NO_ERR_SUCCESS )
	{
		if ( MemoryCard_ChangeDirectory(&TheMemoryCard, CARD_ONE, mc->Cards[CARD_ONE].dir) != ERR_NONE )
		{
			if ( MemoryCard_FindMostRecentFileName(&TheMemoryCard, CARD_ONE, mc->MostRecentFile) == true )
			{
				if ( MemoryCard_CheckDataNotCorrupt(&TheMemoryCard, mc->MostRecentFile) == RES_FAILED )
				{
					MemoryCard_PopulateCardFlags(&TheMemoryCard, cardID, false, false, true, true);
					if ( mc->Cards[mc->CurrentCard].free < 200 )
						return MCSTATE_NEED_200KB;
				}
			}
			else
			{
				MemoryCard_PopulateCardFlags(&TheMemoryCard, cardID, false, false, true, true);
				if ( mc->Cards[mc->CurrentCard].free < 200 )
					return MCSTATE_NEED_200KB;
			}
		}
	}
	
	if ( MemoryCard_CheckCardInserted(&TheMemoryCard, CARD_ONE) != NO_ERR_SUCCESS )
		return MCSTATE_NOCARD;
	
	return MCSTATE_OK;
}

void
MemoryCard_SaveSlot(CMemoryCard *mc, int32 slotID)
{
	bool bSave = true;
	
	for ( int32 j = 0; j < sizeof(mc->ValidSaveName); j++ )
		mc->ValidSaveName[j] = '\0';
						
	char buff[100];
	
	sprintf(buff, "%i ", slotID+1);
	strncat(mc->ValidSaveName, buff, sizeof(mc->ValidSaveName) - 1);
	
	if ( Stats_LastMissionPassedName[0] != '\0' )
	{
		char mission[100];
		
		strcpy(mission, UnicodeToAsciiForMemoryCard(Text_Get(&TheText,Stats_LastMissionPassedName)));
		
#ifdef FIX_BUGS
		strncat(mc->ValidSaveName, mission, sizeof(mc->ValidSaveName)-1);
#else
		strncat(mc->ValidSaveName, mission, 21);
		strncat(mc->ValidSaveName, "...", strlen("..."));
#endif
	}
	
	if ( !MemoryCard_CheckGameDirectoryThere(mc, CARD_ONE) )
	{
		MemoryCard_DeleteEverythingInGameRoot(mc, CARD_ONE);
		bSave = MemoryCard_CreateGameDirectoryFromScratch(mc, CARD_ONE);
	}
	
	if ( bSave )
	{
		if ( mc->Slots[slotID] == MCSLOT_PRESENT )
		{
			MemoryCard_ChangeDirectory(&TheMemoryCard, CARD_ONE, mc->Cards[mc->CurrentCard].dir);
			if ( mc->nError == NO_ERR_SUCCESS )
				MemoryCard_DeleteMemoryCardFile(&TheMemoryCard, CARD_ONE, UnicodeToAsciiForMemoryCard(mc->SlotFileName[slotID]));
		}
		
		MemoryCard_SaveGame(mc);
	}
	
	Timer_Stop();
	Streaming_FlushRequestList(); // rouz edit (ChatGPT)
	Streaming_DeleteRwObjectsAfterDeath((const CVector*)&MAT(FindPlayerPed())->px); // rouz edit (Claude)
	Streaming_RemoveUnusedModelsInLoadedList();
	Game_DrasticTidyUpMemory(false);
	Timer_Update();
}

void
MemoryCard_DeleteSlot(CMemoryCard *mc, int32 slotID)
{
	MemoryCard_ChangeDirectory(&TheMemoryCard, CARD_ONE, mc->Cards[mc->CurrentCard].dir);
	
	if ( mc->nError == NO_ERR_SUCCESS )
		MemoryCard_DeleteMemoryCardFile(&TheMemoryCard, CARD_ONE, UnicodeToAsciiForMemoryCard(mc->SlotFileName[slotID]));
}

void
MemoryCard_LoadSlotToBuffer(CMemoryCard *mc, int32 slotID)
{
	Streaming_DeleteAllRwObjects();
	
	strcpy(mc->LoadFileName, UnicodeToAsciiForMemoryCard(mc->SlotFileName[slotID]));
	
	MemoryCard_ChangeDirectory(&TheMemoryCard, CARD_ONE, mc->Cards[mc->CurrentCard].dir);
	
	if ( mc->nError == NO_ERR_SUCCESS )
		MemoryCard_CheckDataNotCorrupt(&TheMemoryCard, mc->LoadFileName);
}

wchar *
MemoryCard_GetNameOfSavedGame(CMemoryCard *mc, int32 slotID)
{
	return mc->SlotFileName[slotID];
}

int32
MemoryCard_DoClassSaveRoutine(CMemoryCard *mc, int32 file, uint8 *data, uint32 size)
{
	MemoryCard_WritetoMemCard(mc, file, &size, sizeof(size));
	
	if ( mc->nError != NO_ERR_SUCCESS )
	{
		strncpy(mc->SaveFileNameJustSaved, mc->ValidSaveName, sizeof(mc->ValidSaveName) - 1);
		return ERR_NONE;
	}
	
	MemoryCard_WritetoMemCard(mc, file, data, align4bytes(size));
	
	uint8 sizebuff[4];
	memcpy(sizebuff, &size, sizeof(size));
	
	for ( int32 i = 0; i < ARRAY_SIZE(sizebuff); i++ )
		CheckSum += sizebuff[i];
	
	for ( int32 i = 0; i < align4bytes(size); i++ )
		CheckSum += *data++;
	
	if ( mc->nError != NO_ERR_SUCCESS )
	{
		strncpy(mc->SaveFileNameJustSaved, mc->ValidSaveName, sizeof(mc->ValidSaveName) - 1);
		return ERR_NONE;
	}
	
	return mc->nError;
}

#endif
//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
