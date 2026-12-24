# 画像を一覧シートにする: python tex.py <アセット>
import sys,os,UnityPy
from PIL import Image,ImageDraw
n=sys.argv[1]; env=UnityPy.load('../TenDates_Data/'+n); L=[]
for o in env.objects:
    if o.type.name=='Sprite':
        try:
            d=o.read(); im=d.image.convert('RGBA'); L.append((d.m_Name,im))
        except Exception as e: print(n,o.path_id,e)
W=8; c=200; S=Image.new('RGB',(W*c,((len(L)+W-1)//W)*c),(110,110,130)); D=ImageDraw.Draw(S)
for i,(m,im) in enumerate(L):
    s=im.size; im.thumbnail((c-6,c-26)); x,y=i%W*c,i//W*c; S.paste(im,(x+3,y+3),im); D.text((x+3,y+c-20),f'{m[:24]} {s[0]}x{s[1]}',fill='white')
S.save(f'capture/tex_{n}.png'); print(n,len(L),S.size)
