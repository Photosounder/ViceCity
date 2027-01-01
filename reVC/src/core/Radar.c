//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#if (!defined(GTA_PS2_STUFF) && defined(RWLIBS)) || defined(__MWERKS__)
#define WITHD3D
#endif
#include "config.h"
#include "common.h"

#include "RwHelper.h"
#include "Radar.h"
#include "RadarMath.h"
#include "Camera.h"
#include "Hud.h"
#include "World.h"
#include "Frontend.h"
#include "General.h"
#include "Vehicle.h"
#include "Pools.h"
#include "Script.h"
#include "TxdStore.h"
#include "World.h"
#include "SaveBuf.h"
#include "Streaming.h"
#include "SpecialFX.h"
#include "Font.h"
#include "SaveBuf.h"
#include "Ped.h" // rouz edit (Claude)
#include "Markers3D.h" // rouz edit (Claude)
#include "PlayerInfo.h" // rouz edit (Claude)
#include "VectorMath.h" // rouz edit (Claude)
#include "EntityLayout.h" // rouz edit (Claude)

float Radar_m_radarRange;
sRadarTrace Radar_ms_RadarTrace[NUMRADARBLIPS];
CVector2D vec2DRadarOrigin;
int32 gRadarTxdIds[64];

Sprite2d Radar_CentreSprite;
static void Sprite2d_Exit_CRadar_CentreSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_CentreSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_CentreSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_CentreSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_CentreSprite);return 0;
}
Sprite2d Radar_MapHereSprite;
static void Sprite2d_Exit_CRadar_MapHereSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_MapHereSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_MapHereSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_MapHereSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_MapHereSprite);return 0;
}
Sprite2d Radar_NorthSprite;
static void Sprite2d_Exit_CRadar_NorthSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_NorthSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_NorthSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_NorthSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_NorthSprite);return 0;
}
Sprite2d Radar_AverySprite;
static void Sprite2d_Exit_CRadar_AverySprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_AverySprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_AverySprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_AverySprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_AverySprite);return 0;
}
Sprite2d Radar_BikerSprite;
static void Sprite2d_Exit_CRadar_BikerSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_BikerSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_BikerSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_BikerSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_BikerSprite);return 0;
}
Sprite2d Radar_CortezSprite;
static void Sprite2d_Exit_CRadar_CortezSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_CortezSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_CortezSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_CortezSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_CortezSprite);return 0;
}
Sprite2d Radar_DiazSprite;
static void Sprite2d_Exit_CRadar_DiazSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_DiazSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_DiazSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_DiazSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_DiazSprite);return 0;
}
Sprite2d Radar_KentSprite;
static void Sprite2d_Exit_CRadar_KentSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_KentSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_KentSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_KentSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_KentSprite);return 0;
}
Sprite2d Radar_LawyerSprite;
static void Sprite2d_Exit_CRadar_LawyerSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_LawyerSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_LawyerSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_LawyerSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_LawyerSprite);return 0;
}
Sprite2d Radar_PhilSprite;
static void Sprite2d_Exit_CRadar_PhilSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_PhilSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_PhilSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_PhilSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_PhilSprite);return 0;
}
Sprite2d Radar_BikersSprite;
static void Sprite2d_Exit_CRadar_BikersSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_BikersSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_BikersSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_BikersSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_BikersSprite);return 0;
}
Sprite2d Radar_BoatyardSprite;
static void Sprite2d_Exit_CRadar_BoatyardSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_BoatyardSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_BoatyardSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_BoatyardSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_BoatyardSprite);return 0;
}
Sprite2d Radar_MalibuClubSprite;
static void Sprite2d_Exit_CRadar_MalibuClubSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_MalibuClubSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_MalibuClubSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_MalibuClubSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_MalibuClubSprite);return 0;
}
Sprite2d Radar_CubansSprite;
static void Sprite2d_Exit_CRadar_CubansSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_CubansSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_CubansSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_CubansSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_CubansSprite);return 0;
}
Sprite2d Radar_FilmSprite;
static void Sprite2d_Exit_CRadar_FilmSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_FilmSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_FilmSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_FilmSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_FilmSprite);return 0;
}
Sprite2d Radar_GunSprite;
static void Sprite2d_Exit_CRadar_GunSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_GunSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_GunSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_GunSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_GunSprite);return 0;
}
Sprite2d Radar_HaitiansSprite;
static void Sprite2d_Exit_CRadar_HaitiansSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_HaitiansSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_HaitiansSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_HaitiansSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_HaitiansSprite);return 0;
}
Sprite2d Radar_HardwareSprite;
static void Sprite2d_Exit_CRadar_HardwareSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_HardwareSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_HardwareSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_HardwareSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_HardwareSprite);return 0;
}
Sprite2d Radar_SaveHouseSprite;
static void Sprite2d_Exit_CRadar_SaveHouseSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_SaveHouseSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_SaveHouseSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_SaveHouseSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_SaveHouseSprite);return 0;
}
Sprite2d Radar_StripSprite;
static void Sprite2d_Exit_CRadar_StripSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_StripSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_StripSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_StripSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_StripSprite);return 0;
}
Sprite2d Radar_IceSprite;
static void Sprite2d_Exit_CRadar_IceSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_IceSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_IceSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_IceSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_IceSprite);return 0;
}
Sprite2d Radar_KCabsSprite;
static void Sprite2d_Exit_CRadar_KCabsSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_KCabsSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_KCabsSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_KCabsSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_KCabsSprite);return 0;
}
Sprite2d Radar_LovefistSprite;
static void Sprite2d_Exit_CRadar_LovefistSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_LovefistSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_LovefistSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_LovefistSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_LovefistSprite);return 0;
}
Sprite2d Radar_PrintworksSprite;
static void Sprite2d_Exit_CRadar_PrintworksSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_PrintworksSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_PrintworksSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_PrintworksSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_PrintworksSprite);return 0;
}
Sprite2d Radar_PropertySprite;
static void Sprite2d_Exit_CRadar_PropertySprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_PropertySprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_PropertySprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_PropertySprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_PropertySprite);return 0;
}
Sprite2d Radar_SunYardSprite;
static void Sprite2d_Exit_CRadar_SunYardSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_SunYardSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_SunYardSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_SunYardSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_SunYardSprite);return 0;
}
Sprite2d Radar_SpraySprite;
static void Sprite2d_Exit_CRadar_SpraySprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_SpraySprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_SpraySprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_SpraySprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_SpraySprite);return 0;
}
Sprite2d Radar_TShirtSprite;
static void Sprite2d_Exit_CRadar_TShirtSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_TShirtSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_TShirtSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_TShirtSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_TShirtSprite);return 0;
}
Sprite2d Radar_TommySprite;
static void Sprite2d_Exit_CRadar_TommySprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_TommySprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_TommySprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_TommySprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_TommySprite);return 0;
}
Sprite2d Radar_PhoneSprite;
static void Sprite2d_Exit_CRadar_PhoneSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_PhoneSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_PhoneSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_PhoneSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_PhoneSprite);return 0;
}
Sprite2d Radar_RadioWildstyleSprite;
static void Sprite2d_Exit_CRadar_RadioWildstyleSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_RadioWildstyleSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_RadioWildstyleSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_RadioWildstyleSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_RadioWildstyleSprite);return 0;
}
Sprite2d Radar_RadioFlashSprite;
static void Sprite2d_Exit_CRadar_RadioFlashSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_RadioFlashSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_RadioFlashSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_RadioFlashSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_RadioFlashSprite);return 0;
}
Sprite2d Radar_RadioKChatSprite;
static void Sprite2d_Exit_CRadar_RadioKChatSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_RadioKChatSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_RadioKChatSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_RadioKChatSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_RadioKChatSprite);return 0;
}
Sprite2d Radar_RadioFeverSprite;
static void Sprite2d_Exit_CRadar_RadioFeverSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_RadioFeverSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_RadioFeverSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_RadioFeverSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_RadioFeverSprite);return 0;
}
Sprite2d Radar_RadioVRockSprite;
static void Sprite2d_Exit_CRadar_RadioVRockSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_RadioVRockSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_RadioVRockSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_RadioVRockSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_RadioVRockSprite);return 0;
}
Sprite2d Radar_RadioVCPRSprite;
static void Sprite2d_Exit_CRadar_RadioVCPRSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_RadioVCPRSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_RadioVCPRSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_RadioVCPRSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_RadioVCPRSprite);return 0;
}
Sprite2d Radar_RadioEspantosoSprite;
static void Sprite2d_Exit_CRadar_RadioEspantosoSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_RadioEspantosoSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_RadioEspantosoSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_RadioEspantosoSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_RadioEspantosoSprite);return 0;
}
Sprite2d Radar_RadioEmotionSprite;
static void Sprite2d_Exit_CRadar_RadioEmotionSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_RadioEmotionSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_RadioEmotionSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_RadioEmotionSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_RadioEmotionSprite);return 0;
}
Sprite2d Radar_RadioWaveSprite;
static void Sprite2d_Exit_CRadar_RadioWaveSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_RadioWaveSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_RadioWaveSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_RadioWaveSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_RadioWaveSprite);return 0;
}
#ifdef MAP_ENHANCEMENTS
Sprite2d Radar_WaypointSprite;
static void Sprite2d_Exit_CRadar_WaypointSprite(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&Radar_WaypointSprite,(size_t)(1));
}
static int Sprite2d_Start_CRadar_WaypointSprite(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&Radar_WaypointSprite,(size_t)(1));atexit(Sprite2d_Exit_CRadar_WaypointSprite);return 0;
}
#endif

//+ rouz edit (Claude)
// Start the sprites before main like the former static initialisers, in their original order
#if !defined(_MSC_VER) && (defined(__GNUC__) || defined(__clang__))
static void Sprite2d_StartAtLoad_CRadar_Sprites(void) __attribute__((constructor));
#endif
static void Sprite2d_StartAtLoad_CRadar_Sprites(void)
{
	Sprite2d_Start_CRadar_CentreSprite();
	Sprite2d_Start_CRadar_MapHereSprite();
	Sprite2d_Start_CRadar_NorthSprite();
	Sprite2d_Start_CRadar_AverySprite();
	Sprite2d_Start_CRadar_BikerSprite();
	Sprite2d_Start_CRadar_CortezSprite();
	Sprite2d_Start_CRadar_DiazSprite();
	Sprite2d_Start_CRadar_KentSprite();
	Sprite2d_Start_CRadar_LawyerSprite();
	Sprite2d_Start_CRadar_PhilSprite();
	Sprite2d_Start_CRadar_BikersSprite();
	Sprite2d_Start_CRadar_BoatyardSprite();
	Sprite2d_Start_CRadar_MalibuClubSprite();
	Sprite2d_Start_CRadar_CubansSprite();
	Sprite2d_Start_CRadar_FilmSprite();
	Sprite2d_Start_CRadar_GunSprite();
	Sprite2d_Start_CRadar_HaitiansSprite();
	Sprite2d_Start_CRadar_HardwareSprite();
	Sprite2d_Start_CRadar_SaveHouseSprite();
	Sprite2d_Start_CRadar_StripSprite();
	Sprite2d_Start_CRadar_IceSprite();
	Sprite2d_Start_CRadar_KCabsSprite();
	Sprite2d_Start_CRadar_LovefistSprite();
	Sprite2d_Start_CRadar_PrintworksSprite();
	Sprite2d_Start_CRadar_PropertySprite();
	Sprite2d_Start_CRadar_SunYardSprite();
	Sprite2d_Start_CRadar_SpraySprite();
	Sprite2d_Start_CRadar_TShirtSprite();
	Sprite2d_Start_CRadar_TommySprite();
	Sprite2d_Start_CRadar_PhoneSprite();
	Sprite2d_Start_CRadar_RadioWildstyleSprite();
	Sprite2d_Start_CRadar_RadioFlashSprite();
	Sprite2d_Start_CRadar_RadioKChatSprite();
	Sprite2d_Start_CRadar_RadioFeverSprite();
	Sprite2d_Start_CRadar_RadioVRockSprite();
	Sprite2d_Start_CRadar_RadioVCPRSprite();
	Sprite2d_Start_CRadar_RadioEspantosoSprite();
	Sprite2d_Start_CRadar_RadioEmotionSprite();
	Sprite2d_Start_CRadar_RadioWaveSprite();
#ifdef MAP_ENHANCEMENTS
	Sprite2d_Start_CRadar_WaypointSprite();
#endif
}
#if defined(_MSC_VER)
#pragma section(".CRT$XCU",read)
__declspec(allocate(".CRT$XCU")) void (__cdecl *const Radar_spritesInitializer)(void)=Sprite2d_StartAtLoad_CRadar_Sprites;
#if defined(_M_IX86)
#pragma comment(linker,"/include:_Radar_spritesInitializer")
#else
#pragma comment(linker,"/include:Radar_spritesInitializer")
#endif
#elif !defined(__GNUC__) && !defined(__clang__)
#error "Register Sprite2d_StartAtLoad_CRadar_Sprites with the platform C runtime startup"
#endif
//- rouz edit (Claude)

