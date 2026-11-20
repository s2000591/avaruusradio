@echo off
rem Starts the optimized Release build of the Standalone app.
rem Use this to check whether crackles/dropouts are caused by the slow Debug build.
set "EXE=%~dp0build\Avaruusradio_artefacts\Release\Standalone\Avaruusradio.exe"

if not exist "%EXE%" (
    echo Release Standalone not found: %EXE%
    echo Build it first:
    echo   cmake --build build --config Release --target Avaruusradio_Standalone
    pause
    exit /b 1
)

start "" "%EXE%"
