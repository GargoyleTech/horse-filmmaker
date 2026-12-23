@echo off
rem Compile game units for every game DLL in an MSVC x64 environment. See check_game_unit.py.
setlocal
if defined VCINSTALLDIR goto run
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -property installationPath`) do set "VSDIR=%%i"
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul
:run
python "%~dp0check_game_unit.py" %*
