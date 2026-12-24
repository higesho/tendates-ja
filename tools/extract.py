# LocalizationFile を正確に読んで work/loc.json に出す
import struct,glob,json,sys
sys.stdout.reconfigure(encoding='utf-8')
b=open(glob.glob('work/mb/resources.assets/LocalizationFile*')[0],'rb').read(); p=32
def I():
    global p; v=struct.unpack_from('<i',b,p)[0]; p+=4; return v
def S():
    global p; n=I(); s=b[p:p+n].decode('utf-8'); p+=(n+3)//4*4; return s
p=28; name=S(); langs=[]
for i in range(I()):
    a,e,en=S(),S(),I(); v=[S() for _ in range(I())]; o=[struct.unpack_from('<iq',b,p+12*j+4) for j in range(struct.unpack_from('<i',b,p)[0])]; p+=4+12*len(o)
    langs.append(dict(id=a,name=e,enabled=en,values=v,objects=o)); print(a,e,en,len(v),o)
keys=[S() for _ in range(I())]; ctx=[S() for _ in range(I())]; oid=[S() for _ in range(I())]
print(len(b)-p,len(keys),len(ctx),oid)
json.dump(dict(langs=langs,keys=keys,ctx=ctx,oid=oid),open('work/loc.json','w',encoding='utf-8'),ensure_ascii=False)
en=langs[0]['values']; n=0
for i,(k,e) in enumerate(zip(keys,en)): print(i,k,'|',(ctx[i] if i<len(ctx) else '')[:60],'|',e.replace('\n','\\n'))
