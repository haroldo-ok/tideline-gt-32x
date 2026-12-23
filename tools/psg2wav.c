// SN76489 log (frame, byte) -> 48 kHz mono WAV.  usage: psg2wav log frames out.wav
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
int main(int c,char**v){int N=atoi(v[2]);FILE*f=fopen(v[1],"r"),*o=fopen(v[3],"wb");double ck=3579545/16.,fps=3579545/(228.*262);long tot=N/fps*48000;
 int h[11]={0x46464952,36+tot*2,0x45564157,0x20746d66,16,0x10001,48000,96000,0x100002,0x61746164,tot*2};fwrite(h,4,11,o);
 int per[4]={1,1,1,0},vol[4]={15,15,15,15},ctr[4]={1,1,1,1},out[4]={1,1,1,0},lat=0,typ=0;unsigned lf=0x8000;int nff=0;double A[16];for(int i=0;i<16;i++)A[i]=i==15?0:.22*pow(10,-i/10.);
 unsigned long fr;unsigned b;int more=fscanf(f,"%lu %x",&fr,&b)==2;double t=0,hp=0,px=0,lp=0;long tick=0;
 for(long s=0;s<tot;s++){unsigned long cf=s/48000.*fps;
  while(more&&fr<=cf){if(b&128){lat=b>>5&3;typ=b>>4&1;if(typ)vol[lat]=b&15;else if(lat==3){per[3]=b&7;lf=0x8000;}else per[lat]=(per[lat]&0x3f0)|(b&15);}
    else if(typ)vol[lat]=b&15;else if(lat<3)per[lat]=(per[lat]&15)|((b&63)<<4);more=fscanf(f,"%lu %x",&fr,&b)==2;}
  double a=0;int n=0;t+=ck/48000;while(t>=1){t-=1;n++;for(int i=0;i<3;i++)if(--ctr[i]<=0){ctr[i]=per[i]?per[i]:1024;out[i]^=1;}
    if(--ctr[3]<=0){int r=per[3]&3;ctr[3]=r==3?(per[2]?per[2]:1024):16<<r;nff^=1;if(nff){int fb=per[3]&4?((lf^(lf>>3))&1):(lf&1);out[3]=lf&1;lf=lf>>1|fb<<15;}}
    for(int i=0;i<4;i++)a+=(i<3&&per[i]<2?1:out[i])*A[vol[i]];}
  a/=n;hp=.9985*(hp+a-px);px=a;lp+=.75*(hp-lp);double y=lp*1.1;if(y>1)y=1;if(y<-1)y=-1;short q=y*32000;fwrite(&q,2,1,o);}
 fclose(o);return 0;}
