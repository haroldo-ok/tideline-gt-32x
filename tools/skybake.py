# skylines from the Genesis version's sky painter -> 56-colour strips (112 rows above the horizon, one period = 512 pixels)
import sys;sys.path.insert(0,'tools')
import numpy as np,sky
from PIL import Image
B=np.array([[0,32,8,40,2,34,10,42],[48,16,56,24,50,18,58,26],[12,44,4,36,14,46,6,38],[60,28,52,20,62,30,54,22],[3,35,11,43,1,33,9,41],[51,19,59,27,49,17,57,25],[15,47,7,39,13,45,5,37],[63,31,55,23,61,29,53,21]])/64-.5
N=56
for i,k in enumerate(('bay','forest','salt','town','mesa','aurora','city','autumn')):
    im=sky.paint(k)[8:120]*255
    q=Image.fromarray(im.astype(np.uint8)).quantize(N,method=Image.Quantize.MEDIANCUT,kmeans=3);p=np.array(q.getpalette()[:N*3]+[0]*(N*3)).reshape(-1,3)[:N].astype(float)
    p=np.round(p/255*31)*255/31                                   # what the 32X can show
    d=np.tile(B,(14,64))[:,:,None]*7;a=im+d
    idx=np.zeros((112,512),np.uint8)
    for y in range(112):idx[y]=((a[y][:,None,:]-p[None])**2*np.array([.3,.59,.2])).sum(2).argmin(1)
    top=np.bincount(idx[0]).argmax();idx[0]=top
    hz=im[104:112].reshape(-1,3).mean(0)
    grd=sky.paint(k)[121:140].reshape(-1,3).mean(0)*255
    open(f'gen/sky{i}.bin','wb').write(idx.tobytes()+np.round(p).astype(np.uint8).tobytes()+bytes(int(v) for v in hz)+bytes(int(v) for v in grd))
    Image.fromarray(p.astype(np.uint8)[idx]).save(f'gen/sky{i}.png')
