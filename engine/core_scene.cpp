// Persistent Embree scene, per-frame updates, ray-cast shadow maps, froxel fog.
#include "core.h"
#include <cstdio>
#include <omp.h>
#include <cstdlib>
#ifndef _WIN32
#include <sys/mman.h>
#endif
namespace core {
Cam makeCam(const Camera&c,int W,int H){Cam k;k.o=c.pos;k.fw=normalize(c.target-c.pos);V3 u=std::fabs(k.fw.y)>.9995f?V3(0,0,-1):V3(0,1,0);k.rt=normalize(cross(k.fw,u));k.up=cross(k.rt,k.fw);
  float a=std::cos(c.roll),b=std::sin(c.roll);V3 r=k.rt*a+k.up*b;k.up=k.up*a-k.rt*b;k.rt=r;k.th=std::tan(c.fovY*.5f);k.asp=(float)W/H;k.W=W;k.H=H;k.focus=c.focus>0?c.focus:length(c.target-c.pos);k.aperture=c.aperture;return k;}
void FrameBuf::alloc(int W,int H){size_t n=(size_t)W*H;for(auto*b:{&Ld,&Ls,&A,&Nr,&E})b->alloc(n*3);T.alloc(n);Sa.alloc(n);z.alloc(n);id.alloc(n);nr.alloc(n);qw=(W+3)/4;qh=(H+3)/4;q.alloc((size_t)qw*qh*2);}
static bool same(const Xf&a,const Xf&b){return !memcmp(&a,&b,sizeof(Xf));}
// Vertex clustering: collapses the raised texel chips to a few-cm surface. Only seen by diffuse GI rays beyond the contact range.
static Mesh makeProxy(const Mesh&m,float c){Mesh o;size_t nv=m.P.size(),nt=m.I.size()/3;size_t cap=1024;while(cap<nv*2)cap*=2;struct E{uint64_t k;uint32_t v;};std::vector<E> tb(cap,E{~0ull,0});std::vector<uint32_t> mp(nv);std::vector<float> cnt;bool hc=m.C.size()==nv,hk=m.K.size()==nv;
  auto mix=[](uint64_t x){x^=x>>31;x*=0x7fb5d329728ea185ull;x^=x>>27;x*=0x81dadef4bc2dd44dull;return x^(x>>33);};
  for(size_t i=0;i<nv;i++){V3 p=m.P[i]*(1/c)+V3(.37f);uint64_t k=(uint64_t)((int64_t)std::floor(p.x)+(1<<20))<<42|(uint64_t)((int64_t)std::floor(p.y)+(1<<20))<<21|(uint64_t)((int64_t)std::floor(p.z)+(1<<20));size_t h=mix(k)&(cap-1);while(tb[h].k!=~0ull&&tb[h].k!=k)h=(h+1)&(cap-1);if(tb[h].k==~0ull){tb[h]={k,(uint32_t)o.P.size()};o.P.push_back(V3(0));cnt.push_back(0);if(hc)o.C.push_back(V3(0));if(hk)o.K.push_back(0);}uint32_t v=tb[h].v;mp[i]=v;o.P[v]+=m.P[i];cnt[v]+=1;if(hc)o.C[v]+=m.C[i];if(hk)o.K[v]+=m.K[i];}
  for(size_t i=0;i<o.P.size();i++){float w=1/cnt[i];o.P[i]=o.P[i]*w;if(hc)o.C[i]=o.C[i]*w;if(hk)o.K[i]*=w;}
  size_t c2=1024;while(c2<std::min(nt,o.P.size()*6)*2)c2*=2;std::vector<uint64_t> ts(c2,~0ull);size_t used=0;for(size_t t=0;t<nt;t++){uint32_t a=mp[m.I[t*3]],b=mp[m.I[t*3+1]],d=mp[m.I[t*3+2]];if(a==b||b==d||a==d)continue;uint32_t lo=std::min(a,std::min(b,d)),hi=std::max(a,std::max(b,d)),mi=a^b^d^lo^hi;uint64_t k=mix(((uint64_t)lo<<40)^((uint64_t)mi<<20)^hi)&~1ull;size_t h=k>>8&(c2-1);bool dup=false;while(ts[h]!=~0ull){if(ts[h]==k){dup=true;break;}h=(h+1)&(c2-1);}if(dup)continue;if(used*4<c2*3){ts[h]=k;used++;}o.I.push_back(a);o.I.push_back(b);o.I.push_back(d);if(m.M.size())o.M.push_back(t<m.M.size()?m.M[t]:0);}
  o.P.reserve(o.P.size()+2);return o;}
// Back the BVHs and meshes with 2 MB pages (this process only): random GI rays over a GB of geometry otherwise spend much of their time in TLB misses
#ifdef _WIN32
static void useHugePages(){} // 2 MB pages need an administrator privilege on Windows; speed only, no effect on the image
#else
static void useHugePages(){FILE*f=fopen("/proc/self/maps","r");if(!f)return;struct Rg{uintptr_t a,b;};std::vector<Rg> v;char ln[512];while(fgets(ln,512,f)){unsigned long a,b,off,ino;char pm[8],dv[16];if(sscanf(ln,"%lx-%lx %7s %lx %15s %lu",&a,&b,pm,&off,dv,&ino)<6)continue;if(ino||pm[0]!='r'||pm[1]!='w'||strstr(ln,"[stack")||strstr(ln,"[v"))continue;a=(a+0x1fffff)&~0x1ffffful;b&=~0x1ffffful;if(b>a)v.push_back({a,b});}fclose(f);
  std::vector<Rg> w;for(auto&r:v)for(uintptr_t a=r.a;a<r.b;a+=64ul<<20)w.push_back({a,std::min(r.b,a+(64ul<<20))});
  #pragma omp parallel for schedule(dynamic,1)
  for(size_t i=0;i<w.size();i++){madvise((void*)w[i].a,w[i].b-w[i].a,14/*MADV_HUGEPAGE*/);madvise((void*)w[i].a,w[i].b-w[i].a,25/*MADV_COLLAPSE*/);}}
#endif
void SceneRT::init(Scene&s,const std::vector<FrameState>&probe,const std::vector<uint8_t>&dynMask){S=&s;auto t0=clk::now();dev=rtcNewDevice(getenv("VF_EMB")?getenv("VF_EMB"):nullptr);int bq=getenv("VF_BQ")?atoi(getenv("VF_BQ")):1,sfl=getenv("VF_SF")?atoi(getenv("VF_SF")):0,tq=getenv("VF_TQ")?atoi(getenv("VF_TQ")):1;size_t nm=s.meshes.size();ms.resize(nm);mrad.resize(nm);mctr.resize(nm);
  for(size_t i=0;i<nm;i++){auto&m=s.meshes[i];tris+=m.I.size()/3;V3 lo(1e9f),hi(-1e9f);for(auto&p:m.P)for(int k=0;k<3;k++){lo[k]=std::min(lo[k],p[k]);hi[k]=std::max(hi[k],p[k]);}if(m.P.empty())lo=hi=V3(0);mctr[i]=(lo+hi)*.5f;mrad[i]=length(hi-lo)*.5f;}
  // Embree reads 16 bytes per vertex: pad so that shared float3 buffers never read past the end
  #pragma omp parallel for schedule(dynamic,1)
  for(size_t i=0;i<nm;i++){auto&m=s.meshes[i];m.P.reserve(m.P.size()+2);ms[i]=rtcNewScene(dev);if(m.I.size()>=3){RTCGeometry g=rtcNewGeometry(dev,RTC_GEOMETRY_TYPE_TRIANGLE);rtcSetGeometryBuildQuality(g,(RTCBuildQuality)bq);rtcSetSceneBuildQuality(ms[i],(RTCBuildQuality)bq);rtcSetSceneFlags(ms[i],(RTCSceneFlags)sfl);
    rtcSetSharedGeometryBuffer(g,RTC_BUFFER_TYPE_VERTEX,0,RTC_FORMAT_FLOAT3,m.P.data(),0,12,m.P.size());rtcSetSharedGeometryBuffer(g,RTC_BUFFER_TYPE_INDEX,0,RTC_FORMAT_UINT3,m.I.data(),0,12,m.I.size()/3);rtcSetGeometryMask(g,0xffffffff);rtcCommitGeometry(g);rtcAttachGeometry(ms[i],g);rtcReleaseGeometry(g);}
    rtcCommitScene(ms[i]);}
  // proxies
  px.resize(nm);lm.resize(nm);msL=ms;size_t lt=0,mt=0;for(size_t i=0;i<nm;i++)lm[i]=&s.meshes[i];if(lod){
   #pragma omp parallel for schedule(dynamic,1) reduction(+:lt)
   for(size_t i=0;i<nm;i++){auto&m=s.meshes[i];size_t nt=m.I.size()/3;if(nt<300){lt+=nt;continue;}px[i]=makeProxy(m,clampf(mrad[i]*2/26,.012f,.05f));if(px[i].I.size()/3>nt*6/10||px[i].I.size()<3){px[i]=Mesh();lt+=nt;continue;}lt+=px[i].I.size()/3;lm[i]=&px[i];auto&q=px[i];
     RTCScene x=rtcNewScene(dev);RTCGeometry g=rtcNewGeometry(dev,RTC_GEOMETRY_TYPE_TRIANGLE);rtcSetSharedGeometryBuffer(g,RTC_BUFFER_TYPE_VERTEX,0,RTC_FORMAT_FLOAT3,q.P.data(),0,12,q.P.size());rtcSetSharedGeometryBuffer(g,RTC_BUFFER_TYPE_INDEX,0,RTC_FORMAT_UINT3,q.I.data(),0,12,q.I.size()/3);rtcSetGeometryMask(g,0xffffffff);rtcCommitGeometry(g);rtcAttachGeometry(x,g);rtcReleaseGeometry(g);rtcCommitScene(x);msL[i]=x;}}
  size_t n=s.inst.size();gl.assign(n,nullptr);cur.resize(n);inv.resize(n);curVis.assign(n,0);isDyn.assign(n,0);g.assign(n,nullptr);gd.assign(n,nullptr);tint.resize(n);
  for(size_t i=0;i<n;i++)isDyn[i]=dynMask[i];
  top=rtcNewScene(dev);stat=rtcNewScene(dev);dyn=rtcNewScene(dev);topL=rtcNewScene(dev);for(auto x:{top,stat,dyn,topL}){rtcSetSceneFlags(x,tq==2?RTC_SCENE_FLAG_NONE:RTC_SCENE_FLAG_DYNAMIC);rtcSetSceneBuildQuality(x,(RTCBuildQuality)tq);}
  bbLo=V3(1e9f);bbHi=V3(-1e9f);
  for(size_t i=0;i<n;i++){auto&I=s.inst[i];cur[i]=probe[0].xf[i];inv[i]=inverse(cur[i]);tint[i]=probe[0].tint[i];curVis[i]=probe[0].vis[i];if(I.mesh<0||I.mesh>=(int)nm){curVis[i]=0;isDyn[i]=0;continue;}
    g[i]=rtcNewGeometry(dev,RTC_GEOMETRY_TYPE_INSTANCE);rtcSetGeometryInstancedScene(g[i],ms[I.mesh]);if(lod&&isDyn[i]){gl[i]=rtcNewGeometry(dev,RTC_GEOMETRY_TYPE_INSTANCE);rtcSetGeometryInstancedScene(gl[i],msL[I.mesh]);}setInst(i);rtcAttachGeometryByID(top,g[i],(unsigned)i);if(gl[i])rtcAttachGeometryByID(topL,gl[i],(unsigned)i);if(isDyn[i])dynN++;
    if(I.shadow){RTCGeometry h=rtcNewGeometry(dev,RTC_GEOMETRY_TYPE_INSTANCE);rtcSetGeometryInstancedScene(h,ms[I.mesh]);rtcSetGeometryTransform(h,0,RTC_FORMAT_FLOAT3X4_COLUMN_MAJOR,&cur[i]);rtcSetGeometryMask(h,curVis[i]?4:0);rtcCommitGeometry(h);rtcAttachGeometryByID(isDyn[i]?dyn:stat,h,(unsigned)i);if(isDyn[i])gd[i]=h;else rtcReleaseGeometry(h);}
    if(!isDyn[i]&&curVis[i]){V3 c=cur[i].p(mctr[I.mesh]);float r=mrad[I.mesh]*std::max(length(cur[i].X),std::max(length(cur[i].Y),length(cur[i].Z)));for(int k=0;k<3;k++){bbLo[k]=std::min(bbLo[k],c[k]-r);bbHi[k]=std::max(bbHi[k],c[k]+r);}}}
  if(lod){ // all static proxies flattened into one world-space BVH: no overlapping instance boxes to wade through
    std::vector<size_t> pv[2],pt[2];for(int k=0;k<2;k++){pv[k].assign(n+1,0);pt[k].assign(n+1,0);}for(size_t i=0;i<n;i++){bool on=g[i]&&!isDyn[i]&&curVis[i];int k=s.inst[i].shadow?0:1;for(int j=0;j<2;j++){pv[j][i+1]=pv[j][i]+(on&&j==k?lm[s.inst[i].mesh]->P.size():0);pt[j][i+1]=pt[j][i]+(on&&j==k?lm[s.inst[i].mesh]->I.size()/3:0);}}
    merged=rtcNewScene(dev);for(int k=0;k<2;k++){size_t V=pv[k][n],T=pt[k][n];if(!T)continue;mP[k].resize(V+2);mI[k].resize(T*3);mR[k].resize(T);
      #pragma omp parallel for schedule(dynamic,16)
      for(size_t i=0;i<n;i++){size_t a=pv[k][i],b=pt[k][i];if(pt[k][i+1]==b)continue;const Mesh&m=*lm[s.inst[i].mesh];for(size_t j=0;j<m.P.size();j++)mP[k][a+j]=cur[i].p(m.P[j]);for(size_t j=0;j<m.I.size();j++)mI[k][b*3+j]=(uint32_t)(a+m.I[j]);for(size_t j=0;j<m.I.size()/3;j++)mR[k][b+j]={(uint32_t)i,(uint32_t)j};}
      RTCGeometry q=rtcNewGeometry(dev,RTC_GEOMETRY_TYPE_TRIANGLE);rtcSetSharedGeometryBuffer(q,RTC_BUFFER_TYPE_VERTEX,0,RTC_FORMAT_FLOAT3,mP[k].data(),0,12,V);rtcSetSharedGeometryBuffer(q,RTC_BUFFER_TYPE_INDEX,0,RTC_FORMAT_UINT3,mI[k].data(),0,12,T);rtcSetGeometryMask(q,k?2:6);rtcCommitGeometry(q);rtcAttachGeometryByID(merged,q,k);rtcReleaseGeometry(q);mt+=T;}
    rtcCommitScene(merged);RTCGeometry q=rtcNewGeometry(dev,RTC_GEOMETRY_TYPE_INSTANCE);rtcSetGeometryInstancedScene(q,merged);Xf id;rtcSetGeometryTransform(q,0,RTC_FORMAT_FLOAT3X4_COLUMN_MAJOR,&id);rtcSetGeometryMask(q,7);rtcCommitGeometry(q);MERGED=(uint32_t)n;rtcAttachGeometryByID(topL,q,MERGED);rtcReleaseGeometry(q);}
  rtcCommitScene(stat);if(!getenv("VF_NOHP")){auto th=clk::now();useHugePages();if(getenv("VF_HP"))printf("hugepages %.2fs\n",since(th));}
  // region covered by the sun shadow map: what the camera can see (<=34 blocks) over the whole shot, inside the scene bounds
  {V3 lo(1e9f),hi(-1e9f);for(auto&p:probe)for(int k=0;k<5;k++){V3 q=p.cam.o;if(k<4)q=q+p.cam.dir(k&1?p.cam.W:0,k&2?p.cam.H:0)*34.f;for(int a=0;a<3;a++){lo[a]=std::min(lo[a],q[a]);hi[a]=std::max(hi[a],q[a]);}}
   for(int a=0;a<3;a++){lo[a]=std::max(lo[a],bbLo[a]);hi[a]=std::min(hi[a],bbHi[a]);if(lo[a]>hi[a])lo[a]=hi[a]=(lo[a]+hi[a])*.5f;}smC=(lo+hi)*.5f;smR=std::max(1.f,length(hi-lo)*.5f);}
  sm.resize(std::max(s.lights.size(),probe[0].lights.size()));
  // tileable noise for fog density
  noise.alloc(68*64*64+64);
  #pragma omp parallel for
  for(int z=0;z<64;z++)for(int y=0;y<64;y++)for(int x=0;x<64;x++){float a=.5f,r=0,nn=0;for(int o=0;o<3;o++){int per=8<<o;float fx=x*per/64.f,fy=y*per/64.f,fz=z*per/64.f;int ix=fx,iy=fy,iz=fz;float u=fx-ix,v=fy-iy,w=fz-iz;u=u*u*(3-2*u);v=v*v*(3-2*v);w=w*w*(3-2*w);float acc=0;for(int k=0;k<8;k++){float h=h01(hash3((ix+(k&1))%per,(iy+(k>>1&1))%per,(iz+(k>>2))%per,77+o));acc+=h*((k&1)?u:1-u)*((k&2)?v:1-v)*((k&4)?w:1-w);}r+=a*acc;nn+=a;a*=.5f;}uint8_t q=(uint8_t)(clampf((r/nn-.5f)*1.7f+.5f,0,1)*255);noise[(z*64+y)*68+x]=q;if(x<4)noise[(z*64+y)*68+64+x]=q;}
  printf("scene: %zu meshes, %zu unique tris (GI proxies %zu, flattened %zu), %zu instances (%d moving), %zu lights, %zu mats, build %.2fs\n",nm,tris,lt,mt,n,dynN,s.lights.size(),s.mats.size(),since(t0));fflush(stdout);}
void SceneRT::setInst(size_t i){auto&I=S->inst[i];rtcSetGeometryTransform(g[i],0,RTC_FORMAT_FLOAT3X4_COLUMN_MAJOR,&cur[i]);unsigned mk=curVis[i]?((I.camVisible?1:0)|2|(I.shadow?4:0)):0;rtcSetGeometryMask(g[i],mk);rtcCommitGeometry(g[i]);if(gl[i]){rtcSetGeometryTransform(gl[i],0,RTC_FORMAT_FLOAT3X4_COLUMN_MAJOR,&cur[i]);rtcSetGeometryMask(gl[i],mk);rtcCommitGeometry(gl[i]);}}
void SceneRT::setFrame(FrameState&f,const Params&P){fs=&f;auto t0=clk::now();size_t n=cur.size();bool dirty=!L.size()&&!fog.nx,lateDyn=false;static bool first=true;if(first){dirty=true;first=false;}
  for(size_t i=0;i<n;i++){tint[i]=f.tint[i];if(!g[i])continue;if(!same(cur[i],f.xf[i])||curVis[i]!=f.vis[i]){cur[i]=f.xf[i];inv[i]=inverse(cur[i]);curVis[i]=f.vis[i];setInst(i);dirty=true;if(!isDyn[i])lateDyn=true;
      if(gd[i]){rtcSetGeometryTransform(gd[i],0,RTC_FORMAT_FLOAT3X4_COLUMN_MAJOR,&cur[i]);rtcSetGeometryMask(gd[i],curVis[i]?4:0);rtcCommitGeometry(gd[i]);}}}
  if(lateDyn){static bool w=false;if(!w){w=true;printf("note: an instance not detected as moving did move; its fog shadow stays static\n");}}
  if(dirty){rtcCommitScene(top);rtcCommitScene(dyn);if(lod)rtcCommitScene(topL);}tTop=since(t0);t0=clk::now();
  sm.resize(std::max(sm.size(),f.lights.size()));L.clear();for(size_t i=0;i<f.lights.size();i++){auto&l=f.lights[i];if(!l.on||lum(l.power)<=0)continue;LightRT r;r.idx=i;r.type=l.type;r.pos=l.pos;r.dir=normalize(l.dir);r.radius=std::max(l.radius,1e-4f);r.power=l.power;r.lumP=lum(l.power);r.cosIn=l.cosIn;r.cosOut=std::min(l.cosOut,l.cosIn-1e-3f);r.volume=l.volume;r.sinA=std::sin(std::min(l.radius,1.5f));r.sm=nullptr;L.push_back(r);}
  if(L.size()>64){std::partial_sort(L.begin(),L.begin()+64,L.end(),[](const LightRT&a,const LightRT&b){return a.lumP>b.lumP;});L.resize(64);}
  ls.n=L.size();for(int i=0;i<64;i++){bool on=i<ls.n;const LightRT l=on?L[i]:LightRT{0,L_SPHERE,V3(0),V3(0,-1,0),.1f,V3(0),0,-2,-3,0,0,nullptr};bool sun=l.type==L_SUN;ls.x[i]=l.pos.x;ls.y[i]=l.pos.y;ls.z[i]=l.pos.z;ls.dx[i]=l.dir.x;ls.dy[i]=l.dir.y;ls.dz[i]=l.dir.z;ls.r[i]=l.radius;ls.r2[i]=l.radius*l.radius;ls.lp[i]=l.lumP;ls.cOut[i]=l.type==L_SPOT?l.cosOut:-3;ls.iCone[i]=l.type==L_SPOT?1/(l.cosIn-l.cosOut):1;ls.sun[i]=sun;ls.sA[i]=l.sinA;}
  maps(P);for(auto&l:L){auto&m=sm[l.idx];l.sm=m.valid?&m:nullptr;}tSM=since(t0);t0=clk::now();
  if(P.fog&&f.env.fog>0)fogVolume(P);else fog.on=false;tFog=since(t0);}
// ------------------------------------------------------------------ shadow maps
static inline V3 octDir(float u,float v){u=u*2-1;v=v*2-1;V3 d(u,v,1-std::fabs(u)-std::fabs(v));if(d.z<0){float x=d.x;d.x=(1-std::fabs(d.y))*(x>=0?1:-1);d.y=(1-std::fabs(x))*(d.y>=0?1:-1);}return normalize(d);}
bool ShadowMap::uvd(V3 P,float&u,float&v,float&dist)const{V3 d=P-pos;if(kind==1){u=dot(d,X)/ext*.5f+.5f;v=dot(d,Y)/ext*.5f+.5f;dist=dot(d,Z);}
  else if(kind==2){dist=length(d);float s=1/(std::fabs(d.x)+std::fabs(d.y)+std::fabs(d.z)+1e-9f);float a=d.x*s,b=d.y*s;if(d.z<0){float x=a;a=(1-std::fabs(b))*(x>=0?1:-1);b=(1-std::fabs(x))*(b>=0?1:-1);}u=a*.5f+.5f;v=b*.5f+.5f;}
  else{float z=dot(d,Z);if(z<1e-3f)return false;dist=length(d);u=dot(d,X)/(z*tanA)*.5f+.5f;v=dot(d,Y)/(z*tanA)*.5f+.5f;}
  return u>=0&&v>=0&&u<1&&v<1;}
float ShadowMap::vis(V3 P,float bias)const{float u,v,z;if(!uvd(P,u,v,z))return 1;z-=bias;float x=u*n-.5f,y=v*n-.5f;int ix=(int)std::floor(x),iy=(int)std::floor(y);float a=x-ix,b=y-iy;int x0=std::max(ix,0),x1=std::min(ix+1,n-1),y0=std::max(iy,0),y1=std::min(iy+1,n-1);
  const float*r0=&d[(size_t)y0*n],*r1=&d[(size_t)y1*n];return (r0[x0]>z)*(1-a)*(1-b)+(r0[x1]>z)*a*(1-b)+(r1[x0]>z)*(1-a)*b+(r1[x1]>z)*a*b;}
float ShadowMap::visNearest(V3 P,float bias)const{float u,v,z;if(!uvd(P,u,v,z))return 1;return d[(size_t)(int)(v*n)*n+(int)(u*n)]>z-bias?1.f:0.f;}
static void castMap(RTCScene sc,const ShadowMap&m,std::vector<float>&out,float tn){int n=m.n;out.resize((size_t)n*n);
  #pragma omp parallel for schedule(dynamic,2)
  for(int by=0;by<n;by+=4)for(int bx=0;bx<n;bx+=4){alignas(64) RTCRay16 r;alignas(64) int v[16];alignas(64) RTCRayHit16 h;for(int k=0;k<16;k++){int x=bx+(k&3),y=by+(k>>2);float u=(x+.5f)/n,w=(y+.5f)/n;V3 O=m.pos,D;if(m.kind==1){O=O+m.X*((u*2-1)*m.ext)+m.Y*((w*2-1)*m.ext);D=m.Z;}else if(m.kind==2)D=octDir(u,w);else D=normalize(m.Z+m.X*((u*2-1)*m.tanA)+m.Y*((w*2-1)*m.tanA));
      v[k]=(x<n&&y<n)?-1:0;h.ray.org_x[k]=O.x;h.ray.org_y[k]=O.y;h.ray.org_z[k]=O.z;h.ray.dir_x[k]=D.x;h.ray.dir_y[k]=D.y;h.ray.dir_z[k]=D.z;h.ray.tnear[k]=tn;h.ray.tfar[k]=1e6f;h.ray.time[k]=0;h.ray.mask[k]=4;h.ray.id[k]=0;h.ray.flags[k]=0;h.hit.geomID[k]=NONE;h.hit.instID[0][k]=NONE;}
    RTCIntersectArguments a;rtcInitIntersectArguments(&a);a.flags=RTC_RAY_QUERY_FLAG_COHERENT;rtcIntersect16(v,sc,&h,&a);for(int k=0;k<16;k++){int x=bx+(k&3),y=by+(k>>2);if(x<n&&y<n)out[(size_t)y*n+x]=h.ray.tfar[k];}}}
void SceneRT::maps(const Params&P){bool big=P.H>=1000;for(auto&l:L){auto&src=fs->lights[l.idx];auto&m=sm[l.idx];if(!src.shadowMap||!P.fog){m.valid=false;continue;}
    ShadowMap k;if(l.type==L_SUN){k.kind=1;k.n=big?2048:1024;k.Z=l.dir;V3 u=std::fabs(k.Z.y)>.99f?V3(1,0,0):V3(0,1,0);k.X=normalize(cross(u,k.Z));k.Y=cross(k.Z,k.X);k.ext=smR;k.pos=smC-k.Z*(smR+60);}
    else if(l.type==L_SPOT&&l.cosOut>.35f){k.kind=3;k.n=big?1024:512;k.Z=l.dir;V3 u=std::fabs(k.Z.y)>.99f?V3(1,0,0):V3(0,1,0);k.X=normalize(cross(u,k.Z));k.Y=cross(k.Z,k.X);k.tanA=std::sqrt(1-l.cosOut*l.cosOut)/l.cosOut*1.05f;k.pos=l.pos;}
    else{k.kind=2;k.n=big?512:320;k.pos=l.pos;}
    bool re=!m.valid||m.stat.empty()||k.kind!=m.kind||k.n!=m.n||length(k.pos-m.pos)>1e-4f||length(k.Z-m.Z)>1e-5f||std::fabs(k.tanA-m.tanA)>1e-4f;float tn=l.type==L_SUN?0:.02f;
    if(re){std::vector<float> a,b;a.swap(m.stat);b.swap(m.d);m=std::move(k);m.stat.swap(a);m.d.swap(b);castMap(stat,m,m.stat,tn);m.d=m.stat;m.valid=true;}
    if(dynN){static thread_local std::vector<float> dd;castMap(dyn,m,dd,tn);m.d.resize(dd.size());for(size_t i=0;i<dd.size();i++)m.d[i]=std::min(dd[i],m.stat[i]);}}}
// ------------------------------------------------------------------ froxel fog
static inline float hg(float c,float g){float k=1+g*g-2*g*c;return (1-g*g)/(4*PI*k*std::sqrt(k));}
typedef __m512 F16; typedef __m512i I16;
static inline F16 S1(float x){return _mm512_set1_ps(x);}
static inline F16 fma(F16 a,F16 b,F16 c){return _mm512_fmadd_ps(a,b,c);}
static inline F16 vabs(F16 x){return _mm512_abs_ps(x);}
static inline F16 vfrac(F16 x){return _mm512_sub_ps(x,_mm512_floor_ps(x));}
static inline F16 vrsqrt(F16 x){F16 r=_mm512_rsqrt14_ps(x);return r*fma(S1(-.5f)*x*r,r,S1(1.5f));}
static inline F16 vatan(F16 x){F16 a=vabs(x);__mmask16 big=_mm512_cmp_ps_mask(a,S1(1),_CMP_GT_OQ);F16 z=_mm512_mask_div_ps(a,big,S1(1),a);F16 s=z*z;F16 p=S1(-.0040540580f);p=fma(p,s,S1(.0218612288f));p=fma(p,s,S1(-.0559098861f));p=fma(p,s,S1(.0964200441f));p=fma(p,s,S1(-.1390853351f));p=fma(p,s,S1(.1994653599f));p=fma(p,s,S1(-.3332985605f));p=fma(p,s,S1(.9999993329f));p=p*z;p=_mm512_mask_sub_ps(p,big,S1(PI/2),p);return _mm512_mask_sub_ps(p,_mm512_cmp_ps_mask(x,S1(0),_CMP_LT_OQ),S1(0),p);}
static inline F16 vexp(F16 x){x=_mm512_max_ps(x,S1(-80));F16 t=x*S1(1.44269504f);F16 f=_mm512_floor_ps(t);t=t-f;F16 p=S1(.0018943794f);p=fma(p,t,S1(.0089410f));p=fma(p,t,S1(.0558716f));p=fma(p,t,S1(.2401397f));p=fma(p,t,S1(.6931545f));p=fma(p,t,S1(.9999999f));return _mm512_scalef_ps(p,f);}
// 16 bilinear PCF lookups
static inline F16 smVis16(const ShadowMap&m,F16 px,F16 py,F16 pz,float bias){F16 dx=px-S1(m.pos.x),dy=py-S1(m.pos.y),dz=pz-S1(m.pos.z);F16 u,v,dist;__mmask16 ok=0xffff;
  if(m.kind==1){float e=.5f/m.ext;u=(dx*S1(m.X.x)+dy*S1(m.X.y)+dz*S1(m.X.z))*S1(e)+S1(.5f);v=(dx*S1(m.Y.x)+dy*S1(m.Y.y)+dz*S1(m.Y.z))*S1(e)+S1(.5f);dist=dx*S1(m.Z.x)+dy*S1(m.Z.y)+dz*S1(m.Z.z);}
  else if(m.kind==2){F16 d2=dx*dx+dy*dy+dz*dz+S1(1e-12f);dist=d2*vrsqrt(d2);F16 ax=vabs(dx),ay=vabs(dy);F16 s=S1(1)/(ax+ay+vabs(dz)+S1(1e-9f));F16 a=dx*s,b=dy*s;__mmask16 neg=_mm512_cmp_ps_mask(dz,S1(0),_CMP_LT_OQ);__mmask16 xn=_mm512_cmp_ps_mask(dx,S1(0),_CMP_LT_OQ),yn=_mm512_cmp_ps_mask(dy,S1(0),_CMP_LT_OQ);F16 fa=S1(1)-ay*s,fb=S1(1)-ax*s;fa=_mm512_mask_sub_ps(fa,xn,S1(0),fa);fb=_mm512_mask_sub_ps(fb,yn,S1(0),fb);a=_mm512_mask_mov_ps(a,neg,fa);b=_mm512_mask_mov_ps(b,neg,fb);u=a*S1(.5f)+S1(.5f);v=b*S1(.5f)+S1(.5f);}
  else{F16 z=dx*S1(m.Z.x)+dy*S1(m.Z.y)+dz*S1(m.Z.z);ok=_mm512_cmp_ps_mask(z,S1(1e-3f),_CMP_GT_OQ);z=_mm512_max_ps(z,S1(1e-3f));F16 iz=S1(.5f/m.tanA)/z;F16 d2=dx*dx+dy*dy+dz*dz+S1(1e-12f);dist=d2*vrsqrt(d2);u=(dx*S1(m.X.x)+dy*S1(m.X.y)+dz*S1(m.X.z))*iz+S1(.5f);v=(dx*S1(m.Y.x)+dy*S1(m.Y.y)+dz*S1(m.Y.z))*iz+S1(.5f);}
  ok&=_mm512_cmp_ps_mask(u,S1(0),_CMP_GE_OQ)&_mm512_cmp_ps_mask(v,S1(0),_CMP_GE_OQ)&_mm512_cmp_ps_mask(u,S1(1),_CMP_LT_OQ)&_mm512_cmp_ps_mask(v,S1(1),_CMP_LT_OQ);
  int n=m.n;F16 x=_mm512_min_ps(_mm512_max_ps(u*S1(n)-S1(.5f),S1(0)),S1(n-1.01f)),y=_mm512_min_ps(_mm512_max_ps(v*S1(n)-S1(.5f),S1(0)),S1(n-1.01f));I16 ix=_mm512_cvttps_epi32(x),iy=_mm512_cvttps_epi32(y);F16 a=x-_mm512_cvtepi32_ps(ix),b=y-_mm512_cvtepi32_ps(iy);dist=dist-S1(bias);I16 i0=_mm512_add_epi32(_mm512_mullo_epi32(iy,_mm512_set1_epi32(n)),ix);const float*D=m.d.data();
  auto G=[&](int o){F16 s=_mm512_mask_i32gather_ps(S1(1e9f),ok,_mm512_add_epi32(i0,_mm512_set1_epi32(o)),D,4);return _mm512_maskz_mov_ps(_mm512_cmp_ps_mask(s,dist,_CMP_GT_OQ),S1(1));};
  F16 s0=G(0),s1=G(1),s2=G(n),s3=G(n+1);s0=fma(s1-s0,a,s0);s2=fma(s3-s2,a,s2);return fma(s2-s0,b,s0);}
void SceneRT::fogVolume(const Params&P){const Env&e=fs->env;const Cam&c=fs->cam;Fog&F=fog;F.on=true;int div=P.H>=1500?6:P.H>=900?4:3;F.nx=std::max(16,(P.W+div-1)/div);F.ny=std::max(28,(P.H+div-1)/div);F.nz=80;F.ln=std::log(F.zf/F.zn);
  F.S.alloc((size_t)F.nx*F.ny*(F.nz+1)*4);const int nx=F.nx,ny=F.ny,nz=F.nz;alignas(64) float zb[96+16],z1[96],zd[96],nf[96];for(int k=0;k<112;k++)zb[k]=F.zn*std::exp(F.ln*k/nz);zb[0]=0;for(int k=0;k<96;k++){z1[k]=zb[k+1];zd[k]=z1[k]-zb[k];nf[k]=std::exp(-zd[k]*.6f)*e.fogNoise*2.2f;}
  V3 wind=e.wind*fs->t;const int M=P.fogM;const float bias=.06f;
  struct FL{const LightRT*l;float range;};std::vector<FL> fl;for(auto&l:L)if(l.volume>0){float r=1e9f;if(l.type!=L_SUN)r=std::sqrt(std::max(0.f,l.lumP*l.volume*e.fog*fs->post.exposure/1.2e-4f));if(r>.05f)fl.push_back({&l,r});}
  #pragma omp parallel for schedule(dynamic,2)
  for(int y=0;y<ny;y++){alignas(64) float sg[80],cr[80],cg[80],cb[80];const int NB=nz/16;for(int x=0;x<nx;x++){float px=(x+.5f)/nx*P.W,py=(y+.5f)/ny*P.H;V3 d=c.dir(px,py);float dl=length(d);V3 w=d/dl;
      // density
      for(int B=0;B<NB;B++){F16 z0=_mm512_load_ps(zb+B*16),zm=fma(_mm512_load_ps(zd+B*16),S1(.5f),z0);F16 X=fma(zm,S1(d.x),S1(c.o.x)),Y=fma(zm,S1(d.y),S1(c.o.y)),Z=fma(zm,S1(d.z),S1(c.o.z));F16 h=_mm512_max_ps(Y-S1(e.fogBase),S1(0));F16 dens=vexp(h*S1(-1/std::max(.05f,e.fogHeight)))*S1(e.fog);
        if(e.fogNoise>0){F16 qx=(X-S1(wind.x))*S1(5),qy=(Y-S1(wind.y))*S1(8),qz=(Z-S1(wind.z))*S1(5);I16 ix=_mm512_cvtps_epi32(_mm512_floor_ps(qx)),iy=_mm512_cvtps_epi32(_mm512_floor_ps(qy)),iz=_mm512_cvtps_epi32(_mm512_floor_ps(qz));F16 u=vfrac(qx),v=vfrac(qy),s=vfrac(qz);I16 m63=_mm512_set1_epi32(63),one=_mm512_set1_epi32(1),row=_mm512_set1_epi32(68),pl=_mm512_set1_epi32(68*64);I16 jx=_mm512_and_si512(ix,m63);
          auto R2=[&](I16 b,I16 g){I16 a=_mm512_add_epi32(_mm512_add_epi32(jx,_mm512_mullo_epi32(_mm512_and_si512(b,m63),row)),_mm512_mullo_epi32(_mm512_and_si512(g,m63),pl));I16 r=_mm512_i32gather_epi32(a,noise.p,1);I16 ff=_mm512_set1_epi32(255);F16 p=_mm512_cvtepi32_ps(_mm512_and_si512(r,ff)),q=_mm512_cvtepi32_ps(_mm512_and_si512(_mm512_srli_epi32(r,8),ff));return fma(q-p,u,p);};
          I16 iy1=_mm512_add_epi32(iy,one),iz1=_mm512_add_epi32(iz,one);F16 a0=R2(iy,iz),a1=R2(iy1,iz),b0=R2(iy,iz1),b1=R2(iy1,iz1);a0=fma(a1-a0,v,a0);b0=fma(b1-b0,v,b0);a0=fma(b0-a0,s,a0)*S1(1/255.f);dens=dens*_mm512_max_ps(S1(.03f),fma(_mm512_load_ps(nf+B*16),a0-S1(.5f),S1(1)));}
        _mm512_store_ps(sg+B*16,dens);_mm512_store_ps(cr+B*16,S1(e.fogAmbient.x));_mm512_store_ps(cg+B*16,S1(e.fogAmbient.y));_mm512_store_ps(cb+B*16,S1(e.fogAmbient.z));}
      float ig=std::fmod(52.9829189f*std::fmod(.06711056f*x+.00583715f*y,1.f),1.f);
      for(auto&q:fl){const LightRT&l=*q.l;V3 op=l.pos-c.o;float b=dot(op,w);float h2=std::max(0.f,dot(op,op)-b*b);float R2=q.range*q.range;int B0=0,B1=NB;if(l.type!=L_SUN){if(h2>=R2)continue;float hw=std::sqrt(R2-h2);float zlo=(b-hw)/dl,zhi=(b+hw)/dl;if(zhi<=0)continue;while(B0<NB&&z1[B0*16+15]<zlo)B0++;while(B1>B0&&zb[(B1-1)*16]>zhi)B1--;}
        float ph=l.type==L_SUN?hg(-dot(l.dir,w),e.fogAniso)*l.volume:0;float minh=std::max(l.radius,.6f*c.th*2/ny*std::max(b,.1f));float hh=std::max(std::sqrt(h2),minh);float g=e.fogAniso;
        for(int B=B0;B<B1;B++){F16 z0=_mm512_load_ps(zb+B*16),dz=_mm512_load_ps(zd+B*16);F16 W;
          if(l.type==L_SUN)W=S1(ph);else{F16 t0=fma(z0,S1(dl),S1(-b)),t1=fma(z0+dz,S1(dl),S1(-b));F16 ih=S1(1/hh);F16 I=(vatan(t1*ih)-vatan(t0*ih))*ih/(t1-t0);F16 tm=(t0+t1)*S1(.5f);F16 r2=tm*tm+S1(h2);F16 ct=S1(0)-tm*vrsqrt(r2+S1(minh*minh*.25f));F16 kk=S1(1+g*g)-S1(2*g)*ct;F16 ir=vrsqrt(kk);F16 pf=S1((1-g*g)/(4*PI))*ir*ir*ir;F16 ed=_mm512_min_ps(_mm512_max_ps((S1(1)-r2*S1(1/R2))*S1(1.6f),S1(0)),S1(1));W=I*pf*ed*S1(l.volume)*vexp(vabs(tm)*S1(-e.fog));}
          F16 vis=S1(0);F16 kv=_mm512_add_ps(S1(B*16),_mm512_setr_ps(0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15));if(l.sm||l.type==L_SPOT){for(int m=0;m<M;m++){F16 j=(vfrac(kv*S1(.7548776662f)+S1(ig+l.idx*.31f))+S1(m))*S1(1.f/M);F16 jx=vfrac(S1((m+.5f)/M)+kv*S1(.381966f))-S1(.5f),jy=vfrac(S1((m*2+.5f)/M+.25f/M*(m*2>=M))+kv*S1(.2360680f))-S1(.5f);
              F16 zz=fma(dz,j,z0);float sx=2*c.th*c.asp/nx,sy=-2*c.th/ny;F16 ax=jx*S1(sx),ay=jy*S1(sy);F16 X=fma(zz,S1(d.x)+ax*S1(c.rt.x)+ay*S1(c.up.x),S1(c.o.x)),Y=fma(zz,S1(d.y)+ax*S1(c.rt.y)+ay*S1(c.up.y),S1(c.o.y)),Z=fma(zz,S1(d.z)+ax*S1(c.rt.z)+ay*S1(c.up.z),S1(c.o.z));
              F16 v=l.sm?smVis16(*l.sm,X,Y,Z,bias):S1(1);if(l.type==L_SPOT){F16 dx=X-S1(l.pos.x),dy=Y-S1(l.pos.y),dz2=Z-S1(l.pos.z);F16 ct=(dx*S1(l.dir.x)+dy*S1(l.dir.y)+dz2*S1(l.dir.z))*vrsqrt(dx*dx+dy*dy+dz2*dz2+S1(1e-9f));F16 s=_mm512_min_ps(_mm512_max_ps((ct-S1(l.cosOut))*S1(1/(l.cosIn-l.cosOut)),S1(0)),S1(1));v=v*s*s*(S1(3)-S1(2)*s);}vis=vis+v;}vis=vis*S1(1.f/M);}else vis=S1(1);
          W=W*vis;_mm512_store_ps(cr+B*16,fma(W,S1(l.power.x),_mm512_load_ps(cr+B*16)));_mm512_store_ps(cg+B*16,fma(W,S1(l.power.y),_mm512_load_ps(cg+B*16)));_mm512_store_ps(cb+B*16,fma(W,S1(l.power.z),_mm512_load_ps(cb+B*16)));}}
      V3 S(0);float T=1;alignas(64) float ab[80];for(int B=0;B<NB;B++)_mm512_store_ps(ab+B*16,vexp(_mm512_load_ps(sg+B*16)*_mm512_load_ps(zd+B*16)*S1(-dl)));
      for(int k=0;k<=nz;k++){float*o=&F.S[((size_t)k*ny+y)*nx*4+x*4];o[0]=S.x;o[1]=S.y;o[2]=S.z;o[3]=T;if(k==nz)break;S+=V3(cr[k],cg[k],cb[k])*e.fogAlbedo*(T*(1-ab[k]));T*=ab[k];}}}}
void Fog::lookup(float u,float v,float z,V3&s,float&t)const{if(!on){s=V3(0);t=1;return;}float k=z<=zn?0.f:std::log(z/zn)/ln*nz;if(z<zn*std::exp(ln/nz)){float z1=zn*std::exp(ln/nz);k=z/z1;}k=clampf(k,0,nz-.0001f);int kz=(int)k;float fz=k-kz;
  float x=u*nx-.5f,y=v*ny-.5f;int ix=(int)std::floor(x+.5f),iy=(int)std::floor(y+.5f);float a=x-ix,b=y-iy;float wx[3]={.5f*(.5f-a)*(.5f-a),.75f-a*a,.5f*(.5f+a)*(.5f+a)},wy[3]={.5f*(.5f-b)*(.5f-b),.75f-b*b,.5f*(.5f+b)*(.5f+b)};
  __m128 r=_mm_setzero_ps();for(int j=0;j<3;j++){int yy=std::clamp(iy+j-1,0,ny-1);for(int i=0;i<3;i++){int xx=std::clamp(ix+i-1,0,nx-1);const float*p=&S[((size_t)kz*ny+yy)*nx*4+xx*4];const float*q=p+(size_t)ny*nx*4;__m128 A=_mm_load_ps(p),B=_mm_load_ps(q);A=_mm_fmadd_ps(_mm_sub_ps(B,A),_mm_set1_ps(fz),A);r=_mm_fmadd_ps(A,_mm_set1_ps(wx[i]*wy[j]),r);}}
  alignas(16) float o[4];_mm_store_ps(o,r);s=V3(o[0],o[1],o[2]);t=o[3];}
// ------------------------------------------------------------------ sky
V3 skyRadiance(const Env&e,V3 D,float t,float pix,bool disc){float k=std::pow(clampf(1-D.y,0,1),3.f);V3 s=lerp(e.zenith,e.horizon,k);V3 M=normalize(e.moonDir);float cm=dot(D,M),ang=std::acos(clampf(cm,-1,1));float ml=lum(e.moonCol);
  if(ml>0){float r=ang/std::max(1e-4f,e.moonSize);if(disc){float edge=1-smooth(1-1.5f*pix/e.moonSize,1+1.5f*pix/e.moonSize,r);if(edge>0){V3 u=normalize(cross(V3(0,1,0),M)),v=cross(M,u);float x=dot(D,u)/e.moonSize,y=dot(D,v)/e.moonSize;float q=8;float cx=(std::floor(x*q)+.5f)/q,cy=(std::floor(y*q)+.5f)/q; // pixel-art maria, softly blended with fine relief
        float a=fbm3(V3(cx*1.6f+3.1f,cy*1.6f,2.3f),3,11),b=fbm3(V3(x*5,y*5,7.7f),3,12);float m=1-.55f*smooth(.45f,.68f,a)-.18f*(b-.3f);float limb=std::sqrt(std::max(0.f,1-r*r*.75f));s=lerp(s,e.moonCol*(m*(.65f+.35f*limb)),edge);}}
    float gl=std::exp(-r*.9f)*.05f+std::exp(-r*.22f)*.0075f;if(disc)gl*=smooth(.8f,1.15f,r);s+=e.moonCol*gl;}
  if(disc&&e.stars>0&&D.y>-.05f){ // cube-mapped jittered cells, gaussian profile never thinner than a pixel => no twinkle aliasing
    V3 a(std::fabs(D.x),std::fabs(D.y),std::fabs(D.z));int f=a.y>=a.x&&a.y>=a.z?1:(a.x>a.z?0:2);float m=a[f];float u=D[(f+1)%3]/m,v=D[(f+2)%3]/m;int face=f*2+(D[f]>0);const float G=46;float gu=(u+1)*G,gv=(v+1)*G;int iu=(int)std::floor(gu),iv=(int)std::floor(gv);float sig=std::max(pix*.75f,.0006f);
    for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){uint32_t h=hash3(iu+i,iv+j,face,991);if((h&255)>70)continue;float su=(iu+i+h01(hashu(h)))/G-1,sv=(iv+j+h01(hashu(h+1)))/G-1;float du=(u-su)*m,dv=(v-sv)*m;float d2=du*du+dv*dv;if(d2>sig*sig*16)continue;float mag=std::pow(h01(hashu(h+2)),6.f);float amp=.02f+mag*.9f;amp*=1+.25f*std::sin(t*(2+4*h01(hashu(h+3)))+h);float warm=h01(hashu(h+4));V3 c=lerp(V3(.7f,.82f,1),V3(1,.86f,.7f),warm*warm);s+=c*(e.stars*amp*std::exp(-d2/(2*sig*sig))*std::min(1.f,.0012f*.0012f/(sig*sig)*1.5f)*smooth(-.05f,.15f,D.y)*(ang<e.moonSize*1.1f&&ml>0?0.f:1.f));}}
  return s;}
}
