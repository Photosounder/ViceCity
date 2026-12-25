//+ rouz edit (ChatGPT)
#pragma once

#include "rl.h"

//+ rouz edit (Claude)
// C linkage for declarations that C and C++ files both see
#ifdef __cplusplus
#define COMMON_EXTERN_C extern "C"
#else
#define COMMON_EXTERN_C extern
#endif
//- rouz edit (Claude)

#define _CRT_SECURE_NO_WARNINGS
#define _USE_MATH_DEFINES
#pragma warning(disable: 4244)	// int to float
#pragma warning(disable: 4800)	// int to bool
#pragma warning(disable: 4838)  // narrowing conversion
#pragma warning(disable: 4996)  // POSIX names

#ifdef __MWERKS__
#define __STDC_LIMIT_MACROS // so we get UINT32_MAX etc
#endif

#ifdef __SWITCH__
#include <switch.h>
#endif

#include <stdint.h>
#include <string.h>
#include <stdlib.h> // rouz edit (ChatGPT)
#include <math.h>

#ifdef __MWERKS__
#define AUDIO_MSS
#define RWLIBS // codewarrior doesn't support project level defines - so not even this is enough, but still catches most ifdefs
#endif

#if !defined RW_D3D9 && defined LIBRW
#undef WITHD3D
#undef WITHDINPUT
#endif

#if (defined WITHD3D && !defined LIBRW)
#define WITHWINDOWS
#endif

#if defined _WIN32 && defined WITHWINDOWS && !defined _INC_WINDOWS
#include <windows.h>
#endif

#ifdef WITHD3D
	#ifdef LIBRW
		#define WITH_D3D // librw includes d3d9 itself via this right now
	#else
		#ifndef USE_D3D9
		#include <d3d8.h>
		#else
		#include <d3d9.h>
		#endif
	#endif
#endif

#ifdef WITHDINPUT
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#endif

