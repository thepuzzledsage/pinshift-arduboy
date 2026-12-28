@echo off
setlocal
cd /d "%~dp0"
call "%~dp0dev\run.cmd" play
if errorlevel 1 pause
