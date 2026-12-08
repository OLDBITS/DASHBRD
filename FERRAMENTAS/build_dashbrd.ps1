$ErrorActionPreference='Stop'
# Build do DASHBRD.COM + DASHBRD.UI (MSX-DOS 2, SDCC 4.6.4). Saida em build\ (teste). Nao grava em imagem de disco.
$proj = Split-Path -Parent $PSScriptRoot
$b='C:\SDCC\bin'
$env:Path = "$b;$env:Path"
$out = Join-Path $proj 'build'
New-Item -ItemType Directory -Force $out | Out-Null
python -I (Join-Path $PSScriptRoot 'make_icons.py'); if ($LASTEXITCODE -ne 0) { throw 'make_icons.py falhou' }
py (Join-Path $PSScriptRoot 'make_mockup_r02.py'); if ($LASTEXITCODE -ne 0) { throw 'make_mockup_r02.py falhou' }   # mockup r02 aprovado (visores, paleta OPL4); cabecalho com DASH_VER (src\version.h)
python -I (Join-Path $PSScriptRoot 'make_dashui.py'); if ($LASTEXITCODE -ne 0) { throw 'make_dashui.py falhou' }   # DASHBRD.UI e src\font.h
Copy-Item 'C:\FTP\MSX2_SDCC\FERRAMENTAS\SDCC\crt0.s' (Join-Path $out 'crt0.s') -Force   # crt0 .COM ja usado e medido
Set-Location $out
Remove-Item dashbrd.ihx, DASHBRD.COM -ErrorAction SilentlyContinue
$sw=[Diagnostics.Stopwatch]::StartNew()
& $b\sdasz80 -o crt0.rel crt0.s; if ($LASTEXITCODE -ne 0) { throw 'sdasz80 crt0 falhou' }
& $b\sdasz80 -o vdpcom.rel (Join-Path $proj 'src\vdpcom.s'); if ($LASTEXITCODE -ne 0) { throw 'sdasz80 vdpcom falhou' }
& $b\sdasz80 -o unapi.rel (Join-Path $proj 'src\unapi.s'); if ($LASTEXITCODE -ne 0) { throw 'sdasz80 unapi falhou' }
$ErrorActionPreference='Continue'   # avisos do SDCC saem em stderr; o que vale e o .ihx
Remove-Item net.rel -ErrorAction SilentlyContinue
& $b\sdcc -mz80 --opt-code-size -c -I (Join-Path $proj 'src') (Join-Path $proj 'src\net.c') -o net.rel 2>&1 | ForEach-Object { "$_" }
if (-not (Test-Path net.rel)) { throw 'sdcc net.c falhou' }
Remove-Item wx.rel -ErrorAction SilentlyContinue
& $b\sdcc -mz80 --opt-code-size -c -I (Join-Path $proj 'src') (Join-Path $proj 'src\wx.c') -o wx.rel 2>&1 | ForEach-Object { "$_" }
if (-not (Test-Path wx.rel)) { throw 'sdcc wx.c falhou' }
& $b\sdcc -mz80 --opt-code-size --no-std-crt0 --code-loc 0x0140 --data-loc 0 -I (Join-Path $proj 'src') (Join-Path $proj 'src\dashbrd.c') crt0.rel vdpcom.rel unapi.rel net.rel wx.rel -o dashbrd.ihx 2>&1 | ForEach-Object { "$_" }
$ErrorActionPreference='Stop'
if (-not (Test-Path dashbrd.ihx)) { throw 'sdcc nao gerou dashbrd.ihx' }
& $b\sdobjcopy -I ihex -O binary --gap-fill 0 dashbrd.ihx DASHBRD.COM
$sw.Stop()
"build: $($sw.ElapsedMilliseconds) ms; DASHBRD.COM = $((Get-Item DASHBRD.COM).Length) bytes; DASHBRD.UI = $((Get-Item DASHBRD.UI).Length) bytes"

