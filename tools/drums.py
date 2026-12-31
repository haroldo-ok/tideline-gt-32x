# drum kit, synthesised here (no recordings): 22 kHz signed 8-bit, played by the slave SH-2 through PWM
import numpy as np
SR=22012;R=np.random.default_rng(7)
def T(s):return np.arange(int(SR*s))/SR
def noise(n):return R.uniform(-1,1,n)
def band(x,lo,hi):F=np.fft.rfft(x);f=np.fft.rfftfreq(len(x),1/SR);F*=1/(1+(lo/np.maximum(f,1))**6)*1/(1+(f/hi)**6);return np.fft.irfft(F,len(x))
def sweep(t,a,b,tau):return np.sin(2*np.pi*np.cumsum(b+(a-b)*np.exp(-t/tau))/SR)
def fin(x,g=1.0,fade=.01):
    n=int(SR*fade);x=x.copy();x[-n:]*=np.linspace(1,0,n);x=x/abs(x).max()*g;d=np.round(x*127).astype(int);return np.append(d,[0]*(len(d)%2))
def kick():t=T(.24);x=sweep(t,210,50,.022)*np.exp(-t/.085);x=np.tanh(2.2*x)+.35*band(noise(len(t)),900,6000)*np.exp(-t/.004);return fin(x)
def snare():
    t=T(.23);body=.75*sweep(t,300,185,.012)*np.exp(-t/.05)+.35*np.sin(2*np.pi*332*t)*np.exp(-t/.035)
    n=band(noise(len(t)),1100,8500);n/=n.std();return fin(np.tanh(1.5*(body+.42*n*(np.exp(-t/.055)+.35*np.exp(-t/.012)))))
def metal(t):
    x=sum(np.sign(np.sin(2*np.pi*f*t+i)) for i,f in enumerate((2010,3041,3690,5230,5410,8040)));x=x/6+.6*noise(len(t));return band(x,5200,10500)
def hat():t=T(.055);return fin(metal(t)*np.exp(-t/.014),fade=.005)
def openhat():t=T(.27);return fin(metal(t)*np.exp(-t/.085))
def crash():t=T(1.15);x=band(metal(t)+1.2*noise(len(t)),2600,10500);return fin(x*(np.exp(-t/.30)+.5*np.exp(-t/.03)),fade=.1)
def tom(f):t=T(.28);return fin(np.tanh(1.6*sweep(t,f*1.7,f,.03)*np.exp(-t/.1))+.12*band(noise(len(t)),500,4000)*np.exp(-t/.02))
def rim():t=T(.06);return fin((np.sin(2*np.pi*1720*t)+.7*np.sin(2*np.pi*760*t))*np.exp(-t/.011)+.3*band(noise(len(t)),1500,8000)*np.exp(-t/.004),fade=.005)
def clap():
    t=T(.17);n=band(noise(len(t)),900,5200);e=sum(np.where(t>=o,np.exp(-np.maximum(t-o,0)/(.006 if o<.03 else .055)),0) for o in(0,.011,.022,.031));return fin(n*e)
def conga(f):t=T(.19);return fin(sweep(t,f*1.22,f,.012)*np.exp(-t/.09)+.2*band(noise(len(t)),1500,8000)*np.exp(-t/.006))
def shaker():t=T(.075);return fin(band(noise(len(t)),4600,10500)*np.minimum(1,t/.02)*np.exp(-np.maximum(t-.02,0)/.018))
KIT=[kick(),snare(),tom(196),tom(142),tom(98),rim(),conga(330),conga(215),hat(),openhat(),crash(),shaker(),clap()]
if __name__=='__main__':
    o=0;off=[]
    for k in KIT:off.append((o,len(k)));o+=len(k)
    open('gen/drums.c','w').write('#include "../core/types.h"\nconst s8 drum_pcm[]={'+','.join(str(v) for k in KIT for v in k)+'};\nconst u32 drum_tab[13][2]={'+','.join('{%d,%d}'%x for x in off)+'};\n');print('drums',o,'bytes')
