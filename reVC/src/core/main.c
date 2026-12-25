//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
//+ rouz edit (ChatGPT)
#include "common.h"
#include <time.h>
#include "rpmatfx.h"
#include "rphanim.h"
#include "rpskin.h"
#include "rtbmp.h"
#include "rtpng.h"
#ifdef ANISOTROPIC_FILTERING
#include "rpanisot.h"
#endif

#include "main.h"
#include "CdStream.h"
#include "General.h"
#include "RwHelper.h"
#include "Clouds.h"
#include "Draw.h"
#include "Sprite2d.h"
#include "Renderer.h"
#include "Coronas.h"
#include "WaterLevel.h"
#include "Weather.h"
#include "Glass.h"
#include "WaterCannon.h"
#include "SpecialFX.h"
#include "Shadows.h"
#include "Skidmarks.h"
#include "PlayerSwim.h" // rouz edit (Claude)
#include "Antennas.h"
#include "Rubbish.h"
#include "Particle.h"
#include "Pickups.h"
#include "WeaponEffects.h"
#include "PointLights.h"
#include "Fluff.h"
#include "Replay.h"
#include "Camera.h"
#include "World.h"
#include "Ped.h"
#include "Font.h"
#include "Pad.h"
#include "Hud.h"
#include "User.h"
#include "Messages.h"
#include "Darkel.h"
#include "Garages.h"
#include "MusicManager.h"
#include "VisibilityPlugins.h"
#include "NodeName.h"
#include "DMAudio.h"
#include "CutsceneMgr.h"
#include "Lights.h"
#include "Credits.h"
#include "ZoneCull.h"
#include "Timecycle.h"
#include "TxdStore.h"
#include "FileMgr.h"
#include "Text.h"
#include "RpAnimBlend.h"
#include "Frontend.h"
#include "AnimViewer.h"
#include "Script.h"
#include "PathFind.h"
#include "Debug.h"
#include "Console.h"
#include "timebars.h"
#include "GenericGameStorage.h"
#include "MemoryCard.h"
#include "MemoryHeap.h"
#include "SceneEdit.h"
#include "debugmenu.h"
#include "Clock.h"
#include "Occlusion.h"
#include "Ropes.h"
#include "postfx.h"
#include "custompipes.h"
#ifdef REVC_SOFTWARE_POLYGONS
#include "SoftwarePolygons.h"
#include "Pools.h" // rouz edit (ChatGPT)
#include "MBlur.h" // rouz edit (ChatGPT)
#endif
#include "screendroplets.h"
#include "VarConsole.h"
#ifdef USE_OUR_VERSIONING
#include "GitSHA1.h"
#endif

//+ rouz edit (Claude)
// The C entity layouts, accessors and vector helpers used by the rouz code
#include "Bike.h"
#include "BikeLayout.h"
#include "AutomobileLayout.h"
#include "EntityLayout.h"
#include "Entity.h"
#include "EntityLogic.h"
#include "Physical.h"
#include "PhysicalForces.h"
#include "Vehicle.h"
#include "PlayerPed.h"
#include "PlayerInfo.h"
#include "Pools.h"
#include "AnimManager.h"
#include "Timer.h"
#include "Matrix.h"

#define ENT(e) Entity_GetData((CEntity*)(e))
#define MAT(e) ((CMatrix*)&Entity_GetPlaceable((CEntity*)(e))->m_matrix)
#include "EntityTypeCheck.h" // rouz edit (Claude)
#define PHYS(e) (&((CPhysicalStruct*)ENTCHK(e, ENTCHK_PHYS))->physical) // rouz edit (Claude)
#define VEH(e) (&((CVehicleStruct*)ENTCHK(e, ENTCHK_VEH))->vehicle) // rouz edit (Claude)
#define PED(e) (&((CPedStruct*)ENTCHK(e, ENTCHK_PED))->ped) // rouz edit (Claude)
#define AUTO(e) (&((CAutomobileStruct*)ENTCHK(e, ENTCHK_AUTO))->automobile) // rouz edit (Claude)
#define BIKE(e) (&((CBikeStruct*)ENTCHK(e, ENTCHK_BIKE))->bike) // rouz edit (Claude)
#define MOVESPEED(e) (*(CVector*)&PHYS(e)->m_vecMoveSpeed)
#define TURNSPEED(e) (*(CVector*)&PHYS(e)->m_vecTurnSpeed)

