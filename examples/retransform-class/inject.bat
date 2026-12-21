@echo off
setlocal
cd /d "%~dp0"

if not exist injector.exe (
    echo [ERROR] injector.exe not found. Run build.bat first.
    exit /b 1
)

set "PID=%~1"
if "%PID%"=="" set /p "PID=Enter target JVM PID: "
if "%PID%"=="" (
    echo [ERROR] No PID given.
    exit /b 1
)

echo [*] Injecting into PID %PID% ...
injector.exe %PID% "%CD%\libloader.dll" "%CD%\libinject.dll"
if errorlevel 1 (
    echo [ERROR] Injection failed.
    exit /b 1
)
echo [*] Injection request sent. Check the target window for the retransformed output.
