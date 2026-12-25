// Harness for reVC collision/ColOverride.c: stubs FileMgr and re3_debug, then checks ColOverride_Find
// Built and run by run.sh
// usage: test.exe <root dir with trailing backslash> <check spec...>
//   spec  name=file   expects the override body of name to equal file's bytes after offset 32
//   spec  name=-      expects no override for name
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdint.h>

static FILE *files[32];
static char rootDir[512];

int FileMgr_OpenFile(const char *file, const char *mode)
{
	for(int fd = 1; fd < 32; fd++)
		if(files[fd] == NULL){
			files[fd] = fopen(file, "rb");
			return files[fd] ? fd : 0;
		}
	return 0;
}
size_t FileMgr_Read(int fd, const char *buf, long len) { return fread((void*)buf, 1, len, files[fd]); }
int FileMgr_CloseFile(int fd) { int r = fclose(files[fd]); files[fd] = NULL; return r; }
char *FileMgr_GetRootDirName(void) { return rootDir; }
void re3_debug(const char *format, ...)
{
	va_list va;
	va_start(va, format);
	vprintf(format, va);
	va_end(va);
}

const uint8_t *ColOverride_Find(const char *modelname);

int main(int argc, char **argv)
{
	int fails = 0;
	strcpy(rootDir, argv[1]);
	for(int i = 2; i < argc; i++){
		char name[24];
		const char *eq = strchr(argv[i], '=');
		if(eq == NULL || eq - argv[i] >= (int)sizeof(name)){
			printf("bad spec %s\n", argv[i]);
			return 2;
		}
		memcpy(name, argv[i], eq - argv[i]);
		name[eq - argv[i]] = '\0';
		// The game passes the 24-byte record name buffer, junk after the NUL included
		char rec[24];
		memset(rec, 'J', sizeof(rec));
		memcpy(rec, name, strlen(name) + 1);
		const uint8_t *body = ColOverride_Find(rec);
		if(strcmp(eq + 1, "-") == 0){
			printf("%-16s %s\n", name, body ? "FAIL: unexpected override" : "ok: none");
			fails += body != NULL;
			continue;
		}
		FILE *f = fopen(eq + 1, "rb");
		fseek(f, 0, SEEK_END);
		long n = ftell(f);
		fseek(f, 0, SEEK_SET);
		uint8_t *d = malloc(n);
		fread(d, 1, n, f);
		fclose(f);
		int ok = body && memcmp(body, d + 32, n - 32) == 0;
		printf("%-16s %s\n", name, ok ? "ok: body matches" : "FAIL: body differs or missing");
		fails += !ok;
		free(d);
	}
	printf("%d failures\n", fails);
	return fails != 0;
}
