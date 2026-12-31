# where every roadside model stands, on the real ground: builds() for the packer, gen/objs<i>.bin for the renderer
import sys,struct;sys.path.insert(0,'tools');import course,re
def names():return [n for n in re.findall(r'OB\(([A-Z_]+),',open('tools/types.h').read().split('vector<ObjT> objs')[1])]
def make():
    sec=course.sections();
    builds=[]
    for i,s in enumerate(sec):
        s.update(course.STAGES[i]);b=course.build(i,s);T=course.terrain_nodes(b);o2=[]
        for n,nm,u,fl in b['obs']:   # stand everything on the real ground; nothing on water or half way up a wall
            if nm.startswith('PORTAL'):continue
            if nm=='LANTERN':u=6.7*(1 if u>0 else -1)
            nd=T[min(n,b['n']-1)]
            def mat(u):
                d=abs(u)-5.6
                for q in nd[1 if u>0 else 0]:
                    if d<=q[0]:return q[2]
                return q[2]
            flat=lambda u:abs(course.height(nd,u+.4)-course.height(nd,u-.4))<.75
            if nm in('GPOST','GSTART','GFINISH','FORKSIGN','PYLON'):o2.append((n,nm,u,fl,0.0));continue
            wet=mat(u)=='WA'
            if nm=='BOAT_A':
                if not wet:continue
            elif wet and nm=='LIGHTHOUSE':u=8.2*(1 if u>0 else -1)
            elif wet:
                if i!=6 or nm!='PYLON':continue
            sg=1 if u>0 else -1
            if not flat(u) and nm!='LANTERN':
                for a_ in(7.4,8.2,9.0,12,14,18,20):
                    if flat(sg*a_) and mat(sg*a_)!='WA':u=sg*a_;break
                else:continue
            o2.append((n,nm,u,fl,max(-20,course.height(nd,u)) if nm!='PYLON' else 0.0))
        b['obs']=o2;builds.append(b)
    return sec,builds
if __name__=='__main__':
    N=names();S=course.sections()
    for i,b in enumerate(make()[1]):
        open(f'gen/spans{i}.txt','w').write(''.join('%d %d\n'%t for t in course.b_spans(S[i]['sec'])))
        with open(f'gen/objs{i}.bin','wb') as f:
            for n,nm,u,fl,h in b['obs']:
                ref=1 if nm not in('LAMP_DAY','LAMP_TOWN','BILL_A','BILL_B','BILL_C') else -1
                flip=fl if fl is not None else (u*ref<0)
                f.write(struct.pack('<iiffii',n,N.index(nm),u,h,int(bool(flip)),int(n>b['M'] and b['fork'] and nm!='FORKSIGN')))