Sprite2d *Radar_RadarSprites[RADAR_SPRITE_COUNT] = { 
	nil,
	&Radar_CentreSprite,
	&Radar_MapHereSprite,
	&Radar_NorthSprite,
	&Radar_AverySprite,
	&Radar_BikerSprite,
	&Radar_CortezSprite,
	&Radar_DiazSprite,
	&Radar_KentSprite,
	&Radar_LawyerSprite,
	&Radar_PhilSprite,
	&Radar_BikersSprite,
	&Radar_BoatyardSprite,
	&Radar_MalibuClubSprite,
	&Radar_CubansSprite,
	&Radar_FilmSprite,
	&Radar_GunSprite,
	&Radar_HaitiansSprite,
	&Radar_HardwareSprite,
	&Radar_SaveHouseSprite,
	&Radar_StripSprite,
	&Radar_IceSprite,
	&Radar_KCabsSprite,
	&Radar_LovefistSprite,
	&Radar_PrintworksSprite,
	&Radar_PropertySprite,
	&Radar_SunYardSprite,
	&Radar_SpraySprite,
	&Radar_TShirtSprite,
	&Radar_TommySprite,
	&Radar_PhoneSprite,
	&Radar_RadioWildstyleSprite,
	&Radar_RadioFlashSprite,
	&Radar_RadioKChatSprite,
	&Radar_RadioFeverSprite,
	&Radar_RadioVRockSprite,
	&Radar_RadioVCPRSprite,
	&Radar_RadioEspantosoSprite,
	&Radar_RadioEmotionSprite,
	&Radar_RadioWaveSprite,
#ifdef MAP_ENHANCEMENTS
	&Radar_WaypointSprite,
#endif
};

// Why this doesn't coincide with world coordinates i don't know
#define RADAR_MIN_X (-2000.0f)
#define RADAR_MIN_Y (-2000.0f)
#define RADAR_MAX_X (2000.0f)
#define RADAR_MAX_Y (2000.0f)
#define RADAR_SIZE_X (RADAR_MAX_X - RADAR_MIN_X)
#define RADAR_SIZE_Y (RADAR_MAX_Y - RADAR_MIN_Y)

#define RADAR_NUM_TILES (8)
#define RADAR_TILE_SIZE (RADAR_SIZE_X / RADAR_NUM_TILES)
_Static_assert(RADAR_TILE_SIZE == (RADAR_SIZE_Y / RADAR_NUM_TILES), "CRadar: not a square");

#define RADAR_MIN_RANGE (120.0f)
#define RADAR_MAX_RANGE (350.0f)
#define RADAR_MIN_SPEED (0.3f)
#define RADAR_MAX_SPEED (0.9f)

CRGBA Radar_ArrowBlipColour1;
CRGBA Radar_ArrowBlipColour2;
int16 Radar_MapLegendCounter;
int16 Radar_MapLegendList[NUM_MAP_LEGENDS];
#ifdef MAP_ENHANCEMENTS
int Radar_TargetMarkerId = -1;
CVector Radar_TargetMarkerPos;
#endif

float Radar_cachedCos;
float Radar_cachedSin;

//+ rouz edit (Claude)
// By-value helpers in place of the former inline lambdas
#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#define POS(e) (*(CVector*)&MAT(e)->px)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)

static void
RadarDrawRect(Sprite2d *spriteSelf, CRect rect, CRGBA col)
{
	Sprite2d_DrawRect(spriteSelf, &rect, Sprite_ColourRef(&col.r, &col.g, &col.b, &col.a));
}

static void
RadarDrawSolidRect(CRect r, CRGBA col)
{
	Sprite2d_DrawSolidRect(&r, Sprite_ColourRef(&col.r, &col.g, &col.b, &col.a));
}

static void
RadarSetArrayVertices(int n, float *positions, float *uvs, CRGBA col)
{
	Sprite2d_SetArrayVertices(n, positions, uvs, Sprite_ColourRef(&col.r, &col.g, &col.b, &col.a));
}

static void
RadarDrawQuad(Sprite2d *spriteSelf, float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, CRGBA col)
{
	Sprite2d_DrawQuad(spriteSelf, x1, y1, x2, y2, x3, y3, x4, y4, Sprite_ColourRef(&col.r, &col.g, &col.b, &col.a));
}

static void
RadarDraw2DPolygon(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, CRGBA col)
{
	Sprite2d_Draw2DPolygon(x1, y1, x2, y2, x3, y3, x4, y4, Sprite_ColourRef(&col.r, &col.g, &col.b, &col.a));
}

// CVector::Heading
static float
VecHeading(const CVector *v)
{
	return Atan2(-v->x, v->y);
}

static float
CameraForwardHeading(void)
{
	CVector forward;
	Camera_GetForward(&forward);
	return VecHeading(&forward);
}

// CPed::InVehicle
static bool
PedInVehicle(CEntity *ped)
{
	return PED(ped)->bInVehicle && PED(ped)->m_pMyVehicle;
}
//- rouz edit (Claude)

void ClipRadarTileCoords(int32 *x, int32 *y)
{
	if (*x < 0)
		*x = 0;
	if (*x > RADAR_NUM_TILES-1)
		*x = RADAR_NUM_TILES-1;
	if (*y < 0)
		*y = 0;
	if (*y > RADAR_NUM_TILES-1)
		*y = RADAR_NUM_TILES-1;
}

void RequestMapSection(int32 x, int32 y)
{
	ClipRadarTileCoords(&x, &y);
	Streaming_RequestTxd(gRadarTxdIds[x + RADAR_NUM_TILES * y], STREAMFLAGS_DONT_REMOVE | STREAMFLAGS_DEPENDENCY); // rouz edit (ChatGPT)
}

void RemoveMapSection(int32 x, int32 y)
{
	if (x >= 0 && x <= RADAR_NUM_TILES - 1 && y >= 0 && y <= RADAR_NUM_TILES - 1)
		Streaming_RemoveTxd(gRadarTxdIds[x + RADAR_NUM_TILES * y]); // rouz edit (ChatGPT)
}

// Transform from section indices to world coordinates
void GetTextureCorners(int32 x, int32 y, CVector2D *out)
{
	x =   x - RADAR_NUM_TILES/2;
	y = -(y - RADAR_NUM_TILES/2);

	// bottom left
	out[0].x = RADAR_TILE_SIZE * (x);
	out[0].y = RADAR_TILE_SIZE * (y - 1);

	// bottom right
	out[1].x = RADAR_TILE_SIZE * (x + 1);
	out[1].y = RADAR_TILE_SIZE * (y - 1);

	// top right
	out[2].x = RADAR_TILE_SIZE * (x + 1);
	out[2].y = RADAR_TILE_SIZE * (y);

	// top left
	out[3].x = RADAR_TILE_SIZE * (x);
	out[3].y = RADAR_TILE_SIZE * (y);
}

uint8 Radar_CalculateBlipAlpha(float dist)
{
	// Delegate to the C implementation
	return RadarMath_CalculateBlipAlpha(Frontend_GetMenuMapActive(), dist);
}

void Radar_ChangeBlipBrightness(int32 i, int32 bright)
{
	int index = Radar_GetActualBlipArrayIndex(i);
	if (index != -1)
		Radar_ms_RadarTrace[index].m_bDim = bright != 1;
}

void Radar_ChangeBlipColour(int32 i, int32 color)
{
	int index = Radar_GetActualBlipArrayIndex(i);
	if (index != -1)
		Radar_ms_RadarTrace[index].m_nColor = color;
}

void Radar_ChangeBlipDisplay(int32 i, eBlipDisplay display)
{
	int index = Radar_GetActualBlipArrayIndex(i);
	if (index != -1)
		Radar_ms_RadarTrace[index].m_eBlipDisplay = display;
}

void Radar_ChangeBlipScale(int32 i, int32 scale)
{
	int index = Radar_GetActualBlipArrayIndex(i);
	if (index != -1)
		Radar_ms_RadarTrace[index].m_wScale = scale;
}

void Radar_ClearBlip(int32 i)
{
	int index = Radar_GetActualBlipArrayIndex(i);
	if (index != -1) {
		Radar_SetRadarMarkerState(index, false);
		Radar_ms_RadarTrace[index].m_bInUse = false;
		Radar_ms_RadarTrace[index].m_eBlipType = BLIP_NONE;
		Radar_ms_RadarTrace[index].m_eBlipDisplay = BLIP_DISPLAY_NEITHER;
		Radar_ms_RadarTrace[index].m_eRadarSprite = RADAR_SPRITE_NONE;
	}
}

void Radar_ClearBlipForEntity(eBlipType type, int32 id)
{
	for (int i = 0; i < NUMRADARBLIPS; i++) {
		if (type == Radar_ms_RadarTrace[i].m_eBlipType && id == Radar_ms_RadarTrace[i].m_nEntityHandle) {
			Radar_SetRadarMarkerState(i, false);
			Radar_ms_RadarTrace[i].m_bInUse = false;
			Radar_ms_RadarTrace[i].m_eBlipType = BLIP_NONE;
			Radar_ms_RadarTrace[i].m_eBlipDisplay = BLIP_DISPLAY_NEITHER;
			Radar_ms_RadarTrace[i].m_eRadarSprite = RADAR_SPRITE_NONE;
		}
	};
}

// Why not a proper clipping algorithm?
#ifdef THIS_IS_STUPID

bool IsPointInsideRadar(const CVector2D &point)
{
	if (point.x < -1.0f || point.x > 1.0f) return false;
	if (point.y < -1.0f || point.y > 1.0f) return false;
	return true;
}

// clip line p1,p2 against (-1.0, 1.0) in x and y, set out to clipped point closest to p1
int LineRadarBoxCollision(CVector2D &out, const CVector2D &p1, const CVector2D &p2)
{
	float d1, d2;
	float t;
	float x, y;
	float shortest = 1.0f;
	int edge = -1;

	// clip against left edge, x = -1.0
	d1 = -1.0f - p1.x;
	d2 = -1.0f - p2.x;
	if (d1 * d2 < 0.0f) {
		// they are on opposite sides, get point of intersection
		t = d1 / (d1 - d2);
		y = (p2.y - p1.y)*t + p1.y;
		if (y >= -1.0f && y <= 1.0f && t <= shortest) {
			out.x = -1.0f;
			out.y = y;
			edge = 3;
			shortest = t;
		}
	}

	// clip against right edge, x = 1.0
	d1 = p1.x - 1.0f;
	d2 = p2.x - 1.0f;
	if (d1 * d2 < 0.0f) {
		// they are on opposite sides, get point of intersection
		t = d1 / (d1 - d2);
		y = (p2.y - p1.y)*t + p1.y;
		if (y >= -1.0f && y <= 1.0f && t <= shortest) {
			out.x = 1.0f;
			out.y = y;
			edge = 1;
			shortest = t;
		}
	}

	// clip against top edge, y = -1.0
	d1 = -1.0f - p1.y;
	d2 = -1.0f - p2.y;
	if (d1 * d2 < 0.0f) {
		// they are on opposite sides, get point of intersection
		t = d1 / (d1 - d2);
		x = (p2.x - p1.x)*t + p1.x;
		if (x >= -1.0f && x <= 1.0f && t <= shortest) {
			out.y = -1.0f;
			out.x = x;
			edge = 0;
			shortest = t;
		}
	}

	// clip against bottom edge, y = 1.0
	d1 = p1.y - 1.0f;
	d2 = p2.y - 1.0f;
	if (d1 * d2 < 0.0f) {
		// they are on opposite sides, get point of intersection
		t = d1 / (d1 - d2);
		x = (p2.x - p1.x)*t + p1.x;
		if (x >= -1.0f && x <= 1.0f && t <= shortest) {
			out.y = 1.0f;
			out.x = x;
			edge = 2;
			shortest = t;
		}
	}

	return edge;
}

