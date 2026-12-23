# follows the engine's note through a recording: base frequency over time, by harmonic sums and a smooth path
import wave,numpy as np
SR=44100
def load(p):
    w=wave.open(p); c=w.getnchannels(); a=np.frombuffer(w.readframes(w.getnframes()),'<i2').astype(np.float32).reshape(-1,c)/32768
    m=a.mean(1); return m if abs(m).max()>.3*abs(a).max() else a[:,0]
def track(x,lo,hi,W=4096,hop=512,H=12,slew=.035):
    n=max(1,(len(x)-W)//hop); win=np.hanning(W); N=4*W
    M=np.empty((n,N//2+1),np.float32)
    for i in range(n): M[i]=np.abs(np.fft.rfft(x[i*hop:i*hop+W]*win,N))
    L=np.log(M+1e-4*M.max(1,keepdims=True)+1e-9); # flatten the spectrum: only the lines count
    k=int(90/(SR/N)); c=np.cumsum(np.pad(L,((0,0),(k,k)),'edge'),1); L=L[:,:]-( (c[:,2*k:]-c[:,:-2*k])/(2*k))[:,:L.shape[1]]
    B=np.exp(np.arange(np.log(lo),np.log(hi),.008)); sc=np.zeros((n,len(B)),np.float32)
    for h in range(1,H+1):
        f=B*h/(SR/N); i0=np.clip(f.astype(int),0,L.shape[1]-2); u=f-i0; g=np.clip((B*(h+.5))/(SR/N),0,L.shape[1]-2).astype(int)
        w=1/np.sqrt(h); sc+=w*(L[:,i0]*(1-u)+L[:,i0+1]*u)-.5*w*L[:,g]
    R=max(1,int(slew/.008)); D=sc[0].copy(); P=np.zeros((n,len(B)),np.int16)
    pen=.18*np.abs(np.arange(-R,R+1))
    for i in range(1,n):
        c=np.full((2*R+1,len(B)),-1e9,np.float32)
        for j,d in enumerate(range(-R,R+1)):
            if d<0: c[j,-d:]=D[:d]-pen[j]
            elif d>0: c[j,:-d]=D[d:]-pen[j]
            else: c[j]=D
        b=c.argmax(0); P[i]=b-R; D=c[b,np.arange(len(B))]+sc[i]
    p=np.empty(n,int); p[-1]=D.argmax()
    for i in range(n-1,0,-1): p[i-1]=p[i]+P[i][p[i]]
    return (np.arange(n)*hop+W/2)/SR,B[p],sc[np.arange(n),p]
