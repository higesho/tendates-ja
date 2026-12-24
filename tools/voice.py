# 章に居ない人の一人称・呼び方を挙げる
import json,glob,os,re
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')); U=json.load(open('work/units.json',encoding='utf-8')); T={}
for f in sorted(glob.glob('work/out/*.txt'))+['text/fixes.txt']:
    for l in open(f,encoding='utf-8-sig'):
        a,s,b=l.rstrip('\r\n').partition('|')
        if s:T[a]=b
for i,u in U.items():
    t=T.get(i,''); c=u['ch']; k=c.split(' - ')[0]; bad=[]
    if k in('Jake','Lucas') and '俺' in t: bad.append('俺')
    if k not in('Jake','Lucas','Derek') and '僕' in t: bad.append('僕')
    if k in('Kathleen','Azalea','Toni','Brandy') and re.search('かしら|ですわ',t): bad.append('かしら')
    if k=='Derek' and re.search('私|あなた|かしら|のよ$|だわ',t) and '私は' not in t[:0]: bad.append('私')
    if re.search('お前|貴方|あたし|てめえ',t): bad.append('呼び方')
    if re.search('ミシャ|アザレア|トニ(?!ー|ック)|ヘーゼル|キャサリン|メガン|ミーガン|ブランディー|デレック|タイラー',t): bad.append('名前')
    if bad: print(i,c[:16],u['v'],bad,u['en'].replace('\n',' ')[:60],'|',t)
