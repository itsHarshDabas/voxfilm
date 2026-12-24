// Voxel mesher (every texel = raised, bevelled, slightly tilted chip, 18 tris, watertight) and the procedural materials.
#include "env_kit.h"
#include <set>
namespace vf::envk {
static const int D6[6][3]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
struct MParam{float groove,tilt;};
static MParam MP(uint8_t m){switch(m){case M_STONE:return{.13f,.10f};case M_ROCK:return{.12f,.16f};case M_WOODX:case M_WOODY:case M_WOODZ:return{.07f,.05f};case M_BARK:return{.12f,.14f};
  case M_LEAF:return{.16f,.30f};case M_DIRT:return{.16f,.22f};case M_IRON:return{.035f,.03f};case M_TIN:return{.03f,.02f};case M_CLOTH:return{.10f,.08f};case M_PANE:case M_GLOWPANE:case M_LGLASS:return{.0f,.012f};
  case M_WAX:return{.03f,.04f};case M_FRUIT:return{.05f,.04f};case M_PLASTER:return{.06f,.05f};case M_FLAME:return{.02f,.02f};default:return{.08f,.05f};}}
Mesh voxMesh(const Grid&g,const int*mat,MO o){
  Mesh M; size_t nf=0; for(int z=0;z<g.nz;z++)for(int y=0;y<g.ny;y++)for(int x=0;x<g.nx;x++)if(g.solid(x,y,z))for(auto&d:D6)if(!g.solid(x+d[0],y+d[1],z+d[2]))nf++;
  M.P.reserve(nf*16);M.N.reserve(nf*16);M.C.reserve(nf*16);M.K.reserve(nf*16);M.I.reserve(nf*54);M.M.reserve(nf*18);
  const float off[4]={0,o.b,1-o.b,1};
  for(int z=0;z<g.nz;z++)for(int y=0;y<g.ny;y++)for(int x=0;x<g.nx;x++){const Vx*q=g.get(x,y,z);if(!q)continue;
   for(int d=0;d<6;d++){const int*n=D6[d];if(g.solid(x+n[0],y+n[1],z+n[2]))continue;
    int ax=d/2,au=(ax+1)%3,av=(ax+2)%3,sg=(d&1)?-1:1; MParam mp=MP(q->m); float groove=mp.groove*o.grooveMul,tilt=mp.tilt*o.tiltMul;
    uint32_t hs=hash3(x,y,z,o.seed*31+d);float tu=(h01(hs)-.5f)*2*tilt,tv=(h01(hashu(hs+1))-.5f)*2*tilt;
    {auto hn=[&](int a,int e)->float{int p[3]={x,y,z};p[a]+=e;const Vx*nb=g.get(p[0],p[1],p[2]);if(!nb||!q->g||nb->g!=q->g)return q->h;p[ax]+=sg;return g.solid(p[0],p[1],p[2])?q->h:nb->h;};if(q->g){tu=tu*.35f+(hn(au,1)-hn(au,-1))*.5f;tv=tv*.35f+(hn(av,1)-hn(av,-1))*.5f;}}
    V3 nn(0);nn[ax]=sg; uint32_t base=M.P.size(); int c0[3]={x,y,z};
    float sl[4];bool conv[4],conc[4]; // slopes to sides -u,+u,-v,+v
    for(int s=0;s<4;s++){int a=s<2?au:av,e=(s&1)?1:-1;int p[3]={x,y,z};p[a]+=e;const Vx*nb=g.get(p[0],p[1],p[2]);p[ax]+=sg;bool ab=g.solid(p[0],p[1],p[2]);
      conv[s]=!ab&&!nb;conc[s]=ab;bool same=nb&&q->g&&nb->g==q->g;float eh=!nb?0:same?(q->h+nb->h)*.5f-groove*o.inGrp:std::min(q->h,nb->h)-groove;sl[s]=ab?-.15f:(nb?std::min(1.6f,(q->h+(s<2?tu:tv)*((s&1)?1:-1)*(.5f-o.b)-eh)/o.b*(same?.9f:.8f)):1.f);}
    for(int j=0;j<4;j++)for(int i=0;i<4;i++){
      V3 pos;pos[ax]=c0[ax]+(sg>0?1.f:0.f);pos[au]=c0[au]+off[i];pos[av]=c0[av]+off[j]; V3 disp(0); bool in=(i==1||i==2)&&(j==1||j==2); float k=q->k; V3 N=nn;
      if(in){float hh=q->h+tu*(i==1?-1:1)*(.5f-o.b)+tv*(j==1?-1:1)*(.5f-o.b);disp=nn*hh;N[au]=-tu;N[av]=-tv;}
      else{
        int u0=i==0?-1:0,u1=i==3?1:0,v0=j==0?-1:0,v1=j==3?1:0; float mn[6],av6[6]={0},ct[6]={0};int gr=-1;bool sameG=true;for(float&f:mn)f=1e9f;int sol=0,tot=0;
        for(int w=0;w<2;w++)for(int b=v0;b<=v1;b++)for(int a=u0;a<=u1;a++){int p[3];p[ax]=c0[ax]+w*sg;p[au]=c0[au]+a;p[av]=c0[av]+b;const Vx*r=g.get(p[0],p[1],p[2]);tot++;if(!r)continue;sol++;
          for(int e=0;e<6;e++){int ea=e/2,es=(e&1)?-1:1;int t[3]={p[0],p[1],p[2]};t[ea]+=es; // neighbour must also touch this lattice point
            if(ea==ax){if((w==0)!=(es==sg))continue;}else if(ea==au){if(a+es<u0||a+es>u1)continue;}else{if(b+es<v0||b+es>v1)continue;}
            if(!g.solid(t[0],t[1],t[2])){mn[e]=std::min(mn[e],r->h);av6[e]+=r->h;ct[e]+=1;if(gr<0)gr=r->g;else sameG&=gr==r->g;}}}
        int nd=0;for(float f:mn)nd+=f<1e8f;sameG&=gr>0;if(sameG)for(int e=0;e<6;e++)if(ct[e]>0)mn[e]=av6[e]/ct[e];float c=nd<=1?groove*(sameG?o.inGrp:1.f):(sol*2<tot?o.bevel:0.f);
        for(int e=0;e<6;e++)if(mn[e]<1e8f){V3 dv(D6[e][0],D6[e][1],D6[e][2]);disp+=dv*(mn[e]-c);}
        float ku=0,kv=0;bool cv=false,cc=false;if(i==0){ku=-sl[0];cv|=conv[0];cc|=conc[0];}if(i==3){ku=sl[1];cv|=conv[1];cc|=conc[1];}if(j==0){kv=-sl[2];cv|=conv[2];cc|=conc[2];}if(j==3){kv=sl[3];cv|=conv[3];cc|=conc[3];}
        N[au]=ku;N[av]=kv; k*=cc?.45f:1.f; if(!cc)k=cv?k+.35f:k*(1-std::min(.6f,groove*4.2f*(sameG?o.inGrp:1.f)));
      }
      M.P.push_back(g.org+(pos+disp)*g.s);M.N.push_back(normalize(N));M.C.push_back(q->c);M.K.push_back(k);}
    for(int j=0;j<3;j++)for(int i=0;i<3;i++){uint32_t a=base+j*4+i,b=a+1,c=a+5,e=a+4;bool flip=(i+j)&1;uint32_t t[6]={a,b,c,a,c,e};if(flip){uint32_t t2[6]={a,b,e,b,c,e};std::copy(t2,t2+6,t);}
      if(sg<0){std::swap(t[1],t[2]);std::swap(t[4],t[5]);}for(uint32_t w:t)M.I.push_back(w);M.M.push_back(mat[q->m]);M.M.push_back(mat[q->m]);}
   }}
  return M;}
void append(Mesh&a,const Mesh&b,const Xf&x){uint32_t o=a.P.size();Xf iv=inverse(x);for(auto&p:b.P)a.P.push_back(x.p(p));for(auto&n:b.N)a.N.push_back(normalize(V3(dot(iv.X,n),dot(iv.Y,n),dot(iv.Z,n))));
  for(auto i:b.I)a.I.push_back(i+o);a.M.insert(a.M.end(),b.M.begin(),b.M.end());a.C.insert(a.C.end(),b.C.begin(),b.C.end());a.K.insert(a.K.end(),b.K.begin(),b.K.end());}
std::map<std::string,GenDef>& library(){static std::map<std::string,GenDef> l;return l;}
V3 instTint(uint32_t s,float v){float a=1+(Hs(s*7+1)-.5f)*2*v,w=(Hs(s*7+2)-.5f)*v*.5f;return V3(a*(1+w),a,a*(1-w));}

// ---------------------------------------------------------------- materials
static inline float fade(float fp,float freq){return 1-smooth(.2f,.7f,fp*freq);}      // 1 = detail fully resolved
static V3 bump(V3 N,V3 P,float freq,float amp,uint32_t s){V3 q=P*freq;float e=.35f,c=noise3(q,s);V3 g(noise3(q+V3(e,0,0),s)-c,noise3(q+V3(0,e,0),s)-c,noise3(q+V3(0,0,e),s)-c);g=g*(amp/e);return normalize(N-(g-N*dot(g,N)));}
static void cavity(V3&c,float k,float lo,float wear,V3 wearCol,float n){c=c*lerp(lo,1.f,clampf(k,0,1));if(k>1)c=lerp(c,wearCol,clampf((k-1)*2.6f,0,1)*wear*smooth(.25f,.7f,n));}
static void matStone(const Material&M,const ShadeIn&in,Surf&s){ // stone, rock, dirt, plaster: p0 wetness, p1 micro bump, p2 dust, p3 wear
  float fp=in.footprint,f1=fade(fp,30),f2=fade(fp,110),f3=fade(fp,340);V3 o=V3(in.seed&63,(in.seed>>6)&63,0);
  float n1=noise3(in.P*27+o,M.seed),n2=f2>0?lerp(.5f,noise3(in.P*105+o,M.seed+1),f2):.5f;V3 c=in.col*in.tint;
  c=c*(.50f+.54f*lerp(.5f,n1,f1)+.46f*n2);float pit=0;if(f3>0){float n3=noise3(in.P*330+o,M.seed+2);c=c*(1+(n3-.5f)*.5f*f3);pit=smooth(.70f,.86f,noise3(in.P*V3(74)+o,M.seed+3))*f2;c=c*(1-.55f*pit);}cavity(c,in.cav,.34f,M.p3,c*1.55f+V3(.012f),n1);
  float w=0;if(M.p0>0){float a=noise3(in.wP*V3(.55f,.2f,.55f)+V3(3,1,7),77),b=noise3(in.wP*V3(2.3f,.8f,2.3f),78);w=M.p0*smooth(.34f,.62f,a*.72f+b*.28f)*lerp(1.f,.35f,smooth(.1f,1.6f,in.wP.y));w*=lerp(1.f,.75f,clampf(in.cav,0,1));}
  if(M.p2>0&&in.wP.y<1.2f){float d=M.p2*(1-in.wP.y/1.2f)*smooth(.3f,.8f,noise3(in.wP*3.1f,5));c=lerp(c,V3(.055f,.045f,.03f),clampf(d,0,.7f));}
  s.albedo=c*lerp(1.f,.52f,w);s.rough=clampf(lerp(M.rough+(n2-.5f)*.25f,.20f+.16f*n1,w),.12f,1);s.f0=lerp(M.f0,.05f,w);s.coat=w*.6f;
  if(f1>0)s.N=bump(s.N,in.P+o,38,M.p1*f1*lerp(1.f,.62f,w),9);if(f2>0)s.N=bump(s.N,in.P+o,130,M.p1*.70f*f2*lerp(1.f,.42f,w),10);if(f3>0)s.N=bump(s.N,in.P+o,340,M.p1*.45f*f3*lerp(1.f,.3f,w),12);s.rough=clampf(s.rough+.25f*pit,.12f,1);}
static void matWood(const Material&M,const ShadeIn&in,Surf&s){ // p0 grain axis, p1 bump, p2 polish
  int ax=int(M.p0);float fp=in.footprint;V3 q=in.P+V3((in.seed&31)*1.7f);V3 f(1);f[ax]=.045f;float f1=fade(fp,60),f2=fade(fp,190);
  float w=noise3(q*3.f,4)*.35f;V3 g=q*f+V3(w*.05f);float n1=noise3(g*58,M.seed),n2=f2>0?lerp(.5f,noise3(g*185,M.seed+1),f2):.5f;V3 c=in.col*in.tint;
  float line=smooth(.62f,.80f,n1)*f1;c=c*(.74f+.34f*lerp(.5f,n1,f1)+.22f*n2)*(1-.38f*line);cavity(c,in.cav,.30f,.55f,c*1.7f+V3(.014f,.011f,.008f),noise3(q*21,3));
  s.albedo=c;s.rough=clampf(M.rough-.12f*n1+(n2-.5f)*.2f,.2f,1);s.f0=.04f;
  if(f1>0){V3 e;float eps=.004f;V3 gr;for(int a=0;a<3;a++){if(a==ax){gr[a]=0;continue;}V3 d(0);d[a]=eps;gr[a]=(noise3((g+d)*58,M.seed)-n1)/(eps*58);}s.N=normalize(s.N-(gr-s.N*dot(gr,s.N))*(M.p1*f1));}}
static void matLeaf(const Material&M,const ShadeIn&in,Surf&s){float n=noise3(in.P*31+V3(in.seed&31),2);V3 c=in.col*in.tint*(.65f+.7f*n);cavity(c,in.cav,.4f,.4f,c*1.5f,n);s.albedo=c;s.rough=M.rough-.15f*n;s.sss=.35f;s.f0=.04f;float f=fade(in.footprint,60);if(f>0)s.N=bump(s.N,in.P,52,.35f*f,3);}
static void matBlade(const Material&M,const ShadeIn&in,Surf&s){float n=noise3(in.wP*6,2);float k=clampf(in.cav,0,1);s.albedo=in.col*in.tint*lerp(.22f,1.35f,k)*(.7f+.6f*n);s.rough=.42f;s.sss=.45f;s.f0=.04f;}
static void matMetal(const Material&M,const ShadeIn&in,Surf&s){V3 q=in.P+V3(in.seed&31);float n=fbm3(q*17,2,3),m=noise3(q*70,4);float r=clampf(smooth(.42f,.68f,n+(1-clampf(in.cav,0,1))*.3f)*M.p0,0,1);
  V3 c=in.col*in.tint*(.8f+.4f*m);V3 rust=lerp(V3(.12f,.045f,.018f),V3(.05f,.022f,.012f),m);cavity(c,in.cav,.5f,.7f,c*1.6f,n);s.albedo=lerp(c,rust,r);s.metal=lerp(.95f,.0f,r);s.rough=clampf(lerp(M.rough+.22f*(m-.5f),.85f,r),.14f,1);s.f0=.05f;float f=fade(in.footprint,90);if(f>0)s.N=bump(s.N,q,80,M.p1*f,6);}
static void matPane(const Material&M,const ShadeIn&in,Surf&s){ // dark window glass, wavy and grimy; emit>0: dying light behind it
  float g=smooth(.45f,.75f,fbm3(in.P*V3(9,6,9)+V3(in.seed&31),2,3));s.albedo=lerp(V3(.004f,.006f,.009f),V3(.05f,.05f,.045f),g*.7f);s.rough=lerp(.06f,.5f,g);s.f0=.06f;s.coat=.8f*(1-g);s.N=bump(s.N,in.P+V3(in.seed&15),7,.05f,8);
  if(M.emit>0){float d=length(in.P-V3(0,-.25f,in.P.z));s.emit=M.a*in.tint*(M.emit*std::exp(-d*d*7.f)*(1-.6f*g)*in.col.x);}}
static void matLGlass(const Material&M,const ShadeIn&in,Surf&s){ // lantern glass: seen-through flame glow. flame centre = object origin
  float g=fbm3(in.P*V3(28,18,28)+V3(in.seed&31),2,4);float r=std::sqrt(in.P.x*in.P.x*.5f+in.P.z*in.P.z*.5f);(void)r;float h=in.P.y;float side=std::min(std::fabs(in.P.x),std::fabs(in.P.z));
  float core=std::exp(-(side*side*420.f+(h+.01f)*(h+.01f)*(h>0?90.f:260.f)));float halo=std::exp(-(side*side*60.f+h*h*30.f));s.albedo=V3(.10f,.07f,.04f)*(.4f+g);s.rough=.12f+.3f*g;s.f0=.05f;s.coat=.6f;
  V3 hot(1.f,.62f,.22f),warm(1.f,.33f,.07f);s.emit=(hot*(core*9.f)+warm*(halo*1.5f*(.45f+.8f*g)+.07f))*in.tint*M.emit;}
static void matFlame(const Material&M,const ShadeIn&in,Surf&s){s.albedo=V3(0);s.emit=in.col*in.tint*M.emit;s.rough=1;s.f0=0;}
static void matWax(const Material&M,const ShadeIn&in,Surf&s){float n=noise3(in.P*40,2);s.albedo=in.col*in.tint*lerp(.6f,1.f,clampf(in.cav,0,1))*(.85f+.3f*n);s.rough=.32f+.2f*n;s.f0=.045f;s.sss=.7f;s.coat=.2f;float gl=clampf(in.cav-1.4f,0,1.5f);s.emit=V3(1.f,.38f,.09f)*(gl*M.emit)*in.tint;}
static void matCloth(const Material&M,const ShadeIn&in,Surf&s){float f=fade(in.footprint,130);V3 q=in.P*402.f;float w=f>0?(std::sin(q.x)*std::sin(q.y+1.3f)+std::sin(q.z)*std::cos(q.x*.5f+q.y*.5f))*.5f:0;float n=noise3(in.P*24+V3(in.seed&31),2),n3=noise3(in.wP*2.1f,6);
  V3 c=in.col*in.tint*(.66f+.34f*n+.34f*n3+.22f*w*f);cavity(c,in.cav,.42f,.35f,c*1.4f,n);s.albedo=c;s.rough=.93f;s.f0=.03f;s.sss=.1f;float f2=fade(in.footprint,60);if(f2>0)s.N=bump(s.N,in.P,55,.45f*f2,5);}
static void matWater(const Material&M,const ShadeIn&in,Surf&s){s.albedo=V3(.006f,.007f,.008f);s.rough=.05f;s.f0=.03f;s.coat=1;V3 p=in.wP*V3(5,1,5);s.N=bump(s.N,p+V3(in.t*.15f,0,0),1,.035f,8);}
static void matFruit(const Material&M,const ShadeIn&in,Surf&s){float n=noise3(in.P*V3(60,14,60)+V3(in.seed&31),2),m=noise3(in.P*20+V3(in.seed&15),3);V3 c=in.col*in.tint*(.7f+.6f*n);c=lerp(c,V3(.35f,.24f,.04f),smooth(.62f,.85f,m)*.5f);cavity(c,in.cav,.5f,.2f,c*1.3f,n);s.albedo=c;s.rough=.22f+.2f*m;s.f0=.05f;s.coat=.5f;}
static void matVoid(const Material&M,const ShadeIn&in,Surf&s){s.albedo=V3(.0012f);s.rough=1;s.f0=0;}

Kit::Kit(Scene&S):S(S){auto mk=[&](MatFn f,float rough,float p0=0,float p1=0,float p2=0,float p3=0,float emit=0,uint32_t seed=1){Material m;m.fn=f;m.rough=rough;m.p0=p0;m.p1=p1;m.p2=p2;m.p3=p3;m.emit=emit;m.seed=seed;return S.addMat(m);};
  for(int&i:mat)i=0; mat[M_NONE]=mk(matStone,.9f);
  mat[M_STONE]=mk(matStone,.78f,.95f,.85f,0,.55f,0,11);mat[M_ROCK]=mk(matStone,.78f,.55f,.75f,0,.5f,0,12);mat[M_DIRT]=mk(matStone,.95f,.30f,.9f,0,.2f,0,13);mat[M_PLASTER]=mk(matStone,.93f,0,.35f,.6f,.25f,0,14);
  mat[M_WOODX]=mk(matWood,.68f,0,.5f);mat[M_WOODY]=mk(matWood,.68f,1,.5f);mat[M_WOODZ]=mk(matWood,.68f,2,.5f);mat[M_BARK]=mk(matStone,.93f,0,.9f,0,.4f,0,15);
  mat[M_LEAF]=mk(matLeaf,.6f);mat[M_GRASS]=mk(matBlade,.5f);mat[M_IRON]=mk(matMetal,.42f,1,.35f);mat[M_TIN]=mk(matMetal,.30f,.35f,.18f);mat[M_PANE]=mk(matPane,.1f);
  mat[M_LGLASS]=mk(matLGlass,.2f,0,0,0,0,1);mat[M_FLAME]=mk(matFlame,1,0,0,0,0,1);mat[M_WAX]=mk(matWax,.4f,0,0,0,0,1.0f);mat[M_CLOTH]=mk(matCloth,.93f);mat[M_WATER]=mk(matWater,.05f);mat[M_FRUIT]=mk(matFruit,.3f);mat[M_VOID]=mk(matVoid,1);
  mat[M_GLOWPANE]=mk(matPane,.1f,0,0,0,0,.35f);S.mats[mat[M_GLOWPANE]].a={1.f,.36f,.08f};}
void Kit::need(const std::vector<std::string>&names){struct J{std::string n;int v;Mesh m;const GenDef*d;};std::vector<J> js;std::set<std::string> done;for(auto&n:names){if(ids.count(n)||!done.insert(n).second)continue;auto it=library().find(n);if(it==library().end()){fprintf(stderr,"env: no library mesh '%s'\n",n.c_str());abort();}for(int i=0;i<it->second.count;i++)js.push_back({n,i,{},&it->second});}
  #pragma omp parallel for schedule(dynamic,1)
  for(size_t i=0;i<js.size();i++)js[i].m=js[i].d->f(uint32_t(js[i].v*7919+101),mat);
  for(auto&j:js){tris+=j.m.I.size()/3;ids[j.n].push_back(S.addMesh(std::move(j.m)));}}
int Kit::get(const std::string&n,uint32_t r){if(!ids.count(n))need({n});auto&v=ids[n];return v[hashu(r+5)%v.size()];}
int Kit::block(const std::string&n,int x,int y,int z,int rot,V3 off,float tv){if(n=="pave")return tile(n,x,y,z,V3(off.x,0,off.z));uint32_t s=hash3(x,y,z,901);Xf r;if(rot==-2){r=rotY((s>>3&3)*PI/2)*rotX((s>>5&3)*PI/2)*rotZ((s>>7&3)*PI/2);}else r=rotY((rot<0?int(s>>3&3):rot)*PI/2);
  return put(n,translate(V3(x+.5f,y+.5f,z+.5f)+off)*r,s,instTint(s,tv));}
bool fullBlock(const std::string&n){static const std::set<std::string> f{"cobble","mossy","pave","path","dirt","grass","plank","dplank","log","beam","beamx","beamz","plaster","stone","sbrick","rock","void","rockmoss"};return f.count(n)>0;}
void BlockMap::emit(Kit&k,V3 off,std::function<bool(int,int,int)> keep,std::function<V3(int,int,int)> jit,std::function<V3(int,int,int)> tint){std::vector<std::string> nm;for(auto&b:m)nm.push_back(b.second.first);k.need(nm);
  auto full=[&](int x,int y,int z){auto it=m.find({x,y,z});return it!=m.end()&&fullBlock(it->second.first);};
  for(auto&b:m){int x=b.first[0],y=b.first[1],z=b.first[2];if(keep&&!keep(x,y,z))continue;if(full(x+1,y,z)&&full(x-1,y,z)&&full(x,y+1,z)&&full(x,y-1,z)&&full(x,y,z+1)&&full(x,y,z-1))continue;
    int i=k.block(b.second.first,x,y,z,b.second.second,off+(jit?jit(x,y,z):V3(0)));if(tint)k.S.inst[i].tint*=tint(x,y,z);}}
}
