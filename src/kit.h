#pragma once
// Sculpting with strokes: lay living strokes on any distance field (sdfK), any parametric surface (surfK) or any tube (tubeK).
#include "ground.h"
const V BLK{.02f,.01f,.05f},BLU{.03f,.13f,.42f},RED{.55f,.02f,.05f},ICE{.42f,.75f,.95f},ROS{.95f,.30f,.38f},BONE{.85f,.72f,.55f};
struct Sty{float Ln=.2f,bw=.012f,per=1.4f,dry=.3f,al=.93f,under=.3f,ubw=.035f;V ucol{.010f,.006f,.018f};bool both=false;float fly=0;bool clip=false;V ref{0,0,0};};
static float soft(u32 g){return .72f+.50f*R(g,11);}
static float bri(u32 g){return .22f+1.45f*powf(R(g,11),1.9f);}
static V lit(V p,V n,u32 g,V key,V kc,V rc,V amb,float pw=1.5f){V v=norm(cam.o-p);float a=powf(cl(dot(n,norm(key-p))),pw),r=powf(1-cl(fabsf(dot(n,v))),2.2f);return (amb+kc*a+rc*r)*bri(g);}
// --- distance field helpers
static float smn(float a,float b,float k){float h=max(k-fabsf(a-b),0.f)/k;return min(a,b)-h*h*k*.25f;}
static float smx(float a,float b,float k){return -smn(-a,-b,k);}
static float ell(V p,V c,V r){V q=p-c;V a{q.x/r.x,q.y/r.y,q.z/r.z};float k0=len(a);V b{a.x/r.x,a.y/r.y,a.z/r.z};float k1=len(b);return k1<1e-5f?-min(r.x,min(r.y,r.z)):k0*(k0-1)/k1;}
static float cap(V p,V a,V b,float ra,float rb){V e=b-a,q=p-a;float h=cl(dot(q,e)/(dot(e,e)+1e-9f));return len(q-e*h)-(ra+(rb-ra)*h);}
static float boxd(V p,V c,V h,float r){V q{fabsf(p.x-c.x)-h.x+r,fabsf(p.y-c.y)-h.y+r,fabsf(p.z-c.z)-h.z+r};V m{max(q.x,0.f),max(q.y,0.f),max(q.z,0.f)};return len(m)+min(max(q.x,max(q.y,q.z)),0.f)-r;}
struct Fr{V o,x,y,z;float s;V in(V p)const{V q=p-o;return V{dot(q,x),dot(q,y),dot(q,z)}*(1/s);}V out(V l)const{return o+(x*l.x+y*l.y+z*l.z)*s;}V dir(V l)const{return x*l.x+y*l.y+z*l.z;}};
static Fr frame(V o,float yaw,float s,float pitch=0,float roll=0){V f{sinf(yaw)*cosf(pitch),sinf(pitch),cosf(yaw)*cosf(pitch)};V x=norm(cross(V{0,1,0},f)),y=cross(f,x);Fr r;r.o=o;r.z=f;r.x=x*cosf(roll)+y*sinf(roll);r.y=y*cosf(roll)-x*sinf(roll);r.s=s;return r;}
// D(local p)->local distance. Dir(local p, local n)->preferred stroke direction (local). Col(world p, world n, local p, g)->colour
template<class D,class Dr,class Cl> static void sdfK(Out&o,const Ctx&c,const Fr&F,V lo,V hi,u32 salt,int cnt,int th,int nth,const Sty&S,D d,Dr dr,Cl col){
 auto grad=[&](V p){const float e=.006f;float a=d(V{p.x+e,p.y-e,p.z-e}),b=d(V{p.x-e,p.y-e,p.z+e}),q=d(V{p.x-e,p.y+e,p.z-e}),r=d(V{p.x+e,p.y+e,p.z+e});return norm(V{a-b-q+r,-a-b+q+r,-a+b-q+r});};
 for(int i=th;i<cnt;i+=nth){u32 s=H(i+salt);float u0,u1,fd;u32 g;life(s,c.t,S.per*(.6f+.8f*R(s,3)),u0,u1,fd,g);bool un=R(s,2)<S.under;
  V p{lo.x+(hi.x-lo.x)*R(g,4),lo.y+(hi.y-lo.y)*R(g,5),lo.z+(hi.z-lo.z)*R(g,6)};float e=9;V n{0,1,0};for(int k=0;k<5;k++){e=d(p);n=grad(p);p=p-n*e;if(fabsf(e)<.004f)break;}if(fabsf(d(p))>.02f)continue;
  V wp=F.out(p),wn=F.dir(n);if(!S.both&&dot(wn,norm(cam.o-wp))<-.12f)continue;
  const int N=10;V q[N];float w[N];float L=(un?1.1f:.4f+1.1f*R(g,7))*S.Ln,bw=un?S.ubw*(.6f+.7f*R(g,8)):S.bw*(.18f+1.1f*powf(R(g,8),2.4f)),tw=(R(g,9)-.5f)*(un?.6f:.9f);V m=wp,mn=wn,ml=p;float lift=un?-.022f:.004f+.010f*R(g,10);
  for(int k=0;k<N;k++){q[k]=F.out(p+n*lift);w[k]=bw*F.s*taper(k,N);if(k==N/2){m=q[k];mn=F.dir(n);ml=p;}V t=dr(p,n);t=t-n*dot(t,n);float tl=min(1.f,len(t)*1.7f);t=norm(t)*tl;V sd=cross(n,t);p=p+(t*cosf(tw)+sd*sinf(tw))*(L/(N-1));n=grad(p);p=p-n*d(p);}
  if(S.fly>0&&R(s,15)<S.fly){for(int k=0;k<N;k++)q[k]=q[k]+(nv(q[k]*1.7f+V{0,-c.t*.4f,R(s,16)*9})*.5f+mn*.3f)*(F.s*.5f*powf(k/float(N-1),1.6f)*R(g,17));}
  V cc=un?S.ucol:col(m,mn,ml,g);if(emit(o,c,q,w,N,cc,(un?.95f:S.al)*fd,u0,u1,0,un?.05f:S.dry*(.6f+.8f*R(g,14)),g,s)&&un)o.v.back().z+=2.4f*S.ubw*F.s;}}
