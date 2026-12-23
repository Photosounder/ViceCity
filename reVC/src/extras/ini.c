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
// C port of mINI v0.9.10 (formerly the C++ ini.h), case sensitive and without pretty printing as reVC used it
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "ini.h"

static const char *const whitespaceDelimiters = " \t\n\r\f\v";
#ifdef _WIN32
static const char *const endl = "\r\n";
#else
static const char *const endl = "\n";
#endif

enum { PDATA_NONE, PDATA_COMMENT, PDATA_SECTION, PDATA_KEYVALUE, PDATA_UNKNOWN };

// Growable array of owned strings
typedef struct IniLines
{
	char **lines;
	int count, capacity;
} IniLines;

static char *
dupRange(const char *s, size_t n)
{
	char *d = (char*)malloc(n + 1);
	memcpy(d, s, n);
	d[n] = '\0';
	return d;
}

static char *
dupStr(const char *s)
{
	return dupRange(s, strlen(s));
}

static bool
isWhitespace(char c)
{
	return c != '\0' && strchr(whitespaceDelimiters, c) != NULL;
}

// Copy of s without leading and trailing whitespace
static char *
trimDup(const char *s)
{
	size_t start = 0, end = strlen(s);
	while(end > 0 && isWhitespace(s[end-1]))
		end--;
	while(start < end && isWhitespace(s[start]))
		start++;
	return dupRange(s + start, end - start);
}

// Copy of s with every occurrence of a replaced by b
static char *
replaceDup(const char *s, const char *a, const char *b)
{
	size_t la = strlen(a), lb = strlen(b), n = 0, i, o;
	const char *p;
	char *d;

	// Count the occurrences to size the output
	for(p = strstr(s, a); p; p = strstr(p + la, a))
		n++;
	d = (char*)malloc(strlen(s) + n * lb - n * la + 1);
	for(i = 0, o = 0; s[i];){
		if(strncmp(s + i, a, la) == 0){
			memcpy(d + o, b, lb);
			o += lb;
			i += la;
		}else
			d[o++] = s[i++];
	}
	d[o] = '\0';
	return d;
}

static void
Lines_Push(IniLines *l, char *owned)
{
	if(l->count == l->capacity){
		l->capacity = l->capacity ? l->capacity * 2 : 64;
		l->lines = (char**)realloc(l->lines, l->capacity * sizeof(char*));
	}
	l->lines[l->count++] = owned;
}

static void
Lines_Insert(IniLines *l, int at, IniLines *src)
{
	int i;
	for(i = 0; i < src->count; i++)
		Lines_Push(l, NULL);
	memmove(l->lines + at + src->count, l->lines + at, (l->count - src->count - at) * sizeof(char*));
	memcpy(l->lines + at, src->lines, src->count * sizeof(char*));
	src->count = 0;
}

static void
Lines_Free(IniLines *l)
{
	int i;
	for(i = 0; i < l->count; i++)
		free(l->lines[i]);
	free(l->lines);
	l->lines = NULL;
	l->count = l->capacity = 0;
}

static IniSection *
FindSection(const IniStructure *data, const char *name)
{
	int i;
	char *t = trimDup(name);
	IniSection *found = NULL;
	for(i = 0; i < data->count; i++)
		if(strcmp(data->sections[i].name, t) == 0){
			found = &data->sections[i];
			break;
		}
	free(t);
	return found;
}

static IniKeyValue *
FindKey(const IniSection *section, const char *key)
{
	int i;
	char *t = trimDup(key);
	IniKeyValue *found = NULL;
	for(i = 0; i < section->count; i++)
		if(strcmp(section->items[i].key, t) == 0){
			found = &section->items[i];
			break;
		}
	free(t);
	return found;
}

static IniSection *
GetOrAddSection(IniStructure *data, const char *name)
{
	IniSection *s = FindSection(data, name);
	if(s)
		return s;
	if(data->count == data->capacity){
		data->capacity = data->capacity ? data->capacity * 2 : 16;
		data->sections = (IniSection*)realloc(data->sections, data->capacity * sizeof(IniSection));
	}
	s = &data->sections[data->count++];
	s->name = trimDup(name);
	s->items = NULL;
	s->count = s->capacity = 0;
	return s;
}

