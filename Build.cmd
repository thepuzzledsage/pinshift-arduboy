@echo off
setlocal
cd /d "%~dp0"
call "%~dp0dev\run.cmd" build
if errorlevel 1 pause
