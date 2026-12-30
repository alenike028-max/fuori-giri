$u="D:\Giochi\fuori-giri\Unreal"; $t=Get-Date
if(Get-Process UnrealEditor* -ErrorAction SilentlyContinue){ "Unreal aperto: non compilo"; exit 0 }
& "D:\UE_5.9\Engine\Build\BatchFiles\Build.bat" FuoriGiriEditor Win64 Development "-Project=$u\FuoriGiri.uproject" -WaitMutex -NoUBA | Out-File "$u\compilazione.txt" -Encoding utf8
"build $LASTEXITCODE in $([int]((Get-Date)-$t).TotalSeconds)s"
Select-String "$u\compilazione.txt" -Pattern 'error' | Select-Object -First 25 | % { $_.Line.Substring(0,[math]::Min(300,$_.Line.Length)) }
exit 0
