@echo off
setlocal
pushd "%~dp0"

if defined VCPKG_ROOT (
  set "VCPKG_ROOT_DIR=%VCPKG_ROOT%"
) else (
  set "VCPKG_ROOT_DIR=%LOCALAPPDATA%\vcpkg"
)

set "LOG=%USERPROFILE%\Desktop\VRCClassic-CMake-Diagnostic.txt"

echo VRC Classic ToxCore CMake diagnostic
echo Project: %CD%
echo vcpkg: %VCPKG_ROOT_DIR%
echo Log: %LOG%
echo.

if not exist "%VCPKG_ROOT_DIR%\scripts\buildsystems\vcpkg.cmake" (
  echo ERROR: vcpkg.cmake was not found at:
  echo %VCPKG_ROOT_DIR%\scripts\buildsystems\vcpkg.cmake
  pause
  popd
  exit /b 2
)

cmake -S "TC\toxcore-build" -B "obj\Release\ToxCore" -G "Visual Studio 16 2019" -A x64 -T v142 ^
  "-DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT_DIR%\scripts\buildsystems\vcpkg.cmake" ^
  "-DVCPKG_MANIFEST_DIR=%CD%" ^
  "-DVCPKG_INSTALLED_DIR=%CD%\obj\Release\ToxCore\vcpkg_installed" ^
  -DVCPKG_HOST_TRIPLET=x64-windows ^
  -DVCPKG_TARGET_TRIPLET=x64-windows-static-md ^
  "-DVCPKG_OVERLAY_TRIPLETS=%CD%\triplets" ^
  -DVCPKG_PLATFORM_TOOLSET=v142 > "%LOG%" 2>&1

set "RC=%ERRORLEVEL%"
echo CMake exit code: %RC%
echo Diagnostic output saved to: %LOG%
echo Opening log...
popd
start "VRC Classic CMake Diagnostic" notepad "%LOG%"
echo.
echo Send the contents of VRCClassic-CMake-Diagnostic.txt if configuration fails.
pause
exit /b %RC%
