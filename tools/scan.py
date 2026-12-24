# アセット1ファイルの中身を一覧する: python scan.py <ファイル名>
import sys,os,collections,UnityPy
sys.stdout.reconfigure(encoding='utf-8')
n=sys.argv[1]; here=os.path.dirname(os.path.abspath(__file__))
env=UnityPy.load(os.path.join(here,'..','..','TenDates_Data',n))
c=collections.Counter(o.type.name for o in env.objects)
print('==',n,dict(c.most_common(14)))
out=os.path.join(here,'..','work','ta'); os.makedirs(out,exist_ok=True)
for o in env.objects:
    t=o.type.name
    if t in('TextAsset','Font','VideoClip'):
        d=o.read(); s=''
        if t=='TextAsset':
            b=d.m_Script.encode('utf-8','surrogateescape'); s=len(b)
            open(os.path.join(out,f'{n}_{o.path_id}_{d.m_Name}.txt'.replace('/','_')),'wb').write(b)
        print(t,o.path_id,d.m_Name,s)
