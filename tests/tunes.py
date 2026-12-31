# walk every tune: well-formed frames, loop point on a frame, and the same chip state on the first pass and after the jump
import struct
d=open('obj/fm.bin','rb').read();S=struct.unpack('>6I',d[:24]);L=struct.unpack('>6I',d[24:48])
def walk(p,st,stop=None):
    n=0
    while p!=stop and d[p]<0xFE:
        k=d[p];p+=1;lat=0
        for b in d[p:p+k]:
            if b&0x90==0x90:st['v',b>>5&3]=b&15
            elif b&0x80:lat=b>>5&3;st['l',lat]=b&15
            else:st['h',lat]=b
        p+=k
        for port in(0,1):
            k=d[p];p+=1
            for i in range(k):
                r,v=d[p],d[p+1];p+=2
                if r==0x28:st['k',v&7]=v>>4
                else:st[port,r]=v
        k=d[p];p+=1
        for i in range(k):st['k',d[p+1]&7]=d[p+1]>>4;p+=2
        p+=1+d[p];n+=1
    return p,n
for i in range(6):
    a={};p,n0=walk(S[i],a,L[i]);assert p==L[i]
    e,n1=walk(p,a)
    if d[e]==0xFF:
        first={};walk(S[i],first,L[i]);b=dict(a)
        for j in range(60):pass
        def upto(st):
            q=L[i];tr=[]
            for _ in range(600):
                k=q;q2,_n=q,0
                # one frame
                m=dict(st);end=q
                x=q;x+=1+d[x];x+=1+2*d[x];x+=1+2*d[x];x+=1+2*d[x];x+=1+d[x];walk(q,st,x);q=x;tr.append({c:v for c,v in st.items() if c[0] in(0,1,'k','v')})
            return tr
        A,B=upto(first),upto(b);bad=sum(x!=y for x,y in zip(A[30:],B[30:]))
        print('tune',i,'intro %.1fs loop %.1fs'%(n0/59.92,n1/59.92),'state differs in',bad,'of 570 frames')
    else:print('tune',i,'one-shot %.1fs'%(n1/59.92 + n0/59.92),'keys left on:',[c for c,v in a.items() if c[0]=='k' and v])
