# test_lista.tcl - verifica a lista de locais (ED_LIST): 1-3 escolhe, ESC desiste, buffer do teclado.
# 75 s Z; apaga "Brasilia" (8x BS); digita Springfield, TAB, US, ENTER -> lista. 95 s ESC (desiste).
# 100 s Z de novo; ENTER (pesquisa o mesmo texto); 115 s tecla 2 -> escolhe Missouri. Capturas a cada passo.
# Rodar com o HD C:\FTP\hd4gmsx.dsk (skill openmsx-teste).
set ::base "C:/FTP/MSX2_SDCC/PROJETOS/DASHBRD/build"
set ::log [open "$::base/test_lista.log" w]
proc L {m} { puts $::log $m; flush $::log }
proc shot {n} { if {[catch {screenshot -raw "$::base/lista_$n.png"} e]} { L "shot $n erro: $e" } else { L "shot ok lista_$n.png" } }
proc tap {row bit secs} { keymatrixdown $row $bit; after time $secs [list keymatrixup $row $bit] }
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
after time 75 { L "75 s: Z"; tap 5 0x80 0.5 }
for {set i 0} {$i < 9} {incr i} { after time [expr {77 + $i * 0.3}] { tap 7 0x20 0.1 } }
after time 80 { L "80 s: Springfield"; type_via_keybuf "Springfield" }
after time 81.5 { L "TAB"; tap 7 0x08 0.1 }
after time 82.0 { tap 7 0x20 0.1 }
after time 82.4 { tap 7 0x20 0.1 }
after time 83 { L "US ENTER"; type_via_keybuf "US\r" }
after time 84 { shot 84 }
after time 95 { shot 95 }
after time 96 { L "96 s: tecla 1"; type_via_keybuf "1" }
for {set i 1} {$i <= 24} {incr i} { after time [expr {96 + $i * 0.25}] [list shot "s$i"] }
after time 103 { L "103 s: tecla U (deve responder)"; tap 5 0x04 0.3 }
after time 106 { shot 106 }
after time 115 { shot 115 }
after time 116 { L "116 s: ESC sai"; tap 7 0x04 1.5 }
after time 122 { L "fim"; close $::log; exit }