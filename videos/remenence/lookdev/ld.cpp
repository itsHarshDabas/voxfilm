// LOOKDEV test shots: LD_CAST (lineup), LD_FACE (close-up), LD_LOOKS_* (looks), LD_DEMONS, LD_FX
#include "rem_int.h"
using namespace vf;
namespace {
using namespace rem;
std::vector<Actor> cast;
int ground=-1;
void stage(Scene&S,V3 col=V3(.35f,.33f,.36f)){int g=mkMat(S,remm::paint,col,0,0,.9f);ground=S.add(S.addMesh(cylinder(14,.02f,g,64)),translate(V3(0,-.02f,0)));
  int w=mkMat(S,remm::paint,V3(.28f,.30f,.36f),0,0,.9f);S.add(S.addMesh(box(V3(14,5,.1f),w)),translate(V3(0,5,-4)));}
PersonPose idle(float x,float yaw,float t,float ph=0){PersonPose p;p.root=translate(V3(x,0,0))*rotY(yaw);p.lidL=p.lidR=.12f;p.armL=V3(.05f,0,.12f);p.armR=V3(.05f,0,.12f);p.elbowL=p.elbowR=.25f;
  p.breath=.5f+.5f*std::sin(t*2+ph);p.neck=V3(.05f,.0f,0);p.legL=V3(0,0,.04f);p.legR=V3(0,0,.04f);p.mouth=0;return p;}
void castB(Scene&S){stage(S);Cast cs[]={C_CLAIRE,C_FRIEND,C_HOST,C_HOST_SOAKED,C_GRANDMA,C_OFFICER1,C_OFFICER2,C_CLAIRE_TORN,C_CROWD,C_CROWD};
  for(int i=0;i<10;i++)cast.push_back(addActor(S,cs[i],i+1));
  addLamp(S,K_MOON,V3(0),1.6f,V3(-.45f,-.6f,-.65f));addLamp(S,K_FILL_COOL,V3(-4,3,6),3.f);addLamp(S,K_RIM_WARM,V3(3,3,-3),4.f);
  look(S,L_HOME_NIGHT);S.env.fog=.004f;S.env.zenith=V3(.05f,.06f,.09f);S.env.horizon=V3(.08f,.08f,.1f);S.cel.shadow=V3(.16f,.17f,.26f);}
void castA(Scene&S,float t){for(int i=0;i<(int)cast.size();i++){PersonPose p=idle((i-4.5f)*.78f,.0f,t,i);if(i==6){p.armL=V3(1.2f,0,.1f);p.elbowL=.3f;}if(i==5){p.armR=V3(1.1f,.2f,.1f);p.elbowR=.4f;cast[i].show[X_PISTOL]=true;}
    if(i==4){p.armR=V3(.9f,0,.15f);p.elbowR=1.4f;p.spine.x=.12f;}poseActor(S,cast[i],p,t,i==3?1.f:0.f);}
  float cx=getenv("CX")?atof(getenv("CX")):0.f,cz=getenv("CZ")?atof(getenv("CZ")):9.2f;S.cam.pos=V3(cx,1.25f,cz);S.cam.target=V3(cx,.95f,0);S.cam.fovY=38*PI/180;}
RegShot r1({"LD_CAST",2,castB,castA});
// close-up of a face; FACE_I env picks the actor
int faceI=0;
void faceB(Scene&S){stage(S);Cast cs[]={C_CLAIRE,C_FRIEND,C_HOST,C_GRANDMA,C_OFFICER1,C_CLAIRE_TORN,C_HOST_SOAKED,C_OFFICER2};const char*e=getenv("FACE");faceI=e?atoi(e):0;cast.push_back(addActor(S,cs[faceI%8],1));
  if(getenv("DARK")){addLamp(S,K_MOON,V3(0),.5f,V3(.5f,-.45f,.3f));look(S,L_WOODS_NIGHT);return;}
  addLamp(S,K_MOON,V3(0),1.4f,V3(-.5f,-.45f,-.75f));addLamp(S,K_FILL_COOL,V3(-3,2,4),2.f);addLamp(S,K_RIM_WARM,V3(2.5f,2.5f,-2),3.f);
  look(S,L_HOME_NIGHT);S.env.fog=.002f;S.env.zenith=V3(.05f,.06f,.09f);S.env.horizon=V3(.08f,.08f,.1f);S.cel.shadow=V3(.16f,.17f,.26f);}
void faceA(Scene&S,float t){PersonPose p=idle(0,.35f*std::sin(t*.8f),t);p.lidL=p.lidR=t>1.4f&&t<1.55f?1.f:.1f;p.gazeX=.4f*std::sin(t*1.3f);p.mouth=std::max(0.f,std::sin(t*3))*.6f;
  float red=getenv("RED")?atof(getenv("RED")):0.f;cast[0].smile=.4f;if(getenv("PUPIL"))cast[0].pupil=atof(getenv("PUPIL"));if(getenv("STILL")){p.lidL=p.lidR=.12f;p.gazeX=.1f;p.mouth=0;p.root=Xf();}poseActor(S,cast[0],p,t,red);Xf e=actorJoint(cast[0],p,"eyes",t);
  float zoom=getenv("ZOOM")?atof(getenv("ZOOM")):1.f;S.cam.target=e.T-V3(0,.03f,0);S.cam.pos=e.T+V3(.25f,.05f,1.1f)*zoom;S.cam.fovY=30*PI/180;S.cam.aperture=.004f;}
RegShot r2({"LD_FACE",2,faceB,faceA});
}
namespace {
using namespace rem;
std::vector<Demon> dem;
MonsterPose dpose(DemonKind k,float x,float t){MonsterPose p;Xf R=translate(V3(x,0,0));p.root=R;p.breath=.5f+.5f*std::sin(t*1.5f);
  if(k==D_ASTREK){p.spine=V3(.12f,0,0);p.neck=V3(.15f,0,0);p.head=V3(-.15f,0,0);p.handL=V3(x+.55f,1.15f,.25f);p.handR=V3(x-.75f,1.6f,.55f);p.handLdir=V3(.1f,-1,.1f);p.handRdir=V3(-.3f,-.3f,1);p.handLup=V3(1,0,0);p.handRup=V3(0,1,0);p.curlL=.15f;p.curlR=.35f;p.grin=1;p.jaw=.15f;}
  else if(k==D_BIG){p.height=.42f;p.spine=V3(.35f,0,0);p.neck=V3(-.05f,0,0);p.head=V3(-.25f,0,0);p.footL=V3(.55f,0,.95f);p.footR=V3(-.55f,0,.95f);p.handL=V3(x+.62f,1.05f,.85f);p.handR=V3(x-.62f,1.05f,.85f);p.handLdir=V3(0,-.3f,1);p.handRdir=V3(0,-.3f,1);p.handLup=V3(0,1,0);p.handRup=V3(0,1,0);p.curlL=p.curlR=.6f;p.grin=.8f;p.jaw=.2f;p.kneeL=V3(.2f,.5f,1);p.kneeR=V3(-.2f,.5f,1);}
  else{p.height=.78f;p.spine=V3(.9f,0,0);p.neck=V3(-.35f,0,0);p.head=V3(-.55f,0,0);p.handL=V3(x+.55f,.75f,.9f);p.handR=V3(x-.45f,1.25f,1.0f);p.handLdir=V3(0,-.6f,1);p.handRdir=V3(0,.2f,1);p.handLup=V3(0,1,0);p.handRup=V3(0,1,0);p.curlL=.55f;p.curlR=.35f;p.grin=1;p.jaw=.7f;p.footL=V3(.4f,0,.25f);p.footR=V3(-.35f,0,-.3f);}
  return p;}
void demB(Scene&S){stage(S,V3(.10f,.06f,.07f));dem.push_back(addDemon(S,D_ASTREK));dem.push_back(addDemon(S,D_BIG));dem.push_back(addDemon(S,D_MONSTER_CLAIRE));
  int th=mkMat(S,remm::paint,hex(0x2A0F1E),0,0,.7f);S.add(S.addMesh(rbox(V3(.75f,.32f,.6f),.6f,th,6)),translate(V3(0,.32f,-.55f)));
  addLamp(S,K_CANDLE,V3(-1.2f,1.1f,1.6f),2.5f);addLamp(S,K_RIM_COOL,V3(0,3.5f,-3),3.f);addLamp(S,K_FILL_COOL,V3(0,3,6),.6f);look(S,L_UNDERWORLD);}
void demA(Scene&S,float t){float xs[3]={-2.4f,0,2.4f};float ang=getenv("ANG")?atof(getenv("ANG")):0.f;S.cam.pos=V3(7.8f*std::sin(ang),1.9f,7.8f*std::cos(ang));S.cam.target=V3(0,1.45f,0);S.cam.fovY=44*PI/180;for(int i=0;i<3;i++)poseDemon(S,dem[i],dpose(dem[i].kind,xs[i],t),t,1);}
RegShot r3({"LD_DEMONS",2,demB,demA});
Tendrils tdr;InkPour pour;Embers emb;Pillar pil;Shards shg,shc;Drops drp;int pool=-1;
void fxB(Scene&S){stage(S,V3(.08f,.09f,.11f));tdr=addTendrils(S,6,20,hex(0x3B1A5A));pour=addInkPour(S,V3(-1.2f,0,0),1.0f,hex(0x3B1A5A),60);emb=addEmbers(S,120,V3(1.0f,0,-1.0f),V3(3.4f,3.5f,1.0f));
  pil=addPillar(S,V3(2.2f,0,-.3f),.55f,6,hex(0xC1121F));shg=addShards(S,30,V3(-3.0f,1.0f,1.2f),.05f,0);shc=addShards(S,24,V3(-.2f,.8f,1.6f),.04f,1);drp=addDrops(S,20,V3(.6f,1.2f,1.4f),V3(.3f,1,.2f),2.5f,.5f,hex(0x8A0F18));pool=addPool(S,V3(.9f,.001f,1.6f),.45f,hex(0x6A0C14));
  addLamp(S,K_MOON,V3(0),1.f,V3(-.3f,-.6f,-.7f));addLamp(S,K_FILL_COOL,V3(0,3,6),.8f);look(S,L_WOODS_NIGHT);}
void fxA(Scene&S,float t){S.cam.pos=V3(0,1.6f,7.5f);S.cam.target=V3(0,1.1f,0);S.cam.fovY=48*PI/180;
  poseTendrils(S,tdr,[&](int i,float u,V3&p,float&r){float a=i*1.05f;V3 b(-3.2f+.15f*i,0,-.6f);p=b+V3(std::sin(u*3+t+a)*.4f,u*2.6f,std::cos(u*2+a)*.4f);r=.07f*(1-u*.8f);},std::fmod(t*.6f,1.2f));
  poseInkPour(S,pour,.4f+.6f*smooth(0,2,t),t);poseEmbers(S,emb,t,1);posePillar(S,pil,smooth(0,1.5f,t),t);poseShards(S,shg,t-.3f,0,.4f);poseShards(S,shc,t-.6f,0,.6f);poseDrops(S,drp,std::fmod(t,1.2f)*.6f,0);}
RegShot r4({"LD_FX",2,fxB,fxA});
}
namespace {
using namespace rem;
int lookI=0;std::vector<Actor> la;std::vector<int> lamps;Embers lemb;int sR=-1,sB=-1;
void looksB(Scene&S){const char*e=getenv("LOOK");lookI=e?atoi(e):3;Look L=(Look)lookI;
  V3 gcol=L==L_WOODS_NIGHT?V3(.10f,.13f,.10f):L==L_CARNIVAL_DUSK?V3(.30f,.24f,.20f):L==L_STREET_SODIUM?V3(.16f,.17f,.17f):L==L_UNDERWORLD?V3(.12f,.05f,.06f):V3(.22f,.2f,.2f);
  int g=mkMat(S,remm::paint,gcol,0,0,.9f);S.add(S.addMesh(box(V3(20,.05f,20),g)),translate(V3(0,-.05f,0)));
  int tr=mkMat(S,remm::paint,L==L_WOODS_NIGHT?V3(.08f,.07f,.07f):V3(.25f,.22f,.24f),0,0,.9f);
  if(L==L_WOODS_NIGHT){for(int i=0;i<14;i++){float x=(rnd(5,i)-.5f)*12,z=-1-rnd(5,i+30)*10;S.add(S.addMesh(cylinder(.18f+.15f*rnd(5,i+60),9,tr,16)),translate(V3(x,0,z)));}}
  else if(L==L_UNDERWORLD||L==L_HOME_NIGHT||L==L_PREMONITION){S.add(S.addMesh(box(V3(6,3,.1f),tr)),translate(V3(0,3,-2.5f)));S.add(S.addMesh(box(V3(.1f,3,6),tr)),translate(V3(-3.5f,3,0)));
    int tb=mkMat(S,remm::paint,hex(0x3A2418),0,0,.6f);S.add(S.addMesh(rbox(V3(.8f,.04f,.45f),.9f,tb,6)),translate(V3(1.3f,.75f,-.8f)));}
  else {S.add(S.addMesh(box(V3(8,2.5f,.1f),tr)),translate(V3(0,2.5f,-4)));int pole=mkMat(S,remm::paint,V3(.1f),0,0,.5f);S.add(S.addMesh(cylinder(.06f,4.2f,pole,12)),translate(V3(1.8f,0,-1)));}
  la.push_back(addActor(S,C_CLAIRE,1));la.push_back(addActor(S,L==L_POLICE_NIGHT?C_OFFICER2:L==L_STREET_SODIUM||L==L_WOODS_NIGHT?C_HOST_SOAKED:C_FRIEND,2));
  switch(L){
  case L_UNDERWORLD: lamps.push_back(addLamp(S,K_CANDLE,V3(1.3f,.95f,-.8f),1.f));{int gl=mkMat(S,remm::glow,V3(1),hex(0xFF8A3D),25);S.add(S.addMesh(ellipsoid(V3(.012f,.03f,.012f),gl,10)),translate(V3(1.3f,.93f,-.8f)));} break;
  case L_CARNIVAL_DUSK: {int gl=mkMat(S,remm::glow,V3(1),hex(0xFFD166),30);int bm=S.addMesh(sphere(.05f,gl,10));for(int i=0;i<12;i++){V3 p(-4+i*.7f,3.2f-.25f*std::sin(i*.9f),-2.5f);S.add(bm,translate(p));if(i%3==0)lamps.push_back(addLamp(S,K_BULB,p,2.f));}
      addLamp(S,K_RIM_WARM,V3(-3,2.5f,-3),2.f);addLamp(S,K_FILL_COOL,V3(3,3,5),.8f);} break;
  case L_STREET_SODIUM: lamps.push_back(addLamp(S,K_SODIUM,V3(1.8f,4.1f,-1),1.f));break;
  case L_WOODS_NIGHT: addLamp(S,K_MOON,V3(0),1.f,V3(.35f,-.55f,.75f));S.env.moonDir=normalize(V3(-.35f,.55f,-.75f));break;
  case L_HOME_NIGHT: lamps.push_back(addLamp(S,K_LAMP,V3(1.5f,1.3f,-1.2f),1.f));addLamp(S,K_MOON,V3(0),.6f,V3(.8f,-.5f,-.3f));break;
  case L_POLICE_NIGHT: sR=addLamp(S,K_SIREN_RED,V3(0,1.6f,-3)),sB=addLamp(S,K_SIREN_BLUE,V3(0,1.6f,-3));addLamp(S,K_FILL_COOL,V3(-2,3,3),.5f);break;
  case L_PREMONITION: addLamp(S,K_RIM_COOL,V3(-1,2.5f,-2),4.f);sR=addLamp(S,K_SIREN_RED,V3(0,1.6f,4));sB=addLamp(S,K_SIREN_BLUE,V3(0,1.6f,4));break; }
  lemb=addEmbers(S,L==L_UNDERWORLD?40:0,V3(.8f,.9f,-1.2f),V3(1.8f,2.5f,-.4f),hex(0xFF8A3D),25);
  look(S,L);}
void looksA(Scene&S,float t){S.cam.pos=V3(.6f,1.55f,4.6f);S.cam.target=V3(.1f,1.2f,0);S.cam.fovY=40*PI/180;S.cam.aperture=.01f;
  PersonPose p=idle(-.45f,.35f,t);p.gazeX=.5f;p.armR=V3(.4f,0,.15f);p.elbowR=.8f;poseActor(S,la[0],p,t,lookI==L_PREMONITION?1.f:0.f);PersonPose q=idle(.75f,-.5f,t,1);q.armL=V3(1.2f,0,.1f);q.elbowL=.2f;poseActor(S,la[1],q,t,lookI==L_STREET_SODIUM||lookI==L_WOODS_NIGHT?1.f:0.f);
  if(sR>=0)sirens(S,sR,sB,V3(0,1.6f,lookI==L_POLICE_NIGHT?-3.f:4.f),t);poseEmbers(S,lemb,t);}
RegShot r5({"LD_LOOKS",2,looksB,looksA});
}
namespace {
using namespace rem;
std::vector<Actor> lu;std::vector<Demon> ld;
void luB(Scene&S){int g=mkMat(S,remm::paint,V3(.20f,.19f,.22f),0,0,.9f);S.add(S.addMesh(cylinder(20,.02f,g,64)),translate(V3(0,-.02f,0)));
  int w=mkMat(S,remm::paint,V3(.10f,.10f,.14f),0,0,.9f);S.add(S.addMesh(box(V3(20,8,.1f),w)),translate(V3(0,8,-7)));
  Cast cs[]={C_CROWD,C_GRANDMA,C_OFFICER1,C_HOST,C_CLAIRE,C_FRIEND,C_HOST_SOAKED,C_CLAIRE_TORN,C_OFFICER2,C_CROWD};uint32_t sd[]={3,1,1,1,1,1,1,1,1,9};
  for(int i=0;i<10;i++)lu.push_back(addActor(S,cs[i],sd[i]));ld.push_back(addDemon(S,D_ASTREK));ld.push_back(addDemon(S,D_BIG));ld.push_back(addDemon(S,D_MONSTER_CLAIRE));
  int th=mkMat(S,remm::paint,hex(0x2A0F1E),0,0,.7f);S.add(S.addMesh(rbox(V3(.75f,.32f,.6f),.6f,th,6)),translate(V3(0,.32f,-3.05f)));
  addLamp(S,K_MOON,V3(0),1.5f,V3(-.35f,-.55f,-.75f));addLamp(S,K_FILL_COOL,V3(-5,3,7),2.5f);addLamp(S,K_RIM_WARM,V3(4,3.5f,-4.5f),9.f);addLamp(S,K_RIM_COOL,V3(-4,3.5f,-4.5f),9.f);
  look(S,L_HOME_NIGHT);S.env.fog=.006f;S.env.zenith=V3(.03f,.035f,.06f);S.env.horizon=V3(.05f,.05f,.07f);S.cel.shadow=V3(.13f,.14f,.24f);S.post.vignette=.3f;}
void luA(Scene&S,float t){float xs[10]={-3.6f,-2.75f,-1.95f,-1.15f,-.38f,.40f,1.18f,1.95f,2.72f,3.55f};
  for(int i=0;i<10;i++){PersonPose p=idle(xs[i],-.08f*xs[i],t,i);p.gazeX=-.15f*xs[i]/3;p.lidL=p.lidR=.1f;
    if(lu[i].who==C_OFFICER1){p.armR=V3(1.25f,.25f,.05f);p.elbowR=.25f;p.fingersR=1.1f;lu[i].show[X_PISTOL]=true;}
    if(lu[i].who==C_OFFICER2){p.armL=V3(.9f,-.2f,.05f);p.elbowL=.4f;p.fingersL=1.1f;}
    if(lu[i].who==C_GRANDMA){p.armR=V3(.75f,0,.12f);p.elbowR=1.5f;p.spine.x=.10f;p.neck.x=.1f;}
    if(lu[i].who==C_HOST){p.fingersL=1.1f;lu[i].smile=.1f;}
    if(lu[i].who==C_HOST_SOAKED){lu[i].wide=.8f;lu[i].smile=.8f;}
    if(lu[i].who==C_FRIEND){lu[i].smile=.8f;p.mouth=.25f;}
    if(lu[i].who==C_CLAIRE){lu[i].smile=.3f;}
    poseActor(S,lu[i],p,t,(lu[i].who==C_HOST_SOAKED||lu[i].who==C_CLAIRE_TORN)?1.f:0.f);}
  float dx[3]={-2.6f,0,2.6f};for(int i=0;i<3;i++){MonsterPose q=dpose(ld[i].kind,dx[i],t);q.root=translate(V3(0,0,-2.5f))*q.root;q.handL=q.handL+V3(0,0,-2.5f);q.handR=q.handR+V3(0,0,-2.5f);poseDemon(S,ld[i],q,t,1);}
  S.cam.pos=V3(0,1.75f,10.5f);S.cam.target=V3(0,1.35f,-1);S.cam.fovY=36*PI/180;}
RegShot r6({"LD_LINEUP",2,luB,luA});
}
namespace {
using namespace rem;
std::vector<Actor> mw;
void mwB(Scene&S){stage(S);mw.push_back(addActor(S,C_CLAIRE,1));mw.push_back(addActor(S,C_FRIEND,1));mw.push_back(addActor(S,C_CLAIRE,2));mw.push_back(addActor(S,C_HOST,1));
  addLamp(S,K_MOON,V3(0),1.5f,V3(-.45f,-.6f,-.65f));addLamp(S,K_FILL_COOL,V3(-4,3,6),3.f);look(S,L_HOME_NIGHT);S.env.fog=.004f;S.env.zenith=V3(.05f,.06f,.09f);S.env.horizon=V3(.08f,.08f,.1f);S.cel.shadow=V3(.16f,.17f,.26f);}
void mwA(Scene&S,float t){float side=getenv("SIDE")?1.f:0.f;
  PersonPose a=walkPose(t*.9f,1,t,1);a.root=translate(V3(-1.8f,0,0))*rotY(side*PI/2)*a.root;poseActor(S,mw[0],a,t);
  PersonPose b=walkPose(t*.75f+.3f,1.1f,t,2);b.root=translate(V3(-.6f,0,0))*rotY(side*PI/2)*b.root;poseActor(S,mw[1],b,t);
  PersonPose c=runPose(t*1.4f,1,t,3);c.root=translate(V3(.6f,0,0))*rotY(side*PI/2)*c.root;poseActor(S,mw[2],c,t);if(getenv("DBG")){Xf hl=actorJoint(mw[2],c,"handL"),hr=actorJoint(mw[2],c,"handR");fprintf(stderr,"t=%.2f armL.x=%.2f armR.x=%.2f hL=(%.2f %.2f %.2f) hR=(%.2f %.2f %.2f)\n",t,c.armL.x,c.armR.x,hl.T.x,hl.T.y,hl.T.z,hr.T.x,hr.T.y,hr.T.z);}
  PersonPose d=idlePose(t,4);d.root=translate(V3(1.8f,0,0))*d.root;poseActor(S,mw[3],d,t);
  float cx=getenv("CAMX")?atof(getenv("CAMX")):0,cd=getenv("CAMD")?atof(getenv("CAMD")):6.5f;S.cam.pos=V3(cx,1.2f,cd);S.cam.target=V3(cx,.95f,0);S.cam.fovY=40*PI/180;}
RegShot r7({"LD_MOTION",2,mwB,mwA});
}
namespace {
using namespace rem;
InkPour ip;Actor ipA;
void inkB(Scene&S){stage(S,V3(.06f,.06f,.08f));ip=addInkPour(S,V3(0,0,0),1.1f,hex(getenv("CRIM")?0xC1121F:0x3B1A5A),60,3);ipA=addActor(S,C_CLAIRE,1);
  look(S,L_HOME_NIGHT);addLamp(S,K_MOON,V3(0),1.2f,V3(-.3f,-.6f,-.7f));addLamp(S,K_RIM_COOL,V3(2,2.5f,-3),1.5f);S.env.fog=.01f;}
void inkA(Scene&S,float t){S.cam.pos=V3(.4f,1.1f,4.2f);S.cam.target=V3(0,.55f,0);S.cam.fovY=38*PI/180;float amt=getenv("AMT")?atof(getenv("AMT")):1.f;
  PersonPose p=idlePose(t,3);p.root=translate(V3(1.6f,0,-.3f))*rotY(-.9f)*p.root;p.armR=V3(.3f,0,.2f);p.elbowR=.5f;p.lidL=p.lidR=.05f;p.brow=.6f;poseActor(S,ipA,p,t);
  poseInkPour(S,ip,amt,t);}
RegShot r8({"LD_INK",3,inkB,inkA});
}