int Radar_ClipRadarPoly(CVector2D *poly, const CVector2D *rect)
{
	CVector2D corners[4] = {
		{  1.0f, -1.0f },	// top right
		{  1.0f,  1.0f },	// bottom right
		{ -1.0f,  1.0f },	// bottom left
		{ -1.0f, -1.0f },	// top left
	};
	CVector2D tmp;
	int i, j, n;
	int laste, e, e1, e2;;
	bool inside[4];

	for (i = 0; i < 4; i++)
		inside[i] = IsPointInsideRadar(rect[i]);

	laste = -1;
	n = 0;
	for (i = 0; i < 4; i++)
		if (inside[i]) {
			// point is inside, just add
			poly[n++] = rect[i];
		}
		else {
			// point is outside but line to this point might be clipped
			e1 = LineRadarBoxCollision(poly[n], rect[i], rect[(i + 4 - 1) % 4]);
			if (e1 != -1) {
				laste = e1;
				n++;
			}
			// and line from this point might be clipped as well
			e2 = LineRadarBoxCollision(poly[n], rect[i], rect[(i + 1) % 4]);
			if (e2 != -1) {
				if (e1 == -1) {
					// if other line wasn't clipped, i.e. it was complete outside,
					// we may have to insert another vertex if last clipped line
					// was on a different edge

					// find the last intersection if we haven't seen it yet
					if (laste == -1)
						for (j = 3; j >= i; j--) {
							// game uses an if here for j == 0
							e = LineRadarBoxCollision(tmp, rect[j], rect[(j + 4 - 1) % 4]);
							if (e != -1) {
								laste = e;
								break;
							}
						}
					assert(laste != -1);

					// insert corners that were skipped
					tmp = poly[n];
					for (e = laste; e != e2; e = (e + 1) % 4)
						poly[n++] = corners[e];
					poly[n] = tmp;
				}
				n++;
			}
		}

	if (n == 0) {
		// If no points, either the rectangle is completely outside or completely surrounds the radar
		// no idea what's going on here...
		float m = (rect[0].y - rect[1].y) / (rect[0].x - rect[1].x);
		if ((m*rect[3].x - rect[3].y) * (m*rect[0].x - rect[0].y) < 0.0f) {
			m = (rect[0].y - rect[3].y) / (rect[0].x - rect[3].x);
			if ((m*rect[1].x - rect[1].y) * (m*rect[0].x - rect[0].y) < 0.0f) {
				poly[0] = corners[0];
				poly[1] = corners[1];
				poly[2] = corners[2];
				poly[3] = corners[3];
				n = 4;
			}
		}
	}

	return n;
}
#else

int
ClipPolyPlane(const CVector2D *in, int nin, CVector2D *out, CVector *plane)
{
	int j;
	int nout;
	int x1, x2;
	float d1, d2, t;

	nout = 0;
	for(j = 0; j < nin; j++){
		x1 = j;
		x2 = (j+1) % nin;

		d1 = plane->x*in[x1].x + plane->y*in[x1].y + plane->z;
		d2 = plane->x*in[x2].x + plane->y*in[x2].y + plane->z;
		if(d1*d2 < 0.0f){
			t = d1/(d1 - d2);
			out[nout].x = in[x1].x*(1.0f-t) + in[x2].x*t; // rouz edit (Claude)
			out[nout].y = in[x1].y*(1.0f-t) + in[x2].y*t; // rouz edit (Claude)
			nout++; // rouz edit (Claude)
		}
		if(d2 >= 0.0f)
			out[nout++] = in[x2];
	}
	return nout;
}

int Radar_ClipRadarPoly(CVector2D *poly, const CVector2D *rect)
{
	// Delegate to the C implementation
	return RadarMath_ClipRadarPoly(&poly[0].x, &rect[0].x);
}
#endif

bool Radar_DisplayThisBlip(int32 counter)
{
	switch (Radar_ms_RadarTrace[counter].m_eRadarSprite) {
	case RADAR_SPRITE_SPRAY:
	case RADAR_SPRITE_GUN:
		return true;
	default:
		return false;
	}
}

void Radar_Draw3dMarkers()
{
	for (int i = 0; i < NUMRADARBLIPS; i++) {
		if (Radar_ms_RadarTrace[i].m_bInUse) {
			switch (Radar_ms_RadarTrace[i].m_eBlipType) {
			case BLIP_CAR:
			{
				//+ rouz edit (ChatGPT)
				// Access raw storage through the C store or pool API
				CEntity *entity = ((CEntity*)CPool_GetAt(Pools_GetVehiclePool(), Radar_ms_RadarTrace[i].m_nEntityHandle));
				//- rouz edit (ChatGPT)
				if (Radar_ms_RadarTrace[i].m_eBlipDisplay == BLIP_DISPLAY_BOTH || Radar_ms_RadarTrace[i].m_eBlipDisplay == BLIP_DISPLAY_MARKER_ONLY) {
					CVector pos = POS(entity);
					pos.z += 1.2f * ((CColModel*)ModelRegistry_Collision(ModelRegistry_Get(ENT(entity)->m_modelIndex)))->boundingBox.max.z + 2.5f; // rouz edit (ChatGPT)
					// Enter the C 3D-marker controller with the original arguments
					Markers3D_PlaceMarkerLegacyInput(i | (Radar_ms_RadarTrace[i].m_BlipIndex << 16), MARKERTYPE_ARROW, &pos, 2.5f, CARBLIP_MARKER_COLOR_R, CARBLIP_MARKER_COLOR_G, CARBLIP_MARKER_COLOR_B, CARBLIP_MARKER_COLOR_A, 1024, 0.2f, 5);
				}
				break;
			}
			case BLIP_CHAR:
			{
				//+ rouz edit (ChatGPT)
				// Access raw storage through the C store or pool API
				CEntity *entity = ((CEntity*)CPool_GetAt(Pools_GetPedPool(), Radar_ms_RadarTrace[i].m_nEntityHandle));
				//- rouz edit (ChatGPT)
				if (entity != nil) {
					if (PedInVehicle(entity))
						entity = (CEntity*)PED(entity)->m_pMyVehicle;
				}
				if (Radar_ms_RadarTrace[i].m_eBlipDisplay == BLIP_DISPLAY_BOTH || Radar_ms_RadarTrace[i].m_eBlipDisplay == BLIP_DISPLAY_MARKER_ONLY) {
					CVector pos = POS(entity);
					pos.z += 3.0f;
					// Enter the C 3D-marker controller with the original arguments
					Markers3D_PlaceMarkerLegacyInput(i | (Radar_ms_RadarTrace[i].m_BlipIndex << 16), MARKERTYPE_ARROW, &pos, 1.5f, CHARBLIP_MARKER_COLOR_R, CHARBLIP_MARKER_COLOR_G, CHARBLIP_MARKER_COLOR_B, CHARBLIP_MARKER_COLOR_A, 1024, 0.2f, 5);
				}
				break;
			}
			case BLIP_OBJECT:
			{
				//+ rouz edit (ChatGPT)
				// Access raw storage through the C store or pool API
				CEntity *entity = ((CEntity*)CPool_GetAt(Pools_GetObjectPool(), Radar_ms_RadarTrace[i].m_nEntityHandle));
				//- rouz edit (ChatGPT)
				if (Radar_ms_RadarTrace[i].m_eBlipDisplay == BLIP_DISPLAY_BOTH || Radar_ms_RadarTrace[i].m_eBlipDisplay == BLIP_DISPLAY_MARKER_ONLY) {
					CVector pos = POS(entity);
					pos.z += ((CColModel*)ModelRegistry_Collision(ModelRegistry_Get(ENT(entity)->m_modelIndex)))->boundingBox.max.z + 1.0f + 1.0f; // rouz edit (ChatGPT)
					// Enter the C 3D-marker controller with the original arguments
					Markers3D_PlaceMarkerLegacyInput(i | (Radar_ms_RadarTrace[i].m_BlipIndex << 16), MARKERTYPE_ARROW, &pos, 1.0f, OBJECTBLIP_MARKER_COLOR_R, OBJECTBLIP_MARKER_COLOR_G, OBJECTBLIP_MARKER_COLOR_B, OBJECTBLIP_MARKER_COLOR_A, 1024, 0.2f, 5);
				}
				break;
			}
			case BLIP_COORD:
				break;
			case BLIP_CONTACT_POINT:
				if (!TheScripts_IsPlayerOnAMission()) {
					if (Radar_ms_RadarTrace[i].m_eBlipDisplay == BLIP_DISPLAY_BOTH || Radar_ms_RadarTrace[i].m_eBlipDisplay == BLIP_DISPLAY_MARKER_ONLY)
						// Enter the C 3D-marker controller with the original arguments
						Markers3D_PlaceMarkerSetLegacyInput(i | (Radar_ms_RadarTrace[i].m_BlipIndex << 16), MARKERTYPE_CYLINDER, &Radar_ms_RadarTrace[i].m_vecPos, 2.0f, COORDBLIP_MARKER_COLOR_R, COORDBLIP_MARKER_COLOR_G, COORDBLIP_MARKER_COLOR_B, COORDBLIP_MARKER_COLOR_A, 2048, 0.2f, 0);
				}
				break;
			}
		}
	}
}

//+ rouz edit (Claude)
static void DrawRotatingRadarSpriteColoured(Sprite2d* sprite, float x, float y, float angle, float size, CRGBA col);

// Draws the vehicle the remote control cheat drives as an orange arrow like the player's one, pointing where the vehicle points, drawn every frame
// rather than kept as a radar trace so that it doesn't end up in the save game, and left out while the player is in that vehicle
static void
Radar_DrawRemoteControlBlip(void)
{
	CEntity *veh = (CEntity*)rouz.rc_veh;
	CVector2D in, out;
	CVector forward;

	if (veh == nil || (CVehicle*)veh == FindPlayerVehicle() || (TheScripts_bPlayerIsInTheStatium && Frontend_GetMenuMapActive()))
		return;

	// Where it is on the radar, held at the edge when it's out of range
	Radar_TransformRealWorldPointToRadarSpace(&in, (const CVector2D*)&POS(veh));
	Radar_LimitRadarPoint(&in);
	Radar_TransformRadarPointToScreenSpace(&out, &in);

	// Its heading turned the way the radar is turned, like the player's arrow, the radar's turn comes from the same sine and cosine as the positions
	forward.x = MAT(veh)->fx;
	forward.y = MAT(veh)->fy;
	forward.z = 0.0f;
	float angle = VecHeading(&forward) - (PI + Atan2(Radar_cachedSin, Radar_cachedCos));

	// A black arrow a bit bigger behind it outlines it against the map, then a strong orange that neither the player's white arrow nor the blips use
	DrawRotatingRadarSpriteColoured(&Radar_CentreSprite, out.x, out.y, angle, 11.0f, RGBA_Make(0, 0, 0, 255));
	DrawRotatingRadarSpriteColoured(&Radar_CentreSprite, out.x, out.y, angle, 8.0f, RGBA_Make(255, 110, 0, 255));
}
//- rouz edit (Claude)

