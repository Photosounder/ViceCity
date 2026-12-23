//+ rouz edit (ChatGPT)
#pragma once
#ifdef TIMEBARS
#include "timebars_state.h"
void tbDisplay(void);
#else
#define tbInit()
#define tbStartTimer(a, b)
#define tbEndTimer(a)
#define tbDisplay()
#endif
//- rouz edit (ChatGPT)
