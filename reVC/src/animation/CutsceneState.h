//+ rouz edit (ChatGPT)
#pragma once
#include <stdbool.h>
extern bool Cutscene_running;
extern bool Cutscene_processing;
static inline bool Cutscene_IsRunning(void)
{
    // Read the live cutscene running flag
    return Cutscene_running;
}
static inline bool Cutscene_IsProcessing(void)
{
    // Read the live cutscene processing flag
    return Cutscene_processing;
}
static inline void Cutscene_StartProcessing(void)
{
    // Set the original processing flag
    Cutscene_processing = true;
}
//- rouz edit (ChatGPT)
