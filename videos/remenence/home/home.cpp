// REMENENCE - HOME sequence: T21..T28. Build: JOBS=2 ./vbuild.sh home -> bin/rem_home
#include "set.h"
#include <cstdlib>
#include <cstdio>
namespace {
using namespace home;
constexpr float DEG=PI/180;
inline float ss(float a,float b,float x){return smooth(a,b,x);}
inline float eo(float x){x=clampf(x,0,1);return 1-(1-x)*(1-x)*(1-x);}
inline float back(float x){x=clampf(x,0,1);float c=1.5f,y=x-1;return 1+y*y*((c+1)*y+c);} // overshoot ease
inline V3 shake(float t,float amp,float f=9){return V3(noise3(V3(t*f,1.3f,0),3)-.5f,noise3(V3(t*f,4.1f,0),5)-.5f,noise3(V3(t*f,7.7f,0),7)-.5f)*(2*amp);}
inline void cam(Scene&S,V3 p,V3 g,float fov,float ap=0,float focus=0){S.cam.pos=p;S.cam.target=g;S.cam.fovY=fov*DEG;S.cam.aperture=ap;S.cam.focus=focus;S.cam.roll=0;}
inline int omni(Scene&S,V3 col,V3 pos,float pw,float vol=0,float rad=.1f,bool sm=true){Light l;l.pos=pos;l.radius=rad;l.power=col*pw;l.volume=vol;l.shadowMap=sm&&vol>0;return S.addLight(l);}
inline int spot(Scene&S,V3 col,V3 pos,V3 dir,float pw,float in,float out,float vol=0,float rad=.05f){Light l;l.type=L_SPOT;l.pos=pos;l.dir=normalize(dir);l.radius=rad;l.power=col*pw;l.cosIn=std::cos(in);l.cosOut=std::cos(out);l.volume=vol;l.shadowMap=vol>0;return S.addLight(l);}
const V3 RED=hex(0xFF2B3D),BLUE=hex(0x2B6BFF);
inline void setCol(Scene&S,int l,V3 c,float k){S.lights[l].power=c*k;}
inline V3 J(const Actor&a,const PersonPose&p,const char*n,float t){return actorJoint(a,p,n,t).T;}
inline void hideFromCamera(Scene&S,const Actor&a){for(int id:a.parts)S.inst[id].camVisible=false;}

// solve arm + wrist so the fist sits at `tg` (world) and the held prop points along `dir` (world). side 0 = left hand, 1 = right.
void reach(const Actor&a,PersonPose&p,int side,V3 tg,V3 dir,float dirW,float t){
  float v[7]={1.2f,0,.1f,.5f,0,0,0};const float lo[7]={-1.f,-1.2f,-.4f,0,-.7f,-.7f,-1.4f},hi[7]={2.8f,1.2f,1.5f,2.4f,.7f,.7f,1.4f};
  auto apply=[&](PersonPose&q){V3 arm(v[0],v[1],v[2]),w(v[4],v[5],v[6]);if(side){q.armR=arm;q.elbowR=v[3];q.wristR=w;}else{q.armL=arm;q.elbowL=v[3];q.wristL=w;}};
  auto cost=[&]{apply(p);Xf g=actorJoint(a,p,side?"gripR":"gripL",t);V3 d=g.T-tg;float c=14*dot(d,d)+dirW*(1-dot(g.Y,dir));c+=.012f*(v[4]*v[4]+v[5]*v[5]+v[6]*v[6])+.004f*v[1]*v[1];return c;};
  float best=cost();for(float st=.5f;st>.008f;st*=.6f)for(int it=0;it<4;it++){bool any=false;for(int k=0;k<7;k++)for(int s=-1;s<=1;s+=2){float o=v[k];v[k]=clampf(o+s*st,lo[k],hi[k]);float c=cost();if(c<best-1e-6f){best=c;any=true;}else v[k]=o;}if(!any)break;}
  apply(p);}
inline PersonPose place(PersonPose p,V3 at,float yaw){p.root=translate(at)*rotY(yaw)*p.root;return p;}

// =====================================================================================================
// T21  hallway: Claire's wall shadow twists and stretches into monster-Claire
struct{Actor sh,fg;Demon d;int key;} A;
void b21(Scene&S){HallMats H=hallMats(S);hallway(S,H,true,true);
  // cleaner left wall around the shadow
  A.sh=addActor(S,C_CLAIRE_TORN,1);hideFromCamera(S,A.sh);A.fg=addActor(S,C_CLAIRE_TORN,1);for(int id:A.fg.parts)S.inst[id].shadow=false;
  A.d=addDemon(S,D_MONSTER_CLAIRE);demonShadowOnly(S,A.d,true);
  A.key=spot(S,V3(1.f,.72f,.42f),V3(.98f,.50f,-1.90f),V3(-1,.34f,-.22f),13,48*DEG,64*DEG,.05f,.025f);
  omni(S,hex(0xFFC27A),V3(0,2.1f,-7.3f),16,1.3f,.06f);           // kitchen practical
  omni(S,hex(0xFFB060),V3(-.5f,1.7f,-6.6f),3,0,.1f);
  omni(S,V3(.25f,.38f,.8f),V3(.2f,2.45f,.4f),1.2f,0,.2f);          // cool spill from the front door glass
  look(S,L_HOME_NIGHT);S.env.fog=.03f;S.env.fogAlbedo=V3(1.f,.80f,.58f);S.cel.shadow=V3(.022f,.028f,.062f);S.cel.gi=.35f;S.post.bloom=.2f;S.post.vignette=.55f;}
void a21(Scene&S,float t){
  V3 at(-.45f,0,-2.20f);float tw=ss(.35f,.95f,t),mo=ss(.80f,1.55f,t),rise=back((t-.85f)/.8f);
  // Claire: stands, then spasms and stretches
  PersonPose p=idlePose(t,3,1);float j=(noise3(V3(t*17,0,0),9)-.5f)*tw;
  p.spine=p.spine+V3(.25f*tw,.5f*j,.35f*tw*std::sin(t*13));p.neck=p.neck+V3(.2f*tw,.8f*j,.55f*tw*std::sin(t*9+1));
  p.armL=p.armL+V3(.3f*tw,0,.8f*tw*tw);p.armR=p.armR+V3(.9f*tw*tw,0,.3f*tw);p.elbowL=.2f+1.0f*tw;p.elbowR=.2f+.5f*tw;p.fingersL=p.fingersR=.3f-.3f*tw;
  A.sh.sc=1.f+.14f*ss(.5f,1.05f,t);PersonPose q=place(p,at,-PI/2+.9f*tw);poseActor(S,A.sh,q,t);
  if(t>1.02f)for(int id:A.sh.parts)S.inst[id].shadow=false;else for(int id:A.sh.parts)S.inst[id].shadow=true;
  // the thing that unfolds out of it
  MonsterPose m;float yaw=lerp(-PI/2+.9f,0,mo);A.d.sc=.80f*lerp(.52f,.70f,rise);Xf R=translate(at+V3(0,0,-.05f))*rotY(yaw);m.root=R;
  m.height=lerp(1.0f,.74f,mo);m.spine=V3(lerp(.25f,1.0f,mo),.25f*(1-mo),.10f*std::sin(t*11)*(1-ss(1.5f,2,t)));m.neck=V3(-.25f*mo,0,.3f*(1-mo));m.head=V3(-.45f*mo,0,.45f*std::sin(t*7)*(1-mo));
  m.jaw=.9f*ss(1.3f,1.75f,t);m.twitch=.7f;m.breath=.5f+.5f*std::sin(t*4);float u=back((t-.95f)/.7f);
  auto W=[&](V3 v){return R.p(v*(A.d.sc/.8f));};
  m.handL=W(lerp(V3(.28f,.75f,.05f),V3(.10f,1.55f,1.10f),u));m.handR=W(lerp(V3(-.28f,.75f,.05f),V3(-.55f,.75f,1.20f),ss(1.05f,1.7f,t)));
  m.handLdir=R.v(normalize(lerp(V3(0,-1,0),V3(0,.25f,1),u)));m.handRdir=R.v(normalize(lerp(V3(0,-1,0),V3(0,-.25f,1),u)));m.handLup=R.v(V3(1,0,0));m.handRup=R.v(V3(-1,0,0));
  m.curlL=lerp(.5f,-.1f,u);m.curlR=lerp(.5f,.3f,u);m.footL=V3(.22f,0,.10f);m.footR=V3(-.22f,0,-.15f);m.elbowL=V3(.3f,-1,.1f);m.elbowR=V3(-.3f,-.6f,-1);
  poseDemon(S,A.d,m,t,1);demonShadowOnly(S,A.d,true);for(int id:A.d.parts)if(id>=0){S.inst[id].visible=t>.82f;S.inst[id].shadow=true;}
  S.inst[A.d.eyes[0]].visible=false;S.inst[A.d.teeth].visible=false;
  // foreground: the real boy's shoulder, motionless, at the right edge
  PersonPose f=idlePose(t,5,.4f);f.neck=f.neck+V3(.18f,0,-.12f*ss(.6f,1.8f,t));f=place(f,V3(.90f,-.06f,-.92f),PI+.15f);poseActor(S,A.fg,f,t);
  float fl=1-.35f*std::max(0.f,std::sin(t*31))*ss(.85f,1.0f,t)*(1-ss(1.05f,1.2f,t));setCol(S,A.key,V3(1.f,.72f,.42f),16*fl);
  float k=ss(0,2,t);cam(S,lerp(V3(.52f,1.34f,.12f),V3(.40f,1.38f,-.20f),k),V3(-.72f,1.63f,-3.1f),44,.012f,2.7f);}

// =====================================================================================================
// T22  kitchen floor: the teacup hits and shatters
struct{int cup,pool;std::vector<int> frag;std::vector<V3> c,v,w;Drops d;Shards chips;} B;
Mesh cupShell(float a0,float a1,int row,int white,int blue){const float pr[][2]={{.001f,.001f},{.025f,.001f},{.030f,.012f},{.040f,.035f},{.044f,.052f},{.0452f,.062f}};
  int i0=row==0?0:row==1?2:3,i1=row==0?2:row==1?3:5;Mesh m;int n=7;auto pnt3=[&](int i,int k,float th){float a=lerp(a0,a1,k/(float)n),r=pr[i][0]-th;
    float jag=(i==i0&&row>0)||(i==i1&&row<2)?.005f*(h01(hash3(k,i,(int)(a0*10),5))-.5f):0;return V3(r*std::cos(a),pr[i][1]+jag,-r*std::sin(a));};
  for(int i=i0;i<i1;i++){int mt=i>=4?blue:white;for(int k=0;k<n;k++){V3 q[8]={pnt3(i,k,0),pnt3(i,k+1,0),pnt3(i+1,k+1,0),pnt3(i+1,k,0),pnt3(i,k,.004f),pnt3(i,k+1,.004f),pnt3(i+1,k+1,.004f),pnt3(i+1,k,.004f)};
    auto quad=[&](int a,int b,int c,int d){uint32_t o=m.P.size();V3 nr=cross(q[b]-q[a],q[d]-q[a]);if(length(nr)<1e-9f)nr=cross(q[c]-q[b],q[a]-q[b]);nr=normalize(nr);for(int x:{a,b,c,d}){m.P.push_back(q[x]);m.N.push_back(nr);}for(int x:{0,1,2,0,2,3})m.I.push_back(o+x);m.M.push_back(mt);m.M.push_back(mt);};
    quad(0,1,2,3);quad(5,4,7,6);if(i+1==i1)quad(3,2,6,7);if(i==i0)quad(1,0,4,5);if(k==0)quad(0,3,7,4);if(k==n-1)quad(2,1,5,6);}}
  return m;}
void b22(Scene&S){
  int tl=mat(S,homem::tiles,hex(0xB9AE98),hex(0x6E7F80),0,.55f,.24f);bx(S,tl,V3(-2.5f,-.1f,-2.6f),V3(2.5f,0,2.0f));
  int cab=pnt(S,0x6E807C,.45f),wood=pnt(S,0x6A4128,.45f,.2f),dark=pnt(S,0x141012,.6f),brass=pnt(S,0xC9A55A,.25f,.8f);
  bx(S,pnt(S,0xC9A06A,.8f),V3(-2.5f,0,-2.8f),V3(2.5f,2.4f,-2.6f));
  for(int i=-3;i<=3;i++){rb(S,cab,V3(i*.55f,.46f,-2.32f),V3(.26f,.40f,.26f),.95f);rb(S,cab,V3(i*.55f,.46f,-2.06f),V3(.20f,.33f,.012f),.9f);rb(S,brass,V3(i*.55f+.15f,.62f,-2.03f),V3(.012f,.05f,.012f),.5f);}
  bx(S,dark,V3(-2,0,-2.3f),V3(2,.08f,-2.08f));rb(S,wood,V3(0,.89f,-2.3f),V3(2,.03f,.32f),.95f);
  for(float x:{-.75f,-.42f}){cyl(S,wood,V3(x,0,-.72f),.026f,.75f);cyl(S,wood,V3(x,0,-1.45f),.026f,.75f);}bx(S,wood,V3(-.82f,.74f,-1.5f),V3(-.1f,.78f,-.68f));
  int white=pnt(S,0xF4F1EA,.2f,.9f),blue=pnt(S,0x2E5BB8,.2f,.9f);
  B.cup=addTeacupProp(S);B.frag.clear();B.c.clear();B.v.clear();B.w.clear();
  int cnt[3]={2,4,6};int idx=0;for(int row=0;row<3;row++)for(int k=0;k<cnt[row];k++,idx++){float a0=2*PI*(k+.25f*row)/cnt[row],a1=2*PI*(k+1+.25f*row)/cnt[row];Mesh m=cupShell(a0,a1,row,white,blue);
    V3 c(0);for(auto&p:m.P)c+=p;c=c/(float)m.P.size();for(auto&p:m.P)p=p-c;B.frag.push_back(S.add(S.addMesh(m),Xf()));B.c.push_back(c);
    V3 out=normalize(V3(c.x,0,c.z)+V3(1e-4f,0,0));float sp=.45f+1.0f*h01(hashu(idx*13+5));B.v.push_back(out*sp+V3(0,.35f+1.3f*h01(hashu(idx*7+1))*(row*.5f+.4f),0));
    B.w.push_back(V3(h01(hashu(idx+61))-.5f,h01(hashu(idx+71))-.5f,h01(hashu(idx+81))-.5f)*16.f);}
  {Mesh h=torus(.016f,.0042f,white,24);int id=put(S,h,Xf());B.frag.push_back(id);B.c.push_back(V3(.050f,.036f,0));B.v.push_back(V3(1.1f,.9f,.3f));B.w.push_back(V3(5,7,9));}
  B.d=addDrops(S,46,V3(0,.035f,0),V3(.1f,1,.1f),1.20f,1.2f,hex(0xB0701E),9);
  B.pool=addPool(S,V3(.004f,0,.006f),.001f,hex(0x7E4A16));
  B.chips=addShards(S,26,V3(0,.018f,0),.012f,1,11);
  omni(S,hex(0xFFC890),V3(.55f,1.25f,.35f),4.2f,.5f,.08f);
  omni(S,V3(.30f,.48f,1.f),V3(-1.5f,1.15f,-1.2f),4.0f,0,.05f);
  omni(S,hex(0xFFB060),V3(.9f,1.9f,-1.8f),5,0,.15f);
  look(S,L_HOME_NIGHT);S.env.fog=.02f;S.cel.shadow=V3(.075f,.085f,.15f);S.cel.line=3.0f;S.post.bloom=.14f;}
void a22(Scene&S,float t){const float th=.34f;V3 mid(0,.031f,0);
  bool intact=t<th;S.inst[B.cup].visible=intact;
  {float u=clampf(t/th,0,1);float y=.17f*(1-(.55f*u+.45f*u*u));Xf r=rotY(.4f+.9f*u)*rotZ(.62f*(1-.35f*u))*rotX(.30f*u);
   // lowest point of the tilted base rim touches the floor at the hit
   float low=1e9f;for(int k=0;k<16;k++){V3 p(.027f*std::cos(k*PI/8),0,.027f*std::sin(k*PI/8));low=std::min(low,(r.v(p-mid)).y);}
   S.inst[B.cup].xf=translate(V3(0,y-low,0))*r*translate(-mid);}
  float tau=(t-th)*.30f;
  for(size_t i=0;i<B.frag.size();i++){int id=B.frag[i];S.inst[id].visible=!intact;if(intact)continue;V3 c=B.c[i],v=B.v[i];V3 p0=c+V3(0,.004f,0);
    float fy=.006f+.002f*(i%3);float a=4.9f,b=-v.y,cc=-(p0.y-fy);float tland=(-b+std::sqrt(std::max(0.f,b*b-4*a*cc)))/(2*a);float tt=std::min(tau,tland);
    V3 p=p0+v*tt+V3(0,-4.9f*tt*tt,0);if(tau>tland){float e=std::min(tau-tland,.08f);p=p+V3(v.x,0,v.z)*(e*.45f*(1-e*5.5f));p.y=fy+std::max(0.f,std::sin(e*40))*.012f*(1-e/.08f);}
    V3 w=B.w[i]*tt;float settle=ss(0,.05f,tau-tland);
    Xf r=rotY(w.y)*rotX(lerp(w.x,std::round(w.x/PI)*PI+.25f*(i%2?1:-1),settle))*rotZ(lerp(w.z,std::round(w.z/PI)*PI,settle));
    S.inst[id].xf=translate(p)*r;}
  poseDrops(S,B.d,intact?-1:(t-th)*.28f,0);
  for(size_t i=0;i<B.d.d.size();i++){Xf&x=S.inst[B.d.d[i]].xf;float k=.20f+.14f*h01(hashu(uint32_t(i*3+2)));x.X=x.X*k;x.Y=x.Y*k;x.Z=x.Z*k;}
  poseShards(S,B.chips,intact?-1:t-th,0,.28f);
  float pr=.085f*eo((t-th)/.55f);S.inst[B.pool].visible=!intact;S.inst[B.pool].xf=translate(V3(.004f,0,.006f))*scale(V3(std::max(pr,.001f),.5f,std::max(pr*.8f,.001f)));
  float k=ss(0,1,t),hit=t>=th?std::exp(-(t-th)*9):0;
  cam(S,lerp(V3(.30f,.185f,.43f),V3(.265f,.165f,.375f),k)+shake(t,.004f*hit,20),V3(0,.040f,0),31,.0075f);}

// =====================================================================================================
// T23  the front door opens on two officers
struct{int door;Actor o1,o2;Car car;int sr,sb,br,bb,gr,gb,leak,leak2;} C;
void b23(Scene&S){HallMats H=hallMats(S);hallway(S,H,true,true);int ext=mat(S,homem::siding,hex(0x3A4560),V3(0),0,.8f,.17f);C.door=frontWall(S,H,ext);outside(S,H);
  C.car=policeCar(S,V3(-.5f,-.47f,7.6f));
  C.o1=addActor(S,C_OFFICER1,1);C.o2=addActor(S,C_OFFICER2,2);C.o2.flashPower=.30f;
  int lk=glw(S,V3(1),5.f);C.leak=bx(S,lk,V3(-.47f,.0f,-.045f),V3(.47f,.014f,-.03f));C.leak2=bx(S,lk,V3(.458f,.0f,-.045f),V3(.486f,2.15f,-.03f)); // police light leaking round the closed door
  C.sr=addLamp(S,K_SIREN_RED,C.car.bar,6);C.sb=addLamp(S,K_SIREN_BLUE,C.car.bar,6);
  C.br=omni(S,RED,V3(.95f,1.85f,1.65f),9,1.6f,.07f);C.bb=omni(S,BLUE,V3(-.95f,1.85f,1.65f),12,1.6f,.07f);
  C.gr=spot(S,RED,V3(1.5f,2.7f,3.0f),V3(-.35f,-.40f,-1),60,11*DEG,19*DEG,3.0f,.04f);C.gb=spot(S,BLUE,V3(-1.5f,2.7f,3.0f),V3(.35f,-.40f,-1),80,11*DEG,19*DEG,3.0f,.04f); // shafts through the doorway
  look(S,L_POLICE_NIGHT);S.env.fog=.055f;S.env.fogAlbedo=V3(.85f,.85f,.92f);S.env.zenith=V3(.004f,.007f,.020f);S.env.horizon=V3(.018f,.022f,.05f);S.env.stars=.5f;S.cel.shadow=V3(.075f,.082f,.165f);}
void a23(Scene&S,float t){
  float op=.035f*ss(0,.10f,t)+.965f*back((t-.14f)/.85f); // latch gives (light leaks), then swing with a settle
  doorPose(S,C.door,1.72f*op);
  {V3 lc=std::sin(t*38.f)>0?RED:BLUE;bool shut=t<.17f;S.inst[C.leak].visible=S.inst[C.leak2].visible=shut;S.inst[C.leak].tint=S.inst[C.leak2].tint=lc*(.6f+1.4f*ss(0,.14f,t));}
  PersonPose p=idlePose(t,11,.6f);p.armL=V3(.05f,0,.22f);p.elbowL=.5f;p.armR=V3(.05f,0,.18f);p.elbowR=.45f;p.fingersL=p.fingersR=.8f;p.neck=p.neck+V3(-.06f+.14f*ss(1.2f,1.7f,t),.06f,0);p.brow=-.2f;
  p=place(p,V3(-.10f,0,.62f),PI-.06f);poseActor(S,C.o1,p,t);
  PersonPose q=idlePose(t,12,1);q.armL=V3(.55f,-.1f,.12f);q.elbowL=.75f;q.fingersL=1.1f;q.neck=q.neck+V3(0,.18f*ss(.9f,1.5f,t),0);q.brow=.4f;
  q=place(q,V3(.40f,0,1.10f),PI+.14f);poseActor(S,C.o2,q,t);
  sirens(S,C.sr,C.sb,C.car.bar,t,7);barPulse(S,C.car,t);
  float r=std::max(0.f,std::sin(t*9.5f)),b=std::max(0.f,std::sin(t*9.5f+PI));
  setCol(S,C.br,RED,9*(.15f+1.3f*r));setCol(S,C.bb,BLUE,12*(.15f+1.3f*b));
  // the light bar sweeps two beams across the doorway, red and blue in turn
  float sw=std::sin(t*4.2f);setCol(S,C.gr,RED,60*(.2f+r));setCol(S,C.gb,BLUE,85*(.2f+b));
  S.lights[C.gr].dir=normalize(V3(-.35f+.28f*sw,-.40f,-1));S.lights[C.gb].dir=normalize(V3(.35f+.28f*std::sin(t*4.2f+2.2f),-.40f,-1));
  float k=ss(0,2,t);cam(S,lerp(V3(.30f,1.22f,-2.95f),V3(.14f,1.16f,-2.30f),k),V3(0,1.18f,.4f),38,.004f,3.0f);}

// =====================================================================================================
// T24  close-up: Claire in the doorway, calm
struct{int door;Actor c;int r,b,fill;} D;
void b24(Scene&S){HallMats H=hallMats(S);hallway(S,H,true,true);int ext=mat(S,homem::siding,hex(0x3A4560),V3(0),0,.8f,.17f);D.door=frontWall(S,H,ext);doorPose(S,D.door,1.72f);
  D.c=addActor(S,C_CLAIRE_TORN,1);
  omni(S,hex(0xFFC27A),V3(0,2.1f,-7.3f),18,1.2f,.06f);omni(S,hex(0xFFB060),V3(-.3f,1.9f,-6.7f),3,0,.1f);
  omni(S,hex(0xFFB060),V3(.85f,1.9f,-3.3f),1.3f,0,.15f);
  // small practicals deep in the hall: out-of-focus bokeh
  int bulb=glw(S,hex(0xFFC06A),9),bulb2=glw(S,hex(0xFF9A50),6);put(S,sphere(.03f,bulb,12),translate(V3(.92f,1.02f,-4.75f)));put(S,sphere(.016f,bulb2,10),translate(V3(-1.03f,1.55f,-3.4f)));
  omni(S,V3(1.f,.80f,.62f),V3(-.75f,2.15f,-.75f),2.2f,0,.15f);   // warm rim on the hair from inside
  D.r=omni(S,RED,V3(-.95f,1.75f,.95f),2.0f,0,.12f);D.b=omni(S,BLUE,V3(.95f,1.60f,.95f),2.4f,0,.12f);
  D.fill=omni(S,V3(.62f,.66f,.80f),V3(-.22f,1.58f,1.55f),3.6f,0,.25f);
  look(S,L_POLICE_NIGHT);S.env.fog=.016f;S.env.fogAlbedo=V3(1.f,.84f,.66f);S.cel.shadow=V3(.085f,.085f,.165f);S.post.bloom=.2f;S.post.vignette=.55f;}
void a24(Scene&S,float t){
  PersonPose p=idlePose(t,21,.25f);p.spine=V3(.03f,.04f,0);p.neck=V3(.13f,-.05f,.04f+.07f*ss(.5f,2.3f,t));p.gazeX=0;p.gazeY=.22f;p.brow=.05f;
  float lid=.24f;float bl=std::max(0.f,1-std::fabs(t-1.55f)/.13f);p.lidL=p.lidR=lerp(lid,1,bl*bl);p.mouth=0;
  D.c.smile=.12f+.40f*ss(.7f,2.0f,t);p=place(p,V3(0,0,-.12f),0);poseActor(S,D.c,p,t,.34f+.06f*std::sin(t*3));
  V3 e=J(D.c,p,"eyes",t);
  float r=std::pow(std::max(0.f,std::sin(t*8.0f)),.6f),b=std::pow(std::max(0.f,std::sin(t*8.0f+PI)),.6f);
  setCol(S,D.r,RED,2.6f*(.06f+r));setCol(S,D.b,BLUE,2.8f*(.06f+b));
  float k=ss(-.2f,2.6f,t);V3 pos=e+lerp(V3(.20f,.0f,1.22f),V3(.11f,-.005f,.86f),k);
  cam(S,pos,e+V3(.012f,-.045f,0),22.5f,.014f,length(e-pos));}

// =====================================================================================================
// T25  flashlight across the dining room floor
struct{int lamp,pool,pool2,glint,glint2,occ;Actor g;} E;
void b25(Scene&S){
  int fl=mat(S,homem::planks,hex(0x5A3620),hex(0x80522F),0,.75f,.17f,1,0);bx(S,fl,V3(-4,-.1f,-3),V3(4,0,2.5f));
  int wall=mat(S,homem::paper,hex(0x6E7468),hex(0x646A60),0,.9f,.2f),trim=pnt(S,0xC9B99C,.5f),wood=pnt(S,0x3E2416,.4f,.3f),white=pnt(S,0xD8D4CC,.6f);
  bx(S,wall,V3(-4,0,-3.1f),V3(4,2.7f,-2.95f));bx(S,trim,V3(-4,0,-2.97f),V3(4,.14f,-2.93f));
  // table and chairs behind (one chair on its side)
  rb(S,wood,V3(-.35f,.76f,-1.55f),V3(.95f,.03f,.52f),.95f);for(int i=0;i<4;i++)rb(S,wood,V3(-.35f+(i&1?.82f:-.82f),.37f,-1.55f+(i&2?.40f:-.40f)),V3(.035f,.37f,.035f),.7f);
  auto chair=[&](Xf x){auto part=[&](V3 c,V3 h){put(S,rbox(h,.75f,wood,4),x*translate(c));};part(V3(0,.45f,0),V3(.21f,.025f,.21f));for(int i=0;i<4;i++)part(V3(i&1?.18f:-.18f,.22f,i&2?.18f:-.18f),V3(.022f,.23f,.022f));
    for(int s=-1;s<=1;s+=2)part(V3(s*.18f,.72f,-.19f),V3(.022f,.26f,.022f));part(V3(0,.90f,-.19f),V3(.20f,.07f,.018f));part(V3(0,.66f,-.19f),V3(.20f,.035f,.015f));};
  chair(translate(V3(.55f,0,-1.15f))*rotY(-.5f));chair(translate(V3(-1.25f,.23f,-.55f))*rotY(.9f)*rotX(-PI/2)*translate(V3(0,0,.0f)));
  E.pool=addPool(S,V3(.02f,.001f,-.05f),.40f,hex(0x3A0509));S.inst[E.pool].xf=translate(V3(.02f,.001f,-.05f))*rotY(.5f)*scale(V3(.50f,.8f,.33f));
  E.pool2=addPool(S,V3(.36f,.001f,.10f),.18f,hex(0x3A0509));S.inst[E.pool2].xf=translate(V3(.34f,.0012f,.08f))*rotY(-.3f)*scale(V3(.26f,.7f,.13f));
  for(int i=0;i<7;i++){float a=i*2.3f;addPool(S,V3(.02f+std::cos(a)*(.52f+.05f*i),.001f,-.05f+std::sin(a)*(.36f+.02f*i)),.012f+.01f*h01(hashu(i+3)),hex(0x3A0509));}
  // one drawn glossy highlight on the liquid (anime style), lit only while the beam is on it
  {int gm=glw(S,hex(0xFF9C8C),1.0f);std::vector<V3> P;std::vector<float> R;for(int i=0;i<=16;i++){float u=i/16.f,a=2.55f+1.5f*u;P.push_back(V3(.02f+std::cos(a)*.27f,.016f,-.06f+std::sin(a)*.16f));R.push_back(.0015f+.0085f*std::sin(PI*u));}
   E.glint=put(S,sweep(P,R,gm,8,.15f,V3(0,1,0)),Xf());E.glint2=put(S,ellipsoid(V3(.014f,.003f,.010f),gm,12),translate(V3(-.13f,.016f,.085f)));S.inst[E.glint].shadow=S.inst[E.glint2].shadow=false;}
  // the hand: grandma's lavender sleeve, only forearm + hand exist
  E.g=addActor(S,C_GRANDMA,1);for(size_t i=0;i<E.g.parts.size();i++)if(!(i==8||i==10||i==12))S.inst[E.g.parts[i]].visible=false;
  E.g.show[X_GLASSES]=false;E.g.show[X_TEACUP]=false;
  E.occ=put(S,rbox(V3(.55f,1.35f,.09f),.9f,wall,4),Xf());
  E.lamp=spot(S,V3(1.f,.93f,.80f),V3(-.55f,1.30f,-1.50f),V3(.3f,-1,.9f),19,.135f,.21f,1.8f,.02f);
  addLamp(S,K_MOON,V3(0),.11f,V3(.75f,-.45f,.15f)); // faint moonlight across the boards
  look(S,L_POLICE_NIGHT);S.env.fog=.035f;S.env.fogAlbedo=V3(.9f,.88f,.82f);S.cel.shadow=V3(.075f,.095f,.190f);S.cel.gi=.45f;S.cel.highlight=0;S.post.bloom=.18f;S.post.vignette=.55f;}
void a25(Scene&S,float t){
  // still hand: palm down on the boards, fingers slightly curled toward the light
  V3 hand(.66f,.030f,.13f);PersonPose p;p.armR=V3(0,0,.0f);p.elbowR=0;p.wristR=V3(.15f,0,0);p.fingersR=.28f;p.lidL=p.lidR=1;
  Xf R=rotY(-1.25f)*rotX(-PI/2)*rotY(PI/2);p.root=R;V3 h=actorJoint(E.g,p,"handR",0).T;p.root=translate(hand-h)*R;poseActor(S,E.g,p,0);E.g.show[X_GLASSES]=false;{V3 w=actorJoint(E.g,p,"handR",0).T,e=actorJoint(E.g,p,"elbowR",0).T;V3 d=e-w;d.y=0;d=normalize(d);V3 c=w+d*(.17f+.09f);c.y=1.35f;S.inst[E.occ].xf=translate(c)*Xf{V3(-d.z,0,d.x),V3(0,1,0),d,V3(0)};}if(E.g.extra[X_GLASSES]>=0)S.inst[E.g.extra[X_GLASSES]].visible=false;if(E.g.extra[X_TEACUP]>=0)S.inst[E.g.extra[X_TEACUP]].visible=false;
  // beam: slides in, hesitates on the pool, creeps to the fingers, stops
  V3 a(-1.35f,0,.05f),b(-.08f,0,-.03f),c(.28f,0,.09f);
  V3 tg=t<.55f?lerp(a,b,ss(-.05f,.55f,t)):lerp(b,c,back((t-.66f)/.42f));
  tg=tg+shake(t,.010f,7)*(1+2*ss(1.05f,1.2f,t));tg.y=0;
  V3 from(-.55f,1.30f,-1.50f);from=from+shake(t,.008f,5);S.lights[E.lamp].pos=from;S.lights[E.lamp].dir=normalize(tg-from);
  float on=1-ss(.22f,.50f,length(tg-V3(-.05f,0,0)));S.inst[E.glint].visible=S.inst[E.glint2].visible=on>.05f;S.inst[E.glint].tint=S.inst[E.glint2].tint=V3(on);
  float k=ss(0,1.5f,t);cam(S,lerp(V3(-.08f,.95f,1.35f),V3(.10f,.82f,1.20f),k),lerp(V3(-.10f,0,-.12f),V3(.28f,0,-.03f),ss(.2f,1.2f,t)),35,.010f);}

// =====================================================================================================
// T26  from behind Claire: both officers draw
struct{int door;Actor c,o1,o2;Car car;int sr,sb,br,bb,g1,g2;} F;
void b26(Scene&S){HallMats H=hallMats(S);hallway(S,H,true,false);int ext=mat(S,homem::siding,hex(0x3A4560),V3(0),0,.8f,.17f);F.door=frontWall(S,H,ext);doorPose(S,F.door,1.72f);outside(S,H);
  F.car=policeCar(S,V3(1.25f,-.47f,7.2f));
  F.c=addActor(S,C_CLAIRE_TORN,1);F.o1=addActor(S,C_OFFICER1,1);F.o2=addActor(S,C_OFFICER2,2);F.o2.flashPower=.55f;F.g1=heroPistol(S);F.g2=heroPistol(S);
  F.sr=addLamp(S,K_SIREN_RED,F.car.bar,6);F.sb=addLamp(S,K_SIREN_BLUE,F.car.bar,6);
  F.br=omni(S,RED,V3(.55f,2.05f,.85f),8,1.8f,.07f);F.bb=omni(S,BLUE,V3(-.55f,2.05f,.85f),11,1.8f,.07f);
  omni(S,hex(0xFFD0A0),V3(0,2.45f,-2.8f),3.0f,0,.15f);   // key on the officers' faces and guns
  omni(S,V3(.75f,.85f,1.f),V3(-.15f,1.75f,-2.55f),.55f,0,.04f); // small hot glint on the barrels
  look(S,L_POLICE_NIGHT);S.env.fog=.03f;S.cel.shadow=V3(.065f,.070f,.14f);}
void a26(Scene&S,float t){
  auto officer=[&](Actor&o,V3 at,float yaw,float delay,uint32_t sd){
    float ant=ss(0,.20f,t-delay)*(1-ss(.22f,.36f,t-delay)),k=back((t-delay-.22f)/.26f),kk=clampf((t-delay-.22f)/.26f,0,1);
    float rec=std::exp(-std::max(0.f,t-delay-.48f)*9)*std::sin(std::max(0.f,t-delay-.48f)*24);
    PersonPose p=idlePose(t,sd,.3f);float drop=.055f*ant+.085f*eo(kk);
    p.root=translate(V3(0,-drop,.02f*eo(kk)))*p.root;p.legL=V3(.30f*eo(kk)+.08f*ant,0,.10f);p.legR=V3(-.22f*eo(kk)+.05f*ant,0,.10f);p.kneeL=.10f+.40f*eo(kk)+.15f*ant;p.kneeR=.15f+.20f*eo(kk)+.15f*ant;p.footRotR=V3(.1f,.35f,0);
    p.spine=V3(-.02f*ant+.14f*eo(kk)+.04f*rec,-.14f*ant,0);p.neck=V3(.08f*kk,.04f,0);p.brow=lerp(.1f,-.8f,kk);p.lidL=p.lidR=.16f;p.gazeX=0;p.gazeY=0;p.mouth=.75f*ss(.05f,.2f,t-delay-.3f)*(1-.5f*ss(.75f,.95f,t));
    p=place(p,at,yaw);Xf R=translate(at)*rotY(yaw);
    V3 hol(-.20f,.92f-drop,.06f),mid(-.20f,1.18f,.30f),aim(-.04f,1.36f-drop*.6f,.56f);
    V3 g=k<.5f?lerp(hol,mid,k*2):lerp(mid,aim,k*2-1);g=g+V3(0,.04f*rec,-.02f*rec);
    V3 d=normalize(lerp(V3(0,-1,.15f),V3(0,.02f+.12f*rec,1),ss(0,.9f,kk)));
    reach(o,p,1,R.p(g*o.sc),R.v(d),.55f,t);
    if(o.who==C_OFFICER1){PersonPose q=p;Xf gr=actorJoint(o,p,"gripR",t);V3 sup=gr.T+R.v(V3(.045f,-.035f,-.01f));reach(o,q,0,sup,R.v(V3(-.5f,.2f,.8f)),.1f,t);float m=ss(.55f,.95f,kk);p.armL=lerp(p.armL,q.armL,m);p.elbowL=lerp(p.elbowL,q.elbowL,m);p.wristL=lerp(p.wristL,q.wristL,m);p.fingersL=lerp(.3f,.9f,m);}
    else{PersonPose q=p;reach(o,q,0,R.p(V3(.22f,1.22f,.34f)*o.sc),R.v(normalize(V3(-.1f,.05f,1))),.5f,t);float m=eo(kk);p.armL=lerp(p.armL,q.armL,m);p.elbowL=lerp(p.elbowL,q.elbowL,m);p.wristL=lerp(p.wristL,q.wristL,m);p.fingersL=1.1f;}
    p.fingersR=1.15f;o.show[X_PISTOL]=false;poseActor(S,o,p,t);holdPistol(S,o.who==C_OFFICER1?F.g1:F.g2,o,p,t,1.4f,t-delay>.21f);};
  officer(F.o1,V3(-.46f,0,-1.70f),PI-.42f,0,11);officer(F.o2,V3(.34f,0,-1.20f),PI-.10f,.07f,12);
  PersonPose c=idlePose(t,21,.3f);c.neck=V3(.14f,.10f,-.05f);c.armL=V3(.02f,0,.10f);c.armR=V3(.02f,0,.10f);c=place(c,V3(.52f,0,-3.22f),-.22f);poseActor(S,F.c,c,t,.5f);
  sirens(S,F.sr,F.sb,F.car.bar,t+.1f,7);barPulse(S,F.car,t+.1f);
  float r=std::max(0.f,std::sin(t*11.f)),b=std::max(0.f,std::sin(t*11.f+PI));setCol(S,F.br,RED,6*(.2f+1.3f*r));setCol(S,F.bb,BLUE,8*(.2f+1.3f*b));
  float hit=t>.46f?std::exp(-(t-.46f)*9):0,k=ss(0,1,t);
  V3 pos=lerp(V3(-.66f,1.56f,-4.55f),V3(-.56f,1.51f,-4.28f),eo(k))+shake(t,.012f*hit,16);
  V3 gun=V3(-.20f,1.30f,-2.15f);cam(S,pos,V3(-.02f,1.27f,-1.6f),32,.022f,length(gun-pos));}

// =====================================================================================================
// T27  premonition: monster-Claire erupts over the officers
struct{Actor o1,o2;Demon d;int w1,w2,st1,st2,door;int glow,g1,g2,mane,eyes;std::vector<int> ray;} G;
void b27(Scene&S){HallMats H=hallMats(S);hallway(S,H,false,false);
  // the far end burns white behind the thing
  G.glow=put(S,box(V3(.95f,1.45f,.02f),glw(S,V3(1),2.2f)),translate(V3(0,1.35f,-6.05f)));
  // anime burst: tapered rays radiating from behind its head
  G.ray.clear();{int rm=glw(S,V3(1),1.1f);for(int i=0;i<34;i++){float w=.012f+.05f*h01(hashu(i*5+1)),r0=.35f+.5f*h01(hashu(i*9+2)),r1=r0+1.4f+1.8f*h01(hashu(i*3+4));
      Mesh t;t.P={V3(r0,0,0),V3(r1,-w,0),V3(r1,w,0)};t.N.assign(3,V3(0,0,1));t.I={0,1,2};t.M={(uint16_t)rm,(uint16_t)rm,(uint16_t)rm};t.M.resize(1);int id=put(S,t,Xf());S.inst[id].shadow=false;G.ray.push_back(id);}}
  G.o1=addActor(S,C_OFFICER1,1);G.o2=addActor(S,C_OFFICER2,2);G.o2.flashPower=1.2f;G.g1=heroPistol(S);G.g2=heroPistol(S);G.d=addDemon(S,D_MONSTER_CLAIRE);
  G.w1=omni(S,V3(1),V3(.85f,2.6f,-4.6f),9,1.3f,.08f);G.w2=omni(S,V3(1),V3(-.9f,.35f,-4.3f),5,1.1f,.08f);
  G.st1=omni(S,V3(1),V3(.95f,2.1f,-4.7f),4.0f,0,.05f);G.st2=omni(S,V3(1),V3(-.95f,1.4f,-5.1f),4.0f,0,.05f);
  // our own details on the monster: a wild mane of his spiky hair, and two big slanted eyes
  {int hm=pnt(S,0x040104,.95f);Mesh M;for(int i=0;i<26;i++){float a=2*PI*h01(hashu(i*7+3)),e=.15f+1.25f*h01(hashu(i*11+5));V3 d(std::cos(a)*std::cos(e),std::sin(e),std::sin(a)*std::cos(e)*.8f-.25f);d=normalize(d);
      V3 r=V3(0,.17f,.02f)+d*.075f,tip=r+d*(.09f+.12f*h01(hashu(i*13+1)))+V3(0,-.015f,-.04f);append(M,sweep(bezPts(r,r+d*.06f+V3(0,.015f,0),tip+V3(0,.03f,0),tip,6),{.030f,.028f,.023f,.017f,.012f,.007f,.001f},hm,7,.6f));}
    G.mane=put(S,M,Xf());Mesh E;int em=glw(S,V3(1),22.f);for(int s=-1;s<=1;s+=2)append(E,ellipsoid(V3(.030f,.0085f,.010f),em,14),translate(V3(s*.045f,.150f,.168f))*rotZ(s*.42f));G.eyes=put(S,E,Xf());S.inst[G.eyes].shadow=false;}
  // thinner, finer cracks so it stays a black silhouette
  for(auto&mm:S.mats)if(mm.fn==remm::cracks){mm.p0=9.f;mm.p1=.014f;mm.emit=3.2f;}
  look(S,L_PREMONITION);S.env.fog=.028f;S.post.exposure=1.f;}
void a27(Scene&S,float t){
  float up=back((t-.06f)/.55f),grow=eo((t-.05f)/.6f);
  auto cop=[&](Actor&o,V3 at,float yaw,uint32_t sd,float delay){
    float fr=ss(.18f,.5f,t-delay);PersonPose p=idlePose(t,sd,.3f);p.root=translate(V3(0,-.07f*fr,-.0f))*p.root;p.spine=V3(.10f-.32f*fr,0,0);p.neck=V3(-.35f*fr,0,0);p.legL=V3(.3f,0,.12f);p.legR=V3(-.2f-.25f*fr,0,.12f);p.kneeL=.4f;p.kneeR=.25f+.3f*fr;p.brow=1.2f;p.mouth=.8f*fr;
    p=place(p,at+V3(0,0,.22f*fr),yaw);Xf R=translate(at+V3(0,0,.22f*fr))*rotY(yaw);
    reach(o,p,1,R.p(V3(-.08f,1.45f+.18f*fr,.46f)*o.sc),R.v(normalize(V3(0,.30f*fr+.05f,1))),.5f,t);
    PersonPose q=p;Xf gr=actorJoint(o,p,"gripR",t);reach(o,q,0,o.who==C_OFFICER1?gr.T+R.v(V3(.05f,-.04f,0)):R.p(V3(.25f,1.30f,.36f)*o.sc),R.v(normalize(V3(-.1f,.2f,1))),.3f,t);p.armL=q.armL;p.elbowL=q.elbowL;p.wristL=q.wristL;
    p.fingersR=p.fingersL=1.15f;o.show[X_PISTOL]=false;poseActor(S,o,p,t);holdPistol(S,o.who==C_OFFICER1?G.g1:G.g2,o,p,t,1.4f,true);};
  cop(G.o1,V3(.70f,0,-2.05f),PI+.22f,11,0);cop(G.o2,V3(-.72f,0,-2.30f),PI-.25f,12,.06f);
  // the monster: from a crouch to full height, arms flung wide over them
  MonsterPose m;G.d.sc=lerp(.55f,1.04f,grow);V3 at(0,lerp(-.85f,.12f,up),lerp(-4.3f,-3.55f,ss(.1f,1.4f,t)));Xf R=translate(at);m.root=R;
  float lunge=ss(.55f,1.45f,t);m.height=lerp(.45f,.90f,up);m.spine=V3(lerp(1.3f,.55f,up)+.40f*lunge,.08f*std::sin(t*17),.10f*std::sin(t*13));m.neck=V3(lerp(.3f,-.15f,up)-.15f*lunge,0,0);m.head=V3(-.22f-.22f*lunge,.12f*std::sin(t*9),.18f*std::sin(t*11));
  m.jaw=ss(.3f,.65f,t);m.twitch=1.f;m.breath=.5f+.5f*std::sin(t*12);
  auto W=[&](V3 v){return at+v*(G.d.sc);};
  float a=back((t-.12f)/.55f);
  m.handL=W(lerp(V3(.35f,.6f,.3f),V3(.88f,2.45f,.60f+.50f*lunge),a));m.handR=W(lerp(V3(-.35f,.6f,.3f),V3(-.92f,1.90f,.75f+.60f*lunge),a));
  m.handLdir=normalize(V3(-.1f,-.45f,1));m.handRdir=normalize(V3(.1f,-.2f,1));m.handLup=V3(0,1,-.4f);m.handRup=V3(0,1,-.4f);m.curlL=m.curlR=lerp(.8f,.12f,a);
  m.elbowL=V3(1,.9f,-.5f);m.elbowR=V3(-1,.5f,-.5f);m.footL=V3(.5f,0,.25f);m.footR=V3(-.5f,0,-.15f);
  poseDemon(S,G.d,m,t,.75f);
  // bulk the chest, enlarge the head (hair, split jaw, eyes) so the silhouette reads as him
  auto grow3=[&](int id,float x,float y,float z){Xf&f=S.inst[id].xf;f.X=f.X*x;f.Y=f.Y*y;f.Z=f.Z*z;};
  for(int i=1;i<=4;i++)grow3(G.d.parts[i],1.25f,1.05f,1.25f);for(int i:{8,9})grow3(G.d.parts[i],1.8f,1.8f,1.8f);grow3(G.d.teeth,1.8f,1.8f,1.8f);
  S.inst[G.d.eyes[0]].visible=false;S.inst[G.d.teeth].tint=V3(.7f);
  S.inst[G.mane].xf=S.inst[G.d.parts[8]].xf;S.inst[G.eyes].xf=S.inst[G.d.parts[8]].xf; // eyes and mane ride the (scaled) head
  {Xf h=demonJoint(G.d,m,"head");int fr=(int)(t*12);for(size_t i=0;i<G.ray.size();i++){float a=2*PI*(i+.7f*h01(hash3(i,fr,0,3)))/G.ray.size();float k=(.6f+.7f*h01(hash3(i,fr,1,7)))*(.3f+.9f*ss(.15f,.6f,t));
      S.inst[G.ray[i]].xf=translate(V3(h.T.x*.5f,h.T.y-.25f,-5.6f))*rotZ(a)*scale(V3(k*1.25f,k,1));S.inst[G.ray[i]].visible=t>.18f;S.inst[G.ray[i]].tint=V3((i%3==0)?1.f:.45f);}}
  // strobes
  int f=(int)(t*24);float s=(f%4<2)?1.f:.12f,s2=((f+2)%4<2)?1.f:.12f;
  setCol(S,G.st1,V3(1),6.0f*s);setCol(S,G.st2,V3(1),6.0f*s2);setCol(S,G.w1,V3(1),9*(.7f+.5f*s2));S.inst[G.glow].tint=V3(.55f+.65f*((f%6<3)?1.f:.4f));
  float push=std::pow(clampf(t/1.5f,0,1),1.7f);
  V3 pos=lerp(V3(.18f,.95f,-.05f),V3(.03f,1.05f,-1.75f),push)+shake(t,.018f+.035f*ss(.3f,.55f,t)*(1-.5f*ss(.7f,1.3f,t)),14);
  V3 tg=lerp(V3(0,.95f,-4.f),demonJoint(G.d,m,"head").T,.25f+.6f*ss(.1f,.8f,t));
  cam(S,pos,tg,lerp(54,46,push),.004f,length(at+V3(0,1.4f,0)-pos));S.cam.roll=.09f*std::sin(t*6)*ss(.2f,.6f,t);}

// =====================================================================================================
// T28  the window
struct{Actor c;Car car;std::vector<int> pane,sh;std::vector<V3> p0,v,w;std::vector<float>rest;int sr,sb,br,bb,key;} W;
inline Mesh sliver(float r,int m,uint32_t sd){Mesh g;int k=3+(int)(h01(hashu(sd))*2);std::vector<V3> p;for(int j=0;j<k;j++){float a=2*PI*(j+.5f*h01(hashu(sd*7+j)))/k;float rr=r*(.3f+.9f*h01(hashu(sd*11+j)))*(j==0?1.8f:1.f);p.push_back(V3(std::cos(a)*rr,std::sin(a)*rr*.7f,0));}
  for(int s=-1;s<=1;s+=2){uint32_t o=g.P.size();for(auto&q:p){g.P.push_back(q+V3(0,0,s*.0035f));g.N.push_back(V3(0,0,(float)s));}for(int j=1;j+1<k;j++){g.I.push_back(o);g.I.push_back(o+(s>0?j:j+1));g.I.push_back(o+(s>0?j+1:j));g.M.push_back(m);}}
  return g;}
void b28(Scene&S){HallMats H=hallMats(S);
  int sid=mat(S,homem::siding,hex(0x55607C),V3(0),0,.8f,.17f),trim=pnt(S,0xC9C2B0,.5f),dark=pnt(S,0x10121A,.8f);
  bx(S,sid,V3(-4.5f,0,-.12f),V3(-.72f,3.3f,0));bx(S,sid,V3(.72f,0,-.12f),V3(3.6f,3.3f,0));bx(S,sid,V3(-.72f,0,-.12f),V3(.72f,.80f,0));bx(S,sid,V3(-.72f,2.22f,-.12f),V3(.72f,3.3f,0));
  bx(S,trim,V3(3.56f,0,-.16f),V3(3.72f,3.3f,.05f));put(S,gable(4.4f,1.5f,.3f,pnt(S,0x141826,.9f)),translate(V3(-.4f,3.3f,-.15f)));
  for(int s=-1;s<=1;s+=2){bx(S,trim,V3(s*.72f-.06f,.74f,-.10f),V3(s*.72f+.06f,2.30f,.06f));}bx(S,trim,V3(-.82f,2.20f,-.10f),V3(.82f,2.34f,.07f));bx(S,trim,V3(-.86f,.72f,-.10f),V3(.86f,.82f,.12f));
  // warm room behind the hole
  int wl=mat(S,homem::paper,hex(0x9C8266),hex(0x8C735A),0,.9f,.2f);bx(S,wl,V3(-1.8f,0,-2.6f),V3(1.8f,2.8f,-2.5f));bx(S,wl,V3(-1.9f,0,-2.5f),V3(-1.8f,2.8f,-.12f));bx(S,wl,V3(1.8f,0,-2.5f),V3(1.9f,2.8f,-.12f));bx(S,H.floor,V3(-1.8f,-.1f,-2.5f),V3(1.8f,0,-.12f));bx(S,H.ceil,V3(-1.8f,2.8f,-2.5f),V3(1.8f,2.9f,-.12f));
  bx(S,H.dark,V3(-.95f,1.25f,-2.5f),V3(-.45f,1.85f,-2.47f));bx(S,pnt(S,0x708A68,.7f),V3(-.91f,1.29f,-2.48f),V3(-.49f,1.81f,-2.455f));
  put(S,lathe({{.26f,0,0},{.14f,.28f,0},{.13f,.28f,0},{.25f,0,0}},glw(S,hex(0xFFB870),2.0f),32),translate(V3(.85f,1.35f,-2.15f)));
  // curtains, torn inward-out
  int cur=pnt(S,0x8E3B46,.9f);for(int s=-1;s<=1;s+=2)for(int i=0;i<3;i++)rb(S,cur,V3(s*(.82f+.09f*i),1.5f,-.22f-.02f*(i&1)),V3(.06f,.82f,.035f),.6f);
  // window frame remains: splintered mullions
  bx(S,trim,V3(-.66f,.82f,-.08f),V3(-.60f,2.20f,-.05f));bx(S,trim,V3(.60f,.82f,-.08f),V3(.66f,2.20f,-.05f));
  // jagged glass left in the frame
  int gl=mat(S,remm::glow,V3(1),V3(.55f,.72f,1.f),.9f);
  for(int i=0;i<22;i++){float u=h01(hashu(i*5+2));V3 p;float ang;if(i%4==0){p=V3(-.66f+1.32f*u,.83f,-.04f);ang=0;}else if(i%4==1){p=V3(-.66f+1.32f*u,2.19f,-.04f);ang=PI;}else if(i%4==2){p=V3(-.66f,.85f+1.3f*u,-.04f);ang=-PI/2;}else{p=V3(.66f,.85f+1.3f*u,-.04f);ang=PI/2;}
    Mesh m;float h=.06f+.13f*h01(hashu(i*9+7)),w=.03f+.05f*h01(hashu(i*3+1));m.P={V3(-w,0,0),V3(w,0,0),V3((h01(hashu(i))-.5f)*w*2,h,0)};m.N.assign(3,V3(0,0,1));m.I={0,1,2};m.M={(uint16_t)pnt(S,0x6E86A8,.05f,1.f)};int id=put(S,m,translate(p)*rotZ(ang));W.pane.push_back(id);}
  // ground, path, bushes, fence, street
  bx(S,mat(S,homem::ground,hex(0x18241A),hex(0x2C3A26),0,.95f,16),V3(-14,-.3f,0),V3(14,0,9));bx(S,mat(S,homem::ground,hex(0x3A3C44),hex(0x4C4E58),0,.6f,22),V3(.4f,-.3f,.2f),V3(1.7f,.004f,9));
  int leaf=pnt(S,0x14241C,.95f);for(int i=0;i<14;i++){float x=i<7?-3.6f+i*.36f:1.55f+(i-7)*.34f;put(S,ellipsoid(V3(.30f,.26f+.1f*h01(hashu(i)),.24f),leaf,18),translate(V3(x,.16f,.24f+.06f*(i&1))));}
  for(float x=-7;x<-2.6f;x+=.22f)bx(S,H.wood,V3(x,0,4.2f),V3(x+.14f,1.05f+.0f,4.26f));bx(S,H.wood,V3(-7,.75f,4.17f),V3(-2.6f,.85f,4.2f));
  cyl(S,dark,V3(2.9f,0,.10f),.055f,3.3f);
  W.c=addActor(S,C_CLAIRE_TORN,1);
  W.sh.clear();W.p0.clear();W.v.clear();W.w.clear();W.rest.clear();
  int gs=mat(S,remm::glass,hex(0x8FB8D8)*.5f,V3(1),.55f);std::vector<int> meshes;for(int i=0;i<10;i++)meshes.push_back(S.addMesh(sliver(.042f,gs,i+1)));
  for(int i=0;i<230;i++){float u=h01(hashu(i*17+3)),v=h01(hashu(i*31+7)),a=h01(hashu(i*13+1)),b=h01(hashu(i*19+5));
    V3 p(-.6f+1.2f*u,.9f+1.2f*v,-.03f);int id=S.add(meshes[i%10],Xf(),i);S.inst[id].shadow=i<60;W.sh.push_back(id);W.p0.push_back(p);
    W.v.push_back(V3((u-.5f)*2.4f+(a-.5f)*1.2f+.25f,(v-.45f)*2.2f+(b-.3f)*1.4f,.7f+3.4f*a*a));W.w.push_back(V3(a-.5f,b-.5f,u-.5f)*15.f);W.rest.push_back(.3f+1.1f*h01(hashu(i+555)));
    if(i%23==5){W.v.back()=V3(-1.0f-1.2f*a,.9f+1.2f*b,4.6f+2.f*a);W.rest.back()=1.6f+a;}} // a few hero shards fly at the lens
  W.car=policeCar(S,V3(-5.4f,0,6.4f));
  W.sr=addLamp(S,K_SIREN_RED,W.car.bar,6);W.sb=addLamp(S,K_SIREN_BLUE,W.car.bar,6);
  W.br=omni(S,RED,V3(-2.8f,1.7f,2.0f),13,.9f,.08f);W.bb=omni(S,BLUE,V3(3.0f,1.9f,1.5f),17,.9f,.08f);
  omni(S,hex(0xFFB060),V3(.35f,2.1f,-1.3f),7,1.6f,.08f);    // room light spilling out (backlight + shaft)
  W.key=addLamp(S,K_MOON,V3(0),.55f,V3(.35f,-.7f,-.6f));
  look(S,L_POLICE_NIGHT);S.env.fog=.03f;S.env.zenith=V3(.004f,.007f,.022f);S.env.horizon=V3(.022f,.028f,.065f);S.env.stars=.8f;S.cel.shadow=V3(.060f,.072f,.15f);}
void a28(Scene&S,float t){
  // time remap: deep slow motion through the pane, then real time for the landing and the run
  auto key=[&](std::initializer_list<std::pair<float,V3>> k,float x){std::vector<std::pair<float,V3>> v(k);if(x<=v.front().first)return v.front().second;for(size_t i=0;i+1<v.size();i++)if(x<=v[i+1].first){float u=(x-v[i].first)/(v[i+1].first-v[i].first);
      V3 p0=v[i?i-1:0].second,p1=v[i].second,p2=v[i+1].second,p3=v[std::min(v.size()-1,i+2)].second;float u2=u*u,u3=u2*u;return (p1*2+(p2-p0)*u+(p0*2-p1*5+p2*4-p3)*u2+(p1*3-p0-p2*3+p3)*u3)*.5f;}return v.back().second;};
  V3 pel=key({{0,V3(-.02f,1.36f,-.36f)},{.40f,V3(.05f,1.52f,.30f)},{.80f,V3(.22f,1.28f,1.00f)},{1.08f,V3(.40f,.62f,1.48f)},{1.30f,V3(.46f,.47f,1.56f)},{1.50f,V3(.62f,.66f,1.62f)},{1.72f,V3(1.12f,.80f,1.74f)},{2.0f,V3(2.15f,.82f,1.98f)}},t);
  float pitch=key({{0,V3(1.30f)},{.40f,V3(1.12f)},{.80f,V3(.55f)},{1.08f,V3(.20f)},{1.35f,V3(.18f)},{2.f,V3(.08f)}},t).x;
  float yaw=lerp(.28f,1.32f,ss(1.22f,1.72f,t))-.0f;
  auto pose=[&](V3 aL,float eL,V3 aR,float eR,V3 lL,float kL,V3 lR,float kR,float sp,float nk){PersonPose p;p.armL=aL;p.elbowL=eL;p.armR=aR;p.elbowR=eR;p.legL=lL;p.kneeL=kL;p.legR=lR;p.kneeR=kR;p.spine=V3(sp,0,0);p.neck=V3(nk,0,0);p.fingersL=p.fingersR=.8f;p.lidL=p.lidR=.12f;p.brow=-.7f;p.footRotL=V3(.3f,.1f,0);p.footRotR=V3(.3f,.1f,0);return p;};
  PersonPose dive=pose(V3(2.25f,.75f,.30f),1.55f,V3(2.05f,.70f,.25f),1.75f,V3(-.25f,0,.08f),.45f,V3(.35f,0,.08f),1.25f,.18f,-.25f);dive.lidL=dive.lidR=.65f;
  PersonPose fly=pose(V3(1.55f,0,.85f),.55f,V3(.9f,0,1.05f),.45f,V3(1.0f,0,.10f),1.55f,V3(.10f,0,.12f),1.15f,.22f,-.48f);
  PersonPose land=pose(V3(-.35f,0,.55f),.5f,V3(.95f,0,.22f),.25f,V3(1.50f,0,.16f),2.05f,V3(.25f,0,.14f),1.85f,.62f,-.55f);land.fingersR=.15f;
  PersonPose push=pose(V3(-.75f,0,.15f),1.1f,V3(1.05f,0,.12f),1.4f,V3(1.05f,0,.06f),1.15f,V3(-.45f,0,.06f),.35f,.48f,-.35f);push.mouth=.4f;
  PersonPose run=runPose((t-1.62f)*1.9f+.25f,1.15f,t,4);run.brow=-.6f;
  PersonPose p=lerpPose(dive,fly,ss(.22f,.62f,t));p=lerpPose(p,land,ss(.78f,1.12f,t));
  if(t>1.34f)p=lerpPose(p,push,ss(1.34f,1.56f,t));if(t>1.55f){V3 rt=run.root.T;Xf rr=run.root;p=lerpPose(p,run,ss(1.55f,1.78f,t));(void)rt;(void)rr;}
  Xf local=p.root;p.root=translate(pel)*rotY(yaw)*rotX(pitch)*translate(V3(0,-.86f,0))*local;
  // keep feet on the ground from the landing on
  float g=ss(.98f,1.10f,t);if(g>0){float low=std::min(J(W.c,p,"footL",t).y,J(W.c,p,"footR",t).y);float lift=(.075f-low);p.root=translate(V3(0,t>1.6f?lift*g*.8f:lift*g,0))*p.root;}
  poseActor(S,W.c,p,t,.35f);
  // glass: burst at t=0 in slow motion, easing to real time
  float ts=t<.9f?t*.34f:.306f+(t-.9f)*.9f;ts+=.035f;
  for(size_t i=0;i<W.sh.size();i++){int id=W.sh[i];V3 v=W.v[i],p0=W.p0[i];float a=4.9f,b=-v.y,cc=-(p0.y-.012f);float tl=(-b+std::sqrt(std::max(0.f,b*b-4*a*cc)))/(2*a);float tt=std::min(ts,tl);
    V3 q=p0+v*tt+V3(0,-4.9f*tt*tt,0);V3 w=W.w[i]*tt;Xf r=rotY(w.y)*rotX(w.x)*rotZ(w.z);if(ts>=tl){q.y=.012f;r=rotY(w.y)*rotX(PI/2);}
    S.inst[id].xf=translate(q)*r*scale(V3(W.rest[i]));S.inst[id].visible=true;
    float gl=std::pow(std::max(0.f,std::sin(w.x*1.7f+w.y+i*2.1f+t*5)),6.f);V3 col=(i%3==0)?V3(1.f,.25f,.3f):(i%3==1)?V3(.3f,.5f,1.f):V3(.75f,.85f,1.f);S.inst[id].tint=col*(.12f+2.6f*gl);}
  sirens(S,W.sr,W.sb,W.car.bar,t,8);barPulse(S,W.car,t);
  float r=std::max(0.f,std::sin(t*9.f+.6f)),b=std::max(0.f,std::sin(t*9.f+PI+.6f));setCol(S,W.br,RED,13*(.2f+1.2f*r));setCol(S,W.bb,BLUE,17*(.35f+1.1f*b));
  float k=ss(0,2,t),land_=t>1.08f?std::exp(-(t-1.08f)*8):0;
  V3 pos=lerp(V3(-1.55f,.38f,3.55f),V3(-1.25f,.46f,3.85f),k)+shake(t,.020f*land_,15);
  V3 tg=key({{0,V3(.02f,1.35f,0)},{.6f,V3(.15f,1.30f,.55f)},{1.2f,V3(.40f,.82f,1.4f)},{1.6f,V3(.62f,.84f,1.55f)},{2.0f,V3(1.30f,.92f,1.7f)}},t);
  cam(S,pos,tg,32,.009f,length(pel-pos));}

RegShot r21({"T21",2.0f,b21,a21});
RegShot r22({"T22",1.0f,b22,a22});
RegShot r23({"T23",2.0f,b23,a23});
RegShot r24({"T24",2.5f,b24,a24});
RegShot r25({"T25",1.5f,b25,a25});
RegShot r26({"T26",1.0f,b26,a26});
RegShot r27({"T27",1.5f,b27,a27});
RegShot r28({"T28",2.0f,b28,a28});
}
