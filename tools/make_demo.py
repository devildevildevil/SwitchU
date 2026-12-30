"""Builds demo_sd/: an invented library for trying SwitchU on a PC. No real games are involved."""
import cairocffi as c, math, os, random, struct, io
from PIL import Image
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'); D=os.path.join(R,'demo_sd'); pi=math.pi
def H(h): return tuple(int(h[i:i+2],16)/255 for i in(0,2,4))
def ridge(x,W,H_,y,amp,rnd,col,step=40):
    x.move_to(0,H_); x.line_to(0,y); px=0; py=y
    while px<W:
        nx=px+step*(.6+rnd.random()); ny=y+(rnd.random()-.5)*2*amp; x.curve_to(px+(nx-px)/2,py,px+(nx-px)/2,ny,nx,ny); px,py=nx,ny
    x.line_to(W,H_); x.close_path(); x.set_source_rgb(*col); x.fill()
def art(title,kind,pal,w=400,h=400):
    rnd=random.Random(title); s=c.ImageSurface(c.FORMAT_RGB24,w,h); x=c.Context(s); a,b,d,e=[H(p) for p in pal.split()]
    g=c.LinearGradient(0,0,0,h); g.add_color_stop_rgb(0,*a); g.add_color_stop_rgb(1,*b); x.set_source(g); x.paint()
    def dot(X,Y,r,col,al=1): x.set_source_rgba(*col,al); x.new_path(); x.arc(X,Y,r,0,2*pi); x.fill()
    if kind=='hills':
        dot(w*.68,h*.34,h*.15,e)
        for i in range(4):
            t=i/3; ridge(x,w,h,h*(.5+.13*i),h*.07,rnd,tuple(b[k]*(1-t)+d[k]*t for k in range(3)),w/5)
    elif kind=='space':
        for _ in range(90): dot(rnd.random()*w,rnd.random()*h,rnd.random()*1.8+.4,(1,1,1),rnd.random())
        dot(w*.5,h*.46,h*.24,d); x.save(); x.arc(w*.5,h*.46,h*.24,0,2*pi); x.clip(); dot(w*.6,h*.36,h*.24,e,.55); x.restore()
        x.save(); x.translate(w*.5,h*.46); x.rotate(-.35); x.scale(1,.24); x.set_source_rgba(*e,.9); x.set_line_width(9); x.arc(0,0,h*.38,-.1,pi+.1); x.stroke(); x.restore()
    elif kind=='city':
        dot(w*.5,h*.45,h*.27,e)
        for L in range(2):
            X=0
            while X<w:
                bw=rnd.randint(28,58); bh=h*(.28+rnd.random()*.26-L*.1); col=d if L else tuple((d[k]+b[k])/2 for k in range(3))
                x.set_source_rgb(*col); x.rectangle(X,h-bh,bw+1,bh); x.fill()
                if L:
                    for yy in range(int(h-bh)+10,h,16):
                        for xx in range(int(X)+7,int(X+bw)-7,12):
                            if rnd.random()<.4: x.set_source_rgba(*e,.8); x.rectangle(xx,yy,5,7); x.fill()
                X+=bw
    elif kind=='sea':
        dot(w*.32,h*.3,h*.11,e)
        for i in range(6):
            y=h*(.46+i*.1); t=i/5; x.move_to(0,h); x.line_to(0,y)
            for k in range(0,w+20,20): x.line_to(k,y+math.sin(k/w*7+i*1.7)*h*.028)
            x.line_to(w,h); x.close_path(); x.set_source_rgb(*[b[k]*(1-t)+d[k]*t for k in range(3)]); x.fill()
        x.set_source_rgb(1,1,1); x.move_to(w*.6,h*.24); x.line_to(w*.6,h*.5); x.line_to(w*.77,h*.5); x.close_path(); x.fill(); x.set_source_rgb(*e); x.move_to(w*.58,h*.3); x.line_to(w*.58,h*.5); x.line_to(w*.47,h*.5); x.close_path(); x.fill()
        x.set_source_rgb(*d); x.move_to(w*.42,h*.53); x.line_to(w*.82,h*.53); x.line_to(w*.74,h*.62); x.line_to(w*.5,h*.62); x.close_path(); x.fill()
    elif kind=='shapes':
        for i in range(16):
            X,Y,r=rnd.random()*w,rnd.random()*h*.8,h*(.05+rnd.random()*.12); col=rnd.choice((d,e,a)); x.save(); x.translate(X,Y); x.rotate(rnd.random()*6); x.set_source_rgba(*col,.92)
            [lambda:x.arc(0,0,r,0,2*pi),lambda:x.rectangle(-r,-r,2*r,2*r),lambda:(x.move_to(0,-r),x.line_to(r,r),x.line_to(-r,r),x.close_path())][i%3](); x.fill(); x.restore()
    elif kind=='road':
        dot(w*.5,h*.45,h*.22,e); ridge(x,w,h,h*.5,h*.05,rnd,tuple((b[k]+d[k])/2 for k in range(3)),w/6); x.set_source_rgb(*d); x.rectangle(0,h*.55,w,h); x.fill()
        x.set_source_rgb(.12,.12,.16); x.move_to(w*.48,h*.55); x.line_to(w*.52,h*.55); x.line_to(w*.95,h); x.line_to(w*.05,h); x.close_path(); x.fill()
        for i in range(5):
            t0=.55+.45*(i/5)**1.6; t1=t0+.05*(i+1)/3; ww=2+i*3; x.set_source_rgb(*e); x.rectangle(w/2-ww/2,h*t0,ww,h*(t1-t0)); x.fill()
    g=c.LinearGradient(0,h*.6,0,h); g.add_color_stop_rgba(0,0,0,0,0); g.add_color_stop_rgba(1,0,0,0,.6); x.set_source(g); x.paint()
    x.select_font_face('Outfit','' and 0 or c.FONT_SLANT_NORMAL,c.FONT_WEIGHT_BOLD); words=title.upper().split(); lines=[' '.join(words)] if len(words)<2 else [' '.join(words[:-1]),words[-1]]
    fs=60
    while True:
        x.set_font_size(fs)
        if max(x.text_extents(l)[2] for l in lines)<w*.86: break
        fs-=2
    y=h*.94-(len(lines)-1)*fs*.92
    for l in lines: x.set_source_rgb(1,1,1); x.move_to(w*.07,y); x.show_text(l); y+=fs*.92
    b_=io.BytesIO(); s.write_to_png(b_); return Image.open(b_).convert('RGB')
