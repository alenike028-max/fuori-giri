$u="D:\Giochi\fuori-giri\Unreal"; $env:FUORIGIRI_REIMPORTA=$args[0]
foreach($n in 'sala','giganti'){ if($args[1] -and $args[1] -ne $n){continue}; $l="$u\Saved\${n}_import.log"; $t=Get-Date
& "D:\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$u\FuoriGiri.uproject" -run=pythonscript "-script=D:/Giochi/fuori-giri/Unreal/Content/Python/importa_$n.py" -unattended -nosplash -AllowCommandletRendering "-abslog=$l" | Out-Null
"== $n $([int]((Get-Date)-$t).TotalSeconds)s"
Select-String $l -Pattern 'LogPython.*GIGANTE|SALA pronta|LogPython: Error|LogPython: Warning|LogMaterial.*(Error|Warning)|LogShader.*Error|error X|\.usf.*error|/Engine/.*error' | Select-Object -First 25 | % { $_.Line.Substring(0,[math]::Min(330,$_.Line.Length)) } }
