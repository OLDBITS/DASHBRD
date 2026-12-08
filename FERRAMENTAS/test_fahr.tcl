# test_fahr.tcl - ajustes #8/#9/#10: roda "dashbrd /F", tira capturas do relogio (titulo com UTC) e da janela de edicao (rotulo CITY).
set ::base "C:/FTP/MSX2_SDCC/PROJETOS/DASHBRD/build"
set ::log [open "$::base/fahr_run.log" w]
proc L {m} { puts $::log $m; flush $::log }
proc shot {n} { if {[catch {screenshot -raw "$::base/fahr_$n.png"} e]} { L "screenshot $n erro: $e" } else { L "shot fahr_$n.png" } }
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
after time 30 { set ::throttle on; L "30 s: dashbrd /F"; type_via_keybuf "cd \\dash\rdashbrd /F\r" }
after time 75 { shot relogio_F }
after time 80 { L "80 s: Z abre edicao"; keyhold 5 0x80 2.0 }
after time 84 { shot edicao }
after time 90 { L "90 s: ESC sai"; keyhold 7 0x04 1.5 }
after time 100 { L "fim"; close $::log; exit }
