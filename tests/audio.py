# what is in the recording? loudness, stereo balance, clipping, strongest notes
import numpy as np,sys
N='C C# D D# E F F# G G# A A# B'.split()
for f in sys.argv[1:]:
    a=np.fromfile(f,np.int16).reshape(-1,2).astype(float);sr=44100;m=a.mean(1)
    print(f.split('/')[-1],f'{len(a)/sr:.1f}s rmsL {a[:,0].std():.0f} rmsR {a[:,1].std():.0f} peak {abs(a).max():.0f} dc {m.mean():.0f} clipped {np.mean(abs(a)>32700)*100:.2f}%')
    for t in np.arange(.5,min(len(m)/sr-1,8),1.0):
        w=m[int(t*sr):int(t*sr)+8192];S=abs(np.fft.rfft(w*np.hanning(8192)));fr=np.fft.rfftfreq(8192,1/sr);o=[]
        S[fr<50]=0
        for _ in range(5):
            i=S.argmax();n=12*np.log2(fr[i]/440)+69;o.append(f'{N[round(n)%12]}{round(n)//12-1}({fr[i]:.0f})');S[max(0,i-6):i+7]=0
        print(f'  t={t:.1f}',' '.join(o))
