@echo off
setlocal
cd /d "%~dp0.."
if exist "%LOCALAPPDATA%\Programs\Python\Python313\python.exe" (
  "%LOCALAPPDATA%\Programs\Python\Python313\python.exe" dev\build.py %1
  goto done
)
where.exe python.exe >nul 2>&1
if errorlevel 1 goto launcher
python.exe dev\build.py %1
goto done
:launcher
py.exe -3 dev\build.py %1
:done
exit /b %errorlevel%
