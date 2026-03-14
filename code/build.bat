@echo off

set compiler_flags=/nologo /Zi  /Od /MTd /W4 /WX /wd4201
REM  -disable banners -debug info '.pdb' -disable optimizations -enable intrinsic fun -all warning -warning as error
REM  -disable nameless struct warning
IF NOT EXIST ..\build mkdir ..\build
pushd ..\build
del *.obj *.pdb *.ilk *.dll > NUL 2>NUL
REM Build renderer DLL file
cl %compiler_flags% /DEXPORT /DDEBUG /LD /Fmrenderer.map ..\code\renderer.c ^
/link /OUT:renderer.dll /INCREMENTAL:NO /PDB:renderer_%random%.pdb
REM Build Bibary File .exe
cl %compiler_flags% /DIMPORT /DDEBUG /Fe:3d_software_renderer.exe ..\code\win32_platform.c ^
/link user32.lib Gdi32.lib Kernel32.lib Winmm.lib
popd
