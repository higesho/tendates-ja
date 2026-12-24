# はみ出し検査用の一覧 work/fit.txt（ID<TAB>最終の訳）を作る
import os,glob,sys
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')); T={}
for p in sorted(glob.glob('work/out/*.txt'))+['text/fixes.txt']:
    if os.path.exists(p):
        for l in open(p,encoding='utf-8-sig'):
            a,_,b=l.rstrip('\r\n').partition('|')
            if b:T[a]=b
open('work/fit.txt','w',encoding='utf-8',newline='\n').writelines(f'{a}\t{b}\n' for a,b in T.items() if a.startswith(sys.argv[1]))
