set out [open "C:/FTP/MSX2_SDCC/PROJETOS/DASHBRD/build/make_testdisk.log" w]
set f "C:/FTP/MSX2_SDCC/PROJETOS/DASHBRD/build/DASHTEST.dsk"
foreach cmd [list \
    [list diskmanipulator create $f] \
    [list diskmanipulator create $f 720] \
    [list diskmanipulator create $f 720 dos2] \
    [list diskmanipulator create $f dos2] \
    [list diskmanipulator help] ] {
    set r [catch {eval $cmd} msg]
    puts $out "[join $cmd { }] => rc=$r msg=$msg"
}
close $out
exit
