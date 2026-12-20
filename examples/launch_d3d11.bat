@echo off
setlocal

rem Edit NVSmooth30.ini beside the mod before starting the game.

if "%~1"=="" (
  echo Usage: %~nx0 ^<game.exe^> [arguments]
  exit /b 2
)

start "" %*
