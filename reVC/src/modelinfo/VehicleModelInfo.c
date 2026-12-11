//+ rouz edit (Claude)
// CVehicleModelInfo, in C on the shared VehicleModelInfoC layout
#include "common.h"
#include "RwConstants.h"
#include <rpmatfx.h>
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include "VehicleComponents.h"
#include "ModelRegistry.h"
#include "RwHelper.h"
#include "General.h"
#include "NodeName.h"
#include "TxdStore.h"
#include "Weather.h"
#include "HandlingMgr.h"
#include "VisibilityPlugins.h"
#include "FileMgr.h"
#include "PlayerInfo.h"
#include "Entity.h"
#include "Vehicle.h"
#include "CarNodes.h"
#include "BoatNodes.h"
#include "HeliNodes.h"
#include "PlaneNodes.h"
#include "BikeNodes.h"
#include "Train.h"
#include "ModelIndices.h"
#include "SimpleModelInfo.h"
#include "VehicleModelInfo.h"
#include "custompipes.h"
#ifdef REVC_SOFTWARE_POLYGONS
#include "SoftwarePolygons.h"
#endif

int8 VehicleModelInfo_ms_compsToUse[2] = { -2, -2 };
int8 VehicleModelInfo_ms_compsUsed[2];
RwRGBA VehicleModelInfo_ms_vehicleColourTable[256];
RwTexture *VehicleModelInfo_ms_colourTextureTable[256];

RwTexture *gpWhiteTexture;
RwFrame *pMatFxIdentityFrame;

enum {
	VEHICLE_FLAG_COLLAPSE	= 0x2,
	VEHICLE_FLAG_ADD_WHEEL	= 0x4,
	VEHICLE_FLAG_POS	= 0x8,
	VEHICLE_FLAG_DOOR	= 0x10,
	VEHICLE_FLAG_LEFT	= 0x20,
	VEHICLE_FLAG_RIGHT	= 0x40,
	VEHICLE_FLAG_FRONT	= 0x80,
	VEHICLE_FLAG_REAR	= 0x100,
	VEHICLE_FLAG_COMP	= 0x200,
	VEHICLE_FLAG_DRAWLAST	= 0x400,
	VEHICLE_FLAG_WINDSCREEN	= 0x800,
	VEHICLE_FLAG_ANGLECULL	= 0x1000,
	VEHICLE_FLAG_REARDOOR	= 0x2000,
	VEHICLE_FLAG_FRONTDOOR	= 0x4000,
};

static RwObjectNameIdAssocation carIds[] = {
	{ "wheel_rf_dummy",	CAR_WHEEL_RF,	VEHICLE_FLAG_RIGHT | VEHICLE_FLAG_ADD_WHEEL },
	{ "wheel_rm_dummy",	CAR_WHEEL_RM,	VEHICLE_FLAG_RIGHT | VEHICLE_FLAG_ADD_WHEEL },
	{ "wheel_rb_dummy",	CAR_WHEEL_RB,	VEHICLE_FLAG_RIGHT | VEHICLE_FLAG_ADD_WHEEL },
	{ "wheel_lf_dummy",	CAR_WHEEL_LF,	VEHICLE_FLAG_LEFT | VEHICLE_FLAG_ADD_WHEEL },
	{ "wheel_lm_dummy",	CAR_WHEEL_LM,	VEHICLE_FLAG_LEFT | VEHICLE_FLAG_ADD_WHEEL },
	{ "wheel_lb_dummy",	CAR_WHEEL_LB,	VEHICLE_FLAG_LEFT | VEHICLE_FLAG_ADD_WHEEL },
	{ "bump_front_dummy",	CAR_BUMP_FRONT,	VEHICLE_FLAG_FRONT | VEHICLE_FLAG_COLLAPSE },
	{ "bonnet_dummy",	CAR_BONNET,	VEHICLE_FLAG_COLLAPSE },
	{ "wing_rf_dummy",	CAR_WING_RF,	VEHICLE_FLAG_COLLAPSE },
	{ "wing_rr_dummy",	CAR_WING_RR,	VEHICLE_FLAG_RIGHT | VEHICLE_FLAG_COLLAPSE },
	{ "door_rf_dummy",	CAR_DOOR_RF,	VEHICLE_FLAG_FRONTDOOR | VEHICLE_FLAG_ANGLECULL | VEHICLE_FLAG_RIGHT | VEHICLE_FLAG_DOOR | VEHICLE_FLAG_COLLAPSE },
	{ "door_rr_dummy",	CAR_DOOR_RR,	VEHICLE_FLAG_REARDOOR | VEHICLE_FLAG_ANGLECULL | VEHICLE_FLAG_REAR | VEHICLE_FLAG_RIGHT | VEHICLE_FLAG_DOOR | VEHICLE_FLAG_COLLAPSE },
	{ "wing_lf_dummy",	CAR_WING_LF,	VEHICLE_FLAG_COLLAPSE },
	{ "wing_lr_dummy",	CAR_WING_LR,	VEHICLE_FLAG_LEFT | VEHICLE_FLAG_COLLAPSE },
	{ "door_lf_dummy",	CAR_DOOR_LF,	VEHICLE_FLAG_FRONTDOOR | VEHICLE_FLAG_ANGLECULL | VEHICLE_FLAG_LEFT | VEHICLE_FLAG_DOOR | VEHICLE_FLAG_COLLAPSE },
	{ "door_lr_dummy",	CAR_DOOR_LR,	VEHICLE_FLAG_REARDOOR | VEHICLE_FLAG_ANGLECULL | VEHICLE_FLAG_REAR | VEHICLE_FLAG_LEFT | VEHICLE_FLAG_DOOR | VEHICLE_FLAG_COLLAPSE },
	{ "boot_dummy",		CAR_BOOT,	VEHICLE_FLAG_REAR | VEHICLE_FLAG_COLLAPSE },
	{ "bump_rear_dummy",	CAR_BUMP_REAR,	VEHICLE_FLAG_REAR | VEHICLE_FLAG_COLLAPSE },
	{ "windscreen_dummy",	CAR_WINDSCREEN,	VEHICLE_FLAG_WINDSCREEN | VEHICLE_FLAG_DRAWLAST | VEHICLE_FLAG_FRONT | VEHICLE_FLAG_COLLAPSE },

	{ "ped_frontseat",	CAR_POS_FRONTSEAT,	VEHICLE_FLAG_POS | CLUMP_FLAG_NO_HIERID },
	{ "ped_backseat",	CAR_POS_BACKSEAT,	VEHICLE_FLAG_POS | CLUMP_FLAG_NO_HIERID },
	{ "headlights",		CAR_POS_HEADLIGHTS,	VEHICLE_FLAG_POS | CLUMP_FLAG_NO_HIERID },
	{ "taillights",		CAR_POS_TAILLIGHTS,	VEHICLE_FLAG_POS | CLUMP_FLAG_NO_HIERID },
	{ "exhaust",		CAR_POS_EXHAUST,	VEHICLE_FLAG_POS | CLUMP_FLAG_NO_HIERID },
	{ "extra1",		0, VEHICLE_FLAG_DRAWLAST | VEHICLE_FLAG_COMP | CLUMP_FLAG_NO_HIERID },
	{ "extra2",		0, VEHICLE_FLAG_DRAWLAST | VEHICLE_FLAG_COMP | CLUMP_FLAG_NO_HIERID },
	{ "extra3",		0, VEHICLE_FLAG_DRAWLAST | VEHICLE_FLAG_COMP | CLUMP_FLAG_NO_HIERID },
	{ "extra4",		0, VEHICLE_FLAG_DRAWLAST | VEHICLE_FLAG_COMP | CLUMP_FLAG_NO_HIERID },
	{ "extra5",		0, VEHICLE_FLAG_DRAWLAST | VEHICLE_FLAG_COMP | CLUMP_FLAG_NO_HIERID },
	{ "extra6",		0, VEHICLE_FLAG_DRAWLAST | VEHICLE_FLAG_COMP | CLUMP_FLAG_NO_HIERID },
	{ NULL, 0, 0 }
};

