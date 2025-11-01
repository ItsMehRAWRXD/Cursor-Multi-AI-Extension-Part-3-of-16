@echo off
echo ===============================================
echo π Native IDE Pro - Production Build π
echo Systems Engineering Grade - All Features
echo ===============================================

REM Detect Visual Studio 2022
for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -property installationPath`) do set VS_PATH=%%i

if not exist "%VS_PATH%" (
    echo [ERROR] Visual Studio 2022 not found
    pause & exit /b 1
)

call "%VS_PATH%\VC\Auxiliary\Build\vcvars64.bat" >nul

if exist build rmdir /s /q build
mkdir build & cd build

cmake .. -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Release -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded
cmake --build . --config Release --parallel

if exist Release\NativeIDE.exe (
    echo [SUCCESS] π Native IDE Pro built successfully!
    echo Features: Agentic Coding, Orchestra, Copilot, Git Integration
    echo Executable: build\Release\NativeIDE.exe
    copy Release\NativeIDE.exe ..\NativeIDE-Pro.exe
) else (
    echo [ERROR] Build failed
)

cd .. & pause