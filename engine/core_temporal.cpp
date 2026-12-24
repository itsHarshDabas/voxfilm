// Two-sided temporal filter. We render offline, so every output frame gathers noisy lighting from PAST AND FUTURE frames through exact per-instance reprojection:
// no recurrence => no trailing ghosts, and any chunk f0..f1 reproduces exactly the same pixels as the full shot.
#include "core.h"
#include <OpenImageDenoise/oidn.hpp>
#include <omp.h>
#include <cstdio>
namespace core {
static inline V3 rd3(const Buf<half>&b,size_t g){return V3((float)b[g*3],(float)b[g*3+1],(float)b[g*3+2]);}
struct Rep{ const FrameBuf*g; std::vector<uint8_t> moved; }; // moved: instance transform differs from the current frame
static void movedMask(const FrameState&a,const FrameState&b,std::vector<uint8_t>&m){size_t n=a.xf.size();m.resize(n);
  #pragma omp parallel for schedule(static,4096)
  for(size_t i=0;i<n;i++)m[i]=memcmp(&a.xf[i],&b.xf[i],sizeof(Xf))!=0;}
void temporalGather(std::vector<FrameBuf*>&win,FrameBuf&cur,ImgF&out,const Params&P){int W=P.W,H=P.H;size_t N=(size_t)W*H;out.c.alloc(N*3);out.f=cur.f;std::vector<Rep> rp;std::vector<float> tw;
  for(auto*g:win)if(g!=&cur&&g->f>=0){Rep r;r.g=g;movedMask(cur.st,g->st,r.moved);rp.push_back(std::move(r));float d=(g->f-cur.f)/(P.R+.75f);tw.push_back((1-d*d)*(1-d*d*.35f)*g->spp);}
  std::vector<Xf> inv;{size_t n=cur.st.xf.size();inv.resize(n);
    #pragma omp parallel for schedule(static,4096)
    for(size_t i=0;i<n;i++){bool any=false;for(auto&r:rp)any|=r.moved[i];if(any)inv[i]=inverse(cur.st.xf[i]);}}
  const Cam&c=cur.cam;const int qw=cur.qw,qh=cur.qh;bool cnt=P.dbg=="count";
  #pragma omp parallel for schedule(dynamic,8)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){size_t g=(size_t)y*W+x;V3 D=rd3(cur.Ld,g),S=rd3(cur.Ls,g);uint32_t id=cur.id[g];V3 A=rd3(cur.A,g);float w=cur.spp;if(id==NONE){V3 q=A*D+S;for(int k=0;k<3;k++)out.c[g*3+k]=q[k];continue;}
      D=D*w;S=S*w;float ws=w;float z=cur.z[g];V3 Pw=c.o+c.dir(x+.5f,y+.5f)*z;uint32_t pn=cur.nr[g];V3 n=unpackN(pn);float ro=(pn>>24)/255.f;V3 vd=normalize(c.o-Pw);
      float qx=clampf((x+.5f)*.25f-.5f,0,qw-1.001f),qy=clampf((y+.5f)*.25f-.5f,0,qh-1.001f);auto bil=[&](const FrameBuf&f,float X,float Y,float&m,float&v){int a=X,b=Y;float u=X-a,t=Y-b;int a1=std::min(a+1,qw-1),b1=std::min(b+1,qh-1);const float*p=f.q.p;auto G=[&](int i,int j){return p+((size_t)j*qw+i)*2;};const float*q0=G(a,b),*q1=G(a1,b),*q2=G(a,b1),*q3=G(a1,b1);m=lerp(lerp(q0[0],q1[0],u),lerp(q2[0],q3[0],u),t);v=lerp(lerp(q0[1],q1[1],u),lerp(q2[1],q3[1],u),t);};
      float m0,v0;bil(cur,qx,qy,m0,v0);
      for(size_t r=0;r<rp.size();r++){const FrameBuf&f=*rp[r].g;V3 Pg=Pw,ng=n;if(rp[r].moved[id]){if(!f.st.vis[id])continue;Xf M=f.st.xf[id]*inv[id];Pg=M.p(Pw);ng=normalize(M.v(n));}
        float sx,sy,sz;if(!f.cam.proj(Pg,sx,sy,sz))continue;sx-=.5f;sy-=.5f;if(sx<-.5f||sy<-.5f||sx>W-.5f||sy>H-.5f)continue;int ix=(int)std::floor(sx),iy=(int)std::floor(sy);float a=sx-ix,b=sy-iy;
        // reject history whose local lighting level differs more than its noise explains (moving shadows, flicker)
        float m1,v1;bil(f,clampf((sx+.5f)*.25f-.5f,0,qw-1.001f),clampf((sy+.5f)*.25f-.5f,0,qh-1.001f),m1,v1);float dm=(m1-m0),sv=v0+v1;float rel=.0016f*(m0+m1)*(m0+m1);float e=(dm*dm-1.0f*sv)/(1.2f*sv+rel+1e-9f);float wl=e>0?std::exp(-e*1.2f):1;if(wl<.01f)continue;
        float wt=tw[r]*wl;V3 dS(0),dD(0);float wd=0;
        V3 vf=vd;if(rp[r].moved[id])vf=normalize((f.st.xf[id]*inv[id]).v(vd));V3 dv=vf-normalize(f.cam.o-Pg);float hw=.8f*ro*ro+.006f;float kS=std::exp(-.25f*dot(dv,dv)/(hw*hw)); // highlights move over the surface: shorter window for glossy lobes
        // stochastic single tap instead of bilinear: resampled noise stays uncorrelated, which the denoiser needs
        {float kk[4];size_t qq[4];int nq=0;float tot=0;for(int j=0;j<2;j++){int Y=iy+j;if(Y<0||Y>=H)continue;for(int i=0;i<2;i++){int X=ix+i;if(X<0||X>=W)continue;size_t q=(size_t)Y*W+X;if(f.id[q]!=id)continue;if(std::fabs(f.z[q]-sz)>.04f*sz+.02f)continue;float k=(i?a:1-a)*(j?b:1-b);if(k<.02f)continue;float nd=dot(unpackN(f.nr[q]),ng);k*=clampf((nd-.80f)*(1/.17f),0,1);if(k<=0)continue;kk[nq]=k;qq[nq++]=q;tot+=k;}}
         if(nq){float u=h01(hash3(x,y,f.f*31+cur.f,71))*tot;int i=0;while(i<nq-1&&u>=kk[i]){u-=kk[i];i++;}dD=rd3(f.Ld,qq[i]);dS=rd3(f.Ls,qq[i]);wd=std::min(1.f,tot*1.5f);dD=dD*wd;dS=dS*wd;}}
        if(wd<=.01f)continue;float k=wt;D+=dD*k;S+=dS*(k*kS);w+=wd*k;ws+=wd*k*kS;}
      D=D/w;S=S/ws;V3 q=cnt?V3(w/(cur.spp*(2*P.R+1.f))):A*D+S;for(int k=0;k<3;k++)out.c[g*3+k]=q[k];}}