static CVector V3(float x, float y, float z) { CVector v = { x, y, z }; return v; }
static CVector VAdd(CVector a, CVector b) { return V3(a.x+b.x, a.y+b.y, a.z+b.z); }
static CVector VSub(CVector a, CVector b) { return V3(a.x-b.x, a.y-b.y, a.z-b.z); }
static CVector VScale(CVector a, float s) { return V3(a.x*s, a.y*s, a.z*s); }
static CVector VNeg(CVector a) { return V3(-a.x, -a.y, -a.z); }
static float VDot(CVector a, CVector b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
static float VMagSqr(CVector a) { return VDot(a, a); }
static float VMag(CVector a) { return Sqrt(VMagSqr(a)); }
static CVector Right(void *e) { CMatrix *m = MAT(e); return V3(m->rx, m->ry, m->rz); }
static CVector Forward(void *e) { CMatrix *m = MAT(e); return V3(m->fx, m->fy, m->fz); }
static CVector Up(void *e) { CMatrix *m = MAT(e); return V3(m->ux, m->uy, m->uz); }
static CVector Position(void *e) { CMatrix *m = MAT(e); return V3(m->px, m->py, m->pz); }
static void AddTurnSpeed(void *e, CVector v) { TURNSPEED(e) = VAdd(TURNSPEED(e), v); }
static void AddMoveSpeed(void *e, CVector v) { MOVESPEED(e) = VAdd(MOVESPEED(e), v); }
//- rouz edit (Claude)

GlobalScene Scene;


float FramesPerSecond = 30.0f;

bool gbPrintShite = false;
bool gbModelViewer;
#ifdef TIMEBARS
bool gbShowTimebars;
#endif
#ifdef DRAW_GAME_VERSION_TEXT
bool gbDrawVersionText; // Our addition, we think it was always enabled on !MASTER builds
#endif
#ifdef NO_MOVIES
bool gbNoMovies;
#endif

volatile int32 frameCount;

RwRGBA gColourTop;

bool gameAlreadyInitialised;

float NumberOfChunksLoaded;
#define TOTALNUMCHUNKS 95.0f

bool g_SlowMode = false;
char version_name[64];


void GameInit(void);
void SystemInit(void);
void TheGame(void);

#ifdef DEBUGMENU
void DebugMenuPopulate(void);
#endif

#ifndef FINAL
bool gbPrintMemoryUsage;
#endif

#ifdef GTA_PS2
#define WANT_TO_LOAD TheMemoryCard.m_bWantToLoad
#define FOUND_GAME_TO_LOAD TheMemoryCard.b_FoundRecentSavedGameWantToLoad
#else
#define WANT_TO_LOAD (*Frontend_GetWantToLoadPtr())
#define FOUND_GAME_TO_LOAD b_FoundRecentSavedGameWantToLoad
#endif

#ifdef NEW_RENDERER
bool gbNewRenderer;
#endif
#ifdef FIX_BUGS
// need to clear stencil for mblur fx. no idea why it works in the original game
// also for clearing out water rects in new renderer
#define CLEARMODE (rwCAMERACLEARZ | rwCAMERACLEARSTENCIL)
#else
#define CLEARMODE (rwCAMERACLEARZ)
#endif

bool bDisplayNumOfAtomicsRendered = false;
bool bDisplayPosn = false;

//+ rouz edit (Claude)
// The sprite drawing calls with rectangles and colours passed by value, as the C++ lambdas took them
static void MainDrawSolidRect(CRect r, CRGBA col) { Sprite2d_DrawSolidRect(&r, Sprite_ColourRef(&col.r, &col.g, &col.b, &col.a)); }
static void MainDrawFourColourRect(CRect r, CRGBA c0, CRGBA c1, CRGBA c2, CRGBA c3) { Sprite2d_DrawFourColourRect(&r, Sprite_ColourRef(&c0.r, &c0.g, &c0.b, &c0.a), Sprite_ColourRef(&c1.r, &c1.g, &c1.b, &c1.a), Sprite_ColourRef(&c2.r, &c2.g, &c2.b, &c2.a), Sprite_ColourRef(&c3.r, &c3.g, &c3.b, &c3.a)); }
static void MainDrawRect(Sprite2d *sprite, CRect r, CRGBA col) { Sprite2d_DrawRect(sprite, &r, Sprite_ColourRef(&col.r, &col.g, &col.b, &col.a)); }
static void MainDrawRectColours(Sprite2d *sprite, CRect r, CRGBA c0, CRGBA c1, CRGBA c2, CRGBA c3) { Sprite2d_DrawRectColours(sprite, &r, Sprite_ColourRef(&c0.r, &c0.g, &c0.b, &c0.a), Sprite_ColourRef(&c1.r, &c1.g, &c1.b, &c1.a), Sprite_ColourRef(&c2.r, &c2.g, &c2.b, &c2.a), Sprite_ColourRef(&c3.r, &c3.g, &c3.b, &c3.a)); }
//- rouz edit (Claude)

#ifdef __MWERKS__
void
debug(char *fmt, ...)
{
#ifndef MASTER
	// TODO put something here
#endif
}

void
Error(char *fmt, ...)
{
#ifndef MASTER
	// TODO put something here
#endif
}
#endif

void
ValidateVersion()
{
	int32 file = FileMgr_OpenFile("models\\coll\\peds.col", "rb");
	char buff[128];

	if ( file != -1 )
	{
		FileMgr_Seek(file, 100, SEEK_SET);
		
		for ( int i = 0; i < 128; i++ )
		{
			FileMgr_Read(file, &buff[i], sizeof(char));
			buff[i] -= 23;
			if ( buff[i] == '\0' )
				break;
			FileMgr_Seek(file, 99, SEEK_CUR);
		}
		
		if ( !strncmp(buff, "grandtheftauto3", 15) )
		{
			strncpy(version_name, &buff[15], 64);
			FileMgr_CloseFile(file);
			return;
		}
	}

	LoadingScreen("Invalid version", NULL, NULL);
	
	while(true)
	{
		;
	}
}

bool
DoRWStuffStartOfFrame(int16 TopRed, int16 TopGreen, int16 TopBlue, int16 BottomRed, int16 BottomGreen, int16 BottomBlue, int16 Alpha)
{
	CRGBA TopColor = RGBA_Make(TopRed, TopGreen, TopBlue, Alpha);
	CRGBA BottomColor = RGBA_Make(BottomRed, BottomGreen, BottomBlue, Alpha);

	Draw_CalculateAspectRatio();
	CameraSize(Scene.camera, nil, SCREEN_VIEWWINDOW, SCREEN_ASPECT_RATIO);
	VisibilityPlugins_SetRenderWareCamera(Scene.camera);
	RwCameraClear(Scene.camera, (RwRGBA *)&TopColor, CLEARMODE);

	if(!RsCameraBeginUpdate(Scene.camera))
		return false;

	// Preserve the original operation through the C sprite interface
	Sprite2d_InitPerFrame();

	if(Alpha != 0)
		MainDrawFourColourRect(Rect_Make(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT), BottomColor, BottomColor, TopColor, TopColor); // rouz edit (Claude)

	return true;
}

bool
DoRWStuffStartOfFrame_Horizon(int16 TopRed, int16 TopGreen, int16 TopBlue, int16 BottomRed, int16 BottomGreen, int16 BottomBlue, int16 Alpha)
{
	Draw_CalculateAspectRatio();
	CameraSize(Scene.camera, nil, SCREEN_VIEWWINDOW, SCREEN_ASPECT_RATIO);
	VisibilityPlugins_SetRenderWareCamera(Scene.camera);
	RwCameraClear(Scene.camera, &gColourTop, CLEARMODE);

	if(!RsCameraBeginUpdate(Scene.camera))
		return false;

	Camera_UpdateViewMatrix(); // rouz edit (Claude)
	// Enter the C sky background and horizon algorithms with the original arguments
	Clouds_RenderBackground(TopRed, TopGreen, TopBlue, BottomRed, BottomGreen, BottomBlue, Alpha);

	return true;
}

// This is certainly a very useful function
void
DoRWRenderHorizon(void)
{
	// Enter the C sky background and horizon algorithms with the original arguments
	Clouds_RenderHorizon();
}

void
DoFade(void)
{
	if(Timer_GetIsPaused())
		return;

#ifdef PS2_MENU
	if(TheMemoryCard.JustLoadedDontFadeInYet){
		TheMemoryCard.JustLoadedDontFadeInYet = false;
		TheMemoryCard.TimeStartedCountingForFade = (*Timer_GetTimeInMilliseconds());
	}
#else
	if(JustLoadedDontFadeInYet){
		JustLoadedDontFadeInYet = false;
		TimeStartedCountingForFade = (*Timer_GetTimeInMilliseconds());
	}
#endif

#ifdef PS2_MENU
	if(TheMemoryCard.StillToFadeOut){
		if((*Timer_GetTimeInMilliseconds()) - TheMemoryCard.TimeStartedCountingForFade > TheMemoryCard.TimeToStayFadedBeforeFadeOut){
			TheMemoryCard.StillToFadeOut = false;
#else
	if(StillToFadeOut){
		if((*Timer_GetTimeInMilliseconds()) - TimeStartedCountingForFade > TimeToStayFadedBeforeFadeOut){
			StillToFadeOut = false;
#endif
			Camera_Fade(3.0f, FADE_IN);
			Camera_ProcessFade();
			Camera_ProcessMusicFade();
		}else{
			Camera_SetFadeColour(0, 0, 0);
			Camera_Fade(0.0f, FADE_OUT);
			Camera_ProcessFade();
		}
	}

	// Route gameplay fades through the active framebuffer capture // rouz edit (ChatGPT)
	if(Draw_FadeValue != 0 || Frontend_GetPrefsBrightness() < 256){
		Sprite2d *splash = LoadSplash(nil);

		CRGBA fadeColor;
		CRect rect;
		// Initialize rectangle bounds at the former local constructor boundary
		Rect_Init(&rect);
		int fadeValue = Draw_FadeValue;
		float brightness = Min(Frontend_GetPrefsBrightness(), 256);
		if(brightness <= 50)
			brightness = 50;
		if(Frontend_GetMenuActive())
			brightness = 256;

		if(Camera_GetFadeTargetIsSplashScreen())
			fadeValue = 0;

		float fade = fadeValue + 256 - brightness;
		if(fade == 0){
			fadeColor.r = 0;
			fadeColor.g = 0;
			fadeColor.b = 0;
			fadeColor.a = 0;
		}else{
			fadeColor.r = fadeValue * Draw_FadeRed / fade;
			fadeColor.g = fadeValue * Draw_FadeGreen / fade;
			fadeColor.b = fadeValue * Draw_FadeBlue / fade;
			int alpha = 255 - brightness*(256 - fadeValue)/256;
			if(alpha < 0)
				alpha = 0;
			fadeColor.a = alpha;
		}

		Camera_GetScreenRect(&rect);
		MainDrawSolidRect(rect, fadeColor); // rouz edit (Claude)

		if(Draw_FadeValue != 0 && Camera_GetFadeTargetIsSplashScreen()){
			RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);
			fadeColor.r = 255;
			fadeColor.g = 255;
			fadeColor.b = 255;
			fadeColor.a = Draw_FadeValue;
			MainDrawRectColours(splash,Rect_Make(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT), fadeColor, fadeColor, fadeColor, fadeColor); // rouz edit (Claude)
		}
	}
}

bool
RwGrabScreen(RwCamera *camera, RwChar *filename)
{
	char temp[255];
	RwImage *pImage = RsGrabScreen(camera);
	bool result = true;

	if (pImage == nil)
		return false;

	strcpy(temp, FileMgr_GetRootDirName());
	strcat(temp, filename);

#ifndef LIBRW
	if (RtBMPImageWrite(pImage, &temp[0]) == nil)
#else
	if (RtPNGImageWrite(pImage, &temp[0]) == nil)
#endif
		result = false;
	RwImageDestroy(pImage);
	return result;
}

#define TILE_WIDTH 576
#define TILE_HEIGHT 432

#ifdef REVC_SOFTWARE_POLYGONS
static volatile unsigned long long softwareDisplayedFrames = 0; // rouz edit (Claude): read by the controls window thread, a torn read only affects the displayed count
#endif

void
DoRWStuffEndOfFrame(void)
{
	// Include final on-screen diagnostics in the pending software framebuffer // rouz edit (ChatGPT)
	Debug_DisplayScreenStrings();	// custom
	Debug_DebugDisplayTextBuffer();
	FlushObrsPrintfs();
	#ifdef REVC_SOFTWARE_POLYGONS
	// Present the completed software scene and overlays together
	if(SoftwarePolygons_FramePending()){
		SoftwarePolygons_EndWorldEffects();
		SoftwarePolygons_Present();
	}
#endif
		RwCameraEndUpdate(Scene.camera);
	RsCameraShowRaster(Scene.camera);
	// Count completed game presentations for the auxiliary FPS display
	#ifdef REVC_SOFTWARE_POLYGONS
	softwareDisplayedFrames++; // rouz edit (Claude)
#endif
	#ifndef MASTER
	char s[48];
#ifdef THIS_IS_STUPID
	if (Pad_GetLeftShockJustDown(Pad_GetPad(1))) {
		// try using both controllers for this thing... crazy bastards
		if (Pad_GetRightStickY(Pad_GetPad(0)) > 0) {
			sprintf(s, "screen%d%d.ras", Clock_hours, Clock_minutes);
			// TODO
			//RtTileRender(Scene.camera, TILE_WIDTH * 2, TILE_HEIGHT * 2, TILE_WIDTH, TILE_HEIGHT, &NewTileRendererCB, nil, s);
		} else {
			sprintf(s, "screen%d%d.bmp", Clock_hours, Clock_minutes);
			RwGrabScreen(Scene.camera, s);
		}
	}
#else
	if (Pad_GetLeftShockJustDown(Pad_GetPad(1)) || Input_GetFJustDown(11)) { // rouz edit (ChatGPT)
		sprintf(s, "screen_%011lld.png", time(nil));
		RwGrabScreen(Scene.camera, s);
	}
#endif
#endif // !MASTER
}

static RwBool 
PluginAttach(void)
{
	if( !RpWorldPluginAttach() )
	{
		printf("Couldn't attach world plugin\n");
		
		return FALSE;
	}
	
	if( !RpSkinPluginAttach() )
	{
		printf("Couldn't attach RpSkin plugin\n");
		
		return FALSE;
	}
#ifndef LIBRW
	if (!RtAnimInitialize())
	{
		return FALSE;
	}
#endif
	if( !RpHAnimPluginAttach() )
	{
		printf("Couldn't attach RpHAnim plugin\n");
		
		return FALSE;
	}
	
	if( !NodeNamePluginAttach() )
	{
		printf("Couldn't attach node name plugin\n");
		
		return FALSE;
	}
	
	if( !VisibilityPlugins_PluginAttach() )
	{
		printf("Couldn't attach visibility plugins\n");
		
		return FALSE;
	}
	
	if( !RpAnimBlendPluginAttach() )
	{
		printf("Couldn't attach RpAnimBlend plugin\n");
		
		return FALSE;
	}
	
	if( !RpMatFXPluginAttach() )
	{
		printf("Couldn't attach RpMatFX plugin\n");
		
		return FALSE;
	}
#ifdef ANISOTROPIC_FILTERING
	RpAnisotPluginAttach();
#endif
#ifdef EXTENDED_PIPELINES
	CustomPipes_CustomPipeRegister();
#endif

	return TRUE;
}

#ifdef GTA_PS2
#define NUM_PREALLOC_ATOMICS 1800
#define NUM_PREALLOC_CLUMPS 80
#define NUM_PREALLOC_FRAMES 2600
#define NUM_PREALLOC_GEOMETRIES 850
#define NUM_PREALLOC_TEXDICTS 121
#define NUM_PREALLOC_TEXTURES 1700
#define NUM_PREALLOC_MATERIALS 2600
bool preAlloc;

void
PreAllocateRwObjects(void)
{
	int i;

	PUSH_MEMID(MEMID_PRE_ALLOC);
	void **tmp = (void**)malloc(sizeof(void*)*0x8000); // rouz edit (ChatGPT)
	preAlloc = true;

	for(i = 0; i < NUM_PREALLOC_ATOMICS; i++)
		tmp[i] = RpAtomicCreate();
	for(i = 0; i < NUM_PREALLOC_ATOMICS; i++)
		RpAtomicDestroy((RpAtomic*)tmp[i]);

	for(i = 0; i < NUM_PREALLOC_CLUMPS; i++)
		tmp[i] = RpClumpCreate();
	for(i = 0; i < NUM_PREALLOC_CLUMPS; i++)
		RpClumpDestroy((RpClump*)tmp[i]);

	for(i = 0; i < NUM_PREALLOC_FRAMES; i++)
		tmp[i] = RwFrameCreate();
	for(i = 0; i < NUM_PREALLOC_FRAMES; i++)
		RwFrameDestroy((RwFrame*)tmp[i]);

	for(i = 0; i < NUM_PREALLOC_GEOMETRIES; i++)
		tmp[i] = RpGeometryCreate(0, 0, 0);
	for(i = 0; i < NUM_PREALLOC_GEOMETRIES; i++)
		RpGeometryDestroy((RpGeometry*)tmp[i]);

	for(i = 0; i < NUM_PREALLOC_TEXDICTS; i++)
		tmp[i] = RwTexDictionaryCreate();
	for(i = 0; i < NUM_PREALLOC_TEXDICTS; i++)
		RwTexDictionaryDestroy((RwTexDictionary*)tmp[i]);

	for(i = 0; i < NUM_PREALLOC_TEXTURES; i++)
		tmp[i] = RwTextureCreate(RwRasterCreate(0, 0, 0, 0));
	for(i = 0; i < NUM_PREALLOC_TEXDICTS; i++)
		RwTextureDestroy((RwTexture*)tmp[i]);

	for(i = 0; i < NUM_PREALLOC_MATERIALS; i++)
		tmp[i] = RpMaterialCreate();
	for(i = 0; i < NUM_PREALLOC_MATERIALS; i++)
		RpMaterialDestroy((RpMaterial*)tmp[i]);

	free(tmp); // rouz edit (ChatGPT)
	preAlloc = false;
	POP_MEMID();
}
#endif

static RwBool 
Initialise3D(void *param)
{
	PUSH_MEMID(MEMID_RENDER);

#ifndef MASTER
	VarConsole_AddBool(&VarConsole,"Display number of atomics rendered", &bDisplayNumOfAtomicsRendered, true); // rouz edit (ChatGPT)
	VarConsole_AddBool(&VarConsole,"Display posn and framerate", &bDisplayPosn, true); // rouz edit (ChatGPT)
#endif

	if (RsRwInitialize(param))
	{
		POP_MEMID();

#ifdef DEBUGMENU
		DebugMenuInit();
		DebugMenuPopulate();
#endif // !DEBUGMENU
		return Game_InitialiseRenderWare();
	}
	POP_MEMID();

	return (FALSE);
}

static void 
Terminate3D(void)
{
	Game_ShutdownRenderWare();
#ifdef DEBUGMENU
	DebugMenuShutdown();
#endif // !DEBUGMENU
	
	RsRwTerminate();

	return;
}

Sprite2d splash;
static void Sprite2d_Exit_splash(void)
{
    // Destroy this original object group in its former reverse array order
    Sprite2d_DeinitArray(&splash,(size_t)(1));
}
static int Sprite2d_Start_splash(void)
{
    // Initialize at the original definition boundary and retain its exit registration position
    Sprite2d_InitArray(&splash,(size_t)(1));atexit(Sprite2d_Exit_splash);return 0;
}
//+ rouz edit (Claude)
// Initialise the splash sprite at startup like its C++ static constructor did
#if !defined(_MSC_VER) && (defined(__GNUC__) || defined(__clang__))
static void Sprite2d_Started_splash(void) __attribute__((constructor));
#endif
static void Sprite2d_Started_splash(void) { Sprite2d_Start_splash(); }
#if defined(_MSC_VER)
#pragma section(".CRT$XCU",read)
__declspec(allocate(".CRT$XCU")) void (__cdecl *const Sprite2d_Started_splash_initializer)(void)=Sprite2d_Started_splash;
#if defined(_M_IX86)
#pragma comment(linker,"/include:_Sprite2d_Started_splash_initializer")
#else
#pragma comment(linker,"/include:Sprite2d_Started_splash_initializer")
#endif
#elif !defined(__GNUC__) && !defined(__clang__)
#error "Register Sprite2d_Started_splash with the platform C runtime startup"
#endif
//- rouz edit (Claude)
int splashTxdId = -1;

Sprite2d*
LoadSplash(const char *name)
{
	RwTexDictionary *txd;
	char filename[140];
	RwTexture *tex = nil;

	if(name == nil)
		return &splash;
	if(splashTxdId == -1)
		// Use the complete C texture dictionary owner with the original live arguments
		splashTxdId = TxdStore_AddTxdSlot("splash");

	// Use the complete C texture dictionary owner with the original live arguments
	txd = ((RwTexDictionary*)TxdStore_GetSlot(splashTxdId)->texDict);
	if(txd)
		tex = RwTexDictionaryFindNamedTexture(txd, name);
	// if texture is found, splash was already set up below

	if(tex == nil){
		FileMgr_SetDir("TXD\\");
		sprintf(filename, "%s.txd", name);
		if(splash.m_pTexture)
			Sprite2d_Delete(&(splash)); // rouz edit (Claude)
		if(txd)
			// Use the complete C texture dictionary owner with the original live arguments
			TxdStore_RemoveTxd(splashTxdId);
		// Use the complete C texture dictionary owner with the original live arguments
		TxdStore_LoadFile(splashTxdId, filename);
		// Use the complete C texture dictionary owner with the original live arguments
		TxdStore_AddRef(splashTxdId);
		// Use the complete C texture dictionary owner with the original live arguments
		TxdStore_PushCurrentTxd();
		// Use the complete C texture dictionary owner with the original live arguments
		TxdStore_SetCurrentTxd(splashTxdId);
		Sprite2d_SetTexture(&(splash),name); // rouz edit (Claude)
		// Use the complete C texture dictionary owner with the original live arguments
		TxdStore_PopCurrentTxd();
		FileMgr_SetDir("");
	}

	return &splash;
}

void
DestroySplashScreen(void)
{
	Sprite2d_Delete(&(splash)); // rouz edit (Claude)
	if(splashTxdId != -1)
		// Use the complete C texture dictionary owner with the original live arguments
		TxdStore_RemoveTxdSlot(splashTxdId);
	splashTxdId = -1;
}

Const char*
GetRandomSplashScreen(void)
{
	int index;
	static int index2 = 0;
	static char splashName[128];
	static int splashIndex[12] = {
		1, 2,
		3, 4,
		5, 11,
		6, 8,
		9, 10,
		7, 12
	};

	index = splashIndex[2*index2 + General_GetRandomNumberInRangeInt(0, 2)];
	index2++;
	if(index2 == 6)
		index2 = 0;
	sprintf(splashName, "loadsc%d", index);
	return splashName;
}

Const char*
GetLevelSplashScreen(int level)
{
	static Const char *splashScreens[4] = {
		nil,
		"splash1",
		"splash2",
		"splash3",
	};

	return splashScreens[level];
}

void
ResetLoadingScreenBar()
{
	NumberOfChunksLoaded = 0.0f;
}

void
LoadingScreen(const char *str1, const char *str2, const char *splashscreen)
{
	Sprite2d *splash;

#ifdef DISABLE_LOADING_SCREEN
	if (str1 && str2)
		return;
#endif

#ifndef RANDOMSPLASH
	splashscreen = "LOADSC0";
#endif

	splash = LoadSplash(splashscreen);

#ifndef GTA_PS2
	if(RsGlobal.quit)
		return;
#endif

	if(DoRWStuffStartOfFrame(0, 0, 0, 0, 0, 0, 255)){
		// Preserve the original operation through the C sprite interface
		Sprite2d_SetRecipNearClip();
		// Preserve the original operation through the C sprite interface
		Sprite2d_InitPerFrame();
		Font_InitPerFrame();
		DefinedState();
		RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);
		MainDrawRect(splash,Rect_Make(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT), RGBA_Make(255, 255, 255, 255)); // rouz edit (Claude)

		if(str1){
			NumberOfChunksLoaded += 1;

#ifndef RANDOMSPLASH
			float hpos = SCREEN_SCALE_X(40);
			float length = SCREEN_WIDTH - SCREEN_SCALE_X(80);
			float top = SCREEN_HEIGHT - SCREEN_SCALE_Y(14);
			float bottom = top + SCREEN_SCALE_Y(5);
#else
			float hpos = SCREEN_STRETCH_X(40);
			float length = SCREEN_STRETCH_X(440);
			// this is rather weird
			float top = SCREEN_STRETCH_Y(407.4f - 7.0f/3.0f);
			float bottom = SCREEN_STRETCH_Y(407.4f + 7.0f/3.0f);
#endif

			MainDrawSolidRect(Rect_Make(hpos-1.0f, top-1.0f, hpos+length+1.0f, bottom+1.0f), RGBA_Make(40, 53, 68, 255)); // rouz edit (Claude)

			MainDrawSolidRect(Rect_Make(hpos, top, hpos+length, bottom), RGBA_Make(155, 50, 125, 255)); // rouz edit (Claude)

			length *= NumberOfChunksLoaded/TOTALNUMCHUNKS;
			MainDrawSolidRect(Rect_Make(hpos, top, hpos+length, bottom), RGBA_Make(255, 150, 225, 255)); // rouz edit (Claude)

			// this is done by the game but is unused
			Font_SetBackgroundOff();
			Font_SetScale(SCREEN_SCALE_X(2), SCREEN_SCALE_Y(2));
			Font_SetPropOn();
			Font_SetRightJustifyOn();
			Font_SetDropShadowPosition(1);
			Font_SetDropColor(RGBA_Make(0, 0, 0, 255));
			Font_SetFontStyle(FONT_HEADING);

#ifdef CHATTYSPLASH
			// my attempt
			static wchar tmpstr[80];
			float yscale = SCREEN_SCALE_Y(0.9f);
			top -= 45*yscale;
			Font_SetScale(SCREEN_SCALE_X(0.75f), yscale);
			Font_SetPropOn();
			Font_SetRightJustifyOff();
			Font_SetFontStyle(FONT_STANDARD);
			Font_SetColor(RGBA_Make(255, 255, 255, 255));
			AsciiToUnicode(str1, tmpstr);
			Font_PrintString(hpos, top, tmpstr);
			top += 22*yscale;
			if (str2) {
				AsciiToUnicode(str2, tmpstr);
				Font_PrintString(hpos, top, tmpstr);
			}
#endif
		}

		Font_DrawFonts();
 		DoRWStuffEndOfFrame();
	}
}

void
LoadingIslandScreen(const char *levelName)
{
	Sprite2d *splash;

	splash = LoadSplash(nil);
	if(!DoRWStuffStartOfFrame(0, 0, 0, 0, 0, 0, 255))
		return;

	// Preserve the original operation through the C sprite interface
	Sprite2d_SetRecipNearClip();
	// Preserve the original operation through the C sprite interface
	Sprite2d_InitPerFrame();
	Font_InitPerFrame();
	DefinedState();
	CRGBA col = RGBA_Make(255, 255, 255, 255);
	CRGBA col2 = RGBA_Make(0, 0, 0, 255);
	MainDrawSolidRect(Rect_Make(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT), col2); // rouz edit (Claude)
	MainDrawRectColours(splash,Rect_Make(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT), col, col, col, col); // rouz edit (Claude)
	Font_DrawFonts();
	DoRWStuffEndOfFrame();
}

void
ProcessSlowMode(void)
{  
	int16 lX = Pad_GetPad(0)->NewState.LeftStickX;
	int16 lY = Pad_GetPad(0)->NewState.LeftStickY;
	int16 rX = Pad_GetPad(0)->NewState.RightStickX;
	int16 rY = Pad_GetPad(0)->NewState.RightStickY;
	int16 L1 = Pad_GetPad(0)->NewState.LeftShoulder1;
	int16 L2 = Pad_GetPad(0)->NewState.LeftShoulder2;
	int16 R1 = Pad_GetPad(0)->NewState.RightShoulder1;
	int16 R2 = Pad_GetPad(0)->NewState.RightShoulder2;
	int16 up = Pad_GetPad(0)->NewState.DPadUp;
	int16 down = Pad_GetPad(0)->NewState.DPadDown;
	int16 left = Pad_GetPad(0)->NewState.DPadLeft;
	int16 right = Pad_GetPad(0)->NewState.DPadRight;
	int16 start = Pad_GetPad(0)->NewState.Start;
	int16 select = Pad_GetPad(0)->NewState.Select;
	int16 square = Pad_GetPad(0)->NewState.Square;
	int16 triangle = Pad_GetPad(0)->NewState.Triangle;
	int16 cross = Pad_GetPad(0)->NewState.Cross;
	int16 circle = Pad_GetPad(0)->NewState.Circle;
	int16 L3 = Pad_GetPad(0)->NewState.LeftShock;
	int16 R3 = Pad_GetPad(0)->NewState.RightShock;
	int16 networktalk = Pad_GetPad(0)->NewState.NetworkTalk;
	int16 stop = true;
	
	do
	{
		if ( Pad_GetSelectJustDown(Pad_GetPad(1)) || Pad_GetStart(Pad_GetPad(1)) )
			break;
		
		if ( stop )
		{
			Timer_Stop();
			stop = false;
		}
		
		Pad_UpdatePads();
		
		RwCameraBeginUpdate(Scene.camera);
		RwCameraEndUpdate(Scene.camera);
		
	} while (!Pad_GetSelectJustDown(Pad_GetPad(1)) && !Pad_GetStart(Pad_GetPad(1)));
	
	
	Pad_GetPad(0)->OldState.LeftStickX = lX;
	Pad_GetPad(0)->OldState.LeftStickY = lY;
	Pad_GetPad(0)->OldState.RightStickX = rX;
	Pad_GetPad(0)->OldState.RightStickY = rY;
	Pad_GetPad(0)->OldState.LeftShoulder1 = L1;
	Pad_GetPad(0)->OldState.LeftShoulder2 = L2;
	Pad_GetPad(0)->OldState.RightShoulder1 = R1;
	Pad_GetPad(0)->OldState.RightShoulder2 = R2;
	Pad_GetPad(0)->OldState.DPadUp = up;
	Pad_GetPad(0)->OldState.DPadDown = down;
	Pad_GetPad(0)->OldState.DPadLeft = left;
	Pad_GetPad(0)->OldState.DPadRight = right;
	Pad_GetPad(0)->OldState.Start = start;
	Pad_GetPad(0)->OldState.Select = select;
	Pad_GetPad(0)->OldState.Square = square;
	Pad_GetPad(0)->OldState.Triangle = triangle;
	Pad_GetPad(0)->OldState.Cross = cross;
	Pad_GetPad(0)->OldState.Circle = circle;
	Pad_GetPad(0)->OldState.LeftShock = L3;
	Pad_GetPad(0)->OldState.RightShock = R3;
	Pad_GetPad(0)->OldState.NetworkTalk = networktalk;
	Pad_GetPad(0)->NewState.LeftStickX = lX;
	Pad_GetPad(0)->NewState.LeftStickY = lY;
	Pad_GetPad(0)->NewState.RightStickX = rX;
	Pad_GetPad(0)->NewState.RightStickY = rY;
	Pad_GetPad(0)->NewState.LeftShoulder1 = L1;
	Pad_GetPad(0)->NewState.LeftShoulder2 = L2;
	Pad_GetPad(0)->NewState.RightShoulder1 = R1;
	Pad_GetPad(0)->NewState.RightShoulder2 = R2;
	Pad_GetPad(0)->NewState.DPadUp = up;
	Pad_GetPad(0)->NewState.DPadDown = down;
	Pad_GetPad(0)->NewState.DPadLeft = left;
	Pad_GetPad(0)->NewState.DPadRight = right;
	Pad_GetPad(0)->NewState.Start = start;
	Pad_GetPad(0)->NewState.Select = select;
	Pad_GetPad(0)->NewState.Square = square;
	Pad_GetPad(0)->NewState.Triangle = triangle;
	Pad_GetPad(0)->NewState.Cross = cross;
	Pad_GetPad(0)->NewState.Circle = circle;
	Pad_GetPad(0)->NewState.LeftShock = L3;
	Pad_GetPad(0)->NewState.RightShock = R3;
	Pad_GetPad(0)->NewState.NetworkTalk = networktalk;
}


float FramesPerSecondCounter;
int32 FrameSamples;

#ifndef MASTER
typedef struct tZonePrint // rouz edit (Claude)
{
	char name[11];
	char area[5];
	CRect rect;
} tZonePrint; // rouz edit (Claude)

// rouz edit (Claude): the rectangles are in CRect field order, left, bottom, right, top
tZonePrint ZonePrint[] =
{
	{ "DOWNTOWN", "GM", { -1500.0f, 980.0f, -300.0f, 1500.0f }},
	{ "DOWNTOWS", "KB", { -1200.0f, 435.0f, -300.0f, 980.0f }},
	{ "GOLF", "NT", { -300.0f, -255.0f, 320.0f, 660.0f }},
	{ "LITTLEHA", "AG", { -1250.0f, -926.0f, -746.0f, -310.0f }},
	{ "HAITI", "CJ", { -1355.0f, -304.0f, -637.0f, 30.0f }},
	{ "HAITIN", "SM", { -1355.0f, 30.0f, -637.0f, 435.0f }},
	{ "DOCKS", "AW", { -1122.0f, -1575.0f, -609.0f, -926.0f }},
	{ "AIRPORT", "NT", { -2000.0f, -2000.0f, -871.0f, 200.0f }},
	{ "STARISL", "CJ", { -724.0f, -380.0f, -40.0f, -320.0f }},
	{ "CENT.ISLA", "NT", { -163.0f, 830.0f, 120.0f, 1260.0f }},
	{ "MALL", "AW", { 300.0f, 995.0f, 483.0f, 1266.0f }},
	{ "MANSION", "KB", { -724.0f, -670.0f, -40.0f, -500.0f }},
	{ "NBEACH", "AS", { 120.0f, 600.0f, 900.0f, 1340.0f }},
	{ "NBEACHBT", "AS", { 200.0f, -50.0f, 660.0f, 680.0f }},
	{ "NBEACHW", "AS", { -93.0f, -680.0f, 410.0f, 80.0f }},
	{ "OCEANDRV", "AC", { 200.0f, -1797.0f, 955.0f, -964.0f }},
	{ "OCEANDN", "WS", { 400.0f, -964.0f, 955.0f, 50.0f }},
	{ "WASHINGTN", "AC", { -320.0f, -1200.0f, 500.0f, -487.0f }},
	{ "WASHINBTM", "AC", { -255.0f, -1690.0f, 500.0f, -1200.0f }}
};

void
PrintMemoryUsage(void)
{
// little hack
if(Pools_GetPtrNodePool() == nil)
return;

	// Style taken from LCS, modified for III
//	Font_SetFontStyle(FONT_PAGER);
	Font_SetFontStyle(FONT_BANK);
	Font_SetBackgroundOff();
	Font_SetWrapx(640.0f);
//	Font_SetScale(0.5f, 0.75f);
	Font_SetScale(0.4f, 0.75f);
	Font_SetCentreOff();
	Font_SetCentreSize(640.0f);
	Font_SetJustifyOff();
	Font_SetPropOn();
	Font_SetColor(RGBA_Make(200, 200, 200, 200));
	Font_SetBackGroundOnlyTextOff();
	Font_SetDropShadowPosition(0);

	float y;

#ifdef USE_CUSTOM_ALLOCATOR
	y = 24.0f;
	sprintf(gString, "Total: %d blocks, %d bytes", gMainHeap.m_totalBlocksUsed, gMainHeap.m_totalMemUsed);
	AsciiToUnicode(gString, gUString);
	Font_PrintString(24.0f, y, gUString);
	y += 12.0f;

	// Use the complete C heap operation with the original live owner
	sprintf(gString, "Game: %d blocks, %d bytes", MemoryHeap_GetBlocksUsed(&gMainHeap,MEMID_GAME), MemoryHeap_GetMemoryUsed(&gMainHeap,MEMID_GAME));
	AsciiToUnicode(gString, gUString);
	Font_PrintString(24.0f, y, gUString);
	y += 12.0f;

	// Use the complete C heap operation with the original live owner
	sprintf(gString, "World: %d blocks, %d bytes", MemoryHeap_GetBlocksUsed(&gMainHeap,MEMID_WORLD), MemoryHeap_GetMemoryUsed(&gMainHeap,MEMID_WORLD));
	AsciiToUnicode(gString, gUString);
	Font_PrintString(24.0f, y, gUString);
	y += 12.0f;

	// Use the complete C heap operation with the original live owner
	sprintf(gString, "Render: %d blocks, %d bytes", MemoryHeap_GetBlocksUsed(&gMainHeap,MEMID_RENDER), MemoryHeap_GetMemoryUsed(&gMainHeap,MEMID_RENDER));
	AsciiToUnicode(gString, gUString);
	Font_PrintString(24.0f, y, gUString);
	y += 12.0f;

	// Use the complete C heap operation with the original live owner
	sprintf(gString, "PreAlloc: %d blocks, %d bytes", MemoryHeap_GetBlocksUsed(&gMainHeap,MEMID_PRE_ALLOC), MemoryHeap_GetMemoryUsed(&gMainHeap,MEMID_PRE_ALLOC));
	AsciiToUnicode(gString, gUString);
	Font_PrintString(24.0f, y, gUString);
	y += 12.0f;

	// Use the complete C heap operation with the original live owner
	sprintf(gString, "Default Models: %d blocks, %d bytes", MemoryHeap_GetBlocksUsed(&gMainHeap,MEMID_DEF_MODELS), MemoryHeap_GetMemoryUsed(&gMainHeap,MEMID_DEF_MODELS));
	AsciiToUnicode(gString, gUString);
	Font_PrintString(24.0f, y, gUString);
	y += 12.0f;

	// Use the complete C heap operation with the original live owner
	sprintf(gString, "Textures: %d blocks, %d bytes", MemoryHeap_GetBlocksUsed(&gMainHeap,MEMID_TEXTURES), MemoryHeap_GetMemoryUsed(&gMainHeap,MEMID_TEXTURES));
	AsciiToUnicode(gString, gUString);
	Font_PrintString(24.0f, y, gUString);
	y += 12.0f;

	// Use the complete C heap operation with the original live owner
	sprintf(gString, "Streaming: %d blocks, %d bytes", MemoryHeap_GetBlocksUsed(&gMainHeap,MEMID_STREAM), MemoryHeap_GetMemoryUsed(&gMainHeap,MEMID_STREAM));
	AsciiToUnicode(gString, gUString);
	Font_PrintString(24.0f, y, gUString);
	y += 12.0f;

	// Use the complete C heap operation with the original live owner
	sprintf(gString, "Streamed Models: %d blocks, %d bytes", MemoryHeap_GetBlocksUsed(&gMainHeap,MEMID_STREAM_MODELS), MemoryHeap_GetMemoryUsed(&gMainHeap,MEMID_STREAM_MODELS));
	AsciiToUnicode(gString, gUString);
	Font_PrintString(24.0f, y, gUString);
	y += 12.0f;

	// Use the complete C heap operation with the original live owner
	sprintf(gString, "Streamed LODs: %d blocks, %d bytes", MemoryHeap_GetBlocksUsed(&gMainHeap,MEMID_STREAM_LODS), MemoryHeap_GetMemoryUsed(&gMainHeap,MEMID_STREAM_LODS));
	AsciiToUnicode(gString, gUString);
	Font_PrintString(24.0f, y, gUString);
	y += 12.0f;

	// Use the complete C heap operation with the original live owner
	sprintf(gString, "Streamed Textures: %d blocks, %d bytes", MemoryHeap_GetBlocksUsed(&gMainHeap,MEMID_STREAM_TEXUTRES), MemoryHeap_GetMemoryUsed(&gMainHeap,MEMID_STREAM_TEXUTRES));
	AsciiToUnicode(gString, gUString);
	Font_PrintString(24.0f, y, gUString);
	y += 12.0f;

	// Use the complete C heap operation with the original live owner
	sprintf(gString, "Streamed Collision: %d blocks, %d bytes", MemoryHeap_GetBlocksUsed(&gMainHeap,MEMID_STREAM_COLLISION), MemoryHeap_GetMemoryUsed(&gMainHeap,MEMID_STREAM_COLLISION));
	AsciiToUnicode(gString, gUString);
	Font_PrintString(24.0f, y, gUString);
	y += 12.0f;

	// Use the complete C heap operation with the original live owner
	sprintf(gString, "Streamed Animation: %d blocks, %d bytes", MemoryHeap_GetBlocksUsed(&gMainHeap,MEMID_STREAM_ANIMATION), MemoryHeap_GetMemoryUsed(&gMainHeap,MEMID_STREAM_ANIMATION));
	AsciiToUnicode(gString, gUString);
	Font_PrintString(24.0f, y, gUString);
	y += 12.0f;

	// Use the complete C heap operation with the original live owner
	sprintf(gString, "Ped Attr: %d blocks, %d bytes", MemoryHeap_GetBlocksUsed(&gMainHeap,MEMID_PED_ATTR), MemoryHeap_GetMemoryUsed(&gMainHeap,MEMID_PED_ATTR));
	AsciiToUnicode(gString, gUString);
	Font_PrintString(24.0f, y, gUString);
	y += 12.0f;

	// Use the complete C heap operation with the original live owner
	sprintf(gString, "Animation: %d blocks, %d bytes", MemoryHeap_GetBlocksUsed(&gMainHeap,MEMID_ANIMATION), MemoryHeap_GetMemoryUsed(&gMainHeap,MEMID_ANIMATION));
	AsciiToUnicode(gString, gUString);
	Font_PrintString(24.0f, y, gUString);
	y += 12.0f;

	// Use the complete C heap operation with the original live owner
	sprintf(gString, "Pools: %d blocks, %d bytes", MemoryHeap_GetBlocksUsed(&gMainHeap,MEMID_POOLS), MemoryHeap_GetMemoryUsed(&gMainHeap,MEMID_POOLS));
	AsciiToUnicode(gString, gUString);
	Font_PrintString(24.0f, y, gUString);
	y += 12.0f;

	// Use the complete C heap operation with the original live owner
	sprintf(gString, "Collision: %d blocks, %d bytes", MemoryHeap_GetBlocksUsed(&gMainHeap,MEMID_COLLISION), MemoryHeap_GetMemoryUsed(&gMainHeap,MEMID_COLLISION));
	AsciiToUnicode(gString, gUString);
	Font_PrintString(24.0f, y, gUString);
	y += 12.0f;

	// Use the complete C heap operation with the original live owner
	sprintf(gString, "Game Process: %d blocks, %d bytes", MemoryHeap_GetBlocksUsed(&gMainHeap,MEMID_GAME_PROCESS), MemoryHeap_GetMemoryUsed(&gMainHeap,MEMID_GAME_PROCESS));
	AsciiToUnicode(gString, gUString);
	Font_PrintString(24.0f, y, gUString);
	y += 12.0f;

	// Use the complete C heap operation with the original live owner
	sprintf(gString, "Script: %d blocks, %d bytes", MemoryHeap_GetBlocksUsed(&gMainHeap,MEMID_SCRIPT), MemoryHeap_GetMemoryUsed(&gMainHeap,MEMID_SCRIPT));
	AsciiToUnicode(gString, gUString);
	Font_PrintString(24.0f, y, gUString);
	y += 12.0f;

	// Use the complete C heap operation with the original live owner
	sprintf(gString, "Cars: %d blocks, %d bytes", MemoryHeap_GetBlocksUsed(&gMainHeap,MEMID_CARS), MemoryHeap_GetMemoryUsed(&gMainHeap,MEMID_CARS));
	AsciiToUnicode(gString, gUString);
	Font_PrintString(24.0f, y, gUString);
	y += 12.0f;
#endif

	y = 132.0f;
	AsciiToUnicode("Pools usage:", gUString);
	Font_PrintString(400.0f, y, gUString);
	y += 12.0f;

		// Access raw storage through the C store or pool API
	sprintf(gString, "PtrNode: %d/%d", CPool_GetNoOfUsedSpaces(Pools_GetPtrNodePool()), CPool_GetSize(Pools_GetPtrNodePool()));
		AsciiToUnicode(gString, gUString);
	Font_PrintString(400.0f, y, gUString);
	y += 12.0f;

		// Access raw storage through the C store or pool API
	sprintf(gString, "EntryInfoNode: %d/%d", CPool_GetNoOfUsedSpaces(Pools_GetEntryInfoNodePool()), CPool_GetSize(Pools_GetEntryInfoNodePool()));
		AsciiToUnicode(gString, gUString);
	Font_PrintString(400.0f, y, gUString);
	y += 12.0f;

		// Access raw storage through the C store or pool API
	sprintf(gString, "Ped: %d/%d", CPool_GetNoOfUsedSpaces(Pools_GetPedPool()), CPool_GetSize(Pools_GetPedPool()));
		AsciiToUnicode(gString, gUString);
	Font_PrintString(400.0f, y, gUString);
	y += 12.0f;

		// Access raw storage through the C store or pool API
	sprintf(gString, "Vehicle: %d/%d", CPool_GetNoOfUsedSpaces(Pools_GetVehiclePool()), CPool_GetSize(Pools_GetVehiclePool()));
		AsciiToUnicode(gString, gUString);
	Font_PrintString(400.0f, y, gUString);
	y += 12.0f;

		// Access raw storage through the C store or pool API
	sprintf(gString, "Building: %d/%d", CPool_GetNoOfUsedSpaces(Pools_GetBuildingPool()), CPool_GetSize(Pools_GetBuildingPool()));
		AsciiToUnicode(gString, gUString);
	Font_PrintString(400.0f, y, gUString);
	y += 12.0f;

		// Access raw storage through the C store or pool API
	sprintf(gString, "Treadable: %d/%d", CPool_GetNoOfUsedSpaces(Pools_GetTreadablePool()), CPool_GetSize(Pools_GetTreadablePool()));
		AsciiToUnicode(gString, gUString);
	Font_PrintString(400.0f, y, gUString);
	y += 12.0f;

		// Access raw storage through the C store or pool API
	sprintf(gString, "Object: %d/%d", CPool_GetNoOfUsedSpaces(Pools_GetObjectPool()), CPool_GetSize(Pools_GetObjectPool()));
		AsciiToUnicode(gString, gUString);
	Font_PrintString(400.0f, y, gUString);
	y += 12.0f;

		// Access raw storage through the C store or pool API
	sprintf(gString, "Dummy: %d/%d", CPool_GetNoOfUsedSpaces(Pools_GetDummyPool()), CPool_GetSize(Pools_GetDummyPool()));
		AsciiToUnicode(gString, gUString);
	Font_PrintString(400.0f, y, gUString);
	y += 12.0f;

		// Access raw storage through the C store or pool API
	sprintf(gString, "AudioScriptObjects: %d/%d", CPool_GetNoOfUsedSpaces(Pools_GetAudioScriptObjectPool()), CPool_GetSize(Pools_GetAudioScriptObjectPool()));
		AsciiToUnicode(gString, gUString);
	Font_PrintString(400.0f, y, gUString);
	y += 12.0f;
}

bool bDisplayCheatStr = false; // custom, rouz edit (Claude): a global so its debug menu tweak in re3.cpp can reach it

void
DisplayGameDebugText()
{
#ifndef FINAL
	// rouz edit (Claude): the bDisplayPosn and bDisplayCheatStr tweaks are registered in re3.cpp
	if(gbPrintMemoryUsage)
		PrintMemoryUsage();
#endif

	char str[200];
	wchar ustr[200];

#ifdef DRAW_GAME_VERSION_TEXT
	wchar ver[200];

	if(gbDrawVersionText) // This realtime switch is our thing
	{

#ifdef USE_OUR_VERSIONING
	char verA[200];
	sprintf(verA,
#if defined _WIN32
			"Win "
#elif defined __linux__
		    "Linux "
#elif defined __APPLE__
		    "Mac OS X "
#elif defined __FreeBSD__
		    "FreeBSD "
#else
		    "Posix-compliant "
#endif
#if defined __LP64__ || defined _WIN64
			"64-bit "
#else
			"32-bit "
#endif
#if defined RW_D3D9
		    "D3D9 "
#elif defined RWLIBS
		    "D3D8 "
#elif defined RW_GL3
		    "OpenGL "
#endif
#if defined AUDIO_OAL
		    "OAL "
#elif defined AUDIO_MSS
		    "MSS "
#endif
#if defined _DEBUG || defined DEBUG
		    "DEBUG "
#endif
		    "%.8s",
		    g_GIT_SHA1);
	AsciiToUnicode(verA, ver);
	Font_SetScale(SCREEN_SCALE_X(0.5f), SCREEN_SCALE_Y(0.7f));
#else
	AsciiToUnicode(version_name, ver);
	Font_SetScale(SCREEN_SCALE_X(0.5f), SCREEN_SCALE_Y(0.5f));
#endif

	Font_SetPropOn();
	Font_SetBackgroundOff();
	Font_SetFontStyle(FONT_STANDARD);
	Font_SetCentreOff();
	Font_SetRightJustifyOff();
	Font_SetWrapx(SCREEN_WIDTH);
	Font_SetJustifyOff();
	Font_SetBackGroundOnlyTextOff();
	Font_SetColor(RGBA_Make(255, 108, 0, 255));
	Font_PrintString(SCREEN_SCALE_X(10.0f), SCREEN_SCALE_Y(10.0f), ver);
	}
#endif // #ifdef DRAW_GAME_VERSION_TEXT

	FrameSamples++;
#ifdef FIX_BUGS
	// this is inaccurate with over 1000 fps
	static uint32 PreviousTimeInMillisecondsPauseMode = 0;
	FramesPerSecondCounter += (Timer_GetTimeInMillisecondsPauseMode() - PreviousTimeInMillisecondsPauseMode) / 1000.0f; // convert to seconds
	PreviousTimeInMillisecondsPauseMode = Timer_GetTimeInMillisecondsPauseMode();
	FramesPerSecond = FrameSamples / FramesPerSecondCounter;
#else
	FramesPerSecondCounter += 1000.0f / Timer_GetTimeStepNonClippedInMilliseconds();
	FramesPerSecond = FramesPerSecondCounter / FrameSamples;
#endif
	
	if ( FrameSamples > 30 )
	{
		FramesPerSecondCounter = 0.0f;
		FrameSamples = 0;
	}

	if ( bDisplayPosn )
	{
		CVector pos; PlayerInfo_GetPlayerCoors(&pos); // rouz edit (Claude)
		int32 ZoneId = ARRAY_SIZE(ZonePrint)-1; // no zone
		
		for ( int32 i = 0; i < ARRAY_SIZE(ZonePrint)-1; i++ )
		{
			if ( pos.x > ZonePrint[i].rect.left
				&& pos.x < ZonePrint[i].rect.right
				&& pos.y > ZonePrint[i].rect.bottom
				&& pos.y < ZonePrint[i].rect.top )
			{
				ZoneId = i;
			}
		}

		//NOTE: fps should be 30, but its 29 due to different fp2int conversion 
		sprintf(str, "X:%4.0f Y:%4.0f Z:%4.0f F-%d %s-%s", pos.x, pos.y, pos.z, (int32)FramesPerSecond,
			ZonePrint[ZoneId].name, ZonePrint[ZoneId].area);

		AsciiToUnicode(str, ustr);
		
		Font_SetPropOn();
		Font_SetBackgroundOff();
		Font_SetScale(SCREEN_SCALE_X(0.6f), SCREEN_SCALE_Y(0.8f));
		Font_SetCentreOff();
		Font_SetRightJustifyOff();
		Font_SetJustifyOff();
		Font_SetBackGroundOnlyTextOff();
		Font_SetWrapx(SCREEN_STRETCH_X(DEFAULT_SCREEN_WIDTH));
		Font_SetFontStyle(FONT_STANDARD);
		Font_SetDropColor(RGBA_Make(0, 0, 0, 255));
		Font_SetDropShadowPosition(2);
		Font_SetColor(RGBA_Make(0, 0, 0, 255));
		Font_PrintString(41.0f, 41.0f, ustr);
		
		Font_SetColor(RGBA_Make(205, 205, 0, 255));
		Font_PrintString(40.0f, 40.0f, ustr);
	}

	// custom
	if (bDisplayCheatStr)
	{
		sprintf(str, "%s", Input_keyboardCheatString); // rouz edit (ChatGPT)
		AsciiToUnicode(str, ustr);

		Font_SetPropOn();
		Font_SetBackgroundOff();
		Font_SetScale(SCREEN_SCALE_X(0.6f), SCREEN_SCALE_Y(0.8f));
		Font_SetCentreOn();
		Font_SetBackGroundOnlyTextOff();
		Font_SetWrapx(SCREEN_STRETCH_X(DEFAULT_SCREEN_WIDTH));
		Font_SetFontStyle(FONT_STANDARD);

		Font_SetColor(RGBA_Make(0, 0, 0, 255));
		Font_PrintString(SCREEN_SCALE_X(DEFAULT_SCREEN_WIDTH * 0.5f)+2.f, SCREEN_SCALE_FROM_BOTTOM(20.0f)+2.f, ustr);

		Font_SetColor(RGBA_Make(255, 150, 225, 255));
		Font_PrintString(SCREEN_SCALE_X(DEFAULT_SCREEN_WIDTH * 0.5f), SCREEN_SCALE_FROM_BOTTOM(20.0f), ustr);
	}
}
#endif

#ifdef NEW_RENDERER
bool gbRenderRoads = true;
bool gbRenderEverythingBarRoads = true;
bool gbRenderFadingInUnderwaterEntities = true;
bool gbRenderFadingInEntities = true;
bool gbRenderWater = true;
bool gbRenderBoats = true;
bool gbRenderVehicles = true;
bool gbRenderWorld0 = true;
bool gbRenderWorld1 = true;
bool gbRenderWorld2 = true;

void
MattRenderScene(void)
{
	// this calls CMattRenderer::Render
	/// World_AdvanceCurrentScanCode();
	// CMattRenderer::ResetRenderStates
	/// Renderer_ClearForFrame();		// before ConstructRenderList
	// CClock::CalcEnvMapTimeMultiplicator
	RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
	// Keep water independent from other world geometry in the software renderer
	#ifdef REVC_SOFTWARE_POLYGONS
	if(SoftwarePolygons_Get(SOFTPOLY_renderWaterStage))
#endif
		WaterLevel_RenderWater();	// actually CMattRenderer::RenderWater
		// CClock::ms_EnvMapTimeMultiplicator = 1.0f;
	// cWorldStream::ClearDynamics
	/// Renderer_ConstructRenderList();	// before PreRender
if(gbRenderWorld0)
	Renderer_RenderWorld(0);	// roads
	// CMattRenderer::ResetRenderStates
	/// Renderer_PreRender();	// has to be called before BeginUpdate because of cutscene shadows
	// Avoid building road reflections when world effects are disabled
	#ifdef REVC_SOFTWARE_POLYGONS
	if(SoftwarePolygons_Get(SOFTPOLY_renderWorldEffectsStage))
#endif
		Coronas_RenderReflections();
	if(gbRenderWorld1)
	Renderer_RenderWorld(1);	// opaque
if(gbRenderRoads)
	Renderer_RenderRoads();

	// Submit pedestrians only when their software stage is enabled
	#ifdef REVC_SOFTWARE_POLYGONS
	if(SoftwarePolygons_Get(SOFTPOLY_renderPedsStage))
#endif
		Renderer_RenderPeds();
	
	// not sure where to put these since LCS has no underwater entities
if(gbRenderBoats)
	Renderer_RenderBoats();
if(gbRenderFadingInUnderwaterEntities)
	Renderer_RenderFadingInUnderwaterEntities();
	RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
	// Keep transparent water under the same runtime water switch
	if(gbRenderWater
#ifdef REVC_SOFTWARE_POLYGONS
	&& SoftwarePolygons_Get(SOFTPOLY_renderWaterStage)
#endif
)
	Renderer_RenderTransparentWater();
	
if(gbRenderEverythingBarRoads)
	Renderer_RenderEverythingBarRoads();
	#ifdef REVC_SOFTWARE_POLYGONS
	// Submit vehicle geometry before the scene framebuffer is uploaded
	if(gbRenderVehicles && SoftwarePolygons_Get(SOFTPOLY_renderVehiclesStage)) // rouz edit (ChatGPT)
		Renderer_RenderSoftwareVehicles();
	// Submit the transparent world and fading entities before the framebuffer upload
		if(gbRenderWorld2)
		Renderer_RenderWorld(2);
	if(gbRenderFadingInEntities)
		Renderer_RenderFadingInEntities();
	#endif
		// seam fixer
	// moved this:
	// Renderer_RenderFadingInEntities();
}

void
RenderScene_new(void)
{
	PUSH_RENDERGROUP("RenderScene_new");
	// Render sky primitives only when their software stage is enabled
	#ifdef REVC_SOFTWARE_POLYGONS
	if(SoftwarePolygons_Get(SOFTPOLY_renderSkyStage)){
#endif
	// Enter the complete C cloud effect with the original arguments
	Clouds_Render();
	DoRWRenderHorizon();
#ifdef REVC_SOFTWARE_POLYGONS
	}
#endif
	
	MattRenderScene();
	DefinedState();
	// CMattRenderer::ResetRenderStates
	// moved CRenderer::RenderBoats to before transparent water
	POP_RENDERGROUP();
}

bool FredIsInFirstPersonCam(void)
{
	// Detect whether the active camera is using the first-person mode
	return Camera_GetActiveCamMode() == CAMERA_MODE_1STPERSON; // rouz edit (ChatGPT)
}
void
RenderEffects_new(void)
{
	PUSH_RENDERGROUP("RenderEffects_new");
/*	// stupid to do this before the whole world is drawn!
	Shadows_RenderStaticShadows();
	// CRenderer::GenerateEnvironmentMap
	Shadows_RenderStoredShadows();
	// Enter the C skidmark algorithm with the original owner expressions
	Skidmarks_Render();
	// Enter the C rubbish algorithm with the original owner expressions
	Rubbish_Render();
*/

	// these aren't really effects
	DefinedState();
	if(FredIsInFirstPersonCam()){
		DefinedState();
		// Enter the C 3D-marker controller with the original arguments
		Markers3D_Render();	// normally rendered in SpecialFX_Render()
if(gbRenderWorld2)
		Renderer_RenderWorld(2);	// transparent
		#ifndef REVC_SOFTWARE_POLYGONS
if(gbRenderVehicles)
		Renderer_RenderVehicles();
#endif
			}else{
		// flipped these two, seems to give the best result
if(gbRenderWorld2)
		Renderer_RenderWorld(2);	// transparent
		#ifndef REVC_SOFTWARE_POLYGONS
if(gbRenderVehicles)
		Renderer_RenderVehicles();
#endif
			}
	// better render these after transparent world
if(gbRenderFadingInEntities)
	Renderer_RenderFadingInEntities();

	// actual effects here

	// from above
	Shadows_RenderStaticShadows();
	Shadows_RenderStoredShadows();
	// Enter the C skidmark algorithm with the original owner expressions
	Skidmarks_Render();
	PlayerSwim_RenderRipples(); // rouz edit (Claude)
	// Enter the C rubbish algorithm with the original owner expressions
	Rubbish_Render();

	Glass_Render();
	// CMattRenderer::ResetRenderStates
	DefinedState();
	Coronas_RenderSunReflection();
	Weather_RenderRainStreaks();
	// Weather_AddSnow
	// Enter the C water-cannon algorithm with the original owner expressions
	WaterCannons_Render();
	// Render the C antenna pool
	Antennas_Render();
	// Enter the C special-effects controller with the original arguments
	SpecialFX_Render();
	// Enter the C rope algorithm with the original owner expressions
	Ropes_Render();
	Coronas_Render();
	Particle_Render();
	PacManPickups_Render();
	// Enter the complete C weapon effect operation
	WeaponEffects_Render();
	// Enter the C point-light algorithm with the original owner expressions
	PointLights_RenderFogEffect();
	// Enter the C moving-scenery algorithm at the original call point
	MovingThings_Render();
	Renderer_RenderFirstPersonVehicle();
	POP_RENDERGROUP();
}
#endif

#ifdef REVC_SOFTWARE_POLYGONS
static void ApplySoftwarePostFX(void) // rouz edit (ChatGPT)
{
	// Apply software post-processing before HUD and menu overlays are rasterized
	if(!SoftwarePolygons_FramePending())
		return;
	// Drop temporal history when camera post effects are disabled
		if(!SoftwarePolygons_Get(SOFTPOLY_renderPostEffectsStage)){
		SoftwarePolygons_SavePreviousFrame(false);
		return;
	}
	#ifdef EXTENDED_COLOURFILTER
	// Apply the configured postfx and temporal overlays before saving a history frame
		bool historyActive = false;
	if(Camera_GetBlurType() != MOTION_BLUR_NONE){
		int red, green, blue;
		Camera_GetBlurColour(&red, &green, &blue); // rouz edit (Claude)
		if(Camera_GetBlurType() == MOTION_BLUR_LIGHT_SCENE){
			// Use the complete C post-processing owner and its live shared state
			PostFX_SmoothColor(red, green, blue, Camera_GetMotionBlur());
			// Use the complete C post-processing owner and its live shared state
			red = PostFX_AvgRed;
			// Use the complete C post-processing owner and its live shared state
			green = PostFX_AvgGreen;
			// Use the complete C post-processing owner and its live shared state
			blue = PostFX_AvgBlue;
		}
		// Use the complete C post-processing owner and its live shared state
		const bool applyColourFilter = PostFX_EffectSwitch == POSTFX_MOBILE ||
			// Use the complete C post-processing owner and its live shared state
			(PostFX_EffectSwitch == POSTFX_NORMAL && !PostFX_MotionBlurOn);
		if(applyColourFilter && Camera_GetBlurType() != MOTION_BLUR_SNIPER)
			// Use the complete C post-processing owner and its live shared state
			SoftwarePolygons_ApplyColourFilter(PostFX_EffectSwitch, red, green, blue, PostFX_Intensity);
		if(Camera_GetBlurType() == MOTION_BLUR_SNIPER){
			SoftwarePolygons_ApplyPreviousFrameOverlay(red, green, blue, 80); // rouz edit (ChatGPT)
			historyActive = true;
		// Use the complete C post-processing owner and its live shared state
		}else if(PostFX_EffectSwitch == POSTFX_NORMAL && PostFX_MotionBlurOn){
			// Use the complete C post-processing owner and its live shared state
			SoftwarePolygons_ApplyPreviousFrameBlur(red, green, blue, PostFX_BlurOn);
			historyActive = true;
		}
		// Apply drunk-camera blur alongside the active camera postfx mode
				// Use the complete C motion-blur owner and its live shared state
				if(MBlur_Drunkness > 0.0f){
			// Use the complete C motion-blur owner and its live shared state
			SoftwarePolygons_ApplyPreviousFrameOverlay(255, 255, 255, (int)(175.0f*MBlur_Drunkness));
			historyActive = true;
		}
			}
	SoftwarePolygons_SavePreviousFrame(historyActive);
	#else
	// Preserve classic camera motion blur modes in the CPU framebuffer
		bool historyActive = false;
	// Composite temporal blur according to the active camera mode
	if(Camera_GetBlurType() != MOTION_BLUR_NONE){
		int red, green, blue;
		Camera_GetBlurColour(&red, &green, &blue); // rouz edit (Claude)
		int alpha = Camera_GetMotionBlur();
		// Match classic camera tint overrides for special modes
		switch(Camera_GetBlurType()){
		case MOTION_BLUR_SECURITY_CAM: red = 0; green = 255; blue = 0; alpha = 128; break;
		case MOTION_BLUR_INTRO: red = 100; green = 220; blue = 230; alpha = 158; break;
		case MOTION_BLUR_INTRO2: red = 80; green = 255; blue = 230; alpha = 138; break;
		case MOTION_BLUR_INTRO3: red = 255; green = 60; blue = 60; alpha = 200; break;
		case MOTION_BLUR_INTRO4: red = 255; green = 180; blue = 180; alpha = 128; break;
		default: break;
		}
		if(Camera_GetBlurType() == MOTION_BLUR_SNIPER)
			SoftwarePolygons_ApplyPreviousFrameOverlay(red, green, blue, 80);
		// Use the complete C motion-blur owner and its live shared state
		else if(MBlur_BlurOn)
			SoftwarePolygons_ApplyPreviousFrameBlur(red, green, blue, true);
		else
			SoftwarePolygons_ApplyPreviousFrameOverlay(red, green, blue, alpha*3/5);
		historyActive = true;
	}
	// Add the drunk-camera tint over the same saved frame
	// Use the complete C motion-blur owner and its live shared state
	if(MBlur_Drunkness > 0.0f){
		// Use the complete C motion-blur owner and its live shared state
		SoftwarePolygons_ApplyPreviousFrameOverlay(255, 255, 255, (int)(175.0f*MBlur_Drunkness));
		historyActive = true;
	}
	SoftwarePolygons_SavePreviousFrame(historyActive);
	#endif
}

static void RegisterSoftwarePedShadows(void)
{
	// Register world-visible pedestrians with the game's current sun-shadow geometry
	CPedPool *pedPool = Pools_GetPedPool();
	if(!pedPool)
		return;

	// Let the existing shadow code skip vehicle occupants, hidden peds, and distant actors
		// Access raw storage through the C store or pool API
	for(int i = 0; i < CPool_GetSize(pedPool); i++){
		// Access raw storage through the C store or pool API
		CPed *ped = ((CPed*)CPool_GetSlot(pedPool, i));
			if(!ped || !Entity_GetData((CEntity*)ped)->bIsVisible) // rouz edit (Claude)
			continue;
		Shadows_StoreShadowForPed(ped,
			TimeCycle_GetShadowDisplacementX(), TimeCycle_GetShadowDisplacementY(),
			TimeCycle_GetShadowFrontX(), TimeCycle_GetShadowFrontY(),
			TimeCycle_GetShadowSideX(), TimeCycle_GetShadowSideY());
	}
}

static void RenderSoftwareWorldEffects(void)
{
	// Draw immediate world effects into CPU pixels before the presentation upload
	// Consume effect queues while capturing only when this stage is enabled
		const bool captureEffects = SoftwarePolygons_Get(SOFTPOLY_renderWorldEffectsStage) != 0; // rouz edit (ChatGPT)
	if(captureEffects) // rouz edit (ChatGPT)
		SoftwarePolygons_BeginWorldEffects();
	else
		SoftwarePolygons_EndWorldEffects();
		Shadows_RenderStaticShadows();
	// Add regular pedestrian shadows before capturing and drawing temporary shadows
	if(captureEffects) // rouz edit (ChatGPT)
		RegisterSoftwarePedShadows(); // rouz edit (ChatGPT)
	// Cache temporary shadows before the main software pass consumes the queue
	#if defined(LIBRW) && defined(EXTENDED_PIPELINES)
	if(captureEffects) // rouz edit (ChatGPT)
		CustomPipes_CaptureStoredShadowsForEnvMap();
#endif
		Shadows_RenderStoredShadows();
	// Enter the C skidmark algorithm with the original owner expressions
	Skidmarks_Render();
	PlayerSwim_RenderRipples(); // rouz edit (Claude)
	// Enter the C rubbish algorithm with the original owner expressions
	Rubbish_Render();
	Glass_Render();
	// Restore the standard effect states after glass highlights
		DefinedState();
		// Draw sky reflections and rain after deferred transparent world geometry
		Coronas_RenderSunReflection();
	Weather_RenderRainStreaks();
	// Capture world-space rain, water cannon, antenna, special, and rope geometry
	// Enter the C water-cannon algorithm with the original owner expressions
	WaterCannons_Render();
	// Render the C antenna pool
	Antennas_Render();
	// Enter the C special-effects controller with the original arguments
	SpecialFX_Render();
	// Restore first-person 3D markers skipped by the new renderer special-effects pass
		#ifdef NEW_RENDERER
	if(gbNewRenderer && FredIsInFirstPersonCam())
		// Enter the C 3D-marker controller with the original arguments
		Markers3D_Render();
	#endif
		// Enter the C rope algorithm with the original owner expressions
		Ropes_Render();
	// Capture sprite based effects and first-person vehicle geometry on the CPU
	Coronas_Render();
	Particle_Render();
	PacManPickups_Render();
	// Enter the complete C weapon effect operation
	WeaponEffects_Render();
	// Enter the C point-light algorithm with the original owner expressions
	PointLights_RenderFogEffect();
	// Enter the C moving-scenery algorithm at the original call point
	MovingThings_Render();
	Renderer_RenderFirstPersonVehicle();
		SoftwarePolygons_EndWorldEffects();
}
#endif

void
RenderScene(void)
{
	#ifdef REVC_SOFTWARE_POLYGONS
	// Clear the CPU framebuffer with the current sky colors before rendering the scene
	RwRGBA softwareSkyTop = { (RwUInt8)TimeCycle_GetSkyTopRed(), (RwUInt8)TimeCycle_GetSkyTopGreen(), (RwUInt8)TimeCycle_GetSkyTopBlue(), 255 }; // rouz edit (Claude)
	RwRGBA softwareSkyBottom = { (RwUInt8)TimeCycle_GetSkyBottomRed(), (RwUInt8)TimeCycle_GetSkyBottomGreen(), (RwUInt8)TimeCycle_GetSkyBottomBlue(), 255 }; // rouz edit (Claude)
	// Match the existing white sky clear used during visible lightning flashes
		if(Weather_LightningFlash && !CullZones_CamNoRain()){
		softwareSkyTop.red = softwareSkyTop.green = softwareSkyTop.blue = 255;
		softwareSkyBottom.red = softwareSkyBottom.green = softwareSkyBottom.blue = 255;
	}
		// Use a flat clear when the software sky stage is disabled
		if(!SoftwarePolygons_Get(SOFTPOLY_renderSkyStage))
		{
			// Clear both sky colours to opaque black
			RwRGBA black = { 0, 0, 0, 255 }; // rouz edit (Claude)
			softwareSkyTop = softwareSkyBottom = black; // rouz edit (Claude)
		}
		SoftwarePolygons_BeginFrame(Scene.camera, RwRasterGetWidth(RwCameraGetRaster(Scene.camera)), RwRasterGetHeight(RwCameraGetRaster(Scene.camera)), &softwareSkyTop, &softwareSkyBottom); // rouz edit (Claude)
	// Capture 2D and immediate geometry emitted by the ordinary world passes
	SoftwarePolygons_BeginWorldEffects();
	// Reproduce the horizon-aware sky background inside the CPU framebuffer
		if(SoftwarePolygons_Get(SOFTPOLY_renderSkyStage)) // rouz edit (ChatGPT)
		// Enter the C sky background and horizon algorithms with the original arguments
		Clouds_RenderBackground(softwareSkyTop.red, softwareSkyTop.green, softwareSkyTop.blue,
			softwareSkyBottom.red, softwareSkyBottom.green, softwareSkyBottom.blue, 255);
	#endif
	#ifdef NEW_RENDERER
	if(gbNewRenderer){
		RenderScene_new();
		#ifdef REVC_SOFTWARE_POLYGONS
		// Composite material transparency after opaque world rendering
		SoftwarePolygons_FlushTransparentTriangles(); // rouz edit (ChatGPT)
		// End world-pass capture before the dedicated effects pass begins
		SoftwarePolygons_EndWorldEffects();
		// Add world effects to the CPU framebuffer before presenting it
		RenderSoftwareWorldEffects(); // rouz edit (ChatGPT)
		// Resume capture for debug geometry and screen overlays
		SoftwarePolygons_BeginWorldEffects();
#endif
				return;
	}
#endif
	PUSH_RENDERGROUP("RenderScene");
	// Render sky primitives only when their software stage is enabled
	#ifdef REVC_SOFTWARE_POLYGONS
	if(SoftwarePolygons_Get(SOFTPOLY_renderSkyStage)){
#endif
	// Enter the complete C cloud effect with the original arguments
	Clouds_Render();
	DoRWRenderHorizon();
#ifdef REVC_SOFTWARE_POLYGONS
	}
#endif
		Renderer_RenderRoads();
	// Avoid building road reflections when world effects are disabled
	#ifdef REVC_SOFTWARE_POLYGONS
	if(SoftwarePolygons_Get(SOFTPOLY_renderWorldEffectsStage))
#endif
		Coronas_RenderReflections();
		Renderer_RenderEverythingBarRoads();
	#ifdef REVC_SOFTWARE_POLYGONS
	// Submit vehicles deferred outside the new renderer scene path
	if(gbRenderVehicles && SoftwarePolygons_Get(SOFTPOLY_renderVehiclesStage)) // rouz edit (ChatGPT)
		Renderer_RenderSoftwareVehicles();
#endif
		RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
	// Keep water independent from opaque world geometry
	#ifdef REVC_SOFTWARE_POLYGONS
	if(SoftwarePolygons_Get(SOFTPOLY_renderWaterStage))
#endif
		WaterLevel_RenderWater();
		Renderer_RenderBoats();
	Renderer_RenderFadingInUnderwaterEntities();
	RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
	// Skip transparent water when the water stage is disabled
	#ifdef REVC_SOFTWARE_POLYGONS
	if(SoftwarePolygons_Get(SOFTPOLY_renderWaterStage))
#endif
		WaterLevel_RenderTransparentWater();
		Renderer_RenderFadingInEntities();
	RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
	// Leave these effects to the software pass after transparent triangles are composited
	#ifndef REVC_SOFTWARE_POLYGONS
	Weather_RenderRainStreaks();
	Coronas_RenderSunReflection();
#endif
		POP_RENDERGROUP();
	#ifdef REVC_SOFTWARE_POLYGONS
	// Composite material transparency after opaque world rendering
	SoftwarePolygons_FlushTransparentTriangles(); // rouz edit (ChatGPT)
	// End world-pass capture before the dedicated effects pass begins
	SoftwarePolygons_EndWorldEffects();
	// Add world effects to the CPU framebuffer before presenting it
	RenderSoftwareWorldEffects(); // rouz edit (ChatGPT)
	// Resume capture for debug geometry and screen overlays
	SoftwarePolygons_BeginWorldEffects();
#endif
	}

void
RenderDebugShit(void)
{
	// Capture world debug lines alongside the software scene // rouz edit (ChatGPT)
	PUSH_RENDERGROUP("RenderDebugShit");
	TheScripts_RenderTheScriptDebugLines();
#ifndef FINAL
	if(gbShowCollisionLines)
		Renderer_RenderCollisionLines();
	PathFind_DisplayPathData();
	Debug_DrawLines();
	DefinedState();
#endif
	POP_RENDERGROUP();
}

void
RenderEffects(void)
{
	#ifdef REVC_SOFTWARE_POLYGONS
	// Hide effects that are still drawn outside the CPU framebuffer
	return;
#endif
	#ifdef NEW_RENDERER
	if(gbNewRenderer){
		RenderEffects_new();
		return;
	}
#endif
	PUSH_RENDERGROUP("RenderEffects");
	Glass_Render();
	// Enter the C water-cannon algorithm with the original owner expressions
	WaterCannons_Render();
	// Enter the C special-effects controller with the original arguments
	SpecialFX_Render();
	// Enter the C rope algorithm with the original owner expressions
	Ropes_Render();
	Shadows_RenderStaticShadows();
	Shadows_RenderStoredShadows();
	// Enter the C skidmark algorithm with the original owner expressions
	Skidmarks_Render();
	PlayerSwim_RenderRipples(); // rouz edit (Claude)
	// Render the C antenna pool
	Antennas_Render();
	// Enter the C rubbish algorithm with the original owner expressions
	Rubbish_Render();
	Coronas_Render();
	Particle_Render();
	PacManPickups_Render();
	// Enter the complete C weapon effect operation
	WeaponEffects_Render();
	// Enter the C point-light algorithm with the original owner expressions
	PointLights_RenderFogEffect();
	// Enter the C moving-scenery algorithm at the original call point
	MovingThings_Render();
	Renderer_RenderFirstPersonVehicle();
	POP_RENDERGROUP();
}

void
Render2dStuff(void)
{
	// Rasterize HUD and other screen overlays into the active software frame // rouz edit (ChatGPT)
	// Leave menu rendering separate from the in-game HUD switch
	#ifdef REVC_SOFTWARE_POLYGONS
	if(SoftwarePolygons_FramePending() && !SoftwarePolygons_Get(SOFTPOLY_renderHudStage))
		return;
#endif
		PUSH_RENDERGROUP("Render2dStuff");
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
	RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);

	Replay_Display(); // rouz edit (Claude)
	Pickups_RenderPickUpText();

	if(Camera_GetWideScreenOn()
#ifdef CUTSCENE_BORDERS_SWITCH
		&& Frontend_GetPrefsCutsceneBorders()
#endif
		)
		Camera_DrawBordersForWideScreen();

	CPlayerPed *player = FindPlayerPed(); // rouz edit (Claude)
	int weaponType = 0;
	if(player)
		weaponType = (&PED(player)->m_weapons[PED(player)->m_currentWeapon])->m_eWeaponType; // rouz edit (Claude)

	bool firstPersonWeapon = false;
	int cammode = Camera_GetActiveCamMode();
	if(cammode == CAMERA_MODE_SNIPER ||
	   cammode == CAMERA_MODE_SNIPER_RUNABOUT ||
	   cammode == CAMERA_MODE_ROCKETLAUNCHER ||
	   cammode == CAMERA_MODE_ROCKETLAUNCHER_RUNABOUT ||
	   cammode == CAMERA_MODE_CAMERA)
		firstPersonWeapon = true;

	// Draw black border for sniper and rocket launcher
	if((weaponType == WEAPONTYPE_SNIPERRIFLE || weaponType == WEAPONTYPE_ROCKETLAUNCHER || weaponType == WEAPONTYPE_LASERSCOPE) && firstPersonWeapon){
		CRGBA black = RGBA_Make(0, 0, 0, 255);

		// top and bottom strips
		if (weaponType == WEAPONTYPE_ROCKETLAUNCHER) {
			MainDrawSolidRect(Rect_Make(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT / 2 - SCREEN_SCALE_Y(180)), black); // rouz edit (Claude)
			MainDrawSolidRect(Rect_Make(0.0f, SCREEN_HEIGHT / 2 + SCREEN_SCALE_Y(170), SCREEN_WIDTH, SCREEN_HEIGHT), black); // rouz edit (Claude)
		}
		else {
			MainDrawSolidRect(Rect_Make(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT / 2 - SCREEN_SCALE_Y(210)), black); // rouz edit (Claude)
			MainDrawSolidRect(Rect_Make(0.0f, SCREEN_HEIGHT / 2 + SCREEN_SCALE_Y(210), SCREEN_WIDTH, SCREEN_HEIGHT), black); // rouz edit (Claude)
		}
		MainDrawSolidRect(Rect_Make(0.0f, 0.0f, SCREEN_WIDTH / 2 - SCREEN_SCALE_X(210), SCREEN_HEIGHT), black); // rouz edit (Claude)
		MainDrawSolidRect(Rect_Make(SCREEN_WIDTH / 2 + SCREEN_SCALE_X(210), 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT), black); // rouz edit (Claude)
	}

	MusicDisplay_StationName(&MusicManager);
	// Enter the complete C console implementation with the original singleton
	Console_Display(&TheConsole);
#ifdef GTA_SCENE_EDIT
	if(SceneEdit_m_bEditOn)
		SceneEdit_Draw();
	else
#endif
		Hud_Draw();

	// Enter the C special-effects controller with the original arguments
	SpecialFX_Render2DFXs();
	OnscreenTimer_ProcessForDisplay(&OnscreenTimer_state);
	Messages_Display();
	Darkel_DrawMessages();
	Garages_PrintMessages();
	Pad_PrintErrorMessage();
	Font_DrawFonts();
#ifndef MASTER
	Occlusion_Render();
#endif

#ifdef DEBUGMENU
	DebugMenuRender();
#endif
	POP_RENDERGROUP();
}

