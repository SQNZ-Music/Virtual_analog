#include "../src/Engine.hpp"
#include <cstring>
extern "C" { int pcount(){return P_COUNT;} int psym(const char*s){for(int i=0;i<P_COUNT;i++)if(params()[i].sym==s)return i;return -1;} float pdef(int i){return params()[i].def;}
// ev: triples time(s), note, vel(0=off)
int render(const float*v,const float*ev,int nev,double sr,float*L,float*R,int N){Engine e(sr);std::memcpy(e.v,v,sizeof e.v);e.snap();int p=0;for(int i=0;i<=nev;i++){int t=i<nev?int(ev[i*3]*sr):N;if(t>N)t=N;if(t>p){e.render(L+p,R+p,t-p);p=t;}if(i<nev){int n=ev[i*3+1];if(ev[i*3+2]>0)e.noteOn(n,ev[i*3+2]);else e.noteOff(n);}}return e.count();}
int npre(){return presets().size();} const char*pname(int i){return presets()[i].name;} float pval(int p,int i){return presetValue(p,i);} }