def sv(im,p): os.makedirs(os.path.dirname(p),exist_ok=True); im.save(p,quality=90)
T=[('Lantern Coast','sea','1b2a4a e07a5f 14304f ffd08a','Tidewell',2310),('Orbit Gardeners','space','0b1026 2b1b4d 4f7cac f6c177','Moss Room',845),('Brass Meridian','city','3a1c32 d9793d 2a1420 ffd9a0','Ninth Gear',1270),
('Hollow Pines','hills','0f2d2b 5f9e8f 0c2220 f4e8c1','Quiet Fern',3120),('Paper Comets','shapes','ffb3a7 ff7a70 2d3a6e fff1d0','Foldware',95),('Sunset Relay','road','44247a ff7b54 3a1650 ffe08a','Ninth Gear',410),
('Glasswing','hills','8ec5d6 f5d3c8 5a5f94 fffaf0','Quiet Fern',620),('Harbor Nine','city','0c1b33 2c6e8f 081225 9be7d8','Tidewell',1505),('Tin Astronaut','space','2a0a1f 7a1f3d d1495b edae49','Foldware',60)]
for i,(n,k,p,a,m) in enumerate(T):
    sv(art(n,k,p),f'{D}/demo_titles/{0x0100D0000000A000+i*0x1000:016X}.jpg')
open(f'{D}/demo_titles/list.txt','w').write(''.join(f'{0x0100D0000000A000+i*0x1000:016X}|{n}|{a}|{m}\n' for i,(n,k,p,a,m) in enumerate(T)))
def nro(path,name,author,ver,img):
    b=io.BytesIO(); img.resize((256,256)).save(b,'JPEG',quality=90); j=b.getvalue(); nacp=bytearray(0x4000); nacp[0:len(name)]=name.encode(); nacp[0x200:0x200+len(author)]=author.encode(); nacp[0x3060:0x3060+len(ver)]=ver.encode()
    size=0x1000; head=bytearray(size); head[0x10:0x14]=b'NRO0'; head[0x18:0x1c]=struct.pack('<I',size)
    os.makedirs(os.path.dirname(path),exist_ok=True)
    open(path,'wb').write(bytes(head)+b'ASET'+struct.pack('<I',0)+struct.pack('<6Q',0x38,len(j),0x38+len(j),0x4000,0,0)+j+bytes(nacp))