void
RenderMenus(void)
{
	// Keep menus and the console on the same active framebuffer path // rouz edit (ChatGPT)
	if (Frontend_GetMenuActive())
	{
		PUSH_RENDERGROUP("RenderMenus");
		Frontend_DrawFrontEnd();
		POP_RENDERGROUP();
	}
#ifndef MASTER
	else
		VarConsole_Check(&VarConsole); // rouz edit (ChatGPT)
#endif
}

void
Render2dStuffAfterFade(void)
{
	// Draw post-fade text and credits into the active software frame // rouz edit (ChatGPT)
	// Skip post-fade HUD elements while keeping the frontend menu available
	#ifdef REVC_SOFTWARE_POLYGONS
	if(SoftwarePolygons_FramePending() && !SoftwarePolygons_Get(SOFTPOLY_renderHudStage) &&
	   !Frontend_GetMenuActive())
		return;
#endif
		PUSH_RENDERGROUP("Render2dStuffAfterFade");
#ifndef MASTER
	DisplayGameDebugText();
#endif

#ifdef MOBILE_IMPROVEMENTS
	if (Draw_FadeValue != 0)
#endif
	Hud_DrawAfterFade();
	Font_DrawFonts();
	// Enter the complete C credits implementation with the original arguments
	Credits_Render();
	POP_RENDERGROUP();
}

