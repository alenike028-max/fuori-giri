param([string]$solo="",[int]$limite=420000)
$env:SOLO=$solo; $mappa=if($solo -in "2","3"){"a2_aspirazione"}else{"a1_officina"}
$u="D:\Giochi\fuori-giri\Unreal"; $o="$u\Saved\Foto"; $env:FOTO_USCITA=$o -replace '\\','/'
$t=Get-Date
Get-ChildItem $o -Filter ini_*.png | Remove-Item
$a="`"$u\FuoriGiri.uproject`" /Game/Mappe/$mappa -game -nomenu -ini:Engine:[Audio]:UnfocusedVolumeMultiplier=1.0 -windowed -ResX=1280 -ResY=720 -nosplash -ExecCmds=`"py C:/Users/User/AppData/Local/Temp/claude/s/023159178897/scratchpad/gioca_inizio.py`" -abslog=`"$u\Saved\inizio.log`""
$p=Start-Process "D:\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" -ArgumentList $a -PassThru
if(-not $p.WaitForExit($limite)){ "tempo scaduto: chiudo solo questo gioco"; Stop-Process -Id $p.Id -Force }
Select-String "$u\Saved\inizio.log" -Pattern 'LogPython: .*(GIOCO|Error)|LogPython: Error|Fatal error' | ForEach-Object Line
Add-Type -AssemblyName System.Drawing
$fs=@(Get-ChildItem $o -Filter ini_*.png | Sort-Object { [int]($_.Name -replace '^ini_(\d+).*','$1') }, Name)
"immagini: $($fs.Count)"; if(-not $fs.Count){ exit 1 }
$bmp=New-Object Drawing.Bitmap 1280,([int]([math]::Ceiling($fs.Count/2))*360); $g=[Drawing.Graphics]::FromImage($bmp); $k=0
$ErrorActionPreference="Continue"; foreach($f in $fs){ $i=[Drawing.Image]::FromFile($f.FullName); $g.DrawImage($i,640*($k%2),360*[int][math]::Floor($k/2),640,360); $i.Dispose(); $k++ }
$g.Dispose(); $bmp.Save("$o\inizio_insieme.png"); $bmp.Dispose()
