# test_wx.tcl - D05/D06: roda DASHBRD sem /T e acompanha SNTP -> geocodificacao -> previsao pela memoria (enderecos do build\dashbrd.map).
# Leituras durante uma chamada a UNAPI podem vir com lixo (pagina 0 trocada): olhar a sequencia, nao uma leitura so.
set ::base "C:/FTP/MSX2_SDCC/PROJETOS/DASHBRD/build"
set ::log [open "$::base/test_run.log" w]
proc L {m} { puts $::log $m; flush $::log }
proc shot {n} { if {[catch {screenshot -raw "$::base/dashbrd_$n.png"} e]} { L "screenshot $n erro: $e" } else { L "screenshot ok (dashbrd_$n.png)" } }
proc esc {} { keymatrixdown 7 0x04; after time 1.5 { keymatrixup 7 0x04 } }
proc rb {a} { return [debug read memory $a] }
proc st {t} {
    set s ""
    for {set i 0} {$i < 48} {incr i} { set c [rb [expr {0x5C24 + $i}]]; if {$c >= 32 && $c < 127} { append s [format %c $c] } else { append s [format {\x%02X} $c] } }
    L "$t: ws=[rb 0x5B2C] net=[rb 0x5C05] http=[rb 0x5C1C] fail=[rb 0x5C1D] code=[expr {[rb 0x5C1E] + 256*[rb 0x5C1F]}] conn=[rb 0x5C20] hdr=[rb 0x5C21] line=[rb 0x5C22] n=[expr {[rb 0x5C54] + 256*[rb 0x5C55]}] geo=[rb 0x5C5D] fc=[rb 0x5CA9] raw=$s"
}
L "inicio"
set ::throttle off
catch {diskmanipulator mkdir hda1 /DASH}
catch {diskmanipulator chdir hda1 /DASH}
foreach f {DASHBRD.COM DASHBRD.UI} {
    catch {diskmanipulator delete hda1 $f}
    if {[catch {diskmanipulator import hda1 "$::base/$f"} e]} { L "import $f erro: $e" } else { L "import ok: $f" }
}
reset
after time 30 { set ::throttle on; L "30 s: dashbrd (sem /T)"; type_via_keybuf "cd \\dash\rdashbrd\r" }
foreach s {33 35 37 39 41 43 45 47 49 51 53 55 57 59} { after time $s [list st "$s s"] }
after time 60 { shot wx_c }
after time 62 { esc }
after time 66 {
    if {[catch {get_screen} s]} { L "get_screen erro: $s" } else { L "tela:\n$s" }
    L "fim"; close $::log; exit
}