static RwObjectNameIdAssocation boatIds[] = {
	{ "boat_moving_hi",	BOAT_MOVING,	0 },
	{ "boat_rudder_hi",	BOAT_RUDDER,	0 },
	{ "boat_flap_left",	BOAT_FLAP_LEFT,	0 },
	{ "boat_flap_right",	BOAT_FLAP_RIGHT,	0 },
	{ "boat_rearflap_left",	BOAT_REARFLAP_LEFT,	0 },
	{ "boat_rearflap_right",	BOAT_REARFLAP_RIGHT,	0 },
#ifdef FIX_BUGS
	// let's just accept both
	{ "windscreen",		BOAT_WINDSCREEN,	VEHICLE_FLAG_WINDSCREEN | VEHICLE_FLAG_DRAWLAST },
	{ "windscreen_hi_ok",		BOAT_WINDSCREEN,	VEHICLE_FLAG_WINDSCREEN | VEHICLE_FLAG_DRAWLAST },
#else
#ifdef GTA_PS2
	{ "windscreen",		BOAT_WINDSCREEN,	VEHICLE_FLAG_WINDSCREEN | VEHICLE_FLAG_DRAWLAST },
#else
	{ "windscreen_hi_ok",		BOAT_WINDSCREEN,	VEHICLE_FLAG_WINDSCREEN | VEHICLE_FLAG_DRAWLAST },
#endif
#endif
	{ "ped_frontseat",	BOAT_POS_FRONTSEAT,	VEHICLE_FLAG_POS | CLUMP_FLAG_NO_HIERID },
	{ NULL, 0, 0 }
};

static RwObjectNameIdAssocation trainIds[] = {
	{ "door_lhs_dummy",	TRAIN_DOOR_LHS,	VEHICLE_FLAG_LEFT | VEHICLE_FLAG_COLLAPSE },
	{ "door_rhs_dummy",	TRAIN_DOOR_RHS,	VEHICLE_FLAG_LEFT | VEHICLE_FLAG_COLLAPSE },
	{ "light_front",	TRAIN_POS_LIGHT_FRONT,	VEHICLE_FLAG_POS | CLUMP_FLAG_NO_HIERID },
	{ "light_rear",		TRAIN_POS_LIGHT_REAR,	VEHICLE_FLAG_POS | CLUMP_FLAG_NO_HIERID },
	{ "ped_left_entry",	TRAIN_POS_LEFT_ENTRY,	VEHICLE_FLAG_DOOR | VEHICLE_FLAG_POS | CLUMP_FLAG_NO_HIERID },
	{ "ped_mid_entry",	TRAIN_POS_MID_ENTRY,	VEHICLE_FLAG_DOOR | VEHICLE_FLAG_POS | CLUMP_FLAG_NO_HIERID },
	{ "ped_right_entry",	TRAIN_POS_RIGHT_ENTRY,	VEHICLE_FLAG_DOOR | VEHICLE_FLAG_POS | CLUMP_FLAG_NO_HIERID },
	{ NULL, 0, 0 }
};

static RwObjectNameIdAssocation heliIds[] = {
	{ "chassis_dummy",	HELI_CHASSIS,	VEHICLE_FLAG_COLLAPSE },
	{ "toprotor",		HELI_TOPROTOR,	0 },
	{ "backrotor",		HELI_BACKROTOR,	0 },
	{ "tail",		HELI_TAIL,	0 },
	{ "topknot",		HELI_TOPKNOT,	0 },
	{ "skid_left",		HELI_SKID_LEFT,	0 },
	{ "skid_right",		HELI_SKID_RIGHT,	0 },
	{ NULL, 0, 0 }
};

static RwObjectNameIdAssocation planeIds[] = {
	{ "wheel_front_dummy",	PLANE_WHEEL_FRONT,	0 },
	{ "wheel_rear_dummy",	PLANE_WHEEL_READ,	0 },
	{ "light_tailplane",	PLANE_POS_LIGHT_TAIL,	VEHICLE_FLAG_POS | CLUMP_FLAG_NO_HIERID },
	{ "light_left",		PLANE_POS_LIGHT_LEFT,	VEHICLE_FLAG_POS | CLUMP_FLAG_NO_HIERID },
	{ "light_right",	PLANE_POS_LIGHT_RIGHT,	VEHICLE_FLAG_POS | CLUMP_FLAG_NO_HIERID },
	{ NULL, 0, 0 }
};

