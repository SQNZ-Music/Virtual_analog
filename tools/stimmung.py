# Prüft die Stimmung der melodischen Werksklänge (Ton A3, ohne Vibrato, Effekt und Portamento)
import re
from sw import *
cats=[int(x) for x in re.findall(r'^\{(\d+), "',open('src/factory.inc',encoding='utf8').read(),re.M)]
bad=n=0
for p,c in enumerate(cats):
    if c not in(0,1,2,7,8,9,10):continue
    v=pre(p).copy()
    for k in('vib','fx','porta'):v[idx(k)]=0
    o,_=render(v,[(0,57,.8),(1.6,57,0)],1.6);x=o.mean(0)[8820:8820+52920];F=abs(np.fft.rfft(x*np.hanning(len(x)),1<<19));f=np.fft.rfftfreq(1<<19,1/44100);best=(0,0)
    for h in(.25,.5,1,1.5,2,3,4):
        m=(f>220*h*2**(-70/1200))&(f<220*h*2**(70/1200));i=np.argmax(F*m);
        if F[i]>best[0]:best=(F[i],1200*np.log2(f[i]/220/h))
    n+=1
    if abs(best[1])>12:bad+=1;print('%-26s %+.0f Cent'%(l.pname(p).decode(),best[1]))
print(n,'geprüft,',bad,'über 12 Cent')
