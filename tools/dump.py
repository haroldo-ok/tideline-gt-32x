# object lists and bridge spans of the eight courses, from the Genesis version's course builder
import sys;sys.path.insert(0,'tools');import course,objects
S=course.sections()
for i,b in enumerate(objects.make()[1]):
    with open(f'gen/objs{i}.txt','w') as f:
        for n,nm,u,fl,h in b['obs']:
            ref=1 if nm not in('LAMP_DAY','LAMP_TOWN','BILL_A','BILL_B','BILL_C') else -1
            flip=fl if fl is not None else (u*ref<0)
            f.write(f'{n} {nm} {u:.3f} {h:.3f} {int(bool(flip))}\n')
    open(f'gen/spans{i}.txt','w').write(f"{b['M']} {int(b['fork'])}\n"+''.join('%d %d\n'%t for t in course.b_spans(S[i]['sec'])))
