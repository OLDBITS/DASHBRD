# test_ztap.tcl - #16: toque curto de Z (0,08 s e 0,12 s) deve abrir a edicao; ESC fecha; ESC sai.
# Rodar com o HD C:\FTP\hd4gmsx.dsk (skill openmsx-teste). Tempos em segundos emulados.
set ::base "C:/FTP/MSX2_SDCC/PROJETOS/DASHBRD/build"
set ::log [open "$::base/test_ztap_old.log" w]
proc L {m} { puts $::log $m; flush $::log }
proc shot {n} { if {[catch {screenshot -raw "$::base/ztapold_$n.png"} e]} { L "shot $n erro: $e" } else { L "shot ok ztapold_$n.png" } }
proc tap {row bit secs} { keymatrixdown $row $bit; after time $secs [list keymatrixup $row $bit] }
L "inicio"
set ::throttle off
catch {diskmanipulator mkdir hda1 /DASH}
catch {diskmanipulator chdir hda1 /DASH}
foreach f {DASHBRD.COM DASHBRD.UI DASHBRD.CFG} { catch {diskmanipulator delete hda1 $f} }
foreach f {DASHBRD.COM DASHBRD.UI} {
    if {[catch {diskmanipulator import hda1 "C:/FTP/MSX2_SDCC/PROJETOS/DASHBRD/RELEASE/R0.4/$f"} e]} { L "import $f erro: $e" } else { L "import ok: $f" }
}
reset
after time 30 { set ::throttle on; L "30 s: dashbrd"; type_via_keybuf "cd \\dash\rdashbrd\r" }
after time 40 { L "40 s: toque Z 0,08 s"; tap 5 0x80 0.08 }
after time 42 { shot z008 }
after time 44 { L "44 s: ESC (fecha edicao)"; tap 7 0x04 0.5 }
after time 62 { L "62 s: toque Z 0,12 s (depois do redesenho do ESC)"; tap 5 0x80 0.12 }
after time 63 { shot z012_63 }
after time 65 { shot z012_65 }
after time 67 { shot z012_67 }
after time 69 { L "69 s: ESC (fecha edicao, se abriu)"; tap 7 0x04 0.5 }
after time 75 { L "75 s: ESC (sai)"; tap 7 0x04 0.5 }
after time 81 {
    if {[catch {get_screen} s]} { L "get_screen erro: $s" } else { L "tela:\n$s" }
    L "fim"; close $::log; exit
}

