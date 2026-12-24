# 試験用の起動と操作。ゲームは見えない別デスクトップ tdjp_test で動き、窓の名前は TDJP_TEST。
#   run.py start [KEY=VAL ..] / cmd 'LINE' .. / stop / rel（配布版で起動）
import sys,os,time,shutil,subprocess,ctypes,ctypes.wintypes as W
sys.stdout.reconfigure(encoding='utf-8')
J=os.path.abspath(os.path.join(os.path.dirname(__file__),'..')); G=os.path.dirname(J)
u=ctypes.windll.user32; k=ctypes.windll.kernel32
CMD=os.path.join(J,'work','cmd.txt'); OUT=os.path.join(J,'work','out.txt'); PID=os.path.join(J,'work','pid')
class SI(ctypes.Structure):_fields_=[('cb',W.DWORD),('r',W.LPWSTR),('d',W.LPWSTR),('t',W.LPWSTR),('n',W.DWORD*7),('f',W.DWORD),('sw',W.WORD),('c2',W.WORD),('p',ctypes.c_void_p),('i',W.HANDLE),('o',W.HANDLE),('e',W.HANDLE)]
class PI(ctypes.Structure):_fields_=[('hp',W.HANDLE),('ht',W.HANDLE),('p',W.DWORD),('t',W.DWORD)]
def start(env,rel=False):
    if rel!='none': shutil.copy(os.path.join(J,'build','version.dll') if rel else os.path.join(J,'build','test','version.dll'),os.path.join(G,'version.dll'))
    for f in(CMD,OUT):
        if os.path.exists(f):os.remove(f)
    for a in env:
        n,v=a.split('=',1); os.environ[n]=v
    u.CreateDesktopW.restype=W.HANDLE
    assert u.CreateDesktopW('tdjp_test',None,None,0,0x1FF,None)
    s=SI(); s.cb=ctypes.sizeof(SI); s.d='tdjp_test'; pi=PI()
    c=ctypes.create_unicode_buffer(f'"{G}\\TenDates.exe" -screen-fullscreen 0 -screen-width 1280 -screen-height 720 -logFile "{J}\\capture\\player.log"')
    assert k.CreateProcessW(None,c,None,None,False,4 if rel else 0,None,G,ctypes.byref(s),ctypes.byref(pi)),k.GetLastError()
    if rel:   # 配布版は手を加えず、観察用 DLL（Steam につながない・撮影・文字の読み出し）を先に入れてから走らせる
        p=os.path.join(J,'build','help','tdjp_help.dll'); b=ctypes.create_unicode_buffer(p); n=ctypes.sizeof(b)
        k.VirtualAllocEx.restype=ctypes.c_void_p; k.GetProcAddress.restype=ctypes.c_void_p; k.GetModuleHandleW.restype=ctypes.c_void_p; k.CreateRemoteThread.restype=W.HANDLE
        a=k.VirtualAllocEx(W.HANDLE(pi.hp),None,ctypes.c_size_t(n),0x3000,4); assert k.WriteProcessMemory(W.HANDLE(pi.hp),ctypes.c_void_p(a),b,ctypes.c_size_t(n),None)
        f=k.GetProcAddress(ctypes.c_void_p(k.GetModuleHandleW('kernel32')),b'LoadLibraryW')
        t=k.CreateRemoteThread(W.HANDLE(pi.hp),None,ctypes.c_size_t(0),ctypes.c_void_p(f),ctypes.c_void_p(a),0,None); assert t; k.WaitForSingleObject(W.HANDLE(t),15000); k.ResumeThread(W.HANDLE(pi.ht))
    open(PID,'w').write(str(pi.p)); time.sleep(2); print('pid',pi.p)
def cmd(lines,timeout=60):
    for i in range(100):
        try:
            if os.path.exists(OUT):os.remove(OUT)
            break
        except PermissionError:time.sleep(.05)
    with open(CMD+'.t','w',encoding='utf-8') as f:f.write('\n'.join(lines)+'\n')
    for i in range(100):   # ゲームが読んでいる最中・ウイルス検査中は少し待つ
        try: os.replace(CMD+'.t',CMD); break
        except PermissionError: time.sleep(.05)
    for i in range(timeout*20):
        time.sleep(.05)
        if os.path.exists(OUT):
            try: s=open(OUT,encoding='utf-8',errors='replace').read()
            except PermissionError: continue
            if '#done' in s:return s
    return '(no answer)'
def stop():
    if os.path.exists(PID):
        subprocess.run(['taskkill','/f','/pid',open(PID).read()],capture_output=True); os.remove(PID); time.sleep(1.5)
    p=os.path.join(G,'version.dll')
    for i in range(20):
        try:
            if os.path.exists(p):os.remove(p)
            break
        except PermissionError:time.sleep(.5)
    print('stopped')
if __name__=='__main__':
    c=sys.argv[1]
    if c=='start':start(sys.argv[2:])
    elif c=='rel':start(sys.argv[2:],True)
    elif c=='nodll':start(sys.argv[2:],'none')   # 日本語化 DLL なし（英語に戻ることの確認）
    elif c=='cmd':print(cmd(sys.argv[2:]))
    elif c=='until':   # until 正規表現 命令.. : 応答に合うまで繰り返す（最長 20 秒）
        import re
        t=time.time(); s=''
        while time.time()-t<20:
            s=cmd(sys.argv[3:],20)
            if re.search(sys.argv[2],s):break
            time.sleep(.3)
        print(s)
    elif c=='shot':   # shot 名前 : capture/名前.png
        from PIL import Image
        b=os.path.join(J,'work','shot.bmp'); cmd(['shot '+b.replace(chr(92),'/')],20)
        Image.open(b).convert('RGB').save(os.path.join(J,'capture',sys.argv[2]+'.png')); os.remove(b)
    elif c=='stop':stop()