void
Idle(void *arg)
{
	Timer_Update();

	tbInit();

	// Preserve the original operation through the C sprite interface
	Sprite2d_InitPerFrame();
	Font_InitPerFrame();

	PUSH_MEMID(MEMID_GAME_PROCESS);
	// Enter the C point-light algorithm with the original owner expressions
	PointLights_InitPerFrame();

	tbStartTimer(0, "CGame::Process");
	Game_Process();
	tbEndTimer("CGame::Process");
	POP_MEMID();

	tbStartTimer(0, "DMAudio.Service");
	DMAudio_Service();
	tbEndTimer("DMAudio.Service");

	if(Game_bDemoMode && (*Timer_GetTimeInMilliseconds()) > (3*60 + 30)*1000 && !Cutscene_IsProcessing()){ // rouz edit (ChatGPT)
		WANT_TO_LOAD = false;
		(*Frontend_GetWantToRestartPtr()) = true;
		return;
	}

	if((*Frontend_GetWantToRestartPtr()) || FOUND_GAME_TO_LOAD)
	{
		return;
	}
	
	// Use the complete C lighting owner and its borrowed SDK handles
	Lights_SetLightsWithTimeOfDayColour(Scene.world);

	if(arg == nil)
		return;

	PUSH_MEMID(MEMID_RENDER);

	if(!Frontend_GetMenuActive() && Camera_GetScreenFadeStatus() != FADE_2)
	{
		// This is from SA, but it's nice for windowed mode
#if defined(GTA_PC) && !defined(RW_GL3)
		RwV2d pos;
		pos.x = SCREEN_WIDTH / 2.0f;
		pos.y = SCREEN_HEIGHT / 2.0f;
		RsMouseSetPos(&pos);
#endif

		tbStartTimer(0, "CnstrRenderList");
#ifdef PC_WATER
		WaterLevel_PreCalcWaterGeometry();
#endif
#ifdef NEW_RENDERER
		if(gbNewRenderer){
			World_AdvanceCurrentScanCode();	// don't think this is even necessary
			Renderer_ClearForFrame();
		}
#endif
		Renderer_ConstructRenderList();
		tbEndTimer("CnstrRenderList");

		tbStartTimer(0, "PreRender");
		Renderer_PreRender();
		tbEndTimer("PreRender");

#ifdef FIX_BUGS
		RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE); // TODO: temp? this fixes OpenGL render but there should be a better place for this
		// This has to be done BEFORE RwCameraBeginUpdate
		RwCameraSetFarClipPlane(Scene.camera, TimeCycle_GetFarClip()*10.f);	// rouz edit, increased the far plane to avoid visible clipping
		RwCameraSetFogDistance(Scene.camera, TimeCycle_GetFogStart());
#endif

		if(Weather_LightningFlash && !CullZones_CamNoRain()){
			if(!DoRWStuffStartOfFrame_Horizon(255, 255, 255, 255, 255, 255, 255))
				goto popret;
		}else{
			if(!DoRWStuffStartOfFrame_Horizon(TimeCycle_GetSkyTopRed(), TimeCycle_GetSkyTopGreen(), TimeCycle_GetSkyTopBlue(),
						TimeCycle_GetSkyBottomRed(), TimeCycle_GetSkyBottomGreen(), TimeCycle_GetSkyBottomBlue(),
						255))
				goto popret;
		}

		DefinedState();

#ifndef FIX_BUGS
		RwCameraSetFarClipPlane(Scene.camera, TimeCycle_GetFarClip());
		RwCameraSetFogDistance(Scene.camera, TimeCycle_GetFogStart());
#endif

		tbStartTimer(0, "RenderScene");
		RenderScene();
		tbEndTimer("RenderScene");

				// Render the auxiliary environment map before software framebuffer presentation
			#ifdef EXTENDED_PIPELINES
		// Generate the vehicle environment map only for advanced material shading
		#ifdef REVC_SOFTWARE_POLYGONS
		if(SoftwarePolygons_Get(SOFTPOLY_renderAdvancedMaterialsStage))
#endif
			CustomPipes_EnvMapRender();
			#endif
		
		RenderDebugShit();
				// Composite screen-space droplets before camera postfx so temporal history includes them
#ifdef REVC_SOFTWARE_POLYGONS
#ifdef SCREEN_DROPLETS
		// Process and draw screen-space droplets after debug geometry and before camera postfx
		// Skip droplet processing with the software camera post effects
				if(SoftwarePolygons_Get(SOFTPOLY_renderPostEffectsStage)){
			ScreenDroplets_Process();
			ScreenDroplets_Render();
		}
				#endif
		// Composite queued refraction and splash effects over the completed screen-effects image
		// Skip refraction and splash compositing with camera post effects
		if(SoftwarePolygons_Get(SOFTPOLY_renderPostEffectsStage)) // rouz edit (ChatGPT)
			// Use the complete C motion-blur owner and its live shared state
			MBlur_OverlayRenderFx(Scene.camera, MBlur_pFrontBuffer); // rouz edit (ChatGPT)
		// Apply temporal blur after screen effects and before HUD drawing
		ApplySoftwarePostFX(); // rouz edit (ChatGPT)
#endif
				// Leave duplicate effect and GPU post-processing passes on the existing renderer // rouz edit (ChatGPT)
#ifndef REVC_SOFTWARE_POLYGONS
		RenderEffects();

		if((Camera_GetBlurType() == MOTION_BLUR_NONE || Camera_GetBlurType() == MOTION_BLUR_LIGHT_SCENE) &&
		   Camera_GetScreenReductionPercentage() > 0.0f)
		        Camera_SetMotionBlurAlpha(150);

#ifdef SCREEN_DROPLETS
		// Use the complete C post-processing owner and its live shared state
		PostFX_GetBackBuffer(Scene.camera);
		ScreenDroplets_Process();
		ScreenDroplets_Render();
#endif

		tbStartTimer(0, "RenderMotionBlur");
		Camera_RenderMotionBlur();
		tbEndTimer("RenderMotionBlur");
#endif
		
		tbStartTimer(0, "Render2dStuff");
		Render2dStuff();
		tbEndTimer("Render2dStuff");
	}else{
		Draw_CalculateAspectRatio();
#ifdef ASPECT_RATIO_SCALE
		CameraSize(Scene.camera, nil, SCREEN_VIEWWINDOW, SCREEN_ASPECT_RATIO);
#else
		CameraSize(Scene.camera, nil, SCREEN_VIEWWINDOW, DEFAULT_ASPECT_RATIO);
#endif
		VisibilityPlugins_SetRenderWareCamera(Scene.camera);
		RwCameraClear(Scene.camera, &gColourTop, CLEARMODE);
		if(!RsCameraBeginUpdate(Scene.camera))
			goto popret;
	}

	tbStartTimer(0, "RenderMenus");
	RenderMenus();
	tbEndTimer("RenderMenus");

#ifdef PS2_MENU
	if ( TheMemoryCard.m_bWantToLoad )
		goto popret;
#endif

	tbStartTimer(0, "DoFade");
	DoFade();
	tbEndTimer("DoFade");

	tbStartTimer(0, "Render2dStuff-Fade");
	Render2dStuffAfterFade();
	tbEndTimer("Render2dStuff-Fade");
	// Credits_Render(); // They added it to function above and also forgot it here
#ifdef XBOX_MESSAGE_SCREEN
	// Keep frontend overlays tied to the visible menu in the software target
	#ifdef REVC_SOFTWARE_POLYGONS
	if(Frontend_GetMenuActive())
#endif
		Frontend_DrawOverlays();
	#endif

	// Capture optional timebar diagnostics in the completed software frame // rouz edit (ChatGPT)
#ifdef TIMEBARS
	if (gbShowTimebars)
		tbDisplay();
#endif

	DoRWStuffEndOfFrame();

	POP_MEMID();	// MEMID_RENDER

	if(g_SlowMode) 
		ProcessSlowMode();
	return;

popret:	POP_MEMID();	// MEMID_RENDER
}

void
FrontendIdle(void)
{
	Draw_CalculateAspectRatio();
	Timer_Update();
	// Preserve the original operation through the C sprite interface
	Sprite2d_SetRecipNearClip(); // this should be on InitialiseRenderWare according to PS2 asm. seems like a bug fix
	// Preserve the original operation through the C sprite interface
	Sprite2d_InitPerFrame();
	Font_InitPerFrame();
	Pad_UpdatePads();
	Frontend_Process();

	if(RsGlobal.quit)
		return;

	CameraSize(Scene.camera, nil, SCREEN_VIEWWINDOW, SCREEN_ASPECT_RATIO);
	VisibilityPlugins_SetRenderWareCamera(Scene.camera);
	RwCameraClear(Scene.camera, &gColourTop, CLEARMODE);
	if(!RsCameraBeginUpdate(Scene.camera))
		return;

	DefinedState(); // seems redundant, but breaks resolution change.
	RenderMenus();
#ifdef XBOX_MESSAGE_SCREEN
	Frontend_DrawOverlays();
#endif
	DoFade();
	Render2dStuffAfterFade();
	Font_DrawFonts();
	DoRWStuffEndOfFrame();
}

