#pragma once
// Living-stroke renderer: every mark is a 3D stroke that is painted on, moves, dries and falls away.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <vector>
#include <algorithm>
#include <thread>
#include <atomic>
#include <cstring>
using namespace std; typedef uint32_t u32;
struct V{float x,y,z;}; 
static inline V operator+(V a,V b){return{a.x+b.x,a.y+b.y,a.z+b.z};} static inline V operator-(V a,V b){return{a.x-b.x,a.y-b.y,a.z-b.z};}
static inline V operator*(V a,float s){return{a.x*s,a.y*s,a.z*s};} static inline V operator*(V a,V b){return{a.x*b.x,a.y*b.y,a.z*b.z};}
static inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;} static inline V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static inline float len(V a){return sqrtf(dot(a,a));} static inline V norm(V a){float l=len(a);return l>1e-9f?a*(1/l):V{0,1,0};} static inline V mix(V a,V b,float t){return a+(b-a)*t;}
static inline float cl(float x,float a=0,float b=1){return x<a?a:x>b?b:x;} static inline float ss(float a,float b,float x){x=cl((x-a)/(b-a));return x*x*(3-2*x);}
static inline u32 H(u32 x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;x^=x>>16;return x;}
static inline float R(u32 s,u32 k){return (H(s*2654435761U+k*40503U+77)>>8)*(1.f/16777216);}
static inline float hs(int x,int y,int z){return (H(x*73856093U^y*19349663U^z*83492791U)>>8)*(1.f/16777216);}
static float N3(float x,float y,float z){int i=floorf(x),j=floorf(y),k=floorf(z);x-=i;y-=j;z-=k;x=x*x*(3-2*x);y=y*y*(3-2*y);z=z*z*(3-2*z);
 auto L=[](float a,float b,float t){return a+(b-a)*t;};
 return L(L(L(hs(i,j,k),hs(i+1,j,k),x),L(hs(i,j+1,k),hs(i+1,j+1,k),x),y),L(L(hs(i,j,k+1),hs(i+1,j,k+1),x),L(hs(i,j+1,k+1),hs(i+1,j+1,k+1),x),y),z);}
static V nv(V p){return{N3(p.x,p.y,p.z)*2-1,N3(p.x+31.7f,p.y+11.3f,p.z+5.1f)*2-1,N3(p.x+3.3f,p.y+47.9f,p.z+71.2f)*2-1};}
const V VIO{.26f,.07f,.42f},TEA{.03f,.42f,.44f},MAG{.78f,.06f,.42f},ORA{1.f,.34f,.05f},GOL{1.f,.70f,.22f},CRE{1.f,.90f,.68f},INK{.012f,.008f,.022f};
static V pal(float t){t=cl(t)*4.999f;V c[6]={VIO,TEA,MAG,ORA,GOL,CRE};int i=t;return mix(c[i],c[i+1],t-i);}
const int MP=32,RP=16; // RP = samples a long ribbon is built from; add() may double them
struct S{float x[MP],y[MP],w[MP];int n;float z;V c;float a,u0,u1,glow,dry;u32 seed;};
int W=960,Ht=540; const int TS=48; vector<float> fb,hb;
struct Cam{V o,r,u,f;float k;}cam;
static bool proj(V p,float&x,float&y,float&z){V d=p-cam.o;z=dot(d,cam.f);if(z<.12f)return false;x=W*.5f+dot(d,cam.r)/z*cam.k;y=Ht*.5f-dot(d,cam.u)/z*cam.k;return true;}
struct Out{vector<S> v;
 bool add(const V*p,const float*w,int n,V c,float a,float u0,float u1,float glow,float dry,u32 seed){
  if(a<.01f||u1<=u0)return false;S s;s.n=n;float zz=0,mx=1e9,Mx=-1e9,my=1e9,My=-1e9,mw=0;for(int i=0;i<n;i++){float z;if(!proj(p[i],s.x[i],s.y[i],z))return false;s.w[i]=max(Ht*.00075f,w[i]*cam.k/z);mw=max(mw,s.w[i]);zz+=z;mx=min(mx,s.x[i]);Mx=max(Mx,s.x[i]);my=min(my,s.y[i]);My=max(My,s.y[i]);}
  if(Mx<-mw||mx>W+mw||My<-mw||my>Ht+mw)return false;s.z=zz/n;
  // smooth curve: when the straight pieces are long enough to see, put a Catmull-Rom point between each pair
  if(n>2&&n<=16&&(Mx-mx)+(My-my)>5.f*n){float X[16],Y[16],Q[16];for(int i=0;i<n;i++){X[i]=s.x[i];Y[i]=s.y[i];Q[i]=s.w[i];}
   for(int i=0;i<n;i++){s.x[2*i]=X[i];s.y[2*i]=Y[i];s.w[2*i]=Q[i];if(i+1<n){int a_=max(0,i-1),d_=min(n-1,i+2);s.x[2*i+1]=(9*(X[i]+X[i+1])-X[a_]-X[d_])*.0625f;s.y[2*i+1]=(9*(Y[i]+Y[i+1])-Y[a_]-Y[d_])*.0625f;s.w[2*i+1]=(Q[i]+Q[i+1])*.5f;}}s.n=2*n-1;}
  s.c=c;s.a=a*ss(.22f,.75f,s.z);if(s.a<.01f)return false;s.u0=u0;s.u1=u1;s.glow=glow;s.dry=dry;s.seed=seed;v.push_back(s);return true;}};
