# 512x176 periodic skylines, horizon at row 120, painted procedurally.  returns float RGB 0..1
import numpy as np
W,H,HZ=512,176,120
hx=lambda s:np.array([int(s[i:i+2],16)/255 for i in(0,2,4)])
def rnd(seed):return np.random.RandomState(seed)
def ridge(seed,octs,amp,rough=.55):
    r=rnd(seed);x=np.arange(W)/W*2*np.pi;y=np.zeros(W);a=1
    for o in octs:
        p=r.rand()*6.28;y+=a*(1-np.abs(np.sin(x*o/2+p)))*1.0 if o%2==0 else a*(.5+.5*np.sin(x*o+p));a*=rough
    y-=y.min();return y/y.max()*amp
def grad(im,stops):
    ys=np.array([s[0] for s in stops]);c=np.array([hx(s[1]) for s in stops])
    for k in range(3):im[:,:,k]=np.interp(np.arange(H),ys,c[:,k])[:,None]
def layer(im,h,cl,cd,snow=None,sl=99,shade=6,base=HZ,tex=0,seed=0):
    r=rnd(seed+99);slope=np.convolve(np.r_[h[-4:],h,h[:4]],np.ones(5)/5,'same')[4:-4];s=np.roll(slope,-2)-np.roll(slope,2)
    for x in range(W):
        top=int(round(base-h[x]))
        for y in range(max(0,top),base):
            d=(y-top);ph=s[x]*1.2+np.sin((x+d*(1.0+.5*np.sin(x*.05+seed)))*2*np.pi*16/W+seed)*tex+.25*np.sin(d*.6+x*.4)
            c=cl if ph>0 else cd
            if snow is not None and h[x]-d>sl+2.5*np.sin(x*2*np.pi*20/W):c=snow if ph>-.4 else snow*.78
            im[y,x]=c
def disc(im,cx,cy,r,c,bars=False):
    yy,xx=np.mgrid[:H,:W];d=np.hypot((xx-cx+W/2)%W-W/2,yy-cy);m=d<r
    if bars:m&=~((yy>cy)&((yy-int(cy))%5<((yy-cy)/r*4)))
    im[m]=c
def cloud(im,cx,cy,w,c,c2,seed):
    r=rnd(seed);yy,xx=np.mgrid[:H,:W]
    m=np.zeros((H,W),bool)
    for i in range(6):
        t=(i-2.5)/2.5;ex,ey,er=cx+t*w*.8,cy-(1-t*t)*w*.13*(0.6+r.rand()),w*(.16+.10*r.rand())*(1.15-abs(t)*.6)
        m|=(((xx-ex+W/2)%W-W/2)/1.7)**2+(yy-ey)**2<er*er
    m&=yy<cy+2;im[m]=c;m2=m&(yy>cy-w*.045);im[m2]=c2
def stars(im,n,seed,lim):
    r=rnd(seed)
    pat=[(r.randint(64),r.randint(64)) for _ in range(n)]
    for x,y in pat:
        for a in range(0,W,64):
            for b in range(0,lim,64):
                if y+b<lim:im[y+b,x+a]=(1,1,1) if (x+y)%3 else (.6,.7,1)
