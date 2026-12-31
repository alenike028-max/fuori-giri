param([string]$prima)
$s=$PSScriptRoot; $n=0
while(-not (Select-String $prima -Pattern 'catena finita|NON COMPILA' -Quiet) -and $n -lt 1800){ Start-Sleep 4; $n++ }
& "$s\catena_sera.ps1" -pezzi "sala" -gioca "om:f2_parabrezza d5:d5_sospensioni d6:d6_blocchetto d4:d4_il_banco"
