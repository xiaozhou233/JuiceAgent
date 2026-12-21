@echo off
setlocal
pushd "%~dp0"

set "BIN_DIR=..\..\build\bin"
for %%F in (injector.exe libinject.dll libloader.dll libagent.dll) do (
    if not exist "%BIN_DIR%\%%F" (
        echo [ERROR] Missing %BIN_DIR%\%%F
        echo         Build JuiceAgent first: cmake --build build
        goto :error
    )
)

set "BRIDGE_JAR="
for %%F in ("..\..\tools\JuiceAgent-Bridge-*.jar") do (
    if exist "%%~fF" set "BRIDGE_JAR=%%~fF"
)
if not defined BRIDGE_JAR (
    for %%F in ("..\..\tests\lib\JuiceAgent-Bridge-*.jar") do (
        if exist "%%~fF" set "BRIDGE_JAR=%%~fF"
    )
)
if not defined BRIDGE_JAR (
    echo [ERROR] JuiceAgent-Bridge jar not found under tools or tests\lib.
    goto :error
)

if exist out rmdir /s /q out
if exist target.jar del /q target.jar
if exist plugin.jar del /q plugin.jar
if exist payload.jar del /q payload.jar
mkdir out\target
mkdir out\plugin
mkdir out\payload

echo === Compiling target ===
javac -encoding UTF-8 --release 8 -Xlint:-options -d out\target target\Sample.java target\TargetApp.java
if errorlevel 1 goto :error

echo === Compiling plugin ===
javac -encoding UTF-8 --release 8 -Xlint:-options -d out\plugin plugin\Plugin.java
if errorlevel 1 goto :error

echo === Compiling generated class ===
javac -encoding UTF-8 --release 8 -Xlint:-options -d out\payload generated\Generated.java
if errorlevel 1 goto :error

echo === Compiling payload against %BRIDGE_JAR% ===
javac -encoding UTF-8 --release 8 -Xlint:-options -cp "%BRIDGE_JAR%" -d out\payload payload\BridgeDemo.java
if errorlevel 1 goto :error

echo === Packaging target.jar ===
jar --create --file target.jar --main-class demo.TargetApp -C out\target .
if errorlevel 1 goto :error

echo === Packaging plugin.jar ===
jar --create --file plugin.jar -C out\plugin .
if errorlevel 1 goto :error

echo === Packaging payload.jar ===
jar --create --file payload.jar -C out\payload .
if errorlevel 1 goto :error

rmdir /s /q out

echo === Copying JuiceAgent runtime binaries ===
for %%F in (injector.exe libinject.dll libloader.dll libagent.dll) do (
    copy /y "%BIN_DIR%\%%F" . >nul
    if errorlevel 1 goto :error
)

echo.
echo Build finished.
echo   1. Run run-target.bat and note the target PID.
echo   2. Run inject.bat ^<PID^> to run the Bridge API demo.
popd
exit /b 0

:error
echo.
echo Build failed.
popd
exit /b 1