void composite(FrameBuf&fb,ImgF&o,const Params&P){size_t N=(size_t)P.W*P.H;
  #pragma omp parallel for schedule(static)
  for(size_t g=0;g<N;g++){float T=fb.T[g];for(int k=0;k<3;k++)o.c[g*3+k]=std::max(0.f,o.c[g*3+k])*T+(float)fb.E[g*3+k];}}
// Final colour TAA over a small symmetric window, clamped to the local colour distribution of the current frame
static inline V3 toY(V3 c){return V3(.25f*c.x+.5f*c.y+.25f*c.z,.5f*c.x-.5f*c.z,-.25f*c.x+.5f*c.y-.25f*c.z);} static inline V3 fromY(V3 c){float t=c.x-c.z;return V3(t+c.y,c.x+c.z,t-c.y);}
void taaGather(std::vector<std::pair<FrameBuf*,ImgF*>>&win,FrameBuf&cur,ImgF&cc,ImgF&out,const Params&P){int W=P.W,H=P.H;size_t N=(size_t)W*H;out.c.alloc(N*3);out.f=cur.f;struct R2{const FrameBuf*f;const ImgF*c;std::vector<uint8_t> mv;float w;};std::vector<R2> rp;float ex=cur.st.post.exposure;
  for(auto&g:win)if(g.first!=&cur){R2 r;r.f=g.first;r.c=g.second;movedMask(cur.st,g.first->st,r.mv);int d=std::abs(g.first->f-cur.f);r.w=d==1?.8f:d==2?.5f:.3f;rp.push_back(std::move(r));}
  std::vector<Xf> inv(cur.st.xf.size());for(size_t i=0;i<inv.size();i++){bool any=false;for(auto&r:rp)any|=r.mv[i];if(any)inv[i]=inverse(cur.st.xf[i]);}
  // perceptual working space: x/(1+x) on exposed colour
  auto fetch=[&](const ImgF&im,int x,int y){size_t g=((size_t)std::clamp(y,0,H-1)*W+std::clamp(x,0,W-1))*3;V3 c(im.c[g],im.c[g+1],im.c[g+2]);c=c*ex;float m=std::max(c.x,std::max(c.y,c.z));return toY(c*(1/(1+m)));};
  #pragma omp parallel for schedule(dynamic,8)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){size_t g=(size_t)y*W+x;V3 c0=fetch(cc,x,y);V3 m(0),m2(0),lo(1e9f),hi(-1e9f);float zb=cur.z[g];uint32_t id=cur.id[g];int bx=x,by=y;for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){V3 c=(i|j)?fetch(cc,x+i,y+j):c0;m+=c;m2+=c*c;for(int k=0;k<3;k++){lo[k]=std::min(lo[k],c[k]);hi[k]=std::max(hi[k],c[k]);}int X=std::clamp(x+i,0,W-1),Y=std::clamp(y+j,0,H-1);size_t q=(size_t)Y*W+X;if(cur.z[q]<zb*.98f){zb=cur.z[q];id=cur.id[q];bx=X;by=Y;}}
      m=m/9;V3 sd;for(int k=0;k<3;k++){sd[k]=std::sqrt(std::max(0.f,m2[k]/9-m[k]*m[k]));float a=m[k]-1.25f*sd[k],b=m[k]+1.25f*sd[k];lo[k]=std::max(lo[k],std::min(a,c0[k]));hi[k]=std::min(hi[k],std::max(b,c0[k]));}
      V3 Pw=cur.cam.o+cur.cam.dir(x+.5f,y+.5f)*zb;(void)bx;(void)by;V3 acc=c0;float w=1;
      for(auto&r:rp){V3 Pg=Pw;if(id!=NONE&&r.mv[id])Pg=r.f->st.xf[id].p(inv[id].p(Pw));float sx,sy,sz;if(!r.f->cam.proj(Pg,sx,sy,sz))continue;if(sx<0||sy<0||sx>=W||sy>=H)continue;sx-=.5f;sy-=.5f;int ix=(int)std::floor(sx),iy=(int)std::floor(sy);float a=sx-ix,b=sy-iy;V3 h(0);
        if(a<.01f&&b<.01f)h=fetch(*r.c,ix,iy);else{auto cr=[](float t,float*o){float t2=t*t,t3=t2*t;o[0]=-.5f*t+t2-.5f*t3;o[1]=1-2.5f*t2+1.5f*t3;o[2]=.5f*t+2*t2-1.5f*t3;o[3]=-.5f*t2+.5f*t3;};float wx[4],wy[4];cr(a,wx);cr(b,wy);for(int j=0;j<4;j++){V3 q(0);for(int i=0;i<4;i++)q+=fetch(*r.c,ix+i-1,iy+j-1)*wx[i];h+=q*wy[j];}}
        V3 hc;float dist=0;for(int k=0;k<3;k++){hc[k]=clampf(h[k],lo[k],hi[k]);dist+=std::fabs(hc[k]-h[k]);}float k=r.w*std::exp(-dist*18);acc+=hc*k;w+=k;}
      V3 c=fromY(acc/w);for(int k=0;k<3;k++)c[k]=std::max(c[k],0.f);float mm=std::min(.9999f,std::max(c.x,std::max(c.y,c.z)));c=c*(1/((1-mm)*ex));for(int k=0;k<3;k++)out.c[g*3+k]=c[k];}}
