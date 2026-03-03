@echo off

set compiler_flags=-nologo -Zi  -Od -MTd -W4 -WX
REM  -disable banners -debug info '.pdb' -disable optimizations -enable intrinsic fun -all warning -warning as error

IF NOT EXIST ..\build mkdir ..\build
pushd ..\build
cl %compiler_flags% ..\code\win32_platform.c /Fe:3d_software_renderer.exe  /link user32.lib Gdi32.lib Kernel32.lib Winmm.lib
popd
