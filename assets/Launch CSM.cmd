@echo off
pushd "%~dp0"
sfm.exe -game csm -dx11 %*
popd
