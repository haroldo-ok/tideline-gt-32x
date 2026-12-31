# the original tunes in the Genesis version's arrangement (solos, key change, drum grooves), for all six YM2612 voices + PSG + the PWM drum kit.
# output: 6 start offsets, 6 loop offsets, then per 60 Hz frame:
#   nPSG, psg bytes, nYM0, (reg,val)*, nYM1, (reg,val)*, nKeyOn, (0x28,val)*, nDrum, (drum<<4|volume)*      0xFF = jump to the loop offset, 0xFE = end
# FM 1 lead, 2 second voice or echo, 3 bass, 4-5 chords, 6 third chord note or echo; PSG broken chords
import sys,struct,os
sys.path.insert(0,'tools')
src=open('tools/music.py').read();calls=[];ns={'__name__':'m'};pre,post=src.split('def layout(s,base):');exec(pre,ns);sec0=ns['section']
def section(name,*a,**k):
    q=name.split()[-1];q='title%s'%q if name.startswith('title') else 'finish' if name=='finish' else q;return [b+(q,) for b in sec0(name,*a,**k)]
ns['section']=section;ns['build']=lambda step,secs,loop:calls.append((step,secs,loop));ns['build_fm']=lambda *a:None;exec('def layout(s,base):'+post.split("if __name__")[0],ns)
note,per,chord,up=(ns[q] for q in('note','per','chord','up'))
SOLO={0:('G D Em C G D C D','B5:1 D6:1 B5:1 G5:1 A5:1 B5:1 D6:2 E6:3 D6:1 B5:2 G5:2|A5:1 B5:1 A5:1 F#5:1 D5:2 F#5:2 A5:3 D6:3 C6:2|B5:1 G5:1 E5:1 G5:1 B5:2 E6:2 D6:1 B5:1 G5:1 B5:1 E5:4|C6:1 E6:1 C6:1 G5:1 E5:2 G5:2 C6:2 D6:2 E6:4|D6:3 B5:3 G5:2 B5:1 C6:1 D6:1 E6:1 D6:2 B5:2|F#6:3 E6:1 D6:2 A5:2 D6:1 E6:1 F#6:2 A6:4|G6:2 E6:2 C6:2 E6:2 G6:1 E6:1 C6:1 G5:1 E5:4|F#5:1 A5:1 D6:1 F#6:1 A6:4 F#6:2 D6:2 A5:4'),
 1:('Em C D Bm Em C Am B','E6:2 D6:1 B5:1 G5:2 B5:2 E6:4 G6:2 F#6:2|E6:3 C6:3 G5:2 C6:2 D6:2 E6:4|D6:2 A5:2 F#5:2 A5:2 D6:3 E6:3 F#6:2|F#6:4 D6:2 B5:2 F#5:4 B5:2 D6:2|G6:3 F#6:3 E6:2 B5:4 G5:2 B5:2|C6:1 D6:1 E6:1 G6:1 E6:2 C6:2 G5:4 E5:4|A5:2 C6:2 E6:2 A6:2 G6:2 E6:2 C6:2 A5:2|B5:2 D#6:2 F#6:4 D#6:2 B5:2 F#5:4'),
 2:('CM7 Am7 FM7 G Em7 Am7 Dm7 G','G5:3 B5:3 C6:2 E6:4 D6:2 C6:2|A5:2 C6:2 E6:3 D6:1 C6:4 A5:4|A5:3 C6:3 E6:2 C6:2 A5:2 F5:4|G5:2 B5:2 D6:4 F6:2 D6:2 B5:4|E6:3 D6:3 B5:2 G5:4 B5:4|C6:2 E6:2 G6:3 E6:1 C6:2 A5:2 E5:4|F5:2 A5:2 C6:2 D6:2 F6:4 D6:2 C6:2|B5:4 D6:4 G5:6 -:2'),
 3:('Dm Bb C Am Dm Bb Gm A','D6:1 F6:1 D6:1 A5:1 F5:1 A5:1 D6:2 F6:2 E6:2 D6:4|D6:1 Bb5:1 F5:1 Bb5:1 D6:2 F6:2 Bb5:4 D6:4|E6:1 C6:1 G5:1 C6:1 E6:2 G6:2 E6:2 C6:2 G5:4|A5:1 C6:1 E6:1 A6:1 G6:2 E6:2 C6:4 A5:4|D6:2 A6:2 F6:1 E6:1 D6:2 A5:1 D6:1 F6:2 A6:4|F6:3 D6:3 Bb5:2 D6:1 F6:1 Bb6:2 F6:4|G6:2 D6:2 Bb5:2 G5:2 Bb5:1 D6:1 G6:2 Bb6:4|A6:2 E6:2 C#6:2 E6:2 A5:2 C#6:2 E6:4')}
