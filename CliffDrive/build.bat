@echo off
chcp 65001 >nul
cd /d "%~dp0"
title Cliff Drive - Build

echo ========================================
echo   Cliff Drive 빌드 중...
echo ========================================
echo.

set CSC=

if exist "%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe" (
    set "CSC=%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
) else if exist "%WINDIR%\Microsoft.NET\Framework\v4.0.30319\csc.exe" (
    set "CSC=%WINDIR%\Microsoft.NET\Framework\v4.0.30319\csc.exe"
) else if exist "%WINDIR%\Microsoft.NET\Framework64\v3.5\csc.exe" (
    set "CSC=%WINDIR%\Microsoft.NET\Framework64\v3.5\csc.exe"
) else if exist "%WINDIR%\Microsoft.NET\Framework\v3.5\csc.exe" (
    set "CSC=%WINDIR%\Microsoft.NET\Framework\v3.5\csc.exe"
)

if not defined CSC (
    echo [오류] .NET Framework 컴파일러(csc.exe)를 찾을 수 없습니다.
    echo Windows 10/11 에 .NET Framework 4.x 가 설치되어 있는지 확인해 주세요.
    echo.
    pause
    exit /b 1
)

echo 컴파일러: %CSC%
echo.

"%CSC%" /nologo /codepage:65001 /target:winexe /optimize+ /out:CliffDrive.exe /r:System.Windows.Forms.dll /r:System.Drawing.dll Game.cs Chase.cs

if errorlevel 1 (
    echo.
    echo [오류] 빌드에 실패했습니다.
    echo 위 오류 메시지를 확인해 주세요.
    pause
    exit /b 1
)

echo.
echo ========================================
echo   빌드 성공!  CliffDrive.exe 생성됨
echo ========================================
echo.
start "" CliffDrive.exe
