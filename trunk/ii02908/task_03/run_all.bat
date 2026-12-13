@echo off
setlocal enabledelayedexpansion

:: --- 1. Переход в папку с батником и нормализация путей ---
cd /d "%~dp0"
set "PROJECT_ROOT=%~dp0"
:: Убираем слэш в конце, если он есть
if "%PROJECT_ROOT:~-1%"=="\" set "PROJECT_ROOT=%PROJECT_ROOT:~0,-1%"

set "BUILD_DIR=%PROJECT_ROOT%\build"
set "COVERAGE_DIR=%PROJECT_ROOT%\coverage"
set "OPENCPPCOVERAGE=C:\Program Files\OpenCppCoverage\OpenCppCoverage.exe"

:: --- Doxygen ---
set "DOXYGEN=doxygen"
set "DOXYFILE=%PROJECT_ROOT%\Doxyfile"
:: OUTPUT_DIRECTORY = doc относительно расположения Doxyfile
set "DOC_HTML_DIR=%PROJECT_ROOT%\doc\html"

:: Проверка наличия OpenCppCoverage
if not exist "%OPENCPPCOVERAGE%" (
    echo [ERROR] OpenCppCoverage not found at "%OPENCPPCOVERAGE%"
    echo Please install it or adjust the path in this script.
    pause
    exit /b 1
)

:: Проверка наличия Doxygen
where %DOXYGEN% >nul 2>&1
if %errorlevel% neq 0 (
    if not exist "%DOXYGEN%" (
        echo [ERROR] Doxygen not found. Install it or set DOXYGEN variable to full path.
        pause
        exit /b 1
    )
)

:: Проверка наличия Doxyfile
if not exist "%DOXYFILE%" (
    echo [ERROR] Doxyfile not found at "%DOXYFILE%"
    pause
    exit /b 1
)

echo ========================================
echo  1. Configuring CMake (Visual Studio 2022)
echo ========================================
:: Используем вызов через call и жесткие кавычки
call cmake -S "%PROJECT_ROOT%" -B "%BUILD_DIR%" -G "Visual Studio 17 2022" -A x64
if %errorlevel% neq 0 (
    echo [ERROR] CMake configuration failed.
    pause
    exit /b 1
)

echo.
echo ========================================
echo  2. Building (Debug configuration)
echo ========================================
call cmake --build "%BUILD_DIR%" --config Debug
if %errorlevel% neq 0 (
    echo [ERROR] Build failed.
    pause
    exit /b 1
)

echo.
echo ========================================
echo  3. Running tests via CTest
echo ========================================
ctest --test-dir "%BUILD_DIR%" -C Debug --output-on-failure
if %errorlevel% neq 0 (
    echo [WARNING] Some tests failed. Coverage will still be generated.
)

echo.
echo ========================================
echo  4. Generating coverage report
echo ========================================
if exist "%COVERAGE_DIR%" rmdir /s /q "%COVERAGE_DIR%"
mkdir "%COVERAGE_DIR%"

set "COVERAGE_RAW=%COVERAGE_DIR%\raw_data.cov"

echo Running OpenCppCoverage...
for %%f in ("%BUILD_DIR%\Debug\test_*.exe") do (
    echo Collecting coverage for %%~nxf...
    
    :: Если файл с данными уже существует, используем его как входной (--input_coverage)
    if exist "%COVERAGE_RAW%" (
        call "%OPENCPPCOVERAGE%" --sources "%PROJECT_ROOT%\src" --modules "%%f" --input_coverage "%COVERAGE_RAW%" --export_type binary:"%COVERAGE_RAW%" "%%f"
    ) else (
        call "%OPENCPPCOVERAGE%" --sources "%PROJECT_ROOT%\src" --modules "%%f" --export_type binary:"%COVERAGE_RAW%" "%%f"
    )
)

echo Merging coverage and generating HTML...
call "%OPENCPPCOVERAGE%" --sources "%PROJECT_ROOT%\src" --input_coverage "%COVERAGE_RAW%" --export_type html:"%COVERAGE_DIR%" --export_type cobertura:"%COVERAGE_DIR%\coverage.xml"

if %errorlevel% neq 0 (
    echo [ERROR] Coverage generation failed.
    pause
    exit /b 1
)

echo.
echo ========================================
echo  Coverage report generated!
echo  Location: %COVERAGE_DIR%\index.html
echo ========================================

echo.
echo ========================================
echo  5. Generating Doxygen documentation
echo ========================================
:: Удаляем старую документацию, чтобы не оставалось устаревших файлов
if exist "%PROJECT_ROOT%\doc" rmdir /s /q "%PROJECT_ROOT%\doc"

:: Запуск Doxygen из корня проекта — OUTPUT_DIRECTORY=doc задан относительно Doxyfile
pushd "%PROJECT_ROOT%"
call %DOXYGEN% "%DOXYFILE%"
set "DOXYGEN_ERR=%errorlevel%"
popd

if %DOXYGEN_ERR% neq 0 (
    echo [ERROR] Doxygen failed with exit code %DOXYGEN_ERR%.
    pause
    exit /b 1
)

if not exist "%DOC_HTML_DIR%\index.html" (
    echo [ERROR] Doxygen finished, but "%DOC_HTML_DIR%\index.html" not found.
    echo Check OUTPUT_DIRECTORY / GENERATE_HTML in Doxyfile.
    pause
    exit /b 1
)

echo.
echo ========================================
echo  Doxygen documentation generated!
echo  Location: %DOC_HTML_DIR%\index.html
echo ========================================

start "" "%COVERAGE_DIR%\index.html"
start "" "%DOC_HTML_DIR%\index.html"
pause
endlocal
