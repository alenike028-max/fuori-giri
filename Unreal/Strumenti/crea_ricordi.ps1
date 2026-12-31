# Stampa le fotografie di crea_foto.py con bordo e scritta a mano, e disegna il ritaglio di giornale e il calendario.
# crea_ricordi.ps1 cartella_foto cartella_uscita. I caratteri sono quelli di Windows: qui finisce solo il disegno.
param([string]$foto,[string]$uscita)
Add-Type -AssemblyName System.Drawing
$caso=New-Object Random 5
function Tela($w,$h,$c){ $b=New-Object Drawing.Bitmap $w,$h; $g=[Drawing.Graphics]::FromImage($b); $g.Clear([Drawing.ColorTranslator]::FromHtml($c)); $g.SmoothingMode='AntiAlias'; $g.TextRenderingHint='AntiAlias'; $g.InterpolationMode='HighQualityBicubic'; return $b,$g }
function Tipo($n,$px,$s='Regular'){ New-Object Drawing.Font $n,$px,([Drawing.FontStyle]$s),([Drawing.GraphicsUnit]::Pixel) }
function Colore($h,$a=255){ $c=[Drawing.ColorTranslator]::FromHtml($h); New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb($a,$c)) }
function Mano($g,[string]$testo,[single]$x,[single]$y,[single]$alto,[single]$pende,$pennello){
  $f=Tipo 'Ink Free' $alto 'Bold'; $sf=New-Object Drawing.StringFormat ([Drawing.StringFormat]::GenericTypographic); $sf.FormatFlags=$sf.FormatFlags -bor 2048
  foreach($c in $testo.ToCharArray()){ $k=1+($caso.NextDouble()-.5)*.12; $st=$g.Save(); $g.TranslateTransform($x,$y+($caso.NextDouble()-.5)*$alto*.08); $g.RotateTransform($pende+($caso.NextDouble()-.5)*6); $g.ScaleTransform($k,1+($caso.NextDouble()-.5)*.14)
    $g.DrawString([string]$c,$f,$pennello,0,0,$sf); $w=$g.MeasureString([string]$c,$f,3000,$sf).Width*$k; $g.Restore($st); $x+=$w*.98; $y+=[math]::Tan($pende*[math]::PI/180)*$w } }
function Consuma($b,$g,$quanto=26){ # macchie d'umido e pieghe leggere: la carta ha qualche anno
  for($i=0;$i -lt $quanto;$i++){ $r=$caso.Next(20,190); $x=$caso.Next(-60,$b.Width); $y=$caso.Next(-60,$b.Height); $g.FillEllipse((Colore '#6B4A1E' ($caso.Next(3,9))),$x,$y,$r,[int]($r*(.5+$caso.NextDouble()))) }
  $p=New-Object Drawing.Pen ([Drawing.Color]::FromArgb(26,255,250,235)),2; for($i=0;$i -lt 3;$i++){ $y=$caso.Next(0,$b.Height); $g.DrawLine($p,0,$y,$b.Width,$y+$caso.Next(-30,30)) } }
function Salva($b,$g,$nome){ $g.Dispose(); $e=New-Object Drawing.Imaging.EncoderParameters 1; $e.Param[0]=New-Object Drawing.Imaging.EncoderParameter ([Drawing.Imaging.Encoder]::Quality),([long]91); $b.Save("$uscita\ricordo_$nome.jpg",([Drawing.Imaging.ImageCodecInfo]::GetImageEncoders()|? MimeType -eq 'image/jpeg'),$e); "$nome $($b.Width)x$($b.Height)"; $b.Dispose() }
function Stampa($nome,$w,$h,$lato,$sotto,$testo,$px,$pende){ $i=[Drawing.Image]::FromFile("$foto\foto_$nome.png"); $b,$g=Tela $w $h '#EFEADB'; $iw=$w-2*$lato; $ih=$h-$lato-$sotto; $s=[math]::Max($iw/$i.Width,$ih/$i.Height); $cw=$iw/$s; $ch=$ih/$s
  $g.DrawImage($i,(New-Object Drawing.Rectangle $lato,$lato,$iw,$ih),[int](($i.Width-$cw)/2),[int](($i.Height-$ch)/2),[int]$cw,[int]$ch,[Drawing.GraphicsUnit]::Pixel); $i.Dispose()
  if($testo){ Mano $g $testo ($lato+22) ($h-$sotto+($sotto-$px)*.42) $px $pende (Colore '#1B2A4A' 225) }; Consuma $b $g 14; Salva $b $g $nome }
