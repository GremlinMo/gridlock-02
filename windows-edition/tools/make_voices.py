# Records every line with the Kokoro-82M voices (Apache 2.0, hexgrad), run by sherpa-onnx. Nothing leaves the computer.
#   python make_voices.py <model folder> <lines.tsv> <work folder> -1 1          first: mixes the voices and completes the dictionary
#   python make_voices.py <model folder> <lines.tsv> <work folder> <part> <parts> [only this voice]
import sys,os,re,wave,time,numpy as np
M,LINES,OUT,PART,PARTS=sys.argv[1],sys.argv[2],sys.argv[3],int(sys.argv[4]),int(sys.argv[5]); ONLY=sys.argv[6:]
# af: 0 alloy 1 aoede 2 bella 3 heart 4 jessica 5 kore 6 nicole 7 nova 8 river 9 sarah 10 sky  am: 11 adam 12 echo 13 eric 14 fenrir 15 liam 16 michael 17 onyx 18 puck  bf: 20 alice 21 emma 22 isabella 23 lily  bm: 24 daniel 25 fable 26 george 27 lewis
CAST={'m0':({12:1},1.02),'m1':({14:.6,13:.4},1.0),'m2':({11:.55,12:.45},1.03),'f0':({3:.75,7:.25},1.0),'f1':({7:.6,10:.4},1.03),'f2':({0:.6,9:.4},1.02),
  'you':({18:.55,12:.45},1.0),'mina':({7:.5,3:.5},1.04),'murray':({16:.5,13:.5},.96),'lorraine':({0:.6,9:.4},.97),'mo':({11:.5,14:.5},1.06),'vic':({25:.5,13:.5},1.06),'chip':({15:.25,12:.35,18:.4},1.0),
  'lott':({26:1},1.0),'bea':({21:1},.92),'dot':({20:.6,22:.4},.95),'fay':({23:.6,21:.4},.97),'fare':({12:.5,14:.5},1.04),'dispatch':({9:.5,7:.5},1.05),'radio':({9:.5,7:.5},1.05),'air 4':({14:.5,12:.5},1.06),
  'driver':({13:.6,14:.4},1.05),'rival':({12:.6,18:.4},1.03),'no questions':({17:.5,13:.5},.97),'lawyer':({24:.6,13:.4},1.02),'doctor':({8:.6,0:.4},1.0)}
STREET=['m0','m1','m2','f0','f1','f2']; SRATE=18000
NAMES=list(CAST)
FIX={"y'know":"you know","'em":"em","'scuse":"scuse","fuhgeddaboudit":"fuh-get about it","mommyyy":"mommy","outta":"outta","offa":"off a","'bout":"bout","mph":"miles an hour","av":"avenue","ny":"New York","d'you":"do you","knish":"kuh-nish","rd":"road"}
KEEP={'NYC','TV','NYPD','BMX','DJ','FM','ID','I','A','DVD','CD','SUV','MTA','PS','EMS','VHS','VCR','US','OK','NJ','GT'}
OWN={'ay':'ˈ A','bea':'b ˈ i','bmx':'b ˌ i ɛ m ˈ ɛ k s','tv':'t ˌ i v ˈ i','gt':'ʤ ˌ i t ˈ i','bijan':'b i ʒ ˈ ɑ n','metrocard':'m ˈ ɛ t ɹ O k ˌ ɑ ɹ d','linda':'l ˈ ɪ n d ə','lott':'l ˈ ɑ t','shh':'ʃ ʃ','fuh':'f ə','kuh':'k ə','nish':'n ˈ ɪ ʃ','potholes':'p ˈ ɑ t h ˌ O l z',"c'mere":'k ə m ˈ ɪ ɹ',
     'turnpike':'t ˈ ɜ ɹ n p ˌ I k','booters':'b ˈ u ɾ ə ɹ z','limo':'l ˈ ɪ m O','nypd':'ˌ ɛ n w ˌ I p ˌ i d ˈ i','nyc':'ˌ ɛ n w ˌ I s ˈ i','donuts':'d ˈ O n ˌ ʌ t s','dvd':'d ˌ i v ˌ i d ˈ i','mta':'ˌ ɛ m t ˌ i ˈ A','suv':'ˌ ɛ s j ˌ u v ˈ i','vhs':'v ˌ i ˌ A ʧ ˈ ɛ s','nj':'n u ʤ ˈ ɜ ɹ z i',
     'dj':'d ˈ i ʤ ˌ A','fm':'ˌ ɛ f ˈ ɛ m','id':'ˌ I d ˈ i','cd':'s ˌ i d ˈ i','ps':'p ˌ i ˈ ɛ s','ems':'ˌ i ˌ ɛ m ˈ ɛ s'}