static RwObjectNameIdAssocation bikeIds[] = {
	{ "chassis_dummy",	BIKE_CHASSIS,	0 },
	{ "forks_front",	BIKE_FORKS_FRONT,	0 },
	{ "forks_rear",		BIKE_FORKS_REAR,	0 },
	{ "wheel_front",	BIKE_WHEEL_FRONT,	0 },
	{ "wheel_rear",		BIKE_WHEEL_REAR,	0 },
	{ "mudguard",		BIKE_MUDGUARD,	0 },
	{ "handlebars",		BIKE_HANDLEBARS,	0 },
	{ "ped_frontseat",	CAR_POS_FRONTSEAT,	VEHICLE_FLAG_POS | CLUMP_FLAG_NO_HIERID },
	{ "ped_backseat",	CAR_POS_BACKSEAT,	VEHICLE_FLAG_POS | CLUMP_FLAG_NO_HIERID },
	{ "headlights",		CAR_POS_HEADLIGHTS,	VEHICLE_FLAG_POS | CLUMP_FLAG_NO_HIERID },
	{ "taillights",		CAR_POS_TAILLIGHTS,	VEHICLE_FLAG_POS | CLUMP_FLAG_NO_HIERID },
	{ "exhaust",		CAR_POS_EXHAUST,	VEHICLE_FLAG_POS | CLUMP_FLAG_NO_HIERID },
	{ "extra1",		0,	VEHICLE_FLAG_DRAWLAST | VEHICLE_FLAG_COMP | CLUMP_FLAG_NO_HIERID },
	{ "extra2",		0,	VEHICLE_FLAG_DRAWLAST | VEHICLE_FLAG_COMP | CLUMP_FLAG_NO_HIERID },
	{ "extra3",		0,	VEHICLE_FLAG_DRAWLAST | VEHICLE_FLAG_COMP | CLUMP_FLAG_NO_HIERID },
	{ "extra4",		0,	VEHICLE_FLAG_DRAWLAST | VEHICLE_FLAG_COMP | CLUMP_FLAG_NO_HIERID },
	{ "extra5",		0,	VEHICLE_FLAG_DRAWLAST | VEHICLE_FLAG_COMP | CLUMP_FLAG_NO_HIERID },
	{ "extra6",		0,	VEHICLE_FLAG_DRAWLAST | VEHICLE_FLAG_COMP | CLUMP_FLAG_NO_HIERID },
	{ NULL, 0, 0 }
};

RwObjectNameIdAssocation *VehicleModelInfo_ms_vehicleDescs[] = {
	carIds,
	boatIds,
	trainIds,
	heliIds,
	planeIds,
	bikeIds
};

bool gbBlackCars;
bool gbPinkCars;

#define SetRenderCB(atomic, which) VisibilityPlugins_SetAtomicRenderCallback(atomic, VisibilityPlugins_GetRenderCB(which))

void
VehicleModelInfo_Init(VehicleModelInfoC *self)
{
	int32 i;
	for(i = 0; i < NUM_VEHICLE_POSITIONS; i++){
		self->m_positions[i].x = 0.0f;
		self->m_positions[i].y = 0.0f;
		self->m_positions[i].z = 0.0f;
	}
	self->m_numColours = 0;
	self->m_animFile.index = -1;
}

void
VehicleModelInfo_DeleteRwObject(VehicleModelInfoC *self)
{
	int32 i;
	RwFrame *f;

	for(i = 0; i < self->m_numComps; i++){
		f = RpAtomicGetFrame(self->m_comps[i]);
		RpAtomicDestroy(self->m_comps[i]);
		RwFrameDestroy(f);
	}
	self->m_numComps = 0;
	ClumpModelInfo_DeleteRwObject(&self->clump);
}

// Clone one optional component onto the new clump
static void
AddComponent(VehicleModelInfoC *self, RpClump *clump, RwFrame *clumpframe, int32 comp)
{
	RpAtomic *atomic;
	RwFrame *f;
	if(comp != -1 && self->m_comps[comp]){
		atomic = RpAtomicClone(self->m_comps[comp]);
		f = RwFrameCreate();
		RwFrameTransform(f,
			RwFrameGetMatrix(RpAtomicGetFrame(self->m_comps[comp])),
			rwCOMBINEREPLACE);
		RpAtomicSetFrame(atomic, f);
		RpClumpAddAtomic(clump, atomic);
		RwFrameAddChild(clumpframe, f);
	}
}

RpClump *
VehicleModelInfo_CreateInstance(VehicleModelInfoC *self)
{
	RpClump *clump;
	RwFrame *clumpframe;
	int32 comp1, comp2;

	clump = ClumpModelInfo_CreateInstance(&self->clump);
	if(self->m_numComps != 0){
		clumpframe = RpClumpGetFrame(clump);

		comp1 = VehicleModelInfo_ChooseComponent(self);
		AddComponent(self, clump, clumpframe, comp1);
		VehicleModelInfo_ms_compsUsed[0] = comp1;

		comp2 = VehicleModelInfo_ChooseSecondComponent(self);
		AddComponent(self, clump, clumpframe, comp2);
		VehicleModelInfo_ms_compsUsed[1] = comp2;
	}else{
		VehicleModelInfo_ms_compsUsed[0] = -1;
		VehicleModelInfo_ms_compsUsed[1] = -1;
	}
	return clump;
}

void
VehicleModelInfo_SetClump(VehicleModelInfoC *self, RpClump *clump)
{
	ClumpModelInfo_SetClump(&self->clump, clump);
	VehicleModelInfo_SetAtomicRenderCallbacks(self);
	ClumpModelInfo_SetFrameIds(&self->clump, VehicleModelInfo_ms_vehicleDescs[self->m_vehicleType]);
	VehicleModelInfo_PreprocessHierarchy(self);
	VehicleModelInfo_FindEditableMaterialList(self);
	VehicleModelInfo_SetEnvironmentMap(self);
}

RwFrame*
VehicleModelInfo_CollapseFramesCB(RwFrame *frame, void *data)
{
	RwFrameForAllChildren(frame, VehicleModelInfo_CollapseFramesCB, data);
	RwFrameForAllObjects(frame, VehicleModelInfo_MoveObjectsCB, data);
	RwFrameDestroy(frame);
	return frame;
}

RwObject*
VehicleModelInfo_MoveObjectsCB(RwObject *object, void *data)
{
	RpAtomicSetFrame((RpAtomic*)object, (RwFrame*)data);
	return object;
}

RpAtomic*
VehicleModelInfo_HideDamagedAtomicCB(RpAtomic *atomic, void *data)
{
	if(strstr(GetFrameNodeName(RpAtomicGetFrame(atomic)), "_dam")){
		RpAtomicSetFlags(atomic, 0);
		VisibilityPlugins_SetAtomicFlag(atomic, ATOMIC_FLAG_DAM);
	}else if(strstr(GetFrameNodeName(RpAtomicGetFrame(atomic)), "_ok"))
		VisibilityPlugins_SetAtomicFlag(atomic, ATOMIC_FLAG_OK);
	return atomic;
}

RpAtomic*
VehicleModelInfo_HideAllComponentsAtomicCB(RpAtomic *atomic, void *data)
{
	if(VisibilityPlugins_GetAtomicId(atomic) & (uintptr)data)
		RpAtomicSetFlags(atomic, 0);
	else
		RpAtomicSetFlags(atomic, rpATOMICRENDER);
	return atomic;
}

