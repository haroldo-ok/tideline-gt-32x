import course
LV=[0,2,5,7]
def tpal(i):   # terrain palette, 0..7 levels
    o=[tuple(LV[c] for c in q) for q in course.OP[i]];p=course.STAGES[i]['pal'];d=lambda c:tuple(max(0,int(v*.62)) for v in c)
    M=dict(zip(course.MATS,o));A0,A1=M['A0'],M['A1']
    return [(0,0,0),p[1][0],(7,7,7),p[4][0],p[5][0],p[5][1],p[6][0],p[7][0],p[8][0],A0,A1,M['TR'],tuple(min(7,v) for v in M['FARD']),d((7,7,7) if i in(3,) else A0),d(A1),(0,0,0)]
if __name__=='__main__':open('gen/tpal.bin','wb').write(bytes(v for i in range(8) for q in tpal(i) for v in q))
