# 撮影した画面を並べる: sheet.py 出力名 接頭辞 開始 終了
import sys
from PIL import Image
o,p,a,b=sys.argv[1],sys.argv[2],int(sys.argv[3]),int(sys.argv[4]); im=Image.new('RGB',(1920,1080))
for i,k in enumerate(range(a,b)):
    try: im.paste(Image.open(f'capture/{p}{k:02d}.png').resize((640,360)),(i%3*640,i//3*360))
    except FileNotFoundError: pass
im.save(f'capture/{o}.png')
