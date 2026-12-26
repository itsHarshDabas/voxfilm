// REMENENCE carnival shots T09 T10 T11
#include "carn.h"
using namespace vf;
namespace {
using namespace rem;using namespace carn;
int duskSun(Scene&S,V3 dir,float pw,uint32_t col=0xFF9466){int i=addLamp(S,K_MOON,V3(0),1,dir);S.lights[i].power=hex(col)*(1.6f*pw);S.lights[i].volume=.5f;return i;}
void duskLook(Scene&S){look(S,L_CARNIVAL_DUSK);S.env.stars=.2f;}
int glassBottle(Scene&S,uint32_t c){return mkMat(S,remm::paint,hex(c),0,0,.07f,1);}
// ===================================================================== T09 bottle booth OTS
struct T9{ Actor claire,fr,host; std::vector<Walker> crowd; Wheel w; Carousel c; int rifle,cork,eyes[2],flash; } g9;
void b9(Scene&S){Bulbs B=bulbMats(S,1.f);put(S,box(V3(30,.05f,30),paint(S,hex(0x7A5446),.95f)),translate(V3(0,-.05f,-8)));
  BoothStyle st;st.w=3.3f;st.h=2.42f;st.d=1.7f;st.back=false;st.prizes=false;st.colA=0x1B8C86;addBooth(S,Xf(),st,B,11);
  {Mesh m;int wood=paint(S,hex(0x6E3E28),.5f,.3f);static const uint32_t pc[]={0xF15BB5,0xF2E044,0x9B5DE5,0xF46036,0x00BBF9};
    // two bottle pedestals, left and far right, leaving the view to the midway open
    for(float cx:{-.82f,1.2f}){append(m,rbox(V3(.34f,.025f,.17f),.9f,wood,4),translate(V3(cx,1.02f,-1.2f)));for(int s=-1;s<=1;s+=2)append(m,tube(V3(cx+s*.28f,0,-1.2f),V3(cx+s*.28f,1.0f,-1.2f),.03f,wood,8));}
    for(int i=0;i<3;i++){int c=paint(S,hex(pc[i]),.9f);V3 p(-1.45f,1.95f-.3f*i,-.3f);append(m,sphere(.11f,c,20),translate(p));append(m,sphere(.08f,c,16),translate(p+V3(0,.14f,0)));for(int e=-1;e<=1;e+=2)append(m,sphere(.032f,c,10),translate(p+V3(e*.06f,.21f,0)));}
    put(S,std::move(m));}
  int bm[3]={bottleMesh(S,glassBottle(S,0x2E8B57)),bottleMesh(S,glassBottle(S,0xB86B1E)),bottleMesh(S,glassBottle(S,0x2E6FB8))};
  for(float cx:{-.82f,1.2f})for(int r=0;r<3;r++)for(int i=0;i<4-r;i++)S.add(bm[(i+r)%3],translate(V3(cx+(i-(3-r)*.5f)*.125f,1.045f+r*.315f,-1.2f)));
  // midway beyond the booth
  g9.c=addCarousel(S,V3(-7.5f,0,-15),3.0f,8,B);g9.w=addWheel(S,translate(V3(6,8.5f,-27)),7.5f,12,B,0,true);
  addTent(S,V3(5.5f,0,-14),2.4f,3,0xC8344A,0xF4E9D0,B);addTent(S,V3(-2.5f,0,-19),2.8f,3.4f,0x7A2E8A,0xF2C14E,B);
  {uint32_t ca[]={0xD7263D,0x9B5DE5,0xF46036,0x2E86AB};for(int i=0;i<4;i++){BoothStyle b;b.colA=ca[i];b.prizes=false;float x=i<2?-4.6f:4.8f;float z=-5.5f-4.5f*(i%2);addBooth(S,translate(V3(x,0,z))*rotY(x<0?1.25f:-1.25f),b,B,i+15);}}
  {Mesh m;int pole=paint(S,hex(0x2A1C2A),.8f);for(int i=0;i<4;i++){float z=-4.5f-3.2f*i;V3 a(-3.4f,3.0f,z),b(3.6f,2.9f,z-1.2f);stringLights(S,m,B,a,b,.55f,18,.045f,-1,i*2);append(m,tube(V3(a.x,0,a.z),a,.05f,pole,8));append(m,tube(V3(b.x,0,b.z),b,.05f,pole,8));}put(S,std::move(m));}
  const float W[8][5]={{-2.6f,-5.2f,.8f,0,0},{2.7f,-6.8f,-.7f,0,0},{-3.0f,-9.5f,0,0,.6f},{2.4f,-10.5f,0,0,-1.f},{-3.4f,-12,1.0f,0,0},{3.2f,-13,-.9f,0,0},{.9f,-14.5f,0,0,2.5f},{-1.0f,-13.5f,0,0,.2f}};
  for(int i=0;i<8;i++)g9.crowd.push_back(addWalker(S,60+i,V3(W[i][0],0,W[i][1]),V3(W[i][2],0,W[i][3]),W[i][4]));
  g9.claire=addActor(S,C_CLAIRE,1);g9.fr=addActor(S,C_FRIEND,2);g9.host=addActor(S,C_HOST,1);
  {Mesh m;addRifle(S,m);g9.rifle=put(S,std::move(m));}
  g9.cork=put(S,cylinder(.019f,.05f,paint(S,hex(0xD9B070),.8f),14));
  g9.flash=put(S,sphere(1,glowm(S,hex(0xFFE2A8),3),10));
  {int red=glowm(S,hex(0xFF1020),45);int sm=S.addMesh(sphere(.021f,red,10));for(int i=0;i<2;i++){g9.eyes[i]=S.add(sm,Xf());S.inst[g9.eyes[i]].shadow=false;}}
  duskSun(S,V3(-.72f,-.36f,.22f),.9f);
  addLamp(S,K_LAMP,V3(-.1f,2.1f,-.45f),.40f);addLamp(S,K_RIM_WARM,V3(-1.9f,2.3f,-.9f),.75f);addLamp(S,K_FILL_COOL,V3(1.8f,2.2f,3.0f),1.4f);addLamp(S,K_RIM_COOL,V3(.6f,2.6f,-7.0f),1.2f);
  {int i=addLamp(S,K_LAMP,V3(-1.3f,2.9f,-4.9f),1.3f);S.lights[i].volume=.5f;}
  duskLook(S);S.env.fog=.016f;S.post.bloom=.22f;
}
void a9(Scene&S,float t){
  V3 cam(lerp(.90f,.80f,smooth(0,2,t)),1.71f,lerp(1.85f,1.66f,smooth(0,2,t)));
  V3 target(.03f,1.45f,-1.2f);
  // Claire aims; fires at 1.82 with a short recoil
  float rec=t>1.82f?std::exp(-(t-1.82f)*14)*smooth(1.82f,1.85f,t):0;float br=std::sin(t*2.4f);
  PersonPose c=idlePose(t,1,.3f);c.spine=V3(.14f-.06f*rec,-.10f,-.02f);c.neck=V3(.16f,.08f,-.14f);c.legL=V3(.18f,0,.07f);c.kneeL=.14f;c.legR=V3(-.14f,0,.08f);c.kneeR=.08f;c.lidR=.1f;c.lidL=t>1.25f?.85f:.15f;c.brow=-.35f;c.gazeX=0;c.mouth=0;
  c.root=translate(V3(0,0,.56f+.03f*rec))*rotY(PI-.55f)*c.root;g9.claire.smile=.2f;
  Xf sh=actorJoint(g9.claire,c,"shoulderR",t);V3 aimAt(1.12f,1.50f,-1.2f);V3 dir=normalize(aimAt-sh.T);
  dir=normalize(dir+V3(.004f*br,.008f*std::sin(t*3.1f)*(1-smooth(1.2f,1.6f,t))+.10f*rec,0));
  V3 G=sh.T+dir*(.27f-.06f*rec)+V3(-.05f,-.06f,0);
  reach(g9.claire,c,'R',G,t,.5f);reach(g9.claire,c,'L',G+dir*.24f+V3(0,-.015f,0),t,.2f);c.fingersL=1.0f;c.fingersR=1.2f;poseActor(S,g9.claire,c,t);
  V3 Ga=actorJoint(g9.claire,c,"gripR",t).T;Xf rx;rx.Z=dir;rx.X=normalize(cross(V3(0,1,0),dir));rx.Y=cross(dir,rx.X);rx.T=Ga;S.inst[g9.rifle].xf=rx;
  float ft=t-1.82f;S.inst[g9.cork].visible=ft>0;S.inst[g9.cork].xf=rx*translate(V3(0,.052f,.57f+ft*7.f))*rotX(PI/2);
  S.inst[g9.flash].visible=ft>0&&ft<.09f;float fr=.05f*(1-ft/.09f);S.inst[g9.flash].xf=translate(rx.p(V3(0,.052f,.60f)))*scale(V3(fr));
  // friend cheering beside her: fist pumps
  float pump=.5f+.5f*std::sin(t*8.5f);
  PersonPose f=idlePose(t,7,1.5f);f.spine=V3(.10f+.08f*pump,.0f,.0f);f.neck=V3(-.05f-.10f*pump,-.15f,-.05f);f.armR=V3(2.35f+.35f*pump,0,.55f);f.elbowR=1.25f-.7f*pump;f.fingersR=1.4f;f.armL=V3(.55f,0,.15f);f.elbowL=1.6f-.2f*pump;f.fingersL=1.3f;
  f.kneeL=.10f+.12f*pump;f.kneeR=.14f*pump;f.mouth=.55f+.35f*pump;f.brow=.6f;f.lidL=f.lidR=.1f;f.gazeX=.3f;
  f.root=translate(V3(-.80f,-.02f*pump,.12f))*rotY(1.45f)*f.root;g9.fr.smile=1;poseActor(S,g9.fr,f,t);
  // the man: walking slowly through the crowd, head turning to her; two red pinpoints
  float hs=.5f;PersonPose h=walkPose(t*hs/(walkStride(.7f)*1.03f),.7f,t,5);float hz=-5.7f+.22f*t;V3 hp(-.92f+.24f*t,0,hz);
  float turn=smooth(.5f,1.3f,t);h.armL=V3(.03f,0,.07f);h.armR=V3(.03f,0,.07f);h.elbowL=h.elbowR=.1f;h.fingersL=1.1f;h.neck=V3(.10f,lerp(-.3f,-.2f,turn),0);h.lidL=h.lidR=0;h.brow=-.6f;
  h.root=translate(hp)*rotY(.40f)*h.root;g9.host.pupil=.3f;g9.host.smile=.7f*turn;g9.host.wide=.5f*turn;poseActor(S,g9.host,h,t,1);
  const char*en[2]={"eyeL","eyeR"};for(int i=0;i<2;i++){Xf e=actorJoint(g9.host,h,en[i],t);S.inst[g9.eyes[i]].xf=translate(e.T+e.Z*.012f);}
  for(auto&w:g9.crowd)poseWalker(S,w,t);poseCarousel(S,g9.c,.8f*t,t);poseWheel(S,g9.w,.18f*t,t);
  // rack focus: her rifle -> the man
  float rk=smooth(.78f,1.22f,t)-smooth(1.62f,1.80f,t);
  Xf eh=actorJoint(g9.host,h,"eyes",t);float near=length(rx.p(V3(0,.05f,.25f))-cam),far=length(eh.T-cam);
  S.cam.pos=cam;S.cam.target=lerp(target,V3(-.12f,1.48f,-1.2f),rk);S.cam.fovY=lerp(37.f,31.f,smooth(.75f,1.75f,t))*PI/180;S.cam.focus=1/lerp(1/near,1/far,rk);S.cam.aperture=lerp(.016f,.040f,rk);S.cam.roll=.012f;
}
RegShot r9({"T09",2.0f,b9,a9});
// ===================================================================== T10 bottle shatter
struct T10{ int bottle,cork; std::vector<int> wedge; std::vector<V3> wc,wv,ws; Shards sh,sh2; std::vector<int> glint; int flash; Wheel w; } g10;
const float HIT=.30f;
void b10(Scene&S){Bulbs B=bulbMats(S,1.0f);
  int wood=paint(S,hex(0x7A4630),.35f,.5f),dk=paint(S,hex(0x2A1622),.8f);
  {Mesh m;append(m,rbox(V3(1.0f,.03f,.16f),.9f,wood,6),translate(V3(0,-.03f,0)));for(int i=0;i<12;i++)append(m,rbox(V3(.002f,.004f,.16f),.5f,dk,3),translate(V3(-.9f+i*.165f,.001f,0)));put(S,std::move(m));}
  int green=glassBottle(S,0x1F9A62);g10.bottle=S.add(bottleMesh(S,green),Xf());
  int am=bottleMesh(S,glassBottle(S,0xC07820)),bl=bottleMesh(S,glassBottle(S,0x2E6FB8));
  S.add(am,translate(V3(-.20f,0,-.04f)));S.add(bl,translate(V3(.21f,0,-.06f)));S.add(bl,translate(V3(-.40f,0,.0f)));S.add(am,translate(V3(.42f,0,-.02f)));
  // label bands
  {int lab=paint(S,hex(0xF4E9D0),.7f);Mesh t=lathe({{.0562f,.06f,0},{.0562f,.12f,0}},lab,36);int tm=S.addMesh(t);for(V3 p:{V3(-.20f,0,-.04f),V3(.21f,0,-.06f),V3(-.40f,0,0),V3(.42f,0,-.02f)})S.add(tm,translate(p));}
  // bottle wedges: the lathe profile cut into angular and vertical pieces
  const float pr[][2]={{.050f,.002f},{.055f,.012f},{.055f,.09f},{.055f,.17f},{.048f,.20f},{.024f,.235f},{.019f,.25f},{.019f,.29f},{.025f,.31f}};
  const int cuts[]={0,2,3,5,8};
  for(int v=0;v<4;v++){int na=v==3?3:7;for(int a=0;a<na;a++){Mesh m;const int J=4;int i0=cuts[v],i1=cuts[v+1];float a0=2*PI*(a+.4f*v)/na,a1=2*PI*(a+1+.4f*v)/na;
      V3 c(0);for(int layer=0;layer<2;layer++){uint32_t o=m.P.size();for(int i=i0;i<=i1;i++){float jag=(i==i0||i==i1)?.012f:0;for(int j=0;j<=J;j++){float aa=a0+(a1-a0)*j/J;float r=pr[i][0]-(layer?.004f:0);m.P.push_back(V3(r*std::cos(aa),pr[i][1]+jag*rnds(v*31+i*7,j),r*std::sin(aa)));}}
          for(int i=0;i<i1-i0;i++)for(int j=0;j<J;j++){uint32_t p=o+i*(J+1)+j,q=p+J+1;if(!layer){for(uint32_t x:{p,q,q+1,p,q+1,p+1})m.I.push_back(x);}else{for(uint32_t x:{p,q+1,q,p,p+1,q+1})m.I.push_back(x);}m.M.insert(m.M.end(),2,uint16_t(green));}}
      for(auto&p:m.P)c+=p;c=c/(float)m.P.size();for(auto&p:m.P)p=p-c;smoothNormals(m);
      g10.wedge.push_back(put(S,std::move(m),translate(c)));g10.wc.push_back(c);
      V3 out=normalize(V3(c.x,0,c.z)+V3(1e-4f,0,0));uint32_t k=g10.wedge.size();
      g10.wv.push_back(out*(.8f+1.3f*rnd(5,k))+V3(.9f*rnd(5,k+30),.3f+1.6f*(c.y-.08f)*4+1.1f*rnd(5,k+60)-.5f,-.9f*rnd(5,k+90)));g10.ws.push_back(V3(rnds(5,k+1),rnds(5,k+2),rnds(5,k+3))*14.f);}}
  g10.sh=addShards(S,44,V3(0,.13f,0),.022f,0,7);g10.sh2=addShards(S,70,V3(0,.13f,0),.009f,0,19);
  for(auto id:g10.sh2.s)S.inst[id].shadow=false;
  {int w=glowm(S,hex(0xD8FFF0),9);int sm=S.addMesh(sphere(.0022f,w,8));for(int i=0;i<90;i++){g10.glint.push_back(S.add(sm,Xf()));S.inst[g10.glint[i]].shadow=false;}}
  g10.cork=put(S,cylinder(.016f,.042f,paint(S,hex(0xD9A868),.8f),18));
  g10.flash=put(S,sphere(1,glowm(S,hex(0xFFF4DA),5),12));
  // background: booth cloth far behind and strings of bulbs for bokeh
  {Mesh m;int a=paint(S,hex(0x5A1A3A),.9f),b=paint(S,hex(0x2A1640),.9f);for(int i=0;i<24;i++)append(m,box(V3(.16f,.75f,.02f),i%2?a:b),translate(V3(-3.7f+.32f*i,-.3f,-2.6f)));
    for(int i=0;i<5;i++){float y=.60f-.17f*i,z=-1.7f-.28f*((i*3)%5);stringLights(S,m,B,V3(-2.2f,y+.05f*(i%2),z),V3(2.2f,y,z-.3f),.11f,17,.017f,-1,i*3);}
    for(int i=0;i<34;i++)addBulb(m,B,V3(-3+6*rnd(13,i),.45f+.9f*rnd(13,i+50),-4.f-2*rnd(13,i+70)),.026f,i%4);put(S,std::move(m));}
  duskSun(S,V3(-.65f,-.45f,-.45f),1.0f);
  addLamp(S,K_LAMP,V3(.75f,.55f,.55f),.10f);addLamp(S,K_RIM_WARM,V3(.7f,.45f,-.55f),.16f);addLamp(S,K_RIM_COOL,V3(-.8f,.35f,-.45f),.16f);
  duskLook(S);S.env.fog=.006f;S.post.bloom=.20f;S.cel.lineNear=1;S.cel.detail=.004f;S.cel.line=3.0f;
}
void a10(Scene&S,float t){
  float dt=t-HIT;float ts=dt>0?dt*(.34f*std::exp(-dt*4.f)+.115f):0; // hard impact, then ramps into slow motion
  bool broke=dt>=0;S.inst[g10.bottle].visible=!broke;
  V3 hit(-.012f,.135f,.055f),from(-.34f,.19f,.40f);
  if(!broke){float k=clampf((t-.02f)/(HIT-.02f),0,1);S.inst[g10.cork].xf=translate(lerp(from,hit,k))*frameYZ(normalize(hit-from),V3(0,1,0),V3(0));S.inst[g10.cork].visible=t>.02f;}
  else{V3 p=hit+V3(.55f,.7f,.75f)*ts+V3(0,-4.9f,0)*ts*ts;S.inst[g10.cork].xf=translate(p)*rotZ(ts*30)*rotX(ts*22);S.inst[g10.cork].visible=true;}
  for(size_t i=0;i<g10.wedge.size();i++){int id=g10.wedge[i];S.inst[id].visible=broke;V3 c=g10.wc[i],v=g10.wv[i];V3 p=c+v*ts+V3(0,-4.9f,0)*ts*ts;if(p.y<.008f&&p.z>-.15f&&p.z<.15f)p.y=.008f;V3 sp=g10.ws[i]*ts;
    S.inst[id].xf=translate(p)*rotY(sp.y)*rotX(sp.x)*rotZ(sp.z);}
  poseShards(S,g10.sh,broke?ts:-1,-.001f,1);poseShards(S,g10.sh2,broke?ts*1.35f:-1,-.5f,1);
  for(int i=0;i<90;i++){int id=g10.glint[i];V3 d=normalize(V3(rnds(31,i),rnds(31,i+100)*.8f+.25f,rnds(31,i+200)));float sp=.5f+2.4f*rnd(31,i+300);S.inst[id].visible=broke;
    V3 p=V3(0,.14f,.01f)+d*(sp*ts)+V3(0,-4.9f,0)*ts*ts;float tw=.4f+.6f*std::fabs(std::sin(dt*14+i));S.inst[id].xf=translate(p)*scale(V3(tw*(dt>0?1:0)+.001f));}
  S.inst[g10.flash].visible=dt>=0&&dt<.085f;S.inst[g10.flash].xf=translate(hit+V3(0,0,.01f))*scale(V3(.038f*(1-dt/.085f),.012f*(1-dt/.085f),.01f));
  float k=smooth(-.2f,1.6f,t);float sk=dt>0?std::exp(-dt*9)*.008f:0;V3 shk(std::sin(dt*95)*sk,std::cos(dt*77)*sk,0);
  V3 tg(0,.142f,0);S.cam.pos=V3(lerp(.13f,.05f,k),lerp(.20f,.215f,k),lerp(.80f,.66f,k))+shk;S.cam.target=tg+shk;S.cam.fovY=31*PI/180;S.cam.roll=-.05f+.03f*k;
  S.cam.focus=length(tg-S.cam.pos);S.cam.aperture=.011f;
}
RegShot r10({"T10",1.5f,b10,a10});
// ===================================================================== T11 the cap falls
struct T11{ int cap; std::vector<Walker> crowd; std::vector<V3> run; std::vector<int> ripple; Drops drops,drops2; V3 capC; Wheel w; } g11;
const float LAND=1.02f;
void b11(Scene&S){Bulbs B=bulbMats(S,1.25f);
  int dirt=paint(S,hex(0x4A3038),.9f),peb=paint(S,hex(0x6A4A48),.85f),straw=paint(S,hex(0xA8834A),.8f);
  put(S,box(V3(20,.05f,20),dirt),translate(V3(0,-.05f,-6)));
  {Mesh p=ellipsoid(V3(1,.6f,1),peb,10);int pm=S.addMesh(p);int sm=S.addMesh(box(V3(.04f,.0015f,.003f),straw));int tk=S.addMesh(box(V3(.045f,.0012f,.026f),paint(S,hex(0xD84A5A),.7f))),tk2=S.addMesh(box(V3(.045f,.0012f,.026f),paint(S,hex(0x2EC4B6),.7f)));
    for(int i=0;i<320;i++){float x=-2.2f+4.4f*rnd(17,i),z=-2.8f+3.9f*rnd(17,i+900);if(x*x/.36f+(z-.12f)*(z-.12f)/.55f<1)continue;S.add(pm,translate(V3(x,.002f,z))*scale(V3(.006f+.016f*rnd(17,i+50))));}
    for(int i=0;i<60;i++){float x=-2+4*rnd(18,i),z=-2.5f+3.5f*rnd(18,i+900);if(x*x/.36f+(z-.12f)*(z-.12f)/.55f<1)continue;S.add(sm,translate(V3(x,.004f,z))*rotY(rnd(18,i+5)*6));}
    const float tk_[5][2]={{-.78f,.05f},{.82f,-.22f},{.66f,.42f},{-.9f,-.8f},{.2f,-1.25f}};for(int i=0;i<5;i++)S.add(i%2?tk2:tk,translate(V3(tk_[i][0],.004f,tk_[i][1]))*rotY(i*1.7f));}
  // the pool: dark red, mirror glossy, irregular
  addMirrorPool(S);
  g11.cap=addCapProp(S);
  {int ring=mkMat(S,remm::blood,hex(0x8A0F18),0,0,.06f);for(int i=0;i<3;i++){g11.ripple.push_back(S.add(S.addMesh(torus(1,.018f,ring,96)),Xf()));S.inst[g11.ripple[i]].shadow=false;}}
  g11.drops=addDrops(S,34,V3(0,.04f,.02f),V3(0,1,0),1.35f,.85f,hex(0x8A0F18));g11.drops2=addDrops(S,20,V3(0,.03f,.05f),V3(0,1,.15f),.8f,1.4f,hex(0x8A0F18),23);
  // crowd standing around the spot, then scattering
  const float W[11][4]={{-.75f,-1.5f,-1,-.3f},{.85f,-1.7f,1,-.2f},{-.2f,-2.6f,-.6f,-1},{.35f,-3.2f,.3f,-1},{-1.6f,-2.4f,-1,0},{1.55f,-2.9f,1,-.1f},{-1.05f,-4.0f,-1,-.4f},{1.0f,-4.3f,.7f,-.8f},{-2.3f,-1.4f,-1,-.3f},{2.4f,-1.8f,1,-.4f},{.0f,-4.8f,-.2f,-1}};
  for(int i=0;i<11;i++){g11.crowd.push_back(addWalker(S,80+i*3,V3(W[i][0],0,W[i][1]),V3(0),std::atan2(-W[i][0],-W[i][1])));g11.run.push_back(normalize(V3(W[i][2],0,W[i][3])));}
  // booths and strings behind (their bulbs reflect in the pool)
  {uint32_t ca[]={0xD7263D,0x1B998B,0x9B5DE5};const float P[3][3]={{-3.4f,-5.6f,.4f},{0,-7.2f,0},{3.4f,-5.6f,-.4f}};for(int i=0;i<3;i++){BoothStyle b;b.colA=ca[i];b.prizes=false;b.h=2.0f;addBooth(S,translate(V3(P[i][0],0,P[i][1]))*rotY(P[i][2]),b,B,i+30);}}
  {Mesh m;for(int i=0;i<4;i++){float z=-1.6f-1.25f*i;stringLights(S,m,B,V3(-2.4f,1.45f+.2f*i,z),V3(2.4f,1.40f+.22f*i,z-.5f),.28f,13,.036f,-1,i*2);}
    for(int s=-1;s<=1;s+=2)for(int i=0;i<3;i++)append(m,tube(V3(s*2.4f,0,-1.6f-2.0f*i),V3(s*2.4f,2.3f,-1.6f-2.0f*i),.05f,dirt,8));put(S,std::move(m));}
  duskSun(S,V3(.72f,-.42f,.20f),.85f);
  addLamp(S,K_LAMP,V3(-.85f,1.35f,.55f),.22f);addLamp(S,K_RIM_WARM,V3(1.0f,.85f,-.95f),.40f);addLamp(S,K_RIM_COOL,V3(-1.2f,.7f,-.7f),.30f);
  {int i=addLamp(S,K_LAMP,V3(.4f,2.7f,-4.2f),1.6f);S.lights[i].volume=.6f;}
  duskLook(S);S.env.fog=.022f;S.post.bloom=.24f;S.cel.lineNear=1.5f;S.cel.detail=.008f;S.cel.gi=.9f;S.post.vignette=.45f;
}
void a11(Scene&S,float t){
  // cap: slow-motion fall, tumbling; lands, rocks and settles
  float k=clampf(t/LAND,0,1);float y=lerp(.78f,.052f,std::pow(k,1.25f));float after=std::max(0.f,t-LAND);
  y+=after>0?.028f*std::fabs(std::sin(after*11))*std::exp(-after*7):0;
  float left=1-k;float spin=-2.2f+(-5.2f)*left*left-1.0f*left;float tiltx=1.9f*left*std::cos(left*3.2f)+(after>0?.16f*std::exp(-after*5)*std::sin(after*14):0)-.06f;float tiltz=1.2f*std::sin(left*5.f)*left+.10f+(after>0?.12f*std::exp(-after*5)*std::cos(after*12):0)-.0f;
  V3 p(lerp(-.16f,0,k),y,lerp(.0f,.02f,k));S.inst[g11.cap].xf=translate(p)*rotX(tiltx)*rotZ(tiltz)*rotY(spin)*scale(V3(1.12f))*translate(V3(0,-.075f,.022f));
  // splash and ripples
  float a=t-LAND;poseDrops(S,g11.drops,a>0?a*.42f:-1,.012f);poseDrops(S,g11.drops2,a>0?a*.5f:-1,.012f);
  for(auto*D:{&g11.drops,&g11.drops2})for(int id:D->d){Xf&x=S.inst[id].xf;x.X=x.X*.55f;x.Y=x.Y*.55f;x.Z=x.Z*.55f;}
  for(int i=0;i<3;i++){float u=a-i*.14f;int id=g11.ripple[i];S.inst[id].visible=u>0&&u<.8f;float r=.11f+.55f*(1-std::exp(-u*2.6f));float h=.55f*(1-clampf(u/.8f,0,1));S.inst[id].xf=translate(V3(0,.012f,.02f))*scale(V3(r,std::max(.02f,h*r*1.0f),r*1.05f));}
  // legs scatter
  for(size_t i=0;i<g11.crowd.size();i++){Walker&w=g11.crowd[i];float st=.22f+.035f*((i*5)%7);float u=std::max(0.f,t-st);
    PersonPose q=idlePose(t,w.seed);float go=smooth(0,.28f,u);V3 dir=g11.run[i];float dist=(1.25f+.18f*(i%5))*std::max(0.f,u-.10f)+.3f*u*u;
    if(go>0){PersonPose r=runPose(dist/runStride(.8f)+w.phase,.8f,t,w.seed);q=lerpPose(q,r,go);}
    float yaw0=std::atan2(-w.p0.x,-w.p0.z),yaw1=std::atan2(dir.x,dir.z);float d=yaw1-yaw0;while(d>PI)d-=2*PI;while(d<-PI)d+=2*PI;
    q.root=translate(w.p0+dir*dist)*rotY(yaw0+d*smooth(0,.3f,u))*q.root;poseActor(S,w.a,q,t);}
  float kk=smooth(-.2f,1.9f,t);
  S.cam.pos=V3(lerp(.10f,.02f,kk),lerp(.30f,.265f,kk),lerp(1.42f,1.18f,kk));S.cam.target=V3(0,lerp(.22f,.135f,smooth(0,1.1f,t)),0);S.cam.fovY=38*PI/180;S.cam.roll=.045f-.02f*kk;
  S.cam.focus=length(V3(0,.08f,0)-S.cam.pos);S.cam.aperture=.014f;
}
RegShot r11({"T11",1.75f,b11,a11});
}