void
InitialiseGame(void)
{
	LoadingScreen(nil, nil, "loadsc0");
	Game_Initialise("DATA\\GTA_VC.DAT");
}

RsEventStatus
AppEventHandler(RsEvent event, void *param)
{
	switch( event )
	{
		case rsINITIALIZE:
		{
			Game_InitialiseOnceBeforeRW();
			return RsInitialize() ? rsEVENTPROCESSED : rsEVENTERROR;
		}

		case rsCAMERASIZE:
		{
											
			CameraSize(Scene.camera, (RwRect *)param,
				SCREEN_VIEWWINDOW, DEFAULT_ASPECT_RATIO);
			
			return rsEVENTPROCESSED;
		}

		case rsRWINITIALIZE:
		{
			return Initialise3D(param) ? rsEVENTPROCESSED : rsEVENTERROR;
		}

		case rsRWTERMINATE:
		{
			Terminate3D();

			return rsEVENTPROCESSED;
		}

		case rsTERMINATE:
		{
			Game_FinalShutdown();

			return rsEVENTPROCESSED;
		}

		case rsPLUGINATTACH:
		{
			return PluginAttach() ? rsEVENTPROCESSED : rsEVENTERROR;
		}

		case rsINPUTDEVICEATTACH:
		{
			AttachInputDevices();

			return rsEVENTPROCESSED;
		}

		case rsIDLE:
		{
			Idle(param);

			return rsEVENTPROCESSED;
		}

		case rsFRONTENDIDLE:
		{
			FrontendIdle();

			return rsEVENTPROCESSED;
		}

		case rsACTIVATE:
		{
			param ? DMAudio_ReacquireDigitalHandle() : DMAudio_ReleaseDigitalHandle();

			return rsEVENTPROCESSED;
		}

		default:
		{
			return rsEVENTNOTPROCESSED;
		}
	}
}

#ifndef MASTER
void
TheModelViewer(void)
{
#if (defined(GTA_PS2) || defined(GTA_XBOX))
	//TODO
#else

	// This is not original. Because;
	// 1- We want 2D things to be initalized, whereas original AnimViewer doesn't use them. my additions marked with X
	// 2- VC Mobile code run it like main function(as opposed to III and LCS), so it has it's own loop inside it, but our func. already called in a loop.

	Draw_CalculateAspectRatio(); // X
	AnimViewer_Update(); // rouz edit (ChatGPT)
	// Use the complete C lighting owner and its borrowed SDK handles
	Lights_SetLightsWithTimeOfDayColour(Scene.world);
	Renderer_ConstructRenderList();
	DoRWStuffStartOfFrame(TimeCycle_GetSkyTopRed()*0.5f, TimeCycle_GetSkyTopGreen()*0.5f, TimeCycle_GetSkyTopBlue()*0.5f,
		TimeCycle_GetSkyBottomRed(), TimeCycle_GetSkyBottomGreen(), TimeCycle_GetSkyBottomBlue(),
		255);
	// Start the software framebuffer before the animation viewer submits its model
	#ifdef REVC_SOFTWARE_POLYGONS
	RwRGBA viewerSkyTop = { // rouz edit (Claude)
		(RwUInt8)(TimeCycle_GetSkyTopRed()*0.5f),
		(RwUInt8)(TimeCycle_GetSkyTopGreen()*0.5f),
		(RwUInt8)(TimeCycle_GetSkyTopBlue()*0.5f), 255
	};
	RwRGBA viewerSkyBottom = { // rouz edit (Claude)
		(RwUInt8)TimeCycle_GetSkyBottomRed(),
		(RwUInt8)TimeCycle_GetSkyBottomGreen(),
		(RwUInt8)TimeCycle_GetSkyBottomBlue(), 255
	};
	SoftwarePolygons_BeginFrame(Scene.camera, RwRasterGetWidth(RwCameraGetRaster(Scene.camera)), // rouz edit (Claude)
		RwRasterGetHeight(RwCameraGetRaster(Scene.camera)), &viewerSkyTop, &viewerSkyBottom);
	SoftwarePolygons_BeginWorldEffects();
#endif
	
	// Preserve the original operation through the C sprite interface
	Sprite2d_SetRecipNearClip(); // X
	// Preserve the original operation through the C sprite interface
	Sprite2d_InitPerFrame(); // X
	Font_InitPerFrame(); // X
	DefinedState();
	VisibilityPlugins_InitAlphaEntityList();
	AnimViewer_Render(); // rouz edit (ChatGPT)
	Render2dStuff(); // X
	DoRWStuffEndOfFrame();
	Timer_Update();
#endif
}
#endif


#ifdef GTA_PS2
void TheGame(void)
{
	printf("Into TheGame!!!\n");

	PUSH_MEMID(MEMID_GAME);	// NB: not popped

	Timer_Initialise();

	Game_Initialise("DATA\\GTA3.DAT");

	Const char *splash = GetRandomSplashScreen(); // inlined here

	LoadingScreen("Starting Game", NULL, splash);

#ifdef GTA_PS2
	// TODO(MIAMI): not checked yet
	if (   MemoryCard_CheckCardInserted(&TheMemoryCard, CARD_ONE) == NO_ERR_SUCCESS // rouz edit (Claude)
		&& MemoryCard_ChangeDirectory(&TheMemoryCard, CARD_ONE, TheMemoryCard.Cards[CARD_ONE].dir) // rouz edit (Claude)
		&& MemoryCard_FindMostRecentFileName(&TheMemoryCard, CARD_ONE, TheMemoryCard.MostRecentFile) == true // rouz edit (Claude)
		&& MemoryCard_CheckDataNotCorrupt(&TheMemoryCard, TheMemoryCard.MostRecentFile)) // rouz edit (Claude)
	{
		strcpy(TheMemoryCard.LoadFileName, TheMemoryCard.MostRecentFile);
		TheMemoryCard.b_FoundRecentSavedGameWantToLoad = true;

		if (Frontend_GetPrefsLanguage() != MemoryCard_GetLanguageToLoad(&TheMemoryCard)) // rouz edit (Claude)
		{
			Frontend_SetPrefsLanguage(MemoryCard_GetLanguageToLoad(&TheMemoryCard)); // rouz edit (Claude)
			Text_Unload(&TheText);
			Text_Load(&TheText);
		}

		Game_currLevel = MemoryCard_GetLevelToLoad(&TheMemoryCard); // rouz edit (Claude)
	}
#else
	//TODO
#endif

	while (true)
	{
		if (FOUND_GAME_TO_LOAD)
		{
			Const char *splash1 = GetLevelSplashScreen(Game_currLevel);
			LoadSplash(splash1);
		}

		WANT_TO_LOAD = false;

		Timer_Update();

		while (!((*Frontend_GetWantToRestartPtr()) || FOUND_GAME_TO_LOAD))
		{
			// Preserve the original operation through the C sprite interface
			Sprite2d_InitPerFrame();
			Font_InitPerFrame();

			PUSH_MEMID(MEMID_GAME_PROCESS)
			// Enter the C point-light algorithm with the original owner expressions
			PointLights_InitPerFrame();
			Game_Process();
			POP_MEMID();

			DMAudio_Service();

			if (Game_bDemoMode && (*Timer_GetTimeInMilliseconds()) > (3*60 + 30)*1000 && !Cutscene_IsProcessing()) // rouz edit (ChatGPT)
			{
				WANT_TO_LOAD = false;
				(*Frontend_GetWantToRestartPtr()) = true;
				break;
			}

			if ((*Frontend_GetWantToRestartPtr()) || FOUND_GAME_TO_LOAD)
				break;

			// Use the complete C lighting owner and its borrowed SDK handles
			Lights_SetLightsWithTimeOfDayColour(Scene.world);

			PUSH_MEMID(MEMID_RENDER);

			Renderer_ConstructRenderList();

			if ((!Frontend_GetMenuActive() || Frontend_GetRenderGameInMenu() == true) && Camera_GetScreenFadeStatus() != FADE_2 )
			{
				Renderer_PreRender();
				// TODO(MIAMI): something ps2all specific

#ifdef FIX_BUGS
				// This has to be done BEFORE RwCameraBeginUpdate
				RwCameraSetFarClipPlane(Scene.camera, TimeCycle_GetFarClip());
				RwCameraSetFogDistance(Scene.camera, TimeCycle_GetFogStart());
#endif

				if (Weather_LightningFlash && !CullZones_CamNoRain())
					DoRWStuffStartOfFrame_Horizon(255, 255, 255, 255, 255, 255, 255);
				else
					DoRWStuffStartOfFrame_Horizon(TimeCycle_GetSkyTopRed(), TimeCycle_GetSkyTopGreen(), TimeCycle_GetSkyTopBlue(), TimeCycle_GetSkyBottomRed(), TimeCycle_GetSkyBottomGreen(), TimeCycle_GetSkyBottomBlue(), 255);

				DefinedState();
#ifndef FIX_BUGS
				RwCameraSetFarClipPlane(Scene.camera, TimeCycle_GetFarClip());
				RwCameraSetFogDistance(Scene.camera, TimeCycle_GetFogStart());
#endif

				RenderScene();
				RenderDebugShit();
				RenderEffects();

				if ((Camera_GetBlurType() == MOTION_BLUR_NONE || Camera_GetBlurType() == MOTION_BLUR_LIGHT_SCENE) && Camera_GetScreenReductionPercentage() > 0.0f)
					Camera_SetMotionBlurAlpha(150);
				Camera_RenderMotionBlur();

				Render2dStuff();
			}
			else
			{
				CameraSize(Scene.camera, NULL, SCREEN_VIEWWINDOW, SCREEN_ASPECT_RATIO);
				VisibilityPlugins_SetRenderWareCamera(Scene.camera);
				RwCameraClear(Scene.camera, &gColourTop, CLEARMODE);
				RsCameraBeginUpdate(Scene.camera);
			}

			RenderMenus();

			if (WANT_TO_LOAD)
			{
				POP_MEMID();	// MEMID_RENDER
				break;
			}

			DoFade();
			Render2dStuffAfterFade();
			// Enter the complete C credits implementation with the original arguments
			Credits_Render();

			DoRWStuffEndOfFrame();

			while (frameCount < 2)
				;

			frameCount = 0;

			Timer_Update();

			POP_MEMID():	// MEMID_RENDER

			if (g_SlowMode)
				ProcessSlowMode();
		}

		Pad_ResetCheats();
		Pad_StopPadsShaking();
		DMAudio_ChangeMusicMode(MUSICMODE_DISABLE);
		Game_ShutDownForRestart();
		Timer_Stop();

		if ((*Frontend_GetWantToRestartPtr()) || FOUND_GAME_TO_LOAD)
		{
			if (FOUND_GAME_TO_LOAD)
			{
				(*Frontend_GetWantToRestartPtr()) = true;
				WANT_TO_LOAD = true;
			}

			Game_InitialiseWhenRestarting();
			DMAudio_ChangeMusicMode(MUSICMODE_GAME);
			(*Frontend_GetWantToRestartPtr()) = false;

			continue;
		}

		break;
	}

	DMAudio_Terminate();
}


void SystemInit()
{
#ifdef USE_CUSTOM_ALLOCATOR
	InitMemoryMgr();
#endif
	
#ifdef GTA_PS2
	FileMgr_InitCdSystem();
	
	char path[256];
	
	sprintf(path, "cdrom0:\\%s%s;1", "SYSTEM\\", "IOPRP241.IMG");
	
	sceSifInitRpc(0);
	
	while ( !sceSifRebootIop(path) )
		;
	while( !sceSifSyncIop() )
		;
	
	sceSifInitRpc(0);
	
	FileMgr_InitCdSystem();
	
	sceFsReset();

	FileMgr_InitCd();
	
	char modulepath[256];
	
	strcpy(modulepath, "cdrom0:\\");
	strcat(modulepath, "SYSTEM\\");
	strcat(modulepath, "SIO2MAN.IRX");
	LoadModule(modulepath);
	
	strcpy(modulepath, "cdrom0:\\");
	strcat(modulepath, "SYSTEM\\");
	strcat(modulepath, "PADMAN.IRX");
	LoadModule(modulepath);
	
	strcpy(modulepath, "cdrom0:\\");
	strcat(modulepath, "SYSTEM\\");
	strcat(modulepath, "LIBSD.IRX");
	LoadModule(modulepath);
	
	strcpy(modulepath, "cdrom0:\\");
	strcat(modulepath, "SYSTEM\\");
	strcat(modulepath, "SDRDRV.IRX");
	LoadModule(modulepath);
	
	strcpy(modulepath, "cdrom0:\\");
	strcat(modulepath, "SYSTEM\\");
	strcat(modulepath, "MCMAN.IRX");
	LoadModule(modulepath);
	
	strcpy(modulepath, "cdrom0:\\");
	strcat(modulepath, "SYSTEM\\");
	strcat(modulepath, "MCSERV.IRX");
	LoadModule(modulepath);

	strcpy(modulepath, "cdrom0:\\");
	strcat(modulepath, "SYSTEM\\");
	strcat(modulepath, "CDSTREAM.IRX");
	LoadModule(modulepath);

	strcpy(modulepath, "cdrom0:\\");
	strcat(modulepath, "SYSTEM\\");
	strcat(modulepath, "SAMPMAN2.IRX");
	LoadModule(modulepath);
#endif
	

#ifdef GTA_PS2
	ThreadParam param;
	
	param.entry = &IdleThread;
	param.stack = idleThreadStack;
	param.stackSize = 2048;
	param.initPriority = 127;
	param.gpReg = &_gp;
	
	int thread = CreateThread(&param);
	StartThread(thread, NULL);
#else
	//
#endif
	
#ifdef GTA_PS2_STUFF
	Pad_Initialise();
#endif
	Pad_GetPad(0)->Mode = 0;
	
	Game_frenchGame = false;
	Game_germanGame = false;
	Game_nastyGame = true;
	Frontend_SetPrefsAllowNastyGame(true);
	
#ifdef GTA_PS2
	// TODO(MIAMI): this code probably went elsewhere?
	int32 lang = sceScfGetLanguage();
	if ( lang  == SCE_ITALIAN_LANGUAGE )
		Frontend_SetPrefsLanguage(LANGUAGE_ITALIAN);
	else if ( lang  == SCE_SPANISH_LANGUAGE )
		Frontend_SetPrefsLanguage(LANGUAGE_SPANISH);
	else if ( lang  == SCE_GERMAN_LANGUAGE )
	{
		Game_germanGame = true;
		Game_nastyGame = false;
		Frontend_SetPrefsAllowNastyGame(false);
		Frontend_SetPrefsLanguage(LANGUAGE_GERMAN);
	}
	else if ( lang  == SCE_FRENCH_LANGUAGE )
	{
		Game_frenchGame = true;
		Game_nastyGame = false;
		Frontend_SetPrefsAllowNastyGame(false);
		Frontend_SetPrefsLanguage(LANGUAGE_FRENCH);
	}
	else
		Frontend_SetPrefsLanguage(LANGUAGE_AMERICAN);
	
	Frontend_InitialiseMenuContentsAfterLoadingGame();
#else
	//
#endif
	
#ifdef GTA_PS2
	// Construct the memory card state the C++ global constructor used to set up
	MemoryCard_Construct(&TheMemoryCard); // rouz edit (Claude)
	MemoryCard_Init(&TheMemoryCard); // rouz edit (Claude)
#endif
}

int VBlankCounter(int ca)
{
	frameCount++;
	ExitHandler();
	return 0;
}

// linked against by RW!
extern "C" void WaitVBlank(void)
{
	int32 startFrame = frameCount;
	while(startFrame == frameCount);
}

void GameInit(bool onlyRW)
{
	if(onlyRW)
	{
#ifdef GTA_PS2
		Initialise3D(nil);
#else
		Initialise3D(nil);	//TODO: window parameter
#endif
		gameAlreadyInitialised = true;
	}
	else
	{
		if ( !gameAlreadyInitialised )
#ifdef GTA_PS2
			Initialise3D(nil);
#else
			Initialise3D(nil);	//TODO: window parameter
#endif
		}

#ifdef GTA_PS2
		char *files[] =
		{
			"\\ANIM\\CUTS.IMG;1",
			"\\ANIM\\CUTS.DIR;1",
			"\\ANIM\\PED.IFP;1",
			"\\MODELS\\FRONTEN1.TXD;1",
			"\\MODELS\\FRONTEN2.TXD;1",
			"\\MODELS\\FONTS.TXD;1",
			"\\MODELS\\HUD.TXD;1",
			"\\MODELS\\PARTICLE.TXD;1",
			"\\MODELS\\MISC.TXD;1",
			"\\MODELS\\GENERIC.TXD;1",
			"\\MODELS\\GTA3.DIR;1",
			// TODO: japanese?
#ifdef GTA_PAL
			"\\TEXT\\ENGLISH.GXT;1",
			"\\TEXT\\FRENCH.GXT;1",
			"\\TEXT\\GERMAN.GXT;1",
			"\\TEXT\\ITALIAN.GXT;1",
			"\\TEXT\\SPANISH.GXT;1",
#else
			"\\TEXT\\AMERICAN.GXT;1",
#endif
			"\\MODELS\\COLL\\GENERIC.COL;1",
			"\\MODELS\\COLL\\VEHICLES.COL;1",
			"\\MODELS\\COLL\\PEDS.COL;1",
			"\\MODELS\\COLL\\WEAPONS.COL;1",
			"\\MODELS\\GENERIC\\AIR_VLO.DFF;1",
			"\\MODELS\\GENERIC\\WHEELS.DFF;1",
			"\\MODELS\\GENERIC\\ARROW.DFF;1",
			"\\MODELS\\GENERIC\\ZONECYLB.DFF;1",
			"\\DATA\\HANDLING.CFG;1",
			"\\DATA\\SURFACE.DAT;1",
			"\\DATA\\PEDSTATS.DAT;1",
			"\\DATA\\TIMECYC.DAT;1",
			"\\DATA\\PARTICLE.CFG;1",
			"\\DATA\\DEFAULT.DAT;1",
			"\\DATA\\DEFAULT.IDE;1",
			"\\DATA\\GTA_VC.DAT;1",
			"\\DATA\\OBJECT.DAT;1",
			"\\DATA\\MAP.ZON;1",
			"\\DATA\\NAVIG.ZON;1",
			"\\DATA\\INFO.ZON;1",
			"\\DATA\\WATERPRO.DAT;1",
			"\\DATA\\MAIN.SCM;1",
			"\\DATA\\CARCOLS.DAT;1",
			"\\DATA\\PED.DAT;1",
			"\\DATA\\FISTFITE.DAT;1",
			"\\DATA\\WEAPON.DAT;1",
			"\\DATA\\PEDGRP.DAT;1",
			"\\DATA\\PATHS\\FLIGHT.DAT;1",
			"\\DATA\\PATHS\\FLIGHT2.DAT;1",
			"\\DATA\\PATHS\\FLIGHT3.DAT;1",
			"\\DATA\\PATHS\\SPATH0.DAT;1",
			"\\DATA\\MAPS\\LITTLEHA\\LITTLEHA.IDE;1",
			"\\DATA\\MAPS\\DOWNTOWN\\DOWNTOWN.IDE;1",
			"\\DATA\\MAPS\\DOWNTOWS\\DOWNTOWS.IDE;1",
			"\\DATA\\MAPS\\DOCKS\\DOCKS.IDE;1",
			"\\DATA\\MAPS\\WASHINTN\\WASHINTN.IDE;1",
			"\\DATA\\MAPS\\WASHINTS\\WASHINTS.IDE;1",
			"\\DATA\\MAPS\\OCEANDRV\\OCEANDRV.IDE;1",
			"\\DATA\\MAPS\\OCEANDN\\OCEANDN.IDE;1",
			"\\DATA\\MAPS\\GOLF\\GOLF.IDE;1",
			"\\DATA\\MAPS\\BRIDGE\\BRIDGE.IDE;1",
			"\\DATA\\MAPS\\STARISL\\STARISL.IDE;1",
			"\\DATA\\MAPS\\NBEACHBT\\NBEACHBT.IDE;1",
			"\\DATA\\MAPS\\NBEACHW\\NBEACHW.IDE;1",
			"\\DATA\\MAPS\\NBEACH\\NBEACH.IDE;1",
			"\\DATA\\MAPS\\BANK\\BANK.IDE;1",
			"\\DATA\\MAPS\\MALL\\MALL.IDE;1",
			"\\DATA\\MAPS\\YACHT\\YACHT.IDE;1",
			"\\DATA\\MAPS\\CISLAND\\CISLAND.IDE;1",
			"\\DATA\\MAPS\\CLUB\\CLUB.IDE;1",
			"\\DATA\\MAPS\\HOTEL\\HOTEL.IDE;1",
			"\\DATA\\MAPS\\LAWYERS\\LAWYERS.IDE;1",
			"\\DATA\\MAPS\\STRIPCLB\\STRIPCLB.IDE;1",
			"\\DATA\\MAPS\\AIRPORT\\AIRPORT.IDE;1",
			"\\DATA\\MAPS\\HAITI\\HAITI.IDE;1",
			"\\DATA\\MAPS\\HAITIN\\HAITIN.IDE;1",
			"\\DATA\\MAPS\\CONCERTH\\CONCERTH.IDE;1",
			"\\DATA\\MAPS\\MANSION\\MANSION.IDE;1",
			"\\DATA\\MAPS\\ISLANDSF\\ISLANDSF.IDE;1",
			"\\DATA\\MAPS\\LITTLEHA\\LITTLEHA.IPL;1",
			"\\DATA\\MAPS\\DOWNTOWN\\DOWNTOWN.IPL;1",
			"\\DATA\\MAPS\\DOWNTOWS\\DOWNTOWS.IPL;1",
			"\\DATA\\MAPS\\DOCKS\\DOCKS.IPL;1",
			"\\DATA\\MAPS\\WASHINTN\\WASHINTN.IPL;1",
			"\\DATA\\MAPS\\WASHINTS\\WASHINTS.IPL;1",
			"\\DATA\\MAPS\\OCEANDRV\\OCEANDRV.IPL;1",
			"\\DATA\\MAPS\\OCEANDN\\OCEANDN.IPL;1",
			"\\DATA\\MAPS\\GOLF\\GOLF.IPL;1",
			"\\DATA\\MAPS\\BRIDGE\\BRIDGE.IPL;1",
			"\\DATA\\MAPS\\STARISL\\STARISL.IPL;1",
			"\\DATA\\MAPS\\NBEACHBT\\NBEACHBT.IPL;1",
			"\\DATA\\MAPS\\NBEACH\\NBEACH.IPL;1",
			"\\DATA\\MAPS\\NBEACHW\\NBEACHW.IPL;1",
			"\\DATA\\MAPS\\CISLAND\\CISLAND.IPL;1",
			"\\DATA\\MAPS\\AIRPORT\\AIRPORT.IPL;1",
			"\\DATA\\MAPS\\HAITI\\HAITI.IPL;1",
			"\\DATA\\MAPS\\HAITIN\\HAITIN.IPL;1",
			"\\DATA\\MAPS\\ISLANDSF\\ISLANDSF.IPL;1",
			"\\DATA\\MAPS\\BANK\\BANK.IPL;1",
			"\\DATA\\MAPS\\MALL\\MALL.IPL;1",
			"\\DATA\\MAPS\\YACHT\\YACHT.IPL;1",
			"\\DATA\\MAPS\\CLUB\\CLUB.IPL;1",
			"\\DATA\\MAPS\\HOTEL\\HOTEL.IPL;1",
			"\\DATA\\MAPS\\LAWYERS\\LAWYERS.IPL;1",
			"\\DATA\\MAPS\\STRIPCLB\\STRIPCLB.IPL;1",
			"\\DATA\\MAPS\\CONCERTH\\CONCERTH.IPL;1",
			"\\DATA\\MAPS\\MANSION\\MANSION.IPL;1",
			"\\DATA\\MAPS\\GENERIC.IDE;1",
			"\\DATA\\OCCLU.IPL;1",
			"\\DATA\\MAPS\\PATHS.IPL;1",
			"\\TXD\\LOADSC0.TXD;1",
			"\\TXD\\LOADSC1.TXD;1",
			"\\TXD\\LOADSC2.TXD;1",
			"\\TXD\\LOADSC3.TXD;1",
			"\\TXD\\LOADSC4.TXD;1",
			"\\TXD\\LOADSC5.TXD;1",
			"\\TXD\\LOADSC6.TXD;1",
			"\\TXD\\LOADSC7.TXD;1",
			"\\TXD\\LOADSC8.TXD;1",
			"\\TXD\\LOADSC9.TXD;1",
			"\\TXD\\LOADSC10.TXD;1",
			"\\TXD\\LOADSC11.TXD;1",
			"\\TXD\\LOADSC12.TXD;1",
			"\\TXD\\LOADSC13.TXD;1",
			"\\TXD\\SPLASH1.TXD;1"
		};
		
		for ( int32 i = 0; i < ARRAY_SIZE(files); i++ )
			SkyRegisterFileOnCd([i]);
#endif
		
#ifdef GTA_PS2
		AddIntcHandler(INTC_VBLANK_S, VBlankCounter, 0);
#endif
		
#ifdef GTA_PS2
		sceCdCLOCK rtc;
		sceCdReadClock(&rtc);
		uint32 seed = rtc.minute + rtc.day;
		uint32 seed2 = (seed << 4)-seed;
		uint32 seed3 = (seed2 << 4)-seed2;
		srand ((seed3<<4)+rtc.second);
#else
		//TODO: mysrand();
#endif
		
		// gameAlreadyInitialised = true;	// why is this gone?
	}
}

