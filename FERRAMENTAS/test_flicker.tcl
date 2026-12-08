# test_flicker.tcl - ajuste #6: digita "Recife" letra por letra e tira uma captura apos cada letra.
# Objetivo: achar quadros em que a caixa do campo ZIP/CIDADE aparece VAZIA com texto ja digitado (piscar).
# Tempos em segundos emulados. Throttle on depois do boot.
set ::base "C:/FTP/MSX2_SDCC/PROJETOS/DASHBRD/build"
set ::log [open "$::base/flicker_run.log" w]
proc L {m} { puts $::log $m; flush $::log }
proc shot {n} { if {[catch {screenshot -raw "$::base/flk_$n.png"} e]} { L "screenshot $n erro: $e" } else { L "shot flk_$n.png" } }
proc keyhold {row bit secs} { keymatrixdown $row $bit; after time $secs [list keymatrixup $row $bit] }
L "inicio"
set ::throttle off
catch {diskmanipulator mkdir hda1 /DASH}
catch {diskmanipulator chdir hda1 /DASH}
foreach f {DASHBRD.COM DASHBRD.UI DASHBRD.CFG} { catch {diskmanipulator delete hda1 $f} }
foreach f {DASHBRD.COM DASHBRD.UI} {
    if {[catch {diskmanipulator import hda1 "$::base/$f"} e]} { L "import $f erro: $e" } else { L "import ok: $f" }
}
reset
after time 30 { set ::throttle on; L "30 s: dashbrd"; type_via_keybuf "cd \\dash\rdashbrd\r" }
after time 50 { L "50 s: Z abre edicao"; keyhold 5 0x80 2.0 }
after time 53 { shot aberta }
after time 54 { L "54 s: apaga campo (12 BS)"; type_via_keybuf "\b\b\b\b\b\b\b\b\b\b\b\b" }
after time 58 { shot base }
# letras: uma por vez, captura 0.25 s depois de cada
set ::letras {R e c i f e}
set ::k 0
set ::t 60
foreach c {R e c i f e} {
    set ::t [expr {$::t + 2}]
    set ::i $::k
    after time $::t [list apply {{ch n} { type_via_keybuf $ch; L "letra $n: $ch" }} $c $::k]
    after time [expr {$::t + 1}] [list shot "L$::k"]
    incr ::k
}
after time 80 { L "80 s: ESC sai"; keyhold 7 0x04 1.5 }
after time 95 { L "fim"; close $::log; exit }
