//+ rouz edit (ChatGPT)
#pragma once
#include <stdint.h>
typedef union ModelAnimFile {
    int32_t index;
    char *name;
} ModelAnimFile;
void ModelAnimFile_Set(ModelAnimFile *anim,const char *file);
void ModelAnimFile_Convert(ModelAnimFile *anim);
//- rouz edit (ChatGPT)
