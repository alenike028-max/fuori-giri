$s="C:\Users\User\AppData\Local\Temp\claude\s\023159178897\scratchpad"
$f="C:\Users\User\AppData\Local\Temp\claude\b08c2bec1f142f31\eddc005d-024a-43c7-a6e7-d29a69454a30\tasks\b36d3niqs.output"
while(-not (Select-String $f -Pattern '^fine' -Quiet)){ Start-Sleep 5 }   # le voci usano tutta la scheda grafica: si aspetta
& "C:\Program Files\Blender Foundation\Blender 4.4\blender.exe" -b --factory-startup -P "D:\Giochi\fuori-giri\Unreal\Strumenti\crea_voci.py" -- filtra D:/AQuarterTurn_voci/battute D:/Giochi/fuori-giri/modelli/suoni 2>&1 | Select-String "VOCI|VOCE|rror" | Select-Object -Last 3
& "$s\compila.ps1"
& "D:\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\Giochi\fuori-giri\Unreal\FuoriGiri.uproject" -run=pythonscript "-script=D:/Giochi/fuori-giri/Unreal/Content/Python/importa_suoni.py" -unattended -nosplash "-abslog=D:\Giochi\fuori-giri\Unreal\Saved\suoni_import.log" | Out-Null
foreach($c in @("d4 d4_il_banco","c4 c4_abitacolo","d1 d1_cambio","c1 c1_testata","a4 a4_coppa_dell_olio","e1 e1_turbina")){ $p=$c.Split(' '); "=== $($p[1])"; & "$s\gioca.ps1" $p[0] $p[1] 240000 | Select-String 'LENTO' -NotMatch | % { $_.Line -replace '\[2026[^\]]*\]\[[^\]]*\]LogPython: ','' } }
"fine $(Get-Date -Format T)"
