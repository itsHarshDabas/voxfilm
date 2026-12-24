// Village street. Moon stands behind the hill at the far (-Z) end, slightly left: rim light, shadows fall towards +Z.
#include "env_kit.h"
namespace vf {
using namespace envk;
namespace envk {
int addLantern(Kit&k,Anchors&A,V3 p,float power,V3 col,float scl,float yaw,uint32_t seed){ // p = flame centre
  Xf x=translate(p)*rotY(yaw)*scale(V3(scl));k.put("lantern",x,seed);int g=k.put("lglass",x,seed,V3(1));k.S.inst[g].shadow=false;k.S.inst[g].tint=V3(1)*std::min(1.6f,.55f+power*.30f);
  Light l;l.pos=p;l.radius=.05f*scl;l.power=col*(power*2.7f);l.volume=.34f;A.lanternLights.push_back(k.S.addLight(l));A.lanternBase.push_back(l.power);A.lanternPhase.push_back(Hs(seed)*50);A.flames.push_back(g);return g;}
void hangChain(Kit&k,V3 from,float len){for(float y=0;y<len;y+=.5f)k.put("chain",translate(from-V3(0,std::min(len,y+.5f),0))*scale(V3(1,std::min(.5f,len-y)/.5f,1)),1);}
void ropeTo(Kit&k,V3 a,V3 b,float sag,int n=10){V3 p=a;for(int i=1;i<=n;i++){float t=i/(float)n;V3 q=lerp(a,b,t)-V3(0,sag*4*t*(1-t),0);V3 d=q-p;float L=length(d);d=d/L;V3 x=normalize(cross(d,V3(.1f,0,1)));Xf m;m.X=x;m.Y=d*(L*1.01f);m.Z=cross(x,d);m.T=p;k.put("rope",m,i);p=q;}}
}
static const V3 SICK(1.f,.42f,.10f);
namespace { struct St{Scene&S;Kit k;BlockMap w,rf;Anchors A;St(Scene&s):S(s),k(s){}
  int wx(int sg,int F,int d){return sg>0?F+d:-F-1-d;}
  Xf face(int sg){return rotY(-sg*PI/2);} // +Z -> towards lane
  void window(int sg,float F,int y,int z,uint32_t s,bool glow=false,bool shut=true){Xf b=translate(V3(sg*(F+.10f),y+.5f,z+.5f))*face(sg);k.put("window",b,s);k.put(glow?"glowpane":"pane",b,s);
    if(shut)for(int a=0;a<2;a++){float e=a?1:-1;float op=.12f+.5f*Hs(s+a)*(Hs(s+a+9)<.35f?3.f:.4f);Xf h=b*translate(V3(e*.5f,0,.13f))*rotY(-e*op)*translate(V3(e*.25f,0,0));if(Hs(s+a+20)<.12f)h=h*rotZ(.09f*e);k.put("shutter",h,s*3);}}
  void door(int sg,float F,int z,uint32_t s,float open){Xf b=translate(V3(sg*(F+.16f),0.02f,z+.5f))*face(sg);k.put("smalldoor",b*translate(V3(-.47f,0,0))*rotY(open),s);int d=sg>0?int(F):-int(F)-1;for(int y=0;y<2;y++)w.set(d+sg,y,z,"void",0);k.put("slab",b*translate(V3(0,-.35f,.42f)),s);
    k.put("cobweb",b*translate(V3(-.49f,1.96f,.09f)),s);}
  // style bits: 1 = second storey, 2 = gable towards the lane, 4 = plank infill, 8 = mossy roof
  void house(int sg,int F,int z0,int z1,int style,uint32_t s,int doorZ,std::vector<std::array<int,3>> wins,float dopen=0){bool two=style&1,gab=style&2,plk=style&4;int hy=two?6:3,D=5;const char*in=plk?"dplank":"plaster";const char*rn=(style&8)?"roofmoss":"roof";
    auto wall=[&](int d,int y,int z,bool front){int x=wx(sg,F,d);bool post=front?(z==z0||z==z1-1||((z-z0)%3==0&&z1-z>2)):(d==0||d==D-1);std::string n;if(y==0)n=(hash3(x,y,z,s)%3)?"cobble":"mossy";else if(y==3&&two)n=front?"beamz":"beamx";else if(y==hy-1&&front&&!gab)n="beamz";else n=post?"beam":(y>=4&&plk?"plaster":in);w.set(x,y,z,n,(n=="beam"||n=="beamx"||n=="beamz")?0:(n=="dplank"?(sg>0?3:1):-1));};
    for(int y=0;y<hy;y++){for(int z=z0;z<z1;z++)wall(0,y,z,true);for(int d=1;d<D;d++){wall(d,y,z0,false);wall(d,y,z1-1,false);}}
    if(doorZ>-900){w.del(wx(sg,F,0),0,doorZ);w.del(wx(sg,F,0),1,doorZ);door(sg,F,doorZ,s+5,dopen);}
    for(auto&q:wins){int x=wx(sg,F,0);w.del(x,q[0],q[1]);window(sg,F,q[0],q[1],s*11+q[1]*3+q[0],q[2]==1);}
    if(!gab){for(int i=0;i<4;i++)for(int z=z0;z<z1;z++)rf.set(wx(sg,F,i-1),hy-1+i+(i==0?0:0),z,rn,sg>0?3:1);for(int i=1;i<4;i++)for(int d=i;d<D+3-i;d++)for(int z:{z0,z1-1}){w.set(wx(sg,F,d),hy-1+i,z,in);}}
    else{int W=z1-z0,hw=W/2;for(int i=0;i<=hw;i++)for(int d=-1;d<D;d++){int a=z0-1+i,b=z1-i;int x=wx(sg,F,d);if(a<b){rf.set(x,hy-1+i,a,rn,2);rf.set(x,hy-1+i,b,rn,0);}if(d==0||d==D-1)for(int z=a+2;z<b-1;z++)if(!w.has(x,hy+i,z)&&i<hw)w.set(x,hy+i,z,(z==z0+hw)?"beam":in,(z==z0+hw)?0:-1);
          if(a+1>=b-1&&a<b&&W%2==0){}}
      for(int d=-1;d<D;d++)k.put("ridge",translate(V3(wx(sg,F,d)+.5f,hy-1+hw+.95f,z0+W*.5f)),d+s);}
    if(s&1)for(int y=hy;y<hy+5;y++){w.set(wx(sg,F,3),y,z0+1,"sbrick");}
    // rafters / jetty brackets, ivy
    for(int z=z0;z<z1;z+=2){uint32_t h=hash3(z,s,sg,5);if(h01(h)<.55f)k.put("ivy",translate(V3(sg*(F-.01f),hy-1.0f-(h%3)*.35f,z+.5f))*face(sg),h);}
    for(int z=z0;z<z1;z++){uint32_t h=hash3(z,s,sg,6);if(h01(h)<.30f)k.put("ivy",translate(V3(sg*(F-.02f),.75f,z+.5f))*face(sg)*rotZ(PI),h);}}
  void tree(V3 p,uint32_t s,float r,float scl=1){k.put("trunk",translate(p)*rotY(Hs(s)*6)*scale(V3(scl)),s);V3 c=p+V3(0,3.9f*scl,0);int R=int(std::ceil(r));for(int z=-R;z<=R;z++)for(int y=-R;y<=R;y++)for(int x=-R;x<=R;x++){float d=std::sqrt(x*x+y*y*1.6f+z*z);float n=noise3(V3(x,y,z)*.9f+c,s);if(d>r*(.72f+.5f*n)||d<r-1.9f)continue;k.put("leaves",translate(c+V3(x,y,z))*rotY((hash3(x,y,z,s)&3)*PI/2),hash3(x,y,z,s),instTint(hash3(x,y,z,s),.25f));}}
  void prop(const char*n,V3 p,float yaw,uint32_t s,float scl=1){A.props.push_back(k.put(n,translate(p)*rotY(yaw)*scale(V3(scl)),s,instTint(s*3,.14f)));}
  // sleepers. Person hip pivot ~.675 above the root, chest half depth .125
  void seat(int sg,float x,float z,float yaw=0,float up=0){A.sleepers.push_back(translate(V3(sg*(x-.19f),-.55f+up,z))*rotY(-sg*PI/2+yaw));A.sleeperKind.push_back(2);}
  void back(V3 head,float yaw){/*lies on back, head direction = +Z rotated by yaw; head point given*/V3 d(std::sin(yaw),0,std::cos(yaw));A.sleepers.push_back(translate(V3(head.x,head.y+.15f,head.z)-d*1.8f)*rotY(yaw+PI)*rotX(-PI/2));A.sleeperKind.push_back(0);}
  void side(int sg,V3 head,float yaw){V3 y(std::sin(yaw),0,std::cos(yaw));V3 z=normalize(V3(-sg,0,0)-y*dot(V3(-sg,0,0),y));Xf x;x.Y=y;x.Z=z;x.X=cross(y,z);x.T=V3(head.x,head.y+.27f,head.z)-y*1.8f;A.sleepers.push_back(x);A.sleeperKind.push_back(1);}
  void bench(int sg,float x,float z,uint32_t s,bool who){prop("bench",V3(sg*(x-.24f),0,z),PI/2,s);if(who){A.sleepers.push_back(translate(V3(sg*(x-.20f),-.05f,z+.25f))*rotY(-sg*PI/2));A.sleeperKind.push_back(3);}}
}; }
// Lane |x|<1.1 is clear for z in [-22,12] up to y=4.2. Stall counter top y=.875 at (3.18,0,2.6), loose apple A.apple at (2.60,.96,2.75); well (-3.45,0,-4.4); cave mouth (0,1.6,-28).
// Sleeper roots assume hip .703 above the root and back .125 behind the spine axis.
Anchors buildStreet(Scene&S){St t(S);Kit&k=t.k;Anchors&A=t.A;
  // ---- ground: setts in the middle, worn dirt, grass creeping in from the walls
  auto gtype=[&](int x,int z){float n=lerp(fbm3(V3(x*.45f+7,0,z*.33f),2,21),H(x,9,z,22),.16f),e=std::fabs(x+.5f);if(z<-22)return n+(-22-z)*.05f>.62f?std::string("grass"):std::string("path");if(e>3.2f)return std::string(n<.5f?"grass":"path");if(e>2.2f)return std::string(n<.40f?"grass":n<.55f?"path":(n<.62f?"mossy":"pave"));return std::string(n<.36f?"path":"pave");};
  std::map<std::pair<int,int>,float> gy;for(int z=-31;z<13;z++)for(int x=-8;x<8;x++){auto g=gtype(x,z);t.w.set(x,-1,z,g,g=="pave"?-1:-1);gy[{x,z}]=(g=="path"?-.05f:g=="grass"?-.01f:0)+(H(x,1,z,4)-.5f)*.035f;}
  for(int z=-30;z<13;z++)for(int x=-7;x<7;x++){auto g=gtype(x,z);uint32_t h=hash3(x,3,z,8);V3 c(x+.5f,gy[{x,z}],z+.5f);if(g=="grass"){k.put("blades",translate(c)*rotY((h&3)*PI/2),h,instTint(h,.2f));if(h01(h)<.5f)k.put("tuft",translate(c+V3(.3f*(Hs(h)-.5f),0,.3f*(Hs(h+1)-.5f))),h);}
    if(g!="grass"&&h01(hashu(h))<(g=="path"?.55f:.14f))k.put("pebbles",translate(c+V3(0,-.015f,0))*rotY(Hs(h)*6),h);if(h01(hashu(h+1))<.24f)k.put("litter",translate(c+V3(0,.012f,0))*rotY(Hs(h+2)*6),h);
    if(g=="pave")k.put("puddle",translate(V3(x+.5f,-.062f,z+.5f)),h); // water table: only shows where the setts sink into a basin
    if(std::fabs(x+.5f)>1.6f&&g!="grass"&&h01(hashu(h+7))<.38f)k.put("tuft",translate(c+V3((Hs(h+3)-.5f)*.8f,-.05f,(Hs(h+4)-.5f)*.8f))*scale(V3(.8f)),h);}
  for(int sg:{-1,1})for(int i=0;i<60;i++){float z=-21+i*.55f+.3f*Hs(i*2+sg+5);if(Hs(i*7+sg+90)<.45f)k.put(Hs(i+sg*50+300)<.25f?"deadtuft":"tuft",translate(V3(sg*(2.86f+.08f*Hs(i+7)),-.03f,z))*rotY(Hs(i)*6)*scale(V3(.7f+.6f*Hs(i+3))),i+sg*100+200);}
  // ---- houses (door z, windows {y,z,glow})
  t.house(+1,3,7,12,1,3,9,{{1,8,0},{1,10,0},{4,8,0},{4,10,0}});
  t.house(+1,4,1,6,0|8,8,-999,{{1,2,0},{1,4,0}});
  t.house(+1,3,-6,0,1|2|4,12,-4,{{1,-2,0},{4,-5,0},{4,-2,1}},-.75f);
  t.house(+1,3,-14,-8,8,17,-10,{{1,-12,0},{1,-9,0}});
  t.house(+1,3,-22,-16,1|2,22,-19,{{1,-17,0},{1,-21,0},{4,-18,0},{4,-21,0}});
  t.house(-1,3,5,12,4|8,31,8,{{1,6,0},{1,10,0}},0);
  t.house(-1,3,-1,4,1,36,2,{{1,0,0},{4,0,0},{4,2,0}});
  t.house(-1,6,-9,-1,1|2|8,41,-5,{{1,-7,0},{1,-3,0},{4,-7,0},{4,-3,0}});
  t.house(-1,3,-15,-9,1|2,47,-11,{{1,-14,0},{4,-14,0},{4,-11,0}},.9f);
  t.house(-1,3,-23,-17,8|4,52,-20,{{1,-22,0},{1,-18,0}});
  // ---- far hill with the cave
  for(int z=-40;z<-24;z++)for(int x=-14;x<14;x++){float n=fbm3(V3(x*.27f,0,z*.27f),2,5),ax=std::fabs(x+.5f);float h=std::min(6.f,(-25-z)*.72f)+4.5f*(n-.45f)+ax*.16f;if(z>-28&&ax<3)h=-1;if(z<=-28&&ax<4.6f)h=std::max(h,3.6f+2.f*n+(-28-z)*.5f);int top=int(std::floor(h));if(top<0)continue;bool mouth=ax<2&&z>-34;int lim=ax>1?3:4;for(int y=0;y<=top;y++){if(mouth&&y<lim)continue;t.w.set(x,y,z,y==top&&!mouth&&ax>2?(H(x,y,z,3)<.6f?"grass":"rockmoss"):"rock",y==top?-1:-2);}if(mouth&&z<-29)for(int y=0;y<4;y++)t.w.set(x,y,z,"void",0);if(!mouth&&H(x,2,z,9)<.5f)k.put("tuft",translate(V3(x+.5f,top+.98f,z+.5f)),x*50+z);if(!mouth&&z<-31&&H(x,3,z,9)<.05f)t.tree(V3(x+.5f,top+.9f,z+.5f),x*31+z,1.9f,.9f);}
  for(int i=0;i<7;i++){float a=(i/6.f)*PI;V3 p(2.15f*std::cos(a),3.35f*std::sin(a)+.05f,-27.9f+.2f*Hs(i));k.put(i%2?"rock":"rockmoss",translate(p)*rotZ(a+.4f)*rotY(i*1.1f)*scale(V3(.62f+.5f*Hs(i+3))),i);}for(int i=0;i<4;i++)k.put("spike",translate(V3(-1.3f+i*.85f,3.3f,-28.1f))*scale(V3(.45f+.2f*Hs(i))),i);
  for(int z=-41;z<13;z++)for(int x=-15;x<15;x++)if((x<-8||x>=8||z<-31)&&!t.w.has(x,-1,z))t.w.set(x,-1,z,H(x,0,z,2)<.7f?"grass":"path");
  // ---- trees
  t.tree({4.9f,0,-7.0f},3,2.3f);t.tree({-5.0f,0,-16.0f},5,2.4f);t.tree({5.2f,0,-15.0f},8,2.0f);t.tree({-4.8f,0,-24.6f},11,2.6f,1.15f);t.tree({4.4f,0,-24.4f},14,2.5f,1.1f);t.tree({7.5f,0,-26.5f},15,2.8f,1.3f);t.tree({-8.2f,0,-26.f},17,2.8f,1.4f);
  k.put("deadtree",translate({2.6f,.0f,-25.6f})*rotY(1),2);k.put("deadtree",translate({-2.9f,.0f,-27.2f})*rotY(2.4f)*scale(V3(1.1f)),7);
  t.w.emit(k,V3(0),nullptr,[&](int x,int y,int z){return y==-1&&gy.count({x,z})?V3(0,gy[{x,z}],0):V3(0);});t.rf.emit(k);
  // ---- fences in the gaps
  for(int i=0;i<2;i++){k.put("fence",translate(V3(3.4f,0,-6.5f-i))*rotY(PI/2),i+3);k.put("fence",translate(V3(-3.4f,0,-15.5f-i))*rotY(PI/2),i+9);k.put("fence",translate(V3(3.4f,0,-14.5f-i))*rotY(PI/2)*rotZ(i*.06f),i+19);}for(int i=0;i<4;i++){k.put("fence",translate(V3(3.2f,0,-22.8f-i))*rotY(PI/2),i+33);k.put("fence",translate(V3(-3.2f,0,-23.8f-i))*rotY(PI/2),i+43);}
  // ---- market stall: right side, z = 2.6, front towards the lane; counter top y=.875
  {Xf b=translate(V3(3.18f,0,2.6f))*rotY(-PI/2);A.props.push_back(k.put("stall",b,1));k.put("awning",b,1);V3 ap[16];int n=0;for(int c=0;c<3;c++){Xf q=b*translate(V3((c-1)*.86f,.93f,.12f))*rotX(.20f)*rotY((c-1)*.05f);k.put("applecrate",q,c+4);for(int j=0;j<3;j++)for(int i=0;i<4;i++){if(H(i,j,c,3)<.12f)continue;k.put("apple",q*translate(V3((i-1.5f)*.165f+.02f*(j&1),.125f+.02f*H(i,j,c,5),(j-1)*.160f))*rotY(H(i,j,c,6)*6)*rotX(H(i,j,c,7)*1.2f-.6f),i+j*4+c*16);if(H(i,j,c,8)<.35f)k.put("apple",q*translate(V3((i-1.2f)*.165f,.25f,(j-1)*.14f+.05f))*rotY(H(i,j,c,9)*6)*rotZ(.5f),i+j*4+c*16+7);}}(void)ap;(void)n;
   A.tableTop=V3(2.60f,.875f,2.6f);A.apple=k.put("apple",translate(V3(2.60f,.875f+.087f,2.75f))*rotY(2),3);k.put("apple",translate(V3(2.05f,.085f,1.75f))*rotX(1.2f),8);k.put("apple",translate(V3(1.75f,.07f,3.3f))*rotZ(1.9f),9);
   addLantern(k,A,V3(2.72f,1.72f,3.62f),.9f,SICK,.9f,.3f,71);hangChain(k,V3(2.72f,2.30f,3.62f),.24f);t.prop("crate",{3.2f,.0f,4.45f},.2f,5,.8f);t.prop("barrel",{3.45f,0,.65f},1,6,.85f);}
  // ---- well on the little square (left), z=-4.4
  {V3 p(-3.45f,0,-4.4f);k.put("well",translate(p),1);k.put("wellframe",translate(p)*rotY(.0f),1);for(int i=0;i<2;i++){Xf q=translate(p+V3(0,2.62f,0));for(int x=-1;x<=1;x++)k.put(x?"roofmoss":"roof",q*rotY(i*PI)*translate(V3(x*.8f,.0f,.42f))*scale(V3(.8f,.62f,.85f)),x+i*3+5);}k.put("rope",translate(p+V3(.05f,1.05f,.20f))*scale(V3(1,.75f,1)),1);k.put("bucket",translate(p+V3(.05f,.72f,.2f))*rotY(.6f),2);t.prop("bucket",{-2.25f,0,-3.4f},.7f,3);}
  // ---- dressing
  t.prop("barrel",{2.45f,0,6.55f},.4f,1);t.prop("crate",{2.95f,0,6.35f},.3f,2,.9f);t.prop("crate",{2.62f,.0f,-.1f},.15f,3,.9f);t.prop("crate",{2.66f,.79f,-.12f},.5f,4,.6f);t.prop("barrel",{-2.55f,0,4.5f},.2f,7);t.prop("barrel",{-3.3f,0,4.55f},2,8);t.prop("crate",{-2.5f,0,-8.5f},.5f,9,.95f);t.prop("barrel",{-2.6f,0,-15.4f},.2f,10);t.prop("crate",{2.5f,0,-7.6f},.35f,11);t.prop("crate",{2.58f,.88f,-7.62f},.9f,12,.55f);t.prop("barrel",{2.55f,0,-14.4f},.2f,13);t.prop("bucket",{1.95f,0,-9.0f},.9f,14);t.prop("crate",{-2.45f,0,-16.8f},.1f,15);t.prop("shoe",{-1.45f,.01f,3.2f},.9f,1);t.prop("toybear",{1.72f,.02f,5.2f},-1.2f,1,.8f);A.props.push_back(k.put("toybear",translate(V3(-1.62f,.10f,-7.9f))*rotY(.8f)*rotX(-1.45f),2));t.prop("ball",{1.4f,.0f,-3.1f},.4f,1);t.prop("shoe",{-1.7f,.01f,-12.2f},2.2f,2);
  {Xf c=translate(V3(-2.15f,.42f,9.2f))*rotY(.10f)*rotX(.23f);A.props.push_back(k.put("cart",c*translate(V3(0,-.36f,.09f)),1));for(int e:{-1,1})k.put("wheel",c*translate(V3(e*.64f,.0f,0))*rotX(e*.7f),e+3);t.prop("crate",{-2.2f,.55f,8.55f},.3f,31,.6f);}
  t.bench(+1,3,10.6f,1,true);t.bench(-1,3,-13.0f,2,true);t.bench(+1,3,-12.f,3,true);
  t.k.put("sign",translate(V3(2.35f,2.75f,-3.5f))*rotY(.05f),0);k.put("bracket",translate(V3(3.0f,2.95f,-3.5f))*rotY(-PI/2),1);k.put("sign",translate(V3(-2.35f,2.75f,1.5f))*rotY(PI-.08f),1);k.put("bracket",translate(V3(-3.0f,2.95f,1.5f))*rotY(PI/2),1);
  // laundry lines across the lane
  {V3 a(-3,5.85f,-.8f),b(3,5.6f,-2.0f);ropeTo(k,a,b,.35f,14);for(int i=0;i<5;i++){float u=.16f+i*.165f;V3 p=lerp(a,b,u)-V3(0,.35f*4*u*(1-u),0);k.put("laundry",translate(p)*rotY(.12f)*rotZ(.03f*(i-2)),i*3+1);}V3 c(-3,5.4f,-12.4f),d(3,4.6f,-17.0f);ropeTo(k,c,d,.4f,16);}
  // ---- lanterns
  auto post=[&](V3 p,float yaw,float pw,uint32_t s){Xf b=translate(p)*rotY(yaw);k.put("lpost",b,s);V3 h=b.p(V3(13*TX,39*TX,0));hangChain(k,h,.18f);addLantern(k,A,h-V3(0,.18f+14*T32,0),pw,SICK,1,yaw,s);};
  post(V3(-2.45f,0,3.95f),PI/2,1.9f,1);post(V3(2.45f,0,-7.0f),PI/2,1.9f,2);post(V3(-2.5f,0,-16.6f),-PI/2,2.0f,3);
  auto wallL=[&](int sg,float y,float z,float pw,uint32_t s){k.put("bracket",translate(V3(sg*3.f,y,z))*rotY(-sg*PI/2),s);V3 h(sg*(3-.59f),y-.22f,z);hangChain(k,h,.10f);addLantern(k,A,h-V3(0,.10f+14*T32,0),pw,SICK,.85f,.4f,s);};
  wallL(+1,2.75f,-.6f,1.5f,4);wallL(-1,2.7f,-9.5f,1.6f,5);wallL(+1,2.7f,7.4f,1.1f,6);wallL(+1,2.75f,-20.f,1.6f,8);
  addLantern(k,A,V3(-2.05f,.28f,-.35f),.55f,SICK,.95f,.6f,7); // set down on the ground beside a sleeper
  addLantern(k,A,V3(-2.30f,.27f,4.98f),.42f,SICK,.85f,1.1f,9);addLantern(k,A,V3(2.28f,.27f,-4.72f),.5f,SICK,.9f,.2f,10);addLantern(k,A,V3(-2.35f,.27f,-13.85f),.55f,SICK,.9f,.8f,11);
  // ---- sleepers
  t.seat(+1,3,8.05f,-.15f);t.back({-1.95f,0,6.9f},-3.0f);t.seat(-1,3,5.6f,.12f);t.side(+1,{1.95f,0,4.65f},.08f);t.seat(-1,3,.55f,-.1f);t.back({-1.55f,0,-.9f},.35f);t.seat(+1,3,-1.45f,.1f);t.side(+1,{1.95f,0,-3.9f},-.25f);t.seat(+1,3,-5.4f,-.12f);t.seat(-1,2.40f,-4.4f,0);
  t.side(-1,{-1.8f,0,-7.2f},2.95f);t.back({1.8f,0,-8.5f},-.2f);t.seat(+1,3,-9.1f,.1f);t.seat(-1,3,-9.95f,0);t.side(-1,{-1.75f,0,-11.4f},.1f);t.seat(-1,3,-14.6f,.1f);t.back({1.72f,0,-13.9f},-.08f);t.seat(+1,3,-16.4f,-.1f);
  A.caveMouth=V3(0,1.6f,-28);A.wall=V3(0,0,0);A.door=V3(-3,0,-10.5f);
  // ---- moon, sky, fog
  Light m;m.type=L_SUN;m.dir=normalize(V3(.24f,-.60f,.80f));m.radius=.022f;m.power=V3(.42f,.64f,1.f)*6.2f;m.volume=.115f;S.addLight(m);
  Light f;f.type=L_SUN;f.dir=normalize(V3(-.45f,-.80f,-.40f));f.radius=.55f;f.power=V3(.42f,.62f,1.f)*2.3f;f.volume=0;f.shadowMap=true;S.addLight(f); // very soft sky fill from behind the camera: keeps the shadow side readable
  Env&e=S.env;e.zenith=V3(.012f,.020f,.042f);e.horizon=V3(.026f,.042f,.078f);e.stars=1;e.moonDir=-m.dir;e.moonSize=.028f;e.moonCol=V3(1.f,1.05f,1.1f)*6;e.fog=.026f;e.fogHeight=5;e.fogBase=0;e.fogAlbedo=V3(.75f,.85f,1);e.fogAniso=.45f;e.fogAmbient=V3(.0045f,.0080f,.0165f);e.fogNoise=.6f;e.wind=V3(.12f,0,.10f);
  S.post.exposure=2.4f;S.post.vignette=.35f;return A;}
void flicker(Scene&S,const Anchors&A,float t,float am){for(size_t i=0;i<A.lanternLights.size();i++){float p=A.lanternPhase[i];auto n=[&](float f){return noise3(V3(t*f+p,p*3.1f,0),71);};float a=1+am*(.34f*(n(3.1f)-.5f)+.30f*(n(8.7f)-.5f)+.16f*(n(19.f)-.5f));float gut=smooth(.80f,.93f,n(1.3f));a*=1-.55f*am*gut*n(14.f);a=std::max(.12f,a);
  Light&l=S.lights[A.lanternLights[i]];l.power=A.lanternBase[i]*V3(a,a*(.9f+.1f*a),a*(.8f+.2f*a));if(i<A.flames.size()){auto&I=S.inst[A.flames[i]];I.tint=V3(a)*std::min(1.6f,.55f+A.lanternBase[i].x*.35f);}}}
}
