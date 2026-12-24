"""Generate the production Visual Studio solution, including distinct C/C++ object names."""
from pathlib import Path, PureWindowsPath
import re
import subprocess

root = Path(__file__).resolve().parents[1]

CLCOMPILE_PATTERN = r'<ClCompile Include="([^"]+)"\s*(?:/>|>([\s\S]*?)</ClCompile>)'


def distinct_object_names(source):
    """Keep C algorithms and same-name C++ bridges in distinct MSVC objects."""
    # Leave a project that doesn't look like a premake one untouched
    anchor = '  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.targets" />'
    if anchor not in source:
        return source

    # Find the source names that exist both as .c and .cpp
    groups = {}
    for entry in re.finditer(CLCOMPILE_PATTERN, source):
        path = PureWindowsPath(entry[1])
        groups.setdefault(path.stem.lower(), set()).add(path.suffix.lower())
    paired = {name for name, extensions in groups.items() if {'.c', '.cpp'} <= extensions}

    def rename(entry):
        # Give each paired compilation unit an explicit extension-bearing object name
        path = PureWindowsPath(entry[1])
        if path.stem.lower() not in paired:
            return entry[0]
        metadata = '<ObjectFileName>$(IntDir)' + path.name + '.obj</ObjectFileName>'
        body = entry[2] or '\n    '
        if '<ObjectFileName>' in body:
            body = re.sub(r'<ObjectFileName>[^<]*</ObjectFileName>', lambda _: metadata, body)
        else:
            body = body.rstrip() + '\n      ' + metadata + '\n    '
        return '<ClCompile Include="' + entry[1] + '">' + body + '</ClCompile>'

    return re.sub(CLCOMPILE_PATTERN, rename, source)


build = root / 'build'
build.mkdir(exist_ok=True)
sdl_root = Path('D:/VC_libs')
for required in [sdl_root / 'include/SDL2/SDL.h', sdl_root / 'lib/SDL2.lib']:
    if not required.is_file():
        raise FileNotFoundError(required)
wrapper = build / 'generate.lua'
wrapper.write_text('''dofile("@ROOT@/premake5.lua")
workspace "reVC"
    location "@BUILD@"
    toolset "v143"
    filter {}
project "reVC"
    includedirs {"C:/msys/home", "C:/msys/home/github/CITAlloc", "D:/VC_libs/include"}
    links {"SDL2", "winmm", "comdlg32", "ole32", "opengl32"}
    filter "platforms:win-amd64*"
        libdirs {"D:/VC_libs/lib"}
    filter {}
'''.replace('@ROOT@', root.as_posix()).replace('@BUILD@', build.as_posix()), newline='\n')
subprocess.run([str(root / 'premake5.exe'), '--file=' + str(wrapper), 'vs2019',
                '--with-librw', '--no-git-hash'], cwd=root, check=True)
path = build / 'reVC.vcxproj'
path.write_text(distinct_object_names(path.read_text()), newline='\n')
filters = build / 'reVC.vcxproj.filters'
filters.write_text(filters.read_text(), newline='\n')
print('Open ' + str(build / 'reVC.sln'))
