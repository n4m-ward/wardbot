@echo off
REM Build script for Lua Dev Tools DLL
REM Requires MinGW-w64 (GCC) and Lua installed

echo ========================================
echo Lua Dev Tools DLL Build Script (GCC)
echo ========================================

REM Set Lua paths - adjust these to your Lua installation
set LUA_DIR=C:\Lua
set LUA_INCLUDE=%LUA_DIR%\include
set LUA_LIB=%LUA_DIR%\lib

REM Check if GCC exists
where g++ >nul 2>nul
if errorlevel 1 (
    echo ERROR: GCC not found in PATH!
    echo Please install MinGW-w64 and add it to your PATH.
    echo Download from: https://www.mingw-w64.org/downloads/
    echo Or use MSYS2: https://www.msys2.org/
    exit /b 1
)

echo GCC found: 
g++ --version | findstr /i "g++"

REM Check if Lua exists
if not exist "%LUA_INCLUDE%\lua.h" (
    echo.
    echo WARNING: Lua not found at %LUA_DIR%
    echo Please set LUA_DIR to your Lua installation path
    echo Or download Lua from: https://www.lua.org/download.html
    echo.
)

REM Create output directory
if not exist "build" mkdir build

echo.
echo Compiling...

REM Compile and link with GCC
g++ -std=c++17 -O2 -shared -o build\lua_dev_tools.dll ^
    -DWIN32 -D_WINDOWS -D_USRDLL -DLUADEVTOOLS_EXPORTS ^
    -I"%LUA_INCLUDE%" ^
    dllmain.cpp lua_dev_tools.cpp ^
    -L"%LUA_LIB%" -llua54 ^
    -lcomctl32 -lgdi32 -luser32 -lkernel32 ^
    -static-libgcc -static-libstdc++ ^
    -Wl,--subsystem,windows

if errorlevel 1 (
    echo.
    echo ERROR: Build failed!
    echo.
    echo Common issues:
    echo - Make sure MinGW-w64 is installed and in PATH
    echo - Check that Lua is installed at %LUA_DIR%
    echo - Verify lua54.dll or liblua54.a exists in %LUA_LIB%
    exit /b 1
)

echo.
echo ========================================
echo Build successful!
echo Output: build\lua_dev_tools.dll
echo ========================================
echo.
echo To use:
echo 1. Copy lua_dev_tools.dll to your Tibia client folder
echo 2. The DLL will be loaded automatically by the client
echo 3. Login with: user@example.com / admin123
echo.

pause
