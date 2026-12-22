import sys,subprocess,numpy as np
from PIL import Image
sys.path.insert(0,'tools');from pal import P
ims=[]
for a in sys.argv[2:]:
    th,b,t=a.split(',')
    d=np.frombuffer(subprocess.run(['tools/world',th,'x',b,t],capture_output=True).stdout,np.uint8).reshape(192,256)
    ims.append((np.array(P[int(th)],np.uint8)*85)[d])
while len(ims)%4: ims.append(ims[0]*0)
r=np.vstack([np.hstack(ims[i:i+4]) for i in range(0,len(ims),4)])
Image.fromarray(r).resize((r.shape[1]*3//2,r.shape[0]*3//2),0).save(sys.argv[1])
