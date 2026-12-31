# Tutto in fila, senza chiedere niente: compila, importa pezzi e materiali, crea mappe, visita, gioca. Si ferma se non compila o se il gioco del proprietario e aperto.
param([string]$pezzi="",[string]$materiali="",[string]$mappe="",[switch]$giganti,[string]$visita="",[string]$gioca="",[switch]$suoni,[switch]$nanite)
$s=$PSScriptRoot; $u="D:\Giochi\fuori-giri\Unreal"; $t0=Get-Date
function Aperto { [bool](Get-Process FuoriGiri-Win64-Shipping -ErrorAction SilentlyContinue) }
while(Get-Process UnrealEditor* -ErrorAction SilentlyContinue){ Start-Sleep 3 }
if(Aperto){ "il gioco del proprietario e aperto: non parto"; exit 0 }
& "$s\compila.ps1"
if(-not (Select-String "$u\compilazione.txt" -Pattern 'Result: Succeeded' -Quiet)){ "NON COMPILA"; exit 0 }
if($pezzi -or $materiali){ $env:FUORIGIRI_PEZZI=$(if($pezzi){$pezzi}else{"nessuno"}); $env:FUORIGIRI_MATERIALI=$materiali; & "$s\importa2.ps1" 0 sala; $env:FUORIGIRI_PEZZI=$null; $env:FUORIGIRI_MATERIALI=$null }
# suoni nuovi o rifatti: si importano da soli
$vecchi=(Get-ChildItem "$u\Content\Motore\Suoni" -Filter *.uasset -ErrorAction SilentlyContinue | Sort-Object LastWriteTime | Select-Object -Last 1).LastWriteTime
$nuovi=@(Get-ChildItem "D:\Giochi\fuori-giri\modelli\suoni" -Filter *.wav | ? { $_.LastWriteTime -gt $vecchi }).Count
if($suoni -or $nuovi){ "suoni nuovi: $nuovi"; & "$s\importa_suoni.ps1" }
if($nanite){ & "$s\nanite.ps1" }
if($giganti){ & "$s\importa2.ps1" 1 giganti }; $env:FUORIGIRI_REIMPORTA="0"
if($mappe -and -not (Aperto)){ & "$s\importa_mappe.ps1" $mappe }
if($visita -and -not (Aperto)){ & "$s\visita.ps1" $visita | Select-String -Pattern "ERRORE|Error|Fatal|visita in|LENTO|uscita \(" | % { $_.Line.Substring(0,[math]::Min(170,$_.Line.Length)) } }
if($gioca){ foreach($g in $gioca.Split(' ')){ if(Aperto){ break }; $c,$m=$g.Split(':'); & "$s\gioca.ps1" $c $m 240000 } }
"catena finita $(Get-Date -Format T), $([int]((Get-Date)-$t0).TotalMinutes) min"