int32 SkipAllMPEGs;
int32 gMemoryStickLoadOK;

void PlayIntroMPEGs()
{
#ifdef GTA_PS2
	if (gameAlreadyInitialised)
		RpSkySuspend();

	InitMPEGPlayer();

	float skipTime;		// wrong type, should be int
#ifdef GTA_PAL
	if(gMemoryStickLoadOK)
		skipTime = 2500000;
	else
		skipTime = 5300000;

	if(!SkipAllMPEGs)
		PlayMPEG("cdrom0:\\MOVIES\\VCPAL.PSS;1", false, unk);

	if(!SkipAllMPEGs){
		SkipAllMPEGs = true;
		PlayMPEG("cdrom0:\\MOVIES\\VICEPAL.PSS;1", true, 0);
	}
#else
	if(gMemoryStickLoadOK)
		skipTime = 2750000;
	else
		skipTime = 5500000;

	if(!SkipAllMPEGs)
		PlayMPEG("cdrom0:\\MOVIES\\VCNTSC.PSS;1", false, unk);

	if(!SkipAllMPEGs){
		SkipAllMPEGs = true;
		PlayMPEG("cdrom0:\\MOVIES\\VICE.PSS;1", true, 0);
	}
#endif

	ShutdownMPEGPlayer();

	if ( gameAlreadyInitialised )
		RpSkyResume();
#else
	//TODO
#endif
}

int
main(int argc, char *argv[])
{
#ifdef __MWERKS__
	mwInit(); // metrowerks initialisation
#endif

	SystemInit();

	if(RsEventHandler(rsINITIALIZE, nil) == rsEVENTERROR)
		return 0;

#ifdef GTA_PS2
	int32 r = MemoryCard_CheckCardStateAtGameStartUp(&TheMemoryCard, CARD_ONE); // rouz edit (Claude)
		
	if ( r == ERR_DIRNOENTRY  || r == ERR_NOFORMAT ) // rouz edit (Claude)
	{
		GameInit(true);
		
		Text_Unload(&TheText);
		Text_Load(&TheText);
		
		Font_Initialise();
		
		Frontend_DrawMemoryCardStartUpMenus();
	}else if(r == ERR_OPENNOENTRY) // rouz edit (Claude)
		gMemoryStickLoadOK = false;
	else if(r == ERR_NONE) // rouz edit (Claude)
		gMemoryStickLoadOK = true;
#endif

	PlayIntroMPEGs();

	GameInit(false);

	frameCount = 0;
	while(frameCount < 100);

	Game_InitialiseOnceAfterRW();

	TheGame();

#if 0	// maybe ifndef FINAL or MASTER?
	Game_ShutDown();
	
	RwEngineStop();
	RwEngineClose();
	RwEngineTerm();
	
#ifdef __MWERKS__
	mwExit(); // metrowerks shutdown
#endif
#endif
	return 0;
}
#endif

// rouz edits

rouz_t rouz={0};

xyz_t CompressedVector_to_xyz(CompressedVector cv)
{
	return xyz(cv.x, cv.y, cv.z);
}

xyz_t CVector_to_xyz(CVector cv)
{
	return xyz(cv.x, cv.y, cv.z);
}

CVector xyz_to_CVector(xyz_t v)
{
	CVector cv;
	cv.x = v.x;
	cv.y = v.y;
	cv.z = v.z;
	return cv;
}

void revc_pos_track()
{
	int i;
	static xyz_t *pos_hist = NULL;
	static col_t *pos_col = NULL;
	static int pos_count=0, pos_as=0, pos_col_as=0;
	CPlayerPed *player = FindPlayerPed(); // rouz edit (Claude)
	static double last_rec_time=NAN, time_thresh = 0.25, map_scale = 0.004*4.;
	col_t col;
	xyz_t pos;

	if (isnan(last_rec_time))
		last_rec_time = get_time_hr() - 1e6;

	// Record position in array
	if (player && get_time_hr() > last_rec_time + time_thresh)
	{
		int skip_add= 0;

		// Only add record if moved more than 50 cm
		if (pos_hist && pos_count > 1)
			if (hypot_xyz(CVector_to_xyz(Position(player)), pos_hist[pos_count-2]) < 0.5)
				skip_add = 1;

		// Allocate position and height colour
		if (skip_add == 0)
		{
			alloc_enough((void **) &pos_hist, pos_count+=1, &pos_as, sizeof(xyz_t), 1.5);
			alloc_enough((void **) &pos_col, pos_count, &pos_col_as, sizeof(col_t), 1.5);
			last_rec_time = get_time_hr();
		}
	}

	if (pos_hist == NULL)
		return;

	// Continuous update position and colour
	if (player && pos_hist)
	{
		pos_hist[pos_count-1] = CVector_to_xyz(Position(player));
		//pos_col[pos_count-1] = get_colour_seq_fullarg(pos_hist[pos_count-1].z*0.1, xyz(0.36, 0.187, 0.13), set_xyz(0.2), 0.3, 0.7);
		pos_col[pos_count-1] = get_colour_seq_linear(pos_hist[pos_count-1].z*0.1, xyz(0.36, 0.187, 0.13), set_xyz(0.2), 0.43, 0.57);
	}

	// Draw lines between positions
	for (i=MAXN(1, pos_count-32000); i < pos_count; i++)
	{
		xy_t p0 = mul_xy(xyz_to_xy(sub_xyz(pos_hist[i-1], pos_hist[pos_count-1])), set_xy(map_scale));
		xy_t p1 = mul_xy(xyz_to_xy(sub_xyz(pos_hist[i], pos_hist[pos_count-1])), set_xy(map_scale));
		draw_line_thin(sc_xy(p0), sc_xy(p1), drawing_thickness, pos_col[i], blend_add, exp((double) 0.001*time_thresh*(i-pos_count)));
	}

	// Unrelated: show objects
	col = make_colour(0.1, 0.2, 0.4, 1.);
	if (Pools_GetObjectPool())
	{
				// Access raw storage through the C store or pool API
		int pool_size = CPool_GetSize(Pools_GetObjectPool());
				for (i=0; i < pool_size; i++)
		{
						// Access raw storage through the C store or pool API
			CObject *obj = ((CObject*)CPool_GetSlot(Pools_GetObjectPool(), i));
						if (obj)
			{
				pos = CVector_to_xyz(Position(obj));
				xy_t p0 = mul_xy(xyz_to_xy(sub_xyz(pos, pos_hist[pos_count-1])), set_xy(map_scale));
				draw_circle(HOLLOWCIRCLE, sc_xy(p0), 2.*map_scale*zc.scrscale, drawing_thickness, col, blend_add, 1.);
			}
		}
	}

	// Unrelated: show peds
	col = make_colour(0.4, 0.2, 0.1, 1.);
	if (Pools_GetPedPool())
	{
				// Access raw storage through the C store or pool API
		int pool_size = CPool_GetSize(Pools_GetPedPool());
				for (i=0; i < pool_size; i++)
		{
						// Access raw storage through the C store or pool API
			CPed *ped = ((CPed*)CPool_GetSlot(Pools_GetPedPool(), i));
						if (ped)
			{
				pos = CVector_to_xyz(Position(ped));
				xy_t p0 = mul_xy(xyz_to_xy(sub_xyz(pos, pos_hist[pos_count-1])), set_xy(map_scale));
				draw_circle(HOLLOWCIRCLE, sc_xy(p0), 0.75*map_scale*zc.scrscale, drawing_thickness, col, blend_add, 1.);
			}
		}
	}

//return;
	// Unrelated: show buildings
	col = make_colour(0.1, 0.1, 0.1, 1.);
	if (Pools_GetBuildingPool())
	{
				// Access raw storage through the C store or pool API
		int pool_size = CPool_GetSize(Pools_GetBuildingPool());
				for (i=0; i < pool_size; i++)
		{
						// Access raw storage through the C store or pool API
			CBuilding *building = ((CBuilding*)CPool_GetSlot(Pools_GetBuildingPool(), i));
						if (building)
			{
				pos = CVector_to_xyz(Position(building));
				CColModel *model = ((CColModel*)ModelRegistry_Collision(ModelRegistry_Get(ENT(building)->m_modelIndex))); // rouz edit (ChatGPT)
				/*if (model)
				{
					if (model->numTriangles > 0 && model->boundingBox.max.z - model->boundingBox.min.z < 1.)
					{
						for (int it=0; it < model->numTriangles; it++)
						{
							triangle_t tr = triangle(
							sc_xy(mul_xy(xyz_to_xy(sub_xyz(add_xyz(pos, CompressedVector_to_xyz(model->vertices[model->triangles[it].a])), pos_hist[pos_count-1])), set_xy(map_scale))),
							sc_xy(mul_xy(xyz_to_xy(sub_xyz(add_xyz(pos, CompressedVector_to_xyz(model->vertices[model->triangles[it].b])), pos_hist[pos_count-1])), set_xy(map_scale))),
							sc_xy(mul_xy(xyz_to_xy(sub_xyz(add_xyz(pos, CompressedVector_to_xyz(model->vertices[model->triangles[it].c])), pos_hist[pos_count-1])), set_xy(map_scale))) );
							draw_triangle_thin(tr, drawing_thickness, col, blend_add, 1.);
						}
					}
					else
					{
						pos = add_xyz(pos, CVector_to_xyz(model->boundingSphere.center));
						xy_t p0 = mul_xy(xyz_to_xy(sub_xyz(pos, pos_hist[pos_count-1])), set_xy(map_scale));
						draw_circle(HOLLOWCIRCLE, sc_xy(p0), model->boundingSphere.radius*0.25*map_scale*zc.scrscale, drawing_thickness, col, blend_add, 1.);
					}
				}*/
			}
		}
	}
}

void rouz_veh_apply_controls_from_window(void *veh_ptr)
{
	CVehicle *veh = (CVehicle *) veh_ptr;

	// Copy values to game
	if (veh && veh==rouz.ctrl_veh && rouz.veh_window_control)
	{
		VEH(veh)->m_fGasPedal = rouz.gas_v;
		VEH(veh)->m_fBrakePedal = rouz.brake_v;
		VEH(veh)->m_fSteerAngle = rouz.steer_v;
		VEH(veh)->bIsHandbrakeOn = rouz.handbrake;
		rouz.pitch = rouz.pitch_v;
		rouz.yaw = rouz.yaw_v;
	}
	else
	{
		rouz.pitch = 0.;
		rouz.yaw = 0.;
	}
}

void veh_control_window()
{
	static double gas_v=NAN, brake_v=NAN, steer_deg_v=NAN, yaw_v=NAN, pitch_v=NAN;
	static int handbrake=0, kb_is_master=0, midi_control=0;
	static double now=NAN, last_time;
	double frame_s;

	static gui_layout_t layout={0};
	const char *layout_src[] = {
		"elem 0", "type none", "label Vehicle control", "pos	0	0", "dim	3;10	3;6", "off	0	1", "",
		"elem 10", "type knob", "label Gas", "knob -1 0 1 tan %.3f", "knob_arg 0.4", "pos	0;3	-0;9", "dim	1", "off	0	1", "",
		"elem 20", "type knob", "label Brake", "knob 0 0 1 tan", "knob_arg 0.4", "link_pos_id 10._b", "pos	0	-0;2", "dim	1", "off	0	1", "",
		"elem 30", "type knob", "label Steer angle", "knob -25 0 25 tan %.1f\302\260", "knob_arg 3", "link_pos_id 10.r_", "pos	0;2	0", "dim	1", "off	0	1", "",
		"elem 40", "type checkbox", "label Handbrake", "link_pos_id 30._b", "pos	0	-0;2", "dim	1	0;3", "off	0	1", "",
		"elem 50", "type checkbox", "label Control veh", "link_pos_id 40._b", "pos	0	-0;1", "dim	1	0;3", "off	0	1", "",
		"elem 60", "type checkbox", "label Keyboard is master", "link_pos_id 50._b", "pos	0	-0;1", "dim	1	0;3", "off	0	1", "",
		"elem 61", "type checkbox", "label MIDI control", "link_pos_id 60._b", "pos	0	-0;1", "dim	1	0;3", "off	0	1", "",
		"elem 70", "type knob", "label Yaw", "knob -1 0 1 tan", "knob_arg 0.4", "link_pos_id 30.r_", "pos	0;2	0", "dim	1", "off	0	1", "",
		"elem 80", "type knob", "label Pitch", "knob -1 0 1 tan %.3f", "knob_arg 0.1", "link_pos_id 70._b", "pos	0	-0;2", "dim	1", "off	0	1", "",
	};

	make_gui_layout(&layout, layout_src, sizeof(layout_src)/sizeof(char *), "Vehicle control");

	// Window
	static flwindow_t window={0};
	flwindow_init_defaults(&window);
	flwindow_init_pinned(&window);
	window.pinned_sm_preset = 5.;
	window.draw_bg_always = 1;
	window.bg_opacity = 0.9;
	draw_dialog_window_fromlayout(&window, cur_wind_on, &cur_parent_area, &layout, 0);

	// Time
	if (isnan(now))
		last_time = get_time_hr() - 1./60.;
	else
		last_time = now;
	now = get_time_hr();
	frame_s = now - last_time;

	// Find vehicle
	CVehicle *veh = FindPlayerVehicle();
	if(veh==NULL && rouz.rc_veh)
		veh = (CVehicle *) rouz.rc_veh;
	rouz.ctrl_veh = veh;

	// Copy values from game
	if (veh)
	{
		rouz.handbrake = VEH(veh)->bIsHandbrakeOn;
	}
	else
	{
		gas_v = NAN;
		brake_v = NAN;
		steer_deg_v = NAN;
		yaw_v = NAN;
		pitch_v = NAN;
		rouz.handbrake = 0;
	}

	if (midi_control)
	{
		if (isnan(rouz.midi_gas_v) == 0)
		{
			rouz.gas_v = gas_v = rouz.midi_gas_v;
			rouz.midi_gas_v = NAN;
		}

		if (isnan(rouz.midi_steer_v) == 0)
		{
			steer_deg_v = rouz.midi_steer_v;
			rouz.steer_v = steer_deg_v * -pi/180.;
			rouz.midi_steer_v = NAN;
		}
	}

	// Controls
	if (ctrl_knob_fromlayout(&gas_v, &layout, 10))		rouz.gas_v = gas_v;
	if (ctrl_knob_fromlayout(&brake_v, &layout, 20))	rouz.brake_v = brake_v;
	if (ctrl_knob_fromlayout(&steer_deg_v, &layout, 30))	rouz.steer_v = steer_deg_v * -pi/180.;
	if (ctrl_knob_fromlayout(&yaw_v, &layout, 70))		rouz.yaw_v = yaw_v;
	if (ctrl_knob_fromlayout(&pitch_v, &layout, 80))	rouz.pitch_v = pitch_v;
	if (ctrl_checkbox_fromlayout(&handbrake, &layout, 40))	rouz.handbrake = handbrake;
	ctrl_checkbox_fromlayout((int *) &rouz.veh_window_control, &layout, 50);
	ctrl_checkbox_fromlayout(&kb_is_master, &layout, 60);
	ctrl_checkbox_fromlayout(&midi_control, &layout, 61);	

	// Mouse wheel gas
	if (mouse.zoom_flag == 0)
	{
		if (gas_v > 0.)
			gas_v = (1. + 0.04 * (double) mouse.b.wheel) * gas_v + (double) mouse.b.wheel * 0.04;
		else
			gas_v = (1. - 0.04 * (double) mouse.b.wheel) * gas_v + (double) mouse.b.wheel * 0.04;
		if (rouz.gas_v * gas_v < 0.)
			gas_v = 0.;
		rouz.gas_v = gas_v;
	}

	// Keyboard controls
	if (cur_textedit==NULL)
	{
		// Brake
		if (mouse.key_state[RL_SCANCODE_S] > 0)
		{
			gas_v = 0.;
			rouz.gas_v = 0.;
			rouz.brake_v = 1.;
		}
		else
			rouz.brake_v = brake_v;

		// Gas
		static double gas_start=0.;
		if (mouse.key_state[RL_SCANCODE_W] > 0)
		{
			if (mouse.key_state[RL_SCANCODE_W]==2)
				gas_start = now;

			if (kb_is_master)
			{
				double delta = short_erf((now-gas_start)/0.6, 2.);	// start going fully after 0.3 sec
				gas_v += delta * frame_s;
			}

			rouz.gas_v = gas_v;
		}

		// Turn
		static double turn_start=0., turn_end=0., last_angle=0.;
		if (mouse.key_state[RL_SCANCODE_A] > 0 || mouse.key_state[RL_SCANCODE_D] > 0)
		{
			if (mouse.key_state[RL_SCANCODE_A]==2 || mouse.key_state[RL_SCANCODE_D]==2)
				turn_start = now;

			int way = (mouse.key_state[RL_SCANCODE_D] > 0) - (mouse.key_state[RL_SCANCODE_A] > 0);
			double delta = (double) way * short_erf((now-turn_start)/0.12, 2.);	// start turning fully after 0.06 sec
			steer_deg_v += delta * frame_s * 40.;
			steer_deg_v = rangelimit(steer_deg_v, -25., 25.);
			rouz.steer_v = steer_deg_v * -pi/180.;

			last_angle = steer_deg_v;
			turn_end = now;
		}
		else if (kb_is_master)
		{
			double angle_mul = 0.5 - 0.5*short_erf((now-turn_end)/0.5-1., 1.);	// angle goes to 0 in 1 sec
			steer_deg_v = last_angle * angle_mul;
			rouz.steer_v = steer_deg_v * -pi/180.;
		}

		// Handbrake
		if (kb_is_master)
			rouz.handbrake = (mouse.key_state[RL_SCANCODE_SPACE] > 0);
	}
}

void camera_pos_window()
{
	static gui_layout_t layout={0};
	const char *layout_src[] = {
		"elem 0", "type none", "label Camera pos", "pos	0	0", "dim	3;10	3;2", "off	0	1", "",
		"elem 10", "type knob", "label X", "knob -8 0 8 tan %.3f", "knob_arg 0.6", "pos	0;3	-0;9", "dim	1", "off	0	1", "",
		"elem 20", "type knob", "label Y", "knob -8 0 8 tan", "knob_arg 0.6", "link_pos_id 10.r_", "pos	0;2	0", "dim	1", "off	0	1", "",
		"elem 30", "type knob", "label Z", "knob -8 0 8 tan", "knob_arg 0.6", "link_pos_id 20.r_", "pos	0;2	0", "dim	1", "off	0	1", "",
		"elem 40", "type knob", "label FOV", "knob 20 85 175 log %.1f\302\260", "link_pos_id 10._b", "pos	0	-0;2", "dim	1", "off	0	1", "",
		"elem 50", "type knob", "label Near Z clip", "knob 0 0.2 2 tan", "knob_arg 0.05", "link_pos_id 40.r_", "pos	0;2	0", "dim	1", "off	0	1", "",
	};

	make_gui_layout(&layout, layout_src, sizeof(layout_src)/sizeof(char *), "Camera pos");

	// Window
	static flwindow_t window={0};
	flwindow_init_defaults(&window);
	flwindow_init_pinned(&window);
	window.pinned_sm_preset = 5.;
	window.draw_bg_always = 1;
	window.bg_opacity = 0.9;
	draw_dialog_window_fromlayout(&window, cur_wind_on, &cur_parent_area, &layout, 0);

	// Controls
	ctrl_knob_fromlayout((double *) &rouz.cam_offset_x, &layout, 10);
	ctrl_knob_fromlayout((double *) &rouz.cam_offset_y, &layout, 20);
	ctrl_knob_fromlayout((double *) &rouz.cam_offset_z, &layout, 30);
	ctrl_knob_fromlayout((double *) &rouz.cam_fov, &layout, 40);
	ctrl_knob_fromlayout((double *) &rouz.cam_near_z, &layout, 50);
}

void flight_thrust_window()
{
	static gui_layout_t layout={0};
	const char *layout_src[] = {
		"elem 0", "type none", "label Flight thrust", "pos	0	0", "dim	3;10	2", "off	0	1", "",
		"elem 10", "type knob", "label Thrust power", "knob -1 0.004 1 tan %.2g", "knob_arg 0.01", "pos	0;3	-0;9", "dim	1", "off	0	1", "",
		"elem 20", "type knob", "label Zero thrust speed", "knob 0 250 4000 tan %.0f", "knob_arg 200", "knob_unit kt", "link_pos_id 10.r_", "pos	0;2	0", "dim	1", "off	0	1", "",
		"elem 30", "type knob", "label Thrust in vacuum", "knob 0 0 1 linear %.2f", "link_pos_id 20.r_", "pos	0;2	0", "dim	1", "off	0	1", "",
	};

	make_gui_layout(&layout, layout_src, sizeof(layout_src)/sizeof(char *), "Flight thrust");

	// Window
	static flwindow_t window={0};
	flwindow_init_defaults(&window);
	window.pinned_sm_preset = 5.;
	window.draw_bg_always = 1;
	window.bg_opacity = 0.9;
	draw_dialog_window_fromlayout(&window, cur_wind_on, &cur_parent_area, &layout, 0);

	// Controls
	ctrl_knob_fromlayout((double *) &rouz.thrust_power, &layout, 10);
	ctrl_knob_fromlayout((double *) &rouz.zero_thrust_speed_kt, &layout, 20);
	ctrl_knob_fromlayout((double *) &rouz.thrust_in_vacuum, &layout, 30);
}

