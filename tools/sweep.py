# 画面の種類ごとに場面を開き、選択肢を出して撮影し、枠からはみ出す文字を挙げる。 sweep.py ui | sweep.py choice N M
import sys,json,os,re,time
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from run import cmd,J
from PIL import Image
os.chdir(J); s=json.load(open('work/story.json',encoding='utf-8')); T=dict(l.rstrip('\n').split('\t') for l in open('work/fit.txt',encoding='utf-8'))
sc=[]; seen=set(); last=None; cur=None; UI=dict(l.rstrip('\n').split('|',1) for l in open('text/ui.txt',encoding='utf-8'))
for c in s['chapters']:
    L={l['id']:l for l in c['links']}
    for n in c['nodes']:
        ch=[T.get('choice%d'%L[x]['loc'],'') for x in n['links'] if x in L]
        sc.append((c,n,ch,{p['name']:p['sv'] for p in n['params']}))
if sys.argv[1]=='ui':
    pick=[]
    for t in sc:
        k=(t[3].get('UI'),t[3].get('HeadingText')); 
        if t[3].get('UI') and k not in seen: seen.add(k); pick.append(t)
else: pick=sorted([t for t in sc if len(t[2])>1 and not t[3].get('UI')],key=lambda t:-max(map(len,t[2])))
a,b=(int(sys.argv[2]),int(sys.argv[3])) if len(sys.argv)>3 else (0,99)
for j,(c,n,ch,p) in enumerate(pick[a:b],a):
    if cur!=c['id']: cmd(['do WalesInteractive.Game.GameLogic LoadChapter '+c['id']],20); cur=c['id']; time.sleep(1.5)
    cmd(['do WalesInteractive.Game.GameLogic LoadScene '+n['id']],20)
    want=UI.get(p.get('HeadingText') or '','').split('\\n')[0][:14] or (ch[0] if ch and sys.argv[1]!='ui' else '')
    time.sleep(.6); t0=time.time(); old=None
    while time.time()-t0<7:   # 目当ての文（なければ字幕以外の文字の変化）が出て落ち着くまで待つ
        q=[] if sys.argv[1]=='ui' else ['do WalesInteractive.Game.GameLogic ShowChoiceButtons']
        x=[l.split('\t')[-1] for l in cmd(q+['texts'],20).splitlines() if l.startswith('V ') and not l.startswith('V SubtitleText')]
        if (any(want in y for y in x) if want else x and x==old and x!=last): time.sleep(.7); break
        old=x; time.sleep(.4)
    else: print('  目当ての文が出ない:',want)
    last=x
    r=cmd(['texts','shot '+os.path.join(J,'work','sw.bmp').replace(chr(92),'/')],20); time.sleep(.25)
    f=f'capture/sw_{sys.argv[1]}_{j:02d}.png'
    try: Image.open('work/sw.bmp').convert('RGB').save(f)
    except Exception as e: print('撮影失敗',e)
    bad=[]; en=[]
    for l in r.splitlines():
        m=re.match(r'V (.*?)\tbox (-?\d+)x(-?\d+) draw (-?\d+)x(-?\d+) size (\d+) auto(\d)\t(.*)',l)
        if not m: continue
        w,h,x,y=map(int,m.groups()[1:5]); t=m[8]
        if (x>w+6 and w>0) or (y>h+12 and h>0): bad.append(f'{m[1]} {w}x{h}<{x}x{y} {t[:40]}')
        if re.search('[A-Za-z]{3,}',t) and not re.search('[ぁ-んァ-ヶ一-龥]',t): en.append(m[1]+':'+t[:50])
    print(j,p.get('UI') or '',p.get('HeadingText') or '',n['title'],ch[:5],'| はみ出し',bad,'| 英字',en,flush=True)
