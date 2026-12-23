//+ rouz edit (ChatGPT)
#pragma once
#include <stddef.h>
void *PedData_BackendAllocate(size_t size);
void PedData_BackendFree(void *memory);
void PedData_BackendDebug(const char *message);
void PedData_BackendUnknownType(void);
//- rouz edit (ChatGPT)
