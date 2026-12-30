"""Draws SwitchU's icon set (white on transparent, 96px) and the .nro icon. Needs cairocffi, Pillow."""
import cairocffi as c, math, os, io
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'); O=os.path.join(R,'romfs','icons'); pi=math.pi
def rr(x,a,b,w,h,r):
    x.new_sub_path(); x.arc(a+w-r,b+r,r,-pi/2,0); x.arc(a+w-r,b+h-r,r,0,pi/2); x.arc(a+r,b+h-r,r,pi/2,pi); x.arc(a+r,b+r,r,pi,1.5*pi); x.close_path()
def dot(x,a,b,r): x.new_sub_path(); x.arc(a,b,r,0,2*pi); x.fill()
def line(x,*p):
    x.move_to(*p[0]); [x.line_to(*q) for q in p[1:]]; x.stroke()
def circ(x,a,b,r): x.new_sub_path(); x.arc(a,b,r,0,2*pi); x.stroke()
I={}
def icon(f): I[f.__name__.strip('_')]=f; return f
@icon
def home(x): line(x,(12,46),(48,16),(84,46)); line(x,(22,42),(22,80),(74,80),(74,42)); line(x,(48,80),(48,60))
@icon
def console(x): rr(x,8,26,80,44,14); x.stroke(); line(x,(28,26),(28,70)); line(x,(68,26),(68,70)); dot(x,18,42,4); dot(x,78,54,4)
@icon
def apps(x):
    for a,b in((14,14),(54,14),(14,54)): rr(x,a,b,28,28,8); x.stroke()
    line(x,(68,54),(68,82)); line(x,(54,68),(82,68))
@icon
def pad(x): rr(x,8,28,80,42,20); x.stroke(); line(x,(30,40),(30,58)); line(x,(21,49),(39,49)); dot(x,62,55,5); dot(x,72,43,5)
@icon
def gear(x): # one solid wheel with eight broad teeth, so it can't be mistaken for a sun
    n=8; p=[]
    for i in range(n):
        for d,r in((-.300,29),(-.175,41),(.175,41),(.300,29)): a=(i+.5)*2*pi/n+d; p.append((48+r*math.cos(a),48+r*math.sin(a)))
    x.new_path(); x.move_to(*p[0]); [x.line_to(*q) for q in p[1:]]; x.close_path(); x.new_sub_path(); x.arc_negative(48,48,13,2*pi,0); x.close_path(); x.set_fill_rule(c.FILL_RULE_EVEN_ODD); x.fill_preserve(); x.set_line_width(3); x.stroke()
@icon
def album(x): rr(x,12,18,72,60,12); x.stroke(); dot(x,33,38,6); line(x,(18,70),(42,50),(54,60),(66,46),(80,62))
@icon
def controllers(x):
    rr(x,16,14,26,68,13); x.stroke(); rr(x,54,14,26,68,13); x.stroke(); dot(x,29,34,5); dot(x,67,60,5); dot(x,67,32,3); dot(x,29,60,3)
@icon
def face(x): circ(x,48,48,34); dot(x,36,42,4.5); dot(x,60,42,4.5); x.arc(48,50,16,.35,pi-.35); x.stroke()
@icon
def sliders(x):
    for y,k in((26,62),(48,34),(70,56)): line(x,(14,y),(82,y)); dot(x,k,y,9)