void Radar_DrawBlips()
{
	if (!Camera_GetWideScreenOn() && Hud_m_Wants_To_Draw_Hud) {
#ifdef SECUROM
		extern uint8 roadBlocksPirateCheck;
		if (roadBlocksPirateCheck == 2) return;
#endif
		RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
		RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
		RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
		RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
		RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
		RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);

		CVector2D out;
		CVector2D in = {0.0f, 0.0f};
		Radar_TransformRadarPointToScreenSpace(&out, &in);

		if (!Frontend_GetMenuMapActive()) {
			float angle;
			if (Camera_GetActiveCamMode() == CAMERA_MODE_TOPDOWN)
				angle = PI + FindPlayerHeading();
#ifdef FIX_BUGS
			else if (Camera_GetLookDirection() != LOOKING_FORWARD)
			{
				//+ rouz edit (Claude)
				// Heading from the camera source before looking behind to the target
				const CVector *src = Camera_GetActiveCamSourceBeforeLookBehindPtr();
				CEntity *target = Camera_GetActiveCamTargetEntity();
				CVector dir = { POS(target).x - src->x, POS(target).y - src->y, POS(target).z - src->z };
				angle = FindPlayerHeading() - (PI + VecHeading(&dir));
				//- rouz edit (Claude)
			}
#endif
			else
				angle = FindPlayerHeading() - (PI + CameraForwardHeading());

			Radar_DrawRotatingRadarSprite(&Radar_CentreSprite, out.x, out.y, angle, 255);

			CVector2D vec2d;
			vec2d.x = vec2DRadarOrigin.x;
			vec2d.y = M_SQRT2 * Radar_m_radarRange + vec2DRadarOrigin.y;
			Radar_TransformRealWorldPointToRadarSpace(&in, &vec2d);
			Radar_LimitRadarPoint(&in);
			Radar_TransformRadarPointToScreenSpace(&out, &in);
			Radar_DrawRadarSprite(RADAR_SPRITE_NORTH, out.x, out.y, 255);
		}

		for(int blipId = 0; blipId < NUMRADARBLIPS; blipId++) {
			if (!Radar_ms_RadarTrace[blipId].m_bInUse)
				continue;

			switch (Radar_ms_RadarTrace[blipId].m_eBlipType) {
				case BLIP_CAR:
				case BLIP_CHAR:
				case BLIP_OBJECT:
					if (Radar_ms_RadarTrace[blipId].m_eRadarSprite == RADAR_SPRITE_PROPERTY
						&& (!TheScripts_bPlayerIsInTheStatium || !Frontend_GetMenuMapActive()))
						Radar_DrawEntityBlip(blipId);

					break;
				case BLIP_COORD:
				case BLIP_CONTACT_POINT:
					if (Radar_ms_RadarTrace[blipId].m_eRadarSprite == RADAR_SPRITE_PHONE
						&& (!TheScripts_bPlayerIsInTheStatium || !Frontend_GetMenuMapActive()))
						Radar_DrawCoordBlip(blipId);
					
					break;
				default:
					break;
			}
		}

		// New in VC: Always draw Hardware/gun/pay'n spray/save blips
		for(int blipId = 0; blipId < NUMRADARBLIPS; blipId++) {
			if (!Radar_ms_RadarTrace[blipId].m_bInUse)
				continue;

			if (Radar_ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_SAVE && Radar_ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_HARDWARE
					&& Radar_ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_SPRAY && Radar_ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_GUN)
				continue;

			switch (Radar_ms_RadarTrace[blipId].m_eBlipType) {
				case BLIP_CAR:
				case BLIP_CHAR:
				case BLIP_OBJECT:
					if (!TheScripts_bPlayerIsInTheStatium || !Frontend_GetMenuMapActive())
						Radar_DrawEntityBlip(blipId);

					break;
				case BLIP_COORD:
				case BLIP_CONTACT_POINT:
					if (!TheScripts_bPlayerIsInTheStatium || !Frontend_GetMenuMapActive())
						Radar_DrawCoordBlip(blipId);
					
					break;
				default:
					break;
			}
		}

		for(int blipId = 0; blipId < NUMRADARBLIPS; blipId++) {
			if (!Radar_ms_RadarTrace[blipId].m_bInUse)
				continue;

			switch (Radar_ms_RadarTrace[blipId].m_eBlipType) {
				case BLIP_CAR:
				case BLIP_CHAR:
				case BLIP_OBJECT:
					if (Radar_ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_SAVE && Radar_ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_HARDWARE
						&& Radar_ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_SPRAY && Radar_ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_PROPERTY
						&& Radar_ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_GUN
						&& (!TheScripts_bPlayerIsInTheStatium || !Frontend_GetMenuMapActive()))

						Radar_DrawEntityBlip(blipId);
					break;
				default:
					break;
			}
		}
		Radar_DrawRemoteControlBlip(); // rouz edit (Claude)
		for (int blipId = 0; blipId < NUMRADARBLIPS; blipId++) {
			if (!Radar_ms_RadarTrace[blipId].m_bInUse)
				continue;

			switch (Radar_ms_RadarTrace[blipId].m_eBlipType) {
				case BLIP_COORD:
				case BLIP_CONTACT_POINT:
					if (Radar_ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_SAVE && Radar_ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_HARDWARE
						&& Radar_ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_SPRAY && Radar_ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_PROPERTY
						&& Radar_ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_GUN && Radar_ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_PHONE
						&& (!TheScripts_bPlayerIsInTheStatium || !Frontend_GetMenuMapActive()))

						Radar_DrawCoordBlip(blipId);
					break;
				default:
					break;
			}
		}
		if (Frontend_GetMenuMapActive()) {
			CVector2D in, out;
			if (!TheScripts_bPlayerIsInTheStatium)
				Radar_TransformRealWorldPointToRadarSpace(&in, (const CVector2D*)PlayerInfo_FindPlayerCentreOfWorld_NoSniperShiftP());
			else
				Radar_TransformRealWorldPointToRadarSpace(&in, &(CVector2D){-1302.5f, 1332.8f});

			Radar_LimitRadarPoint(&in);
			Radar_TransformRadarPointToScreenSpace(&out, &in);
			Radar_DrawYouAreHereSprite(out.x, out.y);
		}
	}
}

void Radar_DrawMap()
{
	if (!Camera_GetWideScreenOn() && Hud_m_Wants_To_Draw_Hud) {
		Radar_CalculateCachedSinCos();
		if (FindPlayerVehicle()) {
			//+ rouz edit (Claude)
			// CVector::Magnitude of the player speed
			const CVector *playerSpeed = PlayerInfo_FindPlayerSpeedP();
			float speed = Sqrt(playerSpeed->x*playerSpeed->x + playerSpeed->y*playerSpeed->y + playerSpeed->z*playerSpeed->z);
			//- rouz edit (Claude)
			if (speed < RADAR_MIN_SPEED)
				Radar_m_radarRange = RADAR_MIN_RANGE;
			else if (speed < RADAR_MAX_SPEED)
				Radar_m_radarRange = (speed - RADAR_MIN_SPEED)/(RADAR_MAX_SPEED-RADAR_MIN_SPEED) * (RADAR_MAX_RANGE-RADAR_MIN_RANGE) + RADAR_MIN_RANGE;
			else
				Radar_m_radarRange = RADAR_MAX_RANGE;
		}
		else
			Radar_m_radarRange = RADAR_MIN_RANGE;

		//+ rouz edit (Claude)
		// Take the 2D part of the player position
		const CVector *centre = PlayerInfo_FindPlayerCentreOfWorld_NoSniperShiftP();
		vec2DRadarOrigin.x = centre->x;
		vec2DRadarOrigin.y = centre->y;
		//- rouz edit (Claude)
		if (Frontend_GetPrefsRadarMode() != 1)
			Radar_DrawRadarMap();
	}
}

void Radar_DrawRadarMap()
{
	Radar_DrawRadarMask();

	// top left ist (0, 0)
	int x = Floor((vec2DRadarOrigin.x - RADAR_MIN_X) / RADAR_TILE_SIZE);
	int y = Ceil((RADAR_NUM_TILES - 1) - (vec2DRadarOrigin.y - RADAR_MIN_Y) / RADAR_TILE_SIZE);
	Radar_StreamRadarSectionsXY(x, y);

	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);
	RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEFLAT);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
	RwRenderStateSet(rwRENDERSTATETEXTUREPERSPECTIVE, (void*)FALSE);

	Radar_DrawRadarSection(x - 1, y - 1);
	Radar_DrawRadarSection(x, y - 1);
	Radar_DrawRadarSection(x + 1, y - 1);
	Radar_DrawRadarSection(x - 1, y);
	Radar_DrawRadarSection(x, y);
	Radar_DrawRadarSection(x + 1, y);
	Radar_DrawRadarSection(x - 1, y + 1);
	Radar_DrawRadarSection(x, y + 1);
	Radar_DrawRadarSection(x + 1, y + 1);
}

void Radar_DrawRadarMask() 
{ 
	CVector2D corners[4] = {
		{1.0f, -1.0f},
		{1.0f, 1.0f},
		{-1.0f, 1.0f},
		{-1.0, -1.0f}
	};

	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)nil);
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);
	RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEFLAT);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
#if !defined(GTA_PS2_STUFF) && defined(RWLIBS)
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
	RwD3D8SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_ALWAYS);
#else
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDZERO);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);
#endif

	CVector2D out[8];
	CVector2D in;

	// Draw the shape we want to mask out from the radar in four segments
	for (int i = 0; i < 4; i++) {
		// First point is always the corner itself
		in.x = corners[i].x;
		in.y = corners[i].y;
		Radar_TransformRadarPointToScreenSpace(&out[0], &in);

		// Then generate a quarter of the circle
		for (int j = 0; j < 7; j++) {
			// Delegate the point of the quarter circle to the C implementation
			Radar_QuarterCirclePoint(corners[i].x, corners[i].y, j, &in.x, &in.y);
			Radar_TransformRadarPointToScreenSpace(&out[j + 1], &in);
		};

		// Preserve the original operation through the C sprite interface
		Sprite2d_SetMaskVertices(8, (float *)out);
		// Preserve the original operation through the C sprite interface
		RwIm2DRenderPrimitive(rwPRIMTYPETRIFAN, ((RwIm2DVertex*)Sprite2d_GetVertices()), 8);
	}
#if !defined(GTA_PS2_STUFF) && defined(RWLIBS)
	RwD3D8SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATER);
#endif

}

void Radar_DrawRadarSection(int32 x, int32 y)
{
	int i;
	RwTexDictionary *txd;
	CVector2D worldPoly[8];
	CVector2D radarCorners[4];
	CVector2D radarPoly[8];
	CVector2D texCoords[8];
	CVector2D screenPoly[8];
	int numVertices;
	RwTexture *texture = nil;

	GetTextureCorners(x, y, worldPoly);
	ClipRadarTileCoords(&x, &y);

	if (!TheScripts_bPlayerIsInTheStatium &&
		// Use the complete C texture dictionary owner with the original live arguments
		// Use the C helper and retain the original typed SDK result
		(!(txd = ((RwTexDictionary*)TxdStore_GetSlot(gRadarTxdIds[x + RADAR_NUM_TILES * y])->texDict)) || !(texture = ((RwTexture*)GetFirstTexture(txd)))))
		return;

	for (i = 0; i < 4; i++)
		Radar_TransformRealWorldPointToRadarSpace(&radarCorners[i], &worldPoly[i]);

	numVertices = Radar_ClipRadarPoly(radarPoly, radarCorners);

	// FIX: can return earlier here
//	if(numVertices == 0)
	if (numVertices < 3)
		return;

	for (i = 0; i < numVertices; i++) {
		Radar_TransformRadarPointToRealWorldSpace(&worldPoly[i], &radarPoly[i]);
		Radar_TransformRealWorldToTexCoordSpace(&texCoords[i], &worldPoly[i], x, y);
		Radar_TransformRadarPointToScreenSpace(&screenPoly[i], &radarPoly[i]);
	}

	if (TheScripts_bPlayerIsInTheStatium) {
		RwRenderStateSet(rwRENDERSTATETEXTURERASTER, nil);
		RadarSetArrayVertices(numVertices, (float*)screenPoly, (float*)texCoords, RGBA_Make(204, 204, 204, 255));
	} else {
		RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(texture));
		RadarSetArrayVertices(numVertices, (float*)screenPoly, (float*)texCoords, RGBA_Make(255, 255, 255, 255));
	}

	// check done above now
//	if(numVertices > 2)
	RwIm2DRenderPrimitive(rwPRIMTYPETRIFAN, ((RwIm2DVertex*)Sprite2d_GetVertices()), numVertices);
}

void Radar_DrawRadarSprite(uint16 sprite, float x, float y, uint8 alpha)
{
#ifdef MAP_ENHANCEMENTS
	if(sprite == RADAR_SPRITE_WAYPOINT) alpha = 255;
#endif
	RadarDrawRect(Radar_RadarSprites[sprite],Rect_Make(x - SCREEN_SCALE_X(8.0f), y - SCREEN_SCALE_Y(8.0f), x + SCREEN_SCALE_X(8.0f), y + SCREEN_SCALE_Y(8.0f)), RGBA_Make(255, 255, 255, alpha));

	if (Frontend_GetMenuMapActive()) {
		bool alreadyThere = false;
		for (int i = 0; i < NUM_MAP_LEGENDS; i++) {
			if (Radar_MapLegendList[i] == sprite)
				alreadyThere = true;
		}
		if (!alreadyThere) {
			Radar_MapLegendList[Radar_MapLegendCounter] = sprite;
			Radar_MapLegendCounter++;
		}
	}
}

//+ rouz edit (Claude)
// The rotating sprite in any colour and size, the original one draws it white at 8
static void
DrawRotatingRadarSpriteColoured(Sprite2d* sprite, float x, float y, float angle, float size, CRGBA col)
{
	CVector curPosn[4];
	const float sizeX = SCREEN_SCALE_X(size);
	const float correctedAngle = angle - PI / 4.f;
	const float sizeY = SCREEN_SCALE_Y(size);

	for (uint32 i = 0; i < 4; i++) {
		// Delegate the position of the corner to the C implementation
		float cornerX, cornerY;
		Radar_MarkerCorner(i, x, y, sizeX, sizeY, correctedAngle, &cornerX, &cornerY);
		curPosn[i].x = cornerX;
		curPosn[i].y = cornerY;
	}

	RadarDrawQuad(sprite,curPosn[3].x, curPosn[3].y, curPosn[2].x, curPosn[2].y, curPosn[0].x, curPosn[0].y, curPosn[1].x, curPosn[1].y, col);
}

void Radar_DrawRotatingRadarSprite(Sprite2d* sprite, float x, float y, float angle, int32 alpha)
{
	DrawRotatingRadarSpriteColoured(sprite, x, y, angle, 8.0f, RGBA_Make(255, 255, 255, alpha));
}
//- rouz edit (Claude)

int32 Radar_GetActualBlipArrayIndex(int32 i)
{
	// Delegate to the C implementation
	return RadarMath_GetActualBlipArrayIndex(Radar_ms_RadarTrace, i);
}

int32 Radar_GetNewUniqueBlipIndex(int32 i)
{
	// Delegate to the C implementation
	return RadarMath_GetNewUniqueBlipIndex(Radar_ms_RadarTrace, i);
}

uint32 Radar_GetRadarTraceColour(uint32 color, bool bright)
{
	// Delegate to the C implementation
	return RadarMath_GetRadarTraceColour(color, bright);
}

