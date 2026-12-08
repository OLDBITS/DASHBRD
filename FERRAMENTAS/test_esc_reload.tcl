# test_esc_reload.tcl - investigacao #16: quanto tempo o programa fica ocupado depois do ESC que cancela a edicao
# (ed_close -> ui_load). Capturas a cada 2 s. Copia do HD.
set ::base "C:/FTP/MSX2_SDCC/PROJETOS/DASHBRD/build"
set ::log [open "$::base/test_esc_reload.log" w]
proc L {m} { puts $::log $m; flush $::log }
proc shot {n} { if {[catch {screenshot -raw "$::base/esc_$n.png"} e]} { L "shot $n erro: $e" } else { L "shot ok esc_$n.png" } }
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
after time 40 { L "40 s: Z 0,5 s (abre edicao)"; tap 5 0x80 0.5 }
after time 44 { L "44 s: ESC 0,3 s (cancela: ed_close)"; tap 7 0x04 0.3 }
after time 45 { L "45 s"; shot 45 }
after time 47 { L "47 s"; shot 47 }
after time 49 { L "49 s"; shot 49 }
after time 51 { L "51 s"; shot 51 }
after time 53 { L "53 s"; shot 53 }
after time 55 { L "55 s"; shot 55 }
after time 57 { L "57 s"; shot 57 }
after time 59 { L "59 s"; shot 59 }
after time 61 { L "61 s: fim"; close $::log; exit }
