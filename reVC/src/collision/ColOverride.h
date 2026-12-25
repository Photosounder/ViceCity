//+ rouz edit (Claude)
#pragma once
// Collision model overrides: a model_override\<model name>.col file in the game directory replaces
// the collision model of that name whenever the .col archives are parsed (see ColOverride.c)
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
const uint8_t *ColOverride_Find(const char *modelname);
#ifdef __cplusplus
}
#endif
//- rouz edit (Claude)
