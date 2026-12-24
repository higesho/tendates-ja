# 場面の途中に出る文字（なぞなぞ・メッセージ・勝敗・結末・着信）を直接出して撮る: evshot.py 種類 ..
import sys,json,os,time,re
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__))); from run import cmd,J
from PIL import Image
os.chdir(J); E=json.load(open('work/ev.json')); G='do WalesInteractive.Game.GameLogic '
def snap(f,w=1.6):
    time.sleep(w); x=cmd(['texts','shot '+os.path.join(J,'work','ev.bmp').replace(chr(92),'/')],20); time.sleep(.3)
    Image.open('work/ev.bmp').convert('RGB').save(f'capture/ev_{f}.png'); print('##',f); print('\n'.join(l for l in x.splitlines() if l.startswith('V') and not l.startswith('V Subtitle')),flush=True)
_,_,_,cid,nid=E['ShowRiddle|Riddle_Derek_1']
cmd([G+'LoadChapter '+cid],20); time.sleep(1.5); cmd([G+'LoadScene '+nid],20); time.sleep(3)
k=sys.argv[1:]
if 'riddle' in k:
    for r in('Derek_1','Derek_2','Derek_3','Toni_1'): cmd([G+'ShowRiddle Riddle_'+r],20); snap('r_'+r); cmd([G+'HideRiddle'],20); time.sleep(.9)
if 'text' in k:
    for r in('Brandy','Kathleen'): cmd([G+'ShowTextMessage'+r],20); snap('t_'+r,5 if r[0]=='K' else 2); cmd([G+'HideTextMessage'+r],20); time.sleep(1)
if 'win' in k:
    cmd([G+'ShowCardGame'],20); snap('card')
    for r in('Ryan','Brandy'): cmd([G+'ShowWinnerPanel CardGame_%sWins'%r],20); snap('w_'+r,1); cmd([G+'HideWinnerPanel'],20); time.sleep(1)
    cmd([G+'HideCardGame'],20)
if 'call' in k:
    for r in('Ryan','Misha'): cmd([G+'ShowPhoneCall'+r],20); snap('c_'+r); 
if 'end' in k:
    for n,m in(('Lucas',2),('Ty',3),('Bash',2),('Jake',2),('Hazel',2),('Derek',2),('Azalea',3),('Brandy',2),('Kathleen',2),('Toni',2),('Vinny',1)):
        cmd([G+f'ShowEndPanel EndTitle_{n}_1'],20)
        for i in range(2,m+1): cmd([G+f'EndPanelShowText{i} EndTitle_{n}_{i}'],20)
        snap('e_'+n,2.2)
