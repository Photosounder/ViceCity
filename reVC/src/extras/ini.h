/*
 * The MIT License (MIT)
 * Copyright (c) 2018 Danijel Durakovic
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of
 * this software and associated documentation files (the "Software"), to deal in
 * the Software without restriction, including without limitation the rights to
 * use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
 * of the Software, and to permit persons to whom the Software is furnished to do
 * so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
 * FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
 * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
 * IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 */

//+ rouz edit (Claude)
// C port of mINI v0.9.10 (case sensitive, no pretty printing), formerly a C++ header-only library
// Same file format, same reading and same lazy writing that preserves comments and formatting
#ifndef MINI_INI_H_
#define MINI_INI_H_

#include <stdbool.h>

typedef struct IniKeyValue
{
	char *key;
	char *value;
} IniKeyValue;

typedef struct IniSection
{
	char *name;
	IniKeyValue *items;
	int count, capacity;
} IniSection;

// Sections and keys in insertion order, a zero-initialised IniStructure is empty
typedef struct IniStructure
{
	IniSection *sections;
	int count, capacity;
} IniStructure;

// Clears data and reads the file into it, false if the file can't be opened
bool Ini_Read(IniStructure *data, const char *filename);
// Updates the file with data, keeping its comments and layout, or generates it if it doesn't exist
bool Ini_Write(const IniStructure *data, const char *filename);
// Overwrites the file with data
bool Ini_Generate(const IniStructure *data, const char *filename);
void Ini_Clear(IniStructure *data);
// The value of a key, or NULL if the section or the key don't exist
const char *Ini_Get(const IniStructure *data, const char *section, const char *key);
// Sets a value, creating the section and the key if needed
void Ini_Set(IniStructure *data, const char *section, const char *key, const char *value);
bool Ini_Remove(IniStructure *data, const char *section, const char *key);
// The number of keys in a section, 0 if it doesn't exist
int Ini_SectionSize(const IniStructure *data, const char *section);

#endif // MINI_INI_H_
//- rouz edit (Claude)
