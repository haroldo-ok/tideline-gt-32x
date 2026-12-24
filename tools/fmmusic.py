# the original tunes re-scored for YM2612 + PSG.  output: 6 start offsets, 6 loop offsets, then per 60 Hz frame:
#   nPSG, psg bytes, nYM0, (reg,val)*, nYM1, (reg,val)*, nKeyOn, (0x28,val)*, nDrum, (drum<<4|volume)*      0xFF = jump to the loop offset, 0xFE = end
# FM 1 lead, 2 echo, 3 bass, 4-5 chords, 6 third chord note or second voice; PSG broken chords; drums are PWM samples
import sys,struct,os
sys.path.insert(0,'tools');src=open('tools/music.py').read();calls=[]
ns={'__name__':'m'};pre,post=src.split('def layout(s,base):')
exec(pre,ns);sec0=ns['section']
def section(name,*a,**k):                                        # remember which part of the song each bar belongs to
    r=name.split()[-1];r='title' if name.startswith('title') else 'finish' if name=='finish' else r
    return [b+(r,) for b in sec0(name,*a,**k)]
ns['section']=section;ns['build']=lambda step,secs,loop:calls.append((step,secs,loop));exec('def layout(s,base):'+post.split("if __name__")[0],ns)
note,per,chord,up,DR=(ns[k] for k in('note','per','chord','up','DR'))
# patch: alg|fb, then ops 1,3,2,4 as (dt/mul,tl,rs/ar,d1r,d2r,d1l/rr)
P={'lead':(0x2C,[(0x71,0x1E,0x5F,0x08,0x02,0x26),(0x32,0x26,0x5F,0x09,0x02,0x26),(0x01,0x05,0x5C,0x05,0x01,0x17),(0x31,0x0B,0x5C,0x05,0x01,0x17)]),
 'brass':(0x34,[(0x71,0x19,0x52,0x0A,0x01,0x26),(0x31,0x20,0x50,0x09,0x01,0x26),(0x01,0x00,0x56,0x04,0x00,0x18),(0x32,0x08,0x56,0x05,0x01,0x18)]),
 'soft':(0x14,[(0x02,0x2C,0x54,0x0A,0x02,0x36),(0x31,0x30,0x52,0x08,0x02,0x36),(0x01,0x05,0x54,0x04,0x01,0x17),(0x71,0x0D,0x53,0x04,0x01,0x17)]),
 'keys':(0x24,[(0x01,0x26,0x5F,0x0B,0x04,0x46),(0x0E,0x34,0x9F,0x13,0x0A,0xA7),(0x31,0x05,0x5F,0x09,0x05,0x27),(0x71,0x0B,0x5F,0x0A,0x05,0x37)]),
 'bass':(0x28,[(0x01,0x18,0x5F,0x0E,0x04,0x48),(0x03,0x26,0x5F,0x12,0x06,0x58),(0x00,0x1E,0x5F,0x0C,0x04,0x48),(0x01,0x02,0x1F,0x06,0x04,0x28)]),
 'pad':(0x1C,[(0x02,0x28,0x5F,0x0C,0x04,0x46),(0x4E,0x38,0x9F,0x12,0x08,0x96),(0x31,0x0E,0x5F,0x0B,0x05,0x36),(0x71,0x10,0x5F,0x0B,0x05,0x36)]),
 'strings':(0x1C,[(0x71,0x22,0x4F,0x04,0x01,0x15),(0x32,0x2A,0x4F,0x04,0x01,0x15),(0x01,0x0E,0x4D,0x02,0x00,0x15),(0x31,0x10,0x4D,0x02,0x00,0x15)])}
CAR={p:(2,3) for p in P};CAR['bass']=(3,)
# part levels in YM TL steps (0.75 dB, + is quieter), set by soloing each part and measuring it
MIX=dict(lead=0,echo=12,harm=7,chord=-4,bass=1);DRUMVOL=dict(k=15,s=13,t=13,r=9,h=5,H=6,c=8)
SOLO=set(filter(None,os.environ.get('SOLO','').split(',')))
def fnum(n):
    f=440*2**((n-57)/12);b=1
    while b<7:
        v=round(144*f*(1<<20)/7670453/(1<<(b-1)))
        if v<1300:break
        b+=1
    return v,b

