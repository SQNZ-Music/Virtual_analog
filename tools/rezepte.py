# Grundrezepte: Name -> (Hinweistext, Elemente, globale Werte, Controllerfamilie)
def e(**k): return {**dict(level=.6), **k}
CT=dict(
 pluck=dict(mod2=(.2,.5,.8,'hard',.5,'damp',-.4),ballx=(0,0,.25,'stiff',.7),sl2=(0,0,.25,'fb',.5),key=('damp',-.08)),
 keys=dict(mod2=(.25,.5,.8,'hard',.5,'damp',-.3),ballx=(0,0,.2,'stiff',.7),sl1=(0,0,.15,'noise',.8),vel=('hard',.25)),
 organ=dict(mod1=(0,.0,.6,'vib',.8,'lfo',.2),mod2=(.15,.5,.85,'mixb',.6,'cut',.2),sl1=(0,0,.3,'noise',.6),foot=(0,0,.5,'fxtime',.5),breath=(0,0,.25,'drive',.7)),
 bass=dict(mod2=(.25,.5,.8,'cut',.45),foot=(0,0,0,'cut',-.4),ballx=(0,0,.2,'stiff',.6),sl1=(0,0,.1,'drive',.9),sl2=(0,0,.35,'res',.5),vel=('cut',.15)),
 bell=dict(mod1=(0,0,.0,'vib',.8),mod2=(.8,.5,.25,'damp',.4),ballx=(0,0,.35,'cross',.8,'det',.5),sl1=(0,0,.25,'noise',.8),sl2=(0,0,.15,'fb',.5),at=('pitch',-.1)),
 mallet=dict(mod2=(.25,.5,.85,'decay',.4,'hard',.3),ballx=(0,0,.35,'stiff',.5),sl1=(0,0,.25,'noise',.8),foot=(0,0,.4,'fxmix',.5),vel=('hard',.3)),
 drum=dict(mod1=(0,0,.5,'decay',.4),mod2=(.3,.5,.8,'hard',.5),ballx=(0,0,.4,'stiff',.5),sl1=(0,0,.5,'noise',.9),foot=(0,0,.4,'fxmix',.5),at=('pitch',.5)),
 pad=dict(mod2=(.2,.5,.8,'cut',.45),ballx=(0,0,.3,'det',.5,'stiff',.35),sl1=(0,0,.3,'noise',.8),sl2=(0,0,.3,'res',.5),foot=(0,0,.5,'pos',.5),at=('cut',.25),lfo_=('pos',.06)),
 bow=dict(mod2=(.25,.5,.8,'cut',.4),sl1=(0,0,.25,'noise',.7),sl2=(0,0,.2,'res',.5),foot=(0,0,.4,'hard',.5),breath=(0,0,0,'level',.3),at=('vib',.5)),
 wind=dict(mod2=(.25,.5,.8,'hard',.6),sl1=(0,0,.35,'noise',.7),sl2=(0,0,.3,'fb',.4),foot=(0,0,.3,'mixb',.5),breath=(0,0,0,'level',.3,'cut',.15),at=('vib',.5)),
 lead=dict(mod2=(.2,.5,.85,'cut',.5),sl1=(0,0,.25,'drive',.8),sl2=(0,0,.3,'res',.5),foot=(0,0,.4,'det',.3),ballx=(0,0,.15,'stiff',.5),at=('vib',.6),vel=('cut',.15)),
 vox=dict(mod1=(0,.15,.35,'vib',.9),mod2=(.2,.5,.8,'hard',.6),bally=(.25,.5,.8,'pos',.6),sl1=(0,0,.35,'noise',.7),sl2=(0,0,.25,'res',.5),at=('cut',.2)),
 rhy=dict(foot=(.2,.5,.85,'rate',.45),mod2=(.25,.5,.8,'hard',.5),ballx=(0,0,.35,'stiff',.5),sl1=(0,0,.35,'noise',.8),sl2=(0,0,.3,'fxmix',.4)),
 fx=dict(mod1=(0,0,.4,'pitch',-.8),mod2=(.2,.5,.85,'cut',.5),ballx=(0,.1,.6,'stiff',.5,'det',1),sl1=(0,0,.5,'noise',.8),sl2=(0,0,.4,'fb',.5),foot=(0,0,.5,'decay',-.4),at=('pitch',.5)),
)
R=dict(
# gezupft
nyl=('Mit dem Finger gezupfte Saite.',[e(drv=1,hard=.72,pos=.3,decay=.52,damp=.3,split=.03,body=1,bamt=.5,level=.9)],dict(rel=.18,fx=2,fxmix=.18),'pluck'),
stl=('Stahlsaite mit Plektrum.',[e(drv=0,hard=.82,pos=.17,decay=.66,damp=.13,stiff=.07,split=.05,body=1,bamt=.4,level=.75)],dict(rel=.2,fx=6,fxmix=.2),'pluck'),
har=('Harfe mit langem Ausklang.',[e(drv=1,hard=.75,pos=.45,decay=.7,damp=.2,stiff=.03,split=.02,body=2,bamt=.25,level=.9)],dict(rel=.6,fx=1,fxmix=.3),'pluck'),
kot=('Hart gezupfte Seidensaite.',[e(drv=0,hard=.8,pos=.1,decay=.55,damp=.17,stiff=.11,split=.06,body=1,bamt=.4,level=.8)],dict(rel=.35,fx=2,fxmix=.25),'pluck'),
sit=('Schnarrende Saite über Resonanzsaiten.',[e(drv=0,hard=.9,pos=.06,decay=.75,damp=.08,stiff=.28,split=.1,mixb=1,cross=.35,body=3,bamt=.8,level=.65)],dict(rel=.5,fxmix=.3),'pluck'),
egt=('Elektrische Gitarre.',[e(drv=0,hard=.7,pos=.2,decay=.72,damp=.24,stiff=.04,split=.02,mixb=.4,body=0,level=.85)],dict(rel=.12,fx=10,fxmix=.2,fxtime=.4),'pluck'),
# Tasten
pno=('Hammerklavier.',[e(drv=2,hard=.7,pos=.13,decay=.72,damp=.2,stiff=.2,split=.03,cross=.25,body=2,bamt=.35,level=.9),e(drv=3,hard=.45,pos=.1,decay=.55,damp=.3,stiff=.28,split=-.05,body=0,level=.3)],dict(rel=.2,fxmix=.18),'keys'),
ep=('Elektrisches Piano mit Zungen.',[e(drv=10,hard=.5,pos=.5,decay=.55,damp=.42,split=.02,mixb=.4,body=0,level=.85),e(drv=5,hard=.3,pos=.3,decay=.33,damp=.12,stiff=.55,tune=24,body=0,level=.2)],dict(rel=.22,fx=15,fxmix=.4,fxtime=.5,fxdep=.8),'keys'),
cla=('Angeschlagene Saite mit Tonabnehmer.',[e(drv=3,hard=.9,pos=.07,decay=.45,damp=.12,stiff=.08,split=.02,mixb=.4,body=0,level=.85)],dict(rel=.08,cut=.8,res=.2,fx=0),'keys'),
cem=('Gekielte Saiten in zwei Registern.',[e(drv=0,hard=.95,pos=.08,decay=.58,damp=.07,stiff=.05,split=12,mixb=.6,body=2,bamt=.4,level=.7)],dict(rel=.1,fx=2,fxmix=.25),'keys'),
org=('Zugriegelorgel aus schwingenden Saiten.',[e(drv=11,mode=2,hard=.7,decay=.35,damp=.15,split=12,mixb=.5,width=.5,body=0,level=.55)],dict(atk=.05,rel=.12,fx=12,fxmix=.5,fxtime=.6),'organ'),
pip=('Labialpfeifen im Kirchenraum.',[e(drv=10,mode=2,noise=.08,hard=.7,decay=.5,damp=.15,split=12,mixb=.5,width=.8,body=0,level=.55),e(drv=11,mode=2,noise=.05,hard=.6,decay=.45,damp=.15,tune=12,split=7,mixb=.3,width=.8,body=0,level=.25)],dict(atk=.1,rel=.3,fx=1,fxmix=.45,fxtime=.7),'organ'),
# Bass
ub=('Gezupfter Kontrabass.',[e(drv=1,hard=.72,pos=.24,decay=.58,damp=.36,tune=-12,split=.02,width=0,body=1,bamt=.45,level=1)],dict(rel=.12,cut=.75,fx=0),'bass'),
eb=('Elektrischer Bass.',[e(drv=0,hard=.6,pos=.2,decay=.66,damp=.28,stiff=.03,tune=-12,split=.01,mixb=.3,width=0,body=0,level=1)],dict(rel=.08,cut=.75,fx=0),'bass'),
sb=('Synthesizerbass.',[e(drv=8,mode=2,hard=.6,decay=.3,damp=.2,tune=-12,split=.06,mixb=.8,width=.15,body=0,level=.65)],dict(rel=.08,dec=.4,sus=.6,cut=.5,res=.35,key=.5,fx=0),'bass'),
rb=('Resonanter Saitenbass.',[e(drv=3,hard=.8,pos=.09,decay=.48,damp=.2,tune=-12,split=12,mixb=.25,width=0,body=0,level=.9)],dict(mono=1,cut=.55,res=.5,key=.5,rel=.08,fx=0),'bass'),
sub=('Tiefer, runder Bass.',[e(drv=10,mode=2,hard=.5,decay=.3,damp=.4,tune=-12,split=.02,mixb=.4,width=0,body=0,level=.9)],dict(rel=.1,atk=.03,cut=.6,fx=0),'bass'),
# Glocken
bel=('Angeschlagene Glocke.',[e(drv=5,hard=.8,pos=.4,decay=.78,damp=.08,stiff=.65,split=7,mixb=.6,cross=.25,body=0,level=.8)],dict(rel=.65,fx=1,fxmix=.35),'bell'),
gls=('Gläserner Klang.',[e(drv=6,hard=.9,pos=.45,decay=.75,damp=.05,stiff=.55,split=12,mixb=.5,cross=.15,body=0,level=.9)],dict(rel=.6,fx=1,fxmix=.4,fxtime=.7),'bell'),
gon=('Großes schwingendes Metall.',[e(drv=4,hard=.5,pos=.41,decay=.92,damp=.15,stiff=1,split=-5,mixb=1,cross=.5,width=.9,body=2,bamt=.4,tune=-12,level=.95)],dict(rel=.8,fx=1,fxmix=.4,fxtime=.8),'bell'),
cel=('Kleine Metallplatten.',[e(drv=2,hard=.7,pos=.5,decay=.55,damp=.25,stiff=.3,tune=12,split=12,mixb=.3,body=1,bamt=.3,level=.95)],dict(rel=.4,fx=2,fxmix=.25),'bell'),
# Mallets
mar=('Holzstab mit Resonator.',[e(drv=4,hard=.75,pos=.48,decay=.24,damp=.42,stiff=.45,split=12,mixb=.25,cross=.15,body=1,bamt=.6,level=1)],dict(rel=.3,fx=2,fxmix=.2),'mallet'),
vib=('Metallstab mit Filzschlägel.',[e(drv=2,hard=.55,pos=.5,decay=.66,damp=.35,stiff=.2,split=.02,mixb=.5,body=0,level=1),e(drv=5,hard=.3,pos=.4,decay=.3,damp=.15,stiff=.6,tune=24,body=0,level=.15)],dict(rel=.45,fx=15,fxmix=.35,fxtime=.5,fxdep=1),'mallet'),
kal=('Gezupfte Metallzunge.',[e(drv=1,hard=.9,pos=.42,decay=.4,damp=.3,stiff=.35,split=19,mixb=.2,body=1,bamt=.55,level=1)],dict(rel=.35,fx=2,fxmix=.25),'mallet'),
# Trommeln
tom=('Gestimmtes Fell.',[e(drv=4,hard=.5,pos=.45,decay=.25,damp=.36,stiff=.3,split=5.2,mixb=.5,cross=.4,tune=-12,body=2,bamt=.7,level=1)],dict(rel=.3,fx=2,fxmix=.25),'drum'),
blk=('Trockener Schlag auf Holz.',[e(drv=3,hard=.9,pos=.4,decay=.1,damp=.25,stiff=.8,split=6.7,mixb=.7,cross=.3,tune=12,body=1,bamt=.7,level=1)],dict(rel=.2,fx=2,fxmix=.2),'drum'),
met=('Geräuschhaftes Metall.',[e(drv=7,noise=.9,hard=.95,pos=.2,decay=.5,damp=.05,stiff=1,split=-6.4,mixb=1,cross=.6,width=.9,tune=12,body=0,level=.8)],dict(rel=.5,fx=3,fxmix=.2),'drum'),
snr=('Fell mit Teppichgeräusch.',[e(drv=4,noise=.6,hard=.8,pos=.4,decay=.15,damp=.25,stiff=.4,split=6.1,mixb=.7,body=2,bamt=.6,level=1),e(drv=7,noise=1,hard=.95,pos=.3,decay=.12,damp=.05,stiff=1,split=-5.3,mixb=1,width=.7,tune=12,body=0,level=.6)],dict(rel=.25,fx=2,fxmix=.25),'drum'),
# Flächen
ana=('Breite Sägezahnfläche.',[e(drv=8,mode=2,noise=.04,hard=.45,decay=.45,damp=.25,split=.11,mixb=1,width=1,body=0,level=.5)],dict(atk=.45,rel=.6,cut=.64,res=.15,fx=7,fxmix=.6),'pad'),
air=('Fläche aus angeblasenen Saiten.',[e(drv=7,mode=2,noise=.3,hard=.5,decay=.85,damp=.22,split=.08,mixb=1,width=1,body=0,level=.8)],dict(atk=.45,rel=.65,cut=.72,fx=1,fxmix=.45,fxtime=.7),'pad'),
drk=('Dunkle Fläche.',[e(drv=7,mode=2,noise=.35,hard=.2,decay=.93,damp=.42,stiff=.2,split=-5,mixb=1,width=1,tune=-12,body=2,bamt=.3,level=.9)],dict(atk=.5,rel=.75,cut=.58,fx=5,fxmix=.5),'pad'),
dig=('Digitale, schillernde Fläche.',[e(drv=12,mode=2,noise=.06,hard=.5,decay=.6,damp=.2,stiff=.08,split=.09,mixb=1,width=1,body=0,level=.4)],dict(atk=.4,rel=.6,cut=.7,fx=7,fxmix=.6),'pad'),
# Bogen
str=('Gestrichene Saite.',[e(drv=8,mode=2,noise=.12,hard=.5,pos=.25,decay=.45,damp=.22,split=.05,mixb=.7,width=.6,body=1,bamt=.4,level=.55)],dict(atk=.2,rel=.25,cut=.72,vib=.25,ldel=.3,lfo=.77,fx=1,fxmix=.28),'bow'),
ens=('Streichergruppe.',[e(drv=8,mode=2,noise=.08,hard=.5,pos=.3,decay=.4,damp=.22,split=.12,mixb=1,width=1,body=2,bamt=.25,level=.45),e(drv=8,mode=2,noise=.1,hard=.4,pos=.2,decay=.45,damp=.25,tune=.07,split=-.13,mixb=1,width=1,body=0,level=.4)],dict(atk=.3,rel=.4,cut=.72,vib=.2,ldel=.35,lfo=.75,fx=1,fxmix=.35),'bow'),
# Bläser
flu=('Angeblasenes Rohr.',[e(drv=10,mode=2,noise=.3,hard=.6,pos=.5,decay=.55,damp=.25,split=.02,mixb=.4,body=0,level=.7)],dict(atk=.14,rel=.18,vib=.3,ldel=.25,lfo=.76,fx=1,fxmix=.28),'wind'),
ree=('Rohrblatt.',[e(drv=9,mode=2,noise=.1,hard=.45,pos=1,decay=.3,damp=.28,split=.02,mixb=.4,body=1,bamt=.15,level=.5)],dict(atk=.1,rel=.14,cut=.72,vib=.2,ldel=.35,lfo=.75,fx=2,fxmix=.25),'wind'),
bra=('Blechbläser.',[e(drv=8,mode=2,hard=.45,pos=.5,decay=.3,damp=.28,split=.04,mixb=.7,body=2,bamt=.2,level=.55)],dict(atk=.15,dec=.45,sus=.8,rel=.16,cut=.66,fx=2,fxmix=.25),'wind'),
# Leads
saw=('Sägezahnlead.',[e(drv=8,mode=2,hard=.8,decay=.35,damp=.12,split=.08,mixb=.9,body=0,level=.5)],dict(mono=2,porta=.15,cut=.66,res=.35,rel=.14,fx=10,fxmix=.25,fxtime=.4),'lead'),
pul=('Pulslead.',[e(drv=9,mode=2,hard=.8,decay=.35,damp=.12,split=.06,mixb=.8,body=0,level=.5)],dict(mono=2,porta=.15,cut=.64,res=.4,rel=.14,fx=11,fxmix=.25,fxtime=.4),'lead'),
fbk=('Übersteuerte Saite, die in Rückkopplung kippt.',[e(drv=0,hard=.8,pos=.15,decay=.7,damp=.2,split=.03,mixb=.5,body=0,level=.7,drive=.6)],dict(mono=2,porta=.12,rel=.18,cut=.72,fx=10,fxmix=.28,fxtime=.4),'lead'),
ply=('Kurzer Polysynth.',[e(drv=8,mode=2,hard=.7,decay=.35,damp=.15,split=.09,mixb=1,width=.8,body=0,level=.5)],dict(atk=.02,dec=.42,sus=.35,rel=.25,cut=.66,res=.25,fx=6,fxmix=.45),'lead'),
# Stimmen
vox=('Gesungener Vokal.',[e(drv=13,mode=2,noise=.06,hard=.6,decay=.38,damp=.2,split=.08,mixb=.9,width=.9,body=0,level=.5)],dict(atk=.28,rel=.35,vib=.2,ldel=.3,lfo=.74,fx=1,fxmix=.4),'vox'),
# Rhythmus
trm=('Wiederholt sich, solange die Taste gedrückt ist.',[e(drv=0,mode=1,rate=.6,hard=.75,pos=.2,decay=.45,damp=.18,split=.07,mixb=.9,body=1,bamt=.4,level=.7)],dict(rel=.25,fx=11,fxmix=.3,fxtime=.35),'rhy'),
# Effekt
noi=('Geräusch mit Resonanz.',[e(drv=7,mode=2,noise=.8,hard=.7,decay=.45,damp=.15,stiff=.3,split=-6.3,mixb=1,width=1,body=0,level=.7)],dict(atk=.35,rel=.6,cut=.7,fx=5,fxmix=.45),'fx'),
ind=('Schabendes Metall.',[e(drv=12,mode=2,noise=.25,hard=.7,decay=.85,damp=.08,stiff=.8,split=-6.3,mixb=1,cross=.5,width=1,tune=-12,body=0,level=.4,fb=.15)],dict(atk=.3,rel=.7,fx=5,fxmix=.5),'fx'),
)