static void
SectionSet(IniSection *s, const char *key, const char *value)
{
	IniKeyValue *kv = FindKey(s, key);
	if(kv == NULL){
		if(s->count == s->capacity){
			s->capacity = s->capacity ? s->capacity * 2 : 16;
			s->items = (IniKeyValue*)realloc(s->items, s->capacity * sizeof(IniKeyValue));
		}
		kv = &s->items[s->count++];
		kv->key = trimDup(key);
		kv->value = NULL;
	}
	free(kv->value);
	kv->value = dupStr(value);
}

void
Ini_Clear(IniStructure *data)
{
	int i, j;
	for(i = 0; i < data->count; i++){
		for(j = 0; j < data->sections[i].count; j++){
			free(data->sections[i].items[j].key);
			free(data->sections[i].items[j].value);
		}
		free(data->sections[i].items);
		free(data->sections[i].name);
	}
	free(data->sections);
	data->sections = NULL;
	data->count = data->capacity = 0;
}

const char *
Ini_Get(const IniStructure *data, const char *section, const char *key)
{
	IniSection *s = FindSection(data, section);
	IniKeyValue *kv = s ? FindKey(s, key) : NULL;
	return kv ? kv->value : NULL;
}

void
Ini_Set(IniStructure *data, const char *section, const char *key, const char *value)
{
	SectionSet(GetOrAddSection(data, section), key, value);
}

bool
Ini_Remove(IniStructure *data, const char *section, const char *key)
{
	IniSection *s = GetOrAddSection(data, section); // rouz edit (Claude): like mINI's operator[], creates the section
	IniKeyValue *kv = FindKey(s, key);
	int index;
	if(kv == NULL)
		return false;
	index = (int)(kv - s->items);
	free(kv->key);
	free(kv->value);
	memmove(s->items + index, s->items + index + 1, (s->count - index - 1) * sizeof(IniKeyValue));
	s->count--;
	return true;
}

int
Ini_SectionSize(const IniStructure *data, const char *section)
{
	IniSection *s = FindSection(data, section);
	return s ? s->count : 0;
}

// Classifies a line, giving the section name or the key and value as owned strings
static int
ParseLine(const char *rawLine, char **first, char **second)
{
	char *line, *lineNorm, *equals;
	int result = PDATA_UNKNOWN;

	*first = NULL;
	*second = NULL;
	line = trimDup(rawLine);
	if(line[0] == '\0'){
		free(line);
		return PDATA_NONE;
	}
	if(line[0] == ';'){
		free(line);
		return PDATA_COMMENT;
	}
	if(line[0] == '['){
		// A trailing comment is cut off the line even if it isn't a section after all
		char *closing;
		char *comment = strchr(line, ';');
		if(comment)
			*comment = '\0';
		closing = strrchr(line, ']');
		if(closing){
			char *name = dupRange(line + 1, closing - line - 1);
			*first = trimDup(name);
			free(name);
			free(line);
			return PDATA_SECTION;
		}
	}
	lineNorm = replaceDup(line, "\\=", "  ");
	equals = strchr(lineNorm, '=');
	if(equals){
		size_t equalsAt = equals - lineNorm;
		char *key = dupRange(line, equalsAt);
		char *keyTrimmed = trimDup(key);
		*first = replaceDup(keyTrimmed, "\\=", "=");
		*second = trimDup(line + equalsAt + 1);
		free(keyTrimmed);
		free(key);
		result = PDATA_KEYVALUE;
	}
	free(lineNorm);
	free(line);
	return result;
}

// Reads the file split into lines, without '\0' and '\r', false if it can't be opened
static bool
ReadFileLines(const char *filename, IniLines *output)
{
	FILE *f = fopen(filename, "rb");
	long fileSize, i;
	char *contents, *buffer;
	long bufLen;

	if(f == NULL)
		return false;
	fseek(f, 0, SEEK_END);
	fileSize = ftell(f);
	fseek(f, 0, SEEK_SET);
	if(fileSize <= 0){
		fclose(f);
		return true;
	}
	contents = (char*)malloc(fileSize);
	fileSize = (long)fread(contents, 1, fileSize, f);
	fclose(f);

	buffer = (char*)malloc(fileSize + 1);
	bufLen = 0;
	for(i = 0; i < fileSize; i++){
		char c = contents[i];
		if(c == '\n'){
			Lines_Push(output, dupRange(buffer, bufLen));
			bufLen = 0;
			continue;
		}
		if(c != '\0' && c != '\r')
			buffer[bufLen++] = c;
	}
	Lines_Push(output, dupRange(buffer, bufLen));
	free(buffer);
	free(contents);
	return true;
}

