@echo off
rem The development game server (M5): the editor's executable in server mode, on the opening map. It registers itself in the
rem development backend, so "Play" on the login screen finds it. Leave this window open while you play; close it to stop.
rem Usage: double-click, or  Tools\dev\Start-DevServer.bat [map] [port] [public address]
rem The public address (friends over the internet, docs/pipeline/server-linux.md) is what the backend gives the players;
rem without it the server registers 127.0.0.1 (this PC only) and everyone gets the GOD staff role. With it nobody does.
setlocal
set ENGINE=C:\Program Files\Epic Games\UE_5.8
set MAP=%1
if "%MAP%"=="" set MAP=/Game/TamerOnline/Maps/L_Starter
set PORT=%2
if "%PORT%"=="" set PORT=7777
set STAFF=-PTDevStaffRole=GOD
set HOSTARG=
if not "%3"=="" (
  set STAFF=
  set HOSTARG="-ini:Game:[/Script/PTOnline.PTOnlineSettings]:DevServerHost=%3"
)
"%ENGINE%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0..\..\TamerOnline.uproject" %MAP% -server -log -port=%PORT% %STAFF% %HOSTARG%
