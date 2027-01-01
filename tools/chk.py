from sw import *
import time
def pitch(x,f0,sr=44100):
    x=x[4000:4000+sr]*np.hanning(sr);t=np.arange(sr)/sr;c=np.arange(-40,41);return int(c[np.argmax([abs(np.sum(x*np.exp(-2j*np.pi*f0*2**(k/1200)*t))) for k in c])])
b=dict(e1_mixb=0,e1_split=0,e1_body=0,fx=0,e1_decay=.8)
for st in(0,1):print('cent',st,[pitch(render(make({**b,'e1_stiff':st}),[(0,n,.8)],1.2)[0][0],440*2**((n-69)/12)) for n in(28,45,60,76,90,103)])
ch=[(0,n,.9) for n in(40,47,52,56,59,64,68,71)]+[(3,n,0) for n in(40,47,52,56,59,64,68,71)]
def t(nm,d):
    s=time.time();o,c=render(make(d),ch,6);print('%-16s pk %.2f rms %.3f tail %.4f voices %d cpu %.1f%% %s'%(nm,abs(o).max(),o[:,:130000].std(),abs(o[:,-4000:]).max(),c,(time.time()-s)/6*100,'' if np.isfinite(o).all() else 'NAN'))
for d in range(14):
  for m in range(3):t(f'drv{d} mode{m}',dict(e1_drv=d,e1_mode=m,fx=0))
for f in range(16):t(f'fx{f}',dict(fx=f,fxmix=1,fxtime=1,fxdep=1))
t('feedback',dict(e1_fb=1,fx=0));t('fb stiff b',dict(e1_fb=1,e1_stiff=1,e1_cross=1,e1_damp=0,fx=0));t('drive',dict(e1_drive=1));t('4 els',dict(els=3,**{f'e{k}_mode':2 for k in(1,2,3,4)}))
t('mono porta',dict(mono=2,porta=.5,e1_mode=2));t('scene/mods',dict(scene=1,s3_c1=1,r1_1d=18,r1_1a=-1,s3_c2=1,r2_1d=12,r2_1a=1,vib=1,r12_1d=15,r12_1a=1))
