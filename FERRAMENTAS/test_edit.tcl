# test_edit.tcl - D07: tecla Z (editar local), busca "Recife" no BR, escolha na lista, grava DASHBRD.CFG, sai com ESC.
# Tempos em segundos emulados; throttle on depois do boot (a rede e real). Sem leitura de memoria.
set ::base "C:/FTP/MSX2_SDCC/PROJETOS/DASHBRD/build"
set ::log [open "$::base/test_run.log" w]
proc L {m} { puts $::log $m; flush $::log }
proc shot {n} { if {[catch {screenshot -raw "$::base/dashbrd_$n.png"} e]} { L "screenshot $n erro: $e" } else { L "screenshot ok (dashbrd_$n.png)" } }
proc keyhold {row bit secs} { keymatrixdown $row $bit; after time $secs [list keymatrixup $row $bit] }
L "inicio"
set ::throttle off
catch {diskmanipulator mkdir hda1 /DASH}
catch {diskmanipulator chdir hda1 /DASH}
foreach f {DASHBRD.COM DASHBRD.UI DASHBRD.CFG} {
    catch {diskmanipulator delete hda1 $f}
}
foreach f {DASHBRD.COM DASHBRD.UI} {
    if {[catch {diskmanipulator import hda1 "$::base/$f"} e]} { L "import $f erro: $e" } else { L "import ok: $f" }
}
reset
after time 30 { set ::throttle on; L "30 s: dashbrd (sem /T)"; type_via_keybuf "cd \\dash\rdashbrd\r" }
after time 40 { shot clock }
after time 50 { L "50 s: tecla Z (abre edicao)"; keyhold 5 0x80 1.5 }
after time 54 { L "54 s: apaga o campo (12 BS: sobra folga, uma BS se perdia) e digita Recife + ENTER"; type_via_keybuf "\b\b\b\b\b\b\b\b\b\b\b\bRecife\r" }
after time 62 { shot edit_wait }
after time 75 { shot edit_list }
after time 77 { L "77 s: escolhe 1"; type_via_keybuf "1" }
after time 95 { shot after_pick }
after time 105 { L "105 s: ESC sai"; keyhold 7 0x04 1.5 }
after time 110 { type_via_keybuf "\r" }
after time 112 { L "112 s: type dashbrd.cfg"; type_via_keybuf "type dashbrd.cfg\r" }
after time 118 {
    if {[catch {get_screen} s]} { L "get_screen erro: $s" } else { L "tela:\n$s" }
    shot cfg
    L "fim"; close $::log; exit
}
