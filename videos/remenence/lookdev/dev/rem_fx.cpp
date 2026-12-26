// REMENENCE FX: darkness tendrils, ink pour, embers, darkness pillar, shards, droplets, pools. Rigid instances only (animate by transform/visibility/tint).
#include "rem_int.h"
namespace rem {
static V3 CORE(){return hex(0x050208);}
static int rimMat(Scene&S,V3 edge,float emit=5.f,float pw=2.6f,float veins=.6f){return mkMat(S,remm::rimGlow,CORE()*.5f,edge,emit,.25f,pw,veins,.6f);}
static void camTint(Scene&S,int id){S.inst[id].tint=inverse(S.inst[id].xf).p(S.cam.pos);}
// segment j of a chain: ellipsoid stretched along the local tangent so neighbours fuse into a smooth tube
static Xf segXf(V3 p,V3 a,V3 b,float r){V3 d=b-a;float L=length(d);Xf f=frameYZ(L>1e-6f?d:V3(0,1,0),V3(0,0,1),p);float ly=std::max(r,L*.5f*1.35f);f.X=f.X*r;f.Y=f.Y*ly;f.Z=f.Z*r;return f;}
// ---- tendrils
Tendrils addTendrils(Scene&S,int n,int per,V3 glow){Tendrils T;T.n=n;T.per=per;T.sub=3;int m=rimMat(S,glow*1.6f,5.f,2.4f,.5f);int sm=S.addMesh(sphere(1,m,20));
  for(int i=0;i<n*per*T.sub;i++){int id=S.add(sm,Xf(),i);S.inst[id].visible=false;T.seg.push_back(id);}return T;}
void poseTendrils(Scene&S,Tendrils&T,std::function<void(int,float,V3&,float&)> curve,float grow){int k=T.per*T.sub;std::vector<V3> P(k+2);std::vector<float> R(k+2);
  for(int i=0;i<T.n;i++){for(int j=-1;j<=k;j++){float u=(j+.5f)/k;V3 p;float r;curve(i,clampf(u,0,1),p,r);P[j+1]=p;R[j+1]=r;}
    for(int j=0;j<k;j++){float u=(j+.5f)/k;int id=T.seg[i*k+j];float r=R[j+1];bool vis=u<=grow&&r>1e-4f;if(vis&&u>grow-1.f/k)r*=.6f;
      S.inst[id].visible=vis;if(!vis)continue;S.inst[id].xf=segXf(P[j+1],P[j],P[j+2],std::max(r,1e-4f));camTint(S,id);}}}
// ---- ink pour
// ink pour: glossy black pool + bubbling noisy mounds + tapering lofted streams that rise, twist and sway (rim-lit, no per-blob outlines)
static Mesh inkStream(int m,uint32_t sd){std::vector<std::vector<V3>> rows;int nr=26,na=18;float ph=rnd(sd,1)*6.28f,ph2=rnd(sd,2)*6.28f,wa=1.2f+1.6f*rnd(sd,3);
  for(int i=0;i<=nr;i++){float u=i/(float)nr;float cx=wa*std::sin(u*2.6f+ph)*u*u,cz=wa*.7f*std::cos(u*2.1f+ph2)*u*u;
    float r=lerp(1.f,.5f,smooth(0,.18f,u))*lerp(1.f,.22f,smooth(.15f,1.f,u))+.45f*smooth(.08f,0,u); // flared foot, long taper
    float head=.55f*std::exp(-((u-.84f)/.08f)*((u-.84f)/.08f));r+=head;if(u>.9f)r*=std::sqrt(std::max(0.f,1-((u-.9f)/.1f)*((u-.9f)/.1f)))*.9f+.1f;std::vector<V3> row;
    for(int j=0;j<na;j++){float a=2*PI*j/na;float n=noise3(V3(std::cos(a)*1.3f,u*4.f+sd,std::sin(a)*1.3f),131)*.5f+.75f;row.push_back(V3(cx+std::cos(a)*r*n,u,cz-std::sin(a)*r*n));}rows.push_back(row);}
  return gridWrap(rows,V3(0,-.02f,0),V3(rows.back()[0].x*0+wa*std::sin(2.6f+ph),1.02f,wa*.7f*std::cos(2.1f+ph2)),m);}
static Mesh inkMound(int m,uint32_t sd){std::vector<std::vector<V3>> rows;int nr=10,na=28;for(int i=0;i<nr;i++){float u=i/(float)nr;float y=std::sin(u*PI*.5f),r=std::cos(u*PI*.5f)+.08f*(1-u);std::vector<V3> row;
    for(int j=0;j<na;j++){float a=2*PI*j/na;float n=.8f+.4f*noise3(V3(std::cos(a)*1.5f,u*2.f,std::sin(a)*1.5f+sd),151);row.push_back(V3(std::cos(a)*r*n,y*n,-std::sin(a)*r*n));}rows.push_back(row);}
  return gridWrap(rows,V3(0,-.01f,0),V3(0,1.05f,0),m);}
InkPour addInkPour(Scene&S,V3 c,float radius,V3 edge,int nb,uint32_t sd){InkPour P;P.radius=radius;int ms=mkMat(S,remm::inkRim,CORE()*.5f,edge*1.5f,2.4f,.2f,5.5f),mm=mkMat(S,remm::inkRim,CORE()*.5f,edge*1.3f,2.4f,.2f,5.f);
  int pm=mkMat(S,remm::wet,CORE(),0,0,.08f);{std::vector<std::vector<V3>> rows;int nr=8,na=96;for(int i=0;i<nr;i++){float u=i/(float)nr;float y=.014f*std::sin(u*PI*.5f)+.002f,r=std::cos(u*PI*.5f);std::vector<V3> row;
      for(int j=0;j<na;j++){float a=2*PI*j/na;float n=.78f+.30f*noise3(V3(std::cos(a)*2.2f,sd*.37f,std::sin(a)*2.2f),171)+.10f*noise3(V3(std::cos(a)*7.f,1.7f,std::sin(a)*7.f),172);row.push_back(V3(std::cos(a)*r*n,y,-std::sin(a)*r*n));}rows.push_back(row);}
    P.pool=S.add(S.addMesh(gridWrap(rows,V3(0,-.002f,0),V3(0,.017f,0),pm)),translate(c)*scale(V3(1e-3f)));}
  int ns=std::max(4,nb/5),nm=std::max(3,nb/8);std::vector<int> smesh,mmesh;for(int k=0;k<4;k++){smesh.push_back(S.addMesh(inkStream(ms,sd*13+k)));mmesh.push_back(S.addMesh(inkMound(mm,sd*17+k)));}
  for(int i=0;i<ns+nm;i++){bool st=i<ns;float a=2*PI*rnd(sd,i),rr=radius*(st?.15f+.70f*std::sqrt(rnd(sd,i+100)):.2f+.7f*std::sqrt(rnd(sd,i+100)));
    P.off.push_back(c+V3(std::cos(a)*rr,0,std::sin(a)*rr));P.ph.push_back(rnd(sd,i+300));P.kind.push_back(st?0:1);
    P.r.push_back(st?radius*(.065f+.06f*rnd(sd,i+200)):radius*(.12f+.16f*rnd(sd,i+200)));P.h.push_back(st?(.5f+.8f*rnd(sd,i+400))*std::max(1.f,radius*.7f):(.35f+.4f*rnd(sd,i+400)));
    int id=S.add(st?smesh[i%4]:mmesh[i%4],Xf(),i);S.inst[id].visible=false;P.blob.push_back(id);}
  return P;}
void poseInkPour(Scene&S,InkPour&P,float amt,float t){amt=clampf(amt,0,1);V3 c=S.inst[P.pool].xf.T;float pr=P.radius*smooth(0,.35f,amt)*(1+.02f*std::sin(t*3));
  S.inst[P.pool].xf=translate(c)*scale(V3(std::max(pr,1e-3f),1+amt,std::max(pr,1e-3f)));S.inst[P.pool].visible=amt>.01f;
  for(size_t i=0;i<P.blob.size();i++){int id=P.blob[i];V3 o=P.off[i];float d=length(V3(o.x-c.x,0,o.z-c.z))/std::max(P.radius,1e-3f);float ph=P.ph[i];Xf x;bool vis;
    if(P.kind[i]==0){float on=smooth(.25f+d*.35f,.55f+d*.35f,amt);float H=P.h[i]*on*(.82f+.18f*std::sin(t*(1.1f+ph)+ph*9));float R=P.r[i]*(.4f+.6f*on);
      x=translate(o)*rotY(t*(.6f+.9f*ph)*(i%2?1:-1)+ph*6)*rotZ(.10f*std::sin(t*1.3f+ph*5))*rotX(.10f*std::cos(t*1.1f+ph*4))*scale(V3(R,std::max(H,1e-3f),R));vis=H>.02f;}
    else{float on=smooth(d*.3f,d*.3f+.3f,amt);float bub=.75f+.25f*std::sin(t*(2.2f+ph*2)+ph*11);float R=P.r[i]*on;float H=R*P.h[i]*bub*(.6f+.6f*amt);
      x=translate(o)*rotY(ph*6+t*.3f)*scale(V3(std::max(R,1e-3f),std::max(H,1e-3f),std::max(R,1e-3f)));vis=R>.01f;}
    S.inst[id].visible=vis;S.inst[id].xf=x;camTint(S,id);}}
// ---- embers
Embers addEmbers(Scene&S,int n,V3 lo,V3 hi,V3 col,float glow,uint32_t sd){Embers E;E.lo=lo;E.hi=hi;int m=mkMat(S,remm::ember,col*.2f,col,glow);int sm=S.addMesh(sphere(1,m,8));
  for(int i=0;i<n;i++){E.seed.push_back(V3(rnd(sd,i),rnd(sd,i+1000),rnd(sd,i+2000)));int id=S.add(sm,Xf(),i);S.inst[id].shadow=false;E.p.push_back(id);}return E;}
void poseEmbers(Scene&S,Embers&E,float t,float amt){V3 d=E.hi-E.lo;for(size_t i=0;i<E.p.size();i++){V3 s=E.seed[i];float sp=E.speed*(.5f+s.z);float y=std::fmod(s.y+t*sp/std::max(d.y,.01f),1.f);
    V3 p=E.lo+V3(d.x*s.x+.15f*std::sin(t*1.3f+i),d.y*y,d.z*s.z+.15f*std::cos(t*1.1f+i*.7f));float fade=smooth(0,.1f,y)*smooth(1,.75f,y)*amt;float fl=.6f+.4f*std::sin(t*13.f+i*2.1f);
    float r=(.010f+.016f*s.x)*(.5f+.5f*fade);int id=E.p[i];S.inst[id].visible=fade>.02f;S.inst[id].xf=translate(p)*scale(V3(r));S.inst[id].tint=V3(fade*fl);}}
// ---- darkness pillar
Pillar addPillar(Scene&S,V3 base,float radius,float height,V3 edge,int rings,int strands){Pillar P;P.base=base;P.radius=radius;P.height=height;if(lum(edge)<=0)edge=hex(0xC1121F);
  int m=rimMat(S,edge*1.6f,4.f,4.5f,.3f);
  // 3 billowing columns (unit height, radius 1), each a loft with a noisy radius; they rotate at different rates and scale with the eruption
  for(int c=0;c<3;c++){std::vector<std::vector<V3>> rows;int nr=std::max(12,rings),na=40;for(int i=0;i<=nr;i++){float u=i/(float)nr;std::vector<V3> row;for(int j=0;j<na;j++){float a=2*PI*j/na;
        float n=noise3(V3(std::cos(a)*1.6f+c*5.f,u*5.f,std::sin(a)*1.6f),97+c);float r=(.75f+.5f*n)*(1+.9f*smooth(.22f,0,u))*(1-.35f*u)*(c==0?1.f:.85f-.1f*c);if(i==nr)r*=.35f;
        row.push_back(V3(std::cos(a)*r,u,-std::sin(a)*r));}rows.push_back(row);}
    int id=S.add(S.addMesh(gridWrap(rows,V3(0,0,0),V3(0,1.01f,0),m)),Xf(),c);S.inst[id].visible=false;P.ring.push_back(id);}
  int ms=rimMat(S,edge*1.5f,3.5f,2.4f,0.f);int ss=S.addMesh(sphere(1,ms,14));for(int i=0;i<strands*40;i++){int id=S.add(ss,Xf(),i);S.inst[id].visible=false;P.strand.push_back(id);}return P;}
void posePillar(Scene&S,Pillar&P,float er,float t){er=clampf(er,0,1);float H=P.height*ease(er*1.25f);
  for(size_t c=0;c<P.ring.size();c++){int id=P.ring[c];float R=P.radius*smooth(0,.2f,er)*(1+.04f*std::sin(t*5.f+c));float a=t*(c==1?-1.7f:1.2f+.6f*c)+c;
    V3 off=c?V3(std::cos(t*1.3f+c*2)*.12f,0,std::sin(t*1.1f+c*2)*.12f)*P.radius:V3(0);S.inst[id].visible=er>.01f;S.inst[id].xf=translate(P.base+off)*rotY(a)*scale(V3(R,std::max(H,.01f),R));camTint(S,id);}
  int ns=P.strand.size()/40;for(int s=0;s<ns;s++){V3 prev;for(int j=0;j<40;j++){int id=P.strand[s*40+j];float u=(j+.5f)/40;float y=u*P.height*1.05f;float a=s*2*PI/ns+u*7.f-t*3.f;float R=P.radius*(1.25f+.9f*smooth(.3f,0,u)+.25f*std::sin(u*13+s));
    V3 p=P.base+V3(std::cos(a)*R,y,std::sin(a)*R);float u2=(j+1.5f)/40,a2=s*2*PI/ns+u2*7.f-t*3.f,R2=P.radius*(1.25f+.9f*smooth(.3f,0,u2)+.25f*std::sin(u2*13+s));V3 q=P.base+V3(std::cos(a2)*R2,u2*P.height*1.05f,std::sin(a2)*R2);
    float r=P.radius*(.07f+.05f*h01(hashu(s*7+3)))*(1-u*.7f);bool vis=y<=H*(.75f+.3f*h01(hashu(s*5+1)))&&er>.05f;S.inst[id].visible=vis;if(vis){S.inst[id].xf=segXf(p,j?prev:p,q,r);camTint(S,id);}prev=p;}}}
// ---- shards
Shards addShards(Scene&S,int n,V3 c,float size,int kind,uint32_t sd,V3 tint){Shards Z;Z.centre=c;Z.size=size;
  int mA=kind==0?mkMat(S,remm::glass,hex(0x2E6B3A)*.6f,V3(.4f,1.f,.5f),.25f):mkMat(S,remm::ceramic,hex(0xF4F1EA),hex(0x2E5BB8),0,.2f,10.f),mB=kind==0?mA:mkMat(S,remm::ceramic,hex(0xF4F1EA),hex(0x2E5BB8),0,.2f,-10.f);
  for(int i=0;i<n;i++){Mesh m;int k=3+(int)(rnd(sd,i)*3);std::vector<V3> pts;float sz=size*(.25f+.75f*rnd(sd,i+7));for(int j=0;j<k;j++){float a=2*PI*(j+.3f*rnds(sd,i*9+j))/k;pts.push_back(V3(std::cos(a)*sz*(.5f+.5f*rnd(sd,i*13+j)),std::sin(a)*sz*(.5f+.5f*rnd(sd,i*17+j)),0));}
    float th=kind==0?size*.06f:size*.10f;bool rim=kind==1&&rnd(sd,i+40)<.35f;int mt=rim?mB:mA;
    for(int sdn=0;sdn<2;sdn++){uint32_t b=m.P.size();for(auto&p:pts){m.P.push_back(p+V3(0,0,sdn?th:-th));}for(int j=1;j+1<k;j++){if(sdn){m.I.push_back(b);m.I.push_back(b+j);m.I.push_back(b+j+1);}else{m.I.push_back(b);m.I.push_back(b+j+1);m.I.push_back(b+j);}m.M.push_back(mt);}}
    for(int j=0;j<k;j++){uint32_t a=j,b2=(j+1)%k;for(uint32_t q:{a,b2,b2+(uint32_t)k,a,b2+(uint32_t)k,a+(uint32_t)k})m.I.push_back(q);m.M.insert(m.M.end(),2,uint16_t(mt));}
    smoothNormals(m);if(kind==1&&rim)for(auto&p:m.P)p.y+=0; int id=S.add(S.addMesh(m),Xf(),i,tint);S.inst[id].visible=false;Z.s.push_back(id);
    V3 dir=normalize(V3(rnds(sd,i+50),.3f+rnd(sd,i+60),rnds(sd,i+70)));Z.vel.push_back(dir*(1.2f+2.5f*rnd(sd,i+80)));Z.spin.push_back(V3(rnds(sd,i+90),rnds(sd,i+91),rnds(sd,i+92))*12.f);Z.off.push_back(V3(rnds(sd,i+93),rnds(sd,i+94),rnds(sd,i+95))*size*.6f);}
  return Z;}
void poseShards(Scene&S,Shards&Z,float tb,float floorY,float slow){for(size_t i=0;i<Z.s.size();i++){int id=Z.s[i];if(tb<0){S.inst[id].visible=false;continue;}float t=tb*slow;V3 v=Z.vel[i];
    V3 p=Z.centre+Z.off[i]+v*t+V3(0,-4.9f,0)*(t*t);float tl=t;if(p.y<floorY){float a=4.9f,b=-v.y,cc=-(Z.centre.y+Z.off[i].y-floorY);float th=(-b+std::sqrt(std::max(0.f,b*b-4*a*cc)))/(2*a);tl=std::max(0.f,th);
      p=Z.centre+Z.off[i]+v*tl+V3(0,-4.9f,0)*(tl*tl);p.y=floorY+.003f;p=p+V3(v.x,0,v.z)*.15f*std::min(t-tl,.3f);}
    V3 sp=Z.spin[i]*tl;S.inst[id].visible=true;S.inst[id].xf=translate(p)*rotY(sp.y)*rotX(sp.x)*rotZ(sp.z);if(p.y<=floorY+.004f)S.inst[id].xf=translate(p)*rotY(sp.y)*rotX(PI/2);}}
// ---- droplets
Drops addDrops(Scene&S,int n,V3 from,V3 dir,float speed,float spread,V3 col,uint32_t sd){Drops D;D.from=from;int m=mkMat(S,remm::blood,col,0,0,.12f);
  std::vector<V3> pr;for(int i=0;i<=16;i++){float a=PI*i/16;float r=std::sin(a)*(1-.75f*smooth(.5f,1,i/16.f));pr.push_back(V3(r+1e-4f,-std::cos(a)*(i<8?1.f:1.f)+(i>8?(i-8)/8.f*1.4f:0),0));}
  int dm=S.addMesh(lathe(pr,m,16));V3 d0=normalize(dir);for(int i=0;i<n;i++){V3 r(rnds(sd,i),rnds(sd,i+1),rnds(sd,i+2));D.vel.push_back(normalize(d0+r*spread)*speed*(.6f+.6f*rnd(sd,i+3)));int id=S.add(dm,Xf(),i);S.inst[id].visible=false;D.d.push_back(id);}return D;}
void poseDrops(Scene&S,Drops&D,float ts,float floorY){for(size_t i=0;i<D.d.size();i++){int id=D.d[i];if(ts<0){S.inst[id].visible=false;continue;}V3 v=D.vel[i]+V3(0,-9.8f,0)*ts;V3 p=D.from+D.vel[i]*ts+V3(0,-4.9f,0)*ts*ts;
    float sz=.012f+.01f*h01(hashu(i*7+1));if(p.y<floorY){S.inst[id].visible=true;S.inst[id].xf=translate(V3(p.x,floorY+.002f,p.z))*scale(V3(sz*2.2f,sz*.15f,sz*2.2f));continue;}
    Xf f=frameYZ(normalize(-v),V3(0,0,1),p);f.X=f.X*sz;f.Y=f.Y*sz*(1+.04f*length(v));f.Z=f.Z*sz;S.inst[id].visible=true;S.inst[id].xf=f;}}
int addPool(Scene&S,V3 c,float radius,V3 col){int m=mkMat(S,remm::blood,col,0,0,.08f);std::vector<V3> pr;for(int i=0;i<=20;i++){float t=i/20.f;pr.push_back(V3(1e-4f+t,.012f*std::sqrt(std::max(0.f,1-t*t))+.001f,0));}pr.push_back(V3(1.f,0,0));
  return S.add(S.addMesh(lathe(pr,m,72)),translate(c)*scale(V3(radius,1,radius)));}
}