int NT=14;
template<class F>void par(int n,F f){atomic<int>q(0);vector<thread>t;for(int i=0;i<NT;i++)t.emplace_back([&,i]{int k;while((k=q++)<n)f(k,i);});for(auto&x:t)x.join();}
void raster(vector<S>&v){
 vector<u32> id(v.size());for(u32 i=0;i<id.size();i++)id[i]=i;sort(id.begin(),id.end(),[&](u32 a,u32 b){return v[a].z>v[b].z;});
 int tx=(W+TS-1)/TS,ty=(Ht+TS-1)/TS;vector<vector<u32>> bin(tx*ty);
 for(u32 q:id){S&s=v[q];float a=1e9,b=-1e9,c=1e9,d=-1e9;for(int i=0;i<s.n;i++){a=min(a,s.x[i]-s.w[i]);b=max(b,s.x[i]+s.w[i]);c=min(c,s.y[i]-s.w[i]);d=max(d,s.y[i]+s.w[i]);}
  for(int j=max(0,(int)floorf(c/TS));j<=min(ty-1,(int)floorf(d/TS));j++)for(int i=max(0,(int)floorf(a/TS));i<=min(tx-1,(int)floorf(b/TS));i++)bin[j*tx+i].push_back(q);}
 par(tx*ty,[&](int T,int){int X0=(T%tx)*TS,Y0=(T/tx)*TS,X1=min(W,X0+TS),Y1=min(Ht,Y0+TS);float m[TS*TS],k[TS*TS];memset(m,0,sizeof m);int touched[TS*TS];
  for(u32 q:bin[T]){S&s=v[q];int nt=0;
   for(int i=0;i+1<s.n;i++){float ua=float(i)/(s.n-1),ub=float(i+1)/(s.n-1);if(ub<s.u0||ua>s.u1)continue;float ax=s.x[i],ay=s.y[i],bx=s.x[i+1]-ax,by=s.y[i+1]-ay,L2=bx*bx+by*by+1e-6f,wm=max(s.w[i],s.w[i+1])+.5f,il=1/sqrtf(L2);
    int x0=max(X0,(int)floorf(min(ax,ax+bx)-wm)),x1=min(X1-1,(int)ceilf(max(ax,ax+bx)+wm)),y0=max(Y0,(int)floorf(min(ay,ay+by)-wm)),y1=min(Y1-1,(int)ceilf(max(ay,ay+by)+wm));
    for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){float px=x+.5f-ax,py=y+.5f-ay,h=cl((px*bx+py*by)/L2),w=s.w[i]+(s.w[i+1]-s.w[i])*h,dx=px-bx*h,dy=py-by*h,d2=dx*dx+dy*dy;if(d2>(w+.5f)*(w+.5f))continue;
     float d=sqrtf(d2),u=ua+(ub-ua)*h;if(u<s.u0||u>s.u1)continue;float vv=(px*by-py*bx)*il/w; // -1..1 across
     float cap=min(.3f*(s.u1-s.u0),w*(ub-ua)*il)*(1-sqrtf(max(0.f,1-vv*vv))),e0=s.u0+cap,e1=s.u1-cap;if(u<e0||u>e1)continue; // rounded brush ends
     float br=N3(vv*min(7.f,w*.9f)+s.seed%977,u*2.2f,s.seed%131),fib=N3(vv*min(16.f,w*1.6f)+s.seed%613,u*5.f,9);
     float along=(u-e0)/(e1-e0+1e-4f),dr=s.dry*(.25f+.75f*along);float a=cl((w-d)+.5f)*ss(dr-.22f,dr+.12f,br*.65f+fib*.35f+.12f);a*=ss(0,.05f,along)*(1-ss(.93f,1,along)*.7f);if(w<1.3f)a=cl(w-d+.5f)*.9f;
     int o=(y-Y0)*TS+x-X0;if(a>m[o]){if(m[o]==0)touched[nt++]=o;m[o]=a;k[o]=.55f+.9f*(br*.5f+fib*.5f);}}}
   for(int i=0;i<nt;i++){int o=touched[i],P=(Y0+o/TS)*W+X0+o%TS;float a=m[o]*s.a;m[o]=0;float*f=&fb[P*3];float g=1-s.glow;f[0]=f[0]*(1-a*g)+s.c.x*k[o]*a;f[1]=f[1]*(1-a*g)+s.c.y*k[o]*a;f[2]=f[2]*(1-a*g)+s.c.z*k[o]*a;hb[P]=hb[P]*(1-a)+(k[o]+.25f)*a;}}
 });}

