# test_esc_restore.tcl - #18: ESC que cancela a edicao deve restaurar a janela em instantes (sem reler o disco).
# Capturas em 45, 47, 49 s (ESC em 44 s). Copia do HD. Depois Z de 0,12 s em 52 s deve abrir a edicao.
set ::base "C:/FTP/MSX2_SDCC/PROJETOS/DASHBRD/build"
set ::log [open "$::base/test_esc_restore.log" w]
proc L {m} { puts $::log $m; flush $::log }
proc shot {n} { if {[catch {screenshot -raw "$::base/restore_$n.png"} e]} { L "shot $n erro: $e" } else { L "shot ok restore_$n.png" } }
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
after time 44 { L "44 s: ESC 0,3 s (cancela)"; tap 7 0x04 0.3 }
after time 45 { shot 45 }
after time 47 { shot 47 }
after time 52 { L "52 s: Z 1,0 s (deve abrir a edicao)"; tap 5 0x80 1.0 }
after time 54 { shot z54 }
after time 55 { L "55 s: Z 0,12 s (sem a edicao, idem)"; tap 5 0x80 0.12 }
after time 57 { shot z57 }
after time 56 { L "56 s: ESC (fecha)"; tap 7 0x04 0.3 }
after time 58 { shot 58 }
after time 61 { L "61 s: ESC (sai)"; tap 7 0x04 0.3 }
after time 66 { L "fim"; close $::log; exit }
