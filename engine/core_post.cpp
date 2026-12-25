// Post chain: depth of field, motion blur, bloom, filmic tonemap, grade, grain, dither. Image writers.
#include "core.h"
#pragma GCC diagnostic ignored "-Wignored-attributes"
#ifdef _WIN32
#define dlopen(n,f) dllOpen("zlib1.dll")
#define dlsym dllSym
#else
#include <dlfcn.h>
#endif
#include <omp.h>
#include <cstdio>
namespace core {
typedef std::vector<V3> Im;
static V3 bilin(const Im&a,int w,int h,float x,float y){x=clampf(x-.5f,0,w-1.001f);y=clampf(y-.5f,0,h-1.001f);int i=x,j=y;float u=x-i,v=y-j;int i1=std::min(i+1,w-1),j1=std::min(j+1,h-1);const V3*p=&a[(size_t)j*w],*q=&a[(size_t)j1*w];return lerp(lerp(p[i],p[i1],u),lerp(q[i],q[i1],u),v);}
struct V4{float r,g,b,a;};
static void dof(const FrameBuf&fb,Im&img,int W,int H){const Cam&c=fb.cam;float K=c.aperture/c.focus*H/(2*c.th);float mc=H*.026f;if(K<.4f)return;size_t N=(size_t)W*H;std::vector<float> coc(N);
  auto CoC=[&](float z){return clampf(K*(z-c.focus)/std::max(z,.02f),-mc,mc);};
  #pragma omp parallel for
  for(size_t g=0;g<N;g++)coc[g]=CoC(fb.z[g]);
  // mips of far / near layers, colour premultiplied by layer weight. a=weight, separate mean coc
  struct Lv{int w,h;std::vector<__m128> c;std::vector<float> r;};Lv F[3],Nn[3];for(int l=0;l<3;l++){F[l].w=Nn[l].w=(W+(1<<l)-1)>>l;F[l].h=Nn[l].h=(H+(1<<l)-1)>>l;for(auto*q:{&F[l],&Nn[l]}){q->c.resize((size_t)q->w*q->h);q->r.resize((size_t)q->w*q->h);}}
  #pragma omp parallel for
  for(size_t g=0;g<N;g++){float r=coc[g],f=smooth(.3f,1.2f,r),n=smooth(.3f,1.2f,-r);V3 q=img[g];F[0].c[g]=_mm_set_ps(f,q.z*f,q.y*f,q.x*f);F[0].r[g]=std::max(r,0.f);Nn[0].c[g]=_mm_set_ps(n,q.z*n,q.y*n,q.x*n);Nn[0].r[g]=std::max(-r,0.f);}
  for(int l=1;l<3;l++)for(auto*L:{F,Nn}){Lv&a=L[l-1],&b=L[l];
    #pragma omp parallel for
    for(int y=0;y<b.h;y++)for(int x=0;x<b.w;x++){__m128 s=_mm_setzero_ps();float rs=0,w=1e-6f;for(int j=0;j<2;j++)for(int i=0;i<2;i++){int X=std::min(x*2+i,a.w-1),Y=std::min(y*2+j,a.h-1);size_t g=(size_t)Y*a.w+X;s=_mm_add_ps(s,a.c[g]);float k=_mm_cvtss_f32(_mm_shuffle_ps(a.c[g],a.c[g],255))+1e-6f;rs+=a.r[g]*k;w+=k;}b.c[(size_t)y*b.w+x]=_mm_mul_ps(s,_mm_set1_ps(.25f));b.r[(size_t)y*b.w+x]=rs/w;}}
  int ts=16,tw=(W+ts-1)/ts,tt=(H+ts-1)/ts;std::vector<float> tn(tw*tt,0),tn2(tw*tt,0);
  #pragma omp parallel for
  for(int ty=0;ty<tt;ty++)for(int tx=0;tx<tw;tx++){float m=0;for(int y=ty*ts;y<std::min(H,(ty+1)*ts);y++)for(int x=tx*ts;x<std::min(W,(tx+1)*ts);x++)m=std::max(m,-coc[(size_t)y*W+x]);tn[ty*tw+tx]=m;}
  int rad=(int)std::ceil(mc/ts)+1;
  #pragma omp parallel for
  for(int ty=0;ty<tt;ty++)for(int tx=0;tx<tw;tx++){float m=0;for(int j=-rad;j<=rad;j++)for(int i=-rad;i<=rad;i++){int X=tx+i,Y=ty+j;if(X<0||Y<0||X>=tw||Y>=tt)continue;float v=tn[Y*tw+X];float d=std::max(0,std::max(std::abs(i),std::abs(j))-1)*ts;if(v>d)m=std::max(m,v);}tn2[ty*tw+tx]=m;}
  const int NT=60;static float ox[NT],oy[NT],orr[NT];for(int i=0;i<NT;i++){float r=std::sqrt((i+.5f)/NT),a=i*2.39996323f;ox[i]=r*std::cos(a);oy[i]=r*std::sin(a);orr[i]=r;}
  Im out(N);auto tap=[&](const Lv&L,int l,float x,float y,__m128&c,float&r){float s=1.f/(1<<l);x=clampf(x*s-.5f,0,L.w-1.001f);y=clampf(y*s-.5f,0,L.h-1.001f);int i=x,j=y;__m128 u=_mm_set1_ps(x-i),v=_mm_set1_ps(y-j);int i1=std::min(i+1,L.w-1),j1=std::min(j+1,L.h-1);const __m128*p=&L.c[(size_t)j*L.w],*q=&L.c[(size_t)j1*L.w];__m128 a=_mm_fmadd_ps(_mm_sub_ps(p[i1],p[i]),u,p[i]),b=_mm_fmadd_ps(_mm_sub_ps(q[i1],q[i]),u,q[i]);c=_mm_fmadd_ps(_mm_sub_ps(b,a),v,a);r=L.r[(size_t)(int)(y+.5f)*L.w+(int)(x+.5f)];};
  #pragma omp parallel for schedule(dynamic,8)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){size_t g=(size_t)y*W+x;V3 c0=img[g];float r=coc[g];float px=x+.5f,py=y+.5f;V3 bg=c0;
      if(r>.45f){int l=r>14?2:r>6?1:0;__m128 s=_mm_setzero_ps();for(int i=0;i<NT;i++){__m128 q;float cr;float d=orr[i]*r;tap(F[l],l,px+ox[i]*r,py+oy[i]*r,q,cr);float w=clampf(cr-d+1.f+.15f*r,0,1);s=_mm_fmadd_ps(q,_mm_set1_ps(w),s);}alignas(16) float o[4];_mm_store_ps(o,s);if(o[3]>.3f){V3 b(o[0]/o[3],o[1]/o[3],o[2]/o[3]);bg=lerp(c0,b,smooth(.45f,1.3f,r));}}
      float rn=tn2[(y/ts)*tw+x/ts];if(rn>.45f){int l=rn>14?2:rn>6?1:0;__m128 s=_mm_setzero_ps();float al=0;for(int i=0;i<NT;i++){__m128 q;float cr;float d=orr[i]*rn;tap(Nn[l],l,px+ox[i]*rn,py+oy[i]*rn,q,cr);if(cr<=0)continue;float w=clampf(cr-d+1.f,0,1)/std::max(1.f,cr*cr);alignas(16) float o[4];_mm_store_ps(o,q);al+=o[3]*w;s=_mm_fmadd_ps(q,_mm_set1_ps(w),s);}
        al=al*rn*rn/NT;alignas(16) float o[4];_mm_store_ps(o,s);if(o[3]>1e-5f){V3 b(o[0]/o[3],o[1]/o[3],o[2]/o[3]);bg=lerp(bg,b,clampf(al*1.15f,0,1));}}
      out[g]=bg;}
  img.swap(out);}