RpMaterial*
VehicleModelInfo_HasAlphaMaterialCB(RpMaterial *material, void *data)
{
	if(RpMaterialGetColor(material)->alpha != 0xFF){
		*(bool*)data = true;
		return NULL;
	}
	return material;
}

// Whether any material of the atomic has alpha
static bool
AtomicHasAlpha(RpAtomic *atomic)
{
	bool alpha = false;
	RpGeometryForAllMaterials(RpAtomicGetGeometry(atomic), VehicleModelInfo_HasAlphaMaterialCB, &alpha);
	return alpha;
}

RpAtomic*
VehicleModelInfo_SetAtomicRendererCB(RpAtomic *atomic, void *data)
{
	RpClump *clump;
	char *name;
	bool alpha;

	clump = (RpClump*)data;
	name = GetFrameNodeName(RpAtomicGetFrame(atomic));
	alpha = AtomicHasAlpha(atomic);
	if(strstr(name, "_hi") || !General_faststrncmp(name, "extra", 5)) {
		if(alpha || strncmp(name, "windscreen", 10) == 0)
			SetRenderCB(atomic, VISCB_VEHICLE_HI_DETAIL_ALPHA);
		else
			SetRenderCB(atomic, VISCB_VEHICLE_HI_DETAIL);
	}else if(strstr(name, "_lo")){
		RpClumpRemoveAtomic(clump, atomic);
		RpAtomicDestroy(atomic);
		return atomic;		// BUG: nil in gta
	}else if(strstr(name, "_vlo"))
		SetRenderCB(atomic, VISCB_VEHICLE_REALLY_LOW_DETAIL);
	else
		VisibilityPlugins_SetAtomicRenderCallback(atomic, NULL);
	VehicleModelInfo_HideDamagedAtomicCB(atomic, NULL);
	return atomic;
}

RpAtomic*
VehicleModelInfo_SetAtomicRendererCB_BigVehicle(RpAtomic *atomic, void *data)
{
	char *name;
	bool alpha;

	name = GetFrameNodeName(RpAtomicGetFrame(atomic));
	alpha = AtomicHasAlpha(atomic);
	if(strstr(name, "_hi") || !General_faststrncmp(name, "extra", 5)) {
		if(alpha)
			SetRenderCB(atomic, VISCB_VEHICLE_HI_DETAIL_ALPHA_BIG);
		else
			SetRenderCB(atomic, VISCB_VEHICLE_HI_DETAIL_BIG);
	}else if(strstr(name, "_lo")){
		if(alpha)
			SetRenderCB(atomic, VISCB_VEHICLE_LOW_DETAIL_ALPHA_BIG);
		else
			SetRenderCB(atomic, VISCB_VEHICLE_LOW_DETAIL_BIG);
	}else if(strstr(name, "_vlo"))
		SetRenderCB(atomic, VISCB_VEHICLE_REALLY_LOW_DETAIL_BIG);
	else
		VisibilityPlugins_SetAtomicRenderCallback(atomic, NULL);
	VehicleModelInfo_HideDamagedAtomicCB(atomic, NULL);
	return atomic;
}

RpAtomic*
VehicleModelInfo_SetAtomicRendererCB_Train(RpAtomic *atomic, void *data)
{
	char *name;
	bool alpha;

	name = GetFrameNodeName(RpAtomicGetFrame(atomic));
	alpha = AtomicHasAlpha(atomic);
	if(strstr(name, "_hi")){
		if(alpha)
			SetRenderCB(atomic, VISCB_TRAIN_HI_DETAIL_ALPHA);
		else
			SetRenderCB(atomic, VISCB_TRAIN_HI_DETAIL);
	}else if(strstr(name, "_vlo"))
		SetRenderCB(atomic, VISCB_VEHICLE_REALLY_LOW_DETAIL_BIG);
	else
		VisibilityPlugins_SetAtomicRenderCallback(atomic, NULL);
	VehicleModelInfo_HideDamagedAtomicCB(atomic, NULL);
	return atomic;
}

RpAtomic*
VehicleModelInfo_SetAtomicRendererCB_Boat(RpAtomic *atomic, void *data)
{
	RpClump *clump;
	char *name;
	bool alpha;

	clump = (RpClump*)data;
	name = GetFrameNodeName(RpAtomicGetFrame(atomic));
	alpha = AtomicHasAlpha(atomic);
	if(strcmp(name, "boat_hi") == 0 || !General_faststrncmp(name, "extra", 5))
		SetRenderCB(atomic, VISCB_VEHICLE_HI_DETAIL_BOAT);
	else if(strstr(name, "_hi")){
		if(alpha)
			SetRenderCB(atomic, VISCB_VEHICLE_HI_DETAIL_ALPHA_BOAT);
		else
			SetRenderCB(atomic, VISCB_VEHICLE_HI_DETAIL);
	}else if(strstr(name, "_lo")){
		RpClumpRemoveAtomic(clump, atomic);
		RpAtomicDestroy(atomic);
		return atomic;		// BUG: not done by gta
	}else if(strstr(name, "_vlo"))
		SetRenderCB(atomic, VISCB_VEHICLE_LO_DETAIL_BOAT);
	else{
		if(alpha)
			SetRenderCB(atomic, VISCB_VEHICLE_HI_DETAIL_ALPHA_BOAT);
		else
			VisibilityPlugins_SetAtomicRenderCallback(atomic, NULL);
	}
	VehicleModelInfo_HideDamagedAtomicCB(atomic, NULL);
	return atomic;
}

RpAtomic*
VehicleModelInfo_SetAtomicRendererCB_Heli(RpAtomic *atomic, void *data)
{
	char *name;

	name = GetFrameNodeName(RpAtomicGetFrame(atomic));
	if(strncmp(name, "toprotor", 8) == 0)
		SetRenderCB(atomic, VISCB_VEHICLE_ROTOR_ALPHA);
	else if(strncmp(name, "rearrotor", 9) == 0)
		SetRenderCB(atomic, VISCB_VEHICLE_TAIL_ROTOR_ALPHA);
	else
		VisibilityPlugins_SetAtomicRenderCallback(atomic, NULL);
	return atomic;
}

