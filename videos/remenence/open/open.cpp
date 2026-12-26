// OPEN sequence: T01/T02 underworld room, T07/T08 street outside the carnival fence.
#include "rem_int.h"
#include "open_mats.h"
#include <cstdio>
using namespace vf;
namespace {
using namespace rem;
inline float E(float a,float b,float t){return smooth(a,b,t);}
inline float easeIn(float a,float b,float t){float k=clampf((t-a)/(b-a),0,1);return k*k;}
inline float nz(float t,int k){return noise3(V3(t,k*5.31f,.7f),301)*2-1;}
void setCam(Scene&S,V3 pos,V3 tg,float fovDeg,float ap,float focus=0,float roll=0){S.cam.pos=pos;S.cam.target=tg;S.cam.fovY=fovDeg*PI/180;S.cam.aperture=ap;S.cam.focus=focus;S.cam.roll=roll;}
int addM(Scene&S,const Mesh&m,Xf x=Xf(),uint32_t seed=0,V3 tint=V3(1)){return S.add(S.addMesh(m),x,seed,tint);}

// ====================================================================== underworld room
struct Room{ Demon big,ast; int candleLight=-1,rimA=-1,rimB=-1,winL=-1,halo=-1; int flame=-1,core=-1,wick=-1,pane=-1,fill=-1; int cloak=-1,mantle=-1,lap=-1; std::vector<int> smoke; V3 flameP; float baseP=1; } R;

// ragged hanging cloth: arc of angles a0..a1 (0 = +Z front), from height 0 down to -len, radius widening, jagged hem
Mesh drape(int mat,float r0x,float r0z,float r1x,float r1z,float len,float a0,float a1,uint32_t sd,float jag){
  const int na=72,nr=18;Mesh m;
  for(int j=0;j<=nr;j++){float v=j/(float)nr;for(int i=0;i<=na;i++){float a=lerp(a0,a1,i/(float)na);
      float fold=1+.14f*std::sin(a*11+sd)*v+.08f*std::sin(a*23+sd*2)*v;
      float hem=len*(1-jag*(noise3(V3(a*5.f,sd*1.3f,0),71))-.12f*jag*((i/3)%2));
      float rx=lerp(r0x,r1x,std::pow(v,.8f))*fold,rz=lerp(r0z,r1z,std::pow(v,.8f))*fold;
      m.P.push_back(V3(std::sin(a)*rx,-v*hem,std::cos(a)*rz));}}
  for(int j=0;j<nr;j++)for(int i=0;i<na;i++){uint32_t p=j*(na+1)+i,q=p+1,r=p+na+2,s=p+na+1;for(uint32_t k:{p,r,q,p,s,r})m.I.push_back(k);m.M.insert(m.M.end(),2,uint16_t(mat));}
  smoothNormals(m);return m;}

void roomBuild(Scene&S){
  R=Room();
  int wall=mkMat(S,openm::board,hex(0x35121F),0,0,.95f,1.f),wall2=mkMat(S,openm::board,hex(0x1E0A14),0,0,.9f,0.f);
  int floorM=mkMat(S,openm::board,hex(0x2B1310),0,0,.55f,0.f),wood=mkMat(S,openm::board,hex(0x3B1B12),0,0,.5f,0.f),woodD=mkMat(S,openm::board,hex(0x1C0C0A),0,0,.6f,1.f);
  int brass=mkMat(S,remm::paint,hex(0x8A6A2A),0,0,.3f,.6f),wax=mkMat(S,remm::paint,hex(0xD9C7A8),0,0,.45f,.1f);
  int blanket=mkMat(S,openm::cloth,hex(0x3A0E1C)),sheet=mkMat(S,openm::cloth,hex(0x6A5A62)),curtain=mkMat(S,openm::cloth,hex(0x240814));
  // floor boards (run towards the back wall)
  {int bm=S.addMesh(rbox(V3(.145f,.04f,4.4f),.12f,floorM,2));for(int i=-17;i<=17;i++){float v=.75f+.5f*rnd(3,i+40);S.add(bm,translate(V3(i*.30f,-.04f+.006f*rnd(4,i+40),1.0f)),i+40,V3(v));}
   addM(S,box(V3(6,.05f,6),woodD),translate(V3(0,-.13f,0)));}
  // back wall: vertical boards of uneven depth, wainscot, rail and picture-rail, ceiling beams
  {int bm=S.addMesh(rbox(V3(.135f,2.6f,.05f),.10f,wall,2));for(int i=-22;i<=22;i++){float v=.6f+.8f*rnd(7,i+60);S.add(bm,translate(V3(i*.28f,2.4f,-3.05f+.035f*rnd(8,i+60))),i+60,V3(v));}
   addM(S,box(V3(6.4f,3,.05f),wall2),translate(V3(0,2.6f,-3.2f)));
   int pm=S.addMesh(rbox(V3(.36f,.38f,.02f),.3f,wall2,3));for(int i=-8;i<=8;i++)S.add(pm,translate(V3(i*.80f,.52f,-2.94f)),i+80,V3(.9f+.3f*rnd(9,i+20)));
   addM(S,rbox(V3(6.4f,.05f,.07f),.5f,wood,3),translate(V3(0,1.02f,-2.93f)));addM(S,rbox(V3(6.4f,.05f,.05f),.5f,woodD,3),translate(V3(0,3.45f,-2.95f)));
   for(int i=-2;i<=2;i++)addM(S,rbox(V3(.10f,.12f,1.9f),.3f,woodD,3),translate(V3(i*2.05f+.5f,4.35f,-1.5f)));
   for(int s=-1;s<=1;s+=2){addM(S,rbox(V3(.13f,2.4f,.13f),.25f,woodD,3),translate(V3(s*4.3f,2.3f,-2.9f)));addM(S,box(V3(.08f,2.6f,3.5f),wall2),translate(V3(s*4.55f,2.5f,0)));}}
  // bed (left): posts, headboard, mattress, rumpled blanket, pillow
  {V3 c(-3.05f,0,-1.55f);int post=S.addMesh(lathe({{.001f,0,0},{.075f,0,0},{.065f,.1f,0},{.05f,.2f,0},{.055f,.9f,0},{.075f,.95f,0},{.04f,1.0f,0},{.085f,1.07f,0},{.06f,1.14f,0},{.001f,1.17f,0}},woodD,20));
   for(int sx=-1;sx<=1;sx+=2)for(int sz=-1;sz<=1;sz+=2)S.add(post,translate(c+V3(sx*.72f,0,sz*1.05f))*scale(V3(1,sz<0?1.45f:.85f,1)));
   addM(S,rbox(V3(.72f,.40f,.05f),.18f,wood,4),translate(c+V3(0,1.02f,-1.05f)));addM(S,torus(.30f,.035f,woodD,32),translate(c+V3(0,1.38f,-1.03f))*rotX(PI/2)*scale(V3(1.6f,1,.6f)));
   addM(S,rbox(V3(.72f,.13f,1.05f),.3f,woodD,4),translate(c+V3(0,.34f,0)));addM(S,rbox(V3(.68f,.11f,1.0f),.5f,sheet,6),translate(c+V3(0,.54f,0)));
   Mesh bl=rbox(V3(.73f,.085f,.68f),.45f,blanket,16);for(auto&p:bl.P){p.y+=.05f*std::sin(p.x*9.f+p.z*4.f)*std::sin(p.z*7.f)+.035f*(noise3(p*5.f,17)-.5f);if(std::fabs(p.x)>.62f)p.y-=(std::fabs(p.x)-.62f)*2.6f;}smoothNormals(bl);
   addM(S,bl,translate(c+V3(0,.66f,.34f)));addM(S,ellipsoid(V3(.36f,.10f,.21f),sheet,24),translate(c+V3(.04f,.70f,-.74f))*rotY(.12f));}
  // window on the back wall, right: dim violet night pane, mullions, frame, curtains
  {V3 w(2.10f,2.45f,-2.93f);int pane=mkMat(S,remm::glow,V3(1),hex(0x46306A),.80f);R.pane=addM(S,box(V3(.62f,.92f,.005f),pane),translate(w+V3(0,0,-.01f)));
   for(int i=-1;i<=1;i++)addM(S,rbox(V3(.022f,.94f,.025f),.4f,woodD,2),translate(w+V3(i*.31f,0,.02f)));
   for(int j=-1;j<=1;j++)addM(S,rbox(V3(.64f,.022f,.025f),.4f,woodD,2),translate(w+V3(0,j*.46f,.02f)));
   for(int s=-1;s<=1;s+=2){addM(S,rbox(V3(.06f,1.0f,.07f),.3f,wood,3),translate(w+V3(s*.68f,0,.02f)));addM(S,rbox(V3(.78f,.06f,.08f),.3f,wood,3),translate(w+V3(0,s*.98f,.02f)));
     addM(S,drape(curtain,.20f,.06f,.26f,.09f,2.55f,-PI,PI,5+s,.12f),translate(w+V3(s*.82f,1.22f,.10f)));}
   addM(S,rbox(V3(1.2f,.030f,.030f),.6f,woodD,3),translate(w+V3(0,1.34f,.13f)));}
  // the long table
  {V3 c(0,0,-.55f);addM(S,rbox(V3(1.25f,.045f,.42f),.10f,wood,6),translate(c+V3(0,.905f,0)));addM(S,rbox(V3(1.14f,.07f,.34f),.15f,woodD,3),translate(c+V3(0,.80f,0)));
   int leg=S.addMesh(lathe({{.001f,0,0},{.075f,0,0},{.065f,.06f,0},{.035f,.14f,0},{.070f,.42f,0},{.038f,.66f,0},{.065f,.74f,0},{.065f,.86f,0},{.001f,.87f,0}},woodD,20));
   for(int sx=-1;sx<=1;sx+=2)for(int sz=-1;sz<=1;sz+=2)S.add(leg,translate(c+V3(sx*1.10f,0,sz*.30f)));
   // goblets and a plate
   int gob=S.addMesh(lathe({{.001f,0,0},{.050f,0,0},{.015f,.02f,0},{.012f,.09f,0},{.040f,.12f,0},{.052f,.19f,0},{.046f,.19f,0},{.034f,.13f,0},{.001f,.12f,0}},brass,28));
   S.add(gob,translate(c+V3(-.62f,.95f,.10f)));S.add(gob,translate(c+V3(.55f,.95f,-.12f)));
   addM(S,lathe({{.001f,0,0},{.17f,.005f,0},{.20f,.03f,0},{.18f,.028f,0},{.001f,.014f,0}},brass,40),translate(c+V3(-.28f,.95f,.14f)));}
  // candle: brass stick, wax, wick, flame
  V3 base(.02f,.95f,-.42f);
  addM(S,lathe({{.001f,0,0},{.11f,0,0},{.10f,.018f,0},{.030f,.04f,0},{.020f,.10f,0},{.040f,.14f,0},{.018f,.17f,0},{.022f,.25f,0},{.062f,.28f,0},{.066f,.30f,0},{.001f,.29f,0}},brass,36),translate(base));
  addM(S,lathe({{.001f,0,0},{.031f,0,0},{.030f,.13f,0},{.034f,.16f,0},{.028f,.168f,0},{.018f,.158f,0},{.001f,.158f,0}},wax,28),translate(base+V3(0,.29f,0)));
  for(int i=0;i<5;i++){float a=i*1.7f+.6f;addM(S,capsule(.006f,.009f,.03f+.05f*rnd(2,i),wax,8),translate(base+V3(std::cos(a)*.031f,.44f,std::sin(a)*.031f)));}
  R.wick=addM(S,capsule(.0035f,.003f,.028f,woodD,8),translate(base+V3(0,.475f,0)));
  R.flameP=base+V3(0,.505f,0);
  int fm=mkMat(S,remm::glow,V3(1),hex(0xFF7A28),9.f),fc=mkMat(S,remm::glow,V3(1),hex(0xFFE2A8),22.f);
  R.flame=addM(S,lathe({{.001f,-.03f,0},{.014f,-.018f,0},{.019f,0,0},{.016f,.022f,0},{.009f,.05f,0},{.003f,.075f,0},{.001f,.085f,0}},fm,24),translate(R.flameP));
  R.core=addM(S,ellipsoid(V3(.008f,.022f,.008f),fc,16),translate(R.flameP+V3(0,-.004f,0)));
  S.inst[R.flame].shadow=false;S.inst[R.core].shadow=false;S.inst[R.wick].shadow=false;
  // demons
  size_t m0=S.mats.size();R.big=addDemon(S,D_BIG);R.ast=addDemon(S,D_ASTREK);for(size_t i=m0;i<S.mats.size();i++)if(S.mats[i].fn==remm::paint){S.mats[i].a=hex(0x371A24);S.mats[i].p0=0;S.mats[i].rough=.85f;S.mats[i].f0=.02f;}R.big.sc=1.12f;R.ast.sc=.90f;
  // the pinching hand must not black out the candle it closes on
  for(int i=37;i<=51;i++)if(R.ast.parts[i]>=0)S.inst[R.ast.parts[i]].shadow=false;
  for(int i:{13,15})S.inst[R.ast.parts[i]].shadow=false;
  // the big one's mass: fur mantle over the shoulders, loin drape, throne
  int fur=mkMat(S,remm::paint,hex(0x2C131C),0,0,.9f),ctm=mkMat(S,openm::cloth,hex(0x2C1430));
  {Mesh mt;std::vector<Ring> rg={{-.55f,.34f,.24f,-.05f},{-.25f,.56f,.32f,-.07f},{.02f,.66f,.34f,-.09f},{.20f,.52f,.28f,-.10f},{.30f,.20f,.16f,-.08f}};mt=loft(rg,fur,56);
   for(auto&p:mt.P){float a=std::atan2(p.z,p.x);float k=noise3(V3(a*9.f,p.y*14.f,1.f),88);p.x*=1+.16f*(k-.5f);p.z*=1+.16f*(k-.5f);if(p.y<-.3f)p.y+=.10f*std::sin(a*17.f);}smoothNormals(mt);
   for(int i=0;i<26;i++){float a=(i/25.f-.5f)*3.6f+PI;V3 b(std::sin(a)*.55f,.12f-.1f*rnd(6,i),std::cos(a)*.28f-.09f);V3 d=normalize(V3(std::sin(a),.9f+.6f*rnd(6,i+30),std::cos(a)*.8f));
     append(mt,sweep({b,b+d*.12f,b+d*.24f+V3(0,-.015f,-.04f)},{.05f,.028f,.002f},fur,8));}
   R.mantle=addM(S,mt);}
  R.lap=addM(S,drape(ctm,.34f,.28f,.50f,.55f,.66f,-PI,PI,3,.35f));
  {V3 c(-1.78f,0,-.62f);Xf B=translate(c)*rotY(.55f);
   addM(S,rbox(V3(.62f,.30f,.45f),.25f,woodD,5),B*translate(V3(0,.30f,.05f)));addM(S,rbox(V3(.66f,1.05f,.07f),.15f,woodD,6),B*translate(V3(0,1.35f,-.46f)));
   for(int i=-2;i<=2;i++){float h=.30f+.20f*(2-std::abs(i));addM(S,sweep({V3(i*.28f,2.35f,-.46f),V3(i*.29f,2.35f+h*.6f,-.46f),V3(i*.31f,2.35f+h,-.46f)},{.07f,.035f,.003f},woodD,8),B);}}
  // Astrek's ragged shroud
  {Mesh cl=drape(ctm,.20f,.13f,.42f,.34f,1.55f,PI*.34f,PI*1.66f,9,.45f);R.cloak=addM(S,cl);
   }
  // lights: one candle is the key; two narrow back spots fake its rim on the silhouettes
  R.candleLight=addLamp(S,K_CANDLE,R.flameP+V3(0,.015f,0),1);
  R.rimA=addLamp(S,K_SPOT_WARM,V3(-3.6f,3.2f,-1.5f),1,normalize(V3(1.9f,-1.4f,1.1f)));
  R.rimB=addLamp(S,K_SPOT_COOL,V3(3.4f,3.4f,-1.5f),1,normalize(V3(-1.8f,-1.4f,1.1f)));
  {int h=addLamp(S,K_SPOT_WARM,V3(-1.9f,4.1f,-1.7f),1,normalize(V3(-.1f,-1.6f,-1.3f)));Light&l=S.lights[h];l.power=hex(0xC8503A)*7.f;l.volume=0;l.cosIn=.93f;l.cosOut=.75f;R.halo=h;}
  R.winL=addLamp(S,K_SPOT_COOL,V3(2.6f,3.4f,-2.8f),.22f,normalize(V3(-.45f,-.55f,.6f)));
  {Light&l=S.lights[R.winL];l.power=hex(0x7A4AA8)*16.f;l.volume=1.2f;l.cosIn=.95f;l.cosOut=.82f;}
  {R.fill=addLamp(S,K_FILL_COOL,V3(-3.9f,2.3f,.6f),1);S.lights[R.fill].power=V3(.24f,.08f,.26f)*5.f;}
  look(S,L_UNDERWORLD);
  S.env.fog=.016f;S.env.fogAlbedo=V3(1.f,.55f,.40f);S.env.wind=V3(.08f,.04f,.02f);S.env.fogNoise=.7f;
}

// poses. k = lean-in toward the candle (Astrek), pinch 0..1
MonsterPose bigPose(float t,float turn){MonsterPose p;Xf root=translate(V3(-1.62f,0,-.34f))*rotY(.58f);p.root=root;float br=std::sin(t*1.7f);p.breath=.5f+.5f*br;
  p.height=.46f;p.spine=V3(.33f+.015f*br,.10f*turn,0);p.neck=V3(-.04f,.12f*turn,0);p.head=V3(-.22f+.012f*br,.22f*turn+.03f*nz(t*.4f,2),.05f*nz(t*.3f,3));
  p.footL=V3(.55f,0,.80f);p.footR=V3(-.55f,0,.80f);p.kneeL=V3(.25f,.5f,1);p.kneeR=V3(-.25f,.5f,1);
  p.handL=root.p(V3(.78f,.98f,.72f))+V3(0,.012f*br,0);p.handR=root.p(V3(-.72f,1.02f,.70f));p.handLdir=root.v(V3(-.15f,-.45f,1));p.handRdir=root.v(V3(.15f,-.45f,1));p.handLup=V3(0,1,0);p.handRup=V3(0,1,0);
  p.elbowL=V3(1,.2f,-.3f);p.elbowR=V3(-1,.2f,-.3f);p.curlL=.55f+.06f*nz(t*.8f,4);p.curlR=.60f;p.grin=.75f;p.jaw=.14f+.05f*std::max(0.f,br);return p;}
MonsterPose astPose(const Scene&S,float t,float lean,float reach,float grin){(void)S;MonsterPose p;float br=std::sin(t*1.3f+1.4f);
  Xf root=translate(V3(1.52f-.22f*lean,0,-.30f))*rotY(-.52f+.05f*nz(t*.3f,7));p.root=root;p.breath=.5f+.5f*br;
  p.height=.985f-.27f*lean+.006f*br;p.spine=V3(.08f+.86f*lean,-.10f*lean,.03f*nz(t*.35f,8));p.neck=V3(.14f+.12f*lean,0,.04f*nz(t*.4f,9));
  p.head=V3(-.10f-.88f*lean,.06f*nz(t*.5f,10)-.12f*lean,.05f+.26f*E(.0f,.8f,lean));
  p.footL=V3(.36f,0,.12f);p.footR=V3(-.34f,0,-.14f);
  V3 restL=root.p(V3(.55f,1.02f+.02f*br,.28f)),restR=root.p(V3(-.62f,1.05f+.02f*std::sin(t*1.3f+2.4f),.30f));
  V3 above=R.flameP+V3(.27f,.17f,.06f),at=R.flameP+V3(.155f,.075f,.035f);
  float r1=E(0,.72f,reach),r2=E(.70f,1.f,reach);V3 mid=lerp(restR,above,.55f)+V3(.12f,.34f,.28f);
  V3 hr=lerp(lerp(restR,mid,r1),lerp(mid,above,r1),r1);hr=lerp(hr,at,r2);
  p.handR=hr;p.handL=restL+V3(0,-.04f*lean,.10f*lean);
  p.handLdir=V3(.05f,-1,.12f);p.handRdir=lerp(V3(-.12f,-1,.15f),normalize(R.flameP+V3(0,.04f,0)-at),r1);p.handLup=root.v(V3(1,0,0));p.handRup=lerp(root.v(V3(-1,0,0)),normalize(V3(.25f,.9f,.35f)),r1);
  p.elbowR=V3(-1,.55f,-.4f);p.elbowL=V3(1,.2f,-1);p.curlL=.18f+.10f*nz(t*1.1f,11);p.curlR=lerp(.20f,.62f,r1);p.grin=grin;p.jaw=.10f+.22f*grin;return p;}

// close thumb and index of Astrek's right hand onto a point (overrides the two finger chains after poseDemon)
void pinchFingers(Scene&S,Demon&d,V3 meet,float k,float open){
  if(k<=0)return;const float L[3]={.105f*1.35f,.085f*1.35f,.065f*1.35f};
  for(int f=0;f<2;f++){int dg=f?4:0,o=22+15+dg*3;float sc=d.sc*(f?.7f:1.f);Xf b=S.inst[d.parts[o]].xf;V3 p0=b.T;
    V3 tip=meet+V3(0,(f?-1.f:1.f)*(.012f+open),0);
    V3 bulge=f?V3(.02f,-.13f,.06f):V3(.02f,.15f,.05f);V3 c1=p0+(tip-p0)*.30f+bulge,c2=p0+(tip-p0)*.75f+bulge*.9f;
    V3 pts[4];pts[0]=p0;float tot=L[0]+L[1]+L[2],acc=0;for(int j=0;j<3;j++){acc+=L[j];pts[j+1]=bez(p0,c1,c2,tip,acc/tot);}
    for(int j=0;j<3;j++){Xf cur=S.inst[d.parts[o+j]].xf;V3 dir=pts[j+1]-pts[j];float len=length(dir);Xf nf=frameYZ(-dir/std::max(len,1e-4f),V3(0,0,1),pts[j]);
      nf.X=nf.X*sc;nf.Z=nf.Z*sc;nf.Y=nf.Y*(len/L[j]*1.03f);
      // blend from the IK hand to the pinch
      Xf r;r.T=lerp(cur.T,nf.T,k);r.X=lerp(cur.X,nf.X,k);r.Y=lerp(cur.Y,nf.Y,k);r.Z=lerp(cur.Z,nf.Z,k);S.inst[d.parts[o+j]].xf=r;}}
}

void bigHead(Scene&S,Demon&d,const MonsterPose&q,float k){Xf hj=demonJoint(d,q,"x"); // "x" = the head joint itself
  Xf G=hj*scale(V3(k))*inverse(hj);for(int i:{8,9,52,53,54})if(d.parts[i]>=0)S.inst[d.parts[i]].xf=G*S.inst[d.parts[i]].xf;}
void dressDemons(Scene&S,const MonsterPose&bq,const MonsterPose&aq){
  Xf bc=demonJoint(R.big,bq,"chest"),bp=demonJoint(R.big,bq,"pelvis");
  Xf mt=bc;mt.T=bc.T+bc.Y*.02f-bc.Z*.10f;S.inst[R.mantle].xf=mt*scale(V3(R.big.sc*.98f));
  S.inst[R.lap].xf=translate(bp.T+V3(0,.06f,0))*rotY(.58f)*scale(V3(R.big.sc,1,R.big.sc));
  Xf ac=demonJoint(R.ast,aq,"chest"),ap=demonJoint(R.ast,aq,"pelvis");V3 top=ac.T+ac.Y*.10f-ac.Z*.16f;V3 down=normalize(top-(ap.T-ac.Z*.05f+V3(0,-.1f,0)));
  Xf cl=frameYZ(down,ac.Z,top);float len=clampf(top.y/1.9f,.7f,1.f);S.inst[R.cloak].xf=cl*scale(V3(1,len,1));}

// flame flicker + candle light. amp 0..1
void candle(Scene&S,float t,float amp,float squash){float fl=1+.07f*nz(t*9.f,21)+.05f*nz(t*23.f,22);
  Light&l=S.lights[R.candleLight];l.power=hex(0xFF8A3D)*(2.2f*3.6f*amp*fl);l.pos=R.flameP+V3(.004f*nz(t*7,23),.015f,.004f*nz(t*7,24));l.on=amp>.001f;
  float s=std::sqrt(clampf(amp,0,1));float sway=.16f*nz(t*5.f,25);V3 sc(s*(1+.6f*squash),s*(1+.12f*nz(t*11.f,26))*(1-.7f*squash),s*(1+.6f*squash));
  S.inst[R.flame].xf=translate(R.flameP)*rotZ(sway*.4f)*scale(sc);S.inst[R.core].xf=translate(R.flameP+V3(0,-.004f,0))*rotZ(sway*.3f)*scale(sc);
  S.inst[R.flame].visible=S.inst[R.core].visible=amp>.004f;
  // the room only exists by the candle: window and bounce fade with it
  S.inst[R.pane].tint=V3(.25f+.75f*amp);S.lights[R.winL].power=hex(0x7A4AA8)*(16.f*amp);S.lights[R.fill].power=V3(.24f,.08f,.26f)*(5.f*amp);
  for(int id:{R.rimA,R.rimB}){Light&r=S.lights[id];r.power=(id==R.rimA?V3(1.f,.42f,.16f):V3(.52f,.26f,.95f))*(30.f*amp*fl);r.volume=0;r.cosIn=.95f;r.cosOut=.80f;r.on=amp>.001f;}
  S.lights[R.halo].power=hex(0xC8503A)*(7.f*amp*fl);S.lights[R.halo].on=amp>.001f;}

// ---- T01: black, the candle fades up, slow push in
void t01(Scene&S,float t){
  float amp=E(.06f,1.45f,t);amp*=amp*(3-2*amp)*.35f+.65f;
  float k=clampf(t/2.0f,0,1);float push=k*(1.5f-.5f*k*k)*.55f+k*.45f;
  setCam(S,lerp(V3(.55f,2.05f,7.6f),V3(.12f,1.80f,6.15f),push),lerp(V3(.05f,1.55f,-.6f),V3(0,1.55f,-.6f),push),34,.010f);
  candle(S,t+0.3f,amp,0);S.post.fade=E(0,.70f,t);S.post.exposure=1.45f;S.post.vignette=.48f;
  float eg=E(1.15f,1.55f,t);
  MonsterPose bq=bigPose(t,.15f+.55f*E(.9f,2.2f,t)),aq=astPose(S,t,.0f,0,.55f);
  poseDemon(S,R.big,bq,t,eg);poseDemon(S,R.ast,aq,t,E(1.35f,1.75f,t));bigHead(S,R.ast,aq,1.25f);dressDemons(S,bq,aq);
  {Xf h=S.inst[R.ast.teeth].xf;V3 c(0,.078f,.15f);S.inst[R.ast.teeth].xf=h*translate(c+V3(0,0,.05f))*scale(V3(.95f,1.1f,1))*translate(-c);}
  S.inst[R.big.teeth].visible=eg>.3f;S.inst[R.ast.teeth].visible=t>1.5f;
  Light&w=S.lights[R.winL];w.on=true;S.post.bloom=.22f;
}
// ---- T02: two-shot, push to the grin, the candle is pinched out
void t02(Scene&S,float t){
  float lean=E(.55f,2.75f,t);float reach=clampf((t-1.70f)/(3.29f-1.70f),0,1);reach=reach<.86f?reach*(.82f/.86f):.82f+.18f*easeIn(.86f,1.f,reach);
  float grin=.55f+.45f*E(.3f,2.6f,t);
  MonsterPose bq=bigPose(t+2,.75f-.2f*E(2.2f,3.2f,t)),aq=astPose(S,t+2,lean,reach,grin);
  float k=clampf(t/3.4f,0,1);float push=E(0,1,k)*.75f+k*.25f;S.post.exposure=1.f;
  V3 head=demonJoint(R.ast,astPose(S,5.0f,1.f,0,1),"eyes").T;
  V3 tgEnd=lerp(head,R.flameP,.43f)+V3(.05f,.02f,0);
  setCam(S,lerp(V3(.05f,1.72f,5.3f),V3(tgEnd.x-.12f,tgEnd.y-.14f,2.80f),push),lerp(V3(.05f,1.72f,-.35f),tgEnd,push),32.f-9.f*push,.010f+.006f*push);S.cam.focus=length(head-S.cam.pos);
  float out=E(3.27f,3.34f,t);float amp=(1-out);float squash=E(3.18f,3.30f,t);
  candle(S,t+2.3f,amp,squash);
  poseDemon(S,R.big,bq,t,1);poseDemon(S,R.ast,aq,t,1.f+.5f*E(2.0f,3.2f,t));bigHead(S,R.ast,aq,1.3f);dressDemons(S,bq,aq);
  // the grin widens
  {Xf h=S.inst[R.ast.teeth].xf;V3 c(0,.078f,.15f);float w=.90f+.28f*E(.6f,2.9f,t),hh=1.15f+.85f*E(.6f,2.9f,t);S.inst[R.ast.teeth].xf=h*translate(c+V3(0,0,.052f))*scale(V3(w,hh,1))*translate(-c);S.inst[R.ast.teeth].tint=V3(1.f+.5f*E(2.f,3.2f,t));}
  float pk=E(2.55f,3.0f,t);float open=.085f*(1-E(3.10f,3.30f,t));
  pinchFingers(S,R.ast,R.flameP+V3(.004f,.012f,.01f),pk,open);
  for(int i=37;i<=51;i++)if(R.ast.parts[i]>=0){Xf&x=S.inst[R.ast.parts[i]].xf;float th=1.f+.7f*pk;x.X=x.X*th;x.Z=x.Z*th;} // thicker while it is the subject
  S.post.bloom=.20f;S.post.exposure=1.08f*(1-.8f*out);for(int id:{R.winL})S.lights[id].on=out<.5f;S.post.fade=t>=3.365f?0.f:1.f;
}

// ====================================================================== street outside the fence
struct Street{ Actor man; int cas=-1; InkPour pour; Tendrils climb; int sodium=-1,fill=-1,rim=-1,eyeKey=-1,headL=-1; std::vector<int> wheel,wheelSpokes; V3 wheelC; std::vector<int> sweat; std::vector<int> drops; } T;
constexpr float SC=1.03f;
const V3 SPOT(0.0f,0.f,0.15f);const float YAW=-.78f; // where he ends up and the way he faces

Mesh inkRibbon(int mat,uint32_t sd){const int nr=40,na=20;std::vector<std::vector<V3>> rows;float ph=rnd(sd,1)*6.28f,ph2=rnd(sd,2)*6.28f,wa=1.3f+1.3f*rnd(sd,3),tw=(rnd(sd,4)<.5f?-1:1)*(3.f+3.f*rnd(sd,5));
  for(int i=0;i<=nr;i++){float u=i/(float)nr;float cx=wa*std::sin(u*4.6f+ph)*u,cz=wa*.8f*std::cos(u*3.9f+ph2)*u;
    float r=std::pow(1-u,.65f)*(1.f+.55f*(noise3(V3(u*9.f,sd*.7f,0),141)-.5f))+1.1f*smooth(.14f,0,u)+.03f;float an=u*tw+ph;V3 ax(std::cos(an),0,std::sin(an)),bx(-ax.z,0,ax.x);std::vector<V3> row;
    for(int j=0;j<na;j++){float a=2*PI*j/na;float n=.8f+.4f*noise3(V3(std::cos(a)*1.4f,u*6.f+sd,std::sin(a)*1.4f),142);row.push_back(V3(cx,u,cz)+(ax*(std::cos(a)*r*1.25f)+bx*(std::sin(a)*r*.42f))*n);}rows.push_back(row);}
  V3 top(wa*std::sin(4.6f+ph),1.04f,wa*.8f*std::cos(3.9f+ph2));return gridWrap(rows,V3(0,-.02f,0),top,mat);}
void streetBuild(Scene&S){
  T=Street();
  int road=mkMat(S,openm::asphalt,hex(0x2A2F30),hex(0x6B7270),0,.9f,1.f);
  int conc=mkMat(S,remm::paint,hex(0x6A6E69),0,0,.85f),metal=mkMat(S,remm::noink,hex(0x6E7A76),0,0,.4f),pole=mkMat(S,remm::paint,hex(0x222C2A),0,0,.45f,.3f),
      wood=mkMat(S,openm::board,hex(0x4A3B2E),0,0,.8f,1.f);
  addM(S,box(V3(30,.1f,30),road),translate(V3(0,-.1f,0)));
  for(int i=-9;i<=9;i++)addM(S,rbox(V3(.59f,.07f,.14f),.2f,conc,3),translate(V3(i*1.2f,.03f,-1.62f)));
  // kerb-side litter: pebbles, paper cups, a flyer
  {int pb=S.addMesh(ellipsoid(V3(.02f,.012f,.016f),conc,8));for(int i=0;i<160;i++){V3 p((rnd(31,i)-.5f)*7,.008f,(rnd(31,i+500)-.45f)*4.5f);S.add(pb,translate(p)*rotY(i*1.3f)*scale(V3(.4f+rnd(31,i+900))),i);}
   int cup=mkMat(S,remm::paint,hex(0xC9BFB0),0,0,.7f),red=mkMat(S,remm::paint,hex(0x8A2A2A),0,0,.7f);
   int cm=S.addMesh(lathe({{.001f,0,0},{.028f,0,0},{.040f,.11f,0},{.034f,.11f,0},{.001f,.02f,0}},cup,16));S.add(cm,translate(V3(-1.55f,.035f,-.9f))*rotZ(1.45f)*rotY(.4f));S.add(cm,translate(V3(1.35f,.035f,-1.25f))*rotX(1.5f)*rotZ(.7f));
   addM(S,box(V3(.09f,.002f,.12f),red),translate(V3(.9f,.006f,.95f))*rotY(.6f));addM(S,box(V3(.09f,.002f,.12f),cup),translate(V3(-1.05f,.005f,.55f))*rotY(-.3f));}
  // chain-link fence with posts and rails
  {Mesh w;const float x0=-7,x1=7,y0=.12f,y1=2.15f,sp=.135f,z=-1.78f;
   for(int dir=-1;dir<=1;dir+=2)for(float c=x0-(y1-y0);c<x1+(y1-y0);c+=sp){ // wire x = c + dir*(y-y0)
       float ya=y0,yb=y1;if(dir>0){ya=std::max(y0,y0+(x0-c));yb=std::min(y1,y0+(x1-c));}else{ya=std::max(y0,y0+(c-x1));yb=std::min(y1,y0+(c-x0));}
       if(yb-ya<.03f)continue;V3 a(c+dir*(ya-y0),ya,z+dir*.004f),b(c+dir*(yb-y0),yb,z+dir*.004f);append(w,sweep({a,(a+b)*.5f,b},{.0052f,.0052f,.0052f},metal,4));}
   addM(S,w);
   int pm=S.addMesh(cylinder(.035f,2.3f,pole,14)),cap=S.addMesh(sphere(.045f,pole,12));
   for(int i=-4;i<=4;i++){float x=i*1.9f-.95f;S.add(pm,translate(V3(x,0,z-.02f)));S.add(cap,translate(V3(x,2.31f,z-.02f)));}
   addM(S,rbox(V3(7,.022f,.022f),.9f,pole,3),translate(V3(0,2.18f,z)));addM(S,rbox(V3(7,.012f,.012f),.9f,pole,3),translate(V3(0,.13f,z)));
   // wooden boarding at the far left end, torn posters
   for(int i=0;i<16;i++)addM(S,rbox(V3(.09f,1.05f+.08f*rnd(41,i),.02f),.15f,wood,2),translate(V3(-3.0f-i*.19f,1.08f,-1.70f)),i,V3(.6f+.8f*rnd(42,i)));
   int po=mkMat(S,remm::paint,hex(0xB9A27A),0,0,.9f),po2=mkMat(S,remm::paint,hex(0x8A3240),0,0,.9f);
   addM(S,box(V3(.22f,.30f,.004f),po),translate(V3(-3.45f,1.45f,-1.66f))*rotZ(.05f));addM(S,box(V3(.19f,.09f,.005f),po2),translate(V3(-3.45f,1.62f,-1.655f))*rotZ(.05f));}
  // the carnival behind: striped tents, string lights, a ferris wheel, all thrown out of focus
  {int tm=mkMat(S,openm::tent,hex(0xB23A4A),hex(0xE8D2A8),.09f),tm2=mkMat(S,openm::tent,hex(0x1F8C84),hex(0xE8D2A8),.08f);
   struct Tn{float x,z,r,h;int m;} tn[]={{-6,-11,2.2f,2.0f,0},{-1.2f,-15,2.6f,2.4f,1},{4.6f,-10.5f,2.0f,1.9f,0},{9,-16,3,2.6f,1},{-11,-17,3,2.6f,1}};
   for(auto&q:tn){int m=q.m?tm2:tm;addM(S,lathe({{q.r*.82f,0,0},{q.r*.82f,q.h*.62f,0},{q.r*1.05f,q.h*.66f,0},{q.r*.55f,q.h*1.05f,0},{.04f,q.h*1.55f,0}},m,56),translate(V3(q.x,0,q.z)));}
   const uint32_t cols[5]={0xFFD166,0xFF9F45,0xFF5A6E,0x2EC4B6,0xFFF1C8};std::vector<int> bm;
   for(int c=0;c<5;c++)bm.push_back(S.addMesh(sphere(.042f,mkMat(S,remm::glow,V3(1),hex(cols[c]),16.f),8)));
   // strings in shallow catenaries
   struct Sg{V3 a,b;float sag;int n;} sg[]={{{-9,3.3f,-6},{-2,3.0f,-7},.5f,22},{{-2,3.0f,-7},{4,3.4f,-6.5f},.55f,20},{{4,3.4f,-6.5f},{11,3.0f,-8},.5f,20},{{-8,2.0f,-9},{-1,2.3f,-10},.35f,18},{{1,2.1f,-9},{8,2.4f,-11},.4f,18}};
   int k=0;for(auto&g:sg){for(int i=0;i<=g.n;i++){float u=i/(float)g.n;V3 p=lerp(g.a,g.b,u);p.y-=g.sag*4*u*(1-u);int id=S.add(bm[(k*7+i)%5],translate(p),i);S.inst[id].shadow=false;}k++;}
   // scattered stall lamps
   for(int i=0;i<70;i++){V3 p((rnd(51,i)-.5f)*26,.5f+2.6f*rnd(51,i+100)*rnd(51,i+200),-8-12*rnd(51,i+300));int id=S.add(bm[hashu(i*13+5)%5],translate(p)*scale(V3(.6f+.8f*rnd(51,i+400))),i);S.inst[id].shadow=false;}
   // ferris wheel
   T.wheelC=V3(-7.5f,4.2f,-21);
   for(int i=0;i<64;i++){int id=S.add(bm[(i/4)%2?0:4],Xf(),i);S.inst[id].shadow=false;T.wheel.push_back(id);}
   for(int i=0;i<12*7;i++){int id=S.add(bm[(i/7)%3==0?2:((i/7)%3==1?3:1)],Xf(),i);S.inst[id].shadow=false;T.wheelSpokes.push_back(id);}}
  // street lamp (sodium) with a hood reaching over the pavement
  {V3 base(1.95f,0,-1.25f);addM(S,cylinder(.07f,3.75f,pole,16),translate(base));addM(S,cylinder(.11f,.35f,pole,16),translate(base));
   addM(S,sweep(bezPts(base+V3(0,3.72f,0),base+V3(0,4.25f,0),base+V3(-.45f,4.3f,.35f),base+V3(-.95f,4.05f,.65f),10),std::vector<float>(11,.045f),pole,10));
   V3 h=base+V3(-1.0f,4.0f,.68f);addM(S,lathe({{.001f,.14f,0},{.10f,.11f,0},{.24f,0,0},{.21f,0,0},{.001f,.06f,0}},pole,32),translate(h));
   int bulb=mkMat(S,remm::glow,V3(1),hex(0xFFB24A),14.f);int id=addM(S,ellipsoid(V3(.12f,.05f,.12f),bulb,20),translate(h+V3(0,.015f,0)));S.inst[id].shadow=false;
   T.sodium=addLamp(S,K_SPOT_WARM,h+V3(0,-.10f,0),1,normalize(V3(-.14f,-1,-.05f)));
   Light&l=S.lights[T.sodium];l.power=hex(0xE8A33D)*120.f;l.cosIn=std::cos(.42f);l.cosOut=std::cos(.78f);l.volume=1.5f;l.radius=.10f;}
  // carnival spill: warm backlight through the fence, cool fill from the road side
  addLamp(S,K_BULB,V3(-3.2f,2.6f,-4.5f),3.2f);addLamp(S,K_BULB,V3(3.4f,2.4f,-5.0f),2.6f);
  T.rim=addLamp(S,K_RIM_WARM,V3(-1.7f,1.9f,-1.25f),1.6f);
  T.eyeKey=addLamp(S,K_FILL_COOL,V3(1.7f,2.2f,2.0f),1);S.lights[T.eyeKey].power=V3(.95f,.68f,.42f)*4.2f;
  T.fill=addLamp(S,K_FILL_COOL,V3(-1.6f,1.5f,3.2f),1.5f);S.lights[T.fill].power=V3(.20f,.42f,.40f)*3.0f;
  // the man, his case, the ink
  {size_t m0=S.mats.size();T.man=addActor(S,C_HOST,1);for(size_t i=m0;i<S.mats.size();i++)if(S.mats[i].fn==remm::eye){S.mats[i].a=hex(0xA88A66);S.mats[i].emit*=.62f;}}T.cas=addBriefcaseProp(S);S.inst[T.cas].visible=false;
  {size_t m0=S.mats.size();T.pour=addInkPour(S,SPOT+V3(.02f,0,-.05f),.95f,hex(0x3B1A5A),100,11);
   for(size_t i=m0;i<S.mats.size();i++)if(S.mats[i].fn==remm::inkRim){S.mats[i].fn=openm::ink;S.mats[i].emit=2.0f;S.mats[i].p0=5.0f;}
   {int m=mkMat(S,openm::ink,hex(0x050208),hex(0x6A35A0),1.8f,.7f,4.0f);int sm=S.addMesh(sphere(1,m,10));for(int i=0;i<110;i++){int id=S.add(sm,Xf(),i);S.inst[id].visible=false;T.drops.push_back(id);}}}
  {int mi=mkMat(S,openm::ink,hex(0x050208),hex(0x7A3FC0),2.2f,.7f,4.0f,13.f);int rm[4];for(int k=0;k<4;k++)rm[k]=S.addMesh(inkRibbon(mi,100+k*7));
   for(size_t i=0,n=0;i<T.pour.blob.size();i++)if(T.pour.kind[i]==0)S.inst[T.pour.blob[i]].mesh=rm[(n++)%4];}
  // keep the foreground low so the man stays readable; tall streams rise behind and beside him
  for(size_t i=0;i<T.pour.blob.size();i++){bool front=T.pour.off[i].z>SPOT.z-.02f;if(T.pour.kind[i]==0){T.pour.r[i]*=.80f;T.pour.h[i]*=front?.34f:1.05f;}else{T.pour.h[i]*=.7f;T.pour.r[i]*=.8f;}}
  {size_t m0=S.mats.size();T.climb=addTendrils(S,10,16,hex(0x6A35A0));for(size_t i=m0;i<S.mats.size();i++)if(S.mats[i].fn==remm::rimGlow){S.mats[i].fn=openm::ink;S.mats[i].emit=1.1f;S.mats[i].p0=3.2f;}}
  // sweat beads for the close-up
  {int w=mkMat(S,remm::wet,hex(0xC8D4DC),0,0,.05f);int sm=S.addMesh(ellipsoid(V3(.0016f,.0026f,.0012f),w,12));for(int i=0;i<5;i++){int id=S.add(sm,Xf(),i);S.inst[id].visible=false;S.inst[id].shadow=false;T.sweat.push_back(id);}}
  look(S,L_STREET_SODIUM);
  S.env.fog=.030f;S.env.zenith=hex(0x10161A)*.35f;S.env.horizon=hex(0x4A3A4A)*.22f;S.env.stars=.15f;
  S.post.bloom=.20f;S.post.sat=.86f;
}

void carnivalAnim(Scene&S,float t){float a0=t*.22f;V3 c=T.wheelC;
  for(size_t i=0;i<T.wheel.size();i++){float a=a0+2*PI*i/T.wheel.size();S.inst[T.wheel[i]].xf=translate(c+V3(std::cos(a)*3.7f,std::sin(a)*3.7f,0))*scale(V3(1.3f));}
  for(size_t i=0;i<T.wheelSpokes.size();i++){float a=a0+2*PI*(i/7)/12.f;float r=.55f+(i%7)*.48f;S.inst[T.wheelSpokes[i]].xf=translate(c+V3(std::cos(a)*r,std::sin(a)*r,.05f));}}

// planar two-bone IK in the leg's sagittal plane: hip (z,y), ankle (z,y) -> thigh pitch (forward +) and knee bend
void legIK(float hz,float hy,float az,float ay,float&lx,float&kb){const float a=.40f,b=.39f;float dz=az-hz,dy=ay-hy;float L=clampf(std::sqrt(dz*dz+dy*dy),std::fabs(a-b)+.02f,(a+b)*.9995f);
  float base=std::atan2(dz,-dy);float al=std::acos(clampf((a*a+L*L-b*b)/(2*a*L),-1,1));float in=std::acos(clampf((a*a+b*b-L*L)/(2*a*b),-1,1));lx=base+al;kb=PI-in;}
// put a palm on a world point by searching shoulder pitch / spread / elbow
void armReach(PersonPose&p,int e,V3 target,float k){
  if(k<=0)return;V3 a(1.0f,0,.25f);float eb=.5f;
  auto cost=[&](V3 av,float el){PersonPose q=p;if(e){q.armR=av;q.elbowR=el;}else{q.armL=av;q.elbowL=el;}V3 h=actorJoint(T.man,q,e?"handR":"handL").T;V3 d=h-target;return dot(d,d)+.003f*(el-.45f)*(el-.45f)+.002f*(av.z-.25f)*(av.z-.25f);};
  float step=.45f,best=cost(a,eb);
  for(int it=0;it<9;it++){for(int pass=0;pass<2;pass++){for(int v=0;v<3;v++)for(int sg=-1;sg<=1;sg+=2){V3 na=a;float ne=eb;if(v==0)na.x+=sg*step;else if(v==1)na.z=clampf(na.z+sg*step,-.2f,1.2f);else ne=clampf(ne+sg*step,.05f,2.2f);float c=cost(na,ne);if(c<best){best=c;a=na;eb=ne;}}}step*=.62f;}
  if(e){p.armR=lerp(p.armR,a,k);p.elbowR=lerp(p.elbowR,eb,k);}else{p.armL=lerp(p.armL,a,k);p.elbowL=lerp(p.elbowL,eb,k);}}

const float T_STOP=.70f,T_REL=.80f;
PersonPose manPose(float t){
  V3 fwd(std::sin(YAW),0,std::cos(YAW)),left(std::cos(YAW),0,-std::sin(YAW));
  // walk in, the last step shortening
  float tw=std::min(t,T_STOP+.15f);float s=tw<.45f?tw:.45f+(tw-.45f)-(tw-.45f)*(tw-.45f)/(2*.40f);
  float phase=.55f*s*1.55f+.05f;float back=(.55f*(.45f+.20f)*1.55f+.05f-phase)*walkStride(.9f);
  PersonPose w=walkPose(phase,.9f,t,3);w.spine.x+=.06f;w.neck.x+=.10f; // tired, head low
  w.armL=V3(w.armL.x*.35f,0,.13f);w.elbowL=.10f;w.fingersL=1.15f;
  PersonPose st=idlePose(t,3,.5f);st.armL=V3(.03f,0,.13f);st.elbowL=.10f;st.fingersL=1.15f;st.legL=V3(.10f,0,.05f);st.legR=V3(-.06f,0,.06f);st.spine.x=.08f;st.neck=V3(.08f,0,0);
  float sk=E(.48f,T_STOP+.16f,t);PersonPose p=lerpPose(w,st,sk);
  V3 pos=SPOT-fwd*std::max(0.f,back);
  // the seizure: a sharp gasp upwards (anticipation), then the knees give way
  float gasp=E(.82f,1.02f,t)*(1-E(1.18f,1.42f,t));
  float fall=clampf((t-1.10f)/(1.58f-1.10f),0,1);float fk=fall*fall*(1.7f-.7f*fall);          // hips accelerate like a drop
  float fR=clampf((t-1.20f)/(1.62f-1.20f),0,1);fR=fR*fR*(3-2*fR);                             // right leg lags
  float fL=clampf((t-1.08f)/(1.50f-1.08f),0,1);fL=fL*fL*(3-2*fL);
  float land=t>1.58f?std::exp(-(t-1.58f)*9.f)*std::sin((t-1.58f)*22.f):0.f;                  // impact rebound
  float cat=E(1.52f,1.92f,t);                                                                 // hands catch the ground
  float heave=E(1.70f,2.0f,t)*std::sin((t-1.7f)*11.5f);
  p.brow=lerp(p.brow,1.3f,E(.78f,1.0f,t));float lid=lerp(p.lidL,0.f,E(.80f,.95f,t));lid=std::max(lid,.55f*E(1.45f,1.6f,t)*(1-E(1.75f,1.95f,t)));p.lidL=p.lidR=lid;
  p.mouth=lerp(p.mouth,.75f,E(.84f,1.0f,t))-.25f*std::max(0.f,-heave);p.shiver=.9f*E(.82f,1.0f,t)*(1-.4f*cat);
  p.neck.x=lerp(p.neck.x,-.30f,gasp);p.spine.x=lerp(p.spine.x,-.13f,gasp);p.spine.z=.07f*gasp;
  p.armR=lerp(p.armR,V3(.75f,.3f,.12f),gasp);p.elbowR=lerp(p.elbowR,2.0f,gasp);p.fingersR=lerp(p.fingersR,.9f,gasp);p.fingersL=lerp(p.fingersL,.1f,E(T_REL-.04f,T_REL+.05f,t));
  p.armL=lerp(p.armL,V3(.25f,0,.40f),gasp);p.elbowL=lerp(p.elbowL,.6f,gasp);
  // legs: feet stay planted, knees go to the ground
  float hy=.855f+.012f*gasp-.40f*fk+.030f*std::fabs(land);float hz=.05f*fk-.02f*gasp;
  float ik=E(.92f,1.14f,t);
  if(ik>0){float lxL,kbL,lxR,kbR;
    float azL=lerp(.05f,-.37f,fL),ayL=.07f+.05f*std::sin(fL*PI)+.01f*fL,azR=lerp(-.05f,-.40f,fR),ayR=.07f+.05f*std::sin(fR*PI)+.01f*fR;
    legIK(hz,hy,azL,ayL,lxL,kbL);legIK(hz,hy,azR,ayR,lxR,kbR);
    p.legL.x=lerp(p.legL.x,lxL,ik);p.kneeL=lerp(p.kneeL,kbL,ik);p.legR.x=lerp(p.legR.x,lxR,ik);p.kneeR=lerp(p.kneeR,kbR,ik);
    p.legL.z=lerp(p.legL.z,.10f,fL);p.legR.z=lerp(p.legR.z,.07f,fR);p.footRotL=lerp(p.footRotL,V3(1.25f,.1f,0),fL);p.footRotR=lerp(p.footRotR,V3(1.25f,.1f,0),fR);}
  float walkDrop=p.root.T.y;float drop=lerp(walkDrop,(hy-.86f)*SC,ik);
  Xf sway=p.root;sway.T.y=0;sway.T.x*=1-fk;sway.T.z=hz*SC;
  p.root=translate(pos+V3(0,drop,0))*rotY(YAW)*sway;
  // torso folds late and overshoots; head lags, then lifts for air
  float fold=E(1.22f,1.75f,t);
  p.spine.x=lerp(p.spine.x,1.12f,fold)+.10f*land+.09f*heave;p.spine.z+=.05f*fold*std::sin(t*3.1f);
  p.neck.x=lerp(p.neck.x,.20f,E(1.40f,1.72f,t))-.80f*E(1.95f,2.35f,t)-.06f*heave;p.neck.y=.20f*E(1.95f,2.4f,t);
  p.breath=lerp(p.breath,.5f+.5f*std::sin((t-.9f)*11.5f),E(.9f,1.2f,t));
  p.gazeY=lerp(p.gazeY,-.5f,fold)+.6f*E(2.0f,2.3f,t);p.gazeX=lerp(p.gazeX,0,E(.8f,1.f,t));
  // arms: flail for balance during the drop, then plant the palms
  float bal=E(1.08f,1.30f,t)*(1-cat);
  p.armL=lerp(p.armL,V3(.55f,0,.85f),bal);p.elbowL=lerp(p.elbowL,.8f,bal);p.armR=lerp(p.armR,V3(1.05f,0,.55f),bal);p.elbowR=lerp(p.elbowR,.7f,bal);
  if(cat>0){V3 hl=SPOT+fwd*.48f+left*.23f+V3(0,.05f,0),hr=SPOT+fwd*.55f-left*.25f+V3(0,.05f,0);
    float cl=E(1.52f,1.86f,t),cr=E(1.58f,1.96f,t);
    armReach(p,0,lerp(actorJoint(T.man,p,"handL").T,hl,cl)+V3(0,.10f*std::sin(cl*PI),0),cl);
    armReach(p,1,lerp(actorJoint(T.man,p,"handR").T,hr,cr)+V3(0,.12f*std::sin(cr*PI),0),cr);
    p.wristL=lerp(p.wristL,V3(-.9f,0,0),cl);p.wristR=lerp(p.wristR,V3(-.9f,0,0),cr);p.fingersL=lerp(p.fingersL,.05f,cl);p.fingersR=lerp(p.fingersR,.05f+.5f*E(2.1f,2.4f,t),cr);}
  return p;}

// dropped briefcase: falls from the hand, bounces once, topples flat
void caseAnim(Scene&S,float t){
  if(t<T_REL){S.inst[T.cas].visible=false;T.man.show[X_BRIEFCASE]=true;return;}
  T.man.show[X_BRIEFCASE]=false;S.inst[T.cas].visible=true;
  PersonPose p=manPose(T_REL);Xf g=actorJoint(T.man,p,"gripL",T_REL);
  float tau=t-T_REL;const float g0=9.8f,H=.36f; // handle height above the ground when the case stands on it
  V3 h0=g.T;float fallT=std::sqrt(std::max(.01f,2*(h0.y-H)/g0));
  float y;if(tau<fallT)y=h0.y-.5f*g0*tau*tau;else{float u=tau-fallT;float v=g0*fallT*.24f;float up=v*u-.5f*g0*u*u;y=H+std::max(0.f,up);}
  float bt=fallT+2*g0*fallT*.24f/g0; // bounce over
  V3 fwd(std::sin(YAW),0,std::cos(YAW)),left(std::cos(YAW),0,-std::sin(YAW));
  V3 pos=V3(h0.x,y,h0.z)+fwd*(.10f*std::min(tau,bt))+left*(.22f*std::min(tau,bt));
  // topple sideways about its bottom edge
  float u=clampf((tau-fallT*1.1f)/.36f,0,1);float ang=u*u*(PI/2);if(tau>fallT*1.1f+.36f){float v=tau-fallT*1.1f-.36f;ang=PI/2-.13f*std::exp(-v*9.f)*std::fabs(std::sin(v*17.f));}
  float tilt=.12f*std::min(1.f,tau/std::max(fallT,.01f));
  V3 edge=pos+V3(0,-H,0);
  S.inst[T.cas].xf=translate(edge+V3(0,.045f*u,0))*rotY(YAW+.15f)*rotZ(-ang-tilt*(1-u))*translate(V3(0,H,0));}

// droplets torn upward out of the pool: they accelerate as they rise and stretch into streaks
void inkRain(Scene&S,float t,float amt){for(size_t i=0;i<T.drops.size();i++){int id=T.drops[i];float ph=rnd(71,(int)i),ph2=rnd(72,(int)i),ph3=rnd(73,(int)i);
    float u=std::fmod(t*(.55f+.7f*ph3)+ph2,1.f);float a=2*PI*ph,rr=.22f+.72f*std::sqrt(ph2);
    V3 p=SPOT+V3(std::cos(a)*rr,u*u*(.6f+1.5f*ph3),std::sin(a)*rr*(std::sin(a)>0?.75f:1.f));
    float r=(.008f+.022f*ph*ph)*(1-u*.7f)*smooth(0,.08f,u);bool vis=amt>ph3*.8f&&r>.001f;S.inst[id].visible=vis;if(!vis)continue;
    Xf x=translate(p)*scale(V3(r,r*(1.3f+3.f*u),r));S.inst[id].xf=x;S.inst[id].tint=inverse(x).p(S.cam.pos);}}
// ink climbing: strands spiral from the pool up round thighs and waist
void inkClimb(Scene&S,const PersonPose&p,float t,float grow){
  V3 knL=actorJoint(T.man,p,"kneeL").T,knR=actorJoint(T.man,p,"kneeR").T,pel=actorJoint(T.man,p,"pelvis").T,ftL=actorJoint(T.man,p,"footL").T,ftR=actorJoint(T.man,p,"footR").T;
  if(grow<=0){for(int id:T.climb.seg)S.inst[id].visible=false;return;}
  poseTendrils(S,T.climb,[&](int i,float u,V3&q,float&r){
    int e=i&1;V3 kn=e?knR:knL,ft=e?ftR:ftL;float ph=rnd(61,i)*6.28f,dirs=(i%4<2)?1.f:-1.f;
    V3 a=(i%3==0?ft:kn);a.y=0;a=a+V3(std::cos(ph)*.30f,0,std::sin(ph)*.30f);
    V3 b=kn+V3(0,.02f,0),c=lerp(kn,pel,.95f),d=pel+V3(0,.16f+.22f*rnd(62,i),0);
    V3 axis=u<.34f?lerp(a,b,u/.34f):u<.75f?lerp(b,c,(u-.34f)/.41f):lerp(c,d,(u-.75f)/.25f);
    float rr=(u<.34f?lerp(.02f,.10f,u/.34f):u<.75f?.105f:.175f)+.012f*std::sin(u*17+t*5+i);
    float an=ph+dirs*u*9.f+t*1.6f;V3 ax=normalize(c-b+V3(0,.001f,0));V3 sx=normalize(cross(ax,V3(.3f,0,1))),sz=cross(ax,sx);
    q=axis+(sx*std::cos(an)+sz*std::sin(an))*rr;q.y=std::max(q.y,.012f);
    r=(.020f+.018f*rnd(63,i))*(1-.75f*u)+.004f+.006f*std::max(0.f,std::sin(u*22-t*7+i));
  },grow);}

void t07(Scene&S,float t){
  float k=E(.2f,2.5f,t),dk=E(1.05f,1.75f,t);
  V3 pos=lerp(V3(.55f,1.12f,4.05f),V3(-.70f,.62f,2.45f),k);V3 tg=lerp(V3(.12f,1.02f,0),V3(-.05f,.60f,.15f),dk);tg.x-=.06f*E(0,1.2f,t);
  float sh=t>1.56f?std::exp(-(t-1.56f)*11.f):0.f;pos.y+=.022f*sh*std::sin(t*70.f);tg.y+=.018f*sh*std::sin(t*61.f);
  pos=pos+V3(.010f*nz(t*1.7f,71),.008f*nz(t*1.9f,72),0);
  setCam(S,pos,tg,35,.038f,0,.02f*E(1.1f,2.4f,t));
  PersonPose p=manPose(t);caseAnim(S,t);poseActor(S,T.man,p,t);S.cam.focus=length(actorJoint(T.man,p,"head",t).T-pos);
  poseInkPour(S,T.pour,.90f*E(1.15f,2.35f,t),t*1.35f);
  inkClimb(S,p,t,.93f*E(1.55f,2.5f,t));inkRain(S,t,E(1.35f,2.0f,t));
  carnivalAnim(S,t);for(int id:T.sweat)S.inst[id].visible=false;
  Light&l=S.lights[T.sodium];float fl=1-.35f*E(.80f,.84f,t)*(1-E(.90f,.94f,t))-.45f*E(1.56f,1.60f,t)*(1-E(1.64f,1.70f,t));l.power=hex(0xE8A33D)*(120.f*fl);
}

void t08(Scene&S,float t){
  // kneeling, upright again, straining: freeze the body late in the fall and lift the head
  float bt=2.05f+t*.10f;PersonPose p=manPose(2.30f);
  p.spine=V3(.26f,0,.02f);p.neck=V3(-.06f+.02f*nz(t*2.f,81),.04f*nz(t*1.3f,82),.03f);p.breath=.5f+.5f*std::sin(t*13.f);
  float k1=E(.12f,.66f,t),red=E(.80f,1.13f,t);
  p.shiver=.35f+.35f*k1;p.lidL=p.lidR=lerp(.08f,0.f,k1);p.brow=1.1f;p.mouth=.35f;p.gazeY=0;
  p.gazeX=(t<.66f?.07f*nz(t*14.f,83):.02f*nz(t*20.f,83));p.gazeY=(t<.66f?.06f*nz(t*13.f,84):0.f);
  S.inst[T.cas].visible=false;T.man.show[X_BRIEFCASE]=false;T.man.show[X_GLASSES]=false;
  T.man.pupil=lerp(1.15f,.26f,k1)+.05f*std::sin(t*31.f)*(1-red)*k1;T.man.pupil=lerp(T.man.pupil,.55f,red);T.man.eyeGlow=1;
  poseActor(S,T.man,p,bt,red);
  Xf eyes=actorJoint(T.man,p,"eyes",bt),eL=actorJoint(T.man,p,"eyeL",bt),eR=actorJoint(T.man,p,"eyeR",bt);
  float push=E(0,1.5f,t)*.7f+t/1.5f*.3f;float d=lerp(.62f,.47f,push)-.02f*E(.80f,.95f,t);
  V3 dirc=normalize(eyes.Z+eyes.X*.12f-eyes.Y*.02f);V3 tg=eyes.T+eyes.Y*(-.002f);
  V3 pos=tg+dirc*d;float jit=.0006f+.0016f*E(.80f,.9f,t)*(1-E(1.0f,1.4f,t));pos=pos+V3(jit*nz(t*17.f,85),jit*nz(t*19.f,86),0);
  setCam(S,pos,tg,11.6f,.0065f,0,-.035f);
  V3 near=length(eL.T-pos)<length(eR.T-pos)?eL.T:eR.T;S.cam.focus=length(near-pos)+.004f;
  // key: sodium from above, a low amber kicker and a cool side fill so the whites read
  S.lights[T.eyeKey].on=false;Light&fl=S.lights[T.fill];fl.pos=eyes.T+eyes.Z*.8f+eyes.X*.55f-eyes.Y*.35f;fl.power=V3(.42f,.55f,.60f)*(.30f*(1-.4f*red));
  Light&rm=S.lights[T.rim];rm.pos=eyes.T-eyes.Z*.35f-eyes.X*.55f+eyes.Y*.18f;rm.power=V3(.30f,.75f,.72f)*.9f;
  Light&so=S.lights[T.sodium];so.pos=eyes.T+eyes.Z*.95f+eyes.Y*.20f-eyes.X*.12f;so.dir=normalize(eyes.T-so.pos);so.power=hex(0xE8A33D)*(.82f*(1-.12f*red));so.cosIn=.93f;so.cosOut=.75f;so.volume=.15f;
  // sweat beads crawl down the temple and nose bridge
  const float sx[5]={-.074f,.071f,-.062f,.012f,.060f},sy[5]={.022f,.034f,-.030f,.030f,-.036f};
  for(int i=0;i<5;i++){float y=sy[i]-.012f*t*(.5f+rnd(91,i))-(i==0?.010f*E(.5f,1.4f,t):0.f);float x=sx[i];float zz=std::sqrt(std::max(0.f,1-x*x/(.087f*.087f)-y*y/(.134f*.134f)));
    Xf hd=actorJoint(T.man,p,"head",bt);float z=.099f*zz*SC;S.inst[T.sweat[i]].xf=translate(hd.T+hd.X*x*SC+hd.Y*y*SC+hd.Z*(z+.001f))*translate(V3(0));S.inst[T.sweat[i]].visible=true;}
  poseInkPour(S,T.pour,.9f,t*1.35f+3);inkClimb(S,p,t+3,.93f);inkRain(S,t+3,1);carnivalAnim(S,t+2.5f);
  S.post.bloom=.17f+.16f*red;S.post.vignette=.55f;S.post.chroma=.35f*E(.80f,.9f,t)*(1-E(1.0f,1.35f,t));S.env.fog=.012f;
}

RegShot s1({"T01",2.0f,roomBuild,t01});
RegShot s2({"T02",3.5f,roomBuild,t02});
RegShot s7({"T07",2.5f,streetBuild,t07});
RegShot s8({"T08",1.5f,streetBuild,t08});
}