def paint(kind):
    im=np.zeros((H,W,3));L=lambda s:hx(s)
    if kind=='bay':
        grad(im,[(0,'1060d8'),(50,'2090f0'),(95,'70c8f8'),(120,'d0f0f8')]);disc(im,380,58,13,L('fffce0'))
        for a in((60,66,44,1),(190,50,56,2),(300,74,36,3),(455,82,46,4)):cloud(im,*a[:3],L('ffffff'),L('c8e8f8'),a[3])
        h=ridge(5,[2,3,6,11],20);h=np.maximum(0,h-7)*1.25;layer(im,h,L('60b0a0'),L('3c8890'),tex=.5,seed=3);im[HZ:]=L('0890d0')
        for x in range(0,W,16):im[HZ+2:HZ+3,x:x+7]=L('90e0f0')
    elif kind=='forest':
        grad(im,[(0,'3888e0'),(60,'70b8f0'),(105,'c0e8f0'),(120,'f0f8e0')])
        for a in((90,60,50,11),(330,72,60,12)):cloud(im,*a[:3],L('ffffff'),L('d0e4f0'),a[3])
        layer(im,ridge(21,[2,3,5,9,17],50),L('90b0c8'),L('6890b0'),L('ffffff'),36,tex=.7,seed=5);h=ridge(9,[3,4,7],20)+4
        for x in range(W):h[x]+=4*abs(((x*1.0)%8)-4)/4*(1+.4*np.sin(x*.7))
        layer(im,h,L('2c7848'),L('1c5838'),tex=.8,seed=6);im[HZ:]=L('206030')
    elif kind=='salt':
        grad(im,[(0,'5868d8'),(50,'9080e8'),(90,'e8a0d8'),(120,'ffd8d0')]);disc(im,256,84,15,L('fff8e8'))
        for a in((70,52,60,21),(400,64,70,22)):cloud(im,*a[:3],L('ffe0f0'),L('e0a8e0'),a[3])
        h=ridge(31,[2,5,7,13],26);h=np.maximum(0,h-5);layer(im,h,L('a888c8'),L('8068b0'),tex=.6,seed=7)
        im[HZ:]=L('f0d8f0')
        for x in range(W):   # mirrored hills in the wet salt
            n=int(h[x]*.45);im[HZ+2:HZ+2+n,x]=L('c8a8d8')
    elif kind=='town':
        grad(im,[(0,'6048b0'),(45,'c06098'),(80,'f89068'),(120,'ffd898')]);disc(im,150,92,18,L('fff0a0'))
        for a in((330,58,70,31),(470,76,44,32)):cloud(im,*a[:3],L('ffc0a0'),L('e07888'),a[3])
        h=ridge(41,[2,3,7],34);h=np.maximum(0,h-10)*1.2;h=np.maximum(h,34*np.exp(-((np.arange(W)-300)/62.)**2));layer(im,h,L('a06088'),L('784878'),tex=.5,seed=9);r=rnd(4)
        for i in range(46):   # white houses climbing a hill
            x=(300+int(r.randn()*40))%W;w=5+r.randint(6);t=5+r.randint(5);hh=max(0,min(h[x],h[(x+w)%W])-3);y=int(HZ-hh*(1-i/46.))
            for q in range(w):
                c=L('fff8f0') if q<w*.65 else L('c8a8c8');im[max(0,y-t):min(y+5,HZ),(x+q)%W]=c
            if i%5==0:
                for q in range(w):im[y-t-int(np.sqrt(max(0,(w/2)**2-(q-w/2)**2))):y-t,(x+q)%W]=L('4060c0')
        im[HZ:]=L('3868b0')
        for x in range(0,W,8):im[HZ+1:HZ+3,x:x+4]=L('f8c080')
    elif kind=='mesa':
        grad(im,[(0,'2070c8'),(50,'58a8e0'),(90,'f8d0a0'),(120,'ffe8b0')]);disc(im,420,66,14,L('fffce8'))
        for lay,(cl,cd,n,mh) in enumerate((('e09868','c07850',9,30),('d05828','983818',6,46))):
            r=rnd(51+lay);h=np.zeros(W)
            for i in range(n):
                c=(i+.3*r.rand())*W/n;w=(14+r.randint(18))*(1.3 if lay==0 else 1);t=mh*(.45+.55*r.rand())
                x=np.abs((np.arange(W)-c+W/2)%W-W/2);h=np.maximum(h,np.clip((w+7-x)*t/7.,0,t));h=np.maximum(h,np.clip((w+26-x)*.45,0,t*.4))
            for x in range(W):
                top=int(HZ-h[x]);
                for y in range(top,HZ):
                    sh=np.sin(x*2*np.pi*(24+lay*8)/W+np.sin(x*.11)*1.0)>.1;b=(HZ-y)//5%3==0
                    im[y,x]=L(cl)*(1 if not b else .88) if sh else L(cd)
        im[HZ:]=L('d87838')
    elif kind=='aurora':
        grad(im,[(0,'040820'),(60,'0c1848'),(105,'203878'),(120,'4868a8')]);stars(im,9,3,90)
        for x in range(W):
            t=x/W*2*np.pi
            for k,(c,col) in enumerate(((44,'30f0a0'),(66,'40c8f0'),(80,'a858f0'))):
                b=c+10*np.sin(3*t+k*2)+5*np.sin(7*t+k);n=22+7*np.sin(5*t+k*3)
                for y in range(int(b-n),int(b)):
                    a=(max(0,y-(b-n))/n)**1.3*(.72+.28*np.sin(24*t+np.sin(5*t)*3));
                    if 0<=y:im[y,x]=im[y,x]*(1-a)+hx(col)*a
        layer(im,ridge(61,[2,3,5,8,13],60),L('6888c8'),L('304880'),L('f0f8ff'),30,tex=.9,seed=12);im[HZ:]=L('90b0e0')
    elif kind=='city':
        grad(im,[(0,'100830'),(50,'381060'),(90,'a02878'),(120,'f86858')]);stars(im,10,5,56);disc(im,96,66,15,L('fff0b0'))
        r=rnd(71)
        # solid blocks seen corner-on: a lit and a dark face, edges running down to the horizon, stepped tops
        def block(x,wl,wr,t,ca,cb,wa,wb,tier):
            for x0,l,r_,h0,h1 in ((x,wl,wr,0,t),)+(((x,max(2,wl*5//8),max(2,wr*5//8),t,t+tier),) if tier else ()):
                for q in range(-l,r_):
                    d=(-q-1) if q<0 else q;f=1-.018*d;y0=HZ-int(round(h1*f));y1=HZ-int(round(h0*f)) if h0 else HZ;X=(x0+q)%W
                    im[min(y0,y1):y1,X]=ca if q<0 else cb
                    if wa is None or d%4==0 or d>=(l if q<0 else r_)-1:continue
                    for k,h in enumerate(range(h0+4,h1-2,5)):
                        if (k*7+(d//4)*5+x*3+(q<0))%5<3:y=HZ-int(round((h+2)*f));im[y:y+2,X]=wa if q<0 else wb
        x=0
        while x<W-6:
            a,b=4+r.randint(5),5+r.randint(6);block(x+a,a,b,16+r.randint(26),L('803878'),L('602868'),None,None,r.randint(2)*(4+r.randint(7)));x+=a+b+r.randint(5)
        x=4;i=0
        while x<W-26:
            a,b=8+r.randint(8),7+r.randint(8);t=12+r.randint(26);c=x+a;i+=1;z=r.randint(3)*(3+r.randint(5));w=(L('ffd058'),L('d08840')) if i%3 else (L('60d8f0'),L('3888b8'))
            block(c,a,b,t,L('483078'),L('201848'),*w,z)
            if i%3==1:im[HZ-t-z-7:HZ-t-z,c%W]=L('f86858')
            x+=a+b+r.randint(14)
        im[HZ:]=L('101050')
        for i in range(60):x=r.randint(W);y=HZ+2+r.randint(20);im[y,np.arange(x,x+5)%W]=L('f86858') if i%2 else L('ffd058')
    elif kind=='autumn':
        grad(im,[(0,'3880d0'),(60,'80b8e8'),(100,'f8e8c0'),(120,'fff0c0')])
        for a in((130,56,60,41),(260,70,40,42),(430,60,56,43)):cloud(im,*a[:3],L('ffffff'),L('e0e0e8'),a[3])
        layer(im,ridge(81,[2,3,5],36),L('a8a0b8'),L('8888a8'),tex=.4,seed=15);h=ridge(83,[3,4,6],18)+5
        for x in range(W):h[x]+=2.5*abs(np.sin(x*2*np.pi*40/W))
        layer(im,h,L('d07828'),L('a05020'),tex=1.1,seed=16);im[HZ:]=L('b0a038')
    return np.clip(im,0,1)
if __name__=='__main__':
    from PIL import Image
    o=Image.new('RGB',(1040,740))
    for i,k in enumerate(('bay','forest','salt','town','mesa','aurora','city','autumn')):o.paste(Image.fromarray((paint(k)*255).astype(np.uint8)),((i%2)*520,(i//2)*184))
    o.save('gen/sky.png')
