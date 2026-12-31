# Uso: visita.ps1 "a2 a3 c1". Foto in Saved\Visita, un mosaico per capitolo.
param([string]$capitoli="",[int]$limite=1500000)
$s=$PSScriptRoot; $u="D:\Giochi\fuori-giri\Unreal"; $o="$u\Saved\Visita"; New-Item -ItemType Directory -Force $o | Out-Null
if(Get-Process UnrealEditor*,FuoriGiri-Win64-Shipping -ErrorAction SilentlyContinue){ "Unreal o il gioco sono aperti: non parto"; exit 0 }
$env:FOTO_USCITA=$o -replace '\\','/'; $env:CAPITOLI=$capitoli
if($capitoli){ foreach($c in $capitoli.Split(' ')){ Remove-Item "$o\${c}_*.png","$o\insieme_$c.png" -ErrorAction SilentlyContinue } } else { Remove-Item "$o\*.png" -ErrorAction SilentlyContinue }
$a="`"$u\FuoriGiri.uproject`" /Game/Mappe/a2_aspirazione -game -nomenu -puntiliberi -windowed -ResX=960 -ResY=540 -nosplash -ExecCmds=`"py $($s -replace '\\','/')/visita.py`" -abslog=`"$u\Saved\visita.log`""
$t=Get-Date; $p=Start-Process "D:\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" -ArgumentList $a -PassThru
if(-not $p.WaitForExit($limite)){ "tempo scaduto: chiudo solo questo gioco"; Stop-Process -Id $p.Id -Force }
"visita in $([int]((Get-Date)-$t).TotalSeconds)s"
Select-String "$u\Saved\visita.log" -Pattern 'LogPython: .*(GIOCO|Error)|LogPython: Error|Fatal error|Assertion failed' | % { $l=$_.Line -replace '^\[[^\]]*\]\[[^\]]*\]',''; $l.Substring(0,[math]::Min(420,$l.Length)) }
Get-ChildItem $o -Filter "??_*.png" | % { $_.Name.Substring(0,2) } | Sort-Object -Unique | % { & "$s\mosaico.ps1" $o "${_}_*.png" "$o\insieme_$_.png" 4 480 270 | Out-Null }
Get-ChildItem $o -Filter "insieme_*.png" | % { $_.Name }