for f,n,k,p in(('filedrawer/filedrawer','File Drawer','shapes','274c77 6096ba a3cef1 e7ecef'),('savekeeper','Save Keeper','hills','2d6a4f 95d5b2 1b4332 ffe5a0'),('tidetunes/tidetunes','Tide Tunes','sea','5a189a c77dff 3c096c ffd6ff'),('clocktune','Clock Tune','space','14213d 3a506b fca311 ffffff')):
    nro(f'{D}/switch/{f}.nro',n,'Demo author','1.2.0',art(n,k,p))
for core in('snes9x','mgba','genesis_plus_gx','pcsx_rearmed','fbneo','nestopia','bsnes'):
    p=f'{D}/retroarch/cores/{core}_libretro_libnx.nro'; os.makedirs(os.path.dirname(p),exist_ok=True); open(p,'wb').write(b'\0'*64)
G={'snes':('sfc',[('Crystal Ferry','sea','264653 2a9d8f 1d3557 e9c46a',(520,370)),('Moss Knight','hills','283618 a3b18a 1b2a10 fefae0',(520,370)),('Rocket Bakery','shapes','ffcad4 f4acb7 9d8189 ffe5d9',(520,370)),('Desert Signal (USA)','hills','7f4f24 e6b980 582f0e fff3d6',None)]),
'gba':('gba',[('Pocket Drifters','road','003049 d62828 2b2d42 fcbf49',None),('Lumen Trail','hills','10002b 7b2cbf 240046 ffd166',None),('Bubble Post','shapes','caf0f8 90e0ef 0077b6 ffffff',(400,400))]),
'megadrive':('md',[('Turbo Heron','city','03071e dc2f02 03071e ffba08',(360,500)),('Neon Pilgrim','city','10002b ff006e 14001f 3a86ff',(360,500))]),
'psx':('cue',[('Static Island','sea','1a1a2e 536878 16213e e0e1dd',None),('Midnight Courier','road','0d1b2a 1b263b 0b132b e0fbfc',None)]),
'nes':('nes',[('Cave Lamp','space','161a1d 660708 a4161a f5f3f4',None),('Hop Mason','shapes','f8edeb fec89a d8572a 7a9e7e',None)]),'arcade':('zip',[('Star Furnace','space','240046 ff6d00 ff9e00 fff3b0',None)])}
for sy,(ext,L) in G.items():
    xml='<?xml version="1.0"?>\n<gameList>\n'
    for n,k,p,sz in L:
        f=f'{D}/roms/{sy}/{n}.{ext}'; os.makedirs(os.path.dirname(f),exist_ok=True); open(f,'wb').write(b'demo')
        if n!='Hop Mason': sv(art(n.split(' (')[0],k,p,*(sz or (400,400))),f'{D}/roms/{sy}/media/covers/{n}.jpg')
        if n!='Hop Mason': xml+=f'<game><path>./{n}.{ext}</path><name>{n.split(" (")[0]}</name><desc>An invented demo game used to show how descriptions from an ES-DE game list appear in SwitchU &amp; its details page.</desc></game>\n'
    open(f'{D}/roms/{sy}/gamelist.xml','w').write(xml+'</gameList>\n')
sv(art(' ','sea','ffb703 fb8500 023047 ffffff'),f'{D}/demo_titles/user.jpg')
sv(art(' ','hills','cdb4db ffc8dd 5e548e fff1e6',900,300),f'{D}/config/switchu/pictures/Lilac hills.jpg')
sv(art(' ','city','14213d 3d5a80 0b132b ffd6a5',900,300),f'{D}/config/switchu/pictures/Night city.jpg')
# two pretend systems for the save tool
def sf(p,n,seed):
    os.makedirs(os.path.dirname(p),exist_ok=True); r=random.Random(seed); open(p,'wb').write(bytes(r.getrandbits(8) for _ in range(n)))
A,B='AAAA000000000000AAAA00000000000','BBBB000000000000BBBB00000000000'; N=f'{D}/demo_nands'
for nand,u,g,sd,big in(('sys',A+'1','A',1,1),('sys',A+'2','A',2,0),('sys',A+'1','C',3,0),('sys',A+'1','D',4,0),('sys',A+'2','F',5,0),('emuRAW1',B+'1','A',9,0),('emuRAW1',B+'1','E',10,0)):
    R_=f'{N}/{nand}/0100D0000000{g}000/{u}'; sf(R_+'/progress.dat',4096+sd*700,sd); sf(R_+'/slot1/world.bin',(600000 if big else 30000)+sd,sd+50)
    if big: sf(R_+'/slot1/photos/001.bin',70000,70); sf(R_+'/.meta',17,71); os.makedirs(R_+'/slot2',exist_ok=True)
sf(f'{N}/sys/0100D0000000B000/device/shared.dat',9000,20)