void cheats_window()
{
	static double timescale_v = NAN;

	static gui_layout_t layout={0};
	const char *layout_src[] = {
		"elem 0", "type none", "label Cheats", "pos	0	0", "dim	1;6	1;9", "off	0	1", "",
		"elem 10", "type knob", "label Time scale", "knob 0.01 1 24 tan %.3f", "knob_arg 0.2", "pos	0;3	-0;6", "dim	1", "off	0	1", "",
	};

	make_gui_layout(&layout, layout_src, sizeof(layout_src)/sizeof(char *), "Cheats");

	// Window
	static flwindow_t window={0};
	flwindow_init_defaults(&window);
	flwindow_init_pinned(&window);
	window.pinned_sm_preset = 5.;
	window.draw_bg_always = 1;
	window.bg_opacity = 0.9;
	window.bar_height = 1./4.;
	draw_dialog_window_fromlayout(&window, cur_wind_on, &cur_parent_area, &layout, 0);

	// Controls
	ctrl_knob_fromlayout((double *) &timescale_v, &layout, 10);
	Timer_SetTimeScale(timescale_v);
}

double rlip_altitude, cur_altitude;
rlip_t altitude_prog0={0}, altitude_prog1={0};

double atmosphere_eval_altitude(rlip_t *prog, double altitude)
{
	if (prog->valid_prog != 1)
		return NAN;

	rlip_altitude = altitude;
	volatile int exec_on = 1;
	prog->exec_on = &exec_on;

	rlip_execute_opcode(prog);
	return prog->return_value[0];
}

/*
Default: exp(-max(0, z-26) / 1200)
Realistic: exp(-z / 10400)
Layered: exp(-z / 4000) * (0.5+0.5*erf(2+cos(z*2*pi / 120)*3.2))
*/

void atmosphere_window()
{
	static rlip_inputs_t inputs[] = { RLIP_FUNC, {"z", &rlip_altitude, "pd"} };

	static int init = 1;
	static gui_layout_t layout={0};
	const char *layout_src[] = {
		"elem 0", "type none", "label Atmosphere", "pos	0	0", "dim	8	3;6", "off	0	1", "",
		"elem 10", "type rect", "link_pos_id 0.rt", "pos	-0;6	-0;9", "dim	1;7	2;6", "off	1", "",
		"elem 20", "type textedit", "pos	0;6	-1;2", "dim	4;11	1", "off	0	1", "",
		"elem 21", "type label", "label Air density ratio formula (z is altitude in metres)", "link_pos_id 20", "pos	0;1	0;1", "dim	4;9	0;4", "off	0", "",
		"elem 30", "type button", "label Apply formula", "link_pos_id 20.rb", "pos	-0;1	-0;2", "dim	2	0;8", "off	1", "",		
	};

	make_gui_layout(&layout, layout_src, sizeof(layout_src)/sizeof(char *), "Atmosphere");

	// Window
	static flwindow_t window={0};
	flwindow_init_defaults(&window);
	//flwindow_init_pinned(&window);
	window.pinned_sm_preset = 5.;
	window.draw_bg_always = 1;
	window.bg_opacity = 0.9;
	draw_dialog_window_fromlayout(&window, cur_wind_on, &cur_parent_area, &layout, 0);

	// Controls
	// Formula input and compilation
	if (init)
		print_to_layout_textedit(&layout, 20, 1, "exp(-max(0, z-26) / 1200)");
	if (ctrl_textedit_fromlayout(&layout, 20) || init)
	{
		free_rlip(&altitude_prog0);
		char *expr = get_textedit_string_fromlayout(&layout, 20);
		altitude_prog0 = rlip_expression_compile(expr, inputs, sizeof(inputs)/sizeof(*inputs), 0, NULL);
	}

	draw_label_fromlayout(&layout, 21, ALIG_LEFT | MONODIGITS);

	// Formula applying
	if (isfinite(atmosphere_eval_altitude(&altitude_prog0, 30.)))
	{
		if (ctrl_button_fromlayout(&layout, 30) || init)
		{
			free_rlip(&altitude_prog1);
			char *expr = get_textedit_string_fromlayout(&layout, 20);
			altitude_prog1 = rlip_expression_compile(expr, inputs, sizeof(inputs)/sizeof(*inputs), 0, NULL);
		}
	}

	// Graph
	rect_t graph_area = gui_layout_elem_comp_area_os(&layout, 10, XY0);
	xy_t p[4];
	rlip_t *prog = &altitude_prog0;
	if (prog->valid_prog != 1)
		prog = &altitude_prog1;
	double alt_step = 6., alt_thickness = 5.;
	double alt_round = nearbyint(cur_altitude / alt_step) * alt_step;
	int alt_bar_count = 12;
	double alt_centre = cur_altitude;
	for (int i=-alt_bar_count; i <= alt_bar_count; i++)
	{
		double h0, h1, alt, alt0, alt1;
		alt = alt_round + alt_step * (double) i;
		alt0 = alt - 0.5*alt_thickness;
		alt1 = alt + 0.5*alt_thickness;

		h0 = (alt0 - cur_altitude) * 0.5*get_rect_dim(graph_area).y / (alt_step*alt_bar_count) + get_rect_centre(graph_area).y;
		h1 = (alt1 - cur_altitude) * 0.5*get_rect_dim(graph_area).y / (alt_step*alt_bar_count) + get_rect_centre(graph_area).y;
		h0 = MAXN(h0, graph_area.p0.y);
		h1 = MINN(h1, graph_area.p1.y);

		p[0] = xy(graph_area.p1.x, h1);
		p[1] = xy(graph_area.p1.x, h0);
		p[2] = xy(mix(graph_area.p1.x, graph_area.p0.x, atmosphere_eval_altitude(prog, alt0)), h0);
		p[3] = xy(mix(graph_area.p1.x, graph_area.p0.x, atmosphere_eval_altitude(prog, alt1)), h1);
		draw_polygon_wc(p, 4, drawing_thickness, make_grey(0.4), blend_add, 1.);
	}
	draw_line_thin(sc_xy(get_rect_coord(graph_area, xy(0., 0.5))), sc_xy(get_rect_coord(graph_area, xy(1., 0.5))), drawing_thickness, make_grey(0.5), blend_add, 1.);

	init = 0;
}

#ifdef REVC_SOFTWARE_POLYGONS
void renderer_controls_window()
{
	// Build two columns of independent stages and a shared texture sampler
	static gui_layout_t layout={0};
	const char *layout_src[] = {
		"elem 0", "type none", "label Software renderer", "pos 0 0", "dim 8;5 5;2", "off 0 1", "",
		"elem 10", "type checkbox", "label Sky", "pos 0;3 -0;7", "dim 3;8 0;3", "off 0 1", "",
		"elem 20", "type checkbox", "label All 3D geometry", "link_pos_id 10._b", "pos 0 -0;1", "dim 3;8 0;3", "off 0 1", "", // rouz edit (ChatGPT)
		"elem 30", "type checkbox", "label Pedestrians", "link_pos_id 20._b", "pos 0 -0;1", "dim 3;8 0;3", "off 0 1", "",
		"elem 40", "type checkbox", "label Vehicles", "link_pos_id 30._b", "pos 0 -0;1", "dim 3;8 0;3", "off 0 1", "",
		"elem 50", "type checkbox", "label Water", "link_pos_id 40._b", "pos 0 -0;1", "dim 3;8 0;3", "off 0 1", "",
		"elem 60", "type checkbox", "label World effects", "link_pos_id 50._b", "pos 0 -0;1", "dim 3;8 0;3", "off 0 1", "",
		"elem 70", "type checkbox", "label HUD / overlay", "link_pos_id 60._b", "pos 0 -0;1", "dim 3;8 0;3", "off 0 1", "",
		"elem 80", "type checkbox", "label Sort transparent triangles", "pos 4;3 -0;7", "dim 3;9 0;3", "off 0 1", "",
		"elem 90", "type checkbox", "label Dynamic lights", "link_pos_id 80._b", "pos 0 -0;1", "dim 3;9 0;3", "off 0 1", "",
		"elem 100", "type checkbox", "label Extra material passes", "link_pos_id 90._b", "pos 0 -0;1", "dim 3;9 0;3", "off 0 1", "",
		"elem 110", "type checkbox", "label Fog", "link_pos_id 100._b", "pos 0 -0;1", "dim 3;9 0;3", "off 0 1", "",
		"elem 120", "type checkbox", "label Colour filter", "link_pos_id 110._b", "pos 0 -0;1", "dim 3;9 0;3", "off 0 1", "",
		"elem 130", "type checkbox", "label Camera post effects", "link_pos_id 120._b", "pos 0 -0;1", "dim 3;9 0;3", "off 0 1", "",
		"elem 140", "type checkbox", "label Fast preset", "link_pos_id 130._b", "pos 0 -0;1", "dim 3;9 0;3", "off 0 1", "",
		"elem 150", "type label", "label Texture sampling", "pos 0;3 -4;0", "dim 3;8 0;3", "off 0 1", "",
		"elem 160", "type selmenu", "link_pos_id 150._b", "pos 0 -0;1", "dim 3;8 0;4", "off 0 1", "",
		"elem 170", "type label", "label FPS: --", "label_alloc 32", "pos 4;3 -4;0", "dim 3;9 0;4", "off 0 1", "", // rouz edit (ChatGPT)
	};
	make_gui_layout(&layout, layout_src, sizeof(layout_src)/sizeof(char *), "Software renderer");
	static flwindow_t window={0};
	flwindow_init_defaults(&window);
	flwindow_init_pinned(&window);
	window.pinned_sm_preset = 5.;
	window.draw_bg_always = 1;
	window.bg_opacity = 0.9;
	draw_dialog_window_fromlayout(&window, cur_wind_on, &cur_parent_area, &layout, 0);

	// Send manual checkbox changes to the game thread and clear the preset indicator
	static int sky=1, geometry=1, peds=1, vehicles=1, water=1, effects=1, hud=1;
	static int sortTransparent=1, dynamicLights=1, advancedMaterials=1, fog=1, colourFilter=1, postEffects=1, fast=0;
	int changed=0;
	if(ctrl_checkbox_fromlayout(&sky, &layout, 10)){ SoftwarePolygons_Set(SOFTPOLY_renderSkyStage, sky); changed=1; }
	if(ctrl_checkbox_fromlayout(&geometry, &layout, 20)){ SoftwarePolygons_Set(SOFTPOLY_renderGeometryStage, geometry); changed=1; }
	if(ctrl_checkbox_fromlayout(&peds, &layout, 30)){ SoftwarePolygons_Set(SOFTPOLY_renderPedsStage, peds); changed=1; }
	if(ctrl_checkbox_fromlayout(&vehicles, &layout, 40)){ SoftwarePolygons_Set(SOFTPOLY_renderVehiclesStage, vehicles); changed=1; }
	if(ctrl_checkbox_fromlayout(&water, &layout, 50)){ SoftwarePolygons_Set(SOFTPOLY_renderWaterStage, water); changed=1; }
	if(ctrl_checkbox_fromlayout(&effects, &layout, 60)){ SoftwarePolygons_Set(SOFTPOLY_renderWorldEffectsStage, effects); changed=1; }
	if(ctrl_checkbox_fromlayout(&hud, &layout, 70)){ SoftwarePolygons_Set(SOFTPOLY_renderHudStage, hud); changed=1; }
	if(ctrl_checkbox_fromlayout(&sortTransparent, &layout, 80)){ SoftwarePolygons_Set(SOFTPOLY_deferTransparentStage, sortTransparent); changed=1; }
	if(ctrl_checkbox_fromlayout(&dynamicLights, &layout, 90)){ SoftwarePolygons_Set(SOFTPOLY_renderDynamicLightsStage, dynamicLights); changed=1; }
	if(ctrl_checkbox_fromlayout(&advancedMaterials, &layout, 100)){ SoftwarePolygons_Set(SOFTPOLY_renderAdvancedMaterialsStage, advancedMaterials); changed=1; }
	if(ctrl_checkbox_fromlayout(&fog, &layout, 110)){ SoftwarePolygons_Set(SOFTPOLY_renderFogStage, fog); changed=1; }
	if(ctrl_checkbox_fromlayout(&colourFilter, &layout, 120)){ SoftwarePolygons_Set(SOFTPOLY_renderColourFilterStage, colourFilter); changed=1; }
	if(ctrl_checkbox_fromlayout(&postEffects, &layout, 130)){ SoftwarePolygons_Set(SOFTPOLY_renderPostEffectsStage, postEffects); changed=1; }
	if(changed)
		fast=0;

	// Keep the selection menu synchronized with preset changes
	static const char *samplingModes[] = { "Nearest", "Bilinear", "RenderWare", "Nearest + mipmaps", "Solid grey" };
	gui_layout_selmenu_set_count((int)(sizeof(samplingModes)/sizeof(samplingModes[0])), &layout, 160);
	static int samplingInitialized=0;
	if(!samplingInitialized){
		gui_layout_selmenu_set_entry_id(SoftwarePolygons_Get(SOFTPOLY_materialTextureSamplingMode), &layout, 160);
		samplingInitialized=1;
	}

	// Select either a lightweight scene or all available software stages
	if(ctrl_checkbox_fromlayout(&fast, &layout, 140)){
		sky=geometry=peds=vehicles=1;
		water=effects=hud=sortTransparent=dynamicLights=advancedMaterials=fog=colourFilter=postEffects=fast ? 0 : 1;
		SoftwarePolygons_Set(SOFTPOLY_renderSkyStage, sky);
		SoftwarePolygons_Set(SOFTPOLY_renderGeometryStage, geometry);
		SoftwarePolygons_Set(SOFTPOLY_renderPedsStage, peds);
		SoftwarePolygons_Set(SOFTPOLY_renderVehiclesStage, vehicles);
		SoftwarePolygons_Set(SOFTPOLY_renderWaterStage, water);
		SoftwarePolygons_Set(SOFTPOLY_renderWorldEffectsStage, effects);
		SoftwarePolygons_Set(SOFTPOLY_renderHudStage, hud);
		SoftwarePolygons_Set(SOFTPOLY_deferTransparentStage, sortTransparent);
		SoftwarePolygons_Set(SOFTPOLY_renderDynamicLightsStage, dynamicLights);
		SoftwarePolygons_Set(SOFTPOLY_renderAdvancedMaterialsStage, advancedMaterials);
		SoftwarePolygons_Set(SOFTPOLY_renderFogStage, fog);
		SoftwarePolygons_Set(SOFTPOLY_renderColourFilterStage, colourFilter);
		SoftwarePolygons_Set(SOFTPOLY_renderPostEffectsStage, postEffects);
		const int mode=fast ? SOFTPOLY_TEXTURE_SAMPLING_NEAREST : SOFTPOLY_TEXTURE_SAMPLING_NEAREST_MIP;
		gui_layout_selmenu_set_entry_id(mode, &layout, 160);
		SoftwarePolygons_Set(SOFTPOLY_materialTextureSamplingMode, mode);
		SoftwarePolygons_Set(SOFTPOLY_worldEffectTextureSamplingMode, mode);
	}
	draw_label_fromlayout(&layout, 150, ALIG_LEFT);
	if(ctrl_selmenu_fromlayout(&layout, 160)){
		const int mode=get_selmenu_selid_fromlayout(&layout, 160);
		SoftwarePolygons_Set(SOFTPOLY_materialTextureSamplingMode, mode);
		SoftwarePolygons_Set(SOFTPOLY_worldEffectTextureSamplingMode, mode);
		fast=0;
	}
	for(int mode=0; mode<(int)(sizeof(samplingModes)/sizeof(samplingModes[0])); mode++)
		draw_selmenu_entry_fromlayout(mode, samplingModes[mode], &layout, 160);

	// Sample completed game frames every quarter second and smooth with a time-based exponential average
		static double lastFpsTime=0.0, smoothedFps=0.0;
	static unsigned long long lastFpsFrames=0;
	static int fpsInitialized=0;
	const double now=get_time_hr();
	const unsigned long long completedFrames=softwareDisplayedFrames;
	if(!fpsInitialized){
		lastFpsTime=now;
		lastFpsFrames=completedFrames;
		fpsInitialized=1;
	}else if(now-lastFpsTime >= 0.25){
		const double elapsed=now-lastFpsTime;
		const double measuredFps=(double)(completedFrames-lastFpsFrames)/elapsed;
		// Start from the first complete sample, then apply an 0.8-second smoothing interval
				if(fpsInitialized == 1){
			smoothedFps=measuredFps;
			fpsInitialized=2;
		}else{
			const double weight=1.0-exp(-elapsed/0.8);
			smoothedFps += weight*(measuredFps-smoothedFps);
		}
				char fpsLabel[32];
		snprintf(fpsLabel, sizeof(fpsLabel), "FPS: %.1f", smoothedFps);
		gui_set_control_label(fpsLabel, &layout, 170);
		lastFpsTime=now;
		lastFpsFrames=completedFrames;
	}
	draw_label_fromlayout(&layout, 170, ALIG_LEFT | MONODIGITS);
	}
#endif

void revc_main()
{
	static int init = 1, veh_control_detach=0, cam_pos_detach=0, cheats_detach=0, atmosphere_detach=0, thrust_detach=0;
	// Keep the renderer panel's detach state across auxiliary window frames
	#ifdef REVC_SOFTWARE_POLYGONS
	static int renderer_detach=0;
#endif
	
	if (init)
	{
		init = 0;

		int display_id = MINN(1, sdl_get_display_count()-1);
		sdl_set_window_rect((SDL_Window *) fb->window, make_recti_off(sdl_get_display_usable_rect(display_id).p1, xyi(864, 486), xyi(1, 1)));
	}

	revc_pos_track();
	window_register(1, veh_control_window, NULL, make_rect_off(xy(-16., 9.), xy(8., 8.), xy(0., 1.)), &veh_control_detach, 0);
	window_register(1, camera_pos_window, NULL, make_rect_off(xy(-8., 9.), xy(8., 8.), xy(0., 1.)), &cam_pos_detach, 0);
	window_register(1, cheats_window, NULL, make_rect_off(xy(-16., -9.), xy(5., 5.), xy(0., 0.)), &cheats_detach, 0);
	window_register(1, atmosphere_window, NULL, make_rect_off(xy(0., 200.), xy(150., 100.), xy(0.5, 0.5)), &atmosphere_detach, 0);
	window_register(1, flight_thrust_window, NULL, make_rect_off(xy(0., 160.), xy(60., 40.), xy(0.5, 0.5)), &thrust_detach, 0);
	// Register the software renderer options alongside the other auxiliary windows
	#ifdef REVC_SOFTWARE_POLYGONS
	window_register(1, renderer_controls_window, NULL, make_rect_off(xy(9., -9.), xy(7., 7.), xy(1., 0.)), &renderer_detach, 0);
#endif
		sleep_hr(1./100.);
}

int sdl_main_loop_thread(void *ptr)
{
	sdl_main_param_t param={0};
	param.window_name = "Michel's reVC epic hack window";
	param.func = revc_main;
	param.use_drawq = 1;
	param.maximise_window = 0;
	param.gui_toolbar = 1;
	rl_sdl_standard_main_loop(param);
	return 0;
}

void midiin_callback(HMIDIIN hMidiIn, UINT wMsg, DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2)
{
	uint8_t *data = (uint8_t *) &dwParam1;

	fprintf_rl(stdout, "midiin_callback(): wMsg %x. Status: %x, data: %x %x\n", wMsg, data[0], data[1], data[2]);

	if (wMsg == MIM_DATA)
	{
		// Mod wheel => gas_v
		if (data[0] == 0xb0 && data[1] == 1)
			rouz.midi_gas_v = sq((double) data[2] / 127.);

		// Pitch wheel => steer_v
		if (data[0] == 0xe0)
			rouz.midi_steer_v = mix(-25., 25., (double) ((data[2]<<7) | data[1]) / 16383.);

		// Pads
		if (data[0] >= 0x89 && data[0] <= 0xa9 && (data[0] & 0xf) == 0x9)
		{
			// Pads 6/7 => steer_v
			if (data[1] == 0x29)
				rouz.midi_steer_v = mix(0, -25., (double) data[2] / 127.);

			if (data[1] == 0x2a)
				rouz.midi_steer_v = mix(0., 25., (double) data[2] / 127.);

			// Pads 5/1 => gas_v
			if (data[1] == 0x24)
				rouz.midi_gas_v = mix(0., -1., (double) data[2] / 127.);

			if (data[1] == 0x28)
				rouz.midi_gas_v = mix(0., 1., (double) data[2] / 127.);
		}

		// Knobs
		if (data[0] == 0xb0)
		{
			double v = (double) data[2];
			if (data[2] >= 0x40)
				v -= 128.;

			switch (data[1])
			{
					case 0x3:	rouz.cam_offset_x += v * 0.01;
				break;	case 0x9:	rouz.cam_offset_y += v * 0.01;
				break;	case 0xe:	rouz.cam_offset_z += v * 0.01;
				break;	case 0x10:	rouz.cam_fov += v * 0.5;
				break;	case 0x11:	rouz.cam_near_z *= 1. + v * 0.01;
				break;	case 0x14:	rouz.midi_steer_v = rouz.steer_v*180./-pi + v * 0.5;
			}
		}
	}
}

void rouz_init()
{
	rouz.window_focus = 1;			// don't change, inits the window focus flag
	rouz.fov_mul = 0.75f;			// FOV multiplier
	rouz.no_unstreaming = 1;		// don't unload buildings
	rouz.ped_cam_change = 1;		// can change camera distance on foot
	rouz.unlock_traffic_gen = 0;		// spawn about as many vehicles as possible
	rouz.ghost_town = 0;			// stop traffic spawning
	rouz.screwy_gravity = 0;		// gravity cheats, makes more entities be affected by gravity
	rouz.realistic_physics = 0;		// rouz edit (Claude): real gravity, tyre grip and air drag, toggled with G39
	Physical_fGravity = GTA_GRAVITY;	// rouz edit (Claude)
	rouz.ped_mul = 1.f;			// ped spawning limit multiplier
	rouz.glue_on_vehs = 1;			// prevents sliding when standing on moving vehicle
	rouz.car_no_cam_move_by_keyboard = 1;	// prevents camera from moving with GetCarGunLeftRight/GetCarGunUpDown
	rouz.bike_midair_lean_mul = 0.05f;	// multiplies bike midair pitch up/down speed when flying
	rouz.clean_bike_backflips = 0;		// allows backflipping in midair without upright stabilisation
	rouz.cant_fall_off_bike = 0;		// prevents falling off of bike
	rouz.drown_mul = 0.f;			// prevent drowing damage
	rouz.sa_swimming = 1;			// rouz edit (Claude): swim like in San Andreas instead of drowning
	rouz.sa_skydiving = 1;			// rouz edit (Claude): free fall like in San Andreas when dropping from high up
	rouz.lod_dist_scale = 1.f;		// scale object render distances
	rouz.car_first_person = 1;		// nicer first person car camera
	rouz.thrust_power = 0.004;		// thrust power
	rouz.zero_thrust_speed_kt = 250.;	// speed in knots at which zero thrust is produced
	rouz.thrust_in_vacuum = 0.;		// ratio of thrust in vacuum
	rouz.ped_jump_vert = 1.25f;
	rouz.ped_jump_fwd = 1.25f;

	rouz.cam_fov = NAN;
	rouz.cam_near_z = NAN;

	// SDL main loop in its own thread
	rl_thread_create_detached(sdl_main_loop_thread, NULL);

	// Start MIDI input callback
	static midiin_dev_t dev={0};
	init_midi_input_device(0, &dev, NULL, midiin_callback, NULL);
}

void move_entity(CEntity *p, xyz_t new_offset, int moves)
{
	xyz_t v;

	if (p)
	{
		//+ rouz edit (Claude)
		CPlaceableData *pl = Entity_GetPlaceable(p);
		xyz_t *orig_pos = (xyz_t *) &pl->orig_pos;

		// Remember the position before any world offset was applied
		if (pl->orig_pos_set == 0)
		{
			*orig_pos = sub_xyz(CVector_to_xyz(Position(p)), rouz.world_offset);
			pl->orig_pos_set = 1;
		}

		if (moves == 0)
			v = add_xyz(*orig_pos, new_offset);
		else
			v = add_xyz(CVector_to_xyz(Position(p)), sub_xyz(new_offset, rouz.world_offset));

		MAT(p)->px = v.x;
		MAT(p)->py = v.y;
		MAT(p)->pz = v.z;

		Matrix_UpdateRW(MAT(p));
		Entity_UpdateRwFrame(p);
		//- rouz edit (Claude)
	}
}

