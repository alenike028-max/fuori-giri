# Disegna la scheda di lavoro del foglio in officina: stampa e inchiostro separati, li unisce crea_dettagli.py.
# Il carattere a mano e "Ink Free", gia presente in Windows: qui finisce solo il disegno, non il carattere.
param([string]$uscita)
Add-Type -AssemblyName System.Drawing
$L=1240; $H=1754; $caso=New-Object Random 11
function Foglio { $b=New-Object Drawing.Bitmap $L,$H; $g=[Drawing.Graphics]::FromImage($b); $g.Clear([Drawing.Color]::White); $g.SmoothingMode='AntiAlias'; $g.TextRenderingHint='AntiAlias'; return $b,$g }
function Mano($g,[string]$testo,[single]$x,[single]$y,[single]$alto,[single]$pende) {
  # Ogni lettera un po' diversa: altezza, inclinazione e distanza non sono mai uguali.
  $f=New-Object Drawing.Font 'Ink Free',$alto,([Drawing.FontStyle]::Bold),([Drawing.GraphicsUnit]::Pixel); $sf=[Drawing.StringFormat]::GenericTypographic; $sf.FormatFlags=$sf.FormatFlags -bor 2048
  foreach($c in $testo.ToCharArray()){
    $k=1+($caso.NextDouble()-.5)*.13; $st=$g.Save(); $g.TranslateTransform($x,$y+($caso.NextDouble()-.5)*$alto*.09); $g.RotateTransform($pende+($caso.NextDouble()-.5)*7); $g.ScaleTransform($k,1+($caso.NextDouble()-.5)*.16)
    $g.DrawString([string]$c,$f,[Drawing.Brushes]::Black,0,0,$sf); $w=$g.MeasureString([string]$c,$f,2000,$sf).Width*$k; $g.Restore($st)
    $x+=$w*(.96+$caso.NextDouble()*.08); $y+=[math]::Tan($pende*[math]::PI/180)*$w
  }
  return $x
}
$b,$g=Foglio; $nero=[Drawing.Brushes]::Black; $p=New-Object Drawing.Pen ([Drawing.Color]::Black),3; $sottile=New-Object Drawing.Pen ([Drawing.Color]::Black),2; $sottile.DashStyle='Dot'
$tit=New-Object Drawing.Font 'Bahnschrift',84,([Drawing.FontStyle]::Bold),([Drawing.GraphicsUnit]::Pixel); $pic=New-Object Drawing.Font 'Bahnschrift',30,([Drawing.FontStyle]::Regular),([Drawing.GraphicsUnit]::Pixel); $med=New-Object Drawing.Font 'Bahnschrift',38,([Drawing.FontStyle]::Bold),([Drawing.GraphicsUnit]::Pixel)
$g.DrawRectangle($p,60,60,$L-120,$H-120); $g.DrawString('SERRA GARAGE',$tit,$nero,96,100); $g.DrawString('Riparazioni auto  -  motori  -  gomme',$pic,$nero,104,204)
$g.DrawString('SCHEDA DI LAVORO',$med,$nero,96,300); $g.DrawString('N.  0317',$med,$nero,930,300); $g.DrawLine($p,60,270,$L-60,270); $g.DrawLine($p,60,366,$L-60,366)
$y=430; foreach($v in 'Cliente','Telefono','Vettura','Targa','Chilometri'){ $g.DrawString($v,$pic,$nero,96,$y); $g.DrawLine($sottile,300,$y+38,$L-100,$y+38); $y+=92 }
$g.DrawLine($p,60,$y-6,$L-60,$y-6); $g.DrawString('DIFETTO SEGNALATO',$med,$nero,96,$y+18); $y+=130
for($i=0;$i -lt 5;$i++){ $g.DrawLine($sottile,100,$y+110+$i*112,$L-100,$y+110+$i*112) }
$g.DrawString('Firma del cliente',$pic,$nero,96,1620); $g.DrawLine($sottile,370,1656,860,1656)
$b.Save("$uscita\stampa.png"); $g.Dispose()
$b,$g=Foglio; $x=Mano $g 'fa un' 190 1040 190 -3.5; $fine=Mano $g 'rumore' 330 1240 205 -3
$q=New-Object Drawing.Pen ([Drawing.Color]::Black),9; $q.StartCap='Round'; $q.EndCap='Round'
$g.DrawCurve($q,[Drawing.PointF[]]@((New-Object Drawing.PointF 340,1462),(New-Object Drawing.PointF 560,1440),(New-Object Drawing.PointF 800,1446),(New-Object Drawing.PointF 985,1418)))
$g.DrawCurve($q,[Drawing.PointF[]]@((New-Object Drawing.PointF 420,1490),(New-Object Drawing.PointF 640,1470),(New-Object Drawing.PointF 900,1462)))
$b.Save("$uscita\inchiostro.png"); $g.Dispose()
