# Writes the size and the SHA-256 of the packs into the source, so that the game knows the right ones.   python pack_sums.py <data folder> <gridlock_packs.inc>
import sys,os,hashlib
with open(sys.argv[2],'w',newline='\n') as f:
    for n in ('voices.gpk','sounds.gpk'):
        p=os.path.join(sys.argv[1],n); b=open(p,'rb').read() if os.path.exists(p) else b''
        f.write('{"%s", %dull, "%s"},\n'%(n,len(b),hashlib.sha256(b).hexdigest())); print(n,len(b))
