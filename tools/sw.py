import os,ctypes as C,numpy as np
l=C.CDLL(os.path.join(os.path.dirname(os.path.abspath(__file__)),'lib.so'));l.pdef.restype=C.c_float;l.pval.restype=C.c_float;l.pname.restype=C.c_char_p;N=l.pcount();FP=C.POINTER(C.c_float)
idx=lambda s:(lambda i:(i if i>=0 else 1/0))(l.psym(s.encode()))
DEF=np.array([l.pdef(i) for i in range(N)],np.float32)
def make(d,b=None):
    v=(DEF if b is None else b).copy()
    for k,x in d.items():v[idx(k)]=x
    return v
pre=lambda p:np.array([l.pval(p,i) for i in range(N)],np.float32)
def render(v,ev,dur,sr=44100):
    ev=np.array(sorted(ev),np.float32).ravel();n=int(dur*sr);L=np.zeros(n,np.float32);R=np.zeros(n,np.float32);v=np.ascontiguousarray(v,np.float32)
    c=l.render(v.ctypes.data_as(FP),ev.ctypes.data_as(FP),len(ev)//3,C.c_double(sr),L.ctypes.data_as(FP),R.ctypes.data_as(FP),n);return np.stack([L,R]),c
