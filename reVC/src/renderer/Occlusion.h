#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CEntity CEntity;
#endif // rouz edit (Claude)

struct ActiveOccluderLine {
	CVector2D origin;
	CVector2D direction;
	float length; 
};
#ifndef __cplusplus // rouz edit (Claude)
typedef struct ActiveOccluderLine ActiveOccluderLine;
#endif // rouz edit (Claude)

//+ rouz edit (Claude)
// The occluders as C structs, formerly C++ classes
typedef struct CActiveOccluder {
	ActiveOccluderLine lines[6];
	int32 linesCount;
	float radius; 
} CActiveOccluder;

typedef struct COccluder
{
	int16 length, width, height;
	int16 x, y, z;
	uint16 angle;
	int16 listIndex;
} COccluder;
//- rouz edit (Claude)

//+ rouz edit (Claude)
// Formerly the static class COcclusion, now C globals and functions shared with C
#ifdef __cplusplus
extern "C" {
#endif
extern int32 Occlusion_NumOccludersOnMap;
extern int16 Occlusion_FarAwayList;
extern int16 Occlusion_NearbyList;
extern int16 Occlusion_ListWalkThroughFA;
extern int16 Occlusion_PreviousListWalkThroughFA;
extern int16 Occlusion_NumActiveOccluders;
void Occlusion_Init(void);
void Occlusion_AddOne(float x, float y, float z, float width, float length, float height, float angle);
void Occlusion_ProcessBeforeRendering(void);
bool Occlusion_OccluderHidesBehind(CActiveOccluder *occl1, CActiveOccluder *occl2);
bool Occlusion_IsAABoxOccluded(CVector pos, float width, float length, float height);
bool Occlusion_IsPositionOccluded(CVector pos, float side);
#ifndef MASTER
void Occlusion_Render();
#endif
extern COccluder Occlusion_aOccluders[NUMOCCLUSIONVOLUMES];
extern CActiveOccluder Occlusion_aActiveOccluders[NUMACTIVEOCCLUDERS];
bool Entity_IsEntityOccluded(CEntity *entity); // rouz edit (Claude): CEntity::IsEntityOccluded
#ifndef MASTER
extern bool bDispayOccDebugStuff;
#endif
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