// P(u,v)->world point. Strokes run along u (ax 0) or v (ax 1).
template<class P,class Cl> static void surfK(Out&o,const Ctx&c,u32 salt,int cnt,int th,int nth,const Sty&S,int ax,P pos,Cl col){
 for(int i=th;i<cnt;i+=nth){u32 s=H(i+salt);float u0,u1,fd;u32 g;life(s,c.t,S.per*(.6f+.8f*R(s,3)),u0,u1,fd,g);bool un=R(s,2)<S.under;float u=R(g,4),v=R(g,5);const float e=.004f;V p0=pos(u,v),du=(pos(u+e,v)-p0)*(1/e),dv=(pos(u,v+e)-p0)*(1/e);V n=norm(cross(du,dv));if(!S.both&&dot(n,norm(cam.o-p0))<-.12f)continue;
  if(dot(n,cam.o-p0)<0)n=n*-1.f;float sp=max(1e-3f,len(ax?dv:du)),L=(un?1.1f:.35f+1.1f*R(g,7))*S.Ln/sp,sk=(R(g,9)-.5f)*.35f*S.Ln/max(1e-3f,len(ax?du:dv));const int N=12;V q[N];float w[N];float bw=un?S.ubw*(.6f+.7f*R(g,8)):S.bw*(.18f+1.1f*powf(R(g,8),2.4f)),lift=(un?-.6f:.3f+R(g,10))*S.bw;
  for(int k=0;k<N;k++){float x=k/float(N-1);float a=(ax?v:u)+L*(x-.5f),b=(ax?u:v)+sk*x;if(S.clip){a=cl(a);b=cl(b);}q[k]=(ax?pos(b,a):pos(a,b))+n*lift;w[k]=bw*taper(k,N);}
  if(S.fly>0&&R(s,15)<S.fly)for(int k=0;k<N;k++)q[k]=q[k]+(nv(q[k]*1.3f+V{0,-c.t*.4f,R(s,16)*9})*.5f+n*.2f)*(powf(k/float(N-1),1.6f)*R(g,17)*S.Ln*2);
  V cc=un?S.ucol:col(q[N/2],n,u,v,g);if(emit(o,c,q,w,N,cc,(un?.95f:S.al)*fd,u0,u1,0,un?.05f:S.dry*(.6f+.8f*R(g,14)),g,s)&&un)o.v.back().z+=2.2f*S.ubw;}}
