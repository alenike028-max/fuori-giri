$s="C:\Users\User\AppData\Local\Temp\claude\s\023159178897\scratchpad"
$f="C:\Users\User\AppData\Local\Temp\claude\b08c2bec1f142f31\eddc005d-024a-43c7-a6e7-d29a69454a30\tasks\by1kwyua3.output"
while(-not (Select-String $f -Pattern '^fine' -Quiet)){ Start-Sleep 5 }   # un solo Unreal alla volta
$env:FUORIGIRI_REIMPORTA="1"; $env:FUORIGIRI_PEZZI="freni vetro"; & "$s\importa2.ps1" "1" sala; $env:FUORIGIRI_PEZZI=""; $env:FUORIGIRI_REIMPORTA=""
& "$s\importa_mappe.ps1" "d2 f2"
foreach($c in @("d2 d2_freni","f2 f2_parabrezza")){ $p=$c.Split(' '); "=== $($p[1])"; & "$s\gioca.ps1" $p[0] $p[1] 240000 | Select-String 'LENTO' -NotMatch | % { $_.Line -replace '\[2026[^\]]*\]\[[^\]]*\]LogPython: ','' } }
$bl="C:\Program Files\Blender Foundation\Blender 4.4\blender.exe"; $cv="D:\Giochi\fuori-giri\Unreal\Strumenti\crea_voci.py"; $b="D:\AQuarterTurn_voci"; $env:HF_HOME="$b\hf"; $env:TEMP="$b\tmp"; $env:TMP="$b\tmp"
"== voci nuove"; & $bl -b --factory-startup -P $cv -- elenco D:/AQuarterTurn_voci/elenco.json 2>&1 | Select-String "VOCI|rror"
& "$b\amb\Scripts\python.exe" "D:\Giochi\fuori-giri\Unreal\Strumenti\genera_voci.py" "$b\elenco.json" "$b\battute" 2>$null | Select-Object -Last 2
& $bl -b --factory-startup -P $cv -- filtra D:/AQuarterTurn_voci/battute D:/Giochi/fuori-giri/modelli/suoni 2>&1 | Select-String "VOCI|VOCE|rror" | Select-Object -Last 3
& "D:\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "D:\Giochi\fuori-giri\Unreal\FuoriGiri.uproject" -run=pythonscript "-script=D:/Giochi/fuori-giri/Unreal/Content/Python/importa_suoni.py" -unattended -nosplash "-abslog=D:\Giochi\fuori-giri\Unreal\Saved\suoni_import.log" | Out-Null
"fine $(Get-Date -Format T)"
