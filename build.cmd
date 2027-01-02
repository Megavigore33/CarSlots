@echo off
setlocal
cd /d "%~dp0"
if defined VSCMD_VER if /i "%VSCMD_ARG_TGT_ARCH%"=="x64" goto :compile
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto :missing
for /f "usebackq tokens=*" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSROOT=%%I"
if not defined VSROOT goto :missing
set /p MSVCVER=<"%VSROOT%\VC\Auxiliary\Build\Microsoft.VCToolsVersion.default.txt"
set "MSVC=%VSROOT%\VC\Tools\MSVC\%MSVCVER%"
set "KITS=%ProgramFiles(x86)%\Windows Kits\10"
for /d %%V in ("%KITS%\Lib\10.*") do if exist "%%V\um\x64\Kernel32.lib" set "WINVER=%%~nxV"
if not defined WINVER goto :missing
if not exist "%MSVC%\bin\Hostx64\x64\cl.exe" goto :missing
set "PATH=%MSVC%\bin\Hostx64\x64;%KITS%\bin\%WINVER%\x64;%PATH%"
set "INCLUDE=%MSVC%\include;%KITS%\Include\%WINVER%\ucrt;%KITS%\Include\%WINVER%\shared;%KITS%\Include\%WINVER%\um"
set "LIB=%MSVC%\lib\x64;%KITS%\Lib\%WINVER%\ucrt\x64;%KITS%\Lib\%WINVER%\um\x64"
:compile
if not exist ".build" mkdir ".build"
if not exist "dist" mkdir "dist"
set "FLAGS=/nologo /std:c++20 /utf-8 /permissive- /W4 /WX /EHsc /O2 /MT /DWIN32_LEAN_AND_MEAN /DNOMINMAX /D_WIN32_WINNT=0x0A00 /Ivendor\vicehook\inc"
lib.exe /nologo /machine:x64 /def:vendor\vicehook\ViceHook.def /out:.build\ViceHook.lib || exit /b 1
rc.exe /nologo /fo .build\icon.res src\icon.rc || exit /b 1
cl.exe %FLAGS% /c src\studio.cpp /Fo.build\studio.obj || exit /b 1
cl.exe %FLAGS% /LD src\plugin.cpp .build\studio.obj /Fo.build\plugin.obj .build\ViceHook.lib .build\icon.res /link /OUT:dist\GarageLibre.asi /IMPLIB:.build\GarageLibre.lib /INCREMENTAL:NO || exit /b 1
echo OK  dist\GarageLibre.asi
if /I not "%~1"=="test" exit /b 0
if not exist ".build\sim" mkdir ".build\sim"
cl.exe %FLAGS% /LD tests\mock.cpp /Fo.build\mock.obj /link /OUT:.build\sim\ViceHook.dll /IMPLIB:.build\sim\mock.lib || exit /b 1
cl.exe %FLAGS% tests\tests.cpp /Fo.build\tests.obj .build\studio.obj .build\sim\mock.lib /Fe.build\sim\tests.exe || exit /b 1
copy /y "dist\GarageLibre.asi" ".build\sim\GarageLibre.asi" >nul || exit /b 1
".build\sim\tests.exe"
exit /b %errorlevel%
:missing
echo Visual Studio 2022 avec les outils C++ x64 et le SDK Windows est requis.
exit /b 1
