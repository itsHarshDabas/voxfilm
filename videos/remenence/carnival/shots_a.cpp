// REMENENCE carnival shots T03 T04 T05 T06
#include "carn.h"
using namespace vf;
namespace {
using namespace rem;using namespace carn;
inline float ez(float a,float b,float t){return smooth(a,b,t);}
// dusk key: low warm sun; call before look()
int duskSun(Scene&S,V3 dir,float pw,uint32_t col=0xFF9466){int i=addLamp(S,K_MOON,V3(0),1,dir);S.lights[i].power=hex(col)*(1.6f*pw);S.lights[i].volume=.5f;return i;}
void duskLook(Scene&S){look(S,L_CARNIVAL_DUSK);S.env.stars=.2f;}
// ===================================================================== T03 valley
struct T3{ Wheel w; Carousel c; Actor claire,fr; std::vector<Walker> crowd; } g3;
float roadX(float z){return 5.f*std::sin((z+4.f)*.085f)*smooth(-62,-30,z)+1.0f;}
float hillH(float x,float z){float h=15.f*smooth(-36,14,z);float dx=std::fabs(x-1);h+=smooth(22,80,dx)*(7+3*noise3(V3(x*.05f,0,z*.05f),3));h+=smooth(-92,-145,z)*(11.f+4*noise3(V3(x*.035f,3.f,0),4));
  float flat=1-smooth(18,34,std::sqrt((x-2)*(x-2)+(z+62)*(z+62)));float n=(noise3(V3(x*.09f,1.f,z*.09f),7)-.5f)*2.6f+(noise3(V3(x*.25f,2.f,z*.25f),9)-.5f)*.5f;
  float rd=smooth(1.2f,4.f,std::fabs(x-roadX(z)));return h+n*(1-flat)*rd;}
void b3(Scene&S){
  // terrain
  int grass=paint(S,hex(0x3F5A3C),.95f),grass2=paint(S,hex(0x54683A),.95f),dirt=paint(S,hex(0xB98A62),.95f),ground=paint(S,hex(0x8A5C46),.95f);
  {Mesh m;float x0=-100,x1=100,z0=-150,z1=22;int nx=170,nz=170;for(int j=0;j<=nz;j++)for(int i=0;i<=nx;i++){float x=lerp(x0,x1,i/(float)nx),z=lerp(z0,z1,j/(float)nz);m.P.push_back(V3(x,hillH(x,z),z));}
    for(int j=0;j<nz;j++)for(int i=0;i<nx;i++){uint32_t a=j*(nx+1)+i,b=a+1,c=a+nx+2,d=a+nx+1;V3 p=m.P[a];int mt=noise3(V3(p.x*.07f,0,p.z*.07f),21)>.52f?grass2:grass;if(std::sqrt((p.x-2)*(p.x-2)+(p.z+62)*(p.z+62))<22)mt=ground;for(uint32_t q:{a,d,c,a,c,b})m.I.push_back(q);m.M.insert(m.M.end(),2,uint16_t(mt));}
    smoothNormals(m);put(S,std::move(m));}
  {Mesh m;int n=240;for(int i=0;i<=n;i++){float z=lerp(18,-44,i/(float)n);float x=roadX(z),w=1.45f;for(int s=-1;s<=1;s++){float xx=x+s*w;m.P.push_back(V3(xx,std::max(hillH(xx,z),hillH(x,z))+.07f-.04f*std::fabs((float)s),z));}}
    for(int i=0;i<n;i++)for(int k=0;k<2;k++){uint32_t a=i*3+k,b=a+1,c=a+4,d=a+3;for(uint32_t q:{a,b,c,a,c,d})m.I.push_back(q);m.M.insert(m.M.end(),2,uint16_t(dirt));}smoothNormals(m);put(S,std::move(m));}
  // fence posts and rails on the road's left side
  {Mesh m;int wd=paint(S,hex(0x5A3A2E),.85f);V3 prev;bool has=false;for(float z=13;z>-34;z-=2.3f){float x=roadX(z)-2.3f;V3 p(x,hillH(x,z),z);append(m,rbox(V3(.07f,.52f,.07f),.7f,wd,4),translate(p+V3(0,.45f,0)));if(has)for(float y:{.45f,.82f})append(m,tube(prev+V3(0,y,0),p+V3(0,y,0),.035f,wd,6));prev=p;has=true;}put(S,std::move(m));}
  // grass tufts and flowers in the foreground
  {Mesh t;int tg=flat(S,hex(0x6E7F3C));for(int k=0;k<7;k++){float a=k*.9f;V3 b(.07f*std::cos(a),0,.07f*std::sin(a));append(t,sweep({b*.3f,b+V3(0,.16f,0),b*2.f+V3(0,.27f+.05f*(k%3),0)},{.018f,.011f,.002f},tg,5,.4f));}
    int tm=S.addMesh(t);int fl=glowm(S,hex(0xFFD7E8),.5f);int fm=S.addMesh(sphere(.03f,fl,8));
    for(int i=0;i<1100;i++){float z=lerp(-20,15,rnd(3,i)),x=-17+36*rnd(3,i+5000);if(std::fabs(x-roadX(z))<1.7f)continue;float s=.8f+1.3f*rnd(3,i+200);S.add(tm,translate(V3(x,hillH(x,z),z))*rotY(rnd(3,i+7)*6)*scale(V3(s)));if(i%9==0)S.add(fm,translate(V3(x+.2f,hillH(x+.2f,z)+.16f,z)));}}
  // trees
  {Mesh tr;int bark=paint(S,hex(0x3A2430),.9f),leaf=paint(S,hex(0x26403C),.95f),leaf2=paint(S,hex(0x31534A),.95f);append(tr,sweep({V3(0,0,0),V3(.1f,1.2f,0),V3(0,2.3f,0)},{.22f,.15f,.08f},bark,10));
    const float E[7][5]={{0,2.7f,0,1.15f,0},{.7f,2.3f,.2f,.8f,1},{-.75f,2.4f,-.1f,.85f,0},{.1f,3.5f,0,.8f,1},{-.3f,3.1f,.5f,.7f,0},{.35f,2.9f,-.6f,.75f,1},{0,4.0f,0,.45f,0}};
    for(auto&e:E){Mesh el=ellipsoid(V3(e[3],e[3]*.85f,e[3]),e[4]>0?leaf2:leaf,28);for(size_t i=0;i<el.P.size();i++){float n=noise3(el.P[i]*4.f+V3(e[0],e[1],e[2]),33)-.5f;el.P[i]=el.P[i]*(1+.35f*n);}smoothNormals(el);append(tr,el,translate(V3(e[0],e[1],e[2])));}
    int tm=S.addMesh(tr);
    auto tree=[&](float x,float z,float s){S.add(tm,translate(V3(x,hillH(x,z)-.15f,z))*rotY(x*3+z)*scale(V3(s)));};
    tree(-10.5f,-3,1.5f);tree(-13,-13,1.7f);tree(13.5f,-8,1.3f);tree(16,-22,1.8f);tree(-18,-30,1.6f);tree(-8.5f,4,.9f);
    for(int i=0;i<150;i++){float x=-80+160*rnd(11,i),z=-135+120*rnd(11,i+500);if(std::sqrt((x-2)*(x-2)+(z+62)*(z+62))<27||std::fabs(x-roadX(z))<5)continue;if(std::fabs(x-1)<20&&z>-45)continue;tree(x,z,1.0f+rnd(11,i+900));}}
  // ---- the carnival in the valley
  Bulbs B=bulbMats(S,1.5f);
  g3.w=addWheel(S,translate(V3(8,12.8f,-72))*rotY(-.12f),11,14,B,0,true);
  g3.c=addCarousel(S,V3(-9,0,-58),4.6f,10,B);
  addTent(S,V3(-18,0,-70),5.5f,6,0xC8344A,0xF4E9D0,B);addTent(S,V3(-4,0,-77),4.2f,4.6f,0x1F8F8A,0xF4E9D0,B);addTent(S,V3(21,0,-62),4.8f,5.2f,0x7A2E8A,0xF2C14E,B);
  addTent(S,V3(17,0,-50),2.6f,3.0f,0xF46036,0xF4E9D0,B);addTent(S,V3(-19,0,-53),2.8f,3.2f,0x2E86AB,0xF4E9D0,B);
  {uint32_t ca[]={0xD7263D,0x1B998B,0xF46036,0x9B5DE5};for(int i=0;i<8;i++){BoothStyle st;st.colA=ca[i%4];st.prizes=false;float x=i<4?-9.f+i*.5f:9.f+(i-4)*.4f,z=-50.f+(i%4)*(-4.6f)+6;addBooth(S,translate(V3(i<4?x-3:x+1,0,z))*rotY(i<4?.9f:-.9f),st,B,i+2);}}
  {Mesh m;int pole=paint(S,hex(0x2A1C2A),.8f);std::vector<V3> P;for(int i=0;i<7;i++){float z=-44-i*4.2f;P.push_back(V3(-3.4f-1.0f*(i%2),4.6f,z));P.push_back(V3(7.2f+1.0f*(i%2),4.6f,z));}
    for(size_t i=0;i<P.size();i++)append(m,tube(V3(P[i].x,0,P[i].z),P[i]+V3(0,.2f,0),.09f,pole,8));
    for(size_t i=0;i+1<P.size();i+=2){stringLights(S,m,B,P[i],P[i+1],.8f,16,.12f,-1,i);if(i+3<P.size()){stringLights(S,m,B,P[i],P[i+3],.6f,14,.12f,-1,i+1);}}
    // entrance arch at the foot of the road
    for(int s=-1;s<=1;s+=2)append(m,tube(V3(1+s*3.2f,0,-41),V3(1+s*3.2f,4.4f,-41),.18f,paint(S,hex(0x8C3F6A),.5f),12));
    for(int i=0;i<=40;i++){float a=PI*i/40;addBulb(m,B,V3(1+3.2f*std::cos(a),4.4f+1.4f*std::sin(a),-41),.15f,i%3);if(i<40){float a2=PI*(i+1)/40;append(m,tube(V3(1+3.2f*std::cos(a),4.4f+1.4f*std::sin(a),-41.1f),V3(1+3.2f*std::cos(a2),4.4f+1.4f*std::sin(a2),-41.1f),.12f,pole,6));}}
    put(S,std::move(m));}
  for(int i=0;i<8;i++){float a=i*2.4f;V3 p(1+6*std::cos(a)+rnds(5,i)*3,0,-52-14*rnd(5,i+9));g3.crowd.push_back(addWalker(S,100+i,p,V3(rnds(5,i+20)*.8f,0,rnds(5,i+30)*.8f)));}
  g3.claire=addActor(S,C_CLAIRE,1);g3.fr=addActor(S,C_FRIEND,2);
  duskSun(S,V3(.75f,-.33f,.30f),.95f);
  int f=addLamp(S,K_FILL_COOL,V3(12,30,30),1);{Light&l=S.lights[f];l.type=L_SUN;l.radius=.05f;l.power=V3(.28f,.34f,.75f)*.55f;l.dir=normalize(V3(-.5f,-.65f,-.55f));l.volume=0;l.shadowMap=false;}
  for(V3 p:{V3(-9,6.5f,-52),V3(7,7,-50),V3(8,8,-66),V3(-2,6,-66),V3(18,6,-58),V3(-16,6,-64)}){int i=addLamp(S,K_LAMP,p,7.f);S.lights[i].volume=.45f;S.lights[i].shadowMap=false;S.lights[i].radius=.6f;}
  duskLook(S);S.env.fog=.0065f;S.env.fogHeight=9;S.env.fogAlbedo=V3(1.f,.66f,.78f);S.env.moonDir=normalize(V3(-.30f,.075f,-.95f));S.env.moonCol=hex(0xFFB060)*4.f;S.env.moonSize=.038f;
  S.cel.lineNear=8;S.cel.line=3.0f;S.post.bloom=.24f;S.env.horizon=hex(0xFF8A52)*.62f;S.env.zenith=hex(0x5A2E78)*.55f;
}
void a3(Scene&S,float t){float k=ez(-.1f,3.1f,t);
  V3 cam(lerp(-3.6f,1.6f,k),lerp(21.4f,16.4f,k),lerp(14.5f,9.6f,k));S.cam.pos=cam;S.cam.target=V3(lerp(1.0f,2.4f,k),lerp(5.4f,6.4f,k),-55);S.cam.fovY=36*PI/180;S.cam.aperture=.0f;
  poseWheel(S,g3.w,.16f*t,t);poseCarousel(S,g3.c,.6f*t,t);
  auto gy=[](float x,float z){return hillH(x,z)+.07f;};
  for(auto&w:g3.crowd)poseWalker(S,w,t,gy);
  auto walk=[&](Actor&a,float off,float z0,float ph,uint32_t sd,bool friendq){float sp=1.15f;float z=z0-sp*t;float x=roadX(z)+off;float yaw=std::atan2(roadX(z-.5f)-roadX(z+.5f),-1.f);
    PersonPose p=walkPose(t*sp/(walkStride(1)*a.sc)+ph,1.05f,t,sd);p.root=translate(V3(x,hillH(x,z)+.07f,z))*rotY(yaw)*p.root;
    if(friendq){float g=ez(.7f,1.2f,t)-ez(2.2f,2.7f,t);p.armR=lerp(p.armR,V3(2.1f,0,.45f),g);p.elbowR=lerp(p.elbowR,.35f,g);p.neck.y+=.45f*g;}else{float g=ez(.9f,1.4f,t);p.neck.y-=.4f*g;a.smile=.8f*g;}
    poseActor(S,a,p,t);};
  walk(g3.claire,-.55f,-2.4f,0,1,false);walk(g3.fr,.55f,-2.7f,.37f,2,true);
}
RegShot r3({"T03",3.0f,b3,a3});
// ===================================================================== shared far carnival below (T04)
void farCarnival(Scene&S,const Bulbs&B){
  int ground=paint(S,hex(0x5A3A44),.95f);Mesh g=box(V3(110,.05f,110),ground);put(S,std::move(g),translate(V3(0,-.05f,-60)));
  Mesh m;int pole=flat(S,hex(0x20141F));
  for(int i=0;i<26;i++){float x=-52+104*rnd(71,i),z=-10-78*rnd(71,i+100);V3 a(x,3.5f+1.5f*rnd(71,i+3),z),b(x+(rnd(71,i+4)-.5f)*20,4.f,z+(rnd(71,i+5)-.5f)*14);append(m,tube(V3(a.x,0,a.z),a,.08f,pole,6));append(m,tube(V3(b.x,0,b.z),b,.08f,pole,6));stringLights(S,m,B,a,b,.7f,14,.14f,pole,i);}
  {int path=glowm(S,hex(0xFF9A50),.13f);for(int i=0;i<4;i++){float x=-27+17*i;append(m,box(V3(1.1f,.02f,42),path),translate(V3(x,.02f,-50))*rotY(.10f*(i-1.5f)));}for(int i=0;i<3;i++)append(m,box(V3(45,.02f,.9f),path),translate(V3(0,.03f,-20-22.f*i))*rotY(.07f*(i-1)));
    int warm=glowm(S,hex(0xFFC45A),3.f),teal=glowm(S,hex(0x35E0D0),2.f),pink=glowm(S,hex(0xFF4F9A),2.4f);for(int i=0;i<260;i++){float x=-55+110*rnd(72,i),z=-9-90*rnd(72,i+400);append(m,sphere(.13f+.1f*rnd(72,i+7),i%5==0?teal:i%5==1?pink:warm,8),translate(V3(x,.5f+2.2f*rnd(72,i+9),z)));}}
  put(S,std::move(m));
  uint32_t ca[]={0xC8344A,0x1F8F8A,0x7A2E8A,0xF46036,0x2E86AB},cb[]={0xF4E9D0,0xF2C14E,0xF4E9D0,0xF4E9D0,0xF4E9D0};
  const float T[9][3]={{-14,-30,3.6f},{13,-38,4.2f},{-27,-50,5},{2,-58,4},{28,-62,5.5f},{-8,-74,4.5f},{-36,-24,3},{32,-28,3.2f},{6,-20,2.2f}};
  for(int i=0;i<9;i++)addTent(S,V3(T[i][0],0,T[i][1]),T[i][2],T[i][2]*1.1f,ca[i%5],cb[i%5],B);}
// ===================================================================== T04 gondola
struct T4{ Actor claire,fr; Wheel w; Carousel c; int car; V3 pivot; } g4;
const float WA=-1.22f;
void b4(Scene&S){Bulbs B=bulbMats(S,1.15f),Bf=bulbMats(S,1.6f);farCarnival(S,Bf);g4.c=addCarousel(S,V3(-4,0,-34),5,10,Bf);
  g4.pivot=V3(0,19.25f,0);float R=9;V3 C=g4.pivot-V3(std::cos(WA),std::sin(WA),0)*R;g4.w=addWheel(S,translate(C),R,14,B,0,true);
  // detailed gondola, origin = pivot, floor at y=-2.2
  Mesh M;int body=paint(S,hex(0xD7263D),.45f,.4f),trim=paint(S,hex(0xF4E9D0),.55f),gold=paint(S,hex(0xD9A43A),.3f,.6f),seat=paint(S,hex(0x1F8F8A),.5f,.2f),dk=paint(S,hex(0x2A1A2A),.6f);
  float F=-2.2f;append(M,rbox(V3(.98f,.05f,.64f),.85f,dk,6),translate(V3(0,F-.05f,0)));
  append(M,rbox(V3(.98f,.27f,.045f),.8f,body,8),translate(V3(0,F+.25f,.64f)));append(M,rbox(V3(.045f,.27f,.64f),.8f,body,8),translate(V3(-.98f,F+.25f,0)));append(M,rbox(V3(.045f,.27f,.64f),.8f,body,8),translate(V3(.98f,F+.25f,0)));
  append(M,rbox(V3(.98f,.50f,.05f),.8f,body,8),translate(V3(0,F+.48f,-.64f)));
  append(M,rbox(V3(.90f,.055f,.22f),.8f,seat,6),translate(V3(0,F+.43f,-.35f)));for(int i=-4;i<=4;i++)append(M,rbox(V3(.095f,.25f,.045f),.7f,i%2?seat:trim,6),translate(V3(i*.2f,F+.74f,-.57f)));
  append(M,tube(V3(-.98f,F+.55f,.64f),V3(.98f,F+.55f,.64f),.033f,gold,12));append(M,tube(V3(-.98f,F+1.0f,-.66f),V3(.98f,F+1.0f,-.66f),.033f,gold,12));
  for(int s=-1;s<=1;s+=2){append(M,tube(V3(s*.98f,F+.55f,.64f),V3(s*.98f,F+.55f,-.66f),.033f,gold,12));append(M,tube(V3(s*.98f,F,-.64f),V3(s*.98f,F+1.95f,-.64f),.028f,gold,10));append(M,tube(V3(s*.98f,F+1.95f,-.64f),V3(0,0,0),.028f,dk,8));}
  append(M,torus(.09f,.028f,dk,24),rotX(PI/2));
  for(int i=0;i<15;i++){addBulb(M,B,V3(-.91f+.13f*i,F+.42f,.695f),.022f,i%2?0:3);}for(int i=0;i<13;i++){float u=i/12.f;V3 p=lerp(V3(-.98f,F+1.0f,-.66f),V3(.98f,F+1.0f,-.66f),u);addBulb(M,B,p+V3(0,-.055f,0),.02f,i%3);}
  g4.car=put(S,std::move(M),translate(g4.pivot));
  { // the wheel's inner ring and spokes passing just behind the car
    Mesh W2;V3 hub=C+V3(0,0,-1.35f);int st=paint(S,hex(0x8C3F6A),.5f,.2f),st2=paint(S,hex(0x2EA7A0),.5f,.2f);float Ri=R+.72f;
    for(float rr:{Ri,Ri-.26f})for(int i=0;i<30;i++){float a0=WA-.55f+i*.037f,a1=a0+.037f;append(W2,tube(hub+V3(std::cos(a0),std::sin(a0),0)*rr,hub+V3(std::cos(a1),std::sin(a1),0)*rr,.04f,rr==Ri?st:st2,8));}
    for(int i=0;i<30;i++){float a=WA-.55f+i*.037f;addBulb(W2,B,hub+V3(std::cos(a),std::sin(a),0)*Ri+V3(0,0,.08f),.034f,i%3==0?3:i%3);}
    for(float da:{-.30f,-.02f,.22f}){V3 o(std::cos(WA+da),std::sin(WA+da),0);append(W2,tube(hub+o*(R*.55f),hub+o*Ri,.038f,st,8));for(int k=0;k<7;k++)addBulb(W2,B,hub+o*(Ri-.45f*(k+1))+V3(0,0,.07f),.028f,k%2?0:2);}
    put(S,std::move(W2));}
  g4.claire=addActor(S,C_CLAIRE,1);g4.fr=addActor(S,C_FRIEND,2);
  duskSun(S,V3(.80f,-.30f,-.18f),.9f);
  addLamp(S,K_RIM_WARM,V3(-2.2f,19.2f,-1.6f),1.1f);addLamp(S,K_FILL_COOL,V3(2.0f,19.0f,3.f),1.6f);
  {int i=addLamp(S,K_LAMP,V3(.9f,18.3f,1.7f),.34f);S.lights[i].volume=0;S.lights[i].shadowMap=false;}
  for(V3 p:{V3(-10,8,-32),V3(12,8,-40)}){int i=addLamp(S,K_LAMP,p,9);S.lights[i].volume=.35f;S.lights[i].shadowMap=false;S.lights[i].radius=.8f;}
  duskLook(S);S.env.fog=.006f;S.env.fogHeight=12;S.post.bloom=.24f;S.env.moonDir=normalize(V3(-.45f,.05f,-.9f));S.env.moonCol=hex(0xFFA860)*3.f;
}
void a4(Scene&S,float t){float sw=.055f*std::sin(t*2.9f+.4f),sx2=.022f*std::sin(t*2.1f);
  Xf sway=translate(g4.pivot)*rotZ(sw)*rotX(sx2)*translate(-g4.pivot);S.inst[g4.car].xf=sway*translate(g4.pivot);
  poseWheel(S,g4.w,WA+.05f*t,t);S.inst[g4.w.gond[0]].visible=false; // the hero car is the detailed one
  poseCarousel(S,g4.c,.5f*t,t);
  float F=g4.pivot.y-2.2f;
  // laughing: shoulders shake at ~5 Hz, heads tip back and forward
  auto sit=[&](Actor&a,float x,float yaw,PersonPose&p){p.legL=V3(1.48f,0,.10f);p.legR=V3(1.45f,0,.10f);p.kneeL=1.45f;p.kneeR=1.5f;p.root=rotY(yaw);seatAt(a,p,V3(x,F+.57f,-.28f));p.root=sway*p.root;};
  float sh=std::sin(t*31),sh2=std::sin(t*27+1);
  PersonPose c=idlePose(t,1);float lc=ez(.0f,.35f,t);
  c.spine=V3(-.05f+.035f*sh+.16f*std::sin(t*3.4f),.22f,.03f*sh2+.04f);c.neck=V3(-.10f+.18f*std::sin(t*3.4f+.8f)+.03f*sh,.30f,.12f);c.mouth=(.55f+.25f*std::fabs(std::sin(t*9)))*lc;c.lidL=c.lidR=1;c.brow=.35f;c.breath=.5f+.5f*sh;
  sit(g4.claire,-.36f,.22f,c);
  PersonPose f=idlePose(t,7);f.spine=V3(.04f-.20f*std::sin(t*3.0f+1.5f)+.03f*sh2,-.25f,-.05f+.03f*sh);f.neck=V3(-.15f-.15f*std::sin(t*3.0f+2.f),-.30f,-.08f);f.mouth=.65f+.3f*std::fabs(std::sin(t*8+1));f.lidL=f.lidR=t>.75f&&t<1.2f?1.f:.2f;f.brow=.5f;f.breath=.5f+.5f*sh2;
  sit(g4.fr,.40f,-.30f,f);
  g4.claire.smile=1;g4.fr.smile=1;
  // Claire: hand up to her mouth; friend: points out over the lights
  Xf m=actorJoint(g4.claire,c,"mouth",t);reach(g4.claire,c,'R',m.T+m.Z*.085f+V3(0,-.025f+.01f*sh,0),t,.3f);c.fingersR=.5f;
  reach(g4.claire,c,'L',sway.p(V3(-.62f,F+.60f,.02f)),t,.4f);
  float pt=ez(.25f,.75f,t);V3 rest=sway.p(V3(.55f,F+.68f,.12f)),point=sway.p(V3(1.02f,F+1.22f+.03f*sh2,.25f));reach(g4.fr,f,'L',lerp(rest,point,pt),t,.3f);f.fingersL=.1f;
  reach(g4.fr,f,'R',sway.p(V3(.14f,F+.67f+.035f*std::max(0.f,std::sin(t*13)),.0f)),t,.3f);
  poseActor(S,g4.claire,c,t);poseActor(S,g4.fr,f,t);
  float k=ez(-.2f,1.7f,t);V3 tg=sway.p(V3(0,F+1.10f,-.2f));
  S.cam.pos=V3(lerp(1.15f,.82f,k),F+lerp(1.66f,1.58f,k)+.015f*std::sin(t*2.3f),lerp(3.0f,2.68f,k));S.cam.target=lerp(tg,V3(0,F+1.10f,-.2f),.4f);S.cam.roll=.45f*sw;S.cam.fovY=lerp(31.f,25.f,smooth(-.1f,1.3f,t))*PI/180;
  S.cam.focus=length(sway.p(V3(0,F+1.25f,-.2f))-S.cam.pos);S.cam.aperture=.030f;
}
RegShot r4({"T04",1.5f,b4,a4});
// ===================================================================== T05 ring toss
struct T5{ Actor claire,fr; std::vector<int> rings; std::vector<Walker> crowd; Carousel c; Wheel w; int heldRing; } g5;
void b5(Scene&S){Bulbs B=bulbMats(S,1.f);
  put(S,box(V3(30,.05f,30),paint(S,hex(0x7A5446),.95f)),translate(V3(0,-.05f,6)));
  BoothStyle st;st.w=3.1f;st.h=2.24f;st.back=false;st.prizes=false;st.counter=false;addBooth(S,Xf(),st,B,5);
  // prizes hanging at the booth sides, and the peg table with bottles
  {Mesh m;int wood=paint(S,hex(0x6E3E28),.5f,.3f),felt=paint(S,hex(0x1F6F6A),.9f);append(m,rbox(V3(1.2f,.04f,.42f),.9f,felt,6),translate(V3(0,.62f,-.80f)));append(m,rbox(V3(1.22f,.025f,.02f),.9f,wood,4),translate(V3(0,.66f,-.38f)));append(m,tube(V3(-1.55f,.80f,.02f),V3(1.55f,.80f,.02f),.028f,wood,12));
    static const uint32_t pc[]={0xF15BB5,0x00BBF9,0xF2E044,0x9B5DE5,0xF46036,0x2EC4B6};for(int s=-1;s<=1;s+=2)for(int i=0;i<3;i++){int c=paint(S,hex(pc[(i*2+(s>0))%6]),.9f);V3 p(s*(1.36f-.02f*i),1.98f-.33f*i,-.05f);append(m,sphere(.12f,c,20),translate(p));append(m,sphere(.085f,c,16),translate(p+V3(0,.15f,0)));for(int e=-1;e<=1;e+=2)append(m,sphere(.035f,c,10),translate(p+V3(e*.065f,.22f,0)));}
    put(S,std::move(m));}
  int gm[3]={bottleMesh(S,mkMat(S,remm::paint,hex(0x2E8B57),0,0,.08f,1)),bottleMesh(S,mkMat(S,remm::paint,hex(0xB86B1E),0,0,.08f,1)),bottleMesh(S,mkMat(S,remm::paint,hex(0x2E6FB8),0,0,.08f,1))};
  for(int r=0;r<3;r++)for(int i=0;i<9;i++){float x=-1.0f+i*.25f+(r%2)*.12f;S.add(gm[(i+r)%3],translate(V3(x,.66f,-.56f-.22f*r))*scale(V3(.78f)));}
  int ring=paint(S,hex(0xF2C14E),.3f,.6f),ring2=paint(S,hex(0xD7263D),.3f,.6f);Mesh t1=torus(.085f,.014f,ring,40),t2=torus(.085f,.014f,ring2,40);int a=S.addMesh(t1),b=S.addMesh(t2);
  for(int i=0;i<6;i++)g5.rings.push_back(S.add(i%2?b:a,Xf()));g5.heldRing=S.add(a,Xf());
  // background carnival (bokeh)
  g5.c=addCarousel(S,V3(-4.6f,0,9.5f),3.0f,8,B);g5.w=addWheel(S,translate(V3(6.5f,7.f,20))*rotY(PI),6.5f,12,B,0,true);
  addTent(S,V3(3.8f,0,10),2.2f,2.8f,0xC8344A,0xF4E9D0,B);addTent(S,V3(-10,0,14),3,3.4f,0x7A2E8A,0xF2C14E,B);
  {Mesh m;int pole=paint(S,hex(0x2A1C2A),.8f);for(int i=0;i<4;i++){float z=2.8f+i*2.2f;V3 a(-5.5f,3.1f,z),b(5.5f,2.9f+.3f*(i%2),z+1.0f);stringLights(S,m,B,a,b,.7f,22,.045f,-1,i*2);append(m,tube(V3(a.x,0,a.z),a,.05f,pole,8));append(m,tube(V3(b.x,0,b.z),b,.05f,pole,8));}put(S,std::move(m));}
  for(int i=0;i<7;i++){V3 p(-4.5f+1.5f*i+rnds(8,i)*.4f,0,3.6f+3.5f*rnd(8,i+9));g5.crowd.push_back(addWalker(S,20+i,p,i%2?V3((i%4==1?.9f:-.9f),0,0):V3(0),PI+rnds(8,i+30)));}
  g5.claire=addActor(S,C_CLAIRE,1);g5.fr=addActor(S,C_FRIEND,2);
  duskSun(S,V3(-.70f,-.38f,-.45f),.8f);
  addLamp(S,K_LAMP,V3(-.9f,2.05f,-1.3f),.55f);addLamp(S,K_LAMP,V3(1.1f,1.75f,-.7f),.38f);addLamp(S,K_RIM_WARM,V3(1.6f,2.4f,2.0f),.9f);addLamp(S,K_RIM_COOL,V3(-1.8f,2.2f,1.7f),.8f);
  {int i=addLamp(S,K_LAMP,V3(-4,3.5f,8),1.6f);S.lights[i].shadowMap=false;S.lights[i].volume=.3f;}
  duskLook(S);S.env.fog=.014f;S.post.bloom=.24f;
}
void a5(Scene&S,float t){
  // friend: two wild overhand throws (release at r0, r1)
  const float rel[2]={.34f,1.02f};
  auto friendPose=[&](float u){PersonPose p=idlePose(u,7,1.4f);
    float w=0,f=0;for(float r:rel){w=std::max(w,smooth(r-.36f,r-.14f,u)*(1-smooth(r-.09f,r+.01f,u)));f=std::max(f,smooth(r-.09f,r+.03f,u)*(1-smooth(r+.12f,r+.34f,u)));}
    V3 rest(.7f,0,.25f),wind(2.55f,0,1.25f),fling(1.25f,0,.05f);p.armR=lerp(lerp(rest,wind,w),fling,f);p.elbowR=lerp(lerp(1.3f,1.9f,w),.15f,f);
    p.armL=V3(.6f+.5f*f-.2f*w,0,.35f+.45f*w);p.elbowL=1.1f-.5f*w;p.spine=V3(.04f-.20f*w+.30f*f,-.42f*w+.30f*f,.08f*w);p.neck=V3(.05f+.05f*f,.30f*w-.20f*f,0);
    p.legL=V3(.28f,0,.10f);p.kneeL=.20f+.2f*f;p.legR=V3(-.22f,0,.12f);p.kneeR=.12f;p.mouth=.3f+.55f*std::max(w,f);p.brow=.4f;p.lidL=p.lidR=.1f;p.fingersR=.8f-.7f*f;p.fingersL=1.1f;
    p.root=translate(V3(.46f,0,.58f-.08f*f+.06f*w))*rotY(PI+.10f-.18f*w)*p.root;return p;};
  PersonPose f=friendPose(t);g5.fr.smile=.9f;poseActor(S,g5.fr,f,t);
  Xf gl=actorJoint(g5.fr,f,"gripL",t),gr=actorJoint(g5.fr,f,"gripR",t);
  // rings in flight
  const V3 vel[2]={V3(.55f,1.55f,-3.1f),V3(.95f,2.3f,-2.6f)};
  for(int i=0;i<6;i++){bool on=false;Xf x;int th=i%2;float u=t-rel[th]-(i/2)*.025f;
    if(i<2&&u>0){PersonPose q=friendPose(rel[th]);V3 p0=actorJoint(g5.fr,q,"gripR",rel[th]).T;V3 p=p0+vel[th]*u+V3(0,-4.6f,0)*u*u;if(p.y<.74f&&p.z<-.45f){p.y=.74f;}x=translate(p)*rotY(u*9)*rotX(.35f+.2f*std::sin(u*21))*rotZ(.2f*std::cos(u*17));on=true;}
    if(i>=2){const float pos[4][3]={{-.5f,.76f,-.56f},{.25f,.695f,-.96f},{.62f,.69f,-.54f},{-.2f,.695f,-.78f}};x=translate(V3(pos[i-2][0],pos[i-2][1],pos[i-2][2]))*rotX(i==2?.25f:0.f);on=true;}
    S.inst[g5.rings[i]].visible=on;S.inst[g5.rings[i]].xf=x;}
  S.inst[g5.heldRing].xf=translate(gl.T)*rotX(1.2f);
  // Claire doubled over laughing
  float k=smooth(.0f,.55f,t),sh=std::sin(t*29),sh2=std::sin(t*23+2);
  PersonPose c=idlePose(t,1);c.spine=V3(lerp(.35f,.80f,k)+.09f*std::sin(t*9)+.025f*sh,.20f,.07f*sh2);c.neck=V3(.05f-.78f*k+.10f*std::sin(t*9+1),.34f,.24f);
  c.legL=V3(.30f*k,0,.10f);c.kneeL=.55f*k;c.legR=V3(-.05f,0,.08f);c.kneeR=.35f*k;c.lidL=c.lidR=.93f;c.mouth=.65f+.3f*std::fabs(std::sin(t*9.5f));c.brow=.5f;c.breath=.5f+.5f*sh;
  c.root=translate(V3(-.40f,-.07f*k+.008f*sh,.52f))*rotY(PI-.35f)*c.root;g5.claire.smile=1;
  Xf pv=actorJoint(g5.claire,c,"chest",t);reach(g5.claire,c,'L',pv.T+V3(.0f,-.24f+.012f*sh,-.02f),t,.35f);reach(g5.claire,c,'R',actorJoint(g5.claire,c,"kneeR",t).T+V3(0,.10f+.01f*sh2,-.06f),t,.2f);c.fingersL=.5f;c.fingersR=.3f;
  poseActor(S,g5.claire,c,t);
  poseCarousel(S,g5.c,.9f*t,t);poseWheel(S,g5.w,.2f*t,t);for(auto&w:g5.crowd)poseWalker(S,w,t);
  // handheld medium
  float kk=smooth(-.2f,1.7f,t);V3 hh((noise3(V3(t*2.1f,1,0),1)-.5f)*.05f,(noise3(V3(t*2.4f,2,0),2)-.5f)*.04f,(noise3(V3(t*1.7f,3,0),3)-.5f)*.03f);
  S.cam.pos=V3(-.20f,1.42f,lerp(-2.20f,-1.95f,kk))+hh;S.cam.target=V3(.02f,1.28f,.55f)+hh*1.6f;S.cam.roll=-.035f+.02f*(noise3(V3(t*1.4f,7,0),5)-.5f);S.cam.fovY=34.5f*PI/180;
  S.cam.focus=length(V3(0,1.35f,.40f)-S.cam.pos);S.cam.aperture=.030f;
}
RegShot r5({"T05",1.5f,b5,a5});
// ===================================================================== T06 carousel + whip
struct T6{ Carousel c; std::vector<Walker> crowd; Wheel w; std::vector<int> streak; } g6;
void b6(Scene&S){Bulbs B=bulbMats(S,1.f);put(S,box(V3(40,.05f,40),paint(S,hex(0x7A5446),.95f)),translate(V3(0,-.05f,0)));
  g6.c=addCarousel(S,V3(0,0,0),3.3f,10,B);
  g6.w=addWheel(S,translate(V3(-9,9,-15)),8,14,B,0,true);
  // the things the whip sweeps across (screen right of the carousel)
  uint32_t ca[]={0xD7263D,0x1B998B,0xF46036,0x9B5DE5};
  for(int i=0;i<4;i++){float a=.62f+.42f*i;V3 p(12*std::sin(a),0,7.6f-12*std::cos(a));BoothStyle st;st.colA=ca[i];addBooth(S,translate(p)*rotY(-a),st,B,i+9);}
  addTent(S,V3(6,0,-8),2.6f,3.2f,0xC8344A,0xF4E9D0,B);addTent(S,V3(-9,0,-6),2.8f,3.2f,0x2E86AB,0xF4E9D0,B);
  {Mesh m;int pole=paint(S,hex(0x2A1C2A),.8f);for(int i=0;i<9;i++){float a=-1.0f+.32f*i;V3 p(9.5f*std::sin(a),3.7f,7.6f-9.5f*std::cos(a)),q(9.5f*std::sin(a+.32f),3.7f,7.6f-9.5f*std::cos(a+.32f));append(m,tube(V3(p.x,0,p.z),p,.06f,pole,8));stringLights(S,m,B,p,q,.45f,14,.06f,-1,i);}put(S,std::move(m));}
  for(int i=0;i<10;i++){float a=-.9f+.27f*i;float r=6.0f+2.2f*rnd(9,i);V3 p(r*std::sin(a),0,7.6f-r*std::cos(a));if(length(V3(p.x,0,p.z))<4.3f)p.z-=3.5f;g6.crowd.push_back(addWalker(S,40+i,p,i%3==0?V3(.7f,0,.2f):V3(0),rnds(9,i+20)*1.5f));}
  Mesh st=ellipsoid(V3(1,1,1),glowm(S,hex(0xFFC45A),4),8),st2=ellipsoid(V3(1,1,1),glowm(S,hex(0xFF4F9A),3.5f),8),st3=ellipsoid(V3(1,1,1),glowm(S,hex(0x35E0D0),3),8);int a=S.addMesh(st),b=S.addMesh(st2),c=S.addMesh(st3);
  for(int i=0;i<34;i++){int id=S.add(i%3==0?a:i%3==1?b:c,Xf());S.inst[id].shadow=false;S.inst[id].visible=false;g6.streak.push_back(id);}
  duskSun(S,V3(-.72f,-.34f,-.55f),1.0f);
  addLamp(S,K_RIM_COOL,V3(-4.5f,4,-2.5f),2.2f);addLamp(S,K_FILL_COOL,V3(3,3,8),2.0f);
  {int i=addLamp(S,K_LAMP,V3(1.6f,2.8f,3.4f),1.1f);S.lights[i].volume=.4f;}{int i=addLamp(S,K_LAMP,V3(6,3.2f,0),1.3f);S.lights[i].shadowMap=false;}
  duskLook(S);S.env.fog=.014f;S.post.bloom=.24f;
}
void a6(Scene&S,float t){
  poseCarousel(S,g6.c,2.6f*t+.3f,t);poseWheel(S,g6.w,.25f*t,t);for(auto&w:g6.crowd)poseWalker(S,w,t);
  // camera: slow push on the spinning horses, then an accelerating whip to the right that does not stop
  float u=clampf((t-.46f)/.54f,0,1.1f);float whip=2.25f*u*u*u;float yaw=-.05f+.10f*t+whip;
  V3 pos(.4f-.3f*smooth(0,.6f,t),1.75f,7.9f-.55f*t);S.cam.pos=pos;V3 fwd(std::sin(yaw),-.0f,-std::cos(yaw));S.cam.target=pos+fwd*7.f+V3(0,.12f,0);S.cam.roll=.05f-.02f*t-.09f*u*u;S.cam.fovY=(42+4*u)*PI/180;
  S.cam.focus=4.9f;S.cam.aperture=.020f*(1-u);
  // speed streaks that grow with the pan speed (anime smear; the engine's motion blur is capped)
  float v=smooth(.25f,.95f,u);V3 rt=normalize(V3(std::cos(yaw),0,std::sin(yaw))),up(0,1,0),f=normalize(S.cam.target-pos);
  for(int i=0;i<34;i++){int id=g6.streak[i];S.inst[id].visible=v>.02f;float d=2.2f+2.0f*rnd(66,i);float hh=d*std::tan(S.cam.fovY*.5f);float px=std::fmod(rnd(66,i+40)*2+ (u*(1.6f+rnd(66,i+80))),2.f)-1.f;
    V3 p=pos+f*d+up*(hh*(rnd(66,i+120)*1.9f-.95f))+rt*(px*hh*2.4f);float len=hh*(.10f+.55f*rnd(66,i+160))*v,th=hh*(.0018f+.0034f*rnd(66,i+200))*v;Xf x;x.X=rt*len;x.Y=up*th;x.Z=f*th;x.T=p;S.inst[id].xf=x;}
}
RegShot r6({"T06",1.0f,b6,a6});
}