const char* gRadarTexNames[] = {
	"radar00", "radar01", "radar02", "radar03", "radar04", "radar05", "radar06", "radar07",
	"radar08", "radar09", "radar10", "radar11", "radar12", "radar13", "radar14", "radar15",
	"radar16", "radar17", "radar18", "radar19", "radar20", "radar21", "radar22", "radar23",
	"radar24", "radar25", "radar26", "radar27", "radar28", "radar29", "radar30", "radar31",
	"radar32", "radar33", "radar34", "radar35", "radar36", "radar37", "radar38", "radar39",
	"radar40", "radar41", "radar42", "radar43", "radar44", "radar45", "radar46", "radar47",
	"radar48", "radar49", "radar50", "radar51", "radar52", "radar53", "radar54", "radar55",
	"radar56", "radar57", "radar58", "radar59", "radar60", "radar61", "radar62", "radar63",
};

void
Radar_Initialise()
{
#ifdef MAP_ENHANCEMENTS
	Radar_TargetMarkerId = -1;
#endif
	for (int i = 0; i < NUMRADARBLIPS; i++) {
		Radar_ms_RadarTrace[i].m_BlipIndex = 1;
		Radar_SetRadarMarkerState(i, false);
		Radar_ms_RadarTrace[i].m_bInUse = false;
		Radar_ms_RadarTrace[i].m_bShortRange = false;
		Radar_ms_RadarTrace[i].m_eBlipType = BLIP_NONE;
		Radar_ms_RadarTrace[i].m_eBlipDisplay = BLIP_DISPLAY_NEITHER;
		Radar_ms_RadarTrace[i].m_eRadarSprite = RADAR_SPRITE_NONE;
	}

	Radar_m_radarRange = 350.0f;
	for (int i = 0; i < 64; i++) 
		// Use the complete C texture dictionary owner with the original live arguments
		gRadarTxdIds[i] = TxdStore_FindTxdSlot(gRadarTexNames[i]);
}

float Radar_LimitRadarPoint(CVector2D *point)
{
	// Delegate to the C implementation
	return RadarMath_LimitRadarPoint(&point->x, Frontend_GetMenuMapActive());
}

void Radar_LoadAllRadarBlips(uint8 *buf, uint32 size)
{
	Radar_Initialise();
INITSAVEBUF
	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	CheckSaveHeader(&buf, 'R', 'D', 'R', '\0', size - SAVE_HEADER_SIZE);
	//- rouz edit (ChatGPT)

	for (int i = 0; i < NUMRADARBLIPS; i++) {
		//+ rouz edit (ChatGPT)
		// Transfer save data through the C buffer API with explicit sizes
		ReadSaveBuf(&Radar_ms_RadarTrace[i].m_nColor, &buf, sizeof(Radar_ms_RadarTrace[i].m_nColor));
		ReadSaveBuf(&Radar_ms_RadarTrace[i].m_Radius, &buf, sizeof(Radar_ms_RadarTrace[i].m_Radius));
		ReadSaveBuf(&Radar_ms_RadarTrace[i].m_eBlipType, &buf, sizeof(Radar_ms_RadarTrace[i].m_eBlipType));
		ReadSaveBuf(&Radar_ms_RadarTrace[i].m_nEntityHandle, &buf, sizeof(Radar_ms_RadarTrace[i].m_nEntityHandle));
		ReadSaveBuf(&Radar_ms_RadarTrace[i].m_vec2DPos.x, &buf, sizeof(Radar_ms_RadarTrace[i].m_vec2DPos.x));
		ReadSaveBuf(&Radar_ms_RadarTrace[i].m_vec2DPos.y, &buf, sizeof(Radar_ms_RadarTrace[i].m_vec2DPos.y));
		ReadSaveBuf(&Radar_ms_RadarTrace[i].m_vecPos, &buf, sizeof(Radar_ms_RadarTrace[i].m_vecPos));
		ReadSaveBuf(&Radar_ms_RadarTrace[i].m_BlipIndex, &buf, sizeof(Radar_ms_RadarTrace[i].m_BlipIndex));
		ReadSaveBuf(&Radar_ms_RadarTrace[i].m_bDim, &buf, sizeof(Radar_ms_RadarTrace[i].m_bDim));
		ReadSaveBuf(&Radar_ms_RadarTrace[i].m_bInUse, &buf, sizeof(Radar_ms_RadarTrace[i].m_bInUse));
		ReadSaveBuf(&Radar_ms_RadarTrace[i].m_bShortRange, &buf, sizeof(Radar_ms_RadarTrace[i].m_bShortRange));
		ReadSaveBuf(&Radar_ms_RadarTrace[i].m_unused, &buf, sizeof(Radar_ms_RadarTrace[i].m_unused));
		ReadSaveBuf(&Radar_ms_RadarTrace[i].m_wScale, &buf, sizeof(Radar_ms_RadarTrace[i].m_wScale));
		ReadSaveBuf(&Radar_ms_RadarTrace[i].m_eBlipDisplay, &buf, sizeof(Radar_ms_RadarTrace[i].m_eBlipDisplay));
		ReadSaveBuf(&Radar_ms_RadarTrace[i].m_eRadarSprite, &buf, sizeof(Radar_ms_RadarTrace[i].m_eRadarSprite));
		//- rouz edit (ChatGPT)
	}

VALIDATESAVEBUF(size);
}

void Radar_SaveAllRadarBlips(uint8 *buf, uint32 *size)
{
	*size = SAVE_HEADER_SIZE + NUMRADARBLIPS * sizeof(sRadarTraceSave);

INITSAVEBUF
	//+ rouz edit (ChatGPT)
	// Transfer save data through the C buffer API with explicit sizes
	WriteSaveHeader(&buf, 'R', 'D', 'R', '\0', *size - SAVE_HEADER_SIZE);
	//- rouz edit (ChatGPT)

#ifdef MAP_ENHANCEMENTS
	bool bWaypointDeleted = false;
	if (Radar_TargetMarkerId != -1) {
		Radar_ClearBlip(Radar_TargetMarkerId);
		Radar_TargetMarkerId = -1;
		bWaypointDeleted = true;
	}
#endif

	for (int i = 0; i < NUMRADARBLIPS; i++) {
		sRadarTraceSave *saveStruct = (sRadarTraceSave*) buf;

		saveStruct->m_nColor = Radar_ms_RadarTrace[i].m_nColor;
		saveStruct->m_Radius = Radar_ms_RadarTrace[i].m_Radius;
		saveStruct->m_eBlipType = Radar_ms_RadarTrace[i].m_eBlipType;
		saveStruct->m_nEntityHandle = Radar_ms_RadarTrace[i].m_nEntityHandle;
		saveStruct->m_vec2DPos.x = Radar_ms_RadarTrace[i].m_vec2DPos.x; // rouz edit (Claude)
		saveStruct->m_vec2DPos.y = Radar_ms_RadarTrace[i].m_vec2DPos.y; // rouz edit (Claude)
		memcpy(&saveStruct->m_vecPos, &Radar_ms_RadarTrace[i].m_vecPos, sizeof(CVector)); // rouz edit (Claude)
		saveStruct->m_BlipIndex = Radar_ms_RadarTrace[i].m_BlipIndex;
		saveStruct->m_bDim = Radar_ms_RadarTrace[i].m_bDim;
		saveStruct->m_bInUse = Radar_ms_RadarTrace[i].m_bInUse;
		saveStruct->m_bShortRange = Radar_ms_RadarTrace[i].m_bShortRange;
		saveStruct->m_unused = Radar_ms_RadarTrace[i].m_unused;
		saveStruct->m_wScale = Radar_ms_RadarTrace[i].m_wScale;
		saveStruct->m_eBlipDisplay = Radar_ms_RadarTrace[i].m_eBlipDisplay;
		saveStruct->m_eRadarSprite = Radar_ms_RadarTrace[i].m_eRadarSprite;

		//+ rouz edit (ChatGPT)
		// Transfer save data through the C buffer API with explicit sizes
		SkipSaveBuf(&buf, sizeof(sRadarTraceSave));
		//- rouz edit (ChatGPT)
	}

#ifdef MAP_ENHANCEMENTS
	if(bWaypointDeleted)
		Radar_ToggleTargetMarker(Radar_TargetMarkerPos.x, Radar_TargetMarkerPos.y);
#endif

VALIDATESAVEBUF(*size);
}

void
Radar_LoadTextures()
{
	// Use the complete C texture dictionary owner with the original live arguments
	TxdStore_PushCurrentTxd();
	// Use the complete C texture dictionary owner with the original live arguments
	TxdStore_SetCurrentTxd(TxdStore_FindTxdSlot("hud"));
	Sprite2d_SetTexture(&(Radar_CentreSprite),"radar_centre");
	Sprite2d_SetTexture(&(Radar_MapHereSprite),"arrow");
	Sprite2d_SetTexture(&(Radar_NorthSprite),"radar_north");
	Sprite2d_SetTexture(&(Radar_AverySprite),"radar_avery");
	Sprite2d_SetTexture(&(Radar_BikerSprite),"radar_biker");
	Sprite2d_SetTexture(&(Radar_CortezSprite),"radar_cortez");
	Sprite2d_SetTexture(&(Radar_DiazSprite),"radar_diaz");
	Sprite2d_SetTexture(&(Radar_KentSprite),"radar_kent");
	Sprite2d_SetTexture(&(Radar_LawyerSprite),"radar_lawyer");
	Sprite2d_SetTexture(&(Radar_PhilSprite),"radar_phil");
	Sprite2d_SetTexture(&(Radar_BikersSprite),"bikers");
	Sprite2d_SetTexture(&(Radar_BoatyardSprite),"boatyard");
	Sprite2d_SetTexture(&(Radar_MalibuClubSprite),"club");
	Sprite2d_SetTexture(&(Radar_CubansSprite),"cubans");
	Sprite2d_SetTexture(&(Radar_FilmSprite),"filmstudio");
	Sprite2d_SetTexture(&(Radar_GunSprite),"gun");
	Sprite2d_SetTexture(&(Radar_HaitiansSprite),"haitians");
	Sprite2d_SetTexture(&(Radar_HardwareSprite),"hardware");
	Sprite2d_SetTexture(&(Radar_SaveHouseSprite),"radar_save");
	Sprite2d_SetTexture(&(Radar_StripSprite),"radar_strip");
	Sprite2d_SetTexture(&(Radar_IceSprite),"icecream");
	Sprite2d_SetTexture(&(Radar_KCabsSprite),"kcabs");
	Sprite2d_SetTexture(&(Radar_LovefistSprite),"lovefist");
	Sprite2d_SetTexture(&(Radar_PrintworksSprite),"printworks");
	Sprite2d_SetTexture(&(Radar_PropertySprite),"property");
	Sprite2d_SetTexture(&(Radar_SunYardSprite),"SunYard");
	Sprite2d_SetTexture(&(Radar_SpraySprite),"spray");
	Sprite2d_SetTexture(&(Radar_TShirtSprite),"tshirt");
	Sprite2d_SetTexture(&(Radar_TommySprite),"tommy");
	Sprite2d_SetTexture(&(Radar_PhoneSprite),"phone");
	Sprite2d_SetTexture(&(Radar_RadioWildstyleSprite),"RWildstyle");
	Sprite2d_SetTexture(&(Radar_RadioFlashSprite),"RFlash");
	Sprite2d_SetTexture(&(Radar_RadioKChatSprite),"RKchat");
	Sprite2d_SetTexture(&(Radar_RadioFeverSprite),"RFever");
	Sprite2d_SetTexture(&(Radar_RadioVRockSprite),"RVRock");
	Sprite2d_SetTexture(&(Radar_RadioVCPRSprite),"RVCPR");
	Sprite2d_SetTexture(&(Radar_RadioEspantosoSprite),"REspantoso");
	Sprite2d_SetTexture(&(Radar_RadioEmotionSprite),"REmotion");
	Sprite2d_SetTexture(&(Radar_RadioWaveSprite),"RWave");
#ifdef MAP_ENHANCEMENTS
	Sprite2d_SetTexture(&(Radar_WaypointSprite),"radar_waypoint");
	if(!Radar_WaypointSprite.m_pTexture) {
		// create the texture if it's missing in TXD
#define WAYPOINT_R (255)
#define WAYPOINT_G (72)
#define WAYPOINT_B (77)

		RwRaster *raster = RwRasterCreate(16, 16, 0, rwRASTERTYPETEXTURE | rwRASTERFORMAT8888);

		RwUInt32 *pixels = (RwUInt32 *)RwRasterLock(raster, 0, rwRASTERLOCKWRITE);
		for(int x = 0; x < 16; x++)
			for(int y = 0; y < 16; y++)
			{
				int x2 = x < 8 ? x : 7 - (x & 7);
				int y2 = y < 8 ? y : 7 - (y & 7);
				if ((y2 >= 4 && x2 >= 4) // square in the center is transparent
					|| (x2 < 2 && y2 == 0) // two pixels on each side of first/last line are transparent
					|| (x2 < 1 && y2 == 1)) // one pixel on each side of second to first/last line is transparent
					pixels[x + y * 16] = 0;
				else if((x2 == 2 && y2 >= 2)|| (y2 == 2 && x2 >= 2) )// colored square inside
#ifdef RW_GL3
					pixels[x + y * 16] = WAYPOINT_R | (WAYPOINT_G << 8) | (WAYPOINT_B << 16) | (255 << 24);
#else
					pixels[x + y * 16] = WAYPOINT_B | (WAYPOINT_G << 8) | (WAYPOINT_R << 16) | (255 << 24);
#endif
				else
					pixels[x + y * 16] = 0xFF000000; // black
			}
		RwRasterUnlock(raster);
		Radar_WaypointSprite.m_pTexture = RwTextureCreate(raster);
		// Preserve the original operation through the C sprite interface
		RwTextureSetFilterMode((RwTexture*)Radar_WaypointSprite.m_pTexture, rwFILTERLINEAR);
#undef WAYPOINT_R
#undef WAYPOINT_G
#undef WAYPOINT_B
	}
#endif
	// Use the complete C texture dictionary owner with the original live arguments
	TxdStore_PopCurrentTxd();
}