RpAtomic*
VehicleModelInfo_SetAtomicRendererCB_RealHeli(RpAtomic *atomic, void *data)
{
	RpClump *clump;
	char *name;
	bool alpha;

	clump = (RpClump*)data;
	name = GetFrameNodeName(RpAtomicGetFrame(atomic));
	alpha = AtomicHasAlpha(atomic);
	if(strncmp(name, "toprotor", 8) == 0)
		SetRenderCB(atomic, VISCB_VEHICLE_ROTOR_ALPHA);
	else if(strncmp(name, "rearrotor", 9) == 0)
		SetRenderCB(atomic, VISCB_VEHICLE_TAIL_ROTOR_ALPHA);
	else if(strstr(name, "_hi") || !General_faststrncmp(name, "extra", 5)) {
		if(alpha || strncmp(name, "windscreen", 10) == 0)
			SetRenderCB(atomic, VISCB_VEHICLE_HI_DETAIL_ALPHA);
		else
			SetRenderCB(atomic, VISCB_VEHICLE_HI_DETAIL);
	}else if(strstr(name, "_lo")){
		RpClumpRemoveAtomic(clump, atomic);
		RpAtomicDestroy(atomic);
		return atomic;		// BUG: nil in gta
	}else if(strstr(name, "_vlo"))
		SetRenderCB(atomic, VISCB_VEHICLE_REALLY_LOW_DETAIL);
	else
		VisibilityPlugins_SetAtomicRenderCallback(atomic, NULL);
	VehicleModelInfo_HideDamagedAtomicCB(atomic, NULL);
	return atomic;
}

void
VehicleModelInfo_SetAtomicRenderCallbacks(VehicleModelInfoC *self)
{
	RpClump *clump = self->clump.m_clump;
#ifdef GTA_TRAIN
	if(self->m_vehicleType == VEHICLE_TYPE_TRAIN)
		RpClumpForAllAtomics(clump, VehicleModelInfo_SetAtomicRendererCB_Train, NULL);
	else
#endif
	if(self->m_vehicleType == VEHICLE_TYPE_HELI)
		RpClumpForAllAtomics(clump, VehicleModelInfo_SetAtomicRendererCB_Heli, NULL);
	else if(self->m_vehicleType == VEHICLE_TYPE_PLANE)
		RpClumpForAllAtomics(clump, VehicleModelInfo_SetAtomicRendererCB_BigVehicle, NULL);
	else if(self->m_vehicleType == VEHICLE_TYPE_BOAT)
		RpClumpForAllAtomics(clump, VehicleModelInfo_SetAtomicRendererCB_Boat, clump);
	else if(mod_HandlingManager.HandlingData[self->m_handlingId].Flags & HANDLING_IS_HELI)
		RpClumpForAllAtomics(clump, VehicleModelInfo_SetAtomicRendererCB_RealHeli, clump);
	else
		RpClumpForAllAtomics(clump, VehicleModelInfo_SetAtomicRendererCB, clump);
}

RwObject*
VehicleModelInfo_SetAtomicFlagCB(RwObject *object, void *data)
{
	RpAtomic *atomic = (RpAtomic*)object;
	assert(RwObjectGetType(object) == rpATOMIC);
	VisibilityPlugins_SetAtomicFlag(atomic, (int)(uintptr)data);
	return object;
}

RwObject*
VehicleModelInfo_ClearAtomicFlagCB(RwObject *object, void *data)
{
	RpAtomic *atomic = (RpAtomic*)object;
	assert(RwObjectGetType(object) == rpATOMIC);
	VisibilityPlugins_ClearAtomicFlag(atomic, (int)(uintptr)data);
	return object;
}

static RwObject*
GetOkAndDamagedAtomicCB(RwObject *object, void *data)
{
	RpAtomic *atomic = (RpAtomic*)object;
	if(VisibilityPlugins_GetAtomicId(atomic) & ATOMIC_FLAG_OK)
		((RpAtomic**)data)[0] = atomic;
	else if(VisibilityPlugins_GetAtomicId(atomic) & ATOMIC_FLAG_DAM)
		((RpAtomic**)data)[1] = atomic;
	return object;
}

void
VehicleModelInfo_PreprocessHierarchy(VehicleModelInfoC *self)
{
	int32 i;
	RwObjectNameIdAssocation *desc;
	RwFrame *f;
	RpAtomic *atomic;
	RwV3d *rwvec;
	RpClump *clump = self->clump.m_clump;

	desc = VehicleModelInfo_ms_vehicleDescs[self->m_vehicleType];
	self->m_numDoors = 0;
	self->m_numComps = 0;

	for(i = 0; desc[i].name; i++){
		RwObjectNameAssociation assoc;

		if((desc[i].flags & (VEHICLE_FLAG_COMP|VEHICLE_FLAG_POS)) == 0)
			continue;
		assoc.frame = NULL;
		assoc.name = desc[i].name;
		RwFrameForAllChildren(RpClumpGetFrame(clump),
			ClumpModelInfo_FindFrameFromNameWithoutIdCB, &assoc);
		if(assoc.frame == NULL)
			continue;

		if(desc[i].flags & VEHICLE_FLAG_DOOR)
			self->m_numDoors++;

		if(desc[i].flags & VEHICLE_FLAG_POS){
			f = assoc.frame;
			rwvec = (RwV3d*)&self->m_positions[desc[i].hierId];
			*rwvec = *RwMatrixGetPos(RwFrameGetMatrix(f));
			for(f = RwFrameGetParent(f); f; f = RwFrameGetParent(f))
				RwV3dTransformPoints(rwvec, rwvec, 1, RwFrameGetMatrix(f));
			RwFrameDestroy(assoc.frame);
		}else{
			atomic = (RpAtomic*)GetFirstObject(assoc.frame);
			RpClumpRemoveAtomic(clump, atomic);
			RwFrameRemoveChild(assoc.frame);
			VehicleModelInfo_SetVehicleComponentFlags(self, assoc.frame, desc[i].flags);
			self->m_comps[self->m_numComps++] = atomic;
		}
	}

	for(i = 0; desc[i].name; i++){
		RwObjectIdAssociation assoc;

		if(desc[i].flags & (VEHICLE_FLAG_COMP|VEHICLE_FLAG_POS))
			continue;
		assoc.frame = NULL;
		assoc.id = desc[i].hierId;
		RwFrameForAllChildren(RpClumpGetFrame(clump),
			ClumpModelInfo_FindFrameFromIdCB, &assoc);
		if(assoc.frame == NULL)
			continue;

		if(desc[i].flags & VEHICLE_FLAG_DOOR)
			self->m_numDoors++;

		if(desc[i].flags & VEHICLE_FLAG_COLLAPSE){
			RpAtomic *okdam[2] = { NULL, NULL };
			RwFrameForAllChildren(assoc.frame, VehicleModelInfo_CollapseFramesCB, assoc.frame);
			RwFrameUpdateObjects(assoc.frame);
			RwFrameForAllObjects(assoc.frame, GetOkAndDamagedAtomicCB, okdam);
			if(okdam[0] && okdam[1])
				RpAtomicSetRenderCallBack(okdam[1], RpAtomicGetRenderCallBack(okdam[0]));
		}

		VehicleModelInfo_SetVehicleComponentFlags(self, assoc.frame, desc[i].flags);

		if(desc[i].flags & VEHICLE_FLAG_ADD_WHEEL){
			if(self->m_wheelId == -1)
				RwFrameDestroy(assoc.frame);
			else{
				RwV3d scale;
				atomic = (RpAtomic*)ModelInfo_CreateInstance(ModelRegistry_Get(self->m_wheelId));
				RwFrameDestroy(RpAtomicGetFrame(atomic));
				RpAtomicSetFrame(atomic, assoc.frame);
				RpClumpAddAtomic(clump, atomic);
				SetRenderCB(atomic, VISCB_WHEEL_ATOMIC);
				scale.x = self->m_wheelScale;
				scale.y = self->m_wheelScale;
				scale.z = self->m_wheelScale;
				RwFrameScale(assoc.frame, &scale, rwCOMBINEPRECONCAT);
			}
		}
	}
}

