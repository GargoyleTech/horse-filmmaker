@echo off
setlocal
if not exist "%~dp0dist\SFM Launcher.exe" (
    echo SFM is not built or staged yet.
    echo Run: python scripts\setup_deps.py, cmake --preset release, cmake --build --preset release, python scripts\stage.py
    pause
    exit /b 1
)
start "" "%~dp0dist\SFM Launcher.exe" %*
