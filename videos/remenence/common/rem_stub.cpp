// Placeholder implementations so sequences compile from minute one. The lookdev agent replaces these (keep the API in rem.h).
#include "rem.h"
#include "rem_geo.h"
#include "rem_mats.h"
namespace rem {
V3 hex(uint32_t c){auto f=[](float v){v/=255.f;return v<=.04045f?v/12.92f:std::pow((v+.055f)/1.055f,2.4f);};return V3(f((c>>16)&255),f((c>>8)&255),f(c&255));}
void append(Mesh&a,const Mesh&b,const Xf&x){uint32_t o=a.P.size();for(auto p:b.P)a.P.push_back(x.p(p));for(auto n:b.N)a.N.push_back(normalize(x.v(n)));for(auto i:b.I)a.I.push_back(i+o);a.M.insert(a.M.end(),b.M.begin(),b.M.end());}
Mesh lathe(const std::vector<V3>&p,int mat,int n){Mesh m;int k=p.size();for(int i=0;i<k;i++){V3 d=p[std::min(i+1,k-1)]-p[std::max(i-1,0)],nr=normalize(V3(d.y,-d.x,0));
  for(int j=0;j<=n;j++){float a=2*PI*j/n;m.P.push_back({p[i].x*std::cos(a),p[i].y,-p[i].x*std::sin(a)});m.N.push_back({nr.x*std::cos(a),nr.y,-nr.x*std::sin(a)});}}
  for(int i=0;i+1<k;i++)for(int j=0;j<n;j++){uint32_t a=i*(n+1)+j,b=a+n+1;for(uint32_t q:{a,a+1,b+1,a,b+1,b})m.I.push_back(q);m.M.insert(m.M.end(),2,uint16_t(mat));}return m;}
Mesh sphere(float r,int mat,int n){std::vector<V3>p;for(int i=0;i<=n;i++)p.push_back({r*std::sin(PI*i/n)+1e-5f,-r*std::cos(PI*i/n),0});return lathe(p,mat,n);}
Mesh cylinder(float r,float h,int mat,int n){return lathe({{1e-4f,0,0},{r,0,0},{r,0,0},{r,h,0},{r,h,0},{1e-4f,h,0}},mat,n);}
Mesh torus(float R,float r,int mat,int n){std::vector<V3>p;for(int i=0;i<=32;i++)p.push_back({R+r*std::cos(2*PI*i/32),r*std::sin(2*PI*i/32),0});return lathe(p,mat,n);}
Mesh box(V3 h,int mat){Mesh m;for(int ax=0;ax<3;ax++)for(int sd=0;sd<2;sd++){int u=(ax+1)%3,v=(ax+2)%3;uint32_t b=m.P.size();V3 n(0);n[ax]=sd?1:-1;
  for(int k=0;k<4;k++){V3 p;p[ax]=sd?h[ax]:-h[ax];p[u]=(k==1||k==2)?h[u]:-h[u];p[v]=k>=2?h[v]:-h[v];m.P.push_back(p);m.N.push_back(n);}
  uint32_t o[6]={0,1,2,0,2,3},in[6]={0,2,1,0,3,2};for(uint32_t i:sd?o:in)m.I.push_back(b+i);m.M.insert(m.M.end(),2,uint16_t(mat));}return m;}
static int mat(Scene&S,MatFn f,V3 a,V3 b=V3(0),float e=0){Material m;m.fn=f;m.a=a;m.b=b;m.emit=e;return S.addMat(m);}
void look(Scene&S,Look l){S.cel.on=true;S.post.grain=0;S.post.vignette=.3f;S.post.bloom=.08f;
  switch(l){case L_PREMONITION:S.post.sat=0;break;default:break;}}
Actor addActor(Scene&S,Cast c,uint32_t seed){PersonStyle st;st.seed=seed;Actor a;a.who=c;
  switch(c){case C_CLAIRE:case C_CLAIRE_TORN:st.hair=hex(0x1E1B2E);st.top=hex(0xE8B04B);st.bottom=hex(0x2C3446);st.skin=hex(0xE9C3A6);break;
    case C_FRIEND:st.hairStyle=4;st.skin=hex(0x8D5A3B);st.top=hex(0x2EC4B6);st.bottom=hex(0x3A3F4A);st.hair=hex(0xF4EFE6);break;
    case C_HOST:case C_HOST_SOAKED:st.top=c==C_HOST?hex(0x5A5F6B):hex(0x2A1014);st.bottom=st.top;st.skin=hex(0xD8B096);break;
    case C_GRANDMA:st.hairStyle=3;st.hair=hex(0xC9C4BF);st.top=hex(0xB7A4D6);st.scale=.85f;break;
    case C_OFFICER1:case C_OFFICER2:st.hairStyle=4;st.top=hex(0x1F2A44);st.bottom=hex(0x1F2A44);st.hair=hex(0x1F2A44);break;
    default:break;}
  a.p=addPerson(S,st);
  int g=mat(S,remm::glow,V3(0),hex(0xFF2A3A),30);int em=S.addMesh(sphere(.018f,g,12));a.eyeGlowL=S.add(em,Xf());a.eyeGlowR=S.add(em,Xf());return a;}
void poseActor(Scene&S,Actor&a,const PersonPose&p,float t,float red){posePerson(S,a.p,p,t);Xf e=personJointT(a.p,p,"eyes",t);
  for(int k=0;k<2;k++){int i=k?a.eyeGlowR:a.eyeGlowL;S.inst[i].xf=e*translate({k?-.11f:.11f,0,.02f})*scale(V3(std::max(red,1e-3f)));S.inst[i].visible=red>.01f;S.inst[i].shadow=false;}}
Demon addDemon(Scene&S,DemonKind k){Demon d;d.kind=k;d.m=addMonster(S);return d;}
void poseDemon(Scene&S,Demon&d,const MonsterPose&p,float t,float){poseMonster(S,d.m,p,t);}
Tendrils addTendrils(Scene&S,int n,int per,V3 glow){Tendrils T;T.n=n;T.per=per;int m=mat(S,remm::paint,V3(.01f));(void)glow;int sm=S.addMesh(sphere(1,m,16));
  for(int i=0;i<n*per;i++)T.seg.push_back(S.add(sm,Xf()));return T;}
void poseTendrils(Scene&S,Tendrils&T,std::function<void(int,float,V3&,float&)> curve,float grow){for(int i=0;i<T.n;i++)for(int j=0;j<T.per;j++){float u=(j+.5f)/T.per;V3 p;float r;curve(i,u,p,r);
  int id=T.seg[i*T.per+j];S.inst[id].visible=u<=grow;S.inst[id].xf=translate(p)*scale(V3(std::max(r,1e-4f)));}}
}