void
VehicleModelInfo_SetVehicleComponentFlags(VehicleModelInfoC *self, RwFrame *frame, uint32 flags)
{
	tHandlingData *handling;

	handling = &mod_HandlingManager.HandlingData[self->m_handlingId];

#define SETFLAGS(f) RwFrameForAllObjects(frame, VehicleModelInfo_SetAtomicFlagCB, (void*)(uintptr)(f))

	if(flags & VEHICLE_FLAG_WINDSCREEN){
		if((void*)self == ModelRegistry_Get(MI_RHINO))
			return;
		SETFLAGS(ATOMIC_FLAG_WINDSCREEN);
	}

	if(flags & VEHICLE_FLAG_ANGLECULL)
		SETFLAGS(ATOMIC_FLAG_ANGLECULL);

	if(flags & VEHICLE_FLAG_FRONT)
		SETFLAGS(ATOMIC_FLAG_FRONT);
	else if(flags & VEHICLE_FLAG_REAR && (handling->Flags & HANDLING_IS_VAN || (flags & (VEHICLE_FLAG_LEFT|VEHICLE_FLAG_RIGHT)) == 0))
		SETFLAGS(ATOMIC_FLAG_REAR);
	else if(flags & VEHICLE_FLAG_LEFT)
		SETFLAGS(ATOMIC_FLAG_LEFT);
	else if(flags & VEHICLE_FLAG_RIGHT)
		SETFLAGS(ATOMIC_FLAG_RIGHT);

	if(flags & VEHICLE_FLAG_REARDOOR)
		SETFLAGS(ATOMIC_FLAG_REARDOOR);
	else if(flags & VEHICLE_FLAG_FRONTDOOR)
		SETFLAGS(ATOMIC_FLAG_FRONTDOOR);

	if(flags & VEHICLE_FLAG_DRAWLAST)
		SETFLAGS(ATOMIC_FLAG_DRAWLAST);
#undef SETFLAGS
}

static int32 wheelIds[] = { CAR_WHEEL_LF, CAR_WHEEL_LB, CAR_WHEEL_RF, CAR_WHEEL_RB };

void
VehicleModelInfo_GetWheelPosn(VehicleModelInfoC *self, int32 n, CVector *pos)
{
	RwMatrix *m = RwFrameGetMatrix(ClumpModelInfo_GetFrameFromId(self->clump.m_clump, wheelIds[n]));
	pos->x = RwMatrixGetPos(m)->x;
	pos->y = RwMatrixGetPos(m)->y;
	pos->z = RwMatrixGetPos(m)->z;
}

static bool
IsRaining(void)
{
	// Rule 2 is only valid while it is raining or about to rain
	return Weather_OldWeatherType == WEATHER_RAINY ||
	       Weather_NewWeatherType == WEATHER_RAINY;
}

int32
VehicleModelInfo_ChooseComponent(VehicleModelInfoC *self)
{
	return VehicleComp_ChooseFirst(VehicleModelInfo_ms_compsToUse, self->m_compRules, self->m_numComps, IsRaining());
}

int32
VehicleModelInfo_ChooseSecondComponent(VehicleModelInfoC *self)
{
	return VehicleComp_ChooseSecond(VehicleModelInfo_ms_compsToUse, self->m_compRules, self->m_numComps, IsRaining());
}

typedef struct editableMatCBData
{
	VehicleModelInfoC *vehicle;
	int32 numMats1;
	int32 numMats2;
} editableMatCBData;

RpMaterial*
VehicleModelInfo_GetEditableMaterialListMaterialCB(RpMaterial *material, void *data)
{
	RwRGBA white = { 255, 255, 255, 255 };
	const RwRGBA *col;
	editableMatCBData *cbdata;

	cbdata = (editableMatCBData*)data;
	col = RpMaterialGetColor(material);
	if(col->red == 0x3C && col->green == 0xFF && col->blue == 0){
		cbdata->vehicle->m_materials1[cbdata->numMats1++] = material;
		RpMaterialSetColor(material, &white);
	}else if(col->red == 0xFF && col->green == 0 && col->blue == 0xAF){
		cbdata->vehicle->m_materials2[cbdata->numMats2++] = material;
		RpMaterialSetColor(material, &white);
	}
	return material;
}

RpAtomic*
VehicleModelInfo_GetEditableMaterialListAtomicCB(RpAtomic *atomic, void *data)
{
	RpGeometryForAllMaterials(RpAtomicGetGeometry(atomic), VehicleModelInfo_GetEditableMaterialListMaterialCB, data);
	return atomic;
}

static int maxFirstMaterials;
static int maxSecondMaterials;

void
VehicleModelInfo_FindEditableMaterialList(VehicleModelInfoC *self)
{
	editableMatCBData cbdata;
	int32 i;

	cbdata.vehicle = self;
	cbdata.numMats1 = 0;
	cbdata.numMats2 = 0;
	RpClumpForAllAtomics(self->clump.m_clump, VehicleModelInfo_GetEditableMaterialListAtomicCB, &cbdata);
	for(i = 0; i < self->m_numComps; i++)
		VehicleModelInfo_GetEditableMaterialListAtomicCB(self->m_comps[i], &cbdata);
	self->m_materials1[cbdata.numMats1] = NULL;
	self->m_materials2[cbdata.numMats2] = NULL;
	maxFirstMaterials = General_MaxInt(maxFirstMaterials, cbdata.numMats1);
	maxSecondMaterials = General_MaxInt(maxSecondMaterials, cbdata.numMats2);
	self->m_currentColour1 = (uint8)-1;
	self->m_currentColour2 = (uint8)-1;
}

