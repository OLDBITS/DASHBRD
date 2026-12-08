param([string]$Def = '', [switch]$Test)   # -Test: versao de TESTE (-DTESTVARS: estado em D5xx, saida em build_t\); sem -Test: LANCAMENTO (build\). -Def: opcional (so testes): ex. '-DMINSEG=128'
# OPL4_SAMPLER (EXP_OVERLAY, S134): compila MSXSAMP4.COM (parte residente) + MSXSAMP4.OVL (overlays TIMELINE, MAP e HELP; MSX-DOS 2 / Nextor).
# Etapas: (1) sdcc -S gera o assembly; (2) ovsplit.py poe as funcoes dos overlays em areas OVTL/OVMAP/OVHLP; (3) 3 tipos de ligacao:
#   A = medir (tamanhos), B = final (todos os overlays NA JANELA = mesmo endereco; da saida vem o .COM), C = um overlay por vez na janela (dele vem a imagem).
# A janela fica logo depois da parte residente; _DATA depois da janela (so RAM, nao entra no arquivo).
# ATENCAO: o SDCC nao devolve erro de forma confiavel; este script confere o .ihx, o tamanho e a sobreposicao.
$ErrorActionPreference='Stop'
$b='C:\SDCC\bin'
$env:Path = "$b;$env:Path"
$src = Join-Path $PSScriptRoot 'src'
$tools = Join-Path $PSScriptRoot 'FERRAMENTAS'
if ($Test) { $Def = ($Def + ' -DTESTVARS').Trim(); $out = Join-Path $PSScriptRoot 'build_t' } else { $out = Join-Path $PSScriptRoot 'build' }
New-Item -ItemType Directory -Force $out | Out-Null
Set-Location $out
Remove-Item sampler.ihx, sampler.rel, mapcom.rel, MSXSAMP4.COM, MSXSAMP4.OVL, sampler.asm, sampler_ov.asm, sampler_ov.rel, a.ihx, b.ihx, c_*.ihx -ErrorAction SilentlyContinue
function Chk($what) { if ($LASTEXITCODE -ne 0) { throw "$what falhou ($LASTEXITCODE)" } }
& $b\sdasz80 -o crt0com.rel "$src\crt0com.s"; Chk 'crt0com'
& $b\sdasz80 -o hwcom.rel "$src\hwcom.s"; Chk 'hwcom'
& $b\sdasz80 -o mapcom.rel "$src\mapcom.s"; Chk 'mapcom'
$defa = @(); if ($Def) { $defa = @($Def -split '\s+') }
Copy-Item "$src\*.h" . -Force -ErrorAction SilentlyContinue
Copy-Item "$src\sampler.c" . -Force
$ErrorActionPreference='Continue'      # avisos do SDCC saem em stderr; o que vale e o .asm/.rel/.ihx
& $b\sdcc -mz80 --opt-code-size --no-std-crt0 @defa -S sampler.c 2>&1 | ForEach-Object { "$_" }
$ErrorActionPreference='Stop'
if (-not (Test-Path sampler.asm)) { throw 'sdcc nao gerou sampler.asm' }
$stamp = Get-Random -Minimum 1 -Maximum 65535
python "$tools\ovsplit.py" sampler.asm sampler.c sampler_ov.asm --stamp $stamp; Chk 'ovsplit (auditoria dos overlays)'
& $b\sdasz80 -plosgff sampler_ov.asm; Chk 'sdasz80 sampler_ov'
if (-not (Test-Path sampler_ov.rel)) { throw 'sdasz80 nao gerou sampler_ov.rel' }
function Link($name, $win, $dat, $init, $ovbase) {      # $ovbase: hashtable area -> endereco (hex string)
    $ov = ($ovbase.Keys | % { "-a $_ = 0x$($ovbase[$_])" }) -join "`n"
    @"
-mjwx
-i $name.ihx
-a _HOME = 0x0140
-a _MAPC = 0x0340
-a _CODE = 0x0590
$ov
-a _INITIALIZER = 0x$init
-a _DATA = 0x$dat
-k $b\..\lib\z80
-l z80
sampler_ov.rel
crt0com.rel
hwcom.rel
mapcom.rel

-e
"@ | Set-Content "$name.lk" -Encoding ASCII
    & $b\sdldz80 -nf "$name.lk" 2>&1 | ForEach-Object { "$_" }
    if (-not (Test-Path "$name.ihx")) { throw "link $name nao gerou o .ihx" }
}
function Sym($map, $n) { $null = $map -match "([0-9A-F]{8})\s+$n\b"; [Convert]::ToInt32($Matches[1],16) }
# A: medir (janela e dados longe; _INITIALIZER logo depois do codigo)
$far = 'E000'
Link 'a' 0 'F000' $far @{ _OVTL = $far; _OVMAP = $far; _OVHLP = $far }
$mapA = Get-Content a.map -Raw
$code_s = Sym $mapA 's__CODE'; $code_l = Sym $mapA 'l__CODE'; $ini_l = Sym $mapA 'l__INITIALIZER'
$lt = Sym $mapA 'l__OVTL'; $lm = Sym $mapA 'l__OVMAP'; $lh = Sym $mapA 'l__OVHLP'
$init = $code_s + $code_l
$rend = $init + $ini_l
$win = ($rend + 15) -band (-bnot 15)
$wsz = [Math]::Max($lt, [Math]::Max($lm, $lh))
$dat = $win + $wsz
$wh = $win.ToString('X4'); $dh = $dat.ToString('X4'); $ih = $init.ToString('X4')
# B: final (todos os overlays na janela)
Link 'b' $win $dh $ih @{ _OVTL = $wh; _OVMAP = $wh; _OVHLP = $wh }
# C: um overlay por vez na janela (os outros longe)
Link 'c_tl'  $win $dh $ih @{ _OVTL = $wh;  _OVMAP = '4000'; _OVHLP = '4000' }
Link 'c_map' $win $dh $ih @{ _OVTL = '4000'; _OVMAP = $wh;  _OVHLP = '4000' }
Link 'c_hlp' $win $dh $ih @{ _OVTL = '4000'; _OVMAP = '4000'; _OVHLP = $wh }
python "$tools\mkovl.py" . $wh $rend.ToString('X') $stamp $lt $lm $lh b.ihx c_tl.ihx c_map.ihx c_hlp.ihx; Chk 'mkovl'
$map = Get-Content b.map -Raw
$home_l = Sym $map 'l__HOME'; $code_s = Sym $map 's__CODE'; $dat2 = Sym $map 's__DATA'; $dl = Sym $map 'l__DATA'
$len = (Get-Item MSXSAMP4.COM).Length
"MSXSAMP4.COM = $len bytes; HOME 140h+$($home_l.ToString('X')); janela $wh tamanho $($wsz.ToString('X')) (TL $($lt.ToString('X')) MAP $($lm.ToString('X')) HLP $($lh.ToString('X'))); dados (RAM) em $($dat2.ToString('X')) tamanho $($dl.ToString('X'))"
if ($dat2 -ne $dat) { throw "dados em $($dat2.ToString('X')) e nao em ${dh}: o ligador moveu _DATA" }
if (0x140 + $home_l -gt $code_s) { throw '_HOME passa de _CODE (aumente o endereco de _CODE no lk)' }
$mc_s = Sym $map 's__MAPC'; $mc_l = Sym $map 'l__MAPC'
if ($mc_s -ne 0x340 -or $mc_s + $mc_l -gt $code_s) { throw '_MAPC (mapper, pagina 0) deve ficar em 0340h e terminar antes de _CODE' }
$lim = if ($Test) { 0xD500 } else { 0xD4F0 }
if ($dat2 + $dl -ge $lim) { throw ('dados passam de {0:X}h (TPA do Expert 3 = D606h: pilha precisa de >= 0x116 B; versao de teste: area D5xx)' -f $lim) }
"folga ate o limite ({0:X}h): {1} bytes" -f $lim, ($lim - ($dat2 + $dl))
