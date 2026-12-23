//+ rouz edit (ChatGPT)
#pragma once
#include <stddef.h>
void *AnimSequence_BackendAllocate(size_t bytes);
void AnimSequence_BackendFree(void *memory);
void AnimSequence_BackendPushAnimation(void);
void AnimSequence_BackendPopMemory(void);
void AnimSequence_BackendRegister(void **memory);
void *AnimSequence_BackendMoveMemory(void *memory);
//- rouz edit (ChatGPT)
