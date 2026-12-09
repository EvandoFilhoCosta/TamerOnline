@echo off
rem The game as a player sees it (standalone): it opens on the login screen. Start Tools\dev\Start-DevServer.bat first.
setlocal
set ENGINE=C:\Program Files\Epic Games\UE_5.8
start "" "%ENGINE%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0..\..\TamerOnline.uproject" -game -windowed -resx=1600 -resy=900 -log
