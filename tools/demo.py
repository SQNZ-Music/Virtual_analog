# Hörprobe: je Kategorie ein Klang, schreibt demo.wav
from sw import *
import scipy.io.wavfile as W
N=[l.pname(i).decode() for i in range(l.npre())]
def ch(*c):return [x for ns,a,b in c for n in ns for x in((a,n,.8),(b-.05,n,0))]
def ln(ns,d,g=.9,vel=.8):return [x for k,n in enumerate(ns) if n for x in((k*d,n,vel if k%2 else min(1,vel+.15)),((k+g)*d,n,0))]
P=[('Zwölfsaitige',ln([45,52,57,61,64,61,57,52,43,50,55,59,62,59,55,50],.22,2),5),
('Konzertflügel',ch(((41,60,65,69),0,1.5),((43,59,62,67),1.5,3),((36,55,64,72),3,5)),6),
('Acidbass',ln([33,33,45,33,36,33,43,45]*3,.16,.7),4.4),
('Himmelsglocken',ln([69,76,73,81,64],.55,3),5.5),
('Handpan',ln([57,64,69,67,64,60,57,62,64],.27,2),4.5),
('Taiko',ln([45,0,45,50,45,0,52,50,45,45,50,45],.2,.9,.85),3.6),
('Acht Saitenwelten',ch(((45,57,64,71),0,4),((41,57,60,67),4,8)),11),
('Große Streicher',ch(((50,57,62,65),0,2),((46,58,62,65),2,4),((48,55,64,67),4,6)),7.5),
('Panflöte',ln([69,0,72,74,76,76,74,72,69],.35,1),4.5),
('Trancelead',ln([57,64,69,72,71,69,64,62]*2,.18,.8),4),
('Großer Chor',ch(((45,52,57,60),0,2.5),((41,53,57,60),2.5,5)),7),
('Räderwerk',ch(((45,57),0,4.5)),5.5),
('Schwarzes Loch',ch(((45,),0,5)),8)]
o=[];t=0
for n,ev,d in P:
    x,_=render(pre(N.index(n)),ev,d);f=22050;x[:,-f:]*=np.linspace(1,0,f);print('%d:%02d %s'%(t//60,t%60,n));o.append(x);t+=d
W.write('demo.wav',44100,(np.concatenate(o,1).T*32000).astype(np.int16))