void Radar_RemoveRadarSections()
{
	for (int i = 0; i < 8; i++)
		for (int j = 0; j < 8; j++)
			RemoveMapSection(i, j);
}

void Radar_SetBlipSprite(int32 i, int32 icon)
{
	int index = Radar_GetActualBlipArrayIndex(i);
	if (index != -1) {
		Radar_ms_RadarTrace[index].m_eRadarSprite = icon;
	}
}

int Radar_SetCoordBlip(eBlipType type, CVector pos, uint32 color, eBlipDisplay display)
{
	int nextBlip;
	for (nextBlip = 0; nextBlip < NUMRADARBLIPS; nextBlip++) {
		if (!Radar_ms_RadarTrace[nextBlip].m_bInUse)
			break;
	}
#ifdef FIX_BUGS
	if (nextBlip == NUMRADARBLIPS)
		return -1;
#endif
	Radar_ms_RadarTrace[nextBlip].m_eBlipType = type;
	Radar_ms_RadarTrace[nextBlip].m_nColor = RADAR_TRACE_MAGENTA;
	Radar_ms_RadarTrace[nextBlip].m_bDim = true;
	Radar_ms_RadarTrace[nextBlip].m_bInUse = true;
	Radar_ms_RadarTrace[nextBlip].m_bShortRange = false;
	Radar_ms_RadarTrace[nextBlip].m_Radius = 1.0f;
	*(CVector*)&Radar_ms_RadarTrace[nextBlip].m_vec2DPos = pos;
	*(CVector*)&Radar_ms_RadarTrace[nextBlip].m_vecPos = pos;
	Radar_ms_RadarTrace[nextBlip].m_nEntityHandle = 0;
	Radar_ms_RadarTrace[nextBlip].m_wScale = 1;
	Radar_ms_RadarTrace[nextBlip].m_eBlipDisplay = display;
	Radar_ms_RadarTrace[nextBlip].m_eRadarSprite = RADAR_SPRITE_NONE;
	return Radar_GetNewUniqueBlipIndex(nextBlip);
}

int Radar_SetShortRangeCoordBlip(eBlipType type, CVector pos, uint32 color, eBlipDisplay display)
{
	int index = Radar_SetCoordBlip(type, pos, color, display);
	if (index == -1)
		return -1;
	Radar_ms_RadarTrace[Radar_GetActualBlipArrayIndex(index)].m_bShortRange = true;
	return index;
}

int Radar_SetEntityBlip(eBlipType type, int32 handle, uint32 color, eBlipDisplay display)
{
	int nextBlip;
	for (nextBlip = 0; nextBlip < NUMRADARBLIPS; nextBlip++) {
		if (!Radar_ms_RadarTrace[nextBlip].m_bInUse)
			break;
	}
#ifdef FIX_BUGS
	if (nextBlip == NUMRADARBLIPS)
		return -1;
#endif
	Radar_ms_RadarTrace[nextBlip].m_eBlipType = type;
	Radar_ms_RadarTrace[nextBlip].m_nColor = RADAR_TRACE_YELLOW;
	Radar_ms_RadarTrace[nextBlip].m_bDim = true;
	Radar_ms_RadarTrace[nextBlip].m_bInUse = true;
	Radar_ms_RadarTrace[nextBlip].m_bShortRange = false;
	Radar_ms_RadarTrace[nextBlip].m_Radius = 1.0f;
	Radar_ms_RadarTrace[nextBlip].m_nEntityHandle = handle;
	Radar_ms_RadarTrace[nextBlip].m_wScale = 1;
	Radar_ms_RadarTrace[nextBlip].m_eBlipDisplay = display;
	Radar_ms_RadarTrace[nextBlip].m_eRadarSprite = RADAR_SPRITE_NONE;
	return Radar_GetNewUniqueBlipIndex(nextBlip);
}

void Radar_SetRadarMarkerState(int32 counter, bool flag)
{
	CEntity *e;
	switch (Radar_ms_RadarTrace[counter].m_eBlipType) {
	case BLIP_CAR:
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		e = ((CEntity*)CPool_GetAt(Pools_GetVehiclePool(), Radar_ms_RadarTrace[counter].m_nEntityHandle));
		//- rouz edit (ChatGPT)
		break;
	case BLIP_CHAR:
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		e = ((CEntity*)CPool_GetAt(Pools_GetPedPool(), Radar_ms_RadarTrace[counter].m_nEntityHandle));
		//- rouz edit (ChatGPT)
		break;
	case BLIP_OBJECT:
		//+ rouz edit (ChatGPT)
		// Access raw storage through the C store or pool API
		e = ((CEntity*)CPool_GetAt(Pools_GetObjectPool(), Radar_ms_RadarTrace[counter].m_nEntityHandle));
		//- rouz edit (ChatGPT)
		break;
	default:
		return;
	}

	if (e)
		ENT(e)->bHasBlip = flag;
}

void Radar_ShowRadarMarker(CVector pos, uint32 color, float radius) {
	float f1 = radius * 1.4f;
	float f2 = radius * 0.5f;
	//+ rouz edit (Claude)
	// Draw the four debug lines along the camera up and right axes
	const CMatrix *camMat = Camera_GetMatrixPtr();
	const CVector *axes[2] = { (const CVector*)&camMat->ux, (const CVector*)&camMat->rx };
	for (int a = 0; a < 2; a++)
		for (int sign = 1; sign >= -1; sign -= 2) {
			const CVector *d = axes[a];
			float p1x = pos.x + sign*d->x*f1, p1y = pos.y + sign*d->y*f1, p1z = pos.z + sign*d->z*f1;
			float p2x = pos.x + sign*d->x*f2, p2y = pos.y + sign*d->y*f2, p2z = pos.z + sign*d->z*f2;
			TheScripts_ScriptDebugLine3D(p1x, p1y, p1z, p2x, p2y, p2z, color, color);
		}
	//- rouz edit (Claude)
}

void Radar_ShowRadarTrace(float x, float y, uint32 size, uint8 red, uint8 green, uint8 blue, uint8 alpha)
{
	if (!Hud_m_Wants_To_Draw_Hud || Camera_GetWideScreenOn())
		return;

	RadarDrawSolidRect(Rect_Make(x - SCREEN_SCALE_X(size + 1.0f), y - SCREEN_SCALE_Y(size + 1.0f), SCREEN_SCALE_X(size + 1.0f) + x, SCREEN_SCALE_Y(size + 1.0f) + y), RGBA_Make(0, 0, 0, alpha));
	RadarDrawSolidRect(Rect_Make(x - SCREEN_SCALE_X(size), y - SCREEN_SCALE_Y(size), SCREEN_SCALE_X(size) + x, SCREEN_SCALE_Y(size) + y), RGBA_Make(red, green, blue, alpha));
}

void Radar_ShowRadarTraceWithHeight(float x, float y, uint32 size, uint8 red, uint8 green, uint8 blue, uint8 alpha, uint8 mode)
{
	if (!Hud_m_Wants_To_Draw_Hud || Camera_GetWideScreenOn())
		return;

	switch (mode)
	{
	case BLIP_MODE_TRIANGULAR_UP:
		size++;
		RadarDraw2DPolygon(x + SCREEN_SCALE_X(size + 3.0f), y + SCREEN_SCALE_Y(size + 2.0f), x - (SCREEN_SCALE_X(size + 3.0f)), y + SCREEN_SCALE_Y(size + 2.0f), x, y - (SCREEN_SCALE_Y(size + 3.0f)), x, y - (SCREEN_SCALE_Y(size + 3.0f)), RGBA_Make(0, 0, 0, alpha));
		RadarDraw2DPolygon(x + SCREEN_SCALE_X(size + 1.0f), y + SCREEN_SCALE_Y(size + 1.0f), x - (SCREEN_SCALE_X(size + 1.0f)), y + SCREEN_SCALE_Y(size + 1.0f), x, y - (SCREEN_SCALE_Y(size + 1.0f)), x, y - (SCREEN_SCALE_Y(size + 1.0f)), RGBA_Make(red, green, blue, alpha));
		break;
	case BLIP_MODE_TRIANGULAR_DOWN:
		size++;
		RadarDraw2DPolygon(x, y + SCREEN_SCALE_Y(size + 2.0f), x, y + SCREEN_SCALE_Y(size + 3.0f), x + SCREEN_SCALE_X(size + 3.0f), y - (SCREEN_SCALE_Y(size + 2.0f)), x - (SCREEN_SCALE_X(size + 3.0f)), y - (SCREEN_SCALE_Y(size + 2.0f)), RGBA_Make(0, 0, 0, alpha));
		RadarDraw2DPolygon(x, y + SCREEN_SCALE_Y(size + 1.0f), x, y + SCREEN_SCALE_Y(size + 1.0f), x + SCREEN_SCALE_X(size + 1.0f), y - (SCREEN_SCALE_Y(size + 1.0f)), x - (SCREEN_SCALE_X(size + 1.0f)), y - (SCREEN_SCALE_Y(size + 1.0f)), RGBA_Make(red, green, blue, alpha));
		break;
	case BLIP_MODE_SQUARE:
		RadarDrawSolidRect(Rect_Make(x - SCREEN_SCALE_X(size + 1.0f), y - SCREEN_SCALE_Y(size + 1.0f), SCREEN_SCALE_X(size + 1.0f) + x, SCREEN_SCALE_Y(size + 1.0f) + y), RGBA_Make(0, 0, 0, alpha));
		RadarDrawSolidRect(Rect_Make(x - SCREEN_SCALE_X(size), y - SCREEN_SCALE_Y(size), SCREEN_SCALE_X(size) + x, SCREEN_SCALE_Y(size) + y), RGBA_Make(red, green, blue, alpha));
		break;
	}
}

void Radar_Shutdown()
{
	Sprite2d_Delete(&(Radar_CentreSprite));
	Sprite2d_Delete(&(Radar_MapHereSprite));
	Sprite2d_Delete(&(Radar_NorthSprite));
	Sprite2d_Delete(&(Radar_AverySprite));
	Sprite2d_Delete(&(Radar_BikerSprite));
	Sprite2d_Delete(&(Radar_CortezSprite));
	Sprite2d_Delete(&(Radar_DiazSprite));
	Sprite2d_Delete(&(Radar_KentSprite));
	Sprite2d_Delete(&(Radar_LawyerSprite));
	Sprite2d_Delete(&(Radar_PhilSprite));
	Sprite2d_Delete(&(Radar_BikersSprite));
	Sprite2d_Delete(&(Radar_BoatyardSprite));
	Sprite2d_Delete(&(Radar_MalibuClubSprite));
	Sprite2d_Delete(&(Radar_CubansSprite));
	Sprite2d_Delete(&(Radar_FilmSprite));
	Sprite2d_Delete(&(Radar_GunSprite));
	Sprite2d_Delete(&(Radar_HaitiansSprite));
	Sprite2d_Delete(&(Radar_HardwareSprite));
	Sprite2d_Delete(&(Radar_SaveHouseSprite));
	Sprite2d_Delete(&(Radar_StripSprite));
	Sprite2d_Delete(&(Radar_IceSprite));
	Sprite2d_Delete(&(Radar_KCabsSprite));
	Sprite2d_Delete(&(Radar_LovefistSprite));
	Sprite2d_Delete(&(Radar_PrintworksSprite));
	Sprite2d_Delete(&(Radar_PropertySprite));
	Sprite2d_Delete(&(Radar_SunYardSprite));
	Sprite2d_Delete(&(Radar_SpraySprite));
	Sprite2d_Delete(&(Radar_TShirtSprite));
	Sprite2d_Delete(&(Radar_TommySprite));
	Sprite2d_Delete(&(Radar_PhoneSprite));
	Sprite2d_Delete(&(Radar_RadioWildstyleSprite));
	Sprite2d_Delete(&(Radar_RadioFlashSprite));
	Sprite2d_Delete(&(Radar_RadioKChatSprite));
	Sprite2d_Delete(&(Radar_RadioFeverSprite));
	Sprite2d_Delete(&(Radar_RadioVRockSprite));
	Sprite2d_Delete(&(Radar_RadioVCPRSprite));
	Sprite2d_Delete(&(Radar_RadioEspantosoSprite));
	Sprite2d_Delete(&(Radar_RadioEmotionSprite));
	Sprite2d_Delete(&(Radar_RadioWaveSprite));
#ifdef MAP_ENHANCEMENTS
	Sprite2d_Delete(&(Radar_WaypointSprite));
#endif
	Radar_RemoveRadarSections();
}

