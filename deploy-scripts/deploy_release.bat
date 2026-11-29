@echo off
setlocal enabledelayedexpansion

REM ---------- Paths ----------
set "SCRIPT_DIR=%~dp0"
for %%I in ("%SCRIPT_DIR%..") do set "PROJECT_ROOT=%%~fI"
set "BUILD_DIR=%PROJECT_ROOT%\build"
set "RELEASE_ROOT=%PROJECT_ROOT%\release-package"
set "APP_DIR=%RELEASE_ROOT%\ScreenTime"
set "EXE_NAME=ScreenTime.exe"
set "VERSION_FILE=%SCRIPT_DIR%version.txt"

for /f "usebackq delims=" %%V in ("%VERSION_FILE%") do set "APP_VERSION=%%V"
if "%APP_VERSION%"=="" set "APP_VERSION=2.0"

set "EXE_PATH=%~1"

if "%EXE_PATH%"=="" (
    REM 优先使用 pack_release 构建的 Release 版本，避免误挑到更新时间的 Debug 产物
    if exist "%BUILD_DIR%\mingw-release\bin\%EXE_NAME%" (
        set "EXE_PATH=%BUILD_DIR%\mingw-release\bin\%EXE_NAME%"
    )
)
if "%EXE_PATH%"=="" (
    REM 否则按修改时间取最新的 exe
    for /f "delims=" %%F in ('powershell -NoProfile -Command "Get-ChildItem -LiteralPath '%BUILD_DIR%' -Filter '%EXE_NAME%' -Recurse -ErrorAction SilentlyContinue ^| Sort-Object LastWriteTime -Descending ^| Select-Object -First 1 -ExpandProperty FullName"') do (
        if "!EXE_PATH!"=="" set "EXE_PATH=%%F"
    )
)
if "%EXE_PATH%"=="" (
    echo [ERROR] Could not find %EXE_NAME% under "%BUILD_DIR%".
    echo [TIP] Build first:
    echo        cmake --build build --config Release
    echo [TIP] Or pass exe path:
    echo        deploy_release.bat "D:\path\to\ScreenTime.exe"
    exit /b 1
)

REM 检查 exe 修改时间，提示是否太旧
for %%I in ("%EXE_PATH%") do (
    set "EXE_MTIME=%%~tI"
    set "EXE_SIZE=%%~zI"
)
echo [INFO] Using exe: %EXE_PATH%
echo [INFO] Modified : %EXE_MTIME%
echo [INFO] Size     : %EXE_SIZE% bytes

if /i not "%QT_DIR%"=="" (
    set "PATH=%QT_DIR%\bin;%PATH%"
)
where windeployqt >nul 2>nul
if errorlevel 1 (
    if exist "D:\Qt\6.11.1\mingw_64\bin\windeployqt.exe" (
        set "PATH=D:\Qt\6.11.1\mingw_64\bin;%PATH%"
    )
)

where windeployqt >nul 2>nul
if errorlevel 1 (
    echo [ERROR] windeployqt not found in PATH.
    echo [TIP] Open Qt MinGW prompt or set QT_DIR, e.g.:
    echo        set QT_DIR=D:\Qt\6.11.1\mingw_64
    exit /b 1
)

echo [INFO] Project root : %PROJECT_ROOT%
echo [INFO] Version      : %APP_VERSION%
echo [INFO] Output dir   : %APP_DIR%

if exist "%APP_DIR%" (
    echo [INFO] Cleaning old release folder...
    rmdir /s /q "%APP_DIR%" 2>nul
    if exist "%APP_DIR%" (
        echo [ERROR] Cannot remove "%APP_DIR%".
        echo [TIP] Close Screen Time if it is running from the release folder, then retry.
    exit /b 1
)
)
mkdir "%APP_DIR%"

copy /y "%EXE_PATH%" "%APP_DIR%\%EXE_NAME%" >nul
if errorlevel 1 (
    echo [ERROR] Failed to copy executable.
    exit /b 1
)

echo [INFO] Running windeployqt...
windeployqt --release --no-translations "%APP_DIR%\%EXE_NAME%"
if errorlevel 1 (
    echo [ERROR] windeployqt failed.
    exit /b 1
)

set "ZIP_PATH=%RELEASE_ROOT%\ScreenTime_%APP_VERSION%.zip"
if exist "%ZIP_PATH%" del /f /q "%ZIP_PATH%"

echo [INFO] Creating zip for release distribution...
powershell -NoProfile -Command "Compress-Archive -Path '%APP_DIR%\*' -DestinationPath '%ZIP_PATH%' -Force"
if errorlevel 1 (
    echo [ERROR] Failed to create zip package.
    exit /b 1
)

echo.
echo [OK] Portable release ready:
echo      %APP_DIR%
echo [OK] Update zip ready:
echo      %ZIP_PATH%
exit /b 0