static void motionBlur(const FrameBuf&fb,const FrameState*pv,const FrameState*nx,Im&img,int W,int H,float shutter){if(!pv&&!nx)return;const FrameState&a=pv?*pv:fb.st,&b=nx?*nx:fb.st;float s=shutter*((pv&&nx)?.5f:1.f);size_t N=(size_t)W*H;std::vector<float> vx(N),vy(N);size_t n=fb.st.xf.size();std::vector<uint8_t> mv(n);std::vector<Xf> inv(n);for(size_t i=0;i<n;i++){mv[i]=memcmp(&a.xf[i],&fb.st.xf[i],sizeof(Xf))||memcmp(&b.xf[i],&fb.st.xf[i],sizeof(Xf));if(mv[i])inv[i]=inverse(fb.st.xf[i]);}
  float mvx=0,lim=H*.028f;
  #pragma omp parallel for reduction(max:mvx)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){size_t g=(size_t)y*W+x;V3 P=fb.cam.o+fb.cam.dir(x+.5f,y+.5f)*fb.z[g];V3 A=P,B=P;uint32_t id=fb.id[g];if(id!=NONE&&mv[id]){V3 o=inv[id].p(P);A=a.xf[id].p(o);B=b.xf[id].p(o);}float x0,y0,x1,y1,z;vx[g]=vy[g]=0;if(!a.cam.proj(A,x0,y0,z)||!b.cam.proj(B,x1,y1,z))continue;float u=(x1-x0)*s*.5f,v=(y1-y0)*s*.5f;float l=std::sqrt(u*u+v*v);if(l>lim){u*=lim/l;v*=lim/l;l=lim;}vx[g]=u;vy[g]=v;mvx=std::max(mvx,l);}
  if(mvx<.35f)return;const int ts=20;int tw=(W+ts-1)/ts,tt=(H+ts-1)/ts;std::vector<V3> tm(tw*tt),t2(tw*tt);for(int ty=0;ty<tt;ty++)for(int tx=0;tx<tw;tx++){V3 m(0);for(int y=ty*ts;y<std::min(H,(ty+1)*ts);y++)for(int x=tx*ts;x<std::min(W,(tx+1)*ts);x++){size_t g=(size_t)y*W+x;float l=vx[g]*vx[g]+vy[g]*vy[g];if(l>m.z)m=V3(vx[g],vy[g],l);}tm[ty*tw+tx]=m;}
  int rad=(int)std::ceil(lim/ts);for(int ty=0;ty<tt;ty++)for(int tx=0;tx<tw;tx++){V3 m(0);for(int j=-rad;j<=rad;j++)for(int i=-rad;i<=rad;i++){int X=tx+i,Y=ty+j;if(X<0||Y<0||X>=tw||Y>=tt)continue;V3 v=tm[Y*tw+X];float d=std::max(0,std::max(std::abs(i),std::abs(j))-1)*ts;if(v.z>m.z&&v.z>=d*d)m=v;}t2[ty*tw+tx]=m;}
  Im out(N);const int NT=13;
  #pragma omp parallel for schedule(dynamic,8)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){size_t g=(size_t)y*W+x;V3 T=t2[(y/ts)*tw+x/ts];float L=std::sqrt(T.z);if(L<.35f){out[g]=img[g];continue;}float zc=fb.z[g],lc=std::sqrt(vx[g]*vx[g]+vy[g]*vy[g]);float j=std::fmod(52.9829189f*std::fmod(.06711056f*x+.00583715f*y,1.f),1.f)-.5f;V3 s=img[g]*(1.f/std::max(lc,.5f));float w=1.f/std::max(lc,.5f);
      for(int i=0;i<NT;i++){float t=((i+.5f+j)/NT*2-1);bool own=i&1;float ux=own?vx[g]:T.x,uy=own?vy[g]:T.y;float d=std::fabs(t)*(own?lc:L);int X=(int)std::floor(x+.5f+ux*t),Y=(int)std::floor(y+.5f+uy*t);if(X<0||Y<0||X>=W||Y>=H)continue;size_t q=(size_t)Y*W+X;float zs=fb.z[q],ls=std::sqrt(vx[q]*vx[q]+vy[q]*vy[q]);float ext=.03f*std::min(zc,zs)+.02f;float f=clampf(1-(zs-zc)/ext,0,1),b=clampf(1-(zc-zs)/ext,0,1);float k=f*clampf(1-d/std::max(ls,.3f),0,1)+b*clampf(1-d/std::max(lc,.3f),0,1)+(1-smooth(.95f*std::max(ls,.3f),1.05f*std::max(ls,.3f),d))*(1-smooth(.95f*std::max(lc,.3f),1.05f*std::max(lc,.3f),d))*2;s+=img[q]*k;w+=k;}
      out[g]=s/w;}
  img.swap(out);}
