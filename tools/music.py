# original tunes, rendered to a per-frame SN76489 register log.  60 fps
# channel 0 lead, 1 bass, 2 harmony (muted in play: the engine owns it), 3 drums
N={'C':0,'D':2,'E':4,'F':5,'G':7,'A':9,'B':11}
def note(s):
    k=N[s[0]];i=1
    if s[1]=='#':k+=1;i=2
    if s[1]=='b':k-=1;i=2
    return k+12*int(s[i])
def per(n):return max(1,min(1023,round(3579545/32/(440*2**((n-57)/12)))))   # A4 = 57
def song(step,lead,chords,drum,swing=0,bassp='x.xx.xx.',loop=True):
    """lead: list of (note|None, sixteenths); chords: per bar (root, third, fifth)"""
    T=sum(l for _,l in lead);bars=T//16;assert T==bars*16==len(chords)*16,(T,len(chords)*16)
    fr=T*step;lp=[None]*fr;t=0
    for n,l in lead:
        if n:
            for f in range(l*step):lp[t+f]=(note(n),f,l*step)
        t+=l*step
    out=[];st={}
    for f in range(fr):
        s=f//step;o=f%step;bar=s//16;q=s%16;ch=[note(x) for x in chords[bar]];ev=[]
        def tone(c,p,v):
            if p is not None and st.get(('p',c))!=p:st[('p',c)]=p;ev.extend([0x80|c<<5|p&15,p>>4])
            if st.get(('v',c))!=v:st[('v',c)]=v;ev.append(0x90|c<<5|v)
        L=lp[f]
        if L:
            n,a,ln=L;v=2+min(5,a//9);
            if a>=ln-2:v=15
            p=per(n);
            if a>14:p+=[0,1,1,0,-1,-1][(a//2)%6]*(1+p//300)
            tone(0,p,v)
        else:tone(0,None,15)
        b=bassp[(s//1)%len(bassp)]
        if b!='.':
            r=ch[0]+(12 if b=='o' else 7 if b=='5' else 0);tone(1,per(r),3+min(6,o))
        else:tone(1,None,min(15,st.get(('v',1),15)+1) if o%2 else st.get(('v',1),15))
        a=ch[[1,2,1,0][s%4]]+12+(12 if s%4==3 else 0);tone(2,per(a),6+min(6,o))
        d=drum[bar%len(drum)][q] if o<8 or 1 else '.'
        if d!='.' :
            if d=='k' and o==0:ev.append(0xE6)     # low white noise thump
            if d=='s' and o==0:ev.append(0xE5)
            if d=='h' and o==0:ev.append(0xE4)
            v={'k':[2,5,9,13],'s':[3,4,6,8,10,13],'h':[8,12]}[d];v=v[o] if o<len(v) else 15
        else:v=15
        if st.get('n')!=v:st['n']=v;ev.append(0xF0|v)
        out.append(bytes(ev))
    b=bytearray()
    for e in out:b.append(len(e));b+=e
    b.append(0xFF if loop else 0xFE)
    return bytes(b)
def L(s):
    r=[]
    for w in s.split():
        n,l=w.split(':');r.append((None if n=='-' else n,int(l)))
    return r
D1=["k.h.s.h.k.k.s.hh","k.h.s.hkk.h.s.ss"]
D2=["k.hhs.h.h.k.s.h.","k.hhs.hkh.k.s.sh"]
# --- "Salt Spray": bright, G major, 129 bpm-ish
A=L("B4:3 D5:3 G5:2 F#5:4 D5:4  E5:3 C5:3 E5:2 G5:4 -:2 E5:2  D5:3 B4:3 G4:2 A4:4 B4:4  A4:6 F#4:2 D4:4 -:4")
B=L("C5:2 C5:2 E5:4 D5:2 C5:2 B4:4  A4:2 B4:2 C5:4 E5:4 A5:4  G5:3 F#5:3 E5:2 D5:4 B4:4  A4:4 C5:4 F#5:4 A5:4")
Ac=[('G1','B2','D3'),('C2','E3','G3'),('E2','G3','B3'),('D2','F#3','A3')];Bc=[('C2','E3','G3'),('A1','C3','E3'),('E2','G3','B3'),('D2','F#3','A3')]
# --- "Lanterns Out": darker, E minor
M=L("E4:2 G4:2 B4:4 A4:2 G4:2 F#4:4  D4:2 F#4:2 A4:6 -:2 B4:4  C5:4 B4:2 A4:2 G4:4 E4:4  F#4:3 G4:3 A4:2 B4:8")
O=L("E5:6 D5:2 B4:4 G4:4  A4:6 B4:2 C5:4 D5:4  E5:2 G5:2 F#5:4 E5:4 D5:4  B4:4 D#5:4 F#5:4 B5:4")
Mc=[('E2','G3','B3'),('D2','F#3','A3'),('C2','E3','G3'),('B1','D3','F#3')];Oc=[('C2','E3','G3'),('A1','C3','E3'),('E2','G3','B3'),('B1','D#3','F#3')]
# --- title: slow drift
Tl=L("D5:6 B4:2 G4:8  E5:6 D5:2 C5:8  B4:6 C5:2 D5:4 G5:4  F#5:8 A4:8");Tc=[('G1','B2','D3'),('C2','E3','G3'),('G1','B2','D3'),('D2','F#3','A3')]
F=L("G4:2 B4:2 D5:2 G5:6 F#5:2 G5:2  A5:4 F#5:4 G5:8");Fc=[('G1','B2','D3'),('G1','B2','D3')]
# --- "Sunday Harbor": easygoing, C major
H=L("G4:4 A4:2 C5:6 -:4  A4:4 G4:2 E4:6 -:4  F4:3 A4:3 C5:4 A4:2 F4:4  G4:6 D4:2 F4:4 G4:4")
I=L("E5:4 D5:4 C5:6 A4:2  B4:4 G4:4 E4:8  A4:2 C5:4 F5:4 E5:2 C5:4  D5:8 B4:4 -:4")
Hc=[('C2','E3','G3'),('A1','C3','E3'),('F2','A3','C4'),('G1','B2','D3')];Ic=[('C2','E3','G3'),('E2','G3','B3'),('F2','A3','C4'),('G1','B2','D3')]
D3=["k...h.h.s...h.h.","k...h.k.s...h.hh"]
# --- "Redline Mirage": fast and tense, D minor
Q=L("D5:2 -:2 D5:2 F5:4 E5:2 C5:4  A4:4 C5:2 D5:6 -:4  Bb4:2 -:2 Bb4:2 D5:4 F5:2 D5:4  C#5:6 E5:4 A4:2 -:4")
U=L("G5:4 F5:2 E5:2 D5:8  F5:4 E5:2 D5:2 C5:8  Bb4:4 C5:4 D5:4 G5:4  E5:6 C#5:6 A4:4")
Qc=[('D2','F3','A3'),('F2','A3','C4'),('Bb1','D3','F3'),('A1','C#3','E3')];Uc=[('G1','Bb2','D3'),('F2','A3','C4'),('Bb1','D3','F3'),('A1','C#3','E3')]
D4=["k.hhs.hhk.hhs.hk","k.hhs.hhkkhhs.ss"]
SONGS=[song(8,Tl+Tl,Tc+Tc,["................"]*4+["h...h...h...h..."]*4,bassp='x...x.x.'),
 song(7,A+A+B+A,Ac+Ac+Bc+Ac,D1,bassp='x.xox.x5'),
 song(7,M+M+O+M,Mc+Mc+Oc+Mc,D2,bassp='xx.xo.x.'),
 song(8,F,Fc,["k...k...k.k.s.s."],loop=False),
 song(8,H+H+I+H,Hc+Hc+Ic+Hc,D3,bassp='x..x5.x.'),
 song(6,Q+Q+U+Q,Qc+Qc+Uc+Qc,D4,bassp='xxoxxxo5')]
if __name__=='__main__':print([len(x) for x in SONGS])
