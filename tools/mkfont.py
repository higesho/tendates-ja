# Noto Sans JP（OFL）から太さを固定し、JIS 第一・第二水準の範囲に絞った TTF を作る: mkfont.py 400 build/jp_regular.ttf
import sys
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont
from fontTools import subset
w,out=int(sys.argv[1]),sys.argv[2]
cs=set(range(0x20,0x7f))|set(range(0xa0,0x180))
for a in range(0x21,0x7f):
    for b in range(0x21,0x7f):
        try:cs.add(ord(bytes([a+0x80,b+0x80]).decode('euc_jp')))
        except Exception:pass
cs|={ord(c) for c in '♪～―‥…“”‘’〜–—−•·①②③④⑤⑥⑦⑧⑨⑩♥♡→←↑↓★☆'}
f=TTFont('C:/Windows/Fonts/NotoSansJP-VF.ttf')
if w==400: print([n.toUnicode()[:120] for n in f['name'].names if n.nameID in(0,13)][:3])
o=subset.Options(); o.layout_features=[]; o.name_IDs=[0,1,2,3,4,5,6,13,14]; o.hinting=False; o.notdef_outline=True
s=subset.Subsetter(o); s.populate(unicodes=cs); s.subset(f)
f=instantiateVariableFont(f,{'wght':w}); f.save(out)
import os; print(w,len(f.getBestCmap()),os.path.getsize(out),f['head'].unitsPerEm,f['hhea'].ascent,f['hhea'].descent)
