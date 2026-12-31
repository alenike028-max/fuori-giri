$u="D:\Giochi\fuori-giri\Unreal"; $env:FUORIGIRI_REIMPORTA="1"; $l="$u\Saved\suoni_import.log"; $t=Get-Date
& "D:\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$u\FuoriGiri.uproject" -run=pythonscript "-script=D:/Giochi/fuori-giri/Unreal/Content/Python/importa_suoni.py" -unattended -nosplash "-abslog=$l" | Out-Null
"== suoni $([int]((Get-Date)-$t).TotalSeconds)s, importati $(@(Select-String $l -Pattern 'SALA suono').Count)"
Select-String $l -Pattern 'LogPython: Error|LogAudio.*Error' | Select-Object -First 8 | % { $_.Line.Substring(0,[math]::Min(250,$_.Line.Length)) }
$env:FUORIGIRI_REIMPORTA="0"
