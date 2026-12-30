"""Builds a preview folder with chosen games. Only names and addresses of the official pictures: no game picture is included.
Usage: python3 tools/make_mine.py <folder>"""
import os, shutil, sys, struct, random
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'); O=sys.argv[1]; D=O+'/demo_sd'; shutil.rmtree(D,ignore_errors=True)
for p in ('demo_titles','switch','retroarch/cores','roms/gc','demo_save'): os.makedirs((O if p=='demo_save' else D)+'/'+p,exist_ok=True)
E='https://img-eshop.cdn.nintendo.net/i/'
T=[('010015100B514000','Super Mario Bros. Wonder','Nintendo','bf2fca7eed5ad7ec96d03025907ea52c3efe168e02c8be96e868d8430a247a57','87e8aa5f1fdc950b88eae7d7c62ed185c8a6373c845090bbdb2e2cf039b38da1'),
 ('01006DC020DB8000','PATAPON 1+2 REPLAY','BANDAI NAMCO Entertainment','0de04238a85a4c5deb0a18e468c48a122bcd5050b4813938a579668a4a9685fa','11de7f3936b94ddc9e148e9c390b22417e090f4a10c55333dc717239f5422664'),
 ('0100F2C0115B6000','The Legend of Zelda: Tears of the Kingdom','Nintendo','4b53da7ca4b118fe37c8b8040609b84dc63214d6131c51592486de9bf29ef29c','fb30eab428df3fc993b41c76e20f72e4d76d49734d17d31996b5ab61c414b117')]
S='/roms/gc/Sonic Riders (USA) (En,Ja,Fr,De,Es,It).rvz'; open(D+S,'wb').write(b'demo')
open(D+'/demo_titles/list.txt','w').write(''.join(f'{i}|{n}|{a}|0\n' for i,n,a,*_ in T)); shutil.copy(R+'/demo_sd/demo_titles/user.jpg',D+'/demo_titles/')
L=[(f't:{i}',s,E+h+'.jpg') for i,_,_,c,b in T for s,h in ((0,c),(1,b))]+[('r:'+S,0,'https://thumbnails.libretro.com/Nintendo%20-%20GameCube/Named_Boxarts/Sonic%20Riders%20%28USA%29%20%28En%2CJa%2CFr%2CDe%2CEs%2CIt%29.png')]
open(D+'/demo_online.txt','w').write(''.join(f'{a}\t{s}\t{u}\n' for a,s,u in L))
for f in ('savekeeper.nro','clocktune.nro'): shutil.copy(R+'/demo_sd/switch/'+f,D+'/switch/')
b=bytearray(open(R+'/demo_sd/switch/savekeeper.nro','rb').read()); size=struct.unpack_from('<I',b,0x18)[0]; n=size+struct.unpack_from('<Q',b,size+24)[0]; b[n:n+0x300]=bytes(0x300); b[n:n+7]=b'Dolphin'; b[n+0x200:n+0x204]=b'naga'; b[n+0x3060:n+0x3070]=b'1.2.5'.ljust(16,b'\0'); os.makedirs(D+'/switch/dolphin',exist_ok=True); open(D+'/switch/dolphin/dolphin.nro','wb').write(b)
for nand,u in (('sys','AAAA000000000000AAAA000000000001'),('emuRAW1','BBBB000000000000BBBB000000000001')):
    for k,(i,*_) in enumerate(T):
        if nand!='sys' and k==1: continue
        p=f'{D}/demo_nands/{nand}/{i}/{u}'; os.makedirs(p,exist_ok=True); r=random.Random(k+len(nand)); open(p+'/progress.dat','wb').write(bytes(r.getrandbits(8) for _ in range(40000+k*9000)))
t=1798400000; home=[(0,0,3,2,'w:recent'),(3,0,2,2,'t:010015100B514000'),(5,0,2,1,'t:01006DC020DB8000'),(5,1,1,1,'r:'+S),(6,1,1,1,'s:gc'),(0,2,2,1,'w:clock'),(2,2,1,1,'w:battery'),(3,2,1,1,'h:/switch/dolphin/dolphin.nro'),(4,2,1,1,'a:saves'),(5,2,1,1,'a:album')]
open(O+'/demo_save/switchu.cfg','w').write('light=1\nbg=1\ncols=6\ncarousel=1\n'+''.join(f'tile={x},{y},{w},{h}\t{r}\n' for x,y,w,h,r in home)+''.join(f'recent={t-k*86400}\t{r}\n' for k,r in enumerate(('t:0100F2C0115B6000','t:010015100B514000','t:01006DC020DB8000','r:'+S)))+'emu=gc\t/switch/dolphin/dolphin.nro\n')
