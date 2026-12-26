// REMENENCE demons: Astrek, Monster-Claire, Big demon. Smooth meshes on a MonsterPose-driven rig (same pose semantics and bone lengths as vf::Monster).
#include "rem_int.h"
#include <cstring>
namespace rem {
static constexpr float PX=1.f/64;
static constexpr float PELH=98*PX,SEG=17*PX,NSEG=11*PX,HIPX=8.5f*PX,THIGH=50*PX,SHIN=47*PX,ANK=5*PX,SHX=17.5f*PX,SHY=9*PX,UA=50*PX,FA=52*PX,PALM=6.5f*PX;
enum{ D_PEL,D_S1,D_S2,D_S3,D_S4,D_N1,D_N2,D_N3,D_HEAD,D_JAW,D_UAL,D_UAR,D_FAL,D_FAR,D_PALML,D_PALMR,D_THL,D_THR,D_SHL,D_SHR,D_FTL,D_FTR,D_F0,D_FEND=D_F0+30,D_EYEL=D_FEND,D_EYER,D_TEETH,D_COUNT };
struct DRig{ Xf x[D_COUNT]; Xf head,chest,pel,sh[2],palm[2],tip[2],hj; };
static float jerk(float t,int k){float a=noise3(V3(t*6.f,k*3.7f,.5f),k+40)*2-1;return a*a*a;}
static void ik(V3 a,V3 b,V3 pole,float l1,float l2,V3&mid,V3&end){V3 d=b-a;float L=length(d);V3 dir=L>1e-5f?d/L:V3(0,-1,0);L=clampf(L,std::fabs(l1-l2)+1e-3f,(l1+l2)*.999f);
  float ca=clampf((l1*l1+L*L-l2*l2)/(2*l1*L),-1,1),sa=std::sqrt(1-ca*ca);V3 pp=pole-dir*dot(pole,dir);if(length(pp)<1e-5f){pp=std::fabs(dir.y)<.9f?V3(0,1,0):V3(1,0,0);pp=pp-dir*dot(pp,dir);}pp=normalize(pp);
  mid=a+dir*(l1*ca)+pp*(l1*sa);end=a+dir*L;}
struct DDims{ float sc=1,fing=1; };
static DRig solveD(const MonsterPose&q,float t,float S,float fl){DRig r;auto T=[](float x,float y,float z){return translate(V3(x,y,z));};float tw=q.twitch;auto J=[&](int k,float a){return tw>0?tw*a*jerk(t,k):0.f;};
  Xf R0=q.root*scale(V3(S));Xf pel=R0*T(J(1,.02f),PELH*q.height,0)*eul(q.pelvis);r.pel=pel;r.x[D_PEL]=pel;
  static const float w[4]={.20f,.24f,.28f,.28f};Xf f=pel*T(0,6*PX,0);for(int i=0;i<4;i++){V3 e=q.spine*w[i]+V3(J(2+i,.05f),J(6+i,.06f),J(10+i,.05f));f=f*eul(e);r.x[D_S1+i]=f;if(i<3)f=f*T(0,i==0?SEG-3*PX:SEG,0);}
  Xf s4=f;float br=q.breath;r.x[D_S4]=s4*scale(V3(1+.02f*br,1+.01f*br,1+.07f*br));r.chest=s4*T(0,10*PX,10*PX);
  Xf n=s4*T(0,16.5f*PX,-1.5f*PX);V3 ne=q.neck+V3(J(14,.10f),J(15,.12f),J(16,.10f));for(int i=0;i<3;i++){n=n*eul(ne*(1/3.f));r.x[D_N1+i]=n;n=n*T(0,NSEG,0);}
  Xf hj=n*eul(q.head+V3(J(17,.12f),J(18,.16f),J(19,.18f)));r.hj=hj;r.x[D_HEAD]=hj;r.x[D_JAW]=hj*T(0,.02f,.02f)*rotX(.55f*clampf(q.jaw,0,1))*T(0,-.02f,-.02f);r.x[D_EYEL]=r.x[D_EYER]=r.x[D_TEETH]=hj;
  r.head=hj*T(0,.12f,.06f);
  for(int e=0;e<2;e++){float s=e?-1:1;V3 tg=e?q.handR:q.handL,dir=normalize(e?q.handRdir:q.handLdir),up=e?q.handRup:q.handLup;Xf hand=frameYZ(-dir,up,V3(0));V3 wt=tg+hand.Y*(PALM*S);
    V3 s0=s4.p(V3(SHX*s,SHY+J(20+e,.03f),0));r.sh[e]=translate(s0);V3 mid,end;ik(s0,wt,R0.v(e?q.elbowR:q.elbowL),UA*S,FA*S,mid,end);
    r.x[D_UAL+e]=frameYZ(s0-mid,R0.v(V3(0,0,1)),s0)*scale(V3(S));r.x[D_FAL+e]=frameYZ(mid-end,hand.Z,mid)*scale(V3(S));hand.T=end-hand.Y*(PALM*S);r.x[D_PALML+e]=hand*scale(V3(S));r.palm[e]=hand;
    float cu=e?q.curlR:q.curlL,pt=e?q.pointR:q.pointL;
    for(int d=0;d<5;d++){bool th=d==4;float c=clampf(cu+J(30+e*5+d,.35f)+.05f*(d-1.5f)*(1-cu),-.2f,1.1f);if(d==0)c=lerp(c,-.06f,pt);float a0=c*1.2f,a1=c*1.5f,a2=c*.8f+.06f;Xf b;
      float L0=.105f*fl,L1=.085f*fl,L2=.065f*fl;if(th){L0*=.7f;L1*=.7f;L2*=.7f;}
      if(!th){float x=-s*(.034f-d*.022f);b=hand*scale(V3(S))*T(x,-.06f,0)*rotZ(s*(1.5f-d)*.07f*(1-cu))*rotX(a0);}
      else{b=hand*scale(V3(S))*T(-s*.038f,-.01f,-.008f)*rotZ(-s*(.8f-.4f*c))*rotX(.2f+.6f*c);}
      int o=D_F0+e*15+d*3;r.x[o]=b;Xf b1=b*T(0,-L0,0)*rotX(a1);r.x[o+1]=b1;Xf b2=b1*T(0,-L1,0)*rotX(a2);r.x[o+2]=b2;if(d==0)r.tip[e]=b2*T(0,-L2,0);}}
  for(int e=0;e<2;e++){float s=e?-1:1;V3 fp=e?q.footR:q.footL;V3 an=R0.p(fp+V3(0,ANK,0));V3 hip=pel.p(V3(HIPX*s,-3*PX,0)),mid,end;ik(hip,an,R0.v(e?q.kneeR:q.kneeL),THIGH*S,SHIN*S,mid,end);
    V3 fz=R0.v(V3(0,0,1));r.x[D_THL+e]=frameYZ(hip-mid,fz,hip)*scale(V3(S));r.x[D_SHL+e]=frameYZ(mid-end,fz,mid)*scale(V3(S));Xf ft=unscaleXf(R0);ft.T=end;r.x[D_FTL+e]=ft*rotY(s*.2f)*rotX(clampf(fp.y*2.2f,0,.9f))*scale(V3(S));}
  return r;}
static Mesh hornM(int mat,float s,float len,float r0,float curl,float up){std::vector<V3> P;std::vector<float> R;int k=20;for(int i=0;i<=k;i++){float t=i/(float)k;float a=t*curl;
  P.push_back(V3(s*(.02f+.10f*t*len),up*std::sin(a)*len*.55f+t*.08f*len,-std::sin(a*.5f)*len*.25f-t*len*.95f*std::cos(a*.3f)));R.push_back(r0*std::pow(1-t,.9f)+.002f);}return sweep(P,R,mat,12);}
static Mesh capsuleBetween(float r0,float r1,float L,int mat){return capsule(r0,r1,L,mat,18);}
Demon addDemon(Scene&S,DemonKind k){Demon d;d.kind=k;for(int i=0;i<146;i++)d.m.parts.push_back(S.add(-1,Xf()));
  V3 skinC=k==D_BIG?hex(0x1A0A0E):k==D_ASTREK?hex(0x0A0610):hex(0x050208);
  int body=k==D_MONSTER_CLAIRE?mkMat(S,remm::cracks,hex(0x060308),hex(0xC1121F),5.f,.3f,6.f,.028f):mkMat(S,remm::paint,skinC,0,0,.6f,.08f);
  int horn=mkMat(S,remm::paint,k==D_BIG?hex(0x241510):hex(0x120C14),0,0,.3f,.5f);
  V3 eyeC=k==D_BIG?V3(1.f,.32f,.08f):hex(0xFF2A3A);int eye=mkMat(S,remm::glow,V3(1),eyeC,28.f);
  int tooth=mkMat(S,remm::glow,V3(1),k==D_BIG?V3(1.f,.55f,.25f):V3(1.f,.86f,.70f),5.f);int mouthIn=mkMat(S,remm::glow,V3(0),k==D_MONSTER_CLAIRE?hex(0xC1121F):V3(1.f,.25f,.06f),k==D_BIG?6.f:3.f);
  float thin=k==D_ASTREK?.85f:k==D_BIG?2.1f:1.30f;d.sc=k==D_ASTREK?1.f:k==D_BIG?1.05f:.80f;float fl=k==D_ASTREK?1.35f:k==D_BIG?.8f:1.1f;
  Mesh m[D_COUNT];
  m[D_PEL]=ellipsoid(V3(.17f,.13f,.12f)*thin,body,24);
  float segR[4]={.12f,.13f,.15f,.18f};for(int i=0;i<4;i++){m[D_S1+i]=ellipsoid(V3(segR[i]*1.3f*thin,SEG*1.35f,segR[i]*.95f*thin),body,24);for(auto&p:m[D_S1+i].P)p.y+=SEG*.5f;}
  { Mesh c=ellipsoid(V3(.20f,.20f,.13f)*thin,body,28);for(auto&p:c.P)p.y+=.12f;append(m[D_S4],c);append(m[D_S4],ellipsoid(V3(.09f,.07f,.07f)*thin,body,16),translate(V3(SHX*.9f,SHY,0)));append(m[D_S4],ellipsoid(V3(.09f,.07f,.07f)*thin,body,16),translate(V3(-SHX*.9f,SHY,0)));}
  for(int i=0;i<3;i++){m[D_N1+i]=capsule(.042f*std::sqrt(thin),.045f*std::sqrt(thin),NSEG,body,16);for(auto&p:m[D_N1+i].P)p.y+=NSEG;}
  // head
  Mesh&H=m[D_HEAD];Mesh&Jw=m[D_JAW];Mesh&E=m[D_EYEL];Mesh&Tt=m[D_TEETH];
  if(k==D_ASTREK){ append(H,ellipsoid(V3(.105f,.140f,.125f),body,32),translate(V3(0,.13f,.04f)));append(H,ellipsoid(V3(.085f,.06f,.11f),body,24),translate(V3(0,.07f,.11f)));
    for(int s=-1;s<=1;s+=2){append(H,hornM(horn,s,1.25f,.045f,1.0f,.45f),translate(V3(s*.05f,.22f,.07f))*rotX(-.05f));append(E,ellipsoid(V3(.020f,.007f,.006f),eye,14),translate(V3(s*.040f,.135f,.155f))*rotZ(s*.35f));}
    for(int s=-1;s<=1;s+=2)for(int i=0;i<3;i++)append(H,hornM(horn,s,.28f+.08f*i,.011f,.7f,.6f),translate(V3(s*.035f,.22f-.035f*i,-.03f-.03f*i))*rotY(s*(.15f+.12f*i)));
    append(Jw,ellipsoid(V3(.08f,.035f,.10f),body,20),translate(V3(0,.04f,.10f)));
    for(int i=0;i<16;i++){float a=(i/15.f-.5f)*2.3f;V3 p(std::sin(a)*.085f,.083f-.012f*std::cos(a*1.3f)+(i%2)*.0f,.115f+std::cos(a)*.06f);append(Tt,ellipsoid(V3(.0065f,.012f,.004f),tooth,8),translate(p)*rotY(a)*rotZ(PI));}
    append(Tt,ellipsoid(V3(.075f,.006f,.02f),mouthIn,16),translate(V3(0,.072f,.150f)));}
  else if(k==D_BIG){ append(H,ellipsoid(V3(.26f,.24f,.25f),body,32),translate(V3(0,.18f,.10f)));append(H,ellipsoid(V3(.20f,.10f,.16f),body,24),translate(V3(0,.30f,.20f)));
    for(int s=-1;s<=1;s+=2){Mesh hn;std::vector<V3> P;std::vector<float> R;for(int i=0;i<=20;i++){float t=i/20.f;float a=t*2.2f;P.push_back(V3(s*(.18f+.42f*t),.30f+.32f*std::sin(a)-.05f*t,.05f+.25f*std::sin(a*.8f)-.1f*t));R.push_back(.075f*std::pow(1-t,.8f)+.004f);}
      append(H,sweep(P,R,horn,14));append(E,ellipsoid(V3(.040f,.016f,.012f),eye,14),translate(V3(s*.085f,.24f,.335f))*rotZ(s*.25f));}
    append(Jw,ellipsoid(V3(.19f,.09f,.17f),body,24),translate(V3(0,.04f,.16f)));
    for(int i=0;i<12;i++){float a=(i/11.f-.5f)*2.0f;V3 p(std::sin(a)*.16f,.115f,.20f+std::cos(a)*.13f);append(Tt,ellipsoid(V3(.014f,.020f,.008f),tooth,8),translate(p)*rotY(a)*rotZ(PI));}
    append(Tt,ellipsoid(V3(.15f,.012f,.03f),mouthIn,16),translate(V3(0,.10f,.31f)));}
  else { // monster-Claire: ink skull, Claire's spiky hair silhouette, split jaw with crimson glow, hoodie scraps
    append(H,ellipsoid(V3(.10f,.12f,.115f),body,32),translate(V3(0,.13f,.05f)));int hairI=mkMat(S,remm::paint,hex(0x050208),0,0,.4f);
    for(int i=0;i<11;i++){float a=(i/10.f-.5f)*2.6f;V3 r(std::sin(a)*.07f,.21f,.05f+std::cos(a)*.05f);V3 tip=r+V3(std::sin(a)*.12f,-.06f+.1f*rnd(9,i),std::cos(a)*.10f+.03f);
      append(H,sweep(bezPts(r,r+V3(0,.05f,.02f),tip+V3(0,.06f,0),tip,8),{.03f,.03f,.028f,.025f,.02f,.015f,.01f,.006f,.002f},hairI,8,.6f));}
    for(int s=-1;s<=1;s+=2)append(E,ellipsoid(V3(.020f,.009f,.006f),eye,14),translate(V3(s*.040f,.14f,.158f))*rotZ(s*.30f));
    append(Jw,ellipsoid(V3(.085f,.05f,.10f),body,20),translate(V3(0,.035f,.09f)));
    for(int i=0;i<18;i++){float a=(i/17.f-.5f)*2.6f;V3 p(std::sin(a)*.09f,.075f,.10f+std::cos(a)*.07f);append(Tt,ellipsoid(V3(.006f,.013f,.004f),tooth,8),translate(p)*rotY(a)*rotZ(PI));}
    append(Tt,ellipsoid(V3(.085f,.01f,.03f),mouthIn,16),translate(V3(0,.065f,.15f)));
    int must=mkMat(S,remm::paint,hex(0xC9902F),0,0,.85f);
    for(int s=-1;s<=1;s+=2){Mesh sc=ellipsoid(V3(.17f,.045f,.15f),must,18);for(auto&p:sc.P)p.y+=.025f*std::sin(p.x*50+p.z*30);append(m[D_S4],sc,translate(V3(s*.15f,SHY+.01f,0))*rotZ(s*-.30f));}
    append(m[D_S4],ellipsoid(V3(.19f,.15f,.05f),must,18),translate(V3(0,.20f,-.17f))*rotX(-.3f));append(m[D_S4],torus(.11f,.035f,must,24),translate(V3(0,.30f,-.06f))*rotX(-.2f));append(m[D_S3],ellipsoid(V3(.10f,.07f,.03f),must,14),translate(V3(.05f,.06f,.12f))*rotZ(.4f));}
  // limbs
  float ar=k==D_BIG?.13f:k==D_ASTREK?.036f:.056f;
  for(int e=0;e<2;e++){float s=e?-1:1;m[D_UAL+e]=capsule(ar*1.2f,ar,UA,body,18);m[D_FAL+e]=capsule(ar,ar*.75f,FA,body,18);
    m[D_PALML+e]=rbox(V3(.018f,.05f,.045f)*(k==D_BIG?1.8f:1.f),.6f,body,6);for(auto&p:m[D_PALML+e].P)p.y-=.03f;
    float fr=k==D_BIG?.022f:.011f;for(int dg=0;dg<5;dg++){bool th=dg==4;float L0=.105f*fl,L1=.085f*fl,L2=.065f*fl;if(th){L0*=.7f;L1*=.7f;L2*=.7f;}float Ls[3]={L0,L1,L2};
      for(int j=0;j<3;j++){int o=D_F0+e*15+dg*3+j;m[o]=capsule(fr*(1-.15f*j),fr*(.85f-.15f*j),Ls[j],body,10);if(j==2&&k!=D_BIG){Mesh cl=sweep(bezPts(V3(0,-Ls[j],0),V3(0,-Ls[j]-.01f,.004f),V3(0,-Ls[j]-.025f,.0f),V3(0,-Ls[j]-.035f,-.01f),5),{.007f,.006f,.005f,.003f,.002f,.001f},horn,6);append(m[o],cl);}}}
    float lr=k==D_BIG?.16f:k==D_ASTREK?.048f:.072f;m[D_THL+e]=capsule(lr*1.25f,lr,THIGH,body,18);m[D_SHL+e]=capsule(lr,lr*.7f,SHIN,body,18);
    m[D_FTL+e]=rbox(V3(.05f,.03f,.13f)*(k==D_BIG?1.6f:1.f),.7f,body,6);for(auto&p:m[D_FTL+e].P)p=p+V3(0,-ANK*.6f,.08f);(void)s;}
  if(k==D_MONSTER_CLAIRE){int must=mkMat(S,remm::paint,hex(0xC9902F),0,0,.85f);for(int e=0;e<2;e++){Mesh sl=loft({{-.30f,.06f,.06f},{-.28f,.085f,.08f},{-.05f,.09f,.085f},{.02f,.075f,.075f},{.04f,.04f,.04f}},must,20);for(auto&p:sl.P)if(p.y<-.27f)p.y+=.03f*std::sin(std::atan2(p.z,p.x)*5);smoothNormals(sl);append(m[D_UAL+e],sl);}}
  for(int i=0;i<D_COUNT;i++){if(m[i].P.empty()){d.parts.push_back(S.add(-1,Xf()));continue;}d.parts.push_back(S.add(S.addMesh(std::move(m[i])),Xf(),900+i));}
  d.eyes[0]=d.parts[D_EYEL];d.eyes[1]=-1;d.teeth=d.parts[D_TEETH];d.mouth=d.parts[D_JAW];S.inst[d.eyes[0]].shadow=false;S.inst[d.teeth].shadow=false;
  return d;}
void poseDemon(Scene&S,Demon&d,const MonsterPose&q,float t,float g){float fl=d.kind==D_ASTREK?1.35f:d.kind==D_BIG?.8f:1.1f;DRig r=solveD(q,t,d.sc,fl);
  for(int i=0;i<D_COUNT;i++)if(d.parts[i]>=0)S.inst[d.parts[i]].xf=r.x[i];
  S.inst[d.parts[D_EYEL]].tint=V3(g);S.inst[d.parts[D_TEETH]].tint=V3(std::max(.15f,q.grin)*std::max(g,.3f));
  if(d.kind==D_MONSTER_CLAIRE)for(int i=0;i<D_COUNT;i++)if(d.parts[i]>=0&&i!=D_EYEL&&i!=D_TEETH)S.inst[d.parts[i]].tint=V3(std::max(.2f,g));}
Xf demonJoint(const Demon&d,const MonsterPose&q,const char*n){float fl=d.kind==D_ASTREK?1.35f:d.kind==D_BIG?.8f:1.1f;DRig r=solveD(q,0,d.sc,fl);auto is=[&](const char*a){return !strcmp(a,n);};Xf h=r.hj;
  if(is("head"))return unscaleXf(h*translate(V3(0,.13f,.04f)));if(is("eyes"))return unscaleXf(h*translate(d.kind==D_BIG?V3(0,.24f,.34f):V3(0,.135f,.16f)));if(is("mouth"))return unscaleXf(h*translate(d.kind==D_BIG?V3(0,.10f,.32f):V3(0,.075f,.15f)));
  if(is("chest"))return unscaleXf(r.chest);if(is("pelvis"))return unscaleXf(r.pel);if(is("palmL"))return r.palm[0];if(is("palmR"))return r.palm[1];if(is("tipL"))return unscaleXf(r.tip[0]);if(is("tipR"))return unscaleXf(r.tip[1]);
  if(is("shoulderL"))return r.sh[0];if(is("shoulderR"))return r.sh[1];if(is("hornL"))return unscaleXf(h*translate(V3(.1f,.5f,-.6f)));if(is("hornR"))return unscaleXf(h*translate(V3(-.1f,.5f,-.6f)));return unscaleXf(h);}
void demonShadowOnly(Scene&S,Demon&d,bool on){for(int id:d.parts)if(id>=0){S.inst[id].camVisible=!on;}if(on){S.inst[d.eyes[0]].visible=false;S.inst[d.teeth].visible=false;}}
}
