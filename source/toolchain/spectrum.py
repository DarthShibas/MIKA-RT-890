#!/usr/bin/env python3
"""The spectrum: one scan of the whole band, peaks, level.  spectrum.py EMULATOR FIRMWARE.bin MEMORY.bin [which]
The emulator: gcc -O2 -w -o emu890 emu890.c -lm. The memory: cps/tests/made.py rt890 of KITSUNE CPS"""
import re,subprocess,sys
E,F,S=sys.argv[1:4]; only=sys.argv[4] if len(sys.argv)>4 else ""; bad=0
def out(s): return subprocess.run([E,F,S],input=s,capture_output=True,text=True,timeout=500).stdout
def tuned(o,mark="MARK"):
    L=[];lo=hi=0
    for l in o.split(mark)[-1].splitlines():
        m=re.match(r"BK (38|39|30)=(\w+)",l)
        if not m: continue
        v=int(m[2],16)
        if m[1]=="38":lo=v
        elif m[1]=="39":hi=v
        elif v&0x8000: L.append(hi<<16|lo)
    return L
def scans(o,a,b,st):
    w=list(range(a,b+1,st)); L=tuned(o); return sum(L[i:i+len(w)]==w for i in range(len(L)))
def spk(o): # where the speaker was on: "tuned" lines
    return [(int(m[1]),int(m[2])) for m in re.finditer(r"tuned=(\d+).*spk=(\d)",o)]
def t(name,s,f):
    global bad
    if only and not re.search(only,name): return
    o=out(s); ok=f(o) and "faults=0" in o; bad+=not ok
    print("ok  " if ok else "BAD ",name,"" if ok else (spk(o),len(tuned(o))),flush=True)
B="settle 2\njit 4\nnoise 95\nrun 4500\n%skey S1 1600 200\n"
def sig(*a): return "".join("sig %d %d 0 %d\n"%(f,r,w) for f,r,w in a)
S3=sig((15200000,190,500),(15400000,190,500),(15540000,190,500))
TO="run 6000\nbklog 1\necho MARK\nkey 2 60 100\n"   # 2 m -> EMERGENCY1
Q="tuned\n"; UP="key UP 80 1200\n"+Q; DN="key DOWN 80 1200\n"+Q; END="stat\n"
A=[15200000,15400000,15540000]
on=lambda o:[f for f,s in spk(o) if s]
E1=lambda o:scans(o,15080000,15600000,1250)
if __name__=="__main__":
    t("opened: once to the end, in spite of a signal","settle 2\njit 4\nrun 4500\n"+sig((14600000,190,500))+"bklog 1\necho MARK\nkey S1 1600 12000\n"+Q+END,lambda o:scans(o,14400000,14800000,1250)==1 and on(o)==[])
    t("another band: the same",B%S3+TO+"run 15000\n"+Q+END,lambda o:E1(o)==1 and on(o)==[] and tuned(o)[-1]==15600000)
    t("UP: peak to peak",B%S3+TO+"run 6000\n"+UP*4+END,lambda o:on(o)==A+A[:1] and E1(o)==1)
    t("DOWN: peak to peak",B%S3+TO+"run 6000\n"+DN*4+END,lambda o:on(o)==A[::-1]+A[-1:])
    t("UP during the scan",B%S3+TO+"run 800\nkey UP 80 7000\n"+Q+END,lambda o:on(o)==A[:1] and E1(o)==1)
    t("UP held: a new scan",B%S3+TO+"run 6000\n"+UP+"key UP 1000 7000\n"+Q+UP+END,lambda o:on(o)==[A[0],A[0]] and len(spk(o))==3 and E1(o)==2)
    t("DOWN held: a new scan",B%S3+TO+"run 6000\n"+DN*2+"key DOWN 1000 7000\n"+Q+DN+END,lambda o:on(o)==[A[2],A[1],A[2]] and E1(o)==2)
    t("new scan: what is new","settle 2\njit 4\nrun 4500\n"+sig((15200000,190,500))+"key S1 1600 200\n"+TO+"run 6000\nnosig\n"+sig((15400000,190,500))+"key UP 1000 7000\n"+UP*2+END,lambda o:on(o)==[A[1]]*2)
    t("no signal, crackling noise: nothing",B%""+TO+"run 6000\n"+UP*3+END,lambda o:on(o)==[])
    t("a signal that is gone: waits, then plays",B%sig((15200000,190,500))+TO+"run 6000\nnosig\n"+UP+sig((15200000,190,500))+"run 1500\n"+Q+END,lambda o:on(o)==[A[0]] and len(spk(o))==2 and spk(o)[0][0]==A[0])
    t("MENU before a peak is chosen: nothing",B%sig((15200000,160,500),(15400000,220,500))+TO+"run 6000\nkey MENU 80 1200\n"+Q+END,lambda o:E1(o)==1 and on(o)==[])
    W=lambda r:B%sig((15400000,r,500))+TO+"run 6000\n"
    t("weak signal: no peak at first",W(110)+UP+END,lambda o:on(o)==[])
    t("9 down to 0 dB: there it is",W(125)+"key 9 60 60\n"*5+UP+"key 9 60 60\n"*5+"".join(UP for _ in range(90))+END,lambda o:A[1] in on(o) and len(set(on(o)))>25)
    t("6 up: no peak any more",W(135)+UP+"key 6 60 60\n"*12+UP+END,lambda o:on(o)[:1]==[A[1]] and len(on(o))==1)
    t("6 to 40 dB: a strong one is still there",W(210)+"key 6 60 60\n"*40+UP+END,lambda o:on(o)==[A[1]])
    t("6 held",W(135)+"key 6 2600 100\n"+UP+END,lambda o:on(o)==[])
    t("EXIT during the scan",B%S3+TO+"run 500\nkey EXIT 80 1500\n"+Q+END,lambda o:E1(o)==0 and on(o)==[])
    t("FM radio: stations","station 983\nstation 1011\n"+B%sig((9830000,200,3000),(10110000,190,3000))+"run 6000\n"+"key 5 60 100\n"*2+"run 4000\nkey UP 80 2500\n"+Q+UP*2+END,lambda o:[s for f,s in spk(o)]==[1,1,1] or print(spk(o)))
    print("failed:",bad)