// Give the materials of one colour slot the table colour
static void
SetMaterialsColour(RpMaterial **matp, uint8 c)
{
	RwRGBA col, *colp;
	col = VehicleModelInfo_ms_vehicleColourTable[c];
	for(; *matp; matp++){
		colp = (RwRGBA*)RpMaterialGetColor(*matp);	// get rid of const
		colp->red = col.red;
		colp->green = col.green;
		colp->blue = col.blue;
	}
}

void
VehicleModelInfo_SetVehicleColour(VehicleModelInfoC *self, uint8 c1, uint8 c2)
{
	if(c1 != self->m_currentColour1){
		SetMaterialsColour(self->m_materials1, c1);
		self->m_currentColour1 = c1;
	}

	if(c2 != self->m_currentColour2){
		SetMaterialsColour(self->m_materials2, c2);
		self->m_currentColour2 = c2;
	}
}

void
VehicleModelInfo_ChooseVehicleColour(VehicleModelInfoC *self, uint8 *col1, uint8 *col2)
{
	if(self->m_numColours == 0 || gbBlackCars){
		*col1 = 0;
		*col2 = 0;
	}else if(gbPinkCars){
		*col1 = 68;
		*col2 = 68;
	}else{
		self->m_lastColorVariation = (self->m_lastColorVariation+1) % self->m_numColours;
		*col1 = self->m_colours1[self->m_lastColorVariation];
		*col2 = self->m_colours2[self->m_lastColorVariation];
		if(self->m_numColours > 1){
			CVehicle *veh = FindPlayerVehicle();
			if(veh && ModelRegistry_Get(Entity_GetData(Vehicle_AsEntity(veh))->m_modelIndex) == (void*)self &&
			   Vehicle_GetData(veh)->m_currentColour1 == *col1 &&
			   Vehicle_GetData(veh)->m_currentColour2 == *col2){
				self->m_lastColorVariation = (self->m_lastColorVariation+1) % self->m_numColours;
				*col1 = self->m_colours1[self->m_lastColorVariation];
				*col2 = self->m_colours2[self->m_lastColorVariation];
			}
		}
	}
}

void
VehicleModelInfo_AvoidSameVehicleColour(VehicleModelInfoC *self, uint8 *col1, uint8 *col2)
{
	int i, n;

	if(gbBlackCars){
		*col1 = 0;
		*col2 = 0;
	}else if(gbPinkCars){
		*col1 = 68;
		*col2 = 68;
	}else{
		if(self->m_numColours > 1)
			for(i = 0; i < 8; i++){
				if(*col1 != self->m_lastColour1 || *col2 != self->m_lastColour2)
					break;
				n = General_GetRandomNumberInRangeInt(0, self->m_numColours);
				*col1 = self->m_colours1[n];
				*col2 = self->m_colours2[n];
			}
		self->m_lastColour1 = *col1;
		self->m_lastColour2 = *col2;
	}
}

// unused
RwTexture*
CreateCarColourTexture(uint8 r, uint8 g, uint8 b)
{
	RwImage *img;
	RwRaster *ras;
	RwTexture *tex;
	RwUInt8 *pixels;
	RwInt32 width, height, depth, format;
	int i;

	img = RwImageCreate(2, 2, 32);
	pixels = (RwUInt8*)RwMalloc(2*2*4);
	for(i = 0; i < 4; i++){
		pixels[i*4 + 0] = r;
		pixels[i*4 + 1] = g;
		pixels[i*4 + 2] = b;
		pixels[i*4 + 3] = 0xFF;
	}
	RwImageSetPixels(img, pixels);
	RwImageSetStride(img, 8);
	RwImageSetPalette(img, NULL);
	RwImageFindRasterFormat(img, rwRASTERTYPETEXTURE, &width, &height, &depth, &format);
	ras = RwRasterCreate(width, height, depth, format);
	RwRasterSetFromImage(ras, img);
	RwImageDestroy(img);
	RwFree(pixels);
	tex = RwTextureCreate(ras);
	RwTextureGetName(tex)[0] = '@';
	return tex;
}

void
VehicleModelInfo_LoadVehicleColours(void)
{
	int fd;
	int i;
	char line[1024];
	int start, end;
	int section, numCols;
	enum {
		NONE,
		COLOURS,
		CARS
	};
	int r, g, b;
	char name[64];
	int colors[16];
	int n;

	FileMgr_ChangeDir("\\DATA\\");
	fd = FileMgr_OpenFile("CARCOLS.DAT", "r");
	FileMgr_ChangeDir("\\");

	for(i = 0; i < 256; i++)
		VehicleModelInfo_ms_colourTextureTable[i] = NULL;

	section = 0;
	numCols = 0;
	while(FileMgr_ReadLine(fd, line, sizeof(line))){
		// find first valid character in line
		for(start = 0; ; start++)
			if(line[start] > ' ' || line[start] == '\0' || line[start] == '\n')
				break;
		// find end of line
		for(end = start; ; end++){
			if(line[end] == '\0' || line[end] == '\n')
				break;
			if(line[end] == ',' || line[end] == '\r')
				line[end] = ' ';
		}
		line[end] = '\0';

		// empty line
		if(line[start] == '#' || line[start] == '\0')
			continue;

		if(section == NONE){
			if(line[start] == 'c' && line[start + 1] == 'o' && line[start + 2] == 'l')
				section = COLOURS;
			if(line[start] == 'c' && line[start + 1] == 'a' && line[start + 2] == 'r')
				section = CARS;
		}else if(line[start] == 'e' && line[start + 1] == 'n' && line[start + 2] == 'd'){
			section = NONE;
		}else if(section == COLOURS){
			sscanf(&line[start],	// BUG: games doesn't add start
				"%d %d %d", &r, &g, &b);
			VehicleModelInfo_ms_vehicleColourTable[numCols].red = r;
			VehicleModelInfo_ms_vehicleColourTable[numCols].green = g;
			VehicleModelInfo_ms_vehicleColourTable[numCols].blue = b;
			VehicleModelInfo_ms_vehicleColourTable[numCols].alpha = 0xFF;
			numCols++;
		}else if(section == CARS){
			VehicleModelInfoC *mi;
			n = sscanf(&line[start],	// BUG: games doesn't add start
				"%s %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d",
				name,
				&colors[0], &colors[1],
				&colors[2], &colors[3],
				&colors[4], &colors[5],
				&colors[6], &colors[7],
				&colors[8], &colors[9],
				&colors[10], &colors[11],
				&colors[12], &colors[13],
				&colors[14], &colors[15]);
			mi = (VehicleModelInfoC*)ModelRegistry_Find(name, 0, MODELINFOSIZE-1, NULL);
			assert(mi);
			mi->m_numColours = (n-1)/2;
			for(i = 0; i < mi->m_numColours; i++){
				mi->m_colours1[i] = colors[i*2 + 0];
				mi->m_colours2[i] = colors[i*2 + 1];
			}
		}
	}

	FileMgr_CloseFile(fd);
}

