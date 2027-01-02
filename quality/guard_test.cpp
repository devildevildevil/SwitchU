#include "guard.hpp"
#include <cstdio>
#define C(x) if(!(x)) { printf("WRONG %s\n", #x); bad++; }
int main() { int bad=0; using namespace guard;
 for (auto p : {"/atmosphere","/Atmosphere/package3","/atmosphere/contents","/atmosphere/contents/0100000000001000/exefs.nsp","/atmosphere/contents/00FF0000B0057C10","/Nintendo/Contents","/emuMMC/SD00","/switch/SWIISU/swiisu.nro","/ulaunch","/hbmenu.nro","/payload.bin","/hekate_ctcaer_6.5.6.bin","/config/swiisu/swiisu.cfg","//atmosphere//x","/custom/../atmosphere/x","/atmosphere.","/atmosphere ./x","/Nintendo /x"}) C(!owner(p).empty() || !(printf("  %s\n",p)));
 for (auto p : {"/","/switch","/config","/switch/"}) C(!change(p));
 for (auto p : {"/custom/a.png","/switch/app/app.nro","/roms/gba","/config/other/x.ini","/backup/swiisu/saves/a","/atmosphere/contents/0100D0000000A000","/atmosphere/contents/0100D0000000A000/romfs/x","/atmosphere2","/notes.bin","/switch/swiisu2"}) C(change(p) || !(printf("  %s\n",p)));
 C(put("/")); C(put("/switch")); C(put("/custom")); C(!put("/atmosphere")); C(!put("/switch/swiisu")); C(put("/atmosphere/contents/0100D0000000A000/romfs")); C(tidy("/a//b/./c/")=="/a/b/c"); C(tidy("/a/../..")==""); C(room("/tmp")>0); printf(bad?"%d wrong\n":"guard ok\n",bad); return bad; }
