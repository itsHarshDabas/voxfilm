// GPU renderer: uploads the scene, then runs each frame as a chain of kernels. Nothing here knows which device runs them.
#include "gpu.h"
#include <cstdio>
#include <omp.h>
namespace core {
struct GpuRenderer::Impl{ std::unique_ptr<GpuDevice> d; std::vector<Instance> inst; std::vector<uint8_t> dyn; std::vector<int> meshOf; V3 smC{0}; float smR=20; GParams p{};
  std::vector<GMap> maps; size_t mapCap=0; void*lights=nullptr,*mapTab=nullptr; size_t mapTabN=0; int W=0,H=0; size_t geo=0; double tRender=0,tClean=0,tTaa=0,tFetch=0; int nR=0,nC=0;
  std::vector<std::shared_ptr<void>> keep; std::shared_ptr<void> spare;
  std::shared_ptr<void> make(size_t n){GpuDevice*q=d.get();return std::shared_ptr<void>(q->alloc(std::max<size_t>(n,64)),[q](void*x){q->free(x);});}
  template<class T> T*own(size_t n){keep.push_back(make(n*sizeof(T)));return (T*)keep.back().get();}
  float*image(){return own<float>((size_t)W*H*3);}
  GFrame&dev(FrameBuf&fb); void sizes(const Params&P); };
struct FrameDev{ GFrame g{}; std::shared_ptr<void> mem,inst; };
GFrame&GpuRenderer::Impl::dev(FrameBuf&fb){if(!fb.dev){auto f=std::make_shared<FrameDev>();size_t N=(size_t)W*H,qn=(size_t)p.qw*p.qh,al=256;auto up=[&](size_t b){return (b+al-1)/al*al;};
    size_t s3=up(N*6),s1=up(N*2),s4=up(N*4),sq=up(qn*8);f->mem=make(5*s3+2*s1+3*s4+sq);char*o=(char*)f->mem.get();auto take=[&](size_t b){char*r=o;o+=b;return r;};GFrame&g=f->g;
    g.Ld=(h16*)take(s3);g.Ls=(h16*)take(s3);g.A=(h16*)take(s3);g.Nr=(h16*)take(s3);g.E=(h16*)take(s3);g.T=(h16*)take(s1);g.Sa=(h16*)take(s1);g.z=(float*)take(s4);g.id=(uint32_t*)take(s4);g.nr=(uint32_t*)take(s4);g.q=(float*)take(sq);
    f->inst=make(inst.size()*sizeof(GInst));g.inst=(GInst*)f->inst.get();fb.dev=f;}
  return ((FrameDev*)fb.dev.get())->g;}
GpuRenderer::GpuRenderer(Scene&S,const std::vector<FrameState>&probe,const std::vector<uint8_t>&dynMask,const Params&P,bool emulate):m(new Impl){auto t0=clk::now();auto&I=*m;
  auto&reg=gpuMaterials();std::vector<GMat> mats;for(auto&M:S.mats){GMat g;g.m=M;g.id=-1;g.pad=0;if(M.fn){for(size_t i=0;i<reg.size();i++)if(reg[i].fn==M.fn)g.id=(int)i;if(g.id<0)throw GpuError("a material of this shot has no GPU version. Move its function to a *_mats.h header and list it with VF_MATERIAL, see engine/vf.h");}g.m.fn=nullptr;mats.push_back(g);}
  if(mats.empty()){GMat g;g.id=-1;g.pad=0;mats.push_back(g);}
  if(emulate)I.d=newEmuDevice(reg,S,probe,dynMask,P);else I.d=newCudaDevice(reg);
  I.inst=S.inst;for(auto&q:I.inst)I.meshOf.push_back(q.mesh<0||q.mesh>=(int)S.meshes.size()?0:q.mesh);I.dyn=dynMask;I.W=P.W;I.H=P.H;GParams&p=I.p;p.W=P.W;p.H=P.H;p.qw=(P.W+3)/4;p.qh=(P.H+3)/4;
  // meshes: one block of memory holding every vertex and index array
  size_t nm=S.meshes.size(),tot=0,tris=0;auto up=[](size_t b){return (b+63)/64*64;};auto each=[&](Mesh&q,auto&&f){size_t n=q.P.size();f(q.P.data(),n*12,0);f(q.N.data(),q.N.size()==n?n*12:0,1);f(q.C.data(),q.C.size()==n?n*12:0,2);f(q.K.data(),q.K.size()==n?n*4:0,3);f(q.I.data(),q.I.size()*4,4);f(q.M.data(),q.M.size()*3>=q.I.size()?q.I.size()/3*2:0,5);};
  for(auto&q:S.meshes){each(q,[&](const void*,size_t b,int){tot+=up(b);});tris+=q.I.size()/3;}char*base=I.own<char>(tot);std::vector<GMesh> gm(nm);std::vector<size_t> nv(nm);size_t at=0;
  for(size_t i=0;i<nm;i++){auto&q=S.meshes[i];const void*ptr[6]={};each(q,[&](const void*src,size_t b,int k){if(!b)return;I.d->upload(base+at,src,b);ptr[k]=base+at;at+=up(b);});gm[i]={(const V3*)ptr[0],(const V3*)ptr[1],(const V3*)ptr[2],(const float*)ptr[3],(const uint32_t*)ptr[4],(const uint16_t*)ptr[5],(uint32_t)(q.I.size()/3),0};nv[i]=q.P.size();}
  // bounds of the still scene, for the sun shadow map
  V3 lo(1e9f),hi(-1e9f);std::vector<V3> mc(nm);std::vector<float> mr(nm);
  #pragma omp parallel for schedule(dynamic,1)
  for(size_t i=0;i<nm;i++){V3 a(1e9f),b(-1e9f);for(auto&v:S.meshes[i].P)for(int k=0;k<3;k++){a[k]=std::min(a[k],v[k]);b[k]=std::max(b[k],v[k]);}if(S.meshes[i].P.empty())a=b=V3(0);mc[i]=(a+b)*.5f;mr[i]=length(b-a)*.5f;}
  for(size_t i=0;i<I.inst.size();i++){int q=I.inst[i].mesh;if(q<0||q>=(int)nm||dynMask[i]||!probe[0].vis[i])continue;const Xf&x=probe[0].xf[i];V3 c=x.p(mc[q]);float r=mr[q]*std::max(length(x.X),std::max(length(x.Y),length(x.Z)));for(int k=0;k<3;k++){lo[k]=std::min(lo[k],c[k]-r);hi[k]=std::max(hi[k],c[k]+r);}}
  sunRegion(probe,lo,hi,I.smC,I.smR);
  GMesh*mt=I.own<GMesh>(nm);I.d->upload(mt,gm.data(),nm*sizeof(GMesh));p.mesh=mt;GMat*at2=I.own<GMat>(mats.size());I.d->upload(at2,mats.data(),mats.size()*sizeof(GMat));p.mat=at2;p.nMat=mats.size();
  I.d->buildMeshes(gm,nv);I.geo=I.d->used();
  Fog F;fogGrid(P,F);p.fx=F.nx;p.fy=F.ny;p.fz=F.nz;p.zn=F.zn;p.zf=F.zf;p.ln=F.ln;p.fogM=P.fogM;p.fogS=I.own<float>((size_t)F.nx*F.ny*(F.nz+1)*4);Buf<uint8_t> nz;fogNoiseTable(nz);uint8_t*n8=I.own<uint8_t>(nz.n);I.d->upload(n8,nz.p,nz.n);p.noise=n8;
  p.accD=(V3*)I.image();p.accS=(V3*)I.image();p.tmp=I.own<float>((size_t)p.qw*p.qh*2);p.aux=I.image();p.nrm=I.image();I.lights=I.own<GLight>(64);
  // everything still to come must fit too: say so now, while the CPU renderer can take over
  {size_t N=(size_t)I.W*I.H,frames=2*P.R+2*P.R2+2,need=frames*(N*48+I.inst.size()*sizeof(GInst))+N*12*(2*P.R2+4)+N*700,have=I.d->avail();if(have<need){char b[160];snprintf(b,160,"not enough video memory: the frames need about %.1f GB more, %.1f GB is free",need/1073741824.,have/1073741824.);throw GpuError(b);}}
  if(!emulate)for(auto&q:S.meshes){auto drop=[](auto&v){std::decay_t<decltype(v)>().swap(v);};drop(q.P);drop(q.N);drop(q.C);drop(q.K);drop(q.I);drop(q.M);} // the card has them now
  printf("scene on %s: %zu meshes, %zu unique tris at full detail, %zu instances, %zu lights, %zu mats, %.2f GB for geometry, ready in %.2fs\n",I.d->name().c_str(),nm,tris,I.inst.size(),S.lights.size(),S.mats.size(),I.geo/1073741824.,since(t0));fflush(stdout);}
GpuRenderer::~GpuRenderer(){}
void GpuRenderer::render(FrameBuf&fb,const Params&P){auto t0=clk::now();auto&I=*m;GParams&p=I.p;FrameState&s=fb.st;GFrame&g=I.dev(fb);g.cam=s.cam;g.f=fb.f;g.spp=fb.spp;g.w=1;
  size_t n=I.inst.size();std::vector<GInst> gi(n);std::vector<uint8_t> mask(n);
  #pragma omp parallel for schedule(static)
  for(size_t i=0;i<n;i++){const Instance&q=I.inst[i];GInst&o=gi[i];o.xf=s.xf[i];o.inv=inverse(s.xf[i]);o.tint=s.tint[i];o.mesh=q.mesh<0?0:q.mesh;o.seed=q.seed;o.vis=s.vis[i];o.dyn=I.dyn[i];o.pad[0]=o.pad[1]=0;mask[i]=s.vis[i]&&q.mesh>=0?(q.camVisible?1:0)|2|(q.shadow?4:0):0;}
  I.d->upload((void*)g.inst,gi.data(),n*sizeof(GInst));p.top=I.d->place(s,g.inst,mask,I.meshOf);
  p.aa=P.aa;p.nee=P.nee;p.bounces=P.bounces;p.adapt=P.adapt;p.rr=P.rr;p.ao=P.ao;p.giClamp=P.giClamp;p.despike=P.despike;p.t=s.t;p.expo=s.post.exposure;p.env=s.env;p.cel=s.cel;p.cur=g;p.nWin=0;p.fogOn=P.fog&&s.env.fog>0;
  std::vector<LightRT> L;gatherLights(s,L);std::vector<GLight> gl;std::vector<GMap> gm;
  for(auto&l:L){GLight o;o.type=l.type;o.pos=l.pos;o.dir=l.dir;o.radius=l.radius;o.power=l.power;o.lumP=l.lumP;o.cosIn=l.cosIn;o.cosOut=l.cosOut;o.volume=l.volume;o.sinA=l.sinA;o.idx=l.idx;o.map=-1;
    o.range=0;if(l.volume>0){float r=l.type==L_SUN?1e9f:std::sqrt(std::max(0.f,l.lumP*l.volume*s.env.fog*s.post.exposure/1.2e-4f));if(r>.05f)o.range=r;}
    if(s.lights[l.idx].shadowMap&&P.fog){ShadowMap k=mapLayout(l,P,I.smC,I.smR);size_t i=gm.size();if(I.maps.size()<=i)I.maps.push_back(GMap{});GMap&M=I.maps[i];if(M.n<k.n){M.d=I.own<float>((size_t)k.n*k.n);}int cap=std::max(M.n,k.n);GMap q;q.kind=k.kind;q.n=k.n;q.pos=k.pos;q.X=k.X;q.Y=k.Y;q.Z=k.Z;q.ext=k.ext;q.tanA=k.tanA;q.tn=l.type==L_SUN?0:.02f;q.d=M.d;M.n=cap;o.map=(int)i;gm.push_back(q);}
    gl.push_back(o);}
  p.nL=gl.size();if(p.nL)I.d->upload(I.lights,gl.data(),gl.size()*sizeof(GLight));p.L=(GLight*)I.lights;if(gm.size()>I.mapTabN){I.mapTabN=gm.size()+8;I.mapTab=I.own<GMap>(I.mapTabN);}if(gm.size())I.d->upload(I.mapTab,gm.data(),gm.size()*sizeof(GMap));p.maps=(GMap*)I.mapTab;
  for(auto&q:gm){p.sm=q;I.d->launch(KN_ShadowMap,q.n,q.n,p);}
  if(p.fogOn)I.d->launch(KN_Fog,p.fx,p.fy,p);
  for(int a=0;a<fb.spp;a+=GCHUNK){p.p0=a;p.pn=std::min(GCHUNK,fb.spp-a);I.d->launch(KN_Light,I.W,I.H,p);}
  I.d->launch(KN_Finish,I.W,I.H,p);I.d->launch(KN_Stat1,p.qw,p.qh,p);I.d->launch(KN_Stat2,p.qw,p.qh,p);I.d->finish();I.tRender+=since(t0);I.nR++;
  if(P.verbose>1)printf("  f%d gpu light %.3fs\n",fb.f,since(t0));}
static float*img(GpuRenderer::Impl&I,ImgF&o){if(!o.dev)o.dev=I.make((size_t)I.W*I.H*12);return (float*)o.dev.get();}
void GpuRenderer::clean(std::vector<FrameBuf*>&win,FrameBuf&cur,ImgF&out,const Params&P){auto t0=clk::now();auto&I=*m;GParams&p=I.p;p.cur=I.dev(cur);p.cur.spp=cur.spp;p.expo=cur.st.post.exposure;p.nWin=0;
  for(auto*g:win)if(g!=&cur&&g->f>=0&&p.nWin<GWIN){float d=(g->f-cur.f)/(P.R+.75f);GFrame q=I.dev(*g);q.w=(1-d*d)*(1-d*d*.35f)*g->spp;p.win[p.nWin++]=q;}
  p.img=img(I,out);I.d->launch(KN_Gather,I.W,I.H,p);
  if(P.dbg.empty()){if(P.denoise){I.d->launch(KN_Aux,I.W,I.H,p);if(!I.spare)I.spare=I.make((size_t)I.W*I.H*12);I.d->denoise(p.img,p.aux,p.nrm,(float*)I.spare.get(),I.W,I.H,P.oidnQ,cur.st.post.exposure*1.2f);std::swap(out.dev,I.spare);p.img=(float*)out.dev.get();}I.d->launch(KN_Composite,I.W,I.H,p);}
  I.d->finish();out.f=cur.f;I.tClean+=since(t0);I.nC++;}
void GpuRenderer::taa(std::vector<std::pair<FrameBuf*,ImgF*>>&win,FrameBuf&cur,ImgF&cc,ImgF&out,const Params&P){auto t0=clk::now();auto&I=*m;GParams&p=I.p;p.cur=I.dev(cur);p.expo=cur.st.post.exposure;p.nWin=0;p.img=img(I,cc);p.out=img(I,out);
  for(auto&g:win)if(g.first!=&cur&&p.nWin<GWIN){GFrame q=I.dev(*g.first);int d=std::abs(g.first->f-cur.f);q.w=d==1?.8f:d==2?.5f:.3f;q.img=img(I,*g.second);p.win[p.nWin++]=q;}
  I.d->launch(KN_Taa,I.W,I.H,p);I.d->finish();out.f=cur.f;I.tTaa+=since(t0);}
void GpuRenderer::fetch(FrameBuf&fb,ImgF&im,const Params&P,bool all){auto t0=clk::now();auto&I=*m;size_t N=(size_t)I.W*I.H;GFrame&g=I.dev(fb);im.c.alloc(N*3);I.d->download(im.c.p,img(I,im),N*12);fb.z.alloc(N);fb.id.alloc(N);I.d->download(fb.z.p,g.z,N*4);I.d->download(fb.id.p,g.id,N*4);
  if(all){fb.alloc(P.W,P.H);const void*s[]={g.Ld,g.Ls,g.A,g.Nr,g.E};Buf<half>*d[]={&fb.Ld,&fb.Ls,&fb.A,&fb.Nr,&fb.E};for(int k=0;k<5;k++)I.d->download(d[k]->p,s[k],N*6);I.d->download(fb.T.p,g.T,N*2);I.d->download(fb.Sa.p,g.Sa,N*2);I.d->download(fb.nr.p,g.nr,N*4);I.d->download(fb.q.p,g.q,(size_t)fb.qw*fb.qh*8);}
  I.tFetch+=since(t0);}
std::string GpuRenderer::report(){char b[256];auto&I=*m;snprintf(b,256,"gpu: light %.3fs x %d frames, filter+denoise %.3fs, taa %.3fs, download %.3fs | video memory %.2f GB",I.tRender/std::max(1,I.nR),I.nR,I.tClean/std::max(1,I.nC),I.tTaa/std::max(1,I.nC),I.tFetch/std::max(1,I.nC),I.d->used()/1073741824.);return b;}
}
