@echo off
cd /d "%~dp0"
set CSC=%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe
if not exist "%CSC%" set CSC=%WINDIR%\Microsoft.NET\Framework\v4.0.30319\csc.exe
"%CSC%" /nologo /codepage:65001 /target:winexe /optimize+ /out:CliffDrive.exe /r:System.Windows.Forms.dll /r:System.Drawing.dll Game.cs Chase.cs
if errorlevel 1 (
  echo BUILD FAILED
  pause
  exit /b 1
)
start "" CliffDrive.exe
