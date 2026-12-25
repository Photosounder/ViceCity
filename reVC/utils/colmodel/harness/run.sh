#!/bin/sh
# Builds a test program from reVC's collision/ColOverride.c (FileMgr and debug output stubbed) and runs it:
#   1. on the game's model_override folder: each <name>.col must be returned for <name>, in any case
#   2. on generated valid and broken override files in a scratch folder
# usage: sh harness/run.sh <game dir> [scratch dir]      (scratch defaults to /c/msys/tmp/colmodel_harness)
set -e
here=$(cd "$(dirname "$0")" && pwd)
src=$(cd "$here/../../../src" && pwd)
game=$(cd "${1:?usage: run.sh <game dir> [scratch dir]}" && pwd)
work=${2:-/c/msys/tmp/colmodel_harness}
export PATH=/c/msys/ucrt64/bin:/c/msys/usr/bin:$PATH
mkdir -p "$work"

# Compile ColOverride.c with the project's include set
cd "$src"
gcc -std=c11 -O0 -c -Wno-multichar -Wno-unknown-pragmas $(cat ../build/.inc3) -DDEBUG -DAUDIO_OAL -DRWLIBS -DLIBRW -DRW_D3D9 -DWIN32 -Iskel/win collision/ColOverride.c -o "$work/ColOverride.o"
cd "$work"

# Stub what the shared headers pull in (those helpers abort if called), map cita allocations to libc
{
	echo '#include <stdlib.h>'
	echo 'void *cita_win_malloc(size_t s, const char *f, const char *fn, int l) { return malloc(s); }'
	echo 'void *cita_win_realloc(void *p, size_t s, const char *f, const char *fn, int l) { return realloc(p, s); }'
	echo 'void cita_win_free(void *p, const char *f, const char *fn, int l) { free(p); }'
	for s in $(nm ColOverride.o | awk '$1=="U"{print $2}' | grep -v '^__imp_\|^cita_win\|^FileMgr_\|^re3_debug$' |
		grep -v -x -e asin -e ceil -e cos -e floor -e memcpy -e memset -e nearbyint -e pow -e sin -e snprintf \
			-e sqrt -e strcasecmp -e strlen -e strncasecmp -e strncpy -e strtod -e tan -e trunc); do
		echo "void $s(void) { abort(); }"
	done
} > stubs.c
gcc -O0 -w -c stubs.c -o stubs.o
gcc -O0 -c "$here/test.c" -o test.o
gcc test.o ColOverride.o stubs.o -o test.exe

# 1. The game's own override folder
set --
valid=""
for f in "$game"/model_override/*.col; do
	[ -f "$f" ] || continue
	name=$(basename "$f" .col)
	upper=$(echo "$name" | tr 'a-z' 'A-Z')
	set -- "$@" "$name=$(cygpath -w "$f")" "$upper=$(cygpath -w "$f")" "${name}x=-"
	[ -n "$valid" ] || valid=$f
done
if [ -z "$valid" ]; then
	echo "no .col files in $game/model_override"
	exit 1
fi
echo "== $game/model_override"
./test.exe "$(cygpath -w "$game")\\" "$@"

# 2. Generated cases, built from the first valid override file
rm -rf "$work/root"
python -I "$here/mkcases.py" "$(cygpath -w "$work/root")" "$(cygpath -w "$valid")"
v=$(cygpath -w "$valid")
echo "== generated cases"
./test.exe "$(cygpath -w "$work/root")\\" "goodmodel=$v" "renamed=$v" "second=$v" "upper=$v" \
	'col2model=-' 'truncated=-' 'badindex=-' 'badcount=-' 'cola=-' 'dirmodel=-' 'empty=-' 'somethingelse=-' 'first=-'