@icon
def info(x): circ(x,48,48,34); dot(x,48,32,5); line(x,(48,46),(48,66))
@icon
def refresh(x): x.arc(48,48,30,-.2,1.55*pi); x.stroke(); line(x,(46,6),(60,18),(48,31))
@icon
def moon(x): x.arc(48,48,32,-.25*pi+.35,1.25*pi+.5); x.stroke(); x.new_path(); x.arc(66,30,26,.42*pi,1.13*pi); x.stroke()
@icon
def power(x): x.arc(48,52,30,-.3*pi,1.3*pi); x.stroke(); line(x,(48,14),(48,46))
@icon
def exit(x): line(x,(52,16),(20,16),(20,80),(52,80)); line(x,(42,48),(82,48)); line(x,(68,33),(83,48),(68,63))
@icon
def search(x): circ(x,42,42,26); line(x,(61,61),(82,82))
@icon
def pin(x): x.move_to(48,82); x.curve_to(8,52,14,18,34,18); x.curve_to(42,18,48,26,48,30); x.curve_to(48,26,54,18,62,18); x.curve_to(82,18,88,52,48,82); x.stroke()
@icon
def plane(x): line(x,(48,10),(48,84)); line(x,(12,56),(48,36),(84,56)); line(x,(34,84),(48,74),(62,84))
@icon
def cart(x): rr(x,20,12,56,72,10); x.stroke(); rr(x,32,26,32,26,4); x.stroke(); line(x,(36,70),(36,82)); line(x,(48,70),(48,82)); line(x,(60,70),(60,82))
@icon
def disc(x): circ(x,48,48,36); circ(x,48,48,10); x.arc(48,48,24,-1.2,-.3); x.stroke()
@icon
def handheld(x): rr(x,24,8,48,80,12); x.stroke(); rr(x,34,20,28,24,3); x.stroke(); dot(x,40,64,5); dot(x,57,60,4); dot(x,52,70,4)
@icon
def arcade(x): dot(x,48,22,13); line(x,(48,34),(48,60)); rr(x,14,60,68,22,8); x.stroke()
@icon
def sun(x):
    circ(x,48,48,15)
    for i in range(8): a=i*pi/4; line(x,(48+27*math.cos(a),48+27*math.sin(a)),(48+36*math.cos(a),48+36*math.sin(a)))
@icon
def speaker(x): x.move_to(14,38); [x.line_to(*p) for p in((30,38),(50,20),(50,76),(30,58),(14,58))]; x.close_path(); x.stroke(); x.arc(52,48,16,-.9,.9); x.stroke(); x.arc(52,48,30,-.9,.9); x.stroke()
@icon
def play(x): x.move_to(30,18); x.line_to(76,48); x.line_to(30,78); x.close_path(); x.fill_preserve(); x.stroke()
@icon
def bolt(x): x.move_to(54,8); [x.line_to(*p) for p in((22,54),(46,54),(40,88),(74,40),(50,40))]; x.close_path(); x.fill()
@icon
def folder(x): x.move_to(12,74); [x.line_to(*p) for p in((12,24),(38,24),(47,35),(84,35),(84,74))]; x.close_path(); x.stroke()
@icon
def trophy(x):
    x.move_to(30,14); x.line_to(66,14); x.line_to(66,34); x.curve_to(66,54,58,60,48,60); x.curve_to(38,60,30,54,30,34); x.close_path(); x.stroke()
    x.move_to(30,22); x.line_to(14,22); x.curve_to(14,40,22,44,32,45); x.stroke(); x.move_to(66,22); x.line_to(82,22); x.curve_to(82,40,74,44,64,45); x.stroke(); line(x,(48,60),(48,76)); line(x,(32,82),(64,82))
@icon
def transfer(x): line(x,(14,34),(80,34)); line(x,(64,18),(81,34),(64,50)); line(x,(82,64),(16,64)); line(x,(32,50),(15,64),(32,80))
@icon
def note(x): line(x,(34,72),(34,20),(76,14),(76,64)); dot(x,25,72,11); dot(x,67,64,11)
@icon
def download(x): line(x,(48,12),(48,58)); line(x,(28,40),(48,60),(68,40)); line(x,(16,66),(16,82),(80,82),(80,66))
# for Flipnote
@icon
def pen(x): line(x,(16,80),(22,60),(66,16),(80,30),(36,74),(16,80)); line(x,(56,26),(70,40))
@icon
def eraser(x): line(x,(34,78),(14,58),(56,16),(80,40),(42,78),(34,78),(82,78)); line(x,(34,38),(60,62))
@icon
def pattern(x):
    rr(x,14,14,68,68,12); x.stroke(); [dot(x,30+18*i,30+18*j,4.6) for i in range(3) for j in range(3) if (i+j)%2==0]
