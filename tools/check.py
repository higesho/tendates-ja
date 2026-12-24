# 訳の検査: python tools/check.py 000 001 ..   問題があれば ID つきで出す
import sys,os,re,json,unicodedata
sys.stdout.reconfigure(encoding='utf-8'); os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'))
U=json.load(open('work/units.json',encoding='utf-8')); bad=0
W=lambda s:sum(1 if unicodedata.east_asian_width(c) in'WFA' else .5 for c in s)
OK=re.compile(r'@\w+|NFT|MDMA|IQ|BO|SM|Tinder|Bumble|Netflix|NHS|OK|DVD|BGM|TikTok|Instagram|DJ|TV|PC|AI|SNS|DM|CD|VIP|Wi-?Fi|DIY|PE|GP|A&E|BBC|FBI|ID|UK|FIFA|Zoom|A4|IT|CM|MC|QR|YouTube|[A-Z]\b')
FX=sys.argv[2] if sys.argv[1:2]==['--fix'] else None   # --fix ファイル: 直しのファイルだけを調べる
for n in ([FX] if FX else sys.argv[1:]):
    ids=[l.split('|')[0].strip('\ufeff') for l in open(FX,encoding='utf-8') if l.strip() and l.split('|')[0].strip('\ufeff') in U] if FX else re.findall(r'^((?:s\d{5}|choice\d+))\|',open(f'work/chunk/{n}.txt',encoding='utf-8').read(),re.M); T={}
    p=FX or f'work/out/{n}.txt'
    if not os.path.exists(p): print(n,'出力がない'); bad+=1; continue
    for l in open(p,encoding='utf-8-sig'):
        l=l.rstrip('\n').rstrip('\r')
        if not l.strip(): continue
        a,_,b=l.partition('|')
        if a not in U or not _: print(n,'形が違う行:',l[:60]); bad+=1; continue
        T[a]=b.strip(' ')
    E=[]
    for i in ids:
        u=U[i]; t=T.get(i)
        if t is None or not t: E.append((i,'訳がない')); continue
        L=[x.strip(' ') for x in t.split('⏎')]; tot=sum(map(W,L))
        if u['k']=='S':
            if len(L)>2: E.append((i,'3 行以上'))
            if max(map(W,L))>22: E.append((i,f'1 行が長い({max(map(W,L)):.0f}字→20字まで)'))
            if tot>max(u['lim']*1.3,9): E.append((i,f'長い({tot:.0f}字/上限{u["lim"]})'))
            two=len(re.findall(r'(?:^|\n)\s*-',u['en']))
            if two>=2 and not (len(L)==2 and all(x.startswith('- ') for x in L)): E.append((i,'二人の会話は「- A⏎- B」'))
            if two<2 and any(x.startswith('- ') for x in L): E.append((i,'一人の台詞に「- 」'))
            if re.search('[。、]',t): E.append((i,'句読点は使わない'))
        else:
            if len(L)>1 or W(t)>16: E.append((i,f'選択肢が長い({W(t):.0f}字→12字まで)'))
        r=OK.sub('',t)
        if re.search(r'[A-Za-z]{2,}',r): E.append((i,'英語が残っている'))
        if not re.search(r'[ぁ-んァ-ヶ一-龥0-9！？…]',t): E.append((i,'日本語でない'))
        try:t.replace('⏎','').replace('♪','').replace('〜','～').encode('cp932')
        except UnicodeEncodeError as e: E.append((i,'日本語にない字 '+t[e.start:e.end]))
        if re.search('僕',t) and not re.search('Jake|Lucas|Derek',u.get('ch','')): E.append((i,'一人称「僕」は使わない（ジェイク・ルーカス・デレク以外）'))
    x=set(T)-set(ids)
    if x: E.append(('',f'この束にない ID {sorted(x)[:5]}'))
    for i,m in E: print(n,i,m,'|',U[i]['en'].replace('\n',' ⏎ ')[:70] if i in U else '','|',T.get(i,''))
    print(n,'件数',len(ids),'問題',len(E)); bad+=len(E)
print('合計の問題',bad)
