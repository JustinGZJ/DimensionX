@echo off
setlocal

set "ROOT_DIR=%~dp0"
set "BUILD_DIR=%ROOT_DIR%build\Desktop_Qt_6_7_3_MSVC2022_64bit-Release"
set "QMAKE=C:\Qt\6.7.3\msvc2022_64\bin\qmake.exe"
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"

if not exist "%QMAKE%" (
    echo qmake not found: "%QMAKE%"
    exit /b 1
)

if not exist "%VSWHERE%" (
    echo vswhere not found: "%VSWHERE%"
    exit /b 1
)

for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
    set "VS_INSTALL=%%i"
)

if not defined VS_INSTALL (
    echo Visual Studio with MSVC tools was not found.
    exit /b 1
)

if not exist "%VS_INSTALL%\VC\Auxiliary\Build\vcvars64.bat" (
    echo vcvars64.bat not found under: "%VS_INSTALL%"
    exit /b 1
)

if not exist "%BUILD_DIR%" (
    mkdir "%BUILD_DIR%"
)

call "%VS_INSTALL%\VC\Auxiliary\Build\vcvars64.bat"
if errorlevel 1 exit /b %errorlevel%

pushd "%BUILD_DIR%"
if errorlevel 1 exit /b %errorlevel%

"%QMAKE%" -o Makefile ..\..\DimensionX.pro -spec win32-msvc "CONFIG+=qtquickcompiler"
if errorlevel 1 (
    popd
    exit /b %errorlevel%
)

nmake /f Makefile release
set "BUILD_ERROR=%errorlevel%"

popd
exit /b %BUILD_ERROR%
