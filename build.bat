@echo off
setlocal
cd /d "%~dp0"

where gcc >nul 2>nul
if errorlevel 1 if exist "%ProgramFiles%\CodeBlocks\MinGW\bin\gcc.exe" (
    set "PATH=%ProgramFiles%\CodeBlocks\MinGW\bin;%PATH%"
)

where gcc >nul 2>nul
if errorlevel 1 (
    echo [ERROR] gcc not found. Install MinGW-w64/Code::Blocks or add gcc to PATH.
    exit /b 1
)

if not exist bin\Release mkdir bin\Release
gcc -std=c17 -Wall -Wextra -O2 ^
    main.c textstat.c sentence.c compare.c similarity.c stopword.c report.c ui.c fileio.c ^
    -o bin\Release\TextSim.exe
if errorlevel 1 exit /b 1

echo Built bin\Release\TextSim.exe
