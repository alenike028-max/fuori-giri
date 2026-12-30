# Unisce il gioco impacchettato e il programma di installazione in un solo file.
# param: cartella del gioco, file di uscita
param([string]$Gioco, [string]$Uscita)
$ErrorActionPreference = 'Stop'
$qui = $PSScriptRoot; $lavoro = Join-Path $qui '..\..\Saved\Installer'; New-Item -ItemType Directory -Force $lavoro | Out-Null
$net = "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319"
# Icona scelta dal proprietario, se c'e: sta fuori da Git finche non se ne conosce la licenza.
$icona = "$qui\..\..\Build\Windows\Application.ico"; $scelta = "$qui\..\..\Saved\icona\gioco.ico"
if (Test-Path $scelta) { $icona = $scelta; Get-ChildItem $Gioco -Recurse -Filter "FuoriGiri*.exe" | ForEach-Object { & "$qui\cambia_icona.ps1" $_.FullName $icona } }
Copy-Item "$qui\LEGGIMI.txt" $Gioco -Force
Remove-Item "$Gioco\Manifest_*.txt" -ErrorAction SilentlyContinue  # elenchi di Unreal, inutili a chi gioca
& "$net\csc.exe" /nologo /target:winexe /platform:x64 /optimize "/out:$lavoro\base.exe" "/win32icon:$icona" "/resource:$qui\sfondo.jpg,sfondo.jpg" `
  /r:System.IO.Compression.dll /r:System.IO.Compression.FileSystem.dll /r:System.Windows.Forms.dll /r:System.Drawing.dll /r:Microsoft.CSharp.dll /r:System.Core.dll "$qui\Installer.cs"
if ($LASTEXITCODE) { throw 'Installer non compilato' }
Add-Type -AssemblyName System.IO.Compression.FileSystem
$zip = "$lavoro\gioco.zip"; if (Test-Path $zip) { Remove-Item $zip }
# I dati del gioco sono gia compressi: qui conta la velocita.
[IO.Compression.ZipFile]::CreateFromDirectory((Resolve-Path $Gioco), $zip, 'Fastest', $false)
$o = [IO.File]::Create($Uscita)
try {
  foreach ($f in "$lavoro\base.exe", $zip) { $i = [IO.File]::OpenRead($f); try { $i.CopyTo($o, 4MB) } finally { $i.Close() } }
  $n = [BitConverter]::GetBytes([int64](Get-Item $zip).Length); $o.Write($n, 0, 8); $s = [Text.Encoding]::ASCII.GetBytes('FGIRI001'); $o.Write($s, 0, 8)
} finally { $o.Close() }
Remove-Item $zip
"$Uscita  $([math]::Round((Get-Item $Uscita).Length/1MB)) MB"
