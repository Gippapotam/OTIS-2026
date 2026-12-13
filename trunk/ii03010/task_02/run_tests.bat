@echo off
setlocal
set "OTIS_LAB=%~dp0."
set "OTIS_BUILD=%~dp0build"
set "OTIS_TESTS=%OTIS_BUILD%\bin\Debug\ii03010_task_02_tests.exe"
set "DOTNET_CLI_TELEMETRY_OPTOUT=1"
set "DOTNET_COVERAGE_TELEMETRY_OPTOUT=1"

if not exist "%OTIS_BUILD%\tmp" mkdir "%OTIS_BUILD%\tmp"
if errorlevel 1 exit /b 1
set "TEMP=%OTIS_BUILD%\tmp"
set "TMP=%OTIS_BUILD%\tmp"
set "OTIS_TEST_REPORT_READY=0"
set "OTIS_COVERAGE_REPORT_READY=0"
if exist "%OTIS_BUILD%\test-results.xml" del /q "%OTIS_BUILD%\test-results.xml"
if not exist "%OTIS_BUILD%\test-results.xml" set "OTIS_TEST_REPORT_READY=1"

echo [1/4] Configuring CMake...
cmake -S "%OTIS_LAB%" -B "%OTIS_BUILD%" -DBUILD_TESTING=ON
if errorlevel 1 exit /b 1

echo [2/4] Building...
cmake --build "%OTIS_BUILD%" --config Debug
if errorlevel 1 exit /b 1

echo [3/4] Running Google Test...
ctest --test-dir "%OTIS_BUILD%" -C Debug --output-on-failure --no-tests=error --output-junit "%OTIS_BUILD%\test-results.xml"
set "OTIS_TEST_EXIT=%ERRORLEVEL%"

call :measure_coverage
set "OTIS_COVERAGE_EXIT=%ERRORLEVEL%"
powershell.exe -NoProfile -File "%OTIS_LAB%\test\print_summary.ps1" -BuildDirectory "%OTIS_BUILD%" -TestExitCode %OTIS_TEST_EXIT% -CoverageExitCode %OTIS_COVERAGE_EXIT%
set "OTIS_SUMMARY_EXIT=%ERRORLEVEL%"
if not "%OTIS_TEST_EXIT%"=="0" exit /b %OTIS_TEST_EXIT%
if not "%OTIS_COVERAGE_EXIT%"=="0" exit /b %OTIS_COVERAGE_EXIT%
exit /b %OTIS_SUMMARY_EXIT%

:measure_coverage
echo [4/4] Measuring line coverage...
if exist "%OTIS_BUILD%\coverage.xml" del /q "%OTIS_BUILD%\coverage.xml"
if exist "%OTIS_BUILD%\coverage.xml" (
    echo Could not remove the previous coverage report. 1>&2
    exit /b 1
)
if defined OTIS_COVERAGE_EXE goto check_coverage
for /f "tokens=1,* delims==" %%A in ('findstr /b "CMAKE_GENERATOR_INSTANCE:" "%OTIS_BUILD%\CMakeCache.txt"') do set "OTIS_VS_INSTANCE=%%B"
if defined OTIS_VS_INSTANCE (
    set "OTIS_COVERAGE_EXE=%OTIS_VS_INSTANCE%\Common7\IDE\Extensions\Microsoft\CodeCoverage.Console\Microsoft.CodeCoverage.Console.exe"
)
if not exist "%OTIS_COVERAGE_EXE%" (
    set "OTIS_COVERAGE_EXE="
    for /f "delims=" %%A in ('where Microsoft.CodeCoverage.Console.exe 2^>nul') do if not defined OTIS_COVERAGE_EXE set "OTIS_COVERAGE_EXE=%%A"
)

:check_coverage
if not exist "%OTIS_COVERAGE_EXE%" (
    echo Microsoft.CodeCoverage.Console.exe was not found. Set OTIS_COVERAGE_EXE to its full path. 1>&2
    exit /b 1
)
"%OTIS_COVERAGE_EXE%" collect --settings "%OTIS_LAB%\test\coverage.config" --include-files "%OTIS_TESTS%" --output-format cobertura --output "%OTIS_BUILD%\coverage.xml" "%OTIS_TESTS%"
set "OTIS_COLLECT_EXIT=%ERRORLEVEL%"
if not exist "%OTIS_BUILD%\coverage.xml" (
    echo Coverage report was not generated. 1>&2
    exit /b 1
)
set "OTIS_COVERAGE_REPORT_READY=1"
exit /b %OTIS_COLLECT_EXIT%
