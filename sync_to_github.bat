@echo off
chcp 65001 >nul
cd /d "%~dp0"

echo ================================================================
echo   Sync TextSim  to  https://github.com/miyumi33/course
echo ================================================================
echo.

git rev-parse --git-dir >nul 2>&1
if errorlevel 1 (
    echo [ERROR] This folder is not a git repository.
    pause
    exit /b 1
)

git add -A
git commit -m "update: %DATE% %TIME%" >nul 2>&1

echo Pushing to origin/main ...
git push -u origin main
if errorlevel 1 goto FAIL

echo.
echo [OK] Pushed: https://github.com/miyumi33/course
echo.
pause
exit /b 0

:FAIL
echo.
echo [FAILED] Common reasons:
echo    1. The repository "course" does not exist on GitHub yet.
echo       Open https://github.com/new , name it "course",
echo       do NOT tick "Add a README file", then click Create.
echo    2. First push needs a login. In the popup window choose
echo       "Sign in with your browser" and authorize.
echo.
echo Opening https://github.com/new for you ...
start "" "https://github.com/new?name=course"
echo.
pause
exit /b 1
