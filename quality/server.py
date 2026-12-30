"""Stand-in for the online services, so tests never touch the real ones. Usage: server.py <log folder>"""
import http.server,json,sys,urllib.parse as U,glob,hashlib,os
ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); D=ROOT+'/demo_sd'; LOG=sys.argv[1]; pics=sorted(glob.glob(D+'/roms/*/media/covers/*.jpg'))+sorted(glob.glob(D+'/demo_titles/0*.jpg')); wide=sorted(glob.glob(D+'/config/switchu/pictures/*.jpg'))
from PIL import Image,ImageDraw,ImageFont; import io
def logo(t):
    im=Image.new('RGBA',(600,200),(0,0,0,0)); d=ImageDraw.Draw(im); d.text((20,50),t,font=ImageFont.truetype(ROOT+'/romfs/fonts/bold.ttf',84),fill=(255,170,60,255),stroke_width=7,stroke_fill=(60,30,70,255)); b=io.BytesIO(); im.save(b,'PNG'); return b.getvalue()
G=[(i+1,t,c,s,n,g) for i,(t,c,s,n,g) in enumerate([('Moss Knight',3,'SNES/Super Famicom',42,17),('Turbo Heron',1,'Mega Drive',30,30),('Lumen Trail',5,'Game Boy Advance',25,3),('Cave Lamp',7,'NES/Famicom',12,0),('Static Island',12,'PlayStation',64,40)])]
class H(http.server.BaseHTTPRequestHandler):
    def log_message(s,*a): open(LOG+'/log','a').write(s.path[:160]+'\n')
    def out(s,b,ct='application/json',c=200): s.send_response(c); s.send_header('Content-Type',ct); s.send_header('Content-Length',str(len(b))); s.end_headers(); s.wfile.write(b)
    def auth(s): return s.headers.get('X-API-Key')=='iikey'
    def do_POST(s):
        n=int(s.headers['Content-Length']); q=json.loads(s.rfile.read(n)); open(LOG+'/posts','a').write(s.path+' '+json.dumps(q)[:1500]+'\n'); base='http://127.0.0.1:8099'
        if not s.auth(): return s.out(b'{"status":401}',c=401)
        if not getattr(H,'hit',0): H.hit=1; return s.out(b'{"status":429}',c=429)
        assert len(q['lookups'])<=25; R=[]
        for i,l in enumerate(q['lookups']):
            assert set(l)<={'title','parent_id','console_id','platform_id','identity','artwork','slots','preferred_console','preferred_artwork_console'},l
            plat='platforms' in s.path; t=l.get('title','')
            if 'Bubble' in t: R.append({'match':{'status':'needs_choice','parent':None},'artwork':{}}); continue
            if 'Tin' in t: R.append({'match':{'status':'not_found','parent':None},'artwork':{}}); continue
            m={'icon':'img/icon/%d'%i,'boxart':'img/grids/%d'%i,'background':'img/heroes/%d'%i,'logo':'img/logos/0','soundbite':'snd/1','platform_hero':'img/heroes/%d'%i,'platform_logo':'img/logos/0','platform_icon':'img/icon/1'}
            R.append({'match':{'status':'matched',('platform' if plat else 'parent'):{'id':100+i,'name':t}},'artwork_status':'available','artwork':{k:[{'id':1,'type':k,'url':base+'/'+m[k],'revision':'r'}] for k in l['slots']}})
        s.out(json.dumps({'results':R}).encode())
    def do_GET(s):
        u=U.urlparse(s.path); q=U.parse_qs(u.query); p=U.unquote(u.path); base='http://127.0.0.1:8099'
        if p.startswith('/sg'):
            if s.headers.get('Authorization')!='Bearer testkey': return s.out(b'{"success":false}',c=401)
            if 'autocomplete' in p: return s.out(json.dumps({'success':True,'data':[] if 'Bubble' in p else [{'id':7,'name':'x'}]}).encode())
            k=p.split('/')[2]; n={'grids':9,'heroes':4,'logos':2}[k]; return s.out(json.dumps({'success':True,'data':[{'url':f'{base}/img/{k}/{i}','thumb':f'{base}/img/{k}/{i}'} for i in range(n)]}).encode())
        if p.startswith('/my'): k=p.split('/')[-1]; return s.out(open(wide[0] if 'hero' in k else pics[hash(k)%len(pics)],'rb').read(),'image/jpeg')
        if p.startswith('/nl/nx/'):  # sharp pictures: a detailed test chart, so blur can be measured
            open(LOG+'/nl','a').write(p+'\n'); i=p.split('/')[3]; big='banner' in p; im=Image.new('RGB',(1280,720) if big else (1024,1024),(40+int(i[8:12],16)*7%150,90,140)); d=ImageDraw.Draw(im)
            if i.endswith('E000'): return s.out(b'{"error":"not found"}',c=404)
            for x in range(0,im.width,16): d.rectangle([x,im.height//3,x+7,im.height*2//3],fill=(245,235,210))
            d.ellipse([im.width/2-150,60,im.width/2+150,300],fill=(250,190,90)); d.text((60,im.height-190),'WIDE' if big else 'COVER',font=ImageFont.truetype(ROOT+'/romfs/fonts/bold.ttf',130),fill='white'); b=io.BytesIO(); im.save(b,'JPEG',quality=92); return s.out(b.getvalue(),'image/jpeg')
        if p.startswith('/gh/repos/'):  # GitHub's newest release of a project
            j=LOG+'/gh/'+p.split('/')[4]+'.json'; return s.out(open(j,'rb').read()) if os.path.exists(j) else s.out(b'{}',c=404)
        if p.startswith('/ch/'): j=LOG+'/ch/'+os.path.basename(p); return s.out(open(j,'rb').read()) if os.path.exists(j) else s.out(b'404',c=404)
        if p.startswith('/gh/file/'): return s.out(open(LOG+'/gh/'+os.path.basename(p),'rb').read(),'application/octet-stream')
        if p.startswith('/pack'): return s.out(open(LOG+'/pack.zip','rb').read(),'application/zip')
        if p.startswith('/snd'): return s.out(open(LOG+'/a.wav','rb').read(),'audio/wav')
        if p.startswith('/img') and s.headers.get('X-API-Key'): open(LOG+'/LEAK','a').write(p+'\n')
        if p.startswith('/img/icon'): b=io.BytesIO(); Image.open(pics[int(p.split('/')[-1])%len(pics)]).convert('RGB').resize((512,512)).save(b,'WEBP'); return s.out(b.getvalue(),'image/webp')
        if p.startswith('/ii'):
            if not s.auth(): return s.out(b'{"status":401}',c=401)
            open(LOG+'/posts','a').write(s.path+'\n')
            if p.endswith('/me/access'): return s.out(b'{"tier":1}')
            if '/search/parents' in p: return s.out(json.dumps({'results':[{'parent_id':200+k,'name':n,'primary_platform':'Demo','initial_release_year':1990+k} for k,n in enumerate(['Game One','Game Two'])]}).encode())
            if '/resolve/platforms' in p: return s.out(json.dumps({'match':{'status':'matched','platform':{'id':5}}}).encode())
            if '/resolve' in p: return s.out(json.dumps({'match':{'status':'needs_choice','parent':None},'candidates':[{'id':301,'name':'Bubble Post','year':1991,'primary_platform':'NES','reason':'fuzzy'},{'id':302,'name':'Bubble Post 2','year':None,'primary_platform':'SNES','reason':'fuzzy'}]} if 'Bubble' in q['title'][0] else {'match':{'status':'matched','parent':{'id':42,'name':'x'}}}).encode())
            if 'gallery' in p: t=q['asset_type'][0]; return s.out(json.dumps({'items':[{'id':k,'url':base+('/snd/%d'%k if t=='soundbite' else '/img/%s/%d'%({'icon':'icon','boxart':'grids','hero':'heroes','banner':'heroes','logo':'logos'}.get(t,'heroes'),k)),'thumbnail_url':None,'display_name':'Theme %d'%k if t=='soundbite' else None,'duration_ms':4200} for k in range(6)],'page':{'has_more':False}}).encode())
        if p.startswith('/img/logos'): return s.out(logo('Demo logo'),'image/png')
        if p.startswith('/img'): i=int(p.split('/')[-1].split('.')[0]); return s.out(open((wide if 'heroes' in p else pics)[i%(len(wide) if 'heroes' in p else len(pics))],'rb').read(),'image/jpeg')
        if p.startswith('/th') and p.endswith('/Named_Boxarts/'):  # libretro's folder list
            open(LOG+'/lists','a').write(p+'\n'); n=['Hop Mason (USA).png','Moss Knight (Japan).png','Moss - Knight, The (USA, Europe) (Rev 1).png','Moss Knight 2 (USA).png','Pokemon - Yellow Version - Special Pikachu Edition (USA, Europe) (CGB+SGB Enhanced).png']+['Other Game %d (USA).png'%i for i in range(1500)]
            return s.out(('<pre>'+''.join('<a href="%s">x</a>\r\n'%U.quote(x) for x in n)+'</pre>').encode(),'text/html')
        if p.startswith('/th') and any(x in p for x in ('Moss - Knight','Moss Knight','Special Pikachu')): open(LOG+'/th','a').write(p+'\n'); return s.out(open(pics[2 if '2 (USA)' in p else 1],'rb').read(),'image/jpeg')
        if p.startswith('/hb'):
            if p.endswith('repo.json'): return s.out(json.dumps({'packages':[{'name':'tidemeter','title':'Tide Meter','binary':'/switch/tide.nro'},{'name':'hbmenu','title':'Homebrew Menu','binary':'/hbmenu.nro'}]}).encode())
            return s.out(logo('APP'),'image/png')
        if p.startswith('/wiki'):
            t=q['gsrsearch'][0].replace(' video game',''); return s.out(json.dumps({'query':{'pages':{'1':{'title':t,'index':1,'description':'2011 video game','thumbnail':{'source':base+'/img/grids/1','width':400},'original':{'source':base+'/img/grids/1.png','width':400}},'2':{'title':'Something else','index':2,'thumbnail':{'source':base+'/img/grids/2'},'original':{'source':base+'/img/grids/2.png','width':400}}}}}).encode())
        if p.startswith('/th'): return s.out(open(pics[3],'rb').read(),'image/jpeg') if 'Hop Mason' in p else s.out(b'no',c=404)
        if p.startswith('/ra'):
            if q.get('y')!=['rakey']: return s.out(b'{"message":"Unauthenticated."}',c=401)
            if 'CompletionProgress' in p: return s.out(json.dumps({'Count':5,'Total':5,'Results':[{'GameID':i,'Title':t,'ImageIcon':f'/Images/{i}.png','ConsoleID':c,'ConsoleName':n,'MaxPossible':m,'NumAwarded':g,'MostRecentAwardedDate':f'2026-12-{20-i:02d}T02:52:34+00:00' if g else None} for i,t,c,n,m,g in G]}).encode())
            if 'GameList' in p: h=hashlib.md5(b'demo').hexdigest(); return s.out(json.dumps([{'Title':t,'ID':i,'ConsoleID':c,'Hashes':[]} for i,t,c,*_ in G if str(c)==q['i'][0]]+([{'Title':'Other','ID':99,'Hashes':[h]}] if q['i'][0]=='6' else [])).encode())
            i,t,c,n,m,g=G[int(q['g'][0])-1]; return s.out(json.dumps({'ID':i,'Title':t,'ConsoleName':n,'ImageIcon':f'/Images/{i}.png','NumAchievements':m,'NumAwardedToUser':g,'Achievements':{str(k):{'Title':['First Steps','Caf\u00e9 "Regular"','Night Owl','No Damage'][k%4],'Description':'Finish the first area without using an item.','Points':5+k%3*5,'BadgeName':str(k),'DisplayOrder':k,**({'DateEarned':'2026-12-01 10:00:00'} if k<g else {})} for k in range(m)}}).encode())
        if p.startswith('/rm'): return s.out(open(pics[abs(hash(p))%len(pics)],'rb').read(),'image/jpeg')
        s.out(b'',c=404)
http.server.ThreadingHTTPServer(('127.0.0.1',8099),H).serve_forever()
