# test_title.tcl - #17: titulo WORLD TIME sem contador, UTC a direita em laranja. Copia do HD.
set ::base "C:/FTP/MSX2_SDCC/PROJETOS/DASHBRD/build"
set ::log [open "$::base/test_title.log" w]
proc L {m} { puts $::log $m; flush $::log }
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
after time 70 { if {[catch {screenshot -raw "$::base/title_70.png"} e]} { L "shot erro: $e" } else { L "shot ok" } }
after time 74 { L "fim"; close $::log; exit }
