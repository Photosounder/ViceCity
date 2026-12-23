//+ rouz edit (ChatGPT)
#pragma once

#include "ClumpModelInfo.h"

enum {
	NUM_FIRST_MATERIALS = 24,
	NUM_SECOND_MATERIALS = 20,
	NUM_VEHICLE_COLOURS = 8,
};

enum {
	ATOMIC_FLAG_NONE	= 0x0,
	ATOMIC_FLAG_OK		= 0x1,
	ATOMIC_FLAG_DAM		= 0x2,
	ATOMIC_FLAG_LEFT	= 0x4,
	ATOMIC_FLAG_RIGHT	= 0x8,
	ATOMIC_FLAG_FRONT	= 0x10,
	ATOMIC_FLAG_REAR	= 0x20,
	ATOMIC_FLAG_DRAWLAST	= 0x40,
	ATOMIC_FLAG_WINDSCREEN	= 0x80,
	ATOMIC_FLAG_ANGLECULL	= 0x100,
	ATOMIC_FLAG_REARDOOR	= 0x200,
	ATOMIC_FLAG_FRONTDOOR	= 0x400,
	ATOMIC_FLAG_NOCULL	= 0x800,
};

#include "VehicleTypes.h"

enum eCarPositions
{
	CAR_POS_HEADLIGHTS,
	CAR_POS_TAILLIGHTS,
	CAR_POS_FRONTSEAT,
	CAR_POS_BACKSEAT,
	CAR_POS_EXHAUST
};
typedef enum eCarPositions eCarPositions;

enum eBoatPositions
{
	BOAT_POS_FRONTSEAT
};
typedef enum eBoatPositions eBoatPositions;
typedef enum eTrainPositions eTrainPositions;

enum eTrainPositions
{
	TRAIN_POS_LIGHT_FRONT,
	TRAIN_POS_LIGHT_REAR,
	TRAIN_POS_LEFT_ENTRY,
	TRAIN_POS_MID_ENTRY,
	TRAIN_POS_RIGHT_ENTRY
};

enum ePlanePositions
{
	PLANE_POS_LIGHT_LEFT,
	PLANE_POS_LIGHT_RIGHT,
	PLANE_POS_LIGHT_TAIL,
};
typedef enum ePlanePositions ePlanePositions;

enum {
	NUM_VEHICLE_POSITIONS = 5
};

//+ rouz edit (Claude)
// A whole CVehicleModelInfo as C sees it
typedef struct VehicleModelInfoC {
	ClumpModelInfoC clump;
	uint8 m_lastColour1;
	uint8 m_lastColour2;
	char m_gameName[10];
	int32 m_vehicleType;
	float m_wheelScale;
	union {
		int16 m_wheelId;
		int16 m_planeLodId;
	};
	int16 m_handlingId;
	int8 m_numDoors;
	int8 m_vehicleClass;
	int8 m_level;
	int8 m_numComps;
	int16 m_frequency;
	CVector m_positions[NUM_VEHICLE_POSITIONS];
	uint32 m_compRules;
	float m_bikeSteerAngle;
	RpMaterial *m_materials1[NUM_FIRST_MATERIALS];
	RpMaterial *m_materials2[NUM_SECOND_MATERIALS];
	uint8 m_colours1[NUM_VEHICLE_COLOURS];
	uint8 m_colours2[NUM_VEHICLE_COLOURS];
	uint8 m_numColours;
	uint8 m_lastColorVariation;
	uint8 m_currentColour1;
	uint8 m_currentColour2;
	RpAtomic *m_comps[6];
	ModelAnimFile m_animFile;
} VehicleModelInfoC;

