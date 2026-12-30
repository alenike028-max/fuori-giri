@echo off
setlocal enabledelayedexpansion
cd /d "%~dp0"
set "UE="
for %%V in (5.9 5.8 5.7 5.6 5.5 5.4 5.3) do if not defined UE (
  for /f "tokens=2,*" %%A in ('reg query "HKLM\SOFTWARE\EpicGames\Unreal Engine\%%V" /v InstalledDirectory 2^>nul ^| find "InstalledDirectory"') do set "UE=%%B"
)
rem Le versioni recenti di Epic non sempre registrano Unreal in Windows: lo cerco anche nelle cartelle abituali.
for %%V in (5.9 5.8 5.7 5.6 5.5 5.4 5.3) do for %%D in (C D E F G) do for %%P in ("%%D:\UE_%%V" "%%D:\Epic\UE_%%V" "%%D:\Epic Games\UE_%%V" "%%D:\Program Files\Epic Games\UE_%%V") do (
  if not defined UE if exist "%%~P\Engine\Build\BatchFiles\Build.bat" set "UE=%%~P"
)
if not defined UE echo Unreal Engine 5 non trovato. Installalo dall'Epic Games Launcher e riprova.& pause & exit /b 1
echo Uso Unreal in: %UE%
rem Il manichino di Epic e provvisorio e non puo stare nella repository pubblica: lo copio da Unreal.
if not exist "Content\Characters\Mannequins" xcopy /e /i /q "%UE%\Templates\TemplateResources\High\Characters\Content\Mannequins" "Content\Characters\Mannequins"
echo Compilo: la prima volta ci vuole qualche minuto...
call "%UE%\Engine\Build\BatchFiles\Build.bat" FuoriGiriEditor Win64 Development -Project="%CD%\FuoriGiri.uproject" -WaitMutex > compilazione.txt 2>&1
if errorlevel 1 echo Compilazione non riuscita. Manda in chat il file compilazione.txt& start "" notepad compilazione.txt& pause & exit /b 1
if not exist "Content\Mappe" (
  echo Prima apertura: Unreal importa da solo ambienti e materiali. Puo volerci mezz'ora: non chiuderlo.
  start "" /wait "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%CD%\FuoriGiri.uproject" -ExecutePythonScript="%CD:\=/%/Content/Python/importa_ambienti.py"
  if errorlevel 1 echo Importazione non riuscita. Manda in chat il file Saved\Logs\FuoriGiri.log& pause & exit /b 1
)
if not exist "Content\Characters\Elia\SKM_Elia.uasset" call :elia
if not exist "Content\Motore\Sala\sala_parete.uasset" call :sala
start "" "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%CD%\FuoriGiri.uproject"
exit /b 0

:elia
rem Elia usa lo scheletro di Epic, quindi si crea sul PC. Serve Blender; senza, resta il manichino.
set "BL="
for /d %%B in ("%ProgramFiles%\Blender Foundation\Blender *") do set "BL=%%~B\blender.exe"
if not defined BL echo Blender non trovato: per ora Elia avra il corpo del manichino.& exit /b 0
echo Creo Elia: qualche minuto...
set "CMDUE=%UE%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
set "PY=%CD:\=/%/Content/Python/importa_elia.py"
set "FUORIGIRI_ELIA=esporta"
"%CMDUE%" "%CD%\FuoriGiri.uproject" -run=pythonscript -script="%PY%" -unattended -nosplash -AllowCommandletRendering >nul
"%BL%" -b --factory-startup -P "Strumenti\crea_elia.py" -- "Intermediate\Elia\manichino.fbx" "Intermediate\Elia\SKM_Elia.fbx" >nul
set "FUORIGIRI_ELIA=importa"
"%CMDUE%" "%CD%\FuoriGiri.uproject" -run=pythonscript -script="%PY%" -unattended -nosplash -AllowCommandletRendering >nul
if not exist "Content\Characters\Elia\SKM_Elia.uasset" echo Elia non creato: per ora avra il corpo del manichino.
exit /b 0


:sala
rem Pezzi e materiali del cilindro, piu il gesto della riparazione (con Blender e il manichino gia esportato).
echo Preparo la sala del cilindro...
set "BL="
for /d %%B in ("%ProgramFiles%\Blender Foundation\Blender *") do set "BL=%%~B\blender.exe"
if defined BL if exist "Intermediate\Elia\manichino.fbx" "%BL%" -b --factory-startup -P "Strumenti\crea_gesto.py" -- "Intermediate\Elia\manichino.fbx" "Intermediate\Elia\AS_Elia_Ripara.fbx" >nul
"%UE%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%CD%\FuoriGiri.uproject" -run=pythonscript -script="%CD:\=/%/Content/Python/importa_sala.py" -unattended -nosplash -AllowCommandletRendering >nul
"%UE%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%CD%\FuoriGiri.uproject" -run=pythonscript -script="%CD:\=/%/Content/Python/importa_giganti.py" -unattended -nosplash -AllowCommandletRendering >nul
if not exist "Content\Motore\Sala\sala_parete.uasset" echo Sala non importata: il cilindro avra forme semplici.
exit /b 0
