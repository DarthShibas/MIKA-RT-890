#!/usr/bin/env python3
"""The weather alert, against a chip that takes its time to find the tone and is choosy.  weather.py EMULATOR FIRMWARE.bin MEMORY.bin
The emulator: gcc -O2 -w -o emu890 emu890.c -lm. The memory: cps/tests/made.py rt890 of KITSUNE CPS. It has no calibration, so everything is tuned 163.2 kHz low"""
import os,re,subprocess,sys,tempfile
E,F,M=sys.argv[1:4]; D=tempfile.mkdtemp(); ON=D+"/on"; bad=0
WX,A="sig 16238680 200","sig 14635680 210"
def out(m,s):
    o=subprocess.run([E,F,m],input=s+"\nstat\n",capture_output=True,text=True,timeout=500).stdout; assert "faults=0" in o,o[-300:]
    return o,[(int(a),int(b)) for a,b in re.findall(r"tuned=(\d+).*spk=(\d)",o)]
def ok(n,c,*w):
    global bad; bad+=not c; print("ok  " if c else "BAD ",n,"" if c else w,flush=True)
out(M,f"run 9000\nkey MENU 80 400\nkey 2 80 200\nkey 1 80 500\nkey MENU 80 700\nkey UP 80 400\nkey MENU 80 700\nkey EXIT 80 900\nsavesf {ON}")
# late: ms until the chip finds the tone. off: Hz at a quarter of 1050
for late,off in ((100,.2),(300,.8),(480,.2),(480,2.4)):
    for t in (0,700,1400):
        o,k=out(ON,f"chip 40 {late} {off}\n{WX}\nrun {7500+t}\nnosig\n{WX} 0x400\nrun 8000\nnosig\n{WX}\nrun 1000\ntuned\nkey EXIT 80 900\ntuned")
        ok(f"an alert of 8 s, the chip needs {late} ms, the tone is {off/2.625:.1f} % off, start {t}",k[0]==(16238680,1) and k[1][1]==0,k)
o,k=out(ON,f"chip 40 100 .2\n{WX}\nrun 20000\ntuned\n"+f"nosig\n{WX} 0x400\nrun 150\nnosig\n{WX}\nrun 150\n"*30+"tuned"); ok("no tone, or a voice that hits it now and then: silent",all(b==0 for a,b in k),k)
o,k=out(ON,f"chip 40 200 .2\n{WX}\nrun 5000\n"+"".join(f"run {i}\n{A}\nrun 2200\ntuned\nnosig\n{WX}\nrun 1000\ntuned\nrun 2000\ntuned\n" for i in (0,170,330,490,610,720,900)))
ok("calls on A are heard, and the weather station doesn't come on after them",all(k[i]==(14635680,1) and not k[i+1][1] and not k[i+2][1] for i in range(0,21,3)),k)
print("failed:",bad); sys.exit(bad>0)
