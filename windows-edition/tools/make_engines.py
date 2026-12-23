# Cuts the recordings of engines and thunder into the clips the game plays: loops of a steady note at several speeds, starts and stops.
#   python make_engines.py <folder with the decoded wav files> <work folder>      then: make_pack list.txt sounds.gpk
# Recordings: freesound.org, all CC0; the numbers are theirs. rel = speed of the engine, 1 = idling.
import sys,os,wave,numpy as np
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from track import track,load,SR
RAW,OUT=sys.argv[1],sys.argv[2]; os.makedirs(OUT,exist_ok=True); LIST=[]
def filt(x,lo=22.,hi=None):
    X=np.fft.rfft(x); f=np.fft.rfftfreq(len(x),1/SR); g=1/np.sqrt(1+(lo/np.maximum(f,1e-3))**8)
    if hi: g=g/np.sqrt(1+(f/hi)**8)
    return np.fft.irfft(X*g,len(x)).astype(np.float32)
def save(name,x,a=0.,b=0.,peak=None,rms=None,sr=SR):
    if rms: x=x*rms/np.sqrt((x*x).mean())
    if peak or abs(x).max()>.98: x=x*(peak or .97)/abs(x).max()
    p=f'{OUT}/{name}.wav'; w=wave.open(p,'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(sr); w.writeframes((np.clip(x,-1,1)*32767).astype('<i2').tobytes()); w.close(); LIST.append(f'{name}\t{p}\t{a:.4f}\t{b:.4f}')
def loop(x,period,fade=.09):               # makes it run round without a seam: the end is where the sound is most like the beginning
    n=len(x); F=int(min(fade*SR,n*.22)); ref=x[:F]; best=(-9,n-F); step=1
    for e in range(int(n*.62),n-F,step*3):
        s=x[e:e+F]; c=float((s*ref).sum()/np.sqrt((s*s).sum()*(ref*ref).sum()+1e-9))
        if c>best[0]: best=(c,e)
    for e in range(max(int(n*.6),best[1]-3),min(n-F,best[1]+4)):
        s=x[e:e+F]; c=float((s*ref).sum()/np.sqrt((s*s).sum()*(ref*ref).sum()+1e-9))
        if c>best[0]: best=(c,e)
    c,e=best; u=np.linspace(0,1,F,dtype=np.float32); k=max(0.,c); g=np.sqrt(u*u+(1-u)**2+2*u*(1-u)*k); o=x[:e].copy(); o[:F]=(x[:F]*u+x[e:e+F]*(1-u))/g; return o,c
def steady(x,t,f,want):                    # the same sound at one speed throughout
    n=len(x); fs=np.interp(np.arange(n)/SR,t,f); ph=np.concatenate([[0],np.cumsum(fs)[:-1]])/SR; m=int(ph[-1]/want*SR); return np.interp(np.arange(m)/SR*want,ph,x).astype(np.float32)
def extend(x,secs,seed=1):                  # more of the same: pieces from anywhere in it, joined where they fit best
    r=np.random.default_rng(seed); n=len(x); F=int(min(.05*SR,n*.2)); o=x.copy(); G=int(n*.55)
    while len(o)<secs*SR:
        t=o[-F:]; p0=int(r.integers(0,max(1,n-G-F))); best=(-9,p0)
        for p in range(p0,min(n-G,p0+int(SR/22)),2):
            s=x[p:p+F]; c=float((s*t).sum()/np.sqrt((s*s).sum()*(t*t).sum()+1e-9))
            if c>best[0]: best=(c,p)
        c,p=best; u=np.linspace(0,1,F,dtype=np.float32); g=np.sqrt(u*u+(1-u)**2+2*u*(1-u)*max(0.,c)); o=np.concatenate([o[:-F],(t*(1-u)+x[p:p+F]*u)/g,x[p+F:p+G]])
    return o
def shape(x):                              # the smooth outline of its spectrum
    X=np.abs(np.fft.rfft(x))+1e-6; f=np.fft.rfftfreq(len(x),1/SR); g=np.geomspace(20,20000,90); c=np.concatenate([[0],np.cumsum(X*X)]); a=np.searchsorted(f,g/1.19); b=np.maximum(a+1,np.searchsorted(f,g*1.19)); return g,.5*np.log((c[b]-c[a])/(b-a)+1e-12)
def faster(x,by,keep=.72):                 # the same engine turning quicker: the note goes up, the box and the pipe it rings in stay as they are
    n=int(len(x)/by); y=np.interp(np.arange(n)*by,np.arange(len(x)),x).astype(np.float32); g,a=shape(x); g,b=shape(y); f=np.fft.rfftfreq(n,1/SR); d=np.interp(np.log(np.maximum(f,20)),np.log(g),np.clip(a-b,-3,3)); return np.fft.irfft(np.fft.rfft(y)*np.exp(d*keep),n).astype(np.float32)
def engine(name,segs,rels,high=()):                # segs: file, from, to, lowest and highest note, note at idle
    T=[]
    for f,a,b,lo,hi,idle in segs:
        x=filt(load(f'{RAW}/{f}.wav')[int(a*SR):int(b*SR)]); t,n,s=track(x,lo,hi,slew=.05); k=np.hanning(9); k/=k.sum(); n=np.convolve(np.pad(n,4,'edge'),k,'valid'); T.append((x,t,n/idle))
    done=[]
    for R in rels:
        best=None
        for x,t,r in T:
            for i in range(0,len(t),4):
                if abs(np.log(r[i]/R))>.05: continue
                a=b=i
                while a>0 and abs(np.log(r[a-1]/R))<(.05 if R<1.15 else .13) and t[i]-t[a]<(2.4 if R<1.15 else .75): a-=1
                while b<len(t)-1 and abs(np.log(r[b+1]/R))<(.05 if R<1.15 else .13) and t[b]-t[i]<(2.4 if R<1.15 else .75): b+=1
                d=t[b]-t[a]
                if best is None or d>best[0]: best=(d,x,t,r,a,b)
        if best is None or best[0]<.16: print(f'  {name} {R}: nothing ({0 if best is None else best[0]:.2f})'); continue
        d,x,t,r,a,b=best; i0,i1=int(max(0,t[a]-.045)*SR),int((t[b]+.045)*SR); y=x[i0:i1]
        if R>=1.15: y=steady(y,t[a:b+1]-i0/SR,r[a:b+1],R)
        env=np.sqrt(np.convolve(y*y,np.ones(4410)/4410,'same')+1e-9); y=y*np.clip(np.median(env)/env,.4,2.5)**.7       # an even height
        if len(y)<1.5*SR: y=extend(y,1.7)
        last=(R,y); o,c=loop(y,0); save(f'{name}_{len(done)}',o,R,rms=.17); done.append((R,len(o)/SR,c))
    for R in high:
        y=faster(extend(last[1],1.7*R/last[0],int(R*100)),R/last[0]); o,c=loop(y,0); save(f'{name}_{len(done)}',o,R,rms=.17); done.append((R,len(o)/SR,c))
    print(name,' '.join(f'{R:.2f}:{l:.2f}s/{c:.2f}' for R,l,c in done))
def cut(name,f,a,b,catch=0.,peak=.85,fi=.004,fo=.12,hi=None):
    x=filt(load(f'{RAW}/{f}.wav')[int(a*SR):int(b*SR)],hi=hi); n,m=int(fi*SR),int(fo*SR); x[:n]*=np.linspace(0,1,n); x[-m:]*=np.linspace(1,0,m)**2; save(name,x,catch,0,peak=peak)
exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'engines.txt')).read())
open(f'{OUT}/list.txt','w').write('\n'.join(LIST)+'\n')
