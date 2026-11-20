@echo off
rem Starts JUCE AudioPluginHost (Debug build) for testing the plugin without a DAW.
set "EXE=%~dp0build\AudioPluginHost\AudioPluginHost_artefacts\Debug\AudioPluginHost.exe"

if not exist "%EXE%" (
    echo AudioPluginHost not found: %EXE%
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
