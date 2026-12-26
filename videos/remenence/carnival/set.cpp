// REMENENCE carnival set builders.
#include "carn.h"
#include "carn_mats.h"
namespace carn {
int paint(Scene&S,V3 c,float r,float coat){return mkMat(S,remm::paint,c,0,0,r,coat);}
int glowm(Scene&S,V3 c,float k){return mkMat(S,remm::glow,V3(1),c,k);}
int flat(Scene&S,V3 c){return mkMat(S,remm::noink,c,0,0,.8f);}
int put(Scene&S,Mesh&&m,const Xf&x,uint32_t seed){return S.add(S.addMesh(std::move(m)),x,seed);}
Mesh tube(V3 a,V3 b,float r,int mat,int n){V3 d=b-a;float L=length(d);Mesh m;Mesh c=cylinder(r,L,mat,n);append(m,c,frameYZ(d/L,std::fabs(d.y)>.9f*L?V3(0,0,1):V3(0,1,0),a));return m;}
Bulbs bulbMats(Scene&S,float k){Bulbs B;B.m[0]=glowm(S,hex(0xFFC45A),6*k);B.m[1]=glowm(S,hex(0x35E0D0),4.5f*k);B.m[2]=glowm(S,hex(0xFF4F9A),5*k);B.m[3]=glowm(S,hex(0xFFEBC2),5.5f*k);B.sm=0;return B;}
void addBulb(Mesh&M,const Bulbs&B,V3 p,float r,int c){append(M,sphere(r,B.m[c&3],10),translate(p));}
void stringLights(Scene&S,Mesh&M,const Bulbs&B,V3 a,V3 b,float sag,int n,float r,int wm,int ph){if(wm<0)wm=flat(S,hex(0x120C14));
  auto P=[&](float u){return lerp(a,b,u)+V3(0,-sag*4*u*(1-u),0);};const int K=18;for(int i=0;i<K;i++)append(M,tube(P(i/(float)K),P((i+1)/(float)K),r*.14f,wm,5));
  static const int cyc[6]={0,0,3,1,0,2};for(int i=0;i<n;i++){float u=(i+.5f)/n;V3 p=P(u)+V3(0,-r*1.5f,0);addBulb(M,B,p,r,cyc[(i+ph)%6]);append(M,cylinder(r*.45f,r*.8f,wm,6),translate(p+V3(0,r*.6f,0)));}}
// ---------------- Ferris wheel
static Mesh gondolaMesh(Scene&S,uint32_t col,const Bulbs&B){Mesh M;int body=paint(S,hex(col),.5f,.3f),trim=paint(S,hex(0xF4E9D0),.6f),dark=paint(S,hex(0x2A1E30),.6f);
  // origin = pivot; car hangs below
  append(M,tube(V3(0,0,0),V3(0,-.35f,0),.05f,dark));append(M,lathe({{1e-3f,-.33f,0},{.75f,-.55f,0},{.72f,-.60f,0},{1e-3f,-.56f,0}},body,28));
  for(int i=0;i<4;i++){float a=PI/4+i*PI/2;append(M,tube(V3(.55f*std::cos(a),-.57f,.55f*std::sin(a)),V3(.6f*std::cos(a),-1.45f,.6f*std::sin(a)),.028f,dark,6));}
  append(M,lathe({{1e-3f,-2.0f,0},{.50f,-2.0f,0},{.68f,-1.86f,0},{.72f,-1.45f,0},{.66f,-1.45f,0},{.62f,-1.88f,0},{1e-3f,-1.90f,0}},body,28));
  append(M,torus(.70f,.035f,trim,32),translate(V3(0,-1.45f,0)));
  for(int i=0;i<8;i++){float a=i*PI/4;addBulb(M,B,V3(.73f*std::cos(a),-1.55f,.73f*std::sin(a)),.04f,i%2?0:3);}
  return M;}
Wheel addWheel(Scene&S,const Xf&frame,float R,int ng,const Bulbs&B,float groundY,bool gond){Wheel W;W.R=R;W.n=ng;W.frame=frame;W.C=frame.T;W.hz=std::max(.6f,R*.085f);float hz=W.hz;
  int steel=paint(S,hex(0x8C3F6A),.5f,.2f),steel2=paint(S,hex(0x2EA7A0),.5f,.2f),dk=paint(S,hex(0x3A2440),.6f);
  Mesh M;float rr=R*.014f+.03f;
  for(int s=-1;s<=1;s+=2){append(M,torus(R,rr,steel,96),translate(V3(0,0,s*hz))*rotX(PI/2));append(M,torus(R*.93f,rr*.6f,steel2,96),translate(V3(0,0,s*hz))*rotX(PI/2));append(M,torus(R*.45f,rr*.6f,steel2,64),translate(V3(0,0,s*hz))*rotX(PI/2));
    for(int i=0;i<ng;i++){float a=2*PI*i/ng;V3 o(std::cos(a),std::sin(a),0);append(M,tube(V3(0,0,s*hz*1.3f),o*R+V3(0,0,s*hz),rr*.55f,steel,8));
      float a2=2*PI*(i+1)/ng;V3 o2(std::cos(a2),std::sin(a2),0);append(M,tube(o*(R*.45f)+V3(0,0,s*hz),o2*(R*.93f)+V3(0,0,s*hz),rr*.3f,steel2,6));}}
  for(int i=0;i<ng;i++){float a=2*PI*i/ng;V3 o(std::cos(a)*R,std::sin(a)*R,0);append(M,tube(o+V3(0,0,-hz),o+V3(0,0,hz),rr*.8f,dk,8));}
  append(M,cylinder(R*.07f,hz*2.9f,dk,32),translate(V3(0,0,-hz*1.45f))*rotX(PI/2));append(M,torus(R*.085f,rr*.9f,steel2,32),translate(V3(0,0,hz*1.45f))*rotX(PI/2));
  // bulbs: rim, inner ring, spokes (front face) + rim (back)
  float br=R*.0085f+.025f;int nb=(int)(R*11);
  for(int i=0;i<nb;i++){float a=2*PI*i/nb;int c=(i/4)%3==0?0:(i/4)%3==1?1:2;addBulb(M,B,V3(std::cos(a)*R,std::sin(a)*R,hz+rr+br*.6f),br,c==0?0:c);addBulb(M,B,V3(std::cos(a)*R,std::sin(a)*R,-hz-rr-br*.6f),br,3);}
  for(int i=0;i<ng*2;i++){float a=2*PI*i/(ng*2);addBulb(M,B,V3(std::cos(a)*R*.45f,std::sin(a)*R*.45f,hz+br),br,i%2?3:0);}
  for(int i=0;i<ng;i++){float a=2*PI*i/ng;for(int k=1;k<=4;k++){float r=R*(.55f+.085f*k);addBulb(M,B,V3(std::cos(a)*r,std::sin(a)*r,hz*(1+.3f*(1-r/R))+br),br*.8f,(i&1)?0:2);}}
  addBulb(M,B,V3(0,0,hz*1.6f),R*.04f,3);
  W.wheel=put(S,std::move(M),frame);
  // supports (static)
  Mesh L;float gy=groundY-W.C.y; // negative
  for(int s=-1;s<=1;s+=2){float z=s*(hz*1.9f);for(int k=-1;k<=1;k+=2){V3 foot(k*R*.55f,gy,z*1.6f);append(L,tube(foot,V3(0,0,z),R*.022f+.03f,dk,10));}
    append(L,tube(V3(-R*.28f,gy*.5f,z*1.3f),V3(R*.28f,gy*.5f,z*1.3f),R*.012f+.02f,dk,8));append(L,tube(V3(0,0,z),V3(0,0,s*hz*1.4f),R*.02f,dk,8));}
  put(S,std::move(L),frame);
  if(gond){static const uint32_t cols[]={0xD7263D,0x2EC4B6,0xF2A541,0x9B5DE5,0xF15BB5};std::vector<int> gm;for(int k=0;k<5;k++)gm.push_back(S.addMesh(gondolaMesh(S,cols[k],B)));
    for(int i=0;i<ng;i++)W.gond.push_back(S.add(gm[i%5],Xf(),i));}
  return W;}
V3 wheelPivot(const Wheel&W,int i,float ang){float a=ang+2*PI*i/W.n;return W.frame.p(V3(std::cos(a)*W.R,std::sin(a)*W.R,0));}
void poseWheel(Scene&S,Wheel&W,float ang,float t){S.inst[W.wheel].xf=W.frame*rotZ(ang);
  Xf yawF=W.frame;yawF.T=V3(0);for(size_t i=0;i<W.gond.size();i++){V3 p=wheelPivot(W,i,ang);S.inst[W.gond[i]].xf=translate(p)*yawF*rotZ(.04f*std::sin(t*1.7f+i*1.9f));}}
// ---------------- carousel
static Mesh horseMesh(Scene&S,uint32_t coat,uint32_t mane,uint32_t saddle){Mesh M;int c=paint(S,hex(coat),.45f,.3f),m=paint(S,hex(mane),.6f),sd=paint(S,hex(saddle),.4f,.4f),gold=paint(S,hex(0xD9A43A),.3f,.5f),dk=paint(S,hex(0x2A1E24),.5f);
  // faces +X, origin at body centre
  append(M,ellipsoid(V3(.42f,.20f,.15f),c,32));
  append(M,sweep(bezPts(V3(.26f,.04f,0),V3(.40f,.14f,0),V3(.44f,.32f,0),V3(.50f,.42f,0),10),{.14f,.13f,.115f,.105f,.095f,.088f,.082f,.078f,.074f,.07f,.066f},c,16,.75f));
  append(M,sweep(bezPts(V3(.47f,.45f,0),V3(.56f,.47f,0),V3(.64f,.38f,0),V3(.70f,.31f,0),8),{.085f,.09f,.082f,.07f,.058f,.05f,.046f,.045f,.042f},c,16,.8f));
  for(int s=-1;s<=1;s+=2){append(M,sweep({V3(.50f,.50f,s*.05f),V3(.50f,.57f,s*.06f),V3(.52f,.61f,s*.065f)},{.03f,.02f,.004f},c,8,.6f));append(M,sphere(.014f,dk,8),translate(V3(.60f,.44f,s*.066f)));
    // front legs raised (galloping), hind legs back
    append(M,sweep(bezPts(V3(.26f,-.08f,s*.09f),V3(.48f,-.20f,s*.10f),V3(.50f,-.28f,s*.10f),V3(.40f,-.42f+.06f*s,s*.10f),10),{.085f,.07f,.058f,.05f,.045f,.042f,.038f,.036f,.035f,.035f,.04f},c,10));
    append(M,sweep(bezPts(V3(-.28f,-.06f,s*.09f),V3(-.46f,-.20f,s*.10f),V3(-.38f,-.34f,s*.10f),V3(-.52f,-.48f-.05f*s,s*.10f),10),{.11f,.085f,.066f,.052f,.046f,.042f,.038f,.036f,.035f,.035f,.04f},c,10));}
  for(int k=0;k<6;k++){float u=k/5.f;V3 p=bez(V3(.28f,.18f,0),V3(.36f,.30f,0),V3(.38f,.46f,0),V3(.50f,.54f,0),u);append(M,ellipsoid(V3(.055f,.065f,.035f),m,12),translate(p+V3(-.05f,0,0))*rotZ(.6f));}
  append(M,sweep(bezPts(V3(-.40f,.08f,0),V3(-.62f,.18f,0),V3(-.66f,-.02f,0),V3(-.60f,-.24f,0),10),{.04f,.06f,.07f,.075f,.075f,.07f,.06f,.05f,.038f,.022f,.006f},m,12,.6f));
  append(M,ellipsoid(V3(.17f,.075f,.165f),sd,24),translate(V3(-.02f,.155f,0)));append(M,torus(.165f,.012f,gold,32),translate(V3(-.02f,.14f,0))*scale(V3(1,1,.99f)));
  return M;}
Carousel addCarousel(Scene&S,V3 pos,float R,int nh,const Bulbs&B){Carousel C;C.R=R;C.base=translate(pos);
  int wood=paint(S,hex(0x7A2E3A),.6f),gold=paint(S,hex(0xD9A43A),.3f,.6f),cream=paint(S,hex(0xF4E9D0),.6f),red=paint(S,hex(0xC8344A),.55f),teal=paint(S,hex(0x1F8F8A),.55f);
  Mesh b;append(b,lathe({{1e-3f,0,0},{R+.35f,0,0},{R+.35f,.12f,0},{R+.15f,.14f,0},{R+.15f,.26f,0},{1e-3f,.26f,0}},wood,72));for(int i=0;i<40;i++){float a=2*PI*i/40;addBulb(b,B,V3(std::cos(a)*(R+.36f),.09f,std::sin(a)*(R+.36f)),.035f,i%2?0:3);}
  put(S,std::move(b),C.base);
  Mesh M;append(M,lathe({{1e-3f,.26f,0},{R,.26f,0},{R,.34f,0},{1e-3f,.34f,0}},gold,72));
  append(M,cylinder(R*.22f,2.75f,cream,32),translate(V3(0,.34f,0)));for(int i=0;i<10;i++){float a=2*PI*i/10;V3 o(std::cos(a),0,std::sin(a));append(M,ellipsoid(V3(.20f,.34f,.05f),i%2?teal:red,20),translate(o*(R*.225f)+V3(0,1.75f,0))*rotY(-a+PI/2));
    append(M,torus(.22f,.025f,gold,24),translate(o*(R*.23f)+V3(0,1.75f,0))*rotY(-a+PI/2)*rotX(PI/2)*scale(V3(1,1,1.6f)));addBulb(M,B,o*(R*.24f)+V3(0,2.55f,0),.06f,3);}
  // canopy: striped sectors
  int ns=20;float y0=3.05f,y1=4.35f,Re=R+.45f;
  for(int i=0;i<ns;i++){float a0=2*PI*i/ns,a1=2*PI*(i+1)/ns;int mt=i%2?cream:red;const int K=10,J=5;Mesh s;
    for(int k=0;k<=K;k++){float u=k/(float)K;float rr=Re*(1-u)+.12f*u,y=y0+(y1-y0)*std::pow(u,1.5f);for(int j=0;j<=J;j++){float a=a0+(a1-a0)*j/J;s.P.push_back(V3(rr*std::cos(a),y,rr*std::sin(a)));}}
    for(int k=0;k<K;k++)for(int j=0;j<J;j++){uint32_t p=k*(J+1)+j,q=p+J+1;for(uint32_t v:{p,q,q+1,p,q+1,p+1})s.I.push_back(v);s.M.insert(s.M.end(),2,uint16_t(mt));}
    // scalloped valance
    uint32_t o=s.P.size();for(int j=0;j<=10;j++){float u=j/10.f,a=a0+(a1-a0)*u;float dip=.18f+.20f*std::sin(PI*u);s.P.push_back(V3(Re*std::cos(a),y0,Re*std::sin(a)));s.P.push_back(V3((Re+.02f)*std::cos(a),y0-dip,(Re+.02f)*std::sin(a)));}
    for(int j=0;j<10;j++){uint32_t p=o+j*2;for(uint32_t v:{p,p+1,p+3,p,p+3,p+2})s.I.push_back(v);s.M.insert(s.M.end(),2,uint16_t(mt));}
    smoothNormals(s);append(M,s);
    append(M,tube(V3(Re*std::cos(a0),y0,Re*std::sin(a0)),V3(.12f*std::cos(a0),y1,.12f*std::sin(a0)),.018f,gold,6));
    for(int j=0;j<3;j++){float a=a0+(a1-a0)*(j+.5f)/3;addBulb(M,B,V3((Re+.05f)*std::cos(a),y0+.02f,(Re+.05f)*std::sin(a)),.05f,(i*3+j)%2?0:3);}}
  append(M,torus(Re,.05f,gold,96),translate(V3(0,y0,0)));append(M,torus(R*.95f,.045f,gold,72),translate(V3(0,y0-.05f,0)));
  append(M,sphere(.18f,gold,20),translate(V3(0,y1+.1f,0)));append(M,tube(V3(0,y1,0),V3(0,y1+.65f,0),.025f,gold,8));addBulb(M,B,V3(0,y1+.7f,0),.09f,2);
  for(int i=0;i<nh;i++){float a=2*PI*i/nh;float rr=R*.74f;V3 p(rr*std::cos(a),0,rr*std::sin(a));append(M,tube(p+V3(0,.34f,0),p+V3(0,3.05f,0),.028f,gold,10));}
  C.spin=put(S,std::move(M),C.base);
  static const uint32_t coats[]={0xF4F1EA,0xE8D7C0,0xF4F1EA,0x6B4A5A},manes[]={0xF2A541,0x7A2E5A,0x2EC4B6,0xE0457B},sds[]={0xC8344A,0x1F8F8A,0x9B5DE5,0xF2A541};
  std::vector<int> hm;for(int k=0;k<4;k++)hm.push_back(S.addMesh(horseMesh(S,coats[k],manes[k],sds[k])));
  for(int i=0;i<nh;i++){C.a0.push_back(2*PI*i/nh);C.horse.push_back(S.add(hm[i%4],Xf(),i));}
  return C;}
void poseCarousel(Scene&S,Carousel&C,float ang,float t){S.inst[C.spin].xf=C.base*rotY(ang);
  for(size_t i=0;i<C.horse.size();i++){float a=C.a0[i];float rr=C.R*.74f;float ph=i*PI+ang*2.6f;float y=1.25f+.20f*std::sin(ph);
    // rotY(ang) maps angle a (x=cos,z=sin) to a-ang; horse faces the direction of travel (tangent)
    float w=a-ang;V3 p(rr*std::cos(w),y,rr*std::sin(w));S.inst[C.horse[i]].xf=C.base*translate(p)*rotY(-w+PI/2)*rotZ(.06f*std::cos(ph));}}
// ---------------- bottles, rifle, booth, tent
int bottleMesh(Scene&S,int mat){return S.addMesh(lathe({{1e-4f,.004f,0},{.048f,0,0},{.055f,.012f,0},{.055f,.17f,0},{.048f,.20f,0},{.024f,.235f,0},{.019f,.25f,0},{.019f,.29f,0},{.025f,.292f,0},{.025f,.31f,0},{.015f,.312f,0},{1e-4f,.305f,0}},mat,72));}
void addRifle(Scene&S,Mesh&M){int wood=paint(S,hex(0x9A5A2E),.4f,.5f),steel=paint(S,hex(0x50505C),.25f,.8f),cork=paint(S,hex(0xC9955A),.9f),brass=paint(S,hex(0xD9A43A),.3f,.6f);
  // grip (right hand) at origin, barrel +Z
  append(M,sweep({V3(0,-.075f,-.30f),V3(0,-.04f,-.20f),V3(0,-.005f,-.08f),V3(0,.01f,0),V3(0,.02f,.08f)},{.065f,.048f,.028f,.03f,.028f},wood,14,.5f,V3(1,0,0)));
  append(M,rbox(V3(.022f,.035f,.12f),.6f,wood,6),translate(V3(0,.022f,.14f)));append(M,cylinder(.014f,.46f,steel,16),translate(V3(0,.052f,.08f))*rotX(PI/2));
  append(M,cylinder(.010f,.30f,steel,10),translate(V3(0,.026f,.22f))*rotX(PI/2));append(M,cylinder(.019f,.05f,cork,14),translate(V3(0,.052f,.53f))*rotX(PI/2));
  append(M,torus(.030f,.005f,steel,20),translate(V3(0,-.035f,.035f))*rotZ(PI/2));append(M,torus(.016f,.004f,brass,16),translate(V3(0,.052f,.52f))*rotX(PI/2));append(M,rbox(V3(.004f,.012f,.008f),.5f,steel,4),translate(V3(0,.074f,.49f)));}
void addBooth(Scene&S,const Xf&x,const BoothStyle&st,const Bulbs&B,uint32_t sd){Mesh M;int ca=paint(S,hex(st.colA),.65f),cb=paint(S,hex(st.colB),.7f),wood=paint(S,hex(0x6E3E28),.55f,.2f),wd=paint(S,hex(0x3A2028),.7f),gold=paint(S,hex(0xD9A43A),.3f,.5f);
  float W=st.w,D=st.d,H=st.h;
  for(int s=-1;s<=1;s+=2){append(M,tube(V3(s*W/2,0,0),V3(s*W/2,H,0),.05f,gold,12));append(M,tube(V3(s*W/2,0,-D),V3(s*W/2,H+.35f,-D),.05f,wood,12));}
  if(st.counter){append(M,rbox(V3(W/2+.06f,.035f,.22f),.9f,wood,6),translate(V3(0,1.0f,0)));int n=(int)(W/.28f);float sw=W/n;
    for(int i=0;i<n;i++)append(M,box(V3(sw/2,.48f,.03f),i%2?ca:cb),translate(V3(-W/2+sw*(i+.5f),.48f,.0f)));
    for(int i=0;i<n*2;i++)addBulb(M,B,V3(-W/2+sw*.5f*(i+.5f),.93f,.235f),.022f,i%2?0:3);}
  if(st.back){int n=(int)(W/.4f);float sw=W/n;for(int i=0;i<n;i++)append(M,box(V3(sw/2,H/2,.03f),i%2?wd:ca),translate(V3(-W/2+sw*(i+.5f),H/2,-D-.05f)));
    for(float y:{1.15f,1.65f})append(M,rbox(V3(W/2,.022f,.13f),.9f,wood,4),translate(V3(0,y,-D+.10f)));}
  if(st.roof){int n=(int)(W/.30f);float sw=(W+.3f)/n;for(int i=0;i<n;i++){int mt=i%2?ca:cb;float x0=-(W+.3f)/2+sw*i,x1=x0+sw;Mesh s;
      V3 f0(x0,H,.35f),f1(x1,H,.35f),m0(x0,H+.34f,-D*.35f),m1(x1,H+.34f,-D*.35f),b0(x0,H+.45f,-D-.1f),b1(x1,H+.45f,-D-.1f);
      s.P={f0,f1,m1,m0,b1,b0};uint32_t q[]={0,1,2,0,2,3,3,2,4,3,4,5};for(uint32_t v:q)s.I.push_back(v);s.M.insert(s.M.end(),4,uint16_t(mt));
      uint32_t o=s.P.size();for(int j=0;j<=8;j++){float u=j/8.f;float dip=.10f+.13f*std::sin(PI*u);s.P.push_back(V3(x0+sw*u,H,.35f));s.P.push_back(V3(x0+sw*u,H-dip,.37f));}
      for(int j=0;j<8;j++){uint32_t p=o+j*2;for(uint32_t v:{p,p+1,p+3,p,p+3,p+2})s.I.push_back(v);s.M.insert(s.M.end(),2,uint16_t(mt));}
      smoothNormals(s);append(M,s);}
    stringLights(S,M,B,V3(-W/2,H-.26f,.38f),V3(W/2,H-.26f,.38f),.07f,(int)(W*6),.032f,-1,sd);}
  if(st.prizes){static const uint32_t pc[]={0xF15BB5,0x00BBF9,0xF2E044,0x9B5DE5,0xF46036,0x2EC4B6};int pm[6];for(int k=0;k<6;k++)pm[k]=paint(S,hex(pc[k]),.9f);int dk=paint(S,hex(0x15101A),.4f);
    int n=(int)(W/.55f);for(int i=0;i<n;i++){float px=-W/2+W*(i+.5f)/n;float py=H-.45f-.12f*rnd(sd,i);float pz=-D+.35f;int c=pm[(i+sd)%6];
      append(M,tube(V3(px,H+.2f,pz),V3(px,py+.2f,pz),.006f,wd,5));append(M,sphere(.13f,c,20),translate(V3(px,py,pz)));append(M,sphere(.095f,c,20),translate(V3(px,py+.17f,pz)));
      for(int s=-1;s<=1;s+=2){append(M,sphere(.04f,c,12),translate(V3(px+s*.07f,py+.25f,pz)));append(M,sphere(.012f,dk,8),translate(V3(px+s*.035f,py+.185f,pz+.088f)));append(M,sphere(.05f,c,12),translate(V3(px+s*.13f,py+.02f,pz+.05f)));}}}
  put(S,std::move(M),x,sd);}
void addTent(Scene&S,V3 pos,float r,float h,uint32_t ca,uint32_t cb,const Bulbs&B){Mesh M;int a=paint(S,hex(ca),.7f),b=paint(S,hex(cb),.75f);int ns=14;
  for(int i=0;i<ns;i++){float a0=2*PI*i/ns,a1=2*PI*(i+1)/ns;int mt=i%2?a:b;Mesh s;const int K=8;for(int k=0;k<=K;k++){float u=k/(float)K;float rr=r*1.12f*std::pow(1-u,1.35f)+.04f,y=h*.55f+h*.75f*u;for(float aa:{a0,a1})s.P.push_back(V3(rr*std::cos(aa),y,rr*std::sin(aa)));}
    for(int k=0;k<K;k++){uint32_t p=k*2;for(uint32_t v:{p,p+2,p+3,p,p+3,p+1})s.I.push_back(v);s.M.insert(s.M.end(),2,uint16_t(mt));}
    uint32_t o=s.P.size();for(float aa:{a0,a1}){s.P.push_back(V3(r*std::cos(aa),0,r*std::sin(aa)));s.P.push_back(V3(r*std::cos(aa),h*.55f,r*std::sin(aa)));}
    for(uint32_t v:{o,o+1,o+3,o,o+3,o+2})s.I.push_back(v);s.M.insert(s.M.end(),2,uint16_t(mt));smoothNormals(s);append(M,s);
    for(int j=0;j<3;j++){float aa=a0+(a1-a0)*j/3.f;addBulb(M,B,V3(r*1.14f*std::cos(aa),h*.55f,r*1.14f*std::sin(aa)),std::max(.05f,r*.035f),(i+j)%3==0?1:0);}}
  addBulb(M,B,V3(0,h*1.33f,0),r*.08f,2);put(S,std::move(M),translate(pos));}
void addMirrorPool(Scene&S){int m=mkMat(S,carnm::mirror,hex(0x640510),hex(0x300106),.3f,.03f);
  const int n=96;Mesh M;M.P.push_back(V3(0,.008f,.12f));M.N.push_back(V3(0,1,0));
  for(int ring=0;ring<2;ring++)for(int i=0;i<n;i++){float a=2*PI*i/n;float r=1+.20f*(noise3(V3(std::cos(a)*1.7f,std::sin(a)*1.7f,.3f),5)-.5f)*2+.10f*(noise3(V3(std::cos(a)*5,std::sin(a)*5,1),9)-.5f);float s=ring?1.f:.93f;M.P.push_back(V3(.56f*r*s*std::cos(a),ring?.001f:.008f,.12f-.72f*r*s*std::sin(a)));M.N.push_back(ring?normalize(V3(std::cos(a)*.6f,.8f,-std::sin(a)*.6f)):V3(0,1,0));}
  for(int i=0;i<n;i++){uint32_t a=1+i,b=1+(i+1)%n,c=a+n,d=b+n;for(uint32_t q:{0u,a,b,a,c,d,a,d,b})M.I.push_back(q);M.M.insert(M.M.end(),3,uint16_t(m));}
  put(S,std::move(M));
  int sm=S.addMesh(sphere(1,m,16));const float D[7][3]={{.68f,.25f,.05f},{-.70f,-.05f,.035f},{.55f,-.45f,.028f},{-.52f,.60f,.04f},{.75f,.02f,.018f},{-.66f,.40f,.016f},{.30f,.86f,.022f}};
  for(auto&d:D)S.add(sm,translate(V3(d[0],.0f,d[1]))*scale(V3(d[2],d[2]*.18f,d[2]*1.1f)));}
// ---------------- people
Walker addWalker(Scene&S,uint32_t seed,V3 p0,V3 vel,float yaw){Walker w;w.a=addActor(S,C_CROWD,seed);w.p0=p0;w.vel=vel;w.seed=seed;w.phase=rnd(seed,42);w.idle=length(vel)<.01f;w.yaw=w.idle?yaw:std::atan2(vel.x,vel.z);return w;}
void poseWalker(Scene&S,Walker&w,float t,std::function<float(float,float)> ground){PersonPose p;V3 pos=w.p0+w.vel*t;
  if(w.idle){p=idlePose(t,w.seed,1.3f);p.mouth=std::max(0.f,std::sin(t*5+w.seed))*.3f*(w.seed%2);}
  else{float sp=length(w.vel);float stride=walkStride(1)*w.a.sc;p=walkPose(t*sp/stride+w.phase,1,t,w.seed);}
  if(ground)pos.y=ground(pos.x,pos.z);p.root=translate(pos)*rotY(w.yaw)*p.root;poseActor(S,w.a,p,t);}
void seatAt(const Actor&a,PersonPose&p,V3 P){V3 q=actorJoint(a,p,"pelvis").T;p.root=translate(P-q)*p.root;}
void reach(const Actor&a,PersonPose&p,char side,V3 tgt,float t,float wOut){V3&arm=side=='L'?p.armL:p.armR;float&el=side=='L'?p.elbowL:p.elbowR;const char*j=side=='L'?"gripL":"gripR";
  float best=1e9f;float bx=1,by=0,bz=.2f,be=1;
  auto cost=[&](float x,float y,float z,float e){arm=V3(x,y,z);el=e;return length(actorJoint(a,p,j,t).T-tgt)+.012f*(std::fabs(y)+std::fabs(z-wOut));};
  for(float x:{.3f,1.2f,2.1f})for(float z:{-.1f,.5f})for(float e:{.4f,1.6f}){float c=cost(x,0,z,e);if(c<best){best=c;bx=x;by=0;bz=z;be=e;}}
  float st=.5f;for(int it=0;it<8;it++){for(int k=0;k<4;k++)for(int s=-1;s<=1;s+=2){float v[4]={bx,by,bz,be};v[k]+=s*st;v[0]=clampf(v[0],-1.2f,3.0f);v[1]=clampf(v[1],-1.5f,1.5f);v[2]=clampf(v[2],-.5f,1.8f);v[3]=clampf(v[3],0,2.5f);float c=cost(v[0],v[1],v[2],v[3]);if(c<best){best=c;bx=v[0];by=v[1];bz=v[2];be=v[3];}}st*=.62f;}
  arm=V3(bx,by,bz);el=be;}
}
