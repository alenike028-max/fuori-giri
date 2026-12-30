$u="D:\Giochi\fuori-giri\Unreal"; $o="$u\Saved\Foto"; $env:FOTO_USCITA=$o -replace '\\','/'
$t=Get-Date
& "D:\UE_5.9\Engine\Build\BatchFiles\Build.bat" FuoriGiriEditor Win64 Development "-Project=$u\FuoriGiri.uproject" -WaitMutex -NoUBA | Out-File "$u\compilazione.txt" -Encoding utf8
$c=$LASTEXITCODE; "build $c in $([int]((Get-Date)-$t).TotalSeconds)s"
if($c){ Select-String "$u\compilazione.txt" -Pattern 'error' | Select-Object -First 20 | ForEach-Object Line; exit $c }
Get-ChildItem $o -Filter cil_*.png | Remove-Item
$a="`"$u\FuoriGiri.uproject`" /Game/Mappe/a3_cilindri -game -nomenu -ini:Engine:[Audio]:UnfocusedVolumeMultiplier=1.0 -windowed -ResX=1280 -ResY=720 -nosplash -ExecCmds=`"py C:/Users/User/AppData/Local/Temp/claude/s/023159178897/scratchpad/gioca3.py`" -abslog=`"$u\Saved\gioco.log`""
$p=Start-Process "D:\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" -ArgumentList $a -PassThru
if(-not $p.WaitForExit(420000)){ "tempo scaduto: chiudo solo questo gioco"; Stop-Process -Id $p.Id -Force }
Select-String "$u\Saved\gioco.log" -Pattern 'LogPython: .*(GIOCO|Error)|LogPython: Error|Fatal error' | ForEach-Object Line
Add-Type -AssemblyName System.Drawing
$fs=@(Get-ChildItem $o -Filter cil_*.png | Sort-Object { [int]($_.Name -replace '^cil_(\d+).*','$1') }, Name)
"immagini: $($fs.Count)"; if(-not $fs.Count){ exit 1 }
$bmp=New-Object Drawing.Bitmap 1280,([int]([math]::Ceiling($fs.Count/2))*360); $g=[Drawing.Graphics]::FromImage($bmp); $k=0
foreach($f in $fs){ $i=[Drawing.Image]::FromFile($f.FullName); $g.DrawImage($i,640*($k%2),360*[int][math]::Floor($k/2),640,360); $i.Dispose(); $k++ }
$g.Dispose(); $bmp.Save("$o\cilindro_insieme.png"); $bmp.Dispose()
