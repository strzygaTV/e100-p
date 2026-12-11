@echo off
chcp 65001 >nul
title NAPIERDALATOR - Eltron 100 - instalacja wtyczki VST3
cd /d "%~dp0"
net session >nul 2>&1
if errorlevel 1 (
    echo Potrzebna zgoda administratora - za chwile Windows o nia zapyta...
    set "ELTRON_SELF=%~f0"
    powershell -NoProfile -Command "Start-Process -FilePath $env:ELTRON_SELF -Verb RunAs"
    exit /b
)
echo.
echo ===== NAPIERDALATOR - Eltron 100 (1.0) =====
echo by Ron Cyanide / FEKALIA DIABLA
echo.
if not exist "Wtyczka VST3\NAPIERDALATOR.vst3" goto brak
if "%CommonProgramFiles%"=="" goto blad
set "CEL=%CommonProgramFiles%\VST3"
if not exist "%CEL%" mkdir "%CEL%"
if exist "%CEL%\NAPIERDALATOR.vst3" rmdir /s /q "%CEL%\NAPIERDALATOR.vst3"
xcopy /e /i /q /y "Wtyczka VST3\NAPIERDALATOR.vst3" "%CEL%\NAPIERDALATOR.vst3" >nul
if errorlevel 1 goto blad
echo GOTOWE. Wtyczka skopiowana do: %CEL%\NAPIERDALATOR.vst3
echo Teraz otworz swoj program muzyczny (Reaper, Cubase, FL Studio...) i przeskanuj wtyczki. Szukaj nazwy NAPIERDALATOR.
echo.
pause
exit /b 0
:brak
echo Nie widze folderu "Wtyczka VST3". Najpierw rozpakuj caly plik ZIP, potem uruchom ten plik jeszcze raz.
pause
exit /b 1
:blad
echo Nie udalo sie skopiowac. Zamknij program muzyczny i sprobuj ponownie albo skopiuj folder recznie (opis w CZYTAJ.txt).
pause
exit /b 1
