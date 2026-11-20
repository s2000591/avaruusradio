@echo off
rem Starts the Avaruusradio standalone (Debug build).
set "EXE=%~dp0build\Avaruusradio_artefacts\Debug\Standalone\Avaruusradio.exe"

if not exist "%EXE%" (
    echo Standalone not found: %EXE%
    echo Build it first:
    echo   cmake --build build --config Debug --target Avaruusradio_Standalone
    pause
    exit /b 1
)

start "" "%EXE%"