@icon
def bucket(x): line(x,(40,16),(72,48),(42,78),(12,48),(44,18)); line(x,(14,50),(70,50)); x.move_to(82,58); x.curve_to(74,70,74,80,82,80); x.curve_to(90,80,90,70,82,58); x.fill()
@icon
def line_(x): line(x,(20,76),(76,20)); dot(x,20,76,8); dot(x,76,20,8)
@icon
def select(x):
    for q in range(4):
        x.save(); x.translate(48,48); x.rotate(q*pi/2); line(x,(-34,-16),(-34,-34),(-16,-34)); line(x,(-6,-34),(6,-34)); x.restore()
@icon
def plus(x): line(x,(48,18),(48,78)); line(x,(18,48),(78,48))
@icon
def trash(x): line(x,(14,26),(82,26)); line(x,(36,26),(36,14),(60,14),(60,26)); line(x,(22,26),(28,82),(68,82),(74,26)); line(x,(40,42),(41,66)); line(x,(56,42),(55,66))
@icon
def copy(x): rr(x,30,30,50,52,10); x.stroke(); line(x,(18,64),(14,64),(14,14),(62,14),(62,18))
@icon
def paste(x): rr(x,18,20,60,64,10); x.stroke(); rr(x,34,10,28,20,6); x.stroke(); line(x,(34,50),(62,50)); line(x,(34,66),(54,66))
@icon
def pause(x): rr(x,24,16,16,64,6); x.fill(); rr(x,56,16,16,64,6); x.fill()
@icon
def onion(x): rr(x,12,30,50,50,10); x.stroke(); x.set_source_rgba(1,1,1,.55); line(x,(28,22),(28,20),(72,20),(72,64),(70,64)); x.set_source_rgba(1,1,1,.3); line(x,(42,11),(84,11),(84,52))
@icon
def left(x): line(x,(58,18),(28,48),(58,78))
@icon
def right(x): line(x,(38,18),(68,48),(38,78))
@icon
def paper(x): line(x,(56,12),(22,12),(22,84),(74,84),(74,30),(56,12),(56,30),(74,30))
@icon
def front(x): rr(x,34,12,50,50,9); x.set_source_rgba(1,1,1,.45); x.stroke(); x.set_source_rgba(1,1,1,1); rr(x,12,34,50,50,9); x.fill()
@icon
def back(x): rr(x,34,12,50,50,9); x.fill(); x.save(); x.set_operator(c.OPERATOR_CLEAR); rr(x,8,30,58,58,12); x.fill(); x.restore(); x.set_source_rgba(1,1,1,.6); rr(x,14,36,46,46,8); x.stroke()
@icon
def eye(x): x.move_to(8,48); x.curve_to(28,16,68,16,88,48); x.curve_to(68,80,28,80,8,48); x.close_path(); x.stroke(); dot(x,48,48,13)
@icon
def swap(x): line(x,(32,82),(32,16)); line(x,(15,34),(32,15),(49,34)); line(x,(66,14),(66,80)); line(x,(49,62),(66,81),(83,62))
@icon
def merge(x): line(x,(48,10),(48,48)); line(x,(32,34),(48,50),(64,34)); line(x,(12,52),(48,72),(84,52)); line(x,(12,68),(48,88),(84,68))
@icon
def loop(x): line(x,(62,12),(76,26),(62,40)); x.move_to(74,26); x.line_to(34,26); x.arc_negative(34,46,20,-pi/2,-pi); x.stroke(); line(x,(34,84),(20,70),(34,56)); x.move_to(22,70); x.line_to(62,70); x.arc_negative(62,50,20,pi/2,0); x.stroke()
@icon
def undo(x): line(x,(34,16),(14,36),(34,56)); x.move_to(16,36); x.line_to(56,36); x.arc(56,58,22,-pi/2,pi/2); x.line_to(34,80); x.stroke()
@icon
def redo(x): line(x,(62,16),(82,36),(62,56)); x.move_to(80,36); x.line_to(40,36); x.arc_negative(40,58,22,-pi/2,pi/2); x.line_to(62,80); x.stroke()
@icon
def key(x): circ(x,30,48,18); line(x,(48,48),(84,48),(84,62)); line(x,(68,48),(68,60))
for i in range(4):
    def w(x,i=i):
        for k,r in enumerate((0,18,34,50)):
            x.set_source_rgba(1,1,1,1 if k<=i else .28)
            if k==0: dot(x,48,76,6)
            else: x.arc(48,76,r,-.75*pi,-.25*pi); x.stroke()
    I['wifi%d'%i]=w
