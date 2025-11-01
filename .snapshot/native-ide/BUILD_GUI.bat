@echo off
echo === btnBuilder - Zero-Config Build GUI ===
echo.

REM Check for Java
where java >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Java runtime not found.
    echo.
    echo This GUI requires Java 21+ to run: java --source 21 btnBuilder.java
    echo.
    echo Quick install options:
    echo   - Winget:  winget install EclipseAdoptium.Temurin.21.JDK
    echo   - Oracle:  https://www.oracle.com/java/technologies/downloads/
    echo   - Adoptium: https://adoptium.net/temurin/releases/?version=21
    echo.
    echo Alternative: Use native Windows builder in ..\NativeIDE\build-working.bat
    goto :end
)

REM Check Java version
java -version 2>&1 | findstr "21\|22\|23" >nul
if %ERRORLEVEL% NEQ 0 (
    echo [WARNING] Java 21+ recommended for --source flag support
    echo Attempting to compile and run...
    javac btnBuilder.java 2>nul
    if exist btnBuilder.class (
        java btnBuilder
        del btnBuilder.class
    ) else (
        echo [ERROR] Compilation failed. Install Java 21+
    )
    goto :end
)

REM Launch GUI with Java 21+ source mode
echo [LAUNCH] Starting btnBuilder GUI...
java --source 21 btnBuilder.java

:end
pause