@echo off
setlocal
title Ashghali MAP-VMAP-MMAP Verifier
set "SCRIPT=%~dp0verify_output_win10.ps1"
if not exist "%SCRIPT%" (
  echo ERROR: verify_output_win10.ps1 was not found beside this BAT file.
  echo Keep both files in the same folder.
  pause
  exit /b 2
)
powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%SCRIPT%" "%~1"
if errorlevel 1 (
  echo.
  echo Verification reported errors. See the messages above.
)
endlocal
