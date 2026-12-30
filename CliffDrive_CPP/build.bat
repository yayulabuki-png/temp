@echo off
chcp 65001 >nul
cd /d "%~dp0"
title Cliff Drive C++ - MSVC Build

echo ========================================
echo   Cliff Drive (C++) MSVC Build
echo ========================================
echo.

set "VCVARS="
if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" (
  set "VCVARS=%ProgramFiles(x86)%\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
) else if exist "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" (
  set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
) else if exist "%ProgramFiles%\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat" (
  set "VCVARS=%ProgramFiles%\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat"
) else if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars64.bat" (
  set "VCVARS=%ProgramFiles(x86)%\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
)

if defined VCVARS (
  echo Using: %VCVARS%
  call "%VCVARS%" >nul
) else (
  where cl >nul 2>&1
  if errorlevel 1 (
    echo [ERROR] MSVC cl.exe not found.
    echo Install "Build Tools for Visual Studio" with C++ workload.
    pause
    exit /b 1
  )
)

echo Compiling main.cpp ...
cl /nologo /EHsc /O2 /W3 /DUNICODE /D_UNICODE /Fe:CliffDrive.exe main.cpp /link /SUBSYSTEM:WINDOWS

if errorlevel 1 (
  echo [ERROR] Build failed.
  pause
  exit /b 1
)

echo Build OK - CliffDrive.exe
start "" CliffDrive.exe
