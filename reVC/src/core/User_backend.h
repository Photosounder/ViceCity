//+ rouz edit (ChatGPT)
#pragma once
typedef struct CVehicle CVehicle;
#include <stdint.h>
#include <stdbool.h>
#include "User.h"
#include "Zones.h"
ZonesPosition UserDisplay_BackendPlayerPosition(void);
void UserDisplay_BackendSetZoneName(uint16_t *name);
uint16_t **UserDisplay_BackendLastZoneName(void);
uint32_t *UserDisplay_BackendZoneState(void);
bool UserDisplay_BackendInVehicle(void);
CVehicle *UserDisplay_BackendVehicle(void);
CVehicle *UserDisplay_BackendShortCutTaxi(void);
int16_t UserDisplay_BackendModelIndex(const CVehicle *vehicle);
char *UserDisplay_BackendGameName(int16_t model);
void UserDisplay_BackendSetVehicleName(uint16_t *name);
//- rouz edit (ChatGPT)
