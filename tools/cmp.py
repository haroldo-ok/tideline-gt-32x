import sys,numpy as np
from PIL import Image
sys.path.insert(0,'tools');from pal import P
out=sys.argv[1];rows=[]
for a in sys.argv[2:]:
    s,t=map(int,a.split(','))
    A=np.fromfile(f'gen/s{s}.idx',np.uint8,168*256,offset=t*168*256).reshape(168,256)
    B=np.fromfile(f'gen/d{s}.idx',np.uint8,168*256,offset=t*168*256).reshape(168,256)
    p=np.array(P[s],np.uint8)*85
    rows.append(np.hstack([p[A],p[B]]))
while len(rows)%2: rows.append(rows[0]*0)
r=np.vstack([np.hstack(rows[i:i+2]) for i in range(0,len(rows),2)])
Image.fromarray(r).resize((int(r.shape[1]*1.5),int(r.shape[0]*1.5)),0).save(out)
