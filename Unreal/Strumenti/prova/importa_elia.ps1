$u="D:\Giochi\fuori-giri\Unreal"; $env:FUORIGIRI_REIMPORTA="1"; $env:FUORIGIRI_ELIA="importa"; $l="$u\Saved\elia_import.log"; $t=Get-Date
& "D:\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$u\FuoriGiri.uproject" -run=pythonscript "-script=D:/Giochi/fuori-giri/Unreal/Content/Python/importa_elia.py" -unattended -nosplash -AllowCommandletRendering "-abslog=$l" | Out-Null
"== elia $([int]((Get-Date)-$t).TotalSeconds)s"
Select-String $l -Pattern 'ELIA|LogPython: Error|LogPython: Warning|LogMaterial.*(Error|Warning)|error X|\.usf.*error|Traceback|File "' | Select-Object -First 40 | % { $_.Line.Substring(0,[math]::Min(300,$_.Line.Length)) }
exit 0