// tube round curve C(s), radius r(s), s in 0..1
template<class Cv,class Rd,class Cl> static void tubeK(Out&o,const Ctx&c,u32 salt,int cnt,int th,int nth,const Sty&S,float twist,Cv C,Rd rad,Cl col){
 auto pos=[&](float u,float v){const float e=.003f;V a=C(u),d=norm(C(u+e)-C(u-e)),x,y;if(dot(S.ref,S.ref)>.1f){x=norm(cross(S.ref,d));y=cross(d,x);}else frameOf(d,x,y);float an=v*6.2832f+u*twist,r=rad(u);return a+(x*cosf(an)+y*sinf(an))*r;};
 surfK(o,c,salt,cnt,th,nth,S,0,pos,col);}
// free strokes: F(i,g,fd,q,w,N,col,al,glow) fills one stroke
template<class F> static void freeK(Out&o,const Ctx&c,u32 salt,int cnt,int th,int nth,float per,F f){for(int i=th;i<cnt;i+=nth){u32 s=H(i+salt);float u0,u1,fd;u32 g;life(s,c.t,per*(.6f+.8f*R(s,3)),u0,u1,fd,g);V q[14];float w[14];V col{0,0,0};float al=.9f,gl=0,dry=.25f;if(!f(i,s,g,q,w,col,al,gl,dry))continue;emit(o,c,q,w,14,col,al*fd,u0,u1,gl,dry,g,s);}}
// --- a human head: unit = chin to crown, looks along +z. op = mouth open 0..1, ec = eyes closed
static float headD(V p,float op,float eyes=1){V q=p;q.x=fabsf(q.x);float jd=op*.13f;
 float d=ell(p,{0,.17f,-.06f},{.345f,.37f,.44f});d=smn(d,ell(p,{0,-.08f,.10f},{.275f,.38f,.29f}),.10f);d=smn(d,ell(p,{0,-.33f-jd,.13f},{.185f,.17f,.22f}),.10f);
 d=smn(d,cap(q,{0,.13f,.36f},{.17f,.125f,.29f},.045f,.045f),.07f);d=smn(d,cap(p,{0,.08f,.37f},{0,-.085f,.475f},.026f,.045f),.05f);d=smn(d,cap(q,{0,-.10f,.42f},{.045f,-.11f,.385f},.035f,.028f),.03f);
 d=smn(d,ell(q,{.185f,-.06f,.24f},{.085f,.07f,.09f}),.09f);d=smn(d,ell(p,{0,-.445f-jd,.285f},{.075f,.055f,.06f}),.08f);
 d=smx(d,-ell(q,{.135f,.045f,.40f},{.080f,.050f,.085f}),.05f);
 d=smn(d,cap(q,{0,-.215f,.395f},{.075f,-.232f,.345f},.026f,.014f),.022f);d=smn(d,cap(q,{0,-.275f-jd,.385f},{.065f,-.268f-jd*.9f,.34f},.028f,.014f),.022f);
 d=smx(d,-ell(p,{0,-.247f-jd*.5f,.40f},{.045f+.035f*op,.004f+jd*.62f,.16f}),.018f);
 if(eyes>0)d=min(d,ell(q,{.132f,.045f,.283f},{.062f,.052f*eyes+.006f,.062f}));
 d=smn(d,ell(q,{.335f,.0f,-.05f},{.035f,.10f,.065f}),.04f);d=smn(d,cap(p,{0,-.30f,-.13f},{0,-.95f,-.20f},.165f,.185f),.09f);return d;}
// strokes run round the features: across the slope, mostly downwards
static V flowDir(V p,V n){V f=nv(p*2.1f+V{5,1,2});return norm(cross(n,V{.35f,.15f+.4f*f.x,1})+f*.35f);}
// --- a hand as capsules in local space: +y fingers, +x thumb side, +z back of the hand. curl per finger; nf fingers (4 normal, 5 = one too many)
struct Hnd{int n=0;V a[26],b[26];float ra[26],rb[26];void c(V p,V q,float r,float s){a[n]=p;b[n]=q;ra[n]=r;rb[n]=s;n++;}
 float d(V p)const{float m=9;for(int i=0;i<n;i++){float e=cap(p,a[i],b[i],ra[i],rb[i]);m=smn(m,e,i<6?.06f:.022f);}return m;}};