#ifdef __cplusplus // rouz edit (Claude)
#include <rwcore.h>
#include <rpworld.h>
#else
//+ rouz edit (Claude)
// RenderWare types for C: the scalar types as fakerw defines them, the small value types with librw's layout,
// and the objects as opaque structs that C only handles through pointers
typedef int8_t RwInt8;
typedef int16_t RwInt16;
typedef int32_t RwInt32;
typedef uint8_t RwUInt8;
typedef uint16_t RwUInt16;
typedef uint32_t RwUInt32;
typedef float RwReal;
typedef char RwChar;
typedef RwInt32 RwBool;
typedef RwUInt16 RwImVertexIndex;
typedef struct RwV2d { float x, y; } RwV2d;
typedef struct RwV3d { float x, y, z; } RwV3d;
typedef struct RwRect { int32_t x, y, w, h; } RwRect;
typedef struct RwRGBA { uint8_t red, green, blue, alpha; } RwRGBA;
typedef struct RwRGBAReal { float red, green, blue, alpha; } RwRGBAReal;
// librw's rw::Raster and rw::Image data, checked in RwHelper_native.cpp
typedef struct RwRaster { RwInt32 platform, type, flags, privateFlags, format, width, height, depth, stride; RwUInt8 *pixels, *palette, *originalPixels; RwInt32 originalWidth, originalHeight, originalStride; struct RwRaster *parent; RwInt32 offsetX, offsetY; } RwRaster;
typedef struct RwImage { RwInt32 flags, width, height, depth, bpp, stride; RwUInt8 *pixels, *palette; } RwImage;
typedef struct RwTexDictionaryFields RwTexDictionary; // librw's rw::TexDictionary data, from rwlayouts.h
typedef struct RwStream RwStream;
typedef struct RwMatrix { RwV3d right; RwUInt32 flags; RwV3d up; RwUInt32 pad1; RwV3d at; RwUInt32 pad2; RwV3d pos; RwUInt32 pad3; } RwMatrix; // librw's rw::Matrix layout, checked in RwHelper_native.cpp
typedef struct RwMemoryFunctions RwMemoryFunctions;
// librw's rw::Object, rw::Frame, rw::Camera and rw::Texture data, checked in RwHelper_native.cpp
#include "rwlayouts.h"
typedef struct RwObjectFields RwObject;
typedef struct RwFrameFields RwFrame;
typedef struct RwCameraFields RwCamera;
typedef struct RwTextureFields RwTexture;
// Immediate mode vertices with the layout of librw's device, checked in RwHelper_native.cpp
#ifdef RW_GL3
typedef struct RwIm2DVertex { float x, y, z, w; uint8_t r, g, b, a; float u, v; } RwIm2DVertex;
typedef struct RwIm3DVertex { RwV3d position; uint8_t r, g, b, a; float u, v; } RwIm3DVertex;
#else
typedef struct RwIm2DVertex { float x, y, z, w; uint32_t color; float u, v; } RwIm2DVertex;
typedef struct RwIm3DVertex { RwV3d position; uint32_t color; float u, v; } RwIm3DVertex;
#endif
typedef struct RpWorld RpWorld;
typedef struct RpClumpFields RpClump; // librw's rw::Clump and rw::Atomic data, from rwlayouts.h
typedef struct RpAtomicFields RpAtomic;
typedef struct RpGeometryFields RpGeometry; // librw's rw::Geometry data, from rwlayouts.h
typedef struct RpMaterialFields RpMaterial; // librw's rw::Material and rw::Light data, from rwlayouts.h
typedef struct RpLightFields RpLight;
typedef struct RpHAnimHierarchyFields RpHAnimHierarchy; // librw's rw::HAnimHierarchy and rw::Skin data, from rwlayouts.h
typedef struct RpSkinFields RpSkin;
//- rouz edit (Claude)
#include "RwConstants.h" // rouz edit (Claude)
#include <rwcore.h> // rouz edit (Claude): the RenderWare API, with C linkage
#include <rpworld.h> // rouz edit (Claude)
#endif // rouz edit (Claude)

// gotta put this somewhere
#ifdef LIBRW
#define STREAMPOS(str) RwStreamTell(str) // rouz edit (Claude)
#define STREAMFILE(str) (((rw::StreamFile*)(str))->file)
#define HIERNODEINFO(hier) ((hier)->nodeInfo)
#define HIERNODEID(hier, i) ((hier)->nodeInfo[i].id)
#define HANIMFRAME(anim, i) ((RwUInt8*)(anim)->keyframes + (i)*(anim)->interpInfo->animKeyFrameSize)
#else
#define RWHALFPIXEL	// always d3d
#define STREAMPOS(str) ((str)->Type.memory.position)
#define STREAMFILE(str) ((str)->Type.file.fpFile)
#define HIERNODEINFO(hier) ((hier)->pNodeInfo)
#define HIERNODEID(hier, i) ((hier)->pNodeInfo[i].nodeID)
#define HANIMFRAME(anim, i) ((RwUInt8*)(anim)->pFrames + (i)*(anim)->interpInfo->keyFrameSize)
#define RpHAnimStdInterpFrame RpHAnimStdKeyFrame
#endif

//+ rouz edit (Claude): C files don't include librw's rwbase.h, which defines RWHALFPIXEL for D3D9 and PS2
#if defined(LIBRW) && !defined(RWHALFPIXEL) && (defined(RW_D3D9) || defined(RW_PS2))
#define RWHALFPIXEL
#endif
//- rouz edit (Claude)

#ifdef RWHALFPIXEL
#define HALFPX (0.5f)
#else
#define HALFPX (0.0f)
#endif

#define rwVENDORID_ROCKSTAR 0x0253F2

#define Max(a,b) ((a) > (b) ? (a) : (b))
#define Min(a,b) ((a) < (b) ? (a) : (b))

// Use this to add const that wasn't there in the original code
#define Const const