void
VehicleModelInfo_DeleteVehicleColourTextures(void)
{
	int i;

	for(i = 0; i < 256; i++){
		if(VehicleModelInfo_ms_colourTextureTable[i]){
			RwTextureDestroy(VehicleModelInfo_ms_colourTextureTable[i]);
			VehicleModelInfo_ms_colourTextureTable[i] = NULL;
		}
	}
}

RpMaterial*
VehicleModelInfo_GetMatFXEffectMaterialCB(RpMaterial *material, void *data)
{
	if(RpMatFXMaterialGetEffects(material) == rpMATFXEFFECTNULL)
		return material;
	*(int*)data = RpMatFXMaterialGetEffects(material);
	return NULL;
}

RpMaterial*
VehicleModelInfo_SetDefaultEnvironmentMapCB(RpMaterial *material, void *data)
{
	if(RpMatFXMaterialGetEffects(material) == rpMATFXEFFECTENVMAP){
		RpMatFXMaterialSetEnvMapFrame(material, pMatFxIdentityFrame);
		if(RpMaterialGetTexture(material) == NULL)
			RpMaterialSetTexture(material, gpWhiteTexture);
		RpMatFXMaterialSetEffects(material, rpMATFXEFFECTENVMAP);
#ifndef PS2_MATFX
		{
			float coef = RpMatFXMaterialGetEnvMapCoefficient(material);
			coef *= 0.25f;	// Tone down a bit for PC
			RpMatFXMaterialSetEnvMapCoefficient(material, coef);
		}
#endif
	}
	return material;
}

RpAtomic*
VehicleModelInfo_SetEnvironmentMapCB(RpAtomic *atomic, void *data)
{
	int fx;
	RpGeometry *geo;

	geo = RpAtomicGetGeometry(atomic);
	fx = rpMATFXEFFECTNULL;
	RpGeometryForAllMaterials(geo, VehicleModelInfo_GetMatFXEffectMaterialCB, &fx);
	if(fx != rpMATFXEFFECTNULL){
		RpMatFXAtomicEnableEffects(atomic);
		RpGeometryForAllMaterials(geo, VehicleModelInfo_SetDefaultEnvironmentMapCB, data);
	}
	return atomic;
}

void
VehicleModelInfo_SetEnvironmentMap(VehicleModelInfoC *self)
{
	SimpleModelInfoC *wheelmi;
	int32 i;

	if(pMatFxIdentityFrame == NULL){
		RwV3d axis = { 1.0f, 0.0f, 0.0f };
		pMatFxIdentityFrame = RwFrameCreate();
		RwMatrixRotate(RwFrameGetMatrix(pMatFxIdentityFrame), &axis, 60.0f, rwCOMBINEREPLACE);
		RwFrameUpdateObjects(pMatFxIdentityFrame);
		RwFrameGetLTM(pMatFxIdentityFrame);
	}

	RpClumpForAllAtomics(self->clump.m_clump, VehicleModelInfo_SetEnvironmentMapCB, NULL);
	if(self->m_wheelId != -1){
		wheelmi = (SimpleModelInfoC*)ModelRegistry_Get(self->m_wheelId);
		for(i = 0; i < wheelmi->simple.m_numAtomics; i++)
			VehicleModelInfo_SetEnvironmentMapCB((RpAtomic*)wheelmi->simple.m_atomics[i], NULL);
	}

#ifdef EXTENDED_PIPELINES
	// Route vehicle atomics through the software renderer and preserve Neo vehicle effects
#ifdef REVC_SOFTWARE_POLYGONS
	SoftwarePolygons_AttachVehicleClump(self->clump.m_clump);
	// Register standalone wheel model atomics for the same software vehicle effects
	if(self->m_wheelId != -1){
		wheelmi = (SimpleModelInfoC*)ModelRegistry_Get(self->m_wheelId);
		for(i = 0; i < wheelmi->simple.m_numAtomics; i++)
			SoftwarePolygons_AttachVehicleAtomic((void*)wheelmi->simple.m_atomics[i]);
	}
#else
	CustomPipes_AttachVehiclePipeClump(self->clump.m_clump);
#endif
#endif
}

void
VehicleModelInfo_LoadEnvironmentMaps(void)
{
	int32 txdslot;

	txdslot = TxdStore_FindTxdSlot("particle");
	TxdStore_PushCurrentTxd();
	TxdStore_SetCurrentTxd(txdslot);
	if(gpWhiteTexture == NULL){
		gpWhiteTexture = RwTextureRead("white", NULL);
		RwTextureGetName(gpWhiteTexture)[0] = '@';
		RwTextureSetFilterMode(gpWhiteTexture, rwFILTERLINEAR);
	}
	TxdStore_PopCurrentTxd();
}

void
VehicleModelInfo_ShutdownEnvironmentMaps(void)
{
	RwTextureDestroy(gpWhiteTexture);
	gpWhiteTexture = NULL;
	RwFrameDestroy(pMatFxIdentityFrame);
	pMatFxIdentityFrame = NULL;
}

int
VehicleModelInfo_GetMaximumNumberOfPassengersFromNumberOfDoors(int id)
{
	int n;

	if(id == MI_TRAIN)
		n = 3;
	else if(id == MI_FIRETRUCK)
		n = 2;
	else if(id == MI_HUNTER)
		n = 1;
	else
		n = ((VehicleModelInfoC*)ModelRegistry_Get(id))->m_numDoors;

	if(n == 0)
		return id == MI_RCBANDIT || id == MI_PIZZABOY || id == MI_BAGGAGE ? 0 : 1;

	if(id == MI_COACH)
		return 8;

	return n - 1;
}

char *
VehicleModelInfo_GetGameName(int16 model)
{
	return ((VehicleModelInfoC*)ModelRegistry_Get(model))->m_gameName;
}

void
VehicleModelInfo_GetPosition(int16 model, int32 index, CVector *out)
{
	*out = ((VehicleModelInfoC*)ModelRegistry_Get(model))->m_positions[index];
}
//- rouz edit (Claude)
