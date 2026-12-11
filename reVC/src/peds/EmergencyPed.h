//+ rouz edit (ChatGPT)
#pragma once
#ifndef __cplusplus // rouz edit (Claude)
typedef struct CAccident CAccident;
typedef struct CFire CFire;
#endif // rouz edit (Claude)

#include "Ped.h"

struct CAccident;
struct CFire;

enum EmergencyPedState
{
	EMERGENCY_PED_READY = 0x0,
	EMERGENCY_PED_DETERMINE_NEXT_STATE = 0x1, // you can set that anytime you want
	EMERGENCY_PED_START_CPR = 0x2,
	EMERGENCY_PED_FLAG_4 = 0x4, // unused
	EMERGENCY_PED_FLAG_8 = 0x8, // unused
	EMERGENCY_PED_FACE_TO_PATIENT = 0x10, // for CPR
	EMERGENCY_PED_PERFORM_CPR = 0x20,
	EMERGENCY_PED_STOP_CPR = 0x40,
	EMERGENCY_PED_STAND_STILL = 0x80, // waiting colleagues for medics, "extinguishing" fire for firemen
	EMERGENCY_PED_STOP = 0x100,
};
#ifndef __cplusplus // rouz edit (Claude)
typedef enum EmergencyPedState EmergencyPedState;
#endif // rouz edit (Claude)

//+ rouz edit (Claude)
// The emergency ped's own members, after those of CPed
typedef struct CEmergencyPedData {
	CPed *m_pRevivedPed;
	EmergencyPedState m_nEmergencyPedState;
	CAccident *m_pAttendedAccident;
	CFire *m_pAttendedFire;
	bool m_bStartedToCPR; // set but unused
	int32 field_1360; // set to 0 but unused
} CEmergencyPedData;

// CEmergencyPed's implementation, in EmergencyPed.c
#ifdef __cplusplus
extern "C" {
#endif
void EmergencyPed_Init(CPed *ped, uint32 type);
void EmergencyPed_ProcessControl(CPed *ped);
#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
class CEmergencyPed : public CPed, public CEmergencyPedData
{
public:
	CEmergencyPed(uint32 type) : CPed(type) { m_entClass = ENTCLASS_EMERGENCYPED; EmergencyPed_Init(this, type); }
	~CEmergencyPed() { m_entClass = ENTCLASS_EMERGENCYPED; }
	void ProcessControl_Impl(void) { EmergencyPed_ProcessControl(this); }
};
#endif
//- rouz edit (Claude)
//VALIDATE_SIZE(CEmergencyPed, 0x554);
//- rouz edit (ChatGPT)
