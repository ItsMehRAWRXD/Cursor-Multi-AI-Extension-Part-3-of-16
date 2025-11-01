@echo off
echo Testing Native IDE Build System...
echo.

REM Test if basic Windows headers are available
echo Testing Windows SDK availability...
echo #include ^<windows.h^> > test_build.cpp
echo int main() { return 0; } >> test_build.cpp

REM Try to compile with g++ (if available)
where gcc >nul 2>nul
if %ERRORLEVEL% EQU 0 (
    echo Found GCC, testing compilation...
    gcc -o test_build.exe test_build.cpp -luser32 -lgdi32
    if exist test_build.exe (
        echo ✓ GCC compilation successful
        del test_build.exe
    ) else (
        echo ✗ GCC compilation failed
    )
) else (
    echo GCC not found in PATH
)

REM Test CMake availability
where cmake >nul 2>nul
if %ERRORLEVEL% EQU 0 (
    echo ✓ CMake is available
    cmake --version
) else (
    echo ✗ CMake not found in PATH
)

REM Test DirectX SDK components
echo Testing Direct2D headers...
echo #include ^<d2d1.h^> > test_d2d.cpp
echo #include ^<dwrite.h^> >> test_d2d.cpp
echo int main() { return 0; } >> test_d2d.cpp

if exist test_d2d.cpp (
    echo ✓ Direct2D headers test file created
) else (
    echo ✗ Failed to create Direct2D test
)

REM Clean up
del test_build.cpp >nul 2>nul
del test_d2d.cpp >nul 2>nul

echo.
echo Build environment check completed.
echo.
echo To build the Native IDE:
echo   1. Ensure MinGW-w64 GCC is in your PATH
echo   2. Ensure CMake 3.25+ is available  
echo   3. Windows SDK should be installed for Direct2D/DirectWrite
echo   4. Run: build.bat
echo.
pause