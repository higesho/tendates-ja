# 対訳レビュー用: work/chunk と work/out を並べて work/rev/NNN.txt に書く
import re,os,glob
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')); os.makedirs('work/rev',exist_ok=True); T={}
for p in glob.glob('work/out/*.txt')+['text/fixes.txt']:
    if os.path.exists(p):
        for l in open(p,encoding='utf-8-sig'):
            a,_,b=l.rstrip('\r\n').partition('|'); T[a]=b
for p in glob.glob('work/chunk/*.txt'):
    o=[]
    for l in open(p,encoding='utf-8'):
        o.append(l); a=l.split('|',1)[0]
        if re.fullmatch(r's\d{5}|choice\d+',a): o.append('    => '+T.get(a,'(なし)')+'\n')
    open('work/rev/'+os.path.basename(p),'w',encoding='utf-8').writelines(o)
