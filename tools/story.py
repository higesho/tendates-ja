# WIST の Document を読み、work/story.json（章→場面→選択肢）を作る
import struct,glob,json,hashlib,os,sys
sys.stdout.reconfigure(encoding='utf-8')
b=open(glob.glob('work/mb/resources.assets/Document*')[0],'rb').read(); p=28
def I():
    global p; v=struct.unpack_from('<i',b,p)[0]; p+=4; return v
def D():
    global p; v=struct.unpack_from('<d',b,p)[0]; p+=8; return v
def S():
    global p; n=I(); assert 0<=n<20000,(hex(p),n); s=b[p:p+n].decode('utf-8'); p+=(n+3)//4*4; return s
def A(f): return [f() for _ in range(I())]
def action(): return dict(var=S(),ba=I(),na=I(),sa=I(),bv=I(),nv=D(),sv=S(),ov=S())
def event(): return dict(ev=S(),t=D(),ty=I(),bv=I(),nv=D(),sv=S(),var=S())
def param(): return dict(name=S(),ty=I(),bv=I(),nv=D(),sv=S(),var=S())
def cond(): return dict(var=S(),bo=I(),no=I(),so=I(),bv=I(),nv=D(),sv=S(),ov=S())
def node(): return dict(id=S(),type=I(),title=S(),desc=S(),body=S(),default=S(),links=A(S),actions=A(action),events=A(event),rnd=I(),video=S(),vloop=I(),cst=D(),cdo=I(),cd=D(),params=A(param),next=S())
def link(): return dict(id=S(),text=S(),target=S(),conds=A(cond),mode=I(),loc=I(),w=I())
def chapter():
    c=dict(id=S(),title=S(),desc=S(),start=S()); c['nodes']=A(node); c['links']=A(link); return c
def var(): return dict(id=S(),name=S(),ty=I(),b=I(),n=D(),s=S(),per=I())
S(); start=S(); order=A(S); A(S); ch=A(chapter); vs=A(var)
print('rest',len(b)-p,len(ch),len(vs))
V={v['id']:v['name'] for v in vs}
json.dump(dict(start=start,order=order,chapters=ch,vars=vs),open('work/story.json','w',encoding='utf-8'),ensure_ascii=False)
srt={f[:-4] for f in os.listdir('work/srt/en')}; vids={f[:-4] for f in os.listdir('../Videos')}
used={}
for c in sorted(ch,key=lambda c:order.index(c['id'])):
    vn=[n for n in c['nodes'] if n['video']]
    print(c['title'],'|',c['desc'][:60],'| nodes',len(c['nodes']),'video',len(vn),'links',len(c['links']))
    for n in vn: used.setdefault(n['video'],[]).append((c['title'],n['title']))
H={}
for v in used:
    for f in (lambda s:s,str.lower,lambda s:os.path.splitext(s)[0],lambda s:os.path.splitext(s)[0].lower()):
        h=hashlib.md5(f(v).encode()).hexdigest()
        if h in vids: H[v]=h;break
print(len(used),'hashed',len(H),'missing',[v for v in used if v not in H][:20])
print('unused vids',len(vids-set(H.values())),sorted(vids-set(H.values()))[:40])
print('nosrt used:',[(v,used[v]) for v in H if H[v] not in srt])
json.dump(H,open('work/hash.json','w'))
 #print([ (n['title'],n['video']) for n in ch[3]['nodes']][:15])