static Hnd mkHand(const float*curl,float extra,float spread){Hnd h;h.c({.10f,-2.1f,0},{0,-.16f,0},.150f,.080f);h.c({-.09f,-.13f,0},{-.12f,.24f,0},.062f,.056f);h.c({-.03f,-.13f,0},{-.045f,.29f,.01f},.066f,.058f);h.c({.03f,-.13f,0},{.045f,.29f,.01f},.066f,.058f);h.c({.09f,-.12f,0},{.115f,.26f,0},.060f,.054f);
 {V a{.08f,-.09f,-.01f},m{.225f,.075f,-.045f-.06f*curl[4]},e{.295f,.215f,-.075f-.13f*curl[4]},f{.315f,.32f,-.10f-.20f*curl[4]};h.c(a,m,.070f,.052f);h.c(m,e,.050f,.042f);h.c(e,f,.042f,.032f);}
 const float L[5]={.33f,.41f,.44f,.38f,.30f};int nf=extra>.01f?5:4;for(int f=0;f<nf;f++){float x4[4]={-.125f,-.045f,.040f,.118f},x5[5]={-.150f,-.082f,-.010f,.060f,.126f};float l4[4]={.30f,.385f,.415f,.375f};float x,l;if(nf==5){float xa=f==0?x4[0]:x4[f-1];x=xa+(x5[f]-xa)*extra;l=(f==0?.0f:l4[f-1])*(1-extra)+L[f]*extra;}else{x=x4[f];l=l4[f];}
  float cu=curl[nf==5?min(3,f):f],fan=x*1.6f*spread,r=.043f-(nf==5?.004f*extra:0);V b{x,.28f-.10f*fabsf(x)*3*fabsf(x),0};float an=0;V p=b;const float seg[3]={.46f,.30f,.24f};for(int k=0;k<3;k++){an+=cu*(k==0?.7f:1.f);V d=norm(V{fan,1,0});V dd{d.x*cosf(an),d.y*cosf(an),-sinf(an)};V q=p+dd*(l*seg[k]);h.c(p,q,r*(1-.10f*k),r*(1-.10f*(k+1)));p=q;}}return h;}
static V handDir(V p,V n){return norm(V{.12f*sinf(p.y*9),1,.1f});}
// --- a person in a coat: pose 0 = arms down, 1 = holding a phone up to the face; sit 0..1
struct Per{V b;float yaw,sc,phone,ph,bowd;};
static float perD(V p,float phone,float bow,float ph){float d;V hd{0,1.50f-.05f*bow,.05f+.11f*bow};d=ell(p,hd,{.082f,.115f,.098f});V q=p;q.x=fabsf(q.x);d=smn(d,cap(p,{0,1.28f,0},hd,.052f,.05f),.04f);
 d=smn(d,cap(q,{.0f,1.24f,-.01f},{.155f,1.22f,-.01f},.085f,.06f),.06f);d=smn(d,ell(p,{0,1.02f,0},{.185f,.32f,.125f}),.08f);d=smn(d,cap(q,{.055f,.80f,0},{.085f,.06f,0},.115f,.085f),.09f);
 V el{.225f,.97f,.02f+.05f*phone},ha=mix(V{.215f,.72f,.05f},V{.055f,1.16f,.30f},phone);d=smn(d,cap(q,{.18f,1.21f,-.01f},el,.056f,.045f),.03f);d=smn(d,cap(q,el,ha,.045f,.036f),.03f);return d;}
template<class Cl> static void person(Out&o,const Ctx&c,const Per&P,u32 salt,int cnt,int th,int nth,Cl col,float al=1){if(al<.02f)return;Fr F=frame(P.b,P.yaw,P.sc);Sty S;S.Ln=.13f;S.bw=.0062f;S.ubw=.034f;S.per=1.4f;S.under=.42f;S.dry=.22f;S.al=.93f*al;float t=c.t;float sw=.012f*sinf(t*.8f+P.ph);
 sdfK(o,c,F,{-.3f,.0f,-.2f},{.3f,1.66f,.35f},salt,cnt,th,nth,S,[&](V p){p.x-=sw*p.y;return perD(p,P.phone,P.bowd,P.ph);},[](V p,V n){return norm(V{.10f*sinf(p.y*7),-1,.05f});},col);}
