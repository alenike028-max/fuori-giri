param([string]$quali="a1 a2"); $env:FUORIGIRI_MAPPE=$quali; $t=Get-Date; $u="D:\Giochi\fuori-giri\Unreal"; $l="$u\Saved\mappe_import.log"
$p=Start-Process "D:\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" -ArgumentList "`"$u\FuoriGiri.uproject`" -ExecutePythonScript=`"D:/Giochi/fuori-giri/Unreal/Content/Python/importa_ambienti.py`" -nosplash -abslog=`"$l`"" -PassThru
if(-not $p.WaitForExit(600000)){ "tempo scaduto: chiudo solo questo Unreal"; Stop-Process -Id $p.Id -Force }
$env:FUORIGIRI_MAPPE=""
"mappe in $([int]((Get-Date)-$t).TotalSeconds)s"
Select-String $l -Pattern 'Mappa pronta|create \d+ mappe|LogPython: Error|LogFbx.*Error' | Select-Object -First 14 | % { $_.Line.Substring(0,[math]::Min(300,$_.Line.Length)) }