Stampa 'vittoria' 1400 1040 44 118 "Salita del Passo: PRIMO!" 74 -1.2
Stampa 'inaugurazione' 1100 870 40 104 "Bruno ed io, il primo giorno" 62 -.8
Stampa 'notte' 760 900 44 190 "Le 3 di notte. Parte!" 66 -2.4

# Il ritaglio di giornale ----------------------------------------------------
$b,$g=Tela 1000 1360 '#D9CFB4'; $n=Colore '#1C1A17'; $sf=New-Object Drawing.StringFormat; $sf.Alignment='Center'
$g.DrawString('LA VOCE DEL PASSO',(Tipo 'Georgia' 50 'Bold'),$n,(New-Object Drawing.RectangleF 0,26,1000,70),$sf); $l=New-Object Drawing.Pen ([Drawing.Color]::FromArgb(230,28,26,23)),3; $g.DrawLine($l,40,96,960,96); $g.DrawLine((New-Object Drawing.Pen ([Drawing.Color]::Black),1),40,102,960,102)
$g.DrawString("Domenica  -  Cronaca e motori  -  pagina 7",(Tipo 'Georgia' 21 'Italic'),$n,(New-Object Drawing.RectangleF 0,108,1000,30),$sf)
$g.DrawString("Il meccanico`nche sente i motori",(Tipo 'Georgia' 92 'Bold'),$n,(New-Object Drawing.RectangleF 0,142,1000,230),$sf)
$g.DrawString("Vince la Salita del Passo con la coup$([char]233) che si $([char]232) rifatto da solo, bullone per bullone",(Tipo 'Georgia' 30 'Italic'),$n,(New-Object Drawing.RectangleF 60,368,880,80),$sf)
# la foto in bianco e nero, a puntini come nella stampa di allora
$o=[Drawing.Image]::FromFile("$foto\foto_vittoria.png"); $i=New-Object Drawing.Bitmap 300,130; $gi=[Drawing.Graphics]::FromImage($i); $gi.InterpolationMode='HighQualityBicubic'; $gi.DrawImage($o,(New-Object Drawing.Rectangle 0,0,300,130),[int]($o.Width*.20),[int]($o.Height*.20),[int]($o.Width*.72),[int]($o.Width*.72*130/300),[Drawing.GraphicsUnit]::Pixel); $gi.Dispose(); $o.Dispose(); $passo=3.06; $g.FillRectangle((Colore '#C9BEA2'),42,452,918,642*.62)
for($y=0;$y -lt 130;$y++){ for($x=0;$x -lt 300;$x++){ $c=$i.GetPixel($x,$y); $v=1.0-[math]::Pow((0.30*$c.R+0.59*$c.G+0.11*$c.B)/255.0,0.85); $r=[single]($passo*1.08*[math]::Sqrt([math]::Max(0.0,[double]$v))); if($r -gt .35){ $g.FillEllipse($n,[single](42+$x*$passo+($y%2)*$passo/2),[single](452+$y*$passo),$r,$r) } } }; $i.Dispose()
$g.DrawString("Elia con la coppa, un attimo dopo l'arrivo. Dietro, Bruno Serra.",(Tipo 'Georgia' 19 'Italic'),$n,46,858)
$testo=@("Non ha una squadra, non ha uno sponsor, non ha nemmeno una tuta da corsa. Elia, meccanico, ieri ha vinto la Salita del Passo con una vecchia coup$([char]233) scura comprata a pezzi e rimessa insieme in due inverni, di notte, dopo il lavoro. $([char]171)Non la guido$([char]187), dice. $([char]171)La ascolto. Quando qualcosa non va, un motore te lo dice sempre. Basta stare zitti.$([char]187)",
"Dietro di lui auto con il triplo dei cavalli. Ad aspettarlo in cima c'era solo Bruno Serra, che gli ha prestato l'officina e adesso gli offre un posto: $([char]171)Uno cos$([char]236) non lo lascio scappare$([char]187). E la macchina? $([char]171)La vender$([char]242)$([char]187), risponde lui. $([char]171)A lavoro finito ci metto il mio segno giallo e la lascio andare. Chi la prende pu$([char]242) stare tranquillo.$([char]187)")
$sj=New-Object Drawing.StringFormat; $sj.Trimming='Word'; $f=Tipo 'Georgia' 29; $g.DrawString($testo[0],$f,$n,(New-Object Drawing.RectangleF 42,898,446,470),$sj); $g.DrawString($testo[1],$f,$n,(New-Object Drawing.RectangleF 514,898,446,470),$sj); $g.DrawLine((New-Object Drawing.Pen ([Drawing.Color]::FromArgb(120,0,0,0)),1),500,904,500,1330)
$giallo=New-Object Drawing.Pen ([Drawing.Color]::FromArgb(150,244,196,20)),30; $giallo.StartCap='Round'; $giallo.EndCap='Round'; Consuma $b $g 34; Salva $b $g 'giornale'

