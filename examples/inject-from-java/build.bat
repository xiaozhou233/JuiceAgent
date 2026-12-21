@echo off
setlocal
pushd "%~dp0"

set "BIN_DIR=..\..\build\bin"
for %%F in (libinject.dll libloader.dll libagent.dll) do (
    if not exist "%BIN_DIR%\%%F" (
        echo [ERROR] Missing %BIN_DIR%\%%F
        echo         Build JuiceAgent first: cmake --build build
        goto :error
    )
)

if exist out rmdir /s /q out
if exist payload.jar del /q payload.jar
if exist target.jar del /q target.jar
mkdir out\payload
mkdir out\target
mkdir out\injector

echo === Compiling payload ===
javac -encoding UTF-8 --release 8 -Xlint:-options -d out\payload payload\Main.java
if errorlevel 1 goto :error

echo === Compiling target ===
javac -encoding UTF-8 --release 8 -Xlint:-options -d out\target target\TargetApp.java
if errorlevel 1 goto :error

echo === Compiling Java injector ===
javac -encoding UTF-8 --release 8 -Xlint:-options -d out\injector injector\cn\xiaozhou233\juiceagent\injector\Injector.java injector\InjectJava.java
if errorlevel 1 goto :error

echo === Packaging payload.jar ===
jar --create --file payload.jar -C out\payload .
if errorlevel 1 goto :error

echo === Packaging target.jar ===
jar --create --file target.jar --main-class TargetApp -C out\target .
if errorlevel 1 goto :error

rd /s /q out\payload
rd /s /q out\target

echo === Copying JuiceAgent runtime libraries ===
for %%F in (libinject.dll libloader.dll libagent.dll) do (
    copy /y "%BIN_DIR%\%%F" . >nul
    if errorlevel 1 goto :error
)

echo.
echo Build finished.
echo   1. Run run-target.bat and note the target PID.
echo   2. Run inject.bat ^<PID^> to inject through the JNI API.
popd
exit /b 0

:error
echo.
echo Build failed.
popd
exit /b 1