// Reads the file into data, also keeping the lines the lazy writer needs if lineData isn't NULL
static bool
ReadInto(IniStructure *data, const char *filename, IniLines *lineData)
{
	IniLines fileLines = { 0 };
	char *section = dupStr("");
	bool inSection = false;
	int i;

	if(!ReadFileLines(filename, &fileLines)){
		free(section);
		return false;
	}
	for(i = 0; i < fileLines.count; i++){
		char *first, *second;
		const char *line = fileLines.lines[i];
		int parseResult = ParseLine(line, &first, &second);
		if(parseResult == PDATA_SECTION){
			inSection = true;
			free(section);
			section = dupStr(first);
			GetOrAddSection(data, section);
		}else if(inSection && parseResult == PDATA_KEYVALUE)
			Ini_Set(data, section, first, second);
		free(first);
		free(second);
		if(lineData && parseResult != PDATA_UNKNOWN){
			if(parseResult == PDATA_KEYVALUE && !inSection)
				continue;
			Lines_Push(lineData, dupStr(line));
		}
	}
	free(section);
	Lines_Free(&fileLines);
	return true;
}

bool
Ini_Read(IniStructure *data, const char *filename)
{
	if(data->count)
		Ini_Clear(data);
	if(filename == NULL || filename[0] == '\0')
		return false;
	return ReadInto(data, filename, NULL);
}

// The "key=value" line written for a key, with '=' in the key escaped
static char *
KeyValueLine(const IniKeyValue *kv)
{
	char *key = replaceDup(kv->key, "=", "\\=");
	char *value = trimDup(kv->value);
	size_t lk = strlen(key), lv = strlen(value);
	char *line = (char*)malloc(lk + 1 + lv + 1);
	memcpy(line, key, lk);
	line[lk] = '=';
	memcpy(line + lk + 1, value, lv + 1);
	free(key);
	free(value);
	return line;
}

bool
Ini_Generate(const IniStructure *data, const char *filename)
{
	FILE *f;
	int i, j;

	if(filename == NULL || filename[0] == '\0')
		return false;
	f = fopen(filename, "wb");
	if(f == NULL)
		return false;
	for(i = 0; i < data->count; i++){
		const IniSection *s = &data->sections[i];
		if(i > 0)
			fputs(endl, f);
		fprintf(f, "[%s]", s->name);
		if(s->count)
			fputs(endl, f);
		for(j = 0; j < s->count; j++){
			char *line = KeyValueLine(&s->items[j]);
			if(j > 0)
				fputs(endl, f);
			fputs(line, f);
			free(line);
		}
	}
	fclose(f);
	return true;
}

