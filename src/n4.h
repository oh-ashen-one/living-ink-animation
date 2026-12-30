#pragma once
#include "n3.h"
// Brush letters over a painted sky ranging from morning to deep night. INKTIME selects the palette (0..19).
struct Tm{int n=0;vector<float> d;Tm(){const char*e=getenv("INKTIME"),*r=getenv("INKDIR");n=e?atoi(e):0;d.assign(640*360,9);char f[400];snprintf(f,400,"%s/times/%d.sdf",r?r:"..",n);if(FILE*q=fopen(f,"rb")){if(fread(d.data(),4,d.size(),q)!=d.size())fprintf(stderr,"short sdf\n");fclose(q);}}
 float at(float x,float y)const{float a=cl((x/3.5556f+.5f)*640-.5f,0,638.9f),b=cl((.5f-y*.5f)*360-.5f,0,358.9f);int i=a,j=b;a-=i;b-=j;const float*p=&d[j*640+i];return (p[0]*(1-a)+p[1]*a)*(1-b)+(p[640]*(1-a)+p[641]*a)*b;}
 void gr(float x,float y,float&gx,float&gy)const{const float e=.008f;gx=at(x+e,y)-at(x-e,y);gy=at(x,y+e)-at(x,y-e);float l=sqrtf(gx*gx+gy*gy)+1e-6f;gx/=l;gy/=l;}};
static const Tm TT;
struct Sky{V a,b,e,s0,s1,t0,t1,rim;};
static Sky skyAt(float u){static const Sky K_[6]={
 {TEA*.9f,V{.10f,.28f,.50f},GOL,GOL,CRE,CRE,GOL,ORA},                     // morning
 {V{.62f,.26f,.05f},V{.42f,.08f,.20f},GOL,CRE,GOL,CRE,V{.55f,.95f,.85f},JADE},   // afternoon
 {V{.62f,.09f,.26f},V{.34f,.07f,.42f},ORA,GOL,ORA,CRE,V{1.f,.62f,.62f},MAG},      // late afternoon
 {VIO*1.2f,V{.55f,.10f,.24f},GOL,ORA,GOL,V{1.f,.84f,.62f},ORA,MAG},               // dusk
 {BLU*1.1f,VIO*1.1f,V{.30f,.80f,.80f},ICE,CRE,CRE,ICE,TEA*2.f},                    // night
 {VIO*.95f,V{.03f,.20f,.32f},ICE,SNOW,CRE,V{.86f,.92f,1.f},MAG*1.2f,VIO*2.f}};     // after midnight
 u=cl(u)*4.999f;int i=u;u-=i;Sky r;const V*p=(const V*)&K_[i],*q=(const V*)&K_[i+1];V*o=(V*)&r;for(int k=0;k<8;k++)o[k]=mix(p[k],q[k],u);return r;}
