param([string]$cartella,[string]$filtro,[string]$uscita,[int]$col=2,[int]$w=800,[int]$h=450)
Add-Type -AssemblyName System.Drawing; $fs=@(Get-ChildItem $cartella -Filter $filtro | Sort-Object Name); if(-not $fs.Count){"nessuna"; exit 0}
$b=New-Object Drawing.Bitmap ($w*$col),($h*[int][math]::Ceiling($fs.Count/$col)); $g=[Drawing.Graphics]::FromImage($b); $k=0
foreach($f in $fs){ $i=[Drawing.Image]::FromFile($f.FullName); $g.DrawImage($i,$w*($k%$col),$h*[int][math]::Floor($k/$col),$w,$h); $i.Dispose(); $k++ }; $g.Dispose(); $b.Save($uscita); "$k immagini"
