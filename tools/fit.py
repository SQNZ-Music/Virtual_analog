from sw import *
import scipy.io.wavfile as W, scipy.signal as S, sys, json
rng=np.random.default_rng(3);ED=np.geomspace(45,11000,28)
def feat(x,sr=44100):
    f,t,Z=S.stft(x,sr,nperseg=4096,noverlap=2048);P=(abs(Z)**2);p=P.mean(0).mean(-1)+1e-13
    i=np.digitize(f,ED);b=np.array([p[i==k].mean() if (i==k).any() else np.nan for k in range(1,28)]);b=np.where(np.isnan(b),1e-13,b)
    fl=np.array([np.log(p[(f>a)&(f<c)]).mean()-np.log(p[(f>a)&(f<c)].mean()) for a,c in((150,600),(600,2000),(2000,5000),(5000,10000))])*4.34
    m=x.mean(0);e=np.sqrt(S.fftconvolve(m**2,np.ones(2205)/2205,'same'))[2205:-2205:441];cv=e.std()/e.mean()
    B=10*np.log10(b);return B-np.sort(B)[-8:].mean(),fl,np.corrcoef(x)[0,1],cv
def err(a,b):return np.sqrt(np.mean(np.clip(a[0]-b[0],-30,30)**2))+.35*np.abs(a[1]-b[1]).mean()+6*abs(a[2]-b[2])+4*abs(a[3]-b[3])
def seq(ch,T,rep,ln):return [e for k in range(int(T/rep)) for j,n in enumerate(ch) for e in((k*rep+j*.01,n,.8),(k*rep+ln,n,0))]
arp=[x for k,n in enumerate([45,57,60,64,69,64,60,57]*3) for x in((k*.17,n,.8),(k*.17+.3,n,0))]
J={'Guitarra':(12.2,4,arp,dict(e1_drv=1,e1_mode=0,e1_decay=.55,rel=.15,fx=2,fxmix=.1),'hard pos decay damp stiff split mixb cross width bamt'.split()),
 'WaterBell':(9,5,[(0,n,.7) for n in(31,43,50,57,59,60)],dict(e1_drv=7,e1_mode=2,e1_noise=.2,e1_decay=.85,rel=.6,fx=1,fxmix=.4),'hard noise pos decay damp stiff split mixb cross width bamt'.split()),
 'SpacePorta':(5.5,5,[(0,n,.7) for n in(34,41,46,53,55,58)],dict(e1_drv=8,e1_mode=2,e1_noise=.2,e1_decay=.8,rel=.7,fx=1,fxmix=.4),'hard noise pos decay damp stiff split mixb cross width bamt'.split()),
 'NoisyKing':(30,5,seq((28,40,47,52),5,.5,.35),dict(e1_drv=7,e1_mode=2,e1_noise=.5,e1_decay=.6,rel=.3,fx=2,fxmix=.2),'hard noise pos decay damp stiff split mixb cross width bamt'.split())}
G=['cut','res','shape','fxmix','atk','eq1','eq2','eq3','eq4'];out={}
for nm,(t0,T,ev,base,el) in J.items():
    sr,x=W.read(f'wav/{nm}.wav');tgt=feat(x[int(t0*sr):int((t0+T)*sr)].T/32768.)
    keys=['e1_'+k for k in el]+(G if nm!='Guitarra' else [g for g in G if g!='atk']);cur={k:float(DEF[idx(k)]) for k in keys};cur.update({k:v for k,v in base.items()});cur.setdefault('vol',.6);cur['vol']=.55
    def sc(d):
        o,_=render(make(d),ev,T)
        if o.std()<1e-4 or not np.isfinite(o).all():return 99
        return err(feat(o),tgt)
    best=first=sc(cur);sg=.35
    for it in range(420):
        c=dict(cur)
        if it%40==7:c['e1_drv']=int(rng.choice([0,1,2,3] if nm=='Guitarra' else [7,8,9,11,12,13]));c['fx']=int(rng.integers(1,6))
        for k in rng.choice(keys,rng.integers(1,5),replace=False):
            if k=='e1_split':c[k]=float(rng.choice([rng.normal(0,.15),rng.choice([-12,-5,7,12])+rng.normal(0,.05)],p=[.7,.3]))
            elif k[:2]=='eq':c[k]=float(np.clip(c[k]+rng.normal(0,sg*12),-9,9))
            elif k=='atk':c[k]=float(np.clip(c[k]+rng.normal(0,sg),0,.45))
            else:c[k]=float(np.clip(c[k]+rng.normal(0,sg),0,1))
        e=sc(c)
        if e<best:best,cur=e,c
        sg=.35*(1-it/480)
    a=feat(render(make(cur),ev,T)[0]);print(nm,'Fehler %.1f -> %.1f'%(first,best),'Spektrum dB rms %.1f'%np.sqrt(np.mean((a[0]-tgt[0])**2)),'corr %.2f/%.2f'%(a[2],tgt[2]),{k:round(v,2) for k,v in cur.items()},flush=True);out[nm]=cur
json.dump(out,open('tools/fit.json','w'))