# Il calendario: i giorni sono barrati fino al 24, poi nessuno l'ha piu toccato --
$b,$g=Tela 900 1280 '#E9E3D2'; $g.FillRectangle((Colore '#16313B'),0,0,900,300); $g.DrawString('SERRA GARAGE',(Tipo 'Arial' 74 'Bold'),(Colore '#F2C38A'),(New-Object Drawing.RectangleF 0,70,900,90),$sf); $g.DrawString("Riparazioni auto  -  motori  -  gomme",(Tipo 'Arial' 30),(Colore '#D8D2C2'),(New-Object Drawing.RectangleF 0,168,900,50),$sf)
$g.DrawString('OTTOBRE',(Tipo 'Arial' 84 'Bold'),(Colore '#8E1B14'),(New-Object Drawing.RectangleF 0,322,900,100),$sf); $k=0; foreach($d in 'L','M','M','G','V','S','D'){ $g.DrawString($d,(Tipo 'Arial' 36 'Bold'),(Colore $(if($k -eq 6){'#8E1B14'}else{'#26323A'})),(New-Object Drawing.RectangleF (30+120*$k),440,120,50),$sf); $k++ }
$blu=New-Object Drawing.Pen ([Drawing.Color]::FromArgb(190,27,42,84)),6; $blu.StartCap='Round'; $blu.EndCap='Round'
for($d=1;$d -le 31;$d++){ $q=$d+1; $cx=30+120*($q%7); $cy=500+118*[math]::Floor($q/7); $g.DrawRectangle((New-Object Drawing.Pen ([Drawing.Color]::FromArgb(60,0,0,0)),2),$cx,$cy,120,118); $g.DrawString("$d",(Tipo 'Arial' 44 'Bold'),(Colore $(if($q%7 -eq 6){'#8E1B14'}else{'#26323A'})),($cx+10),($cy+8)); if($d -lt 24){ $a=$caso.Next(-7,7); $g.DrawLine($blu,$cx+24,$cy+30+$a,$cx+98,$cy+92-$a) } }
$q=25; $cx=30+120*($q%7); $cy=500+118*[math]::Floor($q/7); $g.DrawEllipse((New-Object Drawing.Pen ([Drawing.Color]::FromArgb(215,240,186,16)),13),$cx-12,$cy-8,146,134); $g.DrawLine((New-Object Drawing.Pen ([Drawing.Color]::FromArgb(190,27,42,84)),4),[single]($cx+60),[single]($cy+130),[single]($cx+20),1128); Mano $g "macchina scura: consegna" 150 1140 58 -2 (Colore '#1B2A54' 225); Consuma $b $g 22; Salva $b $g 'calendario'