# drum grooves in 16ths (one letter per hit; capitals carry a hat or a cymbal), one bar each; fills close every fourth and eighth bar
GR={0:dict(intro=['KxhxKxhxKxhxKxhx','K.h.K.h.K.h.K.ss'],A=['K.hHS.hKh.KhS.hg','K.hHS.hKhgKhS.o.'],B=['K.hKS.hhK.hKS.oh','K.hKS.hhKhhKS.ho'],A2=['K.hhS.KhhgKhS.og','KghhS.KhhKKhS.ho'],C=['K.h.h.h.p.h.h.hh','K.h.h.K.p.h.hghh'],solo=['K.hHS.hKhKKhS.ho','KghHS.hKhKKhSghg'],up=['K.oKS.ohK.oKS.oh','K.oKS.ohKhoKSgoh']),
 1:dict(intro=['X.x.x.x.X.x.x.x.','X.x.r.x.X.x.r.xx'],A=['K..hS..KhK.hS.h.','K..hS..KhKghS.hg'],B=['K.h.S.h.KhK.S.o.','K.h.S.hKKhK.S.oh'],A2=['K.hHSghKhK.hSghg','K.hHSghKhKKhS.og'],C=['K.....h.s.....h.','K.....h.s...K.hh'],solo=['K.hKS.hgKhKhS.o.','KghKS.hgKhKhSgoh'],up=['K.oKS.o.KhKoS.oh','K.oKS.ohKhKoSgoh']),
 2:dict(intro=['X.xar.xbXaxar.xb','X.xar.xbXaxar.ab'],A=['X.xar.xbXaxar.xb','X.xar.xbXaxaraab'],B=['K.haS.hbKahKS.ha','K.haS.hbKahKSaha'],A2=['X.harahbXaharahb','K.harahbKaharaab'],C=['K.haS.hKhaKhS.o.','KghaS.hKhaKhSgoh'],solo=['K.haSghbKahKS.oa','KghaSghbKahKSgoh'],up=['K.oaS.oKKaoKS.oh','K.oaS.oKKaoKSgoh']),
 3:dict(intro=['K.h.K.h.K.h.K.h.','K.h.K.h.KhK.KsKs'],A=['K.hKS.hKK.hKS.hg','K.hKS.hKKgKhS.oh'],B=['K.K.S.hKh.K.S.o.','K.K.S.hKhKK.S.oh'],A2=['KhhKShhKKhhKShhg','KhhKSghKKhKhSgoh'],C=['KhKhpgKhKhKhpghh','KhKhpgKhKhKKpgoh'],solo=['KhKKSgKhKhKKSghg','KhKKSgKhKKKhSgoh'],up=['OhKhShoKOhKhSho.','OhKhShoKOhKKShoh'])}
