@echo off
setlocal
cd /d "%~dp0"
echo =======================================================
echo   ABDRJV880 (Roland JV-880 / SR-JV80) - Build
echo =======================================================
call wasm\build_wasm.bat
if errorlevel 1 exit /b 1
call pnpm run build
if errorlevel 1 exit /b 1
cmake -S dry -B build-dry
if errorlevel 1 exit /b 1
cmake --build build-dry --config Release --target ABDRJV880_CLAP ABDRJV880_VST3 ABDRJV880_VST2 ABDRJV880_Standalone ABDRJV880_DrySmoke
if errorlevel 1 exit /b 1
build-dry\Release\ABDRJV880_DrySmoke.exe
if errorlevel 1 exit /b 1
echo [OK] ABDRJV880 Build Succeeded
exit /b 0