typedef uint8_t uint8;
typedef int8_t int8;
typedef uint16_t uint16;
typedef int16_t int16;
#ifndef __MWERKS__
typedef uint32_t uint32;
typedef int32_t int32;
#else
typedef unsigned int uint32;
typedef int int32;
#endif
typedef uintptr_t uintptr;
typedef intptr_t intptr;
typedef uint64_t uint64;
typedef int64_t int64;
// hardcode ucs-2
typedef uint16_t wchar;

typedef uint8 bool8;
typedef uint16 bool16;
typedef uint32 bool32;

// Use rouziclib's SSIZE_T definition on MSVC to avoid the Win32 int/long typedef conflict // rouz edit (ChatGPT)
#if defined (__MWERKS__)
typedef ptrdiff_t ssize_t;
#endif

#ifndef nil
#define nil NULL
#endif

#include "config.h"

#ifdef __GNUC__
#define TYPEALIGN(n) __attribute__ ((aligned (n)))
#else
#ifdef _MSC_VER
#define TYPEALIGN(n) __declspec(align(n))
#else
#define TYPEALIGN(n)	// unknown compiler...ignore
#endif
#endif

#define ALIGNPTR(p) (void*)((((uintptr)(void*)p) + sizeof(void*)-1) & ~(sizeof(void*)-1))

// PDP-10 like byte functions
#define MASK(p, s) (((1<<(s))-1) << (p))
static inline uint32 dpb(uint32 b, uint32 p, uint32 s, uint32 w)
{
	uint32 m = MASK(p,s);
	return (w & ~m) | ((b<<p) & m);
}
static inline uint32 ldb(uint32 p, uint32 s, uint32 w)
{
	return w>>p & (1<<s)-1;
}

#include "skeleton.h"
#include "Draw.h"

//+ rouz edit (ChatGPT)
#include "Draw_constants.h"
//- rouz edit (ChatGPT)

// game uses maximumWidth/Height, but this probably won't work
// with RW windowed mode
#ifdef GTA_PS2
	#ifdef GTA_PAL
		#define SCREEN_WIDTH  ((float)640)
		#define SCREEN_HEIGHT ((float)512)
	#else
		#define SCREEN_WIDTH  ((float)640)
		#define SCREEN_HEIGHT ((float)448)
	#endif
#else
#define SCREEN_WIDTH  ((float)RsGlobal.width)
#define SCREEN_HEIGHT ((float)RsGlobal.height)
#endif

#define SCREEN_ASPECT_RATIO (Draw_GetAspectRatio())
#define SCREEN_VIEWWINDOW (Tan(DEGTORAD(Draw_GetScaledFOV() * 0.5f)))

// This scales from PS2 pixel coordinates to the real resolution
#define SCREEN_STRETCH_X(a)   ((a) * (float) SCREEN_WIDTH / DEFAULT_SCREEN_WIDTH)
#define SCREEN_STRETCH_Y(a)   ((a) * (float) SCREEN_HEIGHT / DEFAULT_SCREEN_HEIGHT)
#define SCREEN_STRETCH_FROM_RIGHT(a)  (SCREEN_WIDTH - SCREEN_STRETCH_X(a))
#define SCREEN_STRETCH_FROM_BOTTOM(a) (SCREEN_HEIGHT - SCREEN_STRETCH_Y(a))

// This scales from PS2 pixel coordinates while optionally maintaining the aspect ratio
#define SCREEN_SCALE_X(a) SCREEN_SCALE_AR(SCREEN_STRETCH_X(a))
#define SCREEN_SCALE_Y(a) SCREEN_STRETCH_Y(a)
#define SCREEN_SCALE_FROM_RIGHT(a) (SCREEN_WIDTH - SCREEN_SCALE_X(a))
#define SCREEN_SCALE_FROM_BOTTOM(a) (SCREEN_HEIGHT - SCREEN_SCALE_Y(a))

