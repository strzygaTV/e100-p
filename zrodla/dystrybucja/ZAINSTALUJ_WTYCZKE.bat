@echo off
chcp 65001 >nul
title NAPIERDALATOR - Eltronus - instalacja wtyczki VST3
cd /d "%~dp0"
net session >nul 2>&1
if errorlevel 1 (
    echo Potrzebna zgoda administratora - za chwile Windows o nia zapyta...
    set "ELTRONUS_SELF=%~f0"
    powershell -NoProfile -Command "Start-Process -FilePath $env:ELTRONUS_SELF -Verb RunAs"
    exit /b
)
echo.
echo ===== NAPIERDALATOR - Eltronus =====
echo by Ron Cyanide / FEKALIA DIABLA
echo.
if not exist "Wtyczka VST3\NAPIERDALATOR.vst3" goto brak
if "%CommonProgramFiles%"=="" goto blad
set "CEL=%CommonProgramFiles%\VST3"
if not exist "%CEL%" mkdir "%CEL%"
rem Stara wtyczka moze byc wlasnie uzywana przez program muzyczny: wtedy dostaje koncowke .stare, a nowa wchodzi na jej miejsce.
set "BIN=%CEL%\NAPIERDALATOR.vst3\Contents\x86_64-win"
if exist "%BIN%\NAPIERDALATOR.vst3.stare" del /q "%BIN%\NAPIERDALATOR.vst3.stare" >nul 2>&1
if exist "%BIN%\NAPIERDALATOR.vst3" ren "%BIN%\NAPIERDALATOR.vst3" "NAPIERDALATOR.vst3.stare" >nul 2>&1
xcopy /e /i /q /y "Wtyczka VST3\NAPIERDALATOR.vst3" "%CEL%\NAPIERDALATOR.vst3" >nul
if errorlevel 1 goto blad
echo GOTOWE. Wtyczka skopiowana do: %CEL%\NAPIERDALATOR.vst3
echo Teraz otworz (albo uruchom ponownie) swoj program muzyczny (Reaper, Cubase, FL Studio...) i przeskanuj wtyczki. Szukaj nazwy NAPIERDALATOR.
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
