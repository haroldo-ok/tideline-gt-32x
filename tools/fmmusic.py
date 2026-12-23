# the original six tunes re-scored for YM2612 + PSG.  output: offset table, then per 60 Hz frame:
#   nPSG, psg bytes, nYM0, (reg,val)*, nYM1, (reg,val)*      0xFF = loop, 0xFE = end
import sys,struct
src=open('tools/music.py').read().replace('def song(','def song_psg(');calls=[]
ns={'__name__':'m'};
pre,post=src.split('def L(s):');exec(pre,ns);ns['song']=lambda *a,**k:calls.append((a,k)) or b''
exec('def L(s):'+post.split("if __name__")[0],ns);note=ns['note'];per=ns['per']
# patch: alg|fb, then ops 1,3,2,4 as (dt/mul,tl,rs/ar,d1r,d2r,d1l/rr)
P={'lead':(0x2C,[(0x71,0x1E,0x5F,0x08,0x02,0x26),(0x32,0x26,0x5F,0x09,0x02,0x26),(0x01,0x05,0x5C,0x05,0x01,0x17),(0x31,0x0B,0x5C,0x05,0x01,0x17)]),
 'bass':(0x28,[(0x01,0x1A,0x5F,0x0E,0x04,0x48),(0x03,0x28,0x5F,0x12,0x06,0x58),(0x00,0x20,0x5F,0x0C,0x04,0x48),(0x01,0x02,0x1F,0x06,0x04,0x28)]),
 'pad':(0x1C,[(0x02,0x28,0x5F,0x0C,0x04,0x46),(0x4E,0x38,0x9F,0x12,0x08,0x96),(0x31,0x0E,0x5F,0x0B,0x05,0x36),(0x71,0x10,0x5F,0x0B,0x05,0x36)]),
 'kick':(0x07,[(0x00,0x03,0x1F,0x10,0x0C,0x2A),(0x01,0x14,0x1F,0x16,0x10,0x4A),(0x02,0x7F,0x1F,0x1F,0x1F,0xFF),(0x01,0x7F,0x1F,0x1F,0x1F,0xFF)])}
CAR={'lead':(2,3),'bass':(3,),'pad':(2,3),'kick':(0,1)}
def fnum(n):
    f=440*2**((n-57)/12);b=1
    while b<7:
        v=round(144*f*(1<<20)/7670453/(1<<(b-1)))
        if v<1300:break
        b+=1
    return v,b
def make(step,lead,chords,drum,swing=0,bassp='x.xx.xx.',loop=True):
    T=sum(l for _,l in lead);fr=T*step;ev=[([],[[],[]]) for _ in range(fr)]
    def w(f,c,reg,v):ev[f][1][c//3].append((reg+c%3,v))
    def patch(c,name,pan):
        a,o=P[name];w(0,c,0xB0,a);w(0,c,0xB4,pan)
        for i,q in enumerate(o):
            for r,v in zip((0x30,0x40,0x50,0x60,0x70,0x80),q):w(0,c,r+i*4,v)
    cur={}
    def freq(f,c,n,bend=0):
        v,b=fnum(n);v+=bend*v//400;x=(b<<3|v>>8,v&255)
        if cur.get(c)!=x:cur[c]=x;w(f,c,0xA4,x[0]);w(f,c,0xA0,x[1])
    key=lambda f,c,on:ev[f][1][0].append((0x28,(0xF0 if on else 0)|(c if c<3 else c+1)))
    def tl(f,c,name,add):
        for i in CAR[name]:w(f,c,0x40+i*4,min(127,P[name][1][i][1]+add))
    for c in range(6):key(0,c,0)
    for c,(n,p) in enumerate([('lead',0xC0),('lead',0x40),('bass',0xC0),('pad',0x80),('pad',0x40),('kick',0xC0)]):patch(c,n,p)
    tl(0,1,'lead',14)
    # lead + a softer echo on the right
    t=0;seq=[]
    for n,l in lead:
        if n:seq.append((t*step,note(n),l*step))
        t+=l
    for c,dl in((0,0),(1,step*3)):
        for s,n,l in seq:
            s+=dl
            if s>=fr:continue
            freq(s,c,n);key(s,c,1);e=min(fr-1,s+l-2)
            nx=[q for q,_,_ in seq if q+dl>s]
            for f in range(s+16,e,3):freq(f,c,n,[0,1,2,1,0,-1,-2,-1][(f//3)%8])
            if e>s:key(e,c,0)
    st={}
    def psg(f,b):ev[f][0].append(b)
    for b in(0x9F,0xBF,0xDF,0xFF):psg(0,b)
    for f in range(fr):
        s=f//step;o=f%step;bar=s//16;q=s%16;ch=[note(x) for x in chords[bar]]
        b=bassp[s%len(bassp)]
        if o==0 and b!='.':r=ch[0]+12+(12 if b=='o' else 7 if b=='5' else 0);freq(f,2,r);key(f,2,1)
        if b!='.' and o==step-2:key(f,2,0)
        for c,i in((3,1),(4,2)):                                   # chord stabs
            if o==0 and q in(0,6,10):freq(f,c,ch[i]+12);key(f,c,1)
            if o==step-2 and q in(4,9,14):key(f,c,0)
        a=ch[[1,2,1,0][s%4]]+12+(12 if s%4==3 else 0)               # quiet PSG arpeggio, slightly wide
        if o==0:
            for c,d in((0,0),(1,1)):p=per(a)+d;psg(f,0x80|c<<5|p&15);psg(f,p>>4)
        v=min(15,8+o)
        if st.get('a')!=v:st['a']=v;psg(f,0x90|v);psg(f,0xB0|min(15,v+1))
        d=drum[bar%len(drum)][q]
        if o==0 and d=='k':
            key(f,5,1);freq(f,5,43)
        if d=='k' and 0<o<6:freq(f,5,43-o*4)
        if d=='k' and o==step-1:key(f,5,0)
        if o==0 and d=='s':freq(f,5,45);key(f,5,1)
        if d=='s' and 0<o<4:freq(f,5,45-o*2)
        if d=='s' and o==step-1:key(f,5,0)
        if o==0 and d in'sh':psg(f,0xE5 if d=='s' else 0xE4)
        v={'k':[],'s':[2,3,5,7,9,12],'h':[7,11],'.':[]}[d];v=v[o] if o<len(v) else 15
        if st.get('n')!=v:st['n']=v;psg(f,0xF0|v)
    out=bytearray()
    for p,(y0,y1) in ev:
        for l in(p,):out.append(len(l));out+=bytes(l)
        for l in(y0,y1):
            assert len(l)<250;out.append(len(l))
            for r,v in l:out+=bytes((r,v))
    out.append(0xFF if loop else 0xFE);return bytes(out)
S=[make(*a,**k) for a,k in calls];o=24;tab=b'';
for s in S:tab+=struct.pack('>I',o);o+=len(s)
d=tab+b''.join(S);d+=b'\0'*(-len(d)%4);open('obj/fm.bin','wb').write(d);print('tunes',[len(s) for s in S],'bytes',len(d))