os.makedirs(O,exist_ok=True)
for n,f in I.items():
    s=c.ImageSurface(c.FORMAT_ARGB32,96,96); x=c.Context(s); x.set_source_rgb(1,1,1); x.set_line_width(7.5); x.set_line_cap(1); x.set_line_join(1); f(x); s.write_to_png(f'{O}/{n}.png')
s=c.ImageSurface(c.FORMAT_RGB24,1024,1024); x=c.Context(s); x.scale(4,4)  # app icon: a pearl Home with one tile selected
def slab(X,Y,W,H,R):
    x.new_sub_path(); x.arc(X+W-R,Y+R,R,-math.pi/2,0); x.arc(X+W-R,Y+H-R,R,0,math.pi/2); x.arc(X+R,Y+H-R,R,math.pi/2,math.pi); x.arc(X+R,Y+R,R,math.pi,1.5*math.pi); x.close_path()
def grad(X,Y,W,H,A,B):
    g=c.LinearGradient(X,Y+H,X+W,Y); g.add_color_stop_rgb(0,*[((A>>k)&255)/255 for k in (16,8,0)]); g.add_color_stop_rgb(1,*[((B>>k)&255)/255 for k in (16,8,0)]); x.set_source(g)
grad(0,0,256,256,0xE3EAF1,0xF7F4FC); x.paint()
def tile(X,Y,W,H,A,B,sel=False):
    for k in range(9): x.set_source_rgba(.35,.30,.52,.022); slab(X-k,Y+5-k,W+2*k,H+2*k,26+k); x.fill()
    if sel: grad(X-9,Y-9,W+18,H+18,0x55C8F2,0xC77CF0); slab(X-9,Y-9,W+18,H+18,33); x.fill()
    x.set_source_rgb(1,1,1); slab(X,Y,W,H,25); x.fill(); grad(X+6,Y+6,W-12,H-12,A,B); slab(X+6,Y+6,W-12,H-12,20); x.fill()
tile(38,38,82,180,0x55C8F2,0x8E8CF0,True); tile(142,38,76,80,0xFF9A8A,0xFF6E9C); tile(142,138,76,80,0x3CE08B,0x8FEFD8)
b=io.BytesIO(); s.write_to_png(b)
from PIL import Image
Image.open(b).convert('RGB').resize((256,256),Image.LANCZOS).save(f'{R}/icon.jpg',quality=92)

