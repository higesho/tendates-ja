# 翻訳用の束を作る: work/chunk/NNN.txt（訳す人が読む）と work/units.json（ID → 鍵）
import json,os,re,sys
sys.path.insert(0,'tools'); from pack import cues,norm
sys.stdout.reconfigure(encoding='utf-8')
d=json.load(open('work/story.json',encoding='utf-8')); H=json.load(open('work/hash.json')); loc=json.load(open('work/loc.json',encoding='utf-8'))
en=dict(zip(loc['keys'],loc['langs'][0]['values']))
def sec(t):
    a,b=[ (int(x[:2])*3600+int(x[3:5])*60+float(x[6:].replace(',','.'))) for x in t.split(' --> ')]; return b-a
os.makedirs('work/chunk',exist_ok=True)
for f in os.listdir('work/chunk'): os.remove('work/chunk/'+f)
U={}; order=d['order']; done=set(); chdone=set(); scenes=[]; nid=0
for c in sorted(d['chapters'],key=lambda c:order.index(c['id'])):
    N={n['id']:n for n in c['nodes']}; L={l['id']:l for l in c['links']}
    def first(t,dep=0):
        n=N.get(t)
        if not n or dep>4: return ''
        v=n['video'].replace('.mp4','')
        if v and H.get(v) and os.path.exists(f'work/srt/en/{H[v]}.srt'): return ' / '.join(x[1].replace('\n',' ') for x in cues('en',H[v])[:3])
        return first(n['default'],dep+1) or (first(L[n['links'][0]]['target'],dep+1) if n['links'] else '')
    # 前の場面から選ばれた選択肢
    came={}
    for n in c['nodes']:
        for l in n['links']:
            if L[l]['text']: came.setdefault(L[l]['target'],set()).add(L[l]['text'])
    for n in c['nodes']:
        v=n['video'].replace('.mp4',''); h=H.get(v); out=[]; cnt=0
        has=h and h not in done and os.path.exists(f'work/srt/en/{h}.srt')
        ch=[L[l] for l in n['links'] if L[l]['text'] and f"choice{L[l]['loc']}" in en and L[l]['loc'] not in chdone]
        if not has and not ch: continue
        out.append(f"### {c['title']} | {n['title']}"+(f" | 直前にプレイヤーが選んだ選択肢: {' / '.join(sorted(came[n['id']]))}" if n['id'] in came else ''))
        if n['body'].strip(): out.append('[あらすじ 話者の手がかり・訳さない]\n'+re.sub(r'\n\s*\n+','\n',n['body'].strip())[:6000])
        if has:
            done.add(h); out.append('[CUES] ID|秒|上限字数|英文')
            ec=cues('en',h); hc=[]; es={norm(t) for _,t in ec}
            seq=[(t,x,'') for t,x in ec]+[(t,x,' (音の説明つき版)') for t,x in hc if norm(x) not in es]
            seq.sort(key=lambda a:(a[0],a[2])); seen={}
            for t,x,tag in seq:
                k=norm(x); o=seen.get(k,0); seen[k]=o+1; nid+=1; i=f's{nid:05d}'
                s=sec(t); lim=max(6,min(44,round(s*8)))
                U[i]=dict(k='S',f=h,v=v,o=o,en=x,sec=round(s,2),lim=lim,hh=bool(tag),ch=c['title'],sc=n['title']); cnt+=1
                out.append(f"{i}|{s:.1f}|{lim}|{x.replace(chr(10),' ⏎ ')}{tag}")
        if ch:
            out.append('[CHOICES] ID|英文|選ぶと続く台詞')
            for l in ch:
                chdone.add(l['loc']); k=f"choice{l['loc']}"; U[k]=dict(k='U',en=en[k],ch=c['title'],sc=n['title']); cnt+=1
                out.append(f"{k}|{en[k]}|{first(l['target'])[:160]}")
        scenes.append((c['title'],cnt,'\n'.join(out)))
ck=[]; cur=[];tot=0;ct=None
for t,n,s in scenes:
    if cur and (tot+n>170 or (t!=ct and tot>60)): ck.append((ct,tot,cur)); cur=[];tot=0
    cur.append(s); tot+=n; ct=t
ck.append((ct,tot,cur))
for i,(t,n,s) in enumerate(ck): open(f'work/chunk/{i:03d}.txt','w',encoding='utf-8').write('\n\n'.join(s))
json.dump(U,open('work/units.json','w',encoding='utf-8'),ensure_ascii=False,indent=0)
print('units',len(U),'chunks',len(ck),'chars',[sum(map(len,s)) for _,_,s in ck][:12],'max',max(sum(map(len,s)) for _,_,s in ck))
print('未参照の選択肢',[k+':'+en[k] for k in en if k.startswith('choice') and k not in U])
sub={u['f'] for u in U.values() if u['k']=='S'}; print('字幕',len(sub),'/862')