struct Denoiser::Impl{ oidn::DeviceRef d; oidn::FilterRef f; Buf<float> aux,nrm,o; int W=0,H=0,q=-1; };
Denoiser::Denoiser():m(new Impl){m->d=oidn::newDevice(oidn::DeviceType::CPU);m->d.set("setAffinity",false);m->d.commit();} Denoiser::~Denoiser(){}
void Denoiser::run(ImgF&c,FrameBuf&fb,const Params&P,float scale){size_t N=(size_t)P.W*P.H;auto&I=*m;I.aux.alloc(N*3);I.nrm.alloc(N*3);I.o.alloc(N*3);
  #pragma omp parallel for schedule(static)
  for(size_t g=0;g<N;g++)for(int k=0;k<3;k++){I.aux[g*3+k]=std::min(1.f,(float)fb.A[g*3+k]+(float)fb.Sa[g]);I.nrm[g*3+k]=fb.Nr[g*3+k];float v=c.c[g*3+k];if(!(v>=0))c.c[g*3+k]=0;}
  I.f=I.d.newFilter("RT");auto F3=oidn::Format::Float3;I.f.setImage("color",c.c.p,F3,P.W,P.H);I.f.setImage("albedo",I.aux.p,F3,P.W,P.H);I.f.setImage("normal",I.nrm.p,F3,P.W,P.H);I.f.setImage("output",I.o.p,F3,P.W,P.H);I.f.set("hdr",true);I.f.set("cleanAux",true);I.f.set("inputScale",scale);
  I.f.set("quality",P.oidnQ==0?oidn::Quality::Fast:P.oidnQ==1?oidn::Quality::Balanced:oidn::Quality::High);I.f.commit();I.f.execute();const char*e;if(I.d.getError(e)!=oidn::Error::None)printf("OIDN: %s\n",e);std::swap(c.c.p,I.o.p);}
}
