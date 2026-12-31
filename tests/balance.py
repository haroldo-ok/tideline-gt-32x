import numpy as np,sys
B={'0':7,'1':7,'2':8,'3':6}
for s in sys.argv[1:]:
    L=16*B[s]/59.92;sec=[('intro',0,4),('A',4,12),('B',12,20),('A2',20,28),('C',28,36),('solo',36,44),('up',44,52)]
    print('song',s,'  rms dB per section, peak');ref=None
    for p in 'mix lead echo harm chord bass psg drums'.split():
        a=np.fromfile(f'shots/solo/{s}_{p}.raw',np.int16).reshape(-1,2).astype(float);o=[]
        for n,x,y in sec:
            w=a[int(x*L*44100):int(y*L*44100)];r=np.sqrt((w**2).mean()) if len(w) else 0;o.append(f'{n} {20*np.log10(max(r,1)/32768):6.1f}')
        print(f'  {p:6}',' '.join(o),' pk',int(abs(a).max()),'L/R',round(a[:,0].std()/max(1,a[:,1].std()),2))
