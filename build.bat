@echo off
setlocal enabledelayedexpansion

set "CC=cl.exe"
set "CFLAGS=-nologo -DDEBUG -W3 -WX -Zi -FC -Od -Iinclude -Ivendor/c_d2d_dwrite"
set "LIBS=User32.lib"

set "OUT_DIR=bin_win32"
set "OUT=%OUT_DIR%\example.exe"
set "SRC=examples\example.c src\renderer.c src\arena.c src\input.c src\platform\win32\win32_memory.c src\platform\win32\win32_renderer.c src\string8.c"

if not exist "%OUT_DIR%" mkdir "%OUT_DIR%"

"%CC%" %SRC% %CFLAGS% -Fe:"%OUT%" -link %LIBS%
if errorlevel 1 exit /b %errorlevel%

del /q *.obj

echo Built %OUT%
endlocal