DR(d_time){float t=S.t+3.1f*TT.n;Sc S2=S;S2.t=t;Ctx c=S2.at(0,0);const Tm&T=TT;float u=T.n/19.f;Sky K_=skyAt(u);u32 sl=9000000+T.n*50000;int dr=T.n&1?-1:1;
 // the sun, later the moon, stands at another place each time
 float mx=-1.15f+2.3f*fmodf(T.n*.618f+.1f,1.f),my=.42f-.84f*fmodf(T.n*.37f+.05f,1.f),sr=.50f+.12f*R(sl,1);
 for(int i=th;i<11000;i+=nth){u32 s=H(i+sl);float u0,u1,fd;u32 g;life(s,t,1.6f+1.6f*R(s,3),u0,u1,fd,g);bool un=i%4==0;float x=(R(g,4)*2-1)*1.95f,y=(R(g,5)*2-1)*1.12f;V p[16];float w[16];float bw=un?.050f:.0022f+.021f*powf(R(g,6),2.2f),st=.016f+.026f*R(g,7),z=un?1.62f:1.45f+.1f*R(g,8);float x0=x,y0=y;
  for(int k=0;k<16;k++){p[k]=glass(x,y,z);w[k]=bw*taper(k,16);float dx=x-mx,dy=y-my,r=sqrtf(dx*dx+dy*dy),sw=expf(-r*.9f);float an=atan2f(dy,dx)+dr*(1.45f+.35f*(1-sw))+(N3(x*1.3f+T.n*3.7f,y*1.6f,t*.12f)-.5f)*(1.2f+3.4f*(1-sw));x+=cosf(an)*st;y+=sinf(an)*st;}
  float dx=x0-mx,dy=y0-my,r=sqrtf(dx*dx+dy*dy),ring=.5f+.5f*sinf(r*15.f-t*2.2f*1.f),m=N3(x0*1.4f+T.n,y0*1.4f,t*.1f+4);
  V col=un?mix(K_.a,K_.b,m)*.05f:(mix(mix(K_.a,K_.b,ss(.3f,.7f,m)),K_.e,R(g,9)<.10f+.35f*expf(-r*2.6f)*ring?.8f:0.f)+K_.s0*(.35f*expf(-r*r*4.5f)*ring))*(bri(g)*(.42f+.55f*ring*expf(-r*.8f)));
  emit(o,c,p,w,16,col,(un?.95f:.9f)*fd,u0,u1,0,.22f,g,s);}

 // letters: a dark bed, then strokes that run along the letter, then a bright line on the edge
 Ctx L=c;L.in=ss(-.12f,.20f,S.t);
 for(int i=th;i<9000;i+=nth){u32 s=H(i+sl+20000);float x=(R(s,4)*2-1)*1.7f,y=(R(s,5)*2-1)*.95f,d=T.at(x,y);if(d>.018f)continue;V p[8];float w[8];float gx,gy;T.gr(x,y,gx,gy);for(int k=0;k<8;k++){float q=(k/7.f-.5f)*.13f;p[k]=glass(x-gy*q,y+gx*q,1.32f);w[k]=.026f*taper(k,8);}emit(o,L,p,w,8,INK*.7f,.96f,0,1,0,.02f,s,s);}
 for(int i=th;i<21000;i+=nth){u32 s=H(i+sl+30000);float u0,u1,fd;u32 g;life(s,t,.9f+.9f*R(s,3),u0,u1,fd,g);bool ed=i%9==0,bs=i%6==1;float x=(R(g,4)*2-1)*1.7f,y=(R(g,5)*2-1)*.95f,d=T.at(x,y);float bw=ed?.0035f+.0045f*R(g,6):bs?.026f:.004f+.020f*powf(R(g,6),1.6f);float gx,gy;
  if(ed){if(fabsf(d)>.05f)continue;}else if(d>-bw*.7f)continue;
  V p[16];float w[16];float st=(ed?.010f:.009f)*(.7f+.8f*R(g,7)),sd=R(g,8)<.5f?-1:1,x0=x,y0=y;float want=ed?-.006f:min(d,-bw*.85f);
  for(int k=0;k<16;k++){d=T.at(x,y);T.gr(x,y,gx,gy);float e=ed?d-want:max(0.f,d+bw*.85f);x-=gx*e;y-=gy*e;p[k]=glass(x,y,(bs?1.27f:ed?1.17f:1.20f+.05f*R(g,12)));w[k]=bw*taper(k,16);float a=(ed?0:(N3(x*3+T.n,y*3,t*.3f)-.5f)*1.5f);float tx=-gy*sd,ty=gx*sd;x+=(tx*cosf(a)-ty*sinf(a))*st;y+=(tx*sinf(a)+ty*cosf(a))*st;}
  float m=N3(x0*2.2f+9,y0*2.6f,t*.25f+T.n);V col=ed?mix(CRE,K_.t0,.6f)*(.45f+.5f*R(g,9)):bs?mix(K_.t0,K_.t1,m)*.34f:mix(mix(K_.t0,K_.t1,ss(.36f,.66f,m)),K_.rim,R(g,10)<.20f?.8f:0.f)*(.20f+.62f*powf(R(g,11),1.2f));
  emit(o,L,p,w,16,col,.95f*fd,bs?0:u0,bs?1:u1,0,bs?.05f:.20f,g,s);}
 fall(o,c,sl+46000,70,th,nth,{-3,-1,-1.5f},{3,4,1},.35f,.09f,.020f,K_.e,K_.t0,.25f,.7f);}
#define SET4 SC1(time,2,MV,K(0,3,1.5f,1.5f,1.1f),K(0,3,1.5f,1.5f,1.1f))
