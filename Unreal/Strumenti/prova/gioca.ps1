param([string]$cap,[string]$mappa,[int]$limite=420000,[string]$solo="")
$s="D:\Giochi\fuori-giri\Unreal\Saved\strumenti_prova"; $u="D:\Giochi\fuori-giri\Unreal"; $o="$u\Saved\Foto"
$z=0; while((Get-Process UnrealEditor* -ErrorAction SilentlyContinue) -and $z -lt 20){ Start-Sleep 2; $z++ }; if(Get-Process UnrealEditor* -ErrorAction SilentlyContinue){ "Unreal aperto: non parto"; exit 0 }
$env:FOTO_USCITA=$o -replace '\\','/'; $env:CAPITOLO=$cap; $env:COPIONI=$s -replace '\\','/'; $env:SOLO=$solo
Get-ChildItem $o -Filter "${cap}_*.png" | Remove-Item
$a="`"$u\FuoriGiri.uproject`" /Game/Mappe/$mappa -game -nomenu -ini:Engine:[Audio]:UnfocusedVolumeMultiplier=1.0 -windowed -ResX=1280 -ResY=720 -nosplash -ExecCmds=`"t.MaxFPS 60, py $($env:COPIONI)/giocatore.py`" -abslog=`"$u\Saved\gioco_$cap.log`""
$p=Start-Process "D:\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" -ArgumentList $a -PassThru
if(-not $p.WaitForExit($limite)){ "tempo scaduto: chiudo solo questo gioco"; Stop-Process -Id $p.Id -Force }
Select-String "$u\Saved\gioco_$cap.log" -Pattern 'LogPython: .*(GIOCO|Error)|LogPython: Error|Fatal error|Assertion failed' | % { $_.Line.Substring(0,[math]::Min(260,$_.Line.Length)) }
& "$s\mosaico.ps1" $o "${cap}_*.png" "$o\insieme_$cap.png" 3 640 360
