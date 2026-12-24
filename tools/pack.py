# 訳文を build/text.bin にまとめる。 pack.py pseudo で動作確認用の疑似訳
import sys,os,re,json,struct,glob
sys.stdout.reconfigure(encoding='utf-8')
M=(1<<64)-1
def fnv(h,s,skip=False):
    for u in struct.unpack('<%dH'%(len(s.encode('utf-16le'))//2),s.encode('utf-16le')):
        if skip and u in(32,13,10,9,0xfeff):continue
        h=((h^(u&255))*0x100000001b3)&M; h=((h^(u>>8))*0x100000001b3)&M
    return h
def key(kind,name,occ,en):
    h=fnv(0xcbf29ce484222325,kind); h=fnv(h,'\x1f'); h=fnv(h,name); h=fnv(h,'\x1f'+chr(occ)+'\x1f'); return fnv(h,en,True)
def cues(lang,f):
    t=open(f'work/srt/{lang}/{f}.srt',encoding='utf-8-sig').read().replace('\r','').strip(); r=[]
    if not t: return r
    for b in re.split(r'\n\n+(?=\d+\n)',t):
        L=b.split('\n'); r.append((L[1],'\n'.join(L[2:]).strip()))
    return r
norm=lambda s:re.sub(r'[\s\ufeff]','',s)
def write(E,out='build/text.bin'):
    blob=[];pos=0;ent=[]
    for k,s in sorted(E.items()):
        b=s.encode('utf-16le'); ent.append(struct.pack('<QII',k,pos,len(b)//2)); blob.append(b); pos+=len(b)//2
    open(out,'wb').write(struct.pack('<I',len(ent))+b''.join(ent)+b''.join(blob)); print('entries',len(ent),'bytes',os.path.getsize(out))
if __name__=='__main__':
    E={}; loc=json.load(open('work/loc.json',encoding='utf-8'))
    if sys.argv[1:]==['pseudo']:
        R={h:v for v,h in json.load(open('work/hash.json')).items()} if os.path.exists('work/hash.json') else {}
        for k,e in zip(loc['keys'],loc['langs'][0]['values']):
            if e:E[key('U',k,0,e)]='訳「'+e+'」'
        for l in('en',):
            for f in os.listdir('work/srt/'+l):
                seen={}
                for _,t in cues(l,f[:-4]):
                    n=norm(t); o=seen.get(n,0); seen[n]=o+1
                    if o==0 and f[:-4] in R: E[key('S',R[f[:-4]].lower(),o,t)]='字幕、日本語'+t
    else:
        U=json.load(open('work/units.json',encoding='utf-8')); T={}
        for f in sorted(glob.glob('work/out/*.txt'))+['text/fixes.txt']:
            if os.path.exists(f):
                for l in open(f,encoding='utf-8-sig'):
                    a,s,b=l.rstrip('\r\n').partition('|')
                    if s and a in U: T[a]=b.strip(' ')
        ui=dict(l.rstrip('\n').split('|',1) for l in open('text/ui.txt',encoding='utf-8'))
        ui.update({k:v for k,v in T.items() if k.startswith('choice')}); miss=0
        for L in loc['langs'][:1]:
            for k,e in zip(loc['keys'],L['values']):
                if not e: continue
                v=ui.get(k)
                if v is None: miss+=1; continue
                E[key('U',k,0,e)]=v.replace('\\n','\n')
        for i,u in U.items():
            if u['k']!='S': continue
            if i not in T: miss+=1; continue
            v='\n'.join(x.strip(' ') for x in T[i].split('⏎'))
            E[key('S',u['v'].lower(),u['o'],u['en'])]=v
        for e,v in {'Get the prequel':'前作を\n見る','Loading...':'ロード中…','Loading':'ロード中'}.items(): E[key('T','',0,e)]=v
        print('未訳',miss)
    write(E)
