@echo off
echo ========================================
echo  Building task_01_ii02925 with CMake...
echo ========================================

if not exist build mkdir build
cmake -S . -B build
if %errorlevel% neq 0 (
    echo [ERROR] CMake configuration failed!
    pause
    exit /b %errorlevel%
)

cmake --build build
if %errorlevel% neq 0 (
    echo [ERROR] Build failed!
    pause
    exit /b %errorlevel%
)

echo ========================================
echo  Build completed successfully!
echo ========================================
pause