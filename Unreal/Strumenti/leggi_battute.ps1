# Legge ad alta voce le battute del gioco con le voci italiane di Windows. Voci provvisorie: restano sul PC, non vanno in Git.
param([string]$elenco,[string]$uscita)
Add-Type -AssemblyName System.Runtime.WindowsRuntime
[void][Windows.Media.SpeechSynthesis.SpeechSynthesizer,Windows.Media.SpeechSynthesis,ContentType=WindowsRuntime]
$attendi=([System.WindowsRuntimeSystemExtensions].GetMethods() | ? { $_.Name -eq 'AsTask' -and $_.GetParameters().Count -eq 1 -and $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncOperation`1' })[0].MakeGenericMethod([Windows.Media.SpeechSynthesis.SpeechSynthesisStream])
$s=New-Object Windows.Media.SpeechSynthesis.SpeechSynthesizer; $voci=[Windows.Media.SpeechSynthesis.SpeechSynthesizer]::AllVoices | ? { $_.Language -eq 'it-IT' }
$tono=@{ELIA=@('Cosimo','-4%','-9%');BRUNO=@('Cosimo','-24%','-14%');SARA=@('Elsa','-4%','-6%')}
foreach($r in (Get-Content $elenco -Encoding UTF8 | ConvertFrom-Json)){
  $t=$tono[$r.chi]; $s.Voice=$voci | ? { $_.DisplayName -match $t[0] } | Select-Object -First 1
  $testo=[Security.SecurityElement]::Escape($r.testo).Replace('...','<break time="380ms"/>').Replace([string][char]0x2026,'<break time="380ms"/>')
  $x="<speak version='1.0' xmlns='http://www.w3.org/2001/10/synthesis' xml:lang='it-IT'><prosody pitch='$($t[1])' rate='$($t[2])'>$testo</prosody></speak>"
  $c=$attendi.Invoke($null,@($s.SynthesizeSsmlToStreamAsync($x))); $c.Wait(); $f=[IO.File]::Create((Join-Path $uscita ($r.nome+'.wav'))); [IO.WindowsRuntimeStreamExtensions]::AsStreamForRead($c.Result).CopyTo($f); $f.Close()
}
"lette $((Get-ChildItem $uscita -Filter *.wav).Count)"
