@echo off
setlocal enabledelayedexpansion
cd /d "%~dp0"
set "UE="
for %%V in (5.9 5.8 5.7 5.6 5.5 5.4 5.3) do if not defined UE (
  for /f "tokens=2,*" %%A in ('reg query "HKLM\SOFTWARE\EpicGames\Unreal Engine\%%V" /v InstalledDirectory 2^>nul ^| find "InstalledDirectory"') do set "UE=%%B"
)
if not defined UE echo Unreal Engine 5 non trovato. Installalo dall'Epic Games Launcher e riprova.& pause & exit /b 1
echo Uso Unreal in: %UE%
echo Compilo: la prima volta ci vuole qualche minuto...
call "%UE%\Engine\Build\BatchFiles\Build.bat" FuoriGiriEditor Win64 Development -Project="%CD%\FuoriGiri.uproject" -WaitMutex > compilazione.txt 2>&1
if errorlevel 1 echo Compilazione non riuscita. Manda in chat il file compilazione.txt& start "" notepad compilazione.txt& pause & exit /b 1
if exist "Content\Mappe" (
  start "" "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%CD%\FuoriGiri.uproject"
) else (
  echo Prima apertura: Unreal importa da solo ambienti e materiali. Non chiuderlo.
  start "" "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%CD%\FuoriGiri.uproject" -ExecutePythonScript="%CD:\=/%/Content/Python/importa_ambienti.py"
)