#ifdef ASPECT_RATIO_SCALE
#define SCREEN_SCALE_AR(a) ((a) * DEFAULT_ASPECT_RATIO / SCREEN_ASPECT_RATIO)
#define SCALE_AND_CENTER_X(x) ((SCREEN_WIDTH == DEFAULT_SCREEN_WIDTH) ? (x) : (SCREEN_WIDTH - SCREEN_SCALE_X(DEFAULT_SCREEN_WIDTH)) / 2 + SCREEN_SCALE_X((x)))
#ifdef PROPER_SCALING
	#ifndef FORCE_PC_SCALING			
		#undef SCREEN_SCALE_Y	
		#define SCREEN_SCALE_Y(a) Draw_ScaleY(SCREEN_STRETCH_Y(a))	
	#endif
#endif
#else
#define SCREEN_SCALE_AR(a) (a)
#define SCALE_AND_CENTER_X(x) SCREEN_STRETCH_X(x)
#endif

#include "maths.h"
#include "Vector.h"
#ifdef GTA_PS2
#include "VuVector.h"
#define CVUVECTOR CVuVector
#else
#define CVUVECTOR CVector
#endif
#include "Vector2D.h"
#include "Matrix.h"
#include "Rect.h"

#include "RGBA.h" // rouz edit (Claude)

#if (defined(_MSC_VER))
COMMON_EXTERN_C int strcasecmp(const char *str1, const char *str2); // rouz edit (Claude): C linkage, C calls them too
COMMON_EXTERN_C int strncasecmp(const char *str1, const char *str2, size_t len); // rouz edit (Claude)
#endif

COMMON_EXTERN_C wchar *AllocUnicode(const char *src); // rouz edit (ChatGPT)

#define Clamp(v, low, high) ((v)<(low) ? (low) : (v)>(high) ? (high) : (v))

#define Clamp2(v, center, radius) ((v) > (center) ? Min(v, center + radius) : Max(v, center - radius))

//+ rouz edit (Claude)
// C++ only: in C the name sq is rouziclib's double version, so C code squares with SQR or x*x to keep float results
//- rouz edit (Claude)
#define SQR(x) ((x) * (x))

#ifdef __MWERKS__
#define M_E        2.71828182845904523536   // e
#define M_LOG2E    1.44269504088896340736   // log2(e)
#define M_LOG10E   0.434294481903251827651  // log10(e)
#define M_LN2      0.693147180559945309417  // ln(2)
#define M_LN10     2.30258509299404568402   // ln(10)
#define M_PI       3.14159265358979323846   // pi
#define M_PI_2     1.57079632679489661923   // pi/2
#define M_PI_4     0.785398163397448309616  // pi/4
#define M_1_PI     0.318309886183790671538  // 1/pi
#define M_2_PI     0.636619772367581343076  // 2/pi
#define M_2_SQRTPI 1.12837916709551257390   // 2/sqrt(pi)
#define M_SQRT2    1.41421356237309504880   // sqrt(2)
#define M_SQRT1_2  0.707106781186547524401  // 1/sqrt(2)
#endif

#ifdef USE_PS2_RAND
#define MYRAND_MAX		65535
#else
#define MYRAND_MAX		32767
#endif

#include "Random.h" // rouz edit (ChatGPT)

COMMON_EXTERN_C void re3_debug(const char *format, ...); // rouz edit (ChatGPT)
COMMON_EXTERN_C void re3_trace(const char *filename, unsigned int lineno, const char *func, const char *format, ...); // rouz edit (ChatGPT)
COMMON_EXTERN_C void re3_assert(const char *expr, const char *filename, unsigned int lineno, const char *func); // rouz edit (ChatGPT)
COMMON_EXTERN_C void re3_usererror(const char *format, ...); // rouz edit (ChatGPT)

#define DEBUGBREAK() __debugbreak();

// Switch to enable development messages.
#if 1 
#define DEV(f, ...)
#else
#define DEV(f, ...)   re3_debug("[DEV]: " f, ## __VA_ARGS__)
#endif

