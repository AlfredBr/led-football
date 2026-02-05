@echo off
REM Build script for LED Handheld Football (Windows)
REM
REM Prerequisites:
REM   - MinGW-w64 (gcc) in PATH
REM   - raylib installed (headers and library accessible)
REM
REM If using w64devkit or similar, just run this script.
REM If raylib is in a custom location, edit RAYLIB_PATH below.

setlocal

REM Set raylib path if needed (uncomment and edit if raylib is not in system paths)
REM set RAYLIB_PATH=C:\raylib

set CC=gcc
set CFLAGS=-Wall -Wextra -std=c99 -O2
set SOURCES=main.c game.c render.c sound.c
set TARGET=led_football.exe
set LIBS=-lraylib -lopengl32 -lgdi32 -lwinmm

if defined RAYLIB_PATH (
    set CFLAGS=%CFLAGS% -I%RAYLIB_PATH%\include
    set LIBS=-L%RAYLIB_PATH%\lib %LIBS%
)

echo Building LED Handheld Football...
echo.

%CC% %CFLAGS% %SOURCES% -o %TARGET% %LIBS%

if %ERRORLEVEL% EQU 0 (
    echo.
    echo Build successful! Run with: %TARGET%
) else (
    echo.
    echo Build failed. Make sure:
    echo   1. MinGW-w64 is installed and in PATH
    echo   2. raylib is installed
    echo   3. RAYLIB_PATH is set correctly if raylib is in a custom location
)

endlocal