FILL={0:['K.h.S.h.S.ss1123','S.ssS.111.222.33'],1:['K..hS..KS.s.1.23','SgssSg1.1g2.23.3'],2:['X.xar.xbaabbaab.','K.haSaab11a22b33'],3:['KhKhS.ssSs112233','SsssKs11K122K233']}
# patch: alg|fb<<3, then operators in register order S1,S3,S2,S4 as (dt/mul,tl,rs/ar,am/d1r,d2r,d1l/rr)
P={'lead':(0x2C,[(0x71,0x1C,0x5F,0x08,0x02,0x26),(0x32,0x24,0x5F,0x09,0x02,0x26),(0x01,0x05,0x5C,0x05,0x01,0x17),(0x31,0x0B,0x5C,0x05,0x01,0x17)]),
 'brass':(0x34,[(0x71,0x18,0x52,0x0A,0x01,0x26),(0x31,0x1F,0x50,0x09,0x01,0x26),(0x01,0x00,0x56,0x04,0x00,0x18),(0x32,0x08,0x56,0x05,0x01,0x18)]),
 'gtr':(0x3B,[(0x31,0x1E,0x5F,0x04,0x01,0x15),(0x01,0x22,0x5F,0x05,0x01,0x15),(0x72,0x24,0x5F,0x06,0x02,0x25),(0x01,0x03,0x5E,0x04,0x01,0x17)]),
 'soft':(0x14,[(0x02,0x2C,0x54,0x0A,0x02,0x36),(0x31,0x30,0x52,0x08,0x02,0x36),(0x01,0x05,0x54,0x04,0x01,0x17),(0x71,0x0D,0x53,0x04,0x01,0x17)]),
 'flute':(0x0C,[(0x02,0x30,0x50,0x06,0x01,0x27),(0x01,0x36,0x4F,0x08,0x01,0x27),(0x01,0x04,0x50,0x02,0x00,0x17),(0x71,0x0C,0x4F,0x03,0x00,0x17)]),
 'keys':(0x24,[(0x01,0x26,0x5F,0x0B,0x04,0x46),(0x0E,0x34,0x9F,0x13,0x0A,0xA7),(0x31,0x05,0x5F,0x09,0x05,0x27),(0x71,0x0B,0x5F,0x0A,0x05,0x37)]),
 'bell':(0x04,[(0x04,0x22,0x5F,0x0C,0x05,0x47),(0x07,0x2C,0x9F,0x10,0x07,0x67),(0x01,0x06,0x5F,0x0A,0x06,0x26),(0x02,0x0E,0x5F,0x0B,0x06,0x36)]),
 'bass':(0x28,[(0x01,0x18,0x5F,0x0E,0x04,0x48),(0x03,0x26,0x5F,0x12,0x06,0x58),(0x00,0x1E,0x5F,0x0C,0x04,0x48),(0x01,0x02,0x1F,0x06,0x04,0x28)]),
 'slap':(0x32,[(0x01,0x1A,0x9F,0x10,0x06,0x59),(0x05,0x2A,0x9F,0x16,0x08,0x89),(0x01,0x1C,0x5F,0x0E,0x05,0x49),(0x01,0x01,0x1F,0x08,0x05,0x29)]),
 'pad':(0x1C,[(0x02,0x28,0x5F,0x0C,0x04,0x46),(0x4E,0x38,0x9F,0x12,0x08,0x96),(0x31,0x0E,0x5F,0x0B,0x05,0x36),(0x71,0x10,0x5F,0x0B,0x05,0x36)]),
 'clav':(0x35,[(0x01,0x1B,0x9F,0x0E,0x07,0x58),(0x33,0x0C,0x5F,0x0F,0x09,0x59),(0x01,0x0C,0x5F,0x0E,0x08,0x49),(0x72,0x10,0x5F,0x10,0x09,0x59)]),
 'strings':(0x1C,[(0x71,0x22,0x4F,0x04,0x01,0x15),(0x32,0x2A,0x4F,0x04,0x01,0x15),(0x01,0x0E,0x4D,0x02,0x00,0x15),(0x31,0x10,0x4D,0x02,0x00,0x15)])}
CAR={p:(2,3) for p in P};CAR['bass']=CAR['slap']=CAR['gtr']=(3,);CAR['clav']=(1,2,3)
PART=set(filter(None,os.environ.get('SOLO','').split(',')))   # SOLO=lead,bass... keeps only those parts, for measuring
K_,SN,T1,T2,T3,RIM,CG1,CG2,HH,OH,CR,SHK,CLP=range(13)
# one letter per hit: skins and cymbals are separate voices in the mixer, (drum, volume 0-15)
KIT={'k':[(K_,15)],'K':[(K_,15),(HH,5)],'s':[(SN,13)],'S':[(SN,13),(HH,4)],'g':[(SN,4)],'h':[(HH,5)],'H':[(HH,3)],'o':[(OH,6)],'O':[(K_,15),(OH,6)],'c':[(K_,14),(CR,8)],'1':[(T1,13)],'2':[(T2,13)],'3':[(T3,14)],
 'p':[(SN,11),(CLP,9)],'a':[(CG1,8)],'b':[(CG2,9)],'r':[(RIM,9),(SHK,4)],'x':[(SHK,4)],'X':[(K_,12),(SHK,4)]}
