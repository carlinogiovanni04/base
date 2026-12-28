@echo off
setlocal EnableExtensions EnableDelayedExpansion

if /I "%~1"=="clean" goto clean

if "%ICARUS_BUILD_CONFIG%"=="" set "ICARUS_BUILD_CONFIG=Debug"
if "%ICARUS_TARGET_ARCH%"=="" set "ICARUS_TARGET_ARCH=x64"

where cl.exe >nul 2>&1
if errorlevel 1 (
    exit /b 1
)

if not exist bin mkdir bin
if not exist obj mkdir obj

set "STD_FLAG="
set "LANG_FLAG="
set "CFLAGS=/nologo /W3 /WX /ID:\code\base\include /ID:\code\base\vendor\c_d2d_dwrite /Iinclude /D_CRT_SECURE_NO_WARNINGS %STD_FLAG% %LANG_FLAG%"
set "LDFLAGS=/nologo"
if /I "%ICARUS_BUILD_CONFIG%"=="Release" (
    set "CFLAGS=%CFLAGS% /O2 /DNDEBUG"
) else (
    set "CFLAGS=%CFLAGS% /Zi /Od"
    set "LDFLAGS=%LDFLAGS% /DEBUG"
)

set "SOURCES=examples/example.c"
for %%f in (src\*.c) do if exist "%%~ff" set "SOURCES=!SOURCES! "%%~ff""
if "!SOURCES!"=="" (
    echo No source files found under src\
    exit /b 1
)

cl %CFLAGS% /c !SOURCES! /Fo"obj\\"
if errorlevel 1 exit /b 1

echo Linking example.exe...
link %LDFLAGS% /SUBSYSTEM:WINDOWS obj\*.obj /OUT:"bin\example.exe" User32.lib
if errorlevel 1 exit /b 1
echo Build successful
exit /b 0

:clean
if exist obj rmdir /S /Q obj
if exist bin rmdir /S /Q bin
echo Clean complete
exit /b 0