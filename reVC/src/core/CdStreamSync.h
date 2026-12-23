//+ rouz edit (ChatGPT)
#pragma once
#include "config.h"
#include <stdbool.h>
#include <stdint.h>
int32_t CdStreamSync(int32_t channel);
#ifdef FLUSHABLE_STREAMING
extern bool flushStream[MAX_CDCHANNELS];
#endif
//- rouz edit (ChatGPT)