# ---- coloured dock icons and floating background shapes: gradient fill, white rim
def H(h): return tuple(int(h[i:i+2],16)/255 for i in (0,2,4))
def color(name,size,a,b,path,holes=None,rim=9):
    s=c.ImageSurface(c.FORMAT_ARGB32,size,size); x=c.Context(s); k=size/96; x.scale(k,k); x.set_line_join(1); x.set_line_cap(1)
    x.push_group(); path(x); x.set_source_rgb(1,1,1); x.set_line_width(rim*2); x.stroke_preserve(); x.fill(); x.pop_group_to_source(); x.paint()
    g=c.LinearGradient(0,96,96,0); g.add_color_stop_rgb(0,*H(a)); g.add_color_stop_rgb(1,*H(b)); path(x); x.set_source(g); x.fill()
    if holes: x.set_source_rgb(1,1,1); holes(x)
    s.write_to_png(f'{O}/{name}.png')
def poly(x,p,r=6):
    n=len(p)
    for i in range(n):
        a,b,d=p[i-1],p[i],p[(i+1)%n]; u=math.hypot(a[0]-b[0],a[1]-b[1]); v=math.hypot(d[0]-b[0],d[1]-b[1])
        s=(b[0]+(a[0]-b[0])*r/u,b[1]+(a[1]-b[1])*r/u); e=(b[0]+(d[0]-b[0])*r/v,b[1]+(d[1]-b[1])*r/v)
        (x.line_to if i else x.move_to)(*s); x.curve_to(*b,*b,*e)
    x.close_path()
def ngear(x):
    for i in range(16):
        a=(i-.5)*pi/8; r=37 if i%2 else 28
        for q in (a-.13,a+.13): (x.line_to if i or q>a else x.move_to)(48+r*math.cos(q),48+r*math.sin(q))
    x.close_path()
def box(x): poly(x,[(48,12),(82,30),(82,66),(48,84),(14,66),(14,30)],7)
def boxl(x): x.set_line_width(6); line(x,(22,34),(48,48),(74,34)); line(x,(48,48),(48,76))
color('d_home',144,'5F8BFF','B36BFF',lambda x:poly(x,[(48,12),(84,44),(76,50),(76,84),(20,84),(20,50),(12,44)],7),lambda x:(rr(x,39,54,18,30,8),x.fill()))
color('d_console',144,'FF5C6C','FF9A7B',lambda x:rr(x,10,26,76,44,15),lambda x:(rr(x,29,33,38,30,4),x.fill(),dot(x,20,42,4),dot(x,76,54,4)))
color('d_apps',144,'22B58E','8BE08A',box,boxl)
color('d_pad',144,'2F9BEA','5FD6EE',lambda x:rr(x,8,28,80,42,21),lambda x:(rr(x,20,46,20,6,3),x.fill(),rr(x,27,39,6,20,3),x.fill(),dot(x,62,55,5),dot(x,72,43,5)))
color('d_gear',144,'F08A24','FFC95C',ngear,lambda x:dot(x,48,48,12))
def ringp(x): x.arc(48,48,34,0,2*pi); x.new_sub_path(); x.arc_negative(48,48,15,2*pi,0)
def plus(x): poly(x,[(36,14),(60,14),(60,36),(82,36),(82,60),(60,60),(60,82),(36,82),(36,60),(14,60),(14,36),(36,36)],7)
def wave(x):
    x.move_to(12,56); x.curve_to(24,20,40,24,50,42); x.curve_to(58,56,66,52,74,34); x.line_to(86,42); x.curve_to(74,78,56,76,46,58); x.curve_to(38,44,32,46,24,66); x.close_path()
def star(x): poly(x,[(48+(36 if i%2==0 else 19)*math.sin(i*pi/5),50-(36 if i%2==0 else 19)*math.cos(i*pi/5)) for i in range(10)],5)
for i,(a,b,p) in enumerate((('8FD8FF','C9B4FF',ringp),('FFB3CF','FFD9A8',plus),('9BE7D2','A9D8FF',lambda x:poly(x,[(48,12),(86,80),(10,80)],14)),('C7A6FF','FFB6E1',wave),('FFD98A','FFB08F',star),('A8B8FF','8FE3F0',lambda x:rr(x,14,32,68,32,16)))): color(f'f{i}',192,a,b,p,None,7)
