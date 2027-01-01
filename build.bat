@echo off
rem Builds the VST3 and the standalone program.
rem Without a folder for JUCE, it downloads 8.0.4. Or: build.bat "path\to\JUCE"
rem Run from the Developer Command Prompt (or x64 Native Tools prompt) for VS 2026.
setlocal
cd /d "%~dp0"
set "JUCE=%~1"
if "%JUCE%"=="" goto :tools
if not exist "%JUCE%\CMakeLists.txt" (
  echo JUCE isn't in "%JUCE%". Run: build.bat "path\to\JUCE"
  exit /b 1
)
:tools
where cl >nul 2>&1 || (echo The compiler isn't on the path. Open the Developer prompt for VS 2026 and try again. & exit /b 1)
if "%JUCE%"=="" goto :fetch
set "JUCE=%JUCE:\=/%"
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release "-DJUCE_DIR=%JUCE%" || exit /b 1
goto :build
:fetch
rem No folder given, so CMake downloads JUCE 8.0.4 with Git.
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release || exit /b 1
:build
echo Building. This takes a few minutes the first time...
cmake --build build --target MusicPeople_All dance_tests goldberg_tests oblique_tests acoustic_tests visitors_tests extras_tests news_tests player_tests -- -k 0 > build.log 2>&1
if errorlevel 1 (
  echo.
  echo The build failed. These are the lines to send back:
  findstr /C:": error" /C:"fatal error" /C:"FAILED" /C:"LNK" build.log
  exit /b 1
)
echo Built. Running the engine tests. They take a minute or two...
for %%t in (dance goldberg oblique acoustic visitors extras news player) do (
  echo.
  echo %%t:
  build\%%t_tests.exe > build\%%t_tests.log
  findstr /B /C:"FAIL" build\%%t_tests.log
  findstr /E /C:"failed" build\%%t_tests.log
)
echo.
echo Next: close Live, then run install.bat
echo To try it without a DAW: "build\plugin\MusicPeople_artefacts\Release\Standalone\Music People.exe"
