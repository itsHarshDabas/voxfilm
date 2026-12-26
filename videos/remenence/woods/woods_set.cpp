// WOODS set: smooth cel-friendly night forest (lofted trunks with root flare + swept branches + sparse canopy clumps),
// leaf-littered ground (merged leaf patches), bushes, logs, moon disc, spot "moon shafts".
#include "woods.h"
namespace wd {
V3 LEAFPAL[6]={V3(.22f,.075f,.03f),V3(.30f,.13f,.04f),V3(.19f,.05f,.04f),V3(.13f,.11f,.05f),V3(.34f,.19f,.06f),V3(.10f,.065f,.04f)};
float shake(float t,float s,float f){return noise3(V3(t*f,s*3.1f,.7f),313)*2-1;}
Xf lookXf(V3 p,V3 t){return frameYZ(V3(0,1,0),t-p,p);}
V3 moonDirFromTravel(V3 d){return normalize(-d);}
static float R(uint32_t s,int k){return rnd(s,k);}
// ---------------- trees ----------------
static Mesh blob(float r,int mat,uint32_t sd){Mesh m=sphere(1,mat,20);for(auto&p:m.P){V3 d=normalize(p);float n=fbm3(d*1.7f+V3(sd*.37f),3,231);float k=r*(.70f+.55f*n);p=V3(d.x*k,d.y*k*.72f,d.z*k);}smoothNormals(m);return m;}
static Mesh treeMesh(uint32_t sd,int bark,int fol,float H,float r0,float flat,bool canopy){Mesh M;
  float lx=(R(sd,1)-.5f)*.05f,lz=(R(sd,2)-.5f)*.05f,bx=(R(sd,3)-.5f)*.5f,bz=(R(sd,4)-.5f)*.5f;int nroot=4+(int)(R(sd,5)*3);float rph=R(sd,6)*6.28f;
  auto ctr=[&](float y){float u=clampf(y/H,0,1);return V3(lx*y+bx*std::sin(u*PI*.9f),0,lz*y+bz*std::sin(u*PI*.8f+.4f));};
  auto rad=[&](float y){float u=clampf(y/H,0,1);return r0*(1-.5f*u)*(1+.32f*std::exp(-std::max(y,0.f)/.55f));};
  std::vector<float> ys;for(int i=0;i<=12;i++){float u=i/12.f;ys.push_back(-.3f+1.9f*u*u);}for(float y=1.9f;y<H;y+=.7f)ys.push_back(y);ys.push_back(H);
  std::vector<std::vector<V3>> rows;int na=26;for(float y:ys){V3 c=ctr(y);float r=rad(y);std::vector<V3> row;
    for(int j=0;j<na;j++){float a=2*PI*j/na;float but=std::pow(std::max(0.f,std::cos(nroot*a+rph)),5.f);float bt=1+.42f*std::exp(-std::max(y,0.f)/.6f)*but;
      float n=1+.10f*(noise3(V3(std::cos(a)*1.4f,y*.45f+sd,std::sin(a)*1.4f),241)-.5f);float rr=r*bt*n;row.push_back(V3(c.x+std::cos(a)*rr,y,c.z-std::sin(a)*rr*flat));}rows.push_back(row);}
  append(M,gridWrap(rows,ctr(-.3f)+V3(0,-.3f,0),ctr(H)+V3(0,H+.05f,0),bark));
  // branches: swept tubes from the upper trunk, each with 2 sub-branches; canopy clumps at the tips
  int nb=6+(int)(R(sd,7)*4);for(int k=0;k<nb;k++){float y0=H*(.34f+.58f*(k+R(sd,20+k)*.8f)/nb);float az=k*2.39996f+R(sd,40+k)*.8f;V3 d(std::cos(az),0,-std::sin(az));
    float up=.35f+.55f*R(sd,60+k);V3 dir=normalize(d+V3(0,up,0));float L=(2.2f+2.8f*R(sd,80+k))*(1-.45f*y0/H)*(H/15.f);V3 p0=ctr(y0)+V3(0,y0,0)+d*rad(y0)*.5f;
    V3 tip=p0+dir*L+V3(0,L*.15f*(R(sd,100+k)-.3f),0);auto pts=bezPts(p0,p0+d*L*.4f+V3(0,L*.05f,0),p0+dir*L*.75f+V3(0,-L*.1f,0),tip,12);
    float rb=std::max(.035f,rad(y0)*.42f);std::vector<float> rr;for(int i=0;i<=12;i++)rr.push_back(lerp(rb,.018f,std::pow(i/12.f,.8f)));append(M,sweep(pts,rr,bark,9));
    for(int s=0;s<2;s++){float u=.38f+.3f*s;V3 q=bez(p0,p0+d*L*.4f+V3(0,L*.05f,0),p0+dir*L*.75f+V3(0,-L*.1f,0),tip,u);float a2=az+(s?.9f:-.9f)*(.6f+.6f*R(sd,120+k*2+s));
      V3 d2=normalize(V3(std::cos(a2),.55f+.4f*R(sd,140+k*2+s),-std::sin(a2)));float L2=L*(.35f+.25f*R(sd,160+k*2+s));V3 t2=q+d2*L2;
      auto p2=bezPts(q,q+d2*L2*.35f,q+d2*L2*.7f+V3(0,-.1f*L2,0),t2,7);std::vector<float> r2;for(int i=0;i<=7;i++)r2.push_back(lerp(rb*.45f*(1-u*.5f),.01f,i/7.f));append(M,sweep(p2,r2,bark,7));
      if(canopy&&R(sd,180+k*2+s)<.55f)append(M,blob(.7f+.8f*R(sd,200+k*2+s),fol,sd*31+k*2+s),translate(t2+V3(0,.2f,0)));}
    if(canopy&&R(sd,220+k)<.7f)append(M,blob(1.0f+1.1f*R(sd,240+k),fol,sd*17+k),translate(tip+V3(0,.3f,0)));}
  return M;}
static Mesh bushMesh(int mat,uint32_t sd){Mesh M;int n=5+(int)(R(sd,1)*5);for(int i=0;i<n;i++){float a=R(sd,10+i)*6.28f,d=.15f+.45f*R(sd,20+i);float r=.28f+.35f*R(sd,30+i);
    append(M,blob(r,mat,sd*7+i),translate(V3(std::cos(a)*d,r*.55f,std::sin(a)*d)));}return M;}
static Mesh leafGeo(int mat,float L,float W,float cup,float bend,V3 col){Mesh m;m.P.push_back(V3(0,cup*.6f,0));m.C.push_back(col);int n=8;
  for(int i=0;i<n;i++){float a=2*PI*i/n;float x=std::sin(a)*W*.5f*(1-.25f*std::cos(a)),z=std::cos(a)*L*.5f;float tipz=z/(L*.5f);float y=cup*(.2f-.25f*std::fabs(x)/(W*.5f))+bend*tipz*tipz;
    m.P.push_back(V3(x*(1-.35f*std::max(0.f,tipz)),y,z));m.C.push_back(col*(.85f+.3f*(i%2)));}
  for(int i=0;i<n;i++){m.I.push_back(0);m.I.push_back(1+i);m.I.push_back(1+(i+1)%n);m.M.push_back(mat);}smoothNormals(m);return m;}
static Mesh leafPatch(int mat,uint32_t sd,float half,int n){Mesh M;for(int i=0;i<n;i++){float x=(R(sd,i*5)*2-1)*half,z=(R(sd,i*5+1)*2-1)*half;
    V3 c=LEAFPAL[(int)(R(sd,i*5+2)*6)%6]*(.75f+.5f*R(sd,i*5+3));float L=.09f+.07f*R(sd,i*5+4),W=L*(.55f+.25f*R(sd,i*7+1));
    Mesh l=leafGeo(mat,L,W,.012f,(R(sd,i*7+2)-.5f)*.03f,c);float yaw=R(sd,i*7+3)*6.28f,tx=(R(sd,i*7+4)-.5f)*.5f,tz=(R(sd,i*7+5)-.5f)*.5f;
    append(M,l,translate(V3(x,.004f+.012f*R(sd,i*7+6),z))*rotY(yaw)*rotX(tx)*rotZ(tz));}return M;}
Woods buildWoods(Scene&S,const WoodsOpt&o){Woods W;
  W.barkMat=mkMat(S,wdm::bark,V3(.090f,.076f,.074f),V3(.055f,.080f,.052f));W.folMat=mkMat(S,wdm::foliage,V3(.028f,.050f,.040f),V3(.05f,.08f,.05f));
  W.leafMat=mkMat(S,wdm::leaf,V3(1),V3(0),0,.7f,.15f);int gm=mkMat(S,wdm::ground,V3(.060f,.050f,.042f),V3(.055f,.085f,.050f),0,.95f,0,0,0,V3(.16f,.085f,.04f));
  {std::vector<V3> pr;int n=24;for(int i=n;i>=0;i--){float t=i/(float)n;pr.push_back(V3(1e-3f+o.groundR*t*t,0,0));}W.ground=S.add(S.addMesh(lathe(pr,gm,96)),Xf());}
  // tree variants: (H, r0)
  float VH[8]={17,19,15,21,16,18,20,14},VR[8]={.30f,.42f,.24f,.55f,.34f,.20f,.48f,.27f};
  for(int v=0;v<8;v++)W.treeMesh.push_back(S.addMesh(treeMesh(101+v*13,W.barkMat,W.folMat,VH[v],VR[v],1,o.canopy)));
  int nx=(int)((o.hi.x-o.lo.x)/o.cell),nz=(int)((o.hi.z-o.lo.z)/o.cell);
  for(int j=0;j<=nz;j++)for(int i=0;i<=nx;i++){uint32_t h=hash3(i,j,3,o.seed);if(h01(h)>o.fill)continue;float x=o.lo.x+(i+.5f+.8f*(h01(hashu(h+1))-.5f))*o.cell,z=o.lo.z+(j+.5f+.8f*(h01(hashu(h+2))-.5f))*o.cell;
    bool ok=true;for(auto&c:o.clear){float dx=x-c.x,dz=z-c.y;if(dx*dx+dz*dz<c.z*c.z){ok=false;break;}}if(!ok)continue;if(o.keep&&!o.keep(x,z))continue;
    addTree(S,W,V3(x,0,z),h01(hashu(h+3))*6.28f,.8f+.45f*h01(hashu(h+4)),(int)(h01(hashu(h+5))*8)%8);}
  // ground leaves (merged patches)
  std::vector<int> pm;for(int v=0;v<4;v++)pm.push_back(S.addMesh(leafPatch(W.leafMat,500+v,1.3f,(int)(520*o.leafDensity))));
  for(float z=o.leafLo.z;z<o.leafHi.z;z+=2.4f)for(float x=o.leafLo.x;x<o.leafHi.x;x+=2.4f){uint32_t h=hash3((int)(x*10),(int)(z*10),5,o.seed);
    W.leafPatch.push_back(S.add(pm[h%4],translate(V3(x+1.2f,0,z+1.2f))*rotY(h01(hashu(h))*6.28f),h));}
  W.flyLeafMesh=S.addMesh(leafGeo(W.leafMat,.12f,.075f,.015f,.01f,V3(1)));
  if(o.bushes){int bm[3];int bmat=mkMat(S,wdm::foliage,V3(.020f,.032f,.026f),V3(.038f,.052f,.036f));for(int v=0;v<3;v++)bm[v]=S.addMesh(bushMesh(bmat,700+v));
    for(int i=0;i<o.nBush;i++){float x=lerp(o.leafLo.x,o.leafHi.x,R(o.seed,900+i)),z=lerp(o.leafLo.z,o.leafHi.z,R(o.seed,950+i));bool ok=true;for(auto&c:o.clear){float dx=x-c.x,dz=z-c.y;if(dx*dx+dz*dz<c.z*c.z*.6f){ok=false;break;}}
      if(!ok||(o.keep&&!o.keep(x,z)))continue;W.bush.push_back(S.add(bm[i%3],translate(V3(x,0,z))*rotY(R(o.seed,990+i)*6.28f)*scale(V3(.8f+.6f*R(o.seed,1000+i))),i));}}
  return W;}
int addTree(Scene&S,Woods&W,V3 b,float yaw,float sc,int var){Tree t;t.base=b;t.yaw=yaw;t.sc=sc;t.var=var;t.xf=translate(b)*rotY(yaw)*scale(V3(sc,sc*(.9f+.2f*h01(hashu(var*7+(int)(b.x*13)))),sc));
  t.inst=S.add(W.treeMesh[var%W.treeMesh.size()],t.xf,(uint32_t)(b.x*100+b.z*37),V3(.85f+.3f*h01(hashu((int)(b.x*31+b.z*7)))));W.trees.push_back(t);return (int)W.trees.size()-1;}
int addHeroTrunk(Scene&S,Woods&W,V3 b,float yaw,float r,float flat){int m=S.addMesh(treeMesh(977,W.barkMat,W.folMat,22,r,flat,true));Tree t;t.base=b;t.yaw=yaw;t.sc=1;t.var=-1;t.xf=translate(b)*rotY(yaw);
  t.inst=S.add(m,t.xf,977);W.trees.push_back(t);return (int)W.trees.size()-1;}
void bendTree(Scene&S,Woods&W,int i,V3 c,float ang){Tree&t=W.trees[i];V3 d=t.base-c;float phi=std::atan2(d.x,d.z);S.inst[t.inst].xf=translate(t.base)*rotY(phi)*rotX(ang)*rotY(-phi)*translate(-t.base)*t.xf;}
int addLog(Scene&S,Woods&W,V3 a,V3 b,float r){std::vector<V3> p;std::vector<float> rr;for(int i=0;i<=10;i++){float u=i/10.f;p.push_back(lerp(a,b,u)+V3(0,.04f*std::sin(u*5),0));rr.push_back(r*(1-.25f*u)*(1+.05f*std::sin(u*17)));}
  return S.add(S.addMesh(sweep(p,rr,W.barkMat,18)),Xf());}
int addMoonDisc(Scene&S,V3 col,float emit){int m=mkMat(S,wdm::moon,V3(0),col,emit);Mesh M;M.P.push_back(V3(0));int n=128;for(int i=0;i<n;i++){float a=2*PI*i/n;M.P.push_back(V3(std::cos(a),std::sin(a),0));}
  for(int i=0;i<n;i++){M.I.push_back(0);M.I.push_back(1+i);M.I.push_back(1+(i+1)%n);M.M.push_back(m);}for(size_t i=0;i<M.P.size();i++)M.N.push_back(V3(0,0,1));int id=S.add(S.addMesh(M),Xf());S.inst[id].shadow=false;return id;}
int addShaft(Scene&S,V3 tg,V3 dir,float dist,float ha,float pw,V3 col){Light l;l.type=L_SPOT;l.dir=normalize(dir);l.pos=tg-l.dir*dist;l.radius=.08f;l.power=col*pw;l.cosIn=std::cos(ha*.75f);l.cosOut=std::cos(ha);l.volume=1.4f;l.shadowMap=true;return S.addLight(l);}
// ---------------- loose leaves ----------------
Leaves addLeaves(Scene&S,Woods&W,int n,V3 lo,V3 hi,uint32_t sd){Leaves L;for(int i=0;i<n;i++){L.p0.push_back(V3(lerp(lo.x,hi.x,R(sd,i)),lerp(lo.y,hi.y,R(sd,i+300)),lerp(lo.z,hi.z,R(sd,i+600))));
    L.vel.push_back(V3(R(sd,i+900)-.5f,-(.35f+.35f*R(sd,i+1200)),R(sd,i+1500)-.5f));L.spin.push_back(V3(R(sd,i+1800),R(sd,i+2100),R(sd,i+2400))*2.f-V3(1));L.ph.push_back(R(sd,i+2700)*6.28f);
    V3 c=LEAFPAL[(int)(R(sd,i+3000)*6)%6]*(.9f+.4f*R(sd,i+3300));int id=S.add(W.flyLeafMesh,Xf(),i,c);S.inst[id].shadow=true;L.id.push_back(id);}return L;}
Xf fallXf(const Leaves&L,int i,float t){V3 p=L.p0[i]+L.vel[i]*t;float ph=L.ph[i];p=p+V3(.35f*std::sin(t*1.7f+ph),0,.30f*std::cos(t*1.3f+ph*1.7f));V3 s=L.spin[i];
  return translate(p)*rotY(ph+s.y*t*1.5f)*rotX(.9f*std::sin(t*2.3f+ph)+s.x*.5f)*rotZ(.7f*std::cos(t*1.9f+ph)+s.z*t);}
void poseFalling(Scene&S,Leaves&L,float t){for(size_t i=0;i<L.id.size();i++)S.inst[L.id[i]].xf=fallXf(L,(int)i,t);}
}
