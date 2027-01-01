import json,sys
from sw import *
fit=json.load(open('tools/fit.json'))
DN="- hard noise rate level det mixb cross pos decay damp stiff fb drive bamt cut res shape pitch vib lfo fxmix fxtime fxdep".split()
CN="mod1 mod2 ballx bally sl1 sl2 foot breath at vel key lfo_".split()
GL={'cut','res','shape','vib','lfo','fxmix','fxtime','fxdep'}
BASE=dict(mod1=(0,0,0,'vib',1),mod2=(.25,.5,.8,'cut',.5),ballx=(0,0,.35,'stiff',.8),bally=(.5,.5,.5,'pos',.7),sl1=(0,0,.25,'noise',.9),sl2=(0,0,.15,'fb',.6),foot=(0,0,.3,'fxmix',.5),breath=(0,0,0,'drive',.8),at=('vib',.6))
H=lambda d,**k:{**d,**k}
def P(name,hint,els,g,**c):return name,hint,els,g,{**BASE,**c}
g=lambda nm:{k[3:]:v for k,v in fit[nm].items() if k[:3]=='e1_'}
gg=lambda nm,**k:{**{k:v for k,v in fit[nm].items() if k[:3]!='e1_'},**k}
AT=dict(body=0)
L=[
P('Nylon solo','Gezupfte Gitarre, nach der Aufnahme „Guitarra“. Scene 1 weich, Scene 3 drahtig.',[g('Guitarra')],gg('Guitarra'),mod2=(.2,.5,.75,'hard',.5,'damp',-.5),ballx=(0,0,.15,'stiff',.5),sl2=(0,0,.35,'fb',.5)),
P('Wasserglocke','Scene 1 fließendes Wasser, 2 gestimmtes Wasser, 3 Kristallglocke. Aftertouch zieht die Tonhöhe nach unten.',[g('WaterBell')],gg('WaterBell'),mod1=(.1,0,.9,'stiff',.8,'damp',-.35),mod2=(.5,.5,.3,'damp',.4),foot=(.5,0,0,'rate',.6,'level',-.8),sl1=(.7,0,0,'noise',.9,'decay',-.75),sl2=(0,0,0,'res',.3),at=('pitch',-1)),
P('Porta im All','Langes Pad mit Portamento, nach „SpacePorta“. Scene 1 dunkel, 2 normal, 3 moduliert. Slider 1 löst den Klang in Rauschen auf.',[g('SpacePorta')],gg('SpacePorta',porta=.62),mod2=(.1,.6,1,'cut',.6),foot=(0,0,.5,'pos',.7),sl1=(0,0,.35,'noise',1,'level',-.2),sl2=(0,0,.7,'res',.5),ballx=(0,0,.1,'det',1)),
P('Rauschkönig','Geräuschattacke mit Tonkern, nach „NoisyKing“. Scene 1 kaum Tonhöhe, 3 verzerrt moduliert.',[g('NoisyKing')],gg('NoisyKing'),mod2=(.5,.5,.9,'pos',.7),foot=(.6,0,0,'damp',.3,'decay',-.5),sl1=(0,0,.5,'mixb',.35,'stiff',.5),sl2=(0,0,.5,'res',.3),breath=(0,0,.6,'drive',.8)),
P('Nebelanschlag','Synthstreicher mit reibender Attacke.',[dict(drv=8,mode=2,noise=.25,hard=.45,decay=.6,damp=.2,split=.09,mixb=1,width=.9,body=0,level=.5),dict(drv=7,mode=0,noise=.9,hard=.8,decay=.35,damp=.15,split=7,body=0,level=.5)],dict(atk=.3,rel=.5,cut=.72,fx=7,fxmix=.7)),
P('Tränenpad','Gedämpfter Anschlag, der in eine Fläche aufgeht.',[dict(drv=2,mode=2,noise=.15,hard=.3,decay=.9,damp=.35,split=.1,mixb=1,width=1,body=3,bamt=.4,level=.7)],dict(atk=.45,rel=.65,cut=.65,fx=1,fxmix=.55,fxtime=.7)),
P('Saitenorgel','Rauschige Orgel aus schwingenden Saiten.',[dict(drv=11,mode=2,noise=.18,hard=.7,decay=.65,damp=.15,split=12,mixb=.6,width=.7,body=0,level=.45)],dict(atk=.08,rel=.2,fx=12,fxmix=.6,fxtime=.6)),
P('Großes langsames Pad','Majestätische Fläche aus zwei Elementen.',[dict(drv=8,mode=2,noise=.05,hard=.35,decay=.55,damp=.3,split=.12,mixb=1,width=1,body=0,level=.5),dict(drv=9,mode=2,noise=.05,hard=.3,decay=.6,damp=.35,tune=-12,split=-.1,mixb=1,width=1,body=0,level=.4)],dict(atk=.55,rel=.7,cut=.62,res=.25,fx=7,fxmix=.8,fxdep=.7)),
P('Tiefsee','Dunkles Rauschpad mit Glockenresten.',[dict(drv=7,mode=2,noise=.4,hard=.2,decay=.95,damp=.4,stiff=.3,split=-5,mixb=1,width=1,tune=-12,body=2,bamt=.3,level=.8)],dict(atk=.5,rel=.8,cut=.6,fx=5,fxmix=.6,fxtime=.5)),
P('Endzeit','Unheimlicher Effektklang. Modulationsball langsam bewegen.',[dict(drv=12,mode=2,noise=.3,hard=.6,decay=.9,damp=.08,stiff=.8,split=-6.3,mixb=1,cross=.5,width=1,tune=-12,body=0,level=.35,fb=.2),dict(drv=5,mode=1,rate=.1,noise=.3,hard=.6,decay=.9,damp=.1,stiff=1,split=4.6,mixb=1,width=1,body=0,level=.4)],dict(atk=.35,rel=.85,fx=5,fxmix=.6,lfo=.25),ballx=(0,.2,.8,'pitch',-.6,'stiff',-.5)),
P('Oktavblech','Sanftes Blech in Oktaven.',[dict(drv=8,mode=2,hard=.35,decay=.3,damp=.3,split=.05,mixb=.8,pos=.5,body=2,bamt=.2,level=.55),dict(drv=8,mode=2,hard=.45,decay=.3,damp=.3,tune=12,split=-.06,mixb=.8,body=0,level=.3)],dict(atk=.15,dec=.4,sus=.75,rel=.2,cut=.66,fx=2,fxmix=.25),vel=('cut',.35)),
P('Pseudosynth','Monophoner Leadklang mit Wah über den LFO.',[dict(drv=9,mode=2,hard=.8,decay=.4,damp=.12,split=.08,mixb=.9,body=0,level=.5)],dict(mono=2,porta=.25,cut=.58,res=.7,rel=.15,lfo=.55,fx=10,fxmix=.25,fxtime=.35),lfo_=('cut',.14)),
P('Orientglocke','Ausklingende Glocke mit Quintschatten.',[dict(drv=5,hard=.8,pos=.4,decay=.75,damp=.08,stiff=.7,split=7,mixb=.6,cross=.25,body=0,level=.8)],dict(rel=.6,fx=1,fxmix=.35),sl2=(0,0,.4,'pitch',-.1)),
P('Talkdrum','Trommel, die auf Anschlag und Aftertouch spricht.',[dict(drv=4,hard=.5,pos=.45,decay=.22,damp=.35,stiff=.35,split=5.2,mixb=.5,cross=.4,tune=-12,body=2,bamt=.8,level=1)],dict(rel=.25,fx=2,fxmix=.3),at=('pitch',.6)),
P('Flügel','Hammerflügel aus zwei Elementen.',[dict(drv=2,hard=.7,pos=.13,decay=.72,damp=.2,stiff=.22,split=.03,cross=.25,body=2,bamt=.35,level=.9),dict(drv=3,hard=.45,pos=.1,decay=.55,damp=.3,stiff=.3,split=-.05,body=0,level=.35)],dict(rel=.22,fxmix=.2)),
P('E-Piano','Weiches E-Piano, harter Anschlag bringt Glocken.',[dict(drv=10,mode=0,hard=.5,pos=.5,decay=.55,damp=.45,split=.02,mixb=.4,body=0,level=.8),dict(drv=5,hard=.3,pos=.3,decay=.35,damp=.1,stiff=.6,tune=24,body=0,level=.25)],dict(rel=.25,fx=15,fxmix=.4,fxtime=.5,fxdep=.8),vel=('hard',.4)),
P('Harfenglocke','Harfe, die in Glocken übergeht. Mod 1 dreht die Obertöne auf.',[dict(drv=1,hard=.7,pos=.35,decay=.68,damp=.18,stiff=.05,split=.03,body=1,bamt=.35,level=.95)],dict(rel=.6,fx=1,fxmix=.35),mod1=(0,.1,.9,'stiff',1,'damp',-.15)),
P('Stahlsaiten','Zwölfsaitige Westerngitarre.',[dict(drv=0,hard=.85,pos=.18,decay=.66,damp=.12,stiff=.08,split=12,mixb=.45,cross=.04,body=1,bamt=.4,level=.7)],dict(rel=.2,fx=6,fxmix=.3)),
P('Feedback-Lead','Übersteuerte Gitarre, die in Rückkopplung kippt. Slider 2 oder Aftertouch.',[dict(drv=0,hard=.8,pos=.15,decay=.7,damp=.2,split=.03,mixb=.5,body=0,level=.7,drive=.65)],dict(mono=2,porta=.15,rel=.2,cut=.72,fx=10,fxmix=.3,fxtime=.4),sl2=(0,.05,.6,'fb',.7),at=('fb',.6)),
P('Koto-Ensemble','Zwei Kotos mit metallischem Schatten.',[dict(drv=0,hard=.8,pos=.11,decay=.55,damp=.16,stiff=.12,split=.08,body=1,bamt=.4,level=.75),dict(drv=5,hard=.8,pos=.37,decay=.6,damp=.06,stiff=.85,tune=12,split=5,body=0,level=.25)],dict(rel=.4,fx=11,fxmix=.3,fxtime=.35)),
P('Sitar-Nebel','Sitar über mitschwingenden Saiten.',[dict(drv=0,hard=.9,pos=.06,decay=.75,damp=.08,stiff=.3,split=.12,mixb=1,cross=.35,body=3,bamt=.9,level=.6),dict(drv=7,mode=2,noise=.1,hard=.4,decay=.95,damp=.3,split=7,mixb=1,width=.9,body=3,bamt=.5,level=.3)],dict(rel=.6,fxmix=.45,fxtime=.7)),
P('Holzfamilie','Rohrblätter: unten Klarinette, oben Flöte.',[dict(drv=9,mode=2,noise=.15,hard=.35,pos=1,decay=.3,damp=.3,split=.03,mixb=.5,body=1,bamt=.15,level=.5)],dict(atk=.1,rel=.15,cut=.7,fx=2,fxmix=.25),key=('noise',.25,'mixb',.3)),
P('Dampforgel','Überblasene Pfeifen. Scene 3 reißt auf.',[dict(drv=10,mode=2,noise=.3,hard=.8,decay=.8,damp=.1,split=12,mixb=.5,width=.7,body=0,level=.5)],dict(atk=.12,rel=.3,fx=3,fxmix=.35),sl2=(0,0,.8,'fb',.9)),
P('Zupfbass','Trockener Bass mit Korpus.',[dict(drv=1,hard=.8,pos=.22,decay=.6,damp=.32,tune=-12,split=.02,width=0,body=1,bamt=.35,level=1)],dict(fx=0,eq1=2,cut=.75,rel=.12),foot=(0,0,0,'cut',-.4)),
P('Funkbass','Mono-Bass mit Resonanz.',[dict(drv=3,hard=.8,pos=.09,decay=.45,damp=.2,tune=-12,split=12,mixb=.25,width=0,body=0,level=.9)],dict(mono=1,cut=.55,res=.55,key=.5,rel=.08,fx=0,dec=.35,sus=.3),vel=('cut',.2)),
P('Sternenstaub','Zufälliges Funkeln, Halteton spielen.',[dict(drv=6,mode=1,rate=.28,hard=.9,pos=.4,decay=.7,damp=.05,stiff=.55,split=7,mixb=1,width=1,tune=12,body=0,level=.5),dict(drv=5,mode=1,rate=.17,hard=.8,pos=.3,decay=.75,damp=.05,stiff=.7,split=-5,mixb=1,width=1,body=0,level=.5)],dict(rel=.7,fx=11,fxmix=.55,fxtime=.45,fxdep=.6),foot=(.2,.5,.9,'rate',.5)),
P('Aquamarimba','Nasse Holzstäbe.',[dict(drv=4,hard=.8,pos=.48,decay=.28,damp=.38,stiff=.5,split=12,mixb=.3,cross=.2,body=1,bamt=.6,level=1)],dict(rel=.4,fx=9,fxmix=.6,fxtime=.5)),
P('Vox-Pad','Vokale Fläche mit vier Elementen, 4 Stimmen.',[dict(drv=13,mode=2,noise=.08,hard=.6,decay=.4,damp=.2,split=.1,mixb=1,width=1,body=0,level=.4),dict(drv=13,mode=2,noise=.05,hard=.5,decay=.4,damp=.25,tune=12,split=-.12,mixb=1,width=1,body=0,level=.25),dict(drv=7,mode=2,noise=.3,hard=.5,decay=.8,damp=.2,split=.07,mixb=1,width=1,body=0,level=.3),dict(drv=8,mode=2,hard=.25,decay=.5,damp=.4,tune=-12,split=.06,mixb=1,width=1,body=0,level=.3)],dict(atk=.4,rel=.6,fx=7,fxmix=.6)),
]
E0=dict(zip([x for x in "drv mode rate hard noise level tune split mixb cross pos width decay damp stiff fb drive body bamt".split()],range(19)))
out=[];notes=(40,52,59,64)
for name,hint,els,gl,ct in L:
    v=DEF.copy();v[idx('els')]=len(els)-1
    for i,e in enumerate(els):
        for k,x in e.items():v[idx(f'e{i+1}_{k}')]=x
    for k,x in gl.items():v[idx(k)]=x
    def comp(d,x):
        if d in('-','pitch','det') or x==0:return
        for i in([idx(d)] if d in GL else [idx(f'e{j+1}_{d}') for j in range(len(els))]):
            n=v[i]-x
            if n<-.02 or n>1.02:print('  Randwert',name,d,round(float(v[i]),2),'->',round(float(n),2))
            v[i]=min(1,max(0,n))
    for ci,c in enumerate(CN):
        if c not in ct:continue
        t=list(ct[c]);bi=ci in(1,2,3)
        if ci==2:t[:3]=[.5+x/2 for x in t[:3]]
        if ci in(1,3):t[4::2]=[x/2 for x in t[4::2]]
        if ci<8:
            for s in range(3):v[idx(f's{s+1}_c{ci+1}')]=t[s]
            r=t[3:];mid=2*t[1]-1 if bi else t[1]
        else:r=t;mid=.7 if c=='vel' else 0
        for k in range(len(r)//2):
            v[idx(f'r{ci+1}_{k+1}d')]=DN.index(r[2*k]);v[idx(f'r{ci+1}_{k+1}a')]=r[2*k+1];comp(r[2*k],mid*r[2*k+1])
    st=(len(els)>2)
    ev=[(0,n,.85) for n in notes]+[(2.5,n,0) for n in notes]
    v[idx('vol')]=.3
    for _ in range(4):
        o,_c=render(v,ev,3);r=max(1e-5,np.sqrt((o**2).reshape(2,-1,2205).mean((0,2))).max());v[idx('vol')]=min(1,max(.05,v[idx('vol')]*min(3,(.17/r))**.5))
    res=[]
    for sc in(0,.5,1):
        w=v.copy();w[idx('scene')]=sc;o,_c=render(w,ev,3);f=abs(np.fft.rfft(o.mean(0)))**2;fr=np.fft.rfftfreq(o.shape[1],1/44100);res.append('pk%.2f rms%.3f c%5.0f'%(abs(o).max(),o.std(),(f*fr).sum()/f.sum()))
    print('%-22s vol %.2f | '%(name,v[idx('vol')])+' | '.join(res))
    d=np.where(abs(v-DEF)>1e-5)[0]
    out.append('{"%s", "%s", {%s}},'%(name,hint,','.join('{%d,%sf}'%(i,('%.4f'%v[i])) for i in d)))
open('src/factory.inc','w').write('// generated by genpre.py: {parameter index, value}\n'+'\n'.join(out)+'\n');open('src/matched.inc','w').write('')