// glow: soft round light made of short arcs
static void glowBall(Out&o,const Ctx&c,u32 salt,int cnt,int th,int nth,V b,float r,V core,V outc,float pw,float al=1){freeK(o,c,salt,cnt,th,nth,.8f,[&](int i,u32 s,u32 g,V*q,float*w,V&col,float&a,float&gl,float&dry){float rr=r*powf(R(g,4),1.5f)+r*.02f,a0=R(g,5)*6.2832f+c.t*.5f,ar=.6f+1.6f*R(g,6);for(int k=0;k<14;k++){float x=k/13.f,an=a0+ar*x,rq=rr*(1-.12f*x);q[k]=b+(cam.r*cosf(an)+cam.u*sinf(an))*rq;w[k]=r*(.015f+.05f*R(g,7))*taper(k,14);}float e=expf(-rr/r*3.f);col=mix(outc,core,e)*(pw*(.08f+e)*(.4f+.9f*R(g,8)));a=(.35f+.6f*e)*al;gl=.35f;dry=.2f;return true;});}
// dust and drifting threads that keep the black alive
static void dust(Out&o,const Ctx&c,u32 salt,int cnt,int th,int nth,V a,V b,float pw,float R0=3.5f){freeK(o,c,salt,cnt,th,nth,3.2f,[&](int i,u32 s,u32 g,V*q,float*w,V&col,float&al,float&gl,float&dry){V p{(R(g,4)*2-1)*R0,-.3f+4.6f*R(g,5),(R(g,6)*2-1)*R0-1};float L=.02f+.09f*R(g,7)*R(g,7),an=R(g,8)*6.28f;for(int k=0;k<14;k++){float x=k/13.f;q[k]=p+V{cosf(an)*L*x,L*x*sinf(an)+.05f*sinf(x*2+an+c.t*.6f)*.3f,.03f*sinf(an*3+x*3)}+nv(V{p.x,p.y-c.t*.12f,p.z})*.14f;w[k]=.0032f*taper(k,14);}if(len(q[7]-cam.o)<1.f)return false;col=mix(a,b,R(g,9))*(pw*(.08f+.9f*powf(R(g,10),4)));al=.75f;gl=.25f;return true;});}
// the drawn features of a face (lids, brow, nostril, lips, jaw, ear), laid on the surface of the head so it reads at once
template<class Cl> static void faceLines(Out&o,const Ctx&c,const Fr&F,float op,u32 salt,int per_,int th,int nth,float bw,float al,Cl col,float eyes=1){
 static const float LN[][5][2]={{{.062f,.040f},{.095f,.078f},{.135f,.088f},{.175f,.072f},{.205f,.038f}},{{.062f,.040f},{.10f,.016f},{.14f,.008f},{.178f,.018f},{.205f,.038f}},{{.045f,.115f},{.09f,.150f},{.14f,.162f},{.19f,.150f},{.235f,.112f}},
  {{.0f,-.228f},{.028f,-.212f},{.055f,-.222f},{.075f,-.236f},{.092f,-.250f}},{{.0f,-.262f},{.03f,-.292f},{.055f,-.288f},{.075f,-.272f},{.092f,-.252f}},{{.018f,-.125f},{.035f,-.140f},{.055f,-.130f},{.064f,-.108f},{.056f,-.085f}},
  {{.0f,-.49f},{.08f,-.475f},{.155f,-.41f},{.215f,-.31f},{.262f,-.18f}},{{.02f,.12f},{.034f,.06f},{.036f,.0f},{.042f,-.05f},{.058f,-.085f}},{{.115f,-.10f},{.135f,-.15f},{.135f,-.20f},{.125f,-.25f},{.11f,-.30f}}};
 for(int i=th;i<9*2*per_;i+=nth){int L=(i/2)%9,sd=i&1?1:-1;u32 s=H(i+salt);float u0,u1,fd;u32 g;life(s,c.t,.9f+.8f*R(s,3),u0,u1,fd,g);const int N=12;V q[N];float w[N];float a=R(g,4)*.65f,b=min(1.f,a+.3f+.3f*R(g,5));float jx=(R(g,6)-.5f)*.010f,jy=(R(g,7)-.5f)*.010f;V nn{0,0,1};
  for(int k=0;k<N;k++){float u=(a+(b-a)*k/(N-1))*3.999f;int m=u;float f=u-m,fs=f*f*(3-2*f);float x=LN[L][m][0]+(LN[L][m+1][0]-LN[L][m][0])*(L<2?f:fs),y=LN[L][m][1]+(LN[L][m+1][1]-LN[L][m][1])*f;if(L==4)y-=op*.13f*(1-x/.1f);if(L==6)y-=op*.13f*(1-ss(.05f,.27f,x));if(L==0)y=.012f+(y-.012f)*(.15f+.85f*eyes);V p{sd*(x+jx),y+jy,.60f};for(int z=0;z<14;z++){float d=headD(p,op,eyes);if(d<.004f)break;p.z-=d*.9f;}p.z+=.008f;q[k]=F.out(p);w[k]=bw*F.s*(L==6?1.4f:1.f)*(.5f+.9f*R(g,8))*taper(k,N);}
  if(dot(F.dir(V{sd*.4f,0,.9f}),norm(cam.o-q[6]))<-.35f)continue;emit(o,c,q,w,N,col(L,g),al*fd,u0,u1,.1f,.08f,g,s);}}
