# レビューの直し（work/fix/r*.txt → 00me.txt → text/my.txt）を重ね、同じやり取りの繰り返しの訳をそろえて text/fixes.txt を作る
import os,glob,json,re,collections
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'))
U=json.load(open('work/units.json',encoding='utf-8'))
def rd(ps):
    T={}
    for p in ps:
        if os.path.exists(p):
            for l in open(p,encoding='utf-8-sig'):
                a,_,b=l.rstrip('\r\n').partition('|')
                if _ and b.strip() and a in U: T[a]=b
    return T
def tidy(t):
    t=re.sub(r'[ 　]*⏎[ 　]*',lambda m:'⏎',t.strip(' 　')); t=re.sub('^⏎+|⏎+$','',t); t=re.sub(r'(?<=[ぁ-んァ-ヶー一-龥？！…」A-Za-z0-9]) (?=[ぁ-んァ-ヶ一-龥「A-Z0-9])',lambda m:'\u3000' if re.search('[^\\x00-\\x7f]',t[max(0,m.start()-1):m.end()+1]) else ' ',t); return t.replace('『','「').replace('』','」')
B=rd(sorted(glob.glob('work/out/*.txt'))); F=rd(sorted(glob.glob('work/fix/r*.txt'))+sorted(glob.glob('work/fix/q*.txt'))); M=rd(['work/fix/00me.txt','text/my.txt'])
T={**B,**F,**M}; T={k:tidy(v) for k,v in T.items()}
n=lambda s:re.sub(r'[^a-z0-9]+',' ',s.lower()).strip()
S=collections.defaultdict(list)
for i,u in U.items():
    if u['k']=='S' and not u.get('hh'): S[u['v']].append((u['o'],i))
ctx={}
for v,l in S.items():
    l=[i for _,i in sorted(l)] if False else [i for _,i in l]
    for j,i in enumerate(l): ctx[i]=(n(U[l[j-1]]['en']) if j else '^',n(U[l[j+1]]['en']) if j+1<len(l) else '$')
ch=0; rep=[]
def unify(key,why):
    global ch
    g=collections.defaultdict(list)
    for i in ctx:
        k=key(i)
        if k: g[k].append(i)
    for k,l in g.items():
        c=collections.Counter(T[i] for i in l)
        if len(c)<2: continue
        for pool in (M,F,B):
            p=[T[i] for i in l if i in pool]
            if p: best=collections.Counter(p).most_common(1)[0][0]; break
        for i in l:
            if T[i]!=best and i not in M: rep.append(f'{why}|{i}|{U[i]["en"]!r}|{T[i]} -> {best}'); T[i]=best; ch+=1
unify(lambda i:(n(U[i]['en']),)+ctx[i] if ctx[i]!=('^','$') else None,'前後')
unify(lambda i:(n(U[i]['en']),ctx[i][0]) if len(n(U[i]['en']).split())>=3 and ctx[i][0]!='^' else None,'前')
unify(lambda i:(n(U[i]['en']),ctx[i][1]) if len(n(U[i]['en']).split())>=3 and ctx[i][1]!='$' else None,'後')
open('work/unify.txt','w',encoding='utf-8').write('\n'.join(rep))
# 音の説明つき版（hh）は、同じ動画の同じ英文があればその訳に合わせる
by={}
for i in ctx: by.setdefault((U[i]['v'],n(U[i]['en'])),T[i])
hh=0
for i,u in U.items():
    if u.get('hh') and i not in M:
        t=by.get((u['v'],n(u['en'])))
        if t and T.get(i)!=t: T[i]=t; hh+=1
r=[f'{i}|{T[i]}\n' for i in U if i in T and T[i]!=B.get(i)]
open('text/fixes.txt','w',encoding='utf-8',newline='\n').writelines(r)
L=[i for i in ctx if len(n(U[i]['en']).split())>=5]; g=collections.defaultdict(lambda:collections.defaultdict(list))
for i in L: g[n(U[i]['en'])][T[i]].append(i)
o=[f'{U[next(iter(d.values()))[0]]["en"]!r}\n'+''.join(f'   {t}  {len(x)} {x[:3]}\n' for t,x in d.items()) for d in g.values() if len(d)>1]
open('work/varied.txt','w',encoding='utf-8').writelines(o)
print('直し',len(r),'レビュー',len(F),'そろえた',ch,'hh',hh,'文脈違いで訳が割れている長い文',len(o))
