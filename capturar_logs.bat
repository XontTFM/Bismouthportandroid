@echo off
setlocal EnableDelayedExpansion
title Bismuth - Captura de logs (logcat / Geode)

REM ============================================================
REM  Captura logs de crash de Geode/Bismuth desde un Android
REM  Requisitos: adb (Android Platform Tools) en el PATH o
REM  adb.exe pegado junto a este archivo.
REM ============================================================

set "OUTDIR=%~dp0crashlogs"
if not exist "%OUTDIR%" mkdir "%OUTDIR%"

where adb >nul 2>nul
if errorlevel 1 (
    if exist "%~dp0adb.exe" (
        set "PATH=%PATH%;%~dp0"
    ) else (
        echo [ERROR] adb no encontrado.
        echo Descarga "Android Platform Tools", agregalo al PATH
        echo o pega adb.exe junto a este .bat.
        pause
        exit /b 1
    )
)

:MENU
cls
echo =====================================================
echo   Bismuth - Captura de logs de Geode (Android)
echo =====================================================
echo   Conecta el celular por USB con "Depuracion USB"
echo   activa (Ajustes - Opciones de desarrollador).
echo.
echo   1  Ver dispositivos conectados
echo   2  Volcar CRASH ya ocurrido (rapido)
echo   3  Capturar EN VIVO y reproducir el crash
echo   4  Descargar crashlogs de Geode del celular
echo   5  Abrir carpeta de logs
echo   0  Salir
echo.
set "OPT="
set /p OPT="Opcion: "

if "%OPT%"=="1" goto DEVICES
if "%OPT%"=="2" goto DUMPCRASH
if "%OPT%"=="3" goto LIVE
if "%OPT%"=="4" goto PULLGEODE
if "%OPT%"=="5" goto OPENFOLDER
if "%OPT%"=="0" exit /b 0
goto MENU

:DEVICES
echo.
adb devices -l
echo.
echo Si aparece "unauthorized", desbloquea el celular y
echo acepta el permiso de depuracion USB.
echo.
pause
goto MENU

:DUMPCRASH
call :TIMESTAMP
set "RAW=%OUTDIR%\crash_!TS!.txt"
echo Volcando buffers de logcat...
adb logcat -b crash -d -v time > "!RAW!" 2>nul
adb logcat -b main  -d -v time >> "!RAW!" 2>nul
adb logcat -b system -d -v time >> "!RAW!" 2>nul
call :FILTER "!RAW!"
echo.
echo Log completo: !RAW!
echo Resumen     : !FILT!
echo.
pause
goto MENU

:LIVE
call :TIMESTAMP
set "RAW=%OUTDIR%\vivo_!TS!.txt"
echo.
echo Capturando en vivo... reproduce el crash AHORA en el celular.
echo (abre GD con el mod, haz que crashee)
echo Cuando el juego se cierre, vuelve aqui y pulsa Ctrl+C.
echo Log: !RAW!
echo.
adb logcat -v time > "!RAW!"
call :FILTER "!RAW!"
echo.
echo Log completo: !RAW!
echo Resumen     : !FILT!
echo.
pause
goto MENU

:PULLGEODE
call :TIMESTAMP
set "DEST=%OUTDIR%\geode_!TS!"
echo.
echo Descargando crashlogs de Geode...
adb pull "/storage/emulated/0/Android/media/com.geode.launcher/crashlogs" "!DEST!"
if errorlevel 1 (
    echo.
    echo No se pudo con la ruta principal. Probando alternativas:
    adb pull "/storage/emulated/0/Android/data/com.geode.launcher/files/crashlogs" "!DEST!" 2>nul
    if errorlevel 1 (
        echo Rutas no encontradas. Esto existe en el celular:
        adb shell ls "/storage/emulated/0/Android/media" 2>nul
    )
)
echo.
pause
goto MENU

:OPENFOLDER
start "" "%OUTDIR%"
goto MENU

:TIMESTAMP
for /f %%i in ('powershell -NoProfile -Command "Get-Date -Format yyyy-MM-dd_HH-mm-ss"') do set "TS=%%i"
exit /b 0

:FILTER
set "FILT=%~dpn1_resumen.txt"
findstr /i /c:"bismuth" /c:"geode" /c:"fatal" /c:"SIGSEGV" /c:"SIGABRT" /c:"SIGILL" /c:"backtrace" /c:"linker" /c:"AndroidRuntime" /c:"F DEBUG" /c:"abort" /c:"cannot find" /c:"not found" /c:"undefined symbol" /c:"cocos" "%~1" > "!FILT!" 2>nul
exit /b 0