// coat, face and hands of an ordinary person: dark cloth, warm skin, one lamp
static V personCol(V p,V n,V l,u32 g,V lamp,V cloth,V skin,V rim,float warm){bool face=l.y>1.385f,hnd=(fabsf(l.x)<.12f&&l.y>1.08f&&l.y<1.25f&&l.z>.22f)||(fabsf(l.x)>.17f&&l.y<.79f&&l.y>.66f);V ld=lamp-p;float fall=1/(.35f+dot(ld,ld)*2.2f),a=cl(dot(n,norm(ld))*.8f+.2f);V v=norm(cam.o-p);float r=powf(1-cl(fabsf(dot(n,v))),2.f);V b=face||hnd?skin:cloth;float hair=face&&(l.z<.03f||l.y>1.565f)?.25f:1;return (b*(hair*(.05f+a*a*fall*warm))+rim*(r*.5f))*(.55f+.75f*powf(R(g,11),1.5f));}
static void spiralFace(Out&o,const Ctx&c,u32 salt,int cnt,int th,int nth,V b,V f,float rad,float spin,float al,V A,V B,V C){if(al<.02f)return;V s=norm(cross(V{0,1,0},f)),q=cross(f,s);freeK(o,c,salt,cnt,th,nth,.9f,[&](int i,u32 sd,u32 g,V*p,float*w,V&col,float&a,float&gl,float&dry){bool bk=i%4==0;float r0=.07f+.93f*powf(R(g,4),.7f),a0=R(g,5)*6.2832f,d0=.5f+.8f*R(g,6);float ph=2*(a0+logf(r0)/.27f),band=.5f+.5f*cosf(ph);for(int k=0;k<14;k++){float d=k/13.f*d0,r=bk?r0:r0*expf(-.27f*d),an=a0+d-spin;p[k]=b+(s*(cosf(an)*r*.92f)+q*(sinf(an)*r*1.1f)+f*(bk?-.12f:.25f*(1-r*r)))*rad;w[k]=rad*(bk?.11f:.012f+.045f*R(g,7)*(.3f+r0))*taper(k,14);}col=bk?INK*.7f:mix(INK,mix(A,mix(B,C,R(g,9)),ss(.2f,.8f,R(g,8))),ss(.4f,.95f,band))*(.4f+.9f*R(g,10))+CRE*(expf(-r0*r0*40)*1.2f);a=.95f*al;dry=.12f;return true;});}
static void lightning(Out&o,const Ctx&c,u32 salt,V a,V b,float t,float t0,V col,int th,int nth){float k=t-t0;if(k<0||k>.55f)return;float br=expf(-k*6)*(.6f+.4f*sinf(k*70));for(int i=th;i<34;i+=nth){u32 g=H(i+salt+int(t*12)*0);int m=i%17;float u=m/17.f;V p[10];float w[10];for(int q=0;q<10;q++){float x=u+q/9.f*.075f;auto zz=[&](float f,int h){float y=x*f;int n=y;float r=y-n;V A_{hs(n,h,1)-.5f,(hs(n,h,2)-.5f)*.3f,hs(n,h,3)-.5f},B_{hs(n+1,h,1)-.5f,(hs(n+1,h,2)-.5f)*.3f,hs(n+1,h,3)-.5f};return mix(A_,B_,r);};V z=zz(9.f,salt%997)*.62f+zz(31.f,salt%991)*.20f;p[q]=mix(a,b,x)+z*(sinf(3.14f*x)*.9f+.1f);if(i>=17)p[q]=p[q]+nv(V{x*30+i,1,2})*.05f;w[q]=(i<17?.010f:.004f);}emit(o,c,p,w,10,col*(2.2f*br),.95f,0,1,.5f,0,g,i);}}
