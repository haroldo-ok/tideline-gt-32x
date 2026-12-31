# the eight courses: sections, side profiles, palettes, scenery.  lengths/curves/grades come from the Master System source
import re,math
SRC='tools/world.c'
O=dict((n,i) for i,n in enumerate('NONE PALM PINE HOUSE HUT TURB CACT ROCK LAMP TOWER CHEV LIGHTH BOAT CRYST SPIRE PYLON'.split()))
def sections():
    out=[]
    for l in open(SRC):
        m=re.match(r'\{"([A-Z ]+)",(\d),(\d),(\d),(\d),\{(.*)\{0\}\}\}',l)
        if not m:continue
        s=[]
        for t in re.findall(r'\{([^{}]+)\}',m.group(6)):
            a=t.split(',');s.append((int(a[0]),float(a[1]),float(a[2]),int(a[3]),a[4][2:],a[5][2:]))
        out.append(dict(name=m.group(1),finish=int(m.group(4)),sec=s))
    assert len(out)==8,len(out);return out
# colours are Mega Drive levels 0..7.  (light band, dark band)
# 1 road 2 line 3 lane mark 4 kerb 5 shoulder(banded) 6,7 ground 8 water 9 foam/wall 10 extra 11-15 sky (two sets, made by the packer)
def pal(road,G,s6,s7,w8,f9,x10,kerb=((7,1,0),(7,7,7)),line=(7,7,7)):
    r2=tuple(max(0,c-1) for c in road) if max(road)>3 else tuple(max(0,c-(1 if i<2 else 0)) for i,c in enumerate(road)) if max(road)>2 else road
    return {1:(road,r2),2:(line,line),3:(line,r2),4:kerb,5:G,6:s6,7:s7,8:w8,9:f9,10:x10}
