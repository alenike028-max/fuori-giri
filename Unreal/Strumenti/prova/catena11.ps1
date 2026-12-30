$s="C:\Users\User\AppData\Local\Temp\claude\s\023159178897\scratchpad"; $u="D:\Giochi\fuori-giri\Unreal"
$f="C:\Users\User\AppData\Local\Temp\claude\b08c2bec1f142f31\eddc005d-024a-43c7-a6e7-d29a69454a30\tasks\bebffnpk3.output"
if($args[0] -ne "subito"){ while(-not (Select-String $f -Pattern '^fine' -Quiet)){ Start-Sleep 5 } }
"== mappe"; Test-Path "$u\Content\Mappe\f2_parabrezza.umap","$u\Content\Mappe\d2_freni.umap"
$t=Get-Date
& "D:\UE_5.9\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$u\FuoriGiri.uproject" -noP4 -utf8output -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -iostore -compressed -prereqs -package -archive "-archivedirectory=$u\Saved\Pacchetto" -unattended -nodebuginfo | Out-File "$u\Saved\pacchetto.log" -Encoding utf8
$e=$LASTEXITCODE; "pacchetto $e in $([int]((Get-Date)-$t).TotalMinutes) min"
if($e){ Select-String "$u\Saved\pacchetto.log" -Pattern 'Error:|error C|BUILD FAILED' | Select-Object -First 15 | % { $_.Line.Substring(0,[math]::Min(260,$_.Line.Length)) }; "fine con errori"; exit 0 }
& powershell -NoProfile -ExecutionPolicy Bypass -File "$u\Strumenti\installer\crea_setup.ps1" -Gioco "$u\Saved\Pacchetto\Windows" -Uscita "$u\Saved\AQuarterTurn_Setup.exe"
$p="$u\Saved\ProvaPacchetto"; New-Item -ItemType Directory -Force $p | Out-Null; Remove-Item "$p\rapporto.txt" -ErrorAction SilentlyContinue
$g=Start-Process "$u\Saved\Pacchetto\Windows\FuoriGiri.exe" -ArgumentList "-autoprova=$($p -replace '\\','/')/rapporto.txt","-windowed","-ResX=1280","-ResY=720" -PassThru
$n=0; while(-not (Test-Path "$p\rapporto.txt") -and $n -lt 150){ Start-Sleep 5; $n++ }
if(Test-Path "$p\rapporto.txt"){ Get-Content "$p\rapporto.txt" } else { "NESSUN RAPPORTO dopo $($n*5) s"; Get-Process FuoriGiri* | Where-Object { $_.Path -like "$u\Saved\Pacchetto\*" } | Stop-Process -Force -Confirm:$false }
"fine $(Get-Date -Format T)"