HIT={'stab':(2,6,10,14),'push':(0,3,6,8,11,14)}
VIB=[0,1,2,1,0,-1,-2,-1];K,SN,TH,TL_,RIM,HH,OH,CR=range(8)
def make(step,secs,loop):
    bars=[b for s in secs for b in s];B=16*step;fr=len(bars)*B;lf=(loop or 0)*B;ev=[([],[[],[]],[]) for _ in range(fr)];seen={}
    on=lambda part:not SOLO or part in SOLO
    def new(f,k,v):                                              # skip repeats, but restate everything once after the loop point
        k=(k,f>=lf)
        if seen.get(k)==v:return False
        seen[k]=v;return True
    def w(f,c,reg,v):ev[f][1][c//3].append((reg+c%3,v))
    def psg(f,*b):ev[f][0].extend(b)
    def freq(f,c,n,bend=0):
        v,b=fnum(n);v+=round(bend*v/400);x=(b<<3|v>>8,v&255)
        if new(f,('f',c),x):w(f,c,0xA4,x[0]);w(f,c,0xA0,x[1])
    def key(f,c,o):
        if f<fr:ev[f][1][0].append((0x28,(0xF0 if o else 0)|(c if c<3 else c+1)))
    def patch(f,c,name,pan):
        if new(f,('i',c),(name,pan)):
            a,o=P[name];w(f,c,0xB0,a);w(f,c,0xB4,pan)
            for i,q in enumerate(o):
                for r,v in zip((0x30,0x40,0x50,0x60,0x70,0x80),q):w(f,c,r+i*4,v)
            seen[('t',c),f>=lf]=0
    def tl(f,c,name,add):
        if new(f,('t',c),add):
            for i in CAR[name]:w(f,c,0x40+i*4,max(0,min(127,P[name][1][i][1]+add)))
    def play(f,c,name,pan,n,add,l,part,vib=False,slide=None):
        if f>=fr-1 or not on(part):return
        patch(f,c,name,pan);tl(f,c,name,add)
        if slide is not None:freq(f,c,slide+(n-slide)*.55);f1=f+1;freq(f1,c,slide+(n-slide)*.85);freq(min(fr-1,f+2),c,n)
        else:freq(f,c,n)
        key(f,c,1);e=min(fr-1,f+l)
        if vib:
            for g in range(f+13,e,2):freq(g,c,n,VIB[(g//2)%8]*min(1,(g-f-11)/14))
        key(e,c,0)
    def tone(f,c,n,v,det=0):
        if not on('psg'):v=15
        if v<15:
            p=per(n)+det
            if new(f,('p',c),p):psg(f,0x80|c<<5|p&15,p>>4)
        if new(f,('v',c),v):psg(f,0x90|c<<5|v)
    def hit(f,d,v):                                              # the PWM kit answers about a frame late, so ask a frame early
        if loop and f==lf and on('drums') and v>0:ev[fr-1][2].append((d,min(15,v)))   # the downbeat after the jump back
        f=max(0,f-1)
        if on('drums') and v>0:ev[f][2].append((d,min(15,v)))
    for c in range(6):key(0,c,0)
    psg(0,0x9F,0xBF,0xDF,0xFF);ev[0][1][0].append((0x22,0x00))
    if loop:
        for c in range(6):key(lf,c,0)
    role=lambda b:bars[b][7]
    def voice(b):                                                # (instrument, octave shift) by section
        r,soft=role(b),bars[b][5]=='soft'
        if r=='B':return('brass',0) if not soft else('lead',-12)
        if r=='C':return('keys' if soft else 'lead',-12)
        if r=='title':return 'keys',-12
        if r=='finish':return 'brass',0
        return('soft' if soft else 'lead',-12)
    # melody: whole notes across bar lines, accents on the beat, a slide into close neighbours
    seq=[]
    for b,x in enumerate(bars):
        t=0
        for z in x[1].split():
            n,l=z.split(':');l=int(l)
            if n!='-':seq.append((b,t,note(n),l))
            t+=l
    prev=None
    for i,(b,t,n0,l) in enumerate(seq):
        f=b*B+t*step;name,sh=voice(b);n=n0+sh;L=l*step-(1 if l<=1 else 2);acc=0 if t%4==0 else 2;r=role(b)
        near=prev is not None and prev[1]==f and 0<abs(prev[0]-n)<=4 and l>1
        play(f,0,name,0xC0,n,MIX['lead']+acc,L,'lead',True,prev[0] if near else None);prev=(n,f+l*step)
        # echo three sixteenths later, on alternating sides
        fe=f+3*step;nxt=seq[i+1] if i+1<len(seq) else None;le=min(L,(nxt[0]*B+nxt[1]*step-f if nxt else 9999)-1)
        if not(f<lf<=fe) and le>2:play(fe,1,name,0x80 if (t//4)&1 else 0x40,n,MIX['echo']+acc,le,'echo')
        # second voice: a chord tone under the tune in the chorus and bridge, the upper octave when the verse returns
        if l>=2 and r in('B','C','finish'):
            pcs=chord(bars[b][0])[1];h=max(m for m in range(n-9,n-2) if m%12 in pcs);play(f,5,'lead' if name!='brass' else 'brass',0xC0,h,MIX['harm']+acc,L,'harm',True)
        elif l>=2 and r=='A2':play(f,5,'soft',0xC0,n+12,MIX['harm']+5+acc,L,'harm',True)
    for b,(cname,ld,harm,bp,dp,sty,crash,r) in enumerate(bars):
        root,pcs=chord(cname);f0=b*B;ns_=sorted(up(k,45) for k in pcs);low=up(root,28);last=b+1==len(bars) or role(b+1)!=r
        # bass: x root, o octave, 5 fifth, - hold, . rest; walks into the next chord at the end of the bar
        nr=up(chord(bars[(b+1)%len(bars)][0])[0],28)
        for q in range(16):
            c=bp[q]
            if c in'x5o':
                n={'x':low,'o':low+12,'5':low+7 if low+7<47 else low-5}[c]
                if q>=13 and nr!=low and r!='title':n=nr+(2 if nr<low else -1)
                h=q+1
                while h<16 and bp[h]=='-':h+=1
                play(f0+q*step,2,'bass',0xC0,n,MIX['bass']+(0 if q%4==0 else 3),(h-q)*step-2,'bass')
        # chords: three FM voices spread left / right / middle
        tones=(ns_[0],ns_[-1],(ns_[1:-1] or[ns_[1]])[0]);third=r in('intro','A','title')
        if harm in HIT:
            for i,q in enumerate(HIT[harm]):
                f=f0+q*step;L=min(step*3//2+(step if q%4==0 else 0),f0+B-f-1);acc=0 if q in(0,6,10) else 4
                for c,n,pan in((3,tones[0],0x80),(4,tones[1],0x40)):play(f,c,'pad',pan,n,MIX['chord']+acc,L,'chord')
                if third:play(f,5,'pad',0xC0,tones[2],MIX['chord']+acc+2,L,'chord')
        else:
            for c,n,pan in((3,tones[0],0x80),(4,tones[1],0x40))+(((5,tones[2],0xC0),) if third else()):play(f0,c,'strings',pan,n,MIX['chord']+(5 if harm=='arp' else 1),B-3,'chord')
        # PSG: quiet broken chords, busier as the song builds; the second channel answers a beat later
        ar=ns_+[ns_[0]+12];dens={'intro':2,'A':2,'B':1,'A2':1,'C':1,'title':2,'finish':1}[r]
        for q in range(16):
            for o in range(step):
                f=f0+q*step+o;a=(q%dens)*step+o;i=q//dens
                v=(4 if harm=='arp' else 6)+min(7,a//2+(a>3));tone(f,0,ar[[0,1,2,3,2,1][i%6]%len(ar)]+12,min(15,v))
                i=(q-4)//dens;tone(f,1,ar[[0,1,2,3,2,1][i%6]%len(ar)]+12,min(15,v+2),1)
        # drums
        easy=sty=='soft' or 'S.' in dp;fill=dp.endswith(('ssss','ssgs'))
        if crash:hit(f0,CR,DRUMVOL['c'])
        for q in range(16):
            f=f0+q*step;c=dp[q]
            if fill and q>=12 and c in'sg':hit(f,(SN,SN,TH,TL_)[q-12],DRUMVOL['t']-(q==13)*3);continue
            if c=='k':hit(f,K,DRUMVOL['k']-(q%4!=0)*2)
            elif c=='s':hit(f,RIM if sty=='soft' and r=='A' else SN,(DRUMVOL['r'] if sty=='soft' and r=='A' else DRUMVOL['s'])-(q%8!=4)*3)
            elif c=='g':hit(f,SN,4)
            elif c=='H':hit(f,OH,DRUMVOL['H'])
            if r not in('title',) or 'h' in dp:
                if dp!='................' and(c=='h' or(c in'ks' and q%2==0 and dp.count('h')>2)):
                    openh=q==14 and r in('B','A2') and not fill
                    hit(f,OH if openh else HH,DRUMVOL['H'] if openh else DRUMVOL['h']+(0,-3,-1,-3)[q%4])
    for c in range(6):key(fr-1,c,0)
    out=bytearray();lo=0
    for f,(p,ys,dr) in enumerate(ev):
        if f==lf:lo=len(out)
        # key-offs first, then instruments and pitch, key-ons last
        out.append(len(p));out+=bytes(p);assert len(p)<250
        kon=[x for x in ys[0] if x[0]==0x28 and x[1]>15];koff=[x for x in ys[0] if x[0]==0x28 and x[1]<16];a0=koff+[x for x in ys[0] if x[0]!=0x28]
        for l in(a0,ys[1],kon):
            assert len(l)<250;out.append(len(l))
            for rr,v in l:out+=bytes((rr,v))
        out.append(len(dr))
        for d,v in dr:out.append(d<<4|v)
    out.append(0xFE if loop is None else 0xFF);return bytes(out),lo,fr
# build order in music.py: Salt, Lanterns, Sunday, Redline, title, finish -> game order: title, Salt, Lanterns, finish, Sunday, Redline
assert len(calls)==6;S=[make(*c) for c in calls];S=[S[k] for k in(4,0,1,5,2,3)]
o=48;a=b'';b=b''
for d,l,_ in S:a+=struct.pack('>I',o);b+=struct.pack('>I',o+l);o+=len(d)
d=a+b+b''.join(x[0] for x in S);d+=b'\0'*(-len(d)%4);assert len(d)<0x7D000;open('obj/fm.bin','wb').write(d);print('tunes, seconds',[round(x[2]/59.92) for x in S],'bytes',len(d))
