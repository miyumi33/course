@echo off
chcp 65001 >nul
cd /d "%~dp0"

set "EXE=bin\Release\TextSim.exe"
if not exist "%EXE%" set "EXE=bin\Debug\TextSim.exe"
if not exist "%EXE%" (
    echo [ERROR] TextSim.exe not found.
    echo Build the project in Code::Blocks first ^(press F9^).
    pause
    exit /b 1
)

echo.
echo ================================================================
echo   Figure 2  -  Group A : two IDENTICAL articles  (expect 1.0000)
echo ================================================================
echo.
"%EXE%" a1.txt a2.txt
echo.
echo   ---- screenshot this window, then press any key ----
pause >nul

cls
echo.
echo ================================================================
echo   Figure 3  -  Group B : same article, 4 sentences rewritten
echo ================================================================
echo.
"%EXE%" b1.txt b2.txt
echo.
echo   ---- screenshot this window, then press any key ----
pause >nul

cls
echo.
echo ================================================================
echo   Figure 4  -  Group C : two UNRELATED articles
echo ================================================================
echo.
"%EXE%" c1.txt c2.txt
echo.
echo   ---- screenshot this window, then press any key ----
pause >nul

cls
echo.
echo ================================================================
echo   BONUS  -  Group C again, with stop-word filtering ON
echo   (word-level metrics count content words only)
echo ================================================================
echo.
"%EXE%" c1.txt c2.txt -f
echo.
echo   ---- screenshot this window to finish ----
pause
