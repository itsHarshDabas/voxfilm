// Primary visibility (AA G-buffer), next event estimation, multi-bounce GI. Tile based wavefront with 16-wide Embree packets.
#include "core.h"
#include <cstdio>
#include <ctime>
#include <omp.h>
#include <atomic>
namespace core {
double cpuTime(){timespec t;clock_gettime(CLOCK_PROCESS_CPUTIME_ID,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static inline double thr(){timespec t;clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t);return t.tv_sec+t.tv_nsec*1e-9;}
constexpr int TS=32;
#ifdef PROF
#include <x86intrin.h>
static thread_local uint64_t pc[8];static uint64_t pg[8];static const char*pn[8]={"gi-trace","gi-surf","gi-lights","gi-shadow","d-lights","d-shadow","p-trace","p-surf"};
struct PT{int i;uint64_t t;PT(int k):i(k),t(__rdtsc()){}~PT(){pc[i]+=__rdtsc()-t;}};
#define PR(i) PT _pt##i(i);
#else
#define PR(i)
#endif
struct SP{ V3 P,Ng,N,V; V3 A,F0; float rough,coat,sss,NoV; V3 emit; float eps; };
struct Rng{uint32_t s;float operator()(){s=hashu(s+0x9e3779b9u);return h01(s);}};
static inline float fr(float x){return x-std::floor(x);}
static inline V3 onb(V3 n,V3&b){float s=n.z>=0?1.f:-1.f;float a=-1/(s+n.z),c=n.x*n.y*a;b=V3(c,s+n.y*n.y*a,-n.y);return V3(1+s*n.x*n.x*a,s*c,-s*n.x);}
static inline V3 cosHemi(V3 n,float u,float v){float a=2*PI*u,z=1-2*v,q=std::sqrt(std::max(0.f,1-z*z));V3 d=n+V3(q*std::cos(a),q*std::sin(a),z)*.9995f;return normalize(d);}
static inline float mx(V3 a){return std::max(a.x,std::max(a.y,a.z));}
static inline V3 schlick(V3 f0,float c){float k=1-c;k=k*k*k*k*k;return f0+(V3(1)-f0)*k;}
static inline V3 envBRDF(V3 f0,float r,float nv){float x=1-r,y=-.0275f*r+.0425f,z=-.572f*r+1.04f,w=.022f*r-.04f;float a=std::min(x*x,std::exp2(-9.28f*nv))*x+y;return f0*std::max(0.f,-1.04f*a+z)+V3(std::max(0.f,1.04f*a+w));}
// material evaluation at a hit; returns false if degenerate
static inline void evalSurf(const SceneRT&R,uint32_t inst,uint32_t prim,float u,float v,V3 ngo,V3 D,float fp,float t,SP&s,bool lo=false){
  const Instance&I=R.S->inst[inst];const Mesh&m=lo?*R.lm[I.mesh]:R.S->meshes[I.mesh];const uint32_t*id=&m.I[(size_t)prim*3];float w=1-u-v;const V3&p0=m.P[id[0]],&p1=m.P[id[1]],&p2=m.P[id[2]];
  ShadeIn in;in.P=p0*w+p1*u+p2*v;V3 ng=normalize(ngo);if(m.N.size()==m.P.size()){in.N=normalize(m.N[id[0]]*w+m.N[id[1]]*u+m.N[id[2]]*v);}else in.N=ng;
  in.col=m.C.size()==m.P.size()?m.C[id[0]]*w+m.C[id[1]]*u+m.C[id[2]]*v:V3(1);in.cav=m.K.size()==m.P.size()?m.K[id[0]]*w+m.K[id[1]]*u+m.K[id[2]]*v:1.f;
  const Xf&X=R.cur[inst],&iv=R.inv[inst];in.wP=X.p(in.P);in.seed=I.seed;in.tint=R.tint[inst];in.t=t;in.footprint=fp;
  uint32_t mi=prim<m.M.size()?m.M[prim]:0;static const Material dm;const Material&M=mi<R.S->mats.size()?R.S->mats[mi]:dm;
  Surf q;q.N=in.N;q.rough=M.rough;q.f0=M.f0;q.metal=M.metal;if(M.fn)M.fn(M,in,q);else{q.albedo=M.a*in.tint*in.col;q.emit=M.a*M.emit;}
  auto nw=[&](V3 n){return normalize(V3(dot(iv.X,n),dot(iv.Y,n),dot(iv.Z,n)));};V3 n=nw(q.N),g=nw(ng);if(dot(g,D)>0)g=-g;if(dot(n,g)<0)n=n-g*(2*dot(n,g));
  V3 V=-D;float nv=dot(n,V);if(nv<.02f){n=normalize(n+V*(.02f-nv+.01f));nv=std::max(dot(n,V),.01f);}
  s.P=in.wP;s.Ng=g;s.N=n;s.V=V;s.NoV=nv;V3 al(clampf(q.albedo.x,0,.96f),clampf(q.albedo.y,0,.96f),clampf(q.albedo.z,0,.96f));float me=clampf(q.metal,0,1);s.A=al*(1-me);s.F0=lerp(V3(clampf(q.f0,0,1)),al,me);
  s.rough=clampf(q.rough,.045f,1);s.coat=clampf(q.coat,0,1);s.sss=clampf(q.sss,0,1);s.emit=q.emit;s.eps=4e-4f+2e-6f*(std::fabs(in.wP.x)+std::fabs(in.wP.y)+std::fabs(in.wP.z));
  if(!(s.A.x>=0&&s.A.y>=0&&s.A.z>=0))s.A=V3(0);if(!(s.emit.x+s.emit.y+s.emit.z>=0))s.emit=V3(0);if(!(s.N.x*s.N.x<=1.1f))s.N=g;}
// unshadowed contribution of one light: D = diffuse radiance / albedo, S = specular radiance
static inline bool lightC(const LightRT&l,const SP&s,V3&D,V3&S,bool spec){V3 Lv;float sinA,sc=1;V3 L;if(l.type==L_SUN){L=-l.dir;Lv=L;sinA=l.sinA;}else{Lv=l.pos-s.P;float d2=dot(Lv,Lv);float r2=l.radius*l.radius;float d=std::sqrt(d2)+1e-9f;L=Lv/d;sinA=std::min(l.radius/d,.95f);sc=1/std::max(d2,r2);
    if(l.type==L_SPOT){float c=-dot(L,l.dir);if(c<=l.cosOut)return false;sc*=smooth(l.cosOut,l.cosIn,c);}Lv=L;}
  float nl=dot(s.N,L);if(s.sss<=0&&(nl<=-sinA||dot(s.Ng,L)<=-sinA))return false;V3 E=l.power*sc;float nd=nl>sinA?nl:nl>-sinA?(nl+sinA)*(nl+sinA)/(4*sinA):0;
  if(s.sss>0){V3 w=V3(.55f,.30f,.22f)*s.sss;V3 o;for(int k=0;k<3;k++){float q=(nl+w[k])/((1+w[k])*(1+w[k]));o[k]=std::max(q,0.f);}float gg=dot(s.Ng,L);if(mx(o)<=0||gg<-.45f)return false;D=E*lerp(V3(nd),o,std::min(1.f,s.sss*1.5f))*(1/PI);}else D=E*(nd/PI);
  S=V3(0);if(spec&&nd>0){V3 Rf=s.N*(2*dot(s.N,s.V))-s.V;V3 c=Rf*dot(L,Rf)-L;float cl=length(c);V3 Ls=normalize(L+c*std::min(1.f,sinA/std::max(cl,1e-5f)));V3 H=normalize(Ls+s.V);float nh=clampf(dot(s.N,H),0,1),vh=clampf(dot(s.V,H),0,1),nls=std::max(dot(s.N,Ls),.0f);
    float a=s.rough*s.rough,ap=std::min(1.f,a+sinA*.5f);float a2=ap*ap,dd=nh*nh*(a2-1)+1;float Dg=a2/(PI*dd*dd)*(a/ap)*(a/ap);float k=(s.rough+1)*(s.rough+1)*.125f;float Vt=.25f/((s.NoV*(1-k)+k)*(nls*(1-k)+k));V3 sp=schlick(s.F0,vh)*(Dg*Vt*nls);
    if(s.coat>0){float ca=.018f,cp=std::min(1.f,ca+sinA*.5f);float c2=cp*cp,ce=nh*nh*(c2-1)+1;float Dc=c2/(PI*ce*ce)*(ca/cp)*(ca/cp);float f=.05f+.95f*std::pow(1-vh,5.f);f*=s.coat;sp=sp*(1-f)+V3(Dc*.25f/std::max(.05f,vh*vh+.02f)*f*nls);D=D*(1-f);}
    float m=mx(sp);if(m>60)sp=sp*(60/m);S=E*sp;}
  return true;}
struct ShRay{V3 o,d;float tn,tf;int px;V3 a,b;};
struct Path{V3 o,d,thr,R,sf;float ao,fp,pd;int px;bool spec,alive;};
struct Tile{ std::vector<SP> sp; std::vector<ShRay> sh; std::vector<Path> path; std::vector<int> act; std::vector<uint32_t> ord; std::vector<uint8_t> occ;
  double tP=0,tD=0,tG=0; size_t nP=0,nS=0,nG=0; };
static void traceShadow(const SceneRT&R,Tile&T,bool coherent,bool lo=false){RTCScene sc=lo?R.topL:R.top;size_t n=T.sh.size();T.occ.resize(n);T.nS+=n;RTCOccludedArguments a;rtcInitOccludedArguments(&a);if(coherent)a.flags=RTC_RAY_QUERY_FLAG_COHERENT;
  for(size_t i=0;i<n;i+=16){alignas(64) RTCRay16 r;alignas(64) int v[16];int m=std::min<size_t>(16,n-i);for(int k=0;k<16;k++){const ShRay&s=T.sh[k<m?T.ord[i+k]:T.ord[i]];v[k]=k<m?-1:0;r.org_x[k]=s.o.x;r.org_y[k]=s.o.y;r.org_z[k]=s.o.z;r.dir_x[k]=s.d.x;r.dir_y[k]=s.d.y;r.dir_z[k]=s.d.z;r.tnear[k]=s.tn;r.tfar[k]=s.tf;r.time[k]=0;r.mask[k]=4;r.id[k]=0;r.flags[k]=0;}
    rtcOccluded16(v,sc,&r,&a);for(int k=0;k<m;k++)T.occ[T.ord[i+k]]=r.tfar[k]<0;}}
// selection weights of 16 lights at once: luminance of the unshadowed diffuse + specular contribution
typedef __m512 F16;static inline F16 S1(float x){return _mm512_set1_ps(x);} static inline F16 mx0(F16 a){return _mm512_max_ps(a,_mm512_setzero_ps());} static inline F16 vrs(F16 x){F16 r=_mm512_rsqrt14_ps(x);return r*(S1(1.5f)-S1(.5f)*x*r*r);}
static inline F16 weights16(const LightSoA&l,int b,const SP&s,float lA,bool spec){F16 sun=_mm512_load_ps(l.sun+b);__mmask16 su=_mm512_cmp_ps_mask(sun,S1(.5f),_CMP_GT_OQ);F16 dx=_mm512_load_ps(l.dx+b),dy=_mm512_load_ps(l.dy+b),dz=_mm512_load_ps(l.dz+b);
  F16 x=_mm512_load_ps(l.x+b)-S1(s.P.x),y=_mm512_load_ps(l.y+b)-S1(s.P.y),z=_mm512_load_ps(l.z+b)-S1(s.P.z);F16 d2=x*x+y*y+z*z+S1(1e-9f);F16 id=vrs(d2);x=x*id;y=y*id;z=z*id;F16 sc=S1(1)/_mm512_max_ps(d2,_mm512_load_ps(l.r2+b));F16 sA=_mm512_min_ps(_mm512_load_ps(l.r+b)*id,S1(.95f));
  F16 ct=S1(0)-(x*dx+y*dy+z*dz);F16 cone=_mm512_min_ps(mx0((ct-_mm512_load_ps(l.cOut+b))*_mm512_load_ps(l.iCone+b)),S1(1));sc=sc*cone*cone*(S1(3)-S1(2)*cone);
  x=_mm512_mask_sub_ps(x,su,S1(0),dx);y=_mm512_mask_sub_ps(y,su,S1(0),dy);z=_mm512_mask_sub_ps(z,su,S1(0),dz);sc=_mm512_mask_mov_ps(sc,su,S1(1));sA=_mm512_mask_load_ps(sA,su,l.sA+b);
  F16 nl=x*S1(s.N.x)+y*S1(s.N.y)+z*S1(s.N.z),gl=x*S1(s.Ng.x)+y*S1(s.Ng.y)+z*S1(s.Ng.z);F16 e=nl+sA;F16 nd=_mm512_mask_mov_ps(e*e/(S1(4)*sA),_mm512_cmp_ps_mask(nl,sA,_CMP_GT_OQ),nl);nd=_mm512_maskz_mov_ps(_mm512_cmp_ps_mask(e,S1(0),_CMP_GT_OQ),nd);F16 E=_mm512_load_ps(l.lp+b)*sc;F16 r;
  if(s.sss>0){float w=.55f*s.sss;F16 q=mx0((nl+S1(w))*S1(1/((1+w)*(1+w))));r=_mm512_max_ps(q,nd)*S1(lA/PI);r=_mm512_maskz_mov_ps(_mm512_cmp_ps_mask(gl,S1(-.45f),_CMP_GT_OQ),r);}else{nd=_mm512_maskz_mov_ps(_mm512_cmp_ps_mask(gl+sA,S1(0),_CMP_GT_OQ),nd);r=nd*S1(lA/PI);}
  if(spec){F16 hx=x+S1(s.V.x),hy=y+S1(s.V.y),hz=z+S1(s.V.z);F16 ih=vrs(hx*hx+hy*hy+hz*hz+S1(1e-9f));F16 nh=_mm512_min_ps(mx0((hx*S1(s.N.x)+hy*S1(s.N.y)+hz*S1(s.N.z))*ih),S1(1)),vh=mx0((hx*S1(s.V.x)+hy*S1(s.V.y)+hz*S1(s.V.z))*ih);F16 f=S1(1)-_mm512_min_ps(vh,S1(1));F16 f2=f*f;f=f2*f2*f;float a=s.rough*s.rough;auto lobe=[&](float a0){F16 ap=_mm512_min_ps(S1(a0)+sA*S1(.7f),S1(1));F16 a2=ap*ap;F16 dd=nh*nh*(a2-S1(1))+S1(1);F16 k=S1(a0)/ap;return a2*k*k/(S1(PI)*dd*dd);};float lf=lum(s.F0);
    F16 sp=lobe(a)*(S1(lf)+S1(1-lf)*f)*S1(.25f/std::max(.15f,s.NoV));if(s.coat>0)sp=sp+lobe(.018f)*(S1(.05f)+S1(.95f)*f)*S1(s.coat*.25f/std::max(.15f,s.NoV));r=r+_mm512_min_ps(sp,S1(60))*nd;}
  return r*E;}
// choose n lights (systematic resampling on the unshadowed contribution times a shadow-map visibility prior), queue shadow rays
template<class F> static inline void sampleLights(const SceneRT&R,const SP&s,int n,float xi,bool spec,float u0,float v0,F&&emit){int nl=R.ls.n;if(!nl)return;alignas(64) float w[64];float W=0;float lA=lum(s.A)+1e-4f;for(int b=0;b<nl;b+=16){F16 q=weights16(R.ls,b,s,lA,spec);q=_mm512_maskz_mov_ps(_mm512_cmp_ps_mask(q,S1(0),_CMP_GT_OQ),q);_mm512_store_ps(w+b,q);W+=_mm512_reduce_add_ps(q);}
  if(W<=1e-9f)return;float th=W*.02f,W2=0;V3 pp=s.P+s.Ng*.05f;int cnt=0;for(int i=0;i<nl;i++){if(w[i]>th)cnt++;}
  if(cnt>1)for(int i=0;i<nl;i++){if(w[i]>th&&R.L[i].sm)w[i]*=.2f+.8f*R.L[i].sm->visNearest(pp,.05f);W2+=w[i];}else W2=W;W=W2;
  float step=W/n,at=xi*step,acc=0;int k=0;for(int i=0;i<nl&&k<n;i++){if(w[i]<=0)continue;acc+=w[i];if(at>=acc)continue;const LightRT&l=R.L[i];float g=step/w[i];V3 D,S;bool ok=lightC(l,s,D,S,spec);while(at<acc&&k<n){int kk=k++;at+=step;if(!ok)continue;
      float uu=fr(u0+kk*.7548776662f),vv=fr(v0+kk*.5698402910f);float rr=std::sqrt(uu),ph=2*PI*vv;V3 b,d;float tf;if(l.type==L_SUN){V3 t=onb(-l.dir,b);d=normalize(-l.dir+(t*std::cos(ph)+b*std::sin(ph))*(rr*l.sinA));tf=1e6f;}
      else{V3 Lv=l.pos-s.P;float dd=length(Lv);V3 t=onb(Lv/std::max(dd,1e-6f),b);V3 e=Lv+(t*std::cos(ph)+b*std::sin(ph))*(rr*l.radius);float el=length(e);d=e/std::max(el,1e-6f);tf=std::max(el-l.radius*1.01f,el*.02f);}
      float gd=dot(d,s.Ng);float tn=0;if(gd<=0){if(s.sss>0)tn=.10f*s.sss;else d=normalize(d+s.Ng*(-2*gd+1e-3f));}
      ShRay q;q.o=s.P+s.Ng*(gd<=0&&s.sss>0?0:s.eps);q.d=d;q.tn=tn;q.tf=tf;q.a=D*g;q.b=S*g;emit(q,i);}}
}
static void bucketOrder(Tile&T,std::vector<int>&li,int nl){size_t n=T.sh.size();T.ord.resize(n);std::vector<uint32_t>&o=T.ord;static thread_local std::vector<uint32_t> c;c.assign(nl+1,0);for(size_t i=0;i<n;i++)c[li[i]+1]++;for(int i=0;i<nl;i++)c[i+1]+=c[i];for(size_t i=0;i<n;i++)o[c[li[i]]++]=i;}
static inline void prefetchHits(const SceneRT&R,const unsigned*inst,const unsigned*geom,const unsigned*prim,const int*v,unsigned lo=0){for(int k=0;k<16;k++)if(v[k]&&geom[k]!=NONE){const Mesh&m=lo>>k&1?*R.lm[R.S->inst[inst[k]].mesh]:R.S->meshes[R.S->inst[inst[k]].mesh];_mm_prefetch((const char*)&m.I[(size_t)prim[k]*3],_MM_HINT_T0);if(prim[k]<m.M.size())_mm_prefetch((const char*)&m.M[prim[k]],_MM_HINT_T0);_mm_prefetch((const char*)&R.cur[inst[k]],_MM_HINT_T0);_mm_prefetch((const char*)&R.inv[inst[k]],_MM_HINT_T0);}
  for(int k=0;k<16;k++)if(v[k]&&geom[k]!=NONE){const Mesh&m=lo>>k&1?*R.lm[R.S->inst[inst[k]].mesh]:R.S->meshes[R.S->inst[inst[k]].mesh];const uint32_t*id=&m.I[(size_t)prim[k]*3];for(int j=0;j<3;j++){_mm_prefetch((const char*)&m.P[id[j]],_MM_HINT_T0);if(id[j]<m.N.size())_mm_prefetch((const char*)&m.N[id[j]],_MM_HINT_T0);if(id[j]<m.C.size())_mm_prefetch((const char*)&m.C[id[j]],_MM_HINT_T0);if(id[j]<m.K.size())_mm_prefetch((const char*)&m.K[id[j]],_MM_HINT_T0);}}}
static void renderTile(const SceneRT&R,FrameBuf&fb,const Params&P,int x0,int y0,int x1,int y1,Tile&T){
  const Cam&cam=fb.cam;const Env&env=fb.st.env;int W=P.W,H=P.H,tw=x1-x0,th=y1-y0,np=tw*th;float ft=fb.st.t;float pix=2*cam.th/H;int aa=P.aa,spp=fb.spp;double c0=thr();
  static thread_local std::vector<V3> sA,sN,sE,sE2;static thread_local std::vector<float> sT,cov,sS;sS.assign(np,0);sA.assign(np,V3(0));sN.assign(np,V3(0));sE.assign(np,V3(0));sT.assign(np,0);cov.assign(np,0);T.sp.resize((size_t)np*spp);
  static thread_local std::vector<int> cand;cand.assign((size_t)np*spp,-1); // chosen aa sample
  static thread_local std::vector<uint8_t> done;done.assign(np,0);static thread_local std::vector<float> cnt;cnt.assign(np,0);static thread_local std::vector<V3> a0,e0;a0.assign(np,V3(-1));e0.assign(np,V3(0));static thread_local std::vector<uint8_t> same;same.assign(np,1);
  float expo=fb.st.post.exposure;
  // ---- primary rays: fixed per-pixel sample pattern (no frame dependence => static shots have a flicker-free G-buffer)
  for(int s=0;s<aa;s++){if(s==3&&P.adapt)for(int i=0;i<np;i++)if(same[i]&&cnt[i]==3)done[i]=1;for(int by=0;by<th;by+=4)for(int bx=0;bx<tw;bx+=4){alignas(64) RTCRayHit16 h;alignas(64) int v[16];V3 dir[16];int m=0;
      for(int k=0;k<16;k++){int x=x0+bx+(k&3),y=y0+by+(k>>2);bool in=x<x1&&y<y1&&!done[(by+(k>>2))*tw+bx+(k&3)];v[k]=in?-1:0;m+=in;float ox=0,oy=0;if(aa>1){uint32_t hp=hash3(x,y,0,51);if(s){float a=2*PI*((s-1+h01(hp))/(aa-1)),rr=.62f*std::sqrt((((s*5+(hp&7))%(aa-1))+.65f)/(aa-1.f))+.12f;ox=rr*std::cos(a);oy=rr*std::sin(a);}}
        V3 d=cam.dir(x+.5f+ox,y+.5f+oy);dir[k]=d;h.ray.org_x[k]=cam.o.x;h.ray.org_y[k]=cam.o.y;h.ray.org_z[k]=cam.o.z;h.ray.dir_x[k]=d.x;h.ray.dir_y[k]=d.y;h.ray.dir_z[k]=d.z;h.ray.tnear[k]=.02f;h.ray.tfar[k]=1e6f;h.ray.time[k]=0;h.ray.mask[k]=1;h.ray.id[k]=0;h.ray.flags[k]=0;h.hit.geomID[k]=NONE;h.hit.instID[0][k]=NONE;}
      if(!m)continue;T.nP+=m;RTCIntersectArguments a;rtcInitIntersectArguments(&a);a.flags=RTC_RAY_QUERY_FLAG_COHERENT;{PR(6) rtcIntersect16(v,R.top,&h,&a);prefetchHits(R,h.hit.instID[0],h.hit.geomID,h.hit.primID,v);}
      for(int k=0;k<16;k++)if(v[k]){int px=(by+(k>>2))*tw+bx+(k&3);int x=x0+bx+(k&3),y=y0+by+(k>>2);size_t gi=(size_t)y*W+x;V3 fs;float ftm;bool hit=h.hit.geomID[k]!=NONE;float z=hit?h.ray.tfar[k]:1e5f;V3 d=dir[k];float sx=d.x,sy=d.y;(void)sx;(void)sy;
        R.fog.lookup((x+.5f)/W,(y+.5f)/H,z,fs,ftm);sE[px]+=fs;cnt[px]+=1;V3 D=normalize(d);if(!hit){V3 sk=skyRadiance(env,D,ft,pix,true)*ftm;sE[px]+=sk;if(s==0)e0[px]=sk;else if(mx(sk-e0[px])*expo>.004f||mx(e0[px]-sk)*expo>.004f||cov[px]>0)same[px]=0;continue;}
        SP q;uint32_t inst=h.hit.instID[0][k];{PR(7) evalSurf(R,inst,h.hit.primID[k],h.hit.u[k],h.hit.v[k],V3(h.hit.Ng_x[k],h.hit.Ng_y[k],h.hit.Ng_z[k]),D,z*pix,ft,q);}
        if(cov[px]==0){fb.z[gi]=z;fb.id[gi]=inst;fb.nr[gi]=packN(q.N,q.rough);}
        {V3 da=q.A-a0[px];if(s==0){a0[px]=q.A;e0[px]=q.emit;}else if(same[px]&&(cov[px]==0||fb.id[gi]!=inst||dot(unpackN(fb.nr[gi]),q.N)<.992f||std::max(mx(da),-std::min(da.x,std::min(da.y,da.z)))>.02f+.05f*mx(q.A)||mx(q.emit)>0||mx(e0[px])>0||std::fabs(z-fb.z[gi])>.01f*z))same[px]=0;}
        cov[px]+=1;sA[px]+=q.A;sS[px]+=lum(envBRDF(q.F0,q.rough,q.NoV))+q.coat*.04f;sN[px]+=q.N;sE[px]+=q.emit*ftm;sT[px]+=ftm;
        for(int p=0;p<spp;p++){int want=(int)((hash3(x,y,5)+(uint32_t)(fb.f*spp+p)*(aa>4?3u:1u))%aa);size_t ci=(size_t)p*np+px;int score=(s-want+aa)%aa;if(cand[ci]<0||score<cand[ci]){cand[ci]=score;T.sp[ci]=q;}}}}}
  for(int y=0;y<th;y++)for(int x=0;x<tw;x++){int px=y*tw+x;size_t g=(size_t)(y0+y)*W+x0+x;float ia=1.f/std::max(1.f,cnt[px]);V3 n=sN[px];float nl=length(n);if(cov[px]==0){fb.z[g]=1e5f;fb.id[g]=NONE;fb.nr[g]=packN(V3(0),1);}
    V3 A=sA[px]*ia,E=sE[px]*ia;V3 N=n*ia;for(int k=0;k<3;k++){fb.A[g*3+k]=(half)A[k];fb.Nr[g*3+k]=(half)N[k];fb.E[g*3+k]=(half)std::min(E[k],60000.f);}fb.T[g]=(half)(cov[px]>0?sT[px]/cov[px]:1.f);fb.Sa[g]=(half)(sS[px]*ia);
    // specular AA: widen the lobe by the normal spread inside the pixel
    if(cov[px]>1){float var=clampf(1-nl/cov[px],0,1);if(var>1e-4f)for(int p=0;p<spp;p++){SP&s=T.sp[(size_t)p*np+px];float a=s.rough*s.rough;a=std::sqrt(std::min(1.f,a*a+std::min(var*1.2f,.25f)));s.rough=std::sqrt(a);}}}
  double c1=thr();T.tP+=c1-c0;
  static thread_local std::vector<V3> Ld,Ls;Ld.assign(np,V3(0));Ls.assign(np,V3(0));static thread_local std::vector<int> li;double tg=0;
  for(int p=0;p<spp;p++){ // ---- direct light
    double d0=thr();T.sh.clear();li.clear();SP*sp=&T.sp[(size_t)p*np];const int*cd=&cand[(size_t)p*np];uint32_t fi=(uint32_t)fb.f*spp+p;
    for(int px=0;px<np;px++)if(cd[px]>=0){int x=x0+px%tw,y=y0+px/tw;uint32_t h=hash3(x,y,17);float xi=fr(h01(h)+fi*.6180339887f);uint32_t h2=hashu(h),h3=hashu(h2);
        {PR(4) sampleLights(R,sp[px],P.nee,xi,true,fr(h01(h2)+fi*.8191725134f),fr(h01(h3)+fi*.6710436067f),[&](ShRay&q,int i){q.px=px;T.sh.push_back(q);li.push_back(i);});}}
    bucketOrder(T,li,std::max<int>(1,R.L.size()));{PR(5) traceShadow(R,T,true);}for(size_t i=0;i<T.sh.size();i++)if(!T.occ[i]){const ShRay&q=T.sh[i];Ld[q.px]+=q.a;Ls[q.px]+=q.b;}
    double d1=thr();T.tD+=d1-d0;
    // ---- indirect
    if(P.bounces<1)continue;T.path.clear();T.act.clear();
    for(int px=0;px<np;px++)if(cd[px]>=0){const SP&s=sp[px];int x=x0+px%tw,y=y0+px/tw;uint32_t h=hash3(x,y,29);uint32_t h2=hashu(h),h3=hashu(h2),h4=hashu(h3);float u=fr(h01(h)+fi*.7548776662f),v=fr(h01(h2)+fi*.5698402910f),c=fr(h01(h3)+fi*.4142135623f);
        Path q;q.px=px;q.thr=V3(1);q.R=V3(0);q.alive=true;q.ao=1;q.fp=0;q.o=s.P+s.Ng*s.eps;V3 eb=envBRDF(s.F0,s.rough,s.NoV);float fc=s.coat*(.05f+.95f*std::pow(1-s.NoV,5.f));float ps=0;
        if(s.rough<.5f||s.coat>.05f){float ls=(s.rough<.5f?lum(eb):0)+fc,ld=lum(s.A);ps=clampf(ls/(ls+ld+1e-6f),.12f,.9f);if(ls<.012f)ps=0;}
        if(c<ps){q.spec=true;bool cl=s.coat>.05f&&(s.rough>=.5f||h01(h4+fi*0x9e3779b9u)<fc/(fc+lum(eb)));float a=cl?.018f:s.rough*s.rough; // GGX VNDF (spherical caps)
          V3 b,t=onb(s.N,b);V3 Vl(dot(s.V,t),dot(s.V,b),dot(s.V,s.N));V3 vh=normalize(V3(Vl.x*a,Vl.y*a,Vl.z));float ph=2*PI*u,z=(1-v)*(1+vh.z)-vh.z,sn=std::sqrt(clampf(1-z*z,0,1));V3 cc=V3(sn*std::cos(ph),sn*std::sin(ph),z)+vh;V3 m=normalize(V3(cc.x*a,cc.y*a,std::max(1e-5f,cc.z)));
          V3 Hw=t*m.x+b*m.y+s.N*m.z;q.d=normalize(Hw*(2*dot(s.V,Hw))-s.V);if(s.rough<.5f&&s.coat>.05f)q.sf=eb+V3(fc);else q.sf=cl?V3(fc):eb;q.sf=q.sf*(1/ps);}
        else{q.spec=false;q.d=cosHemi(s.N,u,v);q.sf=ps>0?V3(0):eb;if(s.rough>=.5f)q.sf=eb*(1/(1-ps));}
        q.pd=1/(1-ps);float g=dot(q.d,s.Ng);if(g<=1e-3f)q.d=normalize(q.d+s.Ng*(2e-3f-2*g));T.act.push_back(T.path.size());T.path.push_back(q);}
    for(int b=0;b<P.bounces&&!T.act.empty();b++){T.sh.clear();li.clear();size_t n=T.act.size(),nn=0;T.nG+=n;
      if(P.sortGI){static thread_local std::vector<int> tmp;tmp.resize(n);int c[9]={0};auto oc=[&](int i){V3 d=T.path[i].d;return (d.x>0)|(d.y>0)<<1|(d.z>0)<<2;};for(size_t i=0;i<n;i++)c[oc(T.act[i])+1]++;for(int i=0;i<8;i++)c[i+1]+=c[i];for(size_t i=0;i<n;i++)tmp[c[oc(T.act[i])]++]=T.act[i];T.act.swap(tmp);}
      for(size_t i=0;i<n;i+=16){alignas(64) RTCRayHit16 h;alignas(64) int v[16];int m=std::min<size_t>(16,n-i);for(int k=0;k<16;k++){const Path&q=T.path[T.act[k<m?i+k:i]];v[k]=k<m?-1:0;h.ray.org_x[k]=q.o.x;h.ray.org_y[k]=q.o.y;h.ray.org_z[k]=q.o.z;h.ray.dir_x[k]=q.d.x;h.ray.dir_y[k]=q.d.y;h.ray.dir_z[k]=q.d.z;h.ray.tnear[k]=0;h.ray.tfar[k]=1e6f;h.ray.time[k]=0;h.ray.mask[k]=2;h.ray.id[k]=0;h.ray.flags[k]=0;h.hit.geomID[k]=NONE;h.hit.instID[0][k]=NONE;}
        RTCIntersectArguments a;rtcInitIntersectArguments(&a);unsigned lo=0;{PR(0)
          if(!R.lod)rtcIntersect16(v,R.top,&h,&a);
          else{ // contact range on the full mesh (first bounce; the whole ray for glossy reflections), the rest on proxies
            unsigned spm=0;for(int k=0;k<m;k++)if(T.path[T.act[i+k]].spec&&b==0)spm|=1u<<k;
            if(b==0){for(int k=0;k<16;k++)if(!(spm>>k&1))h.ray.tfar[k]=.25f;rtcIntersect16(v,R.top,&h,&a);}
            alignas(64) int v2[16];int any=0;for(int k=0;k<16;k++){bool need=v[k]&&h.hit.geomID[k]==NONE&&!(spm>>k&1);v2[k]=need?-1:0;if(need){any=1;lo|=1u<<k;h.ray.tnear[k]=b==0?.16f:0;h.ray.tfar[k]=1e6f;}}
            if(any){rtcIntersect16(v2,R.topL,&h,&a);for(int k=0;k<16;k++)if(v2[k]&&h.hit.geomID[k]!=NONE&&h.hit.instID[0][k]==R.MERGED){int gk=h.hit.geomID[k];auto r=R.mR[gk][h.hit.primID[k]];const uint32_t*id=&R.mI[gk][(size_t)h.hit.primID[k]*3];(void)id;h.hit.instID[0][k]=r.inst;h.hit.primID[k]=r.prim;const Mesh&pm=*R.lm[R.S->inst[r.inst].mesh];const uint32_t*q=&pm.I[(size_t)r.prim*3];V3 e=cross(pm.P[q[1]]-pm.P[q[0]],pm.P[q[2]]-pm.P[q[0]]);h.hit.Ng_x[k]=e.x;h.hit.Ng_y[k]=e.y;h.hit.Ng_z[k]=e.z;}}}
          prefetchHits(R,h.hit.instID[0],h.hit.geomID,h.hit.primID,v,lo);}
        for(int k=0;k<m;k++){int pi=T.act[i+k];Path&q=T.path[pi];if(h.hit.geomID[k]==NONE){V3 s=skyRadiance(env,q.d,ft,.05f,false);q.R+=q.thr*s;q.alive=false;continue;}
          float t=h.ray.tfar[k];if(b==0&&!q.spec)q.ao=lerp(1.f,smooth(-.02f,.32f,t),P.ao);q.fp+=t*(q.spec?.04f:.18f);SP s;{PR(1) evalSurf(R,h.hit.instID[0][k],h.hit.primID[k],h.hit.u[k],h.hit.v[k],V3(h.hit.Ng_x[k],h.hit.Ng_y[k],h.hit.Ng_z[k]),q.d,q.fp,ft,s,lo>>k&1);if(lo>>k&1)s.eps=2e-3f;}
          if(mx(s.emit)>0){bool near=false;for(auto&l:R.L)if(l.type!=L_SUN){V3 e=l.pos-s.P;float rr=l.radius+.45f;if(dot(e,e)<rr*rr){near=true;break;}}if(!near)q.R+=q.thr*s.emit;else if(q.spec&&b==0)q.R+=q.thr*s.emit*.25f;}
          s.rough=std::max(s.rough,.5f);s.coat=0;const Path qq=q;int x=x0+q.px%tw,y=y0+q.px/tw;Rng r{hash3(x,y,fi*8+b,1234)};float a0=r(),a1=r(),a2=r();
          {PR(2) sampleLights(R,s,1,a0,false,a1,a2,[&](ShRay&z,int l){z.px=pi;z.a=qq.thr*z.a*(s.A+s.F0);T.sh.push_back(z);li.push_back(l);});}
          if(b+1<P.bounces){q.thr=q.thr*(s.A+s.F0*.6f);float pc=std::min(1.f,mx(q.thr)*P.rr+.05f);if(r()<pc){q.thr=q.thr/pc;q.o=s.P+s.Ng*s.eps;q.d=cosHemi(s.N,r(),r());float g=dot(q.d,s.Ng);if(g<=1e-3f)q.d=normalize(q.d+s.Ng*(2e-3f-2*g));}else q.alive=false;}else q.alive=false;}}
      bucketOrder(T,li,std::max<int>(1,R.L.size()));{PR(3) traceShadow(R,T,false,R.lod);}for(size_t i=0;i<T.sh.size();i++)if(!T.occ[i])T.path[T.sh[i].px].R+=T.sh[i].a;
      for(size_t i=0;i<n;i++)if(T.path[T.act[i]].alive)T.act[nn++]=T.act[i];T.act.resize(nn);}
    float cm=P.giClamp/std::max(1e-6f,expo);for(auto&q:T.path){V3 r=q.R*q.ao;float l=mx(r);if(!(l>=0))continue;if(l>cm)r=r*(cm/l);if(q.spec)Ls[q.px]+=r*q.sf;else{Ld[q.px]+=r*q.pd;Ls[q.px]+=r*q.sf;}}
    T.tG+=thr()-d1;}
  (void)tg;float is=1.f/spp;for(int y=0;y<th;y++)for(int x=0;x<tw;x++){int px=y*tw+x;size_t g=(size_t)(y0+y)*W+x0+x;for(int k=0;k<3;k++){fb.Ld[g*3+k]=(half)std::min(Ld[px][k]*is,60000.f);fb.Ls[g*3+k]=(half)std::min(Ls[px][k]*is*(cov[px]/std::max(1.f,cnt[px])),60000.f);}}}
void renderFrame(SceneRT&R,FrameBuf&fb,const Params&P){auto t0=clk::now();double tp=0,td=0,tg=0;size_t nP=0,nS=0,nG=0;int tx=(P.W+TS-1)/TS,ty=(P.H+TS-1)/TS;
  #pragma omp parallel reduction(+:tp,td,tg,nP,nS,nG)
  {static thread_local Tile T;T.tP=T.tD=T.tG=0;T.nP=T.nS=T.nG=0;
   #pragma omp for schedule(dynamic,1)
   for(int i=0;i<tx*ty;i++){int x=(i%tx)*TS,y=(i/tx)*TS;renderTile(R,fb,P,x,y,std::min(x+TS,P.W),std::min(y+TS,P.H),T);}
#ifdef PROF
   for(int i=0;i<8;i++){
    #pragma omp atomic
    pg[i]+=pc[i];pc[i]=0;}
#endif
   tp+=T.tP;td+=T.tD;tg+=T.tG;nP+=T.nP;nS+=T.nS;nG+=T.nG;}
#ifdef PROF
  printf("  prof(cpu-s):");for(int i=0;i<8;i++){printf(" %s %.2f",pn[i],pg[i]/2.1e9);pg[i]=0;}puts("");
#endif
  // despike: an isolated sample may not outshine all its neighbours
  int W=P.W,H=P.H;if(P.despike>0&&fb.spp<=12){for(int c=0;c<2;c++){Buf<half>&B=c?fb.Ls:fb.Ld;float lim=(c?2.f:1.15f)*P.despike;static Buf<float> lm;lm.alloc((size_t)W*H);
    #pragma omp parallel for schedule(static)
    for(size_t g=0;g<(size_t)W*H;g++)lm[g]=std::max((float)B[g*3],std::max((float)B[g*3+1],(float)B[g*3+2]));
    #pragma omp parallel for schedule(static)
    for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){size_t g=(size_t)y*W+x;const float*p=&lm[g];float l=p[0];float m=std::max(std::max(std::max(p[-1],p[1]),std::max(p[-W],p[W])),std::max(std::max(p[-W-1],p[-W+1]),std::max(p[W-1],p[W+1])));if(l>m*lim&&l>0){float k=m*lim/l;for(int q=0;q<3;q++)B[g*3+q]=(half)((float)B[g*3+q]*k);}}}}
  // quarter-res luminance statistics of the lighting
  int qw=fb.qw,qh=fb.qh;static Buf<float> tmp;tmp.alloc((size_t)qw*qh*2);
  #pragma omp parallel for schedule(static)
  for(int y=0;y<qh;y++)for(int x=0;x<qw;x++){float m=0,m2=0;int n=0;for(int j=0;j<4;j++)for(int i=0;i<4;i++){int X=x*4+i,Y=y*4+j;if(X>=W||Y>=H)continue;size_t g=((size_t)Y*W+X)*3;if(fb.id[g/3]==NONE)continue;float l=.3f*(float)fb.Ld[g]+.5f*(float)fb.Ld[g+1]+.2f*(float)fb.Ld[g+2]+(float)fb.Ls[g+1]*2;l=std::sqrt(l);m+=l;m2+=l*l;n++;}
    float a=n?m/n:0,v=n>1?std::max(0.f,m2/n-a*a)/n:a*a;tmp[((size_t)y*qw+x)*2]=a;tmp[((size_t)y*qw+x)*2+1]=v;}
  #pragma omp parallel for schedule(static)
  for(int y=0;y<qh;y++)for(int x=0;x<qw;x++){float m=0,v=0,w=0;for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){int X=std::clamp(x+i,0,qw-1),Y=std::clamp(y+j,0,qh-1);float k=(i?1.f:2.f)*(j?1.f:2.f);size_t g=((size_t)Y*qw+X)*2;m+=k*tmp[g];v+=k*k*tmp[g+1];w+=k;}fb.q[((size_t)y*qw+x)*2]=m/w;fb.q[((size_t)y*qw+x)*2+1]=v/(w*w);}
  if(P.verbose>1)printf("  f%d trace %.2fs wall | cpu: primary %.2f direct %.2f gi %.2f | rays %.1fM prim %.1fM shadow %.1fM gi | top %.3f sm %.3f fog %.3f\n",fb.f,since(t0),tp,td,tg,nP/1e6,nS/1e6,nG/1e6,R.tTop,R.tSM,R.tFog);}
}
