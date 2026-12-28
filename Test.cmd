@echo off
setlocal
cd /d "%~dp0"
call "%~dp0dev\run.cmd" test
set "status=%errorlevel%"
pause
exit /b %status%
