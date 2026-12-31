# Dopo il giro in corso: compila le consegne (suoni, interno dell'auto), i ricordi e il blocchetto, importa e rigioca tutto.
param([string]$prima)
$s=$PSScriptRoot; $n=0
while(-not (Select-String $prima -Pattern 'catena finita|NON COMPILA' -Quiet) -and $n -lt 1500){ Start-Sleep 4; $n++ }
Copy-Item "D:\Giochi\fuori-giri\Unreal\Strumenti\prova\cap_f2.py" "$s\cap_f2.py" -Force
& "$s\catena_sera.ps1" -pezzi "sala vetro abit notte" -materiali "motore liquido goccia" -gioca "f2:f2_parabrezza c4:c4_abitacolo a2:a2_aspirazione c1:c1_testata e1:e1_turbina a4:a4_coppa_dell_olio a5:a5_raffreddamento d3:d3_ventola c2:c2_serbatoio a6:a6_impianto_elettrico f1:f1_radio a9:a9_autostrada d1:d1_cambio d2:d2_freni"
