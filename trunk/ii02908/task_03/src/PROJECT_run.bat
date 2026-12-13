@echo off
cd /d "%~dp0"

echo =======================================
echo [1/3] Configuring CMake...
echo =======================================
cmake -S . -B build
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] CMake configuration failed.
    pause
    exit /b %ERRORLEVEL%
)

echo.
echo =======================================
echo [2/3] Building project (Release)...
echo =======================================
cmake --build build --config Release
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Build failed.
    pause
    exit /b %ERRORLEVEL%
)

echo.
echo =======================================
echo [3/3] Running the program...
echo =======================================
build\Release\otis.exe
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Program finished with an error code.
)

pause
