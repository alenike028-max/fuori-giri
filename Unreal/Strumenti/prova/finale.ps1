$s=$PSScriptRoot; $u="D:\Giochi\fuori-giri\Unreal"
& "$s\menu.ps1"; & "$s\mosaico.ps1" "$s\menu" "menu_*.png" "$s\menu_insieme.png" 2 800 450
$i="$u\Saved\AQuarterTurn_Setup.exe"; if(Test-Path $i){ Copy-Item $i "$u\Saved\AQuarterTurn_Setup_precedente.exe" -Force; "copia del vecchio installer fatta" }
& "$s\catena11.ps1" subito
