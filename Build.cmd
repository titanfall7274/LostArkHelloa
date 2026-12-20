@echo off
setlocal
if not defined UE_ROOT set "UE_ROOT=C:\UE_5.5"
call "%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" baltanEditor Win64 Development "-Project=%~dp0baltan.uproject" -WaitMutex -NoHotReloadFromIDE
exit /b %errorlevel%
