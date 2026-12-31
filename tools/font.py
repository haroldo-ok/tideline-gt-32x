# 5x7 font -> a few rectangles per letter
import json
G=json.load(open('tools/font.json'));G['.']=[0,0,0,0,0,12,12];ch="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 !/-."
def rects(g):                                  # wide rows first, then vertical strokes
    m=[[g[y]>>(4-x)&1 for x in range(5)] for y in range(7)];r=[]
    while any(map(any,m)):
        b=max(((w*h,w,-y,-x,h) for y in range(7) for x in range(5) for w in range(1,6-x) for h in range(1,8-y) if all(m[y+j][x+i] for j in range(h) for i in range(w))))
        _,w,y,x,h=b;y=-y;x=-x;r.append((x<<4|y,w<<4|h))
        for j in range(h):
            for i in range(w):m[y+j][x+i]=0
    return r
o=[]
for c in ch:
    r=rects(G[c]);b=[len(r)]+[v for q in r for v in q];assert len(b)<=24,(c,len(b));o.append(b+[0]*(24-len(b)))
open('gen/font.c','w').write('#include "../core/types.h"\nconst u8 glyphrect[41][24]={'+','.join('{'+','.join(map(str,b))+'}' for b in o)+'};\n')