static void life(u32 s,float t,float per,float&u0,float&u1,float&fade,u32&gen){float ph=t/per+R(s,1);int g=floorf(ph);float f=ph-g;gen=H(s*31+g*7919);u1=ss(0,.34f,f);u0=ss(.72f,1.05f,f)*.9f;fade=1-ss(.85f,1,f);}
// ---- scene interface -------------------------------------------------------
struct Mood{V fillA,fillB,rimA,rimB,key;float body;V gA,gB,gC;float ground;};
struct Ctx{float t,q,in,out;V org,hip;float bow;}; // t film time, q seconds since the scene's question appeared, in/out 0..1, org = where the being stood when the scene began
extern Mood md;
// Draws one stroke of a set. Handles the scene painting itself in (in), and tearing apart (out), plus depth fog.
static bool emit(Out&o,const Ctx&c,V*p,float*w,int n,V col,float a,float u0,float u1,float glow,float dry,u32 g,u32 slot){
 float k=R(slot,201),vis=ss(k*.72f,k*.72f+.28f,c.in);if(vis<.01f)return false;float m=cl(c.out*1.7f-R(slot,202)*.7f);if(m>=.999f)return false;
 if(m>0){for(int i=0;i<n;i++){V z=nv(V{p[i].x*1.3f,p[i].y*1.3f+c.t*.4f,p[i].z*1.3f});p[i]=p[i]+(z*.9f+V{(R(slot,203)-.5f)*.8f,R(slot,204)*1.3f-.35f,(R(slot,205)-.5f)*.8f})*(m*m*1.6f);w[i]*=1-.6f*m;}a*=1-m*m;}
 float d=len(p[n/2]-cam.o);return o.add(p,w,n,col*expf(-.055f*d),a*(.3f+.7f*vis),u0,u0+(u1-u0)*vis,glow,dry,g);}
static float taper(int k,int n){return .3f+.7f*sinf(3.1416f*min(1.f,.08f+k/float(n-1)));}
