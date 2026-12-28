@echo off
rem Copies the plugin to the system VST3 folder. Asks for administrator rights itself.
setlocal
cd /d "%~dp0"
net session >nul 2>&1
if errorlevel 1 (
  powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
  exit /b
)
set "SRC=build\plugin\MusicPeople_artefacts\Release\VST3\Music People.vst3"
if not exist "%SRC%\Contents\x86_64-win\Music People.vst3" (echo It isn't there: not built yet, or the antivirus removed it. Run build.bat first. & pause & exit /b 1)
robocopy "%SRC%" "%CommonProgramFiles%\VST3\Music People.vst3" /MIR /R:2 /W:1 /NFL /NDL /NJH /NJS >nul
if errorlevel 8 (echo It didn't copy. Is Live still open? & pause & exit /b 1)
echo Copied. Checking it's still there in a few seconds, in case the antivirus objects...
ping -n 9 127.0.0.1 >nul
if exist "%CommonProgramFiles%\VST3\Music People.vst3\Contents\x86_64-win\Music People.vst3" (echo Installed. Now rescan plug-ins in Live.) else (echo It copied, but something has removed it since. Look in your antivirus notifications.)
pause