void Radar_StreamRadarSections(const CVector *posn)
{
	if (!Streaming_ms_disableStreaming)
		Radar_StreamRadarSectionsXY(Floor((RADAR_MAX_X + posn->x) / RADAR_TILE_SIZE), Ceil((RADAR_NUM_TILES - 1) - (RADAR_MAX_Y + posn->y) / RADAR_TILE_SIZE));
}

void Radar_StreamRadarSectionsXY(int32 x, int32 y)
{
	for (int i = 0; i < RADAR_NUM_TILES; ++i) {
		for (int j = 0; j < RADAR_NUM_TILES; ++j) {
			if ((i >= x - 1 && i <= x + 1) && (j >= y - 1 && j <= y + 1))
				RequestMapSection(i, j);
			else
				RemoveMapSection(i, j);
		};
	};
}

void Radar_TransformRealWorldToTexCoordSpace(CVector2D *out, const CVector2D *in, int32 x, int32 y)
{
	out->x = in->x - (x * RADAR_TILE_SIZE + RADAR_MIN_X);
	out->y = -(in->y - ((RADAR_NUM_TILES - y) * RADAR_TILE_SIZE + RADAR_MIN_Y));
	out->x /= RADAR_TILE_SIZE;
	out->y /= RADAR_TILE_SIZE;
}

void Radar_TransformRadarPointToRealWorldSpace(CVector2D *out, const CVector2D *in)
{
	// Delegate to the C implementation
	RadarMath_TransformRadarPointToRealWorldSpace(&out->x, &in->x, Radar_cachedSin, Radar_cachedCos, &vec2DRadarOrigin.x, Radar_m_radarRange);
}

// Radar space goes from -1.0 to 1.0 in x and y, top right is (1.0, 1.0)
void Radar_TransformRadarPointToScreenSpace(CVector2D *out, const CVector2D *in)
{
	if (Frontend_GetMenuMapActive()) {
		// Fetch the menu map geometry through the C frontend API
		float mapCenterX, mapCenterY, mapSize;
		Frontend_GetMapGeometry(&mapCenterX, &mapCenterY, &mapSize);
		out->x = (mapCenterX - mapSize) + (MENU_MAP_LENGTH / 2 + MENU_MAP_LEFT_OFFSET + in->x) * mapSize * MENU_MAP_WIDTH_SCALE * 2.0f / MENU_MAP_LENGTH;
		out->y = (mapCenterY - mapSize) + (MENU_MAP_LENGTH / 2 - MENU_MAP_TOP_OFFSET - in->y) * mapSize * MENU_MAP_HEIGHT_SCALE * 2.0f / MENU_MAP_LENGTH;
	} else {
#ifdef FIX_BUGS
		out->x = (in->x + 1.0f) * 0.5f * SCREEN_SCALE_X(RADAR_WIDTH) + SCREEN_SCALE_X(RADAR_LEFT);
#else
		out->x = (in->x + 1.0f) * 0.5f * SCREEN_SCALE_X(RADAR_WIDTH) + RADAR_LEFT;
#endif
		out->y = (1.0f - in->y) * 0.5f * SCREEN_SCALE_Y(RADAR_HEIGHT) + SCREEN_SCALE_FROM_BOTTOM(RADAR_BOTTOM + RADAR_HEIGHT);
	}
}

void Radar_TransformRealWorldPointToRadarSpace(CVector2D *out, const CVector2D *in)
{
	// Delegate to the C implementation
	RadarMath_TransformRealWorldPointToRadarSpace(&out->x, &in->x, Radar_cachedSin, Radar_cachedCos, &vec2DRadarOrigin.x, Radar_m_radarRange);
}

void
Radar_CalculateCachedSinCos()
{
	if (/*Camera_GetActiveCamMode() == CAMERA_MODE_TOPDOWN || TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED || */
		Frontend_GetMenuMapActive() ) {
		Radar_cachedSin = 0.0f;
		Radar_cachedCos = 1.0f;
	} else if (Camera_GetLookDirection() == LOOKING_FORWARD) {
		Radar_cachedSin = Sin(CameraForwardHeading());
		Radar_cachedCos = Cos(CameraForwardHeading());
	} else {
		CVector forward;
		CEntity *target = Camera_GetActiveCamTargetEntity(); // rouz edit (Claude)

		if (Camera_GetActiveCamMode() == CAMERA_MODE_1STPERSON) {
			forward = *(CVector*)&MAT(target)->fx;
			VectorMath_Normalise(&forward);	// a bit useless...
		}
		else {
			//+ rouz edit (Claude)
			// Target position minus the camera source before looking behind
			const CVector *src = Camera_GetActiveCamSourceBeforeLookBehindPtr();
			forward.x = POS(target).x - src->x;
			forward.y = POS(target).y - src->y;
			forward.z = POS(target).z - src->z;
			//- rouz edit (Claude)
		}

		Radar_cachedSin = Sin(VecHeading(&forward));
		Radar_cachedCos = Cos(VecHeading(&forward));
	}
}

void
Radar_InitFrontEndMap()
{
	Radar_CalculateCachedSinCos();
	vec2DRadarOrigin.x = 0.0f;
	vec2DRadarOrigin.y = 0.0f;
	Radar_m_radarRange = MENU_MAP_LENGTH_UNIT; // just affects the multiplier in TransformRadarPointToScreenSpace
	for (int i = 0; i < NUM_MAP_LEGENDS; i++) {
		Radar_MapLegendList[i] = RADAR_SPRITE_NONE;
	}
	Radar_MapLegendCounter = 0;
	Radar_ArrowBlipColour1 = RGBA_Make(0, 0, 0, 0);
	Radar_ArrowBlipColour2 = RGBA_Make(0, 0, 0, 0);
}

void
Radar_DrawYouAreHereSprite(float x, float y)
{
	static uint32 lastChange = 0;
	static bool show = true;

	if (show) {
		if (Timer_GetTimeInMillisecondsPauseMode() - lastChange > 500) {
			lastChange = Timer_GetTimeInMillisecondsPauseMode();
			show = !show;
		}
	} else {
		if (Timer_GetTimeInMillisecondsPauseMode() - lastChange > 200) {
			lastChange = Timer_GetTimeInMillisecondsPauseMode();
			show = !show;
		}
	}

	if (show) {
		const float left = x - SCREEN_SCALE_X(8.0f);
		const float top = y - SCREEN_SCALE_Y(40.0f);
		const float right = x + SCREEN_SCALE_X(40.0);
		const float bottom = y + SCREEN_SCALE_Y(8.0f);
		RadarDrawRect(&(Radar_MapHereSprite),Rect_Make(left + SCREEN_SCALE_X(2.f), top + SCREEN_SCALE_Y(2.f), right + SCREEN_SCALE_X(2.f), bottom + SCREEN_SCALE_Y(2.f)),
			RGBA_Make(0, 0, 0, 255));

		RadarDrawRect(&(Radar_MapHereSprite),Rect_Make(left, top, right, bottom), RGBA_Make(255, 255, 255, 255));

		Font_SetWrapx(right + SCREEN_SCALE_X(28.0f));
		Font_SetRightJustifyWrap(right);
		Font_SetBackGroundOnlyTextOff();
		Font_SetColor(RGBA_Make(255, 150, 225, 255));
		Font_SetDropShadowPosition(2);
		Font_SetDropColor(RGBA_Make(0, 0, 0, 255));
		Font_SetCentreOff();
		Font_SetRightJustifyOff();
		Font_SetFontStyle(FONT_LOCALE(FONT_HEADING));
		Font_SetScale(SCREEN_SCALE_X(0.65f), SCREEN_SCALE_Y(0.95f));
		Font_PrintString(right, top, Text_Get(&TheText,"MAP_YAH"));
		Font_SetDropShadowPosition(0);
		Font_DrawFonts();
	}
	Radar_MapLegendList[Radar_MapLegendCounter++] = RADAR_SPRITE_MAP_HERE;
}

#ifdef MAP_ENHANCEMENTS
void
Radar_ToggleTargetMarker(float x, float y)
{
	if (Radar_TargetMarkerId == -1) {
		int nextBlip;
		for (nextBlip = NUMRADARBLIPS-1; nextBlip >= 0; nextBlip--) {
			if (!Radar_ms_RadarTrace[nextBlip].m_bInUse)
				break;
		}
		
		if (nextBlip == 0)
			return;
			
		Radar_ms_RadarTrace[nextBlip].m_eBlipType = BLIP_COORD;
		Radar_ms_RadarTrace[nextBlip].m_nColor = RADAR_TRACE_GRAY;
		Radar_ms_RadarTrace[nextBlip].m_bDim = 0;
		Radar_ms_RadarTrace[nextBlip].m_bInUse = 1;
		Radar_ms_RadarTrace[nextBlip].m_Radius = 1.0f;
		CVector pos = { x, y, 0.0f };
		Radar_TargetMarkerPos = pos;
		*(CVector*)&Radar_ms_RadarTrace[nextBlip].m_vec2DPos = pos;
		*(CVector*)&Radar_ms_RadarTrace[nextBlip].m_vecPos = pos;
		Radar_ms_RadarTrace[nextBlip].m_nEntityHandle = 0;
		Radar_ms_RadarTrace[nextBlip].m_wScale = 5;
		Radar_ms_RadarTrace[nextBlip].m_eBlipDisplay = BLIP_DISPLAY_BLIP_ONLY;
		Radar_ms_RadarTrace[nextBlip].m_eRadarSprite = RADAR_SPRITE_WAYPOINT;
		Radar_TargetMarkerId = Radar_GetNewUniqueBlipIndex(nextBlip);
	} else {
		Radar_ClearBlip(Radar_TargetMarkerId);
		Radar_TargetMarkerId = -1;
	}
}
#endif

_Static_assert(BLIP_MODE_TRIANGULAR_UP == 0 && BLIP_MODE_TRIANGULAR_DOWN == 1 && BLIP_MODE_SQUARE == 2, "Blip modes are mirrored in RadarMath.c");

void
Radar_DrawEntityBlip(int32 blipId)
{
	CVector2D out;
	CVector2D in;
	CEntity *blipEntity;
	switch (Radar_ms_RadarTrace[blipId].m_eBlipType) {
		case BLIP_CAR:
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			blipEntity = ((CEntity*)CPool_GetAt(Pools_GetVehiclePool(), Radar_ms_RadarTrace[blipId].m_nEntityHandle));
			//- rouz edit (ChatGPT)
			break;
		case BLIP_CHAR:
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			blipEntity = ((CEntity*)CPool_GetAt(Pools_GetPedPool(), Radar_ms_RadarTrace[blipId].m_nEntityHandle));
			//- rouz edit (ChatGPT)
			if (blipEntity != nil) {
				if (PedInVehicle(blipEntity))
					blipEntity = (CEntity*)PED(blipEntity)->m_pMyVehicle;
			}
			break;
		case BLIP_OBJECT:
			//+ rouz edit (ChatGPT)
			// Access raw storage through the C store or pool API
			blipEntity = ((CEntity*)CPool_GetAt(Pools_GetObjectPool(), Radar_ms_RadarTrace[blipId].m_nEntityHandle));
			//- rouz edit (ChatGPT)
			break;
		default:
			break;
	}
	if (blipEntity) {
		uint32 color = Radar_GetRadarTraceColour(Radar_ms_RadarTrace[blipId].m_nColor, Radar_ms_RadarTrace[blipId].m_bDim);
		if (Radar_ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_BOTH || Radar_ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_MARKER_ONLY) {
			if (TheScripts_DbgFlag) {
				Radar_ShowRadarMarker(POS(blipEntity), color, Radar_ms_RadarTrace[blipId].m_Radius);
				// Delegate the step of the debug marker to the C implementation
				Radar_ms_RadarTrace[blipId].m_Radius = Radar_DebugRadiusStep(Radar_ms_RadarTrace[blipId].m_Radius);
			}
		}
		if (Radar_ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_BOTH || Radar_ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_BLIP_ONLY) {
			Radar_TransformRealWorldPointToRadarSpace(&in, (const CVector2D*)&POS(blipEntity));
			float dist = Radar_LimitRadarPoint(&in);
			Radar_TransformRadarPointToScreenSpace(&out, &in);
			if (!Radar_ms_RadarTrace[blipId].m_bShortRange || dist <= 1.0f || Frontend_GetMenuMapActive()) {
				if (Radar_ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_NONE) {
					Radar_DrawRadarSprite(Radar_ms_RadarTrace[blipId].m_eRadarSprite, out.x, out.y, Radar_CalculateBlipAlpha(dist));
				} else {
					const CVector *pos = PlayerInfo_FindPlayerCentreOfWorld_NoSniperShiftP();
					const CVector *blipPos = &POS(blipEntity);
					// Delegate the choice of the shape to the C implementation
					uint8 mode = Radar_BlipHeightMode(blipPos->z, pos->z);
					Radar_ShowRadarTraceWithHeight(out.x, out.y, Radar_ms_RadarTrace[blipId].m_wScale, (uint8)(color >> 24), (uint8)(color >> 16), (uint8)(color >> 8), 255, mode);

					if (Frontend_GetMenuMapActive()) {
						bool alreadyThere = false;
						for (int i = 0; i < NUM_MAP_LEGENDS; i++) {
							if (Radar_MapLegendList[i] == -2)
								alreadyThere = true;
						}
						if (!alreadyThere) {
							Radar_MapLegendList[Radar_MapLegendCounter] = -2;
							Radar_MapLegendCounter++;
							Radar_ArrowBlipColour2 = RGBA_Make((uint8)(color >> 24), (uint8)(color >> 16), (uint8)(color >> 8), 255);
						}
					}
				}
			}
		}
	}
}

