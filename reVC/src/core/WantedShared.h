//+ rouz edit (ChatGPT)
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "config.h"
#include "AudioCrimes.h"
typedef struct CVector CVector;typedef struct CPed CPed;typedef struct CVehicle CVehicle;typedef struct CCopPed CCopPed;
typedef AudioCrimePosition WantedVector;
typedef struct WantedPositionRef {const WantedVector *plain;const CVector *native;} WantedPositionRef;
//- rouz edit (ChatGPT)