# corrections per instrument, from measuring each part on its own in the ROM (tests/solo.sh, tests/balance.py)
LADJ={'keys':-5,'bell':-5,'flute':2};CADJ={'keys':11,'pad':3}
MIX=dict(lead=2,echo=11,harm=9,chord=-6,bass=1)
STY={0:dict(A='lead',B='brass',A2='lead',C='keys',solo='gtr',up='brass',intro='lead',bass='slap',ch='clav',pad='strings',psg=3),
 1:dict(A='bell',B='lead',A2='lead',C='flute',solo='gtr',up='brass',intro='lead',bass='bass',ch='pad',pad='strings',psg=3),
 2:dict(A='flute',B='soft',A2='flute',C='keys',solo='keys',up='soft',intro='flute',bass='slap',ch='keys',pad='pad',psg=5),
 3:dict(A='gtr',B='brass',A2='gtr',C='lead',solo='lead',up='brass',intro='gtr',bass='bass',ch='clav',pad='strings',psg=3),
 4:dict(title1='keys',title2='flute',title3='soft',bass='bass',ch='keys',pad='strings',psg=5),5:dict(finish='brass',bass='slap',ch='pad',pad='strings',psg=3)}
def fnum(n):
    f=440*2**((n-57)/12);b=1
    while b<7:
        v=round(144*f*(1<<20)/7670453/(1<<(b-1)))
        if v<1300:break
        b+=1
    return v,b
