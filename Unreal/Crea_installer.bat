@echo off
rem Crea il gioco a se' e l'installer del cilindro. Chiudere prima Unreal. Dura 15-30 minuti.
setlocal
set "UE=%~1"
if "%UE%"=="" set "UE=D:\UE_5.9"
set "Q=%~dp0"
call "%UE%\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%Q%FuoriGiri.uproject" -noP4 -utf8output -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -iostore -compressed -prereqs -package -archive -archivedirectory="%Q%Saved\Pacchetto" -unattended -nodebuginfo
if errorlevel 1 (echo Creazione non riuscita. & pause & exit /b 1)
powershell -NoProfile -ExecutionPolicy Bypass -File "%Q%Strumenti\installer\crea_setup.ps1" -Gioco "%Q%Saved\Pacchetto\Windows" -Uscita "%Q%Saved\FuoriGiri_Cilindro_Setup.exe"
pause
