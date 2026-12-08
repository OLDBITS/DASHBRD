# test_sntp.tcl - D05b: roda DASHBRD SEM /T (hora pelo SNTP via TCP/IP UNAPI da SMXWiFi_local) e le o estado da rede na memoria.
# Enderecos lidos de build\dashbrd.map (atualizar se o build mudar). Tempos em segundos emulados; throttle ON (a rede e real).
set ::base "C:/FTP/MSX2_SDCC/PROJETOS/DASHBRD/build"
set ::log [open "$::base/test_run.log" w]
proc L {m} { puts $::log $m; flush $::log }
proc shot {n} { if {[catch {screenshot -raw "$::base/dashbrd_$n.png"} e]} { L "screenshot $n erro: $e" } else { L "screenshot ok (dashbrd_$n.png)" } }
proc esc {} { keymatrixdown 7 0x04; after time 0.3 { keymatrixup 7 0x04 } }
proc rb {a} { return [debug read memory $a] }
proc st {t} {
    set u 0; for {set i 3} {$i >= 0} {incr i -1} { set u [expr {$u * 256 + [rb [expr {0x5BEA + $i}]]}] }
    L "$t: un_n=[rb 0x5BD9] slot=[format %02X [rb 0x5BDA]] seg=[format %02X [rb 0x5BDB]] entry=[format %02X%02X [rb 0x5BDD] [rb 0x5BDC]] state=[rb 0x5BE5] err=[rb 0x5BE6] udp=[rb 0x5BE7] ver=[rb 0x5BE8].[rb 0x5BE9] utc2000=$u"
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
after time 30 { set ::throttle on; L "30 s: dashbrd (sem /T)";type_via_keybuf "cd \\dash\rdashbrd\r" }
after time 36 { st "36 s" }
after time 42 { st "42 s"; shot sntp_a }
after time 50 { st "50 s"; shot sntp_b }
after time 62 { shot wx_c }
after time 66 { esc }
after time 69 {
    if {[catch {get_screen} s]} { L "get_screen erro: $s" } else { L "tela:\n$s" }
    L "fim"; close $::log; exit
}
