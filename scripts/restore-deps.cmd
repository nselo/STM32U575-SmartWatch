@echo off
setlocal
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0restore-deps.ps1" %*
exit /b %ERRORLEVEL%