// ACES RRT+ODT fit (S. Hill), gently desaturates highlights and keeps rich blacks
static inline V3 aces(V3 c){V3 a(.59719f*c.x+.35458f*c.y+.04823f*c.z,.07600f*c.x+.90834f*c.y+.01566f*c.z,.02840f*c.x+.13383f*c.y+.83777f*c.z);auto f=[](float v){return (v*(v+.0245786f)-.000090537f)/(v*(.983729f*v+.4329510f)+.238081f);};a=V3(f(a.x),f(a.y),f(a.z));
  return V3(1.60475f*a.x-.53108f*a.y-.07367f*a.z,-.10208f*a.x+1.10813f*a.y-.00605f*a.z,-.00327f*a.x-.07276f*a.y+1.07602f*a.z);}
// cel shading: colours stay as painted, only light sources above white roll off, towards white
static inline V3 celFilm(V3 c){float m=std::max(c.x,std::max(c.y,c.z));if(m<=.8f)return c;float t=.8f+.2f*(1-std::exp(-(m-.8f)*3));return lerp(c*(t/m),V3(t),.85f*smooth(1.f,9.f,m));}
static inline float srgb(float x){x=clampf(x,0,1);return x<.0031308f?12.92f*x:1.055f*std::pow(x,1/2.4f)-.055f;}
void postChain(FrameBuf&fb,const FrameState*pv,const FrameState*nx,ImgF&col,std::vector<uint8_t>&rgb,const Params&P){int W=P.W,H=P.H;size_t N=(size_t)W*H;Post q=fb.st.post;if(fb.st.cel.on)q.grain=0;Im img(N);
  #pragma omp parallel for
  for(size_t i=0;i<N;i++)img[i]=V3(col.c[i*3],col.c[i*3+1],col.c[i*3+2]);
  if(P.dof&&fb.cam.aperture>0)dof(fb,img,W,H);if(P.mblur)motionBlur(fb,pv,nx,img,W,H,P.shutter);
  // bloom pyramid
  std::vector<Im> mp;std::vector<int> mw,mh;Im bl;int bw=0,bh=0;if(q.bloom>0){int w=(W+1)/2,h=(H+1)/2;const Im*src=&img;int sw=W,sh=H;for(int l=0;l<7&&w>4&&h>4;l++){Im d((size_t)w*h);
      #pragma omp parallel for
      for(int y=0;y<h;y++)for(int x=0;x<w;x++){float X=(x+.5f)*sw/w,Y=(y+.5f)*sh/h;V3 c(0);if(l==0){float ws=0;for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){V3 s=bilin(*src,sw,sh,X+i,Y+j);float k=1/(1+std::max(s.x,std::max(s.y,s.z))*q.exposure*.25f);c+=s*k;ws+=k;}c=c/ws;}else{for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)c+=bilin(*src,sw,sh,X+i*1.5f,Y+j*1.5f)*((i?.25f:.5f)*(j?.25f:.5f));}d[(size_t)y*w+x]=c;}
      mp.push_back(std::move(d));mw.push_back(w);mh.push_back(h);src=&mp.back();sw=w;sh=h;w=(w+1)/2;h=(h+1)/2;}
    const float lw[7]={.18f,.2f,.2f,.17f,.12f,.08f,.05f};int L=mp.size();bl=mp[L-1];for(auto&c:bl)c=c*lw[std::min(L-1,6)];bw=mw[L-1];bh=mh[L-1];for(int l=L-2;l>=1;l--){Im u((size_t)mw[l]*mh[l]);
      #pragma omp parallel for
      for(int y=0;y<mh[l];y++)for(int x=0;x<mw[l];x++){float X=(x+.5f)*bw/mw[l],Y=(y+.5f)*bh/mh[l];V3 c(0);for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)c+=bilin(bl,bw,bh,X+i*.75f,Y+j*.75f)*((i?.25f:.5f)*(j?.25f:.5f));u[(size_t)y*mw[l]+x]=c+mp[l][(size_t)y*mw[l]+x]*lw[l];}
      bl.swap(u);bw=mw[l];bh=mh[l];}}
  rgb.resize(N*3);uint32_t fs=hashu(fb.f*7919+13);float asp=(float)W/H;float gs=std::max(1.f,W/800.f);
  std::vector<float> gn;if(q.grain>0){gn.resize(N);std::vector<float> g0(N);
    #pragma omp parallel for
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){uint32_t h=hash3(x,y,fb.f,fs);g0[(size_t)y*W+x]=h01(h)+h01(hashu(h))+h01(hashu(h+1))-1.5f;}
    float k=gs>1.2f?.35f:.15f;
    #pragma omp parallel for
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){auto G=[&](int a,int b){return g0[(size_t)std::clamp(b,0,H-1)*W+std::clamp(a,0,W-1)];};gn[(size_t)y*W+x]=(G(x,y)+k*(G(x-1,y)+G(x+1,y)+G(x,y-1)+G(x,y+1)))*(2.f/std::sqrt(1+4*k*k));}}
  #pragma omp parallel for schedule(static)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){size_t g=(size_t)y*W+x;float ux=((x+.5f)/W*2-1),uy=((y+.5f)/H*2-1);V3 c=img[g];float r2=ux*ux*asp*asp+uy*uy;
      if(q.chroma>0){float k=q.chroma*.004f*r2;V3 a=bilin(img,W,H,x+.5f+ux*W*.5f*k,y+.5f+uy*H*.5f*k),b=bilin(img,W,H,x+.5f-ux*W*.5f*k,y+.5f-uy*H*.5f*k);c.x=a.x;c.z=b.z;}
      if(q.bloom>0)c=c*(1-q.bloom)+bilin(bl,bw,bh,(x+.5f)*bw/W,(y+.5f)*bh/H)*(q.bloom*1.6f);
      float vg=1-q.vignette*smooth(.25f,1.25f,std::sqrt(ux*ux*.55f+uy*uy*.75f));if(fb.st.cel.on)c=celFilm(c*(q.exposure*vg*vg));else{c=c*(q.exposure*vg*vg*2.05f);c=aces(c);}for(int k=0;k<3;k++)c[k]=clampf(c[k],0,1);
      V3 s(srgb(c.x),srgb(c.y),srgb(c.z));s=s*q.gain+q.lift*(V3(1)-s);float l=lum(s);s=V3(l)+(s-V3(l))*q.sat;if(q.contrast!=1)for(int k=0;k<3;k++)s[k]=(s[k]-.38f)*q.contrast+.38f;
      l=clampf(lum(s),0,1);if(q.grain>0){float a=q.grain*(.25f+1.6f*l*(1-l)*1.5f)*.55f;s+=V3(gn[g]*a);}s=s*q.fade;
      uint32_t h=hash3(x,y,fb.f,99);for(int k=0;k<3;k++){float d=h01(h)-.5f;h=hashu(h+k);d+=h01(h)-.5f;rgb[g*3+k]=(uint8_t)clampf(s[k]*255+.5f+d*.5f,0,255);}}}