#ifdef __MWERKS__
void debug(char *f, ...);
void Error(char *f, ...);
__inline__ void TRACE(char *f, ...) { } // this is re3 only, and so the function needs to be inline - this way no call actually gets placed
// USERERROR only gets used in oal builds ... once
#else
#define debug(f, ...) re3_debug("[DBG]: " f, ## __VA_ARGS__)
#define Error(f, ...) re3_debug("[ERROR]: " f, ## __VA_ARGS__)
#ifndef MASTER
#define TRACE(f, ...) re3_trace(__FILE__, __LINE__, __FUNCTION__, f, ## __VA_ARGS__)
#define USERERROR(f, ...) re3_usererror(f, ## __VA_ARGS__)
#else
#define TRACE(f, ...)
#define USERERROR(f, ...)
#endif
#endif

#undef assert	// rouz edit
#ifndef MASTER
#define assert(_Expression) (void)( (!!(_Expression)) || (re3_assert(#_Expression, __FILE__, __LINE__, __FUNCTION__), 0) )
#else
#define assert(_Expression) (_Expression)
#endif
#define ASSERT assert

#ifdef __MWERKS__
#define static_assert(bool_constexpr, message)
#endif

#define _TODO(x)
#define _TODOCONST(x) (x)

//+ rouz edit (ChatGPT)
#include "Validate.h"
//- rouz edit (ChatGPT)

#define PERCENT(x, p)                    ((float(x) * (float(p) / 100.0f)))
#define ARRAY_SIZE(array)                (sizeof(array) / sizeof(array[0]))
#define BIT(num)                         (1<<(num))

#define ABS(a)  (((a) < 0) ? (-(a)) : (a))
#define norm(value, min, max) (((value) < (min)) ? 0 : (((value) > (max)) ? 1 : (((value) - (min)) / ((max) - (min)))))
#define lerp(norm, min, max) ( (norm) * ((max) - (min)) + (min) )

#define STRINGIFY(x)                    #x
#define STR(x)                          STRINGIFY(x)
#define CONCAT_(x,y) x##y
#define CONCAT(x,y) CONCAT_(x,y)

typedef struct
{
	int window_focus, no_unstreaming, stream_sector_count, remote_bomb, remote_control, ped_cam_change, unlock_traffic_gen, ghost_town, screwy_gravity, status_physics, glue_on_vehs, flight, car_no_cam_move_by_keyboard, clean_bike_backflips, cant_fall_off_bike, car_first_person, tonyhawk, health_regen, no_ambulance, peds_attack_cops;
	int sa_swimming, sa_skydiving;	// rouz edit (Claude): San Andreas style swimming and free fall
	int realistic_physics;		// rouz edit (Claude): real gravity, tyre grip and air drag
	double th_jump_time, th_jump_release_time;
	int driver_ped_count, veh_locked_count, slippery;
	void *bomb_veh, *rc_veh, *ctrl_veh, *glue_veh;
	float fov_mul, ped_mul, bike_midair_lean_mul, drown_mul, lod_dist_scale;
	float prev_player_health, base_player_health;
	float ped_jump_vert, ped_jump_fwd;
	double health_drop_time;
	volatile int veh_window_control, handbrake;
	volatile double gas_v, brake_v, steer_v, yaw_v, pitch_v, yaw, pitch;
	volatile double midi_gas_v, midi_steer_v;
	volatile double cam_offset_x, cam_offset_y, cam_offset_z, cam_fov, cam_near_z;
	volatile double thrust_power, zero_thrust_speed_kt, thrust_in_vacuum;
	xyz_t world_offset;
} rouz_t;

COMMON_EXTERN_C rouz_t rouz; // rouz edit (Claude)

COMMON_EXTERN_C double get_game_time(void); // rouz edit (Claude)
//- rouz edit (ChatGPT)