void move_everything(xyz_t new_offset)
{
	int i;
	//if (((CEntity *) p)->m_modelIndex == 2424)

	if (Pools_GetBuildingPool())
				// Access raw storage through the C store or pool API
		for (i=0; i < CPool_GetSize(Pools_GetBuildingPool()); i++)
			// Access raw storage through the C store or pool API
			move_entity(((CEntity*)CPool_GetSlot(Pools_GetBuildingPool(), i)), new_offset, 0);
		
	if (Pools_GetObjectPool())
				// Access raw storage through the C store or pool API
		for (i=0; i < CPool_GetSize(Pools_GetObjectPool()); i++)
			// Access raw storage through the C store or pool API
			move_entity(((CEntity*)CPool_GetSlot(Pools_GetObjectPool(), i)), new_offset, 0);
		
	if (Pools_GetTreadablePool())
				// Access raw storage through the C store or pool API
		for (i=0; i < CPool_GetSize(Pools_GetTreadablePool()); i++)
			// Access raw storage through the C store or pool API
			move_entity(((CEntity*)CPool_GetSlot(Pools_GetTreadablePool(), i)), new_offset, 0);
		
	if (Pools_GetDummyPool())
				// Access raw storage through the C store or pool API
		for (i=0; i < CPool_GetSize(Pools_GetDummyPool()); i++)
			// Access raw storage through the C store or pool API
			move_entity(((CEntity*)CPool_GetSlot(Pools_GetDummyPool(), i)), new_offset, 0);
		
	if (Pools_GetPedPool())
				// Access raw storage through the C store or pool API
		for (i=0; i < CPool_GetSize(Pools_GetPedPool()); i++)
			// Access raw storage through the C store or pool API
			move_entity(((CEntity*)CPool_GetSlot(Pools_GetPedPool(), i)), new_offset, 1);
		
	if (Pools_GetVehiclePool())
				// Access raw storage through the C store or pool API
		for (i=0; i < CPool_GetSize(Pools_GetVehiclePool()); i++)
			// Access raw storage through the C store or pool API
			move_entity(((CEntity*)CPool_GetSlot(Pools_GetVehiclePool(), i)), new_offset, 1);
		
	rouz.world_offset = new_offset;
}

void rouz_update()
{
	int i;

	if (rouz.remote_bomb==2)
	{
		DMAudio_PlayFrontEndSound(SOUND_WEAPON_SNIPER_SHOT_NO_ZOOM, 1.f);
		rouz.remote_bomb = 1;
	}

	if (rouz.remote_control==2)
	{
		DMAudio_PlayFrontEndSound(SOUND_WEAPON_ROCKET_SHOT_NO_ZOOM, 1.f);
		rouz.remote_control = 1;
	}

	if (rouz.screwy_gravity || rouz.status_physics)
	{
				// Access raw storage through the C store or pool API
		int veh_count = CPool_GetSize(Pools_GetVehiclePool());
		
		for (i = 0; i < veh_count; i++)
		{
						// Access raw storage through the C store or pool API
			CVehicle *veh = ((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i));
						if (veh)
				if (ENT(veh)->m_status == STATUS_SIMPLE)
					ENT(veh)->m_status = STATUS_PHYSICS; // rouz edit (Claude)
		}

				// Access raw storage through the C store or pool API
		int ped_count = CPool_GetSize(Pools_GetPedPool());
				for (i = 0; i < ped_count; i++)
		{
						// Access raw storage through the C store or pool API
			CPed *ped = ((CPed*)CPool_GetSlot(Pools_GetPedPool(), i));
						if (ped)
			{
				ENT(ped)->bPedPhysics = 1;
				//if (ped->GetStatus() == STATUS_SIMPLE)
					ENT(ped)->m_status = STATUS_PHYSICS; // rouz edit (Claude)
			}
		}
	}

	// Count driver peds
	rouz.driver_ped_count = 0;
		// Access raw storage through the C store or pool API
	int ped_count = CPool_GetSize(Pools_GetPedPool());
		for (i=0; i < ped_count; i++)
	{
				// Access raw storage through the C store or pool API
		CPed *ped = ((CPed*)CPool_GetSlot(Pools_GetPedPool(), i));
				if (ped)
			if (PED(ped)->bInVehicle && PED(ped)->m_pMyVehicle && !PED(ped)->bCarPassenger && (void *) ped != (void *) FindPlayerPed()) // rouz edit (Claude)
				rouz.driver_ped_count++;
	}

	// Count "locked" vehs (vehs that won't despawn)
	/*rouz.veh_locked_count = 0;
	if (Pools_GetVehiclePool())
				// Access raw storage through the C store or pool API
		for (i=0; i < CPool_GetSize(Pools_GetVehiclePool()); i++)
			// Access raw storage through the C store or pool API
			if (((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i)))
				// Access raw storage through the C store or pool API
				if (((CVehicle*)CPool_GetSlot(Pools_GetVehiclePool(), i))->bIsLocked)
							rouz.veh_locked_count++;*/

	// Move everything
	/*static double last_time=0.;
	if (get_time_hr() >= last_time + 10.)
	{
		last_time = get_time_hr();
		move_everything(add_xyz(rouz.world_offset, xyz(5., 0., 0.)));
		//move_everything(xyz(0., 0., 5.*sin(last_time*0.5)));
	}*/
}

float get_airflow_angle_of_attack(void *p_ptr, void *normal_vec_ptr)
{
	CVector normal_vec = *(CVector *) normal_vec_ptr;

	return General_AcosClamped(VDot(MOVESPEED(p_ptr), normal_vec) / (VMag(MOVESPEED(p_ptr)) * VMag(normal_vec))) - 0.5f*PI; // rouz edit (Claude)
}

float get_horizon_angle_of_attack(void *p_ptr)
{
	return 0.5f*PI - General_AcosClamped(VDot(V3(0.f, 0.f, 1.f), Forward(p_ptr))); // rouz edit (Claude)
}

void command_warp_player_from_car_to_coord(CPlayerPed *ped, CVector pos, CVector speed) // rouz edit (Claude): called from Pad.c
{
	int was_in_veh = PED(ped)->bInVehicle;
	CVehicle *veh = PED(ped)->m_pMyVehicle;

	// adapted from control/Script.cpp
	if (PED(ped)->bInVehicle)
	{
		if (VEH(veh)->bIsBus)
			PED(ped)->bRenderPedInCar = true;
		if (VEH(veh)->pDriver == (CPed *) ped){
			Vehicle_RemoveDriver(veh);
			ENT(veh)->m_status = STATUS_ABANDONED;
			VEH(veh)->bEngineOn = false;
			VEH(veh)->AutoPilot.m_nCruiseSpeed = 0;
		}else{
			Vehicle_RemovePassenger(veh, (CPed *) ped);
		}
	}
	Ped_RemoveInCarAnims((CPed *) ped);
	PED(ped)->bInVehicle = false;
	PED(ped)->m_pMyVehicle = nil;
	Ped_SetPedState((CEntity *) ped, PED_IDLE);
	PED(ped)->m_nLastPedState = PED_NONE;
	ENT(ped)->bUsesCollision = true;
	Ped_ReplaceWeaponWhenExitingVehicle((CPed *) ped);
	PED(ped)->m_pVehicleAnim = nil;
	Ped_SetMoveState((CEntity *) ped, PEDMOVE_NONE);
	// Use the complete C animation manager at the original call boundary
	AnimManager_BlendAnimation((RpClump *) ENT(ped)->m_rwObject, PED(ped)->m_animGroup, ANIM_STD_IDLE, 1000.0f);
	//ped->RestartNonPartialAnims();
	pos.z += Entity_GetDistanceFromCentreOfMassToBaseOfModel(ENT(ped));

	// Necessary to make speed modifiable
	if (was_in_veh == 0)
	{
		PED(ped)->bIsStanding = false;
		PED(ped)->bWasStanding = false;
		PED(ped)->bIsInTheAir = true;
	}

	Entity_Teleport((CEntity *) ped, &pos);
	MOVESPEED(ped) = speed;
	PHYS(ped)->bIsFrozen = 0;
	Physical_ApplyMoveSpeed(Entity_GetPlaceable((CEntity *) ped), PHYS(ped), *Timer_GetTimeStep());
	TheScripts_ClearSpaceForMissionEntityP(&pos, (CEntity *) ped);
}

void update_kb_flag(int *state, int input)
{
	if (input)
		*state = 1 + (*state <= 0);
	else
		*state = -1 - (*state > 0);
}

//+ rouz edit (Claude)
static bool VehIsCar(void *p) { return VEH(p)->m_vehType == VEHICLE_TYPE_CAR; }
static bool VehIsBoat(void *p) { return VEH(p)->m_vehType == VEHICLE_TYPE_BOAT; }
static bool VehIsBike(void *p) { return VEH(p)->m_vehType == VEHICLE_TYPE_BIKE; }

#define BUILDING_ATTRACTOR V3(-764.f, 360.f, 120.f)		//attractor(117.f, -352.f, 80.f);
#define BUILDING_ATTRACTOR_MASS (5.9736e24f * 6.67428e-11f * 1e-9f)

// Acceleration per step squared that gravity gives an entity at a position, the gravity cheats replace the regular gravity
void rouz_gravity_at(void *ptr, const void *pos_ptr, void *acc_ptr)
{
	void *p = ptr;
	CVector pos = *(const CVector*)pos_ptr, total = V3(0.f, 0.f, 0.f);

	// Regular GTA gravity
	if (rouz.screwy_gravity == 0)
	{
		*(CVector*)acc_ptr = V3(0.f, 0.f, -GRAVITY);
		return;
	}

	// Building attraction
	if (rouz.screwy_gravity & 1)
	{
		CVector acc, attractor = BUILDING_ATTRACTOR;
		float dbb2, dbb, fmag, mass = BUILDING_ATTRACTOR_MASS;

		dbb2 = VMagSqr(VSub(attractor, pos));
		dbb = sqrtf(dbb2);
		fmag = mass / dbb2;
		fmag = Min(fmag, 9.8f * 1.f);
		acc = VScale(VSub(attractor, pos), fmag / dbb);
		acc = VScale(acc, GRAVITY / 9.8);					// Newtons to retarded GTA units
		total = VAdd(total, acc);
	}

	// Vehicle antigravity, pushing everything but the player's vehicle away from it
	if (rouz.screwy_gravity & 2)
	{
		CVector acc, attractor;
		float dbb2, dbb, fmag, mass = 5.9736e24f * 6.67428e-11f * -2e-11f;

		CVehicle *player_veh = FindPlayerVehicle();
		if (player_veh && p != player_veh)
		{
			attractor = Position(player_veh);
			dbb2 = VMagSqr(VSub(attractor, pos));
			dbb = sqrtf(dbb2);
			fmag = mass / dbb2;
			acc = VScale(VSub(attractor, pos), fmag / dbb);
			acc = VScale(acc, GRAVITY / 9.8);					// Newtons to retarded GTA units
			total = VAdd(total, acc);
		}

		total.z -= GRAVITY;		// add regular GTA gravity
	}

	// Falling upwards attraction
	if (rouz.screwy_gravity & 4)
	{
		CVector acc, attractor = V3(0.f, 0.f, -6374121.f);	// Earth depth at Miami sea level
		float dbb2, dbb, fmag, mass = 5.9736e24f * 6.67428e-11f * 0.7f;

		dbb2 = VMagSqr(VSub(attractor, pos));
		dbb = sqrtf(dbb2);
		fmag = mass / dbb2;
		acc = VScale(VSub(attractor, pos), fmag / dbb);
		acc = VScale(acc, GRAVITY / 9.8);						// Newtons to retarded GTA units
		total = VAdd(total, acc);
	}

	*(CVector*)acc_ptr = total;
}
//- rouz edit (Claude)

int rouz_acceleration_cheats(void *ptr)
{
	void *p = ptr; // rouz edit (Claude)
	static int print_counter = 0;

	// Flight
	if (rouz.flight && (p == FindPlayerVehicle() || p == rouz.rc_veh))
	{
		float air_density, ias, tas;
		//#define REALISTIC_AIR
		#ifdef REALISTIC_AIR
		float air_density_denominator = 10400.f;
		float lift_mul[4] = {0.006f, 0.0036f, 0.001f, 0.00001f};
		#else
		float air_density_denominator = 1200.f;
		float lift_mul[4] = {0.06f, 0.015f, 0.0002f, 0.01f};
		#endif

		//air_density = expf(-Max(0.f, Position(p).z-26.f) / 1200.f);	// a denominator of 10400.f is realistic, but lower is better (1200.f), 20.f is funny
		cur_altitude = Position(p).z;
		air_density = atmosphere_eval_altitude(&altitude_prog1, Position(p).z);

		tas = VMag(MOVESPEED(p)); // rouz edit (Claude)
		ias = tas * air_density;
		float alt_100kt = Position(p).z + (sqf(tas * 50.f) - sqf(51.44444444444444f)) * (1.f/(1.85f*2.f*9.81f));
		if (print_counter==0)
			debug("IAS %.1f kt, TAS %.1f kt, 100 kt alt %.0f ft\n", ias * 50.f * 3600.f/1852.f, tas * 50.f * 3600.f/1852.f, alt_100kt * 0.3048f);
		print_counter++;

		// Car pitch
		if (VehIsCar(p) || VehIsBoat(p)) // rouz edit (Claude)
			AddTurnSpeed(p, VScale(Right(p), (*Timer_GetTimeStep()) * ((float) -rouz.pitch + (float) Pad_GetCarGunUpDown(Pad_GetPad(0))/128.f + (float) Input_GetChar('P')-(float) Input_GetChar(';')) * -0.0006f * (1.f + 4.f*(AUTO(p)->m_nWheelsOnGround==4)))); // rouz edit (Claude)

		if (tas > 0.01f)
		{
			CVector acc, normal_vec;
			float angle_of_attack, lift;

			// Horizontal plane
			normal_vec = Up(p); // rouz edit (Claude)
			angle_of_attack = get_airflow_angle_of_attack(p, &normal_vec);
			lift = sinf(angle_of_attack) * sqf(ias);
			//debug("aoa %.2f, lift %.4f\n", RADTODEG(angle_of_attack), lift);
			acc = VScale(normal_vec, lift * lift_mul[0]); // rouz edit (Claude)

			// Lateral plane
			normal_vec = Right(p); // rouz edit (Claude)
			angle_of_attack = get_airflow_angle_of_attack(p, &normal_vec);
			lift = sinf(angle_of_attack) * sqf(ias);
			//debug("lateral aoa %.2f, lift %.4f\n", RADTODEG(angle_of_attack), lift);
			acc = VAdd(acc, VScale(normal_vec, lift * lift_mul[1])); // rouz edit (Claude)

			// Spin vehicle if lateral wind
			AddTurnSpeed(p, VScale(Up(p), (*Timer_GetTimeStep()) * lift * lift_mul[3])); // rouz edit (Claude)

			// Front plane
			normal_vec = Forward(p); // rouz edit (Claude)
			angle_of_attack = get_airflow_angle_of_attack(p, &normal_vec);
			lift = sinf(angle_of_attack) * sqf(ias);
			//debug("front aoa %.2f, lift %.4f\n", RADTODEG(angle_of_attack), lift);
			acc = VAdd(acc, VScale(normal_vec, lift * lift_mul[2])); // rouz edit (Claude)

			// Integrate
			AddMoveSpeed(p, VScale(acc, (*Timer_GetTimeStep()))); // rouz edit (Claude)
		}

		// Rotation drag
		TURNSPEED(p) = VScale(TURNSPEED(p), powf(0.5f, Timer_GetTimeStepInMilliseconds()*0.001f)); // rouz edit (Claude)

		// Thrust and turning
		if ((VehIsBike(p) && BIKE(p)->m_nWheelsOnGround == 0) || (VehIsCar(p) && AUTO(p)->m_nWheelsOnGround == 0) || VehIsBoat(p)) // rouz edit (Claude)
		{
			// Thrust
			float fwd_tas = VDot(MOVESPEED(p), Forward(p)); // rouz edit (Claude)
			float thrust = rouz.thrust_power * mix(air_density, 1., rouz.thrust_in_vacuum);		// initial thrust
			float zero_speed = rouz.zero_thrust_speed_kt / (50.f * 3600.f/1852.f);
			if (VEH(p)->m_fGasPedal > 0.f) // rouz edit (Claude)
				thrust *= (zero_speed - rangelimitf(fwd_tas, 0., zero_speed)) / zero_speed;		// thrust goes down to 0 at ~250 kt
			else
				thrust *= 0.3 * (-zero_speed + rangelimitf(-fwd_tas, 0., zero_speed)) / -zero_speed;
			AddMoveSpeed(p, VScale(Forward(p), (*Timer_GetTimeStep()) * VEH(p)->m_fGasPedal * thrust)); // rouz edit (Claude)

			// Turning
			if (VehIsBike(p)) // rouz edit (Claude)
				AddTurnSpeed(p, VScale(VAdd(VNeg(Forward(p)), VScale(Up(p), 0.005f)), (*Timer_GetTimeStep()) * VEH(p)->m_fSteerAngle * 0.09f)); // rouz edit (Claude)
			else
			{
				AddTurnSpeed(p, VScale(VNeg(Forward(p)), (*Timer_GetTimeStep()) * VEH(p)->m_fSteerAngle * 0.0018f));	// bank // rouz edit (Claude)
				AddTurnSpeed(p, VScale(Up(p), (*Timer_GetTimeStep()) * (sqf(ias)+0.08f + 0.16f*erff(ias*10.f)*(float)PHYS(p)->bIsInWater) * ((float) Pad_GetCarGunLeftRight(Pad_GetPad(0))/128.f + (float) Input_GetChar('O')-(float) Input_GetChar('U') + rouz.yaw) * -0.002f));	// rudder // rouz edit (Claude)
			}
			// GetRight -> point nose up (+) or down (-)
			// -GetForward -> banking
			// GetUp -> flat-spin fast
		}
	}

	// Tony Hawk mode
	if (rouz.tonyhawk && (p == FindPlayerVehicle() || p == rouz.rc_veh))
	{
		static int jump_key=0, flip_key=0, grab_key=0, thrust_key=0, left_key=0, up_key=0, down_key=0, right_key=0, jump_pending=0, prev_wheels_on_ground=0;
		static double jump_pending_time=0., two_wheel_time=0.;
		int wheels_on_ground = 0, wheel_count = 0;

		update_kb_flag(&jump_key, Input_GetPad5()); // rouz edit (ChatGPT)
		update_kb_flag(&flip_key, Input_GetPad4()); // rouz edit (ChatGPT)
		update_kb_flag(&grab_key, Input_GetPad6()); // rouz edit (ChatGPT)
		update_kb_flag(&thrust_key, Input_GetPad0()); // rouz edit (ChatGPT)
		update_kb_flag(&left_key, Input_GetChar('A')); // rouz edit (ChatGPT)
		update_kb_flag(&up_key, Input_GetChar('W')); // rouz edit (ChatGPT)
		update_kb_flag(&down_key, Input_GetChar('S')); // rouz edit (ChatGPT)
		update_kb_flag(&right_key, Input_GetChar('D')); // rouz edit (ChatGPT)

		// Wheels on ground
		if (VehIsCar(p)) // rouz edit (Claude)
		{
			wheel_count = 4;
			wheels_on_ground = AUTO(p)->m_nWheelsOnGround; // rouz edit (Claude)
		}

		if (VehIsBike(p)) // rouz edit (Claude)
		{
			wheel_count = 2;
			wheels_on_ground = BIKE(p)->m_nWheelsOnGround; // rouz edit (Claude)
		}

		// Register jump preparation
		if (jump_key == 2)
			rouz.th_jump_time = get_game_time();

		// Measure time spent since having two or more wheels on the ground
		if (wheels_on_ground >= 2 &&  prev_wheels_on_ground < 2)
			two_wheel_time = get_game_time();
		prev_wheels_on_ground = wheels_on_ground;

		// Do the jump
		if (get_game_time()-jump_pending_time > 0.4)
			jump_pending = 0;

		if (jump_key == -2 || (jump_pending && get_game_time() - two_wheel_time > 0.1))
		{
			rouz.th_jump_release_time = get_game_time();
			
			double thrust_ratio = MINN(0.3, (rouz.th_jump_release_time - rouz.th_jump_time) / 0.5) * 0.75;

			if (wheels_on_ground < 2)
			{
				thrust_ratio = 0.;

				if (jump_key == -2)
				{
					jump_pending = 1;
					jump_pending_time = get_game_time();
				}
			}
			else
				jump_pending = 0;

			AddMoveSpeed(p, VScale(Up(p), thrust_ratio)); // rouz edit (Claude)
		}

		// Don't do tricks if flying
		if (wheels_on_ground > 0 || rouz.flight == 0)
		{
			// Do the flip
			if (flip_key + left_key >= 3)
				AddTurnSpeed(p, VScale(VNeg(Forward(p)), (wheels_on_ground == 0 ? 0.1 : 0.04))); // rouz edit (Claude)	// was 0.1 until 2025

			if (flip_key + right_key >= 3)
				AddTurnSpeed(p, VScale(Forward(p), (wheels_on_ground == 0 ? 0.1 : 0.04))); // rouz edit (Claude)

			if (flip_key + up_key >= 3)
				AddTurnSpeed(p, VScale(VNeg(Right(p)), 0.05)); // rouz edit (Claude)
				//p->m_vecTurnSpeed += -p->GetUp() * 0.1;

			if (flip_key + down_key >= 3)
				AddTurnSpeed(p, VScale(Right(p), 0.12)); // rouz edit (Claude)

			if (grab_key + right_key >= 3)
				AddTurnSpeed(p, VScale(VNeg(Up(p)), (wheels_on_ground >= 2 ? 0.03 : 0.09))); // rouz edit (Claude)	// was 0.1 until 2025

			if (grab_key + left_key >= 3)
				AddTurnSpeed(p, VScale(Up(p), (wheels_on_ground >= 2 ? 0.03 : 0.09))); // rouz edit (Claude)
		}

		// Thrust forward
		if (thrust_key == 2)
			AddMoveSpeed(p, VScale(Forward(p), 0.2)); // rouz edit (Claude)
	}

	//+ rouz edit (Claude)
	// Gravity cheats, worked out by rouz_gravity_at so that whatever predicts a flight feels the same gravity
	if (rouz.screwy_gravity)
	{
		CVector pos = Position(p), acc;

		// Report the building attraction on the player's vehicle now and then
		if (rouz.screwy_gravity & 1)
		{
			if (p == FindPlayerVehicle() && print_counter==0)
			{
				float dbb2 = VMagSqr(VSub(BUILDING_ATTRACTOR, pos));
				debug("fmag = %.3f N, dbb = %.4f m\n", BUILDING_ATTRACTOR_MASS / dbb2, sqrtf(dbb2));
			}
			print_counter++;
		}

		rouz_gravity_at(p, &pos, &acc);
		AddMoveSpeed(p, VScale(acc, (*Timer_GetTimeStep())));
	}
	//- rouz edit (Claude)

	print_counter &= 31;

	if (rouz.screwy_gravity)
		return 1;

	return 0;
}

double get_game_time()
{
	return (double) (*Timer_GetTimeInMilliseconds()) * 1e-3;
}

//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)

//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
//- rouz edit (ChatGPT)
