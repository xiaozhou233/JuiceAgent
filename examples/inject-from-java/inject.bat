@echo off
setlocal
cd /d "%~dp0"

if not exist out\injector\InjectJava.class (
    echo [ERROR] Injector classes not found. Run build.bat first.
    exit /b 1
)

if "%~1"=="" (
    java -cp "out\injector" InjectJava
) else (
    java -cp "out\injector" InjectJava %~1
)
