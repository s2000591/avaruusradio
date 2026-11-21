@echo off
rem ===== AVARUUSRADIO VERSION 2 (development, git branch "main") =====
rem Starts JUCE AudioPluginHost with the test graph (Debug build) for testing VERSION 2.
rem Version 1 is released from the git branch "release-v1".
rem The plugin shows its version in the title bar (2.x = version 2).

rem Check that the working copy is on the version 2 branch (main).
for /f "delims=" %%B in ('git -C "%~dp0." rev-parse --abbrev-ref HEAD 2^>nul') do set "BRANCH=%%B"
if not "%BRANCH%"=="main" (
    echo WARNING: this is the VERSION 2 launcher, but the current git branch is "%BRANCH%".
    echo The build folder contains whatever was built last - possibly version 1.
    echo Switch with:  git checkout main   and rebuild.
    pause
)

set "EXE=%~dp0build\AudioPluginHost\AudioPluginHost_artefacts\Debug\AudioPluginHost.exe"
if not exist "%EXE%" (
    echo Not found: %EXE%
    echo Build it first:
    echo   cmake --build build --config Debug --target AudioPluginHost
    pause
    exit /b 1
)

rem Open the saved test setup (plugin + MIDI/audio connections) if it exists.
set "GRAPH=%~dp0radio.filtergraph"
if exist "%GRAPH%" (
    start "" "%EXE%" "%GRAPH%"
) else (
    start "" "%EXE%"
)
