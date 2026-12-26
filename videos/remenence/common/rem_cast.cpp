// REMENENCE cast: smooth cel-shaded anime characters on a PersonPose-driven rig (same pose semantics as vf::Person, anime proportions).
#include "rem_int.h"
#include <cstring>
namespace rem {
// ======================= rig =======================
enum{ A_PELVIS,A_BELLY,A_CHEST,A_NECK,A_HEAD,A_UARML,A_UARMR,A_FARML,A_FARMR,A_HANDL,A_HANDR,A_FINGL,A_FINGR,A_THIGHL,A_THIGHR,A_SHINL,A_SHINR,A_FOOTL,A_FOOTR,A_EYEL,A_EYER,A_MOUTH,A_COUNT };
static constexpr float HIPY=.86f,HIPX=.088f,THIGH=.40f,SHIN=.39f,ANK=.07f,WAIST=.99f,SHY=1.405f,SHX=.152f,UARM=.285f,FARM=.25f,PALM=.085f,NECKB=1.435f,NECK2=.07f,HEADC=1.607f;
static constexpr float EYEX=.040f,EYEY=-.008f,EYEU=.0255f,MOUTHY=-.080f,MOUTHU=.016f;
struct Rig{ Xf x[A_COUNT]; Xf grip[2], sh0[2]; };
static Rig solveRig(float S,const PersonPose&q,float t){ Rig r;Xf R=q.root*scale(V3(S));auto T=[](float x,float y,float z){return translate(V3(x,y,z));};
  auto tr=[&](int k,float a){return q.shiver*a*(noise3(V3(t*17.f,k*7.3f,1),k+5)*2-1+.5f*(noise3(V3(t*31.f,k*3.1f,2),k+9)*2-1));};
  Xf pel=R*T(0,HIPY,0);r.x[A_PELVIS]=pel;V3 sp=q.spine+V3(tr(1,.010f),tr(2,.008f),tr(3,.010f));
  r.x[A_BELLY]=R*T(0,WAIST,0)*eul(sp*.5f);float br=q.breath;Xf ch=R*T(0,WAIST,0)*eul(sp);
  r.x[A_CHEST]=ch*T(0,.004f*br,.002f*br)*scale(V3(1+.010f*br,1+.004f*br,1+.05f*br));Xf cr=ch*T(0,.004f*br,0);
  V3 nk=q.neck+V3(tr(4,.016f),tr(5,.014f),tr(6,.014f));Xf nb=cr*T(0,NECKB-WAIST,0);r.x[A_NECK]=nb*eul(nk*.5f);
  Xf hd=nb*eul(nk*.5f)*T(0,NECK2,0)*eul(nk*.5f)*T(0,HEADC-NECKB-NECK2,.012f);r.x[A_HEAD]=r.x[A_EYEL]=r.x[A_EYER]=r.x[A_MOUTH]=hd;
  for(int e=0;e<2;e++){float s=e?-1:1;V3 a=e?q.armR:q.armL;float eb=e?q.elbowR:q.elbowL;a=a+V3(tr(30+e,.012f),0,tr(32+e,.010f));r.sh0[e]=cr*T(SHX*s,SHY-WAIST,0);
    Xf sh=r.sh0[e]*rotZ(s*(a.z+.10f))*rotX(-a.x)*rotY(s*a.y);r.x[A_UARML+e]=sh;Xf el=sh*T(0,-UARM,0)*rotX(-std::max(0.f,eb+.05f));r.x[A_FARML+e]=el;
    V3 w=e?q.wristR:q.wristL;Xf wr=el*T(0,-FARM,0)*rotZ(-s*w.x)*rotX(-w.y)*rotY(s*w.z);r.x[A_HANDL+e]=wr;float fc=e?q.fingersR:q.fingersL;r.x[A_FINGL+e]=wr*T(0,-PALM,0)*rotZ(-s*fc);
    r.grip[e]=wr*T(-s*.026f,-.060f,0)*rotZ(PI);}
  for(int e=0;e<2;e++){float s=e?-1:1;V3 a=e?q.legR:q.legL;float kb=e?q.kneeR:q.kneeL;Xf hp=pel*T(HIPX*s,0,0)*rotZ(s*a.z)*rotX(-a.x)*rotY(s*a.y);r.x[A_THIGHL+e]=hp;
    Xf kn=hp*T(0,-THIGH,0)*rotX(std::max(0.f,kb));r.x[A_SHINL+e]=kn;V3 ft=e?q.footRotR:q.footRotL;r.x[A_FOOTL+e]=kn*T(0,-SHIN,0)*rotX(ft.x)*rotY(s*(ft.y+.06f));}
  return r;}
// ======================= head shape =======================
struct HeadDims{ float H=.118f,Hc=.130f,W=.086f,Df=.097f,Db=.106f,jaw=.72f,nose=.011f; };
static float sq(float x){return x*x;}
static V3 headAt(const HeadDims&h,V3 d){float front=smooth(-.25f,.55f,d.z),jt=smooth(-.10f,-1.f,d.y);float y=d.y*(d.y>0?h.H:h.Hc);
  float w=h.W*(1-h.jaw*jt*jt*front*.85f)*(1-.12f*smooth(.4f,1.f,d.y))*(1+.04f*smooth(.1f,-.4f,d.y)*front*(1-jt));
  float D=d.z>0?h.Df*(1-.24f*jt*front)*(1-.06f*smooth(.2f,.9f,d.y)):h.Db*(1-.18f*smooth(-.2f,-1.f,d.y));V3 p(d.x*w,y,d.z*D);
  p.z+=h.nose*std::exp(-(sq(p.x/.0070f)+sq((p.y+.040f)/.016f)))*front*smooth(.0f,-.06f,p.y+.02f);
  return p;}
// anime face shading: bend face normals towards a sphere so the cel terminator is a clean curve (applied to the skull AND the decals)
static V3 faceN(V3 P,V3 N){float w=.70f*smooth(-.01f,.05f,P.z)*smooth(.07f,.02f,P.y);V3 S=normalize(P-V3(0,.005f,-.035f));return normalize(lerp(N,S,w));}
static V3 frontDir(float a,float b){float z2=std::max(1e-4f,1-a*a-b*b);return normalize(V3(a,b,std::sqrt(z2)));}
static void headFront(const HeadDims&h,float x,float y,V3&P,V3&N){float a=clampf(x/h.W,-.95f,.95f),b=clampf(y/(y>0?h.H:h.Hc),-.95f,.95f);
  for(int it=0;it<14;it++){V3 p=headAt(h,frontDir(a,b));const float e=1e-4f;V3 pa=headAt(h,frontDir(a+e,b)),pb=headAt(h,frontDir(a,b+e));
    float j11=(pa.x-p.x)/e,j12=(pb.x-p.x)/e,j21=(pa.y-p.y)/e,j22=(pb.y-p.y)/e,det=j11*j22-j12*j21;if(std::fabs(det)<1e-9f)break;
    float rx=x-p.x,ry=y-p.y;a=clampf(a+(j22*rx-j12*ry)/det,-.995f,.995f);b=clampf(b+(-j21*rx+j11*ry)/det,-.995f,.995f);}
  P=headAt(h,frontDir(a,b));const float e=2e-4f;V3 px=headAt(h,frontDir(a+e,b)),py=headAt(h,frontDir(a,b+e));N=normalize(cross(px-P,py-P));}
static std::vector<std::vector<V3>> headRows(const HeadDims&h,int K,int n,std::vector<std::vector<V3>>*dirs=nullptr){std::vector<std::vector<V3>> rows;
  for(int i=1;i<K;i++){float a=PI*i/K;std::vector<V3> row,dr;for(int j=0;j<n;j++){float b=2*PI*j/n;V3 d(std::sin(a)*std::cos(b),-std::cos(a),-std::sin(a)*std::sin(b));row.push_back(headAt(h,d));dr.push_back(d);}rows.push_back(row);if(dirs)dirs->push_back(dr);}
  return rows;}
// decal on the face: grid in (u,v) units around centre (cx,cy), lifted by off along the normal. vertex colour = (u,v,side)
static Mesh decal(const HeadDims&h,float cx,float cy,float unit,float u0,float u1,float v0,float v1,float side,int mat,float off=.0011f,int nu=40,int nv=34){Mesh m;
  for(int j=0;j<=nv;j++)for(int i=0;i<=nu;i++){float u=lerp(u0,u1,i/(float)nu),v=lerp(v0,v1,j/(float)nv);V3 P,N;headFront(h,cx+u*unit,cy+v*unit,P,N);m.P.push_back(P+N*off);m.N.push_back(faceN(P,N));m.C.push_back(V3(u,v,side));}
  for(int j=0;j<nv;j++)for(int i=0;i<nu;i++){uint32_t a=j*(nu+1)+i,b=a+1,c=a+nu+2,d=a+nu+1;for(uint32_t q:{a,b,c,a,c,d})m.I.push_back(q);m.M.insert(m.M.end(),2,uint16_t(mat));}return m;}
// ======================= styles =======================
enum TopK{ T_HOODIE,T_BOMBER,T_SUIT,T_CARDIGAN,T_UNIFORM,T_TEE };
enum BotK{ B_JEANS,B_TROUSERS,B_SKIRT,B_SHORTS };
enum HairK{ H_CLAIRE,H_BUZZ,H_SIDEPART,H_BUN,H_SHORT,H_LONG,H_SPIKY,H_PONY };
struct CStyle{ V3 skin,hair,hairBand,iris,top,top2,bottom,shoe,shoe2;int topK=T_TEE,botK=B_JEANS,hairK=H_SHORT,shoeK=0;float sc=1,bulk=1;bool glasses=false,round=false,torn=false,soaked=false,mustache=false,brow=true;int cap=0;uint32_t seed=1;float eyeU=EYEU; };
static CStyle styleFor(Cast c,uint32_t seed){CStyle s;s.seed=seed;s.skin=hex(0xF0CFB4);s.hair=hex(0x1E1B2E);s.hairBand=hex(0x5A5F7E);s.iris=hex(0x6E8FB3);s.shoe=hex(0xEDEDED);s.shoe2=hex(0x9A9AA3);
  switch(c){
  case C_CLAIRE:case C_CLAIRE_TORN: s.hairK=H_CLAIRE;s.topK=T_HOODIE;s.top=hex(0xE8B04B);s.top2=hex(0xC98F2E);s.bottom=hex(0x2C3446);s.bulk=1.07f;s.torn=c==C_CLAIRE_TORN;break;
  case C_FRIEND: s.skin=hex(0x8D5A3B);s.hair=hex(0x141012);s.hairBand=hex(0x3A3236);s.iris=hex(0x4A2E1E);s.hairK=H_BUZZ;s.topK=T_BOMBER;s.top=hex(0x2EC4B6);s.top2=hex(0x1B2A3A);s.bottom=hex(0x3A3F4A);s.sc=1.08f;s.cap=1;s.shoe2=hex(0x2EC4B6);break;
  case C_HOST:case C_HOST_SOAKED: s.skin=hex(0xD8B096);s.hair=hex(0x2E2A28);s.hairBand=hex(0x8A8682);s.iris=hex(0x5B4A3A);s.hairK=H_SIDEPART;s.topK=T_SUIT;s.top=hex(0x5A5F6B);s.top2=hex(0x464A55);s.bottom=hex(0x52565F);
    s.shoeK=1;s.shoe=hex(0x15110F);s.shoe2=hex(0x0A0808);s.sc=1.03f;s.glasses=c==C_HOST;s.soaked=c==C_HOST_SOAKED;if(s.soaked){s.top=hex(0x4A0E14);s.top2=hex(0x2E080C);s.bottom=hex(0x3A0C12);s.hair=hex(0x1A1414);}break;
  case C_GRANDMA: s.skin=hex(0xF2D2BE);s.hair=hex(0xC9C4BF);s.hairBand=hex(0xF0EDEA);s.iris=hex(0x6B5A48);s.hairK=H_BUN;s.topK=T_CARDIGAN;s.top=hex(0xB7A4D6);s.top2=hex(0xF2E6D0);s.bottom=hex(0x6E5F66);s.botK=B_SKIRT;
    s.shoeK=1;s.shoe=hex(0x3A2A22);s.shoe2=hex(0x221812);s.sc=.86f;s.glasses=true;s.round=true;break;
  case C_OFFICER1:case C_OFFICER2: s.skin=c==C_OFFICER1?hex(0xD9A98A):hex(0xE8C2A4);s.hair=c==C_OFFICER1?hex(0x8E8A86):hex(0x3B2A20);s.hairBand=hex(0xB0ACA8);s.iris=hex(0x4B5A66);s.hairK=H_SHORT;
    s.topK=T_UNIFORM;s.top=hex(0x1F2A44);s.top2=hex(0x141B2E);s.bottom=hex(0x1A2238);s.shoeK=1;s.shoe=hex(0x0C0C0E);s.shoe2=hex(0x050505);s.cap=2;s.sc=c==C_OFFICER1?1.04f:1.0f;s.mustache=c==C_OFFICER1;break;
  case C_CROWD: default:{ static const uint32_t tops[]={0xD7263D,0x1B998B,0xF46036,0xE2C044,0x2E86AB,0xF0EDEE,0x3D3B30,0xC5D86D,0x9B5DE5,0xF15BB5,0x00BBF9,0x8D99AE};
      static const uint32_t skins[]={0xF3D3BD,0xE0AC8A,0xC68863,0x8D5A3B,0x5C3A28,0xF6E0CE};static const uint32_t hairs[]={0x141012,0x3B2A20,0x6B4A2E,0xA8743E,0xD9C9A3,0x1E1B2E,0x7A1F1F};
      auto pick=[&](int k,int n){return (int)(rnd(seed,k)*n)%n;};s.top=hex(tops[pick(1,12)]);s.top2=s.top*.6f;s.skin=hex(skins[pick(2,6)]);s.hair=hex(hairs[pick(3,7)]);s.hairBand=s.hair*1.8f+V3(.05f);
      int tk=pick(4,5);s.topK=tk<2?T_TEE:tk==2?T_HOODIE:tk==3?T_BOMBER:T_TEE;static const uint32_t bots[]={0x2C3446,0x3A3F4A,0x5B4636,0x1C1C22,0x7A6A55,0x34495E};s.bottom=hex(bots[pick(5,6)]);
      int bk=pick(6,6);s.botK=bk<3?B_JEANS:bk==3?B_SHORTS:bk==4?B_SKIRT:B_TROUSERS;int hk=pick(7,6);s.hairK=hk==0?H_SHORT:hk==1?H_LONG:hk==2?H_SPIKY:hk==3?H_PONY:hk==4?H_BUZZ:H_LONG;
      s.sc=.92f+.16f*rnd(seed,8);s.shoe=rnd(seed,9)<.5f?hex(0xEDEDED):hex(0x2A2A30);s.iris=hex(0x4A3A2A)*(0.6f+.8f*rnd(seed,10));if(rnd(seed,11)<.18f)s.cap=1;s.bulk=1+.05f*rnd(seed,12);}break; }
  return s;}
// ======================= parts =======================
static float ringZ(float rx,float rz,float cz,float x,float e){float k=clampf(std::fabs(x)/rx,0,.999f);return cz+rz*std::pow(1-std::pow(k,e),1/e);}
static Mesh ringBand(float y0,float y1,float rx,float rz,float cz,int mat,float e=2.4f){return loft({{y0,rx*.92f,rz*.92f,cz},{y0,rx,rz,cz},{y1,rx,rz,cz},{y1,rx*.92f,rz*.92f,cz}},mat,40,e);}
static void lockM(Mesh&M,V3 a,V3 b,V3 c,V3 d,float r0,int mat,float flat=.55f,V3 up=V3(0,0,1),float tipR=.0012f){auto P=bezPts(a,b,c,d,12);std::vector<float> R;for(int i=0;i<=12;i++){float t=i/12.f;R.push_back(lerp(r0,tipR,std::pow(t,.85f))*(t<.1f?.8f+2*t:1.f));}append(M,sweep(P,R,mat,10,flat,up));}
struct Built{ Mesh m[A_COUNT]; Mesh cap, glasses; };
static void buildHair(const CStyle&st,const HeadDims&h,Mesh&M,int mHair,std::vector<std::vector<V3>>&rows,std::vector<std::vector<V3>>&dirs){
  uint32_t sd=st.seed*31+7;int K=rows.size()+1,n=rows[0].size();
  // scalp shell: head surface pushed out along the normal where the mask allows
  auto shell=[&](float off,std::function<bool(V3)> mask){Mesh base=gridWrap(rows,headAt(h,V3(0,-1,0)),headAt(h,V3(0,1,0)),mHair);Mesh s;std::vector<int> map(base.P.size(),-1);
    std::vector<V3> D;D.push_back(V3(0,-1,0));for(auto&r:dirs)for(auto&d:r)D.push_back(d);D.push_back(V3(0,1,0));
    for(size_t i=0;i<base.P.size();i++)if(mask(D[i])){map[i]=s.P.size();s.P.push_back(base.P[i]+base.N[i]*off);}
    for(size_t t=0;t+2<base.I.size();t+=3){int a=map[base.I[t]],b=map[base.I[t+1]],c=map[base.I[t+2]];if(a<0||b<0||c<0)continue;s.I.push_back(a);s.I.push_back(b);s.I.push_back(c);s.M.push_back(mHair);}
    smoothNormals(s);append(M,s);};
  auto thr=[&](V3 d,float front,float side,float back){return d.z>0?lerp(side,front,smooth(.15f,.85f,d.z/std::max(.2f,std::sqrt(1-d.y*d.y)))):lerp(side,back,smooth(-.1f,-.9f,d.z/std::max(.2f,std::sqrt(1-d.y*d.y))));};
  auto scalp=[&](float th,float ph,float k){V3 d(std::sin(th)*std::sin(ph),std::cos(th),std::sin(th)*std::cos(ph));return headAt(h,d)*k;}; // th from top, ph around (0 = front)
  (void)K;(void)n;
  switch(st.hairK){
  case H_CLAIRE:{ shell(.0055f,[&](V3 d){return d.y>thr(d,.40f,-.10f,-.62f);});
    // fringe: heavy locks from the front crown over the forehead; the longest covers the left brow (+X)
    for(int i=0;i<9;i++){float x=-.062f+i*.0155f+.004f*rnds(sd,i);float len=.6f+.4f*rnd(sd,i+20);bool left=x>.025f&&x<.058f;
      V3 a(x*.6f,.100f,.030f),b(x*.85f,.118f,.098f),c(x*1.05f+.006f*rnds(sd,i+40),.06f,.122f),d(x*1.12f+.012f*rnds(sd,i+60)+(x>0?.006f:-.004f),left?-.012f:.020f-.018f*len,left?.104f:.106f);
      lockM(M,a,b,c,d,.019f+.004f*rnd(sd,i+80),mHair,.45f,V3(0,1,.3f));}
    // sides over the ears
    for(int s=-1;s<=1;s+=2)for(int i=0;i<4;i++){float z=.055f-i*.035f;V3 a(s*.055f,.085f,z*.8f),b(s*.094f,.07f,z),c(s*.10f,.00f,z+.01f),d(s*(.093f+.006f*rnd(sd,i+s*9+100)),-.050f-.02f*rnd(sd,i+s*7+120),z+.016f);lockM(M,a,b,c,d,.020f,mHair,.5f,V3(s,0,0));}
    // back, flaring at the nape
    for(int i=0;i<7;i++){float ph=PI*(.62f+.76f*i/6.f);V3 a=scalp(.55f,ph,.95f),b=scalp(1.2f,ph,1.13f),c=scalp(1.75f,ph,1.12f),d=scalp(2.05f+.12f*rnd(sd,i+140),ph+.15f*rnds(sd,i+150),1.18f);lockM(M,a,b,c,d,.024f,mHair,.5f,normalize(V3(std::sin(ph),0,std::cos(ph))));}
    // messy top spikes + cowlick
    for(int i=0;i<9;i++){float ph=2*PI*i/9+.3f*rnds(sd,i+160),th=.30f+.30f*rnd(sd,i+170);float pj=ph+.25f*rnds(sd,i+180);V3 nr=normalize(scalp(th+.3f,pj,1.f));
      lockM(M,scalp(th*.5f,ph,.93f),scalp(th*.9f,ph,1.12f),scalp(th+.25f,pj,1.14f),scalp(th+.55f+.2f*rnd(sd,i+190),pj,1.07f)+nr*.012f,.024f,mHair,.5f,nr);}
    lockM(M,V3(.01f,.105f,-.03f),V3(.012f,.140f,-.035f),V3(.02f,.152f,-.012f),V3(.026f,.146f,.012f),.011f,mHair,.6f,V3(0,0,1));
  }break;
  case H_BUZZ: shell(.0030f,[&](V3 d){return d.y>thr(d,.45f,-.05f,-.55f);});break;
  case H_SIDEPART:{ shell(.0060f,[&](V3 d){return d.y>thr(d,.50f,-.05f,-.55f);});
    for(int i=0;i<10;i++){float z=.07f-i*.017f;V3 a(.035f,.112f,z),b(.0f,.128f,z+.01f),c(-.06f,.11f,z),d(-.092f,.05f-.01f*rnd(sd,i),z-.01f);lockM(M,a,b,c,d,.018f,mHair,.4f,V3(0,1,0));}
    for(int i=0;i<6;i++){float z=.07f-i*.02f;V3 a(.035f,.112f,z),b(.07f,.11f,z),c(.092f,.07f,z),d(.094f,.03f,z-.005f);lockM(M,a,b,c,d,.016f,mHair,.4f,V3(1,0,0));}
    for(int i=0;i<5;i++){float ph=PI*(.75f+.5f*i/4.f);lockM(M,scalp(.4f,ph,.95f),scalp(.9f,ph,1.09f),scalp(1.4f,ph,1.08f),scalp(1.75f,ph,1.05f),.022f,mHair,.45f);} }break;
  case H_BUN:{ shell(.0070f,[&](V3 d){return d.y>thr(d,.48f,-.05f,-.55f);});
    append(M,ellipsoid(V3(.044f,.040f,.040f),mHair,24),translate(V3(0,.098f,-.078f)));append(M,torus(.030f,.012f,mHair,24),translate(V3(0,.092f,-.064f))*rotX(1.0f));
    for(int s=-1;s<=1;s+=2)for(int i=0;i<4;i++){float z=.06f-i*.03f;lockM(M,V3(s*.04f,.11f,z),V3(s*.085f,.10f,z+.01f),V3(s*.10f,.05f,z),V3(s*.092f,.01f,z-.01f),.016f,mHair,.45f,V3(s,0,0));}
    for(int i=0;i<6;i++){float x=-.05f+i*.02f;lockM(M,V3(x*.5f,.11f,.04f),V3(x,.12f,.09f),V3(x*1.3f,.09f,.1f),V3(x*1.5f+(x>0?.02f:-.02f),.07f,.08f),.014f,mHair,.45f,V3(0,1,0));} }break;
  case H_SHORT:{ shell(.0050f,[&](V3 d){return d.y>thr(d,.48f,-.02f,-.5f);});
    for(int i=0;i<8;i++){float x=-.05f+i*.0143f;lockM(M,V3(x*.6f,.105f,.03f),V3(x*.9f,.125f,.08f),V3(x,.10f,.105f),V3(x*1.05f,.075f,.104f),.016f,mHair,.45f,V3(0,1,.3f));}
    for(int i=0;i<10;i++){float ph=2*PI*i/10;lockM(M,scalp(.2f,ph,.95f),scalp(.5f,ph,1.07f),scalp(.85f,ph,1.06f),scalp(1.05f,ph+.1f,1.05f),.02f,mHair,.45f);} }break;
  case H_SPIKY:{ shell(.0050f,[&](V3 d){return d.y>thr(d,.45f,-.05f,-.55f);});
    for(int i=0;i<14;i++){float ph=2*PI*i/14+.2f*rnds(sd,i),th=.3f+.6f*rnd(sd,i+5);V3 a=scalp(th*.5f,ph,.92f),nr=normalize(scalp(th,ph,1.f));V3 d=scalp(th,ph,1.05f)+normalize(nr+V3(0,.5f,-.3f))*(.05f+.03f*rnd(sd,i+9));lockM(M,a,a+nr*.05f,(a+d)*.5f+nr*.02f,d,.022f,mHair,.55f,nr);} }break;
  case H_LONG: case H_PONY: default:{ shell(.0060f,[&](V3 d){return d.y>thr(d,.42f,-.10f,-.62f);});
    for(int i=0;i<9;i++){float x=-.06f+i*.015f;lockM(M,V3(x*.6f,.10f,.03f),V3(x*.9f,.12f,.095f),V3(x*1.05f,.06f,.118f),V3(x*1.1f,.02f,.105f),.017f,mHair,.45f,V3(0,1,.3f));}
    bool pony=st.hairK==H_PONY;
    for(int i=0;i<12;i++){float ph=PI*(.25f+1.5f*i/11.f);V3 a=scalp(.5f,ph,.95f),b=scalp(1.2f,ph,1.12f),c=scalp(1.8f,ph,1.15f);V3 d=pony?V3(0,-.02f,-.17f):scalp(2.5f,ph,1.25f)+V3(0,-.14f,0);if(pony)c=V3(0,.04f,-.14f);lockM(M,a,b,c,d,.024f,mHair,.5f);}
    if(pony)append(M,sphere(.018f,mHair,16),translate(V3(0,.04f,-.125f))); }break; }
}
static Mesh capMesh(Scene&S,int kind){Mesh M;if(kind==1){ // backwards baseball cap, cream with teal logo; head-centre origin, brim to -Z
    int cream=mkMat(S,remm::paint,hex(0xF4EFE6),0,0,.75f),teal=mkMat(S,remm::paint,hex(0x2EC4B6),0,0,.5f),dark=mkMat(S,remm::paint,hex(0xD8D0C2),0,0,.8f);
    Mesh c=loft({{.030f,.090f,.104f,-.004f},{.058f,.097f,.110f,-.004f},{.090f,.092f,.104f,-.006f},{.115f,.070f,.080f,-.008f},{.130f,.040f,.046f,-.008f},{.136f,.010f,.012f,-.008f}},cream,48,2.2f);
    append(M,c,rotX(-.10f));append(M,rbox(V3(.074f,.0055f,.055f),.85f,cream,8),translate(V3(0,.036f,-.140f))*rotX(-.12f));
    append(M,sphere(.008f,dark,12),rotX(-.10f)*translate(V3(0,.137f,-.008f)));append(M,ellipsoid(V3(.026f,.018f,.006f),teal,16),rotX(-.10f)*translate(V3(0,.088f,-.108f))*rotX(-.35f));
    append(M,ringBand(.030f,.040f,.093f,.107f,-.004f,dark,2.2f),rotX(-.10f));}
  else{ // police cap, navy with black visor and gold badge
    int navy=mkMat(S,remm::paint,hex(0x1A2340),0,0,.7f),blk=mkMat(S,remm::paint,hex(0x08080A),0,0,.25f,1),gold=mkMat(S,remm::paint,hex(0xD9A43A),0,0,.3f,.8f),band=mkMat(S,remm::paint,hex(0x0C0E14),0,0,.6f);
    append(M,loft({{.050f,.090f,.102f,.0f},{.085f,.093f,.105f,.004f},{.112f,.116f,.130f,.012f},{.124f,.118f,.132f,.014f},{.130f,.06f,.07f,.014f},{.132f,.01f,.01f,.014f}},navy,48,2.3f),rotX(.08f));
    append(M,ringBand(.050f,.072f,.092f,.104f,0,band,2.3f),rotX(.08f));append(M,rbox(V3(.072f,.005f,.042f),.9f,blk,8),rotX(.08f)*translate(V3(0,.055f,.112f))*rotX(.38f));
    append(M,ellipsoid(V3(.011f,.014f,.004f),gold,12),rotX(.08f)*translate(V3(0,.090f,.110f))*rotX(-.25f));}
  return M;}
static Mesh glassesMesh(Scene&S,const HeadDims&h,bool round){Mesh M;int mt=mkMat(S,remm::paint,round?hex(0x7A5A3A):hex(0x22252B),0,0,.3f,.6f);
  float sx=round?1.f:1.30f,sy=round?1.f:.78f,R=round?.0175f:.0170f;
  for(int s=-1;s<=1;s+=2){V3 P,N;headFront(h,s*EYEX,EYEY,P,N);V3 c(s*EYEX,EYEY,P.z+.012f);append(M,torus(R,.0016f,mt,40),translate(c)*scale(V3(sx,sy,1))*rotX(PI/2));
    V3 o(c.x+s*R*sx,c.y+.002f,c.z-.002f);V3 ear(s*.090f,-.012f,-.012f);append(M,sweep(bezPts(o,o+V3(s*.01f,0,-.012f),ear+V3(0,.004f,.03f),ear,8),std::vector<float>(9,.0016f),mt,6));}
  V3 a(-EYEX+R*sx,EYEY+.004f,0),b(EYEX-R*sx,EYEY+.004f,0);{V3 P,N;headFront(h,0,EYEY+.004f,P,N);a.z=b.z=P.z+.012f;}
  append(M,sweep(bezPts(a,a+V3(.005f,.004f,.002f),b+V3(-.005f,.004f,.002f),b,6),std::vector<float>(7,.0016f),mt,6));return M;}
static void buildBody(Scene&S,const CStyle&st,Built&B,const HeadDims&h,int mSkin,int mHair){
  int mTop=st.soaked?mkMat(S,remm::wet,st.top,0,0,.22f):st.torn?mkMat(S,remm::vcol,st.top,0,0,.85f):mkMat(S,remm::paint,st.top,0,0,.85f),mTop2=st.soaked?mkMat(S,remm::wet,st.top2,0,0,.25f):mkMat(S,remm::paint,st.top2,0,0,.85f);
  int mBot=st.soaked?mkMat(S,remm::wet,st.bottom,0,0,.25f):mkMat(S,remm::paint,st.bottom,0,0,.9f);
  if(st.soaked){for(int q:{mTop,mTop2,mBot}){S.mats[q].p0=.18f;S.mats[q].rough=.55f;}}
  int mShoe=mkMat(S,remm::paint,st.shoe,0,0,st.shoeK?.22f:.6f,st.shoeK?1.f:0.f),mShoe2=mkMat(S,remm::paint,st.shoe2,0,0,.6f),mWhite=mkMat(S,remm::paint,hex(0xF2F0EA),0,0,.7f);
  float bk=st.bulk;float e=2.5f;
  // ---- torso shells (chest frame: origin at waist; belly frame: waist; pelvis frame: hip joints)
  std::vector<Ring> ch={{.00f,.150f,.104f},{.10f,.158f,.110f},{.22f,.172f,.117f,.004f},{.32f,.181f,.114f},{.385f,.176f,.102f},{.425f,.150f,.088f,-.004f},{.448f,.100f,.068f,-.004f},{.462f,.058f,.050f,-.002f}};
  if(st.topK==T_CARDIGAN||st.botK==B_SKIRT){for(auto&r:ch){r.rx*=.94f;}ch[2].rz*=1.06f;ch[3].rz*=1.04f;}
  for(auto&r:ch){r.rx*=bk;r.rz*=bk;}
  B.m[A_CHEST]=loft(ch,mTop,48,e);
  float hem=st.topK==T_HOODIE?-.17f:st.topK==T_SUIT?-.20f:st.topK==T_CARDIGAN?-.19f:st.topK==T_BOMBER?-.14f:-.13f;
  std::vector<Ring> be={{hem-.01f,.12f*bk,.08f*bk},{hem,.160f*bk,.114f*bk},{hem*.6f,.158f*bk,.112f*bk},{.0f,.150f*bk,.104f*bk},{.08f,.153f*bk,.108f*bk},{.09f,.10f,.07f}};
  if(st.torn){Mesh b=loft(be,mTop,48,e);for(size_t i=0;i<b.P.size();i++)if(b.P[i].y<hem+.005f&&b.P[i].y>hem-.02f){float a=std::atan2(b.P[i].z,b.P[i].x);b.P[i].y+=.045f*std::fabs(std::sin(a*7.f+1.3f))*(.4f+.6f*rnd(st.seed,(int)(a*10)));}smoothNormals(b);B.m[A_BELLY]=b;}
  else B.m[A_BELLY]=loft(be,mTop,48,e);
  std::vector<Ring> pv={{-.095f,.06f,.05f},{-.085f,.128f,.085f},{-.03f,.150f,.100f},{.05f,.153f,.103f},{.135f,.146f,.100f},{.15f,.10f,.07f}};
  if(st.botK==B_SKIRT){pv={{-.46f,.18f,.16f,.01f},{-.45f,.235f,.205f,.01f},{-.25f,.205f,.175f,.005f},{-.03f,.168f,.125f},{.10f,.150f,.106f},{.15f,.145f,.104f},{.16f,.09f,.07f}};}
  B.m[A_PELVIS]=loft(pv,mBot,40,2.3f);
  // ---- garment details
  auto fz=[&](const std::vector<Ring>&R,float x,float y){for(size_t i=0;i+1<R.size();i++)if(y>=R[i].y&&y<=R[i+1].y){float t=(y-R[i].y)/(R[i+1].y-R[i].y);return ringZ(lerp(R[i].rx,R[i+1].rx,t),lerp(R[i].rz,R[i+1].rz,t),lerp(R[i].cz,R[i+1].cz,t),x,e);}return R.back().cz;};
  auto frontPts=[&](const std::vector<Ring>&R,float x0,float y0,float x1,float y1,float lift,int k){std::vector<V3> p;for(int i=0;i<=k;i++){float t=i/(float)k;float x=lerp(x0,x1,t),y=lerp(y0,y1,t);p.push_back(V3(x,y,fz(R,x,y)+lift));}return p;};
  Mesh&C=B.m[A_CHEST];Mesh&Be=B.m[A_BELLY];
  switch(st.topK){
  case T_HOODIE:{ // hood rolled on the back, drawstrings, kangaroo pocket, ribbed hem
    std::vector<V3> hp;std::vector<float> hr;for(int i=0;i<=16;i++){float a=PI*(-.12f+1.24f*i/16.f);hp.push_back(V3(.088f*bk*std::cos(a),.445f+.012f*std::sin(a),-.016f-.088f*bk*std::sin(a)));hr.push_back(.022f+.020f*std::sin(PI*i/16.f));}
    append(C,sweep(hp,hr,mTop,14,.75f,V3(0,1,0)));
    append(C,ellipsoid(V3(.125f*bk,.105f,.030f),mTop,28),translate(V3(0,.355f,-.120f*bk))*rotX(-.28f));
    append(C,ellipsoid(V3(.10f*bk,.075f,.018f),mTop2,24),translate(V3(0,.36f,-.142f*bk))*rotX(-.28f));
    for(int s=-1;s<=1;s+=2){float x=s*.034f;V3 a(x,.445f,fz(ch,x,.445f)+.006f),d(x+s*.010f,.285f,fz(ch,x,.285f)+.010f);append(C,sweep(bezPts(a,a+V3(0,-.03f,.02f),d+V3(0,.05f,.008f),d,10),std::vector<float>(11,.0042f),mWhite,6));
      append(C,capsule(.0055f,.005f,.022f,mShoe2,10),translate(d));}
    append(Be,rbox(V3(.112f*bk,.055f,.016f),.75f,mTop2,8),translate(V3(0,-.078f,fz(be,0,-.078f)-.004f)));
    append(Be,ringBand(hem,hem+.035f,.163f*bk,.117f*bk,0,mTop2,e));}break;
  case T_BOMBER:{
    append(C,torus(.072f*bk,.017f,mTop2,36),translate(V3(0,.452f,-.004f))*scale(V3(1,1.6f,1)));
    append(C,sweep(frontPts(ch,0,.0f,0,.44f,.002f,12),std::vector<float>(13,.0035f),mkMat(S,remm::paint,hex(0xB8B8C0),0,0,.3f,0,0,0),6));
    append(C,ellipsoid(V3(.040f,.030f,.012f),mWhite,16),translate(V3(0,.432f,fz(ch,0,.432f)-.006f)));
    append(Be,ringBand(hem,hem+.04f,.163f*bk,.117f*bk,0,mTop2,e));append(Be,sweep(frontPts(be,0,hem,0,.08f,.002f,8),std::vector<float>(9,.0035f),mTop2,6));
    for(int s=-1;s<=1;s+=2)append(C,rbox(V3(.014f,.03f,.006f),.7f,mTop2,6),translate(V3(s*.075f*bk,.31f,fz(ch,s*.075f*bk,.31f)))*rotY(s*.35f));}break;
  case T_SUIT:{ int mShirt=mWhite,mTie=mkMat(S,remm::paint,st.soaked?hex(0x1A0A10):hex(0x1C2A4A),0,0,.5f);
    append(C,sweep(frontPts(ch,0,.455f,0,.24f,.003f,10),{.030f,.034f,.034f,.030f,.026f,.020f,.016f,.012f,.008f,.005f,.002f},mShirt,10,.18f,V3(0,0,1)));
    append(C,sweep(frontPts(ch,.006f,.452f,.001f,.16f,.009f,12),{.012f,.010f,.012f,.013f,.014f,.015f,.016f,.016f,.017f,.017f,.016f,.010f,.004f},mTie,8,.25f,V3(0,0,1)));
    append(C,ellipsoid(V3(.014f,.012f,.008f),mTie,12),translate(V3(.006f,.435f,fz(ch,.006f,.435f)+.012f)));
    for(int s=-1;s<=1;s+=2)append(C,sweep(frontPts(ch,s*.062f,.452f,s*.010f,.19f,.006f,12),{.010f,.020f,.026f,.026f,.024f,.022f,.020f,.018f,.016f,.012f,.008f,.004f,.002f},mTop2,8,.22f,V3(0,0,1)));
    for(int i=0;i<2;i++)append(Be,sphere(.007f,mTop2,10),translate(V3(0,.02f-.06f*i,fz(be,0,.02f-.06f*i))));}break;
  case T_CARDIGAN:{ append(C,sweep(frontPts(ch,0,.452f,0,.25f,.002f,10),{.030f,.036f,.038f,.036f,.032f,.026f,.020f,.014f,.009f,.005f,.002f},mTop2,10,.18f,V3(0,0,1)));
    for(int i=0;i<4;i++){float y=.22f-.075f*i;append(i<3?C:Be,sphere(.0075f,mWhite,10),translate(V3(0,i<3?y:y,fz(i<3?ch:be,0,y)+.004f)));}
    append(Be,ringBand(hem,hem+.03f,.160f,.113f,0,mTop2,e));}break;
  case T_UNIFORM:{ int gold=mkMat(S,remm::paint,hex(0xD9A43A),0,0,.3f,.8f),blk=mkMat(S,remm::paint,hex(0x08080A),0,0,.35f,.6f);
    for(int s=-1;s<=1;s+=2){float x=s*.078f;append(C,rbox(V3(.040f,.042f,.010f),.8f,mTop2,6),translate(V3(x,.30f,fz(ch,x,.30f)-.004f)));append(C,rbox(V3(.043f,.014f,.012f),.8f,mTop2,6),translate(V3(x,.345f,fz(ch,x,.345f)-.002f)));
      append(C,rbox(V3(.030f,.008f,.050f),.8f,mTop2,6),translate(V3(s*.13f,.425f,-.005f))*rotZ(s*-.35f));}
    append(C,ellipsoid(V3(.016f,.020f,.006f),gold,14),translate(V3(.078f,.385f,fz(ch,.078f,.385f)+.003f)));
    append(C,torus(.064f,.014f,mTop2,32),translate(V3(0,.452f,-.004f))*scale(V3(1,1.4f,1)));
    append(Be,ringBand(-.075f,-.025f,.162f,.114f,0,blk,e));append(Be,rbox(V3(.022f,.018f,.008f),.8f,gold,6),translate(V3(0,-.05f,fz(be,0,-.05f)+.006f)));
    append(Be,rbox(V3(.025f,.06f,.04f),.8f,blk,6),translate(V3(-.165f,-.10f,.01f)));}break;
  default: append(C,torus(.062f,.008f,mTop2,32),translate(V3(0,.452f,-.004f))*scale(V3(1,1.3f,1)));break; }
  // ---- neck, arms, hands
  B.m[A_NECK]=capsule(.030f,.034f,.13f,mSkin,24);for(auto&p:B.m[A_NECK].P)p.y+=.13f;
  bool shortSl=st.topK==T_TEE;
  for(int e2=0;e2<2;e2++){float s=e2?-1:1;
    Mesh ua=capsule(.048f*bk,.045f*bk,UARM,mTop,24);if(shortSl){ua=capsule(.048f,.046f,UARM*.48f,mTop,24);append(ua,capsule(.037f,.034f,UARM,mSkin,20));}for(auto&p:ua.P)if(p.y>0)p.y*=.55f;smoothNormals(ua);
    for(int k=0;k<2&&st.topK==T_HOODIE;k++)append(ua,torus(.050f*bk,.006f,mTop,28),translate(V3(0,-.10f-.08f*k,0))*rotZ(.25f*s)*rotX(.2f*k));
    B.m[A_UARML+e2]=ua;
    Mesh fa;if(shortSl){fa=capsule(.036f,.030f,FARM,mSkin,20);}else{fa=capsule(.047f*bk,.042f*bk,FARM-.01f,mTop,24);
      if(st.topK==T_HOODIE||st.topK==T_BOMBER||st.topK==T_CARDIGAN){append(fa,loft({{-FARM-.012f,.035f,.035f},{-FARM-.008f,.043f,.043f},{-FARM+.035f,.044f,.044f},{-FARM+.04f,.03f,.03f}},mTop2,24));
        if(st.topK==T_HOODIE)for(int k=0;k<2;k++)append(fa,torus(.046f*bk,.006f,mTop,28),translate(V3(0,-FARM+.06f+.045f*k,0))*rotX(.3f*(k?1:-1)));}
      else if(st.topK==T_SUIT){append(fa,ringBand(-FARM+.005f,-FARM+.025f,.036f,.036f,0,mWhite,2));}
      else append(fa,ringBand(-FARM-.004f,-FARM+.02f,.043f,.043f,0,mTop2,2));}
    B.m[A_FARML+e2]=fa;
    Mesh hd=rbox(V3(.0145f,.040f,.037f),.72f,mSkin,6);for(auto&p:hd.P)p=p+V3(-s*.002f,-.046f,.002f);
    append(hd,capsule(.017f,.016f,.012f,mSkin,16));
    V3 t0(-s*.010f,-.020f,.026f);append(hd,sweep(bezPts(t0,t0+V3(-s*.010f,-.012f,.012f),V3(-s*.024f,-.056f,.042f),V3(-s*.028f,-.072f,.036f),8),{.0115f,.011f,.0105f,.010f,.0095f,.009f,.0085f,.008f,.006f},mSkin,10));
    B.m[A_HANDL+e2]=hd;
    Mesh fg;for(int k=0;k<4;k++){float z=.0265f-k*.0177f,L=(k==0?.072f:k==1?.078f:k==2?.073f:.060f),cu=.10f+.06f*k;V3 a(0,.008f,z),b(0,-L*.45f,z),c(-s*L*.22f*(1+cu),-L*.82f,z*1.02f),d(-s*L*.42f*(1+cu),-L*.95f,z*1.03f);
      append(fg,sweep(bezPts(a,b,c,d,8),{.0090f,.0090f,.0088f,.0086f,.0083f,.0080f,.0077f,.0073f,.0062f},mSkin,10));}
    B.m[A_FINGL+e2]=fg;
    // legs
    Mesh th=capsule(.079f,.061f,THIGH,mBot,24);if(st.botK==B_SKIRT)th=capsule(.062f,.050f,THIGH,mBot,20);if(st.botK==B_SHORTS){th=capsule(.080f,.068f,THIGH*.55f,mBot,24);append(th,capsule(.064f,.050f,THIGH,mSkin,20));}
    B.m[A_THIGHL+e2]=th;
    Mesh sn;if(st.botK==B_SKIRT||st.botK==B_SHORTS){sn=capsule(.050f,.036f,SHIN,mkMat(S,remm::paint,st.botK==B_SKIRT?st.skin*V3(.85f,.80f,.78f):st.skin,0,0,.6f),20);}
    else{sn=capsule(.061f,.050f,SHIN-.01f,mBot,24);append(sn,loft({{-SHIN-.01f,.044f,.048f,.004f},{-SHIN-.005f,.055f,.060f,.004f},{-SHIN+.05f,.054f,.058f,.002f},{-SHIN+.06f,.04f,.04f}},mBot,24));
      if(st.botK==B_JEANS)append(sn,torus(.058f,.005f,mBot,24),translate(V3(0,-.02f,0))*rotX(.15f));}
    B.m[A_SHINL+e2]=sn;
    Mesh ft;if(st.shoeK==0){ft=rbox(V3(.046f,.038f,.118f),.82f,mShoe,8);for(auto&p:ft.P)p=p+V3(0,-.033f,.045f);append(ft,rbox(V3(.050f,.012f,.124f),.9f,mShoe2==mShoe?mWhite:mkMat(S,remm::paint,hex(0xD8D8DC),0,0,.7f),8),translate(V3(0,-.060f,.045f)));
        append(ft,ellipsoid(V3(.004f,.016f,.045f),mShoe2,12),translate(V3(s*.045f,-.030f,.04f))*rotX(.3f));append(ft,ellipsoid(V3(.030f,.006f,.030f),mWhite,12),translate(V3(0,-.000f,.075f))*rotX(-.45f));}
      else{ft=rbox(V3(.041f,.030f,.115f),.88f,mShoe,8);for(auto&p:ft.P)p=p+V3(0,-.040f,.05f);append(ft,rbox(V3(.043f,.007f,.118f),.9f,mShoe2,8),translate(V3(0,-.066f,.05f)));}
    B.m[A_FOOTL+e2]=ft;}
  (void)mHair;(void)h;
}
// ======================= props =======================
static Mesh pistolMesh(Scene&S){Mesh M;int blk=mkMat(S,remm::paint,hex(0x141417),0,0,.28f,.7f),dk=mkMat(S,remm::paint,hex(0x26262B),0,0,.4f);
  append(M,rbox(V3(.013f,.020f,.046f),.8f,dk,6),translate(V3(0,-.004f,-.008f))*rotX(.22f));append(M,rbox(V3(.0145f,.092f,.017f),.9f,blk,6),translate(V3(0,.040f,.050f)));
  append(M,torus(.014f,.003f,blk,20),translate(V3(0,.028f,.024f))*rotZ(PI/2)*scale(V3(1,1,1)));return M;} // grip frame: barrel along +Y, top +Z
static Mesh flashMesh(Scene&S,int&lens){Mesh M;int blk=mkMat(S,remm::paint,hex(0x1A1A1E),0,0,.3f,.6f);(void)lens;
  append(M,cylinder(.016f,.17f,blk,20),translate(V3(0,-.06f,0)));append(M,lathe({{.016f,.11f,0},{.024f,.13f,0},{.024f,.15f,0},{1e-4f,.151f,0}},blk,24));
  int gl=mkMat(S,remm::glow,V3(1),V3(1.f,.95f,.82f),30);append(M,cylinder(.020f,.004f,gl,20),translate(V3(0,.149f,0)));return M;} // beam along +Y
static Mesh caseMesh(Scene&S){Mesh M;int lea=mkMat(S,remm::paint,hex(0x3B2416),0,0,.45f,.4f),met=mkMat(S,remm::paint,hex(0xC9A55A),0,0,.25f,.8f);
  append(M,rbox(V3(.050f,.155f,.205f),.75f,lea,8),translate(V3(0,.205f,0)));append(M,torus(.030f,.007f,lea,20),translate(V3(0,.035f,0))*rotZ(PI/2));
  for(int s=-1;s<=1;s+=2)append(M,rbox(V3(.053f,.012f,.016f),.8f,met,6),translate(V3(0,.07f,s*.12f)));return M;} // handle at origin, body along +Y (down when held)
static Mesh cupMesh(Scene&S){Mesh M;int cer=mkMat(S,remm::ceramic,hex(0xF4F1EA),hex(0x2E5BB8),0,.2f,.056f);
  std::vector<V3> p={{1e-4f,0,0},{.024f,0,0},{.026f,.004f,0},{.030f,.012f,0},{.040f,.035f,0},{.044f,.058f,0},{.045f,.062f,0},{.041f,.062f,0},{.039f,.058f,0},{.035f,.036f,0},{.025f,.014f,0},{1e-4f,.010f,0}};
  append(M,lathe(p,cer,48));append(M,torus(.016f,.004f,cer,24),translate(V3(.050f,.036f,0))*rotX(PI/2)*scale(V3(1,1,1.25f)));return M;}
int addCapProp(Scene&S){return S.add(S.addMesh(capMesh(S,1)),Xf());}
int addBriefcaseProp(Scene&S){Mesh m;append(m,caseMesh(S),rotZ(PI));return S.add(S.addMesh(m),Xf());} // free prop: handle at origin, case hangs to -Y
int addTeacupProp(Scene&S){return S.add(S.addMesh(cupMesh(S)),Xf());}
int addPistolProp(Scene&S){return S.add(S.addMesh(pistolMesh(S)),Xf());}
int addFlashlightProp(Scene&S){int l;return S.add(S.addMesh(flashMesh(S,l)),Xf());}
// ======================= actor =======================
Actor addActor(Scene&S,Cast c,uint32_t seed){Actor a;a.who=c;CStyle st=styleFor(c,seed);a.sc=st.sc;a.skin=st.skin;a.hairCol=st.hair;
  // hidden villager for compatibility (personJoint works, posePerson is a harmless no-op on empty meshes)
  a.p.st.seed=seed;a.p.st.scale=st.sc*1.02f;for(int i=0;i<30;i++)a.p.parts.push_back(S.add(-1,Xf()));
  HeadDims h;if(c==C_GRANDMA){h.jaw=.55f;h.W=.088f;h.Df=.095f;}if(c==C_HOST||c==C_HOST_SOAKED||c==C_OFFICER1){h.jaw=.55f;h.Hc=.134f;h.W=.087f;h.nose=.013f;}if(c==C_FRIEND){h.jaw=.62f;h.Hc=.132f;}
  int mSkin=mkMat(S,remm::vcol,st.skin,0,0,.6f);int mHair=mkMat(S,remm::hair,st.hair,st.hairBand,0,.6f,.050f,.066f);
  Built B;buildBody(S,st,B,h,mSkin,mHair);
  // head: skull + ears + hair; vertex colour carries the blush
  std::vector<std::vector<V3>> dirs;auto rows=headRows(h,44,72,&dirs);Mesh hm=gridWrap(rows,headAt(h,V3(0,-1,0)),headAt(h,V3(0,1,0)),mSkin);
  hm.C.resize(hm.P.size());for(size_t i=0;i<hm.P.size();i++){V3 p=hm.P[i];hm.N[i]=faceN(p,hm.N[i]);float b=std::exp(-(sq((std::fabs(p.x)-.052f)/.016f)+sq((p.y+.040f)/.010f)))*smooth(.03f,.07f,p.z);hm.C[i]=lerp(V3(1),V3(1.f,.80f,.80f),b*(c==C_GRANDMA?.6f:.45f));}
  for(int s=-1;s<=1;s+=2){Mesh ear=ellipsoid(V3(.010f,.021f,.015f),mSkin,16);ear.C.assign(ear.P.size(),V3(.97f,.9f,.9f));append(hm,ear,translate(V3(s*.086f,-.022f,-.008f))*rotY(s*.3f));}
  if(st.mustache){int mm=mkMat(S,remm::paint,hex(0x9A9692),0,0,.8f);for(int s=-1;s<=1;s+=2){V3 P,N;headFront(h,s*.012f,-.061f,P,N);Mesh mu=ellipsoid(V3(.015f,.0055f,.006f),mm,14);mu.C.assign(mu.P.size(),V3(1));append(hm,mu,translate(P+N*.002f)*rotZ(s*-.18f));}}
  { Mesh hr;buildHair(st,h,hr,mHair,rows,dirs);hr.C.assign(hr.P.size(),V3(1));append(hm,hr);}
  B.m[A_HEAD]=std::move(hm);
  // face decals
  int mEye=mkMat(S,remm::eye,st.iris,st.skin,3.2f,.6f,st.brow?1.f:0.f,1.f,1.f,st.hair*.55f+V3(.004f));
  float u0=-1.35f,u1=1.40f;B.m[A_EYEL]=decal(h,EYEX,EYEY,EYEU,u0,u1,-.78f,1.55f,1,mEye);B.m[A_EYER]=decal(h,-EYEX,EYEY,EYEU,-u1,-u0,-.78f,1.55f,-1,mEye);
  int mMouth=mkMat(S,remm::mouth,hex(0x3A0C10),st.skin,0,.6f,0,0,0,hex(0x5A2A24)*(c==C_FRIEND?.5f:1.f));B.m[A_MOUTH]=decal(h,0,MOUTHY,MOUTHU,-1.7f,1.7f,-1.5f,.85f,0,mMouth,.0009f,36,24);
  // skin parts get a neutral vertex colour
  for(int i:{A_NECK,A_HANDL,A_HANDR,A_FINGL,A_FINGR})B.m[i].C.assign(B.m[i].P.size(),V3(1));
  if(st.torn)for(int i:{A_BELLY,A_CHEST,A_FARMR,A_UARMR}){Mesh&m=B.m[i];m.C.assign(m.P.size(),V3(1));V3 stain=hex(0x6A0C14);V3 k(stain.x/st.top.x,stain.y/st.top.y,stain.z/st.top.z);
    for(size_t j=0;j<m.P.size();j++){V3 p=m.P[j]+V3(i*3.1f,0,0);float n=noise3(p*9.f,61)*.65f+noise3(p*23.f,62)*.35f;float low=i==A_BELLY?1.f:i==A_CHEST?smooth(.32f,.05f,m.P[j].y):.7f;float f=smooth(.54f,.60f,n*(.75f+.4f*low))*(m.P[j].z>-.02f||i>A_CHEST?1.f:.4f);m.C[j]=lerp(V3(1),k,f);}}
  for(int i=0;i<A_COUNT;i++){if(B.m[i].C.size()!=B.m[i].P.size())B.m[i].C.assign(B.m[i].P.size(),V3(1));a.parts.push_back(S.add(S.addMesh(std::move(B.m[i])),Xf(),seed*97+i));}
  a.head=a.parts[A_HEAD];a.eyeGlowL=a.parts[A_EYEL];a.eyeGlowR=a.parts[A_EYER];a.mouthI=a.parts[A_MOUTH];
  for(int i:{A_EYEL,A_EYER,A_MOUTH})S.inst[a.parts[i]].shadow=false;
  // accessories
  if(st.cap)a.extra[X_CAP]=S.add(S.addMesh(capMesh(S,st.cap)),Xf());
  if(st.glasses){a.extra[X_GLASSES]=S.add(S.addMesh(glassesMesh(S,h,st.round)),Xf());}
  if(c==C_HOST||c==C_HOST_SOAKED){a.extra[X_BRIEFCASE]=S.add(S.addMesh(caseMesh(S)),Xf());a.show[X_BRIEFCASE]=c==C_HOST;}
  if(c==C_GRANDMA)a.extra[X_TEACUP]=addTeacupProp(S);
  if(c==C_OFFICER1||c==C_OFFICER2){a.extra[X_PISTOL]=addPistolProp(S);a.show[X_PISTOL]=false;}
  if(c==C_OFFICER2){a.extra[X_FLASHLIGHT]=addFlashlightProp(S);Light l;l.type=L_SPOT;l.radius=.025f;l.power=V3(1.f,.93f,.80f)*14.f;l.cosIn=std::cos(.16f);l.cosOut=std::cos(.30f);l.volume=1.2f;a.spot=S.addLight(l);}
  if(c==C_HOST_SOAKED){ // dark-red drape over the left shoulder: one glossy shape (direction.md sec. 6 rule 4)
    int bl=mkMat(S,remm::blood,hex(0x6A0C14),0,0,.12f);Mesh d;V3 p0(.10f,.30f,.115f),p1(.15f,.47f,.06f),p2(.17f,.47f,-.07f),p3(.12f,.25f,-.125f);
    std::vector<V3> P=bezPts(p0,p1,p2,p3,16);std::vector<float> R;for(int i=0;i<=16;i++){float t=i/16.f;R.push_back(.020f+.012f*std::sin(PI*t)+.006f*std::sin(t*17));}append(d,sweep(P,R,bl,12,.6f,V3(1,0,0)));
    append(d,sweep(bezPts(V3(.13f,.44f,.08f),V3(.12f,.40f,.13f),V3(.10f,.30f,.14f),V3(.09f,.22f,.13f),10),{.012f,.013f,.013f,.012f,.011f,.010f,.009f,.008f,.007f,.006f,.004f},bl,10,.6f,V3(0,0,1)));
    a.extra[X_DRAPE]=S.add(S.addMesh(d),Xf());}
  return a;}
static float eyeCode(float lid,float brow,float red,float pupil){int lq=(int)std::lround(clampf(lid,0,1)*64),bq=(int)std::lround(clampf((brow+1)/2.4f,0,1)*32),rq=(int)std::lround(clampf(red,0,1)*128),pq=(int)std::lround(clampf(pupil/1.5f,0,1)*15);
  return (float)((((lq*33+bq)*129+rq)*16)+pq);}
void poseActor(Scene&S,Actor&a,const PersonPose&q,float t,float red){Rig r=solveRig(a.sc,q,t);for(int i=0;i<A_COUNT;i++)S.inst[a.parts[i]].xf=r.x[i];
  float rr=clampf(red*a.eyeGlow,0,1);
  S.inst[a.parts[A_EYEL]].tint=V3(q.gazeX,q.gazeY,eyeCode(q.lidL,q.brow,rr,a.pupil));S.inst[a.parts[A_EYER]].tint=V3(q.gazeX,q.gazeY,eyeCode(q.lidR,q.brow,rr,a.pupil));
  S.inst[a.mouthI].tint=V3(q.mouth,a.smile,a.wide);
  Xf hd=r.x[A_HEAD];
  if(a.extra[X_CAP]>=0){S.inst[a.extra[X_CAP]].xf=hd;S.inst[a.extra[X_CAP]].visible=a.show[X_CAP];}
  if(a.extra[X_GLASSES]>=0){S.inst[a.extra[X_GLASSES]].xf=hd;S.inst[a.extra[X_GLASSES]].visible=a.show[X_GLASSES];}
  if(a.extra[X_DRAPE]>=0){S.inst[a.extra[X_DRAPE]].xf=r.x[A_CHEST];S.inst[a.extra[X_DRAPE]].visible=a.show[X_DRAPE];}
  if(a.extra[X_BRIEFCASE]>=0){S.inst[a.extra[X_BRIEFCASE]].xf=r.grip[0];S.inst[a.extra[X_BRIEFCASE]].visible=a.show[X_BRIEFCASE];}   // left hand
  if(a.extra[X_TEACUP]>=0){S.inst[a.extra[X_TEACUP]].xf=r.grip[1]*translate(V3(.0f,.0f,-.02f))*rotX(PI/2);S.inst[a.extra[X_TEACUP]].visible=a.show[X_TEACUP];} // right hand, rim up (thumb side)
  if(a.extra[X_PISTOL]>=0){S.inst[a.extra[X_PISTOL]].xf=r.grip[1];S.inst[a.extra[X_PISTOL]].visible=a.show[X_PISTOL];}            // right hand
  if(a.extra[X_FLASHLIGHT]>=0){Xf g=r.grip[0];S.inst[a.extra[X_FLASHLIGHT]].xf=g;S.inst[a.extra[X_FLASHLIGHT]].visible=a.show[X_FLASHLIGHT];  // left hand, beam along the fingers
    if(a.spot>=0){Light&l=S.lights[a.spot];Xf u=unscaleXf(g);l.pos=g.p(V3(0,.16f,0));l.dir=u.Y;l.on=a.show[X_FLASHLIGHT]&&a.flashOn;l.power=V3(1.f,.93f,.80f)*(14.f*a.flashPower);}}
  // fingers close round held props
  (void)t;}
Xf actorJoint(const Actor&a,const PersonPose&q,const char*n,float t){Rig r=solveRig(a.sc,q,t);auto is=[&](const char*s){return !strcmp(s,n);};HeadDims h;
  auto face=[&](float x,float y){V3 P,N;headFront(h,x,y,P,N);return P;};
  if(is("head"))return unscaleXf(r.x[A_HEAD]);if(is("eyes"))return unscaleXf(r.x[A_HEAD]*translate(V3(0,EYEY,face(0,EYEY).z+.004f)));
  if(is("eyeL"))return unscaleXf(r.x[A_HEAD]*translate(face(EYEX,EYEY)));if(is("eyeR"))return unscaleXf(r.x[A_HEAD]*translate(face(-EYEX,EYEY)));
  if(is("mouth"))return unscaleXf(r.x[A_HEAD]*translate(face(0,MOUTHY)));if(is("top"))return unscaleXf(r.x[A_HEAD]*translate(V3(0,.13f,0)));
  if(is("chest"))return unscaleXf(r.x[A_CHEST]*translate(V3(0,.30f,.12f)));if(is("neck"))return unscaleXf(r.x[A_NECK]);if(is("pelvis"))return unscaleXf(r.x[A_PELVIS]);
  if(is("handL"))return unscaleXf(r.x[A_HANDL]*translate(V3(0,-.05f,0)));if(is("handR"))return unscaleXf(r.x[A_HANDR]*translate(V3(0,-.05f,0)));
  if(is("wristL"))return unscaleXf(r.x[A_HANDL]);if(is("wristR"))return unscaleXf(r.x[A_HANDR]);if(is("gripL"))return unscaleXf(r.grip[0]);if(is("gripR"))return unscaleXf(r.grip[1]);
  if(is("footL"))return unscaleXf(r.x[A_FOOTL]);if(is("footR"))return unscaleXf(r.x[A_FOOTR]);if(is("shoulderL"))return unscaleXf(r.sh0[0]);if(is("shoulderR"))return unscaleXf(r.sh0[1]);
  if(is("elbowL"))return unscaleXf(r.x[A_FARML]);if(is("elbowR"))return unscaleXf(r.x[A_FARMR]);if(is("kneeL"))return unscaleXf(r.x[A_SHINL]);if(is("kneeR"))return unscaleXf(r.x[A_SHINR]);
  return unscaleXf(r.x[A_HEAD]);}
}