// The class's functions and static data, in VehicleModelInfo.c
extern int8 VehicleModelInfo_ms_compsToUse[2];
extern int8 VehicleModelInfo_ms_compsUsed[2];
extern RwRGBA VehicleModelInfo_ms_vehicleColourTable[256];
extern RwTexture *VehicleModelInfo_ms_colourTextureTable[256];
extern RwObjectNameIdAssocation *VehicleModelInfo_ms_vehicleDescs[NUM_VEHICLE_TYPES];
extern RwTexture *gpWhiteTexture;
extern RwFrame *pMatFxIdentityFrame;
extern bool gbBlackCars;
extern bool gbPinkCars;
void VehicleModelInfo_Init(VehicleModelInfoC *self);
void VehicleModelInfo_DeleteRwObject(VehicleModelInfoC *self);
RpClump *VehicleModelInfo_CreateInstance(VehicleModelInfoC *self);
void VehicleModelInfo_SetClump(VehicleModelInfoC *self, RpClump *clump);
RwFrame *VehicleModelInfo_CollapseFramesCB(RwFrame *frame, void *data);
RwObject *VehicleModelInfo_MoveObjectsCB(RwObject *object, void *data);
RpAtomic *VehicleModelInfo_HideDamagedAtomicCB(RpAtomic *atomic, void *data);
RpAtomic *VehicleModelInfo_HideAllComponentsAtomicCB(RpAtomic *atomic, void *data);
RpMaterial *VehicleModelInfo_HasAlphaMaterialCB(RpMaterial *material, void *data);
RpAtomic *VehicleModelInfo_SetAtomicRendererCB(RpAtomic *atomic, void *data);
RpAtomic *VehicleModelInfo_SetAtomicRendererCB_BigVehicle(RpAtomic *atomic, void *data);
RpAtomic *VehicleModelInfo_SetAtomicRendererCB_Train(RpAtomic *atomic, void *data);
RpAtomic *VehicleModelInfo_SetAtomicRendererCB_Boat(RpAtomic *atomic, void *data);
RpAtomic *VehicleModelInfo_SetAtomicRendererCB_Heli(RpAtomic *atomic, void *data);
RpAtomic *VehicleModelInfo_SetAtomicRendererCB_RealHeli(RpAtomic *atomic, void *data);
void VehicleModelInfo_SetAtomicRenderCallbacks(VehicleModelInfoC *self);
RwObject *VehicleModelInfo_SetAtomicFlagCB(RwObject *object, void *data);
RwObject *VehicleModelInfo_ClearAtomicFlagCB(RwObject *object, void *data);
void VehicleModelInfo_SetVehicleComponentFlags(VehicleModelInfoC *self, RwFrame *frame, uint32 flags);
void VehicleModelInfo_PreprocessHierarchy(VehicleModelInfoC *self);
void VehicleModelInfo_GetWheelPosn(VehicleModelInfoC *self, int32 n, CVector *pos);
int32 VehicleModelInfo_ChooseComponent(VehicleModelInfoC *self);
int32 VehicleModelInfo_ChooseSecondComponent(VehicleModelInfoC *self);
RpMaterial *VehicleModelInfo_GetEditableMaterialListMaterialCB(RpMaterial *material, void *data);
RpAtomic *VehicleModelInfo_GetEditableMaterialListAtomicCB(RpAtomic *atomic, void *data);
void VehicleModelInfo_FindEditableMaterialList(VehicleModelInfoC *self);
void VehicleModelInfo_SetVehicleColour(VehicleModelInfoC *self, uint8 c1, uint8 c2);
void VehicleModelInfo_ChooseVehicleColour(VehicleModelInfoC *self, uint8 *col1, uint8 *col2);
void VehicleModelInfo_AvoidSameVehicleColour(VehicleModelInfoC *self, uint8 *col1, uint8 *col2);
void VehicleModelInfo_LoadVehicleColours(void);
void VehicleModelInfo_DeleteVehicleColourTextures(void);
RpAtomic *VehicleModelInfo_SetEnvironmentMapCB(RpAtomic *atomic, void *data);
RpMaterial *VehicleModelInfo_SetDefaultEnvironmentMapCB(RpMaterial *material, void *data);
RpMaterial *VehicleModelInfo_GetMatFXEffectMaterialCB(RpMaterial *material, void *data);
void VehicleModelInfo_SetEnvironmentMap(VehicleModelInfoC *self);
void VehicleModelInfo_LoadEnvironmentMaps(void);
void VehicleModelInfo_ShutdownEnvironmentMaps(void);
int VehicleModelInfo_GetMaximumNumberOfPassengersFromNumberOfDoors(int id);
//- rouz edit (Claude)

//- rouz edit (ChatGPT)

//+ rouz edit (Claude)
// C entry point: the game name of a vehicle model
char *VehicleModelInfo_GetGameName(int16 model);
void VehicleModelInfo_GetPosition(int16 model, int32 index, CVector *out);
//- rouz edit (Claude)