void
Radar_DrawCoordBlip(int32 blipId)
{
	CVector2D out;
	CVector2D in;
	if (Radar_ms_RadarTrace[blipId].m_eBlipType != BLIP_CONTACT_POINT || !TheScripts_IsPlayerOnAMission()) {

		uint32 color = Radar_GetRadarTraceColour(Radar_ms_RadarTrace[blipId].m_nColor, Radar_ms_RadarTrace[blipId].m_bDim);
		if (Radar_ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_BOTH || Radar_ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_MARKER_ONLY) {
			if (TheScripts_DbgFlag) {
				Radar_ShowRadarMarker(*(CVector*)&Radar_ms_RadarTrace[blipId].m_vecPos, color, Radar_ms_RadarTrace[blipId].m_Radius);
				// Delegate the step of the debug marker to the C implementation
				Radar_ms_RadarTrace[blipId].m_Radius = Radar_DebugRadiusStep(Radar_ms_RadarTrace[blipId].m_Radius);
			}
		}
		if (Radar_ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_BOTH || Radar_ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_BLIP_ONLY) {
			Radar_TransformRealWorldPointToRadarSpace(&in, (const CVector2D*)&Radar_ms_RadarTrace[blipId].m_vec2DPos);
			float dist = Radar_LimitRadarPoint(&in);
			Radar_TransformRadarPointToScreenSpace(&out, &in);
			if (!Radar_ms_RadarTrace[blipId].m_bShortRange || dist <= 1.0f || Frontend_GetMenuMapActive()) {
				if (Radar_ms_RadarTrace[blipId].m_eRadarSprite != RADAR_SPRITE_NONE) {
					Radar_DrawRadarSprite(Radar_ms_RadarTrace[blipId].m_eRadarSprite, out.x, out.y, Radar_CalculateBlipAlpha(dist));
				} else {
					const CVector *pos = PlayerInfo_FindPlayerCentreOfWorld_NoSniperShiftP();
					const CVector *blipPos = (const CVector*)&Radar_ms_RadarTrace[blipId].m_vecPos;
					// Delegate the choice of the shape to the C implementation
					uint8 mode = Radar_BlipHeightMode(blipPos->z, pos->z);
					Radar_ShowRadarTraceWithHeight(out.x, out.y, Radar_ms_RadarTrace[blipId].m_wScale, (uint8)(color >> 24), (uint8)(color >> 16), (uint8)(color >> 8), 255, mode);

					if (Frontend_GetMenuMapActive()) {
						bool alreadyThere = false;
						for (int i = 0; i < NUM_MAP_LEGENDS; i++) {
							if (Radar_MapLegendList[i] == -1)
								alreadyThere = true;
						}
						if (!alreadyThere) {
							Radar_MapLegendList[Radar_MapLegendCounter] = -1;
							Radar_MapLegendCounter++;
							Radar_ArrowBlipColour1 = RGBA_Make((uint8)(color >> 24), (uint8)(color >> 16), (uint8)(color >> 8), 255);
						}
					}
				}
			}
		}
	}
}

void
Radar_DrawLegend(int32 x, int32 y, int32 sprite)
{
	if (sprite < 0) {
		static uint32 lastChange = 0;
		static int8 blipMode = 0;

		CRGBA color;
		if (sprite == -1) {
			color = Radar_ArrowBlipColour1;
		} else {
			color = Radar_ArrowBlipColour2;
		}

		if (Timer_GetTimeInMillisecondsPauseMode() - lastChange > 600) {
			lastChange = Timer_GetTimeInMillisecondsPauseMode();
			if ( blipMode == 2 )
				blipMode = 0;
			else
				++blipMode;
		}

		switch (blipMode) {
			case BLIP_MODE_TRIANGULAR_UP:
				RadarDraw2DPolygon(x + SCREEN_SCALE_X(14.0f), y + SCREEN_SCALE_Y(13.0f), x + SCREEN_SCALE_X(2.0f), y + SCREEN_SCALE_Y(13.0f), x + SCREEN_SCALE_X(8.f), y + SCREEN_SCALE_Y(2.0f), x + SCREEN_SCALE_X(8.f), y + SCREEN_SCALE_Y(2.0f), RGBA_Make(0, 0, 0, 255));
				RadarDraw2DPolygon(x + SCREEN_SCALE_X(12.0f), y + SCREEN_SCALE_Y(12.0f), x + SCREEN_SCALE_X(4.0f), y + SCREEN_SCALE_Y(12.0f), x + SCREEN_SCALE_X(8.f), y + SCREEN_SCALE_Y(4.0f), x + SCREEN_SCALE_X(8.f), y + SCREEN_SCALE_Y(4.0f), color);
				break;
			case BLIP_MODE_TRIANGULAR_DOWN:
				RadarDraw2DPolygon(x + SCREEN_SCALE_X(8.0f), y + SCREEN_SCALE_Y(14.0f), x + SCREEN_SCALE_X(8.0f), y + SCREEN_SCALE_Y(14.0f), x + SCREEN_SCALE_X(2.f), y + SCREEN_SCALE_Y(3.0f), x + SCREEN_SCALE_X(2.f), y + SCREEN_SCALE_Y(3.0f), RGBA_Make(0, 0, 0, 255));
				RadarDraw2DPolygon(x + SCREEN_SCALE_X(8.0f), y + SCREEN_SCALE_Y(12.0f), x + SCREEN_SCALE_X(8.0f), y + SCREEN_SCALE_Y(12.0f), x + SCREEN_SCALE_X(12.f), y + SCREEN_SCALE_Y(4.0f), x + SCREEN_SCALE_X(4.f), y + SCREEN_SCALE_Y(4.0f), color);
				break;
			case BLIP_MODE_SQUARE:
				RadarDrawSolidRect(Rect_Make(x + SCREEN_SCALE_X(4.0f), y + SCREEN_SCALE_Y(3.0f), SCREEN_SCALE_X(12.0f) + x, SCREEN_SCALE_Y(12.0f) + y), RGBA_Make(0, 0, 0, 255));
				RadarDrawSolidRect(Rect_Make(x + SCREEN_SCALE_X(5.0f), y + SCREEN_SCALE_Y(4.0f), SCREEN_SCALE_X(11.0f) + x, SCREEN_SCALE_Y(11.0f) + y), color);
				break;
		}

	} else {
		RadarDrawRect(Radar_RadarSprites[sprite],Rect_Make(x, y, x + SCREEN_SCALE_X(16.f), y + SCREEN_SCALE_X(16.f)), RGBA_Make(255, 255, 255, 255));
	}

	wchar *text;
	switch ( sprite ) {
		case RADAR_SPRITE_ENTITY_BLIP:
			text = Text_Get(&TheText,"LG_38");
		break;
		case RADAR_SPRITE_COORD_BLIP:
			text = Text_Get(&TheText,"LG_35");
		break;
		case RADAR_SPRITE_MAP_HERE:
			text = Text_Get(&TheText,"LG_01");
		break;
		case RADAR_SPRITE_AVERY:
			text = Text_Get(&TheText,"LG_02");
		break;
		case RADAR_SPRITE_BIKER:
			text = Text_Get(&TheText,"LG_03");
		break;
		case RADAR_SPRITE_CORTEZ:
			text = Text_Get(&TheText,"LG_04");
		break;
		case RADAR_SPRITE_DIAZ:
			text = Text_Get(&TheText,"LG_05");
		break;
		case RADAR_SPRITE_KENT:
			text = Text_Get(&TheText,"LG_06");
		break;
		case RADAR_SPRITE_LAWYER:
			text = Text_Get(&TheText,"LG_07");
		break;
		case RADAR_SPRITE_PHIL:
			text = Text_Get(&TheText,"LG_08");
		break;
		case RADAR_SPRITE_BIKERS:
			text = Text_Get(&TheText,"LG_03");
		break;
		case RADAR_SPRITE_BOATYARD:
			text = Text_Get(&TheText,"LG_09");
		break;
		case RADAR_SPRITE_MALIBU_CLUB:
			text = Text_Get(&TheText,"LG_10");
		break;
		case RADAR_SPRITE_CUBANS:
			text = Text_Get(&TheText,"LG_11");
		break;
		case RADAR_SPRITE_FILM:
			text = Text_Get(&TheText,"LG_12");
		break;
		case RADAR_SPRITE_GUN:
			text = Text_Get(&TheText,"LG_13");
		break;
		case RADAR_SPRITE_HAITIANS:
			text = Text_Get(&TheText,"LG_14");
		break;
		case RADAR_SPRITE_HARDWARE:
			text = Text_Get(&TheText,"LG_15");
		break;
		case RADAR_SPRITE_SAVE:
			text = Text_Get(&TheText,"LG_16");
		break;
		case RADAR_SPRITE_STRIP:
			text = Text_Get(&TheText,"LG_37");
		break;
		case RADAR_SPRITE_ICE:
			text = Text_Get(&TheText,"LG_17");
		break;
		case RADAR_SPRITE_KCABS:
			text = Text_Get(&TheText,"LG_18");
		break;
		case RADAR_SPRITE_LOVEFIST:
			text = Text_Get(&TheText,"LG_19");
		break;
		case RADAR_SPRITE_PRINTWORKS:
			text = Text_Get(&TheText,"LG_20");
		break;
		case RADAR_SPRITE_PROPERTY:
			text = Text_Get(&TheText,"LG_21");
		break;
		case RADAR_SPRITE_SUNYARD:
			text = Text_Get(&TheText,"LG_36");
		break;
		case RADAR_SPRITE_SPRAY:
			text = Text_Get(&TheText,"LG_22");
		break;
		case RADAR_SPRITE_TSHIRT:
			text = Text_Get(&TheText,"LG_23");
		break;
		case RADAR_SPRITE_TOMMY:
			text = Text_Get(&TheText,"LG_24");
		break;
		case RADAR_SPRITE_PHONE:
			text = Text_Get(&TheText,"LG_25");
		break;
		case RADAR_SPRITE_RADIO_WILDSTYLE:
			text = Text_Get(&TheText,"LG_26");
		break;
		case RADAR_SPRITE_RADIO_FLASH:
			text = Text_Get(&TheText,"LG_27");
		break;
		case RADAR_SPRITE_RADIO_KCHAT:
			text = Text_Get(&TheText,"LG_28");
		break;
		case RADAR_SPRITE_RADIO_FEVER:
			text = Text_Get(&TheText,"LG_29");
		break;
		case RADAR_SPRITE_RADIO_VROCK:
			text = Text_Get(&TheText,"LG_30");
		break;
		case RADAR_SPRITE_RADIO_VCPR:
			text = Text_Get(&TheText,"LG_31");
		break;
		case RADAR_SPRITE_RADIO_ESPANTOSO:
			text = Text_Get(&TheText,"LG_32");
		break;
		case RADAR_SPRITE_RADIO_EMOTION:
			text = Text_Get(&TheText,"LG_33");
		break;
		case RADAR_SPRITE_RADIO_WAVE:
			text = Text_Get(&TheText,"LG_34");
		break;
#ifdef MAP_ENHANCEMENTS
        case RADAR_SPRITE_WAYPOINT:
			text = Text_Get(&TheText,"LG_38");
		break;
#endif
		default:
		break;
	}
	Font_PrintString(SCREEN_SCALE_X(20.f) + x, SCREEN_SCALE_Y(3.0f) + y, text);
}

//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
