@echo off
setlocal
cd /d "%~dp0"

echo =======================================
echo  [STEP 1/4] Compiling and Testing...
echo =======================================
if not exist build mkdir build
cd build
cmake .. -G "Ninja" > nul
cmake --build .
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Build failed!
    pause
    exit /b %ERRORLEVEL%
)

.\run_tests.exe
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Tests failed!
    pause
    exit /b %ERRORLEVEL%
)

echo.
echo =======================================
echo  [STEP 2/4] Running Simulation...
echo =======================================
REM Запускаем программу, чтобы она создала result.csv и график
.\ii02918_task_03.exe

cd ..

echo.
echo =======================================
echo  [STEP 3/4] Generating Doxygen Docs...
echo =======================================
doxygen Doxyfile
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Doxygen generation failed!
    pause
    exit /b %ERRORLEVEL%
)

echo.
echo =======================================
echo  [STEP 4/4] Opening Documentation...
echo =======================================
REM Открываем документацию в Chrome
start chrome "file:///%CD%/doc/html/index.html"

echo.
echo =======================================
echo  Execution Finished Successfully!
echo =======================================
echo  Documentation: doc/html/index.html
echo  Plot: build/result_plot.png
echo =======================================
pause
endlocal