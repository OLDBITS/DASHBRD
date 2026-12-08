# test_dashbrd.tcl - teste do DASHBRD.COM no openMSX (CIEL_Expert-Turbo + Nextor + SMXWiFi_local + hd4gmsx.dsk, autorizado pelo usuario em 2026-12-04).
# Importa build\DASHBRD.COM e build\DASHBRD.UI em hda1:\DASH, da reset e roda 2 vezes com hora UTC fixa (/T):
#   A) 2026-12-04 12:00 UTC (verao no hemisferio sul)   B) 2026-07-15 12:00 UTC (verao no hemisferio norte)
# Em cada rodada: captura do bloco 1 (s :0x) e do bloco 2 (s :3x), ESC, confere o prompt.
# Tempos do 'after time' em SEGUNDOS emulados; throttle off (o tempo emulado anda mais rapido que o real). Sem coroutine e sem 'clock'.
set ::base "C:/FTP/MSX2_SDCC/PROJETOS/DASHBRD/build"
set ::log [open "$::base/test_run.log" w]
proc L {m} { puts $::log $m; flush $::log }
proc shot {n} { if {[catch {screenshot -raw "$::base/dashbrd_$n.png"} e]} { L "screenshot $n erro: $e" } else { L "screenshot ok (dashbrd_$n.png)" } }
proc esc {} { keymatrixdown 7 0x04; after time 0.3 { keymatrixup 7 0x04 } }
L "inicio (script carregado)"
set ::throttle off
catch {diskmanipulator mkdir hda1 /DASH}
if {[catch {diskmanipulator chdir hda1 /DASH} e]} { L "chdir erro: $e" }
foreach f {DASHBRD.COM DASHBRD.UI} {
    catch {diskmanipulator delete hda1 $f}
    if {[catch {diskmanipulator import hda1 "$::base/$f"} e]} { L "import $f erro: $e" } else { L "import ok: hda1:\\DASH\\$f" }
}
reset
L "reset"
after time 30 { L "30 s: dashbrd /T202612041200"; type_via_keybuf "cd \\dash\rdashbrd /T202612041200\r" }
after time 40 { L "40 s: bloco 1 (dez)"; shot dez_b1 }
after time 68 { L "68 s: bloco 2 (dez)"; shot dez_b2 }
after time 72 { L "72 s: ESC"; esc }
after time 75 {
    if {[catch {get_screen} s]} { L "75 s: get_screen erro: $s" } else { L "75 s: tela de texto:\n$s" }
    L "75 s: dashbrd /T202607151200"; type_via_keybuf "dashbrd /T202607151200\r"
}
after time 84 { L "84 s: bloco 1 (jul)"; shot jul_b1 }
after time 112 { L "112 s: bloco 2 (jul)"; shot jul_b2 }
after time 116 { L "116 s: ESC"; esc }
after time 119 {
    if {[catch {get_screen} s]} { L "119 s: get_screen erro: $s" } else { L "119 s: tela de texto:\n$s" }
    L "fim"
    close $::log
    exit
}
