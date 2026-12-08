# test_dashbrd.ps1 - roda build\DASHBRD.COM no openMSX (CIEL_Expert-Turbo + Nextor) com o HD do usuario (autorizado em 2026-12-04).
# O script Tcl importa o .COM em \DASH do HD. RECUSA se houver um openMSX com o HD aberto.
param([string]$Script = 'test_dashbrd.tcl')   # test_sntp.tcl = D05b (sem /T, hora pela rede)
$ErrorActionPreference='Stop'
$proj = Split-Path -Parent $PSScriptRoot
$img = 'C:\FTP\hd4gmsx.dsk'
# MEDIDO 2026-12-04: depois de cada rodada um openmsx.exe ainda fica ~20 s na lista ate sair sozinho: espera ate 60 s antes de recusar
$t0 = Get-Date
while (((Get-Date) - $t0).TotalSeconds -lt 60 -and (tasklist /FI "IMAGENAME eq openmsx.exe" | Select-String "openmsx.exe")) { Start-Sleep 3 }
$aberto = tasklist /FI "IMAGENAME eq openmsx.exe" | Select-String 'openmsx.exe'
if ($aberto) { throw 'ha um openMSX aberto: feche-o antes (o HD nao pode estar em uso)' }
Remove-Item (Join-Path $proj 'build\test_run.log') -ErrorAction SilentlyContinue
Remove-Item (Join-Path $proj 'build\dashbrd_t*.png') -ErrorAction SilentlyContinue
$tcl = (Join-Path $PSScriptRoot $Script).Replace('\','/')
$p = Start-Process 'C:\Program Files\openMSX\openmsx.exe' -ArgumentList '-machine','CIEL_Expert-Turbo','-ext','ram1mb','-ext','moonsound','-ext','SunriseIDE_Nextor','-ext','SMXWiFi_local','-hda',"`"$img`"",'-script',$tcl -PassThru
if ($p.WaitForExit(200000)) { "openMSX saiu (codigo $($p.ExitCode))" } else { $p.Kill(); 'openMSX passou de 200 s: encerrado' }
