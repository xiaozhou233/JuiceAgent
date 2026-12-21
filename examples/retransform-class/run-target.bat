@echo off
setlocal
cd /d "%~dp0"

if not exist target.jar (
    echo [ERROR] target.jar not found. Run build.bat first.
    exit /b 1
)

java -jar target.jar
