@echo off
chcp 65001
setlocal

set "USE_MSVC=0"

@REM Check DevCmd
if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\18\Community\Common7\Tools\VsDevCmd.bat" (
  call "%ProgramFiles(x86)%\Microsoft Visual Studio\18\Community\Common7\Tools\VsDevCmd.bat"
  set "USE_MSVC=1"
) else if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\18\BuildTools\Common7\Tools\VsDevCmd.bat" (
  call "%ProgramFiles(x86)%\Microsoft Visual Studio\18\BuildTools\Common7\Tools\VsDevCmd.bat"
  set "USE_MSVC=1"
)

if "%USE_MSVC%"=="0" (
  echo MSVC not found.
)

cls

set "_SD=%~dp0"
set "SRC_DIR=%_SD:~0,-1%"
set "BUILD_DIR=%SRC_DIR%\build"

echo SRC_DIR is %SRC_DIR%
echo BUILD_DIR is %BUILD_DIR%

if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
mkdir "%BUILD_DIR%"

cmake -S "%SRC_DIR%" -B "%BUILD_DIR%" -G "Visual Studio 18 2026" -A x64

if errorlevel 1 (
  pause
  exit /b %errorlevel%
)

cmake --build "%BUILD_DIR%" --config Release
if errorlevel 1 (
  pause
  exit /b %errorlevel%
)

echo 'new-folder.dll' is at 'build/Release'
pause