Y=lambda *a:a
STAGES=[
 dict(pal=pal((4,4,5),((7,6,4),(6,5,3)),((2,5,1),(1,4,1)),((1,4,1),(1,3,1)),((0,4,6),(0,4,6)),((7,7,7),(6,7,7)),((6,5,3),(5,4,2))),
  prof={0:([(3,5),(26,6),(999,7)],[(8,5),(11,10),(13.4,9),(999,8)]),1:([(9,5),(40,6),(999,7)],[(20,5),(23,10),(25,9),(999,8)])},alt={0:0,1:1},extra=['BILL_A','ROCK_SEA'],sky='bay'),
 dict(pal=pal((4,4,4),((3,5,1),(2,4,1)),((2,4,1),(1,3,1)),((1,3,1),(1,2,1)),((1,4,6),(1,3,6)),((4,3,2),(3,3,2)),((5,4,2),(4,3,1)),kerb=((7,5,0),(6,6,6))),
  prof={2:([(6,5),(24,6),(999,7)],[(6,5),(24,6),(999,7)]),3:([(3,5),(7,9),(999,7)],[(4,5),(7,9),(42,8),(48,9),(999,7)])},alt={2:0,3:1},extra=['BUSH','ROCK_MOSS'],sky='forest'),
 dict(pal=pal((4,4,5),((7,6,7),(6,5,6)),((7,5,6),(6,5,6)),((5,4,6),(5,4,6)),((4,6,7),(4,5,7)),((7,7,7),(7,7,7)),((6,4,6),(5,4,5)),kerb=((0,4,5),(7,7,7))),
  prof={4:([(24,5),(60,6),(999,7)],[(24,5),(60,6),(999,7)]),14:([(24,5),(60,6),(999,7)],[(9,5),(10,9),(48,8),(50,9),(999,6)])},alt={4:0},extra=['BILL_B','ROCK_SALT'],sky='salt'),
 dict(pal=pal((4,3,4),((7,6,5),(6,5,4)),((2,4,1),(2,3,1)),((5,3,2),(5,3,2)),((0,3,6),(0,3,6)),((7,7,7),(6,6,7)),((6,4,3),(5,4,3)),kerb=((0,2,6),(7,7,7))),
  prof={5:([(3,5),(4,9),(15,10),(999,6)],[(2.4,5),(3.6,9),(6.5,7),(999,8)]),6:([(18,5),(999,6)],[(18,5),(999,6)])},alt={5:0,6:1},extra=['BUSH','LAMP_TOWN'],sky='town'),
 dict(pal=pal((4,3,4),((7,4,2),(6,3,1)),((6,3,1),(5,2,1)),((5,2,0),(4,1,0)),((3,1,1),(3,1,1)),((4,1,0),(3,1,0)),((7,5,3),(7,4,2)),kerb=((7,5,0),(3,1,1))),
  prof={7:([(22,5),(50,6),(999,7)],[(22,5),(50,6),(999,7)]),8:([(5,5),(7.5,9),(14,10),(17,9),(999,7)],[(5,5),(7.5,9),(14,10),(17,9),(999,7)])},alt={7:0,8:1},extra=['BILL_C','ROCK_RED'],sky='mesa'),
 dict(pal=pal((3,3,5),((5,6,7),(4,5,7)),((4,5,7),(3,4,6)),((3,4,6),(2,3,5)),((1,3,6),(1,2,5)),((2,6,7),(2,5,7)),((3,5,7),(3,4,7)),kerb=((6,0,3),(6,7,7))),
  prof={9:([(10,5),(40,6),(999,7)],[(10,5),(40,6),(999,7)]),10:([(3,5),(5.4,9),(16,10),(999,6)],[(4,5),(7,9),(46,8),(50,9),(999,7)])},alt={9:0,10:1},extra=['CRYST_A','PINE_SNOWB'],sky='aurora'),
 dict(pal=pal((3,2,5),((4,3,5),(3,2,4)),((2,1,4),(2,1,4)),((1,1,3),(1,1,2)),((0,1,4),(0,0,3)),((7,3,2),(6,5,6)),((3,1,4),(2,1,3)),kerb=((7,4,0),(5,1,4))),
  prof={11:([(1.0,5),(1.9,9),(14,8),(16,6),(30,8),(33,6),(999,8)],[(1.0,5),(1.9,9),(14,8),(16,6),(30,8),(33,6),(999,8)]),12:([(9,5),(24,10),(999,7)],[(9,5),(24,10),(999,7)])},alt={11:0,12:1},extra=['LANTERN','LANTERN'],sky='city'),
 dict(pal=pal((4,4,4),((6,6,2),(5,5,1)),((5,3,1),(4,3,1)),((3,4,1),(3,3,1)),((0,4,6),(0,3,6)),((6,4,1),(5,4,1)),((7,5,2),(6,4,1)),kerb=((6,0,0),(7,7,6))),
  prof={13:([(7,5),(13,6),(15,10),(24,6),(27,10),(44,6),(999,7)],[(7,5),(13,6),(15,10),(24,6),(27,10),(44,6),(999,7)]),15:([(14,5),(16,6),(999,7)],[(14,5),(16,6),(999,7)])},alt={13:0},extra=['ORCH_B','BUSH'],sky='autumn'),
]
GAP={'PALM':9,'PINE':12,'HOUSE':18,'HUT':48,'TURB':36,'CACT':12,'ROCK':18,'LAMP':18,'TOWER':24,'LIGHTH':72,'BOAT':48,'CRYST':18,'SPIRE':36,'PYLON':36}
OFF={'PALM':0,'PINE':3,'HOUSE':6,'HUT':9,'TURB':21,'CACT':3,'ROCK':9,'LAMP':6,'TOWER':9,'LIGHTH':30,'BOAT':15,'CRYST':3,'SPIRE':18,'PYLON':12}
def pick(st,o,i):   # object name and distance from the centre line
    j=i%5
    return {'PALM':(('PALM_A','PALM_B')[i&1],8.4+(i%3)*1.1),'PINE':((('PINE_A','PINE_B') if st==1 else ('ORCH_A','ORCH_B') if st==7 else ('PINE_SNOW','PINE_SNOWB') if st==5 else ('PINE_A','PINE_B'))[(i*3//2)&1],8.6+(j*3%5)*1.5),
     'HOUSE':(('HOUSE_A','HOUSE_B','HOUSE_C')[i%3],12+(i%2)*1.5),'HUT':(('HUT_A','HUT_B')[i&1],11),'TURB':(('TURB_A','TURB_B')[i&1],17+(i%2)*8),'CACT':(('CACT_A','CACT_B')[i&1],8.6+(i%3)*2.2),
     'ROCK':({0:'ROCK_SEA',1:'ROCK_MOSS',2:'ROCK_SALT',4:'ROCK_RED',7:'ROCK_MOSS'}.get(st,'ROCK_SEA'),9.4+(i%3)*1.6),'LAMP':({3:'LAMP_TOWN',6:'LANTERN'}.get(st,'LAMP_DAY'),7.6 if st==6 else 7.0),
     'TOWER':(('CITY_A','CITY_B','CITY_C')[i%3] if st==6 else 'WATCH',16 if st==6 else 12),'LIGHTH':('LIGHTHOUSE',15),'BOAT':(('BOAT_A','BOAT_A')[i&1],34+(i%2)*9),'CRYST':(('CRYST_A','CRYST_B')[i&1],9.4+(i%3)*1.6),
     'SPIRE':(('SPIRE_A','SPIRE_B')[i&1],18+(i%2)*3),'PYLON':('PYLON',6.9)}[o]
STEP=2.2;BRN=96
def b_spans(sec):   # suspension bridges: the sections marked with pylons.  towers stand a quarter of the way in from each end
    r=[];a=0
    for s in sec:
        if 'PYLON' in(s[4],s[5]):r.append((a,a+s[0]))
        a+=s[0]
    return r
def build(si,S):
    sec=S['sec'];M=sum(s[0] for s in sec);M-=M%6;fork=not S['finish'];n=M+(BRN+40 if fork else 170)
    H=[0.0];K=[];G=[];P=[];k=g=h=0.0;it=0;left=sec[0][0]
    for i in range(n+4):
        s=sec[it];tk,tg=s[1]/1000,s[2]/100
        if fork and i>=M-30:tk=tg=0
        if i>M:tk=tg=0
        k+=max(-.0006,min(.0006,tk-k));g+=max(-.0025,min(.0025,tg-g));K.append(k);G.append(g);P.append(s[3]);h+=k;H.append(h)
        left-=1
        if left<=0 and it+1<len(sec):it+=1;left=sec[it][0]
    X=[0.0];Yy=[0.0]
    for i in range(n+3):X.append(X[-1]+STEP*H[i]);Yy.append(Yy[-1]+STEP*G[i])
    sep=[0.0];kk=hh=0.0;bk=[]
    for i in range(BRN+60):
        tk=.0055 if i<45 else -.0055 if i<80 else 0
        kk+=max(-.0006,min(.0006,tk-kk));bk.append(kk);sep.append(sep[-1]+STEP*math.sin(hh));hh+=kk
        if i>=88:kk=0
    obs=[]
    def add(i,name,u,flip=None):obs.append((i,name,u,flip))
    st=0;idx=0
    ends=[];a=0
    for s in sec:a+=s[0];ends.append(a)
    for i in range(6,(M if fork else n-30)):
        while idx+1<len(sec) and i>=ends[idx]:idx+=1
        s=sec[idx]
        for side,o in((-1,s[4]),(1,s[5])):
            if si==6 and s[3]==12 and (i+(side>0)*14)%28==6:add(i,('CITY_D','CITY_F','CITY_E')[i//28%3],side*(31+i//28%2*8))   # the city goes on behind the first row
            if o=='NONE' or o=='CHEV' or o=='PYLON':continue
            off=OFF[o]+(GAP[o]//6*3 if side>0 and s[4]==s[5] and o not in('PYLON','LAMP') else 0)
            if si==5 and o=='PINE' and (i-off)//GAP[o]%3==2:continue
            if (i-off)%GAP[o]==0 and i%3==0:nm,u=pick(si,o,i//GAP[o]+(side>0)*2);add(i,nm,side*u)
        if abs(K[i])>.0062 and i%12==0 and i<M-6:add(i,"CHEVRON",(-1 if K[i]>0 else 1)*8.2,K[i]<0)
        if i%66==33:add(i,S['extra'][0],(-1 if (i//66)&1 else 1)*10.5)
        elif si==6 and any(a<=i<=z for a,z in b_spans(sec)):pass
        elif i%(60 if si in(3,6) else 30)==15 and i%66!=33:add(i,S['extra'][1],(1 if (i//30)&1 else -1)*(7.4 if S['extra'][1].startswith(('LAMP','LANT')) else 12.5))
    for a_,z_ in b_spans(sec):
        for q in(a_+(z_-a_)//4,z_-(z_-a_)//4):add(q,'PYLON',0.0,False)
    def gantry(i,f):
        for u in(-6.3,6.3):add(i,'GPOST',u,False)
        for q in range(4):add(i,'GFINISH' if f else 'GSTART',(q-1.5)*3.1,False)
    if si in(0,) or True:gantry(15,0)
    if not fork:gantry(M-60,1)
    else:
        add(M+33,'FORKSIGN',0,False)
        nm=sec[-1]
        for i in range(M,M+BRN-6):   # outer sides of the two branches, relative to each branch
            for side,o in((-1,nm[4]),(1,nm[5])):
                if o in GAP and o not in('BOAT','LIGHTH','PYLON') and (i-OFF[o])%GAP[o]==0 and i%3==0:q,u=pick(si,o,i//GAP[o]);add(i,q,side*u)
        for side in(-1,1):add(M+BRN,'PORTAL_B' if si in(2,4,6) else 'PORTAL_A',side*0.001,False)
    obs.sort(key=lambda t:(t[0],-abs(t[2])))
    return dict(M=M,fork=fork,n=n,X=X[:n],Y=Yy[:n],K=K[:n],G=G[:n],P=P[:n],sep=sep,bk=bk,obs=obs)
# ------------------------------------------------------------------ streamed version: real cross-sections
MATS='K WH SK0 SK1 FARL FARD G0 G1 RD CURB LF LD TR WA A0 A1'.split()
OP=[ # original stage colours, 0..3 per channel
 [(0,0,0),(3,3,3),(0,2,3),(2,3,3),(1,2,2),(0,1,2),(3,3,2),(3,2,1),(1,1,1),(3,1,0),(1,3,0),(0,1,0),(2,1,0),(0,1,3),(3,3,0),(2,2,2)],
 [(0,0,0),(3,3,3),(1,2,3),(3,3,3),(1,2,1),(0,1,1),(1,2,0),(0,2,0),(1,1,1),(3,2,0),(0,2,1),(0,1,0),(2,1,0),(0,2,3),(3,0,0),(1,1,0)],
 [(0,0,0),(3,3,3),(1,1,3),(3,2,3),(2,1,2),(1,1,2),(3,3,2),(3,2,2),(1,1,1),(0,2,2),(0,2,1),(0,1,1),(2,1,1),(1,3,3),(3,1,2),(2,2,2)],
 [(0,0,0),(3,3,3),(2,1,2),(3,2,1),(2,1,1),(1,0,1),(3,2,2),(2,2,1),(1,1,1),(3,1,0),(1,2,1),(0,1,1),(2,1,0),(0,1,2),(0,0,3),(2,2,3)],
 [(0,0,0),(3,3,3),(0,1,2),(3,2,2),(2,1,0),(1,0,0),(3,2,1),(3,1,1),(1,1,1),(3,3,0),(1,2,0),(0,1,0),(1,1,0),(0,2,2),(3,1,0),(2,0,0)],
 [(0,0,0),(3,3,3),(0,0,1),(0,2,1),(1,1,2),(0,0,2),(2,3,3),(2,2,3),(1,1,1),(3,0,1),(0,2,2),(0,1,1),(1,1,0),(1,2,3),(3,0,3),(0,1,3)],
 [(0,0,0),(3,3,3),(0,0,1),(1,0,2),(1,0,1),(0,0,0),(1,1,2),(0,0,2),(1,1,1),(3,2,0),(0,2,1),(1,0,0),(1,0,1),(0,0,2),(3,0,2),(2,1,2)],
 [(0,0,0),(3,3,3),(1,2,3),(3,3,2),(2,2,2),(1,1,2),(3,3,1),(2,2,0),(1,1,1),(3,0,0),(3,1,0),(2,0,0),(1,1,0),(0,2,3),(3,2,0),(3,2,2)]]
def profiles():
    out=[]
    for l in open('tools/world.c'):
        if not re.match(r'/\*\d+ ',l):continue
        b=l[l.index('*/')+2:];pts=[(float(a),float(h),x,y) for a,h,x,y in re.findall(r'\{(-?[\d.]+),(-?[\d.]+),(\w+),(\w+)\}',b)];assert len(pts)==10,l;out.append((pts[:5],pts[5:]))
    assert len(out)==14;return out
def terrain_nodes(b):   # per node: left and right five points (distance from the kerb, height, material a, b), eased from section to section
    PF=profiles();cur=[[list(p) for p in s] for s in PF[b['P'][0]]];res=[]
    for i in range(b['n']):
        for s in(0,1):
            for j in range(5):
                c=cur[s][j];t=PF[b['P'][i]][s][j]
                if b['fork'] and i>b['M']-24:t=(3+j*j*5,0,'G0','G1' if j==0 else 'G0')   # level ground around a fork
                c[0]+=(t[0]-c[0])*.12;c[1]+=(t[1]-c[1])*.12;c[2]=t[2];c[3]=t[3]
        res.append([[tuple(p) for p in s] for s in cur])
    return res
def height(nd,u):   # ground height at a lateral position
    s=nd[1] if u>0 else nd[0];d=abs(u)-5.6;d0=h0=0.0
    if d<=0:return 0.0
    for p in s:
        if d<=p[0]:return h0+(p[1]-h0)*(d-d0)/max(p[0]-d0,1e-6)
        d0,h0=p[0],p[1]
    return h0
