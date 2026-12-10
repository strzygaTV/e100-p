@echo off
chcp 65001 >nul
title NAPIERDALATOR Eltron 100 - budowanie wtyczki VST3 i programu
cd /d "%~dp0"
echo.
echo ===== NAPIERDALATOR - Eltron 100 (VST3 + osobny program) =====
echo by Ron Cyanide / FEKALIA DIABLA
echo Pierwszy raz trwa kilka-kilkanascie minut (pobiera JUCE z internetu).
echo.
set "VSW=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSW%" goto brakvs
for /f "usebackq delims=" %%i in (`"%VSW%" -latest -products * -property installationPath`) do set "VSDIR=%%i"
if not defined VSDIR goto brakvs
for /f "usebackq tokens=1 delims=." %%v in (`"%VSW%" -latest -products * -property installationVersion`) do set "VSMAJOR=%%v"
call "%VSDIR%\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 >nul 2>&1
where git >nul 2>&1
if errorlevel 1 goto brakgit
where cmake >nul 2>&1
if errorlevel 1 goto brakcmake
set "GEN="
set "ARCH="
where ninja >nul 2>&1
if not errorlevel 1 goto uzyjninja
if "%VSMAJOR%"=="18" goto vs2026
set GEN=-G "Visual Studio 17 2022"
set ARCH=-A x64
goto konfiguruj
:vs2026
set GEN=-G "Visual Studio 18 2026"
set ARCH=-A x64
goto konfiguruj
:uzyjninja
set GEN=-G Ninja -DCMAKE_BUILD_TYPE=Release
:konfiguruj
if exist "build\CMakeCache.txt" del /q "build\CMakeCache.txt" >nul 2>&1
if exist "build\CMakeFiles" rmdir /s /q "build\CMakeFiles" >nul 2>&1
echo [1/2] Konfiguracja...
cmake -B build %GEN% %ARCH% > log.txt 2>&1
if errorlevel 1 goto blad
echo [2/2] Kompilacja...
cmake --build build --config Release >> log.txt 2>&1
if errorlevel 1 goto blad
set "VST="
for /d /r "build" %%d in (*.vst3) do if not defined VST set "VST=%%d"
if not defined VST goto blad
set "EXE="
for /r "build" %%f in (NAPIERDALATOR.exe) do if exist "%%f" if not defined EXE set "EXE=%%f"
if exist "GOTOWE" rmdir /s /q "GOTOWE"
mkdir "GOTOWE"
mkdir "GOTOWE\Wtyczka VST3"
mkdir "GOTOWE\Osobny program"
xcopy /e /i /q /y "%VST%" "GOTOWE\Wtyczka VST3\NAPIERDALATOR.vst3" >nul
if defined EXE copy /y "%EXE%" "GOTOWE\Osobny program\NAPIERDALATOR Eltron 100.exe" >nul
echo.
echo GOTOWE.
echo  - Wtyczka:  %CD%\GOTOWE\Wtyczka VST3\NAPIERDALATOR.vst3
echo    skopiuj folder "NAPIERDALATOR.vst3" do:  C:\Program Files\Common Files\VST3
echo    (potrzebne uprawnienia administratora), potem przeskanuj wtyczki w programie muzycznym (Reaper, Cubase, FL...).
echo  - Osobny program:  %CD%\GOTOWE\Osobny program\NAPIERDALATOR Eltron 100.exe
echo    uruchom, kliknij "Options" u gory i wybierz interfejs audio (ASIO / WASAPI).
echo.
start "" "GOTOWE"
pause
exit /b 0
:brakvs
echo BRAK Visual Studio (Build Tools z "Desktop development with C++").
goto koniec
:brakgit
echo BRAK Git - zainstaluj Git for Windows.
goto koniec
:brakcmake
echo BRAK CMake - zainstaluj CMake.
goto koniec
:blad
echo.
echo BLAD budowania - szczegoly w pliku log.txt (wyslij go mi).
:koniec
pause
exit /b 1
