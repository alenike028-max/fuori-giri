$u="D:\Giochi\fuori-giri\Unreal"; $l="$u\Saved\nanite.log"; $t=Get-Date
& "D:\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$u\FuoriGiri.uproject" -run=pythonscript "-script=D:/Giochi/fuori-giri/Unreal/Content/Python/attiva_nanite.py" -unattended -nosplash -AllowCommandletRendering "-abslog=$l" | Out-Null
"== nanite $([int]((Get-Date)-$t).TotalSeconds)s"
Select-String $l -Pattern 'SALA nanite|LogPython: Error|LogNanite.*Error|LogStaticMesh.*Error' | Select-Object -First 14 | % { $_.Line.Substring(0,[math]::Min(700,$_.Line.Length)) }