ONES='zero one two three four five six seven eight nine ten eleven twelve thirteen fourteen fifteen sixteen seventeen eighteen nineteen'.split(); TENS='x x twenty thirty forty fifty sixty seventy eighty ninety'.split()
def count(n):
    if n<20: return ONES[n]
    if n<100: return TENS[n//10]+(' '+ONES[n%10] if n%10 else '')
    if n<1000: return ONES[n//100]+' hundred'+(' '+count(n%100) if n%100 else '')
    return count(n//1000)+' thousand'+(' '+count(n%1000) if n%1000 else '')
def nth(n):
    w=count(n).split(); l=w[-1]; w[-1]={'one':'first','two':'second','three':'third','five':'fifth','eight':'eighth','nine':'ninth','twelve':'twelfth'}.get(l) or (l[:-1]+'ieth' if l.endswith('y') else l+'th'); return ' '.join(w)
def number(m):
    n=int(m.group(1))
    if m.group(2): return nth(n)
    if 1900<=n<2000: return count(n//100)+' '+count(n%100)
    return count(n)
G={}                                       # the dictionary: word -> sounds
def learn(words):                          # inflected forms and names it does not have, made from what it has
    new={}
    def s_(p): l=p.split()[-1]; return p+(' ᵻ z' if l in 's z ʃ ʒ ʧ ʤ'.split() else ' s' if l in 'p t k f θ'.split() else ' z')
    def d_(p): l=p.split()[-1]; return p[:-1]+'ɾ ᵻ d' if l=='t' else p+(' ᵻ d' if l=='d' else ' t' if l in 'p k f θ s ʃ ʧ'.split() else ' d')
    def form(w):
        if w in OWN: return OWN[w]
        if w in new or w in G: return new.get(w) or G[w]
        for e,f in (("'s",s_),("s'",s_),("'ll",lambda p:p+' ə l'),("'d",lambda p:p+(' ə d' if p.split()[-1] in 'td' else ' d')),("'ve",lambda p:p+' ə v'),("'re",lambda p:p+' ə ɹ')):
            if w.endswith(e) and len(w)>len(e):
                b=form(w[:-len(e)])
                if b: return f(b)
        for e,b,f in (('ies','y',s_),('es','e',s_),('s','',s_),('es','',s_),('ied','y',d_),('ed','e',d_),('ed','',d_),('ing','',lambda p:p+' ɪ ŋ'),('ing','e',lambda p:p+' ɪ ŋ'),('er','',lambda p:p+' ə ɹ'),('er','e',lambda p:p+' ə ɹ')):
            if w.endswith(e) and len(w)>len(e)+1 and G.get(w[:-len(e)]+b): return f(G[w[:-len(e)]+b])
    miss=[]
    for w in sorted(words):
        if w in G and w not in OWN: continue
        p=form(w)
        if p: new[w]=p
        else: miss.append(w)
    return new,miss
def spoken(s):
    s=s.replace('--',', ').replace('…','...').replace('*','').replace('’',"'")
    s=re.sub(r"(^|[\s(])'(?!em\b|bout\b|scuse\b)(?=[A-Za-z])",r'\1',s); s=re.sub(r"(?<=[A-Za-z0-9,.!?])'(?=$|[\s,.!?])(?<!in')",'',s)      # quotation marks
    s=re.sub(r'\$([\d,]+(?:\.\d\d)?)',lambda m:m.group(1).replace(',','')+' dollars',s); s=re.sub(r'(\d),(\d{3})',r'\1\2',s); s=s.replace('911','nine one one').replace('&',' and ')
    s=re.sub(r'(\d+):(\d\d)',lambda m:count(int(m.group(1)))+' '+(count(int(m.group(2))) if int(m.group(2)) else "o'clock"),s); s=re.sub(r'\b(\d+)(st|nd|rd|th|)\b',number,s)
    def w(m):
        x=m.group(0)
        if x in KEEP: return 'okay' if x=='OK' else x
        low=x.lower(); low=re.sub(r"([a-z])\1{2,}",r'\1',low)
        if low in FIX: r=FIX[low]
        elif len(low)>3 and low.endswith("in'"): r=low[:-1]+"g"
        else: r=low
        return r[0].upper()+r[1:] if x[0].isupper() and r[0].islower() else r
    s=re.sub(r"'?[A-Za-z][A-Za-z']*",w,s); s=re.sub(r'"','',s); s=re.sub(r'\s+([,.!?])',r'\1',s); s=re.sub(r',\s*([.!?])',r'\1',s); s=re.sub(r'\s+',' ',s).strip(' ,'); return s if re.search(r'[.!?]$',s) else s+'.'
def key(who,text):
    h=1469598103934665603
    for b in (who+'|'+text).encode('utf-8'): h=((h^b)*1099511628211)&0xffffffffffffffff
    return h
def tidy(x,sr,shout):
    x=x-x.mean(); X=np.fft.rfft(x); f=np.fft.rfftfreq(len(x),1/sr); x=np.fft.irfft(X/np.sqrt(1+(75/np.maximum(f,1))**6),len(x))
    e=np.sqrt(np.convolve(x*x,np.ones(240)/240,'same')); on=np.where(e>max(.004,e.max()*.018))[0]
    if len(on)<200: return None
    a,b=max(0,on[0]-int(.05*sr)),min(len(x),on[-1]+int(.10*sr)); x=x[a:b]; e=e[a:b]
    env=np.convolve(e,np.hanning(1201)/600,'same')+1e-5; x=x*(np.maximum(env,.01)/.1)**(-.26 if shout else -.12)       # quiet and loud syllables closer together: a street is no quiet room
    v=abs(x)>.01; x=x*(.17/np.sqrt((x[v]**2).mean())); x=.95*np.tanh(x/.95); n=int(.012*sr); x[:n]*=np.linspace(0,1,n); x[-n*3:]*=np.linspace(1,0,n*3); return x
def down(x,a,b):
    n=int(len(x)*b/a); X=np.fft.rfft(x); k=n//2+1; Y=np.zeros(k,complex); m=min(k,len(X)); Y[:m]=X[:m]; t=max(1,int(k*.04)); Y[k-t:]*=np.linspace(1,0,t); return np.fft.irfft(Y,n)*n/len(x)
if __name__=='__main__':
    for l in open(M+'/lexicon-us-en.txt',encoding='utf-8'):
        a=l.rstrip('\n').split(None,1)
        if len(a)==2: G.setdefault(a[0],a[1])
    os.makedirs(OUT,exist_ok=True); vb=OUT+'/voices.bin'; lx=OUT+'/words.txt'
    if PART<0:
        v=np.fromfile(M+'/voices.bin','<f4').reshape(-1,510*256); o=v.copy()
        for i,n in enumerate(NAMES): o[28+i]=sum(w*v[k] for k,w in CAST[n][0].items())
        o.tofile(vb); L=[l.rstrip('\n').split('\t') for l in open(LINES,encoding='utf-8')]; W={}
        for w,t in L:
            for x in re.findall(r"[^\s,.!?;:()\"-]+",spoken(t)): W.setdefault(x.lower(),t)
        new,miss=learn(W); print(len(new),'words added:',' '.join(new)); print('unknown:',{w:W[w] for w in miss})
        with open(lx,'w',encoding='utf-8',newline='\n') as f: f.write(''.join(f'{w} {p}\n' for w,p in new.items())+open(M+'/lexicon-us-en.txt',encoding='utf-8').read())
        sys.exit()
    import sherpa_onnx
    J=[]
    for l in open(LINES,encoding='utf-8'):
        w,t=l.rstrip('\n').split('\t'); J+=[(q,t) for q in (STREET if w=='street' else [w])]
    if PART==0 and not ONLY:
        with open(OUT+'/list.txt','w') as f: f.write(''.join(f'#{key(w,t):016x}\t{OUT}/{key(w,t):016x}.wav\n' for w,t in J))
        with open(OUT+'/index.tsv','w',encoding='utf-8') as f: f.write(''.join(f'{key(w,t):016x}\t{w}\t{spoken(t)}\t{t}\n' for w,t in J))
    J=[j for j in J if not ONLY or j[0] in ONLY]
    k=sherpa_onnx.OfflineTtsKokoroModelConfig(model=M+'/model.onnx',voices=vb,tokens=M+'/tokens.txt',data_dir=M+'/espeak-ng-data',dict_dir='',lexicon=lx)
    tts=sherpa_onnx.OfflineTts(sherpa_onnx.OfflineTtsConfig(model=sherpa_onnx.OfflineTtsModelConfig(kokoro=k,num_threads=3,provider='cpu'),max_num_sentences=1)); t0=time.time(); d=0; n=0; none=[]
    for i,(w,t) in enumerate(J):
        if i%PARTS!=PART: continue
        p=f'{OUT}/{key(w,t):016x}.wav'
        if os.path.exists(p): continue
        up=sum(c.isupper() for c in t); al=sum(c.isalpha() for c in t); shout=(al>3 and up*2>al) or t.count('!')>1
        g=tts.generate(spoken(t),sid=28+NAMES.index(w),speed=CAST[w][1]*(1.05 if shout else 1)); x=np.array(g.samples,np.float64); x=tidy(x,g.sample_rate,shout) if len(x) else None
        if x is None: none.append((w,t)); continue
        sr=g.sample_rate
        if w in STREET: x=down(x,sr,SRATE); sr=SRATE
        o=wave.open(p+'.part','wb'); o.setparams((1,2,sr,0,'NONE','')); o.writeframes((np.clip(x,-1,1)*32767).astype('<i2').tobytes()); o.close(); os.replace(p+'.part',p); d+=len(x)/sr; n+=1
    print(f'part {PART}: {n} lines, {d:.0f} s in {time.time()-t0:.0f} s; nothing for {none}')
