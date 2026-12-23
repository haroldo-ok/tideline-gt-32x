import subprocess,numpy as np,bisect,sys
s=[l.split() for l in subprocess.check_output(['/opt/toolchains/sega/sh-elf/bin/sh-elf-nm','-n','obj/game.elf'],text=True).splitlines()]
s=[(int(a,16),n) for a,t,n in s if t in 'tTdDrR'];A=[x[0] for x in s]
d=np.fromfile('obj/prof.bin',np.uint32);R=d[:2*0x40000].reshape(2,-1);O=d[2*0x40000:].reshape(2,-1)
for c in (0,1):
    t={};tot=int(R[c].sum())+int(O[c].sum())
    for base,h in((0x6000000,R[c]),(0x2000000,O[c])):
        for i in np.nonzero(h)[0]:
            k=s[bisect.bisect_right(A,base+int(i))-1][1];t[k]=t.get(k,0)+int(h[i])
    print('master' if c==0 else 'slave',' '.join(f'{k}:{100*v/tot:.1f}%' for k,v in sorted(t.items(),key=lambda x:-x[1])[:14]))