// ---- writers. zlib is loaded at run time so build.sh needs no extra libraries
typedef int(*compress2_t)(uint8_t*,unsigned long*,const uint8_t*,unsigned long,int);typedef unsigned long(*crc32_t)(unsigned long,const uint8_t*,unsigned);
bool writeImage(const std::string&fn,const uint8_t*rgb,int W,int H){static void*z=dlopen("libz.so.1",RTLD_NOW);static auto comp=z?(compress2_t)dlsym(z,"compress2"):nullptr;static auto crc=z?(crc32_t)dlsym(z,"crc32"):nullptr;bool png=fn.size()>4&&fn.substr(fn.size()-4)==".png";
  if(!png||!comp||!crc){if(fn.size()>4&&fn.substr(fn.size()-4)==".ppm"){FILE*f=fopen(fn.c_str(),"wb");if(!f)return false;fprintf(f,"P6 %d %d 255\n",W,H);fwrite(rgb,1,(size_t)W*H*3,f);fclose(f);return true;}
    std::string c="ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s "+std::to_string(W)+"x"+std::to_string(H)+" -i - -q:v 2 " VF_Q+fn+VF_Q;FILE*p=popen(c.c_str(),VF_POPEN_W);if(!p)return false;fwrite(rgb,1,(size_t)W*H*3,p);return pclose(p)==0;}
  FILE*f=fopen(fn.c_str(),"wb");if(!f){printf("cannot write %s\n",fn.c_str());return false;}std::vector<uint8_t> raw((size_t)(W*3+1)*H);
  #pragma omp parallel for
  for(int y=0;y<H;y++){uint8_t*o=&raw[(size_t)y*(W*3+1)];const uint8_t*s=rgb+(size_t)y*W*3;*o++=1;for(int i=0;i<W*3;i++)o[i]=s[i]-(i>=3?s[i-3]:0);}
  unsigned long n=raw.size()+raw.size()/500+1024;std::vector<uint8_t> z2(n);comp(z2.data(),&n,raw.data(),raw.size(),1);auto be=[](uint8_t*p,uint32_t v){p[0]=v>>24;p[1]=v>>16;p[2]=v>>8;p[3]=v;};
  auto chunk=[&](const char*t,const uint8_t*d,size_t l){std::vector<uint8_t> b(l+12);be(&b[0],l);memcpy(&b[4],t,4);if(l)memcpy(&b[8],d,l);be(&b[8+l],crc(0,&b[4],l+4));fwrite(b.data(),1,b.size(),f);};
  const uint8_t sig[8]={137,80,78,71,13,10,26,10};fwrite(sig,1,8,f);uint8_t ih[13];be(ih,W);be(ih+4,H);ih[8]=8;ih[9]=2;ih[10]=ih[11]=ih[12]=0;chunk("IHDR",ih,13);chunk("IDAT",z2.data(),n);chunk("IEND",nullptr,0);fclose(f);return true;}
}
