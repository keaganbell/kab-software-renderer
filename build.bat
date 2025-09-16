@echo off

setlocal

set name=kabsr

if "%~1"=="clean" (
    del run.exe
    del run.pdb
    del %name%.obj
    del %name%.pdb
)

set incs=-I%~dp0..\Source
set libs=user32.lib gdi32.lib

if not exist build (mkdir build)
pushd build
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" x64
where /q cl (
    cl -FC -W4 -Zi -O2 -MT -nologo %incs% ..\src\main.c -Fd%name%.pdb -Ferun.exe -link -INCREMENTAL:NO %libs%
)
popd

endlocal