HIT={'stab':(2,6,10,14),'push':(0,3,6,8,11,14)};HIT2={'stab':(2,5,10,13),'push':(0,3,6,10,12)}
VIB=[0,1,2,1,0,-1,-2,-1]
def make(si,step,secs,loop):
    bars=[b+(0,) for s_ in secs for b in s_];st=STY[si]
    if si in SOLO:   # new material: an eight-bar solo over the verse, then the chorus a tone higher
        ch,m=SOLO[si];ds=ch.split();cb=[b for b in bars if b[7]=='B'];base=[b for b in bars if b[7]=='A2']
        bars+=[(ds[i],x.strip(),'push' if i%2==0 else 'stab',base[i][3],'','solo',i==0,'solo',0) for i,x in enumerate(m.split('|'))]
        bars+=[b[:6]+(i==0,'up',2) for i,b in enumerate(cb)]
    B=16*step;fr=len(bars)*B;lf=(loop or 0)*B;ev=[([],[[],[]],[]) for _ in range(fr)];seen={}
    on=lambda p:not PART or p in PART
    def new(f,k_,v):
        k_=(k_,f>=lf)
        if seen.get(k_)==v:return False
        seen[k_]=v;return True
    def w(f,c_,reg,v):ev[f][1][c_//3].append((reg+c_%3,v))
    def freq(f,c_,n,bend=0):
        v,b=fnum(n);v+=round(bend*v/400);x=(b<<3|v>>8,v&255)
        if new(f,('f',c_),x):w(f,c_,0xA4,x[0]);w(f,c_,0xA0,x[1])
    def key(f,c_,o_):
        if f<fr:ev[f][1][0].append((0x28,(0xF0 if o_ else 0)|(c_ if c_<3 else c_+1)))
    def patch(f,c_,name,pan):
        if new(f,('i',c_),(name,pan)):
            a,ops=P[name];w(f,c_,0xB0,a);w(f,c_,0xB4,pan)
            for i,q in enumerate(ops):
                for rr,v in zip((0x30,0x40,0x50,0x60,0x70,0x80),q):w(f,c_,rr+i*4,v)
            seen[('t',c_),f>=lf]=0
    def tl(f,c_,name,add):
        if new(f,('t',c_),add):
            for i in CAR[name]:w(f,c_,0x40+i*4,max(0,min(127,P[name][1][i][1]+add)))
    def play(f,c_,name,pan,n,add,l,part,vib=False,slide=None):
        if f>=fr-1 or not on(part):return
        patch(f,c_,name,pan);tl(f,c_,name,add)
        if slide is not None:freq(f,c_,slide+(n-slide)*.55);freq(f+1,c_,slide+(n-slide)*.85);freq(min(fr-1,f+2),c_,n)
        else:freq(f,c_,n)
        key(f,c_,1);e=min(fr-1,f+max(2,l))
        if vib:
            for g in range(f+13,e,2):freq(g,c_,n,VIB[(g//2)%8]*min(1,(g-f-11)/14)*1.1)
        key(e,c_,0)
    def tone(f,c_,n,v,det=0):
        if not on('psg'):v=15
        if v<15:
            p=per(n)+det
            if new(f,('p',c_),p):ev[f][0].extend((0x80|c_<<5|p&15,p>>4))
        if new(f,('v',c_),v):ev[f][0].append(0x90|c_<<5|v)
    def hit(f,ch):                                                # the PWM kit answers about a frame late, so ask a frame early
        if not on('drums') or f>=fr:return
        if loop and f==lf:ev[fr-1][2][:]=KIT[ch]                   # the downbeat after the jump back
        ev[max(0,f-1)][2][:]=KIT[ch]
    for c_ in range(6):key(0,c_,0)
    ev[0][1][0].append((0x22,0));ev[0][1][0].append((0x27,0));ev[0][0].extend((0x9F,0xBF,0xDF,0xFF))
    if loop:
        for c_ in range(6):key(lf,c_,0)
    role=lambda b:bars[b][7];seq=[]
    for b,x in enumerate(bars):
        t=0
        for z in x[1].split():
            n,l=z.split(':');l=int(l)
            if n!='-':seq.append((b,t,note(n)+x[8],l))
            t+=l
    prev=None
    for i,(b,t,n0,l) in enumerate(seq):
        f=b*B+t*step;rl=role(b);name=st[rl];octv=0 if name in('brass','bell','flute') and rl!='solo' else -12
        if rl=='finish':octv=0
        n=n0+octv;L=l*step-(1 if l<=1 else 2);acc=0 if t%4==0 else 2;near=prev is not None and prev[1]==f and 0<abs(prev[0]-n)<=4 and l>1
        sl=prev[0] if near else n-1.2 if (l>=4 and name in('gtr','brass','lead') and t%8==0) else None   # scoop into long notes
        play(f,0,name,0xC0,n,MIX['lead']+LADJ.get(name,0)+acc,L,'lead',True,sl);prev=(n,f+l*step);nxt=seq[i+1] if i+1<len(seq) else None
        pcs=[(q+bars[b][8])%12 for q in chord(bars[b][0])[1]]
        if rl in('B','C','finish','up') or (rl=='solo' and l>=3):
            if l>=2 or rl=='up':hn=max(m for m in range(n-9,n-2) if m%12 in pcs);play(f,1,'lead' if name!='brass' else 'brass',0xC0,hn,MIX['harm']+acc,L,'harm',True)
        elif rl=='A2' and l>=2:play(f,1,'soft' if si!=2 else 'bell',0x80 if t%8<4 else 0x40,n+12,MIX['harm']+4+acc,L,'harm',True)
        fe=f+3*step;le=min(L,(nxt[0]*B+nxt[1]*step-f if nxt else 9999)-1);two=rl in('B','C','finish','up','A2','solo')   # dotted echo, alternating sides
        if not(f<lf<=fe) and le>2 and (not two or rl in('A2','solo','up')):play(fe,5 if two else 1,name,0x80 if (t//4)&1 else 0x40,n,MIX['echo']+acc,le,'echo')
    for b,x in enumerate(bars):
        cname,ld,harm,bp,dp,sty,crash_,rl,tr=x;root,pcs=chord(cname);root+=tr;pcs=[(q+tr)%12 for q in pcs];f0=b*B;nsx=sorted(up(q,45) for q in pcs);low=up(root%12,28);last=b+1==len(bars) or role(b+1)!=rl;bi=next(i for i in range(b,-1,-1) if i==0 or role(i-1)!=rl);bi=b-bi
        nb=bars[(b+1)%len(bars)];nr=up((chord(nb[0])[0]+nb[8])%12,28);title=rl.startswith('title')
        # bass: pattern from the original groove, with octave pops, ghost notes and a chromatic walk into the next chord
        pops=st['bass']=='slap' and not title
        for q in range(16):
            g=bp[q]
            if g in'x5o':
                n={'x':low,'o':low+12,'5':low+7 if low+7<47 else low-5}[g]
                if q>=13 and nr!=low and not title:n=nr+(2 if nr<low else -1)
                h_=q+1
                while h_<16 and bp[h_]=='-':h_+=1
                ln=(h_-q)*step-2
                if pops:ln=min(ln,step*2-2)
                play(f0+q*step,2,st['bass'],0xC0,n,MIX['bass']+(0 if q%4==0 else 3),ln,'bass')
            elif pops and g=='-' and q%4==3 and bp[q-1]!='.' and rl in('A2','solo','up','B'):play(f0+q*step,2,'slap',0xC0,low+12,MIX['bass']+5,step-2,'bass')
        # chords: third and seventh (or fifth) on two FM voices, root left to the bass
        a,bb=(nsx[1],nsx[-1]) if len(nsx)>3 else (nsx[1],nsx[2]);root_top=nsx[0]
        if bi%2 and not title:a,bb=bb,a+12
        third=rl not in('A2','solo','up')
        if harm in HIT:
            H_=(HIT if bi%2==0 else HIT2)[harm]
            for i,q in enumerate(H_):
                f=f0+q*step;L=min(step*3//2+(step if q%4==0 else 0),f0+B-f-1);acc=0 if q in(0,6,10) else 3
                for c_,n,pan in((3,a,0x80),(4,bb,0x40)):play(f,c_,st['ch'],pan,n,MIX['chord']+CADJ.get(st['ch'],0)+acc+(3 if rl=='solo' else 0),L,'chord')
                if third:play(f,5,st['ch'],0xC0,root_top,MIX['chord']+CADJ.get(st['ch'],0)+acc+3,L,'chord')
        else:
            for c_,n,pan in((3,a,0x80),(4,bb,0x40)):play(f0,c_,st['pad'],pan,n,MIX['chord']+(6 if harm=='arp' else 3),B-3,'chord')
            if third:play(f0,5,st['pad'],0xC0,root_top,MIX['chord']+(8 if harm=='arp' else 5),B-3,'chord')
        # PSG: broken chords that open up as the song builds; second square answers a dotted eighth later, a hair sharp
        ar=nsx+[nsx[0]+12];dens={'intro':2,'A':2,'B':1,'A2':1,'C':1,'solo':2,'up':1,'title1':2,'title2':2,'title3':1,'finish':1}[rl];patn=([0,1,2,3,2,1],[0,2,1,3,1,2],[3,2,1,0,1,2])[(b//2)%3 if dens==1 else 0]
        for q in range(16):
            for o_ in range(step):
                f=f0+q*step+o_;a_=(q%dens)*step+o_;i=q//dens;v=(st['psg']-(1 if harm=='arp' else 0))+min(8,a_//2+(a_>3));tone(f,0,ar[patn[i%6]%len(ar)]+12,min(15,v));i=(q-3)//dens;tone(f,1,ar[patn[i%6]%len(ar)]+12,min(15,v+3),1)
        # drums
        if si in GR:
            g=GR[si][rl];n8=sum(1 for q in range(len(bars)) if role(q)==rl and abs(q-b)<9 and q-bi+b>=0);pat=g[bi%2]
            if last:pat=FILL[si][1]
            elif bi%4==3:pat=FILL[si][0] if bi%8!=7 else FILL[si][1]
        elif rl=='title1':pat='................'
        elif rl=='title2':pat=('X...x...r...x...','X...x...r...x.x.')[bi%2] if bi<7 else 'X...x...r.r.r.gg'
        elif rl=='title3':pat=('K.h.r.h.X.h.r.hx','K.h.r.hXX.h.r.oh')[bi%2] if bi<7 else 'K.h.S.h.S.ss1123'
        else:pat=('K.hKS.ohK.hKS.oh','K.hKS.ohKhhKS.oh','K.hKS.hhS.ss1123','c...............')[bi]
        if crash_ and pat[0]!='.':pat='c'+('..' if step<8 else '.')+pat[(3 if step<8 else 2):]
        for q in range(16):
            if pat[q]!='.':hit(f0+q*step,pat[q])
    for c_ in range(6):key(fr-1,c_,0)
    if loop is None:
        for z in range(110):ev.append(([],[[],[]],[]))
        ev[fr+1][0].extend((0x9F,0xBF))
    return ev,(lf if loop is not None else None)
def pack(ev,lf):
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
    out.append(0xFE if lf is None else 0xFF);return bytes(out),lo,len(ev)
# build order in music.py: Salt, Lanterns, Sunday, Redline, title, finish -> game order: title, Salt, Lanterns, finish, Sunday, Redline
assert len(calls)==6;S=[pack(*make(i,*c)) for i,c in enumerate(calls)];S=[S[k] for k in(4,0,1,5,2,3)]
o=48;a=b'';b=b''
for d,l,_ in S:a+=struct.pack('>I',o);b+=struct.pack('>I',o+l);o+=len(d)
d=a+b+b''.join(x[0] for x in S);d+=b'\0'*(-len(d)%4);assert len(d)<0x7D000,len(d);open('obj/fm.bin','wb').write(d);print('tunes, seconds',[round(x[2]/59.92) for x in S],'bytes',len(d))