// Merges data into the original lines, changing only the values and adding new keys and sections
static void
GetLazyOutput(const IniLines *lineData, const IniStructure *data, const IniStructure *original, IniLines *output)
{
	char *first = NULL, *second = NULL;
	char *sectionCurrent = dupStr("");
	bool parsingSection = false;
	bool continueToNextSection = false;
	bool discardNextEmpty = false;
	bool writeNewKeys = false;
	int lastKeyLine = 0;
	int i, j;

	for(i = 0; i < lineData->count; i++){
		const char *line = lineData->lines[i];
		free(first);
		free(second);
		first = second = NULL;
		if(!writeNewKeys){
			int parseResult = ParseLine(line, &first, &second);
			if(parseResult == PDATA_SECTION){
				if(parsingSection){
					// Go over this line again after adding the new keys of the previous section
					writeNewKeys = true;
					parsingSection = false;
					--i;
					continue;
				}
				free(sectionCurrent);
				sectionCurrent = dupStr(first);
				if(FindSection(data, sectionCurrent)){
					parsingSection = true;
					continueToNextSection = false;
					discardNextEmpty = false;
					Lines_Push(output, dupStr(line));
					lastKeyLine = output->count;
				}else{
					continueToNextSection = true;
					discardNextEmpty = true;
					continue;
				}
			}else if(parseResult == PDATA_KEYVALUE){
				IniSection *collection;
				if(continueToNextSection)
					continue;
				collection = FindSection(data, sectionCurrent);
				if(collection){
					IniKeyValue *kv = FindKey(collection, first);
					if(kv){
						if(strcmp(second, kv->value) == 0)
							Lines_Push(output, dupStr(line));
						else{
							// Keep everything before the value and replace the value
							char *outputValue = trimDup(kv->value);
							char *lineNorm = replaceDup(line, "\\=", "  ");
							size_t equalsAt = strchr(lineNorm, '=') - lineNorm;
							size_t valueAt = equalsAt + 1;
							size_t lp, lv;
							char *outputLine;
							while(lineNorm[valueAt] && isWhitespace(lineNorm[valueAt]))
								valueAt++;
							lp = lineNorm[valueAt] ? valueAt : strlen(line);
							lv = strlen(outputValue);
							outputLine = (char*)malloc(lp + lv + 1);
							memcpy(outputLine, line, lp);
							memcpy(outputLine + lp, outputValue, lv + 1);
							Lines_Push(output, outputLine);
							free(lineNorm);
							free(outputValue);
						}
						lastKeyLine = output->count;
					}
				}
			}else{
				if(discardNextEmpty && line[0] == '\0')
					discardNextEmpty = false;
				else if(parseResult != PDATA_UNKNOWN)
					Lines_Push(output, dupStr(line));
			}
		}
		if(writeNewKeys || i + 1 == lineData->count){
			// Add the keys of the current section that weren't in the file
			IniLines linesToAdd = { 0 };
			IniSection *collection = FindSection(data, sectionCurrent);
			IniSection *collectionOriginal = FindSection(original, sectionCurrent);
			if(collection && collectionOriginal){
				for(j = 0; j < collection->count; j++){
					if(FindKey(collectionOriginal, collection->items[j].key))
						continue;
					Lines_Push(&linesToAdd, KeyValueLine(&collection->items[j]));
				}
			}
			if(linesToAdd.count)
				Lines_Insert(output, lastKeyLine, &linesToAdd);
			Lines_Free(&linesToAdd);
			if(writeNewKeys){
				writeNewKeys = false;
				--i;
			}
		}
	}
	free(first);
	free(second);
	free(sectionCurrent);

	// Append the sections that weren't in the file
	for(i = 0; i < data->count; i++){
		const IniSection *s = &data->sections[i];
		size_t ln;
		char *header;
		if(FindSection(original, s->name))
			continue;
		ln = strlen(s->name);
		header = (char*)malloc(ln + 3);
		header[0] = '[';
		memcpy(header + 1, s->name, ln);
		header[ln + 1] = ']';
		header[ln + 2] = '\0';
		Lines_Push(output, header);
		for(j = 0; j < s->count; j++)
			Lines_Push(output, KeyValueLine(&s->items[j]));
	}
}

bool
Ini_Write(const IniStructure *data, const char *filename)
{
	struct stat buf;
	IniStructure originalData = { 0 };
	IniLines lineData = { 0 };
	IniLines output = { 0 };
	FILE *f;
	int i;

	if(filename == NULL || filename[0] == '\0')
		return false;
	if(stat(filename, &buf) != 0)
		return Ini_Generate(data, filename);
	if(!ReadInto(&originalData, filename, &lineData)){
		Lines_Free(&lineData);
		return false;
	}
	GetLazyOutput(&lineData, data, &originalData, &output);
	Lines_Free(&lineData);
	Ini_Clear(&originalData);

	f = fopen(filename, "wb");
	if(f == NULL){
		Lines_Free(&output);
		return false;
	}
	for(i = 0; i < output.count; i++){
		if(i > 0)
			fputs(endl, f);
		fputs(output.lines[i], f);
	}
	fclose(f);
	Lines_Free(&output);
	return true;
}
//- rouz edit (Claude)
