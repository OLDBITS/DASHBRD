# test_campo.tcl - #28: campo de texto com cursor. Z abre a edicao (CITY = "Brasilia", cursor no fim).
# 78 s: seta esquerda 3x -> cursor sob o 'l'. 80 s: digita X -> "BrasiXlia". 82 s: DEL -> "BrasiXia".
# Capturas: 79 (cursor movido), 81.0 e 81.3 (pisca), 83 (DEL). Rodar com o HD C:\FTP\hd4gmsx.dsk (skill openmsx-teste).
set ::base "C:/FTP/MSX2_SDCC/PROJETOS/DASHBRD/build"
set ::log [open "$::base/test_campo.log" w]
proc L {m} { puts $::log $m; flush $::log }
proc shot {n} { if {[catch {screenshot -raw "$::base/campo_$n.png"} e]} { L "shot $n erro: $e" } else { L "shot ok campo_$n.png" } }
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
after time 77 { shot 77 }
after time 78.0 { tap 8 0x10 0.1 }
after time 78.4 { tap 8 0x10 0.1 }
after time 78.8 { tap 8 0x10 0.1 }
after time 79.5 { shot 79 }
after time 80 { L "80 s: X"; type_via_keybuf "X" }
after time 81.0 { shot 81a }
after time 81.3 { shot 81b }
after time 82 { L "82 s: DEL"; tap 8 0x08 0.1 }
after time 83 { shot 83 }
after time 84 { L "84 s: ESC"; tap 7 0x04 1.5 }
after time 87 { shot 87 }
after time 88 { tap 7 0x04 1.5 }
after time 92 { L "fim"; close $::log; exit }
