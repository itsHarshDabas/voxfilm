// WOODS sequence shots T12-T19 (REMENENCE trailer). Owner: woods agent. Look: L_WOODS_NIGHT (tweaked per shot).
#include "woods.h"
#include <set>
using namespace vf;
namespace {
using namespace rem;
using namespace wd;
static float envf(const char*k,float d){const char*e=getenv(k);return e?atof(e):d;}
static float ease3(float a,float b,float x){float t=clampf((x-a)/(b-a),0,1);return t*t*t*(t*(t*6-15)+10);} // smootherstep
static void moonLight(Scene&S,V3 travel,float pw){addLamp(S,K_MOON,V3(0),pw,travel);S.env.moonDir=moonDirFromTravel(travel);}

// =====================================================================================================
// T12 (2.0 s) Claire runs through the night woods. Side tracking shot, foreground trunks wipe past (parallax), moon shafts in fog.
// =====================================================================================================
namespace t12 {
Woods W;Actor cl;int rim=-1;const float SPD=1.45f,EFF=1.1f;float X0=-4.2f;
void build(Scene&S){WoodsOpt o;o.lo=V3(-26,0,-34);o.hi=V3(36,0,4);o.keep=[](float x,float z){return std::fabs(z)>1.6f&&z<1.2f;};o.leafLo=V3(-10,0,-14);o.leafHi=V3(16,0,6);o.nBush=26;o.canopy=envf("CAN",0)>0;
  W=buildWoods(S,o);
  // foreground parallax trunks + bushes between lens and path
  addTree(S,W,V3(-1.6f,0,2.6f),.3f,.85f,5);addTree(S,W,V3(3.3f,0,2.2f),1.1f,1.05f,2);addTree(S,W,V3(7.8f,0,2.9f),2.f,.9f,7);
  addTree(S,W,V3(.8f,0,-2.4f),.7f,1.f,0);addTree(S,W,V3(5.6f,0,-2.1f),2.6f,.9f,4);addTree(S,W,V3(-4.f,0,-2.6f),1.7f,1.1f,6);
  addLog(S,W,V3(-6,.15f,-3.6f),V3(-1.5f,.25f,-4.4f),.22f);
  cl=addActor(S,C_CLAIRE,1);
  V3 mv=normalize(V3(.32f,-.42f,.85f));moonLight(S,mv,1.6f);
  addShaft(S,V3(1.2f,0,0),mv,26,.10f,700);addShaft(S,V3(6.5f,0,-1.5f),mv,26,.08f,500);addShaft(S,V3(-3.0f,0,-6.f),mv,26,.09f,450);
  addLamp(S,K_FILL_COOL,V3(0,3,8),1.2f);rim=addLamp(S,K_RIM_COOL,V3(0,2.4f,-2.5f),6.f);
  look(S,L_WOODS_NIGHT);S.env.moonCol=V3(0);S.env.fogAmbient=S.env.fogAmbient*.55f;}
void anim(Scene&S,float t){float ph=t*SPD+.15f;float x=X0+ph*runStride(EFF);
  float cx=x+.15f+.35f*smooth(0,2,t);V3 cp(cx-.4f+.06f*shake(t,1,2.5f),1.05f+.04f*shake(t,2,3.f)+.025f*std::sin(t*SPD*4*PI),4.7f);
  S.cam.pos=cp;S.cam.target=V3(cx+.5f,1.0f+.02f*shake(t,3,2.f),0);S.cam.fovY=30*PI/180;S.cam.focus=length(V3(x,1,0)-cp);S.cam.aperture=.035f;S.cam.roll=.012f*shake(t,4,1.5f);
  PersonPose p=runPose(ph,EFF,t,1);p.root=translate(V3(x,0,0))*rotY(PI/2)*p.root;p.neck.y+=.25f*smooth(.9f,1.3f,t)*(1-smooth(1.55f,1.9f,t));p.gazeX=.6f*smooth(.9f,1.2f,t)*(1-smooth(1.55f,1.9f,t));p.brow=.7f;p.mouth=.45f+.2f*std::sin(t*11);
  poseActor(S,cl,p,t);S.lights[rim].pos=V3(x-1.2f,2.4f,-2.6f);}
RegShot r({"T12",2.0f,build,anim});
}

// shared poses -----------------------------------------------------------------------------------------
static PersonPose pantPose(float t,uint32_t sd){PersonPose p=idlePose(t,sd,.6f);float b=std::sin(t*8.5f);p.breath=.5f+.5f*b;p.spine.x=.30f+.04f*b;p.neck.x=-.22f-.03f*b;
  p.armL=V3(.12f,0,.16f);p.armR=V3(.10f,0,.18f);p.elbowL=.35f;p.elbowR=.4f;p.legL=V3(.08f,0,.08f);p.legR=V3(-.12f,0,.07f);p.kneeL=.25f;p.kneeR=.18f;p.mouth=.35f+.12f*b;p.brow=.6f;return p;}
static void hostLook(Actor&h){h.smile=.35f;h.wide=.25f;h.eyeGlow=1.25f;}

// =====================================================================================================
// T13 (1.5 s) Claire skids to a stop (over-the-shoulder, camera settles); rack focus to a figure standing in a moon shaft between distant trees.
// =====================================================================================================
namespace t13 {
Woods W;Actor cl,ho;V3 F(-1.7f,0,-13.5f);const float T0=.75f,V0=4.1f;
void build(Scene&S){WoodsOpt o;o.lo=V3(-22,0,-40);o.hi=V3(22,0,6);o.seed=23;o.canopy=false;o.clear={V3(0,0,2.2f),V3(F.x,F.z,2.4f),V3(-.8f,-6.5f,1.6f)};
  o.keep=[](float x,float z){return z<1.5f;};o.leafLo=V3(-8,0,-18);o.leafHi=V3(8,0,5);o.nBush=16;W=buildWoods(S,o);
  addTree(S,W,V3(F.x-1.9f,0,F.z+.6f),.4f,1.05f,3);addTree(S,W,V3(F.x+2.1f,0,F.z-.4f),2.2f,.95f,1);addTree(S,W,V3(2.6f,0,-3.2f),1.f,1.1f,6);addTree(S,W,V3(-3.4f,0,-2.f),.2f,.9f,0);
  cl=addActor(S,C_CLAIRE,1);ho=addActor(S,C_HOST_SOAKED,2);hostLook(ho);
  V3 mv=normalize(V3(.25f,-.45f,.86f));moonLight(S,mv,1.4f);
  addShaft(S,F,normalize(V3(.20f,-.88f,.42f)),7.5f,.17f,150);addShaft(S,V3(1.8f,0,-8.f),mv,24,.09f,380);
  addLamp(S,K_RIM_COOL,V3(-1.5f,2.6f,-2.5f),5.f);addLamp(S,K_FILL_COOL,V3(1,3,6),1.f);
  look(S,L_WOODS_NIGHT);S.env.moonCol=V3(0);S.env.fogAmbient=S.env.fogAmbient*.5f;}
void anim(Scene&S,float t){float tc=std::min(t,T0);float d=V0*(tc-tc*tc/(2*T0));float z=1.55f-d;
  PersonPose r=runPose(.1f+d/runStride(1.1f),1.1f,t,1);PersonPose q=pantPose(t,3);float k=ease3(.30f,.85f,t);PersonPose p=lerpPose(r,q,k);
  float look=smooth(.85f,1.05f,t);p.neck.x-=.12f*look;p.neck.y=-.10f*look;p.spine.x-=.10f*look;p.brow=lerp(p.brow,1.0f,look);p.lidL=p.lidR=lerp(.1f,0.f,look);
  p.root=translate(V3(0,0,z))*rotY(PI+.08f*look)*p.root;p.root=p.root*rotX(-.10f*std::max(0.f,std::sin(clampf((t-.55f)/.35f,0,1)*PI)));poseActor(S,cl,p,t);
  PersonPose h=idlePose(t,9,.15f);h.root=translate(F)*rotY(.08f)*h.root;h.lidL=h.lidR=.05f;h.armL=V3(.02f,0,.08f);h.armR=V3(.02f,0,.08f);poseActor(S,ho,h,t,1);
  float cs=ease3(0,1.0f,t);V3 cp=lerp(V3(.75f,1.52f,3.6f),V3(.62f,1.58f,1.75f),cs)+V3(.012f*shake(t,5,2),.01f*shake(t,6,2),0);
  V3 hh=actorJoint(ho,h,"head",t).T;S.cam.pos=cp;S.cam.target=lerp(V3(-.2f,1.4f,-6),hh*.5f+V3(-.3f,1.4f,-6)*.5f,ease3(.5f,1.2f,t));S.cam.fovY=lerp(34.f,25.f,ease3(.55f,1.5f,t))*PI/180;
  V3 ch=actorJoint(cl,p,"head",t).T;float rf=ease3(.62f,1.12f,t);S.cam.focus=lerp(length(ch-cp),length(hh-cp),rf);S.cam.aperture=.03f;}
RegShot r({"T13",1.5f,build,anim});
}

// =====================================================================================================
// T14 (3.0 s) Low angle: the soaked host steps out of the dark into a moon shaft; his shadow on the old trunk behind grows into Astrek's horned silhouette.
// =====================================================================================================
namespace t14 {
Woods W;Actor ho;Demon as;int shaft=-1,hero=-1;V3 LT;
V3 hostPos(float t){float k=ease3(.15f,1.55f,t);return lerp(V3(-.45f,0,-1.25f),V3(0,0,0),k);}
void build(Scene&S){WoodsOpt o;o.lo=V3(-20,0,-30);o.hi=V3(20,0,6);o.seed=41;o.canopy=false;o.clear={V3(-.5f,-1,4.8f),V3(.8f,4,3)};o.keep=[](float x,float z){return z<2.f;};
  o.leafLo=V3(-8,0,-8);o.leafHi=V3(8,0,6);o.nBush=10;W=buildWoods(S,o);hero=addHeroTrunk(S,W,V3(-1.0f,0,-2.5f),0,1.45f,.55f);S.inst[W.trees[hero].inst].tint=V3(1.8f,1.9f,2.1f);
  addTree(S,W,V3(-3.4f,0,-1.2f),.4f,1.f,1);addTree(S,W,V3(3.6f,0,-4.0f),.9f,1.1f,3);addTree(S,W,V3(-2.2f,0,-6.5f),2.f,.9f,5);
  ho=addActor(S,C_HOST_SOAKED,2);hostLook(ho);as=addDemon(S,D_ASTREK);demonShadowOnly(S,as,true);
  LT=normalize(V3(-.75f,-.16f,-.66f));shaft=addShaft(S,V3(0,1.3f,0),LT,4.6f,.55f,42,V3(.70f,.82f,1.f));S.lights[shaft].radius=.02f;S.lights[shaft].volume=.6f;S.lights[shaft].power=V3(.70f,.82f,1.f)*70.f;
  moonLight(S,normalize(V3(-.2f,-.55f,.81f)),.18f);addLamp(S,K_RIM_COOL,V3(1.6f,2.4f,-1.2f),3.0f);
  look(S,L_WOODS_NIGHT);S.env.moonCol=V3(0);S.env.fog=.022f;S.env.fogAmbient=S.env.fogAmbient*.35f;S.cel.bands=2;S.cel.gi=.35f;}
void anim(Scene&S,float t){V3 hp=hostPos(t);float wk=1-ease3(1.25f,1.6f,t);float ph=std::min(t,1.6f)*.42f;
  PersonPose w=walkPose(ph+.25f,.62f,t,4);PersonPose i=idlePose(t,9,.08f);PersonPose p=lerpPose(i,w,wk*smooth(0,.2f,t));
  p.root=translate(hp)*rotY(-.05f)*p.root;p.armL=lerp(p.armL,V3(0,0,.06f),.6f);p.armR=lerp(p.armR,V3(0,0,.06f),.6f);p.spine.x=lerp(p.spine.x,-.02f,.7f);
  float sm2=ease3(1.6f,2.7f,t);p.neck.x=lerp(.10f,-.05f,ease3(.6f,1.8f,t));p.neck.z=.10f*sm2;p.lidL=p.lidR=.04f;p.gazeY=.15f;ho.smile=lerp(.15f,.7f,sm2);ho.wide=lerp(0.f,.6f,sm2);poseActor(S,ho,p,t,1);
  // Astrek shadow: grows out of the host's shadow (shadow-only demon just behind him)
  float g=ease3(1.40f,2.8f,t);float sc=lerp(.42f,.78f,g);MonsterPose q;q.height=lerp(.92f,1.f,g);q.spine=V3(lerp(.05f,.16f,g),0,0);q.neck=V3(.12f,0,0);q.head=V3(-.18f+.1f*std::sin(t*1.3f),0,.08f*g);
  V3 R0=hp+V3(-.30f,0,-.30f);q.root=translate(R0)*rotY(-.05f)*scale(V3(sc));float aw=lerp(.15f,1.f,g);
  q.handL=R0+V3((.32f+.50f*aw)*sc,(1.05f+1.55f*aw)*sc,.15f*sc);q.handR=R0+V3(-(.32f+.55f*aw)*sc,(1.05f+1.70f*aw)*sc,.12f*sc);q.handLdir=normalize(V3(.6f,.7f,.1f));q.handRdir=normalize(V3(-.6f,.8f,.1f));q.handLup=V3(0,0,-1);q.handRup=V3(0,0,-1);
  q.curlL=q.curlR=lerp(.5f,.18f,g);q.grin=1;q.jaw=.25f*g;poseDemon(S,as,q,t,0);
  float pk=ease3(0,3,t);S.cam.pos=lerp(V3(1.25f,.30f,3.9f),V3(.92f,.40f,2.95f),pk)+V3(.006f*shake(t,7,1.2f),.005f*shake(t,8,1.2f),0);S.cam.target=lerp(V3(.05f,1.55f,-1.2f),V3(.1f,1.85f,-1.0f),pk);
  S.cam.fovY=lerp(46.f,42.f,pk)*PI/180;S.cam.focus=length(actorJoint(ho,p,"head",t).T-S.cam.pos);S.cam.aperture=.008f;}
RegShot r({"T14",3.0f,build,anim});
}

// =====================================================================================================
// T15 (2.0 s) ECU: slow push into the host's too-wide smile and glowing red eyes, half his face in moonlight.
// =====================================================================================================
namespace t15 {
Woods W;Actor ho;int shaft=-1;
void build(Scene&S){WoodsOpt o;o.lo=V3(-16,0,-24);o.hi=V3(16,0,4);o.seed=41;o.canopy=false;o.clear={V3(0,-1,4.5f)};o.keep=[](float x,float z){return z<-1.f;};o.leafLo=V3(-4,0,-6);o.leafHi=V3(4,0,3);o.bushes=false;
  W=buildWoods(S,o);{int h=addHeroTrunk(S,W,V3(-1.0f,0,-2.5f),0,1.45f,.55f);S.inst[W.trees[h].inst].tint=V3(1.8f,1.9f,2.1f);}ho=addActor(S,C_HOST_SOAKED,2);hostLook(ho);
  V3 LT=normalize(V3(-.80f,-.22f,-.56f));shaft=addShaft(S,V3(0,1.6f,0),LT,4.0f,.30f,30,V3(.70f,.82f,1.f));S.lights[shaft].radius=.03f;S.lights[shaft].volume=.8f;
  addLamp(S,K_RIM_COOL,V3(-1.2f,2.0f,-1.0f),2.2f);moonLight(S,normalize(V3(-.2f,-.55f,.81f)),.25f);
  look(S,L_WOODS_NIGHT);S.env.moonCol=V3(0);S.env.fog=.03f;S.env.fogAmbient=S.env.fogAmbient*.4f;S.cel.bands=2;S.post.bloom=.2f;}
void anim(Scene&S,float t){PersonPose p=idlePose(t,9,.05f);float k=ease3(0,2,t);p.root=rotY(-.06f)*p.root;p.neck=V3(-.04f,.04f*std::sin(t*.7f),.03f+.13f*ease3(.2f,1.9f,t));p.lidL=p.lidR=lerp(.06f,.16f,ease3(1.1f,1.8f,t));p.gazeX=-.05f;p.gazeY=.05f;
  ho.smile=lerp(.75f,1.f,k);ho.wide=lerp(.65f,1.f,k);p.mouth=.08f+.32f*ease3(.9f,1.7f,t);ho.eyeGlow=1.3f+.5f*ease3(1.2f,2.f,t);poseActor(S,ho,p,t,1);
  V3 e=actorJoint(ho,p,"eyes",t).T;V3 cp=e+lerp(V3(.12f,-.05f,.60f),V3(.05f,-.04f,.33f),k)+V3(.002f*shake(t,9,1.f),.002f*shake(t,10,1.f),0);S.cam.pos=cp;S.cam.target=e+V3(0,-.055f,0);S.cam.fovY=30*PI/180;S.cam.focus=length(e-cp);S.cam.aperture=.004f;S.cam.roll=-.03f*k;}
RegShot r({"T15",2.0f,build,anim});
}

// =====================================================================================================
// T16 (2.0 s) Claire sprints at a low fast-retreating camera; Astrek's tendrils (violet edge) race along the ground, snap round his ankles; he slams down.
// =====================================================================================================
namespace t16 {
Woods W;Actor cl,ho;Tendrils td;Leaves kick;const float TC=1.08f,TS=1.40f,Z0=-7.2f,SPD=1.45f,EFF=1.1f;V3 HP(.7f,0,-16.f);
float zrun(float t){return Z0+std::min(t,TC)*SPD*runStride(EFF);}
void build(Scene&S){WoodsOpt o;o.lo=V3(-20,0,-40);o.hi=V3(20,0,6);o.seed=57;o.canopy=false;o.clear={V3(.7f,-15,2.2f)};o.keep=[](float x,float z){return z<3.f&&!(std::fabs(x)<2.4f&&z>-13.f);};
  o.leafLo=V3(-7,0,-20);o.leafHi=V3(7,0,5);o.nBush=14;W=buildWoods(S,o);addTree(S,W,V3(-2.9f,0,-1.f),.5f,1.f,2);addTree(S,W,V3(2.3f,0,-5.5f),1.5f,1.05f,4);addTree(S,W,V3(-1.6f,0,-12.f),2.5f,1.f,6);
  cl=addActor(S,C_CLAIRE,1);ho=addActor(S,C_HOST_SOAKED,2);hostLook(ho);td=addTendrils(S,4,26,hex(0x7A3FC0)*glowBoost(L_WOODS_NIGHT)*1.5f);kick=addLeaves(S,W,60,V3(-.5f,0,-1.6f),V3(.5f,0,-.4f),61);
  V3 mv=normalize(V3(-.3f,-.45f,.84f));moonLight(S,mv,1.5f);addShaft(S,V3(.2f,0,-3.f),mv,24,.11f,520);addShaft(S,V3(1.0f,0,-14.f),mv,24,.10f,420);
  addLamp(S,K_RIM_COOL,V3(1.4f,2.2f,-6.f),5.f);addLamp(S,K_FILL_COOL,V3(0,2,5),.8f);
  look(S,L_WOODS_NIGHT);S.env.moonCol=V3(0);S.env.fogAmbient=S.env.fogAmbient*.55f;}
void anim(Scene&S,float t){
  // camera first (rim-glow FX read S.cam)
  float zc=zrun(t);float fall=clampf((t-TC)/(TS-TC),0,1);float drag=.55f*ease3(1.55f,2.0f,t);
  float imp=t>TS?std::exp(-(t-TS)*6.f):0.f;float hs=.018f+.07f*imp;
  float camz=t<TC?zc+3.3f-.75f*smooth(0,TC,t):zrun(TC)+3.3f-.75f+1.1f*ease3(TC,1.9f,t)*.55f;
  V3 cp(.38f+hs*shake(t,11,7),.42f+.05f*std::sin(t*SPD*4*PI)*(1-fall)+hs*shake(t,12,8)-.06f*imp,camz);S.cam.pos=cp;
  // Claire
  PersonPose r=runPose(t*SPD,EFF,t,1);PersonPose p=r;
  if(t>TC){float k=ease3(TC,TC+.12f,t);PersonPose y=r;y.legL=V3(-.35f,0,.03f);y.legR=V3(-.28f,0,-.02f);y.kneeL=.15f;y.kneeR=.25f;y.armL=V3(1.05f,-.2f,.45f);y.armR=V3(.9f,.2f,.40f);y.elbowL=.35f;y.elbowR=.45f;
    y.spine=V3(-.25f,0,0);y.neck=V3(-.45f,0,0);y.fingersL=y.fingersR=.4f;y.brow=1.3f;y.mouth=.9f;y.lidL=y.lidR=0;p=lerpPose(r,y,k);
    if(t>TS){p.armL=V3(1.9f,-.2f,.55f);p.armR=V3(1.8f,.2f,.5f);p.elbowL=.9f;p.elbowR=1.0f;p.fingersL=p.fingersR=1.2f;p.neck=V3(-.6f,.15f,0);p.lidL=p.lidR=.6f;p.mouth=.55f;}
    p.root=Xf();}
  float th=t<TC?0.f:(PI/2-.06f)*std::pow(fall,1.35f)+(t>TS?.05f*imp*std::sin((t-TS)*30):0.f);V3 base(0,.13f*std::sin(th),zrun(TC)-drag);
  if(t<TC)p.root=translate(V3(0,0,zc))*p.root;else p.root=translate(base)*rotX(th)*p.root;
  poseActor(S,cl,p,t);
  V3 head=actorJoint(cl,p,"head",t).T;S.cam.target=lerp(head+V3(0,-.25f,0),head+V3(0,-.1f,-.2f),fall);S.cam.fovY=lerp(40.f,44.f,fall)*PI/180;S.cam.focus=length(head-cp);S.cam.aperture=.02f;S.cam.roll=.03f*shake(t,13,3)+.05f*imp*shake(t,14,12);
  // host in deep background, right arm thrust forward: the tendrils pour from his hand
  PersonPose h=idlePose(t,9,.1f);h.root=translate(HP)*rotY(-.05f)*h.root;float ex=ease3(0,.35f,t);h.armR=V3(lerp(.05f,1.35f,ex),-.15f,.12f);h.elbowR=lerp(.25f,.05f,ex);h.fingersR=lerp(.3f,.05f,ex);h.spine.x=.08f*ex;poseActor(S,ho,h,t,1);
  V3 hand=actorJoint(ho,h,"handR",t).T;V3 ank[2]={actorJoint(cl,p,"footL",t).T,actorJoint(cl,p,"footR",t).T};
  float grow=ease3(.28f,TC,t)*1.0f;
  poseTendrils(S,td,[&](int i,float u,V3&pos,float&rad){int sd=i%2;V3 A=ank[sd]+V3(0,.04f,0);V3 G0(hand.x+(i-1.5f)*.35f,.07f,hand.z+1.8f);const float uw=.88f;
    if(u<.10f){float k=u/.10f;pos=bez(hand,hand+V3(0,-.1f,.6f),G0+V3(0,.5f,-.5f),G0,k);}
    else if(u<uw){float k=(u-.10f)/(uw-.10f);V3 B=lerp(G0,A,k);V3 sdv=normalize(cross(A-G0,V3(0,1,0)));float amp=(.45f*(1-k)*(1-k)+.05f)*(1-.6f*fall);float w=std::sin(k*10.f-t*16.f+i*1.9f)*amp;
      pos=B+sdv*w*1.4f;pos.y=lerp(.10f,A.y,k*k*k*k)+.06f*std::fabs(std::sin(k*17.f-t*13.f+i))*(1-k*k);}
    else{float k=(u-uw)/(1-uw);float a=k*2.3f*2*PI+i*PI+t*2;pos=A+V3(std::cos(a)*.085f,-.05f+k*.16f,std::sin(a)*.085f);}
    rad=lerp(.095f,.04f,u)*(1+.15f*std::sin(u*40-t*20));},grow);
  // leaves kicked up by the slam
  for(size_t i=0;i<kick.id.size();i++){float tau=t-TS;int id=kick.id[i];if(tau<0){S.inst[id].visible=false;continue;}S.inst[id].visible=true;V3 v(kick.vel[i].x*2.2f,1.2f+2.2f*h01(hashu(i*3+1)),kick.vel[i].z*2.2f+.6f);
    V3 p0=V3(kick.p0[i].x,.02f,base.z+1.0f+kick.p0[i].z);float tt=tau;V3 pp=p0+v*tt+V3(0,-4.0f,0)*tt*tt;if(pp.y<.01f)pp.y=.01f;S.inst[id].xf=translate(pp)*rotY(kick.ph[i]+tt*8*kick.spin[i].y)*rotX(tt*9*kick.spin[i].x)*rotZ(tt*7*kick.spin[i].z);}
}
RegShot r({"T16",2.0f,build,anim});
}

// =====================================================================================================
// T17 (1.5 s) Wide silhouette against a huge full moon: Claire hoisted by tendrils, the host small below with his arm raised.
// =====================================================================================================
namespace t17 {
Woods W;Actor cl,ho;Tendrils td;int disc=-1;V3 CP(0,1.4f,18.5f),HP(-2.2f,0,1.0f);
void build(Scene&S){WoodsOpt o;o.lo=V3(-26,0,-60);o.hi=V3(26,0,30);o.seed=77;o.canopy=false;o.cell=3.6f;o.fill=.55f;
  o.keep=[](float x,float z){float ax=std::fabs(x);if(z>-5&&z<6&&ax<6.5f)return false;if(z>12)return false;if(z<=-5&&ax<7.5f+(-z)*.07f)return false;if(z>=6&&ax<5.f)return false;return ax<5+(33-z)*.3f;};o.leafLo=V3(-10,0,-6);o.leafHi=V3(10,0,8);o.bushes=true;o.nBush=12;
  W=buildWoods(S,o);addTree(S,W,V3(-7.5f,0,-2.f),.5f,1.15f,3);addTree(S,W,V3(6.8f,0,-6.f),1.4f,1.2f,1);addTree(S,W,V3(4.2f,0,9.f),2.3f,1.f,6);addTree(S,W,V3(-5.4f,0,14.f),.9f,1.05f,0);
  cl=addActor(S,C_CLAIRE,1);ho=addActor(S,C_HOST_SOAKED,2);hostLook(ho);td=addTendrils(S,6,22,hex(0x3B1A5A)*1.6f);
  disc=addMoonDisc(S,V3(.80f,.90f,1.f),1.45f);
  V3 mp=CP+normalize(V3(.15f,4.6f,0)-CP)*300.f;S.inst[disc].xf=frameYZ(V3(0,1,0),CP-mp,mp)*scale(V3(300*.082f));
  moonLight(S,normalize(CP-mp),.9f);addLamp(S,K_RIM_COOL,V3(0,3.5f,-3.f),6.f);
  look(S,L_WOODS_NIGHT);S.env.moonCol=V3(0);S.env.stars=.5f;S.env.fog=.006f;S.env.fogHeight=4;S.env.fogAniso=.5f;S.post.bloom=.2f;S.cel.shadow=V3(.030f,.045f,.085f);}
void anim(Scene&S,float t){float dr=ease3(0,1.5f,t);S.cam.pos=CP+V3(-.5f+1.1f*dr,.0f+.25f*dr,0);S.cam.target=V3(.05f+.2f*dr,4.1f+.2f*dr,0);S.cam.fovY=19.f*PI/180;S.cam.aperture=0;
  float lift=lerp(3.55f,3.95f,ease3(0,1.5f,t))+.10f*std::sin(t*3.f);float st=ease3(1.05f,1.25f,t);
  PersonPose p;p.root=translate(V3(.1f,lift+.25f*st,0))*rotZ(.10f*std::sin(t*2.1f)-.05f)*rotX(-.30f-.08f*std::sin(t*2.6f)-.15f*st);
  float fl=std::sin(t*7.5f),f2=std::sin(t*6.1f+1);p.spine=V3(-.35f-.25f*st,.15f*fl,.05f*f2);p.neck=V3(-.55f-.25f*st,.25f*f2,0);p.armL=V3(.3f+.5f*fl,0,1.75f+.35f*f2);p.armR=V3(.5f-.45f*f2,0,1.6f+.35f*fl);p.elbowL=.5f+.4f*fl;p.elbowR=.4f+.4f*f2;
  p.legL=V3(-.15f,0,.0f);p.legR=V3(-.05f,0,-.02f);p.kneeL=.45f+.2f*std::sin(t*5);p.kneeR=.25f+.2f*std::sin(t*5+1);p.footRotL=p.footRotR=V3(.6f,0,0);p.fingersL=p.fingersR=.3f+.5f*fl;p.mouth=.9f;p.brow=1.4f;p.lidL=p.lidR=0;poseActor(S,cl,p,t);
  PersonPose h=idlePose(t,9,.1f);h.root=translate(HP)*rotY(.55f)*h.root;h.armR=V3(1.9f,-.3f,.25f);h.elbowR=.1f;h.fingersR=.2f;h.neck.x=-.25f;h.spine.x=-.05f;poseActor(S,ho,h,t,1);
  V3 hand=actorJoint(ho,h,"handR",t).T;V3 aL=actorJoint(cl,p,"footL",t).T,aR=actorJoint(cl,p,"footR",t).T,pel=actorJoint(cl,p,"pelvis",t).T,ch=actorJoint(cl,p,"chest",t).T;
  poseTendrils(S,td,[&](int i,float u,V3&pos,float&rad){V3 tgt=i<2?(i?aL:aR):i<4?pel:(i==4?ch:aL);V3 o=i<2?hand:V3(-1.6f+.9f*i,0,-.4f+.3f*i);
    if(i<2||i>=4){V3 c1=o+V3(.6f,2.2f,0)+V3(0,0,.3f*i),c2=tgt+V3(-.8f,-1.4f,.2f);if(i>=4){o=hand;c1=o+V3(1.2f,1.6f,.2f);}
      const float uw=.82f;if(u<uw){float k=u/uw;pos=bez(o,c1,c2,tgt,k)+V3(0,0,.12f*std::sin(k*9-t*5+i))+V3(0,.08f*std::sin(k*12+t*4+i),0);}else{float k=(u-uw)/(1-uw);float a=k*2.6f*2*PI+i;pos=tgt+V3(std::sin(a)*.04f,std::cos(a)*.14f,std::sin(a+1.57f)*.14f);}}
    else{V3 c1=o+V3(.2f*i-.6f,1.5f,0),c2=tgt+V3(.3f,-1.2f,.1f);const float uw=.8f;if(u<uw){float k=u/uw;pos=bez(o,c1,c2,tgt,k)+V3(.15f*std::sin(k*8-t*4+i*2),0,.1f*std::cos(k*7+i));}else{float k=(u-uw)/(1-uw);float a=k*2.2f*2*PI+i*2;pos=tgt+V3(std::sin(a)*.05f,std::cos(a)*.17f,std::sin(a+1.57f)*.17f);}}
    rad=lerp(i<2?.075f:.065f,.028f,u)*(1+.12f*std::sin(u*30-t*9+i))*(1+.25f*st*(1-u));},1);}
RegShot r({"T17",1.5f,build,anim});
}

// =====================================================================================================
// T18 (3.0 s) HERO: Claire lies in the leaves; falling leaves freeze mid-air, then a pillar of black darkness (crimson edge, embers) erupts from beneath him,
// trees bend away, the crimson glow throws shafts through the fog; the camera is blown back and cranes up.
// =====================================================================================================
namespace t18 {
Woods W;Actor cl;Leaves fly,gl;Pillar pil;std::vector<int> col;Embers emA,emB;InkPour pool;Tendrils roots;int ring=-1,ringMat=-1;std::vector<int> crim;std::vector<int> bendIdx;const float TE=1.0f;const V3 CL[4]={V3(2.8f,1.3f,-3.8f),V3(-2.9f,1.1f,-3.6f),V3(.4f,6.5f,-3.6f),V3(-.3f,14.f,-4.f)};const float CP4[4]={120,110,170,210};V3 B(0,0,-.75f);V3 wind0;
static Mesh columnMesh(int mat,int c,float R0,float H){std::vector<std::vector<V3>> rows;int nr=70,na=44;for(int i=0;i<=nr;i++){float u=i/(float)nr;float y=u*H;std::vector<V3> row;
    for(int j=0;j<na;j++){float a=2*PI*j/na;float n=noise3(V3(std::cos(a)*1.5f+c*5.f,y*.30f,std::sin(a)*1.5f),97+c);float n2=noise3(V3(std::cos(a)*3.f,y*.8f+c,std::sin(a)*3.f),87+c);
      float r=R0*(.78f+.42f*n+.10f*n2)*(1+1.1f*smooth(.07f,0,u)+.25f*smooth(.25f,0,u))*(1-.25f*u)*(c==0?1.f:.82f-.1f*c);if(i==nr)r*=.3f;row.push_back(V3(std::cos(a)*r,y,-std::sin(a)*r));}rows.push_back(row);}
  return gridWrap(rows,V3(0,0,0),V3(0,H*1.005f,0),mat);}
float spring(float tau){return tau<=0?0.f:1-std::exp(-tau*4.5f)*std::cos(tau*8.f);}
float leafClock(float t){if(t<.5f)return t;if(t<.85f){float u=t-.5f;return .5f+u-u*u/(2*.35f);}return .675f;}
PersonPose lying(float t){PersonPose p;p.root=translate(V3(0,.115f,0))*rotY(.12f)*rotX(-PI/2+.04f);p.spine=V3(-.03f,0,.04f);p.neck=V3(.05f,.25f,-.05f);p.armL=V3(.1f,0,.55f);p.armR=V3(.25f,.2f,.35f);p.elbowL=.5f;p.elbowR=.9f;
  p.legL=V3(.08f,0,.12f);p.legR=V3(.02f,0,-.02f);p.kneeL=.35f;p.kneeR=.12f;p.lidL=.82f;p.lidR=.86f;p.mouth=.12f;p.breath=.5f+.25f*std::sin(t*2.2f);p.fingersL=.4f;p.fingersR=.6f;p.brow=.2f;return p;}
void build(Scene&S){WoodsOpt o;o.lo=V3(-24,0,-24);o.hi=V3(24,0,26);o.seed=91;o.canopy=false;o.cell=3.4f;o.fill=.85f;o.clear={V3(0,0,3.4f)};o.leafLo=V3(-12,0,-12);o.leafHi=V3(12,0,18);o.leafDensity=1.2f;o.nBush=20;
  o.keep=[](float x,float z){if(z>0&&std::fabs(x-.1f*z)<2.6f)return false;return z<22;};W=buildWoods(S,o);
  for(int a=0;a<7;a++){float an=1.0f+a*.72f;addTree(S,W,V3(std::sin(an)*(4.2f+.6f*(a%3)),0,std::cos(an)*(4.2f+.6f*(a%3))-.75f),an,1.f+.08f*(a%3),a%8);}
  for(int i=0;i<(int)W.trees.size();i++){V3 d=W.trees[i].base-B;if(length(V3(d.x,0,d.z))<18)bendIdx.push_back(i);}
  cl=addActor(S,C_CLAIRE_TORN,1);
  fly=addLeaves(S,W,170,V3(-3.4f,.25f,-4.4f),V3(3.4f,4.2f,3.2f),181);gl=addLeaves(S,W,220,V3(-2.6f,.01f,-3.6f),V3(2.6f,.03f,2.2f),182);
  for(size_t i=0;i<gl.id.size();i++){V3 p=gl.p0[i];V3 d=p-B;if(length(V3(d.x,0,d.z))<.5f)p=B+normalize(V3(d.x+.01f,0,d.z))*.6f;gl.p0[i]=V3(p.x,.012f,p.z);}
  pool=addInkPour(S,B,2.4f,hex(0xC1121F),30,5);{int pm=S.meshes[S.inst[pool.pool].mesh].M[0];S.mats[pm].fn=remm::paint;S.mats[pm].a=V3(.006f,.004f,.006f);S.mats[pm].rough=.5f;S.mats[pm].p0=.15f;}
  pil=addPillar(S,B,1.6f,34,hex(0xC1121F)*glowBoost(L_WOODS_NIGHT),30,12);for(int id:pil.ring){S.inst[id].shadow=false;S.inst[id].visible=false;}for(int id:pil.strand)S.inst[id].shadow=false;
  {int cm=mkMat(S,remm::rimGlow,hex(0x050208)*.5f,hex(0xC1121F)*1.9f,envf("COLE",3.2f),.25f,envf("COLP",2.6f),envf("COLV",.45f),2.5f);for(int c=0;c<3;c++){int id=S.add(S.addMesh(columnMesh(cm,c,1.6f,34)),Xf(),c);S.inst[id].shadow=true;S.inst[id].visible=false;col.push_back(id);}}
  {std::set<int> ms;for(int id:pil.ring)for(int m:S.meshes[S.inst[id].mesh].M)ms.insert(m);for(int m:ms){S.mats[m].p1=envf("PILV",.05f);S.mats[m].emit*=envf("PILE",.75f);S.mats[m].p0=envf("PILP",4.5f);}}
  roots=addTendrils(S,10,18,hex(0xC1121F)*1.5f);for(int id:roots.seg)S.inst[id].shadow=false;
  emA=addEmbers(S,420,V3(-3.2f,0,-3.95f),V3(3.2f,24,2.45f),hex(0xFF4D2E),55,11);emA.speed=5.5f;emB=addEmbers(S,380,V3(-8,0,-8.75f),V3(8,12,9.5f),hex(0xFF4D2E),40,12);emB.speed=2.5f;
  {ringMat=mkMat(S,wdm::hot,V3(0),hex(0xFF3A2A),6.f);ring=S.add(S.addMesh(torus(1,.06f,ringMat,96)),Xf());S.inst[ring].visible=false;S.inst[ring].shadow=false;}
  for(int k=0;k<4;k++){Light l;l.type=L_SPHERE;l.pos=B+CL[k];l.radius=.3f;l.power=V3(0);l.volume=1.3f;l.shadowMap=true;crim.push_back(S.addLight(l));}
  moonLight(S,normalize(V3(.25f,-.78f,.57f)),1.1f);addLamp(S,K_FILL_COOL,V3(2,4,6),.6f);
  look(S,L_WOODS_NIGHT);S.env.moonCol=V3(0);wind0=S.env.wind;S.env.fogAmbient=S.env.fogAmbient*.6f;S.env.fog=.045f;S.env.fogHeight=7;}
void anim(Scene&S,float t){float tau=t-TE;float er=ease3(TE,TE+1.1f,t);float imp=tau>0?std::exp(-tau*3.2f):0.f;
  // camera: high angle on Claire, creeping in while the air tightens, then blown back + craned up with the eruption
  V3 ch(0,.2f,-.55f);float pre=ease3(0,TE,t);V3 c0=ch+V3(.55f,2.35f,1.55f)-V3(.05f,.25f,.2f)*pre;float bk=1-std::pow(1-clampf(tau/2.0f,0,1),3.f);
  V3 c1=V3(.9f,2.6f,8.6f);V3 cp=lerp(c0,c1,bk)+V3(shake(t,21,9),shake(t,22,9),shake(t,23,9))*(.22f*imp)+V3(.01f*shake(t,24,1.5f),.01f*shake(t,25,1.5f),0);
  V3 tg=lerp(ch,V3(0,4.6f+1.6f*ease3(2.f,3.f,t),-.75f),ease3(TE+.05f,TE+1.9f,t));S.cam.pos=cp;S.cam.target=tg;S.cam.fovY=lerp(lerp(44.f,39.f,pre),60.f,bk)*PI/180;S.cam.roll=.04f*imp*shake(t,26,6)+.02f*bk;
  S.cam.focus=length(tg-cp);S.cam.aperture=lerp(.012f,.0f,bk);
  // Claire
  PersonPose p=lying(t);cl.smile=0;poseActor(S,cl,p,t);
  // leaves: flutter, freeze (leaf clock stops), then blast outward
  float lc=leafClock(t);for(size_t i=0;i<fly.id.size();i++){Xf x=fallXf(fly,(int)i,lc);if(tau>0){V3 d=x.T-B;V3 r=normalize(V3(d.x,0,d.z));float dist=length(V3(d.x,0,d.z));float s=(1-std::exp(-tau*2.2f))/2.2f;
      V3 v=r*(11.f/(dist+.7f))+V3(0,4.5f/(dist+1.f)+2.f,0);x.T=x.T+v*s;Xf R=rotX(tau*9*fly.spin[i].x)*rotZ(tau*11*fly.spin[i].z);x=translate(x.T)*R*Xf{x.X,x.Y,x.Z,V3(0)};}S.inst[fly.id[i]].xf=x;}
  for(size_t i=0;i<gl.id.size();i++){V3 p0=gl.p0[i];V3 d=p0-B;V3 r=normalize(V3(d.x,0,d.z));float dist=length(V3(d.x,0,d.z));Xf base=translate(p0)*rotY(gl.ph[i])*rotX(.1f*gl.spin[i].x);
    if(tau>.02f*dist){float tt=tau-.02f*dist;float s=(1-std::exp(-tt*2.f))/2.f;V3 v=r*(9.f/(dist+.5f))+V3(0,3.5f+3*h01(hashu(i*7)),0);V3 pp=p0+v*s+V3(0,-1.2f,0)*s*s;pp.y=std::max(pp.y,.01f);
      base=translate(pp)*rotY(gl.ph[i]+tt*6*gl.spin[i].y)*rotX(tt*10*gl.spin[i].x)*rotZ(tt*8*gl.spin[i].z);}S.inst[gl.id[i]].xf=base;}
  // fog freezes with the leaves (wind offset held), then stirs again outward
  float wt=t<.5f?t:(t<.85f?leafClock(t):.675f);S.env.wind=wind0*(wt/std::max(t,1e-3f));
  // ink pool spreads under him (anticipation), pillar + root tendrils erupt
  poseInkPour(S,pool,.32f*ease3(.35f,TE,t)+.68f*ease3(TE,TE+.6f,t),t);posePillar(S,pil,ease3(TE+.08f,TE+.40f,t),t);for(int id:pil.ring)S.inst[id].visible=false;if(tau<.14f)for(int id:pil.strand)S.inst[id].visible=false;
  {float Hs=ease3(TE,TE+.36f,t);float Rr=(.25f+.75f*ease3(TE,TE+.7f,t))*(1+.10f*(tau>0?std::exp(-tau*4)*std::sin(tau*26):0.f));
   for(int c=0;c<3;c++){int id=col[c];float a=t*(c==1?-1.3f:.9f+.5f*c)+c*2.1f;V3 off=c?V3(std::cos(t*1.3f+c*2),0,std::sin(t*1.1f+c*2))*.22f:V3(0);
     S.inst[id].visible=tau>0;S.inst[id].xf=translate(B+off)*rotY(a)*scale(V3(Rr,std::max(Hs,.005f),Rr));S.inst[id].tint=inverse(S.inst[id].xf).p(S.cam.pos);}}
  poseTendrils(S,roots,[&](int i,float u,V3&pos,float&rad){float a=i*2*PI/10+.3f*std::sin(i*1.7f);V3 r(std::sin(a),0,std::cos(a));float L=lerp(2.5f,9.5f,ease3(TE,TE+.7f,t))*(.7f+.3f*h01(hashu(i*13)));float d=u*L;
    V3 side=cross(V3(0,1,0),r);pos=B+r*(1.1f+d)+side*(.35f*std::sin(u*7+t*6+i))+V3(0,.10f+.6f*u*u*smooth(.6f,1,u)+.05f*std::sin(u*15-t*14),0);rad=lerp(.16f,.02f,u)*(1+.2f*std::sin(u*25-t*18));},tau>0?ease3(TE,TE+.55f,t)*(1-.0f):0.f);
  poseEmbers(S,emA,t,ease3(TE,TE+.35f,t));poseEmbers(S,emB,t,ease3(TE+.15f,TE+.9f,t));
  if(tau>0){float rr=1+16.f*(1-std::exp(-tau*2.6f));S.inst[ring].visible=tau<1.4f;S.inst[ring].xf=translate(B+V3(0,.12f,0))*scale(V3(rr,1.2f,rr));S.inst[ring].tint=V3(std::exp(-tau*2.2f)*(1-smooth(1.f,1.4f,tau)));}else S.inst[ring].visible=false;
  // crimson light inside the column (GI spill + red shafts through the trunks); a pre-eruption ember pulse
  float glow=er*(1+.12f*std::sin(t*23.f)+.08f*std::sin(t*37.f));V3 cr=hex(0xFF2A1E);for(int k=0;k<4;k++){S.lights[crim[k]].power=cr*(glow*CP4[k]*(k<2?1.f:er));S.lights[crim[k]].pos=B+V3(CL[k].x,CL[k].y*(k<2?1.f:std::max(.05f,er)),CL[k].z);}
  // trees recoil away from the blast
  for(int i:bendIdx){V3 d=W.trees[i].base-B;float dist=length(V3(d.x,0,d.z));float A=.38f*std::exp(-(dist-4.f)/7.5f);float lag=dist*.025f;bendTree(S,W,i,B,A*spring(tau-lag)*(1+.05f*std::sin(t*13+i)));}
  S.post.sat=lerp(.62f,1.0f,ease3(TE,TE+.3f,t));S.post.exposure=1+.35f*imp;}
RegShot r({"T18",3.0f,build,anim});
}

// =====================================================================================================
// T19 (1.0 s) ECU: Claire's eyes snap open - demon red. Snap zoom.
// =====================================================================================================
namespace t19 {
Woods W;Actor cl;Embers em;int crim=-1;
void build(Scene&S){WoodsOpt o;o.lo=V3(-10,0,-10);o.hi=V3(10,0,10);o.seed=91;o.canopy=false;o.clear={V3(0,0,3.4f)};o.leafLo=V3(-3,0,-3);o.leafHi=V3(3,0,3);o.leafDensity=1.4f;o.bushes=false;W=buildWoods(S,o);
  cl=addActor(S,C_CLAIRE_TORN,1);em=addEmbers(S,60,V3(-1.0f,0,-2.4f),V3(1.0f,.32f,.2f),hex(0xFF4D2E),35,19);em.speed=.12f;
  Light l;l.type=L_SPHERE;l.pos=V3(.9f,.35f,-1.0f);l.radius=.3f;l.power=hex(0xFF2A1E)*2.2f;l.volume=.6f;crim=S.addLight(l);
  moonLight(S,normalize(V3(-.3f,-.85f,.42f)),1.2f);addLamp(S,K_FILL_COOL,V3(-1,2,1),.5f);
  look(S,L_WOODS_NIGHT);S.env.moonCol=V3(0);S.env.fog=.02f;S.post.bloom=.22f;}
void anim(Scene&S,float t){PersonPose p=t18::lying(t);float op=ease3(.30f,.36f,t);p.lidL=lerp(.97f,.0f,op);p.lidR=lerp(.97f,.0f,op);p.brow=lerp(.2f,-.4f,op);p.gazeX=0;p.gazeY=.15f;p.mouth=.1f;
  cl.pupil=1;cl.eyeGlow=1.6f;float red=ease3(.29f,.34f,t);poseActor(S,cl,p,t,red);
  V3 e=actorJoint(cl,p,"eyes",t).T;float z=1-std::pow(1-clampf((t-.30f)/.16f,0,1),3.f);float imp=t>.3f?std::exp(-(t-.3f)*9):0.f;
  V3 cp=e+V3(.03f,.62f,.20f)+V3(shake(t,31,14),shake(t,32,14),shake(t,33,14))*(.012f*imp);S.cam.pos=cp;S.cam.target=e+V3(0,0,-.01f);S.cam.fovY=lerp(19.f,10.5f,z)*PI/180;S.cam.focus=length(e-cp);S.cam.aperture=.005f;S.cam.roll=.05f*imp*shake(t,34,10);
  S.lights[crim].power=hex(0xFF2A1E)*(2.2f+3.5f*imp);poseEmbers(S,em,t,1);}
RegShot r({"T19",1.0f,build,anim});
}
}
