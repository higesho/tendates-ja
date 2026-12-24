# MonoBehaviour をスクリプト名つきで書き出す: python mono.py <ファイル名>
import sys,os,collections,UnityPy
sys.stdout.reconfigure(encoding='utf-8')
n=sys.argv[1]; here=os.path.dirname(os.path.abspath(__file__)); D=os.path.join(here,'..','..','TenDates_Data')
env=UnityPy.load(os.path.join(D,n))
f=[a for k,a in env.files.items()][0]
gg=UnityPy.load(os.path.join(D,'globalgamemanagers.assets'))
names={o.path_id:o.read().m_ClassName for o in gg.objects if o.type.name=='MonoScript'}
out=os.path.join(here,'..','work','mb',n); os.makedirs(out,exist_ok=True)
import struct
c=collections.Counter(); sz=collections.Counter()
for o in f.objects.values():
    if o.type.name!='MonoBehaviour': continue
    b=o.get_raw_data()
    fid,pid=struct.unpack_from('<iq',b,16)
    s=names.get(pid,'?%d'%pid); c[s]+=1; sz[s]+=len(b)
    ln=struct.unpack_from('<i',b,28)[0]; nm=b[32:32+ln].decode('utf-8','replace') if 0<=ln<200 else ''
    open(os.path.join(out,f'{s}_{o.path_id}_{nm}.bin'.replace('/','_').replace('?','_')),'wb').write(b)
print('==',n)
for s,k in sz.most_common(45): print(s,c[s],k)
