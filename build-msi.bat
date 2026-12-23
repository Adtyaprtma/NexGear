@echo off
REM Build MSI installer untuk NexGear
REM Prerequisite: WiX Toolset 3.14+ installed

setlocal enabledelayedexpansion

REM Check if WiX is installed
where heat.exe >nul 2>&1
if errorlevel 1 (
    echo ERROR: WiX Toolset tidak ditemukan.
    echo Install dari: https://wixtoolset.org/releases/
    exit /b 1
)

echo Building NexGear MSI Installer...

set SOURCE_DIR=%~dp0
set BUILD_DIR=%SOURCE_DIR%build-msi
set OBJ_DIR=%BUILD_DIR%\obj
set BIN_DIR=%SOURCE_DIR%build-ninja\Release

if not exist "%OBJ_DIR%" mkdir "%OBJ_DIR%"

REM Generate heat output untuk assets folder
echo Generating file references...
heat.exe dir "%SOURCE_DIR%assets" -o "%OBJ_DIR%\assets.wxs" -gg -srd -sfrag -var var.AssetsDir

REM Compile WiX source files
echo Compiling WiX sources...
candle.exe -o "%OBJ_DIR%\NexGear.wixobj" ^
  -d NexGearExePath="%BIN_DIR%\NexGear.exe" ^
  -d ProjectDir="%SOURCE_DIR%" ^
  -d AssetsDir="%SOURCE_DIR%assets" ^
  "%SOURCE_DIR%installer\NexGear.wxs"

candle.exe -o "%OBJ_DIR%\assets.wixobj" "%OBJ_DIR%\assets.wxs"

REM Link to create MSI
echo Linking MSI...
light.exe -o "%BUILD_DIR%\NexGear.msi" ^
  "%OBJ_DIR%\NexGear.wixobj" ^
  "%OBJ_DIR%\assets.wixobj" ^
  -ext WixUIExtension

if exist "%BUILD_DIR%\NexGear.msi" (
    echo.
    echo SUCCESS! MSI created at:
    echo %BUILD_DIR%\NexGear.msi
) else (
    echo ERROR: MSI build failed
    exit /b 1
)
