# test_zgate.tcl - #20: Z so abre a edicao com a rede pronta; antes, o botao Z fica DISABLE.
# Z 0,5 s em 33 s (antes da rede) -> nao deve abrir; captura em 34 s (botao DISABLE).
# Z 0,5 s em 75 s (depois da rede) -> deve abrir; captura em 77 s.
set ::base "C:/FTP/MSX2_SDCC/PROJETOS/DASHBRD/build"
set ::log [open "$::base/test_zgate.log" w]
proc L {m} { puts $::log $m; flush $::log }
proc shot {n} { if {[catch {screenshot -raw "$::base/zgate_$n.png"} e]} { L "shot $n erro: $e" } else { L "shot ok zgate_$n.png" } }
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
after time 31 { shot 31 }
after time 33 { L "33 s: Z 0,5 s (antes da rede, nao deve abrir)"; tap 5 0x80 0.5 }
after time 37 { shot 37 }
after time 41 { shot 41 }
after time 75 { L "75 s: Z 0,5 s (depois da rede, deve abrir)"; tap 5 0x80 0.5 }
after time 77 { shot 77 }
after time 80 { L "80 s: ESC (sai)"; tap 7 0x04 0.3 }
after time 86 { L "fim"; close $::log; exit